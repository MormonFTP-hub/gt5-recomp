// test_triple.cpp - the three screens round the player (gt5_triple.cpp, the runtime's rsx_eyes.c) without the game and without a picture:
//   - a place in the world is seen, through the widened projection and a screen's own turn, exactly where a straight line from the eye
//     through the real screens on the desk meets it, for desks of all sorts;
//   - no screen shows anything the game's wide projection leaves out;
//   - a zoomed camera stays as narrow as the game made it; a mirror, half a screen and rubbish are left alone;
//   - the camera's own function (the hook) and the wrapper after it don't widen twice; the numbers of the player count at once.
// Build: clang++ -std=c++17 -I<runtime>/libs/video -I<runtime>/runtime/ppu -I../src test_triple.cpp, and libs/video/rsx_eyes.c as C.
// Exit 0 = all right.
#include <stdlib.h>
#include <map>
#include <string>
#include "../src/gt5_triple.cpp"

static unsigned char s_mem[0x20000];
static std::map<std::string, double> s_set;
static int s_replay;
static float s_hidden, s_shape = 48.0f / 9.0f, s_finer = 1.0f;
static void (*s_loaded)(void);
static std::map<std::string, void (*)(const char*, const char*, const char*, void*)> s_told;
extern "C" {
unsigned char* vm_base = s_mem;
void ps3_on_loaded(void (*fn)(void)) { s_loaded = fn; }
int ps3_display_triple(float* hidden) { if (hidden) *hidden = s_hidden; return 1; }
float ps3_display_aspect(void) { return s_shape; }
double gt5_setting_float(const char* key, double unset) { return s_set.count(key) ? s_set[key] : unset; }
int gt5_setting_int(const char* key, int unset) { return s_set.count(key) ? (int)s_set[key] : unset; }
void gt5_settings_on_change(const char* key, void (*fn)(const char*, const char*, const char*, void*), void*) { s_told[key] = fn; }
int gt5_ppu_hook_in_build(const char*, unsigned* addr, int*) { *addr = 0x1234; return 1; }
int rsx_replay_on(void) { return s_replay; }
int gt5_freecam_on(void) { return 0; }
}
static int s_bad, s_n;
#define CHECK(ok, ...) do { s_n++; if (!(ok)) { if (s_bad++ < 20) { printf("WRONG: "); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static double R(double a, double b) { return a + (b - a) * rand() / RAND_MAX; }
static void projection(double high_deg, double shape, float m[16])
{
    memset(m, 0, 64);
    m[5] = (float)(1.0 / tan(high_deg * 0.5 / 57.29578)); m[0] = (float)(m[5] / shape);
    m[8] = 0.0004f; m[9] = -0.0003f; m[10] = -1.0004f; m[11] = -1.0f; m[14] = -0.4f;
}
static void set(const char* key, double v) { s_set[key] = v; s_told[key](key, "", "", nullptr); }

int main()
{
    g_gt5_triple_larger = [](float finer) { s_finer = finer; };
    s_loaded();
    CHECK(gt5_triple_on(), "not on");
    double worst = 0;
    int seen = 0, held = 0, longer = 0, nearer = 0;
    for (int desk = 0; desk < 400; desk++) {
        const double w = R(45, 90), d = R(40, 110), a = R(0, 65), b = desk % 3 ? R(0, 40) : 0, one = desk % 5 == 4 ? 64.0 / 27 : 16.0 / 9;
        s_hidden = desk % 4 == 3 ? (float)(b * 0.1 / w) : 0.0f;
        s_shape = (float)(one * (3 + 2 * s_hidden));
        set("PS3_TRIPLE_WIDTH", w); set("PS3_TRIPLE_DISTANCE", d); set("PS3_TRIPLE_ANGLE", a); set("PS3_TRIPLE_BEZEL", b);
        const double high = desk % 7 == 6 ? R(4, 15) : R(40, 70), h = w / one;
        s_replay = desk % 6 == 5;                                                  // there the game's view decides, wider ones too
        float m[16], own[16], mid[16];
        projection(high, s_shape, m);
        memcpy(own, m, sizeof own);
        CHECK(gt5_triple_widen(m, mid) == 1, "desk %d: not widened", desk);
        CHECK(m[8] == own[8] && m[9] == own[9] && m[10] == own[10] && m[11] == own[11] && m[14] == own[14], "more than the two scales changed");
        CHECK(m[0] <= mid[0] && m[5] <= mid[5] && s_finer >= 1.0f && fabs(s_finer - mid[5] / m[5]) < 1e-4, "the middle screen sees more than the whole");
        const double zoom = 0.5 * h * own[5], eye = 0.5 * h * mid[5];               // cm: how far the eye is in the picture that was made
        const double least = s_replay ? zoom : fmax(d, zoom);
        CHECK(eye > least * 0.999, "nearer than asked: %.1f of %.1f", eye, least);
        if (zoom > d * 1.001) held++;
        if (eye > least * 1.001) longer++;
        else nearer += s_replay && eye < d * 0.999;
        rsx_eyes e;
        CHECK(rsx_eyes_find(m[0], m[5], &e), "the renderer isn't told");
        float again[16];
        memcpy(again, m, sizeof again);
        // places all over: where the line from the eye meets the screens, in centimetres on the desk
        const double g = b * 0.1, c = cos(a / 57.29578), s = sin(a / 57.29578);
        for (int k = 0; k < 300; k++) {
            const double x = R(-3, 3), y = R(-0.7, 0.7), W = R(-0.5, 1), z = R(1, 300);     // right, up, ahead
            for (int i = 0; i < 3; i++) {
                double u, v, side = i - 1.0;                                             // across the screen from its middle, up it
                if (i == 1) { if (W <= 1e-3) continue; u = x / W * eye; v = y / W * eye; }
                else {                                                                   // the frames meet at (w/2 + g/2, eye): each half lies in its own screen, turned by a
                    const double X = x * side, ex = (w + g) * 0.5, nx = s, nz = c;
                    const double t = (ex * nx + eye * nz) / (X * nx + W * nz);
                    if (X * nx + W * nz <= 1e-3 || t <= 0) continue;
                    u = side * ((X * t - ex) * c - (W * t - eye) * s - (w + g) * 0.5); v = y * t;
                }
                if (fabs(u) > w * 0.5 || fabs(v) > h * 0.5) continue;
                // the renderer's way: the screen's rows, on the place in the camera's frame
                const rsx_eye& q = e.eye[i];
                const double fx = x * z, fy = y * z, fw = W * z;
                CHECK(fw > 0 && fabs(x * z * m[0]) <= fw * 1.0001 && fabs(y * z * m[5]) <= fw * 1.0001, "desk %d: screen %d shows what the game leaves out", desk, i);
                const double pw = q.w[0] * fx + q.w[1] * fy + q.w[2] * fw, px = (q.x[0] * fx + q.x[1] * fy + q.x[2] * fw) / pw, py = (q.y[0] * fx + q.y[1] * fy + q.y[2] * fw) / pw;
                const double all = w * (3 + 2 * s_hidden), at = (px * 0.5 + 0.5) * all, want = all * 0.5 + side * (w + s_hidden * w) + u;
                const double off = fmax(fabs(at - want), fabs(py * h * 0.5 - v));
                worst = fmax(worst, off); seen++;
            }
        }
    }
    CHECK(worst < 0.01, "a place is drawn %.3f cm beside where the eye sees it", worst);

    // left alone
    float m[16], was[16];
    for (int k = 0; k < 4; k++) {
        projection(50, s_shape * (k == 0 ? 0.5 : k == 1 ? 1.05 : 1.0), m);
        if (k == 2) m[5] = NAN;
        if (k == 3) m[0] = m[5] = 0;
        memcpy(was, m, sizeof was);
        CHECK(!gt5_triple_widen(m, nullptr) && !memcmp(m, was, sizeof m), "changed what isn't the whole picture (%d)", k);
    }
    // the hook: the game's numbers in memory, the other way round
    s_shape = 48.0f / 9.0f; s_hidden = 0; set("PS3_TRIPLE_WIDTH", 60);
    projection(50, s_shape, m);
    for (int i = 0; i < 16; i++) wr(0x11000 + 4 * i, m[i]);
    gt5_triple_later(1); gt5_hook_cam_projection(nullptr, 0x11000, 0, 0, 0); gt5_triple_later(0);
    CHECK(rd(0x11000) == m[0], "widened although its wrapper does it later");
    gt5_hook_cam_projection(nullptr, 0x11000, 0, 0, 0);
    float t[16];
    memcpy(t, m, sizeof t);
    gt5_triple_widen(t, nullptr);
    CHECK(rd(0x11000) == t[0] && rd(0x11014) == t[5] && rd(0x11020) == m[8] && rd(0x11038) == m[14], "the hook and the wrapper don't agree");
    gt5_hook_cam_projection(nullptr, 0x8, 0, 0, 0); gt5_hook_cam_projection(nullptr, 0x11002, 0, 0, 0);
    CHECK(seen > 10000 && held > 20 && longer > 20 && nearer > 5, "too few cases: %d places, %d zoomed, %d farther, %d wider in a replay", seen, held, longer, nearer);
    s_replay = 0;
    printf("%d checks, %d places on the screens, at most %.4f cm beside where the eye sees them; %d of 400 views were zoomed ones, %d wanted a farther eye, %d were a replay's wider ones: %s\n",
           s_n, seen, worst, held, longer, nearer, s_bad ? "WRONG" : "all right");
    return s_bad != 0;
}
