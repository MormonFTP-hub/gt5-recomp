// test_autorate.cpp - Frame rate on Automatic (gt5_autorate.h and .cpp) without the game: the rates a screen shows evenly, the
// choice on made-up computers over many races, what is kept between sessions, and the driver with a clock of its own: loads,
// races, menus, a battery, a LAN room, frame generation, the recorder, another screen. Run it in a folder of its own: it
// writes scratch/measured_rates.txt there.
// Build: clang++ -std=c++17 -I../src -I<runtime>/libs/video test_autorate.cpp; exit 0 = all right.
#include "../src/gt5_autorate.cpp"

#include <map>
#include <random>
#include <vector>
#ifdef _WIN32
#include <direct.h>
#define mkdir(p, m) _mkdir(p)
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

typedef gt5_autorate_rule rule;
static int s_bad, s_n;
static void check(const char* what, bool ok, double got)
{
    s_n++;
    if (!ok) s_bad++;
    printf("  %s %s (%.6g)\n", ok ? "ok   " : "WRONG", what, got);
}

// ---- the game and the runtime, by hand ---------------------------------------------------------------------------------
static std::map<std::string, std::string> s_set;
static unsigned long long s_us = 5000000;
static long long s_view = -1;
static int s_cars = 1, s_cool, s_fast, s_auto = 1, s_stop, s_mhz = 144000, s_sync = 1, s_follows = -1, s_lan, s_looks, s_rec, s_race_set, s_menu_set;
static unsigned long long s_work;
static unsigned s_pics, s_stepped, s_mpics, s_serial;
static std::string s_file;
extern "C" {
int rsx_draw_engine_enabled(void) { return 0; }
volatile unsigned g_gt5_settings_gen = 1;
size_t gt5_setting_str(const char* k, char* out, size_t n) { return (size_t)snprintf(out, n, "%s", s_set[k].c_str()); }
int gt5_cool_level(void) { return s_cool; }
unsigned long long ps3_qpc_us(void) { return s_us; }
unsigned cellGcm_refresh_us(void) { return 16683; }
int cellGcm_fast_beat_on(void) { return s_fast; }
long long gt5_race_view_age_ms(void) { return s_view; }
int gt5_race_cars(void) { return s_cars; }
unsigned gt5_highfps_serial(void) { return s_serial; }
void gt5_highfps_work_read(unsigned long long* us, unsigned* p, unsigned* s, unsigned* m) { *us = s_work; *p = s_pics; *s = s_stepped; *m = s_mpics; }
int rsx_high_rate_auto(void) { return s_auto; }
void rsx_high_rate_auto_set(int a, int b) { s_race_set = a; s_menu_set = b; }
int rsx_high_rate_stop(void) { return s_stop; }
void rsx_high_rate_screen_read(int* a, int* b, int* c) { *a = s_mhz; *b = s_sync; *c = s_follows; }
void rsx_screen_follows_look(void) { s_looks++; }
int rsx_frame_rate_net_talks(void) { return s_lan; }
int rsx_card_known(char* n, size_t c, unsigned*, int*) { snprintf(n, c, "a card"); return 1; }
}
bool gt5_measured_keep(const char*, const std::string& t) { s_file = t; return true; }

// ---- a made-up computer ------------------------------------------------------------------------------------------------
struct pc {
    double card, card_cool;        // ms a picture at full clocks; how much longer it takes when little is asked of it
    double steps, thread;          // the busiest thread: its share of a second for the race's 60 steps, and ms a picture
    double loop;                   // the drawing thread: ms a picture
    double spread;                 // how much a place of the track differs from another
};
static std::mt19937 s_rng(11);
static double u() { return std::uniform_real_distribution<double>(0.0, 1.0)(s_rng); }
struct second { float share, work[3], steps; int shown; };
static second drive(const pc& p, int rate, double heavy)
{
    const double due = rate ? rate / 1000.0 : 59.94, x = heavy * (1.0 + p.spread * (u() - 0.5) * 2.0);
    const double most = fmin(1000.0 / (p.card * x), fmin((1.0 - p.steps) * 1000.0 / (p.thread * x), 1000.0 / (p.loop * x)));
    const double shown = fmin(due, most * (0.99 + 0.02 * u()));
    double card = shown * p.card * x / 1000.0;
    card *= 1.0 + (p.card_cool - 1.0) * (1.0 - fmin(1.0, card / 0.9));   // slower clocks while it has little to do
    second s;
    s.shown = (int)(shown + 0.5);
    s.share = (float)(shown / due);
    s.work[0] = (float)card;
    s.work[1] = (float)(p.steps + shown * p.thread * x / 1000.0);
    s.work[2] = (float)(shown * p.loop * x / 1000.0);
    s.steps = 1.0f;
    return s;
}
// The highest rate this computer holds on this screen in nine seconds of ten.
static int holds(const pc& p, const rule::screen& s)
{
    int v[rule::kSteps];
    const int n = rule::steps(s, v);
    const double x = 1.0 + p.spread * 0.8;
    const double most = fmin(1000.0 / (p.card * x), fmin((1.0 - p.steps) * 1000.0 / (p.thread * x), 1000.0 / (p.loop * x)));
    for (int i = 0; i < n; i++) if (v[i] / 1000.0 <= most) return v[i];
    return 0;
}

static std::string list(const rule::screen& s)
{
    int v[rule::kSteps];
    const int n = rule::steps(s, v);
    std::string r;
    for (int i = 0; i < n; i++) { char b[24]; snprintf(b, sizeof b, "%s%.4g", i ? " " : "", v[i] / 1000.0); r += b; }
    return r;
}

int main()
{
#ifndef _WIN32
    char dir[] = "/tmp/test_autorateXXXXXX";       // it writes two folders of its own
    if (!mkdtemp(dir) || chdir(dir)) return 2;
#endif
    {
        const auto is = [](int mhz, int sync, int follows, const char* want) {
            const rule::screen s = {mhz, sync, follows};
            const std::string got = list(s);
            char what[160];
            snprintf(what, sizeof what, "%.2f Hz, %s: \"%s\"", mhz / 1000.0, !sync ? "no vertical sync" : follows == 1 ? "follows" : "fixed", got.c_str());
            check(what, got == want, s.mhz);
        };
        is(0, 1, -1, "");
        is(59940, 1, 0, "");
        is(60000, 1, 1, "");
        is(60000, 0, -1, "");
        is(75000, 1, 0, "75");
        is(90000, 1, 0, "90");
        is(100000, 1, -1, "100");
        is(120000, 1, 0, "120");
        is(143981, 1, 0, "144 71.99");
        is(164960, 1, 0, "165 82.48");
        is(240000, 1, 0, "240 120 80");
        is(360000, 1, 0, "360 180 120 90 72");
        is(240000, 2, 0, "120");
        is(144000, 1, 1, "144 130 120 110 100 90 80 70");
        is(144000, 0, -1, "144 130 120 110 100 90 80 70");
        is(500000, 1, 1, list({500000, 1, 1}).c_str());
        bool ok = true;
        for (int mhz = 20000; mhz <= 1000000; mhz += 137)
            for (int f = 0; f < 2; f++) {
                int v[rule::kSteps];
                const int n = rule::steps({mhz, 1, f}, v);
                for (int i = 0; i < n; i++) ok = ok && v[i] >= 63000 && v[i] <= mhz && (!i || v[i] < v[i - 1]);
            }
        check("any screen: falling, from 63 up to its own", ok, 0);
    }
    {   // single decisions
        const rule::screen fixed = {143981, 1, 0}, follows = {143981, 1, 1};
        const auto raced = [](rule& r, int k, int seconds, float share, float card, float thread, float loop, int bad_every = 0, float steps = 1.0f) {
            const float w[3] = {card, thread, loop};
            for (int i = 1; i <= seconds; i++) r.rows[k].m.second(bad_every && i % bad_every == 0 ? 0.7f : share, w, steps);
        };
        rule r;
        check("nothing measured: 60", r.begin(rule::kFew, fixed) == 0, 0);
        raced(r, rule::kFew, 44, 1.0f, 0.2f, 0.3f, 0.3f);
        check("44 s: nothing is decided", !r.load(fixed, false) && !r.rows[0].known, r.rows[0].m.raced);
        raced(r, rule::kFew, 1, 1.0f, 0.2f, 0.3f, 0.3f);
        check("45 s with room: the screen's rate", r.load(fixed, false) && r.begin(rule::kFew, fixed) == 143981, r.rows[0].rate);
        check("many cars: still to be measured", r.begin(rule::kMany, fixed) == 0, 0);
        raced(r, rule::kFew, 100, 1.0f, 0.5f, 0.7f, 0.7f);
        check("it holds: stays", !r.load(fixed, false) && r.rows[0].rate == 143981 && r.rows[0].good == 1, r.rows[0].good);
        raced(r, rule::kFew, 100, 1.0f, 0.5f, 0.7f, 0.7f);
        r.load(fixed, false);
        raced(r, rule::kFew, 100, 1.0f, 0.5f, 0.7f, 0.7f, 8);
        check("held twice, then one bad race: stays", !r.load(fixed, false) && r.rows[0].rate == 143981, r.rows[0].bad);
        raced(r, rule::kFew, 100, 1.0f, 0.5f, 0.7f, 0.7f, 8);
        check("a second bad one: 72", r.load(fixed, false) && r.rows[0].rate == 71990, r.rows[0].rate);
        for (int i = 0; i < 29; i++) { raced(r, rule::kFew, 100, 1.0f, 0.1f, 0.1f, 0.1f); r.load(fixed, false); }
        check("29 good races: not 144 again, whatever the figures say", r.rows[0].rate == 71990, r.rows[0].rate);
        raced(r, rule::kFew, 100, 1.0f, 0.1f, 0.1f, 0.1f);
        check("30: tried again", r.load(fixed, false) && r.rows[0].rate == 143981, r.rows[0].rate);
        for (const int want : {60, 100, 100}) {
            raced(r, rule::kFew, 100, 1.0f, 0.5f, 0.7f, 0.7f, 2); r.load(fixed, false);
            int n = 0;
            while (r.rows[0].rate != 143981 && n < 400) { raced(r, rule::kFew, 100, 1.0f, 0.1f, 0.1f, 0.1f); r.load(fixed, false); n++; }
            check("too much once more: after its wait, never later than 100", n == want, n);
        }
        for (int i = 0; i < 20; i++) { raced(r, rule::kFew, 100, 1.0f, 0.5f, 0.7f, 0.7f); r.load(fixed, false); }
        check("it holds: the count is at nothing again", !r.rows[0].again.times && r.rows[0].rate == 143981, r.rows[0].again.times);
        raced(r, rule::kFew, 100, 1.0f, 0.5f, 0.7f, 0.7f, 2); r.load(fixed, false);
        {
            char t[4096];
            r.write(t, sizeof t, 7, 9);
            rule c;
            check("the file has it", c.read(t, 7, 9) && c.rows[0].again.wait == 30 && c.rows[0].failed == 143981, c.rows[0].again.wait);
            if (char* const line = strstr(t, "again")) *line = 0;
            check("an older file is read as before", c.read(t, 7, 9) && c.rows[0].rate == 71990 && c.rows[0].failed == 143981 && !c.rows[0].again.wait, c.rows[0].rate);
            raced(c, rule::kFew, 100, 1.0f, 0.1f, 0.1f, 0.1f);
            check("... and what it held down is tried after one good race", c.load(fixed, false) && c.rows[0].rate == 143981, c.rows[0].rate);
        }
        r.other_build();
        raced(r, rule::kFew, 100, 1.0f, 0.1f, 0.1f, 0.1f);
        check("another build of the game: tried again", r.load(fixed, false) && r.rows[0].rate == 143981, r.rows[0].rate);

        r = rule();
        raced(r, rule::kMany, 100, 1.0f, 0.4f, 0.65f, 0.6f);
        check("a thread at 65 %: 72", r.load(fixed, false) && r.begin(rule::kMany, fixed) == 71990, r.rows[2].rate);
        check("fewer cars: as good as that at once", r.begin(rule::kFew, fixed) == 71990 && r.begin(rule::kSome, fixed) == 71990, r.rows[0].rate);
        raced(r, rule::kMany, 100, 1.0f, 0.4f, 0.65f, 0.6f, 0, 0.9f);
        check("the race itself runs slow: 60", r.load(fixed, false) && r.rows[2].rate == 0, r.rows[2].rate);

        r = rule();
        raced(r, rule::kMany, 100, 1.0f, 0.4f, 0.54f, 0.54f);
        check("the screen follows: 90", r.load(follows, false) && r.begin(rule::kMany, follows) == 90000, r.rows[2].rate);
        raced(r, rule::kMany, 100, 0.95f, 0.6f, 0.85f, 0.9f);
        check("... and 85 of 90 are fine there", !r.load(follows, false) && r.rows[2].rate == 90000, r.rows[2].rate);
        raced(r, rule::kMany, 100, 0.80f, 0.6f, 0.95f, 1.0f);
        check("... 72 of 90 aren't: 70", r.load(follows, false) && r.rows[2].rate == 70000, r.rows[2].rate);
        check("the same on a screen of a fixed rate: 60", r.begin(rule::kMany, fixed) == 0, r.rows[2].rate);

        r = rule();
        raced(r, rule::kMany, 100, 1.0f, 0.4f, 0.52f, 0.52f);
        r.load(fixed, false);
        check("a thread at 55 %: 72, not an uneven 90", r.begin(rule::kMany, fixed) == 71990, r.rows[2].rate);
        raced(r, rule::kMany, 100, 1.0f, 0.4f, 0.55f, 0.5f, 5);
        check("larger shadows since the last race: they go back first", !r.load(fixed, true) && r.rows[2].rate == 71990 && !r.rows[2].failed, r.rows[2].failed);

        r = rule();
        raced(r, rule::kSome, 100, 1.0f, -1.0f, 0.2f, 0.2f);
        check("the card's time isn't known: 60", !r.load(fixed, false) && r.rows[1].rate == 0, 0);
        raced(r, rule::kSome, 100, 1.0f, 0.2f, 0.2f, 0.2f, 10);
        check("60 isn't held: 60", !r.load(fixed, false) && r.rows[1].rate == 0, 0);
        raced(r, rule::kSome, 100, 1.0f, 0.50f, 0.3f, 0.3f);
        check("the card at 50 % of slow clocks: 72 is sure", r.load(fixed, false) && r.rows[1].rate == 71990, r.rows[1].rate);
        raced(r, rule::kSome, 100, 1.0f, 0.55f, 0.35f, 0.35f);
        check("... there at 55 %: 144 is tried", r.load(fixed, false) && r.rows[1].rate == 143981, r.rows[1].rate);
        raced(r, rule::kSome, 100, 0.8f, 1.0f, 0.5f, 0.9f);
        check("it was too much: 72, and only once", r.load(fixed, false) && r.rows[1].rate == 71990, r.rows[1].rate);
        raced(r, rule::kSome, 100, 1.0f, 0.55f, 0.35f, 0.35f);
        check("...", !r.load(fixed, false) && r.rows[1].rate == 71990, r.rows[1].rate);
    }
    {   // the file
        rule a, b;
        const rule::screen s = {143981, 1, 0};
        const float w[3] = {0.31f, 0.36f, -1.0f};
        for (int i = 0; i < 77; i++) { a.rows[0].m.second(1.0f, w); a.rows[2].m.second(0.9f, w); }
        a.load(s, false);
        for (int i = 0; i < 30; i++) { a.rows[1].m.second(i % 3 ? 1.0f : 0.5f, w, 0.9f); a.menus.m.second(1.0f, w); }
        a.menu(s);
        char t[4096], v[4096];
        const size_t n = a.write(t, sizeof t, 7, 9);
        check("written", n > 100 && n < sizeof t, (double)n);
        check("read back the same", b.read(t, 7, 9) && b.write(v, sizeof v, 7, 9) == n && !strcmp(t, v), (double)n);
        rule c;
        check("another card: not taken", !c.read(t, 8, 9) && c.rows[0].rate == 0, 0);
        a.rows[2].failed = 143981;
        a.write(t, sizeof t, 7, 9);
        check("another build: what failed is forgotten", c.read(t, 7, 10) && c.rows[2].failed == 0 && c.rows[0].rate == a.rows[0].rate, c.rows[0].rate);
        int took = 0;
        for (int i = 0; i < 40000; i++) {
            strcpy(v, t);
            for (int k = 1 + (int)(s_rng() % 3); k > 0; k--) {
                const size_t at = s_rng() % n;
                if (s_rng() % 4 == 0) v[at] = 0; else v[at] = "0123456789 -x\n"[s_rng() % 14];
            }
            rule d;
            if (!d.read(v, 7, 9)) { if (d.rows[0].rate || d.rows[1].rate || d.rows[2].rate) took = -1000000; continue; }
            took++;
            for (const auto& r : d.rows)
                if (r.rate < 0 || r.rate > 1000000 || r.m.lost > r.m.raced || (r.rate && r.rate < 63000)) took = -1000000;
        }
        check("40000 damaged files: refused, or sound", took >= 0, took);
        check("a small buffer: nothing", a.write(t, 200, 7, 9) == 0, 0);
    }
    {   // computers of every kind, thirty races each, a load between them
        int runs = 0, late = 0, wrong = 0, high = 0, low = 0, exact = 0, most_moves = 0;
        double uneven = 0.0, seconds = 0.0;
        static const rule::screen screens[] = {{143981, 1, 0}, {164960, 1, 0}, {120000, 1, -1}, {240000, 1, 0}, {75000, 1, 0}, {99950, 1, 0},
                                               {143981, 1, 1}, {240000, 1, 1}, {120000, 1, 1}, {164960, 0, -1}};
        for (int i = 0; i < 6000; i++) {
            const auto between = [](double a, double b) { return a * pow(b / a, u()); };
            const pc p = {between(1.5, 14.0), 1.0 + 0.6 * u(), 0.05 + 0.2 * u(), between(1.5, 13.0), between(2.0, 13.0), 0.05 + 0.2 * u()};
            const rule::screen& s = screens[i % 10];
            rule r;
            const int best = holds(p, s);
            int before = 0, moves = 0, last_move = 0, now = 0, lost = 0, n = 0;
            for (int race = 0; race < 30; race++) {
                now = r.begin(rule::kMany, s);
                if (now != before) { moves++; last_move = race; }
                before = now;
                const double heavy = 0.95 + 0.1 * u();
                for (int k = 60 + (int)(s_rng() % 200); k > 0; k--) {
                    const second x = drive(p, now, heavy);
                    r.rows[rule::kMany].m.second(x.share, x.work, x.steps);
                    if (now) { seconds++; if (x.share < 0.965f) uneven++; if (race >= 15) { n++; lost += x.share < (s.any() ? 0.85f : 0.965f); } }
                }
                r.load(s, false);
            }
            runs++;
            most_moves = moves > most_moves ? moves : most_moves;
            if (last_move > 15) late++;
            if (n && lost * 4 > n) wrong++;
            const double e = best ? best : 60000, g = now ? now : 60000;
            if (g > e * 1.12) high++;
            else if (g < e * 0.62) low++;
            else exact++;
        }
        printf("  %d computers: %d near the best even rate, %d above it, %d far below it; %d still changed after 15 races, at most %d changes; %.1f %% of "
               "the seconds above 60 with lost pictures\n", runs, exact, high, low, late, most_moves, 100.0 * uneven / seconds);
        check("the rate is near the best", exact >= runs * 90 / 100, 100.0 * exact / runs);
        check("hardly ever far below it", low <= runs * 6 / 100, 100.0 * low / runs);
        check("it settles", late <= runs * 3 / 100 && most_moves <= 8, 100.0 * late / runs);
        check("what it settles on isn't uneven", wrong <= runs / 100, 100.0 * wrong / runs);
    }

    // ---- the driver ----
    remove("scratch/measured_rates.txt");
    const auto sec = [&](bool race, const pc& p, int rate) {       // one second of the game at the rate it was told
        const second x = drive(p, rate, 1.0);
        s_serial = rate ? 1 : 0;
        for (int i = 0; i < 60; i++) { s_us += 16667; gt5_autorate_beat(); }
        if (race) { s_pics += (unsigned)x.shown; s_stepped += 60; s_work += (unsigned long long)(x.work[2] * 1e6); }
        else s_mpics += (unsigned)x.shown;
        gt5_autorate_second(race, x.work[0], x.work[1]);
        return x;
    };
    const pc strong = {2.5, 1.3, 0.06, 2.8, 3.0, 0.1}, middle = {4.0, 1.2, 0.10, 6.0, 7.5, 0.08};
    bool moved = false;
    const auto race = [&](const pc& p, int cars, int seconds) {
        s_cars = cars;
        s_view = 0;
        gt5_autorate_beat();
        const int rate = s_race_set;
        for (int i = 0; i < seconds; i++) { sec(true, p, rate); moved = moved || s_race_set != rate; }
        s_view = 5000;
        gt5_autorate_beat();
        return rate;
    };
    const auto menus = [&](const pc& p, int seconds) { for (int i = 0; i < seconds; i++) sec(false, p, s_menu_set); return s_menu_set; };
    const auto now = [] { g_gt5_settings_gen = g_gt5_settings_gen + 1; };
    const pc menu_pc = {0.8, 1.2, 0.02, 2.0, 2.0, 0.1};
    check("the menus: 60 for a start", menus(menu_pc, 5) == 0, s_menu_set);
    check("... and the screen's rate after some seconds", menus(menu_pc, 20) == 144000, s_menu_set);
    check("the first race: 60, measured", race(strong, 1, 60) == 0, 0);
    check("a track loads: changes", gt5_autorate_load(false), 0);
    check("the second: 144", race(strong, 1, 60) == 144000, s_race_set);
    gt5_autorate_load(false);
    check("a full grid: 60 first, it is another kind", race(middle, 16, 60) == 0, s_race_set);
    gt5_autorate_load(false);
    check("then 72, which this screen shows evenly", race(middle, 16, 60) == 72000, s_race_set);
    gt5_autorate_load(false);
    check("and a time trial 144 again", race(strong, 2, 60) == 144000, s_race_set);
    check("Linux was asked about the screen once a race", s_looks == 5, s_looks);   // five races so far
    gt5_autorate_load(false);
    s_lan = 1;
    check("a LAN room, held twice: 144", race(strong, 1, 60) == 144000, s_race_set);
    check("a LAN room, full grid, held once: 60", race(middle, 12, 60) == 0, s_race_set);
    s_lan = 0;
    gt5_autorate_load(false);
    s_stop = 3;
    check("frame generation: 60", race(strong, 1, 60) == 0, s_race_set);
    s_stop = 1;
    {
        const int raced = s_rule.rows[rule::kFew].m.raced;
        check("the menus' 30 is still on when the race begins: 144 all the same", race(strong, 1, 30) == 144000, s_race_set);
        check("... and those seconds don't count", s_rule.rows[rule::kFew].m.raced == raced, raced);
    }
    s_stop = 0;
    s_cool = 1;
    check("Run cooler: 60", race(strong, 1, 60) == 0, s_race_set);
    s_cool = 0;
    gt5_autorate_load(false);
    check("over: 144, those races didn't count", race(strong, 1, 60) == 144000, s_race_set);
    gt5_autorate_load(false);
    g_gt5_rec_fps = [] { return s_rec; };
    s_rec = 60;
    check("a video at 60: not 144, not 72: 60", race(strong, 1, 60) == 0, s_race_set);
    s_mhz = 240000;
    s_rec = 0;
    const int at240 = race(strong, 1, 60);
    check("another screen, 240 Hz: 120 at once", at240 == 120000, at240);
    gt5_autorate_load(false);
    s_rec = 60;
    check("with a video there: 120 or 240", race(strong, 1, 60) % 60000 == 0 && s_race_set >= 120000, s_race_set);
    s_rec = 0;
    s_mhz = 144000;
    gt5_autorate_load(false);
    race(middle, 16, 60);
    gt5_autorate_load(false);
    s_follows = 1;
    race(middle, 16, 60);
    gt5_autorate_load(false);
    const int free_rate = race(middle, 16, 60);
    check("the screen follows: more than 72 on the full grid", free_rate > 72000 && free_rate < 144000, free_rate);
    s_follows = -1;
    check("not known for a while: as it was", race(middle, 16, 60) == free_rate, s_race_set);
    s_set["LD_RES_TARGET"] = "2160";
    s_view = 0; gt5_autorate_beat();
    const int in_race = s_race_set;
    now();
    for (int i = 0; i < 100; i++) { s_us += 16667; gt5_autorate_beat(); }
    check("a setting changed in the race: the rate stays", s_race_set == in_race && in_race == free_rate, s_race_set);
    s_view = 5000; gt5_autorate_beat();
    check("nothing changed while a race ran", !moved, 0);
    for (int i = 0; i < 100; i++) { s_us += 16667; gt5_autorate_beat(); }
    {   // the next session
        const std::string kept = s_file;
        mkdir("scratch", 0777);
        if (FILE* f = fopen("scratch/measured_rates.txt", "wb")) { fwrite(kept.data(), 1, kept.size(), f); fclose(f); }
        s_rule = rule();
        s_begun = false; s_seen_mhz = 0; s_seen_follows = -1; s_race_set = s_menu_set = 0;
        gt5_autorate_beat();
        check("the next session: the full grid as before, from the first race", race(middle, 16, 10) == free_rate, s_race_set);
        check("... the menus too", menus(menu_pc, 8) == 144000, s_menu_set);
    }
    s_auto = 0;
    s_race_set = -7;
    race(strong, 1, 5);
    check("a rate of the player's own: nothing is set", s_race_set == -7, s_race_set);
    s_auto = 1;
    s_mhz = 60000;
    check("a 60 Hz screen: 60", race(strong, 1, 60) == 0, s_race_set);
    s_mhz = 0;
    check("a screen nobody knows: 60", race(strong, 1, 60) == 0, s_race_set);
#ifndef _WIN32
    {
        const auto put = [](const char* dir, const char* file, const char* text) {
            mkdir("supply", 0777);
            mkdir((std::string("supply/") + dir).c_str(), 0777);
            if (FILE* f = fopen((std::string("supply/") + dir + "/" + file).c_str(), "wb")) { fputs(text, f); fclose(f); }
        };
        check("no batteries at all", gt5_autorate_battery("nowhere") == 0, 0);
        put("AC0", "type", "Mains\n"); put("AC0", "online", "0\n");
        put("hidpp0", "type", "Battery\n"); put("hidpp0", "scope", "Device\n"); put("hidpp0", "status", "Discharging\n");
        check("a mouse's battery doesn't count", gt5_autorate_battery("supply") == 0, 0);
        put("BAT0", "type", "Battery\n"); put("BAT0", "status", "Charging\n");
        check("a laptop that is plugged in", gt5_autorate_battery("supply") == 0, 0);
        put("BAT0", "status", "Discharging\n");
        check("... and one that isn't", gt5_autorate_battery("supply") == 1, 1);
    }
#endif
    printf("%s (%d checks)\n", s_bad ? "FAILED" : "all ok", s_n);
    return s_bad ? 1 : 0;
}
