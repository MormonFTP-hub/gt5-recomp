// gt5_names.cpp -- see gt5_names.h. Nothing is kept in memory, so it costs nothing until a line is written.
#if defined(_WIN32) || (defined(__linux__) && !defined(__ANDROID__))
#ifdef _WIN32
#include <windows.h>
#else
#include <elf.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gt5_names.h"

namespace {

const int kMost = 160;
uint64_t s_best[kMost];   // the nearest function start at or before each address so far

// "?name@@YAXXZ" and "_ZN4spam4nameEv": the name part; anything else as it is.
void plain(const char* s, size_t len, char* out)
{
    if (len && s[0] == '?') {
        s++; len--;
        for (size_t i = 0; i < len; i++) if (s[i] == '@') { len = i; break; }
    } else if (len > 3 && s[0] == '_' && s[1] == 'Z') {
        size_t i = 2;
        const char* b = NULL;
        size_t bl = 0;
        while (i < len && (s[i] == 'N' || s[i] == 'L' || s[i] == 'K')) i++;
        while (i < len && s[i] >= '0' && s[i] <= '9') {   // the last of the nested names
            size_t k = 0;
            while (i < len && s[i] >= '0' && s[i] <= '9') k = k * 10 + (size_t)(s[i++] - '0');
            if (!k || k > len - i) break;
            b = s + i; bl = k; i += k;
            while (i < len && s[i] == 'L') i++;   // the next one is static
        }
        if (b) { s = b; len = bl; }
    }
    if (len > 63) {   // the end says more than the middle
        memcpy(out, s, 10);
        memcpy(out + 10, "..", 2);
        memcpy(out + 12, s + len - 51, 51);
        len = 63;
    } else memcpy(out, s, len);
    out[len] = 0;
}

// The native SPU functions (src/native/wgen_<program>.c) have the same names in every program: "w018CAD00:wg_04030".
void with_file(const char* file, char* out)
{
    if (strncmp(out, "wg_", 3) != 0 || strncmp(file, "wgen_", 5) != 0) return;
    char b[64];
    snprintf(b, sizeof b, "%.*s:%.40s", (int)strcspn(file + 5, ".") > 20 ? 20 : (int)strcspn(file + 5, "."), file + 5, out);
    memcpy(out, b, sizeof b);
}

#ifdef _WIN32
void offer(uint64_t a, const char* s, size_t len, const char* file, const uint64_t* at, int n, char (*out)[64])
{
    for (int i = 0; i < n; i++)
        if (a <= at[i] && at[i] - a < (4u << 20) && (!out[i][0] || a > s_best[i])) {
            s_best[i] = a;
            plain(s, len, out[i]);
            with_file(file, out[i]);
        }
}
#endif

}  // namespace

int gt5_names(const uint64_t* at, int n, char (*out)[64])
{
    if (n > kMost) n = kMost;
    for (int i = 0; i < n; i++) out[i][0] = 0;
    uint64_t first = ~0ull, last = 0;
    for (int i = 0; i < n; i++) { if (at[i] < first) first = at[i]; if (at[i] > last) last = at[i]; }
#ifdef _WIN32
    char p[MAX_PATH + 4];
    const DWORD k = GetModuleFileNameA(NULL, p, MAX_PATH);
    if (!k || k >= MAX_PATH) return 0;
    char* dot = strrchr(p, '.');
    if (!dot) return 0;
    strcpy(dot, ".map");
    FILE* f = fopen(p, "rb");
    if (!f) return 0;
    const uint8_t* m = (const uint8_t*)GetModuleHandleA(NULL);
    const uint32_t made = ((const IMAGE_NT_HEADERS*)(m + ((const IMAGE_DOS_HEADER*)m)->e_lfanew))->FileHeader.TimeDateStamp;
    uint64_t base = 0;
    bool stamp = false;
    char l[4096];
    while (fgets(l, sizeof l, f)) {
        const char* s = l;
        while (*s == ' ') s++;
        if (!base) {   // the head: " Timestamp is 6a3f0c11 (...)", " Preferred load address is 0000000140000000"
            if (strncmp(s, "Timestamp is ", 13) == 0) {
                if ((uint32_t)strtoul(s + 13, NULL, 16) != made) break;   // the map of another build
                stamp = true;
            } else if (strncmp(s, "Preferred load address is ", 26) == 0) {
                base = strtoull(s + 26, NULL, 16);
                if (!stamp) break;
            }
            continue;
        }
        // " 0001:00000010       name      0000000140001010 f   file.obj"
        if (strlen(s) < 40 || s[4] != ':' || s[13] != ' ') continue;
        const char* a = s + 13;
        while (*a == ' ') a++;
        const char* e = strchr(a, ' ');
        if (!e) continue;
        char* z;
        const uint64_t v = strtoull(e, &z, 16);
        if (z == e || v < base) continue;
        const uint64_t r = v - base;
        if (r > last || r + (4u << 20) <= first) continue;
        while (*z == ' ' || ((*z == 'f' || *z == 'i') && z[1] == ' ')) z++;   // flags some linkers write, then the object file
        offer(r, a, (size_t)(e - a), z, at, n, out);
    }
    fclose(f);
#else
    FILE* f = fopen("/proc/self/exe", "rb");
    if (!f) return 0;
    Elf64_Ehdr h;
    static Elf64_Shdr sec[128];
    if (fread(&h, sizeof h, 1, f) != 1 || h.e_shentsize != sizeof sec[0] || !h.e_shnum || h.e_shnum > 128 ||
        fseeko(f, (off_t)h.e_shoff, SEEK_SET) != 0 || fread(sec, sizeof sec[0], h.e_shnum, f) != h.e_shnum) { fclose(f); return 0; }
    uint64_t low = ~0ull;   // where the program is meant to lie; 0 when it can lie anywhere
    for (int i = 0; i < h.e_phnum; i++) {
        Elf64_Phdr g;
        if (fseeko(f, (off_t)(h.e_phoff + (uint64_t)i * h.e_phentsize), SEEK_SET) != 0 || fread(&g, sizeof g, 1, f) != 1) break;
        if (g.p_type == PT_LOAD && (g.p_vaddr & ~4095ull) < low) low = g.p_vaddr & ~4095ull;
    }
    if (low == ~0ull) low = 0;
    for (int i = 0; i < h.e_shnum; i++) {
        if (sec[i].sh_type != SHT_SYMTAB || sec[i].sh_link >= h.e_shnum) continue;
        const Elf64_Shdr& names = sec[sec[i].sh_link];
        static Elf64_Sym y[4096];
        static uint64_t name_at[kMost], file_at[kMost];
        uint64_t file = 0;   // the source file the local names that follow belong to
        for (int j = 0; j < n; j++) { s_best[j] = 0; name_at[j] = file_at[j] = 0; }
        if (fseeko(f, (off_t)sec[i].sh_offset, SEEK_SET) != 0) break;
        for (uint64_t left = sec[i].sh_size / sizeof y[0]; left;) {
            const size_t got = fread(y, sizeof y[0], left < 4096 ? (size_t)left : 4096, f);
            if (!got) break;
            left -= got;
            for (size_t q = 0; q < got; q++) {
                if (ELF64_ST_TYPE(y[q].st_info) == STT_FILE) { file = names.sh_offset + y[q].st_name; continue; }
                if (ELF64_ST_TYPE(y[q].st_info) != STT_FUNC || y[q].st_value <= low || y[q].st_value - low > last) continue;
                const uint64_t v = y[q].st_value - low;
                for (int j = 0; j < n; j++)
                    if (v <= at[j] && (!y[q].st_size || at[j] < v + y[q].st_size) && v >= s_best[j]) {
                        s_best[j] = v;
                        name_at[j] = names.sh_offset + y[q].st_name;
                        file_at[j] = file;
                    }
            }
        }
        for (int j = 0; j < n; j++) {
            char b[256];
            if (!name_at[j] || fseeko(f, (off_t)name_at[j], SEEK_SET) != 0) continue;
            const size_t got = fread(b, 1, sizeof b - 1, f);
            b[got] = 0;
            plain(b, strlen(b), out[j]);
            if (strncmp(out[j], "wg_", 3) != 0 || !file_at[j] || fseeko(f, (off_t)file_at[j], SEEK_SET) != 0) continue;
            b[fread(b, 1, sizeof b - 1, f)] = 0;
            with_file(b, out[j]);
        }
        break;
    }
    fclose(f);
#endif
    int found = 0;
    for (int i = 0; i < n; i++) found += out[i][0] != 0;
    return found;
}

#else
#include "gt5_names.h"
int gt5_names(const uint64_t*, int n, char (*out)[64]) { for (int i = 0; i < n; i++) out[i][0] = 0; return 0; }
#endif
