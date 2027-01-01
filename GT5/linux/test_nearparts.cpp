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
static int g_how = 1, g_shadows = 1, g_room = 1, g_wrong;
static uint32_t g_free = 0x7000000;
extern "C" int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
extern "C" double gt5_setting_float(const char* key, double) { return strstr(key, "SHADOWS") ? g_shadows : g_how; }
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
    wr32(kModelAt, nearparts::kModel); wr32(kModelAt + 4, 0x40000); wr32(kModelAt + 8, from); wr32(kModelAt + 0x6C, 0x30000); wr16(kModelAt + 0x10, parts); wr32(kModelAt + 0x30, from + 0x200);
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

// What a piece draws in a kind of pass: 0 a picture's (half: 1 what is solid, 2 what isn't), 1 a shadow's (half: 1 the road's, 2 the cars'). As the game's job reads it.
static bool g_own;                                                 // the model has its own addresses
static std::vector<int> drawn(uint32_t piece, int kind, int half)
{
    const uint32_t at = (g_own ? 0 : kModelAt) + G.rd32(piece + 0x18), n = G.rd32(piece + 0x1C);
    std::vector<int> v;
    for (uint32_t i = 0, k = 0; i < n && k < 100; k++) {
        const uint8_t o = vm_base[at + i];
        if (o == 0) return v;
        if (o == 5) {
            const int what = (int)G.rd16(at + i + 1), ways = vm_base[at + i + 3], w = what == 10000 ? kind : half;
            i = w < ways ? i + 6 + 2 * w + (int16_t)G.rd16(at + i + 4 + 2 * w) : i + 4 + 2 * ways;
        } else if (o == 9) i += 2 + vm_base[at + i + 1];
        else if (o == 0x3C) { v.push_back((int)G.rd16(at + i + 1)); i += 5; }
        else { v.push_back(-1); return v; }
    }
    v.push_back(-2);
    return v;
}
// What the game does with a model's offsets (2.11: 008C8534, one offset: 00EC8954): those from +6C on are places in the half on the graphics card.
static void addresses(uint32_t card)
{
    const uint32_t half = G.rd32(kModelAt + 0x6C);
    const auto turn = [&](uint32_t ea) { if (const uint32_t v = G.rd32(ea)) wr32(ea, v < half ? v + kModelAt : v - half + card); };
    for (const uint32_t o : {0x30, 0x38, 0x40}) turn(kModelAt + o);
    for (uint32_t i = 0; i < G.rd16(kModelAt + 0x10); i++) for (const uint32_t o : {0x14, 0x18}) turn(G.rd32(kModelAt + 0x30) + 48 * i + o);
    for (uint32_t i = 0; i < G.rd16(kModelAt + 0x14); i++) for (const uint32_t o : {0xC, 0x18, 0x28}) turn(G.rd32(kModelAt + 0x38) + 48 * i + o);
    wr32(kModelAt + 8, kModelAt); wr32(kModelAt + 0x6C, card);
    g_own = true;
}

// A track of an earlier game with a wall, a road, a wall and a ceiling on a road, a low kerb and a piece with a shadow of its own; each in its own piece.
static void upright(bool own_addresses)
{
    track(6, 1, true, 0, g_own = own_addresses);
    const uint32_t from = own_addresses ? kModelAt : 0, parts = 0x8000, formats = 0x9000, data = 0xA000, scripts = 0xC000;
    wr16(kModelAt + 0x14, 7); wr32(kModelAt + 0x38, from + parts); wr16(kModelAt + 0x18, 1); wr32(kModelAt + 0x40, from + formats);
    wr16(kModelAt + formats + 0x18, 0x0314);                        // three things a corner, 20 bytes
    // parts: 0 a wall 5 m high, 1 a road, 2 a wall, 3 the road below it, 4 a kerb 30 cm high, 5 a wall that throws a shadow already, 6 a ceiling above that road
    for (int i = 0; i < 7; i++) {
        const uint32_t p = kModelAt + parts + 48 * i, d = data + 0x200 * i;
        const float up = i == 1 || i == 3 || i == 6 ? 0 : i == 4 ? 0.3f : 5, side = i == 1 || i == 3 || i == 6 ? 10 : 0, floor = i == 6 ? 5 : 0;
        wr16(p, i == 5 ? 0x0805 : 0x0005); vm_base[p + 6] = i == 5; vm_base[p + 7] = 8;
        wr32(p + 8, 4); wr32(p + 0xC, from + d); wr32(p + 0x14, 6); wr32(p + 0x18, from + d + 0x80); wr32(p + 0x28, from + d + 0x100);
        for (int c = 0; c < 4; c++) { const uint32_t v = kModelAt + d + 20 * c; wrf(v, c & 1 ? 20 : 0); wrf(v + 4, floor + (c & 2 ? up : 0)); wrf(v + 8, c & 2 ? side : 0); }
        const int tris[2][6] = {{0, 2, 1, 1, 2, 3}, {0, 1, 2, 2, 1, 3}};    // the ground looks up, the ceiling down (as on the game's tracks: 99 of 100 square metres)
        for (int c = 0; c < 6; c++) wr16(kModelAt + d + 0x80 + 2 * c, tris[i == 6][c]);
        for (int c = 0; c < 8; c++) { const uint32_t v = kModelAt + d + 0x100 + 12 * c; wrf(v, c & 1 ? 20 : 0); wrf(v + 4, floor + (c & 2 ? up : 0)); wrf(v + 8, c & 4 ? side : 0); }
    }
    // the scripts as the game's files have them; pieces 1 to 5: wall / road / wall, road and ceiling / kerb / wall with a shadow
    const std::vector<int> of[6] = {{}, {0}, {1}, {2, 3, 6}, {4}, {5}};
    for (int i = 1; i < 6; i++) {
        std::vector<uint8_t> t = {5, 0x27, 0x10, 3, 0, 6, 0, 0, 0, 0, 9, 0, 5, 0x27, 0x11, 3, 0, 6, 0, 0, 0, 0, 9, 0};
        const auto draw = [&] { for (int q : of[i]) for (int b : {0x3C, 0, q, 0, 0}) t.push_back((uint8_t)b); };
        std::vector<size_t> outs = {10, 22};
        const auto out = [&] { outs.push_back(t.size()); t.push_back(9); t.push_back(0); };
        const auto way = [&](size_t word) { const int v = (int)t.size() - (int)word - 2; t[word] = (uint8_t)(v >> 8); t[word + 1] = (uint8_t)v; };
        draw(); out(); way(18); draw(); out(); way(20); out();
        way(6); if (i == 5) draw(); out(); way(8); out();
        for (size_t o : outs) t[o + 1] = (uint8_t)(t.size() - o - 2);
        t.push_back(0);
        const uint32_t p = kModelAt + 0x200 + 48 * i, at = scripts + 0x100 * i;
        memcpy(vm_base + kModelAt + at, t.data(), t.size());
        wr32(p + 0x18, from + at); wr32(p + 0x1C, (uint32_t)t.size()); wr16(p + 0x2E, i == 5 ? 5 : 4);
    }
    // a list for shadows of its own, with the last piece only
    const uint32_t l = kSeenAt + 0x10000;
    wr32(kCourse + 0x34, l); wr32(l, nearparts::kSeen); wr32(l + 0x20, l + 0x1000); wr32(l + 0x30, 1); wr16(l + 0x1008, 1); wr32(l + 0x1010, l + 0x2000); wr16(l + 0x2000, 5);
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
        for (const int o : {0x28, 0x34}) if (const uint32_t seen = G.rd32(course + o)) {
            for (const int q : {0x10, 0x14, 0x20, 0x24, 0x28}) if (const uint32_t v = G.rd32(seen + q)) wr32(seen + q, seen + v);
            for (uint32_t i = 0, s = G.rd32(seen + 0x20); i < G.rd32(seen + 0x30); i++, s += 32) if (const uint32_t v = G.rd32(s + 0x10)) wr32(s + 0x10, seen + v);
        }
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
    // the Master Mod's copies lack the two lists: known by the one at +10 and by hardly a part that throws a shadow
    for (const int casts : {0, 19, 44}) for (const bool ten : {false, true}) for (const bool own : {false, true}) {
        track(40, 5, false, 0, own);
        if (ten) wr32(kCourse + 0x10, kCourse + 0xB00);
        wr16(kModelAt + 0x14, 60); wr32(kModelAt + 0x38, (own ? kModelAt : 0) + 0x20000);
        for (int i = 0; i < 60; i++) { wr16(kModelAt + 0x20000 + 48 * i, i < casts ? 0x0805 : 0x0005); }
        g_shadows = 0;
        gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
        g_shadows = 1;
        is("an old track without its two lists", list(1).size() > 2, ten && casts < 44);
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
    // what stands upright or looks down throws a shadow on the cars, not on the road
    for (const bool own : {false, true}) {
        upright(own);
        const auto piece = [](int i) { return kModelAt + 0x200 + 48 * i; };
        std::vector<std::vector<int>> before;
        for (int i = 1; i < 6; i++) for (int h : {0, 1, 2}) before.push_back(drawn(piece(i), 0, h));
        is("the wall before", drawn(piece(1), 1, 2).empty(), 1);
        gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
        if (!own) {                                                 // as in the game: the track is ready, its model has offsets still
            is("offsets: nothing is changed yet", G.rd16(kModelAt + 0x8000) == 0x0005 && G.rd32(piece(1) + 0x18) == 0xC100 && drawn(piece(1), 1, 2).empty(), 1);
            addresses(0xC8000000u);
            gt5_hook_model_ready(nullptr, kModelAt + 0x40000, 0, 0, 0);
            is("another model's turn", G.rd16(kModelAt + 0x8000), 0x0005);
            gt5_hook_model_ready(nullptr, kModelAt, 0, 0, 0);
            is("the script is in the memory of its own", G.rd32(piece(1) + 0x18) >= 0x7000000 && G.rd32(piece(1) + 0x18) < g_free, 1);
        }
        is("the wall's shadow on the cars", drawn(piece(1), 1, 2) == std::vector<int>{0}, 1);
        is("... and on the road: none", drawn(piece(1), 1, 1).empty(), 1);
        is("the road throws none", drawn(piece(2), 1, 2).empty(), 1);
        is("of a wall, a road and a ceiling not the road", drawn(piece(3), 1, 2) == std::vector<int>({2, 6}), 1);
        is("a kerb throws none", drawn(piece(4), 1, 2).empty(), 1);
        is("a shadow of its own stays", drawn(piece(5), 1, 2) == std::vector<int>{5}, 1);
        size_t k = 0;
        for (int i = 1; i < 6; i++) for (int h : {0, 1, 2}) is("the picture draws what it drew", drawn(piece(i), 0, h) == before[k++], 1);
        const uint32_t parts = kModelAt + 0x8000;
        is("the wall's mark", G.rd16(parts), 0x0805); is("its layer", vm_base[parts + 6], 1); is("the road has none", G.rd16(parts + 48), 0x0005);
        is("the pieces' marks", G.rd16(piece(1) + 0x2E) << 8 | G.rd16(piece(2) + 0x2E), 5 << 8 | 4);
        const uint32_t l = kSeenAt + 0x11000, at = G.rd32(l + 0x10);
        is("the list for shadows: the wall 50 m away, not the one at 150, and what it had", G.rd16(l + 8) == 2 && G.rd16(at) == 1 && G.rd16(at + 2) == 5, 1);
        const uint32_t free_ = g_free;
        gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0);
        gt5_hook_model_ready(nullptr, kModelAt, 0, 0, 0);
        is("asked again: nothing more", g_free == free_ && drawn(piece(1), 1, 2) == std::vector<int>{0}, 1);
    }
    g_shadows = 0; upright(true); gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0); is("shadows switched off", G.rd16(kModelAt + 0x8000), 0x0005); g_shadows = 1;
    g_room = 0; upright(true); gt5_hook_course_ready(nullptr, kCourse, 0, 0, 0); is("no room for shadows", G.rd16(kModelAt + 0x8000), 0x0005); g_room = 1;
    printf("%d wrong\n", g_wrong);
    return g_wrong != 0;
}
