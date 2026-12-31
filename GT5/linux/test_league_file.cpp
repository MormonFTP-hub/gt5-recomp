// The league's files in the game (src/gt5_league.cpp): race.txt taken up, the room's settings, the word to the others, the report at
// the end, the next race while the game runs, the race's time over. The game's own parts are stand-ins; a race of one lap in three
// seconds of real time. Run in an empty folder. No game, no window.
#include "../src/gt5_league.cpp"

#include <thread>

static void (*s_loaded[8])(void);
static int s_loads, s_sent, s_refreshed, s_notices, s_wakes, s_n, s_bad;
static std::string s_notice;
static room::Out s_last;
extern "C" {
void ps3_on_loaded(void (*fn)(void)) { s_loaded[s_loads++] = fn; }
int ps3net_title_bound(unsigned short) { return 0; }
void gt5_telemetry_refresh_soon(void) { s_refreshed++; }
void gt5_menu_notice(int, const char* en, const char*, unsigned) { s_notices++; s_notice = en; }
int gt5_room_send(const void* p, int len, uint32_t ip) { s_sent++; memcpy(s_last.b, p, (size_t)len); s_last.n = len; return ip == 0; }
void gt5_room_wake(void) { s_wakes++; }
}
static void ok(bool yes, const char* what) { s_n++; if (!yes) { s_bad++; printf("WRONG: %s\n", what); } }
static void put(const std::string& text) { FILE* f = fopen("league/race.txt", "wb"); fwrite(text.data(), 1, text.size(), f); fclose(f); }
static std::string race(const char* id, int laps, long long at, long long until)
{
    return std::string("race=") + id + "\r\nk=A\r\nseat=2\r\nseats=2,5\r\nhost=1\r\ntrack=tsukuba\r\nlaps=" + std::to_string(laps) + "\r\npp=400\r\ntyre=2\r\nstart=grid\r\ndamage=0\r\nat=" +
           std::to_string(at) + "\r\nclock=0\r\nuntil=" + std::to_string(until) + "\r\nhint=Tsukuba 19:00\r\ndone=The result is in the launcher\r\n";
}

int main()
{
#ifdef _WIN32
    _putenv_s("GT5_LAN", "1");
#else
    setenv("GT5_LAN", "1", 1);
#endif
    folder("league");
    for (int i = 0; i < s_loads; i++) s_loaded[i]();
    ok(!gt5_league_wanted() && gt5_league_room_file().empty(), "nothing without a file");
    put(race("261230-1900", 1, utc_ms(), utc_ms() + 60000));
    gt5_league_run(now_s());
    ok(gt5_league_wanted() && s_refreshed == 1, "the race is taken up");
    ok(gt5_league_room_file() == "league/room.xml" && slurp("league/room.xml", 20000).size() == league::kRoomFile, "the room's settings are there");
    // two cars round a circle of 60 m in three seconds
    const double t0 = now_s();
    const int order[2] = {1, 0};
    for (double t = 0; t < 7.0; t = now_s() - t0) {
        league::Car c[2];
        for (int i = 0; i < 2; i++) {
            const double a = (t - i * 0.2) * 2.0944;
            c[i].ok = true; c[i].p[0] = (float)(60 * cos(a)); c[i].p[1] = (float)(60 * sin(a)); c[i].f[0] = (float)-sin(a); c[i].f[1] = (float)cos(a);
            c[i].lap = 1; c[i].finished = t > 3.0 + i * 0.2;
            if (c[i].finished) c[i].last = c[i].best = c[i].total = 3000u + (unsigned)i * 200u;
        }
        league::In in;
        in.n = 2; in.me = 0; in.laps = 1; in.car = c; in.order = order; in.lap_ms = (uint32_t)(t * 1000); in.course = 41ull << 32 | 9; in.car_code = 55;
        gt5_league_update(in);
        league::Word w;
        w.race = s_judge.number(); w.seat = 5; w.lap = 1; memcpy(w.p, c[1].p, sizeof w.p); w.finished = c[1].finished; w.total = c[1].total;
        room::Out o; o.head(room::LEAGUE); league::put_word(o, w);
        room::In r(o.b, o.n); ok(r.type() == room::LEAGUE, "the packet's kind"); s_n--;
        gt5_league_packet(r);
        gt5_league_run(now_s());
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    ok(s_sent >= 15 && s_sent <= 40, "five words a second");
    { room::In r(s_last.b, s_last.n); league::Word w; ok(r.type() == room::LEAGUE && league::get_word(r, w) && w.seat == 2 && w.race == s_judge.number(), "the word says who we are"); }
    const std::string rep = slurp("league/out/261230-1900-A-2.json", 100000);
    ok(rep.find("\"cars\":[{\"s\":2,\"pos\":1,\"ms\":3000,\"laps\":1,\"best\":3000,\"out\":0") != std::string::npos && rep.find("{\"s\":5,\"pos\":2,\"ms\":3200") != std::string::npos, "the report");
    ok(slurp("league/out/261230-1900-A-2.json.part", 10).empty(), "nothing half written stays");
    ok(s_notices == 1 && s_notice == "The result is in the launcher", "the player is told");
    // race.txt is away for a moment in mid-race (the launcher writes it again): the race goes on where it was
    {
        const std::string text = race("261230-1930", 3, utc_ms(), utc_ms() + 60000);
        put(text); gt5_league_run(now_s());
        const double from = now_s(); bool gone = false, back = false, drove = false, anew = false, off = false;
        for (double t = 0; t < 6.0; t = now_s() - from) {
            if (!gone && t > 1.5) { gone = true; remove("league/race.txt"); }
            if (!back && t > 3.6) { back = true; put(text); }
            league::Car c[2];
            for (int i = 0; i < 2; i++) {
                const double a = (t - i * 0.2) * 2.0944;
                c[i].ok = true; c[i].p[0] = (float)(60 * cos(a)); c[i].p[1] = (float)(60 * sin(a)); c[i].f[0] = (float)-sin(a); c[i].f[1] = (float)cos(a); c[i].lap = 1 + (int)(t / 3);
            }
            league::In in;
            in.n = 2; in.me = 0; in.laps = 3; in.car = c; in.order = order; in.lap_ms = (uint32_t)(t * 1000); in.course = 41ull << 32 | 9; in.car_code = 55;
            gt5_league_update(in); gt5_league_run(now_s());
            off |= !gt5_league_wanted(); drove |= s_judge.state() == league::Judge::DRIVING; anew |= drove && s_judge.state() == league::Judge::WAITING;
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        ok(off && drove && gt5_league_wanted(), "the file was away while they drove, and is back");
        ok(!anew && s_judge.state() == league::Judge::DRIVING, "the race didn't start anew");
    }
    // the next race, in the same run of the game
    const long long end = utc_ms() + 5000;
    put(race("261230-2030", 7, utc_ms(), end));
    gt5_league_run(now_s() + 3);
    ok(gt5_league_wanted() && s_judge.race().laps == 7 && s_judge.state() == league::Judge::WAITING, "the next race is taken up");
    ok(slurp("league/room.xml", 20000).find("race_limit_laps value=\"7\"") != std::string::npos && slurp("league/room.xml", 20000).size() == league::kRoomFile, "with its own settings, the file as long as before");
    while (utc_ms() < end + 50) std::this_thread::sleep_for(std::chrono::milliseconds(50));
    gt5_league_run(now_s() + 20);
    ok(!gt5_league_wanted() && gt5_league_room_file().empty(), "its time is over");
    put("rubbish\r\n");
    gt5_league_run(now_s() + 40);
    ok(!gt5_league_wanted(), "a file that isn't one");
    printf("%d checks, %d wrong\n", s_n, s_bad);
    return s_bad ? 1 : 0;
}
