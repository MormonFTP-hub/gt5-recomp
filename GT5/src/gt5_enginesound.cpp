// gt5_enginesound.cpp - [engine] engines that sound like what they do (GT5_ENGINE_SOUND=1; the mod "Engine sounds").
//
// The game plays a few loops per engine, pitched by the revs, the same with the throttle open or shut; the exhaust's falls
// silent without load. Here each of an engine's voices goes through filters of our own inside the game's mixer, where its
// samples are complete and before the game pans them: colour and level by load, the unevenness of the cylinders, firing
// pulses where a sample has none, bangs of tuned exhausts, the turbo. Place, distance, pan, reverb, volume and pause stay the
// game's. No sound of its own reaches the PC any other way, so PS3_MUTE holds.
//
//   gt5_enginesound_rules.h   what an engine should sound like, from what it is and does      } without the game, tested by
//   gt5_enginesound_dsp.h     the filters                                                     } wip_v0102\deck1221\engine
//   native/native_voicefx.c   the place in the mixer job
//   this file                 which of the mixer's 128 voices are whose, and what that car does. Three parts:
//     gt5_hook_car_sound      after the game has set a car's sounds (60 a second): revs, load, throttle, torque; which sound
//                             sources are its engine and exhausts; the least level of the exhaust
//     gt5_hook_sound_source   after a source was handed to its generator: the numbers of its voices in the mixer
//     gt5_engine_sound_voice  in the mixer, for each voice of a block
//
// Offsets (read from the code, wip_v0102\deck1221\sixty\engine\DESIGN.md): all of a release's are in kRel. Whatever the
// pointers lead to is checked (vtables, table sizes, back pointers) before it is believed; what doesn't fit is left alone.
#include "ppu_context.h"

#if !defined(__x86_64__) && !defined(_M_X64)   // the filters are written for PC processors; elsewhere the game's sound stays
extern "C" { volatile int g_gt5_engine_sound = 0; }
extern "C" void gt5_engine_sound_voice(unsigned, unsigned char*) {}
extern "C" void gt5_hook_car_sound(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}
extern "C" void gt5_hook_sound_source(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}
extern "C" int gt5_enginesound_found(void) { return 0; }
#else

#include "gt5_enginesound_dsp.h"
#include "gt5_find.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" int gt5_setting_int(const char* key, int def);
extern "C" volatile unsigned g_gt5_settings_gen;

extern "C" { volatile int g_gt5_engine_sound = 0; }   // read by the mixer for every voice

namespace {

struct Rel {
    uint32_t sgx, synth;          // tables of the library's sounds and synthesizers: +0x24 the array, +0x28 how many
    uint16_t smooth;              // CarSoundImpl: five smoothed numbers of 0x18 bytes, the value 8 bytes in
    uint8_t number, type, stage;  // the sound's number, exhaust type (4: turbo kit), exhaust stage
    uint8_t engines;              // engine sources in front of the exhausts': 1 or 2
    uint8_t node_source, node_voice;   // generator: its source, its engine voice
    bool node_r5;                 // the generator comes in r5 (else r4)
    bool parts_first;             // a set of sources: how many (+8), then the parts; else the parts, then how many
};
constexpr Rel kRel100 = { 0x0193724C, 0x01939334, 0x1A4, 0x3C, 0x40, 0x39, 1, 12, 48, false, false };
constexpr Rel kRel201 = { 0x01AD6B4C, 0x01AD8C34, 0x1C8, 0x3C, 0x40, 0x39, 2, 16, 36, true, true };
constexpr Rel kRel211 = { 0x0182D24C, 0x0182F334, 0x1D8, 0x44, 0x48, 0x42, 2, 16, 36, true, true };

const Rel* s_rel;
uint32_t s_vt_source, s_vt_voice, s_vt_generator;
bool s_found;

bool guest(uint32_t a) { return a >= 0x10000u && a < 0xCFFF0000u; }
uint32_t rd32(uint32_t a)
{
    uint32_t v;
    memcpy(&v, vm_base + a, 4);
    return __builtin_bswap32(v);
}
int rd8s(uint32_t a) { return (int8_t)vm_base[a]; }
int rd16s(uint32_t a) { return (int16_t)(uint16_t)(vm_base[a] << 8 | vm_base[a + 1]); }
float rdf(uint32_t a)
{
    const uint32_t v = rd32(a);
    float f;
    memcpy(&f, &v, 4);
    return f == f && f > -1e9f && f < 1e9f ? f : 0.f;
}
void wrf(uint32_t a, float f)
{
    uint32_t v;
    memcpy(&v, &f, 4);
    v = __builtin_bswap32(v);
    memcpy(vm_base + a, &v, 4);
}

// ------------------------------------------------------------------------------------------- what engine a sound belongs to
// mods\car_facts.txt, written by gt5_carstats.cpp from the player's own disc: sound number, cylinders, aspiration, power,
// rev limit of every car. One sound serves several cars, now and then of another kind: the kind most of them have.
std::unordered_map<uint32_t, esnd::Kind> s_kinds;
void read_kinds()
{
    FILE* f = fopen("mods/car_facts.txt", "rb");
    if (!f) return;
    std::map<uint32_t, std::map<std::string, std::pair<int, esnd::Kind>>> votes;
    std::string ln;
    int c;
    auto line = [&] {
        std::string at[20];
        int n = 0;
        for (char ch : ln) {
            if (ch == '\t') {
                if (++n >= 20) break;
            } else if (ch != '\r') {
                at[n] += ch;
            }
        }
        const uint32_t sound = (uint32_t)atoi(at[13].c_str());
        if (n >= 17 && at[0][0] != '#' && sound && !at[15].empty()) {
            auto& v = votes[sound][at[15] + "/" + at[17]];
            v.first++;
            v.second = esnd::read_kind(at[15].c_str(), at[17].c_str(), (float)atof(at[8].c_str()), (float)atof(at[10].c_str()));
        }
        ln.clear();
    };
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') line();
        else if (ln.size() < 4000) ln += (char)c;
    }
    if (!ln.empty()) line();
    fclose(f);
    for (const auto& s : votes) {
        const std::pair<int, esnd::Kind>* best = nullptr;
        for (const auto& k : s.second)
            if (!best || k.second.first > best->first) best = &k.second;
        s_kinds[s.first] = best->second;
    }
}

// ------------------------------------------------------------------------------------------- the cars
enum Role : uint8_t { kNobody, kEngine, kExhaust };
constexpr int kCars = 32;

struct Car {
    std::atomic<uint32_t> obj{0};         // its CarSoundImpl
    std::atomic<uint32_t> seen{0};        // the block count at its last tick
    std::mutex mu;                        // tone and want: written by the game's tick, copied by the mixer
    esnd::Tone tone;
    esnd::Targets want;
    // the tick's own
    esnd::Rules rules;
    uint32_t number = 0, type = 99;
    int stage = -1;
    float peak_ps = 0.f;
    std::chrono::steady_clock::time_point last;
    std::atomic<bool> restart{false};
    bool said = false;
    // the mixer's own
    esnd::CarDsp dsp;
    esnd::Tone tone_now;
    uint32_t block = 0;
    unsigned need = 0, roles = 0;
    bool near_now = true, near_next = false;
    uint32_t heard = 0;                   // the block of its last voice
};
Car s_cars[kCars];
std::mutex s_cars_mu;

std::atomic<uint32_t> s_blocks{1};        // blocks mixed since the start

// Which source is whose. A source is found by its address; written by the car's tick, read by the generators' step.
struct Source { std::atomic<uint32_t> obj{0}, who{0}, seen{0}; };          // who: car | role << 8
constexpr uint32_t kSources = 1024;
Source s_sources[kSources];
uint32_t hash(uint32_t a) { return (a * 2654435761u) >> 22; }

void set_source(uint32_t obj, int car, Role role)
{
    const uint32_t now = s_blocks.load(std::memory_order_relaxed);
    int spare = -1;
    for (uint32_t k = 0, h = hash(obj); k < 24; k++) {
        const uint32_t i = (h + k) % kSources, o = s_sources[i].obj.load(std::memory_order_relaxed);
        if (o == obj) {
            spare = (int)i;
            break;
        }
        if (spare < 0 && (!o || now - s_sources[i].seen.load(std::memory_order_relaxed) > 2000)) spare = (int)i;
    }
    if (spare < 0) return;
    Source& s = s_sources[spare];
    s.who.store((uint32_t)car | (uint32_t)role << 8, std::memory_order_relaxed);
    s.seen.store(now, std::memory_order_relaxed);
    s.obj.store(obj, std::memory_order_release);
}
bool find_source(uint32_t obj, int* car, Role* role)
{
    for (uint32_t k = 0, h = hash(obj); k < 24; k++) {
        const Source& s = s_sources[(h + k) % kSources];
        if (s.obj.load(std::memory_order_acquire) != obj) continue;
        if (s_blocks.load(std::memory_order_relaxed) - s.seen.load(std::memory_order_relaxed) > 400) return false;
        const uint32_t w = s.who.load(std::memory_order_relaxed);
        *car = (int)(w & 255);
        *role = (Role)(w >> 8);
        return *car < kCars;
    }
    return false;
}

// The mixer's voices: whose each one is, and since when nobody has said so again.
struct Voice {
    std::atomic<uint32_t> who{0};         // car | role << 8 (0: nobody's)
    std::atomic<uint32_t> seen{0};
};
Voice s_voice[128];

void source_parts(uint32_t handle, int car, Role role)
{
    const uint32_t p = guest(handle) ? rd32(handle) : 0;
    const uint32_t s = guest(p) ? rd32(p + 0x70) : 0;
    if (!guest(s)) return;
    if (rd32(s) == s_vt_source) {
        set_source(s, car, role);
        return;
    }
    // A set of up to four: every one of its words that is a source.
    for (uint32_t k = 0; k < 6; k++) {
        const uint32_t q = rd32(s + 8 + 4 * k);
        if (guest(q) && !(q & 3) && rd32(q) == s_vt_source) set_source(q, car, role);
    }
}

int car_slot(uint32_t obj)
{
    for (int i = 0; i < kCars; i++)
        if (s_cars[i].obj.load(std::memory_order_acquire) == obj) return i;
    std::lock_guard<std::mutex> lk(s_cars_mu);
    const uint32_t now = s_blocks.load(std::memory_order_relaxed);
    int at = -1;
    uint32_t oldest = 0;
    for (int i = 0; i < kCars; i++) {
        if (s_cars[i].obj.load(std::memory_order_relaxed) == obj) return i;
        const uint32_t age = s_cars[i].obj.load(std::memory_order_relaxed) ? now - s_cars[i].seen.load(std::memory_order_relaxed) : 0xFFFFFFFFu;
        if (age > 400 && age > oldest) {
            oldest = age;
            at = i;
        }
    }
    if (at < 0) return -1;
    Car& c = s_cars[at];
    c.number = 0;
    c.stage = -1;
    c.type = 99;
    c.peak_ps = 0.f;
    c.said = false;
    c.last = {};
    c.rules = esnd::Rules();
    c.seen.store(now, std::memory_order_relaxed);
    c.obj.store(obj, std::memory_order_release);
    return at;
}

void read_setting()
{
    static std::atomic<unsigned> gen{0xFFFFFFFFu};
    const unsigned g = g_gt5_settings_gen;
    if (gen.exchange(g) == g) return;
    const int on = s_found && gt5_setting_int("GT5_ENGINE_SOUND", 0) != 0;
    if (on && !g_gt5_engine_sound) {
        static std::once_flag once;
        std::call_once(once, [] {
            read_kinds();
            fprintf(stderr, "[engine] engine sounds by load, cylinders and exhaust (GT5_ENGINE_SOUND=1); %zu sounds with their engine known%s\n",
                    s_kinds.size(), s_kinds.empty() ? " (mods\\car_facts.txt is missing: every engine is taken for a plain four)" : "");
        });
    }
    g_gt5_engine_sound = on;
}

}  // namespace

// After CarSoundImpl's step for one car: r3 the car's sound.
extern "C" void gt5_hook_car_sound(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    read_setting();
    if (!g_gt5_engine_sound) return;
    const uint32_t obj = (uint32_t)r3;
    if (!guest(obj) || (obj & 3)) return;
    const Rel& R = *s_rel;
    const uint32_t B = obj + R.smooth;
    esnd::Tick t;
    t.rpm = rdf(B + 8);
    const float level = rdf(B + 0x38);                       // sqrt(load), as the exhaust's volume takes it
    t.throttle = rdf(B + 0x50);
    t.torque = rdf(B + 0x68);
    const float peak_ps = rdf(B + 0x78), peak_rpm = rdf(B + 0x80);
    if (t.rpm < 100.f || t.rpm > 30000.f || level < 0.f || level > 4.f) return;     // not running, or not what we think it is
    t.load = level * level;
    const int ci = car_slot(obj);
    if (ci < 0) return;
    Car& c = s_cars[ci];
    c.seen.store(s_blocks.load(std::memory_order_relaxed), std::memory_order_relaxed);

    const uint32_t number = rd32(obj + R.number), type = rd32(obj + R.type);
    const int stage = rd8s(obj + R.stage);
    esnd::Tone tone;
    bool fresh = false;
    if (number != c.number || stage != c.stage || type != c.type || fabsf(peak_ps - c.peak_ps) > 1.f) {
        const auto k = s_kinds.find(number);
        esnd::Kind kind = k != s_kinds.end() ? k->second : esnd::Kind();
        if (peak_ps > 5.f && peak_ps < 5000.f) kind.ps = peak_ps;                  // with its tuning
        if (peak_rpm > 1000.f && kind.redline < peak_rpm * 1.04f) kind.redline = peak_rpm * 1.08f;
        tone = esnd::make_tone(kind, stage, type < 8 && (type & 4), number);
        fresh = true;
        if (number != c.number) c.restart.store(true);
        c.number = number;
        c.stage = stage;
        c.type = type;
        c.peak_ps = peak_ps;
        static std::atomic<int> said{0};
        if (!c.said && said.fetch_add(1) < 16) {                                    // the first race's cars, no more
            c.said = true;
            fprintf(stderr, "[engine] car %d: sound %05u, %d firings a cycle, %s, %.0f PS, %.0f rpm, exhaust %d%s\n", ci, number, tone.fires,
                    k == s_kinds.end() ? "engine not known" : tone.charge > 0 ? "turbo" : tone.whine > 0 ? "supercharger" : "no charger",
                    tone.ps, tone.redline, stage, tone.tuned > 0.3f ? ", tuned" : "");
        }
    } else {
        std::lock_guard<std::mutex> lk(c.mu);
        tone = c.tone;
    }

    // The exhaust's volume next time: the game reads what is written here once, then works it out anew.
    const float least = esnd::exhaust_floor(tone, t.rpm);
    if (level < least) wrf(B + 0x38, least);

    const auto now = std::chrono::steady_clock::now();
    const float dt = c.last.time_since_epoch().count() ? std::chrono::duration<float>(now - c.last).count() : 1.f / 60.f;
    c.last = now;
    const esnd::Targets& want = c.rules.tick(tone, t, level < least ? least : level, dt);
    {
        std::lock_guard<std::mutex> lk(c.mu);
        if (fresh) c.tone = tone;
        c.want = want;
    }

    uint32_t h = B - 0x90;
    for (int i = 0; i < R.engines; i++, h += 8) source_parts(h, ci, kEngine);
    for (int i = 0; i < 4; i++, h += 8) source_parts(h, ci, kExhaust);              // two pipes, and both once more by the wall's echo
}

// After a source's place, volume and pitch went to its generator.
extern "C" void gt5_hook_sound_source(ppu_context*, uint64_t, uint64_t r4, uint64_t r5, uint64_t)
{
    if (!g_gt5_engine_sound) return;
    const Rel& R = *s_rel;
    const uint32_t node = (uint32_t)(R.node_r5 ? r5 : r4);
    if (!guest(node) || (node & 3) || rd32(node) != s_vt_generator) return;
    int car;
    Role role;
    if (!find_source(rd32(node + R.node_source), &car, &role)) return;
    const uint32_t h = rd32(node + R.node_voice), x = guest(h) ? rd32(h + 4) : 0;
    if (!guest(x) || rd32(x + 8) != s_vt_voice) return;
    const uint32_t e = x + 8, sounds = rd32(R.sgx + 0x24), nsounds = rd32(R.sgx + 0x28), synths = rd32(R.synth + 0x24), nsynths = rd32(R.synth + 0x28);
    if (!guest(sounds) || !guest(synths) || nsounds > 4096 || nsynths > 4096) return;
    const uint32_t now = s_blocks.load(std::memory_order_relaxed), who = (uint32_t)car | (uint32_t)role << 8;
    for (int k = 0; k < 2; k++) {                                                  // this tone, and the one it fades into
        const uint32_t rec = rd32(e + 4 + 16 * k);
        if (!guest(rec)) continue;
        const uint32_t n = rd32(rec + 4);
        if (n >= nsounds) continue;
        const uint32_t s = sounds + n * 0x240, m = rd32(s + 0x130);
        if (m >= nsynths) continue;
        const uint32_t o = synths + m * 0xC0;
        if (rd32(o + 0x10) != s) continue;
        uint32_t v = rd32(o + 0x1C);
        for (int part = 0; part < 4 && guest(v); part++) {
            if ((int32_t)rd32(v + 8) < 0) break;
            const int channels = rd8s(v + 0x36);
            for (int q = 0; q < channels && q < 8; q++) {
                const int ch = rd16s(v + 0x38 + 2 * q);
                if (ch < 0 || ch >= 128) continue;
                s_voice[ch].seen.store(now, std::memory_order_relaxed);
                s_voice[ch].who.store(who, std::memory_order_release);
            }
            v = rd32(v + 4);
        }
    }
}

// ------------------------------------------------------------------------------------------- in the mixer
namespace {

struct Mix {
    std::atomic_flag busy = ATOMIC_FLAG_INIT;
    int last = 128;                       // the voice before this one: a lower number begins the next block
    uint32_t block = 1;
    esnd::VoiceDsp dsp[128];
    uint32_t owner[128] = {};             // who the filters' memory belongs to
    uint32_t used[128] = {};              // the block they last ran in
    float loudest = 0.f, loudest_next = 0.f;
    int near_cars = 0, near_most = 10;
    // figures
    uint64_t t0 = 0, cycles = 0, worst = 0, sum = 0;
    uint32_t blocks = 0, voices = 0, cars = 0, said_at = 0, lost = 0;
    double us = 0.0;                      // a cycle, in microseconds
    std::chrono::steady_clock::time_point clock0;
    uint64_t tsc0 = 0;
} s_mix;

inline uint64_t cycles_now() { return __builtin_ia32_rdtsc(); }

void next_block(Mix& m)
{
    m.block = s_blocks.fetch_add(1, std::memory_order_relaxed) + 1;
    if (m.cycles) {
        m.sum += m.cycles;
        m.blocks++;
        if (m.cycles > m.worst) m.worst = m.cycles;
    }
    if (!m.tsc0) {
        m.tsc0 = cycles_now();
        m.clock0 = std::chrono::steady_clock::now();
    }
    // Some ten seconds of engines, then one line now and again; a PC that needs too long gets fewer cars in full.
    if (m.blocks && m.blocks % 512 == 0) {
        const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - m.clock0).count();
        m.us = us / (double)(cycles_now() - m.tsc0);
        const double mean = (double)m.sum * m.us / 512.0;
        if (mean > 260.0 && m.near_most > 1) m.near_most--;
        else if (mean < 150.0 && m.near_most < 10) m.near_most++;
        const uint32_t n = ++m.said_at;
        if (n == 1 || n == 8 || n % 64 == 0)
            fprintf(stderr, "[engine] %u cars, %u voices, %.0f us a block (at most %.0f), up to %d cars in full%s\n", m.cars, m.voices, mean,
                    (double)m.worst * m.us, m.near_most, m.lost ? ", voices taken over" : "");
        m.sum = m.worst = 0;
        m.blocks = 0;
    }
    m.cycles = 0;
    m.voices = m.cars = 0;
    m.loudest = m.loudest_next;
    m.loudest_next = 0.f;
    m.near_cars = 0;
}

inline void swap_in(const unsigned char* p, float* x)
{
    const __m128i lo = _mm_set1_epi32(0x00FF00FF);
    for (int i = 0; i < esnd::kBlock; i += 4) {
        __m128i v = _mm_loadu_si128((const __m128i*)(p + 4 * i));
        v = _mm_or_si128(_mm_slli_epi32(v, 16), _mm_srli_epi32(v, 16));
        v = _mm_or_si128(_mm_slli_epi32(_mm_and_si128(v, lo), 8), _mm_and_si128(_mm_srli_epi32(v, 8), lo));
        _mm_store_si128((__m128i*)(x + i), v);
    }
}
inline void swap_out(const float* x, unsigned char* p)
{
    const __m128i lo = _mm_set1_epi32(0x00FF00FF);
    for (int i = 0; i < esnd::kBlock; i += 4) {
        __m128i v = _mm_load_si128((const __m128i*)(x + i));
        v = _mm_or_si128(_mm_slli_epi32(v, 16), _mm_srli_epi32(v, 16));
        v = _mm_or_si128(_mm_slli_epi32(_mm_and_si128(v, lo), 8), _mm_and_si128(_mm_srli_epi32(v, 8), lo));
        _mm_storeu_si128((__m128i*)(p + 4 * i), v);
    }
}

}  // namespace

// One voice's 256 samples (native/native_voicefx.c), in the order of the voices' numbers.
extern "C" void gt5_engine_sound_voice(unsigned n, unsigned char* samples)
{
    Mix& m = s_mix;
    if (n >= 128 || m.busy.test_and_set(std::memory_order_acquire)) return;        // one mixer at a time; there is only one
    struct Free { std::atomic_flag& f; ~Free() { f.clear(std::memory_order_release); } } free_{m.busy};
    if ((int)n <= m.last) next_block(m);
    m.last = (int)n;

    const uint32_t who = s_voice[n].who.load(std::memory_order_acquire), age = m.block - s_voice[n].seen.load(std::memory_order_relaxed);
    if (!who) return;
    const Role role = (Role)(who >> 8);
    // Not said again for a quarter of a second (a slow picture is some ten blocks): it plays something else now.
    if (age > 48 && age < 0x80000000u) {
        s_voice[n].who.store(0, std::memory_order_relaxed);
        m.owner[n] = 0;
        return;
    }
    const uint64_t t0 = cycles_now();
    Car& c = s_cars[who & 255];
    if (c.block != m.block) {                                                      // the car's first voice in this block
        const bool away = m.block - c.heard > 100;
        esnd::Targets want;
        {
            std::lock_guard<std::mutex> lk(c.mu);
            want = c.want;
            c.tone_now = c.tone;
        }
        if (away || c.restart.exchange(false)) c.dsp.start(c.number + (who & 255) * 77u);
        c.block = c.heard = m.block;
        c.near_now = (c.near_next || away) && m.near_cars < m.near_most;
        c.near_next = false;
        if (c.near_now) m.near_cars++;
        c.need = c.near_now ? c.roles | (1u << (role - 1)) : 0;
        c.roles = 0;
        c.dsp.block(c.tone_now, want, c.need);
        m.cars++;
    }
    const unsigned bit = 1u << (role - 1);                                         // esnd::kNeedEngine, kNeedExhaust
    c.roles |= bit;
    if (m.owner[n] != who || m.block - m.used[n] > 2) {
        m.dsp[n].start();
        if (m.owner[n] && m.owner[n] != who) m.lost = 1;
        m.owner[n] = who;
    }
    m.used[n] = m.block;
    m.voices++;
    alignas(16) float x[esnd::kBlock];
    swap_in(samples, x);
    esnd::VoiceDsp& v = m.dsp[n];
    v.run(x, c.dsp, role == kExhaust, c.need & bit ? esnd::kAll : esnd::kColourOnly, 1.f, c.tone_now);
    if (v.level > m.loudest_next) m.loudest_next = v.level;
    if (v.level > (c.near_now ? 0.045f : 0.07f) * m.loudest) c.near_next = true;   // within some 25 dB of the loudest engine
    if (v.level > 0.f) swap_out(x, samples);
    m.cycles += cycles_now() - t0;
}

// For the menu and the launcher: whether this copy of the game has all it takes.
extern "C" int gt5_enginesound_found(void) { return s_found; }

namespace {
void loaded()
{
    switch (gt5_find_release()) {
    case GT5_REL_EU100:
    case GT5_REL_AS100: s_rel = &kRel100; break;
    case GT5_REL_AS201: s_rel = &kRel201; break;
    case GT5_REL_211:
    case GT5_REL_217:
    case GT5_REL_JP211: s_rel = &kRel211; break;
    default: return;
    }
    const auto vt = [](const char* n) { const uint32_t v = gt5_find_vtable(n); return v ? v + 8 : 0; };
    s_vt_source = vt("N6PDIEXT5SOUND15SoundSourceImplE");
    s_vt_voice = vt("N6PDIEXT5SOUND13EsgxCrossFadeE");
    s_vt_generator = vt("N6PDIEXT5SOUND20EngineSoundGeneratorE");
    s_found = s_vt_source && s_vt_voice && s_vt_generator && gt5_ppu_hook_in_build("car_sound", nullptr, nullptr) &&
              gt5_ppu_hook_in_build("sound_source", nullptr, nullptr);
    if (!s_found && gt5_setting_int("GT5_ENGINE_SOUND", 0))
        fprintf(stderr, "[engine] engine sounds are off: this version of the game is built differently\n");
    read_setting();
}
struct AtStart { AtStart() { ps3_on_loaded(loaded); } } s_at_start;
}  // namespace
#endif
