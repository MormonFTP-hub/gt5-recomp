// gt5_classes.h - [classes] GT5_CLASSES: a race of fast and slow cars counted class by class (Burit0).
// Here: which cars make a class, and the places in them (no game needed: linux/test_classes.cpp). The rest is gt5_classes.cpp,
// the drawing gt5_menu_ui.cpp.
#pragma once

#include <stdint.h>

typedef struct Gt5ClassLine {
    int32_t cls, place, me;        // 0 = the fastest class; the place in it, 1-based; 1: the player
    char name[32];                 // UTF-8, the car's short name
} Gt5ClassLine;
typedef struct Gt5ClassView {
    int32_t classes;               // 2 or 3
    int32_t cls, place, of;        // the player's class and place in it, how many drive in it; cls -1: the player's car isn't known
    int32_t lines;                 // the result, once the player has finished: the first three of each class and the player
    Gt5ClassLine line[12];
} Gt5ClassView;

#ifdef __cplusplus
extern "C" {
#endif
int gt5_classes_wanted(void);                              // 1: GT5_CLASSES is on
int gt5_classes_read(Gt5ClassView* out);                   // 1: the race that goes on has classes (any thread)
int gt5_classes_letter(uint32_t slot);                     // 'A', 'B', 'C' for the car in this place of the race's list; 0: none
// gt5_passcard.cpp, as a car enters a race: the numbers of all that are in it so far, in the order they entered.
void gt5_classes_field(const uint64_t* car, int n);
// gt5_telemetry.cpp, at every update of the player's car: the race's order (order[0] = the leader's entry), the player's entry.
void gt5_classes_update(const int* order, int n, int me, int finished);
void gt5_classes_start(void);
#ifdef __cplusplus
}

namespace classes {

enum { MAX = 64, MOST = 3 };
const float kGap = 1.15f;          // the last of a class has this many times the power for its weight of the next class's first
const float kApart = 1.4f;         // a field that wide is parted even without such a gap

// pace: power for weight of each car, 0 not known. cls: 0 = the fastest class, -1 = pace not known. How many classes; 1 = none.
inline int split(const float* pace, int n, int* cls)
{
    int at[MAX], k = 0;
    if (n > MAX) n = MAX;
    for (int i = 0; i < n; i++) {
        cls[i] = -1;
        if (!(pace[i] > 0.0f)) continue;
        int j = k++;
        while (j > 0 && pace[at[j - 1]] < pace[i]) { at[j] = at[j - 1]; j--; }
        at[j] = i;
    }
    int cut[MOST - 1], cuts = 0;                                // a class ends before at[cut]
    const auto gap = [&](int c) { return pace[at[c - 1]] / pace[at[c]]; };
    while (cuts < MOST - 1) {
        int best = 0;
        for (int c = 2; c <= k - 2; c++) {                      // two cars at least in each
            bool room = gap(c) >= kGap;
            for (int q = 0; q < cuts; q++) room = room && (c - cut[q] >= 2 || cut[q] - c >= 2);
            if (room && (!best || gap(c) > gap(best))) best = c;
        }
        if (!best) break;
        cut[cuts++] = best;
    }
    if (!cuts && k >= 4 && pace[at[1]] >= kApart * pace[at[k - 2]]) {      // the widest gap in the middle part (one car alone doesn't part a field)
        int best = 0;
        const int from = k / 3 < 2 ? 2 : k / 3, to = k - from;
        for (int c = from; c <= to; c++) if (!best || gap(c) > gap(best)) best = c;
        if (best) cut[cuts++] = best;
    }
    for (int i = 0; i < k; i++) {
        cls[at[i]] = 0;
        for (int q = 0; q < cuts; q++) cls[at[i]] += i >= cut[q];
    }
    return cuts + 1;
}

// The place of entry `me` among its class, 1-based; *of: how many are in it. 0: no class, or that isn't an order.
inline int place(const int* cls, const int* order, int n, int me, int* of)
{
    *of = 0;
    if (n < 1 || n > MAX || me < 0 || me >= n || cls[me] < 0) return 0;
    bool seen[MAX] = {};
    int at = 0;
    for (int i = 0; i < n; i++) {
        const int k = order[i];
        if (k < 0 || k >= n || seen[k]) return 0;
        seen[k] = true;
        if (cls[k] != cls[me]) continue;
        ++*of;
        if (k == me) at = *of;
    }
    return at;
}

}  // namespace classes
#endif
