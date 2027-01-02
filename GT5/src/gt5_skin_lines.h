// Thin lines (panel gaps, door shuts, trim): part of gt5_skin.h.
//
// A line one point wide can't be made finer by looking at borders: half of it is lost where it climbs from one row to the next. So the lines
// are lifted out of the picture, each is followed from point to point, pulled straight like a string (no point of it leaves the old point it
// stands on), and drawn again at the new size with the width and the strength it had. What is short or crowded (letters, badges, mesh) is not
// taken for a line and stays in the picture.
#pragma once

namespace skin {

struct Stroke {
    std::vector<float> x, y, wide;              // the middle, in old points (0.5 = the middle of the first), and the width
    std::vector<float> amount;                  // for each point how much darker (lighter), a picture part each
    int from = -1, to = -1;                     // crossings at the ends, or -1
    bool ring = false;
};
struct Lines { float sign = 1; std::vector<Stroke> s; };

static inline void grow(const Plane& s, Plane& o, bool most)      // the biggest (smallest) of the nine around
{
    Plane t(s.w, s.h);
    for (int y = 0; y < s.h; y++) { const float *a = s.row(y - 1), *b = s.row(y), *c = s.row(y + 1); float* q = t.row(y); if (most) for (int x = 0; x < s.w; x++) q[x] = std::max(b[x], std::max(a[x], c[x])); else for (int x = 0; x < s.w; x++) q[x] = std::min(b[x], std::min(a[x], c[x])); }
    t.border();
    for (int y = 0; y < s.h; y++) { const float* b = t.row(y); float* q = o.row(y); if (most) for (int x = 0; x < s.w; x++) q[x] = std::max(b[x], std::max(b[x - 1], b[x + 1])); else for (int x = 0; x < s.w; x++) q[x] = std::min(b[x], std::min(b[x - 1], b[x + 1])); }
    o.border();
}

static const int kNx[8] = { 0, 1, 1, 1, 0, -1, -1, -1 }, kNy[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };

// a mark one point thin (Zhang and Suen's way: take away border points as long as nothing comes apart)
static inline void thin(std::vector<uint8_t>& m, int w, int h)      // m has a border of one empty point
{
    std::vector<int> gone; const int o[8] = { -w, -w + 1, 1, w + 1, w, w - 1, -1, -w - 1 };
    for (int round = 0; round < 8; round++) {
        bool any = false;
        for (int half = 0; half < 2; half++) {
            gone.clear();
            for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) {
                const int i = y * w + x; if (!m[i]) continue; int n = 0, c = 0; uint8_t p[9]; for (int k = 0; k < 8; k++) { p[k] = m[i + o[k]]; n += p[k]; } p[8] = p[0];
                for (int k = 0; k < 8; k++) c += !p[k] && p[k + 1];
                if (n < 2 || n > 6 || c != 1) continue;
                if (half ? (p[0] && p[2] && p[6]) || (p[0] && p[4] && p[6]) : (p[0] && p[2] && p[4]) || (p[2] && p[4] && p[6])) continue;
                gone.push_back(i);
            }
            for (int i : gone) m[i] = 0; any |= !gone.empty();
        }
        if (!any) break;
    }
}

// the pieces of a line that run exactly level or upright: from, to. They have no steps to take out, so they keep their row, and what hangs on
// their ends (another line, the end of a stripe) must not pull them away. A slight slant is no such piece: it goes on by a row again and again
static inline std::vector<std::pair<int, int>> level_pieces(const std::vector<int>& v, int mw, int least)
{
    std::vector<std::pair<int, int>> o; const int N = (int)v.size();
    for (int up = 0; up < 2; up++) {
        auto row = [&](int k) { return up ? v[k] % mw : v[k] / mw; };
        for (int k = 0; k < N;) {
            int e = k; while (e + 1 < N && row(e + 1) == row(k)) e++;
            auto ends = [&](int at, int d) {
                const int left = d > 0 ? N - 1 - at : at; if (left <= 2 || std::abs(row(at + d * std::min(4, left)) - row(at)) >= 2) return true;
                if (e - k + 1 < least) return false; int z = at + d; const int first = row(z) - row(at); while (z + d >= 0 && z + d < N && row(z + d) == row(z)) z += d;
                return z + d < 0 || z + d >= N || (row(z + d) - row(z)) * first < 0;                    // one step only: two level pieces side by side
            };
            auto room = [&](int at, int d) { const int left = d > 0 ? N - 1 - at : at; return left > 5 && std::abs(row(at + 4 * d) - row(at)) < 4 ? 3 : 0; };       // a bend gets a little room, a corner none
            if (e - k + 1 >= 16 && ends(k, -1) && ends(e, 1)) o.push_back({ k + room(k, -1), e - room(e, 1) });
            k = e + 1;
        }
    }
    std::sort(o.begin(), o.end()); return o;
}

// a string pulled straight inside its band: the place between points `s` further on both sides, as long as it stays with the points it had
static inline void pull(std::vector<float>& x, std::vector<float>& y, const std::vector<float>& ox, const std::vector<float>& oy, bool ring)
{
    const int n = (int)x.size(); if (n < 3) return; std::vector<float> a(n), b(n);
    static const int step[] = { 16, 16, 16, 11, 11, 11, 8, 8, 8, 5, 5, 5, 3, 3, 3, 2, 2, 2, 2, 1, 1, 1, 1, 1 };
    for (int s : step) {
        for (int i = 0; i < n; i++) {
            a[i] = x[i]; b[i] = y[i]; float mx, my; int r = s;
            if (!ring) { r = std::min(s, std::min(i, n - 1 - i)); if (r < 1) continue; }
            else if (2 * r >= n / 2) continue;
            auto q = [&](int k) { return ring ? (k % n + n) % n : k; };
            const int l1 = q(i - r), r1 = q(i + r), l2 = ring || i - 2 * r >= 0 ? q(i - 2 * r) : -1, r2 = ring || i + 2 * r < n ? q(i + 2 * r) : -1;
            mx = 0.5f * (x[l1] + x[r1]); my = 0.5f * (y[l1] + y[r1]);
            // a bend must stay a bend: with four points the middle of a curve is met too
            if (l2 >= 0 && r2 >= 0) { const float ex = (4 * (x[l1] + x[r1]) - (x[l2] + x[r2])) / 6, ey = (4 * (y[l1] + y[r1]) - (y[l2] + y[r2])) / 6; if (r > 1) { mx = ex; my = ey; } else { mx = 0.5f * (mx + ex); my = 0.5f * (my + ey); } }
            if (r > 2 && (mx - ox[i]) * (mx - ox[i]) + (my - oy[i]) * (my - oy[i]) > 0.5f) continue;      // not one bend over this length
            mx = 0.5f * (mx + x[i]); my = 0.5f * (my + y[i]);                     // half the way: neighbours must not swing against each other
            const float dx = mx - ox[i], dy = my - oy[i], d = std::sqrt(dx * dx + dy * dy);
            const float k = d > 0.5f ? 0.5f / d : 1.0f; a[i] = ox[i] + dx * k; b[i] = oy[i] + dy * k;
        }
        x = a; y = b;
    }
}

// lifts the lines out of u, up to one and a half points wide; sign 1: darker than what is around, -1: lighter. later: parts (the masks) that get
// a turn of their own: a line only they have is left for it
static inline Lines lift(std::vector<Plane>& u, const std::vector<float>& weight, const Options& o, float sign, const std::vector<int>& later = {})
{
    const int w = u[0].w, h = u[0].h, mw = w + 2, mh = h + 2; const size_t n = u.size();
    Lines L; L.sign = sign; std::vector<Plane> D(n, Plane(w, h)); Plane J(w, h), a(w, h), b(w, h);
    for (size_t c = 0; c < n; c++) {
        Plane e(w, h); u[c].border(); auto twice = [&](Plane& out, bool most) { grow(u[c], out, most); grow(out, a, !most); std::swap(out.v, a.v); }; twice(b, sign > 0); twice(e, sign < 0);
        for (int y = 0; y < h; y++) { const float *p = u[c].row(y), *q = b.row(y), *z = e.row(y); float *d = D[c].row(y), *j = J.row(y); for (int x = 0; x < w; x++) { const float f = sign * (q[x] - p[x]), g = sign * (p[x] - z[x]); d[x] = f >= g ? f : -g; j[x] += weight[c] * std::max(d[x], 0.0f); } }
        D[c].border();
    }
    J.border();
    const float least = o.line_least; std::vector<uint8_t> m((size_t)mw * mh);
    for (int y = 0; y < h; y++) { const float* j = J.row(y); for (int x = 0; x < w; x++) m[(size_t)(y + 1) * mw + x + 1] = j[x] > least; }
    for (int y = 1; y < mh - 2; y++) for (int x = 1; x < mw - 2; x++) {               // a hole of one or two points between two lines that meet
        const int i = y * mw + x; if (m[i]) continue; const bool side = m[i - 1] && m[i - mw] && m[i + mw];
        if (side && m[i + 1] && m[i - mw - 1] + m[i - mw + 1] + m[i + mw - 1] + m[i + mw + 1] >= 3) m[i] = 1;
        else if (side && !m[i + 1] && m[i + 2] && m[i + 1 - mw] && m[i + 1 + mw]) m[i] = m[i + 1] = 1;
        else if (m[i - 1] && m[i + 1] && m[i - mw] && !m[i + mw] && y + 2 < mh && m[i + 2 * mw] && m[i + mw - 1] && m[i + mw + 1]) m[i] = m[i + mw] = 1;
    }
    thin(m, mw, mh);
    // which points hang together: a corner counts only where no side does
    const int off[8] = { -mw, -mw + 1, 1, mw + 1, mw, mw - 1, -1, -mw - 1 };
    auto links = [&](int i, int* to) { int k = 0; for (int d = 0; d < 8; d += 2) if (m[i + off[d]]) to[k++] = i + off[d]; for (int d = 1; d < 8; d += 2) if (m[i + off[d]] && !m[i + off[d - 1]] && !m[i + off[(d + 1) & 7]]) to[k++] = i + off[d]; return k; };
    std::vector<uint8_t> seen(m.size()); std::vector<std::vector<int>> paths; std::vector<uint8_t> ring; int to[8], t2[8];
    for (int again = 0; again < 3; again++) {
    if (again) {                                                                       // short ends that stick out of a line are not lines
        bool cut = false; for (const std::vector<int>& v : paths) if (v.size() <= 4) { const int e0 = links(v[0], to), e1 = links(v.back(), to); if ((e0 == 1 && e1 > 2) || (e1 == 1 && e0 > 2)) { const int keep = e0 == 1 ? v.back() : v[0]; for (int k : v) if (k != keep) m[k] = 0; cut = true; } }
        if (!cut) break; thin(m, mw, mh); std::fill(seen.begin(), seen.end(), 0); paths.clear(); ring.clear();
    }
    for (int pass = 0; pass < 2; pass++) for (int i = mw; i < (int)m.size() - mw; i++) {
        if (!m[i] || seen[i]) continue; const int k = links(i, to); if (pass == 0 && k == 2) continue;
        if (pass == 0) {
            for (int d = 0; d < k; d++) {
                int p = i, c = to[d]; std::vector<int> v(1, i); if (seen[c]) continue;
                while (true) { v.push_back(c); const int z = links(c, t2); if (z != 2) break; seen[c] = 1; const int nx = t2[0] == p ? t2[1] : t2[0]; p = c; c = nx; if (seen[c]) { v.push_back(c); break; } if (c == i) { v.push_back(i); break; } }
                if (v.size() == 2 && v[0] > v[1]) continue;      // two crossings side by side: once is enough
                paths.push_back(v); ring.push_back(0);
            }
        } else {
            std::vector<int> v; int p = -1, c = i; while (true) { v.push_back(c); seen[c] = 1; const int z = links(c, t2); int nx = -1; for (int d = 0; d < z; d++) if (t2[d] != p && !seen[t2[d]]) nx = t2[d]; if (nx < 0) break; p = c; c = nx; }
            paths.push_back(v); ring.push_back(v.size() > 11);
        }
    }
    }
    // a line: long enough, and nothing else near it that would make a word or a pattern of it. Other: all detail around, of both signs
    Plane other(w, h); for (size_t c = 0; c < n; c++) for (int y = 0; y < h; y++) { const float* d = D[c].row(y); float* q = other.row(y); for (int x = 0; x < w; x++) q[x] += weight[c] * std::fabs(d[x]); }
    std::vector<uint8_t> of((size_t)w * h);
    auto fine = [&](const std::vector<int>& v) {               // how wide it is: a band of two points and more is drawn better by its borders
        if (!later.empty()) { float s = 0, all = 1e-6f; for (int k : v) { const int x = k % mw - 1, y = k / mw - 1; for (int c : later) s += weight[c] * std::max(D[c].row(y)[x], 0.0f); all += J.row(y)[x]; } if (s > 0.8f * all) return false; }
        std::vector<float> q; for (size_t k = 0; k < v.size(); k++) { const int x = v[k] % mw - 1, y = v[k] / mw - 1; float a = 0, top = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const int X = x + i, Y = y + j; if (X >= 0 && Y >= 0 && X < w && Y < h) a += J.row(Y)[X]; } for (int d = -4; d <= 4; d++) { const int z = (int)k + d; if (z >= 0 && z < (int)v.size()) top = std::max(top, J.row(v[z] / mw - 1)[v[z] % mw - 1]); } q.push_back(a / (3 * top + 1e-6f)); }
        std::nth_element(q.begin(), q.begin() + q.size() / 2, q.end()); if (q[q.size() / 2] >= (o.soft && sign > 0 ? 2.3f : 1.45f)) return false;       // (but a gap in a mask is left out where it is deep enough: its middle counts)
        // the outline of a letter is no line of its own: another colour begins behind it. Then the borders draw it better, too
        q.clear(); const int N = (int)v.size(); for (int k = 0; k < N; k++) {
            const int x = v[k] % mw - 1, y = v[k] / mw - 1, p = v[std::max(k - 2, 0)], z = v[std::min(k + 2, N - 1)]; const float tx = (float)(z % mw - p % mw), ty = (float)(z / mw - p / mw), l = 2 / (std::sqrt(tx * tx + ty * ty) + 1e-6f); const int dx = (int)std::lround(-ty * l), dy = (int)std::lround(tx * l);
            const int x0 = std::min(std::max(x - dx, 0), w - 1), y0 = std::min(std::max(y - dy, 0), h - 1), x1 = std::min(std::max(x + dx, 0), w - 1), y1 = std::min(std::max(y + dy, 0), h - 1); float s = 0; for (size_t c = 0; c < n; c++) s += weight[c] * std::fabs(u[c].row(y0)[x0] - u[c].row(y1)[x1]); q.push_back(s / (J.row(y)[x] + 1e-6f));
        }
        std::nth_element(q.begin(), q.begin() + q.size() / 2, q.end()); return q[q.size() / 2] < o.line_sides;
    };
    auto alone = [&](const std::vector<int>& v) {              // the part of its points that have calm to both sides
        int ok = 0, all = 0; const int N = (int)v.size(); for (int k : v) of[(size_t)(k / mw - 1) * w + k % mw - 1] = 1;
        for (int k = 0; k < N; k++) {
            const int x = v[k] % mw - 1, y = v[k] / mw - 1; const float own = other.row(y)[x]; float s = 0; int c = 0;
            for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) { const int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; bool close_by = false; for (int b = -1; b <= 1 && !close_by; b++) for (int a = -1; a <= 1; a++) { const int p = X + a, q = Y + b; if (p >= 0 && q >= 0 && p < w && q < h && of[(size_t)q * w + p]) { close_by = true; break; } } if (close_by) continue; s += std::min(other.row(Y)[X], own); c++; }
            all++; ok += c == 0 || s / c < 0.12f * own;
        }
        for (int k : v) of[(size_t)(k / mw - 1) * w + k % mw - 1] = 0; return all ? (float)ok / all : 0.0f;
    };
    auto even = [&](const std::vector<int>& v) {               // a faint line that runs into something strong is not one line
        std::vector<float> q; for (int k : v) q.push_back(J.row(k / mw - 1)[k % mw - 1]); std::vector<float> z = q; std::nth_element(z.begin(), z.begin() + z.size() / 2, z.end()); const float mid = z[z.size() / 2]; int off = 0; for (float a : q) off += a > 2.5f * mid; return off * 12 < (int)q.size();
    };
    auto strong = [&](int k) { return J.row(k / mw - 1)[k % mw - 1]; };
    auto whole = [&](const std::vector<int>& v) { float s = 0; for (int k : v) s += strong(k); return (int)v.size() >= o.line_long && s / v.size() > 1.3f * least && fine(v) && even(v) && alone(v) > ((int)v.size() < 14 ? 0.95f : 0.75f); };
    std::vector<uint8_t> good, node(m.size()), corner(m.size()), flat(paths.size()), sure(paths.size()); std::vector<std::pair<int, int>> bend;
    for (size_t i = 0, all = paths.size(); i < all; i++) {
        if (!(i & 63) && o.breath) o.breath();
        std::vector<int> v = paths[i]; const bool round = ring[i] != 0; if (v.size() < 16) continue;
        if (round) {                                           // a closed one is opened where a level piece of it begins
            const int N = (int)v.size(); int from = -1, most = 15; for (int up = 0; up < 2; up++) for (int k = 0; k < N; k++) { auto row = [&](int q) { q = (q % N + N) % N; return up ? v[q] % mw : v[q] / mw; }; if (row(k - 1) == row(k)) continue; int e = 1; while (e < N && row(k + e) == row(k)) e++; if (e > most) { most = e; from = k; } }
            if (from < 0) continue; std::rotate(v.begin(), v.begin() + from, v.end()); v.push_back(v[0]);
        }
        const auto f = level_pieces(v, mw, o.soft ? 16 : 32); if (f.empty()) continue;
        const bool line = !o.soft && whole(paths[i]); const int last = (int)v.size() - 1;     // what is a line as a whole is one in all its pieces, but for short hooks at its ends
        struct Cut { std::vector<int> v; bool flat, sure; }; std::vector<Cut> cut;
        auto add = [&](int a, int b, bool fl) { if (b > a) cut.push_back({ std::vector<int>(v.begin() + a, v.begin() + b + 1), fl, line && (fl || round || b - a > 5 || (a > 0 && b < last)) }); };
        int at = 0; for (const auto& q : f) {
            if (q.first < at) continue;
            if (!cut.empty() && cut.back().flat && q.first - at <= 2) {                      // two of them meet in a sharp corner: both go on until they cross, if there is something
                std::vector<int>& a = cut.back().v; const bool up = a[0] % mw == a[1] % mw, up2 = v[q.first] % mw == v[q.second] % mw; const int x = up ? a[0] % mw : v[q.first] % mw, y = up ? v[q.first] / mw : a[0] / mw, c = y * mw + x;
                if (up != up2 && strong(c) > 0.5f * strong(a[a.size() / 2])) {
                    if (a.back() != c) a.push_back(c); add(q.first, q.second, true); if (cut.back().v[0] != c) cut.back().v.insert(cut.back().v.begin(), c); at = q.second; continue;
                }
            }
            add(at, q.first, false); add(q.first, q.second, true); at = q.second;
        }
        add(at, last, false); paths[i].clear(); ring[i] = 0; const int first = (int)paths.size();
        for (Cut& c : cut) { if ((int)paths.size() > first) bend.push_back({ (int)paths.size() - 1, (int)paths.size() }); paths.push_back(std::move(c.v)); ring.push_back(0); flat.push_back(c.flat); sure.push_back(c.sure); }
        if (round) bend.push_back({ (int)paths.size() - 1, first });
    }
    for (size_t i = 0; i < paths.size(); i++) {
        if (!(i & 63) && o.breath) o.breath();
        good.push_back(0); flat.resize(paths.size()); sure.resize(paths.size()); if (o.soft && sign > 0 && flat[i]) continue;      // a level gap in a mask is right as it is
        if (sure[i]) { good[i] = 1; continue; } if ((int)paths[i].size() < o.line_long) continue;
        if (!ring[i] && !flat[i]) {                                        // where it is weak for a while it is something else that touches it, or another line
            const std::vector<int> v = paths[i]; const int N = (int)v.size(); std::vector<float> z; for (int k : v) z.push_back(strong(k)); std::vector<float> q = z; std::nth_element(q.begin(), q.begin() + N / 2, q.end()); const float low = 0.4f * q[N / 2];
            std::vector<int> cut; for (int k = 0; k < N;) { int e = k; while (e < N && z[e] < low) e++; if (e - k >= 3 && e - k < N && (k < o.line_long || N - e < o.line_long)) { if (k > 0) cut.push_back(k - 1); if (e < N) cut.push_back(e); } k = std::max(e, k + 1); }
            if (!cut.empty()) {
                paths[i].clear(); int from = 0; cut.push_back(N - 1); const int first = (int)paths.size();
                for (int e : cut) { if (e <= from) continue; paths.push_back(std::vector<int>(v.begin() + from, v.begin() + e + 1)); ring.push_back(0); from = e; }
                for (int k = first; k + 1 < (int)paths.size(); k++) bend.push_back({ k, k + 1 }); continue;
            }
        }
        if (whole(paths[i])) { good[i] = 1; continue; }
        const std::vector<int> v = paths[i]; if (ring[i] || flat[i]) continue; int at = -1; float best = 0.35f;                     // not as a whole: in two, where it bends
        for (int k = 4; k + 4 < (int)v.size(); k++) { const float ax = (float)(v[k] % mw - v[k - 4] % mw), ay = (float)(v[k] / mw - v[k - 4] / mw), bx = (float)(v[k + 4] % mw - v[k] % mw), by = (float)(v[k + 4] / mw - v[k] / mw), q = (ax * bx + ay * by) / std::sqrt((ax * ax + ay * ay) * (bx * bx + by * by) + 1e-6f); if (q < best) { best = q; at = k; } }
        if (at < 0) continue; paths[i].clear(); for (int e = 0; e < 2; e++) { paths.push_back(e ? std::vector<int>(v.begin() + at, v.end()) : std::vector<int>(v.begin(), v.begin() + at + 1)); ring.push_back(0); } bend.push_back({ (int)paths.size() - 2, (int)paths.size() - 1 });
    }
    const int P = (int)paths.size();
    // short, and at both ends it opens into something wide of its own colour: the narrow place between two shapes, no line
    std::vector<int> met(m.size()); for (int i = 0; i < P; i++) if (good[i] && !ring[i]) { met[paths[i][0]]++; met[paths[i].back()]++; }
    for (int i = 0; i < P; i++) {
        const std::vector<int>& v = paths[i]; const int N = (int)v.size(); if (!good[i] || ring[i] || sure[i] || N >= 24) continue; int open = 0;
        for (int e = 0; e < 2; e++) {
            const int a = e ? v[N - 1] : v[0], b = e ? v[N - 4] : v[3], ax = a % mw - 1, ay = a / mw - 1, dx = ax - (b % mw - 1), dy = ay - (b / mw - 1), l = std::max(std::abs(dx), std::abs(dy)); if (met[a] > 1 || !l) continue;
            const int x = ax + (int)std::lround(3.0f * dx / l), y = ay + (int)std::lround(3.0f * dy / l); if (x < 0 || y < 0 || x >= w || y >= h) continue;
            float off = 0; for (size_t c = 0; c < n; c++) off += weight[c] * std::fabs(u[c].row(y)[x] - u[c].row(ay)[ax]); const float own = strong(v[N / 2]); open += off < 0.25f * own && J.row(y)[x] < 0.5f * own;
        }
        if (open == 2) good[i] = 0;
    }
    // Drawn as below, each line is made small again and compared with what was lifted out, the colours and the mask of each picture for themselves:
    // where one of them does something else than the line says (two lines side by side, with the mask's between them), it is left out there
    const std::vector<std::vector<int>> kept = paths; const std::vector<uint8_t> chosen = good; auto mask = [&](size_t c) { return std::find(later.begin(), later.end(), (int)c) != later.end(); };
    std::vector<int> group(n); int groups = 0; for (size_t c = 0, k = 0; c < n; c++) { group[c] = groups; if (o.soft || mask(c) || ++k == 3) { groups++; k = 0; } } if (groups > 31) groups = 31;
    std::vector<std::vector<uint32_t>> skip(P); std::vector<uint32_t> take; Plane made(w, h); struct Tip { size_t at; uint32_t parts; }; std::vector<std::vector<Tip>> tips;
    for (int round = 0;; round++) {
    L.s.clear(); tips.clear(); if (round) { paths = kept; good.assign(chosen.begin(), chosen.end()); for (int i = 0; i < P; i++) if (skip[i].size() == 1) good[i] = 0; std::fill(node.begin(), node.end(), 0); std::fill(corner.begin(), corner.end(), 0); }
    std::vector<int> whose, shift(P);
    for (int i = 0; i < P; i++) if (good[i]) { node[paths[i][0]] = 1; node[paths[i].back()] = 1; }
    for (int k = 0; k < 4; k++) for (int i = 0; i < P; i++) {                          // the pieces between two of them, and what goes on from one
        if (good[i] || paths[i].size() < 2 || skip[i].size() == 1) continue; const int a = paths[i][0], b = paths[i].back(); const bool na = node[a], nb = node[b];
        if ((na && nb && (paths[i].size() < 4 || fine(paths[i]))) || ((na || nb) && (int)paths[i].size() * 2 >= o.line_long && fine(paths[i]) && even(paths[i]) && alone(paths[i]) > 0.75f)) { good[i] = 2; node[a] = node[b] = 1; }
    }
    for (const auto& b : bend) if (good[b.first] && good[b.second] && paths[b.first].back() == paths[b.second][0]) corner[paths[b.second][0]] = 1;
    // an end that leaves the line's way where it touches something that is no line (writing close to a frame): that bit of it was pulled over
    std::vector<int> off_way; std::vector<uint8_t> stay(m.size()); std::fill(met.begin(), met.end(), 0); for (int i = 0; i < P; i++) if (good[i] && !ring[i]) { met[paths[i][0]]++; met[paths[i].back()]++; }
    for (int i = 0; i < P; i++) for (int e = 0; e < 2; e++) {
        std::vector<int>& v = paths[i]; const int N = (int)v.size(); if (!good[i] || ring[i] || flat[i] || N < 10) continue;
        const int i0 = e ? N - 1 : 0, d = e ? -1 : 1, q = v[i0], a = v[i0 + 3 * d], b = v[i0 + 7 * d]; if (met[q] > 1 || links(q, to) <= 2) continue;
        const float dx = 1.75f * (a % mw) - 0.75f * (b % mw) - q % mw, dy = 1.75f * (a / mw) - 0.75f * (b / mw) - q / mw; if (dx * dx + dy * dy < 0.8f) continue;
        for (int k = 0; k < 3; k++) { off_way.push_back(v[e ? v.size() - 1 : 0]); v.erase(e ? v.end() - 1 : v.begin()); } if (!e) shift[i] = 3; stay[e ? v.back() : v[0]] = 1;
    }
    take.assign((size_t)w * h, 0); std::vector<std::pair<size_t, int>> mine; std::unordered_map<size_t, float> meet;
    // points of pieces that were not taken stay where they are, and what is nearer to them
    std::vector<uint8_t> left(m.size()); for (int i = 0; i < P; i++) if (!good[i]) for (int k : paths[i]) left[k] = 1; for (int i = 0; i < P; i++) if (good[i]) for (int k : paths[i]) left[k] = 0; for (int k : off_way) left[k] = 1;
    auto theirs = [&](int k, int z, int j) { const int d2 = z * z + j * j, p = k + j * mw + z; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) { const int q = p + b * mw + a; if (a * a + b * b < d2 && q > 0 && q < (int)left.size() && left[q]) return true; } return false; };
    for (int i = 0; i < P; i++) {
        if (!good[i]) continue; const std::vector<int>& v = paths[i]; const int N = (int)v.size();
        Stroke s; s.ring = ring[i]; std::vector<float> ox(N), oy(N), A(N), mass(N); std::vector<float> amt(N * n);
        // a level piece looks the same all along: what sticks out beside it (a gap in the next line) is something else and stays
        const bool up = N > 1 && v[0] % mw == v[N - 1] % mw; float beside[3] = {}; if (flat[i]) for (int j = -1; j <= 1; j += 2) { std::vector<float> q; for (int k = 0; k < N; k++) q.push_back(J.row(v[k] / mw - 1 + (up ? 0 : j))[v[k] % mw - 1 + (up ? j : 0)]); std::nth_element(q.begin(), q.begin() + N / 2, q.end()); beside[j + 1] = q[N / 2] + 0.3f * strong(v[N / 2]); }
        for (int k = 0; k < N; k++) {
            const int x = v[k] % mw - 1, y = v[k] / mw - 1; float sj = 0, sx = 0, sy = 0, mx = 0;
            for (int j = -1; j <= 1; j++) for (int z = -1; z <= 1; z++) { const int X = x + z, Y = y + j; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; const float q = J.row(Y)[X]; if (q < 0.3f * least || (flat[i] && (up ? z : j) && q > beside[(up ? z : j) + 1])) continue; sj += q; sx += q * z; sy += q * j; mx = std::max(mx, q); if (!theirs(v[k], z, j)) mine.push_back({ (size_t)Y * w + X, k }); for (size_t c = 0; c < n; c++) amt[k * n + c] += D[c].row(Y)[X]; }
            // the middle: only what lies beside the line counts, along it the pieces are the same on both sides
            ox[k] = x + 0.5f; oy[k] = y + 0.5f; const int p = v[std::max(k - 1, 0)], q = v[std::min(k + 1, N - 1)]; float tx = (float)(q % mw - p % mw), ty = (float)(q / mw - p / mw); const float l = std::sqrt(tx * tx + ty * ty) + 1e-6f; tx /= l; ty /= l;
            const float across = (sj > 0 ? (-sx * ty + sy * tx) / sj : 0); ox[k] += std::min(std::max(across, -0.5f), 0.5f) * -ty; oy[k] += std::min(std::max(across, -0.5f), 0.5f) * tx;
            mass[k] = sj / 3; A[k] = mx; for (size_t c = 0; c < n; c++) amt[k * n + c] /= sj + 1e-6f;
        }
        // taken out of a part only where it goes the way the line goes there. A mask that goes the other way has a line of its own, in its own turn
        std::vector<Tip> tip[2]; const std::vector<uint32_t>& no = skip[i]; auto out = [&](int k, size_t c) { return !no.empty() && no[k + shift[i]] >> group[c] & 1; };
        for (size_t c = 0; c < n; c++) {
            double all = 0; for (int k = 0; k < N; k++) all += amt[k * n + c]; const bool other_way = all < 0 && mask(c);
            for (int k = 0; k < N; k++) if (other_way || out(k, c)) amt[k * n + c] = 0;
            if (!other_way) for (const auto& q : mine) if (D[c].row((int)(q.first / w))[q.first % w] * all >= 0 && !out(q.second, c)) {
                int e = -1; if (!s.ring && N >= 4) for (int z = 0; z < 2; z++) if (q.second == (z ? N - 1 : 0) && !corner[v[q.second]] && !stay[v[q.second]] && links(v[q.second], to) <= 2) e = z;
                if (e >= 0) {                                  // what lies ahead of a free end: it depends on whether the line is drawn as far as there (below)
                    const int a = v[q.second], b = v[q.second + (e ? -3 : 3)], x = (int)(q.first % w) - (a % mw - 1), y = (int)(q.first / w) - (a / mw - 1), dx = a % mw - b % mw, dy = a / mw - b / mw;
                    if ((x * dx + y * dy) * 2 > std::max(std::abs(dx), std::abs(dy))) { tip[e].push_back({ q.first, 1u << (c & 31) }); continue; }
                }
                take[q.first] |= 1u << (c & 31);
            }
        }
        mine.clear();
        if (!s.ring && N >= 8) for (int e = 0; e < 2; e++) {    // where it ends it is next to something else, whose strength is not its own
            const int i0 = e ? N - 1 : 0, d = e ? -1 : 1, from = i0 + 2 * d; for (int k = i0; k != from; k += d) { A[k] = A[from]; mass[k] = mass[from]; for (size_t c = 0; c < n; c++) amt[k * n + c] = amt[from * n + c]; }
        }
        if (flat[i]) {                                         // level or upright: one row from end to end, the middle one of what it had
            std::vector<float>& z = up ? ox : oy; std::vector<float> q = z; std::nth_element(q.begin(), q.begin() + N / 2, q.end()); std::fill(z.begin(), z.end(), q[N / 2]); s.x = ox; s.y = oy;
        } else { s.x = ox; s.y = oy; pull(s.x, s.y, ox, oy, s.ring); }
        // the ends go on the way the line was going; where lines cross, all of them meet in one place (below)
        if (!s.ring) for (int e = 0; e < 2; e++) {
            const int i0 = e ? N - 1 : 0, d = e ? -1 : 1, z = links(v[i0], to); if (stay[v[i0]]) { s.x[i0] = ox[i0]; s.y[i0] = oy[i0]; } else if (N >= 6 && !flat[i]) { const float dx = 2 * s.x[i0 + 2 * d] - s.x[i0 + 4 * d] - ox[i0], dy = 2 * s.y[i0 + 2 * d] - s.y[i0 + 4 * d] - oy[i0], l = std::sqrt(dx * dx + dy * dy), k = l > 0.5f ? 0.5f / l : 1; s.x[i0] = ox[i0] + dx * k; s.y[i0] = oy[i0] + dy * k; }
            if (z > 2 || corner[v[i0]]) { (e ? s.to : s.from) = v[i0]; const size_t q = (size_t)v[i0] * 3; const float g = flat[i] ? 1000.0f : (float)std::min(N, 12); meet[q] += g * s.x[i0]; meet[q + 1] += g * s.y[i0]; meet[q + 2] += g; }
        }
        // strength and width, even along the line; a place where it changes rows counts as full strength
        s.wide.resize(N); s.amount.resize(N * n);
        for (int k = 0; k < N; k++) {
            float top = 0, sm = 0, sw = 0; std::vector<float> q(n), sc(n);
            for (int d = -5; d <= 5; d++) { int z = k + d; if (s.ring) z = (z % N + N) % N; else if (z < 0 || z >= N) continue; const float g = 1.0f / (1 + d * d * 0.12f); top += g * A[z]; sm += g * mass[z]; sw += g; for (size_t c = 0; c < n; c++) if (!out(z, c)) { q[c] += g * amt[z * n + c]; sc[c] += g; } }
            const float J0 = top / sw; s.wide[k] = std::min(std::max(sm / sw / (J0 + 1e-6f), 0.6f), 3.4f);
            // amt is a share of the joint strength; the strength itself is the top one near here
            for (size_t c = 0; c < n; c++) s.amount[k * n + c] = out(k, c) || sc[c] <= 0 ? 0 : q[c] / sc[c] * J0;
        }
        L.s.push_back(std::move(s)); whose.push_back(i); for (auto& t : tip) tips.push_back(std::move(t));
    }
    for (Stroke& s : L.s) {
        const int N = (int)s.x.size(); if (s.ring) continue;
        for (int e = 0; e < 2; e++) { const int p = e ? s.to : s.from, i0 = e ? N - 1 : 0, d = e ? -1 : 1; if (p >= 0) { const size_t q = (size_t)p * 3; s.x[i0] = meet[q] / meet[q + 2]; s.y[i0] = meet[q + 1] / meet[q + 2]; } if (N >= 6) for (int k = 1; k < 3; k++) { const int i = i0 + k * d; s.x[i] = 0.5f * s.x[i] + 0.25f * (s.x[i - d] + s.x[i + d]); s.y[i] = 0.5f * s.y[i] + 0.25f * (s.y[i - d] + s.y[i + d]); } }
    }
    if (o.soft || round == 2) break;
    bool again = false; std::vector<std::vector<float>> bad(L.s.size()), all(L.s.size()); for (size_t q = 0; q < L.s.size(); q++) { bad[q].resize(L.s[q].x.size() * groups); all[q] = bad[q]; }
    for (size_t c = 0; c < n; c++) {
        if (group[c] >= groups) continue; std::vector<std::pair<int, int>> been;
        for (const Stroke& s : L.s) {
            const int N = (int)s.x.size(), last = s.ring ? N : N - 1;
            for (int k = 0; k < last; k++) {
                const int e = (k + 1) % N; const float dx = s.x[e] - s.x[k], dy = s.y[e] - s.y[k], l = std::sqrt(dx * dx + dy * dy), a = s.amount[k * n + c] * s.wide[k], b = s.amount[e * n + c] * s.wide[e]; if (a == 0 && b == 0) continue;
                for (int i = 0; i < 4; i++) {
                    const float z = (i + 0.5f) / 4, X = s.x[k] + z * dx - 0.5f, Y = s.y[k] + z * dy - 0.5f, g = 0.25f * l * (a * (1 - z) + b * z), fx = X - std::floor(X), fy = Y - std::floor(Y); const int x = (int)std::floor(X), y = (int)std::floor(Y); been.push_back({ x, y });
                    for (int j = 0; j < 2; j++) for (int d = 0; d < 2; d++) if (x + d >= 0 && y + j >= 0 && x + d < w && y + j < h) made.row(y + j)[x + d] += g * (d ? fx : 1 - fx) * (j ? fy : 1 - fy);
                }
            }
        }
        for (size_t q = 0; q < L.s.size(); q++) {
            const Stroke& s = L.s[q]; const int N = (int)s.x.size();
            for (int k = 0; k < N; k++) {
                const int x0 = (int)std::floor(s.x[k]) - 2, y0 = (int)std::floor(s.y[k]) - 2; float R[5][5], T[5][5];
                for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) { const int x = x0 + i, y = y0 + j; const bool in = x >= 0 && y >= 0 && x < w && y < h; R[j][i] = in ? made.row(y)[x] : 0; T[j][i] = in && take[(size_t)y * w + x] >> (c & 31) & 1 ? D[c].row(y)[x] : 0; }
                for (int j = 1; j < 4; j++) for (int i = 1; i < 4; i++) { float r = 0, t = 0; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) { const float g = 0.0625f * (a ? 1 : 2) * (b ? 1 : 2); r += g * R[j + b][i + a]; t += g * T[j + b][i + a]; } bad[q][k * groups + group[c]] += weight[c] * std::fabs(r - t); all[q][k * groups + group[c]] += weight[c] * std::max(std::fabs(r), std::fabs(t)); }
            }
        }
        for (const auto& p : been) for (int j = 0; j < 2; j++) for (int d = 0; d < 2; d++) if (p.first + d >= 0 && p.second + j >= 0 && p.first + d < w && p.second + j < h) made.row(p.second + j)[p.first + d] = 0;
    }
    for (size_t q = 0; q < L.s.size(); q++) {
        const int i = whose[q], N = (int)L.s[q].x.size(), M = (int)kept[i].size(); std::vector<uint32_t> no = skip[i]; no.resize(M); std::vector<float> sum(groups); float most = 0; bool any = false;
        for (int g = 0; g < groups; g++) {
            for (int k = 0; k < N; k++) {
                sum[g] += all[q][k * groups + g]; float a = 0, b = 1e-6f; for (int d = -3; d <= 3; d++) { int z = k + d; if (L.s[q].ring) z = (z + N) % N; else if (z < 0 || z >= N) continue; a += bad[q][z * groups + g]; b += all[q][z * groups + g]; }
                if (a > 0.6f * b) for (int d = -2; d <= 2; d++) { int z = k + d + shift[i]; if (L.s[q].ring) z = (z + M) % M; if (z >= 0 && z < M && !(no[z] >> g & 1)) { no[z] |= 1u << g; any = true; } }
            }
            most = std::max(most, sum[g]);
        }
        if (!any) continue; again = true; bool left_over = false;
        for (int g = 0; g < groups; g++) {                      // what is left of it must be a line still, and one of the colours, too
            int run = 0, best = 0, on = 0; for (uint32_t z : no) { run = z >> g & 1 ? 0 : run + 1; on += run > 0; best = std::max(best, run); } if (best < M && (best < o.line_long || on * 10 < M * 6)) { for (uint32_t& z : no) z |= 1u << g; continue; }
            bool colour = false; for (size_t c = 0; c < n; c++) colour |= group[c] == g && !mask(c); left_over |= colour && sum[g] > 0.05f * most;
        }
        if (left_over) skip[i] = std::move(no); else skip[i].assign(1, 0);
    }
    if (!again) break;
    // what hangs on one that was left to the masks and is mostly of the mask itself goes with it: a ring must not come apart between the two turns
    for (bool more = !later.empty(); more;) {
        more = false; std::fill(node.begin(), node.end(), 0); for (int i = 0; i < P; i++) if (skip[i].size() == 1 && !ring[i]) node[kept[i][0]] = node[kept[i].back()] = 1;
        for (int i = 0; i < P; i++) {
            if (!good[i] || ring[i] || skip[i].size() == 1 || (!node[kept[i][0]] && !node[kept[i].back()])) continue; float s = 0, all = 1e-6f;
            for (int k : kept[i]) { const int x = k % mw - 1, y = k / mw - 1; for (int c : later) s += weight[c] * std::max(D[c].row(y)[x], 0.0f); all += J.row(y)[x]; } if (s > 0.5f * all) { skip[i].assign(1, 0); more = true; }
        }
    }
    }
    // an end that runs into something wider of the same colour goes on until it is inside it
    for (size_t q = 0; q < L.s.size(); q++) {
        Stroke& s = L.s[q]; if (s.ring) continue;
        for (int e = 0; e < 2; e++) {
            const std::vector<Tip>& tip = tips[2 * q + e]; auto reached = [&](bool all) { for (const Tip& t : tip) { const int x = (int)(t.at % w), y = (int)(t.at / w), N = (int)s.x.size(), i0 = e ? N - 1 : 0; float off = 0, own = 0; if (!all) for (size_t c = 0; c < n; c++) { off += weight[c] * std::fabs(u[c].row(y)[x] - u[c].row(std::min(std::max((int)s.y[i0], 0), h - 1))[std::min(std::max((int)s.x[i0], 0), w - 1)]); own += weight[c] * std::fabs(s.amount[i0 * n + c]); } if (off >= 0.5f * own) take[t.at] |= t.parts; } };
            const int N = (int)s.x.size(); if ((e ? s.to : s.from) >= 0 || N < 4) { reached(true); continue; } const int i0 = e ? N - 1 : 0, d = e ? -1 : 1; float dx = s.x[i0] - s.x[i0 + 3 * d], dy = s.y[i0] - s.y[i0 + 3 * d]; const float l = std::sqrt(dx * dx + dy * dy) + 1e-6f; dx /= l; dy /= l;
            const int x0 = (int)s.x[i0], y0 = (int)s.y[i0], xm = (int)std::floor(s.x[i0] + 0.7f * dx), ym = (int)std::floor(s.y[i0] + 0.7f * dy), x1 = (int)std::floor(s.x[i0] + 1.2f * dx), y1 = (int)std::floor(s.y[i0] + 1.2f * dy); if (x0 < 0 || y0 < 0 || x0 >= w || y0 >= h || x1 < 0 || y1 < 0 || x1 >= w || y1 >= h) { reached(true); continue; }
            float off = 0, all = 0; for (size_t c = 0; c < n; c++) { off += weight[c] * std::max(std::fabs(u[c].row(y1)[x1] - u[c].row(y0)[x0]), std::fabs(u[c].row(ym)[xm] - u[c].row(y0)[x0])); all += weight[c] * std::fabs(s.amount[i0 * n + c]); } if (off > 0.25f * all) { reached(false); continue; } reached(true);
            const float X = s.x[i0] + 1.2f * dx, Y = s.y[i0] + 1.2f * dy, W = s.wide[i0]; const std::vector<float> own(s.amount.begin() + i0 * n, s.amount.begin() + (i0 + 1) * n);
            if (e) { s.x.push_back(X); s.y.push_back(Y); s.wide.push_back(W); s.amount.insert(s.amount.end(), own.begin(), own.end()); } else { s.x.insert(s.x.begin(), X); s.y.insert(s.y.begin(), Y); s.wide.insert(s.wide.begin(), W); s.amount.insert(s.amount.begin(), own.begin(), own.end()); }
        }
    }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (const uint32_t t = take[(size_t)y * w + x]) for (size_t c = 0; c < n; c++) if (t >> (c & 31) & 1) u[c].row(y)[x] += sign * D[c].row(y)[x];
    for (size_t c = 0; c < n; c++) u[c].border();
    return L;
}

// draws them into the new picture, S times the old one's size
// no new colour: a point stays between the darkest and the lightest old ones around it (lo, hi: at the old size)
static inline void draw_lines(const std::vector<uint8_t*>& part, const std::vector<Plane>& lo, const std::vector<Plane>& hi, int W, int H, const Lines& L, int S, const Options& o)
{
    if (L.s.empty()) return;
    const size_t n = part.size(); std::vector<uint8_t> done((size_t)W * H);
    for (const Stroke& s : L.s) {
        const int N = (int)s.x.size(), last = s.ring ? N : N - 1;
        for (int k = 0; k < last; k++) {
            const int e = (k + 1) % N; const float x0 = s.x[k] * S, y0 = s.y[k] * S, x1 = s.x[e] * S, y1 = s.y[e] * S, dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy + 1e-6f, r = 0.5f * S * (o.soft ? std::max(s.wide[k], s.wide[e]) + 1 : o.narrow * std::max(s.wide[k], s.wide[e])) + 1;
            const int X0 = std::max((int)std::floor(std::min(x0, x1) - r), 0), X1 = std::min((int)std::ceil(std::max(x0, x1) + r), W - 1), Y0 = std::max((int)std::floor(std::min(y0, y1) - r), 0), Y1 = std::min((int)std::ceil(std::max(y0, y1) + r), H - 1);
            for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) {
                const float px = x + 0.5f - x0, py = y + 0.5f - y0, t = std::min(std::max((px * dx + py * dy) / l2, 0.0f), 1.0f), ex = px - t * dx, ey = py - t * dy, d = std::sqrt(ex * ex + ey * ey);
                const float wd = s.wide[k] * (1 - t) + s.wide[e] * t, half = 0.5f * S * (wd * o.narrow + (wd > 1 ? (wd - 1) * (1 - o.narrow) : 0)), in = std::min(std::max(o.soft ? 0.5f * (wd + 1) - d / S : (half - d) * 0.8f + 0.5f, 0.0f), 1.0f);
                uint8_t& z8 = done[(size_t)y * W + x]; const float z = z8 * (1.0f / 255); if (in <= z) continue;
                for (size_t c = 0; c < n; c++) { if (!part[c]) continue; uint8_t& v8 = part[c][((size_t)y * W + x) * 4]; float v = v8 * (1.0f / 255); v = std::min(std::max(v - L.sign * (in - z) * (wd > 1.5f || o.soft ? 1.0f : o.darker) * (s.amount[k * n + c] * (1 - t) + s.amount[e * n + c] * t), std::min(v, lo[c].row(y / S)[x / S])), std::max(v, hi[c].row(y / S)[x / S])); v8 = (uint8_t)(v * 255 + 0.5f); }
                z8 = (uint8_t)(in * 255 + 0.5f);
            }
        }
    }
}

} // namespace skin
