// The test robot's scene lines (src/gt5_rigscene.h): what a line asks for, the race held at a tick, the random numbers. No game.
#include "../src/gt5_rigscene.h"
#include <set>
#include <string>
#include <stdio.h>

static int s_n, s_bad;
static void ok(bool yes, const char* what) { s_n++; if (!yes) { s_bad++; printf("WRONG: %s\n", what); } }
using namespace rigscene;

int main()
{
    // lines
    Cmd c = parse("@place 12.5 3 -400.25 1.5707 -0.1 0 55");
    ok(c.kind == PLACE && c.p[0] == 12.5 && c.p[2] == -400.25 && c.p[6] == 55, "a place");
    ok(parse("@place off").kind == PLACE_OFF && parse("@place   off").kind == PLACE_OFF, "the game's camera again");
    ok(parse("@place 1 2 3 4 5 6").kind == BAD && parse("@place 1 2 3 0 0 0 50 9").kind == BAD, "six numbers, eight numbers");
    ok(parse("@place 1 2 3 0 0 0 0").kind == BAD && parse("@place nan 2 3 0 0 0 50").kind == BAD && parse("@place 1e9 2 3 0 0 0 50").kind == BAD, "no such camera");
    c = parse("@hold 12000"); ok(c.kind == HOLD && c.n == 12000, "hold at twelve seconds");
    ok(parse("@hold").kind == BAD && parse("@hold -1").kind == BAD && parse("@hold 5 6").kind == BAD, "hold: when?");
    ok(parse("@go").kind == GO && parse("@step 2").n == 2 && parse("@step 0").kind == BAD && parse("@hud 1").n == 1 && parse("@hud 2").kind == BAD, "go, step, hud");
    ok(parse("@seed 4294967295").n == 4294967295u && parse("@sail 3").kind == BAD && parse("@").kind == BAD, "seed; unknown words");
    ok(parse("GT5_RAIN=rain").kind == NONE && parse("").kind == NONE, "a setting is none of ours");

    // the race: 60 ticks a second, its clock starts after 3 s
    for (const unsigned at : {0u, 1u, 5000u, 12345u}) {
        Hold h;
        h.ask(parse(("@hold " + std::to_string(at)).c_str()));
        unsigned n = 0, stood = 0, first = 0;
        for (int i = 0; i < 1200; i++) {
            const uint32_t ms = i < 180 && at ? 0 : n * 50 / 3;
            if (h.pass(true, ms)) { if (!stood++) first = ms; } else if (i >= 180 || !at) n++;
        }
        ok(stood > 0 && first >= at && first < at + 17 && h.holding() && h.at_ms() == first, "it stands at the first tick there");
        const unsigned was = n;
        h.ask(parse("@step 3"));
        for (int i = 0; i < 100; i++) if (!h.pass(true, n * 50 / 3)) n++;
        ok(n == was + 3 && h.holding(), "three ticks more");
        h.ask(parse("@go"));
        for (int i = 0; i < 100; i++) if (!h.pass(true, n * 50 / 3)) n++;
        ok(n == was + 103 && !h.holding(), "it runs on");
    }
    {   // no race, no hold: the menus never stand
        Hold h;
        h.ask(parse("@hold 0"));
        bool any = false;
        for (int i = 0; i < 100; i++) any |= h.pass(false, 0);
        ok(!any && !h.holding(), "nothing to hold in the menus");
        ok(h.pass(true, 0), "but the next race");
    }

    // chance: the same on both nights, whatever order the threads ask in; never the same twice from one place
    Seeds a, b;
    a.set(7); b.set(7);
    uint32_t ra[3][50], rb[3][50];
    const uint32_t site[3] = {0x00AA3A80, 0x00359750, 0x00403FBC};
    for (int k = 0; k < 3; k++) for (int i = 0; i < 50; i++) ra[k][i] = a.next(site[k]);
    for (int i = 0; i < 50; i++) for (int k = 2; k >= 0; k--) rb[k][i] = b.next(site[k]);
    ok(!memcmp(ra, rb, sizeof ra), "each place in the code has its own row");
    std::set<uint32_t> all;
    for (auto& r : ra) for (uint32_t v : r) all.insert(v);
    ok(all.size() == 150, "all different");
    int low = 0;
    for (uint32_t v : all) low += v & 1;
    ok(low > 50 && low < 100, "even and odd");
    b.set(8);
    ok(b.next(site[0]) != ra[0][0], "another start, other numbers");
    a.set(7);
    ok(a.next(site[0]) == ra[0][0], "set again: from the front");
    Seeds many;
    many.set(1);
    std::set<uint32_t> m;
    for (uint32_t s = 0; s < 200; s++) m.insert(many.next(0x10000 + 4 * s));   // more places than it has room for
    ok(m.size() == 200, "two hundred places");

    printf("rigscene: %d checks, %d wrong\n", s_n, s_bad);
    return s_bad ? 1 : 0;
}
