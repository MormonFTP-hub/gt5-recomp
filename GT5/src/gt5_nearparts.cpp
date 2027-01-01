// gt5_nearparts.cpp - [near-parts] GT5_NEAR_PARTS (on unless 0): on the tracks left over from earlier games nothing near the car is left out.
//
// What of a track is drawn, the game looks up in a list: the track has some viewpoints, each with the numbers of the parts to be seen from there, and
// the nearest one to the camera counts. The disc still has the tracks of earlier games, and mods like the Master Mod open them. Their lists were
// never finished: a viewpoint every 100 to 200 metres, so a wall comes up when the next one counts; parts that no viewpoint names; and on a few the
// numbers of another make of the track. When such a track is in the memory (hook:course_ready), each viewpoint gets the parts within 250 m of it as
// well, in memory of the port's own. Nothing is taken away but numbers of parts that don't exist.
//
// The game's own tracks stay as they are: theirs leave out what stands behind a hill, and every part drawn costs time. GT5_NEAR_PARTS=2: those too.
#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "gt5_memwatch.h"
#include "gt5_nearparts.h"
#include "ppu_context.h"

extern "C" uint8_t* vm_base;
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" double gt5_setting_float(const char* key, double if_unset);

namespace {

constexpr uint32_t kSpare = 48u << 20, kMost = 4u << 20;     // bytes: stays free in one piece for the game; for one track

struct Guest {
    bool ok(uint32_t ea, uint32_t bytes) const { return ea >= 0x10000u && ea < 0xD0000000u && bytes < 0x10000000u && ea + bytes <= 0xD0000000u; }
    uint32_t rd32(uint32_t ea) const { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
    uint32_t rd16(uint32_t ea) const { return (uint32_t)vm_base[ea] << 8 | vm_base[ea + 1]; }
    float rdf(uint32_t ea) const { const uint32_t v = rd32(ea); float f; memcpy(&f, &v, 4); return f; }
};
void wr32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
void wr16(uint32_t ea, uint32_t v) { vm_base[ea] = (uint8_t)(v >> 8); vm_base[ea + 1] = (uint8_t)v; }

struct Done { uint32_t course, lo, hi; };
std::mutex s_mx;
Done s_done[8];
int s_next;

void course_ready(uint32_t course)
{
    const Guest m;
    const int how = (int)gt5_setting_float("GT5_NEAR_PARTS", 1);
    if (how <= 0 || !m.ok(course, 0x100)) return;
    const bool old = m.rd32(course + 0x40) && m.rd32(course + 0x44);        // two pieces only the tracks of earlier games have
    if (!old && how < 2) return;
    const auto from = std::chrono::steady_clock::now();
    nearparts::Result r;
    if (!nearparts::look(m, course, old, &r)) { if (old) fprintf(stderr, "[near-parts] this track has no list of viewpoints that can be read: it stays as it is\n"); return; }
    std::lock_guard<std::mutex> g(s_mx);
    for (const Done& d : s_done)
        if (d.course == course) for (const nearparts::Spot& s : r.spots) { const uint32_t at = m.rd32(s.at + 0x10); if (at >= d.lo && at < d.hi) return; }
    if (!r.changed) return;
    size_t was = 0, now = 0;
    for (const nearparts::Spot& s : r.spots) { was += s.was.size(); now += s.now.size(); }
    const uint32_t bytes = r.bytes(), heap = gt5_memwatch_scene_of(course), to = heap && bytes && bytes <= kMost ? gt5_memwatch_for_scene(heap, bytes, 128, kSpare) : 0;
    if (to) {
        uint32_t at = to;
        for (const nearparts::Spot& s : r.spots) {
            for (size_t i = 0; i < s.now.size(); i++) wr16(at + 2 * (uint32_t)i, s.now[i]);
            wr32(s.at + 0x10, at);
            wr16(s.at + 8, (uint32_t)s.now.size());
            at += (uint32_t)((s.now.size() * 2 + 15) & ~(size_t)15);
        }
        s_done[s_next++ & 7] = {course, to, to + bytes};
    }
    fprintf(stderr, "[near-parts] %s: %zu viewpoints, %u parts, %u of them in no list, %u numbers of parts it hasn't got; a picture could have %zu of them, %s %zu (%u KB, %.1f ms)\n",
            old ? "a track of an earlier game" : "one of the game's own tracks", r.spots.size(), r.parts, r.nowhere, r.foreign, was / r.spots.size(),
            to ? "now" : heap ? "and that stays, there is no room for" : "and that stays, it lies in no scene's memory, for", now / r.spots.size(), bytes >> 10,
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count());
}

}  // namespace

extern "C" int gt5_nearparts_found(void) { return gt5_ppu_hook_in_build("course_ready", nullptr, nullptr) != 0; }

// hook:course_ready (src/native/ppu_natives.txt): a track's file is in the memory and has its addresses; r3 the track.
extern "C" void gt5_hook_course_ready(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t) { course_ready((uint32_t)r3); }
