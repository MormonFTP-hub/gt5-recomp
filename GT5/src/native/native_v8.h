/* native_v8.h -- the natives' eight-wide code on a processor without AVX2 (GT5_CPU=avx-fma, avx, sse42).
 *
 * The natives of the drawing jobs (native_w018CAD00.c and the others that include this) are written once, with
 * AVX2's instructions: eight numbers a step. Until now a build for an older processor left them out and ran the PS3's
 * program step by step in their place, and the kept cars (GT5_CAR_KEEP), which live in one of them, with it. On a Xeon
 * E3-1240 V2 (3rd generation Core, AVX without AVX2) the car job alone then took 122 ms of processor time a picture.
 *
 * With AVX2 this header changes nothing: the intrinsics stay the instructions. Without it __m256i, __m256 and __m256d are
 * a pair of 128-bit halves and each _mm256_ name the natives use is the same work on both halves, so the natives'
 * source and their results are the same at every level (compared on recorded jobs of a race; deck1221/sixty/jobs).
 * What crosses the middle (permutevar8x32, permute2x128, permute4x64) or has no 128-bit form (shifts by a count for each
 * number, masked loads and stores, gathers) is written out.
 *
 * The fused multiply-adds are native_fma.h's where the processor has none: exact under the SPU's float mode (round
 * toward zero), which every native checks before it starts.
 *
 * Include it after spu_helpers.h and every other header that uses the real intrinsics: from here on the names are ours.
 */
#ifndef NATIVE_V8_H
#define NATIVE_V8_H
#include <immintrin.h>
#if defined(__AVX2__)
/* a zero result is +0, eight numbers (spu__x8_flush of spu_helpers.h; assembly, or the compiler leaves the addition out) */
static inline __attribute__((always_inline, unused)) __m256 v8_plus_zero(__m256 v)
{
    __asm__("vaddps %2, %1, %0" : "=x"(v) : "x"(v), "x"(_mm256_setzero_ps()));
    return v;
}
/* every processor with AVX2 has the half floats too, only the build's flags don't name them */
#define V8_F16C __attribute__((target("avx2,fma,f16c")))
#endif
#if !defined(__AVX2__) && (defined(__x86_64__) || defined(_M_X64))
#include <stdint.h>
#include <string.h>
#include "native_fma.h"
#define NATIVE_V8_HALVES 1
#define V8_F16C
#define V8_I static inline __attribute__((always_inline, unused))

typedef struct { __m128i l, h; } v8_i;
typedef struct { __m128 l, h; } v8_f;
typedef struct { __m128d l, h; } v8_d;

/* ---- 128 bits wide, of AVX2 (and of AVX, for sse42) ---- */
/* each number shifted by its own count; a count of 32 or more gives 0, as the instruction does */
V8_I __m128i v8_sllv(__m128i a, __m128i n)
{
    const __m128i ok = _mm_cmpeq_epi32(_mm_min_epu32(n, _mm_set1_epi32(31)), n);
    /* 2^n as a float, then a whole number (2^31 becomes 0x80000000, which is right) */
    const __m128i p = _mm_cvttps_epi32(_mm_castsi128_ps(_mm_slli_epi32(_mm_add_epi32(_mm_and_si128(n, ok), _mm_set1_epi32(127)), 23)));
    return _mm_and_si128(_mm_mullo_epi32(a, p), ok);
}
V8_I __m128i v8_srlv(__m128i a, __m128i n)
{
    const __m128i z = _mm_setzero_si128(), lo = _mm_unpacklo_epi32(n, z), hi = _mm_unpackhi_epi32(n, z);      /* a count is read as 64 bits */
    const __m128i r0 = _mm_srl_epi32(a, lo), r1 = _mm_srl_epi32(a, _mm_unpackhi_epi64(lo, z));
    const __m128i r2 = _mm_srl_epi32(a, hi), r3 = _mm_srl_epi32(a, _mm_unpackhi_epi64(hi, z));
    return _mm_blend_epi16(_mm_blend_epi16(r0, r1, 0x0C), _mm_blend_epi16(r2, r3, 0xC0), 0xF0);
}
/* (a constant mask, as the instruction's: a macro, since each bit counts twice) */
#define V8_B2(m) ((((m) & 1) * 3) | (((m) >> 1 & 1) * 12) | (((m) >> 2 & 1) * 48) | (((m) >> 3 & 1) * 192))
#undef _mm_blend_epi32
#define _mm_blend_epi32(a, b, m) _mm_blend_epi16((a), (b), V8_B2(m))
#define _mm_sllv_epi32 v8_sllv
#define _mm_srlv_epi32 v8_srlv
#define _mm_broadcastd_epi32(a) _mm_shuffle_epi32((a), 0)
#define _mm_broadcastss_ps(a) v8_dup((a))
V8_I __m128 v8_dup(__m128 a) { return _mm_shuffle_ps(a, a, 0); }
V8_I __m128 v8_fnmsub4(__m128 a, __m128 b, __m128 c)                                       /* -(a*b) - c */
{
#if defined(__FMA__)
    return _mm_fnmsub_ps(a, b, c);
#else
    return _mm_fnmadd_ps(a, b, _mm_xor_ps(c, _mm_castsi128_ps(_mm_set1_epi32((int)0x80000000u))));
#endif
}
#if !defined(__AVX__)
/* the predicates the natives use; the operands' order gives the ones SSE has no form for */
V8_I __m128 v8_cmp4(__m128 a, __m128 b, const int p)
{
    switch (p) {
    case _CMP_EQ_OQ: return _mm_cmpeq_ps(a, b);
    case _CMP_LT_OS: case _CMP_LT_OQ: return _mm_cmplt_ps(a, b);
    case _CMP_LE_OS: case _CMP_LE_OQ: return _mm_cmple_ps(a, b);
    case _CMP_GT_OS: case _CMP_GT_OQ: return _mm_cmplt_ps(b, a);
    case _CMP_GE_OS: case _CMP_GE_OQ: return _mm_cmple_ps(b, a);
    case _CMP_NEQ_UQ: return _mm_cmpneq_ps(a, b);
    case _CMP_NLT_US: case _CMP_NLT_UQ: return _mm_cmpnlt_ps(a, b);
    case _CMP_NLE_US: case _CMP_NLE_UQ: return _mm_cmpnle_ps(a, b);
    case _CMP_UNORD_Q: return _mm_cmpunord_ps(a, b);
    case _CMP_ORD_Q: return _mm_cmpord_ps(a, b);
    default: __builtin_trap();
    }
}
V8_I __m128d v8_cmp2(__m128d a, __m128d b, const int p)
{
    switch (p) {
    case _CMP_LT_OS: case _CMP_LT_OQ: return _mm_cmplt_pd(a, b);
    case _CMP_LE_OS: case _CMP_LE_OQ: return _mm_cmple_pd(a, b);
    case _CMP_GT_OS: case _CMP_GT_OQ: return _mm_cmplt_pd(b, a);
    case _CMP_GE_OS: case _CMP_GE_OQ: return _mm_cmple_pd(b, a);
    default: __builtin_trap();
    }
}
#undef _mm_cmp_ps
#define _mm_cmp_ps(a, b, p) v8_cmp4((a), (b), (p))
#undef _mm_cmp_pd
#define _mm_cmp_pd(a, b, p) v8_cmp2((a), (b), (p))
#undef _mm_permute_ps
#define _mm_permute_ps(a, m) _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(a), (m)))
#endif

/* half floats (F16C: every processor with AVX2 has it, one below need not), as the instructions give them; whatever the rounding mode is */
V8_I __m128 v8_from_half(__m128i h)
{
    const __m128i e = _mm_set1_epi32(0x7C00 << 13), w = _mm_unpacklo_epi16(h, _mm_setzero_si128());
    const __m128i a = _mm_slli_epi32(_mm_and_si128(w, _mm_set1_epi32(0x7FFF)), 13), x = _mm_and_si128(a, e);
    const __m128i top = _mm_cmpeq_epi32(x, e), low = _mm_cmpeq_epi32(x, _mm_setzero_si128());
    const __m128i nan = _mm_andnot_si128(_mm_cmpeq_epi32(a, e), _mm_and_si128(top, _mm_set1_epi32(0x00400000)));
    __m128i r = _mm_add_epi32(a, _mm_set1_epi32(112 << 23));
    r = _mm_or_si128(_mm_add_epi32(r, _mm_and_si128(top, _mm_set1_epi32(112 << 23))), nan);
    const __m128i s = _mm_castps_si128(_mm_sub_ps(_mm_castsi128_ps(_mm_add_epi32(r, _mm_set1_epi32(1 << 23))), _mm_castsi128_ps(_mm_set1_epi32(113 << 23))));
    r = _mm_blendv_epi8(r, s, low);
    return _mm_castsi128_ps(_mm_or_si128(r, _mm_slli_epi32(_mm_and_si128(w, _mm_set1_epi32(0x8000)), 16)));
}
V8_I __m128i v8_to_half(__m128 f)                                                          /* to the nearest */
{
    const __m128i u = _mm_castps_si128(f), a = _mm_and_si128(u, _mm_set1_epi32(0x7FFFFFFF)), sg = _mm_and_si128(_mm_srli_epi32(u, 16), _mm_set1_epi32(0x8000));
    __m128i r = _mm_sub_epi32(a, _mm_set1_epi32(112 << 23));
    r = _mm_srli_epi32(_mm_add_epi32(r, _mm_add_epi32(_mm_set1_epi32(0xFFF), _mm_and_si128(_mm_srli_epi32(r, 13), _mm_set1_epi32(1)))), 13);
    const __m128i tiny = _mm_cmpgt_epi32(_mm_set1_epi32(0x38800000), a), big = _mm_cmpgt_epi32(a, _mm_set1_epi32(0x477FFFFF)), nan = _mm_cmpgt_epi32(a, _mm_set1_epi32(0x7F800000));
    const __m128 am = _mm_blendv_ps(_mm_castsi128_ps(a), _mm_setzero_ps(), _mm_castsi128_ps(_mm_cmpgt_epi32(a, _mm_set1_epi32(0x38800000))));
    const __m128i d = _mm_cvttps_epi32(_mm_round_ps(_mm_mul_ps(am, _mm_set1_ps(16777216.0f)), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC));
    r = _mm_blendv_epi8(r, d, tiny);
    r = _mm_blendv_epi8(r, _mm_set1_epi32(0x7C00), big);
    r = _mm_blendv_epi8(r, _mm_or_si128(_mm_set1_epi32(0x7E00), _mm_and_si128(_mm_srli_epi32(a, 13), _mm_set1_epi32(0x3FF))), nan);
    r = _mm_or_si128(r, sg);
    return _mm_packus_epi32(r, _mm_setzero_si128());
}
#undef _mm_cvtph_ps
#define _mm_cvtph_ps(a) v8_from_half((a))
#undef _mm_cvtps_ph
#define _mm_cvtps_ph(a, to_the_nearest) v8_to_half((a))

/* ---- both halves ---- */
#define V8_II1(name, op)  V8_I v8_i name(v8_i a) { v8_i r; r.l = op(a.l); r.h = op(a.h); return r; }
#define V8_II2(name, op)  V8_I v8_i name(v8_i a, v8_i b) { v8_i r; r.l = op(a.l, b.l); r.h = op(a.h, b.h); return r; }
#define V8_IIN(name, op)  V8_I v8_i name(v8_i a, const int n) { v8_i r; r.l = op(a.l, n); r.h = op(a.h, n); return r; }
#define V8_FF2(name, op)  V8_I v8_f name(v8_f a, v8_f b) { v8_f r; r.l = op(a.l, b.l); r.h = op(a.h, b.h); return r; }
#define V8_FF3(name, op)  V8_I v8_f name(v8_f a, v8_f b, v8_f c) { v8_f r; r.l = op(a.l, b.l, c.l); r.h = op(a.h, b.h, c.h); return r; }
#define V8_DD2(name, op)  V8_I v8_d name(v8_d a, v8_d b) { v8_d r; r.l = op(a.l, b.l); r.h = op(a.h, b.h); return r; }

/* whole numbers */
V8_II2(v8_and_i, _mm_and_si128) V8_II2(v8_or_i, _mm_or_si128) V8_II2(v8_xor_i, _mm_xor_si128) V8_II2(v8_andnot_i, _mm_andnot_si128)
V8_II2(v8_add32, _mm_add_epi32) V8_II2(v8_sub32, _mm_sub_epi32) V8_II2(v8_mullo32, _mm_mullo_epi32) V8_II2(v8_mulu32, _mm_mul_epu32)
V8_II2(v8_add64, _mm_add_epi64) V8_II2(v8_sub64, _mm_sub_epi64) V8_II2(v8_madd16, _mm_madd_epi16)
V8_II2(v8_add8, _mm_add_epi8) V8_II2(v8_sub8, _mm_sub_epi8) V8_II2(v8_add16, _mm_add_epi16) V8_II2(v8_sub16, _mm_sub_epi16)
V8_II2(v8_max32, _mm_max_epi32) V8_II2(v8_min32, _mm_min_epi32) V8_II2(v8_maxu32, _mm_max_epu32) V8_II2(v8_minu32, _mm_min_epu32)
V8_II2(v8_maxu16, _mm_max_epu16) V8_II2(v8_minu16, _mm_min_epu16) V8_II2(v8_maddubs, _mm_maddubs_epi16) V8_II2(v8_mulhrs, _mm_mulhrs_epi16)
V8_II2(v8_eq32, _mm_cmpeq_epi32) V8_II2(v8_gt32, _mm_cmpgt_epi32) V8_II2(v8_gt64, _mm_cmpgt_epi64)
V8_II2(v8_eq8, _mm_cmpeq_epi8) V8_II2(v8_eq16, _mm_cmpeq_epi16) V8_II2(v8_gt16, _mm_cmpgt_epi16)
V8_II2(v8_unlo32, _mm_unpacklo_epi32) V8_II2(v8_unhi32, _mm_unpackhi_epi32) V8_II2(v8_unlo64, _mm_unpacklo_epi64) V8_II2(v8_unhi64, _mm_unpackhi_epi64)
V8_II2(v8_unlo16, _mm_unpacklo_epi16) V8_II2(v8_unhi16, _mm_unpackhi_epi16)
V8_II2(v8_packs32, _mm_packs_epi32) V8_II2(v8_packus32, _mm_packus_epi32) V8_II2(v8_packs16, _mm_packs_epi16) V8_II2(v8_packus16, _mm_packus_epi16)
V8_II2(v8_shuffle8, _mm_shuffle_epi8) V8_II2(v8_sllv32, v8_sllv) V8_II2(v8_srlv32, v8_srlv) V8_II1(v8_abs32, _mm_abs_epi32)
V8_IIN(v8_slli32, _mm_slli_epi32) V8_IIN(v8_srli32, _mm_srli_epi32) V8_IIN(v8_srai32, _mm_srai_epi32)
V8_IIN(v8_slli64, _mm_slli_epi64) V8_IIN(v8_srli64, _mm_srli_epi64) V8_IIN(v8_slli16, _mm_slli_epi16) V8_IIN(v8_srli16, _mm_srli_epi16)
V8_I v8_i v8_blendv8(v8_i a, v8_i b, v8_i m) { v8_i r; r.l = _mm_blendv_epi8(a.l, b.l, m.l); r.h = _mm_blendv_epi8(a.h, b.h, m.h); return r; }
V8_I v8_i v8_pair(__m128i l, __m128i h) { v8_i r; r.l = l; r.h = h; return r; }
V8_I v8_i v8_set1_32(int x) { const __m128i v = _mm_set1_epi32(x); return v8_pair(v, v); }
V8_I v8_i v8_set1_64(long long x) { const __m128i v = _mm_set1_epi64x(x); return v8_pair(v, v); }
V8_I v8_i v8_set1_16(short x) { const __m128i v = _mm_set1_epi16(x); return v8_pair(v, v); }
V8_I v8_i v8_set1_8(char x) { const __m128i v = _mm_set1_epi8(x); return v8_pair(v, v); }
V8_I v8_i v8_zero_i(void) { const __m128i v = _mm_setzero_si128(); return v8_pair(v, v); }
V8_I v8_i v8_dup_i(__m128i v) { return v8_pair(v, v); }
V8_I v8_i v8_dup32(__m128i v) { v = _mm_shuffle_epi32(v, 0); return v8_pair(v, v); }
V8_I v8_i v8_setr32(int a, int b, int c, int d, int e, int f, int g, int h) { return v8_pair(_mm_setr_epi32(a, b, c, d), _mm_setr_epi32(e, f, g, h)); }
V8_I v8_i v8_set64(long long d, long long c, long long b, long long a) { return v8_pair(_mm_set_epi64x(b, a), _mm_set_epi64x(d, c)); }
V8_I v8_i v8_setr8(char a0, char a1, char a2, char a3, char a4, char a5, char a6, char a7, char a8, char a9, char aa, char ab, char ac, char ad, char ae, char af,
                   char b0, char b1, char b2, char b3, char b4, char b5, char b6, char b7, char b8, char b9, char ba, char bb, char bc, char bd, char be, char bf)
{
    return v8_pair(_mm_setr_epi8(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, aa, ab, ac, ad, ae, af), _mm_setr_epi8(b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, ba, bb, bc, bd, be, bf));
}
V8_I v8_i v8_load_i(const void* p) { return v8_pair(_mm_loadu_si128((const __m128i*)p), _mm_loadu_si128((const __m128i*)p + 1)); }
V8_I void v8_store_i(void* p, v8_i a) { _mm_storeu_si128((__m128i*)p, a.l); _mm_storeu_si128((__m128i*)p + 1, a.h); }
V8_I __m128i v8_low_i(v8_i a) { return a.l; }
V8_I v8_i v8_low_only(__m128i a) { return v8_pair(a, _mm_setzero_si128()); }
V8_I int v8_testz(v8_i a, v8_i b) { return _mm_testz_si128(_mm_or_si128(_mm_and_si128(a.l, b.l), _mm_and_si128(a.h, b.h)), _mm_set1_epi32(-1)); }
V8_I int v8_mask8(v8_i a) { return (int)((unsigned)_mm_movemask_epi8(a.l) | (unsigned)_mm_movemask_epi8(a.h) << 16); }
V8_I v8_i v8_wide_u8(__m128i a) { return v8_pair(_mm_cvtepu8_epi32(a), _mm_cvtepu8_epi32(_mm_srli_si128(a, 4))); }
V8_I v8_i v8_wide_u16(__m128i a) { return v8_pair(_mm_cvtepu16_epi32(a), _mm_cvtepu16_epi32(_mm_srli_si128(a, 8))); }
V8_I v8_i v8_wide_s16(__m128i a) { return v8_pair(_mm_cvtepi16_epi32(a), _mm_cvtepi16_epi32(_mm_srli_si128(a, 8))); }
V8_I v8_i v8_wide_u32(__m128i a) { return v8_pair(_mm_cvtepu32_epi64(a), _mm_cvtepu32_epi64(_mm_srli_si128(a, 8))); }
V8_I v8_i v8_wide_s32(__m128i a) { return v8_pair(_mm_cvtepi32_epi64(a), _mm_cvtepi32_epi64(_mm_srli_si128(a, 8))); }
/* eight numbers picked from all eight, by an index each (its low three bits) */
V8_I v8_i v8_pick32(v8_i a, v8_i n)
{
    const __m128i four = _mm_set1_epi32(0x04040404), b0 = _mm_set1_epi32(0x03020100), seven = _mm_set1_epi32(3);
    const __m128i cl = _mm_add_epi32(_mm_mullo_epi32(_mm_and_si128(n.l, seven), four), b0), ch = _mm_add_epi32(_mm_mullo_epi32(_mm_and_si128(n.h, seven), four), b0);
    const __m128 ul = _mm_castsi128_ps(_mm_slli_epi32(n.l, 29)), uh = _mm_castsi128_ps(_mm_slli_epi32(n.h, 29));                 /* bit 2: the upper half */
    v8_i r;
    r.l = _mm_castps_si128(_mm_blendv_ps(_mm_castsi128_ps(_mm_shuffle_epi8(a.l, cl)), _mm_castsi128_ps(_mm_shuffle_epi8(a.h, cl)), ul));
    r.h = _mm_castps_si128(_mm_blendv_ps(_mm_castsi128_ps(_mm_shuffle_epi8(a.l, ch)), _mm_castsi128_ps(_mm_shuffle_epi8(a.h, ch)), uh));
    return r;
}
V8_I __m128i v8_half2(v8_i a, v8_i b, const int k) { return k & 8 ? _mm_setzero_si128() : (k & 3) == 0 ? a.l : (k & 3) == 1 ? a.h : (k & 3) == 2 ? b.l : b.h; }
V8_I v8_i v8_perm2(v8_i a, v8_i b, const int k) { return v8_pair(v8_half2(a, b, k), v8_half2(a, b, k >> 4)); }
V8_I long long v8_q(v8_i a, const int k) { return (k & 3) == 0 ? _mm_cvtsi128_si64(a.l) : (k & 3) == 1 ? _mm_extract_epi64(a.l, 1) : (k & 3) == 2 ? _mm_cvtsi128_si64(a.h) : _mm_extract_epi64(a.h, 1); }
V8_I v8_i v8_perm4(v8_i a, const int k)
{
    const __m128i q[2] = { a.l, a.h };
#define V8_Q(n) ((n) & 1 ? _mm_unpackhi_epi64(q[((n) & 3) >> 1], q[((n) & 3) >> 1]) : q[((n) & 3) >> 1])
    const __m128i w0 = V8_Q(k), w1 = V8_Q(k >> 2), w2 = V8_Q(k >> 4), w3 = V8_Q(k >> 6);
#undef V8_Q
    return v8_pair(_mm_unpacklo_epi64(w0, w1), _mm_unpacklo_epi64(w2, w3));
}
V8_I v8_i v8_gather64(const void* p, __m128i n, const int scale)                                /* four of eight bytes */
{
    int k[4]; long long r[4];
    _mm_storeu_si128((__m128i*)k, n);
    for (int i = 0; i < 4; i++) memcpy(&r[i], (const char*)p + (long long)k[i] * scale, 8);
    return v8_load_i(r);
}
/* only the marked numbers are read or written (the others may lie outside the memory) */
V8_I __m128i v8_mload4(const int* p, __m128i m)
{
#if defined(__AVX__)
    return _mm_castps_si128(_mm_maskload_ps((const float*)p, m));
#else
    int k[4], r[4]; _mm_storeu_si128((__m128i*)k, m);
    for (int i = 0; i < 4; i++) r[i] = k[i] < 0 ? p[i] : 0;
    return _mm_loadu_si128((const __m128i*)r);
#endif
}
V8_I void v8_mstore4(int* p, __m128i m, __m128i v)
{
#if defined(__AVX__)
    _mm_maskstore_ps((float*)p, m, _mm_castsi128_ps(v));
#else
    int k[4], r[4]; _mm_storeu_si128((__m128i*)k, m); _mm_storeu_si128((__m128i*)r, v);
    for (int i = 0; i < 4; i++) if (k[i] < 0) p[i] = r[i];
#endif
}
V8_I v8_i v8_mload(const int* p, v8_i m) { return v8_pair(v8_mload4(p, m.l), v8_mload4(p + 4, m.h)); }
V8_I void v8_mstore(int* p, v8_i m, v8_i v) { v8_mstore4(p, m.l, v.l); v8_mstore4(p + 4, m.h, v.h); }

/* floats */
V8_FF2(v8_add, _mm_add_ps) V8_FF2(v8_sub, _mm_sub_ps) V8_FF2(v8_mul, _mm_mul_ps) V8_FF2(v8_div, _mm_div_ps) V8_FF2(v8_min, _mm_min_ps) V8_FF2(v8_max, _mm_max_ps)
V8_FF2(v8_and, _mm_and_ps) V8_FF2(v8_or, _mm_or_ps) V8_FF2(v8_xor, _mm_xor_ps) V8_FF2(v8_andnot, _mm_andnot_ps)
V8_FF2(v8_unlo, _mm_unpacklo_ps) V8_FF2(v8_unhi, _mm_unpackhi_ps)
V8_FF3(v8_fmadd, _mm_fmadd_ps) V8_FF3(v8_fmsub, _mm_fmsub_ps) V8_FF3(v8_fnmadd, _mm_fnmadd_ps) V8_FF3(v8_fnmsub, v8_fnmsub4) V8_FF3(v8_blendv, _mm_blendv_ps)
V8_I v8_f v8_pairf(__m128 l, __m128 h) { v8_f r; r.l = l; r.h = h; return r; }
V8_I v8_f v8_set1(float x) { const __m128 v = _mm_set1_ps(x); return v8_pairf(v, v); }
V8_I v8_f v8_zero(void) { const __m128 v = _mm_setzero_ps(); return v8_pairf(v, v); }
V8_I v8_f v8_dupf(__m128 v) { v = _mm_shuffle_ps(v, v, 0); return v8_pairf(v, v); }
V8_I v8_f v8_bcast4(const __m128* p) { const __m128 v = _mm_loadu_ps((const float*)p); return v8_pairf(v, v); }
V8_I v8_f v8_setr(float a, float b, float c, float d, float e, float f, float g, float h) { return v8_pairf(_mm_setr_ps(a, b, c, d), _mm_setr_ps(e, f, g, h)); }
V8_I v8_f v8_load(const float* p) { return v8_pairf(_mm_loadu_ps(p), _mm_loadu_ps(p + 4)); }
V8_I void v8_store(float* p, v8_f a) { _mm_storeu_ps(p, a.l); _mm_storeu_ps(p + 4, a.h); }
V8_I __m128 v8_low(v8_f a) { return a.l; }
V8_I int v8_mask(v8_f a) { return _mm_movemask_ps(a.l) | _mm_movemask_ps(a.h) << 4; }
V8_I v8_f v8_rsqrt(v8_f a) { return v8_pairf(_mm_rsqrt_ps(a.l), _mm_rsqrt_ps(a.h)); }
V8_I v8_f v8_sqrt(v8_f a) { return v8_pairf(_mm_sqrt_ps(a.l), _mm_sqrt_ps(a.h)); }
V8_I v8_f v8_i2f(v8_i a) { return v8_pairf(_mm_cvtepi32_ps(a.l), _mm_cvtepi32_ps(a.h)); }
V8_I v8_i v8_f2i(v8_f a) { return v8_pair(_mm_cvtps_epi32(a.l), _mm_cvtps_epi32(a.h)); }
V8_I v8_i v8_f2it(v8_f a) { return v8_pair(_mm_cvttps_epi32(a.l), _mm_cvttps_epi32(a.h)); }
V8_I v8_i v8_fi(v8_f a) { return v8_pair(_mm_castps_si128(a.l), _mm_castps_si128(a.h)); }
V8_I v8_f v8_if(v8_i a) { return v8_pairf(_mm_castsi128_ps(a.l), _mm_castsi128_ps(a.h)); }
V8_I v8_f v8_pickf(v8_f a, v8_i n) { return v8_if(v8_pick32(v8_fi(a), n)); }
V8_I v8_f v8_gather(const float* p, v8_i n, const int scale)
{
    int k[8]; float r[8];
    v8_store_i(k, n);
    for (int i = 0; i < 8; i++) memcpy(&r[i], (const char*)p + (long long)k[i] * scale, 4);
    return v8_load(r);
}

/* spu_helpers.h has these under another name below AVX2 */
#define spu__x8_flush spu__x4_flush
#define spu__x8_inrange spu__x4_inrange
#define spu__x8_all4 spu__x4_all4
#define v8_plus_zero(v) ({ const v8_f a_ = (v); v8_pairf(_mm_castsi128_ps(spu__x4_flush(_mm_castps_si128(a_.l))), _mm_castsi128_ps(spu__x4_flush(_mm_castps_si128(a_.h)))); })

/* doubles */
V8_DD2(v8_addd, _mm_add_pd) V8_DD2(v8_subd, _mm_sub_pd) V8_DD2(v8_muld, _mm_mul_pd) V8_DD2(v8_mind, _mm_min_pd) V8_DD2(v8_maxd, _mm_max_pd) V8_DD2(v8_andd, _mm_and_pd)
V8_I v8_d v8_zerod(void) { v8_d r; r.l = r.h = _mm_setzero_pd(); return r; }
V8_I v8_d v8_id(v8_i a) { v8_d r; r.l = _mm_castsi128_pd(a.l); r.h = _mm_castsi128_pd(a.h); return r; }
V8_I v8_i v8_di(v8_d a) { return v8_pair(_mm_castpd_si128(a.l), _mm_castpd_si128(a.h)); }

/* ---- AVX2's names (some are macros in the compiler's header: a constant must stay one) ---- */
#define __m256i v8_i
#define __m256  v8_f
#define __m256d v8_d

#define _mm256_and_si256 v8_and_i
#define _mm256_or_si256 v8_or_i
#define _mm256_xor_si256 v8_xor_i
#define _mm256_andnot_si256 v8_andnot_i
#define _mm256_add_epi8 v8_add8
#define _mm256_sub_epi8 v8_sub8
#define _mm256_add_epi16 v8_add16
#define _mm256_sub_epi16 v8_sub16
#define _mm256_add_epi32 v8_add32
#define _mm256_sub_epi32 v8_sub32
#define _mm256_add_epi64 v8_add64
#define _mm256_sub_epi64 v8_sub64
#define _mm256_mullo_epi32 v8_mullo32
#define _mm256_mul_epu32 v8_mulu32
#define _mm256_madd_epi16 v8_madd16
#define _mm256_maddubs_epi16 v8_maddubs
#define _mm256_mulhrs_epi16 v8_mulhrs
#define _mm256_max_epi32 v8_max32
#define _mm256_min_epi32 v8_min32
#define _mm256_max_epu32 v8_maxu32
#define _mm256_min_epu32 v8_minu32
#define _mm256_max_epu16 v8_maxu16
#define _mm256_min_epu16 v8_minu16
#define _mm256_abs_epi32 v8_abs32
#define _mm256_cmpeq_epi8 v8_eq8
#define _mm256_cmpeq_epi16 v8_eq16
#define _mm256_cmpeq_epi32 v8_eq32
#define _mm256_cmpgt_epi16 v8_gt16
#define _mm256_cmpgt_epi32 v8_gt32
#define _mm256_cmpgt_epi64 v8_gt64
#define _mm256_unpacklo_epi16 v8_unlo16
#define _mm256_unpackhi_epi16 v8_unhi16
#define _mm256_unpacklo_epi32 v8_unlo32
#define _mm256_unpackhi_epi32 v8_unhi32
#define _mm256_unpacklo_epi64 v8_unlo64
#define _mm256_unpackhi_epi64 v8_unhi64
#define _mm256_packs_epi32 v8_packs32
#define _mm256_packus_epi32 v8_packus32
#define _mm256_packs_epi16 v8_packs16
#define _mm256_packus_epi16 v8_packus16
#define _mm256_shuffle_epi8 v8_shuffle8
#define _mm256_sllv_epi32 v8_sllv32
#define _mm256_srlv_epi32 v8_srlv32
#define _mm256_slli_epi16 v8_slli16
#define _mm256_srli_epi16 v8_srli16
#define _mm256_slli_epi32 v8_slli32
#define _mm256_srli_epi32 v8_srli32
#define _mm256_srai_epi32 v8_srai32
#define _mm256_slli_epi64 v8_slli64
#define _mm256_srli_epi64 v8_srli64
#define _mm256_blendv_epi8 v8_blendv8
#define _mm256_set1_epi8 v8_set1_8
#define _mm256_set1_epi16 v8_set1_16
#define _mm256_set1_epi32 v8_set1_32
#define _mm256_set1_epi64x v8_set1_64
#define _mm256_setzero_si256 v8_zero_i
#define _mm256_setr_epi8 v8_setr8
#define _mm256_setr_epi32 v8_setr32
#define _mm256_set_epi64x v8_set64
#define _mm256_setr_m128i(l, h) v8_pair((l), (h))
#define _mm256_set_m128i(h, l) v8_pair((l), (h))
#define _mm256_broadcastsi128_si256 v8_dup_i
#define _mm256_broadcastd_epi32 v8_dup32
#define _mm256_loadu_si256 v8_load_i
#define _mm256_load_si256 v8_load_i
#define _mm256_storeu_si256 v8_store_i
#define _mm256_store_si256 v8_store_i
#define _mm256_castsi256_si128 v8_low_i
#define _mm256_castsi128_si256 v8_low_only
#define _mm256_zextsi128_si256 v8_low_only
#define _mm256_testz_si256 v8_testz
#define _mm256_movemask_epi8 v8_mask8
#define _mm256_cvtepu8_epi32 v8_wide_u8
#define _mm256_cvtepu16_epi32 v8_wide_u16
#define _mm256_cvtepi16_epi32 v8_wide_s16
#define _mm256_cvtepi32_epi64 v8_wide_s32
#define _mm256_cvtepu32_epi64 v8_wide_u32
#undef _mm256_i32gather_epi64
#define _mm256_i32gather_epi64(p, n, s) v8_gather64((p), (n), (s))
#define _mm256_permutevar8x32_epi32 v8_pick32
#define _mm256_maskload_epi32(p, m) v8_mload((const int*)(p), (m))
#define _mm256_maskstore_epi32(p, m, v) v8_mstore((int*)(p), (m), (v))
#undef _mm256_shuffle_epi32
#define _mm256_shuffle_epi32(a, m) ({ const v8_i a_ = (a); v8_pair(_mm_shuffle_epi32(a_.l, (m)), _mm_shuffle_epi32(a_.h, (m))); })
#undef _mm256_alignr_epi8
#define _mm256_alignr_epi8(a, b, n) ({ const v8_i a_ = (a), b_ = (b); v8_pair(_mm_alignr_epi8(a_.l, b_.l, (n)), _mm_alignr_epi8(a_.h, b_.h, (n))); })
#undef _mm256_slli_si256
#define _mm256_slli_si256(a, n) ({ const v8_i a_ = (a); v8_pair(_mm_slli_si128(a_.l, (n)), _mm_slli_si128(a_.h, (n))); })
#undef _mm256_srli_si256
#define _mm256_srli_si256(a, n) ({ const v8_i a_ = (a); v8_pair(_mm_srli_si128(a_.l, (n)), _mm_srli_si128(a_.h, (n))); })
#undef _mm256_blend_epi16
#define _mm256_blend_epi16(a, b, m) ({ const v8_i a_ = (a), b_ = (b); v8_pair(_mm_blend_epi16(a_.l, b_.l, (m)), _mm_blend_epi16(a_.h, b_.h, (m))); })
#undef _mm256_blend_epi32
#define _mm256_blend_epi32(a, b, m) ({ const v8_i a_ = (a), b_ = (b); v8_pair(_mm_blend_epi16(a_.l, b_.l, V8_B2(m)), _mm_blend_epi16(a_.h, b_.h, V8_B2((m) >> 4))); })
#undef _mm256_extracti128_si256
#define _mm256_extracti128_si256(a, k) ({ const v8_i a_ = (a); (k) ? a_.h : a_.l; })
#undef _mm256_inserti128_si256
#define _mm256_inserti128_si256(a, b, k) ({ v8_i a_ = (a); if (k) a_.h = (b); else a_.l = (b); a_; })
#undef _mm256_permute2x128_si256
#define _mm256_permute2x128_si256(a, b, k) v8_perm2((a), (b), (k))
#undef _mm256_permute4x64_epi64
#define _mm256_permute4x64_epi64(a, k) v8_perm4((a), (k))
#undef _mm256_permute4x64_pd
#define _mm256_permute4x64_pd(a, k) v8_id(v8_perm4(v8_di(a), (k)))

#define _mm256_add_ps v8_add
#define _mm256_sub_ps v8_sub
#define _mm256_mul_ps v8_mul
#define _mm256_div_ps v8_div
#define _mm256_min_ps v8_min
#define _mm256_max_ps v8_max
#define _mm256_and_ps v8_and
#define _mm256_or_ps v8_or
#define _mm256_xor_ps v8_xor
#define _mm256_andnot_ps v8_andnot
#define _mm256_unpacklo_ps v8_unlo
#define _mm256_unpackhi_ps v8_unhi
#define _mm256_fmadd_ps v8_fmadd
#define _mm256_fmsub_ps v8_fmsub
#define _mm256_fnmadd_ps v8_fnmadd
#define _mm256_fnmsub_ps v8_fnmsub
#define _mm256_blendv_ps v8_blendv
#define _mm256_set1_ps v8_set1
#define _mm256_setzero_ps v8_zero
#define _mm256_setr_ps v8_setr
#define _mm256_set_m128(h, l) v8_pairf((l), (h))
#define _mm256_setr_m128(l, h) v8_pairf((l), (h))
#define _mm256_broadcast_ss(p) v8_set1(*(p))
#define _mm256_broadcast_ps v8_bcast4
#define _mm256_broadcastss_ps v8_dupf
#define _mm256_load_ps v8_load
#define _mm256_loadu_ps v8_load
#define _mm256_store_ps v8_store
#define _mm256_storeu_ps v8_store
#define _mm256_castps256_ps128 v8_low
#define _mm256_castps128_ps256(a) v8_pairf((a), _mm_setzero_ps())
#define _mm256_movemask_ps v8_mask
#define _mm256_rsqrt_ps v8_rsqrt
#define _mm256_sqrt_ps v8_sqrt
#define _mm256_cvtepi32_ps v8_i2f
#define _mm256_cvtps_epi32 v8_f2i
#define _mm256_cvttps_epi32 v8_f2it
#define _mm256_castps_si256 v8_fi
#define _mm256_castsi256_ps v8_if
#define _mm256_permutevar8x32_ps v8_pickf
#undef _mm256_i32gather_ps
#define _mm256_i32gather_ps(p, n, s) v8_gather((p), (n), (s))
#undef _mm256_cmp_ps
#define _mm256_cmp_ps(a, b, p) ({ const v8_f a_ = (a), b_ = (b); v8_pairf(_mm_cmp_ps(a_.l, b_.l, p), _mm_cmp_ps(a_.h, b_.h, p)); })
#undef _mm256_round_ps
#define _mm256_round_ps(a, m) ({ const v8_f a_ = (a); v8_pairf(_mm_round_ps(a_.l, (m)), _mm_round_ps(a_.h, (m))); })
#undef _mm256_shuffle_ps
#define _mm256_shuffle_ps(a, b, m) ({ const v8_f a_ = (a), b_ = (b); v8_pairf(_mm_shuffle_ps(a_.l, b_.l, (m)), _mm_shuffle_ps(a_.h, b_.h, (m))); })
#undef _mm256_permute_ps
#define _mm256_permute_ps(a, m) ({ const v8_f a_ = (a); v8_pairf(_mm_shuffle_ps(a_.l, a_.l, (m)), _mm_shuffle_ps(a_.h, a_.h, (m))); })
#undef _mm256_blend_ps
#define _mm256_blend_ps(a, b, m) ({ const v8_f a_ = (a), b_ = (b); v8_pairf(_mm_blend_ps(a_.l, b_.l, (m) & 15), _mm_blend_ps(a_.h, b_.h, (m) >> 4 & 15)); })
#undef _mm256_extractf128_ps
#define _mm256_extractf128_ps(a, k) ({ const v8_f a_ = (a); (k) ? a_.h : a_.l; })
#undef _mm256_insertf128_ps
#define _mm256_insertf128_ps(a, b, k) ({ v8_f a_ = (a); if (k) a_.h = (b); else a_.l = (b); a_; })

#define _mm256_add_pd v8_addd
#define _mm256_sub_pd v8_subd
#define _mm256_mul_pd v8_muld
#define _mm256_min_pd v8_mind
#define _mm256_max_pd v8_maxd
#define _mm256_and_pd v8_andd
#define _mm256_setzero_pd v8_zerod
#define _mm256_castsi256_pd v8_id
#define _mm256_castpd_si256 v8_di
#undef _mm256_cmp_pd
#define _mm256_cmp_pd(a, b, p) ({ const v8_d a_ = (a), b_ = (b); v8_d r_; r_.l = _mm_cmp_pd(a_.l, b_.l, p); r_.h = _mm_cmp_pd(a_.h, b_.h, p); r_; })
#endif
#endif
