# Films

GT TV, the opening, recording. 10 files, 133 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [gt5\_black\_video.h](#gt5_black_videoh) | Four seconds of black, 320 x 192, and of silence, as an MP4 file made here. The phone dashboard plays it |
| [gt5\_rec\_dx12.cpp](#gt5_rec_dx12cpp) | The video recorder (see gt5\_rec\_dx12.h). |
| [gt5\_rec\_dx12.h](#gt5_rec_dx12h) | The video recorder: the finished picture (Direct3D 12) while a recording runs, one folder per recording, handed on by a thread of its own. |
| [gt5\_rec\_key.h](#gt5_rec_keyh) | The recording's start and stop, for whichever renderer takes its pictures (gt5\_menu\_dx12.cpp, gt5\_menu\_vk.cpp) |
| [gt5\_rec\_mux.h](#gt5_rec_muxh) | What the video recorder (gt5\_rec\_dx12.cpp) sends FFmpeg, and the times in it. No Windows here: the stand-alone test takes it in as it is. |
| [gt5\_rec\_ring.h](#gt5_rec_ringh) | The last seconds of a race, compressed, in memory: FFmpeg writes an MPEG transport stream into a pipe, and this keeps its newest part and cuts pieces out of ... |
| [gt5\_rec\_small.h](#gt5_rec_smallh) | The window's picture made smaller on the graphics card before it is read back (Direct3D 12) |
| [gt5\_rec\_vk.cpp](#gt5_rec_vkcpp) | The video recorder's pictures with Vulkan (see gt5\_rec\_vk.h). |
| [gt5\_rec\_vk.h](#gt5_rec_vkh) | The video recorder's pictures on the Vulkan renderer: what record() of gt5\_rec\_dx12.h is for Direct3D 12. |
| [gt5\_rec\_yuv.h](#gt5_rec_yuvh) | A picture of red, green, blue bytes as the brightness and colour planes every video encoder wants (I420, HD video's BT.709 at limited range). |

## gt5_black_video.h

[GT5/src/gt5\_black\_video.h](../../GT5/src/gt5_black_video.h), 159 lines, tried by [test\_black\_video.cpp](../../GT5/linux/test_black_video.cpp)

Four seconds of black, 320 x 192, and of silence, as an MP4 file made here. The phone dashboard plays it: a phone keeps its screen on while a video runs (an iPhone only for one with a sound track), and a page on a home network's address may not ask for that in any other way.

Every picture is the same H.264 key picture: the first block says "black" outright (I\_PCM), each of the others takes the colour of its neighbours and adds nothing. The sound is AAC, the same four bytes of nothing over and over. No game and no files in here; linux/test\_black\_video.cpp writes one out.

- [`blackvideo::Bits::put(uint32_t v, int bits)`](../../GT5/src/gt5_black_video.h#L25)
- [`blackvideo::Bits::ue(uint32_t v)`](../../GT5/src/gt5_black_video.h#L33): the standard's Exp-Golomb number
- [`blackvideo::Bits::end()`](../../GT5/src/gt5_black_video.h#L40)
- [`blackvideo::unit(int kind, const Bits& x)`](../../GT5/src/gt5_black_video.h#L44): One unit of the stream: its kind, then its bytes with a 3 put in wherever two zeros would come before a 0 to 3.
- [`blackvideo::sps()`](../../GT5/src/gt5_black_video.h#L56)
- [`blackvideo::pps()`](../../GT5/src/gt5_black_video.h#L67)
- [`blackvideo::picture(int number)`](../../GT5/src/gt5_black_video.h#L77)
- [`blackvideo::n32(uint32_t v)`](../../GT5/src/gt5_black_video.h#L97)
- [`blackvideo::n16(uint32_t v)`](../../GT5/src/gt5_black_video.h#L98)
- [`blackvideo::words(std::initializer_list<uint32_t> l)`](../../GT5/src/gt5_black_video.h#L99)
- [`blackvideo::box(const char* name, const std::string& in)`](../../GT5/src/gt5_black_video.h#L100)
- [`blackvideo::mp4()`](../../GT5/src/gt5_black_video.h#L102)
- [`blackvideo::base64(const std::string& s)`](../../GT5/src/gt5_black_video.h#L144)

## gt5_rec_dx12.cpp

[GT5/src/menu/gt5\_rec\_dx12.cpp](../../GT5/src/menu/gt5_rec_dx12.cpp), 1461 lines

The video recorder (see gt5\_rec\_dx12.h).

While a recording runs, the picture the window gets is copied into a read-back buffer of its own, on the list the menu's file sends anyway (the same place the screenshot key takes its picture, gt5\_shot\_dx12.cpp), or with frame generation on the renderer's own list, once per tick of the recording's frame rate (GT5\_REC\_FPS, 60). Everything slow happens on a thread of its own: it waits for the GPU, reads the buffer and hands the picture on. The game's frame pays for the copy only.

In the log: `[rec]`

- [`gt5rec::piece_out(unsigned id, bool ok, const std::wstring& file, double from, double to)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L147)
- [`gt5rec::sound_tap(const float* stereo, unsigned frames, double heard_in_s)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L158)
- [`gt5rec::trans(ID3D12GraphicsCommandList* l, ID3D12Resource* rsrc, D3D12_RESOURCE_STATES from, ...)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L166)
- [`gt5rec::utf8(const std::wstring& w)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L178)
- [`gt5rec::repeat_say(unsigned n)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L188): Ticks that got the previous picture again: said at the first, the 10th, the 100th and every 1000th.
- [`gt5rec::fail_say()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L197)
- [`gt5rec::write_png(IWICImagingFactory* fac, const std::filesystem::path& file, const uint8_t* bgr, ...)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L209): Rows of blue, green, red bytes (no alpha) as a PNG, with the thread's own factory
- [`gt5rec::link_or_copy(const std::wstring& from, const std::wstring& to)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L251): The previous picture's file once more under the next number: a hard link (no room taken), or a copy where the disk has no hard links (FAT32, exFAT).
- [`gt5rec::env_w(const wchar_t* name)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L259)
- [`gt5rec::is_file(const std::filesystem::path& p)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L266)
- [`gt5rec::find_ffmpeg()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L274): ffmpeg.exe: GT5\_REC\_FFMPEG; else the install's own, \<install\>\\ffmpeg\\\<build\>\\bin\\ffmpeg.exe, where \<install\> holds the GT5 folder (the game's working folder, and the folder above build\\gt5.exe's); else one on the PATH.
- [`gt5rec::encoder_chain(const std::wstring& codec, bool ring, const char* out[4])`](../../GT5/src/menu/gt5_rec_dx12.cpp#L307): The encoders to try in turn. Not set: the graphics card's own first, by the card's name; GT5\_REC\_CODEC names one, or says cpu for none of the card's. MPEG-4 Part 2 (FFmpeg's own) is always the last.
- [`gt5rec::ff_command(const std::wstring& exe, const char* enc, unsigned w, unsigned h, unsigned fps, ...)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L327): FFmpeg's command line: the pictures (w x h, even, as I420 by HD video's rule: BT.709, which the file says) and the sound from the pipe, each with its time, out as an MP4 of a constant frame rate.
- [`gt5rec::Back::ask(const Want& w)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L376)
- [`gt5rec::Back::write(const Want& w)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L377)
- [`gt5rec::Back::due(bool end)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L390)
- [`gt5rec::Back::run()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L403)
- [`gt5rec::Back::~Back()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L414)
- [`gt5rec::ff_start(Ff& f, const Job& job, const char* enc, unsigned w, unsigned h, const std::wstring& out)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L425): FFmpeg started hidden (no window, below-normal priority) with the pipe as its input and ffmpeg.log as its output; it inherits those two handles and nothing else of the game's.
- [`gt5rec::ff_write(Ff& f, const uint8_t* p, size_t n)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L495)
- [`gt5rec::ff_end(Ff& f, DWORD wait_ms)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L508): The pipe is closed: FFmpeg finishes the file and ends. Its exit code (0 = the file is whole).
- [`gt5rec::Out::init(const Job& j)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L554)
- [`gt5rec::Out::made()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L563): What FFmpeg has made of the pictures so far.
- [`gt5rec::Out::pieces(bool all, bool last = false)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L573): \[highlights\] The pieces asked for up to now, once the pictures have come to their end (all: whatever is there). A ring writes them itself; of a video, its file and the times in it are the answer.
- [`gt5rec::Out::video_open()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L599): A new FFmpeg for the current size, from the encoder in use on. False: none could be started.
- [`gt5rec::Out::keep_early(std::vector<uint8_t>&& p)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L627)
- [`gt5rec::Out::video_feed(std::vector<uint8_t>& p)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L643): One picture, with the sound before it, into FFmpeg. An FFmpeg that stops taking them before any video is in its file had an encoder that could not start (no such graphics card, an old driver, say)
- [`gt5rec::Out::sound_until(double until, std::vector<uint8_t>* b)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L696): The sound up to `until` (the recording's own time), into b when a video takes it, or into sound.wav. Sound before the first picture isn't in the video.
- [`gt5rec::Out::sound_tail()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L710): What came after the last picture, for the end of a file.
- [`gt5rec::Out::video_close()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L718)
- [`gt5rec::Out::png_name(unsigned no)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L731)
- [`gt5rec::Out::png_put(const std::vector<uint8_t>& bgr)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L738)
- [`gt5rec::Out::png_repeat()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L759)
- [`gt5rec::Out::to_pictures()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L768)
- [`gt5rec::Out::take(const uint8_t* p, const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& fp, bool is_bgra, ...)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L780): A new picture from a read-back buffer, for `tick`; the ticks since the last picture show the last again.
- [`gt5rec::Out::finish()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L854)
- [`gt5rec::worker_idle()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L865): No picture of the last recording is in the thread's hands (its queue is empty, no buffer busy).
- [`gt5rec::info_write(const Out& o)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L877): rec\_info.txt beside the pictures or the video, written by the thread when it has finished: fps, width and height are what GT5\\scripts\\encode\_replays.ps1 reads.
- [`gt5rec::worker_main(Job job)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L901): The thread: every queued picture, in order: wait for the GPU, read the buffer, hand the picture on.
- [`gt5rec::pool_make(ID3D12Device* dev, const D3D12_RESOURCE_DESC& bb)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L992): The pool: read-back buffers of the window picture's size, made once and kept between recordings.
- [`gt5rec::pool_free()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1058)
- [`gt5rec::running()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1067)
- [`gt5rec::saving()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1068)
- [`gt5rec::disk_full()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1069)
- [`gt5rec::ring()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1070)
- [`gt5rec::lines()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1071)
- [`gt5rec::session()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1072)
- [`gt5rec::copy_piece(const wchar_t* src, double from, double to, const wchar_t* out)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1074)
- [`gt5rec::ring_failed()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1099)
- [`gt5rec::clock()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1101)
- [`gt5rec::on_piece(void (*fn)(const Piece&))`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1109)
- [`gt5rec::cut(double a, double b, unsigned id)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1111)
- [`gt5rec::start(const wchar_t* root, unsigned fps)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1124)
- [`gt5rec::start_ring(const wchar_t* work, unsigned fps, unsigned lines)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1176): \[highlights\] The ring. work: the folder its pieces go to (made here). False: it can't run now, or here.
- [`gt5rec::begin(Job& job, const SYSTEMTIME&)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1206): What a video and a ring have in common: the clock, the sound, the thread.
- [`gt5rec::stop()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1258)
- [`gt5rec::shutdown()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1273)
- [`gt5rec::hold(bool on)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1299)
- [`gt5rec::due()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1318)
- [`gt5rec::hand_over(unsigned tick, const Memory& m)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1348)
- [`gt5rec::record(ID3D12Device* dev, ID3D12GraphicsCommandList* l, ID3D12Resource* back_buffer, ...)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1363)
- [`gt5rec::submitted(ID3D12Fence* fence, UINT64 value)`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1415)
- [`gt5rec::cancel()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1438)
- [`gt5rec::stats()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1445)
- [`gt5rec::folder()`](../../GT5/src/menu/gt5_rec_dx12.cpp#L1458)

## gt5_rec_dx12.h

[GT5/src/menu/gt5\_rec\_dx12.h](../../GT5/src/menu/gt5_rec_dx12.h), 85 lines

The video recorder: the finished picture (Direct3D 12) while a recording runs, one folder per recording, handed on by a thread of its own. The picture is the one the window gets, at the window picture's own size, with the colour look and without the port's menu and notices, as the screenshot key's is (gt5\_shot\_dx12.cpp). Used by gt5\_menu\_dx12.cpp only; nothing here knows the menu.

Where the pictures and the game's sound go: into the install's own FFmpeg, which writes \<folder\>\\\<folder name\>.mp4 as the recording runs (the "video" way); or, with no FFmpeg found or GT5\_REC\_CODEC=png, \<folder\>\\frame\_NNNNNN.png and sound.wav for GT5\\scripts\\encode\_replays.ps1 (the "pictures" way). Either way the video runs in real time.

## gt5_rec_key.h

[GT5/src/menu/gt5\_rec\_key.h](../../GT5/src/menu/gt5_rec_key.h), 53 lines

The recording's start and stop, for whichever renderer takes its pictures (gt5\_menu\_dx12.cpp, gt5\_menu\_vk.cpp): taken up where the pictures are taken, before anything is recorded. The start makes the folder, the stop leaves the last pictures to the recorder's thread. Returns whether one runs now.

- [`gt5m::rec_key()`](../../GT5/src/menu/gt5_rec_key.h#L11)

## gt5_rec_mux.h

[GT5/src/menu/gt5\_rec\_mux.h](../../GT5/src/menu/gt5_rec_mux.h), 248 lines

What the video recorder (gt5\_rec\_dx12.cpp) sends FFmpeg, and the times in it. No Windows here: the stand-alone test takes it in as it is.

Mux one Matroska stream through one pipe: the plain pictures and the game's sound (48 kHz stereo float), every piece with its own time. FFmpeg makes the constant frame rate from the times by itself, so a tick without a picture costs no second copy through the pipe, and a PC that can't keep up loses pictures, never time. Sound from the sound thread to the recorder's: a ring of 21 seconds. The sound thread only copies a block into it. Clock when a block is heard, evened out: the sound device takes its data 10 ms at a time, so each block's own figure is a few ms off one way or the other. Ticks which tick of the frame rate a picture belongs to. Cuts more than 10 seconds without a picture (a minimized window) are cut out of pictures and sound alike.

- [`gt5rec::Mux::begin(Bytes& o, unsigned w, unsigned h, unsigned fps, bool sound)`](../../GT5/src/menu/gt5_rec_mux.h#L28): pictures as I420 (gt5\_rec\_yuv.h)
- [`gt5rec::Mux::picture(Bytes& o, double t, size_t bytes)`](../../GT5/src/menu/gt5_rec_mux.h#L64): The front of a picture: its bytes follow. t in seconds.
- [`gt5rec::Mux::sound(Bytes& o, double t, const float* stereo, unsigned frames)`](../../GT5/src/menu/gt5_rec_mux.h#L65)
- [`gt5rec::Mux::id(Bytes& o, uint32_t v)`](../../GT5/src/menu/gt5_rec_mux.h#L76)
- [`gt5rec::Mux::size(Bytes& o, uint64_t n)`](../../GT5/src/menu/gt5_rec_mux.h#L80)
- [`gt5rec::Mux::box(Bytes& o, uint32_t i, const Bytes& b)`](../../GT5/src/menu/gt5_rec_mux.h#L85)
- [`gt5rec::Mux::str(Bytes& o, uint32_t i, const char* s)`](../../GT5/src/menu/gt5_rec_mux.h#L86)
- [`gt5rec::Mux::num(Bytes& o, uint32_t i, uint64_t v)`](../../GT5/src/menu/gt5_rec_mux.h#L87)
- [`gt5rec::Mux::block(Bytes& o, unsigned track, double t, size_t bytes)`](../../GT5/src/menu/gt5_rec_mux.h#L93)
- [`gt5rec::Sound::open()`](../../GT5/src/menu/gt5_rec_mux.h#L113)
- [`gt5rec::Sound::close()`](../../GT5/src/menu/gt5_rec_mux.h#L120)
- [`gt5rec::Sound::push(const float* stereo, unsigned frames, double t)`](../../GT5/src/menu/gt5_rec_mux.h#L121)
- [`gt5rec::Sound::front()`](../../GT5/src/menu/gt5_rec_mux.h#L131)
- [`gt5rec::Sound::pop()`](../../GT5/src/menu/gt5_rec_mux.h#L136)
- [`gt5rec::Sound::lost()`](../../GT5/src/menu/gt5_rec_mux.h#L137)
- [`gt5rec::Clock::at(double raw)`](../../GT5/src/menu/gt5_rec_mux.h#L146)
- [`gt5rec::tick_of(double p, unsigned last)`](../../GT5/src/menu/gt5_rec_mux.h#L167): p: how many ticks have gone by since the start, a fraction. The first picture is tick 1. A picture a little early or late keeps its place in the row
- [`gt5rec::Cuts::picture(double t, double before)`](../../GT5/src/menu/gt5_rec_mux.h#L179): A picture at `t`, the one before it at `before` (below 0: none). Returns its time in the video.
- [`gt5rec::Cuts::sound(double t, double* at)`](../../GT5/src/menu/gt5_rec_mux.h#L190): A sound at t, heard before the last picture() call's time. False: in a part that was cut out.
- [`gt5rec::Wav::open(FILE* f)`](../../GT5/src/menu/gt5_rec_mux.h#L204)
- [`gt5rec::Wav::put(double t, const float* stereo)`](../../GT5/src/menu/gt5_rec_mux.h#L206)
- [`gt5rec::Wav::close()`](../../GT5/src/menu/gt5_rec_mux.h#L219)
- [`gt5rec::Wav::is_open()`](../../GT5/src/menu/gt5_rec_mux.h#L227)
- [`gt5rec::Wav::head()`](../../GT5/src/menu/gt5_rec_mux.h#L232)

## gt5_rec_ring.h

[GT5/src/menu/gt5\_rec\_ring.h](../../GT5/src/menu/gt5_rec_ring.h), 100 lines

The last seconds of a race, compressed, in memory: FFmpeg writes an MPEG transport stream into a pipe, and this keeps its newest part and cuts pieces out of it. No Windows here: linux/test\_moments.cpp takes it in as it is.

A transport stream is packets of 188 bytes. It can be cut in front of any key frame (FFmpeg marks those: random access), as long as the two tables that say what is in the stream (PAT, PMT) stand in front. The times are the video's own (90 kHz).

- [`gt5rec::TsRing::TsRing(double seconds = 28.0, size_t most_bytes = (size_t)160 << 20)`](../../GT5/src/menu/gt5_rec_ring.h#L17)
- [`gt5rec::TsRing::push(const uint8_t* p, size_t n)`](../../GT5/src/menu/gt5_rec_ring.h#L20)
- [`gt5rec::TsRing::got()`](../../GT5/src/menu/gt5_rec_ring.h#L31): bytes so far
- [`gt5rec::TsRing::newest()`](../../GT5/src/menu/gt5_rec_ring.h#L32): the last picture's time, below 0: none yet
- [`gt5rec::TsRing::oldest()`](../../GT5/src/menu/gt5_rec_ring.h#L33)
- [`gt5rec::TsRing::bytes()`](../../GT5/src/menu/gt5_rec_ring.h#L34)
- [`gt5rec::TsRing::cut(double a, double b, std::vector<uint8_t>* out, double* from = nullptr)`](../../GT5/src/menu/gt5_rec_ring.h#L37): From the key frame at or before a (or the oldest there is) to the first one at or after b. Empty: nothing of it is there.
- [`gt5rec::TsRing::packet(const uint8_t* p)`](../../GT5/src/menu/gt5_rec_ring.h#L65)

## gt5_rec_small.h

[GT5/src/menu/gt5\_rec\_small.h](../../GT5/src/menu/gt5_rec_small.h), 188 lines

The window's picture made smaller on the graphics card before it is read back (Direct3D 12): a race's clips are 1080 lines at most, and a 4K picture is four times the bytes over the bus. Part of gt5\_rec\_dx12.cpp.

The window's buffer can't be read by a shader: it is copied within the card first, then drawn into a picture of the wanted size, four samples a pixel (exact at half the size), and that one is what the recorder copies out.

In the log: `[rec]`

- [`gt5rec::Small::draw(ID3D12Device* dev, ID3D12GraphicsCommandList* l, ID3D12Resource* pic, ...)`](../../GT5/src/menu/gt5_rec_small.h#L17)
- [`gt5rec::Small::release()`](../../GT5/src/menu/gt5_rec_small.h#L67)
- [`gt5rec::Small::failed()`](../../GT5/src/menu/gt5_rec_small.h#L72)
- [`gt5rec::Small::drop(T*& p)`](../../GT5/src/menu/gt5_rec_small.h#L83)
- [`gt5rec::Small::release_pictures()`](../../GT5/src/menu/gt5_rec_small.h#L84)
- [`gt5rec::Small::trans(D3D12_RESOURCE_BARRIER& b, ID3D12Resource* r, D3D12_RESOURCE_STATES from, ...)`](../../GT5/src/menu/gt5_rec_small.h#L85)
- [`gt5rec::Small::plain(DXGI_FORMAT f)`](../../GT5/src/menu/gt5_rec_small.h#L92): The numbers as they are: no sRGB on the way in or out.
- [`gt5rec::Small::family(DXGI_FORMAT f)`](../../GT5/src/menu/gt5_rec_small.h#L101)
- [`gt5rec::Small::program(ID3D12Device* dev, DXGI_FORMAT f)`](../../GT5/src/menu/gt5_rec_small.h#L106)
- [`gt5rec::Small::make(ID3D12Device* dev, DXGI_FORMAT src, DXGI_FORMAT f, unsigned w, unsigned h, unsigned out_w, ...)`](../../GT5/src/menu/gt5_rec_small.h#L154)

## gt5_rec_vk.cpp

[GT5/src/menu/gt5\_rec\_vk.cpp](../../GT5/src/menu/gt5_rec_vk.cpp), 249 lines

The video recorder's pictures with Vulkan (see gt5\_rec\_vk.h).

One vkCmdCopyImageToBuffer in the command buffer that puts the picture on the screen anyway, and an event set behind it: the renderer submits that command buffer with a fence of its own, which this file never sees, and an event can be asked about from any thread. The recorder's thread waits for the event, reads the buffer and gives it back.

A few buffers in turn, made for the picture's size at the first one and kept while a recording runs. All in the recorder's hands: the tick is left empty (it shows the picture before it), nothing waits.

In the log: `[rec]`

- [`gt5recvk::memory_type(uint32_t bits, bool card = false)`](../../GT5/src/menu/gt5_rec_vk.cpp#L55): Memory the processor reads fast, else any it can read.
- [`gt5recvk::pool_drop()`](../../GT5/src/menu/gt5_rec_vk.cpp#L67)
- [`gt5recvk::pool_free()`](../../GT5/src/menu/gt5_rec_vk.cpp#L81): nobody has one of the buffers
- [`gt5recvk::less_make(uint32_t w, uint32_t h, VkFormat fmt)`](../../GT5/src/menu/gt5_rec_vk.cpp#L88): \[highlights\] An image to blit into, of the buffers' size and the window's format.
- [`gt5recvk::pool_make(uint32_t w, uint32_t h)`](../../GT5/src/menu/gt5_rec_vk.cpp#L106)
- [`gt5recvk::ready(void* user)`](../../GT5/src/menu/gt5_rec_vk.cpp#L133): The recorder's thread: is the copy there? 1 yes, 0 not yet, -1 it never will be (the device is lost).
- [`gt5recvk::give_back(void* user)`](../../GT5/src/menu/gt5_rec_vk.cpp#L143)
- [`gt5recvk::init(VkInstance inst, VkPhysicalDevice phys, VkDevice dev, PFN_vkGetInstanceProcAddr gipa)`](../../GT5/src/menu/gt5_rec_vk.cpp#L147)
- [`gt5recvk::record(VkCommandBuffer cb, VkImage img, VkFormat fmt, uint32_t w, uint32_t h)`](../../GT5/src/menu/gt5_rec_vk.cpp#L158)
- [`gt5recvk::presented()`](../../GT5/src/menu/gt5_rec_vk.cpp#L235)
- [`gt5recvk::shutdown()`](../../GT5/src/menu/gt5_rec_vk.cpp#L241)

## gt5_rec_vk.h

[GT5/src/menu/gt5\_rec\_vk.h](../../GT5/src/menu/gt5_rec_vk.h), 26 lines

The video recorder's pictures on the Vulkan renderer: what record() of gt5\_rec\_dx12.h is for Direct3D 12. Start, stop, the clock, the sound, FFmpeg and the files are gt5\_rec\_dx12.cpp's for both. Windows only, as that is. Used by gt5\_menu\_vk.cpp, on whichever thread presents (one at a time).

## gt5_rec_yuv.h

[GT5/src/menu/gt5\_rec\_yuv.h](../../GT5/src/menu/gt5_rec_yuv.h), 89 lines

A picture of red, green, blue bytes as the brightness and colour planes every video encoder wants (I420, HD video's BT.709 at limited range). Done here, on the recorder's thread, a picture through the pipe to FFmpeg is 12 bits a point and not 32: a 4K recording at 60 is 0.7 GB a second instead of 2, and FFmpeg has nothing left to convert. SSE2, which every x64 processor has. The stand-alone test holds it against plain arithmetic.

- [`gt5rec::to_i420(const uint8_t* src, size_t pitch, unsigned w, unsigned h, bool bgra, uint8_t* out)`](../../GT5/src/menu/gt5_rec_yuv.h#L18): w and h even; out: w \* h, then two planes of a quarter of that.
