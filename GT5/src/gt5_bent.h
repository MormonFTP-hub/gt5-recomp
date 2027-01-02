// gt5_bent.h - a car that has hit something: a wheel points a little elsewhere, the engine gives less (gt5_damage.cpp, for the games before 2.01,
// which have nothing like it). Plain numbers without the game, so that linux/test_damage.cpp can drive cars into walls.
#pragma once

#include <math.h>
#include <stdint.h>
#include <string.h>

namespace gt5bent {

// How hard is how much. A hit is counted by how much speed it takes or gives (m/s); from `from` on something is bent, at `all` the most one hit can do.
struct Level { float from, all, angle, most, engine, engine_most, heals; };
constexpr Level kLevels[] = {
    {5.0f, 22.0f, 0.045f, 0.055f, 0.12f, 0.18f, 15.0f},        // light: 2.6 degrees, 12 % of the power, gone after a quarter of a minute (a hard hit: 20 s)
    {5.0f, 22.0f, 0.075f, 0.105f, 0.25f, 0.45f, 0.0f},         // strong: 4.3 degrees and 25 % at once, 6 degrees and 45 % after some; until the pits
};
inline const Level& level(int how) { return kLevels[how == 2]; }

constexpr float kKnock = 1.8f;           // m/s within one step (a sixtieth of a second): no tyre does that, only something in the way
constexpr float kPits = 2.5f;            // seconds a car stands before it is whole again

inline float clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// What a step looks like from outside. The world has x and y along the ground.
struct In {
    float dt = 1.0f / 60.0f, place[2] = {}, speed[2] = {}, axis[2] = {1.0f, 0.0f};      // axis: along the car, one way or the other
    float wheel[4][2] = {};              // where its wheels stand (FL FR RL RR)
    bool wheels = false;                 // .. and whether that is known
    bool service = true;                 // standing still now is a stop in the pits, standing somewhere else a new start; false: the player drives
};
enum What { NOTHING, HURT, WHOLE, PITS, ELSEWHERE };      // what a step did; whole again: it wore off, it stood in the pits, it was put somewhere else

struct Car {
    float bend[4];                       // radians a wheel points elsewhere
    float engine;                        // the share of its power that is gone
    float left;                          // seconds until it is whole again (light)
    float place[2], speed[2], sum[2], from[2];
    float quiet, stands, age, way;
    uint8_t on, knocked;

    void whole() { memset(bend, 0, sizeof bend); engine = 0.0f; left = 0.0f; }
    bool hurt() const { return engine > 0.0f || bend[0] != 0.0f || bend[1] != 0.0f || bend[2] != 0.0f || bend[3] != 0.0f; }
    // It goes away gently, over the last three seconds.
    float still(int how) const { return level(how).heals > 0.0f ? clamp(left / 3.0f, 0.0f, 1.0f) : 1.0f; }
    // How far wheel i points elsewhere at that speed. A car that hardly rolls isn't pushed about by it.
    float toe(int i, float v, int how) const { return bend[i] * still(how) * clamp((fabsf(v) - 2.0f) / 8.0f, 0.0f, 1.0f); }
    float power(int how) const { return 1.0f - engine * still(how); }

    What hit(const In& n, int how)
    {
        const Level& l = level(how);
        const float much = hypotf(sum[0], sum[1]);
        if (much < l.from) return NOTHING;
        const float f = clamp((much - l.from) / (l.all - l.from), 0.0f, 1.0f), hard = 0.3f + 0.7f * f;
        const float at[2] = {-sum[0] / much, -sum[1] / much};                       // towards what it hit
        const float fl = hypotf(n.axis[0], n.axis[1]), s = (way < 0.0f ? -1.0f : 1.0f) / (fl > 0.1f ? fl : 1.0f);
        const float front = clamp((at[0] * n.axis[0] + at[1] * n.axis[1]) * s, -1.0f, 1.0f);
        // The wheel that is nearest to it; the one beside or behind that gets a little.
        float best = -1e9f, reach[4];
        int w = front >= -0.3f ? 0 : 2;
        const float mx = 0.25f * (n.wheel[0][0] + n.wheel[1][0] + n.wheel[2][0] + n.wheel[3][0]), my = 0.25f * (n.wheel[0][1] + n.wheel[1][1] + n.wheel[2][1] + n.wheel[3][1]);
        if (n.wheels)
            for (int i = 0; i < 4; i++) {
                reach[i] = (n.wheel[i][0] - mx) * at[0] + (n.wheel[i][1] - my) * at[1];
                if (reach[i] > best) { best = reach[i]; w = i; }
            }
        for (int i = 0; i < 4; i++) {
            const float part = i == w ? 1.0f : (i ^ w) == 1 || (i ^ w) == 2 ? 0.25f : 0.0f;
            if (part == 0.0f) continue;
            const float sign = bend[i] != 0.0f ? (bend[i] < 0.0f ? -1.0f : 1.0f) : i & 1 ? -1.0f : 1.0f;      // once bent, further the same way
            bend[i] = clamp(bend[i] + sign * part * hard * l.angle, -l.most, l.most);
        }
        engine = clamp(engine + hard * l.engine * (0.35f + 0.65f * clamp(front, 0.0f, 1.0f)), 0.0f, l.engine_most);
        if (l.heals > 0.0f) left = l.heals + 5.0f * f;
        return HURT;
    }

    // Further on than it can have driven: it was put there.
    float further(const In& n) const
    {
        const float moved = hypotf(n.place[0] - place[0], n.place[1] - place[1]);
        return on && moved > 3.0f + 3.0f * (hypotf(speed[0], speed[1]) + hypotf(n.speed[0], n.speed[1])) * n.dt ? moved : 0.0f;
    }

    What step(const In& n, int how)
    {
        const float v = hypotf(n.speed[0], n.speed[1]), was = hypotf(speed[0], speed[1]);
        if (!(v < 200.0f) || !(n.dt > 0.0f)) return NOTHING;
        What what = NOTHING;
        const bool put = further(n) > 0.0f;
        if (put && !n.service) {                                                     // stuck in a wall, the game takes it out while the player drives: no better for it
            sum[0] = sum[1] = quiet = stands = age = 0.0f;
            knocked = 0;
        } else if (!on || put) {                                                     // new here, or put somewhere else: the race starts (over)
            const bool h = on && hurt();
            memset(this, 0, sizeof *this);
            on = 1;
            what = h ? ELSEWHERE : NOTHING;
        } else {
            age += n.dt;
            const float dx = n.speed[0] - speed[0], dy = n.speed[1] - speed[1];
            // A car that stood is set rolling by the game, one that is stopped to the last bit too: nobody hit it.
            const bool games = was < 0.5f || (n.speed[0] == 0.0f && n.speed[1] == 0.0f) || age < 1.0f;
            if (!games && hypotf(dx, dy) > kKnock * n.dt * 60.0f) {
                sum[0] += dx; sum[1] += dy;
                quiet = 0.0f;
                knocked = 1;
            } else quiet += n.dt;
            if (games) { sum[0] = sum[1] = 0.0f; knocked = 0; }
            if (knocked && quiet > 0.05f) { what = hit(n, how); sum[0] = sum[1] = 0.0f; knocked = 0; }
            if (v > 5.0f && !knocked) way = n.speed[0] * n.axis[0] + n.speed[1] * n.axis[1] < 0.0f ? -1.0f : 1.0f;
            stands = v < 0.3f && n.service ? stands + n.dt : 0.0f;
            if (left > 0.0f && (left -= n.dt) <= 0.0f && hurt()) { whole(); what = WHOLE; }
            if (stands > kPits && hurt()) { whole(); what = PITS; }
        }
        place[0] = n.place[0]; place[1] = n.place[1];
        speed[0] = n.speed[0]; speed[1] = n.speed[1];
        return what;
    }
};

}  // namespace gt5bent
