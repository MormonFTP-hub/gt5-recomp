// gt5_owncar.h - a car of the player's own as a car of the game: the rules, without the game (gt5_owncar.cpp has the game's side).
//
// A folder in GT5\mods with a car.txt is a car. It starts from a car of the game, its donor, and gets rows of its own in the car
// database: new rows behind the game's, never one of the game's changed. The tables come from the player's own game each time it
// starts (plain, updated, with another mod's tables), so nothing of the game's is kept or shared.
//
//   car.txt  ->  Spec  ->  give_numbers()  ->  build(): the tables, the dealership's list and one script, with the cars in them
//
// The formats (seen in the files of Europe 1.00 and 2.11 and in a mod that adds cars the same way; all big-endian):
//   .dbt  "GTDB", 4 x u16 flags (bit 0 of the first: packed rows), rows, row length, (id, offset) sorted by id, the rows
//   .idi  "GTID", labels, 0, table number, (label offset, id) sorted by the label's length and then its letters, the labels
//   .sdb  "GTST", strings, 2 numbers, offsets, the strings; a row names a string by its place in this list
//   PartsInfo.tbi / .tbd   every part a car can have: (car, offset, size, 0) sorted by car / count, 0, (table, row, stage, 0)...
//   .rt2  "RT04", little-endian: the texts of the game's pages, each page sorted by key
// Every reader checks what it reads against the file's size. A file that isn't as expected: no own cars, the game as it is.
// Tests: linux/test_owncar.cpp. Why it is done this way: wip_v0102\deck1221\sixty\newcar\DESIGN.md.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <atomic>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "gt5_specdb_rows.h"
#include "gt5_splitbots.h"

namespace owncar {

typedef std::vector<uint8_t> Bytes;

inline uint32_t be16(const uint8_t* p) { return (uint32_t)p[0] << 8 | p[1]; }
inline uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
inline uint32_t le32(const uint8_t* p) { return (uint32_t)p[3] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0]; }
inline void w16(uint8_t* p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
inline void w32(uint8_t* p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
inline void add32(Bytes& b, uint32_t v) { const size_t n = b.size(); b.resize(n + 4); w32(&b[n], v); }
inline uint32_t hash_of(const std::string& s) { uint32_t h = 2166136261u; for (char c : s) h = (h ^ (uint8_t)c) * 16777619u; return h; }

// ---- the tables ----------------------------------------------------------------------------------------------------------------

struct Rows {                                     // a .dbt, unpacked
    uint32_t len = 0;
    std::vector<std::pair<uint32_t, Bytes>> r;    // sorted by id; several rows may have one id (a car's colours)

    bool read(const Bytes& f)
    {
        gt5specdb::Dbt t;
        r.clear();
        if (f.empty() || !t.open(f.data(), f.size())) return false;
        len = t.len;
        r.resize(t.count);
        for (uint32_t i = 0; i < t.count; i++) {
            r[i].first = t.id_at(i);
            if (!t.row_at(i, &r[i].second) || (i && r[i].first < r[i - 1].first)) return false;
        }
        return true;
    }
    size_t at(uint32_t id) const
    {
        const auto it = std::lower_bound(r.begin(), r.end(), id, [](const auto& a, uint32_t v) { return a.first < v; });
        return it != r.end() && it->first == id ? (size_t)(it - r.begin()) : (size_t)-1;
    }
    const Bytes* get(uint32_t id) const { const size_t i = at(id); return i == (size_t)-1 ? nullptr : &r[i].second; }
    void add(uint32_t id, Bytes b)
    {
        const auto it = std::upper_bound(r.begin(), r.end(), id, [](uint32_t v, const auto& a) { return v < a.first; });
        r.insert(it, {id, std::move(b)});
    }
    Bytes write() const                           // rows as they are, not packed: flags 8, as the mod that does the same writes them
    {
        Bytes o = {'G', 'T', 'D', 'B', 0, 8, 0, 8};
        o.reserve(16 + r.size() * (8 + (size_t)len));
        add32(o, (uint32_t)r.size());
        add32(o, len);
        for (size_t i = 0; i < r.size(); i++) { add32(o, r[i].first); add32(o, (uint32_t)(i * len)); }
        for (const auto& x : r) o.insert(o.end(), x.second.begin(), x.second.end());
        return o;
    }
};

struct Labels {                                   // a .idi
    uint32_t table = 0;
    std::vector<std::pair<std::string, uint32_t>> l;

    static bool before(const std::string& a, const std::string& b)
    {
        return a.size() != b.size() ? a.size() < b.size() : memcmp(a.data(), b.data(), a.size()) < 0;
    }
    bool read(const Bytes& f)
    {
        l.clear();
        if (f.size() < 16 || memcmp(&f[0], "GTID", 4) != 0) return false;
        const uint32_t n = be32(&f[4]);
        table = be32(&f[12]);
        const uint64_t base = 16 + 8ull * n;
        if (base > f.size()) return false;
        for (uint32_t i = 0; i < n; i++) {
            const uint64_t o = base + be32(&f[16 + 8ull * i]);
            if (o + 2 > f.size()) return false;
            const uint32_t k = be16(&f[o]);
            if (!k || o + 2 + k > f.size()) return false;
            l.emplace_back(std::string((const char*)&f[o + 2], k - 1), be32(&f[20 + 8ull * i]));
        }
        return true;
    }
    const uint32_t* get(const std::string& s) const { for (const auto& x : l) if (x.first == s) return &x.second; return nullptr; }
    const std::string* of(uint32_t id) const { for (const auto& x : l) if (x.second == id) return &x.first; return nullptr; }
    void add(const std::string& s, uint32_t id)
    {
        l.insert(std::upper_bound(l.begin(), l.end(), s, [](const std::string& v, const auto& a) { return before(v, a.first); }), {s, id});
    }
    Bytes write() const
    {
        Bytes o = {'G', 'T', 'I', 'D'}, t;
        add32(o, (uint32_t)l.size());
        add32(o, 0);
        add32(o, table);
        for (const auto& x : l) {
            add32(o, (uint32_t)t.size());
            add32(o, x.second);
            t.push_back((uint8_t)((x.first.size() + 1) >> 8));
            t.push_back((uint8_t)(x.first.size() + 1));
            t.insert(t.end(), x.first.begin(), x.first.end());
            t.push_back(0);
            if (t.size() & 1) t.push_back(0);
        }
        o.insert(o.end(), t.begin(), t.end());
        return o;
    }
};

struct Strings {                                  // a .sdb
    uint32_t k1 = 0, k2 = 0;
    std::vector<std::string> s;

    bool read(const Bytes& f)
    {
        s.clear();
        if (f.size() < 16 || memcmp(&f[0], "GTST", 4) != 0) return false;
        const uint32_t n = be32(&f[4]);
        k1 = be32(&f[8]);
        k2 = be32(&f[12]);
        const uint64_t base = 16 + 4ull * n;
        if (base > f.size()) return false;
        for (uint32_t i = 0; i < n; i++) {
            const uint64_t o = base + be32(&f[16 + 4ull * i]);
            if (o + 2 > f.size()) return false;
            const uint32_t k = be16(&f[o]);
            if (!k || o + 2 + k > f.size()) return false;
            s.emplace_back((const char*)&f[o + 2], k - 1);
        }
        return true;
    }
    uint32_t add(const std::string& v)
    {
        for (size_t i = from; i < s.size(); i++) if (s[i] == v) return (uint32_t)i;
        if (from == (size_t)-1) from = s.size();
        s.push_back(v);
        return (uint32_t)s.size() - 1;
    }
    Bytes write() const
    {
        Bytes o = {'G', 'T', 'S', 'T'}, t;
        add32(o, (uint32_t)s.size());
        add32(o, k1);
        add32(o, k2);
        for (const std::string& v : s) {
            add32(o, (uint32_t)t.size());
            t.push_back((uint8_t)((v.size() + 1) >> 8));
            t.push_back((uint8_t)(v.size() + 1));
            t.insert(t.end(), v.begin(), v.end());
            t.push_back(0);
            if (t.size() & 1) t.push_back(0);
        }
        o.insert(o.end(), t.begin(), t.end());
        return o;
    }
private:
    size_t from = (size_t)-1;                     // the first string of ours
};

struct Part { uint32_t table, row, stage; };
struct Parts {                                    // PartsInfo.tbi and .tbd
    uint8_t head[16] = {};
    uint32_t version = 0;
    std::map<uint32_t, std::vector<Part>> cars;

    bool read(const Bytes& i, const Bytes& d)
    {
        cars.clear();
        if (i.size() < 32 || memcmp(&i[0], "GTST", 4) != 0 || be32(&i[16]) != 0xFFFFFFFFu) return false;
        memcpy(head, &i[0], 16);
        const uint32_t n = be32(&i[20]);
        version = be32(&i[28]);
        if (32 + 16ull * n > i.size()) return false;
        for (uint32_t k = 0; k < n; k++) {
            const uint8_t* const e = &i[32 + 16ull * k];
            const uint64_t at = be32(e + 4), size = be32(e + 8);
            if (size < 8 || at + size > d.size() || be32(&d[at]) * 16ull + 8 != size) return false;
            std::vector<Part>& p = cars[be32(e)];
            for (uint64_t o = at + 8; o < at + size; o += 16) p.push_back({be32(&d[o]), be32(&d[o + 4]), be32(&d[o + 8])});
        }
        return true;
    }
    void write(Bytes* i, Bytes* d) const
    {
        i->assign(head, head + 16);
        d->clear();
        size_t most = 0;
        for (const auto& c : cars) most = std::max(most, 8 + 16 * c.second.size());
        add32(*i, 0xFFFFFFFFu);
        add32(*i, (uint32_t)cars.size());
        add32(*i, (uint32_t)most);
        add32(*i, version);
        for (const auto& c : cars) {
            add32(*i, c.first);
            add32(*i, (uint32_t)d->size());
            add32(*i, (uint32_t)(8 + 16 * c.second.size()));
            add32(*i, 0);
            add32(*d, (uint32_t)c.second.size());
            add32(*d, 0);
            for (const Part& p : c.second) { add32(*d, p.table); add32(*d, p.row); add32(*d, p.stage); add32(*d, 0); }
        }
    }
};

// ---- the game's texts ----------------------------------------------------------------------------------------------------------

// More lines for the pages of a .rt2: page -> (key, text). "" when the file has none of these pages, or isn't one.
// The lines of a page lie together and sorted, so such a page is written anew behind everything else.
inline Bytes more_texts(const uint8_t* f, size_t size, const std::map<std::string, std::map<std::string, std::string>>& more)
{
    if (size < 16 || memcmp(f, "RT04", 4) != 0) return {};
    const uint32_t pages = le32(f + 12);
    if (16 + 16ull * pages > size) return {};
    const auto text = [&](uint32_t at) { std::string s; while (at < size && f[at]) s += (char)f[at++]; return s; };
    Bytes o;
    const auto put = [&o](size_t at, uint32_t v) { for (int i = 0; i < 4; i++) o[at + i] = (uint8_t)(v >> 8 * i); };
    for (uint32_t i = 0; i < pages; i++) {
        const uint8_t* const h = f + 16 + 16ull * i;
        const auto m = more.find(text(le32(h)));
        if (m == more.end() || m->second.empty()) continue;
        const uint32_t n = le32(h + 4), at = le32(h + 8);
        if (at + 12ull * n > size) return {};
        struct Line { std::string key; uint32_t no, k, t; const std::string* own; };
        std::vector<Line> l;
        uint32_t top = 0;
        for (uint32_t j = 0; j < n; j++) {
            const uint8_t* const e = f + at + 12ull * j;
            const std::string key = text(le32(e + 4));
            top = std::max(top, le32(e));
            if (!m->second.count(key)) l.push_back({key, le32(e), le32(e + 4), le32(e + 8), nullptr});
        }
        for (const auto& x : m->second) l.push_back({x.first, ++top, 0, 0, &x.second});
        std::stable_sort(l.begin(), l.end(), [](const Line& a, const Line& b) { return a.key < b.key; });
        if (o.empty()) o.assign(f, f + size);
        for (Line& x : l) if (x.own) {
            x.k = (uint32_t)o.size();
            o.insert(o.end(), x.key.begin(), x.key.end()); o.push_back(0);
            x.t = (uint32_t)o.size();
            o.insert(o.end(), x.own->begin(), x.own->end()); o.push_back(0);
        }
        while (o.size() & 15) o.push_back(0);
        const size_t to = o.size();
        o.resize(to + 12 * l.size());
        for (size_t j = 0; j < l.size(); j++) { put(to + 12 * j, l[j].no); put(to + 12 * j + 4, l[j].k); put(to + 12 * j + 8, l[j].t); }
        put(16 + 16ull * i + 4, (uint32_t)l.size());
        put(16 + 16ull * i + 8, (uint32_t)to);
    }
    return o;
}

// ---- car.txt -------------------------------------------------------------------------------------------------------------------

struct Spec {
    std::string id, donor, name, brief, maker, country, text, engine, engine_sound, gearbox, drivetrain, curve;
    std::vector<std::string> example;                             // the example's body: axles, wheel, width, height (scripts/car_example.py)
    int year = 0, level = -1;
    bool arcade = true, dealer = true;
    std::vector<std::pair<std::string, std::string>> figures;     // weight, power...: as in car.txt, in its order
    std::vector<std::string> unknown;                             // lines nothing is known of
};

inline std::string trim(const std::string& s)
{
    size_t a = 0, b = s.size();
    while (a < b && (unsigned char)s[a] <= ' ') a++;
    while (b > a && (unsigned char)s[b - 1] <= ' ') b--;
    return s.substr(a, b - a);
}
inline std::string low(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c + 32); return s; }
inline std::string plain_id(const std::string& s)                 // letters, digits and _, at most 24
{
    std::string o;
    for (char c : low(s)) if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += c; else if (!o.empty() && o.back() != '_') o += '_';
    while (!o.empty() && o.back() == '_') o.pop_back();
    if (o.empty()) { char b[16]; snprintf(b, sizeof b, "c%08x", hash_of(s)); o = b; }
    const auto digit = [&](size_t k) { return o[k] >= '0' && o[k] <= '9'; };
    if (o.size() > 3 && o[o.size() - 3] == '_' && digit(o.size() - 2) && digit(o.size() - 1)) o.erase(o.size() - 3, 1);       // red_01 is red's second colour
    if (o.size() > 24) { char b[16]; snprintf(b, sizeof b, "%06x", hash_of(o) & 0xFFFFFF); o = o.substr(0, 18) + b; }
    // Windows has no folder of these names.
    if (o == "con" || o == "aux" || o == "nul" || o == "prn" || (o.size() == 4 && digit(3) && (o.compare(0, 3, "com") == 0 || o.compare(0, 3, "lpt") == 0))) o += "_car";
    return o;
}
inline std::vector<std::string> four_sizes(const std::string& v)     // "1.84 0.234 1.40 1.40", metres; anything else is nothing
{
    std::vector<std::string> o(1);
    for (char c : v) {
        if (c == ' ') { if (!o.back().empty()) o.emplace_back(); }
        else if (((c >= '0' && c <= '9') || c == '.') && o.back().size() < 8) o.back() += c;
        else return {};
    }
    if (o.back().empty()) o.pop_back();
    return o.size() == 4 ? o : std::vector<std::string>();
}
// The lengths of a car, mm: where its chassis row has them (some stand there twice, for a few cars with another number), and what a car can have.
struct Length { const char* key; size_t at, again; uint32_t least, most; };
inline const Length* length_of(const std::string& k)
{
    static const Length all[] = {{"wheelbase", 4, 0, 1000, 5000}, {"track_front", 18, 0, 800, 2300}, {"track_rear", 20, 0, 800, 2300},
                                 {"length", 0, 8, 1500, 7000}, {"width", 22, 24, 800, 3000}, {"height", 2, 10, 400, 2600}};
    for (const Length& l : all) if (k == l.key) return &l;
    return nullptr;
}
inline bool is_figure(const std::string& k)
{
    static const char* const all[] = {"weight", "power", "torque", "rev_limit", "drag", "front_weight", "final_drive", "gear_max_speed", "price"};
    for (const char* a : all) if (k == a) return true;
    if (length_of(k)) return true;
    return k.size() == 5 && k.compare(0, 4, "gear") == 0 && k[4] >= '1' && k[4] <= '8';
}

inline Spec read_spec(const std::string& file, const std::string& folder)
{
    Spec s;
    size_t b = file.size() >= 3 && !memcmp(file.data(), "\xEF\xBB\xBF", 3) ? 3 : 0;
    while (b < file.size()) {
        size_t e = file.find('\n', b);
        if (e == std::string::npos) e = file.size();
        const std::string line = trim(file.substr(b, e - b));
        b = e + 1;
        const size_t q = line.find('=');
        if (line.empty() || line[0] == '#') continue;
        const std::string k = low(trim(line.substr(0, q))), v = q == std::string::npos ? "" : trim(line.substr(q + 1));
        if (v.empty()) { if (q == std::string::npos) s.unknown.push_back(line); continue; }     // "name =": not filled in
        const bool on = v != "0" && low(v) != "no";
        if (k == "id") s.id = plain_id(v);
        else if (k == "donor") s.donor = v;
        else if (k == "name") s.name = v.substr(0, 120);
        else if (k == "short") s.brief = v.substr(0, 120);
        else if (k == "maker") s.maker = v.substr(0, 60);
        else if (k == "country") s.country = v;
        else if (k == "text") s.text = v.substr(0, 4000);
        else if (k == "engine") s.engine = v;
        else if (k == "engine_sound") s.engine_sound = v;
        else if (k == "gearbox") s.gearbox = v;
        else if (k == "drivetrain") s.drivetrain = v;
        else if (k == "curve") s.curve = v;
        else if (k == "year") s.year = atoi(v.c_str());
        else if (k == "level") s.level = std::min(40, std::max(0, atoi(v.c_str())));
        else if (k == "arcade") s.arcade = on;
        else if (k == "dealer") s.dealer = on;
        else if (k == "example_body") s.example = four_sizes(v);
        else if (is_figure(k)) s.figures.emplace_back(k, v);
        else if (k != "colours") s.unknown.push_back(k);          // colours: own3d's, with a body.glb
    }
    if (s.id.empty()) s.id = plain_id(folder);
    if (s.name.empty()) s.name = folder;
    if (s.brief.empty()) s.brief = s.name;
    return s;
}

// "980", "x1.2", "+50", "-50", with a unit behind it. false: not a figure.
inline bool figure(const std::string& key, const std::string& v, double was, double* out)
{
    const char* p = v.c_str();
    char op = 0;
    if (*p == 'x' || *p == 'X' || *p == '*') { op = 'x'; p++; }
    else if (*p == '+' || *p == '-') op = *p++;
    while (*p == ' ') p++;
    if (!(*p >= '0' && *p <= '9') && *p != '.') return false;
    double n = 0, f = 1;                                          // by hand: strtod goes by the PC's language
    for (; *p >= '0' && *p <= '9'; p++) n = n * 10 + (*p - '0');
    if (*p == '.' || *p == ',') for (p++; *p >= '0' && *p <= '9'; p++) n += (*p - '0') * (f /= 10);
    const std::string unit = low(trim(p));
    if (op != 'x' && length_of(key)) {
        if (unit == "cm") n *= 10;
        else if (unit == "m" || (unit.empty() && !op && n < 10)) n *= 1000;      // "2.45": nobody means millimetres
        else if (unit == "in") n *= 25.4;
        else if (unit == "%") n = was * n / 100;
        else if (unit != "mm" && !unit.empty()) return false;
    } else if (op != 'x' && !unit.empty()) {
        if (unit == "hp" || unit == "bhp") n *= 1.01387;          // the game counts in PS and kgfm
        else if (unit == "kw") n *= 1.35962;
        else if (unit == "nm") n /= 9.80665;
        else if (unit == "lbft" || unit == "lb-ft" || unit == "ft-lb") n *= 0.138255;
        else if (unit == "lb" || unit == "lbs") n *= 0.453592;
        else if (unit == "mph") n *= 1.609344;
        else if (unit == "%") { if (op) n = was * n / 100; else n = was * n / 100; }
        else if (unit != "ps" && unit != "kgfm" && unit != "kg" && unit != "rpm" && unit != "km/h" && unit != "cr") return false;
    }
    *out = op == 'x' ? was * n : op == '+' ? was + n : op == '-' ? was - n : n;
    return *out >= 0;
}

inline double held(double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; }

// The most power (PS) or torque (kgfm) of an engine row's curve.
inline double of_curve(const Bytes& e, bool power)
{
    const int n = e[87] < 1 || e[87] > 24 ? 24 : e[87];
    double best = 0;
    for (int i = 0; i < n; i++) {
        const double t = be16(&e[34 + 2 * i]) / 100.0;
        best = std::max(best, power ? t * e[88 + i] * 100.0 / 716.2 : t);
    }
    return best;
}

struct CarRows { Bytes *car, *chassis, *engine, *drivetrain, *gear; };

// One figure of car.txt into the car's own rows. The places are those of the car editor (gt5_carstats.cpp). nullptr, or why not.
inline const char* put_figure(const std::string& k, const std::string& v, const CarRows& r)
{
    double now = 0;
    Bytes &c = *r.car, &ch = *r.chassis, &e = *r.engine, &g = *r.gear;
    const char* const no = "isn't a number";
    if (k == "price") {
        if (!figure(k, v, be32(&c[8]), &now)) return no;
        w32(&c[8], (uint32_t)held(now, 1, 20000000));             // the most money a player can have
    } else if (k == "weight") {
        if (!figure(k, v, be16(&ch[6]), &now)) return no;
        const uint32_t w = (uint32_t)held(now + 0.5, 50, 20000);
        w16(&ch[6], w);
        if (be16(&ch[12])) w16(&ch[12], w);
    } else if (k == "front_weight") {
        if (!figure(k, v, ch[34], &now)) return no;
        ch[34] = (uint8_t)held(now + 0.5, 20, 80);
    } else if (const Length* const l = length_of(k)) {
        const uint32_t was = be16(&ch[l->at]);
        if (!figure(k, v, was, &now)) return no;
        const uint32_t n = (uint32_t)held(now + 0.5, l->least, l->most);
        w16(&ch[l->at], n);
        if (l->again && be16(&ch[l->again])) w16(&ch[l->again], (uint32_t)held((double)be16(&ch[l->again]) + n - was, l->least, l->most));
    } else if (k == "drag") {
        if (!figure(k, v, ch[44] / 100.0, &now)) return no;
        ch[44] = (uint8_t)held(now * 100 + 0.5, 1, 255);
    } else if (k == "rev_limit") {
        if (!figure(k, v, e[84] * 100.0, &now)) return no;
        const int lim = (int)held(now / 100 + 0.5, 10, e[85] ? e[85] : 255), was = e[84];
        e[84] = (uint8_t)lim;                                     // never past the end of the torque curve
        if (e[112] >= was || e[112] > lim) e[112] = (uint8_t)lim;
    } else if (k == "power" || k == "torque") {
        const bool power = k == "power";
        const double shown = power ? be16(&e[28]) : be16(&e[30]) / 100.0, was = shown > 0 ? shown : of_curve(e, power);
        if (!figure(k, v, was, &now)) return no;
        if (was <= 0) return "the donor's engine has no figure for it";
        double top = 0;
        for (int i = 0; i < 24; i++) if (be16(&e[34 + 2 * i]) < 65535) top = std::max(top, (double)be16(&e[34 + 2 * i]));
        const double f = std::min({now / was, 65534 / std::max(1.0, top), 65535 / std::max(1.0, (double)be16(&e[28])), 65535 / std::max(1.0, (double)be16(&e[30]))});
        for (int i = 0; i < 24; i++) if (be16(&e[34 + 2 * i]) < 65535) w16(&e[34 + 2 * i], (uint32_t)(be16(&e[34 + 2 * i]) * f + 0.5));
        w16(&e[28], (uint32_t)(be16(&e[28]) * f + 0.5));
        w16(&e[30], (uint32_t)(be16(&e[30]) * f + 0.5));
    } else if (k == "final_drive") {
        if (!figure(k, v, be16(&g[28]) / 1000.0, &now)) return no;
        const uint32_t n = (uint32_t)held(now * 1000 + 0.5, 100, 65535);
        w16(&g[28], n);
        if (be16(&g[24]) > n) w16(&g[24], n);                     // the tuning page's range takes it in
        if (be16(&g[26]) < n) w16(&g[26], n);
    } else if (k == "gear_max_speed") {
        if (g[37] != 1 || !g[39] || g[39] < g[38]) return "this gearbox has no top speed to set";
        if (!figure(k, v, g[39] * 10.0, &now)) return no;
        g[39] = (uint8_t)held(now / 10 + 0.5, g[38], 255);
    } else {                                                      // gear1 .. gear8
        const size_t at = 2 * (size_t)(k[4] - '1');
        if (!be16(&g[at])) return "the donor has no such gear";
        if (!figure(k, v, be16(&g[at]) / 1000.0, &now)) return no;
        w16(&g[at], (uint32_t)held(now * 1000 + 0.5, 50, 65535));
    }
    return nullptr;
}

// "1000:12.5, 3000:18, 6500:16.2": rpm and torque, with "Nm" at the end or in kgfm. Up to 24 points, in rising order.
inline const char* put_curve(const std::string& v, Bytes& e)
{
    std::vector<std::pair<int, double>> p;
    const std::string l = low(v);
    const double f = l.size() > 2 && l.compare(l.size() - 2, 2, "nm") == 0 ? 1 / 9.80665 : 1;
    size_t b = 0;
    while (b < l.size()) {
        size_t x = l.find(',', b);
        if (x == std::string::npos) x = l.size();
        const std::string one = trim(l.substr(b, x - b));
        b = x + 1;
        const size_t q = one.find(':');
        double rpm = 0, t = 0;
        std::string tail = q == std::string::npos ? "" : trim(one.substr(q + 1));
        if (tail.size() > 2 && tail.compare(tail.size() - 2, 2, "nm") == 0) tail = trim(tail.substr(0, tail.size() - 2));
        if (q == std::string::npos || !figure("", one.substr(0, q), 0, &rpm) || !figure("", tail, 0, &t)) return "isn't written as rpm:torque, rpm:torque";
        p.emplace_back((int)(rpm / 100 + 0.5), t * f);
    }
    if (p.size() < 2 || p.size() > 24) return "needs 2 to 24 points";
    for (size_t i = 0; i < p.size(); i++) if (p[i].first < 1 || p[i].first > 255 || (i && p[i].first <= p[i - 1].first)) return "needs its points in rising order, 100 to 25500 rpm";
    for (int i = 0; i < 24; i++) {
        w16(&e[34 + 2 * i], i < (int)p.size() ? (uint32_t)held(p[(size_t)i].second * 100 + 0.5, 0, 65534) : 0);
        e[88 + i] = (uint8_t)(i < (int)p.size() ? p[(size_t)i].first : 0);
    }
    e[87] = (uint8_t)p.size();
    e[85] = (uint8_t)p.back().first;
    if (e[84] > e[85]) e[84] = e[85];
    if (e[112] > e[84]) e[112] = e[84];
    w16(&e[28], (uint32_t)(of_curve(e, true) + 0.5));
    w16(&e[30], (uint32_t)held(of_curve(e, false) * 100 + 0.5, 0, 65535));
    return nullptr;
}

// ---- the cars ------------------------------------------------------------------------------------------------------------------

constexpr uint32_t kFirst = 0x720, kPast = 0x800;                 // the numbers of own cars; behind every car of the game's
constexpr uint32_t kDefault = 0x5000, kGear = 0x5800, kDrive = 0x6000, kEngine = 0x6800, kChassis = 0x7000;   // + the car's number: its rows
constexpr uint32_t kMakerFirst = 0xC0, kMakerPast = 0xF0;

struct Car {
    Spec spec;
    bool quiet = false;                  // known from before, its mod is off: a plain copy of the donor in the database, in no list
    uint32_t code = 0;
    std::string label, model;            // own_<id>, 0990 and the number
    uint32_t donor_code = 0;             // from here on: what build() found
    std::string donor_model, tuner, donor_tuner;
    uint32_t slots[40][2] = {}, donor_slots[40][2] = {};          // table and row of its parts as it is sold
    uint32_t sound = 0, donor_sound = 0;
    int colours = 0;                     // how many it has
    std::vector<std::pair<std::string, std::string>> body;        // lengths as its body.glb has them (body.txt); car.txt goes first
    uint32_t axles[3] = {};              // from car.txt, mm: between the axles, front track, rear track; 0: it doesn't say
    std::vector<std::string> said;       // what could not be done as car.txt says
};

struct Known { uint32_t code; std::string donor, name; };         // GT5\owncars\known.txt: id -> what it was the last time
typedef std::map<std::string, Known> Register;

inline Register read_register(const std::string& text)
{
    Register r;
    size_t b = 0;
    while (b < text.size()) {
        size_t e = text.find('\n', b);
        if (e == std::string::npos) e = text.size();
        std::string l = text.substr(b, e - b);
        b = e + 1;
        if (!l.empty() && l.back() == '\r') l.pop_back();
        std::vector<std::string> f;
        for (size_t p = 0;;) { const size_t t = l.find('\t', p); f.push_back(l.substr(p, t == std::string::npos ? t : t - p)); if (t == std::string::npos) break; p = t + 1; }
        if (f.size() < 4 || f[0].empty() || f[0][0] == '#' || f[0] != plain_id(f[0]) || f[2].empty()) continue;
        const uint32_t n = (uint32_t)strtoul(f[1].c_str(), nullptr, 10);
        if (n >= kFirst && n < kPast) r[f[0]] = {n, f[2], f[3]};
    }
    return r;
}
inline std::string write_register(const Register& r)
{
    std::string o = "# The cars of your own the game has had: id, number, donor, name. Replays and photos name a car by its number.\n";
    for (const auto& x : r) o += x.first + "\t" + std::to_string(x.second.code) + "\t" + x.second.donor + "\t" + x.second.name + "\n";
    return o;
}

inline bool taken_by_mods(uint32_t code) { return code == 0x7D0 || code == 0x7D1; }

// The number of each car: the one it had, else one from its id, the same on every PC. in_game: numbers the game has.
inline void give_numbers(std::vector<Car>& cars, Register& reg, const std::function<bool(uint32_t)>& in_game)
{
    std::set<uint32_t> used;
    const auto bad = [&](uint32_t n) { return used.count(n) || taken_by_mods(n) || in_game(n); };
    for (Car& c : cars) {
        const auto k = reg.find(c.spec.id);
        if (k != reg.end() && !bad(k->second.code)) used.insert(c.code = k->second.code);
    }
    for (Car& c : cars) {
        if (c.code) continue;
        uint32_t n = kFirst + hash_of(c.spec.id) % (kPast - kFirst), tries = 0;
        for (; tries < kPast - kFirst && (bad(n) || std::any_of(reg.begin(), reg.end(), [&](const auto& x) { return x.second.code == n && x.first != c.spec.id; })); tries++)
            n = n + 1 < kPast ? n + 1 : kFirst;
        if (tries < kPast - kFirst) used.insert(c.code = n);
    }
    for (Car& c : cars) {
        if (!c.code) continue;
        char m[16];
        snprintf(m, sizeof m, "0990%04u", c.code);
        c.label = "own_" + c.spec.id;
        c.model = m;
        reg[c.spec.id] = {c.code, c.spec.donor, c.spec.name};
    }
}

// The cars known from before whose mod isn't on.
inline void add_quiet(std::vector<Car>& cars, const Register& reg)
{
    for (const auto& k : reg) {
        if (std::any_of(cars.begin(), cars.end(), [&](const Car& c) { return c.spec.id == k.first; })) continue;
        Car c;
        c.quiet = true;
        c.spec.id = k.first;
        c.spec.donor = k.second.donor;
        c.spec.name = c.spec.brief = k.second.name;
        c.spec.arcade = c.spec.dealer = false;
        cars.push_back(std::move(c));
    }
}

inline uint32_t country_of(const std::string& s)                  // GENERIC_CAR +38; 0: not known
{
    static const std::pair<const char*, uint32_t> all[] = {{"jp", 2}, {"us", 3}, {"gb", 4}, {"uk", 4}, {"de", 5}, {"fr", 6}, {"it", 7}, {"au", 8}, {"kr", 9}, {"be", 10}, {"nl", 11}, {"se", 12}, {"es", 13}};
    for (const auto& a : all) if (low(s) == a.first) return a.second;
    return 0;
}

// ---- everything ----------------------------------------------------------------------------------------------------------------

struct Maker { std::string code, name; uint32_t number; };

// The game doesn't ask the MAKER and TUNER tables for a maker's name: its program has two lists of {number, label}, one for each of the
// two numbers in a car's row, and {list, how many} of both where every search in them begins. A number that isn't there has the label "":
// such a car stands in no showroom. So the lists get longer ones in their place, with the makers of the players' own behind the game's.
struct Program {
    uint32_t at = 0, list[2] = {}, count[2] = {};                 // where {list, how many} lie, the makers' first, then the tuners'
    std::map<uint32_t, std::string> label[2];                     // what the game finds for a number: the first of it
    uint32_t room = 0, bytes = 0;                                 // the memory for the longer lists; 0: no makers of one's own
    const std::map<uint32_t, std::string>& makers() const { return label[0]; }
    const std::map<uint32_t, std::string>& tuners() const { return label[1]; }
};
constexpr uint32_t kProgramFrom = 0x00010000, kProgramTo = 0x02000000;      // every release's program lies there

// Looks for them in the program as it is in memory (mem + an address of the game). false: not there as expected, p is empty then.
inline bool find_program(const uint8_t* mem, Program* p)
{
    *p = Program();
    const auto rd = [&](uint32_t ea) { return be32(mem + ea); };
    const auto text = [&](uint32_t ea) {                          // a label, at most 40 long; "?": none
        std::string s;
        if (ea < kProgramFrom || ea >= kProgramTo - 64) return std::string("?");
        for (; mem[ea]; ea++) { if (s.size() == 40 || mem[ea] < 33 || mem[ea] > 126) return std::string("?"); s += (char)mem[ea]; }
        return s;
    };
    std::vector<uint32_t> lists;
    for (uint32_t ea = kProgramFrom; ea + 32 <= kProgramTo; ea += 4)
        if (rd(ea + 8) == 2 && rd(ea) == 0 && rd(ea + 16) == 3 && rd(ea + 24) == 4 && text(rd(ea + 4)) == "nothing" && text(rd(ea + 12)) == "acura" && text(rd(ea + 20)) == "alfaromeo" && text(rd(ea + 28)) == "astonmartin") lists.push_back(ea);
    if (lists.size() != 2) return false;
    std::vector<uint32_t> at;
    for (uint32_t ea = kProgramFrom; ea + 16 <= kProgramTo; ea += 4)
        if (rd(ea) == lists[0] && rd(ea + 8) == lists[1]) at.push_back(ea);
    if (at.size() != 1) return false;
    Program q;
    q.at = at[0];
    for (int k = 0; k < 2; k++) {
        q.list[k] = lists[(size_t)k];
        q.count[k] = rd(q.at + 8 * (uint32_t)k + 4);
        if (q.count[k] < 32 || q.count[k] > 4096) return false;
        for (uint32_t i = 0; i < q.count[k]; i++) {
            const std::string s = text(rd(q.list[k] + 8 * i + 4));
            if (s == "?") return false;
            q.label[k].emplace(rd(q.list[k] + 8 * i), s);
        }
    }
    *p = std::move(q);
    return true;
}
inline uint32_t program_room(const Program& p, size_t makers) { return (uint32_t)(8 * (p.count[0] + p.count[1] + 2 * makers + 2) + 48 * makers); }

// The longer lists into p.room. The game may look into them at the same time: what it knows stays where it was in the list, and the new
// length comes last. false: nothing is changed.
inline bool put_makers(uint8_t* mem, const Program& p, const std::vector<Maker>& own)
{
    if (!p.at || !p.room || p.room & 3 || program_room(p, own.size()) > p.bytes) return false;
    uint32_t to = p.room, text = p.room + 8 * (p.count[0] + p.count[1] + 2 * (uint32_t)own.size() + 2), start[2];
    std::vector<uint32_t> name;
    for (const Maker& m : own) {
        if (m.code.empty() || m.code.size() > 40) return false;
        memcpy(mem + text, m.code.c_str(), m.code.size() + 1);
        name.push_back(text);
        text += 48;
    }
    for (int k = 0; k < 2; k++) {
        start[k] = to;
        memmove(mem + to, mem + p.list[k], 8 * (size_t)p.count[k]);
        to += 8 * p.count[k];
        for (size_t i = 0; i < own.size(); i++, to += 8) { w32(mem + to, own[i].number); w32(mem + to + 4, name[i]); }
        w32(mem + to, 0); w32(mem + to + 4, 0);                    // the end, as the game's own lists have it
        to += 8;
    }
    std::atomic_thread_fence(std::memory_order_seq_cst);
    for (uint32_t k = 0; k < 2; k++) w32(mem + p.at + 8 * k, start[k]);
    std::atomic_thread_fence(std::memory_order_seq_cst);
    for (uint32_t k = 0; k < 2; k++) w32(mem + p.at + 8 * k + 4, p.count[k] + (uint32_t)own.size());
    return true;
}

struct Built {
    std::map<std::string, Bytes> files;                           // path of the game's volume, small letters -> what it gets
    std::vector<Maker> makers;                                    // makers of the players' own
    std::string why;                                              // not "": no own cars, for this reason
};
typedef std::function<bool(const std::string& path, Bytes* out)> Load;      // a file as the game has it now, unpacked

// Where the number of the dealership's list lies in the game's script: the last "TABLE_VERSION = number" before the list's table is
// named for the first time. The game makes the list anew when the number isn't the one it has stored. 0: not found.
inline size_t list_number_at(const Bytes& script, uint32_t* now)
{
    splitbots::Script s;
    size_t number = 0, mine = 0, found = 0;                       // the number just before, the last TABLE_VERSION's, the list's
    uint32_t n = 0, value = 0;
    s.each = [&](const splitbots::Step& x) {
        if (x.op == splitbots::INT) { number = x.end - 4; n = x.n; return; }
        const std::string* const name = x.names.empty() ? nullptr : &x.names.back();
        if (x.op == splitbots::VAR_TO && name && name->size() >= 13 && name->compare(name->size() - 13, 13, "TABLE_VERSION") == 0) {
            if (number) { mine = number; value = n; }
        } else if (name && !found && mine && *name == "t_car_data") { found = mine; *now = value; }
        number = 0;
    };
    return s.read(script.data(), script.size()) ? found : 0;
}

inline bool insert_before(Bytes& xml, const char* end, const std::string& more)
{
    const std::string s(xml.begin(), xml.end());
    const size_t at = s.rfind(end);
    if (at == std::string::npos) return false;
    xml.insert(xml.begin() + (ptrdiff_t)at, more.begin(), more.end());
    return true;
}

struct Table { Rows rows; Labels labels; };

class Builder {
public:
    // dir: "specdb/GT5_JP3009/", the game's own table folder as the game writes it (its volume tells big letters from small ones).
    Builder(std::string dir, Load load) : dir_(std::move(dir)), load_(std::move(load)) {}

    bool table(const char* n)                                     // read once
    {
        if (t_.count(n)) return true;
        Table t;
        Bytes a, b;
        if (!load_(dir_ + n + ".dbt", &a) || !load_(dir_ + n + ".idi", &b) || !t.rows.read(a) || !t.labels.read(b)) { why = std::string("the table ") + n + " can't be read"; return false; }
        t_[n] = std::move(t);
        return true;
    }
    Table& t(const char* n) { return t_[n]; }
    bool strings(const std::string& n)
    {
        if (s_.count(n)) return true;
        Strings s;
        Bytes a;
        if (!load_(dir_ + n + ".sdb", &a) || !s.read(a)) { why = "the names in " + n + " can't be read"; return false; }
        s_[n] = std::move(s);
        return true;
    }
    bool load(const std::string& p, Bytes* o) { if (load_(p, o)) return true; why = p + " can't be read"; return false; }

    void write(Built* o)
    {
        for (auto& x : t_) if (changed.count(x.first)) { o->files[low(dir_ + x.first) + ".dbt"] = x.second.rows.write(); o->files[low(dir_ + x.first) + ".idi"] = x.second.labels.write(); }
        for (auto& x : s_) if (changed.count(x.first)) o->files[low(dir_ + x.first) + ".sdb"] = x.second.write();
    }
    std::map<std::string, Strings> s_;
    std::set<std::string> changed;
    std::string why, dir_;
private:
    Load load_;
    std::map<std::string, Table> t_;
};

inline const char* const* languages()
{
    static const char* const l[] = {"american", "big5", "british", "french", "german", "italian", "japanese", "korean", "spanish", nullptr};
    return l;
}

// Every table, list and script with the cars in it. cars: with their numbers (give_numbers); one that can't be made is taken out.
// prog: what the game's program knows of makers.
inline Built build(std::vector<Car>& cars, const std::string& dir, const Load& load, const Program& prog)
{
    Built out;
    Builder b(dir, load);
    const auto fail = [&](const std::string& w) { out.files.clear(); out.makers.clear(); out.why = w; return out; };
    static const char* const parts[] = {"CHASSIS", "ENGINE", "DRIVETRAIN", "GEAR"};
    static const uint32_t first[] = {kChassis, kEngine, kDrive, kGear};
    static const char* const by_car[] = {"CAR_CUSTOM_INFO", "VARIATION", "WHEEL"};
    for (const char* n : {"GENERIC_CAR", "DEFAULT_PARTS", "CHASSIS", "ENGINE", "DRIVETRAIN", "GEAR", "CAR_CUSTOM_INFO", "VARIATION", "WHEEL", "MODEL_INFO", "MAKER", "TUNER", "CAR_NAME_ALPHABET", "CAR_NAME_JAPAN"})
        if (!b.table(n)) return fail(b.why);
    for (const char* const* l = languages(); *l; l++)
        if (!b.table((std::string("CAR_NAME_") + *l).c_str()) || !b.strings(std::string(*l) + "_StrDB")) return fail(b.why);
        else if (b.t((std::string("CAR_NAME_") + *l).c_str()).rows.len != 12) return fail("the car tables are laid out in another way");
    if (!b.strings("UnistrDB")) return fail(b.why);
    Table& gc = b.t("GENERIC_CAR");
    if (gc.rows.len != 47 || b.t("DEFAULT_PARTS").rows.len != 322 || b.t("CHASSIS").rows.len != 68 || b.t("ENGINE").rows.len != 116 || b.t("GEAR").rows.len != 45 ||
        b.t("DRIVETRAIN").rows.len != 21 || b.t("CAR_NAME_ALPHABET").rows.len != 12 || b.t("CAR_NAME_JAPAN").rows.len != 12 || b.t("VARIATION").rows.len != 44 || b.t("MAKER").rows.len != 4 || b.t("TUNER").rows.len != 4)
        return fail("the car tables are laid out in another way");
    Parts pi;
    Bytes tbi, tbd;
    if (!b.load(dir + "PartsInfo.tbi", &tbi) || !b.load(dir + "PartsInfo.tbd", &tbd)) return fail(b.why);
    if (!pi.read(tbi, tbd)) return fail("the list of the cars' parts can't be read");
    Strings& uni = b.s_["UnistrDB"];

    std::vector<Car> made;
    for (Car& c : cars) {
        const auto no = [&](const std::string& w) { c.said.push_back("left out: " + w); return false; };
        const bool ok = [&] {
            if (!c.code) return no("no number is left for it");
            const uint32_t* const found = gc.labels.get(c.spec.donor);
            if (!found) return no("the game has no car \"" + c.spec.donor + "\"");
            const uint32_t dn = c.donor_code = *found;
            const Bytes* const drow = gc.rows.get(dn);
            const auto parts_of = pi.cars.find(dn);
            if (!drow || parts_of == pi.cars.end()) return no("its donor isn't whole in the database");
            if (gc.labels.get(c.label) || gc.rows.get(c.code)) return no("the game has a car with this number already");
            const Bytes* const def = b.t("DEFAULT_PARTS").rows.get(be32(&(*drow)[4]));
            const size_t v0 = b.t("VARIATION").rows.at(dn);
            if (!def || v0 == (size_t)-1) return no("its donor isn't whole in the database");
            const uint32_t model = be32(&b.t("VARIATION").rows.r[v0].second[0]);
            if (model >= uni.s.size()) return no("its donor's model isn't known");
            c.donor_model = uni.s[model];
            const uint32_t* const mi = b.t("MODEL_INFO").labels.get(c.donor_model);
            if (!mi || !b.t("MODEL_INFO").rows.get(*mi)) return no("its donor's model isn't known");

            // its own rows, from the donor's; another car's engine, gearbox, drive where car.txt names one
            Bytes car = *drow, own[4], defaults = *def;
            for (int k = 0; k < 40; k++) for (int j = 0; j < 2; j++) c.donor_slots[k][j] = c.slots[k][j] = be32(&defaults[8 * (size_t)k + 4 * (size_t)j]);
            const auto slot_of = [&](const char* n) { for (int k = 0; k < 40; k++) if (c.donor_slots[k][0] == b.t(n).labels.table) return k; return -1; };
            const auto row_of = [&](const std::string& label, const char* n) -> const Bytes* {
                const uint32_t* const id = gc.labels.get(label);
                const Bytes* const g = id ? gc.rows.get(*id) : nullptr;
                const Bytes* const d = g ? b.t("DEFAULT_PARTS").rows.get(be32(&(*g)[4])) : nullptr;
                for (size_t k = 0; d && k < 40; k++) if (be32(&(*d)[8 * k]) == b.t(n).labels.table) return b.t(n).rows.get(be32(&(*d)[8 * k + 4]));
                return nullptr;
            };
            int slots[4];
            for (int i = 0; i < 4; i++) {
                slots[i] = slot_of(parts[i]);
                const Bytes* const r = slots[i] < 0 ? nullptr : b.t(parts[i]).rows.get(c.donor_slots[slots[i]][1]);
                if (!r) return no(std::string("its donor has no row in ") + parts[i]);
                own[i] = *r;
            }
            c.donor_sound = be32(&own[1][0]);
            const auto from = [&](const std::string& label, const char* key, const char* n, Bytes* to, size_t bytes) {
                if (label.empty()) return;
                const Bytes* const r = row_of(label, n);
                if (!r) { c.said.push_back(std::string(key) + ": the game has no car \"" + label + "\""); return; }
                std::copy(r->begin(), r->begin() + (ptrdiff_t)std::min(bytes, r->size()), to->begin());
            };
            from(c.spec.engine, "engine", "ENGINE", &own[1], 116);
            const std::string& es = c.spec.engine_sound;          // another car's, or a number: files\carsound\engine\<number>.esgx
            if (!es.empty() && es.size() < 6 && es.find_first_not_of("0123456789") == std::string::npos && atoi(es.c_str())) w32(&own[1][0], (uint32_t)atoi(es.c_str()));
            else from(es, "engine_sound", "ENGINE", &own[1], 4);
            from(c.spec.drivetrain, "drivetrain", "DRIVETRAIN", &own[2], 21);
            from(c.spec.gearbox, "gearbox", "GEAR", &own[3], 41);       // the rest is the car's own list of upgrades
            if (!c.spec.curve.empty()) if (const char* w = put_curve(c.spec.curve, own[1])) c.said.push_back(std::string("curve: ") + w);
            const CarRows rows{&car, &own[0], &own[1], &own[2], &own[3]};
            for (const auto& f : c.body)
                if (length_of(f.first) && std::none_of(c.spec.figures.begin(), c.spec.figures.end(), [&](const auto& g) { return g.first == f.first; })) put_figure(f.first, f.second, rows);
            for (const auto& f : c.spec.figures) if (const char* w = put_figure(f.first, f.second, rows)) c.said.push_back(f.first + ": " + w);
            for (const auto& f : c.spec.figures) for (int i = 0; i < 3; i++) if (f.first == (i == 0 ? "wheelbase" : i == 1 ? "track_front" : "track_rear")) c.axles[i] = be16(&own[0][length_of(f.first)->at]);
            c.sound = be32(&own[1][0]);
            if (!c.quiet && !be32(&car[8])) { w32(&car[8], 20000); c.said.push_back("no price: 20,000"); }     // 0: the dealership doesn't sell it
            if (c.spec.level >= 0) w32(&car[16], (uint32_t)c.spec.level);
            if (c.spec.year > 0) w16(&car[32], (uint32_t)c.spec.year);

            // the maker
            const auto known = [&](uint32_t n) {                  // as the game's program has it; where that isn't known, as the table says
                if (prog.tuners().empty()) { const std::string* const l = b.t("TUNER").labels.of(n); return l ? *l : std::string(); }
                const auto i = prog.tuners().find(n);
                return i == prog.tuners().end() || !n ? std::string() : i->second;
            };
            c.donor_tuner = c.tuner = known(car[40]);
            const char kHidden[] = "polyphony";                   // its cars are in the showroom only once they were won
            const auto hidden = [&](const std::string& t) { return t.empty() || t == kHidden; };
            const auto label = [&](const std::string& m) {        // "Alfa Romeo" is alfaromeo
                const auto bare = [](const std::string& s) { std::string o; for (char x : low(s)) if ((x >= 'a' && x <= 'z') || (x >= '0' && x <= '9') || (unsigned char)x > 127) o += x; return o == "mercedesbenz" ? "mercedes" : o; };
                if (!b.t("TUNER").labels.get(low(m)) && !bare(m).empty()) for (const auto& l : b.t("TUNER").labels.l) if (l.first.compare(0, 4, "own_") != 0 && bare(l.first) == bare(m)) return l.first;
                return low(m);
            };
            std::string maker = c.spec.maker;
            if (!c.quiet && c.spec.dealer && hidden(maker.empty() ? c.tuner : label(maker))) {
                maker = prog.room ? "Own Cars" : "";
                if (prog.room) c.said.push_back("the game keeps this maker's cars out of the dealership: it stands at \"Own Cars\"");
            }
            if (!maker.empty()) {
                const std::string word = label(maker);
                const uint32_t *t = b.t("TUNER").labels.get(word), *m = b.t("MAKER").labels.get(word);
                if (t && *t < 256 && known(*t) == word) {
                    car[40] = (uint8_t)*t;
                    if (m && *m < 256) car[39] = (uint8_t)*m;
                    for (const auto& g : gc.rows.r) if (g.second[40] == *t) { car[38] = g.second[38]; break; }
                    c.tuner = word;
                } else if (!prog.room) c.said.push_back("maker: this release of the game can't be given \"" + maker + "\": it stands with the maker of its donor");
                else {
                    const std::string code = "own_" + plain_id(maker);
                    t = b.t("TUNER").labels.get(code);
                    if (!t) {
                        uint32_t n = kMakerFirst;
                        while (n < kMakerPast && (b.t("TUNER").rows.get(n) || b.t("MAKER").rows.get(n) || prog.tuners().count(n) || prog.makers().count(n))) n++;
                        if (n == kMakerPast) c.said.push_back("maker: there are too many of your own");
                        else {
                            Bytes name(4);
                            w32(&name[0], uni.add(code));
                            for (const char* q : {"TUNER", "MAKER"}) { b.t(q).rows.add(n, name); b.t(q).labels.add(code, n); b.changed.insert(q); }
                            out.makers.push_back({code, maker, n});
                            t = b.t("TUNER").labels.get(code);
                        }
                    }
                    if (t) {
                        car[39] = car[40] = (uint8_t)*t;
                        c.tuner = code;
                        if (const uint32_t k = country_of(c.spec.country)) car[38] = (uint8_t)k;
                    }
                }
            }
            if (!c.quiet && c.spec.dealer && hidden(c.tuner)) { c.spec.dealer = false; c.said.push_back("not at the dealership: the game doesn't show this maker's cars there"); }

            // into the tables
            for (int i = 0; i < 4; i++) if (b.t(parts[i]).rows.get(first[i] + c.code)) return no("a number it needs is taken");
            if (b.t("DEFAULT_PARTS").rows.get(kDefault + c.code) || b.t("MODEL_INFO").rows.get(c.code) || b.t("MODEL_INFO").labels.get(c.model)) return no("a number it needs is taken");
            for (int i = 0; i < 4; i++) {
                const uint32_t id = first[i] + c.code, was = c.donor_slots[slots[i]][1];
                const std::string* const l = b.t(parts[i]).labels.of(was);
                std::string label = l ? *l : "";
                const size_t at = label.rfind(c.spec.donor);
                label = at == std::string::npos ? std::string(1, (char)(parts[i][0] + 32)) + (char)(parts[i][1] + 32) + "_" + c.label + "_a" : label.substr(0, at) + c.label + label.substr(at + c.spec.donor.size());
                b.t(parts[i]).rows.add(id, own[i]);
                b.t(parts[i]).labels.add(label, id);
                w32(&defaults[8 * (size_t)slots[i] + 4], id);
                c.slots[slots[i]][1] = id;
            }
            b.t("DEFAULT_PARTS").rows.add(kDefault + c.code, defaults);
            b.t("DEFAULT_PARTS").labels.add("df_pt_" + c.label, kDefault + c.code);
            w32(&car[4], kDefault + c.code);
            gc.rows.add(c.code, car);
            gc.labels.add(c.label, c.code);
            const uint32_t code_string = uni.add(c.model);
            for (const char* n : by_car) {
                Table& x = b.t(n);
                std::vector<Bytes> copy;
                for (size_t i = x.rows.at(dn); i < x.rows.r.size() && x.rows.r[i].first == dn; i++) copy.push_back(x.rows.r[i].second);
                if (n[0] == 'V') c.colours = (int)copy.size();
                for (Bytes& r : copy) { if (n[0] == 'V' && be32(&r[0]) == model) w32(&r[0], code_string); x.rows.add(c.code, r); }
                if (!copy.empty()) x.labels.add(c.label, c.code);
            }
            b.t("MODEL_INFO").rows.add(c.code, *b.t("MODEL_INFO").rows.get(*mi));
            b.t("MODEL_INFO").labels.add(c.model, c.code);
            const auto name = [&](const char* n, Strings& s) {
                Bytes r(12);
                w32(&r[0], s.add(c.spec.name));
                w32(&r[4], s.add(c.spec.name));
                w32(&r[8], s.add(c.spec.brief));
                b.t(n).rows.add(c.code, r);
                b.t(n).labels.add(c.label, c.code);
                b.changed.insert(n);
            };
            name("CAR_NAME_ALPHABET", uni);
            name("CAR_NAME_JAPAN", uni);
            for (const char* const* l = languages(); *l; l++) { name((std::string("CAR_NAME_") + *l).c_str(), b.s_[std::string(*l) + "_StrDB"]); b.changed.insert(std::string(*l) + "_StrDB"); }
            std::vector<Part> list = parts_of->second;
            for (Part& p : list) for (int i = 0; i < 4; i++) if (p.table == c.donor_slots[slots[i]][0] && p.row == c.donor_slots[slots[i]][1]) p.row = first[i] + c.code;
            pi.cars[c.code] = std::move(list);
            return true;
        }();
        if (ok) made.push_back(c);
        else fprintf(stderr, "[owncar] %s %s\n", c.spec.id.c_str(), c.said.back().c_str());
    }
    cars = std::move(made);
    if (cars.empty()) return fail("");
    for (const char* n : {"GENERIC_CAR", "DEFAULT_PARTS", "CHASSIS", "ENGINE", "DRIVETRAIN", "GEAR", "CAR_CUSTOM_INFO", "VARIATION", "WHEEL", "MODEL_INFO", "UnistrDB"}) b.changed.insert(n);
    b.write(&out);
    pi.write(&tbi, &tbd);
    out.files[low(dir) + "partsinfo.tbi"] = tbi;
    out.files[low(dir) + "partsinfo.tbd"] = tbd;

    // the dealership and Arcade
    std::string add, dealers;
    uint32_t print = 2;                                           // the way the list is made: with another number here it is made anew once
    for (const Car& c : cars) {
        if (c.quiet) continue;
        print = print * 31 + hash_of(c.label + "|" + std::to_string(c.code) + "|" + c.spec.donor + "|" + c.spec.name + "|" + c.tuner + "|" + (c.spec.dealer ? "d" : "") + (c.spec.arcade ? "a" : ""));
        for (const auto& f : c.spec.figures) print = print * 31 + hash_of(f.first + f.second);
        print = print * 31 + hash_of(c.spec.engine + "|" + c.spec.drivetrain + "|" + c.spec.gearbox + "|" + c.spec.curve + "|" + std::to_string(c.spec.year) + "|" + std::to_string(c.spec.level));
        add += "\t<car code=\"" + c.label + "\" model=\"premium\" arcade=\"" + (c.spec.arcade ? "1" : "0") + "\" car_dealer=\"" + (c.spec.dealer ? "1" : "0") + "\"/>\n";
    }
    if (add.empty()) return out;                                  // only quiet copies: the lists stay the game's
    const char kList[] = "textdata/gt5/carlist.xml", kDealers[] = "textdata/gt5/dealerlist.xml", kScript[] = "scripts/gt5/packed_main_loop.adc";
    Bytes list, dl, script;
    if (!b.load(kList, &list) || !b.load(kDealers, &dl) || !b.load(kScript, &script)) return fail(b.why);
    if (std::string(list.begin(), list.end()).find(" dlc=\"") != std::string::npos)      // the later releases say it of every car
        for (size_t at = 0; (at = add.find("/>", at)) != std::string::npos; at += 10) add.insert(at, " dlc=\"0\"");
    const std::string have(dl.begin(), dl.end());
    std::set<std::string> put;
    for (const Car& c : cars)
        if (!c.quiet && c.spec.dealer && !c.tuner.empty() && have.find("\"" + c.tuner + "\"") == std::string::npos && put.insert(c.tuner).second) dealers += "\t<dealer code=\"" + c.tuner + "\"/>\n";
    if (!insert_before(list, "</CarData>", add) || (!dealers.empty() && !insert_before(dl, "</DealerData>", dealers))) return fail("the dealership's list is written in another way");
    uint32_t was = 0;
    const size_t at = list_number_at(script, &was);
    if (!at) return fail("the script with the dealership's list is another");
    const uint32_t now = 100000 + (print * 31 + was) % 1000000000u;
    for (int i = 0; i < 4; i++) script[at + (size_t)i] = (uint8_t)(now >> 8 * i);
    out.files[kList] = list;
    if (!dealers.empty()) out.files[kDealers] = dl;
    out.files[kScript] = script;
    return out;
}

// ---- paths ---------------------------------------------------------------------------------------------------------------------

// The path with a name in it changed for another; "" when it isn't in it. A part of the path is the name, or the name and _nn or .something.
inline std::string renamed(const std::string& path, const std::string& from, const std::string& to)
{
    if (from.empty() || to.empty()) return "";
    const auto digit = [&](size_t i, size_t e) { return i < e && path[i] >= '0' && path[i] <= '9'; };
    for (size_t b = 0; b < path.size();) {
        size_t e = path.find('/', b);
        if (e == std::string::npos) e = path.size();
        if (path.compare(b, from.size(), from) == 0) {
            const size_t n = b + from.size();
            const bool colour = n < e && path[n] == '_' && digit(n + 1, e) && digit(n + 2, e) && (n + 3 == e || path[n + 3] == '.');
            if (n == e || path[n] == '.' || colour) return path.substr(0, b) + to + path.substr(n);        // own_red is no own_red_two
        }
        b = e + 1;
    }
    return "";
}

// A path with an own car's label or model code in it, with the donor's instead; "" when it has none.
inline std::string donors_path(const std::string& path, const std::vector<Car>& cars)
{
    if (path.find("own_") == std::string::npos && path.find("0990") == std::string::npos) return "";
    for (const Car& c : cars) {
        std::string p = renamed(path, c.model, c.donor_model);
        if (p.empty()) p = renamed(path, c.label, c.spec.donor);
        if (!p.empty()) return p;
    }
    return "";
}
// The other way, for a file that somebody made for the donor: as the own car's. Small letters.
inline std::string owns_path(const std::string& path, const Car& c)
{
    std::string p = renamed(path, low(c.donor_model), c.model);
    if (p.empty()) p = renamed(path, low(c.spec.donor), c.label);
    return p.empty() ? path : p;
}

}  // namespace owncar
