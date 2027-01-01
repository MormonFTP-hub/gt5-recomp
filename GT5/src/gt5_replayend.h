// The replay that plays, as its own step sees it (gt5_replayend.cpp). Asked on the race's thread; used by gt5_director.cpp.
#pragma once
#include <stdint.h>

struct Gt5ReplayNow {
    uint32_t recording;      // its head in the game's memory: 0x280 bytes, "RPLY" first
    uint32_t steps;          // how many it has
    float clock;             // the step that is shown, with what is between two
    uint32_t race;           // the state of the race the last step gave, 0 = none
    uint32_t race_n;         // how much there is behind that address at most
};
extern "C" int gt5_replay_now(Gt5ReplayNow* out);      // 0: no replay plays
