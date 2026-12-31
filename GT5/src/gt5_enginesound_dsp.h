// gt5_enginesound_dsp.h -- the filters and small generators that work on an engine's voices in the sound mixer, 256 samples
// at 48 kHz at a time. gt5_enginesound_rules.h says what they should do. Nothing of the game in here: the test program
// (wip_v0102\deck1221\engine) uses it as it is.
//
// CarDsp makes, once per car and block, what all its voices share: the crank's phase, the loudness of each firing, the
// pulses, pops and turbo sounds, all at level 1. VoiceDsp then works on one voice: everything it adds is scaled by the
// voice's own level, so distance, volume and pan stay the game's, and a silent voice stays silent.
// Every number walks to its target in steps of a sample: no clicks at a jump.
#pragma once
#include "gt5_enginesound_rules.h"

#include <emmintrin.h>

#include <initializer_list>

namespace esnd {

constexpr int kBlock = 256;
constexpr float kRate = 48000.f;

struct Rand {
    uint32_t s = 0x9E3779B9u;
    uint32_t next()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    float bi() { return (float)(int32_t)next() * (1.f / 2147483648.f); }           // -1..1
    float uni() { return (float)(next() >> 8) * (1.f / 16777216.f); }               // 0..1
};

// A resonance (state variable filter, stable whatever the frequency does); band() is 1 at its peak.
struct Reson {
    float a1 = 0, a2 = 0, a3 = 0, k = 1, s1 = 0, s2 = 0;
    void set(float hz, float q)
    {
        const float g = tanf(3.14159265f * clampf(hz, 20.f, 18000.f) / kRate);
        k = 1.f / q;
        a1 = 1.f / (1.f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    float band(float x)
    {
        const float v3 = x - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.f * v1 - s1;
        s2 = 2.f * v2 - s2;
        return k * v1;
    }
    void still() { s1 = s2 = 0; }
};

inline float pole(float hz) { return 1.f - expf(-6.2831853f * hz / kRate); }        // one-pole low-pass, step per sample
inline float decay(float seconds) { return expf(-1.f / (seconds * kRate)); }

inline float wrap(float a) { return a > 3.14159265f ? a - 6.2831853f : a < -3.14159265f ? a + 6.2831853f : a; }

struct Glide {                   // a number on its way: one straight line per block
    float at = 0.f, step = 0.f;
    void to(float target, float share) { step = (target - at) * share * (1.f / kBlock); }
    void snap(float v) { at = v; step = 0.f; }
    float next() { return at += step; }
};

enum { kNeedEngine = 1, kNeedExhaust = 2 };

class CarDsp {
public:
    // Shared by the car's voices for this block.
    alignas(16) float uneven[kBlock];        // -1..1 times a firing's own difference; a voice takes 1 + rough * this
    alignas(16) float c1[kBlock], s1[kBlock];   // the firing frequency, for measuring what a sample has of it
    alignas(16) float pulses[kBlock];        // firing pulses, level 1 (rms)
    alignas(16) float bangs[kBlock];         // pops: 1 = the peak of a full-load exhaust
    alignas(16) float airs[kBlock];          // turbo, blow-off, supercharger: against the engine voice's level
    Targets t;
    bool has_bangs = false, has_airs = false;
    bool want_pulses = true;                 // set by a voice whose sample lacks its firing order; one block late
    // From the loudest voice of the last block: the sample's firing against our own (radians), and how sure that is.
    float lead_phase = 0.f, lead_weight = 0.f, lead_level = 0.f;

    void start(uint32_t seed)
    {
        rnd_.s = seed * 2654435761u | 1u;
        phase_ = rnd_.uni();
        tone_ph_ = 0.f;
        trim_ = ip_ = qp_ = 0.f;
        lead_weight = lead_level = 0.f;
        cur_ = nxt_ = 0.f;
        hz_.snap(0.f);
        level_ = 0.05f;
        p1_ = p2_ = q1_ = 0.f;
        r1_.still();
        r2_.still();
        band_.still();
        air_.still();
        seen_pop_ = seen_blow_ = 0;
        first_ = true;
        k_ = 0;
        pop_env_ = thump_ = blow_env_ = 0.f;
        whistle_.snap(0.f);
        whine_.snap(0.f);
    }

    void block(const Tone& tone, const Targets& want, unsigned need)
    {
        t = want;
        if (first_) {
            hz_.snap(t.cycle_hz);
            seen_pop_ = t.pop_seq;
            seen_blow_ = t.blow_seq;
            first_ = false;
        }
        // The crank. A loud enough firing order in the sample pulls it into step, so pulses and sample add up.
        const float turns = lead_weight > 0.f ? wrap(lead_phase - atan2f(-qp_, ip_)) * (1.f / 6.2831853f) : 0.f;
        const float pull = clampf(turns, -0.25f, 0.25f) * lead_weight * 0.02f / (float)(t.fires > 0 ? t.fires : 1);
        trim_ = clampf(trim_ * 0.999f + turns * lead_weight * 0.0002f, -0.03f, 0.03f);   // the sample's own idea of its revs
        lead_weight = lead_level = 0.f;
        hz_.to(t.cycle_hz * (1.f + trim_), 0.35f);
        const int n = t.fires < 1 ? 1 : t.fires > 16 ? 16 : t.fires;
        const float nf = (float)n;
        const float bright = clampf(t.bright, 0.f, 1.f);
        const float d1 = decay(lerpf(0.0024f, 0.0011f, bright)), d2 = decay(lerpf(0.00075f, 0.00012f, bright));
        r1_.set(tone.pipe1, 2.6f);
        r2_.set(tone.pipe2, 3.2f);
        const bool exhaust = (need & kNeedExhaust) != 0, any = need != 0 && want_pulses;
        want_pulses = false;
        if (!any && need) memset(pulses, 0, sizeof pulses);
        has_bangs = false;
        double ph = phase_;
        const float pop_p = exhaust ? t.crackle_p : 0.f;
        if (exhaust && t.pop_seq != seen_pop_) bang(t.pop * (1.f + 0.2f * rnd_.bi()));
        seen_pop_ = t.pop_seq;

        float energy = 0.f;
        for (int i = 0; i < kBlock; i++) {
            const float hz = hz_.next();
            const float step = hz * (1.f / kRate) + pull * (1.f / kBlock);
            ph += step;
            if (ph >= 1.0) ph -= 1.0;
            else if (ph < 0.0) ph += 1.0;
            const float f = (float)ph * nf;
            int k = (int)f;
            if (k >= n) k = n - 1;
            const float frac = f - (float)k;
            float hit = 0.f;
            if (k != k_) {                                   // the next cylinder fires, `frac` of a firing ago
                const bool forward = k == (k_ + 1) % n;
                k_ = k;
                if (forward) {
                    cur_ = nxt_;
                    nxt_ = tone.uneven[(k + 1) % n] + t.loose * 4.f * rnd_.bi();
                    hit = 1.f + 0.8f * tone.rough * tone.uneven[k] + 0.6f * t.loose * rnd_.bi();
                    if (pop_p > 0.f && rnd_.uni() < pop_p) bang(t.crackle * (0.35f + 0.65f * rnd_.uni() * rnd_.uni()));
                }
            }
            const float w = frac * frac * (3.f - 2.f * frac);
            uneven[i] = cur_ + (nxt_ - cur_) * w;
            if (!any) continue;
            // The hit lies between two samples: shared between them, or high revs would jitter.
            const float late = hit != 0.f && step > 0.f ? clampf(frac / (step * nf), 0.f, 1.f) : 0.f;
            const float x = hit * late + q1_;
            q1_ = hit * (1.f - late);
            p1_ = p1_ * d1 + x;
            p2_ = p2_ * d2 + x;
            const float p = p1_ - p2_;
            const float y = 0.55f * p + 1.3f * r1_.band(p) + 0.8f * r2_.band(p);
            dc_ += (y - dc_) * 0.004f;
            const float z = y - dc_;
            pulses[i] = z;
            energy += z * z;
        }
        phase_ = (float)ph;
        tones(nf);
        if (any) {                                           // to level 1
            const float rms = sqrtf(energy * (1.f / kBlock)) + 1e-6f;
            const float g0 = 1.f / level_;
            level_ += (rms - level_) * (rms > level_ ? 0.3f : 0.06f);
            if (level_ < 1e-4f) level_ = 1e-4f;
            const float g1 = 1.f / level_, dg = (g1 - g0) * (1.f / kBlock);
            float g = g0;
            float ip = 0.f, qp = 0.f;
            for (int i = 0; i < kBlock; i++) {
                const float z = pulses[i] *= (g += dg);
                ip += z * c1[i];
                qp += z * s1[i];
            }
            ip_ += (ip - ip_) * 0.065f;
            qp_ += (qp - qp_) * 0.065f;
        }
        if (exhaust && (pop_env_ > 1e-4f || thump_ > 1e-4f)) make_bangs();
        has_airs = false;
        if (need & kNeedEngine) make_airs();
    }

private:
    void bang(float level)
    {
        if (level <= 0.f) return;
        if (level > pop_env_) pop_env_ = level;
        if (0.8f * level > thump_) thump_ = 0.8f * level;
        pop_fall_ = decay(0.0022f + 0.0045f * rnd_.uni());
        band_.set(700.f + 1500.f * rnd_.uni(), 0.8f);
    }
    void make_bangs()
    {
        has_bangs = true;
        const float slow = decay(0.011f);
        for (int i = 0; i < kBlock; i++) {
            pop_in_ += (pop_env_ - pop_in_) * 0.12f;         // a third of a millisecond to come up
            thump_in_ += (thump_ - thump_in_) * 0.03f;
            thump_ph_ += 95.f / kRate;
            if (thump_ph_ >= 1.f) thump_ph_ -= 1.f;
            const float tri = 4.f * fabsf(thump_ph_ - 0.5f) - 1.f;
            const float noise = band_.band(rnd_.bi() * 2.4f);
            bangs[i] = pop_in_ * noise + thump_in_ * tri * (1.5f - 0.5f * tri * tri) * 0.7f;
            pop_env_ *= pop_fall_;
            thump_ *= slow;
        }
        if (pop_env_ < 1e-4f) pop_env_ = 0.f;
        if (thump_ < 1e-4f) thump_ = 0.f;
    }
    void make_airs()
    {
        if (t.blow_seq != seen_blow_) {
            blow_env_ = t.blow;
            blow_hz_ = 3400.f;
        }
        seen_blow_ = t.blow_seq;
        whistle_.to(t.whistle, 0.35f);
        whine_.to(t.whine, 0.35f);
        if (blow_env_ < 1e-4f && blow_in_ < 1e-4f && whistle_.at < 1e-4f && t.whistle < 1e-4f && whine_.at < 1e-4f && t.whine < 1e-4f) {
            blow_env_ = blow_in_ = 0.f;
            return;
        }
        has_airs = true;
        const float fall = decay(0.085f);
        air_.set(blow_hz_, 0.9f);
        blow_hz_ += (1300.f - blow_hz_) * 0.05f;
        const float w0 = whistle_hz_, w1 = whistle_hz_ + (t.whistle_hz - whistle_hz_) * 0.2f;
        whistle_hz_ = w1;
        const float wh = clampf(t.whine_hz, 20.f, 9000.f) / kRate;
        for (int i = 0; i < kBlock; i++) {
            const float nz = rnd_.bi();
            wob_ += (nz - wob_) * 0.0016f;                   // the wheel's tone is not a clean one
            const float f = (w0 + (w1 - w0) * ((float)i * (1.f / kBlock))) * (1.f + 0.5f * wob_) / kRate;
            wp_ += f;
            if (wp_ >= 1.f) wp_ -= 1.f;
            hp_ += wh;
            if (hp_ >= 1.f) hp_ -= 1.f;
            blow_in_ += (blow_env_ - blow_in_) * 0.02f;      // a millisecond to come up
            blow_env_ *= fall;
            const float hiss = air_.band(nz);
            airs[i] = whistle_.next() * (1.25f * sine(wp_) + 0.5f * nz * wp_) + whine_.next() * (sine(hp_) + 0.4f * sine2(hp_))
                    + blow_in_ * 3.2f * hiss;
        }
    }
    static float sine(float turns)                          // a parabola pair, 0.1 % off
    {
        const float x = turns < 0.5f ? 4.f * turns - 1.f : 3.f - 4.f * turns;          // triangle -1..1
        const float x2 = x * x;
        return x * (1.5706268f - x2 * (0.6432292f - x2 * 0.0727102f));
    }
    static float sine2(float turns)
    {
        float t2 = 2.f * turns;
        if (t2 >= 1.f) t2 -= 1.f;
        return sine(t2);
    }
    void tones(float nf)
    {
        // For measuring, the phase at the block's start and one step for the whole block are enough.
        const float a0 = 6.2831853f * tone_ph_, st = 6.2831853f * hz_.at * nf / kRate;
        alignas(16) float c4[4], s4[4];
        for (int i = 0; i < 4; i++) {
            c4[i] = cosf(a0 + st * (float)i);
            s4[i] = sinf(a0 + st * (float)i);
        }
        __m128 c = _mm_load_ps(c4), s = _mm_load_ps(s4);
        const __m128 cs = _mm_set1_ps(cosf(4.f * st)), ss = _mm_set1_ps(sinf(4.f * st));
        for (int i = 0; i < kBlock; i += 4) {
            _mm_store_ps(c1 + i, c);
            _mm_store_ps(s1 + i, s);
            const __m128 cn = _mm_sub_ps(_mm_mul_ps(c, cs), _mm_mul_ps(s, ss));
            s = _mm_add_ps(_mm_mul_ps(s, cs), _mm_mul_ps(c, ss));
            c = cn;
        }
        float p = phase_ * nf;                               // the next block starts here
        tone_ph_ = p - floorf(p);
    }

    Rand rnd_;
    Glide hz_, whistle_, whine_;
    float phase_ = 0.f, tone_ph_ = 0.f, cur_ = 0.f, nxt_ = 0.f;
    float trim_ = 0.f, ip_ = 0.f, qp_ = 0.f;                // sample against revs; the pulses' own firing order
    int k_ = 0;
    bool first_ = true;
    float p1_ = 0, p2_ = 0, q1_ = 0, dc_ = 0, level_ = 0.05f;
    Reson r1_, r2_, band_, air_;
    float pop_env_ = 0, pop_in_ = 0, pop_fall_ = 0.99f, thump_ = 0, thump_in_ = 0, thump_ph_ = 0;
    float blow_env_ = 0, blow_in_ = 0, blow_hz_ = 3000.f, whistle_hz_ = 3000.f, wob_ = 0, wp_ = 0, hp_ = 0;
    uint32_t seen_pop_ = 0, seen_blow_ = 0;
};

enum Detail { kColourOnly, kAll };

class VoiceDsp {
public:
    float level = 0.f;           // rms of what came in, smoothed
    float share = 0.f;           // how much of the sample is its firing order and the next harmonic, 0..1

    void start()
    {
        *this = VoiceDsp();
    }

    // x: the voice's 256 samples, any scale. wet: 1 on, 0 on its way out.
    void run(float* x, CarDsp& car, bool exhaust, Detail detail, float wet, const Tone& tone)
    {
        const Side& s = exhaust ? car.t.exhaust : car.t.engine;
        float e = 0.f, i1 = 0.f, q1 = 0.f, i2 = 0.f, q2 = 0.f;
        measure(x, car, e, i1, q1, i2, q2);
        const float rms = sqrtf(e * (1.f / kBlock));
        const bool fresh = !on_;
        const float before = level;
        if (fresh) level = rms;
        else level += (rms - level) * (rms > level ? 0.3f : rms < 0.3f * level ? 0.5f : 0.1f);   // a voice that ends takes ours along
        if (!(level < 1e9f)) {                              // not a number, or no sound at all: hands off
            start();
            return;
        }
        // The firing order, over some 80 ms.
        const float k = fresh ? 1.f : 0.065f;
        i1_ += (i1 * (2.f / kBlock) - i1_) * k;
        q1_ += (q1 * (2.f / kBlock) - q1_) * k;
        const float now = (i1 * i1 + q1 * q1 + i2 * i2 + q2 * q2) * (2.f / (kBlock * (float)kBlock));   // power, in step or not
        power_ += (now - power_) * k;
        share = level > 1e-9f ? clampf(sqrtf(power_) / level, 0.f, 1.f) : 0.f;
        const float sure = level > 1e-9f ? sqrtf(0.5f * (i1_ * i1_ + q1_ * q1_)) / level : 0.f;
        if (detail == kAll && sure > 0.12f && sure * level > car.lead_level) {
            car.lead_level = sure * level;
            car.lead_phase = atan2f(-q1_, i1_);
            car.lead_weight = smooth(0.12f, 0.35f, sure);
        }
        const float lack = 1.f - smooth(0.22f, 0.62f, share);

        const float glide = fresh ? 1.f : 0.35f;
        low_.to(s.low - 1.f, glide);
        high_.to(s.high - 1.f, glide);
        body_.to(s.body, glide);
        edge_.to(detail == kAll ? s.edge : 0.f, glide);
        rough_.to(s.rough, glide);
        gain_.to(s.gain, glide);
        pulse_.to(detail == kAll ? s.pulse * lack : 0.f, fresh ? 1.f : 0.12f);
        if (detail == kAll && (s.pulse * lack > 1e-3f || pulse_.at > 1e-3f)) car.want_pulses = true;
        bang_.to(exhaust && detail == kAll ? car.t.to_full : 0.f, glide);
        if (fresh) {
            low_.snap(s.low - 1.f);
            high_.snap(s.high - 1.f);
            body_.snap(s.body);
            edge_.snap(detail == kAll ? s.edge : 0.f);
            rough_.snap(s.rough);
            gain_.snap(s.gain);
            pulse_.snap(0.f);
            bang_.snap(exhaust && detail == kAll ? car.t.to_full : 0.f);
        }
        wet_.to(wet, 1.f);
        lev_.at = before;
        lev_.to(level, 1.f);
        on_ = true;

        const float bend = level > 1e-9f ? 0.45f / level : 0.f;
        if (fresh || bend < bend_.at) bend_.snap(bend);       // louder than a moment ago: at once, or what comes back after a pause cracks
        bend_.to(bend, 1.f);
        if (fresh) back_.snap(2.2f * level);
        back_.to(2.2f * level, 1.f);
        const bool shaped = edge_.at > 1e-3f || edge_.step > 0.f;
        const bool bodied = !exhaust && detail == kAll && (body_.at > 1e-3f || body_.step > 0.f);
        const bool banged = exhaust && detail == kAll && car.has_bangs;
        const bool aired = !exhaust && detail == kAll && car.has_airs;
        if (bodied) inlet_.set(tone.inlet, 1.1f);
        alignas(16) float y[kBlock];
        if (bodied) shaped ? filter<true, true>(x, y) : filter<true, false>(x, y);
        else shaped ? filter<false, true>(x, y) : filter<false, false>(x, y);

        // The rest has no memory: four samples at a time.
        const __m128 one = _mm_set1_ps(1.f), four = _mm_set_ps(4.f, 3.f, 2.f, 1.f);
        const auto line = [&](Glide& g, __m128& v, __m128& d) {
            v = _mm_add_ps(_mm_set1_ps(g.at), _mm_mul_ps(_mm_set1_ps(g.step), four));
            d = _mm_set1_ps(4.f * g.step);
            g.at += g.step * kBlock;
        };
        const float bang = 3.6f * bang_.at;
        __m128 ro, dro, ga, dga, lv, dlv, pu, dpu, we, dwe;
        line(rough_, ro, dro);
        line(gain_, ga, dga);
        line(lev_, lv, dlv);
        line(pulse_, pu, dpu);
        line(wet_, we, dwe);
        bang_.at += bang_.step * kBlock;
        for (int i = 0; i < kBlock; i += 4) {
            const __m128 in = _mm_loadu_ps(x + i);
            __m128 v = _mm_mul_ps(_mm_load_ps(y + i), _mm_add_ps(one, _mm_mul_ps(ro, _mm_load_ps(car.uneven + i))));
            __m128 own = detail == kAll ? _mm_mul_ps(pu, _mm_load_ps(car.pulses + i)) : _mm_setzero_ps();
            if (aired) own = _mm_add_ps(own, _mm_load_ps(car.airs + i));
            v = _mm_mul_ps(_mm_add_ps(v, _mm_mul_ps(lv, own)), ga);
            if (banged) v = _mm_add_ps(v, _mm_mul_ps(_mm_mul_ps(lv, _mm_set1_ps(bang)), _mm_load_ps(car.bangs + i)));
            _mm_storeu_ps(x + i, _mm_add_ps(in, _mm_mul_ps(we, _mm_sub_ps(v, in))));
            ro = _mm_add_ps(ro, dro);
            ga = _mm_add_ps(ga, dga);
            lv = _mm_add_ps(lv, dlv);
            pu = _mm_add_ps(pu, dpu);
            we = _mm_add_ps(we, dwe);
        }
    }
    bool dry() const { return !on_ || (wet_.at < 1e-4f && wet_.step <= 0.f); }

private:
    // The filters: shelves, the inlet's resonance, the saturation.
    template <bool kBody, bool kEdge> void filter(const float* x, float* out)
    {
        constexpr float kLow = 0.0232845f;                  // pole(180)
        constexpr float kHigh = 0.1995090f;                 // pole(1700)
        constexpr float kSoft = 0.5440619f;                 // pole(6000): what is bent stays under half the rate
        float lo = lo_, hi = hi_, sf = sf_, dc = dc_, gl = low_.at, gh = high_.at, bo = body_.at, ed = edge_.at, be = bend_.at, ba = back_.at;
        Reson in_ = inlet_;
        for (int i = 0; i < kBlock; i++) {
            const float in = x[i];
            lo += (in - lo) * kLow;
            hi += (in - hi) * kHigh;
            gl += low_.step;
            gh += high_.step;
            float y = in + gl * lo + gh * (in - hi);
            if (kBody) y += (bo += body_.step) * in_.band(in);
            if (kEdge) {
                ed += edge_.step;
                be += bend_.step;
                sf += (y - sf) * kSoft;
                const float u = sf * be, au = fabsf(u);
                const float b = u * (au + 0.55f * u) / (1.f + au);     // rounded off, one side more than the other
                dc += (b - dc) * 0.0026f;
                y += ed * ((b - dc) * (ba += back_.step) - 0.6f * sf);
            }
            out[i] = y;
        }
        lo_ = lo;
        hi_ = hi;
        inlet_ = in_;
        if (kEdge) {
            sf_ = sf;
            dc_ = dc;
        }
        for (Glide* g : { &low_, &high_, &body_, &edge_, &bend_, &back_ }) g->at += g->step * kBlock;
    }
    static float sum4(__m128 v)
    {
        v = _mm_add_ps(v, _mm_movehl_ps(v, v));
        return _mm_cvtss_f32(_mm_add_ss(v, _mm_shuffle_ps(v, v, 1)));
    }
    static void measure(const float* x, const CarDsp& car, float& e, float& i1, float& q1, float& i2, float& q2)
    {
        __m128 E = _mm_setzero_ps(), A = E, B = E, C = E, D = E;
        const __m128 one = _mm_set1_ps(1.f);
        for (int i = 0; i < kBlock; i += 4) {
            const __m128 v = _mm_loadu_ps(x + i), c = _mm_load_ps(car.c1 + i), s = _mm_load_ps(car.s1 + i);
            const __m128 vc = _mm_mul_ps(v, c), vs = _mm_mul_ps(v, s);
            E = _mm_add_ps(E, _mm_mul_ps(v, v));
            A = _mm_add_ps(A, vc);
            B = _mm_add_ps(B, vs);
            const __m128 cc = _mm_mul_ps(vc, c);                                  // cos 2a = 2 cos a cos a - 1
            C = _mm_add_ps(C, _mm_sub_ps(_mm_add_ps(cc, cc), _mm_mul_ps(v, one)));
            const __m128 sc = _mm_mul_ps(vs, c);
            D = _mm_add_ps(D, _mm_add_ps(sc, sc));
        }
        e = sum4(E);
        i1 = sum4(A);
        q1 = sum4(B);
        i2 = sum4(C);
        q2 = sum4(D);
    }

    bool on_ = false;
    Glide low_, high_, body_, edge_, bend_, back_, rough_, gain_, pulse_, bang_, wet_, lev_;
    Reson inlet_;
    float lo_ = 0, hi_ = 0, sf_ = 0, dc_ = 0, i1_ = 0, q1_ = 0, power_ = 0;
};

}  // namespace esnd
