// gt5_png.cpp - PNG files (see gt5_png.h).
//
// The picture is cut into strips of whole rows. Each is packed on its own by one of a few threads: the rows are told as differences to
// their neighbours (PNG's filters), then packed (deflate: repeats, and codes by how often each byte comes), and ended on a whole byte, so
// the strips put behind each other are one stream as any program expects it. A photo of 16 bits a colour is mostly noise in its lower
// bytes: it is the codes that make it smaller, hardly the repeats, so the search for those gives up early where there are none.
#include "gt5_png.h"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <type_traits>
#include <vector>

namespace gt5png {
namespace {

// ---- deflate (RFC 1951) ---------------------------------------------------------------------------------------------------
struct Bits {
    std::vector<uint8_t>& out;
    uint64_t v = 0;
    unsigned n = 0;
    explicit Bits(std::vector<uint8_t>& o) : out(o) {}
    void put(uint32_t bits, unsigned count)               // at most 32
    {
        v |= (uint64_t)bits << n;
        n += count;
        while (n >= 8) { out.push_back((uint8_t)v); v >>= 8; n -= 8; }
    }
    void align() { if (n) { out.push_back((uint8_t)v); v = 0; n = 0; } }
};

const int LITERALS = 286, DISTANCES = 30;
const uint16_t kLenBase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
const uint8_t kLenMore[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
const uint16_t kDistBase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
const uint8_t kDistMore[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

int len_code(unsigned len) { int c = 28; while (kLenBase[c] > len) c--; return c; }
int dist_code(unsigned d) { int c = 29; while (kDistBase[c] > d) c--; return c; }

// How long each symbol's code is, for how often it comes: Huffman's tree, flattened where it is deeper than `most`.
void code_lengths(const uint32_t* freq, int n, int most, uint8_t* len)
{
    struct Node { uint64_t f; int a, b; };
    std::vector<Node> t;
    std::vector<int> order;
    memset(len, 0, (size_t)n);
    for (int i = 0; i < n; i++) if (freq[i]) order.push_back(i);
    if (order.empty()) { len[0] = len[1] = 1; return; }                        // (a table has to have a code: two of one bit each)
    if (order.size() == 1) { len[order[0]] = 1; len[order[0] ? 0 : 1] = 1; return; }
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return freq[a] < freq[b]; });
    for (const int i : order) t.push_back({ freq[i], -1, -1 });
    // the two rarest go together, again and again: from the sorted symbols and from the pairs made, which come out sorted too
    size_t leaf = 0, pair = t.size();
    const size_t leaves = t.size();
    const auto take = [&]() { return leaf < leaves && (pair >= t.size() || t[leaf].f <= t[pair].f) ? (int)leaf++ : (int)pair++; };
    for (size_t k = 1; k < leaves; k++) { const int a = take(), b = take(); t.push_back({ t[(size_t)a].f + t[(size_t)b].f, a, b }); }
    std::vector<int> depth(t.size(), 0);
    std::vector<unsigned> count(65, 0);
    for (size_t k = t.size(); k-- > leaves;) depth[(size_t)t[k].a] = depth[(size_t)t[k].b] = depth[k] + 1;
    for (size_t k = 0; k < leaves; k++) count[(size_t)std::min(depth[k], 64)]++;
    for (int d = 64; d > most; d--) { count[(size_t)most] += count[(size_t)d]; count[(size_t)d] = 0; }
    uint64_t room = 0;
    for (int d = 1; d <= most; d++) room += (uint64_t)count[(size_t)d] << (most - d);
    for (; room > (1ull << most); room--) {                                    // too many: one code moves a step down and makes place for two
        count[(size_t)most]--;
        for (int d = most - 1; d > 0; d--) if (count[(size_t)d]) { count[(size_t)d]--; count[(size_t)d + 1] += 2; break; }
    }
    size_t k = 0;
    for (int d = most; d > 0; d--) for (unsigned c = count[(size_t)d]; c; c--) len[order[k++]] = (uint8_t)d;
}

void codes(const uint8_t* len, int n, uint16_t* code)
{
    unsigned count[16] = {}, next[16] = {}, c = 0;
    for (int i = 0; i < n; i++) count[len[i]]++;
    count[0] = 0;
    for (int d = 1; d < 16; d++) { c = (c + count[d - 1]) << 1; next[d] = c; }
    for (int i = 0; i < n; i++) {
        unsigned v = len[i] ? next[len[i]]++ : 0u, r = 0;
        for (int b = 0; b < len[i]; b++) { r = r << 1 | (v & 1u); v >>= 1; }   // the stream has them the other way round
        code[i] = (uint16_t)r;
    }
}

struct Packer {
    enum { HASH = 1 << 15, WINDOW = 32768, BLOCK = 32768, CHAIN = 12 };
    std::vector<int32_t> head = std::vector<int32_t>(HASH), prev = std::vector<int32_t>(WINDOW);
    std::vector<uint32_t> sym;                                                 // a byte, or 1 << 31 | length << 16 | distance
    uint32_t lf[LITERALS], df[DISTANCES];

    static uint32_t four(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
    static uint32_t hash(uint32_t v) { return v * 2654435761u >> 17; }

    void raw(Bits& b, const uint8_t* p, size_t n)                              // as it is
    {
        while (n) {
            const size_t k = std::min<size_t>(n, 65535);
            b.put(0, 3); b.align();
            b.put((uint32_t)k | (uint32_t)(~k & 0xFFFFu) << 16, 32);
            b.out.insert(b.out.end(), p, p + k);
            p += k; n -= k;
        }
    }

    void block(Bits& b, const uint8_t* p, size_t n)                            // the symbols so far, which stand for the n bytes at p
    {
        uint8_t ll[LITERALS], dl[DISTANCES], all[LITERALS + DISTANCES], cl[19];
        uint16_t lc[LITERALS], dc[DISTANCES], cc[19];
        lf[256] = 1;
        code_lengths(lf, LITERALS, 15, ll); code_lengths(df, DISTANCES, 15, dl);
        int nl = LITERALS, nd = DISTANCES;
        while (nl > 257 && !ll[nl - 1]) nl--;
        while (nd > 1 && !dl[nd - 1]) nd--;
        memcpy(all, ll, (size_t)nl); memcpy(all + nl, dl, (size_t)nd);
        // the lengths themselves, packed: 16 the last one again 3-6 times, 17 and 18 runs of none
        struct Run { uint8_t sym, more, bits; };
        std::vector<Run> runs;
        uint32_t cf[19] = {};
        for (int i = 0, e = nl + nd; i < e;) {
            int k = 1;
            while (i + k < e && all[i + k] == all[i]) k++;
            const int v = all[i];
            i += k;
            if (v) { runs.push_back({ (uint8_t)v, 0, 0 }); k--; }
            while (k) {
                const int most = v ? 6 : 138, t = std::min(k, most);
                if (t < 3) { for (int j = 0; j < t; j++) runs.push_back({ (uint8_t)v, 0, 0 }); }
                else if (v) runs.push_back({ 16, (uint8_t)(t - 3), 2 });
                else if (t < 11) runs.push_back({ 17, (uint8_t)(t - 3), 3 });
                else runs.push_back({ 18, (uint8_t)(t - 11), 7 });
                k -= t;
            }
        }
        for (const Run& r : runs) cf[r.sym]++;
        code_lengths(cf, 19, 7, cl);
        static const uint8_t turn[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
        int nc = 19;
        while (nc > 4 && !cl[turn[nc - 1]]) nc--;
        uint64_t bits = 3 + 14 + 3 * (uint64_t)nc;
        for (const Run& r : runs) bits += cl[r.sym] + r.bits;
        for (int i = 0; i < LITERALS; i++) bits += (uint64_t)lf[i] * (ll[i] + (i > 256 ? kLenMore[i - 257] : 0));
        for (int i = 0; i < DISTANCES; i++) bits += (uint64_t)df[i] * (dl[i] + kDistMore[i]);
        if (bits / 8 >= n) raw(b, p, n);
        else {
            codes(ll, LITERALS, lc); codes(dl, DISTANCES, dc); codes(cl, 19, cc);
            b.put(2u << 1, 3); b.put((uint32_t)(nl - 257) | (uint32_t)(nd - 1) << 5 | (uint32_t)(nc - 4) << 10, 14);
            for (int i = 0; i < nc; i++) b.put(cl[turn[i]], 3);
            for (const Run& r : runs) { b.put(cc[r.sym], cl[r.sym]); if (r.bits) b.put(r.more, r.bits); }
            for (const uint32_t s : sym) {
                if (!(s >> 31)) { b.put(lc[s], ll[s]); continue; }
                const unsigned len = s >> 16 & 0x7FFFu, d = (s & 0xFFFFu) + 1u;
                const int c = len_code(len), e = dist_code(d);
                b.put(lc[257 + c], ll[257 + c]); b.put(len - kLenBase[c], kLenMore[c]);
                b.put(dc[e], dl[e]); b.put(d - kDistBase[e], kDistMore[e]);
            }
            b.put(lc[256], ll[256]);
        }
        fresh();
    }
    void fresh() { sym.clear(); memset(lf, 0, sizeof lf); memset(df, 0, sizeof df); }

    // n bytes, packed, ended on a whole byte; not the stream's end.
    void pack(const uint8_t* p, size_t n, std::vector<uint8_t>* out)
    {
        Bits b(*out);
        std::fill(head.begin(), head.end(), -1);
        fresh();
        size_t from = 0, misses = 0;
        const auto note = [&](size_t at) { const uint32_t h = hash(four(p + at)); prev[at & (WINDOW - 1)] = head[h]; head[h] = (int32_t)at; };
        for (size_t i = 0; i < n;) {
            unsigned best = 3, dist = 0;
            if (i + 4 <= n && (misses < 64 || !(i & 7))) {                     // (after many bytes without a repeat: only now and then)
                const uint32_t v = four(p + i);
                const unsigned most = (unsigned)std::min<size_t>(258, n - i);
                int32_t at = head[hash(v)];
                for (int k = 0; at >= 0 && i - (size_t)at <= WINDOW && k < CHAIN; k++) {
                    const uint8_t* const q = p + at;
                    if (four(q) == v && (best < 4 || q[best] == p[i + best])) {
                        unsigned l = 4;
                        while (l < most && q[l] == p[i + l]) l++;
                        if (l > best) { best = l; dist = (unsigned)(i - (size_t)at); if (l == most) break; }
                    }
                    const int32_t before = prev[(size_t)at & (WINDOW - 1)];
                    if (before >= at) break;
                    at = before;
                }
                note(i);
            }
            if (dist) {
                sym.push_back(1u << 31 | best << 16 | (dist - 1));
                lf[257 + len_code(best)]++; df[dist_code(dist)]++;
                const size_t end = i + best;
                for (i++; i < end; i++) if (i + 4 <= n && best < 64) note(i);
                misses = 0;
            } else { sym.push_back(p[i]); lf[p[i]]++; i++; misses++; }
            if (sym.size() >= BLOCK) { block(b, p + from, i - from); from = i; }
        }
        if (!sym.empty()) block(b, p + from, n - from);
        b.put(0, 3); b.align(); b.put(0xFFFF0000u, 32);                        // nothing, as it is: what follows begins on a byte
    }
};

// ---- the sums PNG and zlib want ---------------------------------------------------------------------------------------------
struct Crc {
    uint32_t t[8][256];
    Crc()
    {
        for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1u ? 0xEDB88320u ^ c >> 1 : c >> 1; t[0][i] = c; }
        for (int j = 1; j < 8; j++) for (int i = 0; i < 256; i++) t[j][i] = t[j - 1][i] >> 8 ^ t[0][t[j - 1][i] & 255u];
    }
    uint32_t go(uint32_t c, const uint8_t* p, size_t n) const
    {
        for (; n >= 8; n -= 8, p += 8) {
            const uint32_t a = c ^ (p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24);
            c = t[7][a & 255u] ^ t[6][a >> 8 & 255u] ^ t[5][a >> 16 & 255u] ^ t[4][a >> 24] ^ t[3][p[4]] ^ t[2][p[5]] ^ t[1][p[6]] ^ t[0][p[7]];
        }
        while (n--) c = t[0][(c ^ *p++) & 255u] ^ c >> 8;
        return c;
    }
};
const Crc& crc_table() { static const Crc c; return c; }

const uint32_t A = 65521;                                                      // adler-32's prime
uint32_t adler(const uint8_t* p, size_t n)
{
    uint32_t a = 1, b = 0;
    while (n) {
        size_t k = std::min<size_t>(n, 5552);
        n -= k;
        while (k--) { a += *p++; b += a; }
        a %= A; b %= A;
    }
    return b << 16 | a;
}
uint32_t adler_join(uint32_t one, uint32_t two, uint64_t n)                    // of both behind each other; n: how long the second is
{
    const uint64_t a1 = one & 0xFFFFu, b1 = one >> 16, a2 = two & 0xFFFFu, b2 = two >> 16, r = n % A;
    return (uint32_t)((b1 + b2 + r * (a1 + A - 1)) % A) << 16 | (uint32_t)((a1 + a2 + A - 1) % A);
}

// ---- rows as differences ------------------------------------------------------------------------------------------------------
uint8_t paeth(int a, int b, int c)
{
    const int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);
    return (uint8_t)(pa <= pb && pa <= pc ? a : pb <= pc ? b : c);
}
// One row of n bytes (bpp a pixel) below `up`, with the filter that leaves the smallest numbers: out[0] its name, then the row.
void filter(const uint8_t* row, const uint8_t* up, size_t n, size_t bpp, uint8_t* out, uint8_t* tmp)
{
    uint64_t best = ~0ull;
    for (int kind = 0; kind < 5; kind++) {
        for (size_t i = 0; i < bpp; i++) {
            const int b = up[i];
            tmp[i] = (uint8_t)(row[i] - (kind == 2 || kind == 4 ? b : kind == 3 ? b / 2 : 0));
        }
        const uint8_t* const a = row - bpp; const uint8_t* const c = up - bpp;
        switch (kind) {
        case 0: memcpy(tmp + bpp, row + bpp, n - bpp); break;
        case 1: for (size_t i = bpp; i < n; i++) tmp[i] = (uint8_t)(row[i] - a[i]); break;
        case 2: for (size_t i = bpp; i < n; i++) tmp[i] = (uint8_t)(row[i] - up[i]); break;
        case 3: for (size_t i = bpp; i < n; i++) tmp[i] = (uint8_t)(row[i] - (a[i] + up[i]) / 2); break;
        default: for (size_t i = bpp; i < n; i++) tmp[i] = (uint8_t)(row[i] - paeth(a[i], up[i], c[i])); break;
        }
        uint64_t sum = 0;
        for (size_t i = 0; i < n; i++) sum += (uint64_t)abs((int)(int8_t)tmp[i]);
        if (sum < best) { best = sum; out[0] = (uint8_t)kind; memcpy(out + 1, tmp, n); }
    }
}

// ---- the file ---------------------------------------------------------------------------------------------------------------------
void big(std::vector<uint8_t>* v, uint32_t x) { for (int s = 24; s >= 0; s -= 8) v->push_back((uint8_t)(x >> s)); }

struct Strip { std::vector<uint8_t> chunk; uint32_t sum = 1; uint64_t bytes = 0; bool there = false; };

template <class Row>
bool write(const std::filesystem::path& file, unsigned w, unsigned h, unsigned bits, const Row& fetch)
{
    if (!w || !h || w > 1u << 20 || h > 1u << 20) return false;
    const size_t bpp = bits / 8u * 3u, n = (size_t)w * bpp;
    const unsigned rows = (unsigned)std::max<size_t>(1, std::min<size_t>(h, (size_t)(1u << 20) / (n + 1)));   // about a megabyte
    const unsigned strips = (h + rows - 1) / rows;
#ifdef _WIN32
    FILE* f = _wfopen(file.c_str(), L"wb");
#else
    FILE* f = fopen(file.c_str(), "wb");
#endif
    if (!f) return false;
    crc_table();
    const unsigned cores = std::thread::hardware_concurrency();
    const unsigned hands = std::min(strips, std::max(1u, std::min(8u, cores / 2u)));   // the game goes on meanwhile
    std::vector<Strip> ring((size_t)hands * 3u);
    std::mutex m;
    std::condition_variable done, room;                                        // (never static: a program on Linux can't end with one waited for)
    std::atomic<bool> bad{false};
    unsigned next = 0, written = 0;                                            // under m

    const auto work = [&] {
        try {
            Packer pack;
            std::vector<uint8_t> px(n * (rows + 1)), flat((n + 1) * rows), tmp(n);
            for (;;) {
                unsigned k;
                {
                    std::unique_lock<std::mutex> lk(m);
                    room.wait(lk, [&] { return bad || next >= strips || next < written + ring.size(); });
                    if (bad || next >= strips) return;
                    k = next++;
                }
                const unsigned y0 = k * rows, count = std::min(rows, h - y0);
                if (!y0) memset(px.data(), 0, n);                              // above the first row there is nothing
                for (unsigned y = y0 ? y0 - 1 : 0; y < y0 + count; y++) {
                    uint8_t* const d = &px[n * (size_t)(y + 1 - y0)];
                    if constexpr (std::is_same_v<Row, Row16>) {
                        fetch(y, (uint16_t*)(void*)d);
                        for (size_t i = 0; i < n; i += 2) { uint16_t v; memcpy(&v, d + i, 2); d[i] = (uint8_t)(v >> 8); d[i + 1] = (uint8_t)v; }
                    } else fetch(y, d);
                }
                for (unsigned y = 0; y < count; y++) filter(&px[n * (size_t)(y + 1)], &px[n * (size_t)y], n, bpp, &flat[(n + 1) * (size_t)y], tmp.data());
                Strip s;
                s.bytes = (uint64_t)(n + 1) * count;
                s.sum = adler(flat.data(), (size_t)s.bytes);
                big(&s.chunk, 0);
                for (const char c : { 'I', 'D', 'A', 'T' }) s.chunk.push_back((uint8_t)c);
                if (!k) { s.chunk.push_back(0x78); s.chunk.push_back(0x5E); }   // zlib's two bytes: deflate, a window of 32 KB
                pack.pack(flat.data(), (size_t)s.bytes, &s.chunk);
                const uint32_t len = (uint32_t)(s.chunk.size() - 8);
                for (int i = 0; i < 4; i++) s.chunk[(size_t)i] = (uint8_t)(len >> (24 - 8 * i));
                big(&s.chunk, ~crc_table().go(~0u, &s.chunk[4], s.chunk.size() - 4));
                s.there = true;
                { std::lock_guard<std::mutex> lk(m); ring[k % ring.size()] = std::move(s); }
                done.notify_all();
            }
        } catch (...) {                                                        // no memory
            { std::lock_guard<std::mutex> lk(m); bad = true; }
            done.notify_all(); room.notify_all();
        }
    };

    const auto chunk = [&](const char* name, std::vector<uint8_t> data) {
        std::vector<uint8_t> c;
        big(&c, (uint32_t)data.size());
        c.insert(c.end(), name, name + 4);
        c.insert(c.end(), data.begin(), data.end());
        big(&c, ~crc_table().go(~0u, &c[4], c.size() - 4));
        return fwrite(c.data(), 1, c.size(), f) == c.size();
    };
    static const uint8_t head[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
    std::vector<uint8_t> ih;
    big(&ih, w); big(&ih, h);
    for (const uint8_t b : { (uint8_t)bits, (uint8_t)2, (uint8_t)0, (uint8_t)0, (uint8_t)0 }) ih.push_back(b);
    bool ok = fwrite(head, 1, 8, f) == 8 && chunk("IHDR", ih) && chunk("sRGB", { 0 });

    std::vector<std::thread> t;
    try { for (unsigned i = 0; ok && i < hands; i++) t.emplace_back(work); } catch (...) { if (t.empty()) ok = false; }
    uint32_t sum = 1;
    for (unsigned k = 0; ok && k < strips; k++) {
        Strip s;
        {
            std::unique_lock<std::mutex> lk(m);
            done.wait(lk, [&] { return bad || ring[k % ring.size()].there; });
            if (bad) { ok = false; break; }
            s = std::move(ring[k % ring.size()]);
            ring[k % ring.size()] = Strip();
            written = k + 1;
        }
        room.notify_all();
        ok = fwrite(s.chunk.data(), 1, s.chunk.size(), f) == s.chunk.size();
        sum = adler_join(sum, s.sum, s.bytes);
    }
    if (!ok) { { std::lock_guard<std::mutex> lk(m); bad = true; } room.notify_all(); }
    for (std::thread& x : t) x.join();
    if (ok) {
        std::vector<uint8_t> end = { 3, 0 };                                   // the last block: empty
        big(&end, sum);
        ok = chunk("IDAT", end) && chunk("IEND", {});
    }
    ok = fclose(f) == 0 && ok;
    if (!ok) { std::error_code ec; std::filesystem::remove(file, ec); }
    return ok;
}

// Nothing may be thrown past here: the callers are threads of their own.
template <class Row>
bool guarded(const std::filesystem::path& file, unsigned w, unsigned h, unsigned bits, const Row& row)
{
    try { return write(file, w, h, bits, row); } catch (...) { return false; }
}

}  // namespace

bool write8(const std::filesystem::path& file, unsigned w, unsigned h, const Row8& row) { return guarded(file, w, h, 8, row); }
bool write16(const std::filesystem::path& file, unsigned w, unsigned h, const Row16& row) { return guarded(file, w, h, 16, row); }

}  // namespace gt5png
