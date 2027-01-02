// test_rewind_heap.h - a made-up heap laid out like the game's own (runs of 8 KB pages, slabs with a bit for each free piece) and classes
// with names, for test_rewind.cpp and test_rewind_race.cpp. Before it: mem (rd32, rd16), Mem::at(ea, n), IMG and HEAP.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

static void wr32(uint32_t ea, uint32_t v) { uint8_t* p = Mem::at(ea, 4); if (!p) abort(); p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void wr16(uint32_t ea, uint32_t v) { uint8_t* p = Mem::at(ea, 2); if (!p) abort(); p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void wrf(uint32_t ea, float f) { uint32_t v; memcpy(&v, &f, 4); wr32(ea, v); }
static float rdf(uint32_t ea) { const uint32_t v = mem.rd32(ea); float f; memcpy(&f, &v, 4); return f; }

// A heap manager as the game's: runs of pages, slabs with a bit for each free piece.
struct FakeHeap {
    static constexpr uint32_t MGR = HEAP + 0x100, T = MGR + 0x25D0, RUNS = HEAP + 0x4000, RECS = HEAP + 0x10000, SIZES = IMG + 0x8000;
    struct Run { uint32_t first, last, what; };
    std::vector<Run> runs;
    uint32_t next_page = 64, next_rec = RECS;
    std::map<uint32_t, uint32_t> open;             // class -> record with room
    std::vector<uint32_t> size;
    FakeHeap()
    {
        for (uint32_t i = 0; i < 0x31; i++) size.push_back(4 * (i + 1));
        for (uint32_t i = 0x31, z = 0xD0; i < 88; i++) { size.push_back(z); z = std::min(0x1FF8u - (87 - i - 1) * 8, (z + z / 8 + 6) & ~3u); if (z <= size.back()) z = size.back() + 8; }
        for (uint32_t i = 0; i < 88; i++) wr16(SIZES + 2 * i, size[i]);
        wr32(T + 4, HEAP + 0xF0); wr32(HEAP + 0xF0, HEAP);
        runs.push_back({ 0, 63, 0 });              // its own tables
        write();
    }
    void write()
    {
        wr32(T + 12, (uint32_t)runs.size() + 1);
        for (uint32_t k = 0; k <= runs.size(); k++) {
            const uint32_t tab = RUNS + (k >> 9) * 0x1000;
            wr32(T + 16 + (k >> 9) * 4, tab);
            const Run r = k < runs.size() ? runs[k] : Run{ next_page, 0xFFFF, 0xFFFFFFFFu };
            wr32(tab + (k & 511) * 8, r.first << 16 | (r.last & 0xFFFFu));
            wr32(tab + (k & 511) * 8 + 4, r.what);
        }
    }
    uint32_t alloc(uint32_t n)
    {
        if (n >= 0x2000) {
            const uint32_t pages = (n + 0x1FFF) >> 13, p = next_page;
            runs.push_back({ p, p + pages - 1, 0 });
            next_page += pages;
            write();
            return HEAP + (p << 13);
        }
        // A size that is a multiple of 16 (or 8) gets an address that is one: up to 12 bytes into its piece if the piece's isn't.
        const uint32_t unit = !(n & 15) ? 16 : !(n & 7) ? 8 : 4;
        uint32_t c = 0;
        while (size[c] < n) c++;
        if (((size[c] + unit - 1) & ~(unit - 1)) != size[c] && n + unit > size[c] + 4) while (size[c] < n + unit - 4) c++;
        uint32_t rec = open.count(c) ? open[c] : 0;
        if (rec) { const uint32_t e = take(rec, c); if (e) return (e + unit - 1) & ~(unit - 1); }
        rec = next_rec; next_rec += 0x140;
        const uint32_t many = std::min(0x2000u / size[c], 2048u), bits = rec + 0x20;
        wr32(rec + 8, next_page); wr16(rec + 12, c); wr16(rec + 14, 0); wr32(rec + 16, bits); wr32(rec + 20, many);
        for (uint32_t i = 0; i < many; i++) set(bits, i, true);
        runs.push_back({ next_page, next_page, rec });
        next_page++;
        open[c] = rec;
        write();
        return (take(rec, c) + unit - 1) & ~(unit - 1);
    }
    static void set(uint32_t bits, uint32_t i, bool f)
    {
        const uint32_t a = bits + (i >> 6) * 8 + ((i & 32) ? 0 : 4), v = mem.rd32(a);
        wr32(a, f ? v | 1u << (i & 31) : v & ~(1u << (i & 31)));
    }
    uint32_t take(uint32_t rec, uint32_t c)
    {
        const uint32_t many = mem.rd32(rec + 20), bits = mem.rd32(rec + 16);
        for (uint32_t i = 0; i < many; i++) {
            const uint32_t a = bits + (i >> 6) * 8 + ((i & 32) ? 0 : 4);
            if (!(mem.rd32(a) >> (i & 31) & 1)) continue;
            set(bits, i, false);
            return HEAP + (mem.rd32(rec + 8) << 13) + i * size[c];
        }
        return 0;
    }
    void free(uint32_t ea)
    {
        const uint32_t page = (ea - HEAP) >> 13;
        for (size_t k = 0; k < runs.size(); k++) {
            const Run r = runs[k];
            if (page < r.first || page > r.last) continue;
            if (!r.what) { runs[k].what = 0xFFFFFFFFu; write(); return; }
            set(mem.rd32(r.what + 16), (ea & 0x1FFF) / size[mem.rd16(r.what + 12)], true);
            return;
        }
    }
};

static uint32_t img_next = IMG + 0x10000;
static uint32_t make_class(const char* name)       // returns what an object's first word is
{
    const uint32_t s = img_next;
    for (const char* c = name; ; c++) { *Mem::at(img_next++, 1) = (uint8_t)*c; if (!*c) break; }
    img_next = (img_next + 3) & ~3u;
    const uint32_t ti = img_next;
    wr32(ti, IMG + 0x40); wr32(ti + 4, s);
    const uint32_t vt = ti + 16;
    wr32(vt - 8, 0); wr32(vt - 4, ti); wr32(vt, IMG + 0x80);
    img_next = vt + 32;
    return vt;
}
