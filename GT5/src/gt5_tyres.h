// gt5_tyres.h - [tyres] GT5_TYRES=1: tyres that heat up, wear, lock flat and pick up marbles, on a road that gets rubber. See gt5_tyres.cpp.
#pragma once

#include <stdint.h>

typedef struct Gt5TyreShow {       // the player's tyres; front left, front right, rear left, rear right
    float strip[4][3];             // degrees: inside, middle, outside of the tread
    float carcass[4], bar[4];
    float worn[4];                 // 0 new .. 1 through
    float flat[4];                 // mm
    float grip[4];                 // 1 = the game's own tyre
    float grain[4], marbles[4];    // 0 .. 1
    float heat[4], zone[4][3];     // the tyre, and its strips, on the scale of the game's gauge: up to 80 cold, 120 just right, 150 too hot
    float rubber;                  // on the road under the car, 0 .. 1
} Gt5TyreShow;

#ifdef __cplusplus
extern "C" {
#endif
void gt5_tyres_start(void);                    // once, when the game is loaded (gt5_telemetry.cpp)
int gt5_tyres_found(void);                     // 1: the hooks are in this build
int gt5_tyrefeel_found(void);                  // 1: the wheel can be told how the front tyres are
int gt5_tyres_wanted(void);                    // 1: it is on, or the wheel wants the front tyres: which car is the player's is asked for
void gt5_tyres_take(uint32_t phys);            // the player's car (gt5_telemetry.cpp, with every update of it)
int gt5_tyres_read(Gt5TyreShow* out);          // 1: the player drives in a race that has them (any thread)
int gt5_tyres_now(void);                       // 1: the race last entered has them: its laps are marked
float gt5_tyres_shake(void);                   // 0..1 for the controller's vibration: a flat spot meets the road
#ifdef __cplusplus
}
#endif
