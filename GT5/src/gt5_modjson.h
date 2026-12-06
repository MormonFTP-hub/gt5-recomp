// What the mods in GT5/mods share at run time: a small JSON reader for mod.json (written by our scripts or by hand),
// reading a file whole, hex bytes, and whether a mod is on (GT5_MOD_<NAME>: 1 on, 0 off, else its "default").
// Used by gt5_moddata.cpp ("data") and gt5_carstats.cpp ("cars").
#pragma once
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

namespace gt5mod {

// An object's key and value. A std::pair<std::string, JVal> inside JVal (still incomplete there) doesn't
// compile with GCC 16's libstdc++ (GitHub #97, Caiosama120i's fix): a plain struct with the same member names.
struct JKV;

struct JVal {
    enum Kind { Null, Bool, Num, Str, Arr, Obj } kind = Null;
    bool b = false;
    double n = 0;
    std::string s;
    std::vector<JVal> arr;
    std::vector<JKV> obj;

    const JVal* get(const char* key) const;
};

struct JKV {
    std::string first;
    JVal second;
    JKV(std::string k, JVal v) : first(std::move(k)), second(std::move(v)) {}
};

inline const JVal* JVal::get(const char* key) const
{
    for (const auto& kv : obj)
        if (kv.first == key) return &kv.second;
    return nullptr;
}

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

inline bool read_file(const std::filesystem::path& path, std::string* out)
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

// mod.json read whole (a UTF-8 BOM, as PowerShell and some editors write, is skipped); false when it can't be read.
inline bool read_json(const std::filesystem::path& path, JVal* doc)
{
    std::string text;
    if (!read_file(path, &text)) return false;
    const size_t skip = text.size() >= 3 && !memcmp(text.data(), "\xEF\xBB\xBF", 3) ? 3 : 0;
    Reader r{text.data() + skip, text.data() + text.size()};
    *doc = r.val(0);
    return r.ok && doc->kind == JVal::Obj;
}

inline bool parse_hex(const std::string& s, std::vector<uint8_t>* out)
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

// On when GT5_MOD_<NAME> (the name, '-' as '_', in capitals) is 1, off when 0, else as its "default" says.
inline bool mod_on(const std::string& name, const JVal& doc, std::string* env)
{
    *env = "GT5_MOD_";
    for (char c : name) *env += c == '-' ? '_' : (char)toupper((unsigned char)c);
    const char* e = getenv(env->c_str());
    if (e && *e) return atoi(e) != 0;
    const JVal* d = doc.get("default");
    return d && d->kind == JVal::Bool && d->b;
}

// The mod folders in GT5/mods (relative to the working folder, the GT5 folder), in name order.
inline std::vector<std::filesystem::path> mod_folders()
{
    std::vector<std::filesystem::path> folders;
    std::error_code ec;
    const std::filesystem::path dir("mods");
    if (!std::filesystem::is_directory(dir, ec)) return folders;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_directory(ec)) folders.push_back(it->path());
    std::sort(folders.begin(), folders.end());
    return folders;
}

}  // namespace gt5mod
