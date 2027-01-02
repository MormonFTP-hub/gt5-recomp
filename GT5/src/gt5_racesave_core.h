// gt5_racesave_core.h - a race put aside in a file and taken up again in another session (GT5_RACE_SAVE). Nothing of the game in it:
// gt5_racesave.cpp has the addresses, GT5/linux/test_racesave.cpp runs this with a made-up race.
//
//   Watched   a piece of the race: its words when the player got the car, and what is known of each since: did it move, was it ever
//             plainly a number, is it a lock or another thread's.
//   Save      what goes into the file; to_bytes, from_bytes (length, checksum, build: a file that isn't whole is none).
//   plan      a saved race and the race of today, which the game has set up alike: every word that has to change, or why not. Nothing is
//             written before all of it is known.
//   write_whole   beside the old file, read again, then in its place.
//
// The game's words are kept as the game has them (big endian); one thread at a time.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef small
#undef near
#undef far
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "gt5_rewind_core.h"

namespace gt5rs {

using gt5rw::GROUP;
using gt5rw::differ;
using gt5rw::lowest;
using gt5rw::swap32;

// What is done with a piece's words.
//   ONLY_KNOWN  nothing: it is in the list because pointers may lead to it
//   MOVED       those that moved since the player got the car, in the saved race or in today's
//   ALL         every number in it
//   SPOTS       only the spots named for it (Spot), and those always
enum Mode : uint8_t { ONLY_KNOWN, MOVED, ALL, SPOTS };

struct Spot { std::string path; uint32_t off = 0, bytes = 0; };      // always put in, whatever else is said of the piece; from where its object begins

struct Watched {
    std::string path, name;                        // "R+23C", the class (empty: none)
    uint32_t ea = 0, bytes = 0, lead = 0;          // lead: where in it its object begins (another place each time: shift)
    Mode mode = ONLY_KNOWN;
    bool late = false;                             // it wasn't there when the player got the car
    bool hold = false;                             // stays as it is while the race stands, whatever its mode
    std::vector<uint32_t> first;                   // the words then
    std::vector<uint64_t> moved, data, skip, leads;   // a bit each, groups of 64 (leads: it is an address in the heap where something is, as of leads_now)
    std::vector<uint32_t> words;                   // in a Save: the words as they were

    uint32_t count() const { return bytes / 4; }
    bool bit(const std::vector<uint64_t>& m, uint32_t w) const { return !m.empty() && (m[w / 64] >> (w % 64) & 1); }
};

// The heap [lo, hi) and the program [plo, phi).
struct Space {
    uint32_t lo = 0, hi = 0, plo = 0, phi = 0;
    bool pointer(uint32_t v) const { return v >= lo && v < hi && !(v & 3u); }
    bool program(uint32_t v) const { return v >= plo && v < phi && !(v & 3u); }
};

template <class F> void each_group(uint32_t words, F&& f) { for (uint32_t w = 0, g = 0; w < words; w += GROUP, g++) f(g, w, words - w < GROUP ? words - w : GROUP); }

inline void note_numbers(Watched& p, const uint8_t* now, const Space& sp, uint32_t g, uint32_t w, uint64_t m)
{
    for (m &= ~p.data[g]; m; m &= m - 1) {
        const int i = lowest(m);
        uint32_t v;
        memcpy(&v, now + 4 * (w + (uint32_t)i), 4);
        v = swap32(v);
        if (v && !sp.pointer(v) && !sp.program(v)) p.data[g] |= 1ull << i;
    }
}
// The race is under way, the player has the car: the words from which "moved" counts.
inline void begin(Watched& p, const uint8_t* now, const Space& sp, bool late)
{
    const size_t g = (p.count() + GROUP - 1) / GROUP;
    p.first.resize(p.count());
    memcpy(p.first.data(), now, p.count() * 4u);
    p.moved.assign(g, late ? ~0ull : 0ull);        // (one that came later: nothing is known of what it was)
    p.data.assign(g, 0);
    p.skip.assign(g, 0);
    p.leads.assign(g, 0);
    p.late = late;
    each_group(p.count(), [&](uint32_t k, uint32_t w, uint32_t n) { note_numbers(p, now, sp, k, w, n == 64 ? ~0ull : (1ull << n) - 1); });
}
inline void look(Watched& p, const uint8_t* now, const Space& sp)
{
    each_group(p.count(), [&](uint32_t k, uint32_t w, uint32_t n) {
        const uint64_t m = differ(&p.first[w], now + 4 * w, n);
        p.moved[k] |= m;
        note_numbers(p, now, sp, k, w, m);
    });
}
// A random number may look like an address, and a word that was -1 may hold one now: what counts is whether something lies there. alive(address).
template <class Alive> void leads_now(Watched& p, const uint8_t* now, const Space& sp, Alive&& alive)
{
    p.leads.assign((p.count() + GROUP - 1) / GROUP, 0);
    for (uint32_t w = 0; w < p.count(); w++) {
        uint32_t v;
        memcpy(&v, now + 4 * w, 4);
        v = swap32(v);
        if (sp.pointer(v) && alive(v)) p.leads[w / 64] |= 1ull << (w % 64);
    }
}
// What changed between two steps of the race is another thread's.
inline uint32_t others(Watched& p, const uint32_t* before, const uint8_t* now)
{
    uint32_t c = 0;
    each_group(p.count(), [&](uint32_t k, uint32_t w, uint32_t n) {
        const uint64_t m = differ(before + w, now + 4 * w, n) & ~p.skip[k];
        p.skip[k] |= m;
        c += (uint32_t)gt5rw::count(m);
    });
    return c;
}
// The race made a step and is to be again where it was: what that step changed goes back, but for what isn't the race's (skip) and pointers to
// what is no more. alive(address): it leads to a piece of the race that is still there; write(word number, how many).
template <class Alive, class Write> uint32_t hold_still(const Watched& p, const uint32_t* was, const uint8_t* now, const Space& sp, Alive&& alive, Write&& write)
{
    uint32_t c = 0, from = 0, many = 0;
    each_group(p.count(), [&](uint32_t k, uint32_t w, uint32_t n) {
        for (uint64_t m = differ(was + w, now + 4 * w, n) & ~p.skip[k]; m; m &= m - 1) {
            const uint32_t i = w + (uint32_t)lowest(m), v = swap32(was[i]);
            if (sp.pointer(v) && !p.bit(p.data, i) && !alive(v)) continue;
            if (many && from + many == i) many++;
            else { if (many) write(from, many); from = i; many = 1; }
            c++;
        }
    });
    if (many) write(from, many);
    return c;
}
inline void never(Watched& p, uint32_t off, uint32_t bytes) { for (uint32_t w = off / 4; w < (off + bytes + 3) / 4 && w < p.count(); w++) p.skip[w / 64] |= 1ull << (w % 64); }

// ---- the file --------------------------------------------------------------------------------------------------------------------

struct Slot { std::vector<uint8_t> car, names; };          // an entry as the game was given it
struct Part { std::string name; std::vector<uint8_t> bytes; };

struct Save {
    std::string game, build, when;                 // which executable, which port, the date for the player's eyes
    int kind = 0;                                  // 0 a single race, 4 a career race
    uint32_t clock = 0;                            // of the race, in ticks
    int cars = 0, player = -1, laps = 0, place = 0;
    std::vector<uint8_t> setup, live;              // the race's numbers as its cars were entered, and while it ran
    std::vector<Slot> slots;
    std::vector<Watched> pieces;
    std::vector<Part> parts;
};

constexpr char MARK[8] = {'G', 'T', '5', 'R', 'A', 'C', 'E', '\n'};
constexpr uint32_t FORMAT = 1;
constexpr size_t HEAD = 8 + 4 + 4 + 8 + 8;          // mark, format, nothing, length of all, sum of what follows

inline uint64_t sum_of(const uint8_t* p, size_t n)
{
    uint64_t s = 0xCBF29CE484222325ull ^ n;
    for (; n >= 8; n -= 8, p += 8) { uint64_t v; memcpy(&v, p, 8); s = (s ^ v) * 0x9E3779B97F4A7C15ull; s ^= s >> 29; }
    for (; n; n--, p++) s = (s ^ *p) * 0x100000001B3ull;
    return s ^ s >> 32;
}

struct Out {
    std::vector<uint8_t> b;
    void raw(const void* p, size_t n) { if (n) b.insert(b.end(), (const uint8_t*)p, (const uint8_t*)p + n); }
    void u32(uint32_t v) { raw(&v, 4); }
    void u64(uint64_t v) { raw(&v, 8); }
    template <class T> void list(const std::vector<T>& v) { u32((uint32_t)v.size()); raw(v.data(), v.size() * sizeof(T)); }
    void text(const std::string& s) { u32((uint32_t)s.size()); raw(s.data(), s.size()); }
};
struct In {
    const uint8_t* p; size_t left; bool ok = true;
    void raw(void* to, size_t n) { if (!ok || n > left) { ok = false; memset(to, 0, n); return; } if (n) memcpy(to, p, n); p += n; left -= n; }
    uint32_t u32() { uint32_t v = 0; raw(&v, 4); return v; }
    uint64_t u64() { uint64_t v = 0; raw(&v, 8); return v; }
    size_t many(size_t each) { const uint32_t n = u32(); if (n > left / each) { ok = false; return 0; } return n; }
    template <class T> void list(std::vector<T>* v) { v->resize(many(sizeof(T))); if (!v->empty()) raw(v->data(), v->size() * sizeof(T)); }
    std::string text() { std::string s(many(1), '\0'); if (!s.empty()) raw(&s[0], s.size()); return s; }
};

inline std::vector<uint8_t> to_bytes(const Save& s)
{
    Out o;
    o.text(s.game); o.text(s.build); o.text(s.when);
    for (const int v : {s.kind, (int)s.clock, s.cars, s.player, s.laps, s.place}) o.u32((uint32_t)v);
    o.list(s.setup); o.list(s.live);
    o.u32((uint32_t)s.slots.size());
    for (const Slot& x : s.slots) { o.list(x.car); o.list(x.names); }
    o.u32((uint32_t)s.pieces.size());
    for (const Watched& p : s.pieces) {
        o.text(p.path); o.text(p.name);
        o.u32(p.ea); o.u32(p.bytes); o.u32(p.lead); o.u32((uint32_t)p.mode | (p.late ? 0x100u : 0u));
        o.list(p.words); o.list(p.moved); o.list(p.data); o.list(p.skip); o.list(p.leads);
    }
    o.u32((uint32_t)s.parts.size());
    for (const Part& x : s.parts) { o.text(x.name); o.list(x.bytes); }
    Out all;
    all.b.reserve(HEAD + o.b.size());
    all.raw(MARK, 8); all.u32(FORMAT); all.u32(0); all.u64(HEAD + o.b.size()); all.u64(sum_of(o.b.data(), o.b.size()));
    all.raw(o.b.data(), o.b.size());
    return all.b;
}

enum Bad { WHOLE, NO_FILE, NOT_OURS, DAMAGED, OTHER_BUILD, OTHER_GAME };
inline const char* text_of(Bad b)
{
    static const char* const t[] = {"whole", "no file", "not a saved race", "damaged", "saved by another version of the port", "saved with another version of the game"};
    return t[b];
}
inline Bad from_bytes(const std::vector<uint8_t>& b, const std::string& game, const std::string& build, Save* s)
{
    *s = Save();
    if (b.size() < HEAD || memcmp(b.data(), MARK, 8)) return NOT_OURS;
    uint32_t format; uint64_t length, sum;
    memcpy(&format, &b[8], 4); memcpy(&length, &b[16], 8); memcpy(&sum, &b[24], 8);
    if (length != b.size() || sum != sum_of(&b[HEAD], b.size() - HEAD)) return DAMAGED;
    if (format != FORMAT) return OTHER_BUILD;
    In i{&b[HEAD], b.size() - HEAD};
    s->game = i.text(); s->build = i.text(); s->when = i.text();
    if (!i.ok) return DAMAGED;
    if (s->build != build) return OTHER_BUILD;
    if (s->game != game) return OTHER_GAME;
    s->kind = (int)i.u32(); s->clock = i.u32();
    for (int* v : {&s->cars, &s->player, &s->laps, &s->place}) *v = (int)i.u32();
    i.list(&s->setup); i.list(&s->live);
    s->slots.resize(i.many(8));
    for (Slot& x : s->slots) { i.list(&x.car); i.list(&x.names); }
    s->pieces.resize(i.many(24));
    for (Watched& p : s->pieces) {
        p.path = i.text(); p.name = i.text();
        p.ea = i.u32(); p.bytes = i.u32(); p.lead = i.u32();
        const uint32_t m = i.u32();
        p.mode = (Mode)(m & 3u); p.late = (m & 0x100u) != 0;
        i.list(&p.words); i.list(&p.moved); i.list(&p.data); i.list(&p.skip); i.list(&p.leads);
        const size_t g = (p.count() + GROUP - 1) / GROUP;
        if (!i.ok || (p.bytes & 3u) || (p.words.empty() ? p.mode != ONLY_KNOWN : p.words.size() != p.count() || p.moved.size() != g || p.data.size() != g || p.skip.size() != g || p.leads.size() != g)) return DAMAGED;
    }
    s->parts.resize(i.many(8));
    for (Part& x : s->parts) { x.name = i.text(); i.list(&x.bytes); }
    return i.ok && !i.left && s->cars > 0 && s->cars <= 32 && s->player >= 0 && s->player < s->cars && s->slots.size() == (size_t)s->cars ? WHOLE : DAMAGED;
}

// ---- on the disk -----------------------------------------------------------------------------------------------------------------

inline bool read_whole(const std::string& path, std::vector<uint8_t>* b, size_t most = 64u << 20)
{
    b->clear();
    FILE* const f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    bool ok = n >= 0 && (size_t)n <= most;
    if (ok) { b->resize((size_t)n); ok = !n || fread(b->data(), 1, (size_t)n, f) == (size_t)n; }
    fclose(f);
    if (!ok) b->clear();
    return ok;
}
// The old file stays whole until the new one is on the disk and has been read again.
inline bool write_whole(const std::string& dir, const std::string& name, const std::vector<uint8_t>& b)
{
    const std::string to = dir + "/" + name, tmp = to + ".new";
#ifdef _WIN32
    _mkdir(dir.c_str());
#else
    mkdir(dir.c_str(), 0755);
#endif
    FILE* const f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(b.data(), 1, b.size(), f) == b.size() && fflush(f) == 0;
#ifdef _WIN32
    ok = ok && _commit(_fileno(f)) == 0;
#else
    ok = ok && fsync(fileno(f)) == 0;
#endif
    ok = fclose(f) == 0 && ok;
    std::vector<uint8_t> again;
    ok = ok && read_whole(tmp, &again) && again == b;
#ifdef _WIN32
    ok = ok && MoveFileExA(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    ok = ok && rename(tmp.c_str(), to.c_str()) == 0;
#endif
    if (!ok) remove(tmp.c_str());
    return ok;
}

// ---- is the race that starts the one that was saved -------------------------------------------------------------------------------

struct Span { uint32_t from, to; };

// The words of the race's numbers that differ, but for those the game draws anew each time (drawn) and addresses.
inline std::vector<uint32_t> other_setup(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, const Span* drawn, size_t n_drawn)
{
    std::vector<uint32_t> v;
    if (a.size() != b.size()) { v.push_back(0); return v; }
    for (uint32_t i = 4; i + 4 <= a.size(); i += 4) {
        uint32_t x, y;
        memcpy(&x, &a[i], 4);
        memcpy(&y, &b[i], 4);
        if (x == y) continue;
        x = swap32(x); y = swap32(y);
        bool same = x >= 0x60000000u && x < 0x80000000u && y >= 0x60000000u && y < 0x80000000u && !(x & 3u) && !(y & 3u);
        for (size_t k = 0; k < n_drawn; k++) same = same || (i >= drawn[k].from && i < drawn[k].to);
        if (!same) v.push_back(i);
    }
    return v;
}

// ---- what has to change ------------------------------------------------------------------------------------------------------------

struct Run { uint32_t ea, at, n; };                  // n words of Plan::words from at, to ea
struct Plan {
    std::vector<Run> runs;
    std::vector<uint32_t> words;
    void add(uint32_t ea, uint32_t big_endian)
    {
        if (runs.empty() || runs.back().ea + runs.back().n * 4 != ea) runs.push_back({ea, (uint32_t)words.size(), 0});
        words.push_back(big_endian);
        runs.back().n++;
    }
};
// The cars' own numbers: many of a kind behind each other in one piece. The opponents came in as they did then, so what differs in numbers
// that never move is what was in that memory before; if clearly more differs in the player's (mine) and it didn't come in as it did then
// (as_then), it is another car.
struct Cells { std::string path; uint32_t each = 0; int many = 0, mine = -1; bool as_then = false; };
constexpr double OTHER_MORE = 0.02;

enum Why { FITS, PIECE_MISSING, OTHER_CAR, OTHER_PLACE };
inline const char* text_of(Why w)
{
    static const char* const t[] = {"it fits", "a piece of the race isn't there or is another", "a car isn't the one of the saved race, or has other settings", "the player starts from another place"};
    return t[w];
}
struct Report {
    uint32_t words = 0, pointers = 0;                // put in: all, and those that are pointers
    uint32_t stay = 0;                               // pointers out of the race's pieces: today's stay
    uint32_t constant = 0, constant_other = 0;       // numbers that never moved, and those that aren't the same today
    uint32_t left_out = 0;                           // pieces of the saved race that today's hasn't
    double others_differ = 0, mine_differ = 0;       // of the cars' numbers that never moved, the part that isn't the same today
    std::string piece;                               // the piece that is missing
    std::vector<std::string> lines;                  // for the log
};

// A path that has to be there, or the saved race can't go in.
inline bool needed(const Watched& p, const std::vector<std::string>& must)
{
    if (p.mode == ONLY_KNOWN || p.late) return false;
    if (!p.name.empty()) return true;
    for (const std::string& m : must) if (m == p.path) return true;
    return false;
}

// How much further in today's piece (q) everything lies than in the saved one.
inline uint32_t shift(const Watched& p, const Watched& q) { return q.lead - p.lead; }
// A word's bit in the saved piece becomes the same word's bit in today's.
inline void add_bits(const Watched& o, const std::vector<uint64_t>& from, const Watched& p, std::vector<uint64_t>* to)
{
    if (from.size() != to->size()) return;
    const int32_t by = (int32_t)shift(o, p) / 4;
    if (!by) { for (size_t g = 0; g < from.size(); g++) (*to)[g] |= from[g]; return; }
    for (uint32_t w = 0; w < o.count(); w++) {
        const uint32_t n = w + (uint32_t)by;
        if (n < p.count() && o.bit(from, w)) (*to)[n / 64] |= 1ull << (n % 64);
    }
}

// live(piece) -> today's bytes of it, or nullptr.
template <class Live>
Why plan(const Save& s, const std::vector<Watched>& now, const Space& sp, const std::vector<Spot>& spots, const std::vector<std::string>& must, const Cells& cells, bool loose, Live&& live, Plan* out, Report* r)
{
    *out = Plan();
    *r = Report();
    std::map<std::string, size_t> by_path;
    for (size_t i = 0; i < now.size(); i++) by_path[now[i].path] = i;
    std::vector<int> to(s.pieces.size(), -1);
    std::map<uint32_t, size_t> by_ea;                // the saved pieces by where they lay
    std::map<uint32_t, size_t> mine;                 // today's
    for (size_t i = 0; i < now.size(); i++) mine[now[i].ea] = i;
    for (size_t i = 0; i < s.pieces.size(); i++) {
        const Watched& p = s.pieces[i];
        by_ea[p.ea] = i;
        const auto k = by_path.find(p.path);
        if (k != by_path.end() && now[k->second].name == p.name && now[k->second].bytes == p.bytes && (p.mode == ONLY_KNOWN || live(now[k->second]))) { to[i] = (int)k->second; continue; }
        if (needed(p, must)) {
            r->piece = p.path + " " + p.name;
            const bool seat = k != by_path.end() && now[k->second].bytes == p.bytes && p.path.compare(0, 7, "Drivers") == 0;
            return seat ? OTHER_PLACE : PIECE_MISSING;
        }
        if (p.mode != ONLY_KNOWN) { r->left_out++; r->lines.push_back(p.path + " " + p.name + ": not in today's race, left out"); }
    }
    const auto at = [](const std::map<uint32_t, size_t>& m, const auto& list, uint32_t v) {
        auto i = m.upper_bound(v);
        if (i == m.begin()) return -1;
        --i;
        return v - i->first < list[i->second].bytes ? (int)i->second : -1;
    };
    const auto today = [&](uint32_t was) -> uint32_t { const int i = at(by_ea, s.pieces, was); return i >= 0 && to[(size_t)i] >= 0 ? now[(size_t)to[(size_t)i]].ea + (was - s.pieces[(size_t)i].ea) + shift(s.pieces[(size_t)i], now[(size_t)to[(size_t)i]]) : 0; };

    for (size_t i = 0; i < s.pieces.size(); i++) {
        const Watched& p = s.pieces[i];
        if (to[i] < 0 || p.mode == ONLY_KNOWN) continue;
        const Watched& q = now[(size_t)to[i]];
        const uint8_t* const is_now = live(q);
        const uint32_t on = shift(p, q);
        std::vector<uint8_t> spot(p.count(), 0);
        for (const Spot& x : spots) if (x.path == p.path) for (uint32_t w = (p.lead + x.off) / 4; w < (p.lead + x.off + x.bytes) / 4 && w < p.count(); w++) spot[w] = 1;
        const bool cars = cells.many > 0 && p.path == cells.path;
        std::vector<uint32_t> same(cars ? (size_t)cells.many : 0), other(same);
        uint32_t words = 0, pointers = 0, stay = 0, odd = 0, first_stay = 0, first_odd = 0;
        for (uint32_t w = on < p.bytes ? 0 : (0u - on) / 4; w < p.count(); w++) {
            const uint32_t n = w + (uint32_t)((int32_t)on / 4);                // the same word in today's piece
            if (n >= q.count()) break;
            uint32_t is;
            memcpy(&is, is_now + 4 * n, 4);
            const uint32_t be = p.words[w];
            const bool quiet = !p.bit(p.moved, w) && !q.bit(q.moved, n);
            const bool number = p.bit(p.data, w) || q.bit(q.data, n);
            if (is == be && !(quiet && number)) continue;                     // (a quiet number that is the same is counted below)
            if (p.bit(p.skip, w) || q.bit(q.skip, n)) continue;
            const bool want = spot[w] || p.mode == ALL || (p.mode == MOVED && !quiet);
            const uint32_t was = swap32(be), now_is = swap32(is);
            const uint32_t ea = q.ea + 4 * n;
            if (!spot[w] && sp.pointer(was)) {
                uint32_t t = today(was);
                for (uint32_t k = 1; k <= 2 && k <= w; k++) {        // the end of a full list lies just behind its piece, and that may be where another begins
                    const int b = at(by_ea, s.pieces, swap32(p.words[w - k]));
                    if (b < 0 || to[(size_t)b] < 0 || s.pieces[(size_t)b].ea + s.pieces[(size_t)b].bytes != was) continue;
                    const uint32_t ea2 = now[(size_t)to[(size_t)b]].ea, end = ea2 + s.pieces[(size_t)b].bytes + shift(s.pieces[(size_t)b], now[(size_t)to[(size_t)b]]);
                    if (!t || (now_is >= ea2 && now_is <= end)) t = end;
                    break;
                }
                if (t) { if (want && t != now_is) { out->add(ea, swap32(t)); words++; pointers++; } continue; }
                if (!number || p.bit(p.leads, w)) { if (want && !stay++) first_stay = 4 * w; continue; }
            }
            if (!spot[w] && sp.pointer(now_is) && (!number || q.bit(q.leads, n)) && at(mine, now, now_is) < 0) {   // nothing then, somebody else's object now
                if (want && !stay++) first_stay = 4 * w;
                continue;
            }
            if (want) { if (is != be) { out->add(ea, be); words++; } continue; }
            if (!number || p.mode != MOVED || sp.pointer(was) || sp.pointer(now_is)) continue;
            r->constant++;
            const int c = cars && 4 * w >= p.lead ? (int)((4 * w - p.lead) / cells.each) : -1;
            if (c >= 0 && c < cells.many) (is == be ? same : other)[(size_t)c]++;
            if (is != be) { if (!odd++) first_odd = 4 * w; }
        }
        r->words += words; r->pointers += pointers; r->stay += stay; r->constant_other += odd;
        char t[160];
        snprintf(t, sizeof t, ": %u words in, %u of them pointers", words, pointers);
        std::string line = p.path + (p.name.empty() ? "" : " ") + p.name + t;
        if (stay) { snprintf(t, sizeof t, "; %u pointers stay today's, the first at +%X (%08X, now %08X)", stay, first_stay, swap32(p.words[first_stay / 4]), [&] { uint32_t v; memcpy(&v, is_now + (int32_t)on + first_stay, 4); return swap32(v); }()); line += t; }
        if (odd) { snprintf(t, sizeof t, "; %u numbers that never moved are others, the first at +%X (%08X, now %08X)", odd, first_odd, swap32(p.words[first_odd / 4]), [&] { uint32_t v; memcpy(&v, is_now + (int32_t)on + first_odd, 4); return swap32(v); }()); line += t; }
        if (words || stay || odd) r->lines.push_back(line);
        for (size_t c = 0; c < other.size(); c++) {
            const double part = other[c] + same[c] ? (double)other[c] / (other[c] + same[c]) : 0.0;
            if ((int)c == cells.mine) r->mine_differ = part;
            else if (part > r->others_differ) r->others_differ = part;
        }
    }
    if (!cells.as_then && r->mine_differ > r->others_differ + OTHER_MORE && !loose) { *out = Plan(); return OTHER_CAR; }
    return FITS;
}

// ---- is the moment right -----------------------------------------------------------------------------------------------------------

constexpr int SETTLE = 60;                         // steps with the car before the saved race goes in
constexpr int STAND = 120;                         // steps the race then stands still

}  // namespace gt5rs
