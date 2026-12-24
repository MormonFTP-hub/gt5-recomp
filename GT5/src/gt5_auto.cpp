// gt5_auto.cpp - what is on Automatic and goes by earlier races, set in one place: resolution (LD_RES_TARGET=auto, or not set: then never
// more than the game's own), frame rate (GT5_SPEED not set), shadows (LD_SHADOWS=auto, or not set: then High at most), exact screen pixels (LD_RES_FILL not set),
// reflections (LD_REFLECTIONS not set) and detail distance (PS3_DETAIL_DIST=auto). The rule is in gt5_auto.h.
//
//   once a second     gt5_extradetail.cpp measures: pictures shown, the card, the busiest thread, the drawing thread, the memory for
//                     drawing commands
//   a track loads     the rule decides for all of them at once; one [auto] line in the log says what holds from now on, what changed
//                     and why. Nothing here ever moves in a race
//   a race begins     its frame rate is settled for the number of cars and the screen there is; one [auto] line
//   the menus         have a rate of their own, by their own seconds
//   between sessions  scratch/measured_pc.txt, for one card. Other settings, or another build: what was too much may be tried once more
//
// Before any race: the launcher's guess for the lines (LD_RES_FIRST), sizes by the card's memory, 60 pictures a second.
//
// What stays at 60 whatever was measured:
//   Run cooler         less heat is what it is for
//   on battery         more than 60 empties it faster; Windows and Linux say so
//   frame generation   it is made for a game at 60 and fills the screen's rate itself
//   30 fps, watching   more than 60 waits until those end
//   LAN, online        every player's game waits for the slowest: only a rate that already held twice is taken
//   the recorder       running when the race begins: only a whole multiple of the video's rate, so the video is even
// Nothing here touches the race's 60 steps a second (gt5_highfps.cpp).
//
// Two smaller things move in a race, where nobody sees them change (gt5_extradetail.cpp: trees in the mirrors, tyre smoke), and so does
// Automatic detail (gt5_governor.cpp, GT5_AUTO_DETAIL) for a processor that can't keep up. While that one holds something down, the
// rule counts the processor as having no time to spare.
//
// The load: function 3 of GTRender::AsyncCourseRenderer starts the loading of a course, once for each (the menus' course pictures too).
// Its descriptor leads here first; here a counter goes up, nothing else. Not found: all stay as they start, one line in the log.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <direct.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

#include "gt5_auto.h"
#include "gt5_auto_api.h"
#include "gt5_find.h"
#include "ppu_context.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*));
extern "C" PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
extern "C" int gt5_setting_is(const char* key, const char* value);
extern "C" size_t gt5_setting_str(const char* key, char* out, size_t n);
extern "C" double gt5_setting_float(const char* key, double if_unset);
extern "C" int gt5_cool_level(void);                         // gt5_settings.c: Run cooler, 0 = off
extern "C" volatile unsigned g_gt5_settings_gen;
extern "C" unsigned long long ps3_qpc_us(void);
extern "C" unsigned cellGcm_refresh_us(void);
extern "C" int cellGcm_fast_beat_on(void);
extern "C" long long gt5_race_view_age_ms(void);             // gt5_freecam.cpp; below 0: no race view yet
extern "C" int gt5_race_cars(void);                          // gt5_telemetry.cpp: 0 = not known
extern "C" int gt5_governor_step(void);                      // gt5_governor.cpp: what Automatic detail holds down now, 0 = nothing
extern "C" unsigned gt5_highfps_serial(void);                // gt5_highfps.cpp: 0 = no more than 60 now
extern "C" void gt5_highfps_work_read(unsigned long long* us, unsigned* pictures, unsigned* steps, unsigned* menu_pictures);
extern "C" int rsx_draw_engine_enabled(void);                // libs/video/rsx_draw_engine.c: Vulkan
extern "C" int rsx_refl_choice(const char* setting);         // libs/video/rsx_frame_rate.h, all of these
extern "C" void rsx_auto_quality_set(int shadows, int reflections);
extern "C" int rsx_auto_quality_asked(void);
extern "C" int rsx_auto_shadows(void);
extern "C" int rsx_auto_reflections(void);
extern "C" void (*g_rsx_auto_tell)(void);
extern "C" int rsx_auto_res_on(void);
extern "C" int rsx_auto_res_most(void);
extern "C" int rsx_auto_res_window(void);
extern "C" int rsx_auto_res_top(void);
extern "C" void rsx_auto_res_set(int most_lines);
extern "C" int rsx_card_known(char* name, size_t n, unsigned* own_mb, int* shared);
extern "C" void rsx_full_size_set(int room);
extern "C" void rsx_full_size_seen(float share);
extern "C" float rsx_full_size_share(void);
extern "C" int rsx_high_rate_auto(void);
extern "C" int rsx_high_rate_chosen(void);
extern "C" void rsx_high_rate_auto_set(int race_mhz, int menu_mhz);
extern "C" int rsx_high_rate_stop(void);
extern "C" void rsx_high_rate_screen_read(int* mhz, int* sync, int* follows);
extern "C" void rsx_screen_follows_look(void);
extern "C" int rsx_frame_rate_net_talks(void);
struct gt5_func_entry { uint64_t addr; void (*func)(ppu_context*); const char* name; };   // generated/ppu_recomp_table.cpp
extern "C" const gt5_func_entry function_table[];
extern "C" const uint64_t function_table_count;

extern "C" int (*g_gt5_rec_fps)(void);
int (*g_gt5_rec_fps)(void) = nullptr;                        // gt5_menu.cpp, where there is a recorder: its rate while it runs, else 0

// 1 when a laptop runs on its battery, 0 when not or when there is none. For the test: a folder in place of Linux's own.
int gt5_auto_battery(const char* folder = "/sys/class/power_supply")
{
#ifdef _WIN32
    (void)folder;
    SYSTEM_POWER_STATUS p;
    return GetSystemPowerStatus(&p) && p.ACLineStatus == 0 ? 1 : 0;
#else
    // One of the computer's own batteries is being emptied. (A mouse's or a pad's says scope Device.)
    DIR* const d = opendir(folder);
    int on = 0;
    for (struct dirent* e; d && !on && (e = readdir(d)) != nullptr;) {
        const auto word = [&](const char* file) {
            char b[64] = "";
            if (FILE* f = fopen((std::string(folder) + "/" + e->d_name + "/" + file).c_str(), "rb")) {
                b[fread(b, 1, sizeof b - 1, f)] = 0;
                fclose(f);
                b[strcspn(b, "\r\n")] = 0;
            }
            return std::string(b);
        };
        if (e->d_name[0] != '.' && word("type") == "Battery" && word("scope") != "Device" && word("status") == "Discharging") on = 1;
    }
    if (d) closedir(d);
    return on;
#endif
}

namespace {

typedef gt5_auto_rule rule;

constexpr char kFile[] = "scratch/measured_pc.txt";
void (*s_load)(ppu_context*);
std::atomic<unsigned> s_loads{0};
std::atomic<bool> s_found{false};
// the refresh thread's alone, all of these
rule s_rule;
int s_seen_mhz, s_seen_follows = -1;      // what was last known of a screen of this rate
float s_shown;                            // the height of the part of the picture that is shown, for the renderer's first picture
uint32_t s_card, s_setup;
bool s_begun, s_unsaved, s_in, s_counts;  // a race is on; its seconds count for its kind
int s_kind, s_use, s_menu_use;            // the race's kind and the rate it is measured against; the menus'
bool s_above, s_no_limit;                 // the race has more than 60; as many as the PC can (GT5_SPEED=max)
int s_raced;                              // seconds of this race

// ---- the load ----
void loading(ppu_context* ctx)
{
    s_loads.fetch_add(1, std::memory_order_relaxed);
    s_load(ctx);
    while (g_trampoline_fn) {             // what it jumped to at its end
        void (*next)(void*) = g_trampoline_fn;
        g_trampoline_fn = nullptr;
        next(ctx);
    }
}
void loaded()
{
    const uint32_t opd = gt5_auto_find(), code = gt5_find_opd_code(opd);
    for (uint64_t i = 0; code && i < function_table_count && !s_load; i++)
        if (function_table[i].addr == code) s_load = function_table[i].func;
    if (!s_load) return;
    ppu_register_function(opd, loading);
    const uint32_t v = __builtin_bswap32(opd);
    memcpy(vm_base + opd, &v, 4);         // the descriptor names itself: the function registered for it
    s_found.store(true, std::memory_order_relaxed);
}
const int s_loaded = (ps3_on_loaded(loaded), 0);

// ---- the settings ----
uint32_t hash(uint32_t h, const char* p) { do h = (h ^ (unsigned char)*p) * 16777619u; while (*p++); return h; }

// The settings a picture's cost depends on, and the build.
uint32_t setup_now()
{
    static const char* const keys[] = {
        "GT5_RENDERER", "LD_RES_TARGET", "LD_RES_FILL", "PS3_VIDEO_MODE", "LD_AA", "LD_DLSS_SCALE", "LD_FRAMEGEN", "LD_SHADOWS", "LD_REFLECTIONS",
        "PS3_DETAIL_DIST", "PS3_CAR_DETAIL", "PS3_WORLD_DETAIL", "GT5_DETAIL", "GT5_AUTO_DETAIL", "PS3_RACE_CARS", "PS3_SHADOW_REACH", "PS3_TRACK_SHADOWS",
    };
    uint32_t h = hash(2166136261u, __DATE__ __TIME__);
#ifdef _WIN32
    const auto* const exe = (const unsigned char*)GetModuleHandleW(nullptr);
    char stamp[16];
    snprintf(stamp, sizeof stamp, "%08lx", ((const IMAGE_NT_HEADERS*)(exe + ((const IMAGE_DOS_HEADER*)exe)->e_lfanew))->FileHeader.TimeDateStamp);
    h = hash(h, stamp);
#endif
    for (const char* k : keys) {
        char v[64];
        gt5_setting_str(k, v, sizeof v);
        h = hash(h, v);
    }
    return h;
}

// The rate the player chose, 0 = 60. "As many as the PC can" is no rate: the picture may cost what leaves the screen its own.
int own_rate()
{
    const int r = rsx_high_rate_auto() ? 0 : rsx_high_rate_chosen();
    s_no_limit = r < 0;
    if (r >= 0) return r;
    rule::screen s;
    rsx_high_rate_screen_read(&s.mhz, &s.sync, &s.follows);
    return s.most() >= 63000 ? s.most() : 0;
}

// What is left to the rule; the player's own word for the rest, at once.
void options()
{
    char detail[64], v[64];
    gt5_setting_str("GT5_DETAIL", detail, sizeof detail);
    const bool lighter = detail[0] && strcmp(detail, "custom") != 0, light = !strcmp(detail, "vlight") || !strcmp(detail, "1999");
    const auto own = [](const char* k) {   // the player set it to something else than the game's
        const double x = gt5_setting_float(k, 100.0);
        return x == x && x != 0.0 && x != 100.0;
    };
    const int asked = rsx_auto_quality_asked();   // a setting this renderer doesn't know takes no part
    const rule::options was = s_rule.opt;
    rule::options o;
    rule::plan& p = s_rule.p;
    rule fresh;
    {
        unsigned mb = 0;
        int shared = 1;
        rsx_card_known(nullptr, 0, &mb, &shared);
        fresh.start(rule::card_class(mb, shared != 0), rsx_auto_res_most());
    }
    o.top = rsx_auto_res_top();
    o.window = rsx_auto_res_window();
    if (o.top <= 0) o.top = 1080;
    if (o.window <= 0) o.window = o.top;

    o.lines = rsx_auto_res_on() != 0;
    if (!o.lines) p.lines = o.top;
    else if (!was.lines) p.lines = fresh.p.lines;

    gt5_setting_str("LD_SHADOWS", v, sizeof v);
    o.shadows = (asked & 1) && (!v[0] || !strcmp(v, "auto"));
    if (!v[0]) o.shadows_top = fresh.p.shadows = 1;   // nobody chose them: High is what every card had; a race has to show that it is too much
    o.ran = (o.shadows && !v[0]) || rsx_auto_res_on() == 2;
    if (!o.shadows) p.shadows = !strcmp(v, "ultra") ? 2 : !strcmp(v, "standard") ? 0 : 1;
    else if (!was.shadows) p.shadows = fresh.p.shadows;

    gt5_setting_str("LD_REFLECTIONS", v, sizeof v);
    const int refl = rsx_refl_choice(v);
    o.reflections = (asked & 2) && !lighter && refl == 0;
    if (!o.reflections) p.reflections = refl >= 4 ? 2 : refl >= 2 ? 1 : 0;
    else if (!was.reflections) p.reflections = fresh.p.reflections;

    gt5_setting_str("LD_RES_FILL", v, sizeof v);
    o.exact = !v[0] && !light && !gt5_setting_is("LD_FILL", "0");
    if (!o.exact) p.exact = v[0] && atoi(v) != 0;
    else if (!was.exact) p.exact = fresh.p.exact;

    o.distance = gt5_setting_is("PS3_DETAIL_DIST", "auto") && !own("PS3_CAR_DETAIL") && !own("PS3_WORLD_DETAIL") && !(gt5_setting_float("PS3_WORLD_ROUGHEST", 0.0) > 0.5);
    if (!o.distance) p.distance = 0;

    // Frame generation and Run cooler are for good: no rate above 60 is looked for then.
    o.rate = rsx_high_rate_auto() && rsx_high_rate_stop() != 3 && gt5_cool_level() < 1;
    if (!o.rate) s_rule.own_rate(own_rate());
    s_rule.opt = o;
}
void apply()
{
    if (s_rule.opt.shadows && s_rule.p.shadows > s_rule.opt.shadows_top) s_rule.p.shadows = s_rule.opt.shadows_top;
    if (s_rule.opt.lines) rsx_auto_res_set(s_rule.p.lines);
    rsx_auto_quality_set(s_rule.p.shadows, 1 << s_rule.p.reflections);
    rsx_full_size_set(s_rule.p.exact);
}

rule::screen screen_now()
{
    rule::screen s;
    s.even = !rsx_draw_engine_enabled();          // Vulkan shows a picture when it comes: half of 144 would wander on a fixed screen
    rsx_high_rate_screen_read(&s.mhz, &s.sync, &s.follows);
    if (s.mhz <= 0) return s;
    const int off = s.mhz - s_seen_mhz;
    if (off > 500 || off < -500) { s_seen_mhz = s.mhz; s_seen_follows = -1; }
    if (s.follows >= 0 && s.follows != s_seen_follows) { s_seen_follows = s.follows; s_unsaved = true; }
    s.follows = s_seen_follows;                   // a new session sees it only after some pictures; the last one knew
    return s;
}

// ---- from one session to the next ----
std::string s_text;                               // the file as it was found
void first_look()                                 // before the renderer's first picture, as far as it goes
{
    static bool done;
    if (done) return;
    done = true;
    if (FILE* f = fopen(kFile, "rb")) {
        char b[8192];
        s_text.assign(b, fread(b, 1, sizeof b, f));
        fclose(f);
    }
    float shown = 0.0f;
    const size_t at = s_text.find("\nshown ");
    if (at != std::string::npos && sscanf(s_text.c_str() + at, "\nshown %f", &shown) == 1 && shown > 0.5f && shown <= 1.0f) rsx_full_size_seen(s_shown = shown);
}
// The four files of the builds before this one (23 Dec 2026), once: what had been found stays, what was measured starts anew.
void recall_older()
{
    static const char* const keys[] = {"LD_RES_TARGET", "PS3_VIDEO_MODE", "LD_RES_FILL", "LD_AA", "LD_DLSS_SCALE", "LD_FRAMEGEN", "GT5_SPEED", "LD_SHADOWS", "LD_REFLECTIONS",
                                       "PS3_DETAIL_DIST", "PS3_CAR_DETAIL", "PS3_WORLD_DETAIL", "GT5_DETAIL", "PS3_RACE_CARS", "PS3_SHADOW_REACH", "PS3_TRACK_SHADOWS"};
    const auto file = [](const char* name) {
        std::string t;
        if (FILE* f = fopen(name, "rb")) { char b[4096]; t.assign(b, fread(b, 1, sizeof b, f)); fclose(f); }
        const size_t at = t.find('\n');
        return at == std::string::npos || t.compare(0, 13, "gt5 measured ") ? t : t.substr(at + 1);
    };
    const auto in = [](int v, int lo, int hi) { return v >= lo && v <= hi; };
    const auto rate_ok = [&](int v) { return v == 0 || in(v, 63000, 1000000); };
    char card[160] = "", v[64];
    rsx_card_known(card, sizeof card, nullptr, nullptr);
    uint32_t name = 2166136261u, key = hash(name, card);
    for (const char* p = card; *p; p++) name = (name ^ (unsigned char)*p) * 16777619u;
    for (const char* k : keys) { gt5_setting_str(k, v, sizeof v); key = hash(key, v); }
    rule::plan& p = s_rule.p;
    const rule::options& o = s_rule.opt;
    const rule::plan was = p;
    unsigned c = 0, x = 0;
    int a[8] = {};
    if (sscanf(file("scratch/measured_size.txt").c_str(), "card %x setup %x lines %d", &c, &x, &a[0]) == 3 && c == name && in(a[0], 240, RSX_AUTO_RES_MOST) && o.lines) p.lines = a[0];
    if (sscanf(file("scratch/measured_races.txt").c_str(), "key %x sizes %d %d %d distance %d", &c, &a[0], &a[1], &a[2], &a[3]) == 5 && c == key && in(a[0], 0, 4) && in(a[3], 0, 3)) {
        static const int both[5][2] = {{0, 0}, {1, 0}, {1, 1}, {2, 1}, {2, 2}};
        if (o.shadows) p.shadows = o.reflections ? both[a[0]][0] : a[0] < 3 ? a[0] : 2;
        if (o.reflections) p.reflections = o.shadows ? both[a[0]][1] : a[0] < 3 ? a[0] : 2;
        if (o.distance) p.distance = a[3];
    }
    if (sscanf(file("scratch/full_size.txt").c_str(), "room %d key %x", &a[0], &c) == 2 && c == key && o.exact) p.exact = a[0] != 0;
    const std::string rates = file("scratch/measured_rates.txt");
    if (sscanf(rates.c_str(), "key %x build %x menus %d", &c, &x, &a[0]) == 3 && c == s_card && rate_ok(a[0]) && o.rate) {
        s_rule.menus.rate = a[0];
        size_t at = 0;
        for (int k = 0; k < rule::kKinds && (at = rates.find("cars ", at)) != std::string::npos; k++, at++)
            if (sscanf(rates.c_str() + at, "cars %d", &a[1]) == 1 && rate_ok(a[1])) p.rate[k] = a[1];
    }
    if (memcmp(&was, &p, sizeof p)) { s_unsaved = true; fprintf(stderr, "[auto] taken over from the files of the builds before\n"); }
}
void recall()
{
    if (s_text.empty()) { recall_older(); return; }
    int mhz = 0, follows = -1;
    const size_t at = s_text.find("\nscreen ");
    if (at != std::string::npos && sscanf(s_text.c_str() + at, "\nscreen %d %d", &mhz, &follows) == 2 && mhz > 0 && mhz <= 2000000 && follows >= -1 && follows <= 1) {
        s_seen_mhz = mhz;
        s_seen_follows = follows;
    }
    const rule::plan own = s_rule.p;              // the player's word stands over what the file has
    const rule::options opt = s_rule.opt;
    if (!s_rule.read(s_text.c_str(), s_card, s_setup)) {
        fprintf(stderr, "[auto] measured anew: the last session had another graphics card\n");
        return;
    }
    rule::plan& p = s_rule.p;
    if (!opt.lines) p.lines = own.lines;
    if (!opt.shadows) p.shadows = own.shadows;
    if (!opt.reflections) p.reflections = own.reflections;
    if (!opt.exact) p.exact = own.exact;
    if (!opt.distance) p.distance = own.distance;
    if (!opt.rate) s_rule.own_rate(own.rate[0]);
}
// Written on a thread of its own: this one gives the game its beat.
void keep()
{
    static std::atomic<bool> busy{false};
    char b[8192];
    size_t n = s_rule.write(b, sizeof b, s_card, s_setup);
    if (!n || busy.exchange(true)) return;        // again at the next beat
    s_unsaved = false;
    n += (size_t)snprintf(b + n, sizeof b - n, "screen %d %d\nshown %.5f\n", s_seen_mhz, s_seen_follows, s_shown);
    std::thread([text = std::string(b, n < sizeof b ? n : sizeof b - 1)] {
#ifdef _WIN32
        _mkdir("scratch");
#else
        mkdir("scratch", 0777);
#endif
        const std::string tmp = std::string(kFile) + ".new";
        if (FILE* f = fopen(tmp.c_str(), "wb")) {
            const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
            if (fclose(f) == 0 && ok) {
                remove(kFile);
                rename(tmp.c_str(), kFile);
            }
        }
        for (const char* old : {"scratch/measured_races.txt", "scratch/measured_rates.txt", "scratch/measured_size.txt", "scratch/full_size.txt"}) remove(old);   // builds of 23 Dec
        busy.store(false);
    }).detach();
}

// The card and the settings, when they have changed; the window's height, which has no setting.
void settings()
{
    static unsigned gen;
    static int asked, top, window, stop, waited;
    char card[160] = "";
    if (!rsx_card_known(card, sizeof card, nullptr, nullptr)) return;
    const int asked_now = rsx_auto_quality_asked(), top_now = rsx_auto_res_top(), window_now = rsx_auto_res_window(), stop_now = rsx_high_rate_stop() == 3;
    const bool same = gen == g_gt5_settings_gen && asked == asked_now && top == top_now && window == window_now && stop == stop_now;
    if (s_begun && same) return;
    // The renderer says with its first pictures which sizes it can do on Automatic; never, when the player has set both.
    if (!s_begun && !asked_now && ++waited < 600) return;
    const bool late = s_begun && !asked && asked_now;
    gen = g_gt5_settings_gen; asked = asked_now; top = top_now; window = window_now; stop = stop_now;
    options();
    const uint32_t setup = setup_now();
    if (!s_begun) {
        s_begun = true;
        s_card = hash(2166136261u, card);
        s_setup = setup;
        recall();
    } else if (setup != s_setup) {
        s_setup = setup;
        s_rule.other_setup();
        s_unsaved = true;
    } else if (late) recall();                    // it does after all: with what the last session had for them
    s_counts = s_counts && s_use == s_rule.p.rate[s_kind];
    apply();
}

// gt5.exe --prepare-shaders: no renderer's pictures and no beat, one thread. What the next start begins with on this card, from the same
// file by the same rule; nothing is written.
void tell()
{
    char card[160] = "";
    if (!rsx_card_known(card, sizeof card, nullptr, nullptr)) return;
    rsx_auto_shadows();                           // "asked for", as Direct3D 12 does with its first picture
    rsx_auto_reflections();
    first_look();
    options();
    s_card = hash(2166136261u, card);
    s_setup = setup_now();
    recall();
    apply();
}
const int s_tell = (g_rsx_auto_tell = tell, 0);

// The battery, asked on a thread of its own: on Linux the question can go to the laptop's own controller and take milliseconds,
// and this is the thread that gives the game its beat. The answer is the last one, at most some seconds old.
bool on_battery()
{
    static std::atomic<int> known{0};
    static std::atomic<bool> busy{false};
    static std::chrono::steady_clock::time_point next;
    const auto now = std::chrono::steady_clock::now();
    if (now >= next && !busy.exchange(true)) {
        next = now + std::chrono::seconds(5);
        std::thread([] { known.store(gt5_auto_battery()); busy.store(false); }).detach();
    }
    return known.load() != 0;
}

const char* stops()                               // what keeps every rate at 60 now, in a race and in the menus; null = nothing
{
    switch (rsx_high_rate_stop()) {
    case 2: return "watch mode";
    case 3: return "frame generation is on, which is made for 60";
    default: break;                               // held at 30: it may end any moment (the menus' 30, just before a race)
    }
    if (gt5_cool_level() >= 1) return "Run cooler is on";
    if (on_battery()) return "the computer runs on its battery";
    return nullptr;
}

void race_begins()
{
    const auto s = screen_now();
    const int cars = gt5_race_cars();
    s_kind = rule::kind_of(cars);
    s_raced = 0;
    if (!rsx_high_rate_auto()) {                  // a rate of the player's own, for the screen there is now
        s_use = own_rate();
        s_above = s_use || s_no_limit;
        s_counts = true;
        if (s_rule.p.rate[s_kind] == s_use) return;
        s_rule.own_rate(s_use);
        static int said;
        if (++said <= 20) fprintf(stderr, "[auto] races are measured against %.4g pictures a second, the rate that was chosen%s\n", s_use ? s_use / 1000.0 : 60.0, s_no_limit ? " having no limit" : "");
        return;
    }
    const char* why = "";
    const rule::need& n = s_rule.kind[s_kind];
    const int planned = s_rule.opt.rate ? s_rule.begin(s_kind, s, &why) : 0;
    const char* const stop = stops();
    const int video = g_gt5_rec_fps ? g_gt5_rec_fps() : 0;
    int use = planned;
    if (s.mhz <= 0) use = 0, why = "the screen's rate isn't known";
    else if (s.most() < 63000) use = 0, why = "the screen shows no more";
    else if (stop) use = 0, why = stop;
    else if (use && n.good < 2 && rsx_frame_rate_net_talks()) use = 0, why = "a LAN room or an online party: only a rate that held twice before";
    else if (use && video > 0) {
        int v[rule::kSteps], fits = 0;
        const int c = rule::rates(s, v);
        for (int i = 0; i < c && !fits; i++) {
            const double times = v[i] / 1000.0 / video;
            if (v[i] <= use && fabs(times - floor(times + 0.5)) < 0.01) fits = v[i];
        }
        if (fits != use) use = fits, why = "a video is being recorded: only a whole multiple of its rate is even";
    }
    s_counts = use == planned;
    s_use = use;
    s_above = use != 0;
    rsx_high_rate_auto_set(s_use, s_menu_use);
    static int said;
    if (++said > 60) return;
    char many[32] = "cars not counted", at[24] = "60 times";
    if (cars > 0) snprintf(many, sizeof many, "%d car%s", cars, cars == 1 ? "" : "s");
    if (use) snprintf(at, sizeof at, "up to %.4g times", use / 1000.0);
    fprintf(stderr, "[auto] this race is drawn %s a second (%s; screen %.2f Hz, %s): %s\n", at, many, s.mhz / 1000.0,
            s.sync <= 0 ? "vertical sync off" : s.follows == 1 ? "it follows the pictures" : s.follows == 0 ? "a fixed rate" : "taken as a fixed rate", why);
}

void track_loads()
{
    std::string measured;
    for (int k = 0; k < rule::kKinds; k++) {
        const auto& m = s_rule.kind[k].m;
        if (!m.enough()) continue;
        const auto part = [&](int i) { return m.tenth(i) < 0.0f ? -1.0 : 100.0 * m.tenth(i); };
        char b[260];
        snprintf(b, sizeof b, "%s%d s with %s cars, %d with lost pictures, %d with a slow race, %d with Automatic detail at work; card busy up to %.0f %%, busiest thread %.0f %%, the drawing's "
                 "own %.0f %%, commands %.0f %%", measured.empty() ? "" : "; ", m.raced, k == rule::kFew ? "few" : k == rule::kSome ? "some" : "many", m.lost, m.slow, m.cut, part(0), part(1), part(2),
                 100.0 * m.pool);
        measured += b;
    }
    if (measured.empty()) return;                 // the menus' course pictures load too
    const bool changed = s_rule.load(screen_now());
    s_unsaved = true;
    if (changed) apply();
    static int said;
    if (++said > 60) return;
    static const char* const sh[3] = {"Standard", "High", "Ultra"};
    const rule::plan& p = s_rule.p;
    const auto rate = [&](int k) { return p.rate[k] ? p.rate[k] / 1000.0 : 60.0; };
    fprintf(stderr, "[auto] a track loads: %d lines, %.4g/%.4g/%.4g pictures a second with few/some/many cars, shadows %s, exact pixels %s, reflections x%d, detail distance x%.1f. %s%s: %s. "
                    "Measured: %s\n", s_rule.lines(p), rate(0), rate(1), rate(2), sh[p.shadows], s_rule.exact(p) ? "on" : "off", 1 << p.reflections, rule::factor(p.distance),
            changed ? "New: " : "As before", changed ? s_rule.step : "", s_rule.why, measured.c_str());
}

}  // namespace

float gt5_auto_distance(void) { return s_rule.opt.distance ? rule::factor(s_rule.p.distance) : 1.0f; }

void gt5_auto_second(bool race, float shown, float card, float thread, float pool)
{
    static unsigned long long t0, work0;
    static unsigned pics0, steps0, menu0;
    unsigned long long work;
    unsigned pics, steps, menu;
    const unsigned long long now = ps3_qpc_us();
    gt5_highfps_work_read(&work, &pics, &steps, &menu);
    const double span = (double)(now - t0);
    const unsigned dp = pics - pics0, ds = steps - steps0, dm = menu - menu0;
    const double busy = (double)(work - work0) / span;
    const bool first = !t0 || span > 1500000.0;
    t0 = now; work0 = work; pics0 = pics; steps0 = steps; menu0 = menu;
    if (first || !s_begun) return;
    const double beat = cellGcm_refresh_us();
    const auto due = [&](int rate) { return rate ? span * rate / 1e9 : span / beat; };
    gt5_auto_measure::one o = {shown, {card, thread, -1.0f}, -1.0f, pool, gt5_governor_step() > 0};
    if (race) {
        if (++s_raced == 20) rsx_screen_follows_look();           // Linux: the desktop has settled on it by now
        // A race's first seconds are shaders and the start's cameras. A second at 60 of a race that has more (pit work, a menu step
        // holds it, a moment at 30) says nothing about that rate.
        const bool high = gt5_highfps_serial() != 0, held = rsx_high_rate_stop() == 1;
        if (!s_counts || !s_in || s_raced <= 8 || s_above != high || (held && rsx_high_rate_auto())) return;
        if (dp >= 5) {                                            // the race's own pictures, where they are counted
            o.share = (float)(dp / due(s_use));
            o.work[gt5_auto_measure::kLoop] = (float)busy;
            if (ds) o.steps = (float)(ds * beat / span);
            if (s_no_limit && o.share > 1.0f)                     // more pictures than are reckoned with: what those would take
                for (float& w : o.work) w = w > 0.0f ? w / o.share : w;
        }
        s_rule.kind[s_kind].m.second(o);
        if (s_rule.kind[s_kind].m.enough()) s_unsaved = true;
        return;
    }
    if (s_in || dm < 5 || cellGcm_fast_beat_on() || !rsx_high_rate_auto() || rsx_high_rate_stop()) return;
    const auto s = screen_now();
    static int count;
    static const char* stop;                                      // Run cooler, a battery
    const bool more = s.most() >= 63000;
    if (more && count++ % 5 == 0) stop = stops();
    if (stop || !more) {
        if (s_menu_use) { s_menu_use = 0; rsx_high_rate_auto_set(s_use, 0); }
        return;
    }
    const int was = s_menu_use;
    if (was == s_rule.menus.rate) {
        o.share = (float)(dm / due(was));
        s_rule.menus.m.second(o);
        const gt5_auto_measure m = s_rule.menus.m;
        static int said;
        if (s_rule.menu(s)) {
            s_unsaved = true;
            if (++said <= 20)
                fprintf(stderr, "[auto] the menus are drawn %.4g times a second (were %.4g): %d of %d s with lost pictures, card busy up to %.0f %%, busiest thread %.0f %%\n",
                        s_rule.menus.rate ? s_rule.menus.rate / 1000.0 : 60.0, was ? was / 1000.0 : 60.0, m.lost, m.raced, 100.0 * m.tenth(0), 100.0 * m.tenth(1));
        }
    }
    if (s_rule.menus.rate != was) { s_menu_use = s_rule.menus.rate; rsx_high_rate_auto_set(s_use, s_menu_use); }
}

// At every vertical blank. 0 when nothing here is on Automatic.
int gt5_auto_beat(void)
{
    static unsigned seen;
    static int waits;
    first_look();
    settings();
    if (!s_begun) return 0;
    const bool any = s_rule.opt.any() || rsx_high_rate_auto();
    static bool told;
    if (any && !told && !s_found.load(std::memory_order_relaxed)) {
        told = true;
        fprintf(stderr, "[auto] the loading of tracks wasn't found in this executable: everything stays as it starts\n");
    }
    const float shown = rsx_full_size_share();
    if (shown > 0.0f && fabsf(shown - s_shown) > 0.001f) { s_shown = shown; s_unsaved = true; }
    const unsigned loads = s_loads.load(std::memory_order_relaxed);
    if (loads != seen) { seen = loads; waits = 300; }
    const long long view = gt5_race_view_age_ms();
    const bool on = view >= 0 && view < 1000;
    if (on && !s_in) race_begins();
    s_in = on;
    if (s_unsaved && (view < 0 || view > 3000)) keep();
    if (waits) {
        waits--;                                  // a race still on the screen: within the next 5 seconds or not at all
        if (!on) { waits = 0; if (any) track_loads(); }
    }
    return any;
}

uint32_t gt5_auto_find(void)
{
    const uint32_t vt = gt5_find_vtable("N8GTRender19AsyncCourseRendererE");
    const uint32_t opd = vt ? gt5_find_slot_opd(vt, 3) : 0, code = gt5_find_opd_code(opd);
    if (!code || !gt5_find_slot_opd(vt, 20)) return 0;
    // It keeps the course's settings, its second argument, right at its start: mr r27,r4; mr r4,r3.
    for (uint32_t ea = code; ea < code + 0x40; ea += 4)
        if (gt5_find_rd32(ea) == 0x7C9B2378u && gt5_find_rd32(ea + 4) == 0x7C641B78u) return opd;
    return 0;
}
