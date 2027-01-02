// gt5_carahead.cpp -- a ring for each picture's car jobs, and car jobs of the next picture while this one is still being drawn.
//
// The car jobs' list ("GPUSyncArray") exists twice, one for each of two pictures in turn. The game puts waits into it (2.xx) or
// waits itself before it starts it (1.00): nearly nothing of picture N runs before N-1 is drawn. Two reasons: both pictures write
// into the same 4 MB of output rings, and between the car jobs stand 15 to 60 small ones that change things in place which the
// drawing of N-1 still reads (constants inside the shaders, textures, commands). A car job itself writes three things only: its
// part of a ring, its ring's record, and the place left for it in its own picture's commands.
//
// So here each picture gets a ring of its own (gt5_pre_car_rings: the two calls that make the ring records; one block of twice
// 8 MB from the game's own heap), and a worker that finds the list at a closed wait takes a car job from behind it
// (native/native_j75BFE68A.c: the job manager's claim, the same program in every release, asks gt5_car_claim first). The list
// stays the game's: waits, order and the small jobs. The entry taken becomes "nothing here" (kind 3) and this SPU's progress
// number gets the job's place, as the game's own claim does it, so "is the list finished?" stays true.
//
// All of it happens under the lock of the list header's line, and only when
//   - the pictures have rings of their own,
//   - every entry up to the job is filled, and every car job before it is taken: each worker fills its part of the ring in the
//     list's order, which is the order of drawing. The marks "read up to here" need that,
//   - this worker's part has kNeed bytes free. A job taken ahead then never waits for room, so no worker is held by one while the
//     drawing waits for a small job further up,
//   - the job's place in the commands still holds the jump to itself. If not, nothing more is taken from this list.
// A worker's next entry in the game's order comes first, always.
//
// 1.00 has no waits in the list: its main thread waits for "N-1 is drawn" (wrap:car_wait_drawn) and then starts the list
// (wrap:car_list_start). There the list is announced before that wait: car jobs may be taken from it, everything else counts as a
// closed wait until it has been started. The ring records are put to their start when it is announced; the game does it again at
// the start, then on a copy (wrap:car_rings_reset).
//
// GT5_CAR_AHEAD=0 off (the game's ring too; the default on 1.00), 1 on (the default elsewhere), 2 check: each job's part of the ring is summed up when the job is
// done and again when the drawing marks it as read. A difference is written down and the taking stops for the rest of the run.
// GT5_CAR_RING_MB: a picture's ring (4 to 8, 8). PS3_AB_WHAT=carahead alternates the taking, list by list. Log: [car-ahead].
#ifdef _WIN32
#include <windows.h>
#else
#include "win32_compat.h"
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <thread>

#include "gt5_find.h"
#include "gt5_memroom.h"
#include "ppu_context.h"
#include "spu_coherency.h"
#include "spu_context.h"

extern "C" uint8_t* vm_base;
extern "C" int ps3_ab_on(const char* what);                                             // sys_ppu_thread.c: PS3_AB_PERIOD tests
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);        // gt5_carstats.cpp
extern "C" uint64_t ppu_guest_call_ct(uint32_t code, uint32_t toc, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4,
                                      uint64_t a5, uint64_t a6, uint64_t a7);
extern "C" int cellSpurs_ask_runs(unsigned ea, unsigned wid, unsigned runs);             // libs/spurs/cellSpurs.c
extern "C" int (*g_spurs_wws_ahead)(uint32_t header, uint32_t* mark);                    // the same: what else a list has to do
extern "C" void (*g_spu_line_commit_hook)(uint32_t line);
extern "C" void spu_taskset_line_committed(uint32_t line);
extern "C" void (*g_rsx_release_hook)(uint32_t ea, uint32_t value);                      // rsx_commands.c: told of every label written
extern "C" unsigned long long ps3_ms_now(void);
extern "C" { int g_gt5_car_ahead_one_ring; }                                             // a test: both pictures on one ring, as if they had two

namespace {

const uint32_t kNeed = 256u << 10;       // a job writes 17 KB at the most (128 recorded); a worker holds two
const uint32_t kWorkers = 6;
const uint32_t kFar = 0x4000;            // entries of a list: more than any has

uint32_t be16(uint32_t a) { return __builtin_bswap16(__atomic_load_n((const uint16_t*)(vm_base + a), __ATOMIC_RELAXED)); }
uint32_t be32(uint32_t a) { return __builtin_bswap32(__atomic_load_n((const uint32_t*)(vm_base + a), __ATOMIC_ACQUIRE)); }
uint64_t be64(uint32_t a) { return __builtin_bswap64(__atomic_load_n((const uint64_t*)(vm_base + a), __ATOMIC_ACQUIRE)); }
void put16(uint32_t a, uint32_t v) { __atomic_store_n((uint16_t*)(vm_base + a), __builtin_bswap16((uint16_t)v), __ATOMIC_RELEASE); }
void put32(uint32_t a, uint32_t v) { __atomic_store_n((uint32_t*)(vm_base + a), __builtin_bswap32(v), __ATOMIC_RELEASE); }

bool guest(uint32_t a) { return a >= 0x10000u && a < 0xD0000000u; }

int read_mode()
{
    const char* e = getenv("GT5_CAR_AHEAD");
    if (e && *e) return *e == '0' ? 0 : *e == '2' ? 2 : 1;
    const int rel = gt5_find_release();                      // 1.00 starts its lists another way; whether it gains by this no race has shown yet
    return rel != GT5_REL_EU100 && rel != GT5_REL_AS100;
}
int mode() { static const int m = read_mode(); return m; }

// ---- the two rings ----------------------------------------------------------------------------------------------------
struct Rings {
    uint32_t rec[2];                     // the ring records of the picture's workers: {start, end, next, the label's address} each
    uint32_t ring[2], size;
    uint32_t block, copy;                // what the game's heap gave; a place for a copy of a set's numbers behind the rings
    uint32_t header;                     // the list's header, once a worker has shown it
    volatile int n;                      // how many of the two are made
};
Rings s_r;

struct Rec { uint32_t start, end, next, get; bool ok; };
Rec record(uint32_t a, uint32_t w)
{
    const uint32_t r = s_r.rec[a] + 16 * w;
    Rec c{be32(r), be32(r + 4), be32(r + 8), 0, false};
    const uint32_t label = be32(r + 12);
    if (!guest(label)) return c;
    c.get = be32(label);
    c.ok = c.start >= s_r.ring[a] && c.start < c.end && c.end <= s_r.ring[a] + s_r.size && c.next >= c.start && c.next <= c.end &&
           c.get >= c.start && c.get <= c.end;
    return c;
}
// The game takes space at `next` when the drawing's mark is behind it or beyond the piece, else at the start.
bool has_room(const Rec& c)
{
    if (!c.ok) return false;
    if (c.get <= c.next) return c.end - c.next >= kNeed || c.get - c.start > kNeed;
    return c.get - c.next > kNeed;
}

// ---- where the look ahead stands. Written under the lock of the header's line ------------------------------------------
enum Stop { kGoOn, kUnknownWait, kNotArmed, kOff };
struct Look {
    uint32_t array, base;                // the list it belongs to
    uint32_t seen;                       // the game's own place in it, at the last look
    uint32_t announced;                  // 1.00: array + 1, from "about to wait" until the list is started
    int stop;
    unsigned took;                       // from this list
};
Look s_l;
// The part a look without the lock needs, in one word: 1 << 63 may be taken from | array << 32 | next entry to look at.
volatile uint64_t s_view;
const uint64_t kOpen = 1ull << 63;
void show(uint32_t next) { __atomic_store_n(&s_view, (s_l.stop ? 0 : kOpen) | (uint64_t)s_l.array << 32 | next, __ATOMIC_RELEASE); }
uint32_t next_of(uint64_t v) { return (uint32_t)v & 0xFFFFu; }

volatile int s_fault;                    // the check found something: nothing is taken any more

struct Counts {
    unsigned long long lists, lists_with, in_order, ahead, full, open, unarmed, unknown, checked, late, bad;
};
Counts s_c;
void add(unsigned long long* p, unsigned long long n = 1) { __atomic_add_fetch(p, n, __ATOMIC_RELAXED); }

void new_list(uint32_t array, uint32_t base)
{
    s_l.array = array; s_l.base = base; s_l.took = 0;
    s_l.stop = s_fault || s_r.n < 2 || array > 1u || ps3_ab_on("carahead") == 0 ? kOff : kGoOn;
    add(&s_c.lists);
    show(0);
}

struct Entry { uint32_t kind, arg; uint64_t raw; };
Entry entry(uint32_t base, uint32_t i)
{
    const uint64_t e = be64(base + 8 * i);
    return Entry{(uint32_t)(e >> 32) & 0xFFFFu, (uint32_t)e, e};
}
bool wait_open(uint32_t arg) { return guest(arg) && !(arg & 1u) && be16(arg) == 0; }
// A wait for the graphics side: kind 5, or kind 2 (this part's jobs are done) with one behind it. The gate at the list's start is
// a kind 2 alone. 0 no, 1 or 2 its length, -1 not all there yet.
int drawn_wait(uint32_t base, uint32_t i, uint32_t kind)
{
    if (kind == 5u) return 1;
    if (kind != 2u) return 0;
    const uint32_t k = entry(base, i + 1).kind;
    return k == 5u ? 2 : k == 0u ? -1 : 0;
}
// Is this a car job of the picture whose list it is? Its header (program, input list) and the block it was made in name the ring's records.
bool car_job(uint32_t array, uint32_t head) { return !(head & 15u) && guest(head) && be32(head + 0x40) == s_r.rec[array]; }
bool armed(uint32_t head)
{
    const uint32_t place = be32(head + 0x50);
    if (!guest(place) || (place & 3u)) return false;
    const uint32_t w = be32(place), to = (w & 3u) == 1u ? w & ~3u : (w & 0xE0000003u) == 0x20000000u ? w & 0x1FFFFFFCu : ~0u;
    return to != ~0u && !((to ^ place) & 0xFFFFFu);           // the graphics side's addresses are whole megabytes apart from the game's
}

// The first entry from i on that may be taken now: its place, or -1. *next: where to go on the next time.
int look(uint32_t array, uint32_t base, uint32_t i, uint32_t* next, int* stop)
{
    for (; i < kFar; ) {
        const Entry e = entry(base, i);
        *next = i;
        if (e.kind == 1u) {
            if (car_job(array, e.arg)) return (int)i;
            i++;
        } else if (e.kind == 3u) {
            i++;
        } else if (e.kind == 0u) {
            return -1;
        } else {
            const int n = drawn_wait(base, i, e.kind);
            if (n < 0) return -1;
            if (n == 0) { *stop = kUnknownWait; return -1; }
            i += (uint32_t)n;
        }
    }
    *stop = kUnknownWait;
    return -1;
}

bool our_header(uint32_t h)
{
    if (h == s_r.header) return true;
    if (s_r.header || s_r.n < 2) return false;
    const uint32_t set = s_r.rec[0] - 0x80u;                  // 2.xx: 0x180 before the first set, 1.00: 0x100
    if (h + 0x180u != set && h + 0x100u != set) return false;
    if (be32(h + 0x80) != h) return false;
    s_r.header = h;
    return true;
}

// ---- the check -------------------------------------------------------------------------------------------------------
struct Part { uint32_t from, to, lap; bool gone; uint64_t sum; };
struct Lane {                            // one worker's part of one picture's ring
    volatile long lock;
    uint32_t label, seen, lap;           // `next` when it was last summed up, and how often it has gone around
    uint32_t got, got_lap;               // the same for "read up to here"
    uint32_t last;                       // the picture is drawn: where `next` stood. 0: it isn't
    uint32_t head, tail;
    Part part[1024];
};
Lane* s_lane;                            // [2][kWorkers]
void (*s_release_before)(uint32_t, uint32_t);

void lane_lock(Lane* l) { while (__atomic_exchange_n(&l->lock, 1L, __ATOMIC_ACQUIRE)) SwitchToThread(); }
void lane_unlock(Lane* l) { __atomic_store_n(&l->lock, 0L, __ATOMIC_RELEASE); }

uint64_t sum(uint32_t from, uint32_t to)
{
    uint64_t a = 0x9E3779B97F4A7C15ull, b = 0;
    for (uint32_t p = from; p + 8 <= to; p += 8) {
        uint64_t v;
        memcpy(&v, vm_base + p, 8);
        a = (a ^ v) * 0xFF51AFD7ED558CCDull;
        a ^= a >> 32;
        b += a;
    }
    return a ^ b;
}
void fault(const char* what, uint32_t array, uint32_t w, uint32_t from, uint32_t to)
{
    if (__atomic_add_fetch(&s_c.bad, 1, __ATOMIC_RELAXED) <= 8)
        fprintf(stderr, "[car-ahead] CHECK: %s (picture %u, worker %u, %08X-%08X): no more jobs are taken ahead\n", what, array, w, from, to);
    s_fault = 1;
}
// What worker w has written into the ring since the last time. Asked at its next claim: its jobs so far are done.
void written(uint32_t array, uint32_t w)
{
    const Rec c = record(array, w);
    if (!c.ok) return;
    Lane* const l = &s_lane[array * kWorkers + w];
    lane_lock(l);
    l->label = be32(s_r.rec[array] + 16 * w + 12);
    if (!l->seen || (l->last && c.next != l->last)) {         // a new list
        l->seen = l->got = c.start; l->lap = l->got_lap = 0; l->last = 0; l->head = l->tail;
    }
    if (!l->last && c.next != l->seen) {
        if (c.next < l->seen) { l->seen = c.start; l->lap++; }
        // Written over by the worker itself, a round later: the game lets it once the label has passed them, which this may not have been told yet.
        for (uint32_t k = l->head; k != l->tail; k++) {
            Part* const p = &l->part[k % 1024u];
            if (!p->gone && p->from < c.next && p->to > l->seen) p->gone = true;
        }
        // The drawing may be through with it already. Then there is nothing to compare with.
        if (l->got_lap > l->lap || (l->got_lap == l->lap && l->got >= c.next)) add(&s_c.late);
        else if (l->tail - l->head < 1024u) {
            Part* const p = &l->part[l->tail % 1024u];
            p->from = l->seen; p->to = c.next; p->lap = l->lap; p->gone = false; p->sum = sum(p->from, p->to);
            l->tail++;
        }
        l->seen = c.next;
    }
    lane_unlock(l);
}
// The label is written first and this is told after it: a worker that stood waiting for room may be writing over the part already, as
// the game allows. Only its own piece since its last claim can be that; the lane's lock keeps it from claiming again meanwhile.
bool own_next_round(const Lane* l, uint32_t r, const Part& p)
{
    const uint32_t next = be32(r + 8);
    if (next == l->seen) return false;
    return next > l->seen ? p.from < next && p.to > l->seen : p.from < next || p.to > l->seen;
}
// The graphics side has read up to `value`; the start of the piece: the picture is drawn.
void released(uint32_t ea, uint32_t value)
{
    if (s_release_before) s_release_before(ea, value);
    for (uint32_t i = 0; i < 2 * kWorkers; i++) {
        Lane* const l = &s_lane[i];
        if (l->label != ea) continue;
        lane_lock(l);
        const uint32_t r = s_r.rec[i / kWorkers] + 16 * (i % kWorkers);
        const bool all = value == be32(r);
        if (!all) { if (value < l->got) l->got_lap++; l->got = value; }
        for (; l->head != l->tail; l->head++) {
            const Part& p = l->part[l->head % 1024u];
            if (!all && (p.lap > l->got_lap || (p.lap == l->got_lap && p.to > value))) break;
            if (p.gone) add(&s_c.late);
            else if (sum(p.from, p.to) == p.sum) add(&s_c.checked);
            else if (own_next_round(l, r, p)) add(&s_c.late);
            else fault("a job's output changed before it was drawn", i / kWorkers, i % kWorkers, p.from, p.to);
        }
        if (all) l->last = be32(r + 8);
        lane_unlock(l);
        return;
    }
}

// ---- the log ---------------------------------------------------------------------------------------------------------
void say()
{
    static unsigned long long s_next = 600;
    static volatile long s_busy;
    static ULONGLONG s_t;
    const unsigned long long n = s_c.lists;
    if (n < s_next) return;
    if (__atomic_exchange_n(&s_busy, 1L, __ATOMIC_ACQUIRE)) return;
    const bool often = mode() == 2 || ps3_ab_on("carahead") >= 0;
    const ULONGLONG now = GetTickCount64();
    if (n >= s_next && (!often || now - s_t >= 20000)) {
        s_t = now;
        s_next = often ? n + 1 : s_next * 10;
        const Counts c = s_c;
        fprintf(stderr, "[car-ahead] %llu pictures, %llu with jobs taken ahead: %llu jobs, %.1f a picture; %llu taken in order; a full ring %llu times, "
                        "an entry not filled yet %llu, no place for the draw %llu, another wait %llu", c.lists, c.lists_with, c.ahead,
                c.lists_with ? (double)c.ahead / (double)c.lists_with : 0.0, c.in_order, c.full, c.open, c.unarmed, c.unknown);
        if (mode() == 2) fprintf(stderr, "; checked %llu parts, %llu drawn before the look, %llu wrong", c.checked, c.late, c.bad);
        fprintf(stderr, "\n");
    }
    __atomic_store_n(&s_busy, 0L, __ATOMIC_RELEASE);
}

// ---- the claim -------------------------------------------------------------------------------------------------------
// As the program's own claim leaves it for its caller: r3 the entry (and its neighbour), r4 its place, r5 the array; its notes of
// the last entries' line and the last open wait are gone (0x14A0, 0x14D0), so its own claim reads them anew.
void forget_line(spu_context* c) { memset(c->ls + 0x14A0, 0, 16); }
void hand_over(spu_context* c, uint32_t h, uint32_t array, uint32_t base, uint32_t i, uint64_t raw)
{
    const uint64_t other = be64((base + 8 * i) ^ 8u);
    c->gpr[3]._u32[0] = (uint32_t)(raw >> 32); c->gpr[3]._u32[1] = (uint32_t)raw;
    c->gpr[3]._u32[2] = (uint32_t)(other >> 32); c->gpr[3]._u32[3] = (uint32_t)other;
    memset(&c->gpr[4], 0, 16);
    c->gpr[4]._u32[0] = i;
    c->gpr[5]._u32[0] = array; c->gpr[5]._u32[1] = be32(h + 12);
    c->gpr[5]._u32[2] = be32(h); c->gpr[5]._u32[3] = be32(h + 4);
    forget_line(c);
    memset(c->ls + 0x14D0, 0, 16);
}
// The reservation the program's own claim would have replaced and used up.
void drop_reservation(spu_context* c)
{
    if (c->resv_lazy) {
        if (c->resv_valid && spu_ll_version(c->resv_ea) != c->resv_ver) {
            c->resv_valid = 0;
            SPU_EVENT_SET(c, SPU_EVENT_LR);
        }
        c->resv_lazy = 0;
    }
    if (c->resv_valid) { c->resv_valid = 0; spu_coh_hold_drop(c); }
}

// Takes entry i in array: this SPU's progress number is the lowest entry it holds.
void hold(uint32_t row, uint32_t spu, uint32_t i)
{
    const uint32_t at = row + 4 + 2 * spu;
    if (be16(at) > i) put16(at, i);
}
int take_ahead(spu_context* c, uint32_t h, uint32_t array, uint32_t base, uint32_t spu, uint32_t from)
{
    const uint64_t v = s_view;
    if (!(v & kOpen) || spu >= kWorkers || s_fault) return 0;
    uint32_t next = next_of(v);
    int stop = kGoOn;
    const int i = look(array, base, next > from ? next : from, &next, &stop);
    if (i < 0) {
        if (stop) { s_l.stop = stop; add(&s_c.unknown); } else add(&s_c.open);
        show(next);
        return 0;
    }
    const Entry e = entry(base, (uint32_t)i);
    if (!has_room(record(array, spu))) { add(&s_c.full); show((uint32_t)i); return 0; }
    if (!armed(e.arg)) { s_l.stop = kNotArmed; add(&s_c.unarmed); show((uint32_t)i); return 0; }
    const uint64_t nothing = (e.raw & ~(0xFFFFull << 32)) | 3ull << 32;
    uint64_t was = __builtin_bswap64(e.raw);
    if (!__atomic_compare_exchange_n((uint64_t*)(vm_base + base + 8 * (uint32_t)i), &was, __builtin_bswap64(nothing), 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) { show((uint32_t)i); return 0; }
    hold(h + 0x40 + 16 * array, spu, (uint32_t)i);
    if (!s_l.took++) add(&s_c.lists_with);
    add(&s_c.ahead);
    show((uint32_t)i + 1);
    hand_over(c, h, array, base, (uint32_t)i, e.raw);
    return 1;
}
}  // namespace

// The job manager's claim, asked first (native/native_j75BFE68A.c). r52 the list's header, r54 twice the SPU's number. 1: the
// registers hold a job. 0: the program's own claim goes on, from the start.
extern "C" int gt5_car_claim(spu_context* c)
{
    const uint32_t h = c->gpr[52]._u32[0];
    if (!our_header(h)) return 0;
    const uint32_t spu = c->gpr[54]._u32[0] >> 1;
    if (spu > 5u) return 0;
    if (s_lane) { written(0, spu); written(1, spu); }
    int got = 0;
    bool moved = false;
    drop_reservation(c);
    spu_lockline_lock_line(h);
    const uint32_t array = be32(h + 8);
    const uint32_t base = array < 2u ? be32(h + 0x30 + 4 * array) : 0;
    const uint32_t row = h + 0x40 + 16 * array;
    if (guest(base) && !(base & 7u)) {
        const uint32_t start = be16(row + 2);
        const bool early = s_l.announced && s_l.announced != array + 1u;      // 1.00: the next list is announced, this one runs out
        if (!early) {
            if (array != s_l.array || base != s_l.base || start < s_l.seen) new_list(array, base);
            s_l.seen = start;
        }
        uint32_t t = start;
        for (; t < kFar; t++) {                               // what the game's order has next
            const Entry e = entry(base, t);
            if (e.kind == 3u) continue;
            if ((e.kind == 2u || e.kind == 5u) && wait_open(e.arg)) continue;
            const bool before_start = s_l.announced == array + 1u && e.kind == 1u && !car_job(array, e.arg);
            if (e.kind == 1u && !before_start) {
                hold(row, spu, t);
                hand_over(c, h, array, base, t, e.raw);
                t++;
                got = 1;
                add(&s_c.in_order);
            } else if (e.kind == 1u || (e.kind != 0u && drawn_wait(base, t, e.kind) > 0)) {
                if (!early) got = take_ahead(c, h, array, base, spu, t);
                if (!got && before_start) got = -1;           // not for the program's own claim: it would take it
            }
            break;
        }
        if (t != start) {
            if (be16(row) < t) put16(row, t);
            put16(row + 2, t);
            if (!early) s_l.seen = t;
        }
        moved = t != start || got > 0;
        if (got <= 0 && early) {
            const uint32_t a = s_l.announced - 1u, b = be32(h + 0x30 + 4 * a);
            if (guest(b) && !(b & 7u) && take_ahead(c, h, a, b, spu, 0)) { got = 1; moved = true; }
        }
        if (moved) {
            memcpy(c->ls + 0x80, vm_base + h, 128);
            spu_coh_notify_write(h);
        }
    }
    spu_lockline_unlock_line(h);
    if (moved) {
        spu_taskset_line_committed(h);
        if (g_spu_line_commit_hook) g_spu_line_commit_hook(h);
    }
    if (got < 0) { memset(&c->gpr[3], 0, 16); forget_line(c); memset(c->ls + 0x14D0, 0, 16); return 1; }     // "no job"
    if (!got) forget_line(c);
    say();
    return got;
}

namespace {
// Without the lock, for the scheduler (cellSpurs.c): how many jobs could be taken ahead now, kWorkers at the most. *mark: where it looks.
int ahead_now(uint32_t h, uint32_t* mark)
{
    if (!s_r.header || h != s_r.header) return 0;
    const uint64_t v = __atomic_load_n(&s_view, __ATOMIC_ACQUIRE);
    if (!(v & kOpen)) return 0;
    const uint32_t array = (uint32_t)(v >> 32) & 1u, base = be32(h + 0x30 + 4 * array);
    if (!guest(base) || (base & 7u)) return 0;
    const uint32_t active = be32(h + 8), t = active == array ? be16(h + 0x42 + 16 * array) : 0;
    if (active != array && __atomic_load_n(&s_l.announced, __ATOMIC_ACQUIRE) != array + 1u) return 0;
    if (active == array && !s_l.announced) {                  // only behind a wait for the graphics side
        const Entry e = entry(base, t);
        if (drawn_wait(base, t, e.kind) <= 0) return 0;
    }
    int room = 0, n = 0;
    for (uint32_t w = 0; w < kWorkers; w++) room += has_room(record(array, w));
    uint32_t i = next_of(v) > t ? next_of(v) : t;
    if (mark) *mark = i;
    for (uint32_t k = 0; k < 256u && n < room; k++) {
        uint32_t next = i;
        int stop = kGoOn;
        const int at = look(array, base, i, &next, &stop);
        if (at < 0) break;
        n++;
        i = (uint32_t)at + 1;
    }
    return n;
}

uint32_t ring_bytes()
{
    const char* e = getenv("GT5_CAR_RING_MB");
    const int mb = e && *e ? atoi(e) : 8;
    return mb < 4 ? 0u : (uint32_t)(mb > 8 ? 8 : mb) << 20;   // both together 16 MB at the most: rsx_cull_tags.c tells places apart within that
}
// The first call in the function: "aligned memory from the game's heap" (r3 0x80, r4 the size).
uint32_t first_call(uint32_t fn)
{
    for (uint32_t a = fn; a < fn + 0x80; a += 4) if (gt5_find_call_target(a)) return a;
    return 0;
}
}  // namespace

// "Make the ring records of one picture": r3 the set, r4 SPURS, r5 the workers, r6 its own memory, r7 the ring, r8 the ring's size.
// Called twice, with the same ring.
extern "C" int gt5_pre_car_rings(ppu_context* ctx)
{
    if (!mode()) return 0;
    const int k = s_r.n;
    if (k > 1) return 0;
    const uint32_t set = (uint32_t)ctx->gpr[3], workers = (uint32_t)ctx->gpr[5];
    if (!k) {
        unsigned fn = 0;
        const uint32_t size = ring_bytes(), call = gt5_ppu_hook_in_build("car_rings", &fn, NULL) && fn ? first_call(fn) : 0;
        if (!size || !call || !workers || workers > kWorkers) return 0;
        if (gt5_memroom_heap() < 384u << 20) {                // a full heap makes the game wait for ever, so only the large one gives this
            fprintf(stderr, "[car-ahead] the game has its own %u MB only: one ring for both pictures, as before\n", gt5_memroom_heap() >> 20);
            return 0;
        }
        const uint32_t want = 2 * size + 0x400u;
        const uint32_t at = (uint32_t)ppu_guest_call_ct(gt5_find_call_target(call), gt5_find_call_toc(call, (uint32_t)ctx->gpr[2]), 0x80, want, 0, 0, 0, 0, 0, 0);
        if (!guest(at) || (at & 127u)) {
            fprintf(stderr, "[car-ahead] the game's memory has no %u MB for the rings (%08X): as before\n", want >> 20, at);
            return 0;
        }
        s_r.block = at; s_r.size = size; s_r.copy = at + 2 * size;
    }
    if (!s_r.block) return 0;
    s_r.rec[k] = set + 0x80;
    s_r.ring[k] = s_r.block + (g_gt5_car_ahead_one_ring ? 0u : (uint32_t)k * s_r.size);
    ctx->gpr[7] = s_r.ring[k];
    ctx->gpr[8] = s_r.size;
    if (k) {
        if (mode() == 2) {
            s_lane = (Lane*)calloc(2 * kWorkers, sizeof(Lane));
            s_release_before = g_rsx_release_hook;
            if (s_lane) g_rsx_release_hook = released;
        }
        g_spurs_wws_ahead = ahead_now;
        fprintf(stderr, "[car-ahead] a ring of %u MB for each of two pictures (%08X, %08X), %u workers%s\n", s_r.size >> 20, s_r.ring[0], s_r.ring[1], workers,
                mode() == 2 ? ", check" : "");
    }
    __atomic_store_n(&s_r.n, k + 1, __ATOMIC_RELEASE);
    return 0;
}
extern "C" void gt5_hook_car_rings(ppu_context*, uint32_t, uint32_t, uint32_t, uint32_t) {}

// ---- 1.00 ------------------------------------------------------------------------------------------------------------
// The main thread is about to wait until the picture before is drawn (r3 which one); the next picture's commands are built, its list
// is full. In its caller: r28 the object with the three pictures' places.
extern "C" int gt5_pre_car_wait_drawn(ppu_context* ctx)
{
    // Without its two partners in the build nothing would ever end what is begun here.
    static const bool s_whole = gt5_ppu_hook_in_build("car_rings_reset", NULL, NULL) && gt5_ppu_hook_in_build("car_list_start", NULL, NULL);
    const uint32_t h = s_whole ? s_r.header : 0, obj = (uint32_t)ctx->gpr[28];
    if (!h || s_r.n < 2 || s_fault || !guest(obj) || ps3_ab_on("carahead") == 0) return 0;
    const int which = (int8_t)vm_base[obj + 0x408];
    if (which < 0 || which > 2) return 0;
    const uint32_t slot = obj + 0x348 + 64 * (uint32_t)which;
    if (!be32(slot + 4) || !vm_base[slot + 8]) return 0;      // nothing to hand over: the list won't be started
    const uint32_t a = be32(h + 0xC8);                        // the list of the picture that was built last
    if (a > 1u || be32(h + 8) == a) return 0;
    const uint32_t row = h + 0x40 + 16 * a, base = be32(h + 0x30 + 4 * a), set = s_r.rec[a] - 0x80;
    const uint32_t part = be32(set + 0x114), workers = be32(set + 0x110) && part ? be32(set + 0x110) / part : 0;
    if (!guest(base) || be16(row + 2) || !workers) return 0;
    for (uint32_t w = 0; w < 6; w++) if (be16(row + 4 + 2 * w) != 0xFFFFu) return 0;
    // The records: as the game's own function for it leaves them. Each has to be there from the last time.
    uint32_t n = 0;
    while (n < kWorkers && guest(be32(s_r.rec[a] + 16 * n + 12)) && be32(s_r.rec[a] + 16 * n) == s_r.ring[a] + n * part && be32(s_r.rec[a] + 16 * n + 4) == s_r.ring[a] + (n + 1) * part) n++;
    if (!n || n != (workers < kWorkers ? workers : kWorkers)) return 0;
    for (uint32_t w = 0; w < n; w++) put32(s_r.rec[a] + 16 * w + 8, s_r.ring[a] + w * part);
    spu_lockline_lock_line(h);
    new_list(a, base);
    s_l.seen = 0;
    __atomic_store_n(&s_l.announced, s_l.stop ? 0u : a + 1u, __ATOMIC_RELEASE);
    const bool go = s_l.announced != 0;
    spu_lockline_unlock_line(h);
    if (go) cellSpurs_ask_runs(be32(h + 0x84), be32(h + 0x88), n);
    return 0;
}
extern "C" void gt5_hook_car_wait_drawn(ppu_context*, uint32_t, uint32_t, uint32_t, uint32_t) {}

// "Put the ring records to their start" (r3 the set, r4 the workers), inside the list's start. Announced: it was done, and jobs have
// moved them since; the game's function gets a copy.
extern "C" int gt5_pre_car_rings_reset(ppu_context* ctx)
{
    const uint32_t set = (uint32_t)ctx->gpr[3], a = s_l.announced;
    if (!a || set != s_r.rec[a - 1] - 0x80) return 0;
    memcpy(vm_base + s_r.copy, vm_base + set, 0x200);
    ctx->gpr[3] = s_r.copy;
    return 0;
}
extern "C" void gt5_hook_car_rings_reset(ppu_context*, uint32_t, uint32_t, uint32_t, uint32_t) {}

// "Start the list": from its end on everything in it may run.
// The game's start first waits for the list before and, while that is still the active one, until no worker is in the workload at all.
// With jobs taken ahead that is their end too: so the change to the new list is made here, as soon as the one before is through.
extern "C" int gt5_pre_car_list_start(ppu_context*)
{
    const uint32_t h = s_r.header, a = s_l.announced - 1u;
    if (!h || a > 1u || be32(h + 8) != (a ^ 1u)) return 0;
    const uint32_t row = h + 0x40 + 16 * (a ^ 1u), base = be32(h + 0x30 + 4 * (a ^ 1u));
    if (!guest(base)) return 0;
    const auto through = [&] {
        const uint32_t end = be16(row + 2);
        if (entry(base, end).kind != 0u) return false;
        for (uint32_t w = 0; w < 6; w++) if (be16(row + 4 + 2 * w) < end) return false;
        return true;
    };
    const unsigned long long t0 = ps3_ms_now();
    for (; !through(); std::this_thread::yield()) if (ps3_ms_now() - t0 > 100) return 0;      // the game's own wait goes on
    spu_lockline_lock_line(h);
    put32(h + 8, a);
    spu_coh_notify_write(h);
    spu_lockline_unlock_line(h);
    spu_taskset_line_committed(h);
    if (g_spu_line_commit_hook) g_spu_line_commit_hook(h);
    return 0;
}
extern "C" void gt5_hook_car_list_start(ppu_context*, uint32_t, uint32_t, uint32_t, uint32_t)
{
    const uint32_t h = s_r.header;
    if (!h || !s_l.announced) return;
    spu_lockline_lock_line(h);
    __atomic_store_n(&s_l.announced, 0u, __ATOMIC_RELEASE);
    spu_lockline_unlock_line(h);
    cellSpurs_ask_runs(be32(h + 0x84), be32(h + 0x88), kWorkers);      // a worker that found only what had to wait may have left
}

// ---- tests (linux/test_carahead.cpp) -----------------------------------------------------------------------------------
extern "C" void gt5_car_ahead_counts(unsigned long long out[11]) { memcpy(out, &s_c, sizeof s_c); }
extern "C" int gt5_car_ahead_stopped(void) { return s_fault; }
