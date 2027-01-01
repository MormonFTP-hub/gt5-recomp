// test_rewind.cpp - src/gt5_rewind_core.h and gt5_rewind_heap.h without the game: a made-up race on a made-up heap (laid out like
// the game's own) is kept, wound back and driven on, and every word is compared with whole copies taken beside it.
// Build: clang++ -std=c++17 -O2 -I../src test_rewind.cpp; prints "0 wrong", then what it costs.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include "gt5_rewind_core.h"
#include "gt5_rewind_heap.h"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <werapi.h>
#endif
using namespace gt5rw;

static int wrong;
static void is(const char* what, long long got, long long want)
{
    if (got == want) return;
    if (++wrong <= 40) printf("WRONG %s: %lld, not %lld\n", what, got, want);
}

// ---- the guest's memory, big endian: a program at 0x10000, a heap at 0x60000000, where the port has it ------------------------------------------------
static std::vector<uint8_t> img(0x40000), heap_mem(24u << 20);
constexpr uint32_t IMG = 0x10000, HEAP = 0x60000000;
struct Mem {
    static uint8_t* at(uint32_t ea, uint32_t n)
    {
        if (ea >= IMG && (uint64_t)ea + n <= IMG + img.size()) return img.data() + (ea - IMG);
        if (ea >= HEAP && (uint64_t)ea + n <= HEAP + heap_mem.size()) return heap_mem.data() + (ea - HEAP);
        return nullptr;
    }
    bool ok(uint32_t ea, uint32_t n) const { return at(ea, n) != nullptr; }
    uint32_t rd32(uint32_t ea) const { const uint8_t* p = at(ea, 4); return p ? (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3] : 0; }
    uint32_t rd16(uint32_t ea) const { const uint8_t* p = at(ea, 2); return p ? (uint32_t)p[0] << 8 | p[1] : 0; }
    uint32_t rd8(uint32_t ea) const { const uint8_t* p = at(ea, 1); return p ? *p : 0; }
};
static const Mem mem;
#include "test_rewind_heap.h"

static const uint8_t* live(const Block& b) { return Mem::at(b.ea, b.bytes); }
static void write_to(const Block& b, uint32_t off, const void* p, uint32_t n) { memcpy(Mem::at(b.ea + off, n), p, n); }
static double us_since(std::chrono::steady_clock::time_point t) { return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t).count(); }

// ---- 1. the ring against whole copies --------------------------------------------------------------------------------------------
static void ring_random(uint32_t seed, size_t room, uint32_t max_n)
{
    std::mt19937 rng(seed);
    Ring r;
    r.start(room, max_n, { HEAP, HEAP + (24u << 20), IMG, IMG + 0x40000 });
    std::vector<std::pair<uint32_t, uint32_t>> area = { { HEAP + 0x600000, 5000 }, { HEAP + 0x602000, 12 }, { HEAP + 0x604000, 256 }, { HEAP + 0x606000, 260 }, { HEAP + 0x610000, 70000 } };
    for (const auto& a : area) { r.add(a.first, a.second); for (uint32_t o = 0; o < a.second; o += 4) wr32(a.first + o, 0xF0000001u); }
    std::map<uint32_t, std::vector<uint8_t>> whole;
    const auto copy = [&] { std::vector<uint8_t> v; for (const auto& a : area) v.insert(v.end(), Mem::at(a.first, a.second), Mem::at(a.first, a.second) + a.second); return v; };
    uint32_t tick = 0;
    for (int round = 0; round < 3000; round++) {
        const int what = (int)(rng() % 100);
        if (what < 80) {
            const int n = (int)(rng() % 10) == 0 ? 0 : (int)(rng() % 400);
            for (int i = 0; i < n; i++) { const auto& a = area[rng() % area.size()]; wr32(a.first + 4 * (rng() % (a.second / 4)), rng() | 0xC0000000u); }
            r.take(++tick, live);
            whole[tick] = copy();
        } else {
            const int n = 1 + (int)(rng() % 30);
            for (int i = 0; i < n && r.back(); i++) {}
            whole.erase(whole.upper_bound(r.tick()), whole.end());
            tick = r.tick();
            if (rng() & 1) for (int i = 0; i < 50; i++) { const auto& a = area[rng() % area.size()]; wr32(a.first + 4 * (rng() % (a.second / 4)), rng() | 0xC0000000u); }
            if (!r.have()) continue;
            r.put(live, write_to);
            is("ring: the state it stands at", copy() == whole[tick], 1);
        }
        is("ring: not more states than asked", r.steps_back() <= max_n, 1);
        is("ring: not more memory than asked", r.bytes_used() <= room, 1);
    }
    // all the way, every state
    uint32_t n = 0;
    do {
        r.put(live, write_to);
        is("ring: every state on the way back", copy() == whole[r.tick()], 1);
        n++;
    } while (r.back());
    is("ring: none left", r.steps_back(), 0);
    if (room > 1000000 && !n) is("ring: went back at all", 0, 1);
}

// A ring of a few words and states of none to four: every way two of them can touch comes up.
static void ring_small(uint32_t seed)
{
    std::mt19937 rng(seed);
    const uint32_t A = HEAP + 0x700000;
    const size_t room = 4 * (20 + rng() % 60);
    for (int round = 0; round < 400; round++) {
        Ring r;
        r.start(room, 1000, {});
        r.add(A, 256);
        std::vector<std::vector<uint8_t>> whole;
        const int n = 5 + (int)(rng() % 60);
        for (int i = 0; i < n; i++) {
            for (uint32_t k = rng() % 5; k; k--) wr32(A + 4 * (rng() % 64), rng());
            r.take((uint32_t)i, live);
            whole.emplace_back(Mem::at(A, 256), Mem::at(A, 256) + 256);
            if (rng() % 8 == 0 && r.back()) { r.put(live, write_to); whole.pop_back(); i--; }
        }
        do is("a small ring: every state on the way back", !memcmp(r.kept(r.blocks()[0]), whole[r.tick()].data(), 256), 1); while (r.back());
    }
}

static void ring_words()
{
    Ring r;
    const uint32_t A = HEAP + 0x700000, B = HEAP + 0x701000, AWAY = HEAP + 0x710000;
    r.start(1 << 20, 100, { HEAP, HEAP + (24u << 20), IMG, IMG + 0x40000 });
    memset(Mem::at(A, 8192), 0, 8192);
    r.add(A, 256); r.add(B, 256);
    is("find", r.find(A + 255), 0); is("find the other", r.find(B), 1); is("find: behind it", r.find(A + 256), -1); is("find: before", r.find(A - 4), -1);
    r.never(A + 8, 24);
    wr32(A + 8, 1); wr32(A + 32, 11); wr32(A + 40, B + 16); wr32(A + 44, AWAY); wr32(A + 48, 0); wr32(A + 52, IMG + 0x100); wr32(A + 56, AWAY); wr32(A + 60, 77);
    wr32(A + 72, B); wr32(A + 76, B + 256); wr32(A + 80, B + 256); wr32(A + 84, AWAY + 256);
    r.take(1, live);
    wr32(A + 76, B + 252); wr32(A + 80, AWAY + 8); wr32(A + 84, AWAY);
    wr32(A + 8, 2); wr32(A + 32, 12); wr32(A + 40, B + 32); wr32(A + 44, AWAY + 64); wr32(A + 48, AWAY); wr32(A + 52, AWAY); wr32(A + 56, 0); wr32(A + 60, AWAY);
    r.take(2, live);
    // between two steps another thread writes A + 64
    r.idle_begin(live);
    wr32(A + 64, 5);
    is("another thread's words", r.idle_end(live, [](const Block&, uint32_t, int) {}), 1);
    wr32(A + 64, 6);
    is("back", r.back(), 1); is("the oldest", r.back(), 0);
    const PutStats st = r.put(live, write_to);
    is("a lock's word stays", mem.rd32(A + 8), 2); is("a number", mem.rd32(A + 32), 11); is("a pointer into the blocks", mem.rd32(A + 40), B + 16);
    is("a pointer elsewhere stays today's", mem.rd32(A + 44), AWAY + 64); is("nothing", mem.rd32(A + 48), 0); is("a pointer into the program", mem.rd32(A + 52), IMG + 0x100);
    is("one that has gone since", mem.rd32(A + 56), 0); is("a number that looks like one now", mem.rd32(A + 60), 77);
    is("another thread's word", mem.rd32(A + 64), 6); is("kept back", st.kept, 3);
    is("the end of a full list", mem.rd32(A + 76), B + 256); is("and of its room", mem.rd32(A + 80), B + 256); is("the end of another's stays today's", mem.rd32(A + 84), AWAY);
    // a block ends, a new one comes
    r.clear();
    r.add(A, 256); const int nb = r.add(B, 256);
    r.take(1, live); wr32(A + 32, 13); wr32(B + 32, 13); r.take(2, live);
    r.add(AWAY, 128); wr32(AWAY, 5); r.take(3, live); wr32(AWAY, 6); wr32(A + 32, 14); wr32(B + 32, 14); r.take(4, live);
    bool ended = false;
    const auto live2 = [&](const Block& b) -> const uint8_t* { return ended && b.ea == B ? nullptr : live(b); };
    while (r.back()) {}
    ended = true;
    r.put(live2, write_to);
    is("before the end of the other", mem.rd32(A + 32), 11); is("one that ended isn't touched", mem.rd32(B + 32), 14); is("it is gone", r.blocks()[(size_t)nb].gone, 1);
    is("a new one stays as it came", mem.rd32(AWAY), 5);
    // parts of other features ride along
    uint32_t part[4] = { 1, 2, 3, 4 }, got[4] = {};
    Ring q;
    q.start(1 << 16, 50, {});
    q.add(0, sizeof part, 0);
    const auto plive = [&](const Block&) { return (const uint8_t*)part; };
    q.take(1, plive); part[2] = 30; q.take(2, plive); part[2] = 40; part[3] = 50; q.take(3, plive);
    q.back(); q.back();
    q.put(plive, [&](const Block& b, uint32_t, const void* p, uint32_t n) { is("a part comes whole", n, sizeof part); is("which", b.part, 0); memcpy(got, p, n); });
    is("a part as it was", got[2], 3); is("and its other word", got[3], 4);
    // no room at all
    Ring z; z.start(16, 5, {}); z.add(A, 256); z.take(1, live); for (int i = 0; i < 20; i++) wr32(A + 4u * (uint32_t)i, 1000u + (uint32_t)i); z.take(2, live);
    is("too big for the ring: nothing to go back to", z.back(), 0); is("but it stands at today", z.tick(), 2);
}

// ---- 2. the heap and the walk ------------------------------------------------------------------------------------------------------
static void heap_and_walk(FakeHeap& fh)
{
    Heap<Mem> h{ mem, FakeHeap::MGR, 0 };
    h.sizes = Heap<Mem>::find_sizes(mem, IMG, IMG + 0x40000);
    is("the table of sizes", h.sizes, FakeHeap::SIZES);
    std::mt19937 rng(5);
    std::vector<std::pair<uint32_t, uint32_t>> got;
    for (int i = 0; i < 3000; i++) { const uint32_t n = rng() % 60 ? 4 + rng() % 900 : 9000 + rng() % 20000; got.push_back({ fh.alloc(n), n }); }
    for (const auto& g : got) {
        const Piece a = h.piece(g.first), b = h.piece(g.first + g.second - 1);
        is("piece: an object begins at most 12 bytes in", g.first - a.ea <= 12, 1); is("piece: from its last byte", b.ea, a.ea); is("piece: large enough", a.bytes >= g.second, 1); is("piece: in use", a.live, 1);
    }
    for (size_t i = 0; i < got.size(); i += 3) fh.free(got[i].first);
    for (size_t i = 0; i < got.size(); i++) is("piece: freed or not", h.piece(got[i].first).live && h.piece(got[i].first).bytes, i % 3 != 0);
    is("piece: outside", h.piece(HEAP - 4).bytes, 0); is("piece: the program", h.piece(IMG + 0x100).bytes, 0); is("piece: beyond", h.piece(HEAP + (23u << 20)).bytes, 0);

    static const Rule rules[] = { { "N3Car", 2 }, { "N3Car5Model", -1 }, { "17Conductor", 1 } };
    const uint32_t vCar = make_class("N3Car4BodyE"), vModel = make_class("N6Render5ModelE"), vCond = make_class("17Conductor"), vOrg = make_class("N3Car9OrganizerE");
    const uint32_t R = fh.alloc(0x800), car = fh.alloc(0x100), model = fh.alloc(0x200), nameless = fh.alloc(0x40), deep = fh.alloc(0x40), deeper = fh.alloc(0x40), cond = fh.alloc(0x100), org = fh.alloc(0x100),
                   big = fh.alloc(200000), chunks = fh.alloc(32 * 0x2590 + 16), loop = fh.alloc(0x40), dead = fh.alloc(0x40);
    for (const uint32_t e : { R, car, model, nameless, deep, deeper, cond, org, loop }) for (uint32_t o = 0; o < 0x40; o += 4) wr32(e + o, 0);
    for (uint32_t o = 0; o < 0x800; o += 4) wr32(R + o, 0);
    wr32(car, vCar); wr32(model, vModel); wr32(cond, vCond); wr32(org, vOrg); wr32(chunks, 0); wr32(chunks + 4, 0); wr32(chunks + 8, 0); wr32(chunks + 12, 32); wr32(chunks + 16, vCar);
    wr32(R + 0x10, car); wr32(R + 0x14, model); wr32(R + 0x18, nameless); wr32(R + 0x1C, cond); wr32(R + 0x20, org); wr32(R + 0x24, big); wr32(R + 0x28, model + 0x20); wr32(R + 0x2C, dead);
    wr32(R + 0x700, car + 0x20);                   // twice
    wr32(nameless + 4, deep); wr32(deep + 4, deeper); wr32(deeper + 4, R); wr32(cond + 4, chunks + 16); wr32(car + 8, loop); wr32(loop + 8, car); wr32(car + 12, R + 0x40);
    fh.free(dead);
    Walk<Mem> w{ h, rules, 3, IMG, IMG + 0x40000 };
    w.never.push_back(h.piece(org).ea);
    w.enter(R, 2, -1, 0, "R");
    w.run();
    is("walk: the race", w.at(h.piece(R).ea) >= 0, 1); is("walk: a car", w.at(h.piece(car).ea) >= 0, 1); is("walk: a model is not entered", w.at(h.piece(model).ea), -1); is("walk: one without a name", w.at(h.piece(nameless).ea) >= 0, 1);
    is("walk: one step on", w.at(h.piece(deep).ea) >= 0, 1); is("walk: not further", w.at(h.piece(deeper).ea), -1); is("walk: never the Organizer", w.at(h.piece(org).ea), -1); is("walk: a big one without a name", w.at(h.piece(big).ea), -1);
    is("walk: the cars' motion, big, has a name", w.at(h.piece(chunks).ea) >= 0, 1); is("walk: behind a car", w.at(h.piece(loop).ea) >= 0, 1); is("walk: a freed one", w.at(h.piece(dead).ea), -1); is("walk: how many", (long long)w.list.size(), 7);
    is("walk: the path", w.path(w.at(h.piece(chunks).ea)) == "R+1C+4", 1); is("walk: refused by name", (long long)w.refused.size(), 1);
    Walk<Mem> v{ h, rules, 3, IMG, IMG + 0x40000 };
    v.never.push_back(h.piece(org).ea); v.skip = { "R+18", "Conductor" };
    v.enter(R, 2, -1, 0, "R");
    v.run();
    is("skipped by path", v.at(h.piece(nameless).ea), -1); is("skipped by name", v.at(h.piece(cond).ea), -1); is("the rest stays", v.at(h.piece(car).ea) >= 0, 1);
}

// ---- 3. a race: goes back and is driven again, the same as the first time ------------------------------------------------------------
struct Race {
    static constexpr int CARS = 16;
    uint32_t car[CARS], ai[CARS], clock;
    uint32_t noise[CARS];
};
static void step(Race& w, const float* steer)      // uses nothing but its memory and the player's hands
{
    wr32(w.clock, mem.rd32(w.clock) + 1);
    for (int i = 0; i < Race::CARS; i++) {
        const uint32_t c = w.car[i];
        float h = rdf(c + 0x20), v = rdf(c + 0x24), x = rdf(c + 0x10), z = rdf(c + 0x18);
        const uint32_t seed = mem.rd32(w.ai[i] + 4) * 1664525u + 1013904223u;
        wr32(w.ai[i] + 4, seed);
        h += i ? (float)(int)(seed >> 24) * 1e-4f - 0.0127f : *steer;
        v += (60.0f - v) * 0.004f;
        x += v * h / 60; z += v / 60;
        wrf(c + 0x20, h); wrf(c + 0x24, v); wrf(c + 0x10, x); wrf(c + 0x18, z);
        for (uint32_t o = 0x100; o < 0x100 + 4 * 650; o += 4) wrf(c + o, rdf(c + o) * 0.99f + h * (float)o * 0.001f + v);   // suspension, tyres, engine
        for (uint32_t o = 0x10; o < 0x10 + 4 * 90; o += 4) wrf(w.ai[i] + o, rdf(w.ai[i] + o) * 0.9f + x);
    }
}
static void race(bool numbers)
{
    FakeHeap fh2;
    Race w;
    Ring r;
    const uint32_t chunks = fh2.alloc(Race::CARS * 0x2590), R = fh2.alloc(0xB80), entries = fh2.alloc(0xA610), objs = fh2.alloc(Race::CARS * 0x5F0);
    w.clock = R + 0x1E0;
    for (int i = 0; i < Race::CARS; i++) { w.car[i] = chunks + (uint32_t)i * 0x2590; w.ai[i] = fh2.alloc(0x1A00); wr32(w.ai[i] + 4, 77u * (uint32_t)i + 1); wrf(w.car[i] + 0x24, 50.0f); }
    constexpr uint32_t SECONDS = 20;
    r.start(48u << 20, SECONDS * 60 / EVERY, { HEAP, HEAP + (24u << 20), IMG, IMG + 0x40000 });
    r.add(chunks, Race::CARS * 0x2590); r.add(R, 0xB80); r.add(entries, 0xA610); r.add(objs, Race::CARS * 0x5F0);
    for (int i = 0; i < Race::CARS; i++) r.add(w.ai[i], 0x1A00);
    std::map<uint32_t, float> where;               // tick -> where car 3 was
    Hand hand;
    double t_take = 0, t_put = 0, t_idle = 0, worst = 0; int n_take = 0, n_put = 0, n_idle = 0;
    bool idle = false;
    uint32_t went_to = 0, held_from = 0;
    const auto beat = [&](bool button, float steer) {
        if (idle) { const auto t = std::chrono::steady_clock::now(); is("nobody else wrote", r.idle_end(live, [](const Block&, uint32_t, int) {}), 0); t_idle += us_since(t); }
        const auto t = std::chrono::steady_clock::now();
        const Do d = hand.step(true, true, button, r.have(), r.steps_back());
        if (d == DO_TAKE) { r.take(mem.rd32(w.clock), live); const double u = us_since(t); t_take += u; n_take++; if (r.states() > 2) worst = std::max(worst, u); }
        if (d == DO_BACK) r.back();
        if (d == DO_BACK || d == DO_STAND) { r.put(live, write_to); t_put += us_since(t); n_put++; went_to = r.tick(); }
        step(w, &steer);
        const auto t2 = std::chrono::steady_clock::now();
        r.idle_begin(live); t_idle += us_since(t2); n_idle++; idle = true;
        return d;
    };
    for (int i = 0; i < 1600; i++) { where[mem.rd32(w.clock)] = rdf(w.car[3] + 0x18); beat(false, 0.001f * (float)(i % 7 - 3)); }
    const size_t used = r.bytes_used(), state = r.bytes_state();
    is("so many seconds are there", r.steps_back() >= SECONDS * 60 / EVERY - 1, 1);
    held_from = mem.rd32(w.clock);
    int n_back = 0;
    while (n_back < 240) { beat(true, 0.0f); n_back++; is("each beat a state earlier", rdf(w.car[3] + 0x18) > where[went_to], 1); }
    is("four seconds of the button are eight of the race", held_from - went_to >= 480 && held_from - went_to <= 480 + EVERY, 1);   // (the newest state is up to EVERY old)
    for (int i = 0; i < STAND; i++) { is("it stands", beat(false, 0.0f), DO_STAND); is("the clock too", mem.rd32(w.clock), went_to + 1); }
    // from here twice, with the same hands: the same race to the last bit
    std::vector<uint8_t> a, b;
    const auto all = [&] { std::vector<uint8_t> v; for (const Block& k : r.blocks()) v.insert(v.end(), live(k), live(k) + k.bytes); return v; };
    const uint32_t from = went_to;
    for (int i = 0; i < 400; i++) beat(false, 0.002f * (float)(i % 5 - 2));
    a = all();
    const uint32_t end = mem.rd32(w.clock);
    while (r.tick() > from + 2) beat(true, 0.0f);
    // the state after the standstill was kept at from + 1 (+EVERY ..): put that and drive the same hands from there
    const uint32_t start = r.tick();
    r.put(live, write_to);
    for (uint32_t i = 0; mem.rd32(w.clock) < end; i++) { const float s = 0.002f * (float)((int)((start - from - 1 + i) % 5) - 2); step(w, &s); }
    b = all();
    is("driven again with the same hands: the same race", a == b, 1);
    // to the very beginning and on
    idle = false;
    for (int i = 0; i < 3000; i++) beat(true, 0.0f);
    is("at the oldest it stands", beat(true, 0.0f), DO_STAND);
    is("not allowed any more: the past is gone", hand.step(false, true, true, r.have(), r.steps_back()), DO_FORGET);
    r.forget();
    is("and then nothing", hand.step(false, true, false, r.have(), r.steps_back()), DO_NOTHING);
    if (numbers)
        printf("%d cars: a state %.0f KB, %u states = %u s in %.1f MB; keep %.0f us (worst %.0f), put back %.0f us, the watch between two steps %.0f us\n", Race::CARS, (double)state / 1024,
               SECONDS * 60 / EVERY, SECONDS, (double)used / 1048576, t_take / n_take, worst, t_put / n_put, t_idle / n_idle);
}

// ---- 4. the button and the rules -------------------------------------------------------------------------------------------------------
static void rules()
{
    Hand h;
    is("first a state", h.step(true, true, false, false, 0), DO_TAKE);
    is("then every other step", h.step(true, true, false, true, 0), DO_NOTHING); is("again", h.step(true, true, false, true, 0), DO_TAKE);
    is("nothing to go back to: the button does nothing", h.step(true, true, true, true, 0) == DO_BACK, 0);
    is("back", h.step(true, true, true, true, 5), DO_BACK); is("the oldest", h.step(true, true, true, true, 0), DO_STAND);
    for (int i = 0; i < STAND; i++) is("let go: it stands", h.step(true, true, false, true, 0), DO_STAND);
    is("then on", h.step(true, true, false, true, 0), DO_NOTHING);
    h.step(true, true, true, true, 9); h.step(true, true, false, true, 8);
    is("pressed again while it stands", h.step(true, true, true, true, 8), DO_BACK);
    // a pause: the hands are away for a moment
    Hand p;
    p.step(true, true, false, false, 0);
    int kept = 0;
    for (int i = 0; i < GRACE; i++) { const Do d = p.step(true, false, true, true, 5); kept += d == DO_TAKE || d == DO_NOTHING; }
    is("after a pause the past stays", kept, GRACE); is("the pits or the finish: gone", p.step(true, false, false, true, 5), DO_FORGET);
    is("before the go nothing is kept", Hand().step(true, false, false, false, 0), DO_NOTHING);

    Facts f; f.on = true; f.mode = 0; f.type = 0;
    is("a single race", why_not(f) == nullptr, 1); f.mode = 4; is("a career race", why_not(f) == nullptr, 1);
    Facts g = f; g.on = false; is("switched off", why_not(g) != nullptr, 1);
    for (int m : { -1, 1, 2, 3, 5, 6, 7, 8, 9, 10 }) { g = f; g.mode = m; is("other events", why_not(g) != nullptr, 1); }
    g = f; g.type = 1; is("a time trial", why_not(g) != nullptr, 1); g = f; g.type = 2; is("drift", why_not(g) != nullptr, 1);
    g = f; g.online = true; is("online", why_not(g) != nullptr, 1); g = f; g.lan = true; is("LAN", why_not(g) != nullptr, 1);
    g = f; g.replay = true; is("a replay", why_not(g) != nullptr, 1); g = f; g.players = 2; is("two players", why_not(g) != nullptr, 1);
    g = f; g.hardcore = true; is("Hardcore", why_not(g) != nullptr, 1);
}

int main()
{
#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    WerSetFlags(WER_FAULT_REPORTING_NO_UI);
#endif
    for (uint32_t s = 1; s <= 6; s++) ring_random(s, 4u << 20, 200);
    for (uint32_t s = 7; s <= 12; s++) ring_random(s, 40000, 1000);
    for (uint32_t s = 13; s <= 16; s++) ring_random(s, 1u << 20, 7);
    for (uint32_t s = 1; s <= 40; s++) ring_small(s);
    ring_words();
    { FakeHeap fh; heap_and_walk(fh); }
    std::fill(heap_mem.begin(), heap_mem.end(), (uint8_t)0);
    race(true);
    rules();
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
