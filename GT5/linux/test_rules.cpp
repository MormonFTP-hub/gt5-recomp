// test_rules.cpp - race rules from mods without the game: the language (src/gt5_rules.h), and what runs them (src/gt5_rules.cpp) on a race that is
// made up here. Build: g++ -std=c++20 -I../src test_rules.cpp ../src/gt5_rules.cpp   (It works in a folder of its own, test_rules_tmp.)
// Exit 0 = all right.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <chrono>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#include "gt5_newrace.h"
#include "gt5_racerules.h"
#include "gt5_rewind.h"
#include "gt5_rules.h"

static int s_bad, s_all;
static void ok(bool good, const std::string& what) { s_all++; if (!good) { s_bad++; printf("  WRONG %s\n", what.c_str()); } }

// ---- the port around it ----
static int s_mode, s_replay, s_career, s_back, s_wound, s_wants, s_mirror, s_nohud;
static float s_power = 1.0f, s_kilos, s_turn;
static std::string s_lang = "en", s_said, s_warned;
static unsigned s_said_ms;
static void (*s_save)(void*);
static void (*s_load)(const void*);
static uint32_t s_size;
extern "C" {
size_t gt5_setting_str(const char* key, char* out, size_t n) { snprintf(out, n, "%s", !strcmp(key, "PS3_LANG") ? s_lang.c_str() : ""); return strlen(out); }
void gt5_menu_notice(int slot, const char* en, const char*, unsigned ms) { if (slot == 3) { s_said = en + 1; s_said_ms = ms; } else s_warned = en; }
void gt5_telemetry_refresh_wants(void) { s_wants++; }
void ps3_host_language(char* out, size_t n) { snprintf(out, n, "en"); }
int rsx_replay_on(void) { return s_replay; }
int gt5_career_race(void) { return s_career; }
int gt5_event_mode(void) { return s_mode; }
int gt5_rewind_going(void) { return s_back; }
int gt5_rewound_now(void) { return s_wound; }
int gt5_rewind_part(const char*, uint32_t size, void (*save)(void*), void (*load)(const void*)) { s_size = size; s_save = save; s_load = load; return 1; }
int gt5_rewind_part_moves(const char*, void (*)(void*, uint32_t (*)(uint32_t))) { return 1; }
void gt5_effects_rules(const Gt5ChatRace*, float power, float kilos, float turn, int mirror, int nohud) { s_power = power; s_kilos = kilos; s_turn = turn; s_mirror = mirror; s_nohud = nohud; }
}

// ---- the language ----
static double one(const std::string& expr, const rules::Values& v = rules::Values())       // what a line of it comes to
{
    const rules::Program p = rules::read("let x = 0\nalways\n  x = " + expr + "\n");
    if (!p.good()) { printf("  WRONG \"%s\": %s\n", expr.c_str(), p.error.c_str()); s_bad++; return NAN; }
    rules::State s;
    rules::Race r(p, s, v);
    r.begin(nullptr, 1);
    r.drive(nullptr);
    return s.var[0];
}
static void is(const std::string& expr, double want, const rules::Values& v = rules::Values()) { const double g = one(expr, v); ok(fabs(g - want) < 1e-6, expr + " = " + std::to_string(want) + ", not " + std::to_string(g)); }
static void wrong(const std::string& text, const std::string& says)
{
    const rules::Program p = rules::read(text);
    ok(!p.good() && p.error.find(says) != std::string::npos, "\"" + text.substr(0, 60) + "\": " + (p.good() ? "taken" : p.error) + ", not " + says);
}

static void language()
{
    rules::Values v;
    v.v[rules::SPEED] = 90; v.v[rules::LAP] = 2; v.v[rules::PLACE] = 1; v.v[rules::DT] = 0.5;
    is("1 + 2 * 3", 7); is("(1 + 2) * 3", 9); is("10 - 2 - 3", 5); is("8 / 2 / 2", 2); is("-3 * -2", 6); is("2 - -1", 3); is("7 / 0", 0); is("mod(7, 0)", 0);
    is("mod(7, 4)", 3); is("min(2, 3) + max(2, 3)", 5); is("abs(-2.5)", 2.5); is("round(2.5)", 3); is("floor(-0.5)", -1); is("sqrt(9)", 3); is("sqrt(-1)", 0);
    is("speed", 90, v); is("speed > 80 and lap == 2", 1, v); is("speed > 80 and lap = 3", 0, v); is("speed > 100 or place == 1", 1, v); is("not speed > 100", 1, v);
    is("not 0 and 0", 0); is("1 or 0 and 0", 1); is("3 != 3", 0); is("2 <= 2", 1); is("2 >= 3", 0); is("60 mph", 96.56064); is("100 km/h + 5", 105); is("30%", 30); is("5 s", 5); is("10 kg", 10);
    is("100 lb", 45.359237); is(".5 + 0.25", 0.75); is("999999999999999 * 999999999999999", 0);
    for (int i = 0; i < 50; i++) { const double r = one("random(3, 5)"); ok(r >= 3 && r < 5, "random(3, 5)"); }

    wrong("", "no rule"); wrong("# only words\n", "no rule"); wrong("when sped > 3\n  say \"a\"\n", "line 1: \"sped\" isn't known (speed?)");
    wrong("start\n  bombs = 3\n", "let bombs = 0"); wrong("start\n  speed = 3\n", "can't be set"); wrong("let speed = 3\n", "name of the game's"); wrong("let if = 3\n", "can't be a name");
    wrong("let a = 1\nlet a = 2\n", "twice"); wrong("start\nsay \"x\"\n", "nothing stands below"); wrong("  start\n", "below nothing"); wrong("start\n  say \"x\"\n    say \"y\"\n", "line 3");
    wrong("start\n  say \"x\n", "missing at the end"); wrong("start\n  say x\n", "words in"); wrong("start\n  say \"{sped}\"\n", "speed?"); wrong("start\n  say \"{speed\"\n", "} is missing");
    wrong("start\n  say \"{speed:9}\"\n", "after :"); wrong("start\n  power 20 for\n", "something is missing"); wrong("start\n  power 20 20\n", "too much"); wrong("start\n  explode\n", "isn't something a rule can do");
    wrong("when speed >\n  say \"x\"\n", "missing at the end"); wrong("when (speed > 3\n  say \"x\"\n", ") is missing"); wrong("when speed > 3 for\n  say \"x\"\n", "missing at the end"); wrong("while 1\n  say \"x\"\n", "isn't understood");
    wrong("start\n  else\n", "isn't something"); wrong("start\n  if 1\n  say \"x\"\n", "nothing stands below"); wrong("start\n  view 3 $\n", "too much"); wrong("start\n  power min(1)\n", "two numbers");
    { std::string t = "start\n  power "; for (int i = 0; i < 300; i++) t += "1+"; wrong(t + "1\n", "too much in one line"); }
    { std::string t = "start\n  power "; for (int i = 0; i < 100; i++) t += "("; wrong(t + "1\n", "too many brackets"); }
    { std::string t = "start\n"; for (int i = 1; i < 60; i++) t += std::string((size_t)i * 2, ' ') + "if 1\n"; wrong(t + std::string(120, ' ') + "say \"x\"\n", "too far in"); }
    { std::string t; for (int i = 0; i < 70; i++) t += "let v" + std::to_string(i) + " = 0\n"; wrong(t, "too many names"); }
    { std::string t; for (int i = 0; i < 70; i++) t += "start\n  say \"x\"\n"; wrong(t, "too many rules"); }
    { std::string t = "start\n"; for (int i = 0; i < 2000; i++) t += "  say \"x\"\n"; wrong(t, "too long"); }
    wrong(std::string(70000, '#'), "too long"); wrong("start\n  say \"" + std::string(400, 'a') + "\"\n", "too long"); wrong(std::string("start\n  say \"a\x01\"\n"), "can't be shown");

    // Windows' line ends, a tab, words behind #, an empty line, the mark at a file's start
    ok(rules::read("\xEF\xBB\xBFlet a = 1 # one\r\n\r\nstart\r\n\ta = 2\t# two\r\n\t# nothing\r\n    a = 3\r\n").good(), "line ends and tabs");
}

// A program on a race driven step by step.
struct Run {
    rules::Program p; rules::State s; rules::Values v; std::vector<rules::Said> said;
    explicit Run(const std::string& t) : p(rules::read(t)) { if (!p.good()) { printf("  WRONG %s\n", p.error.c_str()); s_bad++; } rules::Race(p, s, v).begin(nullptr, 7); v.v[rules::DT] = 0.1; }
    void go(double seconds) { for (int i = 0; i < (int)(seconds * 10.0 + 0.5); i++) rules::Race(p, s, v).drive(&said); }
    double var(const char* n) const { for (size_t i = 0; i < p.var.size(); i++) if (p.var[i] == n) return s.var[i]; return NAN; }
    rules::Effect now() const { rules::Effect e; rules::State c = s; rules::Race(p, c, v).effect(&e); return e; }
};

static void running()
{
    {
        Run r("let armed = 0\nstart\n  say \"Stay above {50 * 2} km/h\" for 6\nwhen speed > 100\n  armed = 1\nwhen armed and speed < 100 for 2\n  armed = 0\n  power 20 for 6\n  say \"Too slow: {speed:0}\"\n");
        r.go(1.0);
        ok(r.said.size() == 1 && r.said[0].text == "Stay above 100 km/h" && r.said[0].seconds == 6.0, "said at the start, once");
        r.v.v[rules::SPEED] = 120; r.go(1.0);
        ok(r.var("armed") == 1 && r.now().power == 1.0, "armed");
        r.v.v[rules::SPEED] = 90.4; r.go(1.0); r.v.v[rules::SPEED] = 101; r.go(0.5); r.v.v[rules::SPEED] = 90.4; r.go(1.5);
        ok(r.now().power == 1.0, "two short times below aren't one long one");
        r.go(1.0);
        ok(r.now().power == 0.2 && r.said.size() == 2 && r.said[1].text == "Too slow: 90", "two seconds below: the power goes");
        r.go(4.0); ok(r.now().power == 0.2, ".. for a while"); r.go(2.0); ok(r.now().power == 1.0, ".. and comes back");
        r.go(5.0); ok(r.said.size() == 2, "and not again before it is armed again");
    }
    {
        Run r("let n = 0\nlet t = 0\nevery 2\n  n = n + 1\nalways\n  t = t + dt\n  if t > 5\n    weight 100\n    if n > 3\n      weight 0\n  else\n    view 90 for 1\n");
        r.go(1.9); ok(r.var("n") == 0, "every: not at once"); r.go(3.0); ok(r.var("n") == 2 && fabs(r.now().turn - 1.5707963) < 1e-4, "every two seconds");
        r.go(1.0); ok(r.now().kilos == 100, "a weight that stays"); r.go(3.0); ok(r.now().kilos == 0 && r.var("n") == 4, "taken off again");
        ok(fabs(r.var("t") - 8.9) < 1e-6, "the time added up");
    }
    {
        Run r("start\n  power 900\n  weight -9000\n  view 100000\n  mirror for 3\n  nohud\n");
        r.go(1.0);
        const rules::Effect e = r.now();
        ok(e.power == 2.0 && e.kilos == -300 && fabs(e.turn - 3.14159265) < 1e-4 && e.mirror && e.nohud, "no further than the limits");
        r.go(3.0); ok(!r.now().mirror && r.now().nohud, "the mirror ends, the other stays");
        r.v.v[rules::FINISHED] = 1; r.go(0.1); const rules::Effect f = r.now();
        ok(f.power == 1.0 && f.kilos == 0 && f.turn == 0 && !f.nohud, "nothing is left after the finish");
    }
    {
        Run r("let a = 3\nlet b = a * 2\nshow \"Left {a}\" b if lap > 1\nshow \"Best\" time best_lap\nshow \"Only words\"\nstart\n  nohud off\n");
        std::string n, x;
        r.go(0.1); r.v.v[rules::BEST_LAP] = 83.4567;
        rules::Race q(r.p, r.s, r.v);
        ok(!q.show(0, &n, &x), "a line that isn't due"); r.v.v[rules::LAP] = 2;
        ok(q.show(0, &n, &x) && n == "Left 3" && x == "6", "a line"); ok(q.show(1, &n, &x) && n == "Best" && x == "1:23.457", "a time: " + x); ok(q.show(2, &n, &x) && x.empty(), "only words");
    }
    ok(rules::Race::number(-0.04, 1) == "0.0" && rules::Race::number(2.26, -1) == "2.3" && rules::Race::number(4, -1) == "4" && rules::Race::number(-1.5, 9) == "-1.500" && rules::Race::number(59.9996, 9) == "1:00.000", "numbers");
    // whatever stands in a file: it is taken or turned down, and what is taken runs
    const char* part[] = {"when ", "start\n", "  ", "    ", "say ", "\"a {speed}\"", " for ", "3", "if ", "else", "\n", "(", ")", "+", "speed", "let a = ", "a = ", "a", "power ", ",", "min(", "always\n", "every ", "and ", "\"", "{", "#", "-", "show ", "\xFF", "\t"};
    uint32_t rnd = 12345;
    int taken = 0;
    for (int i = 0; i < 60000; i++) {
        std::string t = i % 2 ? "let a = 1\nstart\n  a = 2\n" : "";
        for (int k = 0; k < 12; k++) { rnd = rnd * 1664525u + 1013904223u; t += part[(rnd >> 16) % (sizeof part / sizeof part[0])]; }
        const rules::Program p = rules::read(t);
        if (!p.good()) { if (p.error.empty()) ok(false, "turned down without a word"); continue; }
        taken++;
        rules::State s; rules::Values v; std::vector<rules::Said> said; std::string n, x;
        v.v[rules::DT] = 0.1; v.v[rules::SPEED] = NAN;
        rules::Race r(p, s, v);
        r.begin(nullptr, (uint32_t)i);
        for (int k = 0; k < 5; k++) r.drive(&said);
        for (size_t k = 0; k < p.show.size(); k++) r.show(k, &n, &x);
        rules::Effect e; r.effect(&e);
        if (!(e.power >= 0.0 && e.power <= 2.0 && e.kilos >= -300.0 && e.kilos <= 1000.0 && fabs(e.turn) < 3.2)) ok(false, "an effect beyond its limits: " + t);
    }
    ok(taken > 200, "60000 files of nonsense, " + std::to_string(taken) + " of them fit to run");
}

// ---- another race, or this one ----
static void races()
{
    Gt5NewRace r;
    ok(r.look(0, 1, 100, false), "the first"); ok(!r.look(1, 1, 1100, false), "goes on");
    ok(!r.look(60, 1, 60000, false) && !r.look(60.02, 1, 5, false) && !r.look(60.04, 2, 25, false) && !r.look(62, 2, 2000, false), "the line: the clock first, then the lap");
    ok(!r.look(120, 3, 60000, false) && !r.look(120.02, 3, 5, false) && !r.look(121.5, 3, 1500, false), "the line: the lap first, then the clock");
    ok(!r.look(150, 3, 30000, false) && !r.look(150.1, 3, 10, false) && !r.look(150.4, 3, 300, false) && r.look(150.7, 3, 600, false) && !r.look(151, 3, 900, false), "started again in the same lap");
    ok(r.look(160, 1, 0, false), "started again"); ok(!r.look(220, 1, 60000, true) && !r.look(221, 1, 60000, true) && r.look(230, 1, 60500, false), "the next after a finish");
}

// ---- the whole of it ----
static void put(const char* path, const std::string& t) { FILE* f = fopen(path, "wb"); if (f) { fwrite(t.data(), 1, t.size(), f); fclose(f); } }
static std::string got(const char* path) { std::string t; if (FILE* f = fopen(path, "rb")) { char b[512]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) t.append(b, n); fclose(f); } return t; }
static void nap(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

static void whole()
{
    namespace fs = std::filesystem;
    std::error_code e;
    fs::remove_all("test_rules_tmp", e);
    fs::create_directories("test_rules_tmp/mods/one", e); fs::create_directories("test_rules_tmp/mods/two", e); fs::create_directories("test_rules_tmp/mods/off", e); fs::create_directories("test_rules_tmp/mods/bad", e);
    fs::current_path("test_rules_tmp");
    put("mods/one/mod.json", "{\"title\": \"One\", \"default\": true}");
    put("mods/one/rules.txt", "keep best = 0\nshow \"Best\" best\nstart\n  say \"Go\"\nwhen speed > 50\n  power 50\n  best = max(best, speed)\nwhen touched\n  say \"Hit\"\nwhen off_road\n  say \"Off\"\nwhen ahead < 20\n  say \"Close\"\nwhen finished\n  say \"End\"\n");
    put("mods/one/texts.txt", "Go | \xE8\xB5\xB0 | Vamos | Vai | Partez | Via | Los | \xD0\x92\xD0\xBF\xD0\xB5\xD1\x80\xD1\x91\xD0\xB4\nHit | | | | | | Autsch {sped}\n");
    put("mods/two/mod.json", "{\"title\": \"Two\", \"default\": true}"); put("mods/two/rules.txt", "start\n  power 50 for 100\n  weight 50\n");
    put("mods/off/mod.json", "{\"title\": \"Off\", \"default\": false}"); put("mods/off/rules.txt", "start\n  weight 500\n");
    put("mods/bad/mod.json", "{\"title\": \"Bad\", \"default\": true}"); put("mods/bad/rules.txt", "start\n  bang\n");
    s_lang = "de";
    gt5_rules_start();
    ok(gt5_rules_wanted() && gt5_rules_reads_cars() && !gt5_rules_reads_tyres(), "on, and what it reads");
    Gt5CarState st; memset(&st, 0, sizeof st);
    st.valid = GT5T_CAR | GT5T_LAP | GT5T_POSITION | GT5T_VELOCITY; st.lap = 1;
    Gt5ChatRace r = {0x1000, 0, 0, 0};
    Gt5RulesLook l; memset(&l, 0, sizeof l);
    st.vel[0] = 20.0f;
    l.wheels = l.near_ok = 1; l.ahead = l.behind = l.nearest = 9999.0f;
    for (int i = 0; i < 4; i++) { l.grip[i] = 1.0f; l.load[i] = 3000.0f; }
    const auto go = [&](int n) { for (int i = 0; i < n; i++) { nap(17); st.lap_time_ms += 17; gt5_rules_update(&st, &r, &l); gt5_rules_frame(); } };
    go(5); ok(s_said.empty(), "nothing before the start"); l.hands = 1;
    go(3); ok(s_said == "Los" && s_said_ms == 4000 && s_power == 0.5f && s_kilos == 50.0f, "the start, in German, and the second mod: " + s_said);
    ok(s_warned.find("Bad, line 2") == 0, "the bad one says where: " + s_warned);
    st.speed_ms = 20.0f; go(3); ok(s_power == 0.25f, "both take power");
    l.ahead = 10.0f; go(2); ok(s_said == "Close", "a car ahead");
    st.vel[0] = 5.0f; go(2); ok(s_said == "Hit", "a hit, with a slip in its translation: " + s_said);
    for (float& g : l.grip) g = 0.4f; go(25); ok(s_said == "Off", "beside the road"); for (float& g : l.grip) g = 1.0f;
    Gt5RulesShow w; ok(gt5_rules_read(&w) && w.rows == 1 && !strcmp(w.name[0], "Best") && !strcmp(w.num[0], "72"), "the line over the race");
    // wound back
    std::vector<char> then(s_size); s_save(then.data()); go(3); s_back = 1; go(2); ok(s_power == 1.0f && s_kilos == 0.0f, "nothing on the car while it goes back"); s_load(then.data()); s_back = 0; go(2); ok(s_power == 0.25f, ".. and all again after it");
    nap(400); gt5_rules_frame(); ok(s_power == 1.0f && !gt5_rules_read(&w), "a pause takes it off"); go(2); ok(s_power == 0.25f, ".. and it comes back");
    // saved in the middle of the race
    nap(1100); put("mods/two/rules.txt", "start\n  weight 70\n  say \"New\"\n"); fs::last_write_time("mods/two/rules.txt", fs::file_time_type::clock::now() + std::chrono::seconds(5), e); go(3);
    ok(s_kilos == 70.0f && s_power == 0.5f && s_said == "New" && s_wants > 0, "a file saved in the race");
    st.finished = 1; go(2); ok(s_said == "End" && s_power == 1.0f && s_kilos == 0.0f, "the finish"); nap(100);
    ok(got("rules/one.txt") == "best = 72\r\n", "what is kept: " + got("rules/one.txt"));
    // the next race
    st.finished = 0; st.lap = 1; st.lap_time_ms = 0; st.speed_ms = 0; l.ahead = 9999.0f; s_said.clear(); go(2);
    ok(s_said == "New" && gt5_rules_read(&w) && !strcmp(w.num[0], "72"), "the next race knows it");
    s_wound = 1; st.speed_ms = 30.0f; go(2); st.finished = 1; go(2); nap(100); ok(got("rules/one.txt") == "best = 72\r\n", "a race that was wound back keeps nothing"); s_wound = 0;
    for (int k = 0; k < 5; k++) {                                              // where there are no rules
        st.finished = 0; st.lap = 1; st.lap_time_ms = 0; s_said.clear(); s_power = 1.0f; r.online = k == 0; s_replay = k == 1; s_career = k == 2; r.type = k == 3 ? 4 : 0; s_mode = k == 4 ? 2 : 0;
        go(3); ok(s_said.empty() && s_power == 1.0f && !gt5_rules_read(&w), "none online, in a replay, in a career race, in other events, in a licence test of the game: " + std::to_string(k));
    }
    s_mode = 4; s_said.clear(); st.lap_time_ms = 0; go(3); ok(s_said == "New", "in a race of the game's career: yes"); s_mode = 0;
    fs::current_path("..");
    fs::remove_all("test_rules_tmp", e);
}

// ---- the ones that come with the port (RULES_MODS: their folder) ----
#ifdef RULES_MODS
static std::string file_of(const std::string& name, const char* file) { return got((std::string(RULES_MODS) + "/rules-" + name + "/" + file).c_str()); }
static void shipped()
{
    int found = 0;
    for (const auto& d : std::filesystem::directory_iterator(RULES_MODS)) {
        const std::string name = d.path().filename().string();
        if (name.compare(0, 6, "rules-")) continue;
        found++;
        const std::string t = file_of(name.substr(6), "rules.txt"), w = file_of(name.substr(6), "texts.txt");
        std::vector<std::vector<std::string>> row;
        for (size_t b = 0; b < w.size();) {
            const size_t e = std::min(w.find('\n', b), w.size());
            std::string l = w.substr(b, e - b);
            b = e + 1;
            row.emplace_back();
            for (size_t at = 0; ; ) { const size_t c = l.find(" | ", at); row.back().push_back(l.substr(at, c == std::string::npos ? c : c - at)); if (c == std::string::npos) break; at = c + 3; }
            ok(row.back().size() == 8, name + ": a line of texts.txt with all eight languages: " + l);
        }
        const auto numbers = [](const rules::Program& p) { size_t n = 0; for (const auto& k : p.words) for (const auto& i : k) n += i.expr >= 0; return n; };
        const rules::Program en = rules::read(t);
        ok(en.good(), name + ": " + en.error);
        for (size_t lang = 1; lang < 8; lang++) {
            std::string none;
            const rules::Program p = rules::read(t, [&](const std::string& s) { for (const auto& r : row) if (r.size() == 8 && r[0] == s) return r[lang]; none = s; return s; });
            ok(p.good() && none.empty() && numbers(p) == numbers(en), name + ", language " + std::to_string(lang) + ": " + p.error + none);
            for (const auto& k : p.words) for (const auto& i : k) if (i.text.find('{') != std::string::npos) ok(false, name + ": a number that isn't filled in");
        }
    }
    ok(found >= 8, "the rules that come with the port");
    {   // the guide: its example works, and it names all there is
        const std::string doc = got(RULES_MODS "/../../docs/RACE-RULES.md");
        const size_t b = doc.find("```\n#"), e = doc.find("\n```", b);
        const rules::Program p = b == std::string::npos ? rules::read("") : rules::read(doc.substr(b + 4, e - b - 3));
        ok(p.good() && p.block.size() == 3, "the example of docs/RACE-RULES.md: " + p.error);
        for (const char* v : rules::kValue) ok(doc.find(std::string("`") + v + "`") != std::string::npos || doc.find(std::string("`") + v + " ") != std::string::npos, std::string("docs/RACE-RULES.md names ") + v);
        for (const auto& d : rules::kDoes) ok(doc.find(std::string("| `") + d.name) != std::string::npos, std::string("docs/RACE-RULES.md names ") + d.name);
    }
    {
        Run r(file_of("speed", "rules.txt")); r.v.v[rules::LAP] = 1;
        for (int i = 0; i <= 20; i++) { r.v.v[rules::SPEED] = i * 10; r.go(0.5); }
        ok(r.said.size() == 1 && r.var("limit") == 46, "speed: armed on the way up to 200"); r.v.v[rules::SPEED] = 40; r.go(0.5); ok(r.now().power == 1.0, "speed: half a second is forgiven");
        r.go(1.0); ok(r.now().power == 0.25, "speed: too slow"); r.go(9.0); ok(r.now().power == 1.0 && r.said.size() == 2, "speed: over"); r.v.v[rules::SPEED] = 100; r.go(1.0); ok(r.var("armed") == 1, "speed: and again");
    }
    { Run r(file_of("road", "rules.txt")); r.go(1.0); r.v.v[rules::OFF_ROAD] = 1; r.go(3.0); ok(r.now().power == 0.4 && r.var("times") == 1, "road: off it"); r.v.v[rules::OFF_ROAD] = 0; r.go(2.0); ok(r.now().power == 1.0, "road: back"); }
    {
        Run r(file_of("strict", "rules.txt")); double* v = r.v.v; double t = 0;
        const auto on = [&](double s) { for (double end = t + s; t < end - 1e-9; t += 0.1) { v[rules::RACE_TIME] = t; r.go(0.1); } };
        v[rules::TOUCHED] = 1; on(4.0); ok(r.var("strikes") == 0, "strict: the crowd at the start is free"); v[rules::TOUCHED] = 0; on(4.0);
        v[rules::TOUCHED] = 1; on(1.0); ok(r.var("strikes") == 1 && r.now().power == 0.3, "strict: a hit"); v[rules::TOUCHED] = 0; on(5.5); ok(r.now().power == 1.0, "strict: over");
        v[rules::OFF_ROAD] = 1; on(4.5); ok(r.var("strikes") == 2, "strict: one trip off the road is one strike"); v[rules::OFF_ROAD] = 0; on(3.0);
        v[rules::OFF_ROAD] = 1; on(20.0); ok(r.var("strikes") == 3 && r.var("out") == 1 && r.now().power == 0.15 && r.said.size() == 4, "strict: out, and it stays so");
    }
    { Run r(file_of("ballast", "rules.txt")); r.v.v[rules::CARS] = 12; r.v.v[rules::PLACE] = 12; r.go(0.1); ok(r.now().kilos == 0, "ballast: last"); r.v.v[rules::PLACE] = 1; r.go(0.1); ok(r.now().kilos == 165, "ballast: first"); }
    for (int place = 10; place <= 11; place++) {
        Run r(file_of("knockout", "rules.txt")); double* v = r.v.v; v[rules::CARS] = 12; v[rules::LAPS] = 5; v[rules::LAP] = 1; v[rules::PLACE] = place; r.go(5.0);
        ok(r.var("safe") == 10 && r.said.empty(), "knockout: ten go on"); v[rules::LAP] = 2; r.go(1.0);
        ok(r.said.size() == 1 && r.var("out") == (place == 11) && r.now().power == (place == 11 ? 0.3 : 1.0), "knockout: place " + std::to_string(place));
        v[rules::PLACE] = 1; v[rules::LAP] = 5; r.go(1.0); ok(r.var("safe") == 1, "knockout: the last lap");
    }
    { Run r(file_of("knockout", "rules.txt")); r.v.v[rules::LAPS] = 1; r.v.v[rules::CARS] = 12; r.v.v[rules::PLACE] = 12; r.v.v[rules::LAP] = 1; r.go(1.0); r.v.v[rules::LAP] = 2; r.go(1.0); ok(r.said.size() == 1 && r.now().power == 1.0, "knockout: one lap is too few"); }
    {
        Run r(file_of("lap", "rules.txt")); double& l = r.v.v[rules::LAST_LAP]; r.go(1.0); l = 100; r.go(1.0); ok(r.var("goal") == 100 && r.said.empty(), "lap: the first sets it"); l = 104; r.go(1.0); ok(fabs(r.var("spare") - 1) < 1e-9 && r.said[0].text == "1.0 s to spare", "lap: four slower");
        l = 98; r.go(1.0); ok(r.var("goal") == 98 && r.var("spare") == 3, "lap: two faster"); l = 102; r.go(1.0); ok(r.var("out") == 1 && r.now().power == 0.3, "lap: out of time");
    }
    { Run r(file_of("slipstream", "rules.txt")); double* v = r.v.v; v[rules::AHEAD] = 9999; v[rules::SPEED] = 150; r.go(5.0); ok(r.var("full") == 0, "slipstream: nobody ahead"); v[rules::AHEAD] = 12; r.go(3.5); ok(r.now().power == 1.0, "slipstream: not yet"); r.go(1.0); ok(r.now().power == 1.4, "slipstream: now"); }
    {
        Run r(file_of("surprise", "rules.txt"));
        std::string was;
        int n = 0;
        bool other = true, there = true;
        for (int i = 0; i < 1650; i++) {
            r.said.clear();
            r.go(1.0);
            if (r.said.empty()) continue;
            const rules::Effect e = r.now();
            n++;
            other = other && r.said[0].text != was;
            there = there && (e.power != 1.0 || e.kilos != 0.0 || e.turn != 0.0 || e.mirror || e.nohud);
            was = r.said[0].text;
        }
        ok(n >= 40 && n <= 42 && other && there, "surprise: another one every 40 seconds");
    }
}
#endif

int main()
{
#ifdef _WIN32
    _putenv("GT5_LAN=");
#endif
    language();
    running();
    races();
    whole();
#ifdef RULES_MODS
    shipped();
#endif
    printf("rules: %d of %d wrong\n", s_bad, s_all);
    return s_bad ? 1 : 0;
}
