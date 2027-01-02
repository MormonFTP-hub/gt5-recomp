// test_showcar.cpp - the engines of the cars on show in the menus (GT5_REVS, src/gt5_showcar.cpp) without the game and without a sound:
// the real source with a made-up game around it. Nothing is heard: SDL's sound device is a stand-in that plays at the real pace and
// keeps what it is given. Checked:
//   - recordings: made-up ones, one for each of three engine speeds, whole and cut off anywhere; the note follows the rpm between them;
//   - the engine: starts, idles, climbs to its limit and not past it, dies away; an electric motor; nothing louder than the format holds;
//   - the list of cars out of a small car database, and the one in mods/car_sounds.txt's form;
//   - the three pages with a car on show, in the sizes 1.00's layouts have, with the widgets of each release, and pages that are not them;
//   - a whole visit to the dealership: the list read, the car's files asked for, the trigger, the lamps' commands, another car, the
//     sound device lost and back, none there, the page left. One thread of the game's for all of it;
//   - never more than 50 ms ahead of the device; with PS3_MUTE every byte it gets is zero ("mute": run it once more with that).
// With the game's program: the view's command function is found, and run, and hands on the very text (ppc_run.h).
//
// Build (from GT5/linux, ps3recomp beside GT5): clang++ -std=c++20 -O2 -pthread -I../src -I../../ps3recomp/runtime/ppu
//   -I../../ps3recomp/include $(pkg-config --cflags sdl2) test_showcar.cpp ../src/gt5_find.cpp -o test_showcar
// Run: test_showcar [mute | <EBOOT.elf>] (or with PS3_MUTE=1). Exit 0 = everything right.
#define SDL_MAIN_HANDLED
#define GT5_SHOWCAR_SDL
#include "../src/gt5_showcar.cpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef near
#undef far
#else
#include <sys/mman.h>
#endif
#include <functional>

static int s_bad, s_checks;
#define CHECK(ok, ...) do { s_checks++; if (!(ok) && ++s_bad <= 25) { printf("  WRONG (line %d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---- the game around it --------------------------------------------------------------------------------------------------
static std::mutex s_mu;                                // everything below
static std::map<std::string, std::string> s_set;       // the settings
static std::map<std::string, std::vector<uint8_t>> s_files;
static std::vector<std::string> s_asked, s_commands;
static int s_threads, s_trigger, s_feel_most, s_feel;
static void (*s_entry)(ppu_context*);
static uint32_t s_entry_at;
static bool s_hooked = true;
static std::function<void(uint32_t, uint32_t, uint32_t, uint32_t, ppu_context*)> s_call;   // code, toc, scene, text
static ppu_context* s_ctx;

extern "C" {
unsigned char* vm_base;
static std::string setting(const char* k) { std::lock_guard<std::mutex> lk(s_mu); auto i = s_set.find(k); return i == s_set.end() ? "" : i->second; }
int gt5_setting_is(const char* k, const char* v) { return setting(k) == v; }
int gt5_setting_int(const char* k, int d) { const std::string s = setting(k); return s.empty() ? d : atoi(s.c_str()); }
int gt5_setting_bool(const char* k, int d) { return gt5_setting_int(k, d) != 0; }
int gt5_ppu_hook_in_build(const char* n, unsigned*, int*) { return s_hooked && !strcmp(n, "modfile_alias"); }
void ppu_register_function(uint64_t at, void (*fn)(ppu_context*)) { s_entry_at = (uint32_t)at; s_entry = fn; }
int64_t sys_ppu_thread_create(ppu_context* c)
{
    CHECK(s_entry && (uint32_t)c->gpr[4] == s_entry_at && rd32(s_entry_at) == s_entry_at && rd32(s_entry_at + 4) == s_toc.load(), "the thread's descriptor");
    CHECK(c->gpr[8] == 0, "a thread nobody has to wait for");
    { std::lock_guard<std::mutex> lk(s_mu); s_threads++; }
    std::thread([] { s_entry(s_ctx); }).detach();
    return 0;
}
void* sys_heap_malloc(uint32_t, uint32_t n) { static uint32_t at = 0x0F000000; at += (n + 15) & ~15u; return (void*)(uintptr_t)(at - ((n + 15) & ~15u)); }
int pad_rev_feel(int part)
{
    std::lock_guard<std::mutex> lk(s_mu);
    if (part >= 0) { s_feel = part; if (part > s_feel_most) s_feel_most = part; }
    return s_trigger;
}
int gt5_modfiles_fetch(ppu_context* ctx, const char* path, void (*got)(void*, const unsigned char*, size_t), void* to)
{
    std::vector<uint8_t> b;
    {
        std::lock_guard<std::mutex> lk(s_mu);
        CHECK(ctx == s_ctx, "on the game's own thread");
        s_asked.push_back(path);
        auto f = s_files.find(path);
        if (f == s_files.end()) return 0;
        b = f->second;
    }
    got(to, b.data(), b.size());
    return 1;
}
// "AC3": a quarter as loud for 0.8 s (the starter), then 2.6 s of an engine that fades out at its end
int ps3_ffmpeg_ac3_mono(const unsigned char*, size_t, float* out, size_t cap)
{
    const size_t n = 48000 * 34 / 10;
    if (cap < n) return 0;
    for (size_t i = 0; i < n; i++) {
        float g = i < 38400 ? 0.05f : 0.3f;
        if (i > n - 24000) g *= (float)(n - i) / 24000.0f;
        out[i] = g * sinf((float)i * 0.01f);
    }
    return (int)n;
}
uint64_t ppu_guest_call_ct(uint32_t code, uint32_t toc, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)
{
    CHECK(a2 == 1, "at once");
    s_call(code, toc, (uint32_t)a0, (uint32_t)a1, s_ctx);
    return 1;
}
void gt5_sdl_init_lock(void) {}
void gt5_sdl_init_unlock(void) {}
}

// ---- SDL's sound device -------------------------------------------------------------------------------------------------
// Takes what is queued at 48000 frames a second, as a real one does.
struct Device {
    bool open = false, lost = false, none = false;     // none: there is no device on this PC
    int opened = 0, closed = 0;
    double queued = 0.0, most = 0.0;                   // bytes
    int64_t at = 0;
    std::vector<short> got;
    std::mutex mu;
    void play()
    {
        const int64_t t = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        queued -= (double)(t - at) * 0.192;
        if (queued < 0.0) queued = 0.0;
        at = t;
    }
};
static Device& D = *new Device;
extern "C" {
int SDLCALL SDL_InitSubSystem(Uint32 what) { CHECK(what == SDL_INIT_AUDIO, "only the sound part"); return 0; }
Uint32 SDLCALL SDL_WasInit(Uint32) { return 0; }
SDL_Window* SDLCALL SDL_GetKeyboardFocus(void) { return nullptr; }
const char* SDLCALL SDL_GetError(void) { return "none here"; }
SDL_AudioDeviceID SDLCALL SDL_OpenAudioDevice(const char* name, int capture, const SDL_AudioSpec* want, SDL_AudioSpec* have, int changes)
{
    std::lock_guard<std::mutex> lk(D.mu);
    CHECK(!name && !capture && !changes, "the default device, converted by SDL");
    CHECK(want->freq == 48000 && want->format == AUDIO_S16SYS && want->channels == 2 && !want->callback, "48 kHz, 16 bits, two channels");
    CHECK(!D.open, "opened once at a time");
    if (D.none) return 0;
    *have = *want;
    D.open = true; D.lost = false; D.opened++; D.queued = 0.0;
    D.play();
    return 2;
}
void SDLCALL SDL_PauseAudioDevice(SDL_AudioDeviceID, int) {}
void SDLCALL SDL_CloseAudioDevice(SDL_AudioDeviceID) { std::lock_guard<std::mutex> lk(D.mu); CHECK(D.open, "closed while open"); D.open = false; D.closed++; }
SDL_AudioStatus SDLCALL SDL_GetAudioDeviceStatus(SDL_AudioDeviceID) { std::lock_guard<std::mutex> lk(D.mu); return D.lost ? SDL_AUDIO_STOPPED : SDL_AUDIO_PLAYING; }
Uint32 SDLCALL SDL_GetQueuedAudioSize(SDL_AudioDeviceID) { std::lock_guard<std::mutex> lk(D.mu); D.play(); return (Uint32)D.queued; }
int SDLCALL SDL_QueueAudio(SDL_AudioDeviceID id, const void* p, Uint32 n)
{
    std::lock_guard<std::mutex> lk(D.mu);
    CHECK(D.open && id == 2 && n == 1920, "one part of 10 ms to the open device");
    D.play();
    D.queued += n;
    if (D.queued > D.most) D.most = D.queued;
    D.got.insert(D.got.end(), (const short*)p, (const short*)p + n / 2);
    return 0;
}
}

// ---- made-up files ----------------------------------------------------------------------------------------------------------
typedef std::vector<uint8_t> Bytes;
static void le(Bytes& b, size_t at, uint32_t v, int n) { for (int i = 0; i < n; i++) b[at + i] = (uint8_t)(v >> (8 * i)); }
static void be(Bytes& b, uint32_t v, int n = 4) { for (int i = n - 1; i >= 0; i--) b.push_back((uint8_t)(v >> (8 * i))); }

// An .esgx: for each rpm a tone of rpm/30 Hz, coded as PS-ADPCM without prediction. 10080 samples are whole turns for 1000, 3000, 6000.
static Bytes esgx(const std::vector<uint32_t>& rpm)
{
    const uint32_t n = 10080, size = n / 28 * 16;
    Bytes b(0x24 + 16 * rpm.size());
    memcpy(&b[0], "ESGX", 4);
    le(b, 12, (uint32_t)rpm.size(), 4);
    for (size_t i = 0; i < rpm.size(); i++) {
        while (b.size() & 15) b.push_back(0);
        const size_t at = b.size();
        b.resize(at + 0x60 + size);
        le(b, 0x24 + 16 * i, rpm[i], 2);
        le(b, 0x24 + 16 * i + 6, 8000, 2);
        le(b, 0x24 + 16 * i + 8, 4096, 4);
        le(b, 0x24 + 16 * i + 12, (uint32_t)at, 4);
        memcpy(&b[at], "SGXD", 4);
        le(b, at + 4, 0x60, 4);
        memcpy(&b[at + 16], "WAVE", 4);
        b[at + 32 + 8] = 3; b[at + 32 + 9] = 1;
        le(b, at + 32 + 12, 48000, 4);
        le(b, at + 32 + 0x24, 0, 4);
        le(b, at + 32 + 0x28, n, 4);
        le(b, at + 32 + 0x2C, size, 4);
        for (uint32_t k = 0; k < n; k++) {
            const int v = (int)lround(6.0 * sin(6.283185307179586 * rpm[i] / 30.0 * k / 48000.0)) & 15;
            uint8_t& q = b[at + 0x60 + k / 28 * 16 + 2 + k % 28 / 2];
            q = (uint8_t)(k & 1 ? q | v << 4 : q | v);
            b[at + 0x60 + k / 28 * 16] = 1;            // half as loud as it could be
        }
    }
    return b;
}
static Bytes sgd() { Bytes b(0x80); memcpy(&b[0], "SGXD", 4); le(b, 4, 0x40, 4); return b; }

struct Label { const char* text; uint32_t id; };
static Bytes labels(const std::vector<Label>& l)
{
    Bytes b = {'G', 'T', 'I', 'D'}, s;
    be(b, (uint32_t)l.size()); be(b, 0); be(b, 0);
    for (const auto& x : l) { be(b, (uint32_t)s.size()); be(b, x.id); be(s, (uint32_t)strlen(x.text), 2); s.insert(s.end(), x.text, x.text + strlen(x.text)); }
    b.insert(b.end(), s.begin(), s.end());
    return b;
}
static Bytes strings(const std::vector<std::string>& l)
{
    Bytes b = {'G', 'T', 'S', 'T'}, s;
    be(b, (uint32_t)l.size()); be(b, 0); be(b, 0);
    for (const auto& x : l) { be(b, (uint32_t)s.size()); be(s, (uint32_t)x.size() + 1, 2); s.insert(s.end(), x.begin(), x.end()); s.push_back(0); }
    b.insert(b.end(), s.begin(), s.end());
    return b;
}
static Bytes table(const std::vector<std::pair<uint32_t, Bytes>>& rows)   // by row number
{
    Bytes b = {'G', 'T', 'D', 'B', 0, 0, 0, 0}, s;
    be(b, (uint32_t)rows.size()); be(b, (uint32_t)rows[0].second.size());
    for (const auto& r : rows) { be(b, r.first); be(b, (uint32_t)s.size()); s.insert(s.end(), r.second.begin(), r.second.end()); }
    b.insert(b.end(), s.begin(), s.end());
    return b;
}
static Bytes look(uint32_t name) { Bytes b; be(b, name); be(b, 1); return b; }
static Bytes motor(uint32_t sound, int red) { Bytes b; be(b, sound); b.resize(116); b[84] = (uint8_t)(red / 100); return b; }

static void game_files(const char* dir)
{
    const std::string d = dir;
    s_files[d + "GENERIC_CAR.idi"] = labels({{"test_one", 7}, {"tesla_test", 9}, {"no_engine", 11}, {"no_name", 12}});
    s_files[d + "VARIATION.dbt"] = table({{7, look(1)}, {9, look(2)}, {11, look(1)}, {12, look(3)}});
    s_files[d + "UnistrDB.sdb"] = strings({"Some words", "00010001", "00020002", "Deep Blue"});
    s_files[d + "ENGINE.idi"] = labels({{"en_test_one_a", 100}, {"en_tesla_test_a", 101}, {"en_no_name", 102}});
    s_files[d + "ENGINE.dbt"] = table({{100, motor(12345, 8000)}, {101, motor(54321, 14000)}, {102, motor(1, 7000)}});
    s_files["carsound/engine/12345.esgx"] = esgx({1000, 3000, 6000});
    s_files["carsound/normal0/12345.esgx"] = esgx({1000, 3000, 6000});
    s_files["carsound/start/12345.sgd"] = sgd();
    s_files["carsound/engine/54321.esgx"] = esgx({3000, 6000});
}

// ---- the sound, by itself ------------------------------------------------------------------------------------------------------
static double tone(RevLayer& l, double rpm)            // Hz, by how often it goes from well below zero to well above it
{
    int ups = 0, first = 0, last = 0;
    bool low = false;
    for (int i = 0; i < 48000; i++) {
        const float v = l.next(rpm);
        if (v < -0.1f) low = true;
        else if (low && v > 0.1f) { low = false; if (!ups++) first = i; last = i; }
    }
    return ups > 1 ? 48000.0 * (ups - 1) / (last - first) : 0.0;
}
struct Heard { float most = 0.0f; double sum = 0.0; bool fine = true; int n = 0; float loud() const { return n ? (float)sqrt(sum / n) : 0.0f; } };
static Heard run(RevEngine& e, double s, float pedal, bool stop = false, double* top = nullptr)
{
    Heard h;
    float b[480];
    for (int i = 0; i < (int)(s * 100.0); i++) {
        e.play(b, 480, pedal, stop);
        for (float v : b) { h.fine &= v == v && v >= -1.0f && v <= 1.0f; h.most = fabsf(v) > h.most ? fabsf(v) : h.most; h.sum += (double)v * v; h.n++; }
        if (top && e.rpm > *top) *top = e.rpm;
    }
    return h;
}

static void sounds()
{
    const Bytes b = esgx({1000, 3000, 6000});
    auto l = rev_loops(b);
    CHECK(l.size() == 3 && l[0].key == 1000.0 && l[2].key == 6000.0, "%zu recordings", l.size());
    for (const auto& x : l) CHECK(x.from == 0 && x.to == 10080 && x.pcm.size() == 10080 && x.vol == 0.5f, "a recording's loop: %u to %u of %zu, %.2f", x.from, x.to, x.pcm.size(), x.vol);
    RevLayer layer;
    layer.set(rev_loops(b));
    for (double rpm : {500.0, 1000.0, 2000.0, 3000.0, 4500.0, 6000.0, 7500.0}) {
        const double hz = tone(layer, rpm);
        CHECK(fabs(hz - rpm / 30.0) < 0.5, "%.0f rpm is a note of %.1f Hz, not %.1f", rpm, rpm / 30.0, hz);
    }
    // cut off anywhere, and with any byte of its heads changed: fewer recordings or none, never a read outside (run with a checker to see that)
    for (size_t n = 0; n < b.size(); n += n < 0x200 ? 1 : 97) rev_loops(Bytes(b.begin(), b.begin() + n));
    for (size_t i = 0; i < 0x54 + 0x60; i++)
        for (int v : {0, 1, 0x7F, 0xFF}) { Bytes c = b; c[i] = (uint8_t)v; RevEngine e; if (e.set(rev_loops(c), {}, 8000.0)) { e.start(); run(e, 0.1, 1.0f); } }

    RevEngine e;
    CHECK(!e.set({}, {}, 8000.0), "no recordings, no engine");
    CHECK(e.set(rev_loops(b), rev_loops(b), 8000.0) && e.red == 8000.0 && e.idle == 1000.0, "limit %.0f, idle %.0f", e.red, e.idle);
    CHECK(run(e, 0.1, 1.0f).most == 0.0f, "silent before it is started");
    e.start();
    Heard h = run(e, 2.5, 0.0f);
    CHECK(h.fine && h.loud() > 0.01f && fabs(e.rpm - e.idle) < 60.0, "it idles at %.0f (%.0f), loudness %.3f", e.rpm, e.idle, h.loud());
    const float idles = run(e, 0.5, 0.0f).loud();
    double top = 0.0;
    h = run(e, 2.0, 1.0f, false, &top);
    CHECK(h.fine && top > 7900.0 && top < 8200.0, "flat out it gets to %.0f of 8000", top);
    CHECK(h.loud() > 1.5f * idles, "flat out it is louder: %.3f, idle %.3f", h.loud(), idles);
    run(e, 3.0, 0.0f);
    CHECK(fabs(e.rpm - e.idle) < 60.0, "back at idle: %.0f", e.rpm);
    run(e, 1.5, 0.0f, true);
    CHECK(!e.on && e.rpm == 0.0 && run(e, 0.1, 1.0f).most == 0.0f, "stopped it is silent");

    // with the game's recording of a start
    std::vector<float> ac3(30u * 48000);
    ac3.resize((size_t)ps3_ffmpeg_ac3_mono(nullptr, 0, ac3.data(), ac3.size()));
    e.first.set(ac3);
    CHECK(e.first.fires >= 48000 * 0.6 && e.first.fires <= 48000 * 0.8, "it fires after %.2f s", e.first.fires / 48000.0);
    e.start();
    h = run(e, 0.5, 0.0f);
    CHECK(h.fine && h.loud() > 0.005f && e.rpm == 0.0, "the starter turns: %.3f, %.0f rpm", h.loud(), e.rpm);
    h = run(e, 5.0, 0.0f);
    CHECK(h.fine && !e.starts && fabs(e.rpm - e.idle) < 60.0, "then the engine itself idles: %.0f rpm", e.rpm);
    e.first.set(std::vector<float>(1000, 0.5f));
    CHECK(e.first.pcm.empty(), "too short a start isn't one");

    RevEngine m;
    CHECK(m.set_motor(rev_loops(esgx({3000, 6000})), {}, 14000.0) && fabs(m.red - 6900.0) < 1.0, "an electric motor: no higher than it was recorded, %.0f", m.red);
    m.start();
    CHECK(run(m, 0.5, 0.0f).most < 0.001f, "silent off the trigger");
    h = run(m, 3.0, 1.0f);
    CHECK(h.fine && h.loud() > 0.01f && m.rpm > 6700.0 && m.rpm <= 6900.0, "and %.0f rpm at the top, %.3f", m.rpm, h.loud());

    // the grips: at most 25 changes a second but for a fall to nothing, never more than the strongest
    RevSend g;
    int was = 0, changes = 0;
    for (uint64_t ms = 1000; ms < 3000; ms += 10) {
        const int v = g.engine((double)(ms - 1000) / 2000.0, 1.0f, ms > 2500 && ms / 75 % 2, false, ms);
        CHECK(v >= 0 && v <= RevSend::kHit, "level %d", v);
        changes += v != was;
        was = v;
    }
    CHECK(changes > 5 && changes < 60, "%d changes in two seconds", changes);
    CHECK(g.engine(0.0, 0.0f, false, true, 3100) == 0, "stopped: still");

    // one part for the device
    std::vector<float> mono(kPart, 3.0f);
    std::vector<short> out(kPart * 2);
    float loud = 1.0f;
    rev_part(mono.data(), 1.0f, &loud, out.data());
    const short want = rev_mute() ? 0 : 32767;
    CHECK(out[0] == want && out[kPart * 2 - 1] == want, "too loud is as loud as it goes: %d", out[0]);
    mono.assign(kPart, NAN);
    out.assign(kPart * 2, 77);
    rev_part(mono.data(), 1.0f, &loud, out.data());
    if (rev_mute()) { bool zero = true; for (short v : out) zero &= !v; CHECK(zero, "PS3_MUTE: zeros, whatever comes in"); }
}

static void lists()
{
    game_files("x/");
    std::vector<uint8_t> f[kRevFiles];
    for (int i = 0; i < kRevFiles; i++) f[i] = s_files[std::string("x/") + kRevDb[i]];
    const std::string l = rev_list(f);
    CHECK(l == "00010001\t12345\t8000\ttest_one\n00020002\t54321\t14000\ttesla_test\n", "the list of cars:\n%s", l.c_str());
    const RevCars cars = rev_cars("# model, sound, limit, label\n" + l + "broken line\n# Made from the game's files: x\n");
    CHECK(cars.size() == 2 && cars.at("00010001").sound == 12345 && cars.at("00010001").red == 8000.0, "%zu cars", cars.size());
    const RevCar* c = rev_car(cars, "00010001_rm_2");
    CHECK(c && c->label == "test_one", "a variant's car is the car");
    c = rev_car(cars, "0002000212");
    CHECK(c && rev_electric(*c), "the electric one");
    CHECK(!rev_car(cars, "00990099"), "one that isn't in it");
    for (int i = 0; i < kRevFiles; i++)                // files cut off: a shorter list or none
        for (size_t n = 0; n < f[i].size(); n++) {
            std::vector<uint8_t> g[kRevFiles];
            for (int k = 0; k < kRevFiles; k++) g[k] = k == i ? Bytes(f[k].begin(), f[k].begin() + n) : f[k];
            rev_list(g);
        }
}

// ---- the pages ------------------------------------------------------------------------------------------------------------------
struct Layout { const char* name; uint32_t opacity, vis_word, vis_bit, unit_shift; TextKind text; };
static const Layout kLayouts[] = {{"1.00", 0x114, 0x140, 0x20000, 12, OLD_TEXT}, {"2.11", 0x6C, 0x10C, 0x4000, 17, GCC_TEXT}, {"Asia 2.01", 0x6C, 0x104, 0x4000, 17, GCC_TEXT}};
static const Layout* L;
static const uint32_t HEAP = 0x60000000u;
static uint32_t s_top = HEAP + 0x1000, s_data = 0x01000000u;
static std::map<std::string, uint32_t> s_vt;

static void wf(uint32_t ea, float f) { uint32_t u; memcpy(&u, &f, 4); wr32(ea, u); }
static uint32_t class_table(const std::string& cls)
{
    uint32_t& vt = s_vt[cls];
    if (vt) return vt;
    const uint32_t name = s_data, ti = name + 64;
    strcpy((char*)vm_base + name, (std::to_string(cls.size()) + cls).c_str());
    s_data += 80;
    wr32(ti + 4, name);
    wr32(ti + 8, ti);
    return vt = ti + 12;
}
// parts: its box is in parts of its parent's, as the scripts may give it
static uint32_t make(const char* cls, uint32_t parent, float x, float y, float w, float h, bool parts = false)
{
    const uint32_t e = s_top;
    s_top += 0x400;
    memset(vm_base + e, 0, 0x400);
    wr32(e, class_table(cls));
    const float v[4] = {parts ? x / 1920.0f : x, parts ? y / 1080.0f : y, parts ? w / 1920.0f : w, parts ? h / 1080.0f : h};
    for (int i = 0; i < 4; i++) wf(e + s_p.box + 4 * i, v[i]);
    wf(e + L->opacity, 1.0f);
    wr32(e + L->vis_word, L->vis_bit);
    if (strstr(cls, "Box") || strstr(cls, "Composite") || strstr(cls, "RootWindow")) wr32(e + s_p.self, e);
    if (strstr(cls, "SceneFace")) {                    // its scene; the list of commands 1.00 has in it
        const uint32_t scene = s_top;
        s_top += 0x400;
        memset(vm_base + scene, 0, 0x400);
        wr32(e + s_scene.scene, scene);
    }
    if (parent) {
        wr32(e + kParent, parent);
        uint32_t q = rd32(parent + s_p.first);
        if (!q) wr32(parent + s_p.first, e);
        else { while (rd32(q + kNext)) q = rd32(q + kNext); wr32(q + kNext, e); }
    }
    return e;
}
static void show(uint32_t w, bool on) { wr32(w + L->vis_word, on ? L->vis_bit : 0); }
static void fade(uint32_t w, float v) { wf(w + L->opacity, v); }

static void layout(const Layout& l)
{
    L = &l;
    for (const Places& p : kPlaces) if (p.vis_word == l.vis_word) s_p = p;
    s_opacity = l.opacity;
    s_vis_bit = l.vis_bit;
    s_scene = {0x11000, 0x11100, 0x01234560, l.text == OLD_TEXT ? 0x2B0u : l.vis_word == 0x104 ? 0x21Cu : 0x224u, l.text};
    s_toc.store(0x01234560);
    s_top = HEAP + 0x1000;
}
// What the game's function reads of the text it is given.
static std::string text_of(uint32_t str, TextKind kind)
{
    const uint32_t at = kind == GCC_TEXT ? rd32(str) : rd32(str + 0x18) > 15 ? rd32(str + 4) : str + 4;
    const std::string s = (const char*)vm_base + at;
    if (kind == OLD_TEXT) CHECK(rd32(str + 0x14) == s.size(), "its length");
    return s;
}

struct Dealer { uint32_t page, one, list, scene; };
static Dealer dealer(bool parts = false)               // CarDealerRoot
{
    Dealer d;
    d.page = make("mRootWindow", 0, 0, 0, 1920, 1080);
    d.scene = make("mSceneFace", d.page, 0, 0, 1920, 1080, parts);
    make("mTextFace", d.page, 72, 15, 768, 112, parts);
    d.one = make("mVBox", d.page, 0, 0, 1920, 1080, parts);
    make("mImageFace", d.one, 0, 944, 1920, 136);
    make("mVBox", d.one, 46, 620, 516, 216);
    d.list = make("mSBox", d.page, 0, 0, 1920, 1080, parts);
    make("mImageFace", d.list, 99, 130, 192, 108);
    return d;
}
struct Used { uint32_t page, list, specs, scene; };
static Used used()                                     // UsedCarDealerRoot
{
    Used u;
    u.page = make("mRootWindow", 0, 0, 0, 1920, 1080);
    make("mTextFace", u.page, 200, 44, 580, 84);
    u.scene = make("mSceneFace", u.page, 0, 0, 1920, 1080);
    u.list = make("mComposite", u.page, 0, 0, 1920, 1080);
    make("mVBox", u.list, 74, 209, 1774, 636);
    u.specs = make("mSBox", u.page, 0, 0, 1920, 1080);
    make("mMBox", u.specs, 170, 211, 980, 186);
    return u;
}
struct Own { uint32_t page, scene, hidden; };
static Own own()                                       // CarDetailPopup
{
    Own o;
    o.page = make("mRootWindow", 0, 0, 0, 1920, 1080);
    o.scene = make("mSceneFace", o.page, 0, 0, 1920, 1080);
    o.hidden = make("mSceneFaceForCapture", o.page, 0, 0, 1920, 1080);
    show(o.hidden, false);
    make("mVBox", o.page, 1400, 140, 460, 552);
    make("mImageFace", o.page, 0, 944, 1920, 136);
    return o;
}

// Draws a page with the engine running (or not) and says what command came of it; "none" when the page isn't one with a car on show.
static std::string drawn(uint32_t page, bool runs, uint32_t* scene = nullptr)
{
    std::string got;
    s_call = [&](uint32_t code, uint32_t toc, uint32_t sc, uint32_t str, ppu_context* c) {
        CHECK(code == s_scene.code && toc == s_scene.toc, "the command function and its table");
        CHECK((uint32_t)c->gpr[1] == 0x0FDFFD00u && rd32((uint32_t)c->gpr[1] + 4) == 0x0FE00000u, "a frame of its own under the caller's");
        got = text_of(str, s_scene.text);
        if (scene) *scene = sc;
    };
    s_rev_runs.store(runs ? now_ms() : 0);
    nap(45);                                           // a command at most every 40 ms
    s_known_page = false;
    dealer_page(s_ctx, page);
    used_page(s_ctx, page);
    own_car_page(s_ctx, page);
    CHECK(s_ctx->gpr[1] == 0x0FE00000u, "the caller's stack pointer is back");
    return s_known_page ? got : "none";
}

static void pages()
{
    for (const Layout& l : kLayouts) {
        layout(l);
        for (bool parts : {false, true}) {
            const Dealer d = dealer(parts);
            uint32_t sc = 0;
            CHECK(drawn(d.page, false) == "", "%s: the dealership, no engine", l.name);
            CHECK(drawn(d.page, true, &sc) == "setCarLampMode lowbeam car1" && sc == rd32(d.scene + s_scene.scene), "%s: the dealership, lamps on", l.name);
            CHECK(drawn(d.page, true) == "", "%s: once", l.name);
            CHECK(drawn(d.page, false) == "setCarLampMode auto car1", "%s: and off", l.name);
            fade(d.one, 0.0f);
            CHECK(drawn(d.page, false) == "", "%s: the list of cars", l.name);
            fade(d.list, 0.0f);
            CHECK(drawn(d.page, false) == "none", "%s: the makes", l.name);
        }
        const Used u = used();
        CHECK(drawn(u.page, false) == "none", "%s: the used car dealer's list", l.name);
        fade(u.list, 0.3f);
        CHECK(drawn(u.page, true) == "setCarLampMode lowbeam car0", "%s: a used car", l.name);
        CHECK(drawn(u.page, false) == "setCarLampMode auto car0", "%s: and off", l.name);
        show(u.scene, false);
        CHECK(drawn(u.page, false) == "none", "%s: its view is hidden", l.name);
        const Own o = own();
        { std::lock_guard<std::mutex> lk(s_mu); s_set["GT5_REVS_LIGHTS"] = "high"; }
        CHECK(drawn(o.page, true) == "setCarLampMode highbeam", "%s: the player's own car", l.name);
        CHECK(drawn(o.page, false) == "setCarLampMode auto", "%s: and off", l.name);
        { std::lock_guard<std::mutex> lk(s_mu); s_set["GT5_REVS_LIGHTS"] = "0"; }
        CHECK(drawn(o.page, true) == "", "%s: without the lamps", l.name);
        { std::lock_guard<std::mutex> lk(s_mu); s_set.erase("GT5_REVS_LIGHTS"); }
        show(o.scene, false);
        CHECK(drawn(o.page, false) == "none", "%s: only the picture-taking view", l.name);
        // something else with a 3D view: a page like the garage's, and one whose widgets point at each other
        const uint32_t p = make("mRootWindow", 0, 0, 0, 1920, 1080);
        make("mSceneFace", p, 0, 0, 1920, 1080);
        make("mVBox", p, 46, 620, 516, 216);
        CHECK(drawn(p, true) == "none", "%s: another page", l.name);
        page_log(p);
        const uint32_t loop = make("mVBox", p, 0, 0, 1920, 1080), in = make("mVBox", loop, 1, 2, 3, 4);
        wr32(in + kNext, in);
        CHECK(drawn(p, true) == "none", "%s: a list without an end", l.name);
        s_call = nullptr;
    }
}

// ---- a visit to the dealership ---------------------------------------------------------------------------------------------------
static void visit()
{
    const bool mute = rev_mute();
    layout(kLayouts[1]);
    game_files("specdb/GT5_JP3010/");
    { std::lock_guard<std::mutex> lk(s_mu); s_set["GT5_REVS"] = "1"; s_set["GT5_REVS_VOLUME"] = "100"; s_asked.clear(); }
    s_call = [&](uint32_t, uint32_t, uint32_t, uint32_t str, ppu_context*) { std::lock_guard<std::mutex> lk(s_mu); s_commands.push_back(text_of(str, GCC_TEXT)); };
    s_rev_runs.store(0);
    const Dealer d = dealer();
    // the page drawn 60 times a second until something is so, or the time is up
    const auto wait = [&](double most, int trigger, bool draw, const std::function<bool()>& until) {
        { std::lock_guard<std::mutex> lk(s_mu); s_trigger = trigger; }
        for (const int64_t t = now_ms(); now_ms() - t < (int64_t)(most * 1000.0);) {
            if (draw) gt5_showcar_page(s_ctx, d.page);
            if (until && until()) return true;
            nap(16);
        }
        return !until;
    };
    const auto said = [&](const char* c) { return [c] { std::lock_guard<std::mutex> lk(s_mu); return !s_commands.empty() && s_commands.back() == c; }; };
    const auto asked = [&](const char* p) { return [p] { std::lock_guard<std::mutex> lk(s_mu); for (const auto& a : s_asked) if (a == p) return true; return false; }; };
    const auto opened = [&] { std::lock_guard<std::mutex> lk(D.mu); return D.open; };

    gt5_showcar_path_seen("car/hq/00010001/body");
    gt5_showcar_path_seen("car/race/00990099");
    CHECK(wait(10, 0, true, asked("carsound/start/12345.sgd")), "the car's files are asked for");
    wait(0.5, 0, true, nullptr);
    CHECK(!opened(), "no sound device before there is something to hear");
    {
        std::lock_guard<std::mutex> lk(s_mu);
        CHECK(s_asked.size() == 8 && s_asked[0] == "specdb/GT5_JP3010/GENERIC_CAR.idi", "the database once, then the car: %zu files", s_asked.size());
    }
    CHECK(wait(10, 255, true, said("setCarLampMode lowbeam car1")), "the trigger: it starts and its lamps come on");
    CHECK(opened(), "through the sound device");
    wait(1.5, 255, true, nullptr);
    { std::lock_guard<std::mutex> lk(s_mu); CHECK(s_feel_most >= 95, "the grips feel the limit: %d", s_feel_most); }

    // the device goes away; then there is none; then one again
    { std::lock_guard<std::mutex> lk(D.mu); D.lost = true; }
    CHECK(wait(5, 255, true, [&] { std::lock_guard<std::mutex> lk(D.mu); return D.open && !D.lost; }), "the device lost: the default one is opened again");
    { std::lock_guard<std::mutex> lk(D.mu); D.lost = D.none = true; }
    CHECK(wait(5, 255, true, said("setCarLampMode auto car1")), "no device at all: the engine and the lamps are off");
    { std::lock_guard<std::mutex> lk(D.mu); D.none = false; }
    CHECK(wait(8, 255, true, said("setCarLampMode lowbeam car1")), "one again: the trigger starts it");

    // another car comes on show: the old one dies away, the new one's files are loaded, by the same thread
    gt5_showcar_path_seen("car/hq/00020002");
    CHECK(wait(5, 0, true, said("setCarLampMode auto car1")), "another car: the lamps are off");
    CHECK(wait(5, 0, true, asked("carsound/engine/54321.esgx")), "its files are asked for");
    wait(0.4, 0, true, nullptr);
    CHECK(wait(5, 255, true, said("setCarLampMode lowbeam car1")), "the electric one");
    wait(0.5, 255, true, nullptr);
    for (int i = 0; i < 6; i++) {                       // through the cars, back and forth
        gt5_showcar_path_seen(i & 1 ? "car/hq/00020002" : "car/hq/00010001");
        wait(1.0, 0, true, nullptr);
    }
    CHECK(wait(5, 255, true, said("setCarLampMode lowbeam car1")), "and it starts again");

    // the page is left
    CHECK(wait(5, 255, false, [&] { return !opened(); }), "the page left: the device is closed");
    { std::lock_guard<std::mutex> lk(s_mu); CHECK(s_feel == 0, "the grips are still: %d", s_feel); CHECK(s_threads == 1, "one thread of the game's for all of it, not %d", s_threads); }
    std::lock_guard<std::mutex> lk(D.mu);
    CHECK(D.most <= 5 * 1920.0 + 1.0, "at most 50 ms ahead: %.1f ms", D.most / 192.0);
    CHECK(D.opened == D.closed, "opened %d times, closed %d times", D.opened, D.closed);
    size_t loud = 0, both = 0;
    for (size_t i = 0; i + 1 < D.got.size(); i += 2) { loud += D.got[i] != 0 || D.got[i + 1] != 0; both += D.got[i] == D.got[i + 1]; }
    CHECK(D.got.size() > 96000 * 3, "%.1f s of sound", D.got.size() / 96000.0);
    CHECK(both == D.got.size() / 2, "the same left and right");
    if (mute) CHECK(loud == 0, "PS3_MUTE: %zu of %zu frames are not zero", loud, D.got.size() / 2);
    else CHECK(loud > D.got.size() / 10, "it is heard: %zu of %zu frames", loud, D.got.size() / 2);
    printf("  a visit: %.1f s of sound in %d goes, at most %.1f ms ahead, %s\n", D.got.size() / 96000.0, D.opened, D.most / 192.0, mute ? "all zeros" : "heard");
}

// ---- the game's own program ------------------------------------------------------------------------------------------------------
#include "ppc_run.h"
struct Known { int rel; uint32_t method, code, toc, scene, inner; TextKind text; };   // inner: what gets scene + 0x40 and the characters
static const Known kKnown[] = {
    {GT5_REL_EU100, 0x0003AA98, 0x00034118, 0x01846AF0, 0x2B0, 0x001939CC, OLD_TEXT}, {GT5_REL_AS100, 0x0003AA9C, 0x0003411C, 0x01846AF0, 0x2B0, 0x001939D0, OLD_TEXT},
    {GT5_REL_AS201, 0x0003E7A4, 0x000344FC, 0x019DE220, 0x21C, 0x001D4104, GCC_TEXT}, {GT5_REL_211, 0x000366B0, 0x00030740, 0x017727C8, 0x224, 0x001A03A8, GCC_TEXT},
    {GT5_REL_217, 0x000366A8, 0x00030738, 0x017727E0, 0x224, 0x001A0508, GCC_TEXT}};
static const Known* K;
static uint32_t s_inner_scene;
static std::string s_inner_text;
static bool ppc_enter(uint32_t to, ppu_context* c)
{
    if (to == K->inner) { s_inner_scene = (uint32_t)c->gpr[3]; s_inner_text = (const char*)vm_base + (uint32_t)c->gpr[4]; }
    if (to == K->inner && K->text == GCC_TEXT) return true;
    if (rd(to) == 0x39800000u) { c->gpr[3] = 0; return true; }   // li r12,0: a function of the console's (the list's lock)
    return false;
}
static bool ppc_syscall(ppu_context*) { return false; }

static bool load(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    Bytes b;
    unsigned char part[65536];
    for (size_t n; (n = fread(part, 1, sizeof part, f)) > 0;) b.insert(b.end(), part, part + n);
    fclose(f);
    const auto get = [&](size_t o, int k) { uint64_t v = 0; for (int i = 0; i < k; i++) v = v << 8 | b[o + i]; return v; };
    if (b.size() < 64 || get(0, 4) != 0x7F454C46) return false;
    for (int i = 0; i < (int)get(56, 2); i++) {
        const size_t p = (size_t)get(32, 8) + 56 * i;
        if (get(p, 4) == 1 && get(p + 32, 8)) memcpy(vm_base + (uint32_t)get(p + 16, 8), &b[(size_t)get(p + 8, 8)], (size_t)get(p + 32, 8));
    }
    return true;
}

static void program(const char* path)
{
    if (!load(path)) { CHECK(false, "can't read %s", path); return; }
    const int rel = gt5_find_release();
    for (const Known& k : kKnown) if (k.rel == rel) K = &k;
    CHECK(K, "a release this test knows: %s", gt5_find_release_name());
    if (!K) return;
    const Layout& l = kLayouts[K->text == OLD_TEXT ? 0 : rel == GT5_REL_AS201 ? 2 : 1];
    s_hooked = false;
    CHECK(!gt5_showcar_start(l.opacity, l.vis_word, l.vis_bit) && !gt5_showcar_found(), "a build without the file hook: off");
    s_hooked = true;
    const int64_t t = now_ms();
    CHECK(gt5_showcar_start(l.opacity, l.vis_word, l.vis_bit) && gt5_showcar_found(), "found in %s", gt5_find_release_name());
    printf("%s: method %08X, command function %08X (table %08X), scene at +0x%X, %s; %d ms\n", gt5_find_release_name(), s_scene.method, s_scene.code, s_scene.toc,
           s_scene.scene, s_scene.text == OLD_TEXT ? "the older string" : "gcc's string", (int)(now_ms() - t));
    CHECK(s_scene.method == K->method && s_scene.code == K->code && s_scene.toc == K->toc && s_scene.scene == K->scene && s_scene.text == K->text, "as read in its code");
    for (const char* w : {"setCarLampMode", "lowbeam", "highbeam", "auto"}) CHECK(gt5_find_string(w, 0), "the word %s", w);
    CHECK(gt5_find_vtable("N6GTMENU10mSceneFaceE"), "the view's class");

    L = &l;
    s_call = [&](uint32_t code, uint32_t toc, uint32_t scene, uint32_t str, ppu_context* c) {
        ppu_context& r = *s_ctx;
        const ppu_context keep = r;
        r.gpr[2] = toc; r.gpr[3] = scene; r.gpr[4] = str; r.gpr[5] = 1;
        r.lr = 0x10200;
        ppc_call(code, &r);
        r = keep;
        (void)c;
    };
    const Dealer d = dealer();
    const uint32_t scene = rd32(d.scene + s_scene.scene), list = HEAP + 0x100000;
    wr32(scene + 0x40 + 0x2C0 + 4, list);               // 1.00: where the scene's list of commands is
    for (int i = 0; i < 130; i++) {
        const char* const text = i & 1 ? "setCarLampMode auto car1" : "setCarLampMode lowbeam car1";
        s_inner_text.clear();
        CHECK(scene_command(s_ctx, d.scene, text) && !ppc_stop, "the game's function ran");
        CHECK(s_inner_scene == scene + 0x40 && s_inner_text == text, "it hands on \"%s\"", s_inner_text.c_str());
        if (K->text != OLD_TEXT || i > 126) continue;   // 1.00: and there it is in the list of 128, while that has room
        const uint32_t ring = list + 0x10;
        CHECK(!strcmp((const char*)vm_base + ring + 0x100 * i + 4, text) && rd32(ring + 0x8004) == (uint32_t)(i + 1) % 128, "number %d in the scene's list: \"%.40s\"", i,
              (const char*)vm_base + ring + 0x100 * i + 4);
    }
    CHECK(scene_command(s_ctx, d.scene, "setCarLampMode auto"), "without a name");
    CHECK(s_inner_text == "setCarLampMode auto", "without a name: \"%s\"", s_inner_text.c_str());
    CHECK(!scene_command(s_ctx, HEAP + 0x200000, "x"), "a view without a scene gets nothing");
}

int main(int argc, char** argv)
{
    const char* const m = getenv("PS3_MUTE");
    const bool mute = (argc > 1 && !strcmp(argv[1], "mute")) || m;
#ifdef _WIN32
    _putenv_s("PS3_MUTE", mute ? "1" : "");
    vm_base = (unsigned char*)VirtualAlloc(nullptr, 0x61000000, MEM_RESERVE, PAGE_READWRITE);
    if (!vm_base || !VirtualAlloc(vm_base + 0x10000, 0x02000000, MEM_COMMIT, PAGE_READWRITE) || !VirtualAlloc(vm_base + 0x0F000000, 0x1000000, MEM_COMMIT, PAGE_READWRITE) ||
        !VirtualAlloc(vm_base + HEAP, 0x01000000, MEM_COMMIT, PAGE_READWRITE)) return 2;
    timeBeginPeriod(1);
#else
    if (mute) setenv("PS3_MUTE", "1", 1); else unsetenv("PS3_MUTE");
    vm_base = (unsigned char*)mmap(nullptr, 0x61000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (vm_base == MAP_FAILED) return 2;
#endif
    s_ctx = (ppu_context*)calloc(1, sizeof(ppu_context) + 64);
    s_ctx = (ppu_context*)(((uintptr_t)s_ctx + 63) & ~(uintptr_t)63);
    s_ctx->gpr[1] = 0x0FE00000u;
    if (argc > 1 && !mute) program(argv[1]);
    else {
        sounds();
        lists();
        if (!mute) pages();
        visit();
    }
    printf("%d checks, %d wrong\n", s_checks, s_bad);
    fflush(stdout);
    return s_bad ? 1 : 0;                                // the two threads still wait and sleep: the program ends all the same
}
