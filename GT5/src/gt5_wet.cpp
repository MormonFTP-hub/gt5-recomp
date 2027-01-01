// gt5_wet.cpp - [wet] "Wet road" (GT5_WET, on unless 0): rain leaves a wet road, puddles, a drying line and a grey sky on every track
//
// GT5 works out how much water lies on the road on every track, for the tyres: on the driven line and beside it, by the rain, the
// air and the cars. To be seen it is only on the few tracks that were built wet. With GT5_RAIN it rains on the others too, onto a
// road that looked dry. Here the game's own numbers become what is seen; nothing is worked out a second time, and nothing goes
// back: grip, lap times, replays and other players are as they were.
//
//   how wet       wrap:road_water, once a step of the race: the water and the weather, as the game has them
//   where         hook:ground_search, which finds the ground under every wheel. It knows the track's ground (every triangle a car can
//                 stand on, with its kind) and where each wheel is. From the triangles a thread of ours finds the hollows; where the
//                 wheels roll, the water goes first (gt5_wet_rule.h)
//   what it looks like   libs/video/rsx_wet.h and rsx_daylight.h, inside the track's own shaders. The clouds are the light's: the
//                 track's settings are changed by gt5_daylight.cpp, whose per-view call asks gt5_wet_course()
//
// Left alone: a track with a wet look of its own (its settings say so), and a race without a drop of water: no shader is touched
// there. A race that may see rain has its shaders from the start, so that the first drops don't stop the picture.
//
// Addresses, Europe 1.00: the water 0x45BBA4 (r3 the water, r4 the weather, f1 seconds), the ground 0x332B18 (r3 the searcher, r4 where).
#include "ppu_context.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "gt5_wet_rule.h"
#include "rsx_wet.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" int gt5_setting_bool(const char* key, int if_unset);
extern "C" void gt5_settings_on_change(const char* key, void (*fn)(const char*, const char*, const char*, void*), void* user);

namespace {

using namespace gt5wet;
static_assert(kSide == (int)RSX_WET_SIDE, "one map");

int64_t now_us() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
uint32_t rd32(uint32_t a) { return be32(vm_base + a); }
float rdf(uint32_t a) { return bef(vm_base + a); }
void wrf(uint32_t a, float v) { uint32_t u; memcpy(&u, &v, 4); u = __builtin_bswap32(u); memcpy(vm_base + a, &u, 4); }
bool guest(uint64_t a) { return a >= 0x10000 && a < 0xCFFF0000ull && !(a & 3); }
float sane(float v, float lo, float hi) { return v == v ? std::max(lo, std::min(hi, v)) : lo; }

bool s_found;                                    // both hooks are in this build
std::atomic<bool> s_on{false};                   // the setting
std::atomic<bool> s_armed{false};                // this race has water on it, or may get some
std::atomic<bool> s_may_rain{false};
std::atomic<bool> s_anew{false};                 // a race starts: nothing of the last one stays

// ---- the numbers ------------------------------------------------------------------------------------------------------------
std::mutex s_water_mx;
Water s_water;                                   // s_water_mx: the race's thread steps it, the picture's reads it
Weather s_weather;                               // s_water_mx, for the log
std::atomic<int64_t> s_water_us{0};
uint32_t s_water_at;                             // s_water_mx: the game's water, to know another race (a replay) by

// Testers: GT5_WET_TEST=<line>,<beside it>,<rain 0..12>,<clouds 0..1>: this much whatever the game says. To be seen only.
bool test_weather(Weather* w)
{
    static const char* const e = getenv("GT5_WET_TEST");
    if (!e || !*e) return false;
    return sscanf(e, "%f,%f,%f,%f", &w->line, &w->off, &w->rain, &w->clouds) >= 2;
}

// The weather hands out eight numbers by the last but one of its methods: the race's own weather keeps them in itself, a replay's
// in what was recorded. Which of the two it is, and where they lie, the method's first words tell.
uint32_t weather_numbers(uint32_t w, bool* recorded = nullptr)
{
    if (!guest(w) || !guest(rd32(w))) return 0;
    const uint32_t opd = rd32(rd32(w) + 0x1C);
    if (!guest(opd) || !guest(rd32(opd))) return 0;
    const uint32_t code = rd32(opd), first = rd32(code);
    if ((first & 0xFC1F0000u) != 0x80030000u) return 0;                          // lwz rX, N(r3)
    const uint32_t at = first & 0xFFFFu;
    if (at >= 0x20 && at < 0x1000) return w + at;
    if (at != 4 || !guest(rd32(w + 4))) return 0;
    for (uint32_t i = 1; i < 8; i++) {                                           // lwz rX, N(r8): the first of the eight
        const uint32_t v = rd32(code + 4 * i);
        if ((v & 0xFC1F0000u) != 0x80080000u) continue;
        if (recorded) *recorded = true;
        return rd32(w + 4) + (v & 0xFFFFu);
    }
    return 0;
}

// ---- the ground and the wheels ------------------------------------------------------------------------------------------------
struct Raw {                                     // the game's ground as it lay in its memory
    std::vector<uint8_t> points, tris;
    uint32_t kind[256];
};
std::mutex s_raw_mx;
std::unique_ptr<Raw> s_raw;                      // s_raw_mx: not looked at yet
struct Seen { uint32_t mesh = 0, points = 0, tris = 0, length = 0; bool operator==(const Seen& o) const { return mesh == o.mesh && points == o.points && tris == o.tris && length == o.length; } };
std::mutex s_seen_mx;
Seen s_seen;                                     // s_seen_mx
std::atomic<uint32_t> s_seen_mesh{0}, s_seen_tris{0};

// Where wheels are. Many write, the map's thread reads; one that is overwritten before it is read is no loss.
constexpr uint32_t kRing = 4096;
struct Spot { std::atomic<float> x{0}, z{0}; };
Spot s_ring[kRing];
std::atomic<uint32_t> s_head{0};

void take_ground(uint32_t run)
{
    if (!guest(run)) return;
    const uint32_t m = rd32(run), attr = rd32(run + 4);
    if (!guest(m)) return;
    const Seen now = { m, rd32(m + 0x7C), rd32(m + 0x84), rd32(m + 0x14) };
    if (now.mesh == s_seen_mesh.load(std::memory_order_relaxed) && now.tris == s_seen_tris.load(std::memory_order_relaxed)) return;
    std::lock_guard<std::mutex> lk(s_seen_mx);
    if (now == s_seen) return;
    s_seen = now;
    s_seen_mesh.store(m, std::memory_order_relaxed);
    s_seen_tris.store(now.tris, std::memory_order_relaxed);
    const uint32_t pt = rd32(m + 0x80), tr = rd32(m + 0x88);
    const bool ok = now.points >= 3 && now.points < 4000000 && now.tris >= 1 && now.tris < 8000000 && guest(pt) && guest(tr) &&
                    (uint64_t)pt + 12ull * now.points < 0xD0000000ull && (uint64_t)tr + 16ull * now.tris < 0xD0000000ull;
    if (!ok) {
        fprintf(stderr, "[wet] this track's ground isn't what was expected (0x%08X: %u points at 0x%08X, %u triangles at 0x%08X): puddles by chance\n", m, now.points, pt, now.tris, tr);
        return;
    }
    std::unique_ptr<Raw> r(new Raw);
    r->points.assign(vm_base + pt, vm_base + pt + 12ull * now.points);
    r->tris.assign(vm_base + tr, vm_base + tr + 16ull * now.tris);
    uint32_t most = 0;
    for (size_t i = 3; i < r->tris.size(); i += 16) most = std::max<uint32_t>(most, r->tris[i]);
    const uint32_t rec = guest(attr) ? rd32(attr + 4) : 0;
    for (uint32_t i = 0; i < 256; i++) r->kind[i] = guest(rec) && i <= most ? rd32(rec + i * 144u + 0x44) : 0xFFFFFFFFu;
    std::lock_guard<std::mutex> lk2(s_raw_mx);
    s_raw = std::move(r);
}

// ---- the map's thread ----------------------------------------------------------------------------------------------------------
std::mutex s_eye_mx;
float s_eye[2];                                  // s_eye_mx
bool s_eye_ok;
int64_t s_eye_us;                                // s_eye_mx
std::atomic<int> s_mid[2];                       // the map the renderer has is round this place
std::atomic<bool> s_mid_ok{false}, s_line_clear{false};
std::atomic<bool> s_runs{false};
std::mutex s_wake_mx;
std::condition_variable& s_wake = *new std::condition_variable;      // never taken down: the thread may wait on it as the program ends

// Testers: GT5_WET_DUMP=1: wet_map.ppm in the port's folder, the map as it is (red low ground, green the line, blue hard ground).
void dump(const std::vector<uint8_t>& m)
{
    static const char* const e = getenv("GT5_WET_DUMP");
    if (!e || *e != '1') return;
    FILE* f = fopen("wet_map.ppm", "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", kSide, kSide);
    for (size_t i = 0; i < m.size(); i += 4) fwrite(&m[i], 1, 3, f);
    fclose(f);
}

void map_thread()
{
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#endif
    Ground ground;
    Line line;
    std::vector<uint8_t> map((size_t)kSide * kSide * 4u);
    bool noise = false, fresh = false, have = false;
    int mid[2] = {}, said = 0;
    uint32_t tail = s_head.load();
    size_t rolled = 0;
    double drawn = -1e9, dumped = -1e9;
    for (;;) {
        {
            std::unique_lock<std::mutex> lk(s_wake_mx);
            if (!s_armed.load()) {
                s_wake.wait(lk, [] { return s_armed.load(); });
                tail = s_head.load();
            } else s_wake.wait_for(lk, std::chrono::milliseconds(50));
        }
        const double now = (double)now_us() / 1e6;
        if (!noise) { rsx_wet_noise(map.data()); noise = true; }
        if (s_line_clear.exchange(false)) { line.clear(); rolled = 0; tail = s_head.load(); fresh = true; }
        std::unique_ptr<Raw> raw;
        { std::lock_guard<std::mutex> lk(s_raw_mx); raw = std::move(s_raw); }
        if (raw) {
            const int64_t t0 = now_us();
            std::vector<Point> p;
            std::vector<Tri> t;
            line.clear();
            rolled = 0;
            if (mesh_of(raw->points.data(), raw->points.size() / 12, raw->tris.data(), raw->tris.size() / 16, raw->kind, &p, &t)) {
                ground.take(std::move(p), std::move(t));
                if (++said <= 40)
                    fprintf(stderr, "[wet] the track's ground: %zu points, %zu of %zu triangles to drive on, %zu tiles; a hollow is %.2f cm deep in the middle, %.2f for the lowest seventh; %.0f ms\n",
                            raw->points.size() / 12, ground.triangles(), raw->tris.size() / 16, ground.tiles(), ground.middle(), ground.middle() + ground.spread(), (double)(now_us() - t0) / 1000.0);
            } else {
                ground.clear();
                if (++said <= 40) fprintf(stderr, "[wet] the track's ground doesn't add up: puddles by chance\n");
            }
            fresh = true;
        }
        const uint32_t head = s_head.load(std::memory_order_acquire);
        if (head - tail > kRing) tail = head - kRing;
        for (; tail != head; tail++) line.wheel(s_ring[tail % kRing].x.load(std::memory_order_relaxed), s_ring[tail % kRing].z.load(std::memory_order_relaxed), now);
        int want[2];
        {
            std::lock_guard<std::mutex> lk(s_eye_mx);
            if (!s_eye_ok) continue;
            for (int i = 0; i < 2; i++) want[i] = have && std::fabs(s_eye[i] - (float)mid[i]) < 0.7f * kTile ? mid[i] : middle_for(s_eye[i]);
        }
        const bool moved = !have || want[0] != mid[0] || want[1] != mid[1];
        if (!moved && !fresh && !(line.rolled() != rolled && now - drawn > 1.0)) continue;
        const int64_t t0 = now_us();
        mid[0] = want[0];
        mid[1] = want[1];
        rolled = line.rolled();
        fill_map(map.data(), mid[0], mid[1], &ground, line);
        rsx_wet_map(map.data());
        s_mid[0].store(mid[0]);
        s_mid[1].store(mid[1]);
        s_mid_ok.store(true);
        have = true;
        fresh = false;
        drawn = now;
        static int maps;
        if (++maps <= 3 || (maps % 200 == 0 && maps <= 4000))
            fprintf(stderr, "[wet] map %d round %d, %d in %.1f ms; %zu times half a metre rolled over\n", maps, mid[0], mid[1], (double)(now_us() - t0) / 1000.0, rolled);
        if (now - dumped > 5.0) { dumped = now; dump(map); }
    }
}

void arm()
{
    if (s_armed.load(std::memory_order_relaxed)) return;
    { std::lock_guard<std::mutex> lk(s_wake_mx); s_armed.store(true); }
    if (!s_runs.exchange(true)) std::thread(map_thread).detach();
    s_wake.notify_all();
}

// ---- what is drawn --------------------------------------------------------------------------------------------------------------
struct Release { uint32_t lod, own; };           // where a track's settings say that it has a wet look of its own
constexpr Release kReleases[] = { { 0x16C4, 0x48 }, { 0x16D0, 0x58 }, { 0x16D8, 0x60 } };     // 1.00, 2.01, 2.11 and 2.17
uint32_t s_param;                                // these: the thread that draws
bool s_shown;
std::atomic<bool> s_own_look{false};
int64_t s_drawn_us;
std::atomic<int64_t> s_course_us{0};
std::atomic<bool> s_plain{false}, s_plain_next{false}, s_is_shown{false};
std::atomic<int> s_tell{0};                      // lines still to come about the road of the race that began
std::atomic<float> s_begin{-1.0f};               // water for its first step, below 0 the game's own

void nothing()
{
    if (!s_shown) return;
    s_shown = false;
    s_is_shown.store(false);
    rsx_wet_now n = {};
    n.off = -1.0f;
    rsx_wet_set(&n);
    fprintf(stderr, "[wet] the road is as the track has it\n");
}

void tell_log(const Water& w, const Weather& g)
{
    static int64_t at;
    static int said;
    const int64_t now = now_us();
    if (said >= 200 || now - at < 15000000) return;
    at = now;
    said++;
    fprintf(stderr, "[wet] the game: water %.3f on the line, %.3f beside it, rain %.2f, clouds %.2f; shown: %.2f, %.2f, puddles %.2f, rain %.2f, clouds %.2f\n",
            g.line, g.off, g.rain, g.clouds, w.line, w.off, w.pool, w.rain, w.cover);
}

void setting(const char*, const char*, const char*, void*)
{
    const bool on = gt5_setting_bool("GT5_WET", 1) != 0;
    if (s_on.exchange(on) != on) fprintf(stderr, "[wet] wet roads: %s\n", !on ? "no" : s_found ? "yes" : "can't be had in this executable");
}

void loaded()
{
    s_found = gt5_ppu_hook_in_build("road_water", nullptr, nullptr) != 0 && gt5_ppu_hook_in_build("ground_search", nullptr, nullptr) != 0;
    gt5_settings_on_change("GT5_WET", setting, nullptr);
    setting(nullptr, nullptr, nullptr, nullptr);
}
struct AtLoad { AtLoad() { ps3_on_loaded(loaded); } } s_at_load;

PPU_THREAD_LOCAL float t_dt;
PPU_THREAD_LOCAL float t_line;                   // the water on the line after the step before

}  // namespace

// ---- called by others --------------------------------------------------------------------------------------------------------------

extern "C" int gt5_wet_found(void) { return s_found ? 1 : 0; }
// gt5_carlod.cpp, gt5_freecam.cpp: the track's per-view call and the camera are needed.
extern "C" int gt5_wet_wanted(void) { return (s_on.load(std::memory_order_relaxed) && s_armed.load(std::memory_order_relaxed)) || s_is_shown.load(std::memory_order_relaxed) ? 1 : 0; }

// gt5_racesave.cpp: how wet the line of the race that runs is, 0..1; below 0: not known (the game's step of the water isn't in this build).
static std::atomic<float> s_line_now{-1.0f};
extern "C" float gt5_wet_line(void) { return s_line_now.load(std::memory_order_relaxed); }

// gt5_rain.cpp: a race starts, and this is whether it may rain in it.
extern "C" void gt5_wet_race(int may_rain, float water)
{
    if (!s_found) return;
    s_may_rain.store(may_rain != 0);
    s_begin.store(water);
    s_anew.store(true);
    s_tell.store(3);
    if (may_rain && s_on.load()) arm();
    else s_armed.store(false);                   // the first drop of water sees to it
}

// gt5_daylight.cpp, before every view of the track is prepared, on the thread that draws: 0 = the road stays as it is, 1 = it is wet
// here, or may be soon. *cover: the clouds, 0..1.
extern "C" int gt5_wet_course(uint32_t param, uint32_t lod, float* cover)
{
    *cover = 0.0f;
    const int64_t now = now_us();
    s_course_us.store(now, std::memory_order_relaxed);
    bool own = true;
    for (const Release& r : kReleases) if (r.lod == lod) own = vm_base[param + r.own] != 0;
    if (param != s_param || own != s_own_look.load(std::memory_order_relaxed)) {
        s_param = param;
        s_own_look.store(own);
        s_plain.store(s_plain_next.load());
        if (s_armed.load()) fprintf(stderr, "[wet] a track at 0x%08X: %s\n", param, own ? "it has a wet look of its own" : "ours");
        // The race before may have ended wet; this one tells its own numbers when it runs.
        std::lock_guard<std::mutex> lk(s_water_mx);
        if (now - s_water_us.load() > 500000) s_water = Water();
    }
    if (!s_on.load(std::memory_order_relaxed) || !s_armed.load(std::memory_order_relaxed) || own) { nothing(); return 0; }
    Water w;
    Weather g;
    {
        std::lock_guard<std::mutex> lk(s_water_mx);
        w = s_water;
        g = s_weather;
    }
    if (!s_may_rain.load(std::memory_order_relaxed) && !(w.begun && (w.wet || w.cover > 0.0f))) { nothing(); return 0; }
    *cover = w.cover;
    if (now - s_drawn_us < 3000 && s_shown) return 1;                            // another view of the same picture
    s_drawn_us = now;
    rsx_wet_now n = {};
    n.line = w.line;
    n.off = w.off;
    n.pool = w.pool;
    n.rain = w.rain;
    n.time = w.time;
    n.plain = s_plain.load(std::memory_order_relaxed);
    if (s_mid_ok.load()) { n.at[0] = (float)s_mid[0].load(); n.at[1] = (float)s_mid[1].load(); }
    else { n.at[0] = n.at[1] = 1e7f; }                                            // no map yet: chance alone
    rsx_wet_set(&n);
    if (!s_is_shown.load(std::memory_order_relaxed)) s_is_shown.store(true);
    if (!s_shown) {
        s_shown = true;
        fprintf(stderr, "[wet] the road shows its water\n");
    }
    tell_log(w, g);
    return 1;
}

// gt5_daylight.cpp: the race view's camera, where it stands on the map.
extern "C" void gt5_wet_camera(float x, float z)
{
    if (!(std::fabs(x) < 5e4f && std::fabs(z) < 5e4f)) return;
    const int64_t now = now_us();
    std::lock_guard<std::mutex> lk(s_eye_mx);
    // Two players on one screen can be far apart, and there is one map: it stays with the one it is at.
    if (s_eye_ok && now - s_eye_us < 100000 && std::max(std::fabs(x - s_eye[0]), std::fabs(z - s_eye[1])) > 150.0f) return;
    s_eye[0] = x;
    s_eye[1] = z;
    s_eye_us = now;
    s_eye_ok = true;
}

// Once a picture on the window's thread. 1: whether the track's per-view call is needed has changed.
extern "C" int gt5_wet_frame(void)
{
    static int was;
    if (s_is_shown.load(std::memory_order_relaxed) && now_us() - s_course_us.load(std::memory_order_relaxed) > 1500000) {
        // No track in the picture any more: a menu, a film. The renderer's shaders are the game's own again.
        rsx_wet_now n = {};
        n.off = -1.0f;
        rsx_wet_set(&n);
        s_is_shown.store(false);
    }
    const int w = gt5_wet_wanted();
    if (w == was) return 0;
    was = w;
    return 1;
}

// gt5_extradetail.cpp, once a second in a race, as gt5_daylight_second(): a card that can't keep up draws the water more plainly
// from the next track on.
extern "C" void gt5_wet_second(int race, float full, float card)
{
    static int behind;
    if (!race || !s_is_shown.load(std::memory_order_relaxed)) { behind = 0; return; }
    behind = full < 0.95f && card > 0.93f ? behind + 1 : 0;
    if (behind != 10 || s_plain_next.exchange(true)) return;
    fprintf(stderr, "[wet] the graphics card is behind: plainer water on the next track\n");
}

// ---- the hooks (src/native/ppu_natives.txt) ------------------------------------------------------------------------------------------

// wrap:road_water: r3 the water (a word that leads to it: line, its warmth, beside it, its warmth), r4 the weather, f1 seconds.
extern "C" int gt5_pre_road_water(ppu_context* ctx)
{
    t_dt = (float)ctx->fpr[1];
    const float begin = s_begin.load(std::memory_order_relaxed);
    if (begin < 0.0f) return 0;
    // The game fills the road when it builds the race, from numbers the rain's choice came too late for, and again as the race starts or
    // starts anew: water that jumps in one step is such a beginning.
    const uint32_t s = (uint32_t)ctx->gpr[3], w = guest(s) ? rd32(s) : 0;
    if (!guest(w)) return 0;
    bool recorded = false;
    if (weather_numbers((uint32_t)ctx->gpr[4], &recorded) && recorded) return 0;      // a replay
    if (s_tell.load(std::memory_order_relaxed) != 3 && std::abs(rdf(w + 4) - t_line) < 0.1f) return 0;
    wrf(w + 4, begin); wrf(w + 0xC, begin);
    return 0;
}
extern "C" void gt5_hook_road_water(ppu_context*, uint64_t r3, uint64_t r4, uint64_t, uint64_t)
{
    const int tell = s_tell.load(std::memory_order_relaxed);
    const uint32_t s = (uint32_t)r3, w = guest(s) ? rd32(s) : 0;
    if (!guest(w)) return;
    s_line_now.store(sane(rdf(w + 4), 0, 1), std::memory_order_relaxed);
    if (!tell && !s_on.load(std::memory_order_relaxed) && s_begin.load(std::memory_order_relaxed) < 0.0f) return;
    Weather g;
    g.line = t_line = sane(rdf(w + 4), 0, 1);
    g.off = sane(rdf(w + 0xC), 0, 1);
    bool recorded = false;
    if (const uint32_t n = weather_numbers((uint32_t)r4, &recorded)) {
        g.rain = sane(rdf(n + 8), 0, 12);
        g.snow = sane(rdf(n + 12), 0, 1);
        g.clouds = sane(rdf(n + 28), 0, 1);
    }
    if (tell) {                                        // at the race's first step, half a minute and two minutes in
        static float gone;                         // the race's own thread
        static const float at[3] = { 120.0f, 30.0f, 0.0f };
        gone = tell == 3 ? 0.0f : gone + t_dt;
        if (gone >= at[tell - 1]) {
            fprintf(stderr, "[wet] %.0f s into the race: water %.3f on the line, %.3f beside it, rain %.2f, clouds %.2f\n", (double)gone, (double)g.line, (double)g.off, (double)g.rain, (double)g.clouds);
            s_tell.store(tell - 1);
        }
        if (!s_on.load(std::memory_order_relaxed)) return;
    }
    test_weather(&g);
    if (recorded) s_may_rain.store(false, std::memory_order_relaxed);             // no race of ours: what the last one might have had says nothing here
    if (g.off > 0.002f || g.line > 0.002f || g.rain > 0.02f) arm();
    else if (!s_armed.load(std::memory_order_relaxed)) return;
    const int64_t now = now_us(), before = s_water_us.exchange(now, std::memory_order_relaxed);
    bool anew;
    {
        std::lock_guard<std::mutex> lk(s_water_mx);
        if (s_anew.exchange(false) || (w != s_water_at && now - before > 300000)) s_water = Water();
        s_water_at = w;
        anew = s_water.step(g, t_dt, s_may_rain.load(std::memory_order_relaxed));
        s_weather = g;
        if (!s_water.wet && s_water.cover <= 0.0f && !s_may_rain.load(std::memory_order_relaxed)) s_armed.store(false);     // dry again
    }
    if (anew) s_line_clear.store(true);
}

// hook:ground_search: r3 the searcher (+4 the track's ground), r4 where (x, y up, z).
extern "C" void gt5_hook_ground_search(ppu_context*, uint64_t r3, uint64_t r4, uint64_t, uint64_t)
{
    if (!s_armed.load(std::memory_order_relaxed) || !s_on.load(std::memory_order_relaxed) || s_own_look.load(std::memory_order_relaxed)) return;
    const uint32_t self = (uint32_t)r3, at = (uint32_t)r4;
    if (!guest(self) || !guest(at)) return;
    take_ground(rd32(self + 4));
    Spot& s = s_ring[s_head.fetch_add(1, std::memory_order_acq_rel) % kRing];
    s.x.store(rdf(at), std::memory_order_relaxed);
    s.z.store(rdf(at + 8), std::memory_order_relaxed);
}
