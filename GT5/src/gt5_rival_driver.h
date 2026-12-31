// gt5_rival_driver.h -- drivers of our own for the game's opponents (gt5_rival.cpp). They get what every car does now and give each of
// theirs a pedal and a wheel; how the cars then move is the game's business (or the test's). No game in here.
//
// What a driver does, from the slow to the fast part:
//   decide()  some ten times a second: who is around me, do I follow, pass (which side), close the door (once), let somebody by;
//             the result is a lane: metres beside the line it wants to be at
//   plan()    with it: the way from here into that lane for the next seconds, and how fast each metre of it can be driven with the
//             grip this car has shown, back from the slowest bend
//   drive()   every step: the wheel along that way, the pedals for that speed
// Grip and brakes are learned while driving, from where the tyres begin to slide, so any car, tyre and weather will do. Everything
// random comes from the driver's own number: the same race gives the same drivers.
#pragma once

#include <string.h>

#include <type_traits>

#include "gt5_rival_track.h"

namespace rival {
#ifdef RIVAL_KNOBS
inline float knob(int i, float d) { static float v[16]; static bool had = false; if (!had) { had = true; for (int q = 0; q < 16; q++) { char n[8]; snprintf(n, 8, "K%d", q); const char* e = getenv(n); v[q] = e ? (float)atof(e) : -999; } } return v[i] > -900 ? v[i] : d; }
#define KN(i, d) knob(i, d)
#else
#define KN(i, d) ((float)(d))
#endif

const float kG = 9.81f;
const int kMost = 32;                // cars in one race

// What makes one driver unlike the other, each 0..1.
struct Person {
    float pace = 0.5f;               // how much of the grip it uses
    float brave = 0.5f;              // how late it brakes, how little room it needs
    float attack = 0.5f;             // how soon it tries to pass
    float defend = 0.5f;             // how readily it closes the door
    float steady = 0.5f;             // how seldom it errs
    float smooth = 0.5f;             // how gently it takes the pedals
    float patience = 0.5f;           // how long it waits behind somebody
    float temper = 0.5f;             // what a knock does: 1 it wants the place back, 0 it stays away
    float early = 0.5f;              // turns in early (1) or late (0)
    float skill = 1.0f;              // times the grip it uses: what the race asks of it
};

struct CarNow {
    bool on = false;                 // there, and to be reckoned with
    bool ours = false;               // one of ours drives it
    bool player = false;
    float x = 0, y = 0, hx = 1, hy = 0;      // place, and where the front points (one metre long)
    float vx = 0, vy = 0, yaw = 0;           // m/s on the plane, rad/s to the left
    float len = 4.4f, wid = 1.8f, base = 2.6f;
    float spin = 0;                  // the driven wheels turn this much faster than the road (0.1: ten in a hundred)
    float lock = 0;                  // the slowest wheel turns this much slower than the road
    float wear = 0;                  // 0 new tyres, 1 gone
    int laps = 0;                    // laps done
};

struct CarOut { float steer = 0, throttle = 0, brake = 0; bool ours = false; };

struct Tune {                        // for all of them
    float strength = 1.0f;           // times the grip they dare to use
    float errors = 1.0f;             // times the chance of an error
};

enum Mode { RACE = 0, FOLLOW, PASS, DEFEND, GIVE_WAY, BACK };
enum Error { NONE = 0, LATE, LOCKED, WIDE, SLIDE };

struct Rng {
    uint32_t s = 1;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float unit() { return (next() >> 8) * (1.0f / 16777216.0f); }
};

const int kAhead = 44;               // places of a plan
inline float plan_at(int i) { return i < 16 ? i * 3.0f : i < 32 ? 48.0f + (i - 16) * 6.0f : 144.0f + (i - 32) * 16.0f; }   // up to 320 m

// A line between this car and car j, the same for both: each stays on its own side of it. Both lines come from where the two are, from
// the edges (a car's width is left to each) and from whose the next bend is; not from what the other plans, or two plans chase each other.
struct Keep {
    int j = -1, side = 0;            // side 1: this car is on the left of it
    float room = 0, x = 0, both = 0; // what is between the two sides, metres to the other, half of both lengths
    float from_s = 0, now = 0, rate = 0;     // the line begins there, there beside the road's line, and moves so much a metre
    float bend_in = 0; int bend_dir = 0;     // from there on the outside car has only the outer strip (bend_dir 0: no bend of that kind)
    float out_wid = 0, half = 0.9f;          // half: of the other's width
    bool always = false;
};

struct Driver {
    Person who;
    Rng rng;
    // where it is
    int hint = -1;
    bool placed = false;
    float s = 0, n = 0, e = 0;       // along, beside, and the car's front against the way there (rad, left +)
    float vs = 0, vn = 0, v = 0;     // speed along the road, across it, and in all
    float beta = 0, beta_slow = 0;   // where it goes against where it points
    // learned
    float grip[3] = {0, 0, 0};       // m/s^2 sideways at 15, 35 and 60 m/s
    float stop[2] = {0, 0};          // m/s^2 the tyres take in braking, at 20 and 55 m/s
    float bite = 12;                 // m/s^2 for the whole pedal
    float push = 0.006f;             // the slip its front tyres need for each m/s^2 sideways, rad
    float acc = 0, side_acc = 0;     // what the car does: along its way and across it, m/s^2
    float wx = 0, wy = 0;            // where it went a step ago
    bool seen = false;
    // what it does
    Mode mode = RACE;
    int target = -1;                 // the car it is about
    int side = 0;                    // the side it goes by, or shuts
    float lane = 0, lane_now = 0;    // metres beside the line: wanted, and eased towards it
    float mode_t = 0, wait = 0, stuck = 0, cool = 0;
    bool switched = false, moved = false, out = false;     // changed sides, closed the door, swung out
    int moved_bend = -1, bend_seen = -1;
    float late = 1.0f;               // braking later than wise, for this bend
    float press = 0;                 // how long somebody has been at its tail
    Error error = NONE;
    float error_t = 0, error_n = 0;
    int error_bend = -1;
    float wander = 0, wander_v = 0;
    int end_why = 0; float end_num = 0, end_num2 = 0, end_num3 = 0;      // why the last try ended (for the tests)
    float shove = 0;                 // for the tests: it wants to be this far beside its line
    float bump[kMost] = {};          // knocks with each car, forgotten slowly
    float touch_t = 0;
    float away = 0;                  // seconds beside the road
    float lost = 0;                  // seconds it can't be ours
    float still = 0;                 // seconds it has stood, or crawled, while the others race
    int dodge = -1;                  // a car that stands in its way, and where it goes by
    float dodge_n = 0;
    float column = 0;                // the first bends: the column it came from, beside the line
    int opened = 0;                  // bends to brake for since the start
    int opened_bend = -1;
    int turn_out = 0;                // right behind it, at walking pace: the wheel all the way to that side
    // the plan
    Keep keep[4];
    int keeps = 0;
    float lane_to = 1e9f;            // metres for which the lane counts; behind that the line again
    float free_line = 0;             // 0: its line is the road's own, 1: the best one in what the others leave it
    float tight = 1e9f;              // metres to where there is no room beside the other
    float at_s = 0;                  // where it was made
    bool planned_once = false;
    float p_slope = 0;               // how it leans at the start
    float pn[kAhead] = {}, pk[kAhead] = {}, pv[kAhead] = {};
    float follow_v = 1e9f;           // no faster than this, for the car in front
    int follow_j = -1;               // which
    float steer = 0, throttle = 0, brake = 0, slope = 0;
    float brake_t = 0;               // how long it has been hard on the brakes
    float always = 0;                // and what it steers against that in the long run
    float beside = 0;                // metres from its planned way
    int due = 0;
};

struct Counts { int dodges = 0; int why[4] = {}; int passes = 0, tries = 0, given_up = 0, defends = 0, errors = 0, way = 0, touches = 0; };

struct Field {
    struct Pair { short bend = -1, owner = -1; bool fixed = false; };
    Pair pair[kMost][kMost];         // [smaller][larger]: whose bend it is when the two arrive side by side
    const Track* t = nullptr;
    Tune tune;
    Driver d[kMost];
    int cars = 0;
    double time = 0;
    unsigned tick = 0;
    float racing = 0;                // seconds the field has been on its way
    Counts did;

    void begin(const Track* track, int n, const Person* who, const float* grip0, uint32_t seed)
    {
        t = track;
        cars = std::min(n, kMost);
        time = 0; tick = 0; racing = 0;
        did = Counts();
        for (auto& r : pair) for (Pair& q : r) q = Pair();
        for (int i = 0; i < cars; i++) {
            d[i] = Driver();
            d[i].who = who[i];
            d[i].rng.s = (seed ^ (uint32_t)(i + 1) * 2654435761u) | 1u;
            for (int j = 0; j < 8; j++) d[i].rng.next();
            const float g = grip0 && grip0[i] > 0 ? clampf(grip0[i], 3.0f, 30.0f) : 8.5f;
            for (float& q : d[i].grip) q = g;
            for (float& q : d[i].stop) q = g * 0.9f;
            d[i].due = i % 6;
        }
    }

    // The race as the drivers have it, for a rewind (gt5_rewind.h): numbers only, the cars there are and nothing behind them. The road
    // isn't in it, and what the race asks of them (tune) stays as it is now.
    struct Kept { double time; float racing; unsigned tick; int cars; Counts did; Pair pair[kMost][kMost]; Driver d[kMost]; };
    void save(Kept* k) const
    {
        memset((void*)k, 0, sizeof *k);
        k->time = time; k->racing = racing; k->tick = tick; k->cars = cars; k->did = did;
        for (int i = 0; i < cars; i++) { memcpy((void*)k->pair[i], pair[i], sizeof pair[i]); memcpy((void*)&k->d[i], &d[i], sizeof d[i]); }
    }
    void load(const Kept& k, const Track* track)
    {
        t = track; time = k.time; racing = k.racing; tick = k.tick; cars = k.cars; did = k.did;
        for (int i = 0; i < cars; i++) { memcpy((void*)pair[i], k.pair[i], sizeof pair[i]); memcpy((void*)&d[i], &k.d[i], sizeof d[i]); }
    }

    // ---- where everybody is ------------------------------------------------------------------------------------------------
    void look(int i, const CarNow& c, float dt)
    {
        Driver& a = d[i];
        a.placed = false;
        if (!c.on) return;
        if (!t->locate(c.x, c.y, &a.hint, &a.s, &a.n)) { a.hint = -1; return; }
        const int q = a.hint;
        float tx, ty;
        t->way(a.s, q, &tx, &ty);
        a.vs = c.vx * tx + c.vy * ty;
        a.vn = -c.vx * ty + c.vy * tx;
        a.v = hypotf(c.vx, c.vy);
        a.e = atan2f(-c.hx * ty + c.hy * tx, c.hx * tx + c.hy * ty);
        const float along = c.vx * c.hx + c.vy * c.hy, across = -c.vx * c.hy + c.vy * c.hx;
        a.beta = along > 3.0f ? atan2f(across, along) : 0.0f;
        if (dt > 0) {
            const float f = clampf(dt * 8.0f, 0, 1);
            if (a.seen && a.v > 2.0f) {
                const float gx = (c.vx - a.wx) / dt, gy = (c.vy - a.wy) / dt;
                if (fabsf(gx) + fabsf(gy) < 90.0f) {                              // a knock is no driving
                    a.acc += ((gx * c.vx + gy * c.vy) / a.v - a.acc) * f;
                    a.side_acc += ((-gx * c.vy + gy * c.vx) / a.v - a.side_acc) * f;
                }
            }
        }
        a.wx = c.vx; a.wy = c.vy; a.seen = true;
        a.placed = true;
        a.still = a.v < (a.still > 1.0f ? 6.0f : 3.0f) && racing > 5 ? a.still + dt : 0;
    }

    // A car that stands is nobody to follow and to pass: it is something in the road, seen from far away. The way by: the gap that costs
    // the least, between everything that stands there. false: no gap, or none of them is in the way.
    static bool stands(const Driver& o) { return o.still > 0.4f; }
    static float half_across(const CarNow& c, const Driver& o) { return c.len / 2 * fabsf(sinf(o.e)) + c.wid / 2 * fabsf(cosf(o.e)); }     // how far it reaches to the side
    void look_for_gap(int i, const CarNow* c, float want)
    {
        Driver& a = d[i];
        const int had = a.dodge;
        a.dodge = -1;
        if (racing < 5) return;
        const float half = c[i].wid / 2, air = 0.75f - 0.3f * a.who.brave, far = 30 + a.v * 4.5f;
        int first = -1;
        float to = far;
        for (int j = 0; j < cars; j++) {
            if (j == i || !c[j].on || !d[j].placed || !stands(d[j])) continue;
            const float x = t->ahead(a.s, d[j].s);
            if (x > -(c[i].len + c[j].len) / 2 && x < to) { to = x; first = j; }
        }
        if (first < 0) return;
        const float at = d[first].s, lo = edge_lo(at, half) - 0.4f, hi = edge_hi(at, half) + 0.4f;
        want = clampf(want, lo, hi);
        float from[kMost], end[kMost];
        int n = 0;
        for (int j = 0; j < cars; j++) {
            if (j == i || !c[j].on || !d[j].placed || !stands(d[j]) || fabsf(t->ahead(at, d[j].s)) > 13) continue;
            const float w = half_across(c[j], d[j]) + half + air;
            from[n] = d[j].n - w; end[n++] = d[j].n + w;
        }
        const auto free_at = [&](float y) { if (y < lo - 0.01f || y > hi + 0.01f) return false; for (int q = 0; q < n; q++) if (y > from[q] + 0.01f && y < end[q] - 0.01f) return false; return true; };
        if (free_at(want)) return;                          // not in the way
        float best = 1e9f, where = 0;
        for (int q = 0; q < 2 * n; q++) {
            const float y = q & 1 ? end[q / 2] : from[q / 2];
            if (!free_at(y)) continue;
            const float cost = fabsf(y - a.n) + 0.4f * fabsf(y - want) - (had >= 0 && fabsf(y - a.dodge_n) < 1.0f ? 1.5f : 0);
            if (cost < best) { best = cost; where = y; }
        }
        if (best > 1e8f) return;
        if (had < 0) did.dodges++;
        a.dodge = first; a.dodge_n = where;
    }

    static float mix3(const float* g, float v) { return v < 15 ? g[0] : v < 35 ? g[0] + (g[1] - g[0]) * (v - 15) / 20 : v < 60 ? g[1] + (g[2] - g[1]) * (v - 35) / 25 : g[2]; }
    static float mix2(const float* g, float v) { return v < 20 ? g[0] : v < 55 ? g[0] + (g[1] - g[0]) * (v - 20) / 35 : g[1]; }

    // ---- what the car can do: from where its tyres begin to slide ----------------------------------------------------------
    void learn(int i, const CarNow& c, float dt)
    {
        Driver& a = d[i];
        if (a.v < 8.0f || dt <= 0 || a.away > 0 || fabsf(a.e) > 0.6f || fabsf(a.beta) > 0.18f || a.touch_t > 0.8f) return;
        const float along = c.vx * c.hx + c.vy * c.hy, across = -c.vx * c.hy + c.vy * c.hx;
        const float half = c.base / 2, front = fabsf(a.steer - atan2f(across + half * c.yaw, along)), rear = fabsf(atan2f(across - half * c.yaw, along));
        const float slide = std::max(front, rear), g = fabsf(a.side_acc), now = mix3(a.grip, a.v);
        const float w1 = clampf(1 - fabsf(a.v - 35) / 22.5f, 0, 1), w0 = a.v < 35 ? 1 - w1 : 0, w2 = a.v > 35 ? 1 - w1 : 0;
        float step = 0;
        const float pedal = fabsf(a.acc) / kG;
        if (slide > 0.115f && g > 3.0f && pedal < 0.35f) step = clampf((g * 1.01f - now) * 1.6f * dt, -2.0f * dt, 3.0f * dt);
        else if (slide < 0.085f && g > now * 0.90f) step = now * 0.05f * dt;
        else if (g > now) step = (g - now) * 2.0f * dt;
        a.grip[0] = clampf(a.grip[0] + step * w0, 3, 35);
        a.grip[1] = clampf(a.grip[1] + step * w1, 3, 45);
        a.grip[2] = clampf(a.grip[2] + step * w2, 3, 60);
        if (a.grip[1] < a.grip[0]) a.grip[1] = a.grip[0];                  // wings only ever add
        if (a.grip[2] < a.grip[1]) a.grip[2] = a.grip[1];
        // the brakes: what the pedal gives, and how much the tyres can take
        a.brake_t = a.brake > 0.15f ? a.brake_t + dt : 0;
        if (a.brake_t > 0.35f && g < now * 0.5f) {
            const float got = -a.acc, want = mix2(a.stop, a.v), u1 = clampf((a.v - 20) / 35, 0, 1);
            if (c.lock < 0.10f) a.bite += (clampf(got / a.brake, 4, 60) - a.bite) * clampf(dt * 1.5f, 0, 1);
            float q = 0;
            if (c.lock > 0.08f || a.brake > 0.97f) q = clampf((got - want) * 2.0f * dt, -2.0f * dt, 3.0f * dt);
            else if (got > want * 0.72f) q = want * 0.12f * dt;
            a.stop[0] = clampf(a.stop[0] + q * (1 - u1), 2.5f, 35);
            a.stop[1] = clampf(a.stop[1] + q * u1, 2.5f, 60);
            a.stop[0] = std::min(a.stop[0], a.grip[0] * 1.10f); a.stop[1] = std::min(a.stop[1], mix3(a.grip, 55) * 1.15f);   // the same tyres
        }
        // the wheel: what it takes on top of the plain angle in a steady bend
        if (g > now * 0.3f && slide < 0.12f && fabsf(a.beta) < 0.1f) {
            const float more = (a.steer - atan2f(across + half * c.yaw, along)) / a.side_acc;
            a.push += (clampf(more, 0.001f, 0.020f) - a.push) * clampf(dt * 0.5f, 0, 1);
        }
    }

    float nerve(const Driver& a) const    // how much of its grip it uses
    {
        float q = 0.875f + 0.115f * a.who.pace;
        if (time < 25) q -= 0.03f * (float)(1 - time / 25);        // the first bends, everybody close together
        return q * tune.strength * a.who.skill;
    }

    float edge_lo(float s, float half) const { return t->at(t->rlo, s) + half; }
    float edge_hi(float s, float half) const { return t->at(t->rhi, s) - half; }
    const Track::Bend* bend(float s, float* in, int* id) const      // the bend this place lies in or comes to
    {
        *in = 1e9f; *id = -1;
        if (t->bends.empty()) return nullptr;
        int q = (int)(t->wrap_s(s) / t->ds);
        if (q >= t->n) q = t->n - 1;
        *id = t->next_bend[q];
        const Track::Bend* b = &t->bends[*id];
        *in = t->ahead(s, b->in);
        if (*in < -t->len / 4) *in += t->len;
        return b;
    }
    float room_between(const CarNow& me, const CarNow& o, const Driver& a, int j) const
    {
        float m = 0.75f - 0.35f * a.who.brave + (o.ours ? 0.0f : 0.15f);
        m += std::min(0.6f, 0.3f * a.bump[j] * (1.4f - a.who.temper));
        return (me.wid + o.wid) / 2 + m;
    }

    // Two side by side come to a bend: it belongs to the one on the inside if its front is past the other's rear wheels, else to the
    // other. Near the bend it stays as it is. Returns the owner; *in and *dir: the bend.
    int whose(int i, int j, float* in, int* dir)
    {
        const int p = std::min(i, j), q = std::max(i, j), rear = t->ahead(d[i].s, d[j].s) > 0 ? i : j;
        float to;
        int id;
        const Track::Bend* b = bend(d[rear].s, &to, &id);
        Pair& w = pair[p][q];
        if (!b || to > 25 + d[rear].v * 1.6f) { w.bend = -1; return -1; }
        if (w.bend != id) { w = Pair(); w.bend = (short)id; }
        if (!w.fixed) {
            const int inner = (d[p].n > d[q].n) == (b->dir > 0) ? p : q, outer = p + q - inner;
            w.owner = (short)(t->ahead(d[inner].s, d[outer].s) < 2.7f ? inner : outer);
            if (to < 4) w.fixed = true;
        }
        *in = b->in; *dir = b->dir;
        return w.owner;
    }
    void line_between(int i, int j, int side, const CarNow* c, bool always, Keep* k)
    {
        const Driver &a = d[i], &o = d[j];
        const CarNow &me = c[i], &oc = c[j];
        *k = Keep();
        k->j = j; k->side = side; k->always = always;
        k->half = stands(o) ? half_across(oc, o) : oc.wid / 2;
        k->x = t->ahead(a.s, o.s); k->both = (me.len + oc.len) / 2;
        const float lean = std::min(0.45f, fabsf(wrap_angle(a.e - o.e)) * 2.2f + 2.4f * fabsf(t->at(t->k, a.s)));
        k->room = 0.70f - 0.15f * (a.who.brave + (oc.ours ? o.who.brave : 0.0f)) + lean + std::min(0.4f, 0.2f * (a.bump[j] + o.bump[i]));
        const float mine = a.n - side * me.wid / 2, his = o.n + side * k->half;
        k->now = always && (mine - his) * side < 0 ? his + side * k->room / 2 : (mine + his) / 2;      // it isn't beside it yet: right along its side
        k->from_s = k->x > 0 ? a.s : o.s;
        k->rate = 1.8f / std::max(std::max(a.v, o.v), 8.0f);
        float in = 0; int dir = 0;
        const int owner = whose(i, j, &in, &dir);
        if (owner >= 0) {
            const int inner = (side == dir) ? i : j;
            if (owner == inner) { k->bend_in = in; k->bend_dir = dir; k->out_wid = c[i + j - inner].wid; }
        }
    }
    float line_at(const Keep& k, float s, float half_i, float half_j) const
    {
        const float lo = t->at(t->rlo, s), hi = t->at(t->rhi, s), x = std::max(0.0f, t->ahead(k.from_s, s));
        float goal = k.now;
        if (k.bend_dir && t->ahead(k.bend_in, s) > -12) goal = k.bend_dir > 0 ? lo + k.out_wid + k.room / 2 : hi - k.out_wid - k.room / 2;
        float y = clampf(goal, k.now - k.rate * x, k.now + k.rate * x);
        const float r = k.room / 2, l = lo + (k.side > 0 ? half_j : half_i) * 2 + r, h = hi - (k.side > 0 ? half_i : half_j) * 2 - r;
        return l < h ? clampf(y, l, h) : (l + h) / 2;
    }

    // ---- what to do about the others ---------------------------------------------------------------------------------------
    void set_mode(Driver& a, Mode m, int target, int side)
    {
        if (a.mode != m) a.mode_t = 0;
        a.mode = m; a.target = target; a.side = side;
    }

    // The least room beside car j on that side over the next dist metres, for a car half as wide as half.
    float room_beside(const Driver& o, float o_half, int side, float dist) const
    {
        float least = 1e9f;
        for (float q = 0; q <= dist; q += 9.0f) {
            const float s = o.s + q, on = o.n * (1 - q / (dist + 60)) ;
            const float r = side > 0 ? t->at(t->rhi, s) - (on + o_half) : (on - o_half) - t->at(t->rlo, s);
            least = std::min(least, r);
        }
        return least;
    }

    // Metres from this car's middle to the other's where the next bend begins, if it goes for it now. Cars behind each other stay the
    // same time apart, not the same metres: a gap at full speed is a third of it in a hairpin. x: metres now; straight: until the
    // braking; slow: the bend's speed; later: metres it brakes after the other.
    static float gap_then(const Driver& a, const Driver& o, float x, float gap, float straight, float slow, float later)
    {
        const float v = std::max(a.v, 10.0f), end = std::min(slow, v), T = clampf(straight / v, 0, 9);
        const float close = a.v - o.v + clampf(o.acc, -4, 4) * x / v;
        const float tow = 0.45f * clampf((v - 20) / 40, 0, 1.6f) * clampf((30 - gap) / 15, 0, 1);
        return (x / v - (close * std::min(T, 2.5f) + 0.5f * tow * T * T) / v - later * (v - end) / (v * (v + end))) * end;
    }
    static float later_by(const Driver& a, bool inside, float brake_from) { return inside ? brake_from * (0.03f + 0.12f * a.who.brave) : 0.0f; }

    void decide(int i, const CarNow* c, float dt)
    {
        Driver& a = d[i];
        const CarNow& me = c[i];
        const float half = me.wid / 2;
        a.mode_t += dt; a.cool = std::max(0.0f, a.cool - dt);
        a.wait = std::max(0.0f, a.wait - dt);
        for (float& q : a.bump) q *= 1 - dt * 0.012f;

        // the bend ahead (errors happen there), and the next one worth braking for (that is where places are won)
        float to_next, to_bend;
        int next_id, bend_id;
        const Track::Bend* nb = bend(a.s, &to_next, &next_id);
        const Track::Bend* b = nb;
        to_bend = to_next; bend_id = next_id;
        float slow = b ? sqrtf(mix3(a.grip, a.v * 0.7f) / b->most) : 99;
        for (int q = 0, id = next_id; nb && q < 8 && q < (int)t->bends.size(); q++, id = (id + 1) % (int)t->bends.size()) {
            const Track::Bend& w = t->bends[id];
            float to = t->ahead(a.s, w.in);
            if (to < 0 && q) to += t->len;
            if (to > 700 || (q && to < to_next)) break;
            const float there = std::min(a.v + std::max(to, 0.0f) * 0.035f, 95.0f), can = sqrtf(mix3(a.grip, there * 0.7f) / w.most);
            if (can < there * 0.84f - 1) { b = &w; to_bend = to; bend_id = id; slow = can; break; }
        }
        const float brake_from = b && slow < a.v ? (a.v * a.v - slow * slow) / (2 * mix2(a.stop, a.v) * 0.87f) : 0;     // metres it needs to slow down
        const bool heavy = b && slow < a.v - 6;                                                              // a bend to brake for
        if (next_id != a.bend_seen) {
            a.bend_seen = next_id;
            a.late = 1.0f;
            if (a.moved && next_id != a.moved_bend && bend_id != a.moved_bend) a.moved = false;
            if (a.error != NONE && a.error_bend != next_id) a.error = NONE;
            // somebody at its tail, old tyres and a restless hand: now and then a bend goes wrong
            const float chance = tune.errors * (1.15f - a.who.steady) * (0.006f + 0.035f * clampf(a.press / 25, 0, 1) + 0.03f * me.wear);
            if (nb && time > 12 && a.error == NONE && a.rng.unit() < chance) {
                const float u = a.rng.unit();
                a.error = u < 0.4f ? LATE : u < 0.62f ? LOCKED : u < 0.85f ? WIDE : SLIDE;
                if (!(heavy && next_id == bend_id) && (a.error == LATE || a.error == LOCKED)) a.error = WIDE;
                a.error_t = 0; a.error_bend = next_id;
                a.error_n = -nb->dir * (0.8f + 1.6f * a.rng.unit());
                did.errors++;
            }
        }

        // a hand is never quite still
        a.wander_v += (a.rng.unit() - 0.5f) * dt * 1.2f - a.wander_v * dt * 0.8f - a.wander * dt * 0.5f;
        a.wander = clampf(a.wander + a.wander_v * dt * (1.3f - a.who.steady), -0.35f, 0.35f);

        look_for_gap(i, c, a.mode == PASS ? a.n : 0);

        // who is around
        int ahead = -1, behind = -1, lapper = -1;
        float gap_a = 1e9f, gap_b = 1e9f, gap_l = 1e9f;
        bool beside = false;
        for (int j = 0; j < cars; j++) {
            if (j == i || !c[j].on || !d[j].placed) continue;
            const Driver& o = d[j];
            const float x = t->ahead(a.s, o.s), both = (me.len + c[j].len) / 2, apart = fabsf(o.n - a.n);
            if (fabsf(x) < both + 0.8f) {
                beside = beside || apart < 6.0f;
                if (apart < (me.wid + c[j].wid) / 2 + 0.12f && fabsf(x) < both + 0.15f && a.touch_t <= 0) {
                    a.bump[j] = std::min(4.0f, a.bump[j] + 1); a.touch_t = 1.5f; did.touches++;
                }
                continue;
            }
            if (stands(o) && a.dodge >= 0) continue;
            if (x > 0 && x - both < gap_a && x < 130) { gap_a = x - both; ahead = j; }
            if (x < 0 && -x - both < gap_b && x > -90) { gap_b = -x - both; behind = j; }
            // a lap or more down: the faster one is let by
            const float far = (c[j].laps * t->len + o.s) - (me.laps * t->len + a.s);
            if (far > t->len * 0.6f && x < 0 && -x - both < gap_l && x > -clampf((o.v - a.v) * 4.5f, 45, 170) && o.v > a.v - 2) { gap_l = -x - both; lapper = j; }
        }
        a.touch_t -= dt;
        const bool tail = behind >= 0 && gap_b < 4 + 0.75f * a.v && fabsf(d[behind].n - a.n) < 5;
        a.press = clampf(a.press + (tail ? dt : -dt * 0.7f), 0, 40);
        if (heavy && bend_id != a.opened_bend && to_bend < 20) { a.opened_bend = bend_id; a.opened++; }

        // ---- the lane ----
        float lane = a.wander + a.shove;
        if (nb && a.who.early != 0.5f && to_next < 40 && to_next > -10) lane += nb->dir * (a.who.early - 0.5f) * 0.9f;     // turns in early or late
        const float on_error = a.error == WIDE && nb && a.error_bend == next_id && to_next < -(t->ahead(nb->in, nb->apex)) * 0.6f ? a.error_n : 0;
        lane += on_error;

        if (a.away > 0.6f) set_mode(a, BACK, -1, 0);
        else if (a.mode == BACK) set_mode(a, RACE, -1, 0);

        // blue flag
        if (a.mode != BACK && lapper >= 0 && a.mode != PASS) {
            if (a.mode != GIVE_WAY) {
                float l = 1e9f, r = 1e9f;                                     // where there is more road beside the line
                for (float q = 10; q < 100; q += 10) { l = std::min(l, t->at(t->rhi, a.s + q)); r = std::min(r, -t->at(t->rlo, a.s + q)); }
                did.way++; set_mode(a, GIVE_WAY, lapper, l > r ? 1 : -1);
            }
        } else if (a.mode == GIVE_WAY && (a.target < 0 || !d[a.target].placed || t->ahead(a.s, d[a.target].s) > 6 || a.mode_t > 12)) set_mode(a, RACE, -1, 0);

        // passing
        const float straight = b ? (heavy ? to_bend - brake_from : to_bend + 40) : 400;          // metres left before anybody has to brake
        if (a.mode == PASS) {
            const int j = a.target;
            const Driver& o = d[j];
            const float x = c[j].on && o.placed ? t->ahead(a.s, o.s) : -1e9f, both = (me.len + c[j].len) / 2;
            const float need = room_between(me, c[j], a, j) - c[j].wid / 2 + half;
            const float room = room_beside(o, c[j].wid / 2, a.side, clampf(b && to_bend > 0 ? to_bend - 6 : 5, 5, 30 + a.v));
            const bool by = x < -both - 1.5f - 2.0f * (1 - a.who.brave), inside = b && to_bend > 0 && b->dir == a.side;
            const float level = both * 0.6f;                                 // its front is past the other's rear wheels
            const bool overlap = x < level;
            const float then = overlap ? 0 : gap_then(a, o, x, x - both, std::max(straight, 0.0f), slow, later_by(a, inside, brake_from));
            if (by) { did.passes++; a.stuck = 0; a.cool = 1.0f; a.late = 1.0f; set_mode(a, RACE, -1, 0); }
            else if (x > 70 || !c[j].on || a.mode_t > 20) { did.why[0]++; a.cool = 1.5f; a.late = 1.0f; set_mode(a, RACE, -1, 0); }
            else if (room < need - 0.35f && !overlap) {
                // the door closes: the other side, once, if there is time for it; else behind again
                const float other = room_beside(o, c[j].wid / 2, -a.side, clampf(to_bend - 6, 5, 30 + a.v));
                if (!a.switched && other > need + 0.3f && x - both > 2.5f && straight > a.v) { a.switched = true; a.side = -a.side; }
                else { a.end_why = 1; a.end_num = room - need; did.why[1]++; did.given_up++; a.cool = 1.0f + 3.0f * a.who.patience; a.late = 1.0f; set_mode(a, FOLLOW, j, 0); }
            } else if (!overlap && to_bend > 0 && straight < a.v * 2.5f && then > level + 2.0f + 2.5f * a.who.attack) {
                // it won't be beside it in time: the bend belongs to the other
                a.end_why = 2; a.end_num = then; a.end_num2 = to_bend; a.end_num3 = slow; did.why[2]++; did.given_up++; a.cool = 0.5f + 2.0f * a.who.patience; a.late = 1.0f;
                set_mode(a, FOLLOW, j, 0);
            } else if (!overlap && b && to_bend < 4 && x > level + 0.8f) {
                a.end_why = 3; a.end_num = x; did.why[3]++; did.given_up++; a.cool = 0.5f; a.late = 1.0f; set_mode(a, FOLLOW, j, 0);
            } else a.late = inside ? 1.0f + 0.10f * a.who.brave : 1.0f;                      // on the inside, a little later than wise
        }
        if ((a.mode == RACE || a.mode == FOLLOW || a.mode == DEFEND) && ahead >= 0) {
            const Driver& o = d[ahead];
            const float close = a.v - o.v, need = room_between(me, c[ahead], a, ahead) - c[ahead].wid / 2 + half;
            const bool same = fabsf(o.n - a.n) < need + c[ahead].wid / 2 + 0.3f;
            const float seconds = gap_a / std::max(a.v, 8.0f);
            if (same && seconds < 1.3f) a.stuck += dt * (seconds < 0.7f ? 1.5f : 1.0f); else a.stuck = std::max(0.0f, a.stuck - dt * 0.5f);
            const float bound = 1.2f + 7.0f * a.who.patience - 2.5f * a.who.attack - (a.bump[ahead] > 0.5f ? 2.0f * (a.who.temper - 0.4f) : 0);
            const bool quick = close > 1.2f && gap_a < close * (2.0f + 1.4f * a.who.attack) + 4;    // it comes up to it by itself
            const bool want = a.cool <= 0 && time > 4 && seconds < 1.3f && (quick || a.stuck > bound || !c[ahead].ours);
            const bool in_bend = nb && to_next < 0 && fabsf(t->at(t->k, a.s)) * a.v * a.v > 0.6f * mix3(a.grip, a.v);
            const float dare = (me.len + c[ahead].len) * 0.3f + 2.5f * a.who.attack;                 // a chance is enough for some
            if (want && !in_bend && !(tail && beside)) {
                const float dist = clampf(40 + a.v * 1.5f, 50, 170);
                float best = 0;
                int side = 0;
                for (int q = -1; q <= 1; q += 2) {
                    const float room = room_beside(o, c[ahead].wid / 2, q, b ? clampf(to_bend - 6, 5, dist) : dist);
                    if (room < need + 0.15f) continue;
                    // somebody is there already
                    bool taken = false;
                    for (int j = 0; j < cars; j++) {
                        if (j == i || j == ahead || !c[j].on || !d[j].placed) continue;
                        const float x = t->ahead(a.s, d[j].s);
                        if (x > -me.len - 3 && x < gap_a + 14 && (d[j].n - o.n) * q > 0.8f && fabsf(d[j].n - o.n) < 5.5f) taken = true;
                    }
                    if (taken) continue;
                    float score = std::min(room - need, 3.0f) * 0.4f + (o.n - a.n) * q * -0.12f;
                    if (b && to_bend < 260) score += (b->dir == q ? 1.2f : -0.5f) * (0.5f + a.who.brave);
                    // will it be beside it before the bend?
                    if (gap_then(a, o, gap_a + (me.len + c[ahead].len) / 2, gap_a, straight, slow, later_by(a, b && b->dir == q, brake_from)) > dare) continue;
                    score += 0.5f;
                    if (score > best) { best = score; side = q; }
                }
                if (side) {
                    did.tries++;
                    a.switched = a.out = false;
                    a.stuck = 0;
                    set_mode(a, PASS, ahead, side);
                }
            }
            if (a.mode != PASS && a.mode != GIVE_WAY && a.mode != BACK) {
                if (same && seconds < 1.6f) { if (a.mode != DEFEND) set_mode(a, FOLLOW, ahead, 0); }
                else if (a.mode == FOLLOW) set_mode(a, RACE, -1, 0);
            }
        } else if (a.mode == FOLLOW) set_mode(a, RACE, -1, 0);

        // closing the door: one move, before the braking point, never into somebody who is there already
        if ((a.mode == RACE || a.mode == FOLLOW) && !a.moved && behind >= 0 && b && heavy && !beside && gap_b > 2.0f && gap_a > 14 && lapper < 0) {
            const Driver& o = d[behind];
            const float secs = gap_b / std::max(a.v, 8.0f);
            if (secs < 0.65f && o.v > a.v + 0.3f && to_bend > brake_from + 20 && to_bend < 240 && a.rng.unit() < a.who.defend * 0.25f) {
                a.moved = true; a.moved_bend = bend_id;
                did.defends++;
                set_mode(a, DEFEND, behind, b->dir);
            }
        }
        if (a.mode == DEFEND && (!b || bend_id != a.moved_bend || to_bend < 5 || a.mode_t > 9)) set_mode(a, RACE, -1, 0);

        switch (a.mode) {
        case FOLLOW:
            // on a straight right behind the other: there the air is thin; out of it in time, or in a bend its own line
            if (a.target >= 0 && to_bend > 60 && to_bend - brake_from > 30 && gap_a < 45 && gap_a > 5) {
                const float f = clampf((to_bend - 60) / 60, 0, 1) * 0.8f;
                lane = lane * (1 - f) + d[a.target].n * f;
            }
            break;
        case PASS: {
            const Driver& o = d[a.target];
            const float x = t->ahead(a.s, o.s) - (me.len + c[a.target].len) / 2, close = std::max(0.5f, a.v - o.v);
            const float clear = room_between(me, c[a.target], a, a.target);
            // it stays in the slipstream until the gap is what it needs to swing out, or until the braking is near
            const float swing = 2.0f + close * (1.1f + 0.7f * (1 - a.who.brave));
            a.out = a.out || x < swing || straight < a.v * (1.0f + 0.5f * (1 - a.who.brave));
            lane = o.n + a.side * (a.out ? clear + 0.15f : 0.25f);
            break;
        }
        case DEFEND:
            lane = b->dir > 0 ? edge_hi(b->in, half) - 1.3f : edge_lo(b->in, half) + 1.3f;
            lane = clampf(lane, a.n - 3.2f, a.n + 3.2f);
            break;
        case GIVE_WAY: lane = a.side * (room_between(me, c[a.target], a, a.target) + 0.5f); break;      // off the line, which is the other's
        default: break;
        }
        // the first bends of a race: everybody stays in the column it came in while others are around, so they arrive two abreast
        if (a.opened < 2 && racing < 60 && (a.mode == RACE || a.mode == FOLLOW)) {
            if (racing < 0.5f) a.column = a.n;
            const float crowd = clampf((14 - std::min(gap_a, gap_b)) / 8, beside ? 1.0f : 0.0f, 1);
            const float el = edge_lo(a.s + a.v, half) + 0.3f, eh = edge_hi(a.s + a.v, half) - 0.3f, own = el < eh ? clampf(a.column, el, eh) : (el + eh) / 2;
            if (to_bend > 5 || !heavy) lane = lane * (1 - crowd) + own * crowd;
        }
        if (a.dodge >= 0 && a.mode != BACK) {
            lane = a.dodge_n;
            if (a.mode == PASS && a.target >= 0 && stands(d[a.target])) set_mode(a, RACE, -1, 0);
        }
        a.lane = lane;

        // ---- room for whoever is beside: nobody is pushed off, and a lost bend is let go ----
        a.follow_v = 1e9f; a.follow_j = -1;
        a.keeps = 0; a.turn_out = 0;
        a.lane_to = a.mode == DEFEND ? std::max(to_bend, 10.0f) : a.mode == PASS ? std::max(to_bend, 25.0f) : 1e9f;
        const bool squeezed = a.tight < 8 + a.v * 0.9f;
        if (a.dodge >= 0 && a.mode != BACK) a.lane_to = t->ahead(a.s, d[a.dodge].s) + 7;
        for (int j = 0; j < cars; j++) {
            if (j == i || !c[j].on || !d[j].placed) continue;
            const Driver& o = d[j];
            const float x = t->ahead(a.s, o.s), both = (me.len + c[j].len) / 2, dn = o.n - a.n;
            if (x > 140 || x < -40) continue;
            const float touch = (me.wid + c[j].wid) / 2;
            if (a.dodge >= 0 && stands(o) && x > -both - 1 && fabsf(t->ahead(d[a.dodge].s, o.s)) < 14) {
                const int side = a.dodge_n > o.n ? 1 : -1;
                if (a.keeps < 4) line_between(i, j, side, c, true, &a.keep[a.keeps++]);
                const float rest = side * (o.n + side * (half + half_across(c[j], o) + 0.25f) - a.n), free = x - both - 0.4f;      // to the side still, and ahead
                if (rest > 0 && x > 0 && free < 5 && a.v < 4) a.turn_out = side;
                if (rest > 0 && x > 0) {
                    bool shut = false;                       // somebody is where it wants to go
                    for (int k = 0; k < cars; k++)
                        if (k != i && k != j && c[k].on && d[k].placed && !stands(d[k]) && fabsf(t->ahead(a.s, d[k].s)) < both + 2 && (d[k].n - a.n) * side > 0 && (d[k].n - a.n) * side < rest + touch) shut = true;
                    const float safe = free > 0 ? sqrtf(o.v * o.v + 1.1f * mix2(a.stop, a.v) * free) : 0, swing = std::max(free, 0.0f) / (rest / 2.6f + 0.35f);
                    const float q = std::max(shut ? safe : std::max(safe, swing), free > 0.3f || !shut ? 2.2f : 0.0f);
                    if (q < a.follow_v) { a.follow_v = q; a.follow_j = j; }
                }
                continue;
            }
            const float soon = clampf((a.vs - o.vs) * 0.7f, -8, 14);            // where it will be in a moment
            const bool level = (x > 0 ? x < both + 1.0f : x > -both - 2.8f - 0.03f * a.v) || (x > 0 && x - soon < both + 1.0f) || (x < 0 && x - soon > -both - 1.0f);
            const bool passing = a.mode == PASS && a.target == j, going_by = passing && a.out;
            if (((level && fabsf(dn) > touch * 0.55f) || going_by) && fabsf(dn) < 12 && a.keeps < 4)
                line_between(i, j, going_by && fabsf(dn) < touch * 0.55f ? a.side : dn > 0 ? -1 : 1, c, going_by || fabsf(x) < both, &a.keep[a.keeps++]);
            // straight ahead of it: no faster than it can still slow down behind
            if (x > 0) {
                const float across = fabsf(o.n + (o.vn - a.vn) * 0.4f - a.n), w = touch + (passing ? 0.12f : 0.3f);
                if (std::min(across, fabsf(dn)) < w) {
                    const float keep = passing ? 0.6f : 1.0f + a.v * (0.045f + 0.06f * (1 - a.who.brave)) + (c[j].ours ? 0 : 0.7f) + 1.2f * std::min(2.0f, a.bump[j]) * (1 - a.who.temper);
                    const float free = x - both - keep;
                    float q = free > 0 ? sqrtf(o.v * o.v + 2 * 0.55f * mix2(a.stop, a.v) * free) : std::max(0.0f, o.v + free * 0.9f);
                    if (o.acc < -3) q = std::min(q, std::max(0.0f, o.v + free * 0.8f));          // it brakes: so do we
                    if (q < a.follow_v) { a.follow_v = q; a.follow_j = j; }
                }
            }
            // no road left beside it: the one behind lets go
            if (squeezed && x > -0.5f && x < both + 8 && fabsf(dn) < 6 && o.v - 3.5f < a.follow_v) { a.follow_v = o.v - 3.5f; a.follow_j = 100; }
        }
        if (a.mode == GIVE_WAY && gap_l < 14) a.follow_v = std::min(a.follow_v, a.v * 0.985f);
        if (a.mode == BACK) {
            // back on the road, not across somebody's bows
            const float el = edge_lo(a.s + a.v * 0.6f, half), eh = edge_hi(a.s + a.v * 0.6f, half), in = a.n > 0 ? eh - 0.4f : el + 0.4f;
            a.lane = in;
            if (behind >= 0 && gap_b < 50 && d[behind].v > a.v + 4 && fabsf(a.n) > fabsf(in)) a.lane = a.n > 0 ? eh + 0.6f : el - 0.6f;
        }
    }

    // ---- the way into the lane, and how fast ------------------------------------------------------------------------------
    void plan(int i, const CarNow* c)
    {
        Driver& a = d[i];
        const CarNow& me = c[i];
        const float half = me.wid / 2, v = std::max(a.v, 5.0f);
        // The new way goes on from the old one, not from the car: only so is being beside it seen and steered against. Where the car has
        // come far from it (a slide, a knock) it begins at the car.
        float from = a.n, slope = clampf(a.vs > 4 ? a.vn / a.vs : tanf(clampf(a.e, -0.5f, 0.5f)), -0.3f, 0.3f);
        if (a.planned_once) {
            const float gone = t->ahead(a.at_s, a.s);
            if (gone > -1 && gone < 20) {
                float dir;
                const float was = way_at(a, gone, &dir);
                const float f = clampf((fabsf(a.n - was) - 0.5f) / 0.8f, 0, 1);
                from = was + (a.n - was) * f;
                slope = dir + (slope - dir) * f;
            }
        }
        a.planned_once = true;
        a.at_s = a.s;
        a.p_slope = slope;
        const bool hurry = a.mode == PASS || a.mode == DEFEND || a.dodge >= 0;
        const float grip_use = nerve(a);
        const float brk_use = (0.80f + 0.14f * a.who.brave) * tune.strength * a.who.skill * a.late * (a.error == LATE && a.error_bend == a.bend_seen ? 1.18f : 1.0f)
                              * (a.opened < 1 && racing < 60 ? 0.86f + 0.12f * a.who.brave : 1.0f);

        // What is free: the road, less what the cars beside it need. Where they will be is what they plan themselves; of the player only
        // what it does now is known.
        float lo[kAhead], hi[kAhead], aim[kAhead], bn[kAhead];
        const float across = clampf((hurry ? 3.2f : 2.2f) / v, 0.02f, a.dodge >= 0 && a.v < 8 ? 0.6f : 0.25f);      // how fast it changes over, metres to the side for each along
        a.tight = 1e9f;
        float over_lo = 0, over_hi = 0;
        for (int q = 0; q < kAhead; q++) {
            const float x = plan_at(q), s = a.s + x, sec = x / v;
            float l = edge_lo(s, half), h = edge_hi(s, half);
            if (l > h) l = h = (l + h) / 2;
            if (a.mode == BACK) { l = std::min(l, a.lane); h = std::max(h, a.lane); }
            const float l0 = l, h0 = h;
            for (int k = 0; k < a.keeps; k++) {
                const Keep& w = a.keep[k];
                const Driver& o = d[w.j];
                const float r = w.x + (o.v - v) * sec, clear = w.x < 0 ? 2.8f + 0.03f * v : 1.5f;      // cutting in needs air behind
                if (!w.always && (r > w.both + 1.5f || r < -w.both - clear)) continue;
                if (w.always && r < -w.both - std::max(clear, 3.0f)) continue;    // by then it is behind
                float y = line_at(w, s, half, w.half) + w.side * (half + w.room / 2);
                if (!c[w.j].ours && sec < 1.2f) {
                    // the player may do anything: what it does now counts too
                    const float on = o.n + clampf(o.vn, -2.5f, 2.5f) * std::min(sec, 0.7f) + w.side * (w.half + half + w.room);
                    y = w.side > 0 ? std::max(y, on) : std::min(y, on);
                }
                if (w.side > 0) l = std::max(l, y); else h = std::min(h, y);
            }
            if (l > h) { if (l - h > 0.35f) a.tight = std::min(a.tight, x); const float m = clampf((l + h) / 2, l0, h0); l = h = m; }
            else if ((l > h0 + 0.25f || h < l0 - 0.25f)) a.tight = std::min(a.tight, x);
            l = clampf(l, l0, h0); h = clampf(h, l0, h0);
            if (q == 0) { over_lo = std::max(0.0f, l0 - from); over_hi = std::max(0.0f, from - h0); }
            // it gets to its side of a car in time, not at once; over the road's edge only as far as it is already
            lo[q] = std::max(std::min(l, from + across * x), l0 - std::max(0.0f, over_lo - across * x));
            hi[q] = std::min(std::max(h, from - across * x), h0 + std::max(0.0f, over_hi - across * x));
            aim[q] = clampf(x < a.lane_to ? a.lane : 0, lo[q], hi[q]);
        }
        int moving = 0;                                      // one that stands asks for another lane, not for another line
        for (int k = 0; k < a.keeps; k++) moving += !stands(d[a.keep[k].j]);
        a.free_line += clampf((moving > 0 ? 1.0f : 0.0f) - a.free_line, -0.05f, 0.08f);
        // a change of lane takes little of the grip, however far it is
        const float reach = std::max(v * (hurry ? 0.75f : 1.15f), v * sqrtf(std::min(fabsf(a.lane - from), 8.0f) * 0.75f));
        best_way(a, from, slope, clampf(reach, 14, 110), lo, hi, aim, bn);
        for (int q = 0; q < kAhead; q++) {
            const float x = plan_at(q), s = a.s + x;
            a.pn[q] = bn[q];
            const float kb = most_bend(s, q < kAhead - 1 ? plan_at(q + 1) - x : 6);
            float own = q ? 0 : 2 * (bn[1] - bn[0] - slope * plan_at(1)) / (plan_at(1) * plan_at(1));
            if (q > 0 && q < kAhead - 1) {
                const float h0 = x - plan_at(q - 1), h1 = plan_at(q + 1) - x;
                own = 2 * ((bn[q + 1] - bn[q]) / h1 - (bn[q] - bn[q - 1]) / h0) / (h0 + h1);
            }
            a.pk[q] = kb / std::max(0.35f, 1 - kb * bn[q]) + own;
        }
        // the grip as learned, less on a road that falls away over a crest and more in a hollow
        for (int q = 0; q < kAhead; q++) {
            const float k = std::max(fabsf(a.pk[q]), 1e-5f);
            float w = std::min(a.pv[q] > 1 ? a.pv[q] : a.v, 95.0f);
            for (int r = 0; r < 2; r++) w = std::min(95.0f, sqrtf(mix3(a.grip, w) * grip_use / k));
            a.pv[q] = w;
        }
        for (int q = kAhead - 2; q >= 0; q--) {
            const float h = plan_at(q + 1) - plan_at(q), w = a.pv[q + 1];
            const float g = mix3(a.grip, w) * grip_use, side = std::min(1.0f, w * w * fabsf(a.pk[q + 1]) / g);
            const float hill = kG * t->at(t->up, a.s + plan_at(q));
            const float slow = std::max(1.0f, mix2(a.stop, w) * brk_use * sqrtf(std::max(0.05f, 1 - 1.15f * side * side)) + hill * 0.9f);
            a.pv[q] = std::min(a.pv[q], sqrtf(w * w + 2 * slow * h));
        }
    }
    // The gentlest way inside lo..hi that begins as the last one goes on (from, slope) and tends to aim within about reach metres: the
    // least sum of its bends squared, a small set of equations with two neighbours on each side. Bounds are springs, set where needed.
    void best_way(const Driver& a, float from, float slope, float reach, const float* lo, const float* hi, const float* aim, float* n) const
    {
        double A[kAhead], B[kAhead], C[kAhead], R[kAhead];                        // the matrix's middle and its two side rows, and the right side
        double fa[kAhead] = {}, fb[kAhead] = {}, fc[kAhead] = {}, fr[kAhead] = {};
        const double pull = 1.0 / ((double)reach * reach * reach * reach);
        double W[kAhead];                                                         // a bend taken fast costs more than one taken slowly
        const double c0 = std::max(20.0f, t->at(t->calm, a.s));
        for (int q = 0; q < kAhead; q++) { const double c = t->at(t->calm, a.s + plan_at(q)) / c0; W[q] = std::min(std::max(c * c, 0.01), 100.0); }
        for (int q = 0; q < kAhead; q++) {
            const double H = (q == 0 ? 3 : (plan_at(std::min(q + 1, kAhead - 1)) - plan_at(q - 1)) / 2) * W[q];
            fa[q] += pull * H; fr[q] += pull * H * aim[q];
        }
        for (int q = 1; q < kAhead - 1; q++) {
            const double h0 = plan_at(q) - plan_at(q - 1), h1 = plan_at(q + 1) - plan_at(q), H = (h0 + h1) / 2 * W[q];
            const double u = 2 / (h0 * (h0 + h1)), w = 2 / (h1 * (h0 + h1)), m = -(u + w);
            const double K = -a.free_line * mean_bend(a.s + plan_at(q) - (float)h0 / 2, (float)(h0 + h1) / 2);
            fa[q - 1] += H * u * u; fa[q] += H * m * m; fa[q + 1] += H * w * w;
            fb[q - 1] += H * u * m; fb[q] += H * m * w; fc[q - 1] += H * u * w;
            fr[q - 1] += H * u * K; fr[q] += H * m * K; fr[q + 1] += H * w * K;
        }
        const double hold = 1e3, wall = 0.4;
        fa[0] += hold; fr[0] += hold * from;
        {   // the first piece leaves in the direction given and bends from there
            const double h = plan_at(1), w = 2 / (h * h), K = w * (from + slope * h) - a.free_line * mean_bend(a.s, (float)h / 2);
            fa[1] += h / 2 * w * w; fr[1] += h / 2 * w * K;
        }
        signed char on[kAhead] = {};
        for (int r = 0; r < 4; r++) {
            for (int q = 0; q < kAhead; q++) {
                A[q] = fa[q]; B[q] = fb[q]; C[q] = fc[q]; R[q] = fr[q];
                if (on[q]) { const double f = wall * W[q]; A[q] += f; R[q] += f * (on[q] < 0 ? lo[q] : hi[q]); }
            }
            for (int q = 0; q < kAhead; q++) {                                    // down
                const double p = 1 / A[q];
                if (q + 1 < kAhead) { const double f = B[q] * p; A[q + 1] -= f * B[q]; if (q + 2 < kAhead) B[q + 1] -= f * C[q]; R[q + 1] -= f * R[q]; }
                if (q + 2 < kAhead) { const double f = C[q] * p; A[q + 2] -= f * C[q]; R[q + 2] -= f * R[q]; }
            }
            for (int q = kAhead - 1; q >= 0; q--) {                               // and up
                double z = R[q];
                if (q + 1 < kAhead) z -= B[q] * n[q + 1];
                if (q + 2 < kAhead) z -= C[q] * n[q + 2];
                n[q] = (float)(z / A[q]);
            }
            bool more = false;
            for (int q = 1; q < kAhead; q++) {
                const signed char w = n[q] < lo[q] - 0.02f ? -1 : n[q] > hi[q] + 0.02f ? 1 : 0;
                if (w && on[q] != w) { on[q] = w; more = true; }
            }
            if (!more) break;
        }
    }
    float mean_bend(float s, float h) const
    {
        float b = 0;
        int m = 0;
        for (float q = 0; q < h + 0.1f; q += 3.0f) { b += t->at(t->k, s + q); m++; }
        return b / m;
    }
    float most_bend(float s, float h) const      // the tightest bend from there to the plan's next place
    {
        float b = t->at(t->k, s);
        for (float q = t->ds; q < h; q += t->ds) { const float w = t->at(t->k, s + q); if (fabsf(w) > fabsf(b)) b = w; }
        return b;
    }
    static float node_slope(const Driver& a, int q)
    {
        if (q == 0) return a.p_slope;
        if (q == kAhead - 1) return (a.pn[q] - a.pn[q - 1]) / (plan_at(q) - plan_at(q - 1));
        const float h0 = plan_at(q) - plan_at(q - 1), h1 = plan_at(q + 1) - plan_at(q);
        return ((a.pn[q] - a.pn[q - 1]) / h0 * h1 + (a.pn[q + 1] - a.pn[q]) / h1 * h0) / (h0 + h1);
    }
    static float way_at(const Driver& a, float x, float* dn)      // where the plan is beside the line x metres on, and how it leans there
    {
        x = clampf(x, 0, plan_at(kAhead - 1) - 0.01f);
        const int q = std::min(plan_place(x), kAhead - 2);
        const float h = plan_at(q + 1) - plan_at(q), u = (x - plan_at(q)) / h, m0 = node_slope(a, q) * h, m1 = node_slope(a, q + 1) * h, p0 = a.pn[q], p1 = a.pn[q + 1];
        if (dn) *dn = ((6 * u * u - 6 * u) * (p0 - p1) + (3 * u * u - 4 * u + 1) * m0 + (3 * u * u - 2 * u) * m1) / h;
        return (2 * u * u * u - 3 * u * u + 1) * p0 + (u * u * u - 2 * u * u + u) * m0 + (3 * u * u - 2 * u * u * u) * p1 + (u * u * u - u * u) * m1;
    }
    static int plan_place(float x) { return x < 48 ? (int)(x / 3) : x < 144 ? 16 + (int)((x - 48) / 6) : 32 + (int)((x - 144) / 16); }
    float planned(const Driver& a, const float* p, float x) const
    {
        x = clampf(x, 0, plan_at(kAhead - 1) - 0.01f);
        const int q = std::min(plan_place(x), kAhead - 2);
        return p[q] + (p[q + 1] - p[q]) * (x - plan_at(q)) / (plan_at(q + 1) - plan_at(q));
    }

    // ---- wheel and pedals -------------------------------------------------------------------------------------------------
    void drive(int i, const CarNow& me, float dt)
    {
        Driver& a = d[i];
        const float v = std::max(a.v, 3.0f), gone = t->ahead(a.at_s, a.s);
        // the wheel: the way a moment ahead, and back to it where it is left
        const float near = v * 0.11f;
        float lean;
        const float n0 = way_at(a, gone, &lean);
        const float k = planned(a, a.pk, gone + near);
        // Where it goes follows where it points only after a while, so the front is what is steered by; how far the two are apart in the
        // long run comes on top.
        a.beta_slow += (clampf(a.beta, -0.15f, 0.15f) - a.beta_slow) * clampf(dt * 2.2f, 0, 1);
        const float miss = clampf(a.n - n0, -1.5f, 1.5f);
        a.always = clampf(a.always + miss * dt * 0.5f, -0.5f, 0.5f) * (1 - dt * 0.15f);       // beside it all the time, on one side
        const float en = a.n - n0 + a.always, es = a.e + a.beta_slow - atanf(lean);
        a.beside = a.n - n0;
        const float reach = clampf(v * 0.70f, 7, 45) * (1 - std::min(0.3f, fabsf(k) * 6));      // hairpins: back to it sooner
        const float back = -(en / (reach * reach) * 1.4f + 2.1f * es / reach);
        const float grip = mix3(a.grip, v);
        const float most = grip * 1.12f / (v * v);
        const float want = clampf(k + clampf(back, -0.75f * most, 0.75f * most), -most, most);
        // The front wheels are set against the way the front really goes, not against the car: when the tail comes round, or the car
        // still drifts from the last bend, the wheel goes along by itself. On top of that comes the slip the tyres need for this bend.
        const float fwd = std::max(3.0f, me.vx * me.hx + me.vy * me.hy), across = -me.vx * me.hy + me.vy * me.hx;
        const float flow = atan2f(across + me.base / 2 * me.yaw, fwd), plain = atanf(me.base / 2 * want);
        const float tied = clampf((v - 6) / 8, 0, 1);                              // walking pace: as the wheels point, so it goes
        const float slip = clampf(v * v * want * a.push, -0.13f, 0.13f);
        float steer = (plain * 2) * (1 - tied) + (flow + slip) * tied;
        const float turn = me.yaw - v * want;
        steer -= clampf(turn * (0.03f + 0.35f / v), -0.15f, 0.15f);
        steer = clampf(steer, flow - 0.15f, flow + 0.15f);
        if (a.turn_out) steer = (a.turn_out * 0.75f - a.e) * 2.0f;
        steer = clampf(steer, -0.6f, 0.6f);
        const float quick = (2.2f + 2.0f * (1 - a.who.smooth)) * dt;
        a.steer += clampf(steer - a.steer, -quick, quick);

        // the speed it should have now, and a moment from now
        float go = std::min(planned(a, a.pv, gone + v * 0.05f), a.follow_v);
        const float then = std::min(planned(a, a.pv, gone + v * 0.35f), a.follow_v);
        const float over = a.v - go, now_slope = (go - then) / 0.30f;                 // m/s too fast, and what the plan slows by
        a.slope += (now_slope - a.slope) * clampf(dt * 14, 0, 1);
        const float slope = a.slope;
        if (a.away > 0) go = std::min(go, 25.0f);
        float brake = 0, gas = 0;
        const float have = std::max(4.0f, a.bite);
        const float need = std::max(slope, 0.0f) + over * 3.0f;                       // m/s^2 to lose
        if (need > 0.8f) brake = clampf((need - 0.5f) / have, 0, 1);
        const float side = clampf(fabsf(a.side_acc) / grip, 0, 1), left = sqrtf(std::max(0.0f, 1 - side * side));
        if (brake > 0 && !(a.error == LOCKED && a.error_bend == a.bend_seen && a.error_t < 0.8f)) {
            brake = std::min(brake, std::max(0.10f, 0.05f + 0.95f * left));
            if (fabsf(a.beta) > 0.035f) brake *= clampf(1 - (fabsf(a.beta) - 0.035f) * 9, 0.15f, 1);      // the tail wants out
            if (me.lock > 0.055f) brake *= clampf(1 - (me.lock - 0.055f) * 7.0f, 0.2f, 1);
        } else if (brake > 0.3f) { a.error_t += dt; brake = 1; }                      // it stamps on them: the wheels stand
        if (brake < 0.04f) {
            brake = 0;
            gas = clampf(-need * 0.35f + 0.25f, 0, 1);
            // out of a bend: as much as the tyres have left
            const bool careless = a.error == SLIDE && a.error_bend == a.bend_seen && a.error_t < 0.5f && side > 0.6f;
            if (careless) a.error_t += dt;
            else gas = std::min(gas, 0.22f + 1.25f * left * (0.85f + 0.15f * a.who.brave));
            if (!careless && me.spin > 0.05f) gas *= clampf(1 - (me.spin - 0.05f) * 5.0f, 0.15f, 1);
            if (fabsf(a.beta) > 0.06f && !careless) gas *= clampf(1 - (fabsf(a.beta) - 0.06f) * 7, 0.1f, 1);
        }
        const float up = (2.5f + 4.0f * (1 - a.who.smooth)) * dt;
        a.throttle = gas > a.throttle ? std::min(gas, a.throttle + up) : std::max(gas, a.throttle - 10 * dt);
        a.brake = brake > a.brake ? std::min(brake, a.brake + 7 * dt) : std::max(brake, a.brake - 9 * dt);
        if (a.brake > 0.05f) a.throttle = 0;
    }

    void step(float dt, const CarNow* c, CarOut* out)
    {
        time += dt;
        tick++;
        {   // under way: more than half of them drive
            int go = 0, there = 0;
            for (int i = 0; i < cars; i++) if (c[i].on) { there++; go += d[i].v > 8; }
            if (go * 2 > there) racing += dt;
        }
        for (int i = 0; i < cars; i++) look(i, c[i], dt);
        for (int i = 0; i < cars; i++) {
            Driver& a = d[i];
            out[i] = CarOut();
            if (!c[i].on || !c[i].ours || !a.placed) { a.lost += dt; continue; }
            const float half = c[i].wid / 2, out_by = std::max(a.n - edge_hi(a.s, half), edge_lo(a.s, half) - a.n);
            if (out_by > half * 1.1f) a.away += dt; else a.away = std::max(0.0f, a.away - 3 * dt);
            learn(i, c[i], dt);
            if ((int)(tick % 6) == a.due || a.at_s == 0) {
                decide(i, c, dt * 6);
                plan(i, c);
            } else if (tick % 2 == 0) plan(i, c);
            drive(i, c[i], dt);
            // across the road, or nearly standing: the game's own driver knows how to turn round
            const bool turned = fabsf(a.e) > 1.2f || (a.v < 2.5f && time > 6);
            a.lost = turned ? a.lost + dt : std::max(0.0f, a.lost - dt);
            out[i].ours = !(turned && a.lost > 0.5f) && fabsf(a.n) < 40;
            out[i].steer = a.steer; out[i].throttle = a.throttle; out[i].brake = a.brake;
        }
    }
};

static_assert(std::is_trivially_copyable<Field::Kept>::value, "only numbers");

}  // namespace rival
