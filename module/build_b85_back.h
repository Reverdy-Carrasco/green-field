// Base 85: a part the base switched off, given another go by the owner. Nothing here is a pack's to call. Taken in
// after one of the base's card headers, which names OP1F_NAMED.
//
// Until base 84 a stage, a synth engine and a drum engine switched off (by the guard of the unit's whole sound,
// module/build_b76_guard.cpp, or for one call over its unit's one-call limit) stayed off until the next start, and an
// effect or an LFO wave until a pick in its list. From base 85 the owner brings any of them back from PERFS
// (module/build_b75_perfs.cpp), and an effect at a sound's place or the master's also by its own key: the base puts the
// place's on byte to off when it switches the effect off, the unit's own way, and switching the effect on again brings
// it back (module/build_r6d_effects.cpp).
//
// Each unit's own call, on the display thread: every part of the pack in card slot `slot` (op1f_cards_2's) that this
// unit switched off is given another go, its measures begun anew and its guard's part re-armed (op1f_guard_rearm), and
// the red box is told once for each (op1f_lost_back with the reason it was told). A part the guard marked that has not
// gone off yet is switched off first, then brought back. It answers how many parts it brought back (0: none was off).
// An effect run inside another pack's rack counts to the effect's own pack, as the red box and PERFS name it.

#ifndef OP1F_BUILD_B85_BACK_H
#define OP1F_BUILD_B85_BACK_H

#ifndef OP1F_NAMED
#define OP1F_NAMED(x)
#endif

extern "C" unsigned op1f_stages_back(unsigned slot) OP1F_NAMED("op1f_stages_back");     // module/build_r5_stages.cpp
extern "C" unsigned op1f_effects_back(unsigned slot) OP1F_NAMED("op1f_effects_back");   // module/build_r6d_effects.cpp: its places and its rack runs
extern "C" unsigned op1f_engines_back(unsigned slot) OP1F_NAMED("op1f_engines_back");   // module/build_r6d_engines.cpp
extern "C" unsigned op1f_drums_back(unsigned slot) OP1F_NAMED("op1f_drums_back");       // module/build_b63_drum_voices.cpp
extern "C" unsigned op1f_lfos_back(unsigned slot) OP1F_NAMED("op1f_lfos_back");         // module/build_r11_lfos.cpp

#endif
