// gt5_wet_rule.h - [wet] "Wet road" (GT5_WET): the parts without a game around them. gt5_wet.cpp uses them, linux/test_wet.cpp
// checks them. The look itself is in the runtime's libs/video/rsx_wet.h.
//
//   Water     from the game's own water and weather to what is shown: how wet the line and the rest look, how full the puddles
//             are, how many clouds there are
//   Ground    from the triangles the wheels roll on to where water would stand: a square a metre, worked out in tiles of 64
//   Line      where the wheels have rolled, all race
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>

namespace gt5wet {

inline float clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

// ---- the water -------------------------------------------------------------------------------------------------------------

// The game's numbers of one step of the race.
struct Weather {
    float line = 0, off = 0;     // water on the line and beside it, 0..1 (1 = a quarter of a millimetre)
    float rain = 0;              // 0..12
    float snow = 0;              // the share of it that is snow
    float clouds = 0;            // how much of the sky they cover, 0.1..0.9
};

struct Water {
    float line = 0, off = 0;     // as shown, 0..1
    float pool = 0, cover = 0, rain = 0;
    float time = 0;              // 0..512 s, for the drops' rings: goes on with the race
    bool begun = false, wet = false;
    float was = 0;

    // A quarter of the most water there can be already looks wet; the last half makes hardly a difference.
    static float look(float w) { return w <= 0.0f ? 0.0f : clamp01((1.0f - std::exp(-6.0f * w)) * 1.0025f); }

    // dt: seconds of the race. may_rain: this race has weather, the sky may show it before the first drop. true: it began anew
    // (another race, a restart).
    bool step(const Weather& w, float dt, bool may_rain)
    {
        const float fall = std::max(0.0f, w.rain) * (1.0f - clamp01(w.snow));
        const float o = clamp01(w.off), l = clamp01(w.line);
        const bool anew = !begun || o - was > 0.08f || was - o > 0.25f;
        dt = dt > 0.0f && dt < 1.0f ? dt : 0.0f;
        line = look(l);
        off = look(o);
        rain = std::pow(clamp01(fall / 8.0f), 0.7f);
        wet = o > 0.002f || l > 0.002f || fall > 0.02f || (!anew && pool > 0.01f);
        const float grey = clamp01((w.clouds - 0.25f) * 2.0f) * 0.9f;
        float want = wet || may_rain ? grey : 0.0f;
        if (fall > 0.02f) want = std::max(want, 0.75f + 0.25f * clamp01(fall / 4.0f));
        if (anew) {
            begun = true;
            pool = off;
            cover = want;
            time = 0.0f;
        } else {
            // Rain runs together where the ground is low: six times as fast as the road gets wet. Little rain fills them half.
            const float most = 0.35f + 0.65f * clamp01(fall / 6.0f);
            if (fall > 0.02f && pool < most) pool = std::min(most, pool + 6.0f * dt * fall / 18000.0f * clamp01(o * 12.0f));
            else if (fall <= 0.02f || pool > most) pool = std::max(0.0f, pool - std::max(dt / (o > 0.02f ? 900.0f : 240.0f), 0.7f * std::max(0.0f, was - o)));
            cover += (want - cover) * (1.0f - std::exp(-dt / 12.0f));
            if (std::fabs(cover - want) < 0.002f) cover = want;
            if (fall > 0.0f) time = std::fmod(time + dt, 512.0f);
        }
        was = o;
        return anew;
    }
};

// ---- the ground ------------------------------------------------------------------------------------------------------------

constexpr int kSide = 512, kTile = 64, kTiles = kSide / kTile;     // the map, squares of a metre (rsx_wet.h: RSX_WET_SIDE)
constexpr uint8_t kSoft = 0, kUnknown = 128, kHard = 255;          // the third byte of a square: grass and the like, not known, asphalt

struct Point { float x, y, z; };                                    // y up, as the course is drawn
struct Tri { uint32_t a, b, c; uint8_t hard; };

inline uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
inline float bef(const uint8_t* p) { const uint32_t v = be32(p); float f; memcpy(&f, &v, 4); return f; }

// The game's kinds of ground: 0 tarmac, 1 kerb, 2 green, 3 sand, 4 gravel, 5 dirt, 6 water, 7 stone, 8 wood, 9 pavement,
// 10-12 kerbs, 13 pebbles, 14 beach, 15 snow.
inline uint8_t hard_of(uint32_t kind)
{
    if (kind > 15) return kUnknown;
    return 1u << kind & 0x1F83u ? kHard : kSoft;
}

// As they lie in the game's memory: points of 12 bytes, triangles of 16 (the first three words' upper 24 bits are its points, the
// lowest byte of the first its surface). Triangles that can't be are left out; false when that is more than a few of them.
inline bool mesh_of(const uint8_t* pt, size_t npt, const uint8_t* tr, size_t ntr, const uint32_t kind[256], std::vector<Point>* points, std::vector<Tri>* tris)
{
    points->clear();
    tris->clear();
    points->reserve(npt);
    tris->reserve(ntr);
    size_t bad = 0;
    for (size_t i = 0; i < npt; i++, pt += 12) {
        Point p = { bef(pt), bef(pt + 4), bef(pt + 8) };
        if (!(std::fabs(p.x) < 5e4f && std::fabs(p.y) < 2e4f && std::fabs(p.z) < 5e4f)) { p = { 0, NAN, 0 }; bad++; }
        points->push_back(p);
    }
    if (bad * 50 > npt) return false;
    bad = 0;
    for (size_t i = 0; i < ntr; i++, tr += 16) {
        const uint32_t w = be32(tr);
        const Tri t = { w >> 8, be32(tr + 4) >> 8, be32(tr + 8) >> 8, hard_of(kind[w & 0xFF]) };
        if (t.a >= npt || t.b >= npt || t.c >= npt) { bad++; continue; }
        const Point &a = (*points)[t.a], &b = (*points)[t.b], &c = (*points)[t.c];
        if (!(a.y == a.y && b.y == b.y && c.y == c.y)) continue;
        const float ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z, vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
        const float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
        const float n = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (n < 1e-4f || std::fabs(ny) < 0.6f * n) continue;                     // a wall
        if (std::max({ std::fabs(ux), std::fabs(uz), std::fabs(vx), std::fabs(vz) }) > 2000.0f) continue;
        tris->push_back(t);
    }
    return ntr && bad * 50 <= ntr && !tris->empty();
}

inline int tile_at(float v) { return (int)std::floor(v / (float)kTile); }
inline int wrap(int v, int n) { v %= n; return v < 0 ? v + n : v; }
inline uint64_t key_of(int tx, int tz) { return (uint64_t)(uint32_t)tx << 32 | (uint32_t)tz; }

struct Tile { uint8_t low[kTile * kTile], hard[kTile * kTile]; bool any = false; };

class Ground {
public:
    // Takes the mesh; sorts the triangles by tile, and learns what "low" means on this course.
    void take(std::vector<Point>&& p, std::vector<Tri>&& t)
    {
        clear();
        p_ = std::move(p);
        t_ = std::move(t);
        for (size_t i = 0; i < t_.size(); i++) {
            const Point &a = p_[t_[i].a], &b = p_[t_[i].b], &c = p_[t_[i].c];
            const int x0 = tile_at(std::min({ a.x, b.x, c.x }) - kEdge), x1 = tile_at(std::max({ a.x, b.x, c.x }) + kEdge);
            const int z0 = tile_at(std::min({ a.z, b.z, c.z }) - kEdge), z1 = tile_at(std::max({ a.z, b.z, c.z }) + kEdge);
            for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) in_[key_of(x, z)].push_back((uint32_t)i);
        }
        learn();
    }
    void clear() { p_.clear(); t_.clear(); in_.clear(); done_.clear(); mid_ = 0.0f; high_ = 1.0f; }
    bool known() const { return !t_.empty(); }
    size_t triangles() const { return t_.size(); }
    size_t tiles() const { return in_.size(); }
    float middle() const { return mid_; }
    float spread() const { return high_ - mid_; }

    const Tile& tile(int tx, int tz)
    {
        const uint64_t k = key_of(tx, tz);
        const auto it = done_.find(k);
        if (it != done_.end()) return *it->second;
        if (done_.size() > 1500) done_.clear();
        std::unique_ptr<Tile> t(new Tile);
        make(tx, tz, t.get());
        return *(done_[k] = std::move(t));
    }

private:
    static constexpr int kEdge = 10, kWide = kTile + 2 * kEdge;    // a tile is worked out with what lies round it
    static constexpr float kNone = -1e9f;
    struct Work { float h[kWide * kWide]; uint8_t hard[kWide * kWide]; };

    // Heights at the middles of the squares; the highest where two roads cross.
    bool heights(int tx, int tz, Work* w) const
    {
        std::fill(w->h, w->h + kWide * kWide, kNone);
        memset(w->hard, kUnknown, sizeof w->hard);
        const auto it = in_.find(key_of(tx, tz));
        if (it == in_.end()) return false;
        const float ox = (float)(tx * kTile - kEdge) + 0.5f, oz = (float)(tz * kTile - kEdge) + 0.5f;
        for (uint32_t i : it->second) {
            const Tri& t = t_[i];
            const Point &a = p_[t.a], &b = p_[t.b], &c = p_[t.c];
            const float ax = a.x - ox, az = a.z - oz, bx = b.x - ox, bz = b.z - oz, cx = c.x - ox, cz = c.z - oz;
            const float d = (bx - ax) * (cz - az) - (cx - ax) * (bz - az);
            if (std::fabs(d) < 1e-6f) continue;
            const int x0 = std::max(0, (int)std::ceil(std::min({ ax, bx, cx }) - 0.001f)), x1 = std::min(kWide - 1, (int)std::floor(std::max({ ax, bx, cx }) + 0.001f));
            const int z0 = std::max(0, (int)std::ceil(std::min({ az, bz, cz }) - 0.001f)), z1 = std::min(kWide - 1, (int)std::floor(std::max({ az, bz, cz }) + 0.001f));
            for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) {
                const float px = (float)x - ax, pz = (float)z - az;
                const float u = (px * (cz - az) - (cx - ax) * pz) / d, v = ((bx - ax) * pz - px * (bz - az)) / d;
                if (u < -0.001f || v < -0.001f || u + v > 1.001f) continue;
                const float h = a.y + u * (b.y - a.y) + v * (c.y - a.y);
                const size_t at = (size_t)z * kWide + (size_t)x;
                if (h > w->h[at]) { w->h[at] = h; w->hard[at] = t.hard; }
            }
        }
        return true;
    }

    // How much the ground is a hollow here, in centimetres, less what runs off a slope. kNone: no ground, or only its rim.
    static float hollow(const Work& w, int x, int z)
    {
        const auto h = [&](int dx, int dz) { return w.h[(size_t)(z + dz) * kWide + (size_t)(x + dx)]; };
        const float h0 = h(0, 0);
        if (h0 == kNone) return kNone;
        static const int8_t dir[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { 1, -1 } };
        static const int8_t far_[2][3] = { { 2, 5, 9 }, { 1, 4, 6 } };             // straight and across the corner
        float sum = 0.0f, n = 0.0f, gx = 0.0f, gz = 0.0f;
        for (int d = 0; d < 4; d++) for (int r = 0; r < 3; r++) {
            const int s = far_[d >> 1][r];
            const float a = h(dir[d][0] * s, dir[d][1] * s), b = h(-dir[d][0] * s, -dir[d][1] * s);
            if (a == kNone || b == kNone) continue;
            const float c = (a + b) * 0.5f - h0;
            sum += std::max(-0.06f, std::min(0.06f, c));                           // a kerb or a bank isn't a hole
            n += 1.0f;
            if (r == 0 && d == 0) gx = (a - b) / (2.0f * (float)s);
            if (r == 0 && d == 1) gz = (a - b) / (2.0f * (float)s);
        }
        if (n < 3.0f) return kNone;
        const float slope = std::sqrt(gx * gx + gz * gz);
        return 100.0f * sum / n - 60.0f * std::max(0.0f, slope - 0.01f);
    }

    // On every course the lowest seventh of its hard ground gets the same number, so none is all puddles and none has none. But a
    // centimetre and a half is a puddle anywhere.
    void learn()
    {
        std::vector<uint64_t> all;
        for (const auto& i : in_) all.push_back(i.first);
        std::sort(all.begin(), all.end());
        std::vector<float> v;
        std::unique_ptr<Work> w(new Work);
        const size_t step = std::max<size_t>(1, all.size() / 90);
        for (size_t i = step / 2; i < all.size(); i += step) {
            if (!heights((int)(all[i] >> 32), (int)(uint32_t)all[i], w.get())) continue;
            for (int z = kEdge; z < kEdge + kTile; z += 3) for (int x = kEdge; x < kEdge + kTile; x += 3) {
                if (w->hard[(size_t)z * kWide + (size_t)x] != kHard) continue;
                const float s = hollow(*w, x, z);
                if (s != kNone) v.push_back(s);
            }
        }
        if (v.size() < 50) { mid_ = 0.0f; high_ = 0.6f; return; }
        const auto nth = [&](size_t n) { std::nth_element(v.begin(), v.begin() + (ptrdiff_t)n, v.end()); return v[n]; };
        mid_ = nth(v.size() / 2);
        high_ = std::max(mid_ + 0.15f, std::min(mid_ + 1.5f, nth(v.size() * 86 / 100)));
    }

    void make(int tx, int tz, Tile* t) const
    {
        memset(t->low, 96, sizeof t->low);
        memset(t->hard, kUnknown, sizeof t->hard);
        std::unique_ptr<Work> w(new Work);
        if (!heights(tx, tz, w.get())) return;
        t->any = true;
        constexpr int N = kTile + 2;
        std::vector<float> r((size_t)(N * N));
        for (int z = 0; z < N; z++) for (int x = 0; x < N; x++) {
            const float s = hollow(*w, x + kEdge - 1, z + kEdge - 1);
            r[(size_t)(z * N + x)] = s == kNone ? 0.38f : clamp01(0.5f + 0.2f * (s - mid_) / (high_ - mid_));
        }
        for (int z = 0; z < kTile; z++) for (int x = 0; x < kTile; x++) {
            float m = 0.0f;
            for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) m += r[(size_t)((z + j) * N + x + i)] * (float)((2 - (i != 1)) * (2 - (j != 1)));
            const size_t at = (size_t)(z * kTile + x);
            t->low[at] = (uint8_t)(m / 16.0f * 255.0f + 0.5f);
            t->hard[at] = w->hard[(size_t)(z + kEdge) * kWide + (size_t)(x + kEdge)];
        }
    }

    std::vector<Point> p_;
    std::vector<Tri> t_;
    std::unordered_map<uint64_t, std::vector<uint32_t>> in_;
    std::unordered_map<uint64_t, std::unique_ptr<Tile>> done_;
    float mid_ = 0.0f, high_ = 1.0f;
};

// ---- the line -------------------------------------------------------------------------------------------------------------

class Line {
public:
    Line() : last_(kLast) {}
    void clear() { at_.clear(); std::fill(last_.begin(), last_.end(), Last()); n_ = 0; }
    size_t rolled() const { return n_; }

    // A wheel is here, now (seconds, any clock). It counts once for the half metre it is on, however often it is asked for there: a
    // car that stands dries nothing.
    bool wheel(float x, float z, double now)
    {
        if (!(std::fabs(x) < 5e4f && std::fabs(z) < 5e4f)) return false;
        const int hx = (int)std::floor(x * 2.0f), hz = (int)std::floor(z * 2.0f);
        Last& l = last_[((uint32_t)hx * 0x9E3779B1u ^ (uint32_t)hz * 0x85EBCA77u) >> 7 & (kLast - 1)];
        const bool same = l.x == hx && l.z == hz && now - l.at < 0.4;
        l = { hx, hz, now };
        if (same) return false;
        n_++;
        // Over the four squares round it.
        const float fx = x - 0.5f, fz = z - 0.5f, tx = fx - std::floor(fx), tz = fz - std::floor(fz);
        const int ix = (int)std::floor(fx), iz = (int)std::floor(fz);
        for (int k = 0; k < 4; k++) {
            const float w = (k & 1 ? tx : 1.0f - tx) * (k >> 1 ? tz : 1.0f - tz);
            add(ix + (k & 1), iz + (k >> 1), (int)(w * kPass + 0.5f));
        }
        return true;
    }
    const uint8_t* tile(int tx, int tz) const
    {
        const auto it = at_.find(key_of(tx, tz));
        return it == at_.end() ? nullptr : it->second.get();
    }

private:
    // Two wheels one behind the other are two passes; with four half metres reaching a square, about twenty passes make a full line.
    static constexpr float kPass = 14.0f;
    static constexpr uint32_t kLast = 1u << 13;
    struct Last { int x = 0x7FFFFFFF, z = 0; double at = -1e9; };
    void add(int x, int z, int v)
    {
        if (v <= 0) return;
        const int tx = (int)std::floor((float)x / (float)kTile), tz = (int)std::floor((float)z / (float)kTile);
        std::unique_ptr<uint8_t[]>& t = at_[key_of(tx, tz)];
        if (!t) t.reset(new uint8_t[kTile * kTile]());
        uint8_t& b = t[(size_t)(wrap(z, kTile) * kTile + wrap(x, kTile))];
        b = (uint8_t)std::min(255, b + v);
    }
    std::unordered_map<uint64_t, std::unique_ptr<uint8_t[]>> at_;
    std::vector<Last> last_;
    size_t n_ = 0;
};

// ---- the map ---------------------------------------------------------------------------------------------------------------

// The middle of the map for a camera at v: on a tile's edge, so that whole tiles come and go.
inline int middle_for(float v) { return (int)std::floor(v / (float)kTile + 0.5f) * kTile; }

// Three of the four bytes of every square of the map round (mx, mz); the fourth, the noise, stays.
inline void fill_map(uint8_t* m, int mx, int mz, Ground* g, const Line& l)
{
    for (int j = 0; j < kTiles; j++) for (int i = 0; i < kTiles; i++) {
        const int tx = mx / kTile - kTiles / 2 + i, tz = mz / kTile - kTiles / 2 + j;
        const Tile& t = g->tile(tx, tz);
        const uint8_t* const line = l.tile(tx, tz);
        const int bx = wrap(tx, kTiles) * kTile, bz = wrap(tz, kTiles) * kTile;
        for (int z = 0; z < kTile; z++) {
            uint8_t* o = m + ((size_t)(bz + z) * kSide + (size_t)bx) * 4u;
            for (int x = 0; x < kTile; x++, o += 4) {
                const size_t at = (size_t)(z * kTile + x);
                o[0] = t.low[at];
                o[1] = line ? line[at] : 0;
                o[2] = t.hard[at];
            }
        }
    }
}

}  // namespace gt5wet
