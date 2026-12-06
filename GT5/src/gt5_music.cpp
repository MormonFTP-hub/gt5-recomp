// gt5_music.cpp - your own music per situation (GT5_MUSIC=1): tells the runtime's music player
// (ps3recomp libs/codec/music_host.c) which of the game's music choices starts, so menus, races, slideshows and the
// screens before and after a race can each play a folder of their own, and the race finish one more.
//
// GT5_MUSIC_MENU_DIR       menus                     unset = GT5_MUSIC_DIR's folder
// GT5_MUSIC_RACE_DIR       races                     unset = GT5_MUSIC_DIR's folder
// GT5_MUSIC_SLIDESHOW_DIR  slideshows                unset = GT5_MUSIC_DIR's folder
// GT5_MUSIC_PRERACE_DIR    the screens before a race unset = as menus (the game plays its menu choice there)
// GT5_MUSIC_POSTRACE_DIR   the screens after a race  unset = as menus
// GT5_MUSIC_FINISH_DIR     once the player's car has finished a race; unset = the race music plays on
// A folder that is set but holds no music falls back the same way. All of them need GT5_MUSIC=1 and only play where
// the game's own options are set to the player's own music (personal BGM) for that choice: menus for menus and for
// the screens before and after a race, races for races and for the race finish.
//
// How the game asks (scripts/gt5/SoundUtil.ad in packed_main_loop.adc, 1.00):
//   sysbgm_group_table = { 'menu':0, 'racing':1, 'slideshow':2, 'quick_before':0, 'quick_after':0 }: three saved
//   selections (one per choice in the options), the screens before and after a race share the menu one.
//   SystemBGMPlay(scene, group) runs MSystemBGM::setContext(saved selection of that choice), which is
//   cellMusicDecodeSetSelectionContext2, and then sysbgm_mmusic.play(group), the native MMusic::play(this, name).
//   It returns early when that choice's music plays already: a change between two names of the same choice
//   ('menu' -> 'quick_before') reaches MMusic::play only when the game stops its music first (BGMPlayGroup does,
//   MenuBGMPlayGroupCue does not; which one the race screens use is in a script not read here).
// So MMusic::play is wrapped (ppu_natives.txt, wrap:music_play): before it runs, the name in r4 is mapped to a
// situation and handed to music_host_situation, which takes it only right after a saved selection was set (the
// game's other MMusic objects, its own music, play names of their own and are left alone). The START command that
// MMusic::play sends then plays that situation's folder.
//
// Race finished: not a choice of the game's. While the race folder plays, the runtime asks race_probe() on the
// game's music thread; it answers from the car data gt5_telemetry.cpp reads (its "finished" flag of the player's lap
// record). gt5_music_wanted() keeps that reading on when GT5_MUSIC_FINISH_DIR is set.
//
// Pins: Europe 1.00 00AA7A78, Europe 2.11 00971508 (pinned on a lift, not run). Other releases keep one folder for
// everything (the runtime says so in the log once).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ppu_context.h"
#include "gt5_telemetry.h"

extern "C" unsigned char* vm_base;

// ps3recomp libs/codec/music_host.h (the values must stay as there).
extern "C" int music_host_situation(int sit, const char* what);
extern "C" void music_host_set_race_probe(int (*fn)(void));
extern "C" int music_host_finish_wanted(void);
enum {
    kSitMenu = 0, kSitRace = 1, kSitSlideshow = 2, kSitPrerace = 3, kSitPostrace = 4,
    kRaceUnknown = 0, kRaceDriving = 1, kRaceFinished = 2,
};

namespace {

bool music_on()
{
    static int v = -1;
    if (v < 0) {
        const char* e = getenv("GT5_MUSIC");
        v = (e && *e && strcmp(e, "0") != 0) ? 1 : 0;
    }
    return v != 0;
}

// The game's group names (sysbgm_group_table) and what they are here.
struct Group {
    const char* name;
    int sit;
};
const Group kGroups[] = {
    {"menu", kSitMenu}, {"racing", kSitRace}, {"slideshow", kSitSlideshow},
    {"quick_before", kSitPrerace}, {"quick_after", kSitPostrace},
};

// The race as gt5_telemetry.cpp last read it (any thread; it takes the telemetry's own lock).
int race_probe(void)
{
    Gt5CarState st;
    if (!gt5_car_state_read(&st) || !(st.valid & GT5T_LAP)) return kRaceUnknown;
    return st.finished ? kRaceFinished : kRaceDriving;
}

}  // namespace

// gt5_telemetry.cpp: 1 = read the car's data (the finish folder needs the race's state).
extern "C" int gt5_music_wanted(void)
{
    return music_on() && music_host_finish_wanted() ? 1 : 0;
}

// Before MMusic::play(this r3, const char* name r4): 0 = the game's play always runs.
extern "C" int gt5_pre_music_play(ppu_context* ctx)
{
    if (!music_on()) return 0;
    static bool first = true;
    if (first) {
        first = false;
        music_host_set_race_probe(race_probe);
        fprintf(stderr, "[music] the game's music starts pass here (MMusic::play, toc %08X)\n", (uint32_t)ctx->gpr[2]);
    }
    const uint32_t ea = (uint32_t)ctx->gpr[4];
    if (ea < 0x10000u || ea > 0xFFFFFF00u) return 0;
    char name[16];
    size_t n = 0;
    while (n < sizeof name && vm_base[ea + n] != 0) {
        name[n] = (char)vm_base[ea + n];
        n++;
    }
    if (n == 0 || n >= sizeof name) return 0;     // none of ours is that long: a track name of the game's own music
    name[n] = 0;
    for (const Group& g : kGroups)
        if (strcmp(name, g.name) == 0) {
            music_host_situation(g.sit, g.name);
            break;
        }
    return 0;
}

// After it: nothing (the wrap kind needs both).
extern "C" void gt5_hook_music_play(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6)
{
    (void)ctx; (void)r3; (void)r4; (void)r5; (void)r6;
}
