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
//   PS3_SHADOW_RATE=N: the pass runs at most 60/N times a second. Between runs the shadow map keeps its last
//   picture. Whether the receivers' light matrices stay those of the last run (consistent: only moving things
//   lag) or are rebuilt from the current camera (shadows would swim) is NOT verified: see the probe in
//   NOTES_mirror_env_shadow.md.
//   GT5_SHADOW_SKIP=1 (test only, an environment variable, never a setting or a menu row): the pass never runs, to
//   see on a picture what the receivers then show. No verified "shadows off" switch exists: the count the push
//   hands over is splitCount (below), not an on/off.
//
// [cascades] NOT in this file. The three blocks the environment push hands to 0x004C1C60 (+0x15F8 / +0x163C /
//   +0x1680 of the course parameter set) are shadowMap / shadowMapOnBoard / shadowMapInterior; their +0x20 is
//   splitCount (detail/env/NOTES.md section 1; gt5_carlod.cpp kShadowRel). gt5_carlod.cpp already wraps that push
//   (the GlobalEnvironment thunk 0x01818158 AND the primary slot 9 / 10 descriptor) and caps splitCount with
//   PS3_SHADOW_CASCADES=1..8. A 0 there selects the game's own single-map path (one caster draw instead of one
//   per cascade), and 0x004C1C60 then switches the game's state 0xA68 off (meaning not known; with the
//   single-map path most likely the cascade selection: INFERRED). That is a carlod change (accept 0, keep "unset"
//   as -1), not a new hook: registering either push descriptor here would replace carlod's wrapper.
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
// Settings: PS3_SHADOW_RATE (1..8), PS3_ENVMAP_RATE (1..8, where the wrap line applies): at most 60/N runs a second.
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

// ---- settings and state ----------------------------------------------------------------------------------------
volatile int s_shadow_rate = 1, s_env_rate = 1;
bool s_skip_test;                      // GT5_SHADOW_SKIP=1
bool s_shadow_wrapped;
bool s_probe;
double s_shadow_last, s_env_last;
long s_n_shadow_run, s_n_shadow_skip, s_n_env_run, s_n_env_skip;

void probe_line(ppu_context* ctx)
{
    static double s_next;
    const double t = now_s();
    if (t < s_next) return;
    s_next = t + 1.0;
    // The context (r4): *(ctx) + 0x28 = the cascade count (0x00322E60), + 0x74 = the pass type (0x0091B748).
    const uint32_t c = (uint32_t)ctx->gpr[4];
    const uint32_t impl = data_ptr(c) ? rd32(c) : 0;
    fprintf(stderr, "[envshadow-probe] shadow passes run %ld, left out %ld | env cubes run %ld, left out %ld |"
                    " context cascades %d, pass type %d\n", s_n_shadow_run, s_n_shadow_skip, s_n_env_run,
            s_n_env_skip, data_ptr(impl) ? (int)rd32(impl + 0x28) : -1, data_ptr(impl) ? (int)rd32(impl + 0x74) : -1);
    s_n_shadow_run = s_n_shadow_skip = s_n_env_run = s_n_env_skip = 0;
}

// PassShadow::render(this r3, context r4). Left out: return (it returns nothing; its own early return when the
// context has no scene, 0x0093925C -> 0x00939AD8, does the same).
void shadow_render(ppu_context* ctx)
{
    if (s_probe) probe_line(ctx);
    if (s_skip_test || !due(&s_shadow_last, s_shadow_rate)) { s_n_shadow_skip++; return; }
    s_n_shadow_run++;
    s_shadow_fn(ctx);
    drain(ctx);
}

// ---- finding ---------------------------------------------------------------------------------------------------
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
    for (int k = 0; k < nb && !base_call; k++) {
        const uint32_t bopd = rd32(vb[k] + 8 + 4 * 2);
        if (!in_image(bopd) || !in_image(rd32(bopd))) continue;
        for (uint32_t i = 0; i < 0x400 && !base_call; i++) base_call = call_target(code + 4 * i) == rd32(bopd);
    }
    void (*fn)(ppu_context*) = lifted(code);
    if (!base_call || !fn) return false;
    s_shadow_opd = opd;
    s_shadow_code = code;
    s_shadow_fn = fn;
    ppu_register_function(opd, shadow_render);   // nothing calls it until envshadow_refresh repoints the descriptor
    return true;
}

void envshadow_refresh()
{
    double r = gt5_setting_float("PS3_SHADOW_RATE", 1.0);
    if (!(r == r) || r < 1.0) r = 1.0;
    if (r > 8.0) r = 8.0;
    double e = gt5_setting_float("PS3_ENVMAP_RATE", 1.0);
    if (!(e == e) || e < 1.0) e = 1.0;
    if (e > 8.0) e = 8.0;
    const int rate = (int)lround(r), erate = (int)lround(e);
    const bool want = rate != 1 || s_skip_test || s_probe;
    if (want && !s_shadow_opd) {
        static bool said;
        if (!said) { said = true; fprintf(stderr, "[envshadow] the shadow pass isn't found here: PS3_SHADOW_RATE ignored\n"); }
    } else if (want || s_shadow_wrapped) {
        if (rate != s_shadow_rate || !s_shadow_wrapped)
            fprintf(stderr, "[envshadow] sun shadow map: %s (pass 0x%08X, descriptor 0x%08X)\n",
                    s_skip_test ? "NOT DRAWN (GT5_SHADOW_SKIP test)" : (rate == 1 ? "every frame" : "updated less often"),
                    s_shadow_code, s_shadow_opd);
        s_shadow_rate = rate;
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
        fprintf(stderr, "[envshadow-probe] shadow pass 0x%08X (descriptor 0x%08X), reflection pass 0x%08X%s\n", s_shadow_code,
                s_shadow_opd, s_env_code, s_env_pinned ? " (wrapped at build time)" : "");
    envshadow_refresh();
    gt5_settings_on_change("PS3_SHADOW_RATE", envshadow_setting_changed, nullptr);
    gt5_settings_on_change("PS3_ENVMAP_RATE", envshadow_setting_changed, nullptr);
}

const int s_registered = (ps3_on_loaded(race_envshadow_loaded), 0);

}  // namespace

// For the in-game menu: bit 0 the shadow rate can be set here, bit 2 the reflection rate.
extern "C" int gt5_envshadow_found(void)
{
    return (s_shadow_opd ? 1 : 0) | (s_env_pinned ? 4 : 0);
}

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
