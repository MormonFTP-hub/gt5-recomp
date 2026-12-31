// gt5_jobwait.cpp -- the game's waits for a single SPU job, without a busy thread and with the jobs done sooner.
//
// The game hands single jobs (particles, skid marks, smoke, the cars' joints, replay data, 3D sound) to four job lists, its
// "managers". One function waits for one of them: Europe 1.00 0x00BF3BF8 (r3 = the job's handle) asks in a loop without a
// pause; the 2.xx releases (2.11: 0x00AA85F0, r3 = the manager's queue, r4 = the job's ticket) sleep 100 us between two
// questions, which Windows can't, so sys_timer_usleep keeps the processor busy for them. In Europe 1.00 above 140 frames a
// second the main thread spends more than half of each picture in there, for the particles of the picture before.
//
// Here (src/native/ppu_natives.txt, wrap:job_handle_wait and wrap:job_ticket_wait) the port looks first at the numbers the
// game's function would look at. Not done yet: it looks for 5 us more, then the thread sleeps until the SPUs have written that
// they are through (every SPU write to a watched line reaches spu_coh_wake_watches in spu_coherency.c), and meanwhile the job
// list it waits for goes before the others (cellSpurs_waited_for in libs/spurs/cellSpurs.c). Then the game's function runs as
// ever and decides by itself. What is read here only says when to let it ask: a wrong answer costs time, not correctness.
// The queue's lock, which the game's function takes, is not held while the thread sleeps.
//
// The numbers. A queue: +0x80 its list's object (one word: the header's address h, then the SPURS object and the number of the
// list's workload), +0xDC which list it is on (it counts up; three arrays take turns), +0xE0 the array it began with. A ticket:
// the job's place in its array (step), the queue's count when it was handed in, and "done".
//   done: the ticket says so, or the queue has gone on by more than two lists, or each of the seven halfwords at
//   h + 0x40 + 16 * array + 2 (what is handed out, how far each of six SPUs is) has reached the step.
//
// Nothing is lost between looking and sleeping: this side sets `armed`, then reads the progress; an SPU writes its progress,
// then reads `armed` (a full fence between the two on both sides). A sleep ends after 2 ms at the latest, and after 200 ms the
// game's function waits by itself.
//
// GT5_JOB_WAIT=0 turns it off, =2 checks: after each look the port's answer about the SPUs' progress is compared with the
// game's own function for it. PS3_AB_WHAT=jobwait alternates it in one run (and waitfirst the order of the lists); the log's
// [job-wait] lines then give the length of the waits with and without.
#ifdef _WIN32
#include <windows.h>
#else
#include "win32_compat.h"
#endif
#include <atomic>
#include <chrono>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ppu_context.h"
#include "spu_coherency.h"

extern "C" uint8_t* vm_base;
extern "C" int ps3_ab_on(const char* what);                                            // sys_ppu_thread.c: PS3_AB_PERIOD tests
extern "C" int cellSpurs_waited_for(unsigned ea, unsigned wid, int on, unsigned jobs);  // libs/spurs/cellSpurs.c
extern "C" const char* cellSpurs_list_name(unsigned wid);
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);       // gt5_carstats.cpp

struct gt5_func_entry { uint64_t addr; void (*func)(ppu_context*); const char* name; };   // generated/ppu_recomp_table.cpp
extern "C" const gt5_func_entry function_table[];
extern "C" const uint64_t function_table_count;

namespace {

using Clock = std::chrono::steady_clock;

uint32_t be16(uint32_t a) { return __builtin_bswap16(__atomic_load_n((const uint16_t*)(vm_base + a), __ATOMIC_RELAXED)); }
uint32_t be32(uint32_t a) { return __builtin_bswap32(__atomic_load_n((const uint32_t*)(vm_base + a), __ATOMIC_RELAXED)); }

void breathe()
{
#if defined(__x86_64__) || defined(_M_X64)
    __builtin_ia32_pause();
#elif defined(__aarch64__)
    __asm__ __volatile__("yield");
#endif
}

// ---- what the game's function looks at --------------------------------------------------------------------------------
struct Job { uint32_t queue, ticket, step; bool said; };    // said: it is marked as done (or there is nothing to wait for)

Job by_handle(uint32_t h)      // 1.00
{
    Job j{};
    if (vm_base[h + 0x18] & 0x80u) { j.said = true; return j; }
    j.queue = be32(h + 0x2C);
    if (!j.queue) { j.said = true; return j; }
    j.step = be32(h + 0x10);
    j.ticket = be32(h + 0x14);
    return j;
}
Job by_ticket(uint32_t queue, uint32_t t)      // 2.xx
{
    Job j{};
    if (be32(t + 0x14) & 1u) { j.said = true; return j; }
    j.queue = queue;
    j.step = be32(t + 0x10);
    j.ticket = be32(t + 0x18);
    return j;
}

bool reached(uint32_t at, uint32_t step)
{
    for (uint32_t i = 1; i < 8; i++) if (be16(at + 2 * i) < step) return false;
    return true;
}

enum Answer { kDone, kNotYet, kUnknown };
struct Place { uint32_t at, array; };          // where the progress of its array stands
Answer ask(const Job& j, Place* p)
{
    if (j.said) return kDone;
    const int32_t d = (int32_t)(j.ticket - be32(j.queue + 0xDC));
    if ((uint32_t)(d + 2) > 2u) return kDone;
    const uint32_t h = be32(j.queue + 0x80);
    if (!h || (h & 127u)) return kUnknown;
    p->array = (uint32_t)((d + 3 + (int32_t)be16(j.queue + 0xE0)) % 3);
    p->at = h + 0x40 + 16 * p->array;
    return reached(p->at, j.step) ? kDone : kNotYet;
}

// ---- asleep until the SPUs have written it ----------------------------------------------------------------------------
struct Waiter {
    std::atomic<uint32_t> armed{0};            // where the progress is that somebody waits for; 0: nobody
    std::atomic<uint32_t> step{0};
    std::atomic<int> busy{0};
    HANDLE done = NULL;
};
// One per list header a thread has waited for. They stay for the rest of the run: the lists stay where they are.
struct Line {
    spu_coh_watch watch;
    std::atomic<uint32_t> line{0};
    Waiter waiter[4];                          // the main thread and the race's own can wait for one list at once
};
const int kLines = 8;
Line s_line[kLines];
std::atomic<int> s_lines{0};
std::atomic<int> s_making{0};

// An SPU has written to the line; it holds the line's lock.
void written(void* p)
{
    Line* const l = (Line*)p;
    for (Waiter& w : l->waiter) {
        const uint32_t at = w.armed.load(std::memory_order_seq_cst);
        if (!at || !reached(at, w.step.load(std::memory_order_relaxed))) continue;
        if (w.armed.exchange(0)) SetEvent(w.done);
    }
}

Line* line_of(uint32_t at)
{
    const uint32_t line = at & ~127u;
    const int n = s_lines.load(std::memory_order_acquire);
    for (int i = 0; i < n; i++) if (s_line[i].line.load(std::memory_order_relaxed) == line) return &s_line[i];
    if (n >= kLines || s_making.exchange(1)) return NULL;
    Line* l = NULL;
    if (s_lines.load(std::memory_order_acquire) == n) {
        l = &s_line[n];
        bool all = true;
        for (Waiter& w : l->waiter) { if (!w.done) w.done = CreateEventA(NULL, FALSE, FALSE, NULL); all = all && w.done; }
        if (all) {
            l->line.store(line, std::memory_order_relaxed);
            spu_lockline_lock();
            spu_coh_watch_add(&l->watch, line, written, l);
            spu_lockline_unlock();
            s_lines.store(n + 1, std::memory_order_release);
        } else l = NULL;
    }
    s_making.store(0);
    return l;
}

enum Slept { kNoPlace, kReady, kWoken, kLimit, kLate };
Slept sleep_until(uint32_t at, uint32_t step)
{
    Line* const l = line_of(at);
    if (!l) return kNoPlace;
    Waiter* w = NULL;
    for (Waiter& x : l->waiter) if (!x.busy.exchange(1)) { w = &x; break; }
    if (!w) return kNoPlace;
    w->step.store(step, std::memory_order_relaxed);
    w->armed.store(at, std::memory_order_seq_cst);
    std::atomic_thread_fence(std::memory_order_seq_cst);
    const bool ready = reached(at, step);
    const bool woken = !ready && WaitForSingleObject(w->done, 2) == WAIT_OBJECT_0;
    const bool late = !ready && !woken && reached(at, step) && w->armed.load();
    if (!woken && !w->armed.exchange(0)) WaitForSingleObject(w->done, 1);   // an SPU is just waking this thread: that signal is not for the next wait
    w->busy.store(0);
    return ready ? kReady : woken ? kWoken : late ? kLate : kLimit;
}

// ---- how it went ------------------------------------------------------------------------------------------------------
struct Tally {
    std::atomic<unsigned> n{0}, runs{0};
    std::atomic<uint64_t> ns{0}, worst{0};
};
Tally s_tally[17][3];                          // by list (16: unknown) and by how: as before, asleep, asleep with its list first
std::atomic<unsigned> s_all{0}, s_waited{0}, s_woken{0}, s_limit{0}, s_late{0}, s_noplace{0}, s_long{0}, s_again{0};
std::atomic<unsigned> s_checked{0}, s_wrong{0};
std::atomic<int> s_off{0};

int mode()                                     // GT5_JOB_WAIT: 0 off, 1 on, 2 on and checked
{
    static const int v = [] {
        const char* const e = getenv("GT5_JOB_WAIT");
        const int m = e && *e ? atoi(e) : 1;
        fprintf(stderr, m ? "[job-wait] on%s: a wait for an SPU job sleeps until the job is done, and its list goes first (GT5_JOB_WAIT=0, SPURS_WAIT_FIRST=0: as before)\n"
                          : "[job-wait] off%s (GT5_JOB_WAIT=0)\n", m == 2 ? " and checked" : "");
        return m;
    }();
    return v;
}
bool first_too()                               // the list waited for goes first: what cellSpurs.c does with the same switch
{
    static const bool v = [] { const char* const e = getenv("SPURS_WAIT_FIRST"); return !(e && *e && atoi(e) == 0); }();
    return v && ps3_ab_on("waitfirst") != 0;
}
bool in_turns()                                // PS3_AB_WHAT names one of the two
{
    return ps3_ab_on("jobwait") >= 0 || ps3_ab_on("waitfirst") >= 0;
}

void say()
{
    char b[1200];
    int k = snprintf(b, sizeof b, "[job-wait] %u waits for an SPU job, %u of them not over at once: %u ended by the SPUs, %u by the time limit, %u late, %u without a place, %u over 200 ms, %u where the game asked again",
                     s_all.load(), s_waited.load(), s_woken.load(), s_limit.load(), s_late.load(), s_noplace.load(), s_long.load(), s_again.load());
    if (mode() == 2) k += snprintf(b + k, sizeof b - (size_t)k, "; compared with the game's own look: %u, different %u", s_checked.load(), s_wrong.load());
    static const char* const kHow[3] = {"as before", "asleep", "asleep and first"};
    for (int l = 0; l < 17 && k < (int)sizeof b - 160; l++)
        for (int m = 0; m < 3; m++) {
            const Tally& t = s_tally[l][m];
            const unsigned n = t.n.load();
            if (!n || k >= (int)sizeof b - 160) continue;
            const char* const name = l < 16 ? cellSpurs_list_name((unsigned)l) : "";
            k += snprintf(b + k, sizeof b - (size_t)k, "; %s %s: %u, %.0f us each, longest %.1f ms, %.1f runs asked for", *name ? name : "a list", kHow[m], n,
                          (double)t.ns.load() / 1000.0 / n, (double)t.worst.load() / 1e6, (double)t.runs.load() / n);
        }
    fprintf(stderr, "%s\n", b);
}
void count()
{
    static std::atomic<unsigned> next{2000};
    static std::atomic<int64_t> last{0};
    const unsigned n = s_waited.fetch_add(1, std::memory_order_relaxed) + 1;
    if (in_turns() || mode() == 2) {           // a measurement: every 20 s
        const int64_t now = std::chrono::duration_cast<std::chrono::seconds>(Clock::now().time_since_epoch()).count();
        int64_t was = last.load(std::memory_order_relaxed);
        if (!was) { last.compare_exchange_strong(was, now); return; }
        if (now - was >= 20 && last.compare_exchange_strong(was, now)) say();
        return;
    }
    if (n != next.load(std::memory_order_relaxed)) return;
    next.store(n < 100000000u ? n * 10 : 0, std::memory_order_relaxed);
    say();
}

// The game's own function for "have all SPUs reached this step?": r3 the list's object, r4 the array, r5 the step. It only reads.
struct Own { uint32_t wait, look; };
const Own kOwn[] = {
    {0x00BF3BF8, 0x00CD1BC8},   // Europe and Asia 1.00
    {0x00CDCBB4, 0x00DC6440},   // Asia 2.01
    {0x00AA85F0, 0x00B98828},   // Europe and North America 2.11
    {0x00AAA734, 0x00B9A968},   // Europe and North America 2.17
};
void compare(const ppu_context* ctx, const Job& j, const Place& p)
{
    static void (*const fn)(ppu_context*) = []() -> void (*)(ppu_context*) {
        unsigned at = 0;
        int how = 0;
        if (!gt5_ppu_hook_in_build("job_handle_wait", &at, &how) && !gt5_ppu_hook_in_build("job_ticket_wait", &at, &how)) return NULL;
        for (const Own& o : kOwn)
            for (uint64_t i = 0; o.wait == at && i < function_table_count; i++)
                if (function_table[i].addr == o.look) return function_table[i].func;
        fprintf(stderr, "[job-wait] nothing to compare with in this release (%08X)\n", at);
        return NULL;
    }();
    if (!fn) return;
    const bool before = reached(p.at, j.step);
    ppu_context c = *ctx;
    c.gpr[3] = j.queue + 0x80;
    c.gpr[4] = p.array;
    c.gpr[5] = j.step;
    fn(&c);
    const bool his = (uint8_t)c.gpr[3] != 0;
    if (reached(p.at, j.step) != before) return;            // an SPU wrote in between: no telling which of the two he saw
    s_checked.fetch_add(1, std::memory_order_relaxed);
    if (his == before) return;
    if (s_wrong.fetch_add(1) < 8)
        fprintf(stderr, "[job-wait] different: queue %08X, step %u, progress at %08X; the port says %s\n", j.queue, j.step, p.at, before ? "done" : "not yet");
}

// ---- the wait itself --------------------------------------------------------------------------------------------------
struct Now { bool waiting; int list, how; unsigned runs; Clock::time_point t0, ready; };
thread_local Now t_now;

template <class Look> int before_the_game_asks(const ppu_context* ctx, Look look)
{
    t_now.waiting = false;
    const int m = mode();
    if (!m || s_off.load(std::memory_order_relaxed)) return 0;
    s_all.fetch_add(1, std::memory_order_relaxed);
    Place p{};
    Job j = look();
    Answer a = ask(j, &p);
    if (m == 2 && !j.said && p.at) compare(ctx, j, p);
    if (a != kNotYet) return 0;
    const bool asleep = ps3_ab_on("jobwait") != 0;
    const uint32_t spurs = be32(j.queue + 0x84), wid = be32(j.queue + 0x88);
    t_now.waiting = true;
    t_now.list = wid < 16 ? (int)wid : 16;
    t_now.how = !asleep ? 0 : first_too() ? 2 : 1;
    t_now.runs = 0;
    t_now.t0 = t_now.ready = Clock::now();
    if (!asleep) return 0;
    Clock::time_point t = t_now.t0;
    while (a == kNotYet && t - t_now.t0 < std::chrono::microseconds(5)) {
        for (int i = 0; i < 8; i++) breathe();
        a = ask(j = look(), &p);
        t = Clock::now();
    }
    while (a == kNotYet) {
        const uint32_t out = be16(p.at + 2);
        const int runs = cellSpurs_waited_for(spurs, wid, 1, j.step > out ? j.step - out : 0);
        const Slept s = sleep_until(p.at, j.step);
        if (runs >= 0) { cellSpurs_waited_for(spurs, wid, 0, 0); t_now.runs += (unsigned)runs; }
        if (s == kNoPlace) { s_noplace.fetch_add(1, std::memory_order_relaxed); break; }
        if (s == kWoken || s == kReady) s_woken.fetch_add(1, std::memory_order_relaxed);
        else if (s == kLimit) s_limit.fetch_add(1, std::memory_order_relaxed);
        else {                                 // no write of the SPUs' had said so. That should never happen; again and again: as before
            const unsigned l = s_late.fetch_add(1) + 1;
            if (l >= 16 && l > s_woken.load() / 8 && !s_off.exchange(1))
                fprintf(stderr, "[job-wait] off again: %u waits outlasted the SPUs (%u were ended by them)\n", l, s_woken.load());
        }
        a = ask(j = look(), &p);
        if (m == 2 && !j.said && p.at) compare(ctx, j, p);
        if (a == kNotYet && Clock::now() - t_now.t0 > std::chrono::milliseconds(200)) { s_long.fetch_add(1, std::memory_order_relaxed); break; }
    }
    t_now.ready = Clock::now();
    if (a != kDone) t_now.ready = Clock::time_point();
    return 0;
}

void after_the_game_asked()
{
    if (!t_now.waiting) return;
    t_now.waiting = false;
    const Clock::time_point t = Clock::now();
    const uint64_t ns = (uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(t - t_now.t0).count();
    if (t_now.how && t_now.ready != Clock::time_point() && t - t_now.ready > std::chrono::microseconds(60)) s_again.fetch_add(1, std::memory_order_relaxed);
    Tally& y = s_tally[t_now.list][t_now.how];
    y.n.fetch_add(1, std::memory_order_relaxed);
    y.ns.fetch_add(ns, std::memory_order_relaxed);
    y.runs.fetch_add(t_now.runs, std::memory_order_relaxed);
    uint64_t w = y.worst.load(std::memory_order_relaxed);
    while (ns > w && !y.worst.compare_exchange_weak(w, ns)) {}
    count();
}

}  // namespace

extern "C" int gt5_pre_job_handle_wait(ppu_context* ctx)
{
    const uint32_t h = (uint32_t)ctx->gpr[3];
    return before_the_game_asks(ctx, [h] { return by_handle(h); });
}
extern "C" void gt5_hook_job_handle_wait(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) { after_the_game_asked(); }

extern "C" int gt5_pre_job_ticket_wait(ppu_context* ctx)
{
    const uint32_t q = (uint32_t)ctx->gpr[3], t = (uint32_t)ctx->gpr[4];
    return before_the_game_asks(ctx, [q, t] { return by_ticket(q, t); });
}
extern "C" void gt5_hook_job_ticket_wait(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) { after_the_game_asked(); }
