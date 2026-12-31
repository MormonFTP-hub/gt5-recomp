// test_disccopy.cpp -- gt5_disccopy.cpp: the answer to "copy this file?", and the mark in the game's folder.
//     g++ -std=c++20 -I GT5/src -I <runtime>/runtime -I <runtime>/runtime/ppu GT5/linux/test_disccopy.cpp GT5/src/gt5_disccopy.cpp
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#include "ppu_context.h"
#include "gt5_disccopy.h"

static void (*g_loaded)(void);
static int g_as_ps3;
extern "C" void ps3_on_loaded(void (*fn)(void)) { g_loaded = fn; }
extern "C" int gt5_setting_int(const char*, int d) { return g_as_ps3 ? 1 : d; }
extern "C" void gt5_hook_disc_copy(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t);

static int bad;
static void check(bool ok, const char* what) { printf("[%s] %s\n", ok ? "PASS" : "FAIL", what); bad += !ok; }
static std::string text(const std::filesystem::path& p)
{
    char b[64] = {};
    if (FILE* f = fopen(p.string().c_str(), "rb")) { b[fread(b, 1, sizeof b - 1, f)] = 0; fclose(f); }
    return b;
}

int main(int argc, char**)
{
    namespace fs = std::filesystem;
    g_as_ps3 = argc > 1;                         // any argument: as on the PS3
    const fs::path root = "test_disccopy", usr = root / "game" / "BCES00569" / "USRDIR", mine = root / "game" / "BCUS98114" / "USRDIR";
    fs::remove_all(root);
#ifdef _WIN32
    _putenv_s("PS3_HDD0_ROOT", "test_disccopy");
#else
    setenv("PS3_HDD0_ROOT", "test_disccopy", 1);
#endif
    static ppu_context ctx;
    g_loaded();
    check(!fs::exists(root), "no game folder yet: none is made");
    fs::create_directories(usr);
    fs::create_directories(mine);
    fs::create_directories(root / "game" / "OTHER");
    if (FILE* f = fopen((mine / "installed00.dat").string().c_str(), "wb")) { fputs("by the game", f); fclose(f); }
    ctx.gpr[3] = 0;
    gt5_hook_disc_copy(&ctx, 0, 0, 0, 0);
    check(ctx.gpr[3] == 0 && !fs::exists(usr / "installed00.dat"), "the game says no itself: nothing happens");
    ctx.gpr[3] = 1;
    gt5_hook_disc_copy(&ctx, 0, 0, 0, 0);
    if (g_as_ps3) {
        check(ctx.gpr[3] == 1 && !fs::exists(usr / "installed00.dat"), "as on the PS3: the game's answer stands, no mark");
    } else {
        check(ctx.gpr[3] == 0, "a file isn't copied");
        check(text(usr / "installed00.dat") == "INSTALLED" && fs::is_directory(usr / "PDIPFS"), "the mark and the folder are there");
        check(text(mine / "installed00.dat") == "by the game", "a mark that is there stays as it is");
        check(!fs::exists(root / "game" / "OTHER" / "USRDIR"), "a folder without the game's data is left alone");
    }
    fs::remove_all(root);
    printf("disccopy: %d failed\n", bad);
    return bad != 0;
}
