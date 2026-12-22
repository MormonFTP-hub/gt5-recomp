// gt5_busy.cpp -- what the game's busiest thread does while it is at its limit, in two log lines.
//
//   [busy] ppu gFKsE: 99 % of a core, 31 fps; 402 looks in 1.6 s, in %. In: 00C69A34 4.2 | 00CF9050 3.1 | exe+1A2B30 2.0 |
//          ntdll 9.5 ...
//   [busy] called from: 008D0640 99.1 | 0095B2C4 41.0 | ...  outside the game's code: 00ABA098 6.2 | ...
//
// [threads] says that a thread is the limit, not why. Eight digits are the game's own code: in the first line the
// function the thread was in, in the second the places it was called from (return addresses, found through the frames the
// game keeps in its own memory). "exe+" is the runtime's code, a name without digits a system library; "outside" lists
// where the game's code called those from.
//
// A look stops the thread for some millionths of a second. Only while a "ppu" thread uses 85 % of a core, or half of one
// while the whole processor is three quarters busy, twice in a row; not in the first minute, 40 s apart, 12 times a run.
// PS3_BUSY=0 turns it off, PS3_BUSY=<n> sets how many times a run.

#if defined(_WIN32) || (defined(__linux__) && !defined(__ANDROID__))

#ifdef _WIN32
#include <windows.h>
#else
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include <signal.h>
#include <sys/syscall.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gt5_busy.h"
#include "sys_ppu_thread.h"

extern "C" uint8_t* vm_base;
extern "C" uint32_t ppu_prof_resolve_host(void* host);        // ppu_loader.cpp: the last converted function at or before it
extern "C" uint32_t cellGcm_flip_present_count(void);

namespace {

// ---- counting -------------------------------------------------------------------------------------------------------
struct Count {
    uint64_t key;
    unsigned n;
};
const int kSlots = 2048;   // a second and a half in a race: some 300 functions and 500 return addresses

struct Table {
    Count c[kSlots];
    void clear() { memset(c, 0, sizeof c); }
    void add(uint64_t key)
    {
        if (!key) return;
        uint32_t i = (uint32_t)((key ^ (key >> 17)) * 2654435761u) % kSlots;
        for (int k = 0; k < kSlots; k++, i = (i + 1) % kSlots) {
            if (c[i].key == key) { c[i].n++; return; }
            if (!c[i].key) { c[i].key = key; c[i].n = 1; return; }
        }
    }
    bool take_top(Count* out)   // the biggest, taken out
    {
        int b = -1;
        for (int i = 0; i < kSlots; i++)
            if (c[i].n && (b < 0 || c[i].n > c[b].n)) b = i;
        if (b < 0) return false;
        *out = c[b];
        c[b].n = 0;
        return true;
    }
};
Table s_in, s_from, s_out;

// ---- where an address of the program lies ----------------------------------------------------------------------------
const uint64_t kGame = 1ull << 62, kExe = 1ull << 61, kWait = 1ull << 60;   // what a key of s_in is; without: a module

#ifdef _WIN32
uintptr_t function_start(uintptr_t pc)
{
    DWORD64 base = 0;
    PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(pc, &base, NULL);
    for (int i = 0; f && i < 8; i++) {   // a part of a function that lies elsewhere names the rest of it
        const uint8_t* u = (const uint8_t*)base + f->UnwindData;
        if (!((u[0] >> 3) & 4 /* UNW_FLAG_CHAININFO */)) break;
        f = (PRUNTIME_FUNCTION)(u + 4 + 2 * ((u[2] + 1) & ~1));
    }
    if (f) return (uintptr_t)base + f->BeginAddress;
    // A function that calls nothing and keeps nothing on the stack has no entry: the converted function before it, when
    // no function with an entry lies in between.
    const uint32_t g = ppu_prof_resolve_host((void*)pc);
    if (!g) return 0;
    uintptr_t lo = pc > 0x20000 ? pc - 0x20000 : 1, hi = pc;   // g's code starts in (lo, hi], or further down
    if (ppu_prof_resolve_host((void*)lo) == g) return 0;
    while (hi - lo > 1) {
        const uintptr_t mid = lo + (hi - lo) / 2;
        if (ppu_prof_resolve_host((void*)mid) == g) hi = mid; else lo = mid;
    }
    for (uintptr_t a = hi & ~(uintptr_t)15; a < pc; a += 16)
        if (RtlLookupFunctionEntry(a, &base, NULL)) return 0;
    return hi;
}
uintptr_t module_of(uintptr_t pc)
{
    HMODULE m = NULL;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)pc, &m);
    return (uintptr_t)m;
}
uintptr_t own_module() { return (uintptr_t)GetModuleHandleA(NULL); }
void module_name(uintptr_t m, char* out, size_t n)
{
    char p[MAX_PATH] = "?";
    GetModuleFileNameA((HMODULE)m, p, sizeof p);
    const char* b = strrchr(p, '\\');
    snprintf(out, n, "%s", b ? b + 1 : p);
    if (char* dot = strrchr(out, '.')) *dot = 0;
}
#else
struct eh_bases { void *tbase, *dbase, *func; };
extern "C" const void* _Unwind_Find_FDE(void* pc, struct eh_bases* b) __attribute__((weak));   // libgcc
uintptr_t function_start(uintptr_t pc)
{
    eh_bases b = {NULL, NULL, NULL};
    if (!_Unwind_Find_FDE || !_Unwind_Find_FDE((void*)pc, &b)) return 0;
    return (uintptr_t)b.func;
}
uintptr_t module_of(uintptr_t pc)
{
    Dl_info i;
    return dladdr((void*)pc, &i) ? (uintptr_t)i.dli_fbase : 0;
}
uintptr_t own_module()
{
    static const uintptr_t m = module_of((uintptr_t)(void*)&own_module);
    return m;
}
void module_name(uintptr_t m, char* out, size_t n)
{
    Dl_info i;
    const char* p = m && dladdr((void*)m, &i) && i.dli_fname ? i.dli_fname : "?";
    const char* b = strrchr(p, '/');
    snprintf(out, n, "%s", b ? b + 1 : p);
    if (char* dot = strstr(out, ".so")) *dot = 0;
}
#endif

uint64_t key_of(uintptr_t pc)
{
    const uintptr_t m = module_of(pc);
    if (m != own_module()) return m ? (uint64_t)m : 1;
    const uintptr_t f = function_start(pc);
    if (!f) return kExe | (pc - m);
    // Exactly a converted function's start: the answer changes from the byte before it to it.
    const uint32_t g = ppu_prof_resolve_host((void*)f);
    if (g && g != ppu_prof_resolve_host((void*)(f - 1))) return kGame | g;
    return kExe | (f - m);
}

void name_of(uint64_t key, char* out, size_t n)
{
    if (key == kWait) snprintf(out, n, "asleep");
    else if (key & kGame) snprintf(out, n, "%08X", (uint32_t)key);
    else if (key & kExe) snprintf(out, n, "exe+%llX", (unsigned long long)(key & ~kExe));
    else module_name((uintptr_t)key, out, n);
}

// ---- one look -------------------------------------------------------------------------------------------------------
#ifdef _WIN32
uintptr_t pc_now(HANDLE h, bool* asleep)
{
    *asleep = false;
    if (SuspendThread(h) == (DWORD)-1) return 0;
    CONTEXT c;
    c.ContextFlags = CONTEXT_CONTROL;
    const BOOL ok = GetThreadContext(h, &c);
    ResumeThread(h);
    return ok ? (uintptr_t)c.Rip : 0;
}
double now_s()
{
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart / (double)f.QuadPart;
}
void nap() { Sleep(3); }
#else
int s_sig;
volatile uintptr_t s_pc;
void on_look(int, siginfo_t*, void* uc)
{
    __atomic_store_n(&s_pc, (uintptr_t)((ucontext_t*)uc)->uc_mcontext.gregs[REG_RIP], __ATOMIC_RELEASE);
}
double now_s()
{
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}
void nap() { usleep(3500); }
// A thread that sleeps is left alone: the signal would end its wait early.
uintptr_t pc_now(int tid, bool* asleep)
{
    char p[64], b[256];
    *asleep = false;
    snprintf(p, sizeof p, "/proc/self/task/%d/stat", tid);
    FILE* f = fopen(p, "r");
    if (!f) return 0;
    const size_t n = fread(b, 1, sizeof b - 1, f);
    fclose(f);
    b[n] = 0;
    const char* z = strrchr(b, ')');
    if (!z || z[1] != ' ') return 0;
    if (z[2] != 'R') { *asleep = true; return 0; }
    __atomic_store_n(&s_pc, (uintptr_t)0, __ATOMIC_RELEASE);
    if (syscall(SYS_tgkill, (long)getpid(), (long)tid, (long)s_sig) != 0) return 0;
    for (int i = 0; i < 100; i++) {
        if (const uintptr_t pc = __atomic_load_n(&s_pc, __ATOMIC_ACQUIRE)) return pc;
        usleep(50);
    }
    return 0;
}
#endif

uint64_t guest64(uint32_t a)
{
    uint64_t v;
    memcpy(&v, vm_base + a, 8);
    return __builtin_bswap64(v);
}

// The places the thread's calls return to, through the frames on the game's own stack: a frame's first word is the frame
// before it, whose third word keeps the return address. Each place counts once a look.
void add_callers(const ppu_thread_info* t)
{
    uint32_t seen[48], sp = (uint32_t)t->ctx.gpr[1];
    int n = 0;
    const uint32_t end = sp + (2u << 20);   // no frame lies further up than that
    if (end < sp) return;
    for (int d = 0; d < 48; d++) {
        if (sp < 0x10000u || (sp & 15u)) break;
        const uint64_t up = guest64(sp);
        if (up <= sp || up >= end || (up & 15u)) break;
        const uint32_t lr = (uint32_t)guest64((uint32_t)up + 16u);
        sp = (uint32_t)up;
        if (lr < 0x10000u || lr >= 0x10000000u || (lr & 3u)) continue;
        int i = 0;
        while (i < n && seen[i] != lr) i++;
        if (i < n) continue;
        seen[n++] = lr;
        s_from.add(kGame | lr);
    }
}

const ppu_thread_info* find_thread(const char* name)   // "ppu <guest name>"; the system may have cut it
{
    const char* g = name + 4;
    if (strcmp(g, "main") == 0) return &g_ppu_threads[0];
    const size_t n = strlen(g);
    for (int i = 0; i < PPU_THREAD_MAX; i++)
        if (g_ppu_threads[i].state != PPU_THREAD_STATE_FREE && n && strncmp(g_ppu_threads[i].name, g, n) == 0) return &g_ppu_threads[i];
    return NULL;
}

void put(char* line, size_t size, const char* head, Table& t, unsigned looks, int most, double least)
{
    size_t len = strlen(line);
    Count c;
    for (int i = 0; i < most && t.take_top(&c) && len + 60 < size; i++) {
        const double v = 100.0 * c.n / looks;
        if (v < least) break;
        char name[64];
        name_of(c.key, name, sizeof name);
        len += (size_t)snprintf(line + len, size - len, "%s %s %.1f", i ? " |" : head, name, v);
    }
}

void look(const char* name, unsigned long tid, double used)
{
    const ppu_thread_info* const t = find_thread(name);
#ifdef _WIN32
    HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, (DWORD)tid);
    if (!h) return;
#else
    if (!s_sig) {
        struct sigaction a;
        memset(&a, 0, sizeof a);
        a.sa_sigaction = on_look;
        a.sa_flags = SA_SIGINFO | SA_RESTART;
        s_sig = SIGRTMIN + 9;
        if (sigaction(s_sig, &a, NULL) != 0) { s_sig = -1; return; }
    }
    if (s_sig < 0) return;
    const int h = (int)tid;
#endif
    s_in.clear(); s_from.clear(); s_out.clear();
    unsigned looks = 0;
    const uint32_t f0 = cellGcm_flip_present_count();
    const double t0 = now_s();
    double t1 = t0;
    for (; t1 - t0 < 1.6 && looks < 600; t1 = now_s()) {
        bool asleep;
        const uintptr_t pc = pc_now(h, &asleep);
        if (pc || asleep) {
            const uint64_t k = asleep ? kWait : key_of(pc);
            looks++;
            s_in.add(k);
            if (t) {
                if (!(k & kGame)) s_out.add(kGame | (uint32_t)t->ctx.lr);
                add_callers(t);
            }
        }
        nap();
    }
#ifdef _WIN32
    CloseHandle(h);
#endif
    if (looks < 50) return;
    char line[1600];
    snprintf(line, sizeof line, "[busy] %s: %.0f %% of a core, %.0f fps; %u looks in %.1f s, in %%. In:", name, used,
             (double)(cellGcm_flip_present_count() - f0) / (t1 - t0), looks, t1 - t0);
    put(line, sizeof line, "", s_in, looks, 28, 0.7);
    fprintf(stderr, "%s\n", line);
    snprintf(line, sizeof line, "[busy] called from:");
    put(line, 1100, "", s_from, looks, 48, 3.0);
    put(line, sizeof line, "  outside the game's code:", s_out, looks, 10, 1.0);
    fprintf(stderr, "%s\n", line);
}

}  // namespace

void gt5_busy_period(const char* name, unsigned long tid, double used, double whole, unsigned long cores, double up_s)
{
    static int left = -1, row = 0;
    static double next = 60.0;
    if (left < 0) {
        const char* e = getenv("PS3_BUSY");
        left = e && *e ? atoi(e) : 12;
        if (left < 0) left = 0;
    }
    if (!left || !vm_base || strncmp(name, "ppu ", 4) != 0) return;
    if (!(used >= 85.0 || (used >= 50.0 && whole >= 75.0 * (double)cores))) { row = 0; return; }
    if (++row < 2 || up_s < next) return;
    next = up_s + 40.0;
    left--;
    look(name, tid, used);
}

#else
#include "gt5_busy.h"
void gt5_busy_period(const char*, unsigned long, double, double, unsigned long, double) {}
#endif
