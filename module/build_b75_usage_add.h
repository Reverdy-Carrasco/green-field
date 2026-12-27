// Base 75: the measuring unit's add (module/build_b75_usage.cpp), for the units that time a pack's call on the sound's
// thread (stages, effects, engines, drum voices, LFO waves). Nothing here is a pack's to call. Taken in after one of
// the base's card headers, which names OP1F_NAMED.
//
// Each card slot keeps the running total of its pack's cycles on the sound's thread (`cycles`, which only grows and
// wraps), and its heaviest sound block: `block` is the audio handler's count of blocks at its last add (op1f_audio's
// count, which module/m2_measure.s adds 1 to after each block, so that it stands still within one), `sum` that block's
// cycles of all its parts so far, `most` the heaviest block's sum since the measuring unit last read it. The add, a
// call after the cycle count each unit already takes: the count's load, a compare with the slot's block, and in the
// slot's first call of a block a compare and three stores more (the block before folded into `most`), then the two
// adds. The measuring unit reads and clears `most` and `sum` on the display thread, masked.

#ifndef OP1F_BUILD_B75_USAGE_ADD_H
#define OP1F_BUILD_B75_USAGE_ADD_H

struct Op1fUsageSound { unsigned cycles, block, sum, most; };
enum { OP1F_AUDIO_BUSY = 0, OP1F_AUDIO_COUNT = 1, OP1F_AUDIO_PEAK = 2 };   // module/m2_measure.s's three words

extern "C" Op1fUsageSound op1f_usage_sound[] OP1F_NAMED("op1f_usage_sound");
// op1f_audio by a name of its own: the units that take this in name it with their own types.
extern "C" volatile unsigned op1f_usage_audio[3] OP1F_NAMED("op1f_audio");

// A slot's first call in a block: the block before folded into its heaviest.
static inline Op1fUsageSound* op1f_usage_at(unsigned slot) {
    Op1fUsageSound* u = &op1f_usage_sound[slot];
    unsigned block = op1f_usage_audio[OP1F_AUDIO_COUNT];
    if (u->block != block) {
        if (u->sum > u->most) u->most = u->sum;
        u->block = block;
        u->sum = 0;
    }
    return u;
}

// Base 77: the same call by its place in the block, for PERFS's stack (module/build_b75_usage.cpp). A part is a pack's
// slot, the kind of the unit that times it and its place: inside an extra sound's render (op1f_extra_now not 0), inside
// the live render (an engine or a drum engine in the ENGINE row, an effect or a stage in the FX AND LFO row), or before
// or after it (the master's parts: a pack's master effect, a stage at the master). Module/build_b59_extra.cpp
// writes the phase word around the live render, (count << 2) | phase, so that a word of another block reads as "before
// the live render". An LFO's wave inside the live render goes to the row whose duration word began later in this block
// (the start words our code reads at OP1F_USAGE_RECORDS for the two rows). The kind comes
// from the unit's own source name (__BASE_FILE__), so that the five units take this header in unchanged. Up to
// OP1F_USAGE_PARTS parts; a part past them counts in its pack's total alone. The measuring unit frees, on the display
// thread and masked, a part that ran in no block of a period. Each part keeps its heaviest block and its second
// heaviest since the measuring unit last read them (`most`, `second`): FREE counts the second, so that one stray heavy
// block (a sound built when the owner switches sounds) does not hold the room back for a period.
enum { OP1F_USAGE_PARTS = 16 };
enum { OP1F_USAGE_KIND_NONE = 0, OP1F_USAGE_KIND_STAGE = 1, OP1F_USAGE_KIND_EFFECT = 2, OP1F_USAGE_KIND_ENGINE = 3, OP1F_USAGE_KIND_DRUM = 4,
       OP1F_USAGE_KIND_LFO = 5 };
enum { OP1F_USAGE_PHASE_BEFORE = 0, OP1F_USAGE_PHASE_LIVE = 1, OP1F_USAGE_PHASE_AFTER = 2 };
// A part's place: OP1F_USAGE_AT_EXTRA + the extra's sound (0 to 15) inside an extra's render.
enum { OP1F_USAGE_AT_MASTER = 0, OP1F_USAGE_AT_MASTER_FX = 1, OP1F_USAGE_AT_ENGINE = 2, OP1F_USAGE_AT_EFFECT = 3,
       OP1F_USAGE_AT_AFTER = 4, OP1F_USAGE_AT_EXTRA = 5 };
struct Op1fUsagePart { unsigned key, cycles, block, sum, most, second; };   // key: slot | place << 8 | kind << 16 | 1 << 31
extern "C" Op1fUsagePart op1f_usage_parts[OP1F_USAGE_PARTS] OP1F_NAMED("op1f_usage_parts");
extern "C" volatile unsigned op1f_usage_phase OP1F_NAMED("op1f_usage_phase");
#ifdef OP1F_HOST
extern "C" volatile unsigned op1f_usage_extra_now;      // the PC's tests set it
#else
extern "C" const volatile unsigned op1f_usage_extra_now OP1F_NAMED("op1f_extra_now");   // module/build_b59_extra.cpp
#endif
// The words our code reads for the unit's own rows: at OP1F_USAGE_RECORDS + n x OP1F_USAGE_RECORD a start word, and
// RECORD_LAST bytes on (module/build_b75_usage.cpp) a duration in cycles; n = 3 the ENGINE row, 5 FX AND LFO.
static const unsigned OP1F_USAGE_RECORDS = 0x0801b240u, OP1F_USAGE_RECORD = 0x2cu;
#ifdef OP1F_HOST
extern "C" unsigned mock_record_start[2];               // the start words for n = 3 and 5, for the PC
#define OP1F_USAGE_STARTED(n) (mock_record_start[(n) == 3u ? 0 : 1])
#else
#define OP1F_USAGE_STARTED(n) (*(volatile unsigned*)(OP1F_USAGE_RECORDS + (n) * OP1F_USAGE_RECORD))
#endif

#ifdef __BASE_FILE__
#define OP1F_USAGE_FILE __BASE_FILE__
#else
#define OP1F_USAGE_FILE ""                              // a compiler without it (the PC's tests): kind 0
#endif
constexpr bool op1f_usage_starts(const char* s, const char* w) { return *w == 0 || (*s == *w && op1f_usage_starts(s + 1, w + 1)); }
constexpr bool op1f_usage_has(const char* s, const char* w) { return op1f_usage_starts(s, w) || (*s != 0 && op1f_usage_has(s + 1, w)); }
constexpr unsigned op1f_usage_kind(const char* f) {
    return op1f_usage_has(f, "build_r5_stages") ? (unsigned)OP1F_USAGE_KIND_STAGE
         : op1f_usage_has(f, "build_r6d_effects") ? (unsigned)OP1F_USAGE_KIND_EFFECT
         : op1f_usage_has(f, "build_r6d_engines") ? (unsigned)OP1F_USAGE_KIND_ENGINE
         : op1f_usage_has(f, "build_b63_drum_voices") ? (unsigned)OP1F_USAGE_KIND_DRUM
         : op1f_usage_has(f, "build_r11_lfos") ? (unsigned)OP1F_USAGE_KIND_LFO : (unsigned)OP1F_USAGE_KIND_NONE;
}

// The place of a call of `kind` now, in the block whose count is `count`.
static inline unsigned op1f_usage_place(unsigned kind, unsigned count) {
    unsigned extra = op1f_usage_extra_now;
    if (extra != 0) return (unsigned)OP1F_USAGE_AT_EXTRA + ((extra - 1u) & 15u);
    unsigned word = op1f_usage_phase;
    unsigned phase = ((word ^ (count << 2)) >> 2) == 0 ? (word & 3u) : (unsigned)OP1F_USAGE_PHASE_BEFORE;
    if (phase == (unsigned)OP1F_USAGE_PHASE_BEFORE)
        return kind == (unsigned)OP1F_USAGE_KIND_EFFECT ? (unsigned)OP1F_USAGE_AT_MASTER_FX : (unsigned)OP1F_USAGE_AT_MASTER;
    if (phase != (unsigned)OP1F_USAGE_PHASE_LIVE) return (unsigned)OP1F_USAGE_AT_AFTER;
    if (kind == (unsigned)OP1F_USAGE_KIND_ENGINE || kind == (unsigned)OP1F_USAGE_KIND_DRUM) return (unsigned)OP1F_USAGE_AT_ENGINE;
    if (kind == (unsigned)OP1F_USAGE_KIND_STAGE || kind == (unsigned)OP1F_USAGE_KIND_EFFECT) return (unsigned)OP1F_USAGE_AT_EFFECT;
    return (int)(OP1F_USAGE_STARTED(5u) - OP1F_USAGE_STARTED(3u)) > 0 ? (unsigned)OP1F_USAGE_AT_EFFECT
                                                                      : (unsigned)OP1F_USAGE_AT_ENGINE;
}

static inline void op1f_usage_part_add(unsigned slot, unsigned took, unsigned kind) {
    unsigned count = op1f_usage_audio[OP1F_AUDIO_COUNT];
    unsigned key = (slot & 0xffu) | op1f_usage_place(kind, count) << 8 | kind << 16 | 0x80000000u;
    Op1fUsagePart* p = op1f_usage_parts;
    Op1fUsagePart* spare = 0;
    for (unsigned k = 0; k < (unsigned)OP1F_USAGE_PARTS; ++k, ++p) {
        if (p->key == key) break;
        if (p->key == 0 && spare == 0) spare = p;
    }
    if (p == op1f_usage_parts + OP1F_USAGE_PARTS) {
        if (spare == 0) return;
        p = spare;
        p->key = key;
        p->block = count;
        p->sum = 0;
    }
    if (p->block != count) {
        unsigned sum = p->sum;
        if (sum <= 0x7fffffffu) {                       // the block before into the two heaviest: two compares
            if (sum > p->most) {
                p->second = p->most;
                p->most = sum;
            } else if (sum > p->second) {
                p->second = sum;
            }
        }
        p->block = count;
        p->sum = 0;
    }
    p->sum += took;
    p->cycles += took;
}

// Base 77, for the guard's moment (module/build_b76_guard.cpp), on the sound's thread: each block's unit rows as the
// measuring unit takes them after the live render (the live sound, then the engine's, the effect's, the master
// effect's and the tape's cycles, a pack's parts taken off), the last two blocks by the block's count & 1; and the
// whole of one block the guard watches (a call past a unit's one-call limit in it): [0] its count + 1 (0 for none),
// [1] its whole once the measuring unit knows it (0 before).
enum { OP1F_USAGE_UNIT_ROWS = 4 };
struct Op1fUsageRows { unsigned block, live, row[OP1F_USAGE_UNIT_ROWS]; };
extern "C" Op1fUsageRows op1f_usage_rows[2] OP1F_NAMED("op1f_usage_rows");
extern "C" volatile unsigned op1f_usage_watch[2] OP1F_NAMED("op1f_usage_watch");

static inline void op1f_usage_add(unsigned slot, unsigned took) {
    enum : unsigned { HERE = op1f_usage_kind(OP1F_USAGE_FILE) };
    Op1fUsageSound* u = op1f_usage_at(slot);
    u->sum += took;
    u->cycles += took;
    op1f_usage_part_add(slot, took, HERE);
}

// A call inside one of the slot's own, counted to another pack: taken off within the same block, before the add of the
// call around it (the block's sum may stand below 0 between the two).
static inline void op1f_usage_sub(unsigned slot, unsigned took) {
    enum : unsigned { HERE = op1f_usage_kind(OP1F_USAGE_FILE) };
    Op1fUsageSound* u = op1f_usage_at(slot);
    u->sum -= took;
    u->cycles -= took;
    op1f_usage_part_add(slot, 0u - took, HERE);
}

#endif
