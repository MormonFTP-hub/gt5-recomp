// Which kept models are worth keeping (src/native/skept_dear.h), on its own: models that record some of their parts again and again are
// played through 20,000 pictures with the rule and with the one before it, in which only a model that went whole paid for its recordings.
// Counted is what the drawing thread saves: a part drawn from what was kept saves 1, a recording costs SKD_RECORD.
//   - one restless part among 40 mustn't have the other 39 drawn the game's way;
//   - a model all of whose parts change in every picture has to rest nearly all the time (Kart Space, for which the rule was made);
//   - no pattern may save less than with no guard and no keeping at all, by more than what a model may run up before it rests;
//   - what was restless once doesn't rest longer the next time.
// Linux: check_build.sh. Windows: clang-cl /std:c++20 /O2 test_skept_dear.cpp
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../src/native/skept_dear.h"

static int bad;
#define CHECK(x, ...) do { if (!(x)) { bad++; printf("WRONG: " __VA_ARGS__); printf("\n"); } } while (0)

struct result { long long saved; uint32_t rests, resting; };
// parts: of the model; loose(picture): how many of them are recorded in it; whole: it goes whole when none is
template <class F> static result play(uint32_t parts, uint32_t pictures, int old, F loose)
{
    skd_book b = { 0, 0, 1 };
    result r = { 0, 0, 0 };
    uint32_t until = 0;
    for (uint32_t now = 1; now <= pictures; now++) {
        if (now < until) { r.resting++; continue; }
        if (now == until) b.since = now;
        const uint32_t n = loose(now), kept = parts - n;
        r.saved += (long long)kept - (long long)SKD_RECORD * n;
        int over = 0;
        for (uint32_t i = 0; i < n && !over; i++) over = skd_costs(&b, SKD_RECORD, skd_limit(parts));
        if (over) { r.rests++; until = now + b.rest + 1; continue; }
        if (!old) skd_pays(&b, !n && kept < SKD_RECORD ? SKD_RECORD : kept, now);
        else if (!n && (int32_t)b.cost > 0) b.cost -= b.cost < SKD_RECORD ? b.cost : SKD_RECORD;
    }
    return r;
}

int main()
{
    const uint32_t P = 20000;
    printf("%-52s %12s %12s   (parts saved; rests, share of pictures resting)\n", "", "before", "now");
    auto both = [&](const char* name, uint32_t parts, auto f, result* now) {
        const result a = play(parts, P, 1, f), b = play(parts, P, 0, f);
        printf("%-52s %12lld %12lld   before %u, %.0f %%; now %u, %.0f %%\n", name, a.saved, b.saved, a.rests, 100.0 * a.resting / P, b.rests, 100.0 * b.resting / P);
        CHECK(b.saved >= a.saved - (long long)skd_limit(parts) * 4, "%s: worse than before", name);
        CHECK(b.saved >= -(long long)skd_limit(parts) * (long long)(b.rests + 1), "%s: loses more than it may run up", name);
        *now = b;
    };
    result r;
    both("40 parts, one recorded in every picture", 40, [](uint32_t) { return 1u; }, &r);
    CHECK(!r.rests, "a model that saves much more than it costs rests");
    both("40 parts, one recorded in every third picture", 40, [](uint32_t n) { return n % 3u == 0u ? 1u : 0u; }, &r);
    CHECK(!r.rests, "a model that saves much more than it costs rests");
    both("8 parts, one recorded in every second picture", 8, [](uint32_t n) { return n & 1u; }, &r);
    CHECK(!r.rests, "a model that saves more than it costs rests");
    both("6 parts, all recorded in every picture (Kart Space)", 6, [](uint32_t) { return 6u; }, &r);
    CHECK(r.resting > P * 9u / 10u, "a model that only costs doesn't rest");
    both("2 parts, one recorded in every picture", 2, [](uint32_t) { return 1u; }, &r);
    CHECK(r.resting > P / 2u, "a model that costs more than it saves doesn't rest");
    both("1 part, recorded in every picture", 1, [](uint32_t) { return 1u; }, &r);
    CHECK(r.resting > P * 9u / 10u, "a part that only costs doesn't rest");
    both("10 parts, all recorded for 5 s out of 50", 10, [](uint32_t n) { return n % 3000u < 300u ? 10u : 0u; }, &r);
    // a rest that is over: forgotten once it was quiet for as long as it rested
    skd_book b = { 0, 0, 1 };
    CHECK(skd_costs(&b, skd_limit(3), skd_limit(3)) && b.rest == SKD_REST_FIRST, "the first rest is %u pictures", b.rest);
    b.since = 1000; skd_pays(&b, 3, 1300);
    CHECK(b.rest == SKD_REST_FIRST, "forgotten too early");
    CHECK(skd_costs(&b, skd_limit(3), skd_limit(3)) && b.rest == 2u * SKD_REST_FIRST, "twice as long the second time, not %u", b.rest);
    skd_pays(&b, 3, 1000u + 2u * SKD_REST_FIRST + 1u);
    CHECK(!b.rest, "not forgotten after a quiet time of the same length");
    // it never goes below nothing, whatever pays
    b.cost = 2; skd_pays(&b, 100, 1);
    CHECK(b.cost == 0, "the account is %d", (int)b.cost);
    for (int i = 0; i < 8; i++) (void)skd_costs(&b, skd_limit(3), skd_limit(3));
    CHECK(b.rest == SKD_REST_LAST, "the longest rest is %u", b.rest);
    printf(bad ? "%d wrong\n" : "all right\n", bad);
    return bad != 0;
}
