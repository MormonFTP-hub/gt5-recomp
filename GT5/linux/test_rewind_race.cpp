// test_rewind_race.cpp - src/gt5_rewind.cpp itself with a made-up game around it: the game's heap, its named classes, a race with
// sixteen cars and their drivers in it, one step after the other as the race's thread makes them, other threads that write meanwhile,
// pauses, the pits, a race started again, another race in the same memory. Every state is compared with the one the race had then.
// Build: clang++ -std=c++17 -O2 -I../src -I<ps3recomp>/runtime/ppu test_rewind_race.cpp; prints "0 wrong", then what it costs.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static double s_clock = 1e6, s_real = 0;                 // microseconds; the cost is measured with the real one
static double test_clock();
#define GT5_REWIND_OWN_CLOCK test_clock()
#include "../src/gt5_rewind.cpp"
#include <map>
#include <random>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <werapi.h>
#undef small
#else
#include <sys/mman.h>
#endif

static double real_us() { return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static double test_clock() { return s_clock + (real_us() - s_real); }
static void clock_on(double us) { s_clock += us - (real_us() - s_real); s_real = real_us(); }   // one beat, however long it took here

static int wrong;
static void is(const char* what, long long got, long long want)
{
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
static int g_on = 1, g_mode = 0, g_hands = 0, g_players = 1, g_hard = 0, g_notices, g_rel = GT5_REL_EU100;
static uint32_t g_org, g_mgr = FakeHeap::MGR;
static std::vector<uint32_t> g_locks;
static void (*g_loaded)(void);
static std::map<uint32_t, float> g_pos;
extern "C" {
uint8_t* vm_base;
volatile unsigned g_gt5_settings_gen = 1;
int gt5_setting_bool(const char*, int) { return g_on; }
void ps3_on_loaded(void (*fn)(void)) { g_loaded = fn; }
void gt5_menu_notice(int, const char* en, const char*, unsigned) { if (en) g_notices++; }
int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
uint32_t gt5_main_heap(void) { return g_mgr; }
uint32_t gt5_telemetry_org(void) { return g_org; }
int gt5_event_mode(void) { return g_mode; }
int gt5_hardcore_wanted(void) { return g_hard; }
int gt5_race_hands(void) { return g_hands; }
int gt5_drivers_here(void) { return g_players; }
int ppu_lwmutex_known(uint32_t a) { return std::find(g_locks.begin(), g_locks.end(), a) != g_locks.end(); }
void gt5_guest_write(uint32_t to, const void* from, uint32_t n) { memcpy(vm_base + to, from, n); }
int gt5_find_release(void) { return g_rel; }
int gt5_racesave_before(uint32_t) { return 0; }
void gt5_racesave_after(uint32_t) {}
void gt5_racesave_session(int) {}
const gt5_find_segs* gt5_find_segments(void) { static const gt5_find_segs s = {t::IMG, t::IMG + 0x40000, t::IMG + 0x40000, t::IMG + 0x50000, 0, 0}; return &s; }
}

// ---- a race ----------------------------------------------------------------------------------------------------------------------
constexpr int CARS = 16;
struct Class { uint32_t cars, car, cond, chunk, drivers, idiot, human, ai, render, dme, org; } C;
struct Game {
    FakeHeap* h = nullptr;
    uint32_t org = 0, R = 0, d = 0, cc = 0, cond = 0, chunks = 0, dc = 0, entries = 0, objs = 0, bit = 0, model = 0, dme = 0, list = 0, stranger = 0;
    uint32_t driver[CARS] = {}, ai[CARS] = {};
    uint32_t clock() const { return ::rd32(R + 0x1E0); }
} G;
extern "C" int gt5_telemetry_places(float* p, int)
{
    for (int i = 0; i < CARS; i++) for (int k = 0; k < 3; k++) p[3 * i + k] = rdf(G.chunks + 16 + (uint32_t)i * 0x2590 + 0x12E0 + 4 * (uint32_t)k);
    return CARS;
}
static void fill(uint32_t ea, uint32_t n, uint32_t v = 0) { for (uint32_t o = 0; o < n; o += 4) wr32(ea + o, v); }
static uint32_t object(uint32_t bytes, uint32_t first = 0) { const uint32_t e = G.h->alloc(bytes); fill(e, bytes); if (first) wr32(e, first); return e; }

static void new_session()
{
    G.R = object(0xB80); G.d = object(0x100); G.cc = object(0x90, C.cars); G.cond = object(0x440, C.cond);
    G.chunks = object(CARS * 0x2590 + 16); G.dc = object(0x25C, C.drivers); G.entries = object(0xA610); G.objs = object(CARS * 0x5F0 + 16);
    G.bit = object(0x384); G.model = object(0x400, C.render); G.dme = object(0x1FC8 - 0x10, C.dme); G.list = object(0x60);
    wr32(G.org + 0xA6C, G.R); wr32(G.org + 0xA70, G.cc); wr32(G.org + 0xA74, G.dc);
    wr32(G.R + 4, G.d); wr32(G.R + 0x23C, G.entries); wr32(G.R + 0x944, G.bit); wr32(G.R + 0xA28, G.dme); wr32(G.R + 0x4F4, G.cc); wr32(G.R + 0x4F8, G.dc);
    wr32(G.R + 0x9C8, G.org + 0xA90); wr32(G.R + 0x40, G.list);
    g_locks = {G.R + 0x948};
    wr32(G.R + 0x948, 0xFFFFFFFF); wr32(G.R + 0x950, 0x12);
    wr32(G.cc + 8, G.objs + 16); wr32(G.cc + 0x80, G.cond); wr32(G.cond + 4, G.chunks + 16); wr32(G.chunks + 12, CARS); wr32(G.objs + 12, CARS);
    for (uint32_t i = 0; i < CARS; i++) {
        wr32(G.chunks + 16 + i * 0x2590, C.chunk); wr32(G.objs + 16 + i * 0x5F0, C.car); wr32(G.objs + 16 + i * 0x5F0 + 0x20, G.model);
        G.driver[i] = object(0x1A00, i ? C.idiot : C.human); G.ai[i] = object(0x800, C.ai);
        wr32(G.dc + 4 + 16 * i, G.driver[i]); wr32(G.driver[i] + 8, G.ai[i]); wr32(G.ai[i] + 8, G.driver[i]); wr32(G.ai[i] + 0x10, 77 * i + 1);
        wrf(G.chunks + 16 + i * 0x2590 + 0x12F4, 50.0f);
    }
}
static void end_session()                                // everything back to the heap, and full of something else
{
    for (const uint32_t e : {G.R, G.d, G.cc, G.cond, G.chunks, G.dc, G.entries, G.objs, G.bit, G.model, G.dme, G.list}) G.h->free(e);
    for (int i = 0; i < CARS; i++) { G.h->free(G.driver[i]); G.h->free(G.ai[i]); }
}

static float hands_at(uint32_t clock) { return 0.001f * (float)((int)(clock % 7) - 3); }   // the same at the same moment of the race
static void game_step()
{
    const uint32_t clock = G.clock();
    const float s = hands_at(clock);
    wr32(G.R + 0x1E0, clock + 1);
    for (uint32_t i = 0; i < CARS; i++) {
        const uint32_t p = G.chunks + 16 + i * 0x2590 + 0x12D0, a = G.ai[i];
        const uint32_t seed = ::rd32(a + 0x10) * 1664525u + 1013904223u;
        wr32(a + 0x10, seed);
        const float h = rdf(p + 0x20) + (i ? (float)(seed >> 24) * 1e-4f - 0.0127f : s), v = rdf(p + 0x24) + (60.0f - rdf(p + 0x24)) * 0.004f;
        wrf(p + 0x20, h); wrf(p + 0x24, v);
        wrf(p + 0x10, rdf(p + 0x10) + v * h / 60); wrf(p + 0x14, rdf(p + 0x14) + v / 60);
        for (uint32_t o = 0x40; o < 0xB00; o += 4) wrf(p + o, rdf(p + o) * 0.99f + h * (float)o * 0.001f + v);
        for (uint32_t o = 0x100; o < 0x300; o += 4) wrf(a + o, rdf(a + o) * 0.9f + rdf(p + 0x14));
        wrf(G.driver[i] + 0x200, h); wr32(G.entries + i * 0x530 + 0x18, clock);
        wr32(G.R + 0x48, i);
    }
    wr32(G.R + 0x948, clock);                            // the lock's owner
    if (clock % 97 == 50) {                              // the race makes a new list now and then; the old one's place goes to somebody else
        const uint32_t was = G.list;
        G.list = object(0x60);
        wr32(G.list + 4, clock);
        wr32(G.R + 0x40, G.list);
        G.h->free(was);
        const uint32_t s2 = object(0x60);                // (the same size: it gets that place)
        fill(s2, 0x60, 0xABCD0000u + clock);
        if (G.stranger) G.h->free(G.stranger);
        G.stranger = s2;
    }
}
static void others(uint32_t n)                           // the drawing's thread, between two steps
{
    for (uint32_t i = 0; i < CARS; i++) wr32(G.objs + 16 + i * 0x5F0 + 0x500, n * 3 + i);
    wr32(G.model + 0x40, n);
}
static uint32_t g_beat;
static uint32_t stranger_sum() { uint32_t s = 0; if (G.stranger) for (uint32_t o = 0; o < 0x60; o += 4) s = s * 31 + ::rd32(G.stranger + o); return s; }
static void beat()
{
    ppu_context ctx;
    memset(&ctx, 0, sizeof ctx);
    ctx.gpr[3] = G.R;
    const uint32_t lock = ::rd32(G.R + 0x948), draw = ::rd32(G.objs + 16 + 0x500), sum = stranger_sum(), model = ::rd32(G.model + 0x40), list = ::rd32(G.R + 0x40);
    gt5_pre_race_step(&ctx);
    is("the lock's words are nobody's to put back", ::rd32(G.R + 0x948), lock);
    if (g_beat > 40) is("nor another thread's", ::rd32(G.objs + 16 + 0x500), draw);
    is("nor what isn't the race's", ::rd32(G.model + 0x40), model);
    is("a freed piece somebody else has now", stranger_sum(), sum);
    if (::rd32(G.R + 0x40) != list) is("a pointer never leads to a freed piece", st.heap.piece(::rd32(G.R + 0x40)).live, 1);
    G.list = ::rd32(G.R + 0x40);
    game_step();
    gt5_hook_race_step(&ctx, G.R, 0, 0, 0);
    others(++g_beat);
    clock_on(1e6 / 60);
}
// The race's own state, without what isn't put back.
static uint64_t race_sum()
{
    uint64_t s = 1469598103934665603ull;
    const auto add = [&](uint32_t ea, uint32_t n) { for (uint32_t o = 0; o < n; o += 4) s = (s ^ ::rd32(ea + o)) * 1099511628211ull; };
    add(G.chunks, CARS * 0x2590 + 16); add(G.R + 0x100, 0x800); add(G.entries, 0xA610);
    for (int i = 0; i < CARS; i++) { add(G.driver[i], 0x1A00); add(G.ai[i], 0x800); }
    return s;
}

struct PartT { uint32_t a = 0, b = 0; } g_part;
static uint32_t g_part_loads;
static void part_save(void* p) { memcpy(p, &g_part, sizeof g_part); }
static void part_load(const void* p) { memcpy(&g_part, p, sizeof g_part); g_part_loads++; }

static bool has(uint32_t ea) { const int i = st.ring.find(ea); return i >= 0 && !st.ring.blocks()[(size_t)i].gone; }

static void play()
{
    std::map<uint32_t, uint64_t> was;                    // clock -> the race then
    const auto drive = [&](int n) { for (int i = 0; i < n; i++) { was[G.clock()] = race_sum(); g_part.a = G.clock(); beat(); } };
    // the grid: the player doesn't have the car
    drive(120);
    is("on the grid nothing is kept", st.built, 0);
    g_hands = 1;
    drive(1);
    is("the race is found", st.built, 1);
    is("R", has(G.R), 1); is("the cars", has(G.cc), 1); is("their motion", has(G.chunks), 1); is("the conductor", has(G.cond), 1); is("a driver", has(G.driver[3]), 1); is("an AI", has(G.ai[15]), 1);
    is("the entries", has(G.entries), 1); is("not a model", has(G.model), 0); is("not the network", has(G.dme), 0); is("not the Organizer", has(G.org), 0); is("the cars' objects", has(G.objs), 1);
    const uint32_t late = object(0x100);                 // the race makes another piece once it runs
    wr32(G.R + 0x44, late);
    drive(1);
    is("a piece made since", has(late), 0);
    drive(100);
    is("is found a second later", has(late), 1);
    drive(799);
    is("not wound back yet", gt5_rewound_now(), 0);
    is("may be", gt5_rewind_here(), 1);

    // two seconds of the button: four of the race
    const uint32_t from = G.clock();
    gt5_rewind_button(0, 1);
    uint32_t last = from + 1;
    for (int i = 0; i < 120; i++) {
        beat();
        const uint32_t c = G.clock();
        is("it goes back two at a time", i ? last - c : 2, 2);
        is("and is the race it was", race_sum() == was[c], 1);
        last = c;
    }
    is("how far", from - G.clock() >= 238 && from - G.clock() <= 242, 1);
    is("said", g_notices > 5, 1); is("marked", gt5_rewound_now(), 1); is("going", gt5_rewind_going(), 1);
    is("a feature's own state went along", g_part.a == G.clock() - 1, 1); is("its bytes came each time", g_part_loads, 120);
    gt5_rewind_button(0, 0);
    for (int i = 0; i < STAND; i++) { beat(); is("it stands", G.clock(), last); is("and is still that race", race_sum() == was[last], 1); }
    // and on, with the same hands: the same race again, every step of it
    for (int i = 0; i < 700; i++) { const uint32_t c = G.clock(); is("driven on: the same race", !was.count(c) || race_sum() == was[c], 1); was[c] = race_sum(); g_part.a = c; beat(); }
    is("no longer going", gt5_rewind_going(), 0);

    // a controller that is unplugged with the button down
    gt5_rewind_button(1, 1);
    for (int i = 0; i < 10; i++) beat();
    is("a controller's button", gt5_rewind_going(), 1);
    for (int i = 0; i < 60; i++) beat();
    is("no more word from it: let go", gt5_rewind_going(), 0);

    // a pause: no steps for ten seconds, then the hands aren't known for a moment
    drive(300);
    const uint32_t kept = st.ring.states();
    clock_on(10e6);
    g_hands = 0; drive(24); g_hands = 1; drive(10);
    is("after a pause the past is there", st.ring.states() >= kept, 1);
    // the pits: a second without the car
    g_hands = 0; drive(60);
    is("the pits: gone", st.ring.states(), 0);
    gt5_rewind_button(0, 1);
    uint32_t c = G.clock();
    drive(30);
    is("and the button does nothing", G.clock(), c + 30);
    g_hands = 1; drive(1);
    c = G.clock();
    drive(1); is("nor right after them", G.clock() <= c + 1 && G.clock() + 3 >= c, 1);
    gt5_rewind_button(0, 0);
    drive(STAND + 5);

    // all the way back: at the oldest it stands
    drive(1500);
    gt5_rewind_button(0, 1);
    c = G.clock();
    for (int i = 0; i < 700; i++) beat();
    is("20 seconds and no more", c - G.clock() >= 20 * 60 - 4 && c - G.clock() <= 20 * 60 + 2, 1);
    gt5_rewind_button(0, 0);
    drive(100);

    // the race started again in the same session: the clock begins again
    wr32(G.R + 0x1E0, 0);
    was.clear();
    drive(3);
    is("started again: a new race", gt5_rewound_now(), 0); is("with no past", st.ring.steps_back() <= 1, 1);
    drive(300);
    // ... and another session: the old one's memory belongs to others
    gt5_rewind_button(0, 1); beat(); gt5_rewind_button(0, 0); beat();
    is("marked again", gt5_rewound_now(), 1);
    gt5_rewind_session(0);
    const Game old = G;
    const uint32_t clock = G.clock();
    end_session();
    for (const uint32_t e : {old.R, old.chunks, old.dc}) fill(e, 0x200, 0x5A5A5A5Au);
    new_session();
    is("the new race lies where the old one did", G.R, old.R);
    wr32(G.R + 0x1E0, clock + 1);                        // and its clock happens to be where the other's was
    gt5_rewind_session(1);
    is("another race isn't", gt5_rewound_now() && gt5_rewind_here(), 0);
    drive(200);
    is("another race isn't marked", gt5_rewound_now(), 0);
    is("its pieces", has(G.chunks) && has(G.ai[7]), 1);
    was.clear();
    drive(200);
    gt5_rewind_button(0, 1);
    for (int i = 0; i < 50; i++) { beat(); is("the second race goes back too", race_sum() == was[G.clock()], 1); }
    gt5_rewind_button(0, 0);
    drive(40);

    // where it isn't allowed the memory is never touched
    const auto never = [&](const char* what) {
        gt5_rewind_button(0, 1);
        const uint32_t c0 = G.clock();
        for (int i = 0; i < 100; i++) beat();
        is(what, G.clock(), c0 + 100);
        gt5_rewind_button(0, 0);
    };
    g_mode = 1; never("a licence"); g_mode = 0; drive(50);
    wr32(G.d + 4, 0x00010000); never("a time trial"); wr32(G.d + 4, 0); drive(50);
    wr32(G.d + 0x48, 0x01000000); never("online"); wr32(G.d + 0x48, 0); drive(50);
    wr32(G.R + 0xA2C, 0x60001000); never("a replay"); wr32(G.R + 0xA2C, 0); drive(50);
    g_players = 2; never("two players"); g_players = 1; drive(50);
    g_hard = 1; never("Hardcore"); g_hard = 0; drive(50);
    g_on = 0; g_gt5_settings_gen = g_gt5_settings_gen + 1; never("switched off");
    is("switched off: no memory", (long long)st.ring.bytes_room(), 0);
    g_on = 1; g_gt5_settings_gen = g_gt5_settings_gen + 1; drive(600);
    is("on again in the middle of a race", st.ring.states() > 200, 1);

    // a lap of a race that was wound back stays one, also with Rewind switched off and on again in it
    const auto turn = [&](int on) { g_on = on; g_gt5_settings_gen = g_gt5_settings_gen + 1; };
    turn(0); wr32(G.R + 0x1E0, 0); drive(3); is("started again with it off: no mark", gt5_rewound_now(), 0);
    turn(1); drive(300);
    gt5_rewind_button(0, 1); for (int i = 0; i < 20; i++) beat(); gt5_rewind_button(0, 0); drive(20);
    is("wound back", gt5_rewound_now(), 1);
    turn(0); drive(50); is("off in the same race: the mark stays", gt5_rewound_now(), 1);
    turn(1); drive(50); is("and on again", gt5_rewound_now(), 1);
    turn(0); drive(20); wr32(G.R + 0x1E0, 0); drive(3); is("the race started again: gone", gt5_rewound_now(), 0);
    turn(1); drive(100); is("a clean race", gt5_rewound_now(), 0);
    printf("%d pieces, a state %.0f KB, kept %.0f us, put back %.0f, the watch between two steps %.0f, looked up in %.2f ms\n", (int)st.ring.blocks().size(), st.ring.bytes_state() / 1024.0,
           st.keep.mean(), st.put.mean(), st.idle.mean(), st.walk.mean() / 1000.0);
}

int main(int argc, char** argv)
{
#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    WerSetFlags(WER_FAULT_REPORTING_NO_UI);
    vm_base = (uint8_t*)VirtualAlloc(NULL, 0x64000000, MEM_RESERVE, PAGE_READWRITE);
    VirtualAlloc(vm_base + t::IMG, 0x50000, MEM_COMMIT, PAGE_READWRITE);
    VirtualAlloc(vm_base + t::HEAP, 0x3000000, MEM_COMMIT, PAGE_READWRITE);
    const auto env = [](const char* k, const char* v) { _putenv_s(k, v); };
#else
    vm_base = (uint8_t*)mmap(NULL, 0x64000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    const auto env = [](const char* k, const char* v) { setenv(k, v, 1); };
#endif
    s_real = real_us();
    FakeHeap heap;
    G.h = &heap;
    C = {make_class("N9GTVehicle10CarControlE"), make_class("N9GTVehicle9CarObjectE"), make_class("17DynamicsConductor"), make_class("19AutomobileDataChunk"), make_class("N7GTPilot13DriverControlE"),
         make_class("N7GTPilot14CarDriverIdiotE"), make_class("N7GTPilot14CarDriverHumanE"), make_class("N8AIDriver8AIDriverE"), make_class("N8GTRender5ModelE"), make_class("N6GTRace14RaceNetworkDmeE"), make_class("9Organizer")};
    g_org = G.org = object(0x8000, C.org);
    is("a part of another feature", gt5_rewind_part("test", sizeof(PartT), part_save, part_load), 1);
    new_session();
    g_loaded();
    is("found", gt5_rewind_found(), 1);
    if (argc > 1) {                                      // the game's own test (GT5_REWIND_TEST), and whether it finds what is missing
        env("GT5_REWIND_TEST", "1");
        if (!strcmp(argv[1], "missing")) env("GT5_REWIND_SKIP", "Cars+80+4,N8AIDriver");
        g_hands = 1;
        for (int i = 0; i < 5000; i++) beat();
        is("compared", st.compared >= 5, 1);
        is("differs", st.differed, strcmp(argv[1], "missing") ? 0 : st.compared);
        is("held by itself", st.back_n >= 1, 1);
    } else play();
    is("too late for a part", gt5_rewind_part("late", 4, part_save, part_load), 0);
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
