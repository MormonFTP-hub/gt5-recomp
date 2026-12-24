// gt5_autorate.cpp - Frame rate on Automatic (GT5_SPEED not set, or "auto"), which everybody has who never chose a rate:
// the screen's own rate where this PC holds it, else the best rate it holds that the screen shows evenly, else 60. The rules
// are in gt5_autorate.h; gt5_highfps.cpp draws the race and the menus at the rate chosen here. "60" is a choice of its own.
//
//   a track loads     each kind of race (up to 3 cars, up to 8, more) that was driven for 45 seconds since the last time is
//                     judged: up, down or as before
//   a race begins     its rate is settled, one line in the log says which and why, and it stays for that race and its replay
//   the menus         by their own seconds, whenever those say so
//   between sessions  scratch/measured_rates.txt, for one card. Other settings, or another build: what held stays, what
//                     didn't may be tried once more
//
// What stays at 60 whatever was measured:
//   Run cooler         less heat is what it is for
//   on battery         more than 60 empties it faster; Windows and Linux say so
//   frame generation   it is made for a game at 60 and fills the screen's rate itself
//   30 fps, watching   as before: more than 60 waits until those end
//   LAN, online        every player's game waits for the slowest: only a rate that already held twice is taken
//   the recorder       running when the race begins: only a whole multiple of the video's rate, so the video is even
// Nothing here touches the race's 60 steps a second (gt5_highfps.cpp).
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
#else
#include <dirent.h>
#endif

#include "gt5_autoquality.h"
#include "gt5_autorate.h"
extern "C" int rsx_draw_engine_enabled(void);     // libs/video/rsx_draw_engine.c: Vulkan

extern "C" size_t gt5_setting_str(const char* key, char* out, size_t n);
extern "C" int gt5_cool_level(void);                         // gt5_settings.c: Run cooler, 0 = off
extern "C" volatile unsigned g_gt5_settings_gen;
extern "C" unsigned long long ps3_qpc_us(void);
extern "C" unsigned cellGcm_refresh_us(void);
extern "C" int cellGcm_fast_beat_on(void);
extern "C" long long gt5_race_view_age_ms(void);             // gt5_freecam.cpp; below 0: no race view yet
extern "C" int gt5_race_cars(void);                          // gt5_telemetry.cpp: 0 = not known
extern "C" unsigned gt5_highfps_serial(void);                // gt5_highfps.cpp: 0 = no more than 60 now
extern "C" void gt5_highfps_work_read(unsigned long long* us, unsigned* pictures, unsigned* steps, unsigned* menu_pictures);
extern "C" int rsx_high_rate_auto(void);                     // libs/video/rsx_frame_rate.h, all of these
extern "C" void rsx_high_rate_auto_set(int race_mhz, int menu_mhz);
extern "C" int rsx_high_rate_stop(void);
extern "C" void rsx_high_rate_screen_read(int* mhz, int* sync, int* follows);
extern "C" void rsx_screen_follows_look(void);
extern "C" int rsx_frame_rate_net_talks(void);
extern "C" int rsx_card_known(char* name, size_t n, unsigned* own_mb, int* shared);

extern "C" int (*g_gt5_rec_fps)(void);
int (*g_gt5_rec_fps)(void) = nullptr;                        // gt5_menu.cpp, where there is a recorder: its rate while it runs, else 0

// 1 when a laptop runs on its battery, 0 when not or when there is none. For the test: a folder in place of Linux's own.
int gt5_autorate_battery(const char* folder = "/sys/class/power_supply")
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

constexpr char kFile[] = "scratch/measured_rates.txt";
// the refresh thread's alone, all of these
gt5_autorate_rule s_rule;
int s_seen_mhz, s_seen_follows = -1;      // what was last known of a screen of this rate
uint32_t s_key, s_setup;
bool s_begun, s_unsaved, s_in, s_counts;  // a race is on; its seconds count for its kind
int s_kind, s_use, s_menu_use;            // the race's kind and the rate it has; the menus'
int s_raced;                              // seconds of this race

uint32_t hash(uint32_t h, const char* p) { do h = (h ^ (unsigned char)*p) * 16777619u; while (*p++); return h; }

// The settings a picture's cost depends on, and the build.
uint32_t setup_now()
{
    static const char* const keys[] = {
        "GT5_RENDERER", "LD_RES_TARGET", "LD_RES_FILL", "PS3_VIDEO_MODE", "LD_AA", "LD_DLSS_SCALE", "LD_FRAMEGEN", "LD_SHADOWS", "LD_REFLECTIONS",
        "PS3_DETAIL_DIST", "PS3_CAR_DETAIL", "PS3_WORLD_DETAIL", "GT5_DETAIL", "PS3_RACE_CARS", "PS3_SHADOW_REACH", "PS3_TRACK_SHADOWS",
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

gt5_autorate_rule::screen screen_now()
{
    gt5_autorate_rule::screen s;
    s.even = !rsx_draw_engine_enabled();          // Vulkan shows a picture when it comes: half of 144 would wander on a fixed screen
    rsx_high_rate_screen_read(&s.mhz, &s.sync, &s.follows);
    if (s.mhz <= 0) return s;
    const int off = s.mhz - s_seen_mhz;
    if (off > 500 || off < -500) { s_seen_mhz = s.mhz; s_seen_follows = -1; }
    if (s.follows >= 0 && s.follows != s_seen_follows) { s_seen_follows = s.follows; s_unsaved = true; }
    s.follows = s_seen_follows;                   // a new session sees it only after some pictures; the last one knew
    return s;
}

void recall()
{
    char b[4096];
    FILE* f = fopen(kFile, "rb");
    if (!f) return;
    b[fread(b, 1, sizeof b - 1, f)] = 0;
    fclose(f);
    int mhz = 0, follows = -1;
    const char* const sc = strstr(b, "\nscreen ");
    if (!s_rule.read(b, s_key, s_setup)) {
        fprintf(stderr, "[frame-rate] Automatic: measured anew, the last session had another graphics card\n");
        return;
    }
    if (sc && sscanf(sc, "\nscreen %d %d", &mhz, &follows) == 2 && mhz > 0 && mhz <= 2000000 && follows >= -1 && follows <= 1) {
        s_seen_mhz = mhz;
        s_seen_follows = follows;
    }
}
void keep()
{
    char b[4096];
    size_t n = s_rule.write(b, sizeof b, s_key, s_setup);
    if (!n) return;
    n += (size_t)snprintf(b + n, sizeof b - n, "screen %d %d\n", s_seen_mhz, s_seen_follows);
    if (n < sizeof b && gt5_measured_keep(kFile, std::string(b, n))) s_unsaved = false;
}

// The card and the settings, when they have changed.
void settings()
{
    static unsigned gen;
    char card[160] = "";
    if ((s_begun && gen == g_gt5_settings_gen) || !rsx_card_known(card, sizeof card, nullptr, nullptr)) return;
    gen = g_gt5_settings_gen;
    const uint32_t setup = setup_now();
    if (!s_begun) {
        s_begun = true;
        s_key = hash(2166136261u, card);
        s_setup = setup;
        recall();
    } else if (setup != s_setup) {
        s_setup = setup;
        s_rule.other_build();                     // other costs: what was too much may fit now, and the other way round
        s_rule.other_sizes();
        s_rule.menus.m = gt5_rate_measure();
        s_counts = s_counts && s_use == s_rule.rows[s_kind].rate;
        s_unsaved = true;
    }
}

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
        std::thread([] { known.store(gt5_autorate_battery()); busy.store(false); }).detach();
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
    s_kind = s_rule.kind(cars);
    const gt5_autorate_rule::row& r = s_rule.rows[s_kind];
    int use = s_rule.begin(s_kind, s);
    const char* why = r.why;
    s_counts = false;
    s_raced = 0;
    const char* const stop = stops();
    const int video = g_gt5_rec_fps ? g_gt5_rec_fps() : 0;
    if (s.mhz <= 0) use = 0, why = "the screen's rate isn't known";
    else if (s.most() < 63000) use = 0, why = "the screen shows no more";
    else if (stop) use = 0, why = stop;
    else if (use && r.good < 2 && rsx_frame_rate_net_talks()) use = 0, why = "a LAN room or an online party: only a rate that held twice before";
    else if (use && video > 0) {
        int v[s_rule.kSteps], fits = 0;
        const int n = s_rule.steps(s, v);
        for (int i = 0; i < n && !fits; i++) {
            const double times = v[i] / 1000.0 / video;
            if (v[i] <= use && fabs(times - floor(times + 0.5)) < 0.01) fits = v[i];
        }
        s_counts = fits == use;
        if (fits != use) use = fits, why = "a video is being recorded: only a whole multiple of its rate is even";
    } else s_counts = true;
    s_use = use;
    rsx_high_rate_auto_set(s_use, s_menu_use);
    static int said;
    if (++said > 60) return;
    char many[32] = "cars not counted", at[24] = "60 times";
    if (cars > 0) snprintf(many, sizeof many, "%d car%s", cars, cars == 1 ? "" : "s");
    if (use) snprintf(at, sizeof at, "up to %.4g times", use / 1000.0);
    fprintf(stderr, "[frame-rate] Automatic: this race is drawn %s a second (%s; screen %.2f Hz, %s): %s\n", at, many, s.mhz / 1000.0,
            s.sync <= 0 ? "vertical sync off" : s.follows == 1 ? "it follows the pictures" : s.follows == 0 ? "a fixed rate" : "taken as a fixed rate", why);
}

}  // namespace

bool gt5_autorate_load(bool sizes_went_up)
{
    if (!s_begun || !rsx_high_rate_auto()) return false;
    struct { int raced, rate; float w[gt5_rate_measure::kAll]; int lost, slow; } was[gt5_autorate_rule::kClasses];
    for (int i = 0; i < s_rule.kClasses; i++) {
        const auto& r = s_rule.rows[i];
        was[i] = {r.m.raced, r.rate, {r.m.tenth(0), r.m.tenth(1), r.m.tenth(2)}, r.m.lost, r.m.slow};
    }
    const bool changed = s_rule.load(screen_now(), sizes_went_up);
    static int said;
    for (int i = 0; i < s_rule.kClasses; i++) {
        if (was[i].raced < gt5_rate_measure::kSeconds) continue;
        s_unsaved = true;
        if (++said > 40) continue;
        const auto rate = [](int v) { return v ? v / 1000.0 : 60.0; };
        const auto part = [](float v) { return v < 0.0f ? -1.0 : 100.0 * v; };
        fprintf(stderr, "[frame-rate] Automatic: %s: %.4g a second for the next (was %.4g): %s; %d s raced, %d with lost pictures, %d with a slow race; "
                        "card busy up to %.0f %%, busiest thread %.0f %%, the drawing's own %.0f %%\n",
                i == s_rule.kFew ? "races with up to 3 cars" : i == s_rule.kSome ? "races with 4 to 8 cars" : "races with more cars",
                rate(s_rule.rows[i].rate), rate(was[i].rate), s_rule.rows[i].why, was[i].raced, was[i].lost, was[i].slow,
                part(was[i].w[0]), part(was[i].w[1]), part(was[i].w[2]));
    }
    return changed;
}

void gt5_autorate_other_sizes(void) { s_rule.other_sizes(); }
bool gt5_autorate_on_battery(void) { return on_battery(); }

void gt5_autorate_second(bool race, float card, float thread)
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
    if (first || !s_begun || !rsx_high_rate_auto() || rsx_high_rate_stop()) return;
    const double beat = cellGcm_refresh_us();
    const auto due = [&](int rate) { return rate ? span * rate / 1e9 : span / beat; };
    if (race) {
        if (++s_raced == 20) rsx_screen_follows_look();           // Linux: the desktop has settled on it by now
        // A race's first seconds are shaders and the start's cameras. A second at 60 of a race that has more (pit work, a menu
        // step holds it) says nothing about that rate.
        if (!s_counts || !s_in || s_raced <= 8 || (s_use != 0) != (gt5_highfps_serial() != 0) || dp < 5) return;
        const float w[gt5_rate_measure::kAll] = {card, thread, (float)busy};
        s_rule.rows[s_kind].m.second((float)(dp / due(s_use)), w, ds ? (float)(ds * beat / span) : -1.0f);
        if (s_rule.rows[s_kind].m.raced >= gt5_rate_measure::kSeconds) s_unsaved = true;
        return;
    }
    if (s_in || dm < 5 || cellGcm_fast_beat_on()) return;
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
        const float w[gt5_rate_measure::kAll] = {card, thread, -1.0f};
        s_rule.menus.m.second((float)(dm / due(was)), w);
        const gt5_rate_measure m = s_rule.menus.m;
        static int said;
        if (s_rule.menu(s)) {
            s_unsaved = true;
            if (++said <= 20)
                fprintf(stderr, "[frame-rate] Automatic: the menus are drawn %.4g times a second (were %.4g): %d of %d s with lost pictures, card busy up to "
                                "%.0f %%, busiest thread %.0f %%\n", s_rule.menus.rate ? s_rule.menus.rate / 1000.0 : 60.0, was ? was / 1000.0 : 60.0,
                        m.lost, m.raced, 100.0 * m.tenth(0), 100.0 * m.tenth(1));
        }
    }
    if (s_rule.menus.rate != was) { s_menu_use = s_rule.menus.rate; rsx_high_rate_auto_set(s_use, s_menu_use); }
}

void gt5_autorate_beat(void)
{
    if (!rsx_high_rate_auto()) { s_in = s_counts = false; return; }
    settings();
    if (!s_begun) return;
    const long long view = gt5_race_view_age_ms();
    const bool on = view >= 0 && view < 1000;
    if (on && !s_in) race_begins();
    s_in = on;
    if (s_unsaved && (view < 0 || view > 3000)) keep();
}
