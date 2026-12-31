// gt5_director.cpp - replays like on television (GT5_DIRECTOR): while a replay plays, the port chooses who is in the picture and from
// where. What it chooses is worked out in gt5_director_plan.h; here is only how that gets into the game.
//
// The camera of a replay is GTCamera::CameraSpectator. Once a step (vtable slot 29) it takes over what the game's trackside cameras or
// the car's own see: right, up and back of the view, its place, the field of view, "this is another picture than the one before". The
// function descriptor of that step points at camera_step from when the setting is first on; the game's own step runs first, always.
//   - The first time a replay plays, its file is looked for by the head the game has in memory, read, and planned in a thread of ours.
//   - Then every step has its shot. One of the game's cameras: only the car is asked for, as the game's script does it (a message to the
//     camera unit). One of ours: its view is written over the game's.
//   - The race display follows: it shows the car it is told, and the script tells it the same car as the camera.
// Nothing is done while the car's own cameras are chosen (the game's camera button), in Photo Mode, in a race, or when the game shows
// something else than the replay's cameras. When the player takes another car, that one stays for kStay steps.
//
// The ground: the race's drivers are given the road's surface when a track is loaded (GTPilot::DriverControl, slot 5). Where that wasn't
// seen, or isn't of the replay's track, only cameras are used that need no ground.
//
// Log: [director] on; the replay: .. steps, .. cars, read in .. ms; .. shots planned in .. ms, .. % by our cameras, ground or not;
//      shot N at .. s: car C, camera; the player takes car C; .. steps in all; why not, if not.
#include "gt5_director_file.h"                          // before windows.h, which has a "near" and a "far" of its own

#include <atomic>
#include <chrono>
#include <exception>
#include <memory>
#include <thread>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#endif

#include "ppu_context.h"
#include "gt5_find.h"
#include "gt5_replayend.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*));
extern "C" PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
extern "C" int gt5_setting_bool(const char* key, int if_unset);
extern "C" void gt5_settings_on_change(const char* key, void (*fn)(const char*, const char*, const char*, void*), void* user);
extern "C" uint32_t gt5_telemetry_org(void);           // gt5_telemetry.cpp: the race's Organizer
extern "C" void gt5_ticks_wrap_for_telemetry(void);    // gt5_ticks.cpp: so that it is known

struct gt5_func_entry { uint64_t addr; void (*func)(ppu_context*); const char* name; };
extern "C" const gt5_func_entry function_table[];
extern "C" const uint64_t function_table_count;

namespace {

using namespace director;
typedef void (*Lifted)(ppu_context*);
const unsigned kStay = 900;                            // steps: 15 s of the replay

// In the camera: which source it takes (0 the replay's cameras), where the list of them is chosen, the state of the step before. In the
// camera unit's data: the camera in charge, the messages (count, first). In the Organizer: the camera unit, the race display, its car.
struct Where { int rel; uint32_t data, source, two_lists, before, current, asked, ask, unit, display, shown; };
const Where kWhere[] = {
    {GT5_REL_EU100, 0, 0x9F8, 0, 0x390, 0xD060, 0xDBF8, 0xDAD8, 0xAA0, 0xADC, 0x4C4},
    {GT5_REL_AS100, 0, 0x9F8, 0, 0x390, 0xD060, 0xDBF8, 0xDAD8, 0xAA0, 0xADC, 0x4C4},
    {GT5_REL_AS201, 4, 0xD38, 0xD3C, 0x3A0, 0xD9A0, 0xE548, 0xE428, 0xAA8, 0xAE4, 0x554},
    {GT5_REL_211, 4, 0xD38, 0xD3C, 0x3A0, 0xD9B0, 0xE558, 0xE438, 0xAAC, 0xAE8, 0x5FC},
    {GT5_REL_JP211, 4, 0xD38, 0xD3C, 0x3A0, 0xD9B0, 0xE558, 0xE438, 0xAAC, 0xAE8, 0x5FC},
    {GT5_REL_217, 4, 0xD38, 0xD3C, 0x3A0, 0xD9B0, 0xE558, 0xE438, 0xAAC, 0xAE8, 0x5FC},
};
const uint32_t kState = 0x10, kUnit = 0x340;           // the camera's state in it, and its camera unit

uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
void wr32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
float rdf(uint32_t ea) { const uint32_t u = rd32(ea); float f; memcpy(&f, &u, 4); return f; }
void wrf(uint32_t ea, float f) { uint32_t u; memcpy(&u, &f, 4); wr32(ea, u); }
void wr3(uint32_t ea, V3 v) { wrf(ea, v.x); wrf(ea + 4, v.y); wrf(ea + 8, v.z); }
bool plausible(uint32_t ea) { return !(ea & 3u) && ea >= 0x00010000u && ea < 0xD0000000u; }
double now_s() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
V3 of_plan(V3 v) { return {v.x, v.z, -v.y}; }          // the plan's z is up, the game's y

struct Hook { uint32_t opd = 0; Lifted orig = nullptr; };
Hook s_camera, s_road;
const Where* s_at;
bool s_wrapped;
std::atomic<bool> s_on{false};
uint32_t s_runway;                                     // what holds the road's surface
SaveKey s_key;

void drain(ppu_context* ctx)
{
    while (g_trampoline_fn) { void (*tf)(void*) = g_trampoline_fn; g_trampoline_fn = nullptr; tf(ctx); }
}

// ---- one replay, read and planned beside the game ------------------------------------------------------------------------------------
struct Job {
    uint8_t head[kHead];
    int me = 0;
    std::vector<uint8_t> road;
    uint32_t road_at = 0;
    Plan plan;
    std::atomic<int> state{0};                         // 0 at work, 1 ready, -1 nothing to be done with it
};

void work(std::shared_ptr<Job> j)
{
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#endif
    const double t0 = now_s();
    try {
    auto no = [&](const char* why) { fprintf(stderr, "[director] %s: the game's own cameras\n", why); j->state.store(-1, std::memory_order_release); };
    if (s_key.name.empty()) return no("the key of the game's files wasn't found");
    const char* h = getenv("PS3_HDD0_ROOT");
    const std::vector<uint8_t> stream = key_stream(s_key);
    std::filesystem::path p;
    int differs = 0;
    if (!find_file(std::filesystem::path(h && *h ? h : "hdd0") / "game", stream, j->head, &p, &differs)) return no("the file of this replay isn't there");
    std::vector<uint8_t> d;
    if (!read_all(p, stream, &d)) return no("the file of this replay can't be read");
    const char* why = "";
    Plan& P = j->plan;
    if (!read_cars(d, j->me, &P.cars, &why)) { fprintf(stderr, "[director] (%s)\n", why); return no("this replay can't be read"); }
    d = std::vector<uint8_t>();
    const double t1 = now_s();
    rival::Block b;
    b.p = j->road.data(); b.size = (uint32_t)j->road.size(); b.base = j->road_at;
    Surface sf;
    const bool ground = !j->road.empty() && sf.read(b);
    if (!P.make(ground ? &sf : nullptr)) return no("nothing to plan with in this replay");
    j->road = std::vector<uint8_t>();
    P.road.sf = nullptr;
    double ours = 0, all = 0;
    for (const Shot& s : P.shots) { all += s.b - s.a; if (s.kind != TV) ours += s.b - s.a; }
    fprintf(stderr, "[director] the replay: %d steps, %d cars, the player's %d, read in %.0f ms (head: %d bytes other)%s%s\n", P.cars.frames(), P.cars.n, P.cars.me,
            (t1 - t0) * 1000, differs, *why ? "; not to its end: " : "", why);
    fprintf(stderr, "[director] %d shots planned in %.0f ms, %.0f %% by our cameras; %s, a lap of %.0f m\n", (int)P.shots.size(), (now_s() - t1) * 1000,
            all > 0 ? 100 * ours / all : 0, P.road.ground ? "the ground is known" : ground ? "the ground isn't this track's" : "no ground", P.road.len);
    j->state.store(1, std::memory_order_release);
    } catch (const std::exception&) {
        fprintf(stderr, "[director] too little memory for this replay: the game's own cameras\n");
        j->state.store(-1, std::memory_order_release);
    }
}

// A copy of the road's surface, taken on the race's thread.
void take_road(Job* j)
{
    const uint32_t road = plausible(s_runway) ? rd32(s_runway) : 0;
    if (!plausible(road) || rd32(road) != 0x35574E52u) return;                  // "5WNR"
    const uint32_t size = rd32(road + 8);
    if (size < 0x100 || size > 64u << 20 || (uint64_t)road + size > 0xD0000000ull) return;
#ifdef _WIN32
    for (uint64_t a = road, end = (uint64_t)road + size; a < end;) {            // all of it is there?
        MEMORY_BASIC_INFORMATION m;
        if (!VirtualQuery(vm_base + a, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return;
        a = (uint64_t)((unsigned char*)m.BaseAddress - vm_base) + m.RegionSize;
    }
#endif
    j->road_at = road;
    j->road.assign(vm_base + road, vm_base + road + size);
}

// ---- the replay that plays, all on the race's thread ---------------------------------------------------------------------------------
std::shared_ptr<Job> s_job;
struct Now {
    bool joined = false, ours = false, looked = false; // we choose; the last state was ours; the numbers were compared with the game's
    const Shot* wait = nullptr;                        // not before this one is over
    const Shot* shot = nullptr;
    int car = -1, told = -1;                           // in the picture; asked for last
    unsigned step = 0, told_at = 0, wrote = 0, stay = 0;   // stay: the player's own car until then
    float clock = -1;
    V3 at;                                             // where our camera was a step ago
    int said = 0, seen = 0, seen_ok = 0;                         // the game's cameras: is the car asked for before them?
} s;

void ask(uint32_t w, int car)                          // what the script's setCameraTarget does
{
    const uint32_t n = rd32(w + s_at->asked);
    if (n > 6) return;
    const uint32_t e = w + s_at->ask + n * 36;
    memset(vm_base + e, 0, 36);
    wr32(e + 4, 3);
    wr32(e + 0x20, (uint32_t)car);
    wr32(w + s_at->asked, n + 1);
}

void show_too(uint32_t unit, int was, int car)         // the race display changes with the camera, unless it shows another car than the camera did
{
    const uint32_t org = gt5_telemetry_org();
    if (!plausible(org) || rd32(org + s_at->unit) != unit) return;
    const uint32_t d = rd32(org + s_at->display);
    if (plausible(d) && (int)rd32(d + s_at->shown) == was) wr32(d + s_at->shown, (uint32_t)car);
}

void write_view(uint32_t st, const Shot& sh, const View& v, bool cut)
{
    const float cy = cosf(v.yaw), sy = sinf(v.yaw), cp = cosf(v.pitch), sp = sinf(v.pitch), cr = cosf(v.roll), sr = sinf(v.roll);
    const V3 ahead = {cy * cp, sy * cp, sp}, r0 = {sy, -cy, 0}, u0 = {-cy * sp, -sy * sp, cp};
    const V3 p = of_plan(v.p);
    wr3(st, of_plan(r0 * cr + u0 * sr)); wrf(st + 0x0C, 0);
    wr3(st + 0x10, of_plan(u0 * cr - r0 * sr)); wrf(st + 0x1C, 0);
    wr3(st + 0x20, of_plan(ahead * -1.0f)); wrf(st + 0x2C, 0);
    wr3(st + 0x30, p); wrf(st + 0x3C, 1);
    const V3 before = cut ? p : s.at;
    wr3(st + 0x40, p);
    wr3(st + 0x60, (p - before) * (1 / kFrame));
    wrf(st + 0x70, v.fov);
    const float nearest = rdf(st + 0x74), most = sh.kind == WHEEL || sh.kind == TAIL ? 0.15f : 0.4f;
    if (!(nearest > 0.01f && nearest <= most)) wrf(st + 0x74, most);
    wr3(st + 0xA0, before);
    vm_base[st + 0xB4] = cut ? 1 : 0;
    s.at = p;
}

// Do the recording and the game say the same? Once, when the cars drive: where the state of the race has the place of our first car, and
// how far from where the plan has it by the clock (in steps).
void compare(const Plan& P, const Gt5ReplayNow& r)
{
    int car = -1;
    const int k = (int)(r.clock / P.cars.every);
    for (int i = 0; i < P.cars.n && car < 0; i++) if (P.cars.good(k - 2, i) && P.cars.good(k + 3, i) && P.cars.speed(k, i) > 15) car = i;
    if (car < 0 || !r.race_n) return;
    s.looked = true;
    const V3 a = of_plan(P.cars.place(r.clock - 4, car)), b = of_plan(P.cars.place(r.clock + 4, car)), d = b - a;
    const float l = dot(d, d);
    int hits = 0;
    float first = 0;
    uint32_t where = 0;
    for (uint32_t o = 0; o + 12 <= r.race_n && o < 0x40000; o += 4) {
        const float x = rdf(r.race + o);
        if (!(fabsf(x - a.x) < 40)) continue;
        const V3 q = {x, rdf(r.race + o + 4), rdf(r.race + o + 8)};
        if (!(fabsf(q.y - a.y) < 10 && fabsf(q.z - a.z) < 40)) continue;
        const float f = dot(q - a, d) / l;
        if (f < 0 || f > 1 || size(q - (a + d * f)) > 0.3f) continue;
        if (!hits++) { first = f * 8 - 4; where = o; }
    }
    if (hits) fprintf(stderr, "[director] car %d of the file is where the game has it, %+.2f steps from the clock (at +0x%X, %d times)\n", car, first, where, hits);
    else fprintf(stderr, "[director] car %d of the file isn't found in the game's state\n", car);
}

void leave(uint32_t self)                              // the game's picture again, and that is another one
{
    if (s.ours) vm_base[self + kState + 0xB4] = 1;
    s.ours = s.joined = false;
    s.wait = s.shot = nullptr;
}

void over()
{
    if (s.wrote) fprintf(stderr, "[director] the replay is over or left: %u of %u steps by our cameras; the car asked for was before the game's cameras in %d of %d steps\n",
                         s.wrote, s.step, s.seen_ok, s.seen);
    s = Now();
}

void direct(uint32_t self, int car)
{
    Gt5ReplayNow r;
    if (!gt5_replay_now(&r)) { if (s.ours) leave(self); if (s.step) over(); return; }
    const uint32_t unit = rd32(self + kUnit), w = plausible(unit) ? rd32(unit + s_at->data) : 0;
    if (!plausible(w) || rd32(w + s_at->current) != self) { s.ours = false; return; }          // Photo Mode, for one: after it the picture is another one
    if (!s_job || memcmp(s_job->head, vm_base + r.recording, kHead)) {
        if (s.step) over();
        static double began[8] = { -100, -100, -100, -100, -100, -100, -100, -100 };
        static unsigned jobs;
        const double t = now_s();
        if (t - began[jobs % 8] < 10) return leave(self);      // eight in ten seconds: the head keeps changing, and each job reads a whole file
        began[jobs++ % 8] = t;
        s_job = std::make_shared<Job>();
        memcpy(s_job->head, vm_base + r.recording, kHead);
        s_job->me = car;
        take_road(s_job.get());
        std::thread(work, s_job).detach();
    }
    const float went = s.clock < 0 ? 0 : r.clock - s.clock;
    s.clock = r.clock;
    s.step++;
    const int was = s.car;
    s.car = car;
    if (was >= 0 && car != was && car != s.told && s.step > 60) {               // before that the script says whose replay it is
        fprintf(stderr, "[director] the player takes car %d\n", car);
        s.stay = s.step + kStay;
        s.told = -1;
    }
    if (s_job->state.load(std::memory_order_acquire) != 1) return;
    const Plan& P = s_job->plan;
    if (!s.looked && r.clock > 120) compare(P, r);

    if (car != was && car == s.told) show_too(unit, was, car);
    const uint32_t list = self + (s_at->two_lists && rd32(self + s_at->two_lists) ? 0x374 : 0x364), entries = rd32(list), at = rd32(list + 8);
    const bool tv = rd32(self + s_at->source) == 0 && plausible(entries) && at < 64 && rd32(entries + at * 8) != 0;
    const Shot* shot = P.at(r.clock);
    if (!tv || s.step < s.stay || !shot || r.clock > shot->b + 1.0f) return leave(self);
    if (!s.joined) {                                   // from the next cut on: the player sees the game's picture now
        if (!s.wait) s.wait = shot;
        if (shot == s.wait && r.clock > shot->a + 20.0f) return;
        s.joined = true;
    }

    // The car of the next step: the camera unit takes the message then, before the cameras.
    const Shot* next = P.at(r.clock + clampf(went, 0, 8) * 1.01f);
    if (next->car != car && (s.told != next->car || s.step - s.told_at > 30)) {
        ask(w, next->car);
        s.told = next->car;
        s.told_at = s.step;
    }

    const uint32_t st = self + kState;
    const bool other = shot != s.shot;
    if (other && s.said++ < 60) fprintf(stderr, "[director] shot %d at %.1f s: car %d, %s\n", (int)(shot - P.shots.data()), r.clock * kFrame, shot->car, kind_name(shot->kind));
    s.shot = shot;
    View v;
    if (shot->kind != TV && P.view(*shot, r.clock, &v)) {
        const bool cut = other || !s.ours || fabsf(went) > 12;
        write_view(st, *shot, v, cut);
        s.ours = true;
        s.wrote++;
        return;
    }
    if (s.ours) { vm_base[st + 0xB4] = 1; wr3(st + 0x60, {}); }
    s.ours = false;
    if (car == shot->car && !other && P.cars.good((int)(r.clock / P.cars.every), car)) {
        const V3 d = of_plan(P.cars.place(r.clock, car)) - V3{rdf(st + 0x30), rdf(st + 0x34), rdf(st + 0x38)}, back = {rdf(st + 0x20), rdf(st + 0x24), rdf(st + 0x28)};
        s.seen++;
        s.seen_ok += dot(d, back) < -0.87f * size(d);
        if (s.seen == 300 && s.seen_ok < 100) {
            fprintf(stderr, "[director] the game's cameras show other cars than asked for (%d of %d steps): left to the game\n", s.seen_ok, s.seen);
            s_job->state.store(-1, std::memory_order_release);
        }
    }
}

// ---- the two functions ---------------------------------------------------------------------------------------------------------------
void camera_step(ppu_context* ctx)                     // r3 the camera, r5 the car in the picture
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const int car = (int32_t)ctx->gpr[5];
    s_camera.orig(ctx);
    drain(ctx);
    if (!plausible(self)) return;
    if (s_on.load(std::memory_order_relaxed)) {
        try { direct(self, car); }
        catch (const std::exception&) {                // no memory, or no thread: the game's own cameras for good
            fprintf(stderr, "[director] too little memory: off\n");
            s_on = false;
            leave(self);
            over();
            s_job.reset();
        }
    } else if (s.step) { leave(self); over(); s_job.reset(); }
}

void road_step(ppu_context* ctx)                       // r4 what holds the road's surface
{
    s_runway = (uint32_t)ctx->gpr[4];
    s_road.orig(ctx);
}

void changed(const char*, const char*, const char*, void*)
{
    const bool on = gt5_setting_bool("GT5_DIRECTOR", 0) != 0;
    if (on) {
        gt5_ticks_wrap_for_telemetry();
        if (!s_wrapped) { s_wrapped = true; wr32(s_camera.opd, s_camera.opd); }      // the descriptor's own address stands in for the function
    }
    if (s_on.exchange(on) != on) fprintf(stderr, "[director] %s\n", on ? "on" : "off");
}

bool take(Hook* h, const char* type, int slot, Lifted fn)
{
    const uint32_t vt = gt5_find_vtable(type);
    h->opd = vt ? gt5_find_slot_opd(vt, slot) : 0;
    const uint32_t code = h->opd ? gt5_find_opd_code(h->opd) : 0;
    for (uint64_t k = 0; code && k < function_table_count && !h->orig; k++)
        if (function_table[k].addr == code) h->orig = function_table[k].func;
    if (h->orig) ppu_register_function(h->opd, fn);
    return h->orig != nullptr;
}

// {key, title id, title id, "GT.VOL"} in the executable; the key: {its name, its four numbers}.
void find_key()
{
    const gt5_find_segs* g = gt5_find_segments();
    for (uint32_t v = gt5_find_string("GT.VOL", 0x10000); v; v = gt5_find_string("GT.VOL", v + 1))
        for (uint32_t t = gt5_find_word(v, g->data_lo, g->data_hi); t; t = gt5_find_word(v, t + 4, g->data_hi)) {
            const uint32_t k = gt5_find_rd32(t - 12), name = gt5_find_rd32(k), four = gt5_find_rd32(k + 4);
            if (!gt5_find_in_image(k) || !gt5_find_in_image(four) || name < 0x10000 || name >= 0x02000000) continue;
            const char* c = (const char*)vm_base + name;
            int letters = 0, digits = 0;
            while (letters < 40 && c[letters] >= 'A' && c[letters] <= 'Z') letters++;
            if (!letters || c[letters] != '-') continue;
            while (digits < 20 && c[letters + 1 + digits] >= '0' && c[letters + 1 + digits] <= '9') digits++;
            if (!digits || c[letters + 1 + digits]) continue;
            s_key.name = c;
            for (int i = 0; i < 4; i++) s_key.w[i] = gt5_find_rd32(four + 4 * i);
            return;
        }
}

void loaded()
{
    const int rel = gt5_find_release();
    for (const Where& x : kWhere) if (x.rel == rel) s_at = &x;
    if (!s_at || !take(&s_camera, "N8GTCamera15CameraSpectatorE", 29, camera_step)) { s_at = nullptr; fprintf(stderr, "[director] not in this version of the game\n"); return; }
    find_key();
    if (take(&s_road, "N7GTPilot13DriverControlE", 5, road_step)) wr32(s_road.opd, s_road.opd);
    gt5_settings_on_change("GT5_DIRECTOR", changed, nullptr);
    changed(nullptr, nullptr, nullptr, nullptr);
}

const int s_registered = (ps3_on_loaded(loaded), 0);

}  // namespace

extern "C" int gt5_director_found(void) { return s_at ? 1 : 0; }
