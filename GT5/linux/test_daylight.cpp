// "Time of day" (src/gt5_daylight_rule.h): the setting, the numbers changed where the game keeps them, the road learnt from a car, its lamps.
// Then the call before each view of the track (src/gt5_daylight.cpp) with the wet road beside it.
// Build: clang++ -std=c++20 -I../src -I<runtime>/runtime/ppu -I<runtime>/include -I<runtime>/libs/video test_daylight.cpp -lpthread; exit 0 = all right.
#include "gt5_daylight.cpp"

#include <cstdio>
#include <map>
#include <set>

using namespace gt5day;

static int bad, done;
#define CHECK(c, ...) do { done++; if (!(c)) { bad++; printf("WRONG (line %d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void setting()
{
    CHECK(choice("").hour < 0 && choice(nullptr).hour < 0 && choice("0x").hour < 0 && choice("24").hour < 0 && choice("nonsense").hour < 0, "a value that says nothing switched it on");
    CHECK(choice("night").hour > 20 && !choice("night").passes, "night");
    CHECK(choice("pass").passes && choice("pass").hour > 0, "the day goes by");
    CHECK(choice("18.5").hour == 18.5f && choice("0").hour == 0.0f, "an hour as a number");
    for (const char* v : { "dawn", "morning", "noon", "evening", "dusk", "night", "pass" }) CHECK(choice(v).hour >= 0, "%s", v);
}

static void keep()
{
    std::map<uint32_t, uint32_t> m;
    int writes = 0;
    const auto rd = [&](uint32_t a) { return m[a]; };
    const auto wr = [&](uint32_t a, uint32_t v) { m[a] = v; writes++; };
    Keep<4> k;
    m[100] = bits(0.7f);
    for (int i = 0; i < 1000; i++) CHECK(!k.scale(0, 100, 0.25f, rd, wr), "the game hadn't written");
    CHECK(f32(m[100]) == 0.7f * 0.25f && writes == 1, "a thousand pictures at one hour: %g, %d writes", f32(m[100]), writes);
    CHECK(k.own(0, 100, rd, wr) == 0.7f, "the game's number is lost");
    k.scale(0, 100, 0.5f, rd, wr);
    CHECK(f32(m[100]) == 0.35f, "another hour goes by the game's number, not ours");
    m[100] = bits(2.0f);                                       // the weather
    CHECK(k.scale(0, 100, 0.5f, rd, wr) && f32(m[100]) == 1.0f && k.own(0, 100, rd, wr) == 2.0f, "what the game writes counts from then on");
    k.scale(0, 100, 1.0f, rd, wr);
    CHECK(m[100] == bits(2.0f), "off: the game's number to the bit");
    m[100] = bits(3.0f);
    k.scale(0, 100, 1.0f, rd, wr);
    CHECK(m[100] == bits(3.0f), "off, and the game's next number stays");
    k.scale(0, 100, 0.5f, rd, wr);
    k.forget();                                                // another track at the same place
    m[100] = bits(9.0f);
    k.scale(0, 100, 1.0f, rd, wr);
    CHECK(m[100] == bits(9.0f), "a new track got an old one's number");
    for (uint32_t v : { 0x7FC00000u, 0x7F800000u, 0x00000000u, 0x80000000u }) { m[200] = v; k.scale(1, 200, 0.5f, rd, wr); CHECK(m[200] == v, "%08X was changed", v); k.forget(); }
    m[300] = bits(1.0f); k.scale(2, 300, 0.5f, rd, wr); m[400] = bits(4.0f); k.scale(2, 400, 0.5f, rd, wr);
    CHECK(f32(m[400]) == 2.0f && f32(m[300]) == 0.5f, "a number at another address");
}

static Vec track(float s, float* length_out = nullptr)         // a bent ring with a hill, about 3 km
{
    const float len = 3000.0f, a = s / len * 6.2831853f;
    if (length_out) *length_out = len;
    const float r = 440.0f + 90.0f * std::sin(3 * a);
    return { r * std::cos(a), 12.0f * std::sin(a), r * std::sin(a) };
}

static void road()
{
    Trail t;
    bool closed = false;
    float s = 0;
    for (; s < 9000.0f && !closed; s += 0.9f) {                // 54 m/s, a hand's width off the line now and then
        Vec p = track(s);
        p.x += 0.6f * std::sin(s * 0.02f);
        closed = t.add(p);
    }
    CHECK(closed && s < 3400.0f, "the lap closes after %.0f m", s);
    const std::vector<Vec> r(t.at.begin() + (ptrdiff_t)t.from(), t.at.end() - 1);
    const std::vector<Lamp> l = lamps_along(r, true);
    CHECK(l.size() > 70 && l.size() < 130, "%zu lamps", l.size());
    float near_most = 0, near_least = 1e9f;
    for (const Lamp& x : l) {
        float b = 1e9f;
        for (float u = 0; u < 3000.0f; u += 1.0f) { const Vec e = track(u) - x.at; b = std::min(b, std::sqrt(e.x * e.x + e.z * e.z)); }
        near_most = std::max(near_most, b); near_least = std::min(near_least, b);
        CHECK(x.at.y > -4.0f && x.at.y < 22.0f, "a lamp at height %.1f", x.at.y);
    }
    CHECK(near_most < 10.5f && near_least > 6.0f, "lamps stand %.1f to %.1f m from the line", near_least, near_most);
    // driven past: at most ten at once, none comes or goes with light on it
    std::map<int, float> was;
    float jump = 0;
    int most = 0;
    for (float u = 0; u < 3000.0f; u += 1.0f) {
        Near n[16];
        const int k = lamps_near(l, track(u), 10, n);
        most = std::max(most, k);
        std::map<int, float> now;
        for (int i = 0; i < k; i++) now[n[i].lamp] = n[i].light;
        if (u > 0) {
            for (auto& [i, v] : now) jump = std::max(jump, std::fabs(v - (was.count(i) ? was[i] : 0.0f)));
            for (auto& [i, v] : was) if (!now.count(i)) jump = std::max(jump, v);
        }
        was = now;
    }
    CHECK(most >= 8 && most <= 10, "%d lamps at once", most);
    CHECK(jump < 0.15f, "a lamp's light jumps by %.2f within a metre", jump);
    // put elsewhere (the start of the next race): begun anew, not a road across the hills
    t.clear();
    for (float u = 0; u < 900.0f; u += 1.0f) t.add(track(u));
    t.add({ 5000, 0, 5000 });
    CHECK(t.at.size() == 1, "a jump went into the road");
    // standing still, a spin on the spot
    t.clear();
    bool c = false;
    for (int i = 0; i < 100000; i++) c = c || t.add({ std::sin((float)i) * 4.0f, 0, std::cos((float)i) * 4.0f });
    CHECK(!c && t.at.size() < 8001, "doughnuts are no lap");
    CHECK(lamps_along({}, true).empty() && lamps_near({}, {}, 10, nullptr) == 0, "nothing known");
}

// ---- the track's settings in a made-up memory: "Time of day" and "Puddles and wet roads" with each other ----------------------------
static int s_wet_on, s_wet_asked, s_told;
static float s_wet_cover, s_told_hour_, s_told_clouds;
static const char* s_hour = "";
unsigned char* vm_base;
PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
extern "C" const gt5_func_entry function_table[] = { { 0, nullptr, nullptr } };
extern "C" const uint64_t function_table_count = 0;
extern "C" void ps3_on_loaded(void (*fn)(void)) { fn(); }
extern "C" int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
extern "C" void ppu_register_function(uint64_t, void (*)(ppu_context*)) {}
extern "C" uint64_t ppu_guest_call(uint32_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) { return 0; }
extern "C" size_t gt5_setting_str(const char*, char* b, size_t n) { return (size_t)snprintf(b, n, "%s", s_hour); }
extern "C" void gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*) {}
extern "C" void gt5_telemetry_refresh_wants(void) {}
extern "C" unsigned gt5_race_course(void) { return 0; }
extern "C" int gt5_radar_world(Gt5RadarWorld*) { return 0; }
extern "C" int gt5_car_state_fresh(void) { return 0; }
extern "C" int gt5_wet_course(uint32_t, uint32_t, float* cover) { s_wet_asked++; *cover = s_wet_on ? s_wet_cover : 0.0f; return s_wet_on; }
extern "C" int gt5_wet_wanted(void) { return s_wet_on; }
extern "C" int gt5_wet_frame(void) { return 0; }
extern "C" void gt5_wet_camera(float, float) {}
extern "C" int rsx_card_known(char*, size_t, unsigned*, int*) { return 0; }
extern "C" void rsx_dl_set_hour(float hour, const float*, const float*, const float*, float, float cover) { s_told++; s_told_hour_ = hour; s_told_clouds = cover; }
extern "C" void rsx_dl_set_lamps(const rsx_dl_lamp*, u32) {}

static void track()
{
    const uint32_t param = 0x20000, lod = 0x16C4, sun = param + kSunCol, sky = param + kSkyCol;
    std::vector<unsigned char> memory(1u << 20);
    vm_base = memory.data();
    for (uint32_t k = 0; k < 3; k++) { wrf(param + kSunAt + 4 * k, k == 1 ? 0.8f : 0.4f); wrf(sun + 4 * k, 1.5f); wrf(sky + 4 * k, 0.5f); }
    const std::vector<unsigned char> own = memory;
    for (int i = 0; i < 5; i++) gt5_daylight_course(param, lod);
    CHECK(!s_wet_asked && !s_told && memory == own, "nothing is on, and something was done");
    // Rain with the track's own light: the wet road is asked at every view, and the sky follows its clouds.
    s_wet_on = 1; s_wet_cover = 0.0f;
    for (int i = 0; i < 3; i++) gt5_daylight_course(param, lod);
    CHECK(s_wet_asked == 3, "the time of day is off: the wet road was asked %d times of 3", s_wet_asked);
    CHECK(memory == own && s_told == 1 && s_told_hour_ < 0.0f, "no clouds yet: the light stays the track's (told %d times)", s_told);
    s_wet_cover = 1.0f;
    gt5_daylight_course(param, lod);
    CHECK(rdf(sun) < 0.7f && s_told_clouds == 1.0f && s_told_hour_ < 0.0f, "clouds: the sun is %.2f of 1.5", rdf(sun));
    s_wet_on = 0;
    gt5_daylight_course(param, lod);
    CHECK(memory == own && s_told_clouds == 0.0f, "it is dry: the track has its own light back, to the bit");
    const int asked = s_wet_asked, told = s_told;
    for (int i = 0; i < 5; i++) gt5_daylight_course(param, lod);
    CHECK(s_wet_asked == asked && s_told == told, "it is dry, and it is still asked");
    // An hour and the clouds together, then the hour alone.
    s_hour = "evening"; setting(nullptr, nullptr, nullptr, nullptr);
    gt5_daylight_course(param, lod);
    const float clear = rdf(sun);
    s_wet_on = 1;
    gt5_daylight_course(param, lod);
    CHECK(rdf(sun) < clear && s_told_hour_ > 18.0f && s_told_clouds == 1.0f, "an evening in the rain: %.3f, clear %.3f", rdf(sun), clear);
    s_wet_on = 0; s_hour = ""; setting(nullptr, nullptr, nullptr, nullptr);
    gt5_daylight_course(param, lod);
    CHECK(memory == own, "all off: the track has its own light back, to the bit");
}

int main()
{
    setting();
    keep();
    track();
    road();
    printf("%d of %d checks well\n", done - bad, done);
    return bad != 0;
}
