// gt5_flatsound.h - [tyres] the sound of a flat spot: a dull knock each time it meets the road, so the faster the car, the quicker the rhythm.
// Added to the finished sound on the mixing thread (cellAudio_set_add). No game in here (GT5/linux/test_tyres.cpp).
#pragma once
#include <math.h>

namespace tyre {

struct FlatSound {
    static constexpr float kRate = 48000.0f;
    float turns[4] = {}, loud[4] = {};        // asked for: turns a second, 0 .. 1
    float phase[4] = {}, now[4] = {}, hit[4] = {}, low[4] = {}, wave[4] = {};
    unsigned seed = 1;

    // frames of stereo, added to what is there. on: somebody still says how the wheels turn (not a pause).
    void add(float* out, unsigned frames, bool on)
    {
        for (int w = 0; w < 4; w++) {
            const float want = on && turns[w] > 0.5f ? loud[w] : 0.0f;
            if (want < 0.001f && now[w] < 0.001f && hit[w] < 0.001f) { now[w] = hit[w] = 0.0f; continue; }
            const float left = w & 1 ? 0.55f : 1.0f, right = w & 1 ? 1.0f : 0.55f;
            // A knock lasts some 30 ms, never longer than the turn: at speed the knocks become a hum.
            const float fade = expf(-1.0f / (kRate * fminf(0.012f, 0.4f / fmaxf(turns[w], 1.0f))));
            for (unsigned i = 0; i < frames; i++) {
                now[w] += (want - now[w]) * 0.0004f;
                phase[w] += turns[w] / kRate;
                if (phase[w] >= 1.0f) { phase[w] -= floorf(phase[w]); hit[w] = now[w]; wave[w] = 0.0f; }
                hit[w] *= fade;
                wave[w] += 82.0f / kRate;
                wave[w] -= floorf(wave[w]);
                seed = seed * 1664525u + 1013904223u;
                const float hiss = (float)(int)seed * 4.6566e-10f;
                low[w] += (hiss - low[w]) * 0.06f;
                const float v = hit[w] * (0.13f * sinf(6.2831853f * wave[w]) + 0.16f * low[w]);
                out[2 * i] += v * left;
                out[2 * i + 1] += v * right;
            }
        }
    }
};

}  // namespace tyre
