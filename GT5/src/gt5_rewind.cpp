// gt5_rewind.cpp - GT5_REWIND=1 (off by default): hold a button in a race and it runs backwards, let go and drive on from there.
//
// A race is moved on by one function, once every sixtieth of a second on a thread of its own (wrap:race_step in
// src/native/ppu_natives.txt). Between two of those steps a race is only what lies in memory: the race's own state R, the cars
// (CarControl) and who drives them (DriverControl), and what those three lead to. So:
//   - as the player gets the car, the pieces of the game's heap that belong to the race are looked up (gt5_rewind_heap.h): from
//     those three along pointers, by the names the game's classes have, the same in every release;
//   - every second step they are kept, as what is different from the last time (gt5_rewind_core.h), 20 seconds of it;
//   - while the button is held each step is given an older state, two sixtieths earlier than the last, and the game then makes its
//     ordinary step from there. So the picture, the display and the sound follow by themselves.
// Not put back: locks, words that other threads write (seen as what changes between two steps), pointers to something that isn't
// among these pieces, pieces the game has freed since. The replay is not touched: it shows the race as it was driven, there and back.
//
// Only in single and career races against the computer: not online, in LAN play, with two players, in time trials, drift trials or
// licences, not in Hardcore, and only while the player has the car: the past is thrown away in the pits and at the finish. A race
// that was wound back is marked, and its laps are no records in the port (gt5_rewound_now).
//
// GT5_REWIND_TEST=1: a test. Every ten seconds of a race the last half second is driven twice from the same state and the two are
// compared, word by word and in metres; every fourth time the button is held by itself for three seconds instead. "[rewind-test]"
// says what differs and what it costs. GT5_REWIND_SKIP and GT5_REWIND_ADD ("R+A28,Render"): pieces to leave out or to take in,
// by the path the log gives them or by a part of the class's name.
// Why it is done this way, and what else was looked at: wip_v0102\deck1221\sixty\rewind\DESIGN.md.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <deque>
#include <string>
#include <thread>
#include <vector>

#include "gt5_rewind.h"
#include "gt5_rewind_game.h"
#include "ppu_context.h"

extern "C" volatile unsigned g_gt5_settings_gen;
extern "C" int gt5_setting_bool(const char* key, int if_unset);
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" void gt5_menu_notice(int id, const char* en, const char* zh, unsigned ms);   // runtime/settings/gt5_menu.h
extern "C" int gt5_telemetry_places(float* xyz, int max);   // gt5_telemetry.cpp
extern "C" int gt5_race_hands(void);                     // gt5_autopilot.cpp
extern "C" int ppu_lwmutex_known(uint32_t addr);         // the runtime's ppu_sysprx.cpp
extern "C" void gt5_guest_write(uint32_t to, const void* from, uint32_t n);         // gt5_guestcopy.cpp

namespace {

using namespace gt5rw;

constexpr int GT5_NOTICE_HUD = 2;                        // (gt5_menu.h's)
constexpr uint32_t kSeconds = 20;                        // of the race are kept
constexpr size_t kRoom = 48u << 20;                      // bytes for them at the most
#ifdef GT5_REWIND_OWN_CLOCK
double now_us() { return GT5_REWIND_OWN_CLOCK; }         // linux/test_rewind_race.cpp
#else
double now_us() { return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
#endif
uint64_t now_ms() { return (uint64_t)(now_us() / 1000.0); }

// ---- what other threads ask and say --------------------------------------------------------------------------------------------
std::atomic<int> s_session{0}, s_used{0}, s_going{0}, s_here{0}, s_again{0};
std::atomic<int> s_key{0};
std::atomic<uint64_t> s_pad_at{0}, s_wheel_at{0};        // the button is held, as of then
std::atomic<uint64_t> s_auto_until{0};                   // the test holds it until then

bool button()
{
    if (s_key.load(std::memory_order_relaxed)) return true;
    const uint64_t t = now_ms(), p = s_pad_at.load(std::memory_order_relaxed), w = s_wheel_at.load(std::memory_order_relaxed);
    return t < s_auto_until.load(std::memory_order_relaxed) || (p && t - p < 250) || (w && t - w < 250);     // (a controller that was unplugged with the button down says no more)
}

// ---- other features' own states --------------------------------------------------------------------------------------------------
struct Part { const char* name; uint32_t size; void (*save)(void*); void (*load)(const void*); std::vector<uint8_t> now; void (*moves)(void*, uint32_t (*)(uint32_t)) = nullptr; };
std::vector<Part>& parts() { static std::vector<Part> v; return v; }
bool s_began;

struct Cost { double sum = 0, most = 0; int n = 0; void add(double us) { sum += us; most = std::max(most, us); n++; } double mean() const { return n ? sum / n : 0.0; } };

// ---- the race's thread's own ----------------------------------------------------------------------------------------------------
struct State {
    uint32_t R = 0, clock_after = 0;
    int session = -1;
    unsigned gen = 0;
    bool asked = false, on = false, test = false;
    const char* why = nullptr;                           // said last
    Heap<Mem> heap;
    Ring ring;
    Hand hand;
    bool built = false, dead = false, was_live = false;
    struct Meta { uint32_t at = 0; int from = -1; uint32_t off = 0; std::string path, name; };   // beside each block
    std::vector<Meta> meta;
    int takes = 0;
    double idle_at = 0;
    uint32_t foreign = 0, held_from = 0, furthest = 0, back_n = 0, put_words = 0, put_kept = 0, races = 0;
    Cost keep, put, idle, walk;
    std::string skip, add;
    // the test
    int phase = 0, left = 0, round = 0, compared = 0, differed = 0;
    std::vector<uint8_t> first;
    std::vector<float> first_at;
    uint32_t next_test = 0;
} st;

const uint8_t* live(const Block& b)
{
    if (b.part >= 0) return parts()[(size_t)b.part].now.data();
    for (int i = 0; i < 4; i++) {                        // the heap's tables may be in the middle of a change by another thread
        const Piece p = st.heap.piece(b.ea);
        if (p.live && p.ea == b.ea && (p.bytes & ~3u) == b.bytes) return vm_base + b.ea;
        std::this_thread::yield();
    }
    return nullptr;
}

// The race's pieces as they are now; new ones join the ring. false: something isn't as expected.
bool look_up()
{
    const double t0 = now_us();
    Walk<Mem> w{st.heap, kRules, (int)(sizeof kRules / sizeof kRules[0]), kImgLo, kImgHi};
    if (!walk_race("[rewind]", &st.heap, st.R, &w, words_of(st.skip), words_of(st.add))) return false;
    const bool first = st.meta.empty();
    int fresh = 0, locks = 0;
    std::vector<int> to((size_t)w.list.size(), -1);      // place in the walk's list -> block
    for (size_t i = 0; i < w.list.size(); i++) {
        const Found& f = w.list[i];
        const int have = st.ring.find(f.ea);
        if (have >= 0 && !st.ring.blocks()[(size_t)have].gone && st.ring.blocks()[(size_t)have].ea == f.ea && st.ring.blocks()[(size_t)have].bytes == (f.bytes & ~3u)) { to[i] = have; continue; }
        const int b = to[i] = st.ring.add(f.ea, f.bytes);
        st.meta.resize((size_t)b + 1);
        st.meta[(size_t)b] = {f.at, f.from >= 0 ? to[(size_t)f.from] : -1, f.off, w.path((int)i), f.name};
        fresh++;
        // Locks in it: {owner, waiter, kind, depth, queue, 0}; the runtime knows each by its address.
        for (uint32_t o = 0; o + 24 <= f.bytes; o += 8) {
            const uint32_t kind = rd32(f.ea + o + 8);
            if (kind && kind < 0x100u && ppu_lwmutex_known(f.ea + o)) { st.ring.never(f.ea + o, 24); locks++; }
        }
    }
    if (first)
        for (size_t k = 0; k < parts().size(); k++) {
            const int b = st.ring.add(0, (parts()[k].size + 3) & ~3u, (int)k);
            st.meta.resize((size_t)b + 1);
            st.meta[(size_t)b].path = std::string("(") + parts()[k].name + ")";
        }
    const double us = now_us() - t0;
    st.walk.add(us);
    if (first || st.test) {
        fprintf(stderr, "[rewind] %s%zu pieces, %.0f KB, %d locks in them, %zu of other features; found in %.1f ms (%u too big, %zu classes not entered)\n",
                first ? "this race: " : "again: ", w.list.size(), st.ring.bytes_state() / 1024.0, locks, parts().size(), us / 1000.0, w.refused_big, w.refused.size());
        if (!first && fresh) fprintf(stderr, "[rewind] %d of them are new\n", fresh);
    }
    if (st.test && first) {
        for (size_t i = 0; i < w.list.size() && i < 400; i++) fprintf(stderr, "[rewind-test]   %-28s %6u  %s\n", w.path((int)i).c_str(), w.list[i].bytes, w.list[i].name.c_str());
        for (const std::string& n : w.refused) fprintf(stderr, "[rewind-test]   not entered: %s\n", n.c_str());
    }
    return true;
}

// Before anything is written: a piece the game has freed and given to somebody else meanwhile looks the same from outside. It is the
// race's as long as the one that led to it still does.
void check_links()
{
    std::vector<Block>& b = st.ring.blocks();
    for (size_t i = 0; i < b.size(); i++) {
        const State::Meta& m = st.meta[i];
        if (b[i].gone || m.from < 0) continue;
        const Block& up = b[(size_t)m.from];
        bool ok = !up.gone;
        if (ok && rd32(up.ea + m.off) != m.at) {
            ok = false;                                  // (two that take turns: it is still there, at another place)
            for (uint32_t o = 0; o + 4 <= up.bytes && !ok; o += 4) ok = rd32(up.ea + o) == m.at;
        }
        if (!ok) b[i].gone = true;
    }
}

void keep(uint32_t clock)
{
    const double t0 = now_us();
    for (Part& p : parts()) p.save(p.now.data());
    st.ring.take(clock, live);
    st.keep.add(now_us() - t0);
}

PutStats put_back()
{
    const double t0 = now_us();
    check_links();
    const PutStats r = st.ring.put(live, [](const Block& b, uint32_t off, const void* p, uint32_t n) {
        if (b.part >= 0) parts()[(size_t)b.part].load(p);
        else gt5_guest_write(b.ea + off, p, n);
    });
    st.put.add(now_us() - t0);
    st.put_words += r.words;
    if (r.kept && !st.put_kept) {
        const int i = st.ring.find(r.kept_ea);
        fprintf(stderr, "[rewind] a pointer stays as it is now: %s +%X (%08X, was %08X)\n", i >= 0 ? st.meta[(size_t)i].path.c_str() : "?",
                i >= 0 ? r.kept_ea - st.ring.blocks()[(size_t)i].ea : r.kept_ea, r.kept_is, r.kept_was);
    }
    st.put_kept += r.kept;
    return r;
}

double seconds(uint32_t ticks) { return ticks / 60.0; }

void sum_up()
{
    if (!st.keep.n) return;
    fprintf(stderr, "[rewind] %d states kept, %.0f us each (%.0f at most), %.1f MB; the watch between steps %.0f us; gone back %u times, %.0f us a state, %u pointers left as they were\n",
            st.keep.n, st.keep.mean(), st.keep.most, st.ring.bytes_used() / 1048576.0, st.idle.mean(), st.back_n, st.put.mean(), st.put_kept);
}

void new_race(uint32_t R)
{
    sum_up();
    st.R = R;
    st.ring.clear();
    st.meta.clear();
    st.hand = Hand();
    st.built = st.dead = false;
    st.takes = 0; st.idle_at = 0; st.foreign = st.furthest = st.back_n = st.put_words = st.put_kept = 0;
    st.keep = st.put = st.idle = st.walk = Cost();
    st.phase = 0; st.next_test = 0;
    st.why = nullptr;
    st.clock_after = 0;
    s_used.store(0, std::memory_order_relaxed);
    s_going.store(0, std::memory_order_relaxed);
    s_here.store(0, std::memory_order_relaxed);
    s_again.store(0, std::memory_order_relaxed);
}

void settings()
{
    if (st.asked && st.gen == g_gt5_settings_gen) return;
    st.gen = g_gt5_settings_gen;
    st.asked = true;
    const bool on = gt5_setting_bool("GT5_REWIND", 0) != 0;
    if (on && !st.on) {
        const auto text = [](const char* k) { const char* const e = getenv(k); return std::string(e ? e : ""); };
        const char* const t = getenv("GT5_REWIND_TEST");
        st.test = t && atoi(t) != 0;
        st.skip = text("GT5_REWIND_SKIP");
        st.add = text("GT5_REWIND_ADD");
        fprintf(stderr, "[rewind] on%s\n", st.test ? ", with its test" : "");
    }
    if (!on && st.on) {
        const int used = s_used.load(std::memory_order_relaxed);         // the race stays one that was wound back
        const uint32_t clock = st.clock_after;
        new_race(st.R);
        st.ring.release();
        st.clock_after = clock;
        s_used.store(used, std::memory_order_relaxed);
        fprintf(stderr, "[rewind] off\n");
    }
    st.on = on;
}

// ---- the test --------------------------------------------------------------------------------------------------------------------
constexpr int kTestSteps = 30;

std::vector<uint8_t> whole()
{
    std::vector<uint8_t> v;
    for (const Block& b : st.ring.blocks()) {
        if (b.part >= 0) { Part& q = parts()[(size_t)b.part]; q.save(q.now.data()); }
        const uint8_t* const p = b.gone ? nullptr : live(b);
        if (p) v.insert(v.end(), p, p + b.bytes);
        else v.resize(v.size() + b.bytes);
    }
    return v;
}
std::vector<float> places()
{
    std::vector<float> v(64 * 3);
    v.resize((size_t)std::max(gt5_telemetry_places(v.data(), 64), 0) * 3);
    return v;
}
void compare(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, const std::vector<float>& pa, const std::vector<float>& pb)
{
    float far = 0;
    int who = -1;
    for (size_t i = 0; i + 2 < pa.size() && pa.size() == pb.size(); i += 3) {
        const float d = std::sqrt((pa[i] - pb[i]) * (pa[i] - pb[i]) + (pa[i + 1] - pb[i + 1]) * (pa[i + 1] - pb[i + 1]) + (pa[i + 2] - pb[i + 2]) * (pa[i + 2] - pb[i + 2]));
        if (d > far || who < 0) { far = d; who = (int)(i / 3); }
    }
    uint32_t words = 0, blocks = 0, lines = 0, elsewhere = 0;
    const uint32_t lo = st.heap.base();
    size_t at = 0;
    std::string text;
    for (size_t k = 0; k < st.ring.blocks().size() && a.size() == b.size(); at += st.ring.blocks()[k].bytes, k++) {
        const Block& bl = st.ring.blocks()[k];
        if (bl.gone) continue;
        uint32_t n = 0;
        if (bl.part >= 0) {                              // another feature's: said, but no word of the game's (a time of day may be in it)
            uint32_t at1 = 0;
            for (uint32_t o = 0; o + 4 <= bl.bytes; o += 4) if (memcmp(&a[at + o], &b[at + o], 4) && !n++) at1 = o;
            if (n) text += "[rewind-test]   " + st.meta[k].path + ": " + std::to_string(n) + " words of it, the first at " + std::to_string(at1) + "\n";
            continue;
        }
        char one[200];
        int len = 0;
        for (uint32_t o = 0; o + 4 <= bl.bytes; o += 4) {
            uint32_t x, y;
            memcpy(&x, &a[at + o], 4); memcpy(&y, &b[at + o], 4);
            if (x == y || st.ring.never_put((int)k, o / 4)) continue;
            x = swap32(x); y = swap32(y);
            if (x - lo < 0x20000000u && y - lo < 0x20000000u && !((x | y) & 3u)) { elsewhere++; continue; }   // made twice: it lies somewhere else
            float fx, fy;
            memcpy(&fx, &x, 4); memcpy(&fy, &y, 4);
            if (n++ < 3) len += snprintf(one + len, sizeof one - (size_t)len, "  +%X %08X|%08X (%.5g|%.5g)", o, x, y, fx, fy);
            if (len >= (int)sizeof one) len = (int)sizeof one - 1;
        }
        if (!n) continue;
        words += n; blocks++;
        if (lines++ < 40) text += "[rewind-test]   " + st.meta[k].path + " " + st.meta[k].name + ": " + std::to_string(n) + one + "\n";
    }
    fprintf(stderr, "[rewind-test] %s: half a second driven twice from the same moment: %u words differ in %u pieces, %u pointers lead elsewhere, the cars at most %.4f m apart (entry %d of %zu)\n",
            a.size() != b.size() ? "NOT COMPARED" : words ? "different" : "the same", words, blocks, elsewhere, far, who, pa.size() / 3);
    fputs(text.c_str(), stderr);
    st.compared++;
    st.differed += words != 0 || a.size() != b.size();
}
// true: this step is the test's.
bool test_step(uint32_t clock)
{
    if (!st.phase) {
        if (!st.next_test) st.next_test = clock + 300;
        if (clock < st.next_test || st.hand.going || st.hand.stand) return false;
        st.next_test = clock + 600;
        if (++st.round % 4 == 0) { s_auto_until.store(now_ms() + 3000); return false; }
        keep(clock);
        st.phase = 1; st.left = kTestSteps;
        return true;
    }
    if (st.left-- > 0) return true;
    if (st.phase == 1) {
        st.first = whole(); st.first_at = places();
        const PutStats r = put_back();
        fprintf(stderr, "[rewind-test] back half a second: %u words, %u pointers left as they are\n", r.words, r.kept);
        st.phase = 2; st.left = kTestSteps;              // (this step is the first of the second time, as it was of the first)
        return true;
    }
    compare(st.first, whole(), st.first_at, places());
    fprintf(stderr, "[rewind-test] keep %.0f us (%.0f at most), put back %.0f (%.0f), watch %.0f (%.0f), look up %.1f ms; %u states, %.1f MB; %u words are other threads'\n",
            st.keep.mean(), st.keep.most, st.put.mean(), st.put.most, st.idle.mean(), st.idle.most, st.walk.mean() / 1000.0, st.ring.states(), st.ring.bytes_used() / 1048576.0, st.foreign);
    st.phase = 0;
    st.ring.forget();
    st.first.clear(); st.first_at.clear();
    return true;
}

// Once, when the game's program is in memory: the table of the heap's sizes (a search through all of it, not for a race).
// The hour of the day goes back as well: where a day passes in minutes the sun would stay where it was.
uint32_t day_of(uint32_t R)
{
    const uint32_t d = R ? rd32(R + here()->day) : 0, year = d && !(d & 3u) ? rd32(d + kDayFrom) : 0, month = year ? rd32(d + kDayFrom + 4) : 0;
    return year >= 1900 && year < 2200 && month >= 1 && month <= 12 ? d + kDayFrom : 0;
}
struct Day { uint32_t at; uint8_t b[kDayBytes]; };
void day_save(void* to)
{
    Day d;
    memset(&d, 0, sizeof d);
    d.at = day_of(st.R);
    if (d.at) memcpy(d.b, vm_base + d.at, kDayBytes);
    memcpy(to, &d, sizeof d);
}
void day_load(const void* from)
{
    Day d;
    memcpy(&d, from, sizeof d);
    if (d.at && d.at == day_of(st.R) && memcmp(vm_base + d.at, d.b, kDayBytes)) gt5_guest_write(d.at, d.b, kDayBytes);
}

void find_all()
{
    if (!here()) { fprintf(stderr, "[rewind] this copy of the game isn't known here: no rewind\n"); return; }
    const gt5_find_segs* const s = gt5_find_segments();
    st.heap.sizes = Heap<Mem>::find_sizes(mem, s->code_lo, std::min(std::max(s->code_hi, s->data_hi), kImgHi));
    if (!st.heap.sizes) fprintf(stderr, "[rewind] the heap's table of sizes isn't found: no rewind\n");
    gt5_rewind_part("day", sizeof(Day), day_save, day_load);
}
const int s_registered = (ps3_on_loaded(find_all), 0);

// ---- a step ----------------------------------------------------------------------------------------------------------------------
void said_back(uint32_t clock)
{
    static int beat;
    if (st.hand.going) {
        if (beat++ % 10) return;
        char en[48], zh[48];
        const double s = seconds(st.held_from > clock ? st.held_from - clock : 0);
        snprintf(en, sizeof en, "Rewind\n%.1f s", s);
        snprintf(zh, sizeof zh, "倒带\n%.1f 秒", s);
        gt5_menu_notice(GT5_NOTICE_HUD, en, zh, 700);
    } else {
        beat = 0;
        fprintf(stderr, "[rewind] back from %.1f s to %.1f s of the race\n", seconds(st.held_from), seconds(clock));
        if (st.back_n == 1) gt5_menu_notice(GT5_NOTICE_HUD, "This race sets no records", "本场比赛不计入纪录", 3000);
        else gt5_menu_notice(GT5_NOTICE_HUD, nullptr, nullptr, 0);
    }
}

void before(uint32_t R)
{
    const Rel* const at = here();
    if (!at || !st.heap.sizes) return;
    settings();
    const uint32_t clock = rd32(R + at->clock);
    const int session = s_session.load(std::memory_order_acquire);
    if (!st.on) {
        if (!s_used.load(std::memory_order_relaxed)) return;
        if (R != st.R || session != st.session || clock < st.clock_after) s_used.store(0, std::memory_order_relaxed);   // another race, or this one again
        st.clock_after = clock;
        return;
    }
    if (R != st.R || session != st.session || (st.clock_after && (clock < st.clock_after || clock > st.clock_after + 10))) {
        st.session = session;
        new_race(R);
    }
    const Facts f = facts_of(R);
    const char* const no = st.dead ? "the race can't be read" : why_not(f);
    const bool hands = gt5_race_hands() == 1;
    if (hands && no != st.why && no && !st.dead) fprintf(stderr, "[rewind] not in this race: %s (mode %d, type %d)\n", no, f.mode, f.type);
    if (hands) st.why = no;

    if (!no && hands && !st.built) {
        s_began = true;
        st.ring.start(kRoom, kSeconds * 60 / EVERY);
        st.built = look_up();
        st.dead = !st.built;
        if (st.dead) return;
        const uint32_t lo = st.heap.base();
        st.ring.space({lo, lo + 0x20000000u, kImgLo, kImgHi});
    }
    if (!st.built) return;

    // What changed since the last step belongs to other threads. Not after a pause: the pages in front of it may have set something.
    if (st.idle_at && now_us() - st.idle_at < 50000.0) {
        const double t0 = now_us();
        st.foreign += st.ring.idle_end(live, [](const Block& b, uint32_t off, int n) {
            static int said;
            if (!st.test || said++ >= 200) return;
            const size_t i = (size_t)(&b - st.ring.blocks().data());
            fprintf(stderr, "[rewind-test] another thread writes %s +%X%s\n", st.meta[i].path.c_str(), off, n > 1 ? " and more beside it" : "");
        });
        st.idle.add(now_us() - t0);
    }
    st.idle_at = 0;

    if (st.test && !no && hands && st.ring.have() && test_step(clock)) {
        s_again.store(1, std::memory_order_relaxed);     // both times the road takes no rubber, or the second drive has another road
        return;
    }

    const bool was = st.hand.going;
    const Do what = st.hand.step(!no, hands, button(), st.ring.have(), st.ring.steps_back());
    if (st.hand.going && !was) { st.held_from = clock; st.back_n++; s_used.store(1, std::memory_order_relaxed); }
    if (what == DO_BACK || what == DO_STAND) { s_going.exchange(1); s_again.exchange(1); }      // before a lap gets smaller, for who looks from another thread
    switch (what) {
    case DO_TAKE:
        if (st.takes == 30 || (st.takes > 30 && st.takes % 600 == 150)) look_up();   // what the race has made since
        st.takes++;
        keep(clock);
        break;
    case DO_BACK:
        st.ring.back();
        put_back();
        break;
    case DO_STAND:
        put_back();
        break;
    case DO_FORGET:
        st.ring.forget();
        break;
    default: break;
    }
    if (st.hand.going || was) said_back(st.ring.tick());
    st.furthest = std::max(st.furthest, clock);          // (the clock before anything was put back)
    s_again.store((what == DO_BACK || what == DO_STAND ? st.ring.tick() : clock) < st.furthest, std::memory_order_relaxed);
    s_going.store(st.hand.going || st.hand.stand > 0, std::memory_order_relaxed);
    s_here.store(!no && hands, std::memory_order_relaxed);
}

void after(uint32_t R)
{
    if (!st.on || R != st.R) return;
    const Rel* const at = here();
    st.clock_after = rd32(R + at->clock);
    if (!st.built) return;
    const double t0 = now_us();
    st.ring.idle_begin(live);
    st.idle.add(now_us() - t0);
    st.idle_at = now_us();
}

}  // namespace

// wrap:race_step in src/native/ppu_natives.txt: before and after each step of the race, on its own thread.
static bool s_held;                                      // this step is gt5_racesave.cpp's
extern "C" int gt5_pre_race_step(ppu_context* ctx)
{
    const uint32_t R = (uint32_t)ctx->gpr[3];
    s_held = gt5_racesave_before(R) != 0;
    if (!s_held) before(R);
    return 0;
}
extern "C" void gt5_hook_race_step(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)
{
    if (!s_held) after((uint32_t)r3);
    gt5_racesave_after((uint32_t)r3);
}

extern "C" int gt5_rewind_part(const char* name, uint32_t size, void (*save)(void* to), void (*load)(const void* from))
{
    if (s_began || parts().size() >= 32 || !size || size > 256u << 10 || !save || !load) return 0;
    parts().push_back({name, size, save, load, std::vector<uint8_t>((size + 3) & ~3u)});
    return 1;
}
extern "C" int gt5_rewind_part_moves(const char* name, void (*moves)(void* kept, uint32_t (*to)(uint32_t ea)))
{
    for (Part& p : parts()) if (!strcmp(p.name, name)) { p.moves = moves; return 1; }
    return 0;
}
namespace gt5rw {
uint32_t heap_sizes() { return st.heap.sizes; }
std::vector<PartBytes> parts_now()
{
    std::vector<PartBytes> v;
    for (const Part& p : parts()) {
        if (!p.moves) continue;
        v.push_back({p.name, std::vector<uint8_t>(p.now.size())});
        p.save(v.back().bytes.data());
    }
    return v;
}
bool part_back(const PartBytes& b, uint32_t (*to)(uint32_t ea))
{
    for (const Part& p : parts()) {
        if (!p.moves || b.name != p.name || b.bytes.size() != p.now.size()) continue;
        std::vector<uint8_t> v = b.bytes;
        p.moves(v.data(), to);
        p.load(v.data());
        return true;
    }
    return false;
}
}  // namespace gt5rw
extern "C" void gt5_rewind_jump(uint32_t R, int standing)
{
    const Rel* const at = here();
    if (!at) return;
    st.session = s_session.load(std::memory_order_acquire);
    new_race(R);
    st.clock_after = st.on ? 0 : rd32(R + at->clock);
    s_used.store(1, std::memory_order_relaxed);
    s_going.store(standing, std::memory_order_relaxed);
    s_again.store(standing, std::memory_order_relaxed);
}
extern "C" int gt5_rewound_now(void) { return s_used.load(std::memory_order_relaxed); }
extern "C" int gt5_rewind_going(void) { return s_going.load(std::memory_order_relaxed); }
extern "C" int gt5_rewind_again(void) { return s_again.load(std::memory_order_relaxed); }
extern "C" int gt5_rewind_here(void) { return s_here.load(std::memory_order_relaxed); }
extern "C" int gt5_rewind_found(void) { return here() && st.heap.sizes ? 1 : 0; }
extern "C" void gt5_rewind_button(int from, int held)
{
    if (from == 0) s_key.store(held ? 1 : 0, std::memory_order_relaxed);
    else (from == 1 ? s_pad_at : s_wheel_at).store(held ? now_ms() : 0, std::memory_order_relaxed);
}
extern "C" void gt5_rewind_session(int started)
{
    gt5_racesave_session(started);
    s_session.fetch_add(1, std::memory_order_acq_rel);
    s_going.store(0, std::memory_order_relaxed);
    s_here.store(0, std::memory_order_relaxed);
}
