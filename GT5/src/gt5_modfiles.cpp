// Mod files: GT5/mods/<name>/files/<path> is handed to the game in place of the file of that path in the game's own
// volume, as the game reads it. Nothing in the game's files changes: with the mod off the game reads its own file.
//
//   GT5\mods\my-events\mod.json                    {"name": "my-events", "description": "...", "default": false}
//   GT5\mods\my-events\files\specdb\GT5_JP3009\GENERIC_CAR.dbt
//
// What it covers: the files the game loads WHOLE through its file layer's load function: the car database's tables,
// XML, scripts, event data, course metadata (crs/<name>.cinf and the like), fonts, the music library list. What it
// does not: files the game streams or opens piece by piece (models, textures, sounds, movies) never pass that
// function and keep coming from the volume.
//
// How (worked out from the game's code, Europe 1.00 and 2.11): at build time
// scripts/ppu_native_patch.py wraps two functions of the game (src/native/ppu_natives.txt, pinned to each release's
// lifted text; a release that is not pinned gets no wrap and reads its own files):
//   load(result r3, path r4, options r5, {buffer, size} r6, callbacks r7, flag r8)   "wrap:modfile_load"
//   stat(result r3, path r4)                                                         "hook:modfile_stat"
// The result is 0x3C bytes, big-endian: +0 status (0 = ok), +8 flags (bit 0 = packed on the volume), +0x10 the size
// (u64), +0x18 the stored size (u64), +0x20 the buffer, the rest 0. Before load runs, gt5_pre_modfile_load looks the
// path up: for a mod's file it fills the caller's buffer, or one from the game's own allocator when the caller gave
// none (the caller frees it as it frees the game's), writes the result and the game's load does not run. After stat
// has run, gt5_hook_modfile_stat puts the mod file's size in the result, so callers that size a buffer first agree.
// Left to the game (its own file is read): a load with options (a key) or callbacks of its own, and a mod file
// larger than the buffer the caller brought.
// Not taken as a mod file (one log line each): a packed file (it starts C5 EE F7 FF: put the unpacked file there),
// an empty one, one over 256 MB, and paths that are not the volume's (APP_DATA and the other devices, "..").
// Two mods with the same file: the mod whose folder sorts first wins.
//
// A mod is on as gt5_modjson.h says (GT5_MOD_<NAME>, else its "default"). With a mod's files in use a player's name
// ends in "-mod" in LAN play and online parties, as with car stats (gt5_carstats.cpp asks gt5_modfiles_count).
//
// GT5_MODS_LOG=1: every file served, once ("[modfiles] served <path> ...").
// GT5_MODS_DUMP=1: every file the game itself loads this way is written, as the game got it (unpacked), to
// GT5\mods_dump\<path>, once per start: play the part you want to change, then copy a file from there into a mod's
// files folder and edit it. Those are the game's own files: they stay on your PC.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "gt5_modjson.h"
#include "ppu_context.h"

extern "C" unsigned char* vm_base;
extern "C" PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
extern "C" PPU_THREAD_LOCAL ppu_context* g_active_ctx;
struct gt5_func_entry {
    uint64_t addr;
    void (*func)(ppu_context*);
    const char* name;
};
extern "C" int gt5_modevents_apply(const char* key, unsigned char* buf, uint64_t size);   // gt5_modevents.cpp
extern "C" int gt5_modevents_count(void);
extern "C" const gt5_func_entry function_table[];
extern "C" const uint64_t function_table_count;

namespace {

using gt5mod::JVal;

const uint64_t kMaxFile = 256ull << 20;
const uint32_t kLo = 0x00010000, kHi = 0xE0000000;   // guest addresses a pointer of the game's can have

struct Release { uint32_t toc, alloc, free_; const char* name; };
// The file layer's TOC (r2 on entry to load says which release this is), its allocator (size, 1) and free.
const Release kReleases[] = {
    {0x018765B0, 0x00BC2348, 0x00C09760, "1.00"},
    {0x017727C8, 0x00A78C08, 0x00ABFCF0, "2.11"},
};

struct File { std::filesystem::path host; uint64_t size; std::string mod; };

std::unordered_map<std::string, File> g_files;   // normalised path -> the mod's file (fixed once read)
std::once_flag g_once;
bool g_log, g_dump;
std::mutex g_said_mu;
std::unordered_set<std::string> g_said, g_dumped;

uint32_t rd32(uint32_t a) { const unsigned char* p = vm_base + a; return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
void wr32(uint32_t a, uint32_t v) { unsigned char* p = vm_base + a; p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v; }
void wr64(uint32_t a, uint64_t v) { wr32(a, (uint32_t)(v >> 32)); wr32(a + 4, (uint32_t)v); }

// A path as the table knows it: no leading '/', runs of '/' as one, '\' as '/', ASCII lower case. "" = not a path
// of the volume (another device's, or one that climbs out).
std::string normalise(const char* s, size_t max, bool lower = true)
{
    std::string out;
    size_t i = 0;
    while (i < max && (s[i] == '/' || s[i] == '\\')) i++;
    bool slash = false;
    for (; i < max && s[i]; i++) {
        char c = s[i];
        if (c == '\\') c = '/';
        if (c == '/') { slash = true; continue; }
        if (slash && !out.empty()) out += '/';
        slash = false;
        if (lower && c >= 'A' && c <= 'Z') c = (char)(c + 32);
        if ((unsigned char)c < 0x20 || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') return "";
        out += c;
        if (out.size() > 400) return "";
    }
    if (i >= max || out.empty()) return "";
    // every part: not "." or "..", not starting with '.'
    size_t b = 0;
    while (b <= out.size()) {
        size_t e = out.find('/', b);
        if (e == std::string::npos) e = out.size();
        if (e == b || out[b] == '.') return "";
        b = e + 1;
    }
    std::string first = out.substr(0, out.find('/'));
    for (char& c : first) if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
    static const char* other[] = {"app_data", "app_data_raw", "app_content", "app_cache", "app_cache_raw", "gttv_bd",
                                  "module", "app_home", "host_root"};
    for (const char* o : other) if (first == o) return "";
    if (first.compare(0, 4, "dev_") == 0) return "";
    return out;
}

FILE* open_rb(const std::filesystem::path& p)
{
#ifdef _WIN32
    return _wfopen(p.c_str(), L"rb");
#else
    return fopen(p.c_str(), "rb");
#endif
}

// A path below a files folder as plain text; false when a name has a character the game's paths never have.
bool plain(const std::filesystem::path& p, std::string* out)
{
    out->clear();
    for (wchar_t c : p.generic_wstring()) {
        if (c < 0x20 || c > 0x7E) return false;
        *out += (char)c;
    }
    return true;
}

// A guest path (a C string in the game's memory) as the table knows it.
std::string guest_path(uint64_t ea, bool lower = true)
{
    if (!vm_base || ea < kLo || ea >= kHi) return "";
    return normalise((const char*)vm_base + (uint32_t)ea, 512, lower);
}

void collect()
{
    const char* l = getenv("GT5_MODS_LOG");
    g_log = l && atoi(l) != 0;
    const char* d = getenv("GT5_MODS_DUMP");
    g_dump = d && atoi(d) != 0;
    const char* c = getenv("GT5_COLLECT");
    if (c && atoi(c) != 0) return;   // the collect pass reads the game's own files
    std::error_code ec;
    size_t mods = 0, refused = 0;
    for (const auto& f : gt5mod::mod_folders()) {   // in name order: the first mod with a path keeps it
        const auto root = f / "files";
        if (!std::filesystem::is_directory(root, ec)) continue;
        const auto mj = f / "mod.json";
        JVal doc;
        if (!std::filesystem::is_regular_file(mj, ec) || !gt5mod::read_json(mj, &doc)) {
            fprintf(stderr, "[modfiles] %s: a files folder without a mod.json that can be read (left out)\n",
                    f.filename().string().c_str());
            continue;
        }
        const JVal* nm = doc.get("name");
        const std::string folder = f.filename().string();
        const std::string name = nm && nm->kind == JVal::Str && !nm->s.empty() ? nm->s : folder;
        std::string env;
        if (!gt5mod::mod_on(name, doc, &env)) {
            fprintf(stderr, "[modfiles] %s off (%s)\n", name.c_str(), env.c_str());
            continue;
        }
        size_t n = 0;
        for (std::filesystem::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
            if (!it->is_regular_file(ec)) continue;
            std::string rel;
            const bool ascii = plain(std::filesystem::relative(it->path(), root, ec), &rel);
            const std::string key = ascii ? normalise(rel.c_str(), rel.size() + 1) : std::string();
            const uint64_t size = (uint64_t)it->file_size(ec);
            const char* why = nullptr;
            if (key.empty()) why = "not a path of the game's volume";
            else if (ec || size == 0) why = "empty, or it can't be read";
            else if (size > kMaxFile) why = "over 256 MB";
            else {
                unsigned char head[4] = {0, 0, 0, 0};
                FILE* fp = open_rb(it->path());
                if (!fp || fread(head, 1, 4, fp) < 1) why = "it can't be read";
                else if (head[0] == 0xC5 && head[1] == 0xEE && head[2] == 0xF7 && head[3] == 0xFF)
                    why = "packed: put the unpacked file there (GT5_MODS_DUMP=1 writes files unpacked)";
                if (fp) fclose(fp);
            }
            if (why) {
                fprintf(stderr, "[modfiles] %s: %s left out (%s)\n", name.c_str(), rel.c_str(), why);
                refused++;
                continue;
            }
            auto have = g_files.find(key);
            if (have != g_files.end()) {
                fprintf(stderr, "[modfiles] %s: %s left out (the mod %s has it too, and comes first)\n", name.c_str(),
                        rel.c_str(), have->second.mod.c_str());
                refused++;
                continue;
            }
            g_files[key] = File{it->path(), size, name};
            n++;
        }
        fprintf(stderr, "[modfiles] %s on: %zu file(s) (%s)\n", name.c_str(), n, env.c_str());
        if (n) mods++;
    }
    if (!g_files.empty() || refused)
        fprintf(stderr, "[modfiles] %zu file(s) from %zu mod(s) ready to replace the game's own (%zu left out)\n", g_files.size(),
                mods, refused);
    if (g_dump) fprintf(stderr, "[modfiles] GT5_MODS_DUMP=1: the files the game loads are written to mods_dump\n");
}

const File* find(uint64_t path_ea, std::string* key)
{
    std::call_once(g_once, collect);
    if (g_files.empty()) return nullptr;
    *key = guest_path(path_ea);
    if (key->empty()) return nullptr;
    auto it = g_files.find(*key);
    return it == g_files.end() ? nullptr : &it->second;
}

void (*lifted(uint32_t code))(ppu_context*)
{
    for (uint64_t j = 0; j < function_table_count; j++)
        if (function_table[j].addr == code) return function_table[j].func;
    return nullptr;
}

// A function of the game called from here, on the calling thread: a copy of its registers with a frame of its own
// below the caller's, the game's function, its pending tail calls. The caller's registers are not touched.
uint64_t call(const ppu_context* from, void (*fn)(ppu_context*), uint32_t code, uint32_t toc, uint64_t a0, uint64_t a1)
{
    ppu_context c = *from;
    c.gpr[1] = (from->gpr[1] - 0x400) & ~0xFull;
    wr64((uint32_t)c.gpr[1], from->gpr[1]);   // the back chain
    c.gpr[2] = toc;
    c.gpr[3] = a0; c.gpr[4] = a1;
    c.lr = 0;
    c.cia = code;
    ppu_context* saved = g_active_ctx;
    g_active_ctx = &c;
    fn(&c);
    while (g_trampoline_fn) {
        void (*tf)(void*) = g_trampoline_fn;
        g_trampoline_fn = nullptr;
        tf(&c);
    }
    g_active_ctx = saved;
    return c.gpr[3];
}

bool read_into(const File& f, uint32_t ea)
{
    FILE* fp = open_rb(f.host);
    if (!fp) return false;
    const size_t got = fread(vm_base + ea, 1, (size_t)f.size, fp);
    const bool more = got == f.size && fgetc(fp) != EOF;   // it grew since the start: the sizes the game was told are off
    fclose(fp);
    return got == f.size && !more;
}

void say_once(const std::string& key, const char* fmt, const char* a, unsigned long long n, const char* b)
{
    {
        std::lock_guard<std::mutex> lk(g_said_mu);
        if (!g_said.insert(key + "|" + fmt).second) return;
    }
    fprintf(stderr, fmt, a, n, b);
}

// GT5_MODS_DUMP=1: what the game got for this path, once per start.
void dump(const std::string& key, uint64_t path_ea, uint32_t buf, uint64_t size)
{
    {
        std::lock_guard<std::mutex> lk(g_said_mu);
        if (!g_dumped.insert(key).second) return;
    }
    const unsigned char* p = vm_base + buf;
    if (size >= 4 && p[0] == 0xC5 && p[1] == 0xEE && p[2] == 0xF7 && p[3] == 0xFF) {
        fprintf(stderr, "[modfiles] dump: %s is read packed by the game (not written)\n", key.c_str());
        return;
    }
    std::error_code ec;
    const std::string shown = guest_path(path_ea, false);   // as the game spells it (a mod's files match in any case)
    const std::filesystem::path out = std::filesystem::path("mods_dump") / std::filesystem::path(shown);
    std::filesystem::create_directories(out.parent_path(), ec);
    FILE* fp = fopen(out.string().c_str(), "wb");
    if (!fp) return;
    fwrite(p, 1, (size_t)size, fp);
    fclose(fp);
    fprintf(stderr, "[modfiles] dump: %s (%llu bytes)\n", shown.c_str(), (unsigned long long)size);
}

}  // namespace

// How many mod files replace the game's own (gt5_carstats.cpp: the "-mod" name in LAN play).
extern "C" int gt5_modfiles_count(void)
{
    std::call_once(g_once, collect);
    return (int)g_files.size();
}

// Before the game's load: 1 = the mod's file is in place and the result written (the game's load must not run).
extern "C" int gt5_pre_modfile_load(ppu_context* ctx)
{
    static std::once_flag seen;
    std::call_once(seen, [&] {
        std::call_once(g_once, collect);
        const char* which = "another release";
        for (const Release& r : kReleases) if ((uint32_t)ctx->gpr[2] == r.toc) which = r.name;
        if (!g_files.empty() || g_dump || gt5_modevents_count() > 0)
            fprintf(stderr, "[modfiles] the game's file loads pass here (%s)\n", which);
    });
    std::string key;
    const File* f = find(ctx->gpr[4], &key);
    if (!f) return 0;
    const uint32_t result = (uint32_t)ctx->gpr[3], opts = (uint32_t)ctx->gpr[5], desc = (uint32_t)ctx->gpr[6],
                   cb = (uint32_t)ctx->gpr[7];
    if (result < kLo || result >= kHi || desc < kLo || desc >= kHi) return 0;
    if (opts != 0 || cb < kLo || cb >= kHi || rd32(cb) != 0 || rd32(cb + 8) != 0) {
        say_once(key, "[modfiles] %s: the game reads this one in a way of its own (%llu): its own file is used%s\n",
                 key.c_str(), (unsigned long long)opts, "");
        return 0;
    }
    uint32_t buf = rd32(desc);
    const uint32_t cap = rd32(desc + 4);
    const Release* rel = nullptr;
    for (const Release& r : kReleases) if ((uint32_t)ctx->gpr[2] == r.toc) rel = &r;
    bool ours = false;
    if (buf != 0) {
        if (buf < kLo || buf >= kHi) return 0;
        if (f->size > cap) {
            say_once(key, "[modfiles] %s: %llu bytes is more than the room the game has for this file: its own file is used%s\n",
                     key.c_str(), (unsigned long long)f->size, "");
            return 0;
        }
    } else {
        if (cap != 0 || !rel) return 0;
        static void (*alloc_fn)(ppu_context*) = nullptr;
        static std::once_flag once;
        std::call_once(once, [&] { alloc_fn = lifted(rel->alloc); });
        if (!alloc_fn) return 0;
        buf = (uint32_t)call(ctx, alloc_fn, rel->alloc, rel->toc, f->size, 1);
        if (buf < kLo || buf >= kHi) return 0;
        ours = true;
    }
    if (!read_into(*f, buf)) {
        if (ours) {
            static void (*free_fn)(ppu_context*) = nullptr;
            static std::once_flag once;
            std::call_once(once, [&] { free_fn = lifted(rel->free_); });
            if (free_fn) call(ctx, free_fn, rel->free_, rel->toc, buf, 0);
            say_once(key, "[modfiles] %s: the mod's file could not be read (%llu bytes expected): the game's own is used%s\n",
                     key.c_str(), (unsigned long long)f->size, "");
            return 0;
        }
        // The caller's buffer may hold a part of it now, and the game's own load fills it again from the start.
        say_once(key, "[modfiles] %s: the mod's file could not be read (%llu bytes expected): the game's own is used%s\n",
                 key.c_str(), (unsigned long long)f->size, "");
        return 0;
    }
    memset(vm_base + result, 0, 0x3C);
    wr64(result + 0x10, f->size);
    wr64(result + 0x18, f->size);
    wr32(result + 0x20, buf);
    if (g_log)
        say_once(key, ours ? "[modfiles] served %s (%llu bytes, from the mod %s, into memory asked of the game)\n"
                           : "[modfiles] served %s (%llu bytes, from the mod %s, into the game's own buffer)\n",
                 key.c_str(), (unsigned long long)f->size, f->mod.c_str());
    return 1;   // r3 is still the result, as the game's load returns it
}

// After the game's load ran (a path no mod has): GT5_MODS_DUMP=1 keeps a copy of what the game got, and a mod's
// "events" part changes the numbers of an event file where it lies (gt5_modevents.cpp).
extern "C" void gt5_hook_modfile_load(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)
{
    (void)ctx;
    std::call_once(g_once, collect);
    static int events = -1;
    if (events < 0) events = gt5_modevents_count() > 0;
    if ((!g_dump && !events) || r5 != 0) return;
    const uint32_t result = (uint32_t)r3;
    if (result < kLo || result >= kHi) return;
    const uint32_t buf = rd32(result + 0x20);
    const uint64_t size = (uint64_t)rd32(result + 0x10) << 32 | rd32(result + 0x14);
    if (rd32(result) != 0 || buf < kLo || buf >= kHi || size == 0 || size > kMaxFile || buf + size > kHi) return;
    const std::string key = guest_path(r4);
    if (key.empty()) return;
    if (g_dump) dump(key, r4, buf, size);              // the game's own bytes, before a mod's numbers go in
    if (events) gt5_modevents_apply(key.c_str(), vm_base + buf, size);
}

// After the game's stat: a mod's file is there, with its own size and not packed.
extern "C" void gt5_hook_modfile_stat(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t, uint64_t)
{
    (void)ctx;
    std::string key;
    const File* f = find(r4, &key);
    const uint32_t result = (uint32_t)r3;
    if (!f || result < kLo || result >= kHi) return;
    wr32(result, 0);
    wr32(result + 4, 0);
    wr32(result + 8, 0);
    wr64(result + 0x10, f->size);
    wr64(result + 0x18, f->size);
}
