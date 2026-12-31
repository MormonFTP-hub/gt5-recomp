// The small pictures of a car from the older games, out of its model file (MDL3) as it lies on the disc: which there are, where, what they are
// called for the renderers, and which belong together. Free of the game and of Windows. Every number of the file is checked before it is used.
//
// Such a picture is known by its name in the file ("/ps3tex/": all of the older games' cars have it, none of the new ones), and has no smaller
// versions. The format is written down in wip_v0102/deck1221/sixty/own3d/DESIGN.md.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <utility>
#include <vector>

#include "gt5_skin.h"
#include "gt5_skin_bc7.h"

namespace skin {

struct Old {
    uint32_t at = 0, bytes = 0;      // its largest version in the file
    uint8_t format = 0;              // as the card gets it: 0x86 DXT1, 0x88 DXT5 (0x20: no swizzle, means nothing for these)
    int w = 0, h = 0;
};
struct Car { std::vector<Old> pic; std::vector<std::vector<int>> together; };     // together: used by one surface, one size: drawn as one

struct Bytes {
    const uint8_t* p; size_t n;
    bool has(uint64_t at, uint64_t len) const { return at <= n && len <= n - at; }
    uint32_t u32(uint64_t at) const { return has(at, 4) ? (uint32_t)p[at] << 24 | p[at + 1] << 16 | p[at + 2] << 8 | p[at + 3] : 0; }
    uint32_t u16(uint64_t at) const { return has(at, 2) ? (uint32_t)p[at] << 8 | p[at + 1] : 0; }
    bool says(uint64_t at, const char* what) const          // the text at `at` holds it
    {
        if (at >= n) return false;
        const size_t most = std::min<size_t>(n - at, 400), k = strlen(what), len = strnlen((const char*)p + at, most);
        for (size_t i = 0; i + k <= len; i++) if (!memcmp(p + at + i, what, k)) return true;
        return false;
    }
};

// false: not a car of the older games (or nothing in it to make sharper). Quick: the loading threads ask it for every file.
static inline bool read_car(const uint8_t* file, size_t size, Car& car)
{
    car = Car();
    const Bytes d{ file, size };
    if (size < 0x100 || memcmp(file, "MDL3", 4)) return false;
    const uint32_t m = d.u32(0x44), t = d.u32(0x48);
    if (!m || !t || !d.has(m, 0x18) || !d.has(t, 0x20)) return false;
    const uint32_t surfaces = d.u16(m), uses = d.u16(m + 6), A = d.u32(m + 8), D = d.u32(m + 0x14), pictures = d.u32(t + 0x14), T = d.u32(t + 0x1C);
    if (!surfaces || !uses || !pictures || pictures > 4096 || !d.has(A, 0x34ull * surfaces) || !d.has(D, 0x44ull * uses) || !d.has(T, 0x20ull * pictures)) return false;
    std::vector<int> mine(pictures, -1);                     // its place in car.pic, -1 not one of these
    bool any = false;
    for (uint32_t i = 0; i < uses; i++) {
        const uint64_t u = D + 0x44ull * i;
        const uint32_t k = d.u32(u + 0x38);
        if (k >= pictures || mine[k] != -1) continue;
        const uint8_t* e = file + T + 0x20ull * k;
        const uint32_t f = e[9] & 0x9F, w = d.u16(T + 0x20ull * k + 12), h = d.u16(T + 0x20ull * k + 14), at = d.u32(T + 0x20ull * k);
        if ((f != 0x86 && f != 0x88) || e[10] > 1 || w < 8 || h < 8 || w > 1024 || h > 1024 || (w & 3) || (h & 3)) continue;
        const uint32_t bytes = w / 4 * (h / 4) * (f == 0x86 ? 8 : 16);
        if (!d.has(at, bytes) || !d.says(d.u32(u + 0x40), "/ps3tex/")) continue;
        mine[k] = -2;
        any = true;
    }
    if (!any) return false;
    for (uint32_t i = 0; i < surfaces; i++) {
        const uint64_t r = A + 0x34ull * i;
        const uint32_t n = d.u16(r + 0xA), l = d.u32(r + 0xC);
        if (!n || !d.has(l, 8ull * n)) continue;
        std::map<std::pair<int, int>, std::vector<int>> by;
        for (uint32_t j = 0; j < n; j++) {
            const uint32_t u = d.u32(l + 8ull * j + 4);
            if (u >= uses) continue;                         // a mark for "no picture"
            const uint32_t k = d.u32(D + 0x44ull * u + 0x38);
            if (k >= pictures || mine[k] != -2) continue;
            const uint64_t e = T + 0x20ull * k;
            Old o;
            o.at = d.u32(e);
            o.format = file[e + 9];
            o.w = (int)d.u16(e + 12);
            o.h = (int)d.u16(e + 14);
            o.bytes = (uint32_t)(o.w / 4 * (o.h / 4) * ((o.format & 0x9F) == 0x86 ? 8 : 16));
            mine[k] = (int)car.pic.size();
            by[{ o.w, o.h }].push_back(mine[k]);
            car.pic.push_back(o);
        }
        for (auto& q : by) car.together.push_back(q.second);
    }
    return !car.pic.empty();
}

// DXT1 and DXT5 into 8 bits a part. parts 3: it has no see-through point
static inline void open_old(const uint8_t* s, int format, int w, int h, Picture& out)
{
    out.w = w; out.h = h; out.parts = 3;
    out.p.assign((size_t)w * h * 4, 255);
    const bool one = (format & 0x9F) == 0x86;
    for (int by = 0; by < h; by += 4) for (int bx = 0; bx < w; bx += 4, s += one ? 8 : 16) {
        const uint8_t* c = one ? s : s + 8;
        int a[8], k[4][4];
        uint64_t steps = 0;
        if (!one) {
            a[0] = s[0]; a[1] = s[1];
            for (int i = 1; i < 7; i++) a[i + 1] = a[0] > a[1] ? ((7 - i) * a[0] + i * a[1]) / 7 : i < 5 ? ((5 - i) * a[0] + i * a[1]) / 5 : i == 5 ? 0 : 255;
            for (int i = 0; i < 6; i++) steps |= (uint64_t)s[2 + i] << 8 * i;
        }
        const uint32_t c0 = c[0] | c[1] << 8, c1 = c[2] | c[3] << 8, b = c[4] | c[5] << 8 | c[6] << 16 | (uint32_t)c[7] << 24;
        for (int i = 0; i < 2; i++) {
            const uint32_t v = i ? c1 : c0, r = v >> 11, g = v >> 5 & 63, l = v & 31;
            k[i][0] = (int)(r << 3 | r >> 2); k[i][1] = (int)(g << 2 | g >> 4); k[i][2] = (int)(l << 3 | l >> 2); k[i][3] = 255;
        }
        const bool four = !one || c0 > c1;
        for (int j = 0; j < 3; j++) { k[2][j] = four ? (2 * k[0][j] + k[1][j]) / 3 : (k[0][j] + k[1][j]) / 2; k[3][j] = four ? (k[0][j] + 2 * k[1][j]) / 3 : 0; }
        k[2][3] = 255; k[3][3] = four ? 255 : 0;
        for (int i = 0; i < 16; i++) {
            uint8_t* z = &out.p[((size_t)(by + (i >> 2)) * w + bx + (i & 3)) * 4];
            const int* q = k[b >> 2 * i & 3];
            for (int j = 0; j < 3; j++) z[j] = (uint8_t)q[j];
            z[3] = (uint8_t)(one ? q[3] : a[steps >> 3 * i & 7]);
            if (z[3] < 255) out.parts = 4;
        }
    }
}

// How many versions a new picture is kept in: its own size, the old one's, and two smaller ones, so that a car far away doesn't flicker.
static inline int levels_for(int w, int h, int scale)
{
    int n = 1;
    for (int W = w * scale, H = h * scale; W > std::max(w / 4, 4) && H > std::max(h / 4, 4) && !(W & 7) && !(H & 7); W /= 2, H /= 2) n++;
    return n;
}
static inline size_t bytes_for(int w, int h, int scale)
{
    size_t z = 0;
    for (int k = levels_for(w, h, scale), W = w * scale, H = h * scale; k > 0; k--, W /= 2, H /= 2) z += bc7_size(W, H);
    return z;
}

} // namespace skin
