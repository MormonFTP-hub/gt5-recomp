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
// GT5_MUSIC_FINISH_AT      when that music starts: "line" = as the car goes over the line (the race's lap counter
//                          passes the race's laps), unset or anything else = at the results screen, where the game's
//                          own finish music takes over (what v0.1.200 did; the finished flag of the lap record).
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
// [finishmusic] (7 Dec, Keroppi's second report) The finish folder started at the RESULTS screen, not at the line:
// the game writes the finished flag of the lap record when it ends the race (its result loop, 1.00 00408B0C ->
// 0041AD20 -> 003E73B4), and its own BGMFadeout on the player's music -- the cue the fadeout wrap catches -- comes
// with it. GT5_MUSIC_FINISH_AT=line answers "finished" one step earlier from data the telemetry reads every frame:
// the lap counter passing the race's laps (the counter is the game's own, as its getters keep it). Whether the game's
// counter passes its total at the line -- and so whether "line" differs from the results screen in a given race --
// is to be confirmed by players; with the key unset nothing changes.
//
// [finish2] At the finish the game fades the player's music out itself (SoundUtil::BGMFadeout -> MMusic::fadeout,
// a STOP to the decoder) and starts a finish fanfare of its own ('finish_1'..'finish_6', 'finish_other' through
// RaceBGMPlayGroup -> stream_mmusic.fadeinDirect), so the finish folder never got to play (Keroppi's logs, 7 Dec).
// MMusic::fadeout and MMusic::fadeinDirect are wrapped too: on the object that plays the player's music, a fade while
// the race is finished hands the finish over to the runtime (music_host_finish_take) and the game's fade is left out;
// the game's own music starting while that lasts is left out too as long as the race reads finished, and once the
// race is left it takes over (music_host_finish_end). The next start of the player's music ends it as usual.
//
// After a race: GT5 asks for 'quick_before' on the screen it comes back to after a race (the event screen with
// Retry), never 'quick_after' (not one script names it). So 'quick_before' after a race is the after-race folder,
// until the game starts its menu music or another race.
//
// Pins: Europe 1.00 00AA7A78 play, 00AA77F0 fadeout, 00AA74D0 fadeinDirect; Europe 2.11 00971508, 00970E9C,
// 00970F38 (found from the script method table "play" .. "fadeout" of pdistd::MMusic; 2.11 pinned on a lift, not
// run). Other releases keep one folder for everything (the runtime says so in the log once).
#include <math.h>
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
extern "C" int music_host_finish_take(int state);
extern "C" void music_host_finish_end(void);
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

// [finishmusic] GT5_MUSIC_FINISH_AT=line: the finish folder starts as the car goes over the line (the race's lap
// counter passes the race's laps) instead of at the results screen. Anything else (unset included): the results
// screen, as v0.1.200 did.
bool finish_at_line()
{
    static int v = -1;
    if (v < 0) {
        const char* e = getenv("GT5_MUSIC_FINISH_AT");
        v = (e && strcmp(e, "line") == 0) ? 1 : 0;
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
    const bool got = gt5_car_state_read(&st) && (st.valid & GT5T_LAP);
    // [finish4] The final lap is watched (finish_at_line only): when the car's data stops coming there, and when it
    // comes back, one line each (at most 6 a session). The telemetry reads the player's car from its human driver's
    // update; if the game hands the car to its own driver at the line, this is where it shows. A pause looks the
    // same, so it is only logged, never taken as the finish.
    static bool fin_watch = false, fin_gap = false;
    static int gap_lines = 0;
    static uint32_t fin_clock = 0;
    if (!got) {
        if (fin_watch && !fin_gap && finish_at_line()) {
            fin_gap = true;
            if (gap_lines < 6) {
                gap_lines++;
                fprintf(stderr, "[music] the final lap's data stopped coming (its clock was at %u ms): the car went over "
                                "the line, or the game paused\n", fin_clock);
            }
        }
        return kRaceUnknown;
    }
    if (fin_gap) {
        fin_gap = false;
        if (gap_lines < 6) {
            gap_lines++;
            fprintf(stderr, "[music] the car's data is back: lap %d, clock %u ms, last lap %u ms, finished %d, total %u ms\n",
                    st.lap, st.lap_time_ms, st.last_lap_ms, st.finished, st.total_any_ms);
        }
    }
    if (st.finished) return kRaceFinished;
    // [finishmusic] GT5_MUSIC_FINISH_AT=line: the game writes the finished flag of the lap record when it ends the
    // race -- the results screen (Keroppi, 7 Dec) -- but the lap counter, the game's own number for the lap the car
    // is on, passes the race's laps as the car goes over the line. The telemetry reads both every frame while the
    // race plays, so the counter passing the total is the earliest "finished" this side can see. It stays passed
    // until the next race resets the record; the runtime's "driving again" reading takes it from there.
    if (finish_at_line() && (st.valid & GT5T_LAPS_TOTAL) && st.lap > st.laps_total) {
        static bool said;
        if (!said) {
            said = true;
            fprintf(stderr, "[music] the lap counter passed the race's laps (%d > %d): the finish folder starts at the line\n",
                    st.lap, st.laps_total);
        }
        return kRaceFinished;
    }
    // [finish3] (v0.1.204, Keroppi's report of 7 Dec: a 2-lap Arcade race, "line" set, and the rule above never
    // acted.) More signs of the car going over the line on the final lap, with the counter staying at the total.
    // [finish4] (v0.1.205, Keroppi's v0.1.204 reports) The clock sign fired at the START of a 3-lap race's final lap:
    // the counter moves at the line a moment before the lap clock starts again (lap 3 came with the clock still at
    // 29 s), so the next reading's restart looked like the end of the lap. A lap's clock is now trusted only once it
    // was seen under 5 s in that lap. In his 2-lap race neither sign came at the line, so the lap record's own fields
    // behind the counter are signs too: its raw lap word (or 2.x's short) passing the total, or a total time
    // appearing. While on the final lap, a change of any of them (and of the override) is logged (at most 24 lines).
    // Every sign only well into the lap (5 s) and holds until the counter changes (the next race). One line per
    // counter change (at most 40 a session) says what the counter, the total and the record's fields were.
    // [finish5] (v0.1.207, Keroppi's v0.1.205 report: a 3-lap race where none of the signs above came at the line, the
    // car's data kept coming, and the finish folder started with the game's own finish cue a few seconds later.) Two
    // more things on the final lap. A sign: its clock standing still for 0.3 s over 8 or more readings of the car while
    // the car still moves (its speed or rpm change) -- the lap clock stops at the line; a pause stops the car's data or
    // freezes all of it, so it can't look like this. And for the next report: every word of the lap record that changes
    // once the lap is 10 s old (the clock's own word left out; words that changed more than twice in the first 10 s,
    // or more than 3 times after, are named once and left out), and the clock, speed and rpm every half second from
    // 8 s before the lap's expected end (the last lap's time), at most 40 lines, the finish included.
    if (finish_at_line()) {
        static int seen_lap = -1, lines = 0, dlines = 0;
        static uint32_t seen_ms = 0, seen_last = 0, seen_total = 0;
        static int32_t seen_word = 0, seen_over = 0, seen_max = 0;
        static bool crossed = false, own_clock = false;
        static uint32_t f5_clock = 0, f5_seq = 0;                    // [finish5]
        static double f5_since = 0.0, f5_trace = 0.0;
        static float f5_speed = 0.0f, f5_rpm = 0.0f;
        static bool f5_moved = false;
        static uint32_t rec_prev[192];
        static uint8_t rec_changes[192];
        static int rec_n = 0, rec_lines = 0, trace_lines = 0;
        const bool tot = (st.valid & GT5T_LAPS_TOTAL) != 0;
        const bool final_lap = tot && st.laps_total >= 1 && st.lap == st.laps_total;
        if (st.lap != seen_lap) {
            rec_n = 0;                                               // [finish5] a new lap: watched afresh
            f5_clock = 0;
            f5_trace = 0.0;
            memset(rec_changes, 0, sizeof rec_changes);
            if (lines < 40) {
                lines++;
                fprintf(stderr, "[music] lap counter %d (the race's laps: %s%d; lap clock %u ms, last lap %u ms; record: "
                                "lap word %d, override %d, short %d, total %u ms)\n", st.lap,
                        tot ? "" : "not read, ", tot ? st.laps_total : 0, st.lap_time_ms, st.last_lap_ms, st.lap_word,
                        st.lap_over, st.lap_max, st.total_any_ms);
            }
            seen_lap = st.lap;
            crossed = false;
            own_clock = st.lap_time_ms < 5000;
        } else {
            if (!own_clock && st.lap_time_ms < 5000) {
                own_clock = true;
                seen_ms = st.lap_time_ms;   // this lap's clock from here on
            }
            if (!crossed && final_lap && own_clock && seen_ms > 5000) {
                const bool clock_again = st.lap_time_ms + 1000 < seen_ms;
                const bool new_last = st.last_lap_ms != 0 && st.last_lap_ms != seen_last;
                const bool raw_past = st.lap_word > st.laps_total || st.lap_max > st.laps_total;
                const bool total_set = st.total_any_ms != 0 && seen_total == 0;
                if (clock_again || new_last || raw_past || total_set) {
                    crossed = true;
                    fprintf(stderr, "[music] the final lap (%d of %d) ended: %s; the finish folder starts at the line\n",
                            st.lap, st.laps_total,
                            clock_again ? "its clock started again" : new_last ? "its lap time was written"
                            : raw_past ? "the record's lap went past the race's laps" : "a total race time was written");
                }
            }
            if (final_lap && dlines < 24
                    && (st.lap_word != seen_word || st.lap_over != seen_over || st.lap_max != seen_max
                        || st.total_any_ms != seen_total || st.last_lap_ms != seen_last)) {
                dlines++;
                fprintf(stderr, "[music] final lap record: lap word %d, override %d, short %d, last lap %u ms, total %u ms "
                                "(clock %u ms)\n", st.lap_word, st.lap_over, st.lap_max, st.last_lap_ms, st.total_any_ms,
                        st.lap_time_ms);
            }
            // [finish5] the clock standing still while the car moves
            if (!crossed && final_lap && own_clock && st.lap_time_ms > 5000) {
                if (st.lap_time_ms != f5_clock) {
                    f5_clock = st.lap_time_ms;
                    f5_since = st.host_time;
                    f5_seq = st.seq;
                    f5_speed = st.speed_ms;
                    f5_rpm = st.rpm;
                    f5_moved = false;
                } else {
                    if (fabsf(st.speed_ms - f5_speed) > 0.02f || fabsf(st.rpm - f5_rpm) > 2.0f) f5_moved = true;
                    if (f5_moved && st.host_time - f5_since >= 0.3 && st.seq - f5_seq >= 8) {
                        crossed = true;
                        fprintf(stderr, "[music] the final lap (%d of %d) ended: its clock stopped at %u ms while the car "
                                        "still moves (%.0f km/h); the finish folder starts at the line\n", st.lap,
                                st.laps_total, st.lap_time_ms, st.speed_ms * 3.6f);
                    }
                }
            }
            // [finish5] the lap record's words that change, and the clock near the lap's end (for the next report)
            if (final_lap && own_clock) {
                uint32_t now[192];
                int cw = -1;
                const int n = gt5_lap_record_words(now, 192, &cw);
                if (n > 0) {
                    if (rec_n == n) {
                        const bool learning = st.lap_time_ms < 10000;
                        for (int i = 0; i < n; i++) {
                            if (i == cw || now[i] == rec_prev[i] || rec_changes[i] == 255) continue;
                            rec_changes[i]++;
                            if (learning) {
                                if (rec_changes[i] > 2) rec_changes[i] = 255;   // busy from the start: never logged
                                continue;
                            }
                            if (rec_lines >= 48) continue;
                            rec_lines++;
                            if (rec_changes[i] > 3) {
                                rec_changes[i] = 255;
                                fprintf(stderr, "[music] final lap record +0x%03X keeps changing (now %08X): left out\n",
                                        i * 4, now[i]);
                            } else {
                                fprintf(stderr, "[music] final lap record +0x%03X: %08X -> %08X (clock %u ms, %.0f km/h)\n",
                                        i * 4, rec_prev[i], now[i], st.lap_time_ms, st.speed_ms * 3.6f);
                            }
                        }
                    }
                    memcpy(rec_prev, now, 4 * (size_t)n);
                    rec_n = n;
                }
                const bool near_end = st.last_lap_ms ? st.lap_time_ms + 8000 > st.last_lap_ms : st.lap_time_ms > 20000;
                if (near_end && trace_lines < 40 && st.host_time - f5_trace >= 0.5) {
                    f5_trace = st.host_time;
                    trace_lines++;
                    fprintf(stderr, "[music] final lap: clock %u ms, %.0f km/h, %.0f rpm (car reading %u)\n",
                            st.lap_time_ms, st.speed_ms * 3.6f, st.rpm, st.seq);
                }
            }
        }
        seen_ms = st.lap_time_ms;
        seen_last = st.last_lap_ms;
        seen_word = st.lap_word;
        seen_over = st.lap_over;
        seen_max = st.lap_max;
        seen_total = st.total_any_ms;
        fin_watch = final_lap && own_clock && st.lap_time_ms > 5000 && !crossed;
        fin_clock = st.lap_time_ms;
        if (crossed) return kRaceFinished;
    }
    return kRaceDriving;
}

// The game's script thread only (MMusic is driven from the scripts): no lock.
uint32_t s_own_obj;     // the MMusic that plays the player's music (the one the group names go to)
int s_last_sit = -1;    // the situation the runtime last took
bool s_finish_held;     // [finish2] the game's fade at the finish was left out; the finish folder plays

// [finish2] The game's own music (another MMusic than the player's) starts while the finish folder plays: left out
// while the race still reads finished (its finish fanfare; only where `may_skip`), else the finish folder makes way.
// 1 = leave it out.
int own_music_starts(const char* what, bool may_skip)
{
    if (!s_finish_held) return 0;
    if (may_skip && race_probe() == kRaceFinished) {
        static bool said;
        if (!said) {
            said = true;
            fprintf(stderr, "[music] race finished: the game's own finish music ('%s') is left out\n", what);
        }
        return 1;
    }
    s_finish_held = false;
    music_host_finish_end();
    return 0;
}

// The game starts its own music (not the player's): in a race that is race music, else menu music, for the
// "after a race" choice below (the game names no group for its own music).
void own_music_seen()
{
    s_last_sit = race_probe() == kRaceUnknown ? kSitMenu : kSitRace;
}

// A guest string for the log (up to 31 bytes; "?" when it isn't one).
void guest_str(uint32_t ea, char* out, size_t size)
{
    size_t n = 0;
    if (ea >= 0x10000u && ea <= 0xFFFFFF00u)
        while (n + 1 < size && vm_base[ea + n] >= 0x20 && vm_base[ea + n] < 0x7F) {
            out[n] = (char)vm_base[ea + n];
            n++;
        }
    if (n == 0) out[n++] = '?';
    out[n] = 0;
}

}  // namespace

// gt5_telemetry.cpp: 1 = read the car's data (the finish folder needs the race's state; the after-race folder whether
// the game's own music starts in a race).
extern "C" int gt5_music_wanted(void)
{
    if (!music_on()) return 0;
    static int post = -1;
    if (post < 0) {
        const char* e = getenv("GT5_MUSIC_POSTRACE_DIR");
        post = e && *e ? 1 : 0;
    }
    return post || music_host_finish_wanted() ? 1 : 0;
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
        if (music_host_finish_wanted())   // [finishmusic] which finish start a player's log will show
            fprintf(stderr, "[music] the finish folder starts %s (GT5_MUSIC_FINISH_AT=%s)\n",
                    finish_at_line() ? "at the line, when the lap counter passes the race's laps"
                                     : "at the results screen, as before",
                    finish_at_line() ? "line" : "results");
    }
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint32_t ea = (uint32_t)ctx->gpr[4];
    char name[16];
    size_t n = 0;
    if (ea >= 0x10000u && ea <= 0xFFFFFF00u)
        while (n < sizeof name && vm_base[ea + n] != 0) {
            name[n] = (char)vm_base[ea + n];
            n++;
        }
    if (n > 0 && n < sizeof name) {               // none of ours is longer: else a track name of the game's own music
        name[n] = 0;
        for (const Group& g : kGroups)
            if (strcmp(name, g.name) == 0) {
                s_own_obj = self;
                if (s_finish_held) {              // the player's music starts again: the finish is over
                    s_finish_held = false;
                    music_host_finish_end();      // a situation the runtime takes selects anew anyway
                }
                int sit = g.sit;
                const bool after = sit == kSitPrerace && (s_last_sit == kSitRace || s_last_sit == kSitPostrace);
                if (after) {
                    sit = kSitPostrace;
                    static bool said;
                    if (!said) {
                        said = true;
                        fprintf(stderr, "[music] back on the screen before a race after one: the after-race folder plays\n");
                    }
                }
                s_last_sit = sit;                 // taken or not (the game's choice may be its own music)
                music_host_situation(sit, after ? "quick_before after a race" : g.name);
                return 0;
            }
    }
    if (self != s_own_obj) {                      // the game's own music: never left out here
        own_music_seen();
        own_music_starts("play", false);
    }
    return 0;
}

// [finish2] Before MMusic::fadeout(this r3, float seconds f1): the game fading the player's music out while the race
// is finished (at the finish line) hands the finish to the runtime, and the game's fade is left out (1). The
// function returns nothing its callers use (the script thunk and MMusic::stop overwrite r3 after the call).
extern "C" int gt5_pre_music_fadeout(ppu_context* ctx)
{
    if (!music_on()) return 0;
    const uint32_t self = (uint32_t)ctx->gpr[3];
    if (!self || self != s_own_obj) return 0;
    if (s_finish_held) return 1;                  // a second fade of the same finish
    if (!music_host_finish_wanted()) return 0;
    if (!music_host_finish_take(race_probe())) return 0;
    s_finish_held = true;
    return 1;
}

extern "C" void gt5_hook_music_fadeout(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6)
{
    (void)ctx; (void)r3; (void)r4; (void)r5; (void)r6;
}

// [finish2] Before MMusic::fadeinDirect(this r3, const char* code r4, float seconds f1): how SoundUtil starts the
// game's own music (__BGMFadeinGroup), its finish fanfare too. Returns nothing its caller uses.
extern "C" int gt5_pre_music_fadein(ppu_context* ctx)
{
    if (!music_on()) return 0;
    const uint32_t self = (uint32_t)ctx->gpr[3];
    if (self == s_own_obj) return 0;
    own_music_seen();
    if (!s_finish_held) return 0;
    char code[32];
    guest_str((uint32_t)ctx->gpr[4], code, sizeof code);
    return own_music_starts(code, true);
}

extern "C" void gt5_hook_music_fadein(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6)
{
    (void)ctx; (void)r3; (void)r4; (void)r5; (void)r6;
}

// After it: nothing (the wrap kind needs both).
extern "C" void gt5_hook_music_play(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6)
{
    (void)ctx; (void)r3; (void)r4; (void)r5; (void)r6;
}
