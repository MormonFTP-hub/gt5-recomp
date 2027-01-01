// test_racesave.cpp - src/gt5_racesave.cpp itself (and gt5_rewind.cpp, whose hook it hangs on) with a made-up game around it: the game's heap,
// its named classes, a race with sixteen cars whose opponents are drawn by lot, one step after the other. The race is saved in the middle, the
// game "quits" (its memory is wiped, everything of the port's is as at a start), it starts again with everything at other addresses and other
// opponents drawn, and the race that goes on is compared with the one that was never interrupted, step for step. Then all that has to be
// refused: cut, changed and foreign files, another build, another game, another car, another place on the grid, another track.
// Build: clang++ -std=c++17 -O2 -I../src -I<ps3recomp>/runtime/ppu test_racesave.cpp ../src/gt5_rewind.cpp; prints "0 wrong", then what it costs.
// "test_racesave save=60,again=25" runs the test the game itself has in it.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
static std::string g_build = "build 1";
#define GT5_RACESAVE_BUILD g_build
#include "../src/gt5_racesave.cpp"
#include <filesystem>
#include <map>
#include <random>
#ifdef _WIN32
#include <werapi.h>
#undef small
#else
#include <sys/mman.h>
#endif
extern "C" void gt5_rewind_session(int);
extern "C" int gt5_rewound_now(void);
extern "C" int gt5_rewind_going(void);
extern "C" int gt5_rewind_part(const char* name, uint32_t size, void (*save)(void*), void (*load)(const void*));
extern "C" int gt5_rewind_part_moves(const char* name, void (*moves)(void*, uint32_t (*)(uint32_t)));
extern "C" void gt5_rewind_button(int from, int down);
extern "C" int gt5_pre_race_step(ppu_context*);
extern "C" void gt5_hook_race_step(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t);

static int wrong;
static void is(const char* what, long long got, long long want)
{
    if (got == want) return;
    if (++wrong <= 40) printf("WRONG %s: %lld, not %lld\n", what, got, want);
}

namespace t {
constexpr uint32_t IMG = 0x10000, HEAP = 0x60000000, HEAP_BYTES = 0x3000000;
struct Mem {
    static uint8_t* at(uint32_t ea, uint32_t) { return vm_base + ea; }
    uint32_t rd32(uint32_t ea) const { return gt5rw::rd32(ea); }
    uint32_t rd16(uint32_t ea) const { return gt5rw::mem.rd16(ea); }
};
const Mem mem;
#include "test_rewind_heap.h"
}
using t::wr32; using t::wr16; using t::wrf; using t::rdf; using t::FakeHeap; using t::make_class;

// ---- the game's and the port's other parts ----------------------------------------------------------------------------------------
static int g_on = 1, g_rewind = 0, g_mode = 0, g_hands = 0, g_players = 1, g_rel = GT5_REL_EU100;
static uint32_t g_org;
static std::string g_said, g_title = "BCES00569";
static std::vector<uint32_t> g_locks;
static void (*g_loaded)(void);
extern "C" {
uint8_t* vm_base;
volatile unsigned g_gt5_settings_gen = 1;
int gt5_setting_bool(const char* k, int) { return !strcmp(k, "GT5_RACE_SAVE") ? g_on : g_rewind; }
void ps3_on_loaded(void (*fn)(void)) { g_loaded = fn; }
void gt5_menu_notice(int, const char* en, const char*, unsigned) { if (en) g_said = en; }
int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
uint32_t gt5_main_heap(void) { return FakeHeap::MGR; }
uint32_t gt5_telemetry_org(void) { return g_org; }
int gt5_event_mode(void) { return g_mode; }
int gt5_hardcore_wanted(void) { return 0; }
int gt5_race_hands(void) { return g_hands; }
float gt5_wet_line(void) { return 0.62f; }                  // the road is more than half wet
int gt5_drivers_here(void) { return g_players; }
int ppu_lwmutex_known(uint32_t a) { return std::find(g_locks.begin(), g_locks.end(), a) != g_locks.end(); }
void gt5_guest_write(uint32_t to, const void* from, uint32_t n) { memcpy(vm_base + to, from, n); }
int gt5_find_release(void) { return g_rel; }
const char* gt5_find_release_name(void) { return "Europe 1.00"; }
const char* cellGame_get_title_id(void) { return g_title.c_str(); }
int (*volatile g_ps3_gpu_lost_save)(void);
const gt5_find_segs* gt5_find_segments(void) { static const gt5_find_segs s = {t::IMG, t::IMG + 0x40000, t::IMG + 0x40000, t::IMG + 0x50000, 0, 0}; return &s; }
}

// ---- a race ----------------------------------------------------------------------------------------------------------------------
constexpr uint32_t CARS = 16, PACKED = 0x220, NAMED = 0x40;
// Where the made-up race has its things: as in 1.00, as in 2.11 ("211"), as in 2.17 ("217") or as in Asia's 2.01 ("201"). The entries begin 16
// bytes into their piece, behind how many they are. second: in a driver, its second piece; ais: in the AI's manager, its list of drivers.
struct Lay { const char* name; int rel; uint32_t clock, began, order, over, count, entries, entry, start, sheet, list, times, temps, weather, day, replay, stride, own, cond, second, ais, manager; };
static const Lay kLay[] = {
    {"100", GT5_REL_EU100, 0x1E0, 0x1D0, 0x2B0, 0x3B0, 0x988, 0x23C, 0x530, 0x474, 0x24, 0x424, 0x2A8, 0x9DC, 0x9F8, 0x9E8, 0xA2C, 0x2590, 0x5F0, 0x80, 0x24, 0x2CC, 0x380},
    {"211", GT5_REL_211,   0x1D8, 0x1C8, 0x2A8, 0x3A8, 0x984, 0x234, 0x630, 0x52C, 0x2C, 0,     0x2A0, 0x9D8, 0x9F4, 0x9E4, 0xA34, 0x2510, 0x8F0, 0x88, 0x2C, 0x3A0, 0x450},
    {"217", GT5_REL_217,   0x1D8, 0x1C8, 0x2A8, 0x3A8, 0x984, 0x234, 0x640, 0x52C, 0x2C, 0,     0x2A0, 0x9D8, 0x9F4, 0x9E4, 0xA34, 0x2510, 0x8F0, 0x88, 0x2C, 0x3A0, 0x450},
    {"201", GT5_REL_AS201, 0x1D8, 0x1C8, 0x2A8, 0x3A8, 0x984, 0x234, 0x600, 0x504, 0x28, 0,     0x2A0, 0x9D8, 0x9F4, 0x9E4, 0xA28, 0x24F0, 0x8F0, 0x88, 0x2C, 0x380, 0x438},
};
static Lay L = kLay[0];
#define STRIDE L.stride
#define ENTRY L.entry
struct Class { uint32_t cars, car, cond, chunk, drivers, idiot, human, ai, render, org; } C;
struct Blob { uint8_t car[PACKED], names[NAMED]; };
struct Choice { int course = 7, laps = 60, seat = 7; uint32_t kind = 5, km = 0, luck = 1; };    // what the player asks for, and the lot
struct Game {
    std::unique_ptr<FakeHeap> h;
    uint32_t org = 0, R = 0, d = 0, cc = 0, cond = 0, chunks = 0, dc = 0, entries = 0, objs = 0, model = 0, times = 0, temps = 0, weather = 0, results = 0, pits = 0, stranger = 0, pilots = 0, manager = 0, turns = 0;
    uint32_t driver[CARS] = {}, ai[CARS] = {}, own[CARS] = {}, list[CARS] = {};
    std::vector<uint32_t> all;
    Choice ask;
    uint32_t rnd = 1;
    uint32_t clock() const { return gt5rw::rd32(R + L.clock); }
    uint32_t draw() { return rnd = rnd * 1664525u + 1013904223u, rnd >> 8; }
} G;
extern "C" int gt5_telemetry_places(float* p, int)
{
    for (uint32_t i = 0; i < CARS; i++) for (uint32_t k = 0; k < 3; k++) p[3 * i + k] = rdf(G.chunks + 16 + i * STRIDE + 0x12E0 + 4 * k);
    return (int)CARS;
}
static uint32_t rd(uint32_t ea) { return gt5rw::rd32(ea); }
static void fill(uint32_t ea, uint32_t n, uint32_t v = 0) { for (uint32_t o = 0; o < n; o += 4) wr32(ea + o, v); }
static uint32_t object(uint32_t bytes, uint32_t first = 0) { const uint32_t e = G.h->alloc(bytes); fill(e, bytes); if (first) wr32(e, first); G.all.push_back(e); return e; }

// Where in their pieces the race's objects begin: in every session somewhere else.
static std::vector<uint32_t> leads()
{
    Heap<gt5rw::Mem> h; h.manager = FakeHeap::MGR; h.sizes = FakeHeap::SIZES;
    std::vector<uint32_t> v = {G.R, G.times, G.temps, G.weather, G.manager};
    for (uint32_t i = 0; i < CARS; i++) { v.push_back(G.ai[i]); v.push_back(G.driver[i]); v.push_back(G.own[i]); }
    for (uint32_t& ea : v) ea -= h.piece(ea).ea;
    return v;
}

// The port and the game as at a start of the program; shift: how much else lies in the heap before.
static void new_program(uint32_t shift)
{
    while (s_busy.load(std::memory_order_acquire)) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    gt5_rewind_session(0);
    st = State(); s_in = Entered(); s_seat = -1; s_want[0].reset(); s_want[1].reset(); s_last.reset();
    s_there.store(-1); s_waiting.store(0); s_here.store(0); s_looked = false;
    memset(vm_base + t::HEAP, 0, t::HEAP_BYTES);
    G = Game();
    G.h = std::make_unique<FakeHeap>();
    for (uint32_t i = 0; i < shift; i++) object(0x10 + (i * 1237) % 0x3000);
    for (const uint32_t n : {0xB80u, 0x1C4u, 0x198u, 0x330u, L.manager, 0x800u, 0x94u}) for (uint32_t i = 0; i < shift % 6; i++) object(n);     // others of the same sizes
    g_org = G.org = object(0x14000, C.org);
}

// A car as the game packs it for its list: a head, then what makes it this car.
static Blob pack(uint32_t kind, uint32_t slot, uint32_t km)
{
    Blob b;
    memset(&b, 0, sizeof b);
    b.car[0] = (uint8_t)(slot << 1); b.car[1] = 0xC0; b.car[3] = (uint8_t)G.draw();              // (a byte of the head that is drawn anew each time)
    for (uint32_t i = 0x28; i < PACKED; i++) b.car[i] = (uint8_t)((kind * 2654435761u + i * 40503u) >> 13);
    b.car[0x30] = (uint8_t)km;                           // (what the car has driven since)
    for (uint32_t i = 0; i < NAMED; i++) b.names[i] = (uint8_t)((kind * 97u + i) >> 2);
    return b;
}
static float of_blob(uint32_t ea, uint32_t i) { return (float)vm_base[ea + 0x28 + i % (PACKED - 0x28)] / 256.0f; }

// The player chose; the game makes the race.
static int g_waits;                                     // steps the cars wait on the grid before the player starts the race: its clock runs then too
static void beat();
static void new_race(const Choice& c)
{
    G.ask = c; G.rnd = c.luck;
    gt5_rewind_session(0);
    g_hands = 0;
    // the list of the race to come
    const uint32_t op = object(8), list = object(8);
    wr32(op, list);
    std::vector<Blob> packed;
    for (uint32_t i = 0; i < CARS; i++) {
        wr32(list + 4, i);
        gt5_racesave_reserve(op, (int)i == c.seat);
        packed.push_back(pack((int)i == c.seat ? c.kind : 100u + G.draw() % 900u, i, (int)i == c.seat ? c.km : 0));
    }
    // the race's own things; how they lie depends on what was there before
    for (uint32_t i = 0; i < c.luck % 7; i++) object(0x200 + 0x130 * i);
    const uint32_t junk = object(0x1A00);
    for (uint32_t o = 0; o < 0x1A00; o += 4) wr32(junk + o, G.draw());
    G.R = object(0xB80); G.d = object(0x260); G.model = object(0x400, C.render);
    G.cc = object(0x90, C.cars); G.cond = object(0x440, C.cond); G.chunks = object(CARS * STRIDE + 16);
    G.dc = object(0x25C, C.drivers); G.entries = object(CARS * ENTRY + 16) + 16; wr32(G.entries - 4, CARS); G.results = object(CARS * 0x200); G.objs = object(CARS * L.own + 16);
    G.times = object(0x1C4); G.temps = object(0x198); G.weather = object(0x330); G.pits = object(0x38C);
    wr32(G.org + 0xA6C, G.R); wr32(G.org + 0xA70, G.cc); wr32(G.org + 0xA74, G.dc);
    wr32(G.R + 4, G.d); wr32(G.R + L.entries, G.entries); wr32(G.R + L.entries + 4, G.entries + CARS * ENTRY); wr32(G.R + L.count, CARS);
    wr32(G.R + L.times, G.times); wr32(G.R + L.temps, G.temps); wr32(G.R + L.weather, G.weather); wr32(G.R + L.day, G.org + 0x13000); wr32(G.R + 0x944, G.pits);
    wr32(G.R + 0x8, junk);
    G.pilots = object(0x20); G.manager = object(L.manager); G.turns = object(CARS * 4);
    wr32(G.dc + 0x258, G.pilots); wr32(G.pilots + 4, G.manager); wr32(G.manager + L.ais, G.turns); wr32(G.manager + L.ais + 4, G.turns + CARS * 4);
    g_locks = {G.pits + 0x20};
    wr32(G.pits + 0x20, 0xFFFFFFFF); wr32(G.pits + 0x28, 0x12);
    // its numbers
    wr16(G.d + 4, 0); wr16(G.d + 0x0C, (uint32_t)c.laps); wr32(G.d + 0x2C, (uint32_t)c.course); wr32(G.d + 0x5C, G.draw()); wr32(G.d + 0x100, G.model);
    for (uint32_t o = 0xA4; o < 0xB8; o += 4) wr32(G.d + o, G.draw());                           // the weather's seed and what it starts from
    // the cars come in
    for (uint32_t i = 0; i < CARS; i++) {
        const uint32_t car = object(PACKED), names = object(NAMED), rec = object(0x24), p = G.chunks + 16 + i * STRIDE, e = G.entries + i * ENTRY;
        memcpy(vm_base + car, packed[i].car, PACKED); memcpy(vm_base + names, packed[i].names, NAMED);
        wr32(rec, i); wr32(rec + 8, car); wr32(rec + 0x0C, PACKED); wr32(rec + 0x10, names); wr32(rec + 0x14, NAMED);
        ppu_context ctx;
        memset(&ctx, 0, sizeof ctx);
        ctx.gpr[3] = G.org; ctx.gpr[4] = i; ctx.gpr[5] = rec;
        gt5_pre_race_entry(&ctx);
        wr32(p, C.chunk); wr32(G.objs + 16 + i * L.own, C.car); wr32(G.objs + 16 + i * L.own + 0x20, G.model);
        for (uint32_t k = 0; k < 0x180; k++) wrf(p + 0x400 + 4 * k, 1.0f + of_blob(car, k));     // what this car is like
        for (uint32_t k = 0; k < 0x40; k++) wr32(p + 0xB00 + 4 * k, G.draw());                    // what was in that memory before
        const bool me = (int)i == c.seat;
        G.driver[i] = object(0x1A00, me ? C.human : C.idiot); G.own[i] = object(0x94); if (c.luck % 2 && i % 3 == 1) object(0x94); G.ai[i] = object(0x800, C.ai);
        wr32(G.dc + 4 + 16 * i, G.driver[i]); wr32(G.driver[i] + L.second, G.own[i]); wr32(G.driver[i] + L.second + 4, G.own[i]); wr32(G.driver[i] + 8, G.ai[i]);
        wr32(G.driver[i] + 0x95C, junk);                                                            // a word nobody ever wrote
        wr32(G.ai[i] + 8, G.driver[i]); wr32(G.ai[i] + 0x10, G.draw()); wr32(G.ai[i] + 0x14, p); wr32(G.ai[i] + 0x18, G.model);
        wrf(p + 0x12F4, 0.0f); wrf(p + 0x12E0, 8.0f * (float)i); wrf(p + 0x12E4, -6.0f * (float)i);
        wr32(e + 0x0C, G.objs + 16 + i * L.own); wr32(e + L.sheet, G.results + i * 0x200);
        if (L.list) { G.list[i] = object(12); wr32(e + L.list, G.list[i]); }
        wr16(G.R + L.order + 2 * i, i);
    }
    wr32(G.cc + 8, G.objs + 16); wr32(G.cc + L.cond, G.cond); wr32(G.cond + 4, G.chunks + 16); wr32(G.chunks + 12, CARS); wr32(G.objs + 12, CARS);
    gt5_racesave_weather(vm_base + G.d);
    for (uint32_t o = 0; o < 0x330; o += 4) wr32(G.weather + o, (rd(G.d + 0xB0) ^ o) * 1664525u >> 9);
    for (uint32_t o = 0; o < 0x198; o += 4) wrf(G.temps + o, 20.0f + (float)(rd(G.d + 0xA4) % 9));
    fill(G.org + 0x13000, 0x40); wr32(G.org + 0x1300C, 2010); wr32(G.org + 0x13010, 12); wr32(G.org + 0x13014, 24);
    wr32(G.R + L.began + 4, 180);                              // the race began three seconds after the grid
    for (int i = 0; i < g_waits; i++) beat();
    gt5_rewind_session(1);
}
static void quit_race() { gt5_rewind_session(0); for (const uint32_t e : G.all) if (e != G.org) G.h->free(e); G.all.clear(); }

static float hands_at(uint32_t clock) { return 0.001f * (float)((int)(clock % 7) - 3); }   // the same at the same moment of the race
static void game_step()
{
    const uint32_t clock = G.clock();
    wr32(G.R + L.clock, clock + 1);
    wr32(G.times + 0x34, clock); wr32(G.times + 0x64, rd(G.times + 0x64) + 1);
    wr32(G.org + 0x1301C, rd(G.org + 0x1301C) + 3);
    if (clock % 50 == 0) {                               // the race makes a list anew, also in the very step it was saved before; the old one's place goes to somebody else
        const uint32_t was = rd(G.R + 0x40), l = object(0x60);
        wr32(l + 4, clock); wr32(G.R + 0x40, l);
        if (was) G.h->free(was);
        const uint32_t s = object(0x60);
        fill(s, 0x60, 0xABCD0000u + clock);
        if (G.stranger) G.h->free(G.stranger);
        G.stranger = s;
    }
    wr32(G.weather + 0x40, rd(G.weather + 0x40) * 1664525u + rd(G.weather + 0x44));
    wrf(G.temps + 0x20, rdf(G.temps + 0x20) * 0.9999f + (float)(rd(G.weather + 0x40) >> 28) * 0.001f);
    const float grip = 1.0f + 0.01f * rdf(G.temps + 0x20);
    for (uint32_t i = 0; i < CARS; i++) {
        const uint32_t p = G.chunks + 16 + i * STRIDE + 0x12D0, a = G.ai[i], own = G.own[i], e = G.entries + i * ENTRY, res = G.results + i * 0x200;
        const uint32_t seed = rd(a + 0x10) * 1664525u + 1013904223u;
        wr32(a + 0x10, seed);                            // (now and then it looks like an address of the heap)
        if (clock % 50 == i) wr32(a + 0x14, G.chunks + 16 + (seed >> 9) % CARS * STRIDE);         // whom it follows
        const float ahead = rdf(rd(a + 0x14) + 0x12E4), power = 40.0f + 20.0f * rdf(G.chunks + 16 + i * STRIDE + 0x400 + 4 * (clock % 0x180));
        const float h = rdf(p + 0x20) + ((int)i != G.ask.seat ? (float)(seed >> 24) * 1e-4f - 0.0127f + 1e-7f * ahead : hands_at(clock)), v = rdf(p + 0x24) + (power * grip - rdf(p + 0x24)) * 0.004f;
        wrf(p + 0x20, h); wrf(p + 0x24, v);
        wrf(p + 0x10, rdf(p + 0x10) + v * h / 60); wrf(p + 0x14, rdf(p + 0x14) + v / 60);
        for (uint32_t o = 0x40; o < 0x700; o += 4) wrf(p + o, rdf(p + o) * 0.99f + h * (float)o * 0.001f + v);
        for (uint32_t o = 0x100; o < 0x300; o += 4) wrf(a + o, rdf(a + o) * 0.9f + rdf(p + 0x14));
        for (uint32_t o = 0; o < 0x40; o += 4) wrf(own + o, rdf(own + o) * 0.5f + v);
        wrf(G.driver[i] + 0x200, h);
        if (clock % 100 == 0) wr32(G.driver[i] + L.second + 4, own + 4 * std::min(clock / 100, 0x25u));      // where its list ends: full after 37, and there the next car's begins
        wr32(e + 0x18, clock);
        if (clock % 1000 == 10 * i) { wr32(res + clock / 1000 % 64 * 4, clock); wr32(e + L.start, clock); wr32(e + 0x20, rd(e + 0x20) + 1); if (L.list) wr32(G.list[i] + 4, clock); }
        wr32(G.turns + 4 * ((i + clock) % CARS), G.ai[i]);                                          // whose turn it is
        if (i == 0) { wr32(G.manager + 0x10, clock * 3); wr32(G.manager + L.ais + 0x50, clock * 7); wr32(G.manager + L.manager - 4, G.ai[clock % CARS]); }
    }
    if (clock % 300 == 0) { const uint32_t k = clock / 300 % (CARS - 1), was = gt5rw::mem.rd16(G.R + L.order + 2 * k); wr16(G.R + L.order + 2 * k, gt5rw::mem.rd16(G.R + L.order + 2 + 2 * k)); wr16(G.R + L.order + 2 + 2 * k, was); }
    wr32(G.pits + 0x20, clock);                          // the lock's owner
    wr32(G.pits + 0x80, clock / 100);
}
static uint32_t g_beat;
static bool lives(uint32_t ea) { Heap<gt5rw::Mem> h; h.manager = FakeHeap::MGR; h.sizes = FakeHeap::SIZES; return h.piece(ea).live; }
static void others(uint32_t n) { for (uint32_t i = 0; i < CARS; i++) wr32(G.objs + 16 + i * L.own + 0x500, n * 3 + i); wr32(G.model + 0x40, n); }     // the drawing's thread, between two steps
static void beat()
{
    ppu_context ctx;
    memset(&ctx, 0, sizeof ctx);
    ctx.gpr[3] = G.R;
    const uint32_t lock = rd(G.pits + 0x20), draw = rd(G.objs + 16 + 0x500), model = rd(G.model + 0x40), theirs = G.stranger ? rd(G.stranger + 0x50) : 0;
    gt5_pre_race_step(&ctx);
    is("the lock's words stay", rd(G.pits + 0x20), lock);
    is("and another thread's", rd(G.objs + 16 + 0x500), draw);
    is("and what isn't the race's", rd(G.model + 0x40), model);
    if (G.stranger) is("and what somebody made where a list of the race's was", rd(G.stranger + 0x50), theirs);
    if (rd(G.R + 0x40)) is("the race's own list is one", rd(G.R + 0x40) != G.stranger && lives(rd(G.R + 0x40)), 1);
    game_step();
    gt5_hook_race_step(&ctx, G.R, 0, 0, 0);
    others(++g_beat);
}
// The race's own state: every word that is part of it, addresses as what they lead to.
static std::vector<uint32_t> g_words;                    // of the last sum
static uint64_t race_sum()
{
    uint64_t s = 1469598103934665603ull;
    g_words.clear();
    const auto word = [&](uint32_t v) { s = (s ^ v) * 1099511628211ull; g_words.push_back(v); };
    const auto add = [&](uint32_t ea, uint32_t n) { for (uint32_t o = 0; o < n; o += 4) word(rd(ea + o)); };
    word(G.clock()); add(G.R + L.began, 8); add(G.R + L.order, 2 * CARS); add(G.times + 0x30, 0x40); add(G.temps, 0x198); add(G.weather, 0x330); add(G.org + 0x1300C, 0x28); add(G.results, CARS * 0x200); word(rd(G.pits + 0x80));
    for (uint32_t i = 0; i < CARS; i++) {
        const uint32_t p = G.chunks + 16 + i * STRIDE;
        add(p + 0x400, 0x600); add(p + 0x12D0, 0x700); add(G.driver[i] + 0x200, 4); add(G.own[i], 0x94); add(G.ai[i] + 0x10, 4); add(G.ai[i] + 0x100, 0x200);
        word(rd(G.ai[i] + 0x14) - G.chunks); word(rd(G.ai[i] + 8) == G.driver[i]); word(rd(G.driver[i] + L.second + 4) - G.own[i]); word(rd(G.ai[i] + 0x18) == G.model);
        const uint32_t e = G.entries + i * ENTRY;
        word(rd(e + 0x18)); word(rd(e + 0x20)); word(rd(e + L.start)); word(rd(e + 0x0C) - G.objs); if (L.list) word(rd(G.list[i] + 4));
        for (uint32_t k = 0; k < CARS; k++) if (rd(G.turns + 4 * i) == G.ai[k]) word(k);
    }
    word(rd(G.manager + 0x10)); word(rd(G.manager + L.ais + 0x50)); word(rd(G.dc + 0x258) == G.pilots && rd(G.pilots + 4) == G.manager && rd(G.manager + L.ais) == G.turns);
    for (uint32_t k = 0; k < CARS; k++) if (rd(G.manager + L.manager - 4) == G.ai[k]) word(k);
    return s;
}

static uint32_t g_part, g_part_moved;                    // another feature's: it keeps where a car lies
static void drive(int n) { for (int i = 0; i < n; i++) beat(); }
static void grid(int n = 90) { drive(n); g_hands = 1; }
static void wait() { while (s_busy.load(std::memory_order_acquire)) std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
static bool said(const char* t) { return g_said.compare(0, strlen(t), t) == 0; }
static void save() { g_said.clear(); gt5_racesave_save(); wait(); }
static void go() { g_said.clear(); gt5_racesave_go(); wait(); }
static std::vector<uint8_t> file(const char* p = "racesave/single.race") { std::vector<uint8_t> b; read_whole(p, &b); return b; }
static void put_file(const std::vector<uint8_t>& b, const char* p = "racesave/single.race") { FILE* f = fopen(p, "wb"); if (b.size()) fwrite(b.data(), 1, b.size(), f); fclose(f); }

// The race that starts now is driven on its own, whatever is saved: every step of it as if nothing had been asked.
static void untouched(const char* what, const Choice& c, uint32_t shift)
{
    new_program(shift); g_on = 0; g_gt5_settings_gen = g_gt5_settings_gen + 1;
    new_race(c); grid();
    std::vector<uint64_t> own;
    for (int i = 0; i < 400; i++) { beat(); own.push_back(race_sum()); }
    new_program(shift); g_on = 1; g_gt5_settings_gen = g_gt5_settings_gen + 1;
    go();
    new_race(c); grid();
    int differ_ = 0;
    for (int i = 0; i < 400; i++) { beat(); differ_ += race_sum() != own[(size_t)i]; }
    is(what, differ_, 0);
    is("and nothing goes on", st.stand || st.in, 0);
}

static void play()
{
    Choice a;
    a.luck = 11;
    std::map<uint32_t, uint64_t> was;                    // clock -> the race that is never interrupted
    std::vector<uint32_t> then_words;                    // of its first step on
    const auto is_that = [&](const char* what, uint32_t clock) {
        const bool same = race_sum() == was[clock];
        is(what, G.clock() == clock && same, 1);
        if (!same && G.clock() == clock) for (size_t i = 0, n = 0; i < g_words.size() && i < then_words.size() && n < 5; i++) if (g_words[i] != then_words[i]) { printf("  word %zu of %zu: %08X, not %08X\n", i, g_words.size(), g_words[i], then_words[i]); n++; }
    };
    new_program(3);
    is("found", gt5_racesave_found(), 1); is("nothing saved yet", gt5_racesave_there(), 0);
    go(); is("and it says so", said("No race is saved"), 1);
    new_race(a);
    drive(90);
    save(); is("on the grid nothing is saved", said("This race can't"), 1);
    g_hands = 1; drive(10);
    is("may be saved now", gt5_racesave_here(), 1);
    drive(4900);
    g_hands = 0; drive(5); is("not in the pits", gt5_racesave_here(), 0); save(); is("nor saved there", said("This race can't"), 1); is("no file", gt5_racesave_there(), 0);
    g_hands = 1; drive(95);
    is("5000 steps with the car", G.clock(), 5100);
    g_part = G.chunks + 16 + 3 * STRIDE + 0x100;         // (the other feature's: car 3)
    for (const uint32_t at : {G.R + L.temps, G.R + L.weather, G.R + L.times, G.entries + L.sheet}) {
        const uint32_t is_there = rd(at);
        wr32(at, 0); save(); wr32(at, is_there);
        is("a race with a part that isn't found isn't saved", gt5_racesave_there(), 0);
    }
    save();
    is("saved", said("Race saved"), 1); is("there", gt5_racesave_there(), 1);
    const uint32_t at = G.clock();
    const std::vector<uint8_t> whole = file();
    is("a file", whole.size() > 100000, 1);
    const uint32_t chunks_then = G.chunks, seed = rd(G.d + 0xB0);
    const auto on = [&](int n) { was.clear(); for (int i = 0; i < n; i++) { was[G.clock()] = race_sum(); if (i == 1) then_words = g_words; beat(); } };
    on(3000);
    const float look_us = (float)(st.look_us / st.looks);

    // The next day.
    a.luck = 5012;
    const std::vector<uint32_t> was_in = leads();
    new_program(40);
    is("still there", gt5_racesave_there(), 1);
    go(); is("waits", gt5_racesave_waiting(), 1); is("and says what for", said("Now start that race again"), 1);
    new_race(a);
    is("everything lies elsewhere", G.chunks != chunks_then, 1);
    int others_in = 0;
    { const std::vector<uint32_t> in = leads(); for (size_t i = 0; i < in.size(); i++) others_in += in[i] != was_in[i]; }
    is("also in their pieces of the heap", others_in > 10, 1);
    is("the opponents are the saved ones", s_in.from != nullptr, 1);
    grid();
    int steps = 0;
    g_part = 0;
    while (gt5_racesave_waiting() && steps < 300) { beat(); steps++; }
    is("it goes on a second after the player has the car", steps, SETTLE);
    is("it says so", said("The saved race goes on"), 1);
    is_that("and is that race, a step on", at + 1);
    is("the other feature's car lies where it lies today", g_part, (long long)G.chunks + 16 + 3 * STRIDE + 0x100);
    for (int i = 1; i < STAND; i++) { beat(); is("it stands", G.clock(), at + 1); is("as that race", race_sum() == was[at + 1], 1); }
    int same = 0;
    for (int i = 0; i < 2900; i++) { beat(); same += race_sum() == was[G.clock()]; }
    is("driven on it is the race that was never interrupted, every step of 48 seconds", same, 2900);
    is("it sets no records", gt5_rewound_now(), 1); is("nor stands on for the others", gt5_rewind_going(), 0); is("its weather came from the same numbers", rd(G.d + 0xB0), seed);
    is("and its road is as wet as it was, to a tenth", (vm_base[G.d + 0xA7] >> 3 & 15) - 1, 6);

    // Saved again, later in the same race, in the pause, and the day after.
    save(); is("saved a second time", said("Race saved"), 1);
    const uint32_t at2 = G.clock();
    on(1500);
    a.luck = 77; a.km = 0;
    new_program(9);
    go(); new_race(a); grid(200);
    drive(SETTLE + STAND - 1);
    is_that("the third day", at2 + 1);
    same = 0;
    for (int i = 0; i < 1400; i++) { beat(); same += race_sum() == was[G.clock()]; }
    is("goes on as well", same, 1400);

    // The same race from its start once more, without quitting: the opponents are the same, it goes on at once.
    save();
    const uint32_t at3 = G.clock();
    const uint64_t then = race_sum();
    drive(200);
    go();
    drive(STAND + 3);
    is("back in the same race", G.clock(), at3 + 1 + 4 - 1);
    (void)then;
    // Asked twice: no longer.
    go(); go(); is("no longer waits", gt5_racesave_waiting(), 0); is("says so", said("No longer waiting"), 1);
    drive(200);

    // Rewind and this in one race.
    g_rewind = 1; g_gt5_settings_gen = g_gt5_settings_gen + 1;
    drive(400);
    uint32_t c = G.clock();
    gt5_rewind_button(0, 1); drive(60); gt5_rewind_button(0, 0);
    is("wound back", G.clock() < c - 100, 1);
    drive(300);
    save(); is("saved after winding back", said("Race saved"), 1);
    const uint32_t at4 = G.clock();
    on(900);
    a.luck = 4242;
    new_program(21); go(); new_race(a); grid(); drive(SETTLE + STAND - 1);
    is_that("goes on after winding back", at4 + 1);
    drive(500); is("still that race", race_sum() == was[G.clock()], 1);
    c = G.clock();
    gt5_rewind_button(0, 1); drive(30); gt5_rewind_button(0, 0);
    is("and winds back", G.clock() < c - 50 && race_sum() == was[G.clock()], 1);
    g_rewind = 0; g_gt5_settings_gen = g_gt5_settings_gen + 1;
    drive(10);

    // ---- what has to be refused ----
    const std::vector<uint8_t> good = file();
    const auto refused = [&](const char* what, const std::vector<uint8_t>& b, const char* says) {
        put_file(b); new_program(5); go();
        is(what, gt5_racesave_waiting(), 0);
        if (!said(says)) { wrong++; printf("WRONG %s: it says \"%s\"\n", what, g_said.c_str()); }
    };
    refused("an empty file", {}, "The saved race can't be read");
    refused("a cut file", std::vector<uint8_t>(good.begin(), good.begin() + (long)good.size() / 2), "The saved race can't be read");
    { std::vector<uint8_t> b = good; b.resize(b.size() - 1); refused("one byte short", b, "The saved race can't be read"); }
    { std::vector<uint8_t> b = good; b.push_back(0); refused("one byte long", b, "The saved race can't be read"); }
    { std::vector<uint8_t> b(300000, 0x47); refused("something else", b, "The saved race can't be read"); }
    std::mt19937 rng(5);
    int through = 0;
    for (int i = 0; i < 400; i++) {
        std::vector<uint8_t> b = good;
        const size_t k = i < 40 ? (size_t)i : rng() % b.size();
        b[k] ^= (uint8_t)(1u << rng() % 8);
        Save s;
        const Bad r = from_bytes(b, game_id(), build_id(), &s);
        through += r == WHOLE && !(k >= 12 && k < 16);  // (those four say nothing)
    }
    is("400 files with one bit turned over", through, 0);
    // And should a wrong one have the right sum: it is read without going past its end.
    int read = 0;
    for (int i = 0; i < 300; i++) {
        std::vector<uint8_t> b = good;
        for (int k = 0; k < 3; k++) { const size_t w = HEAD + rng() % (i < 150 ? 4000u : (uint32_t)(b.size() - HEAD)); b[w] = (uint8_t)rng(); }
        const uint64_t sum = sum_of(&b[HEAD], b.size() - HEAD);
        memcpy(&b[24], &sum, 8);
        Save s;
        read += from_bytes(b, game_id(), build_id(), &s) == WHOLE;
    }
    is("300 more with the right sum were read or refused", read >= 0, 1);

    put_file(good);
    g_build = "build 2"; new_program(5); go(); is("another build", gt5_racesave_waiting(), 0); is("says so", said("That race was saved with another version"), 1); g_build = "build 1";
    g_title = "BCJS30001"; new_program(5); go(); is("another game", gt5_racesave_waiting(), 0); is("says so", said("That race was saved with another version"), 1); g_title = "BCES00569";
    is("the file is as it was", file() == good, 1);

    Choice o = a;
    o.luck = 900; o.course = 8; untouched("another track: untouched", o, 12);
    is("it waits on", gt5_racesave_waiting(), 1);
    o = a; o.luck = 901; o.laps = 5; untouched("other laps: untouched", o, 12);
    o = a; o.luck = 902; o.seat = 3; untouched("another place on the grid: untouched", o, 12);
    o = a; o.luck = 903; g_mode = 4; untouched("a career race: untouched", o, 12); g_mode = 0;
    // The player comes with another car, or the same one with other parts: its opponents are the saved ones, but it goes on as it is.
    const auto other_car = [&](const char* what, uint32_t kind) {
        new_program(30); go();
        Choice p = a;
        p.luck = 904; p.kind = kind;
        const uint32_t kept = G.org;
        new_race(p);
        grid();
        const uint32_t c0 = G.clock();
        drive(SETTLE + 200);
        is(what, G.clock(), c0 + SETTLE + 200);
        is("said", said("Not the saved race"), 1); is("no longer waits", gt5_racesave_waiting(), 0); is("the Organizer", G.org, kept);
    };
    other_car("another car", 6);
    // Nothing is written that isn't: the memory before and after a refusal, byte for byte.
    {
        new_program(30); go();
        Choice p = a;
        p.luck = 905; p.kind = 9;
        new_race(p);
        grid(); drive(SETTLE - 1);
        const std::vector<uint8_t> before_(vm_base + t::HEAP, vm_base + t::HEAP + t::HEAP_BYTES);
        ppu_context ctx;
        memset(&ctx, 0, sizeof ctx);
        ctx.gpr[3] = G.R;
        g_said.clear();
        gt5_pre_race_step(&ctx);
        is("another car: refused", said("Not the saved race"), 1);
        is("not a byte of the game was written", memcmp(before_.data(), vm_base + t::HEAP, t::HEAP_BYTES), 0);
        game_step(); gt5_hook_race_step(&ctx, G.R, 0, 0, 0);
    }
    is("the file is as it was", file() == good, 1);

    // A disk that doesn't take it: the old one stays.
    new_program(2); new_race(a); grid(); drive(300);
    std::filesystem::create_directory("racesave/single.race.new");
    save(); is("not written", said("The race wasn't saved"), 1); is("the old one is whole", file() == good, 1);
    std::filesystem::remove("racesave/single.race.new");
    // What was left of a write that was cut off by a power cut isn't looked at.
    put_file(std::vector<uint8_t>(good.begin(), good.begin() + 1000), "racesave/single.race.new");
    go(); is("a half written new one doesn't matter", gt5_racesave_waiting(), 1); go();
    save(); is("and is written over", said("Race saved"), 1); is("gone", std::filesystem::exists("racesave/single.race.new"), 0);

    // Where it isn't allowed nothing is saved.
    const auto never = [&](const char* what) { drive(5); save(); is(what, said("This race can't"), 1); };
    g_mode = 1; never("a licence"); g_mode = 0;
    wr32(G.d + 4, 0x00010000); never("a time trial"); wr32(G.d + 4, 0);
    wr32(G.d + 0x48, 0x01000000); never("online"); wr32(G.d + 0x48, 0);
    wr32(G.R + L.replay, 0x60001000); never("a replay"); wr32(G.R + L.replay, 0);
    g_players = 2; never("two players"); g_players = 1;
    wr32(G.R + L.over, 1); never("somebody has finished"); wr32(G.R + L.over, 0);
    drive(5); save(); is("and again", said("Race saved"), 1);
    g_on = 0; g_gt5_settings_gen = g_gt5_settings_gen + 1; drive(5); is("switched off", gt5_racesave_here(), 0);
    g_on = 1; g_gt5_settings_gen = g_gt5_settings_gen + 1; drive(70);
    save(); is("switched on in the middle of a race", said("Works from the next race on"), 1);
    go(); drive(200); is("nor does the saved one go in", gt5_racesave_waiting(), 1); go();
    quit_race();
    save(); is("after the race", said("This race can't"), 1);

    // Two kinds of race, two files.
    g_mode = 4; a.luck = 31; new_program(8); new_race(a); grid(); drive(700); save();
    is("a career race has its own file", file("racesave/career.race").size() > 100000 && file().size() > 100000, 1);
    const uint32_t at5 = G.clock();
    on(300);
    new_program(19); go(); a.luck = 32; new_race(a); grid(); drive(SETTLE + STAND - 1);
    is_that("the career race is that one", at5 + 1); drive(200); is_that("and goes on", at5 + 201);
    g_mode = 0;

    printf("the file %.2f MB, %d pieces; a look %.0f us (once a second), read for the save %.1f ms\n", whole.size() / 1048576.0, (int)st.pieces.size(), look_us, [] {
        const char* why = nullptr;
        const double t0 = now_us();
        collect(&why);
        return (now_us() - t0) / 1000.0;
    }());

    // The graphics stop for good in the middle of a race: saved without being asked, and the next start goes on by itself.
    a = Choice();
    a.luck = 21;
    g_mode = 0; g_rel = L.rel; g_on = 1; g_hands = 0;
    new_program(2);
    new_race(a);
    grid(300);
    drive(3000);
    const auto file = [](const char* n) { std::vector<uint8_t> b; read_whole(std::string(kDir) + "/" + n, &b); return b; };
    const std::vector<uint8_t> mine[2] = {file(kFile[0]), file(kFile[1])};
    is("races put aside before", !mine[0].empty() && !mine[1].empty(), 1);
    is("a stop saves the race", g_ps3_gpu_lost_save ? g_ps3_gpu_lost_save() : -1, 1);
    is("and leaves what was put aside", file(kFile[0]) == mine[0] && file(kFile[1]) == mine[1] && !file(kStop).empty(), 1);
    const uint32_t stopped = G.clock();
    on(900);
    a.luck = 4711;
    new_program(21);
    is("no race yet: a stop saves nothing", g_ps3_gpu_lost_save(), 0);
    new_race(a);
    is("waits without being asked", gt5_racesave_waiting(), 1);
    is("that one alone", s_want[0] && !s_want[1], 1);
    grid(200);
    drive(SETTLE + STAND - 1);
    is_that("the race of the stop", stopped + 1);
    same = 0;
    for (int i = 0; i < 800; i++) { beat(); same += race_sum() == was[G.clock()]; }
    is("goes on as if nothing had been", same, 800);
    new_program(5);
    new_race(a);
    is("only once", gt5_racesave_waiting(), 0);
    go();
    is("asked for: the player's own", s_want[0] && s_want[0]->clock != stopped && s_want[1], 1);
    std::error_code gone;
    std::filesystem::remove(std::string(kDir) + "/" + kFile[0], gone);
    new_program(6);
    go();
    is("without one of its kind: the stop's", s_want[0] && s_want[0]->clock == stopped && s_want[1], 1);

    // As in the game: the cars stand on the grid for a while before the race is started, and the next day for another while.
    a.luck = 77; g_hands = 0; g_waits = 2900;
    new_program(12); new_race(a); grid(200); drive(2000); save();
    is("saved after a long wait on the grid", said("Race saved"), 1);
    const uint32_t at6 = G.clock();
    is("its clock had run", at6 > 5000, 1);
    on(900);
    a.luck = 78; g_waits = 1300;
    new_program(31); go(); new_race(a); grid(200); drive(SETTLE + STAND - 1);
    is_that("the race after another wait", at6 + 1);
    same = 0;
    for (int i = 0; i < 800; i++) { beat(); same += race_sum() == was[G.clock()]; }
    is("and it goes on as that one", same, 800);
    g_waits = 0;
}

// The game's own test as the rig runs it (GT5_RACE_SAVE_TEST).
static void rig()
{
    Choice a;
    a.luck = 3;
    new_program(3); new_race(a); grid();
    for (int i = 0; i < 60 * 112; i++) { beat(); wait(); }
    is("saved by itself, put in again, compared for twenty seconds", s_track.n, SECONDS);
    is("the same twenty seconds", (long long)(s_track.worst * 1000), 0);
    a.luck = 4;
    new_program(50); go(); new_race(a); grid();
    drive(SETTLE + STAND + 60 * 21);
    is("and in the next session", s_track.n, SECONDS); is("the same", (long long)(s_track.worst * 1000), 0);
}

int main(int argc, char** argv)
{
#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    WerSetFlags(WER_FAULT_REPORTING_NO_UI);
    vm_base = (uint8_t*)VirtualAlloc(NULL, 0x64000000, MEM_RESERVE, PAGE_READWRITE);
    VirtualAlloc(vm_base + t::IMG, 0x2000000 - t::IMG, MEM_COMMIT, PAGE_READWRITE);     // (a stray word may look like an address in the program)
    VirtualAlloc(vm_base + t::HEAP, t::HEAP_BYTES, MEM_COMMIT, PAGE_READWRITE);
    const auto env = [](const char* k, const char* v) { _putenv_s(k, v); };
#else
    vm_base = (uint8_t*)mmap(NULL, 0x64000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    const auto env = [](const char* k, const char* v) { setenv(k, v, 1); };
#endif
    const std::filesystem::path back = std::filesystem::current_path(), dir = std::filesystem::temp_directory_path() / ("gt5_test_racesave_" + std::to_string((unsigned)time(nullptr)) + "_" + std::to_string(std::random_device()()));
    std::filesystem::create_directory(dir);
    std::filesystem::current_path(dir);
    for (const Lay& l : kLay) if (argc > 1 && !strcmp(argv[1], l.name)) { L = l; g_rel = l.rel; argc--; argv++; }
    { FakeHeap once; }                                    // the program's table of sizes
    C = {make_class("N9GTVehicle10CarControlE"), make_class("N9GTVehicle9CarObjectE"), make_class("17DynamicsConductor"), make_class("19AutomobileDataChunk"), make_class("N7GTPilot13DriverControlE"),
         make_class("N7GTPilot14CarDriverGroveE"), make_class("N7GTPilot14CarDriverHumanE"), make_class("N8AIDriver8AIDriverE"), make_class("N8GTRender5ModelE"), make_class("9Organizer")};
    gt5_rewind_part("test", sizeof g_part, [](void* p) { memcpy(p, &g_part, sizeof g_part); }, [](const void* p) { memcpy(&g_part, p, sizeof g_part); });
    gt5_rewind_part_moves("test", [](void* p, uint32_t (*to)(uint32_t)) { uint32_t v; memcpy(&v, p, 4); v = to(v); memcpy(p, &v, 4); g_part_moved++; });
    g_loaded();
    if (argc > 1) { env("GT5_RACE_SAVE_TEST", argv[1]); rig(); } else play();
    wait();
    std::filesystem::current_path(back);
    std::error_code ec;
    for (const char* const n : {"racesave/single.race", "racesave/career.race", "racesave/single.race.new", "racesave/test.track", "racesave/after-a-stop", "racesave/stop.race", "racesave", ""}) std::filesystem::remove(dir / n, ec);
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
