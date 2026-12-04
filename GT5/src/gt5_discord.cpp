// Discord Rich Presence: the game on the player's own Discord profile ("Playing ...", with what they are doing).
//
// GT5_DISCORD_APP   the application id (digits) of a Discord application: the player's own, made at
//                   discord.com/developers/applications (its name is what Discord shows after "Playing").
//                   unset = off: nothing here runs and no pipe is opened
// GT5_DISCORD_PIPE  test switch: the one pipe to talk to, in place of Discord's own (discord_test.cpp)
//
// How it works: the Discord program on this PC listens on a named pipe, \\.\pipe\discord-ipc-0 (up to -9 when
// more than one is running). A message there is two little-endian 32-bit numbers, an opcode and a length,
// and then that many bytes of JSON. Opcode 0 is the greeting ({"v":1,"client_id":"..."}), which Discord
// answers with a READY message in opcode 1; opcode 1 carries commands (SET_ACTIVITY here) and their
// answers; 2 is "closing" with the reason, 3 a ping that wants the same bytes back in opcode 4. Nothing
// goes over the network from here: Discord itself passes the activity on, as it does for any game.
//
// What is shown: the time since the game started, and, while the player drives and the car's data can be read
// (gt5_telemetry.cpp), "On track" with the lap and the position. Everywhere else (menus, replays, B-Spec) only
// the game and the time: the car's data doesn't tell those apart. Asking for this switches the reading of the
// car's data on, as the pedal display does.
//
// A thread does all of it and looks at the car's data about once a second; the activity is sent when it
// changes, and not more often than every 15 seconds (Discord takes five changes in twenty seconds at most).
// With Discord closed it looks for the pipe again every 15 seconds. When the game ends the pipe closes with
// it and Discord takes the activity away by itself.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <atomic>
#include <chrono>
#include <string>
#include <thread>

#include "gt5_telemetry.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

// What Discord shows: two short lines. An empty line is left out.
struct Activity {
    std::string details, state;
    bool operator==(const Activity& o) const { return details == o.details && state == o.state; }
};

// The two lines for the car's data as it is now. driving: gt5_car_state_read gave a state this moment.
Activity describe(bool driving, const Gt5CarState& st)
{
    Activity a;
    if (!driving) return a;                            // menus, replays, B-Spec: only the game's name and the time
    a.details = "On track";
    char b[96];
    if ((st.valid & GT5T_LAP) && st.finished) {
        a.state = "Finished";
    } else if ((st.valid & GT5T_LAP) && st.lap > 0) {
        if ((st.valid & GT5T_LAPS_TOTAL) && st.laps_total > 0 && st.lap <= st.laps_total)
            snprintf(b, sizeof b, "Lap %d of %d", (int)st.lap, (int)st.laps_total);
        else
            snprintf(b, sizeof b, "Lap %d", (int)st.lap);
        a.state = b;
    }
    if ((st.valid & GT5T_POSITION) && st.cars > 1 && st.position >= 1 && st.position <= st.cars) {
        snprintf(b, sizeof b, "%sPosition %d of %d", a.state.empty() ? "" : ", ", (int)st.position, (int)st.cars);
        a.state += b;
    }
    return a;
}

std::string json_text(const std::string& s)
{
    std::string o = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') {
            o += '\\';
            o += (char)c;
        } else if (c < 0x20) {
            char b[8];
            snprintf(b, sizeof b, "\\u%04x", c);
            o += b;
        } else {
            o += (char)c;
        }
    }
    return o + "\"";
}

// The SET_ACTIVITY command. start: when the game started, seconds since 1970 (Discord counts up from it).
std::string activity_json(const Activity& a, unsigned long pid, long long start, unsigned nonce)
{
    std::string j = "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":" + std::to_string(pid) + ",\"activity\":{";
    if (!a.details.empty()) j += "\"details\":" + json_text(a.details) + ",";
    if (a.state.size() >= 2) j += "\"state\":" + json_text(a.state) + ",";
    j += "\"timestamps\":{\"start\":" + std::to_string(start) + "},";
    j += "\"assets\":{\"large_image\":\"gt5\",\"large_text\":\"Gran Turismo 5\"}}},";
    j += "\"nonce\":\"" + std::to_string(nonce) + "\"}";
    return j;
}

// An application id is a number of 15 to 22 digits.
bool id_ok(const char* s)
{
    size_t n = 0;
    for (; s[n]; n++)
        if (s[n] < '0' || s[n] > '9') return false;
    return n >= 15 && n <= 22;
}

// The number after "code": in a closing message (4000 = the application id isn't one Discord knows).
int close_code(const std::string& j)
{
    size_t p = j.find("\"code\"");
    if (p == std::string::npos) return 0;
    p = j.find(':', p);
    if (p == std::string::npos) return 0;
    return atoi(j.c_str() + p + 1);
}

int s_retry_ms = 15000;     // between looks for Discord's pipe
int s_gap_ms = 15000;       // the least time between two activities sent
int s_poll_ms = 1000;       // between looks at the car's data
std::atomic<bool> s_started{false};
std::atomic<int> s_sent{0};             // activities sent so far (the test reads it)
std::atomic<bool> s_gave_up{false};     // Discord turned the application id down: no more tries

#ifdef _WIN32

int64_t ms_now()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

struct Pipe {
    HANDLE h = INVALID_HANDLE_VALUE;
    bool is_open() const { return h != INVALID_HANDLE_VALUE; }
    void close()
    {
        if (is_open()) CloseHandle(h);
        h = INVALID_HANDLE_VALUE;
    }
    bool open(const char* name)
    {
        close();
        h = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        return is_open();
    }
    bool put(const void* p, size_t n)
    {
        const char* c = (const char*)p;
        while (n) {
            DWORD done = 0;
            if (!WriteFile(h, c, (DWORD)n, &done, nullptr) || !done) return false;
            c += done;
            n -= done;
        }
        return true;
    }
    bool send(uint32_t op, const std::string& json)
    {
        // One write for the whole message: Discord reads the pipe message by message.
        std::string m(8, '\0');
        const uint32_t len = (uint32_t)json.size();
        for (int i = 0; i < 4; i++) {
            m[i] = (char)(op >> (8 * i));
            m[4 + i] = (char)(len >> (8 * i));
        }
        m += json;
        if (put(m.data(), m.size())) return true;
        close();
        return false;
    }
    // Bytes waiting to be read; -1 = the other end is gone.
    long waiting()
    {
        DWORD n = 0;
        if (!PeekNamedPipe(h, nullptr, 0, nullptr, &n, nullptr)) return -1;
        return (long)n;
    }
    bool get(void* p, size_t n, int timeout_ms)
    {
        char* c = (char*)p;
        const int64_t until = ms_now() + timeout_ms;
        while (n) {
            const long w = waiting();
            if (w < 0) return false;
            if (w == 0) {
                if (ms_now() >= until) return false;
                Sleep(20);
                continue;
            }
            DWORD done = 0;
            const DWORD ask = (DWORD)((size_t)w < n ? (size_t)w : n);
            if (!ReadFile(h, c, ask, &done, nullptr) || !done) return false;
            c += done;
            n -= done;
        }
        return true;
    }
    // One message. 1 = read, 0 = nothing there yet (only with wait_ms 0), -1 = the pipe is gone or what came
    // is not a message (the pipe is closed then).
    int recv(uint32_t* op, std::string* json, int wait_ms)
    {
        if (wait_ms == 0) {
            const long w = waiting();
            if (w < 0) {
                close();
                return -1;
            }
            if (w == 0) return 0;
        }
        unsigned char hd[8];
        if (!get(hd, 8, wait_ms > 0 ? wait_ms : 2000)) {
            close();
            return -1;
        }
        *op = hd[0] | hd[1] << 8 | hd[2] << 16 | (uint32_t)hd[3] << 24;
        const uint32_t len = hd[4] | hd[5] << 8 | hd[6] << 16 | (uint32_t)hd[7] << 24;
        if (len > 256 * 1024) {
            close();
            return -1;
        }
        json->assign(len, '\0');
        if (len && !get(&(*json)[0], len, 2000)) {
            close();
            return -1;
        }
        return 1;
    }
};

// Finds Discord's pipe and greets it. true = Discord answered READY.
bool connect(Pipe& pipe, const char* app, const char* only_pipe)
{
    for (int i = 0; i < 10; i++) {
        char name[128];
        if (only_pipe) snprintf(name, sizeof name, "%s", only_pipe);
        else snprintf(name, sizeof name, "\\\\.\\pipe\\discord-ipc-%d", i);
        if (pipe.open(name)) {
            uint32_t op = 0;
            std::string j;
            if (pipe.send(0, std::string("{\"v\":1,\"client_id\":\"") + app + "\"}") && pipe.recv(&op, &j, 5000) == 1) {
                if (op == 1 && j.find("READY") != std::string::npos) return true;
                if (op == 2 && close_code(j) == 4000) {
                    fprintf(stderr, "[discord] Discord doesn't know the application id in GT5_DISCORD_APP: nothing is shown\n");
                    s_gave_up.store(true);
                    pipe.close();
                    return false;
                }
            }
            pipe.close();
        }
        if (only_pipe) break;
    }
    return false;
}

void worker(std::string app, std::string only_pipe)
{
    const long long started = (long long)time(nullptr);
    const unsigned long pid = GetCurrentProcessId();
    Pipe pipe;
    Activity sent;
    bool have_sent = false, said = false;
    int64_t sent_ms = 0, tried_ms = 0;
    unsigned nonce = 0;
    for (;;) {
        if (s_gave_up.load()) return;
        if (!pipe.is_open()) {
            const int64_t now = ms_now();
            if (tried_ms && now - tried_ms < s_retry_ms) {
                Sleep(s_poll_ms < 250 ? s_poll_ms : 250);
                continue;
            }
            tried_ms = now ? now : 1;
            if (!connect(pipe, app.c_str(), only_pipe.empty() ? nullptr : only_pipe.c_str())) continue;
            if (!said) {
                said = true;
                fprintf(stderr, "[discord] connected: the game shows on your Discord profile\n");
            }
            have_sent = false;                          // a new Discord knows nothing of the last activity
        }
        // What Discord sent meanwhile: answers (not needed), pings, or that it is closing.
        for (;;) {
            uint32_t op = 0;
            std::string j;
            const int r = pipe.recv(&op, &j, 0);
            if (r <= 0) break;
            if (op == 3) pipe.send(4, j);
            else if (op == 2) pipe.close();
            if (!pipe.is_open()) break;
        }
        if (!pipe.is_open()) continue;
        Gt5CarState st;
        memset(&st, 0, sizeof st);
        const bool driving = gt5_telemetry_found() != 0 && gt5_car_state_read(&st) != 0;
        const Activity a = describe(driving, st);
        const int64_t now = ms_now();
        if (!have_sent || (!(a == sent) && now - sent_ms >= s_gap_ms)) {
            if (pipe.send(1, activity_json(a, pid, started, ++nonce))) {
                sent = a;
                have_sent = true;
                sent_ms = now;
                s_sent.fetch_add(1);
            }
        }
        Sleep(s_poll_ms);
    }
}

#endif  // _WIN32

}  // namespace

// 1: GT5_DISCORD_APP names an application id (gt5_telemetry.cpp asks, to switch the car's data on).
extern "C" int gt5_discord_wanted(void)
{
    const char* app = getenv("GT5_DISCORD_APP");
    return app && *app && id_ok(app) ? 1 : 0;
}

// Once, when the game is loaded (gt5_cockpit.cpp's start-up hook, after gt5_telemetry_start).
extern "C" void gt5_discord_start(void)
{
    const char* app = getenv("GT5_DISCORD_APP");
    if (!app || !*app) return;
    if (!id_ok(app)) {
        fprintf(stderr, "[discord] GT5_DISCORD_APP isn't an application id (15 to 22 digits): off\n");
        return;
    }
#ifdef _WIN32
    if (s_started.exchange(true)) return;
    const char* test = getenv("GT5_DISCORD_PIPE");
    fprintf(stderr, "[discord] on: looking for Discord on this PC\n");
    std::thread(worker, std::string(app), std::string(test ? test : "")).detach();
#else
    fprintf(stderr, "[discord] GT5_DISCORD_APP: only on Windows for now\n");
#endif
}
