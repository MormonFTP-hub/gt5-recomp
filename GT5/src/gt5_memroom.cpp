// gt5_memroom.cpp - the sizes of the game's two big memories (23 Dec 2026).
//
// The console had 256 MB of main memory and 256 MB of graphics memory, and the game shares out all of it: in an ordinary
// race with 12 cars 182 MB of its heap were taken and 244 of the 256 MB for graphics. When the heap is full the game waits
// for memory without an end, a freeze without a word; when graphics memory is full it goes on with address 0.
//
// THE HEAP. The game has a second, larger size of its own built in: 488 MB instead of 256, taken when the console says that it
// has more than 213 MB for games (the port always does) and a word in the executable's data is above 256 MB. So one word is
// changed before the game's code runs, and everything else is the game's own doing. Its blocks of 1 MB are made and shown to the
// graphics side when they are first needed, at the same distance from the heap's start in both places; so the graphics side
// has to accept offsets up to 488 MB (cellGcmSetIoRoom).
//
// GRAPHICS MEMORY. The game asks how much there is and hands out exactly that. It lies from 0xC0000000 on; the threads'
// stacks, which followed at 256 MB, lie elsewhere now (runtime/memory/vm_pages.h).
//
// Neither costs memory of the PC by itself: only what the game writes to is there.
//
//   GT5_HEAP_ROOM=0      the game's own 256 MB
//   GT5_GRAPHICS_MB=N    256..512; not set: 480; 0: the game's own 256
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gt5_find.h"
#include "gt5_memroom.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" void cellGcmSetIoRoom(uint32_t bytes);         // libs/video/cellGcmSys.h
extern "C" void cellGcmSetLocalSize(uint32_t bytes);

namespace {

constexpr uint32_t kOwn = 0x10000000u, kLarge = 0x1E800000u;       // 256 MB; 488 MB (0xF3FF pages of 8 KB and one)
uint32_t s_heap = kOwn, s_graphics = kOwn;

// The word: 0x10000000, one that differs, then (2.xx: after a 0) 0x01234567, 0x89ABCDEF, 0x4000.
uint32_t heap_word()
{
    const gt5_find_segs* const seg = gt5_find_segments();
    uint32_t at = 0;
    int n = 0;
    for (uint32_t a = seg->data_lo; (a = gt5_find_word(kOwn, a, seg->data_hi)) != 0; a += 4)
        for (uint32_t k = 8; k <= 12; k += 4)
            if (gt5_find_rd32(a + k) == 0x01234567u && gt5_find_rd32(a + k + 4) == 0x89ABCDEFu && gt5_find_rd32(a + k + 8) == 0x4000u) { at = a; n++; }
    uint32_t refs[4];
    return n == 1 && gt5_find_refs(at, refs, 4) >= 1 ? at : 0;
}

void set_sizes()
{
    const char* e = getenv("GT5_HEAP_ROOM");
    if (!(e && *e == '0')) {
        const uint32_t at = heap_word();
        if (at) {
            const unsigned char v[4] = {(unsigned char)(kLarge >> 24), (unsigned char)(kLarge >> 16), 0, 0};
            memcpy(vm_base + at, v, 4);
            s_heap = kLarge;
            cellGcmSetIoRoom(512u << 20);
        } else
            fprintf(stderr, "[memory] the heap's size isn't as expected in this executable: the game's own\n");
    }
    e = getenv("GT5_GRAPHICS_MB");
    int mb = e && *e ? atoi(e) : 480;
    if (mb > 0) {
        mb = mb < 256 ? 256 : mb > 512 ? 512 : mb;
        s_graphics = (uint32_t)mb << 20;
        cellGcmSetLocalSize(s_graphics);
    }
    fprintf(stderr, "[memory] room for the game: %u MB of main memory, %u MB of graphics memory (a console: 256 and 256)\n", s_heap >> 20, s_graphics >> 20);
}

const int s_registered = (ps3_on_loaded(set_sizes), 0);

}  // namespace

uint32_t gt5_memroom_heap() { return s_heap; }
uint32_t gt5_memroom_graphics() { return s_graphics; }
