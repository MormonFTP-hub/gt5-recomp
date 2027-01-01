// gt5_rival_track.h -- the road as an own driver needs it (gt5_rival.cpp): the line the game gives its drivers, how far the road
// goes to both sides of it, a line of our own between those edges and how it bends. No game in here: it is fed with the two blocks
// the game keeps of a track (the road surface and the drivers' lines), from its memory or, in the test, from a file.
//
// The plane is the one the cars' physics uses: X, Y and Z up, metres, seen from above angles grow to the left. A place on the road is
// (s, n): metres along the base line and metres to the left of it.
#pragma once

#include <math.h>
#include <stdint.h>
#include <string.h>

#include <algorithm>
#include <vector>

namespace rival {

const float kPi = 3.14159265f;
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
inline float wrap_angle(float a)
{
    while (a > kPi) a -= 2 * kPi;
    while (a < -kPi) a += 2 * kPi;
    return a;
}

// A block of the game's memory: its bytes, how many of them may be read, and the address its pointers count from (0 in a file).
struct Block {
    const uint8_t* p = nullptr;
    uint32_t size = 0, base = 0;
    bool has(uint32_t o, uint32_t n) const { return o <= size && n <= size - o; }
    uint32_t be32(uint32_t o) const { return has(o, 4) ? (uint32_t)p[o] << 24 | (uint32_t)p[o + 1] << 16 | (uint32_t)p[o + 2] << 8 | p[o + 3] : 0; }
    uint32_t le32(uint32_t o) const { return has(o, 4) ? (uint32_t)p[o + 3] << 24 | (uint32_t)p[o + 2] << 16 | (uint32_t)p[o + 1] << 8 | p[o] : 0; }
    static float f(uint32_t w) { float v; memcpy(&v, &w, 4); return v; }
    float bef(uint32_t o) const { return f(be32(o)); }
    float lef(uint32_t o) const { return f(le32(o)); }
};

// One piece of the drivers' line: it begins at (x, y) and runs straight (r = 0) or round a circle (r > 0: to the left).
struct Piece { float x, y, r, dir; };

// The road surface: "5WNR", big endian. +0x14 the lap's length, +0x7C/+0x80 the points (12 bytes each), +0x84/+0x88 the triangles
// (three words with a point's number in the upper 24 bits; the first one's lowest byte is what the ground is made of, a number of this
// track's own; bit 0 of the second one's lowest byte: tarmac that is no part of the course, so pit lanes, run-off areas, paddocks).
constexpr uint32_t OUTSIDE = 0x80;                 // added to the ground's kind: not the course

struct Surface {
    std::vector<float> px, py, pz;                 // points in the plane above
    std::vector<uint32_t> tri;                     // three points and the ground's kind
    float x0 = 0, y0 = 0, cell = 8;
    int nx = 0, ny = 0;
    std::vector<uint32_t> first, item;
    float length = 0;

    bool read(const Block& b)
    {
        if (b.be32(0) != 0x35574E52u) return false;            // "5WNR"
        length = b.bef(0x14);
        const uint32_t nv = b.be32(0x7C), pv = b.be32(0x80) - b.base, nt = b.be32(0x84), pt = b.be32(0x88) - b.base;
        if (!(length > 100.0f && length < 100000.0f) || nv < 3 || nt < 1 || nv > 400000 || nt > 600000) return false;
        if (!b.has(pv, nv * 12) || !b.has(pt, nt * 16)) return false;
        px.resize(nv); py.resize(nv); pz.resize(nv);
        for (uint32_t i = 0; i < nv; i++) {
            px[i] = b.bef(pv + 12 * i);
            pz[i] = b.bef(pv + 12 * i + 4);
            py[i] = -b.bef(pv + 12 * i + 8);
            if (!(fabsf(px[i]) < 50000.0f) || !(fabsf(py[i]) < 50000.0f) || !(fabsf(pz[i]) < 9000.0f)) return false;
        }
        tri.resize((size_t)nt * 4);
        for (uint32_t i = 0; i < nt; i++) {
            const uint32_t a = b.be32(pt + 16 * i), c = b.be32(pt + 16 * i + 4), d = b.be32(pt + 16 * i + 8);
            if (a >> 8 >= nv || c >> 8 >= nv || d >> 8 >= nv) return false;
            tri[4 * i] = a >> 8; tri[4 * i + 1] = c >> 8; tri[4 * i + 2] = d >> 8; tri[4 * i + 3] = (a & 0x7F) | (c & 1 ? OUTSIDE : 0);
        }
        return index();
    }

    bool index()
    {
        float x1 = -1e9f, y1 = -1e9f;
        x0 = y0 = 1e9f;
        for (size_t i = 0; i < px.size(); i++) {
            x0 = std::min(x0, px[i]); x1 = std::max(x1, px[i]);
            y0 = std::min(y0, py[i]); y1 = std::max(y1, py[i]);
        }
        nx = (int)((x1 - x0) / cell) + 1; ny = (int)((y1 - y0) / cell) + 1;
        while ((double)nx * ny > 4.0e6) { cell *= 1.5f; nx = (int)((x1 - x0) / cell) + 1; ny = (int)((y1 - y0) / cell) + 1; }
        first.assign((size_t)nx * ny + 1, 0);
        for (int pass = 0; pass < 2; pass++) {
            for (size_t t = 0; t * 4 < tri.size(); t++) {
                int gx0, gy0, gx1, gy1;
                box(t, &gx0, &gy0, &gx1, &gy1);
                for (int gy = gy0; gy <= gy1; gy++)
                    for (int gx = gx0; gx <= gx1; gx++) {
                        uint32_t& f = first[(size_t)gy * nx + gx];
                        if (pass) item[--f] = (uint32_t)t; else f++;
                    }
            }
            if (!pass) {
                uint32_t sum = 0;
                for (uint32_t& f : first) { sum += f; f = sum; }
                item.resize(sum);
            }
        }
        return true;
    }
    void box(size_t t, int* gx0, int* gy0, int* gx1, int* gy1) const
    {
        const uint32_t a = tri[4 * t], b = tri[4 * t + 1], c = tri[4 * t + 2];
        *gx0 = (int)((std::min(px[a], std::min(px[b], px[c])) - x0) / cell);
        *gx1 = (int)((std::max(px[a], std::max(px[b], px[c])) - x0) / cell);
        *gy0 = (int)((std::min(py[a], std::min(py[b], py[c])) - y0) / cell);
        *gy1 = (int)((std::max(py[a], std::max(py[b], py[c])) - y0) / cell);
    }

    // What lies at (x, y) closest to the height z: the ground's kind, -1 for nothing within 3 m; its height goes to *h.
    int at(float x, float y, float z, float* h, float near_z = 3.0f) const
    {
        const float qx = floorf((x - x0) / cell), qy = floorf((y - y0) / cell);
        if (!(qx >= 0 && qy >= 0 && qx < nx && qy < ny)) return -1;              // a broken number too
        const int gx = (int)qx, gy = (int)qy;
        int kind = -1;
        float best = near_z;
        for (uint32_t i = first[(size_t)gy * nx + gx]; i < first[(size_t)gy * nx + gx + 1]; i++) {
            const uint32_t t = item[i], a = tri[4 * t], b = tri[4 * t + 1], c = tri[4 * t + 2];
            const float d = (py[b] - py[c]) * (px[a] - px[c]) + (px[c] - px[b]) * (py[a] - py[c]);
            if (fabsf(d) < 1e-9f) continue;
            const float u = ((py[b] - py[c]) * (x - px[c]) + (px[c] - px[b]) * (y - py[c])) / d;
            const float v = ((py[c] - py[a]) * (x - px[c]) + (px[a] - px[c]) * (y - py[c])) / d;
            if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f) continue;
            const float q = u * pz[a] + v * pz[b] + (1 - u - v) * pz[c];
            if (fabsf(q - z) < best) { best = fabsf(q - z); kind = (int)tri[4 * t + 3]; *h = q; }
        }
        return kind;
    }
};

// The drivers' lines: "ADLN" with the number of lines at +0x14 and their table at +0x18; a line is its number of pieces, 0x40 bytes on
// the pieces, 64 bytes each and little endian. In memory the table has addresses and the pieces are turned to the cars' plane already.
inline bool read_line(const Block& b, int which, bool in_memory, std::vector<Piece>* out)
{
    out->clear();
    if (b.be32(0) != 0x41444C4Eu) return false;                // "ADLN"
    uint32_t n = in_memory ? b.be32(0x14) : b.le32(0x14), t = in_memory ? b.be32(0x18) : b.le32(0x18);
    if (in_memory && n > 64) { n = b.le32(0x14); t = b.le32(0x18); }
    if (n > 64 || which >= (int)n) return false;
    t -= b.base;
    if (!b.has(t, 4 * n)) return false;
    uint32_t w = b.le32(t + 4 * (uint32_t)which);
    if (in_memory && !b.has(w - b.base, 0x40)) w = b.be32(t + 4 * (uint32_t)which);
    if (!w) return false;
    const uint32_t q = w - b.base, count = b.le32(q);
    if (count < 3 || count > 20000 || !b.has(q + 0x40, count * 64)) return false;
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t o = q + 0x40 + 64 * i;
        Piece p;
        p.x = b.lef(o + 4); p.y = b.lef(o + 8);
        p.r = (b.le32(o) & 0xFF) - 1u < 2u ? b.lef(o + 0x18) : 0.0f;          // 0 straight, 1 a bend to the left, 2 to the right (below 0)
        p.dir = b.lef(o + 0x24) + kPi / 2;
        if (!in_memory) { p.x = -p.x; p.y = -p.y; p.dir += kPi; }
        if (!(fabsf(p.x) < 50000.0f) || !(fabsf(p.y) < 50000.0f) || !(fabsf(p.dir) < 100.0f) || !(fabsf(p.r) < 1e7f)) return false;
        out->push_back(p);
    }
    return true;
}

// How many bytes of the game's memory the lines take, from their block's start; 0: it isn't one. read: a word of memory at an address.
template <class Read> uint32_t lines_size(uint32_t ea, Read read)
{
    auto turned = [](uint32_t w) { return w << 24 | (w & 0xFF00) << 8 | (w >> 8 & 0xFF00) | w >> 24; };
    if (read(ea) != 0x41444C4Eu) return 0;
    uint32_t n = read(ea + 0x14), t = read(ea + 0x18);
    const uint32_t most = 8u << 20;
    if (n > 64) { n = turned(n); t = turned(t); }             // the game leaves the block's head as it is on the disc
    if (!n || n > 64 || t < ea || t - ea > most) return 0;
    uint32_t end = t - ea + 4 * n;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t w = turned(read(t + 4 * i));
        if (w - ea > most) w = turned(w);
        if (!w || w < ea || w - ea > most) continue;
        const uint32_t c = turned(read(w));
        if (c <= 20000 && w - ea + 0x40 + 64 * c > end) end = w - ea + 0x40 + 64 * c;
    }
    return end <= most ? end : 0;
}

// Where the lines' block begins, from what a driver holds: the block itself, or the game's keeper of the lines (+4), which has their set at
// +4: the number at +0x14 and the table's address at +0x18, a little behind the block's start. 0: neither.
template <class Read> uint32_t lines_block(uint32_t held, Read read)
{
    auto near_by = [](uint32_t a) { return a >= 0x10000u && a < 0xE0000000u && (a & 3) == 0; };
    if (!near_by(held)) return 0;
    if (read(held) == 0x41444C4Eu) return held;
    const uint32_t set = read(held + 4);
    if (!near_by(set)) return 0;
    const uint32_t n = read(set + 0x14), t = read(set + 0x18);
    if (!n || n > 64 || !near_by(t)) return 0;
    for (uint32_t back = 0x10; back <= 0x100; back += 4) if (read(t - back) == 0x41444C4Eu) return t - back;
    return 0;
}

struct Track {
    int n = 0;                       // places around the lap
    float ds = 3, len = 0;           // metres from one to the next, and all of them
    bool closed = false;
    std::vector<float> x, y, z;      // the base line
    std::vector<float> tx, ty, k;    // its direction and how it bends (1/m, to the left)
    std::vector<float> lo, hi;       // the road's edges: from lo (right, below 0) to hi (left, above 0)
    std::vector<float> klo, khi;     // the kerb behind each edge, how wide
    std::vector<float> wlo, whi;     // where the ground ends: a wall, or nothing
    std::vector<float> up;           // the road's rise along the line
    std::vector<float> calm;         // how fast it can be there, as speed squared over grip (m): from the bends, braking and pulling away
    std::vector<float> line, lk;     // our own line's n, and how it bends
    std::vector<float> rlo, rhi;     // the edges without jumps, a hand's breadth inside, walls kept away from
    struct Bend { float in, apex, out, most; int dir; };   // from, tightest, to (metres), how tight, 1 to the left
    std::vector<Bend> bends;
    std::vector<int> next_bend;      // for each place the bend it lies in or comes to
    float line_len = 0;
    int kinds_road[256] = {};        // 1: road, 2: kerb
    bool also[256] = {};             // what the other lines run on

    int wrap(int i) const { return i < 0 ? i + n : i >= n ? i - n : i; }
    float wrap_s(float s) const { while (s < 0) s += len; while (s >= len) s -= len; return s; }
    float ahead(float from, float to) const { float d = to - from; while (d > len / 2) d -= len; while (d < -len / 2) d += len; return d; }
    float at(const std::vector<float>& a, float s) const
    {
        const float q = wrap_s(s) / ds;
        int i = (int)q;
        if (i >= n) i = n - 1;
        const float f = q - i;
        return a[i] + (a[wrap(i + 1)] - a[i]) * f;
    }

    // Where (px, py) is: near the place *hint (-1: anywhere). False: farther than far from the line.
    bool locate(float px_, float py_, int* hint, float* s, float* nn, float far = 60.0f) const
    {
        int best = -1;
        float bd = 1e18f;
        if (*hint >= 0) {
            for (int d = -8; d <= 24; d++) {
                const int i = wrap(*hint + d);
                const float ax = px_ - x[i], ay = py_ - y[i], q = ax * ax + ay * ay;
                if (q < bd) { bd = q; best = i; }
            }
            if (bd > 30.0f * 30.0f) best = -1;
        }
        if (best < 0) {
            bd = 1e18f;
            for (int i = 0; i < n; i++) {
                const float ax = px_ - x[i], ay = py_ - y[i], q = ax * ax + ay * ay;
                if (q < bd) { bd = q; best = i; }
            }
        }
        if (best < 0 || bd > far * far) return false;
        *hint = best;
        const float ax = px_ - x[best], ay = py_ - y[best];
        const float a = ax * tx[best] + ay * ty[best], b = -ax * ty[best] + ay * tx[best];
        // the road goes on in an arc from this place
        const float kk = k[best], h = 1.0f - kk * b;
        if (fabsf(kk) > 1e-5f && h > 0.3f) {
            const float R = 1 / kk, r = hypotf(a, R - b);
            *s = wrap_s(best * ds + fabsf(R) * atan2f(a, fabsf(R - b)));
            *nn = R > 0 ? R - r : R + r;
        } else { *s = wrap_s(best * ds + a / std::max(h, 0.3f)); *nn = b; }
        return true;
    }
    void way(float s, int near_, float* dx, float* dy) const       // the road's direction at s, seen from the place near it
    {
        const float a = clampf(ahead(near_ * ds, s), -2 * ds, 2 * ds) * k[near_], c = cosf(a), q = sinf(a);
        *dx = tx[near_] * c - ty[near_] * q; *dy = tx[near_] * q + ty[near_] * c;
    }
    void place(float s, float nn, float* px_, float* py_) const
    {
        const float q = wrap_s(s) / ds;
        int i = (int)q;
        if (i >= n) i = n - 1;
        const float a = (q - i) * ds, c = a * a * k[i] / 2;
        const float bx = x[i] + tx[i] * a - ty[i] * c, by = y[i] + ty[i] * a + tx[i] * c, th = a * k[i];
        *px_ = bx - (ty[i] + tx[i] * th) * nn;
        *py_ = by + (tx[i] - ty[i] * th) * nn;
    }

    // others: the drivers' other lines, only for what they run on.
    bool build(const std::vector<Piece>& pc, const std::vector<std::vector<Piece>>& others, const Surface& sf, float half_width)
    {
        if (!sample(pc)) return false;
        int on[256] = {}, all = 0;
        for (const std::vector<Piece>& o : others) {
            Track t;
            if (!t.sample(o)) continue;
            int hint = -1;
            float h = 0;
            bool ok = false;
            for (float q = -200.0f; q <= 1500.0f && !ok; q += 2.5f) ok = sf.at(t.x[0], t.y[0], q, &h) >= 0;
            for (int i = 0; i < t.n; i++) {
                float s, nn;
                const int kk = sf.at(t.x[i], t.y[i], h, &h);
                if (kk < 0 || i % 4 || !locate(t.x[i], t.y[i], &hint, &s, &nn, 30.0f)) continue;
                on[kk]++; all++;
            }
        }
        for (int i = 0; i < 256; i++) also[i] = all > 0 && on[i] * 16 > all;
        // Three rounds: the line found becomes the base line of the next one, so that a step along it is a step on the road.
        for (int r = 0; r < 3; r++) {
            edges(sf, r == 0);
            if (r == 0 && !usable()) return false;
            make_line(half_width);
            if (r < 2 && !rebase()) return false;
        }
        if (!rebase()) return false;
        edges(sf, false);
        std::fill(line.begin(), line.end(), 0.0f);
        lk = k;
        soft_edges();
        find_calm();
        find_bends();
        return true;
    }

    void soft_edges()
    {
        rlo.resize(n); rhi.resize(n);
        for (int i = 0; i < n; i++) {
            rlo[i] = std::min(-0.6f, std::max(lo[i] - std::min(klo[i], 0.4f) + 0.2f, wlo[i] + 0.7f));
            rhi[i] = std::max(0.6f, std::min(hi[i] + std::min(khi[i], 0.4f) - 0.2f, whi[i] - 0.7f));
        }
        for (int j = 0; j < 2 * n; j++) {
            const int i = j % n, e = wrap(i + 1), u = n - 1 - i, d = wrap(u - 1);
            rlo[e] = std::max(rlo[e], rlo[i] - 0.15f * ds); rhi[e] = std::min(rhi[e], rhi[i] + 0.15f * ds);
            rlo[d] = std::max(rlo[d], rlo[u] - 0.15f * ds); rhi[d] = std::min(rhi[d], rhi[u] + 0.15f * ds);
        }
    }

    void find_calm()
    {
        calm.assign(n, 600.0f);
        for (int i = 0; i < n; i++) calm[i] = std::min(600.0f, 1 / std::max(fabsf(k[i]), 1e-4f));
        for (int r = 0; r < 2; r++) {
            for (int i = n - 1; i >= 0; i--) calm[i] = std::min(calm[i], calm[wrap(i + 1)] + 1.8f * ds);
            for (int i = 0; i < n; i++) calm[i] = std::min(calm[i], calm[wrap(i - 1)] + 0.8f * ds);
        }
    }
    void find_bends()
    {
        bends.clear();
        next_bend.assign(n, -1);
        const float least = 1.0f / 260.0f;
        int from = 0;
        while (from < n && fabsf(k[from]) > least) from++;     // begin on a straight
        for (int j = 0; j < n; j++) {
            const int i = wrap((from + j) % n);
            if (fabsf(k[i]) <= least) continue;
            Bend b;
            b.dir = k[i] > 0 ? 1 : -1;
            int e = j, top = j, calm = 0;
            for (int q = j; q < n; q++) {
                const float v = k[(from + q) % n] * b.dir;
                if (v > least) { calm = 0; e = q; if (v > k[(from + top) % n] * b.dir) top = q; }
                else if (v < -least || ++calm * ds > 24.0f) break;
            }
            b.in = ((from + j) % n) * ds; b.apex = ((from + top) % n) * ds; b.out = ((from + e) % n) * ds;
            b.most = fabsf(k[(from + top) % n]);
            bends.push_back(b);
            j = e;
        }
        if (bends.empty()) return;
        for (int i = 0; i < n; i++) {                           // the one that ends next
            float least_d = 1e9f;
            for (int b = 0; b < (int)bends.size(); b++) {
                float d = bends[b].out - i * ds;
                if (d < 0) d += len;
                if (d < least_d) { least_d = d; next_bend[i] = b; }
            }
        }
    }

    // A line that leaves the ground, or a road too narrow to race on, is left to the game's own drivers.
    bool usable() const
    {
        int thin = 0;
        for (int i = 0; i < n; i++) thin += hi[i] - lo[i] < 4.0f;
        return thin * 40 < n;
    }

    bool rebase()
    {
        std::vector<float> px_(n), py_(n), at_(n + 1, 0.0f);
        for (int i = 0; i < n; i++) { px_[i] = x[i] - ty[i] * line[i]; py_[i] = y[i] + tx[i] * line[i]; }
        for (int i = 0; i < n; i++) at_[i + 1] = at_[i] + hypotf(px_[wrap(i + 1)] - px_[i], py_[wrap(i + 1)] - py_[i]);
        len = at_[n];
        if (!(len > 300.0f)) return false;
        ds = len / n;
        for (int i = 0, j = 0; i < n; i++) {
            const float s = i * ds;
            while (j < n - 1 && at_[j + 1] <= s) j++;
            const float f = at_[j + 1] > at_[j] ? (s - at_[j]) / (at_[j + 1] - at_[j]) : 0.0f;
            x[i] = px_[j] + (px_[wrap(j + 1)] - px_[j]) * f;
            y[i] = py_[j] + (py_[wrap(j + 1)] - py_[j]) * f;
        }
        directions();
        return true;
    }

    // The base line every ds metres.
    bool sample(const std::vector<Piece>& pc)
    {
        const int m = (int)pc.size();
        std::vector<float> l(m);
        double sum = 0;
        for (int i = 0; i < m; i++) {
            const Piece& a = pc[i];
            const Piece& b = pc[(i + 1) % m];
            const float d = hypotf(b.x - a.x, b.y - a.y);
            float q = d;
            if (a.r != 0.0f && fabsf(a.r) > 1.0f) {
                float turn = b.dir - a.dir;                    // to the left with r > 0
                while (turn > 2 * kPi) turn -= 2 * kPi;
                while (turn < -2 * kPi) turn += 2 * kPi;
                if (a.r > 0 && turn < -0.02f) turn += 2 * kPi;
                if (a.r < 0 && turn > 0.02f) turn -= 2 * kPi;
                q = fabsf(turn * a.r);
                if (q < d * 0.98f || q > d * 2.5f + 20.0f) q = d > 2 * fabsf(a.r) ? d : 2 * fabsf(a.r) * asinf(clampf(d / (2 * fabsf(a.r)), 0, 1));
            }
            l[i] = q;
            sum += q;
        }
        if (!(sum > 300.0) || sum > 60000.0) return false;
        // the last piece leads back to the first: by itself, or the road ends there
        const float gap = hypotf(pc[0].x - pc[m - 1].x, pc[0].y - pc[m - 1].y);
        closed = gap < 1500.0f && fabsf(wrap_angle(pc[m - 1].dir + (pc[m - 1].r != 0.0f ? l[m - 1] / pc[m - 1].r : 0.0f) - pc[0].dir)) < 0.35f;
        if (!closed) return false;
        n = (int)(sum / 3.0 + 0.5);
        if (n > 12000) n = 12000;
        len = (float)sum;
        ds = len / n;
        for (auto* v : {&x, &y, &z, &tx, &ty, &k, &lo, &hi, &klo, &khi, &wlo, &whi, &up, &line, &lk}) v->assign(n, 0.0f);
        int j = 0;
        double at = 0;
        for (int i = 0; i < n; i++) {
            const double s = (double)i * ds;
            while (j < m - 1 && s >= at + l[j]) at += l[j++];
            const Piece& a = pc[j];
            const float t = (float)(s - at);
            if (a.r != 0.0f) {
                const float th = a.dir + t / a.r;
                x[i] = a.x + a.r * (sinf(th) - sinf(a.dir));
                y[i] = a.y - a.r * (cosf(th) - cosf(a.dir));
            } else {
                x[i] = a.x + t * cosf(a.dir);
                y[i] = a.y + t * sinf(a.dir);
            }
            // a piece that doesn't end where the next begins is bent to it
            const Piece& b = pc[(j + 1) % m];
            float ex, ey;
            if (a.r != 0.0f) {
                const float th = a.dir + l[j] / a.r;
                ex = a.x + a.r * (sinf(th) - sinf(a.dir));
                ey = a.y - a.r * (cosf(th) - cosf(a.dir));
            } else { ex = a.x + l[j] * cosf(a.dir); ey = a.y + l[j] * sinf(a.dir); }
            const float f = l[j] > 0 ? t / l[j] : 0;
            x[i] += (b.x - ex) * f;
            y[i] += (b.y - ey) * f;
        }
        for (int r = 0; r < 4; r++) {                          // two pieces that meet at an angle
            std::vector<float> px_(x), py_(y);
            for (int i = 0; i < n; i++) {
                const int a = wrap(i - 1), b = wrap(i + 1);
                x[i] = (px_[a] + 2 * px_[i] + px_[b]) / 4;
                y[i] = (py_[a] + 2 * py_[i] + py_[b]) / 4;
            }
        }
        directions();
        return true;
    }

    void directions()
    {
        for (int i = 0; i < n; i++) {
            const int a = wrap(i - 1), b = wrap(i + 1);
            const float dx = x[b] - x[a], dy = y[b] - y[a], q = std::max(hypotf(dx, dy), 1e-6f);
            tx[i] = dx / q; ty[i] = dy / q;
        }
        std::vector<float> raw(n);
        for (int i = 0; i < n; i++) {
            const int a = wrap(i - 1), b = wrap(i + 1);
            raw[i] = wrap_angle(atan2f(ty[b], tx[b]) - atan2f(ty[a], tx[a])) / (2 * ds);
        }
        for (int i = 0; i < n; i++) k[i] = (raw[wrap(i - 1)] + 2 * raw[i] + raw[wrap(i + 1)]) / 4;
    }

    // How far the road goes to both sides: walked outwards in steps of half a metre.
    void edges(const Surface& sf, bool learn)
    {
        const float step = 0.5f, reach = 24.0f;
        const int m = (int)(reach / step);
        std::vector<int16_t> kind((size_t)n * (2 * m + 1), -1);
        float h = 0;
        {   // the first height: whatever lies there (3 m around ten guesses)
            bool ok = false;
            for (float q = -200.0f; q <= 1500.0f && !ok; q += 2.5f) ok = sf.at(x[0], y[0], q, &h) >= 0;
        }
        int on[256] = {};
        for (int i = 0; i < n; i++) {
            float c = h;
            int mid = sf.at(x[i], y[i], h, &c);
            if (mid < 0) mid = sf.at(x[i], y[i], h, &c, 40.0f);          // lost: over a gap, or down a steep hill
            if (mid >= 0) { h = c; on[mid]++; }
            z[i] = h;
            for (int side = -1; side <= 1; side += 2) {
                float q = h;
                for (int j = 1; j <= m; j++) {
                    float g = q;
                    const float nn = side * j * step;
                    const int kk = sf.at(x[i] - ty[i] * nn, y[i] + tx[i] * nn, q, &g);
                    if (kk < 0 || fabsf(g - q) > 0.45f) break;           // the ground ends, or a wall's foot
                    kind[(size_t)i * (2 * m + 1) + m + side * j] = (int16_t)kk;
                    q = g;
                }
            }
            kind[(size_t)i * (2 * m + 1) + m] = (int16_t)mid;
        }
        // what is road and what a kerb: the line runs on road; a kerb is a narrow strip
        double run_sum[256] = {}, run_n[256] = {};
        for (int i = 0; i < n; i++) {
            const int16_t* q = &kind[(size_t)i * (2 * m + 1)];
            for (int j = 0; j < 2 * m + 1;) {
                int e = j;
                while (e < 2 * m + 1 && q[e] == q[j]) e++;
                if (q[j] >= 0) { run_sum[q[j]] += (e - j) * step; run_n[q[j]]++; }
                j = e;
            }
        }
        // how much of a kind lies near the line: concrete or a bridge's deck in the road does, grass doesn't
        double near_[256] = {}, all[256] = {};
        for (int i = 0; i < n && learn; i++)
            for (int j = -m; j <= m; j++) {
                const int t = kind[(size_t)i * (2 * m + 1) + m + j];
                if (t < 0) continue;
                all[t]++;
                if (std::abs(j) * step <= 4.0f) near_[t]++;
                else if (std::abs(j) * step > 8.0f) near_[t] -= 4;      // a tenth of it out there is too much
            }
        for (int t = 0; t < 256 && learn; t++) {
            const double w = run_n[t] > 0 ? run_sum[t] / run_n[t] : 0;
            kinds_road[t] = t & OUTSIDE ? 0 : (on[t] > n / 8 || also[t]) && w > 3.0 ? 1 : w > 0 && w < 2.6 ? 2 : w > 0 && near_[t] > all[t] * 0.45 ? 3 : 0;
        }
        int most = 0;
        for (int t = 1; t < (int)OUTSIDE; t++) if (on[t] > on[most]) most = t;
        if (learn) kinds_road[most] = 1;
        for (int i = 0; i < n; i++) {
            const int16_t* q = &kind[(size_t)i * (2 * m + 1) + m];
            for (int side = -1; side <= 1; side += 2) {
                int road = 0, j = 1, kerb = 0, soft = 0;
                for (; j <= m && q[side * j] >= 0; j++) {
                    const int t = q[side * j] == q[0] ? 1 : kinds_road[q[side * j]];    // what the line itself runs on is road here
                    if (t == 1 || (t == 3 && road == j - 1)) { road = j; soft = 0; }
                    else if (t == 0 && ++soft > (road ? 2 : 5)) break;   // a metre of something else in the road is no edge
                    else if (j - road > 9) break;                        // nor is a painted strip or concrete with road behind it
                }
                for (int e = road + 1; e <= m && q[side * e] >= 0 && kinds_road[q[side * e]] == 2; e++) kerb = e - road;
                int g = 0;
                while (g < m && q[side * (g + 1)] >= 0) g++;
                (side > 0 ? hi : lo)[i] = side * (road * step + 0.25f);
                (side > 0 ? khi : klo)[i] = kerb * step;
                (side > 0 ? whi : wlo)[i] = side * (g * step + (g < m ? 0.25f : 50.0f));
            }
        }
        // No road of the game is narrower than five metres: where one seems to be, the ground is made of something this reader took for
        // no road (a wet patch, a bridge, a tunnel). The width there comes from both ends of the place, as far as the ground goes; the
        // same where the road is suddenly half as wide as elsewhere and what lies beside it is not what lies beside it elsewhere.
        {
            int beside[256] = {};
            const auto next_to = [&](int i, int side) {
                const int e = (int)(((side > 0 ? hi[i] : -lo[i]) - 0.25f + (side > 0 ? khi[i] : klo[i])) / step + 0.5f) + 1;
                return e <= m ? (int)kind[(size_t)i * (2 * m + 1) + m + side * e] : -1;
            };
            for (int i = 0; i < n; i++) for (int side = -1; side <= 1; side += 2) { const int t = next_to(i, side); if (t >= 0) beside[t]++; }
            const auto strange = [&](int t) { return t >= 0 && !(t & OUTSIDE) && beside[t] * 8 < n; };
            std::vector<float> w(n);
            for (int i = 0; i < n; i++) w[i] = hi[i] - lo[i];
            std::nth_element(w.begin(), w.begin() + n / 2, w.end());
            const float half = w[n / 2] * 0.6f;
            const auto thin = [&](int i) { const float q = hi[i] - lo[i]; return q < 5.0f || (q < half && (strange(next_to(i, -1)) || strange(next_to(i, 1)))); };
            int from = 0;
            while (from < n && thin(from)) from++;
            for (int d = 1; d < n && from < n; d++) {
                const int i = wrap(from + d);
                if (!thin(i)) continue;
                int e = d;
                while (e < n && thin(wrap(from + e))) e++;
                const int a = wrap(from + d - 1), b = wrap(from + e);
                if ((e - d) * ds < 400.0f)
                    for (int c = d; c < e; c++) {
                        const int q = wrap(from + c);
                        const float x = (float)(c - d + 1) / (float)(e - d + 1);
                        lo[q] = std::min(lo[q], std::max(wlo[q], lo[a] + (lo[b] - lo[a]) * x));
                        hi[q] = std::max(hi[q], std::min(whi[q], hi[a] + (hi[b] - hi[a]) * x));
                        klo[q] = khi[q] = 0;
                    }
                d = e;
            }
        }
        // An open space beside the road (a paddock, a pit lane without a wall) is no road to race on: half as wide again as elsewhere
        // is the most.
        {
            std::vector<float> w(n);
            for (int i = 0; i < n; i++) w[i] = hi[i] - lo[i];
            std::nth_element(w.begin(), w.begin() + n / 2, w.end());
            const float most_w = std::max(12.0f, w[n / 2] * 1.5f);
            for (int i = 0; i < n; i++) {
                const float over = hi[i] - lo[i] - most_w;
                if (over <= 0) continue;
                const float a = std::max(0.0f, hi[i] - most_w / 2), b = std::max(0.0f, -lo[i] - most_w / 2);
                hi[i] -= over * a / (a + b); lo[i] += over * b / (a + b);
                if (a > 0) khi[i] = 0;
                if (b > 0) klo[i] = 0;
            }
        }
        // one place where the ground reads wrongly makes no narrow road
        for (int side = 0; side < 2; side++) {
            std::vector<float>& e = side ? hi : lo;
            std::vector<float> c(e);
            for (int i = 0; i < n; i++) {
                float a[5];
                for (int d = 0; d < 5; d++) a[d] = c[wrap(i + d - 2)];
                std::sort(a, a + 5);
                e[i] = a[2];
            }
        }
        for (int i = 0; i < n; i++) up[i] = (z[wrap(i + 2)] - z[wrap(i - 2)]) / (4 * ds);
        std::vector<float> c(up);
        for (int i = 0; i < n; i++) {
            float q = 0;
            for (int d = -3; d <= 3; d++) q += c[wrap(i + d)];
            up[i] = clampf(q / 7, -0.35f, 0.35f);
        }
    }

    // Our own line: between the edges the way that bends least, coarse steps first.
    void make_line(float half)
    {
        std::vector<float> a(n), b(n);
        for (int i = 0; i < n; i++) {
            const float wall_lo = wlo[i] + 1.0f, wall_hi = whi[i] - 1.0f;    // a wall is left alone
            a[i] = std::max(lo[i] - std::min(klo[i], 0.5f) + 0.35f, wall_lo) + half;
            b[i] = std::min(hi[i] + std::min(khi[i], 0.5f) - 0.35f, wall_hi) - half;
            if (a[i] > b[i]) a[i] = b[i] = clampf((a[i] + b[i]) / 2, -1.0f, 1.0f);
        }
        // an edge that jumps inwards is come to at an angle, not in one step
        for (int pass = 0; pass < 2; pass++) {
            for (int j = 0; j < 2 * n; j++) {
                const int i = j % n, e = wrap(i + 1), u = n - 1 - i, d = wrap(u - 1);
                a[e] = std::max(a[e], a[i] - 0.22f * ds); b[e] = std::min(b[e], b[i] + 0.22f * ds);
                a[d] = std::max(a[d], a[u] - 0.22f * ds); b[d] = std::min(b[d], b[u] + 0.22f * ds);
            }
            for (int i = 0; i < n; i++) if (a[i] > b[i]) a[i] = b[i] = (a[i] + b[i]) / 2;
        }
        std::fill(line.begin(), line.end(), 0.0f);
        for (int st = 16; st >= 1; st /= 2) {
            // the coarse places, and between them the narrowest the road gets
            const int m = std::max(8, n / st);
            std::vector<double> bx(m), by(m), nx(m), ny(m), q(m), qa(m), qb(m), kb(m), wt(m);
            for (int j = 0; j < m; j++) {
                const int i = (int)((int64_t)j * n / m), e = (int)((int64_t)(j + 1) * n / m);
                bx[j] = x[i]; by[j] = y[i]; nx[j] = -ty[i]; ny[j] = tx[i];
                qa[j] = a[i]; qb[j] = b[i]; kb[j] = k[i];
                for (int d = i; d < e; d++) { qa[j] = std::max(qa[j], (double)std::min(a[d], a[i] + 1.5f)); qb[j] = std::min(qb[j], (double)std::max(b[d], b[i] - 1.5f)); }
                if (qa[j] > qb[j]) qa[j] = qb[j] = (qa[j] + qb[j]) / 2;
                q[j] = clampf(line[i], (float)qa[j], (float)qb[j]);
            }
            const int rounds = st == 1 ? 120 : 400;
            for (int r = 0; r < rounds; r++) {
                // on the inside of a bend the places lie closer together, so the same step sideways bends the way more
                if (r % 4 == 0) for (int j = 0; j < m; j++) { const double h = std::max(0.25, 1.0 - kb[j] * q[j]); wt[j] = 1.0 / (h * h * h); }
                for (int j0 = 0; j0 < m; j0++) {
                    const int j = r & 1 ? m - 1 - j0 : j0;
                    int id[5];
                    double X[5], Y[5];
                    for (int d = 0; d < 5; d++) {
                        int i = j + d - 2;
                        i = i < 0 ? i + m : i >= m ? i - m : i;
                        id[d] = i;
                        X[d] = bx[i] + nx[i] * q[i]; Y[d] = by[i] + ny[i] * q[i];
                    }
                    // the sum of w (P[-1] - 2 P + P[+1])^2 over the three places it counts in, least for this one's n
                    const double ax = X[0] - 2 * X[1] + bx[j], ay = Y[0] - 2 * Y[1] + by[j];
                    const double cx = X[1] - 2 * bx[j] + X[3], cy = Y[1] - 2 * by[j] + Y[3];
                    const double dx = bx[j] - 2 * X[3] + X[4], dy = by[j] - 2 * Y[3] + Y[4];
                    const double w0 = wt[id[1]], w1 = wt[j], w2 = wt[id[3]];
                    const double num = -w0 * (ax * nx[j] + ay * ny[j]) + 2 * w1 * (cx * nx[j] + cy * ny[j]) - w2 * (dx * nx[j] + dy * ny[j]);
                    double v = num / (w0 + 4 * w1 + w2);
                    v = q[j] + 1.5 * (v - q[j]);
                    q[j] = v < qa[j] ? qa[j] : v > qb[j] ? qb[j] : v;
                }
            }
            for (int i = 0; i < n; i++) {
                const double u = (double)i * m / n;
                const int j = (int)u, e = (j + 1) % m;
                line[i] = clampf((float)(q[j % m] + (q[e] - q[j % m]) * (u - j)), a[i], b[i]);
            }
        }
        bend_of(line, &lk);
        line_len = 0;
        for (int i = 0; i < n; i++) {
            const int e = wrap(i + 1);
            line_len += hypotf(x[e] - ty[e] * line[e] - x[i] + ty[i] * line[i], y[e] + tx[e] * line[e] - y[i] - tx[i] * line[i]);
        }
    }

    // How a way n(s) bends, evened out over some 12 m.
    void bend_of(const std::vector<float>& w, std::vector<float>* out) const
    {
        std::vector<float> raw(n);
        for (int i = 0; i < n; i++) {
            const int a = wrap(i - 2), b = wrap(i + 2);
            const float x0_ = x[a] - ty[a] * w[a], y0_ = y[a] + tx[a] * w[a], x1 = x[i] - ty[i] * w[i], y1 = y[i] + tx[i] * w[i];
            const float x2 = x[b] - ty[b] * w[b], y2 = y[b] + tx[b] * w[b];
            const float ax = x1 - x0_, ay = y1 - y0_, bx_ = x2 - x1, by_ = y2 - y1;
            const float cr = ax * by_ - ay * bx_, la = hypotf(ax, ay), lb = hypotf(bx_, by_), lc = hypotf(x2 - x0_, y2 - y0_);
            raw[i] = la * lb * lc > 1e-3f ? 2 * cr / (la * lb * lc) : 0.0f;
        }
        out->resize(n);
        for (int i = 0; i < n; i++)
            (*out)[i] = (raw[wrap(i - 2)] + 2 * raw[wrap(i - 1)] + 3 * raw[i] + 2 * raw[wrap(i + 1)] + raw[wrap(i + 2)]) / 9;
    }
};

}  // namespace rival
