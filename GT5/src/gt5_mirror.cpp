// The rear-view mirror on slow processors (research: wip_v0102\detail\race\NOTES_mirror_env_shadow.md).
// Written from the game's code alone: never seen working in a race when it was released (v0.1.186).
//
// The rear-view mirror pass in a race: off (PS3_NO_MIRROR=1) or drawn at most 60/N times a second
// (PS3_MIRROR_RATE=N, 1 = every time = the game). Europe 1.00 addresses in the comments; every place is found by
// code shape / RTTI name at load (tools/mir_static_check.py found the same shapes in all five executables).
//
// What the game does (verified in the disassembly, see NOTES_mirror_env_shadow.md section M):
//   GTFramework::Organizer::Impl slot 24 (0x00181360) and slot 20 (0x0018157C) call the view draw 0x0018083C with
//   r3 = this; it loads the render view RV = *(this + 0xA0) (0xA4 on Asia 2.01, EU 2.11, EU 2.17) and passes it as
//   r8 to 0x00D8D2F0, which calls the per-view render 0x004AB1A8 with r3 = RV. There, after the env map
//   (0x004AB71C), `lbz r0,0xF4(r26)` (0x004AB768) decides: non-zero -> the mirror pass 0x004AA4FC (pass type 4,
//   GTRender MirrorCameraAdapter), zero -> 0x0095A8C0(gfx, 0) instead. The mirror pass is a direct call, so the
//   descriptor trick cannot reach it; the byte can be cleared around the organizer call instead.
//   Slot 24 also has a this-adjusting thunk in Organizer::Impl's second vtable group (vtable 0x017A3ABC slot 6,
//   descriptor 0x01800430, code 0x00D8DC54 `addi r3,r3,-0x6C; b 0x00181360`; the same shape in all five
//   executables: tools/mir_thunk_check.txt). A call through the base-class pointer arrives there, not at the
//   primary descriptor (the lesson of the environment push, detail\env\NOTES.md section 3), so all three
//   descriptors are wrapped; which one a race uses is NOT verified (the probe line names it).
//   No store to RV+0xF4 exists inside that call chain (only 0x004AA290 clears it, from the reset 0x004ABA60), so
//   a value written before the call is what the gate reads. NOT verified: what sets RV+0xF4 to 1 (a probe must
//   log it, see the NOTES), and that the mirror's picture keeps the last image when the pass is skipped.
//
//   noDispBackMirror (script native 0x00078864) stores a byte at CameraOnboard + 0x37C (cmd 0x13 handler
//   0x005083F8); the view-flag switch 0x005222C4 (called from CameraOnboard slot 29, 0x00527F78, with r3 = this)
//   then leaves DRAW_BACKMIRROR (0x10, name table 0x017928F0) out of the view's flags (0x005223B4). That is the
//   game's own "no mirror" (the HUD mirror is not drawn: INFERRED from the flag name, not followed to the HUD
//   code). gt5_cockpit.cpp already wraps CameraOnboard's update (its onboard_update, found by the 0x330 memcpy
//   shape): a Python copy of its shape test picks slot 29 (descriptor 0x0181B828, code 0x00527F78) on all five
//   executables, and that code reaches the switch (tools/mir_cockpit_slot.txt) -- so this file does not wrap a
//   CameraOnboard slot itself; gt5_cockpit's onboard_update calls race_mirror_onboard_enter/leave (two lines to add
//   there).
//
// v0.1.190, after a player's report (5 Dec, Europe 2.11: the mirror stayed on with PS3_NO_MIRROR=1 although the
// log named the gate): the pass itself is wrapped at build time where its lifted text is pinned
// (src/native/ppu_natives.txt, wrap:mirror_pass: Europe 1.00 0x004AA4FC, Europe 2.11 0x0042891C; on 2.11 the pass
// sits between two helper calls, 0x0085C108 / 0x0085C110, and the old log named the first helper as the pass).
// gt5_pre_mirror_pass at the end of this file leaves the pass out and, for "off", makes the call the game makes
// itself when the byte is zero (`mr r3,r31; li r4,0; bl 0x0095A8C0`, 0x004AB788; 0x008D7494 on 2.11). A direct call
// cannot miss, whichever way the organizer is reached. Once the wrap has been seen running, the organizer
// wrappers below leave the byte alone; in a build without the pinned line they take over after 180 mirror frames.
//
// Settings: PS3_NO_MIRROR (0/1), PS3_MIRROR_RATE (1..8). GT5_MIRROR_PROBE=1: a line per second with the render
// view, its +0xF4 byte, the onboard +0x37C byte and how many mirror passes ran / were left out.

#include <chrono>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ppu_context.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*));
extern "C" PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
extern "C" double gt5_setting_float(const char* key, double if_unset);
extern "C" void gt5_settings_on_change(const char* key,
                                       void (*fn)(const char* key, const char* old_value, const char* new_value, void* user),
                                       void* user);
struct gt5_func_entry {
    uint64_t addr;
    void (*func)(ppu_context*);
    const char* name;
};
extern "C" const gt5_func_entry function_table[];
extern "C" const uint64_t function_table_count;

namespace {

const uint32_t kImageLo = 0x00010000;
const uint32_t kImageHi = 0x02000000;

uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
void wr32(uint32_t ea, uint32_t v) { v = __builtin_bswap32(v); memcpy(vm_base + ea, &v, 4); }
uint8_t rd8(uint32_t ea) { return vm_base[ea]; }
void wr8(uint32_t ea, uint8_t v) { vm_base[ea] = v; }
bool in_image(uint32_t ea) { return ea >= kImageLo && ea < kImageHi && !(ea & 3); }
// A guest data pointer worth reading through (main memory; the game's heap objects live above the image).
bool data_ptr(uint32_t ea) { return ea >= kImageLo && ea < 0x40000000u && !(ea & 3); }

uint32_t find_word(uint32_t value, uint32_t from)
{
    const uint32_t be = __builtin_bswap32(value);
    for (uint32_t ea = (from + 3) & ~3u; ea < kImageHi; ea += 4) {
        uint32_t w;
        memcpy(&w, vm_base + ea, 4);
        if (w == be) return ea;
    }
    return 0;
}

// As gt5_carlod.cpp's find_vtables.
int find_vtables(const char* name, uint32_t* out, int max)
{
    const size_t len = strlen(name) + 1;
    const unsigned char* lo = vm_base + kImageLo;
    const unsigned char* hi = vm_base + kImageHi;
    int n = 0;
    for (const unsigned char* p = lo; p + len <= hi; p++) {
        p = (const unsigned char*)memchr(p, name[0], (size_t)(hi - p));
        if (!p || p + len > hi) break;
        if (memcmp(p, name, len) != 0) continue;
        const uint32_t name_ea = (uint32_t)(p - vm_base);
        for (uint32_t h = find_word(name_ea, kImageLo); h; h = find_word(name_ea, h + 4)) {
            const uint32_t ti = h - 4;
            if (!rd32(ti)) continue;
            for (uint32_t v = find_word(ti, kImageLo); v; v = find_word(ti, v + 4))
                if (rd32(v - 4) == 0 && n < max) out[n++] = v - 4;
        }
    }
    return n;
}

int count_words(uint32_t value)
{
    int n = 0;
    for (uint32_t ea = find_word(value, kImageLo); ea; ea = find_word(value, ea + 4)) n++;
    return n;
}

// The target of "bl" at ea (0 if it isn't one); a TOC-switching stub (std r2,0x28(r1); addis r2; addi r2; b X)
// is followed to X.
uint32_t call_target(uint32_t ea)
{
    const uint32_t w = rd32(ea);
    if ((w & 0xFC000003u) != 0x48000001u) return 0;
    int32_t off = (int32_t)(w & 0x03FFFFFCu);
    if (off & 0x02000000) off -= 0x04000000;
    uint32_t t = ea + off;
    if (in_image(t) && rd32(t) == 0xF8410028u && (rd32(t + 4) >> 16) == 0x3C42u) {
        const uint32_t b = rd32(t + 12);
        if ((b & 0xFC000003u) == 0x48000000u) {
            int32_t o2 = (int32_t)(b & 0x03FFFFFCu);
            if (o2 & 0x02000000) o2 -= 0x04000000;
            t = t + 12 + o2;
        }
    }
    return t;
}

void (*lifted(uint32_t code))(ppu_context*)
{
    for (uint64_t f = 0; f < function_table_count; f++)
        if (function_table[f].addr == code) return function_table[f].func;
    return nullptr;
}

void drain(ppu_context* ctx)
{
    while (g_trampoline_fn) {
        void (*tf)(void*) = g_trampoline_fn;
        g_trampoline_fn = nullptr;
        tf(ctx);
    }
}

double now_s()
{
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// ---- found at load ---------------------------------------------------------------------------------------------
uint32_t s_gate_off;        // RV byte the per-view render tests before the mirror pass (0xF4), 0 = not found
uint32_t s_gate_at;         // where (0x004AB768)
uint32_t s_mirror_pass;     // the mirror pass (0x004AA4FC; 0x0042891C on Europe 2.11)
uint32_t s_pass_ret;        // where its one call returns to (0x004AB784)
void (*s_else_fn)(ppu_context*);   // what the per-view render calls instead when the byte is zero (the stub, if any)
uint32_t s_else_ret;        // that call's return address (0x004AB794)
uint32_t s_env_site;        // the per-view render's call of the env map (0x004AB71C)
uint32_t s_rv_off;          // Organizer::Impl -> render view (0xA0 / 0xA4), 0 = not found
enum { kOrg = 3 };          // slot 24, slot 20, slot 24's thunk
uint32_t s_org_opd[kOrg];   // descriptors (0 = not wrapped): 0x01800438, 0x01800440, 0x01800430
void (*s_org_fn[kOrg])(ppu_context*);
int32_t s_org_adj[kOrg];    // the Organizer = r3 + adj (0 at the primary slots, -0x6C at the thunk)
long s_org_calls[kOrg];     // probe: which descriptor the race really calls
uint32_t s_onboard_off;     // CameraOnboard byte noDispBackMirror sets (0x37C), 0 = not found

// ---- settings and state ----------------------------------------------------------------------------------------
volatile bool s_no_mirror;
volatile int s_rate = 1;
bool s_wrapped;
bool s_probe;
double s_last_pass;          // when the last mirror pass was let through
long s_n_run, s_n_skip;      // probe counts
thread_local int t_depth;
volatile bool s_pass_live;   // gt5_pre_mirror_pass has run: the pass is wrapped in this build and decides alone
enum { kOrgWait = 180 };     // mirror frames the organizer wrappers wait to see that
int s_org_wait;

// The per-view render: the one function that calls DynamicEnvMapRender's slot 0 (0x004AB71C, through a stub on
// 1.00, a plain bl on 2.1x). After that call: lbz r0,D(rA); (one) ; cmpwi cr7,r0,0; beq cr7; ...; bl mirror pass.
bool find_gate()
{
    uint32_t vts[4];
    if (find_vtables("N8PDIScene19DynamicEnvMapRenderE", vts, 4) != 1) return false;
    const uint32_t env_code = rd32(rd32(vts[0] + 8));
    if (!in_image(env_code)) return false;
    uint32_t site = 0;
    int sites = 0;
    for (uint32_t ea = kImageLo; ea < kImageHi; ea += 4)
        if (call_target(ea) == env_code) { site = ea; sites++; }
    if (sites != 1) return false;
    s_env_site = site;
    for (uint32_t a = site + 4; a < site + 4 * 48; a += 4) {
        const uint32_t x = rd32(a);
        if ((x & 0xFFE00000u) != 0x88000000u || rd32(a + 8) != 0x2F800000u || (rd32(a + 12) & 0xFFFF0000u) != 0x419E0000u)
            continue;
        // The branch for a zero byte starts at z; the calls before it belong to the mirror. Europe 2.11 brackets
        // the pass with two helper calls (the second is also the call right before the gate): the pass is the
        // last call that is not that helper.
        const uint32_t z = a + 12 + (uint32_t)(int32_t)(int16_t)(rd32(a + 12) & 0xFFFC);
        const bool z_ok = z > a + 16 && z <= a + 16 + 4 * 16;
        const uint32_t end = z_ok ? z : a + 16 + 4 * 6;
        const uint32_t before = call_target(a - 4);
        uint32_t pass = 0, pass_at = 0;
        for (uint32_t b = a + 16; b < end; b += 4) {
            const uint32_t t = call_target(b);
            if (t && t != before) { pass = t; pass_at = b; }
        }
        if (!pass) continue;
        s_gate_off = x & 0xFFFF;
        s_gate_at = a;
        s_mirror_pass = pass;
        s_pass_ret = pass_at + 4;
        if (z_ok && rd32(z) == 0x7FE3FB78u && rd32(z + 4) == 0x38800000u) {   // mr r3,r31; li r4,0; bl X
            const uint32_t w = rd32(z + 8);
            if ((w & 0xFC000003u) == 0x48000001u) {
                int32_t off = (int32_t)(w & 0x03FFFFFCu);
                if (off & 0x02000000) off -= 0x04000000;
                s_else_fn = lifted(z + 8 + (uint32_t)off);   // the TOC stub itself where there is one: it sets r2
                s_else_ret = z + 12;
            }
        }
        return s_gate_off >= 0x40 && s_gate_off < 0x400;
    }
    return false;
}

// Does the function at f (its first 0x1000 instructions) call into the function that holds `inside` (a call
// target at most 0x2000 bytes below it with no blr between)? 0x00D8D2F0 -> 0x004AB1A8 (holds 0x004AB71C).
bool calls_into(uint32_t f, uint32_t inside)
{
    for (uint32_t i = 0; i < 0x1000; i++) {
        const uint32_t t = call_target(f + 4 * i);
        if (!t || t > inside || inside - t >= 0x2000) continue;
        bool blr = false;
        for (uint32_t ea = t; ea < inside && !blr; ea += 4) blr = rd32(ea) == 0x4E800020u;
        if (!blr) return true;
    }
    return false;
}

// Organizer::Impl slot `slot`: the view draw it calls holds `lwz r31,OFF(rZ)` and, within 24 instructions,
// `rldicl r8,r31,0,32` (the render view as the 6th argument) and then a call of the function that calls the
// per-view render (0x00180F08 / 0x00180F48 / 0x00180F78 -> 0x00D8D2F0). OFF, or 0.
uint32_t rv_offset_via(uint32_t slot_code)
{
    for (uint32_t i = 0; i < 640; i++) {
        const uint32_t f1 = call_target(slot_code + 4 * i);
        if (!f1 || !in_image(f1)) continue;
        for (uint32_t j = 0; j < 1400; j++) {
            const uint32_t a = f1 + 4 * j;
            const uint32_t x = rd32(a);
            if ((x & 0xFFE00000u) != 0x83E00000u) continue;            // lwz r31,OFF(rZ)
            for (uint32_t k = 1; k < 24; k++) {
                if (rd32(a + 4 * k) != 0x7BE80020u) continue;          // rldicl r8,r31,0,32
                for (uint32_t c = k + 1; c < k + 24; c++) {
                    const uint32_t f2 = call_target(a + 4 * c);
                    if (!f2) continue;
                    if (in_image(f2) && calls_into(f2, s_env_site)) return x & 0xFFFF;
                    break;
                }
            }
        }
    }
    return 0;
}

// The camera's view-flag switch: lbz r0,D(r3); cmpwi cr7,r0,0; bne cr7; ori rX,rY,0x14 (0x005223B4) -> D.
uint32_t find_onboard_off()
{
    uint32_t found = 0;
    int n = 0;
    for (uint32_t ea = kImageLo; ea + 16 < kImageHi; ea += 4) {
        if ((rd32(ea) & 0xFFFF0000u) != 0x88030000u || rd32(ea + 4) != 0x2F800000u) continue;
        if ((rd32(ea + 8) & 0xFFFF0000u) != 0x409E0000u || (rd32(ea + 12) & 0xFC00FFFFu) != 0x60000014u) continue;
        found = rd32(ea) & 0xFFFF;
        n++;
    }
    return n == 1 ? found : 0;
}

// ---- the wrappers ----------------------------------------------------------------------------------------------
// Is this mirror pass to be left out? (Called once per organizer view draw.)
bool mirror_skip_now()
{
    if (s_no_mirror) return true;
    const int rate = s_rate;
    if (rate <= 1) return false;
    const double t = now_s();
    // At most 60/rate passes a second; 0.8 of the interval so a 30 fps game at rate 2 still draws every 2nd frame.
    if (t - s_last_pass >= 0.8 * rate / 60.0) { s_last_pass = t; return false; }
    return true;
}

void probe_line(uint32_t self, uint32_t rv)
{
    static double s_next;
    const double t = now_s();
    if (t < s_next) return;
    s_next = t + 1.0;
    fprintf(stderr, "[mirror-probe] organizer 0x%08X render view 0x%08X +0x%X=%u | passes run %ld, left out %ld |"
                    " calls via slot 24 %ld, slot 20 %ld, thunk %ld\n",
            self, rv, s_gate_off, rv ? rd8(rv + s_gate_off) : 0u, s_n_run, s_n_skip, s_org_calls[0], s_org_calls[1],
            s_org_calls[2]);
    s_n_run = s_n_skip = 0;
    s_org_calls[0] = s_org_calls[1] = s_org_calls[2] = 0;
}

void org_draw(int i, ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3] + (uint32_t)s_org_adj[i];
    s_org_calls[i]++;
    uint32_t rv = 0, gate = 0;
    uint8_t was = 0;
    const bool outer = t_depth == 0;
    if (outer && data_ptr(self)) {
        rv = rd32(self + s_rv_off);
        if (data_ptr(rv)) {
            gate = rv + s_gate_off;
            was = rd8(gate);
            if (s_probe) probe_line(self, rv);
            if (was) {
                if (s_pass_live) {
                    // gt5_pre_mirror_pass decides (and counts)
                } else if (s_org_wait < kOrgWait) {
                    // The first mirror frames go through untouched: if the pass is wrapped in this build, it shows.
                    if (++s_org_wait == kOrgWait && (s_no_mirror || s_rate > 1))
                        fprintf(stderr, "[mirror] the mirror pass isn't wrapped in this build: using the view's own"
                                        " switch (+0x%X)\n", s_gate_off);
                } else if (mirror_skip_now()) { wr8(gate, 0); s_n_skip++; }
                else s_n_run++;
            }
        }
    }
    t_depth++;
    s_org_fn[i](ctx);
    drain(ctx);
    t_depth--;
    // The game's value back, unless the game wrote one meanwhile (none of its stores is inside this call: see
    // the head comment; this guards against the unknown setter running on another thread).
    if (gate && was && rd8(gate) == 0) wr8(gate, was);
}

template <int I>
void org_draw_n(ppu_context* ctx) { org_draw(I, ctx); }
void (*const kOrgWrap[kOrg])(ppu_context*) = {org_draw_n<0>, org_draw_n<1>, org_draw_n<2>};

void mirror_refresh()
{
    double r = gt5_setting_float("PS3_MIRROR_RATE", 1.0);
    if (!(r == r) || r < 1.0) r = 1.0;
    if (r > 8.0) r = 8.0;
    const bool off = gt5_setting_float("PS3_NO_MIRROR", 0.0) > 0.5;
    const int rate = (int)lround(r);
    if (!s_gate_off || !s_rv_off || !s_org_opd[0]) {
        static bool said;
        if ((off || rate != 1) && !said) {
            said = true;
            fprintf(stderr, "[mirror] the race's mirror pass isn't found in this executable: PS3_NO_MIRROR / "
                            "PS3_MIRROR_RATE ignored\n");
        }
        return;
    }
    if (!off && rate == 1 && !s_wrapped && !s_probe) return;   // the game as it is
    if (off != s_no_mirror || rate != s_rate)
        fprintf(stderr, "[mirror] rear-view mirror: %s (gate +0x%X at 0x%08X, pass 0x%08X, render view at organizer"
                        " +0x%X, camera flag +0x%X)\n", off ? "off" : (rate == 1 ? "every frame" : "updated less often"),
                s_gate_off, s_gate_at, s_mirror_pass, s_rv_off, s_onboard_off);
    s_no_mirror = off;
    s_rate = rate;
    if (!s_wrapped) {
        for (int i = 0; i < kOrg; i++)
            if (s_org_opd[i]) wr32(s_org_opd[i], s_org_opd[i]);   // the descriptor's own address stands in
        s_wrapped = true;
    }
}

void mirror_setting_changed(const char*, const char*, const char*, void*) { mirror_refresh(); }

void race_mirror_loaded()
{
    const char* probe = getenv("GT5_MIRROR_PROBE");
    s_probe = probe && probe[0] == '1';
    if (!find_gate()) s_gate_off = 0;
    s_onboard_off = find_onboard_off();
    uint32_t vts[4];
    if (find_vtables("N11GTFramework9Organizer4ImplE", vts, 4) == 1) {
        const int kSlots[2] = {24, 20};
        uint32_t off[2] = {0, 0};
        for (int i = 0; i < 2; i++) {
            const uint32_t opd = rd32(vts[0] + 8 + 4 * kSlots[i]);
            if (!in_image(opd) || !in_image(rd32(opd)) || count_words(opd) != 1) continue;
            off[i] = rv_offset_via(rd32(opd));
            void (*fn)(ppu_context*) = lifted(rd32(opd));
            if (!off[i] || !fn) continue;
            s_org_opd[i] = opd;
            s_org_fn[i] = fn;
        }
        // Both slots must agree on the offset (0xA0 on the 1.00 releases, 0xA4 on 2.01 / 2.11 / 2.17).
        if (s_org_opd[0] && s_org_opd[1] && off[0] == off[1]) s_rv_off = off[0];
        // Slot 24's thunk: a descriptor (used once) whose code is `addi r3,r3,ADJ; b <slot 24 code>`, ADJ < 0
        // (0x00D8DC54: -0x6C). The thunk has its own lifted function (func_00D8DC54 in the generated table).
        if (s_rv_off) {
            const uint32_t code24 = rd32(s_org_opd[0]);
            for (uint32_t d = kImageLo; d + 8 < kImageHi && !s_org_opd[2]; d += 4) {
                const uint32_t c = rd32(d);
                if (!in_image(c) || c == code24 || (rd32(c) & 0xFFFF0000u) != 0x38630000u) continue;
                const uint32_t b = rd32(c + 4);
                if ((b & 0xFC000003u) != 0x48000000u) continue;
                int32_t o = (int32_t)(b & 0x03FFFFFCu);
                if (o & 0x02000000) o -= 0x04000000;
                if (c + 4 + o != code24 || rd32(d + 4) != rd32(s_org_opd[0] + 4)) continue;   // same TOC
                const int32_t adj = (int16_t)(rd32(c) & 0xFFFF);
                void (*fn)(ppu_context*) = lifted(c);
                if (adj >= 0 || !fn || count_words(d) != 1) continue;
                s_org_opd[2] = d;
                s_org_fn[2] = fn;
                s_org_adj[2] = adj;             // the thunk's r3 = Organizer + 0x6C: Organizer = r3 + adj (-0x6C)
            }
        }
        if (s_rv_off)
            for (int i = 0; i < kOrg; i++) {
                if (s_org_opd[i]) ppu_register_function(s_org_opd[i], kOrgWrap[i]);
            }
        else
            s_org_opd[0] = s_org_opd[1] = s_org_opd[2] = 0;
    }
    if (s_probe)
        fprintf(stderr, "[mirror-probe] gate +0x%X at 0x%08X, mirror pass 0x%08X, render view at organizer +0x%X,"
                        " organizer slot 24/20/thunk descriptors 0x%08X/0x%08X/0x%08X (thunk adj %d),"
                        " noDispBackMirror byte +0x%X\n",
                s_gate_off, s_gate_at, s_mirror_pass, s_rv_off, s_org_opd[0], s_org_opd[1], s_org_opd[2],
                s_org_adj[2], s_onboard_off);
    mirror_refresh();
    gt5_settings_on_change("PS3_NO_MIRROR", mirror_setting_changed, nullptr);
    gt5_settings_on_change("PS3_MIRROR_RATE", mirror_setting_changed, nullptr);
}

const int s_registered = (ps3_on_loaded(race_mirror_loaded), 0);

}  // namespace

// For gt5_cockpit.cpp's onboard_update (CameraOnboard's per-tick update, r3 = the CameraOnboard): call
// race_mirror_onboard_enter(self) before the game's update and race_mirror_onboard_leave(self, token) after it.
// With PS3_NO_MIRROR the camera sees the game's own noDispBackMirror flag for the duration, so the view's flags
// leave DRAW_BACKMIRROR out (0x005223B4) -- ONLY IF that update is the one that reaches the view-flag switch
// (CameraOnboard slot 29, 0x00527F78 -> 0x00527E28 -> 0x00524170 -> 0x00522554 -> 0x005222C4, all with r3 = this;
// gt5_cockpit's shape test picks slot 29 on all five executables: tools/mir_cockpit_slot.txt).
extern "C" int race_mirror_onboard_enter(uint32_t self)
{
    if (!s_no_mirror || !s_onboard_off || !data_ptr(self)) return -1;
    const int was = rd8(self + s_onboard_off);
    if (!was) wr8(self + s_onboard_off, 1);
    static bool said;                // proof in a player's log that the camera's update is reached
    if (!said) {
        said = true;
        fprintf(stderr, "[mirror] race camera 0x%08X: the game's no-mirror flag is set for its update (it was %d)\n",
                self, was);
    }
    return was;
}
extern "C" void race_mirror_onboard_leave(uint32_t self, int token)
{
    if (token != 0 || !s_onboard_off || !data_ptr(self)) return;   // -1: nothing done; 1: the game's own 1
    if (rd8(self + s_onboard_off) == 1) wr8(self + s_onboard_off, 0);
}
// The build-time wrap of the mirror pass (src/native/ppu_natives.txt, wrap:mirror_pass): asked before every run of
// the lifted pass. Non-zero = the pass is left out. The caller's registers are still as at its `bl` here, so r31
// is the object its other branch passes on.
extern "C" int gt5_pre_mirror_pass(ppu_context* ctx)
{
    // Only for the one call found at load, and only when the other branch is the shape known.
    if (!s_else_fn || (uint32_t)ctx->lr != s_pass_ret) return 0;
    if (!s_pass_live) {
        s_pass_live = true;
        fprintf(stderr, "[mirror] the mirror pass (0x%08X) is wrapped in this build\n", s_mirror_pass);
    }
    if (!mirror_skip_now()) { s_n_run++; return 0; }
    s_n_skip++;
    if (!s_no_mirror) return 1;      // not due yet: the mirror keeps its last picture [I]
    // Off: the call the game makes itself for a view without a mirror.
    const uint64_t r2 = ctx->gpr[2], lr = ctx->lr;
    ctx->gpr[3] = ctx->gpr[31];
    ctx->gpr[4] = 0;
    ctx->lr = s_else_ret;
    s_else_fn(ctx);
    drain(ctx);
    ctx->gpr[2] = r2;                // `ld r2,0x28(r1)` after a stub call
    ctx->lr = lr;
    static bool said;
    if (!said) {
        said = true;
        fprintf(stderr, "[mirror] the mirror pass is left out\n");
    }
    return 1;
}
extern "C" void gt5_hook_mirror_pass(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}

// For the in-game menu.
extern "C" int gt5_mirror_found(void) { return s_gate_off && s_rv_off && s_org_opd[0] ? 1 : 0; }
