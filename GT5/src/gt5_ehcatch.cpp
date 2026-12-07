// The guest's own script-exception catches, delivered (wants1207 ttcrash, fixes1207 ttcrash2).
//
// What happens [V = read in the code, I = inferred]:
//   The script VM (PDISTD) reports a fatal script error by throwing a C++ exception: the VM error
//   helper (2.11 0x009C3048, called e.g. by "nil object cannot be used as %s." 0x009C2D6C) builds the
//   message and calls __cxa_throw (2.11 0x00BE9C90) with an HException (typeinfo "10HException", which
//   derives from "7HObject"). __cxa_throw builds the exception header and calls the raise function
//   (2.11 0x00BE414C); on a PS3 the raise finds hThread::execute's catch clauses around its interpreter
//   call (2.11 0x009DAC90, .gcc_except_table: catch HObject [selector 4], PDISTD::Exception* [3],
//   std::exception [2], ... [1]; landing pad 0x009DAC9C) and the catch takes the exception out of the
//   header (0x00BE8A64), injects it into the VM (0x009D50DC), ends the catch (0x00BE8964), finalizes
//   the run (0x009D9020) and hands a result code to the caller. In the recompiled build no guest catch
//   can be landed (no unwinder; the same wall as gt5_longjmp.cpp and the Array(-1) guard in
//   gt5_arrayguard.cpp): the raise returns "no handler", __cxa_throw calls terminate
//   (2.11 0x00BE9D08 -> 0x00BBF3BC -> 0x00BBF438 -> abort 0x00BCB9B0) and the game exits with
//   "[exit-chain] code=0x1". The players' traces of 7 Dec 2026 (JohnnyGusta, Arcade Time Trial with the
//   One Make Race box checked, after the array guard) walk exactly this: script thread -> nested script
//   run -> attribute eval (m_attribute_eval.cpp) -> "nil object cannot be used as HObject" -> VM error
//   helper -> raise -> terminate -> abort. [V: the 2.11 disassembly and the three play.err.txt GSTACK
//   walks; the r5=0x0171E6D8 in the dump is the raise caller's third argument, which the 2.11 throw
//   site 0x009C3404 loads from opd 0x0171E6D8.]
//
// What this does -- the narrow guest catch of wants1207\ttcrash\REPORT.md design A:
//   wrap:ehcatch_arm on hThread::execute (the script VM thread's execute, 2.11 0x009DA95C). Its pre hook
//   ARMS the run: it takes a host setjmp in its own frame, records the entry state (every guest register,
//   the entry sp and the hThread object, the runtime's indirect-call counters), and then runs the
//   function itself through the runtime registry (ps3_indirect_call_to) so the whole guest call chain
//   lives inside the armed frame. The re-entered pre hook recognises itself (the top entry is in its body
//   and the sp is the entry sp) and lets the wrapper run the body. When the function returns normally the
//   entry is popped and the hook answers 1 (the wrapper's own call of the body is skipped -- the body
//   already ran). If the registry cannot find the function nothing ran: the entry is popped and the hook
//   answers 0, so the wrapper runs the body unarmed (today's behaviour).
//   wrap:ehcatch_throw on the raise function (__cxa_throw's 0x00BE414C; wrapped there and not at
//   __cxa_throw itself because the header the delivery reads is built by __cxa_throw just before the
//   call, and because a delivery's longjmp discards the __cxa_throw frame, so its terminate fall-through
//   never runs). Its pre hook, on a thread with armed runs, walks them innermost first and for the first
//   one suspended at the caught interpreter call (the saved-lr word below the run's frame == 0x009DAC94)
//   computes the catch selector from the thrown type's name chain (HException -> HObject -> selector 4,
//   the only one this version delivers; the others are logged and left to the game's own path) and
//   performs what the landing pad does, by calling the game's own functions through the registry:
//   get-exc(header) (0x00BE8A64), the VM injection inject(obj, exc, 0) (0x009D50DC), end_catch
//   (0x00BE8964) and the finalize (0x009D9020), then mirrors the landing pad's tail (the output word,
//   the two releases and the waiter-slot exchange, read from the suspended run's register save area) and
//   restores the armed entry's guest state with the injection's result code in r3. A host longjmp then
//   returns into the armed pre hook, which answers 1: hThread::execute "returns" to the script pump with
//   that result exactly as the game's own catch would, and the script VM carries on (the injected
//   exception is on the hThread's list for the VM to handle at its next step, as on a PS3). If the
//   injection is not taken the scan continues to the next outer run -- what the landing pad's rethrow
//   would do. If nothing takes it the hook answers 0 and the game ends as before (what a real PS3 does
//   with no matching catch).
//
//   Only selector 4 (the HObject family -- every script VM fatal error, and the Time Trial one) is
//   delivered in this version; selectors 2/3/1 (std::exception, PDISTD::Exception*, ...) print the game's
//   own "exception caught" message inside the landing pad and inject a different value, which is left to
//   a later iteration. They are logged, not delivered. __cxa_rethrow (the VM error helper's other path)
//   is not wrapped in this version either.
//
//   Guest longjmps (gt5_longjmp.cpp) that jump out of an armed run without popping it are covered by the
//   suspended-call check: a stale entry's saved-lr word will not be the caught interpreter call's.
//   The runtime's indirect-call counters (#59) are kept with the entry and put back before the longjmp.
//
// Log [one line when the first run is armed, then the first deliveries, capped]:
//   [ehcatch] on: ...
//   [ehcatch] delivered: ...
//   [ehcatch] no armed script VM run takes ... / hThread ... did not take the exception ... / ...
//
// ppu_natives.txt lines (SHA-1 = GT5\src\native\gen_ppu_leaf.py's fn_sha1 on the lifts at hand; the
// arrayguard's two pins reproduce with the same method):
//   00B139C0 wrap:ehcatch_arm   9d86a94b883bcdd45a6af9473dbb22cd2b8a7357   Europe 1.00 (GT5\generated)
//   00D1A534 wrap:ehcatch_throw 9e0027b88a5d466b5581653d72fa9aad47b56aa4   Europe 1.00 (raise)
//   009DA95C wrap:ehcatch_arm   d478d818358a253a224b5646bae0f836575f8bee   Europe/US 2.11 (installer-test lift)
//   00BE414C wrap:ehcatch_throw 9ce817b2046100d2740a7c58d57015c772d2f180   Europe/US 2.11 (raise)
//   Europe 2.17: the same functions at 0x009DCAA0 (arm) and 0x00BE628C (raise), shapes matched on the
//   eu217 ELF (.gcc_except_table call site 009DCDD4 -> landing pad 009DCDE0, the same catch list and the
//   same save-trampoline offsets); not pinned -- no 2.17 lift at hand (same as the arrayguard's 2.17 note).
//
// GT5_EH_CATCH=0 turns this off (the game then ends as before on any script fatal error).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <atomic>

#include "ppu_context.h"

extern "C" unsigned char* vm_base;
/* The runtime's registry dispatch (runtime/ppu/ppu_loader.cpp): an explicit guest target, CTR untouched;
 * the dispatch handles the thread's indirect-call count and drains the trampolines itself. */
extern "C" void ps3_indirect_call_to(ppu_context* ctx, uint32_t target);
/* The runtime's indirect-call count and vcall stack of this thread (#59): a host longjmp skips the
 * returns that would decrement them, so an armed run keeps them and puts them back. */
extern "C" int* ps3_ppu_dispatch_depth_slot(void);
extern "C" int* ps3_ppu_vcall_sp_slot(void);

namespace {

// Per release, all read in the ELF and the .gcc_except_table (wants1207\ttcrash\ehscan.py and the
// disassemblies in fixes1207\ttcrash2\dis):
//   arm_fn     hThread::execute, the script VM thread's execute (the wrapped function)
//   w_prologue the word at arm_fn+4: mflr; bl <register-save trampoline> -- the release check
//   raise_fn   the raise __cxa_throw calls after building the header (the wrapped function)
//   frame      hThread::execute's frame size (its prologue's stdu)
//   susp_ip    the return address of the caught interpreter call: the saved-lr word below a suspended run
//   w_interp   the word at susp_ip-4: bl <interpreter> -- the second release check
//   lp_off     the landing pad's "cmpdi cr7,r4,4" (kLandingWord) is at susp_ip+lp_off: +8 in 2.11/2.17
//              (stw, b, then the pad), +0x14 in 1.00 (its normal path is three instructions long)
//   get_exc/inject/end_catch/finalize/rel_a/rel_b  the landing pad's own functions:
//     get_exc(header) -> the exception object (it also puts the header in the thread's current-exception
//     slot, as on a PS3); inject(obj, exc, 0) -> the VM injection (result byte 3 == 0 = taken);
//     end_catch() reads that slot; finalize(obj) sets the run's state; rel_a/rel_b the two release
//     functions of the landing pad's tail.
//   result_off [obj+result_off] = the result code the landing pad's tail hands back (r31 <- that word)
//   tail       0 = 2.11/2.17 tail ([r24]=r25; rel_a(r27); exchange [r26+0x1C]<-r27; rel_b(old)),
//              1 = 1.00 tail ([r25]=r29; rel_a(r31); exchange [r24]<-r31; rel_b(old))
struct Rel {
    const char* name;
    uint32_t arm_fn, w_prologue, raise_fn, susp_ip, w_interp, frame, lp_off;
    uint32_t get_exc, inject, end_catch, finalize, rel_a, rel_b, result_off;
    int tail;
};
const Rel kRel[] = {
    // Europe 1.00 (BCES00569, GT5\generated): another compiler; the VM object's fields sit 4 higher
    // (result +0x4C, state +0x50), the frame is 0x130, the tail uses r25/r29/r31 and the normal path
    // after the interpreter call is three instructions long.
    {"1.00", 0x00B139C0, 0x48226339u, 0x00D1A534, 0x00B13D44, 0x4BFFF659u, 0x130, 0x14,
     0x00D1EED4, 0x00B0E84C, 0x00D1EDD4, 0x00B12DBC, 0x00AFEF0C, 0x00AFEF3C, 0x4C, 1},
    // Europe 2.11 (also US 2.11: the same code at the same addresses; installer-test lift).
    {"2.11", 0x009DA95C, 0x4822063Du, 0x00BE414C, 0x009DAC94, 0x4BFFF7CDu, 0x100, 0x8,
     0x00BE8A64, 0x009D50DC, 0x00BE8964, 0x009D9020, 0x009BE3E8, 0x009BE304, 0x48, 0},
    // Europe 2.17 (shapes matched on the eu217 ELF; no 2.17 lift at hand to pin -- the wrap lines are
    // for the report, not for ppu_natives.txt yet).
    {"2.17", 0x009DCAA0, 0x48220639u, 0x00BE628C, 0x009DCDD8, 0x4BFFF7CDu, 0x100, 0x8,
     0x00BEABA4, 0x009D7220, 0x00BEAAA4, 0x009DB164, 0x009C052C, 0x009C0448, 0x48, 0},
};

// "cmpdi cr7, r4, 4": the landing pad's selector dispatch, at susp_ip+lp_off in all three releases.
const uint32_t kLandingWord = 0x2FA40004u;

int g_on = -1;                       // -1 = not read yet
std::atomic<int> g_rel{-2};          // index into kRel, -1 = none matched, -2 = not looked yet

bool on()
{
    if (g_on < 0) {
        const char* v = getenv("GT5_EH_CATCH");
        g_on = (v && v[0] == '0' && v[1] == 0) ? 0 : 1;
    }
    return g_on != 0;
}

// A guest address worth reading through, the same bound as gt5_arrayguard.cpp: the game's heap is
// 0x60000000-0x7FFFFFFF, the guest stacks 0xD0000000+; 0x00010000..0xF0000000 covers both.
bool ok(uint32_t ea, uint32_t len)
{
    if (ea & 3u) return false;
    const uint64_t end = (uint64_t)ea + len;
    return ea >= 0x00010000u && end <= 0xF0000000u;
}

uint32_t rd32(uint32_t ea)
{
    uint32_t v;
    memcpy(&v, vm_base + ea, 4);
    return __builtin_bswap32(v);
}

uint32_t rd32_ok(uint32_t ea) { return ok(ea, 4) ? rd32(ea) : 0; }

void wr32_ok(uint32_t ea, uint32_t v)
{
    if (!ok(ea, 4)) return;
    const uint32_t b = __builtin_bswap32(v);
    memcpy(vm_base + ea, &b, 4);
}

// A guest C string (printable ASCII only), at most cap-1 chars; empty on anything else.
void cstr(uint32_t ea, char* out, uint32_t cap)
{
    uint32_t k = 0;
    out[0] = 0;
    if (!ea || ea < 0x00010000u || (uint64_t)ea + cap > 0xF0000000u) return;
    for (uint32_t i = 0; i + 1 < cap; i++) {
        const unsigned char c = vm_base[ea + i];
        if (!c) break;
        if (c < 32 || c > 126) return;
        out[k++] = (char)c;
    }
    out[k] = 0;
}

// Which release is loaded: the one whose hThread::execute prologue, caught interpreter call and landing
// pad dispatch all carry their words (the same idea as gt5_arrayguard.cpp's rel()).
int rel()
{
    int r = g_rel.load(std::memory_order_relaxed);
    if (r != -2) return r;
    r = -1;
    for (int i = 0; i < (int)(sizeof kRel / sizeof kRel[0]); i++) {
        const Rel& R = kRel[i];
        if (ok(R.arm_fn + 4, 4) && rd32(R.arm_fn + 4) == R.w_prologue
                && ok(R.susp_ip - 4, 4) && rd32(R.susp_ip - 4) == R.w_interp
                && ok(R.susp_ip + R.lp_off, 4) && rd32(R.susp_ip + R.lp_off) == kLandingWord) { r = i; break; }
    }
    g_rel.store(r, std::memory_order_relaxed);
    return r;
}

// One armed script VM run of this thread. The host frame that holds it: the pre hook of the wrapped
// hThread::execute, which runs the body itself (through the registry) inside that frame, so a delivery
// longjmp has a live frame to land in.
struct EhArm {
    jmp_buf  host;
    uint32_t entry_sp;              // ctx->gpr[1] at the entry (the caller's sp)
    uint32_t obj;                   // ctx->gpr[3] at the entry: the hThread object (= the landing pad's r29)
    uint64_t gpr[32];
    // The non-volatile float and vector registers (f14-f31, v20-v31) at the entry. A normal return hands
    // them back as the caller had them (each frame restores what it saved, and on a PS3 the unwinder does the
    // same for the frames a catch abandons); a delivery's longjmp skips those frames, so it puts them back
    // from here. (Added 7 Dec 2026 in the v0.1.202 review: only the integer registers were put back.)
    double   fpr_nv[18];
    alignas(16) unsigned char vr_nv[12 * 16];
    uint64_t lr;
    uint32_t cr, xer;
    uint64_t reserve_addr, reserve_value;
    int      reserve_valid;
    int      dispatch_depth, vcall_sp;   // the runtime's counters when armed (#59)
    int      in_body;               // set while the body runs inside this frame (the re-entry marker)
};
static_assert(sizeof(ppu_context::vr[0]) == 16 && sizeof(ppu_context::fpr[0]) == 8, "the saved register sizes");

const int kMaxArm = 64;
PPU_THREAD_LOCAL EhArm   g_arm[kMaxArm];
PPU_THREAD_LOCAL int     g_arm_n;
PPU_THREAD_LOCAL int     g_reentry_seen;
PPU_THREAD_LOCAL int     g_delivering;

// Call one of the game's own functions through the registry with r3-r5 set; its result in r3. The guest
// keeps its callee-saved registers and sp across the call by its own save trampolines.
uint64_t gcall(ppu_context* ctx, uint32_t target, uint64_t a3, uint64_t a4, uint64_t a5)
{
    ctx->gpr[3] = a3;
    ctx->gpr[4] = a4;
    ctx->gpr[5] = a5;
    ps3_indirect_call_to(ctx, target);
    return ctx->gpr[3];
}

// The landing pad's tail after the finalize, the guest's own words below: the output store, the two
// releases and the waiter-slot exchange. The suspended run's registers are read from the interpreter's
// entry save area below the run's frame (the save-trampoline family: r24 at spF-0x40 ... r31 at spF-0x8;
// 2.11/2.17's 0x00BFAFA8 / 0x00BFD0E8 and 1.00's 0x00D39D00 variants all use these offsets). The
// exchange is a plain read+write: on x86-64 a 32-bit store is single-copy atomic, the only thing the
// guest's lwarx/stwcx pair guarantees here.
// The saves are 64-bit (std): the big-endian low word, the one that holds a guest address, is at +4.
// (v0.1.202 read +0, the high word, which is always 0: v0.1.204.)
uint32_t saved_lo(uint32_t ea) { return rd32_ok(ea + 4); }

void tail_emulate(ppu_context* ctx, uint32_t spF, const Rel& R)
{
    const uint32_t r24 = saved_lo(spF - 0x40);
    const uint32_t r25 = saved_lo(spF - 0x38);
    if (R.tail == 0) {   // 2.11/2.17
        const uint32_t r26 = saved_lo(spF - 0x30);
        const uint32_t r27 = saved_lo(spF - 0x28);
        if (r24) wr32_ok(r24, r25);
        if (r27) gcall(ctx, R.rel_a, r27, 0, 0);
        const uint32_t slot = r26 ? r26 + 0x1C : 0;
        uint32_t old = 0;
        if (slot) { old = rd32_ok(slot); wr32_ok(slot, r27); }
        if (old) gcall(ctx, R.rel_b, old, 0, 0);
    } else {             // 1.00
        const uint32_t r29 = saved_lo(spF - 0x18);
        const uint32_t r31 = saved_lo(spF - 0x8);
        if (r25) wr32_ok(r25, r29);
        if (r31) gcall(ctx, R.rel_a, r31, 0, 0);
        uint32_t old = 0;
        if (r24) { old = rd32_ok(r24); wr32_ok(r24, r31); }
        if (old) gcall(ctx, R.rel_b, old, 0, 0);
    }
}

// The capped log lines.
std::atomic<int> g_said_on{0}, g_n_delivery{0}, g_n_refused{0}, g_n_notat{0}, g_n_giveup{0},
                 g_n_selfdrive{0}, g_n_overflow{0}, g_n_indeliver{0}, g_n_noarm{0}, g_n_popmismatch{0},
                 g_said_rel{0};

void note_on()
{
    if (!g_said_on.exchange(1))
        fprintf(stderr, "[ehcatch] on: script VM runs are armed; a script exception (HException) is handed to "
                        "the VM's own catches instead of ending the game (GT5_EH_CATCH=0 turns this off)\n");
}

void note_rel_missing()
{
    if (!g_said_rel.exchange(1))
        fprintf(stderr, "[ehcatch] the release was not recognised (the hThread::execute / caught-call / "
                        "landing-pad words are not any of the known ones); script exception catching is off\n");
}

}  // namespace

// The arm: the wrapped hThread::execute's pre hook. Runs the body itself inside this frame (through the
// registry) so a delivery longjmp has a live frame to land in; answers 1 so the wrapper's own call of
// the body is skipped.
extern "C" int gt5_pre_ehcatch_arm(ppu_context* ctx)
{
    if (!on()) return 0;
    const int ri = rel();
    if (ri < 0) { note_rel_missing(); return 0; }
    const Rel& R = kRel[ri];
    // The re-entry of our own registry call: let the wrapper run the body here, inside the armed frame.
    if (g_arm_n > 0 && g_arm[g_arm_n - 1].in_body
            && (uint32_t)ctx->gpr[1] == g_arm[g_arm_n - 1].entry_sp) {
        g_reentry_seen = 1;
        return 0;
    }
    if (g_arm_n >= kMaxArm) {
        if (g_n_overflow.fetch_add(1) < 3)
            fprintf(stderr, "[ehcatch] %d armed script runs deep already; this run is not caught\n", kMaxArm);
        return 0;
    }
    EhArm* e = &g_arm[g_arm_n];
    const int idx = (int)(e - g_arm);
    e->entry_sp = (uint32_t)ctx->gpr[1];
    e->obj = (uint32_t)ctx->gpr[3];
    memcpy(e->gpr, ctx->gpr, sizeof e->gpr);
    memcpy(e->fpr_nv, &ctx->fpr[14], sizeof e->fpr_nv);
    memcpy(e->vr_nv, &ctx->vr[20], sizeof e->vr_nv);
    e->lr = ctx->lr;
    e->cr = ctx->cr;
    e->xer = ctx->xer;
    e->reserve_addr = ctx->reserve_addr;
    e->reserve_value = ctx->reserve_value;
    e->reserve_valid = ctx->reserve_valid;
    e->dispatch_depth = *ps3_ppu_dispatch_depth_slot();
    e->vcall_sp = *ps3_ppu_vcall_sp_slot();
    const int rc = setjmp(e->host);
    if (rc) {
        // A delivery landed here: the throw hook restored the guest state (r3 = its result), popped
        // everything above this entry and left this one on top. The function "returns" with that state;
        // the wrapper skips the body.
        if (g_arm_n > 0) g_arm_n--;
        return 1;
    }
    note_on();
    e->in_body = 1;
    g_arm_n = idx + 1;
    g_reentry_seen = 0;
    ps3_indirect_call_to(ctx, R.arm_fn);   // the whole guest call chain runs inside this frame
    const int seen = g_reentry_seen;
    e->in_body = 0;
    if (g_arm_n != idx + 1) {
        if (g_n_popmismatch.fetch_add(1) < 3)
            fprintf(stderr, "[ehcatch] the arm stack was not in step after a script run (was %d, entry %d); "
                            "forced the pop\n", g_arm_n, idx);
    }
    g_arm_n = idx;
    if (!seen) {
        if (g_n_selfdrive.fetch_add(1) < 3)
            fprintf(stderr, "[ehcatch] the script VM frame 0x%08X could not be armed by re-entry (the registry "
                            "did not call back); running this run unarmed\n", R.arm_fn);
        return 0;   // nothing ran: let the wrapper run the body (unarmed, as before)
    }
    return 1;
}

// The delivery: the wrapped raise's pre hook (__cxa_throw calls it after building the header; the header
// is what the game's own exception getter reads).
extern "C" int gt5_pre_ehcatch_throw(ppu_context* ctx)
{
    if (!on()) return 0;
    if (g_delivering) {
        if (g_n_indeliver.fetch_add(1) < 3)
            fprintf(stderr, "[ehcatch] a C++ exception was thrown inside a delivery; the game ends as before\n");
        return 0;
    }
    const int ri = rel();
    if (ri < 0) { note_rel_missing(); return 0; }
    const Rel& R = kRel[ri];
    if (g_arm_n <= 0) {
        if (g_n_noarm.fetch_add(1) < 3)
            fprintf(stderr, "[ehcatch] a C++ exception was thrown on a thread with no armed script VM run; "
                            "the game ends as before\n");
        return 0;
    }
    const uint32_t cur_sp = (uint32_t)ctx->gpr[1];
    const uint32_t header = (uint32_t)ctx->gpr[3];       // the exception header (obj-0x20, the magic word)
    if (!ok(header, 4) || !ok(header - 0x30, 4)) return 0;
    // The delivery's guest calls set r3-r5; if none of them takes the exception the raise runs after
    // us and must find its arguments as they were.
    const uint64_t s3 = ctx->gpr[3], s4 = ctx->gpr[4], s5 = ctx->gpr[5];
    const uint32_t ti = rd32(header - 0x30);             // the thrown type's typeinfo (__cxa_throw's r4)
    // The type's name chain: typeinfo+4 = mangled name, typeinfo+8 = the super's typeinfo (class types).
    char chain[8][72];
    int nchain = 0;
    {
        uint32_t node = ti;
        for (int d = 0; d < 8 && node && ok(node, 12); d++) {
            const uint32_t np = rd32(node + 4);
            if (!np) break;
            cstr(np, chain[nchain], 72);
            if (!chain[nchain][0]) break;
            nchain++;
            node = rd32(node + 8);
        }
    }
    int sel = 1;   // catch(...)
    for (int k = 0; k < nchain; k++)
        if (!strcmp(chain[k], "7HObject")) { sel = 4; break; }
    if (sel == 1)
        for (int k = 0; k < nchain; k++)
            if (!strcmp(chain[k], "PN6PDISTD9ExceptionE")) { sel = 3; break; }
    if (sel == 1)
        for (int k = 0; k < nchain; k++)
            if (!strcmp(chain[k], "St9exception")) { sel = 2; break; }
    char tname[72];
    tname[0] = 0;
    if (nchain > 0) { strncpy(tname, chain[0], sizeof tname - 1); tname[sizeof tname - 1] = 0; }

    if (sel != 4) {
        if (g_n_giveup.fetch_add(1) < 3)
            fprintf(stderr, "[ehcatch] %s (selector %d) was thrown inside an armed script run; this version "
                            "delivers the HObject catch only, the game ends as before\n",
                    tname[0] ? tname : "?", sel);
        return 0;
    }

    for (int i = g_arm_n - 1; i >= 0; i--) {
        EhArm* e = &g_arm[i];
        if (e->entry_sp <= cur_sp) continue;             // not a caller of the throw point: stale, skip
        const uint32_t spF = e->entry_sp - R.frame;     // the run's frame
        if (!ok(spF + 0x14, 4)) continue;
        // The saved lr of the call the run is suspended at: the callee's "std r0,0x10(r1)" is 64-bit, so the
        // address is the low word at +0x14 (v0.1.202 read +0x10, the high word, always 0: nothing was delivered).
        const uint32_t saved = rd32(spF + 0x14);
        if (saved != R.susp_ip) {
            if (g_n_notat.fetch_add(1) < 3)
                fprintf(stderr, "[ehcatch] hThread::execute (obj 0x%08X) was not at its caught interpreter "
                                "call (saved lr 0x%08X, wanted 0x%08X); looking further out\n",
                        e->obj, saved, R.susp_ip);
            continue;
        }
        // Deliver: the landing pad's own functions, through the registry.
        const uint32_t obj = (uint32_t)e->obj;
        if (!ok(obj, 8)) continue;                       // the run's object is not readable: not ours to fix
        g_delivering = 1;
        const uint64_t exc = gcall(ctx, R.get_exc, header, 0, 0);
        const uint64_t res = gcall(ctx, R.inject, obj, (uint32_t)exc, 0);
        const int handled = ((uint32_t)(res >> 24) & 0xFFu) == 0u;
        if (!handled) {
            // The landing pad would rethrow: the next outer run gets its turn.
            g_delivering = 0;
            if (g_n_refused.fetch_add(1) < 3)
                fprintf(stderr, "[ehcatch] hThread 0x%08X did not take the %s exception (inject returned "
                                "0x%llX); the game's rethrow would look further out\n", obj, tname, res);
            ctx->gpr[3] = s3; ctx->gpr[4] = s4; ctx->gpr[5] = s5;
            continue;
        }
        gcall(ctx, R.end_catch, header, 0, 0);
        gcall(ctx, R.finalize, obj, 0, 0);
        const uint32_t result = rd32_ok(obj + R.result_off);
        tail_emulate(ctx, spF, R);
        // The armed state back, with the result the landing pad's tail would have returned.
        *ps3_ppu_dispatch_depth_slot() = e->dispatch_depth;
        *ps3_ppu_vcall_sp_slot() = e->vcall_sp;
        memcpy(ctx->gpr, e->gpr, sizeof e->gpr);
        memcpy(&ctx->fpr[14], e->fpr_nv, sizeof e->fpr_nv);
        memcpy(&ctx->vr[20], e->vr_nv, sizeof e->vr_nv);
        ctx->lr = e->lr;
        ctx->cr = e->cr;
        ctx->xer = e->xer;
        ctx->reserve_addr = e->reserve_addr;
        ctx->reserve_value = e->reserve_value;
        ctx->reserve_valid = e->reserve_valid;
        ctx->gpr[3] = result;
        const int n = g_n_delivery.fetch_add(1);
        if (n < 4)
            fprintf(stderr, "[ehcatch] delivered: %s (selector 4, HObject), exception object 0x%08X, inside "
                            "the script run hThread::execute obj 0x%08X (sp 0x%08X): injected, finalized, "
                            "result %d; the script thread goes on as on a PS3\n",
                    tname[0] ? tname : "?", header + 0x20, obj, e->entry_sp, (int32_t)result);
        else if (n == 4)
            fprintf(stderr, "[ehcatch] more exceptions delivered; not logged any more\n");
        g_arm_n = i + 1;      // the delivered entry and everything above it: their frames are gone
        g_delivering = 0;
        longjmp(e->host, 1);
    }
    if (g_n_giveup.fetch_add(1) < 3)
        fprintf(stderr, "[ehcatch] no armed script VM run takes the %s exception; the game ends as before, "
                        "like a real PS3 with no matching catch\n", tname[0] ? tname : "?");
    ctx->gpr[3] = s3; ctx->gpr[4] = s4; ctx->gpr[5] = s5;   // the raise runs after us: its arguments as they were
    return 0;
}

// The wrapper always references the post hooks; neither has anything to do.
extern "C" void gt5_hook_ehcatch_arm(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}
extern "C" void gt5_hook_ehcatch_throw(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}

// For the in-game menu / logs: whether catching is on.
extern "C" int gt5_eh_catch_on(void) { return on() ? 1 : 0; }
