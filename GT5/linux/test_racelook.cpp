// test_racelook.cpp - what the port reads of a race (src/gt5_telemetry.cpp) against the game's own answers, for each release of the game.
// The reader's search runs on the game's executable; then races are made up in memory, and the game's own functions (ppc_run.h) and the reader
// are asked the same: laps, times, places, how many cars, which is a ghost, what kind of race.
// Build: clang++ -std=c++20 -I../src -I<runtime>/runtime/ppu -I<runtime>/runtime/spu -I<runtime>/include -I<runtime>/libs/video
//        -I<runtime>/runtime/memory -I<runtime> test_racelook.cpp test_function_table.c ../src/gt5_find.cpp
// Run: test_racelook EBOOT.elf. Exit 0 = all right.
#include "../src/gt5_telemetry.cpp"
#include "ppc_run.h"
#ifdef _WIN32
#pragma comment(lib, "ws2_32.lib")
#endif

// ---- the rest of the port, which has no part in this ----
#define NO(f) int f(void) { return 0; }
#define NOTHING(f) void f(void) {}
extern "C" {
uint8_t* vm_base;
volatile long g_gt5_mirror_view;
PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
void (*volatile g_wheel_car_asked)(void);
void test_function_table_add(uint64_t addr, void (*func)(void*));
void ppu_register_function(uint64_t, void (*)(ppu_context*)) {}
size_t gt5_setting_str(const char*, char* b, size_t n) { if (n) *b = 0; return 0; }
int gt5_setting_bool(const char*, int d) { return d; }
int gt5_setting_int(const char*, int d) { return d; }
void gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*) {}
NO(gt5_autopilot_state) NO(gt5_bspeclight_wanted) NO(gt5_career_wanted) NO(gt5_cars_mod_changes) NO(gt5_chat_wanted) NO(gt5_classes_wanted)
NO(gt5_courselive_wanted) NO(gt5_damage_wants_me) NO(gt5_dashboard_wanted) NO(gt5_daylight_wanted) NO(gt5_discord_wanted) NO(gt5_engineer_wanted)
NO(gt5_ghostrace_wanted) NO(gt5_governor_wanted) NO(gt5_grip_now) NO(gt5_hard_wanted) NO(gt5_lapline_wanted) NO(gt5_league_wanted) NO(gt5_music_wanted)
NO(gt5_party_wanted) NO(gt5_passcard_wanted) NO(gt5_race_hands) NO(gt5_rewound_now) NO(gt5_rig_wanted) NO(gt5_rules_reads_cars)
NO(gt5_rules_reads_tyres) NO(gt5_rules_wanted) NO(gt5_spotter_wanted) NO(gt5_tyres_now) NO(gt5_tyres_wanted) NO(rsx_replay_on) NO(wheel_host_car_wanted)
NOTHING(gt5_career_poll) NOTHING(gt5_chat_frame) NOTHING(gt5_chat_start) NOTHING(gt5_dashboard_start) NOTHING(gt5_daylight_frame)
NOTHING(gt5_ghostrace_start) NOTHING(gt5_lapline_start) NOTHING(gt5_passcard_start) NOTHING(gt5_rival_start) NOTHING(gt5_rules_frame)
NOTHING(gt5_rules_start) NOTHING(gt5_spotter_start) NOTHING(gt5_ticks_wrap_for_telemetry) NOTHING(gt5_tyres_start)
int gt5_owncar_is(uint64_t) { return 0; }
int gt5_chat_car_changed(uint32_t) { return 0; }
int gt5_tyres_read(Gt5TyreShow*) { return 0; }
void gt5_tyres_take(uint32_t) {}
int gt5_rewind_part(const char*, uint32_t, void (*)(void*), void (*)(const void*)) { return 0; }
int gt5_rewind_part_moves(const char*, void (*)(void*, uint32_t (*)(uint32_t))) { return 0; }
void cellPad_drive_feel(int, int) {}
void cellPad_drive_gas(float, float, int, float) {}
void pad_drive_speed(float) {}
void pad_drive_haptics(int, float, float, float, int, const float*, const float*, const float*, const float*, float, float) {}
void wheel_host_jolt(float) {}
void wheel_host_car_speed(float) {}
void gt5_damage_take(uint32_t) {}
void gt5_hard_update(const uint32_t*, int, uint32_t) {}
void gt5_ghostrace_car(double, double, int, uint64_t, const float*) {}
void gt5_chat_update(const Gt5CarState*, const Gt5ChatRace*) {}
void gt5_classes_update(const int*, int, int, int) {}
void gt5_lapline_update(const Gt5LapNow*) {}
void gt5_passcard_update(double, const int*, int, int, const float*, const uint64_t*) {}
void gt5_rules_update(const Gt5CarState*, const Gt5ChatRace*, const Gt5RulesLook*) {}
}
void gt5_league_update(league::In&) {}
static bool ppc_enter(uint32_t, ppu_context*) { return false; }
static bool ppc_syscall(ppu_context*) { return false; }

// ---- the game's own functions ----
// a race's answers, r3 the race: is entry r4 a ghost (a byte of it, r5, unless it is), and is it one (one more function that knows it)
// its parameters', r3 a handle on them: the kind of race, is it laps (0), how many, online, ghosts, the course
struct Place { int rel; uint32_t own, ghost, kind, by, laps, online, ghosts; int stride; };
static const Place kPlaces[] = {
    {GT5_REL_EU100, 0x3FBE8C, 0x3FF394, 0x3EDAF0, 0x3EDB14, 0x3EDB28, 0x3EDBC8, 0x3EDC68, 0x530},
    {GT5_REL_AS100, 0x3FBE90, 0x3FF398, 0x3EDAF4, 0x3EDB18, 0x3EDB2C, 0x3EDBCC, 0x3EDC6C, 0x530},
    {GT5_REL_AS201, 0x463B3C, 0x467BC4, 0x452C00, 0x452C24, 0x452C38, 0x452CD8, 0x452D80, 0x600},
    {GT5_REL_211, 0x3846C0, 0x387EAC, 0x379328, 0x37934C, 0x379360, 0x3793F4, 0x37949C, 0x630},
    {GT5_REL_217, 0x384DEC, 0x3885D8, 0x379A54, 0x379A78, 0x379A8C, 0x379B20, 0x379BC8, 0x640},
};
static int s_bad, s_asked;
static void same(const char* what, long long game, long long port)
{
    s_asked++;
    if (game != port && s_bad++ < 20) printf("  WRONG %s: the game says %lld, the port %lld\n", what, game, port);
}
static void ok(bool good, const char* what) { if (!good) { s_bad++; printf("  WRONG %s\n", what); } }
static uint64_t ask(uint32_t code, uint32_t toc, uint64_t a, uint64_t b = 0, uint64_t c5 = 0)
{
    ppu_context c = ppu_context();
    c.gpr[1] = 0x07F00000u; c.gpr[2] = toc; c.lr = 0x10200; c.gpr[3] = a; c.gpr[4] = b; c.gpr[5] = c5;
    ppc_call(code, &c);
    return c.gpr[3];
}
static uint32_t s_rand = 12345;
static uint32_t rnd() { s_rand ^= s_rand << 13; s_rand ^= s_rand >> 17; s_rand ^= s_rand << 5; return s_rand; }
static void w16(uint32_t ea, uint32_t v) { vm_base[ea] = (uint8_t)(v >> 8); vm_base[ea + 1] = (uint8_t)v; }

int main(int argc, char** argv)
{
    std::vector<uint8_t> d, memory(0x08000000);
    FILE* f = argc > 1 ? fopen(argv[1], "rb") : nullptr;
    if (!f) { printf("test_racelook EBOOT.elf\n"); return 1; }
    fseek(f, 0, SEEK_END); d.resize((size_t)ftell(f)); fseek(f, 0, SEEK_SET);
    const bool all = fread(d.data(), 1, d.size(), f) == d.size();
    fclose(f);
    if (!all) return 1;
    vm_base = memory.data();
    const auto be = [&](size_t at, int n) { uint64_t v = 0; for (int i = 0; i < n; i++) v = v << 8 | d[at + (size_t)i]; return v; };
    for (uint64_t i = 0, n = be(0x38, 2); i < n; i++) {
        const size_t p = (size_t)(be(0x20, 8) + i * be(0x36, 2));
        const uint64_t off = be(p + 8, 8), va = be(p + 16, 8), sz = be(p + 32, 8);
        if (be(p, 4) == 1 && va + sz <= 0x02000000) memcpy(vm_base + va, &d[off], sz);
    }
    const Place* P = nullptr;
    for (const Place& p : kPlaces) if (p.rel == gt5_find_release()) P = &p;
    if (!P) { printf("another release\n"); return 1; }
    printf("%s\n", gt5_find_release_name());

    const uint32_t vo = find_vtable("N11GTFramework9Organizer4ImplE"), vr = find_vtable("N6GTRace16DirectRaceStatusE"), ve = find_vtable("N6GTRace21DirectRaceEntryStatusE");
    for (int slot : {22, 31}) test_function_table_add(slot_code(vo, slot), [](void*) {});      // the lifted code's list, as far as the search asks it
    find_all();
    ok(s_L != nullptr, "the car isn't found");
    ok(s_race_ok, "the race isn't found");
    ok(s_radar_ok, "where the cars stand isn't found");
    ok(s_wear_ok, "the tyres' wear isn't found");
    ok(s_stride == (uint32_t)P->stride, "the size of an entry");
    ok(s_ghost_disp != 0, "what marks a ghost isn't found");
    if (!s_L || !s_race_ok) { printf("%d wrong\n", s_bad); return 1; }

    const uint32_t R = 0x04000000, E = 0x04100000, D = 0x04200000, O = 0x04300000, H = 0x04310000, S = 0x04320000, T = 0x04330000, car = 0x05000000;
    for (int round = 0; round < 400; round++) {
        for (uint32_t ea = R; ea < 0x04340000; ea += 4) wr(ea, rnd() % 5 ? rnd() : 0);
        const int n = 1 + (int)(rnd() % 32);
        wr(O, s_vp_org); wr(O + 0xA6C, R);
        wr(R + s_L->count.disp, (uint32_t)n); wr(R + s_arr, E); wr(R + 4, D);
        wr(H, D);                                                           // a handle on the parameters
        w16(D + 4, rnd() % 5); w16(D + 8, rnd() % 3 ? 0 : 1); w16(D + 0xC, 1 + rnd() % 200);
        vm_base[D + 0x48] = rnd() % 4 == 0; vm_base[D + 0x4B] = (uint8_t)(rnd() % 4);
        const uint32_t other = s_L->order_flag ? rnd() % 2 : 0;
        if (s_L->order_flag) wr(R + s_L->order_flag, other);
        const uint32_t list = R + (other ? s_L->order_alt : s_L->order.disp);
        int at[32];
        for (int i = 0; i < n; i++) at[i] = i;
        for (int i = n - 1; i > 0; i--) { const int j = (int)(rnd() % (uint32_t)(i + 1)), t = at[i]; at[i] = at[j]; at[j] = t; }
        for (int i = 0; i < n; i++) w16(list + 2 * (uint32_t)i, (uint32_t)at[i]);
        for (int i = 0; i < n; i++) {
            const uint32_t e = E + (uint32_t)i * (uint32_t)P->stride, lr = e + s_rec;
            wr(e + kEntryVehicle, car + 0x1000 * (uint32_t)i);
            wr(lr + s_L->lap.disp, rnd() % 100);
            if (s_L->lap_rule == 1) wr(lr + s_L->lap_override.disp, rnd() % 3 ? 0 : rnd() % 100);
            else { w16(lr + s_L->lap_override.disp, rnd() % 3 ? 0 : rnd() % 100); w16(lr + 0x20, rnd() % 100); }
            for (const Field& t : {s_L->cur, s_L->last, s_L->best, s_L->total}) wr(lr + t.disp, rnd() % 5000000);
            vm_base[lr + s_L->finished.disp] = rnd() % 2;
            wr(e + s_ghost_disp, rnd() % 2 ? 0xFFFFFFFFu : rnd() % 2 ? 0xFFFFFFFEu - rnd() % 2 : rnd() % 32);
        }
        s_org.store(O);
        Gt5CarState st;
        wr(S, vr + 8); wr(S + 4, R); wr(S + 8, R);
        same("how many cars", (int32_t)ask(slot_code(vr, 4), rd32(slot_opd(vr, 4) + 4), S), gt5_race_cars());
        for (int i = 0; i < n; i++) {
            memset(&st, 0, sizeof st);
            read_race(car + 0x1000 * (uint32_t)i, &st);
            ok((st.valid & (GT5T_LAP | GT5T_POSITION)) == (GT5T_LAP | GT5T_POSITION), "no lap or place is read");
            wr(T, ve + 8); wr(T + 4, (uint32_t)i); wr(T + 8, R);                  // the game's own view of that entry
            const auto get = [&](int slot) { return (int32_t)ask(slot_code(ve, slot), rd32(slot_opd(ve, slot) + 4), T); };
            same("which entry", i, st.entry_index);
            same("the place", get(s_L->order.slot) + 1, st.position);               // (the game counts from 0)
            same("the lap", get(s_L->lap.slot), st.lap);
            same("this lap's time", get(s_L->cur.slot), st.lap_time_ms);
            same("the last lap's time", get(s_L->last.slot), st.last_lap_ms);
            same("the best lap's time", get(s_L->best.slot), st.best_lap_ms);
            if (st.finished) same("the race's time", get(s_L->total.slot), st.total_time_ms);
            same("a ghost", (int32_t)ask(P->ghost, 0, R, (uint32_t)i), ghost_entry(E, i));
        }
        const bool laps = ask(P->by, 0, H) == 0;
        same("how many laps", laps ? (int32_t)ask(P->laps, 0, H) : 0, (st.valid & GT5T_LAPS_TOTAL) ? st.laps_total : 0);
        Gt5RaceField rf;
        if (n <= GT5_RACE_FIELD_MAX) {
            ok(gt5_race_field(&rf) == 1, "the field isn't read");
            const int kind = (int32_t)ask(P->kind, 0, H);
            same("the kind of race", !kind && only_ghosts(R, n) ? 1 : kind, rf.type);      // (nobody else is in it: as a time trial)
            same("online", (int32_t)ask(P->online, 0, H), rf.online);
        }
        if (ppc_stop) break;
    }
    ok(!ppc_stop, "the game's code ran away");
    printf("%d questions, %d wrong\n", s_asked, s_bad);
    return s_bad != 0;
}
