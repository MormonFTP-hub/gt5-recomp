// gt5_openroof.h - open roofs: which cars, and what is made of them already. gt5_openroof.cpp has the moment and the notice.
//
// GT5\openroofs\<number>: files\car\race\<number>, and made.txt (what it was made from) or why.txt (why it could not be, and in its last
// line what from: it is not tried again until that changes; an empty last line: the next start tries again).
#pragma once
#include <string.h>

#include <algorithm>
#include <filesystem>
#include <functional>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "gt5_convert.h"

namespace openroof {

// The bodies that stand open in the garage and fit into a race (scripts/open_roof.py, CARS; the launcher's window lists the same).
inline const char* const kCars[] = {"00110019", "00060022", "00060019", "00050096", "00250015", "00010104",
                                    "00010108", "00010098", "00530026", "00150007", "00070021", "02360001", "00090015", "00090019"};

// GT5_OPEN_ROOFS: their numbers, with commas or spaces. Each once; what isn't one of them goes into `other`.
inline std::vector<std::string> chosen(const char* v, std::vector<std::string>* other)
{
    std::vector<std::string> out;
    for (const char* p = v ? v : ""; *p;) {
        p += strspn(p, ",; \t\r\n");
        const size_t n = strcspn(p, ",; \t\r\n");
        const std::string one(p, n);
        p += n;
        if (one.empty() || std::find(out.begin(), out.end(), one) != out.end()) continue;
        (std::find(std::begin(kCars), std::end(kCars), one) != std::end(kCars) ? out : *other).push_back(one);
    }
    return out;
}

struct Job { std::string code, stamp; };                          // a car whose file is still to be made
typedef std::function<bool(const std::string&, std::vector<uint8_t>*)> Load;    // a file of the game's volume, as the game has it now
typedef std::function<bool(const std::string&)> Taken;                          // a mod has one for this path

inline std::filesystem::path made(const std::filesystem::path& own, const std::string& code) { return own / "files" / "car" / "race" / code; }

// What is there goes into `theirs`, by the path the game asks for; what isn't gets the game's own two files laid out and comes back as a
// job. of: the script and the release of the game. only_look: nothing is laid out, there are no jobs.
inline std::vector<Job> sort_out(const std::filesystem::path& dir, const std::vector<std::string>& cars, const std::string& of, bool only_look,
                                 const Load& load, const Taken& taken, std::map<std::string, std::filesystem::path>* theirs)
{
    std::vector<Job> jobs;
    for (const std::string& code : cars) {
        const std::string race = "car/race/" + code, hq = "car/hq/" + code;
        const auto own = dir / code;
        const auto say = [&](const char* what) { fprintf(stderr, "[openroof] %s: %s\n", code.c_str(), what); };
        std::error_code ec;
        std::filesystem::remove_all(own / "game", ec);            // what a run cut short left of the game's files
        if (taken(race) || taken(hq)) { say("a mod has its own file for this car"); continue; }
        if (gt5convert::text_of(own / "made.txt") == of && std::filesystem::is_regular_file(made(own, code), ec)) { (*theirs)[race] = made(own, code); continue; }
        const std::string before = gt5convert::text_of(own / "why.txt");
        const size_t last = before.rfind('\n');
        if (last != std::string::npos && before.substr(last + 1) == of) { say(before.substr(0, last).c_str()); continue; }
        if (only_look) continue;
        std::vector<uint8_t> b;
        bool all = true;
        for (const std::string& p : {race, hq}) all = all && load(p, &b) && gt5convert::write_whole(own / "game" / p, b.data(), b.size());
        if (all) { jobs.push_back({code, of}); continue; }
        std::filesystem::remove_all(own / "game", ec);
        say("the game's own files of this car could not be read");
    }
    return jobs;
}

// One car, now. true: its file is there.
inline bool make(const std::filesystem::path& dir, const Job& j, const std::filesystem::path& py, const std::filesystem::path& script)
{
    const auto own = dir / j.code, said = own / "said.txt";
    std::error_code ec;
    std::filesystem::remove(own / "made.txt", ec);
    const int r = gt5convert::python({py, "-B", "-E", "-X", "utf8", script, "make", own, "--code", j.code, "--files", own / "game"}, said, 30);     // a minute here; a race on a slow PC leaves it little
    std::string words = gt5convert::text_of(said);
    while (!words.empty() && (unsigned char)words.back() <= ' ') words.pop_back();
    const size_t nl = words.rfind('\n');
    if (nl != std::string::npos) words.erase(0, nl + 1);
    if (r < 0) words = "Python could not be started";             // tried again at the next start
    if (r == gt5convert::kLate) words = "It took longer than half an hour";
    if (r == gt5convert::kBroke) words = "The script broke off";
    std::filesystem::remove(said, ec);
    std::filesystem::remove_all(own / "game", ec);                // the game's own files stay in the game
    fprintf(stderr, "[openroof] %s: %s\n", j.code.c_str(), words.c_str());
    if (r == 0) { std::filesystem::remove(own / "why.txt", ec); return gt5convert::write_whole(own / "made.txt", j.stamp.data(), j.stamp.size()); }
    const std::string why = words + "\n" + (gt5convert::for_good(r) && r != gt5convert::kLate ? j.stamp : "");       // half an hour was not enough: another race may leave it more
    gt5convert::write_whole(own / "why.txt", why.data(), why.size());
    return false;
}

}  // namespace openroof
