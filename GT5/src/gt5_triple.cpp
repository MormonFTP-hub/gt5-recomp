// Triple screens: each of three screens around the player shows its own direction, as three windows of a car do.
//
// PS3_TRIPLE=1              three screens side by side, one wide desktop or a window over three (runtime libs/video/display_aspect.c says
//                           whether they are there; without them nothing here does anything). From the next start.
// PS3_TRIPLE_WIDTH          one screen's picture across, centimetres (60: a 27" screen)
// PS3_TRIPLE_DISTANCE       eye to the middle screen, centimetres (65)
// PS3_TRIPLE_ANGLE          how far the side screens are turned towards the player, degrees (45)
// PS3_TRIPLE_BEZEL          from one picture to the next, both frames together, millimetres (20). Where the graphics driver corrects for the
//                           frames itself, its correction counts and this doesn't. These four at once.
//
// The game draws one flat picture. Its projection is made in one function of the race camera (floats, column by column, the same in every
// release: [0] across, [5] up, [8] [9] the small shift for its smoothing, [10] [11] [14] the depth). Here it is made wide enough for what
// all three screens show, and the renderer is told how each screen looks into it (runtime libs/video/rsx_eyes.h: every 3D thing is drawn
// once for each). What the game leaves out or draws simpler because of its projection, it then does for all three. A flat picture can't reach
// a right angle; for screens that would, the distance counts as larger (rsx_eyes_distance).
//
// How much the screens show: what windows of their size at that distance would, so a car is as large as it is. The game's own view decides
// where it is narrower. In a replay and with the free camera it always does: the middle screen shows what the game's picture would, as far as
// the side screens' angle allows. Wanted wider while driving: a shorter distance.
//
// Two ways in. The scene asks the race camera's adapter; gt5_freecam.cpp wraps that call and comes here last, after the free camera and Photo
// Mode. The game's list of a race's views calls the same function by itself: src/native/ppu_natives.txt, hook:cam_projection.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <atomic>
#include <mutex>

#include "ppu_context.h"
#include "rsx_eyes.h"
#include "gt5_triple.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" int ps3_display_triple(float* hidden);
extern "C" float ps3_display_aspect(void);
extern "C" double gt5_setting_float(const char* key, double if_unset);
extern "C" void gt5_settings_on_change(const char* key, void (*fn)(const char* key, const char* old_value, const char* new_value, void* user), void* user);
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);
extern "C" int rsx_replay_on(void);              // libs/video/rsx_frame_rate.c: 1 a replay is on the screen, 0 no, -1 not known
extern "C" int gt5_freecam_on(void);

extern "C" int gt5_triple_on(void)
{
    static const bool on = ps3_display_triple(nullptr) != 0 && rsx_eyes_on() != 0;       // fixed at the start
    return on;
}

void (*g_gt5_triple_larger)(float);              // gt5_carlod.cpp, where a build has it: how much larger things are than the projection says

namespace {

std::mutex s_mx;                         // the four numbers, and one writer at a time for the renderer's list
rsx_eyes_rig s_rig;
thread_local bool t_later;
std::atomic<int> s_said{0};

// A number of the player's, kept to what a desk can have.
float number(const char* key, double unset, double lo, double hi)
{
    double v = gt5_setting_float(key, unset);
    if (!(v == v)) v = unset;
    return (float)(v < lo ? lo : v > hi ? hi : v);
}

void refresh()
{
    float hidden = 0.0f;
    ps3_display_triple(&hidden);
    rsx_eyes_rig r;
    r.width = number("PS3_TRIPLE_WIDTH", 60.0, 20.0, 300.0) * 0.01f;
    r.height = r.width * (3.0f + 2.0f * hidden) / ps3_display_aspect();
    r.distance = number("PS3_TRIPLE_DISTANCE", 65.0, 20.0, 500.0) * 0.01f;
    r.angle = number("PS3_TRIPLE_ANGLE", 45.0, 0.0, 90.0);
    r.bezel = hidden > 0.0f ? hidden * r.width : number("PS3_TRIPLE_BEZEL", 20.0, 0.0, 200.0) * 0.001f;
    r.hidden = hidden;
    const float d = rsx_eyes_distance(&r);
    std::lock_guard<std::mutex> lock(s_mx);
    if (!memcmp(&r, &s_rig, sizeof r)) return;
    s_rig = r;
    fprintf(stderr, "[triple] screens %.0f x %.0f cm at %.0f cm, turned %.0f degrees, %.0f mm between them%s", r.width * 100.0f, r.height * 100.0f,
            r.distance * 100.0f, r.angle, r.bezel * 1000.0f, hidden > 0.0f ? " (the graphics driver's)" : "");
    if (d > r.distance * 1.001f) fprintf(stderr, "; no picture reaches that far to the side, so it is one for %.0f cm", d * 100.0f);
    fprintf(stderr, "\n");
}
void changed(const char*, const char*, const char*, void*) { refresh(); }

float rd(uint32_t ea) { uint32_t w; memcpy(&w, vm_base + ea, 4); w = __builtin_bswap32(w); float f; memcpy(&f, &w, 4); return f; }
void wr(uint32_t ea, float f) { uint32_t w; memcpy(&w, &f, 4); w = __builtin_bswap32(w); memcpy(vm_base + ea, &w, 4); }

void loaded()
{
    if (!gt5_triple_on()) return;
    refresh();
    for (const char* key : {"PS3_TRIPLE_WIDTH", "PS3_TRIPLE_DISTANCE", "PS3_TRIPLE_ANGLE", "PS3_TRIPLE_BEZEL"}) gt5_settings_on_change(key, changed, nullptr);
    unsigned at = 0;
    if (gt5_ppu_hook_in_build("cam_projection", &at, nullptr)) fprintf(stderr, "[triple] the race camera's projection: 0x%08X\n", at);
    else fprintf(stderr, "[triple] this build doesn't know the race camera's projection in this release of the game: cars at the sides may be missing\n");
}
const int s_registered = (ps3_on_loaded(loaded), 0);

}  // namespace


extern "C" void gt5_triple_later(int on) { t_later = on != 0; }

extern "C" int gt5_triple_widen(float m[16], float middle[16])
{
    if (!gt5_triple_on()) return 0;
    const float sx = fabsf(m[0]), sy = fabsf(m[5]);
    if (!(sx > 1e-3f && sx < 1e3f && sy > 1e-3f && sy < 1e3f)) return 0;
    if (!(fabsf(sy / sx / ps3_display_aspect() - 1.0f) < 0.01f)) return 0;   // a mirror, half a screen, a menu's window: as they are
    std::lock_guard<std::mutex> lock(s_mx);
    rsx_eyes_rig r = s_rig;
    const float own = 0.5f * r.height * sy;                                  // from here a window of that size shows what the game's view does
    if (own > r.distance || rsx_replay_on() == 1 || gt5_freecam_on()) r.distance = own;
    const float d = rsx_eyes_distance(&r);
    rsx_eyes e;
    if (!rsx_eyes_triple(&r, d, &e)) return 0;
    const float wide = 1.0f / (1.01f * e.tan_x), high = 1.0f / (1.01f * e.tan_y), mx = 2.0f * d / r.width, my = 2.0f * d / r.height;
    if (middle) { memcpy(middle, m, 16 * sizeof *m); middle[0] = m[0] < 0.0f ? -mx : mx; middle[5] = m[5] < 0.0f ? -my : my; }
    m[0] = m[0] < 0.0f ? -wide : wide;
    m[5] = m[5] < 0.0f ? -high : high;
    rsx_eyes_publish(&e, wide, high);
    if (g_gt5_triple_larger) g_gt5_triple_larger(my / high);
    if (!s_said.fetch_or(1))
        fprintf(stderr, "[triple] the middle screen shows %.1f x %.1f degrees (the game's view: %.1f high); the game's one picture for the three: %.1f x %.1f\n",
                114.59156 * atan(1.0 / mx), 114.59156 * atan(1.0 / my), 114.59156 * atan(1.0 / sy), 114.59156 * atan(1.0 / wide), 114.59156 * atan(1.0 / high));
    return 1;
}

// src/native/ppu_natives.txt (hook:cam_projection): the race camera made a projection; r3 the result, r4 the camera.
extern "C" void gt5_hook_cam_projection(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    if (t_later || !gt5_triple_on()) return;
    const uint32_t ea = (uint32_t)r3;
    if (ea < 0x10000u || ea > 0xFFFFFFC0u || (ea & 3)) return;
    float m[16];
    for (int i = 0; i < 16; i++) m[i] = rd(ea + 4 * i);
    if (!gt5_triple_widen(m, nullptr)) return;
    wr(ea, m[0]);
    wr(ea + 20, m[5]);
}
