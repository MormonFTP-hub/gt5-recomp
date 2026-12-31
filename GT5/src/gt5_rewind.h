// gt5_rewind.h - a race that runs backwards while a button is held (GT5_REWIND, gt5_rewind.cpp), for the rest of the port.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Something a feature keeps about the race outside the game's memory (what a tyre has gone through, what a driver has learned):
// said once at start-up, it goes back with the race. save writes `size` bytes of it as it is now, load takes them back; both
// are called on the race's thread between two steps, save every second step, so it should be small and quick (a few KB). What
// it says of the race in save has to be the same after load. 1: taken; 0: too late (a race has begun) or too many.
int gt5_rewind_part(const char* name, uint32_t size, void (*save)(void* to), void (*load)(const void* from));

// The same bytes may be taken up by a race in another session (gt5_racesave.h), where the game's things lie elsewhere: moves makes them right
// for it before load gets them, to(address then) = the address now, 0 = it isn't there. Without this a part isn't saved with a race.
int gt5_rewind_part_moves(const char* name, void (*moves)(void* kept, uint32_t (*to)(uint32_t ea)));

int gt5_rewound_now(void);       // 1: the race under way was wound back at least once. It sets no records anywhere in the port.
int gt5_rewind_going(void);      // 1: it goes back this moment, or stands still after it
int gt5_rewind_again(void);      // 1: it is at a moment it was at before: from the first step back until it is as far as it once was
int gt5_rewind_found(void);      // 1: this copy of the game has what it needs
int gt5_rewind_here(void);       // 1: the race under way may be wound back (any thread)

// The button, from whoever reads it: 0 the keyboard, 1 a controller, 2 a wheel. The last two say it with every report they read.
void gt5_rewind_button(int from, int held);

void gt5_rewind_session(int started);   // gt5_sessionwait.cpp: a race's session begins, or ends
#ifdef __cplusplus
}
#endif
