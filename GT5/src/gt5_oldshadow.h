// gt5_oldshadow.h - what stands upright on a track of an earlier game throws a shadow (used by gt5_nearparts.cpp; tested in linux/test_nearparts.cpp).
//
// The game draws its shadow map from parts of the track made for it: bit 0x0800 of a part's first word, layer 1 for what darkens the cars, and the
// small script of a piece names them for a shadow pass. The tracks of earlier games have neither, so a car stays bright beside a wall, under a
// bridge and below trees. Here each solid part that stands upright or looks down (a tunnel's ceiling) gets the mark and its piece's script a list for the pass: the second half of the
// shadow map only, drawn after the road and before the cars, as on the game's own tracks. The road keeps the shadows painted on it.
//
// The model ("MDL3"): +10 how many pieces, +30 their table, 48 bytes each: +14 eight corners of its box, +18 its script, +1C the script's length,
// +2E marks (1: has shadow parts). +14 how many parts, +38 their table, 48 bytes each: +0 kind, +2 format of the corners, +6 layer, +8 how many
// corners, +C where, +14 how many numbers in the list of triangles, +18 where, +28 eight corners of its box. +40 formats, 0x78 bytes each, +19 bytes a corner.
// A script: 05 <what:2> <n> <n ways> = go a way, 09 <n> and 0A <n:2> = skip, 3C <part:2> <0:2> and 3B <part> <0> = draw, 00 = the end. All of a
// track's begin with "what kind of pass": way 0 a picture, 1 a shadow, 2 another. What a way skips counts from behind its own two bytes.
#pragma once

#include <math.h>
#include <stdint.h>

#include <algorithm>
#include <vector>

namespace oldshadow {

struct Piece { uint32_t at; std::vector<uint8_t> script; };
struct Result {
    std::vector<uint32_t> parts;                    // addresses of the parts that get the mark
    std::vector<Piece> pieces;
    std::vector<uint8_t> has;                       // a piece with such a part (also those that had their own)
    uint32_t of = 0, triangles = 0;
    uint32_t bytes() const { uint32_t n = 0; for (const Piece& p : pieces) n += (uint32_t)((p.script.size() + 15) & ~(size_t)15); return n; }
};

constexpr float kTall = 1.0f;                       // metres
constexpr uint32_t kLongest = 1024;                 // bytes of a script (native/native_skept.h keeps a list up to this)

// Mostly upright, or facing down? A wall, a tree, a building, a ceiling, the underside of a bridge; not the road, a meadow or a slope.
template <class Mem, class Place> bool upright(const Mem& m, uint32_t part, uint32_t formats, uint32_t n_formats, const Place& place)
{
    const uint32_t f = m.rd16(part + 2), n = m.rd32(part + 8), at = place(m.rd32(part + 0xC)), k = m.rd32(part + 0x14), list = place(m.rd32(part + 0x18)), box = place(m.rd32(part + 0x28));
    if (f >= n_formats || !n || n > 65536 || k < 3 || k > 400000 || !box || !m.ok(box, 96)) return false;
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (int c = 0; c < 8; c++) for (int d = 0; d < 3; d++) { const float v = m.rdf(box + 12 * c + 4 * d); if (!(fabsf(v) < 1e6f)) return false; lo[d] = std::min(lo[d], v); hi[d] = std::max(hi[d], v); }
    const uint32_t step = m.rd16(formats + 0x78 * f + 0x18) & 255;
    if (step < 12 || !at || !list || !m.ok(at, n * step) || !m.ok(list, 2 * k)) return false;
    double all = 0, steep = 0, down = 0;
    for (uint32_t i = 0; i + 2 < k; i += 3) {
        float p[3][3];
        for (int c = 0; c < 3; c++) {
            const uint32_t v = m.rd16(list + 2 * (i + c));
            if (v >= n) return false;
            for (int d = 0; d < 3; d++) { p[c][d] = m.rdf(at + step * v + 4 * d); if (!(p[c][d] >= lo[d] - 1 && p[c][d] <= hi[d] + 1)) return false; }     // no place, or not stored so
        }
        const float a[3] = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]}, b[3] = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
        const double x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0], l = sqrt(x * x + y * y + z * z);
        all += l;
        if (fabs(y) < 0.5 * l) steep += l; else if (y < 0) down += l;
    }
    return all > 0 && steep + down >= 0.5 * all && (down >= steep || hi[1] - lo[1] >= kTall);
}

// The parts a script draws in the pictures' pass for solid parts. false: something in it this file doesn't know.
inline bool solids(const std::vector<uint8_t>& s, std::vector<uint32_t>* out)
{
    size_t i = 0;
    for (int steps = 0; i < s.size() && steps < 2000; steps++) {
        const uint8_t o = s[i];
        if (o == 0) return true;
        if (o == 5) {
            if (i + 4 > s.size()) return false;
            const uint32_t what = s[i + 1] << 8 | s[i + 2], n = s[i + 3], way = what == 10000 ? 0 : what == 10001 ? 1 : 99;
            if (way == 99 || i + 4 + 2 * n > s.size()) return false;
            i = way < n ? i + 6 + 2 * way + (size_t)(intptr_t)(int16_t)(s[i + 4 + 2 * way] << 8 | s[i + 5 + 2 * way]) : i + 4 + 2 * n;
        } else if (o == 9 && i + 2 <= s.size()) i += 2 + s[i + 1];
        else if (o == 0x0A && i + 3 <= s.size()) i += 3 + (size_t)(intptr_t)(int16_t)(s[i + 1] << 8 | s[i + 2]);
        else if (o == 0x3C && i + 5 <= s.size()) { out->push_back(s[i + 1] << 8 | s[i + 2]); i += 5; }
        else if (o == 0x3B && i + 3 <= s.size()) { out->push_back(s[i + 1]); i += 3; }
        else return false;
    }
    return i == s.size();
}

// The same script with a list for the shadow pass behind it; in the pass's first half (layer 0, the road's shadows) still nothing.
inline bool with_shadow(std::vector<uint8_t>* s, const std::vector<uint32_t>& parts)
{
    if (s->size() < 12 || (*s)[0] != 5 || (*s)[1] != 0x27 || (*s)[2] != 0x10 || (*s)[3] < 2) return false;
    s->push_back(0);                                // (a script may end by running out)
    const size_t at = s->size();
    if (at + 12 + 5 * parts.size() > kLongest) return false;
    (*s)[6] = (uint8_t)((at - 8) >> 8);
    (*s)[7] = (uint8_t)(at - 8);
    for (const uint8_t b : {0x05, 0x27, 0x12, 0x03, 0x00, 0x05, 0x00, 0x02, 0x00, 0x01, 0x00}) s->push_back(b);      // both halves: the list; first half: the end; second: the list
    for (const uint32_t p : parts) for (const uint32_t b : {0x3Cu, p >> 8, p & 255u, 0u, 0u}) s->push_back((uint8_t)b);
    s->push_back(0);
    return true;
}

// Has the model its addresses? (In the file, and until the game has worked through it, there are offsets from the model's beginning.)
template <class Mem> bool moved(const Mem& m, uint32_t course)
{
    const uint32_t model = m.ok(course, 0x100) ? m.rd32(course + 4) : 0;
    return model && m.ok(model, 0x80) && m.rd32(model + 8) == model && m.rd32(model + 0x30) >= model;
}

// Mem: ok(ea, bytes), rd32(ea), rd16(ea), rdf(ea). Works on a model with offsets, too; changing one may wait only for its addresses.
template <class Mem> bool look(const Mem& m, uint32_t course, Result* out)
{
    Result r;
    const uint32_t model = m.ok(course, 0x100) ? m.rd32(course + 4) : 0;
    if (!model || !m.ok(model, 0x80) || m.rd32(model) != 0x4D444C33u) return false;
    const uint32_t size = m.rd32(model + 4), n = m.rd16(model + 0x10), count = m.rd16(model + 0x14), n_formats = m.rd16(model + 0x18);
    const auto place = [&](uint32_t p) { return p && p < size && p < model ? model + p : p; };
    const uint32_t pieces = place(m.rd32(model + 0x30)), parts = place(m.rd32(model + 0x38)), formats = place(m.rd32(model + 0x40));
    if (!n || !count || !n_formats || !pieces || !parts || !formats || !m.ok(pieces, 48 * n) || !m.ok(parts, 48 * count) || !m.ok(formats, 0x78 * n_formats)) return false;
    r.of = count;
    std::vector<uint8_t> stands(count, 0);
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t p = parts + 48 * i;
        stands[i] = !(m.rd16(p) & 0xE800) && !(m.rd16(p + 6) >> 8) && upright(m, p, formats, n_formats, place);
    }
    r.has.assign(n, 0);
    std::vector<uint8_t> used(count, 0);
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t p = pieces + 48 * i, at = place(m.rd32(p + 0x18)), k = m.rd32(p + 0x1C);
        if (m.rd16(p + 0x2E) & 1) { r.has[i] = 1; continue; }
        if (!at || k < 12 || k > kLongest || !m.ok(at, k)) continue;
        Piece x{p, std::vector<uint8_t>(k)};
        for (uint32_t c = 0; c < k; c++) x.script[c] = m.rd8(at + c);
        std::vector<uint32_t> draws, throws;
        if (!solids(x.script, &draws)) continue;
        for (const uint32_t d : draws) if (d < count && stands[d]) throws.push_back(d);
        if (throws.empty() || !with_shadow(&x.script, throws)) continue;
        for (const uint32_t d : throws) if (!used[d]) { used[d] = 1; r.triangles += m.rd32(parts + 48 * d + 0x14) / 3; r.parts.push_back(parts + 48 * d); }
        r.has[i] = 1;
        r.pieces.push_back(std::move(x));
    }
    *out = std::move(r);
    return !out->pieces.empty();
}

}  // namespace oldshadow
