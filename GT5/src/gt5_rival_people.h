// gt5_rival_people.h -- who the opponents are (gt5_rival.cpp): how each of them drives. The twelve of the rivals' ladder (scripts/
// career_rivals.py) have a character of their own; everybody else gets one from the name, the same in every race. No game in here.
#pragma once

#include "gt5_rival_driver.h"

namespace rival {

enum Level { OFF = 0, RELAXED, NORMAL, STRONG };

inline uint32_t hash_of(const char* s, uint32_t h = 2166136261u)
{
    for (; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
    return h;
}

//                               pace  brave attack defend steady smooth patience temper early
inline Person ladder_person(int step)       // 1..12, in the order of RIVALS
{
    static const Person who[12] = {
        {0.55f, 0.20f, 0.35f, 0.30f, 0.80f, 0.90f, 0.80f, 0.10f, 0.60f},      // Nora Vance: careful and smooth
        {0.60f, 0.70f, 0.75f, 0.45f, 0.45f, 0.35f, 0.25f, 0.40f, 0.40f},      // Milo Garrick: light and quick, no patience
        {0.60f, 0.95f, 0.60f, 0.60f, 0.55f, 0.30f, 0.50f, 0.50f, 0.25f},      // Ida Brandt: brakes once a lap
        {0.65f, 0.25f, 0.45f, 0.70f, 0.30f, 0.60f, 0.60f, 0.35f, 0.70f},      // Theo Marsh: never lets anybody by, not always on the road
        {0.80f, 0.45f, 0.50f, 0.40f, 0.90f, 1.00f, 0.75f, 0.10f, 0.55f},      // Lena Okafor: smooth
        {0.60f, 0.60f, 0.95f, 0.50f, 0.15f, 0.10f, 0.10f, 0.90f, 0.35f},      // Ruben Salt: no plan
        {0.75f, 0.80f, 0.70f, 0.40f, 0.50f, 0.25f, 0.45f, 0.45f, 0.80f},      // Petra Lind: throws it in early
        {0.70f, 0.75f, 0.80f, 0.90f, 0.55f, 0.40f, 0.40f, 0.80f, 0.45f},      // Owen Thorne: the straights are his
        {0.85f, 0.55f, 0.55f, 0.50f, 0.85f, 0.75f, 0.65f, 0.20f, 0.50f},      // Aiko Tani: an engineer
        {0.85f, 0.65f, 0.50f, 1.00f, 0.80f, 0.55f, 0.60f, 0.65f, 0.40f},      // Viktor Hale: nobody has passed him
        {0.95f, 0.70f, 0.80f, 0.55f, 0.75f, 0.70f, 0.35f, 0.30f, 0.50f},      // Mara Quill: away from the start
        {1.00f, 0.85f, 0.70f, 0.80f, 0.95f, 0.60f, 0.70f, 0.25f, 0.45f},      // Silas Crane: the best of them
    };
    return who[std::min(std::max(step, 1), 12) - 1];
}

inline Person person_of(uint32_t h)
{
    Rng r;
    r.s = h | 1u;
    for (int i = 0; i < 8; i++) r.next();
    auto one = [&](float lo, float hi) { return lo + (hi - lo) * 0.5f * (r.unit() + r.unit()); };      // the middle is likelier
    Person p;
    p.pace = one(0.1f, 1.0f); p.brave = one(0.0f, 1.0f); p.attack = one(0.05f, 1.0f); p.defend = one(0.0f, 1.0f); p.steady = one(0.1f, 1.0f);
    p.smooth = one(0.0f, 1.0f); p.patience = one(0.0f, 1.0f); p.temper = one(0.0f, 0.95f); p.early = one(0.1f, 0.9f);
    return p;
}

// What the race's own numbers for a driver ask (percent, 0 = 100), and what the player chose.
inline float skill_of(int overall, int brakes, int corners)
{
    auto full = [](int v) { return v <= 0 || v > 200 ? 100.0f : (float)std::min(v, 110); };
    return clampf(1.0f - 0.25f * (1.0f - (full(overall) + full(brakes) + full(corners)) / 300.0f), 0.80f, 1.02f);
}
inline Tune tune_of(int level) { return level == RELAXED ? Tune{0.935f, 1.7f} : level == STRONG ? Tune{1.045f, 0.5f} : Tune{1.0f, 1.0f}; }
inline void bend_to(Person* p, int level)
{
    if (level == RELAXED) { p->attack *= 0.7f; p->defend *= 0.5f; p->temper *= 0.5f; }
    if (level == STRONG) { p->attack = std::min(1.0f, p->attack + 0.15f); p->defend = std::min(1.0f, p->defend + 0.1f); p->steady = std::min(1.0f, p->steady + 0.1f); }
}

// The tracks of gravel and snow, by the number of their course code: these drivers know tarmac only.
inline bool loose_ground(uint32_t course)
{
    static const uint16_t k[] = {0xEE, 0xF1, 0xF2, 0xF5, 0xF6, 0xFF, 0x103, 0x11D, 0x11E, 0x11F, 0x120, 0x121, 0x122, 0x136, 0x137, 0x138, 0x139, 0x147, 0x148, 0x149, 0x14A,
                                 0x168, 0x16A, 0x16B};
    for (uint16_t q : k) if (q == course) return true;
    return false;
}

}  // namespace rival
