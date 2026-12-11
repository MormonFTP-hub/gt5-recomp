// The rear-view mirrors on slow processors: PS3_NO_MIRROR=1 leaves out the cockpit view's mirrors and (v0.1.215)
// the bumper view's mirror. Research:
// wip_v0102\wants1207\mirror211\ (earlier, partly wrong: wip_v0102\detail\race\NOTES_mirror_env_shadow.md).
// Written from the game's code alone: not seen working in a race yet.
//
// What the game does (Europe 1.00 addresses, Europe 2.11 / US 2.11 in brackets; [V] = read in the disassembly,
// [I] = inferred):
//   The car's pre-render (CallConsolePreRender slot 0, 0x00305538 [0x002C6864]) calls the car's mirror drawing
//   0x00304BD8 [0x002C5FCC] when its byte +8 is set and the car has a mirror object; nothing else calls it, and the
//   caller does not use its result [V]. The mirror drawing:
//     - returns at once when the car's mirror view (car + 0x1AD4 [+0x1BF4]) is unset. The car draw 0x002FF8F0 sets
//       that word only for a view with the cockpit's mirrors or the camera flag DRAW_BACKMIRROR (0x10) [V] (the
//       flag is taken to be the bumper view's mirror [I]), so this early return is the game's own "no mirror";
//     - draws the mirror shapes into the stencil buffer (0x002B94FC on 2.11: glStencilOp 0x1E00/0x1E01) [V];
//     - then, for each mirror i = 0..2 (back, left, right; records at car + 0xA50 + 0xA4*i on 2.11) that is shown,
//       sets the scene's pass type (2 = back mirror, 3 = side mirror) and draws the scene again from that mirror's
//       camera inside its stencil mask [V].
//   The mirrors are drawn into the frame itself, every frame: there is no mirror picture that could be kept from an
//   earlier frame. Leaving the drawing out is the game's own path for a car without a mirror view; what the mirror
//   glass then shows (the car model's own glass) is NOT seen [I].
//   The build-time wrap (src/native/ppu_natives.txt, wrap:car_mirrors: 00304BD8 Europe 1.00, 002C5FCC Europe 2.11)
//   reaches the one direct call. The function is also found here by its shape, for the log and the in-game menu:
//     stdu r1,-0x120(r1) ... +0x68: lwz r0,D(r3) (D = 0x1AD4 / 0x1BD4 / 0x1BF4); cmpwi cr7,r0,0; beq ...,
//     then `subfic r4,r4,3` (the pass type) and `addi rX,rX,0xA4` (the next mirror) in its loop.
//   One such function in each of the five executables: Europe 1.00 0x00304BD8, Asia 1.00 0x00304BDC, Asia 2.01
//   0x0037E0B8, Europe 2.11 0x002C5FCC, Europe 2.17 0x002C66D8 (only the first and the fourth are pinned).
//
// History: v0.1.186-189 cleared the per-view render's mirror byte (render view + 0xF4) around the organizer's view
// draw and set the race camera's noDispBackMirror byte (CameraOnboard + 0x37C) around its update; v0.1.190-191
// wrapped the pass behind that byte (0x004AA4FC / 0x0042891C). None of it reached the mirrors: that pass is the
// planar "mirror mode" reflection (pass type 4, MirrorCameraAdapter), not the rear-view mirror (a player's log,
// 6 Dec, Europe 2.11: the pass was left out and the mirrors were still drawn in the cockpit and bumper views), and
// the camera's byte was never set (the pointer check stopped at 0x40000000; the game's objects live at 0x6xxxxxxx
// in this port). All of that is gone; the planar pass is drawn as in the game again.
//
// PS3_MIRROR_RATE (v0.1.186-191) does nothing now: a mirror left out on some frames would flash between the track
// and the bare glass. The log says so once when it is set.
//
// The second mirror drawing (7 Dec 2026, after a player's report on 2.11 that the mirror still draws in the bumper
// view): the car's pre-render does not always take the path above. Read in the disassembly (Europe 1.00 0x00305538,
// Europe 2.11 0x002C6864): it first reads the car's byte +8 and the car's mirror object (*(*(Impl + 4) + 0x5C
// [+0x70 on 2.11]) + 0x68); when both are set it calls the drawing above, and when either is unset it tail-calls a
// second drawing of the same family - Europe 1.00 0x00304FB8, Europe 2.11 0x002C6328 - which also returns at once
// while the car's mirror view (car + 0x1AD4 / +0x1BF4) is unset and then draws the mirror's pass (1.00 and 2.11: one
// pass, pass type 2, through the mirror view's camera). That second drawing is wrapped too (wrap:car_mirror_simple
// below) and left out by the same switch. What a player's log showed on 7 Dec (v0.1.201, Europe 2.11): in a run with
// the cockpit view the first drawing is wrapped and left out ("[mirror] ... wrapped in this build", "... left out"),
// and in a run without the interior view (bumper/chase only) neither line appears at all - so in those runs the
// car's pre-render never reached either drawing, and whatever mirror is then visible in the bumper view is the car
// model's own mirror parts (geometry and its material), which no drawing switch can leave out. The two one-time
// lines of the second wrapper tell which of the two happened in the next report.
//
// [bumper] The bumper view's mirror (v0.1.215, after JohnnyGusta's measurements on 9 Dec, Europe 2.11: the roof view,
// which has no mirror, was 5 fps faster than the bumper view). The bumper view does reach the second drawing above
// with the car's mirror view set (his v0.1.213 logs: "... has a mirror view (car 0x6F8DA000): drawn"). Leaving that
// drawing out froze v0.1.202: the drawing's mirror pass ends in an RSX report (2.11 0x0085C110 -> 0x0085B6AC, method
// 0x1800) that the frame's SPU job list waits for (type-5 entries added through 0x0085C108 -> 0x00B95100), so with the
// pass left out after the frame was planned with it, the wait never ended (render thread in 0x00B95248's usleep
// loop, no flip). So nothing is left out now: the game is asked for no mirror before it plans the frame.
//   The race camera (CameraOnboard) builds its views' draw flags in a switch (Europe 1.00 0x005222C4, Asia 1.00
//   0x005222C8, Asia 2.01 0x005B4A9C, Europe 2.11 0x00480B80, Europe 2.17 0x004815B0 [V]) that gives the bumper view
//   DRAW_BACKMIRROR (0x10) unless the camera's byte noDispBackMirror (+0x37C in all five [V]) is set - the game's own
//   script switch (message 0x13, handler 1.00 0x005083F8). The roof view never gets 0x10 [V]. Without 0x10 the car
//   draw leaves the car's mirror view unset, the second drawing takes its own early return, and the frame is planned
//   without the mirror pass, its report and its wait [V for the flag and the early return; I that nothing else
//   plans the pass].
//   The flags are built in the camera's update (CameraOnboard slot 29, Europe 1.00 0x00527F78: 0x00524170 ->
//   0x00522554 -> the switch, and again through 0x00527E28) [V]. With PS3_NO_MIRROR=1 gt5_cockpit.cpp's wrapper of
//   that update (found there by shape in all five, the same wrapper PS3_OUTSIDE_FOV uses) calls
//   race_mirror_onboard_enter first: a camera whose byte is 0 gets 1, and keeps it while the switch is on (the
//   camera's slot 8, a reset, stores 0 there; the next update sets it again) [V: the game's only other stores to
//   +0x37C are that reset, the constructor 0x00529608 and the script handler]. With the switch off, a camera this
//   file set gets its 0 back at its next update. The byte's offset is read from the switch's own
//   `lbz r0,D(r3); cmpwi cr7,r0,0; bne cr7; ori rA,rS,0x14` (after an `ori rB,rS,4`), which must be found exactly
//   once (it is, in all five, D = 0x37C).
//   Why this cannot freeze the way v0.1.202 did: nothing the game planned is left out; the game is told before the
//   frame is planned, through a byte its own scripts set at any moment of a race, and the frame is then built as for
//   the roof view (which has no mirror). NOT verified: that replays use a camera whose update runs through the
//   wrapper (CameraOnboardImpl slot 29 calls the camera's 0x00527E28 directly; if its camera never runs the update,
//   the mirror there is drawn as in the game); what the HUD shows in the mirror's place.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ppu_context.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));
extern "C" double gt5_setting_float(const char* key, double if_unset);
extern "C" void gt5_settings_on_change(const char* key,
                                       void (*fn)(const char* key, const char* old_value, const char* new_value, void* user),
                                       void* user);
extern "C" int gt5_outside_fov_found(void);   // gt5_cockpit.cpp: the race camera's update is found and lifted (menu only)
extern "C" int gt5_cockpit_nomirror_wrap(void);   // gt5_cockpit.cpp [bumper]: 1 wrapped, 0 not found, -1 not lifted
extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp

namespace {

const uint32_t kImageLo = 0x00010000;
const uint32_t kImageHi = 0x02000000;

uint32_t rd32(uint32_t ea) { uint32_t v; memcpy(&v, vm_base + ea, 4); return __builtin_bswap32(v); }
// A guest object pointer worth reading through (the game's heap is at 0x60000000.. in this port).
bool obj_ptr(uint32_t ea) { return ea >= kImageLo && ea < 0xF0000000u && !(ea & 3); }

uint32_t s_car_mirrors;      // the car's mirror drawing (0x00304BD8 / 0x002C5FCC), 0 = not found
uint32_t s_view_off;         // car + this = its mirror view (0x1AD4 / 0x1BF4)
bool s_pinned;               // src/native/ppu_natives.txt's wrap:car_mirrors is in this build, on this function
volatile bool s_no_mirror;
bool s_said_live, s_said_skip;
bool s_said_live2, s_said_skip2;   // the second mirror drawing's own one-time lines
// [bumper]
uint32_t s_nodisp_off;       // the race camera + this = its noDispBackMirror byte (0x37C), 0 = not found
uint32_t s_nodisp_test;      // where the camera's view-flag switch tests it (only logged)
const int kHeld = 8;
uint32_t s_held[kHeld];      // cameras whose byte was set here (given back when the switch goes off)
int s_n_held, s_next_held;
bool s_said_bumper;
bool s_bumper_wrapped;       // the race camera's update asks race_mirror_onboard_enter first (stays once set)

// The race camera's view-flag switch: lbz r0,D(r3); cmpwi cr7,r0,0; bne cr7,..; ori rA,rS,0x14, with an
// ori rB,rS,4 (the same flags without 0x10) 4..11 words before. Exactly one in the executable, or 0.
uint32_t find_nodisp(uint32_t* test_at)
{
    uint32_t found = 0, off = 0;
    int n = 0;
    for (uint32_t a = kImageLo + 0x30; a + 4 <= kImageHi; a += 4) {
        const uint32_t w = rd32(a);
        if ((w >> 26) != 24 || (w & 0xFFFF) != 0x14) continue;              // ori rA,rS,0x14
        const uint32_t rs = (w >> 21) & 31;
        const uint32_t l = rd32(a - 12);
        if ((l & 0xFFFF0000u) != 0x88030000u) continue;                      // lbz r0,D(r3)
        const uint32_t d = l & 0xFFFF;
        if (d < 0x200 || d >= 0x800) continue;
        if (rd32(a - 8) != 0x2F800000u || (rd32(a - 4) & 0xFFFF0000u) != 0x409E0000u) continue;   // cmpwi; bne cr7
        bool four = false;
        for (uint32_t k = 4; k < 12 && !four; k++) {
            const uint32_t v = rd32(a - 4 * k);
            four = (v >> 26) == 24 && (v & 0xFFFF) == 4 && ((v >> 21) & 31) == rs;   // ori rB,rS,4
        }
        if (!four) continue;
        found = a - 12;
        off = d;
        n++;
    }
    if (n != 1) return 0;
    *test_at = found;
    return off;
}

// The shape in the head comment; exactly one function, or 0.
uint32_t find_car_mirrors(uint32_t* view_off)
{
    uint32_t found = 0, off = 0;
    int n = 0;
    for (uint32_t a = kImageLo + 0x68; a + 0x300 < kImageHi; a += 4) {
        const uint32_t x = rd32(a);
        if ((x & 0xFFFF0000u) != 0x80030000u) continue;                   // lwz r0,D(r3)
        const uint32_t d = x & 0xFFFF;
        if (d < 0x1800 || d >= 0x2000) continue;
        if (rd32(a + 4) != 0x2F800000u || (rd32(a + 8) & 0xFFFF0000u) != 0x419E0000u) continue;   // cmpwi; beq
        const uint32_t f = a - 0x68;
        if (rd32(f) != 0xF821FEE1u) continue;                              // stdu r1,-0x120(r1)
        bool pass_type = false, next_mirror = false;
        for (uint32_t b = a; b < a + 0x200 && !pass_type; b += 4) pass_type = rd32(b) == 0x20840003u;   // subfic r4,r4,3
        for (uint32_t b = a; b < a + 0x300 && !next_mirror; b += 4) {
            const uint32_t y = rd32(b);                                    // addi rX,rX,0xA4
            next_mirror = (y >> 26) == 14 && (y & 0xFFFF) == 0xA4 && ((y >> 21) & 31) == ((y >> 16) & 31);
        }
        if (!pass_type || !next_mirror) continue;
        found = f;
        off = d;
        n++;
    }
    if (n != 1) return 0;
    *view_off = off;
    return found;
}

void mirror_refresh()
{
    const bool off = gt5_setting_float("PS3_NO_MIRROR", 0.0) > 0.5;
    static bool said_rate;
    if (!said_rate && gt5_setting_float("PS3_MIRROR_RATE", 1.0) >= 1.5) {
        said_rate = true;
        fprintf(stderr, "[mirror] PS3_MIRROR_RATE does nothing in this version: the car's mirrors are drawn into the"
                        " picture itself, so they are either on or off (PS3_NO_MIRROR)\n");
    }
    // [bumper] The first time the switch is on, the race camera's update gets the wrapper that asks
    // race_mirror_onboard_enter first (it then stays, so that a byte set here is given back when the switch goes off).
    int cam = s_bumper_wrapped ? 1 : 0;
    if (off && s_nodisp_off && !s_bumper_wrapped) {
        cam = gt5_cockpit_nomirror_wrap();
        s_bumper_wrapped = cam == 1;
    }
    if (!s_pinned && cam != 1) {
        static bool said;
        if (off && !said) {
            said = true;
            fprintf(stderr, "[mirror] neither the car's mirror drawing (%s) nor the race camera's no-mirror byte (%s) can be"
                            " reached in this executable: PS3_NO_MIRROR ignored\n",
                    s_car_mirrors ? "not wrapped for this release" : "not found",
                    !s_nodisp_off ? "not found" : cam == 0 ? "the camera's update not found" : "the camera's update not lifted");
        }
    } else if (off != s_no_mirror) {
        char cockpit[96], bump[128];
        if (s_pinned)
            snprintf(cockpit, sizeof cockpit, "the car's mirror drawing 0x%08X, mirror view at car +0x%X", s_car_mirrors,
                     s_view_off);
        else
            snprintf(cockpit, sizeof cockpit, "not reached in this release");
        if (cam == 1)
            snprintf(bump, sizeof bump, "the race camera's own no-mirror byte +0x%X, read at 0x%08X", s_nodisp_off,
                     s_nodisp_test);
        else
            snprintf(bump, sizeof bump, "not reached (%s)",
                     !s_nodisp_off ? "the camera's byte not found" : cam == 0 ? "the camera's update not found"
                                                                          : "the camera's update not lifted");
        fprintf(stderr, "[mirror] rear-view mirrors: %s (cockpit view: %s; bumper view: %s)\n",
                off ? "off" : "as in the game", cockpit, bump);
    }
    s_no_mirror = off;   // the wrap exists only where the function is pinned, and the camera's byte only where found
}

void mirror_setting_changed(const char*, const char*, const char*, void*) { mirror_refresh(); }

void car_mirrors_loaded()
{
    s_car_mirrors = find_car_mirrors(&s_view_off);
    // [releases] Wrapped = the build has the wrap and it sits on the function found here. Until the overhaul this
    // compared with the two addresses the wrap's lines were made for (Europe 1.00 0x00304BD8, 2.11 0x002C5FCC):
    // the same answer there, and a line added for another release now counts without a change here.
    unsigned wrapped_at = 0;
    s_pinned = s_car_mirrors && gt5_ppu_hook_in_build("car_mirrors", &wrapped_at, nullptr) && wrapped_at == s_car_mirrors;
    s_nodisp_off = find_nodisp(&s_nodisp_test);   // [bumper]
    mirror_refresh();
    gt5_settings_on_change("PS3_NO_MIRROR", mirror_setting_changed, nullptr);
    gt5_settings_on_change("PS3_MIRROR_RATE", mirror_setting_changed, nullptr);
}

const int s_registered = (ps3_on_loaded(car_mirrors_loaded), 0);

}  // namespace

// The build-time wrap of the car's mirror drawing (src/native/ppu_natives.txt, wrap:car_mirrors), asked before
// every call: non-zero = the drawing is left out. r3 = the car (its CarGraphics), r4 = the drawing context.
extern "C" int gt5_pre_car_mirrors(ppu_context* ctx)
{
    if (!s_said_live) {              // proof in a player's log that the wrap is in their build
        s_said_live = true;
        fprintf(stderr, "[mirror] the car's mirror drawing (0x%08X) is wrapped in this build\n", s_car_mirrors);
    }
    if (!s_no_mirror) return 0;
    const uint32_t car = (uint32_t)ctx->gpr[3];
    // A car whose mirror view is unset: let the game take its own early return, so the line below only ever
    // appears when mirrors that would have been drawn are left out.
    if (s_view_off && obj_ptr(car) && rd32(car + s_view_off) == 0) return 0;
    if (!s_said_skip) {
        s_said_skip = true;
        fprintf(stderr, "[mirror] the car's rear-view mirrors are left out (car 0x%08X)\n", car);
    }
    return 1;
}
extern "C" void gt5_hook_car_mirrors(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}

// The second mirror drawing (src/native/ppu_natives.txt, wrap:car_mirror_simple: 00304FB8 Europe 1.00, 002C6328
// Europe 2.11), the one the car's pre-render takes when the car's byte +8 or its mirror object is unset. The same
// switch and the same guard: left out when PS3_NO_MIRROR=1 and the car's mirror view is set (otherwise the game's
// own early return would do it). The two one-time lines below are the proof in a player's log of which of the two
// drawings a run reached.
//
// v0.1.204: NOT left out any more. In v0.1.202 a player's game (Europe 2.11, JohnnyGusta, 7 Dec) froze every time
// the race switched to the bumper view with the switch on, right after "[mirror] the car's second mirror drawing is
// left out": the game asked for no new picture again and one thread spun. Why is not understood (the drawing's own
// early return skips the same calls, read in the 2.11 code), so the drawing runs as in the game again; the switch
// still leaves out the first drawing (the cockpit view's mirrors). The one-time line stays, to show in a report
// that the bumper view takes this path.
extern "C" int gt5_pre_car_mirror_simple(ppu_context* ctx)
{
    if (!s_said_live2) {
        s_said_live2 = true;
        fprintf(stderr, "[mirror] the car's second mirror drawing (the pre-render's other path) is reached in this build"
                        " (drawn as in the game)\n");
    }
    if (!s_no_mirror || s_said_skip2) return 0;
    const uint32_t car = (uint32_t)ctx->gpr[3];
    if (s_view_off && obj_ptr(car) && rd32(car + s_view_off) == 0) return 0;
    s_said_skip2 = true;
    fprintf(stderr, "[mirror] the car's second mirror drawing has a mirror view (car 0x%08X): drawn - the race camera's"
                    " no-mirror byte did not reach this view (%s)\n", car,
            s_nodisp_off ? "a camera whose update isn't wrapped, or the byte was set after the view was planned"
                         : "the byte isn't found in this executable");
    return 0;
}
extern "C" void gt5_hook_car_mirror_simple(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}

// Kept so that an older src/native/ppu_natives.txt (wrap:mirror_pass, v0.1.190-191) still links. It does nothing:
// the planar pass is the game's.
extern "C" int gt5_pre_mirror_pass(ppu_context*) { return 0; }
extern "C" void gt5_hook_mirror_pass(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t) {}

// [bumper] gt5_cockpit.cpp's wrapper of the race camera's update calls this first, with the camera (r3). The camera
// is alive here (it is its own update), so this is the only place its byte is written. Returns 1 when the byte is
// held at 1 for PS3_NO_MIRROR, else 0.
extern "C" int race_mirror_onboard_enter(uint32_t cam)
{
    if (!s_nodisp_off || !obj_ptr(cam)) return 0;
    unsigned char* const b = vm_base + cam + s_nodisp_off;
    int i = 0;
    while (i < s_n_held && s_held[i] != cam) i++;
    const bool held = i < s_n_held;
    if (s_no_mirror) {
        if (*b == 0) {
            *b = 1;
            if (!held) {   // the oldest entry (most likely a camera of an earlier race) gives up its place
                if (s_n_held < kHeld) s_held[s_n_held++] = cam;
                else s_held[s_next_held++ % kHeld] = cam;
            }
            if (!s_said_bumper) {
                s_said_bumper = true;
                fprintf(stderr, "[mirror] the bumper view's mirror is left out: the race camera's own no-mirror byte is set"
                                " (camera 0x%08X +0x%X)\n", cam, s_nodisp_off);
            }
        }
        return *b ? 1 : 0;
    }
    if (held) {
        if (*b == 1) *b = 0;
        s_held[i] = s_held[--s_n_held];
    }
    return 0;
}
// Nothing to do after the update: the byte is held while the switch is on.
extern "C" void race_mirror_onboard_leave(uint32_t, int) {}

// For the in-game menu: whether PS3_NO_MIRROR can act in this executable (the cockpit view's mirrors, the bumper
// view's mirror, or both).
extern "C" int gt5_mirror_found(void) { return s_pinned || (s_nodisp_off && gt5_outside_fov_found()) ? 1 : 0; }
