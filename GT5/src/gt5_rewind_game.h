// gt5_rewind_game.h - where a race lies in the game's memory, for the two that keep it: gt5_rewind.cpp (the last seconds) and
// gt5_racesave.cpp (a file). The walk along pointers is gt5_rewind_heap.h's; here are the addresses and the names it goes by.
#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <deque>
#include <string>
#include <vector>

#include "gt5_find.h"
#include "gt5_rewind_core.h"
#include "gt5_rewind_heap.h"

extern "C" uint8_t* vm_base;
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" uint32_t gt5_main_heap(void);                 // gt5_memwatch.cpp
extern "C" uint32_t gt5_telemetry_org(void);             // gt5_telemetry.cpp
extern "C" int gt5_event_mode(void);                     // gt5_hardmode.cpp
extern "C" int gt5_hardcore_wanted(void);                // gt5_hardcore.cpp
extern "C" int gt5_drivers_here(void);                   // gt5_autopilot.cpp

namespace gt5rw {

constexpr uint32_t kImgLo = 0x00010000u, kImgHi = 0x02000000u;
constexpr uint32_t kOrgRace = 0xA6C, kOrgCars = 0xA70, kOrgDrivers = 0xA74;   // in the Organizer, every release

// clock: the race's time in ticks; replay: who plays a replay, 0 in a race that is driven; day: the clock of the day, an object. All in R.
struct Rel { int rel; uint32_t clock, replay, day; };
const Rel kRel[] = {
    {GT5_REL_EU100, 0x1E0, 0xA2C, 0x9E8}, {GT5_REL_AS100, 0x1E0, 0xA2C, 0x9E8}, {GT5_REL_AS201, 0x1D8, 0xA28, 0x9E4},
    {GT5_REL_211, 0x1D8, 0xA34, 0x9E4},   {GT5_REL_JP211, 0x1D8, 0xA34, 0x9E4}, {GT5_REL_217, 0x1D8, 0xA34, 0x9E4},
};
// In that object: +C the year, the month, the day, +18 the seconds, .. up to +34. It lies in the Organizer, no piece of its own.
constexpr uint32_t kDayFrom = 0x0C, kDayBytes = 0x28;

// The classes that are the race itself. Everything drawn, heard, loaded or sent has a class that isn't here and is not entered.
const Rule kRules[] = {
    {"17DynamicsConductor", 2}, {"19AutomobileDataChunk", 1},
    {"N12AutomobileIF11Manipulator", 1}, {"N12AutomobileIF22CollisionProcessorBase", 1}, {"N12AutomobileIF13SearchSurface", 0},
    {"N9GTVehicle10CarControlE", 1}, {"N9GTVehicle14VehicleControlE", 1}, {"N9GTVehicle7VehicleE", 0}, {"N9GTVehicle9CarObjectE", 0},
    {"N9GTVehicle15DirectCarStatusE", 0}, {"N9GTVehicle20DirectCarWheelStatusE", 0}, {"N9GTVehicle25DirectCarSuspensionStatusE", 0},
    {"N9GTVehicle28DirectCarCourseSurfaceStatusE", 0}, {"N9GTVehicle41PhysicsEngineAutomobileCollisionInterface", 1},
    {"N9GTVehicle19SearchCourseSurfaceE", 0}, {"N9GTVehicle18SearchStageSurfaceE", 0},
    {"N7GTPilot13DriverControlE", 2}, {"N7GTPilot12PilotControlE", 1}, {"N7GTPilot12CarDriver", 2}, {"N7GTPilot13CarDriverBaseE", 2},
    {"N7GTPilot14CarDriver", 2}, {"N7GTPilot9CarDriverE", 1}, {"N7GTPilot14InputInterfaceE", 1}, {"N7GTPilot21DirectCarDriverStatusE", 0},
    {"N8AIDriver", 2}, {"N9EnemyLine", 2},
    {"N13GTRacePenalty", 1}, {"N6GTRace13PitWorkStatusE", 1}, {"N6GTRace16DirectRaceStatusE", 1}, {"N6GTRace21DirectRaceEntryStatusE", 0},
};

struct Mem {
    bool ok(uint32_t ea, uint32_t n) const { return ea >= kImgLo && ea < 0xE0000000u - n; }
    uint32_t rd32(uint32_t ea) const { if (!ok(ea, 4)) return 0; uint32_t v; memcpy(&v, vm_base + ea, 4); return swap32(v); }
    uint32_t rd16(uint32_t ea) const { return ok(ea, 2) ? (uint32_t)vm_base[ea] << 8 | vm_base[ea + 1] : 0; }
    uint32_t rd8(uint32_t ea) const { return ok(ea, 1) ? vm_base[ea] : 0; }
};
const Mem mem;
inline uint32_t rd32(uint32_t ea) { return mem.rd32(ea); }

// The release this is, if a race can be read in it.
inline const Rel* here()
{
    static const Rel* const r = [] {
        const int rel = gt5_find_release();
        for (const Rel& x : kRel) if (x.rel == rel && gt5_ppu_hook_in_build("race_step", nullptr, nullptr)) return &x;
        return (const Rel*)nullptr;
    }();
    return r;
}
// The table of the heap's sizes, looked for once as the game's program is loaded (gt5_rewind.cpp). 0: not found.
uint32_t heap_sizes();

inline std::vector<std::string> words_of(const std::string& t)
{
    std::vector<std::string> v;
    std::string w;
    for (const char c : t + ",") {
        if (c != ',' && c != ';' && c != ' ') { w += c; continue; }
        if (!w.empty()) v.push_back(w);
        w.clear();
    }
    return v;
}

// "R+A28+4" -> what the pointer there leads to.
inline uint32_t follow_path(const std::string& path, uint32_t R, uint32_t cars, uint32_t drivers)
{
    const size_t p = path.find('+');
    const std::string root = path.substr(0, p);
    uint32_t ea = root == "R" ? R : root == "Cars" ? cars : root == "Drivers" ? drivers : 0;
    for (size_t at = p; ea && at != std::string::npos;) {
        const size_t next = path.find('+', at + 1);
        ea = rd32(ea + (uint32_t)strtoul(path.substr(at + 1, next == std::string::npos ? next : next - at - 1).c_str(), nullptr, 16));
        at = next;
    }
    return ea;
}

// From the race's three roots along pointers. false: something isn't where it should be, and the log says what (by: "[rewind]").
// heap.sizes and heap.manager are set. Paths taken in besides (add) come last; those in first are gone before all others, so that these
// pieces have the same path in every session, whatever else happens to lead to them.
inline bool walk_race(const char* by, Heap<Mem>* heap, uint32_t R, Walk<Mem>* w, const std::vector<std::string>& skip, const std::vector<std::string>& add,
                      const std::vector<std::string>& first = {})
{
    const uint32_t org = gt5_telemetry_org(), cars = org ? rd32(org + kOrgCars) : 0, drivers = org ? rd32(org + kOrgDrivers) : 0;
    if (!org || rd32(org + kOrgRace) != R || !cars || !drivers) {
        fprintf(stderr, "%s the race isn't where it should be (%08X %08X %08X): not in this race\n", by, org, cars, drivers);
        return false;
    }
    heap->manager = gt5_main_heap();
    heap->sizes = heap_sizes();
    if (!heap->sizes || !heap->manager || !heap->piece(R).live) {
        fprintf(stderr, "%s the game's heap can't be read (sizes %08X, manager %08X): not in this race\n", by, heap->sizes, heap->manager);
        return false;
    }
    if (const Piece o = heap->piece(org); o.bytes) w->never.push_back(o.ea);
    w->skip = skip;
    w->enter(R, 2, -1, 0, "R");
    w->enter(cars, 1, -1, 0, "Cars");
    w->enter(drivers, 2, -1, 0, "Drivers");
    for (const std::string& p : first) {
        const size_t cut = p.rfind('+');
        const uint32_t off = (uint32_t)strtoul(p.c_str() + cut + 1, nullptr, 16);
        for (size_t i = 0; i < w->list.size(); i++) {
            if (w->path((int)i).compare(0, std::string::npos, p, 0, cut) != 0) continue;
            const Found f = w->list[i];
            if (f.follow > 0 && f.start + off + 4 <= f.bytes) w->enter(rd32(f.ea + f.start + off), f.follow - 1, (int)i, f.start + off, nullptr);
            break;
        }
    }
    w->run();
    for (const std::string& a : add) {
        static thread_local std::deque<std::string> names;   // (the path is said again in the log)
        const std::string* have = nullptr;
        for (const std::string& n : names) if (n == a) have = &n;
        if (!have) { if (names.size() > 200) break; names.push_back(a); have = &names.back(); }
        if (const uint32_t ea = follow_path(a, R, cars, drivers)) w->enter(ea, 0, -1, 0, have->c_str());
    }
    w->run();
    return true;
}

inline bool lan()
{
    static const bool v = [] { const char* const e = getenv("GT5_LAN"); return e && atoi(e) != 0; }();
    return v;
}

// What decides whether this race may be wound back or saved.
inline Facts facts_of(uint32_t R)
{
    const Rel* const at = here();
    const uint32_t d = rd32(R + 4);
    Facts f;
    f.on = true;
    f.mode = gt5_event_mode();
    f.type = d ? (int)(int16_t)mem.rd16(d + 4) : -1;
    f.online = d && mem.rd8(d + 0x48) != 0;
    f.lan = lan();
    f.replay = at && rd32(R + at->replay) != 0;
    f.hardcore = gt5_hardcore_wanted() != 0;
    f.players = gt5_drivers_here();
    return f;
}

// What other features keep of a race (gt5_rewind_part), for a file: only those that said how it is taken over by another session.
struct PartBytes { std::string name; std::vector<uint8_t> bytes; };
std::vector<PartBytes> parts_now();                                              // on the race's thread, or while no step is made
bool part_back(const PartBytes& p, uint32_t (*to)(uint32_t ea));                 // on the race's thread. to: where a thing of the saved race lies today, 0 nowhere

}  // namespace gt5rw

// gt5_racesave.cpp, around each step of the race, on its thread. before: 1 = the race stands still by its hand, nobody else touches it.
extern "C" int gt5_racesave_before(uint32_t R);
extern "C" void gt5_racesave_after(uint32_t R);
extern "C" void gt5_racesave_session(int started);
// The race under way is at another moment by the hand of gt5_racesave.cpp: its past here is nothing, and it sets no records. standing: it is held there.
extern "C" void gt5_rewind_jump(uint32_t R, int standing);
