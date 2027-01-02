// gt5_stillpicture.h - see gt5_stillpicture.cpp
#pragma once
#include <stdint.h>

uint32_t gt5_stillpicture_find(void);          // the game's count of quick pictures in a row, 0 = not found
extern "C" void gt5_stillpicture_pass(void);   // once a refresh of the screen
