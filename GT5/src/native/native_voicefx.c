/* native_voicefx.c -- a place in GT5's sound mixer job (socisynth, jD58063CD) where one voice's samples are complete: decoded,
 * pitched, at their volume and through the filters at the source, but not yet sent to the speakers. gt5_enginesound.cpp works on
 * the samples there (GT5_ENGINE_SOUND); with it off nothing is touched and one word is read.
 *
 * 0x4888 is where both ways through the voice loop (0x31D8) meet, once per playing voice and block:
 *   r81          the voice (656 bytes), in the array of 128 at r84, so its number is (r81 - r84) / 656
 *   r84 + 0x14834  where its 256 samples lie: floats in the machine's order, 16-byte lines
 * Both registers are the loop's own and are read again after this place, so they are current. Only the samples are changed:
 * no register, nothing else in the local store.
 * The same code is at 0x4880 in jCB9BD024 (2.11 and 2.17); native_ports.txt finds it. */
#include "spu_recomp.h"
#include "spu_helpers.h"

SPU_SV void gt5_jD58063CD_spu_func_00004888_orig_sv(spu_context* ctx);

extern volatile int g_gt5_engine_sound;                           /* gt5_enginesound.cpp */
void gt5_engine_sound_voice(unsigned voice, unsigned char* samples);

SPU_SV void gt5_jD58063CD_spu_func_00004888_sv(spu_context* ctx)
{
    if (__builtin_expect(g_gt5_engine_sound != 0, 0)) {
        const uint32_t work = ctx->gpr[84]._u32[0] & SPU_LS_MASK, off = (ctx->gpr[81]._u32[0] & SPU_LS_MASK) - work;
        const uint32_t at = work + 0x14834u;
        if (off < 128u * 656u && off % 656u == 0 && at + 4u <= SPU_LS_MASK + 1u) {
            const uint8_t* p = ctx->ls + at;
            const uint32_t buf = ((uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]) & SPU_LS_MASK;
            if (!(buf & 15u) && buf + 1024u <= SPU_LS_MASK + 1u) gt5_engine_sound_voice(off / 656u, ctx->ls + buf);
        }
    }
    __attribute__((musttail)) return gt5_jD58063CD_spu_func_00004888_orig_sv(ctx);
}
