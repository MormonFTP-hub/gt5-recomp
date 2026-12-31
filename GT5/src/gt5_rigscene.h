// gt5_rigscene.h - scenes that come out the same twice, for the test robot (scripts/rig/night.py). Tests only (GT5_RIG=1): nothing
// here for players. Without the game, so linux/test_rigscene.cpp can drive it; gt5_rigstate.cpp joins it to the game.
//
// Three things make two nights' pictures of one place differ: where the camera is, how far the race has got, and chance. So:
//   @place x y z yaw pitch roll fov   the free camera stands there (the race's world: metres, y up; radians; degrees)
//   @place off                        the game's own camera again
//   @hold <ms>                        the race stands still at the first tick at which its clock has reached this (0: at the next one)
//   @step <n>                         n ticks more, then it stands again
//   @go                               it runs on
//   @hud 0|1                          the game's displays out of the picture, or back
//   @seed <n>                         every random number the game starts from its clock starts from this one instead (0: as ever);
//                                     GT5_RIG_SEED=<n> does it from the start
// Lines of the file GT5_RIG_SET names, among its KEY=VALUE lines.
#ifndef GT5_RIGSCENE_H
#define GT5_RIGSCENE_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <atomic>
#include <math.h>

namespace rigscene {

enum Kind { NONE, PLACE, PLACE_OFF, HOLD, STEP, GO, HUD, SEED, BAD };
struct Cmd {
    Kind kind = NONE;
    double p[7] = {0, 0, 0, 0, 0, 0, 0};
    uint32_t n = 0;
};

// One line, without its line end. A line that doesn't start with @ is none of ours (NONE).
inline Cmd parse(const char* s)
{
    Cmd c;
    while (*s == ' ' || *s == '\t') s++;
    if (*s != '@') return c;
    s++;
    size_t w = 0;
    while (s[w] && s[w] != ' ' && s[w] != '\t') w++;
    const char* a = s + w;
    const auto is = [&](const char* name) { return strlen(name) == w && !strncmp(s, name, w); };
    const auto numbers = [&](double* out, int want) {
        int got = 0;
        while (got < want) {
            char* e = nullptr;
            const double v = strtod(a, &e);
            if (e == a || !isfinite(v)) return false;
            out[got++] = v;
            a = e;
        }
        while (*a == ' ' || *a == '\t') a++;
        return !*a;
    };
    const auto one = [&](double low, double high) {
        double v = 0;
        if (!numbers(&v, 1) || v < low || v > high) return false;
        c.n = (uint32_t)v;
        return true;
    };
    c.kind = BAD;
    if (is("place")) {
        const char* t = a;
        while (*t == ' ' || *t == '\t') t++;
        if (!strcmp(t, "off")) { c.kind = PLACE_OFF; return c; }
        if (numbers(c.p, 7) && fabs(c.p[0]) < 1e5 && fabs(c.p[1]) < 1e5 && fabs(c.p[2]) < 1e5 && c.p[6] >= 1.0 && c.p[6] <= 170.0) c.kind = PLACE;
    } else if (is("hold")) { if (one(0, 86400000.0)) c.kind = HOLD;
    } else if (is("step")) { if (one(1, 36000)) c.kind = STEP;
    } else if (is("go")) { if (!*a) c.kind = GO;
    } else if (is("hud")) { if (one(0, 1)) c.kind = HUD;
    } else if (is("seed")) { if (one(0, 4294967295.0)) c.kind = SEED;
    }
    return c;
}

// The race held at a tick. ask() from the thread that reads the lines, pass() from the one that runs the race, before each tick.
class Hold {
public:
    void ask(const Cmd& c)
    {
        if (c.kind == HOLD) { m_at.store(c.n); m_left.store(-1); m_mode.store(1); }
        else if (c.kind == STEP) { m_left.store((int)c.n); m_mode.store(2); }
        else if (c.kind == GO) m_mode.store(0);
    }
    // The race's clock now (ms; before its start 0), or no race with a clock. True: leave this tick out.
    bool pass(bool race, uint32_t clock_ms)
    {
        const int mode = m_mode.load(std::memory_order_relaxed);
        if (mode == 0 || !race) { set(false, clock_ms); return false; }
        if (mode == 2) {
            const int left = m_left.load();
            if (left > 0) { m_left.store(left - 1); set(false, clock_ms); return false; }
            set(true, clock_ms);
            return true;
        }
        const bool stand = clock_ms >= m_at.load(std::memory_order_relaxed);
        set(stand, clock_ms);
        return stand;
    }
    bool holding() const { return m_holding.load(); }
    uint32_t at_ms() const { return m_ms.load(); }

private:
    void set(bool h, uint32_t ms) { m_ms.store(ms, std::memory_order_relaxed); m_holding.store(h); }
    std::atomic<int> m_mode{0}, m_left{-1};
    std::atomic<uint32_t> m_at{0}, m_ms{0};
    std::atomic<bool> m_holding{false};
};

// The random numbers: which place in the game's code asks (site) and for the how manieth time decide, not the clock. Never the same
// number twice in a row from one place: the game's "another one than the last" would ask for ever.
class Seeds {
public:
    void set(uint32_t base)
    {
        m_base.store(0);
        for (auto& s : m_site) s.store(0);
        for (auto& n : m_count) n.store(0);
        m_base.store(base);
    }
    uint32_t base() const { return m_base.load(std::memory_order_relaxed); }
    uint32_t next(uint32_t site)
    {
        uint32_t nth = 0;
        uint32_t k = (site >> 2) * 2654435761u >> 26;
        for (int i = 0; i < 64; i++, k = (k + 1) & 63) {
            uint32_t was = 0;
            if (m_site[k].load() == site || m_site[k].compare_exchange_strong(was, site) || was == site) { nth = m_count[k].fetch_add(1); break; }
        }
        return mix(mix(m_base.load() ^ 0x9E3779B9u) + site * 0x85EBCA6Bu + nth * 0xC2B2AE35u);
    }

private:
    static uint32_t mix(uint32_t h) { h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; return h ^ h >> 16; }
    std::atomic<uint32_t> m_base{0};
    std::atomic<uint32_t> m_site[64] = {}, m_count[64] = {};
};

}  // namespace rigscene
#endif
