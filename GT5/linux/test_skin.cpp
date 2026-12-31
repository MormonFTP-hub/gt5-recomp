// test_skin.cpp - sharper pictures for the cars of the older games (gt5_skin*.h, gt5_skincar.cpp, the runtime's rsx_texmade.c), without the game:
// pictures drawn here, a car's file made up here, a folder of its own, and a renderer that only keeps what it is sent.
//   test_skin              all of it
//   test_skin <car file>.. the same promises on real cars (never shipped, the player's own)
// Build: clang++ -std=c++17 -O2 -I<runtime>/include -I<runtime>/libs/video test_skin.cpp <runtime>/libs/video/rsx_texmade.c. Exit 0 = all right.
#include "../src/gt5_skincar.cpp"

#include <math.h>

#include <functional>

#include <random>

static int s_bad, s_n, s_race = -1;
static void check(const char* what, bool ok, double v = 0) { s_n++; if (!ok) { s_bad++; printf("  WRONG %s (%.6g)\n", what, v); } }

extern "C" {
unsigned s_mb = 8192; int s_shared;
int rsx_card_known(char*, size_t, unsigned* mb, int* shared) { *mb = s_mb; *shared = s_shared; return 1; }
int cellPad_race_pause_state(void) { return s_race; }
size_t gt5_setting_str(const char*, char* o, size_t n) { if (n) *o = 0; return 0; }
uint64_t rsx_texpack_hash(const uint8_t* d, uint32_t row, uint32_t rows, uint32_t, uint32_t tag, uint32_t w, uint32_t h, uint32_t) { return skin::check_of(d, (size_t)row * rows) ^ tag ^ (uint64_t)w << 20 ^ (uint64_t)h << 40; }
}

// ---- pictures: borders at every angle, a thin line, a disc; the mask with a hole that has a dull frame
struct Made { skin::Picture colour, mask; };
static Made draw_one(int w, int h, float turn)
{
    Made m;
    m.colour.w = m.mask.w = w; m.colour.h = m.mask.h = h;
    m.colour.parts = 3; m.mask.parts = 4;
    m.colour.p.assign((size_t)w * h * 4, 255); m.mask.p.assign((size_t)w * h * 4, 255);
    const float c = cosf(turn), s = sinf(turn);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const float X = x + 0.5f - w * 0.5f, Y = y + 0.5f - h * 0.5f, across = X * s - Y * c, r = sqrtf((X + w * 0.25f) * (X + w * 0.25f) + Y * Y);
        const uint8_t red[3] = { 200, 20, 24 }, white[3] = { 236, 236, 230 }, dark[3] = { 40, 40, 44 };
        const uint8_t* k = across > 0 ? red : white;
        if (fabsf(across + w * 0.2f) < 0.5f) k = dark;                              // a panel gap in the white
        uint8_t* q = &m.colour.p[((size_t)y * w + x) * 4];
        memcpy(q, k, 3);
        uint8_t* a = &m.mask.p[((size_t)y * w + x) * 4];
        a[0] = a[1] = a[2] = 128;
        a[3] = r < h * 0.2f ? 0 : r < h * 0.2f + 1.5f ? 69 : 255;                       // a window, its rubber, paint
    }
    return m;
}
static void promises(const std::vector<skin::Picture>& old, const std::vector<skin::Picture>& neu, int S, const char* what, double most = 3.0)
{
    double away = 0, n = 0; long alien = 0, lost = 0;
    for (size_t i = 0; i < old.size(); i++) {
        const skin::Picture &o = old[i], &q = neu[i];
        if (q.w != o.w * S || q.h != o.h * S) { check(what, false, q.w); return; }
        for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) for (int c = 0; c < o.parts; c++) {
            int lo = 255, hi = 0, sum = 0;
            for (int j = std::max(y - 2, 0); j <= std::min(y + 2, o.h - 1); j++) for (int k = std::max(x - 2, 0); k <= std::min(x + 2, o.w - 1); k++) { const int v = o.p[((size_t)j * o.w + k) * 4 + c]; lo = std::min(lo, v); hi = std::max(hi, v); }
            for (int j = 0; j < S; j++) for (int k = 0; k < S; k++) { const int v = q.p[((size_t)(y * S + j) * q.w + x * S + k) * 4 + c]; sum += v; alien += v < lo - 1 || v > hi + 1; }
            const int was = o.p[((size_t)y * o.w + x) * 4 + c];
            away += fabs((double)sum / (S * S) - was); n++;
            if (c == 3 && was <= 5 && hi <= 5) { lost += sum > 0; }        // the middle of a hole
        }
    }
    check((std::string(what) + ": a colour that was not there").c_str(), alien == 0, (double)alien);
    check((std::string(what) + ": made small again it is another picture").c_str(), away / n < most, away / n);
    check((std::string(what) + ": a hole is filled").c_str(), lost == 0, (double)lost);
}
// What went wrong on a real car once (a yellow one with outlined letters): black letters with a grey rim one point wide, and two dark stripes
// with one point of yellow between them.
static void lettering()
{
    const int w = 96, h = 64, S = 4;
    const uint8_t yellow[3] = { 241, 182, 8 }, grey[3] = { 200, 200, 200 }, black[3] = { 16, 12, 8 };
    std::vector<uint8_t> kind((size_t)w * h);                                    // 0 yellow, 1 rim, 2 letter, 3 the stripe's gap
    for (int y = 12; y < 40; y++) for (int x = 10; x < 34; x++) {                // an E
        const bool bar = y < 18 || y >= 34 || (y >= 23 && y < 29);
        if (x < 18 || (bar && (x < 28 || y < 18 || y >= 34))) kind[(size_t)y * w + x] = 2;
    }
    for (int y = 12; y < 40; y++) for (int x = 48; x < 74; x++) if (fabsf(x - 54 - (y - 12) * 0.4f) < 4) kind[(size_t)y * w + x] = 2;       // a slanting bar
    for (int y = 1; y + 1 < h; y++) for (int x = 1; x + 1 < w; x++) if (!kind[(size_t)y * w + x]) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (kind[(size_t)(y + j) * w + x + i] == 2) kind[(size_t)y * w + x] = 1;
    for (int x = 4; x < 92; x++) { const int y = 44 + (int)(x * 0.17f); for (int k = 0; k < 6; k++) kind[(size_t)(y + k) * w + x] = k == 2 ? 3 : 2; }
    skin::Picture o; o.w = w; o.h = h; o.parts = 3; o.p.assign((size_t)w * h * 4, 255);
    for (int i = 0; i < w * h; i++) memcpy(&o.p[(size_t)i * 4], kind[i] == 1 ? grey : kind[i] == 2 ? black : yellow, 3);
    std::vector<skin::Picture> old(1, o), neu = old;
    skin::redraw(neu, S);
    promises(old, neu, S, "letters with a rim", 5.0);                        // nothing but borders in it
    long dark = 0, all = 0, weak = 0, rims = 0, strayed = 0; double gap = 0, gaps = 0;
    for (int y = 1; y + 1 < h; y++) for (int x = 1; x + 1 < w; x++) {
        const int k = kind[(size_t)y * w + x]; int red = 0, blue = 0, low = 255; bool letter = false;
        for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { const uint8_t* v = &neu[0].p[((size_t)(y * S + j) * w * S + x * S + i) * 4]; red += v[0]; blue += v[2]; low = std::min(low, (int)v[0]); }
        red /= S * S; blue /= S * S;
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) letter |= kind[(size_t)(y + j) * w + x + i] == 2;
        if (!k && !letter) { all++; dark += low < 150; strayed += blue > 120; }                 // yellow that touches no letter; half a point is what a border may move
        if (k == 1 && x < 34) { rims++; weak += blue < 90; }                                    // the E's rim
        if (k == 3 && x > 12 && x < 84) { gap += red; gaps++; }
    }
    check("a dark hair beside a letter's rim", dark == 0, (double)dark / all);
    check("a letter's rim left its place", strayed == 0, (double)strayed / all);
    check("a letter's rim is gone in places", weak * 50 <= rims, (double)weak / rims);
    check("two stripes ran into one", gap / gaps > 0.6 * 241, gap / gaps);
    // writing so small that every old point says something: made small again it must be the same writing
    std::mt19937 rng(11);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { uint8_t v = 170; if (y >= 20 && y < 30) v = 60; if (y >= 23 && y < 27 && x > 8 && x < 88) v = (rng() & 3) < 2 ? 130 : 60; for (int c = 0; c < 3; c++) o.p[((size_t)y * w + x) * 4 + c] = v; }
    old.assign(1, o); neu = old; skin::redraw(neu, S);
    double off = 0, n = 0;
    for (int y = 23; y < 27; y++) for (int x = 9; x < 88; x++) { int s = 0; for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) s += neu[0].p[((size_t)(y * S + j) * w * S + x * S + i) * 4]; off += fabs((double)s / (S * S) - o.p[((size_t)y * w + x) * 4]); n++; }
    check("small writing got weaker", off / n < 8, off / n);
    printf("small writing: %.1f away from the old one, of 70\n", off / n);
    // a border whose half-tone is a row of dots: white, by turns grey and black, black
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int c = 0; c < 3; c++) o.p[((size_t)y * w + x) * 4 + c] = x < 40 ? 220 : x > 40 ? 20 : y & 1 ? 20 : 130;
    old.assign(1, o); neu = old; skin::redraw(neu, S);
    int least = 255, most = 0; for (int y = 10 * S; y < 50 * S; y++) { int s = 0; for (int x = 39 * S; x < 42 * S; x++) s += neu[0].p[((size_t)y * w * S + x) * 4]; least = std::min(least, s / (3 * S)); most = std::max(most, s / (3 * S)); }
    check("a border of dots stays dotted", most - least <= 4, most - least);
    printf("letters: rim weak at %ld of %ld points, gap between two stripes %.0f of 241\n", weak, rims, gap / gaps);
}

// lines that run level: they have no steps, so they must stay in their row whatever touches their ends
static void level_lines()
{
    const int w = 160, h = 48, S = 4; skin::Picture o; o.w = w; o.h = h; o.parts = 3; o.p.assign((size_t)w * h * 4, 255);
    auto set = [&](int x, int y, int v) { for (int c = 0; c < 3; c++) o.p[((size_t)y * w + x) * 4 + c] = (uint8_t)v; };
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {                    // stripes that end just above a light line; from 100 on everything one row off
        int v = 120; if (x < 100) { if (y < 22) v = x < 30 ? 50 : x < 44 ? ((x == 33 || x == 36 || x == 39 || x == 41 || x == 43) ? 190 : 50) : 190; else if (y == 23 && x != 90) v = 180; if (y == 21 && x > 30 && x < 46) v = x & 1 ? 50 : 190; }
        else if (y == 22 || y == 24) v = 180;
        set(x, y, v);
    }
    std::vector<skin::Picture> old(1, o), neu = old; skin::redraw(neu, S); promises(old, neu, S, "level lines", 5.0);
    auto at = [&](int x, int y) { return (int)neu[0].p[((size_t)y * w * S + x) * 4]; };
    double worst = 0, second = 0; int gap = 0;
    for (int x = 4 * S; x < 156 * S; x++) {
        const int c = x / S; if ((c >= 87 && c <= 107)) continue; const int row = c < 100 ? 23 : 24; double m = 0, q = 0; for (int y = row * S - 2; y < (row + 1) * S + 2; y++) { const double v = std::max(at(x, y) - 120, 0) * (y < row * S && c < 100 ? 0 : 1); m += v; q += v * (y + 0.5); }
        if (m <= 0) { worst = 9; continue; } if (c > 46 || c < 28) worst = std::max(worst, fabs(q / m / S - row - 0.5)); if (c < 87) for (int y = 24 * S + S / 2; y < 28 * S; y++) second = std::max(second, (double)(at(x, y) - 120));
    }
    for (int i = 0; i < S; i++) gap += at(90 * S + 1, 23 * S + i) / (2 * S) + at(90 * S + 2, 23 * S + i) / (2 * S);
    check("a level line left its row", worst < 0.2, worst); check("a level line got a second one", second < 12, second); check("the gap in a level line is closed", gap < 140, gap);
    // a thin frame with round corners that another line crosses: it must stay closed, and round
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        auto frame = [&](double X, double Y) { const double dx = std::max(fabs(X - 60.5) - 38, 0.0), dy = std::max(fabs(Y - 22.5) - 12, 0.0), d = dx > 0 && dy > 0 ? hypot(dx, dy) : std::max(dx, dy); return fabs(d - 5); };
        double in = 0; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) in += frame(x + (i + 0.5) / 4, y + (j + 0.5) / 4) < 0.5; set(x, y, x > 8 && x < 112 && y == 30 ? 90 : (int)(200 - 150 * in / 16));
    }
    old.assign(1, o); neu = old; skin::redraw(neu, S); int torn = 0, round = 0; double away = 0;
    for (int k = 0; k < 720; k++) {                                                // out from the middle: how dark it gets, and where the middle of the dark lies
        const double a = k * 3.14159265 / 360, c = cos(a), n = sin(a); double best = 255, m = 0, q = 0; bool crossed = false;
        for (double r = 8; r < 60; r += 0.05) {
            const double X = 60.5 + c * r, Y = 22.5 + n * r, dx = std::max(fabs(X - 60.5) - 38, 0.0), dy = std::max(fabs(Y - 22.5) - 12, 0.0), d = (dx > 0 && dy > 0 ? hypot(dx, dy) : std::max(dx, dy)) - 5; if (fabs(d) > 1.5) continue;
            crossed |= Y > 27 && Y < 34; const double v = at((int)(X * S), (int)(Y * S)); best = std::min(best, v); m += std::max(190 - v, 0.0); q += std::max(190 - v, 0.0) * d;
        }
        if (crossed || m <= 0) { torn += !crossed; continue; } round++; torn += best > 110; away = std::max(away, fabs(q / m));
    }
    check("a thin frame is torn", torn == 0, (double)torn / round); check("a thin frame left its place", away < 0.7, away); printf("frame: torn at %d of %d places, %.2f old points off at most\n", torn, round, away);
    // the same with sharp corners, once closed and once crossed by another line: the corners must stay sharp
    int soft_corner = 0; for (int way = 0; way < 2; way++) {
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const bool in = x >= 20 && x <= 90 && y >= 8 && y <= 40; set(x, y, in && (x == 20 || x == 90 || y == 8 || y == 40) ? 50 : way && y == 24 && x > 4 && x < 130 ? 90 : 200); }
        old.assign(1, o); neu = old; skin::redraw(neu, S); promises(old, neu, S, "a frame with sharp corners", 5.0);
        for (int k = 0; k < 4; k++) soft_corner = std::max(soft_corner, at((k & 1 ? 90 : 20) * S + (k & 1 ? 2 : 1), (k & 2 ? 40 : 8) * S + (k & 2 ? 2 : 1)));
    }
    check("a sharp corner of a frame got round", soft_corner < 90, soft_corner);
    // the mask of a part with round corners, one empty row, and the next piece of the picture: the empty row must stay empty over its whole width
    o.parts = 4; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        set(x, y, 14); int m = 255; const int in = std::min(x - 10, 60 - x);     // how far from the part's left or right end
        if (y == 33) m = 0; else if (y < 33 && y > 21) { m = in < 0 ? 0 : 255; if (y == 32 || y == 22) m = in < 3 ? 0 : std::min(255, (in - 3) * 13); else if (y == 31 || y == 23) m = in < 0 ? 0 : std::min(255, in * 60); } else if (y == 21) m = 0;
        o.p[((size_t)y * w + x) * 4 + 3] = (uint8_t)m;
    }
    old.assign(1, o); neu = old; skin::redraw(neu, S); int hair = 0, all = 0;
    for (int x = 12 * S; x < 58 * S; x++) for (int y = 33 * S + 1; y < 34 * S - 1; y++) { hair += neu[0].p[((size_t)y * w * S + x) * 4 + 3] > 128; all++; }
    check("the neighbour shows in an empty row of a mask", hair == 0, (double)hair / all);
    printf("level lines: %.2f old points off at most; empty row of a mask closed at %d of %d points\n", worst, hair, all);
}
static double s_was, s_now;
// a flap's edge: a light ring in the mask. In the colours it is one dark line on the right half and two on the left half, with the ring between them
static void rings()
{
    const int w = 64, h = 64, S = 4; skin::Picture o; o.w = w; o.h = h; o.parts = 4; o.p.assign((size_t)w * h * 4, 255);
    auto away = [](double X, double Y) { const double dx = std::max(fabs(X - 30.5) - 13, 0.0), dy = std::max(fabs(Y - 28.5) - 9, 0.0); return (dx > 0 && dy > 0 ? hypot(dx, dy) : std::max(dx, dy)) - 6; };
    int torn = 0, lost = 0, all = 0; std::vector<skin::Picture> old, neu; for (int uneven = 0; uneven < 3; uneven++) {
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const bool dull = uneven && ((y < 18 && (uneven < 2 || x > 18)) || x > 40); double one = 0, two = 0; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { const double d = away(x + (i + 0.5) / 4, y + (j + 0.5) / 4); one += fabs(d) < (dull && uneven == 2 ? 1.0 : 0.5); two += fabs(fabs(d) - 1) < 0.5; }
        uint8_t* p = &o.p[((size_t)y * w + x) * 4]; p[0] = p[1] = p[2] = (uint8_t)(187 - 87 * (x < 30 && !(uneven == 2 && y < 20) ? two : one) / 16); p[3] = (uint8_t)((dull ? 90 : 200) * one / 16);
    }
    old.assign(1, o); neu = old; skin::redraw(neu, S); promises(old, neu, S, "a ring in the mask", 5.0);
    for (int k = 0; k < 720; k++) {
        const double a = k * 3.14159265 / 360, c = cos(a), n = sin(a); int ring = 0, in = 255, out = 255; bool weak = false; if (fabs(c) < 0.1) continue;
        for (double r = 4; r < 40; r += 0.05) { const double X = 30.5 + c * r, Y = 28.5 + n * r, d = away(X, Y); if (fabs(d) > 1.5) continue; weak |= uneven && (Y < 18 || X > 40); const uint8_t* q = &neu[0].p[((size_t)(Y * S) * w * S + (size_t)(X * S)) * 4]; ring = std::max(ring, (int)q[3]); if (d < -0.4) in = std::min(in, (int)q[0]); if (d > 0.4) out = std::min(out, (int)q[0]); }
        all++; torn += ring < (weak ? 40 : 110); if (c < -0.1 && (uneven < 2 || n > -0.3)) lost += in > 145 || out > 145;
    } }
    check("a ring in the mask is torn", torn == 0, torn); check("two lines beside a ring became one", lost == 0, lost);
    // gaps in a mask: one empty point high, and two. The game leaves out what is under 0.25, and it blends between points: half a point is seen of the first, one and a half of the second
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { uint8_t* p = &o.p[((size_t)y * w + x) * 4]; p[0] = p[1] = p[2] = 90; p[3] = (y == 12 && x % 20 < 14) || y == 40 || y == 41 ? 10 : 255; }
    old.assign(1, o); neu = old; skin::redraw(neu, S); int thin = 0, wide = 99;
    for (int x = 4 * S; x < 12 * S; x++) { int a = 0, b = 0; for (int y = 8 * S; y < 16 * S; y++) a += neu[0].p[((size_t)y * w * S + x) * 4 + 3] < 64; for (int y = 36 * S; y < 46 * S; y++) b += neu[0].p[((size_t)y * w * S + x) * 4 + 3] < 64; thin = std::max(thin, a); wide = std::min(wide, b); }
    check("a thin gap in a mask became a hole", thin <= S / 2, thin); check("a wide gap in a mask closed", wide >= S * 3 / 2, wide);
    printf("ring in the mask: torn at %d of %d places, its two lines lost at %d; a thin gap is %d of %d points high, a wide one %d of %d\n", torn, all, lost, thin, S, wide, 2 * S);
}

static void pictures()
{
    for (int S = 2; S <= 4; S += 2) for (float turn = 0.03f; turn < 3.1f; turn += 0.43f) {
        const Made m = draw_one(128, 64, turn);
        std::vector<skin::Picture> old{ m.colour, m.mask }, neu = old;
        skin::redraw(neu, S);
        promises(old, neu, S, "a drawn picture");
        // the border between red and white: how far beside the straight line it runs, in old points
        auto beside = [&](const skin::Picture& q, int z) {
            const float c = cosf(turn), t = sinf(turn);
            double off = 0; long n = 0;
            for (int y = 8 * S; y < 56 * S; y++) for (int x = 40 * S; x < 88 * S; x++) {
                const float X = (x + 0.5f) / S - 64, Y = (y + 0.5f) / S - 32, across = X * t - Y * c;
                if (fabsf(across) > 3) continue;
                if ((q.p[((size_t)(y / z) * q.w + x / z) * 4 + 1] < 128) != (across > 0)) off++;
                n++;
            }
            return off / n * 6;
        };
        const double was = beside(old[0], S), now = beside(neu[0], 1);
        s_was += was; s_now += now;
        // A border under about 5 degrees has one step in a dozen points or more: from near by that is a corner like any other, and it stays one.
        const bool flat = fabsf(sinf(turn)) < 0.09f || fabsf(cosf(turn)) < 0.09f;
        check(flat ? "a nearly level border got worse" : "the border is not straight", now < (flat ? was : 0.08), now);
    }
    printf("borders: %.3f old points beside the straight line on average, %.3f before\n", s_now / 16, s_was / 16);
    check("borders are straighter than before", s_now < s_was * 0.5, s_now / s_was);
    lettering(); level_lines();
    // plain and noise go through unharmed
    std::mt19937 rng(3);
    std::vector<skin::Picture> a(1), b;
    a[0].w = 64; a[0].h = 32; a[0].parts = 4; a[0].p.resize(64 * 32 * 4);
    for (uint8_t& v : a[0].p) v = (uint8_t)rng();
    b = a; skin::redraw(b, 4);
    { long alien = 0; for (int y = 0; y < 32; y++) for (int x = 0; x < 64; x++) for (int c = 0; c < 4; c++) { int lo = 255, hi = 0; for (int j = std::max(y - 2, 0); j <= std::min(y + 2, 31); j++) for (int k = std::max(x - 2, 0); k <= std::min(x + 2, 63); k++) { const int v = a[0].p[(j * 64 + k) * 4 + c]; lo = std::min(lo, v); hi = std::max(hi, v); } for (int j = 0; j < 4; j++) for (int k = 0; k < 4; k++) { const int v = b[0].p[((y * 4 + j) * 256 + x * 4 + k) * 4 + c]; alien += (v < lo - 1 || v > hi + 1) && !(c == 3 && a[0].p[(y * 64 + x) * 4 + 3] <= 5); } } check("noise: a colour that was not there", alien == 0, (double)alien); }
    for (uint8_t& v : a[0].p) v = 77;
    b = a; skin::redraw(b, 4);
    { bool same = true; for (uint8_t v : b[0].p) same &= v == 77; check("one colour stays one colour", same); }
    // smaller versions: a dull frame beside a hole must not fall under what the game leaves out
    uint8_t s[16 * 4], o[4 * 4];
    for (int i = 0; i < 16; i++) { s[i * 4] = s[i * 4 + 1] = s[i * 4 + 2] = 90; s[i * 4 + 3] = i % 4 < 1 ? 0 : 69; }
    skin::halve(s, 4, 4, o, true);
    check("a frame beside a hole", o[3] >= 65 && o[7] >= 65, o[3]);
    for (int i = 0; i < 16; i++) s[i * 4 + 3] = i % 2 && i / 4 % 2 ? 69 : 0;
    skin::halve(s, 4, 4, o, true);
    check("a hole with a speck in it", o[3] == 0, o[3]);
}

// ---- a car's file, made up: `sets` surfaces with a colour picture and a mask each
static void w32(std::vector<uint8_t>& f, size_t at, uint32_t v) { for (int i = 0; i < 4; i++) f[at + i] = (uint8_t)(v >> (24 - 8 * i)); }
static void w16(std::vector<uint8_t>& f, size_t at, uint32_t v) { f[at] = (uint8_t)(v >> 8); f[at + 1] = (uint8_t)v; }
static void pack_old(const skin::Picture& p, bool alpha, std::vector<uint8_t>& out)      // plainly: the block's darkest and lightest point
{
    for (int by = 0; by < p.h; by += 4) for (int bx = 0; bx < p.w; bx += 4) {
        const uint8_t* q[16]; int lo = 0, hi = 0, al = 255, ah = 0;
        for (int i = 0; i < 16; i++) { q[i] = &p.p[((size_t)(by + i / 4) * p.w + bx + i % 4) * 4]; if (q[i][1] < q[lo][1]) lo = i; if (q[i][1] > q[hi][1]) hi = i; al = std::min(al, (int)q[i][3]); ah = std::max(ah, (int)q[i][3]); }
        if (alpha) { uint64_t b = 0; for (int i = 0; i < 16; i++) { int best = 0, e = 999; for (int k = 0; k < 8; k++) { const int v = k == 0 ? ah : k == 1 ? al : ah > al ? ((8 - k) * ah + (k - 1) * al) / 7 : al; if (abs(v - q[i][3]) < e) { e = abs(v - q[i][3]); best = k; } } b |= (uint64_t)best << 3 * i; } out.push_back((uint8_t)ah); out.push_back((uint8_t)al); for (int i = 0; i < 6; i++) out.push_back((uint8_t)(b >> 8 * i)); }
        auto c565 = [](const uint8_t* z) { return (uint32_t)(z[0] >> 3) << 11 | (uint32_t)(z[1] >> 2) << 5 | z[2] >> 3; };
        const uint32_t a = c565(q[hi]), c = c565(q[lo]); uint32_t b = 0;
        for (int i = 0; i < 16; i++) b |= (uint32_t)(abs(q[i][1] - q[hi][1]) <= abs(q[i][1] - q[lo][1]) ? 0 : 1) << 2 * i;
        const uint8_t e[8] = { (uint8_t)a, (uint8_t)(a >> 8), (uint8_t)c, (uint8_t)(c >> 8), (uint8_t)b, (uint8_t)(b >> 8), (uint8_t)(b >> 16), (uint8_t)(b >> 24) };
        out.insert(out.end(), e, e + 8);
    }
}
static std::vector<uint8_t> car_file(int sets, float turn, bool old_game = true)
{
    std::vector<uint8_t> f(0x4000);
    const uint32_t M = 0x100, T = 0x140, A = 0x200, L = 0x800, D = 0x1000, E = 0x2800, N = 0x3000;
    memcpy(&f[0], "MDL3", 4); w32(f, 0x44, M); w32(f, 0x48, T);
    w16(f, M, (uint32_t)sets); w16(f, M + 6, (uint32_t)sets * 2); w32(f, M + 8, A); w32(f, M + 0x14, D); w32(f, T + 0x14, (uint32_t)sets * 2); w32(f, T + 0x1C, E);
    const char* name = old_game ? "//somewhere/maya/sourceimages/PS3TEX/x.dds" : "//somewhere/maya/sourceimages/x.dds";
    memcpy(&f[N], name, strlen(name));
    if (old_game) memcpy(&f[N + 29], "/ps3tex/", 8);
    for (int i = 0; i < sets; i++) {
        w16(f, A + 0x34 * i + 0xA, 3); w32(f, A + 0x34 * i + 0xC, L + 24 * i);
        for (int j = 0; j < 3; j++) w32(f, L + 24 * i + 8 * j + 4, j < 2 ? (uint32_t)(2 * i + j) : 0xFFFFu);      // the third: no picture
        const Made m = draw_one(i & 1 ? 64 : 128, 64, turn + i);
        for (int j = 0; j < 2; j++) {
            const int k = 2 * i + j; const skin::Picture& p = j ? m.mask : m.colour;
            w32(f, D + 0x44 * k + 0x38, (uint32_t)k); w32(f, D + 0x44 * k + 0x40, N);
            w32(f, E + 0x20 * k, (uint32_t)f.size()); f[E + 0x20 * k + 9] = j ? 0x88 : 0x86; f[E + 0x20 * k + 10] = 1; w16(f, E + 0x20 * k + 12, (uint32_t)p.w); w16(f, E + 0x20 * k + 14, (uint32_t)p.h);
            pack_old(p, j != 0, f);
        }
    }
    if (f.size() < 70000) f.resize(70000);
    return f;
}
static void cars()
{
    const std::vector<uint8_t> f = car_file(3, 0.4f);
    skin::Car c;
    check("a car is read", skin::read_car(f.data(), f.size(), c) && c.pic.size() == 6 && c.together.size() == 3 && c.together[0].size() == 2, (double)c.pic.size());
    skin::Picture p;
    skin::open_old(&f[c.pic[1].at], c.pic[1].format, c.pic[1].w, c.pic[1].h, p);
    check("its mask has holes, frame and paint", p.parts == 4 && p.p[((size_t)32 * 128 + 32) * 4 + 3] == 0 && p.p[3] == 255);
    skin::open_old(&f[c.pic[0].at], c.pic[0].format, c.pic[0].w, c.pic[0].h, p);
    check("its colours have none", p.parts == 3);
    const std::vector<uint8_t> g = car_file(3, 0.4f, false);
    check("a car of the new kind is left alone", !skin::read_car(g.data(), g.size(), c));
    std::mt19937 rng(11);
    for (int k = 0; k < 30000; k++) {                     // damaged: anything may come out, but nothing outside of it is read
        std::unique_ptr<uint8_t[]> b;
        const size_t n = k % 3 ? f.size() : 0x100 + rng() % (f.size() - 0x100);
        b.reset(new uint8_t[n]); memcpy(b.get(), f.data(), n);
        for (int i = 0; i < 4; i++) b[k % 2 ? 0x40 + rng() % 0x3000 % (n - 0x40) : rng() % n] = (uint8_t)rng();
        if (!skin::read_car(b.get(), n, c)) continue;
        for (const skin::Old& o : c.pic) { if ((uint64_t)o.at + o.bytes > n || o.w > 1024 || o.h > 1024) { check("a picture outside of the file", false, o.at); return; } }
    }
}

// ---- the folder
static std::vector<uint8_t> a_file(uint64_t name, int scale, int w, int h, skin::NewCar& c, uint8_t fill)
{
    c = skin::NewCar(); c.name = name; c.scale = scale; std::vector<size_t> z;
    for (int i = 0; i < 2; i++) { c.pic.push_back({ name * 8 + i + 1, w, h, skin::levels_for(w, h, scale), 0 }); z.push_back(skin::bytes_for(w, h, scale)); }
    std::vector<uint8_t> f = skin::head_of(c, z); const size_t at = f.size(); f.resize(at + z[0] + z[1]);
    for (size_t i = at; i < f.size(); i++) f[i] = (uint8_t)(fill + i * 7 + (i >> 9));
    skin::seal(f); return f;
}
static std::filesystem::path s_dir;
static void folder()
{
    skin::Shelf s; s.open(s_dir / "a"); s.spare = 0;
    skin::NewCar c, d; std::filesystem::path p;
    const std::vector<uint8_t> f = a_file(0x1234, 4, 64, 64, c, 1);
    check("not there", !s.find(0x1234, 2, d, p, skin::bytes_for, skin::levels_for));
    check("kept", s.keep(f, 0x1234, 4, p) && std::filesystem::file_size(p) == f.size());
    check("found", s.find(0x1234, 4, d, p, skin::bytes_for, skin::levels_for) && d.pic.size() == 2 && d.pic[1].at == c.pic[1].at && d.pic[1].levels == 5);
    check("one at four times the size serves twice the size, too", s.find(0x1234, 2, d, p, skin::bytes_for, skin::levels_for) && d.scale == 4);
    auto put = [&](const std::vector<uint8_t>& v) { FILE* h = fopen(p.string().c_str(), "wb"); if (h) { if (!v.empty()) fwrite(v.data(), 1, v.size(), h); fclose(h); } };
    std::mt19937 rng(5);
    for (int k = 0; k < 40; k++) {                       // cut short, empty, one bit wrong anywhere, longer
        std::vector<uint8_t> b = f;
        if (k == 0) b.clear(); else if (k == 1) b.resize(40); else if (k == 2) b.resize(f.size() - 1); else if (k == 3) b.push_back(0); else b[k < 12 ? (size_t)k * 5 : rng() % b.size()] ^= (uint8_t)(1 << k % 8);
        put(b);
        const bool same = b == f, found = s.find(0x1234, 4, d, p, skin::bytes_for, skin::levels_for);
        check("a damaged file counts as not there", same || !found, k);
        check("and is gone", same || !std::filesystem::exists(p), k);
        put(f);
    }
    { std::vector<uint8_t> b = f; const uint32_t m = skin::kMethod + 1; memcpy(&b[8], &m, 4); skin::seal(b); put(b); check("made another way: not there", !s.find(0x1234, 4, d, p, skin::bytes_for, skin::levels_for)); put(f); }
    { std::vector<uint8_t> b = f; skin::seal(b); put(b); std::error_code e; std::filesystem::path q = s.path_of(0x99, 4); std::filesystem::rename(p, q, e); check("another car's file under this name", !s.find(0x99, 4, d, q, skin::bytes_for, skin::levels_for)); }
    std::filesystem::path part = s.path_of(0x77, 4); part += ".part"; { FILE* h = fopen(part.string().c_str(), "wb"); if (h) fclose(h); }
    std::filesystem::path other = s_dir / "a" / "mine.txt"; { FILE* h = fopen(other.string().c_str(), "wb"); if (h) fclose(h); }
    s.open(s_dir / "a");
    check("half a file from before goes, what isn't ours stays", !std::filesystem::exists(part) && std::filesystem::exists(other));
    s.limit = f.size() * 3 + 100;
    for (int i = 1; i <= 5; i++) {
        s.keep(a_file((uint64_t)i, 4, 64, 64, c, (uint8_t)i), (uint64_t)i, 4, p);
        std::error_code e; std::filesystem::last_write_time(p, std::filesystem::file_time_type::clock::now() - std::chrono::hours(10 - i), e);
        if (i == 3) s.find(1, 4, d, p, skin::bytes_for, skin::levels_for);      // the oldest is seen again
    }
    int there = 0; for (int i = 1; i <= 5; i++) there |= std::filesystem::exists(s.path_of((uint64_t)i, 4)) << i;
    check("the folder keeps its limit: the ones not seen for the longest time went", there == (1 << 1 | 1 << 4 | 1 << 5), there);
    s.spare = ~0ull >> 2;
    check("a full drive: nothing is written", !s.keep(f, 0x55, 4, p) && !std::filesystem::exists(s.path_of(0x55, 4)));
    s.spare = 0; s.dir = s_dir / "a" / "mine.txt" / "no";
    check("a folder that can't be made", !s.keep(f, 0x56, 4, p));
}

// ---- a renderer that only keeps what it is sent
struct Tex { u32 w, h, levels; std::vector<std::vector<uint8_t>> lv; std::vector<u32> rows; bool gone = false; };
static std::vector<std::unique_ptr<Tex>> s_tex;
static int s_gone_n, s_refused; static bool s_refuse;
static void gone(void* g) { ((Tex*)g)->gone = true; s_gone_n++; }
static u32 s_frame = 1;
static u32 frame(u32 most)
{
    rsx_texmade_step(++s_frame, gone, nullptr);
    rsx_texmade_piece p; u32 sent = 0;
    while (rsx_texmade_next(&p, most)) {
        Tex* t = (Tex*)p.gpu;
        if (s_refuse) { s_refused++; rsx_texmade_sent(&p, nullptr); break; }
        if (!t) { s_tex.emplace_back(new Tex); t = s_tex.back().get(); t->w = p.w; t->h = p.h; t->levels = p.levels; t->lv.resize(p.levels); t->rows.resize(p.levels); }
        std::vector<uint8_t>& v = t->lv[p.level];
        check("a piece comes in its turn", t->rows[p.level] == p.row && p.lw == p.w >> p.level && p.lh == p.h >> p.level && p.rows, p.row);
        v.insert(v.end(), p.data, p.data + (size_t)p.rows * p.row_bytes); t->rows[p.level] += p.rows; sent += p.rows * p.row_bytes;
        rsx_texmade_sent(&p, t);
    }
    rsx_texmade_took(0.1f);
    return sent;
}
static void wait_until(const std::function<bool()>& f, const char* what)
{
    for (int i = 0; i < 4000; i++) { if (f()) return; std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
    check(what, false);
}
static void renderer()
{
    skin::Shelf s; s.open(s_dir / "r"); s.spare = 0;
    auto put = [&](uint64_t name, int scale, int w, int h, skin::NewCar& c) { const std::vector<uint8_t> f = a_file(name, scale, w, h, c, (uint8_t)name); std::filesystem::path p; s.keep(f, name, scale, p); give(p, c); return f; };
    check("nothing given: nothing to do", g_rsx_texmade == 0 && g_rsx_texmade_busy == 0 && rsx_texmade_find(1) == -1);
    rsx_texmade_room(8, 4);
    skin::NewCar c, d;
    const std::vector<uint8_t> f = put(0x100, 4, 256, 256, c);
    check("told of it", g_rsx_texmade_busy == 1);
    frame(1 << 16);
    const int a = rsx_texmade_find(c.pic[0].name), b = rsx_texmade_find(c.pic[1].name);
    check("both are known, another is not", a >= 0 && b >= 0 && a != b && rsx_texmade_find(12345) == -1 && g_rsx_texmade != 0);
    for (int i = 0; i < 20; i++) frame(1 << 16);
    check("nothing goes to the card before it is drawn", s_tex.empty() && !g_rsx_texmade_busy);
    check("coming", rsx_texmade_ready(a, 0xAAE4) == 0);
    int steps = 0; u32 most = 0; bool early = false;
    wait_until([&] { const u32 n = frame(1 << 16); if (n) { steps++; most = std::max(most, n); } const bool r = rsx_texmade_ready(a, 0xAAE4) == 1; early |= r != (rsx_texmade_ready(b, 0xAAE4) == 1) || (r && n); return r; }, "it came to the card");
    check("in pieces, none over the amount by more than a row", steps > 30 && most <= (1 << 16) + 4096, most);
    check("both at once, never one alone, and not in the frame of the last piece", !early);
    u32 w, h, r; const Tex* t = (const Tex*)rsx_texmade_gpu(b, &w, &h, &r);
    check("its size", w == 1024 && h == 1024 && t->levels == 5 && rsx_texmade_lod_code(b) == 10);
    std::vector<uint8_t> all; for (const auto& v : t->lv) all.insert(all.end(), v.begin(), v.end());
    check("what is there is what was in the file", all.size() == skin::bytes_for(256, 256, 4) && !memcmp(all.data(), &f[c.pic[1].at], all.size()), (double)all.size());
    u32 below; check("the sampler's part", rsx_texmade_lod(10, &below) == 2 && below == 2 && rsx_texmade_lod(8, &below) == 8 && below == 0);
    check("at rest", !g_rsx_texmade_busy);
    // 8 MB of room: 2.7 MB each at four times the size
    rsx_texmade_use(a, 1);
    std::vector<skin::NewCar> more(6);
    for (int i = 0; i < 6; i++) { put(0x200 + i, 4, 256, 256, more[i]); frame(1 << 20); const int k = rsx_texmade_find(more[i].pic[0].name); wait_until([&] { frame(1 << 20); return rsx_texmade_ready(k, 0xAAE4) == 1; }, "one after the other"); if (i >= 4) rsx_texmade_use(k, 1); }
    size_t held = 0; for (auto& q : s_tex) if (!q->gone) for (auto& v : q->lv) held += v.size();
    check("the card's room is kept", held <= 8u << 20, (double)held);
    check("what is being drawn stays", rsx_texmade_ready(a, 0xAAE4) == 1 && s_gone_n >= 6);
    // full of what is drawn: smaller, then not at all
    skin::NewCar x, y; put(0x300, 4, 256, 256, x); frame(1 << 20); int k = rsx_texmade_find(x.pic[0].name); rsx_texmade_use(rsx_texmade_find(more[3].pic[0].name), 1);
    wait_until([&] { frame(1 << 20); return rsx_texmade_ready(k, 0xAAE4) != 0; }, "an answer");
    if (rsx_texmade_ready(k, 0xAAE4) == 1) { rsx_texmade_gpu(k, &w, &h, &r); check("no room for all of it: at twice the size", (w == 512 && rsx_texmade_lod_code(k) == 9) || w == 1024, w); rsx_texmade_use(k, 1); }
    // nothing is drawn any more: room again
    rsx_texmade_use(a, 0); for (int i = 3; i < 6; i++) rsx_texmade_use(rsx_texmade_find(more[i].pic[0].name), 0);
    if (rsx_texmade_ready(k, 0xAAE4) == 1) rsx_texmade_use(k, 0);
    // the file is gone when it is wanted
    put(0x400, 4, 64, 64, y); frame(1 << 20); std::error_code e; std::filesystem::remove(s.path_of(0x400, 4), e); k = rsx_texmade_find(y.pic[0].name);
    wait_until([&] { frame(1 << 20); return rsx_texmade_ready(k, 0xAAE4) != 0; }, "an answer without the file");
    check("then the game's own stays", rsx_texmade_ready(k, 0xAAE4) == -1);
    // a card that won't
    put(0x500, 2, 64, 64, y); frame(1 << 20); k = rsx_texmade_find(y.pic[0].name); s_refuse = true; s_refused = 0;
    wait_until([&] { frame(1 << 20); return rsx_texmade_ready(k, 0xAAE4) != 0; }, "an answer from a card that won't");
    check("then too", rsx_texmade_ready(k, 0xAAE4) == -1 && s_refused == 1, s_refused); s_refuse = false;
    std::filesystem::path p = s.path_of(0x500, 2); give(p, y);                    // met again: tried again
    wait_until([&] { frame(1 << 20); return rsx_texmade_ready(k, 0xAAE4) == 1; }, "met again it is tried again");
}

// Many parts of a car are drawn wherever the mask is more than 0: what is empty must reach the card as 0, and what isn't as more
static void unpacked(const uint8_t* b, uint8_t* o)      // a BC7 block of mode 6, read as a graphics card reads it
{
    static const int W[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 }; int at = 0;
    auto get = [&](int n) { int v = 0; for (int i = 0; i < n; i++, at++) v |= (b[at >> 3] >> (at & 7) & 1) << i; return v; };
    get(7); int e[2][4]; for (int c = 0; c < 4; c++) { e[0][c] = get(7) << 1; e[1][c] = get(7) << 1; } for (int k = 0; k < 2; k++) { const int p = get(1); for (int c = 0; c < 4; c++) e[k][c] |= p; }
    for (int i = 0; i < 16; i++) { const int k = W[get(i ? 4 : 3)]; for (int c = 0; c < 4; c++) o[i * 4 + c] = (uint8_t)((e[0][c] * (64 - k) + e[1][c] * k + 32) >> 6); }
}
// a slanting gap between two panels, two points wide and just deep enough for the game to leave it out (at or under 64): it stays one gap from end
// to end, as wide as it was, in the first smaller version too, and is not a row of dashes
static void gaps()
{
    const int w = 64, h = 64, S = 4; int shut = 0, small_shut = 0, rows = 0; double was = 0, now = 0;
    for (int turn = 0; turn < 4; turn++) {
        static const double slope[4] = { 0.15, 0.35, 0.6, 1.0 }; const double s = slope[turn], len = sqrt(1 + s * s); skin::Picture o; o.w = w; o.h = h; o.parts = 4; o.p.assign((size_t)w * h * 4, 255);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            double in = 0; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) in += fabs(x + (i + 0.5) / 8 - 32 - s * (y + (j + 0.5) / 8 - 32)) / len < 0.95; in /= 64;
            uint8_t* p = &o.p[((size_t)y * w + x) * 4]; p[0] = p[1] = p[2] = (uint8_t)(200 - 100 * in); p[3] = (uint8_t)(127 - 78 * in);
        }
        std::vector<skin::Picture> v(1, o); skin::redraw(v, S); const uint8_t* n = v[0].p.data(); std::vector<uint8_t> half((size_t)(w * 2) * (h * 2) * 4); skin::halve(n, w * S, h * S, half.data(), true);
        for (int y = 14 * S; y < 50 * S; y++) { bool on = false, on2 = false; for (int x = 0; x < w * S; x++) { const bool a = n[((size_t)y * w * S + x) * 4 + 3] <= 64; on |= a; now += a; } for (int x = 0; x < w * 2; x++) on2 |= half[((size_t)(y / 2) * w * 2 + x) * 4 + 3] <= 64; rows++; shut += !on; small_shut += !on2; }
        for (int y = 14 * S; y < 50 * S; y++) for (int x = S; x < (w - 1) * S; x++) {
            const double X = (x + 0.5) / S - 0.5, Y = (y + 0.5) / S - 0.5; const int a = (int)X, b = (int)Y; const double f = X - a, g = Y - b; auto at = [&](int i, int j) { return (double)o.p[((size_t)j * w + i) * 4 + 3]; };
            was += (at(a, b) * (1 - f) + at(a + 1, b) * f) * (1 - g) + (at(a, b + 1) * (1 - f) + at(a + 1, b + 1) * f) * g < 64.5;
        }
    }
    check("a gap in the mask is shut", shut == 0, (double)shut / rows); check("a gap in the mask is shut in the smaller version", small_shut == 0, (double)small_shut / rows); check("a gap in the mask is as wide as it was", now > 0.8 * was && now < 1.25 * was, now / was);
    printf("gap in the mask: shut in %d of %d rows (smaller: %d), %.2f times as wide as it was\n", shut, rows, small_shut, now / was);
}
static void empty_or_not()
{
    unsigned seed = 7; auto some = [&](int n) { seed = seed * 1103515245u + 12345u; return (int)((seed >> 16) % (unsigned)n); };
    const int N = 128; std::vector<uint8_t> p((size_t)N * N * 4); static const int mask[8] = { 0, 0, 1, 3, 17, 70, 255, 255 };
    for (int y = 0; y < N; y += 4) for (int x = 0; x < N; x += 4) {
        int col[2][4]; for (auto& c : col) { for (int k = 0; k < 3; k++) c[k] = some(256); c[3] = mask[some(8)]; } const int a = some(9) - 4, b = some(9) - 4, c = some(9) - 4;
        for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) p[((size_t)(y + j) * N + x + i) * 4 + k] = (uint8_t)col[a * i + b * j + c > 0][k];
    }
    int filled = 0, holed = 0, moved = 0, all = 0;
    for (int w = N; w >= 4; w /= 2) {
        std::vector<uint8_t> t(skin::bc7_size(w, w)), n((size_t)(w / 2) * (w / 2) * 4); skin::bc7(p.data(), w, w, t.data());
        for (int y = 0; y < w; y += 4) for (int x = 0; x < w; x += 4) { uint8_t o[64]; unpacked(&t[(size_t)(y / 4 * (w / 4) + x / 4) * 16], o); for (int i = 0; i < 16; i++) {
            const uint8_t a = p[((size_t)(y + i / 4) * w + x + i % 4) * 4 + 3], b = o[i * 4 + 3]; all++; filled += !a && b; holed += a && !b; moved += w == N && abs(a - b) > 12; } }
        skin::halve(p.data(), w, w, n.data(), true); p = n;
    }
    printf("empty stays empty: %d of %d points filled by the packing, %d became empty, %d far off\n", filled, all, holed, moved);
    check("the packing fills a hole", filled == 0, filled); check("the packing makes a hole", holed == 0, holed); check("the packing changes a mask", moved == 0, moved);
    uint8_t s[16] = { 9, 9, 9, 20, 9, 9, 9, 0, 9, 9, 9, 0, 9, 9, 9, 24 }, o[4]; skin::halve(s, 2, 2, o, true); check("a dark gap, smaller", o[3] == 22, o[3]);
    s[3] = 0; skin::halve(s, 2, 2, o, true); check("a hole with a dark speck, smaller", o[3] == 0, o[3]);
    // a dark gap in the paint, no hole anywhere near: at no size may it become one
    for (int S = 2; S <= 4; S += 2) for (int v : { 1, 4, 13, 40 }) {
        std::vector<skin::Picture> in(1); skin::Picture& q = in[0]; q.w = q.h = 64; q.parts = 4; q.p.assign(64 * 64 * 4, 160); int none = 0;
        for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { uint8_t* d = &q.p[((size_t)y * 64 + x) * 4]; const bool gap = x == 30 + y / 24, end = x >= 56; d[0] = d[1] = d[2] = gap ? 60 : 160; d[3] = end ? 0 : gap ? (uint8_t)v : 255; }
        skin::redraw(in, S); for (int y = 0; y < 64 * S; y++) for (int x = 0; x < 54 * S; x++) none += in[0].p[((size_t)y * 64 * S + x) * 4 + 3] == 0;
        check("a dark gap became a hole", none == 0, none);
    }
    // the other limit parts are cut at, a quarter (64): a shadow painted just above it must stay above it, and what is just under it stays under it
    for (int S = 2; S <= 4; S += 2) {
        std::vector<skin::Picture> in(1); skin::Picture& q = in[0]; q.w = q.h = 64; q.parts = 4; q.p.assign(64 * 64 * 4, 0);
        for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { uint8_t* d = &q.p[((size_t)y * 64 + x) * 4]; const bool dark = (x / 5 + y / 7) & 1, left = x < 32; for (int k = 0; k < 3; k++) d[k] = (uint8_t)((dark ? 30 : 190) + some(12) - 20 * k * dark); d[3] = (uint8_t)(left ? (dark ? 66 : 90 + some(30)) : (dark ? 62 : 20 + some(20))); }
        skin::redraw(in, S); const int W = 64 * S; std::vector<uint8_t> t(skin::bc7_size(W, W)); skin::bc7(in[0].p.data(), W, W, t.data()); int under = 0, over = 0;
        for (int y = 0; y < W; y += 4) for (int x = 0; x < W; x += 4) { uint8_t o[64]; unpacked(&t[(size_t)(y / 4 * (W / 4) + x / 4) * 16], o); for (int i = 0; i < 16; i++) { const int at = x + i % 4; under += at < 30 * S && o[i * 4 + 3] <= 64; over += at >= 34 * S && o[i * 4 + 3] > 64; } }
        check("a shadow fell under a quarter", under == 0, under); check("a gap rose above a quarter", over == 0, over);
    }
}

static void whole_way()                                  // the job: a car comes from the loading thread, and the renderer gets its pictures
{
    std::filesystem::current_path(s_dir);
    const std::vector<uint8_t> f = car_file(2, 1.1f);
    skin::Car car; skin::read_car(f.data(), f.size(), car);
    std::vector<uint64_t> name; { Want w; w.car = car; w.data = f; names(w); name = w.name; }
    s_shelf.spare = 0;
    gt5_skincar_seen(f.data(), f.size());
    wait_until([&] { frame(1 << 20); return rsx_texmade_find(name[0]) >= 0; }, "the car's pictures come");
    const int k = rsx_texmade_find(name[0]);
    if (k < 0) return;
    wait_until([&] { frame(1 << 20); return rsx_texmade_ready(k, 0xAAE4) == 1; }, "and are drawn");
    int files = 0; std::error_code e; for (auto& i : std::filesystem::directory_iterator("textures/made", e)) files += i.path().extension() == ".skin";
    check("one file", files == 1, files);
    gt5_skincar_seen(f.data(), f.size());
    wait_until([&] { return s_found == 1; }, "met again it is read, not drawn");
    check("drawn once", s_made == 1, s_made);
}

static void rules()
{
    using skincar::choose;
    check("8 GB: four times", choose("", false, 8192, false, 16).make == 4 && choose("", false, 8192, false, 16).room == 1024);
    check("4 GB: twice", choose("", false, 4096, false, 8).make == 2);
    check("a card without memory of its own: twice", choose("", false, 512, true, 8).make == 2 && choose("", false, 512, true, 8).room == 128);
    check("four threads: rests in a race, twice", choose("", false, 8192, false, 4).rest && choose("", false, 8192, false, 4).make == 2);
    check("Low: none, unless asked for", choose("", true, 8192, false, 16).make == 0 && choose("4", true, 8192, false, 16).make == 4);
    check("off", choose("0", false, 24576, false, 32).make == 0);
}

int main(int argc, char** argv)
{
    std::error_code e;
    s_dir = std::filesystem::temp_directory_path(e) / ("gt5_test_skin_" + std::to_string((long long)std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(s_dir, e);
    const std::filesystem::path home = std::filesystem::current_path(e);
    for (int i = 1; i < argc; i++) {
        FILE* h = fopen(argv[i], "rb"); if (!h) { check(argv[i], false); continue; }
        std::vector<uint8_t> f(std::filesystem::file_size(argv[i])); const size_t got = fread(f.data(), 1, f.size(), h); fclose(h);
        skin::Car c; if (got != f.size() || !skin::read_car(f.data(), f.size(), c)) { printf("%s: no pictures of the older games\n", argv[i]); continue; }
        for (const auto& set : c.together) { std::vector<skin::Picture> o(set.size()), n; for (size_t k = 0; k < set.size(); k++) skin::open_old(&f[c.pic[set[k]].at], c.pic[set[k]].format, c.pic[set[k]].w, c.pic[set[k]].h, o[k]); n = o; skin::redraw(n, 2); promises(o, n, 2, argv[i]); }
        printf("%s: %zu pictures\n", argv[i], c.pic.size());
    }
    rules(); rings(); gaps(); empty_or_not(); pictures(); cars(); folder(); renderer(); whole_way();
    std::filesystem::current_path(home, e); std::filesystem::remove_all(s_dir, e);
    printf("test_skin: %d checks, %d wrong\n", s_n, s_bad);
    fflush(stdout);
    std::_Exit(s_bad ? 1 : 0);                           // the job's thread is still there
}
