// gt5_nearparts.h - the work of gt5_nearparts.cpp on a track in the game's memory, apart from the game (also in linux/test_nearparts.cpp).
//
// A track is a list of addresses: +4 its model ("MDL3": +10 how many parts, +30 their table, 48 bytes each: +12 corners of the part's box, +14 their
// address), +28 what is drawn from where ("Vls1": +20 the viewpoints, +30 how many, 32 bytes each: x, z, +8 how many parts, +10 their numbers).
#pragma once

#include <math.h>
#include <stdint.h>

#include <algorithm>
#include <utility>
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
constexpr float kNear = 250.0f, kLostNear = 1000.0f, kShadowNear = 90.0f;   // metres; the second where the lists belong to another make of the track
constexpr size_t kShadowMost = 120;
constexpr uint32_t kFewShadows = 24;

// Is it a track of an earlier game? Of the disc's 184 tracks exactly those have a list at +10 and hardly a part that throws a shadow: 19 at most, the
// finished ones with that list 44 and more. They have two lists more, at +40 and +44, but the Master Mod takes those out of its copies (seen in Mid-Field).
template <class Mem> bool earlier(const Mem& m, uint32_t course)
{
    if (m.rd32(course + 0x40) && m.rd32(course + 0x44)) return true;
    const uint32_t model = m.rd32(course + 4);
    if (!m.rd32(course + 0x10) || !model || !m.ok(model, 0x80) || m.rd32(model) != kModel) return false;
    const uint32_t n = m.rd16(model + 0x14), p = m.rd32(model + 0x38), at = p && p < m.rd32(model + 4) && p < model ? model + p : p;
    uint32_t shadows = 0;
    if (!n || !at || !m.ok(at, 48 * n)) return false;
    for (uint32_t i = 0; i < n; i++) shadows += (m.rd16(at + 48 * i) & 0x0800u) != 0;
    return shadows <= kFewShadows;
}

// Mem: ok(ea, bytes), rd32(ea), rd16(ea), rdf(ea).
// For the list at +34 (what throws a shadow on the cars, where there is one): only parts that do (throws), within 90 m, 120 of them at most beside the
// game's own (a run of the pass takes 128).
template <class Mem> bool look(const Mem& m, uint32_t course, bool all_parts, Result* out, uint32_t which = 0x28, const std::vector<uint8_t>* throws = nullptr)
{
    Result r;
    const uint32_t model = m.ok(course, 0x100) ? m.rd32(course + 4) : 0, seen = model ? m.rd32(course + which) : 0;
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
    const float reach = throws ? kShadowNear : r.foreign ? kLostNear : kNear;
    std::vector<std::pair<float, uint16_t>> by;
    for (Spot& s : r.spots) {
        if (!r.foreign) s.now = s.was;
        for (uint32_t i = 0; i < r.parts; i++) {
            const Box& b = box[i];
            if (throws && !(i < throws->size() && (*throws)[i])) continue;
            if (!b.there) { if (r.foreign && named[i]) s.now.push_back((uint16_t)i); continue; }
            if (!all_parts && !throws && !r.foreign && !named[i]) continue;
            const float dx = std::max({b.x0 - s.x, s.x - b.x1, 0.0f}), dz = std::max({b.z0 - s.z, s.z - b.z1, 0.0f});
            if (dx * dx + dz * dz > reach * reach) continue;
            if (throws) by.push_back({dx * dx + dz * dz, (uint16_t)i}); else s.now.push_back((uint16_t)i);
        }
        if (throws) {
            std::sort(by.begin(), by.end());
            for (const auto& [away, i] : by) if (s.now.size() < kShadowMost) s.now.push_back(i);
            by.clear();
        }
        std::sort(s.now.begin(), s.now.end());
        s.now.erase(std::unique(s.now.begin(), s.now.end()), s.now.end());
        r.changed |= s.now != s.was;
    }
    *out = std::move(r);
    return true;
}

}  // namespace nearparts
