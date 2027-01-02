// The cars' way in a replay file of the game (an opened file that starts with "RPLY"), read outside the game.
//
// A replay is one stream of bits: the whole state of every car once, then for every 1/59.94 of a second only what
// changed, in steps that grow and shrink with how much changes. Nothing of it can be skipped, so every field has to be
// walked over; kept are only the place, the turning and the speed of the cars, how far the front wheels are turned, and
// the lap times. The order and the widths were read from the game's own reader and are checked against it by
// GT5/linux/test_replay_read.cpp.
//
// Who worked a car's frame out? One bit in front of each says so: 1 = the game's SPU program for replays (every frame in
// every recording seen so far, the disc's own included), 0 = the PPU. The SPU cuts its results off where the PPU rounds
// them, and multiplies and adds in one go. A last bit is enough to lose a car: the size of the next steps is the
// difference of two speeds that are nearly the same. So a frame is read with the arithmetic it was written with (Cut).
//
// Used by gt5_ghostrace.cpp and gt5_director_file.h. Plain C++, nothing of the game in it.
#ifndef GT5_REPLAY_READ_H
#define GT5_REPLAY_READ_H

#include <cmath>
#include <cstdint>
#include <cstring>

namespace gt5_replay {

enum { MAX_CARS = 32, MAX_WHEELS = 4 };
const float FRAME = 0.016683349f;          // the game's own number (3C88AB7D)

struct Pose { float turn[4], place[3], speed[3], spin[3]; };   // turn = x y z w

class Bits {
public:
    void set(const uint8_t* d, size_t n) { d_ = d; n_ = (uint64_t)n * 8; at_ = 0; bad_ = false; }
    uint64_t get(int n)
    {
        if (at_ + (uint64_t)n > n_) { bad_ = true; at_ = n_; return 0; }
        uint64_t v = 0;
        while (n > 0) {
            int have = 8 - (int)(at_ & 7), take = n < have ? n : have;
            v = v << take | ((uint64_t)(d_[at_ >> 3] >> (have - take)) & ((1u << take) - 1));
            at_ += (uint64_t)take; n -= take;
        }
        return v;
    }
    void skip(uint64_t n) { if (at_ + n > n_) { bad_ = true; at_ = n_; } else at_ += n; }
    bool bit() { return get(1) != 0; }
    float real() { uint32_t w = (uint32_t)get(32); float f; memcpy(&f, &w, 4); return f; }
    bool over() const { return bad_; }
    uint64_t at() const { return at_; }
    uint64_t size() const { return n_; }
private:
    const uint8_t* d_ = nullptr;
    uint64_t n_ = 0, at_ = 0;
    bool bad_ = false;
};

// The SPU's arithmetic for single numbers: what doesn't fit is cut off (toward zero), very small ones are zero.
struct Cut {
    // v is the exact result, rounded to a double; rest: what that left out
    static float cut(double v, double rest)
    {
        float f = (float)v;
        const double d = f;
        uint32_t w; memcpy(&w, &f, 4);
        if (d != v ? std::fabs(d) > std::fabs(v) : rest != 0 && (rest < 0) == (v > 0)) w--;     // one nearer to zero
        if (!(w & 0x7F800000u)) w = 0;
        memcpy(&f, &w, 4);
        return f;
    }
    static float sum(double a, double b) { const double s = a + b, t = s - a; return cut(s, (a - (s - t)) + (b - t)); }
    static float add(float a, float b) { return sum(a, b); }
    static float mul(float a, float b) { return cut((double)a * (double)b, 0); }                // 48 bits: exact
    static float mad(float a, float b, float c) { const double p = (double)a * (double)b; return sum(p, c); }
    static float apart(float a, float b) { return std::fabs(sum(a, -(double)b)); }
};

// A number that is sent as a small step: the step's size adapts.
struct Step {
    float scale = 0, speed = 0;
    static void adapt(float& scale, float q, float least, float most, float shrink, float grow)
    {
        const float a = std::fabs(q);
        if (a < 1.0f) { const float s = scale * shrink; scale = s - least >= 0 ? s : least; }
        else {
            scale = ((a - 1.0f) * grow + 1.0f) * scale;
            if (most > 0) scale = scale - most >= 0 ? most : scale;
        }
    }
};

struct Car {
    bool there = false;
    bool spu = false;                      // this frame of it was worked out by the SPU program
    Pose pose{};
    float vstep[3]{}, sstep[3]{};          // the sizes of the steps of speed and spin
    int wheels = 0, rear = 0, tyres = 0;   // how many of each kind of field the car has (named by where they stand)
    bool assist = false, nitro = false;
    int body = 0;
    bool off[8]{};                         // the count is three bits long: room for what a broken file says, too
};

struct Entry { bool there = false; uint32_t time = 0, last = 0, best = 0; int lap = 0; uint32_t w[4]{}; };

class Reader {
public:
    // false = not a replay, or of a kind this does not know
    bool open(const uint8_t* d, size_t n)
    {
        d_ = d; n_ = n; frame_ = -1; why_ = "";
        if (n < 0x280 || memcmp(d, "RPLY", 4)) return no("not a replay");
        file_ = u32(0x08); race_ = (int)u32(0x10); entry_ = (int)u32(0x14); car_ = (int)u32(0x18);
        const uint32_t at = u32(0x264);
        if (at < 0x280 || at >= n) return no("no frames");
        if (race_ < 3 || race_ > 9 || entry_ < 6 || entry_ > 12 || car_ < 12 || car_ > 25) return no("a kind of replay it does not know");
        bits_.set(d + at, n - at);
        for (Car& c : cars_) c = Car();
        for (Entry& e : entries_) e = Entry();
        ncars_ = 0; engine_ = false;
        return true;
    }
    // The next 1/59.94 s. false = the end (or something it cannot follow: why() says).
    bool next();
    int frame() const { return frame_; }
    int cars() const { return ncars_; }
    const Car& car(int i) const { return cars_[i]; }
    const Entry& entry(int i) const { return entries_[i]; }
    const char* why() const { return why_; }
    uint64_t bits_at() const { return bits_.at(); }
    uint64_t bits_all() const { return bits_.size(); }
    uint32_t file_kind() const { return file_; }
    int race_kind() const { return race_; }
    int entry_kind() const { return entry_; }
    int car_kind() const { return car_; }

private:
    bool no(const char* w) { why_ = w; return false; }
    uint32_t u32(size_t o) const { return (uint32_t)d_[o] << 24 | (uint32_t)d_[o + 1] << 16 | (uint32_t)d_[o + 2] << 8 | d_[o + 3]; }
    // A whole frame begins at a byte: its first bit did already, or some empty ones and another first bit follow.
    void align() { if ((bits_.at() & 7) != 1) for (int i = 0; i < 8 && !bits_.bit(); i++) {} }
    void raceState(); void racePlace(); void raceKey(); void raceStep();
    void entryAll(Entry&); void entryStep(Entry&);
    void carBody(Car&); void carParts(Car&); void carFlags(); void carPads(); void carMarks();
    void carKey(Car&); void carStep(Car&);
    void poseAll(Pose&); void poseStep(Pose&, float*, float*); void poseStepSpu(Pose&, float*, float*);

    const uint8_t* d_ = nullptr;
    size_t n_ = 0;
    Bits bits_;
    uint32_t file_ = 0;
    int race_ = 0, entry_ = 0, car_ = 0, frame_ = -1, ncars_ = 0;
    bool engine_ = false;                  // the race's block of 15 numbers (the changing time and weather) is on
    Car cars_[MAX_CARS];
    Entry entries_[MAX_CARS];
    const char* why_ = "";
};

// ---- the race -----------------------------------------------------------------------------------------------------------
inline void Reader::raceState()
{
    bits_.skip(64);
    ncars_ = (int)bits_.get(8);
    bits_.skip(8 + 8 + 8 + 16 + 32 + 8 + 5 + 8 + 32 + 2);
    if (race_ > 1) bits_.skip(1);
    if (race_ > 2) bits_.skip(1);
    if (race_ > 7) bits_.skip(1);
    bits_.skip(4 * 32 + 1 + 6 * 32);
    if (race_ > 6) bits_.skip(8);
}
inline void Reader::racePlace() { bits_.skip(32 + 16 + 1); }
inline void Reader::raceKey()
{
    raceState(); racePlace(); bits_.skip(16);
    if (race_ > 1) bits_.skip(32);
    bits_.skip(2 * 4 * 32);
    engine_ = bits_.bit();
    if (engine_) bits_.skip(30 * 32);
    bits_.skip(64 + 1 + 14 + 4 + 5 + 27 + 27 + 32);
    if (race_ > 4) bits_.skip(2);
    bits_.skip(2 * 2 * 32 + 15 * 32);
}
inline void Reader::raceStep()
{
    if (bits_.bit()) raceState();
    if (bits_.bit()) racePlace();
    if (bits_.bit()) bits_.skip(16);
    if (race_ > 1) bits_.skip(bits_.bit() ? 32 : 5);
    bits_.skip(2 * (2 + 2));
    const bool on = bits_.bit();
    if (on) bits_.skip(engine_ ? 15 * 2 : 30 * 32);
    engine_ = on;
}

// ---- the entry: lap times and places ------------------------------------------------------------------------------------
inline void Reader::entryAll(Entry& e)
{
    bits_.skip(11 + 6 + 4 + 8 + 8);
    e.lap = (int)bits_.get(16); bits_.skip(16);
    e.time = (uint32_t)bits_.get(32);
    e.w[0] = (uint32_t)bits_.get(32); e.w[1] = (uint32_t)bits_.get(32); e.w[2] = (uint32_t)bits_.get(32);
    if (entry_ > 3) e.w[3] = (uint32_t)bits_.get(32);
    e.last = (uint32_t)bits_.get(32); e.best = (uint32_t)bits_.get(32);
    bits_.skip(6 + 1 + 1 + 32);
    if (entry_ > 7) bits_.skip(2);
    if (entry_ > 8 && bits_.bit()) bits_.skip(4 + 8 + 8 + 6 * 32 + 4 + 7 + 7 + 4 + 1);
    if (entry_ > 9 && bits_.bit()) {
        bits_.skip(entry_ > 11 ? 14 : 10);
        bits_.skip(10 + 6 * 32 + (entry_ == 10 ? 2 : 4) * 32);
    }
    bits_.skip(2 * 16 * 32);
}
inline void Reader::entryStep(Entry& e)
{
    if (bits_.bit()) entryAll(e);
    if (bits_.bit()) e.time = (uint32_t)bits_.get(32);
    else e.time += (uint32_t)bits_.get(5);
    if (entry_ > 8 && bits_.bit()) {
        for (int i = 0; i < 2; i++) bits_.skip(bits_.bit() ? 32 : 5);
        for (int i = 0; i < 2; i++) bits_.skip(bits_.bit() ? 7 : 4);
    }
    if (entry_ > 9 && bits_.bit()) {
        bits_.skip(bits_.bit() ? (entry_ > 11 ? 14 : 10) : 3);
        bits_.skip(bits_.bit() ? 10 : 3);
    }
}

// ---- the car ------------------------------------------------------------------------------------------------------------
inline void Reader::poseAll(Pose& p)
{
    for (float& f : p.speed) f = bits_.real();
    for (float& f : p.place) f = bits_.real();
    for (float& f : p.spin) f = bits_.real();
    for (float& f : p.turn) f = bits_.real();
}
inline void Reader::poseStep(Pose& p, float* vs, float* ss)
{
    if (!bits_.bit()) {                    // the whole pose; the sizes of the steps start from the jump
        const Pose o = p;
        poseAll(p);
        for (int i = 0; i < 3; i++) { vs[i] = std::fabs(p.speed[i] - o.speed[i]); ss[i] = std::fabs(p.spin[i] - o.spin[i]); }
        return;
    }
    if (bits_.bit()) {
        const float s = 3.6f / 16.0f, h = s * 0.5f - 1.8f;
        for (int i = 0; i < 3; i++) {
            const float q = (float)(int)bits_.get(4) * s + h;
            p.speed[i] += q * vs[i];
            Step::adapt(vs[i], q, 0, 0, 0.9f, 1.4f);
        }
        for (int i = 0; i < 3; i++) p.place[i] += p.speed[i] * FRAME;
    } else {
        const float o[3] = { p.speed[0], p.speed[1], p.speed[2] };
        for (float& f : p.speed) f = bits_.real();
        for (float& f : p.place) f = bits_.real();
        for (int i = 0; i < 3; i++) vs[i] = std::fabs(p.speed[i] - o[i]);
    }
    if (bits_.bit()) {
        const float s = 3.6f / 8.0f, h = s * 0.5f - 1.8f;
        for (int i = 0; i < 3; i++) {
            const float q = (float)(int)bits_.get(3) * s + h;
            p.spin[i] += q * ss[i];
            Step::adapt(ss[i], q, 0, 0, 0.9f, 1.4f);
        }
        const float t = FRAME * 0.5f, b[3] = { p.spin[0] * t, p.spin[1] * t, p.spin[2] * t };
        float* a = p.turn;
        const float r[4] = { a[3] * b[0] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[2] * b[0],
                             a[3] * b[2] + a[0] * b[1] - a[1] * b[0], -(a[0] * b[0]) - a[1] * b[1] - a[2] * b[2] };
        for (int i = 0; i < 4; i++) a[i] += r[i];
        const float l = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2] + a[3] * a[3]);
        if (l > 0) for (int i = 0; i < 4; i++) a[i] *= 1.0f / l;
    } else {
        const float o[3] = { p.spin[0], p.spin[1], p.spin[2] };
        for (float& f : p.spin) f = bits_.real();
        for (float& f : p.turn) f = bits_.real();
        for (int i = 0; i < 3; i++) ss[i] = std::fabs(p.spin[i] - o[i]);
    }
}

// The same bits, the SPU's arithmetic: in this order, a product and a sum in one.
inline void Reader::poseStepSpu(Pose& p, float* vs, float* ss)
{
    // n of `bits` bits, in the middle of its step: -1.8 .. 1.8 of the step's size
    auto steps = [this](int bits, float* v, float* size) {
        const float s = 3.6f / (float)(1 << bits), h = Cut::add(s * 0.5f, -1.8f);
        for (int i = 0; i < 3; i++) {
            const float q = Cut::mad((float)(int)bits_.get(bits), s, h), a = std::fabs(q);
            v[i] = Cut::mad(q, size[i], v[i]);
            size[i] = a < 1.0f ? Cut::mul(size[i], 0.9f) : Cut::mul(Cut::add(Cut::mul(Cut::add(a, -1.0f), 1.4f), 1.0f), size[i]);
        }
    };
    const bool whole = !bits_.bit();
    if (whole || !bits_.bit()) {
        const Pose o = p;
        for (float& f : p.speed) f = bits_.real();
        for (float& f : p.place) f = bits_.real();
        for (int i = 0; i < 3; i++) vs[i] = Cut::apart(p.speed[i], o.speed[i]);
    } else {
        steps(4, p.speed, vs);
        for (int i = 0; i < 3; i++) p.place[i] = Cut::mad(p.speed[i], FRAME, p.place[i]);
    }
    if (whole || !bits_.bit()) {
        const Pose o = p;
        for (float& f : p.spin) f = bits_.real();
        for (float& f : p.turn) f = bits_.real();
        for (int i = 0; i < 3; i++) ss[i] = Cut::apart(p.spin[i], o.spin[i]);
        return;
    }
    steps(3, p.spin, ss);
    const float t = FRAME * 0.5f, b[3] = { Cut::mul(p.spin[0], t), Cut::mul(p.spin[1], t), Cut::mul(p.spin[2], t) };
    float* a = p.turn;
    float r[4];
    for (int i = 0; i < 3; i++) {          // b x y z 0 after a: a's fourth times b, and the two crossed
        const int j = (i + 1) % 3, k = (i + 2) % 3;
        r[i] = Cut::mad(b[i], a[3], Cut::mad(-a[k], b[j], Cut::mul(a[j], b[k])));
    }
    r[3] = -Cut::add(Cut::mul(a[2], b[2]), Cut::mad(a[1], b[1], Cut::mul(a[0], b[0])));
    for (int i = 0; i < 4; i++) a[i] = Cut::add(a[i], r[i]);
    // Brought back to length 1. The SPU takes its root from a table and betters it: the last bit may be another here. That
    // stays where it is: neither the place nor a later step is worked out from the turning.
    const float n = Cut::add(Cut::add(Cut::mul(a[0], a[0]), Cut::mul(a[1], a[1])), Cut::add(Cut::mul(a[3], a[3]), Cut::mul(a[2], a[2])));
    if (n > 0) { const float m = (float)(1.0 / std::sqrt((double)n)); for (int i = 0; i < 4; i++) a[i] = Cut::mul(a[i], m); }
}

inline void Reader::carBody(Car& c)
{
    bits_.skip(2 + 2 + 10 + 1);
    c.assist = bits_.bit();
    bits_.skip(1);
    c.rear = (int)bits_.get(3); c.tyres = (int)bits_.get(3);
    bits_.skip(bits_.get(4) * (7 * 32 + 2));
    c.wheels = (int)bits_.get(3);
    bits_.skip(6 + 8 + 16 + 16 + 64);
    bits_.skip(bits_.get(4) * 32);
    bits_.skip(7 * 32 + 3 + 0x94 * 8 + 8 + 8 + 4 + 7);
    bits_.skip(4 * 16);                    // kinds above 6
    if (car_ > 18) bits_.skip(16);
    bits_.skip(3 + 3 + 5 * 32);            // 84 88 8c 90 94
    c.nitro = bits_.real() > 0;            // 98
    bits_.skip(32 + 24 + 8 + 24);
    bits_.skip(bits_.get(4) * 7);
    bits_.skip(12 * 5 + 1);
    c.body = car_ > 12 ? (int)bits_.get(3) : 0;
    if (car_ > 13) bits_.skip(1);
    if (car_ > 17) bits_.skip(5);
    if (car_ > 19) bits_.skip(2 * 3 * 32);
    if (car_ > 21) bits_.skip(4 + 32);
    if (car_ > 23) bits_.skip(4);
}
inline void Reader::carParts(Car&)
{
    bits_.skip(1 + 1 + 7 + (car_ > 20 ? 7 : 4) + 8 + 3 + 2 + 7 + 6);
    if (car_ > 15) bits_.skip(13);
}
inline void Reader::carFlags() { bits_.skip(13 + 1); }
inline void Reader::carPads() { bits_.skip(1 + 32 + 32 + 16 + 16 + 8); }
inline void Reader::carMarks()
{
    if (!bits_.bit()) return;
    for (int n = (int)bits_.get(2) + 1; n > 0; n--) {
        bits_.skip(3 * 8 + 32);
        if (bits_.real() != 0) bits_.skip(3 * 6);
        bits_.skip(4 + 3 * 5 + 4 + 8);
    }
}
inline void Reader::carKey(Car& c)
{
    poseAll(c.pose);
    carBody(c); carParts(c); carFlags();
    bits_.skip(10 * 2 * 32);
    if (c.assist) bits_.skip(2 * 32);
    bits_.skip(6 * 2 * 32);
    if (c.nitro) bits_.skip(2 * 32);
    bits_.skip((uint64_t)(c.rear + c.tyres) * 2 * 32);
    for (int i = 0; i < c.wheels; i++) {
        bits_.skip(2 * 32 + 10 * 32 + 3 * 2 * 32);
        c.off[i] = bits_.bit();
        if (!c.off[i]) bits_.skip(13 * 32);
        bits_.skip(1 + 3 * 32 + 6 * 32 + 2 * 32);
        if (car_ > 19) bits_.skip(2 * 32);
    }
    bits_.skip(32 + 6 * 2 * 32);
    carPads();
    if (c.assist) bits_.skip(5 * 32);
    bits_.skip(3 * 2 * 32);
    if (car_ <= 14) bits_.skip(4 * 32);
    bits_.skip(64 + 64 + 32);
    bits_.skip(32); carMarks();
    if (c.body && car_ > 12) bits_.skip(32 + 2);
    if (car_ > 14) bits_.skip(2 * 32);
    // the sizes of the steps
    for (float& f : c.vstep) f = bits_.real();
    for (float& f : c.sstep) f = bits_.real();
    bits_.skip(10 * 32);
    if (c.assist) bits_.skip(32);
    bits_.skip(6 * 32);
    if (c.nitro) bits_.skip(32);
    bits_.skip((uint64_t)(c.rear + c.tyres) * 32);
    for (int i = 0; i < c.wheels; i++) {
        bits_.skip(32 + 8 * 32);
        if (!c.off[i]) bits_.skip(6 * 32);
        bits_.skip(3 * 32 + 32);
        if (car_ > 19) bits_.skip(32);
    }
    bits_.skip(6 * 32);
    if (c.assist) bits_.skip(2 * 32);
    bits_.skip(3 * 32);
    if (car_ <= 14) bits_.skip(2 * 32);
}
inline void Reader::carStep(Car& c)
{
    if (c.spu) poseStepSpu(c.pose, c.vstep, c.sstep); else poseStep(c.pose, c.vstep, c.sstep);
    if (bits_.bit()) carBody(c);
    if (bits_.bit()) carParts(c);
    if (bits_.bit()) carFlags();
    bits_.skip(2 + 2 + 3 + 2 + 2 + 1 + 2 + 2 + 2 + 2 + 2);
    if (c.assist) bits_.skip(2);
    bits_.skip(6 * 2);
    if (c.nitro) bits_.skip(2);
    bits_.skip((uint64_t)(c.rear + c.tyres) * 2);
    for (int i = 0; i < c.wheels; i++) {
        bits_.skip(2);
        bits_.skip(bits_.bit() ? 32 : 3);
        bits_.skip(2 + 3 + 2 + 2 + 3 * 2);
        const bool was = c.off[i];
        c.off[i] = bits_.bit();
        if (was && !c.off[i]) bits_.skip(13 * 32);
        else if (!c.off[i]) { Pose p{}; float a[3]{}, b[3]{}; poseStep(p, a, b); }
        if (bits_.bit()) bits_.skip(1 + 3 * 32);
        if (bits_.bit()) bits_.skip(2 * 32);
        bits_.skip(4 * 2);
        if (car_ > 19) bits_.skip(2);
    }
    if (bits_.bit()) bits_.skip(32);
    bits_.skip(6 * 2);
    if (bits_.bit()) carPads();
    if (c.assist) { bits_.skip(2 + 2); if (bits_.bit()) bits_.skip(4); }
    bits_.skip(3 * 2);
    if (car_ <= 14) bits_.skip(4);
    if (bits_.bit()) { if (bits_.bit()) bits_.skip(32); carMarks(); }
    if (c.body && car_ > 12) { if (bits_.bit()) bits_.skip(8); bits_.skip(2); }
    if (car_ > 14) {
        if (bits_.bit()) bits_.skip(car_ > 22 && c.body == 2 ? 32 : 8);
        if (bits_.bit()) bits_.skip(8);
    }
}

inline bool Reader::next()
{
    if (!d_ || *why_) return false;
    if (bits_.size() - bits_.at() < 64) return false;
    const bool key = bits_.bit();
    if (frame_ < 0 && !key) return no("the first frame is not whole");
    if (key && file_ > 0x6e) align();
    if (key) raceKey(); else raceStep();
    if (race_ > 5) while (bits_.bit()) {   // messages; the game has one kind, four bytes long
        if (bits_.get(7)) return no("a message it does not know");
        bits_.skip(32);
    }
    if (ncars_ > MAX_CARS) return no("too many cars");
    for (int i = 0; i < ncars_; i++) {
        Car& c = cars_[i];
        c.spu = race_ > 3 && bits_.bit();
        Entry& e = entries_[i];
        e.there = bits_.bit();
        if (e.there) { if (key) entryAll(e); else entryStep(e); }
        if (bits_.bit() && (key || bits_.bit())) {
            bits_.skip(8 + 5 + 1);
            if (entry_ > 4) bits_.skip(1);
            if (entry_ > 5) bits_.skip(8);
        }
        c.there = bits_.bit();
        if (c.there) { if (key) carKey(c); else carStep(c); }
        if (c.wheels > MAX_WHEELS || c.rear > 4 || c.tyres > 4) return no("lost its way");
    }
    if (bits_.over()) return false;
    frame_++;
    return true;
}

} // namespace gt5_replay
#endif
