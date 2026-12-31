// [tyres] GT5_TYRES=1 (off as it comes): the tyres live. They heat up and cool down, have a window they work best in, wear by the work they do,
// get flat where they stood, pick up marbles beside the line, and the road takes rubber as the race goes on. For the player and the others
// alike. What a tyre goes through is in gt5_tyre_model.h, the road in gt5_tyre_road.h; this file joins both to the game. And with
// PS3_WHEEL_FEEL=tyres it tells the wheel how the front tyres are (runtime: libs/hardware/wheel_feel.h), whether GT5_TYRES is on or not.
//
// The game's own model, the same in all five releases (once a vblank, one car after the other): each wheel has a block of 0x14C bytes from
// P + 0x70 (P the car's physics state). Its force is a share, by slip, of the most it can give: block + 0x8C, which the grip set-up works out from
// load, camber, surface and compound. Only a race that wears tyres also puts the wear and the warmth in there (block + 0x90). So:
//   tyre_grip   after that set-up: the game's own wear and warmth out of block + 0x8C, ours in; the slip angle a little larger or smaller for a
//               stiffer or softer tyre (it is put back afterwards).
//   tyre_step   after the game's own step of temperature and wear: ours, and its temperatures and wear into the game's fields, on the scale the
//               game's gauge has (120 = just right), so that its display and the pit stops of the others follow. New tyres and a start are
//               seen by the game's own values changing under ours.
// A race that wears tyres takes from the tread what the game would, more where a tyre is too hot; any other race by the work done.
//
// Races only: not time and drift trials, not online, not with LAN play or ghost sharing. Its laps are marked (gt5_telemetry.cpp). A car that is
// played back (a replay, a ghost) is left alone.
#include "gt5_tyres.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <atomic>
#include <chrono>
#include <mutex>
#include <type_traits>

#include "gt5_flatsound.h"
#include "gt5_rewind.h"
#include "gt5_tyre_model.h"
#include "gt5_tyre_road.h"
#include "ppu_context.h"

#include "../libs/hardware/wheel.h"   // the runtime's (its include folder is in the list)

extern "C" unsigned char* vm_base;
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" int gt5_event_mode(void);                                                 // gt5_hardmode.cpp
extern "C" int gt5_setting_int(const char* key, int if_unset);
extern "C" int gt5_setting_bool(const char* key, int if_unset);
extern "C" void gt5_settings_on_change(const char* key, void (*fn)(const char* key, const char* old_value, const char* new_value, void* user), void* user);
extern "C" void gt5_telemetry_refresh_soon(void);                                    // gt5_telemetry.cpp
extern "C" void gt5_damage_before(uint32_t ctx);                                      // gt5_damage.cpp: wheels that are bent
extern "C" void gt5_damage_bend(uint32_t ctx);
extern "C" void gt5_damage_step(uint32_t ctx);
extern "C" void cellAudio_set_add(void (*add)(float* stereo, unsigned frames));      // libs/audio/cellAudio.c

namespace {

bool guest_ok(uint32_t ea) { return ea >= 0x00010000u && ea < 0xE0000000u; }
uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
uint8_t rd8(uint32_t ea) { return vm_base[ea]; }
float rdf(uint32_t ea) { const uint32_t v = rd32(ea); float f; memcpy(&f, &v, 4); return f; }
void wrf(uint32_t ea, float f) { uint32_t v; memcpy(&v, &f, 4); v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
bool in(float v, float lo, float hi) { return v >= lo && v <= hi; }
int64_t now_ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// Where the 2.x games keep other things than 1.00 (Asia's 1.00 as Europe's).
struct Where { uint32_t surface, table, tyres, axle; };
const Where k100 = { 0x129, 0x1100, 0x4D0, 0x11D0 };
const Where k2xx = { 0x135, 0x10EC, 0x4BC, 0x11BC };
const Where* g_at;

const uint32_t kWheel = 0x70, kStride = 0x14C;
enum : uint32_t { W_STEER = 0x18, W_LEAN = 0x54, W_SLIP = 0x58, W_SIDE_V = 0x60, W_ROAD_V = 0x64, W_RIM_V = 0x68, W_LOAD = 0x88, W_MOST = 0x8C, W_OWN = 0x90,
                  W_WATER = 0xA8, W_FY = 0xB0, W_FX = 0xC0, W_FX2 = 0xC4, W_CARCASS = 0xE8, W_TREAD = 0xEC, W_CONTACT = 0xF0, W_WORN = 0xF4 };

struct Slot {
    uint32_t p = 0;                    // the car's physics state, 0 = free
    uint32_t seen = 0;                 // the step it was last here (g_step)
    uint32_t anew = 0;                 // the step the game put new tyres on
    bool on = false;                   // the models below are of this car
    tyre::Compound comp[4];
    float comp_mu[4] = {}, comp_wear[4] = {};
    tyre::Wheel w[4];
    float usual[4] = {};
    float at[4][3] = {};               // where each wheel touched the road last
    bool been[4] = {};
    float wrote_c[4] = {}, wrote_w[4] = {};          // what we left in the game's carcass and wear fields
    float slip_was[4] = {}, slip_put[4] = {};        // the slip angle before and after our stiffness
    bool put[4] = {};
    float rubber = 0.0f;
};
Slot g_slot[72];
uint32_t g_step;
tyre::Road g_road;

std::atomic<int> g_want{0};            // GT5_TYRES
std::atomic<int> g_race{0};            // the race last entered takes them
std::atomic<int> g_wear{100};          // GT5_TYRE_WEAR, percent
std::atomic<uint32_t> g_me{0};         // the player's car, by gt5_telemetry.cpp
std::atomic<int64_t> g_me_ms{0};
std::atomic<int64_t> g_step_ms{0};     // when a car last came through
std::atomic<int> g_races{0};           // entered so far
bool g_built;

std::mutex g_show_mx;
Gt5TyreShow g_show;
int64_t g_show_ms;

std::atomic<float> g_shake{0.0f};
std::atomic<int64_t> g_shake_ms{0};
// for the sound: written by the physics, read by the mixing thread
std::atomic<float> g_turns[4], g_loud[4];
std::atomic<int64_t> g_sound_ms{0};
std::atomic<bool> g_sound_on{false};

void sound_add(float* stereo, unsigned frames)
{
    static tyre::FlatSound s;
    for (int i = 0; i < 4; i++) { s.turns[i] = g_turns[i].load(std::memory_order_relaxed); s.loud[i] = g_loud[i].load(std::memory_order_relaxed); }
    s.add(stereo, frames, now_ms() - g_sound_ms.load(std::memory_order_relaxed) < 120);
}

uint32_t wheel_at(uint32_t p, int i) { return p + kWheel + kStride * (uint32_t)i; }

// The tyre on a wheel, on the surface it stands on: its block in the car's specification, and whether that surface is a road.
uint32_t tyre_of(uint32_t s, int i, uint32_t surface, bool* road)
{
    const uint32_t n = rd8(s + g_at->table + (uint32_t)(i >> 1) * 24 + (surface < 24 ? surface : 0));
    *road = n % 3 == 0;                // else its loose or snow row
    return n < 16 ? s + g_at->tyres + n * 0x208 : 0;
}

// The slip angle its side force is highest at (the curve of the block: a count, x and y).
float peak_of(uint32_t t)
{
    const int n = (int16_t)(rd32(t + 0x74) >> 16);
    const uint32_t x = rd32(t + 0x78), y = rd32(t + 0x7C);
    if (n < 2 || n > 64 || !guest_ok(x) || !guest_ok(y)) return 0.12f;
    float top = 0.0f, at = 0.12f;
    for (int i = 0; i < n; i++) {
        const float v = rdf(y + 4 * (uint32_t)i);
        if (v > top * 1.005f) { top = v; at = rdf(x + 4 * (uint32_t)i); }
    }
    return in(at, 0.02f, 0.6f) ? at : 0.12f;
}

Slot* slot_of(uint32_t p, bool make)
{
    Slot* free = nullptr;
    const uint32_t h = (p >> 4) * 0x9E3779B1u >> 16;
    for (uint32_t k = 0; k < 72; k++) {
        Slot& s = g_slot[(h + k) % 72];
        if (s.p == p) return &s;
        if (!free && (!s.p || g_step - s.seen > 60u * 64u * 20u)) free = &s;      // nobody for a while
    }
    if (!make || !free) return nullptr;
    *free = Slot();
    free->p = p;
    return free;
}

// The newtons on a wheel at rest: half of what the game keeps for its axle.
void usual_of(Slot& c, uint32_t s)
{
    for (int i = 0; i < 4; i++) {
        const float axle = rdf(s + g_at->axle + 4u * (uint32_t)(i >> 1)), load = rdf(wheel_at(c.p, i) + W_LOAD);
        c.usual[i] = in(axle, 400.0f, 60000.0f) ? 0.5f * axle : in(load, 200.0f, 30000.0f) ? load : 3500.0f;
    }
}

bool played_back(uint32_t p) { const uint8_t m = rd8(p + 3); return m == 4 || m == 5; }
bool race_wears(uint32_t p) { return rd8(p + 0x650) != 0 && (rd32(p + 0xC) & 0xF0000000u) == 0; }     // P+8 has 64 bits; the game looks at the low word

void new_tyre(Slot& c, uint32_t s, int i, float outside)
{
    bool road;
    const uint32_t t = tyre_of(s, i, 0, &road);
    c.comp_mu[i] = t ? rdf(t + 0x10) : 1.3f;
    c.comp_wear[i] = t ? rdf(t + 0x0C) : 0.2f;
    if (!in(c.comp_mu[i], 0.2f, 4.0f)) c.comp_mu[i] = 1.3f;
    if (!in(c.comp_wear[i], 0.0f, 2.0f)) c.comp_wear[i] = 0.2f;
    c.comp[i] = tyre::compound(c.comp_mu[i], c.comp_wear[i]);
    c.w[i].fresh(c.comp[i], fmaxf(c.comp[i].start, outside), outside);
    c.been[i] = c.put[i] = false;
    c.wrote_c[i] = c.wrote_w[i] = -1000.0f;
}

// Every car that drives got new tyres in the same moment: the race starts over, on a road without the rubber of the last one.
void starts_over()
{
    int cars = 0, fresh = 0;
    for (const Slot& s : g_slot) {
        if (!s.p || !s.on || g_step - s.seen > 128) continue;
        cars++;
        fresh += s.anew && g_step - s.anew <= 128;
    }
    if (cars >= 2 && fresh == cars) g_road.clear();
}

void show(const Slot& c)
{
    std::lock_guard<std::mutex> lk(g_show_mx);
    for (int i = 0; i < 4; i++) {
        const tyre::Wheel& w = c.w[i];
        for (int k = 0; k < 3; k++) { g_show.strip[i][k] = w.strip[k]; g_show.zone[i][k] = tyre::Wheel::gauge_of(c.comp[i], w.strip[k]); }
        g_show.carcass[i] = w.carcass; g_show.bar[i] = w.bar; g_show.worn[i] = w.wear(); g_show.flat[i] = w.flat(); g_show.grip[i] = w.grip;
        g_show.grain[i] = w.grain; g_show.marbles[i] = w.marbles; g_show.heat[i] = w.gauge(c.comp[i]);
    }
    g_show.rubber = c.rubber;
    g_show_ms = now_ms();
}

// The player's flat spots: a shake for the controller and a rhythm to hear.
void flat_spots(const Slot& c, const float* turns, float speed)
{
    float shake = 0.0f;
    const float moves = tyre::ramp(speed, 2.0f, 12.0f);
    bool any = false;
    for (int i = 0; i < 4; i++) {
        const float mm = c.w[i].flat(), much = tyre::clamp((mm - 0.08f) / 1.6f, 0.0f, 1.0f) * moves;
        g_turns[i].store(fabsf(turns[i]), std::memory_order_relaxed);
        g_loud[i].store(much, std::memory_order_relaxed);
        any = any || much > 0.0f;
        // In the hands once a turn while the turns can be told apart, a steady shake above that.
        const float here = c.w[i].flat_at(c.w[i].turn) / fmaxf(mm, 0.01f), slow = 1.0f - tyre::ramp(fabsf(turns[i]), 9.0f, 16.0f);
        shake = fmaxf(shake, much * (0.55f * here * slow + 0.28f * (1.0f - slow)));
    }
    g_shake.store(tyre::clamp(shake, 0.0f, 0.6f), std::memory_order_relaxed);
    const int64_t t = now_ms();
    g_shake_ms.store(t, std::memory_order_relaxed);
    g_sound_ms.store(t, std::memory_order_relaxed);
    if (any && !g_sound_on.exchange(true)) cellAudio_set_add(sound_add);
}

// A step of one car's tyres, after the game's own.
void step(Slot& c, uint32_t ctx, uint32_t p, uint32_t s)
{
    const uint32_t e = rd32(ctx), contact = rd32(ctx + 16);
    float dt = rdf(p + 0x5C8), outside = guest_ok(e) ? rdf(e + 0x28) : 25.0f;
    if (!in(dt, 0.001f, 0.1f)) dt = 1.0f / 60.0f;
    if (!in(outside, -30.0f, 60.0f)) outside = 25.0f;
    const bool wears = race_wears(p), mine = p == g_me.load(std::memory_order_relaxed);
    const float speed = fabsf(rdf(p + 0x7C4)), often = (float)g_wear.load(std::memory_order_relaxed) / 100.0f;
    if (!c.on) {
        for (int i = 0; i < 4; i++) new_tyre(c, s, i, outside);
        usual_of(c, s);
        c.on = true;
    }
    float turns[4] = {};
    for (int i = 0; i < 4; i++) {
        const uint32_t w = wheel_at(p, i);
        const float carcass = rdf(w + W_CARCASS), worn = rdf(w + W_WORN);
        // The game put others on (or a new start began): its fields jump away from what we left there.
        if (c.wrote_c[i] > -999.0f && (fabsf(carcass - c.wrote_c[i]) > 3.0f || (c.wrote_w[i] > -999.0f && worn < c.wrote_w[i] - 0.001f))) {
            new_tyre(c, s, i, outside);
            c.anew = g_step;
            if (i == 3) starts_over();
        }

        const uint32_t ground = rd8(w + g_at->surface);
        bool road = true;
        const uint32_t t = tyre_of(s, i, ground, &road);
        tyre::In n;
        n.dt = dt; n.usual = c.usual[i]; n.load = rdf(w + W_LOAD);
        n.fx = rdf(w + W_FX) + rdf(w + W_FX2); n.fy = rdf(w + W_FY);
        const float vx = rdf(w + W_ROAD_V), vy = rdf(w + W_SIDE_V), v = sqrtf(vx * vx + vy * vy), a = rdf(w + W_SLIP);
        n.rim = rdf(w + W_RIM_V);
        const float ahead = vx < 0.0f ? -v * fabsf(cosf(a)) : v * fabsf(cosf(a));
        n.slide_x = n.rim - ahead; n.slide_y = v * sinf(a); n.speed = vx < 0.0f ? -v : v;
        n.lean = rdf(w + W_LEAN); n.side = i & 1 ? -1.0f : 1.0f;
        n.air = outside; n.road = outside + 6.0f;
        const float water = rdf(w + W_WATER);
        n.water = in(water, 0.0f, 1e6f) ? fminf(water, 1.0f) : 0.0f;
        n.tarmac = road;
        n.wear = often;
        if (wears) n.given = c.wrote_w[i] > -999.0f && worn >= c.wrote_w[i] ? fminf(worn - c.wrote_w[i], 0.02f) : 0.0f;
        const uint32_t touch = guest_ok(contact) ? contact + 0x60u * (uint32_t)i : 0;
        float at[3] = {0, 0, 0};
        bool here = false;
        if (touch) {
            const float k = rdf(touch + 0x50) - 273.15f;
            if (in(k, -30.0f, 90.0f)) n.road = k;
            for (int q = 0; q < 3; q++) at[q] = rdf(touch + 0x1C + 4u * (uint32_t)q);
            here = in(fabsf(at[0]) + fabsf(at[1]) + fabsf(at[2]), 0.01f, 60000.0f) && n.load > 50.0f;
        }
        float rubber = 0.0f;
        if (here && road && t) {
            g_road.at(at, &rubber, &n.marbles);
            n.rubber = 0.25f + 0.75f * rubber;                       // others drove here before the race
        } else n.rubber = 0.4f;
        if (!in(n.load, -1e5f, 2e5f) || !in(n.fx, -1e6f, 1e6f) || !in(n.fy, -1e6f, 1e6f) || !in(n.rim, -300.0f, 300.0f) || !in(v, 0.0f, 300.0f) || !in(a, -7.0f, 7.0f) ||
            !in(n.lean, -2.0f, 2.0f)) continue;                      // nothing a car can have: leave this step out
        c.w[i].step(c.comp[i], n);
        if (i == 0) c.rubber = n.rubber;
        if (here && road && c.been[i] && !gt5_rewind_again()) g_road.roll(c.at[i], at, c.w[i].work, n.water);
        c.been[i] = here && road;
        memcpy(c.at[i], at, sizeof at);
        turns[i] = n.rim / (6.2831853f * n.radius);

        // Into the game's own fields, as its gauge has them.
        const float g = c.w[i].gauge(c.comp[i]);
        wrf(w + W_CARCASS, g); wrf(w + W_TREAD, g); wrf(w + W_CONTACT, g);
        c.wrote_c[i] = g;
        if (wears) { c.wrote_w[i] = c.w[i].wear(); wrf(w + W_WORN, c.wrote_w[i]); }
        else c.wrote_w[i] = -1000.0f;
    }
    if (mine) {
        for (float& t : turns) if (!in(t, -100.0f, 100.0f)) t = 0.0f;
        show(c);
        flat_spots(c, turns, speed);
    }
}

// Whether this car is the one the wheel turns: the player's by gt5_telemetry.cpp; where it can't tell, the first one that is driven with a
// wheel, until that one is gone for half a second.
bool at_the_wheel(uint32_t p)
{
    static uint32_t held;
    static int64_t held_ms;
    const int64_t t = now_ms();
    const uint32_t me = t - g_me_ms.load(std::memory_order_relaxed) < 1000 ? g_me.load(std::memory_order_relaxed) : 0;
    if (me ? p != me : p != held && t - held_ms < 500) return false;
    held = p;
    held_ms = t;
    return true;
}

// The front tyres for the steering force (PS3_WHEEL_FEEL=tyres): the car somebody drives with a wheel.
void feel(const Slot* c, uint32_t p, uint32_t s)
{
    WheelTyres t;
    memset(&t, 0, sizeof t);
    t.car = (int)(p ^ (uint32_t)g_races.load(std::memory_order_relaxed));
    t.speed = fabsf(rdf(p + 0x7C4));
    t.steer = 0.5f * (rdf(wheel_at(p, 0) + W_STEER) + rdf(wheel_at(p, 1) + W_STEER));
    for (int i = 0; i < 2; i++) {
        const uint32_t w = wheel_at(p, i);
        bool road;
        const uint32_t b = tyre_of(s, i, rd8(w + g_at->surface), &road);
        const float mu = b ? rdf(b + 0x10) : 1.3f, axle = rdf(s + g_at->axle);
        t.mu = in(mu, 0.3f, 4.0f) ? mu : 1.3f;
        t.load[i] = rdf(w + W_LOAD);
        t.usual[i] = in(axle, 400.0f, 60000.0f) ? 0.5f * axle : 3500.0f;
        t.most[i] = rdf(w + W_MOST); t.fy[i] = rdf(w + W_FY); t.fx[i] = rdf(w + W_FX) + rdf(w + W_FX2);
        t.slip[i] = rdf(w + W_SLIP);
        t.peak[i] = (b ? peak_of(b) : 0.12f) / (c && c->on ? c->w[i].stiff : 1.0f);
        if (!in(t.load[i], -1e5f, 2e5f) || !in(t.most[i], 0.0f, 1e6f) || !in(t.fy[i], -1e6f, 1e6f) || !in(t.fx[i], -1e6f, 1e6f) || !in(t.slip[i], -7.0f, 7.0f)) return;
        t.turns[i] = rdf(w + W_RIM_V) / (6.2831853f * 0.32f);
        if (c && c->on) {
            const tyre::Wheel& m = c->w[i];
            int deep = 0;
            for (int k = 1; k < tyre::kParts; k++) if (m.part[k] > m.part[deep]) deep = k;
            t.flat[i] = m.part[deep]; t.flat_at[i] = (float)deep / (float)tyre::kParts; t.turn[i] = m.turn;
        }
    }
    if (in(t.steer, -2.0f, 2.0f) && in(t.speed, 0.0f, 300.0f)) wheel_host_tyres(&t);
}

void follow()
{
    const int on = gt5_setting_int("GT5_TYRES", 0) == 1 && g_built;
    int wear = gt5_setting_int("GT5_TYRE_WEAR", 1);
    wear = wear < 0 ? 0 : wear > 10 ? 10 : wear;
    g_wear.store(wear * 100);
    if (g_want.exchange(on) != on) {
        fprintf(stderr, "[tyres] tyres that live (GT5_TYRES) %s, wear %d times\n", on ? "on, from the next race on" : "off", wear);
        if (!on) { g_race.store(0); g_shake.store(0.0f); }
        gt5_telemetry_refresh_soon();
    }
}
void setting_changed(const char*, const char*, const char*, void*) { follow(); }

// [rewind] What the tyres went through goes back with the race (gt5_rewind.h). The rubber on the road stays: what the cars laid in the
// seconds that are driven again lies there already, and until the race is as far as it was they lay no more (gt5_rewind_again).
struct Kept {
    uint32_t step, n;
    struct { uint32_t at; Slot s; } car[32];
};
static_assert(std::is_trivially_copyable<Slot>::value, "a slot is only numbers");
void keep(void* to)
{
    Kept& k = *(Kept*)to;
    memset(to, 0, sizeof k);
    k.step = g_step;
    for (uint32_t i = 0; i < 72 && k.n < 32; i++) {
        if (!g_slot[i].p || !g_slot[i].on) continue;
        k.car[k.n].at = i;
        memcpy((void*)&k.car[k.n++].s, &g_slot[i], sizeof(Slot));
    }
}
void put_back(const void* from)
{
    const Kept& k = *(const Kept*)from;
    for (Slot& s : g_slot) if (s.p && (int32_t)(s.seen - k.step) > 0) s = Slot();     // begun since, or about to be written
    for (uint32_t i = 0; i < k.n && i < 32; i++) if (k.car[i].at < 72) memcpy((void*)&g_slot[k.car[i].at], &k.car[i].s, sizeof(Slot));
    g_step = k.step;
}
// A saved race goes on in another session (gt5_racesave.cpp), where its cars lie elsewhere.
void moves(void* kept, uint32_t (*to)(uint32_t))
{
    Kept& k = *(Kept*)kept;
    for (Slot& s : g_slot) s = Slot();
    for (uint32_t i = 0; i < k.n && i < 32; i++) if (!(k.car[i].s.p = to(k.car[i].s.p))) k.car[i].at = 72;
}

// The grip set-up of a car is done.
void grip_done(uint32_t ctx)
{
    if (!g_race.load(std::memory_order_relaxed)) return;
    if (!guest_ok(ctx)) return;
    const uint32_t p = rd32(ctx + 8);
    if (!guest_ok(p) || played_back(p)) return;
    Slot* const c = slot_of(p, false);
    if (!c || !c->on) return;                                        // from its first step on
    const bool wears = race_wears(p);
    for (int i = 0; i < 4; i++) {
        const uint32_t w = wheel_at(p, i);
        const float most = rdf(w + W_MOST), own = wears ? rdf(w + W_OWN) : 1.0f;
        if (!in(most, 0.0f, 1e6f)) continue;
        wrf(w + W_MOST, most / (in(own, 0.05f, 2.0f) ? own : 1.0f) * c->w[i].grip);
        const float a = rdf(w + W_SLIP), k = 1.0f + (c->w[i].stiff - 1.0f) * (1.0f - tyre::ramp(fabsf(a), 0.3f, 0.6f));
        if (!in(a, -1.5f, 1.5f)) continue;
        if (!c->put[i] || a != c->slip_put[i]) c->slip_was[i] = a;    // once for each slip the game worked out
        c->slip_put[i] = c->slip_was[i] * k;
        c->put[i] = true;
        wrf(w + W_SLIP, c->slip_put[i]);
    }
}

// The game's own step of temperature and wear is done for this car.
void step_done(uint32_t ctx)
{
    const bool race = g_race.load(std::memory_order_relaxed) != 0, wheel = wheel_host_tyres_wanted() != 0;
    if (!race && !wheel) return;
    if (!guest_ok(ctx) || !g_at) return;
    const uint32_t p = rd32(ctx + 8), s = rd32(ctx + 12);
    if (!guest_ok(p) || !guest_ok(s) || played_back(p)) return;
    Slot* c = nullptr;
    if (race) {
        g_step++;
        c = slot_of(p, true);
        if (c) {
            c->seen = g_step;
            for (int i = 0; i < 4; i++) {
                if (!c->put[i]) continue;
                c->put[i] = false;
                const uint32_t w = wheel_at(p, i);
                if (rdf(w + W_SLIP) == c->slip_put[i]) wrf(w + W_SLIP, c->slip_was[i]);
            }
            step(*c, ctx, p, s);
        }
        g_step_ms.store(now_ms(), std::memory_order_relaxed);
    }
    if (wheel && rd8(p + 0x5E0) == 3 && at_the_wheel(p)) feel(c, p, s);   // 3: driven with a wheel (or what stands in for one)
}

}  // namespace

// r3: the car's step context.
extern "C" void gt5_hook_tyre_grip(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    gt5_damage_before((uint32_t)r3);
    grip_done((uint32_t)r3);
    gt5_damage_bend((uint32_t)r3);
}
extern "C" void gt5_hook_tyre_step(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    gt5_damage_before((uint32_t)r3);
    step_done((uint32_t)r3);
    gt5_damage_step((uint32_t)r3);
}

// A car is about to enter a race (gt5_racecars.cpp; r3 = Organizer::Impl): whether this race takes them (gt5_grip.cpp has the fields).
extern "C" void gt5_tyres_race_enter(ppu_context* ctx)
{
    const int64_t t = now_ms();
    static std::atomic<int64_t> last{0};
    const bool first = t - last.exchange(t) > 1000;
    if (first) g_races.fetch_add(1);
    if (!g_want.load(std::memory_order_relaxed)) { g_race.store(0); return; }
    const uint32_t impl = (uint32_t)ctx->gpr[3];
    const uint32_t r = guest_ok(impl) ? rd32(impl + 0xA6C) : 0, d = guest_ok(r) ? rd32(r + 4) : 0;
    const int type = guest_ok(d) ? (int)(int16_t)(rd32(d + 4) >> 16) : -1, online = guest_ok(d) ? rd8(d + 0x48) != 0 : 1;
    // A licence test is a race of one car to the game (type 0); what kind of event it is tells it apart.
    const int mode = gt5_event_mode(), cars = guest_ok(d) ? (int)(rd32(d + 0x34) & 0xFFFF) : 0;
    const char* why = nullptr;
    if (gt5_setting_bool("GT5_LAN", 0)) why = "LAN play is on";
    else if (gt5_setting_bool("GT5_GHOSTS", 0)) why = "ghost sharing is on";
    else if (type != 0) why = type == 1 ? "a time trial" : type == 2 ? "a drift trial" : "not a race against others";
    else if (online) why = "an online race";
    else if (mode >= 0 ? mode != 0 && mode != 4 : cars < 2) why = "a licence test or a special event";
    if (first && !why && t - g_step_ms.load() > 1000) {              // no car is driving: the road and the tyres begin anew
        for (Slot& s : g_slot) s = Slot();
        g_road.clear();
    }
    g_race.store(why ? 0 : 1);
    if (first) fprintf(stderr, "[tyres] race %d: %s%s\n", g_races.load(), why ? "the game's own tyres: " : "tyres that live", why ? why : "");
}

extern "C" int gt5_tyres_found(void)
{
    static const bool built = gt5_ppu_hook_in_build("tyre_grip", nullptr, nullptr) && gt5_ppu_hook_in_build("tyre_step", nullptr, nullptr) &&
                              gt5_ppu_hook_in_build("race_enter", nullptr, nullptr);
    return built ? 1 : 0;
}
extern "C" int gt5_tyrefeel_found(void) { return gt5_ppu_hook_in_build("tyre_step", nullptr, nullptr) ? 1 : 0; }
extern "C" int gt5_tyres_wanted(void) { return g_want.load(std::memory_order_relaxed) || (g_at && wheel_host_tyres_wanted()); }
extern "C" int gt5_tyres_now(void) { return g_race.load(std::memory_order_relaxed); }
extern "C" void gt5_tyres_take(uint32_t phys)
{
    g_me.store(phys, std::memory_order_relaxed);
    g_me_ms.store(now_ms(), std::memory_order_relaxed);
}
extern "C" int gt5_tyres_read(Gt5TyreShow* out)
{
    if (!g_race.load(std::memory_order_relaxed)) return 0;
    std::lock_guard<std::mutex> lk(g_show_mx);
    if (!g_show_ms || now_ms() - g_show_ms > 1000) return 0;
    *out = g_show;
    return 1;
}
extern "C" float gt5_tyres_shake(void)
{
    return g_race.load(std::memory_order_relaxed) && now_ms() - g_shake_ms.load(std::memory_order_relaxed) < 100 ? g_shake.load(std::memory_order_relaxed) : 0.0f;
}

extern "C" void gt5_tyres_start(void)
{
    unsigned addr = 0;
    g_built = gt5_tyres_found() != 0;
    if (gt5_ppu_hook_in_build("tyre_step", &addr, nullptr)) g_at = addr == 0x0057586Cu || addr == 0x00575870u ? &k100 : &k2xx;
    if (g_built && gt5_rewind_part("tyres", sizeof(Kept), keep, put_back)) gt5_rewind_part_moves("tyres", moves);
    follow();
    gt5_settings_on_change("GT5_TYRES", setting_changed, nullptr);
    gt5_settings_on_change("GT5_TYRE_WEAR", setting_changed, nullptr);
}
