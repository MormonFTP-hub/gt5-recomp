/*
 * drawless_key.h -- GT5_DRAWLESS=3 / 4 (native_w018CAD00.c): the key of the vertex block the geometry job
 * w018CAD00 is about to convert, from its local store at op 42's first call of 0x57D8. Plain C on the local
 * store's bytes and a few register words, so the unit test (wip_v0102\overhaul\drawless\tools\dlk_test.c)
 * runs it on captured jobs outside the game.
 *
 * At that call (op 42's attribute loop, 0x5C58..0x5C9C; r0 = 0x5C90): r3 = the attribute's descriptor (the
 * first: +4 into the stream's), r4 = ctx+0x2A0, r8 = ctx+0x260 (the decoded attribute table), r9 = the output
 * block (the allocator's answer), r10 = its stride, r11 = the vertex map (u16 a vertex), r12 = the vertices
 * rounded up to 4, r13 = 0 unless the program names a converter of its own (ctx+0x320+4*slot), r82 = the
 * attribute's number from 1, r91 = the attributes. The block is r12 * r10 bytes.
 * The key: XXH64, chained, over the program (the job's copy, ctx+0x1C0, up to its end op), the input block
 * [op 7's argument, op 12's argument + 16) (ctx+0x90 = the input block), the vertex map [r11, + 2 * r12) and the
 * stream's attribute descriptors [r3 - 4, + 4 + 4 * r91); k1 = block size | stride << 32 | attributes << 48.
 * Why those bytes are enough: wip_v0102\overhaul\drawless\tools (spu_taint.py, key_check.py, perturb.py) and the
 * comment at native_w018CAD00.c's GT5_DRAWLESS=3 / 4.
 */
#ifndef DRAWLESS_KEY_H
#define DRAWLESS_KEY_H
#include <stdint.h>
#include <string.h>

#define DLK_LS 0x40000u

/* XXH64 (the reference algorithm, little-endian reads); chained by passing the last result as the seed */
#define DLK_P1 0x9E3779B185EBCA87ull
#define DLK_P2 0xC2B2AE3D27D4EB4Full
#define DLK_P3 0x165667B19E3779F9ull
#define DLK_P4 0x85EBCA77C2B2AE63ull
#define DLK_P5 0x27D4EB2F165667C5ull
static inline uint64_t dlk_rotl(uint64_t x, int r) { return (x << r) | (x >> (64 - r)); }
static inline uint64_t dlk_round(uint64_t acc, uint64_t in) { acc += in * DLK_P2; acc = dlk_rotl(acc, 31); return acc * DLK_P1; }
static inline uint64_t dlk_merge(uint64_t acc, uint64_t v) { acc ^= dlk_round(0, v); return acc * DLK_P1 + DLK_P4; }
static inline uint64_t dlk_xxh64(const uint8_t* p, uint32_t len, uint64_t seed)
{
    const uint8_t* const end = p + len;
    uint64_t h;
    if (len >= 32) {
        uint64_t v1 = seed + DLK_P1 + DLK_P2, v2 = seed + DLK_P2, v3 = seed, v4 = seed - DLK_P1;
        const uint8_t* const lim = end - 32;
        do {
            uint64_t a, b, c, d;
            memcpy(&a, p, 8); memcpy(&b, p + 8, 8); memcpy(&c, p + 16, 8); memcpy(&d, p + 24, 8);
            v1 = dlk_round(v1, a); v2 = dlk_round(v2, b); v3 = dlk_round(v3, c); v4 = dlk_round(v4, d);
            p += 32;
        } while (p <= lim);
        h = dlk_rotl(v1, 1) + dlk_rotl(v2, 7) + dlk_rotl(v3, 12) + dlk_rotl(v4, 18);
        h = dlk_merge(h, v1); h = dlk_merge(h, v2); h = dlk_merge(h, v3); h = dlk_merge(h, v4);
    } else {
        h = seed + DLK_P5;
    }
    h += (uint64_t)len;
    while (p + 8 <= end) { uint64_t k; memcpy(&k, p, 8); h ^= dlk_round(0, k); h = dlk_rotl(h, 27) * DLK_P1 + DLK_P4; p += 8; }
    if (p + 4 <= end) { uint32_t k; memcpy(&k, p, 4); h ^= (uint64_t)k * DLK_P1; h = dlk_rotl(h, 23) * DLK_P2 + DLK_P3; p += 4; }
    while (p < end) { h ^= (uint64_t)(*p) * DLK_P5; h = dlk_rotl(h, 11) * DLK_P1; p++; }
    h ^= h >> 33; h *= DLK_P2; h ^= h >> 29; h *= DLK_P3; h ^= h >> 32;
    return h;
}

static inline uint32_t dlk_be32(const uint8_t* ls, uint32_t a)
{
    a &= (DLK_LS - 1u) & ~3u;
    return ((uint32_t)ls[a] << 24) | ((uint32_t)ls[a + 1] << 16) | ((uint32_t)ls[a + 2] << 8) | ls[a + 3];
}
static inline uint32_t dlk_be16(const uint8_t* ls, uint32_t a)
{
    a &= (DLK_LS - 1u) & ~1u;
    return ((uint32_t)ls[a] << 8) | ls[a + 1];
}

/* the register words the key reads (word 0 of each) */
typedef struct { uint32_t r0, r3, r4, r8, r9, r10, r11, r12, r13, r82, r91; } dlk_regs;
typedef struct {
    uint64_t k0, k1;
    uint32_t ctx, out, size, stride, nattr, icount;   /* icount: the indices op 39 kept (ctx+0x114 - ctx+0x118) */
    uint32_t prog, prog_len, in_lo, in_hi, nops;
    uint32_t a7, a12, a14, a15, a19;                   /* first arguments: static range, camera, batch matrix, op 19's block */
    uint8_t ops[32];
} dlk_job;

enum { DLK_OK = 0, DLK_PROGRAM = 1, DLK_GUARD = 2 };

/* the op sequences the skip knows (23 of the 24 captured jobs; those are the process's first w018CAD00 jobs, a
 * car on show: a race's jobs run other programs, see native_w018CAD00.c) */
static const uint8_t k_dlk_prog_a[] = { 4, 7, 8, 9, 10, 12, 43, 14, 15, 19, 31, 44, 37, 39, 42, 0 };
static const uint8_t k_dlk_prog_b[] = { 4, 7, 8, 10, 12, 14, 15, 19, 31, 37, 39, 42, 0 };

/* the block's place, size and index count only (what every mode counts): DLK_GUARD when out of range */
static inline int dlk_block(const uint8_t* ls, const dlk_regs* r, dlk_job* j)
{
    memset(j, 0, sizeof *j);
    const uint32_t c = r->r8 - 0x260u;
    if ((c & 15u) || c < 0x10000u || c + 0x800u > DLK_LS || r->r4 != c + 0x2A0u) return DLK_GUARD;
    if (r->r10 == 0 || r->r10 > 255u || (r->r12 & 3u) || r->r12 == 0 || r->r12 > 0x10000u) return DLK_GUARD;
    const uint32_t size = r->r12 * r->r10;
    if (size > 30720u || (r->r9 & 15u) || r->r9 >= DLK_LS || r->r9 + size > DLK_LS) return DLK_GUARD;
    j->ctx = c; j->out = r->r9; j->size = size; j->stride = r->r10; j->nattr = r->r91;
    j->icount = dlk_be32(ls, c + 0x114u) - dlk_be32(ls, c + 0x118u);
    return DLK_OK;
}

/* the program (the job's copy, ctx+0x1C0): halfword records from P + 2, op in the high byte, the record's halfwords
 * at 0x10A00 + op. Fills ops, nops, prog, prog_len and the first arguments of ops 7, 12, 14, 15, 19 (after
 * dlk_block). DLK_PROGRAM: not a program this parser reads (ops/nops hold what was read). */
static inline int dlk_prog(const uint8_t* ls, dlk_job* j)
{
    const uint32_t p = dlk_be32(ls, j->ctx + 0x1C0u);
    if (p >= DLK_LS - 0x100u) return DLK_GUARD;
    uint32_t cur = 0, n = 0;
    for (;;) {
        const uint32_t a = p + 2u + cur;
        if (a + 4u > DLK_LS) { j->nops = n; return DLK_PROGRAM; }
        const uint32_t op = ls[a];
        const uint32_t hw = ls[0x10A00u + (op & 0x3Fu)];
        if (op > 47u || hw == 0 || hw > 8u || a + 2u * hw > DLK_LS || n >= 32u) { j->nops = n; return DLK_PROGRAM; }
        j->ops[n++] = (uint8_t)op;
        const uint32_t arg = dlk_be16(ls, a + 2u);
        if (op == 7u) j->a7 = arg;
        else if (op == 12u) j->a12 = arg;
        else if (op == 14u) j->a14 = arg;
        else if (op == 15u) j->a15 = arg;
        else if (op == 19u) j->a19 = arg;
        cur += 2u * hw;
        if (op == 0) break;
    }
    j->nops = n; j->prog = p + 2u; j->prog_len = cur;
    return DLK_OK;
}
static inline int dlk_known(const dlk_job* j)
{
    return (j->nops == sizeof k_dlk_prog_a && !memcmp(j->ops, k_dlk_prog_a, j->nops)) ||
           (j->nops == sizeof k_dlk_prog_b && !memcmp(j->ops, k_dlk_prog_b, j->nops));
}

/* the hash over the program, input [op 7's argument, op 12's argument + 16), the vertex map and the attribute
 * descriptors (after dlk_block and dlk_prog): the key of a known program, the batch's identity for any other */
static inline int dlk_hash(const uint8_t* ls, const dlk_regs* r, dlk_job* j)
{
    const uint32_t c = j->ctx;
    if (r->r82 != 1u || r->r91 == 0 || r->r91 > 16u) return DLK_GUARD;
    const uint32_t in = dlk_be32(ls, c + 0x90u);
    const uint32_t lo = in + j->a7, hi = in + j->a12 + 16u;
    if ((in & 15u) || j->a7 == 0 || lo >= hi || hi > c || hi - lo > 0x8000u) return DLK_GUARD;
    const uint32_t tab = r->r11, desc = r->r3 - 4u;
    if (tab >= DLK_LS || tab + 2u * r->r12 > DLK_LS || desc >= DLK_LS || desc + 4u + 4u * r->r91 > DLK_LS) return DLK_GUARD;
    j->in_lo = lo; j->in_hi = hi;
    uint64_t h = dlk_xxh64(ls + j->prog, j->prog_len, 0x44524157u);   /* "DRAW" */
    h = dlk_xxh64(ls + lo, hi - lo, h);
    h = dlk_xxh64(ls + tab, 2u * r->r12, h);
    h = dlk_xxh64(ls + desc, 4u + 4u * r->r91, h);
    j->k0 = h;
    j->k1 = (uint64_t)j->size | ((uint64_t)j->stride << 32) | ((uint64_t)r->r91 << 48);
    return DLK_OK;
}

/* the whole key; DLK_PROGRAM: another program, DLK_GUARD: something out of range (the ordinary job runs) */
static inline int dlk_key(const uint8_t* ls, const dlk_regs* r, dlk_job* j)
{
    int e = dlk_block(ls, r, j);
    if (e != DLK_OK) return e;
    if (r->r13 != 0 || r->r82 != 1u || r->r91 == 0 || r->r91 > 16u) return DLK_GUARD;
    if ((e = dlk_prog(ls, j)) != DLK_OK) return e;
    if (!dlk_known(j)) return DLK_PROGRAM;
    return dlk_hash(ls, r, j);
}

/* GT5_DRAWLESS diagnostics (1-4): which batches are followed, the same ones every frame. From the program, the
 * block's shape and the first 64 static bytes only (cheap), so a batch is always or never in the sample. */
static inline uint64_t dlk_sample(const uint8_t* ls, const dlk_regs* r, const dlk_job* j)
{
    uint64_t h = dlk_xxh64(ls + j->prog, j->prog_len, ((uint64_t)r->r12 << 8) | r->r10);
    const uint32_t in = dlk_be32(ls, j->ctx + 0x90u);
    if (j->a7 && !(in & 15u) && in + j->a7 + 64u <= j->ctx) h = dlk_xxh64(ls + in + j->a7, 64u, h);
    return h;
}

/* ---- the kept blocks: stripes of a ring with a few slots each; the caller holds the stripe's lock --------
 * pos counts bytes from the stripe's first byte ever written; an entry's bytes are intact while
 * pos + DLK_RING >= tail (a later block only reaches them by going a whole ring further). A block never wraps
 * the ring's end (it starts at the next lap instead). */
#define DLK_RING (1u << 20)
#define DLK_SLOTS 256u
#define DLK_MAX 32768u
typedef struct { uint64_t k0, k1, pos; } dlk_ent;
typedef struct { volatile long lock; uint64_t tail; uint8_t* ring; dlk_ent e[DLK_SLOTS]; } dlk_stripe;

#if defined(_M_X64) || defined(__x86_64__)
#  include <immintrin.h>
#  define DLK_PAUSE() _mm_pause()
#else
#  define DLK_PAUSE() ((void)0)
#endif
static inline void dlk_lock(dlk_stripe* s)
{
    while (__atomic_exchange_n(&s->lock, 1L, __ATOMIC_ACQUIRE))
        while (__atomic_load_n(&s->lock, __ATOMIC_RELAXED)) DLK_PAUSE();
}
static inline void dlk_unlock(dlk_stripe* s) { __atomic_store_n(&s->lock, 0L, __ATOMIC_RELEASE); }

/* the entry with this key whose bytes are all still in the ring, or NULL */
static inline dlk_ent* dlk_find(dlk_stripe* s, uint64_t k0, uint64_t k1)
{
    for (uint32_t i = 0; i < 8u; i++) {
        dlk_ent* e = &s->e[(k0 + i) & (DLK_SLOTS - 1u)];
        if (e->k0 == k0 && e->k1 == k1 && e->k1 != 0 && e->pos + DLK_RING >= s->tail) return e;
    }
    return NULL;
}
static inline const uint8_t* dlk_bytes(const dlk_stripe* s, const dlk_ent* e) { return s->ring + e->pos % DLK_RING; }

/* keep len (<= DLK_MAX) bytes under the key; the slot: the same key's, else an empty one, else one whose bytes
 * are gone, else the oldest of the 8 the key may use */
static inline void dlk_store(dlk_stripe* s, uint64_t k0, uint64_t k1, const uint8_t* src, uint32_t len)
{
    uint64_t pos = s->tail;
    if ((uint32_t)(pos % DLK_RING) + len > DLK_RING) pos = (pos / DLK_RING + 1u) * DLK_RING;
    memcpy(s->ring + pos % DLK_RING, src, len);
    s->tail = pos + len;
    dlk_ent* best = NULL;
    int best_rank = 3;
    for (uint32_t i = 0; i < 8u; i++) {
        dlk_ent* e = &s->e[(k0 + i) & (DLK_SLOTS - 1u)];
        if (e->k0 == k0 && e->k1 == k1) { best = e; break; }
        const int rank = e->k1 == 0 ? 0 : e->pos + DLK_RING < s->tail ? 1 : 2;
        if (rank < best_rank || (rank == 2 && best_rank == 2 && e->pos < best->pos)) { best = e; best_rank = rank; }
    }
    best->k0 = k0; best->k1 = k1; best->pos = pos;
}

#endif
