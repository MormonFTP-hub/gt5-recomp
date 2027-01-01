// test_owncar_program.cpp - makers of the players' own in the lists of the game's program (src/gt5_owncar.h, find_program and put_makers).
// The game's own code, run from its executable, makes the lists' beginnings and is asked for labels and numbers, before and after.
// Build: clang++ -std=c++20 -I../src -I<runtime>/runtime/ppu -I<runtime>/include test_owncar_program.cpp ../src/gt5_find.cpp
// Run: test_owncar_program EBOOT.elf [folder with the car tables of that game: GENERIC_CAR.dbt ...]. Exit 0 = all right.
#include <string>
#include <vector>
#include "ppc_run.h"
#include "../src/gt5_find.h"
#include "../src/gt5_owncar.h"

extern "C" { uint8_t* vm_base; }
static bool ppc_enter(uint32_t, ppu_context*) { return false; }
static bool ppc_syscall(ppu_context*) { return false; }

// what a start runs for the lists; number -> label and label -> number, of the makers and of the tuners
struct Place { int rel; uint32_t make, label[2], number[2], toc; };
static const Place kPlaces[] = {
    {GT5_REL_EU100, 0x532550, {0x532638, 0x532604}, {0x5326D8, 0x5326A0}, 0x01866624},
    {GT5_REL_AS100, 0x532554, {0x53263C, 0x532608}, {0x5326DC, 0x5326A4}, 0x0186661C},
    {GT5_REL_AS201, 0x5C50F0, {0x5C51D8, 0x5C51A4}, {0x5C5278, 0x5C5240}, 0x019FE194},
    {GT5_REL_211, 0x4902E0, {0x4903D0, 0x49039C}, {0x490470, 0x490438}, 0x017727C8},
    {GT5_REL_217, 0x490D4C, {0x490E3C, 0x490E08}, {0x490EDC, 0x490EA4}, 0x017727E0},
};
static const Place* P;
static int s_bad;
static void ok(bool good, const std::string& what) { printf("  %s %s\n", good ? "ok   " : "WRONG", what.c_str()); s_bad += !good; }
static uint64_t call(uint32_t code, uint64_t a, uint64_t b = 0)
{
    ppu_context c = ppu_context();
    c.gpr[1] = 0x03F00000u; c.gpr[2] = P->toc; c.lr = 0x10200; c.gpr[3] = a; c.gpr[4] = b;
    ppc_call(code, &c);
    return c.gpr[3];
}
static std::string label_of(int k, uint32_t n) { const uint32_t at = (uint32_t)call(P->label[k], n); return at ? std::string((const char*)vm_base + at) : ""; }
static uint32_t number_of(int k, const std::string& s) { memcpy(vm_base + 0x03000000, s.c_str(), s.size() + 1); return (uint32_t)call(P->number[k], 0x03000000); }
static bool file(const std::string& p, std::vector<uint8_t>* d)
{
    FILE* f = fopen(p.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END); d->resize((size_t)ftell(f)); fseek(f, 0, SEEK_SET);
    const bool all = fread(d->data(), 1, d->size(), f) == d->size();
    fclose(f);
    return all;
}

int main(int argc, char** argv)
{
    std::vector<uint8_t> d, memory(0x04000000);
    if (argc < 2 || !file(argv[1], &d)) { printf("test_owncar_program EBOOT.elf [tables]\n"); return 1; }
    vm_base = memory.data();
    const auto be = [&](size_t at, int n) { uint64_t v = 0; for (int i = 0; i < n; i++) v = v << 8 | d[at + (size_t)i]; return v; };
    for (uint64_t i = 0, n = be(0x38, 2); i < n; i++) {
        const size_t p = (size_t)(be(0x20, 8) + i * be(0x36, 2));
        const uint64_t off = be(p + 8, 8), va = be(p + 16, 8), sz = be(p + 32, 8);
        if (be(p, 4) == 1 && va + sz <= 0x02000000) memcpy(vm_base + va, &d[off], sz);
    }
    const int rel = gt5_find_release();
    for (const Place& p : kPlaces) if (p.rel == rel) P = &p;
    if (!P) { printf("another release\n"); return 1; }
    printf("%s\n", gt5_find_release_name());

    owncar::Program p;
    ok(!owncar::find_program(vm_base, &p), "before the game has made them: not found");
    call(P->make, 1, 0xFFFF);
    ok(owncar::find_program(vm_base, &p), "found where the game's own start put them");
    char t[160];
    snprintf(t, sizeof t, "%08X: %08X %u, %08X %u", p.at, p.list[0], p.count[0], p.list[1], p.count[1]);
    ok(p.makers().size() > 90 && p.tuners().size() > 110, std::string(t) + "; " + std::to_string(p.makers().size()) + " and " + std::to_string(p.tuners().size()) + " labels");
    std::string was[2][256];
    size_t same = 0;
    for (int k = 0; k < 2; k++) for (uint32_t n = 0; n < 256; n++) { was[k][n] = label_of(k, n); const auto i = p.label[k].find(n); same += was[k][n] == (i == p.label[k].end() || i->second == "nothing" ? was[k][n] == "nothing" ? "nothing" : "" : i->second); }
    ok(same == 512 && !ppc_stop, "every number has the label the game finds for it");
    bool free_ = true;
    for (int k = 0; k < 2; k++) for (uint32_t n = owncar::kMakerFirst; n < owncar::kMakerPast; n++) free_ = free_ && was[k][n].empty();
    ok(free_, "the numbers for makers of the players' own have none");

    const std::vector<owncar::Maker> own = {{"own_wobbleton_motor_works", "Wobbleton Motor Works", owncar::kMakerFirst}, {"own_x", "X", owncar::kMakerPast - 1}};
    p.room = 0x02800000;
    p.bytes = owncar::program_room(p, own.size());
    const uint32_t none = number_of(1, "own_x");
    ok(owncar::put_makers(vm_base, p, own), "two makers more");
    same = 0;
    for (int k = 0; k < 2; k++) for (uint32_t n = 0; n < 256; n++) { std::string want = was[k][n]; for (const auto& m : own) if (m.number == n) want = m.code; same += label_of(k, n) == want; }
    ok(same == 512, "the game finds their labels, and for every other number what it found before");
    bool back = true;
    for (int k = 0; k < 2; k++) for (const auto& m : own) back = back && number_of(k, m.code) == m.number;
    ok(back && none == ~0u && number_of(0, "fiat") == number_of(1, "fiat") && label_of(1, number_of(1, "fiat")) == "fiat" && number_of(1, "own_y") == ~0u && !ppc_stop, "and the numbers for their labels");

    if (argc > 2) {
        std::vector<uint8_t> a, b;
        owncar::Rows gc;
        owncar::Labels tu, mk;
        const std::string dir = std::string(argv[2]) + "/";
        ok(file(dir + "GENERIC_CAR.dbt", &a) && gc.read(a) && file(dir + "TUNER.idi", &b) && tu.read(b) && file(dir + "MAKER.idi", &b) && mk.read(b), "the car tables");
        std::set<std::string> other;
        for (const auto& c : gc.r) { const std::string* const l = tu.of(c.second[40]); const std::string g = was[1][c.second[40]]; if (g.empty() || !l || *l != g) other.insert(std::to_string(c.second[40]) + ": " + g + "/" + (l ? *l : "-")); }
        std::string all;
        for (const std::string& o : other) all += o + " ";
        printf("  makers of cars that the program and the table name differently: %s\n", all.empty() ? "none" : all.c_str());
    }
    printf(s_bad ? "%d WRONG\n" : "all right\n", s_bad);
    return s_bad != 0;
}
