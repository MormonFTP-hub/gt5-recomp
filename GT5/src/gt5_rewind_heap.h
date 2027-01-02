// gt5_rewind_heap.h - the game's main heap, read from outside, and the walk along pointers that finds a race's blocks (GT5_REWIND).
// Nothing of the game in it; Mem gives the words: rd32(ea), rd16(ea), rd8(ea), ok(ea, bytes). GT5/linux/test_rewind.cpp runs it on a made-up heap.
//
// The heap (the same in every release; gt5_memwatch.cpp reads the same tables): pages of 8 KB. A table of runs {first page, last
// page, what}: what 0 = one big piece, otherwise a page cut into equal ones: {+8 the page, +12 its class (u16), +16 where the bits
// are, one for each FREE piece, +20 how many pieces}. The sizes by class are a table of 88 u16 in the program.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace gt5rw {

struct Piece { uint32_t ea = 0, bytes = 0; bool live = false; };

template <class Mem> struct Heap {
    Mem mem;
    uint32_t manager = 0, sizes = 0;               // the manager's address; the table of sizes

    static constexpr uint32_t PAGES = 0x25D0, CLASSES = 88;

    // The table of sizes in [lo, hi): 4, 8, 12, .. C4, then growing to 1FF8 or so. 0: not there, or twice.
    static uint32_t find_sizes(const Mem& m, uint32_t lo, uint32_t hi)
    {
        uint32_t at = 0;
        for (uint32_t a = lo & ~3u; a + CLASSES * 2 <= hi; a += 4) {
            if (m.rd32(a) != 0x00040008u || m.rd32(a + 4) != 0x000C0010u) continue;
            bool ok = true;
            uint32_t before = 0;
            for (uint32_t i = 0; ok && i < CLASSES; i++) {
                const uint32_t z = m.rd16(a + 2 * i);
                ok = z > before && z <= 0x2000u && (i >= 0x31 || z == 4 * (i + 1));
                before = z;
            }
            if (!ok) continue;
            if (at) return 0;
            at = a;
        }
        return at;
    }
    uint32_t base() const { const uint32_t p = manager ? mem.rd32(manager + PAGES + 4) : 0; return mem.ok(p, 4) ? mem.rd32(p) : 0; }

    // The piece this address lies in. bytes 0: none.
    Piece piece(uint32_t ea) const
    {
        Piece r;
        if (!manager || !sizes) return r;
        const uint32_t t = manager + PAGES, lo = base(), n = mem.rd32(t + 12);
        if (ea < lo || ea - lo >= 0x20000000u || n < 2 || n > 66000) return r;
        const uint32_t page = (ea >> 13) & 0xFFFFu;    // as the game counts them: its heap begins at a multiple of 512 MB
        int a = 0, b = (int)n - 1;
        while (a <= b) {
            const int k = (a + b) >> 1;
            const uint32_t tab = mem.rd32(t + 16 + (uint32_t)(k >> 9) * 4);
            if (!mem.ok(tab, 4096)) return r;
            const uint32_t run = tab + (uint32_t)(k & 511) * 8, w = mem.rd32(run), first = w >> 16, last = w & 0xFFFFu;
            if (page < first) { b = k - 1; continue; }
            if (page > last) { a = k + 1; continue; }
            const uint32_t what = mem.rd32(run + 4);
            if (what == 0xFFFFFFFFu) return r;
            if (!what) { r.ea = lo + (first << 13); r.bytes = (last - first + 1) << 13; r.live = true; return r; }
            if (!mem.ok(what, 32)) return r;
            const uint32_t kind = mem.rd16(what + 12), bits = mem.rd32(what + 16), many = mem.rd32(what + 20);
            if (kind >= CLASSES || mem.rd32(what + 8) != first || !mem.ok(bits, 8)) return r;
            const uint32_t z = mem.rd16(sizes + 2 * kind), i = (ea & 0x1FFFu) / z;
            if (i >= many) return r;
            r.ea = lo + (first << 13) + i * z;
            r.bytes = z;
            r.live = !(mem.rd32(bits + (i >> 6) * 8 + ((i & 32u) ? 0u : 4u)) >> (i & 31u) & 1u);   // 64-bit words, bit 0 the lowest
            return r;
        }
        return r;
    }
};

// Which classes belong to the race's logic, by the start of the name the compiler left in the program, and how far the nameless
// blocks they lead to are followed (0: only the block itself).
struct Rule { const char* name; int follow; };

struct Found {
    uint32_t ea = 0, bytes = 0, at = 0;            // the piece; the address that led to it (an array of objects begins a little in)
    uint32_t start = 0;                            // where in the piece its object begins (begin_of)
    std::string name;                              // its class, empty = none
    int from = -1;                                 // who led to it, -1 a root
    uint32_t off = 0;                              // where in that one the pointer is
    int follow = 0;
    const char* root = nullptr;
};

template <class Mem> struct Walk {
    const Heap<Mem>& heap;
    const Rule* rules; int n_rules;
    uint32_t img_lo, img_hi;                       // the program, for class names
    uint32_t max_piece = 128u << 10, max_named = 640u << 10, max_all = 3u << 20;   // (32 cars' motion is one piece of 300 KB)
    std::vector<uint32_t> never;                   // pieces that are not entered (the Organizer)
    std::vector<std::string> skip;                 // GT5_REWIND_SKIP: a class name's part, or a path ("R+A28")
    std::vector<Found> list;
    uint32_t all = 0, refused_big = 0;
    std::vector<std::string> refused;              // classes met and not entered

    // The class of an object at ea, "" = none.
    std::string class_of(uint32_t ea) const
    {
        const Mem& m = heap.mem;
        const uint32_t vt = m.rd32(ea);
        if (vt < img_lo + 8 || vt >= img_hi || (vt & 3u)) return "";
        const uint32_t ti = m.rd32(vt - 4);
        if (ti < img_lo || ti + 8 > img_hi || (ti & 3u) || (m.rd32(vt - 8) != 0 && m.rd32(vt - 8) < 0xFFFE0000u)) return "";
        const uint32_t s = m.rd32(ti + 4);
        if (s < img_lo || s >= img_hi) return "";
        std::string r;
        for (uint32_t a = s; a < img_hi && r.size() < 120; a++) {
            const char c = (char)m.rd8(a);
            if (!c) break;
            if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_')) return "";
            r += c;
        }
        return r.size() > 2 && (r[0] == 'N' || (r[0] >= '0' && r[0] <= '9')) ? r : "";
    }
    const Rule* rule(const std::string& name) const
    {
        const Rule* best = nullptr;                // the longest that fits
        for (int i = 0; i < n_rules; i++)
            if (!name.compare(0, strlen(rules[i].name), rules[i].name) && (!best || strlen(rules[i].name) > strlen(best->name))) best = &rules[i];
        return best;
    }
    // Where in its piece an object begins. The heap gives out addresses that are a multiple of 16 or 8 if the size asked for is one, and a piece
    // that isn't has the object up to 12 bytes in: another place each time. An array of objects begins 16 further on, behind how many they are.
    uint32_t begin_of(const Piece& p, uint32_t ea) const
    {
        const uint32_t in = ea - p.ea, many = in >= 16 ? heap.mem.rd32(ea - 4) : 0;
        for (const uint32_t unit : {4u, 8u, 16u}) {
            const uint32_t up = (0u - p.ea) & (unit - 1);
            if (in == up || (in == up + 16 && many && many <= 1024)) return in;
        }
        return 0;
    }
    // "R+23C+424": a place in an object counts from where the object begins ("-4": before it).
    std::string path(int i) const
    {
        const Found& f = list[(size_t)i];
        if (f.from < 0) return f.root ? f.root : "?";
        const uint32_t s = list[(size_t)f.from].start;
        char b[16];
        snprintf(b, sizeof b, f.off < s ? "+-%X" : "+%X", f.off < s ? s - f.off : f.off - s);
        return path(f.from) + b;
    }
    std::unordered_map<uint32_t, int> where;       // a piece's address -> its place in the list
    int at(uint32_t piece_ea) const { const auto i = where.find(piece_ea); return i == where.end() ? -1 : i->second; }

    // One address: what it leads to goes on the list. follow: how far on from a nameless one.
    void enter(uint32_t ea, int follow, int from, uint32_t off, const char* root)
    {
        if (ea & 3u) return;
        const Piece p = heap.piece(ea);
        if (!p.bytes || !p.live) return;
        for (const uint32_t n : never) if (n == p.ea) return;
        std::string name = class_of(ea);           // an address in its middle: what the piece itself is
        for (uint32_t o = 0; name.empty() && o <= 16 && o + 4 <= p.bytes; o += 4) name = class_of(p.ea + o);
        const Rule* const r = name.empty() ? nullptr : rule(name);
        if (!root) {
            if (!name.empty() && !r) {
                bool known = false;
                for (const std::string& s : refused) known = known || s == name;
                if (!known && refused.size() < 200) refused.push_back(name);
                return;
            }
            if (name.empty() && follow < 0) return;
        }
        const int go = r && !root ? r->follow : follow;
        const int was = at(p.ea);
        if (was >= 0) {
            if (list[(size_t)was].follow >= go) return;
            list[(size_t)was].follow = go;
            todo.push_back(was);
            return;
        }
        if (p.bytes > (r || root ? max_named : max_piece) || all + p.bytes > max_all) { refused_big++; return; }
        Found f;
        f.ea = p.ea; f.bytes = p.bytes; f.at = ea; f.start = begin_of(p, ea); f.name = name; f.from = from; f.off = off; f.follow = go; f.root = root;
        list.push_back(f);
        const int i = (int)list.size() - 1;
        if (!skip.empty()) {
            const std::string w = path(i);
            for (const std::string& s : skip)
                if (s == w || (!name.empty() && s.find('+') == std::string::npos && name.find(s) != std::string::npos)) { list.pop_back(); return; }
        }
        where[p.ea] = i;
        all += p.bytes;
        todo.push_back(i);
    }
    std::vector<int> todo;                         // whose pointers are still to be followed
    void run()                                     // after the roots
    {
        for (size_t k = 0; k < todo.size(); k++) {
            const int i = todo[k];
            const uint32_t ea = list[(size_t)i].ea, bytes = list[(size_t)i].bytes;
            const int follow = list[(size_t)i].follow;
            if (follow > 0) for (uint32_t o = 0; o + 4 <= bytes; o += 4) enter(heap.mem.rd32(ea + o), follow - 1, i, o, nullptr);
        }
        todo.clear();
    }
};

}  // namespace gt5rw
