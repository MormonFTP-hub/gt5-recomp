// A replay's file of the game, found and read outside the game, for the replay director (gt5_director.cpp).
//
// The game reads a replay piece by piece from USRDIR\replay\*.dat; only its head is in memory as a whole. Those files are XORed with a
// repeating stream made from a name and four numbers in the game's executable (scripts/course_tracks.py has the same).
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "gt5_director_plan.h"
#include "gt5_replay_read.h"

namespace director {

enum { kHead = 0x280 };

struct SaveKey { std::string name; uint32_t w[4] = {}; };

inline std::vector<uint8_t> key_stream(const SaveKey& key)
{
    uint32_t h = 0;
    for (const char ch : key.name) {
        h ^= (uint32_t)(uint8_t)ch << 24;
        for (int i = 0; i < 8; i++) h = h & 0x80000000u ? h << 1 ^ 0x04C11DB7u : h << 1;
    }
    h = ~h;
    static const int n[4] = {17, 19, 23, 29};
    std::vector<uint8_t> t[4], all((size_t)17 * 19 * 23 * 29);
    for (int k = 0; k < 4; k++) {
        for (int i = 0; i < 32; i++) h = h & 0x80000000u ? h << 1 ^ key.w[k] : h << 1;
        h = ~h;
        uint32_t x = h & ((1u << n[k]) - 1);
        for (int i = 0; i < n[k]; i++) { t[k].push_back((uint8_t)x); x = (x & 0xFF) << (n[k] - 8) | x >> 8; }
    }
    for (size_t p = 0; p < all.size(); p++) all[p] = t[0][p % 17] ^ t[1][p % 19] ^ t[2][p % 23] ^ t[3][p % 29];
    return all;
}

// How many of the head's bytes are others than in memory; the file's length in *size. Far off: not readable.
inline int head_differs(const std::filesystem::path& p, const std::vector<uint8_t>& stream, const uint8_t head[kHead])
{
    uint8_t b[kHead];
    FILE* f = nullptr;
#ifdef _WIN32
    f = _wfopen(p.c_str(), L"rb");
#else
    f = fopen(p.c_str(), "rb");
#endif
    if (!f) return 1 << 20;
    const size_t got = fread(b, 1, sizeof b, f);
    fclose(f);
    if (got != sizeof b) return 1 << 20;
    int d = 0;
    for (int i = 0; i < kHead; i++) d += (b[i] ^ stream[(size_t)i % stream.size()]) != head[i];
    return d;
}

inline bool read_all(const std::filesystem::path& p, const std::vector<uint8_t>& stream, std::vector<uint8_t>* out)
{
    std::error_code ec;
    const uintmax_t n = std::filesystem::file_size(p, ec);
    if (ec || n < kHead || n > (uintmax_t)512 << 20) return false;
    FILE* f = nullptr;
#ifdef _WIN32
    f = _wfopen(p.c_str(), L"rb");
#else
    f = fopen(p.c_str(), "rb");
#endif
    if (!f) return false;
    out->resize((size_t)n);
    out->resize(fread(out->data(), 1, out->size(), f));
    fclose(f);
    for (size_t i = 0, k = 0; i < out->size(); i++) { (*out)[i] ^= stream[k]; if (++k == stream.size()) k = 0; }
    return out->size() > kHead;
}

// The replay whose head this is, in any game folder below `game` (hdd0\game).
inline bool find_file(const std::filesystem::path& game, const std::vector<uint8_t>& stream, const uint8_t head[kHead], std::filesystem::path* out, int* differs)
{
    namespace fs = std::filesystem;
    std::error_code ec;
    *differs = 1 << 20;
    for (fs::directory_iterator g(game, ec), end; !ec && g != end; g.increment(ec)) {
        std::error_code e2;
        for (fs::directory_iterator r(g->path() / "USRDIR" / "replay", e2); !e2 && r != end; r.increment(e2)) {
            std::error_code e3;
            if (!r->is_regular_file(e3)) continue;
            const int d = head_differs(r->path(), stream, head);
            if (d < *differs) { *differs = d; *out = r->path(); }
        }
    }
    return *differs <= 16;                         // its length or its time can be put right in memory after it was written
}

// All cars of a recording. false: it can't be read, or holds nothing.
inline bool read_cars(const std::vector<uint8_t>& d, int me, Cars* c, const char** why)
{
    static_assert(gt5_replay::MAX_CARS <= 32, "a mark for every car");
    gt5_replay::Reader r;
    *why = "";
    if (!r.open(d.data(), d.size())) { *why = r.why(); return false; }
    int lap[gt5_replay::MAX_CARS] = {};
    bool first = true;
    while (r.next()) {
        const int n = r.cars();
        if (first) {
            c->begin(n, me >= 0 && me < n ? me : 0);
            for (int i = 0; i < n; i++) lap[i] = r.entry(i).lap;
            first = false;
        }
        for (int i = 0; i < n && i < c->n; i++) {
            const gt5_replay::Car& a = r.car(i);
            c->add(r.frame(), i, a.there, a.pose.place, a.pose.turn);
            if (r.entry(i).lap != lap[i]) { lap[i] = r.entry(i).lap; c->laps.push_back({i, r.frame(), lap[i]}); }
        }
    }
    *why = r.why();
    return !first && c->count > 40;
}

}  // namespace director
