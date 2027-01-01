// gt5_tyre_model.h - what a tyre goes through (GT5_TYRES, gt5_tyres.cpp): heat, pressure, wear, flat spots, marbles. One wheel, no game
// in here, so a test can drive it (GT5/linux/test_tyres.cpp).
//
// Three strips of tread (inside, middle, outside), the carcass under them, the air in it. All amounts are for one newton of the load the
// wheel usually carries, so a kart and a Le Mans car go by the same numbers.
//
//   heat in    sliding: force times how fast the rubber slides over the road, on the strip that carries the load. Flexing: into the carcass.
//   heat out   the air streaming past, the road, water on it; from the strips to the carcass, from there to the air inside.
//   pressure   follows the air inside. Low: the edges carry more and the tyre is softer. High: the middle.
//   wear       the work done by sliding, faster on a tyre that is too hot. The grip goes slowly at first, quickly at the end.
//   graining   sliding on cold rubber tears it up. In its window it rubs smooth again.
//   blisters   a carcass far too hot. They stay.
//   flat spot  the tread in 24 parts around the wheel: one that stands while the car moves loses rubber where it touches.
//   marbles    picked up beside the line, thrown off again within some 200 m.
//
// What comes out: two factors, 1 = the game's own tyre. grip is for the most force the tyre can give, stiff for how much it gives at a small
// slip. On warm, new tyres on a road with a little rubber on it both are 1.
#pragma once
#include <math.h>
#include <string.h>

namespace tyre {

enum { INSIDE, MIDDLE, OUTSIDE, STRIPS };
const int kParts = 24;                     // of the tread around the wheel
const float kTread = 8.0f;                 // mm of rubber that wear

inline float clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
// How much of the way to where it is going something is after so many time constants: 1 - e^-x, near enough, for any x from 0 up.
inline float gone(float x) { return 1.0f - 1.0f / (1.0f + x * (1.0f + x * (0.5f + x * 0.1666667f))); }
inline float ramp(float v, float a, float b) { v = clamp((v - a) / (b - a), 0.0f, 1.0f); return v * v * (3.0f - 2.0f * v); }

// A compound, by what the game has of it: its grip on a dry road (comfort 1.0 1.1 1.2, sports 1.3 1.4 1.5, racing 1.6 1.7 1.8, F1 2.0 and
// more) and its own wear number, which is above 0.5 only on rain tyres.
struct Compound {
    float best = 80.0f;                    // degrees: the middle of its window
    float half = 14.0f;                    // so far to each side of it nothing is lost
    float cold = 0.08f;                    // lost at 50 degrees below the window
    float hot = 0.10f;                     // lost at 40 above
    float heat = 0.5f;                     // the part of the sliding's heat that goes into the tyre
    float life = 12000.0f;                  // work (newton metres for a newton of load) until it is through
    float start = 35.0f;                   // degrees at the start of a race, 0 = as warm as the air
    bool rain = false;
};

inline Compound compound(float mu, float wear)
{
    Compound c;
    if (wear > 0.5f && mu < 1.75f) {                                    // rain tyres: 0.54 for a damp road, 0.76 for a wet one
        c.rain = true; c.best = wear > 0.65f ? 50.0f : 60.0f; c.half = 16.0f; c.cold = 0.05f; c.hot = 0.16f; c.life = wear > 0.65f ? 4000.0f : 5500.0f;
        c.start = 30.0f;
        return c;
    }
    if (mu < 0.95f) mu = 0.95f;                                         // dirt and snow tyres on a road
    if (mu < 1.25f) {
        const float s = clamp((mu - 1.0f) / 0.2f, 0.0f, 1.0f);          // hard .. soft
        c.best = 70.0f; c.half = 22.0f - 4.0f * s; c.cold = 0.045f + 0.01f * s; c.hot = 0.09f; c.heat = 0.55f; c.life = 24000.0f - 7000.0f * s;
        c.start = 30.0f;
    } else if (mu < 1.57f) {
        const float s = clamp((mu - 1.3f) / 0.2f, 0.0f, 1.0f);
        c.best = 80.0f; c.half = 17.0f - 3.0f * s; c.cold = 0.075f; c.hot = 0.10f + 0.02f * s; c.heat = 0.52f; c.life = 15500.0f - 5000.0f * s;
        c.start = 35.0f;
    } else {
        const float s = clamp((mu - 1.6f) / 0.2f, 0.0f, 1.0f), f1 = clamp((mu - 1.85f) / 0.15f, 0.0f, 1.0f);
        c.best = 96.0f - 3.0f * s + 6.0f * f1; c.half = 14.0f - 1.0f * s; c.cold = 0.13f - 0.02f * s + 0.03f * f1; c.hot = 0.11f + 0.03f * s;
        c.heat = 0.48f - 0.02f * s; c.life = 13000.0f - 5000.0f * s; c.start = 65.0f + 10.0f * f1;      // out of the warmers
    }
    return c;
}

struct In {
    float dt = 1.0f / 60.0f;               // seconds
    float load = 0.0f, usual = 3500.0f;    // newtons: now, and at rest
    float fx = 0.0f, fy = 0.0f;            // the friction force along and across the wheel, newtons; + forward, + to the left
    float slide_x = 0.0f, slide_y = 0.0f;  // how fast the rubber slides over the road, m/s
    float speed = 0.0f, rim = 0.0f;        // of the road under it, of the tread, m/s
    float lean = 0.0f;                     // how far the wheel leans in at the top, radians
    float side = 1.0f;                     // 1 a wheel on the left, -1 on the right
    float radius = 0.32f;                  // m
    float air = 25.0f, road = 32.0f;       // degrees
    float water = 0.0f;                    // on the road, 0 .. 1
    float rubber = 0.0f, marbles = 0.0f;   // on the road here, 0 .. 1 (gt5_tyre_road.h)
    bool tarmac = true;
    float wear = 1.0f;                     // times as fast (GT5_TYRE_WEAR); 0 = never
    float given = -1.0f;                   // what the race itself takes off the tread in this step (0 .. 1), where it wears tyres; below 0: it doesn't
};

struct Wheel {
    float strip[STRIPS], carcass, air;     // degrees
    float bar, bar_best;                   // the pressure, above the air around it; where it works best
    float worn[STRIPS];                    // 0 new .. 1 through
    float grain, blister, marbles;         // 0 .. 1
    float part[kParts];                    // mm of rubber missing there more than elsewhere
    float turn;                            // 0 .. 1 of a turn: which part touches the road
    // what comes out
    float grip, stiff;
    float share[STRIPS];                   // of the load
    float work;                            // done in this step, for a newton of the usual load
    float fill;                            // absolute pressure over absolute temperature: what is in it

    // New tyres, as warm as given.
    void fresh(const Compound& c, float degrees, float outside)
    {
        memset(this, 0, sizeof *this);
        for (float& s : strip) s = degrees;
        carcass = air = degrees;
        bar_best = c.rain ? 1.9f : c.best > 85.0f ? 1.7f : 2.2f;
        // Filled so that it is right once the air inside is nearly as warm as the tread should be.
        fill = (bar_best + 1.013f) / (outside + 0.86f * (c.best - outside) + 273.15f);
        bar = fill * (air + 273.15f) - 1.013f;
        grip = stiff = 1.0f;
        for (float& s : share) s = 1.0f / 3.0f;
    }

    float tread() const { return share[0] * strip[0] + share[1] * strip[1] + share[2] * strip[2]; }
    float wear() const { return (worn[0] + worn[1] + worn[2]) / 3.0f; }
    // The deepest flat spot, mm.
    float flat() const { float m = 0.0f; for (float p : part) if (p > m) m = p; return m; }
    // How much less the wheel stands up on the road where it touches now, mm, at any point of the turn: for the shake.
    float flat_at(float t) const
    {
        t = (t - floorf(t)) * (float)kParts;
        const int i = (int)t % kParts;
        const float f = t - floorf(t);
        return part[i] * (1.0f - f) + part[(i + 1) % kParts] * f;
    }

    // What the warmth of a strip leaves of the grip.
    static float warmth(const Compound& c, float t, float water)
    {
        const float d = t - c.best;
        float lost = 0.0f;
        if (d < -c.half) { const float k = (-d - c.half) / 50.0f; lost = c.cold * k * (k < 1.0f ? 0.4f + 0.6f * k : 1.0f); }
        else if (d > c.half) { const float k = (d - c.half) / 40.0f; lost = c.hot * k * (0.5f + 0.5f * (k < 2.0f ? k : 2.0f)); }
        lost = clamp(lost, 0.0f, 0.30f);
        return 1.0f - lost * (1.0f - 0.8f * clamp(water * 3.0f, 0.0f, 1.0f));      // on a wet road the water decides
    }
    // What the wear leaves of it.
    static float left(float w) { return 1.0f - 0.045f * w * (1.4f - 0.4f * w) - 0.20f * ramp(w, 0.80f, 1.0f); }

    void step(const Compound& c, const In& n)
    {
        const float dt = clamp(n.dt, 0.0f, 0.25f), usual = n.usual > 200.0f ? n.usual : 200.0f;
        const float load = clamp(n.load / usual, 0.0f, 4.0f), v = fabsf(n.speed), wet = clamp(n.water, 0.0f, 1.0f);
        const float dist = v * dt;

        // Which strip carries how much.
        const float over = clamp((bar - bar_best) / bar_best, -0.6f, 0.6f);
        const float push = n.load > 50.0f ? clamp(n.fy / (1.4f * n.load), -1.0f, 1.0f) : 0.0f;
        const float tilt = clamp(2.2f * n.lean + 0.10f * n.side * push, -0.22f, 0.22f);      // + to the inside
        share[INSIDE] = 1.0f / 3.0f + tilt - 0.20f * over;
        share[OUTSIDE] = 1.0f / 3.0f - tilt - 0.20f * over;
        share[MIDDLE] = 1.0f - share[INSIDE] - share[OUTSIDE];
        for (float& s : share) if (s < 0.05f) s = 0.05f;
        const float all = share[0] + share[1] + share[2];
        for (float& s : share) s /= all;

        // Sliding: watts for a newton of the usual load. Off the road the ground gives way instead of the rubber.
        const float slide = clamp((fabsf(n.fx * n.slide_x) + fabsf(n.fy * n.slide_y)) / usual, 0.0f, 60.0f) * (n.tarmac ? 1.0f : 0.25f);
        work = slide * dt;
        const float cool = 1.0f + 5.0f * wet;                         // water takes the heat away
        const float to_air = 0.0030f + 0.00026f * v, to_road = (0.010f + 0.030f * wet) * load * clamp(v / 5.0f, 0.15f, 1.0f), to_carcass = 0.030f;
        // Each strip goes to where in and out are even, however long the step is.
        float into = 0.0f;
        for (int i = 0; i < STRIPS; i++) {
            const float in = c.heat * slide * share[i] * 3.0f;
            const float out = to_air * cool + to_road * share[i] * 3.0f + to_carcass;
            const float even = (in + to_air * cool * n.air + to_road * share[i] * 3.0f * n.road + to_carcass * carcass) / out;
            strip[i] += (even - strip[i]) * gone(out / 0.32f * dt);
            strip[i] = clamp(strip[i], -20.0f, 260.0f);
            into += to_carcass / 3.0f * (strip[i] - carcass);
        }
        const float soft = clamp(1.4f - 0.005f * carcass, 0.6f, 1.4f);              // warm rubber flexes with less loss
        const float flex = 0.0125f * load * v * soft * (1.0f - 0.8f * over);
        const float from_side = 0.0012f + 0.00008f * v;                             // the side walls
        carcass += clamp((into + flex - from_side * (1.0f + wet) * (carcass - n.air)) / 1.5f * dt, -20.0f, 20.0f);
        carcass = clamp(carcass, -20.0f, 220.0f);
        air += (0.92f * carcass + 0.08f * n.air - air) * gone(dt / 45.0f);
        bar = fill * (air + 273.15f) - 1.013f;

        // Wear, graining, blisters.
        const float warm = c.best + c.half, most = c.best + 48.0f;
        for (int i = 0; i < STRIPS; i++) {
            const float t = 0.5f * (strip[i] + carcass), w = work * share[i] * 3.0f;
            const float faster = 1.0f + 1.5f * clamp((t - warm) / 30.0f, 0.0f, 2.0f) + 0.6f * grain + 0.8f * blister;
            const float off = n.given >= 0.0f ? n.given * share[i] * 3.0f : w / c.life * (1.0f - 0.7f * wet);
            worn[i] = clamp(worn[i] + off * faster * n.wear, 0.0f, 1.0f);
        }
        const float tr = tread(), chill = clamp((c.best - c.half - 12.0f - 0.5f * (tr + carcass)) / 30.0f, 0.0f, 1.0f);
        if (n.wear > 0.0f) {
            grain += chill * work * (1.0f - wet) * (slide > 3.0f ? 0.0035f : 0.0f) * (1.0f - grain) * (c.best > 85.0f ? 1.5f : c.best < 75.0f ? 0.4f : 1.0f);
            blister += clamp((carcass - most) / 25.0f, 0.0f, 1.0f) * dt / 40.0f * (1.0f - blister);
        }
        if (chill <= 0.0f) grain -= grain * clamp(work * 0.006f, 0.0f, 1.0f);

        // Marbles.
        if (n.marbles > marbles) marbles += (n.marbles - marbles) * gone(dist / 25.0f);
        marbles -= marbles * gone(dist / (tr > c.best - c.half ? 70.0f : 130.0f));

        // The turning, and rubber lost by standing while the road moves on.
        turn += n.rim * dt / (6.2831853f * clamp(n.radius, 0.15f, 0.6f));
        turn -= floorf(turn);
        const bool stands = n.tarmac && v > 1.5f && fabsf(n.rim) < 0.06f * v && load > 0.05f;
        if (stands && n.wear > 0.0f) {
            const float mm = 0.030f * sqrtf(12000.0f / c.life) * work * (1.0f - 0.85f * wet);
            const int at = (int)(turn * (float)kParts) % kParts;
            for (int k = -1; k <= 1; k++) {
                float& p = part[(at + k + kParts) % kParts];
                p = clamp(p + mm * (k ? 0.45f : 1.0f), 0.0f, 4.0f);
            }
        } else if (work > 0.0f) {                                     // the rest of the tread wears down to it, slowly
            const float keep = 1.0f - clamp(work / c.life * kTread * 0.7f * n.wear, 0.0f, 0.5f);
            for (float& p : part) p = p > 0.004f ? p * keep : 0.0f;
        }

        // What is left of the grip.
        float g = 0.0f;
        for (int i = 0; i < STRIPS; i++) g += share[i] * warmth(c, 0.5f * (strip[i] + carcass), wet) * left(worn[i]);
        const float f = flat();
        g *= 1.0f - 0.10f * over * over - 0.010f * clamp(fabsf(tilt) / 0.22f, 0.0f, 1.0f);
        g *= (1.0f - 0.05f * grain) * (1.0f - 0.07f * blister) * (1.0f - 0.045f * marbles) * (1.0f - 0.03f * clamp(f / 1.5f, 0.0f, 1.0f));
        // The road: a clean one 1 % less, one with a lot of rubber 1.5 % more. In the rain that rubber is slippery.
        g *= 1.0f + clamp(-0.010f + 0.025f * n.rubber, -0.01f, 0.015f) * (1.0f - clamp(3.0f * wet, 0.0f, 1.0f)) - 0.03f * n.rubber * clamp(3.0f * wet, 0.0f, 1.0f);
        grip = n.tarmac ? clamp(g, 0.45f, 1.05f) : 1.0f - 0.5f * (1.0f - clamp(g, 0.45f, 1.0f));
        stiff = clamp((1.0f + 0.25f * over) * (1.0f - 0.0013f * (0.5f * (tr + carcass) - c.best)) * (1.0f + 0.06f * wear()), 0.80f, 1.15f);
    }

    // On the scale of the game's own tyre gauge: up to 80 cold, 120 just right, 150 too hot.
    float gauge(const Compound& c) const
    {
        return gauge_of(c, 0.5f * (tread() + carcass));
    }
    static float gauge_of(const Compound& c, float degrees)
    {
        const float d = degrees - c.best;
        const float k = d < 0.0f ? 40.0f / (c.half + 26.0f) : 30.0f / (c.half + 16.0f);
        return clamp(120.0f + d * k, 20.0f, 190.0f);
    }
};

}  // namespace tyre
