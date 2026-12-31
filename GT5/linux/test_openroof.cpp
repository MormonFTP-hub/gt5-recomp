// test_openroof.cpp - src/gt5_openroof.h without the game: which cars, what is made, what is left alone, what stays behind.
// Build: clang++ -std=c++20 -I../src test_openroof.cpp   test_openroof <python> <empty folder> <GT5/scripts>   Exit 0 = all right.
#include <stdio.h>

#include <fstream>
#include <set>

#include "gt5_openroof.h"

namespace fs = std::filesystem;
static int s_bad;
static void ok(bool good, const char* what) { printf("  %s %s\n", good ? "ok   " : "WRONG", what); s_bad += !good; }

int main(int argc, char** argv)
{
    if (argc < 4) return 2;
    const fs::path py = argv[1], dir = fs::path(argv[2]) / "open roofs", stand_in = fs::path(argv[2]) / "stand_in.py";
    std::vector<std::string> other;
    ok(openroof::chosen(nullptr, &other).empty() && openroof::chosen("", &other).empty() && openroof::chosen(" ,;, ", &other).empty() && other.empty(), "nothing chosen");
    ok(openroof::chosen("00050096, 00110019,,00050096", &other) == std::vector<std::string>{"00050096", "00110019"} && other.empty(), "two, one of them twice");
    ok(openroof::chosen("02250010,00070021;../../x 7", &other) == std::vector<std::string>{"00070021"} && other == std::vector<std::string>{"02250010", "../../x", "7"}, "what is no such car");

    // the same cars in the script, whose list is CARS = {'<number>': '<name>', ...}
    std::string text = gt5convert::text_of(fs::path(argv[3]) / "open_roof.py");
    const size_t from = text.find("\nCARS = {"), to = text.find("}", from);
    std::set<std::string> theirs, ours(std::begin(openroof::kCars), std::end(openroof::kCars));
    if (from != std::string::npos) for (size_t i = from; (i = text.find("'", i)) < to; i++) if (text.size() > i + 9 && text[i + 9] == '\'' && strspn(text.c_str() + i + 1, "0123456789") == 8) theirs.insert(text.substr(i + 1, 8));
    ok(ours.size() == std::size(openroof::kCars) && theirs == ours, "the script has the same cars");

    // The stand-in: joins the two files; says no to a car whose garage file starts with "no", breaks off at "break".
    std::ofstream(stand_in) << "import os, sys\nown, code, files = sys.argv[2], sys.argv[4], sys.argv[6]\n"
        "a, b = (open(os.path.join(files, 'car', k, code), 'rb').read() for k in ('race', 'hq'))\n"
        "if b[:5] == b'break': os.abort()\n"
        "print('a line before')\n"
        "if b[:2] == b'no': print('%s: no roof here' % code); sys.exit(1)\n"
        "if b[:4] == b'full': print('There is no room left on the drive.'); sys.exit(75)\n"
        "p = os.path.join(own, 'files', 'car', 'race'); os.makedirs(p, exist_ok=True); open(os.path.join(p, code), 'wb').write(a + b)\n"
        "print('%s: done' % code)\n";
    std::map<std::string, std::string> disc = {{"car/race/00110019", "r1"}, {"car/hq/00110019", "h1"}, {"car/race/00050096", "r2"}, {"car/hq/00050096", "no"},
                                               {"car/race/00070021", "r3"}, {"car/hq/00070021", "break"}, {"car/race/00150007", "r4"}};
    std::set<std::string> mods;
    int loads = 0;
    const auto load = [&](const std::string& p, std::vector<uint8_t>* o) { loads++; const auto i = disc.find(p); if (i == disc.end()) return false; o->assign(i->second.begin(), i->second.end()); return true; };
    const auto taken = [&](const std::string& p) { return mods.count(p) != 0; };
    std::map<std::string, fs::path> out;
    const auto start = [&](const char* cars, const char* of, bool look = false) { out.clear(); loads = 0; return openroof::sort_out(dir, openroof::chosen(cars, &other), of, look, load, taken, &out); };
    const auto left = [&](const char* code) { return fs::exists(dir / code / "game") || fs::exists(dir / code / "said.txt"); };

    auto jobs = start("00110019", "A", true);
    ok(jobs.empty() && out.empty() && !loads && !fs::exists(dir), "a start that only makes lists");
    jobs = start("00110019,00050096,00070021,00150007", "A");
    ok(jobs.size() == 3 && out.empty() && !left("00150007"), "three to be made, one whose files can't be read");
    jobs = start("00110019,00050096,00070021", "A");
    ok(jobs.size() == 3 && out.empty(), "the game was closed before: all three again");
    ok(openroof::make(dir, jobs[0], py, stand_in), "one is made");
    ok(gt5convert::text_of(openroof::made(dir / "00110019", "00110019")) == "r1h1" && !left("00110019"), "out of its two files, and they are gone");
    ok(!openroof::make(dir, jobs[1], py, stand_in) && gt5convert::text_of(dir / "00050096" / "why.txt") == "00050096: no roof here\nA" && !left("00050096"), "one that can't be made: the reason is kept");
    ok(!openroof::make(dir, jobs[2], py, stand_in) && gt5convert::text_of(dir / "00070021" / "why.txt") == "The script broke off\n" && !left("00070021"), "one that breaks off");
    disc["car/hq/00070021"] = "full";
    jobs = start("00110019,00050096,00070021", "A");
    ok(jobs.size() == 1 && jobs[0].code == "00070021" && out.size() == 1, "that one is tried again");
    ok(!openroof::make(dir, jobs[0], py, stand_in) && gt5convert::text_of(dir / "00070021" / "why.txt") == "There is no room left on the drive.\n" && !left("00070021"), "no room on the drive");
    disc["car/hq/00070021"] = "no";
    jobs = start("00110019,00050096,00070021", "A");
    ok(jobs.size() == 1 && !openroof::make(dir, jobs[0], py, stand_in), "and again, now for good");
    jobs = start("00110019,00050096,00070021", "A");
    ok(jobs.empty() && !loads && out.size() == 1 && out["car/race/00110019"] == openroof::made(dir / "00110019", "00110019"), "the next start: one is there, nothing is tried again");
    mods = {"car/race/00110019"};
    ok(start("00110019", "A").empty() && out.empty(), "a mod with a race file of its own");
    mods = {"car/hq/00110019"};
    ok(start("00110019", "A").empty() && out.empty(), "a mod with a garage file of its own");
    mods.clear();
    jobs = start("00110019,00050096", "B");
    ok(jobs.size() == 2 && out.empty(), "another script or release: both again");
    ok(!openroof::make(dir, jobs[0], fs::path(argv[2]) / "nothing", stand_in) && gt5convert::text_of(dir / "00110019" / "why.txt") == "Python could not be started\n" && !left("00110019"), "no Python: it says so");
    jobs = start("00110019", "B");
    ok(jobs.size() == 1 && openroof::make(dir, jobs[0], py, stand_in) && start("00110019", "B").empty() && out.size() == 1, "and made at the start after");
    std::error_code ec;
    fs::remove(openroof::made(dir / "00110019", "00110019"), ec);
    ok(start("00110019", "B").size() == 1 && out.empty(), "its file was deleted: made again");
    fs::remove_all(dir, ec);
    fs::remove(stand_in, ec);
    printf(s_bad ? "%d WRONG\n" : "all right\n", s_bad);
    return s_bad != 0;
}
