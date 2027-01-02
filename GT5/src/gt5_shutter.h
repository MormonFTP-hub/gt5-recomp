// gt5_shutter.h - [shutter] a photo's shutter time (src/menu/gt5_photo.cpp): the arithmetic, without the game, so that
// linux/test_shutter.cpp can check it. gt5_shutter.cpp joins it to the game.
//
// A photo is the average of many pictures of a race that stands still. GT5 keeps the last two states of everything that moves and
// draws it between them, at a fraction: 0 the older, 1 the newer one. In a pause the two stay what they were. So for a shutter that is
// open for a while each of the photo's pictures is drawn at a moment of its own in that time: half of it before the moment the race
// stands at, half after. In between it is the race's own last step, outside of it the same movement goes on in a straight line, at most
// kMost / 2 steps (1/30 s) far: at 1.5 g that is 8 mm beside the real way. Nothing of the race moves on, so the next photo of the same
// place is the same one.
//
// The moments: n of them, one in the middle of each n-th of the time, so the average is what a shutter open all the time sees, in n
// equal parts. Their order jumps about, so that the picture looks right from the first few on, and doesn't go along with the lens's points.
#ifndef GT5_SHUTTER_H
#define GT5_SHUTTER_H
#include <math.h>
#include <stdint.h>

namespace gt5shutter {

const double kStepsASecond = 60000.0 / 1001.0;      // the race's own
const double kMost = 4.01;                          // the longest time, in its steps (1/15 s)
// What the keys step through: 1/n of a second, 0 off.
const int kTimes[] = {0, 125, 60, 30, 15};
const int kTimeCount = (int)(sizeof kTimes / sizeof kTimes[0]);

inline double steps_of(int part) { const double s = part > 0 ? kStepsASecond / part : 0.0; return s > kMost ? kMost : s; }

// Enough pictures that a streak doesn't come apart into copies, `samples` at least. times: of a larger photo, whose points lie closer and
// have moments between each other's (below).
inline unsigned pictures(int part, unsigned samples, unsigned times)
{
    unsigned n = part <= 0 ? 0 : part > 60 ? 64 : part > 30 ? 128 : 256;
    n /= times > 1 ? times : 1;
    if (part > 0 && n < 64) n = 64;
    return n > samples ? n : samples;
}

inline unsigned common(unsigned a, unsigned b) { while (b) { const unsigned t = a % b; a = b; b = t; } return a; }
// k of 0..n-1 in an order in which every beginning is spread evenly: each number once.
inline unsigned spread(unsigned k, unsigned n)
{
    if (n < 3) return n ? k % n : 0;
    unsigned m = (unsigned)(n * 0.6180339887 + 0.5);
    while (common(m, n) != 1) m++;
    return (unsigned)((uint64_t)k * m % n);
}
// Picture k of n: its moment, -0.5..0.5 of the shutter's time. A larger photo takes its points one after the other, each with n pictures:
// point `at` of `all` has its moments shifted within the n-th.
inline double moment(unsigned k, unsigned n, unsigned at = 0, unsigned all = 1)
{
    if (!n || !all) return 0.0;
    return (spread(k, n) + (spread(at, all) + 0.5) / all) / n - 0.5;
}

// Does the race stand? see() once a picture with the numbers of the two states it is drawn from: the same pair for kStill ms. Each step of a
// running race has others (five in turn).
struct Stand {
    static constexpr double kStill = 150.0;
    uint32_t newer = ~0u, older = ~0u;
    double since = -1.0;
    bool see(uint32_t n, uint32_t o, double now_ms)
    {
        if (n != newer || o != older || since < 0.0 || now_ms < since) { newer = n; older = o; since = now_ms; }
        return n != o && n < 5u && o < 5u && now_ms - since >= kStill;
    }
};

struct Car { double at[3], step[3]; };              // where it is now, and how far its last step took it (metres)
inline double length(const double v[3]) { return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
// A step a car can make: more than 1/2 mm (0.1 km/h), less than 3 m (650 km/h: it was put somewhere else).
const double kCut = 3.0;
inline bool moves(const Car& c) { const double l = length(c.step); return l > 0.0005 && l < kCut; }

// The car the photo is of: the one the camera looks at. In the picture (half its height's angle, and wider: `fov` degrees), nearest to the
// middle, as an angle from the car's side; of several in the middle the nearest. -1: none.
inline int looked_at(const Car* cars, int n, const double eye[3], const double dir[3], double fov)
{
    int best = -1;
    double least = 0.0;
    const double edge = fov * 3.14159265358979 / 180.0;
    for (int i = 0; i < n; i++) {
        double d[3], along = 0.0, far2 = 0.0;
        for (int k = 0; k < 3; k++) { d[k] = cars[i].at[k] - eye[k]; along += d[k] * dir[k]; far2 += d[k] * d[k]; }
        if (along < 0.5) continue;
        const double beside = sqrt(far2 > along * along ? far2 - along * along : 0.0);
        const double off = atan2(beside > 2.0 ? beside - 2.0 : 0.0, along);
        if (off > edge) continue;
        const double score = off + 0.0005 * along;
        if (best < 0 || score < least) { best = i; least = score; }
    }
    return best;
}

}  // namespace gt5shutter
#endif
