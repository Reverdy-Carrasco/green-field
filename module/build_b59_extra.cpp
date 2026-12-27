// Base 59: extra sounds, on OS 1.7.3. The interface and its rules for packs are in module/build_r6e_card.h, "Base 59:
// extra sounds". A unit of its own, new at base 59.
//
// What it does for a pack: a pack plays notes on up to OP1F_EXTRAS (4, build_b59_extra_limits.h) sounds other than the
// one the unit is on, "extras", each a synth sound or a drum sound of whichever instrument the unit is on. Each extra
// has its own state (struct Extra); inside the audio block they are rendered one after the other and their outputs
// added to the live sound's. What the unit itself plays is never skipped, shortened or faded.
//
// The packs' side. A joined pack (op1f_extra_join; a list of OP1F_EXTRA_PACKS cards, a card's place there its pack
// number) puts its notes on the base's list of waiting notes (the queue below) with op1f_extra_note_on and _off from
// any thread, inside a section of op1f_mask (several writers); op1f_extra_stop marks the queue's head for that pack
// inside the same section. Every waiting and every held note carries its pack number. A note on that was put on the
// queue and does not sound to its own note off is told once in its pack's ring of lost notes (16 records, written by
// the audio thread alone, read by op1f_extra_lost inside a section of op1f_mask): lose and lose_held below, called
// at each place where that happens. The state record (op1f_extra_state) is written as single words: `live` by the
// frame side, the rest by the audio thread.
//
// Where it meets the firmware. The base's table puts a call at the block function's two render calls (the stubs of
// module/build_b59_extra.s: the synth's at 0x11a05f84, the drum's at 0x11a05f7c), which call op1f_extra_render and
// op1f_extra_render_drum on the audio thread. They do, in this order:
//   1. nothing queued, and no extra sounding, ringing out or with notes waiting: the live render alone (a few loads
//      and the call);
//   2. the block is not run by the audio thread or the sound is off ([0x11902dac] != 0): the live render alone, the
//      queued notes wait;
//   then, while packs are being installed, the rest below; else, unless the screen side is applying or loading a sound
//   (5 below: the queue waits), at most 8 queued notes are routed: a note goes onto the waiting list (16) of the extra
//   that has its sound; else a note off is dropped; else a note on takes an extra for its sound: the first empty one,
//   else the idle one (nothing sounding, waiting or ringing) whose last note on is the oldest, else the one that only
//   rings with the least ring left (its ring faded out first); none of those: refused (OP1F_EXTRA_WHY_TAKEN). Then for
//   each extra in turn, 3 to 6 on its own state and waiting list:
//   3. the unit is on the extra's sound (its instrument is the unit's, and its slot the screen's slot or the built
//      slot): the extra is let go (its state dropped, its waiting notes thrown away and counted);
//   4. the sound's engine may not be an extra (TYPE_MAY below), or it is a pack's engine that cannot play now or
//      sounds elsewhere and has not been said to sound twice: refused, the notes thrown away and counted with the
//      reason;
//   5. the screen side is applying a sound (B[0x0802e3d8] != 0) or loading a drum sound (B[0x0802bdec] != 0): no
//      build and no notes; an extra already built still renders;
//   6. else: the live state put aside and the extra's put in (or built), the instrument word on the extra's
//      instrument, its waiting notes (at most 8) through the firmware's note on and note off of that instrument, the
//      extra's render (the synth's 0x11a04160 or the drum's 0x11a036a0), its output added to the block's sum, the
//      extra's state kept and the live one put back.
//   When any extra rendered: the live render, and the sum added to it, saturating. Every call of the live render is
//   timed (live_last), and each extra's last block (cost_last), for the guard on the cost. Each extra's render call
//   alone is timed too (render_last: no swap, no notes, no build), with the voices it left sounding (voices), for the
//   room of its next note.
// From just before the live state is put aside until just after it is back (so around the extra's note on and off as
// well as its render), op1f_extra_now is the extra's sound number + 1 (1 to 8 a synth sound, 9 to 16 a drum sound),
// else 0: a word for packs. The stages unit (op1f_stages_run) returns at once while it is not 0, so the stages, the
// effect tails and the wave ticks run once a block, for the live sound. The extras' notes go to the note functions
// past the dispatcher: no pack hears them and no MIDI goes out.
//
// What is swapped. Every word the render and the note functions of an instrument read or write for its sound, as
// tables of ranges (RANGES and the smaller tables below): the voices, the engine objects and their pool (only the parts
// the extra's engine, effect and LFO use: pool_set), the filters
// and level ramps, the drum's dynamics stage, the effect object's pointer of index 0 (the master's, index 1, is never
// touched), the voice and lane LFO pointers and what each LFO kind keeps outside its object, the effect's meter.
// Held for the whole swap and put back: the LFO's mailbox byte at 1 (the extra posts nothing to the live sound's page)
// and the dispatcher's last velocity at the extra's last note on's (the velocity LFO's lane reads it).
//
// Where the swap's own words lie. Each extra's store and list of sounding notes, and the live sound's (store_live,
// list_live), are copied in part every block an extra renders: they lie in the processor's fast on-chip memory (L2), where
// a cache line costs far less than in the main memory, as one record (struct Hot) at the fixed address 0x08030000. That
// is the start of a part of L2, 0x08030000 to 0x0803efff, that the firmware loads nothing into and does not write while it
// runs, between its data below and its code above. The record keeps to the part's start, its size fixed here and held
// under HOT_LIMIT (32 KiB) for up to four extras, so that a later base may hand the rest of the part to packs. Its words
// are not zero at a start: the first busy block empties every extra (begun), which writes each word that is read before
// it is written. Packs must not touch it (docs/base.md).
//
// The extra's effect and LFO. Built inside the swap, right after the engine factory: the effect, for a slot's effect
// type 0 to 10, by the stock factory 0x8f011068 called directly and the object's init; the LFO, for a type 0 to 5, by
// the instrument's stock LFO build. A change of the slot's effect or LFO type builds the extra again, as a change of its
// engine does. An extra never runs a pack's effect: where the sound rides one that is not a layer, the extra is built
// with no effect and plays dry; under a pack's layer it plays the stock effect under the layer
// (op1f_effects_extra_dry, module/build_r6d_effects.cpp, says which). A sound whose effect or layer names a pack that
// is not installed plays as an extra what the unit plays for it: the stock effect as the sound's own switch stands.
//   Delay and cwo read their line through a table word: the extras share a pool of OP1F_EXTRA_LINES lines of the base's
//   own (262,400 bytes each, one more than the extras; asked by the frame side at the first join; a note that comes
//   before any is given is refused, OP1F_EXTRA_WHY_NOT_READY). A build of a delay or cwo takes a clean line of the pool
//   and holds it until the extra is emptied. While the extra's effect is one of them, both index 0 words point at the
//   extra's line for its swap; for a cwo's build the master's word too, so that the build writes nothing into the
//   master's line. A line is clean whenever an effect is built on it: an extra emptied with it leaves it STALE until
//   the frame side has cleared it, and the spare line lets the next build go on meanwhile; only with no line clean and
//   one STALE does a build wait, its notes kept. An extra whose fade ends keeping its build (the guard on the cost
//   below) keeps its line, WIPE: the frame side clears the old sound in it and gives it back USED, and until then the
//   extra renders nothing and its notes wait.
//   Spring and mother keep their memory at an address fixed in the firmware: one holder at a time (fx_holder). The
//   extra's effect is switched off for a block whose live sound (the unit's instrument, its built slot) has the same
//   effect type, or while another extra holds that type; counted. An extra emptied or idle (nothing sounding,
//   ringing or waiting, looked at before any extra runs in the block) gives its holding up.
//   Otherwise the extra's effect and LFO on bytes are its slot's own (the effect's off when none was built).
//   The vocoder (engine 15 or effect 8) keeps state at fixed addresses (the VOCODER ranges): exchanged with stores of
//   the extra's own while its engine is 15 or its effect 8, seeded at the build (seed_vocoder).
//   The ring after the last voice is longer with an effect that rings and is on: delay, cwo, spring and mother (their
//   quiet blocks, floor and longest ring in build_b59_extra_limits.h); such a ring that ends at its longest empties the
//   extra.
//
// Four extras and the live sound. A sound has one extra at most (the routing). The engines unit gives each extra its own
// six objects and block of voice memory for a pack's engine (the calls carry the extra's number); a pack's engine whose
// pack has not called op1f_extra_engine_twice plays as an extra only while no other sound on it sounds. DrWave's PAIRS
// are exchanged while another sound of its type renders beside it, the live one or another extra; at the first such
// block the extra's store is filled from the firmware's words, where it lived until then. Its six waves (1 KB a voice
// number) are exchanged by voice: after its notes and right before its render, the waves of its voices whose active
// byte is set go in, and after the render the wave of its chosen voice (0x84be2208) goes back into its store: what must
// hold is that each sound's waves stay its own (waves_in, waves_out). Each String extra has its own six lines; each
// vocoder its own exchange. Each extra keeps its held notes with a stamp (for the guard) and the stamp of its last note
// on (for the routing). An extra's list of sounding notes holds at most 32 (a note on past that is refused,
// OP1F_EXTRA_WHY_NOTES).
//
// The ring: when the extra's last voice has ended, its render goes on until its output has been under 2^15 (96 dB under
// full scale) for 8 blocks in a row, 512 blocks at most, as the live sound's render goes on after its voices: an extra
// stopped with its last voice would cut its tail short and carry what it held into its next note. A note for another
// sound while it only rings is taken a block later: the ring is faded out first.
//
// The guard on the cost (guard_block): it reads the firmware's own time of the last whole block, keeps a peak of it
// (the load) and, before the extras run, (1) fades out the costliest extra after a block over the cut; (2)
// after OP1F_EXTRA_OVER blocks in a row over the budget, and every OP1F_EXTRA_PACE after, takes one step: a ring faded
// out, else the longest-held note let go, else an extra faded out whole; (3) a new note on starts only with room under
// the budget. A note on an extra that rendered in the last block with voices sounding and is not fading asks its last
// render's cost a voice sounding (room_for: a table of reciprocals by voice count, a multiply and a shift), held
// between OP1F_EXTRA_ROOM_LEAST and the guard's room; a note on an idle or ringing extra already built asks the guard's
// room whole. A note that has to set up its sound (a build: the factory, the layers, the swap and the render in one
// block) asks what setting that sound up cost the last time (build_cost), OP1F_EXTRA_BUILD_ROOM the first time, and
// one build runs a block at most (build_now). A build runs only for a note on that finds that room (build_takes); the
// notes after it in its block ask the guard's room each. A fade: the extra renders one block more, its output times a
// ramp to 0, then it ends; the same for a ring at its longest and a ring taken by another sound. A fade that ends a
// cut or a ring by the guard leaves the extra its build and its sound, its voices ended, its waiting notes thrown at a
// cut (end_fade, quiet_extra): a line it holds is cleared by the frame side before its next note, that note asks the
// guard's room as one on an idle extra already built, not a build's, and its next render is faded in, its output times
// a ramp from 0; the note offs that come for it meanwhile are dropped without a swap (drop_offs), and an idle extra is
// never the guard's to cut (costliest). A ring taken by another sound ends so too, then the routing empties the extra
// for the new sound. The rest for an install drops an extra it fades out itself (a fade the guard began already ends
// with the build kept: the unit restarts after an install anyway). The guard's three limits are the plain words
// op1f_extra_guard and its load op1f_extra_load, read and written by a test build; neither is among base.pack's
// exports.
//
// The rest while packs are installed: a file written by the door can hold up sound blocks, and the unit restarts after
// an install anyway. While the door's word op1f_door_installing is set (module/build_r4c_door.cpp: from a file's begin
// until the door is idle again), and on the frame side until the door has been idle for two seconds, every busy block
// throws the queued and waiting notes (refused, OP1F_EXTRA_WHY_INSTALL) and fades out each extra that sounds or rings
// (its held notes let go, the same reason); the state record's `room` reads 0. A line when the rest begins and when the
// extras play again.
//
// A sound is one number: 0 to 7 the synth's slots, 8 to 15 the drum's. A drum sound takes the notes 53 to 76 (its 24
// keys) and plays each at the octave its slot is set to, as a key press does. A synth sound plays note numbers as
// pitches: the octave keys do not move it.
//
// The threads. Nothing is logged, waited for, allocated or masked on the audio thread but the short masked sections
// named above: counters there, published every 512 blocks of an extra's; the frame function (op1f_extra_frame, from
// the cards unit) asks for the memory and prints, at most once in 8 seconds through the quiet gate, a line for each
// extra that rendered a period and one of the counts. No division, no library call: word loops on volatile words (so
// the compiler makes no memcpy or memset of them).

#include "build_r6e_card.h"
#include "build_r5_base.h"                              // op1f_memory_more, op1f_memory_block: the String's lines
#include "build_b59_extra_limits.h"                     // OP1F_EXTRAS
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"     // the gate's half for the power popup: this unit does not use it
#endif
#include "build_q_quiet.h"
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

typedef unsigned int u32;
typedef unsigned char u8;

#define RD32(a) (*(volatile u32*)(a))
#define RD8(a) (*(volatile u8*)(a))
#ifdef OP1F_HOST
// Compiled for the PC with OP1F_HOST defined, by a harness (tools/tests/host/extra_sounds_test.cpp) that defines the
// stand-ins the unit names (mock_cycles among them) before it takes this file in; it runs the packs' calls and the
// queue's, the stops' and the rings' code, never the render (its words are the firmware's).
extern "C" u32 mock_cycles;
#define BARRIER() ((void)0)
static inline u32 cycles_now() { return mock_cycles; }
#else
#define BARRIER() asm volatile("" : : : "memory")
static inline u32 cycles_now() {
    u32 c;
    asm volatile("%0 = CYCLES;" : "=d"(c));
    return c;
}
#endif

static const char LOG_FILE[] = "../src/main/op1f_extra.cpp";

// ---- the firmware's words and functions (OS 1.7.3) ----

// By instrument: [0] the synth's, [1] the drum's.
enum { SYNTH = 0, DRUM = 1 };
static const u32 BUILT_SLOT[2] = { 0x84a01524u, 0x84a01528u };     // the slot whose sound is built
static const u32 SCREEN_SLOT[2] = { 0x11904704u, 0x11904708u };    // the slot on the screen
static const u32 TYPES[2] = { 0x11904714u, 0x11904734u };          // a slot's engine type, a word a slot
static const u32 LFO_ON[2] = { 0x84a01554u, 0x84a01564u };         // a slot's LFO on byte
static const u32 FX_ON[2] = { 0x84a0154cu, 0x84a0155cu };          // a slot's effect on byte
static const u32 AUDIO_OFF = 0x11902dacu;              // not 0: the block is run from another thread, or the sound is off
static const u32 INSTRUMENT = 0x11902da4u;             // the instrument the block renders: 0 the synth, 1 the drum; the note functions stop the unit on the other one's
static const u32 PATCH_LOCK = 0x0802e3d8u;             // a byte, not 0 while the screen side applies a sound
static const u32 DRUM_LOCK = 0x0802bdecu;              // a byte, not 0 while a drum sound is loaded: the drum's note on returns at once then
static const u32 LIST = 0x0802e5dcu;                   // the sounding notes, 20 bytes an entry
static const u32 LIST_COUNT = 0x0802efdcu;             // their count
static const u32 BUS = 0x119021a0u;                    // the render's bus, 256 words, cleared before a render
static const u32 OUT_LEFT = 0x11902ba0u;               // the render's output, 64 words each
static const u32 OUT_RIGHT = 0x11902ca0u;
static const u32 STAGE_A = 0x84a054c8u;                // the bus stage's small state: 6 words here, 2 at STAGE_B
static const u32 STAGE_B = 0x84a0d4e0u;
static const u32 SIX_WORDS = 0x84a03c4cu;              // the synth's engine objects' pointers, where the factory writes them
static const u32 EIGHT_WORDS = 0x84a03c64u;            // the drum's
static const u32 SAMPLES = 0x0802f73cu;                // a synth slot's sample holder, a word a slot; the sampler's build stops the unit on a null
static const u32 DRUM_SAMPLES = 0x0802f0acu;           // a drum slot's sample holder, a word a slot, made once at the start; the drum sampler stops the unit on a null
static const u32 DRUM_OCTAVE = 0x0802be28u;            // a drum slot's octave, a word a slot: handed to the note on as twelve semitones a step
static const u32 DRUM_RAMP = 0x84a01668u;              // the drum render's level ramp, two words
static const u32 RAMP_TARGET = 0x848ce550u;            // where it goes, two words; the drum's first render ever sets the ramp there at once
static const u32 RAMP_BEGUN = 0x84a015e8u;             // a byte: that first render has been (the firmware's own once-guard)
static const u32 DYNAMICS = 0x08027768u;               // the drum's dynamics stage: one object for all drum sounds, 184 bytes, run by every drum render
static const u32 ELEVEN_DONE = 0x848cb9fcu;            // a byte, not 0 once type 11 may be built
static const u32 STRING_LINE = 0xc000u;                // the String's line of a voice, bytes; its object points at it at +0x18
static const u32 FX_TYPES[2] = { 0x11904794u, 0x119047b4u };       // a slot's effect type, a word a slot
static const u32 LFO_TYPES[2] = { 0x119035a0u, 0x119035c0u };      // a slot's LFO type, a word a slot
static const u32 FX_OBJECT = 0x84a03c84u;              // the effect object of index 0 (the synth's and the drum's); 0x84a03c88 is the master's
static const u32 MAILBOX = 0x11902e7cu;                // a byte: set, the LFO posts nothing to the sound page
static const u32 LAST_VELOCITY = 0x848c51eeu;          // a byte: the note dispatcher's last velocity, read by the velocity LFO's lane
static const u32 CWO_LINE = 0x84ad06f8u;               // the line table: cwo index 0, cwo index 1 (the master's), delay index 0
static const u32 CWO_LINE_MASTER = 0x84ad06fcu;
static const u32 DELAY_LINE = 0x84ad0700u;
static const u32 LINE_BYTES = 262400u;                 // the extra's line: cwo's 256 KB and more, the delay's 176,400 B
static const u32 VOCODER_JUMP = 0x84a0d596u;           // a byte of the stage object (+0xae): its dry level jumps to its target at the next call
// Swapped precisely, a byte or a halfword: the random LFO's page byte and halfword, the velocity LFO's page byte.
static const u32 RANDOM_SHOWN = 0x84026dc8u, RANDOM_VALUE = 0x080269c4u, VELOCITY_SHOWN = 0x08026ac4u;

typedef u32 (*Render)(u32, u32, u32);
typedef u32 (*Factory)(u32, u32, u32);
typedef void (*Note)(u32, u32, u32, u32);
typedef void (*DrumNote)(u32, u32, u32, u32, int);
#define RENDER ((Render)0x11a04160u)                   // the synth render
#define DRUM_RENDER ((Render)0x11a036a0u)              // the drum render; neither reads an argument
#define FACTORY ((Factory)0x8f0112e8u)                 // (type, where the six objects go, slot); the base's entry on it acts for type 12 only
#define DRUM_FACTORY ((Factory)0x8f01150cu)            // (type 9 or 10, where the eight objects go, slot)
#define NOTE_ON ((Note)0x8f007900u)                    // (note, velocity, 1, 0), past the dispatcher: no pack hears it, no MIDI
#define NOTE_OFF ((Note)0x8f007e18u)                   // (note, velocity, 1, 0)
#define DRUM_ON ((DrumNote)0x8f0073c4u)                // (note 53 to 76, velocity, 1, 0, semitones up), past the dispatcher
#define DRUM_OFF ((Note)0x8f0076e0u)                   // (note, velocity, 1, 0)
typedef void* (*FxFactory)(u32 type, u32 index);
typedef void (*FxInit)(u32, u32);
typedef void (*LfoBuild)(u32);
#define FX_FACTORY ((FxFactory)0x8f011068u)            // (type 0 to 10, index): the effect object in the index's pool; a type of 11 or more stops the unit
#define LFO_BUILD ((LfoBuild)0x8d50542cu)              // (type 0 to 5): the synth's lane and six voice LFOs, objects in the pool and their pointers
#define DRUM_LFO_BUILD ((LfoBuild)0x8d505478u)         // (type 0 to 5): the drum's lane and eight voice LFOs
#ifdef OP1F_HOST
// The harness's stand-ins for what the note loop (take_notes) touches: the four note functions, the list's count, the
// drum's octaves and the last velocity (a 32-bit target: an address is a word).
extern "C" void mock_note_on(u32, u32, u32, u32);
extern "C" void mock_note_off(u32, u32, u32, u32);
extern "C" void mock_drum_on(u32, u32, u32, u32, int);
extern "C" void mock_drum_off(u32, u32, u32, u32);
extern "C" u32 mock_list_count, mock_drum_octave[8];
extern "C" u8 mock_last_velocity;
#undef NOTE_ON
#undef NOTE_OFF
#undef DRUM_ON
#undef DRUM_OFF
#define NOTE_ON mock_note_on
#define NOTE_OFF mock_note_off
#define DRUM_ON mock_drum_on
#define DRUM_OFF mock_drum_off
#define LIST_COUNT ((u32)(size_t)&mock_list_count)
#define DRUM_OCTAVE ((u32)(size_t)mock_drum_octave)
#define LAST_VELOCITY ((u32)(size_t)&mock_last_velocity)
#endif

// The tails of a sound that goes first (op1f_extra_first). A synth voice's record: its envelope's state (word 0: 1 to 5
// attack to release, 6 the steal's fall, 7 a stolen voice's next note pending, 0 none), its age in blocks (word 1) and
// its level (word 2); a voice whose envelope ends is freed by the render (its active byte 0, words 0 and 2 0).
// A list entry's word 4: the voice its note holds (-1 none: taken by a later note; -2 a one-voice play mode, its held
// note holding every voice).
static const u32 TAIL_RECORDS = 0x11b01ddcu;           // the synth's six voice records, 20 bytes each
static const u32 TAIL_ACTIVE = 0x11902dd0u;            // the synth's six active bytes
static const u32 TAIL_LIST = 0x0802e5dcu;              // the sounding notes, 20 bytes an entry
#ifdef OP1F_HOST
extern "C" u32 mock_records[30], mock_list[32 * 5];
extern "C" u8 mock_active[8];
#define TAIL_RECORDS ((u32)(size_t)mock_records)
#define TAIL_ACTIVE ((u32)(size_t)mock_active)
#define TAIL_LIST ((u32)(size_t)mock_list)
#endif
enum { ENVELOPE_STEAL = 6, ENVELOPE_PENDING = 7, VOICE_HOLDS_ALL = -2 };
// The drum's: a voice's active byte, its engine object's pointer and its key (0 to 23); a slot's key records, 0x300
// bytes a slot, 32 a key (+0xc the play mode in its top three bits, +0x10 the fade's direction in its low two, +0x18 the
// release knob); the release steps, a word an index (falling); the drum sampler's (type 9) table, its objects' first word.
// A drum sampler's object: +0x1c its level, +0x2c 1 key held, 2 key up or choked, 0 over; +0x35 a byte, not 0: fading
// (the choke). In its one-shot and group modes (1, 2) a voice whose key is up plays on to its sample's end until choked.
static const u32 TAIL_DRUM_ACTIVE = 0x11902de4u;
static const u32 TAIL_DRUM_OBJECTS = 0x84a03c64u;
static const u32 TAIL_DRUM_KEYS = 0x11903560u;
static const u32 TAIL_KEY_RECORDS = 0x84a03cc8u;
static const u32 TAIL_RELEASES = 0x848cdf10u;
static const u32 DRUM_SAMPLER_TABLE = 0x848cb728u;
#ifdef OP1F_HOST
extern "C" u32 mock_drum_objects[8], mock_drum_keys[8], mock_key_records[8 * 192], mock_releases[128];
extern "C" u8 mock_drum_active[8];
#define TAIL_DRUM_ACTIVE ((u32)(size_t)mock_drum_active)
#define TAIL_DRUM_OBJECTS ((u32)(size_t)mock_drum_objects)
#define TAIL_DRUM_KEYS ((u32)(size_t)mock_drum_keys)
#define TAIL_KEY_RECORDS ((u32)(size_t)mock_key_records)
#define TAIL_RELEASES ((u32)(size_t)mock_releases)
#endif

// What is swapped whole between the live sound and the extra, word ranges. The synth's and the drum's own words lie
// side by side, so most ranges hold both; `drum` marks the two that only a drum extra needs.
struct Range { u32 at, words, drum; };
static constexpr Range RANGES[] = {                     // constexpr: the store's places below are held to it
    {0x11902dd0u, 9u, 0u},      // the synth's six active bytes and six velocities (20 bytes), the drum's eight active bytes and eight group bytes (16)
    {0x11902e80u, 8u, 1u},      // the drum's key of each voice (32)
    {0x119032b8u, 178u, 0u},    // the decimator's rings (512); the synth's two pitches, pan and pending start a voice (120); the drum's velocity, pitch and key a voice (80)
    {0x84a03c4cu, 14u, 0u},     // the engine objects' pointers: the synth's six, the drum's eight (56)
    {0x11b01ddcu, 30u, 0u},     // the synth's six voice records, 20 bytes each (120)
    {0x84a01674u, 4u, 0u},      // the two filter states (16 + 16)
    {0x84a0152cu, 4u, 0u},
    {0x84a01660u, 4u, 0u},      // the level ramps: the synth's two words, the drum's two (16)
    {0x08027768u, 46u, 1u},     // the drum's dynamics stage, whole (184)
    {0x119062d8u, 791u, 0u},    // the engines' pool (3,164), by parts (POOL_RANGE below): also the effect object of index 0 (0x11906918) and the LFO objects (0x11906d18)
    // The effect and the LFO.
    {0x84a03c84u, 1u, 0u},      // the effect object's pointer, index 0
    {0x84a03c90u, 14u, 0u},     // the voice LFO pointers: the synth's six, the drum's eight
    {0x84a01570u, 2u, 0u},      // the lane LFO pointers: the synth's, the drum's
    {0x08026a14u, 3u, 0u},      // the value LFO's shared oscillator
    {0x08026818u, 2u, 0u},      // the midi LFO's ramp
    {0x080266e8u, 3u, 0u},      // nitro's follower
    {0x080267acu, 8u, 0u},      // what the tremolo LFO leaves for its page
    {0x840addecu, 1u, 0u},
    {0x119047d4u, 4u, 0u},      // the effect's meter, index 0
};
enum {
    RANGE_COUNT = sizeof(RANGES) / sizeof(RANGES[0]),
    STORE_WORDS = 9 + 8 + 178 + 14 + 30 + 4 + 4 + 4 + 46 + 791 + 1 + 14 + 2 + 3 + 2 + 3 + 8 + 1 + 4,
    RECORDS_AT = 9 + 8 + 178 + 14,                      // the synth's voice records' first word in a store
    DYNAMICS_AT = 9 + 8 + 178 + 14 + 30 + 4 + 4 + 4,    // the dynamics stage's
    DYNAMICS_WORDS = 46,
    DRUM_ACTIVE_AT = 5,                                 // the drum's eight active bytes: two words
    ENTRY_WORDS = 5, LIVE_ENTRIES = 128, EXTRA_ENTRIES = 32,
    QUEUE = 32, NOTES_A_BLOCK = 8, STAGE_WORDS = 8, OUT_WORDS = 64,
    PERIOD_BLOCKS = 512, PERIOD_SHIFT = 9,
    NO_SOUND = 0xff,
    NO_LAYER = 0xff                                     // no effect or no LFO built
};
static_assert(STORE_WORDS == 1126, "the swapped ranges are 1,126 words");
// The places in a store of what an extra that keeps its build clears when its voices are ended (quiet_extra): the
// voices' words (the first three ranges), the voice records (RECORDS_AT) and the two filter states; kept, the engine
// objects' pointers and, after the filters, the level ramps and the rest.
enum {
    VOICE_WORDS = 9 + 8 + 178,                          // words 0 to 194: the first three ranges
    ENGINES_AT = VOICE_WORDS,                           // the engine objects' pointers
    RECORDS_WORDS = 30,                                 // the six voice records, five words each
    FILTERS_AT = RECORDS_AT + RECORDS_WORDS,            // the two filter states, right after the records
    FILTERS_WORDS = 4 + 4,
    RAMPS_AT = FILTERS_AT + FILTERS_WORDS               // the level ramps
};
static_assert(RANGES[0].words + RANGES[1].words + RANGES[2].words == (u32)VOICE_WORDS && RANGES[3].at == 0x84a03c4cu &&
              (u32)RECORDS_AT == (u32)ENGINES_AT + RANGES[3].words && RANGES[4].at == 0x11b01ddcu &&
              RANGES[4].words == (u32)RECORDS_WORDS && RANGES[5].at == 0x84a01674u && RANGES[6].at == 0x84a0152cu &&
              RANGES[5].words + RANGES[6].words == (u32)FILTERS_WORDS && RANGES[7].at == 0x84a01660u &&
              (u32)DYNAMICS_AT == (u32)RAMPS_AT + RANGES[7].words, "the store's places quiet_extra clears and keeps");

// The engines' pool, RANGES' entry POOL_RANGE, is swapped by parts, chosen once a block before swap_in (pool_set; swap_out
// swaps the same parts back): the part the extra's engine uses; the effect object of index 0 while the extra has an
// effect built or being built; the LFO objects while it has an LFO built or being built; the master's effect object
// (index 1) never. The store keeps every word of the pool at its place: a word outside the parts stays as it is, in the
// store and in the firmware.
//   The engine's part, bytes from the pool's start, by type (ENGINE_BYTES): its six objects (eight for a drum type) at
// the stride its factory sets them, and what it keeps past them. A type with 0 there, or a slot that rides a pack's
// engine: the whole pool, as before.
//   Without an effect built, the effect object's pointer is 0 (build_layers clears it first) and the slot's effect on
// byte is held at 0 for the swap (fx_off_now); without an LFO built, the voice and lane LFO pointers stay 0 from the
// emptied store. The synth's and the drum's render run an effect or an LFO only through a pointer that is not 0, so they
// touch nothing of a part not swapped in.
enum {
    POOL_RANGE = 9,                                     // RANGES' entry of the pool
    POOL_WORDS = 791,
    POOL_ENGINE_WORDS = 400,                            // 0x119062d8 to 0x11906917: the engines' part (1,600)
    POOL_FX_AT = 400, POOL_FX_WORDS = 120,              // 0x11906918: the effect object of index 0 (480)
    POOL_MASTER_AT = 520, POOL_MASTER_WORDS = 136,      // 0x11906af8: the master's effect object (544)
    POOL_LFO_AT = 656, POOL_LFO_WORDS = 135,            // 0x11906d18: the voice LFOs, then the lane LFO at 0x11906ef8 (540)
    POOL_PARTS = 3
};
static_assert(POOL_FX_AT == POOL_ENGINE_WORDS && POOL_MASTER_AT == POOL_FX_AT + POOL_FX_WORDS &&
              POOL_LFO_AT == POOL_MASTER_AT + POOL_MASTER_WORDS && POOL_LFO_AT + POOL_LFO_WORDS == POOL_WORDS,
              "the pool's four parts, end to end");
static const unsigned short ENGINE_BYTES[16] = {
    1220,   // 0 fm: six objects of 108 (648), then its constants (60) and its two work buffers (512), to 0x1190679b
    192,    // 1 digital: six of 32
    600,    // 2 dimension: six of 100
    248,    // 3 DrWave: six of 36 (216), then the eight words its chosen voice writes at 0x119063b0
    192,    // 4 String: six of 32 (its lines are the base's own)
    744,    // 5 cluster: six of 124
    1552,   // 6 pulse: six of 168 (1,008), then its constants (32) and its scratch (512), to 0x119068e7
    144,    // 7 sampler: six of 24
    192,    // 8 phase: six of 32
    448,    // 9 the drum sampler: eight of 56
    576,    // 10 dbox: eight of 72
    1600,   // 11 DNA: six of 32, but its render reads the engines' whole part as the source of its sound: all of it
    432,    // 12 dsynth: six of 72
    312,    // 13 voltage: six of 52
    0,      // 14 amp: never an extra
    648,    // 15 vocoder: six of 108
};

// The vocoder's stage state, exchanged while the extra's engine is 15 or its effect 8.
static const Range VOCODER[] = {
    {0x0802b890u, 168u, 0u},    // the band block (672)
    {0x0802bda0u, 3u, 0u},      // the input follower's running words
    {0x0802bdb8u, 3u, 0u},      // the output follower's
    {0x84a0d524u, 4u, 0u},      // the stage object's knobs (+0x3c)
    {0x84a0d58cu, 3u, 0u},      // its dry ramp (+0xa4), the jump byte at +0xae among them
};
enum { VOCODER_COUNT = sizeof(VOCODER) / sizeof(VOCODER[0]), VOCODER_WORDS = 168 + 3 + 3 + 4 + 3, VOCODER_BANDS = 168 };
static_assert(VOCODER_WORDS == 181, "the vocoder's exchange is 181 words");

// A delay's and cwo's line of the pool (OP1F_EXTRA_LINES), its states (one word; the audio thread moves CLEAN -> USED,
// USED -> STALE, USED -> WIPE and WIPE -> STALE, the frame side NONE -> CLEAN, STALE -> CLEAN and WIPE -> USED, after
// clearing it). WIPE: still held by its extra, its old sound to be cleared by the frame side, then USED again.
enum { LINE_NONE = 0, LINE_CLEAN = 1, LINE_USED = 2, LINE_STALE = 3, LINE_WIPE = 4, NO_LINE = 0xff };

// What a drum sound's notes and render leave for the drum's screens, kept and put back around every drum extra: the
// key last hit and its voice (an extra's note on may move them: the knobs' turns would go to
// another key of the live sound), the 24 key lights, the dynamics stage's meter.
static const Range DRUM_SHOWN[] = { {0x11902db0u, 2u, 1u}, {0x11902ea0u, 6u, 1u}, {0x08027744u, 1u, 1u} };
enum { DRUM_SHOWN_COUNT = sizeof(DRUM_SHOWN) / sizeof(DRUM_SHOWN[0]), DRUM_SHOWN_WORDS = 2 + 6 + 1 };

// Memory an engine keeps outside its objects.
// PAIRS: state two sounds of one type would share; exchanged with the swap while another sound of the extra's type
//   renders beside it. Type 3 (DrWave): three words here; and its six waves, 1 KB a voice number at 0x84c0a20c,
//   exchanged apart by voice (WAVES below).
// KEEPS: values an engine's render leaves for its own page; kept and put back around the extra's render while the
//   live sound is of the extra's type, so that the page shows the live sound.
struct Side { u32 type, at, words; };
static const Side PAIRS[] = {
    {3u, 0x848cb664u, 1u}, {3u, 0x84be2204u, 1u}, {3u, 0x84be2208u, 1u},
};
// The PAIRS' waves, exchanged by voice while the PAIRS are (pair_now): DrWave's wave of voice number i at
// WAVES_AT + 1024 i; its chosen voice, whose wave goes back into the store after a render, at WAVES_CHOSEN; the synth's active
// byte of voice i at ACTIVE + i.
static const u32 WAVES_TYPE = 3u, WAVES_AT = 0x84c0a20cu, WAVES_CHOSEN = 0x84be2208u, ACTIVE = 0x11902dd0u;
enum { WAVE_WORDS = 256, WAVE_VOICES = 6, WAVES_WORDS = WAVE_WORDS * WAVE_VOICES };
static const Side KEEPS[] = {
    {3u, 0x848cb668u, 1u},
    {5u, 0x0802f080u, 4u},
    {11u, 0x84c0ba20u, 4u},
    {12u, 0x84c61edcu, 6u}, {12u, 0x84c61ef4u, 192u}, {12u, 0x84c621f4u, 6u},
    {13u, 0x0802f6e0u, 16u},
    {10u, 0x0802f96cu, 272u},   // the drum's dbox (a drum type: no synth sound has type 10): a meter, a trace and its counter by voice number
};
enum {
    PAIR_COUNT = sizeof(PAIRS) / sizeof(PAIRS[0]), PAIR_WORDS = 3,
    KEEP_COUNT = sizeof(KEEPS) / sizeof(KEEPS[0]), KEEP_WORDS = 272,                // the most one type keeps
    NOT_BUILT = 0xff
};

// The reasons of a refusal or a loss (the log's "last reason", a lost record's `why`): the interface's numbers.
enum {
    WHY_QUEUE_FULL = OP1F_EXTRA_WHY_QUEUE,              // the queue or an extra's waiting list is full; a note off was lost
    WHY_TYPE = OP1F_EXTRA_WHY_ENGINE,                   // the sound's type may not be an extra
    WHY_SAME_TYPE = OP1F_EXTRA_WHY_TWICE,               // a pack's engine that sounds elsewhere and may not sound twice
    WHY_UNIT_ON_SLOT = OP1F_EXTRA_WHY_LIVE,             // the unit is on that sound (the notes thrown when the extra is let go)
    WHY_LIST_FULL = OP1F_EXTRA_WHY_NOTES,               // the extra's list holds 32 notes
    WHY_NO_MEMORY = OP1F_EXTRA_WHY_NO_MEMORY,           // the base's memory unit refused the String's lines or the delay's and cwo's lines for good
    WHY_PACK_ENGINE = OP1F_EXTRA_WHY_PACK_ENGINE,       // the slot rides a pack's engine that cannot ride now
    WHY_NOT_READY = OP1F_EXTRA_WHY_NOT_READY,           // not yet: the frame side fetches the String's memory or a pack engine's second block, or type 11's first-use step has not run
    WHY_BUDGET = OP1F_EXTRA_WHY_LOAD,                   // the guard on the cost: no room under the budget, or the extra is fading out
    WHY_NO_EXTRA = OP1F_EXTRA_WHY_TAKEN,                // a note on found every extra taken by another sound
    WHY_INSTALL = OP1F_EXTRA_WHY_INSTALL,               // packs are being installed: the extras rest
    WHY_STOPPED = OP1F_EXTRA_WHY_STOPPED,               // the extra was built again (its sound loaded or changed) while it sounded
    WHY_MOST = 12                                       // the highest number the log has words for
};

// ---- the unit's state, all static ----

enum {
    WAIT = 16,                                          // an extra's waiting list (a power of two)
    HELD = 32,                                          // an extra's held notes, for the guard and the lost records
    TAIL_VOICES = 8,                                    // an extra's voices whose tails are followed: the synth's six, the drum's eight
    TAIL_WAIT_MOST = 4,                                 // a note of a sound that goes first waits this many busy blocks at most for tails to end
    DRUM_FADE_MOST = 3,                                 // a drum sampler's tail is ended only when its fade ends within this many blocks
    NO_EXTRA = 0xff,                                    // fx_holder: nobody holds it
    PACKS = OP1F_EXTRA_PACKS,                           // the join list
    LOST = 16,                                          // a pack's ring of lost records (a power of two)
    // A queued note: pack << 20 | sound << 16 | note << 8 | velocity (0: a note off). A waiting note of an extra: pack
    // << 16 | note << 8 | velocity. SKIP marks either as taken back (op1f_extra_stop, or a note off with no room).
    PACK_SHIFT_Q = 20, PACK_SHIFT_W = 16,
    // A held note's pack byte: the pack number, END when op1f_extra_stop or a note off with no room ended it (its note
    // off is made at the extra's next swap, and no record is written for it).
    HELD_END = 0x80
};
static_assert(OP1F_EXTRA_PACKS == 8, "a pack number is three bits");
static const u32 SKIP = 0x80000000u;

// One extra. Zero at the start; the audio side's first busy block empties each (begun) and sets its sound to NO_SOUND.
// The line's and the String's words are asked and given by the frame side. Its store and list are in the record Hot below.
struct Extra {
    u32 list_count;                                     // its sounding notes: their count (the notes in Hot)
    u32 pair[PAIR_WORDS];                               // its PAIRS words
    u32 waves[WAVES_WORDS];                             // its DrWave waves, by voice number (each its own last one)
    u32 vocoder[VOCODER_WORDS];                         // its vocoder's exchange
    u32 small[3];                                       // RANDOM_SHOWN, RANDOM_VALUE, VELOCITY_SHOWN
    u32 sound;                                          // the sound it follows (0 to 7 a synth slot, 8 to 15 a drum slot), NO_SOUND when empty
    u32 type;                                           // the type it is built for, NOT_BUILT when not built
    u32 ride;                                           // the ride of a pack's engine it is built for (type 12), else 0
    u32 fx, lfo;                                        // the effect type and LFO type it is built with, NO_LAYER for none
    u32 fx_word, lfo_word;                              // the slot's two type words it was built for
    u32 dry;                                            // built dry for a pack's effect (op1f_effects_extra_dry)
    u32 velocity;                                       // the velocity of its last note on
    u32 sounding;                                       // its active bytes or its list count not 0
    u32 ring_left, ring_quiet;                          // the ring: the blocks it may still take (0: not ringing), the quiet blocks in a row
    u32 line;                                           // the pool's line its delay or cwo holds, NO_LINE for none
    volatile u32 string_lines;                          // its String's six lines: 6 x 48 KB of the base's memory
    int string_handle;
    u32 wait[WAIT], wait_head, wait_tail;               // its waiting notes, pack << 16 | note << 8 | velocity: the audio thread's alone
    u8 held_note[HELD], held_pack[HELD];                // its held notes, the pack of each (HELD_END: to be ended), and the stamp of each note on
    u32 held_stamp[HELD], held_count;
    u32 last_stamp;                                     // the stamp of its last note on
    u32 pair_in;                                        // its PAIRS words were exchanged in its last render
    u32 period_blocks, period_sum, period_most, period_swap;
    volatile u32 shown_cycles, shown_most, shown_swap, shown_periods;   // published every 512 of its blocks
    volatile u32 shown_sound, shown_type, shown_fx, shown_lfo;          // that period's sound, type, effect and LFO built
    volatile u32 cost_last;                             // the cycles of its last block, 0 when it did not render this block
    volatile u32 render_last;                           // the cycles of its render call alone in its last block (no swap, no
                                                        // notes, no build), 0 when it did not render that block
    u32 voices;                                         // its active voice bytes after its last render: 0 to 6 synth, 0 to 8 drum
    u32 cost_one, cost_many, many_voices;               // trial B: its whole cost with one voice, and with many_voices (2 to 8); 0: not yet
    volatile u32 room_last;                             // the room the guard's rule gave its last note on, given or refused (the log)
    u32 fade;                                           // FADE_*: this block it renders once more, faded out, then ends so
    u32 fade_why;                                       // the reason its fade tells: WHY_BUDGET, or WHY_INSTALL for a rest
    u32 off_note;                                       // the guard let a held note go: note + 1, its note off due in its next swap
    u32 fade_in;                                        // its next render faded in: the guard let it go and it kept its build (quiet_extra)
    // Its tails, for a sound that goes first (op1f_extra_first): the voices that sounded after its last render with their
    // key up and that may be ended (a bit a voice; followed only while first_any), the stamp of each from when it was
    // first seen so (the oldest is the lowest), the tails to end at its next render (end_mask), those ending, followed
    // until they are silent (falling), the extra + 1 they are ended for, and the room each was counted for (end_each).
    u32 tails, tail_stamp[TAIL_VOICES];
    u32 end_mask, falling, end_for, end_each;
    // As the extra of a sound that goes first: the room of the tails gone for its notes that the load still holds
    // (tail_credit), of those gone in this block (tail_fresh: in the next block's load too), how many extras have still
    // to end tails for it (tail_wait), the busy block its note's wait began (tail_since; 0: no wait) and that note's
    // place on its waiting list (tail_at: a wait for a note no longer there is over).
    u32 tail_credit, tail_fresh, tail_wait, tail_since, tail_at;
};
static Extra extras[OP1F_EXTRAS];
static void tails_drop(u32 i);                          // a sound that goes first (below)
static void wait_drop(u32 i);
// The delay's and cwo's lines, a pool (LINE_*; `at` given by the frame side; `handle` the frame side's: 0 not asked,
// -1 refused).
static struct Line { volatile u32 state, at; int handle; } lines[OP1F_EXTRA_LINES];
static u32 begun;                                      // the extras emptied once (the audio thread)
static u32 stamps;                                      // every extra's note ons, counted: the stamps
static u32 fx_holder[2] = { NO_EXTRA, NO_EXTRA };       // the extra that holds spring's (4) and mother's (5) fixed memory
static volatile u32 live_last;                          // the cycles of the live render's last call

// The guard on the cost. The firmware times its own block function: each word below is the low word of a 64-bit
// figure; read only.
static const u32 BLOCK_TOOK = 0x0801b248u;              // the last block function's whole time, cycles (the tape, the render with the extras, the master, the mix)
static const u32 BLOCK_BEGAN = 0x0801b240u;             // the cycle counter at this block's start (not read by the guard)
enum { FADE_NONE = 0, FADE_RING = 1, FADE_CUT = 2 };   // the end of a fade: its ring over, or cut (end_fade: its build kept; dropped for an install)
// The limits in use: budget, room, cut. A plain word with a name, read and written by a test build; not among
// base.pack's exports, so no pack can name it.
extern "C" volatile u32 op1f_extra_guard[3] OP1F_NAMED("op1f_extra_guard");
volatile u32 op1f_extra_guard[3] = { OP1F_EXTRA_BUDGET, OP1F_EXTRA_ROOM, OP1F_EXTRA_CUT };
#define guard_budget (op1f_extra_guard[0])
#define guard_room (op1f_extra_guard[1])
#define guard_cut (op1f_extra_guard[2])
static u32 load;                                        // the last blocks' peak: the larger of the last block and the peak less a sixteenth
// The state record's load: 256 at the budget, by a multiply and a shift (no division): load x LOAD_MUL >> LOAD_SHIFT,
// the load held under LOAD_MOST first so that the product stays in 32 bits.
enum {
    LOAD_SHIFT = 21,
    LOAD_MUL = (int)((256ull << LOAD_SHIFT) / (unsigned)OP1F_EXTRA_BUDGET),
    LOAD_MOST = (int)(0xffffffffu / (unsigned)LOAD_MUL)
};
static_assert(LOAD_MUL > 512 && LOAD_MUL < 4096, "the load's multiply keeps three digits");
static u32 ring_cost;                                   // this block: the last cost of the extras that only ring
static u32 over_blocks;                                 // blocks in a row with the load over the budget
static u32 room_taken;                                  // this block: the room of every note on taken by all extras
static u32 build_now;                                   // this block: an extra was built (one build a block)
// What a build sets up for a sound: its engine type, a pack engine's ride (type 12), its effect's and its LFO's type
// words and whether it plays dry, the five words whose change builds an extra again (run_extra).
struct BuildKey { u32 type, ride, fx_word, lfo_word, dry; };
// What setting each sound up cost the last time, by sound number (0 to 7 the synth's slots, 8 to 15 the drum's): the
// whole block in which its extra was last built (cost_last: the swap, the factory, the layers, the notes, the render),
// with what that build set up (`key`). It stays when the extra is emptied or given to another sound. A sound never
// built, or one whose engine, effect, LFO or dry word has changed since, asks OP1F_EXTRA_BUILD_ROOM: another engine
// costs another build.
static struct BuildCost { u32 cost; BuildKey key; } build_cost[16];

// The room of a build's first note for `sound`, building what `key` names: what setting that up cost the last time,
// else OP1F_EXTRA_BUILD_ROOM; at least the guard's room, at most half the guard's budget or the guard's room when that is
// more (a test build's), so that a lone build can always run while the load is under half the budget.
static u32 build_room(u32 sound, const BuildKey& key) {
    u32 room = OP1F_EXTRA_BUILD_ROOM;
    if (sound < 16u) {
        const BuildCost* c = &build_cost[sound];
        if (c->cost != 0 && c->key.type == key.type && c->key.ride == key.ride && c->key.fx_word == key.fx_word &&
            c->key.lfo_word == key.lfo_word && c->key.dry == key.dry)
            room = c->cost;
    }
    u32 most = guard_budget >> 1;
    if (most < guard_room) most = guard_room;
    if (room < guard_room) room = guard_room;
    return room < most ? room : most;
}

// The room of a note on an extra that sounds: its last render's cost `cost` a voice of its `voices` sounding, held
// between OP1F_EXTRA_ROOM_LEAST and `most` (the guard's room; `most` alone when that is under the floor, so that the room
// is never more than the guard's). No division: the cost, held under OP1F_EXTRA_ROOM_COST, times ROOM_RECIPROCAL[voices]
// and a shift of ROOM_SHIFT. Each reciprocal is 4096 / voices rounded up, so the room is never under the true quotient
// and at most cost / 4096 + 1 over it. No voice sounding, or more than eight: `most`.
enum { ROOM_SHIFT = 12, ROOM_VOICES = 8 };
static const unsigned short ROOM_RECIPROCAL[ROOM_VOICES + 1] = { 0, 4096, 2048, 1366, 1024, 820, 683, 586, 512 };
static_assert((unsigned long long)OP1F_EXTRA_ROOM_COST * 4096u <= 0xffffffffull, "the room's product stays in 32 bits");
static u32 room_for(u32 cost, u32 voices, u32 most) {
    if (voices == 0 || voices > (u32)ROOM_VOICES) return most;
    if (cost > (u32)OP1F_EXTRA_ROOM_COST) cost = OP1F_EXTRA_ROOM_COST;
    u32 room = (cost * (u32)ROOM_RECIPROCAL[voices]) >> ROOM_SHIFT;
    if (room < (u32)OP1F_EXTRA_ROOM_LEAST) room = OP1F_EXTRA_ROOM_LEAST;
    return room < most ? room : most;
}

// The room a note on extra `x` asks this block: build_room when it is built in this one (`build`); room_for when it
// rendered in the last block (`before`, its render's cost then; 0 when it did not render), sounds and is not fading;
// else the guard's room whole (an idle extra, a ring).
static u32 room_more;                                   // trial B: the room of each note after the first in this block (room_of)
enum { NO_PART = 0xffffffffu };
// Trial B: the cost of one more voice on extra `x`, learned; NO_PART while not.
static u32 voice_part(const Extra* x) {
    u32 v = x->many_voices;
    if (x->cost_one == 0 || x->cost_many == 0 || v < 2u || v > (u32)ROOM_VOICES) return NO_PART;
    if (x->cost_many <= x->cost_one) return 0;
    u32 d = x->cost_many - x->cost_one;
    if (d > (u32)OP1F_EXTRA_ROOM_COST) d = OP1F_EXTRA_ROOM_COST;
    return (d * (u32)ROOM_RECIPROCAL[v - 1u]) >> ROOM_SHIFT;
}
static u32 room_of(const Extra* x, u32 before, u32 build) {
    u32 most = guard_room;
    room_more = most;
    if (build) {                                                                        // built: x holds what it set up
        BuildKey key = { x->type, x->ride, x->fx_word, x->lfo_word, x->dry };
        return build_room(x->sound, key);
    }
    if (x->fade != (u32)FADE_NONE) return most;
    u32 v = voice_part(x);
    u32 room_v = v == (u32)NO_PART ? most : (v < (u32)OP1F_EXTRA_ROOM_LEAST ? (u32)OP1F_EXTRA_ROOM_LEAST : (v < most ? v : most));
    if (before != 0) {                                                                  // it rendered in the last block: its fixed part is in the load
        u32 room = v != (u32)NO_PART ? room_v : (x->sounding == 0 ? most : room_for(before, x->voices, most));
        room_more = room;
        return room;
    }
    if (x->cost_one == 0) return most;                                                  // asleep, nothing learned: as today
    u32 cap = guard_budget >> 1;
    if (cap < most) cap = most;
    room_more = room_v;                                                                 // asleep: its whole cost with one voice, then a voice each
    return x->cost_one < cap ? x->cost_one : cap;
}

// The room of the next note on, after one taken in this block: after a build's first note (`first`), the guard's room,
// so that the build is asked once and a chord that sets a sound up asks the build and the guard's room for each note
// after it; else room_more (trial B).
static u32 room_next(u32 room, u32 first) {
    (void)room;
    return first ? guard_room : room_more;
}
static u32 guard_idle;                                  // the "nothing to do" path has cleared the guard's state
// The guard's load in cycles (the last blocks' peak; 0 while no extra plays): a plain word with a name, read by a test
// build; not among base.pack's exports.
extern "C" volatile u32 op1f_extra_load OP1F_NAMED("op1f_extra_load");
volatile u32 op1f_extra_load;
#define load_shown op1f_extra_load
static volatile u32 late_blocks, guard_cuts, guard_rings, guard_let_go, guard_refused;   // the guard's counts (audio thread)
static volatile u32 guard_tails;                        // voices whose key was up, ended early for a sound that goes first
// The sounds that go first (op1f_extra_first): by pack number, the pack's sound + 1, 0 for none; written by the packs'
// threads and read by the audio thread, single words. first_any: not 0 while any is set; only then are the extras' tails
// followed (tails_after) and none of this costs anything otherwise.
static volatile u32 first_of[PACKS];
static volatile u32 first_any;
static u32 busy_blocks;                                 // the busy blocks, counted by guard_block: when a tail's end was heard
static u32 tail_stamps;                                 // the voices seen with their key up, counted: a tail's age
// The cost of whole blocks on the busy path, over 512 of them: the block, the live render, the extras' sum.
static u32 cost_blocks, cost_took_sum, cost_took_most, cost_live_sum, cost_live_most, cost_extras_sum, cost_extras_most;
static volatile u32 shown_took, shown_took_most, shown_live, shown_live_most, shown_extras, shown_extras_most, cost_periods;

// The swap's hot words, in L2 (this file's head, "Where the swap's own words lie"): one record at HOT_AT, whose words hold
// whatever was there at the start. Before any is read: each extra's store emptied whole and its list_count set to 0
// (empty_extra, at the first busy block: begun); the live sound's store and list written by swap_in, swap_out reading
// back the same words. Under OP1F_HOST (the PC harness) a static record stands in.
struct HotExtra {
    u32 store[STORE_WORDS];                             // the extra's swapped ranges
    u32 list[EXTRA_ENTRIES * ENTRY_WORDS];              // its sounding notes (their count: Extra's list_count)
};
struct Hot {
    u32 store_live[STORE_WORDS];                        // shared, used only inside one swap: the live sound's swapped ranges
    u32 list_live[LIVE_ENTRIES * ENTRY_WORDS];          // its sounding notes (their count: list_live_count)
    HotExtra extra[OP1F_EXTRAS];
};
static const u32 HOT_AT = 0x08030000u;                  // the start of the part of L2 the firmware leaves alone
static const u32 HOT_PART_END = 0x0803f000u;            // that part's end: the firmware's code from there
enum {
    HOT_LIMIT = 32768,                                  // the most the record may take of that part, bytes
    HOT_LIVE_BYTES = 4 * (STORE_WORDS + LIVE_ENTRIES * ENTRY_WORDS),       // 7,064
    HOT_EXTRA_BYTES = 4 * (STORE_WORDS + EXTRA_ENTRIES * ENTRY_WORDS)      // 5,144 an extra
};
static_assert(sizeof(HotExtra) == (u32)HOT_EXTRA_BYTES &&
              sizeof(Hot) == (u32)HOT_LIVE_BYTES + (u32)OP1F_EXTRAS * (u32)HOT_EXTRA_BYTES, "the record is its words, nothing between");
static_assert((u32)HOT_LIVE_BYTES + 4u * (u32)HOT_EXTRA_BYTES <= (u32)HOT_LIMIT, "four extras' record fits under HOT_LIMIT");
static_assert(sizeof(Hot) <= (u32)HOT_LIMIT && (HOT_AT & 31u) == 0 && HOT_AT + (u32)HOT_LIMIT <= HOT_PART_END,
              "the record on a cache line, inside the part");
#ifdef OP1F_HOST
static Hot hot_stand_in;
#define HOT (&hot_stand_in)
#else
#define HOT ((Hot*)HOT_AT)
#endif

// Shared, used only inside one swap.
static u32 list_live_count;                            // the live sound's sounding notes (in Hot)
static u32 stage_live[STAGE_WORDS];
static int sum_left[OUT_WORDS], sum_right[OUT_WORDS];  // every extra's output of this block, added
static u32 drum_shown[DRUM_SHOWN_WORDS];               // DRUM_SHOWN's words while a drum extra is in
static u32 pair_live[PAIR_WORDS];
static u32 waves_live[WAVES_WORDS];                    // the live sound's waves of the voice numbers in wave_mask
static u8 wave_mask;                                   // this swap: the voice numbers whose waves were exchanged (bit i)
static u32 kept[KEEP_WORDS];
static u32 pair_now, keep_now;                         // this swap: the PAIRS exchanged; the KEEPS kept (the live sound is of the extra's type)
static u32 small_live[3];
static u32 vocoder_live[VOCODER_WORDS];
static u32 fx_off_now, line_now, vocoder_now;          // this swap: the effect forced off, the line words on the extra's line, the vocoder's exchange
static volatile u32 fx_left_out;                       // blocks whose extra's effect was switched off (rule: spring, mother)

// The queue, the base's list of waiting notes: any number of writers (op1f_extra_note_on, _off and _stop, any thread,
// each inside a section of op1f_mask, so that no other writer and no audio block comes between its reading of the
// head and its writing of it), one reader (the audio block). An entry is pack << 20 | sound << 16 | note << 8 |
// velocity (0: a note off); it is written before the head that publishes it. The reader alone may mark an entry it
// has not read yet SKIP (op1f_extra_stop's): a writer writes only at the head, never between the tail and the head.
static volatile u32 queue[QUEUE];
static volatile u32 queue_head, queue_tail;
static volatile u32 queue_lost;                        // set by a writer when a note off found the queue full: an end may be lost

// The join list: the cards, in the order they joined; a card's place is its pack number. A card is written before the
// count that publishes it, inside a section of op1f_mask. Nothing is taken off.
static const Op1fCard* volatile joined[PACKS];
static volatile u32 joined_count;

// op1f_extra_stop: for each pack, the queue's head at its last stop and a count of its stops (both written inside the
// writer's section); the audio side takes a stop once its routing has the queue up to that head, and keeps the count
// it took last.
static volatile u32 stop_head[PACKS], stop_seq[PACKS];
static u32 stop_done[PACKS];

// The lost records: a ring of LOST a pack. The audio thread alone writes (the record, then the head) and never waits;
// op1f_extra_lost reads inside a section of op1f_mask, so the audio thread does not come between. A record is a word:
// sound | note << 8 | how << 16 | why << 24 (Op1fExtraLost's four bytes). When head - tail is over LOST, the oldest
// were written over: the next read answers OP1F_EXTRA_MISSED, moves the tail up and stops the pack (stop_mark), so
// that every note it has on the extras is let go as op1f_extra_stop lets them go.
static volatile u32 lost_ring[PACKS][LOST];
static volatile u32 lost_head[PACKS], lost_tail[PACKS];
static volatile u32 lost_dropped[PACKS];               // records dropped so, counted by the reader (for the log)

// The state record (op1f_extra_state). Single words: `live` by the frame side, the rest by the audio thread.
static volatile Op1fExtraState state = {
    sizeof(Op1fExtraState), OP1F_EXTRAS, 0, 0, { -1, -1, -1, -1 }, { 0, 0, 0, 0 }, OP1F_EXTRAS, 1, 0
};
static_assert(sizeof(Op1fExtraState) == 60, "the state record is 60 bytes in base 59");
static_assert(OP1F_EXTRAS <= 4, "the state record shows four extras at most");
static u32 state_idle;                                 // the audio side has set the record to "all free"

// Counters: written by the audio thread only (but `refused_queue` and `asked`: the writers' and the joiners').
static volatile u32 notes_on, notes_off, refused, let_go, last_reason, refused_queue, asked;

// The extra's sound + 1 while it is swapped in, else 0: op1f_stages_run returns at once. Exported as op1f_extra_now,
// which the header declares read only for packs; this unit writes it under its own name.
volatile u32 extra_now OP1F_NAMED("op1f_extra_now") = 0;

const char op1f_extra_1 = 1;                           // the mark: its address is not 0 on base 59 on

extern "C" u32 op1f_extra_render(u32 r0, u32 r1, u32 r2) OP1F_NAMED("op1f_extra_render");
extern "C" u32 op1f_extra_render_drum(u32 r0, u32 r1, u32 r2) OP1F_NAMED("op1f_extra_render_drum");
extern "C" void op1f_extra_frame() OP1F_NAMED("op1f_extra_frame");

// ---- small helpers (volatile, so that no loop becomes a library call) ----

static void clear_words(volatile u32* to, u32 words) {
    for (u32 i = 0; i < words; ++i) to[i] = 0;
}

static void copy_words(volatile u32* to, const volatile u32* from, u32 words) {
    for (u32 i = 0; i < words; ++i) to[i] = from[i];
}

// The bytes of a word that are not 0: an extra's active voice bytes, counted.
static u32 bytes_set(u32 w) {
    return ((w & 0xffu) != 0 ? 1u : 0u) + ((w & 0xff00u) != 0 ? 1u : 0u) + ((w & 0xff0000u) != 0 ? 1u : 0u) +
           ((w >> 24) != 0 ? 1u : 0u);
}

// An extra emptied whole: every range 0, its list empty, the six voice records as they stand at the start (four words
// 0, the halfword at +16 0x7fff). Its held notes forgotten, its holding of spring's or mother's memory given up. Its
// sound and its waiting notes stay.
static void empty_extra(u32 i) {
    Extra* x = &extras[i];
    u32* store = HOT->extra[i].store;
    clear_words(store, STORE_WORDS);
    for (u32 v = 0; v < 6u; ++v) store[RECORDS_AT + v * 5u + 4u] = 0x7fffu;
    x->list_count = 0;
    if (x->type == 3u) {
        clear_words(x->pair, PAIR_WORDS);
        clear_words(x->waves, WAVES_WORDS);
    }
    clear_words(x->vocoder, VOCODER_WORDS);
    clear_words(x->small, 3u);
    if (x->line < (u32)OP1F_EXTRA_LINES &&
        (lines[x->line].state == (u32)LINE_USED || lines[x->line].state == (u32)LINE_WIPE)) lines[x->line].state = LINE_STALE;   // old sound in it
    x->line = NO_LINE;
    for (u32 k = 0; k < 2u; ++k)
        if (fx_holder[k] == i) fx_holder[k] = NO_EXTRA;
    x->fx = NO_LAYER;
    x->lfo = NO_LAYER;
    x->fx_word = 0xffffffffu;
    x->lfo_word = 0xffffffffu;
    x->dry = 0;
    x->type = NOT_BUILT;
    x->ride = 0;
    x->sounding = 0;
    x->ring_left = 0;
    x->ring_quiet = 0;
    x->held_count = 0;
    x->pair_in = 0;
    x->fade = FADE_NONE;
    x->fade_why = WHY_BUDGET;
    x->off_note = 0;
    x->render_last = 0;                                                                 // its next note asks the whole room
    x->voices = 0;
    x->cost_one = 0;                                                                    // trial B: a new sound, nothing learned
    x->cost_many = 0;
    x->many_voices = 0;
    x->fade_in = 0;
    tails_drop(i);                                                                      // its tails gone, told to whom they were asked for; a wait of its stays with its waiting notes
}

// An extra that keeps its build, its voices ended (a fade's end: a cut or a ring ended by the guard, or a ring taken by
// another sound, which the routing then empties for the new sound): in its store
// the voices' words 0, the six voice records as they stand at the start (as empty_extra sets them) and the two filter
// states 0; its engine objects and their pool, its level ramps, the drum's dynamics stage, its effect and LFO and the
// meter kept, with its sound and what it was built for. Its list empty, its held notes forgotten, its ring over; its
// line, held in USED, left WIPE: the frame side clears its old sound and gives it back USED, and until then the extra
// renders nothing (run_extra). Its next render fades in. Its waiting notes stay; its holding of spring's or mother's
// memory too, given up by render_busy while it is idle.
static void quiet_extra(u32 i) {
    Extra* x = &extras[i];
    u32* store = HOT->extra[i].store;
    clear_words(store, VOICE_WORDS);
    for (u32 v = 0; v < 6u; ++v) {
        clear_words(store + RECORDS_AT + v * 5u, 4u);
        store[RECORDS_AT + v * 5u + 4u] = 0x7fffu;
    }
    clear_words(store + FILTERS_AT, FILTERS_WORDS);
    x->list_count = 0;
    x->held_count = 0;
    x->sounding = 0;
    x->ring_left = 0;
    x->ring_quiet = 0;
    x->fade = FADE_NONE;
    x->fade_why = WHY_BUDGET;
    x->off_note = 0;
    x->render_last = 0;                                                                 // its next note asks the guard's room
    x->voices = 0;
    if (x->line < (u32)OP1F_EXTRA_LINES && lines[x->line].state == (u32)LINE_USED) lines[x->line].state = LINE_WIPE;   // its old sound in it
    x->fade_in = 1;
    tails_drop(i);                                                                      // its tails gone, told to whom they were asked for; a wait of its stays with its waiting notes
}

// A lost note told to its pack (the audio thread alone): the record, then the head that publishes it. A ring that
// is full is written over, oldest first; the reader sees it by head - tail over LOST.
static void lose(u32 pack, u32 sound, u32 note, u32 how, u32 why) {
    pack &= (u32)(PACKS - 1);
    u32 h = lost_head[pack];
    lost_ring[pack][h & (LOST - 1)] = (sound & 0xffu) | ((note & 0xffu) << 8) | (how << 16) | (why << 24);
    BARRIER();                                                                          // the record before the head
    lost_head[pack] = h + 1u;
}

// The queued notes up to `head` thrown away and counted with `why`; each note on not taken back is told (refused).
static void throw_queue(u32 head, u32 why) {
    u32 thrown = head - queue_tail;
    if (thrown == 0) return;
    for (u32 t = queue_tail; t != head; ++t) {
        u32 entry = queue[t & (QUEUE - 1)];
        if ((entry & SKIP) != 0 || (entry & 0xffu) == 0) continue;
        lose(entry >> PACK_SHIFT_Q, (entry >> 16) & 0xfu, (entry >> 8) & 0xffu, OP1F_EXTRA_REFUSED, why);
    }
    queue_tail = head;
    refused = refused + thrown;
    last_reason = why;
}

// An extra's waiting notes thrown away and counted with `why`; each note on not taken back is told (refused).
static void throw_wait(Extra* x, u32 why) {
    wait_drop((u32)(x - extras));                                                       // a wait for tails goes with them
    u32 thrown = x->wait_head - x->wait_tail;
    if (thrown == 0) return;
    for (u32 t = x->wait_tail; t != x->wait_head; ++t) {
        u32 entry = x->wait[t & (WAIT - 1)];
        if ((entry & SKIP) != 0 || (entry & 0xffu) == 0) continue;
        lose(entry >> PACK_SHIFT_W, x->sound, (entry >> 8) & 0xffu, OP1F_EXTRA_REFUSED, why);
    }
    x->wait_tail = x->wait_head;
    refused = refused + thrown;
    last_reason = why;
}

// An extra about to be emptied while it sounds: each held note not ended by its pack is told (let go). An extra that
// does not sound (its voices over, only ringing or idle) tells nothing: what it held has ended by itself.
static void lose_held(Extra* x, u32 why) {
    if (x->sounding == 0) return;
    for (u32 k = 0; k < x->held_count; ++k) {
        u32 pack = x->held_pack[k];
        if ((pack & (u32)HELD_END) != 0) continue;
        lose(pack, x->sound, x->held_note[k], OP1F_EXTRA_LET_GO, why);
    }
}

// An extra dropped (let go or refused): its waiting notes thrown and its held notes told with `why`; counted when it
// held anything.
static void drop_extra(u32 i, u32 why) {
    Extra* x = &extras[i];
    throw_wait(x, why);
    lose_held(x, why);
    if (x->type != (u32)NOT_BUILT || x->sounding != 0) let_go = let_go + 1u;
    empty_extra(i);
    x->sound = NO_SOUND;
}

// An extra let go by the guard that keeps its build: as drop_extra, its waiting notes thrown and its held notes told
// with `why`, counted; but its voices ended alone (quiet_extra), its sound kept, so that its next note starts an extra
// already built.
static void keep_extra(u32 i, u32 why) {
    Extra* x = &extras[i];
    throw_wait(x, why);
    lose_held(x, why);
    if (x->type != (u32)NOT_BUILT || x->sounding != 0) let_go = let_go + 1u;
    quiet_extra(i);
}

// Held note k taken out, the rest kept in the order of their note ons.
static void held_remove(Extra* x, u32 k) {
    volatile u8* n = x->held_note;                      // volatile: no memmove made of the loop
    volatile u8* p = x->held_pack;
    volatile u32* s = x->held_stamp;
    u32 c = x->held_count - 1u;
    for (u32 m = k; m < c; ++m) {
        n[m] = n[m + 1u];
        p[m] = p[m + 1u];
        s[m] = s[m + 1u];
    }
    x->held_count = c;
}

static void held_off(Extra* x, u32 note) {
    u32 c = x->held_count;
    for (u32 k = 0; k < c; ++k) {
        if (x->held_note[k] != note) continue;
        held_remove(x, k);
        return;
    }
}

// Its held notes: a note on adds (full: not kept). A note already held is one note: it moves to the end, its pack the
// one whose note on came last.
static void held_on(Extra* x, u32 note, u32 pack) {
    stamps = stamps + 1u;
    x->last_stamp = stamps;
    held_off(x, note);
    u32 c = x->held_count;
    if (c >= (u32)HELD) return;
    x->held_note[c] = (u8)note;
    x->held_pack[c] = (u8)pack;
    x->held_stamp[c] = stamps;
    x->held_count = c + 1u;
}

// A note off that found the extra's waiting list full (the audio thread, in the routing): the waiting note ons of
// that note taken back and told (refused), and its held note marked to be ended at the extra's next swap.
static void end_by_off(Extra* x, u32 note) {
    for (u32 t = x->wait_tail; t != x->wait_head; ++t) {
        u32 entry = x->wait[t & (WAIT - 1)];
        if ((entry & SKIP) != 0 || (entry & 0xffu) == 0 || ((entry >> 8) & 0xffu) != note) continue;
        x->wait[t & (WAIT - 1)] = entry | SKIP;
        lose(entry >> PACK_SHIFT_W, x->sound, note, OP1F_EXTRA_REFUSED, WHY_QUEUE_FULL);
    }
    for (u32 k = 0; k < x->held_count; ++k)
        if (x->held_note[k] == note) x->held_pack[k] = (u8)(x->held_pack[k] | (u32)HELD_END);
}

// op1f_extra_stop of `pack`, taken by the audio side: its waiting note ons on every extra taken back (no record) and
// its held notes marked to be ended at each extra's next swap. Its note offs still waiting stay.
static void stop_pack_extras(u32 pack) {
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        Extra* x = &extras[i];
        for (u32 t = x->wait_tail; t != x->wait_head; ++t) {
            u32 entry = x->wait[t & (WAIT - 1)];
            if ((entry & SKIP) != 0 || (entry & 0xffu) == 0 || ((entry >> PACK_SHIFT_W) & 7u) != pack) continue;
            x->wait[t & (WAIT - 1)] = entry | SKIP;
        }
        for (u32 k = 0; k < x->held_count; ++k)
            if (x->held_pack[k] == pack) x->held_pack[k] = (u8)(pack | (u32)HELD_END);
    }
}

static inline int add_saturating(int a, int b) {
#ifdef OP1F_HOST
    int s = (int)((u32)a + (u32)b);
    if (((a ^ s) & (b ^ s)) < 0) s = a < 0 ? (int)0x80000000u : 0x7fffffff;
    return s;
#else
    int s;
    asm("%0 = %1 + %2 (S);" : "=d"(s) : "d"(a), "d"(b));                       // the same word as the C form above
    return s;
#endif
}

// The sums mixed into the output: n words, each pointer stepped.
static __attribute__((noinline)) void mix_into(int* __restrict out, const int* __restrict sum, u32 n) {
    for (u32 i = 0; i < n; ++i) {
        *out = add_saturating(*out, *sum++);
        ++out;
    }
}

// An extra's output added into the sums, with every sample's size or'ed (its loudness): n words, each pointer stepped.
static __attribute__((noinline)) u32 add_out(int* __restrict sl, int* __restrict sr, const int* __restrict ol, const int* __restrict orr, u32 n) {
    u32 loud = 0;
    for (u32 k = 0; k < n; ++k) {
        int l = *ol++, r = *orr++;
        loud |= (u32)(l ^ (l >> 31)) | (u32)(r ^ (r >> 31));
        *sl = add_saturating(*sl, l);
        ++sl;
        *sr = add_saturating(*sr, r);
        ++sr;
    }
    return loud;
}

// The live state put aside into store_live and the extra's put in: the instrument word on the extra's instrument `kind`, that
// instrument's built slot on `slot` (and the synth's screen slot, which the synth's note functions need on the same slot;
// the drum's need the built slot alone), the slot's effect on byte 0 when
// fx_off_now (its LFO on byte is the slot's own), the bus stage's small state kept. For a drum extra also what its
// notes and render leave for the drum's screens. The mailbox held at 1, the last velocity the extra's, the line
// words on its line (line_now), the vocoder's state exchanged (vocoder_now). The PAIRS exchanged when
// pair_now (filled first from the firmware's words when they were not exchanged in its last render; DrWave's waves
// apart, waves_in and waves_out), the KEEPS kept when keep_now.
static u32 saved_instrument, saved_built, saved_screen, saved_cwo, saved_delay;
static u8 saved_fx, ramp_begun, saved_mailbox, saved_velocity;

static void swap_small(volatile u32* keep, const volatile u32* put) {
    keep[0] = RD8(RANDOM_SHOWN);
    keep[1] = *(volatile unsigned short*)RANDOM_VALUE;
    keep[2] = RD8(VELOCITY_SHOWN);
    RD8(RANDOM_SHOWN) = (u8)put[0];
    *(volatile unsigned short*)RANDOM_VALUE = (unsigned short)put[1];
    RD8(VELOCITY_SHOWN) = (u8)put[2];
}

static void swap_vocoder(volatile u32* keep, const volatile u32* put) {
    for (u32 r = 0; r < (u32)VOCODER_COUNT; ++r) {
        volatile u32* fw = (volatile u32*)VOCODER[r].at;
        u32 n = VOCODER[r].words;
        for (u32 i = 0; i < n; ++i) {
            keep[i] = fw[i];
            fw[i] = put[i];
        }
        keep += n;
        put += n;
    }
}

// Trial A2: the swap's loops. xchg_words: each of `n` words of `fw` kept into `keep` and replaced by `put`'s; move_words:
// `n` words of `from` into `to`. Plain words, the places apart (restrict), the pointers stepped; not inlined, so that the compiler keeps three pointers (inlined, it folds them into one and offsets).
static __attribute__((noinline)) void xchg_words(u32* __restrict fw, u32* __restrict keep, const u32* __restrict put, u32 n) {
    for (u32 i = 0; i < n; ++i) {
        u32 a = *fw;
        *keep++ = a;
        *fw++ = *put++;
    }
}
static __attribute__((noinline)) void move_words(u32* __restrict to, const u32* __restrict from, u32 n) {
    for (u32 i = 0; i < n; ++i) *to++ = *from++;
}
#define W(p) ((u32*)(p))

// The pool's parts of this block (word offsets in the pool's range, and counts), chosen by pool_set before swap_in.
static u32 pool_at[POOL_PARTS], pool_count[POOL_PARTS], pool_parts;

// The parts for an extra of engine type `engine` (riding the pack's engine `ride`, 0 for none) with the effect `fx` and the
// LFO `lfo` this block (NO_LAYER for none).
static void pool_set(u32 engine, u32 ride, u32 fx, u32 lfo) {
    u32 bytes = (engine < 16u && ride == 0) ? (u32)ENGINE_BYTES[engine] : 0u;
    if (bytes == 0) {                                                                   // not in the table: the whole pool
        pool_at[0] = 0;
        pool_count[0] = POOL_WORDS;
        pool_parts = 1;
        return;
    }
    u32 n = 0;
    pool_at[n] = 0;
    pool_count[n] = bytes >> 2;
    ++n;
    if (fx != (u32)NO_LAYER) {
        pool_at[n] = POOL_FX_AT;
        pool_count[n] = POOL_FX_WORDS;
        ++n;
    }
    if (lfo != (u32)NO_LAYER) {
        pool_at[n] = POOL_LFO_AT;
        pool_count[n] = POOL_LFO_WORDS;
        ++n;
    }
    pool_parts = n;
}

// The pool's parts exchanged: `fw` the firmware's pool, `live` and `extra` the pool's place in the two stores.
static void pool_in(volatile u32* fw, volatile u32* live, const volatile u32* extra) {
    for (u32 p = 0; p < pool_parts; ++p) {
        u32 at = pool_at[p];
        xchg_words(W(fw + at), W(live + at), W(extra + at), pool_count[p]);
    }
}

static void pool_out(volatile u32* fw, const volatile u32* live, volatile u32* extra) {
    for (u32 p = 0; p < pool_parts; ++p) {
        u32 at = pool_at[p];
        xchg_words(W(fw + at), W(extra + at), W(live + at), pool_count[p]);
    }
}

static void swap_in(u32 xi, u32 kind, u32 slot) {
    Extra* x = &extras[xi];
    HotExtra* h = &HOT->extra[xi];
    saved_instrument = RD32(INSTRUMENT);
    saved_built = RD32(BUILT_SLOT[kind]);
    saved_fx = RD8(FX_ON[kind] + slot);
    saved_mailbox = RD8(MAILBOX);
    saved_velocity = RD8(LAST_VELOCITY);
    RD8(MAILBOX) = 1;
    RD8(LAST_VELOCITY) = (u8)x->velocity;
    RD32(INSTRUMENT) = kind;
    RD32(BUILT_SLOT[kind]) = slot;
    if (kind == (u32)SYNTH) {
        saved_screen = RD32(SCREEN_SLOT[SYNTH]);
        RD32(SCREEN_SLOT[SYNTH]) = slot;
    }
    if (fx_off_now) RD8(FX_ON[kind] + slot) = 0;
    if (line_now) {
        saved_cwo = RD32(CWO_LINE);
        saved_delay = RD32(DELAY_LINE);
        RD32(CWO_LINE) = lines[x->line].at;                       // line_now: the extra holds a line
        RD32(DELAY_LINE) = lines[x->line].at;
    }
    swap_small(small_live, x->small);
    if (vocoder_now) swap_vocoder(vocoder_live, x->vocoder);
    for (u32 i = 0; i < 6u; ++i) stage_live[i] = RD32(STAGE_A + 4u * i);
    stage_live[6] = RD32(STAGE_B);
    stage_live[7] = RD32(STAGE_B + 4u);
    volatile u32* l = HOT->store_live;
    volatile u32* e = h->store;
    for (u32 r = 0; r < (u32)RANGE_COUNT; ++r) {
        volatile u32* fw = (volatile u32*)RANGES[r].at;
        u32 n = RANGES[r].words;
        if (r == (u32)POOL_RANGE) {
            pool_in(fw, l, e);                                                          // its parts of this block
        } else if (RANGES[r].drum == 0 || kind == (u32)DRUM) {
            xchg_words(W(fw), W(l), W(e), n);
        }
        l += n;
        e += n;
    }
    if (kind == (u32)DRUM) {
        volatile u32* k = drum_shown;
        for (u32 r = 0; r < (u32)DRUM_SHOWN_COUNT; ++r) {
            copy_words(k, (volatile u32*)DRUM_SHOWN[r].at, DRUM_SHOWN[r].words);
            k += DRUM_SHOWN[r].words;
        }
        ramp_begun = RD8(RAMP_BEGUN);
    }
    if (pair_now | keep_now) {
        u32 type = RD32(TYPES[kind] + 4u * slot);
        if (pair_now) {
            volatile u32* pl = pair_live;
            volatile u32* pe = x->pair;
            for (u32 r = 0; r < (u32)PAIR_COUNT; ++r) {
                if (PAIRS[r].type != type) continue;
                volatile u32* fw = (volatile u32*)PAIRS[r].at;
                u32 n = PAIRS[r].words;
                if (x->pair_in == 0) copy_words(pe, fw, n);    // the first such block: its words lived in the firmware's
                for (u32 i = 0; i < n; ++i) {
                    pl[i] = fw[i];
                    fw[i] = pe[i];
                }
                pl += n;
                pe += n;
            }
        }
        if (keep_now) {
            volatile u32* k = kept;
            for (u32 r = 0; r < (u32)KEEP_COUNT; ++r) {
                if (KEEPS[r].type != type) continue;
                copy_words(k, (volatile u32*)KEEPS[r].at, KEEPS[r].words);
                k += KEEPS[r].words;
            }
        }
    }
    u32 count = RD32(LIST_COUNT);
    if (count > (u32)LIVE_ENTRIES) count = LIVE_ENTRIES;
    list_live_count = count;
    move_words(W(HOT->list_live), W(LIST), count * ENTRY_WORDS);
    move_words(W(LIST), W(h->list), x->list_count * ENTRY_WORDS);
    RD32(LIST_COUNT) = x->list_count;
}

// The extra kept and the live state put back, the bus stage's small state too; whether the extra sounds.
static void swap_out(u32 xi, u32 kind, u32 slot) {
    Extra* x = &extras[xi];
    HotExtra* h = &HOT->extra[xi];
    u32 count = RD32(LIST_COUNT);
    if (count > (u32)EXTRA_ENTRIES) count = EXTRA_ENTRIES;     // never: a note on past 32 is refused
    x->list_count = count;
    move_words(W(h->list), W(LIST), count * ENTRY_WORDS);
    move_words(W(LIST), W(HOT->list_live), list_live_count * ENTRY_WORDS);
    RD32(LIST_COUNT) = list_live_count;
    volatile u32* l = HOT->store_live;
    volatile u32* e = h->store;
    for (u32 r = 0; r < (u32)RANGE_COUNT; ++r) {
        volatile u32* fw = (volatile u32*)RANGES[r].at;
        u32 n = RANGES[r].words;
        if (r == (u32)POOL_RANGE) {
            pool_out(fw, l, e);                                                         // the same parts as swap_in's
        } else if (RANGES[r].drum == 0 || kind == (u32)DRUM) {
            xchg_words(W(fw), W(e), W(l), n);
        }
        l += n;
        e += n;
    }
    if (kind == (u32)DRUM) {
        volatile u32* k = drum_shown;
        for (u32 r = 0; r < (u32)DRUM_SHOWN_COUNT; ++r) {
            copy_words((volatile u32*)DRUM_SHOWN[r].at, k, DRUM_SHOWN[r].words);
            k += DRUM_SHOWN[r].words;
        }
        // RAMP_BEGUN went from 0 to 1 in the extra's render: the live sound's level ramp is set on its target here, as it
        // would have been in its own first render.
        if (ramp_begun == 0 && RD8(RAMP_BEGUN) != 0) {
            RD32(DRUM_RAMP) = RD32(RAMP_TARGET);
            RD32(DRUM_RAMP + 4u) = RD32(RAMP_TARGET + 4u);
        }
    }
    if (pair_now | keep_now) {
        u32 type = RD32(TYPES[kind] + 4u * slot);
        if (pair_now) {
            volatile u32* pl = pair_live;
            volatile u32* pe = x->pair;
            for (u32 r = 0; r < (u32)PAIR_COUNT; ++r) {
                if (PAIRS[r].type != type) continue;
                volatile u32* fw = (volatile u32*)PAIRS[r].at;
                u32 n = PAIRS[r].words;
                for (u32 i = 0; i < n; ++i) {
                    pe[i] = fw[i];
                    fw[i] = pl[i];
                }
                pl += n;
                pe += n;
            }
        }
        if (keep_now) {
            volatile u32* k = kept;
            for (u32 r = 0; r < (u32)KEEP_COUNT; ++r) {
                if (KEEPS[r].type != type) continue;
                copy_words((volatile u32*)KEEPS[r].at, k, KEEPS[r].words);
                k += KEEPS[r].words;
            }
        }
    }
    x->pair_in = pair_now;
    for (u32 i = 0; i < 6u; ++i) RD32(STAGE_A + 4u * i) = stage_live[i];
    RD32(STAGE_B) = stage_live[6];
    RD32(STAGE_B + 4u) = stage_live[7];
    if (vocoder_now) swap_vocoder(x->vocoder, vocoder_live);
    swap_small(x->small, small_live);
    if (line_now) {
        RD32(CWO_LINE) = saved_cwo;
        RD32(DELAY_LINE) = saved_delay;
    }
    RD8(FX_ON[kind] + slot) = saved_fx;
    if (kind == (u32)SYNTH) RD32(SCREEN_SLOT[SYNTH]) = saved_screen;
    RD32(BUILT_SLOT[kind]) = saved_built;
    RD32(INSTRUMENT) = saved_instrument;
    RD8(LAST_VELOCITY) = saved_velocity;
    RD8(MAILBOX) = saved_mailbox;
    // The store's first range: the synth's six active bytes are its first six bytes, the drum's eight its words 5 and 6.
    u32 a0 = kind == (u32)SYNTH ? h->store[0] : h->store[DRUM_ACTIVE_AT];
    u32 a1 = kind == (u32)SYNTH ? (h->store[1] & 0xffffu) : h->store[DRUM_ACTIVE_AT + 1];
    x->sounding = ((a0 | a1) != 0 || x->list_count != 0) ? 1u : 0u;
    x->voices = bytes_set(a0) + bytes_set(a1);
}

// DrWave's waves by voice, while pair_now, the extra's state in. Before its render, after its notes: at the first
// such block its whole store filled from the waves at WAVES_AT; then, for each voice number whose active byte is set
// (wave_mask), the live wave put aside and the extra's put in. After its render: its chosen voice's wave back into its
// store, and the live waves put back.
static void waves_in(Extra* x) {
    volatile u32* fw = (volatile u32*)WAVES_AT;
    if (x->pair_in == 0) copy_words(x->waves, fw, WAVES_WORDS);
    u32 mask = 0;
    for (u32 v = 0; v < (u32)WAVE_VOICES; ++v) {
        if (RD8(ACTIVE + v) == 0) continue;
        mask |= 1u << v;
        volatile u32* f = fw + v * WAVE_WORDS;
        volatile u32* l = waves_live + v * WAVE_WORDS;
        volatile u32* e = x->waves + v * WAVE_WORDS;
        for (u32 i = 0; i < (u32)WAVE_WORDS; ++i) {
            l[i] = f[i];
            f[i] = e[i];
        }
    }
    wave_mask = (u8)mask;
}

static void waves_out(Extra* x) {
    volatile u32* fw = (volatile u32*)WAVES_AT;
    u32 mask = wave_mask, chosen = RD32(WAVES_CHOSEN);                                  // the extra's, still in
    for (u32 v = 0; v < (u32)WAVE_VOICES; ++v) {
        if ((mask & (1u << v)) == 0) continue;
        volatile u32* f = fw + v * WAVE_WORDS;
        if (v == chosen) copy_words(x->waves + v * WAVE_WORDS, f, WAVE_WORDS);          // it may have been rebuilt
        copy_words(f, waves_live + v * WAVE_WORDS, WAVE_WORDS);
    }
    wave_mask = 0;
}

// ---- the audio side ----

// What a type may do as an extra. ALONE: beside a live sound of another type. TWICE: also beside a live sound of its
// own type (with the PAIRS and KEEPS above where it has any).
//   0 fm, 6: their work area lies inside the pool, swapped with it. 2 dimension, 5, 7 sampler, 8 phase, 11, 13: nothing
//   outside the objects to swap.
//   3 DrWave: its PAIRS. 4 String: the extra's six objects are pointed at lines of the base's own.
//   12 dsynth: nothing but its page's tables. A slot that rides a pack's engine gets the engines unit's set of six
//   objects and block of voice memory for that extra (asked at the first want: WHY_NOT_READY meanwhile); statics the
//   pack's engine keeps would be shared, so unless its pack called op1f_extra_engine_twice it plays only while no
//   other sound on it sounds.
//   1 digital: nothing outside its objects to swap.
//   14 plays no notes. 15, the vocoder: its state at fixed addresses is exchanged (VOCODER). 9 and 10 are drum
//   engines.
enum { TYPE_NO = 0, TYPE_ALONE = 1, TYPE_TWICE = 2 };
static const unsigned char TYPE_MAY[16] = {
    TYPE_TWICE, TYPE_TWICE, TYPE_TWICE, TYPE_TWICE, TYPE_TWICE, TYPE_TWICE, TYPE_TWICE, TYPE_TWICE,
    TYPE_TWICE, TYPE_NO, TYPE_NO, TYPE_TWICE, TYPE_TWICE, TYPE_TWICE, TYPE_NO, TYPE_TWICE
};

// The extra's effect and LFO, built inside the swap right after the engine factory (its pool and pointer words
// in place). The effect by the stock factory directly (the base's place on the firmware's build would hand out one of
// its wraps), index 0; a type above 10 is not built (the factory takes 0 to 10 only), nor one under a pack's effect
// (`dry`: op1f_effects_extra_dry). For a cwo's build the master's line word too points at the extra's line, so that
// the build writes nothing into the master's line.
static void build_layers(Extra* x, u32 kind, u32 fx_word, u32 lfo_word, u32 dry) {
    RD32(FX_OBJECT) = 0;
    if (fx_word <= 10u && !dry) {
        u32 master = 0;
        if (fx_word == 7u) {
            master = RD32(CWO_LINE_MASTER);
            RD32(CWO_LINE_MASTER) = lines[x->line].at;                // taken by run_extra before the build
        }
        u32 obj = (u32)FX_FACTORY(fx_word, 0u);
        if (obj != 0) {
            ((FxInit)RD32(RD32(obj) + 0xcu))(obj, 0u);
            // A delay: its word +0x10 set to 0 so that it sounds from this block on (the extra's line is clean at
            // every build, and its first note comes in this very block).
            if (fx_word == 0u) RD32(obj + 0x10u) = 0;
            RD32(FX_OBJECT) = obj;
        }
        if (fx_word == 7u) RD32(CWO_LINE_MASTER) = master;
        x->fx = obj != 0 ? fx_word : (u32)NO_LAYER;
    }
    if (lfo_word <= 5u) {
        if (kind == (u32)SYNTH) LFO_BUILD(lfo_word);
        else DRUM_LFO_BUILD(lfo_word);
        x->lfo = lfo_word;
    }
    x->fx_word = fx_word;
    x->lfo_word = lfo_word;
    x->dry = dry;
}

// The extra's effect and LFO this block: at a build, those build_layers builds (an effect of type 0 to 10 unless the
// extra plays dry, an LFO of type 0 to 5); else those it was built with. NO_LAYER for none.
static u32 fx_this_block(const Extra* x, u32 build, u32 fx_word, u32 dry) {
    return build ? ((fx_word <= 10u && !dry) ? fx_word : (u32)NO_LAYER) : x->fx;
}

static u32 lfo_this_block(const Extra* x, u32 build, u32 lfo_word) {
    return build ? (lfo_word <= 5u ? lfo_word : (u32)NO_LAYER) : x->lfo;
}

// The vocoder's exchange seeded at the build (inside the swap, the live values in vocoder_live): the first range stays
// 0, the others take the live sound's words, and VOCODER_JUMP is set.
static void seed_vocoder() {
    const volatile u32* l = vocoder_live + VOCODER_BANDS;
    for (u32 r = 1; r < (u32)VOCODER_COUNT; ++r) {
        copy_words((volatile u32*)VOCODER[r].at, l, VOCODER[r].words);
        l += VOCODER[r].words;
    }
    RD8(VOCODER_JUMP) = 1;
}

extern "C" unsigned op1f_engines_rides(unsigned slot) OP1F_NAMED("op1f_engines_rides");   // module/build_r6d_engines.cpp
// A slot that rides a pack's engine: the engines unit gives each extra its own six objects and a block of voice memory
// an engine. op1f_engines_extra_may: 0 extra `which` may ride now, 1 not yet (its block asked or on its way), 2 never
// (away, switched off, no room). op1f_engines_extra_building: which + 1 around the factory's call for extra `which`, so
// that the unit's entry after the factory puts that extra's objects in and leaves the live set alone; 0 after.
extern "C" unsigned op1f_engines_extra_may(unsigned slot, unsigned which) OP1F_NAMED("op1f_engines_extra_may");
extern "C" void op1f_engines_extra_building(unsigned on) OP1F_NAMED("op1f_engines_extra_building");
// 1 when the pack of the engine of a ride has said it may sound twice (module/build_r6d_engines.cpp); the saying.
extern "C" unsigned op1f_engines_twice(unsigned ride) OP1F_NAMED("op1f_engines_twice");
extern "C" unsigned op1f_engines_twice_set(const Op1fCard* card, const char* name) OP1F_NAMED("op1f_engines_twice_set");
// 1 when an extra of the sound at a place (0 to 15) plays dry: its place rides a pack's effect that is not a layer
// (module/build_r6d_effects.cpp).
extern "C" unsigned op1f_effects_extra_dry(unsigned place) OP1F_NAMED("op1f_effects_extra_dry");

// A pack's engine (ride `ride`) sounds elsewhere: on the unit's own sound (`live_ride`), or on another extra, built
// for it and sounding or ringing.
static u32 ride_beside(u32 which, u32 ride, u32 live_ride) {
    if (live_ride == ride) return 1u;
    for (u32 j = 0; j < (u32)OP1F_EXTRAS; ++j) {
        const Extra* o = &extras[j];
        if (j == which || o->sound >= 8u || o->type != 12u || o->ride != ride) continue;
        if (o->sounding != 0 || o->ring_left != 0) return 1u;
    }
    return 0u;
}

static u32 type_refusal(const Extra* x, u32 which, u32 type, u32 live_type, u32 slot, u32 live_ride) {
    u32 may = type < 16u ? (u32)TYPE_MAY[type] : (u32)TYPE_NO;
    if (may == (u32)TYPE_NO) return (u32)WHY_TYPE;
    if (type == live_type && may != (u32)TYPE_TWICE) return (u32)WHY_SAME_TYPE;
    u32 ride = type == 12u ? op1f_engines_rides(slot) : 0u;
    if (ride != 0) {
        u32 m = op1f_engines_extra_may(slot, which);
        if (m == 1u) return (u32)WHY_NOT_READY;
        if (m != 0u) return (u32)WHY_PACK_ENGINE;
        // An engine that may keep state outside its voice memory sounds on one sound at a time (op1f_extra_engine_twice).
        if (!op1f_engines_twice(ride) && ride_beside(which, ride, live_ride)) return (u32)WHY_SAME_TYPE;
    }
    if (type == 7u && RD32(SAMPLES + 4u * slot) == 0) return (u32)WHY_TYPE;            // never after the start
    if (type == 4u && x->string_lines == 0)                                             // the frame side asks for them at the first join
        return x->string_handle < 0 ? (u32)WHY_NO_MEMORY : (u32)WHY_NOT_READY;          // refused for good, or not there yet
    if (type == 11u && RD8(ELEVEN_DONE) == 0) return (u32)WHY_NOT_READY;                // not 0 from the start on: never seen
    return 0u;
}

// A drum sound. Type 9, the drum sampler (a kit), needs its slot's sample holder (DRUM_SAMPLES, never 0 after the
// start); type 10, dbox, its page's words kept (KEEPS). A pack's drum engine is type 9 here; one that sounds (base 63,
// module/build_b63_drum_voices.cpp) plays the drum's voices through the base's one set of eight objects, the unit's own
// sound's, so a slot that rides one is refused (WHY_PACK_ENGINE). Both may sound beside a live sound of their own type.
// The drum voices unit (base 63): 1 while a drum slot rides a drum engine that sounds.
extern "C" unsigned op1f_drum_voices_rides(unsigned slot) OP1F_NAMED("op1f_drum_voices_rides");
static u32 drum_refusal(u32 type, u32 slot) {
    if (type == 9u && op1f_drum_voices_rides(slot)) return (u32)WHY_PACK_ENGINE;     // base 63: its voices are the unit's own sound's
    if (type == 9u) return RD32(DRUM_SAMPLES + 4u * slot) != 0 ? 0u : (u32)WHY_TYPE;   // never after the start
    if (type == 10u) return 0u;
    return (u32)WHY_TYPE;
}

static u32 has_pairs(u32 type) {
    for (u32 r = 0; r < (u32)PAIR_COUNT; ++r)
        if (PAIRS[r].type == type) return 1u;
    return 0u;
}

static u32 waiting(const Extra* x) { return x->wait_head - x->wait_tail; }

// Anything for an extra to do: sounding, ringing, or notes waiting.
static u32 extras_busy() {
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        const Extra* x = &extras[i];
        if (x->sounding != 0 || x->ring_left != 0 || waiting(x) != 0) return 1u;
    }
    return 0u;
}

// The extra to take for a note on of a sound no extra has: an empty one; else the idle one (nothing sounding, waiting
// or ringing) whose last note on is the oldest; else the one that only rings with the least ring left. NO_EXTRA: none.
static u32 pick_extra() {
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i)
        if (extras[i].sound == (u32)NO_SOUND) return i;
    u32 best = NO_EXTRA;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        const Extra* x = &extras[i];
        if (x->sounding != 0 || waiting(x) != 0 || x->ring_left != 0) continue;
        if (best == (u32)NO_EXTRA || x->last_stamp < extras[best].last_stamp) best = i;
    }
    if (best != (u32)NO_EXTRA) return best;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        const Extra* x = &extras[i];
        if (x->sounding != 0 || waiting(x) != 0) continue;
        if (best == (u32)NO_EXTRA || x->ring_left < extras[best].ring_left) best = i;
    }
    return best;
}

// At most NOTES_A_BLOCK queued notes up to `head` given each to an extra's waiting list (the routing).
static void route_notes(u32 head) {
    u32 tail = queue_tail;
    for (u32 n = 0; n < (u32)NOTES_A_BLOCK && tail != head; ++n) {
        u32 entry = queue[tail & (QUEUE - 1)];
        tail = tail + 1u;
        if ((entry & SKIP) != 0) continue;                                              // taken back by op1f_extra_stop
        u32 s = (entry >> 16) & 0xfu, pack = (entry >> PACK_SHIFT_Q) & 7u;
        u32 found = NO_EXTRA;
        for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
            if (extras[i].sound == s) {
                found = i;
                break;
            }
        }
        if (found == (u32)NO_EXTRA) {
            if ((entry & 0xffu) == 0) continue;                                         // a note off: nothing of that sound sounds
            found = pick_extra();
            if (found == (u32)NO_EXTRA) {                                               // every extra taken by another sound
                refused = refused + 1u;
                last_reason = WHY_NO_EXTRA;
                lose(pack, s, (entry >> 8) & 0xffu, OP1F_EXTRA_REFUSED, WHY_NO_EXTRA);
                continue;
            }
            if (extras[found].ring_left != 0) {                                         // it only rings: faded out this block,
                if (extras[found].fade == (u32)FADE_NONE) extras[found].fade = FADE_RING;   // this note and the rest wait for the next
                tail = tail - 1u;
                break;
            }
            empty_extra(found);                                                         // an idle extra's state dropped
            wait_drop(found);
            extras[found].sound = s;
        }
        Extra* x = &extras[found];
        if (waiting(x) >= (u32)WAIT) {
            refused = refused + 1u;
            last_reason = WHY_QUEUE_FULL;
            if ((entry & 0xffu) != 0) lose(pack, s, (entry >> 8) & 0xffu, OP1F_EXTRA_REFUSED, WHY_QUEUE_FULL);
            else end_by_off(x, (entry >> 8) & 0xffu);                                   // a note off with no room: its note ended all the same
            continue;
        }
        x->wait[x->wait_head & (WAIT - 1)] = (pack << PACK_SHIFT_W) | (entry & 0xffffu);
        x->wait_head = x->wait_head + 1u;
    }
    queue_tail = tail;
}

// ---- a sound that goes first (op1f_extra_first): the tails of the others end for its notes ----
//
// A pack may mark one of its sounds as going first. When the load guard would refuse a note on of that sound for room,
// the oldest tails of the other extras end early (a tail: a voice that still sounds with its key up; never a voice
// whose key is held, never the unit's own sound, never a sound that goes first), only as many as the note's room
// needs. A synth voice ends by the firmware's own steal fall (128 samples) in its extra's next render. A drum sampler's
// voice (type 9) whose key up does not end it (its one-shot and group modes) ends by the firmware's own choke, at its
// key's release rate, and only when that fade ends within DRUM_FADE_MOST blocks (a longer one would free nothing in
// time: it is left alone); a drum sampler's voice in its other modes already fades from its key up, and a dbox voice
// (type 10) has no short fade: neither is ever ended. Each tail is counted for what one more voice costs its extra,
// learned (voice_part); an extra that has not learned it gives none. The note waits meanwhile (on its extra's waiting
// list, the notes after it too) and is taken in the first block after its tails are silent, the room they freed
// counted off the load (tail_credit), which still holds their last renders: the credit falls with the load, never above
// the load's excess over the last block's cost. A note that the tails there are cannot make room for, or that has
// waited TAIL_WAIT_MOST busy blocks, is refused as before. Nothing of it runs while no pack has marked a sound
// (first_any 0).

static u32 count_bits(u32 b) {
    u32 n = 0;
    for (; b != 0; b &= b - 1u) ++n;
    return n;
}

// Whether `sound` goes first: some pack marked it.
static u32 is_first(u32 sound) {
    for (u32 k = 0; k < (u32)PACKS; ++k)
        if (first_of[k] == sound + 1u) return 1;
    return 0;
}

// The voices the list's notes hold now (the extra's state in), a bit a voice; all six for a one-voice play mode.
static u32 held_voices() {
    u32 count = RD32(LIST_COUNT), held = 0;
    if (count > (u32)EXTRA_ENTRIES) count = EXTRA_ENTRIES;
    for (u32 e = 0; e < count; ++e) {
        int v = (int)RD32(TAIL_LIST + 4u * (ENTRY_WORDS * e + 4u));
        if (v >= 0 && v < 6) held |= 1u << v;
        else if (v == (int)VOICE_HOLDS_ALL) return 0x3fu;
    }
    return held;
}

// (a * b) >> 31 of two numbers under 2^31, to within 2: the firmware's fractional product, without a 64-bit one.
static u32 frac_mul(u32 a, u32 b) {
    u32 ah = a >> 16, al = a & 0xffffu, bh = b >> 16, bl = b & 0xffffu;
    return ((ah * bh) << 1) + ((ah * bl) >> 15) + ((al * bh) >> 15);
}

// Whether a drum sampler's fade from `level`, as the firmware runs it for the key record at `kr`, ends within
// DRUM_FADE_MOST blocks: it falls by a release step a sample, 128 a block, the step of index 8 when the key's fade-out is
// off, else of the index from its release knob (the firmware's curve 0x8f006130(knob, 0.1) times 0.72, in 128ths), one
// index slower than computed so that a rounding never makes a fade look shorter than it is.
static u32 drum_fades_soon(u32 kr, u32 level) {
    u32 dir = RD32(kr + 0x10u) & 3u, idx = 8u;
    if (dir == 1u || dir == 2u) {
        int knob = (int)RD32(kr + 0x18u);
        u32 x = knob < 0x06666666 ? 0x06666666u : (u32)knob;
        u32 a = 0x7fffffffu - x;
        u32 f = 0x7fffffffu - frac_mul(0x1999999au, a) - frac_mul(0x66666666u, frac_mul(a, a));
        idx = (frac_mul(f, 0x5c28f5c3u) >> 24) + 1u;
        if (idx > 127u) idx = 127u;
    }
    u32 step = RD32(TAIL_RELEASES + 4u * idx) << 7;
    if ((int)level < 0) level = 0x7fffffffu;
    for (u32 k = 0; k < (u32)DRUM_FADE_MOST && step != 0; ++k) {
        if (level < step) return 1;
        level -= step;
    }
    return 0;
}

// Drum voice v of a drum extra on slot `slot` (its state in): the drum sampler's object when the voice is a tail that
// the choke ends soon (it sounds, its key is up and it is not fading yet, it has rendered since its hit (+0x34 0: a
// key hit again restarts the voice), its key in a one-shot or group mode, its fade short: drum_fades_soon), else 0.
static u32 drum_tail(u32 v, u32 slot) {
    if (RD8(TAIL_DRUM_ACTIVE + v) == 0) return 0;
    u32 obj = RD32(TAIL_DRUM_OBJECTS + 4u * v);
    if (obj == 0 || RD32(obj) != DRUM_SAMPLER_TABLE) return 0;
    if (RD32(obj + 0x2cu) != 2u || RD8(obj + 0x35u) != 0 || RD8(obj + 0x34u) != 0) return 0;   // held, fading, or a hit not yet heard
    u32 key = RD32(TAIL_DRUM_KEYS + 4u * v);
    if (key >= 24u) return 0;
    u32 kr = TAIL_KEY_RECORDS + 0x300u * (slot & 7u) + 32u * key;
    u32 mode = RD32(kr + 0xcu) >> 29;
    if (mode != 1u && mode != 2u) return 0;
    return drum_fades_soon(kr, RD32(obj + 0x1cu)) ? obj : 0u;
}

// After extra `x`'s render, its state still in (first_any only): its tails, the voices that sound with their key up and
// may be ended (a synth's: every one the unit is not itself stealing or fading, states 6 to 8; a drum's: drum_tail's). A
// voice seen so the first time gets the next stamp: the oldest tail has the lowest.
static void tails_after(Extra* x, u32 kind, u32 slot) {
    u32 tails = 0;
    if (kind == (u32)SYNTH) {
        for (u32 v = 0; v < 6u; ++v) {
            u32 state = RD32(TAIL_RECORDS + 20u * v);
            if (RD8(TAIL_ACTIVE + v) != 0 && (state < (u32)ENVELOPE_STEAL || state > 8u)) tails |= 1u << v;
        }
        if (tails != 0) tails &= ~held_voices();
    } else {
        for (u32 v = 0; v < 8u; ++v)
            if (drum_tail(v, slot) != 0) tails |= 1u << v;
    }
    for (u32 fresh = tails & ~x->tails, v = 0; fresh != 0; fresh >>= 1, ++v)
        if ((fresh & 1u) != 0) x->tail_stamp[v] = ++tail_stamps;
    x->tails = tails;
}

// Voices `given` of the tails asked of extra `x`, freed by its render in this block, give their room to the extra they
// were asked for (its tail_fresh, counted off the load from the next block on); that extra is told once all asked of x
// are silent or given up.
static void tails_told(Extra* x, u32 given) {
    u32 f = x->end_for;
    if (f == 0 || f > (u32)OP1F_EXTRAS) return;
    Extra* m = &extras[f - 1u];
    m->tail_fresh += x->end_each * count_bits(given);
    if (x->end_mask == 0 && x->falling == 0) {
        if (m->tail_wait != 0) m->tail_wait = m->tail_wait - 1u;
        x->end_for = 0;
    }
}

// Before extra `x`'s render, after its notes (its state in): each voice of its end_mask that is still a tail begins its
// end and is followed (falling): a synth voice the steal's fall from its level, as the firmware's own steal does (state
// 6, its age 0), which the render ends within this block (state 7); a drum sampler's voice the choke (+0x35 1, +0x2c 2),
// which fades it in a few renders and frees it. A voice already silent, one whose key is held again or that the unit
// itself is taking for a note of its own (a synth's state 6 to 8), or that is no tail any more is given up: no room (a
// silent one's last render is not in this block's cost). The voices begun counted (guard_tails).
static void tails_begin(Extra* x, u32 kind, u32 slot) {
    u32 mask = x->end_mask, gone = 0, begun = 0;
    x->end_mask = 0;
    u32 held = kind == (u32)SYNTH ? held_voices() : 0u;
    for (u32 v = 0; v < (u32)TAIL_VOICES; ++v) {
        u32 bit = 1u << v;
        if ((mask & bit) == 0) continue;
        if (kind == (u32)SYNTH) {
            if (v >= 6u || (held & bit) != 0) continue;
            if (RD8(TAIL_ACTIVE + v) == 0) {                                            // its release ended by itself
                gone |= bit;
                continue;
            }
            u32 state = RD32(TAIL_RECORDS + 20u * v);
            if (state >= (u32)ENVELOPE_STEAL && state <= 8u) continue;                  // the unit's own steal or fade: let be
            RD32(TAIL_RECORDS + 20u * v) = ENVELOPE_STEAL;
            RD32(TAIL_RECORDS + 20u * v + 4u) = 0;
        } else {
            if (RD8(TAIL_DRUM_ACTIVE + v) == 0) {
                gone |= bit;
                continue;
            }
            u32 obj = drum_tail(v, slot);
            if (obj == 0) continue;
            RD8(obj + 0x35u) = 1;
            RD32(obj + 0x2cu) = 2u;
        }
        begun |= bit;
    }
    x->falling |= begun;
    x->tails &= ~gone;
    guard_tails = guard_tails + count_bits(begun);
    tails_told(x, 0);
}

// After its render (its state still in): each voice of x that is ending (falling) and is now silent: a synth voice whose
// fall is over (state 7, its stolen note pending: there is none) freed as a voice whose release ended (its active byte
// 0, its state and level 0, so that the next render starts nothing), a voice the render freed taken as it is; their room
// told (tails_told) while x still sounds or waits. A synth voice still falling is followed into the next render; a voice
// a note of its own took again is let be, its room not counted.
static void tails_follow(Extra* x, u32 kind) {
    u32 gone = 0;
    for (u32 v = 0; v < (u32)TAIL_VOICES; ++v) {
        u32 bit = 1u << v;
        if ((x->falling & bit) == 0) continue;
        if (kind == (u32)SYNTH) {
            u32 state = RD32(TAIL_RECORDS + 20u * v);
            if (v >= 6u) {
                x->falling &= ~bit;
            } else if (RD8(TAIL_ACTIVE + v) == 0) {
                gone |= bit;
            } else if (state == (u32)ENVELOPE_PENDING) {
                RD8(TAIL_ACTIVE + v) = 0;
                RD32(TAIL_RECORDS + 20u * v) = 0;
                RD32(TAIL_RECORDS + 20u * v + 8u) = 0;
                gone |= bit;
            } else if (state != (u32)ENVELOPE_STEAL) {
                x->falling &= ~bit;
            }
        } else {
            u32 obj = RD32(TAIL_DRUM_OBJECTS + 4u * v);
            if (RD8(TAIL_DRUM_ACTIVE + v) == 0) gone |= bit;
            else if (obj == 0 || RD32(obj + 0x2cu) != 2u || RD8(obj + 0x35u) == 0) x->falling &= ~bit;   // hit again
        }
    }
    x->falling &= ~gone;
    x->tails &= ~gone;
    // An extra that sounds no more and waits for nothing after this block, or that fades out in it (its fade's end then
    // ends its voices), is a ring to the guard, its whole cost taken off the load (ring_cost): its tails' room is in
    // that already.
    u32 still = 0;
    if (x->fade == (u32)FADE_NONE) {
        still = RD32(LIST_COUNT) != 0 || waiting(x) != 0;
        for (u32 v = 0; v < 8u && !still; ++v)
            still = kind == (u32)SYNTH ? (v < 6u && RD8(TAIL_ACTIVE + v) != 0) : RD8(TAIL_DRUM_ACTIVE + v) != 0;
    }
    tails_told(x, still ? gone : 0u);
}

// Extra i's voices dropped (emptied or quieted): its tails none, and those asked of it gone with it, their extra told.
static void tails_drop(u32 i) {
    Extra* x = &extras[i];
    x->end_mask = 0;
    x->falling = 0;
    x->tails = 0;
    tails_told(x, 0);                                                                   // no room: what they cost goes with the extra's own
    x->end_for = 0;
}

// What ending one tail of extra `x` frees: what one more voice costs it, learned (voice_part); 0 while not learned.
static u32 voice_room(const Extra* x) {
    u32 v = voice_part(x);
    return v == (u32)NO_PART ? 0u : v;
}

// Tails of the extras other than `i` marked to end for extra i's note, oldest first, until the room they free reaches
// `need`. 0 when all of them together cannot (nothing marked); else the room marked, and each extra with a tail marked
// counted in i's wait. An extra fading out, on a sound that goes first, with tails marked for another extra's note, or
// whose voice cost is not learned gives none.
static u32 end_oldest_tails(u32 i, u32 need) {
    u32 avail[OP1F_EXTRAS], each[OP1F_EXTRAS], total = 0;
    for (u32 j = 0; j < (u32)OP1F_EXTRAS; ++j) {
        const Extra* y = &extras[j];
        avail[j] = 0;
        each[j] = 0;
        if (j == i || y->sound >= 16u || y->fade != (u32)FADE_NONE || y->tails == 0) continue;
        if (y->end_for != 0 && y->end_for != i + 1u) continue;
        if (is_first(y->sound)) continue;
        u32 room = voice_room(y);
        if (room == 0) continue;
        avail[j] = y->tails & ~y->end_mask & ~y->falling;
        each[j] = room;
        total += room * count_bits(avail[j]);
    }
    if (total < need) return 0;
    Extra* x = &extras[i];
    u32 got = 0;
    while (got < need) {
        u32 bj = NO_EXTRA, bv = 0, stamp = 0;
        for (u32 j = 0; j < (u32)OP1F_EXTRAS; ++j)
            for (u32 v = 0; v < (u32)TAIL_VOICES; ++v)
                if ((avail[j] & (1u << v)) != 0 && (bj == (u32)NO_EXTRA || (int)(extras[j].tail_stamp[v] - stamp) < 0)) {
                    bj = j;
                    bv = v;
                    stamp = extras[j].tail_stamp[v];
                }
        if (bj == (u32)NO_EXTRA) break;                                                 // never: total covers need
        Extra* y = &extras[bj];
        avail[bj] &= ~(1u << bv);
        y->end_mask |= 1u << bv;
        y->end_each = each[bj];
        if (y->end_for == 0) {
            y->end_for = i + 1u;
            x->tail_wait = x->tail_wait + 1u;
        }
        got += each[bj];
    }
    return got;
}

// Extra i's wait for tails over (its credit kept: the load still holds what the tails gone freed): the tails still
// marked for it unmarked (those already ending go on, their room told to nobody).
static void wait_over(u32 i) {
    Extra* x = &extras[i];
    x->tail_wait = 0;
    x->tail_since = 0;
    for (u32 j = 0; j < (u32)OP1F_EXTRAS; ++j)
        if (extras[j].end_for == i + 1u) {
            extras[j].end_mask = 0;
            extras[j].end_for = 0;
        }
}

// Extra i's waiting notes thrown, or the extra given to another sound: its wait over and its credit dropped.
static void wait_drop(u32 i) {
    wait_over(i);
    extras[i].tail_credit = 0;
    extras[i].tail_fresh = 0;
}

// A note on of extra i at place `at` of its waiting list that the budget refuses, `short_by` cycles over it. 1: take it,
// tails gone in an earlier block having freed that much (tail_credit); 2: it waits (tails ending for it: marked now,
// ending, or silent in this block only); 0: refuse it as before (its sound does not go first, it has waited
// TAIL_WAIT_MOST busy blocks, or the tails there are cannot free that much). A wait for another note is over first.
static u32 goes_first(u32 i, u32 short_by, u32 at) {
    Extra* x = &extras[i];
    if (first_any == 0 || !is_first(x->sound)) {
        if (x->tail_since != 0) wait_over(i);
        return 0;
    }
    if (x->tail_since != 0 && x->tail_at != at) wait_over(i);                           // its note left the list: taken back, dropped
    if (x->tail_credit >= short_by) {
        wait_over(i);
        return 1;
    }
    if (x->tail_since != 0 && busy_blocks - x->tail_since >= (u32)TAIL_WAIT_MOST) {
        wait_over(i);
        return 0;
    }
    if (x->tail_wait != 0 || x->tail_fresh != 0) {
        if (x->tail_since == 0) x->tail_since = busy_blocks;
        x->tail_at = at;
        return 2;
    }
    if (end_oldest_tails(i, short_by - x->tail_credit) == 0) {
        wait_over(i);
        return 0;
    }
    if (x->tail_since == 0) x->tail_since = busy_blocks;
    x->tail_at = at;
    return 2;
}

// The waiting notes of extra `x` taken, NOTES_A_BLOCK at most, while it is swapped in (`sound`, its instrument `kind`
// and its `slot` there). A note on finds room under the budget: the load less the rings' cost, and the room of every
// note on taken in this block, this one included (the rings never keep a note out: they are the first to go). Its own
// room: `room` (room_of), and after a note taken, room_next (`first`: this block built it, its build asked once). The
// harness runs it with its stand-ins for the note functions and the firmware's words.
static void take_notes(Extra* x, u32 sound, u32 kind, u32 slot, u32 room, u32 first) {
    u32 base = load > ring_cost ? load - ring_cost : 0u;
    u32 budget = guard_budget;
    u32 tail = x->wait_tail;
    for (u32 n = 0; n < (u32)NOTES_A_BLOCK && tail != x->wait_head; ++n) {
        u32 at = tail;
        u32 entry = x->wait[tail & (WAIT - 1)];
        tail = tail + 1u;
        if ((entry & SKIP) != 0) continue;                                              // taken back
        u32 note = (entry >> 8) & 0xffu, velocity = entry & 0xffu, pack = (entry >> PACK_SHIFT_W) & 7u;
        if (velocity != 0) {
            x->room_last = room;
            u32 need = room_taken + room;
            u32 over = x->fade != (u32)FADE_NONE || need < room_taken || base + need < base || base + need > budget;
            if (over && x->fade == (u32)FADE_NONE && need >= room_taken && base + need >= base) {
                u32 go = goes_first((u32)(x - extras), base + need - budget, at);       // a sound that goes first
                if (go == 2u) {                                                         // it waits, the notes after it too
                    x->wait_tail = at;
                    return;
                }
                if (go == 1u) over = 0;
            }
            if (over) {
                u32 no = x->fade != (u32)FADE_NONE ? x->fade_why : (u32)WHY_BUDGET;
                refused = refused + 1u;
                if (no == (u32)WHY_BUDGET) guard_refused = guard_refused + 1u;
                last_reason = no;
                lose(pack, sound, note, OP1F_EXTRA_REFUSED, no);
                continue;
            }
            if (RD32(LIST_COUNT) >= (u32)EXTRA_ENTRIES) {
                refused = refused + 1u;
                last_reason = WHY_LIST_FULL;
                lose(pack, sound, note, OP1F_EXTRA_REFUSED, WHY_LIST_FULL);
                continue;
            }
            x->velocity = velocity;                                                     // the dispatcher's last velocity, as a key press leaves it
            RD8(LAST_VELOCITY) = (u8)velocity;
            if (kind == (u32)SYNTH) {
                NOTE_ON(note, velocity, 1u, 0u);
            } else {                                                                    // at the slot's octave, as a key press: -4 to 4 taken
                int octave = (int)RD32(DRUM_OCTAVE + 4u * slot);
                if (octave < -4) octave = -4;
                if (octave > 4) octave = 4;
                DRUM_ON(note, velocity, 1u, 0u, (octave << 3) + (octave << 2));
            }
            notes_on = notes_on + 1u;
            room_taken = need;
            room = room_next(room, first);                                              // the notes after a build's first: the guard's room each
            first = 0;
            held_on(x, note, pack);
        } else {
            if (kind == (u32)SYNTH) NOTE_OFF(note, 0u, 1u, 0u);
            else DRUM_OFF(note, 0u, 1u, 0u);
            notes_off = notes_off + 1u;
            held_off(x, note);
        }
    }
    x->wait_tail = tail;
    if (x->tail_since != 0) wait_over((u32)(x - extras));                               // its waiting note taken, refused or taken back
}

// Before extra `x` is built for `sound` (emptied, notes waiting, nothing swapped in): 1 when its first waiting note on
// within this block's reach (NOTES_A_BLOCK entries, as take_notes reads them) finds the build's room `room`, as
// take_notes asks it: the build runs and take_notes takes that note. Else 0 and nothing is built: each note on within
// reach is refused (WHY_BUDGET; each would ask the same room) and the note offs and entries taken back within reach
// are dropped (nothing sounds on an emptied extra). No note on within reach: no build, the entries dropped.
static u32 build_takes(Extra* x, u32 sound, u32 room) {
    u32 tail = x->wait_tail, on = 0, at = 0;
    for (u32 n = 0; n < (u32)NOTES_A_BLOCK && tail != x->wait_head; ++n) {
        u32 entry = x->wait[tail & (WAIT - 1)];
        at = tail;
        tail = tail + 1u;
        if ((entry & SKIP) == 0 && (entry & 0xffu) != 0) {
            on = 1;
            break;
        }
    }
    if (on) {
        u32 base = load > ring_cost ? load - ring_cost : 0u;
        u32 need = room_taken + room;
        if (need >= room_taken && base + need >= base) {
            if (base + need <= guard_budget) return 1u;
            u32 go = goes_first((u32)(x - extras), base + need - guard_budget, at);     // a sound that goes first
            if (go == 1u) return 1u;
            if (go == 2u) return 0;                                                     // it waits for tails: nothing refused, nothing built
        }
    }
    tail = x->wait_tail;
    for (u32 n = 0; n < (u32)NOTES_A_BLOCK && tail != x->wait_head; ++n) {
        u32 entry = x->wait[tail & (WAIT - 1)];
        tail = tail + 1u;
        if ((entry & SKIP) != 0 || (entry & 0xffu) == 0) continue;                      // taken back, or a note off
        x->room_last = room;
        refused = refused + 1u;
        guard_refused = guard_refused + 1u;
        last_reason = WHY_BUDGET;
        lose((entry >> PACK_SHIFT_W) & 7u, sound, (entry >> 8) & 0xffu, OP1F_EXTRA_REFUSED, WHY_BUDGET);
    }
    x->wait_tail = tail;
    if (x->tail_since != 0) wait_over((u32)(x - extras));                               // no note of it waits any more
    return 0;
}

// Whether extra `x`, emptied for a build for `sound` of what `key` names with notes waiting, may be built in this
// block. One build a block (build_now, cleared by guard_block): after another extra's, 0 and its notes wait for the
// next block, nothing refused or told. Else build_takes with build_room. On 1 the build goes on unless the line pool
// has no clean line for it (its notes wait); run_extra takes the block's build (build_now) only when it goes on, so an
// extra that cannot build holds no other back.
static u32 may_build(Extra* x, u32 sound, const BuildKey& key) {
    if (build_now != 0) return 0;
    return build_takes(x, sound, build_room(sound, key));
}

// Base 77: PERFS's stack (module/build_b75_usage.cpp). Before the live render the phase word says the live render runs,
// so that a pack's part timed in it is placed there; after it, the block's split is taken: the live sound, and each
// extra's sound and last block when the extras ran in this one (`extras`), else none. Not on the PC's build of this
// unit, whose tests stand in for neither.
#ifndef OP1F_HOST
extern "C" void op1f_usage_live() OP1F_NAMED("op1f_usage_live");
extern "C" void op1f_usage_block(u32 live, u32 n, const u32* sounds, const u32* costs) OP1F_NAMED("op1f_usage_block");
#define USAGE_LIVE() op1f_usage_live()
#define USAGE_BLOCK(live, n, sounds, costs) op1f_usage_block(live, n, sounds, costs)
#else
#define USAGE_LIVE() ((void)0)
#define USAGE_BLOCK(live, n, sounds, costs) ((void)(live), (void)(n), (void)(sounds), (void)(costs))
#endif

static u32 live_timed(Render live_render, u32 r0, u32 r1, u32 r2, u32 extras_ran = 0) {
    USAGE_LIVE();
    u32 t = cycles_now();
    u32 answer = live_render(r0, r1, r2);
    live_last = cycles_now() - t;
    u32 kind = RD32(INSTRUMENT);
    u32 sounds[OP1F_EXTRAS], costs[OP1F_EXTRAS];
    u32 n = 0;
    if (extras_ran)
        for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
            if (extras[i].cost_last == 0 || extras[i].sound >= 16u) continue;
            sounds[n] = extras[i].sound;
            costs[n] = extras[i].cost_last;
            ++n;
        }
    USAGE_BLOCK(kind == (u32)SYNTH ? (RD32(BUILT_SLOT[SYNTH]) & 7u) : 8u, n, sounds, costs);
    return answer;
}

// The end of extra `i`'s fade, after its last block (`fading`, its FADE_* then): its ring over (by the guard, or taken
// by another sound: the routing then empties it), or a cut by the guard (WHY_BUDGET), it keeps its build and its sound,
// its voices ended (quiet_extra, keep_extra); a cut for another reason (the rest for an install) drops it.
static void end_fade(u32 i, u32 fading) {
    Extra* x = &extras[i];
    if (fading == (u32)FADE_RING) {
        quiet_extra(i);                                                                 // its ring is over; its sound and build stay its own
    } else if (fading == (u32)FADE_CUT) {
        if (x->fade_why == (u32)WHY_BUDGET) keep_extra(i, WHY_BUDGET);                  // its waiting notes thrown, its build kept
        else drop_extra(i, x->fade_why);                                                // its waiting notes thrown, the extra dropped
    }
}

// Extra `x` neither sounding nor ringing nor fading, whose waiting entries within this block's reach (NOTES_A_BLOCK, as
// take_notes reads them) hold no note on (the note offs of the notes the guard let go, say): those entries dropped
// without a swap, 1 (it renders nothing). On an extra with nothing sounding a note off ends nothing in the firmware and
// nothing is told, as build_takes drops them; each still ends its held note, so that the guard never lets go a note
// its pack has ended. Else 0, nothing dropped.
static u32 drop_offs(Extra* x) {
    if (x->sounding != 0 || x->ring_left != 0 || x->fade != (u32)FADE_NONE) return 0;
    u32 tail = x->wait_tail;
    for (u32 n = 0; n < (u32)NOTES_A_BLOCK && tail != x->wait_head; ++n) {
        u32 entry = x->wait[tail & (WAIT - 1)];
        tail = tail + 1u;
        if ((entry & SKIP) == 0 && (entry & 0xffu) != 0) return 0;                      // a note on: take_notes takes them
    }
    tail = x->wait_tail;
    for (u32 n = 0; n < (u32)NOTES_A_BLOCK && tail != x->wait_head; ++n) {
        u32 entry = x->wait[tail & (WAIT - 1)];
        tail = tail + 1u;
        if ((entry & SKIP) == 0) held_off(x, (entry >> 8) & 0xffu);                     // a note off: its held note ended
    }
    x->wait_tail = tail;
    if (x->tail_since != 0) wait_over((u32)(x - extras));                               // no note on of it waits: no wait
    return 1u;
}

// 3 to 6 of the head's list for extra `i`: 1 when it rendered (its output added to the sums), else 0.
static u32 run_extra(u32 i, u32 live, u32 locked, u32 r0, u32 r1, u32 r2) {
    Extra* x = &extras[i];
    x->cost_last = 0;
    u32 render_before = x->render_last;                                                 // its render in the last block, for its notes' room
    x->render_last = 0;
    u32 sound = x->sound;
    if (sound >= 16u) return 0;                                                         // empty
    if (x->sounding == 0 && x->ring_left == 0 && waiting(x) == 0) return 0;             // nothing to do
    u32 kind = sound >> 3, slot = sound & 7u;                                           // the extra's instrument and its slot there
    u32 built = RD32(BUILT_SLOT[live]);
    if (kind == live && (RD32(SCREEN_SLOT[live]) == slot || built == slot)) {           // 3: let go
        drop_extra(i, WHY_UNIT_ON_SLOT);
        return 0;
    }
    u32 type = RD32(TYPES[kind] + 4u * slot);
    u32 live_type = (kind == live && built < 8u) ? RD32(TYPES[live] + 4u * built) : 0xffffffffu;   // of the other instrument: never the same type
    u32 live_ride = (kind == (u32)SYNTH && live_type == 12u) ? op1f_engines_rides(built) : 0u;      // the pack's engine the unit's own sound plays
    u32 why = kind == (u32)SYNTH ? type_refusal(x, i, type, live_type, slot, live_ride) : drum_refusal(type, slot);
    if (why != 0) {                                                                     // 4: refused
        drop_extra(i, why);
        return 0;
    }
    if (locked && x->type == (u32)NOT_BUILT) return 0;                                  // 5: nothing built yet; the notes wait
    if (drop_offs(x)) return 0;                                                         // nothing sounds and no note on waits: no swap

    // 6 (or 5 with an extra already built: no build, no notes)
    u32 t0 = cycles_now();
    u32 build = 0;
    u32 ride = (kind == (u32)SYNTH && type == 12u) ? op1f_engines_rides(slot) : 0u;
    u32 fx_word = RD32(FX_TYPES[kind] + 4u * slot), lfo_word = RD32(LFO_TYPES[kind] + 4u * slot);
    u32 dry = op1f_effects_extra_dry(sound);                                            // a pack's effect there: the extra plays dry
    BuildKey key = { type, ride, fx_word, lfo_word, dry };                              // what a build sets up
    if (!locked && (x->type != type || x->ride != ride || x->fx_word != fx_word || x->lfo_word != lfo_word || x->dry != dry)) {
        if (x->fade == (u32)FADE_CUT) {                                                 // to be dropped anyway: its state is no more its sound's
            drop_extra(i, x->fade_why);
            return 0;
        }
        u32 fading = x->fade;
        lose_held(x, WHY_STOPPED);                                                      // what still sounded is told (let go)
        empty_extra(i);                                                                 // built again: the sound, its engine, effect or LFO changed
        if (fading != (u32)FADE_NONE) return 0;                                         // its ring is over; its notes wait for the next block
        if (waiting(x) == 0) return 0;                                                  // it only rang: nothing to build for
        if (!may_build(x, sound, key)) return 0;                                        // another's build this block (its notes wait), or its first note on refused: nothing built
        build = 1;
    }
    if (!build && x->line < (u32)OP1F_EXTRA_LINES && lines[x->line].state == (u32)LINE_WIPE) return 0;   // its line being cleared: its notes wait
    u32 fx = fx_this_block(x, build, fx_word, dry);                                     // the extra's effect this block
    if (build && (fx == 0u || fx == 7u)) {                                              // a delay or a cwo: a line of the pool, clean
        u32 clean = NO_LINE, stale = 0, given = 0;
        for (u32 l = 0; l < (u32)OP1F_EXTRA_LINES; ++l) {
            u32 state = lines[l].state;
            if (state == (u32)LINE_CLEAN) {
                clean = l;
                break;
            }
            if (state == (u32)LINE_STALE) stale = 1u;
            if (lines[l].at != 0 || lines[l].handle >= 0) given = 1u;                    // given, or still to be given
        }
        if (clean == (u32)NO_LINE) {
            if (stale) return 0;                                                        // one being cleared: the notes wait
            throw_wait(x, given ? (u32)WHY_NOT_READY : (u32)WHY_NO_MEMORY);             // in use or not given yet, or none given ever
            return 0;
        }
        lines[clean].state = LINE_USED;
        x->line = clean;
    }
    if (build) build_now = 1;                                                           // it goes on: the block's one build
    u32 live_fx =built < 8u ? RD32(FX_TYPES[live] + 4u * built) : 0xffffffffu;        // the live sound's effect type
    fx_off_now = fx == (u32)NO_LAYER ? 1u : 0u;
    if (fx == 4u || fx == 5u) {                                                         // spring, mother: memory at a fixed address, one holder
        u32 h = fx - 4u;
        if (live_fx == fx || (fx_holder[h] != (u32)NO_EXTRA && fx_holder[h] != i)) {
            fx_off_now = 1;
            fx_left_out = fx_left_out + 1u;
        } else {
            fx_holder[h] = i;
        }
    }
    line_now = ((fx == 0u || fx == 7u) && x->line < (u32)OP1F_EXTRA_LINES) ? 1u : 0u;   // it holds one from its build
    u32 engine = build ? type : x->type;
    vocoder_now = ((kind == (u32)SYNTH && engine == 15u) || fx == 8u) ? 1u : 0u;
    keep_now = type == live_type ? 1u : 0u;
    pair_now = 0;
    if (has_pairs(type)) {                                                              // another sound of its type renders beside it
        u32 beside = keep_now;
        for (u32 j = 0; j < (u32)OP1F_EXTRAS; ++j)
            if (j != i && extras[j].type == type && extras[j].sound < 8u) beside = 1u;
        pair_now = beside;
    }
    pool_set(engine, build ? ride : x->ride, fx, lfo_this_block(x, build, lfo_word));  // the pool's parts, for swap_in and swap_out
    extra_now = sound + 1u;
    BARRIER();
    swap_in(i, kind, slot);
    u32 swapped = cycles_now() - t0;
    if (build && kind == (u32)SYNTH) {
        op1f_engines_extra_building(i + 1u);                                            // a pack's engine: this extra's own objects
        FACTORY(type, SIX_WORDS, slot);                                                 // the six engine objects, in its pool
        op1f_engines_extra_building(0u);
        x->ride = ride;
        if (type == 4u) {                                                               // the String: its own six lines of the base's
            u32 lines = x->string_lines;
            for (u32 v = 0; v < 6u; ++v) RD32(RD32(SIX_WORDS + 4u * v) + 0x18u) = lines + STRING_LINE * v;
        }
        x->type = type;
    }
    if (build && kind == (u32)DRUM) {
        DRUM_FACTORY(type, EIGHT_WORDS, slot);                                          // the eight engine objects, in its pool
        x->ride = 0;
        // Its level ramp set on its target, and its dynamics stage a copy of the live one's as it stands now.
        RD32(DRUM_RAMP) = RD32(RAMP_TARGET);
        RD32(DRUM_RAMP + 4u) = RD32(RAMP_TARGET + 4u);
        copy_words((volatile u32*)DYNAMICS, HOT->store_live + DYNAMICS_AT, DYNAMICS_WORDS);
        x->type = type;
    }
    if (build) {
        build_layers(x, kind, fx_word, lfo_word, dry);
        if (vocoder_now) seed_vocoder();
    }
    if (!locked) {
        if (x->off_note != 0) {                                                         // the guard let this held note go
            u32 note = x->off_note - 1u;
            x->off_note = 0;
            if (kind == (u32)SYNTH) NOTE_OFF(note, 0u, 1u, 0u);
            else DRUM_OFF(note, 0u, 1u, 0u);
        }
        for (u32 k = 0; k < x->held_count;) {                                           // held notes ended by op1f_extra_stop or a note off with no room
            if ((x->held_pack[k] & (u32)HELD_END) == 0) {
                ++k;
                continue;
            }
            u32 note = x->held_note[k];
            held_remove(x, k);
            if (kind == (u32)SYNTH) NOTE_OFF(note, 0u, 1u, 0u);
            else DRUM_OFF(note, 0u, 1u, 0u);
            notes_off = notes_off + 1u;
        }
        u32 room = room_of(x, render_before, build);
        take_notes(x, sound, kind, slot, room, build);
    }
    if (x->end_mask != 0) tails_begin(x, kind, slot);                                   // tails ended for a sound that goes first
    u32 waves = (pair_now && type == WAVES_TYPE) ? 1u : 0u;                            // DrWave beside DrWave: its waves by voice
    if (waves) {
        u32 tw = cycles_now();
        waves_in(x);
        swapped += cycles_now() - tw;
    }
    clear_words((volatile u32*)BUS, 256u);
    BARRIER();
    u32 tr = cycles_now();
    if (kind == (u32)SYNTH) RENDER(r0, r1, r2);
    else DRUM_RENDER(r0, r1, r2);
    x->render_last = cycles_now() - tr;                                                 // the render alone: the room of its next notes
    BARRIER();
    if (x->falling != 0) tails_follow(x, kind);                                         // those ending: freed when over, told
    if (first_any != 0) tails_after(x, kind, slot);
    else x->tails = 0;
    // Faded out in this block: marked by the guard or the routing, or a ring at its longest (its last block, nothing
    // sounding or waiting): the output times a ramp from 63/64 down to 0.
    u32 ramp = (x->fade != (u32)FADE_NONE ||
                (x->sounding == 0 && x->ring_left == 1u && waiting(x) == 0 && RD32(LIST_COUNT) == 0)) ? 1u : 0u;
    // Its first render after the guard let it go keeping its build (fade_in): the output times a ramp from 0 up to
    // 63/64; a fade out in the same block wins.
    u32 rise = (x->fade_in != 0 && ramp == 0) ? 1u : 0u;
    u32 loud = 0;                                                                       // every sample's size, or'ed (x ^ sign: no overflow)
    if (!ramp && !rise) {
        loud = add_out((int*)sum_left, (int*)sum_right, (const int*)OUT_LEFT, (const int*)OUT_RIGHT, OUT_WORDS);
    } else {
        volatile int* out_l = (volatile int*)OUT_LEFT;
        volatile int* out_r = (volatile int*)OUT_RIGHT;
        volatile int* sl = sum_left;
        volatile int* sr = sum_right;
        for (u32 k = 0; k < (u32)OUT_WORDS; ++k) {
            int l = out_l[k], r = out_r[k];
            loud |= (u32)(l ^ (l >> 31)) | (u32)(r ^ (r >> 31));
            if (ramp) {
                int g = 63 - (int)k;
                l = (l >> 6) * g;
                r = (r >> 6) * g;
            } else if (rise) {
                l = (l >> 6) * (int)k;
                r = (r >> 6) * (int)k;
            }
            sl[k] = add_saturating(sl[k], l);
            sr[k] = add_saturating(sr[k], r);
        }
    }
    x->fade_in = 0;
    u32 t_out = cycles_now();
    if (waves) waves_out(x);
    swap_out(i, kind, slot);
    BARRIER();
    extra_now = 0;
    u32 t1 = cycles_now();
    swapped += t1 - t_out;

    // The ring (x->sounding is this block's, from the swap back): while a voice or a note is there the ring's count is
    // full; after that it runs down, and ends early on enough quiet blocks in a row under the floor. An effect that
    // rings, on this block, makes both longer and raises the floor; such a ring that runs to its longest empties the
    // extra (build_b59_extra_limits.h: the numbers).
    u32 fading = x->fade;
    u32 ring_quiet_most = OP1F_EXTRA_RING_QUIET, ring_longest = OP1F_EXTRA_RING_BLOCKS, ring_floor = OP1F_EXTRA_RING_FLOOR;
    if (!fx_off_now && RD8(FX_ON[kind] + slot) != 0) {
        if (fx == 0u) ring_quiet_most = OP1F_EXTRA_QUIET_DELAY;
        else if (fx == 7u) ring_quiet_most = OP1F_EXTRA_QUIET_CWO;
        else if (fx == 4u) ring_quiet_most = OP1F_EXTRA_QUIET_SPRING;
        else if (fx == 5u) ring_quiet_most = OP1F_EXTRA_QUIET_MOTHER;
        if (ring_quiet_most != (u32)OP1F_EXTRA_RING_QUIET) {
            ring_longest = OP1F_EXTRA_FX_BLOCKS;
            ring_floor = OP1F_EXTRA_FX_FLOOR;
        }
    }
    if (x->sounding != 0) {
        x->ring_left = ring_longest;
        x->ring_quiet = 0;
    } else if (x->ring_left != 0) {
        x->ring_quiet = (loud >> ring_floor) != 0 ? 0u : x->ring_quiet + 1u;
        if (x->ring_quiet >= ring_quiet_most) {
            x->ring_left = 0;
        } else if (x->ring_left > ring_longest) {                                       // the effect was switched off: the shorter count
            x->ring_left = ring_longest;
        } else if (--x->ring_left == 0 && ring_longest != (u32)OP1F_EXTRA_RING_BLOCKS) {
            empty_extra(i);                                                             // an effect's ring at its longest: the next note builds a clean extra
        }
    }

    u32 cost = t1 - t0;
    x->cost_last = cost;
    if (!build && fading == (u32)FADE_NONE && x->voices != 0 && x->voices <= (u32)ROOM_VOICES) {   // trial B: learned
        if (x->voices == 1u) {
            x->cost_one = cost;
        } else {
            x->cost_many = cost;
            x->many_voices = x->voices;
        }
    }
    if (build) {                                                                        // what setting its sound up cost: the next build's room
        BuildCost* c = &build_cost[sound];                                              // word by word: no library copy
        c->cost = cost;
        c->key.type = key.type;
        c->key.ride = key.ride;
        c->key.fx_word = key.fx_word;
        c->key.lfo_word = key.lfo_word;
        c->key.dry = key.dry;
    }
    x->period_sum += cost;
    if (cost > x->period_most) x->period_most = cost;
    x->period_swap += swapped;
    if (++x->period_blocks >= (u32)PERIOD_BLOCKS) {
        x->shown_cycles = x->period_sum >> PERIOD_SHIFT;
        x->shown_most = x->period_most;
        x->shown_swap = x->period_swap >> PERIOD_SHIFT;
        x->shown_sound = sound;
        x->shown_type = type;
        x->shown_fx = x->fx;
        x->shown_lfo = x->lfo;
        x->shown_periods = x->shown_periods + 1u;
        x->period_blocks = 0;
        x->period_sum = 0;
        x->period_most = 0;
        x->period_swap = 0;
    }
    end_fade(i, fading);
    return 1u;
}

// ---- the guard on the cost ----
// The rule: the sound the unit itself plays is never cut. When the whole block takes too much, the extras lose:
// an extra's ring first, then a new note does not start and the longest-held note is let go, then an extra is faded
// out whole. The live render is never skipped, shortened or faded.

// The extra with the largest last cost, not 0, not fading, not idle (nothing sounding, ringing or waiting: an extra
// whose fade ended keeping its build still shows its fade block's cost); `ringing`: only an extra that only rings.
// NO_EXTRA: none.
static u32 costliest(u32 ringing) {
    u32 best = NO_EXTRA, most = 0;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        const Extra* x = &extras[i];
        if (x->sound >= 16u || x->fade != (u32)FADE_NONE) continue;
        if (x->sounding == 0 && x->ring_left == 0 && waiting(x) == 0) continue;           // idle: nothing to cut
        if (ringing && (x->sounding != 0 || waiting(x) != 0 || x->ring_left == 0)) continue;
        u32 c = x->cost_last;
        if (c > most) {
            most = c;
            best = i;
        }
    }
    return best;
}

// At the start of a busy block: the last block's figures read and kept; then the cut and the steps over the budget.
static void guard_block() {
    u32 took = RD32(BLOCK_TOOK);
    busy_blocks = busy_blocks + 1u;
    if (busy_blocks == 0) busy_blocks = 1;                                              // 0 is "no wait" (tail_since)
    u32 fall = load - (load >> 4);
    load = took > fall ? took : fall;
    load_shown = load;
    u32 excess = load - took;                                                           // what the load holds over the last block's cost (load >= took)
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {                                        // a sound that goes first: tails gone for its notes
        Extra* x = &extras[i];
        x->tail_credit -= x->tail_credit >> 4;                                          // the load's peak falls a sixteenth a block: their share in it too
        if (x->tail_credit > excess) x->tail_credit = excess;                           // and it holds no more of them than its excess
        x->tail_credit += x->tail_fresh;                                                // silent in the last block: its cost still had them
        x->tail_fresh = 0;
    }
    guard_idle = 0;
    room_taken = 0;
    build_now = 0;
    if (took >= (u32)OP1F_EXTRA_BLOCK) late_blocks = late_blocks + 1u;
    u32 rings = 0, extras_cost = 0;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        const Extra* x = &extras[i];
        extras_cost += x->cost_last;
        if (x->sounding == 0 && waiting(x) == 0) rings += x->cost_last;
    }
    ring_cost = rings;

    // The cost of the last block, published every 512 busy blocks.
    u32 live = live_last;
    cost_took_sum += took;
    if (took > cost_took_most) cost_took_most = took;
    cost_live_sum += live;
    if (live > cost_live_most) cost_live_most = live;
    cost_extras_sum += extras_cost;
    if (extras_cost > cost_extras_most) cost_extras_most = extras_cost;
    if (++cost_blocks >= (u32)PERIOD_BLOCKS) {
        shown_took = cost_took_sum >> PERIOD_SHIFT;
        shown_took_most = cost_took_most;
        shown_live = cost_live_sum >> PERIOD_SHIFT;
        shown_live_most = cost_live_most;
        shown_extras = cost_extras_sum >> PERIOD_SHIFT;
        shown_extras_most = cost_extras_most;
        cost_periods = cost_periods + 1u;
        cost_blocks = 0;
        cost_took_sum = cost_took_most = 0;
        cost_live_sum = cost_live_most = 0;
        cost_extras_sum = cost_extras_most = 0;
    }

    // 1. The cut: a block far too long fades the costliest extra out, one a block; it keeps its build (end_fade).
    u32 cut = 0;
    if (took > guard_cut) {
        u32 c = costliest(0);
        if (c != (u32)NO_EXTRA) {
            extras[c].fade = FADE_CUT;
            guard_cuts = guard_cuts + 1u;
            cut = 1;
        }
    }
    // 2. Over the budget for OP1F_EXTRA_OVER blocks in a row, and every OP1F_EXTRA_PACE blocks after while it stays:
    // one step, the first that applies.
    if (load > guard_budget) over_blocks = over_blocks + 1u;
    else over_blocks = 0;
    if (cut || over_blocks < (u32)OP1F_EXTRA_OVER || ((over_blocks - OP1F_EXTRA_OVER) & (OP1F_EXTRA_PACE - 1)) != 0) return;
    u32 r = costliest(1);                                                               // a. a ring ended
    if (r != (u32)NO_EXTRA) {
        extras[r].fade = FADE_RING;
        guard_rings = guard_rings + 1u;
        return;
    }
    u32 oldest = NO_EXTRA, stamp = 0;                                                   // b. the longest-held note let go
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        const Extra* x = &extras[i];
        if (x->sound >= 16u || x->fade != (u32)FADE_NONE || x->off_note != 0 || x->held_count == 0) continue;
        if ((x->held_pack[0] & (u32)HELD_END) != 0) continue;                         // being ended by its pack anyway
        if (oldest == (u32)NO_EXTRA || x->held_stamp[0] < stamp) {                      // kept in the order of their note ons
            oldest = i;
            stamp = x->held_stamp[0];
        }
    }
    if (oldest != (u32)NO_EXTRA) {
        Extra* x = &extras[oldest];
        u32 note = x->held_note[0];
        x->off_note = note + 1u;
        lose(x->held_pack[0], x->sound, note, OP1F_EXTRA_LET_GO, WHY_BUDGET);         // told to the pack of its last note on
        held_remove(x, 0);
        guard_let_go = guard_let_go + 1u;
        return;
    }
    u32 c = costliest(0);                                                               // c. nothing held: an extra faded out whole
    if (c != (u32)NO_EXTRA) {
        extras[c].fade = FADE_CUT;
        guard_cuts = guard_cuts + 1u;
    }
}

// The state record's extras' words, after a busy block: each extra with work shows its sound and held notes; `free`
// the extras a note on of a new sound could take (empty, idle or only ringing: pick_extra's); `room` whether one more
// note has room under the guard now; `load` the guard's load, 256 at the budget (a multiply and a shift).
static void publish_state(u32 rest) {
    u32 free = 0;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        const Extra* x = &extras[i];
        u32 work = x->sound < 16u && (x->sounding != 0 || x->ring_left != 0 || waiting(x) != 0);
        state.sound[i] = work ? (int)x->sound : -1;
        state.notes[i] = work ? x->held_count : 0u;
        if (x->sound >= 16u || (x->sounding == 0 && waiting(x) == 0)) free = free + 1u;
    }
    state.free = free;
    u32 base = load > ring_cost ? load - ring_cost : 0u;
    u32 need = room_taken + guard_room;
    state.room = (!rest && need >= room_taken && base + need >= base && base + need <= guard_budget) ? 1u : 0u;
    u32 l = load < (u32)LOAD_MOST ? load : (u32)LOAD_MOST;
    state.load = (l * (u32)LOAD_MUL) >> LOAD_SHIFT;
    state_idle = 0;
}

// The "nothing to do" path: the guard's state cleared once, and the state record set to "all free" (`room` 0 while the
// extras rest).
static void guard_rest(u32 rest) {
    u32 room = rest ? 0u : 1u;
    if (state.room != room) state.room = room;
    if (guard_idle) return;
    guard_idle = 1;
    load = 0;
    load_shown = 0;
    over_blocks = 0;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        extras[i].cost_last = 0;
        extras[i].render_last = 0;                                                      // a note after the rest asks the whole room
    }
    if (state_idle) return;
    state_idle = 1;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        state.sound[i] = -1;
        state.notes[i] = 0;
    }
    state.free = OP1F_EXTRAS;
    state.room = room;
    state.load = 0;
}

// The stops of op1f_extra_stop not taken yet, taken: for each, the pack's queued notes before the stop's head taken
// back (SKIP; nothing at or past it is the stop's), then its notes on the extras (stop_pack_extras). Every extra's
// notes came from entries before the queue's tail, and the tail never passes a stop's head before the stop is taken:
// so nothing the pack queued after its stop is ended. A stop whose head lies past the head this block read (the pack
// queued and stopped after the block read it) takes back what lies before this block's head and stays to be taken
// again at a later block, so that the notes between the two heads never sound; taking it twice ends nothing more.
static void take_stops(u32 head) {
    for (u32 p = 0; p < (u32)PACKS; ++p) {
        u32 seq = stop_seq[p];
        if (seq == stop_done[p]) continue;
        u32 tail = queue_tail, at = stop_head[p];
        if (at - tail > head - tail) {
            if (at - tail > (u32)QUEUE) {                                               // never: not a head of this queue
                stop_done[p] = seq;
                continue;
            }
            at = head;                                                                  // past this block's head: again later
        } else {
            stop_done[p] = seq;
        }
        for (u32 t = tail; t != at; ++t) {
            u32 entry = queue[t & (QUEUE - 1)];
            if (((entry >> PACK_SHIFT_Q) & 7u) == p && (entry & 0xffu) != 0) queue[t & (QUEUE - 1)] = entry | SKIP;
        }
        stop_pack_extras(p);
    }
}
static volatile u32 stops;                              // every pack's stops, counted by the writers: one word for the idle path
static u32 stops_taken;

// The rest while packs are installed (rule 10 of the header): the door's word, set from a file's begin until the door
// is idle again, or the frame side's `resting`, which holds the rest until the door has been idle for REST_AFTER.
extern "C" volatile u32 op1f_door_installing OP1F_NAMED("op1f_door_installing");   // module/build_r4c_door.cpp
static volatile u32 resting;                            // the frame side's: the extras rest
static inline u32 rest_now() { return (op1f_door_installing | resting) != 0 ? 1u : 0u; }

// At a busy block while the extras rest: every queued note thrown (each note on refused, WHY_INSTALL), every extra's
// waiting notes too, and each extra that sounds or rings faded out in this block, then dropped (its held notes told:
// let go, WHY_INSTALL). A fade the guard began already ends as the guard began it, its build kept (end_fade): the unit
// restarts after an install anyway.
static void rest_extras(u32 head) {
    throw_queue(head, WHY_INSTALL);
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        Extra* x = &extras[i];
        if (x->sound >= 16u) continue;
        throw_wait(x, WHY_INSTALL);
        if ((x->sounding != 0 || x->ring_left != 0) && x->fade == (u32)FADE_NONE) {
            x->fade = FADE_CUT;
            x->fade_why = WHY_INSTALL;
        }
    }
}

static u32 render_busy(u32 live, Render live_render, u32 head, u32 rest, u32 r0, u32 r1, u32 r2);

// `live`: the instrument the unit is on, whose render the block function was about to call (SYNTH or DRUM).
static u32 render_with_extra(u32 live, u32 r0, u32 r1, u32 r2) {
    Render live_render = live == (u32)SYNTH ? RENDER : DRUM_RENDER;
    // 2: a block run from another thread, or the sound off: the live render alone, untimed, and nothing of the extras'
    // state read or written (the audio thread is the one writer of the rings, the lists and the record's words).
    if (RD32(AUDIO_OFF) != 0) return live_render(r0, r1, r2);
    u32 head = queue_head;
    u32 rest = rest_now();
    if (head == queue_tail && extras_busy() == 0) {                                     // 1: nothing to do
        u32 s = stops;
        if (s != stops_taken) {                                                         // a stop with nothing to stop: taken
            u32 all = 1;                                                                // but one whose head lies past this block's
            for (u32 p = 0; p < (u32)PACKS; ++p) {
                if (stop_seq[p] == stop_done[p]) continue;
                if (stop_head[p] == head) stop_done[p] = stop_seq[p];
                else all = 0;
            }
            if (all) stops_taken = s;
        }
        guard_rest(rest);
        return live_timed(live_render, r0, r1, r2);
    }
    u32 answer = render_busy(live, live_render, head, rest, r0, r1, r2);
    if (begun) publish_state(rest);
    return answer;
}

static u32 render_busy(u32 live, Render live_render, u32 head, u32 rest, u32 r0, u32 r1, u32 r2) {
    guard_block();
    BARRIER();                                                                          // the entries are read after the head
    if (begun == 0) {                                                                   // the extras' state as an empty extra's
        for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
            empty_extra(i);
            extras[i].sound = NO_SOUND;
        }
        begun = 1;
    }
    if (RD32(INSTRUMENT) != live) return live_timed(live_render, r0, r1, r2);          // never (the block function chose the call by this word): the notes wait
    stops_taken = stops;
    take_stops(head);
    if (queue_lost != 0) {                                                              // a note was lost: every extra let go whole, no note left on
        queue_lost = 0;
        for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) drop_extra(i, WHY_QUEUE_FULL);
        throw_queue(head, WHY_QUEUE_FULL);
        return live_timed(live_render, r0, r1, r2);
    }
    if (rest) rest_extras(head);                                                        // packs are being installed
    u32 locked = (RD8(PATCH_LOCK) != 0 || RD8(DRUM_LOCK) != 0) ? 1u : 0u;
    if (!locked && !rest) route_notes(head);
    clear_words((volatile u32*)sum_left, OUT_WORDS);
    clear_words((volatile u32*)sum_right, OUT_WORDS);
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {                                        // an idle extra gives its spring or mother up
        const Extra* x = &extras[i];
        if (x->sounding != 0 || x->ring_left != 0 || waiting(x) != 0) continue;
        for (u32 k = 0; k < 2u; ++k)
            if (fx_holder[k] == i) fx_holder[k] = NO_EXTRA;
    }
    u32 rendered = 0;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) rendered |= run_extra(i, live, locked, r0, r1, r2);
    if (rendered == 0) return live_timed(live_render, r0, r1, r2, 1u);

    clear_words((volatile u32*)BUS, 256u);                                              // the block function cleared it once
    u32 answer = live_timed(live_render, r0, r1, r2, 1u);
    mix_into((int*)OUT_LEFT, (const int*)sum_left, OUT_WORDS);
    mix_into((int*)OUT_RIGHT, (const int*)sum_right, OUT_WORDS);
    return answer;
}

extern "C" u32 op1f_extra_render(u32 r0, u32 r1, u32 r2) { return render_with_extra(SYNTH, r0, r1, r2); }
extern "C" u32 op1f_extra_render_drum(u32 r0, u32 r1, u32 r2) { return render_with_extra(DRUM, r0, r1, r2); }

// ---- the calls for packs ----

// A card's pack number, 0 to 7; PACKS when it has not joined. Any thread: the count once, then the cards below it.
static u32 pack_of(const Op1fCard* card) {
    if (card == 0) return PACKS;
    u32 count = joined_count;
    BARRIER();                                                                          // the cards are read after the count
    for (u32 k = 0; k < count && k < (u32)PACKS; ++k)
        if (joined[k] == card) return k;
    return PACKS;
}

static u32 join_full_said;                             // the list-full line said once (the display thread)

extern "C" int op1f_extra_join(const Op1fCard* card) {
    if (card == 0) return 0;
    int answer = 1, added = 0;
    u32 count;
    unsigned was = op1f_mask();
    count = joined_count;
    u32 k = 0;
    while (k < count && joined[k] != card) ++k;
    if (k == count) {                                                                   // a new one: the card first, then the count
        if (count < (u32)PACKS) {
            joined[count] = card;
            BARRIER();
            joined_count = count + 1u;
            added = 1;
        } else {
            answer = 0;
        }
    }
    op1f_unmask(was);
    if (added) {
        asked = 1;                                                                      // the frame side asks for the extras' memory
        op1f_log(3, LOG_FILE, 9, "extra sounds: '%.16s' joined (%u of %u)", card->name, count + 1u, (u32)PACKS);
    } else if (!answer && !join_full_said) {
        join_full_said = 1;
        op1f_log(2, LOG_FILE, 10, "extra sounds: '%.16s' not joined: the list is full (%u)", card->name, (u32)PACKS);
    }
    return answer;
}

// One entry on the queue, inside the writer's section: 1, or 0 when the queue is full (counted; a note off lost so
// lets every extra go at the next block, so that no note is left on).
static int queue_put(u32 pack, u32 sound, u32 note, u32 velocity) {
    int answer = 1;
    unsigned was = op1f_mask();
    u32 head = queue_head;
    if (head - queue_tail >= (u32)QUEUE) {
        refused_queue = refused_queue + 1u;
        if (velocity == 0) queue_lost = 1;
        answer = 0;
    } else {
        queue[head & (QUEUE - 1)] = (pack << PACK_SHIFT_Q) | (sound << 16) | (note << 8) | velocity;
        BARRIER();                                                                      // the entry before the head
        queue_head = head + 1u;
    }
    op1f_unmask(was);
    return answer;
}

// A sound and a note a call may name: sound 0 to 15, note 0 to 127, a drum sound's note one of its 24 keys, 53 to 76.
static u32 note_fits(u32 sound, u32 note) {
    if (sound > 15u || note > 127u) return 0;
    if (sound > 7u && (note < 53u || note > 76u)) return 0;
    return 1u;
}

extern "C" int op1f_extra_note_on(const Op1fCard* card, unsigned sound, unsigned note, unsigned velocity) {
    u32 pack = pack_of(card);
    if (pack >= (u32)PACKS || !note_fits(sound, note) || velocity == 0 || velocity > 127u) return 0;
    return queue_put(pack, sound, note, velocity);
}

extern "C" int op1f_extra_note_off(const Op1fCard* card, unsigned sound, unsigned note) {
    u32 pack = pack_of(card);
    if (pack >= (u32)PACKS || !note_fits(sound, note)) return 0;
    return queue_put(pack, sound, note, 0u);
}

// A stop of `pack`, inside the caller's section of op1f_mask: the queue's head and the stop's count; the audio side
// takes it at its next block (take_stops). op1f_extra_stop's, and op1f_extra_lost's when it answers OP1F_EXTRA_MISSED.
static void stop_mark(u32 pack) {
    stop_head[pack] = queue_head;
    stop_seq[pack] = stop_seq[pack] + 1u;
    stops = stops + 1u;
}

// The stop, inside the writer's section. Never refused for room.
extern "C" int op1f_extra_stop(const Op1fCard* card) {
    u32 pack = pack_of(card);
    if (pack >= (u32)PACKS) return 0;
    unsigned was = op1f_mask();
    stop_mark(pack);
    op1f_unmask(was);
    return 1;
}

// The oldest record not read yet, inside a section of op1f_mask (the audio thread writes the ring). A ring written
// over: one record OP1F_EXTRA_MISSED, the tail moved up to the oldest record still there, and the pack stopped in the
// same section as op1f_extra_stop stops it (its notes waiting and held let go, none told), so that "take every note of
// yours as ended" holds for every note it put on the list before this read.
extern "C" int op1f_extra_lost(const Op1fCard* card, Op1fExtraLost* out) {
    u32 pack = pack_of(card);
    if (pack >= (u32)PACKS || out == 0) return 0;
    u32 word = 0;
    int answer = 1;
    unsigned was = op1f_mask();
    u32 head = lost_head[pack], tail = lost_tail[pack];
    if (head == tail) {
        answer = 0;
    } else if (head - tail > (u32)LOST) {
        lost_dropped[pack] = lost_dropped[pack] + (head - tail - (u32)LOST);
        lost_tail[pack] = head - (u32)LOST;
        word = (u32)OP1F_EXTRA_MISSED << 16;
        stop_mark(pack);
    } else {
        word = lost_ring[pack][tail & (LOST - 1)];
        lost_tail[pack] = tail + 1u;
    }
    op1f_unmask(was);
    if (answer) {
        out->sound = (unsigned char)word;
        out->note = (unsigned char)(word >> 8);
        out->how = (unsigned char)(word >> 16);
        out->why = (unsigned char)(word >> 24);
    }
    return answer;
}

extern "C" const volatile Op1fExtraState* op1f_extra_state(void) {
    return &state;
}

// Rule 12 of the header: the engines unit keeps the word; one line the first time. The display thread.
extern "C" int op1f_extra_engine_twice(const Op1fCard* card, const char* name) {
    if (card == 0 || name == 0) return 0;
    u32 got = op1f_engines_twice_set(card, name);
    if (got == 1u) op1f_log(3, LOG_FILE, 14, "extra sounds: engine '%.15s' may sound on several sounds at once", name);
    return got != 0 ? 1 : 0;
}

// Rule 13 of the header (base 66): this pack's sound that goes first, 0 to 15, any other number for none. Any thread:
// the word and first_any inside one section, so that two packs marking at once leave first_any right.
extern "C" int op1f_extra_first(const Op1fCard* card, int sound) {
    u32 pack = pack_of(card);
    if (pack >= (u32)PACKS) return 0;
    u32 word = (sound >= 0 && sound < 16) ? (u32)sound + 1u : 0u;
    unsigned was = op1f_mask();
    first_of[pack] = word;
    u32 any = 0;
    for (u32 k = 0; k < (u32)PACKS; ++k) any |= first_of[k];
    first_any = any;
    op1f_unmask(was);
    return 1;
}

// ---- the frame side: the memory, the log ----

static struct {
    QuietGate gate;
    u32 last;                                                                           // the cycle counter at the last look
    u32 last_may;                                                                       // at the last mark of the engines' wants
    u32 periods_seen[OP1F_EXTRAS];
    u32 guard_seen;                                                                     // the guard's signature at the last lines
    u32 dropped_seen[PACKS];                                                            // each pack's dropped records at its last line
    u32 door_seen;                                                                      // the cycle counter when the door's word was last seen set
} unit;

enum { REST_AFTER = 800000000u };                                                       // 2 s of cycles at 400 MHz: the door idle that long ends a rest

// The rest (rule 10 of the header): begun at the first frame that sees the door's word set (the audio side has rested
// since the word was set), ended once the door has been idle for REST_AFTER; a line at each, once a pack has joined.
static void rest_frame() {
    u32 now = cycles_now();
    if (op1f_door_installing != 0) {
        unit.door_seen = now;
        if (resting == 0) {
            resting = 1;
            if (asked) op1f_log(3, LOG_FILE, 12, "extra sounds: resting while packs are installed");
        }
    } else if (resting != 0 && now - unit.door_seen >= (u32)REST_AFTER) {
        resting = 0;
        if (asked) op1f_log(3, LOG_FILE, 13, "extra sounds: playing again");
    }
}

// The reasons in words, by number (the log's "last reason"); 0 none yet.
static const char* const WHY_WORDS[WHY_MOST + 1] = {
    "none",
    "the list of waiting notes was full",
    "the sound's engine plays no notes",
    "the engine already plays",
    "the unit is on that sound",
    "the extra held 32 notes",
    "no memory left for this sound",
    "the sound's pack engine cannot play",
    "the memory was not there yet",
    "the load guard",
    "every extra was taken",
    "packs were being installed",
    "the sound was changed",
};

// Once a pack asked: every extra's String lines and every line of the pool from the base's memory unit (cleared memory,
// polled over the frames that follow). A line given CLEAN; cleared again here when an extra was emptied with it (the
// audio side leaves a STALE line alone), then CLEAN; or when the guard let its extra go keeping its build (WIPE: the
// extra renders nothing meanwhile), then USED again, inside a section of op1f_mask so that a line the audio side
// emptied meanwhile stays STALE.
static void frame_asks() {
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        Extra* x = &extras[i];
        if (x->string_lines == 0 && x->string_handle >= 0) {
            if (x->string_handle == 0) {
                x->string_handle = op1f_memory_more(6u * STRING_LINE, 4u, "the extra String's six lines");
                if (x->string_handle <= 0) {
                    x->string_handle = -1;
                    op1f_log(1, LOG_FILE, 2, "extra sounds: extra %u: no room for the String's six lines: %s", i + 1u, op1f_memory_refusal());
                }
            } else {
                void* block = op1f_memory_block(x->string_handle);
                if (block != 0) {
                    x->string_lines = (u32)block;
                    op1f_log(3, LOG_FILE, 3, "extra sounds: extra %u: the String's six lines at 0x%08x", i + 1u, (u32)block);
                }
            }
        }
    }
    for (u32 i = 0; i < (u32)OP1F_EXTRA_LINES; ++i) {                                   // the delay's and cwo's lines, the pool
        Line* l = &lines[i];
        if (l->at == 0 && l->handle >= 0) {
            if (l->handle == 0) {
                l->handle = op1f_memory_more(LINE_BYTES, 4u, "the extras' delay or cwo line");
                if (l->handle <= 0) {
                    l->handle = -1;
                    op1f_log(1, LOG_FILE, 4, "extra sounds: no room for line %u of the delay or cwo: %s", i + 1u, op1f_memory_refusal());
                }
            } else {
                void* block = op1f_memory_block(l->handle);
                if (block != 0) {
                    l->at = (u32)block;
                    BARRIER();
                    l->state = LINE_CLEAN;
                    op1f_log(3, LOG_FILE, 5, "extra sounds: line %u of %u bytes for a delay or cwo at 0x%08x", i + 1u, LINE_BYTES, (u32)block);
                }
            }
        }
        u32 was = l->state;
        if (was == (u32)LINE_STALE || was == (u32)LINE_WIPE) {
            clear_words((volatile u32*)l->at, LINE_BYTES / 4u);
            BARRIER();
            if (was == (u32)LINE_STALE) {
                if (l->state == (u32)LINE_STALE) l->state = LINE_CLEAN;
            } else {                                                                    // held by its extra: USED again, unless the
                unsigned m = op1f_mask();                                               // audio thread emptied it meanwhile (STALE:
                if (l->state == (u32)LINE_WIPE) l->state = LINE_USED;                   // cleared again at the next frame)
                op1f_unmask(m);
            }
        }
    }
    // The state record's `ready`: every ask answered (given, or refused for good).
    u32 pending = 0;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i)
        if (extras[i].string_lines == 0 && extras[i].string_handle >= 0) pending = 1u;
    for (u32 i = 0; i < (u32)OP1F_EXTRA_LINES; ++i)
        if (lines[i].at == 0 && lines[i].handle >= 0) pending = 1u;
    if (!pending) state.ready = 1u;
}

extern "C" void op1f_extra_frame() {
    u32 kind = RD32(INSTRUMENT), slot = RD32(BUILT_SLOT[kind != 0 ? 1 : 0]);           // the state record's `live`, every frame
    if (kind <= 1u && slot < 8u) state.live = (int)((kind << 3) | slot);
    rest_frame();
    if (asked == 0) return;                                                             // no pack joined: no memory
    frame_asks();
    u32 now = cycles_now();
    if (now - unit.last_may >= 400000000u) {                                            // once a second: each extra's want of a ridden slot's engine
        unit.last_may = now;
        for (u32 slot = 0; slot < 8u; ++slot) {
            if (op1f_engines_rides(slot) == 0) continue;
            for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) op1f_engines_extra_may(slot, i);
        }
    }
    if (now - unit.last < 3200000000u) return;                                          // once in 8 seconds at most
    unit.last = now;
    u32 packs = joined_count;
    for (u32 p = 0; p < packs && p < (u32)PACKS; ++p) {                                 // a ring of lost records that overflowed: once a period
        u32 over = lost_head[p] - lost_tail[p];
        u32 dropped = lost_dropped[p] + (over > (u32)LOST ? over - (u32)LOST : 0u);
        if (dropped == unit.dropped_seen[p]) continue;
        unit.dropped_seen[p] = dropped;
        const Op1fCard* card = joined[p];
        op1f_log(2, LOG_FILE, 11, "extra sounds: '%.16s' did not read its lost notes in time: %u record(s) dropped in all",
                 card != 0 ? card->name : "?", dropped);
    }
    u32 on = notes_on, off = notes_off;
    u32 no = refused + refused_queue, gone = let_go, reason = last_reason, left = fx_left_out;
    u32 signature = quiet_start();
    u32 news[OP1F_EXTRAS], any = 0;
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        signature = quiet_mix(signature, extras[i].sound);
        signature = quiet_mix(signature, extras[i].type);
        u32 periods = extras[i].shown_periods;
        news[i] = periods != unit.periods_seen[i] ? 1u : 0u;                            // that extra rendered a period since
        unit.periods_seen[i] = periods;
        any |= news[i];
    }
    signature = quiet_mix(signature, on);
    signature = quiet_mix(signature, off);
    signature = quiet_mix(signature, no);
    signature = quiet_mix(signature, gone);
    u32 g_refused = guard_refused, g_let_go = guard_let_go, g_rings = guard_rings, g_cuts = guard_cuts, g_late = late_blocks, g_tails = guard_tails;
    u32 g_sig = quiet_start();
    g_sig = quiet_mix(g_sig, g_refused);
    g_sig = quiet_mix(g_sig, g_let_go);
    g_sig = quiet_mix(g_sig, g_rings);
    g_sig = quiet_mix(g_sig, g_cuts);
    g_sig = quiet_mix(g_sig, g_late);
    g_sig = quiet_mix(g_sig, g_tails);
    g_sig = quiet_mix(g_sig, guard_budget);
    g_sig = quiet_mix(g_sig, guard_room);
    g_sig = quiet_mix(g_sig, guard_cut);
    u32 guard_moved = g_sig != unit.guard_seen ? 1u : 0u;
    signature = quiet_mix(signature, g_sig);
    if (!quiet_period(&unit.gate, signature, any != 0 ? 1 : 0)) return;
    unit.guard_seen = g_sig;
    // A line for each extra that rendered a period since the last look, with that period's sound and cost and the room
    // the guard's rule gave its last note on; then the counts.
    for (u32 i = 0; i < (u32)OP1F_EXTRAS; ++i) {
        if (!news[i]) continue;
        const Extra* x = &extras[i];
        u32 sound = x->shown_sound, fx = x->shown_fx, lfo = x->shown_lfo;
        op1f_log(3, LOG_FILE, 1, "extra sounds: extra %u: %s %u type %u: %u cycles a block over 512 (max %u), the swap %u, fx %u lfo %u, last room %u",
                 i + 1u, sound < 8u ? "synth" : "drum", (sound & 7u) + 1u, x->shown_type, x->shown_cycles, x->shown_most, x->shown_swap,
                 fx >= (u32)NO_LAYER ? 99u : fx, lfo >= (u32)NO_LAYER ? 99u : lfo, (u32)x->room_last);
    }
    op1f_log(3, LOG_FILE, 6, "extra sounds: notes on %u off %u, refused %u (last: %s), let go %u, effect left out %u",
             on, off, no, reason <= (u32)WHY_MOST ? WHY_WORDS[reason] : "-", gone, left);
    if (any == 0 && guard_moved == 0) return;
    // The guard: its limits and counts; the cost of the last period of 512 busy blocks (mean and largest).
    op1f_log(3, LOG_FILE, 7, "extra sounds: guard: budget %u room %u (least %u) cut %u; refused %u, let go %u, rings ended %u, cut %u, late blocks %u, tails shortened %u",
             (u32)guard_budget, (u32)guard_room, (u32)OP1F_EXTRA_ROOM_LEAST, (u32)guard_cut, g_refused, g_let_go, g_rings, g_cuts, g_late, g_tails);
    op1f_log(3, LOG_FILE, 8, "extra sounds: cost: a block %u cycles (max %u), the unit's own render %u (max %u), the extras %u (max %u)",
             (u32)shown_took, (u32)shown_took_most, (u32)shown_live, (u32)shown_live_most, (u32)shown_extras, (u32)shown_extras_most);
}
