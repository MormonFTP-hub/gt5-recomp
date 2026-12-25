// gt5_headlamps.cpp - a car's headlights on whatever the light on the track (PS3_HEADLIGHTS; the row "Headlights"). Off (the
// game's own way) unless chosen. Written from the game's code; NOT seen in a race yet.
//
// What the game does (all five releases have the same code; addresses Europe 1.00 / 2.11):
//   - Each car in a race has a light mode, the game's LightingMode: 0 automatic, 1 off, 2 position lamps, 3 low beam, 4 high beam.
//     It comes from the race's own settings ("lighting_mode", automatic in nearly every event) when the car enters the race
//     (2.11 0x0016FFCC) and doesn't change after that.
//   - The car's drawing asks for it every frame (2.11 0x002BB850: slot +0x148 of the live car's class, 0x0032F72C / 0x002CF0A4). When
//     it is automatic, the light on the track where the car is decides: bright = off, dusk = position lamps, dark = low or high
//     beam. A track whose light never changes has no such measure: always off (0x002FB984 / 0x002BB9A0).
//   - R1 doesn't turn the lamps on: it switches between low and high beam (a bit in the word after the mode), and flashes them
//     where they are off (a premium car's; 0x002BB840).
// So nothing in the track's files forbids the lamps. What this does: the answer "automatic" becomes low or high beam by that
// same bit, for the car a player drives (bit 0x2 of the half word at +0x34 of its data, which only that car has) or for all.
// The mode in the race's own state is not touched, so nothing of it is saved, sent to others or recorded in a replay; a
// replay shows the lamps as the game does. An event that sets the lamps itself keeps its own.
// The lamps glow by the mode alone. Their light on the road goes to the course's list of moving lights, which every course
// has, night or not (2.11 0x003CBD84); how much of it one sees in the sun wasn't seen yet (no game was run).
#include "ppu_context.h"

#include <cstdint>
#include <cstdio>

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" volatile unsigned g_gt5_settings_gen;
extern "C" int gt5_setting_int(const char* key, int def);

namespace {

uint32_t s_mode_at;        // where a car's state keeps the mode (read from the hooked function); 0 = not this copy
int s_want;                // 0 the game's, 1 the player's car, 2 all cars
unsigned s_gen = ~0u;
bool s_said;

uint32_t rd32(uint32_t a) { const unsigned char* p = vm_base + a; return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
bool guest(uint64_t a) { return a >= 0x10000 && a < 0xCFFF0000ull && !(a & 3); }

void loaded()
{
    unsigned at = 0;
    if (!gt5_ppu_hook_in_build("car_light_mode", &at, nullptr) || !guest(at)) return;
    // lwz r9,0x10(r3); lbz r3,D(r9); blr
    const uint32_t a = rd32(at), b = rd32(at + 4), c = rd32(at + 8);
    if (a == 0x81230010u && (b & 0xFFFF0000u) == 0x88690000u && c == 0x4E800020u) s_mode_at = b & 0xFFFF;
}

struct AtLoad { AtLoad() { ps3_on_loaded(loaded); } } s_at_load;

}  // namespace

// For the menu: whether this copy of the game can have it.
extern "C" int gt5_headlamps_found(void) { return s_mode_at ? 1 : 0; }

// src/native/ppu_natives.txt, hook:car_light_mode: runs after the live car's "which light mode" (r3 on entry the car's view of the
// race, its +0x10 the car's state; the result the mode).
extern "C" void gt5_hook_car_light_mode(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    if (g_gt5_settings_gen != s_gen) {
        s_gen = g_gt5_settings_gen;
        const int v = gt5_setting_int("PS3_HEADLIGHTS", 0);
        s_want = v == 1 || v == 2 ? v : 0;
    }
    if (!s_want || !s_mode_at || (uint32_t)ctx->gpr[3] != 0) return;
    const uint32_t state = guest((uint32_t)r3) ? rd32((uint32_t)r3 + 0x10) : 0;
    if (!guest(state)) return;
    if (s_want == 1) {
        const uint32_t car = rd32(state + 8);
        if (!guest(car) || !(vm_base[car + 0x35] & 2)) return;
    }
    const bool high = (rd32(state + s_mode_at + 4) >> 19 & 1) != 0;
    ctx->gpr[3] = high ? 4 : 3;
    if (!s_said) {
        s_said = true;
        fprintf(stderr, "[headlights] on for %s: automatic becomes %s beam\n", s_want == 1 ? "the player's car" : "all cars", high ? "high" : "low");
    }
}
