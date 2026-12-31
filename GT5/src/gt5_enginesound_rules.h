// gt5_enginesound_rules.h -- what an engine should sound like right now: from what kind of engine it is (cylinders, layout,
// aspiration, power, exhaust stage) and what it does (revs, load, throttle, torque) to the numbers gt5_enginesound_dsp.h
// works with. Nothing of the game in here: the test program (wip_v0102\deck1221\engine) uses it as it is.
//
// The aim is a believable car, not a loud one: a small engine on a stock exhaust never bangs, a stock turbo only whispers.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace esnd {

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float lo, float hi, float x)
{
    const float t = clampf((x - lo) / (hi - lo), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}
inline float db(float d) { return powf(10.f, d * 0.05f); }

enum Layout : uint8_t { kUnknownLayout, kInline, kVee, kBoxer, kRotary };
enum Breath : uint8_t { kNatural, kTurbo, kSupercharged };

// The engine as the car's data has it.
struct Kind {
    int cyl = 4;                 // cylinders, or rotors
    Layout layout = kUnknownLayout;
    Breath breath = kNatural;
    float ps = 150.f;            // the car's power
    float redline = 7000.f;
};

// "L4", "V8", "Boxer6", "Rotor2" (also written Rotar2, Roter3), "W16"; "NA", "TURBO", "SuperCharger".
inline Kind read_kind(const char* cylinders, const char* aspiration, float ps, float redline)
{
    Kind k;
    const char* c = cylinders ? cylinders : "";
    const char* d = c;
    while (*d && (*d < '0' || *d > '9')) d++;
    const int n = atoi(d);
    if (!strncmp(c, "Rot", 3)) k.layout = kRotary;
    else if (!strncmp(c, "Box", 3)) k.layout = kBoxer;
    else if (c[0] == 'V' || c[0] == 'W') k.layout = kVee;
    else if (c[0] == 'L' || c[0] == 'I') k.layout = kInline;
    if (n >= 1 && n <= 16) k.cyl = n;
    else k.layout = kUnknownLayout;
    const char* a = aspiration ? aspiration : "";
    if (!strncmp(a, "TURBO", 5) || !strncmp(a, "Turbo", 5)) k.breath = kTurbo;
    else if (!strncmp(a, "Super", 5) || !strncmp(a, "SUPER", 5)) k.breath = kSupercharged;
    if (ps > 5.f && ps < 5000.f) k.ps = ps;
    if (redline > 1500.f && redline < 25000.f) k.redline = redline;
    return k;
}

// What stays the same as long as the car keeps its parts.
struct Tone {
    int fires = 4;               // firings in one cycle (two turns of the crank), 1..16
    float uneven[16] = {};       // each firing's part of the roughness, -1..1
    float rough = 0.08f;         // how much of it is heard at a cruise
    float loose = 0.05f;         // how much one firing differs from the next by chance
    float pipe1 = 110.f, pipe2 = 420.f;   // the exhaust's two resonances, Hz
    float inlet = 300.f;         // the intake's, Hz
    float tuned = 0.f;           // 0 stock .. 1 racing exhaust on a strong engine: crackle, blow-off
    float charge = 0.f;          // 1: a turbo
    float whine = 0.f;           // 1: a supercharger
    float spool = 0.6f;          // seconds to full boost
    float ps = 150.f, redline = 7000.f;
    int stage = 0;
};

// stage: the exhaust fitted (0 stock .. 3 racing). seed: any number of the car's own, so that two cars of a kind differ a little.
inline Tone make_tone(const Kind& k, int stage, bool turbo_kit, uint32_t seed)
{
    Tone t;
    t.stage = stage < 0 ? 0 : stage > 3 ? 3 : stage;
    t.ps = k.ps;
    t.redline = k.redline;
    const float v1 = (float)((seed * 2654435761u) >> 24) / 255.f - 0.5f;   // -0.5..0.5
    const float v2 = (float)((seed * 2246822519u) >> 24) / 255.f - 0.5f;
    int n = k.layout == kRotary ? 2 * k.cyl : k.cyl;
    t.fires = n < 1 ? 1 : n > 16 ? 16 : n;
    static const float kCross[8] = { 1, -1, 1, 1, -1, 1, -1, -1 };          // which bank fires, cross-plane V8
    static const float kFour[4] = { 1.f, -0.3f, 0.2f, -0.9f };
    float pat[16];
    for (int i = 0; i < 16; i++) pat[i] = (i & 1) ? -1.f : 1.f;             // two banks taking turns
    switch (k.layout) {
    case kVee:
        if (t.fires == 8) {
            memcpy(pat, kCross, sizeof kCross);
            t.rough = lerpf(0.30f, 0.10f, smooth(7200.f, 8600.f, k.redline));   // high revs: a flat crank
            t.pipe1 = 88.f;
            t.pipe2 = 330.f;
        } else {
            t.rough = t.fires <= 6 ? 0.13f : t.fires <= 10 ? 0.10f : 0.045f;
            t.pipe1 = t.fires <= 6 ? 105.f : 120.f;
            t.pipe2 = t.fires <= 6 ? 390.f : 470.f;
        }
        break;
    case kBoxer:
        if (t.fires == 4) {                                                  // headers of unequal length
            pat[0] = pat[1] = 1.f;
            pat[2] = pat[3] = -1.f;
            t.rough = 0.30f;
            t.pipe1 = 92.f;
        } else {
            t.rough = t.fires <= 2 ? 0.30f : 0.12f;
        }
        break;
    case kRotary:
        t.rough = 0.10f;
        t.loose = 0.10f;
        t.pipe1 = 135.f;
        t.pipe2 = 560.f;
        break;
    case kInline:
        if (t.fires == 4) memcpy(pat, kFour, sizeof kFour);
        t.rough = t.fires <= 2 ? 0.24f : t.fires == 3 ? 0.10f : t.fires == 4 ? 0.075f : t.fires == 5 ? 0.10f : 0.04f;
        t.pipe1 = t.fires <= 4 ? 122.f : 104.f;
        t.pipe2 = t.fires <= 4 ? 440.f : 380.f;
        break;
    default:
        memcpy(pat, kFour, sizeof kFour);
        t.rough = 0.06f;
        break;
    }
    for (int i = 0; i < 16; i++) t.uneven[i] = 0.f;
    float sum = 0;
    for (int i = 0; i < t.fires; i++) sum += (t.uneven[i] = pat[i] + 0.25f * (((i * 7 + (int)(seed & 15)) % 5) * 0.5f - 1.f));
    for (int i = 0; i < t.fires; i++) t.uneven[i] = t.fires == 1 ? 0.f : t.uneven[i] - sum / (float)t.fires;
    // A freer exhaust is wider and shorter: both resonances go up a little and the unevenness is less muffled.
    t.rough *= 1.f + 0.12f * (float)t.stage;
    t.loose *= 1.f + 0.25f * (float)t.stage;
    t.pipe1 *= 1.f + 0.05f * (float)t.stage + 0.14f * v1;
    t.pipe2 *= 1.f + 0.07f * (float)t.stage + 0.16f * v2;
    t.inlet = clampf(330.f - 0.12f * k.ps, 210.f, 330.f) * (1.f + 0.12f * v2);
    const bool turbo = k.breath == kTurbo || turbo_kit;
    t.charge = turbo ? 1.f : 0.f;
    t.whine = !turbo && k.breath == kSupercharged ? 1.f : 0.f;
    t.spool = clampf(0.30f + k.ps / 1400.f, 0.35f, 1.1f);
    static const float kStage[4] = { 0.f, 0.12f, 0.5f, 1.f };
    t.tuned = kStage[t.stage] * (turbo ? 1.f : 0.6f) * smooth(60.f, 260.f, k.ps);
    return t;
}

// What the engine does in this tick of the game (60 a second).
struct Tick {
    float rpm = 0.f;
    float load = 0.f;            // 0 .. about 1.1: torque over the torque at peak power
    float throttle = 0.f;        // 0..1
    float torque = 0.f;          // -1 (engine braking) .. 1
};

// Where the numbers go: targets for the filters, which walk there smoothly.
struct Side {                    // an engine voice, or an exhaust voice
    float low = 1.f, high = 1.f; // gain under ~180 Hz and over ~1700 Hz
    float body = 0.f;            // extra at the inlet's (engine) resonance
    float edge = 0.f;            // saturation
    float rough = 0.f;           // depth of the unevenness
    float pulse = 0.f;           // firing pulses, as a part of the voice's own level, where the sample has none
    float gain = 1.f;            // takes back what the rest makes louder
};
struct Targets {
    float cycle_hz = 0.f;        // crank cycles (two turns) a second
    int fires = 4;
    Side engine, exhaust;
    float loose = 0.f;
    float bright = 0.f;          // how sharp a pulse is, 0..1
    float crackle_p = 0.f;       // chance that a firing pops
    float crackle = 0.f;         // its level against the full-load exhaust
    uint32_t pop_seq = 0;        // one more: a single bang now (gear change)
    float pop = 0.f;
    float whistle = 0.f, whistle_hz = 4000.f;
    uint32_t blow_seq = 0;       // one more: the blow-off valve opens now
    float blow = 0.f;
    float whine = 0.f, whine_hz = 0.f;
    float to_full = 1.f;         // full-load exhaust level over the level it has now
};

// The least the exhaust is heard with (the game's sqrt(load) scale): the game lets it fall silent without load, so
// lifting off left the engine's sample alone. A real one mutters on.
inline float exhaust_floor(const Tone& t, float rpm)
{
    const float r = rpm / t.redline;
    const float base = 0.15f + 0.03f * (float)t.stage;
    return base * lerpf(1.25f, 1.f, smooth(0.15f, 0.3f, r)) + 0.06f * smooth(0.45f, 0.9f, r);
}

class Rules {
public:
    float boost = 0.f, spin = 0.f, heat = 0.f;

    // dt: seconds since the last tick. exhaust_level: the sqrt(load) the game plays the exhaust with, floor included.
    const Targets& tick(const Tone& t, const Tick& in, float exhaust_level, float dt)
    {
        const float rpm = clampf(in.rpm, 0.f, 25000.f);
        const float r = rpm / t.redline;
        const float load = clampf(in.load, 0.f, 1.1f);
        const float thr = clampf(in.throttle, 0.f, 1.f);
        const float moving = smooth(0.18f, 0.35f, r);
        const float over = clampf(-in.torque, 0.f, 1.f) * 1.4f * moving * (1.f - smooth(0.05f, 0.2f, thr));   // overrun
        const float off = over > 1.f ? 1.f : over;
        const float idle = 1.f - smooth(0.12f, 0.28f, r);
        dt = clampf(dt, 0.f, 0.1f);

        o_.cycle_hz = rpm / 120.f;
        o_.fires = t.fires;

        // Colour. With the throttle open the intake roars and the pulses are steep; shut, both are gone.
        const float shut = (1.f - smooth(0.f, 0.75f, load)) * lerpf(0.35f, 1.f, moving);
        Side& e = o_.engine;
        e.high = db(4.5f * load - 9.f * shut - 3.f * off);
        e.low = db(2.f * load - 1.5f * shut);
        e.body = (t.charge > 0.f ? 0.35f : 0.65f) * load * load;
        e.edge = 0.22f * load * load;
        Side& x = o_.exhaust;
        x.high = db((4.5f + 0.6f * (float)t.stage) * load - 11.f * shut);
        x.low = db(3.f * load - 0.5f * shut + 1.5f * off);
        x.body = 0.f;
        e.gain = db(-1.6f * load - 2.f * off);            // a coasting engine is a quiet one
        x.gain = db(-2.6f * load);
        x.edge = (0.25f + 0.06f * (float)t.stage) * load;

        // Roughness: most at idle and on the overrun, ironed out by the revs.
        const float calm = lerpf(1.f, 0.45f, smooth(0.35f, 0.95f, r));
        const float rough = t.rough * (calm + 0.35f * idle + 0.45f * off);
        e.rough = 0.6f * rough;
        x.rough = rough;
        o_.loose = t.loose * (0.5f * calm + 1.6f * idle + 1.8f * off);

        const float runs = smooth(300.f, 700.f, rpm);              // below that the firings are too far apart to be brought to a level
        x.pulse = runs * lerpf(0.55f, 0.85f, clampf(load, 0.f, 1.f));
        e.pulse = runs * lerpf(0.18f, 0.32f, clampf(load, 0.f, 1.f));
        o_.bright = clampf(0.15f + 0.6f * load + 0.08f * (float)t.stage, 0.f, 1.f);

        // Unburnt fuel for the overrun: gathers while the engine works hard, is gone two seconds after.
        const float work = load * smooth(0.35f, 0.7f, r);
        heat += (work > heat ? (work - heat) * clampf(dt / 0.7f, 0.f, 1.f) : -heat * clampf(dt / 1.1f, 0.f, 1.f));
        o_.crackle_p = t.tuned * off * smooth(0.40f, 0.6f, r) * smooth(0.12f, 0.6f, heat) * (t.charge > 0.f ? 0.24f : 0.16f);
        o_.crackle = t.tuned * (t.charge > 0.f ? 0.9f : 0.6f);
        o_.to_full = clampf(0.85f / clampf(exhaust_level, 0.12f, 2.f), 0.8f, 5.f);

        // The ignition cut of a gear change at full throttle.
        since_cut_ += dt;
        if (load > 0.55f) worked_ = 0.09f;
        else worked_ -= dt;
        if (worked_ > 0.f && load < 0.2f && r > 0.6f && since_cut_ > 0.35f && t.tuned > 0.05f) {
            o_.pop_seq++;
            o_.pop = 0.8f * t.tuned * smooth(0.6f, 0.85f, r);
            since_cut_ = 0.f;
            worked_ = 0.f;
        }

        // The turbo: pressure follows the load after the wheel has come up to speed, and the wheel runs on.
        const float want = t.charge * clampf(load, 0.f, 1.f) * smooth(0.22f, 0.52f, r);
        boost += (want - boost) * clampf(dt / (want > boost ? t.spool : 0.16f), 0.f, 1.f);
        spin += (want - spin) * clampf(dt / (want > spin ? t.spool : 0.8f), 0.f, 1.f);
        const float bold = 0.035f + 0.075f * t.tuned;
        o_.whistle = bold * boost * boost;
        o_.whistle_hz = 3000.f + 6200.f * sqrtf(clampf(spin, 0.f, 1.f));
        open_ = thr > 0.5f ? 0.2f : open_ - dt;
        since_blow_ += dt;
        if (open_ > 0.f && thr < 0.2f && boost > 0.3f && since_blow_ > 0.4f) {
            o_.blow_seq++;
            o_.blow = boost * (0.09f + 0.36f * t.tuned);
            since_blow_ = 0.f;
            open_ = 0.f;
        }
        o_.whine = t.whine * 0.06f * load * smooth(0.2f, 0.7f, r);
        o_.whine_hz = rpm / 60.f * 11.f;
        return o_;
    }
    const Targets& now() const { return o_; }

private:
    Targets o_;
    float worked_ = 0.f, since_cut_ = 1.f, open_ = 0.f, since_blow_ = 1.f;
};

}  // namespace esnd
