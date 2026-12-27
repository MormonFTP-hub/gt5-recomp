/* The two filters of GT5's echo job (socedly, lifted image j5DA19516, the same program in every version of the game) as
 * native code. The echo keeps its delay lines at half the sampling rate: 0x21B8 takes the sound down to it, 0x59B8 brings
 * the delayed one back up, once each for five channels. That was nine tenths of the job, and the job runs twice in every
 * block of 5.3 ms: 1.1 ms of it on a Steam Deck (AlexWooz's logs, GitHub #44).
 *
 * Both are one 15-tap half-band filter with the coefficients w[0..15] at LS 0x11640 (w[k] = 0 for k = 0, 2, 4, 6, 10, 12, 14):
 *     F(n) = w1 u[n] + w3 u[n-2] + w5 u[n-4] + w7 u[n-6] + w8 u[n-7] + w9 u[n-8] + w11 u[n-10] + w13 u[n-12] + w15 u[n-14]
 *     down   u = the samples                                   out[j] = (F(2j-1) + F(2j)) * 0.5
 *     up     u = each sample twice as loud, then a zero        out[j] = F(j-1)
 * The game's code keeps, for each of the last 16 samples of u, its products with all 16 coefficients in a ring (64 bytes a
 * sample, the newest at `pos`, which counts down) and adds one diagonal of it for every output, one number at a time: 27,000
 * SPU instructions a call. Here: four outputs at a time, the same products added in the same order, so the same bits; the
 * ring is only written at the end, as the game's code leaves it.
 *
 * Numbers (native_snd.h): the lifted fa / fm are the host's operation under round toward zero + FTZ + DAZ, a zero result made
 * +0, and done again by the exact rules when it is out of range. So this takes a call only when every number that goes into it
 * is below 2^100 (then no sum or product can leave the range): anything else, a NaN's bit pattern too, stays with the lifted
 * code, and nothing it would not have written gets into the delay lines. In between the sign of a zero changes nothing.
 *
 * Taken over at the loops' heads (0x22D0, 0x5AD8), before their first pass, up to the code behind them (0x58E0, 0x9918), which
 * restores the caller's registers from the stack; nothing there reads another register. One pass: 32 samples down to 16 / 16 up
 * to 32. GT5_NATIVE_SND=0: the lifted code; 2: both, compared.
 *
 * Measured on 24 Dec 2026 (wip_v0102/deck1221/lnx/snd: the whole job on the game's runtime, i9-14900KF, slow core, in turns):
 * 161-173 us a block lifted, 39-41 with this. The same bits on all 48 captured blocks and over 3 x 4 minutes of made-up sound,
 * block after block with its delay lines, with silence, noise, clicks, denormals, numbers near the largest and any bits in it. */
#include "spu_recomp.h"
#include "spu_helpers.h"
#include "native_snd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef NATIVE_HOOKED
#  error "this file defines the lifted functions' own names: build it with -DNATIVE_HOOKED (natives.txt: hooked)"
#endif

#define DL_MOST 1024u                                       /* samples of u in one call (the game's: 256) */
static const unsigned char k_dl_tap[9] = { 1, 3, 5, 7, 8, 9, 11, 13, 15 };

NS_INLINE __m128i dl_be(const uint8_t* p)
{
    return _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)p), _mm_set_epi8(12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3));
}
NS_INLINE uint32_t dl_be32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return __builtin_bswap32(v); }
NS_INLINE void dl_put(uint8_t* p, __m128 v)                 /* + 0: a zero is +0, as the SPU has it (round toward zero) */
{
    _mm_storeu_si128((__m128i*)p, _mm_shuffle_epi8(_mm_castps_si128(_mm_add_ps(v, _mm_setzero_ps())), _mm_set_epi8(12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3)));
}
NS_INLINE __m128i dl_mag(__m128i acc, __m128i v) { return _mm_max_epu32(acc, _mm_and_si128(v, _mm_set1_epi32(0x7FFFFFFF))); }
NS_INLINE int dl_apart(uint32_t a, uint32_t n, uint32_t b, uint32_t m) { return a + n <= b || b + m <= a; }

/* F(-1), F(0), ... F(n - 2) of the ring before and the n new samples u[0..n), n a multiple of 16; 0: a number out of range */
NS_INLINE int dl_filter(const uint8_t* ls, const uint8_t* ring, uint32_t pos, const float* u, uint32_t n, __m128i mag, float* out)
{
    float w[16];
    float h[9][32];                                         /* products of a tap with u[-15 .. 15] */
    for (int i = 0; i < 16; i += 4) { const __m128i v = dl_be(ls + 0x11640u + 4u * (uint32_t)i); mag = dl_mag(mag, v); _mm_storeu_ps(w + i, _mm_castsi128_ps(v)); }
    for (uint32_t i = 1; i < 16; i++) {                     /* the sample i before: ring[pos + i] */
        const uint8_t* const e = ring + (((pos + i) & 15u) << 6);
        float p[16];
        for (int k = 0; k < 16; k += 4) { const __m128i v = dl_be(e + 4 * k); mag = dl_mag(mag, v); _mm_storeu_ps(p + k, _mm_castsi128_ps(v)); }
        for (int k = 0; k < 9; k++) h[k][15 - i] = p[k_dl_tap[k]];
    }
    {   /* 2^100 */
        const __m128i over = _mm_cmpgt_epi32(mag, _mm_set1_epi32(0x71800000));
        if (_mm_movemask_epi8(over)) return 0;
    }
    for (int k = 0; k < 9; k++) {
        const __m128 c = _mm_set1_ps(w[k_dl_tap[k]]);
        for (int i = 0; i < 16; i += 4) _mm_storeu_ps(h[k] + 15 + i, _mm_mul_ps(c, _mm_loadu_ps(u + i)));
    }
    for (uint32_t q = 0; q < 16; q += 4) {                  /* out[q] = F(q - 1): tap k's sample is u[q - k] */
        __m128 s = _mm_loadu_ps(h[0] + q + 14);
        for (int k = 1; k < 9; k++) s = _mm_add_ps(s, _mm_loadu_ps(h[k] + q + 15 - k_dl_tap[k]));
        _mm_storeu_ps(out + q, s);
    }
    const __m128 w1 = _mm_set1_ps(w[1]), w3 = _mm_set1_ps(w[3]), w5 = _mm_set1_ps(w[5]), w7 = _mm_set1_ps(w[7]), w8 = _mm_set1_ps(w[8]),
                 w9 = _mm_set1_ps(w[9]), w11 = _mm_set1_ps(w[11]), w13 = _mm_set1_ps(w[13]), w15 = _mm_set1_ps(w[15]);
    for (uint32_t q = 16; q < n; q += 4) {
        const float* const x = u + q;
        __m128 s = _mm_add_ps(_mm_mul_ps(w1, _mm_loadu_ps(x - 1)), _mm_mul_ps(w3, _mm_loadu_ps(x - 3)));
        s = _mm_add_ps(s, _mm_mul_ps(w5, _mm_loadu_ps(x - 5)));
        s = _mm_add_ps(s, _mm_mul_ps(w7, _mm_loadu_ps(x - 7)));
        s = _mm_add_ps(s, _mm_mul_ps(w8, _mm_loadu_ps(x - 8)));
        s = _mm_add_ps(s, _mm_mul_ps(w9, _mm_loadu_ps(x - 9)));
        s = _mm_add_ps(s, _mm_mul_ps(w11, _mm_loadu_ps(x - 11)));
        s = _mm_add_ps(s, _mm_mul_ps(w13, _mm_loadu_ps(x - 13)));
        s = _mm_add_ps(s, _mm_mul_ps(w15, _mm_loadu_ps(x - 15)));
        _mm_storeu_ps(out + q, s);
    }
    return 1;
}
/* the ring as the game's code leaves it: the last 16 samples' products */
NS_INLINE void dl_ring(const uint8_t* ls, uint8_t* ring, uint32_t pos, const float* u, uint32_t n)
{
    __m128 w[4];
    for (uint32_t i = 0; i < 4; i++) w[i] = _mm_castsi128_ps(dl_be(ls + 0x11640u + 16u * i));
    for (uint32_t m = n - 16; m < n; m++) {
        uint8_t* const e = ring + (((pos - m) & 15u) << 6);
        const __m128 x = _mm_set1_ps(u[m]);
        for (uint32_t i = 0; i < 4; i++) dl_put(e + 16u * i, _mm_mul_ps(w[i], x));
    }
}

/* down: state r125 { pos, ring }, in r124, out r123; the outputs wanted at 0x50 of the frame, those done at 0x40 */
NS_INLINE int dl_down(spu_context* ctx)
{
    const u128* const g = ctx->gpr;
    uint8_t* const ls = ctx->ls;
    const uint32_t sp = g[1]._u32[0], st = g[125]._u32[0], in = g[124]._u32[0], to = g[123]._u32[0];
    if ((sp & 15u) || sp > SPU_LS_SIZE - 0x100u || (st & 15u) || st > SPU_LS_SIZE - 1040u || (in | to) & 3u) return 0;
    const uint32_t want = dl_be32(ls + sp + 0x50), pos = dl_be32(ls + st);
    if (dl_be32(ls + sp + 0x40) || !want || want > DL_MOST / 2 || pos > 15u) return 0;
    const uint32_t n = ((want + 15u) & ~15u) * 2u;          /* whole passes, as the loop does */
    if (in > SPU_LS_SIZE - 4u * n || to > SPU_LS_SIZE - 2u * n || !dl_apart(in, 4u * n, to, 2u * n) || !dl_apart(st, 1040u, to, 2u * n) || !dl_apart(st, 1040u, in, 4u * n)) return 0;
    float u[DL_MOST], f[DL_MOST];
    __m128i mag = _mm_setzero_si128();
    for (uint32_t i = 0; i < n; i += 4) { const __m128i v = dl_be(ls + in + 4u * i); mag = dl_mag(mag, v); _mm_storeu_ps(u + i, _mm_castsi128_ps(v)); }
    if (!dl_filter(ls, ls + st + 16u, pos, u, n, mag, f)) return 0;
    const __m128 half = _mm_set1_ps(0.5f);
    for (uint32_t j = 0; j < n / 2u; j += 4) {
        const __m128 a = _mm_loadu_ps(f + 2u * j), b = _mm_loadu_ps(f + 2u * j + 4u);
        dl_put(ls + to + 4u * j, _mm_mul_ps(_mm_add_ps(_mm_shuffle_ps(a, b, _MM_SHUFFLE(2, 0, 2, 0)), _mm_shuffle_ps(a, b, _MM_SHUFFLE(3, 1, 3, 1))), half));
    }
    dl_ring(ls, ls + st + 16u, pos, u, n);
    return 1;
}
/* up: state r122 (its second ring, 1040 bytes in), in r123, out r125; the samples wanted at 0x130, those done at 0x120; r124 is the
 * zero that goes between them */
NS_INLINE int dl_up(spu_context* ctx)
{
    const u128* const g = ctx->gpr;
    uint8_t* const ls = ctx->ls;
    const uint32_t sp = g[1]._u32[0], st = g[122]._u32[0] + 1040u, in = g[123]._u32[0], to = g[125]._u32[0];
    if ((sp & 15u) || sp > SPU_LS_SIZE - 0x200u || (st & 15u) || st > SPU_LS_SIZE - 1040u || (in | to) & 3u) return 0;
    const uint32_t want = dl_be32(ls + sp + 0x130), pos = dl_be32(ls + st);
    if (g[124]._u32[0] || g[124]._u32[1] || g[124]._u32[2] || g[124]._u32[3] || dl_be32(ls + sp + 0x120) || !want || want > DL_MOST / 2 || pos > 15u) return 0;
    const uint32_t m = (want + 15u) & ~15u, n = 2u * m;
    if (in > SPU_LS_SIZE - 4u * m || to > SPU_LS_SIZE - 4u * n || !dl_apart(in, 4u * m, to, 4u * n) || !dl_apart(st, 1040u, to, 4u * n) || !dl_apart(st, 1040u, in, 4u * m)) return 0;
    float u[DL_MOST], f[DL_MOST];
    __m128i mag = _mm_setzero_si128();
    for (uint32_t i = 0; i < m; i += 4) {
        const __m128i v = dl_be(ls + in + 4u * i);
        const __m128 x = _mm_castsi128_ps(v), d = _mm_add_ps(x, x);
        mag = dl_mag(mag, v);
        _mm_storeu_ps(u + 2u * i, _mm_unpacklo_ps(d, _mm_setzero_ps()));
        _mm_storeu_ps(u + 2u * i + 4u, _mm_unpackhi_ps(d, _mm_setzero_ps()));
    }
    if (!dl_filter(ls, ls + st + 16u, pos, u, n, mag, f)) return 0;
    for (uint32_t j = 0; j < n; j += 4) dl_put(ls + to + 4u * j, _mm_loadu_ps(f + j));
    dl_ring(ls, ls + st + 16u, pos, u, n);
    return 1;
}

SPU_SV void gt5_j5DA19516_spu_func_000022D0_orig_sv(spu_context* ctx);
SPU_SV void gt5_j5DA19516_spu_func_00005AD8_orig_sv(spu_context* ctx);

/* GT5_NATIVE_SND=2: this and the lifted loop on the same memory, compared by what they leave behind: the samples and the
 * filter's state (its ring and `pos`). Scratch numbers in the loop's stack frame differ and are nobody's. The lifted one's
 * memory stays. The loop is run by hand, function by function (ctx->steps = 0: each hands its successor over instead of
 * jumping to it), up to `end`, the code behind it. 0: not a call this takes, the lifted loop runs as ever. */
static SPU_THREAD_LOCAL uint8_t* t_dl_ls;                   /* the local store before, and after the native half */
__attribute__((noinline)) static int dl_compare(spu_context* ctx, const char* name, int up, ns_sv_fn orig, void (*end)(spu_context*))
{
    const u128* const g = ctx->gpr;
    const uint32_t sp = g[1]._u32[0], st = up ? g[122]._u32[0] + 1040u : g[125]._u32[0], to = up ? g[125]._u32[0] : g[123]._u32[0];
    if ((sp & 15u) || sp > SPU_LS_SIZE - 0x200u || dl_be32(ctx->ls + sp + (up ? 0x120u : 0x40u))) return 0;     /* a later pass of the loop */
    if (!t_dl_ls && !(t_dl_ls = (uint8_t*)malloc(2u * SPU_LS_SIZE))) return 0;
    uint8_t *const before = t_dl_ls, *const mine = t_dl_ls + SPU_LS_SIZE;
    memcpy(before, ctx->ls, SPU_LS_SIZE);
    if (!(up ? dl_up(ctx) : dl_down(ctx))) { __atomic_add_fetch(&g_native_snd_cmp_skipped, 1, __ATOMIC_RELAXED); return 0; }
    const uint32_t want = dl_be32(before + sp + (up ? 0x130u : 0x50u)), out = ((want + 15u) & ~15u) * (up ? 8u : 4u);
    memcpy(mine, ctx->ls, SPU_LS_SIZE);
    memcpy(ctx->ls, before, SPU_LS_SIZE);
    const uint32_t steps = ctx->steps;
    ctx->steps = 0;
    g_spu_trampoline_fn = 0;
    orig(ctx);
    for (unsigned k = 0; g_spu_trampoline_fn && g_spu_trampoline_fn != end && k < 4000000u; k++) {
        void (* const f)(spu_context*) = g_spu_trampoline_fn;
        g_spu_trampoline_fn = 0;
        f(ctx);
    }
    ctx->steps = steps;
    const unsigned long long calls = __atomic_add_fetch(&g_native_snd_cmp_calls, 1, __ATOMIC_RELAXED);
    const int bad = g_spu_trampoline_fn != end ? 1 : memcmp(mine + to, ctx->ls + to, out) ? 2 : memcmp(mine + st, ctx->ls + st, 1040u) ? 3 : 0;
    if (bad && __atomic_add_fetch(&g_native_snd_cmp_mismatches, 1, __ATOMIC_RELAXED) <= 20) {
        uint32_t at = 0; const uint32_t a = bad == 3 ? st : to, n = bad == 3 ? 1040u : out;
        while (at < n && mine[a + at] == ctx->ls[a + at]) at++;
        fprintf(stderr, "[native-snd] MISMATCH echo %s call=%llu %s, byte %u of %u, samples wanted %u, native %08X lifted %08X\n", name, calls,
                bad == 1 ? "the lifted loop ended elsewhere" : bad == 2 ? "samples" : "state", at, n, want,
                dl_be32(mine + a + (at & ~3u)), dl_be32(ctx->ls + a + (at & ~3u)));
        fflush(stderr);
    }
    static unsigned long long s_echo;
    const unsigned long long e = __atomic_add_fetch(&s_echo, 1, __ATOMIC_RELAXED);
    if (e == 1000 || e % 100000ull == 0) fprintf(stderr, "[native-snd] echo: compared %llu calls, %llu of all differed\n", e, g_native_snd_cmp_mismatches);
    return 1;                                               /* g_spu_trampoline_fn holds what comes next: back to the drain loop */
}
SPU_SV void gt5_j5DA19516_spu_func_000022D0_sv(spu_context* ctx)
{
    if (ns_mode() == 1 && !ns_diag_armed() && dl_down(ctx)) { SPU_DIRECT_SV(ctx, 0x58E0, gt5_j5DA19516_spu_func_000058E0); }
    if (ns_mode() == 2 && !ns_diag_armed() && dl_compare(ctx, "down", 0, gt5_j5DA19516_spu_func_000022D0_orig_sv, gt5_j5DA19516_spu_func_000058E0)) return;
    __attribute__((musttail)) return gt5_j5DA19516_spu_func_000022D0_orig_sv(ctx);
}
SPU_SV void gt5_j5DA19516_spu_func_00005AD8_sv(spu_context* ctx)
{
    if (ns_mode() == 1 && !ns_diag_armed() && dl_up(ctx)) { SPU_DIRECT_SV(ctx, 0x9918, gt5_j5DA19516_spu_func_00009918); }
    if (ns_mode() == 2 && !ns_diag_armed() && dl_compare(ctx, "up", 1, gt5_j5DA19516_spu_func_00005AD8_orig_sv, gt5_j5DA19516_spu_func_00009918)) return;
    __attribute__((musttail)) return gt5_j5DA19516_spu_func_00005AD8_orig_sv(ctx);
}
