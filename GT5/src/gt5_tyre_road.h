// gt5_tyre_road.h - the rubber on the road (GT5_TYRES, gt5_tyres.cpp): a map of half metre squares, found by their place in the world, so it
// works on every track. No game in here (test: GT5/linux/test_tyres.cpp).
//
// Tyres that work leave rubber where they roll: the line gets grip as the race goes on. What they tear off lands beside it as marbles, and stays
// there because nobody drives over it. Water washes both away.
#pragma once
#include <math.h>
#include <stdint.h>

#include <vector>

namespace tyre {

class Road {
public:
    // Forgotten: another track, or a clean start.
    void clear()
    {
        for (Cell& c : cells_) c = Cell{};
        used_ = 0;
    }

    // How much lies at a place (metres, z up): 0 .. 1 each.
    void at(const float p[3], float* rubber, float* marbles) const
    {
        const Cell* c = find(key(p[0], p[1], p[2]));
        *rubber = c ? c->rubber / 65535.0f : 0.0f;
        *marbles = c ? c->marbles / 65535.0f : 0.0f;
    }

    // A tyre rolled from a to b and did so much work on the way (newton metres for a newton of its usual load); water 0 .. 1.
    void roll(const float a[3], const float b[3], float work, float water)
    {
        if (cells_.empty()) cells_.resize(kRoom);
        const float dx = b[0] - a[0], dy = b[1] - a[1], len = sqrtf(dx * dx + dy * dy);
        if (!(len > 0.02f) || len > 6.0f) return;                        // it stands, or was put somewhere else
        const int n = (int)ceilf(len / kSide);
        const float each = work / len;                                   // per metre
        for (int i = 0; i < n; i++) {
            const float f = ((float)i + 0.5f) / (float)n, x = a[0] + dx * f, y = a[1] + dy * f, z = a[2] + (b[2] - a[2]) * f;
            Cell* c = make(key(x, y, z));
            if (!c) return;
            const float wash = 1.0f - fminf(0.02f * water, 0.5f);
            const float lay = (1.0f - fminf(3.0f * water, 1.0f)) * (0.0016f + 0.012f * fminf(each, 1.5f));
            c->rubber = to(fmaxf(from(c->rubber) + (1.0f - from(c->rubber)) * lay, 0.0f) * wash);
            c->marbles = to(from(c->marbles) * 0.55f * wash);             // swept
            if (each < 0.05f || water > 0.3f) continue;
            // Torn off: a little to each side, one to three metres away.
            const float px = -dy / len, py = dx / len;
            const float away = 1.0f + 2.2f * noise(), side = (seed_ & 0x10000u) ? 1.0f : -1.0f;
            Cell* m = make(key(x + px * away * side, y + py * away * side, z));
            if (m) m->marbles = to(from(m->marbles) + (1.0f - from(m->marbles)) * 0.10f * fminf(each, 1.5f) * (1.0f - from(m->rubber)));
        }
    }
    int used() const { return used_; }

private:
    static constexpr float kSide = 0.5f;
    static constexpr uint32_t kRoom = 1u << 20;                          // 8 MB; the Nordschleife, driven on 10 m of its width, takes a third
    struct Cell { uint32_t key = 0; uint16_t rubber = 0, marbles = 0; };

    static float from(uint16_t v) { return v / 65535.0f; }
    static uint16_t to(float v) { return (uint16_t)(fminf(fmaxf(v, 0.0f), 1.0f) * 65535.0f); }
    // 14 bits across, 14 along, 4 for the height in steps of 5 m (a bridge over the road under it). Two places 8 km apart are one: no track is that wide.
    static uint32_t key(float x, float y, float z)
    {
        const uint32_t ix = (uint32_t)(int32_t)floorf(x / kSide) & 0x3FFFu, iy = (uint32_t)(int32_t)floorf(y / kSide) & 0x3FFFu;
        const uint32_t iz = (uint32_t)(int32_t)floorf(z / 5.0f) & 0xFu;
        const uint32_t k = ix | iy << 14 | iz << 28;
        return k ? k : 1u;
    }
    static uint32_t mix(uint32_t k) { k ^= k >> 15; k *= 0x2C1B3C6Du; k ^= k >> 12; k *= 0x297A2D39u; return k ^ k >> 15; }
    const Cell* find(uint32_t k) const
    {
        if (cells_.empty()) return nullptr;
        for (uint32_t i = mix(k), n = 0; n < 64; i++, n++) {
            const Cell& c = cells_[i & (kRoom - 1)];
            if (c.key == k) return &c;
            if (!c.key) return nullptr;
        }
        return nullptr;
    }
    Cell* make(uint32_t k)
    {
        for (uint32_t i = mix(k), n = 0; n < 64; i++, n++) {
            Cell& c = cells_[i & (kRoom - 1)];
            if (c.key == k) return &c;
            if (!c.key) {
                if (used_ > (int)(kRoom / 4 * 3)) return nullptr;        // full: the road stays as it is
                used_++;
                c.key = k;
                return &c;
            }
        }
        return nullptr;
    }
    float noise() { seed_ = seed_ * 1664525u + 1013904223u; return (float)(seed_ >> 20) / 4096.0f; }

    std::vector<Cell> cells_;
    int used_ = 0;
    uint32_t seed_ = 1;
};

}  // namespace tyre
