// Automatic detail (src/gt5_governor.cpp) against PCs made of numbers: how many pictures a second each makes at each step, and how fast
// the race runs on it. What it must do: nothing on a PC that keeps up, whatever the screen shows; the steps a slow processor needs; and
// where a step wins nothing, give it back and not try it again in every race.
static int s_processors = 16;
#define GT5_GOV_PROCESSORS s_processors
#include "../src/gt5_governor.cpp"

static uint32_t s_shown;
static int s_photo;                                        // a large photo is taken, drawn with so many times the window's lines
static int s_mhz = 59940, s_sync = 1, s_drives;
static float s_metres;
static double s_first;
static unsigned s_cars;
extern "C" {
volatile unsigned g_gt5_settings_gen;
void ps3_on_loaded(void (*)(void)) {}
double gt5_setting_float(const char* key, double if_unset) { return !strcmp(key, "GT5_AUTO_DETAIL_FIRST") && s_first > 0.0 ? s_first : if_unset; }
int gt5_setting_is(const char*, const char*) { return 0; }
size_t gt5_setting_str(const char*, char* b, size_t n) { if (n) b[0] = 0; return 0; }
void gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*) {}
uint32_t cellGcm_flip_present_count(void) { return s_shown; }
int rsx_frame_rate_has_switch(void) { return 0; }
int rsx_frame_rate_chosen30(void) { return 0; }
int rsx_rate_requests(void) { return 0; }
int rsx_photo_wanted(void) { return s_photo; }
void rsx_high_rate_screen_read(int* mhz, int* sync) { *mhz = s_mhz; *sync = s_sync; }
int gt5_cool_level(void) { return 0; }
int gt5_car_detail_found(void) { return 1; }
int gt5_car_passes_found(void) { return 1; }
int gt5_world_shadow_found(void) { return 1; }
void gt5_carlod_gov_attach(int) {}
void gt5_carlod_gov_caps(float, float, float, int, int, int) {}
unsigned gt5_carlod_gov_draws(void) { return s_cars; }
int gt5_car_shadow_rough_found(void) { return 1; }
void gt5_carlod_gov_rough(int) {}
int gt5_carshadow_found(void) { return 1; }
int gt5_envshadow_found(void) { return 1 | 8; }
int gt5_envshadow_gov_attach(void) { return 1; }
void gt5_envshadow_gov_rate(int) {}
int gt5_envshadow_gov_far(int) { return 1; }
void gt5_ticks_wrap_for_governor(void) {}
int gt5_world_detail_found(void) { return 1; }
void gt5_carlod_gov_world(float) {}
int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
int gt5_telemetry_found(void) { return 1; }
int gt5_car_state_fresh(void) { return s_drives; }
int gt5_car_state_read(Gt5CarState* s) { memset(s, 0, sizeof *s); s->total_distance_m = s_metres; return 1; }
}

static double s_now = 1e6;
static int s_deep, s_wrong;
static double s_first_down;                                // seconds into the race, -1 = never
static double s_hitch_every, s_hitch_ms;                   // stops of the picture: how often (ms), how long
static bool s_hitch_all;                                   // ... in which the race's own thread stands too
static void run(double seconds, double (*fps)(int), double (*clock)(int))
{
    static double due, tick;
    const double end = s_now + seconds * 1e6, from = s_now;
    for (; s_now < end; s_now += 1000.0) {
        const int at = gt5_governor_step();
        const bool stop = s_hitch_every > 0.0 && fmod((s_now - from) / 1000.0, s_hitch_every) < s_hitch_ms;
        if (stop && s_hitch_all) continue;
        if (!stop) due += fps(at) / 1000.0;
        for (; due >= 1.0; due -= 1.0) { s_shown++; s_cars += 24; }
        tick += clock(at) * 59.94 / 1000.0;
        for (; tick >= 1.0; tick -= 1.0) {
            if (s_drives) s_metres += 0.5f;
            gt5_governor_pass(s_now, 16683.0, 0);
        }
        if (at > s_deep) { s_deep = at; if (s_first_down < 0.0) s_first_down = (s_now - from) / 1e6; }
    }
}
static void race(double seconds, double (*fps)(int), double (*clock)(int))
{
    s_deep = 0; s_first_down = -1.0; s_metres = 0.0f; s_drives = 1;
    run(seconds, fps, clock);
    s_drives = 0;
    run(130.0, fps, clock);                                // the race is over
}
static void want(const char* what, bool ok)
{
    printf("%s  %s (deepest step %d, first at %.0f s)\n", ok ? "right" : "WRONG", what, s_deep, s_first_down);
    if (!ok) s_wrong++;
}
static double real(int) { return 1.0; }
static double all(int) { return 59.94; }
static double fifty(int) { return 50.0; }
static double thirty(int) { return 30.0; }
static double limited(int) { return 45.0; }                // the card, or a limiter: no step wins anything
static double slow(int step) { return fmin(59.94, 44.0 + 3.0 * step); }
static double s_began;                                     // when the race began
static double two_enough(int step) { return step >= 2 ? 59.94 : step == 1 ? 57.0 : 52.0; }
static double busy_first(int step) { return s_now - s_began < 20e6 ? 42.0 : two_enough(step); }    // something else holds the first 20 s back
static double slow_clock(int step) { return fmin(1.0, 0.88 + 0.03 * step); }

int main()
{
    race(120, all, real);
    want("a PC that keeps up is left alone", s_deep == 0);
    s_mhz = 50000;
    race(120, fifty, real);
    want("a 50 Hz screen with vertical sync isn't a slow PC", s_deep == 0);
    s_sync = 0;
    race(120, fifty, real);
    want("without vertical sync 50 pictures are too few", s_deep > 0);
    g_gt5_settings_gen++;
    s_sync = 1; s_mhz = 30000;
    race(120, thirty, real);
    want("nor is a 30 Hz television", s_deep == 0);
    s_mhz = 144000;
    race(60, limited, real);
    want("45 pictures and a fast screen: it tries", s_deep >= 3 && s_first_down < 5.0);
    want("... and gives them back", s_list[s_pos] == 0);
    race(100, limited, real);
    want("the next race doesn't begin with the same try", s_deep == 0);
    race(200, limited, real);
    want("a longer one tries again", s_deep >= 3 && s_first_down > 115.0);
    race(60, limited, slow_clock);
    want("a race that runs slow is helped at once", s_deep > 0 && s_first_down < 6.0);
    g_gt5_settings_gen++;
    for (s_photo = 1; s_photo <= 4; s_photo *= 2) {
        race(60, slow, real);
        want("while a large photo is taken nothing is held down", s_deep == 0);
    }
    s_photo = 0;
    race(120, slow, real);
    want("a slow processor gets the steps it needs", s_deep >= 4 && s_first_down < 5.0);
    const int found = s_learned;
    race(60, slow, real);
    want("... and the next race begins with them", found >= 3 && s_start_step >= 3);
    // a race whose first 20 s something else held back, and which then needed two steps: the next one must not wait two minutes for them
    g_gt5_settings_gen++; s_learned = -1;
    s_began = s_now; race(200, busy_first, real);
    want("something else first, then two steps are enough", s_deep >= 2);
    race(200, two_enough, real);
    want("... and the next race has them at once", s_deep >= 2 && s_first_down < 3.0);
    // pictures that stand still for a moment now and then, as while shaders are built: nothing a step could help
    g_gt5_settings_gen++; s_learned = 0; s_mhz = 59940;
    s_hitch_every = 1000; s_hitch_ms = 300;
    race(60, all, real);
    want("a stop of a third of a second every second: left alone", s_deep == 0);
    s_hitch_every = 2500; s_hitch_ms = 1400;
    race(60, all, real);
    want("longer ones: left alone", s_deep == 0);
    s_hitch_every = 700; s_hitch_ms = 90;
    race(60, all, real);
    want("short ones: left alone", s_deep == 0);
    s_hitch_every = 2000; s_hitch_ms = 55;
    race(60, all, real);
    want("... and of three pictures", s_deep == 0);
    s_hitch_every = 20000; s_hitch_ms = 300; s_hitch_all = true;
    race(100, all, real);
    want("one in which the race stands too, every 20 seconds: left alone", s_deep == 0);
    s_hitch_every = 3000;
    race(100, all, real);
    want("... every three", s_deep == 0);
    s_hitch_every = 700; s_hitch_ms = 90; s_hitch_all = false;
    race(60, slow, real);
    want("a slow processor with such stops gets its steps", s_deep >= 4 && s_first_down < 5.0);
    g_gt5_settings_gen++; s_learned = 0;
    s_hitch_every = 125; s_hitch_ms = 80;
    race(60, all, real);
    want("eight a second are no single stops", s_deep > 0);
    s_hitch_every = 0;
    // a small processor: its first race begins with less, and one that keeps up has all of it back before the race is two minutes old
    s_lp = s_processors = 4; s_learned = -1; s_start_step = -1;
    g_gt5_settings_gen++;
    race(120, all, real);
    want("four processors begin with less", s_deep == 4 && s_first_down >= 0.0);
    want("... and get it all back", s_list[s_pos] == 0);
    printf("%d wrong\n", s_wrong);
    return s_wrong != 0;
}
