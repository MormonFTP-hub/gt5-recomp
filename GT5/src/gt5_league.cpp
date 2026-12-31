// gt5_league.cpp - a ranked race of the league (the launcher's Online > Races) in the game: the room gets the race's settings, the
// race is watched, and its result is written for the launcher, which signs and sends it. The measuring: gt5_league.h.
//
// The launcher writes league/race.txt before it starts the game (League.cs) and may write the next one while it runs. As long as
// that race lasts ("until"):
//   * the game's own "create a room" page finds the race's settings. It looks for a file of settings each time it makes a room,
//     /textdata/demo/online_battle_86gp_final.xml, which no release has [V: RoomConfigRoot.create_config in 2.11's scripts]; ours is
//     league/room.xml, handed over by gt5_modfiles.cpp. The game tells the guests what the room is, as always. Course, laps, limits
//     of performance points and tyres, start and damage come from there; the room's name and size stay as chosen on the page.
//   * all cars of an online race with that many laps are followed (gt5_telemetry.cpp: league_take), five times a second every copy
//     tells the others which seat it is and where its car is (gt5_room.cpp's channel), and at the end the report goes to
//     league/out/<race>-<room>-<seat>.json. The game sends nothing to the service.
// It does nothing without LAN play (GT5_LAN), without the file, or in a replay. Nothing here changes how a car drives.
//
// Log: "[league] ..." when a race is taken up, when it is under way, and when its report is written.
#include "gt5_league.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include <atomic>
#include <chrono>
#include <mutex>

#include "gt5_room.h"
#include "gt5_telemetry.h"

extern "C" {
void ps3_on_loaded(void (*fn)(void));
int ps3net_title_bound(unsigned short port);
void gt5_telemetry_refresh_soon(void);
void gt5_menu_notice(int id, const char* en, const char* zh, unsigned ms);   // runtime/settings/gt5_menu.h
}

namespace {

const char kRace[] = "league/race.txt", kRoom[] = "league/room.xml", kOut[] = "league/out";

std::mutex s_mx;                                 // everything below but the atomics
league::Judge s_judge;
std::string s_text, s_hint, s_done;      // race.txt as last read; what the player is told: before the race, after it
std::atomic<bool> s_on{false};                   // a race of the league is to be driven
std::atomic<long long> s_until{0};
std::atomic<int64_t> s_updated{0};
bool s_written, s_said_way;

long long utc_ms()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
double now_s()
{
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}
bool lan() { static const bool on = [] { const char* v = getenv("GT5_LAN"); return v && atoi(v) != 0; }(); return on; }

std::string slurp(const char* path, size_t most)
{
    std::string out;
    FILE* f = fopen(path, "rb");
    if (!f) return out;
    char b[4096];
    size_t n;
    while ((n = fread(b, 1, sizeof b, f)) > 0 && out.size() <= most) out.append(b, n);
    fclose(f);
    return out.size() <= most ? out : "";
}
void folder(const char* d)
{
#ifdef _WIN32
    _mkdir(d);
#else
    mkdir(d, 0755);
#endif
}
bool write(const std::string& path, const std::string& text)
{
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    return fclose(f) == 0 && ok;
}
// Whole or not at all: the launcher may look at any moment.
bool write_whole(const std::string& path, const std::string& text)
{
    const std::string part = path + ".part";
    bool ok = write(part, text);
    if (ok) { remove(path.c_str()); ok = rename(part.c_str(), path.c_str()) == 0; }
    if (!ok) remove(part.c_str());
    return ok;
}

// race.txt again when it changed. Under s_mx.
void look()
{
    std::string text = slurp(kRace, 16384);
    if (text != s_text) {
        s_text = text;
        const league::Race r = league::read_race(text);
        const bool on = r.ok && utc_ms() + r.clock < r.until;
        if (!text.empty() && !r.ok) fprintf(stderr, "[league] league\\race.txt can't be read: no league race\n");
        if (on) {
            const bool same = s_judge.race().id == r.id && s_judge.race().k == r.k && s_judge.race().seat == r.seat;
            if (!same) { s_judge.start(r); s_written = s_said_way = false; }                   // the same race goes on: with a new owner of the room, or after the file was away for a moment
            s_until.store(r.until - r.clock);
            s_hint = room::line_of(text, "hint");
            s_done = room::line_of(text, "done");
            folder("league");
            // in its place, not a new file: gt5_modfiles.cpp may have set a link to it
            if (!write(kRoom, league::room_xml(r))) fprintf(stderr, "[league] league\\room.xml can't be written: the room has to be set by hand\n");
            if (!same) fprintf(stderr, "[league] race %s, room %s, seat %d: %s, %d laps%s\n", r.id.c_str(), r.k.c_str(), r.seat, r.track.c_str(), r.laps, r.host ? ", this player makes the room" : "");
        }
        if (s_on.exchange(on) != on) gt5_telemetry_refresh_soon();
    }
    if (s_on.load() && utc_ms() > s_until.load()) {
        s_on.store(false);
        gt5_telemetry_refresh_soon();
        fprintf(stderr, "[league] the race's time is over\n");
    }
}

// The first look is made as the game starts: gt5_modfiles.cpp asks for the room's file then.
void loaded()
{
    if (!lan()) return;
    {
        std::lock_guard<std::mutex> lk(s_mx);
        look();
    }
    if (s_on.load()) gt5_room_wake();
}
const int s_registered = (ps3_on_loaded(loaded), 0);

}  // namespace

// Whether a race of the league is on (gt5_telemetry.cpp, gt5_room.cpp). Any thread.
extern "C" int gt5_league_wanted(void) { return s_on.load(std::memory_order_relaxed) ? 1 : 0; }

// gt5_modfiles.cpp: the file with the room's settings, "" without a race; and whether the game may have it now.
std::string gt5_league_room_file()
{
    if (!lan()) return "";
    std::lock_guard<std::mutex> lk(s_mx);
    if (s_text.empty()) look();
    return s_on.load() ? kRoom : "";
}

// The race as it is right now, on its own thread: no file, nothing that waits.
void gt5_league_update(league::In& in)
{
    std::unique_lock<std::mutex> lk(s_mx, std::try_to_lock);
    if (!lk.owns_lock() || !s_on.load(std::memory_order_relaxed)) return;
    in.t = now_s();
    in.race_ms = utc_ms() + s_judge.race().clock - s_judge.race().at;
    s_judge.update(in);
    s_updated.store((int64_t)(in.t * 1000.0), std::memory_order_relaxed);
}

// Another copy's word (gt5_room.cpp's thread).
void gt5_league_packet(room::In& in)
{
    league::Word w;
    if (!s_on.load(std::memory_order_relaxed) || !league::get_word(in, w)) return;
    std::lock_guard<std::mutex> lk(s_mx);
    s_judge.heard(w, now_s());
}

// Some thirty times a second on gt5_room.cpp's thread.
void gt5_league_run(double t)
{
    static double looked, said, told;
    if (!lan()) return;
    room::Out o;
    bool send = false;
    {
        std::lock_guard<std::mutex> lk(s_mx);
        if (t - looked > 2.0 || t < looked) { looked = t; look(); }
        if (!s_on.load()) return;
        if ((double)s_updated.load() / 1000.0 < now_s() - 1.0) s_judge.idle(now_s());
        league::Word w;
        if (t - said > 0.2 && s_judge.word(w)) {
            said = t;
            o.head(room::LEAGUE);
            league::put_word(o, w);
            send = o.ok;
        }
        if (s_judge.state() == league::Judge::DRIVING && !s_said_way) { s_said_way = true; fprintf(stderr, "[league] the race is under way\n"); }
        if (s_judge.state() == league::Judge::DONE && !s_written) {
            s_written = true;
            const league::Race& r = s_judge.race();
            folder("league");
            folder(kOut);
            const std::string path = std::string(kOut) + "/" + r.id + "-" + r.k + "-" + std::to_string(r.seat) + ".json";
            const bool ok = write_whole(path, s_judge.report());
            fprintf(stderr, ok ? "[league] the race is over: its report is written (%d contacts)\n" : "[league] the race is over, but its report can't be written (%d contacts)\n", (int)s_judge.hits().size());
            if (ok && !s_done.empty()) gt5_menu_notice(0, s_done.c_str(), s_done.c_str(), 12000);
        }
        // Where the race is, until the player is in a room: every minute, for ten seconds.
        if (!s_hint.empty() && s_judge.state() == league::Judge::WAITING && t - told > 60.0) {
            static double first;
            if (first <= 0.0) first = t;
            if (t - first > 12.0 && !ps3net_title_bound(20123)) { told = t; gt5_menu_notice(0, s_hint.c_str(), s_hint.c_str(), 10000); }
        }
    }
    if (send) gt5_room_send(o.b, o.n, 0);
}
