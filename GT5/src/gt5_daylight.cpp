// gt5_daylight.cpp - [daylight] "Time of day" (PS3_DAYLIGHT): every track at dawn, by day, at dusk or at night. Off (the track's
// own light) unless chosen; nothing of the game is touched then.
//
// A track of the game is made for one light. Its shadows and the way its sun and sky fall on every wall are baked into the
// models as two numbers a vertex: how much of the sun and how much of the sky it sees. The colours they are multiplied with,
// the haze, the light on the cars and the exposure are not baked: they stand in the track's settings (its "environment
// parameter") and every shader takes them from there. So an hour of the day is a set of factors on those settings
// (the runtime's libs/video/rsx_daylight_math.h). The light goes on coming from where the shadows were baked: by day the sun,
// by night the moon. What the settings can't do (lamps on the road, the colours of a dusk sky, stars) the renderer adds inside
// the game's own shaders (libs/video/rsx_daylight.c).
//
// Two kinds of tracks:
//   - Tracks with one light: the settings are changed where they lie, before the track is drawn (gt5_carlod.cpp's wrapper of the
//     per-view call, which knows them). The game's number is kept beside ours (gt5_daylight_rule.h, Keep), and put back when the
//     setting goes off. The haze is worked out from the settings by one function (wrap:haze_make); what it hands out is changed
//     there, as its two parts change by different factors.
//   - Tracks with a day and night of their own: their settings are left alone. The scene asks the race's clock which hour it is
//     (wrap:scene_update); it is told ours, and only there, so the race and its display keep their time.
//
// The game measures the picture and sets the exposure so that every scene comes out about as bright: a night would become
// a grey day. wrap:exposure_update runs around that: the goal is lowered by how dark the hour is meant to be, for that call alone.
// A track without it gets the eye's share in its lights.
//
// The road the lamps stand along is learnt: where a car has driven a whole lap is the road. It is kept in the folder "daylight",
// a file a track, so the lamps are there from the start the next time. The headlights are the game's own lamp pass (gt5_headlamps.cpp
// switches the lamps on) and cones of ours for the player's car and those around it, as the game lights the road with four lamps only.
//
// Addresses, Europe 1.00: the settings' fields 0x4C1C60 (per view), 0x4C2790; haze 0x9596A4; exposure 0x4A49FC; the scene 0x470E18.
#include "ppu_context.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

#include "gt5_daylight_rule.h"
#include "gt5_telemetry.h"
#include "rsx_daylight.h"
#include "rsx_daylight_math.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*));
extern "C" uint64_t ppu_guest_call(uint32_t opd, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7);
extern "C" PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
extern "C" size_t gt5_setting_str(const char* key, char* buf, size_t cap);
extern "C" void gt5_settings_on_change(const char* key, void (*fn)(const char*, const char*, const char*, void*), void* user);
extern "C" void gt5_telemetry_refresh_wants(void);
extern "C" unsigned gt5_race_course(void);
extern "C" int gt5_wet_course(uint32_t param, uint32_t lod, float* cover);         // gt5_wet.cpp: "Wet road", and the clouds over it
extern "C" int gt5_wet_wanted(void);
extern "C" int gt5_wet_frame(void);
extern "C" void gt5_wet_camera(float x, float z);
extern "C" int rsx_card_known(char* name, size_t n, unsigned* own_mb, int* shared);   // the renderer's own word about the card
struct gt5_func_entry {
    uint32_t addr;
    void (*func)(ppu_context*);
    const char* name;
};
extern "C" const gt5_func_entry function_table[];
extern "C" const uint64_t function_table_count;

namespace {

using namespace gt5day;

// ---- the setting ----------------------------------------------------------------------------------------------------------
std::mutex s_choice_mx;
Choice s_choice;                                 // s_choice_mx
double s_passed_h;                               // s_choice_mx; "The day goes by": hours gone
std::atomic<bool> s_on{false};
std::atomic<void (*)(void)> s_track_refresh{nullptr};     // gt5_carlod.cpp knows the track's per-view call: its wrapper goes in with this
bool s_haze, s_expose, s_clock;                  // the hooks this build has
bool s_own_lamps = true, s_track_lamps = true;   // testers: GT5_DAYLIGHT_LAMPS, bit 0 the cars', bit 1 the track's

// ---- the track's settings ---------------------------------------------------------------------------------------------------
// The fields of the light that change, by release: the game added a few settings before them (0, 0xC or 0x14 bytes).
struct Field { uint32_t at; int n; char by; };   // by: 's' sun, 'k' sky, 'S' the sun's brightness alone, 'f' that too, at Release.flare
constexpr Field kFields[] = {
    { 0x090, 3, 'k' },                           // the sky's light, one colour
    { 0x0A0, 18, 'k' },                          //   from six sides (cars)
    { 0x0E8, 48, 'k' },                          //   as a sphere (cars)
    { 0x1BC, 3, 's' }, { 0x1C8, 3, 's' },        // the sun, and its highlight
    { 0x1D4, 3, 'k' },
    { 0x1534, 3, 'S' }, { 0, 1, 'f' },           // the glare round the sun, the flare in the lens (2.11 has one more before that one: how many flares)
};
constexpr size_t kNumbers = 3 + 18 + 48 + 3 + 3 + 3 + 3 + 1 + 3;    // the last three: the false light under the cars
constexpr size_t kSunNo = 3 + 18 + 48, kSkyNo = 0;                   // which of the numbers are the sun's colour and the sky's
constexpr uint32_t kSunAt = 0x1AC, kSunCol = 0x1BC, kSkyCol = 0x090, kFog = 0x1574, kFogEnd = 0x1640;

struct Release { uint32_t lod, shift, pseudo, sets, count, scene, hour, clock_slot, late, flare; };
constexpr Release kReleases[] = {
    { 0x16C4, 0x00, 0x60, 0x1BC8, 0x1BD8, 0x58, 0x38, 0x44, 0x00, 0x1794 },   // 1.00
    { 0x16D0, 0x0C, 0x70, 0x1BF0, 0x1C04, 0x60, 0x48, 0x48, 0x20, 0x17A0 },   // 2.01
    { 0x16D8, 0x14, 0x78, 0x1BF8, 0x1C0C, 0x68, 0x50, 0x48, 0x20, 0x17AC },   // 2.11 and 2.17
};
const Release* s_rel;

// Written by the thread that draws the track, read by the others.
Keep<kNumbers> s_keep;
Keep<1> s_hour_keep;
std::atomic<uint32_t> s_param{0};
std::atomic<int64_t> s_course_us{0};             // when the track was last drawn
std::atomic<bool> s_static{false};               // ... with our factors
std::atomic<bool> s_wrote{false};                // the game's numbers aren't all back yet
std::atomic<int64_t> s_auto_us{0};               // the game's exposure last ran
int64_t s_since_us;                              // this track has been drawn since
std::mutex s_light_mx;
rsx_dl_light s_light;                            // s_light_mx: the hour's light, for all threads
float s_told_hour = -2.0f, s_told_gain = 0.0f, s_told_cover = 0.0f;     // what the renderer was told (s_light_mx)
int s_told_real;                                 // s_light_mx: with this track's sun and sky
int64_t s_pass_us;

int64_t now_us() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
uint32_t rd32(uint32_t a) { uint32_t v; memcpy(&v, vm_base + a, 4); return __builtin_bswap32(v); }
void wr32(uint32_t a, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + a, &v, 4); }
float rdf(uint32_t a) { return f32(rd32(a)); }
void wrf(uint32_t a, float f) { wr32(a, bits(f)); }
bool guest(uint64_t a) { return a >= 0x10000 && a < 0xCFFF0000ull && !(a & 3); }
float bright(const float c[3]) { return 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2]; }
bool sane(float v) { return v == v && std::fabs(v) < 1e6f; }

const Release* release_of(uint32_t lod)
{
    for (const Release& r : kReleases) if (r.lod == lod) return &r;
    return nullptr;
}

float hour_now()                                 // < 0: the track's own
{
    std::lock_guard<std::mutex> lk(s_choice_mx);
    if (s_choice.hour < 0.0f || !s_choice.passes) return s_choice.hour;
    return (float)std::fmod(s_choice.hour + s_passed_h, 24.0);
}

// The hour moves on while a track is drawn: an hour a minute, not while a menu or a pause holds the picture's thread.
void pass_time(int64_t now)
{
    const int64_t d = now - s_pass_us;
    if (d < 4000) return;                        // another view of the same picture
    s_pass_us = now;
    std::lock_guard<std::mutex> lk(s_choice_mx);
    if (s_choice.passes && d < 250000) s_passed_h += (double)d / 60e6;
}

// The renderer's part, and the hour's light for the hooks. gain: see rsx_dl_set_hour.
// cover: the clouds of "Wet road", 0..1. real: this is the track's sun and sky.
void tell(float hour, const float dir[3], const float sun[3], const float sky[3], float gain, float cover, int real)
{
    std::lock_guard<std::mutex> lk(s_light_mx);
    if (std::fabs(hour - s_told_hour) < 0.0008f && gain == s_told_gain && real == s_told_real && std::fabs(cover - s_told_cover) < 0.002f && (cover > 0.0f) == (s_told_cover > 0.0f)) return;
    s_told_hour = hour;
    s_told_gain = gain;
    s_told_cover = cover;
    s_told_real = real;
    rsx_dl_base b;
    memcpy(b.dir, dir, sizeof b.dir);
    memcpy(b.sun, sun, sizeof b.sun);
    memcpy(b.sky, sky, sizeof b.sky);
    rsx_dl_light_at(&b, hour, &s_light);
    rsx_dl_clouds(&b, cover, &s_light);
    rsx_dl_set_hour(hour, dir, sun, sky, gain, cover);
}
void tell_off()
{
    const float d[3] = { 0, 1, 0 }, c[3] = { 1, 1, 1 };
    tell(-1.0f, d, c, c, 1.0f, 0.0f, 0);
}

bool has_own_night(uint32_t param) { return vm_base[param + s_rel->sets] != 0 && rd32(param + s_rel->count) - 1u < 64u; }

void scale_all(uint32_t param, const float sun[3], const float sky[3], const float pseudo[3], int* fresh)
{
    const float s = bright(sun);
    size_t i = 0;
    for (const Field& f : kFields)
        for (int k = 0; k < f.n; k++, i++)
            *fresh += s_keep.scale(i, param + (f.by == 'f' ? s_rel->flare : f.at + s_rel->shift) + 4u * (uint32_t)k, f.by == 'k' ? sky[k % 3] : f.by == 's' ? sun[k % 3] : s, rd32, wr32);
    for (int k = 0; k < 3; k++, i++) *fresh += s_keep.scale(i, param + s_rel->pseudo + 4u * (uint32_t)k, pseudo[k], rd32, wr32);
}

// ---- the clock of the tracks with a night -------------------------------------------------------------------------------------
PPU_THREAD_LOCAL bool s_in_scene;                // the scene is asking
PPU_THREAD_LOCAL int s_scene_ms;
constexpr int kClocks = 4;                       // classes of clocks seen; the game has two or three
struct Clock { std::atomic<uint32_t> opd{0}; void (*fn)(ppu_context*) = nullptr; };
Clock s_clocks[kClocks];

void clock_asked(int i, ppu_context* ctx)
{
    if (s_in_scene) { ctx->gpr[3] = (uint64_t)(int64_t)s_scene_ms; return; }
    s_clocks[i].fn(ctx);
    while (g_trampoline_fn) {
        void (*tf)(void*) = g_trampoline_fn;
        g_trampoline_fn = nullptr;
        tf(ctx);
    }
}
template <int I> void clock_n(ppu_context* ctx) { clock_asked(I, ctx); }
void (*const kClockWrap[kClocks])(ppu_context*) = { clock_n<0>, clock_n<1>, clock_n<2>, clock_n<3> };

bool clock_ready(uint32_t opd)
{
    if (!guest(opd)) return false;
    int free = -1;
    for (int i = 0; i < kClocks; i++) {
        const uint32_t o = s_clocks[i].opd.load(std::memory_order_acquire);
        if (o == opd) return true;
        if (!o && free < 0) free = i;
    }
    if (free < 0) return false;
    const uint32_t code = rd32(opd);
    void (*fn)(ppu_context*) = nullptr;
    for (uint64_t k = 0; k < function_table_count && !fn; k++) if (function_table[k].addr == code) fn = function_table[k].func;
    if (!fn) return false;
    s_clocks[free].fn = fn;
    s_clocks[free].opd.store(opd, std::memory_order_release);
    ppu_register_function(opd, kClockWrap[free]);
    wr32(opd, opd);
    fprintf(stderr, "[daylight] the race's clock (0x%08X) tells the scene the chosen hour\n", code);
    return true;
}

// ---- the road and its lamps ---------------------------------------------------------------------------------------------------
struct Road {
    unsigned course = 0;
    bool known = false, tried = false;
    int off = 0;                                 // how long the player has been away from every lamp of it
    std::vector<Lamp> lamps;
    Trail trail[GT5_RADAR_MAX + 1];              // [0] the player's
    double lit = 0.0;                            // 0..1: the lamps come on slowly
} s_road;                                        // the window's thread alone
struct Eye { bool ok = false; float at[3] = {}, look[3] = {}; };
std::mutex s_eye_mx;
Eye s_eye;                                       // s_eye_mx
// How many lamps at once. A weak card begins with eight; one that can't keep up in a race gets fewer from the next track on, never
// while it is driven on.
std::atomic<int> s_most{0}, s_most_next{(int)RSX_DL_LAMPS};
void lamps_for_track()
{
    if (!s_most.load(std::memory_order_relaxed)) {
        unsigned mb = 0;
        int shared = 0;
        if (rsx_card_known(nullptr, 0, &mb, &shared) && (shared || (mb && mb < 4500))) s_most_next.store(8);
    }
    const int n = s_most_next.load(std::memory_order_relaxed);
    if (s_most.exchange(n) != n) fprintf(stderr, "[daylight] at most %d lamps at once\n", n);
}

std::filesystem::path road_file(unsigned course)
{
    char n[40];
    snprintf(n, sizeof n, "%03u.road", course);
    return std::filesystem::path("daylight") / n;
}
FILE* open_file(const std::filesystem::path& p, bool write)
{
#ifdef _WIN32
    return _wfopen(p.c_str(), write ? L"wb" : L"rb");
#else
    return fopen(p.c_str(), write ? "wb" : "rb");
#endif
}
bool road_load(unsigned course, std::vector<Vec>* road)
{
    FILE* f = open_file(road_file(course), false);
    if (!f) return false;
    char head[8] = {};
    uint32_t n = 0;
    bool ok = fread(head, 1, 8, f) == 8 && !memcmp(head, "GT5ROAD1", 8) && fread(&n, 4, 1, f) == 1 && n >= 4 && n < 20000;
    if (ok) {
        road->resize(n);
        ok = fread(road->data(), sizeof(Vec), n, f) == n;
        for (const Vec& v : *road) ok = ok && sane(v.x) && sane(v.y) && sane(v.z);
    }
    fclose(f);
    return ok;
}
void road_save(unsigned course, const std::vector<Vec>& road)
{
    std::error_code ec;
    std::filesystem::create_directories("daylight", ec);
    FILE* f = open_file(road_file(course), true);
    if (!f) return;
    const uint32_t n = (uint32_t)road.size();
    fwrite("GT5ROAD1", 1, 8, f);
    fwrite(&n, 4, 1, f);
    fwrite(road.data(), sizeof(Vec), n, f);
    fclose(f);
}

// The race's world for replays and cameras is y up; the cars' own is z up.
Vec world(const float p[3]) { return { p[0], p[2], -p[1] }; }

void learn(const Gt5RadarWorld& w)
{
    const unsigned course = gt5_race_course();
    if (course != s_road.course) {
        s_road = Road();
        s_road.course = course;
    }
    if (!s_road.tried) {
        s_road.tried = true;
        std::vector<Vec> road;
        if (course && road_load(course, &road)) {
            s_road.lamps = lamps_along(road, true);
            s_road.known = true;
            fprintf(stderr, "[daylight] track %u: its road is known, %zu lamps\n", course, s_road.lamps.size());
        }
    }
    if (s_road.known) {                          // another track by the same number (the player's own tracks): learnt anew
        const Vec me = world(w.me);
        float best = 1e12f;
        for (const Lamp& l : s_road.lamps) { const Vec e = l.at - me; best = std::min(best, dot(e, e)); }
        s_road.off = best > 120.0f * 120.0f ? s_road.off + 1 : 0;
        if (s_road.off > 300) {
            fprintf(stderr, "[daylight] track %u: this isn't the road that was known\n", course);
            s_road = Road();
            s_road.course = course;
            s_road.tried = true;
        }
    }
    for (int i = -1; i < w.count && i < GT5_RADAR_MAX; i++) {
        const int slot = i < 0 ? 0 : 1 + (int)((uint32_t)w.car[i].entry % GT5_RADAR_MAX);
        Trail& t = s_road.trail[slot];
        const Vec p = world(i < 0 ? w.me : w.car[i].pos);
        if (s_road.known) {                      // only where it is heading
            if (t.at.empty() || length(p - t.at.back()) >= 2.0f) {
                if (t.at.size() > 1) t.at.erase(t.at.begin());
                t.at.push_back(p);
            }
            continue;
        }
        if (!t.add(p) || !course) continue;
        const std::vector<Vec> road(t.at.begin() + (ptrdiff_t)t.from(), t.at.end() - 1);
        s_road.lamps = lamps_along(road, true);
        s_road.known = true;
        road_save(course, road);
        fprintf(stderr, "[daylight] track %u: a car has closed its lap, %.0f m; %zu lamps along it\n", course, (double)road.size() * Trail::kStep, s_road.lamps.size());
        for (Trail& o : s_road.trail) if (o.at.size() > 2) o.at.erase(o.at.begin(), o.at.end() - 2);
    }
}

int car_lamp(rsx_dl_lamp* l, Vec p, Vec to, float side, float width)
{
    const Vec flat = unit({ to.x, 0, to.z }), right = { -flat.z, 0, flat.x };
    if (length(flat) < 0.5f) return 0;
    const float rise = to.y / std::max(0.2f, std::sqrt(to.x * to.x + to.z * to.z));
    const Vec at = p + flat * 2.0f + right * side + Vec{ 0, 0.55f + 2.0f * rise, 0 };
    const Vec d = unit({ flat.x + right.x * side * 0.02f, std::max(-0.3f, std::min(0.3f, rise)) - 0.035f, flat.z + right.z * side * 0.02f });
    l->pos[0] = at.x; l->pos[1] = at.y; l->pos[2] = at.z; l->range = 130.0f;
    l->dir[0] = d.x; l->dir[1] = d.y; l->dir[2] = d.z; l->cos_out = 0.86f; l->cos_in = 0.995f;
    l->col[0] = 7.0f * width; l->col[1] = 6.6f * width; l->col[2] = 5.8f * width;
    return 1;
}

// Which lamps shine now: the player's two, the nearest cars', and the nearest of the track's.
void place_lamps(double dt)
{
    rsx_dl_lamp l[RSX_DL_LAMPS];
    int n = 0;
    const int most = std::min((int)RSX_DL_LAMPS, std::max(2, s_most.load(std::memory_order_relaxed)));
    float lamps;
    { std::lock_guard<std::mutex> lk(s_light_mx); lamps = s_light.lamps; }
    static Gt5RadarWorld w;
    const bool cars = gt5_radar_world(&w) != 0 && gt5_car_state_fresh();
    const bool on = s_on.load(std::memory_order_relaxed);      // not for clouds alone
    if (cars && on) learn(w);
    Eye eye;
    { std::lock_guard<std::mutex> lk(s_eye_mx); eye = s_eye; }
    if (lamps > 0.0f && on) {
        Vec from = cars ? world(w.me) : Vec{ eye.at[0], eye.at[1], eye.at[2] };
        Vec look = cars ? unit({ w.fwd[0], 0, -w.fwd[1] }) : Vec{ eye.look[0], 0, eye.look[2] };
        if (cars && s_own_lamps) {
            const Vec h = s_road.trail[0].heading();
            Vec to = look;                       // level; the hill from the way it came
            const float run = std::sqrt(h.x * h.x + h.z * h.z);
            if (run > 0.5f && dot(unit({ h.x, 0, h.z }), look) > 0.8f) to.y = h.y / run;
            n += car_lamp(&l[n], world(w.me), to, -0.65f, 1.0f);
            n += car_lamp(&l[n], world(w.me), to, 0.65f, 1.0f);
            const int others = std::min(w.count, most >= 12 ? 4 : most >= 8 ? 2 : 0);
            std::vector<std::pair<float, int>> near;
            for (int i = 0; i < w.count && others; i++) near.push_back({ length(world(w.car[i].pos) - world(w.me)), i });
            std::sort(near.begin(), near.end());
            for (int k = 0; k < others && k < (int)near.size(); k++) {
                const float d = near[(size_t)k].first, end = k + 1 < (int)near.size() && others < (int)near.size() ? near[(size_t)others].first : 160.0f;
                const float fade = 1.0f - rsx_dl_soft(0.75f * std::min(end, 160.0f), std::min(end, 160.0f), d);
                const int i = near[(size_t)k].second;
                if (fade > 0.0f) n += car_lamp(&l[n], world(w.car[i].pos), s_road.trail[1 + (int)((uint32_t)w.car[i].entry % GT5_RADAR_MAX)].heading(), 0.0f, 1.7f * fade);
            }
        }
        if (s_track_lamps && s_road.known && (cars || eye.ok)) {
            s_road.lit = std::min(1.0, s_road.lit + dt / 4.0);
            Near near[RSX_DL_LAMPS];
            const int k = lamps_near(s_road.lamps, from + look * 70.0f, most - n, near);
            for (int i = 0; i < k; i++) {
                const Vec p = s_road.lamps[(size_t)near[i].lamp].at;
                const float v = near[i].light * (float)s_road.lit;
                rsx_dl_lamp& o = l[n++];
                o = { { p.x, p.y, p.z }, 44.0f, { 0, -1, 0 }, 0.2f, { 2.6f * v, 1.9f * v, 1.1f * v }, 0.85f };
            }
        }
    }
    static int was;
    if (n || was) rsx_dl_set_lamps(l, (u32)n);
    was = n;
}

void setting(const char*, const char*, const char*, void*)
{
    char v[32] = {};
    gt5_setting_str("PS3_DAYLIGHT", v, sizeof v);
    const Choice c = choice(v);
    {
        std::lock_guard<std::mutex> lk(s_choice_mx);
        if (c.hour == s_choice.hour && c.passes == s_choice.passes) return;
        s_choice = c;
        s_passed_h = 0.0;
    }
    s_on.store(c.hour >= 0.0f);
    if (c.hour < 0.0f) fprintf(stderr, "[daylight] the tracks' own light\n");
    else fprintf(stderr, "[daylight] %.1f h%s (haze %s, exposure %s, clock %s)\n", c.hour, c.passes ? ", an hour a minute" : "",
                 s_haze ? "yes" : "no", s_expose ? "yes" : "no", s_clock ? "yes" : "no");
    if (void (*f)(void) = s_track_refresh.load()) f();
    gt5_telemetry_refresh_wants();
}

void loaded()
{
    s_haze = gt5_ppu_hook_in_build("haze_make", nullptr, nullptr) != 0;
    s_expose = gt5_ppu_hook_in_build("exposure_update", nullptr, nullptr) != 0;
    s_clock = gt5_ppu_hook_in_build("scene_update", nullptr, nullptr) != 0;
    if (const char* e = getenv("GT5_DAYLIGHT_LAMPS")) { s_own_lamps = atoi(e) & 1; s_track_lamps = atoi(e) & 2; }
    gt5_settings_on_change("PS3_DAYLIGHT", setting, nullptr);
    setting(nullptr, nullptr, nullptr, nullptr);
}
struct AtLoad { AtLoad() { ps3_on_loaded(loaded); } } s_at_load;

PPU_THREAD_LOCAL uint32_t t_haze, t_effect;
PPU_THREAD_LOCAL uint32_t t_level, t_most;

}  // namespace

// ---- called by others -----------------------------------------------------------------------------------------------------------

extern "C" int gt5_daylight_wanted(void) { return s_on.load(std::memory_order_relaxed) || s_wrote.load(std::memory_order_relaxed) ? 1 : 0; }
extern "C" int gt5_daylight_found(void) { return s_haze && s_expose && s_track_refresh.load() ? 1 : 0; }
// gt5_carlod.cpp, once at the start: the track's per-view call is known here. It asks gt5_daylight_wanted() itself.
extern "C" void gt5_daylight_track_ready(void (*refresh)(void))
{
    s_track_refresh.store(refresh);
    if (s_on.load()) refresh();
}
// gt5_headlamps.cpp: 1 = it is dark by this setting on a track that never is, all cars have their lamps on.
extern "C" int gt5_daylight_dark(void)
{
    if (!s_static.load(std::memory_order_relaxed) || !s_on.load(std::memory_order_relaxed)) return 0;
    std::lock_guard<std::mutex> lk(s_light_mx);
    return s_light.lamps > 0.35f ? 1 : 0;
}

// gt5_carlod.cpp, before every view of the track is prepared, on the thread that draws. param: the track's settings; lod: where they
// keep their level of detail, which tells the releases apart.
extern "C" void gt5_daylight_course(uint32_t param, uint32_t lod)
{
    const int64_t now = now_us();
    if (!s_rel) {
        s_rel = release_of(lod);
        if (!s_rel) return;
    }
    if (!s_on.load(std::memory_order_relaxed) && !s_wrote.load(std::memory_order_relaxed) && !s_static.load(std::memory_order_relaxed) && !gt5_wet_wanted()) return;
    if (param != s_param.load(std::memory_order_relaxed) || now - s_course_us.load(std::memory_order_relaxed) > 2000000) {
        if (const uint32_t was = s_param.load(std::memory_order_relaxed); param != was) {
            // The track before may come back with our numbers still in it: what it had is kept as well.
            static Keep<kNumbers> before;
            static Keep<1> hour_before;
            static uint32_t param_before;
            std::swap(s_keep, before);
            std::swap(s_hour_keep, hour_before);
            const bool back = param == param_before;
            if (!back) { s_keep.forget(); s_hour_keep.forget(); }
            param_before = was;
            s_wrote.store(back);
        }
        { std::lock_guard<std::mutex> lk(s_light_mx); s_told_hour = -2.0f; }     // another sun and sky to go by
        s_param.store(param, std::memory_order_relaxed);
        s_since_us = now;
        lamps_for_track();
        if (s_on.load(std::memory_order_relaxed))
            fprintf(stderr, "[daylight] a track at 0x%08X: %s; sun %.2f %.2f %.2f from %.2f %.2f %.2f, sky %.3f %.3f %.3f\n", param,
                    has_own_night(param) ? "its own day and night" : "one light",
                    s_keep.own(kSunNo, param + kSunCol + s_rel->shift, rd32, wr32), rdf(param + kSunCol + s_rel->shift + 4), rdf(param + kSunCol + s_rel->shift + 8),
                    rdf(param + kSunAt + s_rel->shift), rdf(param + kSunAt + s_rel->shift + 4), rdf(param + kSunAt + s_rel->shift + 8),
                    rdf(param + kSkyCol + s_rel->shift), rdf(param + kSkyCol + s_rel->shift + 4), rdf(param + kSkyCol + s_rel->shift + 8));
    }
    s_course_us.store(now, std::memory_order_relaxed);
    pass_time(now);
    const float hour = hour_now();
    const float one[3] = { 1, 1, 1 };
    int fresh = 0;
    float cover = 0.0f;
    const bool night = has_own_night(param), wet = gt5_wet_course(param, lod, &cover) != 0;
    const bool same = night || (hour < 0.0f && cover <= 0.0f);                    // the light stays the track's
    if (same) {
        if (s_wrote.load(std::memory_order_relaxed)) { scale_all(param, one, one, one, &fresh); s_wrote.store(false); }
        s_static.store(false);
        if (!wet) { tell_off(); return; }
    }
    // The track's own sun and sky, whatever stands there now.
    float dir[3], sun[3], sky[3];
    for (int c = 0; c < 3; c++) {
        dir[c] = rdf(param + kSunAt + s_rel->shift + 4u * (uint32_t)c);
        sun[c] = s_keep.own(kSunNo + (size_t)c, param + kSunCol + s_rel->shift + 4u * (uint32_t)c, rd32, wr32);
        sky[c] = s_keep.own(kSkyNo + (size_t)c, param + kSkyCol + s_rel->shift + 4u * (uint32_t)c, rd32, wr32);
        if (!sane(dir[c]) || !sane(sun[c]) || !sane(sky[c])) return;      // not what it is taken for
    }
    const Vec d = unit({ dir[0], dir[1], dir[2] });
    const float flip = d.y < 0.0f ? -1.0f : 1.0f;
    dir[0] = d.x * flip; dir[1] = d.y * flip; dir[2] = d.z * flip;
    if (length(d) < 0.5f) { dir[0] = 0.5f; dir[1] = 0.7f; dir[2] = 0.5f; }
    if (same) {                                  // the water still wants to know where the sun is; not on a track that has a night: it may be one
        if (night) sun[0] = sun[1] = sun[2] = 0.0f;
        tell(-1.0f, dir, sun, sky, 1.0f, 0.0f, 1);
        return;
    }
    // Is the game's own exposure at work on this track? Its first pictures are taken as if. A pause that draws on without it changes nothing.
    const bool automatic = s_expose && (s_auto_us.load(std::memory_order_relaxed) > s_since_us || now - s_since_us < 500000);
    float gain = 1.0f;
    if (!automatic) {
        rsx_dl_base b;
        rsx_dl_light l;
        memcpy(b.dir, dir, sizeof b.dir); memcpy(b.sun, sun, sizeof b.sun); memcpy(b.sky, sky, sizeof b.sky);
        rsx_dl_light_at(&b, hour, &l);
        gain = l.expose;
    }
    tell(hour, dir, sun, sky, gain, cover, 1);
    float ms[3], mk[3];
    {
        std::lock_guard<std::mutex> lk(s_light_mx);
        for (int c = 0; c < 3; c++) { ms[c] = s_light.mul_sun[c] * gain; mk[c] = s_light.mul_sky[c] * gain; }
    }
    scale_all(param, ms, mk, mk, &fresh);
    s_static.store(true);
    if (!s_wrote.exchange(true)) fresh = 0;
    static int said;
    if (fresh) { std::lock_guard<std::mutex> lk(s_light_mx); s_told_hour = -2.0f; }
    if (fresh && said < 12) {
        said++;
        fprintf(stderr, "[daylight] the game wrote %d numbers of the track's light anew\n", fresh);
    }
}

// gt5_freecam.cpp: the race view's camera as drawn (row major; the third column points back).
extern "C" void gt5_daylight_camera(const float v[16])
{
    if (!s_on.load(std::memory_order_relaxed) && !gt5_wet_wanted()) return;
    Eye e;
    for (int i = 0; i < 3; i++) {
        e.at[i] = -(v[12] * v[4 * i] + v[13] * v[4 * i + 1] + v[14] * v[4 * i + 2]);
        e.look[i] = -v[4 * i + 2];
        if (!sane(e.at[i])) return;
    }
    const float l = e.look[0] * e.look[0] + e.look[1] * e.look[1] + e.look[2] * e.look[2];
    e.ok = l > 0.9f && l < 1.1f;
    if (e.ok) gt5_wet_camera(e.at[0], e.at[2]);
    std::lock_guard<std::mutex> lk(s_eye_mx);
    s_eye = e;
}

// Once a picture on the window's thread.
extern "C" void gt5_daylight_frame(void)
{
    static int64_t last;
    const int64_t now = now_us();
    const double dt = std::min(0.1, (double)(now - last) / 1e6);
    last = now;
    if (gt5_wet_frame())                         // the track's per-view call is needed for the water, or no longer
        if (void (*f)(void) = s_track_refresh.load()) f();
    if (!s_on.load(std::memory_order_relaxed) && !s_static.load(std::memory_order_relaxed)) return;
    if (!s_static.load(std::memory_order_relaxed)) return;
    if (now - s_course_us.load(std::memory_order_relaxed) > 1000000) {     // no track in the picture any more: a menu, a film
        s_static.store(false);
        tell_off();
        rsx_dl_set_lamps(nullptr, 0);
        return;
    }
    place_lamps(dt);
}

// gt5_extradetail.cpp, once a second in a race: how much of its rate the picture reaches, and the card's share of the second. A
// card that can't keep up gets fewer lamps from the next track on, for the rest of this start of the game.
extern "C" void gt5_daylight_second(int race, float full, float card)
{
    static int behind;
    if (!race || !s_static.load(std::memory_order_relaxed)) { behind = 0; return; }
    behind = full < 0.95f && card > 0.93f ? behind + 1 : 0;
    const int most = s_most.load(std::memory_order_relaxed);
    if (behind != 10 || most <= 2 || s_most_next.load(std::memory_order_relaxed) < most) return;
    s_most_next.store(most > 8 ? 8 : most > 4 ? 4 : 2);
    fprintf(stderr, "[daylight] the graphics card is behind: at most %d lamps on the next track\n", s_most_next.load());
}

// ---- the hooks (src/native/ppu_natives.txt) ----------------------------------------------------------------------------------------

// wrap:haze_make: r3 the haze as the shaders take it (+0x50 its own colour, +0x60 its glow towards the sun), one of the others a colour
// in the track's settings. The game asks a second time right after, with r9 = 0, for the clouds: only the glow of that one is used.
PPU_THREAD_LOCAL bool t_clouds_next, t_clouds;
extern "C" int gt5_pre_haze_make(ppu_context* ctx)
{
    t_haze = 0;
    t_clouds = t_clouds_next && (uint32_t)ctx->gpr[9] == 0;
    t_clouds_next = false;
    if (!s_static.load(std::memory_order_relaxed) || !s_rel) return 0;
    const uint32_t param = s_param.load(std::memory_order_relaxed), a = param + s_rel->shift + kFog, e = param + s_rel->shift + kFogEnd;
    for (int r = 4; r <= 9; r++) {
        const uint32_t v = (uint32_t)ctx->gpr[r];
        if (v >= a && v < e) { t_haze = (uint32_t)ctx->gpr[3]; t_clouds_next = true; t_clouds = false; break; }
    }
    if (!t_haze && t_clouds) t_haze = (uint32_t)ctx->gpr[3];
    return 0;
}
extern "C" void gt5_hook_haze_make(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)
{
    const uint32_t b = t_haze;
    t_haze = 0;
    if (!b || !guest(b)) return;
    float mie[3], ray[3];
    {
        std::lock_guard<std::mutex> lk(s_light_mx);
        for (int c = 0; c < 3; c++) { mie[c] = s_light.mul_mie[c] * s_told_gain; ray[c] = s_light.mul_ray[c] * s_told_gain; }
    }
    for (uint32_t c = 0; c < 3; c++) {
        if (!t_clouds) wrf(b + 0x50 + 4 * c, rdf(b + 0x50 + 4 * c) * ray[c]);
        wrf(b + 0x60 + 4 * c, rdf(b + 0x60 + 4 * c) * mie[c]);
    }
}

// What the exposure does with it, for the log: now and then while a track is drawn with an hour of ours.
static void tell_exposure(uint32_t e, float level, float most)
{
    static int64_t at;
    static int said;
    const int64_t now = now_us();
    if (said >= 40 || now - at < (said < 4 ? 3000000 : 20000000)) return;
    at = now;
    said++;
    const uint32_t cur = e + 0x158C + s_rel->late;
    fprintf(stderr, "[daylight] exposure %.4f %.4f %.4f; the track's: average %.4f, most %.4f, least %.4f, at first %.4f (%.4f); aim x%.3f, most x%.2f\n",
            rdf(cur), rdf(cur + 4), rdf(cur + 8), rdf(e + 0x50), rdf(e + 0x68), rdf(e + 0x6C), rdf(e + 0x70), rdf(e + 0x74), level, most);
}

// wrap:exposure_update: r3 the picture's effects. +0x4C is it on, +0x68 the most it may be; behind them the level the goal is multiplied by.
extern "C" int gt5_pre_exposure_update(ppu_context* ctx)
{
    t_effect = 0;
    const uint32_t e = (uint32_t)ctx->gpr[3];
    if (!s_rel || !guest(e) || !vm_base[e + 0x4C]) return 0;
    s_auto_us.store(now_us(), std::memory_order_relaxed);
    if (!s_static.load(std::memory_order_relaxed)) return 0;
    float level, most;
    {
        std::lock_guard<std::mutex> lk(s_light_mx);
        level = rsx_dl_mean(&s_light);
        most = s_light.expose;
    }
    static const float tune = [] { const char* v = getenv("GT5_DAYLIGHT_EXPOSE"); const double p = v ? atof(v) : 0.0; return p >= 10.0 && p <= 1000.0 ? (float)(p / 100.0) : 1.0f; }();   // testers, percent
    level *= tune;
    most *= tune;
    tell_exposure(e, level, most);
    const uint32_t at = e + 0x15A8 + s_rel->late;
    t_level = rd32(at);
    t_most = rd32(e + 0x68);
    if (!sane(f32(t_level)) || !sane(f32(t_most))) return 0;
    wrf(at, f32(t_level) * level);
    wrf(e + 0x68, f32(t_most) * most);
    t_effect = e;
    return 0;
}
extern "C" void gt5_hook_exposure_update(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)
{
    if (!t_effect) return;
    wr32(t_effect + 0x15A8 + s_rel->late, t_level);
    wr32(t_effect + 0x68, t_most);
    t_effect = 0;
}

// wrap:scene_update: r5 the drive's surroundings; one of its methods hands out the clock, and a clock's method +0x18 the milliseconds of
// the day. Without a clock the scene goes by an hour of its own.
extern "C" int gt5_pre_scene_update(ppu_context* ctx)
{
    s_in_scene = false;
    const uint32_t param = s_param.load(std::memory_order_relaxed), env = (uint32_t)ctx->gpr[5];
    if (!s_rel || !param || now_us() - s_course_us.load(std::memory_order_relaxed) > 2000000) return 0;
    const float hour = s_on.load(std::memory_order_relaxed) && has_own_night(param) ? hour_now() : -1.0f;
    static bool wrote;                           // the scene's own hour, on the thread that draws
    const uint32_t at = param + s_rel->hour;
    if (hour < 0.0f && !wrote) return 0;
    uint32_t clock = 0;
    if (hour >= 0.0f && guest(env) && guest(rd32(env)) && s_rel->clock_slot) {
        const uint32_t get = rd32(rd32(env) + s_rel->clock_slot);
        if (guest(get)) clock = (uint32_t)ppu_guest_call(get, env, 0, 0, 0, 0, 0, 0, 0);
    }
    if (clock && guest(clock) && guest(rd32(clock)) && clock_ready(rd32(rd32(clock) + 0x18))) {
        s_scene_ms = (int)(hour * 3600000.0f);
        s_in_scene = true;
        return 0;
    }
    const float own = s_hour_keep.own(0, at, rd32, wr32);
    if (sane(own) && own >= 0.0f && own <= 24.0f) {
        s_hour_keep.scale(0, at, hour < 0.0f || own < 0.01f ? 1.0f : hour / own, rd32, wr32);
        wrote = hour >= 0.0f;
    }
    return 0;
}
extern "C" void gt5_hook_scene_update(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) { s_in_scene = false; }
