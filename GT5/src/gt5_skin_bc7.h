// Pictures packed for the graphics card: BC7, only its mode 6 (one pair of colours with alpha a block, sixteen steps between them).
// That fits what gt5_skin.h draws: at four times the size a block of 4 x 4 points is one old point, so it holds one colour or one border.
// A mask is kept exact in one thing: many parts of a car are drawn wherever it is more than 0 (others from a quarter on), so what is empty comes
// out as 0 and what isn't as more. Colour and mask share their lowest bit in a block: left to itself, an odd colour would fill the hole.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace skin {

static inline void bc7_block(const uint8_t* rgba, int stride, uint8_t* out)     // 16 bytes
{
    static const int W[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };
    float p[16][4], m[4] = { 0, 0, 0, 0 }; int lo[4] = { 255, 255, 255, 255 }, hi[4] = { 0, 0, 0, 0 };
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) for (int c = 0; c < 4; c++) { const int v = rgba[y * stride + 4 * x + c]; p[y * 4 + x][c] = (float)v; m[c] += v; lo[c] = std::min(lo[c], v); hi[c] = std::max(hi[c], v); }
    float e[2][4]; bool one = true; for (int c = 0; c < 4; c++) { m[c] *= 1.0f / 16; one &= hi[c] - lo[c] < 1; }
    if (one) { for (int c = 0; c < 4; c++) e[0][c] = e[1][c] = m[c]; }
    else {
        // the way the colours spread: a few rounds towards the longest axis
        float C[10] = { 0 }; for (int i = 0; i < 16; i++) { float d[4]; for (int c = 0; c < 4; c++) d[c] = p[i][c] - m[c]; int k = 0; for (int a = 0; a < 4; a++) for (int b = a; b < 4; b++) C[k++] += d[a] * d[b]; }
        float v[4]; for (int c = 0; c < 4; c++) v[c] = (float)(hi[c] - lo[c]); { const float a = C[1], b = C[2], c3 = C[3]; int big = 0; const float dg[4] = { C[0], C[4], C[7], C[9] }; for (int c = 1; c < 4; c++) if (dg[c] > dg[big]) big = c; const float r[4][4] = { { C[0], a, b, c3 }, { a, C[4], C[5], C[6] }, { b, C[5], C[7], C[8] }, { c3, C[6], C[8], C[9] } }; for (int c = 0; c < 4; c++) v[c] = r[big][c]; for (int k = 0; k < 4; k++) { float q[4], l = 0; for (int x = 0; x < 4; x++) { q[x] = r[x][0] * v[0] + r[x][1] * v[1] + r[x][2] * v[2] + r[x][3] * v[3]; l = std::max(l, std::fabs(q[x])); } if (l < 1e-6f) break; for (int c = 0; c < 4; c++) v[c] = q[c] / l; } }
        float l = 0; for (float x : v) l += x * x; l = 1 / std::sqrt(l + 1e-12f); for (float& x : v) x *= l;
        float t0 = 1e9f, t1 = -1e9f; for (int i = 0; i < 16; i++) { float t = 0; for (int c = 0; c < 4; c++) t += (p[i][c] - m[c]) * v[c]; t0 = std::min(t0, t); t1 = std::max(t1, t); }
        for (int c = 0; c < 4; c++) { e[0][c] = std::min(std::max(m[c] + v[c] * t0, 0.0f), 255.0f); e[1][c] = std::min(std::max(m[c] + v[c] * t1, 0.0f), 255.0f); }
    }
    int q[2][4], pb[2], full[2][4], idx[16]; const bool some = lo[3] == 0, all = hi[3] == 0; const int empty = !some ? -1 : e[0][3] <= e[1][3] ? 0 : 1;      // the end that stands for "empty"
    auto fix = [&]() { for (int k = 0; k < 2; k++) { const bool none = all || k == empty; e[k][3] = none ? 0 : std::max(e[k][3], some ? 8.0f : 1.0f); float best = 1e9f; for (int b = 0; b < (none ? 1 : 2); b++) { float er = 0; int t[4]; for (int c = 0; c < 4; c++) { t[c] = std::min(std::max((int)std::lround((e[k][c] - b) * 0.5f), c == 3 && !none && !b ? 1 : 0), 127); const float d = (float)(t[c] * 2 + b) - e[k][c]; er += d * d; } if (er < best) { best = er; pb[k] = b; for (int c = 0; c < 4; c++) { q[k][c] = t[c]; full[k][c] = t[c] * 2 + b; } } } } };
    auto pick = [&]() { float d[4], l = 0; for (int c = 0; c < 4; c++) { d[c] = (float)(full[1][c] - full[0][c]); l += d[c] * d[c]; } float er = 0; for (int i = 0; i < 16; i++) { float t = 0; for (int c = 0; c < 4; c++) t += (p[i][c] - full[0][c]) * d[c]; int k = l > 0 ? std::min(std::max((int)std::lround(t / l * 15), 0), 15) : 0; if (some && !all) { const int z = empty ? 15 : 0; if (p[i][3] == 0) k = z; else if (k == z) k = empty ? 14 : 1; } idx[i] = k; for (int c = 0; c < 4; c++) { const float z = full[0][c] + d[c] * W[k] / 64.0f - p[i][c]; er += z * z; } } return er; };
    fix(); float er = pick();
    if (!one && er > 16 * 4) {                                      // once more, with the best pair for the steps chosen
        float aa = 0, ab = 0, bb = 0, xa[4] = { 0 }, xb[4] = { 0 }; for (int i = 0; i < 16; i++) { const float b = W[idx[i]] / 64.0f, a = 1 - b; aa += a * a; ab += a * b; bb += b * b; for (int c = 0; c < 4; c++) { xa[c] += a * p[i][c]; xb[c] += b * p[i][c]; } }
        const float D = aa * bb - ab * ab; if (std::fabs(D) > 1e-3f) { int q0[2][4], p0[2], f0[2][4], i0[16]; memcpy(q0, q, sizeof q); memcpy(p0, pb, sizeof pb); memcpy(f0, full, sizeof full); memcpy(i0, idx, sizeof idx); for (int c = 0; c < 4; c++) { e[0][c] = std::min(std::max((xa[c] * bb - xb[c] * ab) / D, 0.0f), 255.0f); e[1][c] = std::min(std::max((xb[c] * aa - xa[c] * ab) / D, 0.0f), 255.0f); } fix(); if (pick() > er) { memcpy(q, q0, sizeof q); memcpy(pb, p0, sizeof pb); memcpy(full, f0, sizeof full); memcpy(idx, i0, sizeof idx); } }
    }
    // the other two limits parts are cut at, a quarter and 0.3: a point just above one must not fall under it by the rounding (black specks), or the other way
    if (lo[3] < 90 && hi[3] > 0) for (int limit : { 76, 64 }) {               // the more common one last
        int up = 0, down = 0; for (int i = 0; i < 16; i++) { const int v = (full[0][3] * (64 - W[idx[i]]) + full[1][3] * W[idx[i]] + 32) >> 6; if (p[i][3] > limit) up = std::max(up, limit + 1 - v); else if (p[i][3] > 0) down = std::max(down, v - limit); }
        if ((up > 0) == (down > 0)) continue; const int by = up > 0 ? (up + 1) / 2 : -((down + 1) / 2);
        for (int k = 0; k < 2; k++) if (k != empty) { q[k][3] = std::min(std::max(q[k][3] + by, 1), 127); full[k][3] = q[k][3] * 2 + pb[k]; }
    }
    if (idx[0] > 7) { for (int c = 0; c < 4; c++) std::swap(q[0][c], q[1][c]); std::swap(pb[0], pb[1]); for (int& k : idx) k = 15 - k; }        // the first point's step has three bits only
    uint64_t w[2] = { 0, 0 }; int at = 0; auto put = [&](uint64_t v, int n) { w[at >> 6] |= v << (at & 63); if ((at & 63) + n > 64) w[1] |= v >> (64 - (at & 63)); at += n; };
    put(64, 7); for (int c = 0; c < 4; c++) { put(q[0][c], 7); put(q[1][c], 7); } put(pb[0], 1); put(pb[1], 1); put(idx[0], 3); for (int i = 1; i < 16; i++) put(idx[i], 4);
    memcpy(out, w, 16);
}

static inline size_t bc7_size(int w, int h) { return (size_t)((w + 3) / 4) * ((h + 3) / 4) * 16; }
static inline void bc7(const uint8_t* rgba, int w, int h, uint8_t* out)
{
    for (int y = 0; y < h; y += 4) for (int x = 0; x < w; x += 4, out += 16) {
        if (x + 4 <= w && y + 4 <= h) { bc7_block(rgba + ((size_t)y * w + x) * 4, w * 4, out); continue; }
        uint8_t t[64]; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) memcpy(t + (j * 4 + i) * 4, rgba + ((size_t)std::min(y + j, h - 1) * w + std::min(x + i, w - 1)) * 4, 4); bc7_block(t, 16, out);
    }
}

// One step smaller. In a mask with holes (`holes`) a point is a hole when most of its four are, and otherwise the middle of those that are
// not: the game leaves out what is under a quarter, and the thin dull frame of a window (0.27) beside a hole would fall under it. For the
// parts drawn wherever there is more than 0, the same holds for the dark points: two of four that aren't empty, and the new one isn't.
static inline void halve(const uint8_t* s, int w, int h, uint8_t* o, bool holes)
{
    const int W = std::max(w / 2, 1), H = std::max(h / 2, 1);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        const int x0 = std::min(2 * x, w - 1), x1 = std::min(2 * x + 1, w - 1), y0 = std::min(2 * y, h - 1), y1 = std::min(2 * y + 1, h - 1);
        const uint8_t* p[4] = { s + ((size_t)y0 * w + x0) * 4, s + ((size_t)y0 * w + x1) * 4, s + ((size_t)y1 * w + x0) * 4, s + ((size_t)y1 * w + x1) * 4 };
        uint8_t* q = o + ((size_t)y * W + x) * 4; int full = 0, sum[4] = { 0, 0, 0, 0 };
        if (holes) for (const uint8_t* r : p) full += r[3] >= 56;
        if (holes && full < 2) {
            int n = 0, low = 0, m = 0; for (const uint8_t* r : p) if (r[3]) { n++; for (int c = 0; c < 3; c++) sum[c] += r[c]; if (r[3] < 56) { m++; low += r[3]; } }
            if (n < 2) { for (int c = 0; c < 3; c++) q[c] = (uint8_t)((p[0][c] + p[1][c] + p[2][c] + p[3][c] + 2) >> 2); q[3] = 0; continue; }
            for (int c = 0; c < 3; c++) q[c] = (uint8_t)((sum[c] + n / 2) / n); q[3] = (uint8_t)std::max((low + m / 2) / m, 1); continue;
        }
        if (!holes || full == 4) { for (int c = 0; c < 4; c++) q[c] = (uint8_t)((p[0][c] + p[1][c] + p[2][c] + p[3][c] + 2) >> 2); continue; }
        for (const uint8_t* r : p) if (r[3] >= 56) for (int c = 0; c < 4; c++) sum[c] += r[c];
        for (int c = 0; c < 4; c++) q[c] = (uint8_t)((sum[c] + full / 2) / full);
    }
}

} // namespace skin
