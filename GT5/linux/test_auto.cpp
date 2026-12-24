// test_auto.cpp - what is on Automatic (gt5_auto.h and gt5_auto.cpp) without the game: single decisions, made-up computers over
// many races, what is kept between sessions, the place where a track's loading starts on a real executable, and the driver with a
// clock of its own: settings, loads, races, menus, a battery, a LAN room, frame generation, the recorder, another screen. It works in
// a folder of its own (scratch/measured_pc.txt). wip_v0102/deck1221/def/rate/auto_sim.cpp plays whole careers.
// Build: clang++ -std=c++17 -I../src -I<runtime>/libs/video -I<runtime>/runtime/ppu -I<runtime>/include test_auto.cpp ../src/gt5_find.cpp
// test_function_table.o (test_function_table.c, as C); run: test_auto [EBOOT.elf]. Exit 0 = all right.
#include "../src/gt5_auto.cpp"

#include <map>
#include <random>
#include <vector>
#ifndef _WIN32
#include <unistd.h>
#endif

typedef gt5_auto_measure::one one;
static int s_bad, s_n;
static void check(const char* what, bool ok, double got)
{
    s_n++;
    if (!ok) s_bad++;
    printf("  %s %s (%.6g)\n", ok ? "ok   " : "WRONG", what, got);
}

// ---- the game and the runtime, by hand ---------------------------------------------------------------------------------
static std::map<std::string, std::string> s_set;
static unsigned long long s_us = 5000000, s_work;
static long long s_view = -1;
static int s_cars = 1, s_cool, s_fast, s_stop, s_mhz = 144000, s_sync = 1, s_follows = -1, s_lan, s_looks, s_rec, s_race_set, s_menu_set, s_vulkan, s_gov;
static int s_asked = 3, s_card_shared, s_lines_set, s_guess = 1080, s_window = 1080, s_exact_set = -1, s_sh = -1, s_re = -1;
static unsigned s_card_mb = 8000, s_pics, s_stepped, s_mpics, s_serial;
static float s_part, s_part_seen;
static std::map<uint64_t, void (*)(ppu_context*)> s_fn;
static void (*s_on)(void);
extern "C" {
unsigned char* vm_base;
PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
void test_function_table_add(uint64_t addr, void (*func)(void*));   // test_function_table.c
void ppu_register_function(uint64_t at, void (*fn)(ppu_context*)) { s_fn[at] = fn; }
void ps3_on_loaded(void (*fn)(void)) { s_on = fn; }
volatile unsigned g_gt5_settings_gen = 1;
size_t gt5_setting_str(const char* k, char* out, size_t n) { return (size_t)snprintf(out, n, "%s", s_set[k].c_str()); }
int gt5_setting_is(const char* k, const char* v) { return s_set[k] == v; }
double gt5_setting_float(const char* k, double d) { return s_set[k].empty() ? d : atof(s_set[k].c_str()); }
int gt5_cool_level(void) { return s_cool; }
unsigned long long ps3_qpc_us(void) { return s_us; }
unsigned cellGcm_refresh_us(void) { return 16683; }
int cellGcm_fast_beat_on(void) { return s_fast; }
long long gt5_race_view_age_ms(void) { return s_view; }
int gt5_race_cars(void) { return s_cars; }
int gt5_governor_step(void) { return s_gov; }
unsigned gt5_highfps_serial(void) { return s_serial; }
void gt5_highfps_work_read(unsigned long long* us, unsigned* p, unsigned* s, unsigned* m) { *us = s_work; *p = s_pics; *s = s_stepped; *m = s_mpics; }
int rsx_draw_engine_enabled(void) { return s_vulkan; }
int rsx_refl_choice(const char* v) { return !*v || !strcmp(v, "auto") ? 0 : atoi(v) >= 4 ? 4 : atoi(v) >= 2 ? 2 : 1; }
void rsx_auto_quality_set(int a, int b) { s_sh = a; s_re = b; }
int rsx_auto_quality_asked(void) { return s_asked; }
int rsx_auto_shadows(void) { s_asked |= 1; return 1; }
int rsx_auto_reflections(void) { s_asked |= 2; return 1; }
void (*g_rsx_auto_tell)(void);
int rsx_auto_res_on(void) { return s_set["LD_RES_TARGET"] == "auto" ? 1 : s_set["LD_RES_TARGET"].empty() ? 2 : 0; }
int rsx_auto_res_most(void) { return s_lines_set ? s_lines_set : rsx_auto_res_on() == 2 ? 1080 : s_guess; }
int rsx_auto_res_window(void) { return s_window; }
int rsx_auto_res_top(void) { return rsx_auto_res_on() == 2 ? 1080 : s_window; }
void rsx_auto_res_set(int l) { s_lines_set = l; }
int rsx_card_known(char* n, size_t c, unsigned* mb, int* shared) { if (n) snprintf(n, c, "a card"); if (mb) *mb = s_card_mb; if (shared) *shared = s_card_shared; return 1; }
void rsx_full_size_set(int r) { s_exact_set = r; }
void rsx_full_size_seen(float s) { s_part_seen = s; }
float rsx_full_size_share(void) { return s_part; }
int rsx_high_rate_auto(void) { return s_set["GT5_SPEED"].empty(); }
int rsx_high_rate_chosen(void) { return s_set["GT5_SPEED"] == "max" ? -1 : atoi(s_set["GT5_SPEED"].c_str()) > 60 ? atoi(s_set["GT5_SPEED"].c_str()) * 1000 : 0; }
void rsx_high_rate_auto_set(int a, int b) { s_race_set = a; s_menu_set = b; }
int rsx_high_rate_stop(void) { return s_stop; }
void rsx_high_rate_screen_read(int* a, int* b, int* c) { *a = s_mhz; *b = s_sync; *c = s_follows; }
void rsx_screen_follows_look(void) { s_looks++; }
int rsx_frame_rate_net_talks(void) { return s_lan; }
}

// ---- a made-up computer ------------------------------------------------------------------------------------------------
struct pc {
    double card, cool;             // ms a picture at 1080 lines; how much longer it takes at an idle card's clocks
    double steps, thread, loop;    // the busiest thread: its share for the race's 60 steps, ms a picture; the drawing thread, ms
    double spread;                 // how much one place of a track differs from another
};
static std::mt19937 s_rng(11);
static double u() { return std::uniform_real_distribution<double>(0.0, 1.0)(s_rng); }
static double most_of(const pc& p, const rule& r, double x)
{
    const double cpu = r.thread_cost(r.p) * x;
    return fmin(1000.0 / (p.card * r.cost(rule::kCard, r.p) * x), fmin((1.0 - p.steps) * 1000.0 / (p.thread * cpu), 1000.0 / (p.loop * cpu)));
}
static one drive(const pc& p, const rule& r, int rate, double heavy, int* pictures = nullptr)
{
    const double due = rate ? rate / 1000.0 : 59.94, x = heavy * (1.0 + p.spread * (u() - 0.5) * 2.0);
    const double fps = fmin(due, most_of(p, r, x) * (0.99 + 0.02 * u())), cpu = r.thread_cost(r.p) * x;
    double card = fps * p.card * r.cost(rule::kCard, r.p) * x / 1000.0;
    card = fmin(1.0, card * (1.0 + (p.cool - 1.0) * (1.0 - fmin(1.0, card / 0.9))));
    if (pictures) *pictures = (int)(fps + 0.5);
    return {(float)(fps / due), {(float)card, (float)(p.steps + fps * p.thread * cpu / 1000.0), (float)(fps * p.loop * cpu / 1000.0)}, 1.0f, 0.3f, false};
}
static const char* say_nothing;
static uint32_t be(const unsigned char* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static int s_called;
static void after(void*) { s_called += 10; }
static void game_load(void*) { s_called++; g_trampoline_fn = after; }

int main(int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);           // what it had done is there when it stops
    std::string elf = argc > 1 && strcmp(argv[1], "tell") ? argv[1] : "";      // tell: what the restless of the made-up computers did
#ifndef _WIN32
    if (!elf.empty() && elf[0] != '/') { char d[4096]; if (getcwd(d, sizeof d)) elf = std::string(d) + "/" + elf; }
    char dir[] = "/tmp/test_autoXXXXXX";
    if (!mkdtemp(dir) || chdir(dir)) return 2;
#endif
    {   // gt5.exe --prepare-shaders: asked before anything else, with nothing but the card and the file
        const auto file = [](const char* card, int shadows) {
#ifdef _WIN32
            _mkdir("scratch");
#else
            mkdir("scratch", 0777);
#endif
            rule r;
            r.start(3, 1080);
            r.p.shadows = shadows;
            char b[8192];
            const size_t n = r.write(b, sizeof b, hash(2166136261u, card), 1);
            if (FILE* f = fopen(kFile, "wb")) { fwrite(b, 1, n, f); fclose(f); }
            return std::string(b, n);
        };
        const auto told = [&](unsigned mb, bool shared, const char* chosen, const std::string& text) {
            s_text = text; s_rule = rule(); s_sh = -1; s_asked = 0; s_card_mb = mb; s_card_shared = shared; s_set["LD_SHADOWS"] = chosen;
            g_rsx_auto_tell();
            return s_sh;
        };
        file("a card", 0);
        check("shaders made ahead, 8 GB: Standard, as the file of the last session says", told(8000, false, "", "") == 0, s_sh);
        check("... no file: High", told(8000, false, "", "") == 1, s_sh);
        check("... 2 GB: High where nobody chose, Standard on Automatic", told(2000, false, "", "") == 1 && told(2000, false, "auto", "") == 0, s_sh);
        check("... memory shared with the computer: the same", told(16000, true, "", "") == 1 && told(16000, true, "auto", "") == 0, s_sh);
        check("... 16 GB: High where nobody chose, Ultra on Automatic", told(16000, false, "", "") == 1 && told(16000, false, "auto", "") == 2, s_sh);
        check("... 2 GB, and a race has shown the time for High", told(2000, false, "", file("a card", 1)) == 1, s_sh);
        check("... another card's file: not taken", told(8000, false, "", file("another", 0)) == 1, s_sh);
        check("... nothing begun, nothing to write", !s_begun && !s_unsaved, 0);
        remove(kFile);
        s_text.clear(); s_rule = rule(); s_sh = s_re = s_exact_set = -1; s_lines_set = 0; s_asked = 3; s_card_mb = 8000; s_card_shared = 0; s_set.clear(); s_card = s_setup = 0;
    }
    const rule::screen fixed = {143981, 1, 0}, follows = {143981, 1, 1}, sixty = {60000, 1, 0};
    {   // the rates a screen shows evenly
        const auto is = [](int mhz, int sync, int fol, const char* want, bool even = true) {
            const rule::screen s = {mhz, sync, fol, even};
            int v[rule::kSteps];
            const int n = rule::rates(s, v);
            std::string got;
            for (int i = 0; i < n; i++) { char b[24]; snprintf(b, sizeof b, "%s%.4g", i ? " " : "", v[i] / 1000.0); got += b; }
            char what[160];
            snprintf(what, sizeof what, "%.2f Hz, %s: \"%s\"", mhz / 1000.0, !sync ? "no vertical sync" : fol == 1 ? "follows" : "fixed", got.c_str());
            check(what, got == want, mhz);
        };
        is(0, 1, -1, ""); is(59940, 1, 0, ""); is(60000, 0, -1, ""); is(75000, 1, 0, "75"); is(100000, 1, -1, "100"); is(120000, 1, 0, "120");
        is(143981, 1, 0, "144 71.99"); is(240000, 1, 0, "240 120 80"); is(240000, 2, 0, "120"); is(143981, 1, 0, "144", false);
        is(144000, 1, 1, "144 130 120 110 100 90 80 70"); is(144000, 0, -1, "144 130 120 110 100 90 80 70");
    }
    const auto all = [](int lines, int window, int card_class) {
        rule r;
        r.opt = {true, true, true, true, true, true, window, window};
        r.start(card_class, lines);
        return r;
    };
    // seconds of races of kind k with these shares worked; every bad_every-th loses pictures
    const auto raced = [](rule& r, int k, int seconds, float card, float thread, float loop, int bad_every = 0, float share = 0.7f, bool cut = false, float pool = 0.2f) {
        for (int i = 1; i <= seconds; i++) r.kind[k].m.second({bad_every && i % bad_every == 0 ? share : 1.0f, {card, thread, loop}, 1.0f, pool, cut});
    };
    {   // the start, by the card's memory
        const auto is = [&](int c, int sh, int re, int ex) { const rule r = all(1080, 1080, c); return r.p.shadows == sh && r.p.reflections == re && r.p.exact == ex; };
        check("2 GB or shared: the game's sizes; 4 GB: High shadows, exact pixels; 6 GB: larger reflections; 10 GB: Ultra", is(0, 0, 0, 0) && is(1, 1, 0, 1) && is(2, 1, 1, 1) && is(3, 2, 1, 1), 0);
        check("the classes", rule::card_class(2048, false) == 0 && rule::card_class(16384, true) == 0 && rule::card_class(4096, false) == 1 && rule::card_class(6144, false) == 2 &&
              rule::card_class(12282, false) == 3, 0);
    }
    {   // the order: what is worth most first
        rule r = all(720, 1080, 1);
        const char* say;
        check("nothing measured: 60", r.begin(rule::kFew, fixed, &say) == 0, 0);
        raced(r, rule::kFew, 44, 0.3f, 0.2f, 0.2f);
        check("44 s: nothing is decided", !r.load(fixed) && r.kind[0].m.raced == 44, r.kind[0].m.raced);
        raced(r, rule::kFew, 30, 0.24f, 0.2f, 0.2f);
        check("then time to spare: the window's lines first", r.load(sixty) && r.lines(r.p) == 1080, r.lines(r.p));
        r = all(720, 1080, 0);
        raced(r, rule::kFew, 60, 0.39f, 0.2f, 0.2f);
        r.load(fixed);
        check("time for some more lines, and nearly for all: no rate that would stop them", r.lines(r.p) == 900 && r.p.rate[0] == 0 && !r.p.reflections, r.lines(r.p));
        r = all(1080, 1080, 0);
        raced(r, rule::kFew, 60, 0.30f, 0.3f, 0.3f);
        r.load(fixed);
        check("the window's lines are there: the rate comes before the rest", r.p.rate[0] == 143981 && r.p.exact == 0 && r.p.reflections == 0, r.p.rate[0]);
        r = all(1080, 1080, 0);
        raced(r, rule::kFew, 60, 0.30f, 0.3f, 0.3f);
        r.load(sixty);
        check("a 60 Hz screen: shadows, exact pixels, reflections as far as they fit", r.p.shadows >= 1 && r.p.exact == 1 && r.p.reflections >= 1, r.p.shadows);
        r = all(1080, 1080, 3);
        raced(r, rule::kFew, 60, 0.10f, 0.2f, 0.2f);
        r.load(sixty);
        check("a fast PC: everything after one race", r.p.shadows == 2 && r.p.reflections == 2 && r.p.distance == 3 && r.p.exact, r.p.distance);
        check("... and it says so", strstr(r.step, "detail distance") && strstr(r.why, "time to spare"), 0);
        raced(r, rule::kFew, 60, 0.3f, 0.3f, 0.3f);
        check("nothing is left to add", !r.load(sixty) && strstr(r.why, "at its most"), 0);
    }
    {   // pictures were lost
        rule r = all(1080, 1080, 3);
        r.p.reflections = 2; r.p.distance = 2;
        raced(r, rule::kMany, 60, 0.97f, 0.5f, 0.5f, 6, 0.9f);
        r.load(sixty);
        check("the card a little too slow: the least worth goes first, the lines stay", r.lines(r.p) == 1080 && r.p.reflections < 2 && r.p.distance == 2, r.p.reflections);
        r = all(1080, 1080, 1);
        raced(r, rule::kMany, 60, 0.99f, 0.5f, 0.5f, 1, 0.55f);
        r.load(sixty);
        check("the card far too slow: the rest and as many lines as it takes, at once", r.lines(r.p) <= 720 && r.p.shadows == 0 && !r.p.exact, r.lines(r.p));
        const int low = r.p.lines;
        for (int i = 0; i < 9; i++) { raced(r, rule::kMany, 60, 0.75f, 0.5f, 0.5f); r.load(sixty); }
        check("then good races: nothing comes back that was too much", r.p.lines == low && !r.p.exact, r.p.lines);
        r = all(1080, 1080, 2);
        r.p.distance = 2;
        raced(r, rule::kMany, 60, 0.4f, 0.93f, 0.7f, 5, 0.9f);
        r.load(sixty);
        check("a thread at its limit: the distance goes, the picture stays", r.p.distance < 2 && r.lines(r.p) == 1080 && r.p.exact, r.p.distance);
        r = all(720, 1080, 1);
        raced(r, rule::kMany, 60, 0.20f, 0.6f, 0.6f, 2, 0.75f);
        r.load(sixty);
        check("threads that wait for each other, a card with time: more lines all the same", r.lines(r.p) == 1080, r.lines(r.p));
        check("... and no higher rate", r.best_rate(r.kind[2], fixed, r.p, 0, true) == 0, 0);
        r = all(540, 1080, 0);
        r.p.shadows = 0; r.p.exact = 0;
        raced(r, rule::kMany, 60, 1.0f, 0.4f, 0.4f, 1, 0.5f);
        check("the least there is, and still too slow: stays, and says so", !r.load(sixty) && r.p.lines == 540 && strstr(r.why, "nothing left"), r.p.lines);
    }
    {   // a processor that is too slow for 60, whatever is drawn; the card has time
        rule r = all(1080, 1080, 1);
        for (int i = 0; i < 4; i++) { raced(r, rule::kMany, 60, 0.42f, 0.95f, 0.8f, 1, 0.9f); r.load(sixty); }
        const int lines = r.lines(r.p);
        raced(r, rule::kMany, 60, 0.95f, 0.95f, 0.8f, 1, 0.6f);
        check("another program has the card for one race: the lines stay", !r.load(sixty) && lines == 1080 && r.lines(r.p) == lines, r.lines(r.p));
        for (int i = 0; i < 2; i++) { raced(r, rule::kMany, 60, 0.99f, 0.95f, 0.8f, 1, 0.5f); r.load(sixty); }
        check("three such races in a row: something goes", r.p.shadows == 0 || r.p.exact == 0 || r.lines(r.p) < 1080, r.lines(r.p));
        const float full = r.card_cost(rule::plan(), 1080, true);
        for (int i = 0; i < 40; i++) { raced(r, rule::kMany, 60, 0.42f * r.cost(rule::kCard, r.p) / full, 0.95f, 0.8f, 1, 0.9f); r.load(sixty); }
        check("over: the lines and shadows are back, though the processor loses pictures as ever", r.lines(r.p) == 1080 && r.p.shadows >= 1, r.lines(r.p));
    }
    {   // the frame rate
        rule r = all(1080, 1080, 1);
        const char* say;
        raced(r, rule::kFew, 60, 0.2f, 0.2f, 0.2f);
        r.load(fixed);
        check("a time trial with room: the screen's rate", r.begin(rule::kFew, fixed, &say) == 143981, r.p.rate[0]);
        check("a full grid, never raced: worked out from it", r.begin(rule::kMany, fixed, &say) == 71990 && strstr(say, "fewer"), r.p.rate[2]);
        for (int i = 0; i < 6; i++) { raced(r, rule::kFew, 60, 0.7f, 0.6f, 0.6f); r.load(fixed); }
        raced(r, rule::kFew, 60, 0.5f, 0.92f, 0.8f, 6);
        check("held, then one bad race: stays", !r.load(fixed) && r.p.rate[0] == 143981 && strstr(r.why, "doesn't count"), r.p.rate[0]);
        raced(r, rule::kFew, 60, 0.5f, 0.92f, 0.8f, 6);
        check("a second one: 72", r.load(fixed) && r.p.rate[0] == 71990, r.p.rate[0]);
        for (int i = 0; i < 9; i++) { raced(r, rule::kFew, 60, 0.2f, 0.25f, 0.25f); r.load(fixed); }
        check("nine light races: not 144 again", r.p.rate[0] == 71990, r.p.rate[0]);
        r.other_setup();
        raced(r, rule::kFew, 60, 0.2f, 0.25f, 0.25f);
        check("another build: tried again", r.load(fixed) && r.p.rate[0] == 143981, r.p.rate[0]);
        r = all(1080, 1080, 1);
        raced(r, rule::kMany, 60, 0.3f, 0.52f, 0.52f);
        r.load(follows);
        check("a screen that follows: any rate", r.p.rate[2] == 90000, r.p.rate[2]);
        check("the same on a fixed one: 72, not an uneven 90", r.begin(rule::kMany, fixed, &say) == 71990, r.p.rate[2]);
        r = all(1080, 1080, 1);
        raced(r, rule::kMany, 60, 0.3f, 0.3f, 0.3f, 0, 0.7f, true);
        r.load(fixed);
        check("Automatic detail had to help: no higher rate, no farther detail", r.p.rate[2] == 0 && r.p.distance == 0, r.p.rate[2]);
        r = all(1080, 1080, 1);
        raced(r, rule::kFew, 60, -1.0f, 0.2f, 0.2f);
        check("the card's time isn't known: nothing is added", !r.load(fixed) && r.p.rate[0] == 0, 0);
        r = all(1080, 1080, 1);
        raced(r, rule::kFew, 60, 0.1f, 0.2f, 0.2f, 0, 0.7f, false, 0.52f);
        r.load(sixty);
        check("the commands' memory half full: no farther detail", r.p.distance == 0, r.p.distance);
    }
    {   // the player's own word
        rule r = all(1440, 1440, 1);
        r.opt.lines = r.opt.rate = r.opt.shadows = false;
        r.p.shadows = 2;
        raced(r, rule::kMany, 60, 0.99f, 0.5f, 0.5f, 1, 0.6f);
        r.load(fixed);
        check("lines, rate and shadows chosen by the player: only the others give way", r.p.lines == 1440 && r.p.shadows == 2 && !r.p.exact, r.p.lines);
        r = all(1080, 1080, 1);
        r.opt.window = 2160;                                          // nobody chose a resolution on a 4K screen: 1080 at most
        r.p.exact = 1;
        check("exact pixels count only for as many lines as the window has", !r.exact(r.p) && fabsf(r.cost(0, r.p) - rule::card_cost(r.p, 1080, false)) < 1e-6f, 0);
        raced(r, rule::kMany, 60, 0.1f, 0.2f, 0.2f);
        r.load(sixty);
        check("... and there are never more than today's", r.lines(r.p) == 1080, r.lines(r.p));
    }
    {   // a rate above 60 that the player chose: never worth fewer than 1080 lines
        const auto fixed_rate = [&](int lines, int window, int rate, double fps, float card) {
            rule r = all(lines, window, 0);
            r.opt.rate = false;
            for (int& x : r.p.rate) x = rate;
            for (int i = 0; i < 60; i++) r.kind[2].m.second({(float)(fps * 1000.0 / rate), {card, 0.4f, 0.4f}, 1.0f, 0.2f, false});
            r.load(fixed);
            return r.lines(r.p);
        };
        const auto is = [&](const char* what, int got, int want) { check(what, got == want, got); };
        is("150 of a chosen 240 with 1440 lines: 1080, not fewer", fixed_rate(1440, 1440, 240000, 150, 0.99f), 1080);
        is("... and 190 of them with 1080: stays", fixed_rate(1080, 1440, 240000, 190, 0.99f), 1080);
        is("70 of 240 with 2160 lines: 1080", fixed_rate(2160, 2160, 240000, 70, 0.99f), 1080);
        is("65 of 72: the next number of lines will do", fixed_rate(2160, 2160, 72000, 65, 0.99f), 1440);
        is("a window of 900 lines, 150 of 240: 900", fixed_rate(900, 900, 240000, 150, 0.99f), 900);
        is("45 of 240: 60 aren't held either, fewer", fixed_rate(1080, 1080, 240000, 45, 0.99f), 720);
        is("720 lines at 200 of 240: 1080 again, 60 have the time", fixed_rate(720, 1440, 240000, 200, 0.75f), 1080);
        is("720 lines at 75 of 240: no", fixed_rate(720, 1080, 240000, 75, 0.99f), 720);
        // ... nor worth High shadows, exact pixels or reflections x2
        const auto picture = [&](int shadows, int reflections, int rate, double fps, float card, int races = 1) {
            rule r = all(1080, 1080, 3);
            r.opt.rate = false;
            r.p.shadows = shadows; r.p.reflections = reflections; r.p.exact = 1;
            for (int& x : r.p.rate) x = rate;
            while (races--) { for (int i = 0; i < 60; i++) r.kind[2].m.second({(float)(fps * 1000.0 / rate), {card, 0.4f, 0.4f}, 1.0f, 0.2f, false}); r.load(fixed); }
            return r.p.shadows * 100 + r.p.reflections * 10 + r.p.exact;
        };
        is("170 of a chosen 240: High, reflections x2 and exact pixels stay", picture(1, 1, 240000, 170, 0.99f), 111);
        is("... after ten races too", picture(1, 1, 240000, 170, 0.99f, 10), 111);
        is("... Ultra and reflections x4 as well, as 240 would still be out of reach", picture(2, 2, 240000, 170, 0.99f), 221);
        is("136 of 144: without Ultra and the reflections x4 there is time, they go", picture(2, 2, 144000, 136, 0.95f), 111);
        is("45 of 240: 60 aren't held either, they go", picture(1, 1, 240000, 45, 0.99f), 0);
        rule r = all(1440, 1440, 3);
        r.p.rate[2] = 71990;
        raced(r, rule::kMany, 60, 0.99f, 0.4f, 0.4f, 1, 0.78f);
        r.load(fixed);
        check("the rate has to go, and that is enough for the lines and larger shadows", r.p.rate[2] == 0 && r.lines(r.p) == 1440 && r.p.shadows >= 1, r.p.shadows);
    }
    {   // too much twice: not again until something changes
        const pc p = {5.6, 1.0, 0.05, 2.0, 2.2, 0.0};                 // 144 fits on an ordinary track, not on a heavy one
        rule r = all(1080, 1080, 0);
        r.opt.shadows = r.opt.reflections = r.opt.exact = r.opt.distance = false;
        const auto go = [&](double heavy, int races) {
            int tries = 0;
            while (races--) {
                const int rate = r.begin(0, fixed, &say_nothing);
                tries += rate == 143981;
                for (int i = 0; i < 60; i++) r.kind[0].m.second(drive(p, r, rate, heavy));
                r.load(fixed);
            }
            return tries;
        };
        go(1.0, 3);
        check("144 fits", r.p.rate[0] == 143981, r.p.rate[0]);
        const int first = go(1.5, 4), rest = go(1.5, 1);
        check("... two heavy tracks: 72", first < 4 && !rest && r.p.rate[0] == 71990, r.p.rate[0]);
        const int again = go(1.0, 14);
        check("... tried again after some races", again > 0 && r.p.rate[0] == 143981, again);
        go(1.5, 4);
        const int never = go(1.0, 300);
        check("... too much once more: not in 300 races", never == 0 && r.p.rate[0] == 71990, never);
        r.other_setup();
        go(1.0, 3);
        check("... and tried when something has changed", r.p.rate[0] == 143981, r.p.rate[0]);
    }
    {   // the menus
        rule r;
        for (int i = 0; i < 12; i++) r.menus.m.second({1.0f, {0.05f, 0.2f, -1.0f}, -1.0f, -1.0f, false});
        check("the menus: the screen's rate after some good seconds", r.menu(fixed) && r.menus.rate == 143981, r.menus.rate);
        for (int i = 0; i < 40; i++) r.menus.m.second({0.6f, {0.2f, 0.9f, -1.0f}, -1.0f, -1.0f, false});
        check("... back when they are slow there", r.menu(fixed) && r.menus.rate == 71990, r.menus.rate);
        for (int i = 0; i < 40; i++) r.menus.m.second({1.0f, {0.05f, 0.1f, -1.0f}, -1.0f, -1.0f, false});
        check("... and not up again", !r.menu(fixed), r.menus.rate);
    }
    {   // the file
        rule a = all(900, 1080, 1), b = all(1080, 1080, 1);
        raced(a, rule::kFew, 77, 0.2f, 0.3f, 0.3f);
        raced(a, rule::kMany, 77, 0.98f, 0.5f, -1.0f, 3);
        a.load(fixed);
        raced(a, rule::kSome, 30, 0.4f, 0.3f, 0.3f, 4);
        a.menus.rate = 143981;
        char t[8192], v[8192];
        const size_t n = a.write(t, sizeof t, 7, 9);
        check("written", n > 300 && n < 4000, (double)n);
        check("read back the same", b.read(t, 7, 9) && b.write(v, sizeof v, 7, 9) == n && !strcmp(t, v) && b.p.lines == a.p.lines, (double)n);
        rule c = all(1080, 1080, 1), d = c;
        check("another card: not taken", !c.read(t, 8, 9) && !memcmp(&c.p, &d.p, sizeof c.p), 0);
        check("another build: the plan stays, what was too much is forgotten", c.read(t, 7, 10) && c.p.lines == a.p.lines && !c.kind[2].hold[0] && !c.kind[2].times[0], 0);
        int took = 0, wild = 0;
        for (int i = 0; i < 40000; i++) {
            memcpy(v, t, n + 1);
            for (int k = 1 + (int)(s_rng() % 3); k > 0; k--) { const size_t at = s_rng() % n; v[at] = s_rng() % 4 == 0 ? 0 : "0123456789 -x\n"[s_rng() % 14]; }
            rule e = all(1080, 1080, 1);
            if (!e.read(v, 7, 9)) { wild += memcmp(&e.p, &d.p, sizeof e.p) != 0; continue; }
            took++;
            wild += e.p.lines < 240 || e.p.lines > 2160 || e.p.shadows < 0 || e.p.shadows > 2 || e.p.distance < 0 || e.p.distance > 3 || e.p.reflections < 0 || e.p.reflections > 2;
            for (const auto& k : e.kind) wild += k.m.lost > k.m.raced || k.m.deep > k.m.lost;
        }
        check("40000 damaged files: refused, or sound", !wild, took);
        check("a small buffer: nothing", a.write(t, 300, 7, 9) == 0, 0);
    }
    {   // computers of every kind, 50 races each, one in ten with another program at work
        int runs = 0, slow = 0, turns = 0, late = 0, most = 0, low = 0;
        for (int i = 0; i < 1500; i++) {
            const auto between = [](double a, double b) { return a * pow(b / a, u()); };
            const pc p = {between(1.0, 40.0), 1.0 + u(), 0.05 + 0.15 * u(), between(1.5, 10.0), between(2.5, 18.0), 0.05 + 0.15 * u()};
            const int window = i % 3 == 0 ? 1440 : i % 3 == 1 ? 1080 : 2160;
            const rule::screen s = i % 4 == 0 ? follows : i % 4 == 1 ? fixed : sixty;
            const double guess = p.card * (0.6 + 0.9 * u());
            rule r = all(guess < 2.2 ? 2160 : guess < 4.5 ? 1440 : guess < 9.5 ? 1080 : guess < 12.7 ? 900 : guess < 19 ? 720 : 540, window, p.card > 14 ? 0 : p.card > 7 ? 1 : p.card > 3 ? 2 : 3);
            int changes = 0, lately = 0, dir = 0, back = 0;
            std::string tale;
            for (int race = 0; race < 50; race++) {
                const char* say;
                const int rate = r.begin(rule::kMany, s, &say);
                const double heavy = exp(std::normal_distribution<double>(0.0, 0.08)(s_rng)) * (u() < 0.1 ? 1.4 + 0.6 * u() : 1.0);
                for (int k = 60 + (int)(s_rng() % 120); k > 0; k--) r.kind[rule::kMany].m.second(drive(p, r, rate, heavy));
                const int before = r.lines(r.p);
                if (r.load(s)) { changes++; if (race >= 25) lately++; tale += "      " + std::to_string(race) + ": " + r.step + " (" + r.why + ")\n"; }
                const int d = r.lines(r.p) > before ? 1 : r.lines(r.p) < before ? -1 : 0;
                if (d) { if (dir && d != dir) back++; dir = d; }
            }
            runs++;
            if (r.lines(r.p) > 540 && most_of(p, r, 1.0) < 59.0 && 1000.0 / (p.card * r.cost(rule::kCard, r.p)) < 58.0) slow++;
            if (r.lines(r.p) < window && 1000.0 / (p.card * rule::card_cost(r.p, window, false) * 1.35) > 110.0) low++;
            if (back > 3) turns++;
            if (lately > 2 && late++ < 3 && (argc > 2 || (argc > 1 && !strcmp(argv[1], "tell"))))
                printf("    card %.1f ms, thread %.0f %% + %.1f, loop %.1f, window %d, screen %d, spread %.2f\n%s", p.card, p.steps * 100, p.thread, p.loop, window, i % 4, p.spread, tale.c_str());
            most = changes > most ? changes : most;
        }
        printf("  %d computers: %d end with a picture the card is too slow for, %d with far too few lines; the lines went back and forth more than three times on %d; %d changed more than twice after race 25; "
               "at most %d changes\n", runs, slow, low, turns, late, most);
        check("none is left with a picture its card has no time for", slow * 100 <= runs, slow);
        check("none with far too few lines", low * 100 <= runs, low);
        check("the lines don't go up and down", turns * 100 <= runs, turns);
        check("they settle", late * 100 <= runs * 5, late);
    }

    // ---- the driver ----
    vm_base = (unsigned char*)calloc(1, 0x02100000);
    uint32_t opd = 0;
    if (FILE* f = elf.empty() ? nullptr : fopen(elf.c_str(), "rb")) {
        std::vector<unsigned char> d;
        fseek(f, 0, SEEK_END);
        d.resize((size_t)ftell(f));
        fseek(f, 0, SEEK_SET);
        if (fread(d.data(), 1, d.size(), f) != d.size()) return 1;
        fclose(f);
        const uint32_t ph = be(&d[0x24]);
        for (int i = 0; i < d[0x39]; i++) {
            const unsigned char* p = &d[ph + 0x38 * i];
            const uint32_t off = be(p + 12), va = be(p + 20), fs = be(p + 36);
            if (be(p) == 1 && fs && va + fs <= 0x02000000) memcpy(vm_base + va, &d[off], fs);
        }
        opd = gt5_auto_find();
        const uint32_t code = gt5_find_opd_code(opd);
        printf("the call that starts a track's loading: %08X -> %08X\n", opd, code);
        check("found", opd && code, opd);
        if (!opd) { printf("FAILED\n"); return 1; }
        test_function_table_add(code, game_load);
        s_on();
    } else s_found.store(true);                    // no executable: the loads are counted by hand
    static ppu_context ctx;
    const auto load = [&] { if (opd) s_fn[gt5_find_rd32(opd)](&ctx); else s_loads.fetch_add(1); };
    remove(kFile);
    const auto beats = [](int n) { while (n--) { s_us += 16667; gt5_auto_beat(); } };
    const auto now = [] { g_gt5_settings_gen = g_gt5_settings_gen + 1; };
    const auto sec = [&](bool race, const pc& p, int rate) {
        int shown;
        const one x = drive(p, s_rule, rate, 1.0, &shown);
        s_serial = rate ? 1 : 0;
        beats(60);
        if (race) { s_pics += (unsigned)shown; s_stepped += 60; s_work += (unsigned long long)(x.work[2] * 1e6); }
        else s_mpics += (unsigned)shown;
        gt5_auto_second(race, x.share, x.work[0], x.work[1], 0.3f);
    };
    bool moved = false;
    const auto race = [&](const pc& p, int cars, int seconds) {    // and the next track's load after it
        s_cars = cars;
        s_view = 0;
        beats(1);
        const int rate = s_race_set, lines = s_lines_set, sh = s_sh;
        const float far_ = gt5_auto_distance();
        for (int i = 0; i < seconds; i++) { sec(true, p, rate); moved = moved || s_race_set != rate || s_lines_set != lines || s_sh != sh || gt5_auto_distance() != far_; }
        s_view = 5000;
        beats(1);
        load();
        beats(400);
        return rate;
    };
    const auto menus = [&](const pc& p, int seconds) { for (int i = 0; i < seconds; i++) sec(false, p, s_menu_set); return s_menu_set; };
    s_set["LD_SHADOWS"] = "auto"; s_set["PS3_DETAIL_DIST"] = "auto"; s_set["LD_RES_TARGET"] = "auto";
    s_asked = 0;
    beats(3);
    check("the renderer hasn't said what it can do: nothing yet", s_sh == -1 && !s_lines_set, s_sh);
    s_asked = 3;
    s_guess = 900;
    now();
    beats(2);
    check("a card with 8 GB: High shadows, larger reflections, exact pixels, the launcher's lines", s_sh == 1 && s_re == 2 && s_exact_set == 1 && s_lines_set == 900, s_lines_set);
    const pc strong = {2.0, 1.3, 0.06, 2.0, 2.2, 0.08}, middle = {3.0, 1.2, 0.10, 6.0, 7.5, 0.08}, weak = {24.0, 1.1, 0.10, 5.0, 6.0, 0.08}, menu_pc = {0.8, 1.2, 0.02, 2.0, 2.0, 0.1};
    check("the menus: 60 for a start", menus(menu_pc, 5) == 0, s_menu_set);
    check("... and the screen's rate after some seconds", menus(menu_pc, 20) == 144000, s_menu_set);
    check("the first race: 60, measured", race(strong, 1, 60) == 0, 0);
    if (opd) check("the game's own call, and where it went on to", s_called == 11, s_called);
    check("then the window's lines and the screen's rate together", s_lines_set == 1080 && race(strong, 1, 60) == 144000, s_race_set);
    check("a full grid on a slower day: worked out", race(middle, 16, 60) >= 72000, s_race_set);
    check("then 72, which this screen shows evenly", race(middle, 16, 60) == 72000, s_race_set);
    check("and a time trial 144 again", race(strong, 2, 60) == 144000, s_race_set);
    check("Linux was asked about the screen once a race", s_looks == 5, s_looks);
    for (int i = 0; i < 3; i++) race(strong, 1, 60);
    s_lan = 1;
    check("a LAN room, held twice: 144", race(strong, 1, 60) == 144000, s_race_set);
    check("a LAN room, half a grid, never raced: 60", race(middle, 7, 60) == 0, s_race_set);
    s_lan = 0;
    s_stop = 1;
    check("the menus' 30 is still on when the race begins: 144 all the same", race(strong, 1, 30) == 144000, s_race_set);
    s_stop = 0;
    s_stop = 3;
    now();
    check("frame generation: 60", race(strong, 1, 60) == 0, s_race_set);
    s_stop = 0;
    now();
    for (int i = 0; i < 3; i++) race(strong, 1, 60);
    s_cool = 1;
    now();
    check("Run cooler: 60", race(strong, 1, 60) == 0, s_race_set);
    s_cool = 0;
    now();
    for (int i = 0; i < 3; i++) race(strong, 1, 60);
    g_gt5_rec_fps = [] { return s_rec; };
    s_rec = 60;
    check("a video at 60: not 144, not 72: 60", race(strong, 1, 60) == 0, s_race_set);
    s_rec = 0;
    s_mhz = 240000;
    const int at240 = race(strong, 1, 60);
    check("another screen, 240 Hz: 120 at once", at240 == 120000, at240);
    s_mhz = 144000;
    s_gov = 3;
    for (int i = 0; i < 3; i++) race(middle, 16, 60);
    s_gov = 0;
    for (int i = 0; i < 6; i++) race(weak, 16, 100);
    check("a slow card: fewer lines", s_lines_set < 1080 && s_sh == 0 && !s_exact_set, s_lines_set);
    const int lines = s_lines_set;
    s_view = 0; beats(1);
    s_set["LD_SHADOWS"] = "ultra"; now();
    beats(100);
    check("a setting changed in the race: the player's shadows at once, the rest stays", s_sh == 2 && s_lines_set == lines, s_sh);
    s_view = 5000; beats(200);
    s_set["LD_SHADOWS"] = "auto"; now();
    beats(2);
    check("nothing else ever moved while a race ran", !moved, 0);
    s_part = 0.9f;
    beats(5);
    for (int i = 0; i < 100; i++) { std::this_thread::sleep_for(std::chrono::milliseconds(5)); beats(1); }
    {   // the next session
        std::string t;
        if (FILE* f = fopen(kFile, "rb")) { char b[8192]; t.assign(b, fread(b, 1, sizeof b, f)); fclose(f); }
        check("one file has all of it", t.find("plan ") != std::string::npos && t.find("screen 144000") != std::string::npos && t.find("shown 0.9") != std::string::npos, (double)t.size());
        s_rule = rule();
        s_begun = false; s_seen_mhz = 0; s_seen_follows = -1; s_lines_set = s_race_set = s_menu_set = s_menu_use = 0;
        s_text = t;
        beats(2);
        check("the next session begins where this one ended", s_lines_set == lines, s_lines_set);
        check("... the menus too", menus(menu_pc, 8) == 144000, s_menu_set);
    }
    s_text.clear();                                // an install from before
    s_rule = rule();
    s_begun = false;
    {   // both sizes set by the player: the renderer never asks for Automatic's
        s_asked = 0;
        s_set["LD_SHADOWS"] = "high"; s_set["LD_REFLECTIONS"] = "2"; s_set["LD_RES_TARGET"] = "auto";
        s_guess = 1080; s_window = 1080; s_mhz = 60000; s_lines_set = 0;
        now(); beats(700);
        for (int i = 0; i < 3; i++) race(weak, 16, 100);
        check("the renderer never asks, both sizes are the player's: the lines and the exact pixels go by the races all the same", s_lines_set > 0 && s_lines_set < 1080 && !s_exact_set && s_sh == 1, s_lines_set);
        s_asked = 3;
        s_set["LD_SHADOWS"] = "auto"; s_set["LD_REFLECTIONS"] = "";
        s_guess = 900; s_mhz = 144000; s_text.clear(); s_rule = rule(); s_begun = false;
        beats(200);
        remove(kFile);
    }
    {   // the files of the builds before
        const auto put = [](const char* name, const char* f, auto... v) { if (FILE* o = fopen(name, "wb")) { fprintf(o, f, v...); fclose(o); } };
        uint32_t bare = 2166136261u, key = hash(bare, "a card");
        for (const char* p = "a card"; *p; p++) bare = (bare ^ (unsigned char)*p) * 16777619u;
        const uint32_t card = key;
        for (const char* k : {"LD_RES_TARGET", "PS3_VIDEO_MODE", "LD_RES_FILL", "LD_AA", "LD_DLSS_SCALE", "LD_FRAMEGEN", "GT5_SPEED", "LD_SHADOWS", "LD_REFLECTIONS", "PS3_DETAIL_DIST",
                              "PS3_CAR_DETAIL", "PS3_WORLD_DETAIL", "GT5_DETAIL", "PS3_RACE_CARS", "PS3_SHADOW_REACH", "PS3_TRACK_SHADOWS"}) key = hash(key, s_set[k].c_str());
#ifdef _WIN32
        _mkdir("scratch");
#else
        mkdir("scratch", 0777);
#endif
        const auto older = [&](uint32_t c1, uint32_t c2, uint32_t c3) {
            std::this_thread::sleep_for(std::chrono::milliseconds(300));       // the last one written takes the older ones away
            remove(kFile);
            put("scratch/measured_size.txt", "gt5 measured size, 1. Delete this file to start over.\ncard %08x setup 12345678 lines 900 failed 1080\n", c1);
            put("scratch/measured_races.txt", "gt5 measured races, 1. Delete this file to start over.\nkey %08x\nsizes 1 1 0\ndistance 2 2 0\nraced 0 lost 0 card 0 thread 0 pool -1000\n", c2);
            put("scratch/measured_rates.txt", "gt5 measured rates, 1. Delete this file to start over.\nkey %08x build 12345678\nmenus 72000 0\ncars 144000 0 2 0 1 raced 0 0 0 0 0 of 0\ncars 0 0 0 0 0 raced 0\n"
                                              "cars 72000 144000 1 0 1 raced 0\nscreen 144000 0\n", c3);
            put("scratch/full_size.txt", "room 0 key %08x shown 0.90000\n", c2);
            s_rule = rule(); s_begun = false; s_lines_set = 0; s_card_mb = 16000;
            now(); beats(2);
        };
        older(bare, key, card);
        const auto& p = s_rule.p;
        check("an update: what the builds before had found stays", s_lines_set == 900 && p.shadows == 1 && !p.reflections && p.distance == 2 && !p.exact && p.rate[0] == 144000 && p.rate[2] == 72000 &&
              s_rule.menus.rate == 72000, s_lines_set);
        check("... and the first race begins with it", race(strong, 1, 5) == 144000, s_race_set);
        s_guess = 1080;
        older(bare + 1, key + 1, card + 1);
        check("another card's: not taken", s_lines_set != 900 && p.shadows == 2 && p.exact && !p.rate[0], p.shadows);
        for (const char* f : {"scratch/measured_size.txt", "scratch/measured_races.txt", "scratch/measured_rates.txt", "scratch/full_size.txt"}) remove(f);
        s_rule = rule(); s_begun = false; s_card_mb = 8000;
    }
    s_set["LD_RES_TARGET"] = "";
    s_lines_set = 0;
    s_window = 2160;
    now();
    beats(2);
    check("nobody chose a resolution: today's 1080", s_lines_set == 1080, s_lines_set);
    for (int i = 0; i < 3; i++) race(strong, 1, 60);
    check("... never more, whatever the window has", s_lines_set == 1080, s_lines_set);
    for (int i = 0; i < 4; i++) race(weak, 16, 100);
    check("... and fewer on a card that loses pictures", s_lines_set < 1080, s_lines_set);
    const auto unset_shadows = [&](unsigned mb, int races) {
        s_set["LD_SHADOWS"] = "";
        s_card_mb = mb; s_sh = -1; s_mhz = 60000;
        s_text.clear(); s_rule = rule(); s_begun = false;
        now(); beats(700);
        const int start = s_sh;
        for (int i = 0; i < races; i++) race(strong, 1, 60);
        return start * 10 + s_sh;
    };
    check("nobody chose the shadows, 8 GB: High, and never Ultra", unset_shadows(8000, 6) == 11, s_sh);
    check("... 16 GB: the same", unset_shadows(16000, 6) == 11, s_sh);
    check("... 2 GB: High as before, and it stays where the card has the time", unset_shadows(2000, 4) == 11, s_sh);
    unset_shadows(2000, 0);
    race(weak, 16, 100);
    check("... one race that loses pictures doesn't change it yet", s_sh == 1 && s_lines_set == 1080, s_sh);
    for (int i = 0; i < 3; i++) race(weak, 16, 100);
    check("... the next ones do", s_sh == 0 && s_lines_set < 1080, s_sh);
    s_lines_set = 0;
    s_set["LD_SHADOWS"] = "auto"; s_card_mb = 2000; s_sh = -1; s_text.clear(); s_rule = rule(); s_begun = false; now(); beats(700);
    check("a new install with 2 GB: Standard first", s_sh == 0, s_sh);
    s_set["LD_SHADOWS"] = "high"; now(); beats(5);
    check("High chosen: High", s_sh == 1 && !s_rule.opt.shadows, s_sh);
    s_set["LD_SHADOWS"] = "auto"; s_card_mb = 8000; s_mhz = 144000; now(); beats(5);
    s_set["GT5_SPEED"] = "120";
    s_race_set = -7;
    now();
    s_serial = 1;
    race(strong, 1, 60);
    check("a rate of the player's own: none is set, and it is what the rule reckons with", s_race_set == -7 && s_rule.p.rate[0] == 120000, s_race_set);
    {   // whatever holds the rate down while the settings are read, and "as many as the PC can"
        const auto fresh = [&](const char* speed, int mhz, int stop) {
            s_set["GT5_SPEED"] = speed; s_set["LD_RES_TARGET"] = "auto"; s_set["LD_SHADOWS"] = "auto"; s_guess = 1080; s_window = 2160; s_mhz = mhz; s_stop = stop; s_card_mb = 8000;
            s_text.clear(); s_rule = rule(); s_begun = false; s_lines_set = 0;
            now(); beats(700);
        };
        const auto drawn = [&](const pc& p, int as, int seconds) {   // a race that is drawn `as` often, whatever the rule reckons with
            s_view = 0; beats(1);
            s_stop = 0;                                              // the menus' 30 ends
            for (int i = 0; i < seconds; i++) sec(true, p, as);
            s_view = 5000; beats(1); load(); beats(400);
        };
        fresh("144", 0, 1);
        check("144 chosen, the menus' 30 is on while the settings are read: 144 all the same", s_rule.p.rate[0] == 144000, s_rule.p.rate[0]);
        s_mhz = 144000;
        drawn(strong, 144000, 60);
        check("... and the races count: more lines", s_lines_set > 1080, s_lines_set);
        fresh("max", 0, 1);
        s_mhz = 144000;
        drawn(strong, 1000000, 60);
        check("as many as the PC can on 144 Hz: measured against 144", s_rule.p.rate[2] == 144000 && s_rule.kind[s_kind].known, s_rule.p.rate[2]);
        check("... a card with time for more than that gets more lines", s_lines_set > 1080, s_lines_set);
        fresh("max", 60000, 0);
        drawn(strong, 1000000, 60);
        check("... on 60 Hz against 60", s_rule.p.rate[2] == 0 && s_rule.kind[s_kind].known && s_lines_set > 1080, s_lines_set);
        fresh("max", 60000, 0);
        for (int i = 0; i < 3; i++) drawn(weak, 1000000, 100);
        check("... and a card that holds no 60 gets fewer", s_lines_set < 1080, s_lines_set);
        fresh("", 60000, 0);
        s_window = 2160; s_set["LD_RES_TARGET"] = "";
    }
    s_set["GT5_SPEED"] = "";
    now();
    s_mhz = 60000;
    check("a 60 Hz screen: 60", race(strong, 1, 60) == 0, s_race_set);
    s_mhz = 0;
    check("a screen nobody knows: 60", race(strong, 1, 60) == 0, s_race_set);
#ifndef _WIN32
    {
        const auto put = [](const char* d, const char* file, const char* text) {
            mkdir("supply", 0777);
            mkdir((std::string("supply/") + d).c_str(), 0777);
            if (FILE* f = fopen((std::string("supply/") + d + "/" + file).c_str(), "wb")) { fputs(text, f); fclose(f); }
        };
        check("no batteries at all", gt5_auto_battery("nowhere") == 0, 0);
        put("AC0", "type", "Mains\n"); put("AC0", "online", "0\n");
        put("hidpp0", "type", "Battery\n"); put("hidpp0", "scope", "Device\n"); put("hidpp0", "status", "Discharging\n");
        check("a mouse's battery doesn't count", gt5_auto_battery("supply") == 0, 0);
        put("BAT0", "type", "Battery\n"); put("BAT0", "status", "Charging\n");
        check("a laptop that is plugged in", gt5_auto_battery("supply") == 0, 0);
        put("BAT0", "status", "Discharging\n");
        check("... and one that isn't", gt5_auto_battery("supply") == 1, 1);
    }
#endif
    printf("%s (%d checks)\n", s_bad ? "FAILED" : "all ok", s_n);
    return s_bad ? 1 : 0;
}
