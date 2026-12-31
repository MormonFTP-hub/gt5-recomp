// test_classes.cpp - gt5_classes.cpp without the game: which cars make a class, the places in them, the result at the finish.
// Build: clang++ -std=c++17 -I../src test_classes.cpp ../src/gt5_classes.cpp      (It works in a folder of its own, test_classes_tmp.)
// Exit 0 = all right.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define mkdir(p, m) _mkdir(p)
#define chdir _chdir
#define rmdir _rmdir
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "gt5_classes.h"

typedef void (*Changed)(const char*, const char*, const char*, void*);
static int s_set = 1, s_found = 1, s_replay, s_wants, s_bad;
static Changed s_changed;
extern "C" {
int gt5_setting_bool(const char*, int) { return s_set; }
void gt5_settings_on_change(const char*, Changed fn, void*) { s_changed = fn; }
void gt5_telemetry_refresh_wants(void) { s_wants++; }
int gt5_passcard_found(void) { return s_found; }
int gt5_passcard_name(uint32_t slot, char out[32]) { snprintf(out, 32, "car %u", slot); return 1; }
int rsx_replay_on(void) { return s_replay; }
}

static void ok(bool good, const char* what) { printf("  %s %s\n", good ? "ok   " : "WRONG", what); s_bad += !good; }

static void parts(const char* what, const float* pace, int n, const char* want)
{
    int cls[classes::MAX];
    char got[classes::MAX + 1] = {};
    const int k = classes::split(pace, n, cls);
    int most = 0;
    for (int i = 0; i < n; i++) { got[i] = cls[i] < 0 ? '-' : (char)('A' + cls[i]); if (cls[i] + 1 > most) most = cls[i] + 1; }
    if (strcmp(got, want) || (most && most != k)) printf("        %s: %s, wanted %s (%d)\n", what, got, want, k);
    ok(!strcmp(got, want) && (!most || most == k), what);
}

int main()
{
    { const float p[] = {0.40f, 0.20f, 0.41f, 0.21f, 0.39f, 0.19f}; parts("two kinds of car: two classes", p, 6, "ABABAB"); }
    { const float p[] = {0.60f, 0.61f, 0.40f, 0.41f, 0.20f, 0.21f}; parts("three kinds: three", p, 6, "AABBCC"); }
    { const float p[] = {0.90f, 0.91f, 0.60f, 0.61f, 0.40f, 0.41f, 0.20f, 0.21f}; parts("four kinds: three at the most, at the widest gaps", p, 8, "AABBBBCC"); }
    { const float p[] = {0.20f, 0.21f, 0.205f, 0.20f, 0.202f, 0.21f}; parts("cars much alike: one", p, 6, "AAAAAA"); }
    { const float p[] = {0.60f, 0.20f, 0.21f, 0.20f, 0.202f, 0.21f}; parts("one fast car alone parts nothing", p, 6, "AAAAAA"); }
    { const float p[] = {0.30f, 0.0f, 0.20f, 0.31f, 0.0f, 0.21f}; parts("cars nobody knows are in none", p, 6, "A-BA-B"); }
    { const float p[] = {0.0f, 0.0f}; parts("nothing known", p, 2, "--"); }
    { const float p[] = {0.3f, 0.2f, 0.1f}; parts("three cars: too few", p, 3, "AAA"); }
    { float p[16]; for (int i = 0; i < 16; i++) p[i] = 0.40f - 0.012f * (float)i; parts("a wide field without a gap: parted in the middle part", p, 16, "AAAAAAAAAAABBBBB"); }
    { int cls[] = {0, 1, 0, 1}, o[] = {3, 2, 1, 0}, of; ok(classes::place(cls, o, 4, 1, &of) == 2 && of == 2 && classes::place(cls, o, 4, 2, &of) == 1, "places in a class"); }
    { int cls[] = {0, 1, 0, 1}, o[] = {3, 3, 1, 0}, of; ok(!classes::place(cls, o, 4, 1, &of) && !classes::place(cls, o, 4, 9, &of), "no order: no place"); }

    // the whole of it
    mkdir("test_classes_tmp", 0777);
    if (chdir("test_classes_tmp")) { printf("no folder to work in\n"); return 1; }
    mkdir("mods", 0777);
    FILE* f = fopen("mods/car_facts.txt", "wb");
    if (!f) { printf("no mods/car_facts.txt\n"); return 1; }
    fputs("# label, number, ...\n", f);
    for (int i = 1; i <= 8; i++) fprintf(f, "label%d\t%d\tName\tShort\tMaker\t2003\t0\t100\t%d\t13.50\t7200\t1000\tFF\t1\n", i, i, i & 1 ? 500 + i : 200 + i);
    fputs("broken\t9\tName\r\nzero\t10\ta\tb\tc\t1\t1\t1\t0\t0\t0\t0\tFF\n", f);
    fclose(f);
    gt5_classes_start();
    ok(gt5_classes_wanted() && s_wants == 1, "on, and the race's data is asked for");
    const uint64_t car[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    for (int n = 1; n <= 8; n++) gt5_classes_field(car, n);       // as they enter
    ok(gt5_classes_letter(0) == 'A' && gt5_classes_letter(1) == 'B' && !gt5_classes_letter(8) && !gt5_classes_letter(99), "letters");
    Gt5ClassView v;
    ok(!gt5_classes_read(&v), "nothing before the first update");
    int order[8] = {0, 2, 4, 6, 1, 3, 5, 7};
    gt5_classes_update(order, 8, 5, 0);
    ok(gt5_classes_read(&v) && v.classes == 2 && v.cls == 1 && v.place == 3 && v.of == 4 && !v.lines, "third of four in B, seventh of all");
    int late[8] = {0, 2, 4, 6, 1, 3, 7, 5};
    gt5_classes_update(late, 8, 5, 1);
    ok(gt5_classes_read(&v) && v.place == 4 && v.lines == 7 && v.line[6].me && v.line[6].place == 4 && v.line[6].cls == 1 && !strcmp(v.line[3].name, "car 1"), "the result: three of each and the player");
    gt5_classes_update(order, 8, 5, 1);
    ok(gt5_classes_read(&v) && v.place == 4, "it stands after the finish");
    gt5_classes_update(order, 8, 5, 0);
    ok(gt5_classes_read(&v) && v.place == 3 && !v.lines, "started again: gone");
    s_replay = 1; gt5_classes_update(late, 8, 5, 0); s_replay = 0;
    ok(gt5_classes_read(&v) && v.place == 3, "a replay changes nothing");
    const uint64_t same[4] = {1, 3, 5, 7};
    gt5_classes_field(same, 4);
    const int four[4] = {0, 1, 2, 3};
    gt5_classes_update(four, 4, 0, 0);
    ok(!gt5_classes_read(&v) && !gt5_classes_letter(0), "the next race, all alike: no classes");
    gt5_classes_field(car, 0);
    gt5_classes_field(nullptr, 0);
    s_set = 0; s_changed(nullptr, nullptr, nullptr, nullptr);
    ok(!gt5_classes_wanted() && !gt5_classes_read(&v), "off");
    remove("mods/car_facts.txt");
    if (rmdir("mods") || chdir("..") || rmdir("test_classes_tmp")) printf("        test_classes_tmp stays behind\n");
    printf(s_bad ? "%d WRONG\n" : "all right\n", s_bad);
    return s_bad ? 1 : 0;
}
