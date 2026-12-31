// gt5_director_plan.h -- [director] a replay shown like a race on television: which car is in the picture, from where, and when that
// changes. Only the decisions: no game in here. It is fed with where every car was (gt5_director.cpp reads that from the replay's file)
// and with the road's surface, and answers for every step of the replay which shot it is and, for a camera of our own, where that stands.
// linux/test_director.cpp feeds it whole made-up races.
//
// A replay is over before it is shown, so all of it is planned at once and the future is known:
//   the road    the way of a car that drove cleanly (every track has one, a made one too), and how far the ground goes to both sides of it
//   the story   four times a second, for every car, how much it is worth looking at: the start, fights, passes, spins, the finish
//   the cut     the best row of shots of 4 to 12 seconds through that; never in the middle of a pass, a spin or the finish
//   the angle   every camera is tried out for a shot; what stands in the ground, looks through it, comes too close or shakes is out
//
// The plane is gt5_rival_track.h's: X, Y and Z up (the game has y up: X = x, Y = -z, Z = y). A car looks along its own +Y.
#pragma once

#include <math.h>
#include <stdint.h>

#include <algorithm>
#include <vector>

#include "gt5_rival_track.h"

#ifndef DIRECTOR_SAY                                // a test may listen: camera, what the shot is about, what was wrong
#define DIRECTOR_SAY(kind, what, why) ((void)0)
#endif

namespace director {

using rival::clampf;
using rival::kPi;
using rival::Surface;
using rival::wrap_angle;

constexpr float kFrame = 0.016683349f;             // one step of the replay, seconds
constexpr int kTick = 15;                          // the story goes by quarters of a second
constexpr float kTickS = kTick * kFrame;
constexpr float kWide = 16.0f / 9.0f;
constexpr float kCeiling = 4.5f;                   // no camera of ours higher over the road: what hangs there isn't known

struct V3 { float x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float f) { return {a.x * f, a.y * f, a.z * f}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float size(V3 a) { return sqrtf(dot(a, a)); }
inline float turn_of(V3 d) { return atan2f(d.y, d.x); }                          // to the left, from +X
inline float rise_of(V3 d) { return atan2f(d.z, hypotf(d.x, d.y)); }

inline float cubic(float a, float b, float c, float d, float f)                  // through b and c
{
    return b + 0.5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)));
}

// ---- where the cars were ----------------------------------------------------------------------------------------------------
struct Axes { V3 ahead, right, up; };

struct Cars {
    struct Sample { float x, y, z; int16_t q[4]; };
    struct Mark { int car, frame, lap; };
    int n = 0, count = 0, every = 3, me = 0;       // cars, samples of each, steps from one to the next, the player's
    std::vector<Sample> s;                         // sample * n + car
    std::vector<uint8_t> ok;                       // there, and where it can be
    std::vector<Mark> laps;                        // a car's lap began

    void begin(int cars, int player, int each = 3) { n = cars; me = player; every = each; count = 0; s.clear(); ok.clear(); laps.clear(); }
    // Every step's cars, in order. The place and the turn as the game has them.
    void add(int frame, int car, bool there, const float place[3], const float turn[4])
    {
        if (frame % every || car < 0 || car >= n) return;
        const int k = frame / every;
        while (count <= k) {
            s.resize((size_t)(count + 1) * n); ok.resize((size_t)(count + 1) * n);
            for (int i = 0; i < n; i++) {
                s[(size_t)count * n + i] = count ? s[(size_t)(count - 1) * n + i] : Sample{0, 0, 0, {0, 0, 0, 32767}};
                ok[(size_t)count * n + i] = 0;
            }
            count++;
        }
        Sample& a = s[(size_t)k * n + car];
        const float x = place[0], y = -place[2], z = place[1], q[4] = {turn[0], -turn[2], turn[1], turn[3]};
        const float l = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
        if (!there || !(fabsf(x) < 50000.0f) || !(fabsf(y) < 50000.0f) || !(fabsf(z) < 9000.0f) || !(l > 0.5f && l < 2.0f)) return;
        float g = 32767.0f / sqrtf(l);
        if (k) {                                   // the same turn has two signs
            const int16_t* p = s[(size_t)(k - 1) * n + car].q;
            if (p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3] < 0) g = -g;
        }
        a = {x, y, z, {(int16_t)(q[0] * g), (int16_t)(q[1] * g), (int16_t)(q[2] * g), (int16_t)(q[3] * g)}};
        ok[(size_t)k * n + car] = 1;
    }
    int frames() const { return count > 0 ? (count - 1) * every + 1 : 0; }
    int clampk(int k) const { return k < 0 ? 0 : k >= count ? count - 1 : k; }
    const Sample& at(int k, int i) const { return s[(size_t)clampk(k) * n + i]; }
    bool good(int k, int i) const { return k >= 0 && k < count && ok[(size_t)k * n + i]; }
    V3 raw(int k, int i) const { const Sample& a = at(k, i); return {a.x, a.y, a.z}; }
    V3 place(float frame, int i) const
    {
        const float q = frame / every;
        const int k = (int)floorf(q);
        const Sample &a = at(k - 1, i), &b = at(k, i), &c = at(k + 1, i), &d = at(k + 2, i);
        const float f = q - k;
        return {cubic(a.x, b.x, c.x, d.x, f), cubic(a.y, b.y, c.y, d.y, f), cubic(a.z, b.z, c.z, d.z, f)};
    }
    Axes axes(float frame, int i) const
    {
        const float w = frame / every;
        const int k = (int)floorf(w);
        const Sample &a = at(k, i), &b = at(k + 1, i);
        const float f = w - k;
        float q[4], l = 0;
        for (int j = 0; j < 4; j++) { q[j] = a.q[j] + (b.q[j] - a.q[j]) * f; l += q[j] * q[j]; }
        l = l > 0 ? 1 / sqrtf(l) : 0;
        const float x = q[0] * l, y = q[1] * l, z = q[2] * l, r = q[3] * l;
        return {{2 * (x * y - z * r), 1 - 2 * (x * x + z * z), 2 * (y * z + x * r)},
                {1 - 2 * (y * y + z * z), 2 * (x * y + z * r), 2 * (x * z - y * r)},
                {2 * (x * z + y * r), 2 * (y * z - x * r), 1 - 2 * (x * x + y * y)}};
    }
    float speed(int k, int i) const { return size(raw(k + 1, i) - raw(k - 1, i)) / (2 * every * kFrame); }

    // A recording can lose a car: it leaves its way and is put back later. Such a stretch isn't there for us.
    void sift()
    {
        const int before = (int)(3.0f / (every * kFrame)), after = (int)(0.5f / (every * kFrame)), about = (int)(1.0f / (every * kFrame));
        std::vector<uint8_t> o(ok);
        auto out = [&](int i, int from, int to) { for (int k = std::max(from, 0); k <= to && k < count; k++) o[(size_t)k * n + i] = 0; };
        const float jump = 0.5f * (every / 3.0f) * (every / 3.0f), far = 160.0f * every * kFrame;
        for (int i = 0; i < n; i++)
            for (int k = 1; k < count; k++) {
                if (!good(k - 1, i) || !good(k, i)) continue;
                const V3 a = raw(k - 1, i), b = raw(k, i);
                if (size(b - a) > far) { out(i, k - about, k + about); continue; }
                if (!good(k + 1, i)) continue;
                const V3 c = raw(k + 1, i);
                if (size(c - b - (b - a)) > jump) out(i, k - before, k + after);
            }
        ok.swap(o);
    }
};

// ---- the road ---------------------------------------------------------------------------------------------------------------
// gt5_rival_track.h's track, made from a car's own way: x y z the line, lo hi where the tarmac ends, wlo whi where the ground does.
struct Road : rival::Track {
    bool ground = false;                           // the surface is known
    const Surface* sf = nullptr;
    std::vector<uint8_t> open;                     // squares of the ground one can walk to from the road
    int ox = 0, oy = 0;
    float o0x = 0, o0y = 0;
    static constexpr float kSquare = 2.0f;

    bool make(const Cars& c, const Surface* surface)
    {
        sf = surface;
        // The car that came farthest on what is the road: ground, if that is known, and where another car was as well. (One the recording has
        // lost comes much farther than all the others.) Its longest way without a gap, every 3 m.
        struct Seen { std::vector<uint32_t> cell; std::vector<uint32_t> by; uint32_t mask = 0; } seen;
        size_t room = 1024;
        while (room < (size_t)c.count * c.n / 4 + 1024) room *= 2;
        seen.cell.assign(room, 0xFFFFFFFFu); seen.by.assign(room, 0); seen.mask = (uint32_t)room - 1;
        auto slot = [&](float px, float py) -> uint32_t {
            const uint32_t key = ((uint32_t)(int)floorf(px / 20) & 0xFFFF) << 16 | ((uint32_t)(int)floorf(py / 20) & 0xFFFF);
            uint32_t q = (key * 2654435761u >> 7) & seen.mask;
            for (uint32_t i = 0; i < 64; i++, q = (q + 1) & seen.mask) if (seen.cell[q] == key || seen.cell[q] == 0xFFFFFFFFu) { seen.cell[q] = key; return q; }
            return q;
        };
        for (int k = 0; k < c.count; k += 3) for (int i = 0; i < c.n; i++) if (c.good(k, i)) { const V3 p = c.raw(k, i); seen.by[slot(p.x, p.y)] |= 1u << (i & 31); }
        int who = -1, k0 = 0, k1 = 0;
        float most = 0;
        for (int i = 0; i < c.n; i++) {
            float l = 0;
            int from_ = 1;
            bool on = true;
            for (int k = 1; k <= c.count; k++) {
                bool good = k < c.count && c.good(k, i) && c.good(k - 1, i);
                if (good && k % 3 == 0) {
                    const V3 p = c.raw(k, i);
                    float h;
                    on = surface && surface->at(p.x, p.y, p.z, &h) >= 0;
                    if (!on && c.n > 1) { const uint32_t by = seen.by[slot(p.x, p.y)] & ~(1u << (i & 31)); on = !surface && by; }
                    else if (!surface) on = true;
                }
                if (good && on) { l += size(c.raw(k, i) - c.raw(k - 1, i)); continue; }
                if (i == c.me) l *= 1.02f;
                if (l > most) { most = l; who = i; k0 = from_; k1 = k; }
                l = 0; from_ = k + 1;
            }
        }
        if (who < 0 || most < 150.0f) return false;
        std::vector<V3> p;
        std::vector<int> when;
        float left = 0;
        for (int k = k0; k < k1; k++) {
            const V3 a = c.raw(k - 1, who), b = c.raw(k, who);
            const float l = size(b - a);
            if (p.empty()) { p.push_back(a); when.push_back(k); }
            while (left + l >= 3.0f && l > 0) {    // from the last place on
                const V3 q = p.back(), d = b - q;
                const float m = size(d);
                if (m < 3.0f) break;
                p.push_back(q + d * (3.0f / m)); when.push_back(k);
            }
            left = size(b - p.back());
        }
        const int m = (int)p.size();
        if (m < 60) return false;
        // Does it come round again? The shortest way after which it runs along itself.
        auto near_by = [&](int a, int b) {
            const V3 d = p[a] - p[b], u = p[std::min(a + 1, m - 1)] - p[a], v = p[std::min(b + 1, m - 1)] - p[b];
            return fabsf(d.z) < 6.0f && hypotf(d.x, d.y) < 25.0f && u.x * v.x + u.y * v.y > 0;
        };
        const int skip = std::min(30, m / 8);
        int lap = 0;
        for (int l = 100; !lap && skip + l + 34 < m; l++) {
            if (!near_by(skip, skip + l)) continue;
            bool all = true;
            for (int q = 0; q < 34 && all; q += 3) all = near_by(skip + q, skip + l + q);
            if (!all) continue;
            float best = 1e9f;                     // the closest of the places beside it
            for (int e = l; e < l + 20 && skip + e < m; e++) {
                const float d = size(p[skip + e] - p[skip]);
                if (d < best) { best = d; lap = e; }
            }
        }
        int from = 0;
        closed = lap > 0;
        if (closed) {                              // the fastest time round
            int best = 1 << 30;
            for (int a = skip; a + lap < m; a += 5) if (when[a + lap] - when[a] < best) { best = when[a + lap] - when[a]; from = a; }
            // the nearest place to its own start, then the last 90 m are led to it
            int e = lap;
            for (int q = lap - 12; q <= lap + 12; q++) if (q > 60 && from + q < m && size(p[from + q] - p[from]) < size(p[from + e < m ? from + e : m - 1] - p[from])) e = q;
            lap = e;
            std::vector<V3> r(p.begin() + from, p.begin() + from + lap);
            const V3 off = p[from] - p[from + lap];
            for (int q = 0; q < 30; q++) r[lap - 1 - q] = r[lap - 1 - q] + off * ((30 - q) / 31.0f);
            p.swap(r);
        } else {                                   // some more road at both ends, straight on
            const V3 a = (p[0] - p[4]) * 0.25f, b = (p[m - 1] - p[m - 5]) * 0.25f;
            std::vector<V3> r;
            for (int q = 60; q > 0; q--) r.push_back(p[0] + V3{a.x, a.y, 0} * (float)q);
            r.insert(r.end(), p.begin(), p.end());
            for (int q = 1; q <= 60; q++) r.push_back(p[m - 1] + V3{b.x, b.y, 0} * (float)q);
            p.swap(r);
        }
        n = (int)p.size();
        for (auto* v : {&x, &y, &z, &tx, &ty, &k, &lo, &hi, &klo, &khi, &wlo, &whi, &up, &line, &lk}) v->assign(n, 0.0f);
        for (int round = 0; round < 6; round++) {
            std::vector<V3> q(p);
            for (int i = 0; i < n; i++) if (closed || (i && i + 1 < n)) p[i] = (q[wrap(i - 1)] + q[i] * 2 + q[wrap(i + 1)]) * 0.25f;
        }
        for (int i = 0; i < n; i++) { x[i] = p[i].x; y[i] = p[i].y; z[i] = p[i].z; }
        len = n * 3.0f; ds = 3.0f;
        if (closed && !rebase()) return false;     // evens out the steps (the heights hardly move)
        if (!closed) directions();
        sides();
        return true;
    }

    void sides()
    {
        const float step = 0.5f;
        const int reach = 56;                      // 28 m
        ground = sf != nullptr;
        lo.assign(n, -5.0f); hi.assign(n, 5.0f); wlo.assign(n, -5.0f); whi.assign(n, 5.0f);
        if (!sf) return;
        o0x = sf->x0; o0y = sf->y0;
        ox = (int)(sf->nx * sf->cell / kSquare) + 2; oy = (int)(sf->ny * sf->cell / kSquare) + 2;
        if ((double)ox * oy > 1.0e9) { ground = false; return; }
        open.assign(((size_t)ox * oy + 7) / 8, 0);
        int on[256] = {}, have = 0;
        std::vector<int> mid(n, -1);
        int real = 0;
        for (int i = 0; i < n; i++) {
            float h = 0;
            mid[i] = sf->at(x[i], y[i], z[i], &h);
            if (!closed && (i < 60 || i >= n - 60)) continue;                      // the pieces put on
            real++;
            if (mid[i] >= 0) { on[mid[i]]++; have++; z[i] = h; }
        }
        if (have * 10 < real * 8) { ground = false; open.clear(); return; }           // not this track's surface
        for (int half = 0; half < 2 * n; half++) {                                 // the squares need the places between, too
            const int i = half / 2, e = wrap(i + 1);
            const float f = (half & 1) * 0.5f;
            if (!closed && e < i) continue;
            const float bx = x[i] + (x[e] - x[i]) * f, by = y[i] + (y[e] - y[i]) * f, cx = tx[i] + (tx[e] - tx[i]) * f, cy = ty[i] + (ty[e] - ty[i]) * f;
            for (int side = -1; side <= 1; side += 2) {
                float q = z[i] + (z[e] - z[i]) * f;
                bool tar = true;
                float edge = 0, end = 0;
                for (int j = 0; j <= reach; j++) {
                    const float nn = side * j * step, px = bx - cy * nn, py = by + cx * nn;
                    float g = q;
                    const int kk = sf->at(px, py, q, &g);
                    if (kk < 0 || (j && fabsf(g - q) > 0.4f)) break;
                    q = g; end = nn;
                    if (tar && (kk >= (int)rival::OUTSIDE || on[kk] * 25 < have)) tar = false;
                    if (tar) edge = nn;
                    mark(px, py);
                }
                if (half & 1) continue;
                (side < 0 ? lo : hi)[i] = edge; (side < 0 ? wlo : whi)[i] = end;
            }
        }
    }
    void mark(float px, float py)
    {
        const int gx = (int)((px - o0x) / kSquare), gy = (int)((py - o0y) / kSquare);
        if (gx < 0 || gy < 0 || gx >= ox || gy >= oy) return;
        const size_t q = (size_t)gy * ox + gx;
        open[q >> 3] |= (uint8_t)(1u << (q & 7));
    }
    bool is_open(float px, float py) const
    {
        const float fx = (px - o0x) / kSquare, fy = (py - o0y) / kSquare;
        if (!(fx >= 0 && fy >= 0 && fx < ox && fy < oy)) return false;
        const size_t q = (size_t)(int)fy * ox + (int)fx;
        return open[q >> 3] >> (q & 7) & 1;
    }
    // The ground under a place; false: none that hangs together with the road.
    bool under(float px, float py, float pz, float* h) const { return ground && is_open(px, py) && sf->at(px, py, pz, h, 8.0f) >= 0; }
    // Nothing of the ground, and no end of it, between two places.
    bool sees(V3 a, V3 b) const
    {
        if (!ground) return true;
        const V3 d = b - a;
        const float l = hypotf(d.x, d.y);
        const int m = (int)(l / (l < 60.0f ? 1.5f : 2.5f)) + 1;
        for (int i = 1; i < m; i++) {
            const V3 q = a + d * ((float)i / m);
            float h = 0;
            if (!under(q.x, q.y, q.z, &h) || h > q.z - 0.12f) return false;
        }
        return true;
    }
    float bend(float s) const { return at(k, s); }
};

// ---- the story --------------------------------------------------------------------------------------------------------------
enum What { QUIET, START, FIGHT, PASS, SPIN, FINISH, WHATS };
inline const char* what_name(int w)
{
    static const char* const t[WHATS] = {"quiet", "start", "fight", "pass", "spin", "finish"};
    return w >= 0 && w < WHATS ? t[w] : "";
}
struct Event { int what, car, with; int from, at, to; };       // ticks; a cut between `from` and `to` would spoil it

struct Story {
    int n = 0, T = 0;                              // cars, ticks
    std::vector<float> s, off, v, worth, best;          // tick * n + car: how far round (laps added), beside the line, speed, how much it is worth
    std::vector<uint8_t> ok, what;
    std::vector<int8_t> with;                      // the car it has to do with, -1
    std::vector<uint8_t> hold;                     // no cut to or from it here
    std::vector<Event> events;
    size_t at(int t, int i) const { return (size_t)t * n + i; }

    void tell(const Cars& c, const Road& r)
    {
        n = c.n; T = c.frames() / kTick + 1;
        const size_t all = (size_t)T * n;
        s.assign(all, 0); off.assign(all, 0); v.assign(all, 0); worth.assign(all, 0); best.assign(all, 0);
        ok.assign(all, 0); what.assign(all, QUIET); with.assign(all, -1); hold.assign(all, 0);
        events.clear();
        start = won = -1;
        progress(c, r);
        passes();
        spins(c, r);
        ends(c);
        value(c, r);
    }

    void progress(const Cars& c, const Road& r)
    {
        std::vector<int> hint(n, -1);
        std::vector<float> last(n, 0), sum(n, 0);
        std::vector<uint8_t> has(n, 0);
        float s0 = 0;
        bool first = true;
        for (int t = 0; t < T; t++)
            for (int i = 0; i < n; i++) {
                const int k = std::min(t * kTick / c.every, c.count - 1);
                const V3 p = c.raw(k, i);
                float ss = 0, nn = 0;
                const bool g = c.good(k, i) && r.locate(p.x, p.y, &hint[i], &ss, &nn, 45.0f);
                if (!g) { hint[i] = -1; s[at(t, i)] = sum[i]; continue; }
                if (!has[i]) {
                    if (first) { s0 = ss; first = false; }
                    sum[i] = r.closed ? s0 + r.ahead(s0, ss) : ss;
                    has[i] = 1;
                } else sum[i] += r.closed ? r.ahead(last[i], ss) : ss - last[i];
                last[i] = ss;
                s[at(t, i)] = sum[i]; off[at(t, i)] = nn; v[at(t, i)] = c.speed(k, i); ok[at(t, i)] = 1;
            }
        // Off the ground altogether, beside it, over it or under it: the recording has lost it, a second before that, too.
        for (int i = 0; i < n; i++)
            for (int t = 0; t < T; t++) {
                if (!ok[at(t, i)]) continue;
                const V3 p = c.raw(std::min(t * kTick / c.every, c.count - 1), i);
                const float mid = r.at(r.z, r.wrap_s(s[at(t, i)]));
                float h = mid;
                bool lost = fabsf(p.z - mid) > 7.0f;
                if (r.ground) {
                    if (r.under(p.x, p.y, p.z, &h)) lost = p.z - h > 1.6f || p.z - h < -1.0f;
                    else lost |= fabsf(off[at(t, i)]) > 6.0f;
                }
                if (lost) for (int q = std::max(0, t - 4); q <= std::min(T - 1, t + 2); q++) ok[at(q, i)] = 0;
            }
    }
    bool runs(int t, int i, float least = 5.0f) const { return t >= 0 && t < T && ok[at(t, i)] && v[at(t, i)] > least; }

    // One car behind another for a second and a half, then ahead of it for as long, both of them racing. What changes to and fro in between
    // is one pass, and counts from when it stayed.
    void passes()
    {
        const int hold_t = 6;
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) {
                int was = 0, was_to = 0;           // the last order that lasted, and until when
                for (int t = 0; t < T;) {
                    auto order = [&](int q) {
                        if (!runs(q, i) || !runs(q, j)) return 0;
                        const float d = s[at(q, i)] - s[at(q, j)];
                        return fabsf(d) > 120.0f ? 0 : d >= 0 ? 1 : -1;
                    };
                    const int now = order(t);
                    int e = t + 1;
                    while (e < T && order(e) == now) e++;
                    if (!now) { if (e - t > 8) was = 0; t = e; continue; }
                    if (e - t < hold_t && e < T) { t = e; continue; }
                    if (was && was != now && t - was_to < 40) {
                        const int a = now > 0 ? i : j, b = now > 0 ? j : i;                  // a went past b
                        int clear = t;
                        while (clear < e - 1 && clear < t + 16 && fabsf(s[at(clear, a)] - s[at(clear, b)]) < 4.0f) clear++;
                        if (v[at(t, b)] > 0.35f * v[at(t, a)] && v[at(t, a)] > 8.0f) events.push_back({PASS, a, b, t - 8, t, std::max(clear, t + 5)});
                    }
                    was = now; was_to = e; t = e;
                }
            }
    }

    void spins(const Cars& c, const Road& r)
    {
        (void)r;
        for (int i = 0; i < n; i++) {
            int free_from = 0, run = 0;
            for (int k = 1; k + 1 < c.count; k++) {
                if (!c.good(k, i) || !c.good(k + 1, i) || !c.good(k - 1, i)) { run = 0; continue; }
                const V3 d = c.raw(k + 1, i) - c.raw(k - 1, i);
                const float sp = size(d) / (2 * c.every * kFrame);
                const bool across = sp > 6.0f && dot(c.axes((float)k * c.every, i).ahead, d) < 0.62f * size(d);     // more than 52 degrees
                run = across ? run + 1 : 0;
                const int t = k * c.every / kTick;
                if (run * c.every < 15 || t < free_from) continue;
                events.push_back({SPIN, i, -1, t - 3, t, t + 10});
                free_from = t + 24;
            }
        }
    }

    // The start: when the cars begin to move. The finish: the last lap that begins for a car after the winner's race is over, so the laps
    // counted last; a recording that goes on for long after them was no finish.
    int start = -1, won = -1;
    void ends(const Cars& c)
    {
        for (int t = 0; t < T && start < 0; t++) {
            int go = 0, all = 0;
            for (int i = 0; i < n; i++) if (ok[at(t, i)]) { all++; go += v[at(t, i)] > 2.0f; }
            if (all && go * 2 > all) start = t;
        }
        int most = 0;
        for (const Cars::Mark& m : c.laps) most = std::max(most, m.lap);
        std::vector<Cars::Mark> line;
        if (most > 1) for (const Cars::Mark& m : c.laps) if (m.lap == most && m.car >= 0 && m.car < n && m.frame / kTick < T && ok[at(m.frame / kTick, m.car)]) line.push_back(m);
        std::sort(line.begin(), line.end(), [](const Cars::Mark& a, const Cars::Mark& b) { return a.frame != b.frame ? a.frame < b.frame : a.car < b.car; });
        if (line.empty() || (T - line[0].frame / kTick) > 60 * 8) return;           // two minutes and more: it went on
        won = line[0].car;
        for (size_t q = 0; q < line.size(); q++) {
            const int t = line[q].frame / kTick;
            const bool close = q + 1 < line.size() && line[q + 1].frame - line[q].frame < 90;
            events.push_back({FINISH, line[q].car, close ? line[q + 1].car : -1, t - 12, t, t + 6});
        }
    }

    void add(int t, int i, float w, int what_, int with_ = -1)
    {
        if (t < 0 || t >= T || !ok[at(t, i)]) return;
        const size_t q = at(t, i);
        if (what_ > what[q]) { what[q] = (uint8_t)what_; if (with_ >= 0) with[q] = (int8_t)with_; }
        else if (with[q] < 0 && with_ >= 0) with[q] = (int8_t)with_;
        if (what_ == QUIET) { worth[q] += w; return; }
        if (w > best[q]) { worth[q] += w - best[q]; best[q] = w; }                  // several things at once don't add up
    }

    void value(const Cars& c, const Road& r)
    {
        std::vector<int> row;
        for (int t = 0; t < T; t++) {
            row.clear();
            for (int i = 0; i < n; i++) if (ok[at(t, i)]) row.push_back(i);
            std::sort(row.begin(), row.end(), [&](int a, int b) { return s[at(t, a)] != s[at(t, b)] ? s[at(t, a)] > s[at(t, b)] : a < b; });
            const bool begun = start >= 0 && t >= start - 8;
            for (size_t p = 0; p < row.size(); p++) {
                const int i = row[p];
                const bool runs_ = v[at(t, i)] > 4.0f;
                float w = runs_ || !begun ? 1.0f : 0.15f;
                if (i == c.me) w += runs_ || !begun ? 0.7f : 0.0f;
                if (runs_) w += p == 0 ? 0.5f : p < 3 ? 0.25f : 0.0f;
                add(t, i, w, QUIET);
                if (r.ground && runs_ && v[at(t, i)] > 8.0f) {                       // beside the road
                    const float ss = r.wrap_s(s[at(t, i)]), o = off[at(t, i)];
                    if (o < r.at(r.lo, ss) - 1.6f || o > r.at(r.hi, ss) + 1.6f) worth[at(t, i)] += 1.5f;
                }
                if (p + 1 >= row.size() || !begun) continue;
                const int j = row[p + 1];                                            // the next one behind
                const float d = s[at(t, i)] - s[at(t, j)], g = d / std::max(12.0f, v[at(t, j)]);
                if (!runs_ || v[at(t, j)] < 4.0f || g > 1.1f || d > 60.0f) continue;
                float f = (1.1f - g) / 1.1f * 2.6f;
                if (d < 5.0f) f += 0.6f;                                             // side by side
                f *= p < 3 ? 1.25f : 1.0f;
                if (i == c.me || j == c.me) f *= 1.2f;
                add(t, i, f, FIGHT, j); add(t, j, f * 1.05f, FIGHT, i);              // the pursuer a little more
            }
            if (start >= 0 && t >= start - 6 && t < start + 30 && !row.empty()) {
                const float w = 3.0f * (1.0f - std::max(0, t - start) / 36.0f);
                add(t, row[0], w * 0.8f, START, row.size() > 1 ? row[1] : -1);
                if (ok[at(t, c.me)]) {                                               // the player's own start, with whoever is ahead
                    const size_t p = std::find(row.begin(), row.end(), c.me) - row.begin();
                    if (p < row.size() && row[p] != row[0]) add(t, c.me, w, START, row[p - 1]);
                }
            }
        }
        for (const Event& e : events) {
            if (e.what == PASS) {
                const float most = 9.0f * (e.car == c.me || e.with == c.me ? 1.2f : 1.0f);
                for (int t = e.at - 16; t <= e.at + 10; t++) {
                    const float f = t < e.at ? 1.0f - (e.at - t) / 24.0f : 1.0f - (t - e.at) / 16.0f;
                    add(t, e.car, most * f, PASS, e.with); add(t, e.with, most * f * 0.9f, PASS, e.car);
                }
            } else if (e.what == SPIN) {
                for (int t = e.at - 5; t <= e.at + 14; t++) add(t, e.car, 9.0f, SPIN);
            } else if (e.what == FINISH) {
                for (int t = e.at - 18; t <= e.at + 10; t++) add(t, e.car, e.car == won ? 30.0f : e.car == c.me ? 6.0f : 1.5f, FINISH, e.with);
            }
            if (e.what == FINISH && e.car != won && e.car != c.me) continue;          // only the winner's and the player's are held
            for (int t = std::max(0, e.from + 1); t <= e.to && t < T; t++) {
                const uint8_t h = t > e.at - 7 && t <= e.at + 4 ? 2 : 1;             // the moment itself, and what leads to it
                hold[at(t, e.car)] = std::max(hold[at(t, e.car)], h);
                if (e.with >= 0) hold[at(t, e.with)] = std::max(hold[at(t, e.with)], h);
            }
        }
    }
};

// ---- the shots --------------------------------------------------------------------------------------------------------------
enum Kind { TV, BEHIND, AHEAD, BESIDE, TAIL, WHEEL, LENS, LOW, CRANE, KINDS };
inline const char* kind_name(int k)
{
    static const char* const t[KINDS] = {"the game's own", "behind", "ahead", "beside", "from the tail", "wheel", "long lens", "low", "crane"};
    return k >= 0 && k < KINDS ? t[k] : "";
}
struct View { V3 p; float yaw = 0, pitch = 0, roll = 0, fov = 40; };       // fov: degrees, top to bottom
struct Shot {
    int a = 0, b = 0;                              // steps: from a up to before b
    int car = 0, with = -1, kind = TV, what = QUIET;
    float score = 0;
    std::vector<View> way;                         // every `every` steps from the one before a on
};

// Where a point lies in the picture: -1 .. 1 across and up, and how far ahead of the camera.
inline bool project(const View& w, V3 q, float* px, float* py, float* depth)
{
    const V3 d = q - w.p;
    const float cy = cosf(w.yaw), sy = sinf(w.yaw), cp = cosf(w.pitch), sp = sinf(w.pitch);
    const float f = (d.x * cy + d.y * sy) * cp + d.z * sp, r = d.x * sy - d.y * cy, u = -(d.x * cy + d.y * sy) * sp + d.z * cp;
    const float cr = cosf(w.roll), sr = sinf(w.roll), x = r * cr + u * sr, y = u * cr - r * sr;        // rolled to the right
    *depth = f;
    if (f < 0.2f) { *px = *py = 9; return false; }
    const float t = tanf(w.fov * kPi / 360);
    *px = x / (f * t * kWide); *py = y / (f * t);
    return fabsf(*px) <= 1 && fabsf(*py) <= 1;
}

struct Limits {                                    // what a camera of ours may do
    float speed = 100, push = 38;                  // m/s, m/s2 for one that flies
    float turn = 1.75f;                            // rad/s for one that turns after the cars
    float zoom = 1.7f;                             // how fast the field of view may change, as a share a second
    float clear = 0.35f;                           // metres over the ground
    float body = 2.3f;                             // metres from the middle of a car
};

class Plan {
public:
    Cars cars;
    Road road;
    Story story;
    std::vector<Shot> shots;
    Limits lim;
    std::vector<uint8_t> use = std::vector<uint8_t>(KINDS, 1);     // which cameras there are
    float least_s = 4.0f, most_s = 12.0f;          // seconds of one shot

    // After cars.add() for the whole recording. surface: may be missing. false: nothing to plan with; the game's cameras stay.
    bool make(const Surface* surface)
    {
        shots.clear();
        if (cars.n < 1 || cars.count < 2) return false;
        cars.sift();
        if (!surface || !road.make(cars, surface) || !road.ground) {               // none, or not this track's
            road = Road();
            if (!road.make(cars, nullptr)) return false;
        }
        story.tell(cars, road);
        cut();
        angles();
        return !shots.empty();
    }

    const Shot* at(float frame) const
    {
        if (shots.empty()) return nullptr;
        size_t lo = 0, hi = shots.size();
        while (hi - lo > 1) { const size_t m = (lo + hi) / 2; if ((float)shots[m].a <= frame) lo = m; else hi = m; }
        return &shots[lo];
    }
    bool view(const Shot& s, float frame, View* out) const
    {
        if (s.kind == TV || s.way.size() < 4) return false;
        const float q = clampf((frame - s.a) / cars.every + 1, 1, (float)s.way.size() - 2.001f);
        const int k = (int)q;
        const float f = q - k;
        const View &a = s.way[k - 1], &b = s.way[k], &c = s.way[k + 1], &d = s.way[k + 2 < (int)s.way.size() ? k + 2 : k + 1];
        out->p = {cubic(a.p.x, b.p.x, c.p.x, d.p.x, f), cubic(a.p.y, b.p.y, c.p.y, d.p.y, f), cubic(a.p.z, b.p.z, c.p.z, d.p.z, f)};
        out->yaw = cubic(a.yaw, b.yaw, c.yaw, d.yaw, f); out->pitch = cubic(a.pitch, b.pitch, c.pitch, d.pitch, f);
        out->roll = cubic(a.roll, b.roll, c.roll, d.roll, f); out->fov = cubic(a.fov, b.fov, c.fov, d.fov, f);
        return true;
    }

private:
    // ---- the cut: best[t][c] is the best row of shots that ends at tick t with car c
    void cut()
    {
        const Story& y = story;
        const int T = y.T, n = y.n, least = (int)ceilf(least_s / kTickS), most = (int)(most_s / kTickS), longest = most + 28;
        if (T < 2) return;
        std::vector<float> bonus((size_t)T * n, 0.0f);
        for (int round = 0; round < 2; round++) {
            struct Node { float v; int from; int8_t prev; };
            std::vector<Node> best((size_t)(T + 1) * n, Node{-1e18f, -1, -1});
            std::vector<double> sum((size_t)(T + 1) * n, 0.0);
            for (int t = 0; t < T; t++)
                for (int i = 0; i < n; i++) sum[(size_t)(t + 1) * n + i] = sum[(size_t)t * n + i] + (y.ok[y.at(t, i)] ? y.worth[y.at(t, i)] + bonus[y.at(t, i)] : -4.0f);
            std::vector<float> come((size_t)T * n, -1e18f);
            std::vector<int8_t> who((size_t)T * n, -1);
            for (int b = 1; b <= T; b++) {
                const int a = b - 1;               // rows that end at a are done: what a shot beginning there comes from
                for (int i = 0; i < n; i++) {
                    if (a == 0) { come[y.at(0, i)] = 0; continue; }
                    for (int p = 0; p < n; p++) {
                        const Node& q = best[(size_t)a * n + p];
                        if (q.from < 0) continue;
                        float w = q.v;
                        if (p != i) {
                            w -= 1.0f;
                            if (y.with[y.at(a, i)] == p || y.with[y.at(a, p)] == i) w -= 12.0f;                // to and fro between two in a fight
                            if (q.prev == i && a - q.from < 32) w -= 45.0f;                                     // back again after a glance
                        } else w -= 2.0f;
                        const int h = std::max(y.hold[y.at(a, i)], y.hold[y.at(a, p)]);
                        w -= h > 1 ? 600.0f : h ? 90.0f : 0.0f;
                        if (w > come[y.at(a, i)]) { come[y.at(a, i)] = w; who[y.at(a, i)] = (int8_t)p; }
                    }
                }
                for (int i = 0; a && i < n; i++) come[y.at(a, i)] += chance((uint32_t)a * 31 + 7) * 4.0f;              // not every shot as long as the other
                const bool end = b == T;
                for (int i = 0; i < n; i++)
                    for (int l = end && T < least ? T : least; l <= longest && l <= b; l++) {
                        const int f = b - l;
                        if (come[y.at(f, i)] < -1e17f) continue;
                        float w = come[y.at(f, i)] + (float)(sum[(size_t)b * n + i] - sum[(size_t)f * n + i]) - 7.0f;
                        const float dull = (float)(sum[(size_t)b * n + i] - sum[(size_t)f * n + i]) / l;      // a long look needs a reason
                        if (l > 26) w -= (l - 26) * std::max(0.0f, 0.9f - 0.15f * dull);
                        if (l < 20) w -= (20 - l) * 0.35f;
                        if (l > most) w -= 3.0f + (l - most) * 3.0f;
                        Node& q = best[(size_t)b * n + i];
                        if (w > q.v) q = {w, f, who[y.at(f, i)]};
                    }
            }
            int c = 0;
            for (int i = 1; i < n; i++) if (best[(size_t)T * n + i].v > best[(size_t)T * n + c].v) c = i;
            shots.clear();
            for (int t = T; t > 0 && best[(size_t)t * n + c].from >= 0;) {
                const Node& q = best[(size_t)t * n + c];
                Shot s;
                s.a = q.from * kTick; s.b = t * kTick; s.car = c;
                shots.push_back(s);
                t = q.from; c = q.prev >= 0 ? q.prev : c;
                if (t > 0 && q.prev < 0) break;
            }
            std::reverse(shots.begin(), shots.end());
            if (shots.empty()) return;
            shots.back().b = std::max(shots.back().b, cars.frames() + kTick);
            if (round) break;
            // Who wasn't seen for long is worth a look: nothing at first, one more after a minute and a half.
            std::vector<int> seen(n, 0);
            size_t q = 0;
            for (int t = 0; t < T; t++) {
                while (q + 1 < shots.size() && shots[q + 1].a <= t * kTick) q++;
                seen[shots[q].car] = t;
                for (int i = 0; i < n; i++) if (y.v[y.at(t, i)] > 5.0f) bonus[y.at(t, i)] = std::min(1.0f, (t - seen[i]) * kTickS / 90.0f);
            }
        }
        for (Shot& s : shots) {                    // what it is about, and with whom
            const int a = s.a / kTick, b = std::min(s.b / kTick, T);
            std::vector<float> w(n, 0.0f);
            float by[WHATS] = {};
            for (int t = a; t < b; t++) {
                const size_t q = y.at(t, s.car);
                by[y.what[q]] += 1;
                if (y.with[q] >= 0) w[y.with[q]] += y.worth[q];
            }
            const float half = (b - a) * 0.4f;
            s.what = by[SPIN] > 5 ? SPIN : by[FINISH] > 5 ? FINISH : by[PASS] > 5 ? PASS : by[START] > half ? START : by[FIGHT] + by[PASS] + by[START] > half ? FIGHT : QUIET;
            int j = -1;
            for (int i = 0; i < n; i++) if (w[i] > 0 && (j < 0 || w[i] > w[j])) j = i;
            s.with = s.what == QUIET ? -1 : j;
        }
        // The same two again: it stays about the one it was about.
        for (size_t q = 1; q < shots.size(); q++) {
            Shot& s = shots[q];
            const Shot& p = shots[q - 1];
            if (s.with < 0 || s.with != p.car || p.with != s.car || s.what == SPIN || s.what == FINISH) continue;
            bool there = true;
            for (int t = s.a / kTick; t < std::min(s.b / kTick, T) && there; t++) there = y.ok[y.at(t, s.with)] != 0;
            if (there) std::swap(s.car, s.with);
        }
    }

    // ---- the cameras
    // One car's (or two cars') way through a shot, every sample, some before and after it.
    struct Leg {
        int k0 = 0, m = 0, in = 0, out = 0;        // the first sample, how many, and those of the shot itself: in .. out
        std::vector<V3> p[2];
        std::vector<float> s[2], n[2];
        bool two = false;
    };
    static constexpr int kMargin = 26;

    static void soft(std::vector<float>& v, float sigma)
    {
        const int r = (int)(sigma * 3) + 1, m = (int)v.size();
        std::vector<float> w(r + 1), o(v);
        for (int i = 0; i <= r; i++) w[i] = expf(-0.5f * i * i / (sigma * sigma));
        for (int i = 0; i < m; i++) {
            float a = 0, b = 0;
            for (int d = -r; d <= r; d++) {
                const int q = i + d;
                // past the ends it goes on as it went
                const float x = q < 0 ? o[0] + (o[0] - o[std::min(m - 1, 1)]) * -q : q >= m ? o[m - 1] + (o[m - 1] - o[std::max(0, m - 2)]) * (q - m + 1) : o[q];
                a += x * w[d < 0 ? -d : d]; b += w[d < 0 ? -d : d];
            }
            v[i] = a / b;
        }
    }
    float sg(float seconds) const { return seconds / (cars.every * kFrame); }     // in samples

    bool leg(const Shot& sh, Leg* l) const
    {
        l->in = kMargin; l->k0 = sh.a / cars.every - kMargin;
        const int kb = std::min(sh.b / cars.every, cars.count - 1);
        l->m = kb - l->k0 + 1 + kMargin; l->out = l->m - 1 - kMargin;
        l->two = sh.with >= 0;
        for (int w = 0; w < (l->two ? 2 : 1); w++) {
            const int c = w ? sh.with : sh.car;
            l->p[w].resize(l->m); l->s[w].resize(l->m); l->n[w].resize(l->m);
            int hint = -1;
            float last = 0, sum = 0;
            bool lost = false;
            for (int i = 0; i < l->m; i++) {
                const int k = l->k0 + i;
                V3 p = cars.raw(k, c);
                if (k >= cars.count) p = p + (cars.raw(cars.count - 1, c) - cars.raw(cars.count - 2, c)) * (float)(k - cars.count + 1);
                if (k < 0) p = p + (cars.raw(0, c) - cars.raw(1, c)) * (float)-k;
                float s = 0, n = 0;
                if (!road.locate(p.x, p.y, &hint, &s, &n, 60.0f)) { if (i >= l->in && i <= l->out) lost = true; s = last; n = i ? l->n[w][i - 1] : 0; }
                else if (i >= l->in && i <= l->out && (!cars.good(k, c) || !story.ok[story.at(std::min(std::max(k, 0) * cars.every / kTick, story.T - 1), c)])) lost = true;
                sum = i ? sum + (road.closed ? road.ahead(last, s) : s - last) : s;
                last = s;
                l->p[w][i] = p; l->s[w][i] = sum; l->n[w][i] = n;
            }
            if (lost) { if (w == 0) return false; l->two = false; }
        }
        if (l->two) {                              // the same lap for both
            const int mid = (l->in + l->out) / 2;
            float d = l->s[1][mid] - l->s[0][mid];
            float shift = 0;
            if (road.closed) shift = roundf(d / road.len) * road.len;
            for (float& v : l->s[1]) v -= shift;
            int close = 0;
            for (int i = l->in; i <= l->out; i++) close += fabsf(l->s[1][i] - l->s[0][i]) < 70.0f;
            if (close * 2 < l->out - l->in) l->two = false;
        }
        return true;
    }

    float height(float s, float n, float pz, bool* have) const
    {
        float x, y, h = 0;
        road.place(s, n, &x, &y);
        const float z = road.at(road.z, s);
        if (road.under(x, y, z, &h)) { *have = true; return h; }
        *have = false;
        (void)pz;
        return z;
    }

    struct Try { int kind; float a, b, c; int side; };

    // Turned to look from p at the points q, evenly; and as much of it in the picture as `need` says (half angles, up and across).
    void look(const Leg& l, std::vector<V3>& p, std::vector<V3>& q, float ease, std::vector<View>* out) const
    {
        std::vector<float> yaw(l.m), pitch(l.m);
        for (int i = 0; i < l.m; i++) {
            const V3 d = q[i] - p[i];
            yaw[i] = turn_of(d); pitch[i] = rise_of(d);
            if (i) yaw[i] = yaw[i - 1] + wrap_angle(yaw[i] - yaw[i - 1]);
        }
        soft(yaw, sg(ease)); soft(pitch, sg(ease));
        out->resize(l.m);
        for (int i = 0; i < l.m; i++) (*out)[i] = {p[i], yaw[i], pitch[i], 0, 40};
    }
    static float across(const View& w, V3 q)       // how much of the half picture's height q needs, as a tangent
    {
        View v = w;
        v.fov = 90;
        float px, py, d;
        project(v, q, &px, &py, &d);
        return d < 0.5f ? 2.0f : std::max(fabsf(px), fabsf(py) * 1.1f);
    }
    void zoom(const Leg& l, std::vector<View>& w, float least, float most, float room, float with_far) const
    {
        std::vector<float> f(l.m);
        for (int i = 0; i < l.m; i++) {
            float t = 0.02f;
            for (int c = 0; c < (l.two ? 2 : 1); c++) {
                if (c && size(l.p[1][i] - l.p[0][i]) > with_far) continue;
                const float half = 2.6f / std::max(2.0f, size(l.p[c][i] - w[i].p)) / kWide;     // the car itself
                t = std::max(t, across(w[i], l.p[c][i] + V3{0, 0, 0.6f}) + half);
            }
            f[i] = logf(clampf(2 * atanf(t * room) * 180 / kPi, least, most));
        }
        // the widest that is needed nearby, then evenly
        const int r = (int)sg(0.4f);
        std::vector<float> g(f);
        for (int i = 0; i < l.m; i++) for (int d = -r; d <= r; d++) if (i + d >= 0 && i + d < l.m) g[i] = std::max(g[i], f[i + d]);
        soft(g, sg(0.45f));
        for (int i = 0; i < l.m; i++) w[i].fov = clampf(expf(g[i]), least, most);
    }

    bool film(const Shot& sh, const Leg& l, const Try& t, std::vector<View>* out) const
    {
        const int m = l.m;
        std::vector<V3> p(m), q(m);
        std::vector<float> s(m), n(m), z(m);
        const float sd = (float)t.side;
        auto place = [&](float ease) {             // from s, n and the height over the ground in z
            std::vector<float> x(m), y(m), h(m);
            for (int i = 0; i < m; i++) {
                bool have;
                if (road.ground) { const float a = road.at(road.wlo, s[i]) + 1.0f, b = road.at(road.whi, s[i]) - 1.0f; if (a > b) return false; n[i] = clampf(n[i], a, b); }
                road.place(s[i], n[i], &x[i], &y[i]);
                h[i] = height(s[i], n[i], 0, &have);
                if (road.ground && !have && i >= l.in - 2 && i <= l.out + 2) return false;
            }
            soft(x, sg(ease)); soft(y, sg(ease)); soft(h, sg(ease));
            for (int i = 0; i < m; i++) p[i] = {x[i], y[i], h[i] + z[i]};
            return true;
        };
        auto mid = [&](int i, float near_first) {  // a point between the two, closer to the first
            V3 a = l.p[0][i];
            if (l.two) { const float d = size(l.p[1][i] - a); a = a + (l.p[1][i] - a) * (near_first * (1 - clampf((d - 25) / 25, 0, 1))); }
            return a + V3{0, 0, 0.6f};
        };
        if (t.kind == BEHIND || t.kind == AHEAD) {
            const float dir = t.kind == AHEAD ? 1.0f : -1.0f;
            for (int i = 0; i < m; i++) {
                float w = 0;                       // how much the other one is the outer car
                if (l.two) w = 1 / (1 + expf(-(l.s[1][i] - l.s[0][i]) * dir / 2.5f));
                s[i] = l.s[0][i] + (l.two ? (l.s[1][i] - l.s[0][i]) * w : 0);
                n[i] = l.n[0][i] + (l.two ? (l.n[1][i] - l.n[0][i]) * w : 0) + sd * t.c;
                z[i] = t.b;
            }
            soft(s, sg(0.35f)); soft(n, sg(0.7f));
            for (int i = 0; i < m; i++) s[i] += dir * t.a;
            if (!road.ground) for (int i = 0; i < m; i++) n[i] = clampf(n[i], -4, 4);
            if (!place(0.2f)) return false;
            for (int i = 0; i < m; i++) {
                float w = 0;
                if (l.two) w = 1 / (1 + expf(-(l.s[1][i] - l.s[0][i]) * dir / 2.5f));
                q[i] = mid(i, 0.35f + 0.3f * w);
            }
            look(l, p, q, 0.12f, out);
            zoom(l, *out, 34, 60, 1.25f, 45);
            return true;
        }
        if (t.kind == BESIDE) {
            for (int i = 0; i < m; i++) {
                const bool pair = l.two && fabsf(l.s[1][i] - l.s[0][i]) < 14;
                s[i] = pair ? (l.s[0][i] + l.s[1][i]) / 2 : l.s[0][i];
                const float a = l.n[0][i], b = pair ? l.n[1][i] : a;
                n[i] = (sd > 0 ? std::max(a, b) : std::min(a, b)) + sd * t.a;
                z[i] = t.b;
            }
            soft(s, sg(0.35f)); soft(n, sg(0.6f));
            for (int i = 0; i < m; i++) s[i] += t.c;
            if (!place(0.2f)) return false;
            for (int i = 0; i < m; i++) q[i] = mid(i, 0.5f);
            look(l, p, q, 0.12f, out);
            zoom(l, *out, 32, 56, 1.3f, 25);
            return true;
        }
        if (t.kind == TAIL || t.kind == WHEEL) {
            const bool tail = t.kind == TAIL;
            if (tail && !l.two) return false;
            int who = 0;                           // on the car ahead, or the one with the wheel
            if (tail) { float d = 0; for (int i = l.in; i <= l.out; i++) d += l.s[1][i] - l.s[0][i]; who = d > 0; }
            const int c = who ? sh.with : sh.car;
            std::vector<float> yaw(m), pitch(m), roll(m);
            out->resize(m);
            for (int i = 0; i < m; i++) {
                const float fr = clampf((float)(l.k0 + i), 0, (float)cars.count - 1) * cars.every;
                const Axes a = cars.axes(fr, c);
                const V3 o = l.p[who][i];
                (*out)[i].p = tail ? o - a.ahead * 2.8f + a.up * 1.05f : o + a.right * (sd * 1.42f) - a.ahead * 0.9f + a.up * 0.55f;
                V3 d = tail ? a.ahead * -1.0f : a.ahead;
                yaw[i] = turn_of(d); pitch[i] = rise_of(d) - (tail ? 0.04f : 0.02f);
                if (tail) {
                    const V3 e = l.p[1 - who][i] + V3{0, 0, 0.6f} - (*out)[i].p;
                    if (dot(e, d) > 0) yaw[i] += clampf(wrap_angle(turn_of(e) - yaw[i]) * 0.5f, -0.35f, 0.35f);
                } else yaw[i] += sd * 0.06f;       // turned in to the car
                roll[i] = asinf(clampf(a.right.z, -1, 1)) * (tail ? 1.0f : -1.0f);
                if (i) yaw[i] = yaw[i - 1] + wrap_angle(yaw[i] - yaw[i - 1]);
            }
            soft(yaw, sg(0.1f)); soft(pitch, sg(0.12f)); soft(roll, sg(0.12f));
            for (int i = 0; i < m; i++) { View& w = (*out)[i]; w.yaw = yaw[i]; w.pitch = pitch[i]; w.roll = roll[i]; w.fov = tail ? 44.0f : 54.0f; }
            return true;
        }
        // The ones that stand: a: metres round the lap, b: metres beside the line, c: metres high.
        if (!road.ground) return false;
        float x, y;
        bool have;
        road.place(t.a, t.b, &x, &y);
        const float g = height(t.a, t.b, 0, &have);
        if (!have) return false;
        for (int i = 0; i < m; i++) {
            float h = t.c;
            if (t.kind == CRANE) { const float f = clampf((float)(i - l.in) / std::max(1, l.out - l.in), 0, 1); h = 0.9f + (t.c - 0.9f) * f * f * (3 - 2 * f); }
            p[i] = {x, y, g + h};
            q[i] = mid(i, 0.42f);
        }
        look(l, p, q, 0.16f, out);
        zoom(l, *out, t.kind == LENS ? 5.0f : 9.0f, t.kind == LENS ? 40.0f : 58.0f, t.kind == LENS ? 2.0f : 1.7f, 40);
        return true;
    }

public:
    // What is wrong with a camera's way through a shot: nullptr for nothing. pair: how much of the time both cars are in it; big: how large the
    // first one is in the picture (its length as a share of the width), on average; hidden: how much of the time another car is before it.
    const char* wrong(const Shot& sh, const std::vector<View>& w, int in, int out, int k0, float* pair, float* big, float* hidden) const
    {
        const float dt = cars.every * kFrame;
        const bool rides = sh.kind == TAIL || sh.kind == WHEEL, flies = sh.kind == BEHIND || sh.kind == AHEAD || sh.kind == BESIDE;
        const int seen = sh.kind == TAIL ? ahead_of(sh) : sh.car;                  // who has to be in it
        int lost = 0, both = 0, all = 0, behind = 0, hint = -1;
        float sum = 0;
        for (int i = in; i <= out; i++) {
            const View& a = w[i];
            const View& b = w[std::min(i + 1, (int)w.size() - 1)];
            const View& z = w[std::max(i - 1, 0)];
            const float turn = hypotf((b.yaw - a.yaw) * cosf(a.pitch), b.pitch - a.pitch) / dt;
            if (!rides && turn > lim.turn) return "turns too fast";
            if (rides && turn > 3.0f) return "the car turns too fast";
            if (fabsf(logf(b.fov / a.fov)) / dt > (flies ? 0.8f : lim.zoom)) return "zooms too fast";
            if (flies) {
                if (size(b.p - a.p) / dt > lim.speed) return "too fast";
                if (size((b.p - a.p) - (a.p - z.p)) / (dt * dt) > lim.push) return "pushed too hard";
            }
            if (fabsf(a.pitch) > 1.0f) return "looks straight down";
            const int k = k0 + i;
            const float fr = clampf((float)k, 0, (float)cars.count - 1) * cars.every;
            float h = 0;
            if (road.ground) {
                if (!road.under(a.p.x, a.p.y, a.p.z, &h)) { if (!rides) return "no ground under it"; }
                else if (a.p.z - h < (rides ? 0.15f : lim.clear)) return "in the ground";
                else if (a.p.z - h > kCeiling + 0.3f) return "too high";
                if (!rides && (flies || i == in)) {
                    float s, n;
                    if (!road.locate(a.p.x, a.p.y, &hint, &s, &n)) return "far from the road";
                    const float e = road.ds;
                    if (n < std::max(road.at(road.wlo, s - e), std::max(road.at(road.wlo, s), road.at(road.wlo, s + e))) + 0.5f ||
                        n > std::min(road.at(road.whi, s - e), std::min(road.at(road.whi, s), road.at(road.whi, s + e))) - 0.5f) return "where the ground ends";
                }
            }
            for (int c = 0; c < cars.n; c++) {
                if (!cars.good(cars.clampk(k), c)) continue;
                const V3 d = cars.place(fr, c) - a.p;
                if (c != seen && sh.kind != WHEEL && !(rides && c == sh.car)) {      // between the camera and whom it shows?
                    const V3 e = cars.place(fr, seen) - a.p;
                    const float l = hypotf(e.x, e.y), f = (d.x * e.x + d.y * e.y) / std::max(l, 0.1f);
                    if (f > 0.5f && f < l - 0.5f && fabsf(d.x * e.y - d.y * e.x) / std::max(l, 0.1f) < 1.1f && a.p.z + (e.z + 0.6f) * f / l < cars.place(fr, c).z + 1.0f) behind++;
                }
                if (rides && (c == sh.car || c == sh.with)) continue;
                if (fabsf(d.z) < 3.0f && hypotf(d.x, d.y) < (rides ? 1.9f : lim.body + (flies ? 0.0f : 0.3f))) return "too close to a car";
            }
            if (sh.kind == WHEEL) { all++; continue; }
            float px, py, d;
            const V3 t = cars.place(fr, seen) + V3{0, 0, 0.6f};
            const bool in_it = project(a, t, &px, &py, &d) && fabsf(px) < 0.92f && fabsf(py) < 0.92f;
            all++;
            lost += !in_it;
            sum += in_it ? 4.4f / (d * 2 * tanf(a.fov * kPi / 360) * kWide) : 0;
            if (sh.with >= 0 && in_it) {
                const int other = seen == sh.car ? sh.with : sh.car;
                both += sh.kind == TAIL || project(a, cars.place(fr, other) + V3{0, 0, 0.6f}, &px, &py, &d);
            }
            if ((i - in) % 3 == 0 && !road.sees(a.p, t)) return "something in the way";
        }
        *pair = all ? (float)both / all : 0; *big = all ? sum / all : 0; *hidden = all ? std::min(1.0f, (float)behind / all) : 0;
        if (sh.kind == WHEEL) { *big = 0.3f; return nullptr; }
        if (lost * (rides ? 6 : 40) > all) return "loses the car";
        if (*big < 0.05f) return "too small";
        return nullptr;
    }

private:
    int ahead_of(const Shot& sh) const             // of the two, the one behind: it is what the camera on the other's tail sees
    {
        const int a = sh.a / kTick, b = std::min(sh.b / kTick, story.T);
        float d = 0;
        for (int t = a; t < b; t++) d += story.s[story.at(t, sh.with)] - story.s[story.at(t, sh.car)];
        if (road.closed && b > a) d -= roundf(d / (b - a) / road.len) * road.len * (b - a);
        return d > 0 ? sh.car : sh.with;
    }

    // Places beside the road that see the cars all through a shot: for each camera that stands the best three, well apart.
    void spots(const Leg& l, uint32_t salt, std::vector<Try>* out) const
    {
        if (!road.ground) return;
        struct Spot { Try t; float v; };
        std::vector<Spot> found[KINDS];
        const int looks = 9;
        V3 p[looks];
        for (int i = 0; i < looks; i++) p[i] = l.p[0][l.in + (l.out - l.in) * i / (looks - 1)] + V3{0, 0, 0.6f};
        const float from = l.s[0][l.in] - 60, to = l.s[0][l.out] + 170, step = std::max(12.0f, (to - from) / 60);
        const float dt = (l.out - l.in) * cars.every * kFrame / (looks - 1);
        for (float s = from; s < to; s += step)
            for (int side = -1; side <= 1; side += 2) {
                if (!road.closed && (s < 200 || s > road.len - 200)) continue;       // the made-up ends of an open road
                const float edge = side > 0 ? road.at(road.hi, s) : -road.at(road.lo, s), end = side > 0 ? road.at(road.whi, s) : -road.at(road.wlo, s);
                if (end - edge < 1.9f) continue;
                for (int far = 0; far < 2; far++) {
                    const float n = far ? std::min(end - 1.0f, edge + 9.0f) : std::min(end - 1.0f, edge + 2.2f);
                    if (far && n < edge + 4) continue;
                    float x, y;
                    bool have;
                    road.place(s, n * side, &x, &y);
                    const V3 g = {x, y, height(s, n * side, 0, &have)};
                    if (!have) continue;
                    float near_ = 1e9f, away = 0, sum = 0, fast = 0, front = 0;
                    for (int i = 0; i < looks; i++) {
                        const float d = size(p[i] - g);
                        near_ = std::min(near_, d); away = std::max(away, d); sum += d / looks;
                        if (i) {
                            const V3 a = p[i - 1] - g, b = p[i] - g;
                            fast = std::max(fast, fabsf(wrap_angle(turn_of(b) - turn_of(a))) / dt);
                            front += size(p[i]- g) < size(p[i - 1] - g) ? 1.0f : 0.0f;           // it comes closer: seen from the front
                        }
                    }
                    if (away > 330 || near_ < 5) continue;
                    for (int k : {(int)LENS, (int)LOW, (int)CRANE}) {
                        if (k == LENS ? near_ < 22 : k == LOW ? near_ > 24 || sum > 110 || far : sum > 90) continue;
                        if (fast > (k == LENS ? 0.6f : 1.2f)) continue;
                        const float h = k == LENS ? (sum > 110 ? 3.4f : 2.0f) : k == LOW ? 0.6f : 4.1f, seen_h = k == CRANE ? 1.0f : h;
                        bool all = true;
                        for (int i = 0; i < looks && all; i++) all = road.sees(g + V3{0, 0, seen_h}, p[i]);
                        if (!all) continue;
                        const float want = k == LENS ? 90.0f : k == LOW ? 40.0f : 45.0f;
                        const float v = 1.0f - fabsf(logf(sum / want)) * 0.7f + front / looks * 0.5f + chance(salt + (uint32_t)(int)s * 7 + side + far) * 0.4f;
                        found[k].push_back({{k, s, n * side, h, side}, v});
                    }
                }
            }
        for (std::vector<Spot>& f : found) {
            std::sort(f.begin(), f.end(), [](const Spot& a, const Spot& b) { return a.v != b.v ? a.v > b.v : a.t.a < b.t.a; });
            size_t kept = 0;
            for (size_t i = 0; i < f.size() && kept < 3; i++) {
                bool apart = true;
                for (size_t j = 0; j < kept; j++) apart &= fabsf(f[j].t.a - f[i].t.a) > 35 || f[j].t.side != f[i].t.side;
                if (apart) f[kept++] = f[i];
            }
            for (size_t i = 0; i < kept; i++) out->push_back(f[i].t);
        }
    }

    static float taste(int kind, int what)
    {
        //                               TV    behind ahead beside tail  wheel  lens  low   crane
        static const float t[WHATS][KINDS] = {{1.5f, 0.5f, 0.6f, 0.8f, -9.0f, 1.3f, 1.3f, 1.3f, 1.2f},      // quiet
                                              {1.6f, 1.1f, 1.2f, 0.5f, 0.6f, -9.0f, 1.3f, 0.9f, 1.4f},      // start
                                              {1.3f, 1.1f, 1.1f, 1.0f, 1.2f, -9.0f, 1.3f, 1.1f, 1.1f},      // fight
                                              {1.3f, 1.2f, 1.2f, 1.3f, 0.6f, -9.0f, 1.4f, 1.1f, 1.0f},      // pass
                                              {1.7f, 0.9f, 0.3f, 0.3f, -9.0f, -9.0f, 1.6f, 1.0f, 1.0f},     // spin
                                              {1.8f, 0.6f, 0.9f, 0.5f, 0.2f, -9.0f, 1.5f, 1.1f, 1.2f}};     // finish
        return t[what][kind];
    }

    struct Cand {
        Try t;
        float score = 0;
        float side[2] = {0, 0}, yaw[2] = {0, 0}, big = 0;      // at its begin and end: which side of the car's way it stands, where it looks
        int kind = TV;
    };

    void angles()
    {
        static const Try tries[] = {
            {TV, 0, 0, 0, 1},
            {BEHIND, 7.5f, 2.3f, 0.8f, 1}, {BEHIND, 7.5f, 2.3f, 0.8f, -1}, {BEHIND, 9.5f, 3.6f, 0, 1}, {BEHIND, 6.0f, 1.1f, 0.6f, 1},
            {AHEAD, 7.0f, 1.3f, 0.7f, 1}, {AHEAD, 7.0f, 1.3f, 0.7f, -1}, {AHEAD, 10.0f, 2.6f, 0, 1},
            {BESIDE, 5.0f, 1.2f, 1.5f, 1}, {BESIDE, 5.0f, 1.2f, 1.5f, -1}, {BESIDE, 6.5f, 2.0f, -2.0f, 1}, {BESIDE, 6.5f, 2.0f, -2.0f, -1},
            {TAIL, 0, 0, 0, 1}, {WHEEL, 0, 0, 0, 1}, {WHEEL, 0, 0, 0, -1},
        };
        struct Best { float v; int prev; };
        std::vector<std::vector<Cand>> all(shots.size());
        std::vector<std::vector<Best>> best(shots.size());
        std::vector<View> w;
        for (size_t q = 0; q < shots.size(); q++) {
            Shot& sh = shots[q];
            Leg l;
            const bool have = leg(sh, &l);
            Shot probe = sh;
            if (!l.two) probe.with = -1;
            std::vector<Try> ways(tries, tries + sizeof tries / sizeof *tries);
            if (have && q) spots(l, (uint32_t)q * 977, &ways);
            for (const Try& t : ways) {
                if (!use[t.kind] && t.kind != TV) continue;
                Cand c;
                c.t = t; c.kind = t.kind; c.score = taste(t.kind, sh.what);
                if (t.kind == TV) c.score += 1.5f;
                else {
                    if (!q || !have || c.score < -1 || sh.b - sh.a > (int)((most_s + 6) / kFrame)) continue;     // the first one is the game's: the plan is just being made
                    if (!film(probe, l, t, &w)) { DIRECTOR_SAY(t.kind, sh.what, "no place for it"); continue; }
                    probe.kind = t.kind;
                    float pair = 0, hidden = 0;
                    if (const char* no = wrong(probe, w, l.in, l.out, l.k0, &pair, &c.big, &hidden)) { DIRECTOR_SAY(t.kind, sh.what, no); (void)no; continue; }
                    DIRECTOR_SAY(t.kind, sh.what, "fits");
                    const float b = c.big;
                    c.score += b < 0.14f ? (b - 0.05f) / 0.09f : b < 0.5f ? 1.0f : std::max(0.0f, 1.0f - (b - 0.5f) * 2);
                    c.score -= hidden * 1.5f;
                    if (probe.with >= 0) c.score += t.kind == TAIL ? pair * 0.6f : pair * 0.9f - 0.45f;
                    c.score += chance((uint32_t)q * 131 + (uint32_t)(&t - ways.data())) * 0.35f;
                    for (int e = 0; e < 2; e++) {
                        const int i = e ? l.out : l.in;
                        const V3 go = l.p[0][std::min(i + 3, l.m - 1)] - l.p[0][std::max(i - 3, 0)], d = w[i].p - l.p[0][i];
                        const float a = hypotf(go.x, go.y) * hypotf(d.x, d.y);
                        c.side[e] = a > 0.1f ? (go.x * d.y - go.y * d.x) / a : 0;
                        c.yaw[e] = w[i].yaw;
                    }
                }
                all[q].push_back(c);
            }
            best[q].assign(all[q].size(), Best{-1e18f, -1});
            for (size_t c = 0; c < all[q].size(); c++) {
                if (!q) { best[q][c] = {all[q][c].score, -1}; continue; }
                for (size_t p = 0; p < all[q - 1].size(); p++) {
                    const float v = best[q - 1][p].v + all[q][c].score - clash(shots[q - 1], all[q - 1][p], sh, all[q][c]) - stale(all, best, q, p, all[q][c].kind);
                    if (v > best[q][c].v) best[q][c] = {v, (int)p};
                }
            }
        }
        int c = 0;
        const size_t e = shots.size() - 1;
        for (size_t i = 1; i < best[e].size(); i++) if (best[e][i].v > best[e][c].v) c = (int)i;
        for (size_t q = shots.size(); q-- > 0;) {
            Shot& sh = shots[q];
            const Cand& a = all[q][c];
            sh.kind = a.kind; sh.score = a.score;
            if (a.kind != TV) {
                Leg l;
                leg(sh, &l);
                Shot probe = sh;
                if (!l.two) { probe.with = -1; if (sh.what != QUIET) sh.with = -1; }
                film(probe, l, a.t, &w);
                sh.way.assign(w.begin() + l.in - 1, w.begin() + std::min(l.out + 3, l.m));
            }
            c = best[q][c].prev;
        }
    }
    static float chance(uint32_t v)                // the same every time
    {
        v ^= v >> 16; v *= 0x7feb352du; v ^= v >> 15; v *= 0x846ca68bu; v ^= v >> 16;
        return (v & 0xFFFF) / 65535.0f;
    }
    static float clash(const Shot& a, const Cand& x, const Shot& b, const Cand& y)
    {
        float w = 0;
        const bool same = a.car == b.car || a.car == b.with || (a.with >= 0 && (a.with == b.car || a.with == b.with));
        auto flies = [](int k) { return k == BEHIND || k == AHEAD || k == BESIDE; };
        if (x.kind == y.kind) w += x.kind == TV ? 0.4f : 1.2f;
        else if (flies(x.kind) && flies(y.kind)) w += 0.6f;                            // three of them are the same drone
        if (!same || x.kind == TV || y.kind == TV) return w;
        if (x.side[1] * y.side[0] < 0 && fabsf(x.side[1]) > 0.3f && fabsf(y.side[0]) > 0.3f) w += 8.0f;      // from the other side: they would seem to turn round
        if (fabsf(wrap_angle(x.yaw[1] - y.yaw[0])) < 0.45f && x.big < y.big * 1.7f && y.big < x.big * 1.7f) w += 4.0f;   // nearly the same picture
        return w;
    }
    template <class A, class B> static float stale(const A& all, const B& best, size_t q, size_t p, int kind)
    {
        float w = 0;
        int c = (int)p;
        for (size_t back = 1; back <= 4 && back <= q && c >= 0; back++) {
            if (back > 1 && all[q - back][c].kind == kind) w += (kind == TV ? 0.2f : 0.8f) / back;
            c = best[q - back][c].prev;
        }
        return w;
    }
};

}  // namespace director
