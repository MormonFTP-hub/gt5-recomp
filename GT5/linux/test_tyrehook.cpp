// test_tyrehook.cpp - the tyres that live in the game's own memory (src/gt5_tyres.cpp), on made-up cars, without the game: off means
// not one byte changes; in a race the grip, the gauge and the wear are ours and the slip angle is put back to the bit; new tyres, a
// restart, a played-back car, numbers that can't be; and what the wheel and the display are told.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../src/gt5_flatsound.h"
#include "../src/gt5_tyres.h"
#include "ppu_context.h"
#include "../libs/hardware/wheel.h"

extern "C" uint8_t* vm_base;
uint8_t* vm_base;
static int s_tyres, s_lan, s_ghosts, s_wear = 1;
static unsigned s_addr = 0x0057586C;
static void (*s_told)(const char*, const char*, const char*, void*);
extern "C" int gt5_setting_int(const char* k, int d) { return !strcmp(k, "GT5_TYRES") ? s_tyres : !strcmp(k, "GT5_TYRE_WEAR") ? s_wear : d; }
extern "C" int gt5_setting_bool(const char* k, int d) { return !strcmp(k, "GT5_LAN") ? s_lan : !strcmp(k, "GT5_GHOSTS") ? s_ghosts : d; }
extern "C" void gt5_settings_on_change(const char*, void (*fn)(const char*, const char*, const char*, void*), void*) { s_told = fn; }
extern "C" int gt5_ppu_hook_in_build(const char*, unsigned* a, int*) { if (a) *a = s_addr; return 1; }
extern "C" void gt5_telemetry_refresh_soon(void) {}
extern "C" void gt5_damage_before(uint32_t) {}
extern "C" void gt5_damage_bend(uint32_t) {}
extern "C" void gt5_damage_step(uint32_t) {}
extern "C" int gt5_rewind_part(const char*, uint32_t, void (*)(void*), void (*)(const void*)) { return 1; }      // (test_rewind_parts.cpp)
extern "C" int gt5_rewind_part_moves(const char*, void (*)(void*, uint32_t (*)(uint32_t))) { return 1; }
static int s_again;
extern "C" int gt5_rewind_again(void) { return s_again; }
static void (*s_sound)(float*, unsigned);
extern "C" void cellAudio_set_add(void (*add)(float*, unsigned)) { s_sound = add; }
static WheelTyres s_wheel;
static int s_wheel_want, s_wheel_got;
extern "C" int wheel_host_tyres_wanted(void) { return s_wheel_want; }
extern "C" void wheel_host_tyres(const WheelTyres* t) { s_wheel = *t; s_wheel_got++; }

extern "C" void gt5_hook_tyre_grip(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t);
extern "C" void gt5_hook_tyre_step(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t);
static int s_mode = -1, s_entrants = 16;
extern "C" int gt5_event_mode(void) { return s_mode; }
extern "C" void gt5_tyres_race_enter(ppu_context*);

static int s_bad, s_all;
static uint32_t s_rnd = 1;
static int rnd() { s_rnd ^= s_rnd << 13; s_rnd ^= s_rnd >> 17; s_rnd ^= s_rnd << 5; return (int)(s_rnd >> 8); }       // the same numbers on every system
static void ok(bool b, const char* what)
{
    s_all++;
    if (!b) s_bad++;
    printf("  %s %s\n", b ? "PASS" : "FAIL", what);
}
static void w32(uint32_t a, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + a, &v, 4); }
static void w16(uint32_t a, int v) { vm_base[a] = (uint8_t)(v >> 8); vm_base[a + 1] = (uint8_t)v; }
static uint32_t r32(uint32_t a) { uint32_t v; memcpy(&v, vm_base + a, 4); return __builtin_bswap32(v); }
static void wf(uint32_t a, float f) { uint32_t v; memcpy(&v, &f, 4); w32(a, v); }
static float rf(uint32_t a) { const uint32_t v = r32(a); float f; memcpy(&f, &v, 4); return f; }

enum : uint32_t { kMem = 8u << 20, kE = 0x20000, kImpl = 0x21000, kRace = 0x22000, kData = 0x23000, kCurve = 0x24000, kCars = 0x100000, kCar = 0x8000 };
struct Layout { uint32_t surface, table, tyres, axle; };
static Layout L = { 0x129, 0x1100, 0x4D0, 0x11D0 };
struct Car {
    uint32_t ctx, p, s, c;
    explicit Car(int i) : ctx(kCars + kCar * (uint32_t)i), p(ctx + 0x100), s(ctx + 0x1000), c(ctx + 0x3000) {}
    uint32_t w(int i) const { return p + 0x70 + 0x14Cu * (uint32_t)i; }
};

static void put_car(int n, bool wears, float mu = 1.35f)
{
    Car c(n);
    memset(vm_base + c.ctx, 0, kCar);
    w32(c.ctx, kE); w32(c.ctx + 8, c.p); w32(c.ctx + 12, c.s); w32(c.ctx + 16, c.c);
    wf(c.p + 0x5C8, 1.0f / 59.94f);
    vm_base[c.p + 0x650] = wears;
    w32(c.p + 8, 0xC0000000u);              // karts have these; they say nothing about wear (the low word would)
    wf(c.s + L.axle, 7000.0f); wf(c.s + L.axle + 4, 6400.0f);
    for (int a = 0; a < 2; a++) for (int k = 0; k < 24; k++) vm_base[c.s + L.table + (uint32_t)a * 24 + (uint32_t)k] = (uint8_t)(k == 5 ? a * 3 + 1 : a * 3);
    for (uint32_t t = 0; t < 6; t++) {
        const uint32_t b = c.s + L.tyres + t * 0x208;
        wf(b + 0x0C, 0.2f); wf(b + 0x10, mu);
        w16(b + 0x74, 6); w32(b + 0x78, kCurve); w32(b + 0x7C, kCurve + 0x40);
    }
    for (int i = 0; i < 4; i++) {
        const uint32_t w = c.w(i);
        vm_base[w + L.surface] = 0;
        wf(w + 0x90, 1.0f); wf(w + 0xE8, 25.0f); wf(w + 0xEC, 25.0f); wf(w + 0xF0, 32.0f);
        wf(c.c + 0x60u * (uint32_t)i + 0x50, 273.15f + 32.0f);
    }
}
// One vblank of a car as the game does it, as far as the tyres go. slip: the angle; locked: that wheel stands.
static float s_take = 0.0f;                     // what the game takes off the tread in a step
static std::vector<float> s_most;               // each wheel's own most before the hook
static bool s_slip_back = true;
static void tick(int n, float speed, float slip, int locked = -1, float x = 0.0f)
{
    Car c(n);
    ppu_context ctx;
    memset(&ctx, 0, sizeof ctx);
    const bool wears = vm_base[c.p + 0x650] != 0;
    wf(c.p + 0x7C4, speed);
    s_most.clear();
    uint32_t bits[4];
    for (int i = 0; i < 4; i++) {
        const uint32_t w = c.w(i);
        const float load = i < 2 ? 3500.0f : 3200.0f;
        wf(w + 0x88, load); wf(w + 0x58, i < 2 ? slip : slip * 0.8f); wf(w + 0x18, slip);
        wf(w + 0x64, speed); wf(w + 0x60, -speed * tanf(slip)); wf(w + 0x68, i == locked ? 0.0f : speed);
        s_most.push_back(1.35f * load * (wears ? rf(w + 0x90) : 1.0f));
        wf(w + 0x8C, s_most.back());
        bits[i] = r32(w + 0x58);
        for (uint32_t q = 0; q < 3; q++) wf(c.c + 0x60u * (uint32_t)i + 0x1C + 4 * q, q == 0 ? x + (i < 2 ? 2.6f : 0.0f) : q == 1 ? (i & 1 ? -0.8f : 0.8f) : 0.1f);
    }
    gt5_hook_tyre_grip(&ctx, c.ctx, 0, 0, 0);
    for (int i = 0; i < 4; i++) {
        const uint32_t w = c.w(i);
        const float a = fabsf(rf(w + 0x58)), share = a < 0.12f ? a / 0.12f : 1.0f, most = rf(w + 0x8C);
        wf(w + 0xB0, copysignf(share * most * 0.95f, slip));
        wf(w + 0xC0, i == locked ? -0.9f * most : 0.0f);
        // the game's own temperatures drift a little, and it wears the tread
        for (uint32_t t = 0xE8; t <= 0xF0; t += 4) wf(w + t, rf(w + t) - 0.02f);
        if (wears) wf(w + 0xF4, fminf(rf(w + 0xF4) + s_take, 1.0f));
        if (wears) wf(w + 0x90, 1.0f - 0.2f * rf(w + 0xF4));
    }
    gt5_hook_tyre_step(&ctx, c.ctx, 0, 0, 0);
    for (int i = 0; i < 4; i++) s_slip_back = s_slip_back && r32(c.w(i) + 0x58) == bits[i];
}
static void enter(int type, int online)
{
    w32(kImpl + 0xA6C, kRace); w32(kRace + 4, kData); w16(kData + 4, type); w16(kData + 0x36, s_entrants); vm_base[kData + 0x48] = (uint8_t)online;
    ppu_context ctx;
    memset(&ctx, 0, sizeof ctx);
    ctx.gpr[3] = kImpl;
    gt5_tyres_race_enter(&ctx);
}
static uint64_t sum()                            // of the cars; what the race is, the test itself writes
{
    uint64_t h = 1469598103934665603ull;
    for (uint32_t i = kCars; i < kMem; i++) h = (h ^ vm_base[i]) * 1099511628211ull;
    return h;
}
// The made-up game without us: what memory looks like after the same ticks.
static uint64_t plain(int ticks, bool wears)
{
    for (int n = 0; n < 3; n++) put_car(n, wears);
    s_slip_back = true;
    for (int t = 0; t < ticks; t++) for (int n = 0; n < 3; n++) tick(n, 40.0f, 0.05f, -1, 0.67f * (float)t);
    return sum();
}
static void release(const char* name, unsigned addr, Layout l)
{
    printf("%s\n", name);
    s_addr = addr; L = l;
    memset(vm_base, 0, kMem);
    wf(kE + 0x28, 25.0f);
    const float cx[6] = { 0.0f, 0.03f, 0.06f, 0.12f, 0.3f, 1.5f }, cy[6] = { 0.0f, 0.5f, 0.8f, 1.0f, 0.97f, 0.8f };
    for (uint32_t i = 0; i < 6; i++) { wf(kCurve + 4 * i, cx[i]); wf(kCurve + 0x40 + 4 * i, cy[i]); }
    s_tyres = s_lan = s_ghosts = s_wheel_want = 0; s_wear = 1; s_take = 0.00002f;
    gt5_tyres_start();

    // Nothing of it with the switch off, nor where it doesn't belong.
    enter(0, 0);
    const uint64_t off_w = plain(120, true), off = plain(120, false);
    ok(!gt5_tyres_now(), "off: no race has them");
    s_tyres = 1; s_told("GT5_TYRES", "", "1", nullptr);
    ok(plain(120, true) == off_w, "turned on in the middle of a race: nothing changes until the next one");
    for (int type : { 1, 2, 3, 4 }) { enter(type, 0); ok(!gt5_tyres_now() && plain(120, true) == off_w, "a trial or a demonstration: not one byte"); }
    enter(0, 1); ok(!gt5_tyres_now() && plain(120, false) == off, "online: not one byte");
    s_lan = 1; enter(0, 0); ok(plain(120, true) == off_w, "LAN play: not one byte"); s_lan = 0;
    s_ghosts = 1; enter(0, 0); ok(plain(120, true) == off_w, "ghost sharing: not one byte"); s_ghosts = 0;

    for (int m : { 1, 2, 3, 5, 6, 7, 12, 20 }) { s_mode = m; enter(0, 0); ok(!gt5_tyres_now() && plain(120, true) == off_w, "a licence test or a special event: not one byte"); }
    s_mode = -1; s_entrants = 1; enter(0, 0); ok(!gt5_tyres_now() && plain(120, true) == off_w, "one car alone, kind not known: not one byte");
    s_mode = 4; enter(0, 0); ok(gt5_tyres_now() == 1, "a career race has them");
    s_mode = 0; s_entrants = 16;

    // A race.
    enter(0, 0);
    ok(gt5_tyres_now() == 1, "a race against others has them");
    for (int n = 0; n < 3; n++) put_car(n, true);
    vm_base[Car(2).p + 3] = 4;                                   // played back
    Car me(0), other(1), ghost(2);
    gt5_tyres_take(me.p);
    s_slip_back = true;
    float first = 0.0f, last = 0.0f;
    for (int t = 0; t < 60 * 60; t++) {
        const float a = 0.085f * sinf((float)t * 0.01f), x = 45.0f / 59.94f * (float)(t % 6000);
        for (int n = 0; n < 3; n++) tick(n, 45.0f, a, -1, x);
        if (t == 5) first = rf(other.w(0) + 0x8C) / (1.35f * 3500.0f);
        last = rf(other.w(0) + 0x8C) / (1.35f * 3500.0f);
    }
    printf("    grip against the game's own tyre: %.3f at the start, %.3f after a minute of bends; gauge %.0f; worn %.4f\n", first, last, rf(other.w(0) + 0xE8), rf(other.w(0) + 0xF4));
    ok(first > 0.85f && first < 1.0f, "cold tyres hold less");
    ok(last > first + 0.01f && last > 0.97f && last < 1.05f, "warm ones what the game's do");
    ok(s_slip_back, "the slip angle is what the game made it, to the bit");
    ok(rf(other.w(0) + 0xE8) > 100.0f && rf(other.w(0) + 0xE8) < 145.0f && rf(other.w(0) + 0xEC) == rf(other.w(0) + 0xE8), "the game's gauge shows them warm");
    ok(rf(other.w(0) + 0xF4) > 0.6f * 3600 * s_take && rf(other.w(0) + 0xF4) < 1.8f * 3600 * s_take, "they wear about as fast as the game has it");
    ok(rf(ghost.w(0) + 0x8C) == s_most[0] || rf(ghost.w(0) + 0xE8) < 25.0f, "a car that is played back is left alone");
    Gt5TyreShow t;
    ok(gt5_tyres_read(&t) == 1 && t.bar[0] > 1.0f && t.bar[0] < 3.5f && t.strip[0][1] > 50.0f && t.grip[0] > 0.9f, "the display has the player's");
    ok(t.flat[0] < 0.05f, "no flat spot without a locked wheel");

    // A locked wheel, a second long.
    for (int k = 0; k < 60; k++) tick(0, 40.0f, 0.0f, 0, 5000.0f + 0.67f * (float)k);
    gt5_tyres_read(&t);
    printf("    a second of a locked wheel at 144 km/h: %.2f mm flat; the others %.2f\n", t.flat[0], t.flat[1]);
    ok(t.flat[0] > 0.5f && t.flat[1] < 0.05f, "it is flat where it stood");
    float most = 0.0f, least = 1.0f;
    for (int k = 0; k < 120; k++) { tick(0, 12.0f, 0.0f, -1, 5100.0f + 0.2f * (float)k); const float s = gt5_tyres_shake(); most = fmaxf(most, s); least = fminf(least, s); }
    ok(most > 0.1f && least < most * 0.5f, "the controller feels it once a turn");
    ok(s_sound != nullptr, "and it is heard");
    if (s_sound) {
        std::vector<float> b(2 * 256 * 60, 0.0f);
        float top = 0.0f;
        for (int k = 0; k < 60; k++) s_sound(&b[(size_t)k * 512], 256);
        for (float v : b) top = fmaxf(top, fabsf(v));
        ok(top > 0.005f && top < 0.3f, "at a loudness that fits");
    }

    // The pits: the game puts new ones on.
    for (int i = 0; i < 4; i++) { const uint32_t w = me.w(i); wf(w + 0xF4, 0.0f); wf(w + 0x90, 1.0f); wf(w + 0xE8, 25.0f); wf(w + 0xEC, 25.0f); wf(w + 0xF0, 32.0f); }
    tick(0, 5.0f, 0.0f);
    gt5_tyres_read(&t);
    ok(t.flat[0] < 0.01f && t.worn[0] < 0.001f, "new tyres in the pits: no flat spot, no wear");
    ok(rf(other.w(0) + 0xF4) > 0.01f, "and the others keep theirs");

    // Numbers that can't be.
    {
        Car c(1);
        const uint32_t junk[5] = { 0x7FC00000u, 0x7F800000u, 0xFF800000u, 0x7F7FFFFFu, 0xDEADBEEFu };
        ppu_context ctx;
        memset(&ctx, 0, sizeof ctx);
        const auto sane_again = [&] {
            put_car(1, true);
            bool sane = true;
            s_slip_back = true;
            for (int k = 0; k < 600; k++) { tick(1, 40.0f, 0.05f); for (int i = 0; i < 4; i++) { const float g = rf(c.w(i) + 0x8C), h = rf(c.w(i) + 0xE8); sane = sane && g > 1000.0f && g < 6000.0f && h >= 20.0f && h <= 190.0f; } }
            return sane && s_slip_back;
        };
        // One number at a time, in a car that is all right otherwise: what is wrong with it must not stay in the tyre.
        int one = 0;
        for (uint32_t o = 0x10; o < 0x120; o += 4) for (uint32_t j : junk) {
            put_car(1, true);
            for (int k = 0; k < 5; k++) tick(1, 40.0f, 0.05f);
            for (int i = 0; i < 4; i++) w32(c.w(i) + o, j);
            for (int k = 0; k < 2; k++) { gt5_hook_tyre_grip(&ctx, c.ctx, 0, 0, 0); gt5_hook_tyre_step(&ctx, c.ctx, 0, 0, 0); }
            if (!sane_again()) { if (one++ < 5) printf("    +%X = %08X stays\n", o, j); }
        }
        ok(!one, "one number that can't be, then all as it should be");
        for (int k = 0; k < 20000; k++) {
            if (k % 40 == 0) { put_car(1, true); tick(1, 40.0f, 0.05f); }      // else nothing but nonsense is left after a while, and all of it is left out
            for (uint32_t o = 0x10; o < 0x120; o += 4) if (rnd() % 60 == 0 && !(o >= 0xE8 && o <= 0xF4)) w32(c.w(rnd() % 4) + o, junk[rnd() % 5]);
            for (uint32_t o = 0; o < 0x180; o += 4) if (rnd() % 60 == 0) w32(c.c + o, junk[rnd() % 5]);
            gt5_hook_tyre_grip(&ctx, c.ctx, 0, 0, 0);
            gt5_hook_tyre_step(&ctx, c.ctx, 0, 0, 0);
        }
        ok(sane_again(), "20000 steps of nonsense, then all as it should be");
        for (uint32_t bad : { 0u, 0xFFFFFFFFu, 0xE0000000u }) { gt5_hook_tyre_grip(&ctx, bad, 0, 0, 0); gt5_hook_tyre_step(&ctx, bad, 0, 0, 0); }
        ok(true, "a car that isn't there: nothing happens");
    }

    // A race without wear: the game's field stays what it is, so nobody drives into the pits.
    enter(0, 0);
    for (int n = 0; n < 2; n++) put_car(n, false);
    for (int k = 0; k < 3000; k++) for (int n = 0; n < 2; n++) tick(n, 45.0f, 0.08f, -1, 0.75f * (float)k);
    gt5_tyres_read(&t);
    ok(rf(me.w(0) + 0xF4) == 0.0f && t.worn[0] > 0.0f, "a race without wear: ours wear, the game's number stays 0");

    // The road takes rubber lap after lap; a restart (new tyres on every car in the same moment) begins with a clean one.
    for (int k = 0; k < 6000; k++) for (int n = 0; n < 2; n++) tick(n, 45.0f, 0.09f, -1, 7000.0f + 0.75f * (float)(k % 200));
    gt5_tyres_read(&t);
    const float laid = t.rubber;
    const auto anew = [&](int n) { Car c(n); for (int i = 0; i < 4; i++) for (uint32_t o = 0xE8; o <= 0xF0; o += 4) wf(c.w(i) + o, 25.0f); };
    anew(0);
    for (int k = 0; k < 40; k++) for (int n = 0; n < 2; n++) tick(n, 45.0f, 0.0f, -1, 7000.0f + 0.75f * (float)k);
    gt5_tyres_read(&t);
    const float pits = t.rubber;
    for (int k = 0; k < 100; k++) for (int n = 0; n < 2; n++) tick(n, 45.0f, 0.0f, -1, 7000.0f + 0.75f * (float)k);
    anew(0); anew(1);
    for (int k = 0; k < 40; k++) for (int n = 0; n < 2; n++) tick(n, 45.0f, 0.0f, -1, 7000.0f + 0.75f * (float)k);
    gt5_tyres_read(&t);
    printf("    rubber under the car: %.2f after thirty laps, %.2f after one car's stop, %.2f after a restart\n", laid, pits, t.rubber);
    ok(laid > 0.3f && pits >= laid, "the line takes rubber, one car's stop leaves it there");
    s_again = 1;
    for (int k = 0; k < 6000; k++) for (int n = 0; n < 2; n++) tick(n, 45.0f, 0.09f, -1, 9000.0f + 0.75f * (float)(k % 200));
    gt5_tyres_read(&t);
    ok(t.rubber < 0.3f, "seconds driven again after a rewind lay none");
    s_again = 0;
    ok(t.rubber < 0.3f, "a restart begins on a clean road");

    // The wheel: with the tyres on or off.
    s_wheel_want = 1; s_wheel_got = 0;
    tick(0, 45.0f, 0.06f);
    ok(s_wheel_got == 0, "a car driven with a controller: the wheel is told nothing");
    vm_base[me.p + 0x5E0] = 3;
    tick(0, 45.0f, 0.06f);
    ok(s_wheel_got == 1 && s_wheel.speed == 45.0f && s_wheel.load[0] == 3500.0f && s_wheel.usual[0] == 3500.0f && s_wheel.fy[0] > 0.0f && fabsf(s_wheel.steer - 0.06f) < 1e-6f, "one with a wheel: its front tyres");
    vm_base[other.p + 0x5E0] = 3;
    s_wheel_got = 0;
    for (int k = 0; k < 10; k++) for (int n = 0; n < 2; n++) tick(n, 45.0f, n ? -0.03f : 0.06f);
    ok(s_wheel_got == 10 && s_wheel.steer > 0.0f, "two cars driven with a wheel: only the player's");
    printf("    highest side force at %.3f and %.3f rad\n", s_wheel.peak[0], s_wheel.peak[1]);
    ok(s_wheel.peak[0] > 0.10f && s_wheel.peak[0] < 0.15f, "with the slip its tyre holds most at");
    s_tyres = 0; s_told("GT5_TYRES", "1", "", nullptr); enter(1, 0);
    put_car(0, true); vm_base[me.p + 0x5E0] = 3;
    const uint64_t before = sum();
    s_wheel_got = 0;
    ppu_context ctx; memset(&ctx, 0, sizeof ctx);
    gt5_hook_tyre_grip(&ctx, me.ctx, 0, 0, 0); gt5_hook_tyre_step(&ctx, me.ctx, 0, 0, 0);
    ok(s_wheel_got == 1 && sum() == before, "the wheel's force from the tyres alone: told, and not one byte of the game changed");
    ok(!gt5_tyres_read(&t) && gt5_tyres_shake() == 0.0f, "and no display");
}

int main()
{
    vm_base = (uint8_t*)calloc(1, kMem);
    release("1.00", 0x0057586C, { 0x129, 0x1100, 0x4D0, 0x11D0 });
    release("2.11", 0x004D4394, { 0x135, 0x10EC, 0x4BC, 0x11BC });
    printf("%d of %d wrong\n", s_bad, s_all);
    return s_bad != 0;
}
