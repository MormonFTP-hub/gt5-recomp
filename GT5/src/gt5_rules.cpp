// gt5_rules.cpp - [rules] race rules from mods: mods/<name>/rules.txt says what happens in a race and when (gt5_rules.h has the language,
// docs/RACE-RULES.md is for whoever writes one). A mod with such a file is switched as every other (GT5_MOD_<NAME>, else its "default").
//
// They run in races, time trials and drift trials the player drives alone at this PC: not in LAN play, parties, replays, career races and
// licence tests of the port. What changes the car (power, weight) works in races only, and a lap with it counts as one with a changed car. That
// and what turns the picture goes through gt5_chat.cpp, which has the hooks for it.
//
//   mods/<name>/rules.txt    read again as soon as it is saved, in the middle of a race too: the rules then begin anew
//   mods/<name>/texts.txt    its words in other languages, a line each: English | Chinese | Spanish | Portuguese | French | Italian | German | Russian
//   rules/<name>.txt         what a "keep" has kept
//
// Log: [rules] <name>: 5 rules | line 7: "sped" isn't known (speed?) | a race with <name>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "gt5_career.h"
#include "gt5_modjson.h"
#include "gt5_newrace.h"
#include "gt5_racerules.h"
#include "gt5_rewind.h"
#include "gt5_rules.h"

extern "C" {
size_t gt5_setting_str(const char* key, char* out, size_t n);
void gt5_menu_notice(int slot, const char* en, const char* zh, unsigned ms);
void gt5_telemetry_refresh_wants(void);
void ps3_host_language(char* out, size_t n);
int rsx_replay_on(void);
int gt5_career_race(void);
int gt5_event_mode(void);      // gt5_hardmode.cpp
}

namespace {

namespace fs = std::filesystem;
constexpr int kMods = 8;
constexpr double kStopped = 0.3;                          // seconds without an update of the car: a pause, a menu

struct Mod {
    std::string name, title;
    fs::path dir;
    long long time = 0;
    rules::Program p;
    double kept[rules::kVars] = {};
    std::vector<std::pair<std::string, double>> file;     // rules/<name>.txt as it is
};

// All that a race has made of it: it goes back with the race when that is wound back, and into the file of a saved one.
struct Then {
    double time, metres;
    float hit;                                            // seconds "touched" still stands
    uint32_t begun, over;
    rules::State s[kMods];
};

std::atomic<bool> s_on{false}, s_cars{false}, s_tyres{false};
std::mutex s_m;                                           // everything below
std::vector<Mod> s_mod;                                   // made once, at the start; never longer or shorter after it
Then s_now;
rules::Values s_v;
Gt5NewRace s_race;
career::Watch s_watch;
double s_last = -1.0;
bool s_put;                                               // the car or the picture has something of ours

double now_s() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

long long time_of(const fs::path& p)
{
    std::error_code e;
    const auto t = fs::last_write_time(p, e);
    return e ? 0 : (long long)t.time_since_epoch().count();
}

int language()                                            // its place in a line of texts.txt
{
    char b[16] = "";
    for (const char* k : {"GT5_MENU_LANG", "GT5_LAUNCHER_LANG", "PS3_LANG"}) if (!b[0]) gt5_setting_str(k, b, sizeof b);
    if (!b[0]) ps3_host_language(b, sizeof b);
    static const char* const k[] = {"en", "zh", "es", "pt", "fr", "it", "de", "ru"};
    for (int i = 0; i < 8; i++) if (!strncmp(b, k[i], 2)) return i;
    return 0;
}

std::string trimmed(const std::string& s)
{
    const size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

std::vector<std::pair<std::string, std::string>> texts_of(const fs::path& p, int lang)
{
    std::vector<std::pair<std::string, std::string>> out;
    std::string t;
    if (lang < 1 || !gt5mod::read_file(p, &t) || t.size() > rules::kMostText) return out;
    if (t.compare(0, 3, "\xEF\xBB\xBF") == 0) t.erase(0, 3);
    for (size_t b = 0; b < t.size();) {
        size_t e = t.find('\n', b);
        if (e == std::string::npos) e = t.size();
        const std::string l = t.substr(b, e - b);
        b = e + 1;
        std::string en, own;
        size_t at = 0;
        for (int i = 0; i <= lang; i++) {
            const size_t c = l.find('|', at);
            const std::string w = trimmed(l.substr(at, c == std::string::npos ? std::string::npos : c - at));
            if (i == 0) en = w;
            if (i == lang) own = w;
            if (c == std::string::npos) break;
            at = c + 1;
        }
        if (!en.empty() && !own.empty()) out.emplace_back(en, own);
    }
    return out;
}

fs::path kept_path(const Mod& m) { return fs::path("rules") / (m.dir.filename().native() + fs::path(".txt").native()); }

void kept_read(Mod& m)
{
    m.file.clear();
    std::string t;
    if (gt5mod::read_file(kept_path(m), &t) && t.size() <= 16384) {
        for (size_t b = 0; b < t.size();) {
            size_t e = t.find('\n', b);
            if (e == std::string::npos) e = t.size();
            const std::string l = t.substr(b, e - b);
            b = e + 1;
            const size_t q = l.find('=');
            if (q != std::string::npos && !trimmed(l.substr(0, q)).empty()) m.file.emplace_back(trimmed(l.substr(0, q)), rules::sound_number(atof(l.c_str() + q + 1)));
        }
    }
}

// The numbers a race begins with: from the file, else what the mod says.
void kept_take(Mod& m)
{
    rules::State s;
    rules::Race(m.p, s, s_v).begin(nullptr, 1);
    for (size_t i = 0; i < m.p.var.size(); i++) {
        m.kept[i] = s.var[i];
        for (const auto& k : m.file) if (m.p.keeps[i] && k.first == m.p.var[i]) m.kept[i] = k.second;
    }
}

// What this race has changed of it, into the file, by a thread of its own. (Not from a race that was wound back: it sets no records.)
void kept_write()
{
    if (gt5_rewound_now()) return;
    for (size_t n = 0; n < s_mod.size(); n++) {
        Mod& m = s_mod[n];
        const rules::State& s = s_now.s[n];
        if (!m.p.good() || s.of != m.p.mark) continue;
        bool other = false;
        for (size_t i = 0; i < m.p.var.size(); i++) if (m.p.keeps[i] && m.kept[i] != s.var[i]) { m.kept[i] = s.var[i]; other = true; }
        if (!other) continue;
        for (size_t i = 0; i < m.p.var.size(); i++) {
            if (!m.p.keeps[i]) continue;
            bool there = false;
            for (auto& k : m.file) if (k.first == m.p.var[i]) { k.second = m.kept[i]; there = true; }
            if (!there) m.file.emplace_back(m.p.var[i], m.kept[i]);
        }
        std::string t;
        char b[64];
        for (const auto& k : m.file) { snprintf(b, sizeof b, "%.10g", k.second); t += k.first + " = " + b + "\r\n"; }
        std::thread([path = kept_path(m), t] {
            static std::mutex one;
            std::lock_guard<std::mutex> lk(one);
            std::error_code e;
            fs::create_directories("rules", e);
            fs::path neu = path;
            neu += ".new";
#ifdef _WIN32
            FILE* f = _wfopen(neu.c_str(), L"wb");
#else
            FILE* f = fopen(neu.c_str(), "wb");
#endif
            const bool good = f && fwrite(t.data(), 1, t.size(), f) == t.size();
            if (f && fclose(f) == 0 && good) fs::rename(neu, path, e);
            else e = std::make_error_code(std::errc::io_error);
            if (e) { static bool said; if (!said) fprintf(stderr, "[rules] what a mod keeps can't be written\n"); said = true; }
        }).detach();
    }
}

rules::Program read(const Mod& m)
{
    std::string t;
    if (!gt5mod::read_file(m.dir / "rules.txt", &t)) { rules::Program p; p.error = "it can't be read"; return p; }
    const auto texts = texts_of(m.dir / "texts.txt", language());
    rules::Program p = rules::read(t, [&](const std::string& w) { for (const auto& k : texts) if (k.first == w) return k.second; return w; });
    if (p.good()) fprintf(stderr, "[rules] %s: %d rules\n", m.name.c_str(), (int)p.block.size());
    else fprintf(stderr, "[rules] %s: %s\n", m.name.c_str(), p.error.c_str());
    return p;
}

void wants()
{
    uint32_t reads = 0;
    for (const Mod& m : s_mod) if (m.p.good()) reads |= m.p.reads;
    s_cars.store((reads & (1u << rules::AHEAD | 1u << rules::BEHIND | 1u << rules::NEAREST | 1u << rules::SLIDE)) != 0);
    s_tyres.store((reads & 1u << rules::TYRES) != 0);
}

// Letters of two or more bytes stay whole.
void cut(std::string* s, size_t most)
{
    if (s->size() <= most) return;
    while (most && ((unsigned char)(*s)[most] & 0xC0) == 0x80) most--;
    s->resize(most);
}

void off(const Gt5ChatRace* r)
{
    if (s_put) gt5_effects_rules(r, 1.0f, 0.0f, 0.0f, 0, 0);
    s_put = false;
}

void part_save(void* to) { std::lock_guard<std::mutex> lk(s_m); memcpy(to, &s_now, sizeof s_now); }
void part_load(const void* from)
{
    std::lock_guard<std::mutex> lk(s_m);
    Then t;
    memcpy(&t, from, sizeof t);
    s_now.time = t.time; s_now.metres = t.metres; s_now.hit = t.hit; s_now.begun = t.begun; s_now.over = t.over;
    for (size_t i = 0; i < s_mod.size(); i++) if (s_mod[i].p.good() && t.s[i].of == s_mod[i].p.mark) s_now.s[i] = t.s[i];    // a file changed since begins anew
}

}  // namespace

extern "C" void gt5_rules_start(void)
{
    const char* e = getenv("GT5_LAN");
    if (e && atoi(e) != 0) return;
    std::lock_guard<std::mutex> lk(s_m);
    for (const fs::path& dir : gt5mod::mod_folders()) {
        std::error_code err;
        gt5mod::JVal doc;
        std::string env;
        if (!fs::is_regular_file(dir / "rules.txt", err)) continue;
        Mod m;
        m.dir = dir;
        m.name = gt5mod::name_of(dir);
        gt5mod::read_json(dir / "mod.json", &doc);        // (none: off, unless GT5_MOD_<NAME> says otherwise)
        if (!gt5mod::mod_on(m.name, doc, &env)) continue;
        if (s_mod.size() >= kMods) { fprintf(stderr, "[rules] %s: left out, %d mods with rules are on already\n", m.name.c_str(), kMods); continue; }
        const gt5mod::JVal* t = doc.get("title");
        m.title = t && t->kind == gt5mod::JVal::Str && !t->s.empty() ? t->s : m.name;
        m.time = time_of(dir / "rules.txt");
        m.p = read(m);
        kept_read(m);
        if (m.p.good()) kept_take(m);
        s_mod.push_back(std::move(m));
    }
    if (s_mod.empty()) return;
    wants();
    s_on.store(true);
    if (gt5_rewind_part("rules", sizeof(Then), part_save, part_load)) gt5_rewind_part_moves("rules", [](void*, uint32_t (*)(uint32_t)) {});     // only numbers
}

extern "C" int gt5_rules_wanted(void) { return s_on.load(std::memory_order_relaxed) ? 1 : 0; }
extern "C" int gt5_rules_reads_cars(void) { return s_cars.load(std::memory_order_relaxed) ? 1 : 0; }
extern "C" int gt5_rules_reads_tyres(void) { return s_tyres.load(std::memory_order_relaxed) ? 1 : 0; }

extern "C" void gt5_rules_update(const Gt5CarState* st, const Gt5ChatRace* r, const Gt5RulesLook* l)
{
    if (!s_on.load(std::memory_order_relaxed)) return;
    const double now = now_s();
    std::lock_guard<std::mutex> lk(s_m);
    if (gt5_rewind_going()) {
        off(r);
        s_last = now;
        s_race.moved(st->lap, st->lap_time_ms);
        s_watch.pause();
        return;
    }
    const int mode = r->type == 0 ? gt5_event_mode() : 0;          // the game's licence tests and special events are races to it as well (0 a single one, 4 the career's)
    if (r->online || r->type < 0 || r->type > 2 || (mode > 0 && mode != 4) || rsx_replay_on() == 1 || gt5_career_race() || !(st->valid & GT5T_LAP)) {
        off(r);
        s_now.begun = 0;
        s_last = -1.0;
        s_race = Gt5NewRace();
        return;
    }
    const bool end = st->finished != 0;
    if (s_race.look(now, st->lap, st->lap_time_ms, end)) { if (s_now.begun && !s_now.over) kept_write(); s_now.begun = 0; off(r); }
    if (!s_now.begun) {
        if (end || !l->hands) return;
        s_now.time = s_now.metres = 0.0;
        s_now.hit = 0.0f;
        s_now.begun = 1;
        s_now.over = 0;
        s_watch = career::Watch();
        s_last = now;
        std::string bad;
        for (size_t i = 0; i < s_mod.size(); i++) {
            const Mod& m = s_mod[i];
            if (!m.p.good()) { if (bad.empty()) bad = m.title + ", " + m.p.error; continue; }
            rules::Race(m.p, s_now.s[i], s_v).begin(m.kept, (uint32_t)(now * 1e6));
            fprintf(stderr, "[rules] a race with %s\n", m.name.c_str());
        }
        if (!bad.empty()) { cut(&bad, 180); gt5_menu_notice(2 /* GT5_NOTICE_HUD */, bad.c_str(), bad.c_str(), 10000); }
    }
    if (s_now.over) return;
    const double dt = s_last >= 0.0 && now - s_last < kStopped ? now - s_last : 0.0;
    s_last = now;
    s_now.time += dt;
    s_now.metres += dt * st->speed_ms;
    s_now.hit = s_now.hit > dt ? s_now.hit - (float)dt : 0.0f;
    bool beside = false;
    if (l->wheels) {
        career::Goal g;
        g.clean = true;
        if (s_watch.look(g, now, l->grip, l->load, (st->valid & GT5T_VELOCITY) ? st->vel : nullptr)[0] == 'h') s_now.hit = 0.5f;
        beside = s_watch.out > 0.2;
    }
    double* const v = s_v.v;
    v[rules::SPEED] = st->speed_ms * 3.6; v[rules::RPM] = st->rpm; v[rules::GEAR] = st->gear;
    v[rules::THROTTLE] = st->throttle * 100.0; v[rules::BRAKE] = st->brake * 100.0; v[rules::HANDBRAKE] = st->handbrake * 100.0; v[rules::STEER] = st->steer * 100.0;
    v[rules::BOOST] = st->boost; v[rules::FUEL] = st->fuel; v[rules::SIDE_G] = st->lat_g; v[rules::FRONT_G] = st->lon_g;
    v[rules::SLIDE] = l->near_ok && st->speed_ms > 5.5f ? fabsf(l->slide) : 0.0;
    v[rules::LAP] = st->lap; v[rules::LAPS] = st->laps_total; v[rules::PLACE] = st->position; v[rules::CARS] = st->cars;
    v[rules::LAP_TIME] = st->lap_time_ms / 1000.0; v[rules::LAST_LAP] = st->last_lap_ms / 1000.0; v[rules::BEST_LAP] = st->best_lap_ms / 1000.0;
    v[rules::RACE_TIME] = s_now.time; v[rules::DELTA] = (st->valid & GT5T_DELTA) ? st->delta_s : 0.0;
    v[rules::LAP_METRES] = (st->valid & GT5T_DISTANCE) ? st->lap_distance_m : 0.0; v[rules::METRES] = s_now.metres;
    v[rules::AHEAD] = l->near_ok ? l->ahead : 9999.0; v[rules::BEHIND] = l->near_ok ? l->behind : 9999.0; v[rules::NEAREST] = l->near_ok ? l->nearest : 9999.0;
    float tyre = 1.0f;
    if (st->valid & GT5T_TYRES) for (const float t : st->tyre_left) tyre = t < tyre ? t : tyre;
    v[rules::TYRES] = tyre * 100.0;
    v[rules::OFF_ROAD] = beside; v[rules::TOUCHED] = s_now.hit > 0.0f; v[rules::FINISHED] = end; v[rules::DT] = dt;

    std::vector<rules::Said> said;
    rules::Effect e;
    for (size_t i = 0; i < s_mod.size(); i++) {
        const Mod& m = s_mod[i];
        if (!m.p.good()) continue;
        rules::State& s = s_now.s[i];
        rules::Race race(m.p, s, s_v);
        if (s.of != m.p.mark) race.begin(m.kept, (uint32_t)(now * 1e6));                  // the file was saved in the middle of the race
        race.drive(&said);
        race.effect(&e);
    }
    if (!said.empty()) {
        std::string t = said.back().text;
        cut(&t, 180);
        static std::string was;
        static double when = -10.0;
        if (t != was && now - when > 1.0) { fprintf(stderr, "[rules] %.1f s: %s\n", s_now.time, t.c_str()); was = t; when = now; }
        t.insert(0, 1, '\1');                                                            // a card of its own (ui_build_notices)
        gt5_menu_notice(3 /* GT5_NOTICE_SPOKEN */, t.c_str(), t.c_str(), (unsigned)(said.back().seconds * 1000.0));
    }
    if (end) { s_now.over = 1; off(r); kept_write(); return; }
    const bool any = e.power != 1.0 || e.kilos != 0.0 || e.turn != 0.0 || e.mirror || e.nohud;
    if (any) gt5_effects_rules(r, (float)e.power, (float)(e.kilos < -300.0 ? -300.0 : e.kilos > 2000.0 ? 2000.0 : e.kilos), (float)e.turn, e.mirror, e.nohud);
    else off(r);
    s_put = any;
}

extern "C" void gt5_rules_frame(void)
{
    if (!s_on.load(std::memory_order_relaxed)) return;
    static double looked;
    const double now = now_s();
    std::unique_lock<std::mutex> lk(s_m);
    if (s_put && now - s_last > kStopped) off(nullptr);                                  // the next update has it back
    if (s_now.begun && !s_now.over && s_last > 0.0 && now - s_last > 2.0) kept_write();  // it may be left from here
    if (now - looked < 1.0) return;
    looked = now;
    bool other = false;
    for (size_t i = 0; i < s_mod.size(); i++) {
        const fs::path f = s_mod[i].dir / "rules.txt";
        lk.unlock();                                                                     // (s_mod keeps its length, and only this thread changes its mods)
        const long long t = time_of(f);
        if (t && t != s_mod[i].time) {
            rules::Program p = read(s_mod[i]);
            lk.lock();
            Mod& m = s_mod[i];
            m.time = t;
            m.p = std::move(p);
            if (m.p.good()) kept_take(m);
            else {
                std::string bad = m.title + ", " + m.p.error;
                cut(&bad, 180);
                gt5_menu_notice(2 /* GT5_NOTICE_HUD */, bad.c_str(), bad.c_str(), 10000);
            }
            wants();
            other = true;
            continue;
        }
        lk.lock();
    }
    lk.unlock();
    if (other) gt5_telemetry_refresh_wants();
}

extern "C" int gt5_rules_read(Gt5RulesShow* out)
{
    out->rows = 0;
    if (!s_on.load(std::memory_order_relaxed)) return 0;
    std::lock_guard<std::mutex> lk(s_m);
    if (!s_now.begun || s_now.over || now_s() - s_last > kStopped) return 0;
    for (size_t i = 0; i < s_mod.size(); i++) {
        const Mod& m = s_mod[i];
        if (!m.p.good() || s_now.s[i].of != m.p.mark) continue;
        rules::State s = s_now.s[i];                                                      // (a random number for the eye isn't one of the race's)
        const rules::Race race(m.p, s, s_v);
        for (size_t k = 0; k < m.p.show.size() && out->rows < GT5_RULES_ROWS; k++) {
            std::string name, num;
            if (!race.show(k, &name, &num)) continue;
            cut(&name, sizeof out->name[0] - 1);
            cut(&num, sizeof out->num[0] - 1);
            snprintf(out->name[out->rows], sizeof out->name[0], "%s", name.c_str());
            snprintf(out->num[out->rows], sizeof out->num[0], "%s", num.c_str());
            out->rows++;
        }
    }
    return out->rows > 0;
}
