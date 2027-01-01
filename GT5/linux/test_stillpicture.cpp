// test_stillpicture.cpp - gt5_stillpicture.cpp on real executables given as arguments: the count of quick pictures is found
// where the disassembly has it, every refresh puts it back to 0, and GT5_PICTURE_SHIFT=1 leaves it alone.
// Build: clang++ -std=c++17 -I../src test_stillpicture.cpp ../src/gt5_stillpicture.cpp ../src/gt5_find.cpp;
// run: test_stillpicture [EBOOT.elf...]. Exit 0 = all found and all right.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#include "gt5_find.h"
#include "gt5_stillpicture.h"

extern "C" {
unsigned char* vm_base;
static void (*s_on)(void);
static double s_shift;
volatile unsigned g_gt5_settings_gen = 1;
void ps3_on_loaded(void (*fn)(void)) { s_on = fn; }
double gt5_setting_float(const char*, double) { return s_shift; }
}

static int s_bad;
static void check(const char* what, bool ok, uint32_t got)
{
    if (!ok) s_bad++;
    printf("  %s %s (%08X)\n", ok ? "ok   " : "WRONG", what, got);
}

static uint32_t be32(const unsigned char* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint64_t be64(const unsigned char* p) { return (uint64_t)be32(p) << 32 | be32(p + 4); }

static void elf(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) { check(path, false, 0); return; }
    std::vector<unsigned char> d;
    unsigned char buf[65536];
    for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) d.insert(d.end(), buf, buf + n);
    fclose(f);
    memset(vm_base, 0, 0x02400000);
    const uint64_t ph = be64(&d[0x20]);
    const int n = d[0x38] << 8 | d[0x39];
    memcpy(vm_base + 0x10000, d.data(), 0x40);
    for (int i = 0; i < n; i++) {
        const unsigned char* p = &d[ph + 56 * i];
        if (be32(p) == 1 && be64(p + 32)) memcpy(vm_base + be64(p + 16), &d[be64(p + 8)], (size_t)be64(p + 32));
    }
    const int rel = gt5_find_release();
    const uint32_t want = rel == GT5_REL_EU100 || rel == GT5_REL_AS100 ? 0x018F0054u : rel == GT5_REL_AS201 ? 0x01A8D1F0u : 0x017E2EC0u;
    printf("%s: %s\n", path, gt5_find_release_name());
    const uint32_t at = gt5_stillpicture_find();
    check("the count of quick pictures", at == want, at);
    if (!at) return;
    s_on();
    s_shift = 0; g_gt5_settings_gen = g_gt5_settings_gen + 1;
    vm_base[at + 3] = 59;
    gt5_stillpicture_pass();
    check("back to 0", be32(vm_base + at) == 0, be32(vm_base + at));
    s_shift = 1; g_gt5_settings_gen = g_gt5_settings_gen + 1;
    vm_base[at + 3] = 59;
    gt5_stillpicture_pass();
    check("left alone with GT5_PICTURE_SHIFT=1", be32(vm_base + at) == 59, be32(vm_base + at));
}

int main(int argc, char** argv)
{
    vm_base = (unsigned char*)calloc(1, 0x02400000);
    for (int i = 1; i < argc; i++) elf(argv[i]);
    printf("%d wrong\n", s_bad);
    return s_bad != 0;
}
