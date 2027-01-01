// gt5_newrace.h - whether the race the player drives is another one than a moment ago, or this one from the start. Told from the lap and its
// clock, looked at with every update: gt5_chat.cpp and gt5_rules.cpp.
#pragma once

#include <stdint.h>

struct Gt5NewRace {
    int lap = -1;
    uint32_t ms = 0;
    double back = -1.0, up = -10.0;                                       // when the clock went back within a lap (-1 = it didn't), when the lap went up
    bool over = false;

    // The clock starts again at every line, just before the lap counts or just after (1.00). So a clock that goes back is a race started again
    // only when the lap goes up neither in the half second after it nor in the second before.
    bool look(double now, int l, uint32_t t, bool finished)
    {
        bool yes = lap < 0 || l < lap || (over && !finished);
        if (l > lap) { back = -1.0; up = now; }
        else if (l == lap && !finished && t + 1000 < ms && now - up > 1.0) back = now;
        if (back >= 0.0 && now - back > 0.5) yes = true;
        if (yes) back = -1.0;
        lap = l; ms = t; over = finished;
        return yes;
    }
    void moved(int l, uint32_t t) { lap = l; ms = t; back = -1.0; }       // the race was wound back: still the same one
};
