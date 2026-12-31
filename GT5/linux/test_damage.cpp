// test_damage.cpp - gt5_damage.cpp without the game: the dents' numbers at every level and back again, how the parts are held, a race's numbers.
// Build: clang++ -std=c++20 -I../src -I<runtime>/ppu test_damage.cpp ../src/gt5_damage.cpp
// Exit 0 = all right.
#include "gt5_damage.h"
#include "gt5_find.h"
#include "ppu_context.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void (*Changed)(const char*, const char*, const char*, void*);
static int s_level, s_lan, s_bad, s_n, s_rel = GT5_REL_EU100;
static const char* s_car = "";
static Changed s_changed;
extern "C" {
uint8_t* vm_base;
void ps3_on_loaded(void (*fn)(void)) { fn(); }
int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
int gt5_setting_int(const char*, int) { return s_level; }
int gt5_setting_bool(const char*, int) { return s_lan; }
size_t gt5_setting_str(const char*, char* out, size_t n) { snprintf(out, n, "%s", s_car); return strlen(out); }
void gt5_settings_on_change(const char*, Changed fn, void*) { s_changed = fn; }
int gt5_find_release(void) { return s_rel; }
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

int main(int argc, char** argv)
{
    // The release is asked once: this program goes over one a run (100, or 211).
    const bool late = argc > 1 && !strcmp(argv[1], "211");
    s_rel = late ? GT5_REL_211 : GT5_REL_EU100;
    vm_base = (uint8_t*)calloc(1, 0x02000000);
    uint8_t* const p = vm_base + (late ? 0x017E3138 : 0x018F02F8);
    static ppu_context c;
    auto hang = [&](bool door, double strong, double loose, bool fall) {
        c.gpr[6] = door; c.gpr[9] = fall; c.fpr[1] = strong; c.fpr[2] = loose;
        check("the game's own function runs after it", gt5_pre_part_hang(&c) == 0);
    };

    check("found", gt5_damage_found() == 1 && gt5_damage_car_found() == (late ? 1 : 0));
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
    s_lan = 1; race(0, false, w);       check("not in LAN play", race_word() == w);

    printf("damage (%s): %d checks, %d wrong\n", late ? "2.11" : "1.00", s_n, s_bad);
    return s_bad ? 1 : 0;
}
