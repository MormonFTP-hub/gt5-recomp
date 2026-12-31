// gt5_rewind_core.h - a race's past, kept in a ring, and how it goes back into the game (GT5_REWIND). Nothing of the game in it:
// gt5_rewind.cpp has the addresses, GT5/linux/test_rewind.cpp runs this alone.
//
//   Ring     pieces of memory ("blocks") as they were. One whole copy of the newest state; for each older one only the words
//            that were different: {group of 64 words, mask, the old words}. Back = the last difference goes into the copy.
//            The oldest fall off when the time or the memory is used up.
//   put      writes the copy to the game: only words that differ, and not those that aren't the race's to put back:
//            locks, words another thread writes, pointers to something that isn't in the blocks.
//   Hand     what to do at a step of the race: the button, the standstill after it, when nothing is allowed.
//
// All words are as the game has them (big endian); one thread only.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <vector>
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif

namespace gt5rw {

constexpr uint32_t GROUP = 64;                     // words
constexpr uint32_t GROUP_BYTES = GROUP * 4;

inline uint32_t swap32(uint32_t v) { return v >> 24 | (v >> 8 & 0xFF00u) | (v << 8 & 0xFF0000u) | v << 24; }

// Which of n (64 at most) words differ.
inline uint64_t differ(const void* a, const void* b, uint32_t n)
{
    uint64_t m = 0;
    uint32_t i = 0;
#if defined(__SSE2__) || defined(_M_X64)
    const __m128i* x = (const __m128i*)a; const __m128i* y = (const __m128i*)b;
    for (; i + 4 <= n; i += 4, x++, y++)
        m |= (uint64_t)(~_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(_mm_loadu_si128(x), _mm_loadu_si128(y)))) & 15) << i;
#endif
    for (; i < n; i++) m |= (uint64_t)(memcmp((const char*)a + 4 * i, (const char*)b + 4 * i, 4) != 0) << i;
    return m;
}
inline int lowest(uint64_t m) { return __builtin_ctzll(m); }
inline int count(uint64_t m) { return __builtin_popcountll(m); }

struct Block {
    uint32_t ea = 0, bytes = 0;                    // where in the game; a part of another feature has no address (ea 0)
    uint32_t group = 0;                            // its first group in the copy
    int part = -1;                                 // which part, for one without an address
    bool gone = false, fresh = true;               // no longer to be touched; nothing of it kept yet
};

struct PutStats { uint32_t words = 0, kept = 0, kept_ea = 0, kept_was = 0, kept_is = 0; };

// What a word may be: a pointer into the heap [lo, hi) or the program [plo, phi).
struct Space { uint32_t lo = 0, hi = 0, plo = 0, phi = 0; };

class Ring {
public:
    // max_bytes for the differences, max_n of them.
    void space(const Space& sp) { space_ = sp; }
    void start(size_t max_bytes, uint32_t max_n, const Space& sp = {})
    {
        clear();
        space_ = sp;
        max_n_ = max_n ? max_n : 1;
        const size_t w = max_bytes / 4;
        if (room_ == w && buf_) return;
        free(buf_);
        buf_ = (uint32_t*)calloc(w ? w : 1, 4);     // (from the system as zeroes: no memory is used before something is written there)
        room_ = buf_ ? w : 0;
    }
    Ring() = default;
    Ring(const Ring&) = delete;
    Ring& operator=(const Ring&) = delete;
    ~Ring() { free(buf_); }
    void clear()                                   // the blocks too
    {
        blocks_.clear(); sorted_.clear(); now_.clear(); idle_.clear(); skip_.clear(); data_.clear(); entries_.clear();
        head_ = 0; dropped_ = 0; have_ = idle_ok_ = false;
    }
    void forget()                                  // the past, not the blocks nor what is known of their words
    {
        entries_.clear(); head_ = 0; have_ = idle_ok_ = false;
        for (Block& b : blocks_) b.fresh = true;
    }
    void release() { clear(); free(buf_); buf_ = nullptr; room_ = 0; scratch_.clear(); scratch_.shrink_to_fit(); }

    // Another block, now or later. What is older than its first take doesn't know it: it stays then as it was at that take.
    int add(uint32_t ea, uint32_t bytes, int part = -1)
    {
        Block b;
        b.ea = ea; b.bytes = bytes & ~3u; b.part = part;
        b.group = (uint32_t)skip_.size();
        const uint32_t groups = (b.bytes + GROUP_BYTES - 1) / GROUP_BYTES;
        now_.resize((size_t)(b.group + groups) * GROUP, 0);
        skip_.resize(b.group + groups, 0);
        data_.resize(b.group + groups, 0);
        idle_ok_ = false;
        blocks_.push_back(b);
        const int at = (int)blocks_.size() - 1;
        if (ea) sorted_.insert(std::upper_bound(sorted_.begin(), sorted_.end(), ea, [&](uint32_t e, int i) { return e < blocks_[(size_t)i].ea; }), at);
        return at;
    }
    int find(uint32_t ea) const                    // the block with this address in it, or -1
    {
        auto it = std::upper_bound(sorted_.begin(), sorted_.end(), ea, [&](uint32_t e, int i) { return e < blocks_[(size_t)i].ea; });
        if (it == sorted_.begin()) return -1;
        const Block& b = blocks_[(size_t)*--it];
        return ea - b.ea < b.bytes ? *it : -1;
    }
    std::vector<Block>& blocks() { return blocks_; }
    const std::vector<Block>& blocks() const { return blocks_; }
    void never(uint32_t ea, uint32_t bytes)        // these words are never put back (a lock)
    {
        for (uint32_t a = ea & ~3u; a < ea + bytes; a += 4) {
            const int i = find(a);
            if (i < 0) continue;
            const uint32_t w = (a - blocks_[(size_t)i].ea) / 4;
            skip_[blocks_[(size_t)i].group + w / GROUP] |= 1ull << (w % GROUP);
        }
    }
    bool never_put(int block, uint32_t word) const { return skip_[blocks_[(size_t)block].group + word / GROUP] >> (word % GROUP) & 1; }

    // Keep the present. live(block) -> its bytes now (nullptr: it has ended).
    template <class Live> void take(uint32_t tick, Live&& live)
    {
        scratch_.clear();
        for (Block& b : blocks_) {
            if (b.gone) continue;
            const uint8_t* p = live(b);
            if (!p) { b.gone = true; continue; }
            each_group(b, [&](uint32_t g, uint32_t off, uint32_t n) {
                uint32_t* const kept = &now_[(size_t)g * GROUP];
                uint64_t m = differ(kept, p + off, n);
                if (!m) return;
                note_data(g, p + off, m);
                if (b.fresh || !have_) { memcpy(kept, p + off, n * 4); return; }
                m &= ~skip_[g];
                if (!m) return;
                scratch_.push_back(g); scratch_.push_back((uint32_t)m); scratch_.push_back((uint32_t)(m >> 32));
                for (uint64_t r = m; r; r &= r - 1) {
                    const int i = lowest(r);
                    scratch_.push_back(kept[i]);
                    memcpy(&kept[i], p + off + 4 * i, 4);
                }
            });
            b.fresh = false;
        }
        if (have_) push(tick_);
        tick_ = tick;
        have_ = true;
    }
    // One state back. false: that was the oldest.
    bool back()
    {
        if (entries_.empty()) return false;
        const Entry e = entries_.back();
        entries_.pop_back();
        head_ = e.at;
        for (const uint32_t *p = buf_ + e.at, *end = p + e.n; p < end;) {
            const uint32_t g = *p++;
            uint64_t m = *p++;
            m |= (uint64_t)*p++ << 32;
            uint32_t* const kept = &now_[(size_t)g * GROUP];
            for (; m; m &= m - 1) kept[lowest(m)] = *p++;
        }
        tick_ = e.tick;
        return true;
    }
    // The state the ring stands at, into the game. live as above; write(block, offset, bytes, n).
    template <class Live, class Write> PutStats put(Live&& live, Write&& write)
    {
        PutStats st;
        if (!have_) return st;
        for (Block& b : blocks_) {
            if (b.gone || b.fresh) continue;
            const uint8_t* p = live(b);
            if (!p) { b.gone = true; continue; }
            if (b.part >= 0) { write(b, 0u, (const void*)&now_[(size_t)b.group * GROUP], b.bytes); continue; }
            each_group(b, [&](uint32_t g, uint32_t off, uint32_t n) {
                const uint32_t* const kept = &now_[(size_t)g * GROUP];
                uint64_t m = differ(kept, p + off, n) & ~skip_[g];
                for (uint64_t r = m & ~data_[g]; r; r &= r - 1) {
                    const int i = lowest(r);
                    uint32_t is;
                    memcpy(&is, p + off + 4 * i, 4);
                    is = swap32(is);
                    const uint32_t was = swap32(kept[i]);
                    if (!outside(was, is) || list_end(&kept[i], off / 4 + (uint32_t)i, was)) continue;
                    m &= ~(1ull << i);
                    if (!st.kept++) { st.kept_ea = b.ea + off + 4 * (uint32_t)i; st.kept_was = was; st.kept_is = is; }
                }
                while (m) {                        // runs of words in one go
                    const int i = lowest(m);
                    const uint64_t up = ~(m >> i);
                    const int run = up ? lowest(up) : 64 - i;
                    write(b, off + 4 * (uint32_t)i, (const void*)&kept[i], (uint32_t)run * 4);
                    st.words += (uint32_t)run;
                    m &= run + i >= 64 ? 0ull : ~(((1ull << run) - 1) << i);
                }
            });
        }
        return st;
    }

    // Between two steps nobody but other threads writes: what changes from idle_begin to idle_end is theirs and is never put back.
    template <class Live> void idle_begin(Live&& live)
    {
        idle_.resize(now_.size());
        for (Block& b : blocks_) {
            if (b.gone || b.part >= 0) continue;
            if (const uint8_t* p = live(b)) memcpy(&idle_[(size_t)b.group * GROUP], p, b.bytes);
        }
        idle_ok_ = true;
    }
    template <class Live, class Found> uint32_t idle_end(Live&& live, Found&& found)
    {
        uint32_t n_new = 0;
        if (!idle_ok_ || idle_.size() != now_.size()) return 0;
        idle_ok_ = false;
        for (Block& b : blocks_) {
            if (b.gone || b.part >= 0) continue;
            const uint8_t* p = live(b);
            if (!p) continue;
            each_group(b, [&](uint32_t g, uint32_t off, uint32_t n) {
                const uint64_t m = differ(&idle_[(size_t)g * GROUP], p + off, n) & ~skip_[g];
                if (!m) return;
                skip_[g] |= m;
                n_new += (uint32_t)count(m);
                found(b, off + 4 * (uint32_t)lowest(m), count(m));
            });
        }
        return n_new;
    }

    bool have() const { return have_; }
    uint32_t states() const { return (uint32_t)entries_.size() + (have_ ? 1u : 0u); }
    uint32_t steps_back() const { return (uint32_t)entries_.size(); }
    uint32_t tick() const { return tick_; }                                     // of the state it stands at
    uint32_t oldest() const { return entries_.empty() ? tick_ : entries_.front().tick; }
    size_t bytes_used() const { size_t n = 0; for (const Entry& e : entries_) n += e.n * 4u; return n; }
    size_t bytes_room() const { return room_ * 4; }
    size_t bytes_state() const { return now_.size() * 4; }
    uint32_t dropped() const { return dropped_; }
    const uint32_t* kept(const Block& b) const { return &now_[(size_t)b.group * GROUP]; }

private:
    struct Entry { uint32_t at, n, tick; };

    template <class F> void each_group(const Block& b, F&& f)
    {
        uint32_t g = b.group;
        for (uint32_t off = 0; off < b.bytes; off += GROUP_BYTES, g++) f(g, off, std::min(GROUP, (b.bytes - off) / 4));
    }
    bool pointer(uint32_t v) const { return v >= space_.lo && v < space_.hi && !(v & 3u); }
    bool program(uint32_t v) const { return v >= space_.plo && v < space_.phi && !(v & 3u); }
    void note_data(uint32_t g, const uint8_t* p, uint64_t m)                    // a word that once held something else is no pointer
    {
        for (m &= ~data_[g]; m; m &= m - 1) {
            const int i = lowest(m);
            uint32_t v;
            memcpy(&v, p + 4 * i, 4);
            v = swap32(v);
            if (v && !pointer(v) && !program(v)) data_[g] |= 1ull << i;
        }
    }
    // Today's pointer stays: one of the two leads into the heap and what was there then isn't one of the blocks.
    bool outside(uint32_t was, uint32_t is) const
    {
        if (!pointer(was) && !pointer(is)) return false;
        if (!pointer(was) || (is && !pointer(is) && !program(is))) return false;   // (nothing, the program, or a number then or now)
        const int i = find(was);
        return i < 0 || blocks_[(size_t)i].gone;
    }
    // {begin, end, room's end} of a list that was full: the last two lead just behind its piece, to whatever lies there.
    bool list_end(const uint32_t* kept, uint32_t word, uint32_t was) const
    {
        for (uint32_t k = 1; k <= 2 && k <= word; k++) {
            const int i = find(swap32(kept[-(ptrdiff_t)k]));
            if (i >= 0 && !blocks_[(size_t)i].gone && blocks_[(size_t)i].ea + blocks_[(size_t)i].bytes == was) return true;
        }
        return false;
    }
    void push(uint32_t tick)
    {
        const uint32_t n = (uint32_t)scratch_.size(), room = n ? n : 1u;             // an empty one takes a place too: they lie in order
        if (room > room_) { entries_.clear(); head_ = 0; dropped_++; return; } // a state with no way back to the one before it
        uint32_t at = head_;
        if (at + room > room_) {              // no entry is cut in two
            while (!entries_.empty() && entries_.front().at >= at) drop();
            at = 0;
        }
        while (!entries_.empty() && (entries_.size() >= max_n_ || (entries_.front().at < at + room && entries_.front().at + std::max(entries_.front().n, 1u) > at))) drop();
        if (n) memcpy(buf_ + at, scratch_.data(), n * 4u);
        entries_.push_back({ at, n, tick });
        head_ = at + room;
    }
    void drop() { entries_.pop_front(); dropped_++; }

    std::vector<Block> blocks_;
    std::vector<int> sorted_;                      // those with an address, by it
    std::vector<uint32_t> now_, idle_, scratch_;
    uint32_t* buf_ = nullptr;                      // the differences, one after the other, round and round
    size_t room_ = 0;                              // its words
    std::vector<uint64_t> skip_, data_;            // per group: never put back; not a pointer
    std::deque<Entry> entries_;
    Space space_;
    uint32_t head_ = 0, max_n_ = 1, tick_ = 0, dropped_ = 0;
    bool have_ = false, idle_ok_ = false;
};

// ---- what happens at a step of the race ----------------------------------------------------------------------------------------

constexpr int EVERY = 2;                           // a state every so many steps: going back one a step is twice the race's speed
constexpr int STAND = 30;                          // steps the race stands still after the button is let go
constexpr int GRACE = 45;                          // steps without the car before the past is thrown away

enum Do { DO_NOTHING, DO_TAKE, DO_BACK, DO_STAND, DO_FORGET };

struct Hand {
    bool going = false;                            // the button is held and the race goes back
    int stand = 0, since = 0, without = 0;
    // allowed: the race may be wound back at all. hands: the player has the car; after a pause that is known again only a moment
    // later, so the past is kept that long, and only then is it a pit stop or the finish.
    Do step(bool allowed, bool hands, bool button, bool have, uint32_t steps_back)
    {
        without = hands ? 0 : without + 1;
        if (!allowed || (!hands && (!have || without > GRACE))) {
            const bool was = going || have || stand;
            going = false; stand = since = 0;
            return was ? DO_FORGET : DO_NOTHING;
        }
        if (!hands && !going && !stand) button = false;
        if (button && (going || stand || steps_back)) { going = true; stand = 0; since = 0; return steps_back ? DO_BACK : DO_STAND; }
        if (going) { going = false; stand = STAND; }
        if (stand > 0) { stand--; since = 0; return DO_STAND; }
        if (have && ++since < EVERY) return DO_NOTHING;
        since = 0;
        return DO_TAKE;
    }
};

// ---- may this race be wound back ------------------------------------------------------------------------------------------------

struct Facts {
    bool on = false;                               // the setting
    int mode = -1;                                 // of the event: 0 a single race, 4 a career race
    int type = -1;                                 // of the race: 0 against others (1 time trial, 2 drift, ..)
    bool online = false, lan = false, replay = false, hardcore = false;
    int players = 1;                               // on this PC
};
// nullptr: yes, or why not.
inline const char* why_not(const Facts& f)
{
    if (!f.on) return "off";
    if (f.replay) return "a replay";
    if (f.online || f.lan) return "online or LAN";
    if (f.mode != 0 && f.mode != 4) return "not a single or career race";
    if (f.type != 0) return "a time trial or drift";
    if (f.players > 1) return "two players";
    if (f.hardcore) return "Hardcore";
    return nullptr;
}

}  // namespace gt5rw
