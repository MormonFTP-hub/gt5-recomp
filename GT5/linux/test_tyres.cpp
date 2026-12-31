// test_tyres.cpp - what a tyre goes through (src/gt5_tyre_model.h) and the rubber on the road (src/gt5_tyre_road.h) without the game: a car as
// a point with four wheels that laps a made-up track at the limit of its grip, cold starts, stints, a locked wheel, rain, any length of step.
//   g++ -std=c++17 -O2 test_tyres.cpp && ./a.out [folder for the traces as CSV]        Exit 0 = all right.
#define _CRT_SECURE_NO_WARNINGS
#include "../src/gt5_tyre_model.h"
#include "../src/gt5_tyre_road.h"

#include <stdio.h>
#include <stdlib.h>

#include <chrono>
#include <string>
#include <vector>

using namespace tyre;
static int bad, checks;
static void check(bool ok, const char* what) { checks++; bad += !ok; printf("%s %s\n", ok ? "ok   " : "WRONG", what); }
#define CHECK(ok, ...) do { char b_[240]; snprintf(b_, sizeof b_, __VA_ARGS__); check(ok, b_); } while (0)

// ---- the car and the track -------------------------------------------------------------------------------------------------------------
struct Car {
    float mass = 1300, mu = 1.4f, wear = 0.30f, power = 300e3f, cda = 0.70f, down = 0.0f;   // down: newtons for (m/s)^2
    float front = 0.52f, high = 0.17f;               // weight on the front; height of the middle over the wheelbase
    float peak = 0.11f;                              // tangent of the slip angle, and the slip ratio, at the peak
    bool drives_front = false;
};
struct Bit { float len, bend; };                     // metres, 1/m (+ left)
static const Bit kTrack[] = { {700, 0}, {90, -1 / 45.0f}, {160, 0}, {120, 1 / 80.0f}, {80, -1 / 60.0f}, {330, 0}, {180, -1 / 140.0f}, {250, 0}, {60, 1 / 25.0f},
                              {260, 0}, {200, 1 / 190.0f}, {120, -1 / 70.0f}, {420, 0}, {75, -1 / 32.0f}, {190, 0}, {110, -1 / 95.0f}, {140, 1 / 110.0f}, {300, 0},
                              {130, -1 / 55.0f}, {480, 0} };
struct Track {
    std::vector<float> bend, x, y;                   // at every metre
    Track()
    {
        std::vector<float> raw;
        for (const Bit& b : kTrack) for (int i = 0; i < (int)b.len; i++) raw.push_back(b.bend);
        const int n = (int)raw.size();
        bend.resize(n);
        for (int i = 0; i < n; i++) { float s = 0; for (int k = -15; k <= 15; k++) s += raw[(i + k + n) % n]; bend[i] = s / 31.0f; }   // nobody turns at once
        float h = 0, px = 0, py = 0;
        for (int i = 0; i < n; i++) { x.push_back(px); y.push_back(py); h += bend[i]; px += cosf(h); py += sinf(h); }
    }
};
static const Track g_track;

struct Drive {
    float push = 0.97f;                              // how much of the grip is used at most; above 1: the car slides beyond the peak
    float lock = 0.0f;                               // seconds with a front left wheel that stands, once a lap in the first braking
    float water = 0.0f, air = 25.0f, road = 34.0f, dt = 1.0f / 60.0f, wear = 1.0f;
    bool warm = false;                               // begins as warm as can be
};
struct Lap { float time, best_time, tread[4], carcass[4], worn[4], mean[4], grip, bar, grain, flat, hottest, work; };   // mean: of tread and carcass, over the lap

// The speed at every metre of a lap at the limit, with so much grip on the four wheels.
static std::vector<float> speeds(const Car& c, float grip, float push)
{
    const std::vector<float>& b = g_track.bend;
    const int n = (int)b.size();
    std::vector<float> v(n);
    const float mu = c.mu * grip * fminf(push, 1.0f);
    for (int i = 0; i < n; i++) {
        const float k = fabsf(b[i]) * c.mass - mu * c.down;
        v[i] = k <= 1e-4f ? 95.0f : fminf(sqrtf(mu * c.mass * 9.81f / k), 95.0f);
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 2 * n - 1; i >= 0; i--) {       // braking
            const float w = v[(i + 1) % n], most = mu * (9.81f + c.down * w * w / c.mass), side = w * w * fabsf(b[i % n]);
            const float a = sqrtf(fmaxf(most * most - side * side, 0.0f)) + 0.6f * c.cda * w * w / c.mass;
            v[i % n] = fminf(v[i % n], sqrtf(w * w + 2.0f * a));
        }
        for (int i = 0; i < 2 * n; i++) {            // driving
            const float w = v[i % n], most = mu * (9.81f + c.down * w * w / c.mass), side = w * w * fabsf(b[i % n]);
            const float grip_a = 0.55f * sqrtf(fmaxf(most * most - side * side, 0.0f)), power_a = c.power / (c.mass * fmaxf(w, 5.0f));
            const float a = fminf(grip_a, power_a) - 0.6f * c.cda * w * w / c.mass;
            v[(i + 1) % n] = fminf(v[(i + 1) % n], sqrtf(fmaxf(w * w + 2.0f * a, 1.0f)));
        }
    }
    return v;
}

struct Trace { FILE* f = nullptr; float t = 0; int every = 0; };

static std::vector<Lap> stint(const Car& c, const Drive& d, int laps, Road* road = nullptr, Trace* out = nullptr, Wheel* keep = nullptr, int cars = 1)
{
    const Compound comp = compound(c.mu, c.wear);
    Wheel w[4];
    for (Wheel& x : w) { x.fresh(comp, d.warm ? comp.best : comp.start > d.air ? comp.start : d.air, d.air); if (d.warm) x.air = comp.best * 0.92f; }
    const int n = (int)g_track.bend.size();
    float best = 0;
    { const std::vector<float> v = speeds(c, 1.0f, d.push); for (float x : v) best += 1.0f / x; }
    std::vector<Lap> all;
    float was[4][3] = {};
    bool have = false;
    for (int lap = 0; lap < laps; lap++) {
        Lap L{};
        L.best_time = best; L.grip = 0; L.hottest = 0;
        float s = 0, t = 0, locked = 0;
        int steps = 0;
        while (s < (float)n) {
            // ten times a lap the driver finds out what the grip is now
            static std::vector<float> v;
            static int asked = -1;
            const float g = 0.5f * (fminf(w[0].grip, w[1].grip) + fminf(w[2].grip, w[3].grip)) * 0.4f + 0.6f * 0.25f * (w[0].grip + w[1].grip + w[2].grip + w[3].grip);
            const int part = (int)(s * 10.0f / n) + lap * 10;
            if (part != asked || steps == 0) { v = speeds(c, g, d.push); asked = part; }
            const int i = (int)s % n;
            const float V = v[i], next = v[(i + 1) % n], ax = (next * next - V * V) * 0.5f, b = g_track.bend[i], ay = V * V * b;
            const float drag = 0.6f * c.cda * V * V, fx = c.mass * ax + drag, fy = c.mass * ay;
            const float total = c.mass * 9.81f + c.down * V * V, dx = c.high * c.mass * ax, dy = 0.32f * c.mass * ay;
            const float used = fminf(sqrtf(fx * fx + fy * fy) / (c.mu * g * total), 1.0f);
            float slip = (1.0f - cbrtf(1.0f - fminf(used, 0.985f)));                    // of a brush tyre
            if (used > 0.9f && d.push > 1.0f) slip *= 1.0f + 4.0f * (d.push - 1.0f);
            const float ang = atan2f(fy, fx);
            for (int k = 0; k < 4; k++) {
                const bool fr = k < 2, left = !(k & 1);
                const float axle = fr ? c.front : 1.0f - c.front;
                In in;
                in.dt = d.dt; in.usual = c.mass * 9.81f * axle * 0.5f;
                in.load = fmaxf(axle * 0.5f * total + (fr ? -0.5f : 0.5f) * dx + (left ? -1.0f : 1.0f) * dy * axle, 0.0f);
                const float F = c.mu * w[k].grip * in.load * used, vs = slip * c.peak * V;
                const bool drives = fr == c.drives_front;
                float along = cosf(ang);
                if (fx > 0) along *= drives ? 1.6f : 0.05f;
                in.fx = F * along; in.fy = F * sinf(ang);
                in.slide_x = vs * fabsf(along); in.slide_y = vs * fabsf(sinf(ang));
                in.speed = V; in.rim = V + (fx > 0 ? 1 : -1) * in.slide_x;
                if (d.lock > 0 && k == 0 && ax < -6.0f && locked < d.lock) { locked += d.dt; in.rim = 0; in.slide_x = V; in.fx = -c.mu * 0.75f * in.load; in.slide_y = 0; }
                in.lean = 0.035f - (left ? -1.0f : 1.0f) * 0.02f * ay / 12.0f;
                in.side = left ? 1.0f : -1.0f;
                in.air = d.air; in.road = d.road; in.water = d.water; in.wear = d.wear;
                float p[3] = { g_track.x[i] - sinf(0.0f) + (left ? 0.75f : -0.75f) * 0.7f, g_track.y[i] + (left ? 0.75f : -0.75f) * 0.7f, 0 };
                if (road) road->at(p, &in.rubber, &in.marbles); else in.rubber = 0.4f;
                w[k].step(comp, in);
                if (road) {
                    if (have) for (int r = 0; r < cars; r++) road->roll(was[k], p, w[k].work, d.water);
                    for (int q = 0; q < 3; q++) was[k][q] = p[q];
                }
                if (w[k].tread() > L.hottest) L.hottest = w[k].tread();
                L.mean[k] += 0.5f * (w[k].tread() + w[k].carcass);
                if (k == 1) L.work += w[k].work;
            }
            have = true;
            if (out && out->f && steps % 12 == 0)
                fprintf(out->f, "%.2f,%d,%.1f,%.2f,%.2f,%.1f,%.1f,%.1f,%.1f,%.3f,%.4f,%.4f,%.4f,%.3f\n", out->t + t, lap, s, V, ay / 9.81f, w[1].strip[0], w[1].strip[1], w[1].strip[2],
                        w[1].carcass, w[1].bar, w[1].grip, w[1].wear(), w[1].stiff, w[1].grain);
            L.grip += g;
            s += V * d.dt; t += d.dt; steps++;
        }
        L.time = t; L.grip /= steps; for (float& m : L.mean) m /= steps; L.bar = w[1].bar; L.grain = w[1].grain;
        for (int k = 0; k < 4; k++) { L.tread[k] = w[k].tread(); L.carcass[k] = w[k].carcass; L.worn[k] = w[k].wear(); if (w[k].flat() > L.flat) L.flat = w[k].flat(); }
        if (out) out->t += t;
        all.push_back(L);
    }
    if (keep) for (int k = 0; k < 4; k++) keep[k] = w[k];
    return all;
}

static void say(const char* what, const std::vector<Lap>& l)
{
    printf("  %s\n", what);
    for (size_t i = 0; i < l.size(); i++)
        printf("    lap %2d  %.2f s (%+.2f %%)  grip %.3f  %3.0f %3.0f %3.0f %3.0f degrees (hottest %3.0f, carcass %3.0f)  worn %4.1f %4.1f %4.1f %4.1f %%  %.2f bar  grain %.2f  work %.0f\n", (int)i + 1, l[i].time,
               100.0f * (l[i].time / l[i].best_time - 1.0f), l[i].grip, l[i].mean[0], l[i].mean[1], l[i].mean[2], l[i].mean[3], l[i].hottest, l[i].carcass[1], 100 * l[i].worn[0],
               100 * l[i].worn[1], 100 * l[i].worn[2], 100 * l[i].worn[3], l[i].bar, l[i].grain, l[i].work);
}

int main(int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : nullptr;
    auto trace = [&](const char* name) {
        Trace t;
        if (dir) { t.f = fopen((std::string(dir) + "/" + name + ".csv").c_str(), "w"); if (t.f) fprintf(t.f, "t,lap,s,v,lat,in,mid,out,carcass,bar,grip,worn,stiff,grain\n"); }
        return t;
    };
    struct Kind { const char* name; float mu, wear; } kinds[] = { { "comfort_hard", 1.0f, 0.02f }, { "comfort_soft", 1.2f, 0.19f }, { "sports_hard", 1.3f, 0.25f }, { "sports_medium", 1.4f, 0.30f },
        { "sports_soft", 1.5f, 0.35f }, { "racing_hard", 1.6f, 0.38f }, { "racing_medium", 1.7f, 0.41f }, { "racing_soft", 1.8f, 0.43f } };

    printf("ten laps on each, a car that fits them\n");
    std::vector<Lap> stints[8];
    for (int k = 0; k < 8; k++) {
        Car c;
        c.mu = kinds[k].mu; c.wear = kinds[k].wear;
        c.mass = k < 2 ? 1250 : k < 5 ? 1450 : 1150; c.power = k < 2 ? 130e3f : k < 5 ? 330e3f : 400e3f; c.down = k < 5 ? 0.2f : 1.6f;
        c.peak = k < 2 ? 0.14f : k < 5 ? 0.12f : 0.10f; c.drives_front = k < 2;
        Drive d;
        Trace t = trace(kinds[k].name);
        stints[k] = stint(c, d, 10, nullptr, &t);
        if (t.f) fclose(t.f);
        say(kinds[k].name, stints[k]);
        const std::vector<Lap>& l = stints[k];
        const float later = l[3].time / l[3].best_time - 1.0f, first = l[0].time / l[0].best_time - 1.0f;
        CHECK(fabsf(later) < 0.01f, "%s: the fourth lap is within 1 %% of the game's own (%+.2f %%)", kinds[k].name, 100 * later);
        CHECK(first > 0.001f && first < 0.03f, "%s: the first one, cold, costs a little (%+.2f %%)", kinds[k].name, 100 * first);
        const Compound cc = compound(c.mu, c.wear);
        CHECK(fabsf(l[5].mean[1] - cc.best) < cc.half + 8.0f, "%s: warm it is about where it should be (%.0f, best %.0f)", kinds[k].name,
              l[5].mean[1], cc.best);
    }
    CHECK(stints[7][9].worn[1] > 1.4f * stints[5][9].worn[1], "racing soft wears faster than hard (%.1f %% and %.1f %% in ten laps)", 100 * stints[7][9].worn[1], 100 * stints[5][9].worn[1]);
    CHECK(stints[7][9].worn[1] > 0.12f && stints[7][9].worn[1] < 0.60f, "ten laps of racing soft leave marks but don't end it");
    CHECK(stints[0][9].worn[1] < 0.12f, "comfort hard hardly wears");

    Car gt; gt.mu = 1.8f; gt.wear = 0.43f; gt.mass = 1150; gt.power = 400e3f; gt.down = 1.6f; gt.peak = 0.10f;
    printf("a driver who slides\n");
    {
        Drive hard; hard.push = 1.25f; hard.wear = 1.0f;
        Trace t = trace("racing_soft_sliding");
        const std::vector<Lap> l = stint(gt, hard, 10, nullptr, &t);
        if (t.f) fclose(t.f);
        say("racing soft, pushed beyond the peak", l);
        Drive ease;                                                          // as above
        const std::vector<Lap> e = stint(gt, ease, 10);
        float a = 0, b = 0;
        for (int i = 0; i < 10; i++) { a += l[i].time / l[i].best_time; b += e[i].time / e[i].best_time; }
        CHECK(l[9].worn[1] > 1.3f * e[9].worn[1] && l[6].hottest > e[6].hottest + 8.0f, "sliding costs tread and heats (%.0f %% against %.0f %%, %.0f against %.0f degrees)",
              100 * l[9].worn[1], 100 * e[9].worn[1], l[6].hottest, e[6].hottest);
        CHECK(a > b + 0.05f, "and time: %.1f s over ten laps, against what its grip would allow", (a - b) * e[0].best_time);
    }
    printf("wear ten times as fast\n");
    {
        Drive d; d.wear = 10.0f;
        const std::vector<Lap> l = stint(gt, d, 8);
        say("racing soft", l);
        CHECK(l[7].time > l[1].time * 1.02f, "worn out it is clearly slower");
        CHECK(l[7].grip > 0.6f, "and can still be driven");
    }
    printf("a cold day and a hot one\n");
    {
        Drive cold; cold.air = 8; cold.road = 10;
        Drive hot; hot.air = 34; hot.road = 52;
        const std::vector<Lap> a = stint(gt, cold, 6), b = stint(gt, hot, 6);
        say("8 degrees", a); say("34 degrees, the road 52", b);
        CHECK(fabsf(a[5].time / a[5].best_time - 1) < 0.02f && fabsf(b[5].time / b[5].best_time - 1) < 0.025f, "both within 2.5 %%");
        CHECK(b[5].bar > a[5].bar, "the hot day has more pressure (%.2f and %.2f bar)", b[5].bar, a[5].bar);
    }
    printf("a wheel that stands\n");
    {
        Drive d; d.lock = 1.0f;
        Wheel w[4];
        stint(gt, d, 1, nullptr, nullptr, w);
        CHECK(w[0].flat() > 0.4f && w[0].flat() < 3.0f && w[1].flat() == 0.0f, "one second of standing at speed: %.2f mm flat, the others round", w[0].flat());
        if (dir) { FILE* f = fopen((std::string(dir) + "/flat.csv").c_str(), "w"); if (f) { fprintf(f, "turn,mm\n"); for (int i = 0; i <= 200; i++) fprintf(f, "%.3f,%.4f\n", i / 200.0, w[0].flat_at(i / 200.0f)); fclose(f); } }
        Drive e;
        Wheel r[4];
        stint(gt, e, 3, nullptr, nullptr, r);
        CHECK(r[0].flat() == 0.0f && r[2].flat() == 0.0f, "nobody who brakes without locking gets one");
        const Compound cc = compound(1.8f, 0.43f);
        In in; in.load = 4000; in.speed = in.rim = 50; in.fy = 5000; in.slide_y = 2.5f;
        const float was = w[0].flat();
        for (int i = 0; i < 60 * 600; i++) w[0].step(cc, in);
        CHECK(w[0].flat() < 0.75f * was, "ten minutes later the tread has worn down to part of it (%.2f mm)", w[0].flat());
    }
    printf("rain\n");
    {
        Drive d; d.water = 0.5f; d.air = 16; d.road = 17; d.warm = true;
        Car wet = gt; wet.mu = 1.1f;
        const std::vector<Lap> l = stint(wet, d, 3);
        say("water on the road", l);
        CHECK(l[2].tread[1] < 45.0f, "the tread gets cold (%.0f)", l[2].tread[1]);
        CHECK(l[2].grip > 0.95f, "but the water decides what grip there is, not the warmth");
        Car rain = gt; rain.mu = 1.55f; rain.wear = 0.54f;
        Drive dry;
        const std::vector<Lap> r = stint(rain, dry, 5);
        say("rain tyres on a dry road", r);
        CHECK(r[4].grip < 0.97f && r[4].worn[1] > 0.10f, "rain tyres on a dry road overheat and go");
    }
    printf("the road\n");
    {
        Road road;
        Drive d;
        Trace t = trace("rubber");
        const std::vector<Lap> l = stint(gt, d, 10, &road, &t, nullptr, 16);
        if (t.f) fclose(t.f);
        say("sixteen cars on a clean road", l);
        {
            const std::vector<Lap> never = stint(gt, d, 10, nullptr);          // the same with a road that stays as it is
            CHECK(l[7].grip - never[7].grip > l[0].grip - never[0].grip + 0.004f, "the line gains grip as the race goes on (%+.2f %% in the first lap, %+.2f %% in the eighth)", 100 * (l[0].grip - never[0].grip), 100 * (l[7].grip - never[7].grip));
        }
        float line = 0, off = 0, rub = 0, m; int n = (int)g_track.bend.size(), at = 0;
        for (int i = 0; i < n; i++)
            if (fabsf(g_track.bend[i]) > 0.01f) {
                float r; const float p[3] = { g_track.x[i] + 0.525f, g_track.y[i] + 0.525f, 0 }, q[3] = { g_track.x[i] + 2.2f, g_track.y[i] + 2.2f, 0 };
                road.at(p, &r, &m); rub += r; line += m; road.at(q, &r, &m); off += m; at++;
            }
        CHECK(rub / at > 0.35f, "rubber on the line in corners: %.2f", rub / at);
        CHECK(off / at > 0.15f && off > 4 * line, "marbles beside it: %.2f, on it: %.2f", off / at, line / at);
        printf("  squares used: %d\n", road.used());
        const float p[3] = { g_track.x[720], g_track.y[720] + 0.0f, 0 };
        float r0, r1;
        const float a[3] = { p[0] - 0.4f, p[1], 0 }, b[3] = { p[0] + 0.4f, p[1], 0 };
        for (int i = 0; i < 300; i++) road.roll(a, b, 1.0f, 0.0f);
        road.at(p, &r0, &m);
        for (int i = 0; i < 300; i++) road.roll(a, b, 1.0f, 0.8f);
        road.at(p, &r1, &m);
        CHECK(r1 < 0.2f * r0, "rain washes it away (%.2f to %.2f)", r0, r1);
        Wheel w; const Compound cc = compound(1.8f, 0.43f); w.fresh(cc, cc.best, 25);
        In in; in.load = 3500; in.speed = in.rim = 30; in.fy = 4000; in.slide_y = 1.6f; in.marbles = 1; in.rubber = 0.4f;
        for (int i = 0; i < 90; i++) w.step(cc, in);
        const float dirty = w.grip; in.marbles = 0;
        for (int i = 0; i < 60 * 9; i++) w.step(cc, in);
        CHECK(dirty < 0.97f && w.marbles < 0.06f, "marbles cost %.1f %% and are gone 270 m later", 100 * (1 - dirty));
    }
    printf("any length of step, any numbers\n");
    {
        float ref = 0;
        for (float hz : { 960.0f, 240.0f, 60.0f, 30.0f, 15.0f }) {
            Drive d; d.dt = 1.0f / hz;
            const std::vector<Lap> l = stint(gt, d, 4);
            if (hz == 960.0f) ref = l[3].carcass[1];
            CHECK(fabsf(l[3].carcass[1] - ref) < 2.0f, "%3.0f steps a second: carcass %.1f, worn %.2f %%", hz, l[3].carcass[1], 100 * l[3].worn[1]);
        }
        unsigned seed = 7;
        auto rnd = [&](float a, float b) { seed = seed * 1664525u + 1013904223u; return a + (b - a) * (float)(seed >> 8) / 16777216.0f; };
        bool fine = true;
        Wheel w; Compound c = compound(1.5f, 0.35f); w.fresh(c, 20, 20);
        for (int i = 0; i < 2000000 && fine; i++) {
            if (i % 5000 == 0) { c = compound(rnd(0.4f, 2.3f), rnd(0, 0.8f)); w.fresh(c, rnd(-10, 90), rnd(-10, 45)); }
            In in;
            in.dt = rnd(0, 0.3f); in.load = rnd(-2000, 40000); in.usual = rnd(0, 6000); in.fx = rnd(-30000, 30000); in.fy = rnd(-30000, 30000);
            in.slide_x = rnd(-100, 100); in.slide_y = rnd(-60, 60); in.speed = rnd(-60, 120); in.rim = i % 3 ? rnd(-20, 140) : 0; in.lean = rnd(-1, 1); in.side = i & 1 ? 1.0f : -1.0f;
            in.air = rnd(-10, 45); in.road = rnd(-5, 65); in.water = rnd(0, 1); in.rubber = rnd(0, 1); in.marbles = rnd(0, 1); in.tarmac = i % 7 != 0; in.wear = rnd(0, 10);
            w.step(c, in);
            fine = w.grip >= 0.45f && w.grip <= 1.05f && w.stiff >= 0.8f && w.stiff <= 1.15f && w.carcass >= -20 && w.carcass <= 220 && w.wear() >= 0 && w.wear() <= 1 && w.grain >= 0 && w.grain <= 1 &&
                   w.marbles >= 0 && w.marbles <= 1 && w.blister >= 0 && w.blister <= 1 && w.bar > -1 && w.bar < 6 && w.flat() <= 4 && w.turn >= 0 && w.turn <= 1 && w.gauge(c) >= 20;
        }
        check(fine, "two million steps of nonsense stay in their limits");
        w.fresh(c, 60, 20);
        In in; in.load = 4000; in.speed = in.rim = 50; in.fy = 5000; in.slide_y = 2;
        const auto t0 = std::chrono::steady_clock::now();
        float sum = 0;
        for (int i = 0; i < 1000000; i++) { in.slide_y = 1.0f + (float)(i & 7) * 0.2f; w.step(c, in); sum += w.grip; }
        const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / 1e6;
        CHECK(ns < 3000, "a wheel's step takes %.0f ns: sixteen cars %.1f us of each 16.7 ms (%.0f)", ns, ns * 64 / 1000, sum > 0 ? 1.0 : 0.0);
    }
    if (dir) {                                                                // what warmth and wear leave of the grip
        FILE* f = fopen((std::string(dir) + "/curves.csv").c_str(), "w");
        if (f) {
            fprintf(f, "t,comfort_hard,sports_medium,racing_hard,racing_soft,f1,rain\n");
            for (int t = 0; t <= 170; t += 2) {
                fprintf(f, "%d", t);
                const float m[6][2] = { { 1.0f, 0.02f }, { 1.4f, 0.3f }, { 1.6f, 0.38f }, { 1.8f, 0.43f }, { 2.1f, 0.5f }, { 1.55f, 0.54f } };
                for (const auto& k : m) fprintf(f, ",%.4f", Wheel::warmth(compound(k[0], k[1]), (float)t, 0));
                fprintf(f, "\n");
            }
            fclose(f);
        }
    }
    printf("%d of %d wrong\n", bad, checks);
    return bad ? 1 : 0;
}
