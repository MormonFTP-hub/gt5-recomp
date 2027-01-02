// gt5_damage.cpp - damage: dents and loose parts (GT5_DAMAGE: 1 more, 2 a lot) and damage that slows the car (GT5_DAMAGE_CAR: light, strong).
//
// The game dents every car in every race already, but its numbers leave little to see, and a bumper or a bonnet hardly ever comes loose.
//   dents   one set of numbers for all cars (gt5_damage.h), read at every hit: changed here, they act at once.
//   parts   each is hung on as a car is made, by one function of the game (wrap:part_hang in src/native/ppu_natives.txt): r3 the car's
//           parts, r4 which, r5 its name in the car's model, r6 1 = a door, r9 1 = it may fall off, r10 a second name, f1 how strongly, f2
//           how likely it comes loose. So a change acts from the next race on. What came loose or fell off is written into the replay.
//   slower  from 2.01 on the game can bend a wheel and weaken the engine; a race's numbers say how much, and nearly every race says
//           "not at all". Only races against the computer; a race that asks for damage itself keeps its own, and so do rooms, trials and
//           licence tests. 1.00 has nothing like it: there it is ours (gt5_bent.h), with the hooks the tyres and Hard mode have as well. A
//           hit is seen in the car's own speed (hook:tyre_step, once a step for every car); a bent wheel is a wheel whose slip angle is
//           a little more (hook:tyre_grip, put back after the step), so the car pulls and the wheel feels it; the engine is hook:engine_torque.
//
// Log: [damage] dents and parts: more | a lot | the game's; [damage] this race: the cars suffer (light | strong);
//      [damage] hit: wheels .. .. .. .. degrees, NN % of the power gone; [damage] whole again (it stood in the pits | ..)
#include "gt5_bent.h"
#include "gt5_damage.h"
#include "gt5_find.h"
#include "gt5_rewind.h"
#include "ppu_context.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <type_traits>

extern "C" uint8_t* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" int gt5_event_mode(void);                                                // gt5_hardmode.cpp: 0 a single race, 4 a career race, others trials; -1 not known
extern "C" int gt5_race_hands(void);                                                // gt5_autopilot.cpp: 1 the player has the car, 0 the game, -1 not known
extern "C" void gt5_telemetry_refresh_soon(void);
extern "C" void gt5_menu_notice(int id, const char* en, const char* zh, unsigned ms);
extern "C" int gt5_setting_int(const char* key, int def);
extern "C" int gt5_setting_bool(const char* key, int def);
extern "C" size_t gt5_setting_str(const char* key, char* out, size_t n);
extern "C" void gt5_settings_on_change(const char* key, void (*fn)(const char* key, const char* old_value, const char* new_value, void* user), void* user);

namespace {

struct Where { int rel; uint32_t numbers; bool suffers; };
constexpr Where kWhere[] = {
    {GT5_REL_EU100, 0x018F02F8, false}, {GT5_REL_AS100, 0x018F02F8, false}, {GT5_REL_AS201, 0x01A8D474, true},
    {GT5_REL_211, 0x017E3138, true},    {GT5_REL_JP211, 0x017E3138, true},  {GT5_REL_217, 0x017E3138, true},
};
const Where* where()
{
    static const Where* const w = [] {
        const int rel = gt5_find_release();
        for (const Where& x : kWhere) if (x.rel == rel) return &x;
        return (const Where*)nullptr;
    }();
    return w;
}

int wanted()
{
    const int n = gt5_setting_int("GT5_DAMAGE", 0);
    return n < 0 ? 0 : n > gt5dmg::kMost ? gt5dmg::kMost : n;
}
int suffering()
{
    char v[16] = "";
    gt5_setting_str("GT5_DAMAGE_CAR", v, sizeof v);
    return !strcmp(v, "light") ? 1 : !strcmp(v, "strong") ? 2 : 0;
}

int s_now;      // the level the game's numbers are at

// The game writes its numbers once as it starts, before the first car: from then on they are there to be changed.
void dents()
{
    const int n = wanted();
    if (n == s_now || !where()) return;
    uint8_t* const p = vm_base + where()->numbers;
    if (!gt5dmg::ours(p)) return;                 // too early, or not what we take it for: left as it is
    gt5dmg::put(p, n);
    s_now = n;
    static const char* const kSay[] = {"the game's", "more", "a lot"};
    fprintf(stderr, "[damage] dents and parts: %s\n", kSay[n]);
    fflush(stderr);
}
void changed(const char*, const char*, const char*, void*) { dents(); }

// ---- cars that suffer, for the games that don't know it (gt5_bent.h) ------------------------------------------------------------------------
uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
float rdf(uint32_t ea) { return gt5dmg::rdf(vm_base + ea); }
bool plain(uint32_t ea) { return ea >= 0x00010000u && ea < 0xE0000000u; }

// In a car's physics state (1.00): place, the axis along the car, speed over the ground; a wheel's block and its slip angle; the engine's state.
constexpr uint32_t kPlace = 0x10, kAxis = 0x1C, kSpeed = 0x7CC, kStepLasts = 0x5C8, kWheel = 0x70, kNext = 0x14C, kSlip = 0x58, kEngine = 0x5A0;

struct Mine {                                       // a car of this race
    uint32_t p;
    gt5bent::Car car;
    float was[4], put[4];                           // the slip angles as the game (and the tyres) had them, and as we left them
    uint8_t set[4];
};
Mine s_cars[32];
std::atomic<int> s_how{0};                          // this race: 0 not, 1 light, 2 strong
std::atomic<uint32_t> s_me{0};                      // the player's car, by gt5_telemetry.cpp
std::atomic<int64_t> s_me_ms{0};
int64_t now_ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

bool own_found()
{
    static const bool built = where() && !where()->suffers && gt5_ppu_hook_in_build("tyre_grip", nullptr, nullptr) && gt5_ppu_hook_in_build("tyre_step", nullptr, nullptr) &&
                              gt5_ppu_hook_in_build("engine_torque", nullptr, nullptr) && gt5_ppu_hook_in_build("race_live", nullptr, nullptr);
    return built;
}
Mine* of(uint32_t p, bool make)
{
    for (Mine& m : s_cars) {
        if (m.p == p) return &m;
        if (m.p) continue;
        if (!make) return nullptr;
        m = Mine();
        m.p = p;
        return &m;
    }
    return nullptr;
}
int s_told;                                         // lines about the others in this race: a full field in a narrow bend would fill the log
void none() { for (Mine& m : s_cars) m = Mine(); s_told = 0; }

void say(const Mine& m, gt5bent::What what, bool mine)
{
    if (!mine && ++s_told > 60) return;
    if (what == gt5bent::HURT) {
        const float d = 57.29578f;
        fprintf(stderr, "[damage] %shit: wheels %.1f %.1f %.1f %.1f degrees, %.0f %% of the power gone\n", mine ? "your car is " : "", m.car.bend[0] * d, m.car.bend[1] * d, m.car.bend[2] * d,
                m.car.bend[3] * d, m.car.engine * 100.0f);
        if (mine) gt5_menu_notice(2 /* GT5_NOTICE_HUD */, "Wheel and engine damaged", "车轮和发动机受损", 3000);
    } else {
        fprintf(stderr, "[damage] %swhole again (%s)\n", mine ? "your car is " : "", what == gt5bent::PITS ? "it stood in the pits" : what == gt5bent::WHOLE ? "it wore off" : "it was put somewhere else");
        if (mine) gt5_menu_notice(2, "Damage repaired", "损伤已修复", 2500);
    }
}

// [rewind] What the cars went through goes back with the race, and into a race that is saved.
struct Kept { Mine car[32]; };
static_assert(std::is_trivially_copyable<Kept>::value, "only numbers");
void keep(void* to) { memcpy(to, s_cars, sizeof(Kept)); }
void put_back(const void* from) { memcpy((void*)s_cars, from, sizeof(Kept)); }
void moves(void* kept, uint32_t (*to)(uint32_t))
{
    Kept& k = *(Kept*)kept;
    int n = 0;
    for (const Mine& m : k.car) if (const uint32_t p = m.p ? to(m.p) : 0) { Mine x = m; x.p = p; k.car[n++] = x; }
    for (; n < 32; n++) k.car[n] = Mine();
}

void car_changed(const char*, const char*, const char*, void*) { gt5_telemetry_refresh_soon(); }
void loaded()
{
    gt5_settings_on_change("GT5_DAMAGE", changed, nullptr);
    if (!own_found()) return;
    gt5_settings_on_change("GT5_DAMAGE_CAR", car_changed, nullptr);
    if (gt5_rewind_part("damage", sizeof(Kept), keep, put_back)) gt5_rewind_part_moves("damage", moves);
}

}  // namespace

static const int s_loaded = (ps3_on_loaded(loaded), 0);

// wrap:part_hang in src/native/ppu_natives.txt: a part is about to be hung on a car.
extern "C" int gt5_pre_part_hang(ppu_context* ctx)
{
    dents();
    const int n = wanted();
    if (n > 0) {
        const gt5dmg::Hold h = gt5dmg::held(n, (uint32_t)ctx->gpr[6] != 0, {(float)ctx->fpr[1], (float)ctx->fpr[2], (uint32_t)ctx->gpr[9] != 0});
        ctx->fpr[1] = h.strong;
        ctx->fpr[2] = h.loose;
        ctx->gpr[9] = h.fall ? 1 : 0;
    }
    return 0;
}
extern "C" void gt5_hook_part_hang(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}

// From gt5_rain.cpp's gt5_pre_race_live: a race is about to be set up from these numbers (type at +4: 0 a race, 1 .. 4 trials; +0x48 online).
extern "C" void gt5_damage_race(uint8_t* d)
{
    const int how = suffering();
    if (own_found()) { none(); s_how.store(0, std::memory_order_relaxed); }
    if (!how || !where() || !(where()->suffers || own_found())) return;
    if (d[4] || d[5] || d[0x48] || gt5_setting_bool("GT5_LAN", 0)) return;
    if (const int mode = gt5_event_mode(); mode > 0 && mode != 4) return;              // licence tests and special events are races to the game as well
    if (!where()->suffers) {
        s_how.store(how, std::memory_order_relaxed);
        fprintf(stderr, "[damage] this race: the cars suffer (%s)\n", how == 1 ? "light" : "strong");
        fflush(stderr);
        return;
    }
    uint32_t w;
    memcpy(&w, d + gt5dmg::kSuffers, 4);
    const uint32_t was = __builtin_bswap32(w), now = gt5dmg::suffers(was, how);
    if (now == was) return;
    w = __builtin_bswap32(now);
    memcpy(d + gt5dmg::kSuffers, &w, 4);
    fprintf(stderr, "[damage] this race: the cars suffer (%s)\n", how == 1 ? "light" : "strong");
    fflush(stderr);
}

// From gt5_tyres.cpp's two hooks (r3: a car's step context, +8 its physics state, +16 where its wheels touch) and gt5_chat.cpp's one.
// before: what was put into the slip angles comes out again, so that nobody else takes it for the game's.
extern "C" void gt5_damage_before(uint32_t ctx)
{
    if (!s_how.load(std::memory_order_relaxed) || !plain(ctx)) return;
    Mine* const m = of(rd32(ctx + 8), false);
    if (!m) return;
    for (int i = 0; i < 4; i++) {
        if (!m->set[i]) continue;
        m->set[i] = 0;
        uint8_t* const at = vm_base + m->p + kWheel + kNext * (uint32_t)i + kSlip;
        if (gt5dmg::rdf(at) == m->put[i]) gt5dmg::wrf(at, m->was[i]);
    }
}
// after the grip is set up, the forces come next: a bent wheel points elsewhere.
extern "C" void gt5_damage_bend(uint32_t ctx)
{
    const int how = s_how.load(std::memory_order_relaxed);
    if (!how || !plain(ctx)) return;
    Mine* const m = of(rd32(ctx + 8), false);
    if (!m || !m->car.hurt()) return;
    const float v = hypotf(m->car.speed[0], m->car.speed[1]);
    for (int i = 0; i < 4; i++) {
        const float t = m->car.toe(i, v, how);
        if (t == 0.0f) continue;
        uint8_t* const at = vm_base + m->p + kWheel + kNext * (uint32_t)i + kSlip;
        const float a = gt5dmg::rdf(at);
        if (!(a > -1.5f && a < 1.5f)) continue;
        m->was[i] = a; m->put[i] = a + t; m->set[i] = 1;
        gt5dmg::wrf(at, m->put[i]);
    }
}
extern "C" void gt5_damage_step(uint32_t ctx)
{
    const int how = s_how.load(std::memory_order_relaxed);
    if (!how || !plain(ctx)) return;
    const uint32_t p = rd32(ctx + 8), touch = rd32(ctx + 16);
    if (!plain(p) || vm_base[p + 3] == 4 || vm_base[p + 3] == 5) return;         // played back, a ghost
    Mine* const m = of(p, true);
    if (!m) return;
    gt5bent::In n;
    n.dt = rdf(p + kStepLasts);
    if (!(n.dt > 0.001f && n.dt < 0.1f)) n.dt = 1.0f / 60.0f;
    for (uint32_t k = 0; k < 2; k++) { n.place[k] = rdf(p + kPlace + 4 * k); n.speed[k] = rdf(p + kSpeed + 4 * k); n.axis[k] = rdf(p + kAxis + 4 * k); }
    if (!(fabsf(n.place[0]) < 1e5f && fabsf(n.place[1]) < 1e5f)) return;
    n.wheels = plain(touch);
    for (uint32_t i = 0; i < 4 && n.wheels; i++) {
        for (uint32_t k = 0; k < 2; k++) n.wheel[i][k] = rdf(touch + 0x60 * i + 0x1C + 4 * k);
        n.wheels = hypotf(n.wheel[i][0] - n.place[0], n.wheel[i][1] - n.place[1]) < 5.0f;         // one in the air may still have its last place
    }
    const bool mine = p == s_me.load(std::memory_order_relaxed) && now_ms() - s_me_ms.load(std::memory_order_relaxed) < 1000;
    n.service = !mine || gt5_race_hands() != 1;                                  // the player who only stands beside the road isn't in the pits
    if (const float far = mine ? m->car.further(n) : 0.0f) {
        static int told;
        if (told++ < 40) fprintf(stderr, "[damage] your car was put %.1f m further, at %.1f m/s before and %.1f after: %s\n", far, hypotf(m->car.speed[0], m->car.speed[1]),
                                 hypotf(n.speed[0], n.speed[1]), n.service ? "a new start" : "you drive, it stays as it is");
    }
    if (const gt5bent::What what = m->car.step(n, how)) say(*m, what, mine);
}
extern "C" float gt5_damage_engine(uint32_t state)
{
    const int how = s_how.load(std::memory_order_relaxed);
    if (!how || !state) return 1.0f;
    const Mine* const m = of(state - kEngine, false);
    return m ? m->car.power(how) : 1.0f;
}
extern "C" int gt5_damage_wants_me(void) { return own_found() && suffering() ? 1 : 0; }
extern "C" void gt5_damage_take(uint32_t phys)
{
    s_me.store(phys, std::memory_order_relaxed);
    s_me_ms.store(now_ms(), std::memory_order_relaxed);
}

extern "C" int gt5_damage_found(void) { return where() && gt5_ppu_hook_in_build("part_hang", nullptr, nullptr) != 0; }
extern "C" int gt5_damage_car_found(void) { return where() && ((where()->suffers && gt5_ppu_hook_in_build("race_live", nullptr, nullptr) != 0) || own_found()); }
