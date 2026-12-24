// test_menu_stubs.h - the parts of the game the in-game menu's pages ask, for test_menu_sdl.cpp: everything is found, so
// every row shows; nobody drives.
#include "gt5_telemetry.h"
YES(gt5_autopilot_found) NO(gt5_autopilot_lan) NO(gt5_autopilot_on) YES(gt5_bspeclight_found) YES(gt5_car_detail_found)
YES(gt5_car_shadow_rough_found) YES(gt5_carshadow_found) YES(gt5_chasecam_found) YES(gt5_cockpit_steady_found)
YES(gt5_freecam_found) NO(gt5_freecam_on) NO(gt5_freecam_state) YES(gt5_governor_found) YES(gt5_idlerate_menu_found)
YES(gt5_interior_found) YES(gt5_mirror_found) NO(gt5_music_on) YES(gt5_orbit_found) YES(gt5_outside_fov_found)
NO(rsx_auto_res_now) YES(gt5_sunglare_found) YES(gt5_logos_found) YES(gt5_endurance_found) YES(gt5_units_found) YES(gt5_world_detail_found) NO(ps3_display_wide)
extern "C" {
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
void gt5_freecam_pad(int, unsigned, int, int, int, int, int, int) {}
void gt5_music_next_song(void) {}
void gt5_music_prev_song(void) {}
void gt5_spotter_try(int) {}
int gt5_telemetry_found(void) { return 1; }
int gt5_car_state_fresh(void) { return 0; }
int gt5_car_state_read(Gt5CarState*) { return 0; }
void gt5_telemetry_steer_hint(float) {}
void gt5_telemetry_frame(void) {}
int gt5_radar_found(void) { return 1; }
int gt5_radar_read(Gt5Radar*, float) { return 0; }
int gt5_radar_world(Gt5RadarWorld*) { return 0; }
const char* inl_profile_in_use(int) { return ""; }
float ps3_display_aspect(void) { return 16.0f / 9.0f; }
int rsx_auto_res_own(void) { return 1080; }
long long ps3_savedata_since_ms(void) { return -1; }
}
