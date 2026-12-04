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
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

extern "C" unsigned char* vm_base;
extern "C" void ps3_on_loaded(void (*fn)(void));

namespace {

// Where the EBOOT and its data are (main memory below the stacks and the heap the game asks for later).
const uint64_t kLo = 0x00010000, kHi = 0x10000000;

// ---- a small JSON reader (mod.json is written by our scripts or by hand) ---------------------------------------

struct JVal {
    enum Kind { Null, Bool, Num, Str, Arr, Obj } kind = Null;
    bool b = false;
    double n = 0;
    std::string s;
    std::vector<JVal> arr;
    std::vector<std::pair<std::string, JVal>> obj;

    const JVal* get(const char* key) const
    {
        for (const auto& kv : obj)
            if (kv.first == key) return &kv.second;
        return nullptr;
    }
};

struct Reader {
    const char* p;
    const char* end;
    bool ok = true;

    void ws()
    {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    }

    bool lit(const char* t)
    {
        const size_t n = strlen(t);
        if ((size_t)(end - p) >= n && !memcmp(p, t, n)) { p += n; return true; }
        return false;
    }

    static int hexval(char h)
    {
        if (h >= '0' && h <= '9') return h - '0';
        h = (char)tolower((unsigned char)h);
        return h >= 'a' && h <= 'f' ? h - 'a' + 10 : -1;
    }

    std::string str()
    {
        std::string out;
        p++;                                            // the opening quote
        while (p < end && *p != '"') {
            const char c = *p++;
            if (c != '\\' || p >= end) { out += c; continue; }
            const char e = *p++;
            switch (e) {
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'u': {
                unsigned cp = 0;
                for (int i = 0; i < 4 && p < end; i++) {
                    const int h = hexval(*p++);
                    cp = cp * 16 + (unsigned)(h < 0 ? 0 : h);
                }
                if (cp < 0x80) out += (char)cp;
                else if (cp < 0x800) { out += (char)(0xC0 | cp >> 6); out += (char)(0x80 | (cp & 0x3F)); }
                else {
                    out += (char)(0xE0 | cp >> 12);
                    out += (char)(0x80 | ((cp >> 6) & 0x3F));
                    out += (char)(0x80 | (cp & 0x3F));
                }
                break;
            }
            default: out += e; break;
            }
        }
        if (p < end) p++;
        else ok = false;
        return out;
    }

    JVal val(int depth)
    {
        JVal v;
        ws();
        if (p >= end || depth > 64) { ok = false; return v; }
        if (*p == '{') {
            v.kind = JVal::Obj;
            p++;
            ws();
            if (p < end && *p == '}') { p++; return v; }
            while (ok) {
                ws();
                if (p >= end || *p != '"') { ok = false; break; }
                std::string k = str();
                ws();
                if (p >= end || *p != ':') { ok = false; break; }
                p++;
                v.obj.emplace_back(std::move(k), val(depth + 1));
                ws();
                if (p < end && *p == ',') { p++; continue; }
                if (p < end && *p == '}') { p++; break; }
                ok = false;
            }
            return v;
        }
        if (*p == '[') {
            v.kind = JVal::Arr;
            p++;
            ws();
            if (p < end && *p == ']') { p++; return v; }
            while (ok) {
                v.arr.push_back(val(depth + 1));
                ws();
                if (p < end && *p == ',') { p++; continue; }
                if (p < end && *p == ']') { p++; break; }
                ok = false;
            }
            return v;
        }
        if (*p == '"') { v.kind = JVal::Str; v.s = str(); return v; }
        if (lit("true")) { v.kind = JVal::Bool; v.b = true; return v; }
        if (lit("false")) { v.kind = JVal::Bool; return v; }
        if (lit("null")) return v;
        char* e = nullptr;
        v.n = strtod(p, &e);                            // the text ends in a NUL (a std::string)
        if (!e || e == p) { ok = false; return v; }
        v.kind = JVal::Num;
        p = e;
        return v;
    }
};

bool read_file(const std::filesystem::path& path, std::string* out)
{
    FILE* f = nullptr;
#ifdef _WIN32
    f = _wfopen(path.c_str(), L"rb");
#else
    f = fopen(path.c_str(), "rb");
#endif
    if (!f) return false;
    char buf[16384];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) out->append(buf, n);
    fclose(f);
    return true;
}

bool parse_hex(const std::string& s, std::vector<uint8_t>* out)
{
    std::string h;
    for (char c : s)
        if (!isspace((unsigned char)c)) h += c;
    if (h.empty() || h.size() % 2) return false;
    for (size_t i = 0; i < h.size(); i += 2) {
        const int a = Reader::hexval(h[i]), b = Reader::hexval(h[i + 1]);
        if (a < 0 || b < 0) return false;
        out->push_back((uint8_t)(a << 4 | b));
    }
    return true;
}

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
        if (!parse_hex(o->s, &x.orig) || !parse_hex(n->s, &x.now) || x.orig.size() != x.now.size()) return false;
        if (x.addr < kLo || x.addr + x.now.size() > kHi) return false;
        out->push_back(std::move(x));
    }
    return true;
}

bool mod_on(const std::string& name, const JVal& doc, std::string* env)
{
    *env = "GT5_MOD_";
    for (char c : name) *env += c == '-' ? '_' : (char)toupper((unsigned char)c);
    const char* e = getenv(env->c_str());
    if (e && *e) return atoi(e) != 0;
    const JVal* d = doc.get("default");
    return d && d->kind == JVal::Bool && d->b;
}

void apply_mod(const std::filesystem::path& json_path, const std::string& folder)
{
    std::string text;
    if (!read_file(json_path, &text)) return;
    // A file saved as "UTF-8 with BOM" (PowerShell, some editors) starts with EF BB BF.
    const size_t skip = text.size() >= 3 && !memcmp(text.data(), "\xEF\xBB\xBF", 3) ? 3 : 0;
    Reader r{text.data() + skip, text.data() + text.size()};
    const JVal doc = r.val(0);
    if (!r.ok || doc.kind != JVal::Obj) {
        fprintf(stderr, "[mods] data: %s: mod.json can't be read (nothing written)\n", folder.c_str());
        return;
    }
    const JVal* data = doc.get("data");
    if (!data || data->kind != JVal::Obj || data->obj.empty()) return;  // a code-only mod: mods.py's switch logs it
    const JVal* nm = doc.get("name");
    const std::string name = nm && nm->kind == JVal::Str && !nm->s.empty() ? nm->s : folder;
    std::string env;
    if (!mod_on(name, doc, &env)) {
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
    const std::filesystem::path dir("mods");
    if (!std::filesystem::is_directory(dir, ec)) return;
    std::vector<std::filesystem::path> folders;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_directory(ec)) folders.push_back(it->path());
    std::sort(folders.begin(), folders.end());
    for (const auto& f : folders) {
        const auto mj = f / "mod.json";
        if (std::filesystem::is_regular_file(mj, ec)) apply_mod(mj, f.filename().string());
    }
}

const int s_registered = (ps3_on_loaded(moddata_loaded), 0);

}  // namespace
