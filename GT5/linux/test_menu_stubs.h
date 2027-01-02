// test_menu_stubs.h - the parts of the game the in-game menu's pages ask, for test_menu_sdl.cpp: everything is found, so
// every row shows; nobody drives.
#include "gt5_telemetry.h"
#include "gt5_passcard.h"
#include "gt5_classes.h"
#include "gt5_ghostrace.h"
#include "gt5_party.h"
#include "gt5_chat.h"
#include "gt5_racerules.h"
#include "gt5_tyres.h"
static Gt5TyreShow s_tyres;        // [tyres] shown once a pressure is set
#include "gt5_courselive.h"
static Gt5ChatShow s_chat;         // [chat] phase 0: nothing
static int s_driving;              // [passcard] the test says when
static int s_on_screen = 1;       // ... and whether the race display is there
static Gt5PassCard s_card;
static int s_pad_kind = 3;         // what was pressed last: 1 keys, 2 an Xbox controller, 3 a PlayStation one
static int s_card_busy;            // the graphics card, percent; 0 = it doesn't say
YES(gt5_autopilot_found) NO(gt5_autopilot_lan) NO(gt5_autopilot_on) YES(gt5_bspeclight_found) YES(gt5_car_detail_found)
YES(gt5_cardirt_found) YES(gt5_roundtrees_found) YES(gt5_fineglass_found) YES(gt5_headlamps_power_found) YES(gt5_car_shadow_rough_found) YES(gt5_carshadow_found) YES(gt5_chasecam_found) YES(gt5_chaseswing_found) YES(gt5_hardmode_found) YES(gt5_rival_found) YES(gt5_hardcore_found) YES(gt5_headlamps_found) YES(gt5_stdcockpit_found) YES(gt5_cockpit_steady_found)
YES(gt5_tyres_found) YES(gt5_enginesound_found) YES(gt5_tyrefeel_found) YES(gt5_room_found) YES(gt5_splitbots_found) YES(gt5_pspcars_found) YES(gt5_freecam_found) YES(gt5_governor_found) YES(gt5_idlerate_menu_found)
YES(gt5_interior_found) YES(gt5_menufill_found) YES(gt5_mirror_found) YES(gt5_skincar_found) YES(gt5_orbit_found) YES(gt5_outside_fov_found)
NO(rsx_auto_res_now) YES(gt5_sunglare_found) YES(gt5_logos_found) YES(gt5_endurance_found) YES(gt5_engineer_found) YES(gt5_bumps_found) YES(gt5_rain_found) YES(gt5_damage_found) YES(gt5_director_found) YES(gt5_damage_car_found) YES(gt5_daylight_found) YES(gt5_wet_found) YES(gt5_units_found) YES(gt5_vibration_found) YES(gt5_world_detail_found) NO(ps3_display_wide)
static party::View s_party;        // a party game goes on when its time is set
int gt5_party_view(party::View* out) { *out = s_party; return s_party.at > 0.0; }
bool gt5_courselive_sheet(Gt5RoadSheet* o) { *o = Gt5RoadSheet(); return false; }      // [road] no road changes here
extern "C" {
int gt5_party_wanted(void) { return s_party.at > 0.0; }
int gt5_party_blind(void) { return 0; }
int gt5_car_passes_found(void) { return 3; }
int gt5_envshadow_found(void) { return 31; }
int gt5_hud_found(void) { return 7; }
int gt5_skip_found(void) { return 3; }
int gt5_world_shadow_found(void) { return 7; }
uint32_t gt5_hud_pieces_reach(void) { return ~0u; }
int gt5_autopilot_set(int) { return 0; }
int gt5_freecam_set(int) { return 0; }
void gt5_freecam_keys(unsigned) {}
void gt5_freecam_mouse(int, int) {}
void gt5_freecam_wheel(int) {}
void gt5_freecam_reset(void) {}
int gt5_freecam_follow(int) { return 0; }
void gt5_freecam_pad(int, unsigned, int, int, int, int, int, int) {}
int s_freecam;                                                            // [photo] 2: the free camera is on
unsigned s_freecam_moves = 1;
double s_lens[5];                                                         // the point of the lens the photo asked for last
int gt5_freecam_on(void) { return s_freecam != 0; }
int gt5_freecam_state(void) { return s_freecam; }
void gt5_freecam_lens(double ox, double oy, double focus, double jx, double jy) { s_lens[0] = ox; s_lens[1] = oy; s_lens[2] = focus; s_lens[3] = jx; s_lens[4] = jy; }
int gt5_freecam_lens_taken(void) { return 1; }      // the game has begun a picture with the last lens each time
unsigned gt5_freecam_moves(void) { return s_freecam_moves; }
double gt5_freecam_car_away(void) { return 5.0; }
// [shutter] gt5_shutter.cpp: the race stands, and something in it was moving; the moment the photo asked for last, in steps
int s_sh_can, s_sh_open, s_sh_with;
double s_sh_steps;
void gt5_shutter_open(int on) { s_sh_open = on; s_sh_steps = 0.0; }
int gt5_shutter_can(void) { return s_sh_open && s_sh_can; }
void gt5_shutter_set(double steps, int with_car) { s_sh_steps = steps; s_sh_with = with_car; }
// the renderer's side of a photo larger than the window (libs/video/rsx_photo_size.h); the test has a picture each time for it
int s_ph_want, s_ph_drawn, s_ph_most = 4, s_ph_point[2], s_ph_took[3];
void rsx_photo_want(int times) { s_ph_want = times; }
int rsx_photo_wanted(void) { return s_ph_want; }
int rsx_photo_drawn(void) { return s_ph_drawn; }
void rsx_photo_point(int x, int y) { s_ph_point[0] = x; s_ph_point[1] = y; }
int rsx_fg_shows(void) { return 0; }                     // rsx_framegen.h (asked on Windows only)
int rsx_photo_took(int* x, int* y) { *x = s_ph_took[1]; *y = s_ph_took[2]; return s_ph_took[0]; }
int gt5_freecam_pose(double pose[7]) { for (int i = 0; i < 7; i++) pose[i] = 0.0; pose[6] = 50.0; return 1; }
int gt5_music_next_song(void) { return 0; }
int gt5_music_prev_song(void) { return 0; }
int music_host_song(char*, int, char*, int, unsigned*) { return 0; }      // [song] no music of the player's own
unsigned gt5_race_course(void) { return 0; }
int music_host_nonstop(void) { return 0; }
int music_host_nonstop_live(void) { return 0; }
int music_host_levels(float*, int) { return 0; }
int gt5_menu_status_row(float*, float*) { return 0; }
int gt5_menu_loading(float*) { return 0; }
int gt5_replay_panel(float*, float*) { return 0; }
float gt5_race_gauges(void) { return 1.0f; }
int gt5_spotter_light(float*, float*) { return 0; }
int gt5_engineer_card(char*, size_t, float*, float*, int*) { return 0; }
int gt5_telemetry_found(void) { return 1; }
int gt5_telemetry_race_found(void) { return 1; }
int gt5_car_state_fresh(void) { return s_driving; }
int gt5_race_shown(void) { return s_on_screen; }
int gt5_hud_on_screen(void) { return s_on_screen; }
int gt5_car_state_read(Gt5CarState*) { return 0; }
void gt5_telemetry_steer_hint(float) {}
void gt5_telemetry_frame(void) {}
int gt5_radar_found(void) { return 1; }
int gt5_showcar_found(void) { return 1; }
int gt5_racesave_found(void) { return 1; }                                // [racesave]
int gt5_racesave_here(void) { return 1; }
int gt5_racesave_there(void) { return 1; }
int gt5_racesave_waiting(void) { return 0; }
void gt5_racesave_save(void) {}
void gt5_racesave_go(void) {}
int gt5_rewind_found(void) { return 1; }                                  // [rewind]
int gt5_rewind_here(void) { return 1; }
int gt5_rewind_going(void) { return 0; }
int gt5_rewound_now(void) { return 0; }
void gt5_rewind_button(int, int) {}
int gt5_passcard_found(void) { return 1; }
int gt5_passcard_rows_found(void) { return 1; }
int gt5_passcard_beyond_latin(void) { return s_card.name[0] && passcard::beyond_latin(s_card.name); }
int gt5_tyres_read(Gt5TyreShow* out) { *out = s_tyres; return s_tyres.bar[0] > 0.0f; }
int gt5_passcard_read(Gt5PassCard* out) { if (s_card.alpha <= 0.0f) return 0; *out = s_card; return 1; }
static Gt5RulesShow s_rules_show;
int gt5_rules_read(Gt5RulesShow* out) { if (!s_rules_show.rows) return 0; *out = s_rules_show; return 1; }
int gt5_chat_read(Gt5ChatShow* out) { if (!s_chat.phase) return 0; *out = s_chat; return 1; }
static Gt5ClassView s_class_view;                                         // [classes] the test says what
int gt5_classes_read(Gt5ClassView* out) { if (!s_class_view.classes) return 0; *out = s_class_view; return 1; }
int gt5_classes_letter(uint32_t entry) { return s_class_view.classes ? 'A' + (int)entry % s_class_view.classes : 0; }
static int s_radar_cars;                                                     // [radar] the test says how many
int gt5_radar_read(Gt5Radar* out, float range)
{
    if (!s_radar_cars) return 0;
    *out = {};
    for (int i = 0; i < s_radar_cars && i < GT5_RADAR_MAX; i++) {
        Gt5RadarCar& c = out->car[out->count++];
        c.ahead = (i & 1 ? 1.0f : -1.0f) * range * (0.12f + 0.13f * (float)i); c.right = (i % 3 - 1) * 4.0f + 1.0f; c.dir_ahead = 1.0f;
        c.dist = sqrtf(c.ahead * c.ahead + c.right * c.right); c.entry = i;
    }
    return 1;
}
int gt5_ghostrace_wanted(void) { return 0; }                              // [ghosts] test_ghostrace.cpp has them
int gt5_ghostrace_beyond_latin(void) { return 0; }
int gt5_ghostrace_read(Gt5GhostPicture*) { return 0; }
int gt5_radar_world(Gt5RadarWorld*) { return 0; }
const char* inl_profile_in_use(int) { return ""; }
float g_test_shape = 16.0f / 9.0f;             // three screens side by side where it is wider than any one is
float ps3_display_aspect(void) { return g_test_shape; }
int ps3_display_triple(float* hidden) { if (hidden) *hidden = 0.0f; return g_test_shape >= 3.7f; }
int ps3_display_triple_could(void*) { return g_test_shape >= 3.7f; }
void ps3_display_full(void*, int rect[4]) { rect[0] = rect[1] = rect[2] = rect[3] = 0; }
int rsx_auto_res_own(void) { return 1080; }
int rsx_auto_res_most(void) { return 2160; }
int rsx_auto_res_top(void) { return 0; }
long long ps3_savedata_since_ms(void) { return -1; }
int s_race_pause = -1;
int cellPad_race_pause_state(void) { return s_race_pause; }
int rsx_replay_on(void) { return 0; }
long long s_view_age = -1;
long long gt5_race_view_age_ms(void) { return s_view_age; }
volatile int g_pad_intercept;                                            // cellPad.c: no system dialog
volatile long g_rsx_cover, g_rsx_cover_steps;                            // rsx_cover.h
volatile long long g_rsx_steps_ms;
unsigned long long cellPad_now_ms(void) { return 0; }
void (*g_rsx_cover_take)(const unsigned char*, unsigned, unsigned, unsigned, unsigned, unsigned);
double ps3_display_picture_shape(unsigned w, unsigned h) { return (double)w / h; }
int gt5_auto_in_use(const char*, char*, size_t) { return 0; }
int gt5_units_own(int*, int*) { return 0; }
int cellPad_name(char* buf, int cap) { snprintf(buf, (size_t)cap, "DualSense"); return 1; }
int cellPad_symbol_device(void) { return s_pad_kind; }
int rsx_card_known(char*, size_t, unsigned* own_mb, int* shared) { *own_mb = 16000; *shared = 0; return 1; }
void rsx_card_time_read(unsigned long long* us, unsigned* pictures)     // as busy as the test says
{
    static unsigned long long at;
    static unsigned n;
    static Uint32 was = SDL_GetTicks();
    const Uint32 t = SDL_GetTicks();
    at += (unsigned long long)(t - was) * 10u * (unsigned)s_card_busy;
    was = t;
    n += s_card_busy != 0;
    *us = at;
    *pictures = n;
}
void ps3_host_language(char* out, size_t n) { snprintf(out, n, "en"); }
}
