// The ranked race's measuring (src/gt5_league.h) on a made-up track: every PC of a room has its own judge, sees the other cars a
// little late and in an order of its own, and hears the others' words; the reports are compared with what really happened.
// No game, no window. test_league --out FILE writes the reports of one race (league/test/game_reports.json for the service's tests).
#include "../src/gt5_league.h"
#include "../src/gt5_room.h"

#include <array>
#include <chrono>
#include <functional>
#include <random>

static int s_n, s_bad;
static void ok(bool yes, const std::string& what)
{
    s_n++;
    if (!yes) { s_bad++; printf("WRONG: %s\n", what.c_str()); }
}
static double num(const std::string& j, const std::string& key, size_t from = 0)
{
    const size_t at = j.find("\"" + key + "\":", from);
    return at == std::string::npos ? -1e9 : atof(j.c_str() + at + key.size() + 3 + (j[at + key.size() + 3] == '"' ? 1 : 0));
}

// ---- the track: a bent oval of about 2 km over a hill, one way round (or the other)
struct Track {
    std::vector<std::array<double, 4>> p;
    double len = 0;
    Track()
    {
        for (int i = 0; i <= 8000; i++) {
            const double a = 6.283185307179586 * i / 8000, x = 380 * cos(a) + 50 * cos(3 * a), y = 230 * sin(a) + 40 * sin(2 * a), z = 12 * sin(a);
            if (i) len += hypot(x - p.back()[0], y - p.back()[1]);
            p.push_back({x, y, z, len});
        }
    }
    void at(double s, double d, float* pos, float* way) const        // d: metres to the left of the middle
    {
        s = fmod(s, len); if (s < 0) s += len;
        size_t lo = 0, hi = p.size() - 1;
        while (hi - lo > 1) { const size_t m = (lo + hi) / 2; (p[m][3] <= s ? lo : hi) = m; }
        const double f = (s - p[lo][3]) / (p[hi][3] - p[lo][3]), dx = p[hi][0] - p[lo][0], dy = p[hi][1] - p[lo][1], l = hypot(dx, dy);
        way[0] = (float)(dx / l); way[1] = (float)(dy / l);
        pos[0] = (float)(p[lo][0] + dx * f - way[1] * d); pos[1] = (float)(p[lo][1] + dy * f + way[0] * d);
        pos[2] = (float)(p[lo][2] + (p[hi][2] - p[lo][2]) * f);
    }
} s_track;

struct Sim {                                     // a car: along the track and across it
    double s = 0, d = 0, v = 0, w = 0, clock = 0, total = 0;
    int lap = 0;
    uint32_t last = 0, best = 0;
    bool finished = false, quit = false;
    float turn = 0;                              // its nose against its way
    std::function<void(Sim&, double)> drive;     // sets v and w
};

struct Pc { league::Judge j; std::vector<int> order; int seat; std::deque<std::pair<double, std::pair<int, league::Word>>> post; bool off = false; };

struct World {
    std::vector<Sim> cars;
    std::vector<Pc> pcs;                         // one for each car
    double t = 100.0, late = 0.08, go = 0.0;     // how old the news of the others' cars is on a PC, which carries them on; when a scene begins
    bool carry = true;
    std::deque<std::vector<league::Car>> past;
    int laps = 3;
    std::mt19937 dice{7};
    bool bounce = true;
    std::function<int(int)> beside = [](int) { return 0; };
    int hits = 0;

    void room(int n, int laps_)
    {
        laps = laps_;
        cars.assign((size_t)n, Sim());
        pcs.assign((size_t)n, Pc());
        std::vector<int> seats;
        for (int i = 0; i < n; i++) seats.push_back(3 * i % 16 + 1);           // seats aren't the order of the grid
        for (int i = 0; i < n; i++) {
            Pc& p = pcs[(size_t)i];
            p.seat = seats[(size_t)i];
            for (int k = 0; k < n; k++) p.order.push_back(k);
            std::shuffle(p.order.begin(), p.order.end(), dice);
            std::string text = "race=261230-1900\r\nk=A\r\nseat=" + std::to_string(p.seat) + "\r\nhost=" + (i ? "0" : "1") + "\r\ntrack=r_made_up\r\nlaps=" + std::to_string(laps) +
                               "\r\npp=450\r\ntyre=3\r\nstart=rolling\r\ndamage=1\r\nat=1000000\r\nclock=-20\r\nuntil=9999999999\r\nseats=";
            for (int s : seats) text += std::to_string(s) + ",";
            p.j.start(league::read_race(text));
            cars[(size_t)i].s = -12.0 * i - 20;
            cars[(size_t)i].d = i % 2 ? 2.5 : -2.5;
        }
    }

    league::Car shown(const Sim& c) const
    {
        league::Car r;
        r.ok = !c.quit;
        float way[2];
        s_track.at(c.s, c.d, r.p, way);
        const float a = atan2f(way[1], way[0]) + (c.v > 1 ? (float)atan2(c.w, c.v) : 0.0f) + c.turn;
        r.f[0] = cosf(a); r.f[1] = sinf(a);
        r.lap = c.lap; r.last = c.last; r.best = c.best; r.finished = c.finished; r.total = c.finished ? (uint32_t)c.total : 0;
        return r;
    }

    void step()
    {
        const double dt = 1.0 / 60;
        t += dt;
        std::vector<bool> crash(cars.size());
        for (Sim& c : cars) {
            if (c.quit) c.v = c.w = 0; else if (t < go) { c.v = 42; c.w = 0; } else if (c.drive) c.drive(c, t);
            const double was = c.s;
            c.s += c.v * dt; c.d += c.w * dt;
            c.clock += dt * 1000;
            if (!c.finished && floor(c.s / s_track.len) > floor(was / s_track.len)) {
                const double over = (c.s - floor(c.s / s_track.len) * s_track.len) / std::max(c.v, 1.0) * 1000;
                if (c.lap >= 1) { c.last = (uint32_t)(c.clock - over); c.total += c.last; if (!c.best || c.last < c.best) c.best = c.last; }
                c.clock = over;
                if (c.lap >= laps) c.finished = true; else c.lap++;
            }
        }
        if (bounce)
            for (size_t a = 0; a < cars.size(); a++) for (size_t b = a + 1; b < cars.size(); b++) {   // bodies: they push each other apart
                Sim &x = cars[a], &y = cars[b];
                double ds = y.s - x.s, dd = y.d - x.d;
                ds -= s_track.len * floor(ds / s_track.len + 0.5);
                const double body = fabsf(sinf(x.turn)) + fabsf(sinf(y.turn)) > 0.5f ? 3.9 : 4.7;   // one that stands across the road is shorter along it
                if (fabs(ds) > body || fabs(dd) > 1.95) continue;
                if (body - fabs(ds) < 1.95 - fabs(dd)) {
                    const double c = (x.v - y.v) * (ds > 0 ? 1 : -1);
                    if (c > 0) { const double k = 0.6 * c * (ds > 0 ? 1 : -1); x.v -= k; y.v += k; hits += c > 1.5; }
                } else {
                    const double c = (x.w - y.w) * (dd > 0 ? 1 : -1);
                    if (c > 0) { const double k = 0.6 * c * (dd > 0 ? 1 : -1); x.w -= k; y.w += k; hits += c > 1.5; }
                }
            }
        std::vector<league::Car> now;
        for (const Sim& c : cars) now.push_back(shown(c));
        past.push_back(now);
        while (past.size() > 30) past.pop_front();
        // the running order, by the way so far
        std::vector<int> run;
        for (size_t i = 0; i < cars.size(); i++) run.push_back((int)i);
        std::sort(run.begin(), run.end(), [&](int a, int b) {
            const Sim &x = cars[(size_t)a], &y = cars[(size_t)b];
            if (x.finished != y.finished) return x.finished;
            return x.finished ? x.total < y.total : x.s > y.s;
        });
        for (size_t i = 0; i < pcs.size(); i++) {
            Pc& p = pcs[i];
            if (p.off) continue;
            const size_t n = cars.size();
            std::vector<league::Car> seen(n);
            std::vector<int> order(n);
            const size_t old = std::min(past.size() - 1, (size_t)(late * 60 + 0.5));
            int me = 0;
            for (size_t k = 0; k < n; k++) {
                const size_t c = (size_t)p.order[k];
                seen[k] = c == i ? now[c] : past[past.size() - 1 - old][c];
                if (c != i && carry && old && past.size() > old + 1) {
                    const league::Car& q = past[past.size() - 2 - old][c];
                    for (int x = 0; x < 3; x++) seen[k].p[x] += (seen[k].p[x] - q.p[x]) * (float)old;
                }
                if (c == i) me = (int)k;
                for (size_t q = 0; q < n; q++) if (run[q] == (int)c) order[q] = (int)k;
            }
            league::In in;
            in.t = t; in.race_ms = (long long)(t * 1000); in.n = (int)n; in.me = me; in.laps = laps; in.car = seen.data(); in.order = order.data();
            in.lap_ms = (uint32_t)cars[i].clock; in.course = 41ull << 32 | 77; in.car_code = 1234567; in.beside = beside((int)i);
            in.brake = 0.25f; in.throttle = 0.5f;
            p.j.update(in);
            if ((int)(t * 60) % 12 == (int)i % 12) {
                league::Word w;
                if (p.j.word(w)) for (size_t k = 0; k < pcs.size(); k++) if (k != i) {
                    room::Out o; o.head(room::STATE); league::put_word(o, w);
                    room::In r(o.b, o.n); r.type();
                    league::Word got;
                    ok(o.ok && league::get_word(r, got) && got.seat == w.seat, "a word is read as it was written");
                    s_n--;
                    pcs[k].post.push_back({t + 0.06, {(int)i, got}});
                }
            }
            while (!p.post.empty() && p.post.front().first <= t) { p.j.heard(p.post.front().second.second, t); p.post.pop_front(); }
        }
    }
    void run(double seconds) { for (int i = 0; i < seconds * 60; i++) step(); }
    void idle(double seconds) { for (int i = 0; i < seconds * 10; i++) { t += 0.1; for (Pc& p : pcs) if (!p.off) p.j.idle(t); } }
};

// A plain driver: its own pace, its own line, slower in the bends.
static std::function<void(Sim&, double)> plain(double pace, double line)
{
    return [pace, line](Sim& c, double) { c.v += (pace * (1 + 0.15 * sin(6.283185 * 3 * c.s / s_track.len)) - c.v) * 0.05; c.w += ((line - c.d) * 0.8 - c.w) * 0.1; };
}

static std::string line_of(const std::string& report, int seat)
{
    const size_t a = report.find("{\"s\":" + std::to_string(seat) + ",");
    return a == std::string::npos ? "" : report.substr(a, report.find('}', a) - a);
}

static void whole_race(const char* out)
{
    World w;
    w.room(6, 3);
    const double pace[6] = {48, 47.2, 49.5, 46.5, 48.6, 44};
    for (int i = 0; i < 6; i++) w.cars[(size_t)i].drive = plain(pace[i], i % 2 ? 3.5 : -3.5);
    w.bounce = false;
    // cars 0 and 1 touch once in the second lap: 1 comes across from its own line
    w.run(45);
    double s1 = w.cars[1].s;
    Sim& a = w.cars[0];
    Sim& b = w.cars[1];
    (void)s1;
    b.drive = [&](Sim& c, double) { c.v += (a.v + (a.s - c.s) * 1.2 - c.v) * 0.2; c.w = (3.5 - c.d) * 0.5; };        // comes alongside
    a.drive = [](Sim& c, double) { c.v = 46; c.w = (-1.0 - c.d) * 0.8; };
    w.run(12);
    w.bounce = true;
    b.drive = [&](Sim& c, double) { c.v = a.v; if (w.hits == 0) c.w = -4.6; else c.w *= 0.9; };
    a.drive = [](Sim& c, double) { c.v = 46; c.w *= 0.9; };
    w.run(2);
    ok(w.hits == 1, "one contact was made: " + std::to_string(w.hits));
    w.bounce = false;
    a.drive = plain(pace[0], -3.5); b.drive = plain(pace[1], 3.5);
    w.run(140);
    std::vector<int> want;
    for (int i = 0; i < 6; i++) want.push_back(i);
    std::sort(want.begin(), want.end(), [&](int x, int y) { return w.cars[(size_t)x].total < w.cars[(size_t)y].total; });
    for (int i = 0; i < 6; i++) {
        const std::string r = w.pcs[(size_t)i].j.report();
        ok(!r.empty(), "a report from every PC");
        for (int k = 0; k < 6; k++) {
            const std::string l = line_of(r, w.pcs[(size_t)want[(size_t)k]].seat);
            const Sim& c = w.cars[(size_t)want[(size_t)k]];
            ok(num(l, "pos") == k + 1 && num(l, "ms") == (double)(uint32_t)c.total && num(l, "best") == c.best && num(l, "out") == 0 && num(l, "laps") == 3, "place, times and laps of every seat: " + l);
            ok(num(l, "near") > 0.5 && num(l, "near") < 6.6, "metres in company: " + l);
        }
        ok(num(r, "changed") == 0 && num(r, "off") == 0 && num(r, "wrong") == 0 && num(r, "grip") == 100, "nothing out of order: " + r.substr(r.find("\"mine\"")));
        const auto& h = w.pcs[(size_t)i].j.hits();
        ok(h.size() == (i < 2 ? 1u : 0u), "the contact is known to those two only: " + std::to_string(i) + " " + std::to_string(h.size()));
        if (i < 2 && h.size() == 1) {
            ok(fabs(h[0].v - 4.6) < 0.8 && h[0].clip.size() == 8 + 121 * 16, "how hard: " + std::to_string(h[0].v));
            ok(i ? h[0].share > 0.75f : h[0].share < 0.25f, "whose doing: " + std::to_string(i) + " " + std::to_string(h[0].share));
            ok(num(r, "with") == w.pcs[(size_t)(1 - i)].seat, "with whom");
        }
        ok(r.size() < 200000, "small enough");
    }
    if (out) {
        FILE* f = fopen(out, "wb");
        fprintf(f, "{\"seats\":[");
        for (int i = 0; i < 6; i++) fprintf(f, "%s%d", i ? "," : "", w.pcs[(size_t)i].seat);
        fprintf(f, "],\"order\":[");
        for (int i = 0; i < 6; i++) fprintf(f, "%s%d", i ? "," : "", w.pcs[(size_t)want[(size_t)i]].seat);
        fprintf(f, "],\"reports\":{");
        for (int i = 0; i < 6; i++) fprintf(f, "%s\n\"%d\":%s", i ? "," : "", w.pcs[(size_t)i].seat, w.pcs[(size_t)i].j.report().c_str());
        fprintf(f, "}}\n");
        fclose(f);
    }
}

// Two cars, three laps driven so that the way is known; then something happens. set(a, b, w) starts it, share: car 0's own.
struct Case { const char* what; double lo, hi, v; std::function<void(World&, Sim&, Sim&)> set; bool known; };

static void contacts()
{
    const Case cases[] = {
        {"from behind on the straight", 0.8, 0.96, 6, [](World& w, Sim& a, Sim& b) {
            b.s = a.s + 15; b.d = a.d = 0; a.v = 46; b.v = 40;
            a.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 46; c.w = 0; }; b.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 40; c.w = 0; }; }, true},
        {"hit from behind", 0.04, 0.2, 7, [](World& w, Sim& a, Sim& b) {
            b.s = a.s - 15; b.d = a.d = 0;
            a.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 40; c.w = 0; }; b.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 47; c.w = 0; }; }, true},
        {"the other one moves over right in front", 0.1, 0.55, 5, [](World& w, Sim& a, Sim& b) {
            b.s = a.s + 10.5; a.d = 0; b.d = 3.2;
            a.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 45; c.w = 0; }; b.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 40; c.w = c.d > 0.3 ? -3.0 : 0; }; }, true},
        {"this one moves over right in front", 0.45, 0.9, 5, [](World& w, Sim& a, Sim& b) {
            b.s = a.s - 10.5; b.d = 0; a.d = 3.2;
            b.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 45; c.w = 0; }; a.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 40; c.w = c.d > 0.3 ? -3.0 : 0; }; }, true},
        {"this one leans over from beside", 0.75, 0.96, 3, [](World& w, Sim& a, Sim& b) {
            b.s = a.s + 0.5; b.d = 2; a.d = -2;
            a.drive = [&w](Sim& c, double) { c.v = 42; if (!w.hits) c.w = 3; else c.w *= 0.9; }; b.drive = [&w](Sim& c, double) { c.v = 42; if (!w.hits) c.w = 0; else c.w *= 0.9; }; }, true},
        {"the other one leans over", 0.04, 0.25, 3, [](World& w, Sim& a, Sim& b) {
            b.s = a.s + 0.5; b.d = 2; a.d = -2;
            b.drive = [&w](Sim& c, double) { c.v = 42; if (!w.hits) c.w = -3; else c.w *= 0.9; }; a.drive = [&w](Sim& c, double) { c.v = 42; if (!w.hits) c.w = 0; else c.w *= 0.9; }; }, true},
        {"both move together", 0.35, 0.65, 3.2, [](World& w, Sim& a, Sim& b) {
            b.s = a.s + 0.5; b.d = 2.5; a.d = -2.5;
            b.drive = [&w](Sim& c, double) { c.v = 42; if (!w.hits) c.w = -1.6; else c.w *= 0.9; }; a.drive = [&w](Sim& c, double) { c.v = 42; if (!w.hits) c.w = 1.6; else c.w *= 0.9; }; }, true},
        {"a car that stands across the road", 0.3, 0.55, 30, [](World& w, Sim& a, Sim& b) {
            b.s = a.s + 60; b.d = a.d = 0; b.turn = 1.3f;
            a.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 30; c.w = 0; }; b.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 0; c.w = 0; }; }, true},
        {"one that comes the wrong way", 0.04, 0.06, 55, [](World& w, Sim& a, Sim& b) {
            b.s = a.s + 120; b.d = a.d = 0; b.turn = 3.14159f;
            a.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 35; c.w = 0; }; b.drive = [&w](Sim& c, double) { if (!w.hits) c.v = -20; c.w = 0; }; }, true},
        {"from behind in the first lap, the way not known yet", 0.8, 0.96, 6, [](World& w, Sim& a, Sim& b) {
            b.s = a.s + 15; b.d = a.d = 0;
            a.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 46; c.w = 0; }; b.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 40; c.w = 0; }; }, false},
    };
    for (const Case& c : cases) for (double where : {0.02, 0.27, 0.55, 0.8}) {
        World w;
        w.room(2, 9);
        w.late = 0.05;
        w.bounce = false;
        w.cars[0].drive = plain(45, -3); w.cars[1].drive = plain(45.5, 3);
        w.run(c.known ? 100 : 3);
        while (fmod(w.cars[0].s / s_track.len + 1, 1.0) < where || fmod(w.cars[0].s / s_track.len + 1, 1.0) > where + 0.05) w.step();
        w.bounce = true;
        w.go = w.t + 2.6;                                                             // side by side for a while first
        c.set(w, w.cars[0], w.cars[1]);
        for (Sim* q : {&w.cars[0], &w.cars[1]}) q->lap = std::max(1, (int)floor(q->s / s_track.len) + 1);
        w.run(9.5);
        const std::string name = std::string(c.what) + " at " + std::to_string(where).substr(0, 4);
        const auto &h = w.pcs[0].j.hits(), &g = w.pcs[1].j.hits();
        ok(w.hits >= 1 && h.size() == 1 && g.size() == 1, name + ": one contact on both PCs, " + std::to_string(h.size()) + " and " + std::to_string(g.size()) + " (made " + std::to_string(w.hits) + ")");
        if (h.size() != 1 || g.size() != 1) continue;
        ok(h[0].share >= c.lo && h[0].share <= c.hi, name + ": this one's share " + std::to_string(h[0].share));
        ok(1 - g[0].share >= c.lo - 0.12 && 1 - g[0].share <= c.hi + 0.12, name + ": as the other PC saw it " + std::to_string(1 - g[0].share));
        ok(fabs(h[0].v - c.v) < 0.25 * c.v + 0.6 && fabs(g[0].v - c.v) < 0.25 * c.v + 0.6, name + ": how hard " + std::to_string(h[0].v) + " " + std::to_string(g[0].v));
        ok((h[0].v >= league::kHard) == (h[0].clip.size() == 8 + 121 * 16), name + ": a clip for a hard one " + std::to_string(h[0].clip.size()));
    }
}

static void nothing_happens()
{
    // door to door for a lap and more, 2.2 m apart from middle to middle, and then rubbing: no points in it
    World w;
    w.room(2, 9);
    w.cars[0].drive = plain(45, -3); w.cars[1].drive = plain(45.5, 3);
    w.run(100);
    w.cars[1].s = w.cars[0].s + 1; w.cars[0].d = -1.1; w.cars[1].d = 1.1;
    for (Sim* q : {&w.cars[0], &w.cars[1]}) { q->lap = std::max(1, (int)floor(q->s / s_track.len) + 1); q->drive = [](Sim& c, double t) { c.v = 44; c.w = 0.25 * sin(3 * t); }; }
    w.run(50);
    w.cars[1].drive = [](Sim& c, double t) { c.v = 44; c.w = -0.4 * (sin(2 * t) > 0); };
    w.run(20);
    ok(w.pcs[0].j.hits().empty() && w.pcs[1].j.hits().empty(), "racing side by side is no contact: " + std::to_string(w.pcs[0].j.hits().size()));
}

static void company()
{
    // three race, one drives round slowly and is lapped: the slow one's metres don't count
    World w;
    w.room(4, 4);
    w.bounce = false;
    const double pace[4] = {48, 47.6, 47.9, 30};
    for (int i = 0; i < 4; i++) w.cars[(size_t)i].drive = plain(pace[i], i * 2.5 - 4);
    w.run(290);
    const std::string r = w.pcs[0].j.report();
    ok(!r.empty(), "a report with a slow car");
    ok(num(line_of(r, w.pcs[0].seat), "near") > 5.0, "a racing car's company: " + line_of(r, w.pcs[0].seat));
    ok(num(line_of(r, w.pcs[3].seat), "near") < 0.05, "none for the slow one: " + line_of(r, w.pcs[3].seat));
}

static void leaving()
{
    // one car's PC goes in the second lap, one stops and never finishes: the others' reports say so, and time runs out
    World w;
    w.room(4, 3);
    w.bounce = false;
    for (int i = 0; i < 4; i++) w.cars[(size_t)i].drive = plain(48 - i, i * 2.5 - 4);
    w.run(60);
    w.cars[2].quit = true; w.pcs[2].off = true;
    w.cars[3].drive = [](Sim& c, double) { c.v *= 0.97; c.w = 0; };
    w.run(120);
    ok(w.pcs[0].j.state() == league::Judge::DRIVING, "waits for the one that still drives");
    w.idle(9);
    for (int i : {0, 1, 3}) {
        const std::string r = w.pcs[(size_t)i].j.report();
        ok(!r.empty(), "a report when time ran out");
        ok(num(line_of(r, w.pcs[0].seat), "pos") == 1 && num(line_of(r, w.pcs[1].seat), "pos") == 2, "the two who finished");
        ok(num(line_of(r, w.pcs[2].seat), "out") == 1 && num(line_of(r, w.pcs[3].seat), "out") == 1, "the two who didn't: " + r.substr(0, 400));
    }
}

static void again()
{
    // the race is started again after a minute (nobody had finished), then driven; what happened before doesn't count
    World w;
    w.room(3, 2);
    for (int i = 0; i < 3; i++) w.cars[(size_t)i].drive = plain(48 - i, 0);           // in one line: they run into each other
    w.cars[1].drive = plain(56, 0);
    w.run(50);
    ok(w.pcs[1].j.hits().size() + w.pcs[0].j.hits().size() > 0, "a contact before the new start");
    w.bounce = false;
    for (int i = 0; i < 3; i++) { Sim s; s.s = -12.0 * i - 20; s.d = i * 3 - 3; s.drive = plain(48 - i, i * 3 - 3); w.cars[(size_t)i] = s; }
    w.run(110);
    for (Pc& p : w.pcs) {
        ok(p.j.state() == league::Judge::DONE && p.j.hits().empty(), "only the race that was finished counts");
        ok(num(line_of(p.j.report(), w.pcs[0].seat), "ms") == (double)(uint32_t)w.cars[0].total, "its time");
    }
    const std::string first = w.pcs[0].j.report();
    for (int i = 0; i < 3; i++) { Sim s; s.s = -12.0 * i - 20; s.d = i * 3 - 3; s.drive = plain(40 + i, i * 3 - 3); w.cars[(size_t)i] = s; }
    w.run(120);
    ok(w.pcs[0].j.report() == first, "a second race in the same room changes nothing");
}

static void beside_the_road()
{
    World w;
    w.room(2, 9);
    w.bounce = false;
    w.cars[0].drive = plain(45, -3); w.cars[1].drive = plain(45.5, 3);
    double from = 1e9, to = 0;
    w.beside = [&](int i) { return i == 0 && w.t > from && w.t < to ? 4 : 0; };
    w.run(110);
    from = w.t; to = w.t + 0.1; w.run(6);                                             // a tenth of a second: nothing
    ok(w.pcs[0].j.off() == 0, "a moment beside the road isn't counted");
    for (int i = 0; i < 3; i++) { from = w.t; to = w.t + 1; w.run(6); }
    ok(w.pcs[0].j.off() == 3 && w.pcs[1].j.off() == 0, "three times beside the road: " + std::to_string(w.pcs[0].j.off()));
    ok(w.pcs[0].j.wrong() == 0, "not the wrong way");
    w.cars[0].drive = [](Sim& c, double) { c.v = -20; c.w = 0; c.turn = 3.14159f; };
    w.run(5);
    ok(w.pcs[0].j.wrong() == 1, "once the wrong way: " + std::to_string(w.pcs[0].j.wrong()));
}

static void files()
{
    const std::string t = "\xEF\xBB\xBFrace=261230-1900\nk=B\nseat=16\nhost=1\ntrack=r_tsukuba\nlaps=9\npp=400\ntyre=2\nstart=grid\ndamage=0\nat=5\nclock=-7\nuntil=9\nseats=1,16,x";
    const league::Race r = league::read_race(t);
    ok(r.ok && r.id == "261230-1900" && r.k == "B" && r.seat == 16 && r.host && !r.rolling && r.laps == 9 && r.clock == -7 && r.seats.size() == 2, "race.txt is read");
    ok(!league::read_race("").ok && !league::read_race("race=1\nseat=1").ok, "an empty one isn't a race");
    ok(!league::read_race(t + "\ntrack=\"/><x").ok, "a label with quotes isn't one");
    const std::string x = league::room_xml(r);
    ok(x.size() == league::kRoomFile, "the room's file has its size");
    for (const char* s : {"<course_code label=\"r_tsukuba\" />", "<race_limit_laps value=\"9\" />", "<limit_pp value=\"400\" />", "<limit_tire_f value=\"2\" />", "<start_type value=\"GRID\" />", "<room_type value=\"PRIVATE_LOUNGE\" />"})
        ok(x.find(s) != std::string::npos, std::string("in the room's file: ") + s);
    // every tag that is opened is closed
    std::vector<std::string> open;
    bool good = true;
    for (size_t i = x.find("<xml>"); i != std::string::npos; i = x.find('<', i + 1)) {
        const std::string tag = x.substr(i + 1, x.find('>', i) - i - 1);
        if (tag[0] == '/') { good = good && !open.empty() && open.back() == tag.substr(1); if (!open.empty()) open.pop_back(); }
        else if (tag.back() != '/') open.push_back(tag.substr(0, tag.find(' ')));
    }
    ok(good && open.empty(), "the room's file is whole");
    // what comes from another PC
    std::mt19937 d(3);
    int took = 0;
    for (int i = 0; i < 20000; i++) {
        uint8_t b[64];
        const int n = (int)(d() % 64);
        for (int k = 0; k < n; k++) b[k] = (uint8_t)d();
        room::In in(b, n);
        league::Word w;
        if (league::get_word(in, w)) { took++; ok(isfinite(w.p[0]) && w.seat >= 1 && w.seat <= 16, "a word of noise is in bounds"); s_n--; }
    }
    ok(took < 100, "noise is no word");
}

static void late_news()
{
    // a game that shows the others where they were, not where they are: whoever is hit sees it late or not at all; the one who hits does
    World w;
    w.room(2, 9);
    w.late = 0.1; w.carry = false; w.bounce = false;
    w.cars[0].drive = plain(45, -3); w.cars[1].drive = plain(45.5, 3);
    w.run(100);
    w.bounce = true; w.go = w.t + 2.6;
    Sim &a = w.cars[0], &b = w.cars[1];
    b.s = a.s + 15; a.d = b.d = 0; b.lap = a.lap;
    a.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 48; c.w = 0; };
    b.drive = [&w](Sim& c, double) { if (!w.hits) c.v = 40; c.w = 0; };
    w.run(9);
    ok(w.hits >= 1 && w.pcs[0].j.hits().size() <= 1 && w.pcs[1].j.hits().size() <= 1, "with old news: at most one contact each, " + std::to_string(w.pcs[0].j.hits().size()) + " and " + std::to_string(w.pcs[1].j.hits().size()));
    for (const auto& h : w.pcs[0].j.hits()) ok(h.share > 0.6f, "the one from behind knows it: " + std::to_string(h.share));
    for (const auto& h : w.pcs[1].j.hits()) ok(h.share < 0.4f, "the one in front too: " + std::to_string(h.share));
}

static void cost()
{
    // sixteen cars in one pack: what an update takes on the race's thread
    league::Judge j;
    j.start(league::read_race("race=1\nk=A\nseat=1\ntrack=x\nlaps=5\nat=1\nuntil=9\nseats=1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16"));
    double all = 0, most = 0;
    const int n = 12000;
    for (int k = 0; k < n; k++) {
        league::Car c[16];
        int order[16];
        for (int i = 0; i < 16; i++) {
            float way[2];
            s_track.at(k * 0.8 - i * 5.5, i % 2 ? 1.5 : -1.5, c[i].p, way);
            c[i].ok = true; c[i].f[0] = way[0]; c[i].f[1] = way[1]; c[i].lap = 1 + k / 2600; order[i] = i;
        }
        league::In in;
        in.t = 10 + k / 60.0; in.n = 16; in.me = 7; in.laps = 5; in.car = c; in.order = order; in.lap_ms = (uint32_t)(k % 2600 * 16);
        const auto a = std::chrono::steady_clock::now();
        j.update(in);
        const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count();
        all += us; most = std::max(most, us);
    }
    printf("an update with 16 cars: %.1f us in the middle, %.0f at most\n", all / n, most);
    ok(all / n < 100, "cheap enough for the race's thread");
}

int main(int argc, char** argv)
{
    files();
    whole_race(argc == 3 && !strcmp(argv[1], "--out") ? argv[2] : nullptr);
    contacts();
    late_news();
    nothing_happens();
    company();
    leaving();
    again();
    beside_the_road();
    cost();
    printf("%d checks, %d wrong\n", s_n, s_bad);
    return s_bad ? 1 : 0;
}
