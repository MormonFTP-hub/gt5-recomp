// gt5_telemetry.cpp - the player's car, read from the game once per update of its driver: for other programs
// (dashboards, rev lights, bass shakers) over UDP, and for the in-game menu's pedal display and lap time
// difference. GT5 has no such feed of its own (GT6 and later do).
//
// GT5_TELEMETRY       dirt = send in the DiRT Rally format ("extradata 3": 264 bytes, 66 little-endian floats),
//                         which SimHub and most dashboard, shaker and motion programs read
//                     outgauge = send in Live for Speed's OutGauge format (92 bytes): rev lights, simple dashboards
//                     unset / 0 = nothing is sent and no socket is opened
// GT5_TELEMETRY_ADDR  where to: "address" or "address:port"; unset = this PC only (127.0.0.1) and the format's
//                     usual port (20777 for dirt, 4444 for outgauge)
// GT5_HUD_INPUTS      1 = the menu draws the pedals and the steering in a race (gt5_menu_ui.cpp)
// GT5_HUD_DELTA       1 = the menu draws the lap time difference to the best whole lap of this drive
// GT5_TELEMETRY_DEBUG 1 = a line every five seconds with why updates were turned down
//
// With all of them off the game runs as it is: nothing is wrapped.
//
// How it hooks in
//   * GTPilot::CarDriverHuman: CarDriver::update ends with six virtual calls on the driver (1.00 slots 53..58,
//     2.x slots 60..65) that are made only while the driver has a car. The last one is a one-instruction getter
//     (`lbz r3,E+1(r3); blr`). Its descriptor is pointed at a wrapper as gt5_cockpit.cpp does for the in-car
//     camera: ppu_register_function(opd, wrapper), then wr32(opd, opd). The wrapper does what the getter does
//     (one byte read) and then takes its snapshot.
//   * GTFramework::Organizer::Impl slot 22 (and its this-adjusting thunk, slot 31) runs the race update that calls
//     the drivers. Its `this` (the Organizer) holds the race status object at +0xa6c ("R"): entry count, entries,
//     per-entry lap record, race order, race parameters. Both descriptors are wrapped only to learn the Organizer.
//
// What protects the data (nothing is published unless every check of that group passes)
//   1. At load: every class is found by its RTTI name; every field's slot in DirectCarStatus is checked to load the
//      expected displacement (the game's own getter code, followed through one call / TOC stub); a layout is used
//      only if all its core fields check out. The race helper's four instructions are parsed and range-checked.
//   2. Per update: vptrs of the driver, the car and its embedded DirectCarStatus; every pointer plausible and
//      aligned; every float finite and in range; rpm from the engine's angular velocity agrees with the game's own
//      integer rpm; the snapshot is published only after kSettleFrames consecutive good updates.
//   3. When read: older than kStaleSeconds = not driving (returns 0).
//
// Checked against the executables without running them: EU 1.00, Asia 1.00, 2.11, EU 2.17 and Asia 2.01 all pick
// a layout and pass every car field. Race data: 1.00 (EU, Asia), 2.11 and 2.17; Asia 2.01's entry helper has
// another shape, so its race data (laps, times, position) stays off.

#include <atomic>
#include <chrono>
#include <math.h>
#include <mutex>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET tm_socket;
#define TM_BAD INVALID_SOCKET
#define tm_close closesocket
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int tm_socket;
#define TM_BAD (-1)
#define tm_close close
#endif

#include "ppu_context.h"
#include "gt5_telemetry.h"

extern "C" unsigned char* vm_base;
extern "C" void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*));
extern "C" PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);

struct gt5_func_entry {
    uint64_t addr;
    void (*func)(ppu_context*);
    const char* name;
};
extern "C" const gt5_func_entry function_table[];
extern "C" const uint64_t function_table_count;

// The settings registry (ps3recomp runtime/settings/gt5_settings.h).
extern "C" size_t gt5_setting_str(const char* key, char* buf, size_t cap);
extern "C" int gt5_setting_bool(const char* key, int if_unset);
// gt5_discord.cpp: 1 when the game is shown on the player's Discord profile, which wants the lap and the position.
extern "C" int gt5_discord_wanted(void);
extern "C" void gt5_settings_on_change(const char* key,
                                       void (*fn)(const char* key, const char* old_value, const char* new_value, void* user),
                                       void* user);

namespace {

const uint32_t kImageLo = 0x00010000;
const uint32_t kImageHi = 0x02000000;
const int kSettleFrames = 10;          // consecutive good updates before anything is published
const double kStaleSeconds = 0.5;      // no update for this long = not driving
const uint32_t kNoTime = 0x481907FF;   // the game's "no time" (shown as --'--.---)
const float kStep = 4.0f;              // metres between two points of a lap's time trace
const size_t kTraceMax = 20000;        // 80 km

// ---------------------------------------------------------------------------------------------------------------
// Guest memory helpers (as gt5_cockpit.cpp)

uint32_t rd32(uint32_t ea)
{
    uint32_t v;
    memcpy(&v, vm_base + ea, 4);
    return __builtin_bswap32(v);
}
uint16_t rd16(uint32_t ea)
{
    uint16_t v;
    memcpy(&v, vm_base + ea, 2);
    return __builtin_bswap16(v);
}
uint8_t rd8(uint32_t ea) { return vm_base[ea]; }
void wr32(uint32_t ea, uint32_t v)
{
    v = __builtin_bswap32(v);
    memcpy(vm_base + ea, &v, 4);
}
float rdf(uint32_t ea)
{
    const uint32_t u = rd32(ea);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

// A heap/object pointer worth following (the flat VM commits a page on first touch, so a read never faults,
// but a wrong pointer must still never be trusted).
bool plausible(uint32_t ea) { return ea >= 0x10000 && ea < 0xF0000000u && (ea & 3) == 0; }
bool in_image(uint32_t ea) { return ea >= kImageLo && ea < kImageHi && (ea & 3) == 0; }

uint32_t find_word(uint32_t value, uint32_t from)
{
    const uint32_t be = __builtin_bswap32(value);
    for (uint32_t ea = (from + 3) & ~3u; ea < kImageHi; ea += 4) {
        uint32_t w;
        memcpy(&w, vm_base + ea, 4);
        if (w == be) return ea;
    }
    return 0;
}

bool name_char(unsigned char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }

// A class's primary vtable by RTTI name ("N9GTVehicle9CarObjectE"): {0, typeinfo, functions...}; 0 if none.
// The name may follow binary data rather than a zero (2.11 packs DirectCarStatus's that way), so only a preceding
// name character disqualifies a match.
uint32_t find_vtable(const char* kName)
{
    const size_t kLen = strlen(kName) + 1;
    const unsigned char* lo = vm_base + kImageLo;
    const unsigned char* hi = vm_base + kImageHi;
    for (const unsigned char* p = lo + 1; p + kLen <= hi; p++) {
        p = (const unsigned char*)memchr(p, 'N', (size_t)(hi - p));
        if (!p || p + kLen > hi) break;
        if (memcmp(p, kName, kLen) != 0 || name_char(p[-1])) continue;
        const uint32_t name_ea = (uint32_t)(p - vm_base);
        for (uint32_t h = find_word(name_ea, kImageLo); h; h = find_word(name_ea, h + 4)) {
            const uint32_t ti = h - 4;
            if (!rd32(ti)) continue;
            for (uint32_t v = find_word(ti, kImageLo); v; v = find_word(ti, v + 4))
                if (rd32(v - 4) == 0) return v - 4;
        }
    }
    return 0;
}

uint32_t slot_opd(uint32_t vt, int slot) { return vt ? rd32(vt + 8 + 4 * slot) : 0; }
uint32_t slot_code(uint32_t vt, int slot)
{
    const uint32_t opd = slot_opd(vt, slot);
    return in_image(opd) ? rd32(opd) : 0;
}

uint32_t branch_target(uint32_t ea, uint32_t w)   // I-form b / bl
{
    int32_t li = (int32_t)(w & 0x03FFFFFC);
    if (li & 0x02000000) li -= 0x04000000;
    return ea + (uint32_t)li;
}

// 1.00/2.01 cross-module stub: std r2,0x28(r1); addis r2,r2,X; addi r2,r2,Y; b target.
uint32_t follow_stub(uint32_t t)
{
    if (!in_image(t)) return 0;
    const uint32_t w = rd32(t + 12);
    if (rd32(t) == 0xF8410028 && (w >> 26) == 18 && (w & 3) == 0) return branch_target(t + 12, w);
    return t;
}

// Does the function at `code` (and, depth > 0, the first function each of its bl's reaches) load from -- or addi --
// displacement `disp`? Stops at a blr/tail branch that no earlier forward conditional branch jumps past.
bool uses_disp(uint32_t code, uint16_t disp, int depth)
{
    if (!in_image(code)) return false;
    uint32_t reach = code;
    uint32_t callees[8];
    int nc = 0;
    for (int i = 0; i < 48; i++) {
        const uint32_t a = code + 4 * i;
        const uint32_t w = rd32(a);
        const uint32_t op = w >> 26, ra = (w >> 16) & 31;
        const bool load = op == 32 || op == 34 || op == 40 || op == 42 || op == 48 || op == 50;
        if (load && ra != 1 && ra != 2 && (w & 0xFFFF) == disp) return true;
        if (op == 14 && ra != 0 && ra != 1 && ra != 2 && (w & 0xFFFF) == disp) return true;
        if (op == 16) {
            int32_t bd = (int32_t)(w & 0xFFFC);
            if (bd & 0x8000) bd -= 0x10000;
            if (a + (uint32_t)bd > reach) reach = a + (uint32_t)bd;
        }
        if (op == 18 && (w & 3) == 1 && nc < 8) callees[nc++] = follow_stub(branch_target(a, w));
        if ((w == 0x4E800020 || (op == 18 && (w & 3) == 0)) && a >= reach) break;
    }
    if (depth > 0)
        for (int i = 0; i < nc; i++)
            if (uses_disp(callees[i], disp, depth - 1)) return true;
    return false;
}

uint32_t first_bl(uint32_t code)
{
    for (int i = 0; in_image(code) && i < 40; i++) {
        const uint32_t w = rd32(code + 4 * i);
        if ((w >> 26) == 18 && (w & 3) == 1) return follow_stub(branch_target(code + 4 * i, w));
        if (w == 0x4E800020) break;
    }
    return 0;
}

void (*lifted(uint32_t code))(ppu_context*)
{
    for (uint64_t i = 0; i < function_table_count; i++)
        if (function_table[i].addr == code) return function_table[i].func;
    return nullptr;
}

void drain_trampolines(ppu_context* ctx)
{
    while (g_trampoline_fn) {
        void (*tf)(void*) = g_trampoline_fn;
        g_trampoline_fn = nullptr;
        tf(ctx);
    }
}

double now_seconds()
{
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}
int64_t now_ms()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

// ---------------------------------------------------------------------------------------------------------------
// Layouts. Slots are DirectCarStatus vtable slots (byte offset / 4 from the vptr); displacements are into
// P = Automobile+8 (physics) unless noted S (= Automobile+0xC, the car's specification) or L (lap record).

struct Field { int slot; uint16_t disp; };

struct Layout {
    const char* name;
    int hook_slot;                           // CarDriverHuman slot wrapped
    Field tacho, speed, gear, brake, throttle, accel, wheel, handbrake, boost, oil, lat_g, velocity;
    Field fuel, fuel_cap, shift, redline, tank;   // redline, tank: displacements into S
    // race (DirectRaceStatus / DirectRaceEntryStatus slots and lap-record displacements)
    Field count;                             // DirectRaceStatus: R+disp = entry count
    Field lap, lap_override, cur, best, last, total, finished, order;
    int lap_rule;                            // 1: 1.00 (word override), 2: 2.x (s16 override, max with s16 +0x20)
    uint16_t order_flag, order_alt;          // 2.x: R+flag != 0 -> the order list at R+alt
};

const Layout kLayouts[] = {
    {"1.00", 58,
     {36, 0x674}, {44, 0x820}, {56, 0x6DC}, {31, 0x60C}, {32, 0x600}, {33, 0x604}, {29, 0x87C}, {61, 0x610},
     {68, 0x684}, {69, 0x694}, {67, 0x82C}, {6, 0x7CC},
     {106, 0x6B4}, {107, 0x6B0}, {60, 0x66A}, {60, 0x2BE}, {106, 0x11DB},
     {4, 0x988},
     {10, 0x14}, {10, 0x20}, {12, 0xA8}, {15, 0xB0}, {16, 0xAC}, {13, 0x238}, {13, 0x2F}, {8, 0x2B0},
     1, 0, 0},
    {"2.11/2.17", 65,
     {37, 0x674}, {45, 0x820}, {57, 0x6E0}, {32, 0x60C}, {33, 0x600}, {34, 0x604}, {30, 0x87C}, {63, 0x610},
     {70, 0x684}, {71, 0x694}, {69, 0x82C}, {6, 0x7CC},
     {110, 0x6B4}, {111, 0x6B0}, {62, 0x66A}, {62, 0x2AA}, {111, 0x11CB},
     {4, 0x984},
     {10, 0x14}, {10, 0x1E}, {12, 0xAC}, {15, 0xB4}, {16, 0xB0}, {13, 0x24C}, {13, 0x2F}, {8, 0x2A8},
     2, 0x3A8, 0x328},
    {"Asia 2.01", 65,
     {37, 0x674}, {45, 0x820}, {57, 0x6DC}, {32, 0x60C}, {33, 0x600}, {34, 0x604}, {30, 0x87C}, {63, 0x610},
     {70, 0x684}, {71, 0x694}, {69, 0x82C}, {6, 0x7CC},
     {109, 0x6B4}, {110, 0x6B0}, {62, 0x66A}, {62, 0x2AA}, {110, 0x11CB},
     {4, 0x984},
     {10, 0x14}, {10, 0x1E}, {12, 0xAC}, {15, 0xB4}, {16, 0xB0}, {13, 0x24C}, {13, 0x2F}, {8, 0x2A8},
     2, 0x3A8, 0x328},
};

// Same in every layout (checked through the getters above or the code that writes them):
const uint32_t kAutoPhys = 0x08;      // Automobile -> physics state P
const uint32_t kAutoSpec = 0x0C;      // Automobile -> car specification S
const uint32_t kCarObjAuto = 0x10;    // CarObject -> Automobile (DirectCarStatus valid only when set)
const uint32_t kCarObjStatus = 0x20;  // CarObject -> embedded DirectCarStatus
const uint32_t kStatusAuto = 0x14;    // DirectCarStatus -> Automobile (what every getter reads)
const uint32_t kDriverVehicle = 0x04; // CarDriver -> Vehicle (== CarObject, single inheritance)
const uint32_t kPOmega = 0x66C;       // engine angular velocity, rad/s (the game derives P+0x66a from it)
const uint32_t kPShiftFlag = 0x653;   // byte: shift indicator forced on
const uint32_t kOrgRace = 0xA6C;      // Organizer::Impl -> race status object R
const uint32_t kRaceParam = 0x04;     // R -> race parameters (u16 +0xc laps, u16 +8 nonzero: not a lap race)
const uint32_t kEntryVehicle = 0x0C;  // race entry -> its Vehicle

// ---------------------------------------------------------------------------------------------------------------
// Found at load

const Layout* s_L;
uint32_t s_vp_driver, s_vp_car, s_vp_status, s_vp_org;   // vptr values (vtable + 8)
uint32_t s_hook_opd, s_hook_code;
int32_t s_hook_disp;                // the wrapped getter's byte: lbz r3,disp(r3)
bool s_ok_vel, s_ok_fuel, s_ok_redline;

bool s_race_ok;                     // the race part checked out
uint32_t s_arr, s_stride, s_rec;    // read from DirectRaceEntryStatus's entry helper
uint32_t s_org_opd, s_org_code, s_thk_opd, s_thk_code;
int32_t s_thk_adjust;               // the thunk's addi (-0x6c)
void (*s_org_orig)(ppu_context*);
void (*s_thk_orig)(ppu_context*);
std::atomic<uint32_t> s_org{0};     // the Organizer seen last

bool s_wrapped;
std::atomic<bool> s_want{false};    // something asks for the data (an output or one of the menu's displays)

// Snapshot (all under s_mx)
std::mutex s_mx;
Gt5CarState s_pub;                  // last published
bool s_have_pub;
std::atomic<int64_t> s_pub_ms{-1};  // now_ms() of the last published update
int s_good_run;                     // consecutive good updates
uint32_t s_driver_locked;           // the driver whose car is reported (split screen: the first seen)
double s_driver_seen;
uint32_t s_seq;
unsigned s_reject[8];               // reasons, for GT5_TELEMETRY_DEBUG
bool s_debug;

// What is worked out from one update to the next (under s_mx)
struct Track {
    uint32_t vehicle = 0;
    // steering: the largest angle seen, and which way is right
    float steer_max = 1.0f;
    float steer_corr = 0.0f;        // the controller's steering times the game's, added up
    // forward acceleration
    double prev_time = 0.0;
    float prev_speed = 0.0f, lon_g = 0.0f;
    // the lap
    int lap = -1;
    uint32_t prev_lap_time = 0;
    double dist = 0.0, total = 0.0;
    bool whole = false;             // this lap was followed from its start
    std::vector<uint32_t> cur, ref; // lap time (ms) every kStep metres
    uint32_t ref_ms = 0;
    void new_car(uint32_t v)
    {
        vehicle = v;
        steer_max = 1.0f; steer_corr = 0.0f;
        prev_time = 0.0; prev_speed = 0.0f; lon_g = 0.0f;
        total = 0.0;
        new_drive();
    }
    void new_drive()                // another race, or this one started again
    {
        lap = -1; prev_lap_time = 0; dist = 0.0; whole = false;
        cur.clear(); ref.clear(); ref_ms = 0;
    }
} s_trk;

std::atomic<float> s_hint{0.0f};    // the controller's steering, -1 left .. +1 right
std::atomic<int64_t> s_hint_ms{-1};

bool finite_in(float v, float lo, float hi) { return v == v && v >= lo && v <= hi; }

// ---------------------------------------------------------------------------------------------------------------
// The per-update read

enum Reject { R_PTR, R_VPTR, R_RANGE, R_RPM, R_COUNT };

bool read_car(uint32_t driver, Gt5CarState* st, uint32_t* vehicle_out, int* why)
{
    const Layout& L = *s_L;
    const uint32_t car = rd32(driver + kDriverVehicle);
    if (!plausible(car)) { *why = R_PTR; return false; }
    if (rd32(car) != s_vp_car) { *why = R_VPTR; return false; }
    if (!rd32(car + kCarObjAuto)) { *why = R_PTR; return false; }          // no car status (as the game's slot 2)
    const uint32_t cs = car + kCarObjStatus;
    if (rd32(cs) != s_vp_status) { *why = R_VPTR; return false; }
    const uint32_t a = rd32(cs + kStatusAuto);
    if (!plausible(a)) { *why = R_PTR; return false; }
    const uint32_t p = rd32(a + kAutoPhys), s = rd32(a + kAutoSpec);
    if (!plausible(p) || !plausible(s)) { *why = R_PTR; return false; }

    const float omega = rdf(p + kPOmega);
    const int rpm_int = (int16_t)rd16(p + L.shift.disp);   // P+0x66a: (short)(omega * 60 / 2pi)
    st->rpm = omega * (60.0f / 6.2831853f);
    st->rpm_tacho = rdf(p + L.tacho.disp);
    st->gear = rd8(p + L.gear.disp);
    st->speed_ms = rdf(p + L.speed.disp);
    st->throttle = rdf(p + L.throttle.disp);
    st->accel = rdf(p + L.accel.disp);
    st->brake = rdf(p + L.brake.disp);
    st->handbrake = rdf(p + L.handbrake.disp);
    st->steering_wheel = rdf(p + L.wheel.disp);
    st->boost = rdf(p + L.boost.disp);
    st->oil_pressure = rdf(p + L.oil.disp);
    st->lat_g = rdf(p + L.lat_g.disp);

    if (!finite_in(omega, -50.0f, 2700.0f) || !finite_in(st->rpm_tacho, -500.0f, 26000.0f) || st->gear > 12 ||
        !finite_in(st->speed_ms, -100.0f, 200.0f) || !finite_in(st->throttle, -0.05f, 1.05f) ||
        !finite_in(st->accel, -0.05f, 1.05f) || !finite_in(st->brake, -0.05f, 1.05f) ||
        !finite_in(st->handbrake, -0.05f, 1.05f) || !finite_in(st->steering_wheel, -30.0f, 30.0f) ||
        !finite_in(st->boost, -10.0f, 10.0f) || !finite_in(st->oil_pressure, -100.0f, 1000.0f) ||
        !finite_in(st->lat_g, -20.0f, 20.0f)) {
        *why = R_RANGE;
        return false;
    }
    // The game writes P+0x66a from P+0x66c every engine step: they must agree (proves P is the physics block).
    if (fabsf(st->rpm - (float)rpm_int) > 250.0f) { *why = R_RPM; return false; }
    if (st->rpm < 0.0f) st->rpm = 0.0f;
    if (st->speed_ms < 0.0f) st->speed_ms = -st->speed_ms;   // reversing: the size of it
    st->throttle = fminf(fmaxf(st->throttle, 0.0f), 1.0f);
    st->accel = fminf(fmaxf(st->accel, 0.0f), 1.0f);
    st->brake = fminf(fmaxf(st->brake, 0.0f), 1.0f);
    st->handbrake = fminf(fmaxf(st->handbrake, 0.0f), 1.0f);
    st->valid = GT5T_CAR;

    // the shift light as DirectCarStatus does it: rpm_int > redline || P+0x653
    const uint32_t red = rd16(s + L.redline.disp);
    if (s_ok_redline && red >= 1000 && red <= 25000) {
        st->rpm_redline = (float)red;
        st->shift_light = (rpm_int > (int)red || rd8(p + kPShiftFlag)) ? 1 : 0;
        st->valid |= GT5T_REDLINE;
    }

    if (s_ok_vel) {
        // DirectCarStatus slot 6 hands out {P+0x7cc, P+0x7d4, -P+0x7d0}
        const float vx = rdf(p + L.velocity.disp), vz = rdf(p + L.velocity.disp + 4), vy = rdf(p + L.velocity.disp + 8);
        const float v[3] = {vx, vy, -vz};
        const float mag = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (mag == mag && fabsf(mag - st->speed_ms) <= 3.0f + 0.25f * st->speed_ms) {
            memcpy(st->vel, v, sizeof v);
            st->valid |= GT5T_VELOCITY;
        }
    }

    if (s_ok_fuel) {
        const float cap = rdf(p + L.fuel_cap.disp), cur = rdf(p + L.fuel.disp);
        // cap == 0: fuel isn't simulated in this race
        if (cap > 0.0f && finite_in(cap, 1.0f, 500.0f) && finite_in(cur, 0.0f, cap + 1.0f)) {
            st->fuel = cur;
            st->fuel_capacity = cap;
            st->valid |= GT5T_FUEL;
        }
    }
    *vehicle_out = car;
    return true;
}

void read_race(uint32_t vehicle, Gt5CarState* st)
{
    const Layout& L = *s_L;
    const uint32_t org = s_org.load(std::memory_order_relaxed);
    if (!s_race_ok || !plausible(org) || rd32(org) != s_vp_org) return;
    const uint32_t r = rd32(org + kOrgRace);
    if (!plausible(r)) return;
    const int32_t n = (int32_t)rd32(r + L.count.disp);
    const uint32_t arr = rd32(r + s_arr);
    if (n < 1 || n > 64 || !plausible(arr)) return;
    int idx = -1;
    for (int i = 0; i < n; i++)
        if (rd32(arr + (uint32_t)i * s_stride + kEntryVehicle) == vehicle) {
            if (idx >= 0) return;   // twice: something is wrong
            idx = i;
        }
    if (idx < 0) return;
    const uint32_t lr = arr + (uint32_t)idx * s_stride + s_rec;   // the lap record

    int32_t lap;
    if (L.lap_rule == 1) {
        const int32_t o = (int32_t)rd32(lr + L.lap_override.disp);
        lap = o ? o : (int32_t)rd32(lr + L.lap.disp);
    } else {
        const int32_t o = (int16_t)rd16(lr + L.lap_override.disp);
        const int32_t l = (int32_t)rd32(lr + L.lap.disp), m = (int16_t)rd16(lr + 0x20);
        lap = o ? o : (l < m ? m : l);
    }
    const uint32_t cur = rd32(lr + L.cur.disp), last = rd32(lr + L.last.disp), best = rd32(lr + L.best.disp);
    const uint8_t fin = rd8(lr + L.finished.disp);
    const uint32_t total = rd32(lr + L.total.disp);
    const uint32_t kDay = 24u * 3600u * 1000u;
    auto t = [&](uint32_t v) -> uint32_t { return (v == kNoTime || v >= kDay) ? 0 : v; };
    if (lap >= 0 && lap <= 999 && cur < kDay) {
        st->lap = lap;
        st->lap_time_ms = cur;
        st->last_lap_ms = t(last);
        st->best_lap_ms = t(best);
        st->finished = fin ? 1 : 0;
        st->total_time_ms = fin ? t(total) : 0;
        st->entry_index = idx;
        st->valid |= GT5T_LAP;
    }

    // race order: a list of entry indices (u16), first = leader
    uint32_t list = r + L.order.disp;
    if (L.order_flag && rd32(r + L.order_flag)) list = r + L.order_alt;
    int pos = 0, bad = 0;
    for (int i = 0; i < n; i++) {
        const int e = rd16(list + 2 * i);
        if (e >= n) bad++;
        if (e == idx && !pos) pos = i + 1;
    }
    if (!bad && pos) {
        st->position = pos;
        st->cars = n;
        st->valid |= GT5T_POSITION;
    }

    const uint32_t prm = rd32(r + kRaceParam);
    if (plausible(prm) && rd16(prm + 8) == 0) {
        const int laps = rd16(prm + 0x0C);
        if (laps >= 1 && laps <= 999) {
            st->laps_total = laps;
            st->valid |= GT5T_LAPS_TOTAL;
        }
    }
}

// Steering as -1 left .. +1 right, forward acceleration, the distance driven and the lap time difference: what
// the game doesn't keep as a plain number, worked out from one update to the next. Under s_mx.
void derive(uint32_t vehicle, double now, Gt5CarState* st)
{
    Track& t = s_trk;
    if (t.vehicle != vehicle) t.new_car(vehicle);

    // Steering. The game keeps the steering wheel's angle; how far the wheel turns differs from car to car, so
    // the angle is shown over the largest seen. Which sign is right isn't known from the code: it is taken from
    // the controller (gt5_telemetry_steer_hint) as soon as the player has steered a little; until then positive
    // is taken as left.
    const float ang = st->steering_wheel;
    if (fabsf(ang) > t.steer_max) t.steer_max = fabsf(ang);
    const float norm = ang / t.steer_max;
    const float hint = s_hint.load(std::memory_order_relaxed);
    if (fabsf(hint) > 0.4f && fabsf(norm) > 0.1f && now_ms() - s_hint_ms.load(std::memory_order_relaxed) < 200) {
        t.steer_corr += hint * norm;
        if (t.steer_corr > 50.0f) t.steer_corr = 50.0f;
        if (t.steer_corr < -50.0f) t.steer_corr = -50.0f;
    }
    st->steer_sure = fabsf(t.steer_corr) > 3.0f ? 1 : 0;
    st->steer = (st->steer_sure ? (t.steer_corr > 0.0f ? 1.0f : -1.0f) : -1.0f) * norm;

    // Forward acceleration from the speed (the game's own number wasn't found).
    const double dt = now - t.prev_time;
    if (t.prev_time > 0.0 && dt > 0.002 && dt < 0.2) {
        const float a = (st->speed_ms - t.prev_speed) / (float)dt / 9.80665f;
        if (a == a && fabsf(a) < 10.0f) t.lon_g += (a - t.lon_g) * 0.25f;
        t.prev_time = now;
        t.prev_speed = st->speed_ms;
    } else if (!(dt > 0.0 && dt <= 0.002)) {
        t.prev_time = now;
        t.prev_speed = st->speed_ms;
        if (dt >= 0.2 || dt < 0.0) t.lon_g = 0.0f;
    }
    st->lon_g = t.lon_g;

    if (!(st->valid & GT5T_LAP)) {
        st->total_distance_m = (float)t.total;
        return;
    }
    const int lap = st->lap;
    const uint32_t lt = st->lap_time_ms;
    if (t.lap < 0) {
        // first sight of this drive: this lap wasn't seen from its start
        t.lap = lap; t.prev_lap_time = lt; t.dist = 0.0; t.whole = false; t.cur.clear();
    } else if (lap < t.lap || (lap == t.lap && lt + 1000 < t.prev_lap_time)) {
        t.new_drive();              // the race was started again, or it is another one
        t.lap = lap; t.prev_lap_time = lt;
    } else if (lap > t.lap) {
        // Over the line. A lap followed from its start, faster than the reference, becomes the reference.
        uint32_t lap_ms = t.prev_lap_time;      // the finished lap's clock as last seen (an update early at most)
        const uint32_t last = st->last_lap_ms;
        if (last && (last > lap_ms ? last - lap_ms : lap_ms - last) < 250) lap_ms = last;
        if (lap == t.lap + 1 && t.whole && t.cur.size() >= 25 && lap_ms > 5000 && (t.ref.empty() || lap_ms < t.ref_ms)) {
            t.ref.swap(t.cur);
            t.ref_ms = lap_ms;
        }
        t.cur.clear();
        t.whole = lap == t.lap + 1 && lt < 1000;   // the new lap's clock started at the line just now
        t.dist = (double)st->speed_ms * (double)lt / 1000.0;
        t.total += t.dist;
        t.lap = lap; t.prev_lap_time = lt;
    } else {
        const uint32_t dms = lt - t.prev_lap_time;   // the game's own clock: right at any game speed
        if (dms > 0 && dms <= 250) {
            const double d = (double)st->speed_ms * (double)dms / 1000.0;
            t.dist += d;
            t.total += d;
        }
        t.prev_lap_time = lt;
    }
    if (t.whole) {
        while (t.cur.size() < kTraceMax && (double)t.cur.size() * kStep <= t.dist) t.cur.push_back(lt);
        st->lap_distance_m = (float)t.dist;
        st->valid |= GT5T_DISTANCE;
        if (!t.ref.empty() && !st->finished) {
            const double pos = t.dist / kStep;
            const size_t i = (size_t)pos;
            double ref_t;
            if (i + 1 < t.ref.size()) ref_t = (double)t.ref[i] + ((double)t.ref[i + 1] - (double)t.ref[i]) * (pos - (double)i);
            else ref_t = (double)t.ref_ms;
            float d = (float)(((double)lt - ref_t) / 1000.0);
            if (d > 99.99f) d = 99.99f;
            if (d < -99.99f) d = -99.99f;
            st->delta_s = d;
            st->valid |= GT5T_DELTA;
        }
    }
    st->ref_lap_ms = t.ref_ms;
    st->total_distance_m = (float)t.total;
}

void snapshot(uint32_t driver)
{
    if (rd32(driver) != s_vp_driver) return;   // another class reaching this getter
    const double now = now_seconds();
    std::lock_guard<std::mutex> lk(s_mx);
    if (s_driver_locked && s_driver_locked != driver && now - s_driver_seen < kStaleSeconds) return;
    Gt5CarState st;
    memset(&st, 0, sizeof st);
    uint32_t vehicle = 0;
    int why = 0;
    if (!read_car(driver, &st, &vehicle, &why)) {
        s_good_run = 0;
        s_reject[why]++;
        return;
    }
    read_race(vehicle, &st);
    s_driver_locked = driver;
    s_driver_seen = now;
    if (++s_good_run < kSettleFrames) return;
    derive(vehicle, now, &st);
    st.host_time = now;
    st.seq = ++s_seq;
    s_pub = st;
    s_have_pub = true;
    s_pub_ms.store(now_ms(), std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------------------------------------------
// Wrappers

void driver_hook(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = rd8(self + (uint32_t)s_hook_disp);   // the getter itself: lbz r3,disp(r3); blr
    if (s_want.load(std::memory_order_relaxed) && plausible(self)) snapshot(self);
}

void org_hook(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    if (plausible(self) && rd32(self) == s_vp_org) s_org.store(self, std::memory_order_relaxed);
    s_org_orig(ctx);
    drain_trampolines(ctx);
}

void org_thunk_hook(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3] + (uint32_t)s_thk_adjust;
    if (plausible(self) && rd32(self) == s_vp_org) s_org.store(self, std::memory_order_relaxed);
    s_thk_orig(ctx);
    drain_trampolines(ctx);
}

// ---------------------------------------------------------------------------------------------------------------
// Finding everything

bool check(uint32_t vt, const Field& f, int depth = 1) { return uses_disp(slot_code(vt, f.slot), f.disp, depth); }

void find_all()
{
    const char* dbg = getenv("GT5_TELEMETRY_DEBUG");
    s_debug = dbg && dbg[0] == '1';
    const uint32_t vt_drv = find_vtable("N7GTPilot14CarDriverHumanE");
    const uint32_t vt_car = find_vtable("N9GTVehicle9CarObjectE");
    const uint32_t vt_cs = find_vtable("N9GTVehicle15DirectCarStatusE");
    if (!vt_drv || !vt_car || !vt_cs) {
        fprintf(stderr, "[telemetry] the car classes aren't found in this executable: no car data\n");
        return;
    }
    // The hook: two adjacent one-instruction getters `lbz r3,E(r3); blr` / `lbz r3,E+1(r3); blr`, the second wrapped.
    int hook = -1;
    for (int s = 30; s < 90 && hook < 0; s++) {
        const uint32_t c0 = slot_code(vt_drv, s - 1), c1 = slot_code(vt_drv, s);
        if (!in_image(c0) || !in_image(c1)) continue;
        const uint32_t a0 = rd32(c0), a1 = rd32(c1);
        if ((a0 >> 16) == 0x8863 && (a1 >> 16) == 0x8863 && rd32(c0 + 4) == 0x4E800020 &&
            rd32(c1 + 4) == 0x4E800020 && (a1 & 0xFFFF) == (a0 & 0xFFFF) + 1)
            hook = s;
    }
    const Layout* found = nullptr;
    for (const Layout& L : kLayouts) {
        if (L.hook_slot != hook) continue;
        if (check(vt_cs, L.tacho) && check(vt_cs, L.speed) && check(vt_cs, L.gear) && check(vt_cs, L.brake) &&
            check(vt_cs, L.throttle) && check(vt_cs, L.accel) && check(vt_cs, L.wheel) && check(vt_cs, L.handbrake) &&
            check(vt_cs, L.boost) && check(vt_cs, L.oil) && check(vt_cs, L.lat_g) && check(vt_cs, L.shift)) {
            found = &L;
            break;
        }
    }
    if (!found) {
        fprintf(stderr, "[telemetry] the car fields don't match a known release: no car data\n");
        return;
    }
    const Layout& L = *found;
    s_ok_vel = check(vt_cs, L.velocity);
    s_ok_fuel = check(vt_cs, L.fuel) && check(vt_cs, L.fuel_cap);
    s_ok_redline = check(vt_cs, L.redline);
    s_vp_driver = vt_drv + 8;
    s_vp_car = vt_car + 8;
    s_vp_status = vt_cs + 8;
    s_hook_opd = slot_opd(vt_drv, hook);
    s_hook_code = rd32(s_hook_opd);
    s_hook_disp = (int16_t)(rd32(s_hook_code) & 0xFFFF);
    ppu_register_function(s_hook_opd, driver_hook);
    s_L = found;

    // The race part
    const uint32_t vt_org = find_vtable("N11GTFramework9Organizer4ImplE");
    const uint32_t vt_rs = find_vtable("N6GTRace16DirectRaceStatusE");
    const uint32_t vt_es = find_vtable("N6GTRace21DirectRaceEntryStatusE");
    const char* race_off = nullptr;
    if (!vt_org || !vt_rs || !vt_es) race_off = "race classes not found";
    if (!race_off) {
        // DirectRaceEntryStatus slot 12's helper: lwz r0,ARR(r3); mulli r4,r4,STRIDE; add r4,r4,r0; addi r4,r4,REC
        const uint32_t h = first_bl(slot_code(vt_es, 12));
        const bool hok = in_image(h);
        const uint32_t w0 = hok ? rd32(h) : 0, w1 = hok ? rd32(h + 4) : 0, w2 = hok ? rd32(h + 8) : 0,
                       w3 = hok ? rd32(h + 12) : 0;
        if ((w0 >> 16) == 0x8003 && (w1 >> 16) == 0x1C84 && w2 == 0x7C840214 && (w3 >> 16) == 0x3884) {
            s_arr = w0 & 0xFFFF;
            s_stride = w1 & 0xFFFF;
            s_rec = w3 & 0xFFFF;
        }
        if (s_arr < 0x100 || s_arr >= 0x1000 || s_stride < 0x400 || s_stride > 0x1000 || s_rec >= 0x100)
            race_off = "entry helper has another shape";
    }
    if (!race_off) {
        const bool ok = check(vt_rs, L.count) && check(vt_es, L.cur) && check(vt_es, L.best) &&
                        check(vt_es, L.last, 2) && check(vt_es, L.total, 2) && check(vt_es, L.finished, 2) &&
                        check(vt_es, L.lap) && check(vt_es, L.lap_override) && check(vt_es, L.order, 2) &&
                        (L.lap_rule != 2 || uses_disp(slot_code(vt_es, L.lap.slot), 0x20, 1)) &&
                        (!L.order_flag || (uses_disp(slot_code(vt_es, 8), L.order_flag, 2) &&
                                           uses_disp(slot_code(vt_es, 8), L.order_alt, 2)));
        if (!ok) race_off = "lap record fields don't match";
    }
    if (!race_off) {
        // Organizer::Impl slot 22 (this = Organizer) and its thunk slot 31 (addi r3,r3,-0x6c; b slot 22); a callee
        // of slot 22 reads the race status object at +0xa6c (>= 4 loads).
        s_org_opd = slot_opd(vt_org, 22);
        s_org_code = in_image(s_org_opd) ? rd32(s_org_opd) : 0;
        s_thk_opd = slot_opd(vt_org, 31);
        s_thk_code = in_image(s_thk_opd) ? rd32(s_thk_opd) : 0;
        const uint32_t t0 = in_image(s_thk_code) ? rd32(s_thk_code) : 0, t1 = t0 ? rd32(s_thk_code + 4) : 0;
        const bool thunk = (t0 >> 16) == 0x3863 && (t1 >> 26) == 18 && (t1 & 3) == 0 &&
                           branch_target(s_thk_code + 4, t1) == s_org_code;
        s_thk_adjust = (int16_t)(t0 & 0xFFFF);
        int most = 0;
        for (int i = 0; in_image(s_org_code) && i < 200; i++) {
            const uint32_t w = rd32(s_org_code + 4 * i);
            if ((w >> 26) == 18 && (w & 3) == 1) {
                const uint32_t t = branch_target(s_org_code + 4 * i, w);
                int c = 0;
                for (int j = 0; in_image(t) && j < 700; j++) {
                    const uint32_t x = rd32(t + 4 * j);
                    if ((x >> 26) == 32 && (x & 0xFFFF) == kOrgRace) c++;
                }
                if (c > most) most = c;
            }
            if (w == 0x4E800020) break;
        }
        s_org_orig = lifted(s_org_code);
        s_thk_orig = thunk ? lifted(s_thk_code) : nullptr;
        if (!thunk || most < 4 || !s_org_orig || !s_thk_orig) race_off = "race update not recognised";
    }
    if (!race_off) {
        s_vp_org = vt_org + 8;
        ppu_register_function(s_org_opd, org_hook);
        ppu_register_function(s_thk_opd, org_thunk_hook);
        s_race_ok = true;
    }
    fprintf(stderr, "[telemetry] %s layout: car data can be read (driver getter 0x%08X); laps and position %s%s%s\n",
            L.name, s_hook_code, s_race_ok ? "too" : "not", race_off ? ": " : "", race_off ? race_off : "");
}

// ---------------------------------------------------------------------------------------------------------------
// The UDP output

enum { FMT_OFF = 0, FMT_DIRT = 1, FMT_OUTGAUGE = 2 };

std::atomic<int> s_fmt{FMT_OFF};
std::atomic<unsigned> s_out_gen{0};     // +1 when the format or the address changed
std::mutex s_out_mx;
char s_out_addr[96];                    // GT5_TELEMETRY_ADDR as set
std::atomic<bool> s_sender_started{false};

void put32(unsigned char* p, uint32_t v)
{
    p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24);
}
void putf(unsigned char* p, float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    put32(p, u);
}

// The DiRT Rally / DiRT Rally 2.0 "extradata 3" packet: 66 floats. What the game doesn't give stays zero (the
// car's place on the track and which way it points, suspension, wheel speeds, tyres).
int build_dirt(const Gt5CarState& st, double session_s, int top_gear, unsigned char* out)
{
    float f[66];
    memset(f, 0, sizeof f);
    f[0] = (float)session_s;
    f[1] = (st.valid & GT5T_LAP) ? (float)st.lap_time_ms / 1000.0f : 0.0f;
    f[2] = st.lap_distance_m;
    f[3] = st.total_distance_m;
    f[7] = st.speed_ms;
    if (st.valid & GT5T_VELOCITY) { f[8] = st.vel[0]; f[9] = st.vel[1]; f[10] = st.vel[2]; }
    f[11] = 1.0f;                           // "right" and "forward": a level car pointing along z, so that a
    f[16] = 1.0f;                           // program that divides by their length has something
    f[29] = st.throttle;
    f[30] = st.steer;
    f[31] = st.brake;
    f[33] = st.gear == 0 ? -1.0f : (float)st.gear;   // reverse is -1 there, forward gears 1..
    f[34] = st.lat_g;
    f[35] = st.lon_g;
    f[36] = (st.valid & GT5T_LAP) && st.lap > 0 ? (float)(st.lap - 1) : 0.0f;
    f[37] = st.rpm / 10.0f;
    f[38] = 1.0f;
    f[39] = (st.valid & GT5T_POSITION) ? (float)st.position : 0.0f;
    if (st.valid & GT5T_FUEL) { f[45] = st.fuel; f[46] = st.fuel_capacity; }
    f[59] = f[36];
    f[60] = (st.valid & GT5T_LAPS_TOTAL) ? (float)st.laps_total : 0.0f;
    f[62] = (st.valid & GT5T_LAP) ? (float)st.last_lap_ms / 1000.0f : 0.0f;
    f[63] = (st.valid & GT5T_REDLINE) ? st.rpm_redline / 10.0f : 0.0f;
    f[65] = (float)top_gear;
    for (int i = 0; i < 66; i++) putf(out + 4 * i, f[i]);
    return 264;
}

// Live for Speed's OutGauge packet, 92 bytes.
int build_outgauge(const Gt5CarState& st, double session_s, unsigned char* out)
{
    enum { OG_KM = 16384, OG_BAR = 32768, DL_SHIFT = 1, DL_HANDBRAKE = 4 };
    memset(out, 0, 92);
    put32(out + 0, (uint32_t)(session_s * 1000.0));
    memcpy(out + 4, "GT5", 4);
    out[8] = (unsigned char)((OG_KM | OG_BAR) & 0xFF);
    out[9] = (unsigned char)((OG_KM | OG_BAR) >> 8);
    out[10] = (unsigned char)(st.gear == 0 ? 0 : st.gear + 1);   // there: 0 reverse, 1 neutral, 2 first
    putf(out + 12, st.speed_ms);
    putf(out + 16, st.rpm);
    putf(out + 20, st.boost);
    putf(out + 28, (st.valid & GT5T_FUEL) && st.fuel_capacity > 0.0f ? st.fuel / st.fuel_capacity : 0.0f);
    putf(out + 32, st.oil_pressure);
    uint32_t lights = 0;
    if (st.shift_light) lights |= DL_SHIFT;
    if (st.handbrake > 0.5f) lights |= DL_HANDBRAKE;
    put32(out + 40, DL_SHIFT | DL_HANDBRAKE);
    put32(out + 44, lights);
    putf(out + 48, st.throttle);
    putf(out + 52, st.brake);
    char d1[17] = "", d2[17] = "";
    if (st.valid & GT5T_LAP) {
        const uint32_t t = st.lap_time_ms;
        snprintf(d1, sizeof d1, "L%d %u:%02u.%03u", st.lap, t / 60000u, (t / 1000u) % 60u, t % 1000u);
    }
    if (st.valid & GT5T_POSITION) snprintf(d2, sizeof d2, "P%d/%d", st.position, st.cars);
    memcpy(out + 60, d1, 16);
    memcpy(out + 76, d2, 16);
    return 92;
}

// "address" or "address:port" (IPv4). Returns false when it can't be read.
bool parse_addr(const char* text, int default_port, sockaddr_in* out, char* shown, size_t shown_cap)
{
    char host[96];
    snprintf(host, sizeof host, "%s", text && text[0] ? text : "127.0.0.1");
    int port = default_port;
    char* colon = strrchr(host, ':');
    if (colon) {
        *colon = 0;
        port = atoi(colon + 1);
        if (port < 1 || port > 65535) return false;
    }
    if (!host[0]) snprintf(host, sizeof host, "127.0.0.1");
    memset(out, 0, sizeof *out);
    out->sin_family = AF_INET;
    out->sin_port = htons((unsigned short)port);
    if (inet_pton(AF_INET, host, &out->sin_addr) != 1) return false;
    snprintf(shown, shown_cap, "%s:%d", host, port);
    return true;
}

void sender()
{
    tm_socket s = TM_BAD;
    sockaddr_in to;
    memset(&to, 0, sizeof to);
    unsigned gen = ~0u;
    int fmt = FMT_OFF;
    uint32_t last_seq = 0;
    double session_start = 0.0, last_sent = 0.0;
    int top_gear = 0;
    bool said_first = false;
    for (;;) {
        const unsigned g = s_out_gen.load();
        if (g != gen) {
            gen = g;
            fmt = s_fmt.load();
            if (s != TM_BAD) { tm_close(s); s = TM_BAD; }
            said_first = false;
            if (fmt != FMT_OFF) {
                char addr[96], shown[112] = "";
                {
                    std::lock_guard<std::mutex> lk(s_out_mx);
                    snprintf(addr, sizeof addr, "%s", s_out_addr);
                }
#ifdef _WIN32
                static bool started;
                if (!started) {
                    WSADATA w;
                    started = WSAStartup(MAKEWORD(2, 2), &w) == 0;
                }
#endif
                if (!parse_addr(addr, fmt == FMT_DIRT ? 20777 : 4444, &to, shown, sizeof shown)) {
                    fprintf(stderr, "[telemetry] GT5_TELEMETRY_ADDR=%s isn't an address like 192.168.1.20 or"
                                    " 192.168.1.20:20777: nothing is sent\n", addr);
                } else {
                    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
                    if (s == TM_BAD) {
                        fprintf(stderr, "[telemetry] no UDP socket: nothing is sent\n");
                    } else {
                        int yes = 1;
                        setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char*)&yes, sizeof yes);
                        fprintf(stderr, "[telemetry] the car's data goes to %s (%s format) while you drive\n", shown,
                                fmt == FMT_DIRT ? "DiRT Rally" : "OutGauge");
                    }
                }
            }
        }
        if (s == TM_BAD) {
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
            continue;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
        Gt5CarState st;
        if (!gt5_car_state_read(&st)) {
            if (last_seq && now_seconds() - last_sent > 5.0) { last_seq = 0; top_gear = 0; }   // the next drive starts at 0
            continue;
        }
        if (st.seq == last_seq) continue;
        const double now = now_seconds();
        if (now - last_sent < 0.008) continue;          // 125 a second at most, however often the game updates
        if (!last_seq) session_start = now;
        last_seq = st.seq;
        last_sent = now;
        if (st.gear > top_gear) top_gear = st.gear;
        unsigned char pkt[264];
        const int n = fmt == FMT_DIRT ? build_dirt(st, now - session_start, top_gear, pkt)
                                      : build_outgauge(st, now - session_start, pkt);
        sendto(s, (const char*)pkt, n, 0, (const sockaddr*)&to, sizeof to);
        if (!said_first) {
            said_first = true;
            fprintf(stderr, "[telemetry] the first packet went out: %.0f rpm, %.0f km/h, gear %d%s\n", st.rpm,
                    st.speed_ms * 3.6f, st.gear, (st.valid & GT5T_LAP) ? ", with lap times" : ", no lap times");
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------
// Settings

void refresh()
{
    char b[96];
    gt5_setting_str("GT5_TELEMETRY", b, sizeof b);
    int fmt = FMT_OFF;
    if (!strcmp(b, "dirt") || !strcmp(b, "1")) fmt = FMT_DIRT;
    else if (!strcmp(b, "outgauge")) fmt = FMT_OUTGAUGE;
    else if (b[0] && strcmp(b, "0")) {
        static bool said;
        if (!said) {
            said = true;
            fprintf(stderr, "[telemetry] GT5_TELEMETRY=%s isn't dirt or outgauge: nothing is sent\n", b);
        }
    }
    gt5_setting_str("GT5_TELEMETRY_ADDR", b, sizeof b);
    const bool hud = gt5_setting_bool("GT5_HUD_INPUTS", 0) != 0 || gt5_setting_bool("GT5_HUD_DELTA", 0) != 0;
    const bool want = fmt != FMT_OFF || hud || gt5_discord_wanted() != 0;
    if (want && !gt5_telemetry_found()) {
        static bool said;
        if (!said) {
            said = true;
            fprintf(stderr, "[telemetry] the car's data can't be read in this executable: no data for other"
                            " programs, no pedal display, no lap time difference\n");
        }
        s_want.store(false);
        return;
    }
    if (want && !s_wrapped) {
        // From here on the descriptors stay pointed at the wrappers (as gt5_cockpit.cpp does): with everything
        // off again they only do what the game's own code did.
        wr32(s_hook_opd, s_hook_opd);
        if (s_race_ok) {
            wr32(s_org_opd, s_org_opd);
            wr32(s_thk_opd, s_thk_opd);
        }
        s_wrapped = true;
        fprintf(stderr, "[telemetry] reading the car's data from now on\n");
    }
    s_want.store(want);
    bool changed;
    {
        std::lock_guard<std::mutex> lk(s_out_mx);
        changed = fmt != s_fmt.load() || strcmp(b, s_out_addr) != 0;
        snprintf(s_out_addr, sizeof s_out_addr, "%s", b);
        s_fmt.store(fmt);
    }
    if (changed) s_out_gen.fetch_add(1);
    if (fmt != FMT_OFF && !s_sender_started.exchange(true)) std::thread(sender).detach();
}

void setting_changed(const char*, const char*, const char*, void*) { refresh(); }

}  // namespace

extern "C" void gt5_telemetry_start(void)
{
    find_all();
    refresh();
    gt5_settings_on_change("GT5_TELEMETRY", setting_changed, nullptr);
    gt5_settings_on_change("GT5_TELEMETRY_ADDR", setting_changed, nullptr);
    gt5_settings_on_change("GT5_HUD_INPUTS", setting_changed, nullptr);
    gt5_settings_on_change("GT5_HUD_DELTA", setting_changed, nullptr);
}

extern "C" int gt5_telemetry_found(void) { return s_L ? 1 : 0; }

extern "C" int gt5_car_state_fresh(void)
{
    if (!s_want.load(std::memory_order_relaxed)) return 0;
    const int64_t at = s_pub_ms.load(std::memory_order_relaxed);
    return at >= 0 && now_ms() - at < (int64_t)(kStaleSeconds * 1000.0) ? 1 : 0;
}

extern "C" void gt5_telemetry_steer_hint(float right)
{
    s_hint.store(right, std::memory_order_relaxed);
    s_hint_ms.store(now_ms(), std::memory_order_relaxed);
}

extern "C" int gt5_car_state_read(Gt5CarState* out)
{
    std::lock_guard<std::mutex> lk(s_mx);
    if (s_debug) {
        static double said;
        const double now = now_seconds();
        if (now - said > 5.0) {
            said = now;
            fprintf(stderr, "[telemetry] turned down: pointer %u, class %u, range %u, rpm %u; good updates in a row %d\n",
                    s_reject[R_PTR], s_reject[R_VPTR], s_reject[R_RANGE], s_reject[R_RPM], s_good_run);
        }
    }
    if (!s_want.load(std::memory_order_relaxed) || !s_have_pub || now_seconds() - s_pub.host_time > kStaleSeconds) return 0;
    *out = s_pub;
    return 1;
}
