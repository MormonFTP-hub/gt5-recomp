// Sharper pictures for the cars that came from the older games: a small picture is drawn again at two or four times its size.
//
// The rules, and why nothing can appear that was not there:
//   1. The old pictures were drawn without soft borders, so a nearly straight line climbs in steps of a whole point. At the old size the steps
//      are first made into soft borders along the line. This tells only where a border runs; a point keeps at least half of itself, so no
//      border moves by more than half a point. Where the picture is busy (lamps, letters, mesh) it is left alone.
//   2. The new picture is then drawn from the two colours that meet at a border. Both are averages of the nine old points around the new one,
//      so no colour leaves what stood there. Shading that runs over several points stays soft.
//   3. Thin lines have a way of their own (gt5_skin_lines.h).
//
// All pictures of one car surface that have the same size are done together, so colour, paint mask and material mask keep the same borders.
// Free of the game, of Windows and of any library; the loops are plain, the compiler makes them wide.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace skin {

struct Plane {
    static const int B = 4;                                     // points around the picture, copies of the border
    int w = 0, h = 0, s = 0;
    std::vector<float> v;
    Plane() {}
    Plane(int W, int H) : w(W), h(H), s((W + 2 * B + 7) & ~7), v((size_t)s * (H + 2 * B)) {}
    float* row(int y) { return &v[(size_t)(y + B) * s + B]; }
    const float* row(int y) const { return &v[(size_t)(y + B) * s + B]; }
    void border()
    {
        for (int y = 0; y < h; y++) { float* r = row(y); for (int k = 1; k <= B; k++) { r[-k] = r[0]; r[w - 1 + k] = r[w - 1]; } }
        for (int k = 1; k <= B; k++) { memcpy(row(-k) - B, row(0) - B, s * 4); memcpy(row(h - 1 + k) - B, row(h - 1) - B, s * 4); }
    }
};

struct Options {
    float noise = 9.0f / 255;       // the older games' pattern of points in shading (256 colours a picture)
    float edge = 14.0f / 255;       // from here on a difference is a border and not shading
    int soften = 64;                // rounds at the old size: 64 reach about six points along a line
    float narrow = 0.8f, darker = 1.15f;     // a line is drawn a little finer than one old point and as much stronger
    // several colours close together:
    float side = 0.75f;             // how far over the middle a point still counts for the side it lies on, in old points
    float ridge = 1.0f;             // how much of its strength a line one point thin keeps when steps are softened
    float mix = 0.2f, third = 0.12f;         // how far beside the way between two colours a third one is a colour of its own
    float level = 0.3f;             // how much up and down makes small letters of it
    bool back = true;               // what small letters lost is put back
    bool lines = true; int line_long = 9; float line_least = 5.0f / 255;
    bool soft = false;              // (masks) a line keeps the soft sides the old picture gave it
    float line_sides = 0.8f;        // the two sides of a line may differ by so much of its own strength: more, and it is an outline
    void (*breath)() = nullptr;     // called every few milliseconds: the caller may wait in it
};

// ---- small tools

static inline void blur121(Plane& p, Plane& t)
{
    p.border();
    for (int y = 0; y < p.h; y++) { const float* a = p.row(y - 1), *b = p.row(y), *c = p.row(y + 1); float* o = t.row(y); for (int x = 0; x < p.w; x++) o[x] = 0.25f * (a[x] + 2 * b[x] + c[x]); }
    t.border();
    for (int y = 0; y < p.h; y++) { const float* b = t.row(y); float* o = p.row(y); for (int x = 0; x < p.w; x++) o[x] = 0.25f * (b[x - 1] + 2 * b[x] + b[x + 1]); }
}

// which way the borders run: along (cc, cs, ss: the products of the direction's parts), how clearly one way (0..1), how strong
struct Way { Plane cc, cs, ss, one, strong; Way(int w, int h) : cc(w, h), cs(w, h), ss(w, h), one(w, h), strong(w, h) {} };

static inline void find_way(const std::vector<Plane>& u, const std::vector<float>& weight, int blurs, Way& o)
{
    const int w = u[0].w, h = u[0].h;
    Plane &xx = o.cc, &xy = o.cs, &yy = o.ss, &t = o.one;
    for (int y = 0; y < h; y++) { memset(xx.row(y), 0, w * 4); memset(xy.row(y), 0, w * 4); memset(yy.row(y), 0, w * 4); }
    for (size_t c = 0; c < u.size(); c++) {
        const float k = weight[c]; if (k <= 0) continue;
        for (int y = 0; y < h; y++) {
            const float *a = u[c].row(y - 1), *b = u[c].row(y), *d = u[c].row(y + 1); float *p = xx.row(y), *q = xy.row(y), *r = yy.row(y);
            for (int x = 0; x < w; x++) {
                const float gx = (3 * (a[x + 1] - a[x - 1] + d[x + 1] - d[x - 1]) + 10 * (b[x + 1] - b[x - 1])) * (1.0f / 32);
                const float gy = (3 * (d[x - 1] - a[x - 1] + d[x + 1] - a[x + 1]) + 10 * (d[x] - a[x])) * (1.0f / 32);
                p[x] += k * gx * gx; q[x] += k * gx * gy; r[x] += k * gy * gy;
            }
        }
    }
    for (int i = 0; i < blurs; i++) { blur121(xx, t); blur121(xy, t); blur121(yy, t); }
    for (int y = 0; y < h; y++) {
        float *p = xx.row(y), *q = xy.row(y), *r = yy.row(y), *m = o.one.row(y), *g = o.strong.row(y);
        for (int x = 0; x < w; x++) {
            const float a = p[x], b = q[x], c = r[x], d = std::sqrt((a - c) * (a - c) + 4 * b * b) + 1e-12f, l1 = 0.5f * (a + c + d);
            // the direction across is the bigger one's; along it is turned by 90 degrees: cos2 = -(a - c) / d
            const float c2 = -(a - c) / d, s2 = -2 * b / d;
            p[x] = 0.5f * (1 + c2); r[x] = 0.5f * (1 - c2); q[x] = 0.5f * s2;
            const float k = d / (a + c + 1e-7f);
            m[x] = k; g[x] = std::sqrt(l1);
        }
    }
}

static inline void min_max3(const Plane& s, Plane& lo, Plane& hi)
{
    for (int y = 0; y < s.h; y++) {
        const float *a = s.row(y - 1), *b = s.row(y), *c = s.row(y + 1); float *l = lo.row(y), *g = hi.row(y);
        for (int x = 0; x < s.w; x++) {
            float n = std::min(b[x], std::min(std::min(a[x], c[x]), std::min(b[x - 1], b[x + 1]))), m = std::max(b[x], std::max(std::max(a[x], c[x]), std::max(b[x - 1], b[x + 1])));
            n = std::min(n, std::min(std::min(a[x - 1], a[x + 1]), std::min(c[x - 1], c[x + 1]))); m = std::max(m, std::max(std::max(a[x - 1], a[x + 1]), std::max(c[x - 1], c[x + 1])));
            l[x] = n; g[x] = m;
        }
    }
}

// Small letters, mesh, lamps (1) and borders (0): along a row or a column a border only goes up or only down, whatever its slope; letters go up
// and down all the time. One thin line does so once. Where all runs level or upright, a line of writing, less of it is enough: there are no
// steps that would have to go.
static inline void busy_of(const std::vector<Plane>& s, const std::vector<float>& weight, const Way& way, const Options& o, Plane& out)
{
    const int w = s[0].w, h = s[0].h; Plane ax(w, h), ay(w, h), all(w, h), t(w, h);
    for (size_t c = 0; c < s.size(); c++) {
        const float k = weight[c]; if (k <= 0) continue;
        for (int y = 0; y < h; y++) {
            const float *a = s[c].row(y - 1), *b = s[c].row(y), *d = s[c].row(y + 1); float *p = ax.row(y), *q = ay.row(y), *r = all.row(y);
            for (int x = 0; x < w; x++) {
                const float l = b[x] - b[x - 1], m = b[x] - b[x + 1], u = b[x] - a[x], v = b[x] - d[x];
                const float up = std::max(std::min(l, m), std::min(-l, -m)), side = std::max(std::min(u, v), std::min(-u, -v));
                p[x] += k * std::max(up - 0.5f * o.noise, 0.0f); q[x] += k * std::max(side - 0.5f * o.noise, 0.0f);
                r[x] += k * std::max(std::max(std::fabs(l), std::fabs(m)), std::max(std::fabs(u), std::fabs(v)));
            }
        }
    }
    for (int i = 0; i < 3; i++) { blur121(ax, t); blur121(ay, t); blur121(all, t); }
    for (int y = 0; y < h; y++) { const float *p = ax.row(y), *q = ay.row(y), *r = all.row(y), *cs = way.cs.row(y); float* z = out.row(y); for (int x = 0; x < w; x++) { const float slant = std::min(std::max((2 * std::fabs(cs[x]) - 0.06f) * 8, 0.0f), 1.0f); z[x] = std::min(std::max((std::max(p[x], q[x]) / (r[x] + 0.5f * o.noise) - o.level * (0.2f + 0.8f * slant)) * 6, 0.0f), 1.0f); } }
}

// ---- 1. steps become soft borders, at the old size. `where` = the picture that tells where borders run, `u` = the colours, only calmed

static inline void soften(std::vector<Plane>& u, std::vector<Plane>& where, const std::vector<float>& weight, const Options& o, Plane& clear, Plane& busy)
{
    const int w = u[0].w, h = u[0].h; const size_t n = u.size(); where = u;
    std::vector<Plane> lo(n, Plane(w, h)), hi(n, Plane(w, h)); Plane t(w, h), keep(w, h); Way way(w, h);
    for (Plane& p : where) p.border();
    find_way(where, weight, 4, way);
    busy_of(where, weight, way, o, busy);
    for (size_t c = 0; c < n; c++) {
        min_max3(where[c], lo[c], hi[c]);
        // what is one point thin has no border to climb: half of it would be gone. It keeps its strength (and its steps)
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            float& q = keep.row(y)[x]; if (way.one.row(y)[x] < 0.55f) continue; const float *a = where[c].row(y - 1) + x, *b = where[c].row(y) + x, *e = where[c].row(y + 1) + x, r = hi[c].row(y)[x] - lo[c].row(y)[x]; if (r < o.edge) continue;
            const float nx = std::sqrt(way.ss.row(y)[x]), ny = way.cs.row(y)[x] > 0 ? -std::sqrt(way.cc.row(y)[x]) : std::sqrt(way.cc.row(y)[x]);      // across
            auto at = [&](float X, float Y) { const int sx = X < 0 ? -1 : 1, sy = Y < 0 ? -1 : 1; const float fx = std::fabs(X), fy = std::fabs(Y); const float* z = sy < 0 ? a : e; return (b[0] * (1 - fx) + b[sx] * fx) * (1 - fy) + (z[0] * (1 - fx) + z[sx] * fx) * fy; };
            const float p = b[0] - at(nx, ny), m = b[0] - at(-nx, -ny); if (p * m > 0) q = std::max(q, std::min(std::fabs(p), std::fabs(m)) / r);
        }
    }
    for (size_t c = 0; c < n; c++) {
        for (int y = 0; y < h; y++) {
            const float *s = where[c].row(y), *one = way.one.row(y); float *l = lo[c].row(y), *g = hi[c].row(y);
            for (int x = 0; x < w; x++) {
                const float trust = std::min(std::max((one[x] - 0.55f) * 4, 0.0f), 1.0f), calm = std::min(std::max(3 - (g[x] - l[x]) / o.noise, 0.0f), 1.0f), k = 0.5f * trust * (1 - busy.row(y)[x]) * (1 - std::min(o.ridge * keep.row(y)[x], 1.0f)), d = o.noise * calm; clear.row(y)[x] = trust;
                l[x] = s[x] - std::max(std::min(d, s[x] - l[x]), k * (s[x] - l[x])); g[x] = s[x] + std::max(std::min(d, g[x] - s[x]), k * (g[x] - s[x]));
            }
        }
    }
    // from here on: how much of what is missing is put back. On a slant less, or a thin line there becomes a string of beads
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) busy.row(y)[x] = (1 - clear.row(y)[x] * (1 - busy.row(y)[x])) * (1 - 0.7f * way.one.row(y)[x] * std::min(2 * std::fabs(way.cs.row(y)[x]), 1.0f));
    const float e2 = 1 / (o.edge * o.edge * 0.25f);
    for (int i = 0; i < o.soften; i++) {
        if (i % 12 == 0) find_way(where, weight, 2, way);
        if (o.breath) o.breath();
        for (size_t c = 0; c < n; c++) {
            Plane& p = where[c];
            for (int y = 0; y < h; y++) {
                const float *a = p.row(y - 1), *b = p.row(y), *d = p.row(y + 1), *cc = way.cc.row(y), *cs = way.cs.row(y), *ss = way.ss.row(y), *one = way.one.row(y), *str = way.strong.row(y), *l = lo[c].row(y), *g = hi[c].row(y); float* q = t.row(y);
                for (int x = 0; x < w; x++) {
                    const float xx = b[x - 1] - 2 * b[x] + b[x + 1], yy = a[x] - 2 * b[x] + d[x], xy = 0.25f * (a[x - 1] - a[x + 1] - d[x - 1] + d[x + 1]);
                    const float along = cc[x] * xx + ss[x] * yy + 2 * cs[x] * xy, across = xx + yy - along;
                    const float flat = 1 / (1 + str[x] * str[x] * e2 * str[x] * str[x] * e2), k = one[x] * one[x];
                    const float v = b[x] + 0.24f * ((flat + (1 - flat) * k) * along + flat * across);
                    q[x] = std::min(std::max(v, l[x]), g[x]);
                }
            }
            std::swap(p.v, t.v); p.border();
        }
    }
    for (size_t c = 0; c < n; c++) {            // the colours: the pattern goes, nothing runs over a border
        for (int y = 0; y < h; y++) { const float* q = where[c].row(y); float* p = u[c].row(y); for (int x = 0; x < w; x++) p[x] = std::min(std::max(q[x], p[x] - o.noise), p[x] + o.noise); }
        u[c].border();
    }
}

// where the old picture has a step from one point to the next (1), and where it is shading that runs over several (0)
static inline void steps_of(const std::vector<Plane>& s, const std::vector<float>& weight, const Options& o, Plane& out)
{
    const int w = s[0].w, h = s[0].h; Plane close_by(w, h), pushed(w, h);
    for (size_t c = 0; c < s.size(); c++) {
        const float k = weight[c]; if (k <= 0) continue;
        for (int y = 0; y < h; y++) {
            const float *a2 = s[c].row(y - 3), *a = s[c].row(y - 1), *b = s[c].row(y), *d = s[c].row(y + 1), *d2 = s[c].row(y + 3); float *n = close_by.row(y), *f = pushed.row(y);
            for (int x = 0; x < w; x++) {
                const float g = std::max(std::max(std::fabs(b[x + 1] - b[x]), std::fabs(b[x] - b[x - 1])), std::max(std::fabs(d[x] - b[x]), std::fabs(b[x] - a[x])));
                const float r = std::max(std::fabs(b[x + 3] - b[x - 3]), std::fabs(d2[x] - a2[x])) * (1.0f / 6);
                n[x] += k * g; f[x] += k * r;
            }
        }
    }
    for (int y = 0; y < h; y++) {
        const float *n = close_by.row(y), *f = pushed.row(y); float* q = out.row(y);
        for (int x = 0; x < w; x++) {
            float a = (n[x] - 0.4f * o.edge) / o.edge, b = (n[x] / (f[x] + 1e-5f) - 1.35f) / 1.0f;
            a = std::min(std::max(a, 0.0f), 1.0f); b = std::min(std::max(b, 0.0f), 1.0f); q[x] = a * b;
        }
    }
    out.border();
}

// ---- 2. the new picture, S times the size, tile by tile. put(c, x, y, value)

// `c0`..`c0 + n`: parts that change together (the three colours, or the paint mask alone); each such group has its own two colours at a border
template <class Put> static inline void draw(const std::vector<Plane>& U, const std::vector<Plane>& Where, const std::vector<float>& Weight, const Plane& clear, int c0, int n, int S, const Options& o, Put put)
{
    const std::vector<Plane> u(U.begin() + c0, U.begin() + c0 + n), where(Where.begin() + c0, Where.begin() + c0 + n); std::vector<float> weight(Weight.begin() + c0, Weight.begin() + c0 + n); { float a = 0; for (float k : weight) a += k; for (float& k : weight) k *= 1.4f / a; }
    const int w = u[0].w, h = u[0].h; Plane st(w, h); steps_of(u, weight, o, st);
    // half-tones: a point that is only the border between two colours isn't a colour of its own; for the two colours it counts as the nearer one
    std::vector<Plane> full = u;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        st.row(y)[x] *= 0.45f + 0.55f * clear.row(y)[x]; if (st.row(y)[x] <= 0 || clear.row(y)[x] < 0.4f) continue; float xx = 0, xy = 0, yy = 0, d[8] = { 0 };
        for (int c = 0; c < n; c++) { const float *a = u[c].row(y - 1) + x, *b = u[c].row(y) + x, *e = u[c].row(y + 1) + x; const float gx = a[1] - a[-1] + e[1] - e[-1] + 2 * (b[1] - b[-1]), gy = e[-1] - a[-1] + e[1] - a[1] + 2 * (e[0] - a[0]); xx += weight[c] * gx * gx; xy += weight[c] * gx * gy; yy += weight[c] * gy * gy; d[c & 3] = gx; d[4 + (c & 3)] = gy; }
        const float q = std::sqrt((xx - yy) * (xx - yy) + 4 * xy * xy), l = 0.5f * (xx + yy + q); float nx = xy, ny = l - xx; if (std::fabs(l - yy) > std::fabs(l - xx)) { nx = l - yy; ny = xy; } const float r = std::sqrt(nx * nx + ny * ny); if (r < 1e-9f) continue; nx /= r; ny /= r;
        float dir2[4] = { 0 }, sl = 0; for (int c = 0; c < n; c++) { dir2[c] = nx * d[c] + ny * d[4 + c]; sl += weight[c] * dir2[c] * dir2[c]; } if (sl < 1e-8f) continue; sl = std::sqrt(sl); for (int c = 0; c < n; c++) dir2[c] *= weight[c] / sl;
        float s[9]; int lo = 4, hi = 4; for (int k = 0; k < 9; k++) { s[k] = 0; for (int c = 0; c < n; c++) s[k] += dir2[c] * u[c].row(y + k / 3 - 1)[x + k % 3 - 1]; if (s[k] < s[lo]) lo = k; if (s[k] > s[hi]) hi = k; }
        const float gap = s[hi] - s[lo]; if (gap < 0.8f * o.edge || lo == 4 || hi == 4) continue; const float t = (s[4] - s[lo]) / gap; if (t < 0.1f || t > 0.9f) continue; const int k = t < 0.5f ? lo : hi;
        // it must be a mix of the two: a grey rim between yellow and black is a colour of its own
        float len = 0, off = 0; for (int c = 0; c < n; c++) { const float p = u[c].row(y + lo / 3 - 1)[x + lo % 3 - 1], q = u[c].row(y + hi / 3 - 1)[x + hi % 3 - 1] - p, e = u[c].row(y)[x] - p - t * q; len += weight[c] * q * q; off += weight[c] * e * e; } if (off > o.mix * o.mix * len) continue;
        for (int c = 0; c < n; c++) full[c].row(y)[x] = u[c].row(y + k / 3 - 1)[x + k % 3 - 1];
    }
    for (Plane& p : full) p.border(); st.border();
    // the weights of a soft enlargement (cubic, 1/3 1/3) and of a wide bell over three points, at each of the S places inside an old point
    auto cub = [](float x) { x = std::fabs(x); return x < 1 ? (7 * x * x * x - 12 * x * x + 16.0f / 3) / 6 : x < 2 ? (-7.0f / 3 * x * x * x + 12 * x * x - 20 * x + 32.0f / 3) / 6 : 0.0f; };
    auto dcub = [](float x) { const float s = x < 0 ? -1.0f : 1.0f; x = std::fabs(x); return s * (x < 1 ? (21 * x * x - 24 * x) / 6 : x < 2 ? (-7 * x * x + 24 * x - 20) / 6 : 0.0f); };
    auto bell = [](float x) { x = std::fabs(x); return x < 0.5f ? 0.75f - x * x : x < 1.5f ? 0.5f * (1.5f - x) * (1.5f - x) : 0.0f; };
    std::vector<float> C(5 * S), dC(5 * S), B(3 * S);
    for (int p = 0; p < S; p++) { const float f = (p + 0.5f) / S - 0.5f; float a = 0; for (int k = -2; k <= 2; k++) a += C[5 * p + k + 2] = cub(f - k); for (int k = 0; k < 5; k++) { C[5 * p + k] /= a; dC[5 * p + k] = dcub(f - (k - 2)); } for (int k = -1; k <= 1; k++) B[3 * p + k + 1] = bell(f - k); }
    std::vector<float> cv(n * S * 5), gv(n * S * 5), pv(n * S * 5), A(n), Z(n), dir(n), V(n), T(n), GX(n), GY(n);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        if (!x && !(y & 7) && o.breath) o.breath();
        // is there anything here but one colour?
        float most = 0; for (int c = 0; c < n; c++) for (int j = -1; j <= 1; j++) { const float* r = where[c].row(y + j) + x; for (int i = -1; i <= 1; i++) most = std::max(most, std::fabs(r[i] - where[c].row(y)[x])); }
        float se = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) se = std::max(se, st.row(y + j)[x + i]);
        if (most < 0.5f / 255) { for (int c = 0; c < n; c++) { const float v = u[c].row(y)[x]; for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) put(c, x * S + i, y * S + j, v); } continue; }
        // rows first
        for (int c = 0; c < n; c++) for (int k = 0; k < 5; k++) { const float *r = u[c].row(y + k - 2) + x - 2, *q = where[c].row(y + k - 2) + x - 2; for (int i = 0; i < S; i++) { const float *z = &C[5 * i], *d = &dC[5 * i]; float a = 0, b = 0, e = 0; for (int m = 0; m < 5; m++) { a += z[m] * q[m]; b += d[m] * q[m]; e += z[m] * r[m]; } pv[(c * S + i) * 5 + k] = a; gv[(c * S + i) * 5 + k] = b; cv[(c * S + i) * 5 + k] = e; } }
        // the way the colour goes from one side to the other: from the nine points, joint for all parts
        for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) {
            const float *z = &C[5 * j], *d = &dC[5 * j];
            for (int c = 0; c < n; c++) { const float *a = &pv[(c * S + i) * 5], *b = &gv[(c * S + i) * 5], *e = &cv[(c * S + i) * 5]; float v = 0, t = 0, gx = 0, gy = 0; for (int k = 0; k < 5; k++) { v += z[k] * e[k]; t += z[k] * a[k]; gx += z[k] * b[k]; gy += d[k] * a[k]; } V[c] = v; T[c] = t; GX[c] = gx; GY[c] = gy; }
            if (se <= 0) { for (int c = 0; c < n; c++) put(c, x * S + i, y * S + j, V[c]); continue; }
            float xx = 0, xy = 0, yy = 0; for (int c = 0; c < n; c++) { xx += weight[c] * GX[c] * GX[c]; xy += weight[c] * GX[c] * GY[c]; yy += weight[c] * GY[c] * GY[c]; }
            const float q = std::sqrt((xx - yy) * (xx - yy) + 4 * xy * xy), l = 0.5f * (xx + yy + q); float nx = xy, ny = l - xx; if (std::fabs(l - yy) > std::fabs(l - xx)) { nx = l - yy; ny = xy; } const float r = std::sqrt(nx * nx + ny * ny); if (r < 1e-9f) { nx = 1; ny = 0; } else { nx /= r; ny /= r; }
            float sl = 0; for (int c = 0; c < n; c++) { dir[c] = nx * GX[c] + ny * GY[c]; sl += weight[c] * dir[c] * dir[c]; } sl = std::sqrt(sl) + 1e-9f; for (int c = 0; c < n; c++) dir[c] *= weight[c] / sl;
            float sa = 0, sb = 0, sv = 0;
            {                               // the two colours that meet here: the nine points, those on one side and those on the other
                float mn = 1e9f, mx = -1e9f, v9[9]; for (int k = 0; k < 9; k++) v9[k] = 0; for (int c = 0; c < n; c++) { const float *r0 = full[c].row(y - 1) + x - 1, *r1 = full[c].row(y) + x - 1, *r2 = full[c].row(y + 1) + x - 1; for (int k = 0; k < 3; k++) { v9[k] += dir[c] * r0[k]; v9[3 + k] += dir[c] * r1[k]; v9[6 + k] += dir[c] * r2[k]; } sv += dir[c] * T[c]; }
                // only what lies on a side counts for it: beside a thin outline the colour behind the outline is not this side's
                float s1[9], s2[9], l9 = 1e9f, h9 = -1e9f; const float ax = (i + 0.5f) / S - 0.5f, ay = (j + 0.5f) / S - 0.5f; for (int k = 0; k < 9; k++) { const float t = nx * (k % 3 - 1 - ax) + ny * (k / 3 - 1 - ay); s1[k] = std::min(std::max(o.side - t, 0.0f), 1.0f); s2[k] = std::min(std::max(o.side + t, 0.0f), 1.0f); l9 = std::min(l9, v9[k]); h9 = std::max(h9, v9[k]); }
                for (int k = 0; k < 9; k++) { mn = std::min(mn, v9[k] + (1 - s1[k]) * (h9 - l9)); mx = std::max(mx, v9[k] - (1 - s2[k]) * (h9 - l9)); } const float range = std::max(mx - mn, 0.0f) + 1e-6f;
                // what is clearly on one side counts alike: the usual colour there, not the farthest
                const float *bx = &B[3 * i], *by = &B[3 * j]; float wa = 0, wb = 0, W1[9], W2[9]; for (int k = 0; k < 9; k++) { const float g = bx[k % 3] * by[k / 3] + 0.002f, t = (v9[k] - mn) / range, a = std::min(std::max((0.5f - t) * 4, 0.0f), 1.0f), b = std::min(std::max((t - 0.5f) * 4, 0.0f), 1.0f); W1[k] = g * s1[k] * (a * a + 1e-5f) + 1e-9f; W2[k] = g * s2[k] * (b * b + 1e-5f) + 1e-9f; wa += W1[k]; wb += W2[k]; }
                for (int c = 0; c < n; c++) { float a = 0, b = 0; for (int k = 0; k < 9; k++) { const float v = full[c].row(y + k / 3 - 1)[x + k % 3 - 1]; a += W1[k] * v; b += W2[k] * v; } A[c] = a / wa; Z[c] = b / wb; sa += dir[c] * A[c]; sb += dir[c] * Z[c]; }
            }
            const float gap = sb - sa;
            // how far from the border, in new points; the border itself is one new point soft
            const float slope = std::max(sl, 0.35f * gap), dist = (sv - 0.5f * (sa + sb)) / (slope + 1e-6f) * S, f = std::min(std::max(dist * 0.8f + 0.5f, 0.0f), 1.0f);
            const float a = (i + 0.5f) / S - 0.5f, b = (j + 0.5f) / S - 0.5f; const int sx = a < 0 ? -1 : 1, sy = b < 0 ? -1 : 1; const float fa = std::fabs(a), fb = std::fabs(b);
            float k = (st.row(y)[x] * (1 - fa) + st.row(y)[x + sx] * fa) * (1 - fb) + (st.row(y + sy)[x] * (1 - fa) + st.row(y + sy)[x + sx] * fa) * fb; k *= std::min(gap / (0.6f * o.edge), 1.0f); k = std::max(k, 0.0f);
            // three colours within three points: two can't say it. Where the soft picture is no mix of the two, it stays
            if (n > 1 && k > 0) { float len = 1e-9f, on = 0, off = 0; for (int c = 0; c < n; c++) { const float q = Z[c] - A[c]; len += weight[c] * q * q; on += weight[c] * q * (V[c] - A[c]); } on = std::min(std::max(on / len, 0.0f), 1.0f); for (int c = 0; c < n; c++) { const float e = V[c] - A[c] - on * (Z[c] - A[c]); off += weight[c] * e * e; } k *= 1 - std::min(std::max((std::sqrt(off / len) - o.third) * 6, 0.0f), 1.0f); }
            for (int c = 0; c < n; c++) put(c, x * S + i, y * S + j, V[c] + k * (A[c] + (Z[c] - A[c]) * f - V[c]));
        }
    }
}

} // namespace skin
#include "gt5_skin_lines.h"
namespace skin {

// ---- a mask has a few fixed values (a hole, a dull rim, paint). Each step from one to the next is a mask of its own; their sum is the mask

static inline std::vector<float> levels_of(const Plane& u)
{
    std::vector<int> count(65); std::vector<float> sum(65), level(1, 0.0f); const int w = u.w, h = u.h;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const float *a = u.row(y - 1) + x, *b = u.row(y) + x, *e = u.row(y + 1) + x, v = b[0]; if (std::max(std::max(std::fabs(a[0] - v), std::fabs(e[0] - v)), std::max(std::fabs(b[-1] - v), std::fabs(b[1] - v))) > 3.0f / 255) continue; const int i = (int)(v * 64 + 0.5f); count[i]++; sum[i] += v; }
    const int least = std::max(30, w * h / 1500);
    for (int i = 4; i <= 60 && level.size() < 5; i++) { if (count[i] < least) continue; bool top = true; for (int d = -4; d <= 4; d++) if (d && i + d >= 0 && i + d <= 64 && (count[i + d] > count[i] || (count[i + d] == count[i] && d < 0))) top = false; if (top) level.push_back(sum[i] / count[i]); }
    level.push_back(1.0f); return level;
}

// ---- pictures of 8 bits a part, all of one size. `parts` = how many of the four parts count (4: with alpha). The result takes their place.

struct Picture { int w = 0, h = 0, parts = 4; std::vector<uint8_t> p; };

// next to a strong border the old packing shifts the tint of a point or two (a cyan rim beside red). They get the tint of the calm area
// behind them, where that is nearly their own colour; how light they are stays
static inline void tint(Plane& r, Plane& g, Plane& b)
{
    const int w = r.w, h = r.h; Plane* p[3] = { &r, &g, &b }; Plane range(w, h), lo(w, h), hi(w, h);
    for (Plane* q : p) { q->border(); min_max3(*q, lo, hi); for (int y = 0; y < h; y++) { float* d = range.row(y); const float *l = lo.row(y), *m = hi.row(y); for (int x = 0; x < w; x++) d[x] = std::max(d[x], m[x] - l[x]); } }
    const Plane R = r, G = g, B = b; range.border(); Plane close_by(w, h); grow(range, close_by, true);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const float here = close_by.row(y)[x]; if (here < 0.25f) continue; const float cr = R.row(y)[x], cg = G.row(y)[x], cb = B.row(y)[x], pushed = 0.2f * here; float s = 0, u = 0, v = 0; int many = 0;
        for (int j = std::max(y - 2, 0); j <= std::min(y + 2, h - 1); j++) for (int i = std::max(x - 2, 0); i <= std::min(x + 2, w - 1); i++) {
            const float q = range.row(j)[i]; if (q > 0.3f * here) continue; const float a = R.row(j)[i], e = G.row(j)[i], f = B.row(j)[i]; if (std::max(std::fabs(a - cr), std::max(std::fabs(e - cg), std::fabs(f - cb))) > pushed) continue;
            const float k = 1 / (q + 0.02f), l = 0.3f * a + 0.6f * e + 0.1f * f; s += k; u += k * (a - l); v += k * (f - l); many++;
        }
        if (many < 3) continue; const float l = 0.3f * cr + 0.6f * cg + 0.1f * cb; u /= s; v /= s; auto in = [](float z) { return std::min(std::max(z, 0.0f), 1.0f); }; r.row(y)[x] = in(l + u); b.row(y)[x] = in(l + v); g.row(y)[x] = in(l - (0.3f * u + 0.1f * v) / 0.6f);
    }
}

// In small letters, mesh and lamps every old point says something. Made small again the new picture must be the old one there: what is missing
// is put back, softly. Along slanting borders it is not done, it would bring their steps back
static inline void put_back(uint8_t* d, int W, int S, const Plane& old, const Plane& busy, const Options& o)
{
    const int w = old.w, h = old.h; Plane e(w, h); std::vector<float> f(S); std::vector<int> at(S); for (int i = 0; i < S; i++) { const float a = (i + 0.5f) / S - 0.5f; at[i] = a < 0 ? -1 : 1; f[i] = std::fabs(a); }
    for (int round = 0; round < 3; round++) {
        bool any = false; if (o.breath) o.breath();
        for (int y = 0; y < h; y++) { const float *p = old.row(y), *b = busy.row(y); float* q = e.row(y); for (int x = 0; x < w; x++) { int s = 0; for (int j = 0; j < S; j++) { const uint8_t* z = d + ((size_t)(y * S + j) * W + (size_t)x * S) * 4; for (int i = 0; i < S; i++) s += z[4 * i]; } const float v = p[x] * 255 - (float)s / (S * S); if (std::fabs(v) < 0.6f || b[x] <= 0) { q[x] = 0; continue; }
            const float *u = old.row(y - 1) + x, *m = old.row(y + 1) + x, *k = p + x, lo = std::min(std::min(std::min(u[-1], u[0]), std::min(u[1], k[-1])), std::min(std::min(k[1], m[-1]), std::min(std::min(m[0], m[1]), k[0]))), hi = std::max(std::max(std::max(u[-1], u[0]), std::max(u[1], k[-1])), std::max(std::max(k[1], m[-1]), std::max(std::max(m[0], m[1]), k[0])));
            const float n = o.noise * 255 * std::min(std::max(3 - (hi - lo) / o.noise, 0.0f), 1.0f);              // the pattern in calm shading stays away
            q[x] = b[x] * (v > n ? v - n : v < -n ? v + n : 0); any |= q[x] != 0; } }
        if (!any) return; e.border();
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            const float *b = e.row(y) + x, *a = e.row(y - 1) + x, *c = e.row(y + 1) + x; if (b[0] == 0 && b[-1] == 0 && b[1] == 0 && a[0] == 0 && c[0] == 0 && a[-1] == 0 && a[1] == 0 && c[-1] == 0 && c[1] == 0) continue;
            for (int j = 0; j < S; j++) { const float* k = at[j] < 0 ? a : c; uint8_t* z = d + ((size_t)(y * S + j) * W + (size_t)x * S) * 4; for (int i = 0; i < S; i++) { const float v = z[4 * i] + (b[0] * (1 - f[i]) + b[at[i]] * f[i]) * (1 - f[j]) + (k[0] * (1 - f[i]) + k[at[i]] * f[i]) * f[j]; z[4 * i] = (uint8_t)(std::min(std::max(v, 0.0f), 255.0f) + 0.5f); } }
        }
    }
}

// A gap of one empty point in a mask (up to 0.25: there the game leaves the place out). Between two points the game blends, so the gap was seen
// half as wide, with soft sides. With its full width it would be a hole the car never had
static inline void thin_holes(uint8_t* d, int W, int H, int S, const Plane& old)
{
    const int w = old.w, h = old.h; auto empty = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && old.row(y)[x] <= 0.25f; };
    auto wide = [&](int x, int y) { for (int b = -1; b <= 1; b += 2) for (int a = -1; a <= 1; a += 2) if (empty(x + a, y) && empty(x, y + b) && empty(x + a, y + b)) return true; return false; };
    std::vector<uint8_t> close_by; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (empty(x, y) && !wide(x, y)) { if (close_by.empty()) close_by.resize((size_t)w * h); for (int j = std::max(y - 1, 0); j <= std::min(y + 1, h - 1); j++) for (int i = std::max(x - 1, 0); i <= std::min(x + 1, w - 1); i++) if (!empty(i, j) || !wide(i, j)) close_by[(size_t)j * w + i] = 1; }
    if (close_by.empty()) return; std::vector<uint8_t> s((size_t)W * H); for (size_t i = 0; i < s.size(); i++) s[i] = d[4 * i];
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (close_by[(size_t)y * w + x]) for (int j = y * S; j < (y + 1) * S; j++) for (int i = x * S; i < (x + 1) * S; i++) {
        int sum = 0, of = 0; for (int b = -S / 2; b <= S / 2; b++) for (int a = -S / 2; a <= S / 2; a++) { const int X = std::min(std::max(i + a, 0), W - 1), Y = std::min(std::max(j + b, 0), H - 1), g = (2 * std::abs(a) == S ? 1 : 2) * (2 * std::abs(b) == S ? 1 : 2); sum += g * s[(size_t)Y * W + X]; of += g; }
        uint8_t& v = d[((size_t)j * W + i) * 4]; v = std::max(v, (uint8_t)(sum / of));
    }
}

// The game leaves out what lies at or under a limit (64 or 76). A gap barely deep enough lost a few steps when it was softened, and was a row of
// dashes then. As much is left out as was with the old picture, where the game blends between the points: in five by five of them, so that what is
// added goes evenly along the gap. And both sides keep away from the limit, or the gap would close again in the smaller versions
static inline void same_gaps(uint8_t* d, int W, int S, const Plane& old)
{
    const int w = old.w, h = old.h, limit[2] = { 64, 76 }; std::vector<float> f(S); std::vector<int> at(S); for (int i = 0; i < S; i++) { const float a = (i + 0.5f) / S - 0.5f; at[i] = a < 0 ? -1 : 1; f[i] = std::fabs(a); }
    Plane e[2] = { Plane(w, h), Plane(w, h) }; std::vector<uint8_t> close_by((size_t)w * h), low[2]; bool any = false;
    for (int k = 0; k < 2; k++) {
        const float L = (limit[k] + 0.5f) / 255; low[k].resize((size_t)w * h);           // how many of its S x S places each old point left out
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            const float *b = old.row(y) + x, *u = old.row(y - 1) + x, *m = old.row(y + 1) + x; const bool in = b[0] < L; uint8_t& n = low[k][(size_t)y * w + x];
            if ((u[-1] < L) == in && (u[0] < L) == in && (u[1] < L) == in && (b[-1] < L) == in && (b[1] < L) == in && (m[-1] < L) == in && (m[0] < L) == in && (m[1] < L) == in) { n = in ? S * S : 0; continue; }
            for (int j = 0; j < S; j++) { const float* z = at[j] < 0 ? u : m; for (int i = 0; i < S; i++) n += (b[0] * (1 - f[i]) + b[at[i]] * f[i]) * (1 - f[j]) + (z[0] * (1 - f[i]) + z[at[i]] * f[i]) * f[j] < L; }
            any = true; for (int j = std::max(y - 1, 0); j <= std::min(y + 1, h - 1); j++) for (int i = std::max(x - 1, 0); i <= std::min(x + 1, w - 1); i++) close_by[(size_t)j * w + i] |= 1 << k;
        }
    }
    if (!any) return;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int k = 0; k < 2; k++) if (close_by[(size_t)y * w + x] >> k & 1) {
        const int R = 12; int want = 0, has[2 * R + 2] = {};                             // has: how much would be left out if all were 12 darker ... 12 lighter
        for (int j = std::max(y - 2, 0); j <= std::min(y + 2, h - 1); j++) for (int i = std::max(x - 2, 0); i <= std::min(x + 2, w - 1); i++) {
            const int g = (3 - std::abs(i - x)) * (3 - std::abs(j - y)); want += g * low[k][(size_t)j * w + i];
            for (int b = 0; b < S; b++) { const uint8_t* z = d + ((size_t)(j * S + b) * W + (size_t)i * S) * 4; for (int a = 0; a < S; a++) has[std::min(std::max(z[4 * a] - limit[k] + R, 0), 2 * R + 1)] += g; }
        }
        int sum = 0, best = 0, least = 1 << 30; for (int t = 0; t <= 2 * R; t++) { sum += has[t]; const int off = std::abs(sum - want) * 16 + std::abs(t - R); if (off < least) { least = off; best = t; } }
        e[k].row(y)[x] = (float)(R - best);
    }
    for (int k = 0; k < 2; k++) { Plane t(w, h); blur121(e[k], t); e[k].border(); }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const float *b[2], *u[2], *m[2]; bool on = false; for (int k = 0; k < 2; k++) { b[k] = e[k].row(y) + x; u[k] = e[k].row(y - 1) + x; m[k] = e[k].row(y + 1) + x; for (int i = -1; i < 2; i++) on |= b[k][i] != 0 || u[k][i] != 0 || m[k][i] != 0; } if (!on && !close_by[(size_t)y * w + x]) continue;
        const float *p = old.row(y) + x, *o[2] = { old.row(y - 1) + x, old.row(y + 1) + x };
        for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) {
            float q[2]; for (int k = 0; k < 2; k++) { const float* z = at[j] < 0 ? u[k] : m[k]; q[k] = (b[k][0] * (1 - f[i]) + b[k][at[i]] * f[i]) * (1 - f[j]) + (z[0] * (1 - f[i]) + z[at[i]] * f[i]) * f[j]; }
            const float half = 0.5f * (q[0] + q[1]), off = std::min(std::max(0.5f * (q[1] - q[0]), -4.0f), 4.0f); q[0] = half - off; q[1] = half + off;       // light stays lighter than dark
            const float *r = o[at[j] > 0], was = 255 * ((p[0] * (1 - f[i]) + p[at[i]] * f[i]) * (1 - f[j]) + (r[0] * (1 - f[i]) + r[at[i]] * f[i]) * f[j]);       // never further than it was at this place
            uint8_t& z = d[((size_t)(y * S + j) * W + x * S + i) * 4]; const float v = z, t = std::min(std::max((v - 64) / 12, 0.0f), 1.0f), near1 = std::min(std::max(1 - (std::max(64 - v, v - 76) - 12) / 32, 0.0f), 1.0f);
            const float n = v + near1 * (q[0] * (1 - t) + q[1] * t), pushed = n < 64.5f ? n - std::min(3 + 2 * (64.5f - n), 14.0f) : n > 76.5f ? n + std::min(3 + 2 * (n - 76.5f), 14.0f) : 70.5f + 0.5f * (n - 70.5f); z = (uint8_t)(std::min(std::max(pushed, std::min(n, was)), std::max(n, was)) + 0.5f);
        }
    }
}

// The older games' half-tone along a border: a row of points that are by turns lighter and darker, with the light colour on this side of it and
// the dark one on that side. They become what they stood for. (A letter's stem has the same colour on both sides and stays.)
static inline void undot(Plane& p, const Options& o)
{
    const int w = p.w, h = p.h; p.border(); const Plane s = p;
    for (int y = 0; y < h; y++) {
        const float *r[5] = { s.row(y - 2), s.row(y - 1), s.row(y), s.row(y + 1), s.row(y + 2) }; float* q = p.row(y);
        for (int x = 0; x < w; x++) for (int way = 0; way < 2; way++) {
            const float v = r[2][x], u = way ? r[2][x - 1] : r[1][x], d = way ? r[2][x + 1] : r[3][x], m = 0.5f * (u + d), amp = std::fabs(v - m); if (amp < 1.5f * o.noise || std::fabs(u - d) > 0.3f * amp) continue;
            const float u2 = way ? r[2][x - 2] : r[0][x], d2 = way ? r[2][x + 2] : r[4][x], a = way ? r[1][x] : r[2][x - 1], b = way ? r[3][x] : r[2][x + 1];
            const float a1 = r[1][x - 1], a2 = way ? r[1][x + 1] : r[3][x - 1], b1 = way ? r[3][x - 1] : r[1][x + 1], b2 = r[3][x + 1];
            if (std::max(std::max(std::fabs(a1 - a), std::fabs(a2 - a)), std::max(std::fabs(b1 - b), std::fabs(b2 - b))) > 0.3f * amp) continue;      // calm on both sides
            const float lo = std::min(a, b) - 0.2f * amp, hi = std::max(a, b) + 0.2f * amp;
            if (std::min(std::fabs(u2 - v), std::fabs(d2 - v)) > 0.3f * amp || std::fabs(a - b) < 0.8f * amp || std::min(v, m) < lo || std::max(v, m) > hi) continue;
            q[x] = 0.5f * (v + m); break;
        }
    }
    p.border();
}

static inline void redraw(std::vector<Picture>& in, int S, const Options& o = Options())
{
    if (in.empty()) return;
    const int w = in[0].w, h = in[0].h; std::vector<Plane> u, where; std::vector<float> weight; std::vector<uint8_t*> part;
    for (const Picture& q : in) for (int c = 0; c < q.parts; c++) {
        Plane a(w, h); for (int y = 0; y < h; y++) { float* r = a.row(y); const uint8_t* s = &q.p[(size_t)y * w * 4 + c]; for (int x = 0; x < w; x++) r[x] = s[4 * x] * (1.0f / 255); }
        a.border(); u.push_back(std::move(a)); weight.push_back(c == 3 ? 0.8f : c == 1 ? 0.6f : 0.4f);
    }
    // what stands around each old point: nothing in the new picture leaves this
    std::vector<Plane> lo, hi; { Plane a(w, h), b(w, h); for (Plane& p : u) { p.border(); min_max3(p, a, b); a.border(); b.border(); Plane c(w, h), d(w, h); grow(a, c, false); grow(b, d, true); lo.push_back(std::move(c)); hi.push_back(std::move(d)); } }
    // lines are traced through colours and masks together, then those only a mask has: a gap in it runs straight on under stripes of colour
    std::vector<Plane> hole;
    { int c = 0; for (const Picture& q : in) { tint(u[c], u[c + 1], u[c + 2]); if (q.parts > 3) hole.push_back(u[c + 3]); for (int k = 0; k < q.parts; k++) undot(u[c + k], o); c += q.parts; } }
    Lines both[2], own[2]; std::vector<int> masks; { int c = 0; for (const Picture& q : in) { if (q.parts > 3) masks.push_back(c + 3); c += q.parts; } }
    if (o.lines) {
        for (int k = 0; k < 2; k++) both[k] = lift(u, weight, o, k ? -1.0f : 1.0f, masks);
        if (!masks.empty()) { std::vector<Plane> v; std::vector<float> wt; for (int c : masks) { v.push_back(std::move(u[c])); wt.push_back(weight[c]); } Options t = o; t.line_long = 24; t.soft = true; for (int k = 0; k < 2; k++) t.line_least = k ? 0.3f : 0.15f, own[k] = lift(v, wt, t, k ? -1.0f : 1.0f); for (size_t i = 0; i < masks.size(); i++) u[masks[i]] = std::move(v[i]); }
    }
    std::vector<Plane> plain = u; for (Plane& p : plain) p.border();
    // what is drawn together: three colours, or one step of a mask
    struct Group { int at, n, to; float low; }; std::vector<Group> group; std::vector<Plane> v; std::vector<float> wt; int c0 = 0;
    for (const Picture& q : in) {
        group.push_back({ (int)v.size(), 3, c0, 0 }); for (int c = 0; c < 3; c++) { v.push_back(std::move(u[c0 + c])); wt.push_back(weight[c0 + c]); }
        if (q.parts > 3) {
            const std::vector<float> L = levels_of(u[c0 + 3]);
            for (size_t k = 0; k + 1 < L.size(); k++) { Plane p = u[c0 + 3]; for (float& z : p.v) z = std::min(std::max(z, L[k]), L[k + 1]) - L[k]; group.push_back({ (int)v.size(), 1, c0 + 3, k ? 1.0f : 0.0f }); v.push_back(std::move(p)); wt.push_back(weight[c0 + 3]); }
        }
        c0 += q.parts;
    }
    u.swap(v); weight.swap(wt); Plane clear(w, h), busy(w, h); soften(u, where, weight, o, clear, busy);
    const int W = w * S, H = h * S;
    for (Picture& q : in) { q.w = W; q.h = H; q.p.assign((size_t)W * H * 4, 255); for (int c = 0; c < q.parts; c++) part.push_back(&q.p[c]); }
    for (const Group& g : group) draw(u, where, weight, clear, g.at, g.n, S, o, [&](int c, int x, int y, float z) { uint8_t& d = part[g.to + c][((size_t)y * W + x) * 4]; if (g.low > 0) z += d * (1.0f / 255); d = (uint8_t)(std::min(std::max(z, 0.0f), 1.0f) * 255 + 0.5f); });
    if (o.back) for (size_t c = 0; c < part.size(); c++) put_back(part[c], W, S, plain[c], busy, o);
    for (int c : masks) thin_holes(part[c], W, H, S, plain[c]);
    {   // a gap in a mask often parts two pieces of the picture, and the car's edge runs along its middle: finer, and the neighbour would show there
        std::vector<uint8_t*> colour = part, mask(part.size()), only; std::vector<Plane> ol, oh; for (int c : masks) { mask[c] = part[c]; colour[c] = nullptr; only.push_back(part[c]); ol.push_back(lo[c]); oh.push_back(hi[c]); } Options t = o; t.soft = true;
        for (int k = 1; k >= 0; k--) { draw_lines(colour, lo, hi, W, H, both[k], S, o); if (!masks.empty()) { draw_lines(mask, lo, hi, W, H, both[k], S, k ? o : t); draw_lines(only, ol, oh, W, H, own[k], S, k ? o : t); } }
    }
    { size_t m = 0; for (Picture& q : in) if (q.parts > 3) { Plane& a = hole[m++]; a.border(); same_gaps(&q.p[3], W, S, a); } }
    { int c = 0; for (Picture& q : in) for (int k = 0; k < q.parts; k++, c++) for (int y = 0; y < h; y++) {
        const float *l = lo[c].row(y), *g = hi[c].row(y); for (int j = 0; j < S; j++) { uint8_t* d = &q.p[((size_t)(y * S + j) * W) * 4 + k]; for (int x = 0; x < w; x++) { const uint8_t a = (uint8_t)(l[x] * 255 + 0.5f), b = (uint8_t)(g[x] * 255 + 0.5f); for (int i = 0; i < S; i++, d += 4) *d = std::min(std::max(*d, a), b); } }
    } }
    // a hole stays a hole, and nothing else becomes one: many parts are drawn wherever the mask is more than 0, and a dark gap (1 to 60 of 255) is
    // drawn there like the paint. Others begin at a quarter (64) or 0.3 (76). Only a border between the two sides of such a limit may move
    size_t m = 0; for (Picture& q : in) if (q.parts > 3) {
        const Plane& a = hole[m++]; std::vector<uint8_t> full;
        {   // a dark rim (under 56) beside a hole: its edge is too weak in the mask to be drawn there, so it is drawn by itself, as "empty or not"
            int rim = 0; std::vector<Plane> e(1, Plane(w, h)), where1; const std::vector<float> one(1, 1.0f); for (int y = 0; y < h; y++) { const float* r = a.row(y); float* d = e[0].row(y); for (int x = 0; x < w; x++) { d[x] = r[x] * 255 >= 0.5f; rim += x && (r[x] * 255 < 0.5f) != (r[x - 1] * 255 < 0.5f) && std::max(r[x], r[x - 1]) * 255 < 55.5f; } }
            if (rim >= 16) { Plane c1(w, h), b1(w, h); soften(e, where1, one, o, c1, b1); full.resize((size_t)W * H); draw(e, where1, one, c1, 0, 1, S, o, [&](int, int x, int y, float z) { full[(size_t)y * W + x] = z > 0.5f; }); }
        }
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            const int v = (int)(a.row(y)[x] * 255 + 0.5f); int low = 255, high = 0, dark = 0;
            for (int j = std::max(y - 1, 0); j <= std::min(y + 1, h - 1); j++) for (int i = std::max(x - 1, 0); i <= std::min(x + 1, w - 1); i++) { const int e = (int)(a.row(j)[i] * 255 + 0.5f); low = std::min(low, e); high = std::max(high, e); dark += e > 0 && e < 56; }
            int least = v < 56 || low ? std::min(v, 8) : 0, most = 255; for (int limit : { 64, 76 }) { if (low > limit) least = limit + 1; if (high <= limit) most = std::min(most, limit); }
            if (!full.empty() && v < 56 && !low && dark) { for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { const size_t at = (size_t)(y * S + j) * W + x * S + i; uint8_t& d = q.p[at * 4 + 3]; d = !full[at] ? 0 : (uint8_t)std::min(std::max((int)d, v ? least : 8), most); } continue; }
            for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { uint8_t& d = q.p[((size_t)(y * S + j) * W + x * S + i) * 4 + 3]; if (!v && d < 56) d = (uint8_t)(d < 28 ? 0 : (d - 28) * 2); d = (uint8_t)std::min(std::max((int)d, least), most); }
        }
    }
}

} // namespace skin
