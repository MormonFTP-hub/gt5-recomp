// gt5_stillpicture.cpp - the 3D picture stands still: GT5's own half-pixel shift is left out.
//
// On a PS3 GT5 moves the whole 3D picture by half of one of its own pixels across and half a line down in every other
// picture ("TemporalAA" in its settings), so that a television and the eye blend two pictures into a smoother one. It does
// so whenever the last 60 pictures each took less than 17.5 ms, in a race as well as in a paused one, and stops as soon as
// one takes longer. On a PC this is a picture that trembles 30 times a second: by half a pixel at 720p, by a pixel and a
// half at 4K, where the game's pixel is three of the screen's. A photo put together from several pictures gets doubled
// edges, and DLSS, FSR and XeSS, which move the picture by amounts of their own, get one that has moved already.
//
// Here the count of quick pictures is put back to 0 before it can reach 60: the game itself then leaves the picture where
// it is. Its sharpening, which goes by the same setting, stays as it was. The count is found by the code around it; where
// that isn't as expected nothing changes (one [still-picture] line says so). GT5_PICTURE_SHIFT=1: as on a PS3.
#include <stdint.h>
#include <stdio.h>

#include "gt5_find.h"
#include "gt5_stillpicture.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" double gt5_setting_float(const char* key, double if_unset);
extern "C" volatile unsigned g_gt5_settings_gen;

namespace {

uint32_t s_count;   // the game's count of quick pictures in a row, 0 = not found

void loaded()
{
    s_count = gt5_stillpicture_find();
    if (!s_count) fprintf(stderr, "[still-picture] this game version's count wasn't found: every other picture is shifted\n");
}

const int s_loaded = (ps3_on_loaded(loaded), 0);

}  // namespace

// The address of the count:
//   addi r9,r9,1 / cmpwi cr7,r9,59 / stw r9,0x1A8(rX) / bgt cr7 / b
// with rX from the table of pointers (1.00, 2.01: lwz r10,D(r2), three words before) or by its address (2.11, 2.17:
// lis r11 / addi r11,r11, the same place). The table is the one with 0.0175 where the code loads that from.
uint32_t gt5_stillpicture_find(void)
{
    static const uint32_t k[5] = {0x39290001, 0x2F89003B, 0x912001A8, 0x419D0000, 0x48000000};
    static const uint32_t m[5] = {~0u, ~0u, 0xFFE0FFFF, 0xFFFF0003, 0xFC000003};
    uint32_t at[2];
    if (gt5_find_pattern_all(k, m, 5, at, 2) != 1) return 0;
    const uint32_t i = at[0], x = gt5_find_rd32(i + 8) >> 16 & 31;
    const uint32_t a = gt5_find_rd32(i - 12), b = gt5_find_rd32(i - 8), c = gt5_find_rd32(i - 4);
    const gt5_find_segs* seg = gt5_find_segments();
    uint32_t base = 0;
    if (a >> 16 == (0x3C00u | x << 5) && b >> 16 == (0x3800u | x << 5 | x) && c == (0x812001A8u | x << 16)) {
        base = (a << 16) + (uint32_t)(int32_t)(int16_t)b;
    } else if (b >> 16 == (0x8002u | x << 5) && c == (0x812001A8u | x << 16)) {
        uint32_t f = 0;   // lfs f12,D(r2): 0.0175
        for (uint32_t p = i - 16; p > i - 64 && !f; p -= 4) if (gt5_find_rd32(p) >> 16 == 0xC182u) f = gt5_find_rd32(p);
        uint32_t toc[64];
        int n = f ? gt5_find_tocs(toc, 64) : 0;
        if (n > 64) n = 64;
        for (int t = 0; t < n; t++) {
            if (gt5_find_rd32(toc[t] + (uint32_t)(int32_t)(int16_t)f) != 0x3C8F5C29u) continue;
            const uint32_t v = gt5_find_rd32(toc[t] + (uint32_t)(int32_t)(int16_t)b);
            if (base && v != base) return 0;
            base = v;
        }
    }
    const uint32_t ea = base + 0x1A8;
    return base && !(ea & 3) && ea >= seg->data_lo && ea < 0x02000000 ? ea : 0;
}

// Once a refresh of the screen (gt5_ticks.cpp): the count needs 60 pictures.
extern "C" void gt5_stillpicture_pass(void)
{
    static unsigned gen = ~0u;
    static bool on;
    if (gen != g_gt5_settings_gen) {
        gen = g_gt5_settings_gen;
        const bool now = s_count && gt5_setting_float("GT5_PICTURE_SHIFT", 0.0) == 0.0;
        if (now != on && s_count)
            fprintf(stderr, "[still-picture] %s\n", now ? "the 3D picture stands still" : "every other picture is shifted, as on a PS3");
        on = now;
    }
    if (on) *(volatile uint32_t*)(vm_base + s_count) = 0;
}
