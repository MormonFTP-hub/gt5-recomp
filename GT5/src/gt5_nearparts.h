// gt5_nearparts.h - the work of gt5_nearparts.cpp on a track in the game's memory, apart from the game (also in linux/test_nearparts.cpp).
//
// A track is a list of addresses: +4 its model ("MDL3": +10 how many parts, +30 their table, 48 bytes each: +12 corners of the part's box, +14 their
// address), +28 what is drawn from where ("Vls1": +20 the viewpoints, +30 how many, 32 bytes each: x, z, +8 how many parts, +10 their numbers).
#pragma once

#include <math.h>
#include <stdint.h>

#include <algorithm>
#include <vector>

namespace nearparts {

struct Box { float x0, x1, z0, z1; bool there; };
struct Spot { uint32_t at; float x, z; std::vector<uint16_t> was, now; };
struct Result {
    std::vector<Spot> spots;
    uint32_t parts = 0, foreign = 0, nowhere = 0;       // names of parts the track hasn't got; parts with a place that no viewpoint names
    bool changed = false;
    uint32_t bytes() const { uint32_t n = 0; for (const Spot& s : spots) n += (uint32_t)((s.now.size() * 2 + 15) & ~(size_t)15); return n; }
};

constexpr uint32_t kSeen = 0x566C7331u, kModel = 0x4D444C33u;
constexpr float kNear = 250.0f, kLostNear = 1000.0f;    // metres; the second where the lists belong to another make of the track

// Mem: ok(ea, bytes), rd32(ea), rd16(ea), rdf(ea).
template <class Mem> bool look(const Mem& m, uint32_t course, bool all_parts, Result* out)
{
    Result r;
    const uint32_t model = m.ok(course, 0x100) ? m.rd32(course + 4) : 0, seen = model ? m.rd32(course + 0x28) : 0;
    if (!model || !seen || !m.ok(model, 0x80) || !m.ok(seen, 0x80) || m.rd32(model) != kModel || m.rd32(seen) != kSeen) return false;
    const uint32_t size = m.rd32(model + 4);
    const auto place = [&](uint32_t p) { return p && p < size && p < model ? model + p : p; };      // the model may not have its own addresses yet
    r.parts = m.rd16(model + 0x10);
    const uint32_t table = place(m.rd32(model + 0x30)), list = m.rd32(seen + 0x20), n = m.rd32(seen + 0x30);
    if (!r.parts || !table || !m.ok(table, 48 * r.parts) || !n || n > 4096 || !list || !m.ok(list, 32 * n)) return false;
    std::vector<Box> box(r.parts, Box{0, 0, 0, 0, false});
    for (uint32_t i = 0; i < r.parts; i++) {
        const uint32_t p = table + 48 * i, k = m.rd16(p + 0x12), at = place(m.rd32(p + 0x14));
        if (!k || k > 64 || !at || !m.ok(at, 12 * k)) continue;
        Box b = {1e9f, -1e9f, 1e9f, -1e9f, true};
        for (uint32_t c = 0; c < k; c++) {
            const float x = m.rdf(at + 12 * c), z = m.rdf(at + 12 * c + 8);
            if (!(fabsf(x) < 1e6f) || !(fabsf(z) < 1e6f)) { b.there = false; break; }
            b.x0 = std::min(b.x0, x); b.x1 = std::max(b.x1, x); b.z0 = std::min(b.z0, z); b.z1 = std::max(b.z1, z);
        }
        box[i] = b;
    }
    std::vector<uint8_t> named(r.parts, 0);
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t s = list + 32 * i, k = m.rd16(s + 8), at = m.rd32(s + 0x10);
        Spot x{s, m.rdf(s), m.rdf(s + 4), {}, {}};
        if (k) {
            if (!at || !m.ok(at, 2 * k)) return false;
            x.was.resize(k);
            for (uint32_t c = 0; c < k; c++) {
                x.was[c] = m.rd16(at + 2 * c);
                if (x.was[c] < r.parts) named[x.was[c]] = 1; else r.foreign++;
            }
        }
        r.spots.push_back(std::move(x));
    }
    for (uint32_t i = 0; i < r.parts; i++) r.nowhere += box[i].there && !named[i];
    const float reach = r.foreign ? kLostNear : kNear;
    for (Spot& s : r.spots) {
        if (!r.foreign) s.now = s.was;
        for (uint32_t i = 0; i < r.parts; i++) {
            const Box& b = box[i];
            if (!b.there) { if (r.foreign && named[i]) s.now.push_back((uint16_t)i); continue; }
            if (!all_parts && !r.foreign && !named[i]) continue;
            const float dx = std::max({b.x0 - s.x, s.x - b.x1, 0.0f}), dz = std::max({b.z0 - s.z, s.z - b.z1, 0.0f});
            if (dx * dx + dz * dz <= reach * reach) s.now.push_back((uint16_t)i);
        }
        std::sort(s.now.begin(), s.now.end());
        s.now.erase(std::unique(s.now.begin(), s.now.end()), s.now.end());
        r.changed |= s.now != s.was;
    }
    *out = std::move(r);
    return true;
}

}  // namespace nearparts
