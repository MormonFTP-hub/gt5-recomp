// gt5_scenery.cpp - the models along a track are there before they are needed, and stay (23 Dec 2026).
//
// The game reads the detailed models of a track while driving, in pieces of some 70 KB, into a store that was made for the
// console: with 12 cars room for some 440 pieces. Once a picture its loader looks at the store. Models near the camera are asked for,
// two pieces at a time are read, each a step further a picture; and when fewer pieces are free than are waiting, every model goes
// that wasn't in the picture for three rounds. Three rounds were 100 ms on the console and are 12 ms at 240 pictures a second, and a PC that
// draws few pictures reads slowly. Scenery that is missing or comes late is that.
//
//   THE STORE   is as large as all pieces of the track, if there is room (gt5_raceroom.cpp asks gt5_scenery_need): then nothing goes at all.
//   READ AHEAD  what nobody asked for yet is read when nothing else is waiting, from the models last asked for outward, until the
//               whole track is there. Whatever the game asks for goes first.
//   STEPS       the two reads go on as often as there is something to do, not once a picture; never longer than a third of a millisecond.
//   TIME        where models do have to go, it is the ones wanted longest ago, and only as many as are needed at that moment.
//
//   GT5_SCENERY=0   the game's own store and rounds
//
// The hook is src/native/ppu_natives.txt, scenery (the loader's round; r3 its object). All releases have the same code there.
// Log: [scenery], one line when a track is left and one a minute.
#include <algorithm>
#include <chrono>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include "gt5_find.h"
#include "gt5_scenery.h"
#include "ppu_context.h"

extern "C" uint8_t* vm_base;
extern "C" uint64_t ppu_guest_call_ct(uint32_t code, uint32_t toc, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4,
                                      uint64_t a5, uint64_t a6, uint64_t a7);

namespace {

uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
uint32_t rd16(uint32_t ea) { return (uint32_t)vm_base[ea] << 8 | vm_base[ea + 1]; }
int half(uint32_t ea) { return (int16_t)rd16(ea); }
float rdf(uint32_t ea) { const uint32_t v = rd32(ea); float f; memcpy(&f, &v, 4); return f; }
void wr32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
void wr16(uint32_t ea, uint32_t v) { vm_base[ea] = (uint8_t)(v >> 8); vm_base[ea + 1] = (uint8_t)v; }
bool ok(uint32_t ea) { return ea >= 0x10000u && ea < 0xC0000000u && !(ea & 3u); }

int number(const char* name, int unset) { const char* const e = getenv(name); return e && *e ? atoi(e) : unset; }
bool on() { static const bool v = number("GT5_SCENERY", 1) != 0; return v; }

// The loader's object: +0 memory, +4 bytes, +8 bytes a piece, +12 the track's file, +20 free pieces, +32 waiting ones, +40 first loaded
// model, +56/60/64 list of the models asked for {how urgent, model}, the largest number is loaded first, +128 two reads under way {-> {state, .., +12 piece}, ..}.
// The track's file: +12 its version, +16 models, +48 their records of 48 bytes {+4 place, +46 marks: 0xC000 was in the picture,
// 0x2000 not loaded}, +172 the store's table: {+4 pieces of 32 bytes {+28 where it lies, -1: not there}, +12 models of 16 bytes
// {-> its pieces' numbers, +4 how many, +8 place in the list asked for, +10 rounds not seen, +11 asked for or loaded, +12 next loaded}, +28 models}.
struct Track {
    uint32_t file = 0, table = 0, models = 0, list = 0, pieces = 0, records = 0, all = 0, size = 0;     // all: different pieces of the whole track
};
bool read_track(uint32_t file, Track* t)
{
    *t = Track();
    if (!ok(file) || rd16(file + 12) <= 1) return false;
    const uint32_t table = rd32(file + 172), records = rd32(file + 48);
    if (!ok(table) || !ok(records)) return false;
    const uint32_t n = std::min(rd16(table + 28), rd16(file + 16)), list = rd32(table + 12), pieces = rd32(table + 4), size = (rd32(table + 8) + 0x7Fu) & ~0x7Fu;
    if (!n || !ok(list) || !ok(pieces) || !size || size > 0x400000u) return false;
    std::vector<bool> seen;
    uint32_t all = 0;
    for (uint32_t k = 0; k < n; k++) {
        const uint32_t p = rd32(list + 16 * k);
        const int c = half(list + 16 * k + 4);
        if (c <= 0) continue;
        if (!ok(p)) return false;
        for (int i = 0; i < c; i++) {
            const uint32_t id = rd32(p + 4 * (uint32_t)i);
            if (id > 0x7FFFu) return false;                     // a piece's place has 16 bits
            if (id >= seen.size()) seen.resize(id + 256u);
            if (!seen[id]) { seen[id] = true; all++; }
        }
    }
    t->file = file; t->table = table; t->models = n; t->list = list; t->pieces = pieces; t->records = records; t->all = all; t->size = size;
    return all != 0;
}

int64_t now_us() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
int64_t (*s_clock)() = now_us;

struct Model { uint32_t seen = 0, asked = 0, last = 0; bool had = false, lost = false; };      // ms: last in the picture; asked for and not there since; last asked for
struct Old { uint32_t when, model; };
struct State {
    uint32_t loader = 0;
    Track t;
    std::vector<Model> m;
    std::vector<Old> go;             // what could go in this round, kept for its room
    uint32_t store = 0, most = 0, gone = 0, again = 0, ahead = 0, late = 0, longest = 0, rounds = 0, steps = 0;
    uint32_t turn = 0;               // where the look at all models goes on
    uint32_t rest = 0;               // no reading ahead before this round
    int64_t began = 0, said = 0;
    bool whole = false, told = false;
} s, s_other[2];             // the loader whose round it is; two more, for a second track beside the first

struct Place { int rel; uint32_t step, size_of, lock, unlock; };      // the loader's step for its reads; "how large is a piece of this track"; its lock (+0x50)
const Place kPlaces[] = {
    {GT5_REL_EU100, 0x0093B9E8, 0x0093B5A0, 0x00C039D4, 0x00C03874}, {GT5_REL_AS100, 0x0093B9E8, 0x0093B5A0, 0x00C039D4, 0x00C03874}, {GT5_REL_AS201, 0x00AAC358, 0x00AABD0C, 0x00CEEBD0, 0x00CEEA70},
    {GT5_REL_211, 0x008BC28C, 0x008BBCA4, 0x00AB9DE4, 0x00AB9C9C},   {GT5_REL_217, 0x008BE3D0, 0x008BDDE8, 0x00ABBF28, 0x00ABBDE0},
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

uint32_t model(uint32_t k) { return s.t.list + 16 * k; }
// All of a model's pieces are read. A piece has its place as soon as its read begins; until it is done it is the one of a read.
bool there(uint32_t loader, uint32_t k)
{
    const uint32_t m = model(k), p = rd32(m), r0 = rd32(loader + 128), r1 = rd32(loader + 136);
    if (!vm_base[m + 11]) return false;
    const uint32_t p0 = ok(r0) ? rd32(r0 + 12) : 0, p1 = ok(r1) ? rd32(r1 + 12) : 0;
    for (int i = 0, c = half(m + 4); i < c; i++) {
        const uint32_t piece = s.t.pieces + 32 * rd32(p + 4 * (uint32_t)i);
        if (half(piece + 28) < 0 || piece == p0 || piece == p1) return false;
    }
    return true;
}

// How many of its pieces nobody has asked for yet (a neighbour may have the others already).
uint32_t missing(uint32_t k)
{
    const uint32_t m = model(k), p = rd32(m);
    uint32_t n = 0;
    for (int i = 0, c = half(m + 4); i < c; i++) n += half(s.t.pieces + 32 * rd32(p + 4 * (uint32_t)i) + 30) == 0;
    return n;
}

void say(const char* when)
{
    const double mb = s.t.size / 1048576.0;
    fprintf(stderr, "[scenery] %s: %u models, %u pieces of %u KB, %.0f MB in all; room for %u (%.0f MB)%s; most used %u; thrown out %u, loaded again %u, "
            "read ahead %u; asked for before it was there %u times, longest %u ms; %.1f steps a round\n",
            when, s.t.models, s.t.all, s.t.size >> 10, s.t.all * mb, s.store, s.store * mb, s.whole ? ", the whole track" : "", s.most, s.gone, s.again, s.ahead, s.late,
            s.longest, s.rounds ? (double)s.steps / s.rounds : 0.0);
}

// Another track, or the same one made again.
void begin(uint32_t loader, uint32_t file)
{
    if (s.loader && s.rounds > 300) say("left");
    s = State();
    s.loader = loader;
    if (!read_track(file, &s.t)) { s.t.file = file; return; }
    s.store = rd32(loader + 4) / s.t.size;
    s.whole = s.store >= s.t.all;
    s.m.resize(s.t.models);
    s.began = s.said = s_clock();
}

// Models that nobody asked for yet, from the most urgent one outward: into the game's own list, behind everything it wants itself.
// At most four a round, so that the two reads don't run dry.
void ahead(uint32_t loader, uint32_t free_, uint32_t from)
{
    uint32_t end = rd32(loader + 60);
    const uint32_t cap = rd32(loader + 64);
    if (s.rounds < s.rest || !end || end + 32 > cap || (!s.whole && free_ < s.store / 4u)) return;
    const uint32_t f = s.t.records + 48 * from;
    const float x = rdf(f + 4), y = rdf(f + 8), z = rdf(f + 12);
    struct { float d; uint32_t k; } best[4];
    int n = 0;
    for (uint32_t k = 0; k < s.t.models; k++) {
        const uint32_t m = model(k);
        if (vm_base[m + 11] || half(m + 4) <= 0 || half(m + 8) >= 0) continue;
        const uint32_t r = s.t.records + 48 * k;
        const float dx = rdf(r + 4) - x, dy = rdf(r + 8) - y, dz = rdf(r + 12) - z, d = dx * dx + dy * dy + dz * dz;
        if (n == 4 && !(d < best[3].d)) continue;
        int i = n < 4 ? n++ : 3;
        for (; i > 0 && d < best[i - 1].d; i--) best[i] = best[i - 1];
        best[i] = {d, k};
    }
    bool any = false;
    for (int i = 0; i < n; i++) {
        const uint32_t k = best[i].k, need = missing(k);
        if (need > free_) continue;
        free_ -= need;
        const float last_ = -1.0e30f;                 // after everything the game wants
        uint32_t w;
        memcpy(&w, &last_, 4);
        wr16(model(k) + 8, (end - rd32(loader + 56)) >> 3);
        wr32(end, w); wr32(end + 4, k);
        end += 8;
        wr32(loader + 60, end);
        s.ahead++;
        any = true;
    }
    if (!any) s.rest = s.rounds + 120u;               // nothing left, or nothing that fits: looked at again later
}

struct Reads { uint32_t w[4], waiting; bool busy; };
Reads reads(uint32_t loader)
{
    Reads r = {{0, 0, 0, 0}, rd32(loader + 32), false};
    for (int i = 0; i < 2; i++) {
        const uint32_t p = rd32(loader + 128 + 8 * i);
        if (ok(p)) { r.busy = true; r.w[2 * i] = rd32(p); r.w[2 * i + 1] = rd32(p + 12); }
    }
    return r;
}

}  // namespace

void gt5_scenery_clock(int64_t (*us)()) { s_clock = us ? us : now_us; }
void gt5_scenery_numbers(gt5_scenery_state* o)
{
    o->store = s.store; o->all = s.t.all; o->most = s.most; o->gone = s.gone; o->again = s.again; o->ahead = s.ahead; o->late = s.late; o->longest_ms = s.longest;
}

// How much memory all pieces of the track take that is being put together: read from the game's own code behind its question for "the
// largest free piece" (it goes on to ask how large a piece of this track is, and has the track's file in its hand then). 0: not known.
uint32_t gt5_scenery_need(const ppu_context* ctx, uint32_t pc)
{
    const Place* const p = on() ? place() : nullptr;
    if (!p) return 0;
    uint64_t r[32];
    bool known[32];
    for (int i = 0; i < 32; i++) { r[i] = ctx->gpr[i]; known[i] = i >= 13 || i == 1 || i == 2; }
    for (int n = 0; n < 48; n++, pc += 4) {
        const uint32_t w = gt5_find_rd32(pc), op = w >> 26, t = w >> 21 & 31, a = w >> 16 & 31, b = w >> 11 & 31, x = w >> 1 & 0x3FF;
        const uint32_t d = (uint32_t)(a ? r[a] : 0) + (uint32_t)(int32_t)(int16_t)w;
        if (op == 18 && (w & 1u)) {
            if (gt5_find_call_target(pc) == p->size_of) {
                Track k;
                if (!known[3] || !read_track((uint32_t)r[3], &k)) return 0;
                const uint64_t need = (uint64_t)k.all * k.size;
                return need < 0x20000000u ? (uint32_t)need : 0;
            }
            for (int i = 0; i < 13; i++) if (i != 1 && i != 2) known[i] = false;
        } else if (op == 32 || op == 58 || op == 40) {
            known[t] = (a ? known[a] : true) && d >= 0x10000u && d < 0xE0000000u;
            if (known[t]) r[t] = op == 40 ? rd16(d) : op == 32 ? rd32(d) : (uint64_t)rd32(d & ~3u) << 32 | rd32((d & ~3u) + 4);
        } else if (op == 14 || op == 15) {
            known[t] = a ? known[a] : true;
            r[t] = (a ? r[a] : 0) + (op == 14 ? (uint64_t)(int64_t)(int16_t)w : (uint64_t)((int64_t)(int16_t)w * 65536));
        } else if (op == 31 && x == 444 && t == b) { known[a] = known[t]; r[a] = r[t]; }
        else if (op == 30 && !(w >> 2 & 7u) && !b && !(w & 2u) && (w >> 6 & 31u) == 0 && (w & 0x20u)) { known[a] = known[t]; r[a] = (uint32_t)r[t]; }     // clrldi x,y,32
        else if (op == 31 && (x == 40 || x == 266 || x == 459 || x == 235)) known[t] = false;
        else if (op == 21 || op == 24) known[a] = false;
        else if (op == 19) return 0;
    }
    return 0;
}

extern "C" int gt5_pre_scenery(ppu_context* ctx)
{
    const uint32_t l = (uint32_t)ctx->gpr[3];
    if (!on() || !place() || !ok(l)) return 0;
    const uint32_t file = rd32(l + 12);
    if (l != s.loader && s.loader) {
        static unsigned turn;
        std::swap(s, s_other[0].loader == l ? s_other[0] : s_other[1].loader == l ? s_other[1] : s_other[turn++ & 1u]);
    }
    if (l != s.loader || file != s.t.file || (s.t.all && (rd32(l + 4) / s.t.size != s.store || (s.most && rd32(l + 20) == s.store && !rd32(l + 32) && (int)rd32(l + 40) < 0)))) begin(l, file);      // the last: made anew at the same place
    if (!s.t.all) return 0;
    const uint32_t now = (uint32_t)((s_clock() - s.began) / 1000) + 1u, free_ = rd32(l + 20), waiting = rd32(l + 32);
    s.rounds++;
    s.most = std::max(s.most, s.store > free_ ? s.store - free_ : 0u);

    // What the game asks for in this round: was it there?
    const uint32_t first = rd32(l + 56), end = rd32(l + 60);
    uint32_t near_ = ~0u, wanted = waiting;
    float urgent = 0;
    if (ok(first) && end >= first && end - first <= 8u * s.t.models) for (uint32_t e = first; e < end; e += 8) {
        const uint32_t k = rd32(e + 4);
        if (k >= s.t.models) continue;
        const float d = rdf(e);
        if (near_ == ~0u || d > urgent) { near_ = k; urgent = d; }
        Model& m = s.m[k];
        if (!vm_base[model(k) + 11]) { wanted += missing(k); if (m.lost) { s.again++; m.lost = false; } }
        if (there(l, k)) {
            if (m.asked && now - m.last < 500) s.longest = std::max(s.longest, now - m.asked);
            m.asked = 0; m.had = true;
        } else if (!m.asked || now - m.last >= 500) { m.asked = now; s.late++; }       // half a second not wanted: it begins anew
        m.last = now;
    }

    // Short of room: the game would let everything go that wasn't in the picture for three rounds. The ones wanted longest ago go,
    // as many as are needed now; the others are told that they were seen a round ago.
    if (free_ < wanted) {
        s.go.clear();
        int k = (int)rd32(l + 40);
        for (uint32_t n = 0; k >= 0 && (uint32_t)k < s.t.models && n < s.t.models; n++) {
            const uint32_t m = model((uint32_t)k);
            Model& h = s.m[(uint32_t)k];
            if ((rd16(s.t.records + 48 * (uint32_t)k + 46) & 0xC000u) || !h.seen) h.seen = now;
            else if (vm_base[m + 10] >= 2) s.go.push_back({std::max(h.seen, h.last), (uint32_t)k});
            k = half(m + 12);
        }
        std::sort(s.go.begin(), s.go.end(), [](const Old& a, const Old& b) { return a.when != b.when ? a.when < b.when : a.model < b.model; });
        uint32_t back = 0;
        for (const Old& o : s.go) {
            const uint32_t m = model(o.model), p = rd32(m);
            if (free_ + back >= wanted) { vm_base[m + 10] = 1; continue; }
            for (int i = 0, c = half(m + 4); i < c; i++) back += half(s.t.pieces + 32 * rd32(p + 4 * (uint32_t)i) + 30) == 1;       // used by this one only
        }
    } else if (waiting < 8u && near_ != ~0u && free_ > wanted) ahead(l, free_ - wanted, near_);

    // Which ones went? A part of them each round.
    for (uint32_t n = 0; n < 48u && n < s.t.models; n++) {
        s.turn = s.turn + 1 < s.t.models ? s.turn + 1 : 0;
        Model& m = s.m[s.turn];
        const bool have = vm_base[model(s.turn) + 11] != 0;
        if (have) m.had = true;
        else if (m.had && half(model(s.turn) + 8) < 0) { s.gone++; s.rest = 0; m.had = false; m.lost = true; m.seen = 0; }
    }
    return 0;
}

extern "C" void gt5_hook_scenery(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    const uint32_t l = (uint32_t)r3;
    const Place* const p = place();
    if (!on() || !p || l != s.loader || !s.t.all) return;
    s.steps++;
    // The reads go on as long as they get anywhere.
    const uint64_t r2 = ctx->gpr[2];
    const int64_t t0 = s_clock();
    Reads was = reads(l);
    if (was.busy || was.waiting) {
        ppu_guest_call_ct(p->lock, (uint32_t)r2, l + 0x50, 0, 0, 0, 0, 0, 0, 0);            // the game's round holds it around its own step
        for (int n = 0; n < 16 && (was.busy || was.waiting) && s_clock() - t0 < 330; n++) {
            ppu_guest_call_ct(p->step, (uint32_t)r2, l, 0, 0, 0, 0, 0, 0, 0);
            s.steps++;
            const Reads is = reads(l);
            if (!memcmp(&is, &was, sizeof is)) break;
            was = is;
        }
        ppu_guest_call_ct(p->unlock, (uint32_t)r2, l + 0x50, 0, 0, 0, 0, 0, 0, 0);
    }
    const int64_t t = s_clock();
    if (t - s.said > 60000000 || (!s.told && t - s.began > 20000000)) { s.said = t; s.told = true; say("on the track"); }
}
