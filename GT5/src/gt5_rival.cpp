// gt5_rival.cpp - the opponents get drivers of our own (GT5_RIVAL: relaxed, normal, strong; off as delivered). Off: nothing is touched.
//
// The game's race step asks for each car, sixty times a second, who drives it and what that driver does: throttle, brake, steering. Both
// questions go through GTPilot::InputInterface (its functions 2 and 4), and for a car of the computer's the answer comes from its
// AIDriver (function 2). Here the game's driver goes on working as always, and its answer is put aside for ours (gt5_rival_driver.h).
// The car, its tyres and its engine, gears, pit stops, the start and what comes after the finish stay the game's.
//
// Ours take a car when it is under way in a race against opponents, and give it back for the pits, after the finish, when it stands
// across the road, and at once when the switch is off. Never: the player's own car (the autopilot's neither), a race nobody drives
// himself (B-Spec), online and LAN rooms, time and drift trials, gravel and snow, a replay (which shows what was recorded anyway).
//
// The road and the line come from what the game has in memory of a track ("5WNR", "ADLN"; gt5_rival_track.h). They are copied when the
// race begins and worked out on a thread of its own; until that is done the game's drivers have the cars.
//
// Which way the game's steering counts, and which end of a car is the front, is seen from the game's own drivers in the first seconds:
// without a clear answer nothing is taken over.
//
// Found by class names, so the same in every release. What lies where (Europe 1.00, both Asian ones, 2.11, 2.17 alike):
//   InputInterface +0xC DriverControl C; C + 4 + 16 i + 4 k the driver of car i, k the signed byte C + 0x204 + i; C + 0x250 the road's
//   keeper -> +0x10 -> +0 -> the road's block; AIDriver +0xC -> +4 the lines' block, +0x20 the car's physics, +0x30 its state: +0x94 it is
//   held, +0xA5 what it is about (1 racing, 2 3 4 8 the pits, 5 the finish, 6 7 waiting). The answer: +0 throttle, +4 brake, +8 the front
//   wheels' angle in radians, +0xC the handbrake, +0x14 how much of the engine counts (1: all of it).
//
//   GT5_RIVAL_LOG=1   logs\rival.txt: ten times a second every car, for the tests
// Log: [rival].
#include "gt5_rival_people.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <errno.h>
#  include <sys/uio.h>
#  include <unistd.h>
#endif

#include "ppu_context.h"
#include "gt5_career.h"
#include "gt5_find.h"
#include "gt5_rewind.h"
#include "gt5_telemetry.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*));
extern "C" PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
extern "C" size_t gt5_setting_str(const char* key, char* buf, size_t cap);
extern "C" void gt5_settings_on_change(const char* key, void (*fn)(const char*, const char*, const char*, void*), void* user);
extern "C" int rsx_replay_on(void);              // rsx_frame_rate.c: 1 a replay is on the screen, 0 no, -1 not known

struct gt5_func_entry { uint64_t addr; void (*func)(ppu_context*); const char* name; };
extern "C" const gt5_func_entry function_table[];
extern "C" const uint64_t function_table_count;

namespace {

using namespace rival;
typedef void (*Lifted)(ppu_context*);

const int kCars = GT5_RACE_FIELD_MAX;
static_assert(kCars <= kMost, "a place for every car");

uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
uint8_t rd8(uint32_t ea) { return vm_base[ea]; }
float rdf(uint32_t ea) { const uint32_t u = rd32(ea); float f; memcpy(&f, &u, 4); return f; }
void wr32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
void wrf(uint32_t ea, float f) { uint32_t u; memcpy(&u, &f, 4); wr32(ea, u); }
bool plausible(uint32_t ea) { return !(ea & 3u) && ea >= 0x00010000u && ea < 0xD0000000u; }
bool finite_in(float v, float lo, float hi) { return v >= lo && v <= hi; }      // false for a NaN
double now_s() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// That memory is there: what the game's pointers name is, but these are read before anybody knows that they are right.
bool mapped(uint32_t ea, uint32_t len)
{
    if (ea < 0x10000u || (uint64_t)ea + len > 0xD0000000ull) return false;
#ifdef _WIN32
    if (len <= 0x10000) {       // VirtualQuery walks the whole region, and the game's memory is a big one: half a millisecond each time
        for (uint64_t a = ea, end = (uint64_t)ea + len; a < end; a = (a | 4095) + 1) {
            char c; SIZE_T got = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), vm_base + a, &c, 1, &got) || got != 1) return false;
        }
        return true;
    }
    for (uint64_t a = ea, end = (uint64_t)ea + len; a < end;) {
        MEMORY_BASIC_INFORMATION m;
        if (!VirtualQuery(vm_base + a, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
        a = (uint64_t)((unsigned char*)m.BaseAddress - vm_base) + m.RegionSize;
    }
#else
    for (uint64_t a = ea, end = (uint64_t)ea + len; a < end; a = (a | 4095) + 1) {
        char c;
        struct iovec to = {&c, 1}, from = {vm_base + a, 1};
        if (process_vm_readv(getpid(), &to, 1, &from, 1, 0) == 1) continue;
        if (errno != ENOSYS && errno != EPERM) return false;      // those two: it may not be asked here
    }
#endif
    return true;
}

// ---- found at load -------------------------------------------------------------------------------------------------------------------
struct Hook { uint32_t opd = 0, code = 0; Lifted orig = nullptr; };
Hook s_who, s_in, s_ai;          // InputInterface: who drives car i, and what it does; AIDriver: the same for one of the computer's
uint32_t s_vp_human;             // CarDriverHuman's vptr
bool s_found, s_wrapped, s_lan, s_trace_on;
std::atomic<int> s_level{OFF};

void drain(ppu_context* ctx)
{
    while (g_trampoline_fn) {
        void (*tf)(void*) = g_trampoline_fn;
        g_trampoline_fn = nullptr;
        tf(ctx);
    }
}

// ---- the road, worked out beside the game --------------------------------------------------------------------------------------------
struct Key {
    uint32_t w[5] = {};
    bool operator==(const Key& o) const { return memcmp(w, o.w, sizeof w) == 0; }
};
struct Road {
    static uint32_t made;
    const uint32_t no = ++made;  // (made on the race's thread only)
    Key key;
    std::vector<uint8_t> surface, lines;
    uint32_t surface_at = 0, lines_at = 0;
    Track track;
    const char* why = "";
    double ms = 0;
    std::atomic<int> state{0};   // 0 at work, 1 ready, -1 not for us
};
uint32_t Road::made;

void work_out(std::shared_ptr<Road> r)
{
    const double t0 = now_s();
    Surface sf;
    Block b, l;
    b.p = r->surface.data(); b.size = (uint32_t)r->surface.size(); b.base = r->surface_at;
    l.p = r->lines.data(); l.size = (uint32_t)r->lines.size(); l.base = r->lines_at;
    std::vector<Piece> main;
    std::vector<std::vector<Piece>> more;
    bool ok = false;
    if (!sf.read(b)) r->why = "the road doesn't read";
    else if (!read_line(l, 6, true, &main)) r->why = "the line doesn't read";
    else {
        for (int i : {1, 2, 3, 7, 8, 9}) { more.emplace_back(); if (!read_line(l, i, true, &more.back())) more.pop_back(); }
        ok = r->track.build(main, more, sf, 0.95f);
        if (!ok) r->why = "it isn't a lap";
        else if (!r->track.usable()) { r->why = "the road beside the line isn't clear"; ok = false; }
    }
    r->surface = std::vector<uint8_t>(); r->lines = std::vector<uint8_t>();
    r->ms = (now_s() - t0) * 1000;
    if (ok) fprintf(stderr, "[rival] the road: %.0f m, %d bends, worked out in %.0f ms\n", r->track.len, (int)r->track.bends.size(), r->ms);
    else fprintf(stderr, "[rival] not on this track: %s. The game's own drivers\n", r->why);
    r->state.store(ok ? 1 : -1, std::memory_order_release);
}

// ---- the race: all of it on the thread of the game's race step -----------------------------------------------------------------------
struct Seat {                    // car i of the race step
    uint32_t ai = 0;             // its AIDriver
    int who = -1;                // 0 a controller, 1 the computer, 2 something else
    bool human = false;          // its driver is the player's kind
    uint32_t record = 0;         // the driver's record: name and numbers
    int car = -1;                // which entry of the race
    uint32_t asked = 0;          // the driver whose record was looked for
    uint8_t tries = 0;
};
struct Wheel {                   // how the game steers a car, against how it turns
    double agree = 0, all = 0;
};
struct Ride {                    // an entry of the race
    uint32_t phys = 0;
    float x = 0, y = 0, hx = 1, hy = 0;
    bool seen = false;
    float share = 0;             // how much of its inputs is ours, eased
    bool want = false;
    float back = 0;              // seconds it stays the game's
    double way = 0;              // metres since the first line, for the laps
    float s = 0; bool on_way = false;
    int seat = -1;
    CarOut out;                  // our driver's last answer, for the moment in which it gives the car back
};

Seat s_seat[kCars];
Ride s_car[kCars];
CarNow s_now[kCars];
CarOut s_out[kCars];
Person s_people[kCars];
Field s_field;
Gt5RaceField s_race;
std::shared_ptr<Road> s_road, s_last;
int s_last_i = 1 << 30, s_cur = -1;
uint32_t s_ctrl, s_told_road, s_told_lines;
bool s_begun, s_taken_ever;
double s_run, s_still, s_tick_at;
bool s_gap;                      // no step for three seconds: is it still the same race?
unsigned s_races;
const char* s_said = "";
Wheel s_wheel;
int s_sign;                      // which way the game's steering counts against ours; 0 not known. It stays for the whole game
double s_front_sum;              // the long axis of a car against where it goes
int s_front;
float s_step = 1.0f / 60;
double s_moved, s_should;        // metres driven against the speed, for the step's length
FILE* s_trace;
float s_boost_lo = 1, s_boost_hi = 1;   // what the game's own driver would have had of the engine
bool s_loose;                    // the ground gives way more than tarmac does

void say_once(const char* what)
{
    if (s_said == what) return;
    s_said = what;
    if (*what) fprintf(stderr, "[rival] %s\n", what);
}

uint32_t driver_of(int i)        // the game's driver of car i
{
    if (i < 0 || i >= kCars) return 0;
    const int k = (int8_t)rd8(s_ctrl + 0x204u + (uint32_t)i);
    if (k < 0 || k > 3) return 0;
    const uint32_t d = rd32(s_ctrl + 4 + 16u * (uint32_t)i + 4u * (uint32_t)k);
    return plausible(d) ? d : 0;
}
// The driver's record hangs on the driver at +0x24 (1.00) or +0x2C (2.xx): +8 its kind in the top four bits (1 = the computer's),
// +0xC the name, +0x5F brakes, +0x60 corners in percent, +0x66 the skill in all, one more.
uint32_t record_of(uint32_t driver)
{
    for (uint32_t o : {0x24u, 0x2Cu, 0x28u}) {
        const uint32_t r = rd32(driver + o);
        if (!plausible(r) || !mapped(r, 0x80) || rd8(r + 8) >> 4 != 1) continue;
        int n = 0;
        while (n < 40 && rd8(r + 0xC + n) >= 32) n++;
        if (n >= 2 && n < 40 && rd8(r + 0xC + n) == 0 && rd8(r + 0x5F) <= 200 && rd8(r + 0x60) <= 200) return r;
    }
    return 0;
}

void report()
{
    if (!s_begun || !s_taken_ever) return;
    const Counts& c = s_field.did;
    float grip = 0; int n = 0;
    for (int i = 0; i < s_race.cars; i++) if (s_now[i].ours) { grip += s_field.d[i].grip[1]; n++; }
    fprintf(stderr, "[rival] %.0f s driven: %d tries to pass, %d done, %d given up, %d doors shut, %d errors, %d let by, %d knocks, grip %.1f m/s2; the game's engine share %.2f..%.2f, ours 1\n",
            s_field.time, c.tries, c.passes, c.given_up, c.defends, c.errors, c.way, c.touches, n ? grip / n : 0.0f, s_boost_lo, s_boost_hi);
}

void forget(bool all)
{
    report();
    s_begun = s_taken_ever = s_loose = false;
    s_boost_lo = s_boost_hi = 1;
    s_run = s_still = 0;
    for (Ride& c : s_car) c = Ride();
    if (all) { s_road.reset(); s_told_road = s_told_lines = 0; }
}

// The game's blocks of the road and of the lines are copied; the rest happens beside the game.
void look_for_road()
{
    const uint32_t keeper = rd32(s_ctrl + 0x250);
    const uint32_t h = plausible(keeper) ? rd32(keeper + 0x10) : 0, road = plausible(h) ? rd32(h) : 0;
    uint32_t lines = 0;
    static uint32_t s_held, s_held_lines;                    // what the drivers held when their lines were looked for, and what came of it
    for (int i = 0; i < kCars && !lines; i++) {
        if (!s_seat[i].ai) continue;
        const uint32_t e = rd32(s_seat[i].ai + 0xC), held = plausible(e) ? rd32(e + 4) : 0;
        if (!held) continue;
        if (held == s_held && s_held_lines == s_told_lines && s_road) { lines = s_held_lines; break; }
        lines = lines_block(held, [](uint32_t a) { return mapped(a, 4) ? rd32(a) : 0u; });
        if (!plausible(lines)) lines = 0;
        s_held = held; s_held_lines = lines;
    }
    if (!plausible(road) || !lines) return;
    if (road == s_told_road && lines == s_told_lines && s_road) {
        // a Course Maker road can be built anew where the old one was
        const Key& k = s_road->key;
        static uint32_t turn;
        if (++turn % 32 || s_road->state.load(std::memory_order_acquire) == -1 || !mapped(road, 0x100) || (rd32(road + 8) == k.w[0] && rd32(road + 0x14) == k.w[1] && rd32(road + 0x7C) == k.w[2] && rd32(road + 0x84) == k.w[3])) return;
        fprintf(stderr, "[rival] the road is another one now\n");
        s_begun = false;                                 // its lines may lie elsewhere too: looked for again at the next step
        s_held = 0; s_told_road = s_told_lines = 0;
        return;
    }
    s_told_road = road; s_told_lines = lines;
    auto refuse = [&](const char* why) {
        s_road = std::make_shared<Road>();
        s_road->state = -1;
        say_once(why);
    };
    if (!mapped(road, 0x100) || rd32(road) != 0x35574E52u) return refuse("the road isn't where it should be: the game's own drivers");
    const uint32_t size = rd32(road + 8);
    if (size < 0x100 || size > 64u << 20 || !mapped(road, size)) return refuse("the road's block is no block: the game's own drivers");
    static uint32_t most;        // as far as the lines may be looked at
    most = 0;
    for (uint32_t k = 1u << 16; k <= 8u << 20 && mapped(lines, k); k <<= 1) most = k;
    static uint32_t from;
    from = lines;
    const uint32_t ls = most ? lines_size(lines, [](uint32_t a) { return a >= from && a - from < most - 4 ? rd32(a) : 0u; }) : 0;
    if (!ls || ls > most) return refuse("the drivers' lines aren't where they should be: the game's own drivers");
    Key k;
    k.w[0] = size; k.w[1] = rd32(road + 0x14); k.w[2] = rd32(road + 0x7C); k.w[3] = rd32(road + 0x84); k.w[4] = ls;
    if (s_last && s_last->key == k && s_last->state.load(std::memory_order_acquire) >= 0) { s_road = s_last; return; }
    auto r = std::make_shared<Road>();
    r->key = k;
    r->surface_at = road; r->lines_at = lines;
    r->surface.assign(vm_base + road, vm_base + road + size);
    r->lines.assign(vm_base + lines, vm_base + lines + ls);
    s_road = s_last = r;
    std::thread(work_out, r).detach();
}

void begin()
{
    const int n = s_race.cars, level = s_level.load(std::memory_order_relaxed);
    float grip[kCars];
    career::Mark mark;
    const bool ladder = career::unpack(s_race.times[0], s_race.times[1], &mark) && mark.kind == career::RIVALS;
    int ours = 0;
    std::string who;
    for (int c = 0; c < n; c++) {
        const Seat* q = s_car[c].seat >= 0 ? &s_seat[s_car[c].seat] : nullptr;
        char name[41] = "";
        Person p = person_of(hash_of("driver", 77u + 131u * (uint32_t)c + s_race.course));
        if (q && q->record) {
            for (int i = 0; i < 40; i++) if (!(name[i] = (char)rd8(q->record + 0xC + i))) break;
            name[40] = 0;
            p = person_of(hash_of(name));
        }
        if (ladder && q && q->who == 1 && !q->human) p = ladder_person(mark.step);
        if (q && q->record) p.skill = skill_of(rd8(q->record + 0x66) - 1, rd8(q->record + 0x5F), rd8(q->record + 0x60));
        bend_to(&p, level);
        s_people[c] = p;
        grip[c] = 0;
        if (q && q->who == 1 && !q->human) {
            if (ours++ < 3) { char b[96]; snprintf(b, sizeof b, "%s%s (pace %.2f, brave %.2f, attack %.2f, skill %.2f)", who.empty() ? "" : ", ", name[0] ? name : "?", p.pace, p.brave, p.attack, p.skill); who += b; }
        }
        s_car[c].way = 0; s_car[c].on_way = false;
    }
    s_field.begin(&s_road->track, n, s_people, grip, hash_of("race", s_race.course * 97u + ++s_races));
    s_field.tune = tune_of(level);
    s_begun = true;
    s_run = 0;
    fprintf(stderr, "[rival] %d cars, %d for our drivers%s: %s%s\n", n, ours, ladder ? ", a rival's race" : "", who.c_str(), ours > 3 ? " ..." : "");
}

// Laps from the road itself: the game counts them at the finish line, which isn't where the road's metres begin.
void count_ways()
{
    const Track& t = s_road->track;
    int first = -1;
    for (int c = 0; c < s_race.cars && first < 0; c++) if (s_car[c].on_way) first = c;
    for (int c = 0; c < s_race.cars; c++) {
        Ride& a = s_car[c];
        const Driver& d = s_field.d[c];
        if (!d.placed) continue;
        if (a.on_way) a.way += t.ahead(a.s, d.s);
        else {
            a.way = first >= 0 ? s_car[first].way + t.ahead(s_car[first].s, d.s) : (double)t.len + d.s;
            a.on_way = true;
            if (first < 0) first = c;
        }
        a.s = d.s;
        s_now[c].laps = (int)floor((a.way + 0.5) / t.len);
        if (fabs(a.way - s_now[c].laps * (double)t.len - d.s) > 5) s_now[c].laps = (int)floor((a.way - d.s) / t.len + 0.5);
    }
}

// What every car does now, out of its physics block: +0x10 the place (x, y, height), +0x1C its three axes, +0x7CC the speed.
void gather()
{
    const int n = s_race.cars;
    int jumped = 0, there = 0;
    float fastest = 0;
    for (int c = 0; c < n; c++) {
        Ride& a = s_car[c];
        CarNow& o = s_now[c];
        const uint32_t p = s_race.car[c].phys;
        const bool ours = o.ours;
        const int laps = o.laps;
        o = CarNow();
        o.laps = laps;
        if (a.phys != p) { const int seat = a.seat; a = Ride(); a.phys = p; a.seat = seat; }
        if (!p || s_race.car[c].ghost) continue;
        const float x = rdf(p + 0x10), y = rdf(p + 0x14), fx = rdf(p + 0x1C), fy = rdf(p + 0x20), up = rdf(p + 0x1C + 0x20);
        const float vx = rdf(p + 0x7CC), vy = rdf(p + 0x7D0), fl = hypotf(fx, fy);
        if (!finite_in(x, -1e5f, 1e5f) || !finite_in(y, -1e5f, 1e5f) || !finite_in(vx, -200, 200) || !finite_in(vy, -200, 200) || !finite_in(fl, 0.5f, 1.05f)) continue;
        there++;
        const float v = hypotf(vx, vy), along = (vx * fx + vy * fy) / fl;
        if (!s_front && v > 5) {
            s_front_sum += along > 0 ? 1 : -1;
            if (fabs(s_front_sum) > 240) s_front = s_front_sum > 0 ? 1 : -1;
        }
        const float f = (s_front ? (float)s_front : along < 0 ? -1.0f : 1.0f) / fl;
        o.on = up > 0.3f || up < -0.3f;                      // its own height axis: on its wheels, whichever way that counts
        o.x = x; o.y = y; o.hx = fx * f; o.hy = fy * f; o.vx = vx; o.vy = vy;
        if (a.seen) {
            const float moved = hypotf(x - a.x, y - a.y);
            if (moved > 8 + v * 0.1f) jumped++;
            else {
                o.yaw = clampf(wrap_angle(atan2f(o.hy, o.hx) - atan2f(a.hy, a.hx)) / s_step, -6, 6);
                if (v > 10) { s_moved += moved; s_should += v / 60; }
            }
        }
        a.x = x; a.y = y; a.hx = o.hx; a.hy = o.hy; a.seen = true;
        fastest = std::max(fastest, v);
        // the car's size from its wheelbase (the spec's +0x18, 1.00; elsewhere the usual one stands)
        const Seat* q = a.seat >= 0 ? &s_seat[a.seat] : nullptr;
        const uint32_t spec = q && q->ai ? rd32(q->ai + 0x1C) : 0;
        const float base = plausible(spec) ? rdf(spec + 0x18) : 0;
        if (finite_in(base, 0.9f, 4.2f)) { o.base = base; o.len = base * 1.3f + 1.05f; o.wid = std::min(1.85f, 0.9f + base * 0.36f); }
        // the wheels: how fast the road passes them and how fast they turn
        float spin = 0, lock = 0, mid = 0, tyre[4], road[4];
        bool ok = true;
        for (int w = 0; w < 4; w++) {
            road[w] = fabsf(rdf(p + 0xD4 + 0x14Cu * (uint32_t)w)); tyre[w] = fabsf(rdf(p + 0xD8 + 0x14Cu * (uint32_t)w));
            ok = ok && finite_in(road[w], 0, 150) && finite_in(tyre[w], 0, 500);
            mid += 0.25f * road[w];
        }
        if (ok && fabsf(mid - v) < 2 + 0.15f * v)
            for (int w = 0; w < 4; w++) {
                const float by = (tyre[w] - road[w]) / std::max(road[w], 8.0f);
                spin = std::max(spin, by); lock = std::max(lock, -by);
            }
        o.spin = std::min(spin, 3.0f); o.lock = std::min(lock, 1.0f);
        if (rd8(p + 0x650)) {                                 // this race wears tyres
            float left = 1;
            for (int w = 0; w < 4; w++) { const float t = rdf(p + 0x70 + 0xF4 + 0x14Cu * (uint32_t)w); if (finite_in(t, 0, 1)) left = std::min(left, 1 - t); }
            o.wear = clampf(1 - left, 0, 1);
        }
        o.player = q && q->human;
        o.ours = ours;
    }
    if (s_should > 200) {                                     // the step's length: a sixtieth of a second unless the cars say otherwise
        const float q = (float)(s_moved / s_should);
        const float was = s_step;
        s_step = q > 0.85f && q < 1.15f ? 1.0f / 60 : clampf(q / 60, 0.002f, 0.05f);
        if (s_step != was) fprintf(stderr, "[rival] a step is %.2f ms\n", s_step * 1000);
        s_moved = s_should = 0;
    }
    if (there && jumped * 2 > there) { forget(false); return; }          // put on the grid again
    if (fastest > 3) { s_run += s_step; s_still = 0; }
    else if ((s_still += s_step) > 1 && s_run > 0) forget(false);        // all of them stand: the next start
}

void trace_line()
{
    if (!s_trace_on || s_field.tick % 6) return;
    if (!s_trace && !(s_trace = fopen("logs/rival.txt", "w"))) { s_trace_on = false; return; }
    for (int c = 0; c < s_race.cars; c++) {
        const Driver& d = s_field.d[c];
        const CarNow& o = s_now[c];
        if (!d.placed) continue;
        fprintf(s_trace, "%.2f %d %.2f %.2f %.3f %.1f %.2f %d %.2f %d %d %.3f %.2f %.2f %.2f %.1f %.2f\n", s_run, c, o.x, o.y, atan2f(o.hy, o.hx), d.s, d.n, (int)d.mode, d.v, o.laps,
                o.ours ? 1 : o.player ? 2 : 0, d.steer, d.throttle, d.brake, s_car[c].share, d.grip[1], d.beside);
    }
    if (s_field.tick % 600 == 0) fflush(s_trace);
}

bool race_for_us()
{
    if (!gt5_race_field(&s_race)) { say_once(""); return false; }
    if (s_race.type != 0 || s_race.online || s_lan) { say_once("no race against the computer: the game's own drivers"); return false; }
    if (rsx_replay_on() == 1) return false;
    if (loose_ground(s_race.course)) { say_once("gravel or snow: the game's own drivers"); return false; }
    return true;
}

// After a gap in the steps: is it still the race it was? A pause is none of our drivers' business.
bool same_race()
{
    static Gt5RaceField was;                                 // cars, laps, course and the cars' places in memory
    bool same = was.cars == s_race.cars && was.laps == s_race.laps && was.course == s_race.course;
    for (int c = 0; same && c < s_race.cars; c++) same = was.car[c].phys == s_race.car[c].phys;
    if (!same) was = s_race;
    return same;
}

// Before the first car of a step is asked for.
void tick(uint32_t self)
{
    const uint32_t ctrl = rd32(self + 0xC);
    const double now = now_s();
    if (now - s_tick_at > 3.0) s_gap = true;                 // a pause, menus, another race
    s_tick_at = now;
    if (!plausible(ctrl)) { if (s_begun) forget(true); return; }
    if (ctrl != s_ctrl) { forget(true); s_ctrl = ctrl; for (Seat& q : s_seat) q = Seat(); }
    if (!race_for_us()) { if (s_begun || s_road) forget(true); return; }
    if (s_gap || !s_begun) {
        const bool same = same_race();
        if (s_gap && !same) { forget(true); for (Seat& q : s_seat) q = Seat(); }
        s_gap = false;
    }
    // which car of the race sits where, and who drives it
    bool player = false;
    int computer = 0;
    for (int c = 0; c < s_race.cars; c++) s_car[c].seat = -1;
    for (int i = 0; i < kCars; i++) {
        Seat& q = s_seat[i];
        q.car = -1;
        if (q.who < 0) continue;
        const uint32_t p = q.ai ? rd32(q.ai + 0x20) : 0;
        for (int c = 0; c < s_race.cars; c++) if (p && s_race.car[c].phys == p) { q.car = c; s_car[c].seat = i; }
        if (q.human) player = true; else if (q.car >= 0 && q.who == 1) computer++;
    }
    for (Seat& q : s_seat) {                                 // the player's own car, where no AIDriver was asked about it: the one that is left
        if (!q.human || q.who < 0 || q.car >= 0) continue;
        int left = -1, n = 0;
        for (int c = 0; c < s_race.cars; c++) if (s_car[c].seat < 0) { left = c; n++; }
        if (n == 1) { q.car = left; s_car[left].seat = (int)(&q - s_seat); }
    }
    if (!computer) return;
    if (!player) { say_once("nobody drives this race himself: the game's own drivers"); if (s_begun) forget(false); return; }
    look_for_road();
    gather();
    if (!s_road || s_road->state.load(std::memory_order_acquire) != 1 || s_loose) return;
    if (!s_begun) {
        if (s_run <= 0) return;
        begin();
    }
    int ours = 0;
    for (int c = 0; c < s_race.cars; c++) {
        Ride& a = s_car[c];
        CarNow& o = s_now[c];
        const Seat* q = a.seat >= 0 ? &s_seat[a.seat] : nullptr;
        a.back = std::max(0.0f, a.back - s_step);
        bool want = q && q->who == 1 && !q->human && o.on && s_sign && s_front && s_run > 1.5 && !s_race.car[c].finished && a.back <= 0;
        if (want) {
            const uint32_t st = rd32(q->ai + 0x30);
            const float v = hypotf(o.vx, o.vy);
            want = plausible(st) && rd8(st + 0xA5) == 1 && rd8(st + 0x94) == 0 && rd8(a.phys + 3) != 4 && (a.want || v > 8);
        }
        a.want = want;
        o.ours = want;
        ours += want;
    }
    s_field.tune = tune_of(s_level.load(std::memory_order_relaxed));
    s_field.step(s_step, s_now, s_out);
    count_ways();
    for (int c = 0; c < s_race.cars; c++) {
        Ride& a = s_car[c];
        if (a.want && !s_out[c].ours) { a.want = false; a.back = 4; s_now[c].ours = false; }         // across the road: the game turns it round
        if (s_out[c].ours) a.out = s_out[c];
        a.share = clampf(a.share + (a.want ? s_step / 0.8f : -s_step / 0.4f), 0, 1);
    }
    if (ours && !s_taken_ever) { s_taken_ever = true; fprintf(stderr, "[rival] our drivers have the cars (%d) after %.1f s\n", ours, s_run); }
    if (s_field.tick % 60 == 0 && s_field.time > 40 && ours) {       // tyres that never held: no tarmac
        float g[kCars]; int n = 0;
        for (int c = 0; c < s_race.cars; c++) if (s_now[c].ours) g[n++] = s_field.d[c].grip[0];
        if (n) std::nth_element(g, g + n / 2, g + n);
        if (n && g[n / 2] < 4.3f) { s_loose = true; fprintf(stderr, "[rival] too little grip (%.1f m/s2) for our drivers: the game's own\n", g[n / 2]); for (Ride& a : s_car) { a.want = false; } for (CarNow& o : s_now) o.ours = false; }
    }
    trace_line();
}

// ---- a rewind (gt5_rewind.h) ---------------------------------------------------------------------------------------------------------
// The drivers and what they know of each other go back with the race, step for step. Not what is known of the game itself (which way its
// steering counts, a car's front, the length of a step), nor who sits where: that is asked at every step. The road isn't copied, only
// which one it was: drivers that knew another begin anew.
struct Kept {
    uint32_t road;               // 0: they hadn't begun
    unsigned races;
    int cars;
    bool loose;
    double run, still;
    struct Car { Ride ride; int laps; bool ours; } car[kCars];
    struct Asked { int who; bool human; } seat[kCars];
    Field::Kept field;
};
static_assert(std::is_trivially_copyable<Kept>::value, "only numbers");

void keep(void* to)
{
    Kept& k = *(Kept*)to;
    memset(to, 0, sizeof k);
    if (s_level.load(std::memory_order_relaxed) == OFF && !s_begun) return;
    k.races = s_races; k.cars = std::min(s_race.cars, kCars); k.loose = s_loose; k.run = s_run; k.still = s_still;
    for (int c = 0; c < k.cars; c++) { memcpy((void*)&k.car[c].ride, &s_car[c], sizeof s_car[c]); k.car[c].laps = s_now[c].laps; k.car[c].ours = s_now[c].ours; }
    for (int i = 0; i < kCars; i++) { k.seat[i].who = s_seat[i].who; k.seat[i].human = s_seat[i].human; }
    if (!s_begun || !s_road) return;
    k.road = s_road->no;
    s_field.save(&k.field);
}

void put_back(const void* from)
{
    const Kept& k = *(const Kept*)from;
    if (!k.cars) { if (s_begun) forget(false); return; }                 // it was switched off then
    if (!s_road && s_last && s_last->no == k.road) s_road = s_last;
    s_begun = k.road && s_road && s_road->no == k.road && s_road->state.load(std::memory_order_acquire) == 1;
    if (s_begun) s_field.load(k.field, &s_road->track);
    s_races = k.races; s_loose = k.loose; s_run = k.run; s_still = k.still;
    for (int c = 0; c < k.cars; c++) { memcpy((void*)&s_car[c], &k.car[c].ride, sizeof s_car[c]); s_now[c].laps = k.car[c].laps; s_now[c].ours = k.car[c].ours; }
    for (int i = 0; i < kCars; i++) { s_seat[i].who = k.seat[i].who; s_seat[i].human = k.seat[i].human; }
}

// ---- the three functions -------------------------------------------------------------------------------------------------------------
void who_hook(ppu_context* ctx)                  // r3 InputInterface, r4 car: 0 a controller, 1 the computer, 2 something else
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const int i = (int32_t)ctx->gpr[4];
    const bool on = s_level.load(std::memory_order_relaxed) != OFF && plausible(self);
    if (on && i >= 0 && i < kCars) {
        if (i <= s_last_i) tick(self);
        s_last_i = i;
    }
    s_who.orig(ctx);
    drain(ctx);
    if (!on || i < 0 || i >= kCars || !s_ctrl) return;
    Seat& q = s_seat[i];
    q.who = (int32_t)ctx->gpr[3];
    const uint32_t d = driver_of(i);
    q.human = d && rd32(d) == s_vp_human;
    if (!s_begun && !q.human && (d != q.asked || (!q.record && ++q.tries >= 60))) {      // it asks for the memory map: not at every step
        q.asked = d;
        q.tries = 0;
        q.record = d ? record_of(d) : 0;
    }
}

void ai_hook(ppu_context* ctx)                   // r3 AIDriver, r4 the answer
{
    if (s_cur >= 0) s_seat[s_cur].ai = (uint32_t)ctx->gpr[3];
    s_ai.orig(ctx);
    drain(ctx);
}

// How the game's own steering of a car goes with how that car turns: the sum of both, for all cars it drives itself.
void watch_wheel(const Seat& q, float steer)
{
    const Ride& a = s_car[q.car];
    const CarNow& o = s_now[q.car];
    const float v = hypotf(o.vx, o.vy);
    if (!o.on || !a.seen || a.share > 0 || v < 8 || fabsf(steer) < 0.001f || fabsf(steer) > 0.6f || fabsf(o.yaw) > 2) return;
    const double q_ = (double)steer * o.yaw;
    s_wheel.agree += q_; s_wheel.all += fabs(q_);
    if (s_wheel.all > 0.05 && fabs(s_wheel.agree) > 0.7 * s_wheel.all) {
        s_sign = s_wheel.agree > 0 ? 1 : -1;
        fprintf(stderr, "[rival] the wheel counts %s here\n", s_sign > 0 ? "to the left" : "to the right");
    } else if (s_wheel.all > 20) { s_wheel = Wheel(); fprintf(stderr, "[rival] the game's steering doesn't go with how the cars turn: the game's own drivers\n"); }
}

void in_hook(ppu_context* ctx)                   // r3 InputInterface, r4 car, r5 the answer
{
    const int i = (int32_t)ctx->gpr[4];
    const uint32_t out = (uint32_t)ctx->gpr[5];
    const bool on = s_level.load(std::memory_order_relaxed) != OFF && i >= 0 && i < kCars;
    s_cur = on ? i : -1;
    s_in.orig(ctx);
    drain(ctx);
    s_cur = -1;
    if (!on || !(ctx->gpr[3] & 0xFF) || !plausible(out)) return;
    const Seat& q = s_seat[i];
    if (q.who != 1 || q.human || q.car < 0) return;
    if (!s_sign) { watch_wheel(q, rdf(out + 8)); return; }
    const float k = s_car[q.car].share;
    if (k <= 0 || !s_begun) return;
    const CarOut& o = s_car[q.car].out;
    if (!finite_in(o.throttle, -10, 10) || !finite_in(o.brake, -10, 10) || !finite_in(o.steer, -10, 10)) return;
    auto mix = [&](uint32_t at, float ours) { const float g = rdf(at); wrf(at, finite_in(g, -10, 10) ? g + (ours - g) * k : ours); };
    mix(out, o.throttle);
    mix(out + 4, o.brake);
    mix(out + 8, o.steer * s_sign);
    mix(out + 0xC, 0);
    // How much of its engine the game lets a car use, by where it drives in the race: with our drivers each has what it has.
    const float g = rdf(out + 0x14);
    if (finite_in(g, 0.2f, 3.0f)) { s_boost_lo = std::min(s_boost_lo, g); s_boost_hi = std::max(s_boost_hi, g); mix(out + 0x14, 1); }
}

void wrap()
{
    if (s_wrapped || !s_found) return;
    s_wrapped = true;
    for (Hook* h : {&s_who, &s_in, &s_ai}) wr32(h->opd, h->opd);     // the descriptor's own address stands in for the function
}

void changed(const char*, const char*, const char*, void*)
{
    char v[16];
    gt5_setting_str("GT5_RIVAL", v, sizeof v);
    const int l = !strcmp(v, "relaxed") ? RELAXED : !strcmp(v, "normal") || !strcmp(v, "1") ? NORMAL : !strcmp(v, "strong") ? STRONG : OFF;
    if (l != OFF) wrap();
    if (s_level.exchange(l) != l) fprintf(stderr, "[rival] %s\n", l == OFF ? "off: the game's own drivers" : l == RELAXED ? "relaxed" : l == NORMAL ? "normal" : "strong");
}

void loaded()
{
    const uint32_t vi = gt5_find_vtable("N7GTPilot14InputInterfaceE"), va = gt5_find_vtable("N8AIDriver8AIDriverE"), vh = gt5_find_vtable("N7GTPilot14CarDriverHumanE");
    auto take = [](Hook* h, uint32_t vt, int slot, Lifted fn) {
        h->opd = vt ? gt5_find_slot_opd(vt, slot) : 0;
        h->code = h->opd ? gt5_find_opd_code(h->opd) : 0;
        for (uint64_t k = 0; h->code && k < function_table_count && !h->orig; k++)
            if (function_table[k].addr == h->code) h->orig = function_table[k].func;
        if (h->orig) ppu_register_function(h->opd, fn);          // nothing calls it until the descriptor points here
        return h->orig != nullptr;
    };
    s_found = vh && gt5_race_field_found() && take(&s_who, vi, 2, who_hook) && take(&s_in, vi, 4, in_hook) && take(&s_ai, va, 2, ai_hook);
    s_vp_human = vh + 8;
    if (!s_found) { fprintf(stderr, "[rival] not in this version of the game (%08X %08X %08X)\n", vi, va, vh); return; }
    const char* e = getenv("GT5_LAN");
    s_lan = e && atoi(e) != 0;
    e = getenv("GT5_RIVAL_LOG");
    s_trace_on = e && atoi(e) != 0;
    gt5_rewind_part("rivals", sizeof(Kept), keep, put_back);
    gt5_settings_on_change("GT5_RIVAL", changed, nullptr);
    changed(nullptr, nullptr, nullptr, nullptr);
}

}  // namespace

extern "C" void gt5_rival_start(void) { loaded(); }      // gt5_telemetry.cpp, once it knows what it can read
extern "C" int gt5_rival_found(void) { return s_found ? 1 : 0; }
