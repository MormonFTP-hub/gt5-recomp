// gt5_racesave.h - a race put aside and taken up again another day (GT5_RACE_SAVE, gt5_racesave.cpp), for the rest of the port.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int gt5_racesave_found(void);      // 1: this copy of the game has what it needs
int gt5_racesave_here(void);       // 1: the race under way can be saved this moment (any thread)
int gt5_racesave_there(void);      // 1: a race was saved
int gt5_racesave_waiting(void);    // 1: the saved race goes in as soon as it is started again
void gt5_racesave_save(void);      // both return at once; a notice says how it went
void gt5_racesave_go(void);        // again: no longer

void gt5_racesave_reserve(uint32_t op, int mine);   // gt5_hardmode.cpp: a car goes onto the list of the race to come
int gt5_racesave_weather(uint8_t* numbers);         // gt5_rain.cpp: the race's numbers as it starts; 1: the saved race's were put in
#ifdef __cplusplus
}
#endif
