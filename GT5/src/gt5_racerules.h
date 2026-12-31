// gt5_racerules.h - [rules] the rules mods bring along for a race (mods/<name>/rules.txt), as the rest of the port sees them: gt5_rules.cpp.
#pragma once

#include <stdint.h>

#include "gt5_chat.h"
#include "gt5_telemetry.h"

typedef struct Gt5RulesLook {      // what gt5_telemetry.cpp adds to the car's own numbers
    int32_t hands;                 // 0: the game's own driver has the car (before the start)
    int32_t wheels;                // 1: grip and load are known
    float grip[4], load[4];        // the ground under each wheel (1 a road), what rests on it (N)
    int32_t near_ok;               // 1: the other cars' places are known
    float ahead, behind, nearest;  // metres; 9999 = none
    float slide;                   // degrees between where the car points and where it goes
} Gt5RulesLook;

#define GT5_RULES_ROWS 6
typedef struct Gt5RulesShow {
    int32_t rows;
    char name[GT5_RULES_ROWS][64], num[GT5_RULES_ROWS][24];
} Gt5RulesShow;

#ifdef __cplusplus
extern "C" {
#endif
void gt5_rules_start(void);                                        // once, when the game is loaded (gt5_telemetry.cpp)
int gt5_rules_wanted(void);                                        // a mod with rules is on
int gt5_rules_reads_cars(void);                                    // .. and one of them asks for the other cars or the slide
int gt5_rules_reads_tyres(void);                                   // .. for the tyres
void gt5_rules_update(const Gt5CarState* st, const Gt5ChatRace* r, const Gt5RulesLook* l);     // at every update of the player's car
void gt5_rules_frame(void);                                        // once a picture, driving or not (gt5_telemetry_frame)
int gt5_rules_read(Gt5RulesShow* out);                             // 1: there is something to show over the race (any thread)
#ifdef __cplusplus
}
#endif
