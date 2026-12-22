// The [busy] lines (src/gt5_busy.cpp), on their own: a thread that never leaves one "converted" function, called through
// two frames on a made-up game stack, has to be found there. Linux: check_build.sh. Windows:
//   clang++ -std=c++20 -O2 -I <runtime>/include -I <runtime>/runtime/ppu -I <runtime>/runtime/syscalls test_busy.cpp ../src/gt5_busy.cpp
#include <atomic>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <thread>
#ifdef _WIN32
#include <io.h>
#define dup _dup
#define dup2 _dup2
#define fileno _fileno
#else
#include <unistd.h>
#endif

#include "../src/gt5_busy.h"
#include "sys_ppu_thread.h"
#include "ps3emu/thread_name.h"

extern "C" { uint8_t* vm_base; }
ppu_thread_info g_ppu_threads[PPU_THREAD_MAX];
static std::atomic<bool> s_stop{false};
static std::atomic<unsigned long> s_tid{0};
static volatile unsigned s_x;

__attribute__((noinline)) static void before(void) { s_x = s_x * 3 + 1; }
__attribute__((noinline)) static void spin(void) { while (!s_stop) for (int i = 0; i < 1000; i++) s_x = s_x + 1; }
__attribute__((noinline)) static void after(void) { s_x = s_x * 5 + 2; }

extern "C" uint32_t ppu_prof_resolve_host(void* p)   // as ppu_loader.cpp's: the last function at or before it
{
    struct { void* host; uint32_t guest; } const f[] = {{(void*)before, 0x00100000u}, {(void*)spin, 0x00123450u}, {(void*)after, 0x00200000u}};
    void* best = NULL;
    uint32_t g = 0;
    for (auto& x : f) if (x.host <= p && x.host >= best) { best = x.host; g = x.guest; }
    return g;
}
static uint32_t s_flips;
extern "C" uint32_t cellGcm_flip_present_count(void) { return s_flips += 48; }

static void put64(uint32_t a, uint64_t v) { v = __builtin_bswap64(v); memcpy(vm_base + a, &v, 8); }

int main()
{
    before(); after();
    vm_base = (uint8_t*)calloc(1, 4u << 20);
    g_ppu_threads[3].state = PPU_THREAD_STATE_FREE + 1;
    strcpy(g_ppu_threads[3].name, "gTest");
    g_ppu_threads[3].ctx.gpr[1] = 0x20000;
    put64(0x20000, 0x20070); put64(0x20080, 0x00400010);
    put64(0x20070, 0x20100); put64(0x20110, 0x00400020);
    put64(0x20100, 0);
    std::thread t([] {
        ps3_thread_name("ppu %s", "gTest");
#ifdef _WIN32
        s_tid = GetCurrentThreadId();
#else
        s_tid = (unsigned long)syscall(SYS_gettid);
#endif
        spin();
    });
    while (!s_tid) std::this_thread::yield();
    const char* path = "test_busy.log";
    fflush(stderr);
    const int old = dup(fileno(stderr));
    FILE* out = fopen(path, "w");
    dup2(fileno(out), fileno(stderr));
    gt5_busy_period("ppu gTest", s_tid, 40.0, 100.0, 4, 100.0);   // not at its limit: nothing
    gt5_busy_period("ppu gTest", s_tid, 99.0, 100.0, 4, 10.0);
    gt5_busy_period("ppu gTest", s_tid, 99.0, 100.0, 4, 20.0);    // too early
    gt5_busy_period("ppu gTest", s_tid, 99.0, 100.0, 4, 70.0);
    gt5_busy_period("ppu gTest", s_tid, 99.0, 100.0, 4, 80.0);    // too soon after
    fflush(stderr);
    dup2(old, fileno(stderr));
    fclose(out);
    s_stop = true;
    t.join();
    std::string log;
    if (FILE* f = fopen(path, "r")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) log.append(b, n); fclose(f); }
    remove(path);
    const char* in = strstr(log.c_str(), "In: 00123450 ");
    int lines = 0;
    for (const char* p = log.c_str(); (p = strstr(p, "[busy]")) != NULL; p++) lines++;
    const bool ok = lines == 2 && in && atof(in + 13) > 80.0 && strstr(log.c_str(), "00400010 100.0") && strstr(log.c_str(), "00400020 100.0") &&
                    strstr(log.c_str(), "ppu gTest: 99 % of a core, 30 fps");
    printf("test_busy: %s\n%s", ok ? "ok" : "FAILED", log.c_str());
    return ok ? 0 : 1;
}
