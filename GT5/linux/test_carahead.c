/* Car jobs of the next picture while this one is still being drawn (src/gt5_carahead.cpp, src/native/native_j75BFE68A.c), without the game.
 *
 * The real parts: the runtime's libs/spurs/cellSpurs.c with its workers, and the game's own job manager, lifted, with the port's hook in its claim.
 * Its program comes from the game (a file made from the EBOOT, never part of the release), so this test runs only where that is.
 * Made here: two lists that take turns, as the game writes them (every entry reserved, filled late and out of order by "builders", a gate at
 * the start, waits for the drawing: a kind 2 with a kind 5 behind it, or a kind 5 alone), a car job (takes space in its worker's part of the
 * ring by the game's rule, fills it, writes its place in the commands), small jobs that change a number in place, and a drawing thread that
 * goes through the commands in order: stops at a place that still jumps to itself, looks at every byte of a part, marks it read, and
 * looks at the numbers.
 *
 * Checked: every job once; no part is written over before it is drawn; no small job early; the parts of one worker come in the order of
 * drawing; a list counts as finished only when all its jobs are done; nobody waits for ever, nearly full rings included.
 *   test_carahead <the manager's program> [pictures] [2 = the lists of the 2.xx releases, 1 = 1.00's] [the longest part in KB] [name=value ..]
 * Eight threads: five workers, their coordinator, the drawing, this one. The names: seconds (at most so long, 15), spus (workers), slow (the
 * drawing, us a job), ab=1 (off and on every seven pictures), one_ring=1 (both pictures on one ring: the check has to find it), ls=1 (what the
 * workers' memory holds when it stands). And GT5_CAR_AHEAD=0/1/2, GT5_CAR_RING_MB as in the game. */
#include <ps3emu/ps3types.h>
#include <stdlib.h>
#include <stdio.h>
#include "libs/spurs/cellSpurs.c"
#include "spu_overlay_residency.h"
#include "ppu_context.h"

uint8_t* vm_base;
uint32_t ppu_vm_size = 0xFFFFFFFFu;
uint32_t g_ww_lo, g_ww_hi, g_barrier_sync_watch;
uint32_t g_spu_image_src_ea, g_spu_image_ls_start, g_spu_image_span;
int g_resv_store_active;
unsigned long long ps3_ms_now(void) { return GetTickCount64(); }
void ps3_ww_report_inline(uint32_t a, uint64_t v, int w) { (void)a; (void)v; (void)w; }
void ppu_resv_break_store(uint64_t ea) { (void)ea; }
void ppu_resv_break_line(uint32_t line) { (void)line; }
void sys_event_queue_cancel_by_id(u32 id) { (void)id; }
void sys_event_queue_uncancel_by_id(u32 id) { (void)id; }
int gt5_cool_level(void) { return 0; }
void (*g_rsx_release_hook)(uint32_t ea, uint32_t value);
static volatile int s_ab = -1;
int ps3_ab_on(const char* what) { return !strcmp(what, "carahead") ? s_ab : -1; }
#include "tests/spurs_test_links.h"

extern int gt5_pre_car_rings(ppu_context*), gt5_pre_car_wait_drawn(ppu_context*), gt5_pre_car_rings_reset(ppu_context*), gt5_pre_car_list_start(ppu_context*);
extern void gt5_hook_car_list_start(ppu_context*, uint32_t, uint32_t, uint32_t, uint32_t);
extern void gt5_car_ahead_counts(unsigned long long[11]);
extern int gt5_car_ahead_stopped(void), g_gt5_car_ahead_one_ring;
extern void gt5_j75BFE68A_spu_recomp_register(void);
extern void gt5_j75BFE68A_spu_func_00000A00(spu_context*);
extern void spu_begin_image(int image_id);

static int s_argc; static char** s_argv;
static const char* opt(const char* name)
{
    const size_t n = strlen(name);
    for (int i = 2; i < s_argc; i++) if (!strncmp(s_argv[i], name, n) && s_argv[i][n] == '=') return s_argv[i] + n + 1;
    return NULL;
}
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); state(); fflush(stderr); _Exit(1); } } while (0)
#define SPURS 0x20010000u
#define HDR 0x01A13E80u
#define LABEL(a, w) (0x20000480u + 0x60u * (a) + 16u * (w))
#define ENT(a) (0x21000000u + 0x100000u * (a))
#define HEAD(a, i) (0x22000000u + 0x100000u * (a) + 0x80u * (i))      /* a job's header with what stands behind it */
#define PLACE(a, i) (0x23000000u + 0x100000u * (a) + 0x80u * (i))     /* its place in the commands */
#define COUNT(a, k) (0x24000000u + 0x1000u * (a) + 16u * (k))         /* what the waits look at */
#define PROGRAM 0x24100000u
#define INPUT (PROGRAM + 0x1000u)                                     /* a list of two pieces of the job's input, and the pieces */
#define PM 0x24200000u
#define HEAP 0x50000000u
#define NMAX 2048
#define NUMBERS 64
enum { CAR = 1, SMALL = 2, NONE = 3, WAIT = 4 };

static double now_us(void)
{
    LARGE_INTEGER c, f; QueryPerformanceCounter(&c); QueryPerformanceFrequency(&f);
    return (double)c.QuadPart * 1e6 / (double)f.QuadPart;
}
static void busy_us(double us) { const double t = now_us() + us; while (now_us() < t) {} }
static uint32_t rnd(uint32_t* s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }

static struct Pic {                      /* what a list is made of */
    int n;
    uint8_t what[NMAX];
    uint32_t bytes[NMAX], number[NMAX], part[NMAX];                   /* part: which of the counters it takes down when it is done */
    volatile long ran[NMAX], done[NMAX];
    int marks; int mark_at[8];                                        /* the drawing opens a wait before command i */
    volatile long picture;
} s_pic[2];
static volatile uint32_t s_number[NUMBERS];                           /* changed in place by the small jobs, read by the drawing */
static uint32_t s_set, s_apart, s_gap, s_parts, s_longest = 17u << 10;
static int s_kind = 2;
static volatile long s_built, s_drawn, s_bad, s_waits_room, s_stop;
static int s_one_ring, s_slow = 25;
static spu_context* volatile s_ctx[6];
static volatile int s_stage[6];                                       /* where each worker's job is: 1 begun, 2 waits for room, 3 writes, 0 over */

static void state(void)
{
    for (int a = 0; a < 2; a++) {
        const uint32_t row = HDR + 0x40 + 16 * a, t = vm_read16(row + 2);
        fprintf(stderr, "  list %d (picture %ld, %d entries): next %u [%08X %08X], held %04X %04X %04X %04X %04X %04X; labels", a, s_pic[a].picture, s_pic[a].n, t,
                vm_read32(ENT(a) + 8 * t), vm_read32(ENT(a) + 8 * t + 4), vm_read16(row + 4), vm_read16(row + 6), vm_read16(row + 8), vm_read16(row + 10), vm_read16(row + 12), vm_read16(row + 14));
        for (int w = 0; w < 6; w++) { const uint32_t r = s_set + s_apart * a + 0x80 + 16 * w; fprintf(stderr, " %06X/%06X", vm_read32(LABEL(a, w)) - vm_read32(r), vm_read32(r + 8) - vm_read32(r)); }
        fprintf(stderr, "\n");
    }
    fprintf(stderr, "  jobs: %d %d %d %d %d %d\n", s_stage[0], s_stage[1], s_stage[2], s_stage[3], s_stage[4], s_stage[5]);
    if (opt("ls")) for (int w = 0; w < 6; w++) if (s_ctx[w]) {
        const spu_context* const c = s_ctx[w];
        fprintf(stderr, "  SPU %d: pc %05X depth %d", w, c->pc, c->host_depth);
        static const uint16_t at[] = { 0x1220, 0x1230, 0x1240, 0x1250, 0x1260, 0x1270, 0x1280, 0x1290, 0x12A0, 0x12B0, 0x12C0, 0x12D0, 0x1330, 0x13A0, 0x1400, 0x1420, 0x1440, 0x1460, 0x1480, 0x1500, 0x1540, 0xDF0, 0xE00, 0xE30, 0xE40, 0xEB0, 0xEC0, 0xFB0, 0xFC0, 0xC00, 0xC10, 0xC20, 0x4000, 0x4010, 0x4020, 0x4030 };
        for (unsigned k = 0; k < sizeof at / sizeof *at; k++) fprintf(stderr, " %X:%08X.%08X.%08X.%08X", at[k], spu_ls_read32(c, at[k]), spu_ls_read32(c, at[k] + 4), spu_ls_read32(c, at[k] + 8), spu_ls_read32(c, at[k] + 12));
        fprintf(stderr, "\n");
    }
    fprintf(stderr, "  active %u, built %ld, drawn %ld, ready %u, running %u\n", vm_read32(HDR + 8), s_built, s_drawn, vm_read8(SPURS + SPURS_WKL_READY1), vm_read8(SPURS + SPURS_WKL_CURCONT));
}

static double s_begun;
static void nap(void)                    /* every wait goes through here: no run lasts longer than 20 s, whatever stands */
{
    if (now_us() - s_begun > 20e6) { fprintf(stderr, "FAIL 20 s are over\n"); state(); fflush(stderr); _Exit(1); }
    Sleep(0);
}

/* Under a line's lock: past the runtime's stores, which take that lock themselves for a reserved line. */
static void raw16(uint32_t a, uint32_t v) { __atomic_store_n((uint16_t*)(vm_base + a), _byteswap_ushort((uint16_t)v), __ATOMIC_RELEASE); }
static void raw32(uint32_t a, uint32_t v) { __atomic_store_n((uint32_t*)(vm_base + a), _byteswap_ulong(v), __ATOMIC_RELEASE); }

/* ---- the job ---- */
static uint64_t pattern(uint32_t picture, uint32_t i, uint32_t k) { return ((uint64_t)picture << 40 | (uint64_t)i << 24 | k) * 0x9E3779B97F4A7C15ull; }
static void count_down(uint32_t at)      /* a job's end: "this part has one less to do" */
{
    spu_lockline_lock_line(at & ~127u);
    raw16(at, vm_read16(at) - 1u);
    ef_line_end_line(at & ~127u);
    g_spu_line_commit_hook(at & ~127u);
}
static void the_job(spu_context* c)
{
    const uint32_t h = spu_ls_read32(c, 0x13A0), i = spu_ls_read32(c, 0x13A8), a = h & 15u, w = t_spurs_slot->spu_num;
    CHECK((h & ~15u) == HDR && a < 2 && w < 6);
    struct Pic* const p = &s_pic[a];
    s_stage[w] = 1; s_ctx[w] = c;
    CHECK(i < (uint32_t)p->n && (p->what[i] == CAR || p->what[i] == SMALL));
    CHECK(__atomic_add_fetch(&p->ran[i], 1, __ATOMIC_ACQ_REL) == 1);
    const uint32_t head = HEAD(a, i), place = vm_read32(head + 0x50), n = p->bytes[i];
    CHECK(vm_read32(ENT(a) + 8 * i + 4) == head);
    if (p->what[i] == CAR) {
        const uint32_t r = vm_read32(head + 0x40) + 16 * w, start = vm_read32(r), end = vm_read32(r + 4), put = vm_read32(r + 8), label = vm_read32(r + 12);
        CHECK(vm_read32(head + 0x40) == s_set + s_apart * a + 0x80 && start < end && put >= start && put <= end && n <= end - start);
        const int wrap = put + n > end;
        const uint32_t at = wrap ? start : put;
        const double t0 = now_us();
        for (int first = 1;; first = 0) {                             /* the game's rule for "there is room" */
            const uint32_t get = vm_read32(label);
            if ((get <= put || get > put + n) && (!wrap || (get > start + n && get <= put) || get == put)) break;
            s_stage[w] = 2;
            if (first) __atomic_fetch_add(&s_waits_room, 1, __ATOMIC_RELAXED);
            CHECK(now_us() - t0 < 5e6 || s_stop);
            nap();
        }
        s_stage[w] = 3;
        vm_write32(r + 8, at + n);
        for (uint32_t k = 0; k < n; k += 8) { const uint64_t v = pattern((uint32_t)p->picture, i, k); memcpy(vm_base + at + k, &v, 8); }
        busy_us(40 + i % 7 * 20);
        vm_write32(place + 4, at); vm_write32(place + 8, n); vm_write32(place + 12, w);
    } else {
        s_number[p->number[i]] = (uint32_t)p->picture;
        busy_us(10);
        vm_write32(place + 4, 0);
    }
    __atomic_store_n(&p->done[i], 1, __ATOMIC_RELEASE);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    vm_write32(place, 0xC0DE0000u);
    if (p->part[i]) count_down(COUNT(a, p->part[i]));
    s_stage[w] = 0;
    {   /* What a car job's calls into the manager leave there: how far its transfers go, so that the manager gives their memory back. */
        const uint32_t slot = spu_ls_read32(c, 0x12E0), end = spu_ls_read32(c, 0x13B0);
        c->ls[0x1440 + 32 * slot + 4] = (uint8_t)(end >> 8); c->ls[0x1440 + 32 * slot + 5] = (uint8_t)end;
    }
    c->int_enable = 0;                                                 /* as the game's jobs leave: the manager runs without interrupts */
    c->pc = c->gpr[0]._u32[0] & 0x3FFFCu;                              /* bid $r0 */
}

/* ---- the drawing ---- */
static void release(uint32_t ea, uint32_t value) { vm_write32(ea, value); if (g_rsx_release_hook) g_rsx_release_hook(ea, value); }
static void wrong(const char* what, uint32_t picture, int i)
{
    if (__atomic_add_fetch(&s_bad, 1, __ATOMIC_RELAXED) <= 5) fprintf(stderr, "%s: picture %u, command %d\n", what, picture, i);
}
static DWORD WINAPI draw(LPVOID arg)
{
    (void)arg;
    uint32_t seed = 77;
    for (uint32_t n = 1;; n++) {
        while (__atomic_load_n(&s_built, __ATOMIC_ACQUIRE) < (long)n) { if (s_stop) return 0; nap(); }
        const uint32_t a = n & 1;
        struct Pic* const p = &s_pic[a];
        CHECK(p->picture == (long)n);
        uint32_t last[6]; for (int w = 0; w < 6; w++) last[w] = vm_read32(s_set + s_apart * a + 0x80 + 16 * w);
        int once[6] = {0};
        const int slow = rnd(&seed) % 4 ? s_slow : 0;
        int mark = 0;
        for (int i = 0; i < p->n; i++) {
            while (mark < p->marks && p->mark_at[mark] <= i) {        /* "drawn up to here" */
                const uint32_t at = COUNT(a, 8 + mark++);
                spu_lockline_lock_line(at & ~127u); raw16(at, 0); ef_line_end_line(at & ~127u); g_spu_line_commit_hook(at & ~127u);
            }
            if (p->what[i] != CAR && p->what[i] != SMALL) continue;
            const uint32_t place = PLACE(a, i);
            const double t0 = now_us();
            while (vm_read32(place) != 0xC0DE0000u) {
                if (now_us() - t0 > 5e6) { fprintf(stderr, "FAIL the drawing stands at command %d of picture %u for 5 s\n", i, n); state(); _Exit(1); }
                nap();
            }
            __atomic_thread_fence(__ATOMIC_ACQUIRE);
            if (p->what[i] == SMALL) { if (s_number[p->number[i]] != n) wrong("a number that isn't this picture's", n, i); continue; }
            const uint32_t at = vm_read32(place + 4), bytes = vm_read32(place + 8), w = vm_read32(place + 12), start = vm_read32(s_set + s_apart * a + 0x80 + 16 * w);
            CHECK(w < 6 && bytes == p->bytes[i]);
            if (at < last[w]) { if (at != start || once[w]++ > 40) wrong("a worker's parts are not in the order of drawing", n, i); }
            last[w] = at + bytes;
            busy_us(slow);
            for (uint32_t k = 0; k < bytes; k += 8) {
                uint64_t v; memcpy(&v, vm_base + at + k, 8);
                if (v != pattern(n, (uint32_t)i, k)) { wrong("a part was written over before it was drawn", n, i); break; }
            }
            release(LABEL(a, w), at + bytes);
        }
        /* the small jobs' numbers must have stayed this picture's until its end */
        for (int i = 0; i < p->n; i++) if (p->what[i] == SMALL && s_number[p->number[i]] != n) { wrong("a number was changed before the picture was drawn", n, i); break; }
        for (int w = 0; w < 6; w++) release(LABEL(a, w), vm_read32(s_set + s_apart * a + 0x80 + 16 * w));
        __atomic_store_n(&s_drawn, (long)n, __ATOMIC_RELEASE);
    }
}

/* ---- the game ---- */
static void put_entry(uint32_t a, uint32_t i, uint32_t kind, uint32_t arg)      /* the whole 8 bytes at once, as the programs write one */
{
    const uint32_t at = ENT(a) + 8 * i;
    const uint64_t v = _byteswap_uint64((uint64_t)kind << 32 | arg);
    spu_lockline_lock_line(at & ~127u); __atomic_store_n((uint64_t*)(vm_base + at), v, __ATOMIC_RELEASE); ef_line_end_line(at & ~127u);
}
static uint32_t lowest(uint32_t a)
{
    const uint32_t row = HDR + 0x40 + 16 * a;
    uint32_t lo;
    spu_lockline_lock_line(HDR);
    lo = vm_read16(row + 2);
    for (int i = 0; i < 6; i++) { const uint32_t v = vm_read16(row + 4 + 2 * i); if (v < lo) lo = v; }
    spu_lockline_unlock_line(HDR);
    return lo;
}
static void wait_list(uint32_t a, const char* why)
{
    const struct Pic* const p = &s_pic[a];
    const double t0 = now_us();
    while (lowest(a) < (uint32_t)p->n) { if (now_us() - t0 > 8e6) { fprintf(stderr, "FAIL %s: list %u never ends\n", why, a); state(); _Exit(1); } nap(); }
    for (int i = 0; i < p->n; i++) if (p->what[i] == CAR || p->what[i] == SMALL) CHECK(p->ran[i] == 1 && p->done[i] == 1);      /* finished means finished */
}
static void ready(uint32_t n) { CHECK(cellSpursReadyCountStore((CellSpurs*)(uintptr_t)SPURS, 0, n) == 0); }

static uint32_t s_left[2][8];                                         /* jobs of each part */
static void design(uint32_t n, uint32_t* seed)      /* the list of picture n, without its entries */
{
    const uint32_t a = n & 1;
    struct Pic* const p = &s_pic[a];
    memset(p->what, 0, sizeof p->what); memset((void*)p->ran, 0, sizeof p->ran); memset((void*)p->done, 0, sizeof p->done);
    memset(p->part, 0, sizeof p->part);
    p->n = 0; p->marks = 0; p->picture = (long)n;
    int number = 0, cars = 100 + (int)(rnd(seed) % 200);
    for (int k = 0; k < 8; k++) s_left[a][k] = 0;
#define ADD(k, of) (p->what[p->n] = (uint8_t)(k), p->part[p->n] = (uint32_t)(of), p->n++)
    if (s_kind == 2) ADD(WAIT, 7);                                    /* the gate: open when the builders are done */
    const int parts = s_kind == 2 ? 3 : 1;
    for (int part = 0; part < parts; part++) {
        if (part || s_kind == 2) {
            if (rnd(seed) & 1) ADD(WAIT, part);                       /* with a kind 2 in front: the jobs of the part before are done */
            ADD(WAIT, 8 + p->marks); p->marks++;
        }
        const int here = part == 0 && s_kind == 2 ? 6 : cars / 2;
        for (int k = 0; k < here; k++) {
            const uint32_t r = rnd(seed) % 100;
            if (r < 12 && number < NUMBERS) { p->number[p->n] = (uint32_t)number++; s_left[a][part + 1]++; ADD(SMALL, part + 1); }
            else if (r < 20) ADD(NONE, 0);
            p->bytes[p->n] = 128u * (4u + rnd(seed) % (s_longest / 128u - 3u));
            s_left[a][part + 1]++;
            ADD(CAR, part + 1);
        }
        for (int k = 0; k < 4 && number < NUMBERS; k++) { p->number[p->n] = (uint32_t)number++; s_left[a][part + 1]++; ADD(SMALL, part + 1); }
    }
#undef ADD
    /* the waits for the drawing: the first at the picture's start, the others somewhere before their own jobs */
    for (int i = 0, m = 0; i < p->n; i++) if (p->what[i] == WAIT && p->part[i] >= 8) { p->mark_at[m] = m ? i - (int)(rnd(seed) % 5) : 0; m++; }
    /* every place in the commands is taken, and jumps to itself, before anything of the picture begins */
    for (int i = 0; i < p->n; i++) { const uint32_t place = PLACE(a, i); vm_write32(place, (place & 0x1FFFFFFCu) | 0x20000000u); }
}
static void write_list(uint32_t n, uint32_t* seed, int from, int step)      /* entries from, from + step, .. */
{
    const uint32_t a = n & 1;
    struct Pic* const p = &s_pic[a];
    for (int i = from; i < p->n; i += step) {
        if (p->what[i] == NONE) { put_entry(a, i, 3, 0); continue; }
        if (p->what[i] == WAIT) {
            if (p->part[i] >= 8) put_entry(a, i, 5, COUNT(a, p->part[i]));
            else put_entry(a, i, 2, COUNT(a, p->part[i]));             /* 7 the gate, 0 always open */
            continue;
        }
        const uint32_t h = HEAD(a, i), place = PLACE(a, i);
        static const uint32_t job[12] = { 0x200, 0x10370100, 0x220, 0x5C200100, (0x200u >> 4) << 18 | 0xA400u, PROGRAM, 16u << 14 | 0xC420u, INPUT, 0x600, 3, 0xA00, 0 };   /* as a car job's */
        for (int k = 0; k < 12; k++) vm_write32(h + 4 * k, job[k]);
        vm_write32(h + 0x40, p->what[i] == CAR ? s_set + s_apart * a + 0x80 : 0x12340000u); vm_write32(h + 0x44, 0xE0000000u);
        vm_write32(h + 0x50, place); vm_write32(h + 0x54, 0x60); vm_write32(h + 0x58, place + 0x60); vm_write32(h + 0x5C, 0);
        if (rnd(seed) % 64 == 0) busy_us(60);
        put_entry(a, i, 0x00300001u, h);
    }
}
/* The builders' part, from this thread: the entries come in a mixed order, the gate opens while some are still missing. */
static void build(uint32_t n, uint32_t* seed, int late)
{
    const uint32_t a = n & 1, g = COUNT(a, 7);
    write_list(n, seed, 1, 3); write_list(n, seed, 0, 3);
    if (!late) write_list(n, seed, 2, 3);
    spu_lockline_lock_line(g & ~127u); raw16(g, 0); ef_line_end_line(g & ~127u); g_spu_line_commit_hook(g & ~127u);
    if (s_kind == 2) ready(6);
    if (late) write_list(n, seed, 2, 3);
}
static void reset_records(uint32_t set)
{
    for (int w = 0; w < 6; w++) vm_write32(set + 0x80 + 16 * w + 8, vm_read32(set + 0x10C) + (uint32_t)w * vm_read32(set + 0x114));
}
static void start_list(uint32_t a)
{
    if (s_kind == 1 && vm_read32(HDR + 8) != a) {       /* 1.00's 00CD29E8: the list is through and still the active one: until its workload is idle too */
        const double t0 = now_us();
        for (;;) {
            CHECK(cellSpursGetWorkloadInfo(SPURS, 0, 0x20008800u) == 0);
            if (!vm_base[0x20008823u] && !vm_base[0x20008820u]) break;
            CHECK(now_us() - t0 < 8e6); nap();
        }
    }
    spu_lockline_lock_line(HDR); raw32(HDR + 12, vm_read32(HDR + 12) - 1u); raw32(HDR + 8, a); ef_line_end_line(HDR); g_spu_line_commit_hook(HDR);
    ppu_context c; memset(&c, 0, sizeof c);
    c.gpr[3] = s_set + s_apart * a; c.gpr[4] = 6;
    CHECK(gt5_pre_car_rings_reset(&c) == 0);
    reset_records((uint32_t)c.gpr[3]);
}

static void make_set(uint32_t k)      /* as the game's constructor: the numbers it is given, and the records of six workers */
{
    ppu_context c; memset(&c, 0, sizeof c);
    const uint32_t set = s_set + s_apart * k;
    c.gpr[3] = set; c.gpr[4] = SPURS; c.gpr[5] = 6; c.gpr[6] = 0x30000; c.gpr[7] = HEAP; c.gpr[8] = 4u << 20;
    CHECK(gt5_pre_car_rings(&c) == 0);
    const uint32_t ring = (uint32_t)c.gpr[7], size = (uint32_t)c.gpr[8], part = size / 6u & ~127u;
    vm_write32(set + 0x10C, ring); vm_write32(set + 0x110, size); vm_write32(set + 0x114, part);
    for (uint32_t w = 0; w < 6; w++) {
        const uint32_t r = set + 0x80 + 16 * w;
        vm_write32(r, ring + w * part); vm_write32(r + 4, ring + (w + 1) * part); vm_write32(r + 8, ring + w * part); vm_write32(r + 12, LABEL(k, w));
        vm_write32(LABEL(k, w), ring + w * part);
    }
    s_parts = part;
}
/* what gt5_carahead.cpp asks elsewhere */
static uint32_t s_heap = HEAP + (4u << 20);
#ifdef _WIN32
uint32_t heap_size(void) __asm__("?gt5_memroom_heap@@YAIXZ");
#else
uint32_t heap_size(void) __asm__("_Z16gt5_memroom_heapv");
#endif
uint32_t heap_size(void) { return 488u << 20; }
int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how) { (void)name; if (how) *how = 1; if (addr) *addr = 0x30000; return 1; }
uint64_t ppu_guest_call_ct(uint32_t code, uint32_t toc, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7)
{
    (void)toc; (void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)a7;
    CHECK(code == 0x30100u && a0 == 0x80);
    const uint32_t at = s_heap; s_heap += (uint32_t)a1;
    CHECK(s_heap <= HEAP + (80u << 20));
    return at;
}

int main(int argc, char** argv)
{
    s_argc = argc; s_argv = argv;
    CHECK(argc > 1);
    while (argc > 2 && strchr(argv[argc - 1], '=')) argc--;
    const int spus = opt("spus") ? atoi(opt("spus")) : 5;
    s_begun = now_us();
    int pictures = argc > 2 ? atoi(argv[2]) : 200;
    if (argc > 3) s_kind = atoi(argv[3]);
    if (argc > 4) s_longest = (uint32_t)atoi(argv[4]) << 10;
    s_one_ring = opt("one_ring") != NULL; g_gt5_car_ahead_one_ring = s_one_ring;
    if (opt("slow")) s_slow = atoi(opt("slow"));
    vm_base = VirtualAlloc(NULL, 0x100010000ull, MEM_RESERVE, PAGE_READWRITE);
    CHECK(vm_base);
    static const uint32_t have[][2] = { { 0x10000, 0x40000 }, { 0x01A10000, 0x10000 }, { 0x20000000, 0x20000 }, { 0x21000000, 0x200000 }, { 0x22000000, 0x200000 },
                                        { 0x23000000, 0x200000 }, { 0x24000000, 0x300000 }, { HEAP, 80u << 20 } };
    extern unsigned char g_vm_page_bitmap[];
    for (unsigned k = 0; k < sizeof have / sizeof *have; k++) {
        CHECK(VirtualAlloc(vm_base + have[k][0], have[k][1], MEM_COMMIT, PAGE_READWRITE));
        for (u32 p = have[k][0] >> 16; p < (have[k][0] + have[k][1] + 0xFFFFu) >> 16; p++) g_vm_page_bitmap[p >> 3] |= (unsigned char)(1u << (p & 7));
    }
    static uint8_t pm[12032];
    { FILE* f = fopen(argv[1], "rb"); CHECK(f && fread(pm, 1, sizeof pm, f) == sizeof pm); fclose(f); }
    memcpy(vm_base + PM, pm, sizeof pm);
    /* the constructor's first call: `bl` at 0x3005C to 0x30100 */
    vm_write32(0x3005C, 0x48000001u | (0x30100u - 0x3005Cu));
    /* our program: a head as the game's have (the entry's distance at +16), its code never read but for the first 64 bytes at +0x30 */
    static uint8_t mark[64]; for (int i = 0; i < 64; i++) mark[i] = (uint8_t)(i * 5 + 3);
    vm_write32(PROGRAM + 16, 0x30); vm_write32(PROGRAM + 20, 0x200); vm_write32(PROGRAM + 40, 0x4000); memcpy(vm_base + PROGRAM + 0x30, mark, 64);
    for (uint32_t k = 0; k < 2; k++) { vm_write32(INPUT + 8 * k, 0x80); vm_write32(INPUT + 8 * k + 4, INPUT + 0x100 + 0x80 * k); }
    spu_begin_image(7);
    gt5_j75BFE68A_spu_recomp_register();
    spu_workload_register_img(0x75BFE68AE96D7577ULL, gt5_j75BFE68A_spu_func_00000A00, 7, "j75BFE68A");
    spu_begin_image(120);
    { extern void spu_register_function(uint32_t, void (*)(spu_context*)); spu_register_function(0x4030, the_job); }
    { spu_overlay_code_segment s = { 0x4030, 64, mark }; CHECK(spu_overlay_register_verified_region(PROGRAM, 0x4000, 0x200, 120, &s, 1)); }
    spu_begin_image(0);

    s_gap = s_kind == 2 ? 0x180 : 0x100; s_apart = s_kind == 2 ? 0x380 : 0x200; s_set = HDR + s_gap;
    vm_write32(HDR, PM); vm_write32(HDR + 4, sizeof pm); vm_write32(HDR + 12, 1000);
    vm_write32(HDR + 0x30, ENT(0)); vm_write32(HDR + 0x34, ENT(1));
    for (int k = 0; k < 4; k++) memset(vm_base + HDR + 0x44 + 16 * k, 0xFF, 12);
    vm_write32(HDR + 0x80, HDR); vm_write32(HDR + 0x84, SPURS); vm_write32(HDR + 0x88, 0);
    make_set(0); make_set(1);
    CHECK(cellSpursInitialize((CellSpurs*)(uintptr_t)SPURS, spus, 0, 0, 0) == 0);
    { static const u8 prio[8] = { 3, 4, 4, 4, 4, 4, 0, 0 };
      memcpy(vm_base + 0x10010, prio, 8);
      CHECK(cellSpursAddWorkload((CellSpurs*)(uintptr_t)SPURS, (u32*)0x10000, (void*)(uintptr_t)PM, sizeof pm, HDR, (const u8*)(uintptr_t)0x10010, 1, 6) == 0);
      CHECK(vm_read32(0x10000) == 0); }

    CreateThread(NULL, 0, draw, NULL, 0, NULL);
    uint32_t seed = 4711;
    const uint32_t obj = 0x20008000u;                                  /* 1.00: the main loop's object, one place of its three used */
    const double t0 = now_us(), most = (opt("seconds") ? atof(opt("seconds")) : 15) * 1e6;
    for (uint32_t n = 1; n <= (uint32_t)pictures; n++) {
        if (now_us() - t0 > most && n > 3) { pictures = (int)n - 1; break; }
        const uint32_t a = n & 1;
        if (opt("ab")) s_ab = (int)(n / 7 & 1);                       /* switched off and on in the middle of everything */
        if (n > 2) { wait_list(a, "the list before last"); while (__atomic_load_n(&s_drawn, __ATOMIC_ACQUIRE) < (long)n - 2) nap(); }
        design(n, &seed);
        memset(vm_base + ENT(a), 0, 8 * NMAX);
        spu_lockline_lock_line(HDR); memset(vm_base + HDR + 0x40 + 16 * a, 0, 4); memset(vm_base + HDR + 0x44 + 16 * a, 0xFF, 12); ef_line_end_line(HDR);
        for (int k = 0; k < 16; k++) vm_write16(COUNT(a, k), (u16)(k == 0 ? 0u : k < 7 ? s_left[a][k] : 1u));
        if (s_kind == 2) {
            if (n > 1) wait_list(a ^ 1, "the list before");
            start_list(a);
            const int late = rnd(&seed) & 1;                           /* the drawing may start before everything is there */
            if (late) __atomic_store_n(&s_built, (long)n, __ATOMIC_RELEASE);
            build(n, &seed, late);
            __atomic_store_n(&s_built, (long)n, __ATOMIC_RELEASE);
        } else {
            vm_write32(HDR + 0xC8, a);
            build(n, &seed, 0);
            ppu_context c; memset(&c, 0, sizeof c);
            c.gpr[28] = obj; vm_base[obj + 0x408] = 0; vm_write32(obj + 0x348 + 4, 1); vm_base[obj + 0x348 + 8] = 1;
            CHECK(gt5_pre_car_wait_drawn(&c) == 0);
            while (__atomic_load_n(&s_drawn, __ATOMIC_ACQUIRE) < (long)n - 1) nap();
            __atomic_store_n(&s_built, (long)n, __ATOMIC_RELEASE);     /* handed over: the drawing begins and stands at the first place */
            CHECK(gt5_pre_car_list_start(&c) == 0);
            if (n > 1) wait_list(a ^ 1, "the list before");
            start_list(a);
            gt5_hook_car_list_start(&c, 0, 0, 0, 0);
            ready(6);
        }
    }
    while (__atomic_load_n(&s_drawn, __ATOMIC_ACQUIRE) < pictures) { CHECK(now_us() - t0 < 100e6); nap(); }
    wait_list((uint32_t)pictures & 1, "the last list");
    const double ms = (now_us() - t0) * 1e-3;
    s_stop = 1;
    unsigned long long c[11]; gt5_car_ahead_counts(c);
    printf("lists of %s: %d pictures, %.2f ms each; %llu of %llu lists with jobs taken ahead, %llu jobs, %llu in order; full ring %llu, entry not there %llu, no place %llu, other wait %llu; "
           "checked %llu, late %llu, wrong %llu%s; a job had to wait for room %ld times; %ld faults\n", s_kind == 2 ? "2.xx" : "1.00", pictures, ms / pictures, c[1], c[0], c[3], c[2],
           c[4], c[5], c[6], c[7], c[8], c[9], c[10], gt5_car_ahead_stopped() ? " (stopped)" : "", s_waits_room, s_bad);
    const char* m = getenv("GT5_CAR_AHEAD");
    const int mode = m ? atoi(m) : 1;
    int ok = s_one_ring ? s_bad > 0 && gt5_car_ahead_stopped() : !s_bad && !gt5_car_ahead_stopped();
    if (mode == 0) ok &= c[3] == 0;
    if (mode && s_ab != 0) ok &= c[3] > 0;
    if (mode == 2 && !s_one_ring) ok &= c[8] > 0;
    puts(ok ? "PASS" : "FAIL");
    fflush(stdout); fflush(stderr);
    _Exit(!ok);
}
