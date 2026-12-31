// gt5_league.h - a ranked race as this PC sees it: who finished where, who touched whom and how hard, how far each car drove in
// company, and the seconds around a hard contact. No game in here (linux/test_league.cpp); the game's side is gt5_league.cpp.
//
// The launcher writes league/race.txt before the race (League.cs) and sends the report this makes, signed. The service
// (league/src/rules.js) takes what most of the PCs of the room say. Nothing in a report names a person: cars are seats, 1 to 16.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>

namespace league {

const int kSeats = 16, kCars = 32;
const float kLong = 4.9f, kWide = 2.1f;        // a car from above, m
const float kNear = 60.0f;                     // racing in company
const float kHard = 4.0f;                      // a contact worth a clip, m/s (rules.js: from here it costs three points)
const size_t kRoomFile = 8192;                 // the room's settings always have this many bytes (gt5_modfiles.cpp wants a file's size once)

// ---- league/race.txt -------------------------------------------------------------------------------------------------------------

struct Race {
    std::string id, k, track;                  // the race, the room ("A"...), the course's label ("r_" in front: the other way round)
    int seat = 0, laps = 0, pp = 0, tyre = -1, damage = 0;
    bool rolling = false, host = false;
    std::vector<int> seats;                    // everybody's in this room
    long long at = 0, clock = 0, until = 0;    // ms since 1970: the start, what to add to this PC's clock, when all this is over
    bool ok = false;
};

inline bool good_word(const std::string& s, size_t max)
{
    if (s.empty() || s.size() > max) return false;
    for (char c : s) if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
    return true;
}

inline Race read_race(const std::string& text)
{
    Race r;
    std::unordered_map<std::string, std::string> v;
    for (size_t at = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(at, end - at);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        const size_t eq = line.find('=');
        if (eq != std::string::npos) v[line.substr(0, eq)] = line.substr(eq + 1);
        at = end + 1;
    }
    const auto num = [&](const char* key, long long lo, long long hi, long long none) {
        const auto it = v.find(key);
        if (it == v.end() || it->second.empty()) return none;
        char* e = nullptr;
        const long long n = strtoll(it->second.c_str(), &e, 10);
        return *e || n < lo || n > hi ? none : n;
    };
    r.id = v["race"]; r.k = v["k"]; r.track = v["track"];
    r.seat = (int)num("seat", 1, kSeats, 0);
    r.laps = (int)num("laps", 1, 200, 0);
    r.pp = (int)num("pp", 0, 2000, 0);
    r.tyre = (int)num("tyre", 0, 20, -1);
    r.damage = (int)num("damage", 0, 2, 0);
    r.rolling = v["start"] == "rolling";
    r.host = v["host"] == "1";
    r.at = num("at", 0, 1ll << 50, 0);
    r.clock = num("clock", -(1ll << 50), 1ll << 50, 0);
    r.until = num("until", 0, 1ll << 50, 0);
    for (const char* p = v["seats"].c_str(); *p;) {
        char* e = nullptr;
        const long n = strtol(p, &e, 10);
        if (e == p) break;
        if (n >= 1 && n <= kSeats && std::find(r.seats.begin(), r.seats.end(), (int)n) == r.seats.end()) r.seats.push_back((int)n);
        p = *e == ',' ? e + 1 : e;
    }
    r.ok = good_word(r.id, 24) && good_word(r.k, 2) && good_word(r.track, 60) && r.seat && r.laps && r.at && r.until;
    return r;
}

// ---- the room's settings, for the file the game's "create a room" page looks for (gt5_modfiles.cpp) ------------------------------
// Written like the game's own event files (scripts/race_maker.py), with the numbers its own maker of an online race has.
inline std::string room_xml(const Race& r)
{
    std::string x = "<?xml version=\"1.0\" encoding=\"utf-8\" standalone=\"yes\"?>\r\n<xml>\r\n<GameParameter version=\"106\">\r\n<events>\r\n<event>\r\n";
    const auto v = [&](const char* tag, const std::string& val) { x += "<"; x += tag; x += " value=\"" + val + "\" />\r\n"; };
    const auto n = [&](const char* tag, long long val) { v(tag, std::to_string(val)); };
    n("event_id", 0); v("event_type", "RACE"); v("game_mode", "ONLINE_ROOM");
    x += "<play_style>\r\n"; v("play_type", "RACE"); v("bspec_type", "ONLY_A"); x += "</play_style>\r\n";
    x += "<race>\r\n";
    v("race_type", "COMPETITION"); v("complete_type", "BYLAPS"); v("finish_type", "FASTEST"); v("grid_sort_type", "FASTEST_UP");
    v("start_type", r.rolling ? "ROLLING_DL" : "GRID");
    n("race_limit_laps", r.laps); n("race_limit_minute", 0); n("time_to_start", 7000); n("time_to_finish", 60000); n("immediate_finish", 0);
    n("online_on", 1); n("racers_max", 16); n("entry_max", 16); n("enable_pit", 1); n("penalty_level", 0); n("disable_collision", 0);
    n("consume_fuel", 0); n("consume_tire", 0); n("accumulation", 0); n("enable_damage", r.damage ? 1 : 0);
    v("behavior_damage_type", r.damage > 1 ? "MIDDLE" : "WEAK");
    x += "<boost_params>\r\n"; for (int i = 0; i < 14; i++) n("param", 0); x += "</boost_params>\r\n"; n("boost_type", 0);
    x += "<datetime datetime=\"2010/4/2 12:00\" />\r\n"; n("time_progress_speed", 1);
    n("weather_random", 0); n("weather_no_precipitation", 1); n("weather_no_schedule", 1); n("endless", 0); v("ghost_type", "NONE"); v("lighting_mode", "AUTO");
    x += "</race>\r\n<track>\r\n<course_code label=\"" + r.track + "\" />\r\n"; n("course_layout_no", 0); n("use_generator", 0); x += "</track>\r\n<regulation>\r\n";
    n("limit_pp", r.pp > 0 ? r.pp : -1); n("limit_tire_f", r.tyre); n("limit_tire_r", r.tyre);
    for (const char* t : {"need_pp", "need_tire_f", "need_tire_r", "limit_power", "need_power", "limit_weight", "need_weight", "limit_year", "need_year",
                          "need_drivetrain", "need_aspiration", "need_license"}) n(t, -1);
    x += "</regulation>\r\n<constraint>\r\n"; n("limit_tire_f", r.tyre); n("limit_tire_r", r.tyre);
    for (const char* t : {"simulation", "driving_line", "active_steering", "asm", "tcs", "abs", "drift_type", "enemy_tire", "need_tire_f", "need_tire_r"}) n(t, -1);
    x += "</constraint>\r\n</event>\r\n</events>\r\n<online_room>\r\n";
    v("room_type", "PRIVATE_LOUNGE"); v("trackday_mode", "RACE"); v("weather", "NONE");
    n("stealth", 0); n("room_max", 16); n("racer_max", 16); n("is_autocratic", 0); n("is_only_garage_car", 0); n("is_only_rental_car", 0); n("voice_chat", 0);
    x += "</online_room>\r\n</GameParameter>\r\n</xml>\r\n";
    if (x.size() < kRoomFile) x.append(kRoomFile - x.size(), ' ');
    return x;
}

// ---- what a copy says to the others in the room --------------------------------------------------------------------------------
// Where its own car is, so that every PC learns which car of its race has which seat; its pedals, for the clip; its own finish.

struct Word {
    uint32_t race = 0;                         // race_number(id + k)
    uint8_t seat = 0, lap = 0, brake = 0, throttle = 0;
    bool finished = false;
    float p[3] = {}, v[2] = {};
    uint32_t total = 0, best = 0;              // ms, 0 not known
};

inline uint32_t race_number(const Race& r)
{
    uint32_t h = 2166136261u;
    for (char c : r.id + "/" + r.k) h = (h ^ (uint8_t)c) * 16777619u;
    return h;
}

// O: room::Out, I: room::In (gt5_room.h).
template <class O> void put_word(O& o, const Word& w)
{
    o.u32(w.race); o.u8(w.seat); o.u8(w.lap); o.u8(w.finished ? 1 : 0); o.u8(w.brake); o.u8(w.throttle);
    for (float f : w.p) o.f32(f);
    for (float f : w.v) o.f32(f);
    o.u32(w.total); o.u32(w.best);
}
template <class I> bool get_word(I& in, Word& w)
{
    w.race = in.u32(); w.seat = (uint8_t)in.u8(); w.lap = (uint8_t)in.u8(); w.finished = in.u8() != 0; w.brake = (uint8_t)in.u8(); w.throttle = (uint8_t)in.u8();
    for (float& f : w.p) f = in.f32();
    for (float& f : w.v) f = in.f32();
    w.total = in.u32(); w.best = in.u32();
    const uint32_t day = 24u * 3600u * 1000u;
    return in.ok && w.seat >= 1 && w.seat <= kSeats && w.total < day && w.best < day && fabsf(w.p[0]) < 1e5f && fabsf(w.p[1]) < 1e5f && fabsf(w.v[0]) < 200.0f && fabsf(w.v[1]) < 200.0f;
}

// ---- one update of the race ------------------------------------------------------------------------------------------------------

struct Car {
    bool ok = false, ghost = false, finished = false;
    float p[3] = {}, f[2] = {};                // the world, m, z up; where its front points
    int lap = 0;
    uint32_t last = 0, best = 0, total = 0;    // ms, 0 not known
};

struct In {
    double t = 0.0;                            // this PC's seconds, steady
    long long race_ms = 0;                     // the service's clock less the race's time
    int n = 0, me = -1, laps = 0;              // cars, the player's, the race's laps (0: practice, or one by time)
    const Car* car = nullptr;
    const int* order = nullptr;                // the running order, n entries; null: not known
    uint32_t lap_ms = 0;                       // the player's clock in this lap
    uint64_t course = 0, car_code = 0;
    int beside = -1;                           // the player's wheels beside the road, -1 not known
    float brake = 0.0f, throttle = 0.0f;
    bool changed = false, pilot = false;       // a car mod is on; the autopilot drives
    int grip = 100;
};

struct Hit {
    double t = 0.0;
    long long race_ms = 0;
    int with = -1;                             // the race's entry; its seat is known by the end at the latest
    float v = 0.0f, share = 0.5f;              // how fast they came together, m/s; how much of it was this player's doing
    std::string clip;
};

inline std::string base64(const uint8_t* b, size_t n)
{
    static const char A[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string s;
    for (size_t i = 0; i < n; i += 3) {
        const uint32_t w = (uint32_t)b[i] << 16 | (i + 1 < n ? (uint32_t)b[i + 1] << 8 : 0) | (i + 2 < n ? b[i + 2] : 0);
        s += A[w >> 18]; s += A[w >> 12 & 63]; s += i + 1 < n ? A[w >> 6 & 63] : '='; s += i + 2 < n ? A[w & 63] : '=';
    }
    return s;
}

// ---- where the cars drive here ---------------------------------------------------------------------------------------------------
// Which way the road goes, learnt from everybody's laps in pieces of 10 m, so that a car that leaves its line is told from a car
// that follows the bend. Two ways through one piece (a bridge, a hairpin) stay apart by their direction and height.
class Flow {
public:
    void add(const float* p, float vx, float vy)
    {
        const float v = hypotf(vx, vy);
        if (v < 8.0f || at_.size() > 60000) return;
        Dir& d = at_[key(p, eighth(vx, vy))];
        if (d.n > 5000.0f) return;
        d.x += vx / v; d.y += vy / v; d.n += 1.0f;
    }
    // The way of the others at p who drove about where (vx, vy) points; false: nobody did.
    bool way(const float* p, float vx, float vy, float out[2]) const
    {
        const float v = hypotf(vx, vy);
        if (v < 1.0f) return false;
        const int e = eighth(vx, vy);
        float x = 0.0f, y = 0.0f, n = 0.0f;
        for (int i = -1; i <= 1; i++) {
            const auto it = at_.find(key(p, (e + i) & 7));
            if (it != at_.end()) { x += it->second.x; y += it->second.y; n += it->second.n; }
        }
        const float l = hypotf(x, y);
        if (n < 6.0f || l < 0.5f * n) return false;
        out[0] = x / l; out[1] = y / l;
        return true;
    }
    // 1: everybody drove the other way here. -1: this way. 0: not known.
    int against(const float* p, float vx, float vy) const
    {
        const int e = eighth(vx, vy);
        float with = 0.0f, other = 0.0f;
        for (int i = 0; i < 8; i++) {
            const auto it = at_.find(key(p, i));
            if (it == at_.end()) continue;
            const int off = (i - e) & 7;
            if (off >= 3 && off <= 5) other += it->second.n; else with += it->second.n;
        }
        return with + other < 6.0f ? 0 : other > 4.0f * with ? 1 : -1;
    }
private:
    struct Dir { float x = 0.0f, y = 0.0f, n = 0.0f; };
    std::unordered_map<uint64_t, Dir> at_;
    static int eighth(float x, float y) { return (int)floorf(atan2f(y, x) * (4.0f / 3.14159265f) + 0.5f) & 7; }
    static uint64_t key(const float* p, int e)
    {
        const auto c = [](float v, float s) { return (uint64_t)((int)floorf(v / s) + 0x10000) & 0x1FFFFu; };
        return c(p[0], 10.0f) << 24 | c(p[1], 10.0f) << 44 | (c(p[2], 6.0f) & 0xFFFFu) << 4 | (uint64_t)e;
    }
};

// ---- the race ------------------------------------------------------------------------------------------------------------------------

class Judge {
public:
    enum State { WAITING, DRIVING, DONE };

    void start(const Race& r) { *this = Judge(); race_ = r; number_ = race_number(r); }
    const Race& race() const { return race_; }
    uint32_t number() const { return number_; }
    State state() const { return state_; }
    int finished() const { int n = 0; for (int i = 0; i < n_; i++) n += c_[i].now.finished; return n; }

    void heard(const Word& w, double t)
    {
        if (state_ == DONE || w.race != number_ || w.seat == race_.seat || w.seat < 1 || w.seat > kSeats) return;
        Said& s = said_[w.seat];
        s.w = w; s.t = t; s.fresh = true;
        if (w.finished && w.total) s.total = w.total;
        if (w.best) s.best = w.best;
    }

    // Our own word, for the others. false: nothing to say.
    bool word(Word& w) const
    {
        if (me_ < 0 || state_ == WAITING) return false;
        const One& c = c_[me_];
        w = Word();
        w.race = number_; w.seat = (uint8_t)race_.seat; w.lap = (uint8_t)std::min(std::max(c.now.lap, 0), 255); w.finished = c.now.finished;
        w.brake = byte(brake_); w.throttle = byte(throttle_);
        memcpy(w.p, c.now.p, sizeof w.p);
        w.v[0] = c.v[0]; w.v[1] = c.v[1];
        w.total = c.now.finished ? c.now.total : 0; w.best = c.now.best;
        return true;
    }

    void update(const In& in)
    {
        if (state_ == DONE || !race_.ok) return;
        if (in.n < 1 || in.n > kCars || in.me < 0 || in.me >= in.n || in.laps != race_.laps) { idle(in.t); return; }     // practice, or another race
        const Car& m = in.car[in.me];
        if (state_ == DRIVING && (in.n != n_ || in.me != me_ || m.lap < c_[me_].now.lap || (m.lap == c_[me_].now.lap && !m.finished && in.lap_ms + 3000 < lap_ms_))) {
            if (finished() > 0) { finish(); return; }          // the next one began
            clear();                                           // nobody finished: it was started again
        }
        if (state_ == WAITING) { n_ = in.n; me_ = in.me; for (int i = 0; i < n_; i++) c_[i] = One(); state_ = DRIVING; }
        const double dt = in.t - t_;
        if (t_ > 0.0 && dt < 0.008) return;                    // more than one update of the game in a picture
        t_ = in.t; race_ms_ = in.race_ms; lap_ms_ = in.lap_ms; brake_ = in.brake; throttle_ = in.throttle; course_ = in.course; car_code_ = in.car_code;
        changed_ = changed_ || in.changed;
        if (in.grip != 100) grip_ = in.grip;
        const bool under_way = !m.finished && (m.lap >= 1 || hypotf(c_[me_].v[0], c_[me_].v[1]) > 5.0f);
        pilot_ = pilot_ || (in.pilot && under_way);
        for (int i = 0; i < n_; i++) take(i, in.car[i], in.t);
        if (in.order) for (int i = 0; i < n_; i++) if (in.order[i] >= 0 && in.order[i] < n_) c_[in.order[i]].place = i + 1;
        listen();
        if (under_way) { company(); road(in); touches(in); }
        film();
        clips();
        bool all = true;
        for (int i = 0; i < n_; i++) if (c_[i].seen && !c_[i].now.ghost && !over(i)) all = false;
        if (!all) all_at_ = 0.0;
        else if (all_at_ <= 0.0) all_at_ = in.t;
        else if (in.t - all_at_ > 2.0) finish();
    }

    // No race on this PC right now.
    void idle(double t)
    {
        if (state_ == DRIVING && t - t_ > 8.0 && (finished() > 0 || somebody_said())) finish();
        else if (state_ == DRIVING && t - t_ > 120.0 && c_[me_].now.lap >= 1) finish();       // left it, and it isn't coming back
    }

    // The report the launcher signs and sends (league/src/worker.js: POST /api/result). "" before the race is over.
    std::string report() const
    {
        if (state_ != DONE) return "";
        int seat[kCars];
        seats(seat);
        struct Row { int e, s; bool out; uint32_t ms; int laps, place; };
        std::vector<Row> rows;
        for (int i = 0; i < n_; i++) if (seat[i] && c_[i].seen) rows.push_back({i, seat[i], !over(i), total(i), done_laps(i), c_[i].place});
        std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
            if (a.out != b.out) return !a.out;
            if (!a.out && a.ms && b.ms && a.ms != b.ms) return a.ms < b.ms;
            if (a.out && a.laps != b.laps) return a.laps > b.laps;
            return a.place < b.place;
        });
        std::string j = "{\"race\":\"" + race_.id + "\",\"cars\":[";
        char b[256];
        int pos = 0;
        const uint32_t pace = slowest_racing_lap();
        for (const Row& r : rows) {
            float m = 0.0f;
            for (const auto& l : c_[r.e].laps) if (l.first && (!pace || l.first <= pace)) m += l.second;
            snprintf(b, sizeof b, "%s{\"s\":%d,\"pos\":%d,\"ms\":%u,\"laps\":%d,\"best\":%u,\"out\":%d,\"near\":%.2f}", pos ? "," : "", r.s, pos + 1, r.out ? 0u : r.ms, r.laps, best(r.e),
                     r.out ? 1 : 0, m / 1000.0f);
            j += b;
            pos++;
        }
        j += "],\"hits\":[";
        bool first = true;
        for (const Hit& h : best_hits()) {
            if (!seat[h.with]) continue;
            snprintf(b, sizeof b, "%s{\"t\":%lld,\"with\":%d,\"v\":%.1f,\"share\":%.2f,\"clip\":\"", first ? "" : ",", h.race_ms, seat[h.with], h.v, h.share);
            j += b + with_seats(h, seat) + "\"}";
            first = false;
        }
        snprintf(b, sizeof b, "],\"mine\":{\"changed\":%d,\"pilot\":%d,\"grip\":%d,\"laps\":%d,\"track\":\"%llu\",\"off\":%d,\"wrong\":%d,\"car\":\"%llu\",\"top\":%.0f}}", changed_ ? 1 : 0, pilot_ ? 1 : 0,
                 grip_, race_.laps, (unsigned long long)course_, std::min(off_, 99), std::min(wrong_, 99), (unsigned long long)car_code_, top_ * 3.6f);
        return j + b;
    }

    const std::vector<Hit>& hits() const { return hits_; }
    int off() const { return off_; }
    int wrong() const { return wrong_; }
    // Which seat an entry of the race has, 0 not known.
    int seat_of(int entry) const { int s[kCars]; seats(s); return entry >= 0 && entry < n_ ? s[entry] : 0; }

private:
    struct Step { double t; float p[3], f[2], side; };        // side: how fast it left the others' way to the left, m/s
    struct Shot { int x, y; uint8_t f, v, brake, throttle; };
    struct One {
        Car now;
        bool seen = false;
        float v[2] = {0.0f, 0.0f};
        int place = kCars;
        std::deque<Step> past;                                 // 2.5 seconds
        std::vector<std::pair<uint32_t, float>> laps;          // the lap's time, the metres of it in company
        float company = 0.0f;
        bool touching = false;                                 // the player's car
    };
    struct Said { Word w; double t = 0.0; bool fresh = false; uint32_t total = 0, best = 0; };
    struct Open { Hit h; float n[2]; bool shaken = false, judged = false, clip = false; };   // a contact not finished with yet

    Race race_;
    uint32_t number_ = 0;
    State state_ = WAITING;
    int n_ = 0, me_ = -1;
    One c_[kCars];
    Said said_[kSeats + 1];
    float miss_[kSeats + 1][kCars] = {};                       // how far a seat's word and an entry's car were apart, added up
    int heard_[kSeats + 1] = {};
    double t_ = 0.0, all_at_ = 0.0, film_t_ = 0.0, off_t_ = 0.0, off_said_ = 0.0;
    long long race_ms_ = 0;
    uint32_t lap_ms_ = 0;
    uint64_t course_ = 0, car_code_ = 0;
    float brake_ = 0.0f, throttle_ = 0.0f, top_ = 0.0f;
    bool changed_ = false, pilot_ = false;
    int grip_ = 100, off_ = 0, wrong_ = 0, wrong_for_ = 0;
    bool off_now_ = false, wrong_now_ = false;
    double beside_t_ = -100.0;                                 // when the player's car was last beside the road
    Flow flow_;
    std::vector<Hit> hits_;
    std::vector<Open> open_;
    std::deque<std::pair<double, std::vector<Shot>>> film_;    // ten pictures a second of all cars, 12.5 seconds
    int film_n_ = 0, seat_now_[kCars] = {};                    // every entry's seat as known a second ago or less

    static uint8_t byte(float v) { return (uint8_t)std::min(255.0f, std::max(0.0f, v * 255.0f + 0.5f)); }

    void clear()
    {
        const Race r = race_;
        Said s[kSeats + 1];
        for (int i = 0; i <= kSeats; i++) { s[i] = said_[i]; s[i].total = 0; s[i].best = 0; }
        start(r);
        for (int i = 0; i <= kSeats; i++) said_[i] = s[i];
    }

    void take(int i, const Car& now, double t)
    {
        One& c = c_[i];
        const bool lap = c.seen && ((now.lap > c.now.lap && c.now.lap >= 1) || (now.finished && !c.now.finished));
        const bool was = c.seen && c.now.ok;
        if (lap) { c.laps.push_back({now.last, c.company}); c.company = 0.0f; }
        else if (c.seen && !c.laps.empty() && now.last && now.last != c.now.last) c.laps.back().first = now.last;    // the time came a moment after the lap
        else if (!c.laps.empty() && !c.laps.back().first) c.laps.back().first = now.last;
        if (was && now.ok && hypotf(now.p[0] - c.now.p[0], now.p[1] - c.now.p[1]) > 15.0f) c.past.clear();         // set back on the road
        const Car before = c.now;
        c.now = now;
        if (!now.ok) { memcpy(c.now.p, before.p, sizeof before.p); memcpy(c.now.f, before.f, sizeof before.f); return; }
        c.seen = true;
        Step s{t, {now.p[0], now.p[1], now.p[2]}, {now.f[0], now.f[1]}, 0.0f};
        speed(c, t, 0.0, 0.1, c.v);
        float way[2];
        if (flow_.way(now.p, c.v[0], c.v[1], way)) s.side = -way[1] * c.v[0] + way[0] * c.v[1];
        c.past.push_back(s);
        while (!c.past.empty() && t - c.past.front().t > 2.5) {
            const Step& o = c.past.front();                    // only now part of the way, so that a swerve isn't measured against itself
            const Step& q = c.past.size() > 6 ? c.past[6] : c.past.back();
            if (q.t > o.t && !(i == me_ && t - beside_t_ < 3.5)) flow_.add(o.p, (float)((q.p[0] - o.p[0]) / (q.t - o.t)), (float)((q.p[1] - o.p[1]) / (q.t - o.t)));
            c.past.pop_front();
        }
    }

    // The mean speed between ago + over and ago seconds before t; false: not that much is known.
    static bool speed(const One& c, double t, double ago, double over, float out[2])
    {
        const Step *a = nullptr, *b = nullptr;
        for (const Step& s : c.past) {
            if (s.t <= t - ago + 1e-4) b = &s;
            if (s.t <= t - ago - over + 1e-4) a = &s;
        }
        if (!a && !c.past.empty() && b && b->t - c.past.front().t > 0.4 * over) a = &c.past.front();
        if (!a || !b || b->t - a->t < 0.4 * over) { out[0] = out[1] = 0.0f; return false; }
        out[0] = (float)((b->p[0] - a->p[0]) / (b->t - a->t));
        out[1] = (float)((b->p[1] - a->p[1]) / (b->t - a->t));
        return true;
    }
    static const Step* at(const One& c, double t)
    {
        const Step* r = nullptr;
        for (const Step& s : c.past) if (!r || fabs(s.t - t) < fabs(r->t - t)) r = &s;
        return r;
    }

    void listen()
    {
        for (int s = 1; s <= kSeats; s++) {
            Said& w = said_[s];
            if (!w.fresh) continue;
            w.fresh = false;
            if (t_ - w.t > 0.5) continue;
            heard_[s]++;
            for (int i = 0; i < n_; i++) {
                const One& c = c_[i];
                miss_[s][i] += c.now.ok && c.seen ? std::min(200.0f, hypotf(c.now.p[0] - w.w.p[0], c.now.p[1] - w.w.p[1]) + 3.0f * fabsf(c.now.p[2] - w.w.p[2])) : 200.0f;
            }
        }
    }

    // Every seat its car: the closest pairs first.
    void seats(int out[kCars]) const
    {
        for (int i = 0; i < kCars; i++) out[i] = 0;
        if (me_ < 0) return;
        out[me_] = race_.seat;
        bool used[kSeats + 1] = {};
        used[race_.seat] = true;
        for (;;) {
            int bs = 0, be = -1;
            float best = 60.0f;
            for (int s = 1; s <= kSeats; s++) {
                if (used[s] || heard_[s] < 3) continue;
                for (int i = 0; i < n_; i++) if (!out[i] && c_[i].seen && !c_[i].now.ghost && miss_[s][i] / (float)heard_[s] < best) { best = miss_[s][i] / (float)heard_[s]; bs = s; be = i; }
            }
            if (!bs) break;
            out[be] = bs; used[bs] = true;
        }
        // One car and one seat left: they belong together.
        int e = -1, s = 0, ne = 0, ns = 0;
        for (int i = 0; i < n_; i++) if (!out[i] && c_[i].seen && !c_[i].now.ghost) { e = i; ne++; }
        for (int q : race_.seats) if (!used[q]) { s = q; ns++; }
        if (ne == 1 && ns == 1) out[e] = s;
    }

    bool somebody_said() const { for (const Said& s : said_) if (s.total) return true; return false; }
    bool over(int i) const
    {
        if (c_[i].now.finished) return true;
        const int s = i == me_ ? 0 : seat_now_[i];
        return s && said_[s].total != 0;
    }
    uint32_t total(int i) const
    {
        const int s = i == me_ ? 0 : seat_now_[i];
        if (c_[i].now.total) return c_[i].now.total;
        if (s && said_[s].total) return said_[s].total;
        uint32_t sum = 0;
        for (const auto& l : c_[i].laps) { if (!l.first) return 0; sum += l.first; }
        return (int)c_[i].laps.size() == race_.laps ? sum : 0;
    }
    uint32_t best(int i) const
    {
        const int s = i == me_ ? 0 : seat_now_[i];
        uint32_t b = c_[i].now.best;
        if (!b && s) b = said_[s].best;
        if (!b) for (const auto& l : c_[i].laps) if (l.first && (!b || l.first < b)) b = l.first;
        return b;
    }
    int done_laps(int i) const { return over(i) ? race_.laps : std::max(0, std::min(c_[i].now.lap - 1, race_.laps)); }

    // Driving in circles behind the others earns nothing: laps slower than 115 % of the middle one don't count as company.
    uint32_t slowest_racing_lap() const
    {
        std::vector<uint32_t> all;
        for (int i = 0; i < n_; i++) for (const auto& l : c_[i].laps) if (l.first) all.push_back(l.first);
        if (all.size() < 3) return 0;
        std::sort(all.begin(), all.end());
        return (uint32_t)((uint64_t)all[all.size() / 2] * 115 / 100);
    }

    void company()
    {
        for (int i = 0; i < n_; i++) {
            One& a = c_[i];
            if (!a.now.ok || a.now.ghost || a.now.finished || a.past.size() < 2) continue;
            const Step& q = a.past[a.past.size() - 2];
            const float went = hypotf(a.now.p[0] - q.p[0], a.now.p[1] - q.p[1]);
            if (went > 5.0f) continue;
            for (int j = 0; j < n_; j++) {
                const One& b = c_[j];
                if (j == i || !b.now.ok || b.now.ghost || b.now.finished) continue;
                if (hypotf(a.now.p[0] - b.now.p[0], a.now.p[1] - b.now.p[1]) <= kNear && fabsf(a.now.p[2] - b.now.p[2]) < 8.0f) { a.company += went; break; }
            }
        }
    }

    // Beside the road with all four wheels, and the wrong way round.
    void road(const In& in)
    {
        const One& m = c_[me_];
        const float v = hypotf(m.v[0], m.v[1]);
        top_ = std::max(top_, std::min(v, 160.0f));
        if (in.beside >= 3) beside_t_ = in.t;
        if (in.beside >= 4) {
            if (off_t_ <= 0.0) off_t_ = in.t;
            if (!off_now_ && in.t - off_t_ > 0.25 && in.t - off_said_ > 3.0) { off_++; off_now_ = true; }
            if (off_now_) off_said_ = in.t;
        } else if (in.beside >= 0 && in.beside <= 2) { off_t_ = 0.0; off_now_ = false; }
        const int against = v > 10.0f ? flow_.against(m.now.p, m.v[0], m.v[1]) : 0;
        if (against > 0) {
            if (++wrong_for_ > 60 && !wrong_now_) { wrong_++; wrong_now_ = true; }      // a second of it, some 30 m and more
        } else if (against < 0) { wrong_for_ = 0; wrong_now_ = false; }
    }

    // Two outlines from above: how deep they are in each other along the direction where it is least, from a to b. < 0: apart.
    static float touch(const Car& a, const Car& b, float n[2])
    {
        const float d[2] = {b.p[0] - a.p[0], b.p[1] - a.p[1]};
        if (fabsf(a.p[2] - b.p[2]) > 2.5f || d[0] * d[0] + d[1] * d[1] > 36.0f) return -1.0f;
        const float ax[4][2] = {{a.f[0], a.f[1]}, {-a.f[1], a.f[0]}, {b.f[0], b.f[1]}, {-b.f[1], b.f[0]}};
        float least = 1e9f;
        for (const float* x : {ax[0], ax[1], ax[2], ax[3]}) {
            const auto reach = [&](const Car& c) { return 0.5f * kLong * fabsf(c.f[0] * x[0] + c.f[1] * x[1]) + 0.5f * kWide * fabsf(-c.f[1] * x[0] + c.f[0] * x[1]); };
            const float s = d[0] * x[0] + d[1] * x[1], in = reach(a) + reach(b) - fabsf(s);
            if (in < 0.0f) return -1.0f;
            if (in < least) { least = in; n[0] = s < 0.0f ? -x[0] : x[0]; n[1] = s < 0.0f ? -x[1] : x[1]; }
        }
        return least;
    }

    void touches(const In& in)
    {
        One& m = c_[me_];
        for (int i = 0; i < n_; i++) {
            One& o = c_[i];
            if (i == me_ || !o.now.ok || o.now.ghost || o.now.finished || !m.now.ok) { o.touching = false; continue; }
            float n[2];
            const bool now = touch(m.now, o.now, n) >= 0.0f;
            const bool began = now && !o.touching;
            o.touching = now;
            if (!began) continue;
            float a[2], b[2];
            if (!speed(m, in.t, 0.03, 0.1, a) || !speed(o, in.t, 0.03, 0.1, b)) continue;
            const float v = (a[0] - b[0]) * n[0] + (a[1] - b[1]) * n[1];
            if (v < 1.2f) continue;                            // side by side, leaning on each other
            Open w;
            w.h.t = in.t; w.h.race_ms = in.race_ms; w.h.with = i; w.h.v = v; w.h.share = fault(m, o, in.t);
            w.n[0] = n[0]; w.n[1] = n[1];
            open_.push_back(w);
        }
        for (Open& w : open_) {                                // did it shake this car? Not yet at the first overlap: a car is a little smaller than its box
            if (w.judged) continue;
            const double since = in.t - w.h.t;
            float is[2], mid[2], was[2];
            w.shaken = w.shaken || (since > 0.03 && speed(m, in.t, 0.0, 0.05, is) && speed(m, in.t, 0.07, 0.05, mid) && speed(m, in.t, 0.14, 0.05, was) &&
                                    fabsf((is[0] - 2.0f * mid[0] + was[0]) * w.n[0] + (is[1] - 2.0f * mid[1] + was[1]) * w.n[1]) > std::max(0.3f, 0.12f * w.h.v));
            if (!w.shaken && since < 0.5) continue;
            w.judged = true;
            if (!w.shaken) continue;
            Hit* old = nullptr;
            for (Hit& h : hits_) if (h.with == w.h.with && w.h.t - h.t < 2.0) old = &h;     // the same one, still going on
            if (!old) { hits_.push_back(w.h); w.clip = w.h.v >= kHard; continue; }
            if (w.h.v <= old->v) continue;
            w.clip = old->v < kHard && w.h.v >= kHard;
            old->v = w.h.v;
            w.h = *old;
        }
        open_.erase(std::remove_if(open_.begin(), open_.end(), [](const Open& w) { return w.judged && !w.clip; }), open_.end());
    }

    // How much of a contact was the player's doing, 0 to 1. Told from where both cars were and went in the second before it:
    // from behind it is mostly who came from behind, unless the other one moved over in front of him just then; from the side, who
    // left the way the others take there. The other PC works out its own, and the service takes the middle.
    float fault(const One& m, const One& o, double t) const
    {
        const Step *mb = at(m, t - 0.3), *ob = at(o, t - 0.3);
        if (!mb || !ob) return 0.5f;
        float a[2], b[2], way[2];
        speed(m, t, 0.05, 0.2, a);
        speed(o, t, 0.05, 0.2, b);
        const float va = hypotf(a[0], a[1]), vb = hypotf(b[0], b[1]);
        const bool known = flow_.way(m.now.p, a[0], a[1], way) || flow_.way(o.now.p, b[0], b[1], way);
        if (!known) {
            const float x = a[0] + b[0], y = a[1] + b[1], l = hypotf(x, y);
            if (l < 3.0f) return 0.5f;
            way[0] = x / l; way[1] = y / l;
        }
        if (va > 5.0f && a[0] * way[0] + a[1] * way[1] < -0.5f * va) return 0.95f;       // the wrong way round
        if (vb > 5.0f && b[0] * way[0] + b[1] * way[1] < -0.5f * vb) return 0.05f;
        // how far each went to the left of the others' way in the last 1.2 seconds, and in the last 0.4
        const auto went = [&](const One& c, double over) {
            float s = 0.0f;
            for (size_t i = 1; i < c.past.size(); i++) if (c.past[i].t > t - over) {
                const float dt = (float)(c.past[i].t - c.past[i - 1].t);
                const float side = known ? c.past[i].side : -way[1] * (c.past[i].p[0] - c.past[i - 1].p[0]) / dt + way[0] * (c.past[i].p[1] - c.past[i - 1].p[1]) / dt;
                if (dt > 0.0f && dt < 0.2f) s += side * dt;
            }
            return s;
        };
        const float d[2] = {ob->p[0] - mb->p[0], ob->p[1] - mb->p[1]};
        const float along = d[0] * way[0] + d[1] * way[1], across = -way[1] * d[0] + way[0] * d[1];
        float share;
        if (fabsf(along) > 0.72f * kLong) {
            const One &front = along > 0.0f ? o : m, &rear = along > 0.0f ? m : o;
            const float vf = along > 0.0f ? vb : va, vr = along > 0.0f ? va : vb;
            const float gap = along > 0.0f ? across : -across;                            // the front car's place, left of the rear one's, 0.3 s ago
            const float gf = went(front, 1.2), gr = went(rear, 1.2);
            const float before = gap - (gf - gr) * 0.8f;                                    // about a second ago
            float rears = 0.9f;
            if (fabsf(before) > 1.3f) {                                                      // they were not in line: who closed the gap?
                const float dir = before > 0.0f ? -1.0f : 1.0f, cut = gf * dir - std::max(0.0f, -gr * dir);
                rears -= 0.7f * std::min(1.0f, std::max(0.0f, cut / 1.8f));
            }
            if (vf < 0.35f * vr && vf < 8.0f) rears = std::min(rears, 0.5f);                 // a car that stands there
            share = along > 0.0f ? rears : 1.0f - rears;
        } else {
            const float dir = across > 0.0f ? 1.0f : -1.0f;
            const float ma = std::max(0.0f, went(m, 0.5) * dir), ob2 = std::max(0.0f, -went(o, 0.5) * dir);
            share = (ma + 0.08f) / (ma + ob2 + 0.16f);
        }
        if (t - beside_t_ < 2.0 && t - beside_t_ > -0.1) share = std::max(share, 0.7f);      // came back onto the road, or cut it
        return std::min(0.95f, std::max(0.05f, share));
    }

    // Ten pictures a second of where everybody is.
    void film()
    {
        if (film_t_ > 0.0 && t_ - film_t_ < 0.0995) return;
        film_t_ = film_t_ > 0.0 && t_ - film_t_ < 0.15 ? film_t_ + 0.1 : t_;
        if (film_n_++ % 10 == 0) seats(seat_now_);
        std::vector<Shot> s((size_t)n_);
        for (int i = 0; i < n_; i++) {
            const One& c = c_[i];
            s[(size_t)i].x = (int)floorf(c.now.p[0] * 20.0f + 0.5f); s[(size_t)i].y = (int)floorf(c.now.p[1] * 20.0f + 0.5f);   // steps of 5 cm
            s[(size_t)i].f = (uint8_t)((int)floorf(atan2f(c.now.f[1], c.now.f[0]) * (128.0f / 3.14159265f) + 0.5f) & 255);
            s[(size_t)i].v = (uint8_t)std::min(255.0f, hypotf(c.v[0], c.v[1]) * 2.0f + 0.5f);
            const Said& w = said_[seat_now_[i]];
            const bool own = i == me_, told = !own && seat_now_[i] && t_ - w.t < 1.0;
            s[(size_t)i].brake = own ? byte(brake_) : told ? w.w.brake : 0;
            s[(size_t)i].throttle = own ? byte(throttle_) : told ? w.w.throttle : 0;
        }
        film_.push_back({t_, std::move(s)});
        while (film_.size() > 126) film_.pop_front();
    }

    // The clip of a contact: 8 seconds before it and 4 after. The seats are written into it last (with_seats).
    void clips(bool now = false)
    {
        for (Open& w : open_) {
            if (!w.judged || !w.clip || (!now && t_ - w.h.t < 4.0)) continue;
            w.clip = false;
            if (film_.empty()) continue;
            std::vector<uint8_t> b = {1, 2, 10, 80, 0, 0, 0, 0};
            const int cars[2] = {me_, w.h.with};
            // the origin of a clip is its contact: 16 bits always reach
            size_t mid = 0;
            for (size_t i = 0; i < film_.size(); i++) if (fabs(film_[i].first - w.h.t) < fabs(film_[mid].first - w.h.t)) mid = i;
            const int ox = film_[mid].second[(size_t)me_].x, oy = film_[mid].second[(size_t)me_].y;
            for (int i = 0; i < 121; i++) {
                const size_t k = (size_t)std::min((ptrdiff_t)film_.size() - 1, std::max((ptrdiff_t)0, (ptrdiff_t)mid + i - 80));
                for (int c : cars) {
                    const Shot& s = film_[k].second[(size_t)c];
                    const int x = std::min(32767, std::max(-32768, s.x - ox)), y = std::min(32767, std::max(-32768, s.y - oy));
                    b.insert(b.end(), {(uint8_t)x, (uint8_t)(x >> 8), (uint8_t)y, (uint8_t)(y >> 8), s.f, s.v, s.brake, s.throttle});
                }
            }
            for (Hit& h : hits_) if (h.with == w.h.with && fabs(h.t - w.h.t) < 1e-6) h.clip.assign((const char*)b.data(), b.size());
        }
        open_.erase(std::remove_if(open_.begin(), open_.end(), [](const Open& w) { return w.judged && !w.clip; }), open_.end());
    }
    std::string with_seats(const Hit& h, const int* seat) const
    {
        if (h.clip.size() < 8) return "";
        std::string c = h.clip;
        c[4] = (char)race_.seat; c[5] = (char)seat[h.with];
        return base64((const uint8_t*)c.data(), c.size());
    }
    // At most 40, the hardest ones, in their order.
    std::vector<Hit> best_hits() const
    {
        std::vector<Hit> h = hits_;
        if (h.size() > 40) {
            std::stable_sort(h.begin(), h.end(), [](const Hit& a, const Hit& b) { return a.v > b.v; });
            h.resize(40);
            std::stable_sort(h.begin(), h.end(), [](const Hit& a, const Hit& b) { return a.t < b.t; });
        }
        return h;
    }

    void finish()
    {
        for (Open& w : open_) if (!w.judged) { w.judged = true; w.clip = false; }
        clips(true);
        seats(seat_now_);
        state_ = DONE;
    }
};

}  // namespace league
