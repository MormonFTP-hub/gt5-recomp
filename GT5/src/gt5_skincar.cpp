// gt5_skincar.cpp - sharper pictures for the cars that came from the older games ("standard" cars), made on this PC from the car the game has
// just loaded. Nothing of the game is shipped: without the player's own disc there is nothing to draw them from.
//
// How it goes. Every packed file comes past gt5_unpack.cpp whole; a car of that kind is known by the names of its pictures (gt5_skin_model.h).
// Its small pictures are copied, and the loading goes on. One thread of the lowest priority looks for the car on the disk (textures/made,
// gt5_skin_file.h); one that is not there is drawn anew at two or four times the size (gt5_skin.h: what it does and why it can't invent
// anything), packed for the card, written, and given to the renderers (the runtime's rsx_texmade.h), which draw it from then on. Until then,
// and wherever anything fails, the game's own pictures are drawn.
//
// A car is drawn once, about 5 s of one slow core at four times the size. A player's own texture pack goes first in the renderers.
// Setting: GT5_SHARP_CARS ("" by itself, 0 off, 2, 4). Off with GT5_UNPACK=0 too: then no file comes past.
// Log: [skincar]. Test: linux/test_skin.cpp.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <filesystem>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

#include "gt5_skin_file.h"
#include "gt5_skin_model.h"
#include "gt5_skincar.h"
#include "rsx_texmade.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/resource.h>
#endif

extern "C" uint64_t rsx_texpack_hash(const uint8_t* data, uint32_t row_bytes, uint32_t rows, uint32_t pitch, uint32_t tag, uint32_t w, uint32_t h, uint32_t remap);
extern "C" int rsx_card_known(char* name, size_t n, unsigned* own_mb, int* shared);
extern "C" int cellPad_race_pause_state(void);       // 0: a race is being driven
extern "C" size_t gt5_setting_str(const char* key, char* out, size_t cap);

namespace {

struct Want {
    std::vector<uint8_t> data;                       // the old pictures, one behind the other
    skin::Car car;                                   // `at`: in data
    std::vector<uint64_t> name;                      // what the renderers call them
    uint64_t whole = 0;                              // the car's own name
};

// Never taken down: the job runs until the program ends, and glibc would wait for it in s_cv's end.
std::mutex& s_mu = *new std::mutex;
std::condition_variable& s_cv = *new std::condition_variable;
std::vector<std::unique_ptr<Want>>& s_new = *new std::vector<std::unique_ptr<Want>>;      // from the loading threads, the newest last
std::atomic<bool> s_come{false};

// the job's own
std::vector<std::unique_ptr<Want>>& s_todo = *new std::vector<std::unique_ptr<Want>>;     // not on the disk, the newest last
std::unordered_set<uint64_t>& s_never = *new std::unordered_set<uint64_t>;                // no room for them, or they could not be written: not tried again in this run
skin::Shelf& s_shelf = *new skin::Shelf;
uint64_t s_drawn;                                    // the car that is being drawn
skincar::Choice s_is;
unsigned s_made, s_found;

double now_s() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

const skincar::Choice& choice()                      // once, when the first such car comes: the renderer has said by then which card it is
{
    static const skincar::Choice c = [] {
        char v[32] = "", detail[32] = "", textures[32] = "";
        gt5_setting_str("GT5_SHARP_CARS", v, sizeof v);
        gt5_setting_str("GT5_DETAIL", detail, sizeof detail);
        gt5_setting_str("LD_TEX_DETAIL", textures, sizeof textures);
        unsigned mb = 0;
        int shared = 1;
        const bool known = rsx_card_known(nullptr, 0, &mb, &shared) != 0;
        skincar::Choice r = skincar::choose(v, textures[0] || !strcmp(detail, "vlight") || !strcmp(detail, "1999"), mb, !known || shared, std::thread::hardware_concurrency());
#ifdef __ANDROID__
        r = skincar::Choice();                       // phones can't draw this kind of picture
#endif
        if (r.make) fprintf(stderr, "[skincar] sharper pictures for the cars of the older games: %d times the size, up to %u MB of the card%s\n", r.make, r.room, r.rest ? ", none drawn while a race is driven" : "");
        else fprintf(stderr, "[skincar] the cars of the older games keep their own pictures\n");
        return r;
    }();
    return c;
}

void give(const std::filesystem::path& file, const skin::NewCar& c)
{
    std::vector<rsx_texmade_pic> p;
    for (const skin::NewPic& q : c.pic) p.push_back({ q.name, (u32)q.w, (u32)q.h, (u32)q.levels, q.at });
    rsx_texmade_give(file.string().c_str(), p.data(), (u32)p.size(), (u32)c.scale);
}

void names(Want& w)
{
    for (const skin::Old& o : w.car.pic) {
        const uint32_t block = (o.format & 0x9F) == 0x86 ? 8 : 16, row = (uint32_t)o.w / 4 * block;
        w.name.push_back(rsx_texpack_hash(&w.data[o.at], row, (uint32_t)o.h / 4, row, o.format & (0x9Fu | 0x20u), (uint32_t)o.w, (uint32_t)o.h, 0));
    }
    w.whole = skin::check_of((const uint8_t*)w.name.data(), w.name.size() * 8);
}

// The newly come ones: what lies on the disk is given at once.
void look()
{
    std::vector<std::unique_ptr<Want>> come;
    {
        std::lock_guard<std::mutex> l(s_mu);
        come.swap(s_new);
        s_come.store(false, std::memory_order_relaxed);
    }
    for (auto& w : come) {
        names(*w);
        if (s_never.count(w->whole) || w->whole == s_drawn) continue;
        bool twice = false;
        for (auto& t : s_todo) twice |= t && t->whole == w->whole;
        if (twice) continue;
        skin::NewCar c;
        std::filesystem::path file;
        if (s_shelf.find(w->whole, s_is.make, c, file, skin::bytes_for, skin::levels_for)) { s_found++; give(file, c); continue; }
        s_todo.push_back(std::move(w));
        if (s_todo.size() > 40) s_todo.erase(s_todo.begin());
    }
}

// Every few milliseconds while a car is drawn.
void breath()
{
    if (s_come.load(std::memory_order_relaxed)) look();
    while (s_is.rest && cellPad_race_pause_state() == 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        if (s_come.load(std::memory_order_relaxed)) look();
    }
}

void make(Want& w)
{
    const int S = s_is.make;
    skin::NewCar c;
    c.name = w.whole;
    c.scale = S;
    std::vector<size_t> sizes;
    size_t sum = 64 + 32 * w.car.pic.size();
    for (size_t i = 0; i < w.car.pic.size(); i++) {
        const skin::Old& o = w.car.pic[i];
        c.pic.push_back({ w.name[i], o.w, o.h, skin::levels_for(o.w, o.h, S), 0 });
        sizes.push_back(skin::bytes_for(o.w, o.h, S));
        sum += sizes.back();
    }
    static bool said_room, said_disk;
    if (!s_shelf.room(sum)) {
        if (!said_room) fprintf(stderr, "[skincar] less than %llu GB free on the drive: no new pictures are made\n", (unsigned long long)(s_shelf.spare >> 30));
        said_room = true;
        s_never.insert(w.whole);
        return;
    }
    const double t0 = now_s();
    std::vector<uint8_t> file = skin::head_of(c, sizes);
    file.resize(sum);
    skin::Options o;
    o.breath = breath;
    for (const std::vector<int>& set : w.car.together) {
        std::vector<skin::Picture> p(set.size());
        for (size_t i = 0; i < set.size(); i++) { const skin::Old& q = w.car.pic[set[i]]; skin::open_old(&w.data[q.at], q.format, q.w, q.h, p[i]); }
        skin::redraw(p, S, o);
        for (size_t i = 0; i < set.size(); i++) {
            const bool holes = p[i].parts > 3;
            uint8_t* to = &file[c.pic[set[i]].at];
            int W = p[i].w, H = p[i].h;
            std::vector<uint8_t> v = std::move(p[i].p), n;
            for (int k = c.pic[set[i]].levels; k > 0; k--) {
                for (int y = 0; y < H; y += 64) { skin::bc7(&v[(size_t)y * W * 4], W, std::min(H - y, 64), to); to += skin::bc7_size(W, std::min(H - y, 64)); breath(); }
                if (k == 1) break;
                n.resize((size_t)(W / 2) * (H / 2) * 4);
                skin::halve(v.data(), W, H, n.data(), holes);
                v.swap(n);
                W /= 2; H /= 2;
            }
        }
    }
    skin::seal(file);
    std::filesystem::path path;
    if (!s_shelf.keep(file, w.whole, S, path)) {
        if (!said_disk) fprintf(stderr, "[skincar] %s can't be written: the cars keep their own pictures\n", s_shelf.dir.string().c_str());
        said_disk = true;
        s_never.insert(w.whole);
        return;
    }
    give(path, c);
    if (++s_made <= 60)
        fprintf(stderr, "[skincar] car %016llx: %zu pictures at %dx in %.1f s, %.1f MB (%u made, %u were there)\n", (unsigned long long)w.whole, c.pic.size(), S, now_s() - t0, (double)sum / 1048576.0, s_made, s_found);
}

void job()
{
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
#else
    setpriority(PRIO_PROCESS, 0, 19);                // on Linux: this thread alone
#endif
    const char* e = getenv("PS3_TEX_DIR");           // as rsx_texpack.c has it
    try {
        s_shelf.open(std::filesystem::path(e && e[0] ? e : "textures") / "made");
    } catch (const std::exception& x) {
        fprintf(stderr, "[skincar] the cars keep their own pictures: %s\n", x.what());
        return;
    }
    for (;;) {
        {
            std::unique_lock<std::mutex> l(s_mu);
            s_cv.wait(l, [] { return !s_new.empty() || !s_todo.empty(); });
        }
        try {
            look();
            breath();
            if (s_todo.empty()) continue;
            std::unique_ptr<Want> w = std::move(s_todo.back());      // the newest is the one most likely on the screen
            s_todo.pop_back();
            s_drawn = w->whole;
            make(*w);
            s_drawn = 0;
        } catch (const std::exception& x) {          // no memory for it: the game goes on without
            s_drawn = 0;
            static int said;
            if (said++ < 4) fprintf(stderr, "[skincar] a car was left as it is: %s\n", x.what());
        }
    }
}

}  // namespace

extern "C" int gt5_skincar_found(void)                // the menu's row
{
#ifdef __ANDROID__
    return 0;
#else
    char v[8] = "";
    gt5_setting_str("GT5_UNPACK", v, sizeof v);
    return strcmp(v, "0") != 0;
#endif
}

// From gt5_unpack.cpp, on the thread that loads: a file as it lies on the disc.
static void seen(const uint8_t* file, size_t size)
{
    if (size < 65536 || size > (16u << 20) || memcmp(file, "MDL3", 4)) return;
    std::unique_ptr<Want> w(new (std::nothrow) Want);
    if (!w || !skin::read_car(file, size, w->car)) return;
    const skincar::Choice& c = choice();
    if (!c.make) return;
    size_t n = 0;
    for (const skin::Old& o : w->car.pic) n += o.bytes;
    w->data.resize(n);
    n = 0;
    for (skin::Old& o : w->car.pic) { memcpy(&w->data[n], file + o.at, o.bytes); o.at = (uint32_t)n; n += o.bytes; }
    static std::once_flag once;
    std::call_once(once, [&] { s_is = c; rsx_texmade_room(c.room, (u32)c.make); std::thread(job).detach(); });
    std::lock_guard<std::mutex> l(s_mu);
    if (s_new.size() < 64) s_new.push_back(std::move(w));
    s_come.store(true, std::memory_order_relaxed);
    s_cv.notify_one();
}

extern "C" void gt5_skincar_seen(const uint8_t* file, size_t size)
{
    try { seen(file, size); } catch (const std::exception&) {}      // no memory for a copy: that car keeps its own pictures
}
