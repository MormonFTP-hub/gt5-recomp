/* The job manager of GT5's job lists (j75BFE68A, the same program in every version of the game), its claim: "which job is next?" (0x23A8,
 * the loop's head at 0x23BC; r52 the list's header, r54 twice the SPU's number, r6 the way back). For the car jobs' list the port is asked
 * first (src/gt5_carahead.cpp): it can take a car job from behind a wait that is still closed. Without an answer, and for every other
 * list, the program's own claim goes on, from its start: nothing was changed for it but its note of the last entries it read (0x14A0 = 0:
 * read them anew). GT5_CAR_AHEAD=0: one test and the lifted function. */
#include "spu_recomp.h"
#include "spu_helpers.h"
#include "spu_context.h"
#ifndef NATIVE_HOOKED
#  error "this file defines the lifted function's own name: build it with -DNATIVE_HOOKED (natives.txt: hooked)"
#endif

SPU_SV void gt5_j75BFE68A_spu_func_000023BC_orig_sv(spu_context* ctx);
extern int gt5_car_claim(spu_context* ctx);              /* 1: r3, r4, r5 are what the claim leaves */

SPU_SV void gt5_j75BFE68A_spu_func_000023BC_sv(spu_context* ctx)
{
    if ((g_spu_ls_rdiag | g_spu_ls_wdiag) == 0 && gt5_car_claim(ctx)) SPU_RET_REG(ctx, 6);
    __attribute__((musttail)) return gt5_j75BFE68A_spu_func_000023BC_orig_sv(ctx);
}
