// test_racefacts.cpp - the numbers the port goes by in a race, against the game's own code, for each release of the game:
//   where the saved race and the rewind find what has no name of its own (gt5_racesave.cpp kWhere, gt5_rewind_game.h kRel): for each number one
//     place in the code that reads or makes that very thing, the same instruction of the same function in every release;
//   the table of the heap's sizes, and the names of the classes that are the race (kRules);
//   the word that says whether a race's cars are loaded with their cabins (gt5_racecars.cpp), and what Hard mode and the cars' names go by.
// Build: clang++ -std=c++20 -I../src -I<runtime>/runtime/ppu test_racefacts.cpp ../src/gt5_find.cpp
// Run: test_racefacts EBOOT.elf. Exit 0 = all right.
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <string_view>
static std::string g_build = "build";
#define GT5_RACESAVE_BUILD g_build
#include "../src/gt5_racesave.cpp"
#include "gt5_find.h"
namespace cars_of_a_race {
#include "../src/gt5_racecars.cpp"
}

// ---- the rest of the port, which has no part in this ----
extern "C" {
uint8_t* vm_base;
volatile unsigned g_gt5_settings_gen;
int (*volatile g_ps3_gpu_lost_save)(void);
int gt5_setting_bool(const char*, int d) { return d; }
double gt5_setting_float(const char*, double d) { return d; }
void gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*) {}
void ps3_on_loaded(void (*)(void)) {}
void gt5_menu_notice(int, const char*, const char*, unsigned) {}
int gt5_ppu_hook_in_build(const char*, unsigned*, int*) { return 1; }
uint32_t gt5_main_heap(void) { return 0; }
uint32_t gt5_telemetry_org(void) { return 0; }
int gt5_telemetry_places(float*, int) { return 0; }
int gt5_event_mode(void) { return 0; }
int gt5_hardcore_wanted(void) { return 0; }
int gt5_race_hands(void) { return 0; }
float gt5_wet_line(void) { return 0; }
int gt5_drivers_here(void) { return 1; }
int ppu_lwmutex_known(uint32_t) { return 0; }
void gt5_guest_write(uint32_t, const void*, uint32_t) {}
const char* cellGame_get_title_id(void) { return ""; }
void gt5_passcard_race_enter(ppu_context*, uint32_t) {}
void gt5_tyres_race_enter(ppu_context*) {}
void gt5_grip_race_enter(ppu_context*) {}
void gt5_rewind_jump(uint32_t, int) {}
}
namespace gt5rw { uint32_t heap_sizes() { return 0; } bool part_back(const PartBytes&, uint32_t (*)(uint32_t)) { return false; } std::vector<PartBytes> parts_now() { return {}; } }

static int wrong, asked;
static void is(const char* what, long long got, long long want)
{
    asked++;
    if (got == want) return;
    wrong++;
    printf("WRONG %s: %llX, not %llX\n", what, got, want);
}

// Where the code says it: Europe 1.00, Asia 1.00, Asia 2.01, 2.11, 2.17. 0: that release has no such thing.
enum { EU1, AS1, AS2, E11, E17 };
struct Say { const char* what; uint32_t Where::* number; uint32_t at[5]; };
static const Say kSays[] = {
    {"clock: the race's time",             &Where::clock,   {0x4030A8, 0x4030AC, 0x46DBA0, 0x38D910, 0x38E2F4}},
    {"began: when it began",               &Where::began,   {0x3FF4D0, 0x3FF4D4, 0x467D90, 0x388068, 0x388794}},
    {"order: the places",                  &Where::order,   {0x3FC974, 0x3FC978, 0x464A04, 0x3853DC, 0x385B08}},
    {"over: how many have finished",       &Where::over,    {0x3FCE60, 0x3FCE64, 0x464F8C, 0x385774, 0x385EA0}},
    {"count: the cars",                    &Where::count,   {0x3F74B8, 0x3F74BC, 0x45EF2C, 0x380B74, 0x3812A0}},
    {"entries: the list of them",          &Where::entries, {0x3F74DC, 0x3F74E0, 0x45EF50, 0x380B98, 0x3812C4}},
    {"start: when a car's lap began",      &Where::start,   {0x41AE40, 0x41AE44, 0x499B14, 0x3B6B48, 0x3B7570}},
    {"sheet: what a car came in with",     &Where::sheet,   {0x419BA4, 0x419BA8, 0x498874, 0x3B566C, 0x3B6094}},
    {"list: a car's short list",           &Where::list,    {0x41AFD0, 0x41AFD4, 0, 0, 0}},
    {"times: the race's moments",          &Where::times,   {0x3F5174, 0x3F5178, 0x45C698, 0x37E5C8, 0x37ECF4}},
    {"temps: made with the race",          &Where::temps,   {0x404CBC, 0x404CC0, 0x46F754, 0x38F3B8, 0x38FD9C}},
    {"weather: made with the race",        &Where::weather, {0x411EA0, 0x411EA4, 0x47F2DC, 0x39BAAC, 0x39C4D4}},
    {"car: the motion of one, in a list",  &Where::car,     {0x560C00, 0x560C04, 0x5F4924, 0x4C0754, 0x4C2328}},
    {"setup: the race's numbers, made",    &Where::setup,   {0x3EFA50, 0x3EFA54, 0x454D68, 0x37B584, 0x37BCB0}},
    {"setup: and copied",                  &Where::setup,   {0x3EFFE4, 0x3EFFE8, 0x4552FC, 0x37BB10, 0x37C23C}},
    {"ai: the computer drivers",           &Where::ai,      {0x380D44, 0x380D48, 0x3EAD28, 0x313B3C, 0x314240}},
    {"own: a driver's second piece",       &Where::own,     {0x2C3784, 0x2C3788, 0x318D5C, 0x274DAC, 0x274F0C}},
};
// Those of the manager: how far behind its drivers the next list is. And the rewind's: who plays a replay, the clock of the day.
static const uint32_t kNext[5] = {0x38108C, 0x381090, 0x3EB070, 0x31401C, 0x314720};
static const uint32_t kReplay[5] = {0x3F7658, 0x3F765C, 0x45F0F8, 0x380D1C, 0x381448}, kClock[5] = {0x3FF648, 0x3FF64C, 0x467F10, 0x3881EC, 0x388918};

// What is the same in every release (gt5_hardmode.cpp, gt5_telemetry.cpp): in a car's motion the engine's state; an entry of the list a race is
// made from; in a car's numbers the car's own, 64 bits (the code that asks for it this way came with 2.01).
struct Same { const char* what; uint32_t number, at[5]; };
static const Same kSame[] = {
    {"an engine's state",       0x5A0, {0x555B74, 0x555B78, 0x5E9170, 0x4B40EC, 0x4B5CC0}},
    {"an entry to come",        0xD8,  {0x163D04, 0x163D08, 0x185830, 0x16AC44, 0x16AD20}},
    {"which car it is",         0x88,  {0, 0, 0x36A8D4, 0x2B5278, 0x2B50F8}},
};

struct Look : Mem { bool ok(uint32_t ea, uint32_t n) const { return ea >= gt5rw::kImgLo && ea < gt5rw::kImgHi - n; } };

int main(int argc, char** argv)
{
    std::vector<uint8_t> d, memory(0x08000000);
    FILE* f = argc > 1 ? fopen(argv[1], "rb") : nullptr;
    if (!f) { printf("test_racefacts EBOOT.elf\n"); return 1; }
    fseek(f, 0, SEEK_END); d.resize((size_t)ftell(f)); fseek(f, 0, SEEK_SET);
    const bool whole = fread(d.data(), 1, d.size(), f) == d.size();
    fclose(f);
    if (!whole) return 1;
    vm_base = memory.data();
    const auto be = [&](size_t at, int n) { uint64_t v = 0; for (int i = 0; i < n; i++) v = v << 8 | d[at + (size_t)i]; return v; };
    for (uint64_t i = 0, n = be(0x38, 2); i < n; i++) {
        const size_t p = (size_t)(be(0x20, 8) + i * be(0x36, 2));
        const uint64_t off = be(p + 8, 8), va = be(p + 16, 8), sz = be(p + 32, 8);
        if (be(p, 4) == 1 && va + sz <= 0x02000000) memcpy(vm_base + va, &d[off], sz);
    }
    const int rel = gt5_find_release(), k = rel == GT5_REL_EU100 ? EU1 : rel == GT5_REL_AS100 ? AS1 : rel == GT5_REL_AS201 ? AS2 : rel == GT5_REL_211 ? E11 : rel == GT5_REL_217 ? E17 : -1;
    printf("%s\n", gt5_find_release_name());
    const Where* w = nullptr;
    for (const Where& x : kWhere) if (x.rel == rel) w = &x;
    is("the saved race knows this release", w != nullptr, 1);
    if (!w || k < 0) { printf("%d wrong\n", wrong); return 1; }
    const auto number = [](uint32_t ea) { const uint32_t i = gt5_find_rd32(ea), op = i >> 26; return op == 58 || op == 62 ? i & 0xFFFC : op == 7 || op == 14 || (op >= 32 && op < 56) ? i & 0xFFFF : 0x10000u; };
    for (const Say& s : kSays) is(s.what, w->*s.number, s.at[k] ? number(s.at[k]) : 0);
    for (const Same& s : kSame) if (s.at[k]) is(s.what, s.number, number(s.at[k]));
    is("who of them drives", in_manager()[1], number(kNext[k]));
    const gt5rw::Rel* r = nullptr;
    for (const gt5rw::Rel& x : gt5rw::kRel) if (x.rel == rel) r = &x;
    is("the rewind knows this release", r != nullptr, 1);
    if (r) { is("the same clock", r->clock, w->clock); is("who plays a replay", r->replay, number(kReplay[k])); is("the clock of the day", r->day, number(kClock[k])); }

    // The heap's table of sizes stands once in the program.
    const gt5_find_segs* const g = gt5_find_segments();
    const uint32_t lo = gt5rw::kImgLo, hi = std::max(g->code_hi, g->data_hi);
    is("the table of sizes", Heap<Look>::find_sizes(Look(), lo, hi) != 0, 1);

    // The classes' names: each rule meets at least one that begins like that.
    const std::string_view all((const char*)vm_base + lo, hi - lo);
    for (const gt5rw::Rule& rule : gt5rw::kRules) {
        size_t at = all.find(rule.name);
        while (at != all.npos && at && (isalnum((uint8_t)all[at - 1]) || all[at - 1] == '_')) at = all.find(rule.name, at + 1);      // (the end of a longer one)
        is(rule.name, at != all.npos, 1);
    }

    // One place that asks whether the cabins are loaded, inside the function the switch hangs on.
    static const uint32_t kEnter[5] = {0x00168FA8, 0x00168FAC, 0x0018D654, 0x0016FAF4, 0x0016FC44}, kAsks[5] = {0xA24, 0xA24, 0xA20, 0xA2C, 0xA2C};
    const uint32_t reader = cars_of_a_race::find_interior_reader();
    is("the cabins' word is found", reader != 0, 1);
    if (reader) { is("in the right function", reader > kEnter[k] && reader - kEnter[k] < 0x800, 1); is("and is the right one", gt5_find_rd32(reader + 4) & 0xFFFF, kAsks[k]); }
    printf("%d asked, %d wrong\n", asked, wrong);
    return wrong ? 1 : 0;
}
