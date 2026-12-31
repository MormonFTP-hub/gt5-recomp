// gt5_convert.h - what is made out of a player's files while the game runs: cars of their own (gt5_owncar.cpp), open roofs (gt5_openroof.cpp).
//
// A script of GT5\scripts does it, with the install's own Python: without a window, after everything else on the PC, and it ends with the
// game. Everything stands in one queue, so there is never more than one of them, whoever asks.
#pragma once
#include <deque>
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif !defined(__ANDROID__)
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;
#endif

namespace gt5convert {

inline bool read_file(const std::filesystem::path& p, std::vector<uint8_t>* o)
{
#ifdef _WIN32
    FILE* const f = _wfopen(p.c_str(), L"rb");
#else
    FILE* const f = fopen(p.c_str(), "rb");
#endif
    if (!f) return false;
    o->clear();
    uint8_t b[16384];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) o->insert(o->end(), b, b + n);
    const bool ok = !ferror(f);
    fclose(f);
    return ok;
}
inline std::string text_of(const std::filesystem::path& p) { std::vector<uint8_t> b; return read_file(p, &b) ? std::string(b.begin(), b.end()) : ""; }

inline bool write_whole(const std::filesystem::path& p, const void* d, size_t n)     // there in one piece or not at all
{
    std::error_code ec;
    std::filesystem::path t = p;
    t += ".new";
    std::filesystem::create_directories(p.parent_path(), ec);
    ec.clear();
#ifdef _WIN32
    FILE* const f = _wfopen(t.c_str(), L"wb");
#else
    FILE* const f = fopen(t.c_str(), "wb");
#endif
    bool ok = f && fwrite(d, 1, n, f) == n;
    if (f) ok = fclose(f) == 0 && ok;                            // a full disk may show only here
    if (ok) std::filesystem::rename(t, p, ec);
    return ok && !ec;
}

// Of what something was made: the same again only when this is the same.
inline std::string stamp_of(const std::vector<uint8_t>& b, const std::string& more)
{
    uint64_t h = 0xcbf29ce484222325ULL;
    for (uint8_t c : b) h = (h ^ c) * 0x100000001b3ULL;
    char t[64];
    snprintf(t, sizeof t, "%016llx %zu ", (unsigned long long)h, b.size());
    return t + more;
}

// The install's own Python.
inline std::filesystem::path python_path()
{
#ifdef _WIN32
    return "../venv/Scripts/python.exe";
#else
    std::error_code ec;
    const std::filesystem::path venv = "../venv/bin/python3";
    return std::filesystem::exists(venv, ec) ? venv : std::filesystem::path("python3");
#endif
}

// The install's own Python, without a window and after everything else on the PC; what it says goes to said. Its exit code; -1: it didn't start,
// kLate: it was ended after so many minutes, kBroke: it broke off. It ends with the game (Linux: after those minutes).
inline const int kLate = 124, kBroke = 125;
// The scripts' own: no memory, no room, a file that can't be read now. Nothing is wrong with what they were given, so the next start tries again.
inline const int kLater = 75;
inline bool for_good(int r) { return r > 0 && r != kLater && r != kBroke; }
inline int python(const std::vector<std::filesystem::path>& args, const std::filesystem::path& said, unsigned minutes = 10)
{
#ifdef _WIN32
    std::wstring line;
    for (const auto& a : args) {                                  // no folder's name has a quote in it, and none of these ends in a backslash
        line += (line.empty() ? L"\"" : L" \"") + a.wstring() + L"\"";
    }
    SECURITY_ATTRIBUTES sa = {sizeof sa, nullptr, TRUE};
    const HANDLE out = CreateFileW(said.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, nullptr);
    if (out == INVALID_HANDLE_VALUE) return -1;
    STARTUPINFOEXW si = {};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdOutput = si.StartupInfo.hStdError = out;
    SIZE_T n = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &n);
    std::vector<uint8_t> room(n);
    si.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)room.data();
    HANDLE only = out;                                            // and no other handle of the game's
    PROCESS_INFORMATION pi = {};
    DWORD code = (DWORD)-1;
    if (InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &n)) {
        if (UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &only, sizeof only, nullptr, nullptr) &&
            CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | IDLE_PRIORITY_CLASS | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &si.StartupInfo, &pi)) {
            const HANDLE job = CreateJobObjectW(nullptr, nullptr);          // closed with the game, and everything in it ends
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION li = {};
            li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            if (job && SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof li)) AssignProcessToJobObject(job, pi.hProcess);
            ResumeThread(pi.hThread);
            if (WaitForSingleObject(pi.hProcess, minutes * 60000) == WAIT_OBJECT_0) {
                GetExitCodeProcess(pi.hProcess, &code);
                if (code > 255) code = kBroke;
            } else {
                TerminateProcess(pi.hProcess, kLate);
                code = kLate;
            }
            if (job) CloseHandle(job);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        }
        DeleteProcThreadAttributeList(si.lpAttributeList);
    }
    CloseHandle(out);
    return (int)code;
#elif defined(__ANDROID__)
    (void)args; (void)said; (void)minutes;
    return -1;
#else
    std::vector<std::string> text{"timeout", std::to_string(minutes * 60), "nice", "-n", "19"};
    for (const auto& a : args) text.push_back(a.string());
    std::vector<char*> v;
    for (std::string& t : text) v.push_back(t.data());
    v.push_back(nullptr);
    posix_spawn_file_actions_t to;
    posix_spawn_file_actions_init(&to);
    posix_spawn_file_actions_addopen(&to, 1, said.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    posix_spawn_file_actions_adddup2(&to, 1, 2);
    pid_t pid = 0;
    int st = 0;
    const bool ok = posix_spawnp(&pid, "timeout", &to, nullptr, v.data(), environ) == 0 && waitpid(pid, &st, 0) == pid;
    posix_spawn_file_actions_destroy(&to);
    return !ok || (WIFEXITED(st) && WEXITSTATUS(st) >= 126 && WEXITSTATUS(st) <= 127) ? -1 : !WIFEXITED(st) || WEXITSTATUS(st) > 127 ? kBroke : WEXITSTATUS(st);
#endif
}

// Done one after the other, in the order it came, on a thread that is there while there is something to do.
inline void add(std::function<void()> job)
{
    struct Queue { std::mutex mu; std::deque<std::function<void()>> jobs; bool busy = false; };
    static Queue& q = *new Queue;                                 // never taken down: the thread may still be at work when the game ends
    std::lock_guard<std::mutex> lk(q.mu);
    q.jobs.push_back(std::move(job));
    if (q.busy) return;
    q.busy = true;
    std::thread([] {
        for (;;) {
            std::function<void()> next;
            {
                std::lock_guard<std::mutex> l(q.mu);
                if (q.jobs.empty()) { q.busy = false; return; }
                next = std::move(q.jobs.front());
                q.jobs.pop_front();
            }
            next();
        }
    }).detach();
}

}  // namespace gt5convert
