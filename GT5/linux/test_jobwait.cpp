// The game's waits for a single SPU job (src/gt5_jobwait.cpp) without the game. First the port's answer to "is this job done?"
// beside the game's own rule for it, on random numbers. Then a few hundred pictures: six SPUs take jobs from a list and write
// how far they are, as the job manager does (under the line's lock, then spu_coh_notify_write), while two threads wait for
// jobs of it, as the game's main thread and the race's own do. Checked: no wait ends before its job is done, no wake is lost,
// every request for the list is taken back, and how long a thread was still asleep afterwards. The real spu_coherency.c.
//   test_jobwait [pictures] [work of a job in us] [2 = the waits of the 2.xx releases, 1 = those of 1.00] [broken]
//   GT5_JOB_WAIT=0: how it was before. "broken" with GT5_JOB_WAIT=2: the game's look gives wrong answers, the check has to see it.
// Built and run by check_build.sh; on Windows with clang-cl, synchronization.lib and winmm.lib.
#include <algorithm>
#include <random>
#include <thread>
#include <vector>
#ifndef _WIN32
#include <time.h>
#include <unistd.h>
#endif
#include "../src/gt5_jobwait.cpp"

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #c); fflush(stderr); _Exit(1); } } while (0)

extern "C" {
uint8_t* vm_base;
void spu_ch_wake(spu_context*) {}
void ppu_resv_break_line(uint32_t) {}
int ps3_ab_on(const char*) { return -1; }
unsigned long long ps3_qpc_us(void) { return 0; }
}
#ifndef TEST_KIND
#define TEST_KIND 2
#endif
static const uint32_t kSpurs = 0x40000, kWid = 5, kQueue = 0x10000, kHead = 0x20000, kTickets = 0x30000;
static std::atomic<int> s_for{0};
static std::atomic<unsigned> s_asked{0};
extern "C" int cellSpurs_waited_for(unsigned ea, unsigned wid, int on, unsigned jobs)
{
    CHECK(ea == kSpurs && wid == kWid && jobs < 200 && (on || !jobs));
    const int n = on ? ++s_for : --s_for;
    CHECK(n >= 0 && n <= 2);
    s_asked += jobs != 0;
    return (int)(std::min)(jobs, 5u);
}
extern "C" const char* cellSpurs_list_name(unsigned) { return "ElemSetRender"; }

static void put16(uint32_t a, uint32_t v) { __atomic_store_n((uint16_t*)(vm_base + a), __builtin_bswap16((uint16_t)v), __ATOMIC_RELAXED); }
static void put32(uint32_t a, uint32_t v) { __atomic_store_n((uint32_t*)(vm_base + a), __builtin_bswap32(v), __ATOMIC_RELAXED); }

static int s_kind = 2;          // 1: Europe 1.00, 2: 2.xx
static bool s_broken;
static uint32_t s_wait_at = 0x00AA85F0;
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how)
{
    if (strcmp(name, s_kind == 1 ? "job_handle_wait" : "job_ticket_wait")) return 0;
    *addr = s_wait_at; *how = 1;
    return 1;
}

#ifdef TEST_LIFTED
#include TEST_LIFTED            // the game's own functions, translated: only on a PC that has them
#else
// The game's rule, written down once more from its code: the smallest of the seven against the step.
static void look_as(ppu_context* c, bool broken)
{
    const uint32_t at = be32((uint32_t)c->gpr[3]) + 0x40 + 16 * (uint32_t)c->gpr[4];
    uint32_t v = be16(at + 2);
    for (uint32_t i = 2; i < 8; i++) { const uint32_t x = be16(at + 2 * i); if (broken ? x > v : x < v) v = x; }
    c->gpr[3] = v >= (uint32_t)c->gpr[5];
}
static void look(ppu_context* c) { look_as(c, s_broken); }
extern "C" const gt5_func_entry function_table[] = {{0x00CD1BC8, look, "look"}, {0x00B98828, look, "look"}};
extern "C" const uint64_t function_table_count = 2;
static bool game_asks(ppu_context* c)      // is it done? and marked so if it is
{
    const uint32_t t = s_kind == 1 ? (uint32_t)c->gpr[3] : (uint32_t)c->gpr[4], q = s_kind == 1 ? be32(t + 0x2C) : (uint32_t)c->gpr[3];
    const auto mark = [t] { if (s_kind == 1) vm_base[t + 0x18] |= 0x80; else vm_base[t + 0x17] |= 1; };
    if (s_kind == 1 ? (vm_base[t + 0x18] & 0x80) != 0 || !q : (vm_base[t + 0x17] & 1) != 0) return true;
    const int32_t d = (int32_t)(be32(t + (s_kind == 1 ? 0x14 : 0x18)) - be32(q + 0xDC));
    if (d < -2 || d > 0) { mark(); return true; }
    ppu_context x = *c;
    x.gpr[3] = q + 0x80; x.gpr[4] = (uint32_t)((d + 3 + (int)be16(q + 0xE0)) % 3); x.gpr[5] = be32(t + 0x10);
    look_as(&x, false);
    if ((uint8_t)x.gpr[3]) mark();
    return (uint8_t)x.gpr[3] != 0;
}
static void game_waits(ppu_context* c)
{
    while (!game_asks(c)) {
        if (s_kind == 1) { breathe(); continue; }
        const auto t = Clock::now() + std::chrono::microseconds(100);      // what sys_timer_usleep(100) is on Windows
        while (Clock::now() < t) breathe();
    }
}
#endif

static double cpu_us()   // of this thread
{
#ifdef _WIN32
    FILETIME a, b, k, u;
    GetThreadTimes(GetCurrentThread(), &a, &b, &k, &u);
    return ((double)k.dwLowDateTime + (double)u.dwLowDateTime + 4294967296.0 * ((double)k.dwHighDateTime + (double)u.dwHighDateTime)) / 10.0;
#else
    timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
#endif
}
static int64_t now_ns() { return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count(); }

static void ticket(uint32_t t, uint32_t step, uint32_t gen)
{
    memset(vm_base + t, 0, 0x40);
    put32(t + 0x10, step);
    put32(t + (s_kind == 1 ? 0x14 : 0x18), gen);
    if (s_kind == 1) put32(t + 0x2C, kQueue);
}
static void wait_for(ppu_context* c, uint32_t t)     // as src/native/ppu_natives.txt has it built
{
    c->gpr[3] = s_kind == 1 ? t : kQueue; c->gpr[4] = t;
    CHECK((s_kind == 1 ? gt5_pre_job_handle_wait(c) : gt5_pre_job_ticket_wait(c)) == 0);
    CHECK(c->gpr[3] == (s_kind == 1 ? t : kQueue) && c->gpr[4] == t);
    game_waits(c);
    if (s_kind == 1) gt5_hook_job_handle_wait(c, t, t, 0, 0); else gt5_hook_job_ticket_wait(c, kQueue, t, 0, 0);
}

int main(int argc, char** argv)
{
    const int pictures = argc > 1 ? atoi(argv[1]) : 600;
    const double work = argc > 2 ? atof(argv[2]) : 60.0;
    s_kind = argc > 3 ? atoi(argv[3]) : TEST_KIND;
    s_wait_at = s_kind == 1 ? 0x00BF3BF8 : 0x00AA85F0;
#ifdef TEST_LIFTED
    s_wait_at = REAL_WAIT;
#endif
    s_broken = argc > 4;
#ifdef _WIN32
    timeBeginPeriod(1);
#endif
    vm_base = (uint8_t*)calloc(1, 1u << 20);
    static ppu_context ctx;
    ctx.gpr[1] = 0xF0000;
    put32(kQueue + 0x80, kHead); put32(kQueue + 0x84, kSpurs); put32(kQueue + 0x88, kWid);

    // The two answers on random numbers, near the edges.
    std::mt19937 rnd(20261230);
    unsigned yes = 0;
    const int tries = 400000;
    for (int i = 0; i < tries; i++) {
        const uint32_t gen = rnd() % 3 ? rnd() % 9 : 0xFFFFFFF8u + rnd() % 16, base = rnd() % 3;
        const uint32_t step = rnd() % 8 ? 1 + rnd() % 40 : rnd() % 70000;
        put32(kQueue + 0xDC, gen);
        put16(kQueue + 0xE0, base);
        put16(kQueue + 0xE2, 0);
        for (uint32_t k = 0; k < 24; k++) put16(kHead + 0x40 + 2 * k, rnd() % 6 == 0 ? 0xFFFF : rnd() % 12 == 0 ? rnd() : step + rnd() % 4 - (rnd() % 3 == 0));
        ticket(kTickets, step, rnd() % 4 ? gen - rnd() % 3 : gen + rnd() % 7 - 4);
        if (rnd() % 16 == 0) vm_base[kTickets + (s_kind == 1 ? 0x18 : 0x17)] = s_kind == 1 ? 0x80 : 1;
        if (s_kind == 1 && rnd() % 32 == 0) put32(kTickets + 0x2C, 0);
        ctx.gpr[3] = s_kind == 1 ? kTickets : kQueue; ctx.gpr[4] = kTickets;
        Place p{};
        const Answer a = ask(s_kind == 1 ? by_handle(kTickets) : by_ticket(kQueue, kTickets), &p);
        CHECK(a != kUnknown);
        CHECK((a == kDone) == game_asks(&ctx));
        yes += a == kDone;
    }
    CHECK(yes > tries / 5 && yes < tries * 4 / 5);

    // The pictures. Jobs are taken in order; an SPU's place is the job it is at, and past everything when it leaves.
    enum { JOBS = 36, SPUS = 6 };
    put32(kQueue + 0xDC, 0); put16(kQueue + 0xE0, 0);
    for (uint32_t k = 0; k < 24; k++) put16(kHead + 0x40 + 2 * k, 0xFFFF);
    std::atomic<int> picture{-1}, left{0};
    std::atomic<bool> stop{false};
    static std::atomic<int64_t> done_ns[JOBS];
    static std::atomic<int64_t> all_ns[JOBS];           // when the last SPU was past that job
    const auto write = [&](uint32_t at, uint32_t taken, uint32_t i, uint32_t me) {      // under the line's lock; first noted: which jobs are over with it
        uint32_t least = (std::min)(taken, me);
        for (uint32_t k = 2; k < 8; k++) if (k != i) least = (std::min)(least, be16(at + 2 * k));
        for (uint32_t j = 0; j < JOBS && j < least; j++) if (!all_ns[j].load()) all_ns[j].store(now_ns());
        put16(at + 2, taken);
        put16(at + 2 * i, me);
    };
    std::vector<std::thread> spu;
    for (int s = 0; s < SPUS; s++)
        spu.emplace_back([&, s] {
            std::mt19937 r(99u + (unsigned)s);
            for (int f = 0;; f++) {
                while (picture.load(std::memory_order_acquire) < f) { if (stop) return; std::this_thread::yield(); }
                const uint32_t at = kHead + 0x40 + 16 * ((uint32_t)f % 3);
                for (int mine = -1;;) {
                    spu_lockline_lock_line(at);
                    const uint32_t next = be16(at + 2);
                    if (mine >= 0) done_ns[mine].store(now_ns());
                    mine = next < JOBS ? (int)next : -1;
                    write(at, mine >= 0 ? next + 1 : next, 2 + (uint32_t)s, mine >= 0 ? next : 0xFFFFu);
                    spu_coh_notify_write(at);
                    spu_lockline_unlock_line(at);
                    if (mine < 0) break;
                    const int64_t t = now_ns() + (int64_t)(work * 1000.0 * (0.4 + 1.2 * (double)(r() & 1023) / 1024.0));
                    while (now_ns() < t) breathe();
                }
                left.fetch_sub(1, std::memory_order_release);
            }
        });
    std::vector<double> late[2];
    double waited[2] = {0, 0}, cpu = 0;
    int early = 0;
    std::atomic<int> second{-1}, second_done{-1};
    std::atomic<int> bad{0};
    const auto waits = [&](ppu_context* c, int who, int f) {      // for some of the picture's jobs, first the ones handed in first
        for (int j : who ? std::vector<int>{4, 17} : std::vector<int>{0, 5, 11, 29, 35}) {
            const uint32_t t = kTickets + 0x40u * (uint32_t)(j + 100 * who);
            const int64_t t0 = now_ns();
            const double c0 = cpu_us();
            wait_for(c, t);
            const int64_t t1 = now_ns(), over = all_ns[j].load();
            if (!who) cpu += cpu_us() - c0;
            waited[who] += (double)(t1 - t0) / 1000.0;
            if (!over || !done_ns[j].load() || be32(kQueue + 0xDC) != (uint32_t)f) bad++;
            if (over > t0) late[who].push_back((double)(t1 - over) / 1000.0);
        }
    };
    std::thread race([&] {
        static ppu_context c;
        c.gpr[1] = 0xE0000;
        for (int f = 0;; f++) {
            while (second.load(std::memory_order_acquire) < f) { if (stop) return; std::this_thread::yield(); }
            waits(&c, 1, f);
            second_done.store(f, std::memory_order_release);
        }
    });
    for (int f = 0; f < pictures; f++) {
        const uint32_t a = (uint32_t)f % 3, at = kHead + 0x40 + 16 * a;
        for (int j = 0; j < JOBS; j++) { done_ns[j] = 0; all_ns[j] = 0; }
        spu_lockline_lock_line(at);
        put16(at, 0); put16(at + 2, 0);
        for (uint32_t s = 0; s < SPUS; s++) put16(at + 4 + 2 * s, 0);        // each has yet to say where it is
        spu_lockline_unlock_line(at);
        put32(kQueue + 0xDC, (uint32_t)f);
        for (int j = 0; j < JOBS; j++) for (int w = 0; w < 2; w++) ticket(kTickets + 0x40u * (uint32_t)(j + 100 * w), (uint32_t)j + 1, (uint32_t)f);
        // the array of this picture is (d + 3 + base) % 3 with d = 0
        put16(kQueue + 0xE0, a);
        left = SPUS;
        picture.store(f, std::memory_order_release);
        second.store(f, std::memory_order_release);
        waits(&ctx, 0, f);
        while (left.load(std::memory_order_acquire) > 0 || second_done.load(std::memory_order_acquire) < f) std::this_thread::yield();
        CHECK(s_for.load() == 0);
    }
    stop = true;
    for (auto& t : spu) t.join();
    race.join();
    early = bad.load();
    // A machine with fewer cores than threads keeps everybody waiting now and then: some late ones are allowed.
    std::vector<double> l = late[0];
    l.insert(l.end(), late[1].begin(), late[1].end());
    std::sort(l.begin(), l.end());
    const long over = std::count_if(l.begin(), l.end(), [](double x) { return x > 1500.0; });
    const bool seen = mode() == 2 && s_checked.load() > 1000 && (s_wrong.load() > 0) == s_broken;
    const bool ok = !early && !l.empty() && over <= (long)l.size() / 10 + 1 && (mode() != 2 || seen) && s_late.load() < 16 && (s_kind == 2 || s_kind == 1);
    say();
    printf("test_jobwait (%s): %s; the same answer %d times out of %d (%u done); %zu waits, awake after the last SPU: half of them within %.1f us, 95 %% within %.1f, %.0f at most, %ld over 1.5 ms, %d too early; "
           "the main thread waited %.0f us a picture and used %.0f %% of a core for it, the other %.0f us%s\n", s_kind == 1 ? "1.00" : "2.xx", ok ? "ok" : "FAILED", tries, tries, yes, l.size(),
           l.empty() ? 0.0 : l[l.size() / 2], l.empty() ? 0.0 : l[l.size() * 95 / 100], l.empty() ? 0.0 : l.back(), over, early, waited[0] / pictures, 100.0 * cpu / waited[0], waited[1] / pictures,
           mode() == 2 ? s_wrong.load() ? "; the check saw wrong answers" : "; the check saw none that differ" : "");
    return ok ? 0 : 1;
}
