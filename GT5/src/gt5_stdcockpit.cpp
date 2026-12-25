// gt5_stdcockpit.cpp - standard cars with the cockpit of their premium relative (GT5_STD_COCKPIT=1; the row "Standard car
// cockpits"). Written from the game's code and its files; what was looked at in the game: see "Seen in 2.11" below.
//
// What the game does (2.11; Europe and North America have the same code; 2.17 has the same functions, word for word but
// for the branches, and Asia 2.01 the same with the info's place in the car 0x20 lower):
//   - Since the 2.00 update every standard car has an interior file of its own (/car/interior/<model>): a dark shape of
//     the cabin, 40 to 260 KB; a premium car's has 1.1 MB and more. It is asked for (0x002D289C kind 3, from 0x002C7670)
//     only for the car a player drives (the car's byte +0xF0), never for the others in the race.
//   - It is lit and drawn as a real cabin when the car is a premium one, or when bit 0x20 of the first half word of the
//     car's /car/info file is set (0x002C48FC, 0x002C6930, 0x002C8FF8, 0x002C9058). 14 standard cars have that bit: race
//     cars and open cars with a real interior file. Without it the cabin stays dark.
//   - The driver's eye is entry 0x19 of the info's list of places (+0x40 how many, +0x44 where, 32 bytes each: x, y, z,
//     three angles, field of view); the steering wheel's place is entry 0x1D (x, y, z, 0, sine, cosine of its tilt).
//   - A premium cabin's steering wheel, gear lever and wipers hang on joints of its model (the header's +0x98 how many, +0x9C
//     where, 0x80 bytes each, +0xA0 their names). The car keeps one table of where its joints are (car +0x9B4, 32 bytes a joint),
//     as long as the BODY's model has joints, and hands the same table to the body and to the cabin (0x002BA06C, called twice from
//     0x002C1420). A premium car's body has all the joints of its cabin. A standard car's body has one (one car's has six): for the
//     rest the game read what lies behind the table, and the wheel, whose points are given from its joint, was not to be seen.
// What this does: for the standard cars listed in gt5_stdcockpit_pairs.h, the interior and the dials (/car/meter) the
// game asks for are the listed premium car's (gt5_modfiles.cpp's path lookup hook; a mod's own file wins), and once
// the car's info is in memory (hook:car_info on the function that hands it out) the bit is set and the two places are
// the premium car's: what the game's own files say for a standard car with a real cabin. Only in memory, only for the
// car a player drives. The body, the lights, the wheels and all driving numbers stay the car's own.
// And where the car's table is shorter than the cabin's joints (wrap:cabin_joints), that one call gets a table of its own, made
// from the cabin's model: every joint in its rest place, the one named "steering" turned by the angle the captured car carries
// for it (+0x60, the angle the driver's hands are at). The gear lever stays in its middle place while the hand moves.
// The list was made from 2.11's files: the same car, else its family, else the same maker's nearest in size, with the
// wheel on the same side. Every other standard car keeps the game's dark cabin.
// The dials go with the cabin only: the dealership and the garage ask for a car's dials without its cabin (a premium car's
// model there has one of its own), and with another car's dials a standard car's body came out black there.
// 1.00 has no cabin and no driver's eye for standard cars (its info files have 26 places, the eye's isn't one of them): there
// the option does nothing and says so.
// Seen in 2.11 (cockpit view, the wheel straight and turned fully both ways): Skyline GTS-R (R31) '87, Esprit V8 SE '98 and, with
// the wheel on the left, Corvette Z06 (C5) '00: the driver's hands, which come with the car's body, hold the other cabin's wheel.
// Not known: how well body and cabin meet (pillars, the top of the dash, the doors) in the other cars of the list; 2.01 and 2.17.
#include "ppu_context.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp

namespace {

struct StdDonor { const char* code; const char* label; float eye[3]; float wheel[5]; };
struct StdPair { const char* code; const char* label; int donor; char how; };
#include "gt5_stdcockpit_pairs.h"
const int kPairs = (int)(sizeof kStdPairs / sizeof kStdPairs[0]);
const int kDonors = (int)(sizeof kStdDonors / sizeof kStdDonors[0]);

bool s_v201;                           // Asia 2.01: two of the premium cars came later (kLater), its cars keep their dark cabin
uint32_t s_info_in_car = 0x390;        // the car's object: its info's holder (the function's r3 is this place); Asia 2.01 0x370
const uint32_t kNameInCar = 0x104;     // its model's name, 12 bytes
const uint32_t kCabinInCar = 0xF0;     // byte: the car has its cabin loaded (a player drives it)
const uint32_t kEye = 0x19, kWheel = 0x1D, kPlace = 32;
uint32_t s_view_in_car = 0x1174;       // the car as it is drawn: what this picture is drawn from; Asia 2.01 0x1154
const uint32_t kCabinModel = 0x70, kJointsFrom = 0x9B4, kJointsTo = 0x9B8;    // its cabin's model, its table of joints
// The cabins in the list have 9 to 24 joints. Of the game's other 900 cars with a cabin file, five (00570015, 00570018, 01690001,
// 01690002, 01690004) have 3 where their detailed body has 1: those stay as the game has them.
const uint32_t kMinJoints = 9, kMaxJoints = 64;

// Premium cars that aren't on 1.00's disc: whether 2.01 has them isn't known, and a file that isn't there isn't tried out.
const char* const kLater[] = {"00370025", "00080012"};   // Volkswagen 1200 '66, Jaguar XJR-9 '88

std::atomic<bool> g_on{false};
std::mutex g_mu;                        // the two lists of what was said
int g_lines;
char g_said[48][40];

uint32_t rd16(uint32_t a) { const unsigned char* p = vm_base + a; return (uint32_t)p[0] << 8 | p[1]; }
uint32_t rd32(uint32_t a) { const unsigned char* p = vm_base + a; return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
float rdf(uint32_t a) { const uint32_t v = rd32(a); float f; memcpy(&f, &v, 4); return f; }
void wr32(uint32_t a, uint32_t v)
{
    unsigned char* p = vm_base + a;
    p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v;
}
void wrf(uint32_t a, float f) { uint32_t v; memcpy(&v, &f, 4); wr32(a, v); }
bool guest(uint64_t a, uint32_t n) { return a >= 0x10000 && a + n <= 0xD0000000ull; }

// True the first time in this session for this text (at most 48 of them).
bool first(const char* key)
{
    std::lock_guard<std::mutex> lk(g_mu);
    for (int i = 0; i < g_lines; i++)
        if (!strcmp(g_said[i], key)) return false;
    if (g_lines >= 48) return false;
    snprintf(g_said[g_lines++], sizeof g_said[0], "%s", key);
    return true;
}

// Whose cabin was swapped, and when: the game asks for the dials of the same car right after it.
struct Cabin { char code[16]; std::chrono::steady_clock::time_point at; } g_cabins[4];
int g_cabin_n;
const int kDialsAfter = 30;             // seconds; a slow disk's loading, but not the way from a race back to the garage

void cabin_asked(const char* code)
{
    std::lock_guard<std::mutex> lk(g_mu);
    Cabin& c = g_cabins[g_cabin_n++ & 3];
    snprintf(c.code, sizeof c.code, "%s", code);
    c.at = std::chrono::steady_clock::now();
}
bool cabin_was_asked(const char* code)
{
    std::lock_guard<std::mutex> lk(g_mu);
    const auto now = std::chrono::steady_clock::now();
    for (const Cabin& c : g_cabins)
        if (c.code[0] && !strcmp(c.code, code) && now - c.at < std::chrono::seconds(kDialsAfter)) return true;
    return false;
}

// The pair of a model code (n characters), or null. The list is sorted by code.
const StdPair* pair_of(const char* code, size_t n)
{
    int a = 0, b = kPairs - 1;
    while (a <= b) {
        const int m = (a + b) / 2;
        int c = strncmp(kStdPairs[m].code, code, n);
        if (!c && kStdPairs[m].code[n]) c = 1;
        if (!c) {
            if (s_v201)
                for (const char* l : kLater)
                    if (!strcmp(kStdDonors[kStdPairs[m].donor].code, l)) return nullptr;
            return &kStdPairs[m];
        }
        if (c < 0) a = m + 1; else b = m - 1;
    }
    return nullptr;
}

// --- the cabin's joints ---

struct Joint { float q[4], p[3]; };     // a turn (x, y, z, w) and a place, as in the game's table

// a, then b in a's own axes (the game's 0x00B30CE0).
void turn_mul(const float* a, const float* b, float* out)
{
    const float r[4] = {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
                        a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
    memcpy(out, r, sizeof r);
}
void turn_axis(float* q, int axis, float angle)
{
    float r[4] = {0, 0, 0, std::cos(angle * 0.5f)};
    r[axis] = std::sin(angle * 0.5f);
    turn_mul(q, r, q);
}
Joint joint_in(const Joint& parent, const Joint& j)
{
    Joint o;
    const float v[4] = {j.p[0], j.p[1], j.p[2], 0}, back[4] = {-parent.q[0], -parent.q[1], -parent.q[2], parent.q[3]};
    float t[4];
    turn_mul(parent.q, v, t);
    turn_mul(t, back, t);
    for (int i = 0; i < 3; i++) o.p[i] = parent.p[i] + t[i];
    turn_mul(parent.q, j.q, o.q);
    return o;
}

// The model's joints in the car, all in their rest place, the steering wheel's turned by `steer` (radians, within the joint's own
// limits). Joint record: +4 its parent, +0xF which limits hold (bit 0 / bit 3 the turn about x), +0x28 / +0x34 those limits, +0x40
// turn, +0x50 place, +0x5C three more angles. False when the model isn't as expected. `wheel`: the steering wheel's joint or -1.
bool cabin_joints(uint32_t model, uint32_t n, float steer, Joint* out, int* wheel)
{
    const uint32_t at = rd32(model + 0x9C), names = rd16(model + 0x9A), name_at = rd32(model + 0xA0);
    if (!guest(at, n * 0x80) || names > 256 || (names && !guest(name_at, names * 8))) return false;
    *wheel = -1;
    for (uint32_t i = 0; i < names; i++) {
        const uint32_t text = rd32(name_at + 8 * i), j = rd32(name_at + 8 * i + 4);
        if (j < n && guest(text, 9) && !memcmp(vm_base + text, "steering", 9)) *wheel = (int)j;
    }
    Joint own[kMaxJoints];
    int parent[kMaxJoints];
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t j = at + i * 0x80;
        for (int k = 0; k < 4; k++) own[i].q[k] = rdf(j + 0x40 + 4 * k);
        for (int k = 0; k < 3; k++) own[i].p[k] = rdf(j + 0x50 + 4 * k);
        for (int k = 2; k >= 0; k--) turn_axis(own[i].q, k, rdf(j + 0x5C + 4 * k));
        parent[i] = (int16_t)rd16(j + 4);
        if (parent[i] >= (int)n) return false;
        if ((int)i != *wheel) continue;
        const uint32_t limits = vm_base[j + 0xF];
        const float low = rdf(j + 0x28), high = rdf(j + 0x34);
        float a = steer;
        if ((limits & 1) && a < low) a = low;
        if ((limits & 8) && a > high) a = high;
        turn_axis(own[i].q, 0, a);
    }
    for (uint32_t i = 0; i < n; i++) {
        out[i] = own[i];
        uint32_t steps = 0;
        for (int p = parent[i]; p >= 0; p = parent[p]) {
            if (++steps > n) return false;               // a ring
            out[i] = joint_in(own[p], out[i]);
        }
        for (float f : out[i].q) if (!std::isfinite(f)) return false;
        for (float f : out[i].p) if (!std::isfinite(f)) return false;
    }
    return true;
}

// The steering wheel's angle in the captured car this picture is drawn from: what its own function for it (the class's table
// +0x78; 2.11 0x002A6240, the same words in 2.17 and 2.01) works out from the two captured moments. Another class: straight on.
bool captured_steer(uint32_t car, float* angle)
{
    const uint32_t view = rd32(car + s_view_in_car);
    if (!guest(view, 0x20) || !guest(rd32(view), 0x7C)) return false;
    const uint32_t entry = rd32(rd32(view) + 0x78);
    if (!guest(entry, 4)) return false;
    const uint32_t code = rd32(entry);
    static const uint32_t kWords[6] = {0x81230010, 0x81630014, 0xC003001C, 0xC0230018, 0xC1A90060, 0xC18B0060};
    if (!guest(code, sizeof kWords)) return false;
    for (int i = 0; i < 6; i++) if (rd32(code + 4 * i) != kWords[i]) return false;
    const uint32_t a = rd32(view + 0x10), b = rd32(view + 0x14);
    if (!guest(a, 0x64) || !guest(b, 0x64)) return false;
    const float v = rdf(view + 0x18) * rdf(a + 0x60) + rdf(view + 0x1C) * rdf(b + 0x60);
    if (!std::isfinite(v)) return false;
    *angle = v;
    return true;
}

// The calls of this thread that run on a frame of ours: that frame and the caller's own stack pointer. The wrapped function can't
// come back to itself (in 2.11 the eleven functions it reaches call nothing through a pointer and never it), so one place would do;
// kept per call all the same. The stack grows down: a call still running has its frame above the stack pointer of any call it
// makes, so an entry at or below that is a call the game left without returning (its longjmp), and is dropped.
struct Lowered { uint32_t frame, sp; };
struct LoweredList {
    Lowered e[4];
    int n = 0;
    void drop(uint32_t sp) { while (n && e[n - 1].frame <= sp) n--; }
    bool full() const { return n == 4; }
    void add(uint32_t frame, uint32_t sp) { e[n++] = {frame, sp}; }
    // The caller's stack pointer when the call that ends ran on a frame of ours, else 0.
    uint32_t end(uint32_t r1) { return n && e[n - 1].frame == r1 ? e[--n].sp : 0; }
};
thread_local LoweredList t_lowered;

const char* how_text(char h) { return h == 't' ? "the same car" : h == 'f' ? "its family" : "the maker's nearest in size"; }

void loaded()
{
    const char* v = getenv("GT5_STD_COCKPIT");
    if (!(v && atoi(v) != 0)) return;
    unsigned at = 0;
    if (!gt5_ppu_hook_in_build("car_info", &at, nullptr) || !gt5_ppu_hook_in_build("modfile_alias", nullptr, nullptr)) {
        fprintf(stderr, "[std-cockpit] not for this version of the game (it needs 2.01, 2.11 or 2.17): standard cars keep the game's own "
                        "view\n");
        return;
    }
    if (at == 0x0035B7CC) { s_info_in_car = 0x370; s_view_in_car = 0x1154; s_v201 = true; }
    g_on = true;
    if (!gt5_ppu_hook_in_build("cabin_joints", nullptr, nullptr))
        fprintf(stderr, "[std-cockpit] the steering wheel can't be placed in this version of the game: most of these cabins have none\n");
    fprintf(stderr, "[std-cockpit] on: %d standard cars get the cockpit of one of %d premium cars (hook at 0x%08X)\n", kPairs, kDonors,
            at);
}

struct AtLoad { AtLoad() { ps3_on_loaded(loaded); } } g_at_load;

}  // namespace

// For the menu: whether this copy of the game can have it.
extern "C" int gt5_stdcockpit_found(void)
{
    return gt5_ppu_hook_in_build("car_info", nullptr, nullptr) && gt5_ppu_hook_in_build("modfile_alias", nullptr, nullptr) ? 1 : 0;
}

extern "C" int gt5_stdcockpit_on(void) { return g_on.load(std::memory_order_relaxed) ? 1 : 0; }

// gt5_modfiles.cpp's path lookup hook (the game holds its device list's lock there: a look-up in a fixed list, no file
// work): 1 and the path to use for `key` (normalised: "car/interior/00030002"), or 0 = as the game asked.
extern "C" int gt5_stdcockpit_alias(const char* key, char* out, size_t cap)
{
    if (!g_on.load(std::memory_order_relaxed) || !key || strncmp(key, "car/", 4) != 0) return 0;
    const bool cabin = !strncmp(key + 4, "interior/", 9), dials = !cabin && !strncmp(key + 4, "meter/", 6);
    if (!cabin && !dials) return 0;
    const char* code = key + (cabin ? 13 : 10);
    const size_t n = strlen(code);
    if (!n || n > 12 || strchr(code, '/')) return 0;
    const char* what = cabin ? "cockpit" : "dials";
    const StdPair* p = pair_of(code, n);
    if (!p) {
        if (first(key)) fprintf(stderr, "[std-cockpit] the game asks for the %s of %s: a premium car or one without a pair, its own\n",
                                what, code);
        return 0;
    }
    if (dials && !cabin_was_asked(p->code)) return 0;     // a menu shows the car: the game's own way
    const StdDonor& d = kStdDonors[p->donor];
    const int l = snprintf(out, cap, "/car/%s/%s", cabin ? "interior" : "meter", d.code);
    if (l < 0 || (size_t)l >= cap) return 0;
    if (cabin) cabin_asked(p->code);
    if (first(key)) fprintf(stderr, "[std-cockpit] the game asks for the %s of %s (%s): %s's (%s), %s\n", what, p->label, p->code, d.label,
                            d.code, how_text(p->how));
    return 1;
}

// src/native/ppu_natives.txt, hook:car_info: runs after the game's function that hands out a car's info file in memory (r3 on
// entry the car's holder of it; the result the info, 0 while it is not loaded).
extern "C" void gt5_hook_car_info(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    if (!g_on.load(std::memory_order_relaxed)) return;
    const uint32_t info = (uint32_t)ctx->gpr[3], car = (uint32_t)r3 - s_info_in_car;
    if (!guest(info, 0x80) || (info & 3) || !guest(car, s_info_in_car + 4)) return;
    if (vm_base[info + 1] & 0x20) return;            // a real cabin already: the game's own bit, or done here
    if (!vm_base[car + kCabinInCar]) return;         // a car without its cabin
    const char* name = (const char*)vm_base + car + kNameInCar;
    const size_t n = strnlen(name, 12);
    if (n < 4) return;
    const StdPair* p = pair_of(name, n);
    if (!p) return;
    const uint32_t places = rd32(info + 0x40), at = rd32(info + 0x44);
    char key[40];
    snprintf(key, sizeof key, "info/%s", p->code);
    if (places <= kWheel || places > 64 || !guest(at, places * kPlace)) {
        if (first(key)) fprintf(stderr, "[std-cockpit] %s (%s): its info file has %u places, no driver's eye: left as it is\n", p->label,
                                p->code, places);
        return;
    }
    const StdDonor& d = kStdDonors[p->donor];
    const uint32_t eye = at + kEye * kPlace, wheel = at + kWheel * kPlace;
    const float e[3] = {rdf(eye), rdf(eye + 4), rdf(eye + 8)};
    for (int i = 0; i < 3; i++) wrf(eye + 4 * i, d.eye[i]);
    for (int i = 0; i < 3; i++) wrf(wheel + 4 * i, d.wheel[i]);
    wrf(wheel + 16, d.wheel[3]);
    wrf(wheel + 20, d.wheel[4]);
    vm_base[info + 1] |= 0x20;                       // last: the bit is also the mark that this is done
    if (first(key)) fprintf(stderr, "[std-cockpit] %s (%s): cabin lit as a real one, the driver's eye %.3f %.3f %.3f -> %.3f %.3f %.3f "
                                    "(%s's)\n", p->label, p->code, e[0], e[1], e[2], d.eye[0], d.eye[1], d.eye[2], d.label);
}

// src/native/ppu_natives.txt, wrap:cabin_joints: the function that works out a model's joint matrices for a car (r3 the model, r4
// the car's table of joints or 0; r31 the car, in both its callers). For a cabin with more joints than the table has, r4 becomes
// a table of the cabin's own, in a frame under the caller's as any function makes one; the game's function then runs as ever.
extern "C" int gt5_pre_cabin_joints(ppu_context* ctx)
{
    if (!g_on.load(std::memory_order_relaxed)) return 0;
    const uint32_t sp = (uint32_t)ctx->gpr[1];
    t_lowered.drop(sp);
    const uint32_t model = (uint32_t)ctx->gpr[3], table = (uint32_t)ctx->gpr[4], car = (uint32_t)ctx->gpr[31];
    if (!guest(model, 0xA4) || !guest(car, s_view_in_car + 4) || rd32(car + kCabinModel) != model) return 0;
    const uint32_t from = rd32(car + kJointsFrom), to = rd32(car + kJointsTo), n = rd16(model + 0x98);
    if (table && table != from) return 0;
    const uint32_t have = from && to > from ? (to - from) / 32 : 0;
    if (n <= have || n < kMinJoints || n > kMaxJoints) return 0;     // the car's own table will do: every premium car
    Joint j[kMaxJoints];
    int wheel;
    float steer = 0;
    const bool captured = captured_steer(car, &steer);
    // The game's function reads 28 of each joint's 32 bytes, in single words, and nothing behind the last joint.
    if (!cabin_joints(model, n, steer, j, &wheel)) return 0;
    const uint32_t size = 0x80 + n * 32;
    if (sp < size || !guest(sp - size, size) || t_lowered.full()) return 0;
    const uint32_t frame = sp - size, mine = frame + 0x80;
    wr32(frame, 0);
    wr32(frame + 4, sp);
    for (uint32_t i = 0; i < n; i++) {
        for (int k = 0; k < 4; k++) wrf(mine + i * 32 + 4 * k, j[i].q[k]);
        for (int k = 0; k < 3; k++) wrf(mine + i * 32 + 16 + 4 * k, j[i].p[k]);
        wr32(mine + i * 32 + 28, 0);
    }
    ctx->gpr[1] = frame;
    ctx->gpr[4] = mine;
    t_lowered.add(frame, sp);
    char key[40];
    snprintf(key, sizeof key, "joints/%u/%u/%d/%d", n, have, wheel, captured);
    if (first(key)) fprintf(stderr, "[std-cockpit] the cabin has %u joints, the car %u: placed from the cabin's own model, %s%s\n", n, have,
                            wheel < 0 ? "no joint for a steering wheel" : "with the steering wheel",
                            wheel < 0 || captured ? "" : " (straight on: no captured angle)");
    return 0;
}
extern "C" void gt5_hook_cabin_joints(ppu_context* ctx, uint64_t, uint64_t, uint64_t, uint64_t)
{
    if (const uint32_t sp = t_lowered.end((uint32_t)ctx->gpr[1])) ctx->gpr[1] = sp;
}
