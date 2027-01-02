// gt5_showcar.cpp - a car on show in the menus comes to life: the right trigger starts its engine and revs it, and its lamps are
// on while it runs (pop-up headlights come up by themselves). At the dealerships, the used car dealer and the car's page in the
// garage. GT5_REVS=1 (off by default; launcher and F1: Sound page).
//
// The engine: nothing of the game plays it. It is made here from the game's own recordings, which every copy has, and played beside
// the game's sound:
//   which car    the newest "car/hq/<model>" the game looked up, its showroom model (gt5_modfiles.cpp's path lookup)
//   its sound    mods\car_sounds.txt (gt5_carstats.cpp writes it with the other car lists): model, engine sound number, rev limit.
//                Where it isn't there (a copy's first start; Linux, which has no reader for those lists) the same is read out of the
//                game's car database, five files of it, with the same load function
//   recordings   carsound/engine/<number>.esgx and carsound/normal0/<number>.esgx, loaded by the game's own load function on a
//                thread of the game's (gt5_modfiles_fetch), one for the whole session, once the car has stood there for a moment.
//                With the GT5 Sound mod installed the game hands over the mod's, as it does in a race. Nothing is written to the disk
//   an .esgx     "ESGX", +12 how many; from +0x24 16 bytes each: the rpm it was recorded at, two more, the volume (u16),
//                the pitch (u32, 4096 = as it is), where it lies: an "SGXD" with one mono PS-ADPCM recording and its loop
//   starting up  carsound/start/<number>.sgd (AC3), what the game plays when a new car is handed over: about a second of the
//                starter, it fires, it settles, it fades out. Decoded by FFmpeg (ps3_ffmpeg_ac3_mono); without FFmpeg, or with
//                GT5_REVS_START=0, the engine is there at once
// An electric car's motor has no idle and no limiter: silent off the trigger, a whine that climbs with it and stays at the top.
// As loud as the game: GT5_VOLUME and GT5_MUTE_BACKGROUND count as they do there (cellAudio.c); GT5_REVS_VOLUME (percent, 0-200, 70)
// is its share of that. The controller's vibration follows the rpm (pad_rev_feel in cellPad.c).
// It goes out through a sound device of its own (RevOut): waveOut on Windows, SDL2 on Linux. Everything before that is the same code.
//
// The lamps: the menus' 3D view takes commands as text ("changeCar ..."), and one of the game's is "setCarLampMode". GT5's own
// menu scripts never use it. The script's execCommandImmidiate hands a command to the view's scene with one function of the game's, which
// copies the text and puts it in a list the scene works through under its own lock; the same function gets "lowbeam" here once
// the engine has caught, and "auto" (as the game has it) when it stops. GT5_REVS_LIGHTS=0: no lamps, high: high beam.
// 1.00 has no execCommandImmidiate: its execCommand goes the same way, with the text in the older C++ library's string (TextKind).
//
// Everything is searched for by name or shape; read in the code of Europe 1.00, 2.11 and 2.17 and Asia 1.00 and 2.01, where the
// searches give (script method, its command function, where a view keeps its scene):
//   Europe 1.00  0003AA98  00034118  0x2B0      Asia 1.00  0003AA9C  0003411C  0x2B0      Asia 2.01  0003E7A4  000344FC  0x21C
//   2.11         000366B0  00030740  0x224      2.17       000366A8  00030738  0x224
// The widgets' places are gt5_menufill.cpp's. Played on North America 2.11 (Corrosion37); linux/test_showcar.cpp runs the command
// functions of the five. GT5_REVS_LOG=1: the menu pages with a 3D view that are not one of the three it looks for.
// Nothing in the game's files, the save or the car changes.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "gt5_find.h"
#include "gt5_showcar.h"
#include "gt5_specdb_rows.h"
#include "ppu_context.h"

extern "C" unsigned char* vm_base;
extern "C" int gt5_setting_is(const char* key, const char* value);
extern "C" int gt5_setting_int(const char* key, int if_unset);
extern "C" int gt5_setting_bool(const char* key, int if_unset);
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp

#if defined(_WIN32) && !defined(GT5_SHOWCAR_SDL)   // (the test builds the SDL2 side on Windows too)
#define REV_WAVEOUT 1
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>
#else
#define REV_WAVEOUT 0
#include <SDL2/SDL.h>
extern "C" void gt5_sdl_init_lock(void);
extern "C" void gt5_sdl_init_unlock(void);
#endif
extern "C" uint64_t ppu_guest_call_ct(uint32_t code, uint32_t toc, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4,
                                      uint64_t a5, uint64_t a6, uint64_t a7);
extern "C" void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*));
extern "C" int64_t sys_ppu_thread_create(ppu_context* ctx);
extern "C" void* sys_heap_malloc(uint32_t heap, uint32_t size);
extern "C" int pad_rev_feel(int part);   // cellPad.c: the grips' level 0..100 (-1: leave them), back: the right trigger, 0..255
extern "C" int ps3_ffmpeg_ac3_mono(const unsigned char* data, size_t size, float* out, size_t cap);   // ffmpeg_runtime.c

namespace {

void nap(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
int64_t now_ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// ---- the engine ----------------------------------------------------------------------------------------------------------
const int kRevRate = 48000;

struct RevLoop { double key, step; float vol; uint32_t from, to; std::vector<float> pcm; };   // step: samples per sample at its rpm

uint32_t rev_u32(const uint8_t* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
uint32_t rev_u16(const uint8_t* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }

// The recordings of an .esgx, by rpm. Empty: not one this understands.
std::vector<RevLoop> rev_loops(const std::vector<uint8_t>& b)
{
    std::vector<RevLoop> out;
    if (b.size() < 0x40 || memcmp(b.data(), "ESGX", 4) != 0) return out;
    const uint32_t n = rev_u32(&b[12]);
    if (n < 1 || n > 64 || 0x24 + 16ull * n > b.size()) return out;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t* e = &b[0x24 + 16 * i];
        const uint64_t at = rev_u32(e + 12);
        RevLoop l;
        l.key = rev_u16(e);
        l.vol = (float)rev_u16(e + 6) / 16000.0f;
        const double pitch = rev_u32(e + 8) / 4096.0;
        if (at + 0x50 > b.size() || memcmp(&b[at], "SGXD", 4) != 0 || memcmp(&b[at + 16], "WAVE", 4) != 0) continue;
        const uint8_t* w = &b[at + 32];                              // the recording's own entry
        const uint64_t data = at + rev_u32(&b[at + 4]);
        const uint32_t rate = rev_u32(w + 12);
        uint64_t size = rev_u32(w + 0x2C);
        if (w[8] != 3 || w[9] != 1 || rate < 4000 || rate > 96000 || data >= b.size() || !(l.key >= 100.0) || !(pitch > 0.05) || !(pitch < 20.0)) continue;
        if (size > b.size() - data) size = b.size() - data;
        l.step = pitch * rate / kRevRate / l.key;                    // times the rpm
        static const float k0[5] = {0.0f, 60 / 64.0f, 115 / 64.0f, 98 / 64.0f, 122 / 64.0f};
        static const float k1[5] = {0.0f, 0.0f, -52 / 64.0f, -55 / 64.0f, -60 / 64.0f};
        float a = 0.0f, c = 0.0f;
        l.pcm.reserve((size_t)(size / 16 * 28));
        for (uint64_t f = 0; f + 16 <= size; f += 16) {
            const uint8_t* p = &b[data + f];
            const int shift = p[0] & 15, k = (p[0] >> 4) > 4 ? 0 : p[0] >> 4;
            for (int j = 4; j < 32; j++) {
                int v = j & 1 ? p[j >> 1] >> 4 : p[j >> 1] & 15;
                if (v > 7) v -= 16;
                float s = (shift < 13 ? (float)(v * (4096 >> shift)) : 0.0f) + a * k0[k] + c * k1[k];
                s = s > 32767.0f ? 32767.0f : s < -32768.0f ? -32768.0f : s;
                l.pcm.push_back(s / 32768.0f);
                c = a;
                a = s;
            }
        }
        l.from = rev_u32(w + 0x24);
        l.to = rev_u32(w + 0x28);
        if (l.to > l.pcm.size()) l.to = (uint32_t)l.pcm.size();
        if (l.from + 64 > l.to) l.from = 0;
        if (l.to < 64) continue;
        if (!out.empty() && l.key <= out.back().key) continue;       // they come in order
        if (l.to - l.from >= 256) {                                  // no click where it starts over
            const float gap = l.pcm[l.from] - l.pcm[l.to - 1];
            for (uint32_t k = 0; k < 64; k++) l.pcm[l.to - 1 - k] += gap * (float)(64 - k) / 65.0f;
        }
        out.push_back(std::move(l));
    }
    return out;
}

struct RevLayer {
    std::vector<RevLoop> loops;
    std::vector<double> at;
    void set(std::vector<RevLoop> l)
    {
        loops = std::move(l);
        at.assign(loops.size(), 0.0);
        for (size_t i = 0; i < loops.size(); i++) at[i] = loops[i].from;
    }
    float loudness() const
    {
        float best = 0.0f;
        for (const RevLoop& l : loops) {
            double sum = 0.0;
            for (uint32_t i = l.from; i < l.to; i++) sum += (double)l.pcm[i] * l.pcm[i];
            const float v = (float)sqrt(sum / (l.to - l.from)) * l.vol;
            if (v > best) best = v;
        }
        return best;
    }
    float next(double rpm)                                           // one sample; neighbours in rpm fade into each other
    {
        float out = 0.0f;
        const size_t n = loops.size();
        for (size_t i = 0; i < n; i++) {
            const RevLoop& l = loops[i];
            const double len = l.to - l.from;
            double p = at[i] + rpm * l.step;
            while (p >= l.to) p -= len;
            at[i] = p;
            float g = 1.0f;
            if (i && rpm < l.key) {
                const double prev = loops[i - 1].key;
                if (rpm <= prev) continue;
                g = sinf(1.5707963f * (float)((rpm - prev) / (l.key - prev)));
            } else if (i + 1 < n && rpm > l.key) {
                const double after = loops[i + 1].key;
                if (rpm >= after) continue;
                g = cosf(1.5707963f * (float)((rpm - l.key) / (after - l.key)));
            }
            const uint32_t j = (uint32_t)p, m = l.to - l.from, o = j - l.from;
            const float f = (float)(p - j);
            const float y0 = l.pcm[l.from + (o + m - 1) % m], y1 = l.pcm[j], y2 = l.pcm[l.from + (o + 1) % m], y3 = l.pcm[l.from + (o + 2) % m];
            out += l.vol * g * (y1 + 0.5f * f * (y2 - y0 + f * (2 * y0 - 5 * y1 + 4 * y2 - y3 + f * (3 * (y1 - y2) + y3 - y0))));
        }
        return out;
    }
};

// What the grips get of an engine, 0..100. A small motor that already turns feels as strong on a tenth of its power, so what goes down
// quickly can't be felt in its level: off the throttle it beats instead, softer and further apart as the rpm fall. On the limiter it
// stops with every cut and is back a little before the engine, as it takes that long to turn. A pad takes a new level only so often: at most 25 a second, in steps; a fall to nothing at once.
struct RevSend {
    static constexpr int kHit = 185;
    int sent = 0;
    uint64_t at = 0, beat = 0, limit = 0;
    bool falls = false;
    int next(double shake, uint64_t ms)
    {
        const int v = shake <= 0.0 ? 0 : shake >= 1.0 ? 100 : (int)(shake * 20.0 + 0.999) * 5;   // 0, 5 .. 100
        if (v != sent && (ms - at >= 40 || (!v && ms - at >= 12))) { sent = v; at = ms; }
        return sent;
    }
    // part: how far the rpm are from a little over idle to the limit. cut: the limiter holds the engine now.
    int engine(double part, float pedal, bool cut, bool stop, uint64_t ms)
    {
        if (stop || !(part > 0.0)) { falls = false; return next(0.0, ms); }
        if (part > 1.0) part = 1.0;
        if (pedal >= 0.06f) {
            falls = false;
            if (cut) { limit = ms; return next(0.0, ms); }
            if (limit && ms - limit < 150 && pedal > 0.5f) {         // it catches: short, so all the motor has (185: 98 percent of it)
                if (sent != kHit && ms - at >= 40) { sent = kHit; at = ms; }
                return sent;
            }
            return next(part * pedal, ms);
        }
        limit = 0;
        if (!falls) { falls = true; beat = ms; }                     // a gap first: what was there has to end
        const uint64_t gap = (uint64_t)(45.0 + 110.0 * (1.0 - part)), on = 40;
        if (ms - beat >= gap + on) beat = ms;
        return next(ms - beat >= gap && part > 0.12 ? part : 0.0, ms);
    }
};

// The game's recording of an engine being started, and what of it matters: when it fires, and how loud it is after that.
struct RevStart {
    std::vector<float> pcm;
    size_t fires = 0, ends = 0;       // samples: the first bang; where it begins to fade out
    float gain = 1.0f;
    static float loud(const std::vector<float>& v, size_t a, size_t b)
    {
        double sum = 0.0;
        if (b > v.size()) b = v.size();
        if (a >= b) return 0.0f;
        for (size_t i = a; i < b; i++) sum += (double)v[i] * v[i];
        return (float)sqrt(sum / (double)(b - a));
    }
    void set(std::vector<float> v)
    {
        const size_t part = kRevRate / 20;                           // 50 ms
        *this = RevStart();
        if (v.size() < (size_t)kRevRate) return;                     // under a second: nothing to use
        size_t n = v.size() / part;
        while (n > 20 && loud(v, (n - 1) * part, n * part) < 0.004f) n--;   // silence at the end
        v.resize(n * part);
        // It fires where a fifth of a second is half as loud again as the starter's first half second.
        std::vector<float> first;
        for (size_t i = 0; i < 10; i++) first.push_back(loud(v, i * part, (i + 1) * part));
        for (size_t i = 1; i < first.size(); i++)
            for (size_t k = i; k && first[k] < first[k - 1]; k--) std::swap(first[k], first[k - 1]);
        fires = 14 * part;
        for (size_t i = 6; i < 40 && i + 4 <= n; i++)
            if (loud(v, i * part, (i + 4) * part) > 1.5f * first[5]) { fires = i * part; break; }
        if (fires > v.size() / 2) fires = v.size() / 2;
        const size_t from = fires + kRevRate, tail = kRevRate * 13 / 10;
        ends = v.size() > tail + fires + part ? v.size() - tail : fires + part;
        const float runs = loud(v, from < ends ? from : fires, ends);
        gain = runs > 0.0f ? 0.15f / runs : 1.0f;
        gain = gain < 0.55f ? 0.55f : gain > 1.6f ? 1.6f : gain;
        pcm = std::move(v);
    }
    void even()                                                      // for a sound that isn't an engine: by its loudest tenth of a second
    {
        float most = 0.0f;
        const size_t part = kRevRate / 10;
        for (size_t i = 0; i + part <= pcm.size(); i += part) { const float l = loud(pcm, i, i + part); if (l > most) most = l; }
        gain = most > 0.0f ? 0.20f / most : 1.0f;
        gain = gain < 0.3f ? 0.3f : gain > 1.6f ? 1.6f : gain;
    }
};

struct RevEngine {
    RevStart first;                   // it is started with this, when there is one
    size_t sat = 0;                   // where in it, 0 = not begun
    bool starts = false;
    float over = 0.0f;                // 0 the recording of the start, 1 the engine itself
    int hand = 0;                     // samples from one to the other; 0 = not yet
    RevLayer block, pipe;             // the engine itself, the exhaust
    bool motor = false;               // an electric car: its motor
    double red = 8000.0, idle = 950.0, rpm = 0.0;
    float gain = 0.0f, pedal = 0.0f, load = 0.0f, tone = 0.0f, fade = 0.0f;
    int cut = 0, born = 0;            // samples the limiter still holds; samples since it was started
    bool on = false;

    bool set(std::vector<RevLoop> e, std::vector<RevLoop> x, double limit)
    {
        *this = RevEngine();
        if (e.empty() && x.empty()) return false;
        red = limit < 2000.0 ? 2000.0 : limit > 20000.0 ? 20000.0 : limit;
        const double first = !x.empty() ? x[0].key : e[0].key;       // some start with one recorded at idle
        idle = first <= 1500.0 ? first : red * 0.12;
        idle = idle < 800.0 ? 800.0 : idle > 1100.0 ? 1100.0 : idle;
        if (idle > red * 0.3) idle = red * 0.3;
        block.set(std::move(e));
        pipe.set(std::move(x));
        const float a = 0.8f * block.loudness(), b = pipe.loudness(), all = sqrtf(a * a + b * b);
        gain = all > 0.001f ? 0.26f / all : 0.0f;
        return gain > 0.0f;
    }
    // As set, for an electric car: only the motor's own recordings.
    bool set_motor(std::vector<RevLoop> e, std::vector<RevLoop> x, double limit)
    {
        const double top = e.empty() ? 0.0 : e.back().key;
        if (!set(e.empty() ? std::move(x) : std::move(e), {}, limit)) return false;
        motor = true;
        if (top > 2000.0 && red > top * 1.15) red = top * 1.15;      // no higher than it was recorded
        idle = 0.0;
        return true;
    }
    void start()
    {
        if (on) return;
        on = true;
        born = 0; cut = 0; rpm = 300.0; load = tone = fade = pedal = 0.0f;
        starts = !first.pcm.empty();
        sat = 0; over = 0.0f; hand = 0;
        if (starts || motor) { rpm = 0.0; fade = 1.0f; born = kRevRate; }
    }

    // An electric car: what it plays as it is switched on, then its motor, which follows the trigger. Held, the motor comes in early.
    void play_motor(float* out, int n, float asked, bool stop)
    {
        const double dt = 1.0 / kRevRate;
        for (int i = 0; i < n; i++) {
            if (!on) { out[i] = 0.0f; continue; }
            float rec = 0.0f;
            if (starts) {
                rec = tanhf(first.pcm[sat++] * first.gain * 1.2f) * 0.8f;
                if (!hand && asked > 0.12f && sat >= (size_t)kRevRate * 8 / 10) hand = kRevRate * 6 / 10;
                if (hand) over += 1.0f / (float)hand;
                rec *= cosf(1.5707963f * (over < 1.0f ? over : 1.0f));
                if (over >= 1.0f || sat >= first.pcm.size()) starts = false;
            }
            const float want = stop || (starts && !hand) ? 0.0f : asked;
            pedal += (want - pedal) * (float)(dt / 0.05);
            const double goal = red * pedal;
            double d = (goal - rpm) / (goal > rpm ? 0.28 : 0.45);
            if (d > red * 1.1) d = red * 1.1;
            rpm += d * dt;
            if (rpm < 1.0 && goal < 1.0) rpm = 0.0;
            const float x = (float)(rpm / red), work = d > 0.0 ? 1.0f : pedal;
            load += (work - load) * (float)(dt / 0.08);
            fade += ((stop ? 0.0f : 1.0f) - fade) * (float)(dt / (stop ? 0.12 : 0.03));
            if (stop && fade < 0.002f) { on = starts = false; rpm = 0.0; out[i] = 0.0f; continue; }
            const float near0 = x < 0.10f ? x / 0.10f : 1.0f;        // it comes out of nothing
            const float s = x > 0.0f ? block.next(rpm) * gain * near0 * near0 * (0.40f + 0.60f * x) * (0.45f + 0.55f * load) : 0.0f;
            tone += (1.0f - expf(-6.2831853f * (2500.0f + 9000.0f * x) / kRevRate)) * (s - tone);
            out[i] = (tanhf(tone * 1.8f) * 0.8f + rec) * fade;
        }
    }

    // n samples, -1..1. asked: the trigger, 0..1. stop: it dies away.
    void play(float* out, int n, float asked, bool stop)
    {
        if (motor) { play_motor(out, n, asked, stop); return; }
        const double dt = 1.0 / kRevRate;
        for (int i = 0; i < n; i++) {
            if (!on) { out[i] = 0.0f; continue; }
            float want = stop ? 0.0f : asked, rec = 0.0f;
            if (starts) {
                rec = first.pcm[sat] * first.gain;
                sat++;
                if (sat < first.fires) {                             // the starter turns
                    fade += ((stop ? 0.0f : 1.0f) - fade) * (float)(dt / 0.05);
                    if (stop && fade < 0.002f) { on = starts = false; rpm = 0.0; out[i] = 0.0f; continue; }
                    out[i] = tanhf(rec * 1.2f) * 0.8f * fade;
                    continue;
                }
                if (sat == first.fires) rpm = idle;
                // With the trigger held the engine takes over right after the bang, else where the recording ends.
                if (!hand && asked > 0.12f && sat >= first.fires + (size_t)kRevRate * 12 / 100) hand = kRevRate * 28 / 100;
                if (!hand && sat >= first.ends) hand = kRevRate * 11 / 10;
                if (!hand) want = 0.0f;
                else over += 1.0f / (float)hand;
                if (over >= 1.0f || sat >= first.pcm.size()) { starts = false; over = 1.0f; }
            }
            if (!stop && born < kRevRate * 16 / 100) want = 1.0f;    // it catches
            born++;
            pedal += (want - pedal) * (float)(dt / 0.022);
            if (rpm >= red) cut = kRevRate * 75 / 1000;
            const bool held = cut > 0;
            if (held) cut--;
            const double x = rpm / red, up = red * 2.1 * (0.55 + 1.1 * x - 0.75 * x * x), down = red * 0.84 * (0.25 + 0.9 * x);
            const double goal = stop ? 0.0 : idle + (red * 1.15 - idle) * (held ? 0.0 : pedal);
            double d = (goal - rpm) * 9.0;                           // where this much pedal holds it
            if (d > up) d = up;
            if (d < -down * (held ? 1.7 : 1.0)) d = -down * (held ? 1.7 : 1.0);
            if (rpm < idle && !stop) d = up;
            rpm += d * dt;
            float work = held ? 0.0f : 0.45f * pedal + 0.55f * (d > 0.0 ? (float)(d / up) : 0.0f) * (pedal > 0.02f ? 1.0f : 0.3f);
            load += (work - load) * (float)(dt / 0.030);
            fade += ((stop ? 0.0f : 1.0f) - fade) * (float)(dt / (stop ? 0.12 : 0.03));
            if (stop && fade < 0.002f) { on = false; rpm = 0.0; out[i] = 0.0f; continue; }
            const float s = (0.8f * block.next(rpm) + pipe.next(rpm)) * gain * (0.42f + 0.58f * load) * (0.55f + 0.45f * (float)(x > 1.0 ? 1.0 : x));
            const float open = 900.0f + 3500.0f * (float)x + 9000.0f * load;   // off the throttle it is duller
            tone += (1.0f - expf(-6.2831853f * open / kRevRate)) * (s - tone);
            out[i] = tanhf(tone * 2.2f) * 0.8f * fade;
            if (starts) out[i] = out[i] * sinf(1.5707963f * over) + tanhf(rec * 1.2f) * 0.8f * fade * cosf(1.5707963f * over);
        }
    }
};

// ---- which car, and its recordings ------------------------------------------------------------------------------------------
struct RevCar { uint32_t sound; double red; std::string label; };
std::atomic<int64_t> s_rev_page{0};                                  // when a page with a car on show was drawn last
std::atomic<int64_t> s_rev_runs{0};                                  // when the engine was last heard running, 0 = it stands
std::mutex s_rev_mu;
char s_rev_model[24];                                                // the showroom model looked up last (s_rev_mu)

typedef std::unordered_map<std::string, RevCar> RevCars;

// The lines of mods/car_sounds.txt: model, engine sound number, rev limit, label; a tab between them.
RevCars rev_cars(const std::string& text)
{
    RevCars out;
    char model[32], label[96];
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        const std::string line = text.substr(at, end - at);
        at = end + 1;
        unsigned sound = 0, red = 0;
        if (!line.empty() && line[0] != '#' && line.size() < 256 && sscanf(line.c_str(), "%31s %u %u %95s", model, &sound, &red, label) == 4)
            out.emplace(model, RevCar{sound, (double)red, label});
    }
    return out;
}

RevCars rev_cars_listed()
{
    std::string text;
    if (FILE* f = fopen("mods/car_sounds.txt", "rb")) {
        char b[4096];
        for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) text.append(b, n);
        fclose(f);
    }
    return rev_cars(text);
}

// The same lines made here from the game's car database, for a copy without that file: a car's label and number (GENERIC_CAR.idi), its
// showroom model (the first word of its VARIATION row: a string of UnistrDB.sdb), its engine's row (by the car's label). As
// gt5_carstats.cpp's write_sounds makes them.
const char* const kRevDb[] = {"GENERIC_CAR.idi", "VARIATION.dbt", "UnistrDB.sdb", "ENGINE.idi", "ENGINE.dbt"};
const int kRevFiles = 5;                                             // as many as one job loads at most

uint32_t rev_be32(const std::vector<uint8_t>& b, uint64_t at) { return at + 4 <= b.size() ? gt5specdb::be32(&b[(size_t)at]) : 0; }
// A string of the database's: its length in two bytes, then the text, with a zero at its end or without.
std::string rev_text(const std::vector<uint8_t>& b, uint64_t at)
{
    if (at + 2 > b.size()) return "";
    const size_t n = (size_t)b[(size_t)at] << 8 | b[(size_t)at + 1];
    if (at + 2 + n > b.size()) return "";
    std::string s((const char*)&b[0] + at + 2, n);
    while (!s.empty() && !s.back()) s.pop_back();
    return s;
}
// A table's labels ("GTID", how many, then a place and a row number each).
std::map<std::string, uint32_t> rev_labels(const std::vector<uint8_t>& b)
{
    std::map<std::string, uint32_t> out;
    const uint64_t n = rev_be32(b, 4), base = 16 + 8 * n;
    if (rev_be32(b, 0) != 0x47544944u || base > b.size()) return out;
    for (uint64_t i = 0; i < n; i++) {
        const std::string label = rev_text(b, base + rev_be32(b, 16 + 8 * i));
        if (!label.empty()) out[label] = rev_be32(b, 20 + 8 * i);
    }
    return out;
}
std::string rev_list(const std::vector<uint8_t> (&f)[kRevFiles])
{
    const auto cars = rev_labels(f[0]), engines = rev_labels(f[3]);
    gt5specdb::Dbt looks, engine;
    if (cars.empty() || engines.empty() || !looks.open(f[1].data(), f[1].size()) || !engine.open(f[4].data(), f[4].size())) return "";
    if (rev_be32(f[2], 0) != 0x47545354u) return "";                 // "GTST"
    const uint32_t names = rev_be32(f[2], 4);
    // the engines' labels are "<table's short name>_<car>_a"
    std::string pre;
    {
        std::map<std::string, size_t> many;
        for (const auto& e : engines) { const size_t u = e.first.find('_'); if (u && u != std::string::npos) many[e.first.substr(0, u)]++; }
        for (const auto& m : many) if (m.second * 20 >= engines.size() * 19) pre = m.first + "_";
    }
    std::vector<std::string> lines;
    std::vector<uint8_t> v, en;
    for (const auto& c : cars) {
        if (!looks.row(c.second, &v) || v.size() < 4) continue;
        const uint32_t n = gt5specdb::be32(v.data());
        const std::string model = n < names ? rev_text(f[2], 16ull + 4ull * names + rev_be32(f[2], 16ull + 4ull * n)) : "";
        bool fine = !model.empty();
        for (char k : model) fine &= (k >= '0' && k <= '9') || (k >= 'a' && k <= 'z') || (k >= 'A' && k <= 'Z') || k == '_';
        if (!fine) continue;
        auto e = pre.empty() ? engines.end() : engines.find(pre + c.first + "_a");
        if (e == engines.end() && !pre.empty()) e = engines.find(pre + c.first);
        if (e == engines.end()) e = engines.find(c.first);
        if (e == engines.end() || !engine.row(e->second, &en) || en.size() < 88) continue;
        lines.push_back(model + "\t" + std::to_string(gt5specdb::be32(en.data())) + "\t" + std::to_string(en[84] * 100u) + "\t" + c.first);
    }
    std::sort(lines.begin(), lines.end());
    std::string out;
    for (const auto& l : lines) out += l + "\n";
    return out;
}

// Files of the game's, loaded by the game on a thread of its own (a thread of ours has no stack the game's code could run on). One
// thread for the whole session, which waits here for a job: a thread's stack and its block of thread storage are never given back, so a
// thread for each car would use them up. One job at a time. Never destroyed, and nobody waits for the thread when the game is closed.
struct RevJob {
    std::string path[kRevFiles];
    std::vector<uint8_t> data[kRevFiles];
    double ms = 0.0;
    std::atomic<int> state{0};                                       // 0 nothing asked for, 1 being loaded, 2 done
    std::mutex mu;
    std::condition_variable more;
};
RevJob& s_job = *new RevJob;
std::atomic<uint32_t> s_toc{0};                                      // the game's, 0 = not found yet

void rev_got(void* to, const unsigned char* p, size_t n) { static_cast<std::vector<uint8_t>*>(to)->assign(p, p + n); }

void rev_job(ppu_context* ctx)
{
    const int64_t t = now_ms();
    for (int i = 0; i < kRevFiles; i++)
        if (!s_job.path[i].empty()) gt5_modfiles_fetch(ctx, s_job.path[i].c_str(), rev_got, &s_job.data[i]);
    s_job.ms = (double)(now_ms() - t);
    s_job.state.store(2, std::memory_order_release);
}

void load_thread(ppu_context* ctx)
{
    for (;;) {
        {
            std::unique_lock<std::mutex> lk(s_job.mu);
            s_job.more.wait(lk, [] { return s_job.state.load() == 1; });
        }
        rev_job(ctx);
    }
}

bool rev_ask(const std::string (&path)[kRevFiles])
{
    static bool there;
    const uint32_t toc = s_toc.load();
    if (!toc || s_job.state.load() == 1) return false;
    if (!there) {
        static uint32_t opd, name, tid;
        if (!opd) {
            const auto get = [](uint32_t n) { return (uint32_t)(uintptr_t)sys_heap_malloc(0, n); };
            const uint32_t o = get(16);
            name = get(16);
            tid = get(16);
            if (!o || !name || !tid) return false;
            const uint32_t w[3] = {__builtin_bswap32(o), __builtin_bswap32(toc), 0};   // its own address stands in for the function
            memcpy(vm_base + o, w, sizeof w);
            memcpy(vm_base + name, "showcar", 8);
            ppu_register_function(o, load_thread);
            opd = o;
        }
        ppu_context c;
        memset(&c, 0, sizeof c);
        c.gpr[2] = toc;
        c.gpr[3] = tid; c.gpr[4] = opd; c.gpr[5] = 0; c.gpr[6] = 1500; c.gpr[7] = 0x40000; c.gpr[8] = 0; c.gpr[9] = name;
        if (sys_ppu_thread_create(&c) != 0) return false;
        there = true;
    }
    {
        std::lock_guard<std::mutex> lk(s_job.mu);
        for (int i = 0; i < kRevFiles; i++) { s_job.path[i] = path[i]; s_job.data[i].clear(); }
        s_job.state.store(1);
    }
    s_job.more.notify_one();
    return true;
}

const RevCar* rev_car(const RevCars& cars, const char* model)
{
    std::string m = model;
    auto it = cars.find(m);
    while (it == cars.end() && m.rfind('_') != std::string::npos) { m.resize(m.rfind('_')); it = cars.find(m); }
    if (it == cars.end() && m.size() > 8) it = cars.find(m.substr(0, 8));
    return it == cars.end() ? nullptr : &it->second;
}

bool rev_electric(const RevCar& car)
{
    static const char* const kElectric[] = {"tesla", "i_miev", "leaf"};
    for (const char* e : kElectric) if (car.label.compare(0, strlen(e), e) == 0) return true;
    return false;
}

// The recording of a start: an "SGXD" whose sound is AC3.
std::vector<float> rev_sgd(const std::vector<uint8_t>& b)
{
    std::vector<float> out;
    if (b.size() < 0x60 || memcmp(b.data(), "SGXD", 4) != 0) return out;
    const uint32_t at = rev_u32(&b[4]);
    if (at < 0x40 || at >= b.size()) return out;
    out.resize(30u * kRevRate);
    const int n = ps3_ffmpeg_ac3_mono(&b[at], b.size() - at, out.data(), out.size());
    out.resize(n > 0 ? (size_t)n : 0);
    return out;
}

// What came of the job into *eng. false: nothing to play for this car.
bool rev_build(const RevCar& car, const char* model, RevEngine* eng)
{
    const bool volts = rev_electric(car);
    static int said;
    std::vector<RevLoop> l[2] = {rev_loops(s_job.data[0]), rev_loops(s_job.data[1])};
    const size_t ne = l[0].size(), nx = l[1].size();
    const bool ok = volts ? eng->set_motor(std::move(l[0]), std::move(l[1]), car.red) : eng->set(std::move(l[0]), std::move(l[1]), car.red);
    if (ok) eng->first.set(rev_sgd(s_job.data[2]));
    if (volts) eng->first.even();
    char how[48] = ", no start";
    if (volts) snprintf(how, sizeof how, ", electric%s", eng->first.pcm.empty() ? ", no start" : "");
    else if (!eng->first.pcm.empty()) snprintf(how, sizeof how, ", fires after %.2f s", (double)eng->first.fires / kRevRate);
    if (said++ < 60)
        fprintf(stderr, "[revs] %s (car/hq/%s): %s, %zu + %zu recordings in %.0f ms, idle %.0f, limit %.0f rpm%s%s\n", car.label.c_str(),
                model, s_job.path[0].c_str(), ne, nx, s_job.ms, eng->idle, eng->red, how, ok ? "" : ": nothing to play");
    return ok;
}

// PS3_MUTE (tests): what goes to the device are zeros and nothing else, as in cellAudio.c.
bool rev_mute()
{
    static const bool mute = getenv("PS3_MUTE") != nullptr;
    return mute;
}

// The game's window has the keyboard (GT5_MUTE_BACKGROUND), asked as cellAudio.c does.
bool rev_front()
{
    static bool front = true;
#if REV_WAVEOUT
    const HWND w = GetForegroundWindow();
    DWORD pid = 0;
    if (w) {                                                         // (none: between two windows)
        GetWindowThreadProcessId(w, &pid);
        front = pid == GetCurrentProcessId();
    }
#else
    if (SDL_WasInit(SDL_INIT_VIDEO)) front = SDL_GetKeyboardFocus() != nullptr;
#endif
    return front;
}

// How loud, from the settings as they are now: the game's own volume goes by its square (cellAudio.c, audio_apply_volume).
float rev_level()
{
    if (rev_mute()) return 0.0f;
    const int v = gt5_setting_int("GT5_VOLUME", 100), r = gt5_setting_int("GT5_REVS_VOLUME", 70);
    if (gt5_setting_bool("GT5_MUTE_BACKGROUND", 0) && !rev_front()) return 0.0f;
    const float g = (float)(v < 0 ? 0 : v > 100 ? 100 : v) / 100.0f;
    return g * g * (float)(r < 0 ? 0 : r > 200 ? 200 : r) / 100.0f;
}

// ---- where the sound goes ----------------------------------------------------------------------------------------------------
const int kPart = kRevRate / 100, kParts = 5;                        // 10 ms each, so at most 50 ms ahead of the device

// One part for the device, 16 bits, the same left and right. loud: what the part before ended with.
void rev_part(const float* mono, float level, float* loud, short* out)
{
    for (int k = 0; k < kPart; k++) {
        *loud += (level - *loud) * 0.004f;                           // no step when the volume moves
        float v = mono[k] * *loud;
        v = v > 1.0f ? 1.0f : v < -1.0f ? -1.0f : v;
        out[2 * k] = out[2 * k + 1] = (short)(v * 32767.0f);
    }
    if (rev_mute()) memset(out, 0, (size_t)kPart * 4);
}

// The default sound device, open only while there is an engine to hear. part(): room for one more part, null = it has enough;
// send(): that part is written; gone(): the device went away (headphones pulled out), close it and open again.
struct RevOut {
#if REV_WAVEOUT
    HWAVEOUT dev = nullptr;
    HANDLE wake = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    std::vector<short> mem = std::vector<short>((size_t)(kPart * 2 * kParts));
    WAVEHDR head[kParts] = {};
    int at = 0;
    bool failed = false;

    bool there() const { return dev != nullptr; }
    bool open()
    {
        WAVEFORMATEX f = {};
        f.wFormatTag = WAVE_FORMAT_PCM;
        f.nChannels = 2;
        f.nSamplesPerSec = kRevRate;
        f.wBitsPerSample = 16;
        f.nBlockAlign = 4;
        f.nAvgBytesPerSec = kRevRate * 4;
        const MMRESULT err = waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)wake, 0, CALLBACK_EVENT);
        if (err != MMSYSERR_NOERROR) {
            said(std::to_string((unsigned)err).c_str());
            dev = nullptr;
            return false;
        }
        failed = false;
        for (int i = 0; i < kParts; i++) {
            head[i] = WAVEHDR{};
            head[i].lpData = (LPSTR)&mem[(size_t)(i * kPart * 2)];
            head[i].dwBufferLength = (DWORD)(kPart * 4);
            waveOutPrepareHeader(dev, &head[i], sizeof(WAVEHDR));
            head[i].dwFlags |= WHDR_DONE;
        }
        return true;
    }
    void close()
    {
        if (!dev) return;
        waveOutReset(dev);
        for (int i = 0; i < kParts; i++) waveOutUnprepareHeader(dev, &head[i], sizeof(WAVEHDR));
        waveOutClose(dev);
        dev = nullptr;
    }
    bool gone() const { return failed; }
    short* part()
    {
        for (at = 0; at < kParts; at++) if (head[at].dwFlags & WHDR_DONE) return (short*)head[at].lpData;
        return nullptr;
    }
    void send()
    {
        head[at].dwFlags &= ~(DWORD)WHDR_DONE;
        if (waveOutWrite(dev, &head[at], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) failed = true;
    }
    void wait() { WaitForSingleObject(wake, 20); }                   // until a part has been played
#else
    SDL_AudioDeviceID dev = 0;
    bool up = false;                                                 // SDL's sound part is started (the game's own sound uses it too)
    short mem[kPart * 2];

    bool there() const { return dev != 0; }
    bool open()
    {
        if (!up) {
            gt5_sdl_init_lock();                                     // the window, the controllers and the game's sound start it too
            up = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0;
            gt5_sdl_init_unlock();
        }
        SDL_AudioSpec want, have;
        memset(&want, 0, sizeof want);
        want.freq = kRevRate;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 512;
        dev = up ? SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0) : 0;   // no changes allowed: SDL converts
        if (!dev) { said(SDL_GetError()); return false; }
        SDL_PauseAudioDevice(dev, 0);
        return true;
    }
    void close()
    {
        if (dev) SDL_CloseAudioDevice(dev);
        dev = 0;
    }
    bool gone() const { return SDL_GetAudioDeviceStatus(dev) == SDL_AUDIO_STOPPED; }   // it never comes back by itself
    short* part() { return SDL_GetQueuedAudioSize(dev) + sizeof mem <= kParts * sizeof mem ? mem : nullptr; }   // SDL queues without end
    void send() { SDL_QueueAudio(dev, mem, sizeof mem); }
    void wait() { nap(5); }
#endif
    static void said(const char* why)
    {
        static int n;
        if (n++ < 20) fprintf(stderr, "[revs] the sound device didn't open (%s)\n", why);
    }
};

void rev_thread()
{
    // The Evolution X's own file is scrambled in the game's data as the game's load function gives it: it borrows the Evolution IX's.
    static const uint32_t kBorrow[][2] = {{58056, 80440}};
    RevCars cars;                                                    // read at the first car on show
    int64_t listed = 0;
    int reads = 0;                                                   // of the car database
    float loud = 0.0f;                                               // what the last part ended with
    auto eng = std::make_unique<RevEngine>();
    char have[24] = "", seen_model[24] = "";
    const RevCar* car = nullptr;
    int64_t since = 0;
    bool ready = false, heard = false, asked_for = false, asked_list = false, borrowed = false;
    RevOut out;
    std::vector<float> mono((size_t)kPart);
    int64_t quiet = 0;
    RevSend grips;
    const auto ask = [&](uint32_t sound) {
        char p[3][64];
        snprintf(p[0], sizeof p[0], "carsound/engine/%05u.esgx", (unsigned)sound);
        snprintf(p[1], sizeof p[1], "carsound/normal0/%05u.esgx", (unsigned)sound);
        snprintf(p[2], sizeof p[2], "carsound/start/%05u.sgd", (unsigned)car->sound);
        const std::string path[kRevFiles] = {p[0], p[1], gt5_setting_bool("GT5_REVS_START", 1) ? p[2] : ""};
        return rev_ask(path);
    };
    const auto ask_list = [] {
        const int rel = gt5_find_release();                          // the folder of its tables, as gt5_modfiles.cpp has it
        const std::string dir = rel == GT5_REL_EU100 || rel == GT5_REL_AS100 ? "specdb/GT5_JP3009/" : "specdb/GT5_JP3010/";
        std::string path[kRevFiles];
        for (int i = 0; i < kRevFiles; i++) path[i] = dir + kRevDb[i];
        return rev_ask(path);
    };
    const auto cars_said = [&](const char* from) {
        fprintf(stderr, "[revs] %zu car models with a sound (%s); the right trigger revs the car on show\n", cars.size(), from);
    };
    for (;;) {
        const int64_t t = now_ms(), seen = s_rev_page.load(std::memory_order_relaxed);
        const bool page = seen && t - seen < 300;
        if (!page && !eng->on) {
            if (out.there()) {
                grips = RevSend();
                pad_rev_feel(0);
                s_rev_runs.store(0);
                out.close();
            }
            nap(50);
            continue;
        }
        if (cars.empty() && !asked_for && !asked_list && (!listed || t - listed > 5000)) {
            listed = t;
            cars = rev_cars_listed();
            if (!cars.empty()) cars_said("mods\\car_sounds.txt");
            else if (reads < 3) { asked_list = ask_list(); reads += asked_list; }
        }
        if (asked_list && s_job.state.load(std::memory_order_acquire) == 2) {
            asked_list = false;
            cars = rev_cars(rev_list(s_job.data));
            for (auto& d : s_job.data) std::vector<uint8_t>().swap(d);
            s_job.state.store(0);
            char from[64];
            snprintf(from, sizeof from, "the game's car database, %.0f ms", s_job.ms);
            cars_said(from);
        }
        char model[24];
        { std::lock_guard<std::mutex> lk(s_rev_mu); memcpy(model, s_rev_model, sizeof model); }
        if (strcmp(model, seen_model)) { memcpy(seen_model, model, sizeof seen_model); since = t; }
        const bool other = strcmp(model, have) != 0;
        if (other && !eng->on && !asked_for && !asked_list && model[0] && !cars.empty() && t - since >= 150) {   // it stands there, not only passed by
            memcpy(have, model, sizeof have);
            ready = borrowed = false;
            car = rev_car(cars, model);
            if (car) asked_for = ask(car->sound);
            static int said;
            if (!car && said++ < 20) fprintf(stderr, "[revs] car/hq/%s: not in the list of cars\n", model);
            else if (car && !asked_for && said++ < 20) fprintf(stderr, "[revs] %s: its sounds could not be asked for\n", car->label.c_str());
        }
        if (asked_for && s_job.state.load(std::memory_order_acquire) == 2) {
            asked_for = false;
            s_job.state.store(0);
            uint32_t instead = 0;
            if (!borrowed && rev_loops(s_job.data[0]).empty() && rev_loops(s_job.data[1]).empty())
                for (const auto& b : kBorrow) if (b[0] == car->sound) instead = b[1];
            if (instead) { borrowed = true; asked_for = ask(instead); }
            else if (!eng->on) ready = rev_build(*car, have, eng.get());
        }
        const float r2 = (float)pad_rev_feel(-1) / 255.0f, asked = r2 < 0.08f ? 0.0f : (r2 - 0.08f) / 0.9f > 1.0f ? 1.0f : (r2 - 0.08f) / 0.9f;
        if (asked > 0.0f) quiet = t;
        const bool stop = !page || other || t - quiet > 20000;
        if (!eng->on) {
            if (!ready || other || !page || !(asked > 0.12f)) { if (!out.there()) { nap(8); continue; } }
            else eng->start();
        }
        if (out.there() && out.gone()) out.close();
        if (!out.there()) {
            if (!out.open()) {
                eng->on = false;
                s_rev_runs.store(0);
                pad_rev_feel(0);
                nap(2000);
                continue;
            }
            if (!heard) fprintf(stderr, "[revs] the first engine starts\n");
            heard = true;
        }
        bool wrote = false;
        const float level = eng->on ? rev_level() : loud;
        for (int i = 0; i < kParts; i++) {
            short* const o = out.part();
            if (!o) break;
            eng->play(mono.data(), kPart, asked, stop);
            rev_part(mono.data(), level, &loud, o);
            out.send();
            wrote = true;
        }
        // the lamps: it has caught (its recording of the start has fired) and isn't being stopped
        s_rev_runs.store(eng->on && !stop && !(eng->starts && !eng->motor && eng->sat < eng->first.fires) ? now_ms() : 0, std::memory_order_relaxed);
        // the grips: from a little over idle to the limit
        const double part = eng->on ? (eng->rpm - eng->idle * 1.3) / (eng->red - eng->idle * 1.3) : 0.0;
        const uint64_t ms = (uint64_t)now_ms();
        int feel = eng->motor ? grips.next(part < 0.05 ? 0.0 : part * 0.5, ms) : grips.engine(part, eng->pedal, eng->cut > kRevRate * 30 / 1000, stop, ms);
        pad_rev_feel(feel);
        if (!wrote) out.wait();
    }
}

bool engine_runs()
{
    const int64_t at = s_rev_runs.load(std::memory_order_relaxed);
    return at && now_ms() - at < 300;
}

// ---- the pages -------------------------------------------------------------------------------------------------------------
// Reads only. A menu's places are the game's here: gt5_menufill.cpp moves them by another number (translate_x).
struct Places { uint32_t vis_word, box, self, first; };              // as gt5_menufill.cpp has them, by the release's visible flag
const Places kPlaces[] = {{0x140, 0x60, 0x154, 0x15C}, {0x10C, 0x70, 0x120, 0x128}, {0x104, 0x70, 0x118, 0x120}};   // 1.00; 2.11, 2.17; Asia 2.01
const uint32_t kParent = 0x48, kNext = 0x50;
Places s_p;
uint32_t s_opacity, s_vis_bit;

uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
void wr32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
float rdf(uint32_t ea) { const uint32_t v = rd32(ea); float f; memcpy(&f, &v, 4); return f; }

// A pointer to a widget: in the game's heap (what other kinds of widgets keep in the same places, floats for instance, isn't).
bool wid_ok(uint32_t p) { return p >= 0x60000000u && p < 0xB0000000u && !(p & 3); }

// The type name of a widget's class (vtable[-1] = type info, its second word = the name), "" if it has none.
const char* widget_class(uint32_t w)
{
    const auto in = [](uint32_t p) { return p >= 0x10008u && p < 0x01FFFF00u; };
    const uint32_t vt = rd32(w);
    if (!in(vt) || (vt & 3)) return "";
    const uint32_t ti = rd32(vt - 4);
    if (!in(ti) || (ti & 3)) return "";
    const uint32_t name = rd32(ti + 4);
    return in(name) ? (const char*)vm_base + name : "";
}
bool is(uint32_t w, const char* cls) { return !strcmp(widget_class(w), cls); }
bool shown(uint32_t w) { return (rd32(w + s_p.vis_word) & s_vis_bit) != 0; }
bool holds(uint32_t w) { return rd32(w + s_p.self) == w; }

// Is the box of a widget that lies on the page itself, or on a group over all of it, this one? In pixels; the game has it in those,
// or in parts of the group's (sizes up to 1, the place then too). A width or height of 0: any.
bool at(uint32_t w, float x, float y, float wide, float high)
{
    float bx = rdf(w + s_p.box), by = rdf(w + s_p.box + 4), bw = rdf(w + s_p.box + 8), bh = rdf(w + s_p.box + 12);
    if (bw < 2.0f) { bx *= 1920.0f; bw *= 1920.0f; }
    if (bh < 2.0f) { by *= 1080.0f; bh *= 1080.0f; }
    return fabsf(bx - x) <= 2.0f && fabsf(by - y) <= 2.0f && (wide == 0.0f || fabsf(bw - wide) <= 2.0f) && (high == 0.0f || fabsf(bh - high) <= 2.0f);
}

// What a group holds, one after the other, while *left lasts and as long as it is this group's.
template <class F> void each(uint32_t group, int* left, F f)
{
    if (!holds(group)) return;
    for (uint32_t w = rd32(group + s_p.first); wid_ok(w) && (*left)-- > 0 && rd32(w + kParent) == group; w = rd32(w + kNext)) f(w);
}

// How the command function takes its text: as gcc's string (a pointer to the characters), with "at once" in r5; or, on 1.00, as
// Dinkumware's (+4 the characters or, from 16 on, a pointer to them, +0x14 how many, +0x18 the room there is).
enum TextKind { NO_TEXT, GCC_TEXT, OLD_TEXT };
struct SceneCall { uint32_t method = 0, code = 0, toc = 0, scene = 0; TextKind text = NO_TEXT; };   // the function; where a view keeps its scene

bool is_call(uint32_t w) { return (w & 0xFC000003u) == 0x48000001u; }   // bl

// What the call that the instruction at ref prepares gets in r<reg>: an address made there (lis, addi), or a word of the table toc.
uint32_t argument(uint32_t ref, uint32_t reg, uint32_t toc)
{
    uint32_t ea = ref, hi = 0;
    for (int k = 0; k < 8 && !is_call(gt5_find_rd32(ea - 4)); k++) ea -= 4;
    for (int k = 0; k < 16; k++, ea += 4) {
        const uint32_t w = gt5_find_rd32(ea);
        const int32_t low = (int16_t)w;
        if (is_call(w)) break;
        if ((w >> 16) == (0x3C00u | reg << 5)) hi = w << 16;
        else if (hi && (w >> 16) == (0x3800u | reg << 5 | reg)) return hi + (uint32_t)low;
        else if (toc && (w >> 16) == (0x8002u | reg << 5)) return gt5_find_rd32(toc + (uint32_t)low);
    }
    return 0;
}

// The command function: scene in r3 (its interpreter lies at +0x40), the text in r4.
TextKind command_function(uint32_t code)
{
    if (!code) return NO_TEXT;
    bool inner = false, gcc = false, room = false, old = false, sixteen = false;
    for (uint32_t k = 0; k < 16; k++) {
        const uint32_t w = gt5_find_rd32(code + 4 * k);
        if (w == 0x4E800020u) break;                                 // blr
        inner |= (w & 0xFC1FFFFFu) == 0x38030040u;                   // addi rX,r3,0x40
        gcc |= w == 0x80840000u;                                     // lwz r4,0(r4)
        room |= (w & 0xFC1FFFFFu) == 0x80040018u;                    // lwz rX,0x18(r4)
        old |= (w & 0xFC1FFFFFu) == 0x80040004u;                     // lwz rX,4(r4)
        sixteen |= (w & 0xFFE0FFFFu) == 0x2B80000Fu;                 // cmplwi cr7,rX,15
    }
    if (!inner) return NO_TEXT;
    if (gcc && gt5_find_rd32(code) == 0x2F850000u) return GCC_TEXT;  // it begins with cmpwi cr7,r5,0
    return room && old && sixteen ? OLD_TEXT : NO_TEXT;
}

// The script's method behind that descriptor: one of the 3D view's (it names the class), and in it the call that hands the command on.
bool scene_method(uint32_t opd, SceneCall* out)
{
    const uint32_t code = gt5_find_opd_code(opd), toc = gt5_find_opd_toc(opd);
    if (!code || !toc) return false;
    bool view = false;
    for (uint32_t ea = code; ea < code + 0x80 && !view; ea += 4) {
        if (!is_call(gt5_find_rd32(ea))) continue;
        const uint32_t name = argument(ea - 4, 3, toc);
        view = name >= 0x10000u && name < 0x01FFFF00u && !strcmp((const char*)vm_base + name, "MSceneFace");
    }
    for (uint32_t ea = code; view && ea < code + 0x140; ea += 4) {
        if (!is_call(gt5_find_rd32(ea))) continue;
        const uint32_t to = gt5_find_call_target(ea);
        const TextKind text = command_function(to);
        if (text == NO_TEXT || (text == GCC_TEXT && gt5_find_rd32(ea - 4) != 0x38A00001u)) continue;   // li r5,1
        uint32_t from = 32, at = 0;
        for (uint32_t b = ea; b > ea - 0x20; b -= 4) {               // clrldi r3,rN,32
            const uint32_t w = gt5_find_rd32(b);
            if ((w & 0xFC1FFFFFu) == 0x78030020u) { from = (w >> 21) & 31; break; }
        }
        for (uint32_t b = ea; from < 32 && b > code; b -= 4) {       // lwz rN,at(rA)
            const uint32_t w = gt5_find_rd32(b);
            if ((w >> 26) == 32 && ((w >> 21) & 31) == from) { at = w & 0xFFFF; break; }
        }
        if (at < 0x100 || at > 0x600 || (at & 3)) continue;
        *out = {code, to, gt5_find_call_toc(ea, toc), at, text};
        return out->toc != 0;
    }
    return false;
}

// From the name the method has for the menus' scripts to its descriptor: the next argument where both are handed over, made there
// (2.11, 2.17) or taken from the program's table (1.00, Asia 2.01). 1.00 has three classes with an execCommand. Reads only.
bool find_scene_call(SceneCall* out)
{
    if (!gt5_find_string("setCarLampMode", 0)) return false;
    uint32_t tocs[64];
    int nt = gt5_find_tocs(tocs, 64);
    nt = nt > 64 ? 64 : nt;
    for (const char* name : {"execCommandImmidiate", "execCommand"})
        for (uint32_t text = gt5_find_string(name, 0); text; text = gt5_find_string(name, text + 4)) {
            uint32_t refs[16];
            const int n = gt5_find_refs(text, refs, 16);
            for (int i = 0; i < n && i < 16; i++)
                for (int t = -1; t < nt; t++) {
                    const uint32_t toc = t < 0 ? 0 : tocs[t];
                    if (argument(refs[i], 4, toc) == text && scene_method(argument(refs[i], 5, toc), out)) return true;
                }
        }
    return false;
}

SceneCall s_scene;

// One command for the view's scene. The text is copied by the game; it lies in a frame of our own, clear of what the caller may
// keep under its stack pointer.
bool scene_command(ppu_context* ctx, uint32_t face, const char* text)
{
    const uint32_t scene = s_scene.code && wid_ok(face) ? rd32(face + s_scene.scene) : 0;
    const uint32_t len = (uint32_t)strlen(text);
    if (!wid_ok(scene) || len > 0x90) return false;
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t sp = (uint32_t)r1 - 0x300u, str = sp + 0x70, chars = sp + 0x90;
    wr32(sp, (uint32_t)(r1 >> 32));
    wr32(sp + 4, (uint32_t)r1);
    memcpy(vm_base + chars, text, len + 1);
    if (s_scene.text == OLD_TEXT) {
        wr32(str, 0);
        wr32(str + 4, chars);
        wr32(str + 0x14, len);
        wr32(str + 0x18, 0x9F);                                      // 16 or more: +4 is a pointer
    } else {
        wr32(str, chars);
    }
    ctx->gpr[1] = sp;
    ppu_guest_call_ct(s_scene.code, s_scene.toc, scene, str, 1, 0, 0, 0, 0, 0);
    ctx->gpr[1] = r1;
    return true;
}

bool s_known_page;                                                   // the page being drawn is one of the three below

// A car is on show in the view `face`, called `car` in its scene ("" = the one that is there): the right trigger revs it, and
// its lamps are on while the engine runs. A command at most every 40 ms: the list holds three (1.00's: 127).
void car_on_show(ppu_context* ctx, uint32_t face, const char* car)
{
    static uint32_t lit;                                             // the view whose car has its lamps on
    static int64_t sent;
    static int said;
    s_rev_page.store(now_ms(), std::memory_order_relaxed);
    s_known_page = true;
    if (!s_scene.code || !face || now_ms() - sent < 40) return;
    char text[160];
    const bool run = engine_runs();
    if (run == (lit == face)) return;
    if (run && gt5_setting_is("GT5_REVS_LIGHTS", "0")) return;
    snprintf(text, sizeof text, "setCarLampMode %s%s%s", !run ? "auto" : gt5_setting_is("GT5_REVS_LIGHTS", "high") ? "highbeam" : "lowbeam", *car ? " " : "", car);
    lit = run ? face : 0;
    sent = now_ms();
    const bool ok = scene_command(ctx, face, text);
    if (said++ < 40) fprintf(stderr, "[revs] %s%s\n", text, ok ? "" : ": the view has no scene");
}

// The dealerships: the list of cars, or one car, in a 3D view. The makes are on this page as well: both of those are faded out then.
void dealer_page(ppu_context* ctx, uint32_t page)
{
    uint32_t title = 0, one = 0, list = 0, scene = 0;
    int left = 400;
    each(page, &left, [&](uint32_t w) {
        const char* cls = widget_class(w);
        if (strstr(cls, "SceneFace")) { scene = w; return; }
        if (!strcmp(cls, "9mTextFace") && at(w, 72.0f, 15.0f, 768.0f, 112.0f)) title = w;
        const bool vbox = !strcmp(cls, "5mVBox");
        if ((!vbox && strcmp(cls, "5mSBox")) || !holds(w) || !at(w, 0.0f, 0.0f, 1920.0f, 1080.0f)) return;
        each(w, &left, [&](uint32_t c) {
            if (vbox && is(c, "5mVBox") && holds(c) && at(c, 46.0f, 620.0f, 516.0f, 216.0f)) one = w;       // its lap times
            if (!vbox && is(c, "10mImageFace") && at(c, 99.0f, 130.0f, 192.0f, 108.0f)) list = w;
        });
    });
    if (title && one && (rdf(one + s_opacity) > 0.05f || (list && rdf(list + s_opacity) > 0.05f))) car_on_show(ctx, scene, "car1");
}

// The used car dealer: the list of cars and the chosen car are one page, faded over each other. The car stands in the page's 3D
// view, which is hidden with the list; its specs are a table 980 wide.
void used_page(ppu_context* ctx, uint32_t page)
{
    uint32_t scene = 0, list = 0;
    bool title = false, specs = false;
    int left = 200;
    each(page, &left, [&](uint32_t w) {
        const char* cls = widget_class(w);
        if (strstr(cls, "SceneFace")) { scene = w; return; }
        if (!strcmp(cls, "9mTextFace")) { title |= at(w, 200.0f, 44.0f, 580.0f, 84.0f); return; }
        const bool box = !strcmp(cls, "5mSBox");
        if ((!box && strcmp(cls, "10mComposite")) || !holds(w) || !at(w, 0.0f, 0.0f, 1920.0f, 1080.0f)) return;
        each(w, &left, [&](uint32_t c) {
            if (box && is(c, "5mMBox") && at(c, 170.0f, 211.0f, 980.0f, 186.0f)) specs = true;
            if (!box && is(c, "5mVBox") && at(c, 74.0f, 209.0f, 1774.0f, 636.0f)) list = w;
        });
    });
    if (title && specs && list && scene && shown(scene) && rdf(list + s_opacity) <= 0.5f) car_on_show(ctx, scene, "car0");
}

// One of the player's own cars (Garage, a car's page): the car in a 3D view, its figures on the right in a list 460 wide, a dark strip
// with the buttons 136 high at the bottom. A page of its own: leaving it stops the engine.
void own_car_page(ppu_context* ctx, uint32_t page)
{
    uint32_t scene = 0;
    bool figures = false, strip = false;
    int left = 60;
    each(page, &left, [&](uint32_t w) {
        const char* cls = widget_class(w);
        if (strstr(cls, "SceneFace")) { if (shown(w)) scene = w; }
        else if (!strcmp(cls, "5mVBox")) figures |= at(w, 1400.0f, 140.0f, 460.0f, 0.0f);
        else if (!strcmp(cls, "10mImageFace")) strip |= at(w, 0.0f, 944.0f, 1920.0f, 136.0f);
    });
    if (scene && figures && strip) car_on_show(ctx, scene, "");
}

// GT5_REVS_LOG=1: a page with a 3D view in it that isn't one of those three, once for each set of widgets: what lies on it and in the
// groups over all of it, class and box.
void page_log(uint32_t page)
{
    static std::unordered_set<std::string> seen;
    if (seen.size() >= 40) return;
    std::string what;
    bool view = false;
    int left = 400;
    const auto line = [&](uint32_t w, const char* in) {
        char b[200];
        snprintf(b, sizeof b, "[revs]   %s%s %.1f %.1f %.1f %.1f%s\n", in, widget_class(w), rdf(w + s_p.box), rdf(w + s_p.box + 4), rdf(w + s_p.box + 8),
                 rdf(w + s_p.box + 12), shown(w) ? "" : " (hidden)");
        what += b;
    };
    std::string classes;
    each(page, &left, [&](uint32_t w) {
        const char* cls = widget_class(w);
        view |= strstr(cls, "SceneFace") && shown(w);
        classes += cls;
        line(w, "");
        if (holds(w) && at(w, 0.0f, 0.0f, 1920.0f, 1080.0f)) each(w, &left, [&](uint32_t c) { classes += widget_class(c); line(c, "  "); });
    });
    if (view && seen.insert(classes).second) fprintf(stderr, "[revs] a page with a 3D view it doesn't know:\n%s", what.c_str());
}

}   // namespace

extern "C" int gt5_showcar_wanted(void) { return s_scene.code && gt5_setting_bool("GT5_REVS", 0) ? 1 : 0; }
extern "C" int gt5_showcar_found(void) { return s_scene.code ? 1 : 0; }

// What gt5_hud.cpp found in this executable, once at the start. 1: the pages have to be handed over.
extern "C" int gt5_showcar_start(uint32_t opacity, uint32_t vis_word, uint32_t vis_bit)
{
    const char* c = getenv("GT5_COLLECT");
    if (c && atoi(c) != 0) return 0;
    if (!gt5_ppu_hook_in_build("modfile_alias", nullptr, nullptr)) {   // without it no telling which car it is
        fprintf(stderr, "[revs] this build doesn't have the game's file hook: GT5_REVS ignored\n");
        return 0;
    }
    for (const Places& p : kPlaces) if (p.vis_word == vis_word) s_p = p;
    s_opacity = opacity;
    s_vis_bit = vis_bit;
    SceneCall got;
    if (!s_p.box || !find_scene_call(&got)) {
        fprintf(stderr, "[revs] the menus' 3D view isn't found in this executable: GT5_REVS ignored\n");
        return 0;
    }
    s_scene = got;
    s_toc.store(got.toc);
    fprintf(stderr, "[revs] the menus' 3D view: commands through %08X, its scene at +0x%X\n", got.code, got.scene);
    return 1;
}

// A page is drawn (the drawing thread).
extern "C" void gt5_showcar_page(ppu_context* ctx, uint32_t page)
{
    if (!gt5_showcar_wanted() || !wid_ok(page) || !holds(page)) return;
    static const bool started = [] {
        try { std::thread(rev_thread).detach(); } catch (...) { return false; }
        return true;
    }();
    if (!started) return;
    s_known_page = false;
    dealer_page(ctx, page);
    used_page(ctx, page);
    own_car_page(ctx, page);
    static const bool log = [] { const char* e = getenv("GT5_REVS_LOG"); return e && atoi(e) != 0; }();
    if (log && !s_known_page) page_log(page);
}

// Every path the game looks up (gt5_modfiles.cpp: the game holds its device list's lock, so a copy at most).
extern "C" void gt5_showcar_path_seen(const char* path)
{
    if (!path || strncmp(path, "car/hq/", 7) != 0) return;
    char id[24];
    size_t n = 0;
    for (const char* q = path + 7; ((*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'z') || *q == '_') && n + 1 < sizeof id; q++) id[n++] = *q;
    id[n] = 0;
    if (n < 4) return;
    std::lock_guard<std::mutex> lk(s_rev_mu);
    snprintf(s_rev_model, sizeof s_rev_model, "%s", id);
}
