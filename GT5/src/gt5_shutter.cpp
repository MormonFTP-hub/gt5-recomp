// gt5_shutter.cpp - [shutter] a photo's shutter time in a race that stands still (src/menu/gt5_photo.cpp; what it does and why nothing of
// the race moves on: gt5_shutter.h).
//
// gt5_highfps.cpp wraps the two places it needs: where the drawing thread takes the two states a picture is drawn between (the fraction is
// written there), and where a car's blended states are set up for the picture (from there: where the cars are and how far their last step
// took them). gt5_freecam.cpp asks how far the camera goes along with the car. All of a picture is drawn at the one moment that was
// asked for when it began. Until Photo Mode opens this is one look at a flag in each place.
#include <atomic>
#include <chrono>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ppu_context.h"
#include "gt5_shutter.h"

extern "C" uint8_t* vm_base;
extern "C" int gt5_highfps_use(void);          // gt5_highfps.cpp: its wrappers are in from now on. 0: not in this executable

namespace {

const uint32_t kNewer = 0x34, kOlder = 0x38, kFraction = 0x90;     // the exchange object's (gt5_highfps.cpp kTaken, kFraction)
const int kCars = 32;

struct Lock {
    static inline std::atomic_flag f = ATOMIC_FLAG_INIT;
    Lock() { while (f.test_and_set(std::memory_order_acquire)) {} }
    ~Lock() { f.clear(std::memory_order_release); }
};

std::atomic<bool> s_open{false};       // Photo Mode's panel is up
std::atomic<int> s_can{0};
// under the lock
gt5shutter::Stand s_stand;
struct Seen { uint32_t self; unsigned pic; gt5shutter::Car car; } s_cars[kCars];
unsigned s_pic;                        // pictures since it was opened
double s_want, s_now;                  // the moment asked for, in steps from where the race stands, and this picture's
bool s_with, s_said, s_said_with;

uint32_t rd32(uint32_t ea)
{
    uint32_t v;
    memcpy(&v, vm_base + ea, 4);
    return __builtin_bswap32(v);
}
float rdf(uint32_t ea)
{
    const uint32_t u = rd32(ea);
    float f;
    memcpy(&f, &u, 4);
    return f;
}
void wrf(uint32_t ea, float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    u = __builtin_bswap32(u);
    memcpy(vm_base + ea, &u, 4);
}
bool guest_ok(uint32_t ea, uint32_t size) { return ea >= 0x10000 && ea < 0xE0000000u - size && !(ea & 3); }
double now_ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// The cars of the last second; moving: how many of them made a step that is one.
int cars(gt5shutter::Car* out, int* moving)
{
    int n = 0;
    *moving = 0;
    for (const Seen& s : s_cars) {
        if (!s.self || s_pic - s.pic >= 60u) continue;
        out[n] = s.car;
        if (gt5shutter::moves(s.car)) ++*moving;
        else memset(out[n].step, 0, sizeof out[n].step);
        n++;
    }
    return n;
}

}  // namespace

// ---- gt5_photo.cpp -----------------------------------------------------------------------------------------

extern "C" void gt5_shutter_open(int on)
{
    if (on && !gt5_highfps_use()) return;
    Lock lock;
    if (s_open.load() == (on != 0)) return;
    s_stand = gt5shutter::Stand();
    memset(s_cars, 0, sizeof s_cars);
    s_pic = 0;
    s_want = s_now = 0.0;
    s_with = s_said = s_said_with = false;
    s_can.store(0);
    s_open.store(on != 0);
}
// 1: the race stands still, and something in it was moving.
extern "C" int gt5_shutter_can(void) { return s_can.load(std::memory_order_relaxed); }
// The next pictures' moment, in steps of the race before (-) or after the one it stands at; with_car: the camera goes along with the car
// it looks at. 0: as ever.
extern "C" void gt5_shutter_set(double steps, int with_car)
{
    if (!s_open.load(std::memory_order_relaxed)) return;
    Lock lock;
    s_want = steps;
    s_with = with_car != 0;
}

// ---- gt5_highfps.cpp, the drawing thread -------------------------------------------------------------------

// A picture begins: the game has taken its two states. meter: the exchange object of the race's steps; 0: none (a menu step has the race).
extern "C" void gt5_shutter_take(uint32_t meter)
{
    if (!s_open.load(std::memory_order_relaxed)) return;
    Lock lock;
    s_pic++;
    s_now = 0.0;
    const bool stands = meter && s_stand.see(rd32(meter + kNewer), rd32(meter + kOlder), now_ms());
    gt5shutter::Car c[kCars];
    int moving = 0;
    const int n = stands ? cars(c, &moving) : 0;
    s_can.store(moving > 0, std::memory_order_relaxed);
    if (!moving) return;
    if (!s_said) {
        s_said = true;
        double most = 0.0;
        for (int i = 0; i < n; i++) most = fmax(most, gt5shutter::length(c[i].step));
        fprintf(stderr, "[shutter] the race stands: %d cars were moving, the fastest made %.3f m in its last step (%.0f km/h)\n", moving, most,
                most * gt5shutter::kStepsASecond * 3.6);
    }
    if (s_want == 0.0) return;
    s_now = s_want;
    wrf(meter + kFraction, (float)(1.0 + s_now));
}
// This picture's fraction is a moment of the shutter's: from before the older state to after the newer one. The drawing thread.
extern "C" int gt5_shutter_now(void)
{
    if (!s_open.load(std::memory_order_relaxed)) return 0;
    Lock lock;
    return s_now != 0.0;
}
// A car's states for this picture: status + 16 the older one's address, + 20 the newer one's (a rotation, then where it is). 1: the two are no
// movement (it was put somewhere else), so it has to be drawn at the newer one.
extern "C" int gt5_shutter_car(uint32_t self, uint32_t status)
{
    if (!s_open.load(std::memory_order_relaxed) || !guest_ok(status, 0x20)) return 0;
    const uint32_t older = rd32(status + 16), newer = rd32(status + 20);
    if (!guest_ok(older, 32) || !guest_ok(newer, 32)) return 0;
    gt5shutter::Car c;
    for (uint32_t i = 0; i < 3; i++) {
        c.at[i] = rdf(newer + 16 + 4 * i);
        c.step[i] = c.at[i] - rdf(older + 16 + 4 * i);
        if (!isfinite(c.at[i]) || !isfinite(c.step[i])) return 0;
    }
    Lock lock;
    Seen* to = nullptr;
    for (Seen& s : s_cars) if (s.self == self) { to = &s; break; }
    for (Seen& s : s_cars) if (!to && (!s.self || s_pic - s.pic > 60u)) to = &s;
    if (to) { to->self = self; to->pic = s_pic; to->car = c; }
    return s_now != 0.0 && gt5shutter::length(c.step) >= gt5shutter::kCut;
}

// ---- gt5_freecam.cpp, the drawing thread -------------------------------------------------------------------

// The camera at `eye`, looking along `dir`, its picture `fov` degrees high: how far it is to be moved for this picture's moment (metres).
extern "C" void gt5_shutter_eye(const double eye[3], const double dir[3], double fov, double moved[3])
{
    moved[0] = moved[1] = moved[2] = 0.0;
    if (!s_open.load(std::memory_order_relaxed)) return;
    Lock lock;
    if (s_now == 0.0 || !s_with) return;
    gt5shutter::Car c[kCars];
    int moving;
    const int n = cars(c, &moving), i = gt5shutter::looked_at(c, n, eye, dir, fov);
    if (!s_said_with) {
        s_said_with = true;
        if (i < 0) fprintf(stderr, "[shutter] no car in the picture to go along with: the camera stands\n");
        else {
            const double d[3] = {c[i].at[0] - eye[0], c[i].at[1] - eye[1], c[i].at[2] - eye[2]};
            fprintf(stderr, "[shutter] the camera goes along with the car %.1f m away (%.0f km/h)\n", gt5shutter::length(d),
                    gt5shutter::length(c[i].step) * gt5shutter::kStepsASecond * 3.6);
        }
    }
    for (int k = 0; i >= 0 && k < 3; k++) moved[k] = c[i].step[k] * s_now;
}
