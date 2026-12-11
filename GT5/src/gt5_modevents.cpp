// Event changes: a mod's "events" part changes numbers in the game's event files as the game loads them: the prize
// money, the experience, the number of laps, the opponents' skill and any other number an event file holds.
// Nothing in the game's files changes: with the mod off an event is as it always was.
//
//   GT5\mods\my-events\mod.json
//   {"name": "my-events", "description": "Twice the prize money, longer races.", "default": false,
//    "events": {"*": {"prize": "x2", "laps": "x2"},
//               "aspec_race/r101": {"prize": 50000}}}
//
// The game's events are XML files in its volume, textdata/gt5/<folder>/<file>.xml (aspec_race, bspec_race and
// special_event on Europe 1.00), with one <event> per race: <prize value="4100" /> lines in its prize table (first
// place first), <point value="240" /> lines (the experience), <race_limit_laps value="3" />, <ai_skill value="100" />
// and many more. A key of "events" is such a file, as "<folder>/<file>" without ".xml", or "*" for every event file;
// a file's own entry comes before "*", field by field. A field is a tag's name, and it reaches every
// <tag value="number" /> of that name in the file; three have a name of their own: "experience" (point), "laps"
// (race_limit_laps) and "opponents" (ai_skill, ai_skill_breaking and ai_skill_cornering). A value is a number (set),
// "x1.5" (times), "+2" or "-2". A number below 0 in the file means "not used here" and is left alone; laps stay at
// least 1 where the file has laps; the result is a whole number from 0 to 2147483647.
//
// How: gt5_modfiles.cpp sees every file the game loads whole, after the game's own load (gt5_hook_modfile_load), and
// hands the event files here. The text is rewritten in the game's buffer at the same length: digits a number gains
// are taken from the indentation of the lines, digits it loses are given back as spaces, so the buffer, its size and
// everything the game knows about the file stay as they were. A file with no room for it is left as it is (logged).
// A file a mod replaces (its files folder) is taken as the mod wrote it.
// Two mods with the same field for the same file (or both for "*"): the one that comes first in the mods' order
// (gt5_modjson.h, the launcher's Mods page) keeps it; a file's own entry still comes before "*" of any mod.
//
// GT5_EVENTS_LOG=1: one line per event file changed ("[events] aspec_race/r101: 48 number(s) changed").
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>

#include "gt5_modjson.h"

namespace {

using gt5mod::JVal;

struct Op { char kind; double v; };   // '=' set, 'x' times, '+' add (negative for "-2")

// field (a tag's name) -> what to do, for one file or for "*"
typedef std::map<std::string, Op> Fields;

std::map<std::string, Fields> g_files;   // "<folder>/<file>" (lower case) -> its own fields; "*" = every event file
std::once_flag g_once;
bool g_log;
size_t g_count;                          // fields read in all
std::mutex g_said_mu;
std::unordered_set<std::string> g_said;

bool parse_op(const JVal& v, Op* op)
{
    if (v.kind == JVal::Num) { *op = Op{'=', v.n}; return v.n >= 0; }
    if (v.kind != JVal::Str || v.s.empty()) return false;
    const char* s = v.s.c_str();
    char kind = '=';
    if (*s == 'x' || *s == 'X' || *s == '*') { kind = 'x'; s++; }
    else if (*s == '+') { kind = '+'; s++; }
    else if (*s == '-') { kind = '-'; s++; }
    char* end = nullptr;
    const double d = strtod(s, &end);
    if (end == s || *end || !(d >= 0) || d > 2147483647.0) return false;
    *op = kind == '-' ? Op{'+', -d} : Op{kind, d};
    return true;
}

bool tag_name_ok(const std::string& s)
{
    if (s.empty() || s.size() > 48) return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    return true;
}

std::map<std::string, std::string> g_owner;   // "<file key>|<tag>" -> the mod whose change it is

// [order] The first mod in the mods' order (gt5_modjson.h, the launcher's Mods page) with a field of a file keeps it;
// another mod's change to the same field of the same file is left out (logged).
void add_field(Fields* f, const std::string& file, const std::string& tag, const Op& op, const std::string& mod)
{
    if (f->emplace(tag, op).second) {
        g_count++;
        g_owner[file + "|" + tag] = mod;
        return;
    }
    const std::string& first = g_owner[file + "|" + tag];
    if (first != mod)
        fprintf(stderr, "[events] %s: %s %s left out: the mod %s changes it too, and comes first\n", mod.c_str(),
                file.c_str(), tag.c_str(), first.c_str());
}

void collect()
{
    const char* l = getenv("GT5_EVENTS_LOG");
    g_log = l && atoi(l) != 0;
    const char* c = getenv("GT5_COLLECT");
    if (c && atoi(c) != 0) return;
    std::error_code ec;
    for (const auto& folder : gt5mod::mod_folders()) {
        const auto mj = folder / "mod.json";
        JVal doc;
        if (!std::filesystem::is_regular_file(mj, ec) || !gt5mod::read_json(mj, &doc)) continue;
        const JVal* ev = doc.get("events");
        if (!ev) continue;
        const JVal* nm = doc.get("name");
        const std::string name = nm && nm->kind == JVal::Str && !nm->s.empty() ? nm->s : folder.filename().string();
        if (ev->kind != JVal::Obj) {
            fprintf(stderr, "[events] %s: \"events\" holds an event file (or \"*\") with its values, such as "
                            "{\"*\": {\"prize\": \"x2\"}} (left out)\n", name.c_str());
            continue;
        }
        std::string env;
        if (!gt5mod::mod_on(name, doc, &env)) {
            fprintf(stderr, "[events] %s off (%s)\n", name.c_str(), env.c_str());
            continue;
        }
        size_t n = 0, bad = 0;
        for (const auto& kv : ev->obj) {
            std::string key = kv.first;
            for (char& ch : key) {
                if (ch == '\\') ch = '/';
                if (ch >= 'A' && ch <= 'Z') ch = (char)(ch + 32);
            }
            if (key.size() > 4 && key.compare(key.size() - 4, 4, ".xml") == 0) key.resize(key.size() - 4);
            while (!key.empty() && key[0] == '/') key.erase(0, 1);
            if (key.compare(0, 13, "textdata/gt5/") == 0) key.erase(0, 13);
            if (key.empty() || kv.second.kind != JVal::Obj) { bad++; continue; }
            Fields& f = g_files[key];
            for (const auto& fv : kv.second.obj) {
                Op op;
                if (!tag_name_ok(fv.first) || !parse_op(fv.second, &op)) {
                    fprintf(stderr, "[events] %s: %s: \"%s\" left out (a field is a tag's name in small letters, a value "
                                    "is a number, \"x1.5\", \"+2\" or \"-2\")\n", name.c_str(), kv.first.c_str(),
                            fv.first.c_str());
                    bad++;
                    continue;
                }
                if (fv.first == "experience") add_field(&f, key, "point", op, name);
                else if (fv.first == "laps") add_field(&f, key, "race_limit_laps", op, name);
                else if (fv.first == "opponents") {
                    add_field(&f, key, "ai_skill", op, name);
                    add_field(&f, key, "ai_skill_breaking", op, name);
                    add_field(&f, key, "ai_skill_cornering", op, name);
                } else add_field(&f, key, fv.first, op, name);
                n++;
            }
        }
        fprintf(stderr, "[events] %s on: %zu change(s) read, %zu left out (%s)\n", name.c_str(), n, bad, env.c_str());
    }
    for (auto it = g_files.begin(); it != g_files.end();)
        it = it->second.empty() ? g_files.erase(it) : std::next(it);
}

// The new number for one <tag value="old" />.
long long apply(const std::string& tag, const Op& op, long long old)
{
    if (old < 0) return old;   // "not used here"
    double v = op.kind == '=' ? op.v : op.kind == 'x' ? (double)old * op.v : (double)old + op.v;
    if (!(v >= 0)) v = 0;
    if (v > 2147483647.0) v = 2147483647.0;
    long long r = (long long)(v + 0.5);
    if (tag == "race_limit_laps") {
        if (old == 0) return 0;   // not a race by laps
        if (r < 1) r = 1;
    }
    return r;
}

bool space(char c) { return c == ' ' || c == '\t'; }

}  // namespace

// The event file `key` (the game's path, normalised: lower case, '/' separators, no leading '/') as the game just
// loaded it, `size` bytes at `buf`: rewritten in place at the same size when a mod changes it. Returns the number
// of numbers changed (0: untouched).
extern "C" int gt5_modevents_apply(const char* key, unsigned char* buf, uint64_t size)
{
    std::call_once(g_once, collect);
    if (g_files.empty() || !key || !buf || size < 32 || size > (8u << 20)) return 0;
    const size_t kl = strlen(key);
    if (kl < 18 || strncmp(key, "textdata/gt5/", 13) != 0 || strcmp(key + kl - 4, ".xml") != 0) return 0;
    const std::string id(key + 13, kl - 13 - 4);
    const Fields* own = nullptr;
    const Fields* all = nullptr;
    auto it = g_files.find(id);
    if (it != g_files.end()) own = &it->second;
    it = g_files.find("*");
    if (it != g_files.end()) all = &it->second;
    if (!own && !all) return 0;
    const char* p = (const char*)buf;
    const size_t n = (size_t)size;
    // an event file: <GameParameter in its first lines
    {
        const size_t look = n < 400 ? n : 400;
        bool is = false;
        for (size_t i = 0; i + 14 <= look && !is; i++) is = memcmp(p + i, "<GameParameter", 14) == 0;
        if (!is) return 0;
    }
    std::string out;
    out.reserve(n + 256);
    int changed = 0;
    size_t i = 0;
    while (i < n) {
        if (p[i] != '<') { out += p[i++]; continue; }
        // <name value="digits"
        size_t j = i + 1;
        while (j < n && ((p[j] >= 'a' && p[j] <= 'z') || (p[j] >= '0' && p[j] <= '9') || p[j] == '_')) j++;
        const size_t name_end = j;
        if (name_end == i + 1 || j + 8 >= n || memcmp(p + j, " value=\"", 8) != 0) { out += p[i++]; continue; }
        j += 8;
        const size_t num = j;
        if (j < n && p[j] == '-') j++;
        const size_t digits = j;
        while (j < n && p[j] >= '0' && p[j] <= '9') j++;
        if (j == digits || j - digits > 10 || j >= n || p[j] != '"') { out += p[i++]; continue; }
        const std::string tag(p + i + 1, name_end - i - 1);
        const Op* op = nullptr;
        if (own) { auto f = own->find(tag); if (f != own->end()) op = &f->second; }
        if (!op && all) { auto f = all->find(tag); if (f != all->end()) op = &f->second; }
        if (!op) { out.append(p + i, j - i); i = j; continue; }
        const long long old = strtoll(std::string(p + num, j - num).c_str(), nullptr, 10);
        const long long now = apply(tag, *op, old);
        out.append(p + i, num - i);
        if (now != old) {
            out += std::to_string(now);
            changed++;
        } else out.append(p + num, j - num);
        i = j;
    }
    if (!changed) return 0;
    // Back to the size the game knows: spaces come out of (or go into) the indentation of the lines.
    if (out.size() > n) {
        size_t excess = out.size() - n;
        std::string fit;
        fit.reserve(out.size());
        bool line_start = false;
        for (size_t k = 0; k < out.size(); k++) {
            const char c = out[k];
            if (line_start && excess && space(c)) { excess--; continue; }
            if (!space(c)) line_start = c == '\n';
            fit += c;
        }
        if (excess) {
            std::lock_guard<std::mutex> lk(g_said_mu);
            if (g_said.insert(id).second)
                fprintf(stderr, "[events] %s: no room for the longer numbers (%zu byte(s) short): left as it is\n",
                        id.c_str(), excess);
            return 0;
        }
        out.swap(fit);
    } else if (out.size() < n) {
        const size_t pad = n - out.size();
        const size_t nl = out.find('\n');
        if (nl == std::string::npos) out.append(pad, ' ');
        else out.insert(nl + 1, pad, ' ');
    }
    if (out.size() != n) return 0;
    memcpy(buf, out.data(), n);
    if (g_log) {
        std::lock_guard<std::mutex> lk(g_said_mu);
        if (g_said.insert(id).second) fprintf(stderr, "[events] %s: %d number(s) changed\n", id.c_str(), changed);
    }
    return changed;
}

// How many event changes the mods that are on bring (0: none).
extern "C" int gt5_modevents_count(void)
{
    std::call_once(g_once, collect);
    return (int)g_count;
}
