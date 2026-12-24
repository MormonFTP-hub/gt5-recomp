// gt5_auto.h - everything that is on Automatic and goes by what this PC did in earlier races, decided in one place while a track
// loads: resolution, frame rate, shadows, exact screen pixels, the reflections in the cars' paint, detail distance. The rule of
// gt5_auto.cpp on its own, for linux/test_auto.cpp.
//
// What is worth most comes first (kOrder): the resolution up to the screen's, then the frame rate, then the rest. A plan is how
// far each of these goes. At a track load
//   pictures were lost   things are taken back from the end of that order, those that the part at its limit (graphics card or
//                        processor) works for, until it has time again
//   none were lost       things are added from its beginning, as far as the card and the processor have time for all of them
//
// Whether there is time is worked out, not tried: a race says how long the card, the busiest thread and the drawing thread need for
// one picture, and what a picture costs with another plan is known roughly (card_cost, thread_cost). Races with few and with many
// cars are measured apart; every plan has to do for all kinds that were raced.
//
// What was too much is remembered as the time it took, for 30 races (10 if as much had held before). When it is too much again it isn't tried
// any more until the build, the graphics card or a setting changes.
// One bad race after two good ones doesn't count (another program was busy). Another build or other settings: tried once more.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>

#include "rsx_auto_res.h"                          // libs/video: the steps of the resolution

// Seconds of races of one kind, with one plan.
struct gt5_auto_measure {
    static constexpr int kSeconds = 45;            // of racing before anything is decided
    enum { kCard, kThread, kLoop, kAll };
    int raced = 0, lost = 0, deep = 0;             // seconds: all; under 96.5 % of the pictures due; under 85 %
    int slow = 0, cut = 0;                         // the race's own clock fell behind (it makes 60 steps a second whatever is
                                                   // drawn); Automatic detail held something down
    double shown = 0.0;                            // the shares shown, added up
    float pool = -1.0f;                            // the fullest the memory for drawing commands got, 1 = full; below 0: not known
    int in[kAll][21] = {}, n[kAll] = {};           // seconds by the share that was worked, 5 % each

    struct one {                                   // one second
        float share;                               // of the pictures due that were shown
        float work[kAll];                          // the shares of it the card, the busiest thread and the drawing thread worked;
                                                   // below 0: not known
        float steps, pool;                         // of the race's 60 steps; below 0: not known
        bool cut;
    };
    void second(const one& s)
    {
        raced++;
        if (s.share < 0.965f) lost++;
        if (s.share < 0.85f) deep++;
        if (s.steps >= 0.0f && s.steps < 0.97f) slow++;
        if (s.cut) cut++;
        shown += s.share > 1.0f ? 1.0 : s.share;
        if (s.pool > pool) pool = s.pool;
        for (int k = 0; k < kAll; k++)
            if (s.work[k] >= 0.0f) { n[k]++; in[k][s.work[k] < 1.0f ? (int)(s.work[k] * 20.0f) : 20]++; }
    }
    float tenth(int k) const                       // the share in the busiest tenth of the seconds, below 0: not known
    {
        if (n[k] < 10) return -1.0f;
        int left = n[k] / 10;
        for (int i = 20; i > 0; i--)
            if ((left -= in[k][i]) < 0) return (float)(i + 1) * 0.05f;
        return 0.05f;
    }
    float mean() const { return raced ? (float)(shown / raced) : 0.0f; }
    bool enough() const { return raced >= kSeconds; }
};

struct gt5_auto_rule {
    typedef gt5_auto_measure measure;
    enum { kCard = measure::kCard, kThread = measure::kThread, kLoop = measure::kLoop, kAll = measure::kAll };
    enum { kFew, kSome, kMany, kKinds };           // up to 3 cars, up to 8, more (or not known how many)
    static constexpr int kGame = 60000;            // the game's own rate, thousandths of a picture a second
    static constexpr int kLeast = 66000, kSteps = 32;

    // ---- the screen ----
    struct screen {
        int mhz = 0;                               // 0 = not known
        int sync = 1;                              // refreshes a picture waits for; 0 = vertical sync off
        int follows = -1;                          // 1 the screen follows the pictures (G-Sync, FreeSync), 0 it doesn't, -1 not known
        bool even = true;                          // this renderer keeps every picture of a part of the rate equally long
        bool any() const { return follows == 1 || sync <= 0; }
        int most() const { return sync > 1 ? mhz / sync : mhz; }
    };
    // The rates above 60 that are worth choosing on this screen, the highest first. A screen of a fixed rate shows a picture for whole
    // refreshes: on 144 Hz only 144 and 72 are even, and 90 would look worse than 60. One that follows takes any rate.
    static int rates(const screen& s, int (&out)[kSteps])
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
        const int n = rates(s, v);
        for (int i = 0; i < n; i++)
            if (v[i] <= limit * 1.001 && (!below || v[i] < below - 500)) return v[i];
        return 0;
    }

    // ---- the plan ----
    struct plan {
        int lines = 1080;                          // as many lines as there is time for; the window's height may be less
        int shadows = 1;                           // 0 Standard, 1 High, 2 Ultra
        int reflections = 0;                       // 0, 1, 2: 1, 2, 4 times the game's size
        int distance = 0;                          // 0 to 3: the detail distance times factor()
        int exact = 0;                             // 1: the picture at the window's own pixels, 23 % more of them
        int rate[kKinds] = {};                     // for each kind of race, 0 = 60
    };
    struct options {                               // what is left to this rule; the rest has the value in `plan`
        bool lines = false, rate = false, shadows = false, exact = false, reflections = false, distance = false;
        int top = 1080;                            // the most lines: the window's, or the game's own where nobody chose a resolution
        int window = 1080;                         // the picture's height in the window; exact pixels are only for as many lines
        int shadows_top = 2;                       // 1: nobody chose them, never more than the High there was
        bool ran = false;                          // nobody chose the lines or the shadows: this PC may have raced with what it has now
        bool any() const { return lines || rate || shadows || exact || reflections || distance; }
    };
    static float factor(int distance)
    {
        static const float f[4] = {1.0f, 1.3f, 1.6f, 2.0f};
        return f[distance < 0 ? 0 : distance > 3 ? 3 : distance];
    }
    // Before any race the card's memory has to do. 0: graphics that share the computer's memory, cards with 2 GB: the game's sizes,
    // everything else has to be shown to fit first. 1: High shadows. 2, from 6 GB: larger reflections. 3, from 10 GB: Ultra shadows.
    static int card_class(unsigned own_mb, bool shared) { return shared || own_mb < 3000u ? 0 : own_mb < 5500u ? 1 : own_mb < 9500u ? 2 : 3; }
    void start(int card, int lines)
    {
        p = plan();
        p.lines = lines;
        p.shadows = card >= 3 ? 2 : card ? 1 : 0;
        p.reflections = card >= 2 ? 1 : 0;
        p.exact = card >= 1;
    }

    // ---- what a picture costs with a plan, against 1080 lines with High shadows ----
    // The card: three quarters go by the number of pixels. The other parts by the points they are drawn with; estimates, which only
    // matter for a step from one plan to another: the next race measures.
    static float card_cost(const plan& p, int lines, bool exact)
    {
        static const float shadow[3] = {0.05f, 0.09f, 0.22f}, reflection[3] = {0.04f, 0.09f, 0.26f};
        const float h = (float)lines / 1080.0f;
        return 0.09f + 0.74f * h * h * (exact ? 1.23f : 1.0f) + shadow[p.shadows] + reflection[p.reflections] + 0.02f * p.distance;
    }
    // The processor: more models near the horizon.
    static float thread_cost(const plan& p)
    {
        static const float d[4] = {1.0f, 1.12f, 1.24f, 1.40f};
        return d[p.distance];
    }
    int lines(const plan& q) const { return rsx_auto_res_lines(q.lines, opt.top); }
    bool exact(const plan& q) const { return q.exact && lines(q) * 100 >= opt.window * 99 && lines(q) * 90 <= opt.window * 101; }   // it makes a difference
    float cost(int part, const plan& q) const { return part == kCard ? card_cost(q, lines(q), exact(q)) : thread_cost(q); }

    // ---- what one kind of race needs ----
    struct need {
        float time[kAll] = {-1.0f, -1.0f, -1.0f};  // seconds a picture for a plan that costs 1; below 0: not known
        float failed[kAll] = {};                   // the same when it was too much, 0 = never
        int hold[kAll] = {}, times[kAll] = {};     // races it still counts for; how often that was (up to 2)
        float held[kAll] = {};                     // the most this part was asked for (asks()) in a race that went well
        int good = 0, bad = 0;                     // races in a row that held this plan, or didn't
        int hot = 0;                               // races in a row with lost pictures and a full card
        bool known = false;                        // raced
        bool cut = false;                          // Automatic detail had to help the last time
        float pool = -1.0f;                        // the commands' memory with a plan that costs the processor 1
        measure m;
        float of(int part) const { return hold[part] && failed[part] > time[part] ? failed[part] : time[part]; }
    };
    plan p;
    options opt;
    need kind[kKinds];
    char why[160] = "nothing measured yet";
    char step[160] = "";                           // what the last load changed

    static int kind_of(int cars) { return cars < 1 ? kMany : cars <= 3 ? kFew : cars <= 8 ? kSome : kMany; }

    // The share of a second this part would work with plan q at that rate (0 = 60); below 0: not known.
    float load(const need& k, int part, const plan& q, int rate) const
    {
        const float t = k.of(part);
        return t < 0.0f ? -1.0f : t * cost(part, q) * (float)(rate ? rate : kGame) / 1000.0f;
    }

    // A rate above 60 that the player chose is what the races are measured against, but it is never worth fewer than kFullLines lines.
    enum { kFullLines = 1080 };
    bool chosen(int k) const { return !opt.rate && p.rate[k] > 60000; }
    void own_rate(int mhz)                         // the player's, 0 = 60: what was measured against another one says nothing about it
    {
        for (int k = 0; k < kKinds; k++) {
            if (p.rate[k] == mhz) continue;
            p.rate[k] = mhz;
            kind[k].m = measure();
            kind[k].good = kind[k].bad = 0;
        }
    }

    // What plan q at that rate asks of a part: its cost times the pictures a second. What a race has held once may come back without
    // time to spare for it, unless it has failed since.
    float asks(int part, const plan& q, int rate) const { return cost(part, q) * (float)(rate ? rate : kGame) / 1000.0f; }
    bool held(const need& n, int part, const plan& q, int rate) const { return !n.hold[part] && asks(part, q, rate) <= n.held[part] * 1.002f; }

    // ---- a race begins: its rate ----
    // The plan's, on the screen there is now. A kind that wasn't raced yet is worked out from one that was: each kind with more cars
    // costs up to 1.6 times as much.
    int begin(int k, const screen& s, const char** say)
    {
        need n = kind[k];
        *say = "as decided";
        if (!n.known && !p.rate[k]) {
            int from = -1;
            for (int more = k + 1; more < kKinds && from < 0; more++) if (kind[more].known) from = more;
            for (int less = k - 1; less >= 0 && from < 0; less--) if (kind[less].known) from = less;
            if (from < 0) { *say = "measured first"; return p.rate[k] = 0; }
            n = kind[from];
            const float times = from < k ? powf(1.6f, (float)(k - from)) : 1.0f;
            for (float& t : n.time) t = t < 0.0f ? t : t * times;
            for (int& h : n.hold) h = 0;
            p.rate[k] = best_rate(n, s, p, 0, false);
            *say = from < k ? "worked out from races with fewer cars" : "it holds with more cars";
        } else if (p.rate[k]) {
            const int fits = at_most(s, p.rate[k]);
            if (fits != p.rate[k]) { p.rate[k] = fits; kind[k].m = measure(); kind[k].good = kind[k].bad = 0; *say = "another screen than before"; }
        }
        return p.rate[k];
    }
    // The highest rate this kind has time for with plan q; not below `now`. hopeful: a card that isn't asked for much runs at low clocks,
    // and what it can do shows only when it is asked.
    int best_rate(const need& n, const screen& s, const plan& q, int now, bool hopeful) const
    {
        const float c = load(n, kCard, q, 0), t = load(n, kThread, q, 0), l = load(n, kLoop, q, 0);
        if (c < 0.0f || t < 0.0f || n.cut || lines_first(n, q)) return now;
        const auto part = [&](int i, double most, float is) { return fmax(most / is, n.hold[i] ? 0.0 : n.held[i] / asks(i, q, 0)); };
        const double processor = l >= 0.0f ? fmin(part(kThread, 0.85, t), part(kLoop, 0.90, l)) : part(kThread, 0.85, t);
        int up = at_most(s, fmin(part(kCard, 0.90, c), processor) * kGame);
        if (up <= now && hopeful && !n.times[kCard]) up = at_most(s, fmin(1.35 / c, processor) * kGame);
        // where every rate is even, a little more isn't worth a change
        return up > now && (!s.any() || up >= (now ? now : kGame) * 1.2 || up == s.most()) ? up : now;
    }

    // More lines are within reach (they come before the rate): the next number of them nearly fits at 60.
    bool lines_first(const need& n, const plan& q) const
    {
        int v[RSX_AUTO_RES_STEPS];
        plan more = q;
        for (int have = rsx_auto_res_steps(opt.top, v), j = have - 1; opt.lines && j >= 0; j--) {
            if (v[j] <= lines(q)) continue;
            more.lines = v[j];
            if (!exact(q)) more.exact = 0;
            return load(n, kCard, more, 0) < 0.80f;
        }
        return false;
    }

    // ---- a track loads ----
    // Returns true when the plan changed.
    bool load(const screen& s)
    {
        const plan was = p;
        bool any = false, hurt = false, processor = false, more = false;
        why[0] = step[0] = 0;
        for (int k = 0; k < kKinds; k++) {
            need& n = kind[k];
            if (!n.m.enough()) continue;
            any = true;
            const int r = judge(k, s);
            if (r == kBad) {
                const plan now = p;
                hurt |= back(k, s);
                more = chosen(k) && !memcmp(&now, &p, sizeof p);         // more than 60 can't be had, but 60 may have time for the lines
            }
            if (r == kGood) added = false;
            if (r == kProcessor) processor = true;
            if (r == kWait || r == kFair) hurt = true;                   // nothing is taken, and nothing added
            n.m = measure();
        }
        if (!any) { say(why, sizeof why, "too little raced to tell"); return false; }
        if (!hurt || (more && !memcmp(&was, &p, sizeof p) && lines(p) < kFullLines)) add(s, processor || hurt);
        if (!why[0]) say(why, sizeof why, "%s", full(s) ? "everything is at its most" : "no time for more");
        const bool changed = told(was);
        if (changed) for (need& n : kind) { n.good = n.bad = 0; n.m = measure(); }
        return changed;
    }

    // ---- the menus' rate, looked at once a second of them ----
    // They are light and nobody races in them: ten good seconds are enough to go up, a third of thirty bad ones to go down. More than
    // 165 a second shows nothing there. Returns true at a change.
    struct {
        int rate = 0, failed = 0;
        measure m;
    } menus;
    bool menu(const screen& s)
    {
        measure& m = menus.m;
        const double cap = 165500.0;
        const int was = menus.rate;
        if (was) {
            const int fits = at_most(s, fmin(was, cap));
            if (fits != was) { menus.rate = fits; m = measure(); return true; }
        }
        if (was && m.raced >= 30 && m.deep * 3 >= m.raced) {
            menus.failed = was;
            menus.rate = at_most(s, was * m.mean() * 0.9, was);
        } else if (m.raced >= 10 && m.lost * 5 <= m.raced) {
            const float c = m.tenth(kCard), t = m.tenth(kThread);
            const double can = c > 0.0f && t > 0.0f ? (was ? was : kGame) * fmin(1.35 / c, 0.85 / t) : 0.0;
            const int up = at_most(s, fmin(cap, can), menus.failed);
            if (up > was) menus.rate = up;
        }
        const bool changed = menus.rate != was;
        if (changed || m.raced >= 60) m = measure();
        return changed;
    }

    // Other settings, or another build of the game: what a picture costs may be another. The plan stays, what was too much may be tried
    // once more.
    void other_setup()
    {
        for (need& n : kind) {
            n.m = measure();
            n.good = n.bad = n.hot = 0;
            for (int i = 0; i < kAll; i++) { n.hold[i] = n.times[i] = 0; n.failed[i] = n.held[i] = 0.0f; }
        }
        menus.failed = 0;
        menus.m = measure();
        added = false;
    }

    // ---- from one session to the next, as text; read() takes nothing that write() can't have written -----------------
    static constexpr char kHead[] = "gt5 measured on this PC, 1.";
    size_t write(char* b, size_t size, uint32_t card, uint32_t setup) const
    {
        int at = snprintf(b, size, "%s Delete this file to start over.\ncard %08x setup %08x\nplan %d %d %d %d %d rates %d %d %d menus %d %d\n", kHead, card, setup,
                          p.lines, p.shadows, p.reflections, p.distance, p.exact, p.rate[0], p.rate[1], p.rate[2], menus.rate, menus.failed);
        const auto put = [&](const char* f, auto... v) {
            if (at > 0 && (size_t)at < size) at += snprintf(b + at, size - (size_t)at, f, v...);
        };
        const auto us = [](float t) { return t < 0.0f ? -1 : (int)(t * 1e6f + 0.5f); };
        for (const need& n : kind) {
            put("cars %d %d %d %d %d pool %d", (int)n.known, (int)n.cut, n.good, n.bad, n.hot, n.pool < 0.0f ? -1 : (int)(n.pool * 1000.0f));
            for (int i = 0; i < kAll; i++) put(" part %d %d %d %d %d", us(n.time[i]), us(n.failed[i]), n.hold[i], n.times[i], (int)(n.held[i] * 100.0f + 0.5f));
            put(" raced %d %d %d %d %d %d %d", n.m.raced, n.m.lost, n.m.deep, n.m.slow, n.m.cut, (int)(n.m.shown * 100.0), n.m.pool < 0.0f ? -1 : (int)(n.m.pool * 1000.0f));
            for (int i = 0; i < kAll; i++) {
                put(" of %d", n.m.n[i]);
                for (int v : n.m.in[i]) put(" %d", v);
            }
            put("%s", "\n");
        }
        return at > 0 && (size_t)at < size ? (size_t)at : 0;
    }
    bool read(const char* b, uint32_t card, uint32_t setup)
    {
        unsigned c = 0, se = 0;
        int used = 0;
        gt5_auto_rule g;
        g.opt = opt;
        const char* q = strchr(b, '\n');
        const auto in = [](int v, int lo, int hi) { return v >= lo && v <= hi; };
        const auto rate_ok = [](int v) { return v == 0 || (v >= 63000 && v <= 1000000); };
        if (!q || strncmp(b, kHead, sizeof kHead - 1) ||
            sscanf(++q, "card %x setup %x plan %d %d %d %d %d rates %d %d %d menus %d %d%n", &c, &se, &g.p.lines, &g.p.shadows, &g.p.reflections, &g.p.distance,
                   &g.p.exact, &g.p.rate[0], &g.p.rate[1], &g.p.rate[2], &g.menus.rate, &g.menus.failed, &used) != 12 || c != card) return false;
        if (!in(g.p.lines, 240, RSX_AUTO_RES_MOST) || !in(g.p.shadows, 0, 2) || !in(g.p.reflections, 0, 2) || !in(g.p.distance, 0, 3) || !in(g.p.exact, 0, 1) ||
            !rate_ok(g.p.rate[0]) || !rate_ok(g.p.rate[1]) || !rate_ok(g.p.rate[2]) || !rate_ok(g.menus.rate) || !rate_ok(g.menus.failed)) return false;
        q += used;
        for (need& n : g.kind) {
            int known, cut, pool, t[3], cents, mpool;
            if (sscanf(q, " cars %d %d %d %d %d pool %d%n", &known, &cut, &n.good, &n.bad, &n.hot, &pool, &used) != 6) return false;
            q += used;
            if (!in(known, 0, 1) || !in(cut, 0, 1) || !in(n.good, 0, 1000) || !in(n.bad, 0, 1000) || !in(n.hot, 0, 1000) || !in(pool, -1, 1000000)) return false;
            n.known = known != 0; n.cut = cut != 0; n.pool = pool < 0 ? -1.0f : pool * 0.001f;
            for (int i = 0; i < kAll; i++) {
                if (sscanf(q, " part %d %d %d %d %d%n", &t[0], &t[1], &n.hold[i], &n.times[i], &t[2], &used) != 5) return false;
                q += used;
                if (!in(t[0], -1, 10000000) || !in(t[1], 0, 10000000) || !in(n.hold[i], 0, 1000) || !in(n.times[i], 0, 1000) || !in(t[2], 0, 10000000)) return false;
                n.held[i] = t[2] * 0.01f;
                n.time[i] = t[0] < 0 ? -1.0f : t[0] * 1e-6f;
                n.failed[i] = t[1] * 1e-6f;
            }
            if (sscanf(q, " raced %d %d %d %d %d %d %d%n", &n.m.raced, &n.m.lost, &n.m.deep, &n.m.slow, &n.m.cut, &cents, &mpool, &used) != 7) return false;
            q += used;
            if (!in(n.m.raced, 0, 1 << 20) || !in(n.m.lost, 0, n.m.raced) || !in(n.m.deep, 0, n.m.lost) || !in(n.m.slow, 0, n.m.raced) || !in(n.m.cut, 0, n.m.raced) ||
                !in(cents, 0, n.m.raced * 100) || !in(mpool, -1, 1000000)) return false;
            n.m.shown = cents / 100.0;
            n.m.pool = mpool < 0 ? -1.0f : mpool * 0.001f;
            for (int i = 0; i < kAll; i++) {
                long long sum = 0;
                if (sscanf(q, " of %d%n", &n.m.n[i], &used) != 1 || !in(n.m.n[i], 0, n.m.raced)) return false;
                q += used;
                for (int& v : n.m.in[i]) {
                    if (sscanf(q, "%d%n", &v, &used) != 1 || !in(v, 0, n.m.raced)) return false;
                    q += used;
                    sum += v;
                }
                if (sum != n.m.n[i]) return false;
            }
        }
        if (se != setup) g.other_setup();
        *this = g;
        say(why, sizeof why, "as in the last session");
        return true;
    }

private:
    plan before;                                   // add()ed to it at the last load, and no race has held since
    bool added = false;
    enum { kGood, kFair, kWait, kBad, kProcessor };
    enum { kForGood = 1000 };

    template <class... A> static void say(char* b, size_t n, const char* f, A... a) { snprintf(b, n, f, a...); }

    // What the races of this kind showed. Its times are brought up to date: at once when a picture took longer, slowly when it took less.
    int judge(int k, const screen& s)
    {
        need& n = kind[k];
        const measure& m = n.m;
        const float due = (float)(p.rate[k] ? p.rate[k] : kGame) / 1000.0f, mean = fmaxf(m.mean(), 0.2f);
        const bool any = p.rate[k] && s.any();
        const bool slow = m.slow * 20 >= m.raced, many = (any ? m.deep : m.lost) * 10 >= m.raced || slow;
        float now[kAll];
        for (int i = 0; i < kAll; i++) now[i] = m.tenth(i) < 0.0f ? -1.0f : m.tenth(i) / (mean * due) / cost(i, p);
        n.known = true;
        n.cut = m.cut * 2 >= m.raced;
        if (m.pool >= 0.0f) n.pool = m.pool / thread_cost(p);

        // The part at its limit. None is, and pictures were lost: threads waited for each other, which counts for the drawing thread.
        const bool card = m.tenth(kCard) >= 0.85f, thread = m.tenth(kThread) >= 0.85f || m.tenth(kLoop) >= 0.90f || slow || n.cut;
        if (!many) {
            for (int i = 0; i < kAll; i++) learn(n, i, now[i]);
            for (int& h : n.hold) if (h && h < kForGood) h--;
            n.bad = n.hot = 0;
            if (n.good < 1000) n.good++;
            if (m.lost * 20 <= m.raced) {
                for (int i = 0; i < kAll; i++) n.held[i] = fmaxf(n.held[i], asks(i, p, p.rate[k]));
                return kGood;
            }
            say(why, sizeof why, "about right");
            return kFair;
        }
        n.bad++;
        bool before = true;                                              // it has held as much as this
        for (int i = 0; i < kAll; i++) before = before && held(n, i, p, p.rate[k]);
        if ((n.good >= 2 || before || (opt.ran && !n.times[kCard])) && n.bad < 2) { say(why, sizeof why, "one race with lost pictures doesn't count yet"); return kWait; }
        n.good = 0;
        // A PC whose processor is too slow loses pictures in every race. Its card is full all of a sudden: another program's work, once.
        const bool knows = n.time[kCard] >= 0.0f && load(n, kCard, p, p.rate[k]) <= 0.80f;
        n.hot = card ? n.hot + 1 : 0;
        if (card && knows && n.hot < 2) { say(why, sizeof why, "one race with a card that is busier than it ever was doesn't count"); return kWait; }
        if (!card && n.hold[kCard] && n.hold[kCard] < kForGood) n.hold[kCard]--;
        // Where as much has held before, something disturbs it or this track is a heavy one: a step back (a little more than this plan
        // has time for), not a new measure of the PC.
        const auto real = [&](int i, float t) {
            return (before || (knows && i == kCard)) && n.time[i] > 0.0f ? fminf(t, fmaxf(n.time[i] * 1.3f, 0.95f / asks(i, p, p.rate[k]))) : t;
        };
        const float took = 1.0f / (mean * due);                          // seconds from picture to picture
        const int limit = m.tenth(kThread) >= 0.85f ? kThread : kLoop;
        const float of_card = real(kCard, fmaxf(now[kCard], took / cost(kCard, p))), of_thread = real(limit, fmaxf(now[kThread], took / cost(kThread, p)));
        for (int i = 0; i < kAll; i++) learn(n, i, real(i, now[i]));
        if (card) fail(n, kCard, of_card, before || knows);
        if (thread || !card) fail(n, limit, of_thread, before);
        return card || p.rate[k] || (p.distance && opt.distance) ? kBad : kProcessor;
    }
    static void learn(need& n, int part, float now)
    {
        if (now < 0.0f) return;
        float& t = n.time[part];
        t = t < 0.0f || now > t ? now : t * 0.7f + now * 0.3f;
    }
    static void fail(need& n, int part, float time, bool before)
    {
        n.failed[part] = time;
        if (!n.hold[part]) n.times[part] = n.times[part] < 2 ? n.times[part] + 1 : 2;     // (again while it still counts: the same time once more)
        n.hold[part] = n.times[part] > 1 ? kForGood : before ? 10 : 30;      // the second time: not again until the build, the card or a setting changes
    }

    // Pictures were lost in races of kind k. Right after something was added, and what was there before it had held: that again. Else
    // things go back from the end of the order until the parts that failed have time.
    bool back(int k, const screen& s)
    {
        const need& n = kind[k];
        const plan was = p;
        bool undo = added;
        for (int i = 0; i < kAll; i++) undo = undo && asks(i, before, before.rate[k]) <= n.held[i] * 1.002f;
        added = false;
        if (undo && memcmp(&p, &before, sizeof p)) {
            p = before;
            say(why, sizeof why, "pictures were lost with what was new");
            return true;
        }
        const auto too_much = [&](int part, const plan& q, int rate) { return n.hold[part] && n.failed[part] > 0.0f && load(n, part, q, rate) > 0.88f; };
        const auto full = [&](int part) { return too_much(part, p, p.rate[k]); };
        bool did = false;
        // A rate the player chose may be out of reach. As long as 60 have the time it costs no picture the game had: not High shadows,
        // exact pixels, reflections x2 or 1080 lines. What is above those goes, but the shadows and reflections only if that is enough.
        const auto spared = [&] { return chosen(k) && !too_much(kCard, p, 0); };
        for (int i = kOrderN - 1; i >= 0; i--) {
            const bool card = full(kCard), thread = full(kThread) || full(kLoop);
            if (!card && !thread) break;
            const int o = kOrder[i];
            if (o == kDistance3 || o == kDistance2 || o == kDistance1) {
                if (opt.distance && thread && p.distance >= o - kDistance1 + 1) { p.distance = o - kDistance1; did = true; }
            } else if (o == kRate) {
                while (opt.rate && p.rate[k] && (full(kCard) || full(kThread) || full(kLoop))) { p.rate[k] = at_most(s, p.rate[k], p.rate[k]); did = true; }
            } else if (!card) {
                continue;
            } else if (o == kLines) {
                int v[RSX_AUTO_RES_STEPS];
                const int have = rsx_auto_res_steps(opt.top, v);
                for (int j = 0; opt.lines && j < have && full(kCard); j++) {
                    if (v[j] >= lines(p)) continue;
                    if (v[j] < kFullLines && spared()) break;
                    p.lines = v[j];
                    did = true;
                }
            } else if (o == kReflections4 || o == kReflections2) {
                const int to = o == kReflections4 ? 1 : 0;
                if (opt.reflections && p.reflections > to && (to || !spared())) { p.reflections = to; did = true; }
            } else if (o == kShadowsUltra || o == kShadowsHigh) {
                const int to = o == kShadowsUltra ? 1 : 0;
                if (opt.shadows && p.shadows > to && (to || !spared())) { p.shadows = to; did = true; }
            } else if (o == kExact) {
                if (opt.exact && p.exact && !spared()) { p.exact = 0; did = true; }
            }
        }
        if (spared() && full(kCard) && lines(p) == lines(was)) { p.shadows = was.shadows; p.reflections = was.reflections; }
        // What went before the rate did, and has its time again without that, stays after all.
        const auto keep = [&](int plan::*what) {
            plan q = p;
            for (q.*what = was.*what; q.*what > p.*what; (q.*what)--)
                if (!too_much(kCard, q, q.rate[k]) && !too_much(kThread, q, q.rate[k]) && !too_much(kLoop, q, q.rate[k])) { p = q; break; }
        };
        if (lines(p) == lines(was))
            for (int plan::*what : {&plan::shadows, &plan::exact, &plan::reflections, &plan::distance}) keep(what);
        did = memcmp(&was, &p, sizeof p) != 0;
        const char* const what = n.hold[kCard] && n.failed[kCard] > 0.0f && n.m.tenth(kCard) >= 0.85f ? "the graphics card" : "the processor";
        say(why, sizeof why, did ? "pictures were lost, too much for %s" : "pictures were lost, and there is nothing left to take from %s", what);
        return true;
    }

    // Time to spare: things are added from the beginning of the order. processor: pictures were lost for its sake, so only what the card
    // alone works for, and that with more room.
    void add(const screen& s, bool processor)
    {
        const plan was = p;
        const float most = processor ? 0.55f : 0.70f;
        bool lines_wait = false;                                       // the rest leaves them the room
        for (int i = 0; i < kOrderN; i++) {
            const int o = kOrder[i];
            plan q = p;
            if (o == kLines) {
                if (!opt.lines) continue;
                int v[RSX_AUTO_RES_STEPS];
                for (int have = rsx_auto_res_steps(opt.top, v), j = 0; j < have && v[j] > lines(p); j++) {
                    q.lines = v[j];
                    if (opt.exact && !exact(p)) q.exact = 0;             // its turn comes later
                    plan sixty = q;                                      // up to kFullLines lines have to fit 60 a second, not what the player chose
                    for (int k = 0; k < kKinds; k++) if (chosen(k) && lines(q) <= kFullLines) sixty.rate[k] = 0;
                    if (fits(q, kCard, most, true) || fits(sixty, kCard, most, true)) { p = q; break; }
                }
                continue;
            }
            if (o == kShadowsHigh)
                for (const need& n : kind) lines_wait |= n.known && lines_first(n, p);
            const bool top = !opt.lines || lines(p) >= opt.top;        // (nothing worth more was taken back)
            if (o == kRate) {
                for (int k = 0; opt.rate && !processor && k < kKinds; k++)
                    if (kind[k].known && kind[k].good) p.rate[k] = best_rate(kind[k], s, p, p.rate[k], true);
                continue;
            }
            if (o == kShadowsHigh || o == kShadowsUltra) {
                q.shadows = o == kShadowsHigh ? 1 : 2;
                if (opt.shadows && q.shadows <= opt.shadows_top && !lines_wait && p.shadows == q.shadows - 1 && fits(q, kCard, most, top)) p = q;
            } else if (o == kExact) {
                q.exact = 1;
                if (opt.exact && !lines_wait && !p.exact && exact(q) && fits(q, kCard, most, top)) p = q;
            } else if (o == kReflections2 || o == kReflections4) {
                q.reflections = o == kReflections2 ? 1 : 2;
                if (opt.reflections && !lines_wait && p.reflections == q.reflections - 1 && fits(q, kCard, most, top)) p = q;
            } else {
                q.distance = o - kDistance1 + 1;
                if (opt.distance && !processor && !lines_wait && p.distance == q.distance - 1 && fits(q, kCard, most, false) && fits(q, kThread, 0.56f, false) && fits(q, kLoop, 0.56f, false) &&
                    room(q)) p = q;
            }
        }
        if (!memcmp(&was, &p, sizeof p)) return;
        say(why, sizeof why, processor ? "the graphics card has time to spare, the processor doesn't" : "time to spare");
        before = was;
        added = true;
    }
    bool fits(const plan& q, int part, float most, bool as_before) const       // as_before: what has held once is enough
    {
        bool one = false;
        for (int k = 0; k < kKinds; k++) {
            if (!kind[k].known) continue;
            const float l = load(kind[k], part, q, q.rate[k]);
            if ((l < 0.0f && part != kLoop) || (l > most && !(as_before && l <= 0.95f && held(kind[k], part, q, q.rate[k]))) || (part == kThread && kind[k].cut)) return false;
            one = true;
        }
        return one;
    }
    bool room(const plan& q) const                 // in the memory for drawing commands
    {
        for (const need& n : kind) if (n.known && n.pool * thread_cost(q) > 0.55f) return false;
        return true;
    }
    bool full(const screen& s) const
    {
        for (int k = 0; k < kKinds; k++) if (opt.rate && kind[k].known && s.most() >= 63000 && p.rate[k] < s.most() - 500) return false;
        return (!opt.lines || lines(p) >= opt.top) && (!opt.shadows || p.shadows == opt.shadows_top) && (!opt.exact || p.exact || lines(p) != opt.window) && (!opt.reflections || p.reflections == 2) &&
               (!opt.distance || p.distance == 3);
    }

    bool told(const plan& was)                     // `step`: what is another than it was
    {
        size_t at = 0;
        const auto put = [&](const char* f, auto... v) {
            if (at) at += (size_t)snprintf(step + at, sizeof step - at, ", ");
            if (at < sizeof step) at += (size_t)snprintf(step + at, sizeof step - at, f, v...);
            if (at >= sizeof step) at = sizeof step - 1;
        };
        static const char* const sh[3] = {"Standard", "High", "Ultra"};
        if (lines(was) != lines(p)) put("%d lines (were %d)", lines(p), lines(was));
        for (int k = 0; k < kKinds; k++)
            if (was.rate[k] != p.rate[k])
                put("%.4g a second with %s (was %.4g)", p.rate[k] ? p.rate[k] / 1000.0 : 60.0, k == kFew ? "few cars" : k == kSome ? "some cars" : "many cars",
                    was.rate[k] ? was.rate[k] / 1000.0 : 60.0);
        if (was.shadows != p.shadows) put("shadows %s (were %s)", sh[p.shadows], sh[was.shadows]);
        if (exact(was) != exact(p)) put("exact pixels %s", exact(p) ? "on" : "off");
        if (was.reflections != p.reflections) put("reflections x%d (were x%d)", 1 << p.reflections, 1 << was.reflections);
        if (was.distance != p.distance) put("detail distance x%.1f (was x%.1f)", factor(p.distance), factor(was.distance));
        return at > 0;
    }

    // What a player gets most from, first.
    enum { kLines, kRate, kShadowsHigh, kExact, kReflections2, kShadowsUltra, kReflections4, kDistance1, kDistance2, kDistance3 };
    static constexpr int kOrder[] = {kLines, kRate, kShadowsHigh, kExact, kReflections2, kDistance1, kShadowsUltra, kDistance2, kReflections4, kDistance3};
    static constexpr int kOrderN = sizeof kOrder / sizeof kOrder[0];
};
