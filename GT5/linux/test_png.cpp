// test_png.cpp - src/menu/gt5_png.cpp: pictures of many sizes and kinds written, unpacked by another program's code (stb_image) and
// compared bit for bit; the file's own sums worked out again the slow way; a file that can't be written leaves nothing behind.
//
//   test_png [large]       large: also the time and the size of a photo of 7680 x 4320 at 16 bits
#include "gt5_png.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#include "stb_image.h"

static int s_bad, s_good;
static void check(bool ok, const char* what, unsigned w, unsigned h) { if (ok) { s_good++; return; } printf("[FAIL] %s (%u x %u)\n", what, w, h); s_bad = 1; }
static uint32_t rnd() { static uint32_t x = 2463534242u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }

static std::vector<uint8_t> file(const char* f)
{
    std::vector<uint8_t> v; uint8_t b[65536]; size_t n;
    FILE* p = fopen(f, "rb");
    while (p && (n = fread(b, 1, sizeof b, p)) > 0) v.insert(v.end(), b, b + n);
    if (p) fclose(p);
    return v;
}
static uint32_t be(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

// The chunks' sums bit by bit, their order, and that the packed stream ends with the sum of what is in it.
static bool sound(const std::vector<uint8_t>& f)
{
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
    if (f.size() < 8 || memcmp(f.data(), sig, 8)) return false;
    std::string order; std::vector<uint8_t> z;
    for (size_t at = 8; at < f.size();) {
        if (at + 12 > f.size()) return false;
        const uint32_t n = be(&f[at]);
        if (at + 12 + n > f.size()) return false;
        uint32_t c = ~0u;
        for (size_t i = at + 4; i < at + 8 + n; i++) { c ^= f[i]; for (int k = 0; k < 8; k++) c = c & 1u ? 0xEDB88320u ^ c >> 1 : c >> 1; }
        if (~c != be(&f[at + 8 + n])) return false;
        const std::string name((const char*)&f[at + 4], 4);
        if (order.empty() || order.substr(order.size() - 4) != name) order += name;
        if (name == "IDAT") z.insert(z.end(), &f[at + 8], &f[at + 8] + n);
        at += 12 + n;
    }
    if (order != "IHDRsRGBIDATIEND" || z.size() < 6 || (z[0] * 256u + z[1]) % 31u) return false;
    int n = 0;
    char* d = stbi_zlib_decode_malloc((const char*)z.data(), (int)z.size(), &n);
    uint32_t a = 1, b = 0;
    for (int i = 0; d && i < n; i++) { a = (a + (uint8_t)d[i]) % 65521u; b = (b + a) % 65521u; }
    stbi_image_free(d);
    return d && (b << 16 | a) == be(&z[z.size() - 4]);
}

enum { NOISE, FLAT, SLOPE, PHOTO, TILES, LOW, KINDS };
static uint16_t value(int kind, unsigned x, unsigned y, int c, unsigned w)
{
    switch (kind) {
    case NOISE: return (uint16_t)rnd();
    case FLAT: return (uint16_t)(0x1234 * (c + 1));
    case SLOPE: return (uint16_t)(x * 97u + y * 31u + (unsigned)c * 999u);
    case PHOTO: return (uint16_t)(32768.0 + 20000.0 * std::sin(x * 0.01 + c) * std::cos(y * 0.013) + (rnd() & 255u));
    case TILES: return (uint16_t)(((x / 7u ^ y / 5u) & 3u) * 20011u);
    default: return (uint16_t)((rnd() % 97u == 0) * (x + w));
    }
}

int main(int argc, char** argv)
{
    const char* const name = "test_png.png";
    static const unsigned sizes[][2] = { { 1, 1 }, { 1, 700 }, { 3, 2 }, { 259, 7 }, { 640, 480 }, { 1280, 800 }, { 5000, 40 }, { 33, 3000 } };
    for (int kind = 0; kind < KINDS; kind++)
        for (const auto& z : sizes) {
            const unsigned w = z[0], h = z[1];
            std::vector<uint16_t> a((size_t)w * h * 3); std::vector<uint8_t> b(a.size());
            for (unsigned y = 0; y < h; y++) for (unsigned x = 0; x < w; x++) for (int c = 0; c < 3; c++) a[((size_t)y * w + x) * 3 + (size_t)c] = value(kind, x, y, c, w);
            for (size_t i = 0; i < a.size(); i++) b[i] = (uint8_t)(a[i] >> 8);
            int gw = 0, gh = 0, n = 0;
            bool ok = gt5png::write16(name, w, h, [&](unsigned y, uint16_t* d) { memcpy(d, &a[(size_t)y * w * 3], (size_t)w * 6); });
            check(ok && sound(file(name)), "16 bits: a sound file", w, h);
            uint16_t* g = stbi_load_16(name, &gw, &gh, &n, 0);
            check(g && gw == (int)w && gh == (int)h && n == 3 && !memcmp(g, a.data(), a.size() * 2), "16 bits: the same picture", w, h);
            stbi_image_free(g);
            ok = gt5png::write8(name, w, h, [&](unsigned y, uint8_t* d) { memcpy(d, &b[(size_t)y * w * 3], (size_t)w * 3); });
            check(ok && sound(file(name)), "8 bits: a sound file", w, h);
            uint8_t* e = stbi_load(name, &gw, &gh, &n, 0);
            check(e && gw == (int)w && gh == (int)h && n == 3 && !memcmp(e, b.data(), b.size()), "8 bits: the same picture", w, h);
            stbi_image_free(e);
        }
    remove(name);
    check(!gt5png::write8("no_such_folder/x.png", 4, 4, [](unsigned, uint8_t* d) { memset(d, 0, 12); }), "a folder that isn't there", 4, 4);
    check(!gt5png::write8(name, 600, 600, [](unsigned y, uint8_t* d) { memset(d, 0, 1800); if (y == 300) throw 1; }) && file(name).empty(), "one that can't be made whole: no file", 600, 600);
    if (argc > 1 && !strcmp(argv[1], "large")) {
        const unsigned w = 7680, h = 4320;
        std::vector<uint16_t> a((size_t)w * h * 3);
        for (unsigned y = 0; y < h; y++) for (unsigned x = 0; x < w; x++) for (int c = 0; c < 3; c++) a[((size_t)y * w + x) * 3 + (size_t)c] = value(PHOTO, x, y, c, w);
        const auto t0 = std::chrono::steady_clock::now();
        const bool ok = gt5png::write16(name, w, h, [&](unsigned y, uint16_t* d) { memcpy(d, &a[(size_t)y * w * 3], (size_t)w * 6); });
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        int gw = 0, gh = 0, n = 0;
        uint16_t* g = stbi_load_16(name, &gw, &gh, &n, 0);
        check(ok && g && !memcmp(g, a.data(), a.size() * 2), "a large one", w, h);
        stbi_image_free(g);
        printf("%u x %u, 16 bits: %.2f s, %.0f MB of %.0f\n", w, h, s, (double)std::filesystem::file_size(name) / 1e6, (double)a.size() * 2 / 1e6);
        remove(name);
    }
    printf("[%s] %d checks\n", s_bad ? "FAIL" : "PASS", s_good);
    return s_bad;
}
