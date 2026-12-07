// gt5_rec_dx12.cpp - [rec] the video recorder (see gt5_rec_dx12.h).
//
// While a recording runs, every picture the window gets is copied into a read-back buffer of its own, on
// the list the menu's file sends anyway (the same place the screenshot key takes its picture, gt5_shot_dx12.cpp),
// as often as the frame rate says (GT5_REC_FPS). Everything slow happens on a thread of its own: it waits
// for the GPU, reads the buffer, and has Windows' own picture codecs (WIC) write the PNG into the recording's
// folder, <folder>\frame_000001.png and so on. The game's frame pays for the copy only.
//
// A recording is a folder of pictures, not a video file: GT5\scripts\encode_replays.ps1 makes the .mp4
// from one afterwards with the install's own FFmpeg. The pictures of a recording that was stopped, or that
// the game crashed in, are all there, and the encode can be tried again with another frame rate or quality.
//
// The pool is a few read-back buffers in turn, made for the window picture's size and format and kept
// between recordings: when the thread falls behind (a 4K picture at 60 a second is more than one thread
// writes), the pictures that would have no buffer are dropped and counted, and a line in the log says so
// now and then. A picture is never held up by any of this: the copy on the game's list is the only work
// it does, and when the pool is busy the frame is left out.
#include "gt5_rec_dx12.h"

#include <windows.h>
#include <wincodec.h>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

namespace gt5rec {

namespace {

const unsigned POOL = 3;   // read-back buffers in flight at once: the thread gets a few pictures of slack

struct Slot {
    ID3D12Resource* buf = nullptr;                       // a read-back buffer of the pool
    std::atomic<bool> busy{false};                       // a copy of it is on a list, or being written
};

struct Item {
    ID3D12Resource* buf = nullptr;                       // AddRef'd: the thread reads it when the GPU is there
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp = {};
    UINT64 total = 0;
    bool bgra = false;                                   // the back buffer's order of colours
    unsigned slot = 0;                                   // which pool buffer it is (its busy flag goes down last)
    ID3D12Fence* fence = nullptr;                        // AddRef'd: the thread waits for it
    UINT64 value = 0;
    std::wstring folder;                                 // where the picture goes (the session it was taken in)
};

struct Rec {
    std::atomic<bool> running{false};
    std::atomic<bool> quit{false};
    std::thread worker;
    std::mutex m;
    std::condition_variable cv;
    std::deque<Item> q;
    Slot pool[POOL];
    bool pool_ok = false;
    bool pool_said = false;                              // the pool's complaint went out once per recording
    unsigned long long pool_wait = 0;                    // a failed pool attempt: not before this tick to try again
    DXGI_FORMAT pool_fmt = DXGI_FORMAT_UNKNOWN;
    unsigned width = 0, height = 0;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT pool_fp = {};
    UINT64 pool_total = 0;
    bool pool_bgra = false;
    double interval_ns = 1e9 / 30.0;
    LARGE_INTEGER qpc_freq = {};
    unsigned long long last_qpc = 0;
    unsigned long long free_check = 0;                 // the disk's free space, asked at most once a second
    bool free_said = false;                            // the nearly-full line went out once per recording
    std::atomic<unsigned> written{0};
    std::atomic<unsigned> dropped{0};
    std::atomic<unsigned> failed{0};
    unsigned long long start_ms = 0;
    std::wstring start_at;                              // the start's date and time, for rec_info.txt
    std::wstring folder;
    Slot* pending = nullptr;                            // the buffer record() took, for submitted()
} r;

void trans(ID3D12GraphicsCommandList* l, ID3D12Resource* rsrc, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to)
{
    if (from == to) return;
    D3D12_RESOURCE_BARRIER b = {};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = rsrc;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = from;
    b.Transition.StateAfter = to;
    l->ResourceBarrier(1, &b);
}

std::string utf8(const std::wstring& w)
{
    if (w.empty()) return std::string();
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string out((size_t)(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), out.data(), n, nullptr, nullptr);
    return out;
}

void drop_say()
{
    const unsigned d = r.dropped.fetch_add(1) + 1;
    if (d == 1 || d == 10 || d == 100 || d % 1000 == 0)
        fprintf(stderr, "[rec] the writing can't keep up: %u picture(s) dropped so far (a lower GT5_REC_FPS, "
                        "or a smaller window, suits this PC)\n", d);
}

void fail_say()
{
    const unsigned f = r.failed.fetch_add(1) + 1;
    if (f == 1 || f == 10 || f == 100 || f % 1000 == 0)
        fprintf(stderr, "[rec] %u picture(s) could not be written to %s so far (the folder full, or gone?)\n",
                f, utf8(r.folder).c_str());
}

// Rows of blue, green, red bytes (no alpha) as a PNG, with the thread's own factory: the screenshot's
// write_png (gt5_shot_dx12.cpp) with the COM initialisation left out (the worker did it once).
bool write_png(IWICImagingFactory* fac, const std::filesystem::path& file, const uint8_t* bgr, unsigned w, unsigned h)
{
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* enc = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    IPropertyBag2* props = nullptr;
    WICPixelFormatGUID fmt = GUID_WICPixelFormat24bppBGR;
    const bool ok = fac &&
              SUCCEEDED(fac->CreateStream(&stream)) &&
              SUCCEEDED(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE)) &&
              SUCCEEDED(fac->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) &&
              SUCCEEDED(enc->Initialize(stream, WICBitmapEncoderNoCache)) &&
              SUCCEEDED(enc->CreateNewFrame(&frame, &props)) &&
              SUCCEEDED(frame->Initialize(props)) &&
              SUCCEEDED(frame->SetSize(w, h)) &&
              SUCCEEDED(frame->SetPixelFormat(&fmt)) &&
              IsEqualGUID(fmt, GUID_WICPixelFormat24bppBGR) &&
              SUCCEEDED(frame->WritePixels(h, w * 3, w * 3 * h, const_cast<BYTE*>(bgr))) &&
              SUCCEEDED(frame->Commit()) &&
              SUCCEEDED(enc->Commit());
    if (props) props->Release();
    if (frame) frame->Release();
    if (enc) enc->Release();
    if (stream) stream->Release();
    if (!ok) {
        std::error_code ec;
        std::filesystem::remove(file, ec);   // no half-written picture
    }
    return ok;
}

// The thread: every queued picture, in order: wait for the GPU, read the buffer, write the PNG.
void worker_main()
{
    const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IWICImagingFactory* fac = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&fac))) || !fac) {
        fprintf(stderr, "[rec] Windows' picture codecs are not there: no recording can be written\n");
        if (SUCCEEDED(co)) CoUninitialize();
        return;
    }
    for (;;) {
        Item it;
        {
            std::unique_lock<std::mutex> lk(r.m);
            r.cv.wait(lk, [] { return !r.q.empty() || r.quit.load() != 0; });
            if (r.q.empty()) {
                if (r.quit.load()) break;
                continue;
            }
            it = r.q.front();
            r.q.pop_front();
        }
        bool got = false;
        HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (ev && it.fence && SUCCEEDED(it.fence->SetEventOnCompletion(it.value, ev)) &&
            WaitForSingleObject(ev, 60000) == WAIT_OBJECT_0)
            got = true;
        if (ev) CloseHandle(ev);
        if (!got) {
            fprintf(stderr, "[rec] a picture's GPU work never finished: it is left out\n");
            fail_say();
        } else {
            const unsigned w = it.fp.Footprint.Width, h = it.fp.Footprint.Height;
            std::vector<uint8_t> bgr;
            void* p = nullptr;
            const D3D12_RANGE all = { 0, (SIZE_T)it.total };
            if (SUCCEEDED(it.buf->Map(0, &all, &p)) && p && w && h) {
                try { bgr.resize((size_t)w * h * 3); } catch (...) { bgr.clear(); }
                if (!bgr.empty()) {
                    const int rr = it.bgra ? 2 : 0, b = it.bgra ? 0 : 2;
                    for (unsigned y = 0; y < h; y++) {
                        const uint8_t* src = (const uint8_t*)p + it.fp.Offset + (size_t)y * it.fp.Footprint.RowPitch;
                        uint8_t* dst = bgr.data() + (size_t)y * w * 3;
                        for (unsigned x = 0; x < w; x++, src += 4, dst += 3) { dst[0] = src[b]; dst[1] = src[1]; dst[2] = src[rr]; }
                    }
                }
                const D3D12_RANGE none = { 0, 0 };
                it.buf->Unmap(0, &none);
            }
            if (bgr.empty()) {
                fail_say();
            } else {
                wchar_t name[40];
                // The number is only given once the picture is written: a failure leaves no gap in the
                // sequence (the encode reads frame_000001.png up, and stops at the first number missing).
                const unsigned no = r.written.load() + 1;
                swprintf(name, 40, L"frame_%06u.png", no);
                if (write_png(fac, std::filesystem::path(it.folder) / name, bgr.data(), w, h)) r.written.store(no);
                else fail_say();
            }
        }
        if (it.fence) it.fence->Release();
        if (it.buf) it.buf->Release();
        if (it.slot < POOL) r.pool[it.slot].busy.store(false);
        {
            std::lock_guard<std::mutex> lk(r.m);
            r.cv.notify_all();   // a stop() waiting for the drain sees the queue move on
        }
    }
    fac->Release();
    if (SUCCEEDED(co)) CoUninitialize();
}

// The pool: read-back buffers of the window picture's size, made once and kept between recordings.
bool pool_make(ID3D12Device* dev, const D3D12_RESOURCE_DESC& bb)
{
    bool bgra;
    switch (bb.Format) {
    case DXGI_FORMAT_R8G8B8A8_UNORM: case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: bgra = false; break;
    case DXGI_FORMAT_B8G8R8A8_UNORM: case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
    case DXGI_FORMAT_B8G8R8X8_UNORM: case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB: bgra = true; break;
    default:
        if (!r.pool_said) {
            r.pool_said = true;
            fprintf(stderr, "[rec] the window's picture has a format (%d) the recorder does not know\n", (int)bb.Format);
        }
        return false;
    }
    if (bb.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || bb.SampleDesc.Count != 1 || !bb.Width || !bb.Height)
        return false;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp = {};
    UINT64 total = 0;
    dev->GetCopyableFootprints(&bb, 0, 1, 0, &fp, nullptr, nullptr, &total);
    if (!total || total > (UINT64)1 << 31) {
        if (!r.pool_said) {
            r.pool_said = true;
            fprintf(stderr, "[rec] the window's picture is too large to copy (%llu bytes)\n", (unsigned long long)total);
        }
        return false;
    }
    D3D12_HEAP_PROPERTIES hp = {};
    hp.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC bd = {};
    bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bd.Width = total;
    bd.Height = 1;
    bd.DepthOrArraySize = 1;
    bd.MipLevels = 1;
    bd.SampleDesc.Count = 1;
    bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    for (unsigned i = 0; i < POOL; i++) {
        ID3D12Resource* buf = nullptr;
        if (FAILED(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                IID_PPV_ARGS(&buf))) || !buf) {
            if (!r.pool_said) {
                r.pool_said = true;
                fprintf(stderr, "[rec] no memory for the pictures (%llu bytes each, %u of them)\n",
                        (unsigned long long)total, POOL);
            }
            for (unsigned k = 0; k < i; k++) if (r.pool[k].buf) { r.pool[k].buf->Release(); r.pool[k].buf = nullptr; }
            return false;
        }
        wchar_t nm[40];
        swprintf(nm, 40, L"gt5-rec-readback-%u", i);
        buf->SetName(nm);
        r.pool[i].buf = buf;
        r.pool[i].busy.store(false);
    }
    r.pool_fp = fp;
    r.pool_total = total;
    r.pool_bgra = bgra;
    r.pool_fmt = bb.Format;
    r.width = bb.Width;
    r.height = bb.Height;
    r.pool_ok = true;
    return true;
}

void pool_free()
{
    for (unsigned i = 0; i < POOL; i++)
        if (r.pool[i].buf) { r.pool[i].buf->Release(); r.pool[i].buf = nullptr; }
    r.pool_ok = false;
}

// No picture of the last recording is in the thread's hands (its queue is empty, no buffer busy).
bool worker_idle()
{
    if (!r.q.empty()) return false;
    for (unsigned i = 0; i < POOL; i++) if (r.pool[i].busy.load()) return false;
    return true;
}

bool drained(unsigned long long ms_max)
{
    const unsigned long long t0 = GetTickCount64();
    for (;;) {
        if (worker_idle()) return true;
        if (GetTickCount64() - t0 > ms_max) return false;
        std::unique_lock<std::mutex> lk(r.m);
        r.cv.wait_for(lk, std::chrono::milliseconds(50));
    }
}

void info_write()
{
    if (r.folder.empty()) return;
    const std::filesystem::path f = std::filesystem::path(r.folder) / L"rec_info.txt";
    FILE* out = nullptr;
    if (_wfopen_s(&out, f.c_str(), L"wb") != 0 || !out) {
        fprintf(stderr, "[rec] the recording's info file could not be written to %s\n", utf8(f.wstring()).c_str());
        return;
    }
    const Stats st = stats();
    const std::string at = utf8(r.start_at);
    fprintf(out, "fps=%.6g\nwidth=%u\nheight=%u\nframes=%u\ndropped=%u\nfailed=%u\nseconds=%.3f\nstart=%s\n",
            1e9 / r.interval_ns, st.width, st.height, st.frames, st.dropped, st.failed, st.seconds,
            at.empty() ? "?" : at.c_str());
    fclose(out);
}

}  // namespace

bool running() { return r.running.load(); }

bool start(const wchar_t* root, unsigned fps)
{
    if (r.running.load()) return false;
    std::error_code ec;
    std::filesystem::path dir(root && *root ? root : L"screenshots\\replays");
    std::filesystem::create_directories(dir, ec);
    if (!std::filesystem::is_directory(dir, ec)) {
        fprintf(stderr, "[rec] %s is not a folder that can be made: the recording could not start\n", utf8(dir).c_str());
        return false;
    }
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t stamp[48];
    swprintf(stamp, 48, L"%04u-%02u-%02u_%02u-%02u-%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    std::filesystem::path session = dir / stamp;
    for (int n = 2; std::filesystem::exists(session, ec); n++) {
        wchar_t nm[64];
        swprintf(nm, 64, L"%s_%d", stamp, n);
        session = dir / nm;
    }
    if (!std::filesystem::create_directory(session, ec)) {
        fprintf(stderr, "[rec] %s could not be made: the recording could not start\n", utf8(session).c_str());
        return false;
    }
    if (fps < 5) fps = 5;
    if (fps > 60) fps = 60;
    r.folder = session.wstring();
    r.interval_ns = 1e9 / (double)fps;
    r.written.store(0);
    r.dropped.store(0);
    r.failed.store(0);
    r.pool_said = false;
    r.pool_wait = 0;
    r.free_check = 0;
    r.free_said = false;
    r.pending = nullptr;
    r.start_ms = GetTickCount64();
    wchar_t at[32];
    swprintf(at, 32, L"%04u-%02u-%02u %02u:%02u:%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    r.start_at = at;
    if (!QueryPerformanceFrequency(&r.qpc_freq) || r.qpc_freq.QuadPart <= 0) r.qpc_freq.QuadPart = 1000000;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    const unsigned long long two = (unsigned long long)(r.interval_ns * 2.0 * (double)r.qpc_freq.QuadPart / 1e9);
    r.last_qpc = (unsigned long long)now.QuadPart - two;   // the first picture is due at once
    r.running.store(true);
    if (r.worker.joinable()) r.worker.join();   // the last recording's thread (stop() told it to finish)
    r.quit.store(false);
    try {
        r.worker = std::thread(worker_main);
    } catch (...) {
        r.running.store(false);
        fprintf(stderr, "[rec] the writing thread could not be started\n");
        return false;
    }
    return true;
}

void stop()
{
    if (!r.running.load()) return;
    r.running.store(false);
    if (!drained(30000))
        fprintf(stderr, "[rec] the last pictures are still being written: they land in %s when the thread gets to them\n",
                utf8(r.folder).c_str());
    info_write();
    r.quit.store(true);   // the thread has nothing left: it ends, and the next recording starts a new one
    r.cv.notify_all();
}

void shutdown()
{
    stop();
    r.quit.store(true);
    {
        std::lock_guard<std::mutex> lk(r.m);
    }
    r.cv.notify_all();
    if (r.worker.joinable()) r.worker.join();
    pool_free();
    r.folder.clear();
}

bool record(ID3D12Device* dev, ID3D12GraphicsCommandList* l, ID3D12Resource* back_buffer, D3D12_RESOURCE_STATES state)
{
    if (!r.running.load() || !dev || !l || !back_buffer) return false;
    // the frame rate: only now and then, by the clock's own count (its ticks to the interval's nanoseconds)
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    const unsigned long long n = (unsigned long long)now.QuadPart;
    const unsigned long long want = (unsigned long long)(r.interval_ns * (double)r.qpc_freq.QuadPart / 1e9);
    if (n - r.last_qpc < want) return false;
    // the disk: pictures are big (a 1080p one is a few megabytes). Below a gigabyte free, new pictures
    // are left out until there is room, so a recording never fills the player's disk up.
    const ULONGLONG now_ms = GetTickCount64();
    if (now_ms - r.free_check >= 1000) {
        r.free_check = now_ms;
        ULONGLONG free_bytes = 0;
        const std::wstring q = r.folder.empty() ? std::wstring(L"C:\\") : r.folder;
        ULARGE_INTEGER free_li = {};
        if (GetDiskFreeSpaceExW(q.c_str(), nullptr, nullptr, &free_li)) free_bytes = free_li.QuadPart;
        if (free_bytes && free_bytes < ((ULONGLONG)1 << 30)) {
            if (!r.free_said) {
                r.free_said = true;
                fprintf(stderr, "[rec] the disk has less than 1 GB free: pictures are left out until there is room "
                                "(the recording's own stop, GT5_REC_MAX_MIN, or -DeleteFrames after an encode, brings it back)\n");
            }
            drop_say();
            return false;
        }
    }
    // the pool: for this picture's size and format; kept between recordings when it is
    const D3D12_RESOURCE_DESC bb = back_buffer->GetDesc();
    if (!r.pool_ok || bb.Format != r.pool_fmt || bb.Width != r.width || bb.Height != r.height) {
        if (r.pool_ok && !worker_idle()) {   // the last recording's pictures are still in the thread's hands
            drop_say();
            return false;
        }
        if (r.pool_ok) pool_free();
        if (r.pool_wait && GetTickCount64() < r.pool_wait) return false;   // a failure a moment ago: not again yet
        if (!pool_make(dev, bb)) { r.pool_wait = GetTickCount64() + 1000; return false; }
    }
    Slot* sl = nullptr;
    for (unsigned i = 0; i < POOL; i++) {
        bool expect = false;
        if (r.pool[i].busy.compare_exchange_strong(expect, true, std::memory_order_acq_rel, std::memory_order_acquire)) {
            sl = &r.pool[i];
            break;
        }
    }
    if (!sl) { drop_say(); return false; }
    trans(l, back_buffer, state, D3D12_RESOURCE_STATE_COPY_SOURCE);
    D3D12_TEXTURE_COPY_LOCATION dst = {};
    dst.pResource = sl->buf;
    dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dst.PlacedFootprint = r.pool_fp;
    D3D12_TEXTURE_COPY_LOCATION src = {};
    src.pResource = back_buffer;
    src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    src.SubresourceIndex = 0;
    l->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    trans(l, back_buffer, D3D12_RESOURCE_STATE_COPY_SOURCE, state);
    r.last_qpc = n;
    r.pending = sl;
    return true;
}

void submitted(ID3D12Fence* fence, UINT64 value)
{
    Slot* sl = r.pending;
    r.pending = nullptr;
    if (!sl || !sl->buf) return;
    if (fence) fence->AddRef();
    if (sl->buf) sl->buf->AddRef();
    Item it;
    it.buf = sl->buf;
    it.fp = r.pool_fp;
    it.total = r.pool_total;
    it.bgra = r.pool_bgra;
    it.slot = (unsigned)(sl - r.pool);
    it.fence = fence;
    it.value = value;
    it.folder = r.folder;
    {
        std::lock_guard<std::mutex> lk(r.m);
        r.q.push_back(it);
    }
    r.cv.notify_one();
}

void cancel()
{
    if (!r.pending) return;
    r.pending->busy.store(false);
    r.pending = nullptr;
}

Stats stats()
{
    Stats st = {};
    st.frames = r.written.load();
    st.dropped = r.dropped.load();
    st.failed = r.failed.load();
    st.seconds = r.start_ms ? (double)(GetTickCount64() - r.start_ms) / 1000.0 : 0.0;
    st.width = r.width;
    st.height = r.height;
    return st;
}

const wchar_t* folder() { return r.folder.c_str(); }

}  // namespace gt5rec