// Data mods: the "data" part of GT5/mods/<name>/mod.json, written into the game's memory once the EBOOT is loaded
// and before any game code runs, the way RPCS3 writes a game patch. scripts/rpcs3_mods.py makes these from RPCS3's
// patch list (constants, tables and text the game reads); a mod can also be written by hand:
//
//   "data": {"<EBOOT file SHA-1>": [{"addr": "0x01234560", "orig": "3F800000", "new": "40000000"}, ...]}
//
// A mod is on when GT5_MOD_<NAME> (its folder name, '-' as '_', in capitals) is 1, off when it is 0, and otherwise
// as its "default" says. A list is written only when every "orig" matches what the EBOOT loaded there, so a list
// made for another release or update never lands; the first list that matches is the one written. Adding, changing
// or removing a data mod takes effect at the next start, with no re-lift (scripts/lift_stamp.py leaves them out).
// Game-code changes ("patches") are lifted in by scripts/mods.py and switch with the same GT5_MOD_<NAME>.
//
// The log says what happened: "[mods] data: <name> on, 3 write(s)", "... off (GT5_MOD_...)", or "... nothing
// written: made for another copy of the game".
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <utility>
#include <vector>

#include "gt5_modjson.h"

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));

namespace {

using gt5mod::JVal;

// Where the EBOOT and its data are (main memory below the stacks and the heap the game asks for later).
const uint64_t kLo = 0x00010000, kHi = 0x10000000;

struct Write {
    uint64_t addr;
    std::vector<uint8_t> orig, now;
};

// One list of writes, or false when it can't be read.
bool read_list(const JVal& list, std::vector<Write>* out)
{
    if (list.kind != JVal::Arr) return false;
    for (const JVal& w : list.arr) {
        const JVal* a = w.get("addr");
        const JVal* o = w.get("orig");
        const JVal* n = w.get("new");
        if (!a || !o || !n || o->kind != JVal::Str || n->kind != JVal::Str) return false;
        Write x;
        if (a->kind == JVal::Str) {
            char* e = nullptr;
            x.addr = strtoull(a->s.c_str(), &e, 0);
            if (!e || *e) return false;
        } else if (a->kind == JVal::Num && a->n >= 0) {
            x.addr = (uint64_t)a->n;
        } else {
            return false;
        }
        if (!gt5mod::parse_hex(o->s, &x.orig) || !gt5mod::parse_hex(n->s, &x.now) || x.orig.size() != x.now.size())
            return false;
        if (x.addr < kLo || x.addr + x.now.size() > kHi) return false;
        out->push_back(std::move(x));
    }
    return true;
}

void apply_mod(const std::filesystem::path& json_path, const std::string& folder)
{
    JVal doc;
    if (!gt5mod::read_json(json_path, &doc)) {
        std::error_code ec;
        if (std::filesystem::is_regular_file(json_path, ec))
            fprintf(stderr, "[mods] data: %s: mod.json can't be read (nothing written)\n", folder.c_str());
        return;
    }
    const JVal* data = doc.get("data");
    if (!data || data->kind != JVal::Obj || data->obj.empty()) return;  // a code-only mod: mods.py's switch logs it
    const JVal* nm = doc.get("name");
    const std::string name = nm && nm->kind == JVal::Str && !nm->s.empty() ? nm->s : folder;
    std::string env;
    if (!gt5mod::mod_on(name, doc, &env)) {
        fprintf(stderr, "[mods] data: %s off (%s)\n", name.c_str(), env.c_str());
        return;
    }
    for (const auto& kv : data->obj) {
        std::vector<Write> list;
        if (!read_list(kv.second, &list)) {
            fprintf(stderr, "[mods] data: %s: a list of writes can't be read (nothing written from it)\n", name.c_str());
            continue;
        }
        bool match = !list.empty();
        for (const Write& w : list)
            if (memcmp(vm_base + w.addr, w.orig.data(), w.orig.size())) { match = false; break; }
        if (!match) continue;
        size_t bytes = 0;
        for (const Write& w : list) {
            memcpy(vm_base + w.addr, w.now.data(), w.now.size());
            bytes += w.now.size();
        }
        fprintf(stderr, "[mods] data: %s on, %zu write(s), %zu byte(s) (%s)\n", name.c_str(), list.size(), bytes,
                env.c_str());
        return;
    }
    fprintf(stderr, "[mods] data: %s nothing written: made for another copy of the game\n", name.c_str());
}

void moddata_loaded()
{
    if (!vm_base) return;
    std::error_code ec;
    for (const auto& f : gt5mod::mod_folders()) {
        const auto mj = f / "mod.json";
        if (std::filesystem::is_regular_file(mj, ec)) apply_mod(mj, f.filename().string());
    }
}

const int s_registered = (ps3_on_loaded(moddata_loaded), 0);

}  // namespace
