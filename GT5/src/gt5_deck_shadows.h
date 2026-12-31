// The Steam Deck settings (linux/play.sh) shorten the sun's shadows because the cars cast none there. Cars that cast one again need the
// game's own reach: half of it ends just ahead of the player's car, and in the cockpit before that (xuyi224). gt5_carlod.cpp sets the
// reach, gt5_governor.cpp has to know the same.
#pragma once
#include <cstdlib>

extern "C" double gt5_setting_float(const char* key, double if_unset);      // ps3recomp runtime/settings/gt5_settings.h

// dist: PS3_SHADOW_DIST, layers: PS3_SHADOW_CASCADES (-1 = the game's), as they were read.
static inline void gt5_deck_shadows(double* dist, int* layers)
{
    static const bool deck = getenv("GT5_DECK_SHADOWS") != nullptr;
    if (!deck || gt5_setting_float("PS3_CAR_NO_SHADOW", 0.0) > 0.5) return;
    if (*dist == 50.0) *dist = 100.0;
    if (*layers == 2) *layers = -1;
}
