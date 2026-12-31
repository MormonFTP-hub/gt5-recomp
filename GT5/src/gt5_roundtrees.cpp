// gt5_roundtrees.cpp - [round-trees] "Round trees" (GT5_ROUND_TREES, on unless 0): the trees along a track are full from every side.
//
// In the track's model a tree is one or two upright cards crossed at the trunk. The model's shapes are read from the disc in pieces while one
// drives (gt5_scenery.cpp); each time one is there, a function of the game puts its addresses into the model's list of parts (wrap:tree_part).
// In front of that this module looks at the shape: are there trees in it? Then the part gets corners and triangles of the port's own, made
// from the game's (gt5_roundtrees.h), and the game goes on with them. It draws them itself, with its own material and light, in the
// picture, in mirrors and in reflections; no renderer knows of it.
//
//   MEMORY    from the game's main heap, in pieces of 1 MB, at most kMost for a track. They go when the scene goes that has the track in it. A part
//             keeps its trees when its shape leaves the memory and comes back.
//   NEAR      how many corners a tree gets is settled when it is made, by its distance to the road (the boxes of the parts with two or more
//             layers of tarmac or grass), so it never changes shape while one looks. Far from the road the game's cards stay.
//   WEAK      where the graphics card was behind for ten seconds of a race, the next track has fewer (gt5_roundtrees_second); with "Track detail"
//             below 100 %, as Quality at Low has it, every track.
//
// Shadows on the ground are baked into the track and stay. Log: [round-trees], one line for a track.
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>

#include "gt5_memwatch.h"
#include "gt5_roundtrees.h"
#include "gt5_roundtrees_api.h"
#include "ppu_context.h"

extern "C" uint8_t* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" int gt5_setting_bool(const char* key, int if_unset);
extern "C" double gt5_setting_float(const char* key, double if_unset);
extern "C" void gt5_settings_on_change(const char* key, void (*fn)(const char*, const char*, const char*, void*), void* user);

namespace {

using namespace roundtrees;

uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
uint32_t rd16(uint32_t ea) { return (uint32_t)vm_base[ea] << 8 | vm_base[ea + 1]; }
float rdf(uint32_t ea) { const uint32_t v = rd32(ea); float f; memcpy(&f, &v, 4); return f; }
void wr32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
void wrf(uint32_t ea, float f) { uint32_t v; memcpy(&v, &f, 4); wr32(ea, v); }
bool ram(uint32_t ea, uint32_t bytes = 4) { return ea >= 0x10000u && ea < 0xD0000000u && bytes < 0x10000000u && ea + bytes <= 0xD0000000u; }

constexpr uint32_t kPiece = 1u << 20, kMost = 24u << 20;          // bytes: taken at a time; for one track
constexpr uint32_t kFewer = 14u << 20;                            // from here on new trees get fewer corners
constexpr uint32_t kSpare = 48u << 20;                            // stays free in one piece for the game
constexpr float kNear = 20, kMiddle = 64;                         // metres from the road
constexpr float kOpen = 30;                                         // the same where the cards are drawn from both sides

bool s_found;
std::atomic<bool> s_on{false};
std::atomic<bool> s_weak_next{false};                             // a card that was behind: from the next track on

// A track's file in memory. +0x14 parts, +0x18 formats, +0x38 parts of 48 bytes {kind, format, material, .., +8 corners, +0xC their place, +0x14 indices,
// +0x18 their place, +0x24 triangles, +0x28 the eight corners of the box round it}, +0x40 formats of 0x78 bytes {+8 values of a corner, +0x18 how many,
// +0x19 bytes a corner, +0x74 -> {+0 how the corners are stored, +4 values that are worked out while drawing}}, +0x44 {+8 materials of 0x34 bytes {+6 state, +0xA pictures, +0xC {name, sampler}}, +0x10 states
// of 0xA0, +0x14 samplers of 0x44 {+0x3A picture}}, +0x48 {+0x16 pictures, +0x1C of 32 bytes {place, bytes, +9 format, +0xC width, +0xE height}}.
struct Pic { Picture p; Known known; bool ok = false; };
struct Kept {
    uint8_t state = 0;                                            // 0 not seen, 1 nothing to do, 2 has the port's corners
    uint32_t corners = 0, index = 0, count = 0, indices = 0, count_was = 0, indices_was = 0;
};
struct Track {
    uint32_t file = 0, size = 0, parts = 0, table = 0, heap = 0;
    bool weak = false, said = false, full = false, names = false;
    std::vector<Kept> kept;
    std::unordered_map<uint32_t, std::unique_ptr<Pic>> pics;
    Road layered, flat;
    uint32_t at = 0, end = 0, taken = 0;                          // the piece being filled
    unsigned blind = 0;                                           // pictures that can't be read
    unsigned trees = 0, near_ = 0, left = 0, changed = 0, seen = 0, kinds[4] = {0, 0, 0, 0};
    int triangles_was = 0, triangles = 0;
    double area_was = 0, area = 0;                                // square metres to fill, seen from the side
    double ms = 0, slowest = 0;
};
std::mutex s_mx;
std::vector<std::unique_ptr<Track>> s_track;                      // s_mx; the road and what else is loaded with it: a handful

// Addresses in a file count from its start until the game has gone over them.
uint32_t place(const Track& t, uint32_t v) { return v && v < t.size && t.file > t.size ? t.file + v : v; }
std::string word(const Track& t, uint32_t v)
{
    v = place(t, v);
    std::string s;
    if (!ram(v, 40)) return s;
    for (int i = 0; i < 32 && vm_base[v + i]; i++) { const char c = (char)vm_base[v + i]; if (c < 32 || c > 126) return ""; s += c; }
    return s;
}

struct Material { uint32_t state = 0; int picture = -1; bool layers = false, any = false; };
Material material(const Track& t, uint32_t number)
{
    Material m;
    const uint32_t head = place(t, rd32(t.file + 0x44));
    if (!ram(head, 0x18)) return m;
    const uint32_t r = place(t, rd32(head + 8)) + 0x34 * number, states = place(t, rd32(head + 0x10)), samplers = place(t, rd32(head + 0x14));
    if (!ram(r, 0x34) || !ram(states) || !ram(samplers)) return m;
    m.state = states + 0xA0 * rd16(r + 6);
    const uint32_t n = rd16(r + 0xA), list = place(t, rd32(r + 0xC));
    if (!ram(m.state, 0xA0) || n > 16 || !ram(list, 8 * n)) return m;
    bool specular = false;
    int first = -1;
    for (uint32_t i = 0; i < n; i++) {
        const std::string w = word(t, rd32(list + 8 * i));
        const uint32_t s = samplers + 0x44 * rd32(list + 8 * i + 4);
        if (!ram(s, 0x44)) return m;
        const int pic = (int)rd16(s + 0x3A);
        if (!i) first = pic;
        if (w.rfind("diffuseMapS", 0) == 0) { m.picture = pic; m.any = true; }
        else if (w.rfind("diffuseMap", 0) == 0) m.layers = true;
        else if (w.rfind("specular", 0) == 0) specular = true;
    }
    if (!m.any && n && n <= 2) m.picture = first;                 // the names stand in the order of the alphabet; "diffuse" comes first
    m.layers |= specular && m.any;
    return m;
}

bool format(const Track& t, uint32_t number, Format* f)
{
    *f = Format();
    const uint32_t r = place(t, rd32(t.file + 0x40)) + 0x78 * number;
    if (number >= rd16(t.file + 0x18) || !ram(r, 0x78)) return false;
    const uint32_t list = place(t, rd32(r + 8)), n = vm_base[r + 0x18];
    const uint32_t more = place(t, rd32(r + 0x74));
    if ((more && (!ram(more, 16) || rd32(more) || rd16(more + 4))) || n > 16 || !ram(list, 8 * n)) return false;
    f->stride = vm_base[r + 0x19];
    for (uint32_t i = 0; i < n; i++) {
        const std::string w = word(t, rd32(list + 8 * i));
        const uint8_t* const b = vm_base + list + 8 * i + 4;
        const Element e{b[0], b[1], b[2]};
        if (w == "position") f->position = e;
        else if (w == "map12") f->map = e;
        else if (w == "vShadow") f->light = e;
        else if (w == "normal") f->normal = e;
        else if (w == "colorSet1") f->colour = e;
        else if (w == "shadow") f->shade = e;
        else return false;                                        // something a tree has not: the corners can't be made up
        if (b[3]) return false;
    }
    return f->ok();
}

// The box round a part.
bool box(uint32_t ea, V3* lo, V3* hi)
{
    if (!ram(ea, 96)) return false;
    *lo = {1e9f, 1e9f, 1e9f}; *hi = {-1e9f, -1e9f, -1e9f};
    for (int i = 0; i < 8; i++) {
        const V3 p{rdf(ea + 12 * i), rdf(ea + 12 * i + 4), rdf(ea + 12 * i + 8)};
        if (!(std::fabs(p.x) < 1e5f && std::fabs(p.y) < 1e5f && std::fabs(p.z) < 1e5f)) return false;
        *lo = {std::min(lo->x, p.x), std::min(lo->y, p.y), std::min(lo->z, p.z)};
        *hi = {std::max(hi->x, p.x), std::max(hi->y, p.y), std::max(hi->z, p.z)};
    }
    return true;
}
// It has to hold the round trees too, or trees at the picture's edge go.
void widen(uint32_t ea, V3 lo, V3 hi)
{
    V3 a, b;
    if (!box(ea, &a, &b)) return;
    const float was[2][3] = {{a.x, a.y, a.z}, {b.x, b.y, b.z}}, now[2][3] = {{std::min(a.x, lo.x), std::min(a.y, lo.y), std::min(a.z, lo.z)}, {std::max(b.x, hi.x), std::max(b.y, hi.y), std::max(b.z, hi.z)}};
    for (int i = 0; i < 8; i++)
        for (int k = 0; k < 3; k++) {
            const float v = rdf(ea + 12 * i + 4 * k);
            if (v == was[0][k]) wrf(ea + 12 * i + 4 * k, now[0][k]);
            else if (v == was[1][k]) wrf(ea + 12 * i + 4 * k, now[1][k]);
        }
}

// Where the road is: flat solid parts with more than one layer; and other flat ground of a small size, for a second look.
void roads(Track& t)
{
    std::unordered_map<uint32_t, Material> known;
    for (uint32_t i = 0; i < t.parts; i++) {
        const uint32_t p = t.table + 48 * i, kind = rd16(p);
        if (kind & 0x800) continue;
        const uint32_t number = rd16(p + 4);
        auto it = known.find(number);
        if (it == known.end()) it = known.emplace(number, material(t, number)).first;
        const Material& m = it->second;
        if (!m.state) continue;
        t.names |= m.any;
        if (rd32(m.state + 4) || rd32(m.state + 16) || (rd32(m.state + 152) >> 4 & 1)) continue;                       // see-through
        V3 lo, hi;
        if (!box(place(t, rd32(p + 0x28)), &lo, &hi)) continue;
        const float w = std::max(hi.x - lo.x, hi.z - lo.z), h = hi.y - lo.y;
        if (w < 3 || w > 200) continue;
        if (m.layers && h < 0.3f * w + 1) t.layered.add(lo.x, lo.z, hi.x, hi.z);
        else if (h < 0.08f * w + 0.5f && w < 120) t.flat.add(lo.x, lo.z, hi.x, hi.z);
    }
}

Pic* picture(Track& t, int number)
{
    auto& have = t.pics[(uint32_t)number];
    if (have) return have.get();
    have.reset(new Pic());
    const uint32_t head = place(t, rd32(t.file + 0x48));
    if (number < 0 || !ram(head, 0x20) || (uint32_t)number >= rd16(head + 0x16)) return have.get();
    const uint32_t e = place(t, rd32(head + 0x1C)) + 32u * (uint32_t)number;
    if (!ram(e, 32)) return have.get();
    const uint32_t at = place(t, rd32(e)), bytes = rd32(e + 4);
    const int form = vm_base[e + 9] & 0x9F, w = (int)rd16(e + 0xC), h = (int)rd16(e + 0xE);
    if (w < 8 || h < 8 || !ram(at, bytes)) return have.get();
    Picture& p = have->p;
    have->ok = read_dxt(vm_base + at, bytes, w, h, form, &p);
    while (have->ok && p.w * p.h > 256 * 256 && p.w > 8 && p.h > 8) {              // an outline needs no more
        Picture q;
        q.w = p.w / 2; q.h = p.h / 2; q.px.resize((size_t)q.w * q.h * 4);
        for (int y = 0; y < q.h; y++)
            for (int x = 0; x < q.w; x++)
                for (int k = 0; k < 4; k++) {
                    const uint8_t* const a = &p.px[4 * ((size_t)(2 * y) * p.w + 2 * x) + k];
                    q.px[4 * ((size_t)y * q.w + x) + k] = (uint8_t)((a[0] + a[4] + a[4 * (size_t)p.w] + a[4 * (size_t)p.w + 4] + 2) / 4);
                }
        p = std::move(q);
    }
    return have.get();
}

uint32_t room(Track& t, uint32_t bytes)
{
    bytes = (bytes + 127u) & ~127u;
    if (t.at && t.end - t.at >= bytes) { const uint32_t p = t.at; t.at += bytes; return p; }
    const uint32_t piece = std::max(kPiece, bytes);
    if (t.full || t.taken + piece > kMost) { t.full = true; return 0; }
    const uint32_t p = gt5_memwatch_for_scene(t.heap, piece, 128, kSpare);
    if (!p) { t.full = true; return 0; }
    t.taken += piece;
    t.at = p + bytes; t.end = p + piece;
    return p;
}

// One part's shape is there: entry {+0xC corners, +0x10 indices}.
void part_there(Track& t, uint32_t entry, uint32_t number)
{
    const uint32_t p = t.table + 48 * number;
    Kept& k = t.kept[number];
    if (k.state == 2) {
        if (rd32(p + 8) == k.count && rd32(p + 0x14) == k.indices) { wr32(entry + 0xC, k.corners); wr32(entry + 0x10, k.index); }
        return;
    }
    if (k.state == 1 || !s_on.load(std::memory_order_relaxed)) return;
    t.seen++;
    const uint32_t word0 = rd32(p), kind = word0 >> 16, count = rd32(p + 8), indices = rd32(p + 0x14), triangles = rd32(p + 0x24) & 0xFFFFFFu;
    k.state = 1;
    if ((kind & 0x80F) != 5 || (word0 & 0x04000000u) || count < 4 || count > 65535 || indices != 3 * triangles || indices > 300000) { RT_WHY(10, V3{}); return; }
    const Material m = material(t, rd16(p + 4));
    if (!m.state || m.picture < 0) { RT_WHY(11, V3{}); return; }
    const bool test = rd32(m.state + 4) != 0, soft = (rd32(m.state + 152) >> 4 & 1) != 0;
    if (!test && !soft) { RT_WHY(12, V3{}); return; }
    const uint32_t corners = rd32(entry + 0xC), index = rd32(entry + 0x10);
    Part part;
    if (!format(t, word0 & 0xFFFF, &part.format) || !ram(corners, count * (uint32_t)part.format.stride) || !ram(index, 2 * indices)) { RT_WHY(13, V3{}); return; }
    Pic* const pic = picture(t, m.picture);
    if (!pic->ok) { t.blind++; return; }
    const uint32_t ref = rd32(m.state + 12);
    part.corners = vm_base + corners; part.count = (int)count;
    part.index.resize(indices);
    for (uint32_t i = 0; i < indices; i++) part.index[i] = (uint16_t)rd16(index + 2 * i);
    part.culled = rd32(m.state + 144) != 0;
    part.ref = test && ref >= 16 && ref < 250 ? (int)ref : 128;
    part.picture = &pic->p; part.known = &pic->known;
    Made made;
    const Style style;
    const bool few = t.taken > kFewer;
    const auto level = [&](const V3& foot, float) {
        const float d = t.layered.from(foot.x, foot.z);
        if (t.weak) return d < kNear && part.culled ? 1 : 0;
        // Drawn from both sides, the game's crossed cards are a whole tree already: only near the road there is something to see for it.
        if (!part.culled) return d > kOpen ? 0 : few ? 1 : 2;
        if (d < kNear) return few ? 1 : 2;
        return d <= kMiddle || t.flat.from(foot.x, foot.z) < 6 ? 1 : 0;
    };
    if (!build(part, level, style, &made)) { t.left += (unsigned)made.left; return; }
    t.left += (unsigned)made.left;
    const uint32_t bytes = (uint32_t)made.corners.size(), to = room(t, bytes + 2 * (uint32_t)made.index.size() + 128);
    if (!to) return;
    memcpy(vm_base + to, made.corners.data(), bytes);
    const uint32_t list = (to + bytes + 127u) & ~127u;
    for (size_t i = 0; i < made.index.size(); i++) { vm_base[list + 2 * i] = (uint8_t)(made.index[i] >> 8); vm_base[list + 2 * i + 1] = (uint8_t)made.index[i]; }
    k.count_was = count; k.indices_was = indices;
    k.corners = to; k.index = list; k.count = (uint32_t)(made.corners.size() / (size_t)part.format.stride); k.indices = (uint32_t)made.index.size();
    k.state = 2;
    // The part's addresses are empty until the game writes them, so nobody draws it between these.
    widen(place(t, rd32(p + 0x28)), made.lo, made.hi);
    wr32(p + 8, k.count); wr32(p + 0x14, k.indices);
    wr32(p + 0x24, (rd32(p + 0x24) & 0xFF000000u) | (k.indices / 3));
    wr32(entry + 0xC, to); wr32(entry + 0x10, list);
    t.changed++; t.trees += (unsigned)made.trees; t.near_ += (unsigned)made.near_;
    for (int i = 0; i < 4; i++) t.kinds[i] += (unsigned)made.kinds[i];
    t.triangles_was += made.triangles_before; t.triangles += made.triangles_after;
    t.area_was += made.area_before; t.area += made.area_after;
}

void say(const Track& t)
{
    if (!t.seen) return;
    fprintf(stderr, "[round-trees] %u trees round (%u near the road; narrow %u, conifers %u, bushes %u, broad %u) in %u of %u parts, %u stay cards; triangles %d -> %d, to fill %.2f times as much, %.1f MB%s; "
            "%.0f ms, the slowest part %.1f; road boxes %zu + %zu; parts without a picture to read %u%s%s\n",
            t.trees, t.near_, t.kinds[0], t.kinds[1], t.kinds[2], t.kinds[3], t.changed, t.seen, t.left, t.triangles_was, t.triangles, t.area_was > 0 ? t.area / t.area_was : 1.0, t.taken / 1048576.0, t.full ? " (no more room)" : "",
            t.ms, t.slowest, t.layered.box.size(), t.flat.box.size(), t.blind, t.weak ? "; fewer, for a weak card" : "", t.names ? "" : "; the pictures' names can't be read");
}

Track* track_of(uint32_t file)
{
    const uint32_t size = rd32(file + 4), parts = rd16(file + 0x14);
    uint32_t table = rd32(file + 0x38);
    if (table < size && file > size) table += file;
    for (size_t i = 0; i < s_track.size(); i++) {
        if (s_track[i]->file != file) continue;
        if (s_track[i]->parts == parts && s_track[i]->table == table) return s_track[i].get();
        s_track.erase(s_track.begin() + (ptrdiff_t)i);            // another one in its place
        break;
    }
    if (!s_on.load(std::memory_order_relaxed) || !parts || !ram(table, 48 * parts) || s_track.size() >= 8) return nullptr;
    std::unique_ptr<Track> t(new Track());
    t->file = file; t->size = size < (64u << 20) ? size : 0; t->parts = parts; t->table = table;
    t->heap = gt5_memwatch_scene_of(file);
    const double detail = gt5_setting_float("PS3_WORLD_DETAIL", 100);                 // Quality at Low: the same as a card that was behind
    t->weak = s_weak_next.load(std::memory_order_relaxed) || (detail > 0 && detail < 100);
    t->kept.resize(parts);
    if (!t->heap) { t->full = true; fprintf(stderr, "[round-trees] the track %08X lies in no scene's memory: its trees stay\n", file); }
    else roads(*t);
    s_track.push_back(std::move(t));
    return s_track.back().get();
}

void setting(const char*, const char*, const char*, void*)
{
    const bool on = s_found && gt5_setting_bool("GT5_ROUND_TREES", 1) != 0;
    if (s_on.exchange(on) != on) fprintf(stderr, "[round-trees] %s\n", on ? "on" : "off from the next track on");
}
void loaded()
{
    s_found = gt5_ppu_hook_in_build("tree_part", nullptr, nullptr) != 0;
    gt5_settings_on_change("GT5_ROUND_TREES", setting, nullptr);
    setting(nullptr, nullptr, nullptr, nullptr);
}
struct AtLoad { AtLoad() { ps3_on_loaded(loaded); } } s_at_load;

}  // namespace

extern "C" int gt5_roundtrees_found(void) { return s_found ? 1 : 0; }

void gt5_roundtrees_ended(uint32_t heap)
{
    std::lock_guard<std::mutex> g(s_mx);
    for (size_t i = 0; i < s_track.size();) {
        if (s_track[i]->heap != heap) { i++; continue; }
        say(*s_track[i]);
        s_track.erase(s_track.begin() + (ptrdiff_t)i);
    }
}

// A card that can't keep up has fewer round trees from the next track on; never while one drives.
extern "C" void gt5_roundtrees_second(int race, float full, float card)
{
    static int behind;
    if (!race || !s_on.load(std::memory_order_relaxed)) { behind = 0; return; }
    behind = full < 0.95f && card > 0.93f ? behind + 1 : 0;
    if (behind != 10 || s_weak_next.exchange(true)) return;
    fprintf(stderr, "[round-trees] the graphics card is behind: fewer on the next track\n");
}

// ---- the hook (src/native/ppu_natives.txt): r3 the shape's entry in the piece just read, r4 the track's file, r5 the part ---------------

extern "C" int gt5_pre_tree_part(ppu_context* ctx)
{
    const uint32_t entry = (uint32_t)ctx->gpr[3], file = (uint32_t)ctx->gpr[4], number = (uint32_t)ctx->gpr[5];
    if (!s_found || !ram(entry, 0x18) || !ram(file, 0xB0)) return 0;
    const auto from = std::chrono::steady_clock::now();
    std::lock_guard<std::mutex> g(s_mx);
    if (!s_on.load(std::memory_order_relaxed) && s_track.empty()) return 0;
    Track* const t = track_of(file);
    if (!t || !t->heap || number >= t->parts) return 0;
    part_there(*t, entry, number);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
    t->ms += ms; t->slowest = std::max(t->slowest, ms);
    if (!t->said && t->seen >= t->parts * 3 / 5) { t->said = true; say(*t); }           // nearly all of it is there; the last word comes at its end
    return 0;
}
extern "C" void gt5_hook_tree_part(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}
