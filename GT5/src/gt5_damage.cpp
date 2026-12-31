// gt5_damage.cpp - damage: dents and loose parts (GT5_DAMAGE: 1 more, 2 a lot) and damage that slows the car (GT5_DAMAGE_CAR: light, strong).
//
// The game dents every car in every race already, but its numbers leave little to see, and a bumper or a bonnet hardly ever comes loose.
//   dents   one set of numbers for all cars (gt5_damage.h), read at every hit: changed here, they act at once.
//   parts   each is hung on as a car is made, by one function of the game (wrap:part_hang in src/native/ppu_natives.txt): r3 the car's
//           parts, r4 which, r5 its name in the car's model, r6 1 = a door, r9 1 = it may fall off, r10 a second name, f1 how strongly, f2
//           how likely it comes loose. So a change acts from the next race on. What came loose or fell off is written into the replay.
//   slower  from 2.01 on the game can bend a wheel and weaken the engine; a race's numbers say how much, and nearly every race says
//           "not at all". Only races against the computer; a race that asks for damage itself keeps its own, and so do rooms, trials and
//           licence tests. 1.00 has nothing like it.
//
// Log: [damage] dents and parts: more | a lot | the game's; [damage] this race: the cars suffer (light | strong)
#include "gt5_damage.h"
#include "gt5_find.h"
#include "ppu_context.h"

#include <cstdio>
#include <cstring>

extern "C" uint8_t* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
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
void loaded() { gt5_settings_on_change("GT5_DAMAGE", changed, nullptr); }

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
    if (!how || !where() || !where()->suffers) return;
    if (d[4] || d[5] || d[0x48] || gt5_setting_bool("GT5_LAN", 0)) return;
    uint32_t w;
    memcpy(&w, d + gt5dmg::kSuffers, 4);
    const uint32_t was = __builtin_bswap32(w), now = gt5dmg::suffers(was, how);
    if (now == was) return;
    w = __builtin_bswap32(now);
    memcpy(d + gt5dmg::kSuffers, &w, 4);
    fprintf(stderr, "[damage] this race: the cars suffer (%s)\n", how == 1 ? "light" : "strong");
    fflush(stderr);
}

extern "C" int gt5_damage_found(void) { return where() && gt5_ppu_hook_in_build("part_hang", nullptr, nullptr) != 0; }
extern "C" int gt5_damage_car_found(void) { return where() && where()->suffers && gt5_ppu_hook_in_build("race_live", nullptr, nullptr) != 0; }
