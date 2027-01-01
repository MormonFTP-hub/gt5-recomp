// test_owncar_save.cpp - own cars and the save (src/gt5_owncar_save.h), on made-up saves: what lies on the disk names no own car, what the
// game gets has them again, and without the mod, with another donor, with a sold car or a broken file nothing else is touched.
// Build: clang++ -std=c++20 -I../src test_owncar_save.cpp -ldl   (needs SQLite: Windows has it, Linux libsqlite3)   Exit 0 = all right.
//   test_owncar_save <GT5.0> <folder of tables> [file]    the same with a save of your own (a copy is changed, in memory) and your game's tables; file: what the disk gets
#include <stdio.h>

#include <filesystem>
#include <mutex>
#include <thread>

#include "gt5_owncar_save.h"

using namespace owncar;

static int s_bad;
static void ok(bool good, const std::string& what) { printf("  %s %s\n", good ? "ok   " : "WRONG", what.c_str()); fflush(stdout); s_bad += !good; }
static const char kTmp[] = "test_owncar.tmp";

static bool file(const std::filesystem::path& p, Bytes* o)
{
    FILE* f = fopen(p.string().c_str(), "rb");
    if (!f) return false;
    o->clear();
    uint8_t b[65536];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) o->insert(o->end(), b, b + n);
    fclose(f);
    return true;
}
static void put(const char* p, const Bytes& b) { FILE* f = fopen(p, "wb"); if (f) { fwrite(b.data(), 1, b.size(), f); fclose(f); } }

// ---- the save's format, written ---------------------------------------------------------------------------------------------------
struct Tree {
    std::vector<std::string> names;
    Bytes b;
    void name(const std::string& s) { size_t i = 0; while (i < names.size() && names[i] != s) i++; if (i == names.size()) names.push_back(s); b.push_back(7); b.push_back((uint8_t)i); }
    void map(uint32_t n) { b.push_back(9); add32(b, n); }
    void list(uint32_t n) { b.push_back(8); add32(b, n); }
    void u64(unsigned long long v) { b.push_back(0x0F); add32(b, (uint32_t)(v >> 32)); add32(b, (uint32_t)v); }
    void u32(uint32_t v) { b.push_back(0x0E); add32(b, v); }
    void blob(const Bytes& x) { b.push_back(6); add32(b, (uint32_t)x.size()); b.insert(b.end(), x.begin(), x.end()); }
    void car(const Bytes& x) { map(2); name("version"); u32(110); name("data"); blob(x); }
    Bytes block() const
    {
        Bytes o = {0x0E};
        add32(o, (uint32_t)(5 + b.size()));
        o.insert(o.end(), b.begin(), b.end());
        o.push_back((uint8_t)names.size());
        for (const std::string& s : names) { o.push_back((uint8_t)s.size()); o.insert(o.end(), s.begin(), s.end()); }
        return o;
    }
};

static Bytes car640(uint32_t code, uint32_t garage, const uint32_t* parts, uint32_t miles)
{
    Bytes d(kCarBytes, 0x11);
    w32(&d[0x0C], miles);
    w32(&d[kGarage], garage);
    d[0x90] = 3;
    for (int i = 0; i < kPlaceCount; i++) w32(&d[kPlaces[i].at], parts[i]);
    w32(&d[kCode], code);
    w32(&d[kCode2], code);
    return d;
}

struct G { long long id, date; uint32_t code; std::string name, tuner; Bytes a, b; };
static bool make_db(const std::vector<G>& cars, Bytes* out)
{
    remove(kTmp);
    {
        Db d;
        if (!d.open(kTmp) || !d.run("PRAGMA page_size=1024") || !d.run("CREATE TABLE t_garage (garage_id INTEGER PRIMARY KEY, car_code INTEGER, color INTEGER, tuner_label TEXT, year INTEGER, name_JP TEXT, name_EN TEXT, carparameter BLOB, obtained_date INTEGER, carparameterB BLOB, carparameterC BLOB)") ||
            !d.run("CREATE INDEX t_garage_idx1 ON t_garage (car_code)") || !d.run("CREATE TABLE t_other (a INTEGER, b BLOB)") || !d.run("INSERT INTO t_other VALUES (1, ?)", {Bytes(5000, 7)})) return false;
        for (const G& g : cars)
            if (!d.run("INSERT INTO t_garage VALUES (?, ?, 3, ?, 1990, ?, ?, ?, ?, ?, NULL)", {g.id, g.code, g.tuner, g.name, g.name, g.a, g.date, g.b})) return false;
    }
    return file(kTmp, out);
}
static Bytes column(const Bytes& d640) { Tree t; t.car(d640); return t.block(); }
static Bytes make_save(const std::vector<G>& cars, const Bytes& driven, const Bytes& arcade, unsigned long long fav)
{
    Tree t;
    t.map(1); t.name("user_profile"); t.map(3);
    t.name("cash"); t.u64(500000);
    t.name("context"); t.map(2); t.name("_car"); t.car(driven); t.name("_arcade_car"); t.list(1); t.car(arcade);
    t.name("option"); t.map(2); t.name("favorite_cars"); t.list(3); t.u64(0x10); t.u64(fav); t.u64(~0ull); t.name("racer_list_car"); t.u32((uint32_t)fav);
    const Bytes one = t.block();
    Bytes db;
    if (!make_db(cars, &db)) return {};
    remove(kTmp);
    Bytes two = {0x0E};
    add32(two, (uint32_t)(10 + db.size())); two.push_back(6); add32(two, (uint32_t)db.size());
    two.insert(two.end(), db.begin(), db.end());
    two.push_back(1); two.push_back(2); two.push_back('d'); two.push_back('b');
    Bytes f;
    add32(f, 0xF9); add32(f, 0x1234); add32(f, (uint32_t)one.size()); add32(f, (uint32_t)two.size());
    f.resize(32);
    f.insert(f.end(), one.begin(), one.end());
    f.insert(f.end(), two.begin(), two.end());
    return f;
}

// Everything a reader sees: each row, each number and block of the tree. skip: our own table left out.
static std::vector<std::string> seen(const Bytes& f)
{
    std::vector<std::string> o;
    const auto hex = [](const Bytes& b) { std::string s; char t[4]; for (uint8_t c : b) { snprintf(t, sizeof t, "%02x", c); s += t; } return s; };
    const Layout l = layout_of(f);
    if (!l.ok) return {"no save"};
    std::vector<Item> it;
    Walker::walk(&f[l.tree], l.tree_n, &it);
    for (const Item& i : it) o.push_back(i.path + "=" + hex(Bytes(f.begin() + (ptrdiff_t)(l.tree + i.at), f.begin() + (ptrdiff_t)(l.tree + i.at + i.size))));
    put(kTmp, Bytes(f.begin() + (ptrdiff_t)l.db, f.begin() + (ptrdiff_t)(l.db + l.db_n)));
    {
        Db d;
        d.open(kTmp);
        std::vector<std::string> tables;
        d.run("SELECT name FROM sqlite_master WHERE type = 'table' AND name <> 't_pc_own_car' ORDER BY name", {}, [&](const Db::Row& r) { tables.push_back(r.text(0)); });
        for (const std::string& t : tables) {
            int cols = 0;
            d.run("PRAGMA table_info(" + t + ")", {}, [&](const Db::Row&) { cols++; });
            d.run("SELECT * FROM " + t + " ORDER BY 1", {}, [&](const Db::Row& r) { std::string s = t; for (int i = 0; i < cols; i++) s += "|" + hex(r.blob(i)); o.push_back(s); });
        }
    }
    remove(kTmp);
    return o;
}
static int differing(const std::vector<std::string>& a, const std::vector<std::string>& b)
{
    if (a.size() != b.size()) return 100000;
    int n = 0;
    for (size_t i = 0; i < a.size(); i++) n += a[i] != b[i];
    return n;
}
static std::vector<std::vector<std::string>> ask(const Bytes& f, const std::string& what, int cols)
{
    std::vector<std::vector<std::string>> o;
    const Layout l = layout_of(f);
    put(kTmp, Bytes(f.begin() + (ptrdiff_t)l.db, f.begin() + (ptrdiff_t)(l.db + l.db_n)));
    { Db d; d.open(kTmp); if (!d.run(what, {}, [&](const Db::Row& r) { std::vector<std::string> v; for (int i = 0; i < cols; i++) v.push_back(r.text(i)); o.push_back(v); })) o.push_back({d.error}); }
    remove(kTmp);
    return o;
}
static Bytes change(const Bytes& f, const std::vector<std::pair<std::string, std::vector<Db::V>>>& what)       // as the game changes its save
{
    const Layout l = layout_of(f);
    put(kTmp, Bytes(f.begin() + (ptrdiff_t)l.db, f.begin() + (ptrdiff_t)(l.db + l.db_n)));
    { Db d; d.open(kTmp); for (const auto& w : what) if (!d.run(w.first, w.second)) printf("  (%s: %s)\n", w.first.c_str(), d.error.c_str()); }
    Bytes db;
    file(kTmp, &db);
    remove(kTmp);
    return with_db(f, l, db);
}
static bool names_own(const Bytes& f)                             // an own number in a place where a car is
{
    const Layout l = layout_of(f);
    std::vector<Item> it;
    Walker::walk(&f[l.tree], l.tree_n, &it);
    for (Item i : it) {
        i.at += l.tree;
        if (i.blob && i.size == kCarBytes) for (size_t a : {kCode, kCode2}) { const uint32_t n = be32(&f[i.at + a]); if (n >= kFirst && n < kPast) return true; }
        if (!i.blob && is_list(i.path)) { const auto n = number_at(f, i); if (n >= kFirst && n < kPast) return true; }
    }
    for (const auto& r : ask(f, "SELECT car_code FROM t_garage WHERE car_code >= 1824 AND car_code < 2048", 1)) { (void)r; return true; }
    for (const char* c : {"carparameter", "carparameterB"})
        for (const auto& r : ask(f, std::string("SELECT ") + c + " FROM t_garage", 1)) {
            const Bytes b(r[0].begin(), r[0].end());
            const size_t at = b.size() > 600 ? data_in(b) : 0;
            if (!at) continue;
            for (size_t a : {kCode, kCode2}) { const uint32_t n = be32(&b[at + a]); if (n >= kFirst && n < kPast) return true; }
            for (const auto& p : kPlaces) { const uint32_t n = be32(&b[at + p.at]); if (n >= kDefault && n < kChassis + kPast) return true; }
        }
    return false;
}

static Car car(const char* id, uint32_t code, const char* donor, uint32_t donor_code, uint32_t donor_rows)
{
    Car c;
    c.spec.id = id; c.spec.donor = donor; c.spec.name = std::string("My ") + id;
    c.code = code; c.donor_code = donor_code;
    c.donor_tuner = "alfa"; c.tuner = "own_me";
    for (uint32_t k = 0; k < 40; k++) { c.donor_slots[k][0] = c.slots[k][0] = k + 2; c.donor_slots[k][1] = c.slots[k][1] = donor_rows + k; }
    c.slots[5][1] = kChassis + code; c.slots[11][1] = kEngine + code; c.slots[9][1] = kDrive + code; c.slots[10][1] = kGear + code;
    return c;
}
static void parts_of(const Car& c, bool own, uint32_t* r) { for (int i = 0; i < kPlaceCount; i++) r[i] = (own ? c.slots : c.donor_slots)[kPlaces[i].slot][1]; }

static void made_up()
{
    const Car red = car("red", 0x730, "alto", 0x10, 0x100), blue = car("blue", 0x731, "alto", 0x10, 0x100);
    std::vector<Car> on{red, blue}, off{red, blue};
    for (Car& c : off) c.quiet = true;
    uint32_t own[kPlaceCount], own2[kPlaceCount], his[kPlaceCount];
    parts_of(red, true, own); parts_of(blue, true, own2); parts_of(red, false, his);
    uint32_t tuned[kPlaceCount];
    memcpy(tuned, own, sizeof own);
    tuned[3] = 0x9001; tuned[8] = 0x9002;                         // an engine and brakes from the tuning shop
    const std::vector<G> game = {
        {1, 1000, 0x10, "Alto", "alfa", column(car640(0x10, 1, his, 5)), {}},
        {2, 2000, 0x730, red.spec.name, "own_me", column(car640(0x730, 2, own, 70)), column(car640(0x730, 2, tuned, 70))},
        {3, 3000, 0x731, blue.spec.name, "own_me", column(car640(0x731, 3, own2, 80)), {}},
        {4, 4000, 0x25, "Brio", "beta", column(car640(0x25, 4, his, 5)), {}}};
    const Bytes f = make_save(game, car640(0x730, 2, own, 70), car640(0x731, 0, own2, 0), 0x730);
    ok(layout_of(f).ok && names_own(f), "a save as the game has it in memory: four cars, two of them own ones");
    const auto as_game = seen(f);

    bool ch = true;
    Bytes x = make_save({game[0], game[3]}, car640(0x10, 1, his, 5), car640(0x25, 0, his, 0), 0x25);
    const Bytes plain = x;
    Saver s(on, kTmp);
    ok(s.to_disk(x, &ch) && !ch && x == plain && s.to_game(x, &ch) && !ch && x == plain, "no own car in it: the same bytes, both ways");

    x = f;
    ok(s.to_disk(x, &ch) && ch && s.did.cars == 2 && s.did.places == 3, "to the disk: 2 cars, 3 other places " + s.why);
    const Bytes disk = x;
    ok(!names_own(disk), "no own number, no own part is on the disk");
    const auto on_disk = seen(disk);
    ok(on_disk.size() == as_game.size(), "nothing more and nothing less in it");
    int moved = 0;
    for (size_t i = 0; i < on_disk.size(); i++) moved += on_disk[i] != as_game[i];
    ok(moved == 5, "2 rows, 2 blocks and 1 number are others, the rest is as it was: " + std::to_string(moved));
    const auto row = ask(disk, "SELECT car_code, tuner_label, name_EN, carparameterB FROM t_garage WHERE garage_id = 2", 4);
    Bytes b(row[0][3].begin(), row[0][3].end());
    const size_t at = data_in(b);
    ok(row[0][0] == "16" && row[0][1] == "alfa" && row[0][2] == "My red" && be32(&b[at + kPlaces[3].at]) == 0x9001 && be32(&b[at + kPlaces[2].at]) == his[2] && be32(&b[at + 0x0C]) == 70, "it is the donor, with its own name, its bought parts and its kilometres");

    ok(s.to_game(x, &ch) && ch && s.did.cars == 2 && s.did.places == 3 && differing(seen(x), as_game) == 0, "back in the game everything is as it was");
    Bytes y = disk;
    s.to_game(y, &ch); s.to_disk(y, &ch);
    const size_t once = y.size();
    for (int i = 0; i < 6; i++) { s.to_game(y, &ch); s.to_disk(y, &ch); }
    ok(y.size() == once && once <= disk.size() + 1024 && differing(seen(y), on_disk) == 0, "again and again: it doesn't grow, the same content");

    Saver so(off, kTmp);
    y = disk;
    ok(so.to_game(y, &ch) && !ch && y == disk && so.did.waiting == 2, "the mod is off: the game gets what is on the disk");
    y = change(disk, {{"DELETE FROM t_garage WHERE garage_id = 1", {}}, {"UPDATE t_garage SET color = 9 WHERE garage_id = 2", {}}, {"DELETE FROM t_garage WHERE garage_id = 3", {}},
                      {"INSERT INTO t_garage VALUES (3, 16, 3, 'alfa', 1990, 'Alto', 'Alto', ?, 5000, NULL, NULL)", {column(car640(0x10, 3, his, 1))}}});
    ok(so.to_disk(y, &ch) && so.did.waiting >= 1, "played without it: two cars sold, one bought with a sold one's number");
    ok(s.to_game(y, &ch) && s.did.cars == 1, "the mod is on again: one own car, not the bought one");
    const auto r2 = ask(y, "SELECT garage_id, car_code, color FROM t_garage ORDER BY garage_id", 3);
    ok(r2.size() == 3 && r2[0][1] == "1840" && r2[0][2] == "9" && r2[1][1] == "16" && r2[2][1] == "37", "each row is the car it should be");
    Bytes z = y;
    ok(s.to_disk(z, &ch) && ask(z, "SELECT COUNT(*) FROM t_pc_own_car WHERE place = ''", 1)[0][0] == "1", "the sold one's mark is gone");

    // another PC or a folder with another name: its id isn't known
    std::vector<Car> other{car("green", 0x740, "alto", 0x10, 0x100)};
    Saver sg(other, kTmp);
    y = disk;
    ok(sg.to_game(y, &ch) && !ch && y == disk && sg.to_disk(y, &ch) && s.to_game(y, &ch) && s.did.cars == 2, "a car nobody knows stays the donor, and comes back with its mod");

    // another number: another PC, or the game has a car with it now
    std::vector<Car> moved_on{car("red", 0x7AA, "alto", 0x10, 0x100), car("blue", 0x731, "alto", 0x10, 0x100)};
    Saver sm(moved_on, kTmp);
    y = disk;
    ok(sm.to_game(y, &ch) && ask(y, "SELECT car_code FROM t_garage WHERE garage_id = 2", 1)[0][0] == std::to_string(0x7AA), "another number for the same car");

    // another donor
    std::vector<Car> changed{car("red", 0x730, "brio", 0x25, 0x300), blue};
    Saver sc(changed, kTmp);
    y = disk;
    ok(sc.to_game(y, &ch) && sc.did.cars == 2, "another donor in car.txt");
    const auto r3 = ask(y, "SELECT carparameterB FROM t_garage WHERE garage_id = 2", 1);
    b.assign(r3[0][0].begin(), r3[0][0].end());
    ok(be32(&b[data_in(b) + kPlaces[0].at]) == 0x300 && be32(&b[data_in(b) + kPlaces[3].at]) == 0x9001 && be32(&b[data_in(b) + kPlaces[2].at]) == kChassis + 0x730, "the old donor's own parts are the new one's, a bought part stays");
    ok(sc.to_disk(y, &ch) && ask(y, "SELECT car_code FROM t_garage WHERE garage_id = 2", 1)[0][0] == "37" && !names_own(y), "on the disk it is the new donor");

    // the game could not have them turned (no room, an error): the donors come back to be saved, and are own cars the next time
    y = disk;
    ok(s.to_disk(y, &ch) && s.did.cars == 0 && s.to_game(y, &ch) && s.did.cars == 2, "a start where they stayed donors loses none");

    // what isn't as expected
    int wrong = 0;
    for (size_t cut : {(size_t)0, (size_t)10, (size_t)40, f.size() / 2, f.size() - 1}) { Bytes h(f.begin(), f.begin() + (ptrdiff_t)cut), k = h; if (s.to_disk(h, &ch) || ch || h != k || s.to_game(h, &ch) || ch) wrong++; }
    Bytes hurt = f;
    const Layout l = layout_of(f);
    for (size_t i = l.db + 1024; i < l.db + l.db_n; i += 7) hurt[i] ^= 0x5A;
    Bytes k = hurt;
    if (s.to_disk(hurt, &ch) || hurt != k) wrong++;
    hurt = f;
    hurt[l.tree + 5] = 0x55;
    k = hurt;
    if (s.to_disk(hurt, &ch) || hurt != k) wrong++;
    ok(!wrong, "broken saves: refused, not a byte changed");
    Saver nowhere(on, "no/such/folder/x.tmp");
    k = f;
    const bool went = nowhere.to_disk(k, &ch);
    ok(!went && k == f && !nowhere.why.empty(), "no room for the temporary file: refused, not a byte changed (" + nowhere.why + ")");
    put("test_owncar.tmp-journal", Bytes(2000, 0xD9));            // of a start that was cut off
    put(kTmp, Bytes(99, 1));
    k = f;
    ok(s.to_disk(k, &ch) && differing(seen(k), on_disk) == 0, "left-overs of a start that was cut off are in nobody's way");

    // a save from another thread at the same time
    std::vector<std::thread> t;
    int bad = 0;
    std::mutex mu;
    for (int i = 0; i < 4; i++) t.emplace_back([&, i] {
        for (int n = 0; n < 20; n++) {
            Bytes q = f;
            bool c2 = false;
            Saver st(on, std::string(kTmp) + std::to_string(i));
            const bool good = st.to_disk(q, &c2) && c2 && q.size() == disk.size() && st.to_game(q, &c2) && st.did.cars == 2;
            std::lock_guard<std::mutex> g(mu);
            bad += !good;
        }
    });
    for (auto& q : t) q.join();
    ok(!bad, "four at the same time, twenty times each");
}

static void with_yours(const char* save, const char* tables, const char* keep)
{
    std::map<std::string, Bytes> g;
    for (const auto& e : std::filesystem::recursive_directory_iterator(tables)) {
        if (!e.is_regular_file()) continue;
        const std::string rel = low(std::filesystem::relative(e.path(), tables).generic_string());
        file(e.path(), &g[rel.find('/') == std::string::npos ? "specdb/g/" + rel : rel]);
    }
    Bytes f;
    if (!file(save, &f) || !layout_of(f).ok) { ok(false, "the save can be read"); return; }
    const auto rows = ask(f, "SELECT garage_id, car_code, name_EN FROM t_garage ORDER BY garage_id", 3);
    Labels lg;
    lg.read(g["specdb/g/generic_car.idi"]);
    std::vector<Car> cars;
    const std::string donor = rows.empty() ? "_500_f_68" : *lg.of((uint32_t)atoi(rows[0][1].c_str()));
    for (const char* id : {"mine", "also_mine"}) { Car c; c.spec = read_spec("donor = " + donor + "\nname = Test " + id + "\nmaker = Hand Made\npower = x2\n", id); cars.push_back(c); }
    Register reg;
    give_numbers(cars, reg, [](uint32_t) { return false; });
    Program prog;
    prog.room = 1;                                                // the game can be given makers
    const Built b = build(cars, "specdb/g/", [&](const std::string& p, Bytes* o) { const auto i = g.find(low(p)); if (i == g.end()) return false; *o = i->second; return true; }, prog);
    ok(b.why.empty() && cars.size() == 2, "two own cars from " + donor + " " + b.why);
    if (cars.size() != 2) return;
    Saver s(cars, kTmp);
    bool ch = false;
    Bytes x = f;
    ok(s.to_disk(x, &ch) && !ch && x == f && s.to_game(x, &ch) && !ch, "your save as it is: not a byte is changed " + s.why);
    if (rows.empty()) return;
    // the first car of the garage becomes an own one, and a second own car is bought, as the game would have them
    uint32_t own[kPlaceCount], his[kPlaceCount];
    rows_of(cars[0], own, his);
    const auto one = ask(f, "SELECT carparameter FROM t_garage WHERE garage_id = " + rows[0][0], 1);
    Bytes c0(one[0][0].begin(), one[0][0].end()), c1 = c0;
    const size_t at = data_in(c0);
    int fits = 0;
    for (int i = 0; i < kPlaceCount; i++) fits += be32(&c0[at + kPlaces[i].at]) == his[i];
    ok(at && car_in(&c0[at], 640) == cars[0].donor_code && fits == kPlaceCount, "your car's data is as expected: " + std::to_string(fits) + " of " + std::to_string(kPlaceCount) + " parts where they should be");
    other_car(&c0[at], cars[0].code, his, own);
    rows_of(cars[1], own, his);
    other_car(&c1[at], cars[1].code, his, own);
    w32(&c1[at + kGarage], 900);
    Bytes game = change(f, {{"UPDATE t_garage SET car_code = ?, carparameter = ?, name_EN = ?, name_JP = ?, tuner_label = 'own_hand_made' WHERE garage_id = " + rows[0][0], {cars[0].code, c0, cars[0].spec.name, cars[0].spec.name}},
                            {"INSERT INTO t_garage (garage_id, car_code, color, country, tuner_label, name_JP, name_EN, carparameter, obtained_date) SELECT 900, ?, color, country, 'own_hand_made', ?, ?, ?, obtained_date + 5 FROM t_garage WHERE garage_id = " + rows[0][0],
                             {cars[1].code, cars[1].spec.name, cars[1].spec.name, c1}}});
    int sheets = 1;                                                // later releases keep three settings of a car
    for (const auto& r : ask(f, "SELECT name FROM pragma_table_info('t_garage')", 1)) {
        if (r[0] == "carparameter" || r[0].compare(0, 12, "carparameter")) continue;
        const auto more = ask(f, "SELECT " + r[0] + " FROM t_garage WHERE garage_id = " + rows[0][0], 1);
        Bytes a(more[0][0].begin(), more[0][0].end()), z = a;
        const size_t p = a.empty() ? 0 : data_in(a);
        if (!p) continue;
        rows_of(cars[0], own, his);
        other_car(&a[p], cars[0].code, his, own);
        rows_of(cars[1], own, his);
        other_car(&z[p], cars[1].code, his, own);
        w32(&z[p + kGarage], 900);
        game = change(game, {{"UPDATE t_garage SET " + r[0] + " = ? WHERE garage_id = " + rows[0][0], {a}}, {"UPDATE t_garage SET " + r[0] + " = ? WHERE garage_id = 900", {z}}});
        sheets++;
    }
    printf("  %d settings a car\n", sheets);
    const Layout l = layout_of(game);
    std::vector<Item> it;
    Walker::walk(&game[l.tree], l.tree_n, &it);
    int driven = 0, blocks = 0;
    for (const Item& i : it) {
        if (!i.blob || i.size != kCarBytes) continue;
        blocks++;
        uint8_t* const d = &game[l.tree + i.at];
        if (car_in(d, 640) != cars[0].donor_code || be32(d + kGarage) != (uint32_t)atoi(rows[0][0].c_str())) continue;
        rows_of(cars[0], own, his);
        other_car(d, cars[0].code, his, own);
        driven++;
    }
    printf("  %d cars in the settings, %d of them the garage's first\n", blocks, driven);
    const auto want = seen(game);
    x = game;
    ok(s.to_disk(x, &ch) && ch && s.did.cars == 2 && s.did.places == driven && !names_own(x), "to the disk: no own number in it " + s.why);
    if (keep) put(keep, x);
    const auto d1 = seen(x), d0 = seen(f);
    int n = 0;
    for (const std::string& r : d0) n += std::find(d1.begin(), d1.end(), r) == d1.end();
    ok(n == 1, "against your own save one row is another, the renamed car: " + std::to_string(n));
    printf("  %zu bytes -> %zu bytes on the disk\n", game.size(), x.size());
    ok(s.to_game(x, &ch) && ch && differing(seen(x), want) == 0, "in the game all is as it was " + s.why);
}

int main(int argc, char** argv)
{
    if (!Sql::get()) { printf("no SQLite on this system\n"); return 1; }
    printf("made-up saves\n");
    made_up();
    if (argc > 2) { printf("%s\n", argv[1]); with_yours(argv[1], argv[2], argc > 3 ? argv[3] : nullptr); }
    printf(s_bad ? "%d WRONG\n" : "all right\n", s_bad);
    return s_bad != 0;
}
