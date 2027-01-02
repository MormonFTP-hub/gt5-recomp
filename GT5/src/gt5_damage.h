// gt5_damage.h - the numbers of gt5_damage.cpp, by themselves so that linux/test_damage.cpp can go over them.
#pragma once
#include <stdint.h>
#include <string.h>

namespace gt5dmg {

// The game's one set of numbers for the dents of every car (its class CarDeform). A hit weaker than `weakest` leaves nothing. In each piece
// of the body the point nearest the hit gives way if it is nearer than `near` metres: the softer the body (`stiff`), the further, at most
// `step` for one hit and `all` for the whole race.
struct Number { uint32_t at; float games; };
constexpr Number kNumbers[] = {{0x04, 100}, {0x08, 2000}, {0x0C, 25}, {0x10, 20}, {0x14, 0}, {0x18, 0.5f}, {0x1C, 1},
                               {0x20, 0.1f}, {0x24, 0.3f}, {0x28, 0.5f}, {0x2C, 50}, {0x30, 300}};
constexpr uint32_t kWeakest = 0x04, kStiff = 0x08, kNear = 0x24, kStep = 0x2C, kAll = 0x30, kLong = 0x34;

struct Level { float weakest, stiff, near_, step, all; float hold, doors, others; bool fall; };
constexpr Level kLevels[] = {
    {100, 2000, 0.3f, 50, 300, 1, 1, 1, false},          // the game's own
    {70, 1000, 0.35f, 90, 600, 0.6f, 10, 1.3f, false},    // more
    {50, 450, 0.45f, 150, 1200, 0.35f, 50, 2, true},      // a lot
};
constexpr int kMost = (int)(sizeof kLevels / sizeof kLevels[0]) - 1;
inline const Level& level(int n) { return kLevels[n < 0 ? 0 : n > kMost ? kMost : n]; }

inline float number(int n, uint32_t at)
{
    const Level& l = level(n);
    switch (at) {
    case kWeakest: return l.weakest;
    case kStiff: return l.stiff;
    case kNear: return l.near_;
    case kStep: return l.step;
    case kAll: return l.all;
    }
    for (const Number& k : kNumbers) if (k.at == at) return k.games;
    return 0;
}

inline float rdf(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); v = __builtin_bswap32(v); float f; memcpy(&f, &v, 4); return f; }
inline void wrf(uint8_t* p, float f) { uint32_t v; memcpy(&v, &f, 4); v = __builtin_bswap32(v); memcpy(p, &v, 4); }

// Are these the dents' numbers, as the game or this file wrote them? (Another build of the game could keep something else there.)
inline bool ours(const uint8_t* p)
{
    for (int n = 0; n <= kMost; n++) {
        bool all = true;
        for (const Number& k : kNumbers) if (rdf(p + k.at) != number(n, k.at)) { all = false; break; }
        if (all) return true;
    }
    return false;
}
inline void put(uint8_t* p, int n) { for (const Number& k : kNumbers) wrf(p + k.at, number(n, k.at)); }

// How a part is hung on a car: how strongly, how likely it comes loose once that is used up (0..1), and whether it may fall off as well.
struct Hold { float strong, loose; bool fall; };
inline Hold held(int n, bool door, Hold games)
{
    if (n <= 0) return games;
    const Level& l = level(n);
    const float loose = games.loose * (door ? l.doors : l.others);
    return {games.strong * l.hold, loose > 1 ? 1 : loose, games.fall || l.fall};
}

// Damage that slows the car, in a race's numbers (2.01 and later): two bits of the word at +0x40. 0 none, 1 it goes away by itself, 3 it stays until the pits.
constexpr uint32_t kSuffers = 0x40, kBits = 0x00300000u;
inline uint32_t suffers(uint32_t word, int how) { return word & kBits || how <= 0 ? word : word | (uint32_t)(how == 1 ? 1 : 3) << 20; }

}  // namespace gt5dmg
