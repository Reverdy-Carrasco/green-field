// Base 76: the guard of the unit's whole sound (see module/build_b76_guard.h). Nothing is switched off for what a pack
// declares; a part is switched off only when the unit's sound block really runs out of time, measured, and then the
// part whose measured cost grew the most (the heaviest when none grew).
//
// The block's time. The audio handler's wrapper (module/m2_measure.s) adds each block's cycles to op1f_audio's busy
// word and 1 to its count after the block, so that both stand still within one. At the guard's first look in a block
// (the first op1f_guard_add or _sub of any part in it), when the count moved by exactly one since its last look, the
// block before took busy less the busy at that look, and is judged; when it moved by more (blocks in which no part was
// called), nothing is judged. Over: more than GUARD_LINE, 90 % of the block's 580,498 cycles.
//
// The guard's window: 512 blocks by the count (count >> 9). On an over block, each part whose last block is that block
// adds that block's sum to its over_sum; the eighth over block of a window trips the guard. The part to go, among the
// parts not tripped with an over_sum that added to the eighth itself (a part its unit already silenced, for one call
// past its own limit, is no candidate: no part left, none goes and the count begins again): its growth is its mean in
// the blocks over (over_sum >> 3) less its level, its
// mean a block in the window before; a part grew when its growth is above an eighth of its level and above 2,000
// cycles; of those, the one that grew the most, else the one of the greatest over_sum. It is marked: `tripped` its
// mean in the blocks over (at least 1), `from` its level; its unit switches it off at its next call. The trip, and what
// each slot's parts held of the blocks over, are kept for the frame; then the count of over blocks and every over_sum
// start again: a sound still over loses its next part at the next eight. A new window clears them too: eight over
// blocks across a window change trip nothing. When the eight's mean block less every part's mean in them is still over
// the line, the unit's own sound ran over alone: switching packs off cannot help, so no part goes; it is counted, and
// the frame says it at most once in ten seconds.
//
// A part's own fold, as op1f_usage_at does: at its first call in a block, the block before's sum goes into its window
// sum; at its first call in a new window, its level is the window sum of the window just before >> 9 (0 when its last
// window was not the one just before), and the window sum begins again.
//
// The parts the guard knows: a list of at most PARTS_MOST pointers, a part's place in it taken at its first add (a sub
// on a part never added does nothing); a part its unit cleared and uses again keeps its place. A part past the list's
// room is not guarded, and said once by the frame.
//
// The sound's thread (op1f_guard_add, op1f_guard_sub): no line, no mask, no call (every helper there is inlined), no
// division (shifts). The display thread (op1f_guard_frame, from the measuring unit's frame once a frame): a line for
// each trip since its last look, and what each slot held of the blocks over to the red box (op1f_lost_cycles: a slot
// that held at least HELD_LEAST, 2 % of a block, and 0 for one told before that now held less), read by
// the trips' count as a sequence word: the sound's thread writes a trip and its snapshot before it counts it, and runs
// to its end before the display thread goes on, so a record read while the count stood still is whole.
//
// Base 77, the moment kept for PERFS's WHAT HAPPENED. On each over block the guard adds the unit's own rows of that
// block (the measuring unit's split, op1f_usage_rows: engine, effect, master effect, tape) to its window sums, beside
// the parts' over_sum; at a trip it copies into the trip's record their means, the blocks' mean whole, the sound in
// play, the part's place, every pack's parts' sum and the OP1F_GUARD_MOMENT_PACKS slots that held the most (the part's
// own among them). A part's place is taken at its first call of each block (W_PLACE). A part's heaviest call since its
// first add or its last go (W_BIG, with its level, block and place then): a call past SLOW_LEAST, the lowest of the
// units' one-call limits, asks the measuring unit for that block's whole (op1f_usage_watch). The display thread reads
// them for the measuring unit's events (op1f_guard_moment, op1f_guard_slow).
// Compiled for the PC with OP1F_HOST and OP1F_GUARD_UNIT defined by tools/tests/host/guard_test.cpp, which stands in for
// the audio handler's counters, the cards, the log and the red box: tools/tests/test_b76_guard.py.

#include "build_r6e_card.h"
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H                            // so that build_r3_base.h brings what the base's units share and not level 5's words again
#endif
#include "build_r3_base.h"                              // OP1F_SLOTS_MOST, op1f_cards_2
#include "build_b70_lost.h"                             // op1f_lost_cycles
#include "build_b75_usage_add.h"                        // op1f_usage_audio: the audio handler's busy cycles and count of blocks
#include "build_b76_guard.h"

typedef unsigned int u32;

static const u32 SLOTS = OP1F_SLOTS_MOST;
static const u32 PARTS_MOST = 128;                      // the parts the guard knows
static const u32 WINDOW_SHIFT = 9;                      // a window: 512 blocks
static const u32 OVER_TRIP = 8, OVER_SHIFT = 3;         // eight blocks over trip it; a mean of eight by a shift
static const u32 GROWN_LEAST = 2000;                    // a growth of 2,000 cycles a block or less is no growth
static const u32 TRIPS = 8;                             // the trips kept for the frame (a power of two)
static const u32 NOT_GUARDED = 0xffffffffu;             // a part's mark: past the list's room
static const u32 BELOW_ZERO = 0x7fffffffu;              // a block's sum above this: a taking-off whose add did not come
static const u32 MOMENT_PACKS = OP1F_GUARD_MOMENT_PACKS; // base 77: the packs a trip's moment keeps
static const u32 UNIT_ROWS = OP1F_USAGE_UNIT_ROWS;      // base 77: the unit's own rows of the measuring unit's split
// Base 77: the lowest of the units' one-call limits (an engine's render, a stage's, an effect's or a wave's call).
static const u32 SLOW_LEAST = (u32)OP1F_ENGINE_OFF < (u32)OP1F_STAGE_CYCLES_OFF ? (u32)OP1F_ENGINE_OFF : (u32)OP1F_STAGE_CYCLES_OFF;
enum { LINE = 260, NAME = 16 };
static const char LOG_FILE[] = "../src/main/op1f_guard.cpp";

// A sound block's period on the unit, in cycles: 64 frames at 44.1 kHz at 400 MHz (module/build_b75_usage.cpp's).
static const u32 BLOCK_CYCLES = (u32)(400000000ull * 64u / 44100u);
static_assert(BLOCK_CYCLES == 580498u, "a block is 580,498 cycles");
static const u32 GUARD_LINE = BLOCK_CYCLES * 9u / 10u;
static_assert(GUARD_LINE == 522448u, "the guard's line is 90 % of a block: 522,448 cycles");
// The least a slot's parts held of the blocks over, a block, for the red box to be told: 2 % of a block, rounded up.
static const u32 HELD_LEAST = (BLOCK_CYCLES * 2u + 99u) / 100u;
static_assert(HELD_LEAST == 11610u, "2 % of a block: 11,610 cycles");

// A part's words (Op1fGuardPart::words), all 0 for a part never seen.
enum {
    W_MARK = 0,             // its place in the list + 1, NOT_GUARDED past the room; kept by op1f_guard_rearm
    W_BLOCK = 1,            // the count at its last call: its last block
    W_SUM = 2,              // its cycles in that block so far (below 0 between a taking-off and the add around it)
    W_WINDOW = 3,           // the window of its last block
    W_WINDOW_SUM = 4,       // its cycles in that window's blocks before its last
    W_LEVEL = 5,            // its mean cycles a block in the window before
    W_OVER = 6,             // its cycles in the blocks over of the guard's window, since the last trip
    W_PLACE = 7,            // base 77: its place + 1 at its first call of its last block
    W_BIG = 8,              // base 77: its heaviest call since its first add or its last go
    W_BIG_LEVEL = 9,        //          its level then
    W_BIG_BLOCK = 10,       //          the count then
    W_BIG_PLACE = 11        //          its place + 1 then
};
static_assert((u32)W_BIG_PLACE < (u32)OP1F_GUARD_WORDS, "a part's words");

#ifdef OP1F_HOST
#define BARRIER() ((void)0)
#else
#define BARRIER() asm volatile("" : : : "memory")
#endif

struct Trip {
    u32 slot, tripped, from, most;
    u32 total, live, place;                            // base 77: the moment (Op1fGuardMoment)
    u32 unit[UNIT_ROWS], packs, count;
    u32 top_slot[MOMENT_PACKS], top_held[MOMENT_PACKS];
};

static struct {
    u32 looked;                                        // the guard looked once: count_at and busy_at hold
    u32 count_at, busy_at;                             // the audio handler's count and busy cycles at its last look
    u32 window;                                        // the window of the over blocks counted
    u32 over;                                          // over blocks in it since it began or since the last trip
    u32 most;                                          // the longest of them
    u32 time;                                          // their cycles together (held at the top)
    u32 unit_over[UNIT_ROWS];                          // base 77: the unit's rows in them together
    u32 over_live;                                     // base 77: the sound in play in the last of them
    u32 parts;                                         // the parts in the list
    Op1fGuardPart* list[PARTS_MOST];
    volatile u32 refused;                              // the slot + 1 of the first part refused a place, 0 for none
    volatile u32 trips;                                // trips made: the sequence word of `trip` and `held`
    volatile Trip trip[TRIPS];                         // trip n at n & (TRIPS - 1)
    volatile u32 held[SLOTS];                          // the last trip's: each slot's parts' means in the blocks over
    volatile u32 owns;                                 // eighth over blocks the unit's own sound ran over alone: the
    volatile u32 own_mean, own_packs;                  // sequence word of the last one's mean block and packs' parts
} guard;

static struct {
    u32 trips;                                         // the trips said
    u32 held;                                          // the trips' count of the snapshot told
    u32 refused;                                       // the refused part said
    u32 owns;                                          // the own-sound count said
    u32 own_said, own_at;                              // its line said once; the clock's ms at the last
    Op1fSlotSet told;                                  // the slots the red box was told a figure above 0 for
    u32 copy[SLOTS];                                   // the snapshot read
    u32 moment;                                        // base 77: the trip after the last moment given
} said;

static const u32 OWN_QUIET_MS = 10000;                 // the own-sound line at most once in ten seconds

// ---------------------------------------------------------------- the sound's thread

// A part's block sum as it counts: a sum below 0 as 0.
static inline __attribute__((always_inline)) u32 block_sum(const Op1fGuardPart* p) {
    u32 sum = p->words[W_SUM];
    return sum > BELOW_ZERO ? 0u : sum;
}

// The count of over blocks, their longest and every part's over_sum begun again.
static inline __attribute__((always_inline)) void over_cleared() {
    u32 n = guard.parts;
    for (u32 k = 0; k < n; ++k) guard.list[k]->words[W_OVER] = 0;
    for (u32 r = 0; r < UNIT_ROWS; ++r) guard.unit_over[r] = 0;
    guard.over = 0;
    guard.most = 0;
    guard.time = 0;
}

// Base 77: the trip's moment, copied: the means of the blocks over, and the packs that held the most of them, the
// heaviest first, the part's own pack among them (in the last place when it is not one of the heaviest).
static inline __attribute__((always_inline)) void moment_kept(volatile Trip* at, const Op1fGuardPart* gone, u32 mean_block, u32 packs) {
    at->total = mean_block;
    at->live = guard.over_live;
    at->place = gone->words[W_PLACE];
    for (u32 r = 0; r < UNIT_ROWS; ++r) at->unit[r] = guard.unit_over[r] >> OVER_SHIFT;
    at->packs = packs;
    u32 count = 0, own = 0;
    for (u32 s = 0; s < SLOTS; ++s) {
        u32 h = guard.held[s];
        if (h == 0 || (count == MOMENT_PACKS && h <= at->top_held[MOMENT_PACKS - 1u])) continue;
        u32 j = count < MOMENT_PACKS ? count++ : MOMENT_PACKS - 1u;
        while (j > 0 && at->top_held[j - 1u] < h) {
            at->top_held[j] = at->top_held[j - 1u];
            at->top_slot[j] = at->top_slot[j - 1u];
            --j;
        }
        at->top_held[j] = h;
        at->top_slot[j] = s;
    }
    for (u32 j = 0; j < count; ++j)
        if (at->top_slot[j] == gone->slot) own = 1;
    if (!own && gone->slot < SLOTS) {
        u32 j = count < MOMENT_PACKS ? count++ : MOMENT_PACKS - 1u;
        at->top_slot[j] = gone->slot;
        at->top_held[j] = guard.held[gone->slot];
    }
    at->count = count;
}

// The eighth over block: the part to go, marked; the trip and the snapshot kept for the frame, then counted. When the
// mean block less every part's mean in those blocks is still over the line, the unit's own sound ran over alone:
// switching packs off cannot help, no part goes, and that is counted for the frame instead. A candidate added to
// `block`, the eighth itself: a part already silent (its unit switched it off for a call past its limit) is none.
static inline __attribute__((always_inline)) void tripping(u32 block) {
    u32 n = guard.parts;
    u32 packs = 0;
    for (u32 k = 0; k < n; ++k) packs += guard.list[k]->words[W_OVER] >> OVER_SHIFT;
    u32 mean_block = guard.time >> OVER_SHIFT;
    if (mean_block > packs && mean_block - packs > GUARD_LINE) {
        u32 o = guard.owns;
        guard.own_mean = mean_block;
        guard.own_packs = packs;
        guard.owns = o + 1u;                           // counted last: the frame's reads of the two above are whole
        over_cleared();
        return;
    }
    Op1fGuardPart* grew = 0;
    Op1fGuardPart* heaviest = 0;
    u32 grew_by = 0, heaviest_sum = 0;
    for (u32 k = 0; k < n; ++k) {
        Op1fGuardPart* p = guard.list[k];
        u32 over = p->words[W_OVER];
        if (p->tripped != 0 || over == 0 || p->words[W_BLOCK] != block) continue;
        u32 mean = over >> OVER_SHIFT, level = p->words[W_LEVEL];
        u32 least = (level >> 3) > GROWN_LEAST ? level >> 3 : GROWN_LEAST;
        if (mean > level && mean - level > least && mean - level > grew_by) {
            grew = p;
            grew_by = mean - level;
        }
        if (over > heaviest_sum) {
            heaviest = p;
            heaviest_sum = over;
        }
    }
    Op1fGuardPart* gone = grew != 0 ? grew : heaviest;
    if (gone != 0) {
        u32 mean = gone->words[W_OVER] >> OVER_SHIFT;
        u32 tripped = mean != 0 ? mean : 1u;
        u32 from = gone->words[W_LEVEL];
        for (u32 s = 0; s < SLOTS; ++s) guard.held[s] = 0;
        for (u32 k = 0; k < n; ++k) {
            const Op1fGuardPart* p = guard.list[k];
            if (p->slot < SLOTS) guard.held[p->slot] += p->words[W_OVER] >> OVER_SHIFT;
        }
        u32 t = guard.trips;
        volatile Trip* at = &guard.trip[t & (TRIPS - 1u)];
        at->slot = gone->slot;
        at->tripped = tripped;
        at->from = from;
        at->most = guard.most;
        moment_kept(at, gone, mean_block, packs);      // base 77
        gone->from = from;
        gone->tripped = tripped;
        guard.trips = t + 1u;                          // counted last: the frame's reads of the two above are whole
    }
    over_cleared();
}

// The block `block` took `took` cycles: judged.
static inline __attribute__((always_inline)) void judged(u32 block, u32 took) {
    if (took <= GUARD_LINE) return;
    u32 window = block >> WINDOW_SHIFT;
    if (window != guard.window) {
        guard.window = window;
        over_cleared();
    }
    u32 n = guard.parts;
    for (u32 k = 0; k < n; ++k) {
        Op1fGuardPart* p = guard.list[k];
        if (p->words[W_BLOCK] == block) p->words[W_OVER] += block_sum(p);
    }
    const Op1fUsageRows* rows = &op1f_usage_rows[block & 1u];                        // base 77: the unit's rows of that
    if (rows->block == block) {                                                     // block, as the measuring unit split it
        for (u32 r = 0; r < UNIT_ROWS; ++r) guard.unit_over[r] += rows->row[r];
        guard.over_live = rows->live;
    }
    if (took > guard.most) guard.most = took;
    guard.time = guard.time + took < took ? 0xffffffffu : guard.time + took;
    if (++guard.over >= OVER_TRIP) tripping(block);
}

// A part's first add: its place in the list (the one it had, should its unit have cleared it), its mark; NOT_GUARDED
// past the room.
static inline __attribute__((always_inline)) u32 enrolled(Op1fGuardPart* part) {
    u32 n = guard.parts, k = 0;
    while (k < n && guard.list[k] != part) ++k;
    if (k == n) {
        if (n >= PARTS_MOST) {
            if (guard.refused == 0) guard.refused = (part->slot < SLOTS ? part->slot : SLOTS) + 1u;
            part->words[W_MARK] = NOT_GUARDED;
            return NOT_GUARDED;
        }
        guard.list[n] = part;
        guard.parts = n + 1u;
    }
    part->words[W_MARK] = k + 1u;
    return k + 1u;
}

// Base 77: a part's place now, in the block whose count is `count` (module/build_b75_usage_add.h's words): inside an
// extra's render, before the live render (the master's), inside it (the sound in play: ENGINE stands for both its rows)
// or after it.
static inline __attribute__((always_inline)) u32 place_now(u32 count) {
    u32 extra = op1f_usage_extra_now;
    if (extra != 0) return (u32)OP1F_USAGE_AT_EXTRA + ((extra - 1u) & 15u);
    u32 word = op1f_usage_phase;
    u32 phase = ((word ^ (count << 2)) >> 2) == 0 ? (word & 3u) : (u32)OP1F_USAGE_PHASE_BEFORE;
    return phase == (u32)OP1F_USAGE_PHASE_BEFORE ? (u32)OP1F_USAGE_AT_MASTER
         : phase == (u32)OP1F_USAGE_PHASE_LIVE ? (u32)OP1F_USAGE_AT_ENGINE : (u32)OP1F_USAGE_AT_AFTER;
}

// Base 77: a part's heaviest call so far, with its level, block and place; past SLOW_LEAST the measuring unit is asked
// for that block's whole.
static inline __attribute__((always_inline)) void big_kept(u32* w, u32 took, u32 count) {
    w[W_BIG] = took;
    w[W_BIG_LEVEL] = w[W_LEVEL];
    w[W_BIG_BLOCK] = count;
    w[W_BIG_PLACE] = w[W_PLACE];
    if (took > SLOW_LEAST) {
        op1f_usage_watch[1] = 0;
        op1f_usage_watch[0] = count + 1u;
    }
}

// The guard's look, then the part's own fold and its add (`adding`) or its taking-off.
static inline __attribute__((always_inline)) void step(Op1fGuardPart* part, u32 took, u32 adding) {
    u32 count = op1f_usage_audio[OP1F_AUDIO_COUNT];
    if (count != guard.count_at) {
        u32 busy = op1f_usage_audio[OP1F_AUDIO_BUSY];
        if (guard.looked && count - guard.count_at == 1u) judged(guard.count_at, busy - guard.busy_at);
        guard.count_at = count;
        guard.busy_at = busy;
        guard.looked = 1;
    }
    u32 mark = part->words[W_MARK];
    if (mark == 0) {
        if (!adding) return;
        mark = enrolled(part);
    }
    if (mark == NOT_GUARDED) return;
    u32* w = part->words;
    if (w[W_BLOCK] != count) {
        u32 window_sum = w[W_WINDOW_SUM] + block_sum(part);
        u32 window = count >> WINDOW_SHIFT;
        if (w[W_WINDOW] != window) {
            w[W_LEVEL] = w[W_WINDOW] + 1u == window ? window_sum >> WINDOW_SHIFT : 0u;
            window_sum = 0;
            w[W_WINDOW] = window;
        }
        w[W_WINDOW_SUM] = window_sum;
        w[W_BLOCK] = count;
        w[W_SUM] = 0;
        w[W_PLACE] = place_now(count) + 1u;             // base 77
    }
    if (adding) {
        w[W_SUM] += took;
        if (took > w[W_BIG]) big_kept(w, took, count);  // base 77: one compare
    } else {
        w[W_SUM] -= took;
    }
}

extern "C" void op1f_guard_add(Op1fGuardPart* part, unsigned took) { step(part, took, 1u); }

extern "C" void op1f_guard_sub(Op1fGuardPart* part, unsigned took) { step(part, took, 0u); }

// Another go: its measures begun anew, its place kept; `tripped` cleared last, so that a trip that comes between finds
// it still tripped and does not choose it.
extern "C" void op1f_guard_rearm(Op1fGuardPart* part) {
    for (u32 k = 1; k < (u32)OP1F_GUARD_WORDS; ++k) part->words[k] = 0;
    part->from = 0;
    BARRIER();
    part->tripped = 0;
}

// ---------------------------------------------------------------- the display thread

struct Writer {
    char* at;
    char* end;                                         // the last byte, kept for the 0
};

static void put(Writer* w, const char* text) {
    while (*text && w->at < w->end) *w->at++ = *text++;
    *w->at = 0;
}

static void put_name(Writer* w, const char* name) {
    for (u32 k = 0; k < (u32)NAME && name[k] && w->at < w->end; ++k) *w->at++ = name[k];
    *w->at = 0;
}

static void put_u32(Writer* w, u32 v) {
    static const u32 TENS[10] = { 1000000000u, 100000000u, 10000000u, 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u };
    char digits[11];
    u32 n = 0, begun = 0;
    for (u32 t = 0; t < 10u; ++t) {
        u32 d = 0;
        while (v >= TENS[t]) {
            v -= TENS[t];
            ++d;
        }
        if (d != 0 || begun || t == 9u) {
            digits[n++] = (char)('0' + d);
            begun = 1;
        }
    }
    digits[n] = 0;
    put(w, digits);
}

// The card's name, where the base uses the card of the slot (as the measuring unit names it), else "?". The red box
// keeps the pointer: the card's own name, or this unit's "?".
static const char* name_of(u32 slot) {
    static const char UNKNOWN[] = "?";
    if (slot < SLOTS && op1f_cards_verdict(slot) == 0) {
        const Op1fCard* card = op1f_cards_2.slots[slot].card;
        if (card != 0) return card->name;
    }
    return UNKNOWN;
}

static void say_trip(u32 slot, u32 tripped, u32 from, u32 most) {
    char line[LINE];
    Writer w = { line, line + LINE - 1 };
    put(&w, "guard: the sound ran past 90% of its block eight times in a window (the most ");
    put_u32(&w, most);
    put(&w, " cycles of ");
    put_u32(&w, BLOCK_CYCLES);
    put(&w, "): a part of '");
    put_name(&w, name_of(slot));
    put(&w, "' switched off, ");
    put_u32(&w, tripped);
    put(&w, " cycles a block in those blocks, ");
    put_u32(&w, from);
    put(&w, " before");
    op1f_log(2, LOG_FILE, 1, "%s", line);
}

static void say_refused(u32 slot) {
    char line[LINE];
    Writer w = { line, line + LINE - 1 };
    put(&w, "guard: a part of '");
    put_name(&w, name_of(slot));
    put(&w, "' is not guarded: the guard knows ");
    put_u32(&w, PARTS_MOST);
    put(&w, " parts at most");
    op1f_log(2, LOG_FILE, 2, "%s", line);
}

static void say_own(u32 mean_block, u32 packs) {
    char line[LINE];
    Writer w = { line, line + LINE - 1 };
    put(&w, "guard: the unit's own sound ran past 90% of its block eight times (");
    put_u32(&w, mean_block);
    put(&w, " cycles a block, the packs' parts ");
    put_u32(&w, packs);
    put(&w, " of them): no pack part switched off");
    op1f_log(2, LOG_FILE, 3, "%s", line);
}

// The unit's own sound over alone since the last look: its line with the last one's figures, read while the count
// stood still, the first at once and then at most once in OWN_QUIET_MS by the clock; those between are said by the next.
static void tell_own() {
    u32 seq = guard.owns;
    if (seq == said.owns) return;
    u32 now = op1f_ms();
    if (said.own_said && now - said.own_at < OWN_QUIET_MS) return;
    BARRIER();
    u32 mean_block = guard.own_mean, packs = guard.own_packs;
    BARRIER();
    if (guard.owns != seq) return;                     // the sound's thread came in: at the next frame
    said.owns = seq;
    said.own_said = 1;
    said.own_at = now;
    say_own(mean_block, packs);
}

// The last trip's snapshot, read while the trips' count stood still, to the red box: the cycles a block in the blocks
// over of each slot that held at least HELD_LEAST (so that MOST HELD BY names no pack that took a crumb), and 0 for a
// slot told before that held less this time. A read the sound's thread came into is taken again once, else at the
// next frame.
static void tell_held() {
    for (u32 tries = 0; tries < 2u; ++tries) {
        u32 seq = guard.trips;
        BARRIER();
        for (u32 s = 0; s < SLOTS; ++s) said.copy[s] = guard.held[s];
        BARRIER();
        if (guard.trips != seq) continue;
        said.held = seq;
        op1f_cards_lists();
        u32 count = op1f_cards_2.count > SLOTS ? SLOTS : op1f_cards_2.count;
        for (u32 s = 0; s < count; ++s) {
            if (said.copy[s] >= HELD_LEAST) {
                op1f_lost_cycles(s, name_of(s), said.copy[s]);
                op1f_slot_set(&said.told, s);
            } else if (op1f_slot_test(&said.told, s)) {                             // told before, less now: no
                op1f_lost_cycles(s, name_of(s), 0);                                 // figure of an earlier trip left
                op1f_slot_clear(&said.told, s);
            }
        }
        return;
    }
}

// Once a frame, on the display thread: the refused part's line, once; a line for each trip since the last look (the
// oldest first; a trip written over before its line was read is not said); the last trip's snapshot to the red box;
// the unit's own sound over alone.
extern "C" void op1f_guard_frame() {
    u32 refused = guard.refused;
    if (refused != 0 && !said.refused) {
        said.refused = 1;
        say_refused(refused - 1u);
    }
    u32 made = guard.trips;
    if (made - said.trips > TRIPS) said.trips = made - TRIPS;
    while (said.trips != made) {
        u32 k = said.trips++;
        volatile Trip* t = &guard.trip[k & (TRIPS - 1u)];
        u32 slot = t->slot, tripped = t->tripped, from = t->from, most = t->most;
        BARRIER();
        if (guard.trips - k > TRIPS) continue;         // written over while it was read
        say_trip(slot, tripped, from, most);
    }
    if (said.held != made) tell_held();
    tell_own();
}

// Base 77: the moment of a trip that switched off a part of `slot`'s pack, for the measuring unit's events: the oldest
// trip of that slot after the last one given (the units say their lines in the order of the trips), else its newest
// still kept; read while the trips' count stood still (a record written over while read is taken again once).
extern "C" unsigned op1f_guard_moment(unsigned slot, Op1fGuardMoment* out) {
    for (u32 tries = 0; tries < 2u; ++tries) {
        u32 made = guard.trips;
        u32 back = made < TRIPS ? made : TRIPS;
        u32 first = made - back;
        u32 from = made - said.moment <= back ? said.moment : first;
        u32 found = 0, at = 0;
        for (u32 k = from; k != made && !found; ++k)
            if (guard.trip[k & (TRIPS - 1u)].slot == slot) found = 1, at = k;
        for (u32 k = made; k != first && !found;) {
            --k;
            if (guard.trip[k & (TRIPS - 1u)].slot == slot) found = 1, at = k;
        }
        if (!found) return 0;
        volatile Trip* t = &guard.trip[at & (TRIPS - 1u)];
        out->live = t->live;
        out->place = t->place;
        out->total = t->total;
        out->from = t->from;
        out->to = t->tripped;
        for (u32 r = 0; r < UNIT_ROWS && r < 4u; ++r) out->unit[r] = t->unit[r];
        out->packs = t->packs;
        u32 count = t->count < MOMENT_PACKS ? t->count : MOMENT_PACKS;
        for (u32 j = 0; j < count; ++j) {
            out->slot[j] = t->top_slot[j];
            out->held[j] = t->top_held[j];
        }
        out->count = count;
        BARRIER();
        if (guard.trips - at > TRIPS) continue;        // written over while it was read
        if (at + 1u > said.moment) said.moment = at + 1u;
        return 1;
    }
    return 0;
}

// Base 77: the newest call past `least` of a part of `slot`'s pack (a part its unit switched off for it is called no
// more, so its words stand still): that call, the part's level before it, the whole of its block when the measuring
// unit measured it for the guard's watch (read while the watch stood still), its place.
extern "C" unsigned op1f_guard_slow(unsigned slot, unsigned least, Op1fGuardSlow* out) {
    const Op1fGuardPart* best = 0;
    u32 n = guard.parts;
    for (u32 k = 0; k < n; ++k) {
        const Op1fGuardPart* p = guard.list[k];
        if (p->slot != slot || p->words[W_BIG] <= least) continue;
        if (best == 0 || (int)(p->words[W_BIG_BLOCK] - best->words[W_BIG_BLOCK]) > 0) best = p;
    }
    if (best == 0) return 0;
    out->took = best->words[W_BIG];
    out->from = best->words[W_BIG_LEVEL];
    out->place = best->words[W_BIG_PLACE];
    u32 watched = op1f_usage_watch[0];
    BARRIER();
    u32 whole = op1f_usage_watch[1];
    BARRIER();
    out->whole = op1f_usage_watch[0] == watched && watched == best->words[W_BIG_BLOCK] + 1u ? whole : 0u;
    return 1;
}
