// test_damage.cpp - gt5_damage.cpp without the game: the dents' numbers at every level and back again, how the parts are held, a race's numbers, and
// (1.00) made-up cars that drive into something: what is bent, that it is put back after each step, the pits, a race wound back.
// Build: clang++ -std=c++20 -I../src -I<runtime>/ppu test_damage.cpp ../src/gt5_damage.cpp
// Exit 0 = all right.
#include "gt5_damage.h"
#include "gt5_find.h"
#include "ppu_context.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void (*Changed)(const char*, const char*, const char*, void*);
static int s_level, s_lan, s_bad, s_n, s_rel = GT5_REL_EU100;
static const char* s_car = "";
static int s_mode = 0;
static Changed s_changed;
static int s_hands = 1;
static const char* s_notice = "";
static void (*s_keep)(void*); static void (*s_back)(const void*); static void (*s_moves)(void*, uint32_t (*)(uint32_t)); static uint32_t s_size;
extern "C" {
uint8_t* vm_base;
static void (*s_loaded)(void);
void ps3_on_loaded(void (*fn)(void)) { s_loaded = fn; }             // the game is loaded once main has said which one it is
int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
int gt5_setting_int(const char*, int) { return s_level; }
int gt5_setting_bool(const char*, int) { return s_lan; }
size_t gt5_setting_str(const char*, char* out, size_t n) { snprintf(out, n, "%s", s_car); return strlen(out); }
void gt5_settings_on_change(const char* key, Changed fn, void*) { if (!strcmp(key, "GT5_DAMAGE")) s_changed = fn; }
int gt5_race_hands(void) { return s_hands; }
void gt5_telemetry_refresh_soon(void) {}
void gt5_menu_notice(int, const char* en, const char*, unsigned) { s_notice = en; }
int gt5_rewind_part(const char*, uint32_t size, void (*k)(void*), void (*b)(const void*)) { s_size = size; s_keep = k; s_back = b; return 1; }
int gt5_rewind_part_moves(const char*, void (*m)(void*, uint32_t (*)(uint32_t))) { s_moves = m; return 1; }
void gt5_damage_before(uint32_t ctx);
void gt5_damage_bend(uint32_t ctx);
void gt5_damage_step(uint32_t ctx);
float gt5_damage_engine(uint32_t state);
int gt5_damage_wants_me(void);
void gt5_damage_take(uint32_t phys);
int gt5_find_release(void) { return s_rel; }
int gt5_event_mode(void) { return s_mode; }
int gt5_pre_part_hang(ppu_context* ctx);
void gt5_damage_race(uint8_t* d);
int gt5_damage_found(void);
int gt5_damage_car_found(void);
}
static void check(const char* what, bool ok) { s_n++; if (!ok) { s_bad++; printf("WRONG  %s\n", what); } }

static uint8_t s_race[0x100];
static uint32_t race_word() { return (uint32_t)s_race[0x40] << 24 | s_race[0x41] << 16 | s_race[0x42] << 8 | s_race[0x43]; }
static void race(int type, bool online, uint32_t word)
{
    memset(s_race, 0, sizeof s_race);
    s_race[5] = (uint8_t)type; s_race[0x48] = online;
    for (int i = 0; i < 4; i++) s_race[0x40 + i] = (uint8_t)(word >> (24 - 8 * i));
    gt5_damage_race(s_race);
}

// ---- a made-up car: its step context, physics state and wheels' places in the game's memory ----
static const uint32_t kCtx = 0x300000, kP = 0x200000, kTouch = 0x310000, kMoved = 0x240000;
static float s_x, s_y, s_vx, s_vy, s_dir;                // where it points: radians
static uint32_t s_p = kP;
static void wf(uint32_t ea, float f) { gt5dmg::wrf(vm_base + ea, f); }
static void w32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
static float slip(int i) { return gt5dmg::rdf(vm_base + s_p + 0x70 + 0x14C * i + 0x58); }
static float s_seen[4];                                  // what the forces were worked out with
static bool s_clean = true;                              // .. and whether the game had its own back afterwards
static void step(float ax = 0, float ay = 0)
{
    const float dt = 1.0f / 60.0f, c = cosf(s_dir), s = sinf(s_dir);
    s_vx += ax * dt; s_vy += ay * dt; s_x += s_vx * dt; s_y += s_vy * dt;
    w32(kCtx + 8, s_p); w32(kCtx + 16, kTouch);
    wf(s_p + 0x10, s_x); wf(s_p + 0x14, s_y); wf(s_p + 0x1C, c); wf(s_p + 0x20, s); wf(s_p + 0x5C8, dt); wf(s_p + 0x7CC, s_vx); wf(s_p + 0x7D0, s_vy);
    for (int i = 0; i < 4; i++) {
        const float a = i < 2 ? 1.3f : -1.3f, b = i & 1 ? -0.7f : 0.7f;                     // the odd ones on the right
        wf(kTouch + 0x60 * i + 0x1C, s_x + a * c - b * s); wf(kTouch + 0x60 * i + 0x20, s_y + a * s + b * c);
        wf(s_p + 0x70 + 0x14C * i + 0x58, 0.01f);
    }
    gt5_damage_before(kCtx); gt5_damage_bend(kCtx);
    for (int i = 0; i < 4; i++) s_seen[i] = slip(i);
    gt5_damage_before(kCtx); gt5_damage_step(kCtx);
    for (int i = 0; i < 4; i++) if (slip(i) != 0.01f) s_clean = false;
}
static void drive(float seconds, float ax = 0, float ay = 0) { for (int i = 0; i < (int)(seconds * 60.0f + 0.5f); i++) step(ax, ay); }
static void start(const char* how, float v, float dir = 0)
{
    s_car = how; s_lan = 0; s_mode = 0; s_x += 500; s_y = 0; s_vx = s_vy = 0; s_dir = dir; s_notice = "";
    race(0, false, 0x00401234u); drive(1); s_vx = v * cosf(dir); s_vy = v * sinf(dir); drive(2);
}
static bool bent() { return s_seen[0] != 0.01f || s_seen[1] != 0.01f || s_seen[2] != 0.01f || s_seen[3] != 0.01f; }
static float power() { return gt5_damage_engine(s_p + 0x5A0); }
static bool sound() { return !bent() && power() == 1.0f; }

static void crashes()
{
    start("", 40); s_vx = 10; drive(1);                    check("off: a crash does nothing", sound());
    start("strong", 40);                                   check("a rolling start bends nothing", sound());
    drive(2, -80);                                         check("braking with eight g bends nothing", sound());
    start("strong", 60); drive(3, 0, 60);                  check("nor does a fast bend", sound());
    start("strong", 40); s_vy += 3; drive(1);              check("nor a nudge", sound());
    gt5_damage_take(s_p);
    start("strong", 40); s_vx = 28; s_vy = -6; drive(1);   // something on its left, ahead
    check("ahead on the left: the left front wheel, and the engine", fabsf(s_seen[0] - 0.01f) > 0.02f && fabsf(s_seen[3] - 0.01f) == 0 && fabsf(s_seen[0] - 0.01f) > 3 * fabsf(s_seen[1] - 0.01f) && power() < 0.93f && power() > 0.7f);
    check("the player is told", !strcmp(s_notice, "Wheel and engine damaged"));
    const float one = power(), wheel = s_seen[0];
    s_vx = 40; s_vy = 0; drive(1); s_vx = 20; s_vy = -9; drive(1);
    check("a second one makes it worse", power() < one && fabsf(s_seen[0]) > fabsf(wheel));
    for (int i = 0; i < 20; i++) { s_vx = 50; s_vy = 0; drive(0.5f); s_vx = 10; s_vy = -9; drive(0.5f); }
    check("never more than there is", power() >= 0.5499f && fabsf(s_seen[0] - 0.01f) < 0.1051f);
    s_vx = 40; s_vy = 0; drive(60);                        check("strong stays", !sound() && power() < 0.9f);
    drive(3.9f, -10); s_vx = 0.1f; s_hands = 1; drive(10); check("standing beside the road mends nothing", power() < 0.9f);
    s_notice = ""; s_hands = 0; drive(1);                  check("a moment in the pits isn't enough", power() < 0.9f);
    drive(2);                                              check("the pits do", power() == 1.0f && !strcmp(s_notice, "Damage repaired"));
    s_hands = 1; s_vx = 30; drive(3);                      check("and it drives straight", sound());

    start("strong", 40, 1.5707963f); s_vy = 50; s_vx = 8; drive(1);      // hit from behind and on its left (it points along y)
    check("from behind on the left: that wheel, hardly the engine", fabsf(s_seen[2] - 0.01f) > fabsf(s_seen[0] - 0.01f) && fabsf(s_seen[2] - 0.01f) > fabsf(s_seen[3] - 0.01f) && s_seen[1] == 0.01f && power() > 0.9f);
    s_vx = 1; s_vy = 0; drive(0.5f);                       check("at walking pace a bent wheel pushes nobody about", !bent());

    start("light", 40); s_vx = 20; drive(1);               check("light", bent() && power() < 1.0f && power() > 0.85f);
    s_vx = 40; drive(12);                                  check("still there after twelve seconds", bent());
    drive(8);                                              check("gone after twenty", sound());

    // the race over again, a race wound back, one that goes on elsewhere
    start("strong", 40); s_vx = 15; drive(1); check("hurt", bent());
    static unsigned char kept[64 * 1024]; check("it fits", s_size > 0 && s_size < sizeof kept); s_keep(kept);
    const auto x = s_x, y = s_y;
    s_hands = 1; s_x += 12; drive(0.1f); s_vx = 15; drive(1.5f); check("taken out of a wall while the player drives: as hurt as before", bent() && power() < 1.0f);
    s_hands = 0; s_x += 300; drive(0.1f);                  check("put on the grid again: whole", sound()); s_hands = 1;
    s_x = x + 300; s_y = y;
    s_x -= 300; s_back(kept); drive(0.1f);                 check("wound back: hurt as it was", bent());
    memcpy(vm_base + kMoved, vm_base + kP, 0x1000); s_moves(kept, [](uint32_t p) { return p == kP ? kMoved : 0u; });
    race(0, false, 0x00401234u); s_p = kMoved; s_back(kept); drive(0.1f); check("taken up again in another place", bent() && power() < 1.0f); s_p = kP;

    start("strong", 40); vm_base[s_p + 3] = 4; s_vx = 10; drive(1); check("a ghost, a replay: nothing", sound()); vm_base[s_p + 3] = 0;
    start("strong", 40); s_mode = 2; race(0, false, 0); drive(1); s_vx = 10; drive(1); check("a licence test: nothing", sound()); s_mode = 0;
    start("strong", 40); race(0, true, 0); drive(1); s_vx = 10; drive(1); check("online: nothing", sound());
    start("strong", 40); s_vx = NAN; step(); s_vx = 40; drive(1); check("a number that isn't one: nothing", sound() || power() < 1.0f);
    check("the game had its own slip angles back after every step", s_clean);
}

int main(int argc, char** argv)
{
    // The release is asked once: this program goes over one a run (100, or 211).
    const bool late = argc > 1 && !strcmp(argv[1], "211");
    s_rel = late ? GT5_REL_211 : GT5_REL_EU100;
    vm_base = (uint8_t*)calloc(1, 0x02000000);
    s_loaded();
    uint8_t* const p = vm_base + (late ? 0x017E3138 : 0x018F02F8);
    static ppu_context c;
    auto hang = [&](bool door, double strong, double loose, bool fall) {
        c.gpr[6] = door; c.gpr[9] = fall; c.fpr[1] = strong; c.fpr[2] = loose;
        check("the game's own function runs after it", gt5_pre_part_hang(&c) == 0);
    };

    check("found", gt5_damage_found() == 1 && gt5_damage_car_found() == 1 && gt5_damage_wants_me() == 0);
    s_level = 2; s_changed("", "", "", nullptr);
    bool still = true;
    for (int i = 0; i < 0x40; i++) still = still && !p[i];
    check("nothing is written before the game has its numbers there", still);

    static uint8_t games[gt5dmg::kLong];
    memset(p, 0, gt5dmg::kLong);
    gt5dmg::put(p, 0); memcpy(games, p, sizeof games);
    check("the game's own numbers are known again", gt5dmg::ours(p));
    p[0x30] ^= 1; s_changed("", "", "", nullptr);
    p[0x30] ^= 1; check("other numbers there: left alone", !memcmp(p, games, sizeof games));

    s_level = 0; hang(false, 5, 0.5, false);
    check("off: a part is held as the game says", c.fpr[1] == 5 && c.fpr[2] == 0.5 && !c.gpr[9] && !memcmp(p, games, sizeof games));

    float stiff = 2000, step = 50;
    for (int n = 1; n <= gt5dmg::kMost; n++) {
        s_level = n; s_changed("", "", "", nullptr);
        check("softer with every level", gt5dmg::rdf(p + gt5dmg::kStiff) < stiff && gt5dmg::rdf(p + gt5dmg::kStep) > step && gt5dmg::ours(p));
        stiff = gt5dmg::rdf(p + gt5dmg::kStiff); step = gt5dmg::rdf(p + gt5dmg::kStep);
        check("the rest is the game's", !memcmp(p + 0x0C, games + 0x0C, 0x18) && !memcmp(p, games, 4));
        hang(false, 5, 0.5, false);
        check("a part is held less", c.fpr[1] < 5 && c.fpr[2] > 0.5 && c.fpr[2] <= 1 && (c.gpr[9] != 0) == (n == 2));
        hang(true, 2, 0.01, true);
        check("a door too, and it may still fall off", c.fpr[1] < 2 && c.fpr[2] > 0.01 && c.fpr[2] <= 1 && c.gpr[9] == 1);
        hang(false, 1.7, 1, false);
        check("never more than certain", c.fpr[2] == 1);
    }
    s_level = 9; s_changed("", "", "", nullptr);
    check("a level that isn't there: the most", gt5dmg::rdf(p + gt5dmg::kStiff) == stiff);
    s_level = 0; s_changed("", "", "", nullptr);
    check("off again: the game's numbers to the last bit", !memcmp(p, games, sizeof games));

    const uint32_t w = 0x00401234u;                 // dents on, as every race has it
    s_car = "";      race(0, false, w); check("the cars don't suffer unless asked", race_word() == w);
    s_car = "light"; race(0, false, w); check("light", race_word() == (late ? w | 0x00100000u : w));
    s_car = "strong"; race(0, false, w); check("strong", race_word() == (late ? w | 0x00300000u : w));
    race(0, false, w | 0x00200000u);    check("a race that has it already keeps its own", race_word() == (w | 0x00200000u));
    race(0, true, w);                   check("not online", race_word() == w);
    for (int t = 1; t <= 4; t++) { race(t, false, w); check("no trials", race_word() == w); }
    for (int m = 1; m <= 6; m++) { s_mode = m; race(0, false, w); check("no licence test, no special event; a career race has it", (race_word() != w) == (late && m == 4)); }
    s_mode = -1; race(0, false, w);     check("not known what it is: a race", (race_word() != w) == late);
    s_mode = 0;
    s_lan = 1; race(0, false, w);       check("not in LAN play", race_word() == w);

    s_lan = 0;
    if (late) check("2.xx has its own: ours stays out", (s_car = "strong", gt5_damage_wants_me() == 0) && gt5_damage_engine(0x2005A0) == 1.0f && !s_keep);
    else { check("the player's car is asked for", (s_car = "strong", gt5_damage_wants_me() == 1)); crashes(); }

    printf("damage (%s): %d checks, %d wrong\n", late ? "2.11" : "1.00", s_n, s_bad);
    return s_bad ? 1 : 0;
}
