// gt5_nearparts.cpp - [near-parts] GT5_NEAR_PARTS (on unless 0): on the tracks left over from earlier games nothing near the car is left out.
//
// What of a track is drawn, the game looks up in a list: the track has some viewpoints, each with the numbers of the parts to be seen from there, and
// the nearest one to the camera counts. The disc still has the tracks of earlier games, and mods like the Master Mod open them. Their lists were
// never finished: a viewpoint every 100 to 200 metres, so a wall comes up when the next one counts; parts that no viewpoint names; and on a few the
// numbers of another make of the track. When such a track is in the memory (hook:course_ready), each viewpoint gets the parts within 250 m of it as
// well, in memory of the port's own. Nothing is taken away but numbers of parts that don't exist.
//
// What stands upright there also throws a shadow on the cars now (GT5_OLD_SHADOWS, on unless 0): gt5_oldshadow.h. That changes the track's model, so it
// waits until the game has turned the model's offsets into addresses (hook:model_ready).
//
// The game's own tracks stay as they are: theirs leave out what stands behind a hill, and every part drawn costs time. GT5_NEAR_PARTS=2: those too.
#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "gt5_memwatch.h"
#include "gt5_nearparts.h"
#include "gt5_oldshadow.h"
#include "ppu_context.h"

extern "C" uint8_t* vm_base;
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" double gt5_setting_float(const char* key, double if_unset);

namespace {

constexpr uint32_t kSpare = 48u << 20, kMost = 4u << 20;     // bytes: stays free in one piece for the game; for one track

struct Guest {
    bool ok(uint32_t ea, uint32_t bytes) const { return ea >= 0x10000u && ea < 0xD0000000u && bytes < 0x10000000u && ea + bytes <= 0xD0000000u; }
    uint32_t rd32(uint32_t ea) const { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
    uint32_t rd8(uint32_t ea) const { return vm_base[ea]; }
    uint32_t rd16(uint32_t ea) const { return (uint32_t)vm_base[ea] << 8 | vm_base[ea + 1]; }
    float rdf(uint32_t ea) const { const uint32_t v = rd32(ea); float f; memcpy(&f, &v, 4); return f; }
};
void wr32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
void wr16(uint32_t ea, uint32_t v) { vm_base[ea] = (uint8_t)(v >> 8); vm_base[ea + 1] = (uint8_t)v; }

struct Done { uint32_t course, lo, hi, sum; };
std::mutex s_mx;
Done s_done[8];
int s_next;

// What lies there, in one number: a later track at the same address whose own lists lie where ours were isn't done yet.
uint32_t sum(uint32_t lo, uint32_t hi)
{
    uint32_t h = 2166136261u;
    for (uint32_t a = lo; a < hi; a++) h = (h ^ vm_base[a]) * 16777619u;
    return h;
}

// A track's list of viewpoints with what its viewpoints get, in memory of the port's own. -> what it takes (bytes), 0: no room, or nothing to change
uint32_t put(const Guest& m, uint32_t heap, const nearparts::Result& r, uint32_t* lo)
{
    const uint32_t bytes = r.changed ? r.bytes() : 0, to = heap && bytes && bytes <= kMost ? gt5_memwatch_for_scene(heap, bytes, 128, kSpare) : 0;
    if (!to) return 0;
    uint32_t at = to;
    for (const nearparts::Spot& s : r.spots) {
        for (size_t i = 0; i < s.now.size(); i++) wr16(at + 2 * (uint32_t)i, s.now[i]);
        wr32(s.at + 0x10, at);
        wr16(s.at + 8, (uint32_t)s.now.size());
        at += (uint32_t)((s.now.size() * 2 + 15) & ~(size_t)15);
    }
    *lo = to;
    return bytes;
}

uint32_t s_wait_course, s_wait_model;       // an old track whose model still has offsets

// What stands upright throws a shadow: marks for its parts, a list for the pass in its pieces' scripts.
void shadows(const Guest& m, uint32_t course, uint32_t heap)
{
    const auto from = std::chrono::steady_clock::now();
    const auto ms = [&] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count(); };
    oldshadow::Result r;
    if (!oldshadow::look(m, course, &r)) { fprintf(stderr, "[old-shadows] nothing to do for this track (%u parts)\n", r.of); return; }
    const uint32_t bytes = r.bytes(), to = heap && bytes <= kMost ? gt5_memwatch_for_scene(heap, bytes, 128, kSpare) : 0;
    if (!to) { fprintf(stderr, "[old-shadows] no room for the lists of %zu pieces: this track stays as it is\n", r.pieces.size()); return; }
    uint32_t at = to;
    for (const oldshadow::Piece& p : r.pieces) {
        memcpy(vm_base + at, p.script.data(), p.script.size());
        wr32(p.at + 0x18, at);
        wr32(p.at + 0x1C, (uint32_t)p.script.size());
        wr16(p.at + 0x2E, m.rd16(p.at + 0x2E) | 1u);
        at += (uint32_t)((p.script.size() + 15) & ~(size_t)15);
    }
    for (const uint32_t p : r.parts) { wr16(p, m.rd16(p) | 0x0800u); vm_base[p + 6] = 1; }
    nearparts::Result l;
    uint32_t lo = 0, more = 0;
    if (nearparts::look(m, course, true, &l, 0x34, &r.has)) more = put(m, heap, l, &lo);
    size_t was = 0, now = 0;
    for (const nearparts::Spot& s : l.spots) { was += s.was.size(); now += s.now.size(); }
    const size_t n = l.spots.empty() ? 1 : l.spots.size();
    fprintf(stderr, "[old-shadows] %zu of %u parts stand upright or look down and throw a shadow on the cars now, in %zu pieces (%u triangles, %u KB, %.1f ms); its list for shadows: %s, %zu -> %zu pieces a picture\n",
            r.parts.size(), r.of, r.pieces.size(), r.triangles, (bytes + more) >> 10, ms(), l.spots.empty() ? "none of its own" : more ? "changed" : "as it was", was / n, now / n);
}

void course_ready(uint32_t course)
{
    const Guest m;
    const int how = (int)gt5_setting_float("GT5_NEAR_PARTS", 1);
    if (!m.ok(course, 0x100)) return;
    const bool old = nearparts::earlier(m, course);
    std::lock_guard<std::mutex> g(s_mx);
    const uint32_t heap = gt5_memwatch_scene_of(course);
    if (!old) fprintf(stderr, "[near-parts] one of the game's own tracks%s\n", how < 2 ? ": it stays as it is" : "");
    s_wait_course = s_wait_model = 0;
    if (old && gt5_setting_float("GT5_OLD_SHADOWS", 1) > 0.5) {
        if (oldshadow::moved(m, course)) shadows(m, course, heap);
        else if (gt5_ppu_hook_in_build("model_ready", nullptr, nullptr)) { s_wait_course = course; s_wait_model = m.rd32(course + 4); }
        else fprintf(stderr, "[old-shadows] not in this build: this track stays as it is\n");
    }
    if (how <= 0 || (!old && how < 2)) return;
    const auto from = std::chrono::steady_clock::now();
    nearparts::Result r;
    if (!nearparts::look(m, course, old, &r)) { if (old) fprintf(stderr, "[near-parts] this track has no list of viewpoints that can be read: it stays as it is\n"); return; }
    for (const Done& d : s_done)
        if (d.course == course) for (const nearparts::Spot& s : r.spots) { const uint32_t at = m.rd32(s.at + 0x10); if (at >= d.lo && at < d.hi && sum(d.lo, d.hi) == d.sum) return; }
    if (!r.changed) return;
    size_t was = 0, now = 0;
    for (const nearparts::Spot& s : r.spots) { was += s.was.size(); now += s.now.size(); }
    uint32_t to = 0;
    const uint32_t bytes = put(m, heap, r, &to);
    if (bytes) s_done[s_next++ & 7] = {course, to, to + bytes, sum(to, to + bytes)};
    fprintf(stderr, "[near-parts] %s: %zu viewpoints, %u parts, %u of them in no list, %u numbers of parts it hasn't got; a picture could have %zu of them, %s %zu (%u KB, %.1f ms)\n",
            old ? "a track of an earlier game" : "one of the game's own tracks", r.spots.size(), r.parts, r.nowhere, r.foreign, was / r.spots.size(),
            bytes ? "now" : heap ? "and that stays, there is no room for" : "and that stays, it lies in no scene's memory, for", now / r.spots.size(), r.bytes() >> 10,
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count());
}

}  // namespace

// hook:model_ready: a model (a track's, a car's, any) has its addresses now.
extern "C" void gt5_hook_model_ready(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    if (!s_wait_model || (uint32_t)r3 != s_wait_model) return;
    std::lock_guard<std::mutex> g(s_mx);
    const Guest m;
    const uint32_t course = s_wait_course;
    s_wait_course = s_wait_model = 0;
    if (!course || !oldshadow::moved(m, course)) { fprintf(stderr, "[old-shadows] the model has no addresses: this track stays as it is\n"); return; }
    shadows(m, course, gt5_memwatch_scene_of(course));
}

extern "C" int gt5_nearparts_found(void) { return gt5_ppu_hook_in_build("course_ready", nullptr, nullptr) != 0; }

// hook:course_ready (src/native/ppu_natives.txt): a track's file is in the memory and has its addresses; r3 the track.
extern "C" void gt5_hook_course_ready(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t) { course_ready((uint32_t)r3); }
