// test_rewind_parts.cpp - what the port keeps of a race outside the game's memory goes back with it: the opponents' drivers
// (src/gt5_rival.cpp) and the tyres (src/gt5_tyres.cpp), both as they are in the game, under src/gt5_rewind.cpp itself. A made-up game
// around them: cars that turn as they are steered with the grip their tyres have, on the made-up track of test_rival.cpp.
// Each moment of the race is written down, the game's memory and the features' own; after every rewind the race has to be the one it was
// at that moment, and driven on with the same hands the same step for step.
// Build: clang++ -std=c++17 -O2 -I../src -I<ps3recomp>/runtime/ppu test_rewind_parts.cpp ../src/gt5_rival.cpp ../src/gt5_tyres.cpp
// "0 wrong", then what it costs. An argument: that many cars (16). A second one, "test": the rewind's own test (GT5_REWIND_TEST), on a road
// that has taken rubber: both drives have to be the same.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static double s_clock = 1e6, s_real = 0;                 // microseconds: the rewind's clock follows the race, not the time this takes
static double test_clock();
#define GT5_REWIND_OWN_CLOCK test_clock()
#include "../src/gt5_rewind.cpp"
#include "../src/gt5_rival_people.h"
#include "../src/gt5_telemetry.h"
#include "../src/gt5_tyres.h"
#include <cmath>
#include <map>
#include "../libs/hardware/wheel.h"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <werapi.h>
#undef small
#else
#include <sys/mman.h>
#endif
namespace rival {
#include "test_rival_track.h"
}

static double real_us() { return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static double test_clock() { return s_clock + (real_us() - s_real); }
static void clock_on(double us) { s_clock += us - (real_us() - s_real); s_real = real_us(); }

static int wrong, checks;
static void is(const char* what, long long got, long long want)
{
    checks++;
    if (got == want) return;
    if (++wrong <= 40) printf("WRONG %s: %lld, not %lld\n", what, got, want);
}

namespace t {
constexpr uint32_t IMG = 0x10000, HEAP = 0x60000000;
struct Mem {
    static uint8_t* at(uint32_t ea, uint32_t) { return vm_base + ea; }
    uint32_t rd32(uint32_t ea) const { return ::rd32(ea); }
    uint32_t rd16(uint32_t ea) const { return ::mem.rd16(ea); }
};
const Mem mem;
#include "test_rewind_heap.h"
}
using t::wr32; using t::wrf; using t::rdf; using t::FakeHeap; using t::make_class;

// ---- the game's and the port's other parts ----------------------------------------------------------------------------------------
constexpr int MOST = 32;
static int CARS = 16;
static int g_rubber;                                     // the tyres know where on the road they are
static const char* g_level = "strong";
static uint32_t g_org;
static void (*g_loaded)(void);
struct Class { uint32_t cars, car, cond, chunk, drivers, idiot, human, ai, org; } C;
struct Game {
    FakeHeap* h = nullptr;
    uint32_t R = 0, d = 0, cc = 0, cond = 0, chunks = 0, dc = 0, self = 0, keeper = 0, block = 0, env = 0;
    uint32_t driver[MOST] = {}, ai[MOST] = {}, state[MOST] = {}, lines[MOST] = {}, spec[MOST] = {}, ctx[MOST] = {}, contact[MOST] = {};
    uint32_t phys(int i) const { return chunks + 16 + (uint32_t)i * 0x2590 + 0x12D0; }
} G;
static rival::Track T;
static std::map<uint32_t, void (*)(ppu_context*)> g_reg;
constexpr uint32_t OPD = t::IMG + 0x200, CODE = t::IMG + 0x300;      // what the three functions are called by, and where they are
struct gt5_func_entry { uint64_t addr; void (*func)(ppu_context*); const char* name; };
static void who_fn(ppu_context*);
static void in_fn(ppu_context*);
static void ai_fn(ppu_context*);
extern "C" {
uint8_t* vm_base;
volatile unsigned g_gt5_settings_gen = 1;
PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
extern const gt5_func_entry function_table[] = {{CODE, who_fn, ""}, {CODE + 4, in_fn, ""}, {CODE + 8, ai_fn, ""}};
extern const uint64_t function_table_count = 3;
int gt5_setting_bool(const char* k, int d) { return !strcmp(k, "GT5_REWIND") ? 1 : d; }
int gt5_setting_int(const char* k, int d) { return !strcmp(k, "GT5_TYRES") ? 1 : !strcmp(k, "GT5_TYRE_WEAR") ? 5 : d; }
size_t gt5_setting_str(const char* k, char* b, size_t n) { return (size_t)snprintf(b, n, "%s", !strcmp(k, "GT5_RIVAL") ? g_level : ""); }
static void (*g_level_told)(const char*, const char*, const char*, void*);
void gt5_settings_on_change(const char* k, void (*fn)(const char*, const char*, const char*, void*), void*) { if (!strcmp(k, "GT5_RIVAL")) g_level_told = fn; }
void ps3_on_loaded(void (*fn)(void)) { g_loaded = fn; }
void gt5_menu_notice(int, const char*, const char*, unsigned) {}
int gt5_ppu_hook_in_build(const char*, unsigned* a, int*) { if (a) *a = 0x0057586C; return 1; }
uint32_t gt5_main_heap(void) { return FakeHeap::MGR; }
uint32_t gt5_telemetry_org(void) { return g_org; }
void gt5_telemetry_refresh_soon(void) {}
void gt5_damage_before(uint32_t) {}
void gt5_damage_bend(uint32_t) {}
void gt5_damage_step(uint32_t) {}
int gt5_event_mode(void) { return 0; }
int gt5_hardcore_wanted(void) { return 0; }
int gt5_race_hands(void) { return 1; }
int gt5_drivers_here(void) { return 1; }
int ppu_lwmutex_known(uint32_t) { return 0; }
void gt5_guest_write(uint32_t to, const void* from, uint32_t n) { memcpy(vm_base + to, from, n); }
int gt5_find_release(void) { return GT5_REL_EU100; }
int gt5_racesave_before(uint32_t) { return 0; }
void gt5_racesave_after(uint32_t) {}
void gt5_racesave_session(int) {}
const gt5_find_segs* gt5_find_segments(void) { static const gt5_find_segs s = {t::IMG, t::IMG + 0x40000, t::IMG + 0x40000, t::IMG + 0x50000, 0, 0}; return &s; }
uint32_t gt5_find_vtable(const char* n) { return strstr(n, "InputInterface") ? 1 : strstr(n, "AIDriver") ? 2 : C.human - 8; }
uint32_t gt5_find_slot_opd(uint32_t vt, int slot) { return OPD + 16 * (vt == 2 ? 2u : slot == 2 ? 0u : 1u); }
uint32_t gt5_find_opd_code(uint32_t opd) { return CODE + (opd - OPD) / 4; }
void ppu_register_function(uint64_t a, void (*fn)(ppu_context*)) { g_reg[(uint32_t)a] = fn; }
int rsx_replay_on(void) { return 0; }
void cellAudio_set_add(void (*)(float*, unsigned)) {}
int wheel_host_tyres_wanted(void) { return 0; }
void wheel_host_tyres(const WheelTyres*) {}
int gt5_race_field_found(void) { return 1; }
int gt5_race_field(Gt5RaceField* f)
{
    memset(f, 0, sizeof *f);
    f->cars = CARS; f->laps = 20; f->course = 0x4C;
    for (int i = 0; i < CARS; i++) f->car[i].phys = G.phys(i);
    return 1;
}
int gt5_telemetry_places(float*, int) { return 0; }
void gt5_rival_start(void);
int gt5_rival_found(void);
void gt5_hook_tyre_grip(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t);
void gt5_hook_tyre_step(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t);
void gt5_tyres_race_enter(ppu_context*);
}

// ---- the made-up game's race ------------------------------------------------------------------------------------------------------
static uint32_t object(uint32_t bytes, uint32_t first = 0) { const uint32_t e = G.h->alloc(bytes); for (uint32_t o = 0; o < bytes; o += 4) wr32(e + o, 0); if (first) wr32(e, first); return e; }
enum : uint32_t { TH = 0x1000, V = 0x1004, YAW = 0x1008, SPIN = 0x100C, LOCK = 0x1010, S = 0x1014, PUT = 0x1018 };      // in a car's physics block, the test's own
static float g_out[4];                                   // where an answer lies (guest memory: G.env + 0x40)

static void lay(int i, float x, float y, float th, float v)     // a car's place, front and speed as the game has them
{
    const uint32_t p = G.phys(i);
    wrf(p + TH, th); wrf(p + V, v);
    wrf(p + 0x10, x); wrf(p + 0x14, y); wrf(p + 0x18, 5.0f);
    wrf(p + 0x1C, cosf(th)); wrf(p + 0x20, sinf(th)); wrf(p + 0x3C, 1.0f);
    wrf(p + 0x7CC, v * cosf(th)); wrf(p + 0x7D0, v * sinf(th)); wrf(p + 0x7C4, v);
}
static void new_session()
{
    G.R = object(0xB80); G.d = object(0x100); G.cc = object(0x90, C.cars); G.cond = object(0x440, C.cond); G.chunks = object((uint32_t)CARS * 0x2590 + 16); G.dc = object(0x25C, C.drivers);
    G.self = object(0x40); G.keeper = object(0x40); G.block = object(0x10); G.env = object(0x80);
    wr32(g_org + 0xA6C, G.R); wr32(g_org + 0xA70, G.cc); wr32(g_org + 0xA74, G.dc);
    wr32(G.R + 4, G.d); wr32(G.d + 0x34, (uint32_t)CARS); wr32(G.R + 0x4F4, G.cc); wr32(G.R + 0x4F8, G.dc); wr32(G.cc + 0x80, G.cond); wr32(G.cond + 4, G.chunks + 16); wr32(G.chunks + 12, (uint32_t)CARS);
    wr32(G.self + 0xC, G.dc); wr32(G.dc + 0x250, G.keeper); wr32(G.keeper + 0x10, G.block); wr32(G.block, rival::kRoadAt);
    wrf(G.env + 0x28, 25.0f);
    for (int i = 0; i < CARS; i++) {
        wr32(G.chunks + 16 + (uint32_t)i * 0x2590, C.chunk);
        G.driver[i] = object(0x1A00, i ? C.idiot : C.human); G.ai[i] = object(0x800, C.ai); G.state[i] = object(0x100); G.lines[i] = object(0x20); G.spec[i] = object(0x1800);
        G.ctx[i] = object(0x40); G.contact[i] = object(0x200);
        const uint32_t a = G.ai[i], p = G.phys(i), s = G.spec[i], rec = object(0x80);
        wr32(G.dc + 4 + 16 * (uint32_t)i, G.driver[i]); wr32(G.driver[i] + 8, a); wr32(a + 8, G.driver[i]); wr32(a + 0xC, G.lines[i]); wr32(G.lines[i] + 4, rival::kLinesAt);
        wr32(a + 0x1C, s); wr32(a + 0x20, p); wr32(a + 0x30, G.state[i]); vm_base[G.state[i] + 0xA5] = 1;
        wr32(G.driver[i] + 0x24, rec); vm_base[rec + 8] = 0x10; snprintf((char*)vm_base + rec + 0xC, 40, "A. Driver %d", i); vm_base[rec + 0x5F] = vm_base[rec + 0x60] = 100; vm_base[rec + 0x66] = 1;
        wrf(s + 0x18, 2.6f); wrf(s + 0x11D0, 7000.0f); wrf(s + 0x11D4, 6400.0f);
        for (uint32_t k = 0; k < 6; k++) { wrf(s + 0x4D0 + k * 0x208 + 0x0C, 0.2f); wrf(s + 0x4D0 + k * 0x208 + 0x10, 1.35f); }
        wr32(G.ctx[i], G.env); wr32(G.ctx[i] + 8, p); wr32(G.ctx[i] + 12, s); wr32(G.ctx[i] + 16, g_rubber ? G.contact[i] : 0);
        wrf(p + 0x5C8, 1.0f / 60); vm_base[p + 0x650] = 1;
        const float at = T.len - 30 - (float)i * 9.0f;
        float x, y;
        T.place(at, i & 1 ? -2.0f : 2.0f, &x, &y);
        const int q = (int)(T.wrap_s(at) / T.ds) % T.n;
        lay(i, x, y, atan2f(T.ty[q], T.tx[q]), 14.0f);
        wrf(p + S, at);
        for (uint32_t w = 0; w < 4; w++) { const uint32_t b = p + 0x70 + 0x14C * w; wrf(b + 0x90, 1.0f); wrf(b + 0xE8, 25.0f); wrf(b + 0xEC, 25.0f); wrf(b + 0xF0, 32.0f); wrf(G.contact[i] + 0x60 * w + 0x50, 305.0f); }
    }
    ppu_context c;
    memset(&c, 0, sizeof c);
    c.gpr[3] = g_org;
    gt5_tyres_race_enter(&c);
    gt5_rewind_session(1);
}

static void call(uint32_t k, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t* back)      // one of the three, by its descriptor
{
    static void (*const own[3])(ppu_context*) = {who_fn, in_fn, ai_fn};
    ppu_context c;
    memset(&c, 0, sizeof c);
    c.gpr[3] = r3; c.gpr[4] = r4; c.gpr[5] = r5;
    if (::rd32(OPD + 16 * k) == OPD + 16 * k) g_reg[OPD + 16 * k](&c); else own[k](&c);
    if (back) *back = c.gpr[3];
}
static void who_fn(ppu_context* c) { c->gpr[3] = c->gpr[4] ? 1 : 0; }
static void ai_fn(ppu_context* c)                        // the game's own driver: along the line at a walking racer's pace. It steers to the right by plus
{
    const uint32_t a = (uint32_t)c->gpr[3], out = (uint32_t)c->gpr[4], p = ::rd32(a + 0x20);
    int hint = (int)::rd32(a + 0x40) - 1;
    float s = 0, n = 0;
    const float th = rdf(p + TH), v = rdf(p + V);
    if (!T.locate(rdf(p + 0x10), rdf(p + 0x14), &hint, &s, &n)) hint = -1;
    wr32(a + 0x40, (uint32_t)(hint + 1));
    const int q = (int)(T.wrap_s(s + 4) / T.ds) % T.n;
    const float e = rival::wrap_angle(th - atan2f(T.ty[q], T.tx[q])), k = T.at(T.k, s + 5);
    const uint32_t seed = ::rd32(a + 0x44) * 1664525u + 1013904223u;       // its hand shakes: numbers of its own that have to go back too
    wr32(a + 0x44, seed);
    const float steer = rival::clampf((2.6f + 0.0022f * v * v) * (k - 0.02f * n - 0.25f * e) + (float)(seed >> 24) * 1e-5f, -0.5f, 0.5f);
    wrf(out, v < 17 ? 0.5f : 0.0f); wrf(out + 4, v > 19 ? 0.3f : 0.0f); wrf(out + 8, -steer); wrf(out + 0xC, 0); wrf(out + 0x14, 1.1f);
}
static void in_fn(ppu_context* c)
{
    const uint32_t i = (uint32_t)c->gpr[4], out = (uint32_t)c->gpr[5];
    for (uint32_t o = 0; o < 0x18; o += 4) wr32(out + o, 0);
    if (i) call(2, G.ai[i], out, 0, nullptr);
    c->gpr[3] = 1;
}

static int g_ours;                                       // cars our drivers had in the last step
static float hands(uint32_t clock) { return 16.0f + 3.0f * sinf((float)clock * 0.01f); }      // how fast the player goes at a moment of the race
static void game_step()
{
    const uint32_t clock = ::rd32(G.R + 0x1E0);
    wr32(G.R + 0x1E0, clock + 1);
    g_ours = 0;
    for (int i = 0; i < CARS; i++) {
        uint64_t r = 0;
        call(0, G.self, (uint64_t)i, 0, &r);
        const uint32_t out = G.env + 0x40;
        call(1, G.self, (uint64_t)i, out, &r);
        g_ours += i && rdf(out + 0x14) == 1.0f;
        for (uint32_t k = 0; k < 3; k++) wrf(G.phys(i) + PUT + 4 * k, rdf(out + 4 * k));
    }
    for (int i = 0; i < CARS; i++) {
        const uint32_t p = G.phys(i);
        const float v = rdf(p + V), th = rdf(p + TH), yaw = rdf(p + YAW);
        rival::Plain a;
        a.x = rdf(p + 0x10); a.y = rdf(p + 0x14); a.th = th; a.v = v; a.yaw = yaw;
        const float slip = rival::clampf(yaw * v / 11.0f, -1, 1) * 0.10f;
        float before = 0, after = 0;
        for (uint32_t w = 0; w < 4; w++) {
            const uint32_t b = p + 0x70 + 0x14C * w;
            const float load = w < 2 ? 3500.0f : 3200.0f;
            wrf(b + 0x88, load); wrf(b + 0x58, slip); wrf(b + 0x64, v * cosf(slip)); wrf(b + 0x60, v * sinf(slip)); wrf(b + 0x68, v * (1 + rdf(p + SPIN) - rdf(p + LOCK)));
            wrf(b + 0x8C, 1.35f * load * rdf(b + 0x90)); before += 1.35f * load;
            const float fx = w < 2 ? 1.3f : -1.3f, fy = w & 1 ? -0.8f : 0.8f;
            wrf(G.contact[i] + 0x60 * w + 0x1C, a.x + fx * cosf(th) - fy * sinf(th)); wrf(G.contact[i] + 0x60 * w + 0x20, a.y + fx * sinf(th) + fy * cosf(th)); wrf(G.contact[i] + 0x60 * w + 0x24, 5.0f);
        }
        gt5_hook_tyre_grip(nullptr, G.ctx[i], 0, 0, 0);
        for (uint32_t w = 0; w < 4; w++) {
            const uint32_t b = p + 0x70 + 0x14C * w;
            const float most = rdf(b + 0x8C);
            after += most;
            wrf(b + 0xB0, slip * 10.0f * most * 0.9f); wrf(b + 0xC0, (rdf(p + PUT) - rdf(p + PUT + 4)) * 0.3f * most);
            for (uint32_t o = 0xE8; o <= 0xF0; o += 4) wrf(b + o, rdf(b + o) - 0.02f);
            wrf(b + 0xF4, rdf(b + 0xF4) + 2e-6f); wrf(b + 0x90, 1.0f - 0.2f * rdf(b + 0xF4));
        }
        gt5_hook_tyre_step(nullptr, G.ctx[i], 0, 0, 0);
        if (i) {
            rival::CarOut o;
            o.throttle = rdf(p + PUT); o.brake = rdf(p + PUT + 4); o.steer = -rdf(p + PUT + 8);
            a.mu = 1.1f * after / before;
            a.step(o, 1.0f / 60);
            wrf(p + YAW, a.yaw); wrf(p + SPIN, a.spin); wrf(p + LOCK, a.lock);
            lay(i, a.x, a.y, a.th, a.v);
        } else {                                         // the player, on rails: the others come up to them
            const float go = hands(clock), s = T.wrap_s(rdf(p + S) + go / 60);
            float x, y;
            T.place(s, 1.0f, &x, &y);
            const int q = (int)(s / T.ds) % T.n;
            wrf(p + S, s);
            lay(i, x, y, atan2f(T.ty[q], T.tx[q]), go);
        }
    }
}
static void beat()
{
    ppu_context c;
    memset(&c, 0, sizeof c);
    c.gpr[3] = G.R;
    gt5_pre_race_step(&c);
    game_step();
    gt5_hook_race_step(&c, G.R, 0, 0, 0);
    clock_on(1e6 / 60);
}

// ---- a moment of the race: the game's memory and what the features have ------------------------------------------------------------
static uint64_t add(uint64_t s, const void* p, size_t n) { for (size_t i = 0; i + 4 <= n; i += 4) { uint32_t v; memcpy(&v, (const char*)p + i, 4); s = (s ^ v) * 1099511628211ull; } return s; }
struct Moment { uint64_t game = 0, part[4] = {}; float x[MOST], y[MOST]; int ours = 0; };
static double g_new[4]; static int g_moments;              // words of each feature that were different from the last time
static Moment moment()
{
    Moment m;
    m.ours = g_ours;
    g_moments++;
    m.game = add(1469598103934665603ull, vm_base + G.chunks, (size_t)CARS * 0x2590 + 16);
    for (int i = 0; i < CARS; i++) { m.game = add(add(m.game, vm_base + G.driver[i], 0x1A00), vm_base + G.ai[i], 0x800); m.x[i] = rdf(G.phys(i) + 0x10); m.y[i] = rdf(G.phys(i) + 0x14); }
    static std::vector<uint8_t> b, last[4];
    for (size_t k = 0; k < parts().size() && k < 4; k++) {
        b.assign(parts()[k].now.size(), 0xEE);
        parts()[k].save(b.data());
        m.part[k] = add(1469598103934665603ull, b.data(), b.size());
        last[k].resize(b.size());
        for (size_t i = 0; i + 4 <= b.size(); i += 4) g_new[k] += memcmp(&b[i], &last[k][i], 4) != 0;
        last[k] = b;
    }
    return m;
}
static uint32_t now() { return ::rd32(G.R + 0x1E0); }

static std::map<uint32_t, Moment> was;
static float g_apart;                                    // metres, the most any car was from where it had been
static void compare(const char* what, bool to_the_bit)
{
    const auto it = was.find(now());
    if (it == was.end()) return;
    const Moment m = moment();
    for (int i = 0; i < CARS; i++) g_apart = std::max(g_apart, hypotf(m.x[i] - it->second.x[i], m.y[i] - it->second.y[i]));
    if (!to_the_bit) return;
    is("as many cars with our drivers", g_ours, it->second.ours);
    static char b[4][100];
    snprintf(b[0], 100, "%s: the game's memory", what); is(b[0], m.game == it->second.game, 1);
    for (size_t k = 0; k < parts().size(); k++) { snprintf(b[k + 1], 100, "%s: %s", what, parts()[k].name); is(b[k + 1], m.part[k] == it->second.part[k], 1); }
}
static void drive(int n) { for (int i = 0; i < n; i++) { was[now()] = moment(); beat(); } was[now()] = moment(); }

// Held for so many steps from here, let go, and driven on until it is as far as it was, and further.
static void wind(int held, bool to_the_bit, bool pause = false)
{
    const uint32_t from = now();
    gt5_rewind_button(0, 1);
    for (int i = 0; i < held; i++) {
        beat();
        compare("going back", to_the_bit);
        if (pause && i == held / 2) std::this_thread::sleep_for(std::chrono::milliseconds(3200));      // the game's pause: its steps end for a while
    }
    gt5_rewind_button(0, 0);
    const uint32_t at = now();
    is("how far", from - at == (uint32_t)held * 2 || from - at == (uint32_t)held * 2 + 1, 1);     // (every second step was kept)
    for (int i = 0; i < STAND; i++) { beat(); is("it stands", now(), at); compare("standing", to_the_bit); is("known as a time that was", gt5_rewind_again(), 1); }
    while (now() < from) { beat(); compare("driven again", to_the_bit); }
    beat();
    is("a time that wasn't", gt5_rewind_again(), 0);
    if (to_the_bit) drive(200); else { for (int i = 0; i < 200; i++) beat(); }
}

int main(int argc, char** argv)
{
#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    WerSetFlags(WER_FAULT_REPORTING_NO_UI);
    vm_base = (uint8_t*)VirtualAlloc(NULL, 0x64000000, MEM_RESERVE, PAGE_READWRITE);
    VirtualAlloc(vm_base + t::IMG, 0x50000, MEM_COMMIT, PAGE_READWRITE);
    VirtualAlloc(vm_base + 0x30000000, 0x1200000, MEM_COMMIT, PAGE_READWRITE);
    VirtualAlloc(vm_base + t::HEAP, 0x3000000, MEM_COMMIT, PAGE_READWRITE);
#else
    vm_base = (uint8_t*)mmap(NULL, 0x64000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
#endif
    if (argc > 1) CARS = std::min(std::max(atoi(argv[1]), 2), MOST);
    s_real = real_us();
    FakeHeap heap;
    G.h = &heap;
    C = {make_class("N9GTVehicle10CarControlE"), make_class("N9GTVehicle9CarObjectE"), make_class("17DynamicsConductor"), make_class("19AutomobileDataChunk"), make_class("N7GTPilot13DriverControlE"),
         make_class("N7GTPilot14CarDriverIdiotE"), make_class("N7GTPilot14CarDriverHumanE"), make_class("N8AIDriver8AIDriverE"), make_class("9Organizer")};
    const rival::Made made = rival::make(6);
    if (!rival::work_out(made, &T)) { printf("WRONG the made-up track\n"); return 1; }
    memcpy(vm_base + rival::kRoadAt, made.road.data(), made.road.size());
    memcpy(vm_base + rival::kLinesAt, made.lines.data(), made.lines.size());
    g_org = object(0x8000, C.org);
    for (uint32_t k = 0; k < 3; k++) wr32(OPD + 16 * k, CODE + 4 * k);
    g_loaded();
    gt5_rival_start();
    gt5_tyres_start();
    is("both take part, and the hour of the day", (long long)parts().size(), 3);
    is("the drivers' hooks", gt5_rival_found(), 1);

    if (argc > 2) {
#ifdef _WIN32
        _putenv_s("GT5_REWIND_TEST", "1");
#else
        setenv("GT5_REWIND_TEST", "1", 1);
#endif
        g_rubber = 1;
        new_session();
        for (int i = 0; i < 20; i++) beat();
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        for (int i = 0; i < 6000; i++) beat();
        is("our drivers have the others' cars", g_ours > (CARS - 1) * 3 / 4, 1);
        is("compared", st.compared >= 5, 1); is("both times the same", st.differed, 0); is("held by itself", st.back_n >= 1, 1);
        printf("compared %d times\n%d checks, %d wrong\n", st.compared, checks, wrong);
        return wrong ? 1 : 0;
    }

    // ---- to the bit: the tyres don't know where they are, so the rubber on the road plays no part
    new_session();
    drive(20);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));      // (the road is worked out beside the game)
    drive(900);
    is("our drivers have the others' cars", g_ours, CARS - 1);
    drive(1800);
    const float used = st.ring.bytes_used() / 1048576.0f;
    const double each = st.keep.mean();
    printf("%d cars: a state %.0f KB, %u of them = %.1f s in %.1f MB; kept in %.0f us\n", CARS, st.ring.bytes_state() / 1024.0, st.ring.states(), st.ring.steps_back() * EVERY / 60.0, used, each);
    for (size_t k = 0; k < parts().size(); k++) printf("  %s: %.1f KB, %.1f of them new in a step\n", parts()[k].name, parts()[k].size / 1024.0, g_new[k] / g_moments * 4 / 1024.0);
    wind(120, true);
    wind(30, true);
    wind(3, true);
    wind(400, true, true);
    drive(1300);
    wind(590, true);
    printf("%u put back, %.0f us each; %.4f m apart at the most\n", st.put.n, st.put.mean(), g_apart);
    is("not a hair", g_apart == 0, 1);

    // back to when our drivers hadn't begun: they take the cars again
    was.clear();
    gt5_rewind_session(0);
    new_session();
    drive(100);
    const int early = g_ours;
    drive(200);
    is("another race: they have them again", early == 0 && g_ours == CARS - 1, 1);
    gt5_rewind_button(0, 1);
    for (int i = 0; i < 148; i++) beat();
    gt5_rewind_button(0, 0);
    is("back at its start", now() < 10, 1);
    for (int i = 0; i < STAND + 400; i++) beat();
    is("and they have them once more", g_ours, CARS - 1);
    // the switch off and on again, in between a way back over both
    g_level = ""; g_level_told(nullptr, nullptr, nullptr, nullptr);
    for (int i = 0; i < 120; i++) beat();
    is("off: the game's own", g_ours, 0);
    gt5_rewind_button(0, 1); for (int i = 0; i < 100; i++) beat(); gt5_rewind_button(0, 0);
    is("off, and back to when it was on: still off", g_ours, 0);
    for (int i = 0; i < STAND + 60; i++) beat();
    g_level = "normal"; g_level_told(nullptr, nullptr, nullptr, nullptr);
    for (int i = 0; i < 300; i++) beat();
    is("on again", g_ours, CARS - 1);
    gt5_rewind_button(0, 1); for (int i = 0; i < 200; i++) beat(); gt5_rewind_button(0, 0);
    for (int i = 0; i < STAND + 300; i++) beat();
    is("and back to when it was off: they begin once more", g_ours, CARS - 1);

    // ---- with the road's rubber, which stays where it is
    g_rubber = 1;
    gt5_rewind_session(0);
    was.clear();
    new_session();
    drive(3000);
    is("on the road's rubber", g_ours > (CARS - 1) * 3 / 4, 1);
    g_apart = 0;
    wind(120, false);
    printf("with the rubber the first time left on the road: four seconds driven again end %.2f m apart at the most\n", g_apart);
    is("still nearly the same race", g_apart < 3.0f, 1);
    printf("%d checks, %d wrong\n", checks, wrong);
    return wrong ? 1 : 0;
}
