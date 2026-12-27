// Base 70: the lost-place unit's names for the base's other units (module/build_b70_lost.cpp). Nothing here is a pack's
// to call. Taken in after one of the base's card headers, which names OP1F_NAMED.
//
// The stages unit (module/build_r5_stages.cpp) and the memory unit (module/build_r5_memory.cpp) tell the unit, on the
// display thread, at the points where they say their lines (base 76: and the effects, LFO, engines and drum voices
// units, at their lines of a part switched off):
//   op1f_lost_add(slot, pack, why)              an ask of a pack lost its place, or (base 76) one part of it was switched
//                                               off: `slot` is its card's slot of op1f_cards_2, `pack` the card's name
//                                               (sixteen bytes, zero padded), `why` one of the reasons below
//   op1f_lost_hold(slot, pack, cycles, bytes)   an ask of a pack was taken in: a stage's declared cycles a block (no unit
//                                               tells these since base 76), or the bytes of a block of working memory
//                                               given to it
// Base 76: and, at any frame:
//   op1f_lost_cycles(slot, pack, cycles)        what a pack held of the blocks that ran over, by the guard's measure
//                                               (module/build_b76_guard.cpp), in cycles a block: set, not added; once
//                                               told, the declared cycles of op1f_lost_hold count no more for that pack
//   op1f_lost_back(slot, why)                   one part of the pack lost for `why` is back in: told once for each part
//                                               that comes back. The unit counts the parts by slot and reason (each add
//                                               one more, each back one less); a reason stands while its count is above 0
// The reasons:
//   OP1F_LOST_BUDGET      a part switched off by the guard of the unit's whole sound (module/build_b76_guard.h): the sound
//                         ran out of time while it played and this part grew or took the most. Base 85: any such part comes
//                         back from PERFS (module/build_b75_perfs.cpp, module/build_b85_back.h), an effect also by its own
//                         on/off key; an effect or an LFO wave also when it is picked again
//   OP1F_LOST_TOO_MANY    a stage left aside: it would be the seventeenth
//   OP1F_LOST_MEMORY      a memory ask at the start refused: for room, too large, or the sixty-fifth
//   OP1F_LOST_FORM        a stage or a memory ask left aside for its form: its name, its table, a stage's cost
//   OP1F_LOST_SLOW        a stage, an engine or a drum engine switched off: one call (an engine's render) over its one-call
//                         limit. Base 85: it comes back from PERFS, no longer only at the next start
//   OP1F_LOST_ITS_MEMORY  a stage left aside because its memory was refused: the memory unit has said why already, so
//                         this names the pack and says nothing of what ran out
//   OP1F_LOST_SLOW_PICK   base 76: an effect or an LFO wave switched off: one call over the one-call limit. It comes back
//                         when it is picked again, and (base 85) from PERFS, an effect also by its own on/off key

//
// Base 77: op1f_lost_add is the unit's call op1f_lost_told with the kind of the unit that tells, taken from that unit's
// own source name (__BASE_FILE__), so that the units take this header in unchanged: 1 the stages unit, 2 the effects
// unit, 3 the engines unit, 4 the drum voices unit, 5 the LFO unit (module/build_b75_usage_add.h's kinds), 6 the memory
// unit, 0 another. The lost-place unit hands each one on to the measuring unit's events (module/build_b75_usage.cpp),
// which PERFS's WHAT HAPPENED shows.

#ifndef OP1F_BUILD_B70_LOST_H
#define OP1F_BUILD_B70_LOST_H

enum { OP1F_LOST_BUDGET = 1, OP1F_LOST_TOO_MANY = 2, OP1F_LOST_MEMORY = 3, OP1F_LOST_FORM = 4, OP1F_LOST_SLOW = 5,
       OP1F_LOST_ITS_MEMORY = 6, OP1F_LOST_SLOW_PICK = 7 };                // base 76: SLOW_PICK, the last
enum { OP1F_LOST_KIND_MEMORY = 6 };                                         // base 77: the memory unit's kind

#ifdef __BASE_FILE__
#define OP1F_LOST_FILE __BASE_FILE__
#else
#define OP1F_LOST_FILE ""                               // a compiler without it (the PC's tests): kind 0
#endif
constexpr bool op1f_lost_starts(const char* s, const char* w) { return *w == 0 || (*s == *w && op1f_lost_starts(s + 1, w + 1)); }
constexpr bool op1f_lost_has(const char* s, const char* w) { return op1f_lost_starts(s, w) || (*s != 0 && op1f_lost_has(s + 1, w)); }
constexpr unsigned op1f_lost_kind(const char* f) {     // the same names as op1f_usage_kind, and the memory unit's
    return op1f_lost_has(f, "build_r5_stages") ? 1u : op1f_lost_has(f, "build_r6d_effects") ? 2u : op1f_lost_has(f, "build_r6d_engines") ? 3u
         : op1f_lost_has(f, "build_b63_drum_voices") ? 4u : op1f_lost_has(f, "build_r11_lfos") ? 5u
         : op1f_lost_has(f, "build_r5_memory") ? (unsigned)OP1F_LOST_KIND_MEMORY : 0u;
}

// `host`: the card slot of the pack whose rack ran the part (an effect run inside another pack's train), 0xff none.
extern "C" void op1f_lost_told(unsigned slot, const char* pack, unsigned why, unsigned kind, unsigned host) OP1F_NAMED("op1f_lost_told");   // base 77
static inline void op1f_lost_add(unsigned slot, const char* pack, unsigned why, unsigned host = 0xffu) {
    enum : unsigned { HERE = op1f_lost_kind(OP1F_LOST_FILE) };
    op1f_lost_told(slot, pack, why, HERE, host);
}
extern "C" void op1f_lost_hold(unsigned slot, const char* pack, unsigned cycles, unsigned bytes) OP1F_NAMED("op1f_lost_hold");
extern "C" void op1f_lost_cycles(unsigned slot, const char* pack, unsigned cycles) OP1F_NAMED("op1f_lost_cycles");   // base 76
extern "C" void op1f_lost_back(unsigned slot, unsigned why) OP1F_NAMED("op1f_lost_back");                              // base 76
// Base 85: for PERFS (module/build_b75_perfs.cpp), on the display thread: 1 when the pack in `slot` has at least one part
// switched off that can come back (its count for OP1F_LOST_BUDGET, OP1F_LOST_SLOW or OP1F_LOST_SLOW_PICK above 0), else
// 0. An ask left aside at the start (TOO_MANY, MEMORY, FORM, ITS_MEMORY) does not count: it needs a start.
extern "C" unsigned op1f_lost_can_back(unsigned slot) OP1F_NAMED("op1f_lost_can_back");

#endif
