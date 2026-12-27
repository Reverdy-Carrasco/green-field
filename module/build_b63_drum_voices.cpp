// Base 63: a drum engine that sounds. A pack's drum engine (base 43, module/build_r21_drum.cpp) whose head says
// OP1F_DRUM_ENGINE_VOICES plays the drum sound's voices itself (module/build_r6e_card.h, "Base 63: a drum engine that
// sounds", says the interface and its rules).
//
// Base 76: nothing is switched off for what a pack declares (the owner's rule, 2026-12-13). A drum engine that sounds
// is switched off until the next start for one of two things only: one render that takes more than OP1F_ENGINE_OFF, at
// once, as before; or the guard of the unit's whole sound (module/build_b76_guard.h) choosing it, when the sound's
// blocks run out of time while it plays and its cost grew or took the most. Each engine's record holds its part of the guard
// (its pack's card slot set at the first frame), every render is told to it beside its pack's usage, and a render finds
// the guard's choice and switches the engine off the unit's own way, not called, silent. The rule of bases 75 and
// before (OP1F_STAGE_OVER_CALLS renders in a second over twice the cost declared and over it and
// OP1F_STAGE_CYCLES_SPARE) is gone: the declared cost is said in the first frame's line and the period's line counts
// the renders over it, nothing more. The display thread's line of each engine switched off names its pack in the red
// box too (op1f_lost_add: OP1F_LOST_BUDGET for the guard's, OP1F_LOST_SLOW for one render's). No engine was given
// another go before the next start until base 85 (below).
//
// Base 85: a drum engine switched off, by one render or by the guard, may be given another go from PERFS
// (op1f_drums_back, module/build_b85_back.h): "until the next start" above means until then or until that go. Its
// measures and its guard's part are begun anew, the voices handed to it are owed a `reset` and handed over fresh, as a
// swap hands them, so that it resumes on nothing it held when it went off, and `off` is cleared last. The engine keeps
// the reason its off line told the red box (`lost`), and the box is told it is back (op1f_lost_back) once for each
// engine that comes back after its off line was said. Its line says it is back.
//
// Base 65: more values (module/build_r6e_card.h, "Base 65: more values"; the unit module/build_b64_more.cpp). A table of
// OP1F_DRUM_VOICES_MORE_BYTES passes the check as one of 48: its tail is the more values unit's to judge. A voice's
// render asks that unit for the slot's more values (place OP1F_PLACE_DRUM + slot, at the drum's block count) and hands
// an Op1fDrumVoiceBlockMore when it answers more than 0, else the 56-byte block as before. The drum unit tells a drum
// slot's ride through op1f_drum_voices_ride (its frame, the display thread), which finds the table the slot rides and
// tells the more values unit.
//
// Where it meets the firmware. The drum, like the synth (level 9, module/build_r6d_engines.cpp), plays its notes on
// voice objects: eight words at 0x84a03c64, one object each, which the drum's voice factory (0x8f01150c) fills for the
// drum type of the sound being built and the slot whose sample they play. Once a block the drum's audio stage takes each
// voice the note side has marked busy (a byte a voice from 0x11902de4), writes the voice's velocity and its pitch steps
// into the words the synth's voices read too (0x11903c00, and 0x11903c04 on), and calls through the object's first
// word, its table: +0x8 render (object, out, the struck key's eight words as this block plays them), where `out` takes
// 128 stereo frames, left and right in turn; then +0x10, whose answer 0 frees the voice. The note side calls +0xc start
// (object, the key's record) for a new note, +0x14 release for the key let go, +0x18 cut for the play mode group's choke,
// and asks +0x10 when it looks for a free voice. +0x0 and +0x4 are destructors no code calls on these objects; +0x1c to
// +0x28 are small answers that touch no object, which the base copies from the drum sampler's table. The struck key of
// voice v is the word at 0x11903560 + 4 v; the drum slot whose voices are built, 0x84a01528; a drum slot's engine type,
// 0x11904734 + 4 slot (9 the drum sampler). Every address was read in OS 1.7.3+0 (its four factory callers, the stage,
// the note side's three calls) and its use proven in the emulator before this unit was written.
//
// What this unit does, by where it runs:
//   the registration (op1f_drum_voices_check, called by the drum unit as it registers an engine): the table of an engine
//       that sounds held to its rules, as level 9 holds an engine's; no line
//   a drum's voices built (op1f_drum_voices_built, from the factory's entry, module/build_b63_drum_voices.s, after the
//       firmware's factory has returned; the audio thread, the key thread or the start's): when the slot built plays
//       the drum sampler and rides an engine that sounds, the base's eight objects take the places of the drum
//       sampler's, each fresh. Nothing called, no line
//   a block (the audio thread, the base's objects): the pack's `render` for a voice whose slot rides an engine that
//       sounds, with its memory, timed (Base 76: and told to the guard, see above); silence for every other, which
//       then frees the voice
//   a note's start, release and cut (the note's thread, or the audio thread inside its block): counted inside a mask
//   a frame (the display thread, op1f_drum_voices_frame, from the drum unit's frame): the start's work (the table, the
//       memory), the swap from the display thread both ways (a ride begun or ended by a pick, which builds nothing), the
//       `reset` calls, the lines
//
// The threads. The registration on the start's thread; a build on any; a block on the audio thread; a note on its own;
// the frame on the display thread. What another thread writes is single words, or a few words inside a short mask.
// Nothing here says a line but from the display thread; nothing waits; nothing is divided by a number that is not a
// power of two; nothing is multiplied in 64 bits. With no engine that sounds, the factory's entry tests one word and
// nothing of this unit runs on the audio thread. Compiled for the PC with OP1F_HOST defined, by a harness
// (tools/tests/host/drum_voices_test.cpp) that defines the stand-ins named below before it takes this file in.

#include "build_r6e_card.h"
#include "build_b64_more.h"                             // base 65: the more values unit's ride and hand
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H                            // Base 76: so that build_r3_base.h brings what the base's units share and not level 5's words again
#endif
#include "build_r3_base.h"                              // Base 76: op1f_cards_2, for the pack's name in the red box
#include "build_b76_guard.h"                            // Base 76: the guard of the unit's whole sound: an engine's part (stand-ins on the PC)
#include "build_b70_lost.h"                             // Base 76: the red box's reasons, for an engine switched off
#include "build_b85_back.h"                             // Base 85: op1f_drums_back, an engine switched off given another go

typedef unsigned int u32;
typedef unsigned char u8;

#ifdef OP1F_HOST
// The harness's stand-ins: the firmware's words, the masks, the clock, the memory and the drum unit's answers.
#define VOICE_WORD(v) mock_voice_words[v]
#define BUSY_BYTE(v) mock_busy[v]
#define KEY_WORD(v) mock_keys[v]
#define BUILT_SLOT_WORD mock_built_slot
#define TYPE_WORD(s) mock_types[s]
#define VELOCITY_WORD mock_velocity
#define PITCH_WORD mock_pitch
#define PERIOD_WORD mock_period
#define TRANSPORT_WORD mock_transport
#define EXTRA_NOW mock_extra_now
#define STOCK_TABLE_WORD(w) mock_stock_table[w]
#define MASK_OFF(mask) ((mask) = mock_mask_off())
#define MASK_ON(mask) mock_mask_on(mask)
#define BARRIER()
#define DRUM_TICK mock_drum_tick
static inline u32 cycles_now() { return mock_cycles(); }
#else
#define VOICE_WORD(v) (((volatile u32*)0x84a03c64u)[v])       // the drum's eight voice objects
#define BUSY_BYTE(v) (((volatile u8*)0x11902de4u)[v])         // not 0 while voice v is busy: the stage renders it
#define KEY_WORD(v) (((volatile u32*)0x11903560u)[v])         // the key (0 to 23) voice v plays
#define BUILT_SLOT_WORD (*(volatile u32*)0x84a01528u)         // the drum slot the voices were built for
#define TYPE_WORD(s) (((volatile u32*)0x11904734u)[s])        // a drum slot's engine type (9 the drum sampler)
#define VELOCITY_WORD (*(volatile u32*)0x11903c00u)           // the velocity of the voice whose block it is, written before its render
#define PITCH_WORD (*(volatile u32*)0x11903c04u)              // its pitch step, 128 times the same word: the first is read
#define PERIOD_WORD (*(volatile u32*)0x84d20e80u)             // samples a 96th of a beat at 44,100 a second, times 2^18
#define TRANSPORT_WORD (*(volatile u32*)0x11905a04u)          // not 0 while the tape plays
#define EXTRA_NOW op1f_extra_now                              // base 59's extras (module/build_b59_extra.cpp): an extra's sound + 1 while it is swapped in, else 0
#define STOCK_TABLE_WORD(w) (((volatile u32*)0x848cb728u)[w]) // the drum sampler's voice table, eleven words
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#define BARRIER() asm volatile("" : : : "memory")
static inline u32 cycles_now() {
    u32 c;
    asm volatile("%0 = CYCLES;" : "=d"(c) : : "memory");
    return c;
}
// Base 65: the effects unit's count of the instrument's blocks (module/build_r6d_base.h names it for the units that read
// base 29's header), [1] the drum's: the tick the more values unit keys its moves on. Weak: 0 where it is not linked.
extern "C" volatile unsigned op1f_effects_wave_ticks[2] OP1F_NAMED("op1f_effects_wave_ticks") __attribute__((weak));
#define DRUM_TICK (&op1f_effects_wave_ticks != 0 ? op1f_effects_wave_ticks[1] : 0u)
#endif

static const u32 STOCK_TABLE = 0x848cb728u;            // the drum sampler's voice table: its objects' first word

// The base's shared names this unit uses (module/build_r5_base.h): the memory for the base's own use.
extern "C" int op1f_memory_more(unsigned bytes, unsigned align, const char* whose) OP1F_NAMED("op1f_memory_more");
extern "C" void* op1f_memory_block(int handle) OP1F_NAMED("op1f_memory_block");
extern "C" const char* op1f_memory_refusal() OP1F_NAMED("op1f_memory_refusal");

// The drum unit's answers (module/build_r21_drum.cpp): which engine a drum slot rides (-1 none), the count, an ask.
extern "C" int op1f_drum_engine_on(unsigned slot) OP1F_NAMED("op1f_drum_engine_on");
extern "C" unsigned op1f_drum_engine_count() OP1F_NAMED("op1f_drum_engine_count");
extern "C" const Op1fAsk* op1f_drum_engine_ask(unsigned e, unsigned* card_slot) OP1F_NAMED("op1f_drum_engine_ask");

// The mark of a base that lets a drum engine sound (a constant 1).
const unsigned op1f_drum_voices_1 = 1;

// Not 0 once an engine that sounds is registered: the factory's entry reads it.
extern "C" volatile unsigned op1f_drum_voices_awake OP1F_NAMED("op1f_drum_voices_awake");
volatile unsigned op1f_drum_voices_awake;

enum {
    SLOTS = 8, VOICES = OP1F_DRUM_VOICES, KEYS = OP1F_DRUM_KEYS, DRUMS = OP1F_DRUM_ENGINES_MOST, TABLE_WORDS = 11,
    DRUM_SAMPLER = 9, FRAMES = 128, RATE = 88200, TABLE_BYTES = 48, BLOCK_BYTES = 56, ALIGN_LEAST = 4,
    PERIOD_FRAMES = 1024, SAID_ONE_BY_ONE = 16
};
static_assert(sizeof(Op1fDrumVoices) == TABLE_BYTES && sizeof(Op1fDrumVoiceBlock) == BLOCK_BYTES, "base 63's tables as the header has them");
static const u32 CYCLES_MOST = (u32)OP1F_ENGINE_CYCLES_MOST, CYCLES_OFF = (u32)OP1F_ENGINE_OFF,
                 VOICE_MOST = (u32)OP1F_ENGINE_VOICE_MOST, ALIGN_MOST = (u32)OP1F_MEMORY_ALIGN_MOST,
                 FLAGS_KNOWN = (u32)OP1F_ENGINE_STEREO | (u32)OP1F_DRUM_ENGINE_VOICES;

static const char LOG_FILE[] = "../src/main/op1f_drum_voices.cpp";

// ---------------------------------------------------------------- the registration's check

static int inside(u32 at, const Op1fCardSlot* slot, u32 bytes) {
    return at >= slot->first && at < slot->end && slot->end - at >= bytes;
}

static int function_in(u32 f, const Op1fCardSlot* slot) {
    return inside(f, slot, 2u) && (f & 1u) == 0;
}

// 0 when the table of an engine that sounds is in order, else a number not 0 (the drum unit says one line for any).
extern "C" unsigned op1f_drum_voices_check(const Op1fAsk* ask, const Op1fCardSlot* slot) OP1F_NAMED("op1f_drum_voices_check");
extern "C" unsigned op1f_drum_voices_check(const Op1fAsk* ask, const Op1fCardSlot* slot) {
    const Op1fDrumVoices* t = (const Op1fDrumVoices*)ask->what;
    if (t == 0 || ask->bytes < (u32)TABLE_BYTES || !inside((u32)t, slot, (u32)TABLE_BYTES) || ((u32)t & 3u) != 0) return 1;
    if (t->head.bytes != ask->bytes || (t->head.flags & ~FLAGS_KNOWN) != 0) return 2;
    if (t->render == 0 || !function_in((u32)t->render, slot)) return 3;
    if (t->reset != 0 && !function_in((u32)t->reset, slot)) return 4;
    if (t->cycles < 1u || t->cycles > CYCLES_MOST) return 5;
    if (t->voice_bytes > VOICE_MOST) return 6;
    u32 align = t->voice_align;
    if (t->voice_bytes != 0 && (align < (u32)ALIGN_LEAST || align > ALIGN_MOST || (align & (align - 1u)) != 0)) return 7;
    return 0;
}

// ---------------------------------------------------------------- the engines that sound

enum { NONE = 0, CLEARING = 1, READY = 2, REFUSED = 3 };

struct Budget {
    volatile u32 off;                                  // switched off until the next start (Base 85: or its next go)
    u32 off_cycles;                                    // the one render that took more than OP1F_ENGINE_OFF
    volatile u32 off_guard;                            // Base 76: 1 when the guard switched it off (its figures in `guard`)
    Op1fGuardPart guard;                               // Base 76: the engine's part of the guard
};

struct Engine {
    const Op1fDrumVoices* table;                       // 0: the engine does not sound (a page alone)
    u32 card;                                          // its card's slot
    u32 cycles, stride;                                // the cost declared (the period's line counts over it); a voice's memory, aligned
    u8* state;                                         // the eight voices' memory, or 0
    int handle;
    volatile u32 memory;                               // NONE, CLEARING, READY, REFUSED
    volatile u32 renders, sum, most, over;             // this period's: the audio thread writes, the display thread reads and clears masked
    Budget budget;                                     // the audio thread's
    u32 off_said;
    u32 lost;                                          // Base 85: the red box's reason told at the off line (0 none): the display thread's
};
static Engine engines[DRUMS];
static u32 engine_count;                               // the drum unit's count, taken at the first frame

// One of the base's eight voice objects. The firmware reads its first word only, as the table it calls through.
struct Voice {
    const void* const* table;
    u32 stock;                                         // the drum sampler's object it stands in for, given back at the swap out
    u32 voice;                                         // 0 to 7
    volatile u32 slot;                                 // the drum slot it was swapped in for
    volatile int engine;                               // the engine it was handed to, -1 none
    volatile u32 begins, ends, cuts;                   // counted by start, release and cut, inside a mask
    u32 seen_begins, seen_ends, seen_cuts;             // what its last render saw
    volatile u32 fresh;                                // set by a swap, taken by the next render
    volatile u32 due;                                  // a `reset` is owed before the next render
    volatile u32 sounding;                             // +0x10's answer: set by start, then each render's answer
};
static const void* voice_table[TABLE_WORDS];          // made at the first frame: the base's seven, the drum sampler's other four
static volatile u32 table_ready;
static Voice voices[VOICES];

static struct {
    u32 first;                                         // the first frame's work done
    u32 frames;
    volatile u32 swaps, outs;                          // swaps in, swaps out, counted
    u32 said_swaps, said_outs, lines;
} unit;

static u32 put(char* out, u32 at, u32 room, const char* text) {
    while (*text && at + 1u < room) out[at++] = *text++;
    out[at] = 0;
    return at;
}

// The engine that sounds which slot `slot` rides, or 0.
static Engine* engine_of_slot(u32 slot, int* number) {
    int e = op1f_drum_engine_on(slot);
    *number = e;
    if (e < 0 || (u32)e >= engine_count) return 0;
    Engine* g = &engines[e];
    return g->table != 0 ? g : 0;
}

// ---------------------------------------------------------------- the voice objects, on the firmware's threads

// Base 75: each pack's cycles on the sound's thread, a running total by its card's slot, the measuring unit's to read
// (module/build_b75_usage.cpp): one add a call.
#ifndef OP1F_HOST
#include "build_b75_usage_add.h"                    // the slot's total and its heaviest block
#define USAGE_ADD(slot, took) op1f_usage_add(slot, took)
#define USAGE_SUB(slot, took) op1f_usage_sub(slot, took)
#else
#define USAGE_ADD(slot, took) ((void)0)
#define USAGE_SUB(slot, took) ((void)0)
#endif
// Base 76: the red box told of an engine switched off, on the display thread (module/build_b70_lost.cpp); on the PC, nothing.
// Base 85: and told that one is back; on the PC, the harness's LOST_BACK when it names one, else nothing.
#ifndef OP1F_HOST
#define LOST_ADD(slot, pack, why) op1f_lost_add(slot, pack, why)
#define LOST_BACK(slot, why) op1f_lost_back(slot, why)
#else
#define LOST_ADD(slot, pack, why) ((void)0)
#ifndef LOST_BACK
#define LOST_BACK(slot, why) ((void)(slot), (void)(why))
#endif
#endif

// Base 75: how many of a slot's drum engines sound, and the bytes of their voices' memory held now, for the measuring
// unit (module/build_b75_usage.cpp). The display thread.
extern "C" u32 op1f_drums_usage(u32 slot, u32* bytes) OP1F_NAMED("op1f_drums_usage");
extern "C" u32 op1f_drums_usage(u32 slot, u32* bytes) {
    u32 parts = 0;
    for (u32 k = 0; k < (u32)DRUMS; ++k) {
        const Engine* e = &engines[k];
        if (e->table == 0 || e->card != slot) continue;
        ++parts;
        if (e->memory == (u32)READY) *bytes += (u32)VOICES * e->stride;
    }
    return parts;
}

// A render's figures for the period's line (`over`: the renders past the cost declared, counted, never a reason to
// switch off), and the one render past the unit's one-call limit, which switches the engine off at once. Base 76: the
// rule of renders over twice the cost declared within a second is gone; the guard measures the rest.
static void account(Engine* e, u32 took) {
    Budget* b = &e->budget;
    u32 sum = e->sum + took;
    e->sum = sum < took ? 0xffffffffu : sum;
    ++e->renders;
    if (took > e->most) e->most = took;
    if (took > e->cycles) ++e->over;
    if (took > CYCLES_OFF) {
        b->off_cycles = took;
        b->off = 1;
    }
}

// Base 65: a render's more values and its block (the audio thread's alone): one room for the unit, since renders never
// nest, so that the 320 bytes are not on the audio thread's stack beside the pack's render.
static int render_more[OP1F_MORE_MOST];
static Op1fDrumVoiceBlockMore render_block;

// +0x8, the audio thread: (the object, the voice's 128 stereo frames, the struck key's eight words of the block).
static u32 voice_render(Voice* self, int* out, const u32* words) {
    int number;
    Engine* e = engine_of_slot(self->slot & 7u, &number);
    if (e != 0 && e->budget.guard.tripped != 0 && !e->budget.off) {                 // Base 76: the guard chose it: switched off
        e->budget.off_guard = 1;                                                    // until the next start (Base 85: or its next go), the mark first
        e->budget.off = 1;
    }
    if (e == 0 || number != self->engine || e->budget.off || e->memory != (u32)READY || self->due) {
        for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) out[k] = 0;                     // away, another's, switched off, no memory, a reset owed
        self->sounding = 0;                                                         // the unit frees the voice
        return 0;
    }
    u32 b = self->begins, n = self->ends, c = self->cuts, events = 0;
    if (b != self->seen_begins) events |= (u32)OP1F_VOICE_BEGINS;
    if (n != self->seen_ends) events |= (u32)OP1F_VOICE_ENDS;
    if (c != self->seen_cuts) events |= (u32)OP1F_VOICE_CUT;
    self->seen_begins = b;
    self->seen_ends = n;
    self->seen_cuts = c;
    if (self->fresh) {
        events |= (u32)OP1F_VOICE_FRESH;
        self->fresh = 0;
    }
    // Base 65: the slot's more values, asked only of a table long enough to have them, into the unit's room, and the
    // block there too.
    int* more = render_more;
    u32 more_count = 0, slot = self->slot & 7u;
    if (e->table->head.bytes >= (u32)OP1F_DRUM_VOICES_MORE_BYTES && &op1f_more_hand != 0)
        more_count = op1f_more_hand((u32)OP1F_PLACE_DRUM + slot, (u32)OP1F_MORE_ENGINE, e->table, DRUM_TICK, more);
    Op1fDrumVoiceBlockMore& whole = render_block;
    Op1fDrumVoiceBlock& block = whole.block;
    block.bytes = more_count ? (u32)OP1F_DRUM_VOICE_MORE_BYTES : (u32)BLOCK_BYTES;
    whole.more = more_count ? more : 0;
    whole.more_count = more_count;
    block.slot = slot;
    block.voice = self->voice;
    block.frames = FRAMES;
    block.rate = RATE;
    block.out = out;
    block.values = (const int*)words;
    block.step = PITCH_WORD;
    block.velocity = (int)VELOCITY_WORD;
    block.events = events;
    block.period = PERIOD_WORD;
    block.playing = TRANSPORT_WORD != 0 ? 1u : 0u;
    block.state = e->table->voice_bytes ? (void*)(e->state + e->stride * self->voice) : 0;
    u32 key = KEY_WORD(self->voice);
    block.key = key < (u32)KEYS ? key : (u32)KEYS - 1u;
    u32 began = cycles_now();
    u32 answer = e->table->render(&block);
    u32 took = cycles_now() - began;
    account(e, took);
    USAGE_ADD(e->card, took);                                                       // base 75
    op1f_guard_add(&e->budget.guard, took);                                         // Base 76: the engine's part of the guard
    if ((e->table->head.flags & (u32)OP1F_ENGINE_STEREO) == 0)                      // one channel: put on both sides, from the end
        for (u32 k = (u32)FRAMES; k-- > 0;) {
            int v = out[k];
            out[2u * k] = v;
            out[2u * k + 1u] = v;
        }
    self->sounding = answer != 0 ? 1u : 0u;
    return 0;
}

// +0xc, +0x14, +0x18: a note begins, is let go or is cut on the voice (the note's thread, or the audio thread).
static u32 voice_start(Voice* self, const u32* record) {
    (void)record;
    u32 mask;
    MASK_OFF(mask);
    self->begins = self->begins + 1u;
    self->sounding = 1;                                                             // busy until its first render answers
    MASK_ON(mask);
    return 0;
}

static u32 voice_release(Voice* self) {
    u32 mask;
    MASK_OFF(mask);
    self->ends = self->ends + 1u;
    MASK_ON(mask);
    return 0;
}

static u32 voice_cut(Voice* self) {
    u32 mask;
    MASK_OFF(mask);
    self->cuts = self->cuts + 1u;
    MASK_ON(mask);
    return 0;
}

// +0x10, any thread: not 0 while the voice sounds.
static u32 voice_sounding(Voice* self) {
    return self->sounding;
}

// +0x0 and +0x4: no code of the firmware's calls them on these objects; they return.
static u32 voice_destroy(Voice* self, u32 a, u32 b) {
    (void)a;
    (void)b;
    return (u32)self;
}

// Every one of the eight words holds a drum sampler's object.
static int eight_are_stock() {
    for (u32 v = 0; v < (u32)VOICES; ++v) {
        u32 o = VOICE_WORD(v);
        if (o == 0 || *(volatile u32*)o != STOCK_TABLE) return 0;
    }
    return 1;
}

static int eight_are_ours() {
    for (u32 v = 0; v < (u32)VOICES; ++v)
        if (VOICE_WORD(v) != (u32)&voices[v]) return 0;
    return 1;
}

// The base's eight objects put into the eight words for `slot` and engine `number`, each taking the drum sampler's
// object it replaces, fresh; only when the eight hold the drum sampler's objects, all inside one mask. A note sounding
// on the drum sampler ends: its voice renders silence once, which frees it. No call, no line.
static u32 swap_in(u32 slot, int number) {
    const Engine* e = &engines[number];
    u32 due = e->table->reset != 0 ? 1u : 0u;
    u32 done = 0, mask;
    MASK_OFF(mask);
    if (table_ready && eight_are_stock()) {
        for (u32 v = 0; v < (u32)VOICES; ++v) {
            Voice* o = &voices[v];
            o->table = voice_table;
            o->stock = VOICE_WORD(v);
            o->voice = v;
            o->slot = slot;
            o->engine = number;
            o->seen_begins = o->begins;
            o->seen_ends = o->ends;
            o->seen_cuts = o->cuts;
            o->fresh = 1;
            o->due = due;
            o->sounding = 0;
            VOICE_WORD(v) = (u32)o;
        }
        unit.swaps = unit.swaps + 1u;
        done = 1;
    }
    MASK_ON(mask);
    return done;
}

// The drum sampler's objects given back, and every voice marked free, so that none of them takes up a note it held
// before the swap in. Only while the eight words hold ours.
static void swap_out() {
    u32 mask;
    MASK_OFF(mask);
    if (eight_are_ours()) {
        for (u32 v = 0; v < (u32)VOICES; ++v) {
            VOICE_WORD(v) = voices[v].stock;
            BUSY_BYTE(v) = 0;
            voices[v].engine = -1;
        }
        unit.outs = unit.outs + 1u;
    }
    MASK_ON(mask);
}

// The voices handed to another engine on the same slot (a pick of another engine that sounds), fresh.
static void hand_over(u32 slot, int number) {
    const Engine* e = &engines[number];
    u32 due = e->table->reset != 0 ? 1u : 0u, mask;
    MASK_OFF(mask);
    if (eight_are_ours())
        for (u32 v = 0; v < (u32)VOICES; ++v) {
            Voice* o = &voices[v];
            o->slot = slot;
            o->engine = number;
            o->fresh = 1;
            o->due = due;
        }
    MASK_ON(mask);
}

// From the factory's entry (module/build_b63_drum_voices.s) after the firmware's factory has returned, while an engine
// that sounds is registered: the type it built, where it put the eight objects and the slot.
extern "C" void op1f_drum_voices_built(unsigned type, unsigned where, unsigned slot) OP1F_NAMED("op1f_drum_voices_built");
extern "C" void op1f_drum_voices_built(unsigned type, unsigned where, unsigned slot) {
    if (type != (u32)DRUM_SAMPLER || slot >= (u32)SLOTS || where != (u32)&VOICE_WORD(0)) return;
    if (EXTRA_NOW != 0) return;                                                // an extra's build: the base's eight are the unit's own sound's
    int number;
    if (engine_of_slot(slot, &number) == 0) return;
    swap_in(slot, number);
}

// For the extra sounds unit (module/build_b59_extra.cpp), on the audio thread: 1 while drum slot `slot` rides an engine
// that sounds, else 0. The base's eight objects play the unit's own drum sound only, so such a sound is no extra.
extern "C" unsigned op1f_drum_voices_rides(unsigned slot) OP1F_NAMED("op1f_drum_voices_rides");
extern "C" unsigned op1f_drum_voices_rides(unsigned slot) {
    if (!op1f_drum_voices_awake || slot >= (u32)SLOTS) return 0;
    int number;
    return engine_of_slot(slot, &number) != 0 ? 1u : 0u;
}

// Base 65: drum slot `slot`'s ride told to the more values unit (module/build_b64_more.h), from the drum unit's frame
// (the display thread) where it writes or reads the slot's member: `how` OP1F_MORE_PICKED or OP1F_MORE_LOADED, with the
// table of the engine the slot rides now (a drum engine of a page alone too: the unit finds it has none), or 0 when it
// rides none or plays another engine than the drum sampler.
extern "C" void op1f_drum_voices_ride(unsigned slot, unsigned how) OP1F_NAMED("op1f_drum_voices_ride");
extern "C" void op1f_drum_voices_ride(unsigned slot, unsigned how) {
    if (slot >= (u32)SLOTS || &op1f_more_ride == 0) return;
    int e = op1f_drum_engine_on(slot);
    const Op1fAsk* a = e >= 0 ? op1f_drum_engine_ask((u32)e, 0) : 0;
    op1f_more_ride((u32)OP1F_PLACE_DRUM + slot, (u32)OP1F_MORE_ENGINE, a != 0 ? a->what : 0, how);
}

// ---------------------------------------------------------------- the frame

static void make_table() {
    for (u32 w = 0; w < (u32)TABLE_WORDS; ++w) voice_table[w] = (const void*)STOCK_TABLE_WORD(w);
    voice_table[0] = (const void*)&voice_destroy;
    voice_table[1] = (const void*)&voice_destroy;
    voice_table[2] = (const void*)&voice_render;
    voice_table[3] = (const void*)&voice_start;
    voice_table[4] = (const void*)&voice_sounding;
    voice_table[5] = (const void*)&voice_release;
    voice_table[6] = (const void*)&voice_cut;
    BARRIER();
    table_ready = 1;
}

static void give_memory(Engine* e, u32 number) {
    if (e->table->voice_bytes == 0) {
        e->state = 0;
        BARRIER();
        e->memory = READY;
        return;
    }
    char whose[48];
    u32 at = put(whose, 0, 48, "the eight voices of '");
    at = put(whose, at, 48, e->table->head.name);
    put(whose, at, 48, "'");
    e->handle = op1f_memory_more((u32)VOICES * e->stride, e->table->voice_align, whose);
    if (e->handle <= 0) {
        e->memory = REFUSED;
        op1f_log(1, LOG_FILE, 2, "drum voices: '%s' has no room for its eight voices: %s", e->table->head.name, op1f_memory_refusal());
        return;
    }
    e->memory = CLEARING;
    (void)number;
}

static void poll_memory(Engine* e) {
    if (e->memory != (u32)CLEARING) return;
    void* block = op1f_memory_block(e->handle);
    if (block == 0) return;
    e->state = (u8*)block;
    BARRIER();
    e->memory = READY;
}

static void first_frame() {
    unit.first = 1;
    u32 n = op1f_drum_engine_count();
    if (n > (u32)DRUMS) n = DRUMS;
    u32 sounding = 0;
    for (u32 k = 0; k < n; ++k) {
        u32 card = 0;
        const Op1fAsk* a = op1f_drum_engine_ask(k, &card);
        if (a == 0 || a->bytes < (u32)TABLE_BYTES) continue;
        const Op1fDrumVoices* t = (const Op1fDrumVoices*)a->what;
        if ((t->head.flags & (u32)OP1F_DRUM_ENGINE_VOICES) == 0) continue;           // a page alone: base 43's engine
        Engine* e = &engines[k];
        e->table = t;
        e->card = card;
        e->budget.guard.slot = card;                                                // Base 76: before the engine's first render
        e->cycles = t->cycles;
        u32 align = t->voice_align < (u32)ALIGN_LEAST ? (u32)ALIGN_LEAST : t->voice_align;
        e->stride = (t->voice_bytes + align - 1u) & ~(align - 1u);
        give_memory(e, k);
        if (sounding < (u32)SAID_ONE_BY_ONE)
            op1f_log(3, LOG_FILE, 1, "drum voices: '%s' plays the drum's voices itself, %u cycles a voice declared, %u bytes a voice%s",
                     t->head.name, t->cycles, t->voice_bytes, (t->head.flags & (u32)OP1F_ENGINE_STEREO) ? ", stereo" : "");
        ++sounding;
    }
    BARRIER();
    engine_count = n;
    if (sounding == 0) return;
    if (sounding > (u32)SAID_ONE_BY_ONE)
        op1f_log(3, LOG_FILE, 1, "drum voices: %u more drum engines play the drum's voices: not said one by one", sounding - (u32)SAID_ONE_BY_ONE);
    make_table();
    BARRIER();
    op1f_drum_voices_awake = 1;
}

// The period's figures and the switch-off, said from the display thread.
static void say_engines() {
    for (u32 k = 0; k < engine_count; ++k) {
        Engine* e = &engines[k];
        if (e->table == 0) continue;
        if (e->budget.off && !e->off_said) {
            e->off_said = 1;
            if (!e->budget.off_guard)
                op1f_log(1, LOG_FILE, 3, "drum voices: '%s' is switched off until PERFS brings it back: %u cycles in a render, it declared %u",
                         e->table->head.name, e->budget.off_cycles, e->cycles);
            else                                                                    // Base 76: the guard's
                op1f_log(1, LOG_FILE, 6, "drum voices: '%s' is switched off until PERFS brings it back: the sound ran out of time and it grew or took the most, %u cycles a block in the blocks over, %u before",
                         e->table->head.name, e->budget.guard.tripped, e->budget.guard.from);
            u32 why = e->budget.off_guard ? (u32)OP1F_LOST_BUDGET : (u32)OP1F_LOST_SLOW;
            e->lost = why;                                                          // Base 85: kept for its next go
            LOST_ADD(e->card, op1f_cards_2.slots[e->card].card->name, why);         // Base 76: the red box names its pack
        }
        if ((unit.frames & ((u32)PERIOD_FRAMES - 1u)) != 0) continue;
        u32 mask, renders, sum, most, over;
        MASK_OFF(mask);
        renders = e->renders; sum = e->sum; most = e->most; over = e->over;
        e->renders = 0; e->sum = 0; e->most = 0; e->over = 0;
        MASK_ON(mask);
        if (renders == 0) continue;
        op1f_log(3, LOG_FILE, 4, "drum voices: '%s' this period: %u renders, %u cycles in all, most %u, %u over %u",
                 e->table->head.name, renders, sum, most, over, e->cycles);
    }
}

// Base 85: each drum engine that sounds of the pack in card slot `slot` and is switched off is given another go, from
// PERFS (module/build_b85_back.h), on the display thread. One the guard marked and that has not gone off yet is
// switched off first, the audio thread's own way, masked, as that thread may come to it meanwhile. Inside the same mask
// the voices handed to it are handed over fresh, as swap_in hands them: owed a reset when it has one (made at the frame
// before the voice's next render), their notes' counts taken as seen, so that no voice resumes on what it held when the
// engine went off and no note begun, let go or cut meanwhile comes as an event. While `off` is set the audio thread
// renders none of its voices and only reads its budget (voice_render), and the guard writes the engine's part only for
// the block of its last render, which the re-arm's first word moves it out of, `tripped` last; so its figures and its
// guard's part are begun anew outside a mask, and `off` is written last. The red box is told once for an engine whose
// off line named its pack, with that line's reason; one whose line was not said yet was not named, and its line is not
// said now. A line for each. How many came back.
extern "C" unsigned op1f_drums_back(unsigned slot) {
    u32 back = 0, n = engine_count;
    for (u32 k = 0; k < n && k < (u32)DRUMS; ++k) {
        Engine* e = &engines[k];
        if (e->table == 0 || e->card != slot) continue;
        Budget* b = &e->budget;
        u32 due = e->table->reset != 0 ? 1u : 0u, mask;
        MASK_OFF(mask);
        if (!b->off && b->guard.tripped != 0) {                                     // marked, not rendered since
            b->off_guard = 1;
            b->off = 1;
        }
        u32 off = b->off;
        if (off)
            for (u32 v = 0; v < (u32)VOICES; ++v) {
                Voice* o = &voices[v];
                if (o->table == 0 || o->engine != (int)k) continue;                 // never swapped in, or another engine's
                o->seen_begins = o->begins;
                o->seen_ends = o->ends;
                o->seen_cuts = o->cuts;
                o->fresh = 1;
                o->due = due;
            }
        MASK_ON(mask);
        if (!off) continue;
        u32 guard = b->off_guard, why = e->off_said ? e->lost : 0u;
        b->off_cycles = 0;
        b->off_guard = 0;
        e->off_said = 0;
        e->lost = 0;
        op1f_guard_rearm(&b->guard);                                                // `tripped` cleared, its measures begun anew
        BARRIER();
        b->off = 0;                                                                 // last: the audio thread renders it from here
        if (why != 0) LOST_BACK(e->card, why);
        op1f_log(3, LOG_FILE, 7, "drum voices: '%s' is back: given another go after it was switched off %s", e->table->head.name,
                 guard ? "when the sound ran out of time" : "for one render over its limit");
        ++back;
    }
    return back;
}

extern "C" void op1f_drum_voices_frame() OP1F_NAMED("op1f_drum_voices_frame");
extern "C" void op1f_drum_voices_frame() {
    if (!unit.first) first_frame();
    if (!op1f_drum_voices_awake) return;
    unit.frames = unit.frames + 1u;
    u32 b = BUILT_SLOT_WORD & 7u;
    int number;
    Engine* e = TYPE_WORD(b) == (u32)DRUM_SAMPLER ? engine_of_slot(b, &number) : 0;
    if (e != 0) {
        if (eight_are_ours()) {
            if (voices[0].engine != number || voices[0].slot != b) hand_over(b, number);
        } else {
            swap_in(b, number);                                                     // a ride begun by a pick or a load: no build came
        }
    } else {
        swap_out();                                                                 // a ride ended, or the slot is not built
    }
    for (u32 k = 0; k < engine_count; ++k)                                          // a memory cleared since
        if (engines[k].table != 0) poll_memory(&engines[k]);
    for (u32 v = 0; v < (u32)VOICES; ++v) {                                         // the resets owed, on the display thread
        Voice* o = &voices[v];
        if (!o->due) continue;
        int k = o->engine;
        if (k < 0 || (u32)k >= engine_count || engines[k].table == 0 || engines[k].memory != (u32)READY) continue;
        const Engine* g = &engines[k];
        g->table->reset(o->slot & 7u, v, g->table->voice_bytes ? (void*)(g->state + g->stride * v) : 0);
        o->due = 0;
    }
    say_engines();
    u32 s = unit.swaps, o = unit.outs;
    if ((s != unit.said_swaps || o != unit.said_outs) && unit.lines < 32u) {             // 32 such lines a start at most
        ++unit.lines;
        if (s != unit.said_swaps && e != 0) op1f_log(3, LOG_FILE, 5, "drum voices: drum %u's voices play '%s'", b + 1u, e->table->head.name);
        if (o != unit.said_outs) op1f_log(3, LOG_FILE, 5, "drum voices: the drum sampler plays its own voices again");
    }
    unit.said_swaps = s;
    unit.said_outs = o;
}
