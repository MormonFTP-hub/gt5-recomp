// gt5_reflectturns.h - which of the six faces of the cars' reflections are drawn in this picture. Rules only: no game, no
// clock, no settings (gt5_envshadow.cpp [turns] has those; linux/test_reflectturns.cpp drives it through made-up races).
//
// The game draws all six in every picture: at Ultra that is the whole track six times, on 1024 x 1024 points each, more than
// the picture itself at 1080 lines. The faces lie along the world's axes with the car in the middle, so one that is a picture
// old shows the same things from where the car was then: 1.4 m further back at 300 km/h. So they take turns, and no picture
// is dearer than its neighbours:
//   60 a second   two sides and the sky, then the other two sides and the ground: each side 30 times a second
//   more          fewer faces a picture, each still about 25 times a second or more
// Which go together was counted in a recorded race (three pictures, 153, 153 and 126 draws): the two faces along the road
// have 57 and 39 of them, the two across it 20 and 16, the sky 13, the ground 8. A side goes with its neighbour, never with the one
// opposite, so each half has one of either kind whatever way the road runs: 90 and 63 draws, 90 and 63, 75 and 51. The
// ground is the patch of road below the car, another one in every picture, so it comes every second time (at 60).
//
// All six at once: the first picture, the second after it (a track that just appeared), a jump of the car (a replay's cut to
// another car, a rewind), a gap, and as long as two views share the cube (split screen: another car every time).
#ifndef GT5_REFLECTTURNS_H
#define GT5_REFLECTTURNS_H
#include <math.h>
#include <stdint.h>

struct gt5_reflect_turns {
    enum : unsigned { XP = 1, XN = 2, SKY = 4, GROUND = 8, ZP = 16, ZN = 32, ALL = 63 };      // bit n: the game's face n
    static constexpr double kGap = 0.25;       // s without the pass: what the faces show is from another scene
    static constexpr double kWarm = 1.0;       // s of all six after it
    static constexpr double kHold = 2.0;       // ... after two jumps within a second: two views
    static constexpr double kFastest = 170.0;  // m/s: no car is faster (612 km/h)
    static constexpr double kSlack = 3.0;      // m on top of that
    static constexpr int kSettle = 30;         // runs the picture rate has to ask for another round before it gets it

    // A round: every face once (the ground may be in every second one).
    struct round { int of, n; unsigned face[6]; };
    static const round& rounds(int i)
    {
        static const round r[4] = {
            {2, 4, {XP | ZP | SKY, XN | ZN | GROUND, XP | ZP | SKY, XN | ZN}},
            {3, 3, {XP | ZP, XN | SKY, ZN | GROUND}},
            {4, 4, {XP, ZP | SKY, XN, ZN | GROUND}},
            {6, 6, {XP, SKY, ZP, XN, GROUND, ZN}},
        };
        return r[i];
    }
    // pictures: how many a round may take
    static int fit(double pictures)
    {
        int i = 0;
        while (i < 3 && rounds(i + 1).of <= pictures * 1.15) i++;
        return i;
    }

    double last = -1.0, warm = 0.0, hold = 0.0, odd = -1e9, gap = 1.0 / 60.0;     // gap: between two pictures, smoothed
    double at[2][3] = {};                      // where the car was the last time and the time before
    int have = 0, now = 0, step = 0, other = 0;
    unsigned pic = 0;

    // One run of the pass at t seconds with the cube at pos. rate: PS3_ENVMAP_RATE, every so many sixtieths of a second a
    // whole cube (1: as good as it gets, 30 a second). picture: its number if there is one, else 0. Never 0 faces.
    unsigned run(double t, const float pos[3], int rate = 1, unsigned picture = 0)
    {
        const double dt = t - last, p[3] = {pos[0], pos[1], pos[2]};
        const bool first = !have || dt > kGap || dt < 0.0;
        bool jump = false;
        if (first) { warm = t + kWarm; have = 0; hold = 0.0; odd = -1e9; }
        else {
            const double d1 = far_from(p, at[0]);
            // Two views take turns with the cube: this car was here the time before, not the last time. (One that drives on is
            // further from there than from the last place.)
            const bool between = have > 1 && d1 > 0.5 && far_from(p, at[1]) < 0.9 * d1;
            jump = !(d1 <= kSlack + kFastest * dt) || between || (picture && picture == pic);
            if (jump) {
                if (t - odd < 1.0) hold = t + kHold;
                odd = t;
            }
        }
        for (int i = 0; i < 3; i++) { at[1][i] = at[0][i]; at[0][i] = p[i]; }
        have = have < 2 ? have + 1 : 2;
        last = t;
        pic = picture;
        if (!first && !jump && t >= hold) gap += (dt - gap) * 0.05;
        const double pictures = (rate > 2 ? rate : 2) / 60.0 / (gap > 1e-4 ? gap : 1e-4);
        int want = fit(pictures);
        if (want < now && rounds(now).of <= pictures * 1.25) want = now;      // a rate between two rounds: no going to and fro
        if (want == now) other = 0;
        else if (++other >= kSettle) { now = want; other = 0; step = 0; }
        if (first || jump || t < warm || t < hold) { step = 0; return ALL; }
        const round& r = rounds(now);
        const unsigned f = r.face[step % r.n];
        step = (step + 1) % r.n;
        return f;
    }

private:
    static double far_from(const double a[3], const double b[3])
    {
        double s = 0.0;
        for (int i = 0; i < 3; i++) s += (a[i] - b[i]) * (a[i] - b[i]);
        return sqrt(s);
    }
};
#endif
