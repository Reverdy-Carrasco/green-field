// Base 75: the measuring unit (see module/build_b75_usage.h). What each pack costs, measured while the unit runs.
//
// The counting is done where each pack's code is called, as running totals by the card's slot that only ever grow
// (and wrap, which a difference survives), each cycle to the one pack whose code ran: on the sound's thread, the
// cycles of each call of a stage (module/build_r5_stages.cpp), an effect (build_r6d_effects.cpp; a run inside a pack,
// op1f_rack_run, comes off the pack that ran it), an engine's voice render, an extra sound's render on that engine
// included (build_r6d_engines.cpp), a drum engine's render (build_b63_drum_voices.cpp) and an LFO layer's wave
// (build_r11_lfos.cpp), in op1f_usage_sound (module/build_b75_usage_add.h: the total and the heaviest block), one add
// a call after the cycle count each unit already takes; the
// cycles of every call through op1f_cards_call_in and _out but a `shown` (ticks, keys, runs, octaves, inputs, notes
// heard: build_r6d_cards.cpp), less the audio handler's cycles meanwhile (op1f_usage_audio[OP1F_AUDIO_BUSY]'s growth), in
// op1f_usage_calls, added in call_out's masked instant and taken off the nearest call around it on the same stack; and
// the microseconds of each card's frame, late and under functions less the audio's meanwhile, once a frame on the
// display thread, in op1f_usage_screen. The units' own counters and lines are as they were.
//
// Once a frame (op1f_usage_frame, from the measuring unit's frame function after the lost-place box) this unit takes
// base 70's reason for a pack that is off, and looks at the cycle counter; once PERIOD_CYCLES have gone by (four
// seconds) it takes each total's growth over the period: SOUND is the cycles on the sound's thread and of the calls
// per mille of the period's cycles, SCREEN the microseconds per mille of the period's. MEMORY is the pack's loaded
// size (its slot's end less its first) and the working memory it holds: its asks at the start (base 70's count) and
// the effect (runs inside packs too), engine and drum voice blocks its parts hold now (each unit's own answer). `off`
// is base 70's first reason; base 76: its earliest reason still standing, taken again at every frame, so that a pack
// whose parts are all back in runs again (off 0). The totals: the unit's whole load, the audio handler's cycles over the
// same period (op1f_usage_audio[OP1F_AUDIO_BUSY], module/build_r2_measure.cpp), the packs' sum, the bytes they hold, the
// spare memory's rest.
//
// Base 77, the events (op1f_usage_events, op1f_usage_event): base 70 hands on each ask lost and each part switched off
// that a unit tells (op1f_usage_lost, with the kind of that unit), from the start on; the newest OP1F_EVENTS are kept to
// the next start, a part back takes none away. Each holds its pack, kind, reason, the unit's seconds then, where the
// part ran (the guard's place: SYNTH n, DRUM, MASTER), and by reason: SOUND BUDGET FULL, the guard's moment
// (op1f_guard_moment: the blocks over's mean whole, the part's level before and in them, and the moment's split, the
// unit's own rows and the packs that held the most, per mille of a block, largest first, the part's pack among them);
// TOO SLOW, the one call (op1f_guard_slow: its block's whole, the part's level before, the call, and the pack's row,
// with THE REST of that block when its whole is known);
// NO MEMORY LEFT, the bytes the card's ask asked for, the bytes free then and the packs that held the most, in KB (its
// stage left aside for it, ITS MEMORY, the same as its pack's own event); the rest, nothing more.
//
// Base 88, the moment a sound's own: FREE and PEAK were the heaviest moment since the start, whichever sound played
// then, so a heavy synth held room back from a light drum until PERFS's red knob. Now each of the sixteen sounds keeps
// its own heaviest moment, the tape and the master effect, which run beside every sound, count at their heaviest beside
// any of them, and what a sound's moment held for an engine or an effect no longer on it is forgotten (setups, below).
// FREE is one figure, made with the stack: at each period's close, and between two once another sound came into play or
// other effects run, as soon as those are measured (op1f_usage_frame).
//
// Lines: one when a pack is seen off, with its reason; base 76: one when it is on again, after which a later off says
// its line again; one a period through a quiet gate of this unit's own with the three costliest packs and the totals,
// cut at 260 characters. Nothing is said from the sound's thread.
// Nothing is divided by a number that is not a power of two (the module links no runtime): shifts and subtractions.
// Compiled for the PC as it is, with OP1F_HOST defined, by tools/tests/host/usage_test.cpp, which stands in for the
// other units' answers and the cycle counter.

#include "build_r6e_card.h"
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H                            // so that build_r3_base.h brings what the base's units share and not level 5's words again
#endif
#include "build_r3_base.h"                              // OP1F_SLOTS_MOST, op1f_cards_2
#include "build_b70_lost.h"
#include "build_b75_usage.h"
#include "build_b59_extra_limits.h"                     // OP1F_EXTRAS
#include "build_b76_guard.h"                            // op1f_guard_frame
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"     // the gate's half for the power popup: this unit says its lines at its period alone
#endif
#include "build_q_quiet.h"
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

typedef unsigned int u32;
typedef unsigned short u16;

enum { SLOTS = OP1F_SLOTS_MOST, NAME = 16, HISTORY = OP1F_USAGE_HISTORY, SHOWN = 3, LINE = 260, CYCLES_PER_US = 400,
       WHOLE_MOST = 0x3fffff };
static const u32 PERIOD_CYCLES = 1600000000u;          // four seconds of the processor's 400,000,000 cycles a second
// Base 88: a row or a part begun anew (row_anew, parts_anew) is measured for this many blocks (a tenth of a second) before
// the stack is made, so that its new share is never read as nothing; a period's close waits for that, and for a change
// still to be forgotten (setups), a second and a half at most.
static const u32 ANEW_BLOCKS = 64;
static const u32 ANEW_CYCLES = 600000000u;
static const u32 START_PERIODS = 6u;                   // the start's first 24 seconds give no screen peak: packs read their
                                                       // files and draw their first screens well past the first period (on a
                                                       // unit of 48 packs, frames of 941 and 308 ms about 9 and 12 s in)
static const char LOG_FILE[] = "../src/main/op1f_usage.cpp";

// ---- the other units' answers (each on the display thread) ----

extern "C" unsigned op1f_lost_first(unsigned slot) OP1F_NAMED("op1f_lost_first");
extern "C" unsigned op1f_lost_bytes(unsigned slot) OP1F_NAMED("op1f_lost_bytes");
extern "C" unsigned op1f_pack_memory_bytes(unsigned slot) OP1F_NAMED("op1f_pack_memory_bytes");
extern "C" unsigned op1f_memory_spare_bytes() OP1F_NAMED("op1f_memory_spare_bytes");
extern "C" u32 op1f_stages_usage(u32 slot) OP1F_NAMED("op1f_stages_usage");
extern "C" u32 op1f_effects_usage(u32 slot, u32* bytes) OP1F_NAMED("op1f_effects_usage");
extern "C" u32 op1f_engines_usage(u32 slot, u32* bytes) OP1F_NAMED("op1f_engines_usage");
extern "C" u32 op1f_drums_usage(u32 slot, u32* bytes) OP1F_NAMED("op1f_drums_usage");
extern "C" u32 op1f_lfos_usage(u32 slot) OP1F_NAMED("op1f_lfos_usage");
// The audio handler's cycles so far and its count of blocks (op1f_audio, module/m2_measure.s; the measuring unit,
// module/build_r2_measure.cpp, keeps them), and the longest block that unit saw since this one last took it.
#include "build_b75_usage_add.h"
extern "C" u32 op1f_measure_block_most OP1F_NAMED("op1f_measure_block_most");
extern "C" void op1f_usage_frame() OP1F_NAMED("op1f_usage_frame");

// The cycle counter's 64 bits: CYCLES, then CYCLES2, which the read of CYCLES latched.
#ifdef OP1F_HOST
extern u32 mock_cycles, mock_cycles_high;
static inline u32 cycles_now(u32* high) {
    *high = mock_cycles_high;
    return mock_cycles;
}
#else
static inline u32 cycles_now(u32* high) {
    u32 c, h;
    asm volatile("%0 = CYCLES; %1 = CYCLES2;" : "=d"(c), "=d"(h) : : "memory");
    *high = h;
    return c;
}
#endif

// ---- the running totals, by card slot (see above) ----

Op1fUsageSound op1f_usage_sound[SLOTS];                // module/build_b75_usage_add.h
extern "C" volatile u32 op1f_usage_calls[SLOTS] OP1F_NAMED("op1f_usage_calls");
volatile u32 op1f_usage_calls[SLOTS];
extern "C" u32 op1f_usage_screen[SLOTS] OP1F_NAMED("op1f_usage_screen");
u32 op1f_usage_screen[SLOTS];
extern "C" volatile u32 op1f_usage_seq[SLOTS] OP1F_NAMED("op1f_usage_seq");
volatile u32 op1f_usage_seq[SLOTS];                    // the ticks each card's sequencer was given, a total that only grows (module/build_r6_seq.cpp)
extern "C" u32 op1f_usage_screen_most[SLOTS] OP1F_NAMED("op1f_usage_screen_most");
u32 op1f_usage_screen_most[SLOTS];                     // the heaviest frame's microseconds since the last read

#ifdef OP1F_HOST
#define MASK_OFF(mask) ((void)((mask) = 0))
#define MASK_ON(mask) ((void)(mask))
#else
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#endif

static Op1fUsage records[SLOTS];
static Op1fUsageAll all;

static struct {
    u32 started;                                       // the first frame was seen
    u32 began, began_high;                             // the cycles at the period's start, both words
    u32 busy_at;                                       // the audio handler's cycles at the period's start
    u32 frames;                                        // frames in the period so far
    u32 sound_at[SLOTS], calls_at[SLOTS], screen_at[SLOTS], seq_at[SLOTS];   // the totals at the period's start
    u32 off_said[SLOTS / 32];                          // a bit a slot: its pack's line `off` said
    u32 fresh;                                         // op1f_usage_new_peaks was called: the next period's figures are the peaks
    QuietGate gate;
} unit;

// ---------------------------------------------------------------- the arithmetic

// n / d by shifts and subtractions, d not 0.
static u32 divided(u32 n, u32 d) {
    u32 q = 0, r = 0;
    for (int bit = 31; bit >= 0; --bit) {
        r = (r << 1) | ((n >> bit) & 1u);
        if (r >= d) {
            r -= d;
            q |= 1u << bit;
        }
    }
    return q;
}

// `part` per mille of `whole`, rounded, at most 1000; 0 for no whole or no part, and at least 1 for any part, so that
// a pack that ran at all is not shown as free. Both are shifted down together until `part` x 1000 fits.
static u32 per_mille(u32 part, u32 whole) {
    if (whole == 0 || part == 0) return 0;
    if (part >= whole) return 1000;
    while (whole > (u32)WHOLE_MOST) {
        whole >>= 1;
        part >>= 1;
    }
    u32 share = divided(part * 1000u + (whole >> 1), whole);                       // part < whole <= WHOLE_MOST: no overflow
    return share == 0 ? 1u : share;
}

static u32 added(u32 a, u32 b) {
    u32 sum = a + b;
    return sum < a ? 0xffffffffu : sum;                                             // held at the top, never wrapped
}

// Microseconds as cycles, held at the top.
static u32 as_cycles(u32 us) { return us > 0xffffffffu / (u32)CYCLES_PER_US ? 0xffffffffu : us * (u32)CYCLES_PER_US; }

// A ring of the last HISTORY shares, the oldest first: one more at its end.
static void pushed(unsigned short* ring, u32 share) {
    for (u32 k = 0; k + 1u < (u32)HISTORY; ++k) ring[k] = ring[k + 1u];
    ring[HISTORY - 1] = (unsigned short)(share > 1000u ? 1000u : share);
}

// A sound block's period on the unit, in cycles: 64 frames at 44.1 kHz at 400 MHz (OP1F_EXTRA_BLOCK,
// module/build_b59_extra_limits.h, says the same).
static const u32 BLOCK_CYCLES = (u32)(400000000ull * 64u / 44100u);
static_assert(BLOCK_CYCLES == 580498u, "a block is 580,498 cycles");
enum { PEAK_MOST = 65535 };

// `part` per mille of `whole`, rounded, not held at 1000 but at PEAK_MOST: a block or a frame that took longer than
// its time shows above 1000. At least 1 for any part.
static u32 per_mille_over(u32 part, u32 whole) {
    if (whole == 0 || part == 0) return 0;
    if (part >= whole && part - whole >= whole) {                                   // twice its time or more: by whole times first
        u32 times = divided(part, whole);
        if (times >= (u32)PEAK_MOST / 1000u) return PEAK_MOST;
        return times * 1000u + per_mille(part - times * whole, whole);
    }
    if (part >= whole) return 1000u + per_mille(part - whole, whole);
    return per_mille(part, whole);
}

// A period's shares into a record: now, the averages over the period; the peaks, the heaviest block's and frame's
// (anew when `fresh`); the rings, of the averages.
static void taken(Op1fUsage* r, u32 sound, u32 screen, u32 sound_block, u32 screen_frame, u32 fresh) {
    r->sound_now = sound;
    r->screen_now = screen;
    if (fresh || sound_block > r->sound_peak) r->sound_peak = sound_block;
    if (fresh || screen_frame > r->screen_peak) r->screen_peak = screen_frame;
    pushed(r->sound_history, sound);
    pushed(r->screen_history, screen);
}

// What a pack costs, for the order of the lines: its two shares.
static u32 cost(const Op1fUsage* r) { return r->sound_now + r->screen_now; }

// ---------------------------------------------------------------- the lines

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

static const char* const WHY[OP1F_LOST_SLOW_PICK + 1] = { "", "the sound budget was full", "too many sound packs", "no memory left",
                                                         "its file is not in order", "too slow",                    // Base 85: back from PERFS, no restart
                                                         "its memory was refused", "too slow" };   // base 76: SLOW_PICK, back at a pick

// The slots of the SHOWN costliest records that cost anything, in `out`, the costliest first; how many.
static u32 costliest(u32 count, u32* out) {
    u32 n = 0;
    for (u32 i = 0; i < count; ++i) {
        u32 c = cost(&records[i]);
        if (c == 0) continue;
        u32 at = n;                                                                 // its place, from the end of those kept
        while (at > 0 && cost(&records[out[at - 1u]]) < c) {
            if (at < (u32)SHOWN) out[at] = out[at - 1u];
            --at;
        }
        if (at < (u32)SHOWN) out[at] = i;
        if (n < (u32)SHOWN) ++n;
    }
    return n;
}

static void say_period(u32 count) {
    u32 top[SHOWN];
    u32 shown = costliest(count, top);
    u32 off = 0;
    for (u32 i = 0; i < count; ++i)
        if (records[i].off != 0) ++off;
    u32 signature = quiet_mix(quiet_start(), count);                                // which packs it names, and which are off and why:
    for (u32 i = 0; i < count; ++i) {                                               // no measure (build_q_quiet.h)
        u32 named = 0;
        for (u32 k = 0; k < shown; ++k)
            if (top[k] == i) named = 1;
        if (named || records[i].off != 0) signature = quiet_mix(signature, i | named << 8 | (u32)records[i].off << 9);
    }
    if (!quiet_period(&unit.gate, signature, 0)) return;
    char line[LINE];
    Writer w = { line, line + LINE - 1 };
    put(&w, "usage: unit ");                                                        // the totals first: a cut takes the last pack's end
    put_u32(&w, all.sound_now);
    put(&w, "/");
    put_u32(&w, all.sound_peak);
    put(&w, " packs ");
    put_u32(&w, all.packs_now);
    put(&w, " held ");
    put_u32(&w, all.held);
    put(&w, " free ");
    put_u32(&w, all.free);
    put(&w, " off ");
    put_u32(&w, off);
    put(&w, " of ");
    put_u32(&w, count);
    for (u32 k = 0; k < shown; ++k) {
        const Op1fUsage* r = &records[top[k]];
        put(&w, "; '");
        put_name(&w, r->name);
        put(&w, "' sound ");
        put_u32(&w, r->sound_now);
        put(&w, "/");
        put_u32(&w, r->sound_peak);
        put(&w, " screen ");
        put_u32(&w, r->screen_now);
        put(&w, "/");
        put_u32(&w, r->screen_peak);
        put(&w, " memory ");
        put_u32(&w, added(r->itself, r->working));
    }
    op1f_log(3, LOG_FILE, 2, "%s", line);
}

// A pack seen off for the first time: its line, once.
static void say_off(u32 slot) {
    u32 bit = 1u << (slot & 31u);
    if (unit.off_said[slot >> 5] & bit) return;
    unit.off_said[slot >> 5] |= bit;
    u32 why = records[slot].off <= (u32)OP1F_LOST_SLOW_PICK ? records[slot].off : 0u;
    char line[LINE];
    Writer w = { line, line + LINE - 1 };
    put(&w, "usage: '");
    put_name(&w, records[slot].name);
    put(&w, "' is off: ");
    put(&w, WHY[why]);
    put(&w, " (");
    put_u32(&w, records[slot].off);
    put(&w, ")");
    op1f_log(3, LOG_FILE, 1, "%s", line);
}

// Base 76: a pack seen off whose parts are all back in: its line, once, and a later off says its own again.
static void say_on(u32 slot) {
    u32 bit = 1u << (slot & 31u);
    if (!(unit.off_said[slot >> 5] & bit)) return;
    unit.off_said[slot >> 5] &= ~bit;
    char line[LINE];
    Writer w = { line, line + LINE - 1 };
    put(&w, "usage: '");
    put_name(&w, records[slot].name);
    put(&w, "' is on again");
    op1f_log(3, LOG_FILE, 3, "%s", line);
}

// Base 76: `off` follows base 70's earliest reason still standing (op1f_lost_first): a pack off then back runs again.
// A reason that gives way to another says no line.
static void follow_off(u32 slot) {
    u32 why = op1f_lost_first(slot);
    if (why == records[slot].off) return;
    records[slot].off = (unsigned short)why;
    if (why != 0) say_off(slot);
    else say_on(slot);
}

static u32 grown(u32 total, u32* at, u32 most);       // the period (below)

// ---------------------------------------------------------------- base 77: the stack, on the sound's thread

// The unit's own rows: ENGINE, FX AND LFO, MASTER EFFECT and TAPE, each the duration word our code reads at
// OP1F_USAGE_RECORDS + n x OP1F_USAGE_RECORD + RECORD_LAST (n = UNIT_RECORD, its low word), and each extra sound's last
// block (module/build_b59_extra.cpp's own count). A pack's part placed inside one of these is taken off it, so that the
// rows add up to the block. THE REST is the block less every other row.
enum { U_ENGINE = 0, U_EFFECT = 1, U_MASTER = 2, U_TAPE = 3, UNIT_ROWS = 4, EXTRAS = OP1F_EXTRAS, SOUNDS = 16,
       PARTS = OP1F_USAGE_PARTS, TOP = 8, WINDOW_SHIFT = 9, ROWS = OP1F_STACK_ROWS, WHERE = 12 };
static const u32 RECORD_LAST = 8u;                    // the duration word's offset from the start word
static const u32 UNIT_RECORD[UNIT_ROWS] = { 3u, 5u, 10u, 7u };
static const u32 SOUND_LINE = 900;                    // the guard's line, per mille (module/build_b76_guard.cpp)
static const u32 STILL_BLOCKS = 16;                   // about 23 ms: a part called each block is 0 or 1 behind
static const u32 WINDOWS_ROUND = 0xffffffffu >> WINDOW_SHIFT;   // base 88: the windows' count goes round with the blocks'
static const u32 START_WINDOWS = 0;                   // windows from the start that give no moment
#ifdef OP1F_HOST
extern "C" u32 mock_record_last[UNIT_ROWS];
#define RECORD_TOOK(row) (mock_record_last[row])
#else
#define RECORD_TOOK(row) (*(volatile u32*)(OP1F_USAGE_RECORDS + UNIT_RECORD[row] * OP1F_USAGE_RECORD + RECORD_LAST))
#endif

// Base 88: what is set up on a sound, the words our code reads. A sound is numbered as an extra sound is: 0 to 7 the
// synth's eight, 8 to 15 the drum's; the drum's eight words lie behind the synth's in both type tables.
static const u32 DRUM_BUILT = 0x84a01528u;            // the drum slot whose sound is built
static const u32 ENGINE_TYPES = 0x11904714u;          // a sound's engine type, a word a sound
static const u32 EFFECT_TYPES = 0x11904794u;          // a sound's effect type, a word a sound
static const u32 SYNTH_EFFECT_ON = 0x84a0154cu;       // a slot's effect switched on, a byte a slot, the synth's
static const u32 DRUM_EFFECT_ON = 0x84a0155cu;        // and the drum's
static const u32 MASTER_TYPE = 0x11902e24u;           // the master effect's type
static const u32 MASTER_EFFECT_ON = 0x84a0156cu;
#ifdef OP1F_HOST
extern "C" u32 mock_drum_built, mock_engine[SOUNDS], mock_effect[SOUNDS + 1];
static u32 drum_built() { return mock_drum_built & 7u; }
static u32 engine_on(u32 sound) { return mock_engine[sound]; }
static u32 effect_on(u32 sound) { return mock_effect[sound]; }
#else
// The pack's engine a synth sound rides, the pack's drum engine a drum sound rides, and the pack's effect a sound or the
// master rides (their units' own numbers, 0 for none): two of them stand on one of the unit's types.
extern "C" unsigned op1f_engines_rides(unsigned slot) OP1F_NAMED("op1f_engines_rides");
extern "C" u32 op1f_drum_ride_of(u32 slot) OP1F_NAMED("op1f_drum_ride_of");
extern "C" u32 op1f_effects_ride_of(u32 place) OP1F_NAMED("op1f_effects_ride_of");
static inline u32 drum_built() { return *(volatile u32*)DRUM_BUILT & 7u; }
static u32 engine_on(u32 sound) {
    u32 ride = sound < 8u ? op1f_engines_rides(sound) : op1f_drum_ride_of(sound - 8u);
    return ((volatile u32*)ENGINE_TYPES)[sound] ^ ride << 16;
}
// The effect's type, its on byte and its ride in one word: an effect switched off costs as little as one taken off.
static u32 effect_on(u32 sound) {
    u32 ride = op1f_effects_ride_of(sound) << 16;
    if (sound >= (u32)SOUNDS) return (*(volatile u32*)MASTER_TYPE << 1 | (*(volatile unsigned char*)MASTER_EFFECT_ON != 0 ? 1u : 0u)) ^ ride;
    u32 on = sound < 8u ? SYNTH_EFFECT_ON + sound : DRUM_EFFECT_ON + (sound - 8u);
    return (((volatile u32*)EFFECT_TYPES)[sound] << 1 | (*(volatile unsigned char*)on != 0 ? 1u : 0u)) ^ ride;
}
#endif

// One block's split: its whole (the audio handler's cycles for it), the live sound, the unit's rows after the packs'
// parts were taken off, the extras that ran (their sound and cost) and the packs' parts (key and cycles).
struct Split {
    u32 block, whole, live, sound;                     // sound: base 88's number, 0 to 15 (live has one for the whole drum)
    u32 unit[UNIT_ROWS];
    u32 extras, extra_sound[EXTRAS], extra[EXTRAS];
    u32 parts, key[PARTS], cycles[PARTS];
};

Op1fUsagePart op1f_usage_parts[PARTS];                // module/build_b75_usage_add.h
volatile u32 op1f_usage_phase;
Op1fUsageRows op1f_usage_rows[2];                     // base 77: the guard's (module/build_b75_usage_add.h)
volatile u32 op1f_usage_watch[2];
static_assert((u32)UNIT_ROWS == (u32)OP1F_USAGE_UNIT_ROWS, "the unit's rows the guard reads");

static struct {
    u32 begun;                                         // `pending` holds a block
    u32 busy_at;                                       // the audio handler's cycles at its take
    Split pending;                                     // the last block's split, its whole still to come
    u32 unit_cycles[UNIT_ROWS], extra_cycles[SOUNDS];  // running totals: NOW
    u32 unit_most[UNIT_ROWS], extra_most[SOUNDS], rest_most;   // the heaviest block since the display thread's read
    u32 unit_second[UNIT_ROWS], extra_second[SOUNDS], rest_second;   // and the second heaviest (FREE's)
    u32 unit_kept[UNIT_ROWS];                          // base 88: the heaviest of a row begun anew since that read (MOST's)
    u32 part_kept[PARTS];                              // and of a pack's part begun anew
    u32 rest_kept;                                     // and of THE REST
    u32 master_last;                                   // base 88: the master effect's own time in the last block known whole
    volatile u32 anew_left;                            // base 88: the blocks what was begun anew is still to be measured for
    volatile u32 changing;                             // base 88: a bit a sound (MASTER_AT the master) whose effects changed and
                                                       // are still to be forgotten: no lighter moment takes its moment's place
    u32 refill;                                        // base 88: a bit a sound whose moment lacks the share of the effects on
                                                       // it now, until a whole window of it is measured
    u32 whole_from;                                    // base 88: the first window whole since that or a change of sound
    u32 window, windows, top_n, top_min;               // the moment's window (count >> 9), windows closed, blocks kept
    Split top[TOP];                                    // the window's eight heaviest blocks
    Split peak[SOUNDS];                                // base 88: each sound's heaviest moment, the tape and the master
                                                       // effect aside; whole 0: none
    u32 master_most, tape_most;                        // base 88: theirs in any moment, whichever sound played
    volatile u32 peak_seq;                             // moments taken: a peak was written
    volatile u32 fresh_asked, fresh_done;              // op1f_usage_new_peaks: the next window's moment is the peak
} sa;

static void split_copy(Split* to, const Split* from) {
    const u32* f = (const u32*)from;
    u32* t = (u32*)to;
    for (u32 k = 0; k < (u32)(sizeof(Split) / 4u); ++k) t[k] = f[k];
}

// Base 77: a block into a row's two heaviest: two compares.
static inline void two_most(u32* most, u32* second, u32 v) {
    if (v > *most) {
        *second = *most;
        *most = v;
    } else if (v > *second) {
        *second = v;
    }
}

// Base 88: a block's cycles less the tape's and the master effect's: what the sound in play and the rest of the unit took.
static u32 own_of(const Split* s) {
    u32 beside = added(s->unit[U_MASTER], s->unit[U_TAPE]);
    return s->whole > beside ? s->whole - beside : 0u;
}

// Base 88: a unit's row begun anew within the period, for FREE: another sound, engine or effect runs in it. From the
// sound's thread, or masked.
static void row_anew(u32 r) {
    if (sa.unit_most[r] > sa.unit_kept[r]) sa.unit_kept[r] = sa.unit_most[r];
    sa.unit_most[r] = sa.unit_second[r] = 0;
    sa.anew_left = ANEW_BLOCKS;
}

// Base 88: the same for a pack's parts: those `drop` names (a bit a place of build_b75_usage_add.h), or of these places
// only an effect's and slot `own`'s (0xff: no slot's; EVERY_KIND: every one).
enum { EVERY_KIND = 0x100, NO_SLOT = 0xff };
static const u32 AT_SOUND = 1u << OP1F_USAGE_AT_EFFECT;
static const u32 AT_THE_MASTER = 1u << OP1F_USAGE_AT_MASTER | 1u << OP1F_USAGE_AT_MASTER_FX | 1u << OP1F_USAGE_AT_AFTER;
static inline u32 part_of(u32 key, u32 places, u32 own) {
    u32 place = (key >> 8) & 0xffu;
    if (key == 0 || place > (u32)OP1F_USAGE_AT_AFTER || (places >> place & 1u) == 0) return 0;
    return own == (u32)EVERY_KIND || ((key >> 16) & 0xffu) == (u32)OP1F_USAGE_KIND_EFFECT || (key & 0xffu) == own ? 1u : 0u;
}
static void parts_anew(u32 places, u32 own) {
    for (u32 p = 0; p < (u32)PARTS; ++p) {
        Op1fUsagePart* q = &op1f_usage_parts[p];
        if (!part_of(q->key, places, own)) continue;
        if (q->most > sa.part_kept[p]) sa.part_kept[p] = q->most;
        q->most = q->second = 0;
    }
    sa.anew_left = ANEW_BLOCKS;
}

// Base 88: a moment short of the share of the effects on its sound (sa.refill, forget) takes a whole window's: the
// effect's row and the packs' parts at the effect's and the master's places, where they are more.
static void refilled(Split* p, const Split* from) {
    if (from->unit[U_EFFECT] > p->unit[U_EFFECT]) {
        p->whole = added(p->whole, from->unit[U_EFFECT] - p->unit[U_EFFECT]);
        p->unit[U_EFFECT] = from->unit[U_EFFECT];
    }
    for (u32 j = 0; j < from->parts; ++j) {
        if (!part_of(from->key[j], AT_SOUND | AT_THE_MASTER, EVERY_KIND)) continue;
        u32 k = 0;
        while (k < p->parts && p->key[k] != from->key[j]) ++k;
        if (k >= (u32)PARTS) continue;
        if (k == p->parts) {
            p->key[k] = from->key[j];
            p->cycles[k] = 0;
            ++p->parts;
        }
        if (from->cycles[j] <= p->cycles[k]) continue;
        p->whole = added(p->whole, from->cycles[j] - p->cycles[k]);
        p->cycles[k] = from->cycles[j];
    }
}

// A block's whole is known: its rest; and the moment, the guard's measure, the eighth heaviest block of a window of
// 512 (a block once heavy by itself, a sound built in one block, makes no moment). Base 88: the sound that played in it
// keeps the heaviest such, the tape and the master effect aside, and those two keep their own heaviest, since the start,
// the last op1f_usage_new_peaks or a change of what is set up (setups).
static void completed(Split* s) {
    u32 parts = 0;
    for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) parts = added(parts, s->unit[r]);
    for (u32 x = 0; x < s->extras; ++x) parts = added(parts, s->extra[x]);
    for (u32 p = 0; p < s->parts; ++p) parts = added(parts, s->cycles[p]);
    u32 rest = s->whole > parts ? s->whole - parts : 0u;
    two_most(&sa.rest_most, &sa.rest_second, rest);
    u32 window = s->block >> WINDOW_SHIFT;
    if (window != sa.window) {
        if (sa.top_n == (u32)TOP && sa.windows >= START_WINDOWS) {
            const Split* eighth = &sa.top[sa.top_min];
            if (sa.fresh_asked != sa.fresh_done) {                                  // new peaks: every sound's
                for (u32 x = 0; x < (u32)SOUNDS; ++x) sa.peak[x].whole = 0;
                sa.master_most = sa.tape_most = 0;
                sa.refill = 0;
                sa.fresh_done = sa.fresh_asked;
            }
            Split* p = &sa.peak[eighth->sound];                                     // one whose effects changed stays until their
            u32 bit = 1u << eighth->sound, still = sa.changing & (bit | 1u << (u32)SOUNDS);   // new share is in it: a lighter
            if (still == 0 && p->whole != 0 && (sa.refill & bit)) {                 // chord beside them is no heavier one
                if (((sa.window - sa.whole_from) & WINDOWS_ROUND) < (WINDOWS_ROUND >> 1)) {   // whole
                    refilled(p, eighth);
                    sa.refill &= ~bit;
                    sa.peak_seq = sa.peak_seq + 1u;
                } else still = 1;
            }
            if (p->whole == 0 || (still == 0 && own_of(eighth) > own_of(p))) {
                split_copy(p, eighth);
                sa.peak_seq = sa.peak_seq + 1u;
            }
            if (eighth->unit[U_MASTER] > sa.master_most) sa.master_most = eighth->unit[U_MASTER];
            if (eighth->unit[U_TAPE] > sa.tape_most) sa.tape_most = eighth->unit[U_TAPE];
        }
        sa.window = window;
        sa.windows = sa.windows + 1u;
        sa.top_n = 0;
    }
    u32 at;
    if (sa.top_n < (u32)TOP) at = sa.top_n++;
    else if (s->whole > sa.top[sa.top_min].whole) at = sa.top_min;
    else return;
    split_copy(&sa.top[at], s);
    u32 least = 0;
    for (u32 k = 1; k < sa.top_n; ++k)
        if (sa.top[k].whole < sa.top[least].whole) least = k;
    sa.top_min = least;
}

extern "C" void op1f_usage_live() OP1F_NAMED("op1f_usage_live");
extern "C" void op1f_usage_block(u32 live, u32 n, const u32* sounds, const u32* costs) OP1F_NAMED("op1f_usage_block");

// Just before the live render: a pack's part timed from here is placed in it.
extern "C" void op1f_usage_live() {
    op1f_usage_phase = op1f_usage_audio[OP1F_AUDIO_COUNT] << 2 | (u32)OP1F_USAGE_PHASE_LIVE;
}

// Base 88: the master's work of a block comes after its live render, so its duration word is read at the next block's
// split; its time holds the packs' stages before and after the master effect and their effects there, which are taken off
// it (up to base 87 they stood in both rows, and FREE counted a new one twice). Until then the split has the block
// before's.
static void master_known(Split* s) {
    u32 took = RECORD_TOOK(U_MASTER);
    for (u32 k = 0; k < s->parts; ++k) {
        u32 place = (s->key[k] >> 8) & 0xffu, kind = (s->key[k] >> 16) & 0xffu;
        u32 there = place == (u32)OP1F_USAGE_AT_MASTER_FX
                 || (place == (u32)OP1F_USAGE_AT_AFTER && (kind == (u32)OP1F_USAGE_KIND_STAGE || kind == (u32)OP1F_USAGE_KIND_EFFECT));
        if (there) took = took > s->cycles[k] ? took - s->cycles[k] : 0u;
    }
    s->unit[U_MASTER] = took;
    sa.master_last = took;
    sa.unit_cycles[U_MASTER] += took;
    two_most(&sa.unit_most[U_MASTER], &sa.unit_second[U_MASTER], took);
    Op1fUsageRows* rows = &op1f_usage_rows[s->block & 1u];
    if (rows->block == s->block) rows->row[U_MASTER] = took;
}

// Just after the live render, once a block (module/build_b59_extra.cpp): the block before's whole, when this is the
// block right after it; then this block's split.
extern "C" void op1f_usage_block(u32 live, u32 n, const u32* sounds, const u32* costs) {
    u32 count = op1f_usage_audio[OP1F_AUDIO_COUNT];
    u32 busy = op1f_usage_audio[OP1F_AUDIO_BUSY];
    op1f_usage_phase = count << 2 | (u32)OP1F_USAGE_PHASE_AFTER;
    Split* s = &sa.pending;
    if (sa.begun && s->block + 1u == count) {
        for (u32 k = 0; k < (u32)PARTS && s->parts < (u32)PARTS; ++k) {             // the parts after the live render of
            const Op1fUsagePart* p = &op1f_usage_parts[k];                          // that block, timed once its split was
            if (p->key == 0 || p->block != s->block || ((p->key >> 8) & 0xffu) != (u32)OP1F_USAGE_AT_AFTER) continue;   // taken:
            u32 sum = p->sum;                                                       // in it now
            if (sum == 0 || sum > 0x7fffffffu) continue;
            s->key[s->parts] = p->key;
            s->cycles[s->parts] = sum;
            ++s->parts;
        }
        master_known(s);
        s->whole = busy - sa.busy_at;
        if (op1f_usage_watch[0] == count) op1f_usage_watch[1] = s->whole;            // base 77: the block the guard watches
        completed(s);
    }
    u32 sound = live < 8u ? live : 8u + drum_built();                               // base 88
    if (sa.begun && s->sound != sound) {                                            // another sound in play: the rows and the
        row_anew(U_ENGINE);                                                         // packs' parts that are its own begin anew
        row_anew(U_EFFECT);
        parts_anew(1u << OP1F_USAGE_AT_ENGINE | 1u << OP1F_USAGE_AT_EFFECT, EVERY_KIND);
        if (sa.rest_most > sa.rest_kept) sa.rest_kept = sa.rest_most;               // and THE REST, another beside each sound
        sa.rest_most = sa.rest_second = 0;
        sa.whole_from = (count >> WINDOW_SHIFT) + 1u;
    }
    s->block = count;
    s->live = live;
    s->sound = sound;
    for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) s->unit[r] = r == (u32)U_MASTER ? sa.master_last : RECORD_TOOK(r);
    if (n > (u32)EXTRAS) n = EXTRAS;
    s->extras = n;
    for (u32 x = 0; x < n; ++x) {
        s->extra_sound[x] = sounds[x] & 15u;
        s->extra[x] = costs[x];
    }
    u32 got = 0;
    for (u32 k = 0; k < (u32)PARTS; ++k) {
        const Op1fUsagePart* p = &op1f_usage_parts[k];
        if (p->key == 0 || p->block != count) continue;
        u32 sum = p->sum;
        if (sum == 0 || sum > 0x7fffffffu) continue;                                // a sum below 0: its add is still to come
        s->key[got] = p->key;
        s->cycles[got] = sum;
        ++got;
        u32 place = (p->key >> 8) & 0xffu;
        u32* from = 0;
        if (place == (u32)OP1F_USAGE_AT_ENGINE) from = &s->unit[U_ENGINE];
        else if (place == (u32)OP1F_USAGE_AT_EFFECT) from = &s->unit[U_EFFECT];
        else if (place >= (u32)OP1F_USAGE_AT_EXTRA)
            for (u32 x = 0; x < n; ++x)
                if (s->extra_sound[x] == place - (u32)OP1F_USAGE_AT_EXTRA) from = &s->extra[x];
        if (from != 0) *from = *from > sum ? *from - sum : 0u;                      // a part outside every record: off the rest
    }
    s->parts = got;
    Op1fUsageRows* rows = &op1f_usage_rows[count & 1u];                             // base 77: for the guard's moment
    rows->block = count;
    rows->live = live;
    for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) {
        rows->row[r] = s->unit[r];
        if (r == (u32)U_MASTER) continue;                                           // with its block's whole (master_known)
        sa.unit_cycles[r] += s->unit[r];
        two_most(&sa.unit_most[r], &sa.unit_second[r], s->unit[r]);
    }
    for (u32 x = 0; x < n; ++x) {
        u32 sound = s->extra_sound[x];
        sa.extra_cycles[sound] += s->extra[x];
        two_most(&sa.extra_most[sound], &sa.extra_second[sound], s->extra[x]);
    }
    if (sa.anew_left != 0) sa.anew_left = sa.anew_left - 1u;
    sa.busy_at = busy;
    sa.begun = 1;
}

// ---------------------------------------------------------------- base 77: the stack, on the display thread

static Op1fStack stack;
static struct {
    u32 unit_at[UNIT_ROWS], extra_at[SOUNDS];          // the running totals at the period's start
    u32 part_key[PARTS], part_at[PARTS];               // each part's key and total at the period's start
    u32 unit_most[UNIT_ROWS], extra_most[SOUNDS], part_most[PARTS], rest_most;   // since the start or new peaks
    u32 peak_seq;                                      // the moments read
    Split peak;                                        // the moment of the sound in play, its copy
    u32 sound;                                         // base 88: that sound, as the stack was last made for it
    u32 part_ran, extra_ran;                           // base 88: a bit a part, and an extra, that ran in the last period
    u32 made_seq;                                      // base 88: the moments counted when the stack was last made
    u32 again;                                         // base 88: the stack is to be made anew before the period's close
    u32 known;                                         // base 88: a bit a sound whose engine and effect were seen; bit
                                                       // MASTER_AT the master's effect
    u32 engine[SOUNDS], effect[SOUNDS + 1];            // what was seen, the master's last
    u32 engine_new, effect_new;                        // a bit each: changed, its share still to be forgotten
    unsigned char told[SOUNDS + 1];                    // the card slot that said so, and 1 (0: the base saw it itself)
    u32 wait;                                          // frames until then
    QuietGate gate;
} sd;

// A period begins: the running totals' starts taken anew (from `begin`).
static void stack_begin() {
    for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) sd.unit_at[r] = sa.unit_cycles[r];
    for (u32 x = 0; x < (u32)SOUNDS; ++x) sd.extra_at[x] = sa.extra_cycles[x];
    for (u32 p = 0; p < (u32)PARTS; ++p) {
        sd.part_key[p] = op1f_usage_parts[p].key;
        sd.part_at[p] = op1f_usage_parts[p].cycles;
    }
}

static void put_text(char* to, u32 room, const char* text) {
    u32 k = 0;
    for (; k + 1u < room && text[k]; ++k) to[k] = text[k];
    for (; k < room; ++k) to[k] = 0;
}

// "EXTRA n", n the sound + 1.
static void extra_text(char* to, u32 room, u32 sound) {
    char t[12];
    Writer w = { t, t + sizeof(t) - 1 };
    put(&w, "EXTRA ");
    put_u32(&w, sound + 1u);
    put_text(to, room, t);
}

// A pack's part's `where`, by its place and its unit's kind; before or after the live render, the master's (as an
// event's where says it).
static void part_where(char* to, u32 key) {
    u32 place = (key >> 8) & 0xffu, kind = (key >> 16) & 0xffu;
    static const char* const KIND[6] = { "", "STAGE", "EFFECT", "ENGINE", "ENGINE", "LFO" };
    if (place >= (u32)OP1F_USAGE_AT_EXTRA) extra_text(to, WHERE, place - (u32)OP1F_USAGE_AT_EXTRA);
    else if (place == (u32)OP1F_USAGE_AT_MASTER || place == (u32)OP1F_USAGE_AT_MASTER_FX || place == (u32)OP1F_USAGE_AT_AFTER)
        put_text(to, WHERE, "MASTER");
    else if (kind != 0 && kind < 6u) put_text(to, WHERE, KIND[kind]);
    else put_text(to, WHERE, place == (u32)OP1F_USAGE_AT_ENGINE ? "ENGINE" : place == (u32)OP1F_USAGE_AT_EFFECT ? "EFFECT" : "");
}

static Op1fStackRow* row_new(u32 unit, u32 pack, u32 now, u32 peak, u32 most) {
    if (stack.count >= (u32)ROWS - 1u) return 0;                                   // the last row is THE REST's
    Op1fStackRow* r = &stack.row[stack.count++];
    r->unit = (unsigned char)unit;
    r->pack = (unsigned char)pack;
    r->off = 0;
    r->now = now;
    r->peak = peak;
    r->most = most;
    return r;
}

static u32 held_over(u32 cycles) { return per_mille_over(cycles, BLOCK_CYCLES); }

// ---------------------------------------------------------------- base 88: what is set up, on the display thread

// A moment holds the engine and the effect that ran in it. Once either is another one (or the effect switched off), its
// share there says nothing of what runs now, so it is forgotten: an engine takes its sound's whole moment with it, an
// effect its own row and the packs' effects there, the master's effect the master's heaviest and the packs' effects there.
// SETTLE frames after the last change (a third of a second: fx train lets a wagon's knob rest nine frames before it puts
// another effect in the old one's place), so that the blocks still the old one's are not taken for the new; the window in
// progress and the rows' and parts' blocks of the period begin anew then. ANEW_BLOCKS later the stack is made anew and the
// first whole window's new share goes into the moment (refilled); from the change until then no other window takes its
// place, so that a lighter chord beside a heavier effect does not pass for a heavier moment.
enum { MASTER_AT = SOUNDS, SETTLE = 20 };

// The packs' parts `part_of` names go out of a moment.
static void parts_out(Split* p, u32 places, u32 own) {
    u32 to = 0;
    for (u32 k = 0; k < p->parts && k < (u32)PARTS; ++k) {
        if (part_of(p->key[k], places, own)) {
            p->whole = p->whole > p->cycles[k] ? p->whole - p->cycles[k] : 1u;       // 0 would say that there is no moment
            continue;
        }
        p->key[to] = p->key[k];
        p->cycles[to] = p->cycles[k];
        ++to;
    }
    p->parts = to;
}

static u32 told_by(u32 sound) { return sd.told[sound] != 0 ? sd.told[sound] - 1u : (u32)NO_SLOT; }

static void forget(u32 engines, u32 effects) {
    u32 mask;
    MASK_OFF(mask);                                                                 // no block runs while this thread does
    u32 playing = 1u << sa.pending.sound, whole = effects >> (u32)MASTER_AT & 1u;
    for (u32 x = 0; x < (u32)SOUNDS; ++x) {
        Split* p = &sa.peak[x];
        if (engines >> x & 1u) p->whole = 0;
        if (p->whole == 0) continue;
        if (effects >> x & 1u) {
            p->whole = p->whole > p->unit[U_EFFECT] ? p->whole - p->unit[U_EFFECT] : 1u;
            p->unit[U_EFFECT] = 0;
            parts_out(p, AT_SOUND, told_by(x));
        }
        if (whole) parts_out(p, AT_THE_MASTER, told_by(MASTER_AT));                  // they ran beside every sound
    }
    if (engines & playing) {
        row_anew(U_ENGINE);
        parts_anew(1u << OP1F_USAGE_AT_ENGINE, EVERY_KIND);
    }
    if (effects & playing) {
        row_anew(U_EFFECT);
        parts_anew(AT_SOUND, told_by(sa.pending.sound));
    }
    sa.refill |= effects & ((1u << (u32)SOUNDS) - 1u);
    if (whole) {
        sa.master_most = 0;
        row_anew(U_MASTER);
        parts_anew(AT_THE_MASTER, told_by(MASTER_AT));
        sa.refill = (1u << (u32)SOUNDS) - 1u;
    }
    sa.changing = sa.changing & ~effects;
    sa.whole_from = (sa.pending.block >> WINDOW_SHIFT) + 1u;                        // the window in progress goes
    sa.top_n = 0;
    MASK_ON(mask);
    sd.again = 1;
}

// Other effects on sound `x` (MASTER_AT: the master), seen or told.
static void effects_changed(u32 x) {
    u32 mask;
    MASK_OFF(mask);
    sa.changing = sa.changing | 1u << x;
    MASK_ON(mask);
    sd.effect_new |= 1u << x;
}

// Is a change of the sound in play or of the master still to be forgotten?
static u32 changes_due() { return (sd.engine_new | sd.effect_new) & (1u << sa.pending.sound | 1u << (u32)MASTER_AT); }

// Once a frame: the sound in play and the master looked at.
static void setups() {
    if (!sa.begun) return;
    u32 sound = sa.pending.sound, bit = 1u << sound, master = 1u << (u32)MASTER_AT;
    u32 engine = engine_on(sound), effect = effect_on(sound), whole = effect_on(MASTER_AT), changed = 0;
    if ((sd.known & bit) && sd.engine[sound] != engine) { sd.engine_new |= bit; changed = 1; }
    if ((sd.known & bit) && sd.effect[sound] != effect) { effects_changed(sound); changed = 1; }
    if ((sd.known & master) && sd.effect[MASTER_AT] != whole) { effects_changed(MASTER_AT); changed = 1; }
    sd.engine[sound] = engine;
    sd.effect[sound] = effect;
    sd.effect[MASTER_AT] = whole;
    sd.known |= bit | master;
    if (changed) sd.wait = SETTLE;
    u32 due = bit | master;                                                         // another sound's waits until it plays:
    if (changes_due() == 0) return;                                                 // only then is its new share measured
    if (sd.wait != 0) {
        --sd.wait;
        return;
    }
    forget(sd.engine_new & due, sd.effect_new & due);
    sd.engine_new &= ~due;
    sd.effect_new &= ~due;
}

// For packs: what the card's pack runs as the effect of `sound` (0 to 15 as above, 16 the master) is another one now, the
// unit's own effects it runs there and the packs' it hosts.
extern "C" int op1f_cards_slot(const Op1fCard* card) OP1F_NAMED("op1f_cards_slot");
extern "C" void op1f_sound_effect_new(const Op1fCard* card, unsigned sound) OP1F_NAMED("op1f_sound_effect_new");
extern "C" void op1f_sound_effect_new(const Op1fCard* card, unsigned sound) {
    int slot = op1f_cards_slot(card);
    if (slot < 0 || sound > (u32)MASTER_AT) return;
    effects_changed(sound);
    sd.told[sound] = (unsigned char)(slot + 1);
    sd.wait = SETTLE;
}
extern "C" const unsigned op1f_sound_effect_new_1 OP1F_NAMED("op1f_sound_effect_new_1");
const unsigned op1f_sound_effect_new_1 = 1;

// The unit's own rows as shown: short names (at most 9 letters, PERFS's name column), the role in `where`.
static const char* const UNIT_NAME[UNIT_ROWS] = { "", "SOUND FX", "MASTER FX", "TAPE" };
static const char* const UNIT_WHERE[UNIT_ROWS] = { "ENGINE", "FX AND LFO", "MASTER", "" };
static const char* unit_name(u32 r, u32 live) { return r == (u32)U_ENGINE ? (live >= 8u ? "DRUM" : "SYNTH") : UNIT_NAME[r]; }

// A row in the moment replayed with what runs now: its share in the moment, or its second heaviest block in the last
// period (`second`, cycles) when that is more (a part that grew, an effect coupled after the moment). Base 77: the
// second, not the heaviest, so that one stray heavy block (a sound built when the owner switches sounds) does not
// refuse the next wagon of fx train for a period.
static u32 replayed(u32 peak, u32 second) {
    u32 now = held_over(second);
    return now > peak ? now : peak;
}

static void say_stack(u32 moment) {
    u32 signature = quiet_mix(quiet_start(), stack.live);                         // which rows, in which order: no measure
    for (u32 i = 0; i < stack.count; ++i) {
        const Op1fStackRow* r = &stack.row[i];
        u32 word = r->unit | (u32)r->pack << 8 | (u32)(unsigned char)r->where[0] << 16 | (u32)(unsigned char)r->name[0] << 24;
        signature = quiet_mix(signature, word);
    }
    if (!quiet_period(&sd.gate, signature, moment != 0)) return;                 // a new moment is an event
    char line[LINE];
    Writer w = { line, line + LINE - 1 };
    put(&w, "usage: stack ");
    put(&w, stack.live >= 8u ? "drum" : "synth ");
    if (stack.live < 8u) put_u32(&w, stack.live + 1u);
    put(&w, ": ");
    put_u32(&w, stack.total_now);
    put(&w, "/");
    put_u32(&w, stack.total_peak);
    for (u32 i = 0; i < stack.count; ++i) {
        const Op1fStackRow* r = &stack.row[i];
        put(&w, "; ");
        put_name(&w, r->name);
        if (r->unit == 0 && r->where[0]) {                                          // a pack's part: where it runs
            put(&w, " ");
            for (u32 k = 0; k < (u32)WHERE && r->where[k] && w.at < w.end; ++k) *w.at++ = r->where[k];
            *w.at = 0;
        }
        put(&w, " ");
        put_u32(&w, r->now);
        put(&w, "/");
        put_u32(&w, r->peak);
    }
    op1f_log(3, LOG_FILE, 4, "%s", line);
}

// Once a period, after the packs' records: the stack from the totals' growth (NOW), the moment's split (PEAK) and the
// heaviest blocks (MOST); THE REST holds the whole less every other row; the rows sorted by their peak. FREE is the
// line less the moment replayed with what runs now: over the rows that run (the unit's always, an extra while it grew
// in the period, a pack's engine, which may rest between notes, while it grew in the period, and a pack's other part
// while it grew in the period and still runs at its close: its last block within STILL_BLOCKS of the block count
// then), each the larger of its share in the moment and its second heaviest block of the period (base 77), so that a
// part added after the moment counts once it ran two blocks, and an effect passed over in the period (a wagon walked
// past) counts no more once it stopped. Base 88: the moment is the sound in play's own, with the master effect and the
// tape at their heaviest in any (PEAK's rows and total say them so, so that PEAK and FREE speak of the same). A part is a pack's work of one kind at one place, not one effect: an effect
// walked past while another of the same pack still runs at that place weighs in that part's blocks for the period.
//
// Base 88: `closes` 0: made between two closes, `elapsed` after the last (another sound came into play, or a share was
// forgotten and its new one is measured): the period's words are read and stand as they are, so that its close has the
// whole of it.
static void stack_made(u32 elapsed, u32 fresh, u32 closes) {
    if (fresh) {
        sa.fresh_asked = sa.fresh_asked + 1u;
        for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) sd.unit_most[r] = 0;
        for (u32 x = 0; x < (u32)SOUNDS; ++x) sd.extra_most[x] = 0;
        for (u32 p = 0; p < (u32)PARTS; ++p) sd.part_most[p] = 0;
        sd.rest_most = 0;
    }
    u32 mask;
    u32 unit_most[UNIT_ROWS], extra_most[SOUNDS], part_most[PARTS], part_key[PARTS], part_cycles[PARTS];
    u32 unit_second[UNIT_ROWS], extra_second[SOUNDS], part_second[PARTS];          // base 77: FREE's
    u32 part_block[PARTS];                                                          // each part's last block, FREE's
    MASK_OFF(mask);                                                                 // the sound's thread's words, read and
    for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) {                                      // cleared in one masked instant
        unit_most[r] = sa.unit_most[r] > sa.unit_kept[r] ? sa.unit_most[r] : sa.unit_kept[r];
        unit_second[r] = sa.unit_second[r];
        if (closes) sa.unit_most[r] = sa.unit_second[r] = sa.unit_kept[r] = 0;
    }
    for (u32 x = 0; x < (u32)SOUNDS; ++x) {
        extra_most[x] = sa.extra_most[x];
        extra_second[x] = sa.extra_second[x];
        if (closes) sa.extra_most[x] = sa.extra_second[x] = 0;
    }
    u32 rest_most = sa.rest_most, rest_second = sa.rest_second;
    if (sa.rest_kept > rest_most) rest_most = sa.rest_kept;
    if (closes) sa.rest_most = sa.rest_second = sa.rest_kept = 0;
    for (u32 p = 0; p < (u32)PARTS; ++p) {
        Op1fUsagePart* q = &op1f_usage_parts[p];
        part_key[p] = q->key;
        part_cycles[p] = q->cycles;
        part_block[p] = q->block;
        u32 sum = q->sum <= 0x7fffffffu ? q->sum : 0u;                              // its last block, not folded yet
        part_most[p] = q->most > sum ? q->most : sum;
        part_second[p] = sum > q->most ? q->most : sum > q->second ? sum : q->second;
        if (sa.part_kept[p] > part_most[p]) part_most[p] = sa.part_kept[p];
        if (!closes) continue;
        q->most = q->second = sa.part_kept[p] = 0;
        if (q->key != 0 && sd.part_key[p] == q->key && q->cycles == sd.part_at[p]) {   // ran in no block of the period:
            q->key = 0;                                                             // its place freed, and read as free, so
            q->cycles = q->sum = q->most = q->second = q->block = 0;               // that the display thread's start of it
            part_key[p] = part_cycles[p] = 0;                                       // begins again (a key back there counts
        }                                                                           // from 0, as its total does)
    }
    u32 moment = sa.peak_seq != sd.peak_seq;
    if (closes) sd.peak_seq = sa.peak_seq;
    sd.made_seq = sa.peak_seq;
    sd.sound = sa.pending.sound;                                                    // base 88: the sound in play's moment
    u32 block_now = op1f_usage_audio[OP1F_AUDIO_COUNT];
    if (sa.anew_left != 0) sd.again = 1;                                            // not measured yet: made again once it is
    split_copy(&sd.peak, &sa.peak[sd.sound]);
    u32 own = own_of(&sd.peak), master = sa.master_most, tape = sa.tape_most;
    u32 live = sa.pending.live;
    u32 busy = op1f_usage_audio[OP1F_AUDIO_BUSY];
    MASK_ON(mask);

    if (sd.peak.whole == 0) {                                                       // no moment of this sound yet
        for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) sd.peak.unit[r] = 0;
        sd.peak.extras = sd.peak.parts = own = 0;
    }
    sd.peak.unit[U_MASTER] = master;                                                // beside any sound, at their heaviest
    sd.peak.unit[U_TAPE] = tape;
    stack.count = 0;
    stack.live = live;
    stack.peak_live = live;
    stack.total_now = closes ? all.sound_now : per_mille(busy - unit.busy_at, elapsed);
    stack.total_peak = held_over(added(own, added(master, tape)));
    u32 age = block_now - sd.peak.block;
    u32 seconds = age < (1u << 21) ? (age * 1522u) >> 20 : ((age >> 12) * 1522u) >> 8;    // 689 blocks a second: x
    stack.peak_age = sd.peak.whole != 0 ? seconds : 0u;                                   // 1522 / 2^20, held in 32 bits
    stack.line = SOUND_LINE;
    u32 sum_now = 0, sum_peak = 0;
    u32 replay = 0;                                                                 // the moment replayed with what runs now
    for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) {
        u32 at = sd.unit_at[r];
        u32 grew = grown(sa.unit_cycles[r], closes ? &sd.unit_at[r] : &at, elapsed);
        if (held_over(unit_most[r]) > sd.unit_most[r]) sd.unit_most[r] = held_over(unit_most[r]);
        u32 peak = held_over(sd.peak.unit[r]);
        replay = added(replay, replayed(peak, unit_second[r]));                       // the unit's rows always run
        Op1fStackRow* row = row_new(1, 0xff, per_mille(grew, elapsed), peak, sd.unit_most[r]);
        if (row == 0) continue;
        put_text(row->name, NAME, unit_name(r, live));
        put_text(row->where, WHERE, UNIT_WHERE[r]);
        sum_now += row->now;
        sum_peak += row->peak;
    }
    for (u32 x = 0; x < (u32)SOUNDS; ++x) {
        u32 at = sd.extra_at[x];
        u32 grew = grown(sa.extra_cycles[x], closes ? &sd.extra_at[x] : &at, elapsed);
        if (held_over(extra_most[x]) > sd.extra_most[x]) sd.extra_most[x] = held_over(extra_most[x]);
        u32 peak = 0;
        for (u32 k = 0; k < sd.peak.extras && k < (u32)EXTRAS; ++k)
            if (sd.peak.extra_sound[k] == x) peak = held_over(sd.peak.extra[k]);
        u32 ran = grew != 0 || (!closes && (sd.extra_ran >> x & 1u));                // as a part (below)
        if (closes) sd.extra_ran = (sd.extra_ran & ~(1u << x)) | ran << x;
        if (ran) replay = added(replay, replayed(peak, extra_second[x]));            // an extra let go drops out
        if (grew == 0 && peak == 0) continue;
        Op1fStackRow* row = row_new(1, 0xff, per_mille(grew, elapsed), peak, sd.extra_most[x]);
        if (row == 0) continue;
        extra_text(row->name, NAME, x);
        put_text(row->where, WHERE, "EXTRA");
        sum_now += row->now;
        sum_peak += row->peak;
    }
    u32 count = all.count;
    for (u32 p = 0; p < (u32)PARTS; ++p) {                                          // the packs' parts running now
        u32 key = part_key[p], at = sd.part_at[p], ran = sd.part_ran >> p & 1u;
        if (key != sd.part_key[p]) {                                                // a new part in this place
            at = ran = 0;                                                           // a place's total begins at 0
            sd.part_most[p] = 0;
            if (closes) {
                sd.part_key[p] = key;
                sd.part_at[p] = 0;
            }
        }
        if (closes) sd.part_ran &= ~(1u << p);
        if (key == 0) continue;
        u32 grew = grown(part_cycles[p], closes ? &sd.part_at[p] : &at, elapsed);
        if (grew != 0) ran = 1;                                                     // an engine at rest since the last close: in
        else if (closes) ran = 0;                                                   // the period before it counts between two
        if (closes && ran) sd.part_ran |= 1u << p;
        if (held_over(part_most[p]) > sd.part_most[p]) sd.part_most[p] = held_over(part_most[p]);
        u32 slot = key & 0xffu;
        if (key == 0 || slot >= count) continue;
        u32 peak = 0;
        for (u32 k = 0; k < sd.peak.parts && k < (u32)PARTS; ++k)
            if (sd.peak.key[k] == key) peak = held_over(sd.peak.cycles[k]);
        u32 kind = (key >> 16) & 0xffu;
        u32 rests = kind == (u32)OP1F_USAGE_KIND_ENGINE || kind == (u32)OP1F_USAGE_KIND_DRUM;   // between notes
        if (ran && (rests || block_now - part_block[p] <= STILL_BLOCKS))            // a part gone or stopped drops out
            replay = added(replay, replayed(peak, part_second[p]));
        Op1fStackRow* row = row_new(0, slot, per_mille(grew, elapsed), peak, sd.part_most[p]);
        if (row == 0) continue;
        for (u32 k = 0; k < (u32)NAME; ++k) row->name[k] = records[slot].name[k];
        part_where(row->where, key);
        row->off = records[slot].off;
        sum_now += row->now;
        sum_peak += row->peak;
    }
    for (u32 k = 0; k < sd.peak.parts && k < (u32)PARTS; ++k) {                     // the moment's parts gone since
        u32 key = sd.peak.key[k], slot = key & 0xffu, here = 0;
        for (u32 p = 0; p < (u32)PARTS; ++p)
            if (part_key[p] == key) here = 1;
        if (here || slot >= count) continue;
        Op1fStackRow* row = row_new(0, slot, 0, held_over(sd.peak.cycles[k]), 0);
        if (row == 0) continue;
        for (u32 n = 0; n < (u32)NAME; ++n) row->name[n] = records[slot].name[n];
        part_where(row->where, key);
        row->off = records[slot].off;
        sum_peak += row->peak;
    }
    if (held_over(rest_most) > sd.rest_most) sd.rest_most = held_over(rest_most);
    ++stack.count;                                                                  // THE REST, in the room kept for it
    Op1fStackRow* rest = &stack.row[stack.count - 1u];
    rest->unit = 1;
    rest->pack = 0xff;
    rest->off = 0;
    rest->now = stack.total_now > sum_now ? stack.total_now - sum_now : 0u;
    rest->peak = stack.total_peak > sum_peak ? stack.total_peak - sum_peak : 0u;
    rest->most = sd.rest_most;
    replay = added(replay, replayed(rest->peak, rest_second));                       // before the order moves the rows
    put_text(rest->name, NAME, "THE REST");
    put_text(rest->where, WHERE, "");
    for (u32 i = 1; i < stack.count; ++i) {                                         // largest peak first, then largest now
        Op1fStackRow r = stack.row[i];
        u32 j = i;
        while (j > 0 && (stack.row[j - 1u].peak < r.peak || (stack.row[j - 1u].peak == r.peak && stack.row[j - 1u].now < r.now))) {
            stack.row[j] = stack.row[j - 1u];
            --j;
        }
        stack.row[j] = r;
    }
    stack.free = stack.line > replay ? stack.line - replay : 0u;
    if (closes) say_stack(moment);
}

// ---------------------------------------------------------------- the period

// A total's growth since the period's start, and the start moved on. A total that went down (a pack's subtraction for
// a call inside one of its own, when the period ended between the two) or grew by more than the period's cycles gives
// 0 and keeps its start: the next period has both halves.
static u32 grown(u32 total, u32* at, u32 most) {
    u32 d = total - *at;
    if (d > most) return 0;
    *at = total;
    return d;
}

// The card's name, where the base uses the card of the slot (its pointer is in its pack), else "?".
static void named(Op1fUsage* r, u32 slot) {
    const Op1fCard* card = op1f_cards_2.slots[slot].card;
    if (op1f_cards_verdict(slot) == 0 && card != 0) {
        for (u32 k = 0; k < (u32)NAME; ++k) r->name[k] = card->name[k];
    } else {
        for (u32 k = 0; k < (u32)NAME; ++k) r->name[k] = 0;
        r->name[0] = '?';
    }
    r->name[NAME - 1] = 0;
}

static void period(u32 elapsed) {
    u32 frame_cycles = unit.frames != 0 ? divided(elapsed, unit.frames) : 0u;       // a frame's time, the period's average
    unit.frames = 0;
    op1f_cards_lists();
    u32 count = op1f_cards_2.count > (u32)SLOTS ? (u32)SLOTS : op1f_cards_2.count;
    u32 fresh = unit.fresh;
    unit.fresh = 0;
    u32 packs = 0, held = 0;
    for (u32 i = 0; i < count; ++i) {
        Op1fUsage* r = &records[i];
        const Op1fCardSlot* s = &op1f_cards_2.slots[i];
        named(r, i);
        u32 cycles = added(grown(op1f_usage_sound[i].cycles, &unit.sound_at[i], elapsed), grown(op1f_usage_calls[i], &unit.calls_at[i], elapsed));
        u32 us = grown(op1f_usage_screen[i], &unit.screen_at[i], 0xffffffffu);
        r->seq_ticks = grown(op1f_usage_seq[i], &unit.seq_at[i], 0xffffffffu);
        u32 mask, block;
        MASK_OFF(mask);                                                             // the heaviest block, read and cleared in one
        Op1fUsageSound* u = &op1f_usage_sound[i];                                   // masked instant: the last block's sum too
        block = u->sum > u->most ? u->sum : u->most;                                // (whole: no block runs while this thread does)
        u->most = 0;
        u->sum = 0;
        MASK_ON(mask);
        if (block > 0x7fffffffu) block = 0;                                         // a sum below 0: a taking-off whose add is still to come
        u32 frame_us = op1f_usage_screen_most[i];
        op1f_usage_screen_most[i] = 0;
        u32 frame_peak = all.periods >= START_PERIODS ? per_mille_over(as_cycles(frame_us), frame_cycles) : 0u;   // the start's frames,
        taken(r, per_mille(cycles, elapsed), per_mille(as_cycles(us), elapsed), per_mille_over(block, BLOCK_CYCLES),   // where packs
              frame_peak, fresh);                                                   // read their files once, are no frame peak
        u32 bytes = 0;
        u32 parts = op1f_stages_usage(i) + op1f_lfos_usage(i);
        parts += op1f_effects_usage(i, &bytes);
        parts += op1f_engines_usage(i, &bytes);
        parts += op1f_drums_usage(i, &bytes);
        r->parts = (unsigned short)(parts > 0xffffu ? 0xffffu : parts);
        r->working = added(added(op1f_lost_bytes(i), op1f_pack_memory_bytes(i)), bytes);
        r->itself = s->end > s->first ? s->end - s->first : 0u;
        follow_off(i);                                                              // base 76: its line said here, once
        packs += r->sound_now;
        held = added(held, r->working);
    }
    u32 busy = op1f_usage_audio[OP1F_AUDIO_BUSY];                                                     // the unit's whole load over the same period
    u32 load = per_mille(busy - unit.busy_at, elapsed);
    unit.busy_at = busy;
    all.sound_now = load;
    u32 most = op1f_measure_block_most > op1f_usage_audio[OP1F_AUDIO_PEAK] ? op1f_measure_block_most : op1f_usage_audio[OP1F_AUDIO_PEAK];   // the heaviest block
    op1f_measure_block_most = 0;
    u32 block_peak = per_mille_over(most, BLOCK_CYCLES);
    if (fresh || block_peak > all.sound_peak) all.sound_peak = block_peak;
    all.packs_now = packs;
    all.held = held;
    all.free = op1f_memory_spare_bytes();
    ++all.periods;
    all.count = count;
    stack_made(elapsed, fresh, 1);                                                  // base 77
    say_period(count);
}

// A period begins at `now`: every total's start taken anew.
static void begin(u32 now, u32 high) {
    unit.began = now;
    unit.began_high = high;
    unit.busy_at = op1f_usage_audio[OP1F_AUDIO_BUSY];
    unit.frames = 0;
    for (u32 i = 0; i < (u32)SLOTS; ++i) {
        unit.sound_at[i] = op1f_usage_sound[i].cycles;
        unit.calls_at[i] = op1f_usage_calls[i];
        unit.screen_at[i] = op1f_usage_screen[i];
        unit.seq_at[i] = op1f_usage_seq[i];
    }
    stack_begin();                                                                  // base 77
}

// ---------------------------------------------------------------- base 77: the events, on the display thread

enum { MOMENT_ROWS = OP1F_MOMENT_ROWS, CANDIDATES = UNIT_ROWS + OP1F_GUARD_MOMENT_PACKS + 1, NO_PACK = 0xff,
       KIND_ENGINE = OP1F_USAGE_KIND_ENGINE, KIND_DRUM = OP1F_USAGE_KIND_DRUM, SHARE_MOST = 65535 };
static_assert(((u32)OP1F_EVENTS & ((u32)OP1F_EVENTS - 1u)) == 0, "the events' ring by a mask");
static Op1fUsageEvent events[OP1F_EVENTS];
static u32 events_made;                                // since the start: event n (from 1) at (n - 1) & (OP1F_EVENTS - 1)

extern "C" void op1f_usage_lost(unsigned slot, unsigned why, unsigned kind, unsigned ask, unsigned host) OP1F_NAMED("op1f_usage_lost");

// Where a part ran, from the guard's place + 1 (0: not known) and the sound in play: "SYNTH 2", "DRUM", "MASTER", "".
// Outside the live render and the extras is the master's: a pack's master effect before it, a stage at the master after
// it (seen on an emulated unit: a stage "at the master after its effect" placed after the live render).
static void where_of(char* to, u32 place, u32 live) {
    put_text(to, WHERE, "");
    if (place == 0) return;
    u32 at = place - 1u, sound = live;
    if (at >= (u32)OP1F_USAGE_AT_EXTRA) sound = (at - (u32)OP1F_USAGE_AT_EXTRA) & 15u;
    else if (at == (u32)OP1F_USAGE_AT_MASTER || at == (u32)OP1F_USAGE_AT_MASTER_FX || at == (u32)OP1F_USAGE_AT_AFTER) {
        put_text(to, WHERE, "MASTER");
        return;
    } else if (at != (u32)OP1F_USAGE_AT_ENGINE && at != (u32)OP1F_USAGE_AT_EFFECT) {
        return;
    }
    if (sound >= 8u) {
        put_text(to, WHERE, "DRUM");
        return;
    }
    char t[WHERE];
    Writer w = { t, t + sizeof(t) - 1 };
    put(&w, "SYNTH ");
    put_u32(&w, sound + 1u);
    put_text(to, WHERE, t);
}

// A row of the moment: the unit's own (`pack` NO_PACK) or a pack's by its card's name.
static void row_put(Op1fMomentRow* rows, u32* n, const char* name, u32 pack, u32 share) {
    if (*n >= (u32)CANDIDATES) return;
    Op1fMomentRow* r = &rows[(*n)++];
    if (pack == (u32)NO_PACK) {
        put_text(r->name, NAME, name);
    } else {
        const Op1fCard* card = pack < (u32)SLOTS ? op1f_cards_2.slots[pack].card : 0;
        put_text(r->name, NAME, card != 0 && op1f_cards_verdict(pack) == 0 ? card->name : "?");
    }
    r->unit = pack == (u32)NO_PACK ? 1u : 0u;
    r->pack = (unsigned char)pack;
    r->share = (unsigned short)(share > (u32)SHARE_MOST ? (u32)SHARE_MOST : share);
}

// The rows into the event, largest first, at most MOMENT_ROWS; a row of pack `own` (NO_PACK: none) stays, in the last
// place kept when it is not among the largest.
static void rows_kept(Op1fUsageEvent* e, Op1fMomentRow* rows, u32 n, u32 own) {
    for (u32 i = 1; i < n; ++i) {
        Op1fMomentRow r = rows[i];
        u32 j = i;
        while (j > 0 && rows[j - 1u].share < r.share) {
            rows[j] = rows[j - 1u];
            --j;
        }
        rows[j] = r;
    }
    u32 keep = n < (u32)MOMENT_ROWS ? n : (u32)MOMENT_ROWS;
    if (own != (u32)NO_PACK) {
        u32 at = n;
        for (u32 i = 0; i < n && at == n; ++i)
            if (!rows[i].unit && rows[i].pack == own) at = i;
        if (at >= keep && at < n) rows[keep - 1u] = rows[at];
    }
    for (u32 i = 0; i < keep; ++i) e->row[i] = rows[i];
    e->count = keep;
}

// SOUND BUDGET FULL: the guard's moment.
static void budget_event(Op1fUsageEvent* e, u32 slot) {
    Op1fGuardMoment m;
    if (!op1f_guard_moment(slot, &m)) return;
    where_of(e->where, m.place, m.live);
    e->total = held_over(m.total);
    e->from = held_over(m.from);
    e->to = held_over(m.to);
    Op1fMomentRow rows[CANDIDATES];
    u32 n = 0, parts = m.packs;
    for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) {
        parts = added(parts, m.unit[r]);
        u32 share = held_over(m.unit[r]);
        if (share != 0) row_put(rows, &n, unit_name(r, m.live), NO_PACK, share);
    }
    u32 count = m.count < (u32)OP1F_GUARD_MOMENT_PACKS ? m.count : (u32)OP1F_GUARD_MOMENT_PACKS;
    for (u32 j = 0; j < count; ++j) {
        u32 share = held_over(m.held[j]);
        if (share != 0 || m.slot[j] == slot) row_put(rows, &n, "", m.slot[j], share);
    }
    u32 rest = m.total > parts ? held_over(m.total - parts) : 0u;
    if (rest != 0) row_put(rows, &n, "THE REST", NO_PACK, rest);
    rows_kept(e, rows, n, slot);
}

// TOO SLOW: the one call past its unit's limit (an engine's render, else a stage's, an effect's or a wave's call).
static void slow_event(Op1fUsageEvent* e, u32 slot, u32 kind) {
    u32 least = kind == (u32)KIND_ENGINE || kind == (u32)KIND_DRUM || kind == 0 ? (u32)OP1F_ENGINE_OFF : (u32)OP1F_STAGE_CYCLES_OFF;
    Op1fGuardSlow g;
    if (!op1f_guard_slow(slot, least, &g)) return;
    where_of(e->where, g.place, sa.pending.live);
    e->total = held_over(g.whole);
    e->from = held_over(g.from);
    e->to = held_over(g.took);
    Op1fMomentRow rows[CANDIDATES];
    u32 n = 0;
    row_put(rows, &n, "", slot, e->to);
    if (e->total > e->to) row_put(rows, &n, "THE REST", NO_PACK, e->total - e->to);     // the block's other work
    rows_kept(e, rows, n, slot);
}

// The bytes the card's memory ask number `ask` asked for (its asks of memory counted in order), 0 when not known.
static u32 asked_bytes(u32 slot, u32 ask) {
    if (slot >= (u32)SLOTS || op1f_cards_verdict(slot) != 0) return 0;
    const Op1fCard* card = op1f_cards_2.slots[slot].card;
    if (card == 0 || card->bytes < (u32)OP1F_CARD_LEVEL_4_BYTES || card->level < 6u || card->asks == 0) return 0;
    u32 asks = card->ask_count > (u32)OP1F_ASKS_MOST ? (u32)OP1F_ASKS_MOST : card->ask_count;
    for (u32 k = 0; k < asks; ++k) {
        const Op1fAsk* a = &card->asks[k];
        if (a->kind != (u32)OP1F_ASK_MEMORY) continue;
        if (ask-- != 0) continue;
        return a->what != 0 ? ((const Op1fMemory*)a->what)->bytes : 0u;
    }
    return 0;
}

// NO MEMORY LEFT: what it asked, what was free, and who held the most, in KB.
static void memory_event(Op1fUsageEvent* e, u32 slot, u32 kind, u32 ask) {
    e->asked = kind == (u32)OP1F_LOST_KIND_MEMORY ? asked_bytes(slot, ask) : 0u;
    e->free = op1f_memory_spare_bytes();
    Op1fMomentRow rows[MOMENT_ROWS + 1];
    u32 n = 0;
    u32 count = op1f_cards_2.count > (u32)SLOTS ? (u32)SLOTS : op1f_cards_2.count;
    for (u32 s = 0; s < count; ++s) {
        u32 bytes = op1f_lost_bytes(s);
        if (bytes == 0) continue;
        u32 kb = bytes > 0xffffffffu - 1023u ? (u32)SHARE_MOST : (bytes + 1023u) >> 10;
        if (n == (u32)MOMENT_ROWS + 1u) {                                           // full: the least of them gives way
            u32 least = 0;
            for (u32 i = 1; i < n; ++i)
                if (rows[i].share < rows[least].share) least = i;
            if ((kb > (u32)SHARE_MOST ? (u32)SHARE_MOST : kb) <= rows[least].share) continue;
            rows[least] = rows[--n];
        }
        u32 at = n;
        row_put(rows, &at, "", s, kb);
        n = at;
    }
    rows_kept(e, rows, n, NO_PACK);
}

// ITS MEMORY: a stage left aside because its pack's memory was refused: that refusal's figures, when kept (the events
// before this one, which is not counted yet and stands in the oldest's place).
static void its_memory_event(Op1fUsageEvent* e, u32 slot) {
    for (u32 back = 0; back + 1u < (u32)OP1F_EVENTS && back < events_made; ++back) {
        const Op1fUsageEvent* m = &events[(events_made - 1u - back) & ((u32)OP1F_EVENTS - 1u)];
        if (m->pack != slot || m->reason != (u32)OP1F_LOST_MEMORY) continue;
        e->asked = m->asked;
        e->free = m->free;
        e->count = m->count;
        for (u32 i = 0; i < (u32)MOMENT_ROWS; ++i) e->row[i] = m->row[i];
        return;
    }
    memory_event(e, slot, 0, 0);
}

// From base 70 (op1f_lost_told), on the display thread: the event, its figures by reason.
extern "C" void op1f_usage_lost(unsigned slot, unsigned why, unsigned kind, unsigned ask, unsigned host) {
    if (slot >= (u32)SLOTS) return;
    Op1fUsageEvent* e = &events[events_made & ((u32)OP1F_EVENTS - 1u)];
    u32* word = (u32*)e;
    for (u32 k = 0; k < (u32)(sizeof(Op1fUsageEvent) / 4u); ++k) word[k] = 0;
    e->seq = events_made + 1u;
    e->seconds = divided(op1f_ms(), 1000u);
    e->reason = (unsigned short)why;
    e->pack = (unsigned char)slot;
    e->kind = (unsigned char)(kind <= 6u ? kind : 0u);
    e->host = (unsigned char)(host < (u32)SLOTS ? host : (u32)NO_PACK);           // the pack whose rack ran it
    if (why == (u32)OP1F_LOST_BUDGET) budget_event(e, slot);
    else if (why == (u32)OP1F_LOST_SLOW || why == (u32)OP1F_LOST_SLOW_PICK) slow_event(e, slot, kind);
    else if (why == (u32)OP1F_LOST_MEMORY) memory_event(e, slot, kind, ask);
    else if (why == (u32)OP1F_LOST_ITS_MEMORY) its_memory_event(e, slot);
    events_made = events_made + 1u;                                                 // counted last: the event is whole
}

// ---------------------------------------------------------------- the names

extern "C" const Op1fUsage* op1f_usage_of(unsigned slot) { return slot < all.count ? &records[slot] : 0; }
extern "C" const Op1fUsageAll* op1f_usage_all() { return &all; }
extern "C" void op1f_usage_new_peaks() { unit.fresh = 1; }
extern "C" const Op1fStack* op1f_usage_stack() { return &stack; }
extern "C" unsigned op1f_usage_events() { return events_made; }
extern "C" const Op1fUsageEvent* op1f_usage_event(unsigned back) {
    if (back >= (u32)OP1F_EVENTS || back >= events_made) return 0;
    return &events[(events_made - 1u - back) & ((u32)OP1F_EVENTS - 1u)];
}

extern "C" unsigned op1f_sound_free() { return stack.line != 0 ? stack.free : SOUND_LINE; }   // one word, whichever thread asks
extern "C" const unsigned op1f_sound_free_1 OP1F_NAMED("op1f_sound_free_1");
const unsigned op1f_sound_free_1 = 1;
const unsigned op1f_usage_1 = 1;

// Once a frame, on the display thread: a pack's reason to be off as soon as base 70 has it (base 76: and its end, as
// soon as base 70 has every part of it back in); a period's figures when
// its time has come. At the first frame the totals so far are taken as the start, so that the first period holds its
// own four seconds alone. When the display thread had no frame for 2^32 cycles (10.7 s) or more, by the counter's high
// word, the period is dropped and a new one begins: its shares would be several times too high. (A high word that does
// not count reads as gone back, and the low word's difference stands.)
extern "C" void op1f_usage_frame() {
    op1f_guard_frame();                                                             // base 76: the guard's lines and the red box's measures
    setups();                                                                       // base 88: an engine or an effect changed
    u32 high;
    u32 now = cycles_now(&high);
    if (!unit.started) {
        unit.started = 1;
        begin(now, high);
        return;
    }
    for (u32 i = 0; i < all.count; ++i) follow_off(i);                             // base 76: on again too
    ++unit.frames;
    u32 elapsed = now - unit.began;
    u32 high_gone = high - unit.began_high - (now < unit.began ? 1u : 0u);
    if (high_gone != 0 && high_gone < 0x80000000u) {
        begin(now, high);
        return;
    }
    u32 measured = sa.anew_left == 0 && changes_due() == 0;                         // base 88: nothing begun anew, or still to be
    if (elapsed < PERIOD_CYCLES || (!measured && elapsed < PERIOD_CYCLES + ANEW_CYCLES)) {
        u32 another = sd.sound != sa.pending.sound && sa.anew_left == 0;            // its own change may still be due: then its
        u32 heavier = sd.made_seq != sa.peak_seq;                                   // old share counts until that is forgotten
        if (stack.line != 0 && (another || (measured && (sd.again || heavier)))) {
            if (measured) sd.again = 0;
            stack_made(elapsed, 0, 0);                                              // (or a heavier moment came) made anew
                                                                                    // now, not at the close
        }
        return;
    }
    sd.again = 0;
    unit.began = now;
    unit.began_high = high;
    period(elapsed);
}
