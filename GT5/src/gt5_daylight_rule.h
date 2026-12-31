// gt5_daylight_rule.h - [daylight] "Time of day" (PS3_DAYLIGHT): the parts without a game around them. gt5_daylight.cpp uses
// them, linux/test_daylight.cpp checks them. What an hour does to the light is in the runtime's rsx_daylight_math.h.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace gt5day {

// ---- the setting ----------------------------------------------------------------------------------------------------------

struct Choice {
    float hour = -1.0f;      // < 0: the track's own light
    bool passes = false;     // the hour moves on: an hour a minute
};

inline Choice choice(const char* v)
{
    static const struct { const char* name; float hour; bool passes; } k[] = {
        { "dawn", 5.7f, false }, { "morning", 7.6f, false }, { "noon", 12.0f, false }, { "evening", 18.3f, false },
        { "dusk", 19.0f, false }, { "night", 22.5f, false }, { "pass", 17.4f, true } };
    Choice c;
    if (!v || !*v) return c;
    for (const auto& x : k)
        if (!strcmp(v, x.name)) { c.hour = x.hour; c.passes = x.passes; return c; }
    char* end = nullptr;
    const double h = strtod(v, &end);          // a number is an hour (for testers)
    if (end && !*end && h >= 0.0 && h < 24.0 && end != v) c.hour = (float)h;
    return c;
}

// ---- numbers of the game that are changed where they lie -------------------------------------------------------------------
// The track's light stands in the game's memory, is read from there by many, and written by the game only when it loads the
// track (or by the weather). So: what the game wrote is remembered beside what was written here. Is something else there than
// what was written here, the game has written, and that is the number to go by from now on.

inline float f32(uint32_t v) { float f; memcpy(&f, &v, 4); return f; }
inline uint32_t bits(float f) { uint32_t v; memcpy(&v, &f, 4); return v; }

template <size_t N>
class Keep {
public:
    // Another track's settings, or the same place used anew: nothing is put back there.
    void forget() { for (One& o : at_) o.held = false; }
    template <class Rd, class Wr>
    float own(size_t i, uint32_t ea, Rd rd, Wr) const      // the game's number, whatever stands there now
    {
        const One& o = at_[i];
        const uint32_t now = rd(ea);
        return f32(o.held && o.ea == ea && now == o.mine ? o.own : now);
    }
    // factor 1: the game's own number is put back. true: the game had written since last time.
    template <class Rd, class Wr>
    bool scale(size_t i, uint32_t ea, float factor, Rd rd, Wr wr)
    {
        One& o = at_[i];
        const uint32_t now = rd(ea);
        bool fresh = false;
        if (!o.held || o.ea != ea || now != o.mine) {
            fresh = o.held && o.ea == ea;
            o.own = now;
            o.ea = ea;
        }
        const float f = f32(o.own);
        o.mine = factor == 1.0f || !(f == f) || !(std::fabs(f) < 1e12f) ? o.own : bits(f * factor);
        o.held = true;
        if (o.mine != now) wr(ea, o.mine);
        if (factor == 1.0f) o.held = false;
        return fresh;
    }
private:
    struct One { uint32_t ea = 0, own = 0, mine = 0; bool held = false; };
    One at_[N];
};

// ---- the road, learnt from the cars that drive it ---------------------------------------------------------------------------

struct Vec {
    float x = 0, y = 0, z = 0;                 // metres, y up
};
inline Vec operator-(Vec a, Vec b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline Vec operator+(Vec a, Vec b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline Vec operator*(Vec a, float k) { return { a.x * k, a.y * k, a.z * k }; }
inline float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float length(Vec a) { return std::sqrt(dot(a, a)); }
inline Vec unit(Vec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : Vec{ 0, 0, 0 }; }

class Trail {                                  // one car's way
public:
    static constexpr float kStep = 6.0f;
    std::vector<Vec> at;
    void clear() { at.clear(); }
    // true: the lap is closed; from() is where on the way it began.
    bool add(Vec p)
    {
        if (at.empty()) { at.push_back(p); return false; }
        const float d = length(p - at.back());
        if (d < kStep) return false;
        if (d > 80.0f || at.size() > 8000) { at.clear(); at.push_back(p); return false; }     // put elsewhere
        at.push_back(p);
        const size_t n = at.size();
        if (n < kLap || n % 2) return false;
        const Vec way = unit(at[n - 1] - at[n - 3]);
        for (size_t i = 0; i + kLap < n; i++) {
            const Vec e = p - at[i];
            if (e.x * e.x + e.z * e.z > 14.0f * 14.0f || std::fabs(e.y) > 4.0f) continue;
            if (dot(way, unit(at[i + 1] - at[i])) < 0.7f) continue;
            bool far = false;                  // and it led away in between: no circles on one spot
            for (size_t q = 1; q < 4; q++) far = far || length(at[i + (n - i) * q / 4] - at[i]) > 60.0f;
            if (!far) continue;
            from_ = i;
            return true;
        }
        return false;
    }
    size_t from() const { return from_; }
    Vec heading() const { const size_t n = at.size(); return n < 2 ? Vec{ 0, 0, 0 } : unit(at[n - 1] - at[n - 2]); }
private:
    static constexpr size_t kLap = 80;         // no lap is shorter than this many steps
    size_t from_ = 0;
};

struct Lamp { Vec at; };

// Lamps beside a way, left and right in turn. closed: the way comes back to its beginning.
inline std::vector<Lamp> lamps_along(const std::vector<Vec>& road, bool closed, float every = 34.0f, float beside = 8.5f, float high = 9.0f)
{
    std::vector<Lamp> out;
    const size_t n = road.size();
    if (n < 4) return out;
    float gone = every * 0.5f;
    bool left = false;
    for (size_t i = 0; i + 1 < n + (closed ? 1 : 0); i++) {
        const Vec a = road[i], b = road[(i + 1) % n];
        const Vec way = b - a;
        const float l = length(way);
        if (l < 0.01f || l > 80.0f) continue;
        for (gone += l; gone >= every; gone -= every) {
            const Vec p = b - way * ((gone - every) / l), u = unit({ way.x, 0, way.z });
            const Vec side = left ? Vec{ -u.z, 0, u.x } : Vec{ u.z, 0, -u.x };
            left = !left;
            out.push_back({ { p.x + side.x * beside, p.y + high, p.z + side.z * beside } });
        }
    }
    return out;
}

struct Near { int lamp; float light; };        // light 0..1: the farthest of them fade out, so none comes or goes at once

inline int lamps_near(const std::vector<Lamp>& all, Vec to, int most, Near* out)
{
    if (most <= 0 || all.empty()) return 0;
    std::vector<std::pair<float, int>> d;
    d.reserve(all.size());
    for (size_t i = 0; i < all.size(); i++) { const Vec e = all[i].at - to; d.push_back({ dot(e, e), (int)i }); }
    const size_t n = std::min((size_t)most, d.size());
    std::partial_sort(d.begin(), d.begin() + (ptrdiff_t)std::min(n + 1, d.size()), d.end());
    const float end = std::min(420.0f, n < d.size() ? std::sqrt(d[n].first) : 420.0f), begin = end * 0.72f;
    int k = 0;
    for (size_t i = 0; i < n; i++) {
        const float x = (end - std::sqrt(d[i].first)) / (end - begin), t = x < 0 ? 0 : x > 1 ? 1 : x;
        if (t > 0) out[k++] = { d[i].second, t * t * (3 - 2 * t) };
    }
    return k;
}

}  // namespace gt5day
