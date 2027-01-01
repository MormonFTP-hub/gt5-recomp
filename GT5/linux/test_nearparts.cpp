// test_nearparts.cpp - src/gt5_nearparts.cpp on a made-up track in a made-up memory. With a name: a track's file (taken out of the game's volume and
// unpacked) instead, its numbers printed.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "../src/gt5_nearparts.cpp"

extern "C" { uint8_t* vm_base; }
static std::vector<uint8_t> g_mem(0x8000000);
static int g_how = 1, g_room = 1, g_wrong;
static uint32_t g_free = 0x7000000;
extern "C" int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
extern "C" double gt5_setting_float(const char*, double) { return g_how; }
uint32_t gt5_memwatch_scene_of(uint32_t) { return 0x20000; }
uint32_t gt5_memwatch_for_scene(uint32_t, uint32_t size, uint32_t align, uint32_t)
{
    if (!g_room) return 0;
    g_free = (g_free + align - 1) & ~(align - 1);
    const uint32_t p = g_free;
    g_free += size;
    return p;
}
static void is(const char* what, long long a, long long b) { if (a != b) { g_wrong++; printf("WRONG %s: %lld, not %lld\n", what, a, b); } }
static void wrf(uint32_t ea, float f) { uint32_t v; memcpy(&v, &f, 4); wr32(ea, v); }
static const Guest G;

static constexpr uint32_t kCourse = 0x100000, kModelAt = 0x110000, kSeenAt = 0x180000;
// parts: a row of boxes of 10 x 10 metres, 50 m apart; viewpoints at 0, 400, 800 ..; each names the two parts at it
static void track(int parts, int spots, bool old, int foreign, bool own_addresses)
{
    memset(vm_base + kCourse, 0, 0x100000);
    wr32(kCourse, kCourse); wr32(kCourse + 4, kModelAt); wr32(kCourse + 0x28, kSeenAt);
    if (old) { wr32(kCourse + 0x40, kCourse + 0x900); wr32(kCourse + 0x44, kCourse + 0xA00); }
    const uint32_t from = own_addresses ? kModelAt : 0;
    wr32(kModelAt, nearparts::kModel); wr32(kModelAt + 4, 0x40000); wr16(kModelAt + 0x10, parts); wr32(kModelAt + 0x30, from + 0x200);
    for (int i = 0; i < parts; i++) {
        const uint32_t p = kModelAt + 0x200 + 48 * i, c = 0x200 + 48 * parts + 96 * i;
        if (i == 0) continue;                                      // the first is an empty one, as in the game's files
        wr32(p + 0x10, 0x01010008); wr32(p + 0x14, from + c);
        for (int k = 0; k < 8; k++) { wrf(kModelAt + c + 12 * k, 50.0f * i + (k & 1 ? 10 : 0)); wrf(kModelAt + c + 12 * k + 4, k & 2 ? 5 : 0); wrf(kModelAt + c + 12 * k + 8, k & 4 ? 10 : 0); }
    }
    wr32(kSeenAt, nearparts::kSeen); wr32(kSeenAt + 4, kSeenAt); wr32(kSeenAt + 0x20, kSeenAt + 0x1000); wr32(kSeenAt + 0x30, spots);
    for (int i = 0; i < spots; i++) {
        const uint32_t s = kSeenAt + 0x1000 + 32 * i, l = kSeenAt + 0x8000 + 16 * i;
        wrf(s, 400.0f * i); wrf(s + 4, 5); wr16(s + 8, foreign ? 3 : 2); wr32(s + 0x10, l);
        wr16(l, 8 * i + 1); wr16(l + 2, 8 * i + 2); wr16(l + 4, foreign);
    }
}
static std::vector<int> list(int spot)
{
    const uint32_t s = kSeenAt + 0x1000 + 32 * spot, at = G.rd32(s + 0x10);
    std::vector<int> v;
    for (uint32_t i = 0; i < G.rd16(s + 8); i++) v.push_back((int)G.rd16(at + 2 * i));
    return v;
}

int main(int argc, char** argv)
{
    vm_base = g_mem.data();
    if (argc > 1) {
        FILE* const f = fopen(argv[1], "rb");
        if (!f) return 2;
        const size_t n = fread(vm_base + 0x2000000, 1, 0x4000000, f);
        fclose(f);
        const uint32_t course = 0x2000000 + G.rd32(0x2000000 + 0x48);      // the first section: the list of addresses
        for (int o = 0; o < 0x100; o += 4) if (const uint32_t v = G.rd32(course + o)) wr32(course + o, course + v);
        const uint32_t seen = G.rd32(course + 0x28);
        for (const int o : {0x10, 0x14, 0x20, 0x24, 0x28}) if (const uint32_t v = G.rd32(seen + o)) wr32(seen + o, seen + v);
        for (uint32_t i = 0, s = G.rd32(seen + 0x20); i < G.rd32(seen + 0x30); i++, s += 32) if (const uint32_t v = G.rd32(s + 0x10)) wr32(s + 0x10, seen + v);
        g_how = 2;
        printf("%s: %zu bytes\n", argv[1], n); fflush(stdout);
        gt5_hook_course_ready(nullptr, course, 0, 0, 0);
        return 0;
    }
    for (const bool own : {false, true}) {
        track(40, 5, true, 0, own);
        gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
        // from 400 m: what begins at 650 or ends at 150 counts still
        std::vector<int> want;
        for (int i = 1; i < 40; i++) if (50 * i <= 650 && 50 * i + 10 >= 150) want.push_back(i);
        for (int i : {9, 10}) if (std::find(want.begin(), want.end(), i) == want.end()) want.push_back(i);
        is("parts near the second viewpoint", list(1) == want, 1);
        is("the empty part isn't named", list(0).front(), 1);
        const uint32_t before = g_free, at = G.rd32(kSeenAt + 0x1010);
        gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
        is("asked again: nothing more", g_free == before && G.rd32(kSeenAt + 0x1010) == at, 1);
    }
    // what its viewpoint named and lies far away stays
    track(40, 5, true, 0, true);
    wr16(kSeenAt + 0x8000 + 2, 39);
    gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
    is("named by the game, far away", list(0).back(), 39);
    // numbers of another make of the track: gone, and everything within a kilometre instead
    track(40, 5, true, 777, true);
    gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
    is("no number that isn't there", list(0).back(), 20);
    is("all within a kilometre", (long long)list(0).size(), 20);
    // the game's own tracks: as they are; with 2, near parts that some viewpoint names
    track(40, 5, false, 0, true);
    gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
    is("the game's own track", (long long)list(1).size(), 2);
    g_how = 2;
    gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
    is("with 2", list(1) == std::vector<int>({9, 10}), 1);
    g_how = 1;
    // no room, damaged, switched off: nothing is touched
    g_room = 0; track(40, 5, true, 0, true); gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0); is("no room", (long long)list(1).size(), 2); g_room = 1;
    track(40, 5, true, 0, true); wr32(kSeenAt + 0x1030, 0xFFFFFFF0u); gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0); is("an address that is none", G.rd32(kSeenAt + 0x1030), 0xFFFFFFF0u);
    track(40, 5, true, 0, true); wr32(kCourse + 0x28, 0); gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
    g_how = 0; track(40, 5, true, 0, true); gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0); is("switched off", (long long)list(1).size(), 2);
    printf("%d wrong\n", g_wrong);
    return g_wrong != 0;
}
