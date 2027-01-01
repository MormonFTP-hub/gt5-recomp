// Impossible script list sizes (wants1207 ttcrash): the Arcade Time Trial abort on 2.11 + Master Mod.
//
// What happens [V = read in the code, I = inferred]:
//   A script asks for a list with a size no machine can hold: Array(n) with n negative (or a resize to such n).
//   The script VM's list resize (Europe 2.11 0x00A3D43C; vector at this+0x14, begin +0x18, end +0x1C) grows the
//   list with std::vector's fill-insert (0x00BFF960), which throws std::length_error when the growth is more than
//   0x3FFFFFFF elements [V]. On a PS3 the VM catches it: hThread::execute (2.11 0x009DA95C) has catch clauses for
//   HObject, PDISTD::Exception*, std::exception& and (...) around its interpreter call at 0x009DAC90 (landing pad
//   0x009DAC9C); the std::exception& one prints "hThread::execute exception caught." and hands the script a script
//   exception [V: the .gcc_except_table, ehscan.py]. The recompiled build cannot land a guest C++ throw in a guest
//   catch (no unwinder; the same reason gt5_longjmp.cpp exists): __cxa_throw (2.11 0x00BE9C90) finds no handler,
//   calls std::terminate and the game aborts [V: the players' traces: abort <- 0x00BE9D0C <- 0x00A3D4B4 <-
//   0x00A3FD78 (Array.__init__) <- ... <- 0x009D6DDC (the script CALL) <- ... <- 0x004FD834 (a widget's onActivate)].
//
//   The script call found by reading (Master Mod 2.11 scripts, adcdis.py) [V for the code, I that it is the one]:
//   Arcade > Time Trial > car > Driving Options > OK. The arcade's setup_driving_option (arcade.ad 834-842) sets the
//   event's entry_generate.generate_type = ONE_MAKE when the saved option arcade_onemake_race is on (the Driving
//   Options dialog stores it, DrivingOptionRoot.ad 1052), for every arcade mode. GameParameterUtilImpl.execute then
//   calls generateEntry (3564: generate_type != NONE), which calls generateEntry_ONE_MAKE(..., entry_num, player_num)
//   with entry_num = entry_generate.entry_num. createSingleRace sets that number; createTimeAttack does not, so it
//   keeps the default [I: 0], and generateEntry_ONE_MAKE does `car_num = entry_num - player_num` = -1 and
//   `Array(car_num)` (GameParameterUtilImpl.ad 2539-2540). With an empty list instead, the function's loop runs no
//   times and it hands back an empty car list: a Time Trial with no other cars, which is what a Time Trial is.
//
// What this does: the build-time wrap of the list resize (src/native/ppu_natives.txt, wrap:array_resize) asks
// gt5_pre_array_resize first. Only when the asked size could never be made (it grows the list by 0x04000000 or
// more elements, 256 MB of slots: more than the PS3's whole main memory, so length_error or bad_alloc on any
// machine; a negative int is 0x80000000 or more) the size is set to the list's current size, so the game's own
// resize has nothing to do and the script gets its list back unchanged (an Array(n) gets an empty one). Every
// other call is left exactly as it was. GT5_ARRAY_GUARD=0 turns this off (the game then aborts as before).
//
// Log [first event only, then a few short lines, then nothing]:
//   [array-guard] on: impossible script list sizes are kept as they are (GT5_ARRAY_GUARD=0 turns this off)
//   [array-guard] a script asked for a list of <n> entries (0x<n>): kept at <size>. Asked by 0x<lr> ...
//   [array-guard] script: <file>:<line>; <file>:<line>; ...      (2.11 / 2.17 only)
//
// ppu_natives.txt lines (pinned with wip_v0102\detail\race\tools\rc_pin.py):
//   00B7E474 wrap:array_resize f9f128b52b9963f62fc4726c27e54362e9eb8afa   Europe 1.00 (GT5\generated)
//   00A3D43C wrap:array_resize 2e3e7cd9d915762641a897c326855c1c6ba9a8f8   Europe/US 2.11 (installer-test generated)
//   Europe 2.17: the same function is at 0x00A3F580 (found by shape, find_equiv.py); no 2.17 lift was at hand to pin.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <atomic>

#include "ppu_context.h"

extern "C" unsigned char* vm_base;

namespace {

// Per release: the resize function, the return address of Array.__init__'s call of it (r31 there = the value
// Array(x) was given), and for the script trace: the return address of the script CALL opcode's call of the
// callee (its frame keeps the VM context at sp + vm_off) and HCodeFrame::getLocation (slot 5 of a script frame).
struct Rel {
    const char* name;
    uint32_t resize, init_ret, call_ret, vm_off, getloc;
};
const Rel kRel[] = {
    // Europe 1.00 (GT5\generated): another compiler and VM layout; no script trace there.
    {"1.00", 0x00B7E474, 0x00B81408, 0x0108A234, 0x70, 0},
    // Europe 2.11 (also US 2.11: the same code at the same addresses).
    {"2.11", 0x00A3D43C, 0x00A3FD78, 0x009D6DDC, 0x74, 0x00F12E90},
    // Europe 2.17 (shapes matched to 2.11 by find_equiv.py: resize, init_ret, call_ret, getloc, the game's own trace
    // builder 0x009DC450, file name 0x00A35E70, line 0x00A30958: the same VM layout as 2.11).
    {"2.17", 0x00A3F580, 0x00A41EBC, 0x009D8F20, 0x74, 0x00F14FC0},
};

// Growing a list by this many elements or more cannot be done (see the head comment).
const uint32_t kImpossibleGrowth = 0x04000000u;

int g_on = -1;                       // -1 = not read yet
std::atomic<int> g_rel{-2};          // index into kRel, -1 = none matched, -2 = not looked yet
std::atomic<int> g_events{0};
std::atomic<int> g_said_on{0};

// A guest address worth reading through: aligned, inside the guest's user space. The game's own heap (script
// objects, the lists) is at 0x60000000..0x7FFFFFFF in this port (runtime vm.h: GT5 reserves 512 MB there), the
// image and main memory low, the PPU stacks at 0xD0000000..; same bound as gt5_racecars.cpp's guest_ok (a bound
// below 0x40000000 made that wrap give up silently until v0.1.191). Every read below follows a pointer the game
// itself holds, in the order the game's own code reads it.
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

// Reads a guest word only where guest memory can be; 0 elsewhere.
uint32_t rd(uint32_t ea) { return ok(ea, 4) ? rd32(ea) : 0; }

bool on()
{
    if (g_on < 0) {
        const char* v = getenv("GT5_ARRAY_GUARD");
        g_on = (v && v[0] == '0' && v[1] == 0) ? 0 : 1;
    }
    return g_on != 0;
}

// Which release is loaded: the one whose Array.__init__ has its `bl resize` just before init_ret.
int rel()
{
    int r = g_rel.load(std::memory_order_relaxed);
    if (r != -2) return r;
    r = -1;
    for (int i = 0; i < (int)(sizeof kRel / sizeof kRel[0]); i++) {
        const uint32_t at = kRel[i].init_ret - 4;
        const uint32_t want = 0x48000001u | ((kRel[i].resize - at) & 0x03FFFFFCu);
        if (ok(at, 4) && rd32(at) == want) { r = i; break; }
    }
    g_rel.store(r, std::memory_order_relaxed);
    return r;
}

// A guest C string (printable ASCII only), at most max chars.
void cstr(uint32_t ea, char* out, size_t cap, uint32_t max = 120)
{
    size_t k = 0;
    out[0] = 0;
    if (!ea || ea < 0x00010000u || (uint64_t)ea + max > 0xF0000000u) return;
    for (uint32_t i = 0; i < max && k + 1 < cap; i++) {
        const unsigned char c = vm_base[ea + i];
        if (!c) break;
        if (c < 32 || c > 126) { k = 0; break; }
        out[k++] = (char)c;
    }
    out[k] = 0;
}

// The type name of a guest C++ object (Itanium ABI: typeinfo at vptr - 4, its name at typeinfo + 4).
void type_name(uint32_t obj, char* out, size_t cap, uint32_t* vptr_out)
{
    out[0] = 0;
    *vptr_out = 0;
    const uint32_t vptr = rd(obj);
    if (!vptr) return;
    *vptr_out = vptr;
    const uint32_t ti = rd(vptr - 4);
    if (!ti) return;
    cstr(rd(ti + 4), out, cap);
}

// The script frames on the VM's frame list, newest first, as the game's own trace prints them ("%s:%d;",
// 2.11 0x009DA30C): an HCodeFrame f has the code object at f+8 and its instruction pointer at f+0xC; the code's
// HInst (+0x30) has the instruction list at +0x20 and the file name (a COW std::string) at +0x2C; a line is the
// low 24 bits of an instruction's first word, the last non-zero one at or before it (2.11 0x00A2E814).
void script_trace(const ppu_context* ctx, const Rel& R, char* out, size_t cap)
{
    out[0] = 0;
    if (!R.getloc) return;
    // Find the CALL opcode's frame: walk the guest back chain until a return address is R.call_ret.
    uint32_t sp = (uint32_t)ctx->gpr[1], vm = 0;
    for (int i = 0; i < 48 && ok(sp, 8); i++) {
        const uint32_t up = rd32(sp + 4);                // the back chain (stdu: 8 bytes, low word)
        if (up <= sp || up - sp > 0x100000u || !ok(up, 24)) break;
        if (rd32(up + 20) == R.call_ret) {               // its LR save word (std r0,16(r1), low word)
            vm = rd(up + R.vm_off);
            break;
        }
        sp = up;
    }
    if (!vm || !ok(vm, 0x40)) return;
    const uint32_t line_now = rd32(vm + 0x18) & 0xFFFFFFu;
    const uint32_t b = rd32(vm + 0x24), e = rd32(vm + 0x28);
    if (!ok(b, 4) || e < b || e - b > 4u * 4096u) return;
    size_t k = (size_t)snprintf(out, cap, "line now %u;", line_now);
    int shown = 0;
    for (uint32_t p = e; p > b && shown < 10 && k + 1 < cap; ) {
        p -= 4;
        const uint32_t f = rd(p);
        const uint32_t vptr = rd(f);
        if (!vptr || rd(rd(vptr + 0x14)) != R.getloc) continue;   // not a code frame
        const uint32_t c = rd(f + 8);
        const uint32_t inst = rd(c + 0x30);
        const uint32_t begin = rd(inst + 0x20);
        const uint32_t ip = rd(f + 0xC);
        if (!c || !inst || !begin || ip < begin) continue;
        int idx = (int)((int32_t)(ip - begin) >> 2) - 1;
        uint32_t line = 0;
        for (int steps = 0; idx >= 0 && steps < 100000; steps++, idx--) {
            line = rd(rd(begin + 4u * (uint32_t)idx)) & 0xFFFFFFu;
            if (line) break;
        }
        char file[128];
        const uint32_t s = rd(inst + 0x2C);
        const uint32_t len = rd(s - 12);
        if (s && len && len < 120) cstr(s, file, sizeof file, len);
        else memcpy(file, "(no file)", 10);
        k += (size_t)snprintf(out + k, cap - k, " %s:%u;", file, line);
        shown++;
    }
}

}  // namespace

// The build-time wrap of the script VM's list resize (this r3, n r4): asked before every run.
extern "C" int gt5_pre_array_resize(ppu_context* ctx)
{
    if (!on()) return 0;
    if (!g_said_on.exchange(1, std::memory_order_relaxed))
        fprintf(stderr, "[array-guard] on: impossible script list sizes are kept as they are "
                        "(GT5_ARRAY_GUARD=0 turns this off)\n");
    const uint32_t n = (uint32_t)ctx->gpr[4];       // the function compares and subtracts 32-bit words
    if (n < kImpossibleGrowth) return 0;            // the everyday case: nothing to look at
    const uint32_t self = (uint32_t)ctx->gpr[3];
    if (!ok(self + 0x14, 12)) return 0;
    const uint32_t b = rd32(self + 0x18), e = rd32(self + 0x1C);
    const uint32_t size = b ? (uint32_t)((int32_t)(e - b) >> 2) : 0;   // as the function counts it
    if (n <= size || n - size < kImpossibleGrowth) return 0;            // a shrink, or growth it can do
    ctx->gpr[4] = size;                             // the game's resize now has nothing to do

    const int ev = g_events.fetch_add(1, std::memory_order_relaxed);
    if (ev >= 4) {
        if (ev == 4) fprintf(stderr, "[array-guard] more impossible list sizes kept; not logged any more\n");
        return 0;
    }
    const uint32_t lr = (uint32_t)ctx->lr;
    const int r = rel();
    const Rel* R = r >= 0 ? &kRel[r] : nullptr;
    char what[200];
    if (R && lr == R->init_ret) {
        // Array(x): r31 in Array.__init__ is x, the value whose integer the size came from.
        char tn[128];
        uint32_t vptr;
        const uint32_t x = (uint32_t)ctx->gpr[31];
        type_name(x, tn, sizeof tn, &vptr);
        snprintf(what, sizeof what, "Array(x) (Array.__init__), x = object 0x%08X of type %s (vtable 0x%08X)", x,
                 tn[0] ? tn : "?", vptr);
    } else {
        snprintf(what, sizeof what, "another caller of the list resize");
    }
    fprintf(stderr, "[array-guard] a script asked for a list of %d entries (0x%08X); the game would stop here, "
                    "kept at %u. Asked by 0x%08X: %s; list 0x%08X; game %s\n",
            (int32_t)n, n, size, lr, what, self, R ? R->name : "not recognised");
    if (R && R->getloc) {
        char tr[1200];
        script_trace(ctx, *R, tr, sizeof tr);
        fprintf(stderr, "[array-guard] script: %s\n", tr[0] ? tr : "(not found)");
    }
    return 0;                                       // the game's resize runs, with the size it already has
}

extern "C" void gt5_hook_array_resize(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}

// Lists of bits (a player's crash as a race started, #266; US 1.00, 31 Dec 2026): a part of the game that ranks up to N things by their
// strength (0x008E4DD0; by its sums of squares the sound's voices [I]) keeps which of them count in lists of bits, 64 to a word (begin at
// this+8, end at this+0xC). "All bits off" (Europe 1.00 0x00BE698C) and "only those that are in the other list too" (0x00BE6B10) go up to
// `end - 8` [V]. In that log the list had begin = end = 0: end - 8 is 0xFFFFFFF8, and the loop writes zeros from address 0 through all of
// the memory [V]. Why it had no room is not known: right before it eight words went to an SPU thread 0, which isn't one, so what it belongs
// to was taken down or not made yet [I]. A list without room has nothing to switch off: the function is left out for it. The steps after it
// (0x00BE6BD8 "the next one that is on") count from the list's size and find nothing then [V: read, not run].
static int no_room(ppu_context* ctx, const char* what)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    if (!on() || !ok(self, 16) || rd32(self + 12) >= 8) return 0;
    static std::atomic<int> said{0};
    const int n = said.fetch_add(1, std::memory_order_relaxed);
    if (n < 4)
        fprintf(stderr, "[array-guard] a list of bits without room was to be changed (%s; list 0x%08X, %u bits, begin 0x%08X, end 0x%08X, asked by"
                        " 0x%08X, thread %u): left out, the game would write through all of its memory\n",
                what, self, rd32(self), rd32(self + 8), rd32(self + 12), (uint32_t)ctx->lr, (unsigned)ctx->thread_id);
    ctx->gpr[3] = self;                             // both give the list back
    return 1;
}
extern "C" int gt5_pre_bits_clear(ppu_context* ctx) { return no_room(ctx, "all off"); }
extern "C" int gt5_pre_bits_and(ppu_context* ctx) { return no_room(ctx, "only those of another list"); }
extern "C" void gt5_hook_bits_clear(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}
extern "C" void gt5_hook_bits_and(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}

// For the in-game menu / logs: whether the guard is on.
extern "C" int gt5_array_guard_on(void) { return on() ? 1 : 0; }
