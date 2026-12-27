// Base 76: the guard of the unit's whole sound (module/build_b76_guard.cpp), for the units that time a pack's call on
// the sound's thread (stages, effects, engines, drum voices, LFO waves). Nothing here is a pack's to call. Taken in
// after one of the base's card headers, which names OP1F_NAMED.
//
// The owner's rule (2026-12-13): nothing is switched off for what a pack declares. Every part runs; a part is switched
// off only when the unit's sound block really runs out of time while it plays, measured, and then the part whose cost
// grew the most (the heaviest when none grew). The guard reads each audio block's whole time from the audio handler's
// counters (module/m2_measure.s: op1f_audio's busy cycles and count of blocks), and holds it against GUARD_LINE, 90 %
// of the block's 580,498 cycles. Eight blocks over the line within one of its windows trip it: the part to go is
// marked `tripped`; its unit turns that into its own state of switched off, at the part's next call, says its line and
// names its pack in the red box (op1f_lost_add, OP1F_LOST_BUDGET).
//
// A unit embeds one Op1fGuardPart in each record it switches off as one (a stage, an effect's place or run, an engine,
// a drum engine, an LFO layer's wave), sets `slot` before the part's first call, and:
//   op1f_guard_add(part, took)     on the sound's thread, after each timed call of the part, beside USAGE_ADD
//   op1f_guard_sub(part, took)     the same, for a call inside one of this part's own that was counted to another part
//                                  (an effect a pack's rack runs): taken off within the same block
//   op1f_guard_rearm(part)         where the unit gives the part another go (an effect picked again, a wave's row
//                                  picked again), inside the unit's own masked section or before the part's next call:
//                                  `tripped` cleared and its measures begun anew
//   part->tripped                  not 0 once the guard switched the part off: the part's mean cycles a block in the
//                                  blocks that ran over; part->from its mean cycles a block before them; both for the
//                                  unit's line
// and the measuring unit calls op1f_guard_frame once a frame on the display thread (lines, and what each pack held of
// the blocks that ran over, handed to the red box by op1f_lost_cycles for its MOST HELD BY line).
//
// On the PC (OP1F_HOST), a unit compiled without the guard's own source gets stand-ins that do nothing but clear
// `tripped`; the guard's own test defines OP1F_GUARD_UNIT to take the real ones.
//
// Base 77, for PERFS's WHAT HAPPENED (the measuring unit's events, module/build_b75_usage.cpp), on the display thread:
//   op1f_guard_moment(slot, out)   the moment of a trip that switched off a part of `slot`'s pack: the blocks over's
//                                  mean whole, the part's level before and its mean in them, the unit's own rows' means
//                                  in them (from the measuring unit's split of each block, op1f_usage_rows), and the
//                                  packs that held the most of them; trips are given in their order, the oldest of that
//                                  slot not given yet, else its newest. 1 when one is kept, else 0
//   op1f_guard_slow(slot, least, out)   the newest call past `least` cycles of a part of `slot`'s pack (its unit's
//                                  one-call limit): that call, the part's level before it, the whole of its block when
//                                  the measuring unit measured it (else 0), where it ran. 1 when there is one, else 0
// Where: a part's place (OP1F_USAGE_AT_* + 1, 0 not known) at its first call of the block: OP1F_USAGE_AT_EXTRA + the
// extra's sound inside an extra's render, OP1F_USAGE_AT_MASTER before the live render, OP1F_USAGE_AT_ENGINE inside it
// (the sound in play), OP1F_USAGE_AT_AFTER after it.

#ifndef OP1F_BUILD_B76_GUARD_H
#define OP1F_BUILD_B76_GUARD_H

enum { OP1F_GUARD_WORDS = 12, OP1F_GUARD_MOMENT_PACKS = 8 };

struct Op1fGuardPart {
    unsigned slot;                       // the card slot of the part's pack, set by its unit before its first add
    volatile unsigned tripped;           // not 0: switched off by the guard; its mean cycles a block in the blocks over
    unsigned from;                       // with `tripped`: its mean cycles a block in the window before
    unsigned words[OP1F_GUARD_WORDS];    // the guard's own; zero before the part's first add
};

#if defined(OP1F_HOST) && !defined(OP1F_GUARD_UNIT)
static inline void op1f_guard_add(Op1fGuardPart*, unsigned) {}
static inline void op1f_guard_sub(Op1fGuardPart*, unsigned) {}
static inline void op1f_guard_rearm(Op1fGuardPart* part) { part->tripped = 0; part->from = 0; }
#else
extern "C" void op1f_guard_add(Op1fGuardPart* part, unsigned took) OP1F_NAMED("op1f_guard_add");
extern "C" void op1f_guard_sub(Op1fGuardPart* part, unsigned took) OP1F_NAMED("op1f_guard_sub");
extern "C" void op1f_guard_rearm(Op1fGuardPart* part) OP1F_NAMED("op1f_guard_rearm");
#endif
extern "C" void op1f_guard_frame(void) OP1F_NAMED("op1f_guard_frame");

// Base 77 (above). Cycles a block throughout.
struct Op1fGuardMoment {
    unsigned live;                                  // the sound in play in the last block over: 0 to 7 synth 1 to 8, 8 the drum
    unsigned place;                                 // the part's place + 1, 0 when not known
    unsigned total;                                 // the blocks over's mean whole block
    unsigned from, to;                              // the part's level before them, its mean in them
    unsigned unit[4];                               // the unit's rows' means in them: engine, effect, master effect, tape
    unsigned packs;                                 // every pack's parts' means in them together
    unsigned count;                                 // packs in use below, the heaviest first
    unsigned slot[OP1F_GUARD_MOMENT_PACKS];         // their card slots (the part's own among them)
    unsigned held[OP1F_GUARD_MOMENT_PACKS];         // what each held of them
};
struct Op1fGuardSlow {
    unsigned place;                                 // the part's place + 1, 0 when not known
    unsigned whole;                                 // its block's whole, 0 when not measured
    unsigned from;                                  // the part's level before
    unsigned took;                                  // the call
};
extern "C" unsigned op1f_guard_moment(unsigned slot, Op1fGuardMoment* out) OP1F_NAMED("op1f_guard_moment");
extern "C" unsigned op1f_guard_slow(unsigned slot, unsigned least, Op1fGuardSlow* out) OP1F_NAMED("op1f_guard_slow");

#endif
