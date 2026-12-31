// test_owncar.cpp - a car of the player's own in the game's car database (src/gt5_owncar.h), on a small made-up database: reading and
// writing the tables, a car's rows, names, parts, lists, numbers, the figures of car.txt, texts, paths, pictures, and what isn't as expected.
// Build: clang++ -std=c++20 -I../src test_owncar.cpp   Exit 0 = all right.
//   test_owncar <folder>    the same on the tables of your own game: <folder>/<TABLE>.dbt ..., and the lists and scripts by their paths below it
#include <stdio.h>

#include <filesystem>

#include "gt5_owncar.h"
#include "gt5_owncar_pic.h"

using namespace owncar;

static int s_bad;
static void ok(bool good, const std::string& what) { printf("  %s %s\n", good ? "ok   " : "WRONG", what.c_str()); s_bad += !good; }
static Bytes bytes(const std::string& s) { return Bytes(s.begin(), s.end()); }
static Bytes no_tail(Bytes b) { while (!b.empty() && !b.back()) b.pop_back(); return b; }
static bool near_(double a, double b) { return fabs(a - b) < 1e-6; }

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

// ---- a small database ----------------------------------------------------------------------------------------------------------

static const char kDir[] = "specdb/x/";
static std::map<std::string, Bytes> small()
{
    std::map<std::string, Bytes> v;
    const auto put = [&](const std::string& n, const Rows& r, const Labels& l) { v[kDir + low(n) + ".dbt"] = r.write(); v[kDir + low(n) + ".idi"] = l.write(); };
    struct C { const char* label; uint32_t code; const char* model; } cars[] = {{"alto", 0x10, "00010010"}, {"brio_rs", 0x25, "00020025"}, {"zeta", 0x6CC, "00030001"}};
    Rows gc, dp, vr, wh, cc, mi, mk, tu;
    Labels lgc, ldp, lvr, lwh, lcc, lmi, lmk, ltu;
    gc.len = 47; dp.len = 322; vr.len = 44; wh.len = 32; cc.len = 24; mi.len = 59; mk.len = tu.len = 4;
    Rows part[4]; Labels lpart[4];
    const char* const pn[] = {"CHASSIS", "ENGINE", "DRIVETRAIN", "GEAR"};
    const uint32_t len[] = {68, 116, 21, 45}, tab[] = {7, 13, 11, 12}, slot[] = {5, 11, 9, 10};
    for (int i = 0; i < 4; i++) { part[i].len = len[i]; lpart[i].table = tab[i]; }
    ldp.table = 37;
    Strings uni, by;
    uni.k1 = 0x10000;
    for (const char* s : {"nothing", "alfa", "beta", "00010010", "00020025", "00030001"}) uni.s.push_back(s);
    by.s = {"Alto", "Brio RS", "Zeta"};
    Parts pi;
    memcpy(pi.head, "GTST\1\0\0\0\0\0\0\2\0\0\0\0", 16);
    pi.version = 0xBC1;
    int k = 0;
    for (const C& c : cars) {
        Bytes g(47), d(322), ch(68), en(116), dt(21), ge(45), var(44), w(32), nm(12);
        w32(&g[0], 0x25); w32(&g[4], 0x100 + c.code); w32(&g[8], k == 2 ? 0 : 15000 + k); w32(&g[16], 3); w16(&g[32], 1990); g[38] = 7; g[39] = 1; g[40] = (uint8_t)(k ? 2 : 1);
        w16(&ch[6], 1000); w16(&ch[12], 1000); ch[34] = 55; ch[44] = 32;
        w16(&ch[0], 4000); w16(&ch[8], 4010); w16(&ch[2], 1300); w16(&ch[4], 2500); w16(&ch[18], 1450); w16(&ch[20], 1440); w16(&ch[22], 1700); w16(&ch[24], 1700);
        w32(&en[0], 500 + (uint32_t)k); w16(&en[28], 100); w16(&en[30], 1500); en[84] = 70; en[85] = 72; en[87] = 3; en[88] = 10; en[89] = 40; en[90] = 72; en[112] = 70;
        w16(&en[34], 1000); w16(&en[36], 1500); w16(&en[38], 990);
        for (int i = 0; i < 5; i++) w16(&ge[2 * (size_t)i], 3000 - 500 * (uint32_t)i);
        w16(&ge[24], 3500); w16(&ge[26], 4500); w16(&ge[28], 4000);
        for (int i = 0; i < 40; i++) { w32(&d[8 * (size_t)i], 0xFFFFFFFF); w32(&d[8 * (size_t)i + 4], 0xFFFFFFFF); }
        w32(&d[0], 2); w32(&d[4], 0x33);
        const Bytes* own[] = {&ch, &en, &dt, &ge};
        std::vector<Part>& list = pi.cars[c.code];
        list.push_back({2, 0x33, 0});
        for (int i = 0; i < 4; i++) {
            const uint32_t id = 0x40 + c.code;
            part[i].add(id, *own[i]);
            lpart[i].add(std::string(1, (char)(pn[i][0] + 32)) + (char)(pn[i][1] + 32) + "_" + c.label + "_a", id);
            w32(&d[8 * slot[i]], tab[i]); w32(&d[8 * slot[i] + 4], id);
            list.push_back({tab[i], id, 0});
        }
        list.push_back({12, 0x9000 + c.code, 1});               // a close gearbox of the donor's
        gc.add(c.code, g); lgc.add(c.label, c.code);
        dp.add(0x100 + c.code, d); ldp.add(std::string("df_pt_") + c.label, 0x100 + c.code);
        w32(&var[0], 3 + (uint32_t)k);
        for (int i = 0; i < 3; i++) { w32(&var[4], (uint32_t)i); vr.add(c.code, var); }
        lvr.add(c.label, c.code);
        wh.add(c.code, w); wh.add(c.code, w); lwh.add(c.label, c.code);
        cc.add(c.code, Bytes(24)); lcc.add(c.label, c.code);
        mi.add(1 + (uint32_t)k, Bytes(59, (uint8_t)(k + 1))); lmi.add(c.model, 1 + (uint32_t)k);
        k++;
    }
    for (uint32_t i = 1; i < 3; i++) { Bytes n(4); w32(&n[0], i); mk.add(i, n); tu.add(i, n); lmk.add(uni.s[i], i); ltu.add(uni.s[i], i); }
    put("GENERIC_CAR", gc, lgc); put("DEFAULT_PARTS", dp, ldp); put("VARIATION", vr, lvr); put("WHEEL", wh, lwh); put("CAR_CUSTOM_INFO", cc, lcc); put("MODEL_INFO", mi, lmi);
    put("MAKER", mk, lmk); put("TUNER", tu, ltu);
    for (int i = 0; i < 4; i++) put(pn[i], part[i], lpart[i]);
    Rows nm; Labels ln; nm.len = 12; k = 0;
    for (const C& c : cars) { Bytes n(12); for (size_t i = 0; i < 3; i++) w32(&n[4 * i], (uint32_t)k); nm.add(c.code, n); ln.add(c.label, c.code); k++; }
    put("CAR_NAME_ALPHABET", nm, ln); put("CAR_NAME_JAPAN", nm, ln);
    for (const char* const* l = languages(); *l; l++) { put(std::string("CAR_NAME_") + *l, nm, ln); v[kDir + std::string(*l) + "_strdb.sdb"] = by.write(); }
    v[std::string(kDir) + "unistrdb.sdb"] = uni.write();
    Bytes a, b;
    pi.write(&a, &b);
    v[std::string(kDir) + "partsinfo.tbi"] = a; v[std::string(kDir) + "partsinfo.tbd"] = b;
    v["textdata/gt5/carlist.xml"] = bytes("<CarData>\n\t<car code=\"alto\" model=\"premium\" arcade=\"1\" car_dealer=\"1\"/>\n</CarData>\n");
    v["textdata/gt5/dealerlist.xml"] = bytes("<DealerData>\n\t<dealer code=\"alfa\"/>\n</DealerData>\n");

    // a script: "other" has a table and a number, then the cars' list has them
    splitbots::Script s;
    Bytes code = bytes("ADCH012");
    code.push_back(0);
    const char* const names[] = {"TABLE_VERSION", "t_other", "t_car_data"};
    splitbots::Script::put_var(code, 3);
    for (const char* n : names) { splitbots::Script::put_var(code, (uint32_t)strlen(n)); code.insert(code.end(), n, n + strlen(n)); }
    const auto u = [&](uint32_t x) { splitbots::Script::put32(code, x); };
    code.push_back(0); code.push_back(0); code.push_back(0);     // no lines
    for (int i = 0; i < 6; i++) u(0);
    u(8);
    for (int m = 0; m < 2; m++) {
        code.push_back(splitbots::INT); u(m ? 120 : 7);
        code.push_back(splitbots::VAR_TO); u(1); code.push_back(0); u(1);
        code.push_back(splitbots::SET);
        code.push_back(0x1C); code.push_back((uint8_t)(1 + m));
    }
    v["scripts/gt5/packed_main_loop.adc"] = code;
    return v;
}

static Load from(const std::map<std::string, Bytes>& v) { return [&v](const std::string& p, Bytes* o) { const auto i = v.find(low(p)); if (i == v.end()) return false; *o = i->second; return true; }; }

static std::vector<Car> cars_of(std::initializer_list<std::pair<const char*, const char*>> texts)
{
    std::vector<Car> c;
    for (const auto& t : texts) { Car x; x.spec = read_spec(t.second, t.first); c.push_back(x); }
    return c;
}

// What the game would find: a table of the result, else the game's own.
struct World {
    const std::map<std::string, Bytes>&base, &over;
    std::string dir;
    Bytes get(const std::string& n) const { const std::string k = low(dir + n); const auto i = over.find(k); if (i != over.end()) return i->second; const auto j = base.find(k); return j == base.end() ? Bytes() : j->second; }
    Rows rows(const std::string& n) const { Rows r; r.read(get(n + ".dbt")); return r; }
    Labels labels(const std::string& n) const { Labels l; l.read(get(n + ".idi")); return l; }
};

// What the game's program knows of makers, as the TUNER table has them (here and in the real game they are the same).
static Program table_program(const std::map<std::string, Bytes>& base, const std::string& dir, bool room)
{
    Program p;
    const World w{base, {}, dir};
    const Labels t = w.labels("TUNER"), m = w.labels("MAKER");
    for (const auto& l : t.l) p.label[1][l.second] = l.first;
    for (const auto& l : m.l) p.label[0][l.second] = l.first;
    p.room = room ? 0x1000 : 0;
    return p;
}

static std::vector<std::string> codes(const std::string& xml, const std::string& what, const std::string& with)      // <what code="..." with it in the line
{
    std::vector<std::string> o;
    for (size_t b = 0; (b = xml.find("<" + what + " code=\"", b)) != std::string::npos;) {
        const size_t q = b + what.size() + 8, e = xml.find('"', q), end = xml.find('>', b);
        if (xml.substr(b, end - b).find(with) != std::string::npos) o.push_back(xml.substr(q, e - q));
        b = end;
    }
    return o;
}
// The showrooms that came into the dealership: each must have a car for sale, found the way the game does (the car's number, the maker's
// number in its row, the label its program has for that). A showroom without one locks the menu. "": all have. *n: how many came.
static std::string empty_showrooms(const std::map<std::string, Bytes>& base, const std::string& dir, const Built& b, const Program& p, size_t* n)
{
    const auto text = [&](const char* k, bool now) { const auto i = b.files.find(k); const Bytes& x = now && i != b.files.end() ? i->second : base.at(k); return std::string(x.begin(), x.end()); };
    const World w{base, b.files, dir};
    const Labels lg = w.labels("GENERIC_CAR");
    const Rows gc = w.rows("GENERIC_CAR");
    std::set<std::string> there;
    for (const std::string& c : codes(text("textdata/gt5/carlist.xml", true), "car", "car_dealer=\"1\"")) {
        const uint32_t* const id = lg.get(c);
        const Bytes* const r = id ? gc.get(*id) : nullptr;
        if (!r) continue;
        const uint32_t t = (*r)[40];
        std::string label = p.tuners().count(t) ? p.tuners().at(t) : "";
        for (const Maker& m : b.makers) if (label.empty() && m.number == t && p.room) label = m.code;
        if (label != "polyphony") there.insert(label);
    }
    const auto was = codes(text("textdata/gt5/dealerlist.xml", false), "dealer", ""), now = codes(text("textdata/gt5/dealerlist.xml", true), "dealer", "");
    std::string bad;
    *n = 0;
    for (const std::string& d : was) if (std::find(now.begin(), now.end(), d) == now.end()) bad += d + " is gone ";
    for (const std::string& d : now) if (std::find(was.begin(), was.end(), d) == was.end()) { ++*n; if (!there.count(d)) bad += d + " is empty "; }
    return bad;
}

static uint32_t first_row_of(uint32_t table, const Car& c)
{
    for (int k = 0; k < 40; k++) if (c.slots[k][0] == table && c.slots[k][1] != c.donor_slots[k][1]) return c.slots[k][1];
    return 0;
}

static Bytes model_row(const World& w, const std::string& code)
{
    const Labels l = w.labels("MODEL_INFO");
    const Rows r = w.rows("MODEL_INFO");
    return l.get(code) && r.get(*l.get(code)) ? *r.get(*l.get(code)) : Bytes(1, (uint8_t)code.size());
}

static void checks(const std::map<std::string, Bytes>& base, const std::string& dir, const std::string& donor, const std::string& donor2, const std::string& maker, bool real)
{
    std::vector<Car> cars = cars_of({{"My Car", ("donor = " + donor + "\nname = Test Car One\nshort = One\nmaker = Hand Made\ncountry = SE\nyear = 2019\nprice = 12345\nweight = 900\nwheelbase = 2.9\ntrack_rear = +100\nwidth = x1.1\npower = x1.5\ngear1 = 2.5\nwhat = 1\n").c_str()},
                                     {"second", ("id = two\ndonor = " + donor2 + "\nname = Второй\nmaker = " + maker + "\nengine = " + donor + "\ndealer = 0\n").c_str()},
                                     {"nodonor", "donor = no_such_car\nname = X\n"}});
    Register reg;
    reg["was_here"] = {0x7A0, donor, "Sold Long Ago"};
    add_quiet(cars, reg);
    cars[0].body = {{"wheelbase", "2000"}, {"track_front", "1234"}, {"length", "4321"}, {"weight", "1"}, {"height", "soon"}};      // as car_model.py writes them
    const World before{base, {}, dir};
    const Rows gc0 = before.rows("GENERIC_CAR");
    give_numbers(cars, reg, [&](uint32_t n) { return gc0.get(n) != nullptr; });
    const Program prog = table_program(base, dir, true);
    const Built b = build(cars, dir, from(base), prog);
    ok(b.why.empty() && cars.size() == 3, "three of four cars are made, the one without a donor is left out " + b.why);
    if (!b.why.empty()) return;
    const World w{base, b.files, dir};
    const Rows gc = w.rows("GENERIC_CAR"), dp = w.rows("DEFAULT_PARTS"), va = w.rows("VARIATION");
    const Labels lg = w.labels("GENERIC_CAR");
    bool same = gc.r.size() == gc0.r.size() + 3;
    for (const auto& r : gc0.r) { const Bytes* x = gc.get(r.first); same = same && x && *x == r.second; }
    ok(same, "every car of the game is as it was, three more behind them");
    size_t rows = 0;
    for (const auto& f : b.files) {
        if (f.first.size() < 4 || f.first.substr(f.first.size() - 4) != ".dbt") continue;
        Rows a, o;
        const std::string n = f.first.substr(dir.size(), f.first.size() - dir.size() - 4);
        if (!a.read(f.second) || !o.read(before.get(n + ".dbt"))) { ok(false, n + " reads back"); continue; }
        size_t i = 0;
        for (const auto& r : a.r) if (i < o.r.size() && o.r[i].first == r.first && o.r[i].second == r.second) i++;
        if (i != o.r.size() || !std::is_sorted(a.r.begin(), a.r.end(), [](const auto& x, const auto& y) { return x.first < y.first; })) ok(false, n + ": the game's own rows are all there, in order");
        Labels l;
        if (!l.read(w.get(n + ".idi")) || !std::is_sorted(l.l.begin(), l.l.end(), [](const auto& x, const auto& y) { return Labels::before(x.first, y.first); })) ok(false, n + ": labels in order");
        rows += a.r.size() - o.r.size();
    }
    ok(rows > 30, "all changed tables hold the game's own rows in order, and " + std::to_string(rows) + " new ones");

    const Car &one = cars[0], &two = cars[1];
    const Bytes* g = gc.get(one.code);
    ok(lg.get(one.label) && *lg.get(one.label) == one.code && be16(&(*g)[32]) == 2019 && be32(&(*g)[8]) == 12345 && (*g)[38] == 12, "year, price and country");
    const Rows ch = w.rows("CHASSIS"), en = w.rows("ENGINE"), ge = w.rows("GEAR");
    const Bytes &e0 = *en.get(one.donor_slots[11][1]), &e1 = *en.get(kEngine + one.code), &e2 = *en.get(kEngine + two.code);
    const Bytes &c1 = *ch.get(kChassis + one.code), &c0 = *ch.get(one.donor_slots[5][1]);
    ok(be16(&c1[6]) == 900, "weight");
    const auto near16 = [&](size_t at, double v) { return fabs(be16(&c1[at]) - v) <= 1; };
    ok(near16(4, 2900) && near16(18, 1234) && near16(20, be16(&c0[20]) + 100) && near16(0, 4321) && near16(8, 4321 + be16(&c0[8]) - be16(&c0[0])) && near16(22, be16(&c0[22]) * 1.1) && be16(&c1[2]) == be16(&c0[2]),
       "axles and tracks, length and width: car.txt's, then the body's, then the donor's");
    ok(one.axles[0] == 2900 && !one.axles[1] && one.axles[2] == be16(&c1[20]) && !two.axles[0] && *ch.get(kChassis + two.code) == *ch.get(two.donor_slots[5][1]), "what car.txt says about the axles goes to the converter");
    ok(fabs(of_curve(e1, true) / of_curve(e0, true) - 1.5) < 0.02 && be32(&e1[0]) == be32(&e0[0]), "half as much power again, the donor's sound");
    ok(e2 == e0, "the second car has the first one's donor's engine");
    ok(be16(&(*ge.get(kGear + one.code))[0]) == 2500, "first gear");
    const Bytes& d = *dp.get(be32(&(*g)[4]));
    int other = 0;
    for (size_t k = 0; k < 40; k++) other += be32(&d[8 * k]) != one.donor_slots[k][0] || be32(&d[8 * k + 4]) != one.donor_slots[k][1];
    ok(other == 4, "four of its parts are its own, the others the donor's");
    std::string name;
    for (const char* t : {"CAR_NAME_british", "CAR_NAME_japanese", "CAR_NAME_ALPHABET"}) {
        const std::string l = t + 9;
        Strings s;
        s.read(w.get(l == "ALPHABET" ? "UnistrDB.sdb" : l + "_StrDB.sdb"));
        const Rows n = w.rows(t);
        name += s.s[be32(&(*n.get(one.code))[0])] + "|" + s.s[be32(&(*n.get(one.code))[8])] + "|";
    }
    ok(name == "Test Car One|One|Test Car One|One|Test Car One|One|", "its names in every language: " + name);
    Strings uni;
    uni.read(w.get("UnistrDB.sdb"));
    const size_t v0 = va.at(one.code), vd = va.at(one.donor_code);
    size_t nv = 0, nd = 0;
    for (size_t i = v0; i < va.r.size() && va.r[i].first == one.code; i++) nv++;
    for (size_t i = vd; i < va.r.size() && va.r[i].first == one.donor_code; i++) nd++;
    ok(nv == nd && uni.s[be32(&va.r[v0].second[0])] == one.model && model_row(w, one.model) == model_row(w, one.donor_model), "all colours of the donor, a model code of its own: " + one.model);
    Bytes tbi = w.get("PartsInfo.tbi"), tbd = w.get("PartsInfo.tbd");
    Parts p, p0;
    ok(p.read(tbi, tbd) && p0.read(before.get("PartsInfo.tbi"), before.get("PartsInfo.tbd")) && p.cars.size() == p0.cars.size() + 3, "the list of parts reads back");
    int ours = 0;
    for (const Part& x : p.cars[one.code]) { ours += x.row == first_row_of(x.table, one); }
    ok(p.cars[one.code].size() == p0.cars[one.donor_code].size() && ours == 4, "every part of the donor can be fitted, the four own ones instead of his");
    ok(b.makers.size() == 1 && b.makers[0].name == "Hand Made" && one.tuner == "own_hand_made" && two.tuner == maker, "a maker of its own, and one of the game's");
    const std::string list((const char*)b.files.at("textdata/gt5/carlist.xml").data(), b.files.at("textdata/gt5/carlist.xml").size());
    ok(list.find("\"own_my_car\" model=\"premium\" arcade=\"1\" car_dealer=\"1\"") != std::string::npos && list.find("\"own_two\" model=\"premium\" arcade=\"1\" car_dealer=\"0\"") != std::string::npos &&
       list.find("own_was_here") == std::string::npos, "in the dealership and in Arcade as asked, the quiet one in neither");
    const std::string dl((const char*)b.files.at("textdata/gt5/dealerlist.xml").data(), b.files.at("textdata/gt5/dealerlist.xml").size());
    ok(dl.find("<dealer code=\"own_hand_made\"/>") != std::string::npos, "its maker has a dealership");
    size_t rooms = 0;
    std::string none = empty_showrooms(base, dir, b, prog, &rooms);
    ok(none.empty() && rooms >= 1, "every showroom that came has a car in it " + none);
    const Bytes &s0 = base.at("scripts/gt5/packed_main_loop.adc"), &s1 = b.files.at("scripts/gt5/packed_main_loop.adc");
    uint32_t was = 0, now = 0;
    const size_t at = list_number_at(s0, &was);
    const size_t at1 = list_number_at(s1, &now);
    ok(at && at1 == at && (real || was == 120) && now >= 100000 && s0.size() == s1.size(), "the list's number: " + std::to_string(was) + " -> " + std::to_string(now));
    size_t diff = 0;
    for (size_t i = 0; i < s0.size(); i++) diff += s0[i] != s1[i];
    ok(diff <= 4, "nothing else in the script is changed");
    const Built again = build(cars, dir, from(base), prog);
    ok(again.files == b.files, "the same cars give the same files");
    const auto quiet = std::find_if(cars.begin(), cars.end(), [](const Car& c) { return c.quiet; });
    std::vector<Car> only{*quiet};
    const Built q = build(only, dir, from(base), prog);
    ok(q.why.empty() && !q.files.count("textdata/gt5/carlist.xml") && !q.files.count("scripts/gt5/packed_main_loop.adc"), "a quiet copy alone changes no list and no script");

    // the ways a showroom could stay empty
    const auto with = [&](const std::string& more, const Program& p, Built* o, const std::string& from_car) {
        std::vector<Car> c = cars_of({{"it", ("donor = " + from_car + "\n" + more).c_str()}});
        Register r;
        give_numbers(c, r, [&](uint32_t n) { return gc0.get(n) != nullptr; });
        *o = build(c, dir, from(base), p);
        return c;
    };
    const Program no_room = table_program(base, dir, false);
    Program odd = prog;                                         // the donor's maker is one whose cars the game hides
    const uint32_t his = (*gc0.get(*before.labels("GENERIC_CAR").get(donor)))[40];
    odd.label[1][his] = "polyphony";
    Built x;
    std::vector<Car> c = with("maker = Nobody\ndealer = 0\n", prog, &x, donor);
    none = empty_showrooms(base, dir, x, prog, &rooms);
    ok(x.why.empty() && rooms == 0 && none.empty() && c[0].tuner == "own_nobody" && !x.files.count("textdata/gt5/dealerlist.xml"), "a car that isn't for sale: its maker has no showroom " + none);
    c = with("maker = Nobody\n", no_room, &x, donor);
    none = empty_showrooms(base, dir, x, no_room, &rooms);
    ok(x.why.empty() && none.empty() && x.makers.empty() && c[0].tuner == c[0].donor_tuner && !c[0].tuner.empty() && !c[0].said.empty() && !x.files.count(dir.empty() ? "" : low(dir) + "tuner.dbt"), "no way to add a maker: the car stands with its donor's " + none);
    c = with("", odd, &x, donor);
    none = empty_showrooms(base, dir, x, odd, &rooms);
    ok(x.why.empty() && none.empty() && rooms == 1 && x.makers.size() == 1 && x.makers[0].name == "Own Cars" && c[0].tuner == "own_own_cars", "a donor whose maker keeps its cars hidden: a showroom of its own " + none);
    odd.room = 0;
    c = with("", odd, &x, donor);
    none = empty_showrooms(base, dir, x, odd, &rooms);
    ok(x.why.empty() && none.empty() && rooms == 0 && !c[0].spec.dealer && !c[0].said.empty(), "the same with no way to add one: not for sale, and that is said " + none);
    odd = prog;
    odd.label[1].erase(his);
    odd.room = 0;
    c = with("", odd, &x, donor);
    none = empty_showrooms(base, dir, x, odd, &rooms);
    ok(x.why.empty() && none.empty() && rooms == 0 && !c[0].spec.dealer, "a maker's number that the program doesn't know: not for sale " + none);
    std::string spaced(1, (char)(maker[0] - 32));                 // "A lfa"
    spaced += " " + maker.substr(1);
    c = with("maker = " + spaced + "\n", prog, &x, donor2);
    ok(x.why.empty() && x.makers.empty() && c[0].tuner == maker, "a maker of the game with blanks and capitals: " + spaced);
    Program taken = prog;                                         // the program uses the first numbers itself
    taken.label[0][kMakerFirst] = taken.label[1][kMakerFirst + 1] = "x";
    c = with("maker = Nobody\n", taken, &x, donor);
    ok(x.makers.size() == 1 && x.makers[0].number == kMakerFirst + 2, "a number that is free in the program too");
    {
        std::vector<Car> two2 = cars_of({{"gone", "donor = no_such_car\nmaker = Ghost\n"}, {"here", ("donor = " + donor + "\nmaker = Nobody\nlevel = 40\n").c_str()}});
        Register r;
        give_numbers(two2, r, [&](uint32_t n) { return gc0.get(n) != nullptr; });
        const Built y = build(two2, dir, from(base), prog);
        none = empty_showrooms(base, dir, y, prog, &rooms);
        ok(y.why.empty() && none.empty() && rooms == 1 && y.makers.size() == 1, "a car that can't be made leaves no showroom behind " + none);
    }
    if (real) printf("  %zu files, %zu of them tables\n", b.files.size(), (size_t)std::count_if(b.files.begin(), b.files.end(), [](const auto& f) { return f.first.find(".dbt") != std::string::npos; }));
}

// ---- the makers in the game's program ---------------------------------------------------------------------------------------------

static void program()
{
    printf("the program's makers\n");
    Bytes image(kProgramTo);
    uint8_t* const m = image.data();
    uint32_t text = 0x20000;
    const auto label = [&](const std::string& s) { memcpy(m + text, s.c_str(), s.size() + 1); const uint32_t at = text; text += (uint32_t)s.size() + 1; return at; };
    const uint32_t la = 0x180000, lb = la + 8 * 41, at = 0x190000;
    for (int k = 0; k < 2; k++) for (uint32_t i = 0; i < 40; i++) {             // the first four as in every release
        static const char* const first[] = {"nothing", "acura", "alfaromeo", "astonmartin"};
        const uint32_t e = (k ? lb : la) + 8 * i;
        w32(m + e, i ? i + 1 : 0);
        w32(m + e + 4, label(i < 4 ? first[i] : (k ? "tuner" : "maker") + std::to_string(i + 1)));
    }
    Program p;
    ok(!find_program(m, &p) && !p.at && p.tuners().empty(), "lists that nothing names: no");
    const auto place = [&](uint32_t to) { w32(m + to, la); w32(m + to + 4, 40); w32(m + to + 8, lb); w32(m + to + 12, 40); };
    place(at);
    ok(find_program(m, &p) && p.at == at && p.list[0] == la && p.list[1] == lb && p.count[0] == 40 && p.makers().at(9) == "maker9" && p.tuners().at(9) == "tuner9" && p.tuners().at(3) == "alfaromeo", "both lists and where they begin");
    Program q;
    place(at + 0x100);
    ok(!find_program(m, &q), "two places name them: no");
    memset(m + at + 0x100, 0, 16);
    w32(m + at + 4, 3);
    ok(!find_program(m, &q), "a length that can't be: no");
    w32(m + at + 4, 44);
    ok(!find_program(m, &q), "a list that runs out of labels: no");
    place(at);

    // the game's own two questions
    const auto rd = [&](uint32_t ea) { return be32(m + ea); };
    const auto of_number = [&](int k, uint32_t n) { const uint32_t l = rd(at + 8 * (uint32_t)k), c = rd(at + 8 * (uint32_t)k + 4); for (uint32_t i = 0; i < c; i++) if (rd(l + 8 * i) == n) return std::string((const char*)m + rd(l + 8 * i + 4)); return std::string(); };
    const auto of_label = [&](int k, const std::string& s) { const uint32_t l = rd(at + 8 * (uint32_t)k), c = rd(at + 8 * (uint32_t)k + 4); for (uint32_t i = 0; i < c; i++) if (s == (const char*)m + rd(l + 8 * i + 4)) return rd(l + 8 * i); return ~0u; };
    const std::vector<Maker> own = {{"own_wobbleton_motor_works", "Wobbleton Motor Works", 0xC0}, {"own_x", "X", 0xC1}};
    const Bytes before(image);
    ok(!put_makers(m, p, own) && image == before, "no memory for them: nothing is changed");
    p.room = 0x300000;
    p.bytes = program_room(p, own.size()) - 1;
    ok(!put_makers(m, p, own) && image == before, "too little of it: nothing is changed");
    p.bytes = program_room(p, own.size());
    memset(m + p.room, 0xEE, p.bytes + 64);
    bool good = put_makers(m, p, own);
    for (int k = 0; k < 2; k++) {
        for (uint32_t n = 0; n < 60; n++) { const auto i = p.label[k].find(n); good = good && of_number(k, n) == (i == p.label[k].end() ? "" : i->second); }
        for (const Maker& x : own) good = good && of_number(k, x.number) == x.code && of_label(k, x.code) == x.number;
        good = good && of_label(k, "acura") == 2 && of_label(k, "own_y") == ~0u && rd(rd(at + 8 * (uint32_t)k) + 8 * 42 + 4) == 0;
    }
    ok(good && m[p.room + p.bytes] == 0xEE, "the new makers have their labels and numbers, all others theirs");
    ok(std::equal(image.begin() + 0x10000, image.begin() + at, before.begin() + 0x10000), "the game's own lists are as they were");
    ok(!find_program(m, &q), "done twice: the lists in use are no longer the program's");
}

// ---- pictures --------------------------------------------------------------------------------------------------------------------

// A PNG with nothing packed; how: the way each line is written (0 to 4), one after the other. px: the bytes of the lines.
static Bytes png(int w, int h, int depth, int kind, const Bytes& px, const Bytes& colours = {}, const Bytes& solid = {})
{
    Bytes o = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    const auto piece = [&](const char* n, const Bytes& d) { add32(o, (uint32_t)d.size()); o.insert(o.end(), n, n + 4); o.insert(o.end(), d.begin(), d.end()); add32(o, 0); };
    Bytes head;
    add32(head, (uint32_t)w); add32(head, (uint32_t)h);
    for (int b : {depth, kind, 0, 0, 0}) head.push_back((uint8_t)b);
    piece("IHDR", head);
    if (!colours.empty()) piece("PLTE", colours);
    if (!solid.empty()) piece("tRNS", solid);
    const size_t line = px.size() / (size_t)h, unit = std::max((size_t)1, line / (size_t)w);
    Bytes raw;
    for (size_t y = 0; y < (size_t)h; y++) {
        const int how = depth < 8 ? 0 : (int)(y % 5);
        raw.push_back((uint8_t)how);
        for (size_t i = 0; i < line; i++) {
            const uint8_t* const r = &px[y * line];
            const int a = i >= unit ? r[i - unit] : 0, b = y ? r[(ptrdiff_t)i - (ptrdiff_t)line] : 0, c = y && i >= unit ? r[(ptrdiff_t)i - (ptrdiff_t)line - (ptrdiff_t)unit] : 0, p = a + b - c;
            const int near4 = abs(p - a) <= abs(p - b) && abs(p - a) <= abs(p - c) ? a : abs(p - b) <= abs(p - c) ? b : c;
            raw.push_back((uint8_t)(r[i] - (how == 1 ? a : how == 2 ? b : how == 3 ? (a + b) / 2 : how == 4 ? near4 : 0)));
        }
    }
    Bytes z = {0x78, 1};
    for (size_t p = 0; p < raw.size(); p += 60000) {
        const size_t n = std::min(raw.size() - p, (size_t)60000);
        z.push_back(p + n == raw.size());
        for (size_t v : {n, n ^ 0xFFFF}) { z.push_back((uint8_t)v); z.push_back((uint8_t)(v >> 8)); }
        z.insert(z.end(), raw.begin() + (ptrdiff_t)p, raw.begin() + (ptrdiff_t)(p + n));
    }
    add32(z, 0);
    piece("IDAT", Bytes(z.begin(), z.begin() + (ptrdiff_t)(z.size() / 2)));
    piece("IDAT", Bytes(z.begin() + (ptrdiff_t)(z.size() / 2), z.end()));
    piece("IEND", {});
    return o;
}
// What the graphics card makes of the game's file.
static Picture shown(const Bytes& f)
{
    Picture o;
    if (f.size() < 0x103) return o;
    o.w = (int)be16(&f[0x5C]); o.h = (int)be16(&f[0x5E]);
    o.px.resize((size_t)o.w * (size_t)o.h * 4);
    for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) {
        const uint8_t* const b = &f[0x100 + (size_t)((y / 4) * ((o.w + 3) / 4) + x / 4) * 16];
        const int i = y % 4 * 4 + x % 4, c[2] = {b[8] | b[9] << 8, b[10] | b[11] << 8}, k = b[12 + i / 4] >> i % 4 * 2 & 3;
        uint64_t bits = 0;
        for (int j = 0; j < 6; j++) bits |= (uint64_t)b[2 + j] << 8 * j;
        const int s = (int)(bits >> 3 * i & 7);
        uint8_t* const q = &o.px[((size_t)y * (size_t)o.w + (size_t)x) * 4];
        for (int n = 0; n < 3; n++) {
            const auto one = [&](int v) { const int t = n == 0 ? v >> 11 & 31 : n == 1 ? v >> 5 & 63 : v & 31; return n == 1 ? t << 2 | t >> 4 : t << 3 | t >> 2; };
            const int p = one(c[0]), r = one(c[1]);
            q[n] = (uint8_t)(k == 0 ? p : k == 1 ? r : k == 2 ? (2 * p + r) / 3 : (p + 2 * r) / 3);
        }
        q[3] = (uint8_t)(s == 0 ? b[0] : s == 1 ? b[1] : b[0] > b[1] ? ((8 - s) * b[0] + (s - 1) * b[1]) / 7 : s == 6 ? 0 : s == 7 ? 255 : ((6 - s) * b[0] + (s - 1) * b[1]) / 5);
    }
    return o;
}
static double apart(const Picture& a, const Picture& b)           // on the average, of 255, as seen on black
{
    if (a.px.size() != b.px.size() || a.px.empty()) return 255;
    double n = 0;
    for (size_t i = 0; i < a.px.size(); i += 4) for (int c = 0; c < 4; c++) n += c == 3 ? abs(a.px[i + 3] - b.px[i + 3]) : fabs(a.px[i + (size_t)c] * a.px[i + 3] / 255.0 - b.px[i + (size_t)c] * b.px[i + 3] / 255.0);
    return n / (double)a.px.size();
}
static void write_png(const char* p, const Picture& s) { const Bytes b = png(s.w, s.h, 8, 6, s.px); if (FILE* f = fopen(p, "wb")) { fwrite(b.data(), 1, b.size(), f); fclose(f); } }

static void pictures(const char* theirs, const char* out)
{
    printf("pictures\n");
    Picture s, r;
    s.w = 70; s.h = 41;
    s.px.resize(70 * 41 * 4);
    for (int y = 0; y < 41; y++) for (int x = 0; x < 70; x++) { uint8_t* q = &s.px[(size_t)(y * 70 + x) * 4]; q[0] = (uint8_t)(x * 3); q[1] = (uint8_t)(y * 6); q[2] = (uint8_t)(255 - x - y); q[3] = (uint8_t)(x < 20 ? 0 : x < 40 ? x * 6 : 255); }
    const char* why = nullptr;
    ok(read_png(png(70, 41, 8, 6, s.px), &r, &why) && r.w == 70 && r.h == 41 && r.px == s.px, "a PNG with every way of writing a line");
    const auto some = [&](int parts, int depth) { Bytes b; for (size_t i = 0; i < s.px.size(); i += 4) for (int c = 0; c < parts; c++) { b.push_back(s.px[i + (size_t)(parts == 2 && c ? 3 : c)]); if (depth == 16) b.push_back(77); } return b; };
    bool all = read_png(png(70, 41, 8, 2, some(3, 8)), &r, &why) && r.px[4 * 60 + 2] == s.px[4 * 60 + 2] && r.px[3] == 255;
    all = all && read_png(png(70, 41, 16, 6, [&] { Bytes b; for (uint8_t v : s.px) { b.push_back(v); b.push_back(1); } return b; }()), &r, &why) && r.px == s.px;
    all = all && read_png(png(70, 41, 8, 0, some(1, 8)), &r, &why) && r.px[4 * 60 + 1] == s.px[4 * 60];
    all = all && read_png(png(70, 41, 8, 4, some(2, 8)), &r, &why) && r.px[4 * 30 + 3] == s.px[4 * 30 + 3] && r.px[4 * 30 + 2] == s.px[4 * 30];
    all = all && read_png(png(3, 1, 2, 3, {0x1B}, {1, 2, 3, 4, 5, 6, 7, 8, 9}, {9}), &r, &why) && r.px == Bytes({1, 2, 3, 9, 4, 5, 6, 255, 7, 8, 9, 255});
    all = all && read_png(png(9, 1, 1, 0, {0xA5, 0x80}), &r, &why) && r.px[0] == 255 && r.px[4] == 0 && r.px[32] == 255;
    ok(all, "colour, grey, with and without a clear part, a list of colours, 1, 2, 8 and 16 bits");
    const Bytes good = png(70, 41, 8, 6, s.px);
    int bad = 0;
    for (size_t n = 0; n + 12 < good.size(); n += 7) if (read_png(Bytes(good.begin(), good.begin() + (ptrdiff_t)n), &r, &why)) bad++;
    for (unsigned i = 0; i < 4000; i++) { Bytes b = good; for (unsigned k = 0; k < 3; k++) { const uint32_t h = hash_of(std::to_string(i) + "." + std::to_string(k)); b[h % 200] = (uint8_t)(h >> 20); } read_png(b, &r, &why); }
    Bytes lace = good;
    lace[28] = 1;
    ok(!bad && !read_png(lace, &r, &why) && !read_png({}, &r, &why) && !read_png(bytes("GIF89a"), &r, &why), "cut off, changed, interlaced, none: refused, no crash");
    const Picture f = fitted(s, 192, 108);
    ok(f.px[3] == 0 && f.px[4 * (54 * 192 + 150) + 3] == 255 && abs(f.px[4 * (54 * 192 + 150) + 0] - 3 * (150 - 96 + 92) * 41 / 108) < 9, "made to fit, in the middle, its shape kept");
    const Bytes g = game_picture(f, true);
    ok(g.size() == 20995 && be32(&g[4]) == 20995 && be32(&g[0x88]) == 0x5100, "the size of the game's own");
    printf("  %.2f of 255 apart from the picture\n", apart(shown(g), f));
    ok(apart(shown(g), f) < 3, "the picture is still to be seen in it");
    Picture clear;
    clear.w = 100; clear.h = 56;
    clear.px.assign(100 * 56 * 4, 0);
    ok(apart(shown(game_picture(clear, false)), clear) == 0, "nothing stays nothing");
    const Picture b = plain_badge("Hand Made Cars of Berlin");
    ok(b.px[3] == 0 && b.px[4 * (108 * 384 + 60) + 3] == 255, "a plain badge");
    if (theirs) {
        Bytes t;
        if (file(theirs, &t)) {
            const Picture p = shown(t);
            const Bytes again = game_picture(p, std::string(theirs).find("logo") == std::string::npos);
            ok(again.size() == t.size() && !memcmp(&again[0], &t[0], 0x100), "one of the game's own: the same head");
            printf("  %.2f of 255 apart when packed again\n", apart(shown(again), p));
        } else ok(false, "the game's own can be read");
    }
    if (out) {
        const std::string o = out;
        write_png((o + "/badge.png").c_str(), shown(game_picture(b, false)));
        write_png((o + "/badge_s.png").c_str(), shown(game_picture(fitted(b, 100, 56), false)));
        write_png((o + "/fit.png").c_str(), shown(g));
    }
}

int main(int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);                          // a crash leaves what was said before it
    if (argc > 2) { pictures(argv[1], argv[2]); return s_bad != 0; }       // <a picture of the game> <folder>: writes a few to look at
    pictures(nullptr, nullptr);
    printf("a made-up database\n");
    const auto v = small();
    checks(v, kDir, "alto", "brio_rs", "alfa", false);
    program();

    printf("figures\n");
    double n = 0;
    ok(figure("weight", "980", 1, &n) && near_(n, 980) && figure("weight", "x1.25", 100, &n) && near_(n, 125) && figure("weight", "-50", 100, &n) && near_(n, 50) &&
       figure("power", "100 kW", 1, &n) && near_(n, 135.962) && figure("power", "120%", 100, &n) && near_(n, 120) && figure("power", "+10%", 100, &n) && near_(n, 110), "numbers, factors, more and less, units");
    ok(figure("wheelbase", "2.45", 1, &n) && near_(n, 2450) && figure("wheelbase", "2450", 1, &n) && near_(n, 2450) && figure("width", "180 cm", 1, &n) && near_(n, 1800) && figure("length", "4.1 m", 1, &n) &&
       near_(n, 4100) && figure("height", "50in", 1, &n) && near_(n, 1270) && figure("width", "+5", 1700, &n) && near_(n, 1705) && figure("width", "x1.1", 1000, &n) && near_(n, 1100) && !figure("width", "2 kg", 1, &n) &&
       !figure("weight", "2 m", 1, &n), "lengths in mm, cm, m and inches");
    ok(!figure("weight", "heavy", 1, &n) && !figure("weight", "", 1, &n) && !figure("weight", "10 stone", 1, &n), "what is no figure");
    Bytes e(116);
    e[84] = 90; e[112] = 90;
    ok(!put_curve("1000:100, 4000:200, 7000:150 Nm", e) && e[87] == 3 && e[85] == 70 && e[84] == 70 && e[112] == 70 && be16(&e[36]) == 2039 && be16(&e[28]) == 150, "a torque curve in Nm");
    ok(put_curve("4000:1, 1000:2", e) && put_curve("soon", e) && put_curve("1000:1", e), "curves that are none");

    printf("car.txt\n");
    const Spec s = read_spec("\xEF\xBB\xBF# a car\r\nDonor = alto\r\nname=Übung = 1\r\nweight = 1\r\nprice =\r\nnonsense\r\n", "Größe 1");
    ok(s.donor == "alto" && s.name == "Übung = 1" && s.brief == s.name && s.figures.size() == 1 && s.unknown.size() == 1 && s.id == plain_id("Größe 1") && !s.id.empty(), "id from the folder: " + s.id);
    ok(plain_id("My Car!") == "my_car" && plain_id("red_01") == "red01" && plain_id("CON") == "con_car" && plain_id("com1") == "com1_car" && plain_id("con_car") == "con_car" && plain_id("comet") == "comet" && plain_id("車").size() == 9 && plain_id(std::string(80, 'a')).size() == 24 && plain_id(plain_id("Größe 1")) == plain_id("Größe 1"), "ids are plain");

    printf("numbers\n");
    {
        std::vector<Car> many;
        for (int i = 0; i < 230; i++) { Car c; c.spec.id = "car" + std::to_string(i); c.spec.donor = "alto"; many.push_back(c); }
        Register r;
        give_numbers(many, r, [](uint32_t) { return false; });
        std::set<uint32_t> u;
        int none = 0;
        for (const Car& c : many) { if (!c.code) none++; else u.insert(c.code); }
        ok(u.size() == 222 && none == 8 && !u.count(0x7D0) && *u.begin() >= kFirst && *u.rbegin() < kPast, "222 cars get a number each, the rest none");
        std::vector<Car> back(many.rbegin(), many.rend());
        for (Car& c : back) c.code = 0;
        Register r2 = read_register(write_register(r));
        give_numbers(back, r2, [](uint32_t) { return false; });
        bool same = true;
        for (const Car& c : back) for (const Car& d : many) if (c.spec.id == d.spec.id && d.code && c.code != d.code) same = false;
        ok(same, "they keep their numbers, in any order");
    }

    printf("paths\n");
    {
        std::vector<Car> c(3);
        c[0].label = "own_red"; c[0].model = "09901900"; c[0].spec.donor = "alto"; c[0].donor_model = "00010010";
        c[1].label = "own_red_two"; c[1].model = "09901901"; c[1].spec.donor = "Brio_RS"; c[1].donor_model = "00020025";
        const auto to = [&](const char* p) { return donors_path(p, c); };
        ok(to("car/hq/09901900") == "car/hq/00010010" && to("wheel/hq/09901901.02") == "wheel/hq/00020025.02" && to("car/thumbnail_m/own_red_07") == "car/thumbnail_m/alto_07" &&
           to("car/thumbnail_M/own_red_two") == "car/thumbnail_M/Brio_RS" && to("car/thumbnail_M/own_red_two_11") == "car/thumbnail_M/Brio_RS_11", "the donor's files");
        ok(owns_path("car/race/00020025", c[1]) == "car/race/09901901" && owns_path("wheel/hq/00020025.02", c[1]) == "wheel/hq/09901901.02" && owns_path("car/thumbnail_m/brio_rs_01", c[1]) == "car/thumbnail_m/own_red_two_01" &&
           owns_path("car/hq/09901901", c[1]) == "car/hq/09901901" && owns_path("carsound/engine/05001.esgx", c[1]) == "carsound/engine/05001.esgx", "files made for the donor are the own car's");
        ok(to("car/hq/00010010").empty() && to("piece/tunner_logo_s/own_hand_made.img").empty() && to("car/hq/099019001").empty() && to("").empty(), "every other path stays");
    }

    printf("texts\n");
    {
        Bytes t = bytes("RT04");
        const auto u = [&](uint32_t x) { for (int i = 0; i < 4; i++) t.push_back((uint8_t)(x >> 8 * i)); };
        u(0); u(0); u(2);
        u(0x60); u(2); u(0x30); u(0x5E5E5E5E);
        u(0x66); u(0); u(0x30); u(0x5E5E5E5E);
        u(0); u(0x6C); u(0x70); u(1); u(0x6E); u(0x72);
        while (t.size() < 0x60) t.push_back(0);
        for (const char* s : {"Names", "Other", "a", "c", "A", "C"}) { while (*s) t.push_back((uint8_t)*s++); t.push_back(0); }
        const Bytes o = more_texts(t.data(), t.size(), {{"Names", {{"b", "Bee"}, {"c", "Sea"}}}});
        std::string all;
        if (o.size() > 32) for (uint32_t i = 0; i < le32(&o[20]); i++) { const uint8_t* e2 = &o[le32(&o[24]) + 12 * i]; all += std::string((const char*)&o[le32(e2 + 4)]) + "=" + (const char*)&o[le32(e2 + 8)] + " "; }
        ok(all == "a=A b=Bee c=Sea ", "a line more and one instead of another: " + all);
        ok(more_texts(t.data(), t.size(), {{"None", {{"b", "x"}}}}).empty() && more_texts(t.data(), 20, {{"Names", {{"b", "x"}}}}).empty(), "no such page, a broken file: nothing");
    }

    printf("what isn't as expected\n");
    for (const auto& f : v) {
        auto w = v;
        w[f.first].resize(f.second.size() / 2);
        std::vector<Car> c = cars_of({{"a", "donor = alto\nmaker = New\n"}});
        Register r;
        give_numbers(c, r, [](uint32_t) { return false; });
        const Built b = build(c, kDir, from(w), table_program(v, kDir, true));
        w.erase(f.first);
        std::vector<Car> c2 = cars_of({{"a", "donor = alto\nmaker = New\n"}});
        give_numbers(c2, r, [](uint32_t) { return false; });
        const Built b2 = build(c2, kDir, from(w), table_program(v, kDir, true));
        const bool half_ok = f.first.find("list.xml") == std::string::npos || !b.files.empty();
        if (b2.why.empty() || (b.why.empty() && half_ok && f.first.find(".xml") == std::string::npos)) ok(false, f.first + " broken or gone: no cars (" + b.why + "/" + b2.why + ")");
    }
    ok(true, "half a file or none of each: no own cars, nothing served");

    if (argc > 1) {
        printf("your own game: %s\n", argv[1]);
        std::map<std::string, Bytes> g;
        size_t trip = 0, all = 0;
        for (const auto& e2 : std::filesystem::recursive_directory_iterator(argv[1])) {
            if (!e2.is_regular_file()) continue;
            const std::string rel = low(std::filesystem::relative(e2.path(), argv[1]).generic_string());
            Bytes b;
            file(e2.path(), &b);
            g[rel.find('/') == std::string::npos ? "specdb/g/" + rel : rel] = b;
            const std::string x = rel.size() > 4 ? rel.substr(rel.size() - 4) : "";
            if (x == ".idi") { Labels l; all++; if (l.read(b) && no_tail(l.write()) == no_tail(b)) trip++; else printf("  other after reading and writing: %s\n", rel.c_str()); }
            if (x == ".sdb") { Strings l; all++; if (l.read(b) && no_tail(l.write()) == no_tail(b)) trip++; else printf("  other after reading and writing: %s\n", rel.c_str()); }
        }
        ok(trip == all && all > 40, std::to_string(trip) + " of " + std::to_string(all) + " label and name files come out as they went in");
        Parts p;
        Bytes i, d;
        ok(p.read(g["specdb/g/partsinfo.tbi"], g["specdb/g/partsinfo.tbd"]) && (p.write(&i, &d), i == g["specdb/g/partsinfo.tbi"] && d == g["specdb/g/partsinfo.tbd"]), "the list of parts comes out as it went in");
        checks(g, "specdb/g/", "_500_f_68", "ka_01", "fiat", true);
    }
    printf(s_bad ? "%d WRONG\n" : "all right\n", s_bad);
    return s_bad != 0;
}
