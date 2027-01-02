// test_director_game.cpp - the replay director in the game (gt5_director.cpp, gt5_director_file.h, gt5_replayend.cpp) without the game: a
// made-up race written as a replay's file, encrypted as the game does it, and a camera unit by hand that steps through it. Held against
// where the cars really are: what it writes, when it says "another picture", whom it asks for, and that it writes nothing at all while
// it is off, the car's own cameras are chosen, Photo Mode has the picture, the player has taken a car, or no replay plays.
// Run: test_director_game [0..5], one of the releases' layouts. Exit 0 = everything right.
//      With -DGT5_FIND_REAL and gt5_find.cpp: test_director_game <EBOOT.elf> [a replay of it]: that all of it is found, and the key fits.
#include <cmath>
#include <cstdint>
#include <cstring>
#define private public                                 // how long a part of a replay is, is asked of its reader
#include "gt5_replay_read.h"
#undef private
#include "gt5_rival_people.h"
#include "gt5_director.cpp"

#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <string>
#include <thread>
#include <vector>

#undef near
#undef far
using namespace rival;
#include "test_rival_track.h"

unsigned char* vm_base;
static int s_bad, s_checks;
#ifdef __GNUC__
__attribute__((format(printf, 2, 3)))
#endif
static void check(bool ok, const char* f, ...)
{
    s_checks++;
    if (ok) return;
    s_bad++;
    va_list v; va_start(v, f); printf("  WRONG  "); vprintf(f, v); printf("\n"); va_end(v);
}
static uint32_t rd(uint32_t a) { uint32_t v; memcpy(&v, vm_base + a, 4); return __builtin_bswap32(v); }
static void wr(uint32_t a, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + a, &v, 4); }
static float rf(uint32_t a) { const uint32_t u = rd(a); float f; memcpy(&f, &u, 4); return f; }
static void wf(uint32_t a, float f) { uint32_t u; memcpy(&u, &f, 4); wr(a, u); }

// ---- the rest of the port, by hand ---------------------------------------------------------------------------------------------------
static std::vector<void (*)(void)> s_loaded;
static std::map<uint64_t, void (*)(ppu_context*)> s_made;
static void (*s_changed)(const char*, const char*, const char*, void*);
static int s_want;
static uint32_t s_organizer;
extern "C" {
PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
void ps3_on_loaded(void (*fn)(void)) { s_loaded.push_back(fn); }
void ppu_register_function(uint64_t a, void (*fn)(ppu_context*)) { s_made[a] = fn; }
int gt5_setting_bool(const char*, int) { return s_want; }
void gt5_settings_on_change(const char*, void (*fn)(const char*, const char*, const char*, void*), void*) { s_changed = fn; }
uint32_t gt5_telemetry_org(void) { return s_organizer; }
void gt5_ticks_wrap_for_telemetry(void) {}
uint32_t cellGcm_flip_present_count(void) { return 0; }
int gt5_pre_replay_step(ppu_context* ctx);
void gt5_hook_replay_step(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t, uint64_t);
}
static void game_camera(ppu_context* c);
static void game_road(ppu_context*) {}

#ifdef GT5_FIND_REAL
// Both functions in Europe 1.00, Asia 1.00 and 2.01, 2.11 and 2.17: whatever else is found isn't in the table, and then nothing is.
extern "C" const gt5_func_entry function_table[10] = {{0x519DCC, game_camera, ""}, {0x519DD0, game_camera, ""}, {0x5A9564, game_camera, ""}, {0x475110, game_camera, ""}, {0x475B40, game_camera, ""},
                                                      {0x2C4610, game_road, ""}, {0x2C4614, game_road, ""}, {0x31CEF4, game_road, ""}, {0x276158, game_road, ""}, {0x2762B8, game_road, ""}};
extern "C" const uint64_t function_table_count = 10;
static void game_camera(ppu_context*) {}
int main(int argc, char** argv)
{
    std::vector<uint8_t> d;
    if (FILE* f = argc > 1 ? fopen(argv[1], "rb") : nullptr) { fseek(f, 0, SEEK_END); d.resize((size_t)ftell(f)); rewind(f); if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear(); fclose(f); }
    if (d.size() < 0x1000) { printf("no executable\n"); return 2; }
    vm_base = (unsigned char*)calloc(1, 0x02000000);
    auto be = [&](size_t o, int n) { uint64_t v = 0; while (n--) v = v << 8 | d[o++]; return v; };
    memcpy(vm_base + 0x10000, d.data(), 0x1000);
    for (size_t i = 0, ph = (size_t)be(0x20, 8); i < be(0x38, 2); i++, ph += (size_t)be(0x36, 2)) {
        const uint64_t off = be(ph + 8, 8), va = be(ph + 16, 8), n = be(ph + 32, 8);
        if (be(ph, 4) == 1 && va + n <= 0x02000000 && off + n <= d.size()) memcpy(vm_base + va, d.data() + off, (size_t)n);
    }
    const uint32_t vc = gt5_find_vtable("N8GTCamera15CameraSpectatorE"), vr = gt5_find_vtable("N7GTPilot13DriverControlE");
    const uint32_t c = gt5_find_opd_code(gt5_find_slot_opd(vc, 29)), r = gt5_find_opd_code(gt5_find_slot_opd(vr, 5));
    printf("%s: the camera's step %08X, the road %08X\n", gt5_find_release_name(), c, r);
    check(c && r, "both functions");
    // the camera's step names the source it takes, the unit, and where it copies its states to; the road's puts r4 away at +0x10
    int unit = 0, source = 0, before = 0, away = 0;
    const uint32_t src = gt5_find_release() == GT5_REL_EU100 || gt5_find_release() == GT5_REL_AS100 ? 0x9F8 : 0xD38, bef = src == 0x9F8 ? 0x390 : 0x3A0;
    for (uint32_t a = c; a < c + 0x400; a += 4) { const uint32_t w = rd(a); unit += w >> 26 == 32 && (w & 0xFFFF) == 0x340; source += w >> 26 == 36 && (w & 0xFFFF) == src; before += w >> 26 == 14 && (w & 0xFFFF) == bef; }
    for (uint32_t a = r; a < r + 0x80; a += 4) { const uint32_t w = rd(a); away += w >> 26 == 36 && (w >> 21 & 31) == 4 && (w & 0xFFFF) == 0x10; }
    check(unit && source && before && away, "what they do (%d %d %d %d)", unit, source, before, away);
    // "current camera", the message queue: three small functions, in every release beside each other
    const bool old = src == 0x9F8, asia = gt5_find_release() == GT5_REL_AS201;
    const uint32_t cur = old ? 0xD060 : asia ? 0xD9A0 : 0xD9B0, asked = old ? 0xDBF8 : asia ? 0xE548 : 0xE558, first = asked - 0x120, shown = old ? 0x4C4 : asia ? 0x554 : 0x5FC;
    const gt5_find_segs* g = gt5_find_segments();
    int n_cur = 0, n_ask = 0, n_shown = 0;
    for (uint32_t a = g->code_lo; a + 0x40 < g->code_hi; a += 4) {
        const uint32_t w = rd(a);
        n_cur += w == (0x80690000u | cur) && rd(a + 4) == 0x4E800020 && rd(a - 4) == 0x3D290001;            // lwz r3, cur(r9); blr
        if (w >> 26 == 14 && (w & 0xFFFF) == first) for (int i = -12; i < 0; i++) n_ask += (rd(a + 4 * i) & 0xFFFF) == asked && rd(a + 4 * i) >> 26 == 32;
        n_shown += w >> 26 == 7 && rd(a + 20) == 0x4E800020 && rd(a + 16) >> 16 == 0x90A3 && (rd(a + 4) & 0xFFFF) + (rd(a + 16) & 0xFFFF) == shown;
    }
    check(n_cur && n_ask && n_shown == 1, "the unit's camera in charge, its messages, the display's car (%d %d %d)", n_cur, n_ask, n_shown);
    for (auto f : s_loaded) f();
    check(gt5_director_found() && s_camera.orig && s_road.orig && rd(s_road.opd) == s_road.opd && rd(s_camera.opd) == c, "taken; off, the camera is the game's");
    check(!s_key.name.empty(), "the key of the game's files");
    if (argc > 2) {
        std::vector<uint8_t> all;
        check(read_all(argv[2], key_stream(s_key), &all) && !memcmp(all.data(), "RPLY", 4), "a replay's file opens with the key found here");
    }
    printf(s_bad ? "%d of %d WRONG\n" : "all right\n", s_bad, s_checks);
    return s_bad != 0;
}
#else
// ---- the executable, by hand: two classes, a key ----------------------------------------------------------------------------------------
static int s_rel;
static const uint32_t kCamOpd = 0x20000, kRoadOpd = 0x20010, kCamCode = 0x11000, kRoadCode = 0x11100, kText = 0x21000, kTable = 0x22000;
static gt5_find_segs s_segs = {0x10000, 0x20000, 0x20000, 0x30000, 0, 0x10000};
extern "C" {
int gt5_find_release(void) { return s_rel; }
const gt5_find_segs* gt5_find_segments(void) { return &s_segs; }
uint32_t gt5_find_rd32(uint32_t a) { return rd(a); }
int gt5_find_in_image(uint32_t a) { return a >= 0x10000 && a < 0x30000 && !(a & 3); }
uint32_t gt5_find_string(const char* s, uint32_t from) { for (; from < 0x30000; from++) if (!strcmp((char*)vm_base + from, s)) return from; return 0; }
uint32_t gt5_find_word(uint32_t v, uint32_t a, uint32_t hi) { for (; a < hi; a += 4) if (rd(a) == v) return a; return 0; }
uint32_t gt5_find_vtable(const char* t) { return strstr(t, "CameraSpectator") ? 1 : strstr(t, "DriverControl") ? 2 : 0; }
uint32_t gt5_find_slot_opd(uint32_t v, int i) { return v == 1 && i == 29 ? kCamOpd : v == 2 && i == 5 ? kRoadOpd : 0; }
uint32_t gt5_find_opd_code(uint32_t o) { return rd(o); }
extern const gt5_func_entry function_table[2] = {{kCamCode, game_camera, "camera"}, {kRoadCode, game_road, "road"}};
extern const uint64_t function_table_count = 2;
}

// ---- a made-up race, and its replay's file (as in test_ghostrace.cpp: every step a whole one) ------------------------------------------
static const int kN = 6, kSteps = 6000;
static Track s_track;
static float s_way[kSteps + 4][kN];                    // how far round
static void race()
{
    float v[kN] = {};
    for (int i = 0; i < kN; i++) s_way[0][i] = -10.0f - 9 * i;
    for (int f = 1; f < kSteps + 4; f++)
        for (int i = 0; i < kN; i++) {
            const float t = f * kFrame, want = t < 3 ? 0 : 40 + 0.4f * i + 5 * sinf(t * (0.21f + 0.03f * i) + i);
            v[i] += clampf(want - v[i], -9 * kFrame, 7 * kFrame);
            s_way[f][i] = s_way[f - 1][i] + v[i] * kFrame;
        }
}
static V3 car_at(int i, float f, float* turned = nullptr)          // in the game's world
{
    const int k = (int)f;
    const float w = s_way[k][i] + (s_way[k + 1][i] - s_way[k][i]) * (f - k), aside = i % 2 ? 2.0f : -2.0f;
    float x, y, x2, y2;
    s_track.place(w, aside, &x, &y); s_track.place(w + 0.5f, aside, &x2, &y2);
    if (turned) *turned = atan2f(y2 - y, x2 - x);
    return {x, 5.0f, -y};
}

struct Film {
    std::vector<uint8_t> bits;
    uint64_t n = 0, race_n, entry_n, car_n;
    Film()
    {
        static gt5_replay::Reader x;
        std::vector<uint8_t> none(1 << 14, 0);
        x.race_ = 5; x.entry_ = 7; x.car_ = 15;
        gt5_replay::Entry en; gt5_replay::Car ca;
        x.bits_.set(none.data(), none.size()); x.raceKey(); race_n = x.bits_.at();
        x.bits_.set(none.data(), none.size()); x.entryAll(en); entry_n = x.bits_.at();
        x.bits_.set(none.data(), none.size()); x.carKey(ca); car_n = x.bits_.at();
    }
    void put(uint64_t v, int k) { while (k--) { if (!(n & 7)) bits.push_back(0); if (v >> k & 1) bits.back() |= (uint8_t)(0x80 >> (n & 7)); n++; } }
    void nought(uint64_t k) { n += k; bits.resize((size_t)((n + 7) >> 3)); }
    void real(float f) { uint32_t u; memcpy(&u, &f, 4); put(u, 32); }
    void frame(int f)
    {
        put(1, 1); nought(64); put(kN, 8); nought(race_n - 72);
        for (int i = 0; i < kN; i++) {
            float th;
            const V3 p = car_at(i, (float)f, &th);
            put(0, 1); put(1, 1);
            nought(37); put((uint64_t)(s_way[f][i] < 0 ? 0 : 1 + (int)(s_way[f][i] / s_track.len)), 16); nought(16); put(0, 32); nought(entry_n - 101);
            put(0, 1); put(1, 1);
            for (int k = 0; k < 3; k++) real(0);
            real(p.x); real(p.y); real(p.z);
            for (int k = 0; k < 3; k++) real(0);
            const float h = (th - kPi / 2) / 2;
            real(0); real(sinf(h)); real(0); real(cosf(h));
            nought(car_n - 13 * 32);
        }
    }
    std::vector<uint8_t> file() const
    {
        std::vector<uint8_t> d(0x280, 0);
        memcpy(d.data(), "RPLY", 4);
        d[0x0B] = 0x6D; d[0x13] = 5; d[0x17] = 7; d[0x1B] = 15; d[0x266] = 2; d[0x267] = 0x80; d[0x24A] = kSteps >> 8; d[0x24B] = kSteps & 255;
        d.insert(d.end(), bits.begin(), bits.end());
        d.resize(d.size() + 16, 0);
        return d;
    }
};

// ---- the game: a replay's step, a camera unit, a trackside camera ----------------------------------------------------------------------
struct Rel { int rel; uint32_t rec, plays, step, state, state_n; };
static const Rel kRel_[] = {{GT5_REL_EU100, 0x71C3C, 0x71CEA, 0x71CEC, 0x1D0, 0x713FC}, {GT5_REL_AS100, 0x71C3C, 0x71CEA, 0x71CEC, 0x1D0, 0x713FC},
                            {GT5_REL_AS201, 0x462FC, 0x463AA, 0x463AC, 0x1E0, 0x45288}, {GT5_REL_211, 0x468FC, 0x469AA, 0x469AC, 0x1E0, 0x45888},
                            {GT5_REL_217, 0x468FC, 0x469AA, 0x469AC, 0x1E0, 0x45888}, {GT5_REL_JP211, 0x468FC, 0x469AA, 0x469AC, 0x1E0, 0x45888}};
static Rel R;
static const uint32_t kRec = 0x100000, kHeadAt = 0x200000, kData = 0x210000, kUnitAt = 0x230000, kCam = 0x240000, kOther = 0x241000, kList = 0x242000, kOrg = 0x243000,
                      kDisplay = 0x245000, kHandle = 0x246000, kRoadMem = 0x300000;
static int s_target, s_messages, s_odd;
static bool s_new;                                     // the unit says: another car
static float s_clock;
static uint8_t s_game[0x330];                          // the state as the game's own camera left it

static void game_camera(ppu_context* c)
{
    const uint32_t st = (uint32_t)c->gpr[3] + 0x10;
    const int car = (int)c->gpr[5];
    static int post = -1, tick;
    const V3 q = car_at(car, s_clock);
    const int now = (int)floorf(s_way[(int)s_clock][car] / 180);
    float x, y;
    s_track.place(now * 180.0f + 90, 9, &x, &y);
    const V3 p = {x, 9, -y}, d = q - p, back = d * (-1 / size(d)), r0 = {back.z, 0, -back.x}, right = r0 * (1 / size(r0));
    const V3 up = {back.y * right.z - back.z * right.y, back.z * right.x - back.x * right.z, back.x * right.y - back.y * right.x};
    memset(vm_base + st, ++tick & 0xFF, 0x330);
    auto put = [&](uint32_t o, V3 v, float w) { wf(st + o, v.x); wf(st + o + 4, v.y); wf(st + o + 8, v.z); wf(st + o + 12, w); };
    put(0, right, 0); put(0x10, up, 0); put(0x20, back, 0); put(0x30, p, 1); put(0x40, p, 0); put(0x60, {}, 0); put(0xA0, p, 0);
    wf(st + 0x70, 28); wf(st + 0x74, 0.5f); wf(st + 0x78, 3000);
    vm_base[st + 0xB4] = s_new || now != post;
    post = now;
    memcpy(s_game, vm_base + st, sizeof s_game);
}

static void step(float clock)
{
    static ppu_context c;
    memset(&c, 0, sizeof c);
    s_clock = clock;
    const uint32_t state = kRec + R.state + 0x2000;
    c.gpr[3] = kRec; c.gpr[4] = state;
    gt5_pre_replay_step(&c);
    wr(kRec + R.step, (uint32_t)clock); wf(kRec + R.state + R.state_n - 4, clock);
    for (int i = 0; i < kN; i++) { const V3 p = car_at(i, clock); const uint32_t a = state + 0x1720 + 0x1040 * i; wf(a, p.x); wf(a + 4, p.y); wf(a + 8, p.z); }
    c.gpr[3] = state;
    gt5_hook_replay_step(&c, kRec, state, 0, 0);
    // the unit: messages first, then its cameras
    const int n = (int)rd(kData + s_at->asked);
    s_new = false;
    for (int i = 0; i < n; i++) {
        const uint32_t e = kData + s_at->ask + 36 * i;
        for (int k = 0; k < 8; k++) s_odd += rd(e + 4 * k) != (k == 1 ? 3u : 0u);
        s_messages++;
        if ((int)rd(e + 0x20) != s_target) s_new = true;
        s_target = (int)rd(e + 0x20);
    }
    s_odd += n > 1;
    wr(kData + s_at->asked, 0);
    memset(&c, 0, sizeof c);
    c.gpr[3] = kCam; c.gpr[5] = (uint64_t)(int64_t)s_target;
    if (rd(kCamOpd) == kCamOpd) s_made[kCamOpd](&c); else game_camera(&c);
}
static bool same() { return !memcmp(s_game, vm_base + kCam + 0x10, sizeof s_game); }
static bool same_but_cut() { uint8_t a[0x330]; memcpy(a, vm_base + kCam + 0x10, sizeof a); a[0xB4] = s_game[0xB4]; return !memcmp(s_game, a, sizeof a); }

struct Seen { int steps = 0, ours = 0, cuts = 0, wrong_axes = 0, wrong_cut = 0, wrong_speed = 0, off = 0, low = 0, other = 0, touched = 0, display = 0, near_ = 0; };
static Seen s_seen;
static bool s_was;                                     // the picture before this one was ours
static void look()                                     // at one step of ours or of the game's
{
    static V3 at;
    bool& was = s_was;
    Seen& q = s_seen;
    const uint32_t st = kCam + 0x10;
    auto v3 = [&](uint32_t o) { return V3{rf(st + o), rf(st + o + 4), rf(st + o + 8)}; };
    q.steps++;
    q.display += (int)rd(kDisplay + s_at->shown) != s_target;
    if (same_but_cut()) { if (was && !vm_base[st + 0xB4]) q.wrong_cut++; if (!was && !same()) q.touched++; was = false; return; }
    const V3 r = v3(0), u = v3(0x10), b = v3(0x20), p = v3(0x30), d = car_at(s_target, s_clock) - p;
    const bool cut = vm_base[st + 0xB4] != 0;
    q.ours++;
    q.cuts += cut;
    const V3 x = {r.y * u.z - r.z * u.y, r.z * u.x - r.x * u.z, r.x * u.y - r.y * u.x};
    q.wrong_axes += fabsf(size(r) - 1) > 0.001f || fabsf(size(u) - 1) > 0.001f || fabsf(dot(r, u)) > 0.001f || size(x - b) > 0.002f || rf(st + 0x3C) != 1;
    const float far_ = size(p - at);
    if (!was || far_ > 2.5f) q.wrong_cut += !cut;
    const V3 v = v3(0x60), want = cut ? V3{} : (p - at) * (1 / kFrame);
    q.wrong_speed += size(v - want) > 0.05f || size(v3(0x40) - p) > 0 || size(v3(0xA0) - (cut ? p : at)) > 0;
    const float c = -dot(b, d) / size(d);
    q.off += c < cosf(0.6f) && size(d) > 3;            // the car asked for isn't what it looks at (a wheel is beside its own car)
    q.low += p.y < 5.3f || p.y > 9.8f;
    q.near_ += rf(st + 0x74) > 0.401f || rf(st + 0x70) < 8 || rf(st + 0x70) > 80;
    for (uint32_t o = 0x78; o < 0x330; o++) if (!(o >= 0xA0 && o < 0xAC) && o != 0xB4) q.other += vm_base[st + o] != s_game[o];
    at = p; was = true;
}

int main(int argc, char** argv)
{
    const int which = argc > 1 ? atoi(argv[1]) % 6 : 0;
    R = kRel_[which];
    s_rel = R.rel;
    vm_base = (unsigned char*)calloc(1, 16u << 20);
    // the executable: descriptors, the table with the key in it
    wr(kCamOpd, kCamCode); wr(kRoadOpd, kRoadCode);
    strcpy((char*)vm_base + kText, "KEY-1234"); strcpy((char*)vm_base + kText + 0x20, "GT.VOL"); strcpy((char*)vm_base + kText + 0x40, "TEST00001");
    wr(kTable, kText); wr(kTable + 4, kTable + 0x20);
    for (int i = 0; i < 4; i++) wr(kTable + 0x20 + 4 * i, 0x12345679u * (uint32_t)(i + 3));
    wr(kTable + 0x40, kTable); wr(kTable + 0x44, kText + 0x40); wr(kTable + 0x48, kText + 0x40); wr(kTable + 0x4C, kText + 0x20);
    for (auto f : s_loaded) f();
    check(gt5_director_found() && s_key.name == "KEY-1234" && s_key.w[2] == 0x12345679u * 5, "found, with the key");
    check(rd(kCamOpd) == kCamCode, "off: the game's camera is its own");

    // the stream of a real key's kind, worked out by scripts/course_tracks.py
    SaveKey known; known.name = "KEY-1234"; for (int i = 0; i < 4; i++) known.w[i] = s_key.w[i];
    const std::vector<uint8_t> stream = key_stream(known);
    static const uint8_t kStream[16] = {0x58, 0x62, 0xA2, 0x9D, 0x00, 0x82, 0xD4, 0x2E, 0x28, 0xD5, 0x98, 0x79, 0x28, 0xB9, 0x63, 0x5C};
    check(stream.size() == 215441 && !memcmp(stream.data() + 100000, kStream, 16), "the key's stream");

    const Made m = make(7);
    check(work_out(m, &s_track), "a track");
    race();
    Film film;
    for (int f = 0; f < kSteps; f++) film.frame(f);
    std::vector<uint8_t> d = film.file();
    memcpy(vm_base + kHeadAt, d.data(), 0x280);
    namespace fs = std::filesystem;
    const fs::path dir = "test_director_files", replays = dir / "game" / "TEST00001" / "USRDIR" / "replay";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(replays, ec);
    auto save = [&](const char* name) { std::vector<uint8_t> e = d; for (size_t i = 0; i < e.size(); i++) e[i] ^= stream[i % stream.size()]; if (FILE* f = fopen((replays / name).string().c_str(), "wb")) { fwrite(e.data(), 1, e.size(), f); fclose(f); } };
    save("replay2.dat");
    d.resize(5000); d[0x40] ^= 1; for (int i = 0; i < 40; i++) d[0x50 + i] ^= 0x5A;
    save("ghost0.dat");                                // another one beside it
#ifdef _WIN32
    _putenv_s("PS3_HDD0_ROOT", dir.string().c_str());
#else
    setenv("PS3_HDD0_ROOT", dir.string().c_str(), 1);
#endif

    // the game's memory
    std::vector<uint8_t> road = m.road;
    be(road, 0x80, kRoadMem + 0x100); be(road, 0x88, rd32(0) + kRoadMem + ((uint32_t)m.road[0x88] << 24 | m.road[0x89] << 16 | m.road[0x8A] << 8 | m.road[0x8B]) - kRoadAt);
    memcpy(vm_base + kRoadMem, road.data(), road.size());
    wr(kHandle, kRoadMem);
    wr(kRec + R.rec, kHeadAt); vm_base[kRec + R.plays] = 1;
    wr(kUnitAt + s_at->data, kData); wr(kData + s_at->current, kCam); wr(kCam + 0x340, kUnitAt);
    wr(kCam + 0x364, kList); wr(kCam + 0x374, kList); wr(kCam + 0x36C, 1); wr(kCam + 0x37C, 1); wr(kList + 8, 1);          // the second of two: the trackside cameras
    if (s_at->two_lists) { wr(kCam + s_at->two_lists, 1); wr(kCam + 0x36C, 0); }
    wr(kOrg + s_at->unit, kUnitAt); wr(kOrg + s_at->display, kDisplay);
    s_organizer = kOrg;
    s_target = 2; wr(kDisplay + s_at->shown, 2);
    static ppu_context c;
    c.gpr[4] = kHandle;
    check(rd(kRoadOpd) == kRoadOpd && s_made[kRoadOpd], "the road is listened for");
    s_made[kRoadOpd](&c);

    int bad = 0;
    for (int f = 0; f < 100; f++) { step((float)f); bad += !same(); }
    check(!bad && !s_messages && rd(kData + s_at->asked) == 0, "off: nothing is written (%d steps)", bad);

    s_want = 1;
    s_changed(nullptr, nullptr, nullptr, nullptr);
    check(rd(kCamOpd) == kCamOpd, "on: the camera's step is ours");
    auto ready = [&] {                                  // the replay stands meanwhile
        const auto t0 = std::chrono::steady_clock::now();
        int n = 0;
        for (; !s_job || s_job->state == 0; n++) {
            step(0); bad += !same();
            if (std::chrono::steady_clock::now() - t0 > std::chrono::seconds(60)) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return n;
    };
    bad = 0;
    ready();
    check(s_job && s_job->state == 1 && !bad, "the replay is planned, and the game's cameras show it meanwhile (%d)", bad);
    if (!s_job || s_job->state != 1) { printf("%d of %d WRONG\n", s_bad, s_checks); return 1; }
    const Plan& P = s_job->plan;
    check(P.cars.n == kN && P.cars.me == 2 && P.cars.frames() > kSteps - 4 && P.road.ground && fabsf(P.road.len - s_track.len) < 0.02f * s_track.len,
          "all of it was read: %d cars, %d steps, ground %d, a lap of %.0f m", P.cars.n, P.cars.frames(), P.road.ground, P.road.len);

    // from the start to the end
    int changes = 0;
    for (int f = 0; f < kSteps; f++) { const int t = s_target; step((float)f); changes += t != s_target; look(); }
    int ours = 0, cuts = 0, cars = 0;
    for (size_t i = 0; i < P.shots.size(); i++) { const Shot& a = P.shots[i]; if (a.kind != TV) { ours += std::min(a.b, kSteps) - a.a; cuts++; } cars += i && a.car != P.shots[i - 1].car; }
    const Seen a = s_seen;
    printf("  %d shots, %d of them ours: %d of %d steps ours (planned %d), %d cuts to ours, the car changed %d times (planned %d)\n", (int)P.shots.size(), cuts, a.ours, a.steps, ours, a.cuts, changes, cars);
    check(a.ours > ours * 9 / 10 && a.ours <= ours && ours > kSteps / 4, "our cameras are seen (%d of %d planned)", a.ours, ours);
    check(a.cuts <= cuts && a.cuts >= cuts - 1 && !a.wrong_cut, "another picture is said where one is (%d of %d, %d not)", a.cuts, cuts, a.wrong_cut);
    check(!a.wrong_axes && !a.wrong_speed && !a.near_, "the view fits together (%d %d %d)", a.wrong_axes, a.wrong_speed, a.near_);
    check(a.off <= a.ours / 100, "it looks at the car asked for (%d steps not)", a.off);
    check(!a.low, "over the road and below 4.8 m (%d not)", a.low);
    check(!a.other && !a.touched, "nothing else of the state is changed (%d, %d)", a.other, a.touched);
    check(changes >= cars && changes <= cars + 1 && s_messages == changes && !s_odd, "the car is asked for once each time (%d changes, %d planned, %d messages, %d odd)", changes, cars, s_messages, s_odd);
    check(a.display <= changes, "the race display goes with it (%d steps not)", a.display);
    check(s.seen > 100 && s.seen_ok > s.seen * 9 / 10, "and the game's own cameras show that car (%d of %d)", s.seen_ok, s.seen);

    // once more, twice as fast; the car's own cameras, Photo Mode, another source and the player's car in between
    s_seen = Seen(); s_messages = 0; bad = 0;
    int k = 0, first = 0, still = 0, wait = 0;
    bool after = false;
    for (float f = 0; f < kSteps - 1; f += 2, k++) {
        const bool own = k >= 300 && k < 400, photo = k >= 500 && k < 600, source = k >= 700 && k < 800;
        wr(kList + 8, own ? 0 : 1); wr(kData + s_at->current, photo ? kOther : kCam); wr(kCam + s_at->source, source ? 2 : 0);
        const int asked = s_messages;
        step(f);
        if (own || photo || source) { still += !same_but_cut(); first += !same(); wait += s_messages != asked; s_was = false; } else look();
        after = after || (k >= 800 && !same_but_cut());
    }
    check(!still && first <= 3 && wait <= 3, "the car's own cameras, Photo Mode and other pictures are left alone (%d steps, %d cuts, %d messages)", still, first, wait);
    check(s_seen.ours > 100 && after && !s_seen.wrong_cut && !s_seen.wrong_axes && !s_seen.other, "and it comes back after them (%d steps, %d %d %d)", s_seen.ours, s_seen.wrong_cut, s_seen.wrong_axes, s_seen.other);

    int f = 0, late = 0;                               // the player takes a car some 15 s before a shot of ours begins
    for (const Shot& x : P.shots) if (x.kind != TV && x.a > 1200 && x.b < kSteps - 100) late = x.a - 950;
    check(late > 0, "a shot of ours late in the race");
    for (; f < late; f++) step((float)f);
    const int mine = s_target == 4 ? 5 : 4;
    wr(kData + s_at->ask + 4, 3); wr(kData + s_at->ask + 0x20, (uint32_t)mine);                    // as the game's script does it
    for (int i = 0; i < 8; i++) if (i != 1) wr(kData + s_at->ask + 4 * i, 0);
    wr(kData + s_at->asked, 1);
    bad = 0; s_messages = 0;
    for (int i = 0; i < 890; i++) { step((float)f++); bad += i ? !same() : !same_but_cut(); }
    check(!bad && s_messages == 1 && s_target == mine, "the player's car stays, with the game's camera (%d steps not, %d messages)", bad, s_messages);
    s_seen = Seen(); s_was = false;
    while (f < kSteps - 1) { step((float)f++); look(); }
    check(s_seen.ours > 50 && !s_seen.wrong_cut, "then it goes on (%d steps)", s_seen.ours);

    vm_base[kRec + R.plays] = 0;
    bad = 0;
    for (int i = 0; i < 200; i++) { step((float)i); bad += i ? !same() : !same_but_cut(); }
    check(!bad, "no replay: nothing is written (%d)", bad);
    vm_base[kRec + R.plays] = 1;
    memset(vm_base + kHeadAt + 0x100, 0x33, 64);      // one whose file isn't there
    bad = 0; s_messages = 0;
    for (const auto t0 = std::chrono::steady_clock::now(); !s_job || s_job->state != -1; ) {     // (the last replay's work is there until the first step)
        step(0); bad += !same();
        if (std::chrono::steady_clock::now() - t0 > std::chrono::seconds(60)) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    for (int i = 0; i < 600; i++) { step((float)i); bad += !same(); }
    check(s_job && s_job->state == -1 && !bad && !s_messages, "a replay without its file: the game's cameras (%d)", bad);
    s_want = 0;
    s_changed(nullptr, nullptr, nullptr, nullptr);
    for (int i = 0; i < 100; i++) { step((float)i); bad += !same(); }
    check(!bad && !s_job, "off again: nothing is written, nothing is kept");
    fs::remove_all(dir, ec);
    if (s_bad) printf("%d of %d WRONG\n", s_bad, s_checks);
    else printf("all right (%d checks)\n", s_checks);
    return s_bad != 0;
}
#endif
