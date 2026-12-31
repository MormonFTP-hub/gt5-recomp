// test_convert.cpp - the queue and the Python runner of src/gt5_convert.h: one after the other, in order, also what comes later.
// Build: clang++ -std=c++20 -I../src test_convert.cpp   test_convert <python> <empty folder>   Exit 0 = all right.
#include <stdio.h>

#include <atomic>
#include <chrono>
#include <fstream>
#include <iterator>

#include "gt5_convert.h"

static int s_bad;
static void ok(bool good, const char* what) { printf("  %s %s\n", good ? "ok   " : "WRONG", what); s_bad += !good; }
static void nap(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

int main(int argc, char** argv)
{
    static std::mutex mu;
    static std::string order;
    static std::atomic<int> now, most, done;
    const auto job = [](char c) {
        return [c] {
            const int n = ++now;
            if (n > most) most = n;
            nap(20);
            { std::lock_guard<std::mutex> l(mu); order += c; }
            now--;
            done++;
        };
    };
    const auto wait = [](int n) { for (int i = 0; i < 500 && done < n; i++) nap(10); return done == n; };
    for (char c = 'a'; c <= 'e'; c++) gt5convert::add(job(c));
    ok(wait(5) && order == "abcde", "five in their order");
    nap(100);
    gt5convert::add(job('f'));
    ok(wait(6) && order == "abcdef", "one more after a pause");
    gt5convert::add([job] { gt5convert::add(job('h')); job('g')(); });
    ok(wait(8) && order == "abcdefgh", "one that asks for another");
    std::vector<std::thread> all;
    for (int t = 0; t < 4; t++) all.emplace_back([job] { for (int i = 0; i < 5; i++) gt5convert::add(job('x')); });
    for (auto& t : all) t.join();
    ok(wait(28), "twenty from four threads");
    ok(most == 1, "never two at once");
    if (argc > 2) {
        const std::filesystem::path py = argv[1], dir = argv[2], said = dir / "said.txt", script = dir / "a script.py";
        const auto text = [&] { std::ifstream f(said); return std::string(std::istreambuf_iterator<char>(f), {}); };
        const auto run = [&](const char* s) { std::ofstream(script) << s; return gt5convert::python({py, "-B", "-E", "-X", "utf8", script, "one", "two words"}, said); };
        ok(run("import sys\nprint(sys.argv[1:])\n") == 0 && text().find("['one', 'two words']") == 0, "its arguments and its words");
        ok(run("import sys\nprint('no')\nsys.exit(1)\n") == 1 && text().find("no") == 0, "its exit code");
        ok(run("import os\nos.abort()\n") == gt5convert::kBroke, "one that breaks off");
#ifdef _WIN32
        ok(run("import ctypes,sys\nk=ctypes.windll.kernel32\nk.GetCurrentProcess.restype=ctypes.c_void_p\nk.GetPriorityClass.argtypes=[ctypes.c_void_p]\n"
               "sys.exit(0 if k.GetPriorityClass(k.GetCurrentProcess())==0x40 and not k.GetConsoleWindow() else 3)\n") == 0, "after everything else on the PC, no window");
#endif
        ok(gt5convert::python({dir / "nothing.exe"}, said) == -1, "a Python that isn't there");
        std::error_code ec;
        std::filesystem::remove(script, ec);
        std::filesystem::remove(said, ec);
    }
    printf(s_bad ? "%d WRONG\n" : "all right\n", s_bad);
    return s_bad != 0;
}
