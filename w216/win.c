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
    s_ready = 1;
    double next = now_ms(), pump = 0;
    for (unsigned n = 0;;) {
        double t = now_ms();
        if (t >= next) {
            next = t - next > 100.0 ? t + 16.683 : next + 16.683;
            target(RT_AT, w, h, 8192u);
            clear(0xFF000000u | ((n & 15u) * 16u + 8u) << 16 | ((n >> 4 & 15u) * 16u + 8u) << 8 | ((n >> 8 & 15u) * 16u + 8u));
            rsx_draw_engine_note_flip(0);
            rsx_vulkan_backend_present();
            const double d = now_ms() - t;
            if (d > s_show_worst) s_show_worst = d;
            s_shown = ++n;
        }
        t = now_ms();
        if (t >= pump) {
            pump = t + 1.0;
            const int rc = rsx_vulkan_backend_pump_messages();
            const double d = now_ms() - t;
            if (d > s_pump_worst) s_pump_worst = d;
            s_pumps++;
            if (rc != 0) { s_quit = 1; fprintf(stderr, "[w] the window was closed\n"); return NULL; }
        }
        usleep(1000);
    }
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

/* cellPad.c's reads: pad_init_backend, pad_poll_sdl2, and the keyboard as a pad (pad_poll_keyboard_sdl) */
static void* pads(void* u)
{
    (void)u;
    while (!s_ready) usleep(5000);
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
    unsigned a = 0, b = 0;
    for (int i = 1; i <= secs && !s_quit; i++) {
        sleep(1);
        const unsigned s = s_shown, p = s_pumps;
        SDL_Window* const w = s_ready ? SDL_GetWindowFromID(1) : NULL;
        int ww = 0, wh = 0;
        if (w) SDL_GetWindowSize(w, &ww, &wh);
        fprintf(stderr, "[w] t=%d shown=%u (+%u) pumps=+%u worst: present %.0f ms, pump %.0f ms; window %dx%d flags 0x%X focus %d\n", i, s, s - a, p - b,
                s_show_worst, s_pump_worst, ww, wh, w ? (unsigned)SDL_GetWindowFlags(w) : 0u, w && SDL_GetKeyboardFocus() == w);
        a = s; b = p; s_show_worst = s_pump_worst = 0;
    }
    fprintf(stderr, "[w] end\n");
    fflush(stderr);
    _exit(0);
}
