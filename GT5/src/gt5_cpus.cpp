// Processors this PC's check found calculating wrongly: the game keeps off them.
//
// The install's processor check (pc-check.ps1 with GT5\scripts\pc_check.py; the installer, setup and updates run it)
// gives the same small jobs to every logical processor and compares the answers. The processors that gave a different
// answer are written to .gt5\pc-check.json in the install folder, with the processor's name and how many logical
// processors it has:
//   {"bad": [0, 1], "logical": 32, "processor": "Intel(R) Core(TM) i9-14900KF", "found": "2026-12-10", "when": "..."}
// The build tools keep off them (pc-check.ps1), and so does the launcher with everything it starts. This keeps
// gt5.exe itself off them however it was started (play.bat by hand, a shortcut of its own): before main, so before
// the game's first thread, the process's processor set leaves them out, and every thread inherits it.
//
// One line in play.err when processors are left out:
//   [cpu] processors 0 and 1 gave wrong answers in this PC's processor check (2026-12-10): the game keeps off them
//         (30 of 32 in use; GT5_USE_ALL_CPUS=1 uses all of them)
// Nothing changes and nothing is written when there is no record, when it is clean or names another processor (the
// install was moved to another PC), when fewer than two processors would be left, or on a PC with more than 64
// logical processors (more than one processor group). GT5_USE_ALL_CPUS=1 uses every processor anyway, also when the
// launcher has already left some out. Windows only: the check runs only on Windows.
#ifdef _WIN32
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma comment(lib, "advapi32.lib")   // RegGetValueA (CMake's default libraries have it too)

namespace {

// The record's text (at most 64 KB), or false when there is none.
bool read_record(char* buf, size_t cap)
{
    wchar_t paths[2][MAX_PATH * 2];
    int n = 0;
    // Next to the install's GT5 folder: <install>\GT5\build\gt5.exe -> <install>\.gt5\pc-check.json
    DWORD len = GetModuleFileNameW(NULL, paths[0], MAX_PATH * 2);
    if (len > 0 && len < MAX_PATH * 2 - 32) {
        wchar_t* p = paths[0];
        for (int up = 0; up < 3; up++) {
            wchar_t* s = wcsrchr(p, L'\\');
            if (!s) { p = NULL; break; }
            *s = 0;
        }
        if (p) { wcscat(paths[0], L"\\.gt5\\pc-check.json"); n = 1; }
    }
    // The working folder is the GT5 folder when play.bat starts the game.
    wcscpy(paths[n++], L"..\\.gt5\\pc-check.json");
    for (int i = 0; i < n; i++) {
        HANDLE h = CreateFileW(paths[i], GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE) continue;
        DWORD got = 0;
        BOOL ok = ReadFile(h, buf, (DWORD)(cap - 1), &got, NULL);
        CloseHandle(h);
        if (!ok || got == 0) continue;
        buf[got] = 0;
        return true;
    }
    return false;
}

// The value after "key": in a small JSON object (no nesting is needed here), or NULL.
const char* find_value(const char* js, const char* key)
{
    char pat[40];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char* p = strstr(js, pat);
    if (!p) return NULL;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != ':') return NULL;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return p;
}

// A string value, plain characters only (the processor's name, a date); "" when it is not a string.
void read_string(const char* p, char* out, size_t cap)
{
    size_t n = 0;
    out[0] = 0;
    if (!p || *p != '"') return;
    for (p++; *p && *p != '"' && n + 1 < cap; p++) {
        if (*p == '\\' && p[1]) p++;   // \" and \\ (nothing else is expected in these)
        out[n++] = *p;
    }
    out[n] = 0;
}

void trim(char* s)
{
    size_t n = strlen(s), a = 0;
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t')) s[--n] = 0;
    while (s[a] == ' ' || s[a] == '\t') a++;
    if (a) memmove(s, s + a, n - a + 1);
}

// "0", "0 and 1", "0, 1 and 4"
void list_text(uint64_t bad, char* out, size_t cap)
{
    int ids[64], n = 0;
    for (int i = 0; i < 64; i++)
        if (bad >> i & 1) ids[n++] = i;
    size_t len = 0;
    out[0] = 0;
    for (int i = 0; i < n && len + 12 < cap; i++)
        len += snprintf(out + len, cap - len, "%s%d", i == 0 ? "" : i == n - 1 ? " and " : ", ", ids[i]);
}

int popcount64(uint64_t v)
{
    int n = 0;
    for (; v; v &= v - 1) n++;
    return n;
}

int keep_off_bad_processors()
{
    static char js[65536];
    if (!read_record(js, sizeof js)) return 0;

    // The processors that failed: "bad": [0, 1] (or a single number, as PowerShell writes a list of one).
    uint64_t bad = 0;
    const char* b = find_value(js, "bad");
    if (!b) return 0;
    if (*b == '[') {
        for (const char* p = b + 1; *p && *p != ']';) {
            if (*p >= '0' && *p <= '9') {
                long v = strtol(p, (char**)&p, 10);
                if (v >= 0 && v < 64) bad |= 1ull << v;
            } else {
                p++;
            }
        }
    } else if (*b >= '0' && *b <= '9') {
        long v = strtol(b, NULL, 10);
        if (v >= 0 && v < 64) bad |= 1ull << v;
    }
    if (!bad) return 0;

    // Only for this PC's processor, as the check saw it.
    const DWORD logical = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    const char* lv = find_value(js, "logical");
    if (logical > 64 || !lv || strtol(lv, NULL, 10) != (long)logical) return 0;
    char was[256], now[256] = "";
    read_string(find_value(js, "processor"), was, sizeof was);
    trim(was);
    DWORD sz = sizeof now;
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString",
                     RRF_RT_REG_SZ, NULL, now, &sz) == ERROR_SUCCESS) {
        trim(now);
        if (was[0] && now[0] && _stricmp(was, now) != 0) return 0;
    }

    char date[32];
    read_string(find_value(js, "found"), date, sizeof date);
    if (!date[0]) read_string(find_value(js, "when"), date, sizeof date);
    if (strlen(date) > 10) date[10] = 0;   // 2026-12-10T19:31:28 -> 2026-12-10
    char which[256];
    list_text(bad, which, sizeof which);
    const bool one = popcount64(bad) == 1;

    DWORD_PTR proc = 0, sys = 0;
    if (!GetProcessAffinityMask(GetCurrentProcess(), &proc, &sys) || !sys) return 0;
    const uint64_t all = (uint64_t)sys;
    const char* use_all = getenv("GT5_USE_ALL_CPUS");
    if (use_all && use_all[0] == '1') {
        // Every processor, also the ones the launcher left out for this start.
        if ((uint64_t)proc != all) SetProcessAffinityMask(GetCurrentProcess(), (DWORD_PTR)all);
        fprintf(stderr, "[cpu] GT5_USE_ALL_CPUS=1: the game uses every processor, also %s %s, which gave wrong answers"
                        " in this PC's processor check (%s)\n",
                one ? "processor" : "processors", which, date[0] ? date : "date unknown");
        return 1;
    }
    const uint64_t want = all & ~bad;
    if (popcount64(want) < 2) {
        fprintf(stderr, "[cpu] %s %s gave wrong answers in this PC's processor check (%s); too few would be left, so"
                        " the game uses all of them\n",
                one ? "processor" : "processors", which, date[0] ? date : "date unknown");
        return 1;
    }
    uint64_t mask = (uint64_t)proc & want;   // inside a set somebody already chose (the launcher's)
    if (!mask) mask = want;
    if (mask != (uint64_t)proc && !SetProcessAffinityMask(GetCurrentProcess(), (DWORD_PTR)mask)) {
        fprintf(stderr, "[cpu] %s %s gave wrong answers in this PC's processor check (%s), but the game could not keep"
                        " off %s (error %lu)\n",
                one ? "processor" : "processors", which, date[0] ? date : "date unknown", one ? "it" : "them",
                (unsigned long)GetLastError());
        return 1;
    }
    fprintf(stderr, "[cpu] %s %s gave wrong answers in this PC's processor check (%s): the game keeps off %s"
                    " (%d of %d in use; GT5_USE_ALL_CPUS=1 uses all of them)\n",
            one ? "processor" : "processors", which, date[0] ? date : "date unknown", one ? "it" : "them",
            popcount64(mask), popcount64(all));
    return 1;
}

// Before main: the game's threads are all made after this.
const int s_kept_off = keep_off_bad_processors();

}  // namespace
#endif
