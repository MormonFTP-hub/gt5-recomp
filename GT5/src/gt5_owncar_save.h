// gt5_owncar_save.h - own cars (gt5_owncar.h) and the save: on the disk an own car is always its donor.
//
// A save that names a car the game doesn't have is no good on a PS3, on another PC, or once the mod is gone. So a number of ours never
// stays in it: to_disk() makes every own car the donor's and notes in a table of ours which ones they are, to_game() makes them own
// cars again when the mod is on. Without the mod, or in the unchanged game, it is the donor's car and everything on it works.
//
// GT5.0 (past 2 MB: GT5.0 and GT5.1, one behind the other): 32 bytes, a tree of settings, a SQLite database (scripts/save_edit.py has the
// format). The game reads and writes the database as one piece, so a table it doesn't know stays in it, also on a PS3. Changed:
//   t_garage         car_code, tuner_label, and in each carparameter (640 bytes) the car's number and the parts that are the car's own
//   the tree         the same 640 bytes where they lie in it (the car driven now, Arcade's), and the lists of favourites
//   t_pc_own_car     ours: which of them are own cars, and what the donor's parts were then
// Everything else in the file stays byte for byte. A step that fails: false, and nothing is changed.
// Tests: linux/test_owncar_save.cpp.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <functional>
#include <map>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include "gt5_owncar.h"

namespace owncar {

// ---- SQLite: the one of the system (winsqlite3.dll is part of Windows 10 and 11) --------------------------------------------------

struct Sql {
    int (*open)(const char*, void**) = nullptr;
    int (*close)(void*) = nullptr;
    int (*prepare)(void*, const char*, int, void**, const char**) = nullptr;
    int (*step)(void*) = nullptr;
    int (*finalize)(void*) = nullptr;
    int (*bind_int64)(void*, int, long long) = nullptr;
    int (*bind_text)(void*, int, const char*, int, void (*)(void*)) = nullptr;
    int (*bind_blob)(void*, int, const void*, int, void (*)(void*)) = nullptr;
    long long (*column_int64)(void*, int) = nullptr;
    const void* (*column_blob)(void*, int) = nullptr;
    int (*column_bytes)(void*, int) = nullptr;
    const char* (*errmsg)(void*) = nullptr;

    static const Sql* get()                                       // nullptr: this system has none
    {
        static const Sql s = [] { Sql x; if (!x.load()) x.open = nullptr; return x; }();
        return s.open ? &s : nullptr;
    }
private:
    bool load()
    {
#ifdef _WIN32
        const HMODULE m = LoadLibraryExA("winsqlite3.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        const auto f = [m](const char* n) { return m ? (void*)GetProcAddress(m, n) : nullptr; };
#else
        void* m = dlopen("libsqlite3.so.0", RTLD_NOW | RTLD_LOCAL);
        if (!m) m = dlopen("libsqlite3.so", RTLD_NOW | RTLD_LOCAL);
        const auto f = [m](const char* n) { return m ? dlsym(m, n) : nullptr; };
#endif
        const auto set = [&](auto& p, const char* n) { p = reinterpret_cast<std::remove_reference_t<decltype(p)>>(f(n)); return p != nullptr; };
        return set(open, "sqlite3_open") && set(close, "sqlite3_close") && set(prepare, "sqlite3_prepare_v2") && set(step, "sqlite3_step") && set(finalize, "sqlite3_finalize") &&
               set(bind_int64, "sqlite3_bind_int64") && set(bind_text, "sqlite3_bind_text") && set(bind_blob, "sqlite3_bind_blob") && set(column_int64, "sqlite3_column_int64") &&
               set(column_blob, "sqlite3_column_blob") && set(column_bytes, "sqlite3_column_bytes") && set(errmsg, "sqlite3_errmsg");
    }
};

class Db {                                        // a database in a file of its own; the handle is this call's alone
public:
    ~Db() { shut(); }
    bool open(const std::string& path) { sql_ = Sql::get(); return sql_ && sql_->open(path.c_str(), &h_) == 0; }
    void shut() { if (h_) sql_->close(h_); h_ = nullptr; }
    struct V {                                    // a value to put in
        int kind; long long n; std::string s; Bytes b;
        V(long long v) : kind(0), n(v) {}
        V(int v) : kind(0), n(v) {}
        V(uint32_t v) : kind(0), n(v) {}
        V(const std::string& v) : kind(1), n(0), s(v) {}
        V(const Bytes& v) : kind(2), n(0), b(v) {}
    };
    class Row {
    public:
        Row(const Sql* q, void* st) : q_(q), st_(st) {}
        long long number(int i) const { return q_->column_int64(st_, i); }
        Bytes blob(int i) const { const uint8_t* p = (const uint8_t*)q_->column_blob(st_, i); const int n = q_->column_bytes(st_, i); return p && n > 0 ? Bytes(p, p + n) : Bytes(); }
        std::string text(int i) const { const Bytes b = blob(i); return std::string(b.begin(), b.end()); }
    private:
        const Sql* q_; void* st_;
    };
    bool run(const std::string& what, const std::vector<V>& with = {}, const std::function<void(const Row&)>& each = nullptr)
    {
        void* st = nullptr;
        if (sql_->prepare(h_, what.c_str(), -1, &st, nullptr) != 0) { error = sql_->errmsg(h_); return false; }
        void (*const copy)(void*) = reinterpret_cast<void (*)(void*)>((intptr_t)-1);
        int i = 0, r = 0;
        for (const V& v : with) {
            i++;
            r |= v.kind == 0 ? sql_->bind_int64(st, i, v.n) : v.kind == 1 ? sql_->bind_text(st, i, v.s.c_str(), (int)v.s.size(), copy) : sql_->bind_blob(st, i, v.b.data(), (int)v.b.size(), copy);
        }
        const Row row(sql_, st);
        int s = 0;
        while (!r && (s = sql_->step(st)) == 100) if (each) each(row);
        if (r || s != 101) error = sql_->errmsg(h_);
        sql_->finalize(st);
        return !r && s == 101;
    }
    std::string error;
private:
    const Sql* sql_ = nullptr;
    void* h_ = nullptr;
};

// ---- the save's own format -------------------------------------------------------------------------------------------------------

struct Item { std::string path; size_t at; uint32_t size; bool blob; };       // a number (big-endian, size bytes) or a block of bytes

class Walker {                                                    // every number and block of a tree, with its path; false: laid out in another way
public:
    static bool walk(const uint8_t* b, size_t n, std::vector<Item>* out)
    {
        Walker w(b, n, out);
        if (n < 8 || b[0] != 0x0E) return false;
        const size_t names = be32(b + 1);
        if (names <= 5 || names >= n) return false;
        size_t p = names;
        const uint32_t k = w.index(p);
        if (k > n) return false;
        for (uint32_t i = 0; i < k && !w.bad_; i++) {
            const uint32_t len = w.index(p);
            if (w.bad_ || len > n - p) return false;
            w.names_.emplace_back((const char*)b + p, len);
            p += len;
        }
        if (w.bad_ || p != n) return false;
        p = 5;
        w.value(p, "", 0, true);
        return !w.bad_ && p == names;
    }
private:
    Walker(const uint8_t* b, size_t n, std::vector<Item>* o) : b_(b), n_(n), out_(o) {}
    bool need(size_t p, size_t k) { if (p > n_ || n_ - p < k) bad_ = true; return !bad_; }
    uint32_t index(size_t& p)                                     // 7 bits a byte, more to come where the top bit is set
    {
        uint32_t v = 0;
        if (!need(p, 1)) return 0;
        const uint8_t a = b_[p++];
        if (a < 0x80) return a;
        int more = a < 0xC0 ? 1 : a < 0xE0 ? 2 : a < 0xF0 ? 3 : 4;
        v = a & (more == 1 ? 0x3F : more == 2 ? 0x1F : more == 3 ? 0x0F : 0);
        if (!need(p, (size_t)more)) return 0;
        while (more--) v = v << 8 | b_[p++];
        return v;
    }
    std::string value(size_t& p, const std::string& path, int depth, bool note)       // what it says when it is a key
    {
        if (depth > 64 || !need(p, 1)) { bad_ = true; return ""; }
        const uint8_t t = b_[p++];
        switch (t) {
        case 0: return "";
        case 1: case 2: case 3: case 4: case 0x0C: case 0x0D: case 0x0E: case 0x0F: {
            const uint32_t w = 1u << ((t & 7) - (t < 8 ? 1 : 4));
            if (!need(p, w)) return "";
            unsigned long long v = 0;
            for (uint32_t i = 0; i < w; i++) v = v << 8 | b_[p + i];
            if (note) out_->push_back({path, p, w, false});
            p += w;
            return std::to_string(v);
        }
        case 5: if (need(p, 4)) p += 4; return "";
        case 6: {
            if (!need(p, 4)) return "";
            const uint32_t k = be32(b_ + p);
            p += 4;
            if (!need(p, k)) return "";
            if (note) out_->push_back({path, p, k, true});
            p += k;
            return "";
        }
        case 7: { const uint32_t i = index(p); if (i >= names_.size()) { bad_ = true; return ""; } return names_[i]; }
        case 8: case 9: {
            if (!need(p, 4)) return "";
            const uint32_t k = be32(b_ + p);
            p += 4;
            for (uint32_t i = 0; i < k && !bad_; i++) {
                const std::string key = t == 8 ? std::to_string(i) : value(p, "", depth + 1, false);
                value(p, path.empty() ? key : path + "/" + key, depth + 1, note);
            }
            return "";
        }
        case 0x0A: return value(p, path, depth + 1, note);
        default: bad_ = true; return "";
        }
    }
    const uint8_t* b_; size_t n_; std::vector<Item>* out_;
    std::vector<std::string> names_;
    bool bad_ = false;
};

struct Layout { size_t tree = 0, tree_n = 0, db = 0, db_n = 0, names = 0; bool ok = false; };       // names: the second block's, behind the database
inline Layout layout_of(const Bytes& f)
{
    Layout l;
    if (f.size() < 64) return l;
    const uint64_t n1 = be32(&f[8]), n2 = be32(&f[12]);
    if (32 + n1 + n2 != f.size() || n1 < 16 || n2 < 27) return l;
    for (int i = 16; i < 32; i++) if (f[(size_t)i]) return l;
    l.tree = 32; l.tree_n = (size_t)n1;
    const size_t b = 32 + (size_t)n1;
    l.db = b + 10; l.db_n = be32(&f[b + 6]);
    if (f[b] != 0x0E || f[b + 5] != 6 || be32(&f[b + 1]) != 10ull + l.db_n || 10ull + l.db_n >= n2 || l.db_n < 512 || memcmp(&f[l.db], "SQLite format 3", 16) != 0) return l;
    l.names = l.db + l.db_n;
    l.ok = true;
    return l;
}
inline Bytes with_db(const Bytes& f, const Layout& l, const Bytes& db)
{
    const size_t b = 32 + l.tree_n;
    Bytes o(f.begin(), f.begin() + (ptrdiff_t)b);
    o.reserve(f.size() + db.size());
    o.push_back(0x0E); add32(o, (uint32_t)(10 + db.size())); o.push_back(6); add32(o, (uint32_t)db.size());
    o.insert(o.end(), db.begin(), db.end());
    o.insert(o.end(), f.begin() + (ptrdiff_t)l.names, f.end());
    w32(&o[12], (uint32_t)(o.size() - b));
    return o;
}

// A car's 640 bytes: its number stands in them twice, its parts at these places (slot of DEFAULT_PARTS -> offset).
constexpr size_t kCode = 0x84, kCode2 = 0x101, kGarage = 0x24, kCarBytes = 640;
constexpr struct { int slot; size_t at; } kPlaces[] = {{0, 0xA9}, {1, 0xAD}, {5, 0xB1}, {11, 0xB5}, {9, 0xB9}, {10, 0xBD}, {2, 0xC1}, {21, 0xC5}, {8, 0xC9}, {6, 0xD1}, {13, 0xE1}, {18, 0xE9}, {3, 0xF9}, {4, 0xFD}};
constexpr int kPlaceCount = (int)(sizeof kPlaces / sizeof kPlaces[0]);

inline uint32_t car_in(const uint8_t* d, size_t n) { return n == kCarBytes && be32(d + kCode) == be32(d + kCode2) ? be32(d + kCode) : 0xFFFFFFFFu; }
inline void other_car(uint8_t* d, uint32_t code, const uint32_t* from, const uint32_t* to)      // from, to: kPlaceCount rows each
{
    w32(d + kCode, code);
    w32(d + kCode2, code);
    for (int i = 0; i < kPlaceCount; i++) if (be32(d + kPlaces[i].at) == from[i]) w32(d + kPlaces[i].at, to[i]);
}
inline size_t data_in(const Bytes& column)                        // where the 640 bytes begin in a carparameter column; 0: not as expected
{
    std::vector<Item> it;
    if (!Walker::walk(column.data(), column.size(), &it)) return 0;
    for (const Item& i : it) if (i.blob && i.path == "data" && i.size == kCarBytes) return i.at;
    return 0;
}
inline bool is_list(const std::string& path)                      // numbers of the tree that are cars
{
    return path.find("/favorite_cars/") != std::string::npos || path.find("/favorite_demo_cars/") != std::string::npos || path.find("/car_set_list/") != std::string::npos ||
           (path.size() > 23 && path.compare(path.size() - 23, 23, "/academy_final_car_code") == 0);
}
inline unsigned long long number_at(const Bytes& f, const Item& i) { unsigned long long v = 0; for (uint32_t k = 0; k < i.size; k++) v = v << 8 | f[i.at + k]; return v; }
inline void put_number(Bytes& f, const Item& i, unsigned long long v) { for (uint32_t k = i.size; k--; v >>= 8) f[i.at + k] = (uint8_t)v; }

struct Mark {                                                     // a line of t_pc_own_car
    long long garage = 0, date = 0;
    std::string place, id, donor, name, parts;                    // place: a path of the tree, or "" for a car of the garage
    uint32_t donor_code = 0;
};
constexpr char kTable[] = "t_pc_own_car";
inline std::string rows_text(const uint32_t* r) { std::string s; char b[16]; for (int i = 0; i < kPlaceCount; i++) { snprintf(b, sizeof b, "%x ", r[i]); s += b; } return s; }
inline void rows_of(const Car& c, uint32_t* own, uint32_t* donor) { for (int i = 0; i < kPlaceCount; i++) { own[i] = c.slots[kPlaces[i].slot][1]; donor[i] = c.donor_slots[kPlaces[i].slot][1]; } }
inline void rows_read(const std::string& s, uint32_t* r) { const char* p = s.c_str(); for (int i = 0; i < kPlaceCount; i++) { char* e = nullptr; r[i] = (uint32_t)strtoul(p, &e, 16); if (e == p) r[i] = 0xFFFFFFFEu; p = e; } }

struct Turned { int cars = 0, places = 0, waiting = 0; };         // cars of the garage, other places; waiting: marks whose mod isn't on

class Saver {
public:
    // tmp: a file of our own the database may lie in for the moment.
    Saver(const std::vector<Car>& cars, std::string tmp) : cars_(cars), tmp_(std::move(tmp)) {}
    std::string why;                                              // after false
    bool again = false;                                           // after false: the file or SQLite, not the save: it may go well in a moment
    Turned did;

    // What the game wrote -> what goes on the disk. true and changed unset: it is right as it is.
    bool to_disk(Bytes& f, bool* changed) { return go(f, true, changed); }
    // What is on the disk -> what the game gets.
    bool to_game(Bytes& f, bool* changed) { return go(f, false, changed); }

private:
    const Car* by_code(unsigned long long n) const { for (const Car& c : cars_) if (c.code == n && c.donor_code) return &c; return nullptr; }
    const Car* by_id(const std::string& s) const { for (const Car& c : cars_) if (c.spec.id == s && !c.quiet) return &c; return nullptr; }
    bool no(const std::string& w) { why = w; return false; }

    bool go(Bytes& f, bool disk, bool* changed)
    {
        *changed = again = false;
        did = Turned();
        const Layout l = layout_of(f);
        if (!l.ok) return no("the save is laid out in another way");
        std::vector<Item> tree;
        if (!Walker::walk(&f[l.tree], l.tree_n, &tree)) return no("the save's settings are laid out in another way");
        Bytes o = f;
        for (Item& i : tree) i.at += l.tree;
        const Bytes db(f.begin() + (ptrdiff_t)l.db, f.begin() + (ptrdiff_t)(l.db + l.db_n));
        Bytes now;
        bool db_changed = false, tree_changed = false;
        if (!(disk ? disk_(o, tree, db, &now, &tree_changed, &db_changed) : game_(o, tree, db, &now, &tree_changed, &db_changed))) return false;
        if (!db_changed && !tree_changed) return true;
        const Bytes done = db_changed ? with_db(o, l, now) : o;
        if (!layout_of(done).ok) return no("the changed save doesn't read back");
        f = done;
        *changed = true;
        return true;
    }

    // The database in a file for SQLite, the work, SQLite's own check of it, and back.
    bool in_db(const Bytes& db, Bytes* now, bool* changed, const std::function<bool(Db&, bool*)>& work)
    {
        remove((tmp_ + "-journal").c_str());                      // of a start that was cut off: not of this database
        again = true;
        if (!write_file(tmp_, db)) return no("the temporary file can't be written");
        bool ok = false, any = false;
        std::string w;
        {
            Db d;
            ok = d.open(tmp_) && d.run("PRAGMA journal_mode=MEMORY") && d.run("PRAGMA synchronous=OFF") && d.run("BEGIN") && work(d, &any) && d.run("COMMIT");
            if (ok && any) {
                std::string said;
                ok = d.run("PRAGMA integrity_check", {}, [&](const Db::Row& r) { said += r.text(0); }) && said == "ok";
                if (!ok) w = "SQLite's own check: " + said.substr(0, 200);
            }
            if (!ok && w.empty()) w = why.empty() ? "SQLite: " + d.error : why;
        }
        if (ok && any) {
            ok = read_file(tmp_, now) && now->size() >= 512 && now->size() % 512 == 0;
            // what the game's older SQLite leaves 0 stays 0 (the size in pages, and the writer's version): then it goes by the file
            const auto was0 = [&](size_t a, size_t n) { for (size_t i = a; i < a + n; i++) if (db[i]) return false; return true; };
            if (ok && was0(28, 4)) memset(&(*now)[28], 0, 4);
            if (ok && was0(92, 8)) memset(&(*now)[92], 0, 8);
            if (!ok) w = "the database can't be read back";
        }
        remove(tmp_.c_str());
        *changed = ok && any;
        if (!ok) why = w;
        else again = false;
        return ok;
    }

    static bool write_file(const std::string& p, const Bytes& b) { FILE* f = fopen(p.c_str(), "wb"); const bool ok = f && fwrite(b.data(), 1, b.size(), f) == b.size(); return f && fclose(f) == 0 && ok; }
    static bool read_file(const std::string& p, Bytes* b)
    {
        FILE* f = fopen(p.c_str(), "rb");
        if (!f) return false;
        b->clear();
        uint8_t t[16384];
        for (size_t n; (n = fread(t, 1, sizeof t, f)) > 0;) b->insert(b->end(), t, t + n);
        fclose(f);
        return true;
    }

    static bool has_table(Db& d) { bool is = false; d.run("SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?", {std::string(kTable)}, [&](const Db::Row&) { is = true; }); return is; }
    static bool marks(Db& d, std::vector<Mark>* m)
    {
        return d.run(std::string("SELECT garage_id, obtained, place, own_id, donor, donor_code, name, parts FROM ") + kTable, {}, [&](const Db::Row& r) {
            Mark x;
            x.garage = r.number(0); x.date = r.number(1); x.place = r.text(2); x.id = r.text(3); x.donor = r.text(4); x.donor_code = (uint32_t)r.number(5); x.name = r.text(6); x.parts = r.text(7);
            m->push_back(std::move(x));
        });
    }
    static std::vector<std::string> sheets(Db& d)                 // the columns with a car's 640 bytes: one, in the later releases three
    {
        std::vector<std::string> s;
        d.run("PRAGMA table_info(t_garage)", {}, [&](const Db::Row& r) { const std::string n = r.text(1); if (n.compare(0, 12, "carparameter") == 0 && n.size() <= 13) s.push_back(n); });
        return s;
    }
    static Mark mark_of(const Car& c)
    {
        uint32_t own[kPlaceCount], his[kPlaceCount];
        rows_of(c, own, his);
        Mark m;
        m.id = c.spec.id; m.donor = c.spec.donor; m.donor_code = c.donor_code; m.parts = rows_text(his); m.name = c.spec.name;
        return m;
    }

    bool disk_(Bytes& f, const std::vector<Item>& tree, const Bytes& db, Bytes* now, bool* tree_changed, bool* db_changed)
    {
        std::vector<Mark> fresh;
        for (const Item& i : tree) {
            const Car* c = nullptr;
            Mark m;
            if (i.blob) {
                c = i.size == kCarBytes ? by_code(car_in(&f[i.at], i.size)) : nullptr;
                if (!c) continue;
                uint32_t own[kPlaceCount], his[kPlaceCount];
                rows_of(*c, own, his);
                m = mark_of(*c);
                m.garage = be32(&f[i.at + kGarage]);
                other_car(&f[i.at], c->donor_code, own, his);
            } else {
                c = i.size >= 2 && is_list(i.path) ? by_code(number_at(f, i)) : nullptr;
                if (!c) continue;
                m = mark_of(*c);
                put_number(f, i, c->donor_code);
            }
            m.place = i.path;
            fresh.push_back(std::move(m));
            *tree_changed = true;
            did.places++;
        }
        return in_db(db, now, db_changed, [&](Db& d, bool* any) {
            const bool there = has_table(d);
            std::vector<Mark> old;
            if (there && !marks(d, &old)) return false;
            struct Row { long long id, date; const Car* c; };
            std::vector<Row> own;
            if (!d.run("SELECT garage_id, obtained_date, car_code FROM t_garage", {}, [&](const Db::Row& r) { if (const Car* c = by_code((unsigned long long)r.number(2))) own.push_back({r.number(0), r.number(1), c}); })) return false;
            if (own.empty() && fresh.empty() && old.empty()) return true;
            const std::vector<std::string> sheet = sheets(d);
            for (const Row& r : own) {
                if (!turn(d, r.id, *r.c, sheet, true, nullptr)) return false;
                Mark m = mark_of(*r.c);
                m.garage = r.id; m.date = r.date;
                fresh.push_back(std::move(m));
                did.cars++;
            }
            // the marks of cars that weren't own ones this time (their mod isn't on): kept as long as the car is there
            for (const Mark& m : old) {
                if (std::any_of(fresh.begin(), fresh.end(), [&](const Mark& x) { return x.garage == m.garage && x.place == m.place; })) continue;
                bool is = false;
                if (m.place.empty()) { if (!same_row(d, m, &is)) return false; }
                else is = !by_id(m.id) && here(f, tree, m) != nullptr;          // its mod is on: another car is there now
                if (is) { fresh.push_back(m); did.waiting++; }
            }
            if (same(old, fresh)) { *any = !own.empty(); return true; }
            *any = true;
            if (!there && !d.run(std::string("CREATE TABLE ") + kTable + " (garage_id INTEGER, obtained INTEGER, place TEXT, own_id TEXT, donor TEXT, donor_code INTEGER, name TEXT, parts TEXT)")) return false;
            if (there && !d.run(fresh.empty() ? std::string("DROP TABLE ") + kTable : std::string("DELETE FROM ") + kTable)) return false;
            for (const Mark& m : fresh)
                if (!d.run(std::string("INSERT INTO ") + kTable + " VALUES (?, ?, ?, ?, ?, ?, ?, ?)", {m.garage, m.date, m.place, m.id, m.donor, m.donor_code, m.name, m.parts})) return false;
            return true;
        });
    }

    bool game_(Bytes& f, const std::vector<Item>& tree, const Bytes& db, Bytes* now, bool* tree_changed, bool* db_changed)
    {
        static const char kNeedle[] = "CREATE TABLE t_pc_own_car";
        if (std::search(db.begin(), db.end(), kNeedle, kNeedle + sizeof kNeedle - 1) == db.end()) return true;       // no own car was ever in it
        std::vector<Mark> m;
        std::map<uint32_t, std::pair<const Car*, const Mark*>> turned;               // cars of the garage that are own ones now
        if (!in_db(db, now, db_changed, [&](Db& d, bool* any) {
                if (!has_table(d)) return true;
                if (!marks(d, &m)) return false;
                const std::vector<std::string> sheet = sheets(d);
                for (const Mark& x : m) {
                    if (!x.place.empty()) continue;
                    const Car* const c = by_id(x.id);
                    if (!c) { did.waiting++; continue; }
                    bool is = false;
                    if (!same_row(d, x, &is)) return false;
                    if (!is) continue;
                    if (!turn(d, x.garage, *c, sheet, false, &x)) return false;
                    turned[(uint32_t)x.garage] = {c, &x};
                    *any = true;
                    did.cars++;
                }
                return true;
            })) return false;
        const auto change = [&](const Item& i, const Car& c, const Mark& x) {
            uint32_t own[kPlaceCount], his[kPlaceCount], then[kPlaceCount];
            rows_of(c, own, his);
            rows_read(x.parts, then);
            if (i.blob) other_car(&f[i.at], c.code, then, own); else put_number(f, i, c.code);
            *tree_changed = true;
            did.places++;
        };
        for (const Item& i : tree) {                              // the garage's car where it lies in the tree: driven now
            const auto t = i.blob && i.size == kCarBytes ? turned.find(be32(&f[i.at + kGarage])) : turned.end();
            if (t != turned.end() && car_in(&f[i.at], i.size) == t->second.second->donor_code) change(i, *t->second.first, *t->second.second);
        }
        for (const Mark& x : m) {                                 // and what isn't in the garage: Arcade's car, favourites
            const Car* const c = x.place.empty() ? nullptr : by_id(x.id);
            const Item* const i = c && !turned.count((uint32_t)x.garage) ? here(f, tree, x) : nullptr;
            if (i) change(*i, *c, x);
        }
        return true;
    }

    // The place of the tree a mark speaks of, if the donor's car is still in it.
    static const Item* here(const Bytes& f, const std::vector<Item>& tree, const Mark& m)
    {
        for (const Item& i : tree) {
            if (i.path != m.place) continue;
            if (i.blob) return car_in(&f[i.at], i.size) == m.donor_code && be32(&f[i.at + kGarage]) == (uint32_t)m.garage ? &i : nullptr;
            return number_at(f, i) == m.donor_code ? &i : nullptr;
        }
        return nullptr;
    }
    static bool same_row(Db& d, const Mark& m, bool* is)          // the same car as then: the garage gives a sold car's number out again
    {
        *is = false;
        return d.run("SELECT 1 FROM t_garage WHERE garage_id = ? AND car_code = ? AND obtained_date = ? AND name_EN = ?", {m.garage, m.donor_code, m.date, m.name}, [&](const Db::Row&) { *is = true; });
    }
    static bool same(const std::vector<Mark>& a, const std::vector<Mark>& b)
    {
        const auto key = [](const Mark& m) { return std::to_string(m.garage) + "|" + std::to_string(m.date) + "|" + m.place + "|" + m.id + "|" + m.donor + "|" + std::to_string(m.donor_code) + "|" + m.name + "|" + m.parts; };
        std::set<std::string> x, y;
        for (const Mark& m : a) x.insert(key(m));
        for (const Mark& m : b) y.insert(key(m));
        return x == y;
    }

    // One car of the garage: the donor's (disk) or its own again.
    bool turn(Db& d, long long id, const Car& c, const std::vector<std::string>& sheet, bool disk, const Mark* m)
    {
        uint32_t own[kPlaceCount], his[kPlaceCount];
        rows_of(c, own, his);
        if (m) rows_read(m->parts, his);                          // the donor's parts as they were when it was saved
        const uint32_t code = disk ? c.donor_code : c.code;
        for (const std::string& s : sheet) {
            Bytes b;
            if (!d.run("SELECT " + s + " FROM t_garage WHERE garage_id = ?", {id}, [&](const Db::Row& r) { b = r.blob(0); })) return false;
            if (b.empty()) continue;                              // a second or third setting that was never made
            const size_t at = data_in(b);
            if (!at) { why = "a car's data is laid out in another way"; return false; }
            other_car(&b[at], code, disk ? own : his, disk ? his : own);
            if (!d.run("UPDATE t_garage SET " + s + " = ? WHERE garage_id = ?", {b, id})) return false;
        }
        const std::string maker = disk ? c.donor_tuner : c.tuner;
        if (!maker.empty() && !d.run("UPDATE t_garage SET tuner_label = ? WHERE garage_id = ?", {maker, id})) return false;
        // its name stays in the list, so the garage of the launcher and of an unchanged game shows which one it is
        if (!d.run("UPDATE t_garage SET name_EN = ?, name_JP = ? WHERE garage_id = ?", {c.spec.name, c.spec.name, id})) return false;
        return d.run("UPDATE t_garage SET car_code = ? WHERE garage_id = ?", {code, id});
    }

    const std::vector<Car>& cars_;
    std::string tmp_;
};

}  // namespace owncar
