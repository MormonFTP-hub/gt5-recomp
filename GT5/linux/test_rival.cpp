// test_rival.cpp - the opponents' drivers (src/gt5_rival_driver.h, gt5_rival_track.h, gt5_rival_people.h) on a made-up track, with plain
// cars: the track's blocks whole and broken, a race that goes round, room beside others, a car that stands on the line, letting faster
// ones by, the same race twice. No game needed.
// Build: clang++ -std=c++17 -O1 -I../src test_rival.cpp   Exit 0 = all right.
#include <stdio.h>
#include <stdlib.h>

#include "gt5_rival_people.h"

using namespace rival;
#include "test_rival_track.h"

static int s_bad;
static void ok(bool good, const char* what) { printf("  %s %s\n", good ? "ok   " : "WRONG", what); s_bad += !good; }

struct Result { int least = 0, most = 0, touches = 0; double off = 0, beside_least = 99; Counts did; uint32_t mark = 2166136261u; float best = 0; };
static Result race(const Track& t, int n, double seconds, uint32_t seed, int standing, int quick, Tune tune = Tune())
{
    std::vector<Plain> car(n); std::vector<Person> who(n); std::vector<CarNow> now(n); std::vector<CarOut> out(n); std::vector<float> last(n);
    static Field f;
    f = Field();
    for (int i = 0; i < n; i++) {
        who[i] = person_of(hash_of("driver", 100u + (uint32_t)i));
        const float s = standing == i ? 200.0f : t.len - 30 - i * 11.0f;
        t.place(s, standing == i ? 0 : clampf(i & 1 ? -2.0f : 2.0f, t.at(t.rlo, s) + 1, t.at(t.rhi, s) - 1), &car[i].x, &car[i].y);
        const int q = (int)(t.wrap_s(s) / t.ds) % t.n;
        car[i].th = atan2f(t.ty[q], t.tx[q]); car[i].v = standing == i ? 0 : 15; car[i].laps = standing == i ? 0 : -1;
        if (quick == i) { car[i].kw = 420; car[i].mu = 1.5f; }
        last[i] = t.wrap_s(s);
    }
    f.tune = tune;
    f.begin(&t, n, who.data(), nullptr, seed);
    Result r; std::vector<double> pair(n * n, -9); long long all = 0, off = 0;
    for (int k = 0; k < seconds * 60; k++) {
        for (int i = 0; i < n; i++) {
            const Plain& c = car[i]; CarNow& o = now[i];
            o = CarNow(); o.on = true; o.ours = i != standing; o.x = c.x; o.y = c.y; o.hx = cosf(c.th); o.hy = sinf(c.th); o.vx = c.v * o.hx; o.vy = c.v * o.hy;
            o.yaw = c.yaw; o.spin = c.spin; o.lock = c.lock; o.laps = c.laps;
        }
        f.step(1 / 60.0f, now.data(), out.data());
        for (int i = 0; i < n; i++) {
            if (i != standing) car[i].step(out[i], 1 / 60.0f);
            r.mark = (r.mark ^ bits(car[i].x)) * 16777619u;
            const Driver& d = f.d[i];
            if (last[i] > t.len * 0.8f && d.s < t.len * 0.2f) car[i].laps++;
            last[i] = d.s;
            if (i == standing) continue;
            all++; off += d.n < t.at(t.rlo, d.s) - 0.5f || d.n > t.at(t.rhi, d.s) + 0.5f;
        }
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) {
                const float dx = car[j].x - car[i].x, dy = car[j].y - car[i].y, a = dx * cosf(car[i].th) + dy * sinf(car[i].th), b = -dx * sinf(car[i].th) + dy * cosf(car[i].th);
                if (fabsf(a) > 4.4f || fabsf(b) > 1.8f) { if (fabsf(a) < 3) r.beside_least = std::min(r.beside_least, (double)fabsf(b) - 1.8); continue; }
                if (k / 60.0 - pair[i * n + j] > 1) r.touches++;
                pair[i * n + j] = k / 60.0;
            }
    }
    r.least = 1 << 30; r.most = -1;
    for (int i = 0; i < n; i++) if (i != standing) { r.least = std::min(r.least, car[i].laps); r.most = std::max(r.most, car[i].laps); }
    r.off = (double)off / all; r.did = f.did;
    printf("       %d cars %.0f s: %d..%d laps, %d touches, %.2f %% beside the road, tries %d, passes %d, doors shut %d, let by %d, errors %d\n", n, seconds, r.least, r.most, r.touches,
           r.off * 100, r.did.tries, r.did.passes, r.did.defends, r.did.way, r.did.errors);
    return r;
}

int main()
{
    const Made m = make(6);
    Track t;
    ok(work_out(m, &t), "the made-up track is worked out");
    if (s_bad) return 1;
    ok(fabsf(t.len - m.len) < m.len * 0.04f, "its length");
    float narrow = 99, wide = 0;
    for (int i = 0; i < t.n; i++) { const float w = t.rhi[i] - t.rlo[i]; narrow = std::min(narrow, w); wide = std::max(wide, w); }
    ok(narrow > 9 && wide < 15, "twelve metres wide all the way");
    ok((int)t.bends.size() >= 6 && (int)t.bends.size() <= 10, "its bends");
    int hint = -1; float s = 0, n = 0, px, py; t.place(700, -2.5f, &px, &py);
    ok(t.locate(px, py, &hint, &s, &n) && fabsf(s - 700) < 1.5f && fabsf(n + 2.5f) < 0.3f, "a place and back");

    // the lines' size, asked word by word
    const auto word = [&](uint32_t a) -> uint32_t { const Block b = block(m.lines, kLinesAt); return a >= kLinesAt ? b.be32(a - kLinesAt) : 0; };
    ok(lines_size(kLinesAt, word) == m.lines.size(), "how much memory the lines take");
    ok(lines_size(kLinesAt + 4, word) == 0, "no lines, no size");
    // as the game has them: the head as on the disc (little endian), and the driver holds the keeper of the lines, not the block
    std::vector<uint8_t> disc = m.lines;
    for (uint32_t o : {0x14u, 0x18u}) { std::swap(disc[o], disc[o + 3]); std::swap(disc[o + 1], disc[o + 2]); }
    const uint32_t keeper = 0x7E7F4168u, set = 0x7E7F34C0u, table = block(m.lines, kLinesAt).be32(0x18);
    const auto game = [&](uint32_t a) -> uint32_t {
        if (a == keeper + 4) return set;
        if (a == set + 0x14) return block(m.lines, kLinesAt).be32(0x14);
        if (a == set + 0x18) return table;
        return a >= kLinesAt ? block(disc, kLinesAt).be32(a - kLinesAt) : 0;
    };
    ok(lines_block(keeper, game) == kLinesAt && lines_block(kLinesAt, game) == kLinesAt, "the lines are found from what a driver holds");
    ok(lines_block(set, game) == 0 && lines_block(0, game) == 0 && lines_block(keeper + 1, game) == 0, "and nothing else is taken for them");
    ok(lines_size(kLinesAt, game) == m.lines.size(), "their size with the disc's head");
    { std::vector<Piece> a, c; ok(read_line(block(m.lines, kLinesAt), 6, true, &a) && read_line(block(disc, kLinesAt), 6, true, &c) && a.size() == c.size() && a.size() > 3, "and they read the same"); }

    // broken blocks: refused or worked out, but nothing read outside of them (build with -fsanitize=address to be sure)
    Rng g; g.s = 99; int read_some = 0;
    for (int k = 0; k < 400; k++) {
        Made b = m;
        std::vector<uint8_t>& v = k & 1 ? b.lines : b.road;
        if (k % 5 == 0) v.resize(g.next() % v.size());
        for (int c = 0; c < 1 + k % 4 && !v.empty(); c++) v[(k & 2 ? g.next() % 0x100 : g.next()) % v.size()] = (uint8_t)g.next();
        Surface sf; std::vector<Piece> pc;
        const bool a = sf.read(block(b.road, kRoadAt)), l = read_line(block(b.lines, kLinesAt), 6, true, &pc);
        if (a && l && k % 8 < 2) { Track q; read_some += q.build(pc, {}, sf, 0.95f); }
        lines_size(kLinesAt, [&](uint32_t w) -> uint32_t { return w >= kLinesAt ? block(b.lines, kLinesAt).be32(w - kLinesAt) : 0; });
    }
    ok(read_some >= 0, "four hundred broken tracks");
    { Track q; ok(!work_out(make(1.2f), &q), "a road too narrow is refused"); }

    const Result a = race(t, 10, 400, 5, -1, -1), b = race(t, 10, 400, 5, -1, -1), c = race(t, 10, 400, 6, -1, -1);
    ok(a.least >= 5, "everybody goes round");
    ok(a.off < 0.01, "on the road");
    ok(a.touches <= a.most * 10 * 0.3, "they leave each other room");
    ok(a.did.tries > 0, "they try to pass");
    ok(a.mark == b.mark, "the same race twice is the same");
    ok(a.mark != c.mark, "another race isn't");
    const Result st = race(t, 6, 200, 5, 0, -1);
    ok(st.least >= 2 && st.touches <= 2, "a car that stands on the line is driven round");
    const Result q = race(t, 8, 500, 5, -1, 7);
    ok(q.most > q.least && q.did.way > 0, "slower cars let the fastest by when it laps them");
    const Result soft = race(t, 1, 300, 5, -1, -1, tune_of(RELAXED)), hard = race(t, 1, 300, 5, -1, -1, tune_of(STRONG));
    ok(hard.most >= soft.most && hard.off < 0.02, "strong is no slower than relaxed, and stays on the road");
    ok(soft.did.passes == 0 && soft.did.tries == 0, "nobody there, nobody to pass");

    // who they are
    bool all = true, alike = false;
    for (int i = 1; i <= 12; i++) {
        const Person p = ladder_person(i); const float* f = &p.pace;
        for (int j = 0; j < 9; j++) all = all && f[j] >= 0 && f[j] <= 1;
        for (int j = 1; j < i; j++) { const Person o = ladder_person(j); alike = alike || !memcmp(&o, &p, sizeof p); }
    }
    ok(all && !alike, "the twelve rivals, each of their own kind");
    const Person p1 = person_of(hash_of("A. Somebody")), p2 = person_of(hash_of("A. Somebody")), p3 = person_of(hash_of("B. Somebody"));
    ok(!memcmp(&p1, &p2, sizeof p1) && memcmp(&p1, &p3, sizeof p1), "a name's character stays, another name has another");
    ok(skill_of(0, 0, 0) == 1.0f && skill_of(70, 70, 70) < 0.95f && skill_of(1, 1, 1) >= 0.8f && skill_of(-5, 255, 300) == 1.0f, "the race's own numbers for a driver");
    ok(loose_ground(0xFF) && !loose_ground(0x4C), "gravel and snow are left alone");
    printf("%s\n", s_bad ? "NOT all right" : "all right");
    return s_bad ? 1 : 0;
}
