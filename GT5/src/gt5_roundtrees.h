// gt5_roundtrees.h - "Round trees" (GT5_ROUND_TREES): the parts without a game around them. gt5_roundtrees.cpp hands in what lies in the
// game's memory, linux/test_roundtrees.cpp checks them.
//
// On most tracks a tree is one or two upright cards in the track's model, cut out of a picture, with the baked light in their corners.
// From a part of the model with such cards comes the same part with full trees in their place: more cards around the trunk, all of them bent, so
// that it is a tree from every side:
//
//   Picture   the small size of the part's picture, to know what of a card is leaves
//   find      the pieces that hang together; which are a tree, by their shape and by what the picture shows on them; pieces on one spot
//             belong to one tree
//   wings     a tree taken apart into half cards, from the trunk outward: where each points, which piece of the picture lies on it, how
//             far the leaves reach at each height. The model is cut into cells: what a cut leaves of a tree, a triangle or two, stays as it is
//   kind      from that outline: a narrow tree, a conifer, a bush or a broad crown (for the log)
//   write     corners in the part's own format. The light comes from the cards around: a corner between two of them has some of both
//
// Everything else in the part stays as it is, byte for byte. Lengths in metres, y up. The front of a triangle a, b, c is where
// (b - a) x (c - a) points.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <unordered_map>
#include <vector>

namespace roundtrees {

struct V3 { float x = 0, y = 0, z = 0; };
#ifdef ROUNDTREES_WHY
void why(int k, V3 at);                      // the test counts why a tree stays as it is
#define RT_WHY(k, at) why(k, at)
#else
#define RT_WHY(k, at) ((void)0)
#endif

inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(V3 a) { return std::sqrt(dot(a, a)); }
inline float clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// ---- the picture -----------------------------------------------------------------------------------------------------------

struct Picture {
    int w = 0, h = 0;
    std::vector<uint8_t> px;                 // r g b a
    const uint8_t* at(float u, float v) const
    {
        int x = (int)std::floor(u * (float)w) % w, y = (int)std::floor(v * (float)h) % h;
        if (x < 0) x += w;
        if (y < 0) y += h;
        return &px[4 * ((size_t)y * w + x)];
    }
};

// The game's packed pictures: 0x86, 0x87 and 0x88 are DXT1, DXT3 and DXT5.
inline size_t dxt_bytes(int w, int h, int format) { return (size_t)((w + 3) / 4) * ((h + 3) / 4) * (format == 0x86 ? 8 : 16); }
inline bool read_dxt(const uint8_t* d, size_t have, int w, int h, int format, Picture* out)
{
    if ((format != 0x86 && format != 0x87 && format != 0x88) || w < 1 || h < 1 || w > 4096 || h > 4096 || have < dxt_bytes(w, h, format)) return false;
    out->w = w; out->h = h;
    out->px.assign((size_t)w * h * 4, 0);
    for (int y = 0; y < h; y += 4)
        for (int x = 0; x < w; x += 4, d += format == 0x86 ? 8 : 16) {
            const uint8_t* const c = format == 0x86 ? d : d + 8;
            const unsigned c0 = c[0] | c[1] << 8, c1 = c[2] | c[3] << 8, bits = c[4] | c[5] << 8 | c[6] << 16 | (unsigned)c[7] << 24;
            int p[4][3];
            const unsigned two[2] = {c0, c1};
            for (int k = 0; k < 2; k++) { p[k][0] = (int)(two[k] >> 11) * 255 / 31; p[k][1] = (int)(two[k] >> 5 & 63) * 255 / 63; p[k][2] = (int)(two[k] & 31) * 255 / 31; }
            const bool four = c0 > c1 || format != 0x86;
            for (int k = 0; k < 3; k++) { p[2][k] = four ? (2 * p[0][k] + p[1][k]) / 3 : (p[0][k] + p[1][k]) / 2; p[3][k] = four ? (p[0][k] + 2 * p[1][k]) / 3 : 0; }
            uint64_t ab = 0;
            int a[8] = {255, 255, 255, 255, 255, 255, 255, 255};
            if (format == 0x87) for (int k = 7; k >= 0; k--) ab = ab << 8 | d[k];
            if (format == 0x88) {
                for (int k = 7; k >= 2; k--) ab = ab << 8 | d[k];
                a[0] = d[0]; a[1] = d[1];
                if (a[0] > a[1]) for (int k = 1; k < 7; k++) a[k + 1] = ((7 - k) * a[0] + k * a[1]) / 7;
                else { for (int k = 1; k < 5; k++) a[k + 1] = ((5 - k) * a[0] + k * a[1]) / 5; a[6] = 0; a[7] = 255; }
            }
            for (int j = 0; j < 4 && y + j < h; j++)
                for (int i = 0; i < 4 && x + i < w; i++) {
                    const int k = 4 * j + i, s = (int)(bits >> (2 * k) & 3);
                    uint8_t* const o = &out->px[4 * ((size_t)(y + j) * w + x + i)];
                    for (int e = 0; e < 3; e++) o[e] = (uint8_t)p[s][e];
                    o[3] = (uint8_t)(format == 0x88 ? a[ab >> (3 * k) & 7] : format == 0x87 ? (int)(ab >> (4 * k) & 15) * 17 : !four && s == 3 ? 0 : 255);
                }
        }
    return true;
}

// ---- the corners' format -----------------------------------------------------------------------------------------------------

// One value of a corner. type: 1 parts of 32767, 2 float, 3 half, 4 parts of 255, 6 three packed into 11, 11 and 10 bits.
struct Element { int at = -1, count = 0, type = 0; bool there() const { return at >= 0; } };
struct Format {
    int stride = 0;
    Element position, map, light, normal, colour, shade;      // shade: the place on the track's picture of baked shadows
    static int bytes(const Element& e) { return e.type == 1 || e.type == 3 ? 2 * e.count : e.type == 2 ? 4 * e.count : e.type == 4 ? e.count : e.type == 6 ? 4 : 99; }
    static bool fits(const Element& e, int stride_) { return !e.there() || (e.count >= 1 && e.count <= 4 && e.at + bytes(e) <= stride_); }
    bool ok() const
    {
        return stride >= 16 && stride <= 64 && position.there() && position.type == 2 && position.count == 3 && map.there() && map.count >= 2 && map.type >= 1 && map.type <= 4 && (!shade.there() || (shade.count == 2 && shade.type != 6)) &&
               (!light.there() || (light.count == 4 && (light.type == 3 || light.type == 4))) && (!normal.there() || normal.type == 6 || normal.count == 3) &&
               fits(position, stride) && fits(map, stride) && fits(light, stride) && fits(normal, stride) && fits(colour, stride) && fits(shade, stride);
    }
};

inline float half_to_float(uint16_t h)
{
    const int e = h >> 10 & 31, m = h & 1023;
    const float v = e == 0 ? std::ldexp((float)m, -24) : e == 31 ? 65504.0f : std::ldexp((float)(m | 1024), e - 25);
    return h & 0x8000 ? -v : v;
}
inline uint16_t float_to_half(float f)
{
    const uint16_t s = f < 0 ? 0x8000 : 0;
    f = std::fabs(f);
    if (!(f >= 5.9604645e-8f)) return s;
    if (f >= 65504.0f) return (uint16_t)(s | 0x7BFF);
    int e;
    std::frexp(f, &e);                                   // f = 0.5..1 * 2^e
    e += 14;                                             // its place in the half
    if (e <= 0) return (uint16_t)(s | (int)std::lround(std::ldexp(f, 24)));
    const int m = (int)std::lround(std::ldexp(f, 25 - e));       // 1024..2048
    return (uint16_t)(s | ((e << 10) + (m - 1024)));
}

inline void read(const uint8_t* corner, const Element& e, float out[4])
{
    const uint8_t* p = corner + e.at;
    for (int k = 0; k < 4; k++) out[k] = 0;
    if (e.type == 6) {
        const uint32_t w = (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
        const auto one = [](uint32_t v, int n) { return (float)((int32_t)(v << (32 - n)) >> (32 - n)) / (float)((1 << (n - 1)) - 1); };
        out[0] = one(w & 0x7FF, 11); out[1] = one(w >> 11 & 0x7FF, 11); out[2] = one(w >> 22, 10);
        return;
    }
    for (int k = 0; k < e.count; k++) {
        if (e.type == 1) out[k] = (float)(int16_t)(p[2 * k] << 8 | p[2 * k + 1]) / 32767.0f;
        else if (e.type == 2) { const uint32_t w = (uint32_t)p[4 * k] << 24 | p[4 * k + 1] << 16 | p[4 * k + 2] << 8 | p[4 * k + 3]; memcpy(&out[k], &w, 4); }
        else if (e.type == 3) out[k] = half_to_float((uint16_t)(p[2 * k] << 8 | p[2 * k + 1]));
        else out[k] = (float)p[k] / 255.0f;
    }
}
inline void write(uint8_t* corner, const Element& e, const float v[4])
{
    uint8_t* p = corner + e.at;
    if (e.type == 6) {
        const auto one = [](float f, int n) { return (uint32_t)std::lround(clamp(f, -1, 1) * (float)((1 << (n - 1)) - 1)) & ((1u << n) - 1); };
        const uint32_t w = one(v[0], 11) | one(v[1], 11) << 11 | one(v[2], 10) << 22;
        p[0] = (uint8_t)(w >> 24); p[1] = (uint8_t)(w >> 16); p[2] = (uint8_t)(w >> 8); p[3] = (uint8_t)w;
        return;
    }
    for (int k = 0; k < e.count; k++) {
        if (e.type == 1) { const int w = (int)std::lround(clamp(v[k], -1, 1) * 32767.0f); p[2 * k] = (uint8_t)(w >> 8); p[2 * k + 1] = (uint8_t)w; }
        else if (e.type == 2) { uint32_t w; memcpy(&w, &v[k], 4); for (int b = 0; b < 4; b++) p[4 * k + b] = (uint8_t)(w >> (24 - 8 * b)); }
        else if (e.type == 3) { const uint16_t w = float_to_half(v[k]); p[2 * k] = (uint8_t)(w >> 8); p[2 * k + 1] = (uint8_t)w; }
        else p[k] = (uint8_t)std::lround(clamp(v[k], 0, 1) * 255.0f);
    }
}

// ---- what is known of a piece of a picture ----------------------------------------------------------------------------------

struct Look {
    float cover = 0, changes = 0;            // the share that is leaves; how often a row changes between leaves and nothing
    float r = 0, g = 0, b = 0;               // what colour they are
    bool any = false;
    // Green or brown, not grey, not white; full of holes and with an uneven edge.
    bool leaves() const
    {
        const float most = std::max(r, std::max(g, b)), least = std::min(r, std::min(g, b));
        return any && g >= 1.05f * b && g > 0.62f * r && most < 200.0f && most - least > 0.10f * most && cover > 0.08f && cover < 0.93f && changes >= 2.2f;
    }
};
inline Look look_at(const Picture& p, float u0, float v0, float u1, float v1, int ref)
{
    Look k;
    const int x0 = std::max(0, (int)(u0 * p.w)), x1 = std::min(p.w, std::max(x0 + 1, (int)std::ceil(u1 * p.w)));
    const int y0 = std::max(0, (int)(v0 * p.h)), y1 = std::min(p.h, std::max(y0 + 1, (int)std::ceil(v1 * p.h)));
    double c[3] = {0, 0, 0};
    long n = 0, open = 0, turns = 0;
    for (int y = y0; y < y1; y++)
        for (int x = x0, was = -1; x < x1; x++) {
            const uint8_t* const q = &p.px[4 * ((size_t)y * p.w + x)];
            const int s = q[3] >= ref;
            n++;
            if (s) { open++; for (int e = 0; e < 3; e++) c[e] += q[e]; }
            if (was >= 0 && s != was) turns++;
            was = s;
        }
    if (!open) return k;
    k.any = true; k.cover = (float)open / (float)n; k.changes = (float)turns / (float)(y1 - y0);
    k.r = (float)(c[0] / open); k.g = (float)(c[1] / open); k.b = (float)(c[2] / open);
    return k;
}

constexpr int kLevels = 24;                  // heights an outline is taken at
struct Outline { float w[kLevels + 1] = {}; bool corner = false; };      // 0..1 of the wing's width; corner: leaves in its upper outer corner, as a hedge or a fence has

// The leaves on one wing: map(a, b, &u, &v) says where on the picture it is, a and b from 0 to 1 outward and up.
template <class Map> inline Outline outline_of(const Picture& p, const Map& map, int ref)
{
    float u = 0, v = 0;
    Outline o;
    constexpr int kAcross = 32;
    for (int j = 0; j <= kLevels; j++)
        for (int e = -1; e <= 1; e++) {
            const float b = clamp(((float)j + 0.33f * (float)e) / kLevels, 0.004f, 0.996f);
            for (int i = kAcross - 1; i >= 0; i--) {
                const float a = ((float)i + 0.5f) / kAcross;
                map(a, b, &u, &v);
                if (p.at(u, v)[3] < ref) continue;
                o.w[j] = std::max(o.w[j], std::min(1.0f, a + 1.0f / kAcross));
                break;
            }
        }
    int there = 0;
    for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) { map(0.82f + 0.18f * ((float)i + 0.5f) / 8, 0.86f + 0.14f * ((float)j + 0.5f) / 8, &u, &v); there += p.at(u, v)[3] >= ref; }
    o.corner = there > 9;
    return o;
}

// What has been looked at in one picture; a track has some 20 kinds of tree and thousands of trees.
struct Known {
    std::map<std::vector<int>, Look> looks;
    std::map<std::vector<int>, Outline> outlines;
};

// ---- a part of the model -----------------------------------------------------------------------------------------------------

struct Part {
    const uint8_t* corners = nullptr;
    int count = 0;
    std::vector<uint16_t> index;
    Format format;
    bool culled = false;                     // only fronts are drawn
    int ref = 128;                           // from which alpha on it is leaves
    const Picture* picture = nullptr;
    Known* known = nullptr;
};

struct Made {
    std::vector<uint8_t> corners;
    std::vector<uint16_t> index;
    int trees = 0, near_ = 0, left = 0;      // changed; of these with the most corners; found but left as they are
    int kinds[4] = {0, 0, 0, 0};             // narrow, conifer, bush, broad
    V3 lo, hi;                               // around all that was made
    double area_before = 0, area_after = 0;  // of the changed trees, as seen from the side, all around, what is drawn (m2)
    int triangles_before = 0, triangles_after = 0;
};

enum Kind { kNarrow = 0, kConifer = 1, kBush = 2, kBroad = 3 };

struct Corner { V3 p; float u, v, light[4], colour[4], shade[2]; int from; };
struct Tri { Corner c[3]; };                  // p: x outward from the trunk, y up from the foot, z 0: in the wing's own plane
struct Wing {
    float az = 0, x = 0, z = 0;              // where it points
    float reach = 0, slope = 0;              // slope: how much a card on a hillside rises outward, per metre; heights below are without it
    std::vector<Tri> side[2];                // what one sees from its left (0) and right; one empty: like the other
    float u0[2] = {0, 0}, du[2] = {0, 0}, v0[2] = {0, 0}, dv[2] = {0, 0};      // the picture: per metre outward and up
    bool bent[2] = {false, false};           // the picture is stretched on it here and there: its place comes from the triangles
    float w[kLevels + 1] = {};               // how far the leaves reach, metres
};
struct Tree {
    V3 foot, up{0, 1, 0}, ax{1, 0, 0}, az{0, 0, 1};      // some lean: up is along the trunk, the other two lie across
    V3 to(V3 p) const { p = p - foot; return {dot(p, ax), dot(p, up), dot(p, az)}; }
    V3 from(V3 p) const { return foot + ax * p.x + up * p.y + az * p.z; }
    V3 turned(V3 d) const { return ax * d.x + up * d.y + az * d.z; }
    float height = 0, reach = 0;
    std::vector<int> tris;                   // of the part
    std::vector<Wing> wings;
    int kind = kBroad;
};

// ---- finding ------------------------------------------------------------------------------------------------------------------

namespace detail {

struct Joined {
    std::vector<int> up;
    explicit Joined(int n) : up((size_t)n) { for (int i = 0; i < n; i++) up[(size_t)i] = i; }
    int of(int a) { while (up[(size_t)a] != a) a = up[(size_t)a] = up[(size_t)up[(size_t)a]]; return a; }
    void join(int a, int b) { up[(size_t)of(a)] = of(b); }
};

struct Plane { float x, z, d, area; };       // x * px + z * pz = d
struct Piece {
    std::vector<int> tris;
    V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    float u0 = 1e9f, v0 = 1e9f, u1 = -1e9f, v1 = -1e9f;
    V3 up;                                   // what is upright on the picture; its length: how much of the piece says so
    float cx() const { return 0.5f * (lo.x + hi.x); }
    float cz() const { return 0.5f * (lo.z + hi.z); }
};

inline V3 position(const Part& p, int i) { float f[4]; read(p.corners + (size_t)i * p.format.stride, p.format.position, f); return {f[0], f[1], f[2]}; }

inline void add_plane(std::vector<Plane>& all, float x, float z, float d, float area)
{
    for (Plane& q : all) {
        const float c = q.x * x + q.z * z;
        if (std::fabs(c) > 0.985f && std::fabs(q.d - (c > 0 ? d : -d)) < 0.35f) { q.area += area; return; }
    }
    all.push_back({x, z, d, area});
}

}  // namespace detail

// The trees of a part. left: how many looked like trees and are made another way than I know.
inline std::vector<Tree> find(const Part& part, int* left)
{
    using namespace detail;
    std::vector<Tree> out;
    const int n = part.count, m = (int)part.index.size() / 3;
    if (!part.format.ok() || !part.picture || !part.known || n < 3 || !m) return out;
    std::vector<V3> pos((size_t)n);
    Joined j(n);
    {
        std::unordered_map<uint64_t, int> at;
        at.reserve((size_t)n * 2);
        for (int i = 0; i < n; i++) {
            pos[(size_t)i] = position(part, i);
            const V3 q = pos[(size_t)i];
            if (!(std::fabs(q.x) < 1e5f && std::fabs(q.y) < 1e5f && std::fabs(q.z) < 1e5f)) return out;
            const uint64_t key = ((uint64_t)(int64_t)std::lround(q.x * 50) & 0xFFFFFF) << 40 ^ ((uint64_t)(int64_t)std::lround(q.z * 50) & 0xFFFFFF) << 16 ^ ((uint64_t)(int64_t)std::lround(q.y * 50) & 0xFFFF);
            const auto it = at.emplace(key, i);
            if (!it.second) j.join(i, it.first->second);
        }
    }
    for (int t = 0; t < m; t++) {
        const uint16_t* const i = &part.index[(size_t)t * 3];
        if (i[0] >= n || i[1] >= n || i[2] >= n) return out;
        if (i[0] == i[1] || i[1] == i[2] || i[0] == i[2]) continue;
        j.join(i[0], i[1]); j.join(i[1], i[2]);
    }
    std::vector<Piece> piece;
    {
        std::vector<int> number((size_t)n, -1);
        for (int t = 0; t < m; t++) {
            const uint16_t* const i = &part.index[(size_t)t * 3];
            if (i[0] == i[1] || i[1] == i[2] || i[0] == i[2]) continue;
            int& k = number[(size_t)j.of(i[0])];
            if (k < 0) { k = (int)piece.size(); piece.emplace_back(); }
            piece[(size_t)k].tris.push_back(t);
        }
    }
    // Which pieces are cards of a tree: upright, 2 to 50 m high, not much wider than high, and leaves on the picture.
    std::vector<int> good;
    for (size_t k = 0; k < piece.size(); k++) {
        Piece& p = piece[k];
        if (p.tris.size() > 96) { RT_WHY(0, pos[part.index[(size_t)p.tris[0] * 3]]); continue; }
        float all = 0, flat = 0, most = 0;
        for (int t : p.tris) {
            float uv[3][4];
            const uint16_t* const i = &part.index[(size_t)t * 3];
            for (int e = 0; e < 3; e++) {
                const V3 q = pos[i[e]];
                p.lo = {std::min(p.lo.x, q.x), std::min(p.lo.y, q.y), std::min(p.lo.z, q.z)};
                p.hi = {std::max(p.hi.x, q.x), std::max(p.hi.y, q.y), std::max(p.hi.z, q.z)};
                float* const f = uv[e];
                read(part.corners + (size_t)i[e] * part.format.stride, part.format.map, f);
                p.u0 = std::min(p.u0, f[0]); p.u1 = std::max(p.u1, f[0]); p.v0 = std::min(p.v0, f[1]); p.v1 = std::max(p.v1, f[1]);
            }
            const V3 a = pos[i[0]], b1 = pos[i[1]] - a, b2 = pos[i[2]] - a, c = cross(b1, b2);
            const float l = length(c), u1 = uv[1][0] - uv[0][0], u2 = uv[2][0] - uv[0][0], v1 = uv[1][1] - uv[0][1], v2 = uv[2][1] - uv[0][1], d = u1 * v2 - u2 * v1;
            all += l; flat += std::fabs(c.y);
            if (l <= most || std::fabs(d) < 1e-7f) continue;
            const V3 b = (b2 * u1 - b1 * u2) * (1 / d);                          // where the picture's v leads
            const float n = length(b);
            if (n > 0) { most = l; p.up = b * ((b.y < 0 ? -l : l) / n); }
        }
        const float h = p.hi.y - p.lo.y, w = std::hypot(p.hi.x - p.lo.x, p.hi.z - p.lo.z);
        if (h < 2 || h > 50 || w < 0.8f || w > 2.2f * h || all <= 0 || flat > 0.25f * all || most <= 0) { if (h >= 2) RT_WHY(1, p.lo); continue; }
        const float fu = std::floor(p.u0 + 0.001f), fv = std::floor(p.v0 + 0.001f);
        if (p.u1 - fu > 1.05f || p.v1 - fv > 1.05f) { RT_WHY(2, p.lo); continue; }                    // the picture more than once: a wall of trees
        const std::vector<int> key = {(int)std::lround((p.u0 - fu) * 64), (int)std::lround((p.v0 - fv) * 64), (int)std::lround((p.u1 - fu) * 64), (int)std::lround((p.v1 - fv) * 64), part.ref};
        auto it = part.known->looks.find(key);
        if (it == part.known->looks.end()) it = part.known->looks.emplace(key, look_at(*part.picture, p.u0 - fu, p.v0 - fv, std::min(1.0f, p.u1 - fu), std::min(1.0f, p.v1 - fv), part.ref)).first;
        if (it->second.leaves()) good.push_back((int)k); else RT_WHY(3, p.lo);
    }
    // Pieces on one spot are one tree.
    std::vector<std::vector<int>> group;
    {
        std::unordered_map<uint64_t, std::vector<int>> spot;
        const auto key = [](int x, int z) { return (uint64_t)(uint32_t)x << 32 | (uint32_t)z; };
        for (int k : good) {
            const Piece& p = piece[(size_t)k];
            const int x = (int)std::floor(p.cx() / 2), z = (int)std::floor(p.cz() / 2);
            int found = -1;
            for (int a = -1; a <= 1 && found < 0; a++)
                for (int b = -1; b <= 1 && found < 0; b++) {
                    const auto it = spot.find(key(x + a, z + b));
                    if (it == spot.end()) continue;
                    for (int g : it->second) {
                        const Piece& q = piece[(size_t)group[(size_t)g][0]];
                        const float hp = p.hi.y - p.lo.y, hq = q.hi.y - q.lo.y;
                        if (std::hypot(p.cx() - q.cx(), p.cz() - q.cz()) < 0.6f && std::fabs(p.lo.y - q.lo.y) < 0.3f * hq && hp > 0.5f * hq && hq > 0.5f * hp) { found = g; break; }
                    }
                }
            if (found >= 0) { group[(size_t)found].push_back(k); continue; }
            spot[key(x, z)].push_back((int)group.size());
            group.push_back({k});
        }
    }
    for (const auto& g : group) {
        Tree t;
        V3 up;
        for (int k : g) { const Piece& p = piece[(size_t)k]; t.tris.insert(t.tris.end(), p.tris.begin(), p.tris.end()); up = up + p.up; }
        up = up * (1 / length(up));
        bool fine = up.y > 0.88f;
        for (int k : g) { const Piece& p = piece[(size_t)k]; fine &= dot(p.up, up) > 0.99f * length(p.up); }
        if (up.y > 0.9998f) up = {0, 1, 0};
        t.up = up;
        t.ax = V3{1, 0, 0} - up * up.x;
        t.ax = t.ax * (1 / length(t.ax));
        t.az = cross(t.ax, up);
        t.foot = {piece[(size_t)g[0]].cx(), piece[(size_t)g[0]].lo.y, piece[(size_t)g[0]].cz()};
        V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        std::vector<Plane> planes;
        for (int k : t.tris) {
            const uint16_t* const i = &part.index[(size_t)k * 3];
            const V3 a = t.to(pos[i[0]]), b = t.to(pos[i[1]]), c = t.to(pos[i[2]]), n = cross(b - a, c - a);
            for (const V3& q : {a, b, c}) { lo = {std::min(lo.x, q.x), std::min(lo.y, q.y), std::min(lo.z, q.z)}; hi = {std::max(hi.x, q.x), std::max(hi.y, q.y), std::max(hi.z, q.z)}; }
            const float l = length(n), s = std::hypot(n.x, n.z);
            if (s > 1e-6f && s > 0.9f * l) add_plane(planes, n.x / s, n.z / s, (n.x * a.x + n.z * a.z) / s, l);
        }
        const float size = 0.5f * std::max(hi.x - lo.x, hi.z - lo.z);
        // The trunk: the line all cards share. With one card, its middle.
        double a = 0, b = 0, c = 0, e = 0, f = 0;
        for (const Plane& q : planes) { a += q.area * q.x * q.x; b += q.area * q.x * q.z; c += q.area * q.z * q.z; e += q.area * q.x * q.d; f += q.area * q.z * q.d; }
        const double det = a * c - b * b, sum = a + c;
        float x = 0.5f * (lo.x + hi.x), z = 0.5f * (lo.z + hi.z);
        if (det > 0.02 * sum * sum) { x = (float)((e * c - f * b) / det); z = (float)((f * a - e * b) / det); }
        fine = fine && !planes.empty() && std::hypot(x - 0.5f * (lo.x + hi.x), z - 0.5f * (lo.z + hi.z)) < 0.6f * size + 0.1f;
        for (const Plane& q : planes) if (std::fabs(q.x * x + q.z * z - q.d) > 0.2f + 0.06f * size) fine = false;
        t.foot = t.from({x, lo.y, z});
        t.height = hi.y - lo.y;
        if (fine) out.push_back(std::move(t)); else { (*left)++; RT_WHY(4, t.foot); }
    }
    return out;
}

// ---- taking apart -------------------------------------------------------------------------------------------------------------

// The value at (r, y) in the wing's plane: inside a triangle of that side, else at the nearest one.
inline Corner sample(const Wing& w, int side, float r, float y)
{
    const std::vector<Tri>& all = w.side[side].empty() ? w.side[side ^ 1] : w.side[side];
    float best = -1e9f, k[3] = {1, 0, 0};
    const Tri* at = &all[0];
    for (const Tri& t : all) {
        const float x0 = t.c[0].p.x, y0 = t.c[0].p.y, x1 = t.c[1].p.x - x0, y1 = t.c[1].p.y - y0, x2 = t.c[2].p.x - x0, y2 = t.c[2].p.y - y0, d = x1 * y2 - x2 * y1;
        if (std::fabs(d) < 1e-6f) continue;
        const float b = ((r - x0) * y2 - x2 * (y - y0)) / d, c = (x1 * (y - y0) - (r - x0) * y1) / d, a = 1 - b - c, least = std::min(a, std::min(b, c));
        if (least > best) { best = least; at = &t; k[0] = a; k[1] = b; k[2] = c; }
        if (best >= 0) break;
    }
    float s = 0;
    for (float& v : k) s += v = std::max(0.0f, v);
    Corner o = at->c[k[0] >= k[1] && k[0] >= k[2] ? 0 : k[1] >= k[2] ? 1 : 2];
    for (int i = 0; i < 4; i++) {
        o.light[i] = (at->c[0].light[i] * k[0] + at->c[1].light[i] * k[1] + at->c[2].light[i] * k[2]) / s;
        o.colour[i] = (at->c[0].colour[i] * k[0] + at->c[1].colour[i] * k[1] + at->c[2].colour[i] * k[2]) / s;
    }
    for (int i = 0; i < 2; i++) o.shade[i] = (at->c[0].shade[i] * k[0] + at->c[1].shade[i] * k[1] + at->c[2].shade[i] * k[2]) / s;
    return o;
}

// Where on the picture a spot of the wing lies.
inline void place(const Wing& w, int side, float r, float y, float* u, float* v)
{
    if (!w.bent[side]) { *u = w.u0[side] + w.du[side] * r; *v = w.v0[side] + w.dv[side] * y; return; }
    const std::vector<Tri>& all = w.side[side].empty() ? w.side[side ^ 1] : w.side[side];
    float best = -1e9f;
    for (const Tri& t : all) {
        const float x0 = t.c[0].p.x, y0 = t.c[0].p.y, x1 = t.c[1].p.x - x0, y1 = t.c[1].p.y - y0, x2 = t.c[2].p.x - x0, y2 = t.c[2].p.y - y0, d = x1 * y2 - x2 * y1;
        if (std::fabs(d) < 1e-3f) continue;
        const float b = ((r - x0) * y2 - x2 * (y - y0)) / d, c = (x1 * (y - y0) - (r - x0) * y1) / d, a = 1 - b - c, least = std::min(a, std::min(b, c));
        if (least <= best) continue;
        best = least;
        *u = a * t.c[0].u + b * t.c[1].u + c * t.c[2].u; *v = a * t.c[0].v + b * t.c[1].v + c * t.c[2].v;
        if (best >= 0) return;
    }
}

inline float width_at(const float* w, float b)
{
    const float f = clamp(b, 0, 1) * kLevels;
    const int k = std::min(kLevels - 1, (int)f);
    return w[k] + (w[k + 1] - w[k]) * (f - (float)k);
}

// false: made in a way I don't know, it stays as it is.
inline bool take_apart(const Part& part, Tree* tree)
{
    Tree& t = *tree;
    for (int k : t.tris) {
        const uint16_t* const i = &part.index[(size_t)k * 3];
        const V3 p[3] = {t.to(detail::position(part, i[0])), t.to(detail::position(part, i[1])), t.to(detail::position(part, i[2]))};
        const V3 n = cross(p[1] - p[0], p[2] - p[0]);
        const float s = std::hypot(n.x, n.z);
        if (s < 1e-6f || s < 0.8f * length(n)) continue;                       // a leaf lying flat
        const float dx = -n.z / s, dz = n.x / s;
        for (int way = -1; way <= 1; way += 2) {
            const float x = dx * (float)way, z = dz * (float)way;
            float out = 0;
            for (const V3& q : p) out = std::max(out, q.x * x + q.z * z);
            if (out < 0.12f) continue;
            const float az = std::atan2(z, x);
            Wing* w = nullptr;
            for (Wing& q : t.wings) if (q.x * x + q.z * z > 0.966f) { w = &q; break; }          // 15 degrees
            if (!w) { t.wings.emplace_back(); w = &t.wings.back(); w->az = az; w->x = x; w->z = z; }
            w->reach = std::max(w->reach, out);
            Tri q;
            for (int e = 0; e < 3; e++) {
                const uint8_t* const c = part.corners + (size_t)i[e] * part.format.stride;
                float f[4];
                q.c[e].p = {p[e].x * x + p[e].z * z, p[e].y, 0};
                read(c, part.format.map, f); q.c[e].u = f[0]; q.c[e].v = f[1];
                if (part.format.light.there()) read(c, part.format.light, q.c[e].light); else for (float& v : q.c[e].light) v = 1;
                if (part.format.colour.there()) read(c, part.format.colour, q.c[e].colour); else for (float& v : q.c[e].colour) v = 1;
                if (part.format.shade.there()) { read(c, part.format.shade, f); q.c[e].shade[0] = f[0]; q.c[e].shade[1] = f[1]; } else q.c[e].shade[0] = q.c[e].shade[1] = 0;
                q.c[e].from = i[e];
            }
            // Its left is where az grows: the side vector (-z, x).
            w->side[n.x * -w->z + n.z * w->x > 0 ? 0 : 1].push_back(q);
        }
    }
    float reach = 0;
    for (const Wing& w : t.wings) reach = std::max(reach, w.reach);
    t.wings.erase(std::remove_if(t.wings.begin(), t.wings.end(), [&](const Wing& w) { return w.reach < 0.3f * reach; }), t.wings.end());
    if (t.wings.size() < 2 || t.wings.size() > 8 || reach < 0.4f) { RT_WHY(5, t.foot); return false; }
    t.reach = reach;
    std::sort(t.wings.begin(), t.wings.end(), [](const Wing& a, const Wing& b) { return a.az < b.az; });
    float low = 1e9f, high = -1e9f;
    for (Wing& w : t.wings) {
        for (int s = 0; s < 2; s++) {
            if (w.side[s].empty()) continue;
            // The picture's place on it, from its largest triangle; the others must agree.
            const Tri* big = nullptr;
            float most = 0;
            for (const Tri& q : w.side[s]) {
                const float a = std::fabs((q.c[1].p.x - q.c[0].p.x) * (q.c[2].p.y - q.c[0].p.y) - (q.c[2].p.x - q.c[0].p.x) * (q.c[1].p.y - q.c[0].p.y));
                if (a > most) { most = a; big = &q; }
            }
            if (!big || most < 0.05f) { RT_WHY(6, t.foot); return false; }
            const Corner* const c = big->c;
            const float x1 = c[1].p.x - c[0].p.x, y1 = c[1].p.y - c[0].p.y, x2 = c[2].p.x - c[0].p.x, y2 = c[2].p.y - c[0].p.y, d = x1 * y2 - x2 * y1;
            const float ux = ((c[1].u - c[0].u) * y2 - (c[2].u - c[0].u) * y1) / d, uy = (x1 * (c[2].u - c[0].u) - x2 * (c[1].u - c[0].u)) / d;
            const float vx = ((c[1].v - c[0].v) * y2 - (c[2].v - c[0].v) * y1) / d, vy = (x1 * (c[2].v - c[0].v) - x2 * (c[1].v - c[0].v)) / d;
            const float span = std::fabs(ux) * w.reach + std::fabs(vy) * t.height;
            if (std::fabs(uy) * t.height > 0.5f * span || std::fabs(ux) < 1e-6f || std::fabs(vy) < 1e-6f || std::fabs(vx) > 0.7f * std::fabs(vy)) { RT_WHY(7, t.foot); return false; }     // it lies
            w.du[s] = ux; w.dv[s] = vy;
            w.u0[s] = c[0].u - ux * c[0].p.x; w.v0[s] = c[0].v - vy * c[0].p.y - vx * c[0].p.x;
            float off = 0;
            for (const Tri& q : w.side[s])
                for (const Corner& k : q.c) off = std::max(off, std::fabs(w.u0[s] + ux * k.p.x - k.u) + std::fabs(w.v0[s] + vy * k.p.y + vx * k.p.x - k.v));
            if (off > 0.5f * span) { RT_WHY(8, t.foot); return false; }
            w.bent[s] = off > 0.06f * span + 0.004f;
            // A card on a slope: taken level, and put back when it is written.
            const float slope = w.bent[s] ? 0 : -vx / vy;
            if (s && !w.side[0].empty() && std::fabs(slope - w.slope) > 0.05f) { RT_WHY(8, t.foot); return false; }
            w.slope = slope;
            for (Tri& q : w.side[s]) for (Corner& k : q.c) { k.p.y -= slope * k.p.x; low = std::min(low, k.p.y); high = std::max(high, k.p.y); }
        }
        for (int s = 0; s < 2; s++) if (w.side[s].empty()) { const int o = s ^ 1; w.u0[s] = w.u0[o]; w.du[s] = w.du[o]; w.v0[s] = w.v0[o]; w.dv[s] = w.dv[o]; w.bent[s] = w.bent[o]; }
    }
    if (high - low < 1.5f) { RT_WHY(6, t.foot); return false; }
    // How much of its height times its reach the fullest wing covers. A whole tree: 0.6 and more on all tracks looked at; what a cut left: less.
    float cover = 0;
    for (const Wing& w : t.wings)
        for (const auto& side : w.side) {
            float a = 0;
            for (const Tri& q : side) {
                const float from = std::min(q.c[0].p.x, std::min(q.c[1].p.x, q.c[2].p.x)), to = std::max(q.c[0].p.x, std::max(q.c[1].p.x, q.c[2].p.x));
                const V3 n = cross(q.c[1].p - q.c[0].p, q.c[2].p - q.c[0].p);
                if (to > from) a += 0.5f * std::fabs(n.z) * clamp(to / (to - from), 0, 1);
            }
            cover = std::max(cover, a / (w.reach * (high - low)));
        }
    if (cover < 0.6f) { RT_WHY(14, t.foot); return false; }
    t.foot = t.from({0, low, 0}); t.height = high - low;
    for (Wing& w : t.wings) {
        for (int s = 0; s < 2; s++) w.v0[s] += w.dv[s] * low;
        for (auto& side : w.side) for (Tri& q : side) for (Corner& k : q.c) k.p.y -= low;
        // How far its leaves reach: on the picture, and no further than the card.
        bool corner = false;
        for (int s = 0; s < 2; s++) {
            if (w.side[s].empty()) continue;
            const float u0 = w.u0[s], du = w.du[s] * w.reach, v0 = w.v0[s], dv = w.dv[s] * t.height;
            std::vector<int> key = {(int)std::lround((u0 - std::floor(u0)) * 256), (int)std::lround(du * 256), (int)std::lround((v0 - std::floor(v0)) * 256), (int)std::lround(dv * 256), part.ref};
            if (w.bent[s]) for (const Tri& q : w.side[s]) for (const Corner& k : q.c) for (float f : {k.p.x / w.reach, k.p.y / t.height, k.u, k.v}) key.push_back((int)std::lround(f * 64));
            auto it = part.known->outlines.find(key);
            if (it == part.known->outlines.end()) it = part.known->outlines.emplace(key, outline_of(*part.picture, [&](float a, float b, float* u, float* v) { place(w, s, a * w.reach, b * t.height, u, v); }, part.ref)).first;
            float top = 0;                                                       // how wide the card itself is up there
            for (int j = 0; j <= kLevels; j++) {
                const float y = clamp((float)j / kLevels, 0.002f, 0.998f) * t.height;
                float card = 0;
                for (const Tri& q : w.side[s])
                    for (int e = 0; e < 3; e++) {
                        const V3 a = q.c[e].p, b = q.c[(e + 1) % 3].p;
                        if ((a.y - y) * (b.y - y) > 0 || a.y == b.y) continue;
                        card = std::max(card, a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y));
                    }
                if (j >= kLevels * 7 / 8) top = std::max(top, card);
                w.w[j] = std::max(w.w[j], std::min(card, it->second.w[j] * w.reach));
            }
            corner |= it->second.corner && top > 0.9f * w.reach;
        }
        if (corner && w.reach > 0.25f * t.height) { RT_WHY(9, t.foot); return false; }                  // a hedge, a fence, a piece of a wood: no crown of its own
    }
    return true;
}

// ---- which shape --------------------------------------------------------------------------------------------------------------

struct Crown { float from = 0, widest = 0, width = 0, above = 0; };      // shares of the height: where it begins, where it is widest; metres: how wide; how wide at three quarters, of that
inline Crown crown_of(const Tree& t)
{
    float w[kLevels + 1] = {};
    Crown c;
    for (int j = 0; j <= kLevels; j++) for (const Wing& q : t.wings) w[j] = std::max(w[j], q.w[j]);
    int most = 0;
    for (int j = 1; j <= kLevels; j++) if (w[j] > w[most]) most = j;
    int from = most;
    while (from > 0 && w[from - 1] > 0.35f * w[most]) from--;
    // The widest height is the middle of what is nearly as wide.
    int a = most, b = most;
    while (a > 0 && w[a - 1] > 0.88f * w[most]) a--;
    while (b < kLevels && w[b + 1] > 0.88f * w[most]) b++;
    c.from = (float)from / kLevels; c.widest = 0.5f * (float)(a + b) / kLevels; c.width = w[most];
    c.above = w[most] > 0 ? w[std::min(kLevels, from + (kLevels - from) * 3 / 4)] / w[most] : 0;
    return c;
}
inline int kind_of(const Tree& t)
{
    const Crown c = crown_of(t);
    const float tall = t.height * (1 - c.from);                                 // the crown's own height
    if (2 * c.width < 0.42f * tall) return kNarrow;                             // poplar, cypress
    if (c.above < 0.52f && (c.widest - c.from) < 0.45f * (1 - c.from) && tall > 1.3f * c.width) return kConifer;      // widest below, a point at the top
    if (t.height < 3.5f || (c.from < 0.05f && t.height < 2.2f * c.width)) return kBush;
    return kBroad;
}

// ---- light around the trunk ----------------------------------------------------------------------------------------------------

// What the cards say about a place beside the trunk: x, z from the trunk in metres, y up; towards which side it looks (out). Each card
// counts the more, the nearer it stands to that direction.
inline Corner light_at(const Tree& t, float x, float y, float z, float ox, float oz)
{
    const float r = std::hypot(x, z), az = std::atan2(r > 0.02f ? z : oz, r > 0.02f ? x : ox);
    Corner o{};
    float sum = 0, best = -1;
    for (int pass = 0; pass < 2 && sum <= 0; pass++)
        for (const Wing& w : t.wings) {
            float k = std::cos(az - w.az);
            if (pass) k = std::fabs(k) + 0.01f;                                // one card only, and a place beside it
            else if (k <= 0.08f) continue;
            k *= k;
            const float reach = width_at(w.w, y / t.height);
            const Corner c = sample(w, ox * -w.z + oz * w.x > 0 ? 0 : 1, std::min(r, std::max(0.05f, reach)), y);
            for (int i = 0; i < 4; i++) { o.light[i] += k * c.light[i]; o.colour[i] += k * c.colour[i]; }
            sum += k;
            if (k > best) { best = k; o.from = c.from; o.shade[0] = c.shade[0]; o.shade[1] = c.shade[1]; }
        }
    for (int i = 0; i < 4; i++) { o.light[i] /= sum; o.colour[i] /= sum; }
    return o;
}

// ---- making the shapes ---------------------------------------------------------------------------------------------------------

struct Style {
    int most = 60000;                                // corners a part may get
};

namespace detail {

struct Out {
    const Part& part;
    Made& made;
    // q: in the tree's own directions; r and y: which spot of the wing's side s it shows.
    int corner(const Tree& t, const Wing& w, V3 q, int s_, float r, float y, const Corner& c, V3 normal)
    {
        float u = 0, v = 0;
        place(w, s_, r, y, &u, &v);
        q.y += w.slope * (q.x * w.x + q.z * w.z);
        const V3 p = t.from(q);
        normal = t.turned(normal);
        const int s = part.format.stride;
        const size_t at = made.corners.size();
        made.corners.insert(made.corners.end(), part.corners + (size_t)c.from * s, part.corners + (size_t)(c.from + 1) * s);
        uint8_t* const o = &made.corners[at];
        const float pos[4] = {p.x, p.y, p.z, 0}, map[4] = {u, v, 0, 0};
        float keep[4];
        write(o, part.format.position, pos);
        read(o, part.format.map, keep);
        keep[0] = map[0]; keep[1] = map[1];
        write(o, part.format.map, keep);
        if (part.format.light.there()) write(o, part.format.light, c.light);
        if (part.format.colour.there()) write(o, part.format.colour, c.colour);
        if (part.format.shade.there()) { const float at2[4] = {c.shade[0], c.shade[1], 0, 0}; write(o, part.format.shade, at2); }
        if (part.format.normal.there()) { const float l = std::max(1e-6f, length(normal)), n[4] = {normal.x / l, normal.y / l, normal.z / l, 0}; write(o, part.format.normal, n); }
        made.lo = {std::min(made.lo.x, p.x), std::min(made.lo.y, p.y), std::min(made.lo.z, p.z)};
        made.hi = {std::max(made.hi.x, p.x), std::max(made.hi.y, p.y), std::max(made.hi.z, p.z)};
        return (int)(at / (size_t)s);
    }
    void triangle(int a, int b, int c) { made.index.push_back((uint16_t)a); made.index.push_back((uint16_t)b); made.index.push_back((uint16_t)c); }
    V3 at(int k) const { float f[4]; read(&made.corners[(size_t)k * part.format.stride], part.format.position, f); return {f[0], f[1], f[2]}; }
    // Four corners of a net, seen from where `out` points.
    void square(int a, int b, int c, int d, V3 out)
    {
        const V3 p = at(a), q = at(b), r = at(c), s = at(d);
        for (int k = 0; k < 2; k++) {
            const int t[3] = {k ? b : a, k ? d : b, c};
            const V3 n = k ? cross(s - q, r - q) : cross(q - p, r - p);
            if (length(n) < 1e-5f) continue;
            if (dot(n, out) >= 0) triangle(t[0], t[1], t[2]); else triangle(t[0], t[2], t[1]);
        }
    }
};

// The heights a wing is cut at, so that few straight pieces hold all its leaves. rows: how many at most.
inline std::vector<float> rows_of(const float* w, float reach, int rows, std::vector<float>* width)
{
    std::vector<int> at = {0, kLevels};
    const auto line = [&](int a, int b, int j) { return w[a] + (w[b] - w[a]) * (float)(j - a) / (float)(b - a); };
    const float most = *std::max_element(w, w + kLevels + 1);
    while ((int)at.size() < rows) {
        float worst = 0.03f * most;
        int where = -1;
        for (size_t k = 0; k + 1 < at.size(); k++)
            for (int j = at[k] + 1; j < at[k + 1]; j++) { const float e = std::fabs(w[j] - line(at[k], at[k + 1], j)); if (e > worst) { worst = e; where = j; } }
        if (where < 0) break;
        at.insert(std::lower_bound(at.begin(), at.end(), where), where);
    }
    std::vector<float> v;
    for (int j : at) v.push_back(w[j]);
    for (int pass = 0; pass < 3; pass++)
        for (size_t k = 0; k + 1 < at.size(); k++) {
            float need = 0;
            for (int j = at[k] + 1; j < at[k + 1]; j++) need = std::max(need, w[j] - (v[k] + (v[k + 1] - v[k]) * (float)(j - at[k]) / (float)(at[k + 1] - at[k])));
            v[k] = std::min(reach, v[k] + need); v[k + 1] = std::min(reach, v[k + 1] + need);      // the card itself is no wider
        }
    std::vector<float> h;
    for (int j : at) h.push_back((float)j / kLevels);
    *width = v;
    return h;
}

// A flat piece seen from both sides: with fronts only it is there twice.
inline void two_sided(Out& o, const std::vector<int>& net, int columns, V3 out)
{
    for (size_t k = 0; k + (size_t)columns < net.size(); k++) {
        if ((int)(k % (size_t)columns) == columns - 1) continue;
        o.square(net[k], net[k + 1], net[k + (size_t)columns], net[k + (size_t)columns + 1], out);
        if (o.part.culled) o.square(net[k], net[k + 1], net[k + (size_t)columns], net[k + (size_t)columns + 1], out * -1.0f);
    }
}

// The same number for the same tree at every load.
inline float dice(const Tree& t, int k)
{
    uint32_t h = (uint32_t)(int32_t)std::lround(t.foot.x * 8) * 73856093u ^ (uint32_t)(int32_t)std::lround(t.foot.z * 8) * 19349663u ^ (uint32_t)k * 83492791u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return (float)(h & 0xFFFF) / 65535.0f;
}

// More wings: between two of the tree's own one from their pictures, all of them bent, so that none closes to a line.
inline void star(Out& o, const Tree& t, int level)
{
    const int rows = level > 1 ? 5 : 3, columns = level > 1 ? 3 : 2;
    const int n = (int)t.wings.size(), many = level > 1 && n <= 4 ? 2 * n : n;
    for (int k = 0; k < many; k++) {
        const Wing& w = t.wings[(size_t)(many > n ? k / 2 : k)];
        const bool extra = many > n && (k & 1);
        float next = t.wings[(size_t)((many > n ? k / 2 : k) + 1) % (size_t)n].az - w.az;
        if (next <= 0) next += 6.2831853f;
        if (n == 2) next = 1.5708f;
        const float az = w.az + (extra ? 0.5f * next + 0.25f * (dice(t, k) - 0.5f) : 0), size = extra ? 0.86f + 0.1f * dice(t, k + 9) : 1.0f, bend = (k & 1 ? 0.30f : -0.30f);
        std::vector<float> width;
        const std::vector<float> h = rows_of(w.w, w.reach, rows, &width);
        std::vector<int> net;
        for (size_t j = 0; j < h.size(); j++)
            for (int i = 0; i < columns; i++) {
                const float a = (float)i / (float)(columns - 1), r = a * std::max(0.03f, width[j]), q = az + bend * (a * a - 0.35f) + (h[j] - 0.5f) * 0.24f * (k & 2 ? 1 : -1), y = h[j] * t.height;
                const float x = size * r * std::cos(q), z = size * r * std::sin(q), yy = extra ? y * (0.94f + 0.06f * size) : y;
                Corner c = light_at(t, x, y, z, std::cos(q), std::sin(q));
                const float inside = 0.72f + 0.36f * a;
                for (float& v : c.light) v *= inside;
                net.push_back(o.corner(t, w, V3{x, yy, z}, 0, r, y, c, V3{std::cos(q), -0.15f + 0.95f * h[j], std::sin(q)}));
            }
        two_sided(o, net, columns, t.turned({-std::sin(az), 0, std::cos(az)}));
    }
}

// How much of it is drawn when it is seen level, the mean of all directions. share: of its triangles that show their fronts.
inline double seen_area(const uint8_t* corners, const Format& f, const uint16_t* index, size_t n, double share)
{
    double s = 0;
    for (size_t k = 0; k + 2 < n; k += 3) {
        V3 p[3];
        for (int e = 0; e < 3; e++) { float v[4]; read(corners + (size_t)index[k + e] * f.stride, f.position, v); p[e] = {v[0], v[1], v[2]}; }
        const V3 c = cross(p[1] - p[0], p[2] - p[0]);
        s += 0.5 * std::hypot(c.x, c.z) * 0.63662 * share;
    }
    return s;
}

}  // namespace detail

// A part with full trees in place of its cards. level: how much a tree at that spot may have: 0 nothing, it stays as it is; 1 few corners; 2 all.
// false: no tree in it.
inline bool build(const Part& part, const std::function<int(const V3& foot, float height)>& level, const Style& style, Made* made)
{
    Made& m = *made;
    m = Made();
    m.lo = {1e9f, 1e9f, 1e9f}; m.hi = {-1e9f, -1e9f, -1e9f};
    std::vector<Tree> trees = find(part, &m.left);
    if (trees.empty()) return false;
    std::vector<std::pair<Tree*, int>> todo;
    for (Tree& t : trees) {
        const int l = level(t.foot, t.height);
        if (l <= 0) continue;
        if (!take_apart(part, &t)) { m.left++; continue; }
        t.kind = kind_of(t);
        todo.push_back({&t, l});
    }
    if (todo.empty()) return false;
    std::vector<uint8_t> gone(part.index.size() / 3, 0);
    for (const auto& q : todo) for (int k : q.first->tris) gone[(size_t)k] = 1;
    // What stays, with only the corners it needs.
    const int s = part.format.stride;
    std::vector<int> to((size_t)part.count, -1);
    for (size_t k = 0; k < gone.size(); k++) {
        if (gone[k]) continue;
        for (int e = 0; e < 3; e++) {
            int& i = to[part.index[3 * k + e]];
            if (i < 0) {
                i = (int)(m.corners.size() / (size_t)s);
                const uint8_t* const c = part.corners + (size_t)part.index[3 * k + e] * s;
                m.corners.insert(m.corners.end(), c, c + s);
                const V3 p = detail::position(part, part.index[3 * k + e]);
                m.lo = {std::min(m.lo.x, p.x), std::min(m.lo.y, p.y), std::min(m.lo.z, p.z)};
                m.hi = {std::max(m.hi.x, p.x), std::max(m.hi.y, p.y), std::max(m.hi.z, p.z)};
            }
            m.index.push_back((uint16_t)i);
        }
    }
    detail::Out o{part, m};
    for (const auto& q : todo) {
        const Tree& t = *q.first;
        const size_t from = m.index.size(), had = m.corners.size();
        int l = q.second;
        for (;; l--) {
            m.index.resize(from); m.corners.resize(had);
            if (l > 0) detail::star(o, t, l);
            else {
                std::unordered_map<int, int> own;
                for (int k : t.tris)
                    for (int e = 0; e < 3; e++) {
                        const int i = part.index[(size_t)k * 3 + e];
                        const auto it = own.emplace(i, (int)(m.corners.size() / (size_t)s));
                        if (it.second) m.corners.insert(m.corners.end(), part.corners + (size_t)i * s, part.corners + (size_t)(i + 1) * s);
                        m.index.push_back((uint16_t)it.first->second);
                    }
                l = 0;
            }
            if (l <= 0 || (int)(m.corners.size() / (size_t)s) <= style.most) break;       // too many for one part: fewer, or the game's cards
        }
        if (l <= 0) { m.left++; continue; }
        m.trees++;
        m.near_ += l > 1;
        m.kinds[t.kind]++;
        // Cards with fronts only stand with them to the road, unless they are there for both sides.
        bool both = false;
        for (const Wing& w : t.wings) both |= !w.side[0].empty() && !w.side[1].empty();
        std::vector<uint16_t> was;
        for (int k : t.tris) for (int e = 0; e < 3; e++) was.push_back(part.index[(size_t)k * 3 + e]);
        m.area_before += detail::seen_area(part.corners, part.format, was.data(), was.size(), part.culled && both ? 0.5 : 1.0);
        m.area_after += detail::seen_area(m.corners.data(), part.format, &m.index[from], m.index.size() - from, part.culled ? 0.5 : 1.0);
        m.triangles_before += (int)t.tris.size();
        m.triangles_after += (int)(m.index.size() - from) / 3;
    }
    return m.trees > 0 && m.corners.size() / (size_t)s <= 65535;
}

// ---- how near the road -----------------------------------------------------------------------------------------------------------

// Boxes around the pieces of road; how far a spot is from the nearest one.
struct Road {
    struct Box { float x0, z0, x1, z1; };
    std::vector<Box> box;
    std::unordered_map<uint64_t, std::vector<int>> cell;            // squares of 64 m
    static uint64_t key(int x, int z) { return (uint64_t)(uint32_t)x << 32 | (uint32_t)z; }
    void add(float x0, float z0, float x1, float z1)
    {
        if (!(x1 >= x0 && z1 >= z0 && x1 - x0 < 4000 && z1 - z0 < 4000)) return;
        const int n = (int)box.size();
        box.push_back({x0, z0, x1, z1});
        for (int x = (int)std::floor(x0 / 64) - 1; x <= (int)std::floor(x1 / 64) + 1; x++)
            for (int z = (int)std::floor(z0 / 64) - 1; z <= (int)std::floor(z1 / 64) + 1; z++) cell[key(x, z)].push_back(n);
    }
    // 1000: further than 64 m.
    float from(float x, float z) const
    {
        const auto it = cell.find(key((int)std::floor(x / 64), (int)std::floor(z / 64)));
        if (it == cell.end()) return 1000;
        float best = 1e9f;
        for (int k : it->second) {
            const Box& b = box[(size_t)k];
            best = std::min(best, std::hypot(std::max(0.0f, std::max(b.x0 - x, x - b.x1)), std::max(0.0f, std::max(b.z0 - z, z - b.z1))));
        }
        return best > 64 ? 1000 : best;
    }
};

}  // namespace roundtrees
