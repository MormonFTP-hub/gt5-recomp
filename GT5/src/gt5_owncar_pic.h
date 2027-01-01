// gt5_owncar_pic.h - the small pictures of an own car (gt5_owncar.cpp): a PNG made into a picture of the game.
//
//   thumb.png   the car in the dealership's and Arcade's lists:   car/thumbnail_M/<label> and <label>_<colour>, 192 x 108
//   badge.png   its maker:                                       piece/tunner_logo_{S,M,L}/<maker>.img, 100 x 56, 192 x 108, 384 x 216
//
// The game's file ("TXS3", big-endian): 0x100 bytes that say what it is, then the picture in 4 x 4 blocks (DXT5, as in a .dds), 3 more
// bytes. Any size of PNG goes in: it is fitted whole, what stays free at the sides is clear. Tests: linux/test_owncar.cpp.
#pragma once
#include <math.h>

#include <memory>

#include "gt5_inflate.h"
#include "gt5_owncar.h"

namespace owncar {

struct Picture { int w = 0, h = 0; Bytes px; };                   // r, g, b, how solid

// false: *why says what is wrong with the file. Everything a paint program writes but interlaced ones.
inline bool read_png(const Bytes& f, Picture* o, const char** why)
{
    static const uint8_t kHead[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    *why = "isn't a PNG";
    if (f.size() < 57 || memcmp(f.data(), kHead, 8) != 0) return false;
    uint32_t w = 0, h = 0;
    int depth = 0, kind = 0;
    Bytes packed, colours, solid;
    bool end = false;
    for (size_t p = 8; !end && p + 12 <= f.size();) {
        const uint32_t n = be32(&f[p]);
        if (n > f.size() - p - 12) { *why = "is cut off"; return false; }
        const uint8_t *const what = &f[p + 4], *const d = &f[p + 8];
        if (!memcmp(what, "IHDR", 4) && n == 13) {
            w = be32(d); h = be32(d + 4); depth = d[8]; kind = d[9];
            if (d[10] || d[11] || d[12] > 1) return false;
            if (d[12]) { *why = "is interlaced: save it without that"; return false; }
        } else if (!memcmp(what, "PLTE", 4)) colours.assign(d, d + n);
        else if (!memcmp(what, "tRNS", 4)) solid.assign(d, d + n);
        else if (!memcmp(what, "IDAT", 4)) packed.insert(packed.end(), d, d + n);
        else if (!memcmp(what, "IEND", 4)) end = true;
        p += 12 + (size_t)n;
    }
    if (!w || !h || w > 4096 || h > 4096) { *why = "is empty or larger than 4096 x 4096"; return false; }
    const int parts = kind == 0 || kind == 3 ? 1 : kind == 4 ? 2 : kind == 2 ? 3 : kind == 6 ? 4 : 0;
    const bool plain = kind == 0 || kind == 3;
    *why = "is damaged";
    if (!parts || !(depth == 8 || (depth == 16 && kind != 3) || (plain && (depth == 1 || depth == 2 || depth == 4))) || packed.size() < 6) return false;
    const size_t line = ((size_t)w * (size_t)(parts * depth) + 7) / 8, unit = (size_t)std::max(1, parts * depth / 8);
    Bytes raw((line + 1) * h);
    const std::unique_ptr<gt5_inflate> z(new gt5_inflate);
    if (z->run(&packed[2], packed.size() - 2, raw.data(), raw.size()) != (long long)raw.size()) return false;
    for (uint32_t y = 0; y < h; y++) {                            // each line is written as its difference to what is left of and above it
        uint8_t* const r = &raw[(line + 1) * y + 1];
        const uint8_t* const up = y ? r - (line + 1) : nullptr;
        const int how = r[-1];
        if (how > 4) return false;
        for (size_t i = 0; i < line; i++) {
            const int a = i >= unit ? r[i - unit] : 0, b = up ? up[i] : 0, c = up && i >= unit ? up[i - unit] : 0;
            const int pa = abs(b - c), pb = abs(a - c), pc = abs(a + b - 2 * c);
            r[i] = (uint8_t)(r[i] + (how == 1 ? a : how == 2 ? b : how == 3 ? (a + b) / 2 : how == 4 ? (pa <= pb && pa <= pc ? a : pb <= pc ? b : c) : 0));
        }
    }
    o->w = (int)w;
    o->h = (int)h;
    o->px.assign((size_t)w * h * 4, 255);
    const int most = depth < 8 ? (1 << depth) - 1 : 255;
    for (uint32_t y = 0; y < h; y++) for (uint32_t x = 0; x < w; x++) {
        const uint8_t* const r = &raw[(line + 1) * y + 1];
        uint8_t* const q = &o->px[((size_t)y * w + x) * 4];
        const auto at = [&](int k) { return (int)r[((size_t)x * (size_t)parts + (size_t)k) * (size_t)(depth / 8)]; };
        if (plain) {
            const int v = depth == 8 ? r[x] : depth == 16 ? at(0) : r[(size_t)x * (size_t)depth / 8] >> (8 - depth - (int)(x * (uint32_t)depth & 7)) & most;
            if (kind == 3) {
                if ((size_t)v * 3 + 3 > colours.size()) return false;
                memcpy(q, &colours[(size_t)v * 3], 3);
                if ((size_t)v < solid.size()) q[3] = solid[(size_t)v];
            } else q[0] = q[1] = q[2] = (uint8_t)(v * 255 / most);
        } else if (parts == 2) { q[0] = q[1] = q[2] = (uint8_t)at(0); q[3] = (uint8_t)at(1); }
        else for (int k = 0; k < parts; k++) q[k] = (uint8_t)at(k);
    }
    return true;
}

// The whole picture in w x h, in the middle, its shape kept.
inline Picture fitted(const Picture& s, int w, int h)
{
    Picture o;
    o.w = w; o.h = h;
    o.px.assign((size_t)w * (size_t)h * 4, 0);
    const double k = std::max((double)s.w / w, (double)s.h / h), reach = std::max(1.0, k);       // pixels of the source for one here
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const double cx = (x + 0.5 - w / 2.0) * k + s.w / 2.0, cy = (y + 0.5 - h / 2.0) * k + s.h / 2.0;
        if (cx < 0 || cy < 0 || cx > s.w || cy > s.h) continue;
        double sum[4] = {}, all = 0;
        for (int v = (int)floor(cy - reach); v <= (int)(cy + reach); v++) for (int u = (int)floor(cx - reach); u <= (int)(cx + reach); u++) {
            const double g = (1 - fabs(u + 0.5 - cx) / reach) * (1 - fabs(v + 0.5 - cy) / reach);
            if (fabs(u + 0.5 - cx) >= reach || fabs(v + 0.5 - cy) >= reach) continue;
            all += g;
            if (u < 0 || v < 0 || u >= s.w || v >= s.h) continue;
            const uint8_t* const p = &s.px[((size_t)v * (size_t)s.w + (size_t)u) * 4];
            for (int c = 0; c < 3; c++) sum[c] += g * p[3] * p[c];
            sum[3] += g * p[3];
        }
        uint8_t* const q = &o.px[((size_t)y * (size_t)w + (size_t)x) * 4];
        if (sum[3] > 0) for (int c = 0; c < 3; c++) q[c] = (uint8_t)std::min(255.0, sum[c] / sum[3] + 0.5);
        if (all > 0) q[3] = (uint8_t)std::min(255.0, sum[3] / all + 0.5);
    }
    return o;
}

// 16 pixels -> 16 bytes: two solidities and an index of 3 bits each, two colours of 5:6:5 and an index of 2 bits each.
inline void dxt5(const uint8_t px[64], uint8_t o[16])
{
    int lo = 255, hi = 0;
    for (int i = 0; i < 16; i++) { lo = std::min(lo, (int)px[4 * i + 3]); hi = std::max(hi, (int)px[4 * i + 3]); }
    o[0] = (uint8_t)hi; o[1] = (uint8_t)lo;
    uint64_t bits = 0;
    for (int i = 0; i < 16 && hi > lo; i++) {
        const int s = ((px[4 * i + 3] - lo) * 14 + (hi - lo)) / (2 * (hi - lo));                 // 7: the first, 0: the second
        bits |= (uint64_t)(s == 7 ? 0 : s == 0 ? 1 : 8 - s) << 3 * i;
    }
    for (int i = 0; i < 6; i++) o[2 + i] = (uint8_t)(bits >> 8 * i);
    double mid[3] = {}, n = 0, v[3] = {}, m[6] = {};
    for (int i = 0; i < 16; i++) if (px[4 * i + 3]) { n++; for (int c = 0; c < 3; c++) mid[c] += px[4 * i + c]; }
    for (double& c : mid) c /= std::max(1.0, n);
    for (int i = 0; i < 16; i++) if (px[4 * i + 3]) {
        double d[3];
        for (int c = 0; c < 3; c++) { d[c] = px[4 * i + c] - mid[c]; v[c] = std::max(v[c], fabs(d[c])); }
        m[0] += d[0] * d[0]; m[1] += d[0] * d[1]; m[2] += d[0] * d[2]; m[3] += d[1] * d[1]; m[4] += d[1] * d[2]; m[5] += d[2] * d[2];
    }
    for (int k = 0; k < 8; k++) {                                 // the direction the colours lie in
        const double t[3] = {m[0] * v[0] + m[1] * v[1] + m[2] * v[2], m[1] * v[0] + m[3] * v[1] + m[4] * v[2], m[2] * v[0] + m[4] * v[1] + m[5] * v[2]};
        const double l = std::max({fabs(t[0]), fabs(t[1]), fabs(t[2])});
        if (l < 1e-9) break;
        for (int c = 0; c < 3; c++) v[c] = t[c] / l;
    }
    const double len = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    double a = 0, b = 0;
    for (int i = 0; i < 16 && len > 1e-9; i++) if (px[4 * i + 3]) {
        const double t = ((px[4 * i] - mid[0]) * v[0] + (px[4 * i + 1] - mid[1]) * v[1] + (px[4 * i + 2] - mid[2]) * v[2]) / len;
        a = std::max(a, t); b = std::min(b, t);
    }
    int e[2] = {};
    double pal[4][3];
    for (int k = 0; k < 2; k++) {
        int q[3];
        for (int c = 0; c < 3; c++) {
            const int top = c == 1 ? 63 : 31;
            q[c] = (int)held((mid[c] + (k ? b : a) * v[c]) * top / 255 + 0.5, 0, top);
            pal[k][c] = c == 1 ? q[c] << 2 | q[c] >> 4 : q[c] << 3 | q[c] >> 2;
        }
        e[k] = q[0] << 11 | q[1] << 5 | q[2];
    }
    for (int c = 0; c < 3; c++) { pal[2][c] = (2 * pal[0][c] + pal[1][c]) / 3; pal[3][c] = (pal[0][c] + 2 * pal[1][c]) / 3; }
    uint32_t pick = 0;
    for (int i = 0; i < 16; i++) {
        int best = 0;
        double least = 1e30;
        for (int k = 0; k < 4; k++) { double d = 0; for (int c = 0; c < 3; c++) d += (px[4 * i + c] - pal[k][c]) * (px[4 * i + c] - pal[k][c]); if (d < least) { least = d; best = k; } }
        pick |= (uint32_t)best << 2 * i;
    }
    o[8] = (uint8_t)e[0]; o[9] = (uint8_t)(e[0] >> 8); o[10] = (uint8_t)e[1]; o[11] = (uint8_t)(e[1] >> 8);
    for (int i = 0; i < 4; i++) o[12 + i] = (uint8_t)(pick >> 8 * i);
}

// The file as the game has them. car: a car's picture, else a badge's (another way of filtering, as in the game's own).
inline Bytes game_picture(const Picture& p, bool car)
{
    const int bw = (p.w + 3) / 4, bh = (p.h + 3) / 4;
    const uint32_t size = (uint32_t)(bw * bh * 16);
    Bytes o(0x100 + (size_t)size + 3, 0);
    const auto put = [&o](size_t at, uint32_t v) { w32(&o[at], v); };
    const uint32_t shape = (uint32_t)p.w << 16 | (uint32_t)p.h;
    memcpy(&o[0], "TXS3", 4);
    put(0x04, (uint32_t)o.size()); put(0x0C, (uint32_t)o.size() - 1); put(0x14, 0x00010001); put(0x18, 0x40); put(0x1C, 0x84);
    put(0x40, 0x1A00); put(0x48, 0x0001A82A); put(0x4C, car ? 0x00050505 : 0x00030303); put(0x50, 0x80078000); put(0x54, 0xAAE4); put(0x58, 0x02022000); put(0x5C, shape);
    put(0x64, 0x1840); put(0x68, 0x00100000u | (uint32_t)p.w * 4);
    put(0x84, 0x100); put(0x88, size); put(0x8C, 0x02A80102); put(0x90, shape); put(0x94, 0x00010000);
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
        uint8_t b[64];
        for (int i = 0; i < 16; i++) memcpy(b + 4 * i, &p.px[((size_t)std::min(p.h - 1, 4 * y + i / 4) * (size_t)p.w + (size_t)std::min(p.w - 1, 4 * x + i % 4)) * 4], 4);
        dxt5(b, &o[0x100 + (size_t)(y * bw + x) * 16]);
    }
    return o;
}

// A maker without a badge.png: its first letters on a plain plate.
inline Picture plain_badge(const std::string& maker)
{
    static const uint8_t font[36][7] = {
        {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
        {14, 17, 16, 23, 17, 17, 14}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14},     {7, 2, 2, 2, 2, 18, 12},      {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
        {17, 27, 21, 21, 17, 17, 17}, {17, 17, 25, 21, 19, 17, 17}, {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
        {15, 16, 16, 14, 1, 1, 30},   {31, 4, 4, 4, 4, 4, 4},      {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},  {17, 17, 17, 21, 21, 27, 17}, {17, 17, 10, 4, 10, 17, 17},
        {17, 17, 10, 4, 4, 4, 4},     {31, 1, 2, 4, 8, 16, 31},    {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},      {14, 17, 1, 2, 4, 8, 31},     {31, 2, 4, 2, 1, 17, 14},
        {2, 6, 10, 18, 31, 2, 2},     {31, 16, 30, 1, 1, 17, 14},  {6, 8, 16, 30, 17, 17, 14},   {31, 1, 2, 4, 8, 8, 8},       {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12}};
    std::vector<int> letters;
    bool start = true;
    for (char c : low(maker)) {
        const int g = c >= 'a' && c <= 'z' ? c - 'a' : c >= '0' && c <= '9' ? c - '0' + 26 : -1;
        if (g >= 0 && start && letters.size() < 3) letters.push_back(g);
        start = g < 0;
    }
    Picture o;
    o.w = 384; o.h = 216;
    o.px.assign((size_t)o.w * (size_t)o.h * 4, 0);
    const double cell = 14, wide = letters.empty() ? 0 : (double)letters.size() * 6 - 1;         // a letter's points; 5 x 7 of them, one between
    const auto soft = [](double v) { return held(v + 0.5, 0, 1); };
    for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) {
        const double px = x + 0.5 - 192, py = y + 0.5 - 108, dx = std::max(0.0, fabs(px) - 130), dy = std::max(0.0, fabs(py) - 58), edge = 34 - sqrt(dx * dx + dy * dy);
        const double plate = soft(edge), rim = plate * soft(6 - edge);
        const double u = px / cell + wide / 2 - 0.5, v = py / cell + 3.5 - 0.5;                    // between the middles of the letters' points
        const auto point = [&](int i, int j) { if (i < 0 || j < 0 || j > 6 || i >= (int)letters.size() * 6 || i % 6 == 5) return 0.0; return (double)(font[letters[(size_t)i / 6]][j] >> (4 - i % 6) & 1); };
        const int i = (int)floor(u), j = (int)floor(v);
        const double fu = u - i, fv = v - j, t = (point(i, j) * (1 - fu) + point(i + 1, j) * fu) * (1 - fv) + (point(i, j + 1) * (1 - fu) + point(i + 1, j + 1) * fu) * fv;
        const double ink = held((t - 0.42) * 7 + 0.5, 0, 1), light = std::max(ink, rim * 0.7);
        uint8_t* const q = &o.px[((size_t)y * (size_t)o.w + (size_t)x) * 4];
        for (int c = 0; c < 3; c++) q[c] = (uint8_t)(34 + c * 5 + light * (232 - 34 - c * 5));
        q[3] = (uint8_t)(plate * 255 + 0.5);
    }
    return o;
}

}  // namespace owncar
