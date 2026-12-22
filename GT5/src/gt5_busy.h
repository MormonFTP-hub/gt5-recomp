// gt5_busy.h -- gt5_threadstats.cpp's question to gt5_busy.cpp.
#pragma once
// Once a period: the game's own thread that used the most processor time (its name as set: "ppu <guest name>"), what it
// used and what the whole game used (100 = one core), the machine's processors, seconds since the start. Looks at that
// thread for a second and a half when it is at its limit and prints the [busy] lines; returns at once otherwise.
void gt5_busy_period(const char* name, unsigned long tid, double used, double whole, unsigned long cores, double up_s);
