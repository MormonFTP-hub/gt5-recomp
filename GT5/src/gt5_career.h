// gt5_career.h -- the career races (gt5_career.cpp): which race is next, what a race's mark says, when a race began and how it
// ended. No game and no files in here, so the test runs it as it is; scripts\career_race.py reads the same log by the same rules.
#pragma once

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

namespace career {

// SEASON: the races of a career with a calendar, a table and lent cars (scripts\career_season.py). CUP: a championship of one's own.
// LICENCE: tests of one's own with medals (scripts\career_licence.py): all of them stand in the list, in any order, as often as one likes.
enum Kind { NONE = 0, RIVALS, RUN, TRAFFIC, SEASON, CUP, LICENCE, KINDS };
inline bool is_season(int kind) { return kind == SEASON || kind == CUP; }
inline const char* name_of(int kind)
{
    static const char* const n[KINDS] = {"", "rivals", "run", "traffic", "season", "cup", "licence"};
    return kind > 0 && kind < KINDS ? n[kind] : "";
}
inline int kind_of(const std::string& s)
{
    for (int k = 1; k < KINDS; k++) if (s == name_of(k)) return k;
    return NONE;
}

// A race made here carries its mark in the times of its weather: how long the four points of it take (weather_total_sec) and when the
// two in the middle are due (weather_rate_sec1, _sec2). All four say "dry", so the times change nothing. (The number for random weather
// would be simpler, but the scripts of 2.11 draw a new one before a race.)
// The game keeps a time as eight bits and four for how often they are doubled, so only numbers made that way stay as they are:
//   sec1   128 + step
//   sec2  (128 + the lower seven bits of the ladder's number) * 4
//   total (128 + 32 * kind + its upper five) * 8
// Three kinds fit into that, and one more with a 0 for its kind: SEASON and CUP share it. They have 31 races at most, so their step has two
// bits to spare: 32 = a CUP, 64 = the practice for that race (alone on the track, not written down).
// TRAFFIC has one race: with 64 in its step it is a LICENCE's test.
// (total 1024 to 1279 with sec2 from 512 on: no race of the game's own has such times, the longest of them are 180 s.)
struct Mark { int kind = NONE, gen = 0, step = 0; bool practice = false; };
struct Times { int total = 0, sec1 = 0, sec2 = 0; };
inline Times pack(const Mark& m)
{
    const bool season = is_season(m.kind);
    const int step = season ? (m.step & 31) | (m.kind == CUP ? 32 : 0) | (m.practice ? 64 : 0) : m.kind == LICENCE ? (m.step & 63) | 64 : m.step & 127;
    return {(128 + 32 * (season ? 0 : m.kind == LICENCE ? TRAFFIC : m.kind) + (m.gen >> 7 & 31)) * 8, 128 + step, (128 + (m.gen & 127)) * 4};
}
inline uint32_t key(const Mark& m) { return (uint32_t)m.kind << 20 | (uint32_t)(m.gen & 0xFFF) << 8 | (m.practice ? 128u : 0u) | (uint32_t)m.step; }

// The eight bytes the game makes of a race's weather (+0xA8 of its parameters): how many points, the three times, then six bits a point.
const uint32_t kTimesMask[2] = {0xFFFFFFFFu, 0xFF000000u};
inline bool unpack(uint32_t a, uint32_t b, Mark* m)
{
    const int total = (int)(a >> 16 & 0xFF), sec1 = (int)(a >> 4 & 0xFF), sec2 = (int)(b >> 24);
    m->kind = (total - 128) / 32; m->gen = (total & 31) << 7 | (sec2 & 127); m->step = sec1 - 128; m->practice = false;
    if (a >> 24 != 0x43 || (a >> 12 & 15) != 0 || (a & 15) != 2 || total < 128 || sec1 <= 128 || sec2 < 128) return false;
    if (m->kind == 0) {
        m->kind = m->step & 32 ? CUP : SEASON; m->practice = (m->step & 64) != 0; m->step &= 31;
        return m->step > 0;
    }
    if (m->kind == TRAFFIC && m->step & 64) {
        m->kind = LICENCE; m->step &= 63;
        return m->step > 0;
    }
    return m->kind <= TRAFFIC;
}

// career\<kind>\say.txt (career_race.py: write_say): "race <tab> start|won|lost <tab> name <tab> line", in the player's language. What is
// said then, a name in a line of its own over it; "": nothing.
inline std::string say(const std::string& text, int step, const char* when)
{
    const std::string head = std::to_string(step) + "\t" + when + "\t";
    for (size_t i = 0; i < text.size();) {
        size_t e = text.find('\n', i);
        if (e == std::string::npos) e = text.size();
        if (text.compare(i, head.size(), head) == 0) {
            std::string line = text.substr(i + head.size(), e - i - head.size());
            while (!line.empty() && line.back() == '\r') line.pop_back();
            const size_t t = line.find('\t');
            if (t == std::string::npos) return "";
            const std::string name = line.substr(0, t), what = line.substr(t + 1);
            return what.empty() ? "" : name.empty() ? what : name + "\n" + what;
        }
        i = e + 1;
    }
    return "";
}

// career\events.txt: a line for each kind that is on: its name, the number of this ladder or run, how many races it has; of a season also the
// first race that is still to be driven.
struct Series { int kind = NONE, gen = 0, steps = 0, from = 1; };

inline std::vector<std::string> split(const std::string& s, const char* at)
{
    std::vector<std::string> out;
    size_t i = 0;
    while (i <= s.size()) {
        const size_t e = s.find_first_of(at, i);
        const std::string p = s.substr(i, e == std::string::npos ? e : e - i);
        if (!p.empty()) out.push_back(p);
        if (e == std::string::npos) break;
        i = e + 1;
    }
    return out;
}

inline std::vector<Series> series(const std::string& text)
{
    std::vector<Series> out;
    for (const std::string& l : split(text, "\r\n")) {
        const auto p = split(l, " \t");
        if (p.size() < 3 || p[0][0] == '#') continue;
        Series s;
        s.kind = kind_of(p[0]); s.gen = atoi(p[1].c_str()); s.steps = atoi(p[2].c_str());
        if (p.size() > 3) s.from = atoi(p[3].c_str());
        if (s.from < 1 || (s.kind >= SEASON && s.steps > 31)) continue;
        if (s.kind && s.gen > 0 && s.gen < 0x1000 && s.steps > 0 && s.steps < 100) out.push_back(s);
    }
    return out;
}

// career\results.txt, a line a race begun and a race finished:
//   <UTC time> <kind> <gen> <step> start s=<session>
//   <UTC time> <kind> <gen> <step> end s=<session> pos=<place> cars=<cars> ms=<race time> [ai=1] [order=<entry>,<entry>,...]
// with tabs between. The session is when the game was started. order: the entries of a season's race as they came in, 0 the player.
struct Entry { Mark m; bool end = false, ai = false; int pos = 0; long long session = 0; std::vector<int> order; };
inline std::vector<int> numbers(const std::string& s, const char* at)
{
    std::vector<int> out;
    for (const std::string& p : split(s, at)) out.push_back(atoi(p.c_str()));
    return out;
}
inline bool entry(const std::string& line, Entry* e)
{
    const auto p = split(line, "\t");
    if (p.size() < 5) return false;
    *e = Entry();
    e->m.kind = kind_of(p[1]); e->m.gen = atoi(p[2].c_str()); e->m.step = atoi(p[3].c_str());
    e->end = p[4] == "end";
    if (!e->m.kind || (!e->end && p[4] != "start")) return false;
    for (size_t i = 5; i < p.size(); i++) {
        if (!p[i].compare(0, 2, "s=")) e->session = atoll(p[i].c_str() + 2);
        else if (!p[i].compare(0, 4, "pos=")) e->pos = atoi(p[i].c_str() + 4);
        else if (!p[i].compare(0, 6, "order=")) e->order = numbers(p[i].substr(6), ",");
        else if (p[i] == "ai=1") e->ai = true;
    }
    return true;
}

// The race that is next, 0 = none is left.
//   rivals   the first one not beaten yet
//   run      one after the other: a win goes on, anything else starts at the first again. A race left half-way or started again is
//            lost; one the game was closed in the middle of (session: this one) can be driven again
//   traffic  always the same one
//   season   the one after the last that was finished, on whatever place
//   licence  the first: the others stand behind it (races())
inline int next(const Series& s, const std::string& results, long long session)
{
    if (s.kind == TRAFFIC || s.kind == LICENCE) return 1;
    if (is_season(s.kind)) {
        int step = s.from;
        for (const std::string& l : split(results, "\r\n")) {
            Entry e;
            if (entry(l, &e) && e.m.kind == s.kind && e.m.gen == s.gen && e.end && !e.ai && e.m.step >= step) step = e.m.step + 1;
        }
        return step > s.steps ? 0 : step;
    }
    std::vector<char> won((size_t)s.steps + 1, 0);
    int step = 1;
    bool open = false;
    long long open_in = 0;
    for (const std::string& l : split(results, "\r\n")) {
        Entry e;
        if (!entry(l, &e) || e.m.kind != s.kind || e.m.gen != s.gen || e.m.step < 1 || e.m.step > s.steps) continue;
        const bool win = e.end && e.pos == 1 && !e.ai;
        if (s.kind == RIVALS) { if (win) won[(size_t)e.m.step] = 1; continue; }
        if (open && open_in == e.session && (!e.end || e.m.step != step)) { step = 1; open = false; }     // that one was left
        if (e.m.step != step) continue;
        if (!e.end) {
            open = true; open_in = e.session;
        } else {
            open = false;
            step = win ? (step == s.steps ? 1 : step + 1) : 1;
        }
    }
    if (s.kind == RIVALS) {
        for (int i = 1; i <= s.steps; i++) if (!won[(size_t)i]) return i;
        return 0;
    }
    return open && open_in == session ? 1 : step;
}

// The races that stand in the list now: that one, and of a licence all.
inline std::vector<int> races(const Series& s, const std::string& results, long long session)
{
    std::vector<int> out;
    const int first = next(s, results, session);
    for (int i = first; i > 0 && i <= (s.kind == LICENCE ? s.steps : first); i++) out.push_back(i);
    return out;
}

// career\<kind>\table.txt of a season (career_season.py): what a race gives and how the table stood before the race events.txt says is next.
//   give 20 16 13 ...           the points of a place
//   have 0 23 11 ...            the points of each entry, the player first; "wins" and "best" (the best place) in the same way
//   race 3 5 1 838 12 ...       a race: its step, the entry who speaks, 1 if it counts, the car of each entry (its number in the game)
struct Board {
    struct Race { int step = 0, foil = 0; bool counts = false; std::vector<int> car; };
    std::vector<int> give, have, wins, best;
    std::vector<Race> races;
    const Race* race(int step) const { for (const Race& r : races) if (r.step == step) return &r; return nullptr; }
    bool last(int step) const { for (const Race& r : races) if (r.counts && r.step > step) return false; return true; }
};
inline Board board(const std::string& text)
{
    Board b;
    for (const std::string& l : split(text, "\r\n")) {
        const size_t at = l.find(' ');
        if (at == std::string::npos) continue;
        const std::string what = l.substr(0, at);
        const std::vector<int> n = numbers(l.substr(at), " ");
        if (what == "give") b.give = n;
        else if (what == "have") b.have = n;
        else if (what == "wins") b.wins = n;
        else if (what == "best") b.best = n;
        else if (what == "race" && n.size() > 4) { Board::Race r; r.step = n[0]; r.foil = n[1]; r.counts = n[2] != 0; r.car.assign(n.begin() + 3, n.end()); b.races.push_back(r); }
    }
    b.wins.resize(b.have.size(), 0); b.best.resize(b.have.size(), 99);
    return b;
}

// The game's order of a race (numbers in its own list of cars) as entries of ours: by the cars, should its list not be in our order. Entries
// with the same car keep the order of the list. Empty: these are not the cars of this race.
inline std::vector<int> entries_of(const int* order, const uint64_t* car, int n, const Board::Race& r)
{
    std::vector<int> of((size_t)(n > 0 ? n : 0), -1), out;
    if (n < 1 || (size_t)n != r.car.size()) return out;
    std::vector<char> used((size_t)n, 0);
    for (int straight = 1; straight >= 0; straight--)
        for (int i = 0; i < n; i++)
            for (int k = straight ? i : 0; of[(size_t)i] < 0 && k < (straight ? i + 1 : n); k++)
                if (!used[(size_t)k] && car[i] == (uint64_t)(uint32_t)r.car[(size_t)k]) { of[(size_t)i] = k; used[(size_t)k] = 1; }
    std::vector<char> seen((size_t)n, 0);
    for (int i = 0; i < n; i++) {
        if (order[i] < 0 || order[i] >= n || of[(size_t)order[i]] < 0 || seen[(size_t)order[i]]) return {};
        seen[(size_t)order[i]] = 1;
        out.push_back(of[(size_t)order[i]]);
    }
    return out;
}

// The table after the races in the log: the points and the place of an entry. A race counts once, with its first finish.
struct Standing { int points = 0, place = 0; };
inline Standing standing(const Board& b, const Series& s, const std::string& results, int entry_no)
{
    std::vector<int> have = b.have, wins = b.wins, best = b.best;
    std::vector<char> done((size_t)s.steps + 1, 0);
    for (const std::string& l : split(results, "\r\n")) {
        Entry e;
        if (!entry(l, &e) || e.m.kind != s.kind || e.m.gen != s.gen || !e.end || e.ai || e.m.step < s.from || e.m.step > s.steps || done[(size_t)e.m.step]) continue;
        done[(size_t)e.m.step] = 1;
        const Board::Race* const r = b.race(e.m.step);
        if (!r || !r->counts) continue;
        for (size_t i = 0; i < e.order.size(); i++) {
            const size_t k = (size_t)e.order[i];
            if (k >= have.size()) continue;
            have[k] += i < b.give.size() ? b.give[i] : 0;
            wins[k] += i == 0;
            if ((int)i + 1 < best[k]) best[k] = (int)i + 1;
        }
    }
    Standing out;
    const size_t me = (size_t)entry_no;
    if (me >= have.size()) return out;
    out.points = have[me]; out.place = 1;
    for (size_t k = 0; k < have.size(); k++) {
        if (k == me) continue;
        const int d = have[k] != have[me] ? have[k] - have[me] : wins[k] != wins[me] ? wins[k] - wins[me] : best[k] != best[me] ? best[me] - best[k] : k < me ? 1 : -1;
        out.place += d > 0;
    }
    return out;
}

// Which of the lines is said after a season's race (say.txt): the season's end, the win, or whether who speaks was beaten.
inline const char* said_after(const Board& b, const Board::Race& r, const std::vector<int>& order, int my_place, int foils_place)
{
    size_t me = order.size(), foil = order.size();
    for (size_t i = 0; i < order.size(); i++) { if (order[i] == 0) me = i; if (order[i] == r.foil) foil = i; }
    if (r.counts && b.last(r.step)) { if (my_place == 1) return "champ"; if (foils_place == 1) return "theirs"; }
    return me == 0 ? "won" : me < foil ? "beat" : "lost";
}

// "Points: {0}   Table: {1}" with its numbers.
inline std::string filled(std::string t, int a, int b)
{
    const int v[2] = {a, b};
    for (int i = 0; i < 2; i++) {
        const std::string mark = "{" + std::to_string(i) + "}";
        const size_t at = t.find(mark);
        if (at != std::string::npos) t.replace(at, mark.size(), std::to_string(v[i]));
    }
    return t;
}

// career\licence\table.txt (career_licence.py), a line a test:
//   test <n> time <gold> <silver> <bronze> <its maker's> <stay on the road> <no hard hits>      milliseconds, 0 = none yet
//   test <n> place <gold> <silver> <bronze> 0 <stay on the road> <no hard hits>                 the last place that is worth it, 0 = none
struct Goal { bool there = false, time = false, road = false, clean = false; int gold = 0, silver = 0, bronze = 0, maker = 0; };
inline Goal goal(const std::string& text, int step)
{
    Goal g;
    for (const std::string& l : split(text, "\r\n")) {
        const auto p = split(l, " ");
        if (p.size() < 9 || p[0] != "test" || atoi(p[1].c_str()) != step) continue;
        g.there = true; g.time = p[2] == "time";
        g.gold = atoi(p[3].c_str()); g.silver = atoi(p[4].c_str()); g.bronze = atoi(p[5].c_str()); g.maker = atoi(p[6].c_str());
        g.road = p[7] == "1"; g.clean = p[8] == "1";
        return g;
    }
    return g;
}

// What a test that was driven to its end is worth, as the lines of say.txt are called. fault: the rule that was broken, "" = none.
// "maker": gold, and quicker than who made the test. "first": there are no times yet, this one sets them. (career_licence.py: medal)
inline const char* medal(const Goal& g, int pos, unsigned ms, const char* fault)
{
    if (fault && fault[0]) return fault;
    if (!g.time) return pos < 1 ? "none" : pos <= g.gold ? "gold" : pos <= g.silver ? "silver" : pos <= g.bronze ? "bronze" : "none";
    if (!ms) return "none";
    if (!g.gold) return "first";
    return g.maker && ms < (unsigned)g.maker ? "maker" : ms <= (unsigned)g.gold ? "gold" : ms <= (unsigned)g.silver ? "silver" : ms <= (unsigned)g.bronze ? "bronze" : "none";
}

// A race that was wound back (gt5_rewind.h) sets no records, and a test's time is one: it makes the medals and goes to others. A place counts.
inline const char* broken(const Goal& g, const char* fault, bool rewound) { return fault[0] ? fault : g.time && rewound ? "rewound" : ""; }

inline std::string clock(unsigned ms)
{
    std::string sec = std::to_string(ms / 1000 % 60), part = std::to_string(ms % 1000);
    while (sec.size() < 2) sec = "0" + sec;
    while (part.size() < 3) part = "0" + part;
    return std::to_string(ms / 60000) + ":" + sec + "." + part;
}
inline std::string with_text(std::string t, const std::string& what)
{
    const size_t at = t.find("{0}");
    return at == std::string::npos ? t : t.replace(at, 3, what);
}

// The rules of a test, looked at while it is driven: all four wheels beside the road, or a speed that changes faster than tyres can do it.
// What counts as the road is the best grip the wheels had in this drive, so rain takes nobody off it. In the air nothing counts.
struct Watch {
    double t = 0.0, out = 0.0;
    float best = 0.0f, v[3] = {0.0f, 0.0f, 0.0f};
    bool moved = false;
    void pause() { t = out = 0.0; }                                  // the race runs backwards: nothing is driven now, and what comes next is no jump
    const char* look(const Goal& g, double now, const float grip[4], const float load[4], const float* vel)
    {
        const double dt = now - t;
        if (t > 0.0 && dt <= 0.0) return "";
        const bool on = t > 0.0 && dt < 0.25;
        t = now;
        float most = 0.0f, weight = 0.0f;
        for (int i = 0; i < 4; i++) { if (grip[i] > most) most = grip[i]; weight += load[i]; }
        if (weight > 2000.0f) {
            if (most > best) best = most > 1.0f ? 1.0f : most;
            out = most < 0.9f * best ? out + (on ? dt : 0.0) : 0.0;
        }
        bool hit = false;
        if (vel) {
            if (on && moved) {
                const float x = vel[0] - v[0], z = vel[2] - v[2], step = (float)(dt > 1.0 / 60.0 ? dt : 1.0 / 60.0) * 9.80665f * 5.0f;
                hit = x * x + z * z > step * step && x * x + z * z < 40.0f * 40.0f;           // (more than that is the car being put somewhere else)
            }
            for (int i = 0; i < 3; i++) v[i] = vel[i];
        }
        moved = vel != nullptr;
        return g.clean && hit ? "hit" : g.road && out > 0.2 ? "road" : "";
    }
};

// A drive followed from one look at it to the next.
// hands: the player has the car (or the autopilot they switched on). Behind the page before a race the game's own driver has it, and the
// race's clock runs there too.
// wound: the race runs backwards (gt5_rewind.h). A lap or a clock that is smaller then is still the same race, begun once.
struct Look { int lap = 0, pos = 0; uint32_t lap_ms = 0; bool finished = false, ai = false, hands = true, wound = false; };
struct Drive {
    uint32_t mark = 0, ms = 0;
    int lap = 0, seen = 0, pos = 0;
    bool begun = false, over = false, ai = false;
    enum Said { NOTHING, BEGAN, ENDED };
    Said look(uint32_t m, const Look& l)
    {
        if (l.wound && m == mark) { lap = l.lap; ms = l.lap_ms; seen = 0; return NOTHING; }
        // The clock starts again at every line, just before the lap counts or just after (1.00). So a clock that went back is a race started
        // again only in the first lap, and only once it has run for a while.
        const bool back = l.lap == lap && l.lap < 2 && l.lap_ms + 1000 < ms && !l.finished;
        if (m == mark && back && l.lap_ms < 500) return NOTHING;
        if (m != mark || l.lap < lap || back || (over && !l.finished && l.hands)) { *this = Drive(); mark = m; }     // another race, or this one again
        lap = l.lap; ms = l.lap_ms;
        if (over) return NOTHING;
        if (!begun) {
            if (l.finished) { over = true; return NOTHING; }          // the end of a race that wasn't seen being driven
            if (!l.hands || (l.lap < 2 && l.lap_ms < 3000)) return NOTHING;
            begun = true; ai = l.ai;
            return BEGAN;
        }
        ai = ai || (l.ai && !l.finished);
        if (!l.finished || l.pos < 1) { seen = 0; return NOTHING; }
        if (l.pos != pos) seen = 0;
        pos = l.pos;
        if (++seen < 3) return NOTHING;                               // the order stands still
        over = true;
        return ENDED;
    }
};

// The game's own list of races with ours behind its own; "" = it isn't one.
inline std::string with(const char* own, size_t n, const std::string& more)
{
    static const char tail[] = "</events>";
    std::string s(own, n);
    const size_t at = s.rfind(tail);
    if (at == std::string::npos || more.empty()) return "";
    return s.insert(at, more);
}

}  // namespace career
