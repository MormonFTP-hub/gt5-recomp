// gt5_photo.cpp - [photo] Photo Mode in the free camera, in any race or replay, Arcade included (asked for on
// 17 Dec 2026; GT5's own Photo Mode is only in GT Mode's replays and Photo Travel). UTF-8.
//
// The player: in the free camera (F6), P (or Triangle) opens a small panel at the bottom. While it is open the
// picture on the screen is the photo as it will be saved: the free camera draws the scene again and again
// from points spread over a lens's opening, each picture moved by a fraction of a pixel, and the average so far
// is shown in its place. What lies at the focus distance stays sharp; with the opening wider (a smaller
// f-number) what is nearer or farther blurs as through a real lens, and the edges come out smooth. Moving the
// camera starts the average again. Enter, F8 or Cross saves it: a 16-bit PNG (the average of many pictures
// has more than 8 bits of colour), GT5_<date>_<time>_photo.png in the screenshot folder, and, when a crop, a
// border or a caption is chosen, a framed copy beside it (gt5_photo_file.cpp). The keys: 1 and 2 focus nearer
// and farther, 3 and 4 less and more blur, Z and C tilt the camera (the free camera's own), P or Esc close.
// The HUD is hidden while the panel is open and comes back when it closes. 5 (L3) chooses the photo's size: the window's, or
// twice or four times as many points each way. 6 (Start) steps through the shutter's times, 7 (Start held) has the camera go along
// with the car or stand still.
//
// Pause the race or the replay first: a running one blurs whatever moves, as the pictures are taken one frame
// after another.
//
// The shutter's time (../gt5_shutter.h): each picture of the average is drawn at a moment of its own around the one the race stands at,
// from the two states the game has of everything that moves. So a car that was moving is streaked, or with the camera going along with it
// everything else is. A photo with it takes 64 to 256 pictures, or a streak would come apart. The line with its keys is there
// only while the race stands still and something in it was moving.
//
// How the frames line up. The free camera takes the lens point it is given (gt5_freecam_lens) at the first view
// or projection the game asks for in a frame, and keeps it for the whole frame. This file gives a new point
// every GT5_PHOTO_HOLD pictures sent to the window after the camera took it (2 unless set) and adds in only the last picture of each
// point: that picture was drawn with one point throughout, however many frames the game's pictures lag
// behind. A run of pictures after the camera moved is let go first (the settle). The renderer moves the 3D picture by the fraction of a
// pixel and back by the lens's point (rsx_photo_shift), and no upscaler works while the panel is open: the average is better than what
// one makes, and it would take the movement for the picture's own.
//
// A photo larger than the window. The camera is set up with the window's own picture, as ever. With the save the renderer is asked
// to draw everything with R = 2 or 4 times the window's lines (ps3recomp libs/video/rsx_photo_size.h), and each step into the window
// then takes one of the R x R points that lie in a pixel of it. For each of them one whole average as above is made (the same points
// of the lens in the same order) and read back; put together, point beside point, they are the photo. There are no tiles and no
// seams: every point comes from the same view, drawn whole. Where the card has no room for R the photo is drawn with half of it and
// each picture also moves by a quarter of one of ITS pixels (S = 2): as sharp as R allows, and a little more. Meanwhile the window
// shows the finished picture it had. Without blur it is R x R times 16 pictures, with blur R x R times as many as the photo has, with a
// shutter time 64 at least; the points' moments lie between each other's.
//
// Both renderers take photos (gt5_photo_dx12.cpp, gt5_photo_vk.cpp); Direct3D 12 only with frame generation off (the pass is drawn
// in gt5_menu_overlay_blit, which frame generation doesn't use there): the panel says so in a line and nothing else happens.
#include "gt5_menu_internal.h"
#include "gt5_photo.h"
#include "gt5_photo_file.h"
#include "gt5_shot_file.h"
#include "../gt5_photo_math.h"
#include "../gt5_shutter.h"

#include <atomic>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#ifndef _WIN32
#include <sys/sysinfo.h>
#endif

// GT5/src/gt5_freecam.cpp
extern "C" int gt5_freecam_state(void);        // 0 off, 1 starting, 2 on
extern "C" void gt5_freecam_lens(double ox_m, double oy_m, double focus_m, double jx, double jy);
extern "C" unsigned gt5_freecam_moves(void);
extern "C" double gt5_freecam_car_away(void);
extern "C" int gt5_freecam_pose(double pose[7]);
// GT5/src/gt5_shutter.cpp
extern "C" void gt5_shutter_open(int on);
extern "C" int gt5_shutter_can(void);
extern "C" void gt5_shutter_set(double steps, int with_car);
// ps3recomp libs/input/cellPad.c: 1 paused, 0 running, -1 not known or not a driven race
extern "C" int cellPad_race_pause_state(void);
extern "C" volatile long g_gt5_hud_hidden;     // gt5_menu.cpp [hudoff]
extern "C" volatile long g_gt5_mirror_view;    // the 3D picture is shown the other way round
// ps3recomp libs/video/rsx_frame_rate.h [photo]
extern "C" void rsx_photo_want(int times);
extern "C" int  rsx_photo_wanted(void);
extern "C" int  gt5_freecam_lens_taken(void);
extern "C" int  rsx_photo_drawn(void);
extern "C" void rsx_photo_point(int x, int y);
extern "C" int  rsx_photo_took(int* x, int* y);
#ifdef _WIN32
extern "C" int  rsx_fg_shows(void);            // rsx_framegen.h: Direct3D 12's frame generation has the window, no picture comes here
#else
static int rsx_fg_shows(void) { return 0; }
#endif

namespace gt5m {
namespace {

// The f-numbers the keys and the controller step through; 0 = no blur (the edges are still smoothed).
const double kStops[] = { 0.0, 16.0, 11.0, 8.0, 5.6, 4.0, 2.8, 2.0, 1.4, 1.0, 0.7, 0.5 };
const int kStopCount = (int)(sizeof kStops / sizeof kStops[0]);
const double kFocusMin = 0.3, kFocusMax = 2000.0;

// A photo larger than the window while it is taken: the renderer's thread, but for what is said.
enum BigStep { BIG_NO, BIG_ASK, BIG_GATHER, BIG_WRITE };
struct Big {
    int step = BIG_NO;
    int times = 1, drawn = 1, part = 1;        // F = R x S: the photo's, what the renderer draws, and what moving the picture adds
    unsigned at = 0, n = 0;                    // which of the F x F points, and the pictures in its average
    double x = 0.0, y = 0.0;                   // and how far the picture is moved for it
    unsigned long long since = 0;              // GetTickCount64() when the renderer was asked, or last drew it as asked
    unsigned waited = 0;                       // pictures since then
    bool again = false;                        // what the window keeps is gone: the next point's picture is kept in its place
    bool after = false;                        // done: the window keeps the picture it had until the average is whole again
    std::vector<std::vector<uint16_t>> px;     // the points' pictures, red green blue; the writing thread's while `saving`
    std::atomic<bool> on{false}, failed{false};
};

struct Photo {
    SRWLOCK lk = SRWLOCK_INIT;                 // the settings below and the last file's name
    std::atomic<bool> panel{false};
    std::atomic<int> renderer{PHOTO_NO_DRIVER};   // the renderer takes photos, or why not (photo_renderer)
    std::atomic<unsigned long long> plan_tick{0};   // GetTickCount64() of the renderer's last photo_plan
    std::atomic<unsigned long long> open_tick{0};
    std::atomic<unsigned> gen{1};              // the lens or the count changed: the average starts again
    std::atomic<int> take{0};                  // a save is wanted (when the average is whole)
    std::atomic<int> saving{0};
    std::atomic<unsigned> n{0}, target{64};    // pictures in the average, and how many it takes
    // the settings (under lk)
    double focus = 6.0;
    double fnum = 0.0;
    int samples = 64, hold = 2, size = 1;
    int shutter = 0;                           // 1/n of a second, 0 none
    bool with_car = true;                      // the camera goes along with the car for that time
    char crop[16] = "", border[16] = "", caption[260] = "";
    double read_t = -10.0;
    // the renderer's side (its thread only)
    unsigned seen_moves = 0, seen_gen = 0, w = 0, h = 0, k = 0, held = 0, settle = 0, untaken = 0;
    std::atomic<bool> lens_set{false};         // (photo_panel_shown takes it back too)
    int part = 0;                              // the shutter's time of this average, 0 while there is none to be had,
    bool with = false;                         // the camera's part in it,
    unsigned of = 64;                          // and the pictures it is made of
    bool lost = false, ready = true;           // photo_lost, photo_ready
    unsigned losses = 0;                       // one after the other
    // what is being written (under lk)
    std::filesystem::path folder;
    std::tm when = {};
    int saved_point = -1, saved_times = 1, saved_drawn = 1;   // of a larger photo: which point; else -1
    double saved_fnum = 0.0, saved_focus = 0.0;
    int saved_part = 0;
    bool saved_with = false;
    unsigned saved_n = 0;
    char saved_crop[16] = "", saved_border[16] = "", saved_caption[260] = "";
    char last[200] = "";
    unsigned long long last_tick = 0;
    bool last_ok = true;
    // the HUD, hidden by the panel
    bool hud_ours = false;
    long hud_was = 0;
    // the controller (its feed's thread)
    unsigned pad_prev = 0;
    unsigned long long pad_t = 0, sel_t = 0, start_t = 0;
    bool sel_alone = false, start_alone = false;
    std::atomic<bool> pad_last{false};         // the last photo key came from the controller (the panel's help line)
    unsigned focus_moves = 0;                  // gt5_freecam_moves() when the player last set the focus: kept until the camera moves
    bool focus_set = false;
    std::atomic<bool> aperture_dirty{false};   // the keys changed the opening: written to settings.bat on the menu's thread
    std::atomic<bool> size_dirty{false}, shutter_dirty{false};   // the same for the size, and the shutter's two
    std::atomic<unsigned> win_w{0}, win_h{0};  // the window's picture, for the panel
};
Photo p;
Big big;

const char* TX(const char* en, const char* zh) { return menu_text(en, zh); }

// The notice's first line, fixed, so the menu's other languages find it (a notice's first line is looked up).
[[maybe_unused]] const char* const kPhotoNotices[][2] = {
    { "Photo saved", "照片已保存" },
};

double clampd(double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; }

bool camera_on() { return gt5_freecam_state() == 2; }

// The settings from settings.bat (the F1 rows and the launcher write them), at most twice a second.
void read_settings(bool now)
{
    const double t = now_s();
    AcquireSRWLockExclusive(&p.lk);
    if (!now && t - p.read_t < 0.5) { ReleaseSRWLockExclusive(&p.lk); return; }
    p.read_t = t;
    char b[64];
    gt5_setting_str("GT5_PHOTO_APERTURE", b, sizeof b);
    const double f = p.aperture_dirty.load() ? p.fnum : b[0] ? clampd(atof(b), 0.0, 64.0) : 0.0;   // a key's change not written yet wins
    int n = gt5_setting_int("GT5_PHOTO_SAMPLES", 64);
    n = n <= 16 ? 16 : n <= 32 ? 32 : n <= 64 ? 64 : n <= 128 ? 128 : 256;
    int hold = gt5_setting_int("GT5_PHOTO_HOLD", 2);
    hold = hold < 1 ? 1 : hold > 8 ? 8 : hold;
    if (!p.size_dirty.load()) { const int v = gt5_setting_int("GT5_PHOTO_SIZE", 1); p.size = v >= 4 ? 4 : v >= 2 ? 2 : 1; }
    if (!p.shutter_dirty.load()) {
        const int v = gt5_setting_int("GT5_PHOTO_SHUTTER", 0);
        p.shutter = 0;
        for (const int t : gt5shutter::kTimes) if (t == v) p.shutter = v;
        p.with_car = gt5_setting_int("GT5_PHOTO_PAN", 1) != 0;
    }
    const bool changed = f != p.fnum || n != p.samples || hold != p.hold;
    p.fnum = f; p.samples = n; p.hold = hold;
    gt5_setting_str("GT5_PHOTO_CROP", p.crop, sizeof p.crop);
    gt5_setting_str("GT5_PHOTO_BORDER", p.border, sizeof p.border);
    gt5_setting_str("GT5_PHOTO_CAPTION", p.caption, sizeof p.caption);
    ReleaseSRWLockExclusive(&p.lk);
    if (changed) p.gen.fetch_add(1);
}

void hud_restore()
{
    if (p.hud_ours && g_gt5_hud_hidden) InterlockedExchange(&g_gt5_hud_hidden, p.hud_was);
    p.hud_ours = false;
}

void open_panel()
{
    const double away = gt5_freecam_car_away();   // the focus starts on the car (before the lock: the free camera's own is taken)
    const unsigned moves = gt5_freecam_moves();
    AcquireSRWLockExclusive(&p.lk);
    p.read_t = -10.0;   // the settings are read again with the next picture (the renderer's thread)
    if (away > 0.0 && away < 60.0 && !(p.focus_set && p.focus_moves == moves)) { p.focus = clampd(away, kFocusMin, kFocusMax); p.focus_set = false; }
    ReleaseSRWLockExclusive(&p.lk);
    if (g_gt5_hud_hidden != 1) { p.hud_was = InterlockedExchange(&g_gt5_hud_hidden, 1); p.hud_ours = true; }
    p.take.store(0);
    p.open_tick.store(GetTickCount64());
    p.gen.fetch_add(1);
    gt5_shutter_open(1);
    p.panel.store(true);
    fprintf(stderr, "[photo] Photo Mode open\n");
}

void close_panel()
{
    if (!p.panel.exchange(false)) return;
    p.take.store(0);
    gt5_shutter_open(0);
    hud_restore();
    fprintf(stderr, "[photo] Photo Mode closed\n");
}

// While a larger photo is taken, for half a minute and more, none of these does anything: each would be the end of it, without a word.
// (What ends it is the camera moved, or the panel closed.)
bool taking() { return big.on.load(); }

// The opening one stop wider (+1: more blur) or narrower (-1), wrapping when asked to; kept in settings.bat.
void step_aperture(int dir, bool wrap)
{
    if (taking()) return;
    AcquireSRWLockExclusive(&p.lk);
    int i = 0;
    for (int k = 0; k < kStopCount; k++) if (fabs(kStops[k] - p.fnum) < 0.05) i = k;
    i += dir;
    if (i >= kStopCount) i = wrap ? 0 : kStopCount - 1;
    if (i < 0) i = 0;
    p.fnum = kStops[i];
    ReleaseSRWLockExclusive(&p.lk);
    p.aperture_dirty.store(true);   // kept in settings.bat by photo_panel_shown(), on the menu's own thread
    p.gen.fetch_add(1);
}

void step_size()
{
    if (taking()) return;
    AcquireSRWLockExclusive(&p.lk);
    p.size = p.size >= 4 ? 1 : p.size * 2;
    ReleaseSRWLockExclusive(&p.lk);
    p.size_dirty.store(true);
}

// The shutter's next time, round to "none" after the longest; and the camera's part in it. Only while there is something to streak.
void step_shutter()
{
    if (taking() || !gt5_shutter_can()) return;
    AcquireSRWLockExclusive(&p.lk);
    int i = 0;
    for (int k = 0; k < gt5shutter::kTimeCount; k++) if (gt5shutter::kTimes[k] == p.shutter) i = k;
    p.shutter = gt5shutter::kTimes[(i + 1) % gt5shutter::kTimeCount];
    ReleaseSRWLockExclusive(&p.lk);
    p.shutter_dirty.store(true);
}
void swap_with_car()
{
    if (taking()) return;
    AcquireSRWLockExclusive(&p.lk);
    const bool any = p.shutter != 0 && gt5_shutter_can();
    if (any) p.with_car = !p.with_car;
    ReleaseSRWLockExclusive(&p.lk);
    if (any) p.shutter_dirty.store(true);
}

// The opening, the size and the shutter the keys chose, into settings.bat (the menu's thread, as the F1 rows write it). The value goes in
// before the mark comes off, so read_settings() never takes the old one back.
void aperture_keep()
{
    if (p.size_dirty.load()) {
        AcquireSRWLockShared(&p.lk);
        const int n = p.size;
        ReleaseSRWLockShared(&p.lk);
        gt5_setting_set("GT5_PHOTO_SIZE", n == 4 ? "4" : n == 2 ? "2" : "");
        p.size_dirty.store(false);
    }
    if (p.shutter_dirty.load()) {
        AcquireSRWLockShared(&p.lk);
        const int n = p.shutter;
        const bool with = p.with_car;
        ReleaseSRWLockShared(&p.lk);
        char v[16] = "";
        if (n) snprintf(v, sizeof v, "%d", n);
        gt5_setting_set("GT5_PHOTO_SHUTTER", v);
        gt5_setting_set("GT5_PHOTO_PAN", with ? "" : "0");
        p.shutter_dirty.store(false);
    }
    if (!p.aperture_dirty.load()) return;
    AcquireSRWLockShared(&p.lk);
    const double f = p.fnum;
    ReleaseSRWLockShared(&p.lk);
    char v[16];
    if (f > 0.0) snprintf(v, sizeof v, "%g", f);
    else v[0] = 0;
    gt5_setting_set("GT5_PHOTO_APERTURE", v);
    p.aperture_dirty.store(false);
}

void scale_focus(double k)
{
    if (taking()) return;
    const unsigned moves = gt5_freecam_moves();
    AcquireSRWLockExclusive(&p.lk);
    p.focus = clampd(p.focus * k, kFocusMin, kFocusMax);
    p.focus_set = true;
    p.focus_moves = moves;
    ReleaseSRWLockExclusive(&p.lk);
    p.gen.fetch_add(1);
}

void take()
{
    if (p.saving.load() || big.on.load()) return;
    p.take.store(1);
}

// The free camera is given picture k's point of the lens. The part of a pixel the picture moves: within one of the photo's, of which a
// larger one has `times` in the window's; x and y: and to the middle of that one, in the window's pixels, to the right and down.
// With a shutter time the race is given picture k's moment of it too.
void set_lens(unsigned k, double fnum, double focus, unsigned w, unsigned h, int times = 1, double x = 0.0, double y = 0.0)
{
    double pose[7];
    const double fov = gt5_freecam_pose(pose) ? pose[6] : 60.0;
    double ox, oy, px, py;
    gt5photomath::lens_sample(k, gt5photomath::aperture_radius_m(fov, fnum), &ox, &oy, &px, &py);
    px = px / times - x; py = py / times + y;       // (the picture to the left and up: what lay there comes under the pixel)
    gt5_freecam_lens(ox, oy, focus, w ? 2.0 * px / w : 0.0, h ? 2.0 * py / h : 0.0);
    const unsigned all = (unsigned)(times * times);
    gt5_shutter_set(p.part ? gt5shutter::moment(k, p.of, all > 1 ? big.at : 0, all) * gt5shutter::steps_of(p.part) : 0.0, p.with);
    p.lens_set = true;
}

void lens_off()
{
    if (!p.lens_set.exchange(false)) return;
    rsx_photo_want(0);
    gt5_freecam_lens(0.0, 0.0, 0.0, 0.0, 0.0);
    gt5_shutter_set(0.0, 0);
}

// ---- a photo larger than the window (the head of this file) --------------------------------------------------

double memory_free_mb()
{
#ifdef _WIN32
    MEMORYSTATUSEX m = {};
    m.dwLength = sizeof m;
    return GlobalMemoryStatusEx(&m) ? (double)(m.ullAvailPhys >> 20) : 0.0;
#else
    struct sysinfo i;
    if (sysinfo(&i) != 0) return 0.0;
    double free_mb = (double)(i.freeram + i.bufferram) * i.mem_unit / 1048576.0;      // (without what the system holds of files)
    if (FILE* f = fopen("/proc/meminfo", "r")) {
        char line[128];
        unsigned long long kb;
        while (fgets(line, sizeof line, f)) if (sscanf(line, "MemAvailable: %llu", &kb) == 1) { free_mb = (double)kb / 1024.0; break; }
        fclose(f);
    }
    return free_mb;
#endif
}

// The points' pictures, up to a gigabyte, are let go by whoever is the last to have to do with them: big_end, or the writing thread when it
// has put its one by (big_put_by). Both look and act under the lock, so one of them does it.
void big_end()
{
    if (big.step == BIG_NO) return;
    big.step = BIG_NO;
    std::vector<std::vector<uint16_t>> gone;
    AcquireSRWLockExclusive(&p.lk);
    big.on.store(false);
    if (!p.saving.load()) gone.swap(big.px);
    ReleaseSRWLockExclusive(&p.lk);
    rsx_photo_want(0);
    rsx_photo_point(0, 0);
}

void big_put_by(bool over)
{
    std::vector<std::vector<uint16_t>> gone;
    AcquireSRWLockExclusive(&p.lk);
    if (over || !big.on.load()) gone.swap(big.px);             // (the camera moved meanwhile)
    p.saving.store(0);
    ReleaseSRWLockExclusive(&p.lk);
}

// The renderer is asked for `drawn` times the window's lines.
void big_ask(int drawn)
{
    big.drawn = drawn;
    big.part = big.times > drawn ? 2 : 1;
    big.times = big.drawn * big.part;
    big.step = BIG_ASK;
    big.since = GetTickCount64();
    big.waited = 0;
    rsx_photo_want(drawn);
}

// No room for it, or it isn't drawn so: half of it. If even the window's own lines don't come there is no photo.
void big_less()
{
    if (big.drawn > 1) big_ask(big.drawn / 2);
    else big.failed.store(true);
}

bool big_start(int size, unsigned w, unsigned h, unsigned samples)
{
    while (size > 1 && (double)w * size * h * size * 6.0 / 1048576.0 + 1024.0 > memory_free_mb()) size /= 2;
    if (size < 2) { fprintf(stderr, "[photo] no memory for a larger photo: it gets the window's size\n"); return false; }
    int most = gt5_setting_int("GT5_PHOTO_DRAW", 4);      // tests: no more than so many times the window's lines
    if (most < 1) most = 1;
    big.times = size;
    big.at = 0; big.n = 0;
    big.after = big.again = false;
    big.failed.store(false);
    big.on.store(true);
    p.n.store(0);
    p.target.store((unsigned)(size * size) * samples);
    big_ask(size <= most ? size : most >= 2 ? 2 : 1);
    return true;
}

// The game draws by the point it was given. One that is never asked for (no 3D view is drawn) isn't waited for.
bool lens_there()
{
    if (!gt5_freecam_lens_taken() && ++p.untaken < 30) return false;
    p.untaken = 0;
    return true;
}

// The next of the photo's points: where in the window's pixel it lies, taken by the step into the window and by moving the picture.
void big_point(double fnum, double focus, unsigned w, unsigned h, unsigned settle)
{
    const int x = (int)big.at % big.times, y = (int)big.at / big.times;
    rsx_photo_point(x / big.part, y / big.part);
    p.k = 0; p.held = 0; p.settle = settle;
    big.n = 0;
    big.x = gt5photomath::point_offset(x, big.drawn, big.part) * (g_gt5_mirror_view ? -1.0 : 1.0);
    big.y = gt5photomath::point_offset(y, big.drawn, big.part);
    set_lens(0, fnum, focus, w, h, big.times, big.x, big.y);
}

// One picture while a larger photo is taken. false: it is over (done, or there is none).
// lost: what this point was made of so far is gone.
bool big_plan(unsigned w, unsigned h, unsigned samples, unsigned hold, double fnum, double focus, bool lost, gt5photogpu::Frame* f)
{
    f->hold = true;
    p.of = samples;
    const unsigned all = (unsigned)(big.times * big.times);
    const unsigned long long now = GetTickCount64();
    if (big.failed.load()) {
        big.failed.store(false);
        if (p.saving.load()) { big.failed.store(true); return true; }
        big_end();
        photo_save_failed();
        return false;
    }
    if (big.step == BIG_ASK) {
        const int can = rsx_photo_drawn();
        if (can == big.drawn || (big.drawn == 1 && big.waited > 10)) { big.step = BIG_GATHER; big.at = 0; big_point(fnum, focus, w, h, 30); }     // (the exposure and the upscalers' history settle)
        else if (can == -big.drawn || ++big.waited > 120) big_less();
    } else if (big.step == BIG_GATHER) {
        if (lost) { big.again = true; big_point(fnum, focus, w, h, 2 + hold); return true; }
        int x, y;
        const int px = (int)big.at % big.times / big.part, py = (int)big.at / big.times / big.part;
        if (big.drawn > 1 && (rsx_photo_took(&x, &y) != big.drawn || x != px || y != py)) {       // not a picture drawn as asked, or an older one
            p.held = 0;
            if (++big.waited > 60 && now - big.since > 5000) big_less();
            return true;
        }
        big.since = now; big.waited = 0;
        if (big.n >= samples) {
            if (p.saving.load() || !p.ready) return true;                    // the one before is still on its way
            p.saving.store(1);
            f->save = true;
            f->preview = f->keep = big.again;                                // (what the window kept went with the rest: this point's picture)
            big.again = false;
            AcquireSRWLockExclusive(&p.lk);
            p.saved_point = (int)big.at; p.saved_times = big.times; p.saved_drawn = big.drawn; p.saved_n = samples;
            ReleaseSRWLockExclusive(&p.lk);
            if (++big.at < all) big_point(fnum, focus, w, h, 2 + hold);
            else { big.step = BIG_WRITE; rsx_photo_want(1); set_lens(0, fnum, focus, w, h); }
            return true;
        }
        if (p.settle) { p.settle--; return true; }
        if (big.n > 1) p.losses = 0;
        if (lens_there() && ++p.held >= hold) {
            p.held = 0;
            f->accumulate = true;
            f->weight = 1.0f / (float)(big.n + 1);
            big.n++;
            p.k++;
            set_lens(big.n < samples ? p.k : 0, fnum, focus, w, h, big.times, big.x, big.y);
        }
        p.n.store(big.at * samples + big.n);
    } else if (big.step == BIG_WRITE && !p.saving.load()) {
        big_end();
        return false;
    }
    p.target.store(all * samples);
    return true;
}

}  // namespace

// ---- the keys and the controller ---------------------------------------------------------------------------

bool photo_key(unsigned vk, bool repeat)
{
    if (!camera_on()) { close_panel(); return false; }
    p.pad_last.store(false);
    if (!p.panel.load()) {
        if (vk == 'P' && !repeat) { open_panel(); return true; }
        return false;
    }
    switch (vk) {
    case 'P': case VK_ESCAPE: if (!repeat) close_panel(); return true;
    case '1': scale_focus(repeat ? 1.0 / 1.025 : 1.0 / 1.05); return true;   // held: about 2x a second
    case '2': scale_focus(repeat ? 1.025 : 1.05); return true;
    case '3': if (!repeat) step_aperture(-1, false); return true;
    case '4': if (!repeat) step_aperture(+1, false); return true;
    case '5': if (!repeat) step_size(); return true;
    case '6': if (!repeat) step_shutter(); return true;
    case '7': if (!repeat) swap_with_car(); return true;
    case VK_RETURN: if (!repeat) take(); return true;
    default: return false;
    }
}

bool photo_take_key()
{
    if (!p.panel.load() || !camera_on()) return false;
    take();
    return true;
}

void photo_pad(bool usable, unsigned buttons)
{
    const unsigned long long now = GetTickCount64();
    const double dt = p.pad_t && now > p.pad_t ? (double)(now - p.pad_t) / 1000.0 : 0.0;
    p.pad_t = now;
    const unsigned pressed = buttons & ~p.pad_prev, released = p.pad_prev & ~buttons;
    p.pad_prev = buttons;
    // Select changes the opening when it is let go after a short press with no other button: held with Start it
    // is the menu's own pair (GT5_MENU_PAD), which must not change anything here.
    if ((pressed & 1u) && buttons == 1u) { p.sel_alone = true; p.sel_t = now; }
    else if (buttons & ~1u) p.sel_alone = false;
    const bool sel_tap = (released & 1u) && p.sel_alone && now - p.sel_t < 450;
    if (released & 1u) p.sel_alone = false;
    // Start by itself: a short press is the shutter's next time, half a second of it the camera's part (1<<3).
    if ((pressed & 8u) && buttons == 8u) { p.start_alone = true; p.start_t = now; }
    else if (buttons & ~8u) p.start_alone = false;
    const bool start_tap = (released & 8u) && p.start_alone, start_held = (buttons & 8u) && p.start_alone && now - p.start_t >= 450;
    if (start_held || (released & 8u)) p.start_alone = false;
    if (!usable || !camera_on()) { p.sel_alone = p.start_alone = false; return; }
    if (pressed) p.pad_last.store(true);
    // CELL_PAD_CTRL_*: select 1<<0, triangle 1<<12, circle 1<<13, cross 1<<14, square 1<<15
    if (pressed & (1u << 12)) { if (p.panel.load()) close_panel(); else open_panel(); return; }
    if (!p.panel.load()) return;
    if (pressed & (1u << 14)) take();
    if (sel_tap) step_aperture(+1, true);   // the next stop, round to "off" after the widest
    if (pressed & (1u << 1)) step_size();   // L3
    if (start_tap) step_shutter();
    if (start_held) swap_with_car();
    if (dt > 0.0 && dt < 0.25) {
        if (buttons & (1u << 15)) scale_focus(exp(-0.9 * dt));   // Square: nearer (half the distance in ~0.8 s)
        if (buttons & (1u << 13)) scale_focus(exp(0.9 * dt));    // Circle: farther
    }
}

bool photo_panel_shown()
{
    aperture_keep();
    if (p.panel.load() && !camera_on()) close_panel();   // the free camera went off (or the race ended)
    if (rsx_fg_shows()) lens_off();                      // frame generation took the window: photo_plan isn't asked any more
    return p.panel.load();
}

// ---- the renderer's side ------------------------------------------------------------------------------------

void photo_renderer(PhotoCan can) { p.renderer.store(can); }

bool photo_wanted() { return p.panel.load() || p.lens_set; }

void photo_plan(unsigned w, unsigned h, gt5photogpu::Frame* f)
{
    *f = gt5photogpu::Frame();
    p.plan_tick.store(GetTickCount64());
    const bool lost = p.lost;
    p.lost = false;
    if (!p.panel.load() || !camera_on()) { big_end(); big.after = false; lens_off(); p.n.store(0); return; }
    read_settings(false);
    AcquireSRWLockShared(&p.lk);
    const double focus = p.focus, fnum = p.fnum;
    const int part = gt5_shutter_can() ? p.shutter : 0;
    const bool with = part && p.with_car;
    const unsigned chosen = (unsigned)p.samples, samples = gt5shutter::pictures(part, chosen, 1), hold = (unsigned)p.hold;
    const int size = p.size;
    char crop[16];
    memcpy(crop, p.crop, sizeof crop);
    ReleaseSRWLockShared(&p.lk);
    // The crop's guide: the part a framed copy keeps.
    gt5photofile::Look look;
    gt5photofile::look_from_settings(crop, "", "", &look);
    if (look.crop != gt5photofile::CROP_NONE && w && h) {
        unsigned x, y, cw, ch;
        gt5photofile::crop_rect(look.crop, w, h, &x, &y, &cw, &ch);
        f->crop[0] = (float)x; f->crop[1] = (float)y; f->crop[2] = (float)(x + cw); f->crop[3] = (float)(y + ch);
    }
    const unsigned moves = gt5_freecam_moves(), g = p.gen.load();
    if (moves != p.seen_moves || g != p.seen_gen || w != p.w || h != p.h || !p.lens_set || part != p.part || with != p.with || (lost && big.step == BIG_NO)) {
        p.seen_moves = moves; p.seen_gen = g; p.w = w; p.h = h;
        p.part = part; p.with = with; p.of = samples;
        p.win_w.store(w); p.win_h.store(h);
        big_end(); big.after = false;              // the camera moved while a larger one was taken: none is saved
        p.k = 0; p.held = 0; p.settle = 2 + hold;
        p.n.store(0);
        p.target.store(samples);
        set_lens(0, fnum, focus, w, h);
    }
    // Without blur the average only smooths the edges, and a larger photo's points are smaller: 16 pictures for each are as many as
    // the window's picture has for the same place.
    const unsigned each = gt5shutter::pictures(part, fnum > 0.0 || chosen < 16 ? chosen : 16, (unsigned)(big.step != BIG_NO ? big.times : size));
    if (big.step != BIG_NO) {
        if (big_plan(w, h, each, hold, fnum, focus, lost, f)) return;
        big.after = true;
        p.of = samples;
        p.k = 0; p.held = 0; p.settle = 30;
        p.n.store(0); p.target.store(samples);
        set_lens(0, fnum, focus, w, h);
    }
    if (rsx_photo_wanted() != 1) { rsx_photo_want(1); if (p.settle < 30) p.settle = 30; }      // (the upscaler goes, the exposure settles)
    const unsigned n = p.n.load();
    if (n > 1) p.losses = 0;
    f->hold = big.after && n < samples;
    if (n >= samples) {
        big.after = false;
        f->preview = true;
        if (p.take.load() && !p.saving.load() && p.ready) {
            const bool larger = size > 1 && big_start(size, w, h, each);
            p.take.store(0);
            if (larger) f->keep = true;
            else { p.saving.store(1); f->save = true; }
            const std::filesystem::path folder = core_shot_path();
            AcquireSRWLockExclusive(&p.lk);
            p.folder = folder;
            p.when = gt5shot::now();
            p.saved_point = -1; p.saved_times = 1;
            p.saved_fnum = fnum; p.saved_focus = focus;
            p.saved_n = n;
            p.saved_part = part; p.saved_with = with;
            memcpy(p.saved_crop, p.crop, sizeof p.saved_crop);
            memcpy(p.saved_border, p.border, sizeof p.saved_border);
            memcpy(p.saved_caption, p.caption, sizeof p.saved_caption);
            ReleaseSRWLockExclusive(&p.lk);
        }
        return;
    }
    if (p.settle) { p.settle--; return; }
    if (lens_there() && ++p.held >= hold) {
        p.held = 0;
        f->accumulate = true;
        f->weight = 1.0f / (float)(n + 1);
        p.n.store(n + 1);
        p.k++;
        set_lens(n + 1 < samples ? p.k : 0, fnum, focus, w, h);   // the whole photo: back to the middle of the lens
    }
    f->preview = !f->hold && (f->accumulate || n > 0);
}

void photo_save_failed()
{
    fprintf(stderr, "[photo] the photo could not be read back from the graphics card\n");
    if (big.on.load()) { big.failed.store(true); p.saving.store(0); return; }        // (again, once it is over)
    p.saving.store(0);
    AcquireSRWLockExclusive(&p.lk);
    p.last_ok = false;
    p.last[0] = 0;
    p.last_tick = GetTickCount64();
    ReleaseSRWLockExclusive(&p.lk);
}

void photo_ready(bool can) { p.ready = can; }

// The average starts again with the next picture. Where that never helps (no room for it on the card) a photo asked for comes to an end: after
// four seconds or so, one try every few pictures.
void photo_lost()
{
    p.lost = true;
    if (++p.losses < 40) return;
    p.losses = 0;
    if (big.on.load()) big.failed.store(true);                 // (a point's picture may still be on its way: big_plan waits for it, then says so)
    else if (p.take.exchange(0)) photo_save_failed();
}

// The screen's curve back on, at 16 bits: by a table over the root of the light, a step of which is never more than one of the 65536.
static const uint16_t* screen16()
{
    static const std::vector<uint16_t> t = [] {
        std::vector<uint16_t> v(65537);
        for (size_t i = 0; i < v.size(); i++) { const double r = (double)i / 65536.0; v[i] = (uint16_t)(gt5photomath::linear_to_srgb(r * r) * 65535.0 + 0.5); }
        return v;
    }();
    return t.data();
}

// On a thread of the renderer's: one point's picture of a larger photo. true: the last one, all are there.
static bool big_part(const float* rgba, unsigned w, unsigned h, size_t pitch, unsigned point, unsigned times)
{
    const uint16_t* const t = screen16();
    std::vector<uint16_t> out((size_t)w * h * 3);
    for (unsigned y = 0; y < h; y++) {
        const float* s = rgba + (size_t)y * pitch;
        uint16_t* d = &out[(size_t)y * w * 3];
        for (unsigned x = 0; x < w; x++, s += 4, d += 3)
            for (int c = 0; c < 3; c++) { const float v = s[c] > 0.0f ? s[c] < 1.0f ? s[c] : 1.0f : 0.0f; d[c] = t[(unsigned)(sqrtf(v) * 65536.0f + 0.5f)]; }
    }
    if (big.px.size() != (size_t)times * times) big.px.resize((size_t)times * times);
    big.px[point] = std::move(out);
    return point + 1 == times * times;
}

// On a thread of the renderer's: the photo's rows in light, to the files.
void photo_written(const float* rgba, unsigned w, unsigned h, size_t pitch)
{
    AcquireSRWLockShared(&p.lk);
    const std::filesystem::path folder = p.folder;
    const std::tm when = p.when;
    const double fnum = p.saved_fnum, focus = p.saved_focus;
    const unsigned n = p.saved_n;
    const int point = p.saved_point, part = p.saved_part;
    const bool with = p.saved_with;
    const unsigned times = (unsigned)p.saved_times, drawn = (unsigned)p.saved_drawn;
    std::string crop = p.saved_crop, border = p.saved_border, caption = p.saved_caption;
    ReleaseSRWLockShared(&p.lk);
    bool ok = false;
    std::filesystem::path file, framed;
    gt5png::Row16 row16 = [=](unsigned y, uint16_t* rgb) {      // the screen's curve back on, at 16 bits; and at 8 for the framed picture
        const float* s = rgba + (size_t)y * pitch;
        for (unsigned x = 0; x < w; x++, s += 4, rgb += 3)
            for (int c = 0; c < 3; c++) rgb[c] = (uint16_t)(gt5photomath::linear_to_srgb((double)s[c]) * 65535.0 + 0.5);
    };
    if (point >= 0) {                                           // a larger one: a point's picture is put by; with the last of them comes the file
        bool last = false;
        try { last = rgba && w && h && big_part(rgba, w, h, pitch, (unsigned)point, times); } catch (...) { rgba = nullptr; }
        if (!last) {
            if (!rgba) big.failed.store(true);
            big_put_by(!rgba);
            return;
        }
        const unsigned one = w;
        row16 = [one, times](unsigned y, uint16_t* rgb) {
            for (unsigned i = 0; i < times; i++) {
                const uint16_t* s = &big.px[(size_t)(y % times) * times + i][(size_t)(y / times) * one * 3];
                uint16_t* d = rgb + i * 3u;
                for (unsigned x = 0; x < one; x++, s += 3, d += times * 3u) { d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; }
            }
        };
        w *= times; h *= times;
    }
    if (rgba && w && h && gt5shot::free_name(folder, when, "_photo", &file)) {
        ok = gt5png::write16(file, w, h, row16);
        gt5photofile::Look look;
        gt5photofile::Picture pic;
        pic.w = w; pic.h = h;
        if (point >= 0) pic.row = [row16, w](unsigned y, uint8_t* rgb) {
            static thread_local std::vector<uint16_t> r;
            r.resize((size_t)w * 3);
            row16(y, r.data());
            for (size_t i = 0; i < r.size(); i++) rgb[i] = (uint8_t)((r[i] + 128u) / 257u);
        };
        else pic.row = [=](unsigned y, uint8_t* rgb) {
            const float* s = rgba + (size_t)y * pitch;
            for (unsigned x = 0; x < w; x++, s += 4, rgb += 3)
                for (int c = 0; c < 3; c++) rgb[c] = (uint8_t)(gt5photomath::linear_to_srgb((double)s[c]) * 255.0 + 0.5);
        };
        if (ok && gt5photofile::look_from_settings(crop.c_str(), border.c_str(), caption.c_str(), &look))
            gt5photofile::write_framed(file, look, pic, when, &framed);
    }
    const std::string name = ok ? gt5shot::utf8(file.filename()) : std::string();
    char lens[24] = "no blur";
    if (fnum > 0.0) snprintf(lens, sizeof lens, "f/%g", fnum);
    char time[48] = "";
    if (part) snprintf(time, sizeof time, ", 1/%d s %s", part, with ? "along with the car" : "standing still");
    if (ok) {
        char how[80] = "";
        if (point >= 0) snprintf(how, sizeof how, " for each point, drawn with %u times the window's lines", drawn);
        fprintf(stderr, "[photo] %s (%ux%u, 16 bits a colour, %u pictures%s, %s, focus %.1f m%s)%s%s\n",
                gt5shot::utf8(file).c_str(), w, h, n, how, lens, focus, time,
                framed.empty() ? "" : "; framed copy ", framed.empty() ? "" : gt5shot::utf8(framed.filename()).c_str());
        gt5_menu_notice(GT5_NOTICE_HUD, "Photo saved", "照片已保存", 4000);
    } else {
        fprintf(stderr, "[photo] the photo could not be written to %s\n", gt5shot::utf8(folder).c_str());
        gt5_menu_notice(GT5_NOTICE_HUD, "Photo not saved", "照片未保存", 5000);
    }
    AcquireSRWLockExclusive(&p.lk);
    p.last_ok = ok;
    snprintf(p.last, sizeof p.last, "%s", name.c_str());
    p.last_tick = GetTickCount64();
    ReleaseSRWLockExclusive(&p.lk);
    big_put_by(point >= 0);
}

// [shot] The screenshot key's picture, written: a framed copy beside it when a crop, a border or a caption is
// chosen (the screenshot's thread).
void photo_shot_framed(const std::filesystem::path& file, const uint8_t* bgr, unsigned w, unsigned h)
{
    char crop[16], border[16], caption[260];
    gt5_setting_str("GT5_PHOTO_CROP", crop, sizeof crop);
    gt5_setting_str("GT5_PHOTO_BORDER", border, sizeof border);
    gt5_setting_str("GT5_PHOTO_CAPTION", caption, sizeof caption);
    gt5photofile::Look look;
    if (!bgr || !gt5photofile::look_from_settings(crop, border, caption, &look)) return;
    gt5photofile::Picture pic;
    pic.w = w; pic.h = h;
    pic.row = [=](unsigned y, uint8_t* rgb) {
        const uint8_t* s = bgr + (size_t)y * w * 3;
        for (size_t i = 0; i < (size_t)w * 3; i += 3) { rgb[i] = s[i + 2]; rgb[i + 1] = s[i + 1]; rgb[i + 2] = s[i]; }
    };
    std::filesystem::path out;
    if (gt5photofile::write_framed(file, look, pic, gt5shot::now(), &out))
        fprintf(stderr, "[photo] framed copy %s\n", gt5shot::utf8(out.filename()).c_str());
    else
        fprintf(stderr, "[photo] the framed copy of %s could not be written\n", gt5shot::utf8(file.filename()).c_str());
}

// ---- the panel ----------------------------------------------------------------------------------------------

void ui_build_photo()
{
    const ImGuiIO& io = ImGui::GetIO();
    const float sc = ui.scale > 0.0f ? ui.scale : 1.0f;
    AcquireSRWLockShared(&p.lk);
    const double focus = p.focus, fnum = p.fnum;
    const unsigned size = (unsigned)p.size;
    const bool can_streak = gt5_shutter_can() != 0;
    const int part = can_streak ? p.shutter : 0;
    const bool with = p.with_car;
    char last[200];
    memcpy(last, p.last, sizeof last);
    const bool last_ok = p.last_ok;
    const unsigned long long last_tick = p.last_tick;
    ReleaseSRWLockShared(&p.lk);
    const unsigned long long now = GetTickCount64();
    // No photo: the driver, or frame generation. A slow picture, or none for a while (the window was away), is neither.
    const int can = p.renderer.load();
    const bool framegen = can == PHOTO_NO_FRAMEGEN || (can == PHOTO_CAN && now - p.plan_tick.load() >= 1000 && now - p.open_tick.load() > 600 && rsx_fg_shows());
    const bool live = can != PHOTO_NO_DRIVER && !framegen;
    const unsigned n = p.n.load(), target = p.target.load();

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - 18.0f * sc), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.72f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f * sc, 10.0f * sc));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##photo", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove);
    const ImVec4 text(232 / 255.f, 234 / 255.f, 240 / 255.f, 1.0f), dim(150 / 255.f, 156 / 255.f, 172 / 255.f, 1.0f),
                 good(110 / 255.f, 205 / 255.f, 130 / 255.f, 1.0f), next(240 / 255.f, 180 / 255.f, 70 / 255.f, 1.0f);
    char line[256];
    if (fnum > 0.0) snprintf(line, sizeof line, "%s   %s %.1f m   f/%g", TX("Photo Mode", "照片模式"), TX("Focus", "对焦"), focus, fnum);
    else snprintf(line, sizeof line, "%s   %s %.1f m   %s", TX("Photo Mode", "照片模式"), TX("Focus", "对焦"), focus, TX("no blur", "无虚化"));
    if (part) {
        const size_t l = strlen(line);
        snprintf(line + l, sizeof line - l, "   1/%d s, %s", part, with ? TX("with the car", "跟随赛车") : TX("camera still", "镜头静止"));
    }
    if (p.win_w.load()) { const size_t l = strlen(line); snprintf(line + l, sizeof line - l, "   %u x %u", p.win_w.load() * size, p.win_h.load() * size); }
    ImGui::TextColored(text, "%s", line);
    const float title = ImGui::CalcTextSize(line).x;
    const char* const help = !p.pad_last.load()
        ? TX("1 2 focus   3 4 blur   5 size   Z C tilt   Enter save   P close", "1 2 对焦   3 4 虚化   5 尺寸   Z C 倾斜   回车 保存   P 关闭")
        : TX("Square Circle focus   Select blur   L3 size   Left Right tilt   Cross save   Triangle close", "方块 圆圈 对焦   选择键 虚化   L3 尺寸   左 右 倾斜   叉 保存   三角 关闭");
    if (!live) {
        ImGui::TextColored(next, "%s", !framegen ? TX("Photos don't work with this graphics driver", "此显卡驱动不支持拍照")
                                                                            : TX("Turn frame generation off first", "请先关闭帧生成"));
    } else {
        const float frac = target ? (float)n / (float)target : 0.0f;
        snprintf(line, sizeof line, "%u / %u", n, target);
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, n >= target ? good : ImVec4(64 / 255.f, 140 / 255.f, 230 / 255.f, 1.0f));
        ImGui::ProgressBar(frac > 1.0f ? 1.0f : frac, ImVec2(fmaxf(fmaxf(360.0f * sc, title), ImGui::CalcTextSize(help).x), 0.0f), line);
        ImGui::PopStyleColor();
        if (p.saving.load() && (!big.on.load() || n >= target)) ImGui::TextColored(dim, "%s", TX("Saving...", "正在保存..."));
        else if (last_tick && now - last_tick < 4000) {
            if (last_ok) ImGui::TextColored(good, "%s  %s", TX("Saved", "已保存"), last);
            else ImGui::TextColored(next, "%s", TX("Photo not saved. See the log.", "照片未保存。请查看日志。"));
        } else if (p.take.load() || big.on.load()) ImGui::TextColored(dim, "%s", TX("Saving when complete", "完成后保存"));
        else if (cellPad_race_pause_state() == 0) ImGui::TextColored(next, "%s", TX("Pause the race first", "请先暂停比赛"));
        else if (n >= target) ImGui::TextColored(good, "%s", TX("Ready. Enter, F8 or Cross: save", "就绪。回车、F8 或叉键：保存"));
        else ImGui::TextColored(dim, "%s", TX("Hold the camera still", "请保持镜头静止"));
    }
    ImGui::TextColored(dim, "%s", help);
    if (can_streak && live)
        ImGui::TextColored(dim, "%s", !p.pad_last.load()
            ? TX("6 shutter time   7 with the car or still", "6 快门时间   7 跟随赛车或静止")
            : TX("Start shutter time   Start held: with the car or still", "开始键 快门时间   按住开始键：跟随赛车或静止"));
    ImGui::End();
    ImGui::PopStyleVar(2);
}

}  // namespace gt5m
