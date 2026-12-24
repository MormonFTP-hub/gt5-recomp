// gt5_autorate.h - Frame rate on Automatic: which rate a race and the menus are drawn at. The rules of gt5_autorate.cpp on
// their own, for linux/test_autorate.cpp and linux/autorate_logs.cpp.
//
// Rates are thousandths of a picture a second; 0 is the game's own 60.
//
// What the screen can show evenly comes first. A screen of a fixed rate shows a picture for whole refreshes, so on 144 Hz
// only 144 and 72 are even; 90 there would be a mix of one and two refreshes, which looks worse than 60. A screen that
// follows the pictures (G-Sync, FreeSync), or vertical sync off, takes any rate.
//
// Then what the PC holds, from the seconds of earlier races: the card, the busiest thread and the game's own drawing thread
// each worked a share of the second, and at another rate that share grows with the number of pictures. A rate is chosen when
// all three fit with room to spare. Races with few and with many cars are kept apart: a time trial at 120 says nothing about
// a grid of sixteen.
//
// A rate that lost pictures isn't chosen again for that kind of race for 30 good races, then for 60, then for 100
// (gt5_try_again), so nothing goes up and down from race to race, and nothing is lost for good after a bad evening.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "gt5_autoquality.h"                       // gt5_try_again

// Seconds at one rate.
struct gt5_rate_measure {
    static constexpr int kSeconds = 45;            // of racing before anything is decided
    enum { kCard, kThread, kLoop, kAll };
    int raced = 0, lost = 0, deep = 0, slow = 0;   // seconds: all; under 96.5 % of the pictures due; under 85 %; the race's own
                                                   // clock fell behind (it makes 60 steps a second whatever is drawn)
    double shown = 0.0;                            // the shares shown, added up
    int in[kAll][21] = {}, n[kAll] = {};           // seconds by the share that was worked, 5 % each

    // share: of the pictures due. work: the shares of the second the card, the busiest thread and the game's drawing thread
    // worked, below 0 = not known. steps: of the race's 60 steps, below 0 = not known.
    void second(float share, const float (&work)[kAll], float steps = -1.0f)
    {
        raced++;
        if (share < 0.965f) lost++;
        if (share < 0.85f) deep++;
        if (steps >= 0.0f && steps < 0.97f) slow++;
        shown += share > 1.0f ? 1.0 : share;
        for (int k = 0; k < kAll; k++)
            if (work[k] >= 0.0f) { n[k]++; in[k][work[k] < 1.0f ? (int)(work[k] * 20.0f) : 20]++; }
    }
    float tenth(int k) const                       // the share in the busiest tenth of the seconds, below 0: not known
    {
        if (n[k] < 10) return -1.0f;
        int left = n[k] / 10;
        for (int i = 20; i > 0; i--)
            if ((left -= in[k][i]) < 0) return (float)(i + 1) * 0.05f;
        return 0.05f;
    }
    double mean() const { return raced ? shown / raced : 0.0; }
};

struct gt5_autorate_rule {
    static constexpr int kGame = 60000, kLeast = 66000, kSteps = 32;
    enum { kFew, kSome, kMany, kClasses };         // up to 3 cars, up to 8, more (or not known how many)

    struct screen {
        int mhz = 0;                               // 0 = not known
        int sync = 1;                              // refreshes a picture waits for; 0 = vertical sync off
        int follows = -1;                          // 1 the screen follows the pictures, 0 it doesn't, -1 not known: taken as 0
        bool even = true;                          // this renderer keeps every picture of a part of the rate equally long
        bool any() const { return follows == 1 || sync <= 0; }
        int most() const { return sync > 1 ? mhz / sync : mhz; }
    };
    struct row {
        int rate = 0, failed = 0;                  // the rate for the next race of this kind; the lowest that was too much, 0 = none
        int good = 0, bad = 0;                     // races in a row that held it, or didn't
        gt5_try_again again;
        bool known = false;                        // decided from a race of this kind
        gt5_rate_measure m;
        const char* why = "not raced yet: measured first";
    } rows[kClasses];
    struct {
        int rate = 0, failed = 0;
        gt5_rate_measure m;
    } menus;

    static int kind(int cars) { return cars < 1 ? kMany : cars <= 3 ? kFew : cars <= 8 ? kSome : kMany; }

    // The rates above 60 that are worth choosing on this screen, the highest first.
    static int steps(const screen& s, int (&out)[kSteps])
    {
        int n = 0;
        const int top = s.most();
        if (top < 63000) return 0;
        out[n++] = top;
        if (s.any()) {
            for (int r = (int)(top * 0.95) / 10000 * 10000; r >= 70000 && n < kSteps; r -= 10000) out[n++] = r;
        } else if (s.even) {
            for (int k = 2; top / k >= kLeast && n < kSteps; k++) out[n++] = top / k;
        }
        return n;
    }
    static int at_most(const screen& s, double limit, int below = 0)   // the highest of them, 0 = 60
    {
        int v[kSteps];
        const int n = steps(s, v);
        for (int i = 0; i < n; i++)
            if (v[i] <= limit * 1.001 && (!below || v[i] < below - 500)) return v[i];
        return 0;
    }
    // How many pictures a second these seconds say there is time for. The card and the thread must be known. hopeful: the card
    // may be found too slow by a half: at 60 a second it runs at low clocks, and what it can do shows only when it is asked.
    static double limit(const gt5_rate_measure& m, int rate, bool hopeful)
    {
        const float c = m.tenth(m.kCard), t = m.tenth(m.kThread), l = m.tenth(m.kLoop);
        if (c < 0.0f || t < 0.0f) return 0.0;
        const double at = rate ? rate : kGame;
        double v = at * (hopeful ? 1.35 : 0.90) / c;
        v = fmin(v, at * 0.85 / t);
        if (l >= 0.0f) v = fmin(v, at * 0.90 / l);
        return v;
    }

    // A track loads: every kind of race that was driven long enough since the last time is judged. sizes_first: shadows or the
    // like went up a step before these races, so they go back first when pictures were lost. Returns true when a rate changed.
    bool load(const screen& s, bool sizes_first)
    {
        bool changed = false;
        for (row& r : rows) {
            if (r.m.raced < r.m.kSeconds) continue;
            const int was = r.rate;
            judge(r, s, sizes_first);
            r.known = true;
            r.m = gt5_rate_measure();
            changed |= r.rate != was;
        }
        return changed;
    }
    static void judge(row& r, const screen& s, bool sizes_first)
    {
        const gt5_rate_measure& m = r.m;
        const bool slow = m.slow * 20 >= m.raced;
        const bool much = (s.any() ? m.deep : m.lost) * 10 >= m.raced || slow;
        const bool most = (s.any() ? m.deep : m.lost) * 10 >= m.raced * 4;
        if (r.rate && much) {
            if (sizes_first) { r.why = "pictures were lost after larger shadows, reflections or distances: those go back first"; return; }
            r.bad++;
            if (r.good >= 2 && r.bad < 2 && !most && !slow) { r.why = "it held before; one race with lost pictures doesn't count"; return; }
            r.failed = r.rate;
            r.again.failed(r.rate);
            const double got = r.rate * m.mean();
            r.rate = at_most(s, s.any() ? got : got * 0.9, r.rate);
            r.good = r.bad = 0;
            r.why = slow ? "the race itself ran slow at more" : "more lost pictures";
            return;
        }
        r.bad = 0;
        if (m.lost * 20 > m.raced) { r.why = r.rate ? "about right" : "pictures were lost at 60 already"; return; }
        if (r.good < 100) r.good++;
        if (r.again.good_race(r.rate)) r.failed = 0;
        int up = at_most(s, limit(m, r.rate, false), r.failed);
        if (up <= r.rate && !r.failed) up = at_most(s, limit(m, r.rate, true), r.failed);
        // where every rate is even, a little more isn't worth a change
        const bool worth = up > r.rate && (!s.any() || up >= (r.rate ? r.rate : kGame) * 1.1 || up == s.most());
        if (worth) {
            r.rate = up;
            r.good = 0;
            r.why = "time to spare at less";
        } else if (r.rate) r.why = r.rate >= s.most() - 500 ? "the screen's own rate, and it holds" : r.failed ? "it holds, and more didn't" : "it holds; no time for more";
        else r.why = r.failed ? "more lost pictures" : limit(m, 0, false) <= 0.0 ? "no figures of the card or the threads" : "no time for more";
    }

    // A race begins. Its rate, for this many cars; settles what isn't known yet and what another screen changes.
    int begin(int k, const screen& s)
    {
        row& r = rows[k];
        if (!r.known)
            for (int more = k + 1; more < kClasses; more++)      // what holds with more cars holds with fewer
                if (rows[more].known && rows[more].rate > r.rate) {
                    r.rate = rows[more].rate;
                    r.why = "it holds with more cars";
                }
        if (r.rate) {
            const int fits = at_most(s, r.rate);
            if (fits != r.rate) {
                r.rate = fits;
                r.m = gt5_rate_measure();
                r.good = r.bad = 0;
                r.why = "another screen than before";
            }
        }
        return r.rate;
    }

    // The menus, looked at once a second of them. They are light and nobody races in them, so ten good seconds are enough to go
    // up, and a third of thirty bad ones to go down. More than 165 a second shows nothing there. Returns true at a change.
    bool menu(const screen& s)
    {
        gt5_rate_measure& m = menus.m;
        const double cap = 165500.0;
        const int was = menus.rate;
        if (was) {
            const int fits = at_most(s, fmin(was, cap));
            if (fits != was) { menus.rate = fits; m = gt5_rate_measure(); return true; }
        }
        if (was && m.raced >= 30 && m.deep * 3 >= m.raced) {
            menus.failed = was;
            menus.rate = at_most(s, was * m.mean() * 0.9, was);
        } else if (m.raced >= 10 && m.lost * 5 <= m.raced) {
            const int up = at_most(s, fmin(cap, limit(m, was, true)), menus.failed);
            if (up > was) menus.rate = up;
        }
        const bool changed = menus.rate != was;
        if (changed || m.raced >= 60) m = gt5_rate_measure();
        return changed;
    }
    // The sizes of shadows or the like changed: the seconds so far were measured with others. The rates stay.
    void other_sizes()
    {
        for (row& r : rows) { r.m = gt5_rate_measure(); if (r.good > 1) r.good = 1; }
    }
    // Another build of the game: it may be faster now. What held is kept, what didn't may be tried once more.
    void other_build()
    {
        for (row& r : rows) { r.failed = 0; r.again = gt5_try_again(); }
        menus.failed = 0;
    }

    // ---- from one session to the next, as text; read() takes nothing that write() can't have written -----------------
    size_t write(char* b, size_t n, uint32_t key, uint32_t build) const
    {
        int at = snprintf(b, n, "gt5 measured rates, 1. Delete this file to start over.\nkey %08x build %08x\nmenus %d %d\n", key, build,
                          menus.rate, menus.failed);
        const auto put = [&](const char* f, auto... v) {
            if (at > 0 && (size_t)at < n) at += snprintf(b + at, n - (size_t)at, f, v...);
        };
        for (const row& r : rows) {
            put("cars %d %d %d %d %d raced %d %d %d %d %d", r.rate, r.failed, r.good, r.bad, (int)r.known, r.m.raced, r.m.lost, r.m.deep, r.m.slow,
                (int)(r.m.shown * 100.0));
            for (int k = 0; k < r.m.kAll; k++) {
                put(" of %d", r.m.n[k]);
                for (int v : r.m.in[k]) put(" %d", v);
            }
            put("%s", "\n");
        }
        put("%s", "again");
        for (const row& r : rows) put(" %d %d %d %d", r.again.wait, r.again.times, r.again.good, r.again.at);
        put("%s", "\n");
        return at > 0 && (size_t)at < n ? (size_t)at : 0;
    }
    bool read(const char* b, uint32_t key, uint32_t build)
    {
        unsigned k = 0, bu = 0;
        int used = 0;
        gt5_autorate_rule got;
        const char* p = strchr(b, '\n');
        const auto rate_ok = [](int v) { return v == 0 || (v >= 63000 && v <= 1000000); };
        const auto in = [](int v, int lo, int hi) { return v >= lo && v <= hi; };
        if (!p || strncmp(b, "gt5 measured rates, 1.", 22) ||
            sscanf(p + 1, "key %x build %x menus %d %d%n", &k, &bu, &got.menus.rate, &got.menus.failed, &used) != 4 || k != key ||
            !rate_ok(got.menus.rate) || !rate_ok(got.menus.failed)) return false;
        p += 1 + used;
        for (row& r : got.rows) {
            int known, cents;
            if (sscanf(p, " cars %d %d %d %d %d raced %d %d %d %d %d%n", &r.rate, &r.failed, &r.good, &r.bad, &known, &r.m.raced, &r.m.lost,
                       &r.m.deep, &r.m.slow, &cents, &used) != 10) return false;
            p += used;
            if (!rate_ok(r.rate) || !rate_ok(r.failed) || !in(r.good, 0, 100) || !in(r.bad, 0, 100) || !in(known, 0, 1) ||
                !in(r.m.raced, 0, 1 << 20) || !in(r.m.lost, 0, r.m.raced) || !in(r.m.deep, 0, r.m.lost) || !in(r.m.slow, 0, r.m.raced) ||
                !in(cents, 0, r.m.raced * 100)) return false;
            r.known = known != 0;
            r.m.shown = cents / 100.0;
            for (int j = 0; j < r.m.kAll; j++) {
                long long sum = 0;
                if (sscanf(p, " of %d%n", &r.m.n[j], &used) != 1 || !in(r.m.n[j], 0, r.m.raced)) return false;
                p += used;
                for (int& v : r.m.in[j]) {
                    if (sscanf(p, "%d%n", &v, &used) != 1 || !in(v, 0, r.m.raced)) return false;
                    p += used;
                    sum += v;
                }
                if (sum != r.m.n[j]) return false;
            }
            r.why = r.rate ? "it held in the last session" : r.known ? "no time for more in the last session" : "not raced yet: measured first";
        }
        gt5_try_again a[kClasses];                 // not in the files of the builds before: what they held down is tried after one good race
        static_assert(kClasses == 3, "the line below reads three");
        if (sscanf(p, " again %d %d %d %d %d %d %d %d %d %d %d %d", &a[0].wait, &a[0].times, &a[0].good, &a[0].at, &a[1].wait, &a[1].times, &a[1].good, &a[1].at,
                   &a[2].wait, &a[2].times, &a[2].good, &a[2].at) == 12 && a[0].sound(1000000) && a[1].sound(1000000) && a[2].sound(1000000))
            for (int i = 0; i < kClasses; i++) got.rows[i].again = a[i];
        got.menus.failed = 0;                      // the menus' is tried again in every session
        if (bu != build) got.other_build();
        *this = got;
        return true;
    }
};

// ---- gt5_autorate.cpp, all on the refresh thread ---------------------------------------------------------------------
// Once a second: what that second showed. race: a race or a replay was on the screen all of it. card and thread: the shares of
// the second they worked, below 0 = not known.
void gt5_autorate_second(bool race, float card, float thread);
// At every beat. A track loads: true when a race's rate changed for that, so that nothing else changes at the same time.
void gt5_autorate_beat(void);
bool gt5_autorate_load(bool sizes_went_up);
void gt5_autorate_other_sizes(void);
bool gt5_autorate_on_battery(void);
