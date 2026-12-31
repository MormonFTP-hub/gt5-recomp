// [classes] GT5_CLASSES=1 (off by default), from the next race: fast and slow cars in one race are counted class by class (Burit0).
//
// Classes A, B and C are made from the race's own cars, by power for weight (gt5_classes.h: split), out of the list of cars the game
// writes from the player's disc (mods\car_facts.txt): the standard car's numbers, not the tuned one's. Cars much alike: no classes, and
// nothing is shown. The running order names the cars with their class before them (gt5_passcard.cpp), a small plate says the player's
// place in the class, and once the player has finished, a card says the first three of each.
// The race itself, its results page, its prizes and the save stay the game's.
//
// Log: "[classes] ..." once for every race.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <mutex>
#include <unordered_map>

#include "gt5_classes.h"

extern "C" int gt5_setting_bool(const char* key, int if_unset);
extern "C" void gt5_settings_on_change(const char* key,
                                       void (*fn)(const char* key, const char* old_value, const char* new_value, void* user), void* user);
extern "C" void gt5_telemetry_refresh_wants(void);
extern "C" int gt5_passcard_found(void);                                             // gt5_passcard.cpp
extern "C" int gt5_passcard_name(uint32_t slot, char out[32]);
extern "C" int rsx_replay_on(void);

namespace {

std::atomic<bool> s_on{false};
std::mutex s_mx;                                    // all below
std::unordered_map<uint32_t, float> s_pace;         // a car's number: PS for each kg
bool s_asked;
uint64_t s_car[classes::MAX];
int s_n, s_classes = 1, s_cls[classes::MAX];
std::atomic<signed char> s_letter[classes::MAX];
int s_me = -1, s_place, s_of;
Gt5ClassLine s_line[12];
int s_lines;
bool s_ended;

// label, number, name, name without maker, maker, year, level, price, PS, kgfm, rev limit, kg, ...
void read_facts()
{
    if (s_asked && !s_pace.empty()) return;
    s_asked = true;
    FILE* f = fopen("mods/car_facts.txt", "rb");
    if (!f) return;
    char line[2048];
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#') continue;
        const char* v[12];
        int n = 0;
        for (char* p = line; p && n < 12; n++) {
            v[n] = p;
            p = strchr(p, '\t');
            if (p) *p++ = 0;
        }
        if (n < 12) continue;
        const int number = atoi(v[1]), ps = atoi(v[8]), kg = atoi(v[11]);
        if (number > 0 && ps > 0 && kg > 0) s_pace[(uint32_t)number] = (float)ps / (float)kg;
    }
    fclose(f);
}

void read_setting(const char*, const char*, const char*, void*)
{
    const bool on = gt5_passcard_found() && gt5_setting_bool("GT5_CLASSES", 0) != 0;
    if (s_on.exchange(on) != on) gt5_telemetry_refresh_wants();
}

// The first three of each class and the player, in the race's order as it stands.
void take_result(const int* order, int n, int me)
{
    s_lines = 0;
    for (int c = 0; c < s_classes; c++) {
        int at = 0;
        for (int i = 0; i < n; i++) {
            const int k = order[i];
            if (s_cls[k] != c) continue;
            at++;
            if ((at > 3 && k != me) || s_lines == (int)(sizeof s_line / sizeof s_line[0])) continue;
            Gt5ClassLine& l = s_line[s_lines++];
            l.cls = c; l.place = at; l.me = k == me;
            if (!gt5_passcard_name((uint32_t)k, l.name)) l.name[0] = 0;
        }
    }
}

}  // namespace

extern "C" void gt5_classes_start(void)
{
    gt5_settings_on_change("GT5_CLASSES", read_setting, nullptr);
    read_setting(nullptr, nullptr, nullptr, nullptr);
    if (gt5_setting_bool("GT5_CLASSES", 0) && !s_on.load())
        fprintf(stderr, "[classes] GT5_CLASSES is set, but this executable doesn't have all it needs: no classes\n");
}

extern "C" int gt5_classes_wanted(void) { return s_on.load(std::memory_order_relaxed) ? 1 : 0; }

extern "C" int gt5_classes_letter(uint32_t slot)
{
    return slot < (uint32_t)classes::MAX && s_on.load(std::memory_order_relaxed) ? s_letter[slot].load(std::memory_order_relaxed) : 0;
}

extern "C" void gt5_classes_field(const uint64_t* car, int n)
{
    if (!s_on.load(std::memory_order_relaxed)) return;
    if (n < 0) n = 0;
    if (n > classes::MAX) n = classes::MAX;
    std::lock_guard<std::mutex> lk(s_mx);
    if (n == s_n && !memcmp(car, s_car, (size_t)n * sizeof car[0])) return;
    read_facts();
    float pace[classes::MAX];
    int known = 0;
    for (int i = 0; i < n; i++) {
        s_car[i] = car[i];
        const auto it = s_pace.find((uint32_t)car[i]);
        pace[i] = car[i] && it != s_pace.end() ? it->second : 0.0f;
        known += pace[i] > 0.0f;
    }
    s_n = n;
    s_classes = classes::split(pace, n, s_cls);
    for (int i = 0; i < classes::MAX; i++)
        s_letter[i].store((signed char)(i < n && s_classes > 1 && s_cls[i] >= 0 ? 'A' + s_cls[i] : 0), std::memory_order_relaxed);
    s_me = -1; s_place = s_of = s_lines = 0; s_ended = false;
    if (n && !known) {
        static bool said;
        if (!said) { said = true; fprintf(stderr, "[classes] the list of cars (mods\\car_facts.txt) isn't there or doesn't know these cars: no classes\n"); }
    }
}

extern "C" void gt5_classes_update(const int* order, int n, int me, int finished)
{
    if (!s_on.load(std::memory_order_relaxed) || rsx_replay_on() == 1) return;
    std::lock_guard<std::mutex> lk(s_mx);
    if (s_classes < 2 || n != s_n) { s_me = -1; return; }
    int of = 0;
    const int at = classes::place(s_cls, order, n, me, &of);
    if (!at) return;
    if (s_me != me) {
        int in[classes::MOST] = {};
        for (int i = 0; i < n; i++) if (s_cls[i] >= 0) in[s_cls[i]]++;
        fprintf(stderr, "[classes] %d classes: %d, %d and %d cars; the player drives in %c\n", s_classes, in[0], in[1], in[2], 'A' + s_cls[me]);
        s_me = me;
    }
    if (!finished) { s_ended = false; s_lines = 0; }          // also: started again
    if (finished && !s_ended) fprintf(stderr, "[classes] finished: %d of %d in class %c\n", at, of, 'A' + s_cls[me]);
    if (finished && s_ended) return;                          // the result stands as the player crossed the line
    s_place = at; s_of = of;
    if (finished) { s_ended = true; take_result(order, n, me); }
}

extern "C" int gt5_classes_read(Gt5ClassView* out)
{
    if (!s_on.load(std::memory_order_relaxed)) return 0;
    std::lock_guard<std::mutex> lk(s_mx);
    if (s_classes < 2 || s_me < 0 || !s_place) return 0;
    out->classes = s_classes; out->cls = s_cls[s_me]; out->place = s_place; out->of = s_of; out->lines = s_lines;
    memcpy(out->line, s_line, sizeof s_line);
    return 1;
}
