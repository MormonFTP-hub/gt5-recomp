// gt5_rules.h - [rules] rules of its own that a mod brings along (mods/<name>/rules.txt): what happens in a race, and when. The language and
// what runs it, with nothing of the game in here (linux/test_rules.cpp tries it); gt5_rules.cpp puts it to use. For whoever writes one:
// docs/RACE-RULES.md.
//
//   let armed = 0                      # a number of the mod's own, new in every race; keep instead of let: kept from race to race
//   show "Below 100" low if armed      # a line over the race
//   start                              # the race begins
//     say "Stay above 100 km/h"
//   when speed > 100                   # each time it becomes true
//     armed = 1
//   when armed and speed < 100 for 2   # .. and stays true for two seconds
//     power 20 for 6
//   every 10                           # seconds
//   always                             # at each step; dt = the seconds since the last one
//     if lap > 2
//       score = score + dt
//     else
//       score = 0
//
// A file comes from a stranger. It can read the numbers below, keep its own, and do what kDoes lists; there is no loop, no file, no address, no
// other program. What it can hold and how deep it goes is limited here, and a number that isn't one becomes 0.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace rules {

constexpr size_t kMostText = 64 << 10, kMostNodes = 4000, kMostSteps = 1000, kMostSay = 160;
constexpr int kVars = 48, kBlocks = 64, kShows = 4, kDeep = 24;

// What the race says. In English for everybody, as everything else in the file.
enum Value { SPEED, RPM, GEAR, THROTTLE, BRAKE, HANDBRAKE, STEER, BOOST, FUEL, SIDE_G, FRONT_G, SLIDE, LAP, LAPS, PLACE, CARS, LAP_TIME, LAST_LAP, BEST_LAP,
             RACE_TIME, DELTA, LAP_METRES, METRES, AHEAD, BEHIND, NEAREST, TYRES, OFF_ROAD, TOUCHED, FINISHED, DT, VALUES };
inline const char* const kValue[VALUES] = {"speed", "rpm", "gear", "throttle", "brake", "handbrake", "steer", "boost", "fuel", "side_g", "front_g", "slide",
    "lap", "laps", "place", "cars", "lap_time", "last_lap", "best_lap", "race_time", "delta", "lap_metres", "metres", "ahead", "behind", "nearest", "tyres",
    "off_road", "touched", "finished", "dt"};
struct Values { double v[VALUES] = {}; };

// What a rule can do to the car and the picture, each with its limits. Without "for" it stays until the race ends or it is said again.
enum Does { POWER, WEIGHT, VIEW, MIRROR, NOHUD, DOES };
struct Limit { const char* name; double low, high, none; bool number; };
inline const Limit kDoes[DOES] = {{"power", 0, 200, 100, true}, {"weight", -300, 1000, 0, true}, {"view", -180, 180, 0, true}, {"mirror", 0, 1, 0, false}, {"nohud", 0, 1, 0, false}};

inline double sound_number(double x) { return x == x && x > -1e15 && x < 1e15 ? x : 0.0; }

enum Op : uint8_t { NUM, VAL, VAR, NEG, NOT, ADD, SUB, MUL, DIV, LT, LE, GT, GE, EQ, NE, AND, OR, F_MIN, F_MAX, F_ABS, F_ROUND, F_FLOOR, F_SQRT, F_MOD, F_RANDOM };
struct Node { Op op; uint8_t deep; int16_t a, b; double n; };

struct Piece { std::string text; int expr = -1; int digits = -1; };         // of what is said: words, then a number. digits: -1 as it comes, 0-3, 9 = a time
typedef std::vector<Piece> Words;

struct Step { enum Kind : uint8_t { SET, SAY, DO, IF } kind; uint8_t what = 0; int a = -1, time = -1, words = -1; std::vector<Step> then, other; };
struct Block { enum Kind : uint8_t { START, WHEN, EVERY, ALWAYS } kind; int cond = -1, time = -1, line = 0; std::vector<Step> steps; };
struct Show { int words = -1, value = -1, digits = -1, cond = -1; };

// What a race has made of it so far: plain numbers, so it can be put aside and taken back whole (gt5_rewind.h, gt5_racesave.h).
struct State {
    uint32_t of;                          // of which text (Program::mark)
    uint32_t rnd;
    double var[kVars];
    float since[kBlocks];                 // when: how long it has been true; every: how long ago it ran
    uint8_t was[kBlocks];
    float amount[DOES], left[DOES];       // left: < 0 = until something else is said; 0 = not on
    uint8_t begun, over, pad[2];
};

struct Program {
    uint32_t mark = 0;
    std::string error;                    // "" = it can run; else what is wrong, with its line
    std::vector<Node> node;
    std::vector<Words> words;
    std::vector<Block> block;
    std::vector<Show> show;
    std::vector<std::string> var;
    std::vector<char> keeps;              // of each var
    std::vector<int> first;               // .. the number it begins with
    uint32_t reads = 0;                   // the values it asks for (bits)
    bool car = false;                     // it changes the car
    bool good() const { return error.empty() && mark != 0; }
};

// ---- reading it ----

class Parser {
public:
    // tr: a text of the mod in the player's language (the same text when there is no other)
    Parser(std::string_view text, const std::function<std::string(const std::string&)>& tr) : tr_(tr)
    {
        p.mark = 2166136261u;
        for (const char c : text) p.mark = (p.mark ^ (uint8_t)c) * 16777619u;
        if (!p.mark) p.mark = 1;
        if (text.size() > kMostText) { fail("the file is too long"); return; }
        if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
        while (!text.empty()) {
            const size_t e = text.find('\n');
            std::string_view l = text.substr(0, e);
            text.remove_prefix(e == std::string_view::npos ? text.size() : e + 1);
            lines_.push_back(l);
        }
        all();
    }
    Program p;

private:
    const std::function<std::string(const std::string&)>& tr_;
    std::vector<std::string_view> lines_;
    int line_ = 0;                        // the one being read, from 1
    std::string_view s_;                  // what is left of it
    int steps_ = 0, deep_ = 0, in_ = 0;       // how many steps so far; how deep in brackets, in lines moved in

    bool fail(const std::string& what)
    {
        if (p.error.empty()) p.error = line_ ? "line " + std::to_string(line_) + ": " + what : what;
        return false;
    }
    static bool letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
    static bool digit(char c) { return c >= '0' && c <= '9'; }
    void space() { while (!s_.empty() && (s_[0] == ' ' || s_[0] == '\t' || s_[0] == '\r')) s_.remove_prefix(1); if (!s_.empty() && s_[0] == '#') s_ = {}; }
    std::string_view peek()
    {
        space();
        size_t n = 0;
        if (!s_.empty() && letter(s_[0])) while (n < s_.size() && (letter(s_[n]) || digit(s_[n]))) n++;
        return s_.substr(0, n);
    }
    bool word(const char* w) { const std::string_view v = peek(); if (v != w) return false; s_.remove_prefix(v.size()); return true; }
    bool sign(const char* w) { space(); const size_t n = strlen(w); if (s_.substr(0, n) != w) return false; s_.remove_prefix(n); return true; }
    bool ended() { space(); return s_.empty(); }
    bool end() { return ended() || fail("\"" + std::string(s_.substr(0, 24)) + "\" is too much here"); }

    // How far a line is moved in; -1 = nothing on it.
    static int depth(std::string_view l)
    {
        int d = 0;
        size_t i = 0;
        for (; i < l.size() && (l[i] == ' ' || l[i] == '\t'); i++) d = l[i] == '\t' ? (d / 4 + 1) * 4 : d + 1;
        return i == l.size() || l[i] == '\r' || l[i] == '#' ? -1 : d;
    }

    static size_t apart(std::string_view a, std::string_view b)           // letters to change to make one of the other
    {
        if (a.size() > 24 || b.size() > 24) return 99;
        size_t row[26];
        for (size_t j = 0; j <= b.size(); j++) row[j] = j;
        for (size_t i = 1; i <= a.size(); i++) {
            size_t diag = row[0];
            row[0] = i;
            for (size_t j = 1; j <= b.size(); j++) {
                const size_t up = row[j];
                row[j] = std::min({up + 1, row[j - 1] + 1, diag + (a[i - 1] != b[j - 1])});
                diag = up;
            }
        }
        return row[b.size()];
    }
    bool unknown(std::string_view n)
    {
        std::string best;
        size_t d = 3;
        const auto look = [&](std::string_view k) { const size_t a = apart(n, k); if (a < d && a < n.size()) { d = a; best = k; } };
        for (const char* k : kValue) look(k);
        for (const std::string& k : p.var) look(k);
        return fail("\"" + std::string(n) + "\" isn't known" + (best.empty() ? "" : " (" + best + "?)"));
    }

    int put(Op op, int a = -1, int b = -1, double n = 0.0)
    {
        if (p.node.size() >= kMostNodes) { fail("the file is too long"); return -1; }
        const auto below = [&](int i) { return op != VAL && op != VAR && i >= 0 ? p.node[(size_t)i].deep : 0; };   // (a and b of those two are no nodes)
        const int deep = std::max(below(a), below(b)) + 1;
        if (deep > 60) { fail("too much in one line"); return -1; }
        p.node.push_back({op, (uint8_t)deep, (int16_t)a, (int16_t)b, n});
        return (int)p.node.size() - 1;
    }
    int number()
    {
        double x = 0.0, f = 0.1;
        size_t i = 0;
        for (; i < s_.size() && digit(s_[i]) && i < 15; i++) x = x * 10.0 + (s_[i] - '0');
        if (i < s_.size() && s_[i] == '.') for (i++; i < s_.size() && digit(s_[i]); i++, f *= 0.1) x += (s_[i] - '0') * f;
        s_.remove_prefix(i);
        // its unit, for whoever reads the file: 100 km/h, 30%, 5 s
        const std::string_view was = s_;
        if (sign("%")) return put(NUM, -1, -1, x);
        const std::string_view u = peek();
        const auto unit = [&](double k) { s_.remove_prefix(u.size()); x *= k; };
        if (u == "km") { unit(1.0); if (!sign("/h")) s_ = was; }
        else if (u == "mph") unit(1.609344);
        else if (u == "s" || u == "kg" || u == "m" || u == "rpm") unit(1.0);
        else if (u == "lb") unit(0.45359237);
        else s_ = was;
        return put(NUM, -1, -1, x);
    }
    int primary()
    {
        if (++deep_ > kDeep) { fail("too many brackets"); deep_--; return -1; }
        const int r = primary_();
        deep_--;
        return r;
    }
    int primary_()
    {
        space();
        if (s_.empty()) { fail("something is missing at the end"); return -1; }
        if (digit(s_[0]) || s_[0] == '.') return number();
        if (sign("-")) { const int a = primary(); return a < 0 ? -1 : put(NEG, a); }
        if (sign("(")) { const int a = either(); if (a < 0) return -1; if (!sign(")")) { fail("a ) is missing"); return -1; } return a; }
        if (word("not")) { const int a = compare(); return a < 0 ? -1 : put(NOT, a); }
        const std::string_view n = peek();
        if (n.empty()) { fail("\"" + std::string(s_.substr(0, 12)) + "\" isn't understood"); return -1; }
        static const struct { const char* name; Op op; int args; } f[] = {{"min", F_MIN, 2}, {"max", F_MAX, 2}, {"mod", F_MOD, 2}, {"random", F_RANDOM, 2},
            {"abs", F_ABS, 1}, {"round", F_ROUND, 1}, {"floor", F_FLOOR, 1}, {"sqrt", F_SQRT, 1}};
        for (const auto& k : f) {
            if (n != k.name) continue;
            s_.remove_prefix(n.size());
            if (!sign("(")) { fail(std::string(k.name) + " needs ( after it"); return -1; }
            const int a = either();
            int b = -1;
            if (a < 0) return -1;
            if (k.args == 2) { if (!sign(",")) { fail(std::string(k.name) + " needs two numbers"); return -1; } b = either(); if (b < 0) return -1; }
            if (!sign(")")) { fail("a ) is missing"); return -1; }
            return put(k.op, a, b);
        }
        for (int i = 0; i < VALUES; i++) if (n == kValue[i]) { s_.remove_prefix(n.size()); p.reads |= 1u << i; return put(VAL, i); }
        for (size_t i = 0; i < p.var.size(); i++) if (n == p.var[i]) { s_.remove_prefix(n.size()); return put(VAR, (int)i); }
        unknown(n);
        return -1;
    }
    int both(int a, Op op, int b) { return a < 0 || b < 0 ? -1 : put(op, a, b); }
    int product() { int a = primary(); while (a >= 0) { if (sign("*")) a = both(a, MUL, primary()); else if (sign("/")) a = both(a, DIV, primary()); else break; } return a; }
    int sum() { int a = product(); while (a >= 0) { if (sign("+")) a = both(a, ADD, product()); else if (sign("-")) a = both(a, SUB, product()); else break; } return a; }
    int compare()
    {
        const int a = sum();
        if (a < 0) return -1;
        static const struct { const char* s; Op op; } c[] = {{"<=", LE}, {">=", GE}, {"==", EQ}, {"!=", NE}, {"<", LT}, {">", GT}, {"=", EQ}};
        for (const auto& k : c) if (sign(k.s)) return both(a, k.op, sum());
        return a;
    }
    int all_of() { int a = compare(); while (a >= 0 && word("and")) a = both(a, AND, compare()); return a; }
    int either() { int a = all_of(); while (a >= 0 && word("or")) a = both(a, OR, all_of()); return a; }

    // "for 5": the seconds; -1 = it isn't there, -2 = it is wrong
    int time() { if (!word("for")) return -1; const int a = sum(); return a < 0 ? -2 : a; }

    // The words between " and ", with {numbers} in them.
    bool quoted(std::string* out)
    {
        space();
        if (s_.empty() || s_[0] != '"') return fail("words in \" \" are missing");
        const size_t e = s_.find('"', 1);
        if (e == std::string_view::npos) return fail("a \" is missing at the end");
        if (e - 1 > kMostSay) return fail("the words are too long");
        *out = std::string(s_.substr(1, e - 1));
        s_.remove_prefix(e + 1);
        for (const char c : *out) if ((unsigned char)c < ' ') return fail("a character that can't be shown");
        return true;
    }
    int split(const std::string& t)
    {
        Words w;
        std::string_view r = t;
        const std::string_view rest = s_;
        while (true) {
            const size_t o = r.find('{');
            Piece k;
            k.text = std::string(r.substr(0, o));
            if (o == std::string_view::npos) { w.push_back(k); break; }
            const size_t e = r.find('}', o);
            if (e == std::string_view::npos) { fail("a } is missing"); return -1; }
            std::string_view in = r.substr(o + 1, e - o - 1);
            if (const size_t c = in.find(':'); c != std::string_view::npos) {
                const std::string_view f = in.substr(c + 1);
                if (f == "time") k.digits = 9;
                else if (f.size() == 1 && f[0] >= '0' && f[0] <= '3') k.digits = f[0] - '0';
                else { fail("after : comes 0, 1, 2, 3 or time"); return -1; }
                in = in.substr(0, c);
            }
            s_ = in;
            k.expr = either();
            if (k.expr < 0 || !end()) return -1;
            w.push_back(k);
            r.remove_prefix(e + 1);
        }
        s_ = rest;
        p.words.push_back(w);
        return (int)p.words.size() - 1;
    }
    int words()
    {
        std::string t;
        if (!quoted(&t)) return -1;
        const std::string other = tr_ ? tr_(t) : t;
        if (other != t && other.size() <= kMostSay * 2) {                     // a translation with a slip in it: the file's own words
            const std::string was = p.error;
            const size_t nodes = p.node.size();
            const uint32_t reads = p.reads;
            const std::string_view rest = s_;
            const int n = split(other);
            if (n >= 0) return n;
            p.error = was; p.node.resize(nodes); p.reads = reads; s_ = rest;
        }
        return split(t);
    }

    bool step(std::vector<Step>* to, int in)
    {
        if (++steps_ > (int)kMostSteps) return fail("the file is too long");
        Step s;
        if (word("if")) {
            s.kind = Step::IF;
            s.a = either();
            if (s.a < 0 || !end() || !inner(&s.then, in)) return false;
            if (line_ < (int)lines_.size() && next_word(in, "else")) {
                line_++;
                s_ = lines_[line_ - 1];
                word("else");
                if (!end() || !inner(&s.other, in)) return false;
            }
            to->push_back(std::move(s));
            return true;
        }
        if (word("say")) {
            s.kind = Step::SAY;
            s.words = words();
            if (s.words < 0 || (s.time = time()) == -2 || !end()) return false;
            to->push_back(std::move(s));
            return true;
        }
        for (int i = 0; i < DOES; i++) {
            if (!word(kDoes[i].name)) continue;
            s.kind = Step::DO;
            s.what = (uint8_t)i;
            if (kDoes[i].number) s.a = sum();
            else { s.a = word("off") ? put(NUM, -1, -1, 0.0) : put(NUM, -1, -1, 1.0); }
            if (s.a < 0 || (s.time = time()) == -2 || !end()) return false;
            if (i == POWER || i == WEIGHT) p.car = true;
            to->push_back(std::move(s));
            return true;
        }
        const std::string_view n = peek();
        if (n.empty()) return fail("\"" + std::string(s_.substr(0, 12)) + "\" isn't understood");
        for (size_t i = 0; i < p.var.size(); i++) {
            if (n != p.var[i]) continue;
            s_.remove_prefix(n.size());
            if (!sign("=")) return fail("= is missing after " + p.var[i]);
            s.kind = Step::SET;
            s.what = (uint8_t)i;
            s.a = either();
            if (s.a < 0 || !end()) return false;
            to->push_back(std::move(s));
            return true;
        }
        for (const char* k : kValue) if (n == k) return fail("\"" + std::string(n) + "\" is the game's own and can't be set");
        s_.remove_prefix(n.size());
        if (sign("=") ) return fail("\"" + std::string(n) + "\" needs a line \"let " + std::string(n) + " = 0\" at the top");
        return fail("\"" + std::string(n) + "\" isn't something a rule can do");
    }
    // The next line with something on it begins with w and is moved in as far as this one. Goes to it (line_ is then the one before it).
    bool next_word(int in, const char* w)
    {
        for (size_t i = (size_t)line_; i < lines_.size(); i++) {
            const int d = depth(lines_[i]);
            if (d < 0) continue;
            const std::string_view keep = s_;
            s_ = lines_[i];
            const bool yes = d == in && peek() == w;
            s_ = keep;
            if (yes) line_ = (int)i;
            return yes;
        }
        return false;
    }
    // What stands below a line that is moved in by `in`: all lines further in than that, the same distance each.
    bool inner(std::vector<Step>* to, int in)
    {
        if (++in_ > kDeep) { in_--; return fail("too far in"); }
        const int from = line_;
        int here = -1;
        while (line_ < (int)lines_.size()) {
            const int d = depth(lines_[line_]);
            if (d < 0) { line_++; continue; }
            if (d <= in) break;
            line_++;
            if (here < 0) here = d;
            s_ = lines_[line_ - 1];
            if (d != here) { in_--; return fail("this line doesn't stand below the one before it"); }
            if (!step(to, d)) { in_--; return false; }
        }
        in_--;
        if (here < 0) { line_ = from; return fail("nothing stands below it (move the lines in by two spaces)"); }
        return true;
    }

    bool variable(bool keep)
    {
        const std::string n(peek());
        if (n.empty()) return fail("a name is missing");
        s_.remove_prefix(n.size());
        if (n.size() > 24) return fail("the name is too long");
        for (const std::string& k : p.var) if (k == n) return fail("\"" + n + "\" is there twice");
        for (const char* k : kValue) if (n == k) return fail("\"" + n + "\" is a name of the game's");
        for (const char* k : {"let", "keep", "show", "start", "when", "every", "always", "if", "else", "say", "for", "and", "or", "not", "off", "min", "max", "mod",
                              "random", "abs", "round", "floor", "sqrt", "power", "weight", "view", "mirror", "nohud", "km", "mph", "s", "kg", "m", "rpm", "lb",
                              "sound", "rain", "grip"})                       // the last three: for later
            if (n == k) return fail("\"" + n + "\" can't be a name");
        if ((int)p.var.size() >= kVars) return fail("too many names");
        if (!sign("=")) return fail("= is missing after " + n);
        const int a = sum();                                                  // (names above it may stand in it)
        if (a < 0 || !end()) return false;
        p.var.push_back(n);
        p.keeps.push_back(keep);
        p.first.push_back(a);
        return true;
    }

    bool all()
    {
        for (line_ = 1; line_ <= (int)lines_.size(); line_++) {
            const int d = depth(lines_[line_ - 1]);
            if (d < 0) continue;
            s_ = lines_[line_ - 1];
            if (d > 0) return fail("this line stands below nothing");
            if (word("let")) { if (!variable(false)) return false; continue; }
            if (word("keep")) { if (!variable(true)) return false; continue; }
            if (word("show")) {
                Show w;
                if ((int)p.show.size() >= kShows) return fail("too many lines to show");
                w.words = words();
                if (w.words < 0) return false;
                if (!ended() && peek() != "if") {
                    if (peek() == "time") { word("time"); w.digits = 9; }
                    w.value = sum();
                    if (w.value < 0) return false;
                }
                if (word("if") && (w.cond = either()) < 0) return false;
                if (!end()) return false;
                p.show.push_back(w);
                continue;
            }
            Block b;
            b.line = line_;
            if (word("start")) b.kind = Block::START;
            else if (word("always")) b.kind = Block::ALWAYS;
            else if (word("when")) {
                b.kind = Block::WHEN;
                b.cond = either();
                if (b.cond < 0 || (b.time = time()) == -2) return false;
            } else if (word("every")) {
                b.kind = Block::EVERY;
                b.time = sum();
                if (b.time < 0) return false;
            } else return fail("\"" + std::string(s_.substr(0, 16)) + "\" isn't understood (let, keep, show, start, when, every or always)");
            if (!end()) return false;
            if ((int)p.block.size() >= kBlocks) return fail("too many rules");
            if (!inner(&b.steps, 0)) return false;
            p.block.push_back(std::move(b));
        }
        line_ = 0;
        return !p.block.empty() || !p.show.empty() || fail("there is no rule in it");
    }
};

inline Program read(std::string_view text, const std::function<std::string(const std::string&)>& tr = nullptr) { return Parser(text, tr).p; }

// ---- running it ----

struct Said { std::string text; double seconds; };
struct Effect { double power = 1.0, kilos = 0.0, turn = 0.0; bool mirror = false, nohud = false; };     // turn: radians

class Race {
public:
    Race(const Program& p, State& s, const Values& v) : p_(p), s_(s), v_(v) {}

    double value(int i) const
    {
        if (i < 0) return 0.0;
        const Node& n = p_.node[(size_t)i];
        switch (n.op) {
        case NUM: return n.n;
        case VAL: return sound_number(v_.v[n.a]);
        case VAR: return s_.var[n.a];
        case NEG: return -value(n.a);
        case NOT: return value(n.a) == 0.0;
        case AND: return value(n.a) != 0.0 && value(n.b) != 0.0;
        case OR: return value(n.a) != 0.0 || value(n.b) != 0.0;
        case F_ABS: return fabs(value(n.a));
        case F_ROUND: return floor(value(n.a) + 0.5);
        case F_FLOOR: return floor(value(n.a));
        case F_SQRT: { const double a = value(n.a); return a > 0.0 ? sqrt(a) : 0.0; }
        default: break;
        }
        const double a = value(n.a), b = value(n.b);
        switch (n.op) {
        case ADD: return sound_number(a + b);
        case SUB: return sound_number(a - b);
        case MUL: return sound_number(a * b);
        case DIV: return b == 0.0 ? 0.0 : sound_number(a / b);
        case LT: return a < b;
        case LE: return a <= b;
        case GT: return a > b;
        case GE: return a >= b;
        case EQ: return fabs(a - b) < 1e-9;
        case NE: return fabs(a - b) >= 1e-9;
        case F_MIN: return a < b ? a : b;
        case F_MAX: return a > b ? a : b;
        case F_MOD: return b == 0.0 ? 0.0 : sound_number(a - b * floor(a / b));
        case F_RANDOM: {
            uint32_t x = s_.rnd ? s_.rnd : 0x9E3779B9u;
            x ^= x << 13; x ^= x >> 17; x ^= x << 5;
            s_.rnd = x;
            return sound_number(a + (b - a) * (x / 4294967296.0));
        }
        default: return 0.0;
        }
    }

    static std::string number(double x, int digits)
    {
        char b[48];
        if (digits == 9) {
            const bool less = x < 0.0;
            const long long ms = (long long)floor(fabs(x) * 1000.0 + 0.5), m = ms / 60000;
            if (m) snprintf(b, sizeof b, "%s%lld:%02lld.%03lld", less ? "-" : "", m, ms / 1000 % 60, ms % 1000);
            else snprintf(b, sizeof b, "%s%lld.%03lld", less ? "-" : "", ms / 1000, ms % 1000);
            return b;
        }
        if (digits < 0) digits = fabs(x - floor(x + 0.5)) < 1e-6 ? 0 : 1;
        snprintf(b, sizeof b, "%.*f", digits, x);
        if (b[0] == '-' && strspn(b + 1, "0.") == strlen(b + 1)) return b + 1;   // no "-0"
        return b;
    }
    std::string words(int i) const
    {
        std::string t;
        if (i < 0) return t;
        for (const Piece& k : p_.words[(size_t)i]) { t += k.text; if (k.expr >= 0) t += number(value(k.expr), k.digits); }
        return t;
    }

    // A race begins: everything new but what is kept (kept: a number for each name, as many as there are).
    void begin(const double* kept, uint32_t seed)
    {
        memset(&s_, 0, sizeof s_);
        s_.of = p_.mark;
        s_.rnd = seed | 1u;
        for (size_t i = 0; i < p_.var.size(); i++) s_.var[i] = kept && p_.keeps[i] ? sound_number(kept[i]) : value(p_.first[i]);
        for (int i = 0; i < DOES; i++) s_.amount[i] = (float)kDoes[i].none;
    }

    // One step of the race.
    void drive(std::vector<Said>* said)
    {
        const float dt = (float)std::min(std::max(v_.v[DT], 0.0), 1.0);
        for (int i = 0; i < DOES; i++)
            if (s_.left[i] > 0.0f && (s_.left[i] -= dt) <= 0.0f) { s_.left[i] = 0.0f; s_.amount[i] = (float)kDoes[i].none; }
        const bool first = !s_.begun;
        s_.begun = 1;
        for (size_t i = 0; i < p_.block.size(); i++) {
            const Block& b = p_.block[i];
            bool run = false;
            switch (b.kind) {
            case Block::START: run = first; break;
            case Block::ALWAYS: run = true; break;
            case Block::EVERY: {
                const double n = std::max(value(b.time), 0.1);
                s_.since[i] += dt;
                if ((run = s_.since[i] >= n)) s_.since[i] = (float)std::min(s_.since[i] - n, n);
                break;
            }
            case Block::WHEN: {
                bool yes = value(b.cond) != 0.0;
                if (b.time >= 0) {
                    s_.since[i] = yes ? s_.since[i] + dt : 0.0f;
                    yes = yes && s_.since[i] >= value(b.time);
                }
                run = yes && !s_.was[i];
                s_.was[i] = yes;
                break;
            }
            }
            if (run) steps(b.steps, said);
        }
        if (v_.v[FINISHED] != 0.0) for (int i = 0; i < DOES; i++) { s_.left[i] = 0.0f; s_.amount[i] = (float)kDoes[i].none; }     // the race is over
    }

    // What the car and the picture have now, on top of what e has.
    void effect(Effect* e) const
    {
        const auto now = [this](int i) { return s_.left[i] != 0.0f ? (double)s_.amount[i] : kDoes[i].none; };
        e->power *= now(POWER) / 100.0;
        e->kilos += now(WEIGHT);
        e->turn += now(VIEW) * (3.14159265358979 / 180.0);
        e->mirror = e->mirror || now(MIRROR) != 0.0;
        e->nohud = e->nohud || now(NOHUD) != 0.0;
    }

    // Line i over the race: its name and its number. false = not now.
    bool show(size_t i, std::string* name, std::string* num) const
    {
        const Show& w = p_.show[i];
        if (w.cond >= 0 && value(w.cond) == 0.0) return false;
        *name = words(w.words);
        *num = w.value < 0 ? "" : number(value(w.value), w.digits);
        return true;
    }

private:
    const Program& p_;
    State& s_;
    const Values& v_;

    void steps(const std::vector<Step>& l, std::vector<Said>* said)
    {
        for (const Step& s : l) {
            switch (s.kind) {
            case Step::SET: s_.var[s.what] = sound_number(value(s.a)); break;
            case Step::SAY: if (said && said->size() < 8) said->push_back({words(s.words), s.time >= 0 ? std::min(std::max(value(s.time), 1.0), 20.0) : 4.0}); break;
            case Step::IF: steps(value(s.a) != 0.0 ? s.then : s.other, said); break;
            case Step::DO: {
                const Limit& k = kDoes[s.what];
                const double a = std::min(std::max(value(s.a), k.low), k.high), t = s.time >= 0 ? value(s.time) : -1.0;
                s_.amount[s.what] = (float)a;
                s_.left[s.what] = a == k.none || (s.time >= 0 && t <= 0.0) ? 0.0f : s.time >= 0 ? (float)std::min(t, 3600.0) : -1.0f;
                break;
            }
            }
        }
    }
};

}  // namespace rules
