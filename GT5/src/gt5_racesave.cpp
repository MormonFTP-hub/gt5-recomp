// gt5_racesave.cpp - GT5_RACE_SAVE=1 (off by default): put a race aside in the middle of it, and go on with it another day.
//
// "Save this race" writes the race's own pieces of the game's memory (those gt5_rewind.cpp winds back: gt5_rewind_game.h finds them) into a
// file. "Go on with the saved race" waits for the player to start that race again in the game's own menus: the game sets up track, cars and
// weather as ever; only its opponents, which a single race draws by lot, are given to it as they were (wrap:race_entry, each car as the bytes
// it enters with). A second after the player has the car every word that moved is put in between two steps, or none (gt5_racesave_core.h, plan).
//
// When the graphics stop for good in the middle of a race (the driver was reset, the card hung), the race is saved before the game closes, and
// the next start waits for it by itself.
//
// Not brought back: the replay of what was before, dents, dirt, the road's rubber, and the port's own computer drivers begin anew. The road
// is as wet as it was on the racing line, to a tenth, and everywhere alike.
// Only single and career races against the computer, one file each: racesave/single.race, racesave/career.race. The game's saves are
// not read and not written. A race that was taken up again sets no records in the port, as one that was wound back.
//
// GT5_RACE_SAVE_TEST: "save=90" saves by itself 90 seconds into a race, "go" waits for the saved race from the start of the game,
// "again=25" puts it in again 25 seconds after it was saved, in the same race; "loose": also with other numbers or another car. Lines
// "[racesave-test]": how far the cars then are from where they went when it was saved.
// GT5_RACE_SAVE_SKIP: pieces to leave out, by the path in the log. Lines "[racesave]".
// Why it is done this way: wip_v0102\deck1221\sixty\rewind\DESIGN.md, 9.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "gt5_racesave.h"
#include "gt5_racesave_core.h"
#include "gt5_rewind_game.h"
#include "ppu_context.h"
#ifndef _WIN32
#include <sys/stat.h>
#endif

extern "C" volatile unsigned g_gt5_settings_gen;
extern "C" int gt5_setting_bool(const char* key, int if_unset);
extern "C" void gt5_menu_notice(int id, const char* en, const char* zh, unsigned ms);   // runtime/settings/gt5_menu.h
extern "C" int gt5_telemetry_places(float* xyz, int max);   // gt5_telemetry.cpp
extern "C" int gt5_race_hands(void);                     // gt5_autopilot.cpp
extern "C" int ppu_lwmutex_known(uint32_t addr);         // the runtime's ppu_sysprx.cpp
extern "C" void gt5_guest_write(uint32_t to, const void* from, uint32_t n);         // gt5_guestcopy.cpp
extern "C" const char* cellGame_get_title_id(void);
extern "C" float gt5_wet_line(void);                      // gt5_wet.cpp
extern "C" int (*volatile g_ps3_gpu_lost_save)(void);    // the runtime's freeze_hooks.h

namespace {

using namespace gt5rs;
using gt5rw::facts_of;
using gt5rw::Heap;
using gt5rw::Mem;
using gt5rw::mem;
using gt5rw::PartBytes;
using gt5rw::Piece;
using gt5rw::rd32;
using gt5rw::Walk;

constexpr int GT5_NOTICE_HUD = 2;                        // (gt5_menu.h's)
const char* const kDir = "racesave";
const char* const kFile[2] = {"single.race", "career.race"};
// The graphics stopped for good in a race: that one has a file of its own, so what the player put aside stays. kAfter: the next start goes on with it.
const char* const kStop = "stop.race";
const char* const kAfter = "racesave/after-a-stop";

// Where the few things lie that have no class to go by, as the game's own code says it. In R: clock (ticks), began (when the race began, in its own time), order (32 numbers), over (how many have finished), count
// (the cars), entries and what one of them takes, start (in an entry: when its lap began), sheet (in an entry: the bytes it came in with), list
// (in an entry: a short list of its own; 0: in 2.xx it lies in the entry), times (an object: moments from +moments on to +70), temps, weather,
// car: one car's motion. setup: how many bytes the race's numbers are. ai: in the AI's manager, its drivers. own: in a driver, its second piece.
// later: 2.xx, the later parts of the car control and of the AI's manager are a little further back.
struct Where {
    int rel;
    uint32_t clock, began, order, over, count, entries, entry, start, sheet, list, times, moments, temps, weather, car, setup, ai, own;
    int later;
};
const Where kWhere[] = {
    {GT5_REL_EU100, 0x1E0, 0x1D0, 0x2B0, 0x3B0, 0x988, 0x23C, 0x530, 0x470, 0x24, 0x424, 0x2A8, 0x30, 0x9DC, 0x9F8, 0x2590, 0x260, 0x2C4, 0x24, 0},
    {GT5_REL_AS100, 0x1E0, 0x1D0, 0x2B0, 0x3B0, 0x988, 0x23C, 0x530, 0x470, 0x24, 0x424, 0x2A8, 0x30, 0x9DC, 0x9F8, 0x2590, 0x260, 0x2C4, 0x24, 0},
    {GT5_REL_AS201, 0x1D8, 0x1C8, 0x2A8, 0x3A8, 0x984, 0x234, 0x600, 0x500, 0x28, 0,     0x2A0, 0x20, 0x9D8, 0x9F4, 0x24F0, 0x260, 0x378, 0x2C, 1},
    {GT5_REL_211,   0x1D8, 0x1C8, 0x2A8, 0x3A8, 0x984, 0x234, 0x630, 0x528, 0x2C, 0,     0x2A0, 0x20, 0x9D8, 0x9F4, 0x2510, 0x260, 0x398, 0x2C, 1},
    {GT5_REL_JP211, 0x1D8, 0x1C8, 0x2A8, 0x3A8, 0x984, 0x234, 0x630, 0x528, 0x2C, 0,     0x2A0, 0x20, 0x9D8, 0x9F4, 0x2510, 0x260, 0x398, 0x2C, 1},
    {GT5_REL_217,   0x1D8, 0x1C8, 0x2A8, 0x3A8, 0x984, 0x234, 0x640, 0x528, 0x2C, 0,     0x2A0, 0x20, 0x9D8, 0x9F4, 0x2510, 0x260, 0x398, 0x2C, 1},
};
// Of the race's numbers those the game draws anew each time: the hour it begins at, the weather.
const Span kDrawn[] = {{0x5C, 0x60}, {0xA0, 0xC0}};
const Where* where()
{
    static const Where* const w = [] {
        const int rel = gt5_find_release();
        for (const Where& x : kWhere) if (x.rel == rel && gt5rw::here() && gt5_ppu_hook_in_build("race_entry", nullptr, nullptr)) return &x;
        return (const Where*)nullptr;
    }();
    return w;
}
bool found() { return where() && gt5rw::heap_sizes(); }

std::string hex(uint32_t v) { char b[12]; snprintf(b, sizeof b, "%X", v); return b; }
std::string in_R(uint32_t off) { return "R+" + hex(off); }
// A part of the car control by its place in 1.00: in 2.xx everything from +1C on lies 4 bytes further back, from +80 on 8.
std::string in_cars(uint32_t off) { return "Cars+" + hex(!where()->later || off < 0x1C ? off : off < 0x80 ? off + 4 : off + 8); }
std::string sheet_of() { return in_R(where()->entries) + "+" + hex(where()->sheet); }
const std::string kManager = "Drivers+258+4";
// What is kept in the manager: its drivers, who of them drives, a bit for each, one thing more.
std::vector<uint32_t> in_manager() { const Where& w = *where(); return {w.ai, w.ai + 8, w.ai + 0x14, w.ai + (w.later ? 0x24 : 0x20)}; }
const char* const kDay = "(day)";

// Pieces without a class that are known to be the race's: a stale word in a driver leads to all sorts of things.
bool known_nameless(const std::string& p)
{
    const Where& w = *where();
    const std::string e = in_R(w.entries);
    if (p == e || p == sheet_of()) return true;
    if (p.compare(0, e.size() + 1, e + "+") == 0) {      // a car's short list, in each entry
        const uint32_t off = (uint32_t)strtoul(p.c_str() + e.size() + 1, nullptr, 16);
        return w.list && p.find('+', e.size() + 1) == std::string::npos && off % w.entry == w.list;
    }
    static const std::vector<std::string> cars = {in_cars(0x0C), in_cars(0x10), in_cars(0x20), in_cars(0x28), in_cars(0x4C), in_cars(0x84) + "+14", in_cars(0x8C)};
    for (const std::string& s : cars) if (p == s) return true;
    if (p == "Drivers+254+C" || p == kManager) return true;
    for (const uint32_t o : in_manager()) if (o != w.ai && p == kManager + "+" + hex(o)) return true;
    if (p.compare(0, 8, "Drivers+") == 0) {              // a driver's own second piece
        const size_t q = p.find('+', 8);
        return q != std::string::npos && p.substr(q) == "+" + hex(w.own) && (strtoul(p.c_str() + 8, nullptr, 16) & 15u) == 4 && strtoul(p.c_str() + 8, nullptr, 16) < 0x204;
    }
    return false;
}
Mode mode_of(const std::string& path, const std::string& name)
{
    const Where& w = *where();
    if (path == "R" || path == in_R(w.times) || path == kDay) return SPOTS;
    if (path == in_R(w.temps) || path == in_R(w.weather)) return ALL;
    return !name.empty() || known_nameless(path) ? MOVED : ONLY_KNOWN;
}
// Kept still while the race stands: everything that is the race's, also the small lists nobody has named; not what a stray word in a driver leads to.
bool held(const std::string& p, Mode m)
{
    if (m != ONLY_KNOWN) return true;
    return p.compare(0, 8, "Drivers+") != 0 || strtoul(p.c_str() + 8, nullptr, 16) >= 0x204;
}
std::vector<Spot> spots()
{
    const Where& w = *where();
    std::vector<Spot> v = {{"R", w.clock, 4}, {"R", w.began, 8}, {"R", w.order, 64}, {in_R(w.times), w.moments, 0x70 - w.moments}, {kDay, gt5rw::kDayFrom, gt5rw::kDayBytes}};
    for (uint32_t i = 0; i < 32; i++) v.push_back({in_R(w.entries), i * w.entry + w.start, 8});
    return v;
}
std::vector<std::string> must()
{
    const Where& w = *where();
    return {"R", in_R(w.entries), sheet_of(), in_R(w.times), in_R(w.temps), in_R(w.weather), kDay};
}

// In this order, parents before children. (The end of one car's list is where the next car's begins.)
std::vector<std::string> first_paths()
{
    const Where& w = *where();
    const std::string e = in_R(w.entries) + "+";
    std::vector<std::string> p = {in_R(w.entries), e + hex(w.sheet), in_R(w.times), in_R(w.temps), in_R(w.weather), in_cars(8), in_cars(0x80), in_cars(0x84), in_cars(0x80) + "+4", in_cars(0x84) + "+10"};
    for (uint32_t i = 0; i < 32; i++) p.push_back("Drivers+" + hex(4 + 16 * i));
    for (uint32_t i = 0; i < 32; i++) p.push_back("Drivers+" + hex(4 + 16 * i) + "+" + hex(w.own));
    if (w.list) for (uint32_t i = 0; i < 32; i++) p.push_back(e + hex(i * w.entry + w.list));
    for (const char* const s : {"Drivers+248", "Drivers+250", "Drivers+254", "Drivers+258", "Drivers+254+4", "Drivers+254+14", "Drivers+254+1C", "Drivers+254+4+4"}) p.push_back(s);
    p.push_back(kManager);
    for (const uint32_t o : in_manager()) p.push_back(kManager + "+" + hex(o));
    return p;
}

// ---- which game, which port -------------------------------------------------------------------------------------------------------
std::string game_id()
{
    const gt5_find_segs* const s = gt5_find_segments();
    const char* const t = cellGame_get_title_id();
    char b[120];
    snprintf(b, sizeof b, "%s, %s, %X-%X-%X", gt5_find_release_name(), t ? t : "?", s->code_lo, s->code_hi, s->data_hi);
    return b;
}
#ifdef GT5_RACESAVE_BUILD
std::string build_id() { return GT5_RACESAVE_BUILD; }    // linux/test_racesave.cpp
#elif defined _WIN32
std::string build_id()                                   // the program file's own stamp: another build, another race
{
    const uint8_t* const m = (const uint8_t*)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS* const h = (const IMAGE_NT_HEADERS*)(m + ((const IMAGE_DOS_HEADER*)m)->e_lfanew);
    char b[64];
    snprintf(b, sizeof b, "%08X-%X-%X", (unsigned)h->FileHeader.TimeDateStamp, (unsigned)h->OptionalHeader.SizeOfImage, (unsigned)h->OptionalHeader.AddressOfEntryPoint);
    return b;
}
#else
std::string build_id()
{
    struct stat s;
    memset(&s, 0, sizeof s);
    stat("/proc/self/exe", &s);
    char b[64];
    snprintf(b, sizeof b, "%llX-%llX", (unsigned long long)s.st_size, (unsigned long long)s.st_mtime);
    return b;
}
#endif

double now_us() { return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
int slot_of_kind(int mode) { return mode == 4 ? 1 : 0; }

// ---- the race under way (s_mx) -----------------------------------------------------------------------------------------------------
struct Entered {                                         // as the cars of the race were given to the game
    uint32_t R = 0;
    int mode = -1, seat = -1;                            // seat: which of them is the player's
    std::vector<uint8_t> setup, live;                    // its numbers then, and as it was made with them
    std::vector<Slot> slots;
    std::shared_ptr<const Save> from;                    // its opponents are this save's
    bool other = false;                                  // it isn't the race that is waited for
};
struct State {
    uint32_t R = 0, clock_after = 0;
    int session = -1, hands = 0, kind = 0, steps = 0, early = 0;
    bool in_step = false, on = false, asked = false, watching = false, dead = false, can = false, idle_on = false;
    bool whole = false;                                  // seen since it was made ready: only then it is known what has moved
    int on_at = -2;                                      // the race this was switched on in (-2: on since the game's start)
    unsigned gen = 0;
    Space space;
    Heap<Mem> heap;
    std::vector<Watched> pieces;
    struct Link { int from; uint32_t off, at; };         // by pieces: which one leads to it, where in it, with what address
    std::vector<Link> links;
    std::vector<std::vector<uint32_t>> idle;
    std::vector<uint8_t> gone;                           // by pieces, while the race stands
    // the race that is put in, and held there
    std::shared_ptr<const Save> in;
    Plan plan;
    std::vector<std::vector<uint32_t>> still;            // by pieces: the race as it stands
    std::vector<std::pair<uint32_t, uint32_t>> spans;    // saved address, today's
    int stand = 0;
    double look_us = 0; int looks = 0;
};
std::mutex s_mx;
State st;
Entered s_in;                                            // the race whose cars came in last
int s_seat = -1;                                         // of the race being made ready: the player's place on its list
std::shared_ptr<const Save> s_want[2];                   // waited for: a single race, a career race
std::shared_ptr<const Save> s_last;                      // the test's: the race just saved

std::atomic<int> s_session{0}, s_here{0}, s_there{-1}, s_waiting{0}, s_busy{0}, s_wrote{0}, s_at_stop{0}, s_from_stop{0};

struct Test { bool any = false, go = false, loose = false; double save = 0, again = 0; };
const Test& test()
{
    static const Test t = [] {
        Test r;
        const char* const e = getenv("GT5_RACE_SAVE_TEST");
        for (const std::string& w : gt5rw::words_of(e ? e : "")) {
            r.any = true;
            if (w == "go") r.go = true;
            else if (w == "loose") r.loose = true;
            else if (w.compare(0, 5, "save=") == 0) r.save = atof(w.c_str() + 5);
            else if (w.compare(0, 6, "again=") == 0) r.again = atof(w.c_str() + 6);
        }
        return r;
    }();
    return t;
}

// The test: where the cars were in each of the twenty seconds after the race was saved (racesave/test.track), and how far from there they are
// in the race that goes on, also after the game was closed. The player's own depends on what is pressed.
constexpr uint32_t SECONDS = 20;
struct Track { uint32_t from = 0, n = 0; std::vector<float> at; bool writing = false, comparing = false; float worst = 0; } s_track;

const uint8_t* live(const Watched& p)
{
    if (p.path == kDay) return mem.ok(p.ea, p.bytes) ? vm_base + p.ea : nullptr;
    for (int i = 0; i < 4; i++) {                        // the heap's tables may be in the middle of a change by another thread
        const Piece q = st.heap.piece(p.ea);
        if (q.live && q.ea == p.ea && (q.bytes & ~3u) == p.bytes) return vm_base + p.ea;
        std::this_thread::yield();
    }
    return nullptr;
}

// The race's pieces as they are now; what was known of one that is still there stays known.
bool refresh(bool first)
{
    Walk<Mem> w{st.heap, gt5rw::kRules, (int)(sizeof gt5rw::kRules / sizeof gt5rw::kRules[0]), gt5rw::kImgLo, gt5rw::kImgHi};
    static const std::vector<std::string> skip = gt5rw::words_of(getenv("GT5_RACE_SAVE_SKIP") ? getenv("GT5_RACE_SAVE_SKIP") : "");
    if (!gt5rw::walk_race("[racesave]", &st.heap, st.R, &w, skip, {}, first_paths())) return false;
    const uint32_t lo = st.heap.base();
    st.space = {lo, lo + 0x20000000u, gt5rw::kImgLo, gt5rw::kImgHi};
    std::vector<Watched> v;
    std::vector<State::Link> links;
    const auto take = [&](Watched&& n) {
        for (Watched& o : st.pieces)
            if (o.ea == n.ea && o.bytes == n.bytes && o.path == n.path && o.name == n.name) { v.push_back(std::move(o)); o.ea = 0; return; }
        const uint8_t* const p = vm_base + n.ea;
        n.hold = held(n.path, n.mode);
        if (n.hold) {
            begin(n, p, st.space, !first);
            for (uint32_t o = 0; o + 24 <= n.bytes; o += 8) {        // locks: {owner, waiter, kind, depth, queue, 0}; the runtime knows each by its address
                const uint32_t kind = rd32(n.ea + o + 8);
                if (kind && kind < 0x100u && ppu_lwmutex_known(n.ea + o)) never(n, o, 24);
            }
        }
        v.push_back(std::move(n));
    };
    for (size_t i = 0; i < w.list.size(); i++) {
        const gt5rw::Found& f = w.list[i];
        Watched n;
        n.path = w.path((int)i); n.name = f.name; n.ea = f.ea; n.bytes = f.bytes & ~3u; n.lead = f.start;
        n.mode = mode_of(n.path, n.name);
        take(std::move(n));
        links.push_back({f.from, f.off, f.at});
    }
    Watched day;                                         // (it lies in the Organizer, no piece of its own)
    day.path = kDay; day.ea = rd32(st.R + gt5rw::here()->day); day.bytes = gt5rw::kDayFrom + gt5rw::kDayBytes; day.mode = SPOTS;
    if (mem.ok(day.ea, day.bytes) && !(day.ea & 3u)) { take(std::move(day)); links.push_back({-1, 0, 0}); }
    st.links = std::move(links);
    st.pieces = std::move(v);
    st.idle_on = false;
    return true;
}
void look_all()
{
    const double t0 = now_us();
    for (Watched& p : st.pieces) if (p.mode != ONLY_KNOWN) if (const uint8_t* const b = live(p)) look(p, b, st.space);
    st.look_us += now_us() - t0; st.looks++;
}
void leads_all()
{
    const auto alive = [](uint32_t v) { return st.heap.piece(v).live; };
    for (Watched& p : st.pieces) if (p.mode != ONLY_KNOWN) if (const uint8_t* const b = live(p)) leads_now(p, b, st.space, alive);
}

void forget()
{
    if (st.looks) fprintf(stderr, "[racesave] a look at the race took %.0f us, once a second\n", st.look_us / st.looks);
    st.pieces.clear(); st.pieces.shrink_to_fit(); st.idle.clear(); st.idle.shrink_to_fit(); st.still.clear(); st.still.shrink_to_fit(); st.spans.clear();
    st.watching = st.dead = st.can = st.idle_on = st.whole = false;
    st.hands = st.stand = st.steps = st.early = 0;
    st.in.reset();
    st.plan = Plan();
    st.look_us = 0; st.looks = 0;
    s_here.store(0, std::memory_order_relaxed);
}

std::vector<uint32_t> other_numbers(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) { return other_setup(a, b, kDrawn, sizeof kDrawn / sizeof kDrawn[0]); }

// The opponents of the race that runs are those of this save: from it, or the very race it was saved in.
bool same_cars(const Save& s)
{
    if (s_in.R != st.R || s_in.slots.size() < s.slots.size() || (!test().loose && !other_numbers(s.setup, s_in.setup).empty())) return false;
    for (size_t i = 0; i < s.slots.size(); i++) {
        if ((int)i == s.player) continue;
        const Slot &a = s.slots[i], &b = s_in.slots[i];
        if (a.car.size() != b.car.size() || a.car.size() < 0x28 || memcmp(&a.car[0x28], &b.car[0x28], a.car.size() - 0x28) || a.names != b.names) return false;
    }
    return true;
}

void notice(const char* en, const char* zh, unsigned ms = 4000) { gt5_menu_notice(GT5_NOTICE_HUD, en, zh, ms); }

// ---- the save -----------------------------------------------------------------------------------------------------------------------
int player_of(const std::vector<Watched>& v)             // which entry the human drives
{
    int who = -1;
    for (const Watched& p : v) {
        if (p.name.compare(0, 24, "N7GTPilot14CarDriverHuman") != 0 && p.name.find("CarDriverHuman") == std::string::npos) continue;
        if (p.path.compare(0, 8, "Drivers+") || p.path.find('+', 8) != std::string::npos) continue;
        const uint32_t off = (uint32_t)strtoul(p.path.c_str() + 8, nullptr, 16);
        if (off < 4 || (off - 4) % 16 || (off - 4) / 16 >= 32 || who >= 0) return -1;       // (two of them: not this kind of race)
        who = (int)((off - 4) / 16);
    }
    return who;
}

// Everything the file holds. Between two steps, s_mx held. nullptr: why not is said.
std::shared_ptr<Save> collect(const char** why)
{
    const Where& w = *where();
    if (!refresh(false)) { *why = "its pieces aren't found"; return nullptr; }
    look_all();
    leads_all();
    const auto s = std::make_shared<Save>();
    const int cars = (int)rd32(st.R + w.count);
    s->player = player_of(st.pieces);
    if (cars < 1 || cars > 32 || (int)s_in.slots.size() < cars || s_in.R != st.R) { *why = "its cars weren't seen as they came in"; return nullptr; }
    if (s->player < 0 || s->player >= cars) { *why = "the player's car isn't known"; return nullptr; }
    s->game = game_id(); s->build = build_id(); s->kind = st.kind; s->clock = rd32(st.R + w.clock); s->cars = cars;
    s->setup = s_in.setup;
    const uint32_t d = rd32(st.R + 4);
    if (!mem.ok(d, w.setup)) { *why = "its numbers can't be read"; return nullptr; }
    s->live = s_in.live;
    const float water = gt5_wet_line();          // how wet the road is now, in the place for what it begins with: 0 not said, n = (n - 1) / 10
    if (water >= 0.0f && s->live.size() > 0xA7) s->live[0xA7] = (uint8_t)((s->live[0xA7] & 0x87) | (1 + (int)(10.0f * (water < 1.0f ? water : 1.0f) + 0.5f)) << 3);
    s->laps = (int)mem.rd16(d + 8) == 0 ? (int)mem.rd16(d + 0x0C) : 0;
    s->slots.assign(s_in.slots.begin(), s_in.slots.begin() + cars);
    for (const Slot& x : s->slots) if (x.car.size() < 0x28) { *why = "a car wasn't seen as it came in"; return nullptr; }
    for (int i = 0; i < cars; i++) if ((int)mem.rd16(st.R + w.order + 2 * (uint32_t)i) == s->player) s->place = i + 1;
    for (const std::string& m : must()) {                // (none goes into a file without one of these, and the log names it)
        if (std::any_of(st.pieces.begin(), st.pieces.end(), [&](const Watched& p) { return p.path == m && p.mode != ONLY_KNOWN; })) continue;
        static std::string text;
        text = "a part of it isn't found: " + m;
        *why = text.c_str();
        return nullptr;
    }
    for (const Watched& p : st.pieces) {
        s->pieces.push_back(p);
        Watched& c = s->pieces.back();
        c.first.clear();
        if (p.mode == ONLY_KNOWN) { c.moved.clear(); c.data.clear(); c.skip.clear(); c.leads.clear(); continue; }
        const uint8_t* const b = live(p);
        if (!b) { *why = "a piece of it is gone"; return nullptr; }
        c.words.resize(p.count());
        memcpy(c.words.data(), b, p.count() * 4u);
    }
    for (const PartBytes& p : gt5rw::parts_now()) s->parts.push_back({p.name, p.bytes});
    char when[32] = "";
    const time_t t = time(nullptr);
    struct tm lt;
#ifdef _WIN32
    if (localtime_s(&lt, &t) == 0)
#else
    if (localtime_r(&t, &lt))
#endif
        strftime(when, sizeof when, "%Y-%m-%d %H:%M", &lt);
    s->when = when;
    return s;
}

void save_now()                                          // on a thread of its own
{
    std::shared_ptr<Save> s;
    const bool stop = s_at_stop.exchange(0, std::memory_order_relaxed) != 0;
    const char* why = "the race doesn't stand between two steps";
    double t0 = 0;
    bool late = false;
    for (int i = 0; i < 2000 && !s; i++) {               // a step is a few milliseconds; a paused race makes none
        {
            std::lock_guard<std::mutex> lk(s_mx);
            if (!st.can || st.session != s_session.load(std::memory_order_acquire)) { why = "not a moment to save (no race, the pits, the finish)"; break; }
            if (!st.whole) { late = true; why = "it was switched on in the middle of this race"; break; }
            if (!st.in_step) {
                t0 = now_us();
                why = nullptr;
                s = collect(&why);
                t0 = now_us() - t0;
                if (s && st.session != s_session.load(std::memory_order_acquire)) { s.reset(); why = "the race ended meanwhile"; }
                if (!s) break;
            }
        }
        if (!s) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (!s) {
        fprintf(stderr, "[racesave] not saved: %s\n", why ? why : "?");
        if (late) notice("Works from the next race on", "从下一场比赛起可用");
        else notice("This race can't be saved now", "现在无法保存比赛");
    } else {
        const double t1 = now_us();
        const std::vector<uint8_t> b = to_bytes(*s);
        const char* const name = stop ? kStop : kFile[slot_of_kind(s->kind)];
        const bool ok = write_whole(kDir, name, b);
        if (ok && stop) if (FILE* const f = fopen(kAfter, "wb")) fclose(f);     // here, not by who waits for it: a slow disk may take longer than that
        fprintf(stderr, "[racesave] %s %s/%s: %.1f s into the race, %d cars, the player is %d in place %d, %zu pieces, %.2f MB; read in %.1f ms, on the disk after %.0f ms\n", ok ? "saved in" : "NOT WRITTEN:",
                kDir, name, s->clock / 60.0, s->cars, s->player, s->place, s->pieces.size(), b.size() / 1048576.0, t0 / 1000.0, (now_us() - t1) / 1000.0);
        if (ok) {
            s_wrote.fetch_add(1, std::memory_order_acq_rel);
            s_there.store(1, std::memory_order_relaxed);
            std::lock_guard<std::mutex> lk(s_mx);
            s_last = s;
            if (test().any) { s_track = Track(); s_track.from = s->clock; s_track.writing = true; }
            for (auto& w : s_want) if (w) w.reset();     // whoever saves goes on with this one
            s_waiting.store(0, std::memory_order_relaxed);
        }
        if (ok) notice("Race saved", "比赛已保存");
        else notice("The race wasn't saved: the disk didn't take it", "比赛未保存：无法写入磁盘");
    }
    s_busy.store(0, std::memory_order_release);
}

// ---- going on ----------------------------------------------------------------------------------------------------------------------
// Each kind's own file; the one of a stop where there is no such file, and alone at the start after the stop.
void load_now()                                          // on a thread of its own
{
    const bool stop = s_from_stop.exchange(0, std::memory_order_relaxed) != 0;
    const std::string game = game_id(), build = build_id();
    std::shared_ptr<const Save> got[2];
    Bad bad = NO_FILE;
    std::string when;
    for (int i = stop ? 2 : 0; i < 3; i++) {
        std::vector<uint8_t> b;
        const std::string path = std::string(kDir) + "/" + (i < 2 ? kFile[i] : kStop);
        if (!read_whole(path, &b)) continue;
        const auto s = std::make_shared<Save>();
        const Bad r = from_bytes(b, game, build, s.get());
        fprintf(stderr, "[racesave] %s: %s", path.c_str(), gt5rs::text_of(r));
        if (r == WHOLE) fprintf(stderr, "; saved %s, %.1f s into the race, %d cars, %d laps, the player is %d\n", s->when.c_str(), s->clock / 60.0, s->cars, s->laps, s->player);
        else fprintf(stderr, " (%s; %s). Here: %s; %s\n", s->build.c_str(), s->game.c_str(), build.c_str(), game.c_str());
        const int k = slot_of_kind(s->kind);
        if (r == WHOLE && i == 2 && got[k]) continue;      // the player's own of that kind goes first, when it can be used
        if (r == WHOLE && (i == 2 || k == i)) { got[k] = s; when += (when.empty() ? "" : ", ") + s->when; } else bad = std::max(bad, r);
    }
    if (got[0] || got[1]) {
        {
            std::lock_guard<std::mutex> lk(s_mx);
            for (int k = 0; k < 2; k++) s_want[k] = got[k];
            s_waiting.store(1, std::memory_order_relaxed);
        }
        static const char* const now[2] = {"Now start that race again", "现在重新开始那场比赛"};
        notice((now[0] + ("\n" + when)).c_str(), (now[1] + ("\n" + when)).c_str(), 6000);
    } else {
        s_there.store(bad != NO_FILE, std::memory_order_relaxed);
        if (bad == OTHER_BUILD || bad == OTHER_GAME) notice("That race was saved with another version", "那场比赛由其他版本保存", 6000);
        else if (bad == NO_FILE) notice("No race is saved", "没有已保存的比赛");
        else notice("The saved race can't be read", "无法读取已保存的比赛", 6000);
    }
    s_busy.store(0, std::memory_order_release);
}
void start_thread(void (*fn)())
{
    if (s_busy.exchange(1, std::memory_order_acq_rel)) return;
    try { std::thread(fn).detach(); } catch (...) { s_busy.store(0, std::memory_order_release); }
}

// The graphics stopped for good (g_ps3_gpu_lost_save, from the window's thread, before the player is told): the game's own memory is whole
// and the race goes on unseen, so it is saved as if the player had asked. The next start goes on with it by itself: kAfter says so.
bool s_looked;                                           // for it, once a start
int save_at_a_stop()
{
    if (!found() || !s_here.load(std::memory_order_relaxed)) return 0;
    const int before = s_wrote.load(std::memory_order_acquire);
    for (int i = 0; i < 100 && s_busy.load(std::memory_order_acquire); i++) std::this_thread::sleep_for(std::chrono::milliseconds(10));    // one is being written
    s_at_stop.store(1, std::memory_order_relaxed);
    start_thread(save_now);
    for (int i = 0; i < 300 && s_busy.load(std::memory_order_acquire); i++) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    const bool ok = s_wrote.load(std::memory_order_acquire) != before;
    fprintf(stderr, "[racesave] the graphics stopped: the race is %s\n", ok ? "saved, and the next start goes on with it" : "not saved");
    return ok;
}
const bool s_at_a_stop = (g_ps3_gpu_lost_save = save_at_a_stop, true);

// A list the race made anew: where the old one was may be somebody else's by now. A piece nothing in the race leads to any more isn't touched.
void check_links()
{
    for (size_t i = 0; i < st.pieces.size(); i++) {
        const State::Link& l = st.links[i];
        if (st.gone[i] || l.from < 0) continue;
        const Watched& up = st.pieces[(size_t)l.from];
        bool ok = !st.gone[(size_t)l.from];
        if (ok && rd32(up.ea + l.off) != l.at) {
            ok = false;                                  // (two that take turns: it is still there, at another place)
            for (uint32_t o = 0; o + 4 <= up.bytes && !ok; o += 4) ok = rd32(up.ea + o) == l.at;
        }
        st.gone[i] = !ok;
    }
}

const std::vector<std::pair<uint32_t, uint32_t>>* s_spans;           // part_back's, on the race's thread
const std::vector<Watched>* s_spans_of;
uint32_t today(uint32_t was)
{
    for (size_t i = 0; i < s_spans_of->size(); i++) {
        const Watched& p = (*s_spans_of)[i];
        if (was - p.ea < p.bytes) return (*s_spans)[i].second ? (*s_spans)[i].second + (was - p.ea) : 0;
    }
    return 0;
}

// The words into the game, all of them; while the race stands, what its last step changed back again; then what the port itself kept of
// that race. false: the race isn't there any more, nothing was written.
bool put_in(bool first)
{
    if (first) st.gone.assign(st.pieces.size(), 0);
    check_links();
    for (size_t i = 0; i < st.pieces.size(); i++) if (const Watched& p = st.pieces[i]; p.mode != ONLY_KNOWN && !p.late && (st.gone[i] || !live(p))) { fprintf(stderr, "[racesave] %s is gone: it goes on as it is\n", p.path.c_str()); return false; }
    if (first) {
        for (const Run& r : st.plan.runs) gt5_guest_write(r.ea, &st.plan.words[r.at], r.n * 4);
        st.still.assign(st.pieces.size(), {});
        for (size_t i = 0; i < st.pieces.size(); i++) {
            const uint8_t* const b = st.pieces[i].hold ? live(st.pieces[i]) : nullptr;
            if (!b) continue;
            st.still[i].resize(st.pieces[i].count());
            memcpy(st.still[i].data(), b, st.still[i].size() * 4);
        }
    } else {
        const auto alive = [](uint32_t v) {
            for (size_t i = 0; i < st.pieces.size(); i++) if (v - st.pieces[i].ea < st.pieces[i].bytes) return !st.gone[i];
            return false;
        };
        for (size_t i = 0; i < st.pieces.size(); i++) {
            const Watched& p = st.pieces[i];
            const uint8_t* const b = st.gone[i] || st.still[i].empty() ? nullptr : live(p);
            if (b) hold_still(p, st.still[i].data(), b, st.space, alive, [&](uint32_t w, uint32_t n) { gt5_guest_write(p.ea + 4 * w, &st.still[i][w], 4 * n); });
        }
    }
    s_spans = &st.spans; s_spans_of = &st.in->pieces;
    for (const Part& p : st.in->parts) gt5rw::part_back({p.name, p.bytes}, today);
    return true;
}

// ---- the test ---------------------------------------------------------------------------------------------------------------------------
bool places(std::vector<float>* v)
{
    float at[96];
    const int n = gt5_telemetry_places(at, 32);
    if (n < 1) return false;
    v->insert(v->end(), at, at + 3 * n);
    return true;
}
void track_write(uint32_t clock)
{
    Track& t = s_track;
    if (!t.writing || clock < t.from + 60 * (t.n + 1)) return;
    if (clock != t.from + 60 * (t.n + 1) || !places(&t.at)) { t.writing = false; return; }
    if (++t.n < SECONDS) return;
    t.writing = false;
    std::vector<uint8_t> b(4 + t.at.size() * 4);
    memcpy(&b[0], &t.from, 4);
    memcpy(&b[4], t.at.data(), b.size() - 4);
    fprintf(stderr, "[racesave-test] the twenty seconds after the save %s\n", write_whole(kDir, "test.track", b) ? "are kept" : "can't be written");
}
void track_read(uint32_t from)
{
    std::vector<uint8_t> b;
    Track& t = s_track;
    t = Track();
    if (!read_whole(std::string(kDir) + "/test.track", &b) || b.size() < 4 || (b.size() - 4) % (12 * SECONDS)) return;
    memcpy(&t.from, &b[0], 4);
    t.at.resize((b.size() - 4) / 4);
    memcpy(t.at.data(), &b[4], b.size() - 4);
    t.comparing = t.from == from;
}
void track_compare(uint32_t clock, int player)
{
    Track& t = s_track;
    if (!t.comparing || clock < t.from + 60 * (t.n + 1)) return;
    std::vector<float> now;
    const size_t each = t.at.size() / SECONDS;
    if (clock != t.from + 60 * (t.n + 1) || !places(&now) || now.size() != each) { t.comparing = false; return; }
    float most = 0, mine = 0;
    size_t who = 0;
    for (size_t i = 0; i < each / 3; i++) {
        const float* const a = &t.at[t.n * each + 3 * i];
        const float d = std::sqrt((now[3 * i] - a[0]) * (now[3 * i] - a[0]) + (now[3 * i + 1] - a[1]) * (now[3 * i + 1] - a[1]) + (now[3 * i + 2] - a[2]) * (now[3 * i + 2] - a[2]));
        if ((int)i == player) mine = d;
        else if (d > most) { most = d; who = i; }
    }
    t.n++;
    t.worst = std::max({t.worst, most, mine});
    fprintf(stderr, "[racesave-test] %u s on: the opponents at the most %.3f m (car %zu) from where they were then, the player %.3f m\n", t.n, most, who, mine);
    if (t.n == SECONDS) t.comparing = false;
}

void go_in(const std::shared_ptr<const Save>& s)
{
    const double t0 = now_us();
    if (!refresh(false)) { st.dead = true; return; }
    look_all();
    leads_all();
    const Where& w = *where();
    Report r;
    Why why = player_of(st.pieces) == s->player ? FITS : OTHER_PLACE;
    if (why == FITS) why = plan(*s, st.pieces, st.space, spots(), must(), Cells{in_cars(0x80) + "+4", w.car, s->cars, s->player, s_in.slots[(size_t)s->player].car.size() > 0x28 && s->slots[(size_t)s->player].car.size() == s_in.slots[(size_t)s->player].car.size() && !memcmp(&s_in.slots[(size_t)s->player].car[0x28], &s->slots[(size_t)s->player].car[0x28], s_in.slots[(size_t)s->player].car.size() - 0x28)}, test().loose, live, &st.plan, &r);
    const double us = now_us() - t0;
    fprintf(stderr, "[racesave] the race saved %s, %.1f s into it, over this one at %.1f s: %s%s%s\n", s->when.c_str(), s->clock / 60.0, rd32(st.R + w.clock) / 60.0, gt5rs::text_of(why), r.piece.empty() ? "" : ": ", r.piece.c_str());
    fprintf(stderr, "[racesave] %u words in %zu runs, %u of them pointers; %u pointers stay today's; of %u numbers that never moved %u are others (the player's car %.1f %%, any other at the most %.1f %%); %u pieces left out; worked out in %.1f ms\n",
            r.words, st.plan.runs.size(), r.pointers, r.stay, r.constant, r.constant_other, 100 * r.mine_differ, 100 * r.others_differ, r.left_out, us / 1000.0);
    for (size_t i = 0; i < r.lines.size() && i < (test().any ? 400u : 12u); i++) fprintf(stderr, "[racesave]   %s\n", r.lines[i].c_str());
    for (auto& x : s_want) x.reset();
    s_waiting.store(0, std::memory_order_relaxed);
    if (why != FITS) {
        if (why == OTHER_CAR) notice("Not the saved race: a car isn't as it was", "与保存的比赛不符：有赛车已改变", 6000);
        else notice("This isn't the saved race", "这不是已保存的比赛", 6000);
        return;
    }
    st.in = s;
    st.spans.assign(s->pieces.size(), {0, 0});
    for (size_t i = 0; i < s->pieces.size(); i++)
        for (const Watched& p : st.pieces) if (p.path == s->pieces[i].path && p.name == s->pieces[i].name && p.bytes == s->pieces[i].bytes) { st.spans[i] = {s->pieces[i].ea, p.ea + shift(s->pieces[i], p)}; break; }
    // What moved in that race counts as moved from now on, should this one be saved again.
    for (const Watched& o : s->pieces) for (Watched& p : st.pieces) if (p.path == o.path && p.moved.size() == o.moved.size() && p.bytes == o.bytes) for (size_t g = 0; g < p.moved.size(); g++) { p.moved[g] |= o.moved[g]; p.data[g] |= o.data[g]; }
    st.stand = STAND;
}

void settings()
{
    if (st.asked && st.gen == g_gt5_settings_gen) return;
    st.gen = g_gt5_settings_gen;
    const bool on = gt5_setting_bool("GT5_RACE_SAVE", 0) != 0;
    if (on != st.on || !st.asked) {
        if (on) fprintf(stderr, "[racesave] on%s\n", found() ? test().any ? ", with its test" : "" : ": not in this copy of the game");
        if (!on) { forget(); for (auto& w : s_want) w.reset(); s_waiting.store(0, std::memory_order_relaxed); }
        else if (st.asked) st.on_at = s_session.load(std::memory_order_acquire);
    }
    st.asked = true;
    st.on = on;
}

int before(uint32_t R)
{
    std::lock_guard<std::mutex> lk(s_mx);
    st.in_step = true;
    settings();
    if (!st.on || !found()) return 0;
    const Where& w = *where();
    const uint32_t clock = rd32(R + w.clock);
    const int session = s_session.load(std::memory_order_acquire);
    if (R != st.R || session != st.session || (!st.stand && st.clock_after && clock < st.clock_after)) {
        forget();
        st.R = R; st.session = session;
        st.whole = session != st.on_at || clock < 120;      // not by the clock alone: it runs while the cars wait on the grid, 50 s and more
        s_last.reset();
    }

    if (st.stand > 0) {
        st.stand--;
        if (put_in(false)) {
            gt5_rewind_jump(R, st.stand > 0);
            if (!st.stand) { st.still.clear(); st.still.shrink_to_fit(); st.plan = Plan(); }
            return 1;
        }
        st.stand = 0;
        gt5_rewind_jump(R, 0);
        return 0;
    }
    const gt5rw::Facts f = facts_of(R);
    const bool may = !st.dead && !gt5rw::why_not(f), can = may && gt5_race_hands() == 1 && rd32(R + w.over) == 0;
    // Watched from the grid on, before the player has the car: what moves there only, is known as moved too. Not all of it may be there yet, so then it
    // is tried again, once a second.
    if (!st.watching && (can || (may && st.early < 600 && st.early++ % 60 == 0))) { st.kind = f.mode; st.watching = refresh(true); st.dead = can && !st.watching; }
    if (!st.watching) return 0;
    if (st.idle_on) {
        for (size_t i = 0; i < st.pieces.size() && i < st.idle.size(); i++)
            if (!st.idle[i].empty()) if (const uint8_t* const b = live(st.pieces[i])) others(st.pieces[i], st.idle[i].data(), b);
        st.idle_on = false;
    }
    st.steps++;
    if (st.steps % 60 == 0) look_all();
    st.hands = can ? st.hands + 1 : 0;
    st.can = can && !st.dead && s_in.R == R;
    s_here.store(st.can, std::memory_order_relaxed);
    if (test().any) { track_write(clock); if (st.in) track_compare(clock, st.in->player); }

    if (test().save > 0 && st.can && !s_last && clock == (uint32_t)(test().save * 60)) start_thread(save_now);
    if (test().again > 0 && st.can && s_last && s_last->clock + (uint32_t)(test().again * 60) == clock) { s_want[slot_of_kind(s_last->kind)] = s_last; s_last.reset(); fprintf(stderr, "[racesave-test] that race again\n"); }
    if (st.can && st.whole && st.hands >= SETTLE) {
        const std::shared_ptr<const Save> s = s_want[slot_of_kind(st.kind)];
        if (s && s->kind == st.kind && same_cars(*s)) go_in(s);
        if (st.stand > 0) {
            st.stand--;
            if (put_in(true)) { notice("The saved race goes on", "继续已保存的比赛", 3000); if (test().any) track_read(s->clock); gt5_rewind_jump(R, 1); return 1; }
            st.stand = 0;
        }
    }
    return 0;
}

void after(uint32_t R)
{
    std::lock_guard<std::mutex> lk(s_mx);
    st.in_step = false;
    if (!st.on || !found() || R != st.R) return;
    st.clock_after = rd32(R + where()->clock);
    if (!st.watching || st.stand) return;
    if (st.steps > 300 && st.steps % 60 != 30) return;   // every step at first, then once a second: which words others write between two
    st.idle.resize(st.pieces.size());
    for (size_t i = 0; i < st.pieces.size(); i++) {
        const Watched& p = st.pieces[i];
        const uint8_t* const b = p.hold ? live(p) : nullptr;
        st.idle[i].resize(b ? p.count() : 0);
        if (b) memcpy(st.idle[i].data(), b, p.count() * 4u);
    }
    st.idle_on = true;
}

// ---- a car comes in ------------------------------------------------------------------------------------------------------------------
std::vector<uint8_t> bytes_at(uint32_t ea, uint32_t n) { return n && n <= 65536 && mem.ok(ea, n) ? std::vector<uint8_t>(vm_base + ea, vm_base + ea + n) : std::vector<uint8_t>(); }

void entry(uint32_t org, uint32_t slot, uint32_t rec)
{
    if (!found() || slot >= 32 || !mem.ok(rec, 0x24)) return;
    const Where& w = *where();
    const uint32_t R = rd32(org + gt5rw::kOrgRace), d = R ? rd32(R + 4) : 0;
    if (!mem.ok(d, w.setup)) return;
    std::lock_guard<std::mutex> lk(s_mx);
    settings();
    const int mode = gt5_event_mode();
    std::vector<uint8_t> setup = bytes_at(d, w.setup);
    if (slot == 0 || R != s_in.R || !other_numbers(setup, s_in.setup).empty()) {
        s_in = Entered();
        s_in.R = R; s_in.mode = mode; s_in.seat = s_seat;
        const std::shared_ptr<const Save> s = st.on ? s_want[slot_of_kind(mode)] : nullptr;
        if (s) {
            const std::vector<uint32_t> at = other_numbers(s->setup, setup);
            const bool same = test().loose && s->setup.size() == setup.size() ? !memcmp(&s->setup[0x28], &setup[0x28], 0x10) : at.empty();     // loose: track and cars
            const bool online = mem.rd8(d + 0x48) != 0 || gt5rw::lan();
            s_in.other = s->kind != mode || online || mem.rd16(d + 4) != 0 || !same || s_seat != s->player;
            if (!s_in.other) s_in.from = s;
            fprintf(stderr, "[racesave] a race is made ready: %s", s_in.other ? "not the saved one" : "the saved one, with its opponents\n");
            if (s_in.other) fprintf(stderr, " (kind %d, saved %d; online %d; the player is %d, saved %d; %zu of its numbers differ)\n", mode, s->kind, online, s_seat, s->player, at.size());
            for (size_t i = 0; i < at.size() && i < 12 && at[i] + 4 <= s->setup.size() && at[i] + 4 <= setup.size(); i++) {
                uint32_t was, is;
                memcpy(&was, &s->setup[at[i]], 4);
                memcpy(&is, &setup[at[i]], 4);
                fprintf(stderr, "[racesave]   +%X: %08X, saved %08X\n", at[i], swap32(is), swap32(was));
            }
        }
    }
    s_in.setup = std::move(setup);
    if (s_in.slots.size() <= slot) s_in.slots.resize(slot + 1);
    const uint32_t car = rd32(rec + 8), car_n = rd32(rec + 0x0C), names = rd32(rec + 0x10), names_n = rd32(rec + 0x14);
    Slot now;
    now.car = bytes_at(car, car_n); now.names = bytes_at(names, names_n);
    if (s_in.from && slot < s_in.from->slots.size()) {
        const Slot& was = s_in.from->slots[slot];
        const bool fits = was.car.size() == now.car.size() && was.names.size() == now.names.size() && now.car.size() > 0x28;
        if (!fits) {
            fprintf(stderr, "[racesave] car %u comes in with %zu and %zu bytes, saved %zu and %zu: not the saved race\n", slot, now.car.size(), now.names.size(), was.car.size(), was.names.size());
            s_in.from.reset();
        } else if ((int)slot != s_in.from->player) {
            gt5_guest_write(car + 0x28, &was.car[0x28], (uint32_t)was.car.size() - 0x28);
            if (!was.names.empty()) gt5_guest_write(names, was.names.data(), (uint32_t)was.names.size());
            memcpy(&now.car[0x28], &was.car[0x28], was.car.size() - 0x28);
            now.names = was.names;
        } else {
            size_t n = 0, first = 0;
            for (size_t i = 0x28; i < now.car.size(); i++) if (now.car[i] != was.car[i] && !n++) first = i;
            fprintf(stderr, "[racesave] the player's car: %zu of %zu bytes are others than then, the first at +%zX\n", n, now.car.size(), first);
        }
    }
    s_in.slots[slot] = std::move(now);
}

}  // namespace

// ---- around the race's step (gt5_rewind.cpp has the hook) ----------------------------------------------------------------------------
extern "C" int gt5_racesave_before(uint32_t R) { return before(R); }
extern "C" void gt5_racesave_after(uint32_t R) { after(R); }
// The game puts a race away (0), or starts the one that stands on the grid (1): that is still the race that was made ready, and watched since.
extern "C" void gt5_racesave_session(int started)
{
    static std::atomic<int> before_it{0};
    if (!started || before_it.load(std::memory_order_relaxed)) s_session.fetch_add(1, std::memory_order_acq_rel);
    before_it.store(started, std::memory_order_relaxed);
    s_here.store(0, std::memory_order_relaxed);
}

// wrap:race_entry: a car enters the race that is being loaded. r3 the Organizer, r4 its number, r5 -> {.., +8 the car and its drivers as bytes, +C how
// many, +10 the names, +14 how many, ..}, all of them the list's own copies.
extern "C" int gt5_pre_race_entry(ppu_context* ctx) { entry((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5]); return 0; }
extern "C" void gt5_hook_race_entry(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}

// A car goes onto the race's list (gt5_hardmode.cpp, wrap:race_reserve): op the list's owner, mine: it is the player's.
extern "C" void gt5_racesave_reserve(uint32_t op, int mine)
{
    if (!s_looked && found()) {
        s_looked = true;
        const bool stopped = remove(kAfter) == 0;
        const bool on = stopped && gt5_setting_bool("GT5_RACE_SAVE", 0);
        s_from_stop.store(on, std::memory_order_relaxed);
        if (test().go || on) load_now();
    }
    const uint32_t list = mem.ok(op, 4) ? rd32(op) : 0, n = mem.ok(list, 8) ? rd32(list + 4) : 0;
    std::lock_guard<std::mutex> lk(s_mx);
    if (n == 0) s_seat = -1;
    if (mine && n < 32) s_seat = (int)n;
}

// The race's numbers as it starts (gt5_rain.cpp, wrap:race_live): the saved race had this weather.
extern "C" int gt5_racesave_weather(uint8_t* d)
{
    if (!found()) return 0;
    std::lock_guard<std::mutex> lk(s_mx);
    const Where& w = *where();
    const bool saved = s_in.from && s_in.from->live.size() == w.setup;
    if (saved) for (const Span& x : kDrawn) memcpy(d + x.from, &s_in.from->live[x.from], x.to - x.from);
    s_in.live.assign(d, d + w.setup);
    return saved ? 1 : 0;
}

// ---- the menu --------------------------------------------------------------------------------------------------------------------------
extern "C" int gt5_racesave_found(void) { return found() ? 1 : 0; }
extern "C" int gt5_racesave_here(void) { return s_here.load(std::memory_order_relaxed); }
extern "C" int gt5_racesave_there(void)
{
    if (s_there.load(std::memory_order_relaxed) < 0) {
        int have = 0;
        for (const char* const n : {kFile[0], kFile[1], kStop}) if (FILE* const f = found() ? fopen((std::string(kDir) + "/" + n).c_str(), "rb") : nullptr) { fclose(f); have = 1; }
        s_there.store(have, std::memory_order_relaxed);
    }
    return s_there.load(std::memory_order_relaxed);
}
extern "C" int gt5_racesave_waiting(void) { return s_waiting.load(std::memory_order_relaxed); }
extern "C" void gt5_racesave_save(void) { if (found()) start_thread(save_now); }
extern "C" void gt5_racesave_go(void)
{
    if (!found()) return;
    if (s_waiting.load(std::memory_order_relaxed)) {
        std::lock_guard<std::mutex> lk(s_mx);
        for (auto& w : s_want) w.reset();
        s_waiting.store(0, std::memory_order_relaxed);
        notice("No longer waiting for the saved race", "不再等待已保存的比赛");
        return;
    }
    start_thread(load_now);
}
