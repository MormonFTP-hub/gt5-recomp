// test_reflectturns.cpp - gt5_reflectturns.h on made-up races: which faces of the cars' reflections are drawn when.
//   - no picture draws nothing, no two neighbours differ by more than one face, and no face gets old;
//   - at 40 to 78 pictures a second no more than half of the faces are drawn, above that fewer, each side still 26 times a second;
//   - a side is never drawn together with the one opposite;
//   - all six at the start, after a gap, after a jump of the car, and for as long as two cars share the cube;
//   - a car that drives like a car is never taken for a jump or for two.
// Build: clang++ -std=c++17 -I../src test_reflectturns.cpp. Exit 0 = all right.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <initializer_list>
#include "gt5_reflectturns.h"
typedef gt5_reflect_turns T;
static uint32_t s_r = 11;
static double R(double lo, double hi) { s_r = s_r * 1664525u + 1013904223u; return lo + (hi - lo) * ((s_r >> 8) / 16777216.0); }
static int bad;
#define CHECK(c, ...) do { if (!(c) && bad++ < 20) { printf("line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int count(unsigned f) { int n = 0; for (; f; f &= f - 1) n++; return n; }

// A car on a round course, v m/s, seen every 1/fps s give or take `rough` of it.
struct drive {
    double t = 100.0, way = 0.0, v = 60.0, fps = 60.0, rough = 0.0, side = 0.0;
    void step() { const double dt = (1.0 + R(-rough, rough)) / fps; t += dt; way += v * dt; }
    void pos(float p[3]) const { const double r = 300.0 + side, a = way / 300.0; p[0] = (float)(r * cos(a)); p[1] = (float)(4.0 * sin(3.0 * a)); p[2] = (float)(r * sin(a)); }
};

static void steady(double fps, double v, double rough, int rate)
{
    T s; drive d; d.fps = fps; d.v = v; d.rough = rough;
    double drawn[6], longest[6] = {}, began = 0.0; float p[3];
    long faces = 0, runs = 0, all = 0; int last = 0, uneven = 0;
    for (int i = 0; i < 6; i++) drawn[i] = d.t;
    for (int i = 0; i < (int)(fps * 20.0); i++) {
        d.step(); d.pos(p);
        const unsigned f = s.run(d.t, p, rate);
        CHECK(f && !(f & ~(unsigned)T::ALL), "%.0f a second: faces %X", fps, f);
        if (!i) began = d.t;
        CHECK(d.t > began + T::kWarm - 1e-6 || f == T::ALL, "%.0f a second: the start draws %X", fps, f);
        for (int k = 0; k < 6; k++) if (f >> k & 1) { if (drawn[k] > 103.0) longest[k] = fmax(longest[k], d.t - drawn[k]); drawn[k] = d.t; }
        if (d.t < 103.0) { last = 0; continue; }
        runs++; faces += count(f); all += f == T::ALL;
        CHECK((f & 3) != 3 && (f & 48) != 48, "%.0f a second: two sides opposite each other, %X", fps, f);
        if (last && abs(count(f) - last) > 1) uneven++;
        last = count(f);
    }
    const double part = (double)faces / (double)runs / 6.0, each = 1.0 / 26.0 * (rate > 2 ? rate / 2.0 : 1.0);
    CHECK(!all && !uneven, "%.0f a second at %.0f m/s: %ld pictures with all six, %d uneven", fps, v, all, uneven);
    CHECK(part < 0.51, "%.0f a second: %.2f of the faces", fps, part);
    for (int k = 0; k < 6; k++) {
        const double most = fmax((k == 3 ? 4.0 : 2.0) / fps, each) * (1.0 + rough) + 1e-6;
        CHECK(longest[k] <= most * 1.05, "%.0f a second, every %d: face %d was %.0f ms old, at most %.0f", fps, rate, k, longest[k] * 1000.0, most * 1000.0);
    }
    if (!rough && v > 80.0) printf("%4.0f a second, PS3_ENVMAP_RATE %d: %.2f of 6 faces a picture; a side is at most %.0f ms old, the ground %.0f\n", fps, rate, part * 6.0,
                                   fmax(fmax(longest[0], longest[1]), fmax(longest[4], longest[5])) * 1000.0, longest[3] * 1000.0);
}

int main()
{
    for (const double fps : {30.0, 40.0, 50.0, 60.0, 75.0, 90.0, 120.0, 144.0, 165.0, 240.0, 360.0})
        for (const double v : {0.0, 0.3, 20.0, 83.0, 160.0})
            for (const double rough : {0.0, 0.3}) steady(fps, v, rough, 1);
    for (const int rate : {2, 3, 4, 6, 8}) steady(60.0, 83.0, 0.0, rate);

    {   // a gap, a jump, a rewind: all six once (after a gap for a second), then turns again
        T s; drive d; float p[3]; d.v = 83.0;
        for (int i = 0; i < 300; i++) { d.step(); d.pos(p); s.run(d.t, p); }
        d.way += 200.0; d.step(); d.pos(p);
        CHECK(s.run(d.t, p) == T::ALL, "a cut to a car 200 m on");
        d.step(); d.pos(p);
        CHECK(s.run(d.t, p) != T::ALL, "the picture after the cut");
        for (int i = 0; i < 120; i++) { d.step(); d.pos(p); s.run(d.t, p); }
        d.way -= 30.0; d.step(); d.pos(p);
        CHECK(s.run(d.t, p) == T::ALL, "30 m back");
        for (int i = 0; i < 120; i++) { d.step(); d.pos(p); s.run(d.t, p); }
        d.t += 0.4; d.pos(p);
        for (int i = 0; i < 59; i++) { CHECK(s.run(d.t, p) == T::ALL, "after a gap, picture %d", i); d.step(); d.pos(p); }
        for (int i = 0; i < 5; i++) { d.step(); d.pos(p); }
        CHECK(s.run(d.t + 0.1, p) != T::ALL, "a second and a bit after the gap");
        d.t += 0.12; d.step(); d.pos(p);                                        // a hitch of a tenth of a second is no gap
        CHECK(s.run(d.t, p) != T::ALL, "a slow picture");
        d.t -= 50.0; d.pos(p);
        CHECK(s.run(d.t, p) == T::ALL, "a clock that went back");
    }
    // Split screen: two cars take turns with the cube, side by side, one behind the other or far apart; from the third run on
    // every one draws all six, whether they stand on the grid or drive.
    for (const double v : {0.0, 10.0, 50.0, 83.0, 110.0})
        for (const double apart : {2.2, 5.0, 8.0, 60.0, 900.0})
            for (const int numbered : {0, 1}) {
                T s; drive d; float p[3]; d.v = v; d.rough = 0.1;
                int missed = 0;
                for (int i = 0; i < 1200; i++) {
                    d.step();
                    d.side = 0.0; d.pos(p);
                    const unsigned a = s.run(d.t, p, 1, numbered ? 100u + (unsigned)i : 0u);
                    if (apart < 5.0) d.side = apart; else d.way += apart;
                    d.pos(p);
                    const unsigned b = s.run(d.t + 0.004, p, 1, numbered ? 100u + (unsigned)i : 0u);
                    if (apart >= 5.0) d.way -= apart;
                    if (i > 1) missed += (a != T::ALL) + (b != T::ALL);
                }
                CHECK(!missed, "two cars %.1f m apart at %.0f m/s: %d of 2400 without all six", apart, v, missed);
            }
    {   // one car again: turns after two seconds
        T s; drive d; float p[3];
        for (int i = 0; i < 300; i++) { d.step(); d.pos(p); s.run(d.t, p); p[0] += 9.0f; s.run(d.t + 0.004, p); }
        int full = 0;
        for (int i = 0; i < 240; i++) { d.step(); d.pos(p); full += s.run(d.t, p) == T::ALL; }
        CHECK(full > 100 && full < 130, "all six for %d pictures after split screen", full);
    }
    {   // braking to a stop, turning round, reversing: never a jump
        T s; drive d; float p[3];
        for (int i = 0; i < 300; i++) { d.step(); d.pos(p); s.run(d.t, p); }
        int full = 0;
        for (int i = 0; i < 1200; i++) { d.v = 60.0 * cos(i * 0.01); d.step(); d.pos(p); full += s.run(d.t, p) == T::ALL; }
        CHECK(!full, "to and fro: %d pictures with all six", full);
    }
    printf("reflect turns: %d failures\n", bad);
    return bad != 0;
}
