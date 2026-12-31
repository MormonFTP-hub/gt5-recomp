// test_rival_track.h - a made-up track in the blocks the game keeps one in, and a plain car, for test_rival.cpp and test_rewind_parts.cpp.
// Before it: gt5_rival_people.h and using namespace rival.
#pragma once

// ---- a track as the game has it in memory --------------------------------------------------------------------------------------------
const uint32_t kRoadAt = 0x30001000, kLinesAt = 0x31002000;
struct Made { std::vector<uint8_t> road, lines; float len = 0; };
static void be(std::vector<uint8_t>& v, size_t o, uint32_t w) { if (v.size() < o + 4) v.resize(o + 4); v[o] = (uint8_t)(w >> 24); v[o + 1] = (uint8_t)(w >> 16); v[o + 2] = (uint8_t)(w >> 8); v[o + 3] = (uint8_t)w; }
static void le(std::vector<uint8_t>& v, size_t o, uint32_t w) { be(v, o, w << 24 | (w & 0xFF00) << 8 | (w >> 8 & 0xFF00) | w >> 24); }
static uint32_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }

static Made make(float half_width)
{
    struct Leg { float go, r, deg; };                    // straight on, or round: degrees to the left (r > 0) or the right
    const Leg half[] = {{320, 0, 0}, {0, 60, 90}, {130, 0, 0}, {0, -40, 60}, {90, 0, 0}, {0, 45, 120}, {160, 0, 0}, {0, 90, 30}};
    Made m;
    std::vector<Piece> pc;
    float x = 0, y = 0, th = 0;
    std::vector<float> px, py, pt;
    for (int twice = 0; twice < 2; twice++)              // half a turn, twice: it closes
        for (const Leg& g : half) {
            pc.push_back(Piece{x, y, g.r, th});
            const float l = g.r != 0 ? fabsf(g.r) * g.deg * kPi / 180 : g.go;
            for (float s = 0; s < l; s += 4) {
                const float a = g.r != 0 ? th + s / g.r : th;
                px.push_back(g.r != 0 ? x + g.r * (sinf(a) - sinf(th)) : x + s * cosf(th));
                py.push_back(g.r != 0 ? y - g.r * (cosf(a) - cosf(th)) : y + s * sinf(th));
                pt.push_back(a);
            }
            m.len += l;
            if (g.r != 0) { const float a = th + l / g.r; x += g.r * (sinf(a) - sinf(th)); y -= g.r * (cosf(a) - cosf(th)); th = a; }
            else { x += l * cosf(th); y += l * sinf(th); }
        }
    // the road: a strip with grass on both sides of it, everything at 5 m
    const float across[4] = {-half_width - 8, -half_width, half_width, half_width + 8};
    const uint32_t n = (uint32_t)px.size(), pv = 0x100, pf = pv + n * 4 * 12;
    be(m.road, 0, 0x35574E52); be(m.road, 0x14, bits(m.len)); be(m.road, 0x7C, n * 4); be(m.road, 0x80, kRoadAt + pv); be(m.road, 0x84, n * 6); be(m.road, 0x88, kRoadAt + pf);
    for (uint32_t i = 0; i < n; i++)
        for (uint32_t q = 0; q < 4; q++) {
            const uint32_t o = pv + (i * 4 + q) * 12;
            be(m.road, o, bits(px[i] - sinf(pt[i]) * across[q])); be(m.road, o + 4, bits(5.0f)); be(m.road, o + 8, bits(-(py[i] + cosf(pt[i]) * across[q])));
        }
    uint32_t f = pf;
    for (uint32_t i = 0; i < n; i++)
        for (uint32_t q = 0; q < 3; q++) {
            const uint32_t a = i * 4 + q, b = a + 1, c = (i + 1) % n * 4 + q, d = c + 1, kind = q == 1 ? 1 : 9;
            be(m.road, f, a << 8 | kind); be(m.road, f + 4, b << 8); be(m.road, f + 8, c << 8); be(m.road, f + 12, 0); f += 16;
            be(m.road, f, b << 8 | kind); be(m.road, f + 4, d << 8); be(m.road, f + 8, c << 8); be(m.road, f + 12, 0); f += 16;
        }
    be(m.road, 8, (uint32_t)m.road.size());
    // the lines: eight places, the seventh is ours
    be(m.lines, 0, 0x41444C4E); be(m.lines, 0x14, 8); be(m.lines, 0x18, kLinesAt + 0x40);
    m.lines.resize(0x80);
    le(m.lines, 0x40 + 4 * 6, kLinesAt + 0x80); le(m.lines, 0x80, (uint32_t)pc.size());
    m.lines.resize(0x80 + 0x40 + 64 * pc.size());
    for (size_t i = 0; i < pc.size(); i++) {
        const size_t o = 0xC0 + 64 * i;
        le(m.lines, o, pc[i].r > 0 ? 1 : pc[i].r < 0 ? 2 : 0); le(m.lines, o + 4, bits(pc[i].x)); le(m.lines, o + 8, bits(pc[i].y));
        le(m.lines, o + 0x18, bits(pc[i].r)); le(m.lines, o + 0x24, bits(pc[i].dir - kPi / 2));
    }
    return m;
}
static Block block(const std::vector<uint8_t>& v, uint32_t at) { Block b; b.p = v.data(); b.size = (uint32_t)v.size(); b.base = at; return b; }
static bool work_out(const Made& m, Track* t)
{
    Surface sf; std::vector<Piece> pc;
    return sf.read(block(m.road, kRoadAt)) && read_line(block(m.lines, kLinesAt), 6, true, &pc) && t->build(pc, {}, sf, 0.95f) && t->usable();
}

// ---- a plain car: turns as it is steered until the tyres have enough, pulls and stops ------------------------------------------------
struct Plain {
    float x = 0, y = 0, th = 0, v = 0, yaw = 0, spin = 0, lock = 0, mu = 1.1f, kw = 220;
    int laps = 0;
    void step(const CarOut& o, float dt)
    {
        const float g = mu * kG;
        const float pull = std::min(kw * 1000 / 1250 / std::max(v, 8.0f), 0.8f * g) * o.throttle, stop = o.brake * 13.0f;
        const float want = v * o.steer / (2.6f + 0.0022f * v * v), side = clampf(want * v, -g, g);
        const float left = sqrtf(std::max(0.05f, 1 - side * side / (g * g))) * g;
        lock = stop > left ? std::min(1.0f, 0.1f + (stop - left) / g) : 0.08f * stop / left;
        spin = pull > left ? 0.2f : 0.08f * pull / left;
        const float a = std::min(pull, left) - std::min(stop, left) - 0.00045f * v * v;
        v = std::max(0.0f, v + a * dt);
        yaw += ((v > 0.5f ? side / v : 0) - yaw) * std::min(1.0f, dt * 12);
        th = wrap_angle(th + yaw * dt);
        x += v * cosf(th) * dt; y += v * sinf(th) * dt;
    }
};
