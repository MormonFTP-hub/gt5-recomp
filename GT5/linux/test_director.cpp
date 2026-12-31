// test_director.cpp - [director] whole made-up races through gt5_director_plan.h: what it shows, how long, from where.
//   g++ -std=c++17 -O2 -I GT5/src GT5/linux/test_director.cpp && ./a.out [-v]
// Everything is held against what the made-up race knows of itself (who was where, who went past whom, how high the ground lies and where
// it ends), not against the planner's own numbers.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <chrono>

#include "gt5_director_plan.h"

using namespace director;

static int s_bad, s_talk;
static void ok(bool yes, const char* what) { if (!yes) s_bad++; if (!yes || s_talk) printf("  %s  %s\n", yes ? "ok   " : "WRONG", what); }
#define OK(yes, ...) do { char t_[200]; snprintf(t_, sizeof t_, __VA_ARGS__); ok(yes, t_); } while (0)

struct Dice { uint32_t v; float roll() { v = v * 1664525u + 1013904223u; return (v >> 8) / 16777216.0f; } float in(float a, float b) { return a + (b - a) * roll(); } };

// ---- a made-up track: bends, hills, walls that come close -----------------------------------------------------------------
struct Leg { float go, r, deg; };
struct World {
    std::vector<float> x, y, th, k, z, right, left;      // every metre; right and left: where the ground ends (metres from the middle)
    float half = 5.5f, len = 0;
    bool closed = true;
    int n = 0;
    Surface sf;
    int wrap(int i) const { return closed ? ((i % n) + n) % n : i < 0 ? 0 : i >= n ? n - 1 : i; }
    float mix(const std::vector<float>& a, float s) const { const float f = floorf(s); const int i = (int)f; return a[wrap(i)] + (a[wrap(i + 1)] - a[wrap(i)]) * (s - f); }
    V3 at(float s, float nn) const
    {
        const int i = wrap((int)floorf(s));
        const float d = s - floorf(s), t = th[i] + d * k[i];
        return {x[i] + cosf(t) * d - sinf(t) * nn, y[i] + sinf(t) * d + cosf(t) * nn, mix(z, s)};
    }
    float dir(float s) const { const int i = wrap((int)floorf(s)); return th[i] + (s - floorf(s)) * k[i]; }
    void find(V3 p, float* s, float* nn) const           // the nearest metre of the middle
    {
        float b = 1e18f;
        int e = 0;
        for (int i = 0; i < n; i++) { const float q = (x[i] - p.x) * (x[i] - p.x) + (y[i] - p.y) * (y[i] - p.y); if (q < b) { b = q; e = i; } }
        *s = (float)e; *nn = -(p.x - x[e]) * sinf(th[e]) + (p.y - y[e]) * cosf(th[e]);
    }
    void make(const Leg* legs, int count, int times, float hills, bool round, Dice& d)
    {
        closed = round;
        float px = 0, py = 0, t = 0;
        for (int q = 0; q < times; q++)
            for (int g = 0; g < count; g++) {
                const float l = legs[g].r != 0 ? fabsf(legs[g].r) * legs[g].deg * kPi / 180 : legs[g].go, kk = legs[g].r != 0 ? 1 / legs[g].r : 0;
                const int m = std::max(1, (int)(l + 0.5f));
                for (int i = 0; i < m; i++) {
                    x.push_back(px); y.push_back(py); th.push_back(t); k.push_back(kk * l / m);
                    px += cosf(t + kk * l / m / 2) * l / m; py += sinf(t + kk * l / m / 2) * l / m; t += kk * l / m;
                }
            }
        n = (int)x.size(); len = (float)n;
        const float a = d.in(0, 6), b = d.in(0, 6);
        for (int i = 0; i < n; i++) {
            const float f = 2 * kPi * i / n;
            z.push_back(200 + hills * (sinf(f * 2 + a) + 0.4f * sinf(f * 5 + b)));
            // wide grass, or a wall a metre from the road for a while
            const bool narrow = i % 700 > 520;
            right.push_back(-(half + (narrow ? 1.0f : 9 + 4 * sinf(f * 7 + a)))); left.push_back(half + (i % 900 > 760 ? 1.0f : 10 + 5 * sinf(f * 6 + b)));
        }
        const int st = 4, rows = n / st;
        for (int i = 0; i < rows; i++) {
            const int c = i * st;
            const float across[4] = {right[c], -half, half, left[c]};
            for (float nn : across) { const V3 p = at((float)c, nn); sf.px.push_back(p.x); sf.py.push_back(p.y); sf.pz.push_back(p.z - fabsf(nn) * 0.02f); }
        }
        for (int i = 0; i < (closed ? rows : rows - 1); i++)
            for (int q = 0; q < 3; q++) {
                const uint32_t o = i * 4 + q, e = (i + 1) % rows * 4 + q, kind = q == 1 ? 1 : 9;
                const uint32_t w[8] = {o, o + 1, e, kind, o + 1, e + 1, e, kind};
                sf.tri.insert(sf.tri.end(), w, w + 8);
            }
        sf.length = len;
        sf.index();
    }
};

// ---- a made-up race ---------------------------------------------------------------------------------------------------------
struct Driver { float s, n = 0, v = 0, pace, want = 0, spin = 0, turned = 0; int past = -1; float push = 0; };
struct Race {
    const World* w = nullptr;
    int cars = 0, frames = 0;
    std::vector<V3> p;                                   // frame * cars + car
    std::vector<float> s, v, yaw;
    std::vector<uint8_t> away;                           // the recording has it somewhere else
    std::vector<Cars::Mark> laps;
    struct Past { int f, a, b; };
    std::vector<Past> passes;                            // a went past b at frame f
    struct Spin { int f, car; };
    std::vector<Spin> spins;
    int start = 0, finish = -1;
    size_t at(int f, int i) const { return (size_t)f * cars + i; }

    void run(const World& world, int n, float seconds, int race_laps, float calm, Dice& d, float trouble = 0.00004f, float bold = 0.0016f)
    {
        w = &world; cars = n; frames = (int)(seconds / kFrame);
        std::vector<float> top(world.n);
        for (int i = 0; i < world.n; i++) top[i] = std::min(78.0f, sqrtf(13.5f / std::max(fabsf(world.k[i]), 1e-4f)));
        for (int r = 0; r < 2; r++) {
            for (int i = world.n - 1; i >= 0; i--) top[i] = std::min(top[i], sqrtf(top[world.wrap(i + 1)] * top[world.wrap(i + 1)] + 2 * 11.0f));
            for (int i = 0; i < world.n; i++) top[i] = std::min(top[i], sqrtf(top[world.wrap(i - 1)] * top[world.wrap(i - 1)] + 2 * 6.0f));
        }
        std::vector<Driver> c(n);
        for (int i = 0; i < n; i++) { c[i].s = (world.closed ? -8.0f : 200.0f) - 8.0f * i; c[i].n = i & 1 ? 2.2f : -2.2f; c[i].pace = 1.0f - 0.0022f * i - d.in(0, calm); }
        p.resize((size_t)frames * n); s.resize(p.size()); v.resize(p.size()); yaw.resize(p.size()); away.assign(p.size(), 0);
        start = (int)(4 / kFrame);
        std::vector<int> lap(n, 0);
        std::vector<uint8_t> done(n, 0);
        for (int f = 0; f < frames; f++) {
            for (int i = 0; i < n; i++) {
                Driver& a = c[i];
                if (f < start) continue;
                if (f % 300 == i * 17 % 300) a.pace = std::max(0.93f, std::min(1.01f, a.pace + d.in(-0.006f, 0.006f)));
                float to = top[world.wrap((int)a.s)] * a.pace;
                int j = -1;                              // the next one ahead
                float gap = 1e9f;
                for (int q = 0; q < n; q++) if (q != i && c[q].s >= a.s && c[q].s - a.s < gap) { gap = c[q].s - a.s; j = q; }
                if (gap > 8 && gap < 45) to *= 1.012f;   // in its slipstream
                if (a.past >= 0 && c[a.past].s < a.s - 9) a.past = -1;
                if (a.past < 0 && j >= 0 && gap < 12 && a.pace > c[j].pace - 0.004f && f > start + 300 && d.roll() < bold) { a.past = j; a.push = d.in(1.04f, 1.10f); a.want = c[j].n > 0 ? -2.4f : 2.4f; }
                if (a.past >= 0) { to *= a.push; a.want = c[a.past].n > a.want ? std::min(a.want, -1.6f) : std::max(a.want, 1.6f); }
                else {
                    if (j >= 0 && gap < 6.5f && fabsf(c[j].n - a.n) < 2.2f) to = std::min(to, c[j].v - (6.5f - gap));
                    else if (j >= 0 && gap < 10 && fabsf(c[j].n - a.n) < 2.2f) to = std::min(to, c[j].v + (gap - 6.5f));
                    if (f > start + 240) a.want *= 0.997f;
                }
                if (a.spin <= 0 && f > start + 900 && a.v > 25 && d.roll() < trouble) { a.spin = 2.2f; spins.push_back({f, i}); a.past = -1; }
                if (a.spin > 0) { a.spin -= kFrame; a.turned += 2 * kPi / 2.2f * kFrame; to = 7; } else a.turned = 0;
                if (done[i]) to = std::min(to, 35.0f);
                a.v += clampf(to - a.v, -(a.spin > 0 ? 16.0f : 12.0f) * kFrame, 7.0f * kFrame);
                a.v = std::max(a.v, 0.0f);
                a.n += clampf(a.want - a.n, -2.5f * kFrame, 2.5f * kFrame);
                const float before = a.s;
                a.s += a.v / std::max(0.5f, 1 - a.n * world.k[world.wrap((int)a.s)]) * kFrame;
                if (!world.closed) a.s = std::min(a.s, world.len - 30);
                if (world.closed && !done[i] && floorf(a.s / world.len) != floorf(before / world.len)) {
                    laps.push_back({i, f, ++lap[i]});
                    if (lap[i] == race_laps + 1) { done[i] = 1; if (finish < 0) finish = f; }
                }
            }
            for (int i = 0; i < n; i++) {
                const Driver& a = c[i];
                V3 q = world.at(a.s, a.n);
                q.z -= fabsf(a.n) * 0.02f;
                p[at(f, i)] = q; s[at(f, i)] = a.s; v[at(f, i)] = a.v; yaw[at(f, i)] = world.dir(a.s) + a.turned;
            }
        }
        // who went past whom: two seconds behind, then two seconds ahead, neither of them in a spin
        const int hold = (int)(2 / kFrame);
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++) {
                if (i == j) continue;
                for (int f = hold; f + hold < frames; f++) {
                    if (!(s[at(f, i)] >= s[at(f, j)] && s[at(f - 1, i)] < s[at(f - 1, j)])) continue;
                    bool good = s[at(f + hold, i)] - s[at(f + hold, j)] < 60;
                    for (int q = 5; q < hold && good; q++) good = s[at(f - q, i)] < s[at(f - q, j)] && s[at(f + q, i)] > s[at(f + q, j)];
                    for (const Spin& e : spins) if ((e.car == i || e.car == j) && f > e.f - 60 && f < e.f + 600) good = false;
                    if (good && v[at(f, i)] > 10) passes.push_back({f, i, j});
                }
            }
    }
    // The recording loses a car: from f on it drifts off, `frames` later it is put back.
    void lose(int car, int f0, int count)
    {
        for (int f = f0; f < f0 + count && f < frames; f++) {
            const float t = (f - f0) * kFrame;
            V3& q = p[at(f, car)];
            q.x += 0.8f * t * t; q.y += 0.5f * t * t;
            float ss, nn;
            w->find(q, &ss, &nn);
            const int i = w->wrap((int)ss);
            if (nn < w->right[i] - 1 || nn > w->left[i] + 1 || t > 5) away[at(f, car)] = 1;      // nobody could tell before
        }
    }
    void give(Plan& plan, int me) const
    {
        plan.cars.begin(cars, me);
        for (int f = 0; f < frames; f++)
            for (int i = 0; i < cars; i++) {
                const V3 q = p[at(f, i)];
                // the game's own: y up, a car looks along -z; turned by `h` about the upright axis
                const float h = yaw[at(f, i)] - kPi / 2, place[3] = {q.x, q.z, -q.y}, turn[4] = {0, sinf(h / 2), 0, cosf(h / 2)};
                plan.cars.add(f, i, true, place, turn);
            }
        plan.cars.laps = laps;
    }
};

struct Tally { double all = 0, by[KINDS] = {}; int shots = 0, passes = 0, seen = 0, idle = 0, own = 0, both = 0; double fights = 0, fight_seen = 0; float hard = 0, fast = 0, turn = 0, low = 9; };

static void check(const char* name, const Race& r, Plan& plan, Tally& sum, bool ground, bool strict = true)
{
    const World& w = *r.w;
    const int n = r.cars;
    if (s_talk) printf("%s: %d cars, %.0f s, %zu passes, %zu spins, %zu shots\n", name, n, r.frames * kFrame, r.passes.size(), r.spins.size(), plan.shots.size());
    // whole, in order, not too short and not too long
    bool whole = !plan.shots.empty() && plan.shots[0].a == 0 && plan.shots.back().b >= r.frames;
    int shorts = 0, longs = 0, fro = 0;
    for (size_t q = 0; q < plan.shots.size(); q++) {
        const Shot& a = plan.shots[q];
        const float l = (std::min(a.b, r.frames) - a.a) * kFrame;
        if (q + 1 < plan.shots.size()) { whole &= a.b == plan.shots[q + 1].a; shorts += l < 3.99f; }
        if (l > 12.6f) {                                 // longer only while something happens that can't be cut
            longs += l > 19.6f;
            bool why = false;
            for (const Race::Past& e : r.passes) why |= e.f > a.a - 120 && e.f < a.b + 120;
            for (const Race::Spin& e : r.spins) why |= e.f > a.a - 120 && e.f < a.b + 120;
            longs += !why && r.finish < 0;
        }
        if (q >= 2 && plan.shots[q - 2].car == a.car && plan.shots[q - 1].car != a.car) {
            const Shot& b = plan.shots[q - 1];
            bool news = false;                           // back so soon only when something happens to it
            for (const Race::Past& e : r.passes) news |= (e.a == a.car || e.b == a.car) && e.f > a.a - 60 && e.f < a.b + 60;
            for (const Race::Spin& e : r.spins) news |= e.car == a.car && e.f > a.a - 60 && e.f < a.b;
            const bool f_ = (b.b - b.a) * kFrame < 7.9f && !news;
            fro += f_;
            if (f_ && s_talk) printf("    fro: %.1f s back to %d from %d\n", a.a * kFrame, a.car, b.car);
        }
        fro += q && a.what != SPIN && a.what != FINISH && plan.shots[q - 1].car != a.car && a.with == plan.shots[q - 1].car && plan.shots[q - 1].with == a.car;
    }
    OK(whole, "%s: the shots follow each other from the first step to the last", name);
    OK(!shorts && !longs, "%s: none shorter than 4 s (%d), none longer than 12 without a reason (%d)", name, shorts, longs);
    OK(!fro, "%s: never to and fro between two cars (%d)", name, fro);
    // passes: how many are shown, and none is cut through
    int cut_through = 0, both = 0, own = 0, seen = 0, idle = 0;
    for (const Race::Past& e : r.passes) {
        const Shot* a = plan.at((float)e.f);
        if (!a) continue;
        const bool in_it = a->car == e.a || a->car == e.b || a->with == e.a || a->with == e.b;
        bool other = r.finish > 0 && abs(r.finish - e.f) < 420;                       // the picture was busy with another one, a spin, the finish
        for (const Race::Past& o : r.passes) if (&o != &e && o.f > a->a - 60 && o.f < a->b + 60 && abs(o.f - e.f) < 420) other |= a->car == o.a || a->car == o.b;
        for (const Race::Spin& o : r.spins) if (o.f > e.f - 420 && o.f < e.f + 300) other |= a->car == o.car;
        seen += in_it; idle += !in_it && !other;
        if (!in_it && !other && s_talk) {
            bool known = false;
            for (const Event& o : plan.story.events) known |= o.what == PASS && o.car == e.a && o.with == e.b && abs(o.at * kTick - e.f) < 200;
            printf("    missed: %d past %d at %.1f s, %s; it showed %d (%s)\n", e.a, e.b, e.f * kFrame, known ? "known" : "not known", a->car, what_name(a->what));
        }
        if (a->car == e.a || a->car == e.b)
            for (const Shot& q : plan.shots) if (q.a > e.f - 90 && q.a < e.f + 60) {
                cut_through++;
                bool known = false;
                for (const Event& o : plan.story.events) known |= o.what == PASS && o.car == e.a && o.with == e.b && abs(o.at * kTick - e.f) < 200;
                if (s_talk) printf("    cut at %.2f s through the pass of %d and %d at %.2f s, %s\n", q.a * kFrame, e.a, e.b, e.f * kFrame, known ? "a known one" : "not a known one");
            }
        if ((a->car == e.a || a->car == e.b) && a->kind != TV) {
            View c;
            float px, py, d;
            plan.view(*a, (float)e.f, &c);
            own++;
            both += project(c, r.p[r.at(e.f, e.a)] + V3{0, 0, 0.6f}, &px, &py, &d) && project(c, r.p[r.at(e.f, e.b)] + V3{0, 0, 0.6f}, &px, &py, &d);
        }
    }
    OK(!cut_through, "%s: no cut from a second and a half before a pass to a second after it (%d)", name, cut_through);
    if (strict) OK(idle <= 1 + (int)r.passes.size() / 20, "%s: %d of %zu passes shown, %d missed while it showed nothing special", name, seen, r.passes.size(), idle);
    sum.passes += (int)r.passes.size(); sum.seen += seen; sum.idle += idle; sum.own += own; sum.both += both;
    int spins = 0, spins_seen = 0;
    for (const Race::Spin& e : r.spins) {
        const Shot* a = plan.at((float)e.f + 45);
        spins++;
        bool other = r.finish > 0 && abs(r.finish - e.f) < 420;
        for (const Race::Past& o : r.passes) if (abs(o.f - e.f) < 480) other |= a->car == o.a || a->car == o.b;
        for (const Race::Spin& o : r.spins) if (&o != &e && abs(o.f - e.f) < 480) other |= a->car == o.car;
        spins_seen += a->car == e.car || other;
    }
    if (strict && spins) OK(spins_seen * 10 >= spins * 8, "%s: %d of %d spins shown", name, spins_seen, spins);
    if (r.finish > 0) { const Shot* a = plan.at((float)r.finish); bool first = false; for (const Cars::Mark& m : r.laps) if (m.frame == r.finish) first |= m.car == a->car || m.car == a->with; if (!first && s_talk) printf("    line at %.1f s, it showed %d; planned winner %d\n", r.finish * kFrame, a->car, plan.story.won); OK(first, "%s: the winner is in the picture at the line", name); }
    // time in fights
    std::vector<int> row(n);
    for (int f = r.start + 60; f < r.frames; f += 15) {
        for (int i = 0; i < n; i++) row[i] = i;
        std::sort(row.begin(), row.end(), [&](int a, int b) { return r.s[r.at(f, a)] > r.s[r.at(f, b)]; });
        const Shot* a = plan.at((float)f);
        bool any = false, shown = false;
        for (int i = 0; i + 1 < n; i++) {
            const float g = r.s[r.at(f, row[i])] - r.s[r.at(f, row[i + 1])], v = r.v[r.at(f, row[i + 1])];
            if (v < 10 || g > 0.7f * v || r.away[r.at(f, row[i])] || r.away[r.at(f, row[i + 1])]) continue;
            any = true;
            shown |= a->car == row[i] || a->car == row[i + 1];
        }
        sum.fights += any; sum.fight_seen += shown;
    }
    // the cameras, picture by picture, held against the made-up world itself
    int under = 0, outside = 0, blind = 0, touch = 0, gone = 0, lost = 0, looked = 0, away = 0;
    float speed = 0, push = 0, turn = 0, low = 9;
    for (size_t q = 0; q < plan.shots.size(); q++) {
        const Shot& a = plan.shots[q];
        sum.by[a.kind] += (std::min(a.b, r.frames) - a.a) * kFrame; sum.all += (std::min(a.b, r.frames) - a.a) * kFrame; sum.shots++;
        for (int f = a.a; f < a.b && f < r.frames; f++) if (r.away[r.at(f, a.car)]) { if (!away++ && s_talk) printf("    away: car %d at %.1f s\n", a.car, f * kFrame); }
        if (a.kind == TV) continue;
        View c, b, z;
        const bool flies = a.kind == BEHIND || a.kind == AHEAD || a.kind == BESIDE, rides = a.kind == TAIL || a.kind == WHEEL;
        for (int f = a.a; f < a.b && f < r.frames; f++) {
            if (!plan.view(a, (float)f, &c)) { lost++; break; }
            if (f > a.a + 1) {
                turn = std::max(turn, rides ? 0.0f : fabsf(c.yaw - b.yaw) / kFrame);
                if (flies) { speed = std::max(speed, size(c.p - b.p) / kFrame); push = std::max(push, size(c.p - b.p - (b.p - z.p)) / (kFrame * kFrame)); }
            }
            z = f > a.a ? b : c; b = c;
            if (!ground || f % 5) continue;
            float s, nn;
            w.find(c.p, &s, &nn);
            const V3 g = w.at(s, 0);
            const float high = c.p.z - (g.z - fabsf(nn) * 0.02f);
            low = std::min(low, high);
            under += high < 0.1f || high > 5.2f;
            outside += nn < w.right[w.wrap((int)s)] + 0.3f || nn > w.left[w.wrap((int)s)] - 0.3f;
            for (int i = 0; i < n; i++) if (i != a.car && !(rides && i == a.with) && !r.away[r.at(f, i)]) { const V3 d = r.p[r.at(f, i)] - c.p; touch += hypotf(d.x, d.y) < 1.7f && fabsf(d.z) < 2.5f; }
            if (a.kind == WHEEL) continue;
            const int who = a.kind == TAIL && a.with >= 0 && r.s[r.at((a.a + std::min(a.b, r.frames)) / 2, a.with)] < r.s[r.at((a.a + std::min(a.b, r.frames)) / 2, a.car)] ? a.with : a.car;
            const V3 t = r.p[r.at(f, who)] + V3{0, 0, 0.6f};
            float px, py, d;
            looked++;
            gone += !project(c, t, &px, &py, &d) && a.kind != TAIL;
            for (float e = 0.1f; e < 0.95f; e += 0.1f) {
                const V3 m = c.p + (t - c.p) * e;
                w.find(m, &s, &nn);
                const int i = w.wrap((int)s);
                if (nn < w.right[i] - 1.5f || nn > w.left[i] + 1.5f || m.z < w.z[i] - fabsf(nn) * 0.02f) { blind++; break; }
            }
        }
    }
    OK(away <= 15, "%s: no car the recording has lost is followed (%d steps)", name, away);
    OK(!lost && !gone, "%s: whom it shows is there and in the picture (%d of %d not)", name, gone + lost, looked);
    if (ground) {
        OK(!under, "%s: no camera in the ground or too high over it (%d; lowest %.2f m)", name, under, low);
        OK(!outside, "%s: none behind the end of the ground (%d)", name, outside);
        OK(blind * 200 <= looked, "%s: nothing between camera and car (%d of %d)", name, blind, looked);
    }
    OK(!touch, "%s: no car drives through a camera (%d)", name, touch);
    OK(speed < 105 && push < 45 && turn < 1.9f, "%s: no camera jerks (%.0f m/s, %.0f m/s2, %.0f degrees a second at most)", name, speed, push, turn * 180 / kPi);
    sum.fast = std::max(sum.fast, speed); sum.hard = std::max(sum.hard, push); sum.turn = std::max(sum.turn, turn); sum.low = std::min(sum.low, low);
    if (s_talk) for (const Shot& a : plan.shots) printf("    %6.1f %5.1f s  car %2d with %2d  %-7s %s (%.2f)\n", a.a * kFrame, (std::min(a.b, r.frames) - a.a) * kFrame, a.car, a.with, what_name(a.what), kind_name(a.kind), a.score);
}

static const Leg kHalf[] = {{420, 0, 0}, {0, 60, 90}, {180, 0, 0}, {0, -40, 60}, {120, 0, 0}, {0, 45, 120}, {260, 0, 0}, {0, 90, 30}};
static const Leg kLong[] = {{900, 0, 0}, {0, 120, 90}, {300, 0, 0}, {0, 70, 60}, {200, 0, 0}, {0, -80, 40}, {500, 0, 0}, {0, 30, 70}};
static const Leg kPass[] = {{700, 0, 0}, {0, 100, 60}, {200, 0, 0}, {0, -60, 90}, {300, 0, 0}, {0, 50, 70}, {600, 0, 0}, {0, -150, 40}, {500, 0, 0}};

int main(int argc, char** argv)
{
    s_talk = argc > 1 && !strcmp(argv[1], "-v");
    Tally sum;
    double plan_ms = 0;
    for (int seed = 1; seed <= 8; seed++) {              // whole races on two tracks, 12 to 16 cars
        Dice d{(uint32_t)seed * 7919u};
        World w;
        w.make(seed & 1 ? kHalf : kLong, 8, 2, seed % 3 * 6.0f, true, d);
        Race r;
        const int laps = seed & 1 ? 3 : 2, cars = 12 + seed % 5;
        r.run(w, cars, seed & 1 ? 250.0f : 240.0f, laps, seed > 4 ? 0.05f : 0.012f, d, seed > 4 ? 0.00001f : 0.00004f, seed > 4 ? 0.0004f : 0.0016f);       // the last four: spread out, and calm for long
        if (seed % 4 == 0) r.lose(3, 4000, 700);
        Plan plan;
        r.give(plan, seed % cars);
        const auto t0 = std::chrono::steady_clock::now();
        const bool made = plan.make(&w.sf);
        plan_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        char name[64];
        snprintf(name, sizeof name, "race %d", seed);
        OK(made && plan.road.closed && plan.road.ground && fabsf(plan.road.len - w.len) < w.len * 0.03f, "%s: a lap of %.0f m found (it has %.0f)", name, plan.road.len, w.len);
        if (made) check(name, r, plan, sum, true);
        Plan again;
        r.give(again, seed % cars);
        again.make(&w.sf);
        bool same = again.shots.size() == plan.shots.size();
        for (size_t q = 0; q < plan.shots.size() && same; q++) same = again.shots[q].a == plan.shots[q].a && again.shots[q].car == plan.shots[q].car && again.shots[q].kind == plan.shots[q].kind;
        OK(same, "%s: the same answer twice", name);
    }
    printf("8 races: %d shots of %.1f s on average; passes shown %d of %d (%d missed for nothing special), both cars in our own cameras' picture %d of %d; %.0f %% of the time with a fight it shows one\n",
           sum.shots, sum.all / sum.shots, sum.seen, sum.passes, sum.idle, sum.both, sum.own, 100 * sum.fight_seen / std::max(1.0, sum.fights));
    printf("cameras:");
    for (int k = 0; k < KINDS; k++) printf(" %s %.0f %%%s", kind_name(k), 100 * sum.by[k] / sum.all, k + 1 < KINDS ? "," : "\n");
    printf("at most %.0f m/s, %.0f m/s2, %.0f degrees a second; the lowest %.2f m over the ground; %.0f ms to plan a race\n", sum.fast, sum.hard, sum.turn * 180 / kPi, sum.low, plan_ms / 8);
    OK(sum.idle * 30 <= sum.passes, "no more than one pass in thirty is missed for nothing special");
    OK(sum.both * 100 >= sum.own * 90, "both cars of a pass are in the picture");
    OK(sum.fight_seen >= sum.fights * 0.85, "where there is a fight it is shown, 85 %% of the time and more");
    OK(sum.by[TV] > 0.15 * sum.all && sum.by[TV] < 0.7 * sum.all, "the game's own cameras are a part of it, not all of it");
    int kinds = 0;
    for (int k = 0; k < KINDS; k++) kinds += sum.by[k] > 0;
    OK(kinds >= 7, "at least seven of the nine cameras are used (%d)", kinds);

    Tally other;
    {   // a road that doesn't come round, hills
        Dice d{77};
        World w;
        w.make(kPass, 9, 1, 14, false, d);
        Race r;
        r.run(w, 6, 48, 0, 0.012f, d, 0);
        Plan plan;
        r.give(plan, 0);
        OK(plan.make(&w.sf) && !plan.road.closed && plan.road.ground, "a road from one place to another");
        check("open road", r, plan, other, true, false);
    }
    {   // without the surface: only cameras that need no ground
        Dice d{5};
        World w;
        w.make(kHalf, 8, 2, 8, true, d);
        Race r;
        r.run(w, 12, 160, 2, 0.012f, d);
        Plan plan;
        r.give(plan, 2);
        OK(plan.make(nullptr) && !plan.road.ground, "without the road's surface");
        check("no surface", r, plan, other, false);
        bool none = true;
        for (const Shot& s : plan.shots) none &= s.kind != LENS && s.kind != LOW && s.kind != CRANE;
        OK(none, "... no camera that stands somewhere");
        World o;                                         // the surface of another track
        Dice d2{9};
        o.make(kLong, 8, 2, 30, true, d2);
        for (float& q : o.sf.px) q += 700;
        o.sf.index();
        Plan p2;
        r.give(p2, 2);
        OK(p2.make(&o.sf) && !p2.road.ground, "the surface of another track isn't believed");
    }
    {   // one car alone, and a grid that never starts, and next to nothing
        Dice d{3};
        World w;
        w.make(kHalf, 8, 2, 4, true, d);
        Race r;
        r.run(w, 1, 100, 1, 0.0f, d, 0);
        Plan plan;
        r.give(plan, 0);
        OK(plan.make(&w.sf), "one car alone");
        check("alone", r, plan, other, true, false);
        Race s;
        s.run(w, 12, 3.5f, 1, 0.01f, d);
        Plan p2;
        s.give(p2, 0);
        OK(!p2.make(&w.sf) && !p2.at(10), "cars that never move: the game's cameras stay");
        Race q;
        q.run(w, 12, 13, 1, 0.01f, d);
        Plan p3;
        q.give(p3, 0);
        const bool made = p3.make(&w.sf);
        OK(!made || (p3.shots[0].kind == TV && p3.at(0) == &p3.shots[0]), "thirteen seconds: it begins with the game's camera");
        Plan p4;
        OK(!p4.make(nullptr), "nothing at all");
        p4.cars.begin(3, 0);
        OK(!p4.make(nullptr), "cars without a place");
        // broken numbers
        const float bad[3] = {NAN, 1e30f, 0}, turn[4] = {0, 0, 0, 0};
        for (int f = 0; f < 600; f++) for (int i = 0; i < 3; i++) p4.cars.add(f, i, true, bad, turn);
        OK(!p4.make(&w.sf), "nonsense");
    }
    printf(s_bad ? "%d WRONG\n" : "all right\n", s_bad);
    return s_bad != 0;
}
