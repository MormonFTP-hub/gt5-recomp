// gt5_roundtrees_api.h - see gt5_roundtrees.cpp
#pragma once
#include <stdint.h>

void gt5_roundtrees_ended(uint32_t heap);                  // a scene goes (gt5_memwatch.cpp), and the port's pieces for it with it
extern "C" int gt5_roundtrees_found(void);                 // 1: this version of the game has the place
extern "C" void gt5_roundtrees_second(int race, float full, float card);      // gt5_extradetail.cpp, once a second
