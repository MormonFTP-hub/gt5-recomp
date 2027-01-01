// Is a part there to stay (src/native/skept_seen.h)? The same keys are asked for in every picture, as the parts of a full race are, in another order each
// time, and after the third picture none of them may be new any more. Beside it the rule before this one: one place a key.
//   - a key asked for the first time is new, whatever else is there;
//   - keys that come once only (something in every picture another one) don't throw out those that stay.
// Linux: check_build.sh. Windows: clang-cl /std:c++20 /O2 test_skept_seen.cpp
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../src/native/skept_seen.h"

static int bad;
#define CHECK(x, ...) do { if (!(x)) { bad++; printf("WRONG: " __VA_ARGS__); printf("\n"); } } while (0)

static uint32_t seen[SKS_WORDS], was[1u << 15];
static int before(uint32_t* t, uint64_t h, uint32_t picture)
{
    const uint32_t now = picture & 0xFFFu, tag = (uint32_t)(h >> 44) << 12;
    uint32_t* const s = &t[(uint32_t)h & ((1u << 15) - 1u)];
    const uint32_t w = *s;
    if (w == (tag | now)) return 1;
    *s = tag | now;
    return !((w ^ tag) >> 12);
}
static uint64_t key(uint64_t n)
{
    n = (n + 0x9E3779B97F4A7C15ull) * 0xBF58476D1CE4E5B9ull; n ^= n >> 27; n *= 0x94D049BB133111EBull;
    return n ^ n >> 31;
}
int main()
{
    static const uint32_t many[] = { 500, 1100, 1550, 2800, 6000 };
    for (uint32_t n : many) {
        double a = 0, b = 0;
        const int runs = 20, pictures = 60;
        for (int r = 0; r < runs; r++) {
            memset(seen, 0, sizeof seen); memset(was, 0, sizeof was);
            for (uint32_t p = 0; p < (uint32_t)pictures; p++) {
                // the order changes, and 30 keys a picture come this one time only
                const uint32_t from = (p * 7919u) % n;
                for (uint32_t i = 0; i < n + 30u; i++) {
                    const uint64_t h = i < n ? key((uint64_t)r << 32 | (from + i) % n) : key(0xF00000000000ull + (uint64_t)r * 100000u + p * 64u + i);
                    const int x = sks_again(seen, h, 4000u + p), y = before(was, h, 4000u + p);
                    if (i >= n) continue;
                    if (!p) { CHECK(!x || n > 2000u, "a key is known before it was there"); continue; }
                    if (p < 3u) continue;
                    a += !x; b += !y;
                }
            }
        }
        a /= runs * (pictures - 3); b /= runs * (pictures - 3);
        printf("%u parts in every picture: %.2f of them always new, %.1f with one place a key\n", n, a, b);
        CHECK(a < (n > 3000u ? 6.0 : 0.2), "%.2f of %u parts never stay", a, n);
        CHECK(b > a, "the rule before was as good");
    }
    // the picture's number has 12 bits
    memset(seen, 0, sizeof seen);
    CHECK(!sks_again(seen, key(1), 4095), "new");
    CHECK(sks_again(seen, key(1), 4095), "twice in one picture");
    CHECK(sks_again(seen, key(1), 4096), "over the edge");
    CHECK(!sks_again(seen, key(2), 4096), "another one");
    printf(bad ? "%d WRONG\n" : "all right\n", bad);
    return bad != 0;
}
