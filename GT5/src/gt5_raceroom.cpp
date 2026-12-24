// gt5_raceroom.cpp - a race's share of the memory (23 Dec 2026).
//
// Every race, replay, time trial and licence test gets its memory by a plan: one amount for all of it, a fixed part of that for each
// car, the rest for the course and everything else, and the same again for graphics memory. With 12 cars the course's rest was
// 40 MB, of which 0.06 were free, and a car had 4.02 MB whatever it was made of. Here:
//
//   - the course's rest gets 165 MB more (less when the main heap would have under 100 MB left, 45 at least), and 100 MB more of
//     graphics memory: for all models of a track at once (gt5_scenery.cpp), and for a second track beside the first. The game loads the
//     same track again when a replay ends, and here, where files are there at once, the old one still stands then;
//   - a car gets half as much again in both, for cars from mods with more or finer parts.
//
// The course takes "the largest free piece, less what else is needed" for the parts it loads while driving, in both memories: more
// room would only have been filled. So it is told of what is good for it, and the rest stays free. For models that is what all of the
// track's take, as long as a second track finds the same beside it; at least what the game's own plan would have left. For textures, whose
// need isn't known, it is the plan's own. When a second track asks while the first still stands, it gets as much as the first one did.
//
// It needs the larger memories (gt5_memroom.cpp); without them the plan stays the game's own.
//
//   GT5_RACE_ROOM=0   the game's own plan
//
// The hooks are src/native/ppu_natives.txt, race_plan, race_plan_again, mem_largest, mem_gfx_largest. Log: [memory].
#include <atomic>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gt5_find.h"
#include "gt5_memroom.h"
#include "gt5_memwatch.h"
#include "gt5_scenery.h"
#include "ppu_context.h"

extern "C" uint8_t* vm_base;

namespace {

uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
void wr32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
double mb(uint64_t n) { return (double)n / 1048576.0; }

constexpr uint32_t kRest = 45u << 20, kRestMost = 165u << 20, kLeave = 100u << 20, kRestGfx = 100u << 20;

bool on()
{
    static const bool v = [] {
        const char* const e = getenv("GT5_RACE_ROOM");
        return !(e && *e == '0') && gt5_memroom_heap() >= 0x1E800000u && gt5_memroom_graphics() >= 448u << 20;
    }();
    return v;
}

// Where the plan's numbers stand in the race's object, and the function that puts a course together (its code: from, to).
struct Place { int rel; uint32_t car_gfx, course_lo, course_hi; };
const Place kPlaces[] = {
    {GT5_REL_EU100, 0x84, 0x0046AD88, 0x0046C630}, {GT5_REL_AS100, 0x84, 0x0046AD8C, 0x0046C634}, {GT5_REL_AS201, 0x88, 0x004FA810, 0x004FB8D0},
    {GT5_REL_211, 0x88, 0x00D83D38, 0x00D84B44},   {GT5_REL_217, 0x88, 0x00D85E50, 0x00D86C5C},
};
const Place* place()
{
    static const Place* const p = [] {
        const int r = gt5_find_release();
        for (const Place& k : kPlaces) if (k.rel == r) return &k;
        return (const Place*)nullptr;
    }();
    return p;
}
uint32_t race_vtable() { static const uint32_t v = [] { const uint32_t t = gt5_find_vtable("N11GTFramework9Organizer4ImplE"); return t ? t + 8 : 0; }(); return v; }

struct { uint32_t race, total, car, total_new, car_new; } s_was;           // graphics memory's numbers, as the game had them
std::atomic<uint32_t> s_more{0}, s_more_gfx{0};       // what this race's rest has beyond the game's plan
std::atomic<uint32_t> s_gave{0}, s_gave_gfx{0};       // what the last course was told
uint32_t s_cars = 16;
struct { uint32_t race, all; } s_put{0, 0};           // the plan's own amount, while the larger one stands in its place

// Amounts raised before -> the game's own. From 2.01 on the game writes down what a race was made with and makes it again with that.
struct Raised { uint32_t now, own; } s_all[16], s_car[16];
uint32_t own_of(const Raised* t, uint32_t v) { for (int i = 0; i < 16; i++) if (t[i].now == v && v) return t[i].own; return v; }
void note(Raised* t, uint32_t now, uint32_t own)
{
    static unsigned at;
    for (int i = 0; i < 16; i++) if (t[i].now == now) { t[i].own = own; return; }
    t[at++ & 15u] = {now, own};
}

void put_back() { if (s_put.race) { wr32(s_put.race + 0x70, s_put.all); s_put.race = 0; } }

// set: the register with the amount for all of it (0: the plan's own), the next one a car's. cars: 0 not known here.
void raise(ppu_context* ctx, int set, uint32_t cars)
{
    const Place* const p = on() ? place() : nullptr;
    s_more = s_more_gfx = s_gave = s_gave_gfx = 0;
    put_back();
    if (!p || !race_vtable()) return;
    uint32_t race = (uint32_t)ctx->gpr[3];
    if (race < 0x10000u || race >= 0xC0000000u || (race & 3u)) return;
    if (rd32(race) != race_vtable()) race = rd32(race);
    if (race < 0x10000u || race >= 0xC0000000u || (race & 3u) || rd32(race) != race_vtable()) return;
    if (cars) s_cars = cars > 32 ? 32 : cars;
    const uint32_t all = own_of(s_all, (uint32_t)ctx->gpr[set] ? (uint32_t)ctx->gpr[set] : rd32(race + 0x70));
    const uint32_t car = own_of(s_car, (uint32_t)ctx->gpr[set + 1] ? (uint32_t)ctx->gpr[set + 1] : rd32(race + 0x74));
    uint32_t total = rd32(race + 0x80), car_gfx = rd32(race + p->car_gfx);
    if (s_was.race == race && total == s_was.total_new && car_gfx == s_was.car_new) { total = s_was.total; car_gfx = s_was.car; }     // raised already
    if (all < 0x01000000u || all > 0x10000000u || !car || car > 0x01000000u || total < 0x01000000u || total > 0x10000000u || !car_gfx || car_gfx > 0x01000000u) {
        fprintf(stderr, "[memory] a race's plan isn't as expected (%.1f MB, a car %.2f; graphics %.1f and %.2f): the game's own\n", mb(all), mb(car), mb(total), mb(car_gfx));
        return;
    }
    const uint32_t car_new = (car + car / 2 + 0xFFFu) & ~0xFFFu, car_gfx_new = (car_gfx + car_gfx / 2 + 0xFFFu) & ~0xFFFu;
    const uint32_t big = gt5_memwatch_largest(), least = all + kRest + s_cars * (car_new - car);      // big: the main heap's largest free piece
    uint32_t rest = kRest;
    if (big > least + kLeave) { rest = kRest + (big - least - kLeave); if (rest > kRestMost) rest = kRestMost; rest &= ~0xFFFFFu; }
    const uint32_t all_new = least + rest - kRest, total_new = total + kRestGfx + s_cars * (car_gfx_new - car_gfx);
    // It has to be there in one piece, with something beside it: the game waits for good when it isn't.
    if (big && (big < all_new || big - all_new < 24u << 20)) {
        static int said;
        if (said++ < 8) fprintf(stderr, "[memory] a race with %u cars: only %.0f MB of the main heap are free in one piece: the game's own plan (%.1f MB)\n", s_cars, mb(big), mb(all));
        ctx->gpr[set] = all; ctx->gpr[set + 1] = car;
        wr32(race + 0x80, total); wr32(race + p->car_gfx, car_gfx);
        return;
    }
    note(s_all, all_new, all); note(s_car, car_new, car);
    ctx->gpr[set] = all_new;
    ctx->gpr[set + 1] = car_new;
    s_put = {race, rd32(race + 0x70)};                     // 1.00 has a switch that takes this one whatever it is handed
    wr32(race + 0x70, all_new);
    wr32(race + 0x80, total_new);
    wr32(race + p->car_gfx, car_gfx_new);
    s_was = {race, total, car_gfx, total_new, car_gfx_new};
    s_more = rest; s_more_gfx = kRestGfx;
    static int said;
    if (said++ < 20) fprintf(stderr, "[memory] a race with %u cars: %.1f MB (the game's own: %.1f), a car %.2f (%.2f); graphics %.1f (%.1f), a car %.2f (%.2f)\n",
                             s_cars, mb(all_new), mb(all), mb(car_new), mb(car), mb(total_new), mb(total), mb(car_gfx_new), mb(car_gfx));
}

// Is this the course's question how much it can take? Its next step is "- 0x90".
bool takes_all(uint32_t lr)
{
    const Place* const p = place();
    if (!p || lr < p->course_lo || lr >= p->course_hi) return false;
    for (uint32_t k = 0; k < 8; k++) if ((gt5_find_rd32(lr + 4 * k) & 0xFC1FFFFFu) == 0x3803FF70u) return true;          // addi rX,r3,-0x90
    return false;
}
uint32_t caller(const ppu_context* ctx)       // see gt5_memwatch.cpp
{
    const uint32_t sp = (uint32_t)ctx->gpr[1], kept = sp >= 0x10000u && sp < 0xE0000000u ? rd32(sp + 20) : 0;
    return gt5_find_in_code(kept) ? kept : (uint32_t)ctx->lr;
}

// heap: its size, 0: not known (textures). A track's files are in it already when it asks.
void tell(ppu_context* ctx, std::atomic<uint32_t>& more_, std::atomic<uint32_t>& gave_, uint32_t heap)
{
    const uint32_t more = more_.load(std::memory_order_relaxed);
    if (__builtin_expect(!more, 0)) return;
    const uint32_t from = caller(ctx);
    if (!takes_all(from)) return;
    const uint32_t free_ = (uint32_t)ctx->gpr[3], gave = gave_.load(std::memory_order_relaxed);
    const uint32_t own = free_ > more ? free_ - more : 0;                             // as much as the plan's own
    uint32_t say = own, need = 0;
    if (gave && (!own || free_ < gave + more / 2u)) say = gave < free_ ? gave : free_;      // beside another track: as much as that one
    else if (heap > free_ && (need = gt5_scenery_need(ctx, from)) != 0) {
        const uint32_t files = heap - free_, want = need + (6u << 20);                  // the particles' memory goes off it too
        const uint32_t half = free_ > files + (8u << 20) ? (free_ - files) / 2u - (4u << 20) : 0;       // files and store twice, and a little
        say = want < half ? want : half;
        if (say < own) say = own;
    }
    if (!say) return;                         // less left than was added, and nothing to go by: what there is
    if (say > free_) say = free_;
    ctx->gpr[3] = say;
    gave_.store(say, std::memory_order_relaxed);
    static std::atomic<int> said{0};
    if (said.fetch_add(1, std::memory_order_relaxed) >= 24) return;
    if (need) fprintf(stderr, "[memory] the course's models: %.1f MB for the whole track, %.1f free in one piece, it takes from %.1f\n", mb(need), mb(free_), mb(say));
    else fprintf(stderr, "[memory] the course's %s: %.1f MB free in one piece, it takes from %.1f and leaves the rest\n", heap ? "models" : "textures", mb(free_), mb(say));
}

}  // namespace

// The race's memory is shared out. r4 cars, r5 the amount for all, r6 a car's; the second one (a race made again): r4 the amount, r5 a car's.
extern "C" int gt5_pre_race_plan(ppu_context* ctx) { raise(ctx, 5, (uint32_t)ctx->gpr[4]); return 0; }
extern "C" void gt5_hook_race_plan(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) { put_back(); }
extern "C" int gt5_pre_race_plan_again(ppu_context* ctx) { raise(ctx, 4, 0); return 0; }
extern "C" void gt5_hook_race_plan_again(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) { put_back(); }
// "The largest free piece" of a scene's heap, and of its graphics heap -> r3
extern "C" void gt5_hook_mem_largest(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    if (s_more.load(std::memory_order_relaxed)) tell(ctx, s_more, s_gave, rd32((uint32_t)r3 + 8) - rd32((uint32_t)r3 + 4));
}
extern "C" void gt5_hook_mem_gfx_largest(ppu_context* ctx, uint64_t, uint64_t, uint64_t, uint64_t) { tell(ctx, s_more_gfx, s_gave_gfx, 0); }
