// gt5_disccopy.cpp -- the game's second copy of itself.
//
// A PS3 reads a Blu-ray slowly, so the game writes each file it reads from the disc to the hard disk as well and reads it
// there from then on; later versions also ask at the start whether to copy the rest at once. Here the disc's files lie on a
// drive already: the copies only cost up to 8 GB and writing while you play.
//
// The game's own limit for those copies (its option "stop installation" sets it to 0) is asked for each file it opens:
// "hook:disc_copy", r5 -> the file's size and dates, answer 1 = copy it. The answer becomes 0. Copies made before are read as
// before, and the update's own files are not copies. The question at the start is left out by the mark the game sets when all
// is copied: USRDIR\installed00.dat.
//
// GT5_DISC_COPY=1: copies as on the PS3, and the question too where the mark was never made.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <filesystem>
#include <mutex>

#include "ppu_context.h"
#include "gt5_disccopy.h"

extern "C" int gt5_setting_int(const char* key, int if_unset);
extern "C" void ps3_on_loaded(void (*fn)(void));

namespace {

bool as_ps3() { static const bool v = gt5_setting_int("GT5_DISC_COPY", 0) == 1; return v; }
void marks()
{
    if (as_ps3()) return;
    const char* const root = getenv("PS3_HDD0_ROOT");   // where the port keeps the PS3's hard disk
    gt5_disccopy_mark(std::filesystem::path(root && *root ? root : "hdd0") / "game");
}
const int s_registered = (ps3_on_loaded(marks), 0);

}  // namespace

extern "C" void gt5_hook_disc_copy(ppu_context* ctx, uint64_t, uint64_t, uint64_t, uint64_t)
{
    if (!(uint32_t)ctx->gpr[3] || as_ps3()) return;
    ctx->gpr[3] = 0;
    static std::once_flag once;                         // the game's folder is there by now, also in the very first start
    std::call_once(once, [] { marks(); fprintf(stderr, "[disc-copy] the game's files are read where they are\n"); });
}
