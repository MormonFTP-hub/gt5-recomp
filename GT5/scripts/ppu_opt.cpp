// ppu_opt.cpp: scripts/ppu_opt.py as a program. The same text, byte for byte, in seconds instead of minutes.
//
//   ppu_opt <generated folder> <output folder> [--natives ppu_natives.txt] [--hot ppu_hot.txt] [--jobs N]
//   ppu_opt --lines <file>            (test: what the line reader says about every line of a file)
//
// What the step does and why is said in ppu_opt.py, which stays the reference: a change is made there first. This file
// follows it function by function, under the same names. cmake/ppu_fast.cmake builds and runs this one only while the
// Python files it follows are the ones named here (SHA-1, carriage returns left out), and runs ppu_opt.py itself when
// they are not, and when this program ends with anything but 0. So a change in the Python files alone is never wrong,
// only slow; scripts/ppu_opt_check.py says whether both agree and writes the new sums.
//
//   same as: ppu_opt.py a1b336a3bf03483bd160d55e7de74496c1f898f9
//   same as: ppu_native_patch.py 79725e27effc09e321cf086a9b24eaf5d6458af9
//   same as: gen_ppu_leaf.py 48d226ef926a012cd1b6d21897d5e455413fabae
//
// Not here, and so left to the Python script (exit code 3): a game that uses XER's overflow summary (`so` there), the
// options for the comparison (--check-mfcr), and any form that neither knows, after which it builds the code as lifted.
// The results of the loops over the whole game do not depend on the order in which the functions are looked at: what a
// function reads, changes and hands back only ever grows until nothing more follows.
#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned mode);
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;
using std::string;
using sv = std::string_view;
typedef unsigned __int128 u128;
typedef uint8_t u8;
typedef uint32_t u32;
typedef uint64_t u64;

struct Unknown { string why; };                       // the Python script takes over
[[noreturn]] static void unknown(string why) { throw Unknown{std::move(why)}; }

// ---------------------------------------------------------------- small text tools
static inline bool digit(char c) { return c >= '0' && c <= '9'; }
static inline bool hexu(char c) { return digit(c) || (c >= 'A' && c <= 'F'); }
static inline bool hexa(char c) { return hexu(c) || (c >= 'a' && c <= 'f'); }
static inline bool word(char c) { return digit(c) || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'; }
static inline bool space(char c) { u8 u = (u8)c; return u == ' ' || (u >= 9 && u <= 13) || (u >= 0x1c && u <= 0x1f) || u == 0x85 || u == 0xa0; }
static sv strip(sv s) {
    while (!s.empty() && space(s.front())) s.remove_prefix(1);
    while (!s.empty() && space(s.back())) s.remove_suffix(1);
    return s;
}
static inline bool has(sv s, sv x) { return s.find(x) != sv::npos; }
static bool ends(sv s, sv x) { return s.size() >= x.size() && s.substr(s.size() - x.size()) == x; }
static bool starts(sv s, sv x) { return s.substr(0, x.size()) == x; }

// A reader that walks along a line; every step says whether it fitted.
struct Rd {
    sv s; size_t p = 0;
    bool lit(sv x) { if (s.compare(p, x.size(), x)) return false; p += x.size(); return true; }
    bool opt(sv x) { lit(x); return true; }
    template <class F> bool run(F f, sv* out) { size_t q = p; while (q < s.size() && f(s[q])) q++; if (q == p) return false; if (out) *out = s.substr(p, q - p); p = q; return true; }
    bool dec(sv* o) { return run(digit, o); }
    bool hexU(sv* o) { return run(hexu, o); }
    bool hex8(sv* o) { if (p + 8 > s.size()) return false; for (int i = 0; i < 8; i++) if (!hexu(s[p + i])) return false; *o = s.substr(p, 8); p += 8; return true; }
    bool end() const { return p == s.size(); }
};
static u32 hexval(sv x) { u32 r = 0; for (char c : x) r = r * 16 + (digit(c) ? c - '0' : (c | 32) - 'a' + 10); return r; }
static int decval(sv x) { if (x.size() > 6) unknown("a number"); int r = 0; for (char c : x) r = r * 10 + (c - '0'); return r; }
static int64_t hexsigned(sv x) {                      // -?0x[0-9A-F]+
    bool neg = !x.empty() && x[0] == '-'; if (neg) x.remove_prefix(1);
    x.remove_prefix(2); if (x.size() > 12) unknown("an offset");
    int64_t r = 0; for (char c : x) r = r * 16 + (digit(c) ? c - '0' : (c | 32) - 'a' + 10);
    return neg ? -r : r;
}
static void num(string& o, long v) { char b[24]; snprintf(b, sizeof b, "%ld", v); o += b; }
static void hex8(string& o, u32 v) { char b[12]; snprintf(b, sizeof b, "%08X", v); o += b; }

// ---------------------------------------------------------------- registers, masks
enum { GP = 0, FP = 32, VR = 64, CRB = 96, XER = 104, CTR = 105 };
static constexpr u128 B(int i) { return (u128)1 << i; }
static constexpr u128 R(int a, int z) { u128 r = 0; for (int i = a; i < z; i++) r |= B(i); return r; }
static constexpr u128 NVG = B(1) | B(2) | B(13) | R(14, 32), NVF = R(FP + 14, FP + 32), NVV = R(VR + 20, VR + 32), NVC = R(CRB + 2, CRB + 5);
static constexpr u128 NV = NVG | NVF | NVV | NVC, CRALL = R(CRB, CRB + 8), ALL = R(0, 106), LOCAL = ALL & ~CRALL;
static constexpr u128 ARGV = R(VR + 2, VR + 14);
static constexpr u128 ARGS = R(5, 11) | R(FP + 5, FP + 14) | (ARGV & ~B(VR + 2)), CRV = CRALL & ~NVC;
static constexpr u128 RETB = B(3) | B(4) | R(FP + 1, FP + 5) | B(VR + 2), RETM = B(3) | B(FP + 1) | B(VR + 2);
static constexpr u128 HLEREF = R(1, 32) | R(FP + 1, FP + 32) | ARGV | NVV | NVC, INDREF = HLEREF | B(CTR), INDKEEP = RETB | NV;
static constexpr u128 HLEMOD = ALL & ~NVG & ~NVF & ~NVV;
// a: read for sure; b: might be read (S bits up in the Python script)
struct M { u128 a = 0, b = 0; bool operator==(const M& o) const { return a == o.a && b == o.b; } M& operator|=(const M& o) { a |= o.a; b |= o.b; return *this; } };
static constexpr M might(u128 m) { return M{m & (RETB | NV), m & ~(RETB | NV)}; }
static M passed(const M& m) { return M{m.a & ~ARGS, m.b | (m.a & ARGS)}; }
static u128 both(const M& m) { return (m.a | m.b) & ALL; }
static constexpr M mk(u128 a, u128 b) { return M{a, b}; }
static constexpr M INDREF2 = mk(might(INDREF).a | B(CTR), might(INDREF).b), HLEREF2 = might(HLEREF), MALL = might(ALL);

// ---------------------------------------------------------------- lines
struct Ref { size_t at, end; bool amp; int kind; sv num; int bit; };     // kind: 0 gpr 1 fpr 2 vr 3 xer 4 ctr 5 cr
// REG: (&?)ctx->(gpr|fpr|vr)\[(\d+)\]|ctx->(xer|ctr|cr)\b
static bool next_ref(sv l, size_t from, Ref& r) {
    for (size_t p = from;; p++) {
        p = l.find("ctx->", p);
        if (p == sv::npos) return false;
        size_t q = p + 5; int k = -1;
        if (!l.compare(q, 4, "gpr[")) k = 0, q += 4;
        else if (!l.compare(q, 4, "fpr[")) k = 1, q += 4;
        else if (!l.compare(q, 3, "vr[")) k = 2, q += 3;
        if (k >= 0) {
            size_t e = q; while (e < l.size() && digit(l[e])) e++;
            if (e == q || e >= l.size() || l[e] != ']') continue;
            r.num = l.substr(q, e - q); r.kind = k; r.end = e + 1; int n = decval(r.num); if (n > 31) unknown("a register");
            r.bit = (k == 0 ? GP : k == 1 ? FP : VR) + n; r.amp = p > from && l[p - 1] == '&'; r.at = r.amp ? p - 1 : p;
            return true;
        }
        size_t e = q; while (e < l.size() && word(l[e])) e++;
        sv w = l.substr(q, e - q); k = w == "xer" ? 3 : w == "ctr" ? 4 : w == "cr" ? 5 : -1;
        if (k < 0) continue;
        r.kind = k; r.end = e; r.amp = false; r.at = p; r.bit = k == 3 ? XER : k == 4 ? CTR : -1; r.num = {};
        return true;
    }
}
// FREE: \bctx\b(?!->)
static bool free_ctx(sv l) {
    for (size_t p = l.find("ctx"); p != sv::npos; p = l.find("ctx", p + 3)) {
        if (p && word(l[p - 1])) continue;
        if (p + 3 < l.size() && word(l[p + 3])) continue;
        if (!l.compare(p + 3, 2, "->")) continue;
        return true;
    }
    return false;
}
// CRUSE: \(\(ctx->cr >> (\d+)\) & 1\)
static bool next_cruse(sv l, size_t from, size_t& at, size_t& end, int& n) {
    for (size_t p = from; (p = l.find("((ctx->cr >> ", p)) != sv::npos; p++) {
        Rd r{l, p + 13}; sv d;
        if (r.dec(&d) && r.lit(") & 1)")) { at = p; end = r.p; n = decval(d); if (n > 31) unknown("a condition bit"); return true; }
    }
    return false;
}
struct Cmp { sv ty, a, b; int sh; };
static bool cmp_tail(sv l, size_t p, int& sh) {
    Rd r{l, p}; sv x, y;
    if (r.lit("((a < b) ? 8 : (a > b) ? 4 : 2)")) r.opt(" | ((ctx->xer >> 31) & 1u)");
    else if (!r.lit("(a != a || b != b) ? 1 : (a < b) ? 8 : (a > b) ? 4 : 2")) return false;
    if (!r.lit("; ctx->cr = (ctx->cr & ~(0xFu << ") || !r.dec(&x) || !r.lit(")) | (cr_val << ") || !r.dec(&y) || x != y || !r.lit("); }") || !r.end()) return false;
    sh = decval(x); if (sh > 31) unknown("a condition field");
    return true;
}
static bool cmp(sv l, Cmp& c) {                       // CMP
    if (!starts(l, "{ ") || !has(l, "cr_val")) return false;
    size_t p = 2; c.ty = !l.compare(p, 8, "int64_t ") ? l.substr(p, 7) : !l.compare(p, 9, "uint64_t ") ? l.substr(p, 8) : !l.compare(p, 7, "double ") ? l.substr(p, 6) : sv{};
    if (c.ty.empty()) return false;
    p += c.ty.size(); if (l.compare(p, 5, " a = ")) return false;
    p += 5;
    string mid = "; " + string(c.ty) + " b = "; const sv eq = "; uint32_t cr_val = ";
    for (size_t q = p; (q = l.find(mid, q)) != sv::npos; q++) {
        size_t b = q + mid.size();
        for (size_t e = b; (e = l.find(eq, e)) != sv::npos; e++)
            if (cmp_tail(l, e + eq.size(), c.sh)) { c.a = l.substr(p, q - p); c.b = l.substr(b, e - b); return true; }
    }
    return false;
}
struct Sc { sv head, so, rest; };
static bool sc(sv l, Sc& c) {                         // SC
    if (!starts(l, "{ uint64_t ea = ")) return false;
    const sv set = "; ctx->cr = (ctx->cr & ~(0xFu << 28)) | (_sc ? (2u << 28) : 0u)";
    size_t p = l.find("; int _sc = ", 16);
    if (p == sv::npos) return false;
    for (size_t q = p + 12; (q = l.find(set, q)) != sv::npos; q++) {
        Rd r{l, q + set.size()}; size_t a = r.p; r.opt(" | ((ctx->xer >> 31) << 28)"); size_t z = r.p;
        if (!r.lit(";")) continue;
        c.head = l.substr(0, q + 2); c.so = l.substr(a, z - a); c.rest = l.substr(r.p); return true;
    }
    return false;
}
static void crmask(sv l0, u128& use, u128& d) {
    use = d = 0;
    string t; size_t at, end, last = 0; int n;
    while (next_cruse(l0, last, at, end, n)) { use |= B(CRB + 7 - n / 4); t.append(l0.substr(last, at - last)); last = end; }
    t.append(l0.substr(last));
    bool one = false;
    for (size_t p = 0; (p = t.find("ctx->cr = (ctx->cr & ~(0xFu << ", p)) != string::npos; p++) {
        Rd r{t, p + 31}; sv x, y; r.opt("(");
        if (!r.dec(&x)) continue;
        if (r.lit(" - ")) { if (!r.dec(&y)) continue; }
        if (!r.lit("))) | ") && !r.lit(")) | ")) continue;
        one = true;
        int s = decval(x) - (y.empty() ? 0 : decval(y)); if (s < 0 || s > 31) unknown("a condition field");
        if (y.empty()) d |= B(CRB + 7 - s / 4);
        string rest = t.substr(r.p); bool bit = !y.empty(); t.resize(p); t += rest;
        if (bit) { use |= CRALL; d = 0; return; }     // single-bit logic: leave it alone
        break;
    }
    if (!one) for (size_t p = 0; (p = t.find("ctx->cr = (ctx->cr & ", p)) != string::npos; p++) {
        Rd r{t, p + 21}; sv x; bool inv = r.lit("~");
        if (!r.lit("0x") || !r.run(hexa, &x)) continue;
        r.opt("u"); if (!r.lit(") | ")) continue;
        if (x.size() > 8) unknown("a condition mask");
        u32 k = hexval(x); if (inv) k = ~k;           // kept bits
        for (int f = 0; f < 8; f++) if (!((k >> (28 - 4 * f)) & 0xf)) d |= B(CRB + f);
        string rest = t.substr(r.p); t.resize(p); t += rest;
        break;
    }
    for (size_t p = 0; (p = t.find("ctx->cr & 0x", p)) != string::npos; p++) {
        Rd r{t, p + 12}; sv x;
        if (!r.run(hexa, &x)) continue;
        if (x.size() > 8) unknown("a condition mask");
        u32 k = hexval(x); for (int f = 0; f < 8; f++) if ((k >> (28 - 4 * f)) & 0xf) use |= B(CRB + f);
        string m = t.substr(p, r.p - p), o; size_t a = 0, q;
        while ((q = t.find(m, a)) != string::npos) { o.append(t, a, q - a); a = q + m.size(); }
        o.append(t, a); t = o;
        break;
    }
    for (size_t p = 0; (p = t.find("ctx->cr", p)) != string::npos; p++)
        if (p + 7 >= t.size() || !word(t[p + 7])) { use |= CRALL; break; }
}
// XZ: vxor v,x,x (zero; x is not read). The register's digits, or empty.
static sv xz(sv l) {
    if (!starts(l, "{ uint64_t* d")) return {};
    Rd r{l, 13}; sv v, x, y;
    auto as = [&](sv* o) { return r.opt(" ") && r.lit("=") && r.opt(" ") && r.lit("(uint64_t*)&ctx->vr[") && r.dec(o) && r.lit("]; "); };
    auto xo = [&](sv i) { return r.lit("d[") && r.lit(i) && r.lit("]") && r.opt(" ") && r.lit("=") && r.opt(" ") && r.lit("a[") && r.lit(i) && r.lit("]") && r.opt(" ") && r.lit("^") && r.opt(" ")
        && r.lit("b[") && r.lit(i) && r.lit("]; "); };
    if (as(&v) && r.lit("uint64_t* a") && as(&x) && r.lit("uint64_t* b") && as(&y) && x == y && xo("0") && xo("1") && r.lit("}") && r.end()) return v;
    return {};
}
// `\* ?[...] ?= ?\(uint(?:32|64)_t\*\)$` with one of these names
static bool star_ptr(sv p, sv names) {
    if (ends(p, "(uint32_t*)") || ends(p, "(uint64_t*)")) p.remove_suffix(11); else return false;
    if (ends(p, " ")) p.remove_suffix(1);
    if (!ends(p, "=")) return false;
    p.remove_suffix(1); if (ends(p, " ")) p.remove_suffix(1);
    if (p.empty() || names.find(p.back()) == sv::npos) return false;
    p.remove_suffix(1); if (ends(p, " ")) p.remove_suffix(1);
    return ends(p, "*");
}
static bool vmx_word(sv p) {                          // `vmx_\w+$`
    size_t q = p.size(); while (q && word(p[q - 1])) q--;
    p.remove_prefix(q); size_t i = p.find("vmx_"); return i != sv::npos && i + 4 < p.size();
}
static bool vd(sv p) {                                // VD
    if (p.empty()) return false;
    if (p.back() == '(') {
        for (sv x : {"vmaddfp(", "vnmsubfp(", "vaddfp(", "vsubfp(", "vperm(", "vsldoi(", "lvlx(", "lvrx(", "vmaxfp(", "vminfp(", "vrefp(", "vrsqrtefp(", "vslw(", "vcmpeqfp(", "vcmpgtfp(", "vcmpgefp("})
            if (ends(p, x) && ends(p.substr(0, p.size() - x.size()), "vmx_")) return true;
        return ends(p, "vm_raw_ld16(") || ends(p, "memset(") || ends(p, "ppu_vstu4(");
    }
    return ends(p, "for (int i = 0; i < 16; i++) ((uint8_t*)") || star_ptr(p, "d");
}
static bool vs(sv p) { return ends(p, "vm_raw_st16(ea, ") || ends(p, "(const uint8_t*)") || star_ptr(p, "abc") || ends(p, "uint32_t val = ((uint32_t*)"); }
static bool vx(sv p) {                                // `vmx_\w+\([^()]*, $`
    if (!ends(p, ", ")) return false;
    size_t q = p.find_last_of("()"); return q != sv::npos && p[q] == '(' && q + 1 <= p.size() - 2 && vmx_word(p.substr(0, q));
}
static bool vw(sv p) { return !p.empty() && p.back() == '(' && vmx_word(p.substr(0, p.size() - 1)); }
static int wr(sv r) {                                 // WR: 0 none, 1 '=', 2 the others
    size_t p = 0; while (p < r.size() && space(r[p])) p++;
    if (p >= r.size()) return 0;
    char c = r[p], n = p + 1 < r.size() ? r[p + 1] : 0;
    if (c == '=') return n == '=' ? 0 : 1;
    return n == '=' && (c == '+' || c == '-' || c == '|' || c == '&' || c == '^') ? 2 : 0;
}
struct Eff { M u; u128 d = 0, w = 0; };
static Eff eff(sv l) {
    Eff e; u128 &u = e.u.a, &d = e.d, &w = e.w;
    if (has(l, "ctx->cr")) {
        if (l == "ctx->gpr[12] = ctx->cr;") u |= NVC, e.u.b |= CRV;
        else { u128 cu, cd; crmask(l, cu, cd); u |= cu; d |= cd; w |= cd; }
    }
    bool cond = starts(l, "if (") || has(l, " if (");
    struct { int bit; size_t p; } dpos[32]; int nd = 0;
    sv z = xz(l);
    if (!z.empty()) { u128 b = B(VR + decval(z)); d |= b; w |= b; return e; }
    Ref m; size_t from = 0;
    while (next_ref(l, from, m)) {
        from = m.end;
        if (m.bit < 0) continue;
        u128 b = B(m.bit); sv pre = l.substr(0, m.at), rest = l.substr(m.end);
        if (d & b) {
            size_t p = sv::npos; for (int i = 0; i < nd; i++) if (dpos[i].bit == m.bit) p = dpos[i].p;
            if (p != sv::npos && has(l.substr(p, m.at - p), ";") && !wr(rest)) continue;
        }
        auto note = [&] { for (int i = 0; i < nd; i++) if (dpos[i].bit == m.bit) { dpos[i].p = m.end; return; } if (nd == 32) unknown("a long line"); dpos[nd++] = {m.bit, m.end}; };
        if (m.kind == 2) {
            if (vd(pre)) { if (ends(pre, "vm_raw_ld16(") || ends(pre, "memset(")) note(); d |= b; w |= b; }
            else if (vs(pre) || vx(pre)) u |= b;
            else u |= b, w |= b;
            continue;
        }
        if (m.amp || (m.kind >= 3 && m.at && l[m.at - 1] == '&')) {
            // address taken: memcpy's destination (8 bytes) and vector destinations are writes
            bool dst = false, src = false;
            if (m.kind == 1) {
                if (ends(pre, "memcpy(")) { Rd r{rest}; dst = r.lit(", &") && r.run(word, nullptr) && r.lit(", 8)"); }
                if (!dst && ends(pre, ", ")) {        // memcpy\(&\w+, $
                    sv q = pre.substr(0, pre.size() - 2); size_t k = q.size(); while (k && word(q[k - 1])) k--;
                    src = k < q.size() && ends(q.substr(0, k), "memcpy(&");
                }
            }
            if (dst) d |= b, w |= b; else if (src) u |= b; else if (m.bit == XER) d |= b, w |= b; else u |= b, w |= b;
        } else {
            int k = wr(rest);
            if (m.at >= 2 && ((l[m.at - 1] == '-' && l[m.at - 2] == '-') || (l[m.at - 1] == '+' && l[m.at - 2] == '+'))) u |= b, w |= b, d |= b;
            else if (k) { w |= b; if (k == 2) u |= b; if (!cond) { if (!(d & b)) note(); d |= b; } }
            else u |= b;
        }
    }
    return e;
}

// ---------------------------------------------------------------- functions
enum Kind : u8 { P, GOTO, COND, CTAIL, TL, CRET, RET, KALL, IC, OPQ, ITAIL, HL, SY, SW };
struct Case { sv val, lab; u32 fn; bool isfn; };
struct Block { int s = 0, z = 0; Kind k = P; bool jump = false; u32 arg = 0; sv lab; std::vector<int> suc; std::vector<Case> cases; };
struct Used { char k; int f; bool operator<(const Used& o) const { return k != o.k ? k < o.k : f < o.f; } };
struct SumB { Kind k; u32 arg; std::vector<int> suc; std::vector<u32> sw; Eff e; u128 ch, kill; int64_t dl; };   // of one block, no text
struct Fn {
    u32 a = 0; bool opaque = false; std::vector<sv> lines; std::vector<Block> blocks; std::set<Used> raw; std::vector<string> dec;
};
struct Sum { bool opaque = false, hook = false; std::vector<SumB> b; std::vector<std::vector<int>> preds; };

static bool tramp(Rd& r, sv* fn) { return r.lit("{ g_trampoline_fn = (void(*)(void*))func_") && r.hex8(fn) && r.lit("; return; }"); }
static bool swparse(sv l, std::vector<Case>& out) {   // SWT, SWC
    if (!starts(l, "switch ((uint32_t)ctx->ctr) { ")) return false;
    if (ends(l, " return;") && ends(l, "} return;")) l.remove_suffix(8);
    const sv tail = " default: ps3_indirect_call(ctx); return; }";
    if (!ends(l, tail) || l.size() < 30 + tail.size()) return false;
    sv m = l.substr(30, l.size() - 30 - tail.size()); while (!m.empty() && space(m.back())) m.remove_suffix(1);
    Rd r{m};
    while (!r.end()) {
        Case c{}; size_t at = r.p; sv h;
        if (!r.lit("case 0x") || !r.run(hexa, &h) || !r.lit("u:")) return false;
        c.val = m.substr(at + 5, h.size() + 2); r.opt(" ");
        if (r.lit("goto loc_")) { if (!r.hexU(&c.lab) || !r.lit(";")) return false; }
        else { sv f; if (!tramp(r, &f)) return false; c.fn = hexval(f); c.isfn = true; }
        while (r.p < m.size() && space(m[r.p])) r.p++;
        out.push_back(c);
    }
    return !out.empty();
}
static bool hle(sv l) {                               // HLE
    Rd r{l}; if (!r.lit("ps3_hle_call(")) return false;
    size_t p = r.p; if (!(r.lit("0x") && r.run(hexa, nullptr))) { r.p = p; if (!r.dec(nullptr)) return false; }
    r.opt("u"); if (!r.lit(", ctx); return;")) return false;
    if (r.end()) return true;
    while (r.p < l.size() && space(l[r.p])) r.p++;
    return r.lit("/*") && l.size() >= r.p + 2 && ends(l, "*/");
}
static bool label(sv l, sv* n) { Rd r{l}; return r.lit("loc_") && r.hexU(n) && r.lit(":") && r.end(); }
static bool call(sv l, u32* fn, bool* ind) {          // CALL, ICALL
    Rd r{l}; sv f;
    if (!r.lit("ctx->lr = 0x") || !r.hexU(nullptr) || !r.lit("; ")) return false;
    if (r.lit("func_")) { if (!r.hex8(&f) || !r.lit("(ctx); DRAIN_TRAMPOLINE(ctx);") || !r.end()) return false; *fn = hexval(f); *ind = false; return true; }
    *ind = true; return r.lit("ps3_indirect_call(ctx); DRAIN_TRAMPOLINE(ctx);") && r.end();
}
static bool ifgo(sv l, sv* cond, sv* lab) {           // IFGO
    if (!starts(l, "if (") || l.back() != ';') return false;
    size_t e = l.size() - 1, p = e; while (p && hexu(l[p - 1])) p--;
    if (p == e || !ends(l.substr(0, p), ") goto loc_") || p < 4 + 11) return false;
    *cond = l.substr(4, p - 11 - 4); *lab = l.substr(p, e - p); return true;
}
static bool iftail(sv l, sv* cond, u32* fn) {         // IFTAIL
    const sv h = ") { g_trampoline_fn = (void(*)(void*))func_", t = "; return; }";
    if (!starts(l, "if (") || !ends(l, t)) return false;
    size_t e = l.size() - t.size(); if (e < 4 + h.size() + 8) return false;
    sv f = l.substr(e - 8, 8); for (char c : f) if (!hexu(c)) return false;
    if (!ends(l.substr(0, e - 8), h)) return false;
    *cond = l.substr(4, e - 8 - h.size() - 4); *fn = hexval(f); return true;
}
static bool ifret(sv l, sv* cond) { const sv t = ") return;"; if (!starts(l, "if (") || !ends(l, t) || l.size() < 4 + t.size()) return false; *cond = l.substr(4, l.size() - t.size() - 4); return true; }

static void parse(Fn& f, sv body, bool opaque) {
    f.opaque = opaque; f.lines.reserve(std::count(body.begin(), body.end(), '\n'));
    for (size_t p = 0; p < body.size();) {
        size_t e = body.find('\n', p); sv x = strip(body.substr(p, e - p)); p = e + 1;
        for (size_t i = 0; i < x.size(); i++)     // a dash in a comment, no letter of a name
            if ((u8)x[i] >= 0x80 && ((i && word(x[i - 1])) || (i + 1 < x.size() && word(x[i + 1])))) unknown("a letter that is not ASCII in a function");
        f.lines.push_back(x);
    }
    int n = (int)f.lines.size(), start = 0; auto& bl = f.blocks; std::unordered_map<sv, int> lab;
    auto add = [&](int s, int z, Kind k) -> Block& { bl.emplace_back(); Block& b = bl.back(); b.s = s; b.z = z; b.k = k; return b; };
    for (int i = 0; i < n; i++) {
        sv l = f.lines[i], name;
        if (label(l, &name)) { if (i > start) add(start, i, P); start = i; lab[name] = (int)bl.size(); continue; }
        bool have = false; Kind k = P; u32 arg = 0; sv to, c; bool ind; std::vector<Case> cs; bool jump = false;
        sv c0 = l.substr(0, 3);
        if (c0 == "ctx" && starts(l, "ctx->lr = 0x")) {
            if (call(l, &arg, &ind)) have = true, k = ind ? IC : KALL;
            else if (free_ctx(l)) have = true, k = OPQ;
        } else if (c0 == "got") {
            Rd r{l}; if (r.lit("goto loc_") && r.hexU(&to) && r.lit(";") && r.end()) have = true, k = GOTO;
        } else if (c0 == "if ") {
            have = true;
            if (ifgo(l, &c, &to)) k = COND; else if (iftail(l, &c, &arg)) k = CTAIL; else if (ifret(l, &c)) k = CRET; else if (free_ctx(l)) k = OPQ; else have = false;
        } else if (l == "return;") have = true, k = RET;
        else if (c0 == "swi") { if (swparse(l, cs)) have = true, k = SW; else cs.clear(); }
        else if (c0 == "ps3" && hle(l)) have = true, k = HL;
        else if (l == "lv2_syscall(ctx);") have = true, k = SY;
        else if (c0 == "{ g") { Rd r{l}; sv t; if (tramp(r, &t) && r.end()) have = true, k = TL, arg = hexval(t); }
        if (!have && free_ctx(l)) have = true, k = has(l, "return;") ? ITAIL : OPQ;
        else if (!have && (has(l, "return;") || has(l, "goto "))) { have = true; if (!has(l, "goto")) k = ITAIL; else k = OPQ, jump = true; }
        if (have) { Block& b = add(start, i, k); b.arg = arg; b.lab = to; b.cases = std::move(cs); b.jump = jump; start = i + 1; }
    }
    if (start < n) add(start, n, P);
    bl.shrink_to_fit(); int nb = (int)bl.size();
    for (int b = 0; b < nb; b++) {
        Block& x = bl[b]; bool nx = b + 1 < nb;
        auto find = [&](sv t) { auto it = lab.find(t); return it == lab.end() ? -1 : it->second; };
        switch (x.k) {
        case P: case KALL: case IC: case CRET: case CTAIL: case OPQ: case SY: if (nx) x.suc.push_back(b + 1); break;
        case GOTO: { int t = find(x.lab); if (t < 0) f.opaque = true; else x.suc.push_back(t); break; }
        case COND: { int t = find(x.lab); if (t < 0) f.opaque = true; else { if (nx) x.suc.push_back(b + 1); x.suc.push_back(t); } break; }
        case SW: {
            bool ok = true; for (auto& c : x.cases) if (!c.isfn && find(c.lab) < 0) ok = false;
            if (!ok) f.opaque = true;
            else for (auto& c : x.cases) if (!c.isfn) { int t = find(c.lab); if (std::find(x.suc.begin(), x.suc.end(), t) == x.suc.end()) x.suc.push_back(t); }
            break; }
        default: break;
        }
        for (int t : x.suc) if (t >= nb) unknown("a label at the end");
        if (x.jump) f.opaque = true;
    }
}

struct Store { std::deque<string> s; sv keep(string x) { s.push_back(std::move(x)); return s.back(); } };

// ---------------------------------------------------------------- CR: compares become locals
static void crpass(Fn& f, Store& st) {
    auto& L = f.lines; auto& Bk = f.blocks; int nb = (int)Bk.size(); bool any = false;
    for (sv l : L) if (has(l, "ctx->cr")) { any = true; break; }
    if (!any || !nb) return;
    typedef std::array<char, 8> S8; S8 none; none.fill(0); S8 q; q.fill('?');
    std::vector<S8> ent(nb, none); std::vector<char> seen(nb, 0); ent[0] = q; seen[0] = 1;
    std::map<int, S8> rec; bool recording = false;
    auto xfer = [&](S8 s, int b) {
        Block& x = Bk[b]; int e = x.k != P ? std::min(x.z + 1, (int)L.size()) : x.z;
        for (int i = x.s; i < e; i++) {
            sv l = L[i];
            if (!has(l, "ctx->cr")) continue;
            if (recording && has(l, "((ctx->cr >> ")) rec[i] = s;
            Cmp c; if (cmp(l, c)) { s[7 - c.sh / 4] = c.ty[0]; continue; }
            Sc k; if (sc(l, k)) { s[0] = 'q'; continue; }
            u128 u, d; crmask(l, u, d);
            if (has(l, "ctx->cr = ")) { if (d) { for (int i2 = 0; i2 < 8; i2++) if (d >> (CRB + i2) & 1) s[i2] = '?'; } else s = q; }
        }
        if (x.k == KALL || x.k == IC || x.k == OPQ || x.k == SY) s = q;
        return s;
    };
    std::vector<int> work{0};
    while (!work.empty()) {
        int b = work.back(); work.pop_back(); S8 o = xfer(ent[b], b);
        for (int t : Bk[b].suc) {
            S8 n = o; if (seen[t]) for (int i = 0; i < 8; i++) if (ent[t][i] != o[i]) n[i] = '?';
            if (!seen[t] || n != ent[t]) { seen[t] = 1; ent[t] = n; work.push_back(t); }
        }
    }
    recording = true;
    for (int b = 0; b < nb; b++) if (seen[b]) xfer(ent[b], b);
    for (auto& [i, s] : rec) {
        sv l = L[i]; string o; size_t at, end, last = 0; int n; bool ch = false;
        while (next_cruse(l, last, at, end, n)) {
            int fld = 7 - n / 4, bt = n & 3; char k = s[fld]; string v = {'c', k, (char)('0' + fld)}, r;
            if (k == '?') {}
            else if (k == 'q') { if (bt == 1) f.raw.insert({k, fld}), r = "(" + v + ")"; else if (bt) r = "(0)"; }
            else if (bt == 0) { if (k == 'd') f.raw.insert({k, fld}), r = "(" + v + "a != " + v + "a || " + v + "b != " + v + "b)"; }
            else f.raw.insert({k, fld}), r = "(" + v + "a " + (bt == 3 ? "<" : bt == 2 ? ">" : "==") + " " + v + "b)";
            o.append(l.substr(last, at - last)); if (r.empty()) o.append(l.substr(at, end - at)); else o += r, ch = true;
            last = end;
        }
        if (ch) { o.append(l.substr(last)); L[i] = st.keep(std::move(o)); }
    }
    for (auto& u : f.raw) {
        char b[96]; const char* t = u.k == 'i' ? "int64_t" : u.k == 'u' ? "uint64_t" : "double";
        if (u.k == 'q') snprintf(b, sizeof b, "int cq%d;", u.f); else snprintf(b, sizeof b, "%s c%c%da, c%c%db;", t, u.k, u.f, u.k, u.f);
        f.dec.push_back(b);
    }
}

// ---------------------------------------------------------------- effects of blocks
static bool stops(Kind k) { return k == KALL || k == IC || k == OPQ || k == ITAIL || k == HL || k == SY; }
static const int64_t BAD = -1000000000;
static bool r1(sv l, int64_t* v) {                    // R1.match or R1P.search
    Rd r{l}; size_t a;
    auto val = [&](sv tail) { a = r.p; r.opt("-"); if (!r.lit("0x") || !r.hexU(nullptr)) return false; size_t e = r.p; if (!r.lit(tail) || !r.end()) return false; *v = hexsigned(l.substr(a, e - a)); return true; };
    if (r.lit("ctx->gpr[1] = ctx->gpr[1] + (int64_t)(") && val(");")) return true;
    for (size_t p = 0; (p = l.find("ctx->gpr[1] += ", p)) != sv::npos; p++) { r.p = p + 15; if (val(";")) return true; }
    return false;
}
static bool two_nums(sv l, sv a, sv b, sv c, sv* x, sv* y) { Rd r{l}; return r.lit(a) && r.dec(x) && r.lit(b) && r.dec(y) && r.lit(c) && r.end(); }
static Sum summary(const Fn& f) {
    Sum s; s.opaque = f.opaque; u128 csok = 0; int n = 0;
    for (sv l : f.lines) {
        if (n++ >= 40 || !starts(l, "uint64_t _cs_")) break;
        sv x, y; if (two_nums(l, "uint64_t _cs_", " = ctx->gpr[", "];", &x, &y) && x == y) csok |= B(decval(x));
    }
    s.b.reserve(f.blocks.size()); s.preds.resize(f.blocks.size());
    // blockeff (o.e: what a block reads, surely writes, may write) and events (ch, kill, dl), in one walk
    for (auto& b : f.blocks) {
        SumB o; o.k = b.k; o.arg = b.arg; o.suc = b.suc; for (auto& c : b.cases) if (c.isfn) o.sw.push_back(c.fn);
        u128 ch = 0, kill = 0; int64_t dl = 0; int e = b.k == P || stops(b.k) ? b.z : b.z + 1;
        for (int i = b.s; i < e; i++) {
            sv l = f.lines[i]; if (!has(l, "ctx->")) continue;
            Eff x1 = eff(l); u128 w = x1.w;
            o.e.u.a |= x1.u.a & ~o.e.d; o.e.u.b |= x1.u.b & ~o.e.d; o.e.d |= x1.d; o.e.w |= w;
            if (!w) continue;
            if (w & 2) { int64_t v; if (dl != BAD && r1(l, &v)) dl += v; else dl = BAD; w &= ~(u128)2; }
            sv x, y;
            if (two_nums(l, "ctx->gpr[", "] = _cs_", ";", &x, &y) && x == y && decval(x) < 32 && csok >> decval(x) & 1) { kill |= B(decval(x)); ch &= ~B(decval(x)); continue; }
            ch |= w; kill &= ~w;
        }
        o.ch = ch; o.kill = kill; o.dl = dl; s.b.push_back(std::move(o));
    }
    for (size_t i = 0; i < s.b.size(); i++) for (int t : s.b[i].suc) s.preds[t].push_back((int)i);
    return s;
}

// ---------------------------------------------------------------- the whole game
// Every function by its place in a table; the address of one that is not there: -1.
struct Game {
    std::vector<u32> addr; std::vector<Sum> f; std::unordered_map<u32, int> at;
    std::vector<M> ref; std::vector<u128> mod, retl; std::vector<int64_t> rd; std::vector<char> rdk;
    int find(u32 a) const { auto i = at.find(a); return i == at.end() ? -1 : i->second; }
};
// Registers read later, at the top of each block (both kinds): live_ in the Python script.
static void live(const Game& G, const Sum& f, u128 exitset, std::vector<M>& lin) {
    int nb = (int)f.b.size(); lin.assign(nb, M{});
    thread_local std::vector<int> W; thread_local std::vector<char> inw;
    W.resize(nb); inw.assign(nb, 1); for (int i = 0; i < nb; i++) W[i] = i;
    auto ref = [&](u32 a) { int i = G.find(a); return i < 0 ? M{ALL, 0} : G.ref[i]; };
    while (!W.empty()) {
        int b = W.back(); W.pop_back(); inw[b] = 0; const SumB& x = f.b[b]; M o;
        for (int t : x.suc) o |= lin[t];
        switch (x.k) {
        case KALL: { int g = G.find(x.arg); o.b &= ~(g < 0 ? ALL : G.mod[g]); o |= passed(g < 0 ? M{ALL, 0} : G.ref[g]); break; }
        case IC: o = M{INDREF2.a | (o.a & INDKEEP), INDREF2.b}; break;
        case OPQ: o = MALL; break;
        case ITAIL: o = MALL; o.a |= exitset; break;
        case HL: o = HLEREF2; o.a |= exitset; break;
        case SY: o.b &= ~HLEMOD; o |= HLEREF2; break;
        case RET: o = M{exitset, 0}; break;
        case CRET: o.a |= exitset; break;
        case TL: case CTAIL: o |= ref(x.arg); o.a |= exitset; break;
        case SW: o |= INDREF2; o.a |= exitset; for (u32 a : x.sw) o |= ref(a); break;
        default: break;
        }
        M n{x.e.u.a | (o.a & ~x.e.d), x.e.u.b | (o.b & ~x.e.d)};
        if (!(n == lin[b])) { lin[b] = n; for (int p : f.preds[b]) if (!inw[p]) inw[p] = 1, W.push_back(p); }
    }
}
struct Queue {                                        // first in, first out, each at most once
    std::deque<int> q; std::vector<char> in;
    explicit Queue(int n) : in(n, 1) { for (int i = 0; i < n; i++) q.push_back(i); }
    void add(int i) { if (!in[i]) in[i] = 1, q.push_back(i); }
    int take() { int i = q.front(); q.pop_front(); in[i] = 0; return i; }
};
static void analyse(Game& G) {
    int n = (int)G.f.size(); const u128 INDMOD = ALL & ~(u128)2;
    G.ref.resize(n); G.mod.resize(n); G.rd.assign(n, 0); G.rdk.assign(n, 0);
    std::vector<std::vector<int>> callers(n);
    for (int i = 0; i < n; i++) {
        bool all = G.f[i].opaque || G.f[i].hook; G.ref[i] = all ? MALL : M{}; G.mod[i] = all ? ALL : 0;
        auto by = [&](u32 a) { int g = G.find(a); if (g >= 0) callers[g].push_back(i); };
        for (auto& b : G.f[i].b) { if (b.k == KALL || b.k == CTAIL || b.k == TL) by(b.arg); else if (b.k == SW) for (u32 a : b.sw) by(a); }
    }
    for (auto& c : callers) { std::sort(c.begin(), c.end()); c.erase(std::unique(c.begin(), c.end()), c.end()); }
    std::vector<int> body(n, -1), outer(n, -1);       // a hooked function's own text (address | 1), and back
    for (int i = 0; i < n; i++) if (G.addr[i] & 1) { outer[i] = G.find(G.addr[i] & ~1u); if (outer[i] >= 0) body[outer[i]] = i; }
    // MOD: registers whose value at an exit may differ from the entry value. Non-volatile ones proven restored drop out.
    {
        Queue Q(n); struct St { u128 ch; int64_t dl; }; std::vector<St> ent; std::vector<char> seen; std::vector<int> W;
        while (!Q.q.empty()) {
            int a = Q.take(); const Sum& f = G.f[a];
            if (f.opaque) continue;
            if (f.hook) {                             // the wrapper leaves r1 where the function inside does
                int in = body[a];
                if (in >= 0 && G.rdk[in] && (!G.rdk[a] || G.rd[a] != G.rd[in])) { G.rdk[a] = 1; G.rd[a] = G.rd[in]; for (int c : callers[a]) Q.add(c); }
                continue;
            }
            int nb = (int)f.b.size(); if (!nb) unknown("an empty function");
            ent.assign(nb, St{0, 0}); seen.assign(nb, 0); seen[0] = 1; W.assign(1, 0); u128 res = 0; bool hasx = false; int64_t ex = 0;
            auto exit_ = [&](u128 c, int64_t d) { res |= c; if (!hasx) hasx = true, ex = d; else if (ex != d) ex = BAD; };
            while (!W.empty()) {
                int b = W.back(); W.pop_back(); const SumB& x = f.b[b]; u128 ch = ent[b].ch & ~x.kill; ch |= x.ch;
                int64_t dl = ent[b].dl == BAD || x.dl == BAD ? BAD : ent[b].dl + x.dl; bool go = true;
                if (x.k == KALL) {
                    int g = G.find(x.arg);
                    if (g < 0) ch = ALL, dl = BAD;
                    else {
                        ch |= G.mod[g] & ~(u128)2;
                        if (G.f[g].opaque) dl = BAD; else if (G.rdk[g]) dl = G.rd[g] == BAD || dl == BAD ? BAD : dl + G.rd[g]; else go = false;   // not evaluated yet: come back
                    }
                } else if (x.k == IC) ch |= INDMOD;
                else if (x.k == OPQ) ch = ALL, dl = BAD;
                else if (x.k == ITAIL) exit_(ALL, BAD);
                else if (x.k == HL) exit_(ch | HLEMOD, dl);
                else if (x.k == SY) ch |= HLEMOD;
                else if (x.k == RET || x.k == CRET) exit_(ch, dl);
                if (x.k == SW) exit_(ALL, BAD);       // the default case leaves for an unknown function
                if (x.k == TL || x.k == CTAIL) {
                    int g = G.find(x.arg);
                    if (g < 0 || G.f[g].opaque) exit_(ALL, BAD);
                    else if (G.rdk[g]) exit_(ch | (G.mod[g] & ~(u128)2), dl == BAD || G.rd[g] == BAD ? BAD : dl + G.rd[g]);
                    else res |= ch | (G.mod[g] & ~(u128)2);
                }
                if (go) for (int t : x.suc) {
                    St s{ch, dl}; if (seen[t]) s.ch |= ent[t].ch, s.dl = ent[t].dl == dl ? dl : BAD;
                    if (!seen[t] || s.ch != ent[t].ch || s.dl != ent[t].dl) seen[t] = 1, ent[t] = s, W.push_back(t);
                }
            }
            if (hasx && ex) res |= 2;
            bool changed = false;
            if ((res | G.mod[a]) != G.mod[a]) G.mod[a] |= res, changed = true;
            if (hasx && (!G.rdk[a] || G.rd[a] != ex)) {
                int64_t d = ex; if (G.rdk[a]) d = BAD, G.mod[a] |= 2;
                if (!G.rdk[a] || G.rd[a] != d) G.rdk[a] = 1, G.rd[a] = d, changed = true;
            }
            if (changed) { if (G.addr[a] & 1) { if (outer[a] >= 0) Q.add(outer[a]); } else for (int c : callers[a]) Q.add(c); }
        }
    }
    std::vector<M> lin;
    // REF: upward exposed reads
    for (Queue Q(n); !Q.q.empty();) {
        int a = Q.take(); if (G.f[a].opaque || G.f[a].hook) continue;
        live(G, G.f[a], 0, lin); if (lin.empty()) continue;
        if (!(lin[0] == G.ref[a])) { G.ref[a] = lin[0]; for (int c : callers[a]) Q.add(c); }
    }
    // RETLIVE: what callers read of a function's registers after it returned
    G.retl.resize(n); for (int i = 0; i < n; i++) G.retl[i] = (G.f[i].hook || G.addr[i] & 1 ? RETB : RETM) | NV;
    u128 indret = RETM | NV, inds = 0; Queue Q(n);
    while (!Q.q.empty() || (inds & RETB & ~indret)) {
        if (Q.q.empty()) { indret |= inds & RETB; for (int i = 0; i < n; i++) G.retl[i] |= indret, Q.add(i); }     // any function may be the one that call reached
        int a = Q.take(); const Sum& f = G.f[a];
        if (f.hook && body[a] >= 0 && (G.retl[a] & ~G.retl[body[a]])) G.retl[body[a]] |= G.retl[a], Q.add(body[a]);
        if (f.opaque || f.hook) continue;
        live(G, f, G.retl[a], lin);
        for (auto& b : f.b) {
            if (b.k == KALL || b.k == IC) {
                u128 o = 0; for (int t : b.suc) o |= lin[t].a;
                if (b.k == IC) { inds |= o & ALL; continue; }
                int g = G.find(b.arg); if (g < 0) continue;
                u128 x = o & ~G.retl[g] & ALL & G.mod[g];                                    // only what the callee may have changed matters
                if (x) G.retl[g] |= x, Q.add(g);
            } else if (b.k == TL || b.k == CTAIL || b.k == SW) {
                auto to = [&](u32 t) { int g = G.find(t); if (g >= 0 && (G.retl[a] & ~G.retl[g])) G.retl[g] |= G.retl[a], Q.add(g); };
                if (b.k == SW) for (u32 t : b.sw) to(t); else to(b.arg);
            }
        }
    }
}

// ---------------------------------------------------------------- the new text
static int low(u128 m) { return (u64)m ? __builtin_ctzll((u64)m) : 64 + __builtin_ctzll((u64)(m >> 64)); }
template <class F> static void bits(u128 m, F f) { while (m) { int b = low(m); f(b); m &= m - 1; } }
static void nm(string& o, int b) {
    if (b == XER) o += "_xer"; else if (b == CTR) o += "_ctr"; else { o += b < 32 ? "_r" : b < 64 ? "_f" : "_v"; num(o, b & 31); }
}
static void cx(string& o, int b) {
    if (b == XER) o += "ctx->xer"; else if (b == CTR) o += "ctx->ctr"; else { o += b < 32 ? "ctx->gpr[" : b < 64 ? "ctx->fpr[" : "ctx->vr["; num(o, b & 31); o += ']'; }
}
static void ren(string& o, sv l) {
    sv z = xz(l); if (!z.empty()) { o += "memset(&_v"; o += z; o += ", 0, 16);"; return; }
    Ref m; size_t last = 0, from = 0;
    while (next_ref(l, from, m)) {                    // RN: as REG, but the & stays and cr is no register
        from = m.end; if (m.bit < 0) continue;
        size_t at = m.amp ? m.at + 1 : m.at; o.append(l.substr(last, at - last)); last = m.end;
        if (m.kind == 3) o += "_xer"; else if (m.kind == 4) o += "_ctr"; else { o += m.kind == 0 ? "_r" : m.kind == 1 ? "_f" : "_v"; o += m.num; }
    }
    o.append(l.substr(last));
}
static void flush(string& o, u128 m) { bool f = true; bits(m, [&](int b) { if (!f) o += ' '; f = false; cx(o, b); o += " = "; nm(o, b); o += ';'; }); }
static void fetch(string& o, u128 m) { bool f = true; bits(m, [&](int b) { if (!f) o += ' '; f = false; nm(o, b); o += " = "; cx(o, b); o += ';'; }); }


template <class F> static void emit(const Fn& f, const Sum& sm, const Game& G, int self, F out) {
    auto& Bk = f.blocks; auto& L = f.lines; int nb = (int)Bk.size();
    auto refb = [&](u32 a) { int g = G.find(a); return g < 0 ? ALL : both(G.ref[g]); };
    auto modb = [&](u32 a) { int g = G.find(a); return g < 0 ? ALL : G.mod[g]; };
    // may-dirty: local differs from ctx
    std::vector<u128> din(nb, 0), dex(nb, 0); std::vector<char> seen(nb, 0); std::vector<int> W{0}; seen[0] = 1;
    while (!W.empty()) {
        int b = W.back(); W.pop_back(); Kind k = Bk[b].k; u128 d = (din[b] | sm.b[b].e.w) & LOCAL, o = d; dex[b] = d;
        if (k == KALL) o = d & ~(refb(Bk[b].arg) | NV | modb(Bk[b].arg)); else if (k == IC || k == OPQ) o = 0; else if (k == SY) o = d & ~(HLEREF | HLEMOD);
        for (int t : Bk[b].suc) { u128 n = din[t] | o; if (!seen[t] || n != din[t]) seen[t] = 1, din[t] = n, W.push_back(t); }
    }
    for (int b = 0; b < nb; b++) if (!seen[b]) dex[b] = sm.b[b].e.w & LOCAL;
    const u128 retl = G.retl[self];
    auto livein = [&](u32 a) { int g = G.find(a); return g < 0 ? ALL : both(G.ref[g]) | retl; };      // what a jump into another function needs, see live
    std::vector<M> full; live(G, sm, retl, full);
    std::vector<u128> lin(nb, 0), fl(nb, 0); std::vector<char> inw(nb, 1); W.resize(nb); for (int i = 0; i < nb; i++) W[i] = i;
    while (!W.empty()) {
        int b = W.back(); W.pop_back(); inw[b] = 0; const Block& x = Bk[b]; u128 o = 0, fo = 0, D = dex[b], y;
        for (int t : x.suc) o |= lin[t], fo |= full[t].a;
        switch (x.k) {
        case KALL: { u128 m = modb(x.arg); y = D & (refb(x.arg) | NV | (m & (o | fo))); fl[b] = y; o = y | (o & ~m); break; }
        case IC: fl[b] = o = D & (INDREF | NV); break;            // every register may come back changed
        case OPQ: case ITAIL: fl[b] = o = D; break;
        case SY: y = D & (HLEREF | NV | (HLEMOD & (o | fo))); fl[b] = y; o = y | (o & ~HLEMOD); break;
        case HL: fl[b] = o = D & (HLEREF | NV | retl); break;
        case RET: case CRET: y = D & (retl | NV); fl[b] = y; o |= y; break;
        case TL: case CTAIL: y = D & (livein(x.arg) | NV); fl[b] = y; o |= y; break;
        case SW: fl[b] = D; o |= D; break;            // a target outside the table: everything is written back
        default: break;
        }
        const Eff& e = sm.b[b].e; u128 n = (e.u.a & LOCAL) | (o & ~e.d);
        if (n != lin[b]) { lin[b] = n; for (int p : sm.preds[b]) if (!inw[p]) inw[p] = 1, W.push_back(p); }
    }
    u128 allr = 0; for (int b = 0; b < nb; b++) allr |= sm.b[b].e.u.a | sm.b[b].e.w | lin[b];
    // entry. The _cs_ copies come first in the body and are declarations: they stay on top
    string r; u128 ld = lin[0] & LOCAL;
    bits(allr & LOCAL, [&](int b) {
        r = b < 32 || b == CTR ? "uint64_t " : b < 64 ? "double " : b < 96 ? "alignas(16) ppu_vr " : "uint32_t "; nm(r, b);
        if (ld >> b & 1) r += " = ", cx(r, b);
        r += ';'; out(r);
    });
    for (auto& d : f.dec) out(d);
    std::vector<string> nw; size_t nn = 0;
    auto push = [&]() -> string& { if (nn == nw.size()) nw.emplace_back(); string& s = nw[nn++]; s.clear(); return s; };
    for (int b = 0; b < nb; b++) {
        const Block& x = Bk[b]; Kind k = x.k; u128 o = 0;
        // CR liveness inside the block, backwards: a field write nothing reads is dropped
        for (int t : x.suc) o |= both(full[t]);
        switch (k) {
        case KALL: o |= refb(x.arg); break;
        case IC: o |= INDREF; break;
        case OPQ: case ITAIL: o = ALL; break;
        case HL: o |= HLEREF | retl; break;
        case SY: o |= HLEREF; break;
        case RET: o = retl; break;
        case CRET: o |= retl; break;
        case TL: case CTAIL: o |= livein(x.arg); break;
        case SW: o |= INDREF | retl; for (auto& c : x.cases) if (c.isfn) o |= livein(c.fn); break;
        default: break;
        }
        nn = 0;
        if (k != P && !stops(k)) { Eff e = eff(L[x.z]); o = both(e.u) | (o & ~e.d); }
        for (int i = x.z - 1; i >= x.s; i--) {
            sv l = L[i];
            if (!has(l, "ctx->")) { push() = l; continue; }
            Eff e = eff(l); u128 u = both(e.u);
            if (has(l, "ctx->cr = ")) {
                Cmp c; Sc s;
                if (cmp(l, c)) {
                    int fld = 7 - c.sh / 4; char k0 = c.ty[0]; bool keep = o >> (CRB + fld) & 1, use = f.raw.count({k0, fld}); o = u | (o & ~e.d);
                    if (!use && !keep) continue;
                    string& q = push();
                    if (use) { string v = {'c', k0, (char)('0' + fld)}; q += v; q += "a = "; ren(q, c.a); q += "; "; q += v; q += "b = "; ren(q, c.b); q += ';'; }
                    if (keep) { if (use) q += ' '; ren(q, l); }
                    continue;
                }
                if (sc(l, s)) {
                    bool keep = o >> CRB & 1; o = u | (o & ~e.d); string& q = push(); ren(q, s.head);
                    if (f.raw.count({'q', 0})) q += "cq0 = _sc; ";
                    if (keep) { q += "ctx->cr = (ctx->cr & ~(0xFu << 28)) | (_sc ? (2u << 28) : 0u)"; ren(q, s.so); q += ';'; }
                    ren(q, s.rest); continue;
                }
                if (e.d && !(e.w & ~CRALL) && !(e.d & o) && starts(l, "ctx->cr = ") && l.find("ctx->cr = ", 10) == sv::npos) continue;
            }
            o = u | (o & ~e.d); ren(push(), l);
        }
        while (nn) out(nw[--nn]);
        string F_; flush(F_, fl[b]); sv t = k != P ? L[x.z] : sv{}, c; u32 dummy;
        auto back = [&] { for (int q : x.suc) if (q <= b) return true; return false; };
        switch (k) {
        case P: break;
        case GOTO: if (x.suc[0] <= b) out("PPU_BACK;"); out(t); break;
        case COND: if (back()) out("PPU_BACK;"); r.clear(); ren(r, t); out(r); break;
        case SW: {
            bool bk = back(); for (auto& y : x.cases) if (y.isfn && y.fn <= f.a) bk = true;
            if (bk) out("PPU_BACK;");
            r = "switch ((uint32_t)_ctr) { ";
            for (auto& y : x.cases) {
                r += "case "; r += y.val; r += "u: ";
                if (!y.isfn) r += "goto loc_", r += y.lab, r += "; ";
                else r += "{ ", flush(r, dex[b] & (livein(y.fn) | NV)), r += " [[clang::musttail]] return func_", hex8(r, y.fn), r += "(ctx); } ";
            }
            r += "default: { "; flush(r, dex[b]); r += " PPU_ITAIL(ctx); } }"; out(r); break; }
        case KALL: case IC: case SY: case OPQ: {
            if (!F_.empty()) out(F_);
            r.clear(); const sv dr = " DRAIN_TRAMPOLINE(ctx);"; size_t a = 0, q;
            while ((q = t.find(dr, a)) != sv::npos) r.append(t.substr(a, q - a)), a = q + dr.size();
            r.append(t.substr(a)); out(r);
            u128 m = k == KALL ? modb(x.arg) : k == SY ? HLEMOD : ALL, ln = 0; for (int s : x.suc) ln |= lin[s];
            r.clear(); fetch(r, m & ln & LOCAL); if (!r.empty()) out(r); break; }
        case RET: case HL: case ITAIL: if (!F_.empty()) out(F_); out(t); break;
        case CRET: ifret(t, &c); r = "if ("; ren(r, c); r += ") { "; r += F_; r += " return; }"; out(r); break;
        case TL: if (x.arg <= f.a) out("PPU_BACK;"); if (!F_.empty()) out(F_); r = "[[clang::musttail]] return func_"; hex8(r, x.arg); r += "(ctx);"; out(r); break;
        case CTAIL:
            iftail(t, &c, &dummy); r = x.arg <= f.a ? "PPU_BACK; if (" : "if ("; ren(r, c); r += ") { "; r += F_; r += " [[clang::musttail]] return func_"; hex8(r, x.arg); r += "(ctx); }"; out(r); break;
        }
    }
}

// ---------------------------------------------------------------- PLAIN: what changes in every line of text
static bool wordstart(sv s, size_t p) { return !p || !word(s[p - 1]); }
static void replace_all(string& s, sv a, sv b) { for (size_t p = 0; (p = s.find(a, p)) != string::npos; p += b.size()) s.replace(p, a.size(), b); }
// `(\S+) = vm_readNN\(ea\); ctx->reserve_addr = \(uint32_t\)ea; ctx->reserve_value = \1;`
static void larx(string& s, sv rd, sv to) {
    string mid = " = " + string(rd) + "(ea); ctx->reserve_addr = (uint32_t)ea; ctx->reserve_value = ";
    for (size_t p = 0; (p = s.find(mid, p)) != string::npos;) {
        size_t a = p; while (a && !space(s[a - 1])) a--;
        size_t v = p + mid.size(); bool ok = false;
        for (; a < p; a++) { sv x = sv(s).substr(a, p - a); if (!s.compare(v, x.size(), x) && v + x.size() < s.size() && s[v + x.size()] == ';') { ok = true; break; } }
        if (!ok) { p++; continue; }
        string x = s.substr(a, p - a), r = x + " = " + string(to) + "(ctx, &_mm, ea);"; s.replace(a, v + x.size() + 1 - a, r); p = a + r.size();
    }
}
static void vs_loop(string& s, sv tail, sv fn) {      // stvlx, stvrx
    const sv head = "uint32_t sh = (uint32_t)(ea & 0xF); uint8_t* m = vm_base + (uint32_t)(ea & ~0xFULL); const uint8_t* s = (const uint8_t*)&";
    for (size_t p = 0; (p = s.find(head, p)) != string::npos;) {
        size_t a = p + head.size() - 1, e = s.find(';', a);
        if (e == string::npos || e == a + 1 || s.compare(e, tail.size(), tail)) { p++; continue; }
        string r = string(fn) + "(&_mm, ea, " + s.substr(a, e - a) + ");"; s.replace(p, e + tail.size() - p, r); p += r.size();
    }
}
enum { F_READ32 = 1, F_RESERVE = 2, F_STCX = 4, F_ICALL = 8, F_RAW16 = 16, F_VMRAW = 32, F_LVX = 64, F_MEMSET = 128, F_SH = 256, F_TRAMP = 512, F_VOID = 1024, F_JUMP = 2048 };
static int scan(sv l) {                               // which of the forms below a line can hold
    int r = 0; const char *p = l.data(), *e = p + l.size();
    while (p < e) {
        if (!word(*p)) { p++; continue; }
        const char* s = p; while (p < e && word(*p)) p++;
        size_t n = p - s; sv w(s, n);
        switch (*s) {
        case 'v': if (w == "vm_read32") r |= F_READ32; else if (w == "vm_raw_ld16" || w == "vm_raw_st16") r |= F_RAW16; else if (w == "vmx_lvlx" || w == "vmx_lvrx") r |= F_LVX; else if (w == "void") r |= F_VOID; break;
        case 'r': if (w == "reserve_addr") r |= F_RESERVE; break;
        case 'p': if (w == "ps3_indirect_call") r |= F_ICALL; else if (n > 6 && !memcmp(s, "ppu_st", 6)) r |= F_STCX; break;
        case 'V': if (w == "VM_RAW_LD" || w == "VM_RAW_ST") r |= F_VMRAW; break;
        case 'm': if (w == "memset") r |= F_MEMSET; break;
        case 's': if (w == "sh") r |= F_SH; else if (w == "setjmp") r |= F_JUMP; break;
        case 'g': if (w == "g_trampoline_fn") r |= F_TRAMP; else if (n > 8 && (!memcmp(s, "gt5_jmp_", 8) || !memcmp(s, "gt5_orig", 8))) r |= F_JUMP; break;
        }
    }
    return r;
}
static bool void_func(sv l, size_t* paren) {          // ^(?:static |extern )?(?:"C" )?void \w*func_[0-9A-F]{8}\w* then `(`
    Rd r{l}; if (!r.lit("static ")) r.opt("extern "); r.opt("\"C\" "); sv w;
    if (!r.lit("void ") || !r.run(word, &w)) return false;
    bool ok = false; for (size_t p = 0; (p = w.find("func_", p)) != sv::npos; p++) { Rd q{w, p + 5}; sv x; if (q.hex8(&x)) { ok = true; break; } }
    *paren = r.p; return ok;
}
static void plain(string& s, int f) {
    if (f & F_RESERVE) { larx(s, "vm_read32", "ppu_lwarx"); larx(s, "vm_read64", "ppu_ldarx"); }
    if (f & F_STCX) {
        replace_all(s, "&& ppu_stwcx32(ea, (uint32_t)ctx->reserve_value, ", "&& ppu_sc32(ctx, (uint32_t)ea, ");
        replace_all(s, "&& ppu_stdcx64(ea, (uint64_t)ctx->reserve_value, ", "&& ppu_sc64(ctx, (uint32_t)ea, ");
        replace_all(s, "&& ppu_stdcx64(ea, ctx->reserve_value, ", "&& ppu_sc64(ctx, (uint32_t)ea, ");
    }
    if (f & F_ICALL) for (size_t p = 0; (p = s.find("; ps3_indirect_call(ctx);", p)) != string::npos; p++) {
        size_t a = p; while (a && hexu(s[a - 1])) a--;
        if (a < p && ends(sv(s).substr(0, a), "ctx->lr = 0x")) s.replace(p, 25, "; ppu_icall(ctx);");
    }
    if (f & F_READ32) for (size_t p = 0; (p = s.find("vm_read32(", p)) != string::npos; p += 10) {      // POLL
        if (!wordstart(s, p)) continue;
        Rd r{s, p + 10}; sv n; r.opt("(");
        if (!r.lit("_r") && !r.lit("ctx->gpr[")) continue;
        if (!r.dec(&n)) continue;
        r.opt("]"); if (!r.lit(" + ")) continue;
        size_t a = r.p; r.opt("-"); bool ok;
        if (r.lit("0x") && r.run(hexa, nullptr)) ok = true; else { r.p = a; r.opt("-"); ok = r.dec(nullptr); }
        bool np = n == "1" || n == "2";
        if (!np && ok) {
            sv v = sv(s).substr(a, r.p - a); bool neg = v[0] == '-'; if (neg) v.remove_prefix(1);
            bool hx = starts(v, "0x"); if (hx) v.remove_prefix(2); else if (v.size() > 1 && v[0] == '0') unknown("a number");
            u64 k = 0; for (char c : v) k = k * (hx ? 16 : 10) + (digit(c) ? c - '0' : (c | 32) - 'a' + 10);
            np = !(k == 0 || (k == 8 && !neg));
        }
        if (np) s.insert(p + 9, "_np"), p += 3;
    }
    if (f & F_RAW16) for (size_t p = 0; (p = s.find("vm_raw_", p)) != string::npos; p++) {
        sv x = sv(s).substr(p + 7, 5); if (wordstart(s, p) && (x == "ld16(" || x == "st16(")) s.replace(p, 12, x == "ld16(" ? "ppu_ld16(&_mm, " : "ppu_st16(&_mm, ");
    }
    if ((f & F_MEMSET) && (f & F_VMRAW)) {
        const sv head = "ea &= ~3ULL; memset(&";
        for (size_t p = 0; (p = s.find(head, p)) != string::npos; p++) {
            if (!wordstart(s, p)) continue;
            size_t a = p + head.size() - 1, e = s.find_first_of(",;", a);
            if (e == string::npos || e == a + 1) continue;
            string x = s.substr(a, e - a); Rd r{s, e};
            if (!r.lit(", 0, 16); { uint32_t _e = VM_RAW_LD(uint32_t, ea); memcpy((uint8_t*)") || !r.lit(x) || !r.lit(" + (ea & 15), &_e, 4); } }")) continue;
            s.replace(p, r.p - p, "ea &= ~3ULL; ppu_lvewx(&_mm, " + x + ", ea); }");
        }
    }
    if (f & F_VMRAW) for (size_t p = 0; (p = s.find("VM_RAW_", p)) != string::npos; p++) {
        sv x = sv(s).substr(p + 7, 3); if (wordstart(s, p) && (x == "LD(" || x == "ST(")) s.replace(p, 7, "PPU_RAW_"), p++;
    }
    if (f & F_LVX) for (size_t p = 0; (p = s.find("vmx_lv", p)) != string::npos; p++) {
        if (!wordstart(s, p)) continue;
        Rd r{s, p + 6}; if (!(r.lit("lx(&") || r.lit("rx(&"))) continue;
        size_t e = s.find_first_of(",;", r.p); if (e == string::npos || e == r.p || s.compare(e, 12, ", vm_base + ")) continue;
        s.replace(e + 2, 10, "_mm.vb + ");
    }
    if (f & F_MEMSET) for (size_t p = 0; (p = s.find("memset(vm_base + (uint32_t)ea, 0, 128);", p)) != string::npos; p++) if (wordstart(s, p)) s.replace(p + 7, 7, "_mm.vb");
    if (f & F_SH) {
        vs_loop(s, "; for (uint32_t i = 0; i < 16u - sh; i++) m[sh + i] = s[i];", "ppu_stvlx");
        vs_loop(s, "; for (uint32_t i = 16u - sh; i < 16u; i++) m[i - (16u - sh)] = s[i];", "ppu_stvrx");
    }
    if (f & F_ICALL) for (size_t p = 0; (p = s.find("ps3_indirect_call(ctx); return; }", p)) != string::npos; p++) {
        if (!wordstart(s, p)) continue;
        size_t n = 33; if (!s.compare(p + n, 8, " return;")) n += 8;
        s.replace(p, n, "PPU_ITAIL(ctx); }");
    }
    if (f & F_TRAMP) for (size_t p = 0; (p = s.find("{ g_trampoline_fn = ", p)) != string::npos; p++) {
        Rd r{s, p}; sv x; if (!tramp(r, &x)) continue;
        string t = "{ [[clang::musttail]] return func_" + string(x) + "(ctx); }"; s.replace(p, r.p - p, t);
    }
    if (f & F_VOID) {
        size_t p; const sv a = "(ppu_context* ctx)";
        if (void_func(s, &p) && !s.compare(p, a.size(), a)) {
            sv t = sv(s).substr(p + a.size());
            if (t.empty() || starts(t, "{") || starts(t, " {")) s.replace(p, a.size(), "(ppu_context* __restrict __attribute__((noescape)) ctx)");
            else if (starts(t, ";")) s.replace(p, a.size(), "(ppu_context* __attribute__((noescape)) ctx)");
        }
    }
}

// ---------------------------------------------------------------- SHA-1 (RFC 3174), BLAKE2b (RFC 7693)
static string hex(const u8* p, int n) { string r; char b[4]; for (int i = 0; i < n; i++) snprintf(b, sizeof b, "%02x", p[i]), r += b; return r; }
static string sha1(const void* data, size_t n) {
    u32 h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0}; const u8* p = (const u8*)data;
    auto rol = [](u32 x, int k) { return x << k | x >> (32 - k); };
    auto blk = [&](const u8* q) {
        u32 w[80]; for (int i = 0; i < 16; i++) w[i] = (u32)q[4 * i] << 24 | q[4 * i + 1] << 16 | q[4 * i + 2] << 8 | q[4 * i + 3];
        for (int i = 16; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        u32 a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++) {
            u32 f = i < 20 ? (b & c) | (~b & d) : i < 40 ? b ^ c ^ d : i < 60 ? (b & c) | (b & d) | (c & d) : b ^ c ^ d, k = i < 20 ? 0x5A827999 : i < 40 ? 0x6ED9EBA1 : i < 60 ? 0x8F1BBCDC : 0xCA62C1D6;
            u32 t = rol(a, 5) + f + e + k + w[i]; e = d; d = c; c = rol(b, 30); b = a; a = t;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
    };
    size_t i = 0; for (; i + 64 <= n; i += 64) blk(p + i);
    u8 t[128] = {}; size_t r = n - i; memcpy(t, p + i, r); t[r] = 0x80; size_t e = r + 9 > 64 ? 128 : 64; u64 bitsn = (u64)n * 8;
    for (int k = 0; k < 8; k++) t[e - 1 - k] = (u8)(bitsn >> (8 * k));
    blk(t); if (e == 128) blk(t + 64);
    u8 o[20]; for (int k = 0; k < 20; k++) o[k] = (u8)(h[k / 4] >> (24 - 8 * (k % 4)));
    return hex(o, 20);
}
static string blake2b6(const void* data, size_t n) {  // digest_size=6
    static const u64 IV[8] = {0x6a09e667f3bcc908ull, 0xbb67ae8584caa73bull, 0x3c6ef372fe94f82bull, 0xa54ff53a5f1d36f1ull, 0x510e527fade682d1ull, 0x9b05688c2b3e6c1full, 0x1f83d9abfb41bd6bull, 0x5be0cd19137e2179ull};
    static const u8 SG[12][16] = {{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},{14,10,4,8,9,15,13,6,1,12,0,2,11,7,5,3},{11,8,12,0,5,2,15,13,10,14,3,6,7,1,9,4},{7,9,3,1,13,12,11,14,2,6,5,10,4,0,15,8},
        {9,0,5,7,2,4,10,15,14,1,11,12,6,8,3,13},{2,12,6,10,0,11,8,3,4,13,7,5,15,14,1,9},{12,5,1,15,14,13,4,10,0,7,6,3,9,2,8,11},{13,11,7,14,12,1,3,9,5,0,15,4,8,6,2,10},
        {6,15,14,9,11,3,0,8,12,2,13,7,1,4,10,5},{10,2,8,4,7,6,1,5,15,11,9,14,3,12,13,0},{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},{14,10,4,8,9,15,13,6,1,12,0,2,11,7,5,3}};
    u64 h[8]; memcpy(h, IV, sizeof h); h[0] ^= 0x01010000 ^ 6; const u8* p = (const u8*)data;
    auto ror = [](u64 x, int k) { return x >> k | x << (64 - k); };
    auto blk = [&](const u8* q, u64 t, bool last) {
        u64 m[16], v[16]; memcpy(m, q, 128); memcpy(v, h, 64); memcpy(v + 8, IV, 64); v[12] ^= t; if (last) v[14] = ~v[14];
        auto g = [&](int a, int b, int c, int d, u64 x, u64 y) { v[a] += v[b] + x; v[d] = ror(v[d] ^ v[a], 32); v[c] += v[d]; v[b] = ror(v[b] ^ v[c], 24); v[a] += v[b] + y; v[d] = ror(v[d] ^ v[a], 16); v[c] += v[d]; v[b] = ror(v[b] ^ v[c], 63); };
        for (auto& s : SG) {
            g(0, 4, 8, 12, m[s[0]], m[s[1]]); g(1, 5, 9, 13, m[s[2]], m[s[3]]); g(2, 6, 10, 14, m[s[4]], m[s[5]]); g(3, 7, 11, 15, m[s[6]], m[s[7]]);
            g(0, 5, 10, 15, m[s[8]], m[s[9]]); g(1, 6, 11, 12, m[s[10]], m[s[11]]); g(2, 7, 8, 13, m[s[12]], m[s[13]]); g(3, 4, 9, 14, m[s[14]], m[s[15]]);
        }
        for (int i = 0; i < 8; i++) h[i] ^= v[i] ^ v[i + 8];
    };
    size_t i = 0; for (; n - i > 128; i += 128) blk(p + i, i + 128, false);
    u8 t[128] = {}; memcpy(t, p + i, n - i); blk(t, n, true);
    return hex((const u8*)h, 6);
}

// ---------------------------------------------------------------- files
static FILE* open(const fs::path& p, bool w) {
#ifdef _WIN32
    return _wfopen(p.c_str(), w ? L"wb" : L"rb");
#else
    return fopen(p.c_str(), w ? "wb" : "rb");
#endif
}
static bool load(const fs::path& p, string& s) {
    FILE* f = open(p, false); if (!f) return false;
    std::error_code ec; auto n = fs::file_size(p, ec); s.resize(ec ? 0 : (size_t)n);
    size_t got = s.empty() ? 0 : fread(s.data(), 1, s.size(), f); bool ok = got == s.size() && !ferror(f); fclose(f); return ok;
}
static string must(const fs::path& p) { string s; if (!load(p, s)) unknown("cannot read " + p.filename().string()); return s; }
static void lf(string& s) { size_t o = s.find("\r\n"); if (o == string::npos) return; for (size_t i = o; i < s.size(); i++) if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) s[o++] = s[i]; s.resize(o); }
// Written only when changed, whole: the build leaves the object of an unchanged file alone.
static int put(const fs::path& p, const string& s) {
    { string was; if (load(p, was) && was == s) return 0; }
    fs::path t = p; t += ".tmp"; FILE* f = open(t, true); if (!f) unknown("cannot write " + p.filename().string());
    bool ok = fwrite(s.data(), 1, s.size(), f) == s.size(); if (fclose(f)) ok = false;
    std::error_code ec; if (ok) fs::rename(t, p, ec);
    if (!ok || ec) { fs::remove(t, ec); unknown("cannot write " + p.filename().string()); }
    return 1;
}
struct Seg { u64 va; sv d; };
static u64 be(const char* p, int n) { u64 r = 0; for (int i = 0; i < n; i++) r = r << 8 | (u8)p[i]; return r; }
static std::vector<Seg> segments(const string& d, bool code) {       // elf_segments, and the ones Busy looks at
    std::vector<Seg> r;
    if (d.size() < 64 || d.compare(0, 6, "\x7f" "ELF\x02\x02")) return r;
    u64 ph = be(&d[32], 8); int n = (int)be(&d[56], 2);
    for (int i = 0; i < n; i++) {
        u64 o = ph + 56ull * i; if (o + 56 > d.size()) return {};
        u32 t = (u32)be(&d[o], 4), fl = (u32)be(&d[o + 4], 4); u64 off = be(&d[o + 8], 8), va = be(&d[o + 16], 8), size = be(&d[o + 32], 8);
        if (t == 1 && (code ? fl & 1 : size != 0) && off <= d.size()) r.push_back({va, sv(d).substr(off, size)});
    }
    return r;
}

// Hooks and wraps: scripts/ppu_native_patch.py's hook_text.
struct Pin { int kind; int n; string sha; };          // 0 the lifted text, 1 elf:, 2 near:
struct Hook { u32 a; bool wrap; string name; Pin pin; };
static std::vector<Hook> read_list(const fs::path& p) {
    std::vector<Hook> out; string s = must(p); size_t i = 0;
    auto lhex = [](char c) { return digit(c) || (c >= 'a' && c <= 'f'); };
    while (i < s.size()) {
        size_t e = s.find('\n', i); if (e == string::npos) e = s.size(); sv l = sv(s).substr(i, e - i); i = e + 1;
        l = l.substr(0, l.find('#')); std::vector<sv> f;
        for (size_t k = 0; k < l.size();) { while (k < l.size() && space(l[k])) k++; size_t q = k; while (q < l.size() && !space(l[q])) q++; if (q > k) f.push_back(l.substr(k, q - k)); k = q; }
        if (f.empty()) continue;
        auto bad = [] { unknown("ppu_natives.txt has a line of another form"); };
        if (f.size() != 3 || f[0].size() > 8) bad();
        for (char c : f[0]) if (!hexa(c)) bad();
        Rd r{f[2]}; Pin pin{0, 0, {}}; sv n, h; if (r.lit("elf:")) pin.kind = 1; else if (r.lit("near:")) pin.kind = 2;
        if (pin.kind) { if (!r.dec(&n) || n.size() > 5 || !r.lit(":")) bad(); pin.n = decval(n); }
        if (!r.run(lhex, &h) || h.size() != 40 || !r.end()) bad();
        pin.sha = h;
        if (f[1] == "leaf") { if (pin.kind) bad(); continue; }
        bool wrap = starts(f[1], "wrap:"); if (!wrap && !starts(f[1], "hook:")) bad();
        sv name = f[1].substr(5); if (name.empty()) bad(); for (char c : name) if (!(digit(c) || c == '_' || (c >= 'a' && c <= 'z'))) bad();
        out.push_back({hexval(f[0]), wrap, string(name), pin});
    }
    return out;
}
struct Elf {
    string d; std::vector<Seg> seg;
    explicit Elf(const fs::path& p) { if (load(p, d)) seg = segments(d, false); else d.clear(); }
    string sha(u32 a, int n) const { for (auto& s : seg) if (s.va <= a && a + 4ull * n <= s.va + s.d.size()) return sha1(s.d.data() + (a - s.va), 4 * n); return ""; }
    static string loose(sv w, size_t at, int n) {     // how far a b or bl goes is left out
        string b(w.substr(at, 4 * n)); for (int i = 0; i < n; i++) if ((u8)b[4 * i] >> 2 == 18) b[4 * i] = (char)(b[4 * i] & 0xFC), b[4 * i + 1] = b[4 * i + 2] = 0, b[4 * i + 3] = (char)(b[4 * i + 3] & 3);
        return sha1(b.data(), b.size());
    }
    string near(u32 a, int n) const { if (seg.empty()) return ""; auto& s = seg[0]; return s.va <= a && a + 4ull * n <= s.va + s.d.size() ? loose(s.d, a - s.va, n) : ""; }
    std::vector<u32> places(u32 a, int n, const string& sha) const {
        std::vector<u32> r; if (seg.empty()) return r;
        auto& s = seg[0]; int64_t lo = std::max<int64_t>(s.va, (int64_t)a - 512), hi = std::min<int64_t>((int64_t)(s.va + s.d.size()) - 4 * n, (int64_t)a + 512);
        for (int64_t o = lo; o <= hi; o += 4) if (loose(s.d, o - s.va, n) == sha) r.push_back((u32)o);
        return r;
    }
};
static std::vector<Hook> placed(const std::vector<Hook>& l, const Elf& e) {
    std::vector<Hook> out; int near = 0, fit = 0;
    for (auto& h : l) if (h.pin.kind != 2) out.push_back(h); else near++, fit += e.near(h.a, h.pin.n) == h.pin.sha;
    if (!near || 4 * fit < near) return out;
    for (auto& h : l) if (h.pin.kind == 2) { auto at = e.places(h.a, h.pin.n, h.pin.sha); if (at.size() == 1) out.push_back(h), out.back().a = at[0]; }
    return out;
}
struct Group { u32 a; std::vector<Hook> h; };
static std::vector<Group> by_address(const std::vector<Hook>& l) {
    std::vector<Group> g; std::unordered_map<u32, size_t> at;
    for (auto& h : l) { auto it = at.find(h.a); if (it == at.end()) it = at.emplace(h.a, g.size()).first, g.push_back({h.a, {}}); g[it->second].h.push_back(h); }
    return g;
}
static void hook_text(string& s, const std::vector<Group>& groups, const Elf& elf) {
    // where every `void func_X(ppu_context* ctx) {` line is
    std::unordered_map<u32, size_t> at; const sv sig = "(ppu_context* ctx) {";
    auto look = [&](size_t p) { Rd r{s, p}; sv x; if (r.lit("void func_") && r.hex8(&x) && r.lit(sig) && s.find('\n', p) != string::npos) at.emplace(hexval(x), p); };
    look(0); for (size_t p = 0; (p = s.find("\nvoid func_", p)) != string::npos; p++) look(p + 1);
    std::vector<size_t> ins; string tail;
    for (auto& g : groups) {
        auto it = at.find(g.a); if (it == at.end()) continue;
        size_t a = it->second, e = s.find('\n', a) + 1;
        for (;; e = s.find('\n', e) + 1) {            // ^\}[ \t]*\r?$
            if (s[e] == '}') { size_t q = e + 1; while (q < s.size() && (s[q] == ' ' || s[q] == '\t')) q++; if (q < s.size() && s[q] == '\r') q++; if (q == s.size() || s[q] == '\n') break; }
            if (s.find('\n', e) == string::npos) { e = string::npos; break; }
        }
        if (e == string::npos) continue;
        size_t z = s.find('\n', e); z = z == string::npos ? s.size() : z + 1;
        const Hook* use = nullptr;
        for (auto& h : g.h) if (h.pin.kind == 2 || (h.pin.kind == 1 ? elf.sha(h.a, h.pin.n) == h.pin.sha : sha1(&s[a], z - a) == h.pin.sha)) { use = &h; break; }
        if (!use) continue;
        ins.push_back(a + 18);                        // behind `void func_XXXXXXXX`
        char n[12]; snprintf(n, sizeof n, "%08X", g.a); string N = n, hook = "gt5_hook_" + use->name, pre = "gt5_pre_" + use->name;
        if (use->wrap) tail += "\nextern \"C\" int " + pre + "(ppu_context* ctx);";
        tail += "\nextern \"C\" void " + hook + "(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6);"
                "\nvoid func_" + N + "(ppu_context* ctx) {"
                "\n    const uint64_t r3 = ctx->gpr[3], r4 = ctx->gpr[4], r5 = ctx->gpr[5], r6 = ctx->gpr[6];";
        if (use->wrap) tail += "\n    if (" + pre + "(ctx)) return;";
        tail += "\n    func_" + N + "_lifted(ctx);\n    DRAIN_TRAMPOLINE(ctx);\n    " + hook + "(ctx, r3, r4, r5, r6);\n}"
                "\nextern \"C\" int gt5_ppu_hook_note(const char* name, unsigned addr, int how);"
                "\nstatic const int gt5_ppu_hook_k_" + N + " = gt5_ppu_hook_note(\"" + use->name + "\", 0x" + N + "u, " + (use->pin.kind ? "1" : "0") + ");\n";
    }
    if (ins.empty()) return;
    std::sort(ins.begin(), ins.end()); string o; o.reserve(s.size() + tail.size() + 8 * ins.size() + 200); size_t last = 0;
    for (size_t p : ins) o.append(s, last, p - last), o += "_lifted", last = p;
    o.append(s, last); o += "\n/* ppu_native_patch.py: native forms of the functions GT5/src/native/ppu_natives.txt lists */\n"; o += tail; s = std::move(o);
}

// The text without XER's overflow summary (no_so); a line that does more with XER than the carry: the Python script's case
static void no_so(string& s) {
    static const std::pair<sv, sv> SO0[] = {{" | ((ctx->xer >> 31) & 1u)", ""}, {" _c |= (uint32_t)((ctx->xer >> 31) & 1u);", ""}, {" | ((ctx->xer >> 31) << 28)", ""},
        {"ctx->xer = (ctx->xer & ~(1u << 29)) | ", "ctx->xer = "}, {"*xer = (*xer & ~(1u << 29)) | ", "*xer = "}};
    // One walk along the text: all five hold "xer" and none can come from what another leaves.
    string o; o.reserve(s.size()); size_t last = 0;
    for (size_t p = 0; (p = s.find("xer", p)) != string::npos;) {
        bool hit = false;
        for (auto& [a, b] : SO0) {
            size_t k = a.find("xer"); if (p < k + last || s.compare(p - k, a.size(), a)) continue;
            o.append(s, last, p - k - last); o += b; last = p - k + a.size(); p = last; hit = true; break;
        }
        if (!hit) p += 3;
    }
    if (last) { o.append(s, last); s = std::move(o); }
    for (auto& [a, b] : SO0) if (a[0] == ' ' && has(s, a)) unknown("the overflow summary");
    for (size_t p = 0; (p = s.find("ctx->xer", p)) != string::npos; p += 8) {
        sv t = sv(s).substr(p, 40), pre = sv(s).substr(p > 16 ? p - 16 : 0, p > 16 ? 16 : p);
        if (starts(t, "ctx->xer = (") || (ends(pre, "(") && starts(t, "ctx->xer >> 29) & 1"))) continue;
        if ((ends(pre, "ppc_sraw(&") || ends(pre, "ppc_srad(&")) && starts(t, "ctx->xer, ") && (pre.size() < 11 || !word(pre[pre.size() - 11]))) continue;
        unknown("XER is more than the carry in this game");
    }
}

struct File { fs::path path; string s; Store st; struct F { size_t a, z; int fn; string head; }; std::vector<F> fs_; std::vector<Fn> fn; std::vector<Sum> sum; std::vector<u32> hooked, orig; bool vscr = false; };
static bool jumps_in(sv s) { return has(s, "setjmp") || has(s, "longjmp"); }
static void read_file(File& f, const std::vector<Group>& groups, const Elf& elf, const std::set<u32>& jumps) {
    f.s = must(f.path); lf(f.s); if (!groups.empty()) hook_text(f.s, groups, elf);
    no_so(f.s); const string& s = f.s;
    f.vscr = has(s, "ctx->vscr = ");
    for (size_t p = 0; (p = s.find("gt5_orig_func_", p)) != string::npos; p += 14) { Rd r{s, p + 14}; sv x; if (wordstart(s, p) && r.hex8(&x)) f.orig.push_back(hexval(x)); }
    // FUNC
    for (size_t p = 0;;) {
        if (p) { p = s.find("\nvoid func_", p - 1); if (p == string::npos) break; p++; }
        Rd r{s, p}; sv x; p++;
        if (!r.lit("void func_") || !r.hex8(&x)) continue;
        bool in = r.lit("_lifted"); if (!r.lit("(ppu_context* ctx) {\n    PPU_MM_SNAP\n")) continue;
        size_t b = r.p, e; if (b < s.size() && s[b] == '}') e = b; else { e = s.find("\n}", b); if (e == string::npos) continue; e++; }
        u32 a = hexval(x); File::F u{(size_t)(p - 1), e + 1, (int)f.fn.size(), string(x) + (in ? "_lifted" : "")};
        f.fn.emplace_back(); Fn& fn = f.fn.back(); fn.a = a | (in ? 1u : 0u); sv body = sv(s).substr(b, e - b);
        parse(fn, body, jumps.count(a) || jumps_in(body)); if (!fn.opaque) crpass(fn, f.st);
        if (in) f.hooked.push_back(a);
        f.sum.push_back(summary(fn)); f.fs_.push_back(std::move(u)); p = e + 1;
    }
}
// Every line of `t` through PLAIN, onto o; whether one calls setjmp or its kin.
static bool lines(string& o, sv t, string& buf) {
    bool jump = false;
    for (size_t p = 0; p < t.size();) {
        size_t e = t.find('\n', p); bool nl = e != sv::npos; if (!nl) e = t.size(); sv l = t.substr(p, e - p); p = e + 1;
        int f = scan(l); if (f & ~F_JUMP) { buf = l; plain(buf, f); o += buf; } else o += l;
        if (nl) o += '\n';
        jump |= (f & F_JUMP) != 0;
    }
    return jump;
}
static int write_file(File& f, const Game& G, const std::vector<int>& index, const fs::path& out, const std::set<u32>& jumps, const std::unordered_map<u32, string>& busy) {
    string o, buf, ln; o.reserve(f.s.size() + f.s.size() / 8); sv s = f.s; size_t last = 0; bool jump = false;
    // the trampoline's loop is not needed after a tail call
    size_t dr = s.find("#define DRAIN_TRAMPOLINE(ctx) do {"), de = 0;
    if (dr != sv::npos) { de = s.find("} while(0)", dr); if (de == sv::npos || (!f.fs_.empty() && de > f.fs_[0].a)) unknown("the trampoline's macro"); de += 10; }
    auto gaptext = [&](size_t a, size_t z) {
        if (dr != sv::npos && dr >= a && de <= z) { jump |= lines(o, s.substr(a, dr - a), buf); o += "#define DRAIN_TRAMPOLINE(ctx) ((void)0)\n"; jump |= lines(o, s.substr(de, z - de), buf); }
        else jump |= lines(o, s.substr(a, z - a), buf);
    };
    for (auto& u : f.fs_) {
        const Fn& fn = f.fn[u.fn]; if (fn.opaque) continue;      // stays in the text between
        gaptext(last, u.a); last = u.z;
        o += "void func_"; o += u.head; o += "(ppu_context* __restrict __attribute__((noescape)) ctx) {\n    PPU_MM_SNAP\n";
        emit(fn, G.f[index[u.fn]], G, index[u.fn], [&](sv l) {
            int k = scan(l); jump |= (k & F_JUMP) != 0; if (l.empty() || l.back() != ':') o += "        ";
            if (k & ~(F_JUMP | F_VOID)) { ln = l; plain(ln, k & ~F_VOID); o += ln; } else o += l;
            o += '\n';
        });
        o += '}';
    }
    gaptext(last, s.size());
    const sv prom = "(ppu_context* __restrict __attribute__((noescape)) ctx)", bare = "(ppu_context* ctx)";
    for (u32 a : jumps) { char b[24]; snprintf(b, sizeof b, "void func_%08X", a); replace_all(o, string(b) + string(prom), string(b) + string(bare)); }   // the game's own setjmp and longjmp
    auto jumpcall = [](sv t) {
        for (sv x : {"setjmp(", "gt5_jmp_", "gt5_orig_func_"}) for (size_t p = 0; (p = t.find(x, p)) != sv::npos; p++) {
            if (!wordstart(t, p)) continue;
            if (x != "gt5_jmp_") return true;
            size_t q = p + 8; while (q < t.size() && word(t[q])) q++; if (q > p + 8 && q < t.size() && t[q] == '(') return true;
        }
        return false; };
    if (jump && jumpcall(o)) {                        // DEFS, and the declarations
        string t; size_t from = 0;
        for (size_t p = 0; p < o.size();) {
            Rd r{o, p}; sv x; size_t e = o.find('\n', p); size_t nx = e == string::npos ? o.size() : e + 1;
            if (r.lit("void ") && (r.opt("gt5_orig_"), r.lit("func_")) && r.hex8(&x)) {
                r.run(word, nullptr); size_t at = r.p;
                if (r.lit(prom)) {
                    size_t q = r.p; while (q < o.size() && space(o[q])) q++;
                    if (q + 1 < o.size() && o[q] == '{' && o[q + 1] == '\n') {
                        size_t z = q + 1 < o.size() && !o.compare(q + 1, 2, "\n}") ? q + 1 : o.find("\n}", q + 1);
                        if (z != string::npos) {
                            z += 2;
                            if (jumpcall(sv(o).substr(p, z - p))) { t.append(o, from, at - from); t += bare; from = at + prom.size(); }
                            p = z; size_t k = o.find('\n', p); if (k == string::npos) break; p = k + 1; continue;
                        }
                    }
                }
            }
            p = nx;
        }
        t.append(o, from); o = std::move(t); t.clear(); from = 0; const sv np = "(ppu_context* __attribute__((noescape)) ctx);";
        for (size_t p = 0; p < o.size();) {
            size_t e = o.find('\n', p); if (e == string::npos) e = o.size(); sv l = sv(o).substr(p, e - p);
            if (starts(l, "extern ")) for (size_t q = l.rfind("gt5_orig_func_"); q != sv::npos; q = q ? l.rfind("gt5_orig_func_", q - 1) : sv::npos) {
                Rd r{l, q + 14}; sv x; if (q < 7 || !wordstart(l, q) || !r.hex8(&x) || l.compare(r.p, np.size(), np)) continue;
                t.append(o, from, p + r.p - from); t += bare; t += ';'; from = p + r.p + np.size(); break;
            }
            p = e + 1;
        }
        t.append(o, from); o = std::move(t);
    }
    if (!busy.empty()) {                              // BODY
        string t; t.reserve(o.size() + 65536); size_t from = 0;
        for (size_t p = 0;;) {
            if (p) { p = o.find("\nvoid func_", p - 1); if (p == string::npos) break; p++; }
            Rd r{o, p}; sv x; size_t at = p++;
            if (!r.lit("void func_") || !r.hex8(&x)) continue;
            r.opt("_lifted"); if (!r.lit("(ppu_context*")) continue;
            size_t q = o.find_first_of(";{", r.p); if (q == string::npos || o[q] != '{' || (q + 1 < o.size() && o[q + 1] != '\n')) continue;
            auto it = busy.find(hexval(x)); if (it == busy.end()) continue;
            t.append(o, from, at - from); t += "PPU_HOT("; t += it->second; t += ") "; from = at;
        }
        t.append(o, from); o = std::move(t);
    }
    for (sv x : {"g_trampoline_fn = ", "&& ppu_stwcx", "&& ppu_stdcx", "reserve_addr = (uint32_t)"}) if (has(o, x)) unknown(f.path.filename().string() + ": a form this program does not know: " + string(x));
    return put(out / f.path.filename(), o);
}

// The functions a race keeps busy: class Busy.
static std::unordered_map<u32, string> busy_find(const fs::path& hot, const string& elf, const std::vector<u32>& at, size_t& listed) {
    std::map<std::pair<int, string>, string> want; std::unordered_set<int> words; std::unordered_map<u32, string> r; string s; listed = 0;
    if (!load(hot, s)) return r;
    for (size_t i = 0; i < s.size();) {
        size_t e = s.find('\n', i); if (e == string::npos) e = s.size(); sv l = strip(sv(s).substr(i, e - i)); i = e + 1;
        if (l.empty() || l[0] == '#') continue;
        size_t a = l.find(' '), b = a == sv::npos ? a : l.find(' ', a + 1); if (b == sv::npos || l.find(' ', b + 1) != sv::npos) unknown("ppu_hot.txt has a line of another form");
        for (char c : l.substr(0, a)) if (!digit(c)) unknown("ppu_hot.txt has a line of another form");
        int n = decval(l.substr(0, a)); want[{n, string(l.substr(a + 1, b - a - 1))}] = l.substr(b + 1); words.insert(n);
    }
    auto seg = segments(elf, true); if (seg.empty()) return r;
    listed = want.size();
    std::map<std::pair<int, string>, std::vector<u32>> found; string w;
    for (size_t i = 0; i + 1 < at.size(); i++) {
        u32 a = at[i], b = at[i + 1]; int n = (int)((b - a) / 4); if (!words.count(n)) continue;
        w.clear(); for (auto& g : seg) if (g.va <= a && b <= g.va + g.d.size()) { w = g.d.substr(a - g.va, 4 * n); break; }
        for (size_t k = 0; k + 4 <= w.size(); k += 4) {
            u32 x = (u32)be(&w[k], 4), op = x >> 26, m = ~0u; bool toc = (x & 0x1F0000) == 0x20000;
            if (op == 18) m = 0xFC000003; else if (op == 16) m = 0xFFFF0003; else if (toc && (op == 14 || op == 15 || (op >= 32 && op < 56))) m = 0xFFFF0000; else if (toc && (op == 58 || op == 62)) m = 0xFFFF0003;
            x &= m; w[k] = (char)(x >> 24); w[k + 1] = (char)(x >> 16); w[k + 2] = (char)(x >> 8); w[k + 3] = (char)x;
        }
        std::pair<int, string> key{n, blake2b6(w.data(), w.size())}; if (want.count(key)) found[key].push_back(a);
    }
    for (auto& [k, v] : found) if (v.size() <= 8) for (u32 a : v) r[a] = want[k];     // more copies than that say nothing about which one is busy
    return r;
}
static std::set<u32> jump_routines(const fs::path& gdir) {
    std::set<u32> r{0x00D00D74, 0x00D00E98}; string s; if (!load(gdir / ".." / "analysis" / "version.json", s)) return r;
    auto get = [&](sv k) -> u32 { size_t p = s.find("\"" + string(k) + "\""); if (p == string::npos) return 0; Rd q{s, p + k.size() + 2}; auto sp = [&] { while (q.p < s.size() && space(s[q.p])) q.p++; };
        sp(); if (!q.lit(":")) return 0; sp(); sv x; if (!q.lit("\"")) return 0;
        q.opt("0x"); if (!q.run(hexa, &x) || !q.lit("\"") || x.size() > 8) unknown("version.json has an address of another form"); return hexval(x); };
    u32 a = get("setjmp"), b = get("longjmp"); if (a && b) r = {a, b};
    return r;
}
static int header(const fs::path& gdir, const fs::path& out, const std::set<u32>& jumps, bool vscr) {
    string s = must(gdir / "ppu_recomp.h"); lf(s); size_t i = s.find("typedef struct ppu_mm {"), j = s.find("static inline uint8_t  vm_read8_inl (uint64_t a)");
    if (i == string::npos || j == string::npos || j < i) unknown("ppu_recomp.h has no ppu_mm accessors: lift the game again");
    string o = s.substr(0, i); if (!vscr) o += "#define VMX_NJ 0u   /* this game never sets the vector unit's mode: no code for the other one */\n";
    o += "#include \"ppu_fast.h\"   /* in place of the lifter's ppu_mm accessors (scripts/ppu_opt.py) */\n";
    size_t from = j; const sv a = "(ppu_context* ctx);";
    for (size_t p = s.compare(j, 10, "void func_") ? s.find("\nvoid func_", j) : j - 1; p != string::npos; p = s.find("\nvoid func_", p + 1)) {
        Rd r{s, p + 11}; sv x; if (!r.hex8(&x)) continue;
        size_t at = r.p; if (!r.lit(a) || jumps.count(hexval(x))) continue;
        o.append(s, from, at - from); o += "(ppu_context* __attribute__((noescape)) ctx);"; from = r.p;
    }
    if (has(sv(o).substr(0, i), "\nvoid func_")) unknown("ppu_recomp.h declares functions in another place");
    o.append(s, from); int n = put(out / "ppu_recomp.h", o);
    string t = must(gdir / "ppu_recomp_table.cpp"); lf(t);
    t += "\n/* ppu_opt.py: says at start-up that this is the rewritten code (ppu_fast_abi.h) */\n"
         "namespace { struct PpuFastText { PpuFastText() { ppu_fast_text(PPU_POLL_EA); } } s_ppu_fast_text; }\n";
    return n + put(out / "ppu_recomp_table.cpp", t);
}

template <class F> static void parallel(int n, int jobs, F f) {
    std::atomic<int> next{0}; std::vector<std::thread> t; std::vector<string> err(jobs); std::atomic<bool> stop{false};
    for (int w = 0; w < jobs; w++) t.emplace_back([&, w] {
        try { for (int i; !stop && (i = next++) < n;) f(i); }
        catch (const Unknown& e) { err[w] = e.why; stop = true; } catch (const std::exception& e) { err[w] = e.what(); stop = true; } });
    for (auto& x : t) x.join();
    for (auto& e : err) if (!e.empty()) unknown(e);
}
static int rewrite(const fs::path& gdir, const fs::path& out, const fs::path& natives, const fs::path& hot, int jobs) {
    auto now = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    double t0 = now(); std::vector<File> F; std::error_code ec; fs::create_directories(out, ec);
    for (auto& e : fs::directory_iterator(gdir, ec)) {
        string n = e.path().filename().string(); Rd r{n}; if (r.lit("ppu_recomp_") && r.dec(nullptr) && r.lit(".cpp") && r.end()) { F.emplace_back(); F.back().path = e.path(); }
    }
    if (F.empty()) unknown("no lifted files in the folder");
    std::sort(F.begin(), F.end(), [](const File& a, const File& b) { std::error_code e; auto x = fs::file_size(a.path, e), y = fs::file_size(b.path, e); return x != y ? x > y : a.path < b.path; });
    int n = (int)F.size(); if (jobs < 1) jobs = std::max(1u, std::thread::hardware_concurrency()); jobs = std::min({jobs, n, 16});
    auto jumps = jump_routines(gdir); Elf elf(gdir / ".." / "input" / "EBOOT.elf"); std::vector<Group> groups;
    if (!natives.empty()) groups = by_address(placed(read_list(natives), elf));
    parallel(n, jobs, [&](int i) { read_file(F[i], groups, elf, jumps); });
    Game G; std::vector<std::vector<int>> index(n); std::set<u32> alljumps = jumps; bool vscr = false; size_t hooked = 0, opaque = 0;
    auto add = [&](u32 a, Sum&& s) { if (!G.at.emplace(a, (int)G.f.size()).second) unknown("a function there twice"); G.addr.push_back(a); G.f.push_back(std::move(s)); return (int)G.f.size() - 1; };
    for (int i = 0; i < n; i++) {
        vscr |= F[i].vscr; alljumps.insert(F[i].orig.begin(), F[i].orig.end());
        for (size_t k = 0; k < F[i].fn.size(); k++) opaque += F[i].sum[k].opaque, index[i].push_back(add(F[i].fn[k].a, std::move(F[i].sum[k])));
    }
    for (int i = 0; i < n; i++) for (u32 a : F[i].hooked) {       // the wrapper with the old name
        int k = G.find(a); hooked++; Sum w; w.hook = true; w.b.push_back(SumB{RET, 0, {}, {}, Eff{}, 0, 0, 0}); w.preds.resize(1);
        if (k >= 0) opaque -= G.f[k].opaque, G.f[k] = std::move(w); else add(a, std::move(w));
    }
    double t1 = now(); analyse(G); double t2 = now();
    std::set<u32> starts; for (u32 a : G.addr) starts.insert(a & ~1u);
    size_t listed; auto busy = busy_find(hot, elf.d, std::vector<u32>(starts.begin(), starts.end()), listed);
    std::atomic<int> changed{0};
    parallel(n, jobs, [&](int i) { changed += write_file(F[i], G, index[i], out, jumps, busy); F[i] = File{}; });
    int ch = changed + header(gdir, out, alljumps, vscr);
    printf("[ppu-opt] %zu functions (%zu as lifted, %zu hooked) in %d files, %d changed: %.1f s (read %.1f, whole game %.1f, write %.1f; %d threads)\n",
           G.f.size() - hooked, opaque, hooked, n, ch, now() - t0, t1 - t0, t2 - t1, now() - t2, jobs);
    printf("[ppu-opt] %zu functions a race keeps busy placed side by side (%zu on the list)\n", busy.size(), listed);
    return 0;
}

static int test_lines(const fs::path& p) {            // scripts/tests/test_ppu_opt.py compares these with the Python script's
    string s = must(p); auto hx = [](u128 v) { printf("%llx:%llx ", (unsigned long long)(v >> 64), (unsigned long long)v); };
    for (size_t i = 0; i < s.size();) {
        size_t e = s.find('\n', i); if (e == string::npos) e = s.size(); sv l = strip(sv(s).substr(i, e - i)); i = e + 1;
        try {
            Eff x = eff(l); hx(x.u.a); hx(x.u.b); hx(x.d); hx(x.w); string t = string(l) + "\n"; Fn f; parse(f, t, false); printf("%d ", f.blocks.empty() ? -1 : (int)f.blocks[0].k);
            Cmp c; Sc q; string r; if (cmp(l, c)) printf("C%d%c ", c.sh, c.ty[0]); if (sc(l, q)) printf("S ");
            ren(r, l); printf("%s\t", r.c_str()); string y(l); plain(y, scan(l)); printf("%s\n", y.c_str());
        } catch (const Unknown&) { printf("\x01\n"); }
    }
    return 0;
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
#else
int main(int argc, char** argv)
#endif
{
#ifdef _WIN32
    SetErrorMode(1 | 2);      // no window should it ever crash: the Python script goes on
#endif
    std::vector<fs::path> pos; fs::path natives, hot; int jobs = 0; bool lines = false;
    for (int i = 1; i < argc; i++) {
        fs::path a = argv[i];
        if (a == "--natives" && i + 1 < argc) natives = argv[++i];
        else if (a == "--hot" && i + 1 < argc) hot = argv[++i];
        else if (a == "--jobs" && i + 1 < argc) jobs = atoi(fs::path(argv[++i]).string().c_str());
        else if (a == "--lines") lines = true;
        else pos.push_back(a);
    }
    try {
        if (lines && pos.size() == 1) return test_lines(pos[0]);
        if (pos.size() != 2) { fprintf(stderr, "ppu_opt <generated folder> <output folder> [--natives ppu_natives.txt] [--hot ppu_hot.txt] [--jobs N]\n"); return 2; }
        return rewrite(pos[0], pos[1], natives, hot, jobs);
    } catch (const Unknown& e) { printf("[ppu-opt] %s\n", e.why.c_str()); return 3; }
    catch (const std::exception& e) { printf("[ppu-opt] %s\n", e.what()); return 3; }
}
