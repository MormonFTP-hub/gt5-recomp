// The sun shadow map and the cars' reflection cube drawn less often, for slow processors (research:
// wip_v0102\detail\race\NOTES_mirror_env_shadow.md). Written from the game's code alone: never seen working in
// a race when it was released (v0.1.187).
//
// Two scene passes besides the main view, Europe 1.00 addresses in the comments (tools/mir_static_check.py and
// tools/mir_thunk_check.py find the same shapes in all five executables; their outputs are the .txt files next
// to them).
//
// [shadow] PDIScene::PassShadow slot 2 (render, 0x009391E4, descriptor 0x0182E608 = vtable 0x017E4460's only
//   reference; no direct callers) builds the sun shadow map. It returns at once when the context has no scene
//   (0x00450260 -> ctx impl +8). It reads the cascade count the environment push left in the context
//   (0x00322E60 -> ctx impl +0x28, at 0x0093930C): 0 -> the single-map path, >= 1 -> the split path 0x009395A0
//   (0x00965094 per cascade). It ends with PassShadowBase slot 2 (0x00938BEC, called at 0x00939AC4), which reads
//   the count again (0x00938D6C) and, for split shadows, loops over the cascades (0x00938E30-0x00938F4C) with one
//   virtual call per cascade (0x00938E94, through +0x34 of the object at r28) between glMatrixMode /
//   glLoadMatrixf calls (0x00CE0924 with 0x1701 / 0x1700). That the virtual call is the caster draw is INFERRED
//   from its place. Scene slot 0 (0x00918BF8) calls its passes' slot 2 through their vtables (8 such calls), so
//   the descriptor trick reaches the pass.
//   PS3_SHADOW_RATE=N: the pass runs at most 60/N times a second (each PassShadow object on its own clock). Between
//   runs the shadow map keeps its last picture.
//   [steady] v0.1.215: in v0.1.187-214 the sun shadows flickered at any rate but 1 (JohnnyGusta, 9 Dec, Europe 2.11).
//   Why [V]: the receivers find the shadow map through one sampler of the game's render state (Europe 1.00: state
//   0x01939F30, word +0xB10, setter 0x00959EBC; Europe 2.11: 0x0182FFB0, +0xB10, 0x008D6644). PassShadowBase sets it
//   to the game's "no shadow map" texture at its start (getter 0x00CC853C / 0x00B906D0) and to the map's texture at
//   its end (0x0093914C / 0x008B9518). Other code clears it every frame and does not put it back (the setter is
//   called with 0 at 0x0093523C and 0x0093A200 on 1.00, 0x008B5CDC and 0x008BA9A8 on 2.11; the render context's
//   state reset too), so on a frame without the pass the receivers drew with no shadow map. Now a frame without
//   the pass calls the game's setter with the texture the last run left there, at the moment the pass would have
//   set it. The light matrices the receivers use are set only inside the pass (the setter 0x0095E168 has no other
//   caller on 1.00), so they stay those of the last run: the map and its matrices match [V for the callers; I that
//   nothing else overwrites them]. Found by shape in all five executables (perf214\tools\find_shadowtex.py); without
//   it PS3_SHADOW_RATE is ignored.
//   [off] PS3_SHADOW_CASCADES=0 (v0.1.215): sun shadows off. The pass is left out on every frame and the sampler gets
//   the game's "no shadow map" texture: what the game's own PassShadow does when its shadow object is disabled (1.00
//   0x00939528: lbz +0x1D4; 0x00959F38 = the getter, then the setter; then its end) [V]. Before, a 0 there only
//   chose the game's single-map path (gt5_carlod.cpp), which draws the casters as often as 1 layer does.
//   GT5_SHADOW_SKIP=1 (test only, an environment variable, never a setting or a menu row): the pass never runs and
//   nothing is put back, to see on a picture what the receivers then show.
//
// [cascades] NOT in this file. The three blocks the environment push hands to 0x004C1C60 (+0x15F8 / +0x163C /
//   +0x1680 of the course parameter set) are shadowMap / shadowMapOnBoard / shadowMapInterior; their +0x20 is
//   splitCount (detail/env/NOTES.md section 1; gt5_carlod.cpp kShadowRel). gt5_carlod.cpp already wraps that push
//   (the GlobalEnvironment thunk 0x01818158 AND the primary slot 9 / 10 descriptor) and caps splitCount with
//   PS3_SHADOW_CASCADES=1..8. A 0 there selects the game's own single-map path (one caster draw instead of one
//   per cascade), and 0x004C1C60 then switches the game's state 0xA68 off (meaning not known; with the
//   single-map path most likely the cascade selection: INFERRED). Since v0.1.215 a 0 also means [off] above.
//
// [env] PDIScene::DynamicEnvMapRender slot 0 (0x00934D50) renders the cars' environment cube: the per-view
//   render 0x004AB1A8 builds the object on its stack (ctor 0x00934CD8: pass type 1, id 0) and calls slot 0
//   DIRECTLY (0x004AB71C, through stub 0x00D47260; a plain bl on 2.1x); its descriptor 0x0182E590 is referenced
//   by the vtable only. The descriptor trick cannot reach a direct call, and no data switch was found that skips
//   it safely (its target word comes from RV+8, a scene object other calls use: 0x0019EABC writes through it). So
//   PS3_ENVMAP_RATE uses a build-time wrap of the lifted function itself (src/native/ppu_natives.txt,
//   wrap:env_render -> gt5_pre_env_render at the end of this file): the releases with a pinned line there
//   (Europe 1.00 and 2.11). Left out, the cube keeps the faces of its last run (INFERRED).
//   The env pass's level of detail is already a setting: carlod's PS3_WORLD_DETAIL scales lodEnv too.
//
// Settings: PS3_SHADOW_RATE (1..8), PS3_ENVMAP_RATE (1..8, where the wrap line applies): at most 60/N runs a second;
// PS3_SHADOW_CASCADES=0: sun shadows off. They are read again when they change (the settings' callbacks, and the
// shadow wrapper looks at the settings' change counter once a frame: the runtime keeps at most 32 callbacks).
// GT5_ENVSHADOW_PROBE=1: a line a second with the pass counts, the context's cascade count and its pass type.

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
extern "C" PPU_THREAD_LOCAL ppu_context* g_active_ctx;
extern "C" double gt5_setting_float(const char* key, double if_unset);
extern "C" volatile unsigned g_gt5_settings_gen;   // counts every change of a setting (one load to test)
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
void wr64(uint32_t ea, uint64_t v) { wr32(ea, (uint32_t)(v >> 32)); wr32(ea + 4, (uint32_t)v); }
int32_t s16(uint32_t w) { return (int16_t)(w & 0xFFFF); }
bool in_image(uint32_t ea) { return ea >= kImageLo && ea < kImageHi && !(ea & 3); }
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

uint32_t branch_target(uint32_t ea, uint32_t w)
{
    int32_t off = (int32_t)(w & 0x03FFFFFCu);
    if (off & 0x02000000) off -= 0x04000000;
    return ea + off;
}

// The target of "bl" at ea (0 if not one), through a TOC-switching stub.
uint32_t call_target(uint32_t ea)
{
    const uint32_t w = rd32(ea);
    if ((w & 0xFC000003u) != 0x48000001u) return 0;
    uint32_t t = branch_target(ea, w);
    if (in_image(t) && rd32(t) == 0xF8410028u && (rd32(t + 4) >> 16) == 0x3C42u &&
        (rd32(t + 12) & 0xFC000003u) == 0x48000000u)
        t = branch_target(t + 12, rd32(t + 12));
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

// At most 60/rate runs a second (0.8 of the interval, so a 30 fps game at rate 2 still runs every 2nd frame).
bool due(double* last, int rate)
{
    if (rate <= 1) return true;
    const double t = now_s();
    if (t - *last >= 0.8 * rate / 60.0) { *last = t; return true; }
    return false;
}

// ---- found at load ---------------------------------------------------------------------------------------------
uint32_t s_shadow_opd;                 // PassShadow slot 2 descriptor, 0 = not found
uint32_t s_shadow_code;
void (*s_shadow_fn)(ppu_context*);
uint32_t s_env_code;                   // DynamicEnvMapRender slot 0 (0x00934D50), 0 = not found
bool s_env_pinned;                     // src/native/ppu_natives.txt has a wrap line for this executable's function
// [steady] / [off]
uint32_t s_tex_set;                    // the game's setter of the shadow-map sampler (0x00959EBC), 0 = not found
void (*s_tex_set_fn)(ppu_context*);
uint32_t s_tex_toc;                    // PassShadowBase's TOC (the setter is a plain bl from there)
uint32_t s_tex_state;                  // the render state it is called on (0x01939F30)
uint32_t s_tex_slot;                   // the sampler's word in it (+0xB10)
uint32_t s_tex_none;                   // the game's "no shadow map" texture (what 0x00CC853C returns), 0 = not known

// ---- settings and state ----------------------------------------------------------------------------------------
volatile int s_shadow_rate = 1, s_env_rate = 1;
volatile bool s_shadow_off;            // [off] PS3_SHADOW_CASCADES=0 and the setter is found
bool s_skip_test;                      // GT5_SHADOW_SKIP=1
bool s_shadow_wrapped;
bool s_probe;
double s_env_last;
long s_n_shadow_run, s_n_shadow_skip, s_n_env_run, s_n_env_skip, s_n_shadow_kept, s_n_shadow_off;
unsigned s_gen_seen;                   // g_gt5_settings_gen when the settings were last read

// [steady] Each PassShadow object (r3) on its own clock, with the texture its last run left in the sampler.
struct ShadowRun {
    uint32_t pass;
    uint32_t tex;
    bool have_tex;
    double last, seen;
};
const int kRuns = 8;
ShadowRun s_runs[kRuns];
int s_n_runs;

ShadowRun* run_of(uint32_t pass, double t)
{
    ShadowRun* r = nullptr;
    for (int i = 0; i < s_n_runs && !r; i++)
        if (s_runs[i].pass == pass) r = &s_runs[i];
    if (r && t - r->seen > 0.5) {   // not seen for half a second (another race, perhaps): runs at once, nothing kept
        r->have_tex = false;
        r->last = 0.0;
    }
    if (!r) {
        if (s_n_runs < kRuns) {
            r = &s_runs[s_n_runs++];
        } else {                     // the one seen longest ago gives up its place
            r = &s_runs[0];
            for (int i = 1; i < kRuns; i++)
                if (s_runs[i].seen < r->seen) r = &s_runs[i];
        }
        *r = ShadowRun{pass, 0, false, 0.0, 0.0};
    }
    r->seen = t;
    return r;
}

// The game's setter of the shadow-map sampler, called from here on the render thread (a copy of the caller's
// registers with a frame of its own below the caller's, as gt5_modfiles.cpp's call()).
void set_shadow_tex(const ppu_context* from, uint32_t tex)
{
    ppu_context c = *from;
    c.gpr[1] = (from->gpr[1] - 0x400) & ~0xFull;
    wr64((uint32_t)c.gpr[1], from->gpr[1]);   // the back chain
    c.gpr[2] = s_tex_toc;
    c.gpr[3] = s_tex_state;
    c.gpr[4] = tex;
    c.lr = 0;
    c.cia = s_tex_set;
    ppu_context* saved = g_active_ctx;
    g_active_ctx = &c;
    s_tex_set_fn(&c);
    drain(&c);
    g_active_ctx = saved;
}

void envshadow_refresh();

void probe_line(ppu_context* ctx)
{
    static double s_next;
    const double t = now_s();
    if (t < s_next) return;
    s_next = t + 1.0;
    // The context (r4): *(ctx) + 0x28 = the cascade count (0x00322E60), + 0x74 = the pass type (0x0091B748).
    const uint32_t c = (uint32_t)ctx->gpr[4];
    const uint32_t impl = data_ptr(c) ? rd32(c) : 0;
    fprintf(stderr, "[envshadow-probe] shadow passes run %ld, left out %ld (map put back %ld), off %ld | env cubes run"
                    " %ld, left out %ld | context cascades %d, pass type %d\n", s_n_shadow_run, s_n_shadow_skip,
            s_n_shadow_kept, s_n_shadow_off, s_n_env_run, s_n_env_skip, data_ptr(impl) ? (int)rd32(impl + 0x28) : -1,
            data_ptr(impl) ? (int)rd32(impl + 0x74) : -1);
    s_n_shadow_run = s_n_shadow_skip = s_n_env_run = s_n_env_skip = s_n_shadow_kept = s_n_shadow_off = 0;
}

// PassShadow::render(this r3, context r4). Left out: return (it returns nothing; its own early return when the
// context has no scene, 0x0093925C -> 0x00939AD8, does the same), after the sampler is set as the pass would.
void shadow_render(ppu_context* ctx)
{
    const unsigned gen = g_gt5_settings_gen;
    if (gen != s_gen_seen) {          // a setting changed (its callback may not have reached this file)
        s_gen_seen = gen;
        envshadow_refresh();
    }
    if (s_probe) probe_line(ctx);
    if (s_skip_test) { s_n_shadow_skip++; return; }
    if (s_shadow_off) {               // [off] as the game's own PassShadow with its shadow object disabled
        static bool said;
        if (!said) {
            said = true;
            fprintf(stderr, "[envshadow] sun shadows off: the shadow pass is left out and the game's \"no shadow map\""
                            " texture 0x%08X is set (PS3_SHADOW_CASCADES=0)\n", s_tex_none);
        }
        s_n_shadow_off++;
        set_shadow_tex(ctx, s_tex_none);
        return;
    }
    const int rate = s_shadow_rate;   // the menu can change it on another thread
    const double t = rate > 1 ? now_s() : 0.0;
    ShadowRun* r = rate > 1 ? run_of((uint32_t)ctx->gpr[3], t) : nullptr;
    if (r && t - r->last < 0.8 * rate / 60.0) {   // [steady] left out: the last run's map stays bound
        s_n_shadow_skip++;
        if (r->have_tex) {
            static bool said;
            if (!said) {
                said = true;
                fprintf(stderr, "[envshadow] sun shadows between redraws: the last shadow map (0x%08X) is put back each"
                                " frame\n", r->tex);
            }
            s_n_shadow_kept++;
            set_shadow_tex(ctx, r->tex);
        }
        return;
    }
    if (r) r->last = t;
    s_n_shadow_run++;
    s_shadow_fn(ctx);
    drain(ctx);
    if (r) {
        r->tex = rd32(s_tex_state + s_tex_slot);   // what the pass's end (or its own early return) left there
        r->have_tex = true;
    }
}

// ---- finding ---------------------------------------------------------------------------------------------------

// [steady] In PassShadowBase slot 2 (code, its TOC): a call of the sampler's setter T (one of T's first 4 words is
// stw r4,D(r3), D 0x800..0xFFF) after an mr r3,rX, rX the render state (lwz rX,d(r2), or addi rX,rY,lo after a
// lis rY,hi); within 8 words before it, a call of the getter of the "no shadow map" texture (lwz r3,d(r2); blr or
// lis r3,hi; addi r3,r3,lo; blr). At least 2 calls of T in the function (its start and its end).
bool find_shadow_tex(uint32_t code, uint32_t toc)
{
    uint32_t end = code + 0x800;
    for (uint32_t ea = code + 0x100; ea < code + 0x800; ea += 4)
        if (rd32(ea) == 0x4E800020u) { end = ea; break; }   // blr
    uint32_t t_fn = 0, slot = 0, state = 0, none = 0;
    for (uint32_t ea = code + 16; ea < end && !t_fn; ea += 4) {
        const uint32_t t = call_target(ea);
        if (!t || !in_image(t)) continue;
        uint32_t d = 0;
        for (uint32_t k = 0; k < 4 && !d; k++) {
            const uint32_t w = rd32(t + 4 * k);
            if ((w >> 16) == 0x9083u && (w & 0xFFFF) >= 0x800 && (w & 0xFFFF) < 0x1000) d = w & 0xFFFF;
        }
        if (!d) continue;
        uint32_t rx = 32, mr_at = 0;
        for (uint32_t k = 1; k <= 3 && rx == 32; k++) {
            const uint32_t w = rd32(ea - 4 * k);                     // mr r3,rX
            if ((w & 0xFC0007FFu) == 0x7C000378u && ((w >> 21) & 31) == ((w >> 11) & 31) && ((w >> 16) & 31) == 3) {
                rx = (w >> 21) & 31;
                mr_at = ea - 4 * k;
            }
        }
        if (rx == 32) continue;
        uint32_t ss = 0;
        const uint32_t lo = ea - 0x100 > code ? ea - 0x100 : code;
        for (uint32_t a = mr_at - 4; a > lo && !ss; a -= 4) {
            const uint32_t w = rd32(a);
            if (((w >> 21) & 31) != rx) continue;
            if ((w >> 26) == 32 && ((w >> 16) & 31) == 2) {            // lwz rX,d(r2)
                ss = rd32(toc + s16(w));
                break;
            }
            if ((w >> 26) == 14 && ((w >> 16) & 31)) {                  // addi rX,rY,lo
                const uint32_t ry = (w >> 16) & 31;
                for (uint32_t b = a - 4; b > a - 0x40 && b > code; b -= 4) {
                    const uint32_t v = rd32(b);
                    if ((v >> 26) == 15 && ((v >> 21) & 31) == ry && ((v >> 16) & 31) == 0) {   // lis rY,hi
                        ss = ((v & 0xFFFF) << 16) + (uint32_t)s16(w);
                        break;
                    }
                }
                break;
            }
        }
        if (!ss || !data_ptr(ss)) continue;
        for (uint32_t k = 1; k <= 8; k++) {
            const uint32_t g = call_target(ea - 4 * k);
            if (!g) continue;
            if (in_image(g)) {
                const uint32_t w0 = rd32(g), w1 = rd32(g + 4), w2 = rd32(g + 8);
                if ((w0 >> 16) == 0x8062u && w1 == 0x4E800020u)                                   // lwz r3,d(r2); blr
                    none = rd32(toc + s16(w0));
                else if ((w0 >> 16) == 0x3C60u && (w1 >> 16) == 0x3863u && w2 == 0x4E800020u)    // lis; addi; blr
                    none = ((w0 & 0xFFFF) << 16) + (uint32_t)s16(w1);
            }
            break;
        }
        t_fn = t;
        slot = d;
        state = ss;
    }
    if (!t_fn) return false;
    int calls = 0;
    for (uint32_t ea = code; ea < end; ea += 4)
        if (call_target(ea) == t_fn) calls++;
    void (*fn)(ppu_context*) = lifted(t_fn);
    if (calls < 2 || !fn) return false;
    s_tex_set = t_fn;
    s_tex_set_fn = fn;
    s_tex_toc = toc;
    s_tex_state = state;
    s_tex_slot = slot;
    s_tex_none = none && data_ptr(none) ? none : 0;
    return true;
}

bool find_shadow_pass()
{
    uint32_t vts[4], vb[4];
    if (find_vtables("N8PDIScene10PassShadowE", vts, 4) != 1) return false;
    const uint32_t opd = rd32(vts[0] + 8 + 4 * 2);
    if (!in_image(opd) || !in_image(rd32(opd)) || count_words(opd) != 1) return false;
    const uint32_t code = rd32(opd);
    // It must end in PassShadowBase's slot 2 (0x00939AC4 -> 0x00938BEC). Two vtables carry the name on 1.00; one
    // of them holds junk: both are tried.
    const int nb = find_vtables("N8PDIScene14PassShadowBaseE", vb, 4);
    bool base_call = false;
    uint32_t bcode = 0, btoc = 0;
    for (int k = 0; k < nb && !base_call; k++) {
        const uint32_t bopd = rd32(vb[k] + 8 + 4 * 2);
        if (!in_image(bopd) || !in_image(rd32(bopd))) continue;
        for (uint32_t i = 0; i < 0x400 && !base_call; i++) base_call = call_target(code + 4 * i) == rd32(bopd);
        if (base_call) {
            bcode = rd32(bopd);
            btoc = rd32(bopd + 4);
        }
    }
    void (*fn)(ppu_context*) = lifted(code);
    if (!base_call || !fn) return false;
    find_shadow_tex(bcode, btoc);   // [steady] [off]
    s_shadow_opd = opd;
    s_shadow_code = code;
    s_shadow_fn = fn;
    ppu_register_function(opd, shadow_render);   // nothing calls it until envshadow_refresh repoints the descriptor
    return true;
}

void envshadow_refresh()
{
    s_gen_seen = g_gt5_settings_gen;
    double r = gt5_setting_float("PS3_SHADOW_RATE", 1.0);
    if (!(r == r) || r < 1.0) r = 1.0;
    if (r > 8.0) r = 8.0;
    double e = gt5_setting_float("PS3_ENVMAP_RATE", 1.0);
    if (!(e == e) || e < 1.0) e = 1.0;
    if (e > 8.0) e = 8.0;
    int rate = (int)lround(r);
    const int erate = (int)lround(e);
    const double c = gt5_setting_float("PS3_SHADOW_CASCADES", -1.0);   // [off] 0 = sun shadows off (unset: -1)
    bool off = c == c && c > -0.5 && c < 0.5;
    const bool tex_ok = s_shadow_opd && s_tex_set_fn;
    if (rate != 1 && !tex_ok) {        // [steady] without the setter the shadows would flicker between redraws
        static bool said;
        if (!said && s_shadow_opd) {
            said = true;
            fprintf(stderr, "[envshadow] the shadow map's sampler isn't found here: PS3_SHADOW_RATE ignored\n");
        }
        rate = 1;
    }
    if (off && (!tex_ok || !s_tex_none)) {
        static bool said;
        if (!said) {
            said = true;
            fprintf(stderr, "[envshadow] the game's \"no shadow map\" switch isn't found here: PS3_SHADOW_CASCADES=0 only"
                            " picks the game's single-map path\n");
        }
        off = false;
    }
    const bool want = rate != 1 || off || s_skip_test || s_probe;
    if (want && !s_shadow_opd) {
        static bool said;
        if (!said) { said = true; fprintf(stderr, "[envshadow] the shadow pass isn't found here: PS3_SHADOW_RATE ignored\n"); }
    } else if (want || s_shadow_wrapped) {
        if (rate != s_shadow_rate || off != s_shadow_off || !s_shadow_wrapped)
            fprintf(stderr, "[envshadow] sun shadow map: %s (pass 0x%08X, descriptor 0x%08X; sampler setter 0x%08X on"
                            " 0x%08X +0x%X)\n",
                    s_skip_test ? "NOT DRAWN (GT5_SHADOW_SKIP test)"
                                : off ? "off" : rate == 1 ? "every frame" : "updated less often, kept between redraws",
                    s_shadow_code, s_shadow_opd, s_tex_set, s_tex_state, s_tex_slot);
        s_shadow_rate = rate;
        s_shadow_off = off;
        // Once repointed it stays: at rate 1 the wrapper only calls the game's pass.
        if (!s_shadow_wrapped) { wr32(s_shadow_opd, s_shadow_opd); s_shadow_wrapped = true; }
    }
    if (erate != 1 && !s_env_pinned) {
        static bool said;
        if (!said) { said = true; fprintf(stderr, "[envshadow] the reflection pass isn't hooked for this release of the game: PS3_ENVMAP_RATE ignored\n"); }
    } else if (erate != s_env_rate) {
        fprintf(stderr, "[envshadow] cars' reflections: %s (pass 0x%08X)\n", erate == 1 ? "every frame" : "updated less often", s_env_code);
    }
    s_env_rate = erate;
}

void envshadow_setting_changed(const char*, const char*, const char*, void*) { envshadow_refresh(); }

void race_envshadow_loaded()
{
    const char* probe = getenv("GT5_ENVSHADOW_PROBE");
    s_probe = probe && probe[0] == '1';
    const char* skip = getenv("GT5_SHADOW_SKIP");
    s_skip_test = skip && skip[0] == '1';
    find_shadow_pass();
    uint32_t vts[4];
    if (find_vtables("N8PDIScene19DynamicEnvMapRenderE", vts, 4) == 1 && in_image(rd32(vts[0] + 8))) {
        s_env_code = rd32(rd32(vts[0] + 8));
        // The functions src/native/ppu_natives.txt wraps (wrap:env_render): Europe 1.00, Europe 2.11.
        s_env_pinned = s_env_code == 0x00934D50u || s_env_code == 0x008B585Cu;
    }
    if (s_probe)
        fprintf(stderr, "[envshadow-probe] shadow pass 0x%08X (descriptor 0x%08X), sampler setter 0x%08X on 0x%08X +0x%X,"
                        " no-map texture 0x%08X, reflection pass 0x%08X%s\n", s_shadow_code, s_shadow_opd, s_tex_set,
                s_tex_state, s_tex_slot, s_tex_none, s_env_code, s_env_pinned ? " (wrapped at build time)" : "");
    envshadow_refresh();
    gt5_settings_on_change("PS3_SHADOW_RATE", envshadow_setting_changed, nullptr);
    gt5_settings_on_change("PS3_ENVMAP_RATE", envshadow_setting_changed, nullptr);
}

const int s_registered = (ps3_on_loaded(race_envshadow_loaded), 0);

}  // namespace

// For the in-game menu: bit 0 the shadow rate can be set here, bit 1 sun shadows can be switched off
// (PS3_SHADOW_CASCADES=0), bit 2 the reflection rate.
extern "C" int gt5_envshadow_found(void)
{
    const bool tex = s_shadow_opd && s_tex_set_fn;
    return (tex ? 1 : 0) | (tex && s_tex_none ? 2 : 0) | (s_env_pinned ? 4 : 0);
}

// For gt5_carlod.cpp's PS3_SHADOW_CASCADES callback: read the settings again ([off]; that key has no callback here).
extern "C" void gt5_envshadow_refresh(void) { envshadow_refresh(); }

// [env] src/native/ppu_natives.txt (wrap:env_render) puts these around the lifted DynamicEnvMapRender slot 0, so the
// per-view render's direct call comes here first. Non-zero = left out: the function returns nothing, and its own
// early return (no scene) leaves everything as it was too.
extern "C" int gt5_pre_env_render(ppu_context*)
{
    static bool said;                // proof in a player's log that the build-time wrap is in their build
    if (!said && s_env_rate > 1) {
        said = true;
        fprintf(stderr, "[envshadow] the reflection pass is wrapped in this build\n");
    }
    if (!due(&s_env_last, s_env_rate)) { s_n_env_skip++; return 1; }
    s_n_env_run++;
    return 0;
}
extern "C" void gt5_hook_env_render(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}
