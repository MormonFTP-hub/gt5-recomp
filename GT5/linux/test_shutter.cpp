// test_shutter.cpp - a photo's shutter time (src/gt5_shutter.h, .cpp) without the game:
//   - the moments of a photo's pictures: every part of the time once, in an order that is spread from the start and doesn't go along with
//     the lens's points; their sum is what a shutter open for that time sees (a moving bar against the exact trapezoid);
//   - when the race stands, and which car the camera looks at;
//   - gt5_shutter.cpp between stand-ins for gt5_highfps.cpp and the free camera, with states of cars in a made-up memory: where a car
//     is drawn at each moment, and that with the camera going along it stays where it is in the picture.
// The same through the real wrappers and with the game's executables: test_highfps.cpp.
// Build: clang++ -std=c++20 -I../src -I../../ps3recomp/runtime/ppu -I../../ps3recomp/include test_shutter.cpp ../src/gt5_shutter.cpp -o test_shutter
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <chrono>
#include <thread>
#include <vector>

#include "gt5_photo_math.h"
#include "gt5_shutter.h"

static int s_bad, s_checks;
#define CHECK(ok, ...) do { s_checks++; if (!(ok)) { s_bad++; printf("  WRONG (line %d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int s_can_use = 1;
extern "C" {
uint8_t* vm_base;
int gt5_highfps_use(void) { return s_can_use; }
void gt5_shutter_open(int on);
int gt5_shutter_can(void);
void gt5_shutter_set(double steps, int with_car);
void gt5_shutter_take(uint32_t meter);
int gt5_shutter_car(uint32_t self, uint32_t status);
void gt5_shutter_eye(const double eye[3], const double dir[3], double fov, double moved[3]);
}

using namespace gt5shutter;

static void moments()
{
    for (const unsigned all : {1u, 4u, 16u})
        for (const unsigned n : {1u, 2u, 3u, 16u, 32u, 64u, 128u, 256u}) {
            std::vector<double> t;
            double sum = 0.0;
            for (unsigned at = 0; at < all; at++)
                for (unsigned k = 0; k < n; k++) { t.push_back(moment(k, n, at, all)); sum += t.back(); }
            std::sort(t.begin(), t.end());
            double off = 0.0;
            for (size_t i = 0; i < t.size(); i++) off = fmax(off, fabs(t[i] - ((i + 0.5) / t.size() - 0.5)));
            CHECK(off < 1e-9, "%u points of %u pictures: a part of the time is missing or there twice (%.4f off)", all, n, off);
            CHECK(fabs(sum / t.size()) < 1e-9, "%u points of %u pictures: not around the moment the race stands at (%.5f)", all, n, sum / t.size());
        }
    // The first pictures already show the whole streak: no hole wider than three times what even steps would leave.
    for (const unsigned n : {64u, 128u, 256u})
        for (unsigned m = 8; m <= n; m++) {
            std::vector<double> t{-0.5, 0.5};
            for (unsigned k = 0; k < m; k++) t.push_back(moment(k, n));
            std::sort(t.begin(), t.end());
            double gap = 0.0;
            for (size_t i = 1; i < t.size(); i++) gap = fmax(gap, t[i] - t[i - 1]);
            CHECK(gap * m < 3.0, "%u of %u pictures: a hole of %.3f", m, n, gap);
        }
    // Not in step with the lens: in each quarter of the time the points lie all over the lens and the pixel.
    for (const unsigned n : {64u, 128u, 256u}) {
        double s[4][4] = {};
        for (unsigned k = 0; k < n; k++) {
            double v[4];
            gt5photomath::lens_sample(k, 1.0, &v[0], &v[1], &v[2], &v[3]);
            const int q = (int)((moment(k, n) + 0.5) * 4.0);
            for (int i = 0; i < 4; i++) s[q][i] += v[i] / (n / 4);
        }
        for (int q = 0; q < 4; q++)
            for (int i = 0; i < 4; i++) CHECK(fabs(s[q][i]) < (i < 2 ? 0.2 : 0.12), "%u pictures, quarter %d: the points are %.3f to one side (%d)", n, q, s[q][i], i);
    }
}

// A bar 0.3 wide goes `way` in the shutter's time: how long it covers each place, against the average of the pictures.
static void streak()
{
    for (const unsigned n : {64u, 128u, 256u})
        for (const double way : {0.05, 0.3, 1.1}) {
            double worst = 0.0;
            for (double x = -1.0; x <= 1.0; x += 0.0037) {
                double seen = 0.0;
                for (unsigned k = 0; k < n; k++) { const double c = way * moment(k, n); seen += fabs(x - c) < 0.15 ? 1.0 / n : 0.0; }
                const double a = fmax((x - 0.15) / way, -0.5), b = fmin((x + 0.15) / way, 0.5);
                worst = fmax(worst, fabs(seen - fmax(b - a, 0.0)));
            }
            CHECK(worst <= 1.0 / n + 1e-9, "%u pictures, %.2f far: %.4f off, more than one picture", n, way, worst);
        }
}

static void numbers()
{
    CHECK(steps_of(0) == 0.0 && fabs(steps_of(60) - 0.999) < 0.001 && fabs(steps_of(15) - 3.996) < 0.001 && steps_of(1) == kMost, "the times in steps");
    CHECK(pictures(0, 16, 1) == 16 && pictures(0, 64, 4) == 64, "without a shutter time the count stays");
    CHECK(pictures(125, 16, 1) == 64 && pictures(60, 64, 1) == 128 && pictures(30, 64, 1) == 256 && pictures(15, 64, 1) == 256, "enough for the streak");
    CHECK(pictures(15, 16, 2) == 128 && pictures(15, 16, 4) == 64 && pictures(125, 16, 4) == 64 && pictures(15, 256, 4) == 256, "a larger photo's points");
    Stand s;
    CHECK(!s.see(1, 1, 0) && !s.see(1, 1, 1000), "one state is no movement");
    CHECK(!s.see(2, 1, 1000) && !s.see(2, 1, 1149) && s.see(2, 1, 1150) && s.see(2, 1, 9000), "stands after 150 ms");
    CHECK(!s.see(3, 2, 9016) && !s.see(4, 3, 9033) && !s.see(4, 3, 9180) && s.see(4, 3, 9184), "and not while it runs");
    CHECK(!s.see(4, 3, 10) && !s.see(7, 3, 20) && !s.see(7, 3, 900), "a clock set back, a number that is none");
}

static void looks()
{
    const double eye[3] = {0, 1, 0}, dir[3] = {0, 0, -1};
    auto car = [](double x, double z, double v = 1.0) { Car c = {{x, 0.5, z}, {v, 0, 0}}; return c; };
    const Car a[] = {car(0, 20), car(30, -20), car(3, -60), car(1.5, -12), car(-1.0, -40)};
    CHECK(looked_at(a, 5, eye, dir, 60) == 3, "the nearest of those in the middle: %d", looked_at(a, 5, eye, dir, 60));
    CHECK(looked_at(a, 2, eye, dir, 60) == 1 && looked_at(a, 2, eye, dir, 20) == -1, "at the edge, and outside a narrow picture");
    CHECK(looked_at(a, 1, eye, dir, 60) == -1 && looked_at(a, 0, eye, dir, 60) == -1, "behind the camera, and none at all");
    const Car b[] = {car(6, -12), car(0, -80)};
    CHECK(looked_at(b, 2, eye, dir, 60) == 1, "the one that is aimed at, not the nearer one at the side");
    const Car c[] = {car(0, -3, 0.0), car(0.5, -50)};
    CHECK(looked_at(c, 2, eye, dir, 60) == 0, "a car that stands right ahead counts too");
    CHECK(!moves(c[0]) && moves(c[1]) && !moves(car(0, 0, 3.5)), "what moves");
}

// ---- gt5_shutter.cpp, in a made-up memory ------------------------------------------------------------------

static void wr(uint32_t ea, uint32_t v) { for (int i = 0; i < 4; i++) vm_base[ea + i] = (uint8_t)(v >> (24 - 8 * i)); }
static void wf(uint32_t ea, double d) { const float f = (float)d; uint32_t u; memcpy(&u, &f, 4); wr(ea, u); }
static float rf(uint32_t ea) { const uint8_t* p = vm_base + ea; const uint32_t u = (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; float f; memcpy(&f, &u, 4); return f; }

static const uint32_t METER = 0x20000, CARS = 0x30000, STATE = 0x40000;
struct Way { double at[3], step[3]; };
static const Way kWay[] = {{{100, 2, -50}, {1.2, 0.01, -0.4}}, {{103, 2, -58}, {1.0, 0.0, -0.5}}, {{-400, 0, 0}, {0, 0, 0}}, {{90, 2, -50}, {80, 0, 3}}};
static int s_cut[4];

// A picture as the game draws it: the states are taken, its own fraction is 1 in the pause; then each car is set up.
static double picture(uint32_t newer, uint32_t older)
{
    wr(METER + 0x34, newer); wr(METER + 0x38, older); wf(METER + 0x90, 1.0);
    gt5_shutter_take(METER);
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t st = CARS + 0x100 * i, o = STATE + 0x100 * i, n = o + 0x40;
        wr(st + 16, o); wr(st + 20, n);
        wf(o + 12, 1); wf(n + 12, 1);
        for (int k = 0; k < 3; k++) { wf(n + 16 + 4 * k, kWay[i].at[k]); wf(o + 16 + 4 * k, kWay[i].at[k] - kWay[i].step[k]); }
        s_cut[i] = gt5_shutter_car(0x50000 + 0x100 * i, st);
    }
    return rf(METER + 0x90);
}
static void stand() { picture(2, 1); std::this_thread::sleep_for(std::chrono::milliseconds(170)); picture(2, 1); picture(2, 1); }

static void joined()
{
    vm_base = (uint8_t*)calloc(1, 0x60000);
    const double eye[3] = {101, 3, -30}, dir[3] = {0, 0, -1}, past[3] = {0, 0, 1};
    double m[3];
    gt5_shutter_set(0.5, 1);
    stand();
    CHECK(picture(2, 1) == 1.0 && !gt5_shutter_can(), "closed: nothing");
    s_can_use = 0;
    gt5_shutter_open(1); stand();
    CHECK(!gt5_shutter_can(), "an executable without the wrappers");
    s_can_use = 1;
    gt5_shutter_open(1);
    gt5_shutter_set(0.5, 1);
    for (uint32_t i = 0; i < 30; i++) { const double a = picture((i + 1) % 5, i % 5); std::this_thread::sleep_for(std::chrono::milliseconds(8)); CHECK(a == 1.0 && !gt5_shutter_can(), "a race that runs"); }
    stand();
    CHECK(gt5_shutter_can(), "it stands");
    gt5_shutter_eye(eye, dir, 50, m);
    CHECK(fabs(m[0] - 0.6) < 1e-4 && fabs(m[2] + 0.2) < 1e-4, "along with the car: %.3f %.3f %.3f", m[0], m[1], m[2]);
    for (unsigned k = 0; k < 64; k++) {
        const double t = moment(k, 64) * steps_of(15);
        gt5_shutter_set(t, 1);
        gt5_shutter_eye(eye, dir, 50, m);
        const double before = m[0];                                 // (still the picture before: taken up with the next one)
        const double a = picture(2, 1);
        CHECK(fabs(a - (1.0 + t)) < 1e-6, "the fraction: %.5f for %.5f", a, 1.0 + t);
        CHECK(k == 0 || fabs(before - 1.2 * moment(k - 1, 64) * steps_of(15)) < 1e-4, "one picture, one moment");
        CHECK(!s_cut[0] && !s_cut[1] && !s_cut[2] && s_cut[3], "the car that was put somewhere else isn't streaked");
        gt5_shutter_eye(eye, dir, 50, m);
        double car = 0.0;
        for (int i = 0; i < 3; i++) {
            const double drawn = (1.0 - a) * (kWay[0].at[i] - kWay[0].step[i]) + a * kWay[0].at[i];
            car = fmax(car, fabs((drawn - (eye[i] + m[i])) - (kWay[0].at[i] - eye[i])));
        }
        CHECK(car < 1e-4, "with the camera going along the car stays where it is in the picture (%.5f m)", car);
        gt5_shutter_eye(eye, past, 50, m);
        CHECK(m[0] == 0.0 && m[1] == 0.0 && m[2] == 0.0, "no car in the picture: the camera stands");
    }
    gt5_shutter_set(1.0, 0); picture(2, 1);
    gt5_shutter_eye(eye, dir, 50, m);
    CHECK(rf(METER + 0x90) == 2.0f && m[0] == 0.0, "the camera stands, the car goes on");
    gt5_shutter_set(0.0, 1);
    CHECK(picture(2, 1) == 1.0 && !s_cut[3], "no time: as ever");
    gt5_shutter_set(1.0, 1); picture(2, 1);
    CHECK(picture(3, 2) == 1.0 && !gt5_shutter_can(), "it goes on: as ever at once");
    gt5_shutter_take(0);
    CHECK(!gt5_shutter_can(), "a menu step has the race");
    stand(); gt5_shutter_set(1.0, 1); gt5_shutter_open(0);
    gt5_shutter_eye(eye, dir, 50, m);
    CHECK(picture(2, 1) == 1.0 && !gt5_shutter_can() && m[0] == 0.0, "closed again");
    free(vm_base);
}

int main()
{
    moments();
    streak();
    numbers();
    looks();
    joined();
    if (s_bad) printf("%d of %d WRONG\n", s_bad, s_checks);
    else printf("ok, %d checks\n", s_checks);
    return s_bad != 0;
}
