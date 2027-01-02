/* skept_seen.h -- was this key there in the picture before, or in this one already? The rule alone, for native_skept.h; test: GT5/linux/test_skept_seen.cpp.
 *
 * A part is recorded only when its key comes the second time, so what is there for one picture costs nothing. Every kept part asks in every picture.
 * Before, each key had one place. Two parts of one picture that shared it threw each other out in turn: both were new for ever, drawn the game's own way,
 * and a model of the track that holds such a part never went whole. With the 1,100 to 1,500 keys of a full race that were some 36 parts in every picture
 * (race so103, 30 Dec 2026). Now a key has four places, and the one that wasn't asked for the longest gives way. */
#ifndef SKEPT_SEEN_H
#define SKEPT_SEEN_H
#include <stdint.h>
#define SKS_WAYS 4u                               /* they lie in one line of the cache */
#define SKS_SETS (1u << 14)                       /* 256 KB; a full race has 1,100 to 2,800 keys a picture */
#define SKS_WORDS (SKS_SETS * SKS_WAYS)           /* a word: 20 bits of the key, 12 of the picture it was last asked in; 0: free */

/* Several jobs may be at the same four: then one of two new ones is lost, and comes the next time. */
static inline int sks_again(uint32_t* seen, uint64_t h, uint32_t picture)
{
    uint32_t* const s = &seen[((uint32_t)h & (SKS_SETS - 1u)) * SKS_WAYS];
    const uint32_t now = picture & 0xFFFu, is = (uint32_t)(h >> 44) << 12 | now;
    uint32_t old = 0, most = 0;
    for (uint32_t i = 0; i < SKS_WAYS; i++) {
        const uint32_t w = __atomic_load_n(&s[i], __ATOMIC_RELAXED);
        if (w == is) return 1;
        if (w && !((w ^ is) >> 12)) { __atomic_store_n(&s[i], is, __ATOMIC_RELAXED); return 1; }
        const uint32_t age = w ? 1u + ((now - w) & 0xFFFu) : 0x2000u;
        if (age > most) { most = age; old = i; }
    }
    __atomic_store_n(&s[old], is, __ATOMIC_RELAXED);
    return 0;
}
#endif
