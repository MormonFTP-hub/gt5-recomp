/* skept_dear.h -- is a kept model worth keeping? The rule alone, for native_skept.h; test: GT5/linux/test_skept_dear.cpp.
 *
 * To record a part again costs the drawing thread about as much as drawing some four parts from what was kept saves it. So a recording counts
 * SKD_RECORD, and every part that goes out as it was kept pays 1, whether its model went whole, in pieces or part by part.
 * Before, only a model that went whole paid: one restless part in a big model ran its account up until all its parts were drawn the
 * game's own way for 10 seconds, then for 20, up to 160, although the others saved far more than that one cost.
 *
 * A model over the limit rests. If it stays under it afterwards for as long as it rested, that is forgotten, so what was restless once
 * (cars at the start, a gate that opens) doesn't rest for minutes the next time. */
#ifndef SKEPT_DEAR_H
#define SKEPT_DEAR_H
#include <stdint.h>
#define SKD_RECORD 4u                             /* what a recording costs */
#define SKD_REST_FIRST 600u                       /* pictures */
#define SKD_REST_LAST 9600u
typedef struct { uint32_t cost, rest, since; } skd_book;          /* since: the picture it was (last) taken up in */

/* What a model may run up: far more than being new costs, which is about four recordings a part. */
static inline uint32_t skd_limit(uint32_t parts) { return SKD_RECORD * (16u + 6u * parts); }
/* It cost w. 1: too much, it rests from now on, for b->rest pictures. Several jobs may be at the same model. */
static inline int skd_costs(skd_book* b, uint32_t w, uint32_t limit)
{
    if ((int32_t)__atomic_add_fetch(&b->cost, w, __ATOMIC_RELAXED) < (int32_t)limit) return 0;
    b->rest = !b->rest ? SKD_REST_FIRST : b->rest < SKD_REST_LAST ? 2u * b->rest : b->rest;
    __atomic_store_n(&b->cost, 0u, __ATOMIC_RELAXED);
    return 1;
}
/* parts of it went out as they were kept, in picture now. */
static inline void skd_pays(skd_book* b, uint32_t parts, uint32_t now)
{
    const int32_t c = (int32_t)__atomic_load_n(&b->cost, __ATOMIC_RELAXED);
    if (c > 0 && parts) __atomic_sub_fetch(&b->cost, (uint32_t)c < parts ? (uint32_t)c : parts, __ATOMIC_RELAXED);
    if (b->rest && now - b->since > b->rest) b->rest = 0;
}
#endif
