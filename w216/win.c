/* The game's window without the game: the real Vulkan backend, the real screen shape code and the real settings locks, on the
 * same threads and in the same order as the game has them, for a window that stops answering under GNOME on Wayland.
 *
 *   main     asks for the screen's shape (ps3_display_title_widens), then writes a line a second
 *   drawing  opens the window, draws, presents, takes the window's messages at most once a millisecond
 *   sound    starts SDL's sound part while the window opens
 *   pads     starts SDL's controllers, then reads them every 4 ms
 *
 *   win <seconds>      W_PADS=0, W_SOUND=0: without those threads. W_FRAME=<w>x<h>: the pictures' size (1920x1080).
 *
 * The colour of a picture says its number, so a picture of the screen says which one is shown. */
#include "ps3emu/ps3types.h"
#include "rsx_draw_engine.h"
#include "rsx_vulkan_backend.h"
#include "rsx_primitives.h"
#include "rsx_test_programs.h"
#include "display_aspect.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define GUEST_BYTES     (96u << 20)
#define GUEST_LOCAL_EA  (32u << 20)
u8* vm_base;
u32 ppu_vm_size;
u32 cellGcmResolveLocated(int local, u32 offset) { return local ? GUEST_LOCAL_EA + offset : offset; }
u32 cellGcmResolveIO(u32 offset) { return offset < GUEST_LOCAL_EA ? offset : 0; }
void cellGcm_replay_display_buffers_to_engine(void) {}
extern void gt5_sdl_init_lock(void);
extern void gt5_sdl_init_unlock(void);
extern void gt5_sdl_input_lock(void);
extern void gt5_sdl_input_unlock(void);

#define RT_AT 0x00100000u
#define VTX_AT 0x00100000u       /* main */
#define FP_AT  0x00080000u
static u32 fb(float f) { u32 u; memcpy(&u, &f, 4); return u; }
static void m(u32 method, u32 arg) { rsx_draw_engine_method(method, arg); }
static double now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1e6; }
static double t0;
static int on(const char* n, int d) { const char* e = getenv(n); return e && *e ? atoi(e) != 0 : d; }

static void target(u32 off, u32 w, u32 h, u32 pitch)
{
    m(0x0194, 0xFEED0000u); m(0x0198, 0xFEED0000u);
    m(0x0200, w << 16); m(0x0204, h << 16);
    m(0x0208, 8u | (2u << 5) | (1u << 8)); m(0x020C, pitch); m(0x0210, off);
    m(0x022C, pitch); m(0x0214, RT_AT + 0x1800000u); m(0x0220, 1u);
    m(0x08C0, w << 16); m(0x08C4, h << 16); m(0x0A00, w << 16); m(0x0A04, h << 16);
    m(0x0A20, fb((float)w * 0.5f)); m(0x0A24, fb((float)h * 0.5f)); m(0x0A28, fb(0.5f)); m(0x0A2C, 0);
    m(0x0A30, fb((float)w * 0.5f)); m(0x0A34, fb((float)h * -0.5f)); m(0x0A38, fb(0.5f)); m(0x0A3C, 0);
}
static void clear(u32 argb) { m(0x1D8C, 0xFFFFFF00u); m(0x1D90, argb); m(0x1D94, 0xF3u); }

/* A few triangles in a corner (test_vk_waits.c's): the renderer's batches, and the thread that records them, start with the first draw. */
static void put32(u32 ea, u32 v)
{ u8* p = vm_base + ea; p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static void programs(void)
{
    u8 b[48];
    rsx_test_vp_mov_out(b, 0, RSX_TEST_VP_SWZ_IDENT, 0, 0);
    rsx_test_vp_mov_out(b + 16, 8, RSX_TEST_VP_SWZ_IDENT, 7, 0);
    rsx_test_vp_mov_out(b + 32, 3, RSX_TEST_VP_SWZ_IDENT, 1, 1);
    m(0x1E9C, 0);
    for (u32 i = 0; i < 12; i++) { u32 w; memcpy(&w, b + 4u * i, 4); m(0x0B80u + i * 4u, w); }
    m(0x1EA0, 0);
    rsx_test_fp_mov_r0_col0(vm_base + FP_AT, RSX_TEST_FP_SWZ_IDENT);
    m(0x1FF0, (1u << 0) | (1u << 3) | (1u << 8)); m(0x1FF4, (1u << 0) | (1u << 14));
    for (u32 i = 0; i < 16; i++) m(0x1740 + 4u * i, 2u);
    m(0x1740, 2u | (4u << 4) | (32u << 8)); m(0x1680, 0x80000000u | VTX_AT);
    m(0x1760, 2u | (3u << 4) | (32u << 8)); m(0x16A0, 0x80000000u | (VTX_AT + 16u));
    m(0x174C, 4u | (4u << 4) | (32u << 8)); m(0x168C, 0x80000000u | (VTX_AT + 28u));
    m(0x0324, 0x01010101u); m(0x0310, 0); m(0x0A74, 0); m(0x0A70, 0);
}
static void quad(u32 q, float x0, float y0, float x1, float y1, u32 colour)
{
    const float px[4] = { x0, x1, x1, x0 }, py[4] = { y0, y0, y1, y1 };
    for (u32 v = 0; v < 4; v++) {
        const u32 at = VTX_AT + (q * 4u + v) * 32u;
        put32(at, fb(px[v])); put32(at + 4, fb(py[v])); put32(at + 8, fb(0.5f)); put32(at + 12, fb(1.0f));
        put32(at + 16, 0); put32(at + 20, 0); put32(at + 24, 0); put32(at + 28, colour);
    }
}
static void draw(u32 q, u32 n) { m(0x08E4, FP_AT | 2u); m(0x1D60, 0x40u); m(0x1808, 8u); m(0x1814, ((n * 4u - 1u) << 24) | (q * 4u)); m(0x1808, 0); }

static volatile unsigned s_shown, s_pumps, s_ready, s_quit;
static volatile double s_pump_worst, s_show_worst;

static void* drawing(void* u)
{
    (void)u;
    u32 w = 1920, h = 1080;
    const char* const f = getenv("W_FRAME");
    if (f) sscanf(f, "%ux%u", &w, &h);
    rsx_vulkan_backend_set_frame_size(w, h);
    if (rsx_vulkan_backend_init(1280, 720, "Gran Turismo 5 (window test)")) { printf("no Vulkan device\n"); fflush(stdout); _exit(3); }
    fprintf(stderr, "[w] %.0f ms: window open\n", now_ms() - t0);
    rsx_draw_engine_set_display_buffer(0, RSX_LOCATION_LOCAL, RT_AT, 8192u, w, h);
    if (getenv("W_WAIT")) usleep((unsigned)atoi(getenv("W_WAIT")) * 1000u);      /* the game loads before its first picture */
    programs();
    for (u32 q = 0; q < 8; q++) quad(q, 0.6f + 0.04f * (float)q, 0.8f, 0.63f + 0.04f * (float)q, 0.95f, 0xFFFFFFFFu);
    s_ready = 1;
    double next = now_ms(), pump = 0;
    for (unsigned n = 0;;) {
        double t = now_ms();
        if (t >= next) {
            next = t - next > 100.0 ? t + 16.683 : next + 16.683;
            target(RT_AT, w, h, 8192u);
            clear(0xFF000000u | ((n & 15u) * 16u + 8u) << 16 | ((n >> 4 & 15u) * 16u + 8u) << 8 | ((n >> 8 & 15u) * 16u + 8u));
            static int late = -1;            /* the game's first second is black pictures without a draw */
            if (late < 0) late = getenv("W_LATE") ? atoi(getenv("W_LATE")) : 0;
            for (u32 q = 0; n >= (unsigned)late && q < 8; q++) draw(q, 1);
            rsx_draw_engine_note_flip(0);
            rsx_vulkan_backend_present();
            const double d = now_ms() - t;
            if (d > s_show_worst) s_show_worst = d;
            s_shown = ++n;
        }
        t = now_ms();
        if (t >= pump) {
            pump = t + 1.0;
            static int deaf = -1;            /* the control: from this second on nobody asks for the window's events */
            if (deaf < 0) deaf = getenv("W_DEAF") ? atoi(getenv("W_DEAF")) : 0;
            const int rc = deaf && now_ms() - t0 > deaf * 1000.0 ? 0 : rsx_vulkan_backend_pump_messages();
            const double d = now_ms() - t;
            if (d > s_pump_worst) s_pump_worst = d;
            s_pumps++;
            if (rc != 0) { s_quit = 1; fprintf(stderr, "[w] the window was closed\n"); return NULL; }
        }
        usleep(1000);
    }
}

/* The game's own threads keep the processors busy: W_BUSY=<n> threads that work 3 ms of every 4. */
static void* busy(void* u)
{
    (void)u;
    for (;;) { const double t = now_ms(); while (now_ms() - t < 3.0) {} usleep(1000); }
}

static void SDLCALL quiet(void* u, Uint8* b, int n) { (void)u; memset(b, 0, (size_t)n); }
static void* sound(void* u)
{
    (void)u;
    usleep(60000);
    gt5_sdl_init_lock();
    const int r = SDL_InitSubSystem(SDL_INIT_AUDIO);
    gt5_sdl_init_unlock();
    SDL_AudioSpec a, g;
    memset(&a, 0, sizeof a);
    a.freq = 48000; a.format = AUDIO_F32SYS; a.channels = 2; a.samples = 256; a.callback = quiet;
    const SDL_AudioDeviceID d = r ? 0 : SDL_OpenAudioDevice(NULL, 0, &a, &g, 0);
    if (d) SDL_PauseAudioDevice(d, 0);
    fprintf(stderr, "[w] sound: %s, device %u\n", r ? SDL_GetError() : SDL_GetCurrentAudioDriver(), (unsigned)d);
    return NULL;
}

/* win_real: the game's own pad code, in place of the stand-in below */
extern void pad_poll_question(void) __attribute__((weak));

/* cellPad.c's reads: pad_init_backend, pad_poll_sdl2, and the keyboard as a pad (pad_poll_keyboard_sdl) */
static void* pads(void* u)
{
    (void)u;
    while (!s_ready) usleep(5000);
    if (pad_poll_question) {
        fprintf(stderr, "[w] pads: the game's own code\n");
        unsigned was = 0;
        for (;;) {
            pad_poll_question();
            int n = 0;
            const Uint8* const k = SDL_GetKeyboardFocus() ? SDL_GetKeyboardState(&n) : NULL;
            unsigned down = 0;
            for (int i = 0; k && i < n; i++) down += k[i] != 0;
            if (down && !was) fprintf(stderr, "[w] %.0f ms: a key is down\n", now_ms() - t0);
            was = down;
            usleep(4000);
        }
    }
    gt5_sdl_init_lock();
    if (SDL_WasInit(SDL_INIT_GAMECONTROLLER) == 0) {
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
    }
    gt5_sdl_init_unlock();
    double scan = 0;
    unsigned keys_seen = 0;
    for (;;) {
        SDL_Event ev[32];
        gt5_sdl_input_lock();
        SDL_GameControllerUpdate();
        while (SDL_PeepEvents(ev, 32, SDL_GETEVENT, SDL_JOYAXISMOTION, SDL_JOYAXISMOTION + 0xFF) > 0) {}
        if (now_ms() - scan > 1000.0) {
            scan = now_ms();
            const int n = SDL_NumJoysticks();
            for (int i = 0; i < n; i++) if (SDL_IsGameController(i)) (void)SDL_JoystickGetDeviceInstanceID(i);
        }
        gt5_sdl_input_unlock();
        if (SDL_WasInit(SDL_INIT_VIDEO) && SDL_GetKeyboardFocus()) {
            int n = 0;
            const Uint8* const k = SDL_GetKeyboardState(&n);
            (void)SDL_GetMouseState(NULL, NULL);
            unsigned down = 0;
            for (int i = 0; i < n; i++) down += k[i] != 0;
            if (down && !(keys_seen & 1u)) fprintf(stderr, "[w] %.0f ms: a key is down\n", now_ms() - t0);
            keys_seen = down ? 1u : 0u;
        }
        usleep(4000);
    }
}

int main(int argc, char** argv)
{
    const int secs = argc > 1 ? atoi(argv[1]) : 20;
    t0 = now_ms();
    setvbuf(stderr, NULL, _IOLBF, 0);
    if (!getenv("LD_RES_SCALE")) setenv("LD_RES_SCALE", "1", 1);
    vm_base = (u8*)calloc(1, GUEST_BYTES);
    if (!vm_base) return 2;
    ppu_vm_size = GUEST_BYTES;
    ps3_display_title_widens();                     /* with PS3_ASPECT=auto: SDL's video part on and off, here */
    fprintf(stderr, "[w] %.0f ms: shape %.4f\n", now_ms() - t0, (double)ps3_display_aspect());
    usleep(150000);
    pthread_t th;
    pthread_create(&th, NULL, drawing, NULL);
    if (on("W_SOUND", 1)) pthread_create(&th, NULL, sound, NULL);
    if (on("W_PADS", 1)) pthread_create(&th, NULL, pads, NULL);
    for (int i = 0; getenv("W_BUSY") && i < atoi(getenv("W_BUSY")); i++) pthread_create(&th, NULL, busy, NULL);
    { SDL_version v; SDL_GetVersion(&v); fprintf(stderr, "[w] SDL %d.%d.%d, %s\n", v.major, v.minor, v.patch, SDL_GetRevision()); }
    unsigned a = 0, b = 0;
    for (int i = 1; i <= secs && !s_quit; i++) {
        sleep(1);
        const unsigned s = s_shown, p = s_pumps;
        SDL_Window* w = NULL;
        for (Uint32 id = 1; s_ready && !w && id < 32; id++) w = SDL_GetWindowFromID(id);
        int ww = 0, wh = 0;
        if (w) SDL_GetWindowSize(w, &ww, &wh);
        int mx = -1, my = -1;
        if (w) SDL_GetMouseState(&mx, &my);
        fprintf(stderr, "[w] t=%d shown=%u (+%u) pumps=+%u worst: present %.0f ms, pump %.0f ms; window %dx%d flags 0x%X focus %d mouse %d,%d\n", i, s, s - a, p - b,
                s_show_worst, s_pump_worst, ww, wh, w ? (unsigned)SDL_GetWindowFlags(w) : 0u, w && SDL_GetKeyboardFocus() == w, mx, my);
        a = s; b = p; s_show_worst = s_pump_worst = 0;
    }
    fprintf(stderr, "[w] end\n");
    fflush(stderr);
    _exit(0);
}
