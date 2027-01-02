// test_wet.cpp: "Puddles and wet roads" (src/gt5_wet_rule.h, src/gt5_wet.cpp) without the game: a made-up track of triangles as they
// lie in the game's memory, wheels rolling round it, and the water of a race from the first drop to a dry road. Then the hooks with
// all of it in a made-up memory, and what they tell the renderer.
//
// Build: clang++ -std=c++20 -I../src -I<runtime>/runtime/ppu -I<runtime>/include -I<runtime>/libs/video test_wet.cpp -lpthread
#include <cstdio>
#include <cstdlib>
#include <string>

#include "../src/gt5_wet.cpp"

// What the rest of the port and the renderer would be.
unsigned char* vm_base;
static int s_setting = 1, s_notes;
static std::mutex s_told_mx;
static rsx_wet_now s_told;
static std::vector<u8> s_map;
extern "C" void ps3_on_loaded(void (*fn)(void)) { fn(); }
extern "C" int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
extern "C" int gt5_setting_bool(const char*, int) { return s_setting; }
extern "C" void gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*) {}
extern "C" void rsx_wet_set(const rsx_wet_now* n) { std::lock_guard<std::mutex> lk(s_told_mx); s_told = *n; s_notes++; }
extern "C" void rsx_wet_map(const u8* m) { std::lock_guard<std::mutex> lk(s_told_mx); s_map.assign(m, m + (size_t)RSX_WET_SIDE * RSX_WET_SIDE * 4u); }
extern "C" void rsx_wet_noise(u8* m) { for (size_t i = 3; i < (size_t)RSX_WET_SIDE * RSX_WET_SIDE * 4u; i += 4) m[i] = 7; }

static int s_bad, s_all;
static void check(const char* what, bool ok, const std::string& got = "")
{
    s_all++;
    if (ok) return;
    s_bad++;
    printf("FAIL %s %s\n", what, got.c_str());
}
static std::string f(double a, double b = 0, double c = 0) { char t[96]; snprintf(t, sizeof t, "(%.4g %.4g %.4g)", a, b, c); return t; }

static void w32(std::vector<uint8_t>& o, uint32_t v) { for (int i = 3; i >= 0; i--) o.push_back((uint8_t)(v >> (8 * i))); }
static void wf(std::vector<uint8_t>& o, float v) { uint32_t u; memcpy(&u, &v, 4); w32(o, u); }

// A straight road along z, 14 m wide, falling 2 % to both sides and 4 % along it from z = 300 on; grass beside it rises like a bank, so
// the gutters are low. At z = 100 the road has a dip of 6 cm, 12 m long. Points 2 m apart.
static float height(float x, float z)
{
    float h = -0.02f * std::fabs(x);
    if (std::fabs(x) > 7.0f) h = -0.14f + 0.10f * (std::fabs(x) - 7.0f);
    if (std::fabs(z - 100.0f) < 6.0f && std::fabs(x) < 7.0f) h -= 0.06f * std::cos((z - 100.0f) / 6.0f * 1.5708f);
    if (z > 300.0f) h -= 0.04f * (z - 300.0f);
    return h;
}
struct Made { std::vector<uint8_t> pt, tr; size_t npt = 0, ntr = 0; uint32_t kind[256]; };
static Made road()
{
    Made m;
    const int nx = 21, nz = 300;                                  // x -20..20, z -100..498
    for (int k = 0; k < nz; k++) for (int i = 0; i < nx; i++) {
        const float x = -20.0f + 2.0f * (float)i, z = -100.0f + 2.0f * (float)k;
        wf(m.pt, x); wf(m.pt, height(x, z)); wf(m.pt, z);
        m.npt++;
    }
    const auto tri = [&](uint32_t a, uint32_t b, uint32_t c, uint32_t s) { w32(m.tr, a << 8 | s); w32(m.tr, b << 8 | 0x5A); w32(m.tr, c << 8 | 0x3C); w32(m.tr, 0xFFFFFFFFu); m.ntr++; };
    for (int k = 0; k + 1 < nz; k++) for (int i = 0; i + 1 < nx; i++) {
        const uint32_t a = (uint32_t)(k * nx + i), s = i >= 6 && i < 14 ? 0u : 1u;       // surface 0: x -8..8
        tri(a, a + 1, a + nx, s);
        tri(a + 1, a + nx + 1, a + nx, s);
    }
    for (uint32_t& k : m.kind) k = 0xFFFFFFFFu;
    m.kind[0] = 0;                                                // tarmac
    m.kind[1] = 2;                                                // green
    return m;
}

static void ground()
{
    Made m = road();
    std::vector<Point> p;
    std::vector<Tri> t;
    check("the mesh is read", mesh_of(m.pt.data(), m.npt, m.tr.data(), m.ntr, m.kind, &p, &t) && t.size() == m.ntr, f((double)t.size(), (double)m.ntr));
    Ground g;
    g.take(std::move(p), std::move(t));
    const auto low = [&](int x, int z) { return (int)g.tile(tile_at((float)x), tile_at((float)z)).low[wrap(z, kTile) * kTile + wrap(x, kTile)]; };
    const auto hard = [&](int x, int z) { return (int)g.tile(tile_at((float)x), tile_at((float)z)).hard[wrap(z, kTile) * kTile + wrap(x, kTile)]; };
    check("tarmac is hard, grass is not, nothing is not known", hard(0, 50) == kHard && hard(12, 50) == kSoft && hard(-12, 50) == kSoft && hard(40, 50) == kUnknown, f(hard(0, 50), hard(12, 50), hard(40, 50)));
    check("the dip is lower than the road round it", low(3, 100) > low(3, 60) + 45, f(low(3, 100), low(3, 60)));
    check("the gutter is lower than the crown", low(6, 60) > low(0, 60) + 40 && low(-7, 60) > low(0, 60) + 40, f(low(6, 60), low(0, 60), low(-7, 60)));
    check("nothing stands on a slope", low(3, 400) < low(3, 60), f(low(3, 400), low(3, 60)));
    size_t deep = 0, all = 0;
    for (int z = -80; z < 480; z++) for (int x = -8; x < 8; x++) { all++; deep += low(x, z) > 178; }
    check("a part of the road can carry puddles, not most of it", deep * 100 > all * 4 && deep * 100 < all * 40, f(100.0 * (double)deep / (double)all));
    // a tile's edge isn't seen
    int jump = 0;
    for (int z = 0; z < 60; z++) jump = std::max(jump, std::abs(low(-1, z) - low(0, z)));
    for (int x = -7; x < 7; x++) jump = std::max(jump, std::abs(low(x, 63) - low(x, 64)));
    check("tiles meet", jump < 40, f(jump));

    // What isn't a mesh is turned away.
    Made bad = road();
    for (size_t i = 0; i < bad.tr.size(); i += 16) if (i / 16 % 3 == 0) bad.tr[i] = 0x7F;
    check("points that aren't there", !mesh_of(bad.pt.data(), bad.npt, bad.tr.data(), bad.ntr, bad.kind, &p, &t));
    bad = road();
    for (size_t i = 0; i < bad.pt.size(); i += 24) bad.pt[i] = 0x7F, bad.pt[i + 1] = 0xFF;
    check("places that can't be", !mesh_of(bad.pt.data(), bad.npt, bad.tr.data(), bad.ntr, bad.kind, &p, &t));
    check("nothing at all", !mesh_of(nullptr, 0, nullptr, 0, m.kind, &p, &t));
    Ground none;
    check("no ground: chance alone", none.tile(0, 0).low[0] == 96 && none.tile(0, 0).hard[0] == kUnknown && !none.known());

    // The map wraps, and every square comes from its place.
    std::vector<uint8_t> map((size_t)kSide * kSide * 4u, 7);
    Line l;
    for (int pass = 0; pass < 30; pass++) for (float z = -90.0f; z < 480.0f; z += 0.4f) l.wheel(2.0f, z, 100.0 + pass * 80.0 + z * 0.02);
    for (const float eye : { 0.0f, 130.0f, -300.0f }) {
        const int mz = middle_for(eye);
        check("the middle is near the camera, on a tile's edge", mz % kTile == 0 && std::fabs((float)mz - eye) <= 32.0f, f(mz, eye));
        fill_map(map.data(), 0, mz, &g, l);
        bool ok = true, noise = true;
        for (int z = mz - 256; z < mz + 256 && ok; z += 3) for (int x = -30; x < 30; x++) {
            const uint8_t* s = &map[((size_t)wrap(z, kSide) * kSide + (size_t)wrap(x, kSide)) * 4u];
            if (s[0] != low(x, z) || s[2] != hard(x, z)) { ok = false; break; }
            noise = noise && s[3] == 7;
        }
        check("every square from its place", ok, f(mz));
        check("the noise stays", noise);
    }
    fill_map(map.data(), 0, 0, &g, l);
    const auto line = [&](int x, int z) { return (int)map[((size_t)wrap(z, kSide) * kSide + (size_t)wrap(x, kSide)) * 4u + 1u]; };
    check("where the wheels rolled", line(2, 50) > 150 && line(1, 50) > 150 && line(-3, 50) == 0 && line(6, 50) == 0, f(line(2, 50), line(1, 50), line(6, 50)));
}

static void wheels()
{
    // A field of 16 cars, 4 wheels, 60 steps a second at 60 m/s: a clear line within two laps. A car alone needs about ten.
    const auto laps = [](int cars, int n) {
        Line l;
        for (int lap = 0; lap < n; lap++) for (int c = 0; c < cars; c++) for (int w = 0; w < 2; w++) for (float z = 0.0f; z < 60.0f; z += 1.0f)
            l.wheel(10.3f, z + 0.13f * (float)(c + lap), lap * 90.0 + c * 1.5 + (z + 2.7f * (float)w) / 60.0);
        const uint8_t* t = l.tile(0, 0);
        int s = 0;
        for (int z = 10; z < 50; z++) s += t[z * kTile + 10] + t[z * kTile + 9];
        return s / 40;
    };
    check("sixteen cars, two laps", laps(16, 2) > 180, f(laps(16, 2)));
    check("a car alone, one lap", laps(1, 1) < 60, f(laps(1, 1)));
    check("a car alone, fifteen laps", laps(1, 15) > 180, f(laps(1, 15)));
    Line l;
    for (int i = 0; i < 6000; i++) l.wheel(5.0f, 5.0f, 10.0 + i / 60.0);
    int most = 0;
    for (int i = 0; i < kTile * kTile; i++) most = std::max(most, (int)l.tile(0, 0)[i]);
    check("a car that stands dries nothing", most <= 14, f(most));
    check("nonsense is left out", !l.wheel(NAN, 0, 1) && !l.wheel(1e9f, 0, 1));
    l.wheel(-0.2f, -70.0f, 500.0);
    check("west and north of nothing", l.tile(-1, -2) != nullptr);
    l.clear();
    check("a new race: no line", l.tile(0, 0) == nullptr && l.rolled() == 0);
}

static void water()
{
    // From dry, rain 8 of 12, as the game counts it: 5/8 hour to the full.
    Water w;
    Weather g;
    g.clouds = 0.3f;
    check("a dry race: nothing", w.step(g, 1 / 60.0f, false) && !w.wet && w.cover == 0.0f && w.off == 0.0f);
    float before = 0;
    bool grows = true;
    double at_half = 0, pool_half = 0;
    for (int i = 0; i < 60 * 900; i++) {
        g.rain = 8.0f; g.clouds = 0.9f;
        g.off = std::min(1.0f, g.off + g.rain / 18000.0f / 60.0f);
        g.line = g.off * 0.6f;
        check("no new race from one step to the next", !w.step(g, 1 / 60.0f, true));
        grows = grows && w.off >= before && w.pool <= 1.0f && w.cover <= 1.0f;
        before = w.off;
        if (!at_half && w.off > 0.5f) at_half = i / 60.0;
        if (!pool_half && w.pool > 0.5f) pool_half = i / 60.0;
        if (i == 60 * 30) check("half a minute of rain: a grey sky", w.cover > 0.85f, f(w.cover));
    }
    check("it only gets wetter", grows);
    check("the road is half wet after a few minutes", at_half > 60 && at_half < 420, f(at_half));
    check("puddles come after the road is wet", pool_half > at_half && pool_half < 700, f(at_half, pool_half));
    check("the line stays drier", w.line < w.off, f(w.line, w.off));
    check("rings while it rains", w.time > 100.0f && w.rain > 0.5f, f(w.time, w.rain));
    // It stops; the line dries first, the puddles last.
    g.rain = 0.0f; g.clouds = 0.2f;
    double line_dry = 0, road_dry = 0, pool_dry = 0, sky = 0;
    for (int i = 0; i < 60 * 4000; i++) {
        g.off = std::max(0.0f, g.off - 1.0f / 900.0f / 60.0f);
        g.line = std::max(0.0f, g.line - 2.5f / 900.0f / 60.0f);
        w.step(g, 1 / 60.0f, false);
        const double s = i / 60.0;
        if (!line_dry && w.line < 0.05f) line_dry = s;
        if (!road_dry && w.off < 0.05f) road_dry = s;
        if (!pool_dry && w.pool <= 0.02f) pool_dry = s;
        if (!sky && w.cover < 0.05f) sky = s;
    }
    check("the line, the road, the puddles", line_dry > 0 && line_dry < road_dry && road_dry < pool_dry, f(line_dry, road_dry, pool_dry));
    check("the clouds go", sky > 5 && sky < 120, f(sky));
    check("dry again: nothing is left", !w.wet && w.cover == 0.0f, f(w.pool, w.cover));
    // A race that starts wet is wet at once; so does a restart.
    g = Weather();
    g.off = g.line = 1.0f; g.rain = 6.0f; g.clouds = 0.9f;
    check("a race in the rain", w.step(g, 1 / 60.0f, true) && w.off > 0.99f && w.pool > 0.95f && w.cover > 0.95f, f(w.off, w.pool, w.cover));
    // Snow makes no rings.
    Water s;
    g.snow = 1.0f;
    s.step(g, 1 / 60.0f, false);
    check("snow is no rain", s.rain == 0.0f);
    // A pause (no steps) and a step that can't be.
    const float t = w.time;
    g.snow = 0.0f;
    w.step(g, 1e9f, true);
    check("a step that can't be", w.time == t);
    // Drizzle fills the puddles half at most.
    Water d;
    g = Weather();
    d.step(g, 0.02f, true);
    for (int i = 0; i < 60 * 5000; i++) { g.rain = 1.0f; g.off = std::min(0.4f, g.off + 1e-6f); d.step(g, 1 / 60.0f, true); }
    check("drizzle", d.pool > 0.2f && d.pool < 0.5f, f(d.pool));
}

// ---- the hooks ---------------------------------------------------------------------------------------------------------------------

static void p32(uint32_t a, uint32_t v) { for (int i = 0; i < 4; i++) vm_base[a + (uint32_t)i] = (uint8_t)(v >> (24 - 8 * i)); }
static void pf(uint32_t a, float v) { uint32_t u; memcpy(&u, &v, 4); p32(a, u); }

static const uint32_t kWater = 0x20000, kLive = 0x21000, kReplay = 0x22000, kSearch = 0x24000, kAt = 0x25000, kParam = 0x26000;
static void step(uint32_t weather, float line, float off, float rain, float clouds)
{
    static ppu_context c;
    pf(0x20104, line); pf(0x2010C, off);
    const uint32_t n = weather == kLive ? kLive + 0x1EC : 0x23000 + 0x30;
    pf(n + 8, rain); pf(n + 12, 0.0f); pf(n + 28, clouds);
    c.fpr[1] = 1.0 / 60.0;
    c.gpr[3] = kWater; c.gpr[4] = weather;
    gt5_pre_road_water(&c);
    gt5_hook_road_water(&c, kWater, weather, 0, 0);
}
static bool until(bool (*ok)()) { for (int i = 0; i < 400; i++) { if (ok()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(10)); } return false; }
static int course(float* cover) { std::this_thread::sleep_for(std::chrono::milliseconds(4)); return gt5_wet_course(kParam, 0x16C4, cover); }

static void hooks()
{
    vm_base = (unsigned char*)calloc(1, 8u << 20);
    p32(kWater, 0x20100);
    for (int i = 0; i < 2; i++) {                                 // the two kinds of weather: vtable, descriptor, first words of the method
        const uint32_t w = i ? kReplay : kLive;
        p32(w, w + 0x800); p32(w + 0x81C, w + 0x900); p32(w + 0x900, w + 0xA00);
        p32(w + 0xA00, i ? 0x81030004u : 0x800301ECu);            // lwz r8,4(r3) or lwz r0,0x1EC(r3)
        if (i) { p32(w + 0xA04, 0x90040000u); p32(w + 0xA08, 0x80080030u); p32(w + 4, 0x23000); }
    }
    check("where a race's weather is", weather_numbers(kLive) == kLive + 0x1EC);
    check("where a replay's weather is", weather_numbers(kReplay) == 0x23030);
    check("no weather at all", weather_numbers(0) == 0 && weather_numbers(0x30000) == 0);
    const Made m = road();
    p32(kSearch + 4, 0x24100); p32(0x24100, 0x24200); p32(0x24104, 0x24400); p32(0x24404, 0x30000);
    p32(0x24200 + 0x14, 598); p32(0x24200 + 0x7C, (uint32_t)m.npt); p32(0x24200 + 0x80, 0x100000); p32(0x24200 + 0x84, (uint32_t)m.ntr); p32(0x24200 + 0x88, 0x200000);
    memcpy(vm_base + 0x100000, m.pt.data(), m.pt.size());
    memcpy(vm_base + 0x200000, m.tr.data(), m.tr.size());
    p32(0x30000 + 0x44, 0); p32(0x30000 + 144 + 0x44, 2);
    float cover = 9;
    // A dry race.
    gt5_wet_race(0, -1.0f);
    for (int i = 0; i < 10; i++) step(kLive, 0, 0, 0, 0.4f);
    check("a dry race asks for nothing", !gt5_wet_wanted() && !gt5_wet_frame() && course(&cover) == 0 && cover == 0.0f && s_notes == 0);
    // A race that may see rain: the renderer knows before the first step.
    gt5_wet_race(1, -1.0f);
    check("a race that may see rain", gt5_wet_wanted() && gt5_wet_frame() == 1 && gt5_wet_frame() == 0 && course(&cover) == 1);
    { std::lock_guard<std::mutex> lk(s_told_mx); check("dry so far", s_told.line == 0.0f && s_told.off == 0.0f && s_told.pool == 0.0f && s_told.at[0] > 1e6f); }
    // Rain, a car on the road.
    gt5_wet_camera(0.0f, 100.0f);
    step(kLive, 0.1f, 0.6f, 6.0f, 0.9f);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));  // the line begins anew
    // Car after car, until the line shows: on a slow PC the first ones pass before the track's ground is taken in, which begins it anew.
    const auto shows = [] { std::lock_guard<std::mutex> lk(s_told_mx); return !s_map.empty() && s_map[((size_t)100 * RSX_WET_SIDE + RSX_WET_SIDE - 2) * 4 + 1] > 35; };
    for (int k = 0; k < 3 || (k < 20 && !shows()); k++) for (int z = 60; z < 140; z++) {
        pf(kAt, -1.5f); pf(kAt + 4, 0.0f); pf(kAt + 8, (float)z);
        gt5_hook_ground_search(nullptr, kSearch, kAt, 0, 0);
        if (z % 8 == 0) step(kLive, 0.1f, 0.6f, 6.0f, 0.9f);
        if (z == 139) std::this_thread::sleep_for(std::chrono::milliseconds(420));      // the next car
    }
    check("the map comes", until(shows));
    {
        std::lock_guard<std::mutex> lk(s_told_mx);
        const auto at = [](int x, int z, int c) { return s_map.empty() ? -1 : (int)s_map[((size_t)wrap(z, kSide) * kSide + (size_t)wrap(x, kSide)) * 4u + (size_t)c]; };
        check("hard road, soft grass, the dip low, the line dry, noise", at(-2, 60, 2) == 255 && at(-15, 60, 2) == 0 && at(3, 100, 0) > at(3, 60, 0) + 40 && at(4, 100, 1) == 0 && at(3, 100, 3) == 7,
              f(at(-2, 60, 2), at(-15, 60, 2), at(3, 100, 0) - at(3, 60, 0)));
    }
    check("clouds and water", course(&cover) == 1 && cover > 0.9f && s_told.line > 0.3f && s_told.off > 0.9f && s_told.at[0] == 0.0f && s_told.at[1] == 128.0f, f(cover, s_told.line, s_told.at[1]));
    // The other player's camera far away doesn't take the map.
    gt5_wet_camera(0.0f, 100.0f);
    gt5_wet_camera(900.0f, 900.0f);
    { std::lock_guard<std::mutex> lk(s_eye_mx); check("two cameras, one map", s_eye[0] == 0.0f && s_eye[1] == 100.0f); }
    // A track with a wet look of its own.
    vm_base[kParam + 0x48] = 1;
    check("a wet track of the game's own", course(&cover) == 0 && cover == 0.0f && s_told.off < 0.0f);
    vm_base[kParam + 0x48] = 0;
    for (int i = 0; i < 10; i++) step(kLive, 0.1f, 0.6f, 6.0f, 0.9f);
    check("ours again", course(&cover) == 1 && s_told.off > 0.9f);
    // The setting off while driving, and on again.
    s_setting = 0; setting(nullptr, nullptr, nullptr, nullptr);
    check("switched off", course(&cover) == 0 && cover == 0.0f && s_told.off < 0.0f && !gt5_wet_wanted());
    s_setting = 1; setting(nullptr, nullptr, nullptr, nullptr);
    check("switched on", course(&cover) == 1 && s_told.off > 0.9f);
    // A replay of it: another water, its weather recorded.
    p32(kWater, 0x20200);
    std::this_thread::sleep_for(std::chrono::milliseconds(350));
    pf(0x20204, 0.0f); pf(0x2020C, 0.05f); pf(0x23030 + 8, 3.0f); pf(0x23030 + 28, 0.8f);
    { static ppu_context c; c.fpr[1] = 1.0 / 60.0; gt5_pre_road_water(&c); gt5_hook_road_water(&c, kWater, kReplay, 0, 0); }
    check("a replay begins anew", course(&cover) == 1 && s_told.pool < 0.4f && s_told.rain > 0.3f, f(s_told.pool, s_told.rain));
    // Then a replay of a dry race: the race before, in which it might have rained, says nothing about its sky.
    p32(kWater, 0x20300);
    std::this_thread::sleep_for(std::chrono::milliseconds(350));
    pf(0x20304, 0.0f); pf(0x2030C, 0.0f); pf(0x23030 + 8, 0.0f); pf(0x23030 + 28, 0.8f);
    { static ppu_context c; c.fpr[1] = 1.0 / 60.0; for (int i = 0; i < 3; i++) { gt5_pre_road_water(&c); gt5_hook_road_water(&c, kWater, kReplay, 0, 0); } }
    check("a dry replay after a race with rain", course(&cover) == 0 && cover == 0.0f && s_told.off < 0.0f && !gt5_wet_wanted(), f(cover, s_told.off));
    // The next race is dry: nothing stays.
    gt5_wet_race(0, -1.0f);
    p32(kWater, 0x20100);
    for (int i = 0; i < 10; i++) step(kLive, 0, 0, 0, 0.4f);
    check("dry again", course(&cover) == 0 && s_told.off < 0.0f && !gt5_wet_wanted());
    // "Rain: never" on a track whose race the game built with a wet road: empty at its first step, left alone after it.
    gt5_wet_race(0, 0.0f);
    step(kLive, 0.9f, 0.9f, 0, 0.1f);
    check("never rain: no water at the start", rdf(0x20104) == 0.0f && rdf(0x2010C) == 0.0f && !gt5_wet_wanted());
    for (int i = 0; i < 5; i++) step(kLive, 0.01f * (float)i, 0.01f * (float)i, 0, 0.1f);
    check("left alone after it", rdf(0x20104) > 0.039f && rdf(0x2010C) > 0.039f);
    step(kLive, 0.9f, 0.9f, 0, 0.1f);
    check("the race starts, or starts anew: empty again", rdf(0x20104) == 0.0f && rdf(0x2010C) == 0.0f);
    gt5_wet_race(0, -1.0f);
    step(kLive, 0.25f, 0.5f, 0, 0.1f);
    check("another race: the game's own", rdf(0x20104) == 0.25f && rdf(0x2010C) == 0.5f);
    // A race that starts on a wet road without a word before.
    step(kLive, 0.5f, 0.5f, 0.0f, 0.4f);
    check("a wet road finds itself", gt5_wet_wanted() && course(&cover) == 1 && s_told.off > 0.9f);
    // Numbers that can't be.
    step(kLive, NAN, 1e30f, -5.0f, NAN);
    check("numbers that can't be", course(&cover) == 1 && s_told.off <= 1.0f && s_told.line == 0.0f);
    // A ground that isn't one: said once, and the game goes on.
    p32(0x24200 + 0x84, 0xFFFFFFFFu);
    gt5_hook_ground_search(nullptr, kSearch, kAt, 0, 0);
    gt5_hook_ground_search(nullptr, 0, 0, 0, 0);
    gt5_hook_ground_search(nullptr, 0x40000, kAt, 0, 0);
}

int main()
{
    ground();
    wheels();
    water();
    hooks();
    printf("%s: %d checks, %d wrong\n", s_bad ? "FAILED" : "ok", s_all, s_bad);
    return s_bad != 0;
}
