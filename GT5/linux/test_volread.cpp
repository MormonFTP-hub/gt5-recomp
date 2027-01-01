// test_volread.cpp - the reader of the game's car database (src/gt5_volread.cpp) with what uses it (src/gt5_carstats.cpp, src/gt5_grip.cpp),
// on Linux and Windows: a made-up executable whose few functions look to the reader as the game's file functions do, each with a stand-in
// here, over a made-up volume with a small car database in it. So the reader finds the functions, starts its thread, lists the folders,
// reads and unpacks the files, and an engine swap reaches the row the game is given. No game, no window.
// Build: clang++ -std=c++20 -I../src -I<runtime>/runtime/ppu -I<runtime>/include test_volread.cpp ../src/gt5_volread.cpp ../src/gt5_carstats.cpp
//        ../src/gt5_grip.cpp
// Run:   test_volread                  a game whose functions aren't found: said in one line, nothing changes, and it ends
//        test_volread lists <folder>   a first start with no mod: the lists of cars are written beside the game, which waits for nothing
//        test_volread again <folder>   the next start with the same game files: nothing is read; after that with others: read again
//        test_volread swap <folder>    the swap of scripts/engine_swap.py (Trueno with the Levin's engine) in the rows the game gets
//        test_volread grip <folder>    the tyre grip settings, in a race and in a time trial
//        test_volread EBOOT.elf        the reader's search in a game's own executable
// Exit 0 = all right.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "ppu_context.h"

namespace fs = std::filesystem;
typedef void (*Fn)(ppu_context*);
typedef std::vector<uint8_t> Bytes;

// ---- what the two files ask of the runtime and of the port --------------------------------------------------------
static std::vector<void (*)(void)> s_loaded;
static std::mutex s_mu;
static std::map<uint32_t, Fn> s_registered;
static uint32_t s_heap = 0x02100000u;
static std::atomic<int> s_live, s_threads, s_installs, s_asked, s_lists, s_loads, s_packed;
static bool s_no_threads;
struct Entry { uint64_t addr; Fn func; const char* name; };     // generated/ppu_recomp_table.cpp
extern "C" {
Entry function_table[200000];
uint64_t function_table_count;
uint8_t* vm_base;
PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
PPU_THREAD_LOCAL ppu_context* g_active_ctx;
void ps3_on_loaded(void (*fn)(void)) { s_loaded.push_back(fn); }
void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*)) { std::lock_guard<std::mutex> l(s_mu); s_registered[(uint32_t)addr] = fn; }
void* sys_heap_malloc(uint32_t, uint32_t n)
{
    std::lock_guard<std::mutex> l(s_mu);
    const uint32_t at = s_heap;
    s_heap += (n + 31u) & ~15u;
    s_live++;
    return (void*)(uintptr_t)at;
}
int32_t sys_heap_free(uint32_t, void*) { s_live--; return 0; }
int gt5_modfiles_count(void) { return 0; }
void gt5_modfiles_sound(unsigned) {}
int gt5_ppu_hook_note(const char* name, unsigned addr, int how);
void gt5_hook_specdb_row_id(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t);
void gt5_hook_specdb_row_index(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t);
void gt5_grip_race_enter(ppu_context*);
size_t gt5_volread_files_line(char* out, size_t cap);
int gt5_volread_same_files(const char* line);
int gt5_volread_specdb(void (*got)(const char*, const unsigned char*, unsigned), unsigned wait_ms);
#ifdef _WIN32   // the shader search and the launcher's part are in the file there: nobody drives, and no shader is asked for
int cellPad_race_pause_state(void) { return -1; }
long long gt5_race_view_age_ms(void) { return -1; }
unsigned long long cellPad_last_activity_ms(void) { return 0; }
unsigned long long cellPad_now_ms(void) { return 0; }
int rsx_shader_prep_scan_guest(uint32_t, uint32_t, uint32_t*, uint32_t*, uint32_t*) { return 0; }
uint32_t rsx_shader_prep_scan_unknown(uint64_t*, const char**) { return 0; }
int rsx_shader_prep_lists_ready(void) { return 0; }
int rsx_shader_prep_take_shds(uint32_t, uint32_t, uint32_t*, uint32_t*, uint32_t*, uint32_t*) { return 0; }
const char* rsx_shader_prep_found_dir(uint32_t*, uint32_t*) { return nullptr; }
const char* rsx_shader_prep_store_dir(uint32_t*) { return nullptr; }
int rsx_shader_prep_found_flush(void) { return 0; }
void rsx_shader_prep_found_coverage(void) {}
#endif
}

static void lifted(uint32_t code, Fn f) { if (function_table_count < 200000) function_table[function_table_count++] = {code, f, ""}; }
static uint32_t rd32(uint32_t a) { uint32_t v; memcpy(&v, vm_base + a, 4); return __builtin_bswap32(v); }
static void wr32(uint32_t a, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + a, &v, 4); }
static int s_bad;
static void check(const std::string& what, bool good) { printf("  %-110s %s\n", what.c_str(), good ? "ok" : "WRONG"); s_bad += !good; }
static std::string text_of(const fs::path& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }

// A call by descriptor, as the lifted code does it: the first word is the code, and what is registered for it runs.
static void call_opd(uint32_t opd, ppu_context* c)
{
    Fn f;
    { std::lock_guard<std::mutex> l(s_mu); f = s_registered[rd32(opd)]; }
    if (f) f(c); else { printf("  nothing is registered for 0x%08X\n", rd32(opd)); s_bad++; }
    while (g_trampoline_fn) { void (*t)(void*) = g_trampoline_fn; g_trampoline_fn = nullptr; t(c); }
}
extern "C" int64_t sys_ppu_thread_create(ppu_context* c)
{
    if (s_no_threads) return -1;
    ppu_context n;
    memset(&n, 0, sizeof n);
    const uint32_t entry = (uint32_t)c->gpr[4], size = (uint32_t)c->gpr[7];
    n.gpr[3] = c->gpr[5];
    n.gpr[2] = c->gpr[2];
    n.gpr[1] = (uint32_t)(uintptr_t)sys_heap_malloc(0, size) + size - 0x100;
    n.thread_id = 40 + ++s_threads;
    wr32((uint32_t)c->gpr[3], 0); wr32((uint32_t)c->gpr[3] + 4, (uint32_t)n.thread_id);
    std::thread([n, entry]() mutable { g_active_ctx = &n; call_opd(entry, &n); s_threads--; }).detach();
    return 0;
}

// ---- the made-up volume -------------------------------------------------------------------------------------------
static std::map<std::string, Bytes> s_volume;       // path -> what is stored (packed files as the volume has them)
static std::map<std::string, uint32_t> s_unpacked;  // path -> its size unpacked
static void put16(uint8_t* p, int v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void put32(uint8_t* p, uint32_t v) { put16(p, (int)(v >> 16)); put16(p + 2, (int)(v & 0xFFFF)); }
static void w32(Bytes* f, uint32_t v) { f->resize(f->size() + 4); put32(&(*f)[f->size() - 4], v); }
static Bytes table(const std::vector<std::pair<uint32_t, Bytes>>& rows)
{
    Bytes f;
    w32(&f, 0x47544442u); w32(&f, 0); w32(&f, (uint32_t)rows.size()); w32(&f, (uint32_t)rows[0].second.size());
    for (size_t i = 0; i < rows.size(); i++) { w32(&f, rows[i].first); w32(&f, (uint32_t)(i * rows[0].second.size())); }
    for (const auto& r : rows) f.insert(f.end(), r.second.begin(), r.second.end());
    return f;
}
static Bytes labels(const std::vector<std::pair<std::string, uint32_t>>& l)
{
    Bytes f, s;
    w32(&f, 0x47544944u); w32(&f, (uint32_t)l.size()); w32(&f, 0); w32(&f, 0);
    for (const auto& x : l) {
        w32(&f, (uint32_t)s.size()); w32(&f, x.second);
        s.push_back(0); s.push_back((uint8_t)x.first.size()); s.insert(s.end(), x.first.begin(), x.first.end());
    }
    f.insert(f.end(), s.begin(), s.end());
    return f;
}
static std::vector<std::string> s_text;
static uint32_t str(const std::string& t) { for (size_t i = 0; i < s_text.size(); i++) if (s_text[i] == t) return (uint32_t)i; s_text.push_back(t); return (uint32_t)s_text.size() - 1; }
static Bytes strings()
{
    Bytes f, s;
    w32(&f, 0x47545354u); w32(&f, (uint32_t)s_text.size()); w32(&f, 0); w32(&f, 0);
    for (const std::string& x : s_text) { w32(&f, (uint32_t)s.size()); s.push_back(0); s.push_back((uint8_t)x.size()); s.insert(s.end(), x.begin(), x.end()); }
    f.insert(f.end(), s.begin(), s.end());
    return f;
}
// packed: {C5EEF7FF, minus its size, little-endian}, then here the file with every byte turned around (the game's own is zlib's).
static void put_file(const std::string& path, const Bytes& f, bool packed)
{
    Bytes b = f;
    if (packed) {
        b.assign(8, 0);
        put32(&b[0], 0xC5EEF7FFu); put32(&b[4], __builtin_bswap32(0u - (uint32_t)f.size()));
        for (uint8_t x : f) b.push_back((uint8_t)~x);
    }
    s_volume[path] = b;
    s_unpacked[path] = (uint32_t)f.size();
}

struct Made { const char *label, *full, *brief, *size, *breath, *model; int ps, kgfm100, rpm, kg, front, drive, year; uint32_t sound; };
static const Made kCars[] = {
    {"trueno_gt_apex_83", "Toyota SPRINTER TRUENO GT-APEX (AE86) '83", "SPRINTER TRUENO GT-APEX (AE86) '83", "1587cc", "NA", "00030021", 130, 1520, 7000, 940, 53, 0, 1983, 501},
    {"levin_bzr_98", "Toyota COROLLA LEVIN BZ-R '98", "COROLLA LEVIN BZ-R '98", "1587cc", "NA", "00030022", 165, 1650, 8000, 1070, 61, 1, 1998, 502},
    {"_500_f_68", "Fiat 500 F '68", "500 F '68", "499cc", "NA", "00040001", 18, 310, 5000, 520, 42, 4, 1968, 503},
    {"enzo_ferrari_02", "Enzo Ferrari '02", "Enzo Ferrari '02", "5998cc", "NA", "00050001", 660, 6700, 8200, 1365, 44, 3, 2002, 504},
};
static const int N = sizeof kCars / sizeof kCars[0];
static Bytes engine(const Made& c)
{
    Bytes r(116, 0);
    put32(&r[0], c.sound); put32(&r[4], str(c.size)); put32(&r[8], str("L4")); put32(&r[12], str("DOHC")); put32(&r[16], str(c.breath));
    put16(&r[28], c.ps); put16(&r[30], c.kgfm100); put16(&r[32], 80);
    r[84] = (uint8_t)(c.rpm / 100); r[85] = (uint8_t)(c.rpm / 100 + 2); r[86] = 80; r[87] = 4; r[112] = r[84]; r[114] = 100;
    for (int i = 0; i < 4; i++) { put16(&r[34 + 2 * i], c.kgfm100 - 100 * abs(i - 2)); r[88 + i] = (uint8_t)(10 + i * (c.rpm / 100 - 10) / 3); }
    return r;
}
static Bytes chassis(const Made& c) { Bytes r(68, 0); put16(&r[6], c.kg); r[34] = (uint8_t)c.front; r[44] = 30; return r; }
static Bytes drivetrain(const Made& c) { Bytes r(21, 0); r[16] = (uint8_t)c.drive; r[0] = (uint8_t)c.sound; return r; }
static Bytes gear(const Made& c, int kind) { Bytes r(45, 0); for (int i = 0; i < 5; i++) put16(&r[2 * i], 3500 - 600 * i + kind); put16(&r[28], 4000 + (int)c.sound + 100 * kind); r[41] = (uint8_t)(70 + kind); return r; }
static Bytes tyres(int grip) { Bytes r(8, 0); r[1] = (uint8_t)grip; return r; }
static uint32_t car_id(int i) { return 100 + 7 * (uint32_t)i; }
static void make_volume()
{
    std::vector<std::pair<uint32_t, Bytes>> en, ch, dt, ge, gc, na, va;
    std::vector<std::pair<std::string, uint32_t>> len, lch, ldt, lge, lgc;
    for (int i = 0; i < N; i++) {
        const Made& c = kCars[i];
        const std::string l = c.label;
        const uint32_t id = (uint32_t)i;
        en.push_back({200 + id, engine(c)}); len.push_back({"en_" + l + "_a", 200 + id});
        ch.push_back({300 + id, chassis(c)}); lch.push_back({"ch_" + l, 300 + id});
        dt.push_back({400 + id, drivetrain(c)}); ldt.push_back({"dt_" + l, 400 + id});
        for (int k = 0; k < 2; k++) { ge.push_back({500 + 4 * id + (uint32_t)k, gear(c, k)}); lge.push_back({"ge_" + l + (k ? "_b" : "_a"), 500 + 4 * id + (uint32_t)k}); }
        Bytes g(47, 0), n(12, 0), v(16, 0);
        put32(&g[8], 1000000u + id); put32(&g[16], 10 + id); put16(&g[32], c.year);
        put32(&n[0], str(c.full)); put32(&n[8], str(c.brief));
        put32(&v[0], str(c.model)); put32(&v[4], 1); put32(&v[12], str("White"));
        gc.push_back({car_id(i), g}); lgc.push_back({l, car_id(i)}); na.push_back({car_id(i), n}); va.push_back({car_id(i), v});
    }
    const std::string a = "/specdb/GT5_T/", e = "/specdb/GT5_EN/";
    put_file(a + "ENGINE.dbt", table(en), true); put_file(a + "ENGINE.idi", labels(len), true);
    put_file(a + "CHASSIS.dbt", table(ch), true); put_file(a + "CHASSIS.idi", labels(lch), false);
    put_file(a + "DRIVETRAIN.dbt", table(dt), true); put_file(a + "DRIVETRAIN.idi", labels(ldt), true);
    put_file(a + "GEAR.dbt", table(ge), true); put_file(a + "GEAR.idi", labels(lge), true);
    put_file(a + "GENERIC_CAR.dbt", table(gc), true); put_file(a + "GENERIC_CAR.idi", labels(lgc), true);
    put_file(a + "VARIATION.dbt", table(va), true);
    put_file(a + "TIRECOMPOUND.dbt", table({{1, tyres(100)}, {2, tyres(120)}}), false);
    put_file(a + "TIRECOMPOUND.idi", labels({{"gthd_trial_s1", 1}, {"gthd_trial_r1", 2}}), false);
    put_file(e + "CAR_NAME_ALPHABET.dbt", table(na), true);
    put_file(e + "UnistrDB.sdb", strings(), true);
    put_file(a + "readme.txt", Bytes(64, 'x'), false);          // not one of the database's files: never read
}

// ---- the game's functions -----------------------------------------------------------------------------------------
// Where they are in the made-up executable.
enum : uint32_t { X = 0x20000, C = 0x21000, O = 0x22000, R = 0x23000, CL = 0x24000, D = 0x25000, S = 0x26000, L = 0x27000, A = 0x28000, U = 0x29000,
                  UE = 0x2A000, T1 = 0x2B000, DEV_OPEN = 0x2C000, DEV_COPY = 0x2D000, DEV_ASK = 0x2E000,
                  TOC = 0x01800000, UTOC = 0x01810000, FO_VT = 0x01000100, DEV_VT = 0x01001000, OPDS = 0x01002000, NAMES = 0x01003000, DEVICE = 0x01004000 };
static std::string path_at(uint32_t a) { return (const char*)vm_base + a; }
static void fo_ctor(ppu_context* c) { const uint32_t o = (uint32_t)c->gpr[3]; if (c->gpr[2] != TOC) s_bad++; wr32(o, FO_VT + 4); }
static void fo_dtor(ppu_context* c) { wr32((uint32_t)c->gpr[3], 0); }
static void fo_open(ppu_context* c) { const uint32_t o = (uint32_t)c->gpr[3]; if (rd32(o) != FO_VT + 4) s_bad++; wr32(o + 4, (uint32_t)c->gpr[4]); }   // r3 stays: the request
static void fo_close(ppu_context* c) { wr32((uint32_t)c->gpr[3] + 4, 0); }
// Opening for reading goes through the volume's device: its slot 34, which asks slot 60 whether the file is to be copied to the hard disk.
static void device_opens(uint32_t file, uint32_t frame)
{
    ppu_context c;
    memset(&c, 0, sizeof c);
    const uint32_t h = (frame - 0x100) & ~15u;                  // the handle; its +8 is the file object
    wr32(h + 8, file);
    c.gpr[1] = h - 0x100; c.gpr[3] = DEVICE; c.gpr[4] = h;
    call_opd(rd32(DEV_VT + 4 + 4 * 34), &c);
}
static void dev_ask(ppu_context* c) { s_asked++; c->gpr[3] = 1; }                // the game's own answer: copy it
static void dev_open(ppu_context* c)
{
    ppu_context q = *c;
    call_opd(rd32(DEV_VT + 4 + 4 * 60), &q);
    if (q.gpr[3]) s_installs++;
}
static void run_list(void* p)                                   // (reached by a tail call, as lifted code does it)
{
    ppu_context* c = (ppu_context*)p;
    const uint32_t o = (uint32_t)c->gpr[3], out = rd32(o + 0xA0), cap = rd32(o + 0xA4);
    const std::string dir = path_at(rd32(o + 4)) + "/";
    if (rd32(o + 0x84) != 3) { wr32(o + 0xB0, 9); return; }
    if (s_lists++ < 2) { wr32(o + 0xB0, 4); return; }           // the volume's index isn't read yet
    struct E { uint32_t type, stored, whole; };
    std::map<std::string, E> there = {{".", {3, 0, 0}}, {"..", {3, 0, 0}}};
    for (const auto& f : s_volume) {
        if (f.first.compare(0, dir.size(), dir) != 0) continue;
        const std::string rest = f.first.substr(dir.size());
        const size_t sl = rest.find('/');
        if (sl == std::string::npos) there[rest] = {1, (uint32_t)f.second.size(), s_unpacked[f.first]}; else there[rest.substr(0, sl)] = {3, 0, 0};
    }
    uint32_t n = 0;
    for (const auto& e : there) {
        if (out && n < cap) {
            const uint32_t a = out + n * 0x40;
            memset(vm_base + a, 0, 0x40);
            wr32(a, e.second.type); wr32(a + 4, e.second.stored); wr32(a + 8, e.second.whole);
            strncpy((char*)vm_base + a + 0xC, e.first.c_str(), 51);
        }
        n++;
    }
    wr32(o + 0xB0, 0); wr32(o + 0xC0, 0); wr32(o + 0xC4, n);
}
static void fo_run(ppu_context*) { g_trampoline_fn = run_list; }
// load(result, path, 0, {buffer, capacity}, range, 0)
static void load(ppu_context* c)
{
    const uint32_t res = (uint32_t)c->gpr[3], desc = (uint32_t)c->gpr[6];
    const std::string p = path_at((uint32_t)c->gpr[4]);
    s_loads++;
    device_opens((uint32_t)c->gpr[1] - 0x200, (uint32_t)c->gpr[1] - 0x400);          // its file object is on its own stack
    auto f = s_volume.find(p);
    if (f == s_volume.end() || f->second.size() > rd32(desc + 4)) { wr32(res, 2); return; }
    memcpy(vm_base + rd32(desc), f->second.data(), f->second.size());
    wr32(res, 0); wr32(res + 0x10, 0); wr32(res + 0x14, (uint32_t)f->second.size());
}
static void unpack(ppu_context* c)
{
    const uint32_t to = (uint32_t)c->gpr[4], from = (uint32_t)c->gpr[5], n = 0u - __builtin_bswap32(rd32(from + 4));
    if (c->gpr[2] != UTOC || c->gpr[6] != 1) s_bad++;
    for (uint32_t i = 0; i < n; i++) vm_base[to + i] = (uint8_t)~vm_base[from + 8 + i];
    wr32((uint32_t)c->gpr[3], 1);
    s_packed++;
}
static void unpack_end(ppu_context* c) { if (rd32((uint32_t)c->gpr[3]) != 1) s_bad++; }
static void not_called(ppu_context*) { printf("  a function the reader has no business with was called\n"); s_bad++; }

// ---- the made-up executable ----------------------------------------------------------------------------------------
static uint32_t s_at;
static void op(uint32_t w) { wr32(s_at, w); s_at += 4; }
static void bl(uint32_t to) { op(0x48000001u | ((to - s_at) & 0x03FFFFFCu)); }
static const uint32_t kBlr = 0x4E800020u, kFrame = 0xF821FF81u;                     // blr; stdu r1,-0x80(r1)
static void name_and_vtable(const char* name, uint32_t at, uint32_t vt)
{
    strcpy((char*)vm_base + at, name);
    const uint32_t ti = (at + 0x80) & ~3u;                                                  // {its own vtable, the name}
    wr32(ti, 0); wr32(ti + 4, at);
    wr32(vt - 4, 0); wr32(vt, ti);
}
static uint32_t s_opds;
static uint32_t opd(uint32_t code, uint32_t toc) { const uint32_t a = OPDS + 8 * s_opds++; wr32(a, code); wr32(a + 4, toc); return a; }
static void add(uint32_t code, Fn f)
{
    lifted(code, f);
    ppu_register_function(code, f);
    if (rd32(code) == 0) wr32(code, kBlr);
}
static void make_program(bool whole)
{
    name_and_vtable("N6PDISTD10FileObjectE", NAMES + 1, FO_VT);
    wr32(FO_VT + 4, opd(D, TOC));
    s_at = C;                                                                       // the constructor sets the vtable: lis, addi, stw 0(r3)
    op(0x3D200000u | ((FO_VT + 4 + 0x8000) >> 16)); op(0x39290000u | ((FO_VT + 4) & 0xFFFF)); op(0x91230000u); op(kBlr);
    s_at = S;                                                                       // stat
    op(kFrame); bl(X); bl(C); bl(O); op(0x2C030000u); op(0x38000004u); op(0x90030084u); bl(R); bl(CL); bl(D); op(kBlr);
    s_at = L;                                                                       // load
    op(kFrame); bl(X); bl(C); bl(O); op(0x38000000u); op(0x90030084u); bl(A);
    for (uint32_t d = 0x74; d <= 0x80; d += 4) op(0x913F0000u | d);                 // stw r9, d(r31)
    bl(R); bl(CL); op(kBlr);
    s_at = T1;                                                                      // one that tests for the packed mark, unpacks, ends it
    op(kFrame); op(0x7C00042Cu); op(0x3D20FFF7u); op(0x6129EEC5u); op(0x38C00001u); bl(U); bl(UE); op(kBlr);
    opd(UE, UTOC);
    name_and_vtable("N6PDIPS321FileDevicePFSGameDataE", NAMES + 0x201, DEV_VT);
    for (uint32_t k = 0; k < 64; k++) wr32(DEV_VT + 4 + 4 * k, opd(A, TOC));
    wr32(DEV_VT + 4 + 4 * 34, opd(DEV_OPEN, TOC)); wr32(DEV_VT + 4 + 4 * 46, opd(DEV_COPY, TOC)); wr32(DEV_VT + 4 + 4 * 60, opd(DEV_ASK, TOC));
    s_at = DEV_OPEN; op(0x81630000u | 46 * 4); op(0x7D6903A6u); op(0x4E800421u); op(kBlr);      // lwz r11, slot(r3); mtctr; bctrl
    s_at = DEV_COPY; op(0x81630000u | 60 * 4); op(0x7D6903A6u); op(0x4E800421u); op(kBlr);
    if (!whole) wr32(S + 20, 0x38000005u);                                          // "none": stat asks for something else
    add(X, not_called); add(C, fo_ctor); add(O, fo_open); add(R, fo_run); add(CL, fo_close); add(D, fo_dtor); add(S, not_called); add(L, load); add(A, not_called);
    add(U, unpack); add(UE, unpack_end); add(T1, not_called); add(DEV_OPEN, dev_open); add(DEV_COPY, not_called); add(DEV_ASK, dev_ask);
}

// ---- the game: it has the tables in memory and asks for rows --------------------------------------------------------
static std::map<std::string, uint32_t> s_tables;
static uint32_t in_memory(const std::string& name)
{
    uint32_t& t = s_tables[name];
    if (t) return t;
    Bytes f = s_volume["/specdb/GT5_T/" + name + ".dbt"];
    if (f.size() > 8 && f[0] == 0xC5) { f.erase(f.begin(), f.begin() + 8); for (uint8_t& b : f) b = (uint8_t)~b; }
    const uint32_t d = (uint32_t)(uintptr_t)sys_heap_malloc(0, (uint32_t)f.size());
    memcpy(vm_base + d, f.data(), f.size());
    t = (uint32_t)(uintptr_t)sys_heap_malloc(0, 16);
    wr32(t + 4, d);
    return t;
}
static Bytes row(const std::string& name, uint32_t id, const Bytes& own, bool by_index = false, uint32_t index = 0)
{
    const uint32_t t = in_memory(name), b = (uint32_t)(uintptr_t)sys_heap_malloc(0, 256);
    memcpy(vm_base + b, own.data(), own.size());
    ppu_context c;
    memset(&c, 0, sizeof c);
    c.gpr[3] = own.size();
    if (by_index) gt5_hook_specdb_row_index(&c, t, index, b, 0); else gt5_hook_specdb_row_id(&c, t, id, b, 0);
    return Bytes(vm_base + b, vm_base + b + own.size());
}
static bool wait_for(const std::function<bool()>& f, int ms = 20000)
{
    for (int i = 0; i < ms / 10; i++) { if (f()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
    return f();
}
static double ms_since(std::chrono::steady_clock::time_point t) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); }
static void start() { for (auto f : s_loaded) f(); }
static bool ended(const char* p) { const std::string s = text_of(p); const size_t n = s.rfind("# Made from the game's files: files "); return n != std::string::npos && s.back() == '\n'; }
static const char* const kLists[] = {"mods/car_codes.txt", "mods/car_colours.txt", "mods/car_facts.txt", "mods/car_sounds.txt"};

static void lists()
{
    for (const char* p : kLists) { std::error_code ec; fs::remove(p, ec); }
    start();
    const auto t0 = std::chrono::steady_clock::now();
    const Bytes own = engine(kCars[0]);
    check("no mod: the game's first row comes back as it is, and it waits for nothing", row("ENGINE", 200, own) == own && ms_since(t0) < 200);
    check("the lists are written meanwhile", wait_for([] { return ended("mods/car_sounds.txt"); }));
    bool all = true;
    for (const char* p : kLists) all = all && ended(p);
    check("each ends with the line that says which game files it is from", all);
    const std::string facts = text_of("mods/car_facts.txt");
    check("car_facts.txt: a car with its name, maker and figures", facts.find("trueno_gt_apex_83\t100\tToyota SPRINTER TRUENO GT-APEX (AE86) '83\tSPRINTER TRUENO GT-APEX (AE86) '83\tToyota\t1983\t10\t1000000\t"
                                                                              "130\t15.20\t7000\t940\tFR\t501\t1587cc\tL4\tDOHC\tNA\t") != std::string::npos);
    check("car_codes.txt, car_sounds.txt, car_labels.txt", text_of("mods/car_codes.txt").find("enzo_ferrari_02\t121\n") != std::string::npos &&
              text_of("mods/car_sounds.txt").find("00040001\t503\t5000\t_500_f_68\n") != std::string::npos && text_of("mods/car_labels.txt").find("levin_bzr_98\n") != std::string::npos);
}
static void again()
{
    bool all = true;
    for (const char* p : kLists) all = all && ended(p);
    check("the lists of the start before are there", all);
    start();
    const Bytes own = engine(kCars[0]);
    row("ENGINE", 200, own);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    check("the same game files: the lists are this game's, nothing is read", s_loads == 0 && s_lists == 0);
    char a[640], b[640];
    check("the line of the game's files", gt5_volread_files_line(a, sizeof a) > 0 && strncmp(a, "files 9 ", 8) == 0);
    unsigned long long el, et, vl, vt;
    char mods[256] = "";
    check("five parts: sizes, times, no game mod", sscanf(a, "files %llu %llu %llu %llu %255s", &el, &et, &vl, &vt, mods) == 5 && el == 9 && vl == 21 && !strcmp(mods, "-"));
    // 100 ns since 1601: between 2020 and 2100
    check("its times as Windows counts them", et > 132223104000000000ull && et < 157469184000000000ull);
    fs::create_directories("hdd0/game/BCES00569/USRDIR"); fs::create_directories("hdd0/game/AAAA00001/USRDIR"); fs::create_directories("hdd0/game/ZZZZ00001");
    std::ofstream("hdd0/game/BCES00569/USRDIR/mod_installed.txt", std::ios::binary) << "four";
    std::ofstream("hdd0/game/AAAA00001/USRDIR/mod_installed.txt", std::ios::binary) << "seven77";
    gt5_volread_files_line(b, sizeof b);
    check("installed game mods are in it, by name", strstr(b, " AAAA00001:7:") && strstr(b, ",BCES00569:4:") && strncmp(a, b, strlen(a) - 1) == 0);
    fs::remove_all("hdd0");
#ifdef _WIN32
    check("things made from these files: only the same line", gt5_volread_same_files(a) == 1 && gt5_volread_same_files("files 9 1 21 1 -") == 0);
#else
    check("things made on a Windows PC from the same disc fit, those of another disc don't", gt5_volread_same_files(a) == 1 && gt5_volread_same_files("files 8 1 21 1 -") == 1 && gt5_volread_same_files("files 9 1 22 1 -") == 0);
#endif
}
static void swap()
{
    check("scripts/engine_swap.py has made the mod", fs::exists("mods/engine-swap/mod.json"));
    start();
    check("nothing is read before the game asks for a row", s_loads == 0);
    const Bytes own = engine(kCars[0]), other = engine(kCars[1]);
    const Bytes got = row("ENGINE", 200, own);
    check("the first row the game asks for waits for the database", s_loads > 10);
    check("the Trueno's engine is the Levin's, every byte of it", got == other && got != own);
    check("and so it is by index", row("ENGINE", 0, own, true, 0) == other);
    check("the Levin keeps its own", row("ENGINE", 201, other) == other);
    Bytes box = gear(kCars[1], 0);
    for (int i = 41; i < 45; i++) box[i] = gear(kCars[0], 0)[i];                     // (what belongs to the shop's part stays)
    check("its gearbox too, and the shop's for it", row("GEAR", 500, gear(kCars[0], 0)) == box && row("GEAR", 501, gear(kCars[0], 1)) != gear(kCars[0], 1));
    const Bytes c2 = row("CHASSIS", 302, chassis(kCars[2]));
    printf("  the Fiat with the Enzo's engine: %d kg, %d %% in front\n", c2[6] << 8 | c2[7], c2[34]);
    check("the Fiat has the Enzo's engine and its weight", row("ENGINE", 202, engine(kCars[2])) == engine(kCars[3]) && (c2[6] << 8 | c2[7]) > 650);
    check("a car without a swap is as it was", row("CHASSIS", 303, chassis(kCars[3])) == chassis(kCars[3]));
    std::vector<std::thread> t;
    std::atomic<int> wrong{0};
    for (int k = 0; k < 4; k++) t.emplace_back([&] { for (int i = 0; i < 2000; i++) if (row("ENGINE", 200, own) != other) wrong++; });
    for (auto& x : t) x.join();
    check("four threads that ask for it at once all get it", wrong == 0);
    check("the packed files were unpacked", s_packed > 8);
    check("not one file was copied to the hard disk for it", s_installs == 0 && s_asked == 0);
    ppu_context g;
    memset(&g, 0, sizeof g);
    device_opens(DEVICE + 0x100, 0x01700000);
    check("the game's own files still are, when it says so", s_asked == 1 && s_installs == 1);
}
static void grip()
{
#ifdef _WIN32
    _putenv_s("GT5_GRIP_SPORTS", "150");
#else
    setenv("GT5_GRIP_SPORTS", "150", 1);
#endif
    gt5_ppu_hook_note("race_enter", 1, 1);
    start();
    const Bytes s1 = tyres(100), r1 = tyres(120);
    check("before a race the tyres are the game's", row("TIRECOMPOUND", 1, s1) == s1 && s_loads > 10);
    const uint32_t org = 0x01600000, race = org + 0x1000, data = org + 0x1100;
    wr32(org + 0xA6C, race); wr32(race + 4, data);
    ppu_context c;
    memset(&c, 0, sizeof c);
    c.gpr[3] = org;
    gt5_grip_race_enter(&c);                                                        // a race
    check("in a race sports tyres have half as much grip again, racing tyres their own", row("TIRECOMPOUND", 1, s1) == tyres(150) && row("TIRECOMPOUND", 2, r1) == r1);
    put16(vm_base + data + 4, 1);
    gt5_grip_race_enter(&c);                                                        // a time trial
    check("in a time trial the game's", row("TIRECOMPOUND", 1, s1) == s1);
}
static void none()
{
    start();
    const Bytes own = engine(kCars[0]);
    const auto t0 = std::chrono::steady_clock::now();
    check("its functions aren't found: the rows are the game's, at once, and nothing is called", row("ENGINE", 200, own) == own && row("ENGINE", 200, own) == own && ms_since(t0) < 3000 && s_loads == 0 && s_lists == 0);
}

static uint64_t be(const uint8_t* p, int n) { uint64_t v = 0; while (n--) v = v << 8 | *p++; return v; }
// A game's own program: every address a branch goes to is taken as a function's start, as the lifter does; nothing of it runs.
static int find(const char* elf)
{
    const std::string f = text_of(elf);
    const uint8_t* d = (const uint8_t*)f.data();
    if (f.size() < 0x1000) { printf("no executable: %s\n", elf); return 1; }
    const uint64_t ph = be(d + 0x20, 8);
    uint32_t code_lo = 0, code_hi = 0;
    for (uint64_t i = 0, n = be(d + 0x38, 2); i < n; i++) {
        const uint8_t* p = d + ph + i * be(d + 0x36, 2);
        const uint64_t off = be(p + 8, 8), va = be(p + 16, 8), sz = be(p + 32, 8);
        if (be(p, 4) != 1 || va + sz > 0x02000000 || off + sz > f.size()) continue;
        memcpy(vm_base + va, d + off, sz);
        if (be(p + 4, 4) & 1) { code_lo = (uint32_t)va; code_hi = (uint32_t)(va + sz); }
    }
    std::map<uint32_t, bool> starts;
    for (uint32_t a = code_lo; a + 4 <= code_hi; a += 4) {
        const uint32_t w = rd32(a);
        if ((w & 0xFFFF0000u) == 0xF8210000u) starts[a] = true;                     // stdu r1: a frame
        if ((w & 0xFC000003u) != 0x48000001u) continue;
        int32_t o = (int32_t)(w & 0x03FFFFFC);
        if (o & 0x02000000) o -= 0x04000000;
        const uint32_t t = a + (uint32_t)o;
        if (t >= code_lo && t < code_hi) starts[t] = true;
    }
    for (uint32_t a = 0x01000000; a + 8 <= 0x02000000; a += 4) {                     // functions only a descriptor names
        const uint32_t c = rd32(a), t = rd32(a + 4);
        if (c >= code_lo && c < code_hi && !(c & 3) && t >= 0x01000000 && t < 0x02000000 && !(t & 3)) starts[c] = true;
    }
    // A start found by its frame lies a few instructions behind the real one: dropped where one of the others is just before it.
    for (auto it = starts.begin(); it != starts.end();) {
        auto before = it;
        const bool drop = it != starts.begin() && (--before)->first + 0x20 >= it->first && (rd32(it->first) & 0xFFFF0000u) == 0xF8210000u;
        it = drop ? starts.erase(it) : std::next(it);
    }
    for (const auto& s : starts) lifted(s.first, not_called);
    printf("%s: code 0x%08X to 0x%08X, %zu starts\n", elf, code_lo, code_hi, starts.size());
    return 0;
}
int main(int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string what = argc == 3 ? argv[1] : argc == 2 ? "find" : "none";
    vm_base = (uint8_t*)calloc(1, 0x08000000);
    if (!vm_base) { printf("no memory for the game's address space\n"); return 1; }
    if (what == "find") {
        if (find(argv[argc - 1])) return 1;
        s_no_threads = true;                                                        // both searches come before its thread: no further than that
        const int r = gt5_volread_specdb([](const char*, const unsigned char*, unsigned) {}, 0);
        check("the game's file functions and its install check are found", r == -5);
        printf("%s\n", s_bad ? "FAILED" : "all ok");
        return s_bad != 0;
    }
    make_volume();
    make_program(what != "none");
    const fs::path dir = argc == 3 ? fs::path(argv[2]) : fs::temp_directory_path() / ("gt5 volread " + std::to_string(std::chrono::system_clock::now().time_since_epoch().count()));
    const fs::path home = fs::current_path();
    fs::create_directories(dir / "mods" / "engine-swap");
    fs::current_path(dir);
    if (what == "none") std::ofstream("mods/engine-swap/mod.json") << "{\"name\": \"engine-swap\", \"default\": true, \"cars\": {\"trueno_gt_apex_83\": {\"engine\": \"levin_bzr_98\"}}}\n";
    fs::create_directories("input"); fs::create_directories("vfs/PS3_GAME/USRDIR");
    if (!fs::exists("input/EBOOT.elf")) std::ofstream("input/EBOOT.elf", std::ios::binary) << "made up\n\n";
    if (!fs::exists("vfs/PS3_GAME/USRDIR/GT.VOL")) std::ofstream("vfs/PS3_GAME/USRDIR/GT.VOL", std::ios::binary) << "made up, and no more\n";
    gt5_ppu_hook_note("specdb_row_id", 1, 1); gt5_ppu_hook_note("specdb_row_index", 1, 1);
    if (what == "lists") lists(); else if (what == "again") again(); else if (what == "swap") swap(); else if (what == "grip") grip(); else if (what == "none") none(); else return 1;
    std::error_code ec;
    fs::current_path(home, ec);
    if (what == "none") fs::remove_all(dir, ec);
    check("the reader's thread has ended and given its memory back", wait_for([] { return s_threads == 0; }));
    printf("%s\n", s_bad ? "FAILED" : "all ok");
    return s_bad != 0;                                                              // (an ordinary end: nothing may hold it up)
}
