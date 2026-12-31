// The new pictures of a car on the player's disk: one file a car, in textures/made. Free of the game and of Windows.
//
//   0   "GT5SKIN1"
//   8   u32 method (kMethod: made another way = not there), u32 scale, u32 pictures, u32 0
//   24  u64 the car's name (from its old pictures), u64 length of the whole file, u64 check of everything behind the first 64 bytes, u64 check of
//       the first 48 bytes
//   64  a picture each, 32 bytes: u64 name of the old picture (rsx_texpack_hash), u32 old width, u32 old height, u32 versions, u32 0, u64 where
//   ..  BC7, largest version first
// Numbers as the PC has them. A file that is cut short, damaged or made another way counts as not there. It is written under another name and
// gets its own only when it is whole.
#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace skin {

constexpr uint32_t kMethod = 1;

struct NewPic { uint64_t name = 0; int w = 0, h = 0, levels = 0; uint64_t at = 0; };      // w, h: the old one's
struct NewCar { uint64_t name = 0; int scale = 0; std::vector<NewPic> pic; uint64_t length = 0; };

static inline uint64_t check_of(const uint8_t* p, size_t n)
{
    uint64_t a[4] = { 0x9E3779B97F4A7C15ull, 0xC2B2AE3D27D4EB4Full, 0x165667B19E3779F9ull, n };
    size_t i = 0;
    for (; i + 32 <= n; i += 32) for (int k = 0; k < 4; k++) { uint64_t w; memcpy(&w, p + i + 8 * k, 8); a[k] = (a[k] ^ w) * 0xD6E8FEB86659FD93ull; a[k] ^= a[k] >> 29; }
    for (; i < n; i++) { a[0] = (a[0] ^ p[i]) * 0xD6E8FEB86659FD93ull; a[0] ^= a[0] >> 29; }
    uint64_t h = a[0];
    for (int k = 1; k < 4; k++) { h = (h ^ a[k]) * 0xFF51AFD7ED558CCDull; h ^= h >> 33; }
    return h;
}

// the head of a file made of these pictures; `at` of each is filled in. sizes: the bytes of each
static inline std::vector<uint8_t> head_of(NewCar& c, const std::vector<size_t>& sizes)
{
    std::vector<uint8_t> v(64 + 32 * c.pic.size());
    uint64_t at = v.size();
    for (size_t i = 0; i < c.pic.size(); i++) {
        NewPic& q = c.pic[i];
        q.at = at;
        at += sizes[i];
        const uint32_t n[4] = { (uint32_t)q.w, (uint32_t)q.h, (uint32_t)q.levels, 0 };
        uint8_t* e = &v[64 + 32 * i];
        memcpy(e, &q.name, 8); memcpy(e + 8, n, 16); memcpy(e + 24, &q.at, 8);
    }
    c.length = at;
    const uint32_t n[4] = { kMethod, (uint32_t)c.scale, (uint32_t)c.pic.size(), 0 };
    memcpy(&v[0], "GT5SKIN1", 8); memcpy(&v[8], n, 16); memcpy(&v[24], &c.name, 8); memcpy(&v[32], &c.length, 8);
    return v;
}
static inline void seal(std::vector<uint8_t>& whole)             // head and pictures together
{
    const uint64_t a = check_of(&whole[64], whole.size() - 64);
    memcpy(&whole[40], &a, 8);
    const uint64_t b = check_of(&whole[0], 48);
    memcpy(&whole[48], &b, 8);
}

// Reads a file's head and proves the whole file. bytes_for(w, h, scale): what a picture of that size takes.
static inline bool prove(const std::vector<uint8_t>& f, NewCar& c, size_t (*bytes_for)(int, int, int), int (*levels_for)(int, int, int))
{
    c = NewCar();
    if (f.size() < 64 || memcmp(&f[0], "GT5SKIN1", 8)) return false;
    uint32_t n[4];
    uint64_t sum, head;
    memcpy(n, &f[8], 16); memcpy(&c.name, &f[24], 8); memcpy(&c.length, &f[32], 8); memcpy(&sum, &f[40], 8); memcpy(&head, &f[48], 8);
    if (head != check_of(&f[0], 48) || n[0] != kMethod || (n[1] != 2 && n[1] != 4) || !n[2] || n[2] > 4096 || c.length != f.size() || f.size() < 64 + 32ull * n[2]) return false;
    if (sum != check_of(&f[64], f.size() - 64)) return false;
    c.scale = (int)n[1];
    uint64_t at = 64 + 32ull * n[2];
    for (uint32_t i = 0; i < n[2]; i++) {
        const uint8_t* e = &f[64 + 32 * i];
        uint32_t m[4];
        NewPic q;
        memcpy(&q.name, e, 8); memcpy(m, e + 8, 16); memcpy(&q.at, e + 24, 8);
        q.w = (int)m[0]; q.h = (int)m[1]; q.levels = (int)m[2];
        if (m[0] < 8 || m[1] < 8 || m[0] > 1024 || m[1] > 1024 || q.at != at || q.levels != levels_for(q.w, q.h, c.scale)) return false;
        at += bytes_for(q.w, q.h, c.scale);
        c.pic.push_back(q);
    }
    return at == c.length;
}

// The folder. One thread uses it.
class Shelf {
public:
    std::filesystem::path dir;
    uint64_t limit = 2ull << 30, spare = 10ull << 30;            // how much it may hold; what stays free on the drive

    void open(const std::filesystem::path& d)                    // what a stop in the middle left behind goes
    {
        std::error_code e;
        dir = d;
        for (std::filesystem::directory_iterator i(dir, e), end; !e && i != end; i.increment(e))
            if (ours(i->path(), ".part")) { std::error_code x; std::filesystem::remove(i->path(), x); }
    }
    std::filesystem::path path_of(uint64_t name, int scale) const
    {
        char t[40];
        snprintf(t, sizeof t, "%016llx_%dx.skin", (unsigned long long)name, scale);
        return dir / t;
    }
    // The car's file if it is there and whole; `least` 4: only at four times the size. One that is not whole goes.
    bool find(uint64_t name, int least, NewCar& c, std::filesystem::path& where, size_t (*bytes_for)(int, int, int), int (*levels_for)(int, int, int))
    {
        for (int scale = 4; scale >= least; scale -= 2) {
            where = path_of(name, scale);
            std::vector<uint8_t> f;
            if (!read(where, f)) continue;
            if (prove(f, c, bytes_for, levels_for) && c.name == name && c.scale == scale) { used(where); return true; }
            std::error_code e;
            std::filesystem::remove(where, e);
            broken++;
        }
        return false;
    }
    bool room(uint64_t bytes) const
    {
        std::error_code e;
        std::filesystem::path d = std::filesystem::exists(dir, e) ? dir : std::filesystem::current_path(e);
        const std::filesystem::space_info s = std::filesystem::space(d, e);
        return !e && s.available >= spare + bytes && bytes <= limit;
    }
    // Makes place for it, writes it, gives it its name. false: nothing of it stays.
    bool keep(const std::vector<uint8_t>& f, uint64_t name, int scale, std::filesystem::path& where)
    {
        std::error_code e;
        if (!room(f.size())) return false;
        std::filesystem::create_directories(dir, e);
        make_place(f.size());
        where = path_of(name, scale);
        std::filesystem::path part = where;
        part += ".part";
        bool ok = false;
        if (FILE* h = fopen(part.string().c_str(), "wb")) { ok = fwrite(f.data(), 1, f.size(), h) == f.size(); ok &= fflush(h) == 0; ok &= fclose(h) == 0; }
        if (ok) { std::filesystem::rename(part, where, e); ok = !e; }
        if (!ok) { std::filesystem::remove(part, e); return false; }
        if (scale == 4) std::filesystem::remove(path_of(name, 2), e);      // the smaller one before it
        return true;
    }
    int broken = 0, dropped = 0;                                 // for the log

private:
    static bool ours(const std::filesystem::path& p, const char* tail)      // nothing else in there is ever touched
    {
        const std::filesystem::path name = p.filename();         // (as text it may not exist in this PC's own letters)
        std::string n;
        for (const auto c : name.native()) { if ((unsigned)c - 1u > 126u) return false; n += (char)c; }
        const std::string t = std::string("x.skin") + tail;
        if (n.size() != 18 + t.size() || n[16] != '_' || (n[17] != '2' && n[17] != '4') || n.compare(18, std::string::npos, t)) return false;
        for (int i = 0; i < 16; i++) if (!strchr("0123456789abcdef", n[i])) return false;
        return true;
    }
    static bool read(const std::filesystem::path& p, std::vector<uint8_t>& f)
    {
        FILE* h = fopen(p.string().c_str(), "rb");
        if (!h) return false;
        std::error_code e;
        const uintmax_t n = std::filesystem::file_size(p, e);
        f.resize(e || n > (512ull << 20) ? 0 : (size_t)n);
        const bool ok = !f.empty() && fread(f.data(), 1, f.size(), h) == f.size();
        fclose(h);
        if (!ok) f.assign(1, 0);                                 // there, but no good
        return true;
    }
    static void used(const std::filesystem::path& p) { std::error_code e; std::filesystem::last_write_time(p, std::filesystem::file_time_type::clock::now(), e); }
    void make_place(uint64_t more)                               // the ones not seen for the longest time go first
    {
        struct One { std::filesystem::path p; uint64_t n; std::filesystem::file_time_type t; };
        std::vector<One> all;
        uint64_t sum = more;
        std::error_code e;
        for (std::filesystem::directory_iterator i(dir, e), end; !e && i != end; i.increment(e)) {
            std::error_code x;
            if (!ours(i->path(), "")) continue;
            One o{ i->path(), i->file_size(x), i->last_write_time(x) };
            if (x) continue;
            sum += o.n;
            all.push_back(o);
        }
        std::sort(all.begin(), all.end(), [](const One& a, const One& b) { return a.t < b.t; });
        for (const One& o : all) {
            if (sum <= limit) break;
            if (std::filesystem::remove(o.p, e)) { sum -= o.n; dropped++; }
        }
    }
};

} // namespace skin
