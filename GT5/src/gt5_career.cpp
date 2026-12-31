// gt5_career.cpp -- the career races: rivals to beat one after the other, a run of ten races with one car, the Nurburgring in traffic, the
// races of a season (scripts\career_season.py) and of a championship of one's own, the tests of a licence (scripts\career_licence.py).
//
// They stand behind the game's own races of the first A-Spec event (Sunday Cup, textdata\gt5\aspec_race\r101.xml, open from level 0).
// scripts\career_race.py writes them, one <event> a file (career\<kind>\<step>.xml), and says in career\events.txt which kinds are on.
// As the game loads that event, the next race of each kind goes in behind its own (gt5_modfiles.cpp hands the longer text over, in
// memory asked of the game). The page shows as many races as the text has; a result of a race its table has no row for is not kept
// (its SQL is an UPDATE), so the game's own races, medals and prizes stay as they are.
//
// Who won: the race's status as gt5_telemetry.cpp reads it. A race of ours is known by its mark (gt5_career.h), and its start and its
// end go to career\results.txt: the next race follows from that log alone, here and in the launcher.
// A replay is not a race, and a race the autopilot drove in is not won.
//
// A season's race counts on whatever place it was finished. Its line says how everybody came in, and the card after it how the table
// stands now (career\season\table.txt). Behind it stands the same track once more, alone: practice, of which nothing is written down.
//
// A licence's tests stand in the list all at once. A card says before a test what it asks for and after it what it was worth
// (career\licence\table.txt); a rule that is broken is said at once, and its end says so in the log. The times and places for a medal are
// in the event too (eval_condition): the game writes them on its own display, in any kind of race.
//
// Nothing of this happens without career\events.txt.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>

#include <atomic>
#include <mutex>
#include <string>
#include <thread>

#ifdef _WIN32
#include <direct.h>
#endif

#include "gt5_career.h"
#include "gt5_rewind.h"
#include "gt5_telemetry.h"

extern "C" int rsx_replay_on(void);                                  // rsx_frame_rate.c: 1 a replay, 0 not, -1 can't tell
extern "C" int gt5_autopilot_state(void);                            // gt5_autopilot.cpp: 2 = the AI drives the player's car
extern "C" int gt5_telemetry_race_found(void);
extern "C" void gt5_telemetry_refresh_soon(void);
extern "C" int gt5_race_hands(void);                                 // ... : 1 the player has the car, 0 not, -1 not known
extern "C" void gt5_menu_notice(int id, const char* en, const char* zh, unsigned ms);   // runtime/settings/gt5_menu.h
extern "C" int gt5_race_look(Gt5CarState* out, uint32_t times[2]);   // gt5_telemetry.cpp
extern "C" int gt5_race_order(int* order, uint64_t* car, int max);   // ... : the race's cars from the first to the last, and which car each is
extern "C" int gt5_race_wheels(double* t, float grip[4], float load[4], float vel[3]);   // ... : the player's car on the road, now

namespace {

std::atomic<int> s_on{-1};                       // -1 not looked yet
std::mutex s_file_mx;

long long session()
{
    static const long long t = (long long)time(nullptr);
    return t;
}

std::string slurp(const std::string& path, size_t most)
{
    std::string out;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return out;
    char b[4096];
    size_t n;
    while ((n = fread(b, 1, sizeof b, f)) > 0 && out.size() < most) out.append(b, n);
    fclose(f);
    return out.size() < most ? out : "";
}

void write_line(const std::string& line)
{
    std::lock_guard<std::mutex> lk(s_file_mx);
#ifdef _WIN32
    _mkdir("career");
#else
    mkdir("career", 0755);
#endif
    FILE* f = fopen("career/results.txt", "ab");
    if (f) { fputs(line.c_str(), f); fclose(f); }
    else fprintf(stderr, "[career] career\\results.txt can't be written: this race doesn't count\n");
}

std::string stamp()
{
    const time_t now = time(nullptr);
    struct tm g;
#ifdef _WIN32
    gmtime_s(&g, &now);
#else
    gmtime_r(&now, &g);
#endif
    char b[40];
    snprintf(b, sizeof b, "%04d-%02d-%02dT%02d:%02d:%02dZ", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec);
    return b;
}

// A card of its own: \1 before the race, \2 after it (ui_build_notices).
void card(bool before, const std::string& t, unsigned ms)
{
    if (t.empty()) return;
    const std::string c = (before ? "\1" : "\2") + t;
    gt5_menu_notice(3 /* GT5_NOTICE_SPOKEN: "Highlights saved" comes at the same time */, c.c_str(), c.c_str(), ms);
}

std::string file_of(const career::Mark& m, const char* name) { return slurp(std::string("career/") + career::name_of(m.kind) + "/" + name, 1 << 16); }

// After a season's race: how the table stands now, large, and over it who has something to say.
void say_table(const career::Mark& m, const career::Board& b, const career::Board::Race& r, const std::vector<int>& order)
{
    career::Series s;
    for (const career::Series& x : career::series(slurp("career/events.txt", 1 << 16))) if (x.kind == m.kind && x.gen == m.gen) s = x;
    if (!s.kind) return;
    std::string results;
    {
        std::lock_guard<std::mutex> lk(s_file_mx);
        results = slurp("career/results.txt", 8 << 20);
    }
    const career::Standing me = career::standing(b, s, results, 0), foil = career::standing(b, s, results, r.foil);
    const std::string text = file_of(m, "say.txt"), words = career::say(text, m.step, career::said_after(b, r, order, me.place, foil.place));
    if (!r.counts) { card(false, words, 8000); return; }
    std::string line = words;
    const size_t nl = line.find('\n');
    if (nl != std::string::npos) line.replace(nl, 1, ": ");
    const std::string table = career::filled(career::say(text, m.step, "table"), me.points, me.place);
    card(false, table.empty() ? words : line.empty() ? table : line + "\n" + table, 9000);
}

// What the rival says, or how the run stands (career\<kind>\say.txt).
void say(const career::Mark& m, const char* when, unsigned ms)
{
    card(when[0] == 's', career::say(file_of(m, "say.txt"), m.step, when), ms);
}

}  // namespace

// Whether the race's status has to be read (gt5_telemetry.cpp asks as it starts, and again once a race of ours was handed over).
extern "C" int gt5_career_wanted(void)
{
    if (s_on.load() < 0) { session(); s_on.store(career::series(slurp("career/events.txt", 1 << 16)).empty() ? 0 : 1); }
    return s_on.load() > 0 ? 1 : 0;
}

// Whether there is anything at all (gt5_modfiles.cpp asks at each file the game loads whole).
extern "C" int gt5_career_there(void)
{
    struct stat st;
    return stat("career/events.txt", &st) == 0 && st.st_size > 0 ? 1 : 0;
}

// The races to put behind the game's own, now.
std::string gt5_career_races()
{
    if (!gt5_telemetry_race_found()) return "";                      // Asia 2.01: nobody could say who won
    std::string text;
    {
        std::lock_guard<std::mutex> lk(s_file_mx);
        const std::string results = slurp("career/results.txt", 8 << 20);
        for (const career::Series& s : career::series(slurp("career/events.txt", 1 << 16))) {
            for (const int step : career::races(s, results, session())) {
                char path[64];
                snprintf(path, sizeof path, "career/%s/%02d.xml", career::name_of(s.kind), step);
                const std::string e = slurp(path, 1 << 18);
                if (e.find("<event>") == std::string::npos || e.find("</event>") == std::string::npos) {
                    fprintf(stderr, "[career] %s isn't there: no race\n", path);
                    continue;
                }
                text += e;
                if (career::is_season(s.kind)) {                         // its practice stands behind it
                    snprintf(path, sizeof path, "career/%s/%02dp.xml", career::name_of(s.kind), step);
                    const std::string p = slurp(path, 1 << 18);
                    if (p.find("<event>") != std::string::npos && p.find("</event>") != std::string::npos) text += p;
                }
                fprintf(stderr, "[career] %s %d: race %d of %d is in the first A-Spec event\n", career::name_of(s.kind), s.gen, step, s.steps);
            }
        }
    }
    if (!text.empty() && s_on.exchange(1) != 1) gt5_telemetry_refresh_soon();
    return text;
}

// Whether the race under way is one of ours (gt5_chat.cpp: a viewer's vote doesn't win it). Any thread.
static std::atomic<bool> s_ours{false};
extern "C" int gt5_career_race(void) { return s_ours.load(std::memory_order_relaxed) ? 1 : 0; }

// Once an update of the race, on its thread.
extern "C" void gt5_career_poll(void)
{
    static career::Drive drive;
    if (s_on.load(std::memory_order_relaxed) <= 0) return;
    Gt5CarState st;
    uint32_t times[2] = {0, 0};
    career::Mark m;
    const bool ours = gt5_race_look(&st, times) && career::unpack(times[0], times[1], &m);
    s_ours.store(ours, std::memory_order_relaxed);
    if (!ours) return;
    if (rsx_replay_on() == 1 || m.practice) { drive = career::Drive(); return; }
    // GT5_CAREER_TEST_AI=1, for tests: a race the autopilot drove counts as the player's.
    static const bool ai_counts = [] { const char* e = getenv("GT5_CAREER_TEST_AI"); return e && atoi(e) > 0; }();
    career::Look l;
    l.lap = st.lap; l.lap_ms = st.lap_time_ms; l.finished = st.finished != 0; l.ai = gt5_autopilot_state() == 2 && !ai_counts;
    l.hands = gt5_race_hands() != 0;
    l.wound = gt5_rewind_going() != 0;
    l.pos = (st.valid & GT5T_POSITION) ? st.position : 0;
    const career::Drive::Said said = drive.look(career::key(m), l);
    static career::Goal goal;                                        // of a licence's test: what it asks for, and which rule was broken
    static career::Watch watch;
    static const char* fault = "";
    if (m.kind == career::LICENCE) {
        if (said == career::Drive::BEGAN) { goal = career::goal(file_of(m, "table.txt"), m.step); watch = career::Watch(); fault = ""; }
        if (l.wound) watch.pause();
        if (said == career::Drive::ENDED) fault = career::broken(goal, fault, gt5_rewound_now() != 0);
        double t;
        float grip[4], load[4], vel[4];
        const int have = drive.begun && !drive.over && !l.finished && !l.wound && !fault[0] && (goal.road || goal.clean) ? gt5_race_wheels(&t, grip, load, vel) : 0;
        if (have && (fault = watch.look(goal, t, grip, load, have > 1 ? vel : nullptr))[0]) {
            fprintf(stderr, "[career] licence, test %d: %s\n", m.step, fault[0] == 'h' ? "a hard hit" : "off the road");
            std::thread([m, when = fault] { say(m, when, 6000); }).detach();
        }
    }
    if (said == career::Drive::NOTHING) return;
    char b[400];
    int n = snprintf(b, sizeof b, "%s\t%s\t%d\t%d\t%s\ts=%lld", stamp().c_str(), career::name_of(m.kind), m.gen, m.step,
                     said == career::Drive::BEGAN ? "start" : "end", session());
    if (said == career::Drive::ENDED)
        n += snprintf(b + n, sizeof b - n, "\tpos=%d\tcars=%d\tms=%u%s", drive.pos, st.cars, st.total_time_ms, drive.ai ? "\tai=1" : "");
    if (m.kind == career::LICENCE && said == career::Drive::ENDED && fault[0]) n += snprintf(b + n, sizeof b - n, "\tfault=%s", fault);
    std::vector<int> order;                                          // [season] everybody's place
    career::Board board;
    const career::Board::Race* race = nullptr;
    if (career::is_season(m.kind) && said == career::Drive::ENDED) {
        board = career::board(file_of(m, "table.txt"));
        race = board.race(m.step);
        int at[64];
        uint64_t car[64];
        const int cars = gt5_race_order(at, car, 64);
        if (race) order = career::entries_of(at, car, cars, *race);
        if (order.empty()) fprintf(stderr, "[career] the order of this race can't be told: %d cars, %d written down\n", cars, race ? (int)race->car.size() : 0);
        for (size_t i = 0; i < order.size(); i++) n += snprintf(b + n, sizeof b - n, "%s%d", i ? "," : "\torder=", order[i]);
    }
    snprintf(b + n, sizeof b - n, "\r\n");
    if (said == career::Drive::ENDED)
        fprintf(stderr, "[career] %s, race %d: finished %d of %d%s\n", career::name_of(m.kind), m.step, drive.pos, st.cars, drive.ai ? " (the autopilot drove)" : "");
    if (race && !order.empty() && !drive.ai) {
        const career::Board::Race r = *race;
        std::thread([line = std::string(b), m, board, r, order] { write_line(line); say_table(m, board, r, order); }).detach();
        return;
    }
    if (m.kind == career::LICENCE && said == career::Drive::ENDED) {
        const char* worth = drive.ai ? "none" : career::medal(goal, drive.pos, st.total_time_ms, fault);
        const std::string what = goal.time ? career::clock(st.total_time_ms) : std::to_string(drive.pos);
        std::thread([line = std::string(b), m, worth, what] { write_line(line); card(false, career::with_text(career::say(file_of(m, "say.txt"), m.step, worth), what), 9000); }).detach();
        return;
    }
    const char* when = said == career::Drive::BEGAN ? "start" : drive.pos == 1 && !drive.ai ? "won" : "lost";
    std::thread([line = std::string(b), m, when] { write_line(line); say(m, when, when[0] == 's' ? 6000 : 8000); }).detach();
}
