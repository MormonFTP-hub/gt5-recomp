// test_career.cpp - the career races (src/gt5_career.h): the mark a race carries, what is written down of a drive, which race is next.
//   clang++ -std=c++17 -O2 -I../src test_career.cpp -o test_career
#include <stdio.h>

#include "gt5_career.h"

namespace {

int s_bad, s_all;
void check(const char* what, bool ok) { s_all++; if (!ok) { s_bad++; printf("FAIL %s\n", what); } }

// A time as the game keeps it: eight bits, and how often they are doubled.
uint32_t kept(int v) { uint32_t e = 0; while (v >> e > 255) e++; return e << 8 | (uint32_t)(v >> e); }
void words(int total, int sec1, int sec2, uint32_t* a, uint32_t* b)
{
    const uint32_t s2 = kept(sec2);
    *a = 4u << 28 | kept(total) << 16 | kept(sec1) << 4 | s2 >> 8;
    *b = (s2 & 0xFF) << 24;
}

struct Drive {
    career::Drive d;
    int began = 0, ended = 0;
    void look(uint32_t key, int lap, uint32_t ms, bool hands, bool finished = false, int pos = 2, bool wound = false)
    {
        career::Look l;
        l.lap = lap; l.lap_ms = ms; l.hands = hands; l.finished = finished; l.pos = pos; l.wound = wound;
        const career::Drive::Said s = d.look(key, l);
        began += s == career::Drive::BEGAN; ended += s == career::Drive::ENDED;
    }
    void lap(uint32_t key, int n, uint32_t from, uint32_t to, bool hands) { for (uint32_t t = from; t < to; t += 16) look(key, n, t, hands); }
};

}  // namespace

int main()
{
    const std::string said = "1\tstart\tNora Vance\tI know this road.\n1\twon\tNora Vance\tTake it.\r\n12\tstart\t\tRace 12 of 12\n2\tlost\tMilo\t\n3\tstart\tbroken";
    check("a rival's line", career::say(said, 1, "start") == "Nora Vance\nI know this road." && career::say(said, 1, "won") == "Nora Vance\nTake it.");
    check("a line without a name", career::say(said, 12, "start") == "Race 12 of 12");
    check("nothing to say", career::say(said, 1, "lost").empty() && career::say(said, 2, "lost").empty() && career::say(said, 2, "start").empty() &&
                                career::say(said, 3, "start").empty() && career::say("", 1, "start").empty());
    uint32_t a, b;
    career::Mark m;
    words(180, 60, 120, &a, &b);
    check("GT5's own times are kept as they are", a == 0x40B403C0u && b == 0x78000000u);
    check("... and are no mark", !career::unpack(a, b, &m));
    const career::Times t = career::pack({career::RIVALS, 5, 1});
    check("the same three as in scripts/tests/test_career_race.py", t.total == 1280 && t.sec1 == 129 && t.sec2 == 532);
    bool all = true;
    for (int kind = 1; kind < career::KINDS; kind++) for (int gen = 1; gen < 4096; gen += 13) for (int step = 1; step < (kind < career::TRAFFIC ? 100 : 63); step++) {
        const bool season = career::is_season(kind);                  // (32 to 62: the practice for races 1 to 31)
        if (season && step == 32) step = 33;
        const career::Mark o = {kind, gen, season ? step & 31 : step, season && step > 32};
        const career::Times x = career::pack(o);
        words(x.total, x.sec1, x.sec2, &a, &b);
        all = all && x.sec1 < x.sec2 && x.sec2 < x.total && career::unpack(a, b | 0x00861861u, &m) && career::key(m) == career::key(o);
    }
    check("every mark comes back, with rain made too", all);
    bool none = true;
    for (int s = 60; s <= 4000; s += 60) { words(s * 3, s, s * 2, &a, &b); none = none && !career::unpack(a, b, &m); }
    check("times three alike apart are no mark", none);

    const uint32_t k = career::key({career::RUN, 2, 3});
    {
        Drive d;                                       // two laps, from the page before the race to the end
        d.lap(k, 1, 0, 20000, false);
        check("behind the page before a race nothing begins", !d.began);
        d.look(k, 0, 0, false);
        d.lap(k, 1, 0, 90000, true);
        check("the race begins once", d.began == 1);
        for (int i = 0; i < 3; i++) d.look(k, 1, (uint32_t)i * 16, true);      // the clock starts again, the lap doesn't count yet
        d.lap(k, 2, 48, 90000, true);
        check("a new lap is no new race", d.began == 1);
        for (int i = 0; i < 3; i++) d.look(k, 3, 90000, true);                 // the other way round, as on 1.00
        d.lap(k, 3, 0, 90000, true);
        check("... nor when the lap counts first", d.began == 1);
        d.look(k, 3, 0, true);
        for (int i = 0; i < 200; i++) d.look(k, 4, (uint32_t)i * 16, i < 3, true);
        check("it ends once", d.ended == 1 && d.d.pos == 2);
        d.look(k, 0, 0, false);
        d.lap(k, 1, 0, 9000, true);
        check("the same race again", d.began == 2 && d.ended == 1);
        d.lap(k, 1, 0, 9000, true);
        check("started again in its first lap", d.began == 3);
        d.lap(career::key({career::RUN, 2, 4}), 1, 9000, 13000, true);
        check("another race", d.began == 4);
    }
    {
        Drive d;                                       // [rewind] from the second lap back into the first, and from there back to its start
        d.lap(k, 1, 0, 90000, true);
        d.lap(k, 2, 0, 5000, true);
        const auto back = [&](int lap, uint32_t from, uint32_t to) { for (uint32_t t = from; t > to; t -= 32) d.look(k, lap, t, true, false, 2, true); };
        back(2, 5000, 32); back(1, 90000, 60000);
        d.lap(k, 1, 60000, 90000, true);
        d.lap(k, 2, 0, 9000, true);
        check("a race wound back over the line has begun once", d.began == 1 && d.ended == 0);
        back(2, 9000, 32); back(1, 90000, 100);
        for (int i = 0; i < 30; i++) d.look(k, 1, 100, true, false, 2, true);      // it stands
        d.lap(k, 1, 100, 90000, true);
        d.lap(k, 2, 0, 60000, true);
        check("... also to its first seconds", d.began == 1);
        for (int i = 0; i < 200; i++) d.look(k, 3, (uint32_t)i * 16, i < 3, true, 1);
        check("... and ends once", d.ended == 1 && d.d.pos == 1);
        d.look(k, 0, 0, false);
        d.lap(k, 1, 0, 9000, true);
        check("started again it is another", d.began == 2);
        d.look(career::key({career::RUN, 2, 4}), 1, 9000, true, false, 2, true);
        d.lap(career::key({career::RUN, 2, 4}), 1, 9000, 13000, true);
        check("... and another race is another race", d.began == 3);
    }
    {
        Drive d;                                       // the last race's end is still there when the next one starts
        d.look(k, 0, 0, false, true);
        d.lap(k, 1, 0, 9000, true);
        check("begins after an end that wasn't its own", d.began == 1);
    }
    {
        const career::Series run = {career::RUN, 2, 10}, ladder = {career::RIVALS, 5, 12};
        const auto line = [](const char* kind, int gen, int step, const char* what) { return std::string("2026-12-30T02:23:16Z\t") + kind + "\t" + std::to_string(gen) + "\t" + std::to_string(step) + "\t" + what + "\r\n"; };
        std::string r = line("run", 2, 1, "start\ts=7") + line("run", 2, 1, "end\ts=7\tpos=1\tcars=12\tms=1");
        check("a run goes on after a win", career::next(run, r, 7) == 2);
        r += line("run", 2, 2, "start\ts=7");
        check("a race that was left ends it", career::next(run, r, 7) == 1);
        check("... unless the game was closed in it", career::next(run, r, 8) == 2);
        check("a rival waits until beaten", career::next(ladder, line("rivals", 5, 1, "end\ts=7\tpos=2\tcars=2\tms=1"), 7) == 1);
        check("... then the next one", career::next(ladder, line("rivals", 5, 1, "end\ts=7\tpos=1\tcars=2\tms=1"), 7) == 2);
    }
    {
        const career::Mark cup = {career::CUP, 300, 7, true};
        const career::Times x = career::pack(cup);
        check("a season's times, the same as in scripts/tests/test_career_season.py", x.total == 1040 && x.sec1 == 128 + 7 + 32 + 64 && x.sec2 == 688);
        const auto on = career::series("rivals 5 12\nseason 3 7 2\ncup 1 40 1\ncup 2 4\n");
        check("events.txt with a season", on.size() == 3 && on[1].kind == career::SEASON && on[1].from == 2 && on[2].kind == career::CUP && on[2].steps == 4 && on[2].from == 1);
        const auto line = [](int gen, int step, const char* what) { return std::string("2026-12-30T02:23:16Z\tseason\t") + std::to_string(gen) + "\t" + std::to_string(step) + "\t" + what + "\r\n"; };
        const career::Series s = {career::SEASON, 3, 7, 2};
        std::string log = line(3, 1, "end\ts=7\tpos=3\tcars=4\tms=1\torder=1,2,0,3");
        check("a season goes on where events.txt says", career::next(s, log, 7) == 2);
        log += line(3, 2, "start\ts=7");
        check("... and a race that was left can be driven again", career::next(s, log, 7) == 2);
        log += line(3, 2, "end\ts=7\tpos=2\tcars=4\tms=1\torder=3,0,1,2");
        check("... until it was finished, on whatever place", career::next(s, log, 7) == 3);
        check("the autopilot's race doesn't count", career::next(s, line(3, 2, "end\ts=7\tpos=1\tcars=4\tms=1\tai=1"), 7) == 2);
        check("a season ends", career::next(s, line(3, 7, "end\ts=7\tpos=1\tcars=4\tms=1"), 7) == 0);
        const career::Board b = career::board("give 20 16 13 11\nhave 13 20 16 11\nwins 0 1 0 0\nbest 3 1 2 4\nrace 2 3 1 838 12 900 7\nrace 3 1 0 1 2 3\nrace 4 2 1 838 12 900 7\n");
        check("table.txt", b.races.size() == 3 && b.race(2) && b.race(2)->foil == 3 && b.race(2)->car.size() == 4 && !b.race(5) && !b.last(2) && b.last(4));
        const int order[4] = {2, 0, 3, 1};
        const uint64_t same[4] = {838, 12, 900, 7}, moved[4] = {900, 838, 7, 12}, twins[4] = {12, 838, 7, 12}, strange[4] = {838, 12, 900, 8};
        check("the order as it is", career::entries_of(order, same, 4, *b.race(2)) == std::vector<int>({2, 0, 3, 1}));
        check("... by the cars, when the game's list is another", career::entries_of(order, moved, 4, *b.race(2)) == std::vector<int>({3, 2, 1, 0}));
        check("... or not at all", career::entries_of(order, strange, 4, *b.race(2)).empty() && career::entries_of(order, twins, 4, *b.race(2)).empty() && career::entries_of(order, same, 3, *b.race(2)).empty());
        const career::Board::Race two = {1, 1, true, {12, 838, 12, 7}};
        check("... two of the same car", career::entries_of(order, twins, 4, two) == std::vector<int>({3, 0, 2, 1}));
        const career::Standing me = career::standing(b, s, log + log, 0), third = career::standing(b, s, log, 3), first = career::standing(b, s, log, 1);
        check("the table after the race, each race once", me.points == 29 && me.place == 3 && third.points == 31 && third.place == 2 && first.points == 33 && first.place == 1);
        const career::Board even = career::board("give 5\nhave 10 10 10\nwins 0 1 0\nbest 3 1 2\n");
        check("as many points: wins, then the best place", career::standing(even, s, "", 0).place == 3 && career::standing(even, s, "", 1).place == 1 && career::standing(even, s, "", 2).place == 2);
        const auto after = [&](int step, const std::vector<int>& o, int mine, int theirs) { return std::string(career::said_after(b, *b.race(step), o, mine, theirs)); };
        check("who says what", after(2, {0, 3, 1, 2}, 1, 2) == "won" && after(2, {1, 0, 3, 2}, 1, 2) == "beat" && after(2, {3, 0, 1, 2}, 1, 2) == "lost" &&
                               after(4, {3, 0, 1, 2}, 1, 2) == "champ" && after(4, {3, 0, 1, 2}, 2, 1) == "theirs" && after(4, {3, 0, 1, 2}, 3, 2) == "beat");
        check("the numbers go in", career::filled("Points: {0}   Table: {1}", 29, 3) == "Points: 29   Table: 3" && career::filled("{1}/{0}", 1, 2) == "2/1");
    }
    {
        const career::Mark test = {career::LICENCE, 300, 7, false};
        const career::Times x = career::pack(test);
        check("a licence's times, the same as in scripts/tests/test_career_licence.py", x.total == 1808 && x.sec1 == 128 + 7 + 64 && x.sec2 == 688);
        const auto on = career::series("traffic 2 1\nlicence 9 4\n");
        check("all tests of a licence are in the list", on.size() == 2 && career::races(on[1], "", 7) == std::vector<int>({1, 2, 3, 4}) && career::races(on[0], "", 7) == std::vector<int>({1}));
        const career::Series cup = {career::CUP, 3, 4, 2};
        check("... and of a season the next race", career::races(cup, "", 7) == std::vector<int>({2}) && career::races({career::CUP, 3, 4, 5}, "", 7).empty());
        const std::string table = "test 1 time 83456 85000 90000 82000 1 0\ntest 2 place 3 4 5 0 0 1\ntest 3 time 0 0 0 0 0 0\ntest 4 place 1 0 0 0 0 0\ntest 5 time 1\n";
        const career::Goal a = career::goal(table, 1), b = career::goal(table, 2), c = career::goal(table, 3), d = career::goal(table, 4);
        check("what a test asks for", a.there && a.time && a.road && !a.clean && a.gold == 83456 && a.maker == 82000 && b.there && !b.time && b.clean && !b.road && !career::goal(table, 5).there && !career::goal("", 1).there);
        const auto worth = [](const career::Goal& g, int pos, unsigned ms, const char* fault) { return std::string(career::medal(g, pos, ms, fault)); };
        check("the medals of a time", worth(a, 1, 83456, "") == "gold" && worth(a, 1, 83457, "") == "silver" && worth(a, 1, 85001, "") == "bronze" && worth(a, 1, 90001, "") == "none" && worth(a, 1, 81999, "") == "maker" && worth(a, 1, 82000, "") == "gold");
        check("... without a time yet", worth(c, 1, 99999, "") == "first" && worth(c, 1, 0, "") == "none" && worth(a, 1, 0, "") == "none");
        check("the medals of a place", worth(b, 3, 1, "") == "gold" && worth(b, 4, 1, "") == "silver" && worth(b, 5, 1, "") == "bronze" && worth(b, 6, 1, "") == "none" && worth(b, 0, 1, "") == "none" && worth(d, 1, 1, "") == "gold" && worth(d, 2, 1, "") == "none");
        const auto left = [](const career::Goal& g, const char* fault, bool back) { return std::string(career::broken(g, fault, back)); };
        check("a time that was wound back is none, a place is", left(a, "", true) == "rewound" && left(c, "", true) == "rewound" && left(b, "", true).empty() && left(a, "", false).empty() && left(a, "road", true) == "road" && worth(a, 1, 1, "rewound") == "rewound");
        check("a broken rule leaves nothing", worth(a, 1, 1, "road") == "road" && worth(b, 1, 1, "hit") == "hit");
        check("a time in writing", career::clock(83456) == "1:23.456" && career::clock(5) == "0:00.005" && career::clock(600000) == "10:00.000" && career::with_text("Gold: {0}", "1:23.456") == "Gold: 1:23.456" && career::with_text("x", "y") == "x");
    }
    {
        // A drive of thirty seconds: tarmac, two wheels on the grass, a jump, rain, all four off for a moment and for longer, a wall.
        career::Goal g;
        g.there = g.road = g.clean = true;
        struct Car { career::Watch w; double t = 100.0; float v[3] = {40.0f, 0.0f, 0.0f};
            std::string go(const career::Goal& goal, double sec, float left, float right, float load, float push = 0.0f, bool vel = true) {
                std::string said;
                for (int i = 0; i < (int)(sec * 60.0 + 0.5); i++) {
                    t += 1.0 / 60.0; v[0] += push / 60.0f;
                    const float grip[4] = {left, right, left, right}, on[4] = {load, load, load, load};
                    const char* s = w.look(goal, t, grip, on, vel ? v : nullptr);
                    if (s[0] && said.empty()) said = s;
                }
                return said;
            } };
        Car car;
        check("on the road", car.go(g, 5, 1, 1, 3000).empty());
        check("two wheels beside it", car.go(g, 5, 0.4f, 1, 3000).empty());
        check("brakes as hard as tyres can", car.go(g, 1, 1, 1, 3000, -20.0f).empty());
        check("a jump over the grass", car.go(g, 1, 0.4f, 0.4f, 0).empty());
        check("all four off for a moment", car.go(g, 0.15, 0.4f, 0.4f, 3000).empty() && car.go(g, 1, 1, 1, 3000).empty());
        check("... and for longer", car.go(g, 0.5, 0.4f, 0.4f, 3000) == "road");
        Car wet;
        check("rain on the road takes nobody off it", wet.go(g, 5, 0.7f, 0.7f, 3000).empty() && wet.go(g, 1, 0.3f, 0.3f, 3000) == "road");
        Car wall;
        check("a wall", wall.go(g, 2, 1, 1, 3000).empty() && wall.go(g, 1.0 / 60.0, 1, 1, 3000, -300.0f) == "hit");
        Car placed;
        placed.go(g, 2, 1, 1, 3000);
        check("a car that is put somewhere else hit nothing", placed.go(g, 1.0 / 60.0, 1, 1, 3000, -4000.0f).empty());
        Car back;                                                    // wound back off a wall: twice as quick, and beside the road for a while
        back.go(g, 2, 1, 1, 3000);
        back.go(g, 0.15, 0.4f, 0.4f, 3000);
        back.w.pause(); back.t += 0.1; back.v[0] = 5.0f;
        check("a race that ran backwards broke no rule", back.go(g, 0.1, 0.4f, 0.4f, 3000).empty() && back.go(g, 1, 1, 1, 3000).empty());
        check("... and the rules hold again after it", back.go(g, 0.5, 0.4f, 0.4f, 3000) == "road");
        Car blind;
        check("without its movement only the road counts", blind.go(g, 2, 1, 1, 3000, -300.0f, false).empty() && blind.go(g, 1, 0.2f, 0.2f, 3000, 0, false) == "road");
        career::Goal free;
        free.there = true;
        Car any;
        check("no rules, no word", any.go(free, 2, 1, 1, 3000).empty() && any.go(free, 2, 0.1f, 0.1f, 3000, -300.0f).empty());
    }
    printf("%d of %d ok\n", s_all - s_bad, s_all);
    return s_bad ? 1 : 0;
}
