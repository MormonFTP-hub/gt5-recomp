// test_rain.cpp - Rain on any track (src/gt5_rain.cpp) on made-up races, without the game: the numbers GT5's own "it rains" writes
// (its function, run on the same bytes in all five releases, gave the ones below), nothing else of the race changed, and the races
// that are left alone.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "ppu_context.h"

extern "C" uint8_t* vm_base;
uint8_t* vm_base;
static const char* s_set = "";
extern "C" size_t gt5_setting_str(const char* key, char* out, size_t n) { snprintf(out, n, "%s", strcmp(key, "GT5_RAIN") ? "?" : s_set); return strlen(out); }
extern "C" int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
static int s_saved = -1;                     // a saved race's byte of the road, -1: none waits
extern "C" int gt5_racesave_weather(uint8_t* d) { if (s_saved < 0) return 0; d[0xA7] = (uint8_t)s_saved; return 1; }
extern "C" void gt5_damage_race(uint8_t*) {}
extern "C" void gt5_hard_online(void) {}
extern "C" int gt5_pre_race_live(ppu_context* ctx);
static int s_may = -1;                       // what gt5_wet.cpp was told
static float s_water;                        // and how wet the road is to begin
extern "C" void gt5_wet_race(int may_rain, float water) { s_may = may_rain; s_water = water; }

static const uint32_t kHandle = 0x20000, kRace = 0x21000;
static int s_wrong;
static void check(const char* what, bool ok) { printf("%s %s\n", ok ? "right" : "WRONG", what); s_wrong += !ok; }
static void put64(uint32_t at, uint64_t v) { for (int i = 0; i < 8; i++) vm_base[at + i] = (uint8_t)(v >> (56 - 8 * i)); }
static uint64_t get64(uint32_t at) { uint64_t v = 0; for (int i = 0; i < 8; i++) v = v << 8 | vm_base[at + i]; return v; }

// A race with the given type, online or not, and weather flags; -> how many bytes outside the weather's changed (-1: the game's own function would not run).
static int start(int type, int online, uint32_t flags, const char* set)
{
    memset(vm_base + kRace, 0x11, 0x400);
    vm_base[kHandle] = 0; vm_base[kHandle + 1] = 2; vm_base[kHandle + 2] = 0x10; vm_base[kHandle + 3] = 0;
    vm_base[kRace + 4] = 0; vm_base[kRace + 5] = (uint8_t)type; vm_base[kRace + 0x48] = (uint8_t)online;
    put64(kRace + 0xA0, 0x1111111111111181u); put64(kRace + 0xA8, ~0ull); put64(kRace + 0xB0, 0x1234567800000000u | flags);
    static uint8_t was[0x400];
    memcpy(was, vm_base + kRace, sizeof was);
    static ppu_context c;
    memset(&c, 0, sizeof c);
    c.gpr[3] = 0x30000; c.gpr[4] = kHandle;
    s_set = set;
    if (gt5_pre_race_live(&c)) return -1;
    int n = 0;
    for (int i = 0; i < (int)sizeof was; i++) n += was[i] != vm_base[kRace + i] && !(i >= 0xA7 && i < 0xB0) && i != 0xB4;
    return n;
}

int main()
{
    vm_base = (uint8_t*)calloc(1, 4u << 20);
    const uint32_t dry = 0xF7FFFFFFu;           // every flag but "not by the four points"
    check("rain: nothing but the weather changes", start(0, 0, dry, "rain") == 0 && s_may == 1 && s_water == 0.9f);
    check("rain: as GT5's own function writes it", get64(kRace + 0xA0) == 0x11111111111111D2u && get64(kRace + 0xA8) == 0x40B403C078861861u && get64(kRace + 0xB0) == 0x1234567827FFFFFFu);
    start(0, 0, 0x8C643F33u, "rain");
    check("rain: from the numbers a new race has", get64(kRace + 0xB0) == 0x1234567824643F33u);
    check("changing: nothing but the weather changes", start(0, 0, 0x8C643F33u, "changing") == 0 && s_water < 0.0f);
    check("changing: rain allowed, no snow, by chance, a dry road", get64(kRace + 0xB0) == 0x123456782C643F33u && get64(kRace + 0xA8) == 0x40B403C078000000u && vm_base[kRace + 0xA7] == 0);
    check("dry: nothing but the weather changes", start(0, 0, 0x2C643F33u, "dry") == 0 && s_may == 0 && s_water == 0.0f);
    check("dry: as GT5's own function writes it, and no water at the start", get64(kRace + 0xA0) == 0x1111111111111189u && get64(kRace + 0xA8) == 0x40B403C0787DF7DFu && get64(kRace + 0xB0) == 0x12345678A4643F33u);
    const auto left = [](const char* what) { check(what, get64(kRace + 0xA8) == ~0ull && vm_base[kRace + 0xA7] == 0x81); };
    start(0, 0, dry, "");              left("not set: the game's own weather");
    check("not set: the road is told, too", s_may == 0 && s_water < 0.0f);
    start(0, 0, dry, "on");            left("another word: the game's own weather");
    start(0, 1, dry, "rain");          left("online: left alone");
    start(0, 0, 0x2C643F33u, "rain");  left("a race with rain of its own: left alone");
    start(1, 0, dry, "rain");          left("a time trial: left alone");
    start(0, 0, dry, "dry");           left("dry, and it is: left alone");
    start(0, 1, 0x2C643F33u, "dry");   left("dry, online: left alone");
    start(1, 0, 0x2C643F33u, "dry");   left("dry, a time trial: left alone");
    start(2, 0, dry, "rain");          left("a drift trial: left alone");
    start(4, 0, dry, "rain");          left("overtaking: left alone");
    start(3, 0, dry, "rain");          left("a demonstration: left alone");
    s_saved = 0x82 | 10 << 3; start(0, 0, 0x8C643F33u, "dry");  check("a race saved in the rain goes on wet, whatever is set now", s_water == 0.9f);
    s_saved = 0x81 | 1 << 3; start(0, 0, dry, "rain");          check("one saved dry goes on dry", s_water == 0.0f);
    s_saved = 0x80; start(0, 0, dry, "rain");                   check("one that doesn't say: as the game has it", s_water < 0.0f);
    s_saved = -1;
    static ppu_context c;
    memset(&c, 0, sizeof c);
    s_set = "rain";
    s_may = -1;
    c.gpr[4] = 0;          check("no numbers at all", gt5_pre_race_live(&c) == 0);
    memset(vm_base + kHandle, 0, 4);
    c.gpr[4] = kHandle;    check("numbers that lead nowhere", gt5_pre_race_live(&c) == 0 && s_may == -1);
    printf("%d wrong\n", s_wrong);
    return s_wrong != 0;
}
