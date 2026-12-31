// test_roundtrees.cpp: "Round trees" (src/gt5_roundtrees.h, src/gt5_roundtrees.cpp) without the game: a made-up picture of a tree, cards with it as the game has
// them in a track's model (two crossed, one alone, both sides apart, half a picture for all four wings), and things that are no tree.
//
//   test_roundtrees                      the checks
//   test_roundtrees --count <file>...    numbers for parts of a real track, written to a file outside of this repository
//                                        (at the end --where: also where the trees stand that stay cards)
//   test_roundtrees --file <file>...     whole tracks through the hook, in a made-up memory (at the end --weak: as on a weak card; for --count too)
//   test_roundtrees --draw <file> <picture.png> [tree] [way] [kind]      before and after, seen from the road (a plain drawing routine of its own)
//
// Build: clang++ -std=c++20 -O2 -I../src -I<runtime>/runtime/ppu -I<runtime>/include test_roundtrees.cpp
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

#define ROUNDTREES_WHY
#include "../src/gt5_roundtrees.cpp"
static int g_why[16];
static bool s_where;
static roundtrees::V3 g_where[16][6];
void roundtrees::why(int k, V3 at) { if (g_why[k] < 6) g_where[k][g_why[k]] = at; g_why[k]++; }

using namespace roundtrees;

// What the rest of the port would be.
uint8_t* vm_base;
static int s_setting = 1;
static uint32_t s_heap_at, s_heap_end, s_scene = 0x01000000;
extern "C" void ps3_on_loaded(void (*fn)(void)) { fn(); }
extern "C" int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
extern "C" int gt5_setting_bool(const char*, int) { return s_setting; }
static double s_detail = 100;
extern "C" double gt5_setting_float(const char*, double) { return s_detail; }
extern "C" void gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*) {}
uint32_t gt5_memwatch_scene_of(uint32_t) { return s_scene; }
uint32_t gt5_memwatch_for_scene(uint32_t, uint32_t size, uint32_t align, uint32_t)
{
    const uint32_t p = (s_heap_at + align - 1) & ~(align - 1);
    if (p + size > s_heap_end) return 0;
    s_heap_at = p + size;
    return p;
}

static int s_bad, s_all;
static void check(const char* what, bool ok, const std::string& got = "")
{
    s_all++;
    if (ok) return;
    s_bad++;
    printf("FAIL %s %s\n", what, got.c_str());
}
static std::string f(double a, double b = 0, double c = 0) { char t[96]; snprintf(t, sizeof t, "(%.4g %.4g %.4g)", a, b, c); return t; }

// ---- a picture: an atlas of 256 x 128 with a broad tree on its left half and a conifer on its right, foot at v = 0 -------------------

static float noise(int x, int y) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u; h = (h ^ h >> 13) * 1274126177u; return (float)((h ^ h >> 16) & 0xFFFF) / 65535.0f; }
static float broad(float b) { return b < 0.28f ? 0.05f : 0.10f + 0.86f * std::sqrt(std::max(0.0f, 1 - std::pow((b - 0.62f) / 0.36f, 2.0f))); }
static float conifer(float b) { return b < 0.10f ? 0.06f : 0.06f + 0.86f * std::max(0.0f, 0.97f - b) / 0.87f; }
static Picture atlas()
{
    Picture p;
    p.w = 256; p.h = 128; p.px.assign(256 * 128 * 4, 0);
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 256; x++) {
            const float b = ((float)y + 0.5f) / 128, a = std::fabs((float)(x % 128) + 0.5f - 64) / 64;
            const float w = x < 128 ? broad(b) : conifer(b), trunk = b < 0.6f ? 0.05f : 0;
            const bool leaf = a < w - 0.05f * noise(x / 3, y / 3) && (noise(x / 2 + 900, y / 2) < 0.62f || a < 0.04f), wood = a < trunk;
            uint8_t* const o = &p.px[4 * ((size_t)y * 256 + x)];
            const float n = 0.6f + 0.7f * noise(x + 77, y + 5);
            o[0] = (uint8_t)(wood ? 70 : 62 * n); o[1] = (uint8_t)(wood ? 60 : 84 * n); o[2] = (uint8_t)(wood ? 45 : 38 * n);
            o[3] = leaf || wood ? 255 : 0;
        }
    return p;
}

struct Store {
    Format f;
    std::vector<uint8_t> corners;
    std::vector<uint16_t> index;
    int corner(V3 p, float u, float v, float sun, float sky)
    {
        const size_t at = corners.size();
        corners.resize(at + (size_t)f.stride, 0x5A);
        const float pos[4] = {p.x, p.y, p.z, 0}, map[4] = {u, v, 0, 0}, light[4] = {sun, sun, sun, sky};
        write(&corners[at], f.position, pos); write(&corners[at], f.map, map); write(&corners[at], f.light, light);
        return (int)(at / (size_t)f.stride);
    }
    void card(V3 foot, float az, float half, float h, float u0, float u1, float sun_a, float sun_b, bool back = false)
    {
        const float x = std::cos(az) * half, z = std::sin(az) * half;
        const int a = corner(foot + V3{-x, 0, -z}, u0, 0.001f, sun_a * 0.4f, 0.3f), b = corner(foot + V3{x, 0, z}, u1, 0.001f, sun_b * 0.4f, 0.3f);
        const int c = corner(foot + V3{x, h, z}, u1, 0.999f, sun_b, 0.8f), d = corner(foot + V3{-x, h, -z}, u0, 0.999f, sun_a, 0.8f);
        for (int k : {a, b, c, a, c, d}) index.push_back((uint16_t)k);
        if (back) for (int k : {a, c, b, a, d, c}) index.push_back((uint16_t)k);
    }
    Part part(const Picture& pic, Known& known, bool culled = false) const
    {
        Part p;
        p.corners = corners.data(); p.count = (int)(corners.size() / (size_t)f.stride); p.index = index; p.format = f; p.culled = culled; p.picture = &pic; p.known = &known;
        return p;
    }
};
static Format plain() { Format f; f.stride = 20; f.position = {0, 3, 2}; f.light = {12, 4, 4}; f.map = {16, 2, 1}; return f; }

static V3 pos_of(const Made& m, const Format& f, int i) { float v[4]; read(&m.corners[(size_t)i * f.stride], f.position, v); return {v[0], v[1], v[2]}; }

static void formats()
{
    for (int i = 0; i < 65536; i++) {
        const uint16_t h = (uint16_t)i;
        if ((h >> 10 & 31) == 31) continue;
        if (h == 0x8000) continue;
        if (float_to_half(half_to_float(h)) != h) { check("half", false, f(i, half_to_float(h), float_to_half(half_to_float(h)))); break; }
    }
    check("half one", float_to_half(1.0f) == 0x3C00 && float_to_half(0.5f) == 0x3800 && float_to_half(-2.0f) == 0xC000 && float_to_half(1e9f) == 0x7BFF);
    uint8_t b[16];
    const float v[4] = {0.25f, -0.5f, 0.99f, 0.125f};
    for (int type : {1, 2, 3, 4, 6}) {
        const Element e{2, type == 6 ? 1 : 4, type};
        float o[4];
        std::vector<uint8_t> c(24, 0);
        write(c.data(), e, v); read(c.data(), e, o);
        for (int k = 0; k < (type == 6 ? 3 : 4); k++) check("value", std::fabs(o[k] - (type == 4 && v[k] < 0 ? 0 : v[k])) < 0.004f, f(type, k, o[k]));
    }
    (void)b;
    // A block of DXT5: alpha 200 and 0, colours white and black; one of DXT1 with a hole.
    const uint8_t d5[16] = {200, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0x55, 0, 0, 0};
    Picture p;
    check("dxt5", read_dxt(d5, 16, 4, 4, 0x88, &p) && p.px[3] == 200 && p.px[0] == 0 && p.px[4 * 4] == 255);
    const uint8_t d1[8] = {0, 0, 0xFF, 0xFF, 3, 0, 0, 0};
    check("dxt1 with a hole", read_dxt(d1, 8, 4, 4, 0x86, &p) && p.px[3] == 0 && p.px[7] == 255);
    check("too short", !read_dxt(d1, 7, 4, 4, 0x86, &p));
}

// The shell is closed and looks outward: from a point on the trunk every triangle shows its back.
static void body_checks(const char* what, const Part& part, const Made& m, V3 foot, float height, float half, float light_was)
{
    const Format& fm = part.format;
    // With fronts only each piece is there once for either side, or it would be gone from one of them.
    std::map<std::vector<int>, int> ways;
    int wrong = 0, tris = 0;
    double sun = 0, area = 0;
    for (size_t k = 0; k + 2 < m.index.size(); k += 3) {
        const V3 a = pos_of(m, fm, m.index[k]), b = pos_of(m, fm, m.index[k + 1]), c = pos_of(m, fm, m.index[k + 2]);
        const V3 n = cross(b - a, c - a), mid = (a + b + c) * (1 / 3.0f) - foot;
        if (std::hypot(mid.x, mid.z) > half * 1.3f) continue;
        tris++;
        const float l = length(n);
        std::vector<int> key = {m.index[k], m.index[k + 1], m.index[k + 2]};
        const bool even = (key[0] < key[1]) == (key[1] < key[2]) ? key[0] < key[1] : !(key[0] < key[2]);
        std::sort(key.begin(), key.end());
        ways[key] += even ? 1 : 100;
        for (int e = 0; e < 3; e++) { float v[4]; read(&m.corners[(size_t)m.index[k + e] * fm.stride], fm.light, v); sun += v[0] * l / 6; }
        area += l / 2;
    }
    for (const auto& w : ways) wrong += part.culled ? w.second != 101 : w.second != 1 && w.second != 100;
    check(what, tris > 20 && wrong == 0, "not there for both sides " + f(wrong, tris));
    check(what, std::fabs(sun / area / light_was - 1) < 0.2, "light was, is " + f(light_was, sun / area));
    check(what, m.lo.y >= foot.y - 0.01f && m.hi.y <= foot.y + height + 0.01f, "height " + f(m.lo.y, m.hi.y));
}

// How much of it one sees, level, from 16 sides: the least of them and the mean, m2.
static void sides(const uint8_t* corners, const Format& f, const std::vector<uint16_t>& index, bool culled, float* least, float* mean)
{
    *least = 1e9f; *mean = 0;
    for (int a = 0; a < 16; a++) {
        const V3 to{std::cos(0.3927f * (float)a + 0.05f), 0, std::sin(0.3927f * (float)a + 0.05f)};
        float s = 0;
        for (size_t k = 0; k + 2 < index.size(); k += 3) {
            V3 p[3];
            for (int e = 0; e < 3; e++) { float v[4]; read(corners + (size_t)index[k + (size_t)e] * f.stride, f.position, v); p[e] = {v[0], v[1], v[2]}; }
            const float n = 0.5f * dot(cross(p[1] - p[0], p[2] - p[0]), to);
            s += culled ? std::max(n, 0.0f) : std::fabs(n);
        }
        *least = std::min(*least, s); *mean += s / 16;
    }
}

static void shapes()
{
    const Picture pic = atlas();
    Known known;
    const Style style;
    const auto near_ = [](const V3&, float) { return 2; };
    // Two crossed cards; the sun comes along +x.
    {
        Store s; s.f = plain();
        s.card({10, 5, 20}, 0, 4, 10, 0.0f, 0.5f, 0.1f, 0.9f);
        s.card({10, 5, 20}, 1.5708f, 4, 10, 0.0f, 0.5f, 0.5f, 0.5f);
        const int before = (int)s.corners.size() / 20;
        const Part p = s.part(pic, known, true);
        Made m;
        check("crossed: found", build(p, near_, style, &m) && m.trees == 1 && m.left == 0, f(m.trees, m.left));
        check("crossed: broad", m.kinds[kBroad] == 1, f(m.kinds[0], m.kinds[1], m.kinds[2]));
        check("crossed: corners", (int)m.corners.size() / 20 > before && m.corners.size() / 20 < 200, f((double)m.corners.size() / 20));
        body_checks("crossed", p, m, {10, 5, 20}, 10, 4, 0.36f);
        // The side to the sun is the lighter one, and it goes round.
        double lit[2] = {0, 0}, n[2] = {0, 0};
        float widest = 0;
        for (size_t i = 0; i < m.corners.size() / 20; i++) {
            const V3 q = pos_of(m, s.f, (int)i) - V3{10, 5, 20};
            float v[4]; read(&m.corners[i * 20], s.f.light, v);
            widest = std::max(widest, std::hypot(q.x, q.z));
            if (std::fabs(q.x) > 1.5f && q.y > 5) { lit[q.x > 0] += v[0]; n[q.x > 0]++; }
        }
        check("crossed: a lit side", lit[1] / n[1] > 1.6 * lit[0] / n[0], f(lit[0] / n[0], lit[1] / n[1]));
        check("crossed: no wider than its cards", widest < 4.2f, f(widest));
        check("crossed: to fill at most 1.5 times as much", m.area_after < 1.5 * m.area_before, f(m.area_before, m.area_after));
        // No leaf of the picture is cut off: each one lies inside of the outline.
        std::vector<Tree> t; int left = 0;
        t = find(p, &left);
        check("crossed: taken apart", t.size() == 1 && take_apart(p, &t[0]) && t[0].wings.size() == 4, f((double)t.size(), t.empty() ? 0 : (double)t[0].wings.size()));
        for (const Wing& w : t[0].wings) {
            std::vector<float> width;
            const std::vector<float> h = detail::rows_of(w.w, w.reach, 6, &width);
            int cut = 0;
            for (int y = 0; y < 128; y++)
                for (int x = 64; x < 128; x++) {
                    if (!pic.px[4 * ((size_t)y * 256 + x) + 3]) continue;
                    const float b = ((float)y + 0.5f) / 128, r = ((float)(x - 64) + 0.5f) / 64 * 4;
                    size_t k = 1;
                    while (k + 1 < h.size() && h[k] < b) k++;
                    const float reach = width[k - 1] + (width[k] - width[k - 1]) * (b - h[k - 1]) / (h[k] - h[k - 1]);
                    if (r > reach + 0.07f) cut++;
                }
            check("crossed: no leaves cut off", cut < 30, f(cut));
        }
    }
    // One card, a conifer; three more trees around it that stay; and a part of the model that is no tree at all.
    {
        Store s; s.f = plain();
        s.card({0, 0, 0}, 0.4f, 3, 14, 0.5f, 1.0f, 0.5f, 0.5f);
        s.card({100, 0, 0}, 0.4f, 3, 14, 0.5f, 1.0f, 0.5f, 0.5f);
        const size_t kept = s.corners.size() / 2;
        const Part p = s.part(pic, known, false);
        Made m;
        check("one card", build(p, [](const V3& q, float) { return q.x < 50 ? 1 : 0; }, style, &m) && m.trees == 1 && m.kinds[kConifer] == 1, f(m.trees, m.kinds[0], m.kinds[1]));
        check("the other one stays byte for byte", m.corners.size() > kept && !memcmp(m.corners.data(), &s.corners[kept], kept));
        bool good = m.index[0] == 0;
        for (uint16_t i : m.index) good &= i < m.corners.size() / 20;
        check("indices", good);
    }
    // Both sides apart with their own light, as on the Eiger.
    {
        Store s; s.f = plain();
        s.card({0, 0, 0}, 0, 3, 10, 0.0f, 0.5f, 0.2f, 0.2f);
        s.card({0, 0, 0}, 3.14159265f, 3, 10, 0.0f, 0.5f, 0.9f, 0.9f);
        const Part p = s.part(pic, known, true);
        Made m;
        check("two sides", build(p, near_, style, &m) && m.trees == 1);
        double lit[2] = {0, 0}, n[2] = {0, 0};
        for (size_t i = 0; i < m.corners.size() / 20; i++) {
            const V3 q = pos_of(m, s.f, (int)i);
            float v[4]; read(&m.corners[i * 20], s.f.light, v);
            if (std::fabs(q.z) > 0.6f && q.y > 5) { lit[q.z > 0] += v[0]; n[q.z > 0]++; }
        }
        check("two sides: each keeps its light", std::fabs(lit[0] / n[0] - lit[1] / n[1]) > 0.4, f(lit[0] / n[0], lit[1] / n[1]));
    }
    // All wings from half a picture, foot in the middle of the atlas.
    {
        Store s; s.f = plain();
        for (int k = 0; k < 4; k++) {
            const float az = 1.5708f * (float)k + 0.3f, x = std::cos(az) * 4, z = std::sin(az) * 4;
            const int a = s.corner({0, 0, 0}, 0.25f, 0, 0.5f, 0.5f), b = s.corner({x, 0, z}, 0.5f, 0, 0.5f, 0.5f), c = s.corner({x, 9, z}, 0.5f, 1, 0.5f, 0.5f), d = s.corner({0, 9, 0}, 0.25f, 1, 0.5f, 0.5f);
            for (int q : {a, b, c, a, c, d, a, c, b, a, d, c}) s.index.push_back((uint16_t)q);
        }
        const Part p = s.part(pic, known, true);
        Made m;
        check("half a picture", build(p, near_, style, &m) && m.trees == 1 && m.kinds[kBroad] == 1, f(m.trees, m.left));
        body_checks("half a picture", p, m, {0, 0, 0}, 9, 4, 0.5f);
    }
    // What is no tree: a wall of trees with the picture four times, a card with a full picture, a card without holes, something flat.
    {
        Picture full = pic;
        for (size_t i = 0; i < full.px.size(); i += 4) if (noise((int)(i / 4 % 256) / 2, (int)(i / 1024) / 2) < 0.5f) { full.px[i + 1] = 90; full.px[i + 3] = 255; }
        Known other;
        Store s; s.f = plain();
        s.card({0, 0, 0}, 0, 4, 9, 0.0f, 0.5f, 0.5f, 0.5f);
        Made m;
        check("a hedge stays", !build(s.part(full, other), near_, style, &m), f(m.trees));
        Store wall; wall.f = plain();
        wall.card({0, 0, 0}, 0, 4, 9, 0.0f, 0.999f, 0.5f, 0.5f);
        wall.corners[16] = 0x80; wall.corners[17] = 1;                 // u = -1: the picture twice
        check("a wall stays", !build(wall.part(pic, known), near_, style, &m));
        Store flat; flat.f = plain();
        const int a = flat.corner({0, 0, 0}, 0, 0, 1, 1), b = flat.corner({4, 0, 0}, 0.5f, 0, 1, 1), c = flat.corner({4, 0.1f, 4}, 0.5f, 1, 1, 1);
        for (int q : {a, b, c}) flat.index.push_back((uint16_t)q);
        check("a flat thing stays", !build(flat.part(pic, known), near_, style, &m));
        Part broken = s.part(pic, known);
        broken.index[3] = 999;
        check("an index beyond the end", !build(broken, near_, style, &m));
        broken = s.part(pic, known); broken.format.stride = 12;
        check("another format", !build(broken, near_, style, &m));
    }
    // A part too full for all of its trees.
    {
        Style st; st.most = 3000;
        Store s; s.f = plain();
        for (int k = 0; k < 40; k++) { s.card({(float)k * 12, 0, 0}, 0.2f, 4, 10, 0, 0.5f, 0.5f, 0.5f); s.card({(float)k * 12, 0, 0}, 1.77f, 4, 10, 0, 0.5f, 0.5f, 0.5f); }
        Made m;
        const bool any = build(s.part(pic, known, true), near_, st, &m);
        check("a full part", any && m.trees > 10 && m.near_ < 40 && m.corners.size() / 20 < 3000 + 40 * 8u && m.trees + m.left == 40, f(m.trees, m.left));
        bool good = true;
        for (uint16_t i : m.index) good &= i < m.corners.size() / 20;
        check("a full part: indices", good);
    }
    // From every side a tree: crossed cards turned, with many corners and with few, drawn from both sides and fronts only.
    for (int k = 0; k < 32; k++) {
        const bool culled = k & 1; const int level = k & 2 ? 2 : 1;
        Store q; q.f = plain();
        const float a = 0.2f * (float)(k >> 2), x = 25.0f * (float)k;
        q.card({x, 0, 3}, a, 4, 10, 0, 0.5f, 0.5f, 0.5f); q.card({x, 0, 3}, a + 1.57f, 4, 10, 0, 0.5f, 0.5f, 0.5f);
        Made m;
        float least = 0, mean = 0;
        if (build(q.part(pic, known, culled), [&](const V3&, float) { return level; }, style, &m)) sides(m.corners.data(), q.f, m.index, culled, &least, &mean);
        check("from every side a tree", least > 0.65f * mean, f(k, least, mean));
    }
    // The model is cut into cells: a tree that misses a triangle is one, the triangle alone in the next cell is none.
    {
        Store s; s.f = plain();
        s.card({0, 0, 0}, 0.2f, 4, 10, 0, 0.5f, 0.5f, 0.5f); s.card({0, 0, 0}, 1.77f, 4, 10, 0, 0.5f, 0.5f, 0.5f);
        Made m;
        Part most = s.part(pic, known, true);
        most.index.resize(most.index.size() - 3);
        check("a tree without one triangle", build(most, near_, style, &m) && m.trees == 1, f(m.trees, m.left));
        Store one; one.f = plain();
        const int a = one.corner({0.38f, 0, 1.06f}, 0.5f, 0, 0.5f, 0.5f), b = one.corner({-0.38f, 10, -1.06f}, 0.40f, 1, 0.5f, 0.5f), c = one.corner({0.38f, 5, 1.06f}, 0.5f, 0.5f, 0.5f, 0.5f);
        for (int q : {a, b, c}) one.index.push_back((uint16_t)q);
        check("what a cut left of a tree stays", !build(one.part(pic, known, true), near_, style, &m), f(m.trees, m.left));
    }
    // How far from the road.
    {
        Road r;
        r.add(0, 0, 100, 10);
        check("on the road", r.from(50, 5) == 0 && std::fabs(r.from(50, 30) - 20) < 0.01f && r.from(50, 90) == 1000 && r.from(-3000, 0) == 1000);
        r.add(0, 0, 9000, 10);
        check("a box too large", r.box.size() == 1);
    }
}

// ---- the hook, on a track file as it lies in the game's memory ---------------------------------------------------------------------

struct File {
    uint32_t base, at;
    void u32(uint32_t o, uint32_t v) { wr32(base + o, v); }
    void u16(uint32_t o, uint32_t v) { vm_base[base + o] = (uint8_t)(v >> 8); vm_base[base + o + 1] = (uint8_t)v; }
    uint32_t get(uint32_t bytes) { const uint32_t p = at; at = (at + bytes + 15) & ~15u; return p; }
    uint32_t text(const char* t) { const uint32_t p = get((uint32_t)strlen(t) + 1); memcpy(vm_base + base + p, t, strlen(t) + 1); return p; }
};
static uint32_t call_part(uint32_t entry, uint32_t file, uint32_t number)
{
    static ppu_context ctx;
    ctx.gpr[3] = entry; ctx.gpr[4] = file; ctx.gpr[5] = number;
    const int r = gt5_pre_tree_part(&ctx);
    const uint32_t p = rd32(file + 0x38) + (rd32(file + 0x38) < file ? file : 0) + 48 * number;       // and then the game's own work
    wr32(p + 0xC, rd32(entry + 0xC)); wr32(p + 0x18, rd32(entry + 0x10));
    return r ? 0 : p;
}
static void forget_part(uint32_t p) { wr32(p + 0xC, 0); wr32(p + 0x10, 0); wr32(p + 0x18, 0); wr32(p + 0x1C, 0); }

// Parts: 0 trees, 1 the road, 2 trees far from it, 3 a shadow, 4 trees with "both sides", 5 trees with a value of a corner nobody knows
static File make_file(uint32_t base, const Picture& pic, const Store& trees, bool relative)
{
    File f{base, 0xC0};
    memset(vm_base + base, 0, 0x100000);
    const uint32_t add = relative ? 0 : base, parts = f.get(48 * 6), formats = f.get(0x78 * 2), head = f.get(0x20), pics = f.get(0x20), mats = f.get(0x34 * 3), states = f.get(0xA0 * 3), samplers = f.get(0x44 * 2), entries = f.get(64);
    f.u32(4, 0x100000); f.u16(0x14, 6); f.u16(0x18, 2);
    f.u32(0x38, parts + add); f.u32(0x40, formats + add); f.u32(0x44, head + add); f.u32(0x48, pics + add);
    f.u32(head + 8, mats + add); f.u32(head + 0x10, states + add); f.u32(head + 0x14, samplers + add);
    f.u16(pics + 0x16, 2); f.u32(pics + 0x1C, entries + add);
    // The picture as DXT5 blocks of one colour, alpha 8 bits a texel in steps of what it has: 0 or 255.
    const uint32_t bytes = (uint32_t)dxt_bytes(pic.w, pic.h, 0x88), at = f.get(bytes);
    uint8_t* o = vm_base + base + at;
    for (int y = 0; y < pic.h; y += 4) for (int x = 0; x < pic.w; x += 4, o += 16) {
        o[0] = 255; o[1] = 0;
        uint64_t a = 0;
        int c[3] = {0, 0, 0}, n = 0;
        for (int k = 0; k < 16; k++) { const uint8_t* const q = &pic.px[4 * ((size_t)(y + k / 4) * pic.w + x + k % 4)]; if (!q[3]) a |= 1ull << (3 * k); else { n++; for (int e = 0; e < 3; e++) c[e] += q[e]; } }
        for (int k = 0; k < 6; k++) o[2 + k] = (uint8_t)(a >> (8 * k));
        if (n) for (int e = 0; e < 3; e++) c[e] /= n;
        const uint32_t w = (uint32_t)(c[0] >> 3 << 11 | c[1] >> 2 << 5 | c[2] >> 3);
        o[8] = (uint8_t)w; o[9] = (uint8_t)(w >> 8);
    }
    f.u32(entries, at + add); f.u32(entries + 4, bytes); vm_base[base + entries + 9] = 0x88; f.u16(entries + 0xC, (uint32_t)pic.w); f.u16(entries + 0xE, (uint32_t)pic.h);
    f.u16(samplers + 0x3A, 0); f.u16(samplers + 0x44 + 0x3A, 1);
    const uint32_t diffuse = f.text("diffuseMapSampler"), second = f.text("diffuseMap2Sampler");
    const auto material = [&](uint32_t n, uint32_t state, bool layers) {
        const uint32_t m = mats + 0x34 * n, l = f.get(16);
        f.u16(m + 6, state); f.u16(m + 0xA, layers ? 2 : 1); f.u32(m + 0xC, l + add);
        if (layers) { f.u32(l, second + add); f.u32(l + 4, 1); }
        f.u32(l + (layers ? 8 : 0), diffuse + add); f.u32(l + (layers ? 12 : 4), 0);
    };
    material(0, 0, false); material(1, 1, true); material(2, 2, false);
    f.u32(states + 4, 1); f.u32(states + 12, 128); f.u32(states + 144, 1);                               // cut out, fronts only
    f.u32(states + 0xA0 + 144, 1);                                                                       // solid
    f.u32(states + 0x140 + 152, 1 << 4);                                                                 // soft edges, both sides
    const char* const names[4] = {"position", "vShadow", "map12", "tangent"};
    const uint8_t values[4][4] = {{0, 3, 2, 0}, {12, 4, 4, 0}, {16, 2, 1, 0}, {16, 2, 1, 0}};
    for (uint32_t k = 0; k < 2; k++) {
        const uint32_t e = formats + 0x78 * k, l = f.get(32);
        f.u32(e + 8, l + add); vm_base[base + e + 0x18] = k ? 4 : 3; vm_base[base + e + 0x19] = 20;
        for (uint32_t i = 0; i < 3 + k; i++) { f.u32(l + 8 * i, f.text(names[i]) + add); memcpy(vm_base + base + l + 8 * i + 4, values[i], 4); }
    }
    const auto part = [&](uint32_t n, uint32_t kind, uint32_t form, uint32_t mat, uint32_t count, uint32_t index, V3 lo, V3 hi) {
        const uint32_t p = parts + 48 * n, b = f.get(96);
        f.u16(p, kind); f.u16(p + 2, form); f.u16(p + 4, mat); f.u32(p + 8, count); f.u32(p + 0x14, index); f.u32(p + 0x24, 0x01000000u | index / 3); f.u32(p + 0x28, b + base);
        for (uint32_t i = 0; i < 8; i++) { wrf(base + b + 12 * i, i & 1 ? hi.x : lo.x); wrf(base + b + 12 * i + 4, i & 2 ? hi.y : lo.y); wrf(base + b + 12 * i + 8, i & 4 ? hi.z : lo.z); }
    };
    const uint32_t c = (uint32_t)trees.corners.size() / 20, i = (uint32_t)trees.index.size();
    part(0, 5, 0, 0, c, i, {-3, 0, -3}, {60, 9, 3});
    part(1, 5, 0, 1, 4, 6, {-20, 0, -30}, {90, 0.5f, -10});
    part(2, 5, 0, 0, c, i, {2997, 0, -3}, {3060, 9, 3});
    part(3, 0x805, 0, 0, c, i, {-3, 0, -3}, {60, 9, 3});
    part(4, 5, 0, 2, c, i, {-3, 0, -3}, {60, 9, 3});
    part(5, 5, 1, 0, c, i, {-3, 0, -3}, {60, 9, 3});
    return f;
}
// A shape as the loader has it: the entry, corners, indices. far_: the trees stand 3 km away.
static uint32_t shape(uint32_t at, const Store& s, float far_)
{
    const uint32_t c = at + 0x40, i = c + (uint32_t)s.corners.size();
    memcpy(vm_base + c, s.corners.data(), s.corners.size());
    if (far_ != 0) for (uint32_t k = 0; k < s.corners.size(); k += 20) wrf(c + k, rdf(c + k) + far_);
    for (size_t k = 0; k < s.index.size(); k++) { vm_base[i + 2 * k] = (uint8_t)(s.index[k] >> 8); vm_base[i + 2 * k + 1] = (uint8_t)s.index[k]; }
    wr32(at + 0xC, c); wr32(at + 0x10, i); wr32(at + 0x14, 0);
    return at;
}

static void hook()
{
    vm_base = (uint8_t*)calloc(1, 0x08000000);
    const Picture pic = atlas();
    Store s; s.f = plain();
    for (int k = 0; k < 6; k++) { s.card({(float)k * 11, 0, 0}, 0.2f, 3, 9, 0, 0.5f, 0.2f, 0.8f); s.card({(float)k * 11, 0, 0}, 1.77f, 3, 9, 0, 0.5f, 0.5f, 0.5f); }
    const uint32_t count = (uint32_t)s.corners.size() / 20, indices = (uint32_t)s.index.size();
    for (int relative = 0; relative < 2; relative++) {
        const uint32_t base = 0x02000000;
        make_file(base, pic, s, relative != 0);
        s_heap_at = 0x05000000; s_heap_end = 0x07000000;
        const auto ours = [](uint32_t a) { return a >= 0x05000000u && a < 0x07000000u; };
        uint32_t p[6];
        for (uint32_t k = 0; k < 6; k++) p[k] = call_part(shape(0x03000000 + 0x10000 * k, s, k == 2 ? 3000.0f : 0.0f), base, k);
        check("trees near the road are ours", ours(rd32(p[0] + 0xC)) && ours(rd32(p[0] + 0x18)) && rd32(p[0] + 8) > count && rd32(p[0] + 0x14) > indices, f(rd32(p[0] + 8), rd32(p[0] + 0x14)));
        check("its triangles are counted", rd32(p[0] + 0x24) == (0x01000000u | rd32(p[0] + 0x14) / 3));
        check("the place of the indices suits the card", !(rd32(p[0] + 0x18) & 127) && !(rd32(p[0] + 0xC) & 127));
        check("the box holds them", rdf(rd32(p[0] + 0x28)) <= -3.0f && rdf(rd32(p[0] + 0x28) + 12) >= 58.0f && rdf(rd32(p[0] + 0x28) + 8) < -2.9f);
        for (uint32_t k : {1u, 2u, 3u, 5u}) check("others stay", !ours(rd32(p[k] + 0xC)) && rd32(p[k] + 8) == (k == 1 ? 4u : count), f(k));
        check("both sides, soft edges: ours too", ours(rd32(p[4] + 0xC)));
        for (uint32_t i = 0; i < rd32(p[0] + 0x14); i++) if (rd16(rd32(p[0] + 0x18) + 2 * i) >= rd32(p[0] + 8)) { check("an index within", false); break; }
        // The shape goes and comes back: the same ones again, no memory more; and with the setting off as well.
        const uint32_t was = rd32(p[0] + 0xC), used = s_heap_at;
        for (int off = 0; off < 2; off++) {
            forget_part(p[0]);
            if (off) { s_setting = 0; setting(nullptr, nullptr, nullptr, nullptr); }
            call_part(shape(0x03100000, s, 0), base, 0);
            check("once more: the same ones", rd32(p[0] + 0xC) == was && s_heap_at == used, f(off));
        }
        // The track ends; the next one at the same place starts anew, off now.
        gt5_roundtrees_ended(0x1234);
        check("another scene's end", s_track.size() == 1);
        gt5_roundtrees_ended(s_scene);
        check("its scene's end", s_track.empty());
        make_file(base, pic, s, relative != 0);
        call_part(shape(0x03000000, s, 0), base, 0);
        check("off: nothing", !ours(rd32(p[0] + 0xC)) && rd32(p[0] + 8) == count && s_track.empty());
        s_setting = 1; setting(nullptr, nullptr, nullptr, nullptr);
        // No room: the game's own. A file read anew in the same place without a word of its end: seen by its counts.
        s_heap_at = s_heap_end;
        call_part(shape(0x03000000, s, 0), base, 0);
        check("no room: the game's cards", !ours(rd32(p[0] + 0xC)) && rd32(p[0] + 8) == count);
        gt5_roundtrees_ended(s_scene);
        // A card that was behind: fewer corners, and none where both sides are drawn.
        s_heap_at = 0x05000000;
        for (int k = 0; k < 9; k++) gt5_roundtrees_second(1, 0.7f, 0.99f);
        gt5_roundtrees_second(1, 1.0f, 0.99f);
        for (int k = 0; k < 9; k++) gt5_roundtrees_second(1, 0.7f, 0.99f);
        check("behind for nine seconds: no", !s_weak_next);
        gt5_roundtrees_second(1, 0.7f, 0.99f);
        check("for ten: yes", s_weak_next);
        make_file(base, pic, s, relative != 0);
        const uint32_t all = 6u * 4 * 2 * 18;
        call_part(shape(0x03000000, s, 0), base, 0); call_part(shape(0x03010000, s, 0), base, 4);
        check("a weak card: fewer", ours(rd32(p[0] + 0xC)) && rd32(p[0] + 8) < all && !ours(rd32(p[4] + 0xC)), f(rd32(p[0] + 8), all));
        gt5_roundtrees_ended(s_scene);
        gt5_roundtrees_second(0, 1, 0);
        s_weak_next = false;
        s_detail = 50;
        make_file(base, pic, s, relative != 0);
        call_part(shape(0x03000000, s, 0), base, 0);
        check("Quality at Low: fewer", ours(rd32(p[0] + 0xC)) && rd32(p[0] + 8) < all);
        gt5_roundtrees_ended(s_scene);
        s_detail = 100;
    }
    // No scene known: nothing.
    s_scene = 0;
    make_file(0x02000000, pic, s, false);
    const uint32_t p = call_part(shape(0x03000000, s, 0), 0x02000000, 0);
    check("no scene known: the game's cards", rd32(p + 8) == count);
    s_scene = 0x01000000;
    s_track.clear();
    free(vm_base);
}

// A whole track through the hook.
static int whole(const char* name)
{
    FILE* const in = fopen(name, "rb");
    if (!in) { printf("%s: can't be read\n", name); return 1; }
    vm_base = (uint8_t*)calloc(1, 0x0C000000);
    s_heap_at = 0x08000000; s_heap_end = 0x0C000000;
    const uint32_t file = 0x03000000;
    uint32_t at = 0x05000000, n = 0;
    char m[4];
    const auto get = [&](void* p, size_t k) { return fread(p, 1, k, in) == k; };
    bool ok = get(m, 4) && !memcmp(m, "RTF1", 4) && get(&n, 4) && get(vm_base + file, n) && get(&n, 4);
    std::vector<std::pair<uint32_t, uint32_t>> all;
    for (uint32_t i = 0, pieces = n; ok && i < pieces; i++) {
        uint32_t h[2];
        ok = get(h, 8);
        if (at + h[0] >= 0x08000000u) at = 0x05000000;                           // the store goes round, as the game's does
        ok = ok && get(vm_base + at, h[0]);
        for (uint32_t k = 0; ok && k < h[1]; k++) {
            uint32_t e[2];
            ok = get(e, 8);
            const uint32_t entry = at + e[0];
            for (int o : {0xC, 0x10}) wr32(entry + o, entry + rd32(entry + o));          // the game's own first step
            call_part(entry, file, e[1]);
            all.push_back({e[1], 0});
        }
        at = (at + h[0] + 127) & ~127u;
    }
    fclose(in);
    printf("%s%s: %zu shapes; not looked at: another kind %d, no picture %d, solid %d, another format %d\n", name, ok ? "" : " (broken)", all.size(), g_why[10], g_why[11], g_why[12], g_why[13]);
    memset(g_why, 0, sizeof g_why);
    // The busiest place: how many triangles more there are within 300 m of one spot of the road.
    if (!s_track.empty()) {
        const Track& t = *s_track[0];
        int worst = 0;
        for (const Road::Box& b : t.layered.box) {
            int here = 0;
            for (uint32_t k = 0; k < t.parts; k++) {
                V3 lo, hi;
                if (t.kept[k].state != 2 || !box(place(t, rd32(t.table + 48 * k + 0x28)), &lo, &hi)) continue;
                if (std::hypot(0.5f * (lo.x + hi.x - b.x0 - b.x1), 0.5f * (lo.z + hi.z - b.z0 - b.z1)) < 300) here += (int)(t.kept[k].indices - t.kept[k].indices_was) / 3;
            }
            worst = std::max(worst, here);
        }
        printf("  most more triangles within 300 m of one place: %d\n", worst);
    }
    fflush(stdout);
    gt5_roundtrees_ended(s_scene);
    free(vm_base);
    return !ok;
}

// ---- a real track ----------------------------------------------------------------------------------------------------------

struct Real {
    std::map<int, Picture> pictures;
    std::vector<std::pair<float, float>> line;
    struct P { int number, pic; Store s; bool culled; int ref; };
    std::vector<P> parts;
    // A spot of the line: `far_` metres from a tree, before it when negative; or, with far_ 0, `along` metres on from the spot nearest to it.
    V3 at_line(const V3& foot, float far_, float along) const
    {
        const int n = (int)line.size();
        int best = 0;
        float least = 1e9f;
        for (int i = 0; i < n; i++) { const float d = std::hypot(line[(size_t)i].first - foot.x, line[(size_t)i].second - foot.z); if (d < least) { least = d; best = i; } }
        const int step = (far_ != 0 ? far_ : along) < 0 ? -1 : 1;
        float gone = 0;
        int i = best;
        for (int k = 0; k < n; k++, i = ((i + step) % n + n) % n) {
            const auto a = line[(size_t)i], b = line[(size_t)(((i + step) % n + n) % n)];
            const float len = std::hypot(b.first - a.first, b.second - a.second);
            for (float g = 0; g < len; g += 0.5f) {
                const float x = a.first + (b.first - a.first) * g / len, z = a.second + (b.second - a.second) * g / len;
                if (far_ != 0 ? std::hypot(x - foot.x, z - foot.z) >= std::fabs(far_) : gone + g >= std::fabs(along)) return {x, 0, z};
            }
            gone += len;
        }
        return {line[(size_t)best].first, 0, line[(size_t)best].second};
    }
    float from_line(float x, float z) const
    {
        float best = 1e18f;
        for (size_t i = 0; i < line.size(); i++) {
            const auto a = line[i], b = line[(i + 1) % line.size()];
            const float dx = b.first - a.first, dz = b.second - a.second, l = dx * dx + dz * dz;
            if (l > 4e5f) continue;
            const float t = l > 0 ? clamp(((x - a.first) * dx + (z - a.second) * dz) / l, 0, 1) : 0, ex = x - a.first - t * dx, ez = z - a.second - t * dz;
            best = std::min(best, ex * ex + ez * ez);
        }
        return std::sqrt(best);
    }
};
static bool load(const char* name, Real* o)
{
    FILE* const in = fopen(name, "rb");
    if (!in) return false;
    char m[4];
    int32_t n = 0;
    const auto get = [&](void* p, size_t k) { return fread(p, 1, k, in) == k; };
    bool ok = get(m, 4) && !memcmp(m, "RTD1", 4) && get(&n, 4);
    for (int i = 0; ok && i < n; i++) {
        int32_t h[5];
        ok = get(h, 20);
        std::vector<uint8_t> b((size_t)h[4]);
        ok = ok && get(b.data(), b.size()) && read_dxt(b.data(), b.size(), h[1], h[2], h[3], &o->pictures[h[0]]);
    }
    ok = ok && get(&n, 4);
    for (int i = 0; ok && i < n; i++) { float p[2]; ok = get(p, 8); o->line.push_back({p[0], p[1]}); }
    ok = ok && get(&n, 4);
    for (int i = 0; ok && i < n; i++) {
        int32_t h[7], e[18];
        ok = get(h, 28) && get(e, 72);
        if (!ok) break;
        Real::P p;
        p.number = h[0]; p.culled = h[4] != 0; p.ref = h[5]; p.pic = h[6];
        p.s.f.stride = h[3];
        Element* const all[6] = {&p.s.f.position, &p.s.f.map, &p.s.f.light, &p.s.f.normal, &p.s.f.colour, &p.s.f.shade};
        for (int k = 0; k < 6; k++) *all[k] = {e[3 * k], e[3 * k + 1], e[3 * k + 2]};
        p.s.corners.resize((size_t)h[1] * h[3]);
        std::vector<uint8_t> idx((size_t)h[2] * 2);
        ok = get(p.s.corners.data(), p.s.corners.size()) && get(idx.data(), idx.size());
        for (size_t k = 0; k < idx.size(); k += 2) p.s.index.push_back((uint16_t)(idx[k] << 8 | idx[k + 1]));
        o->parts.push_back(std::move(p));
    }
    fclose(in);
    return ok;
}

// What a graphics card has to look at of these triangles from one spot of the line, looking along it: pixels of a screen of 1920 x 1080, 45 degrees high.
// Holes in the picture count, they are looked at too; what lies behind something else counts as well.
static double pixels(const V3& eye, const V3& ahead, const uint8_t* corners, const Format& f, const std::vector<uint16_t>& index, bool culled)
{
    double sum = 0;
    for (size_t k = 0; k + 2 < index.size(); k += 3) {
        V3 p[3];
        for (int e = 0; e < 3; e++) { float v[4]; read(corners + (size_t)index[k + (size_t)e] * f.stride, f.position, v); p[e] = {v[0], v[1], v[2]}; }
        const V3 mid = (p[0] + p[1] + p[2]) * (1.0f / 3) - eye;
        const float d = length(mid), flat = std::hypot(mid.x, mid.z);
        if (flat < 1 || (mid.x * ahead.x + mid.z * ahead.z) < 0.80f * flat) continue;               // 37 degrees to either side
        const float n = -0.5f * dot(cross(p[1] - p[0], p[2] - p[0]), mid) / d;
        if (culled && n <= 0) continue;
        sum += std::min(2073600.0f, std::fabs(n) * 1303.7f * 1303.7f / (d * d));
    }
    return sum;
}

static int count(const char* name)
{
    Real r;
    if (!load(name, &r)) { printf("%s: can't be read\n", name); return 1; }
    Style st;
    // Spots of the line, one every 25 m, and which way it goes there.
    std::vector<std::pair<V3, V3>> spots;
    for (size_t i = 0; i + 1 < r.line.size(); i++) {
        const V3 a{r.line[i].first, 0, r.line[i].second}, b{r.line[i + 1].first, 0, r.line[i + 1].second};
        if (length(b - a) > 0.01f && (spots.empty() || std::hypot(spots.back().first.x - a.x, spots.back().first.z - a.z) > 25)) spots.push_back({a, (b - a) * (1 / length(b - a))});
    }
    std::vector<double> seen_was(spots.size()), seen(spots.size());
    std::map<int, Known> known;
    int parts = 0, trees = 0, near_ = 0, left = 0, kinds[4] = {0, 0, 0, 0}, tb = 0, ta = 0, looked = 0, most = 0;
    double area[2][2] = {}, slowest = 0, all = 0;
    size_t bytes = 0, changed = 0;
    struct At { float x, z; int tris; };
    std::vector<At> where;
    for (const Real::P& p : r.parts) {
        Part q = p.s.part(r.pictures[p.pic], known[p.pic], p.culled);
        q.ref = p.ref;
        Made m;
        const auto t0 = std::chrono::steady_clock::now();
        const bool any = build(q, [&](const V3& v, float) { const float d = r.from_line(v.x, v.z); return s_detail < 100 ? (d < 20 && p.culled ? 1 : 0) : p.culled ? (d < 20 ? 2 : d < 64 ? 1 : 0) : d < 30 ? 2 : 0; }, st, &m);      // as gt5_roundtrees.cpp has it, there by the road's edge
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        looked++; all += ms; slowest = std::max(slowest, ms); left += m.left;
        if (!any) continue;
        parts++; trees += m.trees; near_ += m.near_; tb += m.triangles_before; ta += m.triangles_after;
        for (int k = 0; k < 4; k++) kinds[k] += m.kinds[k];
        area[p.culled][0] += m.area_before; area[p.culled][1] += m.area_after;
        bytes += m.corners.size() + 2 * m.index.size(); changed += p.s.corners.size() + 2 * p.s.index.size();
        most = std::max(most, (int)(m.corners.size() / (size_t)q.format.stride));
        for (size_t i = 0; i < spots.size(); i++) {
            V3 eye = spots[i].first;
            if (std::hypot(eye.x - 0.5f * (m.lo.x + m.hi.x), eye.z - 0.5f * (m.lo.z + m.hi.z)) > 400) continue;
            eye.y = m.lo.y + 1.1f;
            seen_was[i] += pixels(eye, spots[i].second, q.corners, q.format, q.index, p.culled);
            seen[i] += pixels(eye, spots[i].second, m.corners.data(), q.format, m.index, p.culled);
        }
        where.push_back({0.5f * (m.lo.x + m.hi.x), 0.5f * (m.lo.z + m.hi.z), m.triangles_after - m.triangles_before});
    }
    int worst = 0;
    for (const auto& a : r.line) { int n = 0; for (const At& w : where) if (std::hypot(w.x - a.first, w.z - a.second) < 300) n += w.tris; worst = std::max(worst, n); }
    const char* const file = strrchr(name, '/') ? strrchr(name, '/') + 1 : name;
    printf("%-9s parts %4d of %4d, trees %5d (near %4d, narrow %d, conifer %d, bush %d, broad %d), left %d; triangles %6d -> %6d, most more within 300 m %6d; "
           "to fill, fronts only %.0f -> %.0f, both sides %.0f -> %.0f m2; %.1f MB (was %.1f), most corners a part %d; %.0f ms, slowest part %.1f\n",
           file, parts, looked, trees, near_, kinds[0], kinds[1], kinds[2], kinds[3], left, tb, ta, worst, area[1][0], area[1][1], area[0][0], area[0][1], bytes / 1048576.0, changed / 1048576.0, most, all, slowest);
    double was = 0, now = 0, more = 0; size_t at = 0;
    for (size_t i = 0; i < spots.size(); i++) { was += seen_was[i] / (double)spots.size(); now += seen[i] / (double)spots.size(); if (seen[i] - seen_was[i] > more) { more = seen[i] - seen_was[i]; at = i; } }
    if (!spots.empty()) printf("          from the driver's seat, million pixels of 1920 x 1080: mean %.2f -> %.2f; at the spot with most more %.2f -> %.2f\n", was / 1e6, now / 1e6, seen_was[at] / 1e6, seen[at] / 1e6);
    printf("          stays: too many triangles %d, not upright or too wide %d, the picture more than once %d, not leaves %d, no trunk line %d, wings %d, small %d, leaning %d, "
           "two pictures %d, a hedge's corner %d, only a piece %d\n", g_why[0], g_why[1], g_why[2], g_why[3], g_why[4], g_why[5], g_why[6], g_why[7], g_why[8], g_why[9], g_why[14]);
    if (s_where) for (int k = 4; k < 10; k++) for (int i = 0; i < std::min(6, g_why[k]); i++) printf("          %d: %.2f %.2f %.2f\n", k, g_where[k][i].x, g_where[k][i].y, g_where[k][i].z);
    memset(g_why, 0, sizeof g_why);
    return 0;
}

// ---- drawing ---------------------------------------------------------------------------------------------------------------

struct Canvas {
    int w, h;
    std::vector<float> rgb, depth;
    Canvas(int w_, int h_) : w(w_), h(h_), rgb((size_t)w_ * h_ * 3), depth((size_t)w_ * h_, 1e9f) {}
};
struct Eye { V3 at; float yaw, pitch, focus; };          // focus: pixels a metre at one metre
// One set of triangles into a view of `over` samples a pixel each way: the picture with a cut at half alpha, its smaller sizes made here.
struct Mips {
    std::vector<Picture> all;
    explicit Mips(const Picture& p)
    {
        all.push_back(p);
        while (all.back().w > 4 && all.back().h > 4) {
            const Picture& a = all.back();
            Picture b; b.w = a.w / 2; b.h = a.h / 2; b.px.resize((size_t)b.w * b.h * 4);
            for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) for (int k = 0; k < 4; k++)
                b.px[4 * ((size_t)y * b.w + x) + k] = (uint8_t)((a.px[4 * ((size_t)(2 * y) * a.w + 2 * x) + k] + a.px[4 * ((size_t)(2 * y) * a.w + 2 * x + 1) + k] + a.px[4 * ((size_t)(2 * y + 1) * a.w + 2 * x) + k] + a.px[4 * ((size_t)(2 * y + 1) * a.w + 2 * x + 1) + k] + 2) / 4);
            all.push_back(std::move(b));
        }
    }
};
static void draw(Canvas& c, int x0, int y0, int w, int h, const Eye& eye, const Mips& pic, const uint8_t* corners, const Format& fm, const std::vector<uint16_t>& index, bool culled, int ref, float lod, float sunlight)
{
    const float cy = std::cos(eye.yaw), sy = std::sin(eye.yaw), cp = std::cos(eye.pitch), sp = std::sin(eye.pitch);
    struct P { float x, y, d, u, v, sun, sky; };
    const auto put = [&](int i) {
        const uint8_t* const q = corners + (size_t)i * fm.stride;
        float p[4], m[4], l[4];
        read(q, fm.position, p); read(q, fm.map, m); read(q, fm.light, l);
        const V3 v = V3{p[0], p[1], p[2]} - eye.at;
        const float right = -v.x * sy + v.z * cy, ahead0 = v.x * cy + v.z * sy, ahead = ahead0 * cp + v.y * sp, up = v.y * cp - ahead0 * sp;
        return P{(float)w * 0.5f + eye.focus * right / std::max(ahead, 0.05f), (float)h * 0.5f - eye.focus * up / std::max(ahead, 0.05f), ahead, m[0], m[1], l[0], l[3]};
    };
    for (size_t k = 0; k + 2 < index.size(); k += 3) {
        P p[3] = {put(index[k]), put(index[k + 1]), put(index[k + 2])};
        if (p[0].d < 0.1f || p[1].d < 0.1f || p[2].d < 0.1f) continue;
        const float area = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y);
        if (std::fabs(area) < 1e-6f) continue;
        // Fronts: checked against the triangle's own direction, not against the screen's.
        float a[4], b[4], e[4];
        read(corners + (size_t)index[k] * fm.stride, fm.position, a); read(corners + (size_t)index[k + 1] * fm.stride, fm.position, b); read(corners + (size_t)index[k + 2] * fm.stride, fm.position, e);
        const V3 A{a[0], a[1], a[2]}, n = cross(V3{b[0], b[1], b[2]} - A, V3{e[0], e[1], e[2]} - A);
        if (culled && dot(n, eye.at - A) <= 0) continue;
        const Picture& full = pic.all[0];
        const float texels = std::fabs((p[1].u - p[0].u) * (p[2].v - p[0].v) - (p[2].u - p[0].u) * (p[1].v - p[0].v)) * (float)full.w * (float)full.h / std::fabs(area);
        const int level = std::min((int)pic.all.size() - 1, std::max(0, (int)std::floor(0.5f * std::log2(std::max(texels, 1e-6f)) + lod + 0.5f)));
        const Picture& t = pic.all[(size_t)level];
        const int lx = std::max(0, (int)std::floor(std::min(p[0].x, std::min(p[1].x, p[2].x)))), hx = std::min(w - 1, (int)std::ceil(std::max(p[0].x, std::max(p[1].x, p[2].x))));
        const int ly = std::max(0, (int)std::floor(std::min(p[0].y, std::min(p[1].y, p[2].y)))), hy = std::min(h - 1, (int)std::ceil(std::max(p[0].y, std::max(p[1].y, p[2].y))));
        for (int y = ly; y <= hy; y++)
            for (int x = lx; x <= hx; x++) {
                const float X = (float)x + 0.5f, Y = (float)y + 0.5f;
                float k1 = ((X - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (Y - p[0].y)) / area, k2 = ((p[1].x - p[0].x) * (Y - p[0].y) - (X - p[0].x) * (p[1].y - p[0].y)) / area, k0 = 1 - k1 - k2;
                if (k0 < 0 || k1 < 0 || k2 < 0) continue;
                const float iz = k0 / p[0].d + k1 / p[1].d + k2 / p[2].d, d = 1 / iz;
                const size_t at = (size_t)(y0 + y) * c.w + (size_t)(x0 + x);
                if (d >= c.depth[at]) continue;
                k0 = k0 / p[0].d * d; k1 = k1 / p[1].d * d; k2 = k2 / p[2].d * d;
                const float u = (k0 * p[0].u + k1 * p[1].u + k2 * p[2].u) * (float)t.w - 0.5f, v = (k0 * p[0].v + k1 * p[1].v + k2 * p[2].v) * (float)t.h - 0.5f;
                const float fu = u - std::floor(u), fv = v - std::floor(v);
                float q[4] = {0, 0, 0, 0};
                for (int s = 0; s < 4; s++) {
                    const uint8_t* const e2 = t.at((std::floor(u) + (float)(s & 1) + 0.5f) / (float)t.w, (std::floor(v) + (float)(s >> 1) + 0.5f) / (float)t.h);
                    const float g = (s & 1 ? fu : 1 - fu) * (s >> 1 ? fv : 1 - fv);
                    for (int i = 0; i < 4; i++) q[i] += g * (float)e2[i];
                }
                if (q[3] < (float)ref) continue;
                const float sun = k0 * p[0].sun + k1 * p[1].sun + k2 * p[2].sun, sky = k0 * p[0].sky + k1 * p[1].sky + k2 * p[2].sky;
                const float S = sunlight * sun, light[3] = {1.9f * S + 0.42f * sky, 1.7f * S + 0.50f * sky, 1.35f * S + 0.66f * sky};      // a low sun, a blue sky
                c.depth[at] = d;
                for (int i = 0; i < 3; i++) { const float lin = std::pow(q[i] / 255.0f, 2.2f) * light[i] * 1.5f; c.rgb[3 * at + (size_t)i] = lin / (1 + 0.35f * lin); }
            }
    }
}
static void write_png(const char* name, int w, int h, const std::vector<uint8_t>& rgb)
{
    FILE* const o = fopen(name, "wb");
    if (!o) return;
    static uint32_t table[256];
    for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ c >> 1 : c >> 1; table[i] = c; }
    const auto chunk = [&](const char* tag, const std::vector<uint8_t>& b) {
        std::vector<uint8_t> q(tag, tag + 4);
        q.insert(q.end(), b.begin(), b.end());
        uint32_t c = 0xFFFFFFFFu;
        for (uint8_t v : q) c = table[(c ^ v) & 255] ^ c >> 8;
        c ^= 0xFFFFFFFFu;
        const auto n = [&](uint32_t v) { for (int k = 3; k >= 0; k--) fputc((int)(v >> (8 * k) & 255), o); };
        n((uint32_t)b.size()); fwrite(q.data(), 1, q.size(), o); n(c);
    };
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, o);
    std::vector<uint8_t> head;
    for (uint32_t v : {(uint32_t)w, (uint32_t)h}) for (int k = 3; k >= 0; k--) head.push_back((uint8_t)(v >> (8 * k)));
    for (int v : {8, 2, 0, 0, 0}) head.push_back((uint8_t)v);
    chunk("IHDR", head);
    std::vector<uint8_t> raw, z = {0x78, 1};
    for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb.begin() + (ptrdiff_t)y * w * 3, rgb.begin() + (ptrdiff_t)(y + 1) * w * 3); }
    uint32_t a = 1, b = 0;
    for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (size_t at = 0; at < raw.size(); at += 65535) {
        const size_t n = std::min<size_t>(65535, raw.size() - at);
        z.push_back(at + n == raw.size()); z.push_back((uint8_t)n); z.push_back((uint8_t)(n >> 8)); z.push_back((uint8_t)~n); z.push_back((uint8_t)(~n >> 8));
        z.insert(z.end(), raw.begin() + (ptrdiff_t)at, raw.begin() + (ptrdiff_t)(at + n));
    }
    const uint32_t ad = b << 16 | a;
    for (int k = 3; k >= 0; k--) z.push_back((uint8_t)(ad >> (8 * k)));
    chunk("IDAT", z); chunk("IEND", {});
    fclose(o);
}

// One tree of a real track in three rows: the game's cards, the round tree near the road, the one with few corners. Each view is worked out in the size it has on a screen of 1080 lines, 45
// degrees high, with the picture's smaller sizes as the game would take them, and only then brought to the size of its field: near ones shrunk, far ones as
// blocks. way 0: from the track's line 200, 80, 30 and 10 m before it (or where the line is nearest), as far past it, and 30 m with the light of the sky
// alone. way 1: driving past it, a view every 6 m. kind: only trees of this kind count.
static int picture(const char* file, const char* out, int which, int way, int kind)
{
    Real r;
    if (!load(file, &r)) { printf("%s: can't be read\n", file); return 1; }
    int seen = 0;
    for (const Real::P& p : r.parts) {
        Known known;
        Part q = p.s.part(r.pictures[p.pic], known, p.culled);
        q.ref = p.ref;
        int left = 0;
        std::vector<Tree> trees = find(q, &left);
        for (Tree& t : trees) {
            if (r.from_line(t.foot.x, t.foot.z) > 20 || !take_apart(q, &t)) continue;
            t.kind = kind_of(t);
            if ((kind >= 0 && t.kind != kind) || seen++ != which) continue;
            const Crown c = crown_of(t);
            printf("tree %d in part %d: %.1f m high, wings %zu reaching %.1f m, kind %d (crown from %.2f, widest %.2f, %.2f wide above), %.1f m from the line, picture %d x %d, %s\n", which, p.number, t.height, t.wings.size(),
                   t.reach, t.kind, c.from, c.widest, c.above, r.from_line(t.foot.x, t.foot.z), r.pictures[p.pic].w, r.pictures[p.pic].h, p.culled ? "fronts only" : "both sides");
            Part one = q;
            one.index.clear();
            for (int k : t.tris) for (int e = 0; e < 3; e++) one.index.push_back(q.index[(size_t)k * 3 + e]);
            const int cw = way ? 170 : 210, ch = 270, columns = way ? 10 : 8;
            std::vector<uint8_t> all((size_t)cw * columns * ch * 3 * 3);
            const Mips mips(r.pictures[p.pic]);
            for (int row = 0; row < 3; row++) {
                Made m;
                Style st;
                if (row && !build(one, [&](const V3&, float) { return row == 1 ? 2 : 1; }, st, &m)) continue;
                float least = 0, mean = 0;
                sides(row ? m.corners.data() : one.corners, one.format, row ? m.index : one.index, p.culled, &least, &mean);
                printf("  row %d: seen from 16 sides %.0f m2, from the narrowest %.0f\n", row, mean, least);
                if (row) printf("  row %d: %zu corners, %zu triangles, to fill %.1f -> %.1f m2\n", row, m.corners.size() / (size_t)one.format.stride, m.index.size() / 3, m.area_before, m.area_after);
                for (int col = 0; col < columns; col++) {
                    // Where a car is: on the track's own line, before the tree (negative) and past it.
                    static const float far_[8] = {-200, -80, -30, -10, 10, 30, 80, -30};
                    const V3 spot = r.at_line(t.foot, way ? 0 : far_[col], way ? -27.0f + 6.0f * (float)col : 0);
                    Eye e;
                    e.at = V3{spot.x, t.foot.y + 1.1f, spot.z};
                    const V3 to = t.foot + V3{0, t.height * 0.5f, 0} - e.at;
                    e.yaw = std::atan2(to.z, to.x); e.pitch = std::atan2(to.y, std::hypot(to.x, to.z));
                    const float dist = length(to), screen = 540.0f / std::tan(0.3927f);                     // pixels a metre at one metre
                    const int over = dist < 25 ? 1 : 3;
                    // What the field shows, in the screen's pixels: the tree with a margin, in the field's own proportions.
                    const float high = std::max(1.2f * t.height, 2.3f * t.reach * (float)ch / (float)cw) * screen / dist;
                    const int H = std::max(16, (int)high) * over, Wd = std::max(12, (int)(high * (float)cw / (float)ch)) * over;
                    Canvas big(Wd, H);
                    for (int y = 0; y < H; y++) for (int x = 0; x < Wd; x++) {
                        const float b = (float)y / (float)H, dim = !way && col == 7 ? 0.25f : 1;
                        float* const o = &big.rgb[3 * ((size_t)y * Wd + x)];
                        o[0] = (0.30f + 0.3f * b) * dim; o[1] = (0.42f + 0.25f * b) * dim; o[2] = (0.62f + 0.12f * b) * dim;
                        if (b > 0.93f) { o[0] = 0.10f * dim; o[1] = 0.13f * dim; o[2] = 0.06f * dim; }
                    }
                    e.focus = screen * (float)over;
                    draw(big, 0, 0, Wd, H, e, mips, row ? m.corners.data() : one.corners, one.format, row ? m.index : one.index, p.culled, p.ref, over == 3 ? 1.585f : 0, !way && col == 7 ? 0.0f : 1.0f);
                    // First the screen's pixels, then the field.
                    const int sw = Wd / over, sh = H / over;
                    std::vector<float> px((size_t)sw * sh * 3);
                    for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) for (int k = 0; k < 3; k++)
                        for (int j = 0; j < over * over; j++) px[3 * ((size_t)y * sw + x) + k] += big.rgb[3 * ((size_t)(y * over + j / over) * Wd + (size_t)(x * over + j % over)) + (size_t)k] / (float)(over * over);
                    for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) {
                        const int x0 = x * sw / cw, x1 = std::max(x0 + 1, (x + 1) * sw / cw), yy0 = y * sh / ch, y1 = std::max(yy0 + 1, (y + 1) * sh / ch);
                        float sum[3] = {0, 0, 0};
                        for (int j = yy0; j < y1; j++) for (int i = x0; i < x1; i++) for (int k = 0; k < 3; k++) sum[k] += px[3 * ((size_t)j * sw + i) + (size_t)k];
                        for (int k = 0; k < 3; k++)
                            all[3 * ((size_t)(row * ch + y) * cw * columns + (size_t)(col * cw + x)) + (size_t)k] = (uint8_t)std::lround(255 * std::pow(clamp(sum[k] / (float)((x1 - x0) * (y1 - yy0)), 0, 1), 1 / 2.2f));
                    }
                }
            }
            write_png(out, cw * columns, ch * 3, all);
            return 0;
        }
    }
    printf("only %d such trees near the line\n", seen);
    return 1;
}

int main(int argc, char** argv)
{
    if (argc > 2 && !strcmp(argv[argc - 1], "--where")) { s_where = true; argc--; }
    if (argc > 2 && !strcmp(argv[argc - 1], "--weak")) { s_detail = 50; argc--; }
    if (argc > 3 && !strcmp(argv[1], "--draw")) return picture(argv[2], argv[3], argc > 4 ? atoi(argv[4]) : 0, argc > 5 ? atoi(argv[5]) : 0, argc > 6 ? atoi(argv[6]) : -1);
    if (argc > 2 && !strcmp(argv[1], "--count")) { int bad = 0; for (int i = 2; i < argc; i++) bad |= count(argv[i]); return bad; }
    if (argc > 2 && !strcmp(argv[1], "--file")) { int bad = 0; for (int i = 2; i < argc; i++) bad |= whole(argv[i]); return bad; }
    formats();
    shapes();
    hook();
    printf("%d of %d checks passed\n", s_all - s_bad, s_all);
    return s_bad != 0;
}
