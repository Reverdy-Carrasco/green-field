// Made for OS 1.7.3 from this source's OS 1.7.0 form; every address the code uses is 1.7.3's; an address in a comment that the code does not use may still be 1.7.0's.
// Base 85: input engines. An engine whose head's flags hold OP1F_ENGINE_INPUT rides the unit's amp engine (catalog row
// "amp", type word 14) in place of dsynth: its row copies amp's defaults, a pick of it is the firmware's pick of amp,
// its sounds are "type": "amp" sounds, and the slot's ride holds while the type word reads 14. On a sound of type 14 the
// synth's stage leaves the voices out and hands the block to the amp path, which calls voice object 0's render once a
// block with the input block itself (64 frames, left and right in turn, at 44,100 a second) to work on in place, and
// the slot's eight knob words with the LFO applied; then it plays the block through the sound's effect. So the base
// changes no place of the firmware for it: at E1, when the factory has built type 14 for a slot that rides an input
// engine, the first word of the unit's own voice object 0 (its table) is pointed at the base's copy of amp's table,
// whose render word is the base's input_render; every other call of the object stays the unit's own, on the unit's own
// object. input_render hands the pack's render that block once a block (voice 0, no note, OP1F_VOICE_FRESH when it was
// handed the slot) and falls back to the unit's own render for a slot that rides no input engine, so the object needs
// no undoing until the factory makes it again. An input engine's working memory is one voice's. A sound that names an
// input engine whose pack is away plays as the unit's amp (no swap); its member is kept. No extra sound (base 59) plays
// an input engine. With no input engine registered nothing of this runs.
// Base 85: an engine switched off, by one render or by the guard, may be given another go from PERFS
// (op1f_engines_back, module/build_b85_back.h): "until the next start" below means until then or until that go. Its
// measures and its guard's part are begun anew, the voices of every slot that rides it (the live set's and the extras';
// an input engine's one voice on the amp path, in_amp) are owed a `reset` and handed over fresh, as a swap hands them,
// so that it resumes on nothing it held when it went
// off, and `off` is cleared last. The engine keeps the reason its off line told the red box (`lost`), and the box is
// told it is back (op1f_lost_back) once for each engine that comes back after its off line was said. Its line says it
// is back.
// Base 76: nothing is switched off for what a pack declares (the owner's rule, 2026-12-13). An engine is switched off
// until the next start for one of two things only: one render that takes more than OP1F_ENGINE_OFF, at once, as
// before; or the guard of the unit's whole sound (module/build_b76_guard.h) choosing it, when the sound's blocks run out
// of time while it plays and its cost grew or took the most. Each engine's record holds its part of the guard (its pack's card
// slot set at the registration), and every render, an extra's too, is told to it beside its pack's usage; a render
// finds the guard's choice and switches the engine off the unit's own way, not called, silent. The rule of bases 75
// and before (OP1F_STAGE_OVER_CALLS renders in a second over twice the cost declared and over it and
// OP1F_STAGE_CYCLES_SPARE) is gone: the declared cost is said in the registration's line and the period's lines count
// the renders over it, nothing more. The display thread's line of each engine switched off names its pack in the red
// box too (op1f_lost_add: OP1F_LOST_BUDGET for the guard's, OP1F_LOST_SLOW for one render's). No engine was given
// another go before the next start until base 85 (above).
// Base 65: more values (module/build_r6e_card.h, "Base 65: more values"; the unit module/build_b64_more.cpp). An
// engine's table may be OP1F_ENGINE_MORE_BYTES long: its tail is the more values unit's to judge. A slot's ride is told
// to that unit on the display thread, where this unit writes or reads its member: OP1F_MORE_PICKED with the engine's
// table where the member is written after a pick, 0 where a pick or a build of the unit's own engine ends the ride;
// OP1F_MORE_LOADED with the table the slot rides (0: none, or its pack away) at a load's ride, at the start, and at
// every member read, the same ride too. A voice's render (an extra's too) asks that unit for the slot's more values at the
// tick wave_render reads, and hands an Op1fVoiceBlockMore when it answers more than 0, else the 52-byte block as before.
// Base 46: 128 engines of packs in all (OP1F_ENGINES_MOST; 8 before), and every table safe up to 255: a ride's mark of an
// engine that is away above every ride, the period's figures in each engine's record (not on the display thread's
// stack), two lines of the store an engine, an engine whose sounds are done for the start passed by at a frame in one
// byte, one engine's sounds checked a frame, and the start's lines of the engines past the sixteenth said in one line.
// Step R6d, base 30, the release's base: the engines unit's sibling. A sibling of base 29's engines unit,
// which stays as it was: everything of it is here as it was, its stubs are still module/build_r6_engines.s, and these
// are added or changed:
//   the sounds within the firmware's limit: before an engine's sounds are written into the unit's sound list, the
//       unit's user sounds are counted by the firmware's own count, the one its save asks before it saves (synth and
//       drum together; 500 at most, 100 on a unit that holds content/op1.classic); the engine's missing sounds are
//       written only when at least 20 stay free for the owner's own saves after them, all of them or none, with a line
//       either way. The count is said at each start an engine is registered. The base never takes a sound off the disk
//   a value as heard (level 10): each synth slot's values as its voices last rendered them, the LFOs applied, kept by
//       the audio thread between two steps of a sequence word, for op1f_param_heard (module/build_r6d_effects.cpp)
//       through op1f_engines_param_heard; the value as set where no voice of the slot rendered in the last few blocks
//   a sound loaded onto a slot: its member is read once the slot's build has come (while `settling` holds it), so that
//       a ride is never let go on the type word of the sound that was there before (base 29's review, F-1)
//   the lines count synth sounds from 1, as every other unit and the checklists do (base 29's review, F-2)
// Base 47: an LFO layer's wave (module/build_r11_lfos.cpp) may move a pack engine's values for one block.
// op1f_engines_wave_in hands the wave a synth slot's values, op1f_engines_wave_out keeps what it added to each, and
// the next block's render adds that, held to the engine's range: a move plays one block late, and level 10's heard
// values are the moved ones. With no wave registered the render tests one word and does as base 46's.
// Base 48: the firmware's check before a user sound is added (the one its save asks) may be a pack's. The base holds
// the check's first eight bytes to stock's by their CRC-32, as its table holds a site's: while they are stock's, an
// engine's sounds are weighed by the limits above as before (500, 100 with the classic content, 20 left free); once a
// pack holds the check, the base asks the check itself when it weighs the room, after the firmware's count was to be
// had: 1 gives room to all of the engine's missing sounds, 0 none, and the lines say the check is a pack's.
// R36: an engine pack taken off leaves its sounds' folder, which the hidden-folders unit (module/build_r36_hidden.cpp)
// leaves out of the sound list while every sound in it is one the base wrote. For each engine whose folder the base made
// and whose pack's version has all its sounds there, this unit keeps the record user/pf/.sounds-<engine>
// (module/build_r36_hidden.h): each sound's size, CRC-32 and name as the base wrote it. Made or checked once a start, one
// engine at a time, a step a frame: the record read (it holds the pack's version: nothing more), then each of the pack's
// sounds held to its file (a file that is not the text the base writes for it has no line), then the record written whole
// through the folders unit. The record's steps write no sound, and the store keeps its format. At a folder's first
// record (no record file, or a test build's of the version alone), after the pack's sounds: the folder listed once, by the
// firmware's dir_open (0x8c051e28), dir_next (0x8c0a4bd0, an entry's name at +11) and dir_close (0x8c0a57d4),
// the calls the hidden-folders unit makes; then one file a frame, a line for each that names the engine.
// What base 29's unit said follows and holds.
//
// Step R6, the base pack of level 9: synth engines (OS 1.7.0+0). A unit of its own, new at R6.
//
// A pack adds a synth engine through an ask of its card (OP1F_ASK_ENGINE, its table an Op1fEngine,
// module/build_r6_card.h). Every engine rides the unit's own engine dsynth: the unit keeps dsynth in the sound and in
// its files (its name, its eight knob words), and the base makes the pack's engine sound in its place. The unit's
// voices, envelope, velocity, play mode, glide, mix, effect, LFOs, knobs, MIDI and files stay the unit's own. What the
// units of the base share is in module/build_r6_base.h; the two places of the firmware this unit stands at are named
// there, E1 and E2, each read in both images.
//
// What this unit does, by where it runs:
//   the catalog's read (the start's thread, op1f_engines_catalog_read, called by the catalog's unit): the first call
//       checks every ask of kind OP1F_ASK_ENGINE of the cards in use and registers those in order, ids 32 and on; every
//       call adds the registered engines' rows to the document's `synth_types`. No line: the lines come at the first
//       frame
//   a synth engine built (E1, op1f_engine_built, from the stub after the firmware's factory has returned; the audio
//       thread, the key thread or the start's): when the sound the owner sees rides an engine and the six words hold the
//       firmware's dsynth, the base's six voice objects take their places
//   a block (the audio thread, the base's voice objects): the pack's `render` for a voice whose sound rides a
//       registered engine with its memory, silence for every other; a note's start and release only counted
//   a pick in the engine list or by MIDI (E2, op1f_engine_pick_do, the key thread or MIDI's): a ride begun or ended,
//       then the firmware's own pick (an engine of a pack's is picked as the firmware's dsynth)
//   a sound put on a slot (op1f_engines_assign, from the values unit at F4, the background worker): a loaded sound's
//       ride set from its member before the unit builds it; the engine job's sound named after the engine
//   a frame (the display thread, op1f_engines_frame, from the cards unit): the lines, the start values after a pick,
//       the rides held against the type words, the member written and read through the values unit, the voices'
//       memory, `reset` calls, the swap from the display thread, the engines' own sounds written, the period's lines
//   the helpers op1f_param_get, op1f_param_set and op1f_riding for kind 8, through op1f_engines_param_get and its two
//       neighbours; the names the LFO pages show for kind 0 (op1f_engines_names, which level 8's W4 asks); the page's
//       standing and its answer ahead (op1f_engines_standing, op1f_engines_ahead)
//
// What the firmware needs of these, where the code meets it (the readings name each address in both firmwares):
//   the synth's six voice objects are six words; the factory fills them for the type it is handed and the slot the
//       owner sees; an object's first word is its table, and the firmware calls through it only: +0x8 render (object,
//       out, the eight knob words of the block), +0xc start and +0x14 release (object, the slot's knob words), +0x1c
//       the stereo answer (object), +0x20, +0x24, +0x28 and +0x10, +0x18 answered by dsynth's table words, which the
//       base copies, and two destructors no code calls
//   a slot's type word (dsynth is 12), its eight knob words (a value shifted left by sixteen), the slot the owner sees,
//       the slot built, the instrument whose block runs, the pitch and the velocity words of a voice's block
//   dsynth's knob rows: eight bytes a knob, the lowest (signed halfword), the highest (unsigned halfword)
//   the knob setter (record, words) puts the eight words into the record's document as the knobs do
//   the catalog's rows are jsoncpp values of twelve bytes, the kind byte at +4 (1 an integer, 2 an unsigned one, 4 a
//       string, 6 an array, 7 an object); each function is handed only the kinds it takes
//
// The threads. The registration on the thread of the start, before the first build; a build on the audio thread, the
// key thread or the start's; a block on the audio thread; a note's start on the note's thread or inside the block; a
// pick on the key thread or MIDI's; a sound's assign on the background worker; the frame and the helpers' work on the
// display thread. What other threads write is single words, or a few words inside a short mask. Nothing here says a
// line but from the display thread; nothing waits; nothing is divided by a number that is not a power of two (the
// module links no runtime) and nothing is multiplied in 64 bits. With no engine pack and no sound naming one, nothing of
// this unit runs on the audio thread, and the frame tests one word. Compiled for the PC as it is, with OP1F_HOST
// defined: the stand-ins come in through a header of the PC's own (base 48: tools/tests/host/mock_engines_r6d.h, for
// the room of the engines' sounds, tools/tests/test_engines_room.py; base 53: the record of the sounds it wrote, with
// module/build_r36_hidden.cpp, tools/tests/test_engines_hidden.py; the unit's other tests this tree does not hold).

#include "build_r6d_base.h"                             // R6d: level 9's names, and level 10's
#include "build_r17_sample.h"                           // base 48: op1f_sample_crc8, the CRC-32 of eight bytes as the base's table holds a site's
#include "build_r36_hidden.h"                           // R36: the records of the sounds the base wrote, and what the hidden-folders unit asks
#include "build_b59_extra_limits.h"                     // Base 59: extra sounds: OP1F_EXTRAS, how many at once
#include "build_b76_guard.h"                            // Base 76: the guard of the unit's whole sound: an engine's part (stand-ins on the PC)
#include "build_b70_lost.h"                             // Base 76: the red box's reasons, for an engine switched off
#include "build_b82_label.h"                            // Base 82: a label in the unit's lists
#include "build_b85_back.h"                             // Base 85: op1f_engines_back, an engine switched off given another go
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"     // the gate's half for the power popup: this unit is handed no frame to see it by
#endif
#include "build_q_quiet.h"
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

typedef void (*PickFn)(u32 id, u32 slot);
typedef u32 (*CursorFn)(u32 slot, u8* found);         // the engine list's cursor: the catalog id of a slot's engine
typedef void (*KnobSetFn)(u32 record, const u32* words);
typedef u32 (*ScreenOfFn)(u32 type);
typedef const void* (*JsonMemberFn)(const void* value, const char* key);
typedef u32 (*JsonSizeFn)(const void* value);
typedef const void* (*JsonElementFn)(const void* value, u32 index);
typedef void (*JsonMakeFn)(void* value, int kind);
typedef void* (*JsonPlaceFn)(void* value, const char* key);
typedef void* (*JsonAppendFn)(void* array, const void* value);
typedef void* (*JsonAssignFn)(void* to, const void* from);
typedef void (*JsonDestroyFn)(void* value);
typedef void (*JsonTextFn)(void* value, const char* text);
typedef void (*JsonNumberFn)(void* value, int number);
typedef int (*JsonIntFn)(const void* value);
typedef int (*FileSizeFn)(const char* path);
typedef int (*IsFolderFn)(const char* path);
typedef int (*MakeFoldersFn)(const char* path);
typedef int (*OpenFn)(const char* path, const char* mode);
typedef int (*ReadFn)(void* buffer, u32 size, u32 count, int handle);
typedef int (*WriteFn)(const void* data, u32 size, u32 count, int handle);
typedef void (*CloseFn)(int handle);
typedef int (*RenameFn)(const char* from, const char* to);
typedef void* (*DirOpenFn)(const char* path);          // R36
typedef void* (*DirNextFn)(void* handle);
typedef int (*DirCloseFn)(void* handle);
typedef int (*CountFn)();                              // R6d
typedef u32 (*ClassicFn)();
typedef u32 (*MayAddFn)();                             // base 48

// The room of the pick's entry (module/build_r6_engines.s): the firmware's pick as it always was. The factory's room is
// the stub's alone.
extern "C" u8 op1f_engine_pick_room[] OP1F_NAMED("op1f_engine_pick_room");

// Base 65: the header's words for more values and the more values unit's two calls (module/build_r6e_card.h, "Base 65:
// more values"; module/build_b64_more.h), named here where those headers are not read (this unit reads base 29's
// header), as module/build_r6d_base.h names base 47's. The same layout as the header's: the sizes are held below. The
// two calls are weak: a base linked without the unit reads their addresses as 0. On the PC a harness that stands in
// for the unit defines OP1F_HOST_MORE and the two names before it takes this file in; any other has the unit away.
#ifndef OP1F_BUILD_R6E_CARD_H
enum { OP1F_MORE_MOST = 64, OP1F_ENGINE_MORE_BYTES = 292, OP1F_VOICE_MORE_BYTES = 60 };
struct Op1fVoiceBlockMore { Op1fVoiceBlock block; const int* more; unsigned more_count; };
#endif
// Base 85: an input engine's flag and its block, as module/build_r6e_card.h has them ("Base 85: input engines").
#ifndef OP1F_BUILD_R6E_CARD_H
enum { OP1F_ENGINE_INPUT = 2 };
enum { OP1F_INPUT_FRAMES = 64, OP1F_INPUT_RATE = 44100 };
#endif
static_assert((unsigned)OP1F_ENGINE_INPUT == 2u && (unsigned)OP1F_INPUT_FRAMES == 64u && (unsigned)OP1F_INPUT_RATE == 44100u, "base 85's input engines, as the header has them");
#ifndef OP1F_BUILD_B64_MORE_H
enum { OP1F_MORE_PICKED = 1, OP1F_MORE_LOADED = 2 };
enum { OP1F_MORE_ENGINE = 0 };
extern "C" void op1f_more_ride(unsigned place, unsigned which, const void* table, unsigned how) OP1F_NAMED("op1f_more_ride") __attribute__((weak));
extern "C" unsigned op1f_more_hand(unsigned place, unsigned which, const void* table, unsigned tick, int* out) OP1F_NAMED("op1f_more_hand") __attribute__((weak));
#endif
static_assert(sizeof(Op1fVoiceBlockMore) == 60 && (unsigned)OP1F_VOICE_MORE_BYTES == 60u && (unsigned)OP1F_ENGINE_MORE_BYTES == 292u &&
              (unsigned)OP1F_MORE_MOST == 64u, "base 65's engine with more values and its block, as the header has them");
#if !defined(OP1F_HOST) || defined(OP1F_HOST_MORE)
#define MORE_RIDE(place, table, how) (&op1f_more_ride != 0 ? op1f_more_ride((place), (unsigned)OP1F_MORE_ENGINE, (table), (how)) : (void)0)
#define MORE_HAND(place, table, tick, out) (&op1f_more_hand != 0 ? op1f_more_hand((place), (unsigned)OP1F_MORE_ENGINE, (table), (tick), (out)) : 0u)
#else
#define MORE_RIDE(place, table, how) ((void)(place), (void)(table), (void)(how))
#define MORE_HAND(place, table, tick, out) ((void)(place), (void)(table), (void)(tick), (void)(out), 0u)
#endif

#ifdef OP1F_HOST
#define OP1F_ENGINES_R6_UNIT
#include "mock_engines_r6d.h"                           // the PC's stand-ins: the firmware's memory and calls, the masks, the clock (R6d: and the count)
#define ENGINES_APART
#else
#define RD32(a) (*(volatile u32*)(a))
#define RD16(a) (*(volatile u16*)(a))
#define RD8(a) (*(volatile u8*)(a))
#define WR32(a, v) (*(volatile u32*)(a) = (u32)(v))
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#define BARRIER() asm volatile("" : : : "memory")
// The processor's cycle counter, read with a memory clobber so that the compiler moves no load or store of the call it
// times across the stamp.
static inline u32 cycles_now() {
    u32 c;
    asm volatile("%0 = CYCLES;" : "=d"(c) : : "memory");
    return c;
}
#define STOCK_KNOB_SET ((KnobSetFn)0x8d4f689cu)
#define STOCK_ENGINE_SCREEN ((ScreenOfFn)0x8fc274acu)
#define STOCK_ENGINE_CURSOR ((CursorFn)0x8d4f7b82u)       // (slot, the byte it sets when the catalog holds the slot's type)
#define STOCK_JSON_MEMBER ((JsonMemberFn)0x8c084f74u)
#define STOCK_JSON_SIZE ((JsonSizeFn)0x8c084c22u)
#define STOCK_JSON_ELEMENT ((JsonElementFn)0x8c084ee0u)
#define STOCK_JSON_MAKE ((JsonMakeFn)0x8c085ba8u)
#define STOCK_JSON_PLACE ((JsonPlaceFn)0x8c085e84u)
#define STOCK_JSON_APPEND ((JsonAppendFn)0x8c085d54u)
#define STOCK_JSON_ASSIGN ((JsonAssignFn)0x8c0845b8u)
#define STOCK_JSON_DESTROY ((JsonDestroyFn)0x8c0844e0u)
#define STOCK_JSON_TEXT ((JsonTextFn)0x8c084430u)
#define STOCK_JSON_NUMBER ((JsonNumberFn)0x8c083b1cu)
#define STOCK_JSON_INT ((JsonIntFn)0x8c084840u)
#define STOCK_FILE_SIZE ((FileSizeFn)0x8c051f9cu)             // -1 when there is no file
#define STOCK_IS_FOLDER ((IsFolderFn)0x8c052054u)             // 1 when the path opens as a folder
#define STOCK_MAKE_FOLDERS ((MakeFoldersFn)0x8c05206cu)
#define STOCK_OPEN ((OpenFn)0x8fcba988u)                      // a handle, -1 when it cannot be opened
#define STOCK_READ ((ReadFn)0x8fcba954u)
#define STOCK_WRITE ((WriteFn)0x8fcba8c0u)
#define STOCK_CLOSE ((CloseFn)0x8fcba8acu)
#define STOCK_RENAME ((RenameFn)0x8c051f88u)                  // 1 when it was made
#define STOCK_DIR_OPEN ((DirOpenFn)0x8c051e28u)               // R36: 0 when the folder cannot be opened (a path without the ending slash)
#define STOCK_DIR_NEXT ((DirNextFn)0x8c0a4bd0u)               // an entry, its name at +11; 0 at the end
#define STOCK_DIR_CLOSE ((DirCloseFn)0x8c0a57d4u)
// R6d: the firmware's count of the user sounds, synth and drum together (each total less its factory count), the one
// its own save asks (its caller, the check before a save, holds its answer against the limit); it stops the unit when
// either total is 0, which is why the base reads the two totals first. And whether the unit holds content/op1.classic
// (the same caller takes 100 sounds then, else 500), a byte the firmware keeps once it has looked.
#define STOCK_USER_SOUNDS ((CountFn)0x8d4fee88u)
#define STOCK_CLASSIC ((ClassicFn)0x8fca2220u)
// Base 48: the firmware's check before a user sound is added, the one its save asks: 1 when one more may be added,
// else 0. Called only once the count above was to be had (both totals not 0), and only while a pack holds it (its
// first eight bytes, at MAY_ADD_ENTRY, are not stock's): the firmware's own check is never called.
#define STOCK_MAY_ADD ((MayAddFn)0x8d4fef04u)
#define ROOM_PICK ((PickFn)(void*)op1f_engine_pick_room)
#define ENGINES_APART __attribute__((noinline))
#endif

// The firmware's words (an enum of their own: they do not fit a signed number).
enum : u32 {
    GUI_SLOT = 0x11904704u,             // the synth slot the owner sees
    TYPE_WORDS = 0x11904714u,           // a synth slot's engine type, a word a slot
    BUILT_SLOT = 0x84a01524u,           // the slot the synth's voices were built for
    SIX_WORDS = 0x84a03c4cu,            // the synth's six voice objects
    KNOB_WORDS = 0x119035e0u,           // a slot's eight knob words, 32 bytes a slot
    VELOCITY = 0x11903c00u,             // the velocity of the voice whose block it is, written before its render
    PITCH = 0x11903c04u,                // the phase step of that voice, 128 times the same word: the first is read
    PLAYING = 0x11902da4u,              // the instrument whose block runs: 0 the synth
    CURRENT_MODE = 0x8400f978u,         // the mode: 0 synth, 1 drum, 2 tape, 3 mixer
    DSYNTH_TABLE = 0x848cc9acu,         // dsynth's voice objects' table
    AMP_TABLE = 0x848cbaf8u,            // base 85: amp's voice objects' table (the input engine's); its +0x8, the render, the amp path calls
    KNOB_ROWS = 0x840afa60u,            // the engines' knob rows: 64 bytes a type, 8 a knob
    SYNTH_RECORDS = 0x080235dcu,        // a synth slot's record, 52 bytes a slot
    PERIOD = 0x84d20e80u,               // samples a 96th of a beat at 44,100 a second, times 2^18
    TRANSPORT = 0x11905a04u,            // not 0 while the tape plays
    DISK_OPEN = 0x84d25bccu,            // not 0 while the disk mode is open
    SYNTH_TOTAL = 0x08023a84u,          // R6d: the synth's presets counted, factory and user; 0 before the first count
    DRUM_TOTAL = 0x08023a88u,           // the drum's
    SYNTH_COUNTING = 0x08023aacu,       // a byte, not 0 while the firmware counts the synth's presets (its counter's +0x14)
    DRUM_COUNTING = 0x08023ac4u,        // the drum's
    MAY_ADD_ENTRY = 0x8d4fef04u         // base 48: the check before a user sound is added (STOCK_MAY_ADD): its first eight bytes are read
};

// Base 48: the CRC-32 (op1f_sample_crc8) of the first eight bytes of the check before a user sound is added as the
// firmware holds them (OS 1.7.3). The base holds the checksum, not the bytes, which are the firmware's own; any other
// checksum there is a pack's change of the check.
static const u32 MAY_ADD_STOCK_CRC = 0x71785ad2u;

enum {
    ENGINES = OP1F_ENGINES_MOST, VALUES = OP1F_ENGINE_VALUES_MOST, SLOTS = 8, VOICES = 6, TABLE_WORDS = 11, ID_FIRST = 32,
    DSYNTH = 12, AMP = 14, NAME = OP1F_KIND_NAME, SOUND_NAME = 24, TABLE_BYTES = 284, BLOCK_BYTES = 52, FRAMES = 128, RATE = 88200,
    CARDS = OP1F_SLOTS_MOST, CARD_4_BYTES = OP1F_CARD_LEVEL_4_BYTES, ROW_BYTES = 64, KNOB_BYTES = 8, RECORD_BYTES = 52,
    KIND_INT = 1, KIND_UINT = 2, KIND_STRING = 4, KIND_ARRAY = 6, KIND_OBJECT = 7, KIND_AT = 4, MEMBER_ROOM = 64,
    ASIDES_KEPT = 16, SAID_ONE_BY_ONE = 16, RIDE_LINES = 32, PERIOD_FRAMES = 256, ALIGN_LEAST = 4, CALL_SHOWN = OP1F_CALL_SHOWN,
    RIDE_AWAY = 0x10000, SOUND_ROOM = OP1F_ENGINE_SOUND_MOST + 64, PATH = 96, SOUNDS = OP1F_ENGINE_SOUNDS_MOST,
    DEPTH_MOST = 4, WRITTEN_SAID = 32,
    USER_MOST = 500, USER_CLASSIC = 100, USER_FREE = 20,  // R6d: the firmware's limits of user sounds; what stays free for the owner's saves
    ROOM_GIVEN = 1, ROOM_REFUSED = 2, HEARD_TRIES = 4,
    // Base 46: the store keeps two lines an engine (the registered ones and those of packs that are away), 16 at 8
    // engines as before; a line is at most 8 digits, " 1 ", a name and its end, and the store at least base 45's 2,048 bytes.
    STORE_LINES = 2 * ENGINES, LINE_MOST = 8 + 3 + (NAME - 1) + 1,
    STORE_MOST = STORE_LINES * LINE_MOST > 2048 ? STORE_LINES * LINE_MOST : 2048,
    TEXT_ROOM = SOUND_ROOM > STORE_MOST + 1 ? SOUND_ROOM : STORE_MOST + 1
};
// Base 46: up to 255 engines (128 from base 46, 8 before). A ride is an engine's number + 1, below RIDE_AWAY; a catalog id
// is ID_FIRST + the number, a word in the catalog's rows.
static_assert((u32)ENGINES >= 1u && (u32)ENGINES <= 255u && (u32)RIDE_AWAY > (u32)ENGINES, "a ride of every engine below RIDE_AWAY");
static const u32 CYCLES_MOST = (u32)OP1F_ENGINE_CYCLES_MOST, CYCLES_OFF = (u32)OP1F_ENGINE_OFF,
                 VOICE_MOST = (u32)OP1F_ENGINE_VOICE_MOST, ALIGN_MOST = (u32)OP1F_MEMORY_ALIGN_MOST,
                 MEMORY_MOST = (u32)OP1F_MEMORY_MOST, BYTES_MOST = (u32)OP1F_ASK_BYTES_MOST, SOUND_MOST = (u32)OP1F_ENGINE_SOUND_MOST;
static const u32 HEARD_CYCLES = 4643991u;             // R6d: eight blocks of 128 frames at 88,200 a second, in the processor's cycles
static_assert(sizeof(Op1fEngine) == TABLE_BYTES && sizeof(Op1fVoiceBlock) == BLOCK_BYTES, "level 9's tables as the header has them");

static const char LOG_FILE[] = "../src/main/op1f_engines.cpp";
static const char KEY_LIST[] = "synth_types";
static const char KEY_TYPE[] = "type";
static const char KEY_ID[] = "id";
static const char KEY_NAME[] = "name";
static const char KEY_DEFAULTS[] = "default_params";
static const char DSYNTH_NAME[] = "dsynth";
static const char AMP_NAME[] = "amp";                  // base 85: the host of an input engine
static const char SOUNDS_ROOT[] = "user/synth_presets/";
static const char STORE_PATH[] = "user/pf/.engines";
static const char TEMPORARY_FOLDER[] = "tmp/";
static const char TEMPORARY[] = "tmp/op1f_engine.part";
static const char READ_MODE[] = "rb";
static const char WRITE_MODE[] = "w+b";                // texts the open compares with its own table: a new file, written

// Names no pack's engine may take: the unit's own engines (as the catalog names them, and the list's spelling of one),
// the sampler, and fazer, which the engine list hides while it is locked. Fixed fields of 16 bytes; the empty name ends
// the list. An engine's name is also held against every row of the catalog's `synth_types` at the registration.
static const char REFUSED_NAMES[][16] = {"cluster", "digital", "drwave", "dr.wave", "fm", "phase", "pulse", "dna", "string", "dsynth",
                                         "voltage", "dimension", "amp", "vocoder", "sampler", "fazer", ""};

// The members an engine's sound may hold: those the unit's own synth sounds hold, and the base's own; and the effects
// and LFOs the unit's sounds name.
static const char SOUND_MEMBERS[][16] = {"adsr", "fx_active", "fx_params", "fx_type", "knobs", "lfo_active", "lfo_params", "lfo_type",
                                         "mtime", "name", "octave", "original_folder", "synth_version", "type", "op1f_engine",
                                         "op1f_effect", "op1f_lfo", "op1f_more", ""};
// Each member by its place in the table above: the check tells them by their place, never by a name written again (a
// row of literals the compiler lays out one after the other is a row of the firmware's own bytes).
enum { M_ADSR, M_FX_ACTIVE, M_FX_PARAMS, M_FX_TYPE, M_KNOBS, M_LFO_ACTIVE, M_LFO_PARAMS, M_LFO_TYPE, M_MTIME, M_NAME, M_OCTAVE, M_ORIGINAL_FOLDER,
       M_SYNTH_VERSION, M_TYPE, M_ENGINE, M_EFFECT, M_LFO, M_MORE, M_COUNT };
static_assert(sizeof SOUND_MEMBERS / sizeof SOUND_MEMBERS[0] == (unsigned)M_COUNT + 1u, "a place in the table for each member, and the end");
static const char SOUND_EFFECTS[][16] = {"delay", "grid", "punch", "phone", "spring", "mother", "nitro", "cwo", "terminal", ""};
static const char SOUND_LFOS[][16] = {"tremolo", "value", "random", "element", "midi", "velocity", "crank", ""};

// The mark of a base of level 9.
const unsigned op1f_level_9 = 9;

// R6d, level 10: a synth slot's values as its voices last rendered them, the LFOs applied. The audio thread writes
// them at each render between two steps of `seq` (odd while it writes); the display thread reads them between two
// reads of it (op1f_engines_param_heard). `ride` is the ride they are of, `stamp` the cycle counter at the render;
// `live` is set by each render and cleared by the frame once the stamp is older than HEARD_CYCLES, so that a count
// of cycles that came round (every ten seconds) never passes for a fresh one.
struct Heard {
    volatile u32 seq, ride, stamp, live;
    volatile int values[VALUES];
};
static Heard heard[SLOTS];

// Base 47: a wave's move of a synth slot's values (an LFO layer's wave, module/build_r11_lfos.cpp). The audio
// thread's alone. `wave_in` holds the values the slot's last render worked out before any move, `wave_in_tick` the
// synth's block it was in + 1 (0: none yet). `wave_handed` is what op1f_engines_wave_in handed the wave, `wave_count`
// how many, `wave_handed_ride` the ride they are of. op1f_engines_wave_out keeps what the wave added to each value as
// `wave_offset` (the difference as an unsigned word, 0 for a value left as handed; bit i of `wave_down` set when it
// takes away), `wave_ride` the ride it moved, `wave_moved` the tick + 1 of the render the wave followed. The next
// render adds the offsets when its tick is that one, while the slot rides that ride: a wave not called is dropped at
// once. Keyed on renders, not on the call's tick, so the move holds whether the wave is called before or after the
// block is counted (with fx train its wagon may run after the stage stub).
static int wave_in[SLOTS][VALUES];
static u32 wave_in_tick[SLOTS];
static int wave_handed[SLOTS][VALUES];
static u32 wave_count[SLOTS], wave_handed_ride[SLOTS];
static u32 wave_offset[SLOTS][VALUES];
static u32 wave_down[SLOTS], wave_ride[SLOTS], wave_moved[SLOTS];

// The waves registered, 0 where the LFO unit or the effects unit's block count is not linked.
static inline u32 waves() {
    return &op1f_lfos_waves != 0 && &op1f_effects_wave_ticks != 0 ? op1f_lfos_waves : 0;
}

// ---- from the cards unit ----

// R20 (base 42): the cards unit's list is op1f_cards_2 (module/build_r3_base.h), up to OP1F_SLOTS_MOST slots,
// read past op1f_cards_lists (or a name of the cards unit's that calls it).
// The card's slot + 1 while the base calls that card's frame function on the caller's stack, else 0.
extern "C" u32 op1f_cards_calling() OP1F_NAMED("op1f_cards_calling");

// ---- the words other units read ----

volatile unsigned op1f_engines_awake;
volatile unsigned op1f_engines_registered;

// ---------------------------------------------------------------- the registry

struct Budget {                                        // an engine's: the audio thread writes, the display thread reads
    volatile u32 off;                                  // switched off until the next start (Base 85: or its next go)
    volatile u32 off_cycles;                           // the one render that took more than OP1F_ENGINE_OFF
    volatile u32 off_guard;                            // Base 76: 1 when the guard switched it off (its figures in `guard`)
    u32 off_said;
    u32 lost;                                          // Base 85: the red box's reason told at the off line (0 none): the display thread's
    Op1fGuardPart guard;                               // Base 76: the engine's part of the guard, its extras' renders in it too
};

enum { NONE = 0, CLEARING = 1, READY = 2, REFUSED = 3 };

struct Engine {
    const Op1fEngine* table;
    u32 number;                                        // its place in the registry: its id less 32
    u32 slot, ask, version;                            // the card's slot in op1f_cards_2, the ask's number in its list, the pack's version
    u32 flags, cycles, count, voice_bytes, voice_align, stride;
    char name[NAME];
    char value_names[VALUES][NAME];
    int low[VALUES], high[VALUES], start[VALUES];      // the pack's ranges
    int row_low[VALUES], row_high[VALUES];             // dsynth's knob rows, read at the first frame
    u32 q_in[VALUES], f_in[VALUES];                    // word to value: the whole part and the fraction (16 bits, rounded up) of the ratio
    u32 q_out[VALUES], f_out[VALUES];                  // value to word, the same
    u32 fixed[VALUES];                                 // a row with no span: the value stands at its start
    int handle;                                        // its six voices' memory
    volatile u32 memory;                               // NONE, CLEARING, READY, REFUSED
    u8* volatile state;                                // voice 0's memory; voice v's is `stride` x v further
    volatile u32 renders, sum, most, over;             // this period's: the audio thread writes, the display thread reads and clears masked
    u32 period_renders, period_sum, period_most, period_over;   // base 46: the period's figures as the frame took them, the display thread's alone
    Budget budget;
    u32 sounds_checked;                                // 1 its sounds may be written, 2 one of them is not one the base can write
    volatile u32 twice;                                // base 59: its pack said it may sound on several sounds at once (op1f_extra_engine_twice)
    // Base 59: extra sounds: a block of six voices for each extra's set (voices_x[which]), asked only when that
    // extra first wants this engine (`want_x[which]`, set by op1f_engines_extra_may on the audio thread), given and
    // polled on the display thread as the first block is. One block an extra, OP1F_EXTRAS of them.
    int handle_x[OP1F_EXTRAS];
    volatile u32 memory_x[OP1F_EXTRAS];                // NONE, CLEARING, READY, REFUSED
    u8* volatile state_x[OP1F_EXTRAS];
    volatile u32 want_x[OP1F_EXTRAS];
};
static Engine engines[ENGINES];
// Base 82: an engine's label, by its number: the text its row shows (in its pack's table), 0 for its name; and why one it
// carries does not show (OP1F_B82_...). Beside the records.
static const char* labels[ENGINES];
static u8 label_why[ENGINES];

// What the check found, said at the first frame.
enum { WHY_ORDER = 1, WHY_NAME = 2, WHY_TAKEN = 3, WHY_COST = 4, WHY_FULL = 5, WHY_NO_DSYNTH = 6, WHY_NO_AMP = 7 };
struct Aside { u32 slot, why, a, b; char name[NAME]; };
static Aside asides[ASIDES_KEPT];
static u32 aside_count, aside_more;

struct Candidate { const Op1fEngine* table; u32 slot, ask; };
static Candidate candidates[ENGINES];
static u32 candidate_count;
static u32 checked;                                    // the asks were looked through (once a start)
static volatile u32 known;                             // R36: 1 once that first look ended, the engines registered or none
enum { LIST_UNREAD = 1, LIST_NOT_OBJECT = 2, LIST_NOT_ARRAY = 3 };
static u32 list_state;                                 // 0 when the engines were registered, else why not
static u32 dsynth_id;                                  // dsynth's catalog id, as the catalog holds it
static u32 amp_id;                                     // base 85: amp's, for the input engines
static volatile u32 rows_added;                        // the rows added at the catalog's reads

// ---------------------------------------------------------------- the rides and the voice objects

// Which engine a synth slot rides: 0 none, an engine's number + 1, or RIDE_AWAY (the slot names an engine whose pack is
// not here, `away_name[slot]`). Written by the pick, the assign and the frame, inside a mask; read by every thread.
static volatile u32 rides[SLOTS];
static char away_name[SLOTS][NAME];
// Base 59: for the extra sounds' unit (module/build_b59_extra.cpp): what `rides` says of a synth slot; any thread, one
// word read. Two slots with the same ride that is not 0 play the same engine.
extern "C" unsigned op1f_engines_rides(unsigned slot) OP1F_NAMED("op1f_engines_rides");
extern "C" unsigned op1f_engines_rides(unsigned slot) { return slot < (u32)SLOTS ? rides[slot] : 0u; }
// R17 (base 39): the sounds loaded onto each synth slot since the start (the assign's OP1F_KEPT_LOADED, whatever the
// sound names), for the sample unit's `dropped` (op1f_engines_ride), which asks only whether the count moved: a plain
// increment, no mask (two assigns at once still move it), so a load at rest takes no mask, as before base 39.
static volatile u32 loads_counted[SLOTS];

struct Voice;
static u32 voice_destroy(Voice* self, u32 a, u32 b);
static u32 voice_render(Voice* self, int* out, const u32* words);
static u32 voice_start(Voice* self, const u32* words);
static u32 voice_release(Voice* self, const u32* words);
static u32 voice_stereo(Voice* self);

// One of the base's six voice objects. The firmware reads its first word only, as the table it calls through.
struct Voice {
    const void* const* table;
    u32 stock;                                         // dsynth's object it stands in for: kept for the record, never called
    u32 voice;                                         // 0 to 5
    volatile u32 slot;                                 // the slot it was swapped in for
    volatile u32 begins, ends;                         // counted by start and release, inside a mask
    u32 seen_begins, seen_ends;                        // what its last render saw
    volatile u32 fresh;                                // set by a swap, taken by the next render
    volatile u32 due;                                  // a `reset` is owed before the next render
    volatile u32 swap;                                 // the swap that put it there, counted
    volatile u32 stereo;                               // the answer of +0x1c: how its last render filled `out`
    u32 set;                                           // Base 59: 0 the live set (voices), 1 + which for extra `which` (voices_x[which])
};
static const void* voice_table[TABLE_WORDS];          // made at the first frame: the base's five, dsynth's other six
static volatile u32 table_ready;
static Voice voices[VOICES];
// Base 59: extra sounds (module/build_b59_extra.cpp): each extra's own six objects. They stand in the six words only
// while that extra's state is in, inside the audio block, so only the audio thread starts, releases and renders them
// (no mask); the display thread reads them for their resets alone. Their memory is the engine's block for that extra.
static Voice voices_x[OP1F_EXTRAS][VOICES];
static volatile u32 extra_building;                    // which + 1 while the extra sounds' unit calls the factory for extra `which`, 0 else

// What other threads tell the display thread: a bit a slot, set and taken under a mask.
static volatile u32 picked;                            // a ride begun by a pick, its start values still to be written
static volatile u32 ended;                             // a ride ended by a pick
static volatile u32 loaded;                            // a ride set or ended by a sound loaded (its F4)
static volatile u32 job_seen;                          // the engine job's F4 came for the slot since its pick
static volatile u32 told;                              // the values unit told a load, a start, a drop
static volatile u32 settling;                          // a pick or a load whose build has not come yet: no type check
static volatile u32 settle_build[SLOTS];               // the build count at the slot's last F4
static volatile u32 builds;                            // E1's returns counted while level 9 is awake
static volatile u32 swaps;                             // the swaps made
static volatile u32 unknown_builds;                    // builds into another place than the six words: no swap

static u32 engine_screen;                              // the screen T1 asks for dsynth, read at the first frame
static u32 amp_screen;                                 // base 85: the screen T1 asks for amp, the input engines' page's
static int dsynth_low[VALUES], dsynth_high[VALUES];   // dsynth's eight knob rows, read at the first frame an engine is registered
static int amp_low[VALUES], amp_high[VALUES];         // base 85: amp's, for the input engines
static u32 resting;                                    // 1: level 9 at rest, the frame returns at once

static struct {
    u32 first_done;
    u32 frames;
    int countdown;
    u32 ride_lines;
    u32 unknown_said;
    u32 away_said;                                     // a bit a slot: its "not on this unit" line was said
    u32 count_said;                                    // R6d: the unit's count of user sounds was said this start
    QuietGate gate;
} unit;

// ---------------------------------------------------------------- small helpers

static int same_text(const char* a, const char* b, u32 most) {
    for (u32 i = 0; i < most; ++i) {
        if (a[i] != b[i]) return 0;
        if (a[i] == 0) return 1;
    }
    return 1;
}

static void copy_name(char* to, const char* from) {
    u32 i = 0;
    for (; i + 1 < (u32)NAME && from[i]; ++i) to[i] = from[i];
    for (; i < (u32)NAME; ++i) to[i] = 0;
}

static u32 put(char* out, u32 at, u32 room, const char* text) {
    while (*text && at + 1u < room) out[at++] = *text++;
    out[at] = 0;
    return at;
}

// n / d by shifts and subtractions, d not 0 (the module links no runtime).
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

static int plain_name(const char* name, u32 field) {
    u32 n = 0;
    for (; n < field && name[n]; ++n) {
        char c = name[n];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_')) return 0;
    }
    return n != 0 && n < field;
}

static int in_list(const char* name, const char (*list)[16]) {
    for (u32 i = 0; list[i][0]; ++i)
        if (same_text(name, list[i], 16)) return 1;
    return 0;
}

static const Engine* engine_of_ride(u32 r) {
    u32 n = op1f_engines_registered;
    if (r == 0 || r > n) return 0;
    return &engines[r - 1u];
}

// Base 85: input engines. The mark a card with one names (its address is not 0 on a base that has them), an engine's
// host (the unit's engine it rides: amp for an input engine, else dsynth), and whether a slot's type word holds ride
// `r`'s host. A ride of an engine whose pack is away holds on either host: its sound keeps its member.
extern "C" const unsigned op1f_input_engines_1 OP1F_NAMED("op1f_input_engines_1");
const unsigned op1f_input_engines_1 = 1;
static int is_input(const Engine* e) { return e != 0 && (e->flags & (u32)OP1F_ENGINE_INPUT) != 0; }
static u32 host_of(const Engine* e) { return is_input(e) ? (u32)AMP : (u32)DSYNTH; }
static int host_holds(u32 r, u32 type) {
    if (r == (u32)RIDE_AWAY) return type == (u32)DSYNTH || type == (u32)AMP;
    const Engine* e = engine_of_ride(r);
    return e != 0 && type == host_of(e);
}
static u32 voices_of(const Engine* e) { return is_input(e) ? 1u : (u32)VOICES; }

// Base 59: for the extra sounds' unit: 1 when the pack of the engine of ride `r` has said that it may sound on several
// sounds at once (a note's whole state in its voice memory), else 0. Any thread: one word read.
extern "C" unsigned op1f_engines_twice(unsigned r) OP1F_NAMED("op1f_engines_twice");
extern "C" unsigned op1f_engines_twice(unsigned r) {
    const Engine* e = engine_of_ride(r);
    return e != 0 && e->twice != 0 ? 1u : 0u;
}

// Base 59: for op1f_extra_engine_twice (module/build_b59_extra.cpp), the display thread: the registered engine `name` of
// `card` marked as one that may sound on several sounds at once. 0: no such engine; 1: marked now; 2: marked already.
extern "C" unsigned op1f_engines_twice_set(const Op1fCard* card, const char* name) OP1F_NAMED("op1f_engines_twice_set");
extern "C" unsigned op1f_engines_twice_set(const Op1fCard* card, const char* name) {
    if (card == 0 || name == 0) return 0;
    u32 n = op1f_engines_registered, seen = op1f_cards_2.count > (u32)CARDS ? (u32)CARDS : op1f_cards_2.count;
    for (u32 i = 0; i < n; ++i) {
        Engine* e = &engines[i];
        if (e->slot >= seen || op1f_cards_2.slots[e->slot].card != card || !same_text(name, e->name, NAME)) continue;
        if (e->twice) return 2u;
        e->twice = 1;
        return 1u;
    }
    return 0;
}

static u32 slot_words(u32 slot) { return KNOB_WORDS + 32u * slot; }
static u32 slot_record(u32 slot) { return SYNTH_RECORDS + (u32)RECORD_BYTES * slot; }
static u32 slot_type(u32 slot) { return RD32(TYPE_WORDS + 4u * slot); }

// ---------------------------------------------------------------- the mapping of knob words and values

// A knob word as the pack's value: the word's upper half, held to dsynth's row, carried onto the value's range by a
// subtraction, a multiply and a shift.
static int value_of(const Engine* e, u32 i, u32 word) {
    if (e->fixed[i]) return e->start[i];
    int v = e->row_low[i] < 0 ? ((int)word >> 16) : (int)(word >> 16);
    if (v < e->row_low[i]) v = e->row_low[i];
    if (v > e->row_high[i]) v = e->row_high[i];
    u32 d = (u32)(v - e->row_low[i]);
    u32 p = d * e->q_in[i] + ((d * e->f_in[i]) >> 16);
    int out = e->low[i] + (int)p;
    return out > e->high[i] ? e->high[i] : out;
}

// A value as the knob's word, the other way: held to the value's range first.
static u32 word_of(const Engine* e, u32 i, int value) {
    if (value < e->low[i]) value = e->low[i];
    if (value > e->high[i]) value = e->high[i];
    if (e->fixed[i]) return (u32)e->row_low[i] << 16;
    u32 d = (u32)(value - e->low[i]);
    u32 s = d * e->q_out[i] + ((d * e->f_out[i]) >> 16);
    int v = e->row_low[i] + (int)s;
    if (v > e->row_high[i]) v = e->row_high[i];
    return (u32)v << 16;
}

// The ratio `to` / `from` as a whole part and a fraction of sixteen bits rounded up, so that the far end of one range
// lands on the far end of the other; worked out on the display thread.
static void ratio(u32 to, u32 from, u32* q, u32* f) {
    *q = divided(to, from);
    u32 rest = to - *q * from;
    *f = divided((rest << 16) + from - 1u, from);
}

// ---------------------------------------------------------------- the voice objects, on the firmware's threads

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

// Base 75: how many of a slot's engines are registered, and the bytes of their voices' memory held now (the extras'
// too), for the measuring unit (module/build_b75_usage.cpp). The display thread.
extern "C" u32 op1f_engines_usage(u32 slot, u32* bytes) OP1F_NAMED("op1f_engines_usage");
extern "C" u32 op1f_engines_usage(u32 slot, u32* bytes) {
    u32 parts = 0, n = op1f_engines_registered;
    for (u32 k = 0; k < n && k < (u32)ENGINES; ++k) {
        const Engine* e = &engines[k];
        if (e->slot != slot) continue;
        ++parts;
        if (e->memory == (u32)READY) *bytes += voices_of(e) * e->stride;          // base 85: an input engine's one voice
        for (u32 w = 0; w < (u32)OP1F_EXTRAS; ++w)
            if (e->memory_x[w] == (u32)READY) *bytes += (u32)VOICES * e->stride;
    }
    return parts;
}

static void silence(int* out, u32 words) {
    for (u32 k = 0; k < words; ++k) out[k] = 0;
}

// Base 47, the audio thread, while waves are registered: the render's values as base 46 works them out, kept
// unmoved for op1f_engines_wave_in, then the last block's move added, held to the engine's range.
static void wave_render(const Engine* e, u32 slot, u32 ride, const u32* words, int* values) {
    u32 tick = op1f_effects_wave_ticks[0];
    u32 moved = wave_moved[slot] != 0 && wave_moved[slot] == tick && wave_ride[slot] == ride;
    u32 down = wave_down[slot];
    for (u32 i = 0; i < e->count; ++i) {
        int v = value_of(e, i, words[i]);
        wave_in[slot][i] = v;
        u32 o = wave_offset[slot][i];
        if (moved && o != 0 && v >= e->low[i] && v <= e->high[i]) {
            if (down & (1u << i)) v = (u32)v - (u32)e->low[i] < 0u - o ? e->low[i] : (int)((u32)v + o);
            else v = (u32)e->high[i] - (u32)v < o ? e->high[i] : (int)((u32)v + o);
        }
        values[i] = v;
    }
    wave_in_tick[slot] = tick + 1u;
}

// Base 65: a render's more values and its block (the audio thread's alone): one room for the unit, since renders never
// nest, so that the 316 bytes are not on the audio thread's stack beside the pack's render.
static int render_more[OP1F_MORE_MOST];
static Op1fVoiceBlockMore render_block;

// A render's values from the block's knob words, and the values as heard (R6d, level 10's) written beside them; with
// waves registered, the last block's move added (base 47; base 59: never for an extra, whose LFO is off). The audio
// thread. Base 85: the voices' render and the input engines' share it.
static void render_values(const Engine* e, u32 slot, u32 ride, const u32* words, int* values, int moved) {
    Heard* h = &heard[slot];
    u32 seq = h->seq + 1u;
    h->seq = seq;                                                                   // odd: being written
    h->ride = ride;
    if (moved && waves() != 0) {
        wave_render(e, slot, ride, words, values);
        for (u32 i = 0; i < e->count; ++i) h->values[i] = values[i];
    } else {
        for (u32 i = 0; i < e->count; ++i) {
            int v = value_of(e, i, words[i]);
            values[i] = v;
            h->values[i] = v;
        }
    }
    h->stamp = cycles_now();
    h->live = 1;
    h->seq = seq + 1u;                                                              // even: whole
}

// The pack's render called and timed: its cycles to its pack's usage (base 75; an extra's render too) and to the
// engine's part of the guard (base 76). Base 85: the voices' render and the input engines' share it.
static u32 timed_render(Engine* e, const Op1fVoiceBlock* block) {
    u32 began = cycles_now();
    e->table->render(block);
    u32 took = cycles_now() - began;
    USAGE_ADD(e->slot, took);
    op1f_guard_add(&e->budget.guard, took);
    return took;
}

// +0x8, the audio thread: (the object, the voice's out, the eight knob words of the block, the LFOs applied).
static u32 voice_render(Voice* self, int* out, const u32* words) {
    u32 slot = self->slot & 7u;
    u32 ride = rides[slot];
    Engine* e = (Engine*)engine_of_ride(ride);
    u32 x = self->set;                                                              // Base 59: an extra's set uses that extra's block
    u32 w = x ? x - 1u : 0u;                                                        // which extra
    if (e != 0 && e->budget.guard.tripped != 0 && !e->budget.off) {                 // Base 76: the guard chose it: switched off
        e->budget.off_guard = 1;                                                    // until the next start (Base 85: or its next go), the mark first
        e->budget.off = 1;
    }
    if (e == 0 || e->budget.off || is_input(e) || w >= (u32)OP1F_EXTRAS
        || (x ? e->memory_x[w] : e->memory) != (u32)READY || self->due) {           // away, switched off, its memory not here, or a reset owed
        self->stereo = 0;
        silence(out, FRAMES);
        return 0;
    }
    u32 stereo = (e->flags & (u32)OP1F_ENGINE_STEREO) ? 1u : 0u;
    int values[VALUES];
    render_values(e, slot, ride, words, values, x == 0);
    u32 b = self->begins, n = self->ends, events = 0;
    if (b != self->seen_begins) events |= (u32)OP1F_VOICE_BEGINS;
    if (n != self->seen_ends) events |= (u32)OP1F_VOICE_ENDS;
    self->seen_begins = b;
    self->seen_ends = n;
    if (self->fresh) {
        events |= (u32)OP1F_VOICE_FRESH;
        self->fresh = 0;
    }
    // Base 65: the slot's more values, asked only of a table long enough to have them (an extra's with its own slot),
    // into the unit's room, and the block there too.
    int* more = render_more;
    u32 more_count = 0;
    if (e->table->head.bytes >= (u32)OP1F_ENGINE_MORE_BYTES)
        more_count = MORE_HAND(slot, (const void*)e->table, &op1f_effects_wave_ticks != 0 ? op1f_effects_wave_ticks[0] : 0u, more);
    Op1fVoiceBlockMore& whole = render_block;
    Op1fVoiceBlock& block = whole.block;
    block.bytes = more_count ? (u32)OP1F_VOICE_MORE_BYTES : (u32)BLOCK_BYTES;
    whole.more = more_count ? more : 0;
    whole.more_count = more_count;
    block.slot = slot;
    block.voice = self->voice;
    block.frames = FRAMES;
    block.rate = RATE;
    block.out = out;
    block.values = values;
    block.step = RD32(PITCH);
    block.velocity = (int)RD32(VELOCITY);
    block.events = events;
    block.period = RD32(PERIOD);
    block.playing = RD32(TRANSPORT) != 0 ? 1u : 0u;
    block.state = e->voice_bytes ? (void*)((x ? e->state_x[w] : e->state) + e->stride * self->voice) : 0;
    self->stereo = stereo;
    u32 took = timed_render(e, &block);
    if (x == 0) account(e, took);
    else if (took > CYCLES_OFF) {                                                   // Base 59: the extra's renders are not in the period's
        e->budget.off_cycles = took;                                                // figures; one render past the one-call limit still
        e->budget.off = 1;                                                          // switches off
    }
    return 0;
}

// base 47, the audio thread, from the LFO unit's op1f_lfos_wave_run: a synth slot's engine part of a wave's
// block. Handed only when the slot rides a registered engine that is not switched off and has its memory: its count,
// its ranges, and its values as this block's render worked them out, or, with no render yet this block, as the slot's
// knob words give them. Else the count is 0. The unit's own engines and the envelope are never handed.
extern "C" void op1f_engines_wave_in(unsigned slot, Op1fWaveBlock* b) {
    if (slot >= (u32)SLOTS) {
        b->engine_count = 0;
        return;
    }
    u32 ride = rides[slot];
    const Engine* e = engine_of_ride(ride);
    if (e == 0 || e->budget.off || e->memory != (u32)READY) {
        wave_count[slot] = 0;
        b->engine_count = 0;
        return;
    }
    u32 n = e->count > (u32)VALUES ? (u32)VALUES : e->count;
    u32 rendered = wave_in_tick[slot] == b->blocks + 1u && heard[slot].ride == ride;
    for (u32 i = 0; i < n; ++i) {
        int v = rendered ? wave_in[slot][i] : value_of(e, i, RD32(slot_words(slot) + 4u * i));
        wave_handed[slot][i] = v;
        b->engine_values[i] = v;
        b->engine_low[i] = e->low[i];
        b->engine_high[i] = e->high[i];
    }
    wave_count[slot] = n;
    wave_handed_ride[slot] = ride;
    b->engine_count = n;
}

// base 47, the audio thread, after the wave: what it added to each value handed, for the next block's render.
// A value left as handed adds 0.
extern "C" void op1f_engines_wave_out(unsigned slot, const Op1fWaveBlock* b) {
    if (slot >= (u32)SLOTS) return;
    u32 n = wave_count[slot], down = 0;
    for (u32 i = 0; i < (u32)VALUES; ++i) {
        u32 o = 0;
        if (i < n) {
            int was = wave_handed[slot][i], now = b->engine_values[i];
            o = (u32)now - (u32)was;
            if (now < was) down |= 1u << i;
        }
        wave_offset[slot][i] = o;
    }
    wave_down[slot] = down;
    wave_ride[slot] = n != 0 ? wave_handed_ride[slot] : 0u;
    wave_moved[slot] = wave_in_tick[slot];                                          // the render this call followed
}

// +0xc and +0x14: a note begins or is let go on the voice (the note's thread, or the audio thread inside its block).
static u32 voice_start(Voice* self, const u32* words) {
    (void)words;
    if (self->set) {                                                                // Base 59: the extra's, the audio thread's alone
        self->begins = self->begins + 1u;
        return 0;
    }
    u32 mask;
    MASK_OFF(mask);
    self->begins = self->begins + 1u;
    MASK_ON(mask);
    return 0;
}

static u32 voice_release(Voice* self, const u32* words) {
    (void)words;
    if (self->set) {
        self->ends = self->ends + 1u;
        return 0;
    }
    u32 mask;
    MASK_OFF(mask);
    self->ends = self->ends + 1u;
    MASK_ON(mask);
    return 0;
}

// +0x1c, asked after each render: 1 when the render filled `out` with two channels.
static u32 voice_stereo(Voice* self) {
    return self->stereo;
}

// +0x0 and +0x4: no code of the firmware's calls them; they return.
static u32 voice_destroy(Voice* self, u32 a, u32 b) {
    (void)a;
    (void)b;
    return (u32)self;
}

// The six words hold dsynth's objects, every one: the firmware built dsynth there.
static int six_are_dsynth() {
    for (u32 v = 0; v < (u32)VOICES; ++v)
        if (RD32(RD32(SIX_WORDS + 4u * v)) != DSYNTH_TABLE) return 0;
    return 1;
}

// The base's six objects put into the six words for `slot`, each taking the dsynth object it replaces, fresh; only when
// the six hold dsynth's objects, all inside one mask. No call, no line.
static u32 swap_in(u32 slot) {
    const Engine* e = engine_of_ride(rides[slot]);
    u32 due = e != 0 && e->table->reset != 0 ? 1u : 0u;
    u32 done = 0, mask;
    MASK_OFF(mask);
    if (table_ready && six_are_dsynth()) {
        for (u32 v = 0; v < (u32)VOICES; ++v) {
            Voice* o = &voices[v];
            o->table = voice_table;
            o->stock = RD32(SIX_WORDS + 4u * v);
            o->voice = v;
            o->slot = slot;
            o->seen_begins = o->begins;
            o->seen_ends = o->ends;
            o->fresh = 1;
            o->due = due;
            o->swap = o->swap + 1u;
            o->stereo = 0;
            WR32(SIX_WORDS + 4u * v, (u32)o);
        }
        swaps = swaps + 1u;
        done = 1;
    }
    MASK_ON(mask);
    return done;
}

// The six words hold the base's objects.
static int six_are_ours() {
    for (u32 v = 0; v < (u32)VOICES; ++v)
        if (RD32(SIX_WORDS + 4u * v) != (u32)&voices[v]) return 0;
    return 1;
}

// Base 59: extra `which`'s build (the audio thread, inside the extra sounds' unit, both slot words on the extra's slot, the extra's
// state in): that extra's six objects into the six words for that slot when it rides an engine and the six hold
// dsynth's. The live set is left alone. No mask: nothing but the audio thread touches the extras' objects but their
// resets, which the display thread makes only between two blocks.
static void swap_in_x(u32 type, u32 out, u32 which) {
    if (which >= (u32)OP1F_EXTRAS || type != (u32)DSYNTH || out != SIX_WORDS) return;
    u32 g = RD32(GUI_SLOT);
    if (g >= (u32)SLOTS || rides[g] == 0 || slot_type(g) != (u32)DSYNTH || is_input(engine_of_ride(rides[g]))) return;   // base 85: never an input engine's voices
    if (!table_ready || !six_are_dsynth()) return;
    const Engine* e = engine_of_ride(rides[g]);
    u32 due = e != 0 && e->table->reset != 0 ? 1u : 0u;
    for (u32 v = 0; v < (u32)VOICES; ++v) {
        Voice* o = &voices_x[which][v];
        o->table = voice_table;
        o->stock = RD32(SIX_WORDS + 4u * v);
        o->voice = v;
        o->slot = g;
        o->set = 1u + which;
        o->seen_begins = o->begins;
        o->seen_ends = o->ends;
        o->fresh = 1;
        o->due = due;
        o->swap = o->swap + 1u;
        o->stereo = 0;
        WR32(SIX_WORDS + 4u * v, (u32)o);
    }
}

// Base 59: extra sounds, for its unit around its call of the factory for an extra (the audio thread): which + 1 before, for extra
// `which`, 0 after. While it is not 0, op1f_engine_built puts that extra's own six objects in, not the live set, and
// counts no build.
extern "C" void op1f_engines_extra_building(unsigned on) OP1F_NAMED("op1f_engines_extra_building");
extern "C" void op1f_engines_extra_building(unsigned on) {
    extra_building = on;
}

// Base 59: extra sounds, for its unit (the audio thread): whether extra `which`'s slot may ride its engine now. 0: yes (registered,
// not switched off, that extra's block ready); 1: not yet (the block asked, or on its way); 2: it cannot (away,
// switched off, no room, or no such extra). One word written, for the display thread's frame.
extern "C" unsigned op1f_engines_extra_may(unsigned slot, unsigned which) OP1F_NAMED("op1f_engines_extra_may");
extern "C" unsigned op1f_engines_extra_may(unsigned slot, unsigned which) {
    if (slot >= (u32)SLOTS || which >= (u32)OP1F_EXTRAS) return 2u;
    Engine* e = (Engine*)engine_of_ride(rides[slot]);
    if (e == 0 || e->budget.off || is_input(e)) return 2u;                          // base 85: no extra plays an input engine
    u32 m = e->memory_x[which];
    if (m == (u32)READY) return 0u;
    if (m == (u32)REFUSED) return 2u;
    if (m == (u32)NONE) e->want_x[which] = 1;
    return 1u;
}

// ---------------------------------------------------------------- Base 85: the input engines, on the amp path

typedef u32 (*AmpRenderFn)(u32 object, int* out, const u32* words);
static const void* input_table[TABLE_WORDS];           // made at the first frame: amp's eleven words, its render the base's
static struct {
    volatile u32 slot;                                 // the slot the last swap was for
    volatile u32 fresh;                                // set by a swap, taken by the next render
    volatile u32 due;                                  // a `reset` is owed before the next render
    volatile u32 swap;                                 // the swaps counted
    volatile u32 object;                               // the unit's voice object 0 whose table word the swap pointed at input_table
} in_amp = {(u32)SLOTS, 0, 0, 0, 0};

// The unit's voice object 0 calls the base's render: its table word points at input_table.
static int input_is_ours() {
    u32 o = RD32(SIX_WORDS);
    return o != 0 && RD32(o) == (u32)input_table;
}

// +0x8 of input_table, the audio thread, from the amp path once a block: (the unit's object, the input block, the eight
// knob words, the LFO applied). The block is 64 frames, left and right in turn, worked on in place. A slot that rides no
// input engine (a sound of the unit's amp, or of an engine whose pack is away) gets the unit's own render, as the object
// would have called it; an input engine switched off, without its memory, owed a reset or not swapped in for this slot
// leaves silence.
static u32 input_render(u32 object, int* out, const u32* words) {
    u32 slot = RD32(BUILT_SLOT) & 7u;
    u32 ride = rides[slot];
    Engine* e = (Engine*)engine_of_ride(ride);
    if (!is_input(e)) return ((AmpRenderFn)RD32(AMP_TABLE + 8u))(object, out, words);
    if (e->budget.guard.tripped != 0 && !e->budget.off) {                          // Base 76: the guard chose it: switched off
        e->budget.off_guard = 1;
        e->budget.off = 1;
    }
    if (slot != in_amp.slot || e->budget.off || e->memory != (u32)READY || in_amp.due) {
        silence(out, 2u * (u32)OP1F_INPUT_FRAMES);
        return 0;
    }
    int values[VALUES];
    render_values(e, slot, ride, words, values, 1);
    u32 events = 0;
    if (in_amp.fresh) {
        events = (u32)OP1F_VOICE_FRESH;
        in_amp.fresh = 0;
    }
    int* more = render_more;
    u32 more_count = 0;
    if (e->table->head.bytes >= (u32)OP1F_ENGINE_MORE_BYTES)
        more_count = MORE_HAND(slot, (const void*)e->table, &op1f_effects_wave_ticks != 0 ? op1f_effects_wave_ticks[0] : 0u, more);
    Op1fVoiceBlockMore& whole = render_block;
    Op1fVoiceBlock& block = whole.block;
    block.bytes = more_count ? (u32)OP1F_VOICE_MORE_BYTES : (u32)BLOCK_BYTES;
    whole.more = more_count ? more : 0;
    whole.more_count = more_count;
    block.slot = slot;
    block.voice = 0;
    block.frames = (u32)OP1F_INPUT_FRAMES;
    block.rate = (u32)OP1F_INPUT_RATE;
    block.out = out;
    block.values = values;
    block.step = 0;
    block.velocity = 0;
    block.events = events;
    block.period = RD32(PERIOD);
    block.playing = RD32(TRANSPORT) != 0 ? 1u : 0u;
    block.state = e->voice_bytes ? (void*)e->state : 0;
    account(e, timed_render(e, &block));
    return 0;
}

// The unit's voice object 0 pointed at input_table for `slot`, which rides an input engine: only when the object's table
// is amp's (or the base's already), inside one mask. No call, no line.
static u32 swap_in_input(u32 slot) {
    const Engine* e = engine_of_ride(rides[slot]);
    if (!table_ready || !is_input(e)) return 0;
    u32 done = 0, mask;
    MASK_OFF(mask);
    u32 o = RD32(SIX_WORDS);
    u32 t = o != 0 ? RD32(o) : 0u;
    if (t == (u32)AMP_TABLE || t == (u32)input_table) {
        in_amp.slot = slot;
        in_amp.fresh = 1;
        in_amp.due = e->table->reset != 0 ? 1u : 0u;
        in_amp.swap = in_amp.swap + 1u;
        in_amp.object = o;
        WR32(o, (u32)input_table);
        swaps = swaps + 1u;
        done = 1;
    }
    MASK_ON(mask);
    return done;
}

// ---------------------------------------------------------------- E1: a synth engine built

// From the factory's entry (module/build_r6_engines.s) after the firmware's factory has returned, while level 9 is
// awake: the type it built and where it put the six objects. The build is for the slot the owner sees (the readings'
// (a): every one of the factory's four callers builds for it); the base's objects go in when that slot rides an engine,
// its type word still reads dsynth and the six words hold dsynth's objects.
extern "C" void op1f_engine_built(unsigned type, unsigned out) OP1F_NAMED("op1f_engine_built");
extern "C" void op1f_engine_built(unsigned type, unsigned out) {
    u32 building = extra_building;
    if (building) {                                                                 // Base 59: an extra's build, not counted
        swap_in_x(type, out, building - 1u);
        return;
    }
    builds = builds + 1u;
    if (type == (u32)AMP) {                                                         // base 85: an input engine's slot
        u32 a = RD32(GUI_SLOT);
        if (a >= (u32)SLOTS || !is_input(engine_of_ride(rides[a])) || slot_type(a) != (u32)AMP) return;
        if (out != SIX_WORDS) {
            unknown_builds = unknown_builds + 1u;
            return;
        }
        swap_in_input(a);
        return;
    }
    if (type != (u32)DSYNTH) return;
    u32 g = RD32(GUI_SLOT);
    if (g >= (u32)SLOTS || rides[g] == 0 || slot_type(g) != (u32)DSYNTH || is_input(engine_of_ride(rides[g]))) return;   // base 85: never an input engine's voices
    if (out != SIX_WORDS) {
        unknown_builds = unknown_builds + 1u;
        return;
    }
    swap_in(g);
}

// ---------------------------------------------------------------- E2: a pick in the engine list, or by MIDI

static void clear_entry() {
    op1f_stand_screens[2u * (u32)OP1F_STAND_ENGINE] = 0;                            // the mode first
    op1f_stand_screens[2u * (u32)OP1F_STAND_ENGINE + 1u] = 0;
}

// The engine pick, from its entry once level 9 is awake: R0 the catalog id picked, R1 the synth slot. The key thread,
// or MIDI's.
extern "C" void op1f_engine_pick_do(unsigned id, unsigned slot) OP1F_NAMED("op1f_engine_pick_do");
extern "C" void op1f_engine_pick_do(unsigned id, unsigned slot) {
    u32 n = op1f_engines_registered, mask;
    if (slot >= (u32)SLOTS) {
        ROOM_PICK(id, slot);
        return;
    }
    u32 bit = 1u << slot;
    if (n != 0 && id >= (u32)ID_FIRST && id < (u32)ID_FIRST + n) {
        u32 on_amp = is_input(&engines[id - (u32)ID_FIRST]) ? 1u : 0u;              // base 85: an input engine rides amp
        MASK_OFF(mask);
        rides[slot] = id - (u32)ID_FIRST + 1u;                                      // the mark first: the job's build finds it
        picked |= bit;
        ended &= ~bit;
        job_seen &= ~bit;
        settling |= bit;
        op1f_stand_screens[2u * (u32)OP1F_STAND_ENGINE + 1u] = on_amp ? amp_screen : engine_screen;   // the screen before the mode
        op1f_stand_screens[2u * (u32)OP1F_STAND_ENGINE] = 0u + 1u;                  // the synth's mode + 1
        MASK_ON(mask);
        ROOM_PICK(on_amp ? amp_id : dsynth_id, slot);                               // the firmware makes the sound dsynth (amp) and applies it
        return;
    }
    if (rides[slot] != 0) {
        MASK_OFF(mask);
        rides[slot] = 0;
        ended |= bit;
        picked &= ~bit;
        settling &= ~bit;
        if (op1f_stand_screens[2u * (u32)OP1F_STAND_ENGINE] == 1u) clear_entry();
        MASK_ON(mask);
    }
    ROOM_PICK(id, slot);
}

// ---------------------------------------------------------------- the engine list's cursor

// The opening of the engine list of a synth sound (shift + T1) asks where the cursor stands: the catalog id of the
// slot's engine type, the row of the list that holds that id (an id no row holds: the first row). A sound that rides a
// pack's engine is dsynth to the firmware, so the list opened on dsynth's row. Its call (0x8c0d625e) comes here: the
// firmware's answer, then, while the slot rides a registered engine and its type word still reads dsynth, that
// engine's id, the id of its row. The key thread; `rides` is read as one word.
extern "C" u32 op1f_engine_cursor_at(u32 slot, u8* found) OP1F_NAMED("op1f_engine_cursor_at");
extern "C" u32 op1f_engine_cursor_at(u32 slot, u8* found) {
    u32 id = STOCK_ENGINE_CURSOR(slot, found);
    if (slot >= (u32)SLOTS) return id;
    u32 r = rides[slot], n = op1f_engines_registered;
    if (r == 0 || r > n || !host_holds(r, slot_type(slot))) return id;            // no ride, an engine away, or no longer its host
    return (u32)ID_FIRST + r - 1u;
}

// ---------------------------------------------------------------- a sound put on a slot (F4)

static u32 kind(const void* value) {
    return ((const volatile u8*)value)[KIND_AT];
}

static u32 registered_named(const char* name) {
    u32 n = op1f_engines_registered;
    for (u32 i = 0; i < n; ++i)
        if (same_text(name, engines[i].name, NAME)) return i + 1u;
    return 0;
}

// R36: for the hidden-folders unit (module/build_r36_hidden.h), from any thread.
extern "C" int op1f_engines_known() { return known ? 1 : 0; }

extern "C" int op1f_engines_is_registered(const char* name) { return known && registered_named(name) ? 1 : 0; }

static void wake() {
    op1f_engines_awake = 1;
    resting = 0;
}

extern "C" void op1f_engines_assign(unsigned slot, unsigned how, void* json, const char* name) {
    if (slot >= (u32)SLOTS) return;
    u32 bit = 1u << slot, mask;
    if (how == (u32)OP1F_KEPT_ENGINE) {                                            // the engine job: dsynth with its defaults is put on the slot
        if (op1f_engines_awake == 0) return;
        const Engine* e = engine_of_ride(rides[slot]);
        if (e && json && kind(json) == (u32)KIND_OBJECT) {                         // named after the engine, as the unit names a sound after any engine
            u32 value[4];
            STOCK_JSON_TEXT(value, e->name);
            STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(json, KEY_NAME), value);
            STOCK_JSON_DESTROY(value);
        }
        MASK_OFF(mask);
        job_seen |= bit;
        settle_build[slot] = builds;
        MASK_ON(mask);
        return;
    }
    if (how != (u32)OP1F_KEPT_LOADED) return;
    loads_counted[slot] = loads_counted[slot] + 1u;                                 // R17: every load counted, an engine named or not
    if (name == 0 && rides[slot] == 0) return;                                      // at rest, and the sound names no engine: nothing
    u32 r = 0;
    char held[NAME];
    if (name) {
        copy_name(held, name);
        r = registered_named(held);
        if (r == 0) r = plain_name(held, NAME) ? (u32)RIDE_AWAY : 0u;
    }
    MASK_OFF(mask);
    if (r == (u32)RIDE_AWAY)
        for (u32 c = 0; c < (u32)NAME; ++c) away_name[slot][c] = held[c];
    rides[slot] = r;
    loaded |= bit;
    picked &= ~bit;
    settling |= bit;
    settle_build[slot] = builds;
    if (r) wake();
    MASK_ON(mask);
}

// ---------------------------------------------------------------- the registration, at the catalog's read

static void set_aside(u32 slot, u32 why, u32 a, u32 b, const char* name) {
    if (aside_count >= (u32)ASIDES_KEPT) {
        ++aside_more;
        return;
    }
    Aside* s = &asides[aside_count++];
    s->slot = slot;
    s->why = why;
    s->a = a;
    s->b = b;
    copy_name(s->name, name ? name : "?");
}

static int inside(u32 at, const Op1fCardSlot* slot, u32 bytes) {
    return at >= slot->first && at < slot->end && slot->end - at >= bytes;
}

static int function_in(u32 f, const Op1fCardSlot* slot) {
    return inside(f, slot, 2u) && (f & 1u) == 0;
}

// Why an ask of this kind is left aside (WHY_), or 0. For WHY_ORDER, (a, b):
//   (the ask's bytes, 284)                 its table is too small or too large, or there is none (base 65: one of 292
//                                          has more values, its tail the more values unit's to judge)
//   (the bytes its head says, the ask's)   the two differ
//   (its place from the pack's first byte, the pack's bytes)   `what` not inside the pack on a word
//   (its flags, 1)                         a flag this base does not know
//   (`shown`'s place, the pack's bytes)    `shown` not a function of the pack
//   (`render`'s place, the pack's bytes)   `render` 0 or not a function of the pack
//   (`reset`'s place, the pack's bytes)    `reset` not a function of the pack
//   (its working memory, 1048576)          more than 1 MiB a voice
//   (its alignment, 4096)                  not a power of two from 4 to 4096
//   (six voices' memory, 16777216)         more than level 6's 16 MiB for the six
//   (its count, 8)                         not 1 to 8 values
//   (0x100 + the value's number, 0)        a value's name, or its range, or its start
//   (its sounds, 32)                       more than 32 sounds, or a list that is not inside the pack
//   (0x200 + the sound's number, 0)        a sound's name (or one an earlier sound has), or its text not inside the pack
//                                          or longer than 2048 bytes
static u32 check(const Op1fAsk* ask, const Op1fCardSlot* slot, u32* a, u32* b) {
    const Op1fEngine* t = (const Op1fEngine*)ask->what;
    u32 span = slot->end - slot->first;
    if (t == 0 || ask->bytes < (u32)TABLE_BYTES || ask->bytes > BYTES_MOST) { *a = ask->bytes; *b = TABLE_BYTES; return WHY_ORDER; }
    if (!inside((u32)t, slot, (u32)TABLE_BYTES) || ((u32)t & 3u) != 0) { *a = (u32)t - slot->first; *b = span; return WHY_ORDER; }
    if (!plain_name(t->head.name, NAME)) return WHY_NAME;
    if (t->head.bytes != ask->bytes) { *a = t->head.bytes; *b = ask->bytes; return WHY_ORDER; }
    u32 known_flags = (u32)OP1F_ENGINE_STEREO | (u32)OP1F_ENGINE_INPUT;          // base 85: an input engine's flag
    if ((t->head.flags & ~known_flags) != 0) { *a = t->head.flags; *b = known_flags; return WHY_ORDER; }
    u32 f = (u32)t->head.shown;
    if (f != 0 && !function_in(f, slot)) { *a = f - slot->first; *b = span; return WHY_ORDER; }
    f = (u32)t->render;
    if (!function_in(f, slot)) { *a = f - slot->first; *b = span; return WHY_ORDER; }
    f = (u32)t->reset;
    if (f != 0 && !function_in(f, slot)) { *a = f - slot->first; *b = span; return WHY_ORDER; }
    if (t->voice_bytes > VOICE_MOST) { *a = t->voice_bytes; *b = VOICE_MOST; return WHY_ORDER; }
    u32 align = t->voice_align;
    if (t->voice_bytes != 0 && (align < (u32)ALIGN_LEAST || align > ALIGN_MOST || (align & (align - 1u)) != 0)) { *a = align; *b = ALIGN_MOST; return WHY_ORDER; }
    if (t->count < 1u || t->count > (u32)VALUES) { *a = t->count; *b = VALUES; return WHY_ORDER; }
    for (u32 i = 0; i < t->count; ++i) {
        const Op1fParam* p = &t->params[i];
        if (!plain_name(p->name, NAME) || p->low >= p->high || (u32)(p->high - p->low) > 65535u || p->start < p->low || p->start > p->high) {
            *a = 0x100u + i;
            *b = 0;
            return WHY_ORDER;
        }
    }
    if (t->sounds > (u32)SOUNDS || (t->sounds != 0 && (t->sound == 0 || !inside((u32)t->sound, slot, 32u * t->sounds) || ((u32)t->sound & 3u) != 0))) {
        *a = t->sounds;
        *b = SOUNDS;
        return WHY_ORDER;
    }
    for (u32 i = 0; i < t->sounds; ++i) {
        const Op1fSound* s = &t->sound[i];
        int named = plain_name(s->name, SOUND_NAME);
        for (u32 k = 0; k < i && named; ++k)
            if (same_text(s->name, t->sound[k].name, SOUND_NAME)) named = 0;
        if (!named || s->bytes == 0 || s->bytes > SOUND_MOST || s->text == 0 || !inside((u32)s->text, slot, s->bytes)) {
            *a = 0x200u + i;
            *b = 0;
            return WHY_ORDER;
        }
    }
    if (t->cycles < 1u || t->cycles > CYCLES_MOST) return WHY_COST;
    return 0;
}

// The asks of kind OP1F_ASK_ENGINE of the cards the base uses, in the list's order and each card's, held to their form.
static void look_through() {
    op1f_cards_lists();                                                             // R20 (base 42)
    u32 seen = op1f_cards_2.count > (u32)CARDS ? (u32)CARDS : op1f_cards_2.count;
    for (u32 i = 0; i < seen; ++i) {
        if (op1f_cards_verdict(i) != 0) continue;                                   // a card the base does not use
        const Op1fCardSlot* slot = &op1f_cards_2.slots[i];
        const Op1fCard* card = slot->card;
        if (card->bytes < (u32)CARD_4_BYTES || card->level < 9u || card->asks == 0) continue;
        u32 asks = card->ask_count > (u32)OP1F_ASKS_MOST ? (u32)OP1F_ASKS_MOST : card->ask_count;
        for (u32 k = 0; k < asks; ++k) {
            const Op1fAsk* ask = &card->asks[k];
            if (ask->kind != (u32)OP1F_ASK_ENGINE) continue;
            u32 a = 0, b = 0;
            u32 why = check(ask, slot, &a, &b);
            const Op1fEngine* t = (const Op1fEngine*)ask->what;
            if (why == WHY_ORDER) {
                int named = t != 0 && inside((u32)t, slot, (u32)TABLE_BYTES) && plain_name(t->head.name, NAME);
                set_aside(i, why, a, b, named ? t->head.name : "?");
                continue;
            }
            if (why == WHY_NAME) {
                set_aside(i, why, 0, 0, "?");
                continue;
            }
            int taken = in_list(t->head.name, REFUSED_NAMES);
            for (u32 c = 0; c < candidate_count && !taken; ++c)
                if (same_text(candidates[c].table->head.name, t->head.name, NAME)) taken = 1;
            if (taken) {
                set_aside(i, WHY_TAKEN, 0, 0, t->head.name);
                continue;
            }
            if (why) {
                set_aside(i, why, 0, 0, t->head.name);
                continue;
            }
            if (candidate_count == (u32)ENGINES) {
                set_aside(i, WHY_FULL, 0, 0, t->head.name);
                continue;
            }
            Candidate* c = &candidates[candidate_count++];
            c->table = t;
            c->slot = i;
            c->ask = k;
        }
    }
}

static const char* text_of(const void* value) {
    if (kind(value) != (u32)KIND_STRING) return 0;
    const char* text = *(const char* const*)value;
    return text ? text : "";
}

// The row of `list` whose `type` is the text `name`, or 0.
static const void* row_named(const void* list, const char* name) {
    u32 count = STOCK_JSON_SIZE(list);
    for (u32 i = 0; i < count; ++i) {
        const void* row = STOCK_JSON_ELEMENT(list, i);
        if (kind(row) != (u32)KIND_OBJECT) continue;
        const char* text = text_of(STOCK_JSON_MEMBER(row, KEY_TYPE));
        if (text && same_text(text, name, NAME)) return row;
    }
    return 0;
}

// Base 82: whether a label is a text of the unit's own rows: a row of the list as the first read holds it (the unit's
// own, before the packs' rows), or a name the base refuses an engine.
static int label_theirs(const void* list, const char* label) {
    return row_named(list, label) != 0 || in_list(label, REFUSED_NAMES);
}

// Base 82: a row's number in the list (its `id`), or -1 for a row with none. The base knows its own rows by it: their
// text is a label where one shows.
static int row_number(const void* row) {
    if (kind(row) != (u32)KIND_OBJECT) return -1;
    const void* id = STOCK_JSON_MEMBER(row, KEY_ID);
    if (id == 0 || (kind(id) != (u32)KIND_INT && kind(id) != (u32)KIND_UINT)) return -1;
    return STOCK_JSON_INT(id);
}

// Base 82: whether `list` holds the row of number `id`.
static int row_there(const void* list, u32 id) {
    u32 count = STOCK_JSON_SIZE(list);
    for (u32 i = 0; i < count; ++i)
        if (row_number(STOCK_JSON_ELEMENT(list, i)) == (int)id) return 1;
    return 0;
}

// The candidates registered in order, each with its id; a name a row of the catalog already holds is left aside, and
// all of them when the catalog holds no row for dsynth.
static void enrol(const void* list) {
    const void* dsynth = row_named(list, DSYNTH_NAME);
    const void* id = dsynth ? STOCK_JSON_MEMBER(dsynth, KEY_ID) : 0;
    if (id == 0 || (kind(id) != (u32)KIND_INT && kind(id) != (u32)KIND_UINT)) {
        for (u32 c = 0; c < candidate_count; ++c) set_aside(candidates[c].slot, WHY_NO_DSYNTH, 0, 0, candidates[c].table->head.name);
        return;
    }
    dsynth_id = (u32)STOCK_JSON_INT(id);
    const void* amp = row_named(list, AMP_NAME);                                    // base 85: amp's id, for the input engines
    const void* amp_row_id = amp ? STOCK_JSON_MEMBER(amp, KEY_ID) : 0;
    u32 amp_known = amp_row_id != 0 && (kind(amp_row_id) == (u32)KIND_INT || kind(amp_row_id) == (u32)KIND_UINT);
    if (amp_known) amp_id = (u32)STOCK_JSON_INT(amp_row_id);
    u32 n = 0;
    for (u32 c = 0; c < candidate_count; ++c) {
        const Op1fEngine* t = candidates[c].table;
        if (row_named(list, t->head.name)) {
            set_aside(candidates[c].slot, WHY_TAKEN, 0, 0, t->head.name);
            continue;
        }
        if ((t->head.flags & (u32)OP1F_ENGINE_INPUT) && !amp_known) {
            set_aside(candidates[c].slot, WHY_NO_AMP, 0, 0, t->head.name);
            continue;
        }
        const Op1fCard* card = op1f_cards_2.slots[candidates[c].slot].card;
        Engine* e = &engines[n];
        e->table = t;
        e->number = n;
        e->slot = candidates[c].slot;
        e->budget.guard.slot = e->slot;                                             // Base 76: before the engine's first render
        e->ask = candidates[c].ask;
        e->version = card->version;
        e->flags = t->head.flags;
        e->cycles = t->cycles;
        e->count = t->count;
        e->voice_bytes = t->voice_bytes;
        e->voice_align = t->voice_align < (u32)ALIGN_LEAST ? (u32)ALIGN_LEAST : t->voice_align;
        e->stride = (t->voice_bytes + e->voice_align - 1u) & ~(e->voice_align - 1u);
        copy_name(e->name, t->head.name);
        for (u32 i = 0; i < t->count; ++i) {
            copy_name(e->value_names[i], t->params[i].name);
            e->low[i] = t->params[i].low;
            e->high[i] = t->params[i].high;
            e->start[i] = t->params[i].start;
        }
        if (voices_of(e) * e->stride > MEMORY_MOST) {
            set_aside(candidates[c].slot, WHY_ORDER, voices_of(e) * e->stride, MEMORY_MOST, t->head.name);
            continue;
        }
        u32 why = 0;                                                                // base 82: its label, behind base 65's tail
        labels[n] = op1f_b82_label_in(t, t->head.bytes, (u32)OP1F_B82_AT_ENGINE, 1, &why);
        label_why[n] = (u8)why;
        ++n;
    }
    op1f_b82_hold(labels, label_why, n, engines[0].name, (u32)sizeof(Engine), list, label_theirs);   // base 82: before any row is added
    BARRIER();                                                                      // every record whole before the word that counts them
    op1f_engines_registered = n;
    if (n) op1f_engines_awake = 1;
}

static void add_row(void* list, u32 n, const void* dsynth) {             // base 85: amp's row for an input engine
    u32 row[3], value[3];
    STOCK_JSON_MAKE(row, KIND_OBJECT);
    STOCK_JSON_TEXT(value, labels[n] ? labels[n] : engines[n].name);             // base 82: its label where one shows
    STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(row, KEY_TYPE), value);
    STOCK_JSON_DESTROY(value);
    STOCK_JSON_NUMBER(value, (int)((u32)ID_FIRST + n));
    STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(row, KEY_ID), value);
    STOCK_JSON_DESTROY(value);
    STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(row, KEY_DEFAULTS), STOCK_JSON_MEMBER(dsynth, KEY_DEFAULTS));
    STOCK_JSON_APPEND(list, row);
    STOCK_JSON_DESTROY(row);
}

// The first read of a start: the asks looked through and the engines registered, when the catalog holds a list.
static void first_read(void* document) {
    look_through();
    if (candidate_count == 0) return;
    if (kind(document) != (u32)KIND_OBJECT) list_state = LIST_NOT_OBJECT;
    else if (kind(STOCK_JSON_MEMBER(document, KEY_LIST)) != (u32)KIND_ARRAY) list_state = LIST_NOT_ARRAY;
    if (list_state) return;                                                         // no row in the list: no engine of ours either
    enrol(STOCK_JSON_MEMBER(document, KEY_LIST));
}

extern "C" void op1f_engines_catalog_read(void* document) {
    if (!checked) {
        checked = 1;
        first_read(document);
        BARRIER();                                                                  // R36: the engines registered before the word that says so
        known = 1;
    }
    u32 n = op1f_engines_registered;
    if (n == 0 || kind(document) != (u32)KIND_OBJECT) return;
    const void* list = STOCK_JSON_MEMBER(document, KEY_LIST);
    if (kind(list) != (u32)KIND_ARRAY) return;
    const void* dsynth = row_named(list, DSYNTH_NAME);
    if (dsynth == 0) return;
    const void* amp = row_named(list, AMP_NAME);                                    // base 85: the input engines' defaults
    for (u32 i = 0; i < n; ++i) {
        if (row_there(list, (u32)ID_FIRST + i)) continue;                           // base 82: by its number, not its text
        const void* host = is_input(&engines[i]) ? amp : dsynth;
        if (host == 0) continue;
        add_row(STOCK_JSON_PLACE(document, KEY_LIST), i, host);
        rows_added = rows_added + 1u;
    }
}

// Base 82: a row the base added is known by its number, ids 32 to 32 + the count - 1, whatever its text (a label).
extern "C" int op1f_engines_row_is(const void* row) {
    u32 n = op1f_engines_registered;
    if (n == 0) return 0;
    int id = row_number(row);
    return id >= (int)ID_FIRST && (u32)id - (u32)ID_FIRST < n ? 1 : 0;
}

// ---------------------------------------------------------------- the base's member, op1f_engine

// The member's text read: 1 with the name (one to fifteen characters of the allowed ones) from a JSON string, or from an
// array of the name's character codes (the form a base that reads no string back keeps); 0 otherwise.
static int member_name(const char* text, char* name) {
    u32 at = 0, len = 0;
    char got[NAME];
    while (text[at] == ' ' || text[at] == '\t' || text[at] == '\n' || text[at] == '\r') ++at;
    if (text[at] == '"') {
        ++at;
        while (text[at + len] && text[at + len] != '"' && len < (u32)NAME) ++len;
        if (len == 0 || len >= (u32)NAME || text[at + len] != '"') return 0;
        for (u32 c = 0; c < len; ++c) got[c] = text[at + c];
    } else if (text[at] == '[') {
        ++at;
        for (;;) {
            while (text[at] == ' ' || text[at] == ',') ++at;
            if (text[at] == ']') break;
            u32 code = 0, digits = 0;
            while (text[at] >= '0' && text[at] <= '9' && digits < 4u) code = code * 10u + (u32)(text[at++] - '0'), ++digits;
            if (digits == 0 || code > 127u || len + 1u >= (u32)NAME) return 0;
            got[len++] = (char)code;
        }
        if (len == 0) return 0;
    } else {
        return 0;
    }
    for (u32 c = len; c < (u32)NAME; ++c) got[c] = 0;
    if (!plain_name(got, NAME)) return 0;
    copy_name(name, got);
    return 1;
}

// The member written for a slot that rides, or taken away for one that rides nothing; again at the next frame when the
// values unit cannot take it now. A slot that names an engine that is away keeps its member as it is.
static u32 member_due;                                 // a bit a slot: to be written at a frame

// Base 65: a slot's ride told to the more values unit (module/build_b64_more.h), on the display thread: `how`
// OP1F_MORE_PICKED or OP1F_MORE_LOADED, with the table of ride `r` (0 for none, or an engine whose pack is away). A
// load may be told twice (at its assign and at its member's read): the more unit takes a loaded member's values once.
static void tell_more(u32 slot, u32 r, u32 how) {
    const Engine* e = engine_of_ride(r);
    MORE_RIDE(slot, e ? (const void*)e->table : (const void*)0, how);
}

static void write_member(u32 slot) {
    u32 r = rides[slot];
    if (r == (u32)RIDE_AWAY) {
        member_due &= ~(1u << slot);
        return;
    }
    const Engine* e = engine_of_ride(r);
    int answer;
    if (e) {
        char text[MEMBER_ROOM];
        u32 at = put(text, 0, MEMBER_ROOM, "\"");
        at = put(text, at, MEMBER_ROOM, e->name);
        put(text, at, MEMBER_ROOM, "\"");
        answer = op1f_keeps_engine_set(slot, text);
    } else {
        answer = op1f_keeps_engine_set(slot, 0);
    }
    if (answer == OP1F_NOT_NOW) member_due |= 1u << slot;
    else member_due &= ~(1u << slot);
}

extern "C" void op1f_engines_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (u32)OP1F_KEEP_SYNTH || which >= (u32)SLOTS) return;
    if (how == (u32)OP1F_KEPT_LOADED && op1f_engines_awake == 0) return;            // the assign said it already: nothing named an engine
    if (how != (u32)OP1F_KEPT_LOADED && how != (u32)OP1F_KEPT_START && how != (u32)OP1F_KEPT_DROPPED) return;
    told |= 1u << which;
    resting = 0;
}

// ---------------------------------------------------------------- the frame's work

static void say_ride(u32 slot, const char* what, const char* why, u32 built) {
    if (unit.ride_lines >= (u32)RIDE_LINES) return;
    ++unit.ride_lines;
    u32 sound = slot + 1u;                                                          // R6d (F-2): synth sounds from 1, as the unit shows them
    if (what) op1f_log(3, LOG_FILE, 3, "engine: synth %u rides '%s'", sound, what);
    else if (why) op1f_log(3, LOG_FILE, 4, "engine: synth %u rides nothing now: %s", sound, why);
    else op1f_log(3, LOG_FILE, 5, "engine: synth %u rides nothing now: the unit built engine %u there", sound, built);
}

static void say_away(u32 slot) {
    if (unit.away_said & (1u << slot)) return;
    unit.away_said |= 1u << slot;
    op1f_log(3, LOG_FILE, 6, "engine: synth %u names '%s', which is not on this unit: %s", slot + 1u, away_name[slot],
             slot_type(slot) == (u32)AMP ? "it plays as the unit's amp" : "it is silent");   // R6d (F-2); base 85: an input engine's sound
}

// The member of a slot read after a start, a load or a drop: the slot rides its engine when it is registered and the
// unit keeps dsynth there; a name whose pack is away keeps the slot silent; a slot whose type is no longer dsynth lets
// its member go. Base 65: the ride told to the more values unit as LOADED at every read, the same ride too (a sound
// whose file holds no more values takes the starts, told once its member op1f_more was taken); as PICKED with 0 where
// the member goes, as it goes at a pick of the unit's own engine.
static void read_member(u32 slot) {
    char text[MEMBER_ROOM];
    char name[NAME];
    int got = op1f_keeps_engine_get(slot, text, (u32)MEMBER_ROOM);
    int named = got >= 0 && member_name(text, name);
    u32 was = rides[slot], now = 0, mask;
    if (named) {
        now = registered_named(name);
        if (now == 0) now = RIDE_AWAY;
    }
    if (now && !host_holds(now, slot_type(slot))) {                                 // the unit keeps another engine there: never a ride
        MASK_OFF(mask);
        rides[slot] = 0;
        MASK_ON(mask);
        if (was) say_ride(slot, 0, 0, slot_type(slot));
        write_member(slot);
        tell_more(slot, 0, (u32)OP1F_MORE_PICKED);                                  // Base 65: its part goes with the member
        return;
    }
    MASK_OFF(mask);
    if (now == (u32)RIDE_AWAY)
        for (u32 c = 0; c < (u32)NAME; ++c) away_name[slot][c] = name[c];
    rides[slot] = now;
    MASK_ON(mask);
    if (now == (u32)RIDE_AWAY) say_away(slot);
    else if (now && now != was) say_ride(slot, engines[now - 1u].name, 0, 0);
    else if (now == 0 && was) say_ride(slot, 0, "a sound without it was loaded", 0);
    tell_more(slot, now, (u32)OP1F_MORE_LOADED);
}

// dsynth's knob rows and the factors each way, at the first frame.
static void map_all() {
    u32 n = op1f_engines_registered;
    int lo[VALUES], hi[VALUES];
    u32 inputs = 0;
    for (u32 k = 0; k < n; ++k) inputs += is_input(&engines[k]) ? 1u : 0u;
    for (u32 i = 0; i < (u32)VALUES; ++i) {
        u32 row = KNOB_ROWS + (u32)ROW_BYTES * (u32)DSYNTH + (u32)KNOB_BYTES * i;
        lo[i] = (int)(short)RD16(row);
        hi[i] = (int)RD16(row + 2u);
        u32 a = KNOB_ROWS + (u32)ROW_BYTES * (u32)AMP + (u32)KNOB_BYTES * i;      // base 85: amp's, read only with an input engine
        amp_low[i] = inputs ? (int)(short)RD16(a) : lo[i];
        amp_high[i] = inputs ? (int)RD16(a + 2u) : hi[i];
    }
    for (u32 i = 0; i < (u32)VALUES; ++i) {
        dsynth_low[i] = lo[i];
        dsynth_high[i] = hi[i];
    }
    if (inputs)
        op1f_log(3, LOG_FILE, 7, "engine: the knob rows of amp, for %u input engine(s): %d..%d, %d..%d, %d..%d, %d..%d, %d..%d, %d..%d, %d..%d, %d..%d", inputs,
                 amp_low[0], amp_high[0], amp_low[1], amp_high[1], amp_low[2], amp_high[2], amp_low[3], amp_high[3], amp_low[4], amp_high[4],
                 amp_low[5], amp_high[5], amp_low[6], amp_high[6], amp_low[7], amp_high[7]);
    op1f_log(3, LOG_FILE, 7, "engine: the knob rows of dsynth: %d..%d, %d..%d, %d..%d, %d..%d, %d..%d, %d..%d, %d..%d, %d..%d", lo[0], hi[0], lo[1], hi[1], lo[2], hi[2],
             lo[3], hi[3], lo[4], hi[4], lo[5], hi[5], lo[6], hi[6], lo[7], hi[7]);
    for (u32 k = 0; k < n; ++k) {
        Engine* e = &engines[k];
        const int* rl = is_input(e) ? amp_low : lo;                                 // base 85: the host's rows
        const int* rh = is_input(e) ? amp_high : hi;
        for (u32 i = 0; i < e->count; ++i) {
            e->row_low[i] = rl[i];
            e->row_high[i] = rh[i];
            if (rh[i] <= rl[i]) {
                e->fixed[i] = 1;
                op1f_log(2, LOG_FILE, 8, "engine: '%s' value %u '%s' stands at %d: the knob row of %s has no span", e->name, i + 1u, e->value_names[i], e->start[i],
                         is_input(e) ? AMP_NAME : DSYNTH_NAME);
                continue;
            }
            u32 stock = (u32)(rh[i] - rl[i]), own = (u32)(e->high[i] - e->low[i]);
            ratio(own, stock, &e->q_in[i], &e->f_in[i]);
            ratio(stock, own, &e->q_out[i], &e->f_out[i]);
        }
    }
}

static const char* aside_reason(const Aside* s) {
    switch (s->why) {
    case WHY_NAME: return "its name is not one the engine list can show";
    case WHY_TAKEN: return "its name is a stock engine's or an earlier pack's";
    case WHY_COST: return "its cost is not between 1 and 40000";
    case WHY_NO_DSYNTH: return "the unit's catalog holds no row for dsynth";
    case WHY_NO_AMP: return "it is an input engine and the unit's catalog holds no row for amp";
    default: return 0;
    }
}

// The base's six objects' table: its own five words, and dsynth's other six read from dsynth's table in memory, so that
// every call the base does not take is answered by the firmware's own code.
static void make_table() {
    for (u32 w = 0; w < (u32)TABLE_WORDS; ++w) voice_table[w] = (const void*)RD32(DSYNTH_TABLE + 4u * w);
    voice_table[0] = (const void*)&voice_destroy;
    voice_table[1] = (const void*)&voice_destroy;
    voice_table[2] = (const void*)&voice_render;
    voice_table[3] = (const void*)&voice_start;
    voice_table[5] = (const void*)&voice_release;
    voice_table[7] = (const void*)&voice_stereo;
    for (u32 w = 0; w < (u32)TABLE_WORDS; ++w) input_table[w] = (const void*)RD32(AMP_TABLE + 4u * w);   // base 85: amp's own,
    input_table[2] = (const void*)&input_render;                                    // its render the base's
    BARRIER();
    table_ready = 1;
}

// The display thread's swap: the slot the owner sees, when it is the slot built and the synth's block runs, rides (or
// names) an engine, its type word reads dsynth and the six words hold dsynth's objects (a ride kept from before the
// start, or one a load set after its build).
static void swap_if_due() {
    if (RD32(PLAYING) != 0) return;
    u32 g = RD32(GUI_SLOT);
    if (g >= (u32)SLOTS || RD32(BUILT_SLOT) != g || rides[g] == 0) return;
    if (slot_type(g) == (u32)AMP) {                                                 // base 85: an input engine, once a slot
        if ((settling & (1u << g)) || !is_input(engine_of_ride(rides[g]))) return;
        if (!input_is_ours() || in_amp.slot != g) swap_in_input(g);
        return;
    }
    if (slot_type(g) != (u32)DSYNTH || is_input(engine_of_ride(rides[g]))) return;
    if (settling & (1u << g)) return;                                               // a pick or a load whose build is coming: E1 swaps at it
    swap_in(g);
}

static void give_memory(Engine* e) {
    if (e->voice_bytes == 0) {
        e->state = 0;
        BARRIER();
        e->memory = READY;
        return;
    }
    char whose[48];
    u32 at = put(whose, 0, 48, is_input(e) ? "the input of '" : "the six voices of '");   // base 85: an input engine's one
    at = put(whose, at, 48, e->name);
    put(whose, at, 48, "'");
    e->handle = op1f_memory_more(voices_of(e) * e->stride, e->voice_align, whose);
    if (e->handle <= 0) {
        e->memory = REFUSED;
        op1f_log(1, LOG_FILE, 10, "engine: '%s' has no room for its %s: %s", e->name, is_input(e) ? "input" : "six voices", op1f_memory_refusal());   // base 47: the memory unit's reason
        return;
    }
    e->memory = CLEARING;
}

static void poll_memory(Engine* e) {
    if (e->memory != (u32)CLEARING) return;
    void* block = op1f_memory_block(e->handle);
    if (block == 0) return;
    e->state = (u8*)block;
    BARRIER();                                                                      // the memory before the word that hands it over
    e->memory = READY;
    if (e->number < (u32)SAID_ONE_BY_ONE)                                           // base 46: the memory unit's own line names every one
        op1f_log(3, LOG_FILE, 9, "engine: '%s' has %u bytes for its %s at 0x%08x", e->name, voices_of(e) * e->stride, is_input(e) ? "input" : "six voices", (u32)block);
}

// Base 59: extra `w`'s block, asked once that extra wants the engine; the same unit, the same size and alignment.
static void give_memory_x(Engine* e, u32 w) {
    if (!e->want_x[w] || e->memory_x[w] != (u32)NONE) return;
    if (e->voice_bytes == 0) {
        e->state_x[w] = 0;
        BARRIER();
        e->memory_x[w] = READY;
        return;
    }
    char whose[48];
    u32 at = put(whose, 0, 48, "the extra's six voices of '");
    at = put(whose, at, 48, e->name);
    put(whose, at, 48, "'");
    e->handle_x[w] = op1f_memory_more((u32)VOICES * e->stride, e->voice_align, whose);
    if (e->handle_x[w] <= 0) {
        e->memory_x[w] = REFUSED;
        op1f_log(1, LOG_FILE, 10, "engine: '%s' has no room for extra %u's six voices: %s", e->name, w, op1f_memory_refusal());
        return;
    }
    e->memory_x[w] = CLEARING;
}

static void poll_memory_x(Engine* e, u32 w) {
    if (e->memory_x[w] != (u32)CLEARING) return;
    void* block = op1f_memory_block(e->handle_x[w]);
    if (block == 0) return;
    e->state_x[w] = (u8*)block;
    BARRIER();
    e->memory_x[w] = READY;
    op1f_log(3, LOG_FILE, 9, "engine: '%s' has %u bytes for extra %u's six voices at 0x%08x", e->name, (u32)VOICES * e->stride, w, (u32)block);
}

static void store_read();

// ---------------------------------------------------------------- the unit's user sounds (R6d)

// The unit's user sounds by the firmware's own count, and the most it takes: 1 with both, or 0 while the count is not
// to be had: the firmware counts its presets at the start and again after its own changes of them, and while it
// counts (its byte set) or before it first counted (a total 0, where the firmware's count would stop the unit) the
// base asks at a later frame. The two bytes, the two totals and the count are read inside one mask, so that no count
// begins between them. A file the base writes counts for the firmware from the next start.
static int user_sounds(u32* count, u32* most) {
    u32 mask, got = 0;
    int n = 0;
    MASK_OFF(mask);
    if (RD8(SYNTH_COUNTING) == 0 && RD8(DRUM_COUNTING) == 0 && RD32(SYNTH_TOTAL) != 0 && RD32(DRUM_TOTAL) != 0) {
        n = STOCK_USER_SOUNDS();
        got = 1;
    }
    MASK_ON(mask);
    if (!got) return 0;
    *count = n < 0 ? 0u : (u32)n;
    *most = STOCK_CLASSIC() != 0 ? (u32)USER_CLASSIC : (u32)USER_MOST;              // outside the mask: its first look is at the disk
    return 1;
}

// Base 48: 1 when a pack holds the firmware's check before a user sound is added: the check's first eight bytes are
// not stock's, by their CRC-32. Read each time it is asked: a few bytes, no call.
static int check_is_a_pack_s() {
    u8 head[8];
    for (u32 i = 0; i < 8u; ++i) head[i] = RD8(MAY_ADD_ENTRY + i);
    return op1f_sample_crc8(head) != MAY_ADD_STOCK_CRC ? 1 : 0;
}

// The count said once a start, at the first frame it is to be had; base 48: with a pack's check, the most the unit
// takes is that check's, not said.
static void say_count() {
    u32 count = 0, most = 0;
    if (!user_sounds(&count, &most)) return;
    unit.count_said = 1;
    if (check_is_a_pack_s())
        op1f_log(3, LOG_FILE, 23, "engine: the unit holds %u user sound(s), synth and drum together, and the check before a sound is added is a pack's", count);
    else op1f_log(3, LOG_FILE, 20, "engine: the unit holds %u user sound(s) of the %u it takes, synth and drum together", count, most);
}

// R6d: a heard value too old to be heard, its `live` cleared (the display thread; a mask only when one is to be).
static void heard_expire() {
    u32 now = cycles_now(), old = 0;
    for (u32 s = 0; s < (u32)SLOTS; ++s)
        if (heard[s].live && now - heard[s].stamp > HEARD_CYCLES) old |= 1u << s;
    if (old == 0) return;
    u32 mask;
    MASK_OFF(mask);
    now = cycles_now();
    for (u32 s = 0; s < (u32)SLOTS; ++s)
        if ((old & (1u << s)) && now - heard[s].stamp > HEARD_CYCLES) heard[s].live = 0;
    MASK_ON(mask);
}

static void first_frame() {
    for (u32 i = 0; i < aside_count; ++i) {
        const Aside* s = &asides[i];
        const char* pack = op1f_cards_2.slots[s->slot].card->name;
        if (s->why == WHY_ORDER) op1f_log(2, LOG_FILE, 2, "engine: '%s' of '%s' is left aside: its table is not in order (%u, %u)", s->name, pack, s->a, s->b);
        else if (s->why == WHY_FULL) op1f_log(2, LOG_FILE, 2, "engine: '%s' of '%s' is left aside: the base takes %u engines of packs already", s->name, pack, (u32)ENGINES);
        else op1f_log(2, LOG_FILE, 2, "engine: '%s' of '%s' is left aside: %s", s->name, pack, aside_reason(s));
    }
    if (aside_more) op1f_log(2, LOG_FILE, 2, "engine: %u more ask(s) left aside, not said", aside_more);
    if (list_state) op1f_log(2, LOG_FILE, 2, "engine: the unit's engine list could not be read (%u): no engine is registered", list_state);
    u32 n = op1f_engines_registered;
    u32 named = 0;
    char text[MEMBER_ROOM];
    char name[NAME];
    engine_screen = STOCK_ENGINE_SCREEN((u32)DSYNTH);                               // ready before any ride, at rest too: a load may wake level 9
    amp_screen = STOCK_ENGINE_SCREEN((u32)AMP);                                     // base 85: the input engines' page
    make_table();
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        int got = op1f_keeps_engine_get(s, text, (u32)MEMBER_ROOM);
        if (got >= 0 && member_name(text, name)) named |= 1u << s;
    }
    if (n == 0 && named == 0) {
        op1f_log(3, LOG_FILE, 1, "engine: none registered and no sound names one: level 9 is at rest");
        op1f_engines_awake = 0;
        resting = 1;
        return;
    }
    op1f_engines_awake = 1;
    // Base 46: the first SAID_ONE_BY_ONE engines one line each, the others in one line, so that many engines do not
    // crowd the start's first lines out of the log's file.
    for (u32 k = 0; k < n && k < (u32)SAID_ONE_BY_ONE; ++k) {
        Engine* e = &engines[k];
        if (is_input(e))                                                            // base 85
            op1f_log(3, LOG_FILE, 11, "engine: '%s' of '%s' rides amp, an input engine, entry %u of the engine list, %u cycles a block declared, %u bytes%s%s%s", e->name,
                     op1f_cards_2.slots[e->slot].card->name, (u32)ID_FIRST + k, e->cycles, e->voice_bytes, labels[k] ? ", shown as '" : "",
                     labels[k] ? labels[k] : "", labels[k] ? "'" : "");
        else
        op1f_log(3, LOG_FILE, 11, "engine: '%s' of '%s' rides dsynth, entry %u of the engine list, %u cycles a voice declared, %u bytes a voice%s%s%s", e->name,
                 op1f_cards_2.slots[e->slot].card->name, (u32)ID_FIRST + k, e->cycles, e->voice_bytes, labels[k] ? ", shown as '" : "",
                 labels[k] ? labels[k] : "", labels[k] ? "'" : "");                  // base 82: its label
    }
    for (u32 k = 0; k < n; ++k) {                                                   // base 82: a label that does not show, each
        if (label_why[k] == (u8)OP1F_B82_TAKEN)
            op1f_log(2, LOG_FILE, 40, "engine: the label '%s' of '%s' of '%s' is left aside: another row of the engine list shows it or is named so; its row shows its name",
                     (const char*)engines[k].table + (u32)OP1F_B82_AT_ENGINE, engines[k].name, op1f_cards_2.slots[engines[k].slot].card->name);
        else if (label_why[k] == (u8)OP1F_B82_NOT_IN_ORDER)
            op1f_log(2, LOG_FILE, 40, "engine: the label of '%s' of '%s' is left aside: it is not 1 to 15 characters of a-z, 0-9, ' ', '-' and '_'; its row shows its name",
                     engines[k].name, op1f_cards_2.slots[engines[k].slot].card->name);
    }
    if (n > (u32)SAID_ONE_BY_ONE)
        op1f_log(3, LOG_FILE, 11, "engine: %u more ride dsynth, entries %u to %u of the engine list, from '%s' to '%s': not said one by one",
                 n - (u32)SAID_ONE_BY_ONE, (u32)ID_FIRST + (u32)SAID_ONE_BY_ONE, (u32)ID_FIRST + n - 1u, engines[SAID_ONE_BY_ONE].name, engines[n - 1u].name);
    if (n) map_all();
    if (n) say_count();                                                             // R6d: the room for the engines' sounds
    for (u32 k = 0; k < n; ++k) give_memory(&engines[k]);
    for (u32 s = 0; s < (u32)SLOTS; ++s)                                           // Base 65: a slot named by no member rides nothing, as the
        if (named & (1u << s)) read_member(s);                                  // more values unit's place stands: nothing to tell it
    swap_if_due();
    if (n) store_read();
    unit.countdown = PERIOD_FRAMES;
}

// `reset` called for a voice's engine, outside every pack's frame function, recorded as a call of its pack.
static void call_reset(const Engine* e, u32 slot, u32 voice, void* state) {
    Op1fCallKept kept;
    op1f_cards_call_in((u32)CALL_SHOWN, e->slot, &kept);
    e->table->reset(slot, voice, state);
    op1f_cards_call_out((u32)CALL_SHOWN, &kept);
}

static void resets() {
    if (!six_are_ours()) return;
    for (u32 v = 0; v < (u32)VOICES; ++v) {
        Voice* o = &voices[v];
        if (!o->due) continue;
        u32 slot = o->slot & 7u;
        const Engine* e = engine_of_ride(rides[slot]);
        if (e == 0 || e->table->reset == 0 || is_input(e)) {                        // nothing to reset with: the voice may sound;
            o->due = 0;                                                             // base 85: a slot that rides an input engine
            continue;                                                               // since this record was owed (its one voice's
        }                                                                           // memory: reset_input's, never voices 1 to 5)
        if (e->memory != (u32)READY) continue;
        u32 swap = o->swap;
        call_reset(e, slot, v, e->voice_bytes ? (void*)(e->state + e->stride * v) : 0);
        u32 mask;
        MASK_OFF(mask);
        if (o->swap == swap) o->due = 0;                                            // a swap since is owed its own reset
        MASK_ON(mask);
    }
}

// Base 85: the input engine's reset, its one voice's, before its next render.
static void reset_input() {
    if (!in_amp.due) return;
    u32 slot = in_amp.slot & 7u;
    const Engine* e = engine_of_ride(rides[slot]);
    if (!is_input(e) || e->table->reset == 0) {
        in_amp.due = 0;
        return;
    }
    if (e->memory != (u32)READY) return;
    u32 swap = in_amp.swap;
    call_reset(e, slot, 0, e->voice_bytes ? (void*)e->state : 0);
    u32 mask;
    MASK_OFF(mask);
    if (in_amp.swap == swap) in_amp.due = 0;
    MASK_ON(mask);
}

// Base 59: every extra's objects' resets, each with its own block. They need not stand in the six words: a voice owed a
// reset renders silence until it is made, and the extras' objects are rendered only inside the audio block.
static void resets_x() {
    for (u32 w = 0; w < (u32)OP1F_EXTRAS; ++w)
    for (u32 v = 0; v < (u32)VOICES; ++v) {
        Voice* o = &voices_x[w][v];
        if (!o->due) continue;
        u32 slot = o->slot & 7u;
        const Engine* e = engine_of_ride(rides[slot]);
        if (e == 0 || e->table->reset == 0 || is_input(e)) {                        // base 85: never an input engine's, as resets()
            o->due = 0;
            continue;
        }
        if (e->memory_x[w] != (u32)READY) continue;
        u32 swap = o->swap;
        call_reset(e, slot, v, e->voice_bytes ? (void*)(e->state_x[w] + e->stride * v) : 0);
        u32 mask;
        MASK_OFF(mask);
        if (o->swap == swap) o->due = 0;
        MASK_ON(mask);
    }
}

static void say_off(const Engine* e) {
    const Budget* b = &e->budget;
    if (!b->off || b->off_said) return;
    ((Budget*)b)->off_said = 1;
    if (b->off_guard == 0)
        op1f_log(1, LOG_FILE, 12, "engine: '%s' is switched off until PERFS brings it back: %u cycles in one voice's render, %u declared", e->name, b->off_cycles, e->cycles);
    else                                                                            // Base 76: the guard's
        op1f_log(1, LOG_FILE, 13, "engine: '%s' is switched off until PERFS brings it back: the sound ran out of time and it grew or took the most, %u cycles a block in the blocks over, %u before",
                 e->name, b->guard.tripped, b->guard.from);
    u32 why = b->off_guard ? (u32)OP1F_LOST_BUDGET : (u32)OP1F_LOST_SLOW;
    ((Budget*)b)->lost = why;                                                       // Base 85: kept for its next go
    LOST_ADD(e->slot, op1f_cards_2.slots[e->slot].card->name, why);                 // Base 76: the red box names its pack
}

// Base 85: a voice of the live set or of an extra's that stands for a slot riding engine ride `ride`, handed over fresh
// as a swap hands it: owed a reset when the engine has one, its notes' counts taken as seen. Inside the caller's mask.
static void fresh_again(Voice* o, u32 ride, u32 due) {
    if (o->table == 0 || rides[o->slot & 7u] != ride) return;                       // never swapped in, or another slot's
    o->seen_begins = o->begins;
    o->seen_ends = o->ends;
    o->fresh = 1;
    o->due = due;
}

// Base 85: an input engine's one voice, on the amp path, handed over fresh as its swap hands it (swap_in_input): owed a
// reset when the engine has one (reset_input, at a frame before its next render) and OP1F_VOICE_FRESH at its next
// render. Only when the slot the last swap was for rides it; a later swap hands it over fresh anyway. No voice of the
// live set or of an extra's renders an input engine (voice_render, op1f_engines_extra_may), so none is handed over for
// it: resets() would reset such a voice on the engine's one voice's memory. Inside the caller's mask.
static void fresh_input(u32 ride, u32 due) {
    u32 slot = in_amp.slot;
    if (slot >= (u32)SLOTS || rides[slot] != ride) return;
    in_amp.fresh = 1;
    in_amp.due = due;
}

// Base 85: each engine of the pack in card slot `slot` that is switched off is given another go, from PERFS
// (module/build_b85_back.h), on the display thread. One the guard marked and that has not gone off yet is switched off
// first, the audio thread's own way, masked, as that thread may come to it meanwhile. Inside the same mask the voices of
// every slot that rides it are handed over fresh (fresh_again; an input engine's one voice on the amp path, fresh_input):
// no voice resumes on what it held when the engine went off (its `reset` made at a frame before its next render, as
// after a swap), and no note begun or let go meanwhile comes as an event. While `off` is set the audio thread renders
// none of the engine's voices and only reads its budget (voice_render, input_render, op1f_engines_wave_in,
// op1f_engines_extra_may), and the guard writes the engine's part only for the
// block of its last render, which the re-arm's first word moves it out of, `tripped` last; so its figures and its
// guard's part are begun anew outside a mask, and `off` is written last. The red box is told once for an engine whose
// off line named its pack, with that line's reason; one whose line was not said yet was not named, and its line is not
// said now. A line for each. How many came back.
extern "C" unsigned op1f_engines_back(unsigned slot) {
    u32 back = 0, n = op1f_engines_registered;
    for (u32 k = 0; k < n && k < (u32)ENGINES; ++k) {
        Engine* e = &engines[k];
        if (e->slot != slot) continue;
        Budget* b = &e->budget;
        u32 due = e->table->reset != 0 ? 1u : 0u, ride = k + 1u, mask;
        MASK_OFF(mask);
        if (!b->off && b->guard.tripped != 0) {                                     // marked, not rendered since
            b->off_guard = 1;
            b->off = 1;
        }
        u32 off = b->off;
        if (off && is_input(e)) fresh_input(ride, due);
        else if (off) {
            for (u32 v = 0; v < (u32)VOICES; ++v) fresh_again(&voices[v], ride, due);
            for (u32 w = 0; w < (u32)OP1F_EXTRAS; ++w)
                for (u32 v = 0; v < (u32)VOICES; ++v) fresh_again(&voices_x[w][v], ride, due);
        }
        MASK_ON(mask);
        if (!off) continue;
        u32 guard = b->off_guard, why = b->off_said ? b->lost : 0u;
        b->off_cycles = 0;
        b->off_guard = 0;
        b->off_said = 0;
        b->lost = 0;
        op1f_guard_rearm(&b->guard);                                                // `tripped` cleared, its measures begun anew
        BARRIER();
        b->off = 0;                                                                 // last: the audio thread renders it from here
        if (why != 0) LOST_BACK(e->slot, why);
        op1f_log(3, LOG_FILE, 28, "engine: '%s' is back: given another go after it was switched off %s", e->name,
                 guard ? "when the sound ran out of time" : "for one voice's render over its limit");
        ++back;
    }
    return back;
}

static void period() {
    if (--unit.countdown > 0) return;
    unit.countdown = PERIOD_FRAMES;
    u32 n = op1f_engines_registered;
    u32 signature = quiet_mix(quiet_start(), n);
    int activity = 0;
    for (u32 k = 0; k < n; ++k) {                                                   // read and cleared, whatever the gate says
        Engine* e = &engines[k];                                                    // base 46: taken into its record, not onto the stack
        u32 mask;
        MASK_OFF(mask);
        e->period_renders = e->renders;
        e->period_sum = e->sum;
        e->period_most = e->most;
        e->period_over = e->over;
        e->renders = 0;
        e->sum = 0;
        e->most = 0;
        e->over = 0;
        MASK_ON(mask);
        signature = quiet_mix(signature, e->period_renders != 0 ? 1u : 0u);
        signature = quiet_mix(signature, e->period_over != 0 ? 1u : 0u);
        signature = quiet_mix(signature, e->budget.off);
        if (e->period_over != 0) activity = 1;
    }
    for (u32 s = 0; s < (u32)SLOTS; ++s) signature = quiet_mix(signature, rides[s]);
    if (!quiet_period(&unit.gate, signature, activity)) return;
    for (u32 k = 0; k < n; ++k) {
        const Engine* e = &engines[k];
        if (e->period_renders == 0) continue;
        op1f_log(3, LOG_FILE, 14, "engine: '%s' this period: %u render(s), %u cycles at most, %u on average, %u over", e->name, e->period_renders, e->period_most,
                 divided(e->period_sum, e->period_renders), e->period_over);
    }
}

// The engine's start values written into the slot's eight words through the firmware's knob setter, as a knob writes
// them: the slot's words the voices play, and the record's document (so the slots file and the next save keep them).
// Values the engine has not leave dsynth's words as they are.
static void set_words(u32 slot, const u32* eight, u32 mask) {
    u32 words = slot_words(slot);
    u32 all[8];
    for (u32 i = 0; i < 8u; ++i) all[i] = RD32(words + 4u * i);
    for (u32 i = 0; i < 8u; ++i) {
        if ((mask & (1u << i)) == 0) continue;
        all[i] = eight[i];
        WR32(words + 4u * i, eight[i]);
    }
    STOCK_KNOB_SET(slot_record(slot), all);
}

static void sounds_frame();

// The frame's work, out of line so that the frame at rest is the test of one word and a return, with no frame of its own.
static ENGINES_APART void frame_work() {
    if (!unit.first_done) {
        unit.first_done = 1;
        first_frame();
        return;
    }
    ++unit.frames;
    u32 n = op1f_engines_registered;
    u32 mask;
    MASK_OFF(mask);
    u32 stopped = ended, by_load = loaded, given = told, seen = job_seen, built = builds, still = settling;
    ended = 0;
    loaded = 0;
    told = 0;
    MASK_ON(mask);
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        u32 bit = 1u << s;
        if (stopped & bit) {
            say_ride(s, 0, "another engine was picked", 0);
            write_member(s);                                                        // the member goes: the next save writes no engine
            tell_more(s, 0, (u32)OP1F_MORE_PICKED);                                 // Base 65: and its more values' part
        }
        if (by_load & bit) {                                                        // the assign set the ride before the build: said, kept
            u32 r = rides[s];
            if (r == (u32)RIDE_AWAY) say_away(s);
            else if (r) say_ride(s, engines[r - 1u].name, 0, 0);
            else say_ride(s, 0, "a sound without it was loaded", 0);
            tell_more(s, r, (u32)OP1F_MORE_LOADED);                                 // Base 65: once a load, at its ride
        }
        if ((still & bit) && settle_build[s] != built && ((picked & bit) == 0 || (seen & bit) != 0)) {
            MASK_OFF(mask);
            settling &= ~bit;                                                       // the unit built the slot since: its type word says what it holds
            MASK_ON(mask);
            still &= ~bit;
        }
        if (given & bit) {                                                          // R6d (F-1): a load's member read once its build has come
            if (still & bit) {
                MASK_OFF(mask);
                told |= bit;                                                        // the type word is still the sound's before: again at a frame
                MASK_ON(mask);
            } else {
                read_member(s);
            }
        }
        if ((picked & bit) && (seen & bit) && (still & bit) == 0) {                 // a pick whose job has run and been built: its start values
            const Engine* e = engine_of_ride(rides[s]);
            MASK_OFF(mask);
            picked &= ~bit;
            job_seen &= ~bit;
            MASK_ON(mask);
            if (e && slot_type(s) == host_of(e)) {                                  // base 85: amp for an input engine
                u32 eight[8] = {0, 0, 0, 0, 0, 0, 0, 0};
                for (u32 i = 0; i < e->count; ++i) eight[i] = word_of(e, i, e->start[i]);
                set_words(s, eight, (1u << e->count) - 1u);
                say_ride(s, e->name, 0, 0);
                write_member(s);
                tell_more(s, rides[s], (u32)OP1F_MORE_PICKED);                      // Base 65: its more values at their starts
            }
        }
    }
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        u32 bit = 1u << s, r = rides[s];
        if (r == 0 || (settling & bit)) continue;
        if (!host_holds(r, slot_type(s))) {                                         // the unit built another engine there: the ride ends
            MASK_OFF(mask);
            rides[s] = 0;
            picked &= ~bit;
            MASK_ON(mask);
            say_ride(s, 0, 0, slot_type(s));
            write_member(s);
            tell_more(s, 0, (u32)OP1F_MORE_PICKED);                                 // Base 65: as a pick of the unit's own engine
            continue;
        }
        if (member_due & bit) write_member(s);
    }
    if (unknown_builds != unit.unknown_said) {
        unit.unknown_said = unknown_builds;
        op1f_log(2, LOG_FILE, 15, "engine: %u build(s) from a place the base does not know: no swap", unit.unknown_said);
    }
    for (u32 k = 0; k < n; ++k) {
        poll_memory(&engines[k]);
        for (u32 w = 0; w < (u32)OP1F_EXTRAS; ++w) {                                // Base 59: one word an extra a frame until it wants it
            give_memory_x(&engines[k], w);
            poll_memory_x(&engines[k], w);
        }
        say_off(&engines[k]);
    }
    if (n && !unit.count_said) say_count();                                         // R6d: not to be had at the first frame: at a later one
    heard_expire();
    swap_if_due();
    resets();
    reset_input();                                                                  // base 85
    resets_x();
    sounds_frame();
    period();
    u32 any = n;                                                                    // with nothing registered and nothing named, at rest again
    for (u32 s = 0; s < (u32)SLOTS && any == 0; ++s) any = rides[s] | (member_due & (1u << s));
    if (any == 0 && !six_are_ours()) {
        op1f_engines_awake = 0;
        resting = 1;
        for (u32 s = 0; s < (u32)SLOTS; ++s) heard[s].live = 0;                     // R6d: no render writes them at rest
    }
}

extern "C" void op1f_engines_frame() {
    if (resting) return;                                                            // level 9 at rest: one word a frame
    frame_work();
}

// Does an engine's page stand in now, or (`asked` 0) would it, whatever screen the controller asked for
// (module/build_r6_base.h)?
static int stand(Op1fStanding* out, unsigned* mode, unsigned* screen, const char** name, int asked) {
    if (op1f_engines_awake == 0 || RD32(CURRENT_MODE) != 0) return 0;
    u32 g = RD32(GUI_SLOT);
    if (g >= (u32)SLOTS) return 0;
    u32 page = slot_type(g) == (u32)AMP ? amp_screen : engine_screen;               // base 85: amp's page for an input engine
    if (page == 0 || (asked && op1f_screen_asked != page)) return 0;
    u32 r = rides[g];
    if (r == 0) return 0;
    out->where = g;
    if (r == (u32)RIDE_AWAY) {
        out->slot = OP1F_STAND_NO_CARD;
        out->ask = 0;
        out->how = (u32)OP1F_SHOWN_UP | (u32)OP1F_STAND_AWAY;
        *name = away_name[g];
    } else {
        const Engine* e = engine_of_ride(r);
        if (e == 0) return 0;
        out->slot = e->slot;
        out->ask = e->ask;
        out->how = (u32)OP1F_SHOWN_UP | (e->budget.off ? (u32)OP1F_SHOWN_OFF | (u32)OP1F_STAND_OVER : 0u) | (e->memory == (u32)REFUSED ? (u32)OP1F_STAND_NO_ROOM : 0u);
        *name = e->name;
    }
    *mode = 0;
    *screen = page;
    return 1;
}

extern "C" int op1f_engines_standing(Op1fStanding* out, unsigned* mode, unsigned* screen, const char** name) {
    return stand(out, mode, screen, name, 1);
}

extern "C" int op1f_engines_ahead(Op1fStanding* out, unsigned* mode, unsigned* screen, const char** name) {
    return stand(out, mode, screen, name, 0);
}

// The knob names of the synth's LFO page for the engines' kind, as level 8's W4 asks them (the synth's shown slot, the
// index as it came): the pack's name of value `index` for a slot that rides a registered engine with that many
// values, else 0 (the firmware's own function then answers).
extern "C" const char* op1f_engines_names(unsigned slot, int index) {
    if (index < 0 || op1f_engines_awake == 0 || slot >= (u32)SLOTS) return 0;
    const Engine* e = engine_of_ride(rides[slot]);
    if (e == 0) return 0;
    u32 i = (u32)index & 7u;                                                        // the firmware takes the index by eight knobs for an engine
    return i < e->count ? e->value_names[i] : 0;
}

// ---------------------------------------------------------------- the helpers, for kind 8

static const Engine* engine_of(u32 card_slot, u32 ask) {
    u32 n = op1f_engines_registered;
    for (u32 i = 0; i < n; ++i)
        if (engines[i].slot == card_slot && engines[i].ask == ask) return &engines[i];
    return 0;
}

extern "C" int op1f_engines_param_get(unsigned card_slot, unsigned ask, unsigned place, unsigned index, int* out) {
    const Engine* e = engine_of(card_slot, ask);
    if (e == 0) return OP1F_ENGINE_NOT_MINE;
    if (index >= e->count || out == 0) return OP1F_BAD_NAME;
    if (place >= (u32)SLOTS || engine_of_ride(rides[place]) != e) return OP1F_NOT_HERE;
    *out = value_of(e, index, RD32(slot_words(place) + 4u * index));
    return 0;
}

// R6d, level 10: the value as the slot's voices last rendered it, or as set where none rendered in the last few blocks.
extern "C" int op1f_engines_param_heard(unsigned card_slot, unsigned ask, unsigned place, unsigned index, int* out) {
    const Engine* e = engine_of(card_slot, ask);
    if (e == 0) return OP1F_ENGINE_NOT_MINE;
    if (index >= e->count || out == 0) return OP1F_BAD_NAME;
    if (place >= (u32)SLOTS || engine_of_ride(rides[place]) != e) return OP1F_NOT_HERE;
    const Heard* h = &heard[place];
    for (u32 tries = 0; tries < (u32)HEARD_TRIES; ++tries) {
        u32 seq = h->seq;
        u32 ride = h->ride, live = h->live, stamp = h->stamp;
        int v = h->values[index];
        if ((seq & 1u) != 0 || h->seq != seq) continue;                             // a render came between: read again
        if (live && ride == e->number + 1u && cycles_now() - stamp <= HEARD_CYCLES) {
            *out = v;
            return 0;
        }
        break;
    }
    *out = value_of(e, index, RD32(slot_words(place) + 4u * index));
    return 0;
}

extern "C" int op1f_engines_param_set(unsigned card_slot, unsigned ask, unsigned place, unsigned index, int value) {
    const Engine* e = engine_of(card_slot, ask);
    if (e == 0) return OP1F_ENGINE_NOT_MINE;
    if (index >= e->count) return OP1F_BAD_NAME;
    if (place >= (u32)SLOTS || engine_of_ride(rides[place]) != e) return OP1F_NOT_HERE;
    u32 eight[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    eight[index] = word_of(e, index, value);
    set_words(place, eight, 1u << index);
    return 0;
}

extern "C" int op1f_engines_riding(unsigned card_slot, unsigned ask, unsigned* bits) {
    const Engine* e = engine_of(card_slot, ask);
    if (e == 0) return OP1F_ENGINE_NOT_MINE;
    u32 b = 0;
    for (u32 s = 0; s < (u32)SLOTS; ++s)
        if (engine_of_ride(rides[s]) == e) b |= 1u << s;
    *bits = b;
    return 0;
}

// R17 (base 39): synth slot `slot`'s ride, for the sample unit (module/build_r17_sample.cpp), which names it weakly.
// Answers 0 when the slot rides no registered engine (nothing, an engine whose pack is away, or no such slot); else 1
// with `card` the card's slot in op1f_cards_2 and `ask` the ask's number in its list, or 2 with them written while a sound
// loaded onto the slot is not told yet (its assign seen and not yet said at a frame, or its member still to be read
// once its build has come: the ride may change at a frame). `loads` (not 0): the sounds loaded onto the slot since the
// start. From any thread: single words read in one masked instant, nothing called.
extern "C" unsigned op1f_engines_ride(unsigned slot, unsigned* card, unsigned* ask, unsigned* loads) OP1F_NAMED("op1f_engines_ride");
extern "C" unsigned op1f_engines_ride(unsigned slot, unsigned* card, unsigned* ask, unsigned* loads) {
    if (slot >= (u32)SLOTS) {
        if (loads) *loads = 0;
        return 0;
    }
    u32 mask, r, untold, count;
    MASK_OFF(mask);
    r = rides[slot];
    untold = (loaded | told) & (1u << slot);
    count = loads_counted[slot];
    MASK_ON(mask);
    if (loads) *loads = count;
    const Engine* e = engine_of_ride(r);
    if (e == 0) return 0;
    if (card) *card = e->slot;
    if (ask) *ask = e->ask;
    return untold ? 2u : 1u;
}

// ---------------------------------------------------------------- the engines' own sounds

// The store user/pf/.engines: for each engine whose sounds the base has written, a line "VERSION MADE NAME": the pack's
// version (in hexadecimal) whose sounds are all in the folder, and 1 when the base made the folder. Read at the first
// frame; written whole through the folders unit (never while the disk mode is open). Lines of engines that are away
// are kept as they were. Base 86 (#307): a line that cannot be read is passed over and the ones after it count; the
// store written next holds every line that read.
struct Kept { u32 version, made; char name[NAME]; };
static Kept kept[STORE_LINES];
static u32 kept_count;
static u32 store_dirty;
// One buffer for the store's text and a sound's: both the display thread's, used one after the other, never at once.
static char file_text[TEXT_ROOM];
static_assert((u32)TEXT_ROOM >= (u32)STORE_MOST + 1u && (u32)TEXT_ROOM >= (u32)SOUND_ROOM, "the buffer holds the store's text and its ending zero, and a sound's");
static_assert((u32)STORE_MOST >= (u32)STORE_LINES * (u32)LINE_MOST, "the store holds every line at its longest");

static int hex_digit(char c, u32* d) {
    if (c >= '0' && c <= '9') { *d = (u32)(c - '0'); return 1; }
    if (c >= 'a' && c <= 'f') { *d = (u32)(c - 'a') + 10u; return 1; }
    return 0;
}

// Base 86 (#307): one line of the store, its `n` characters without the newline: 1 when it reads, its engine then held;
// 0 for a line the base did not write. A name's first line counts. More lines than the store holds: the line of an
// engine registered at this start takes the place of the last one of an engine that is not, so that no engine of this
// start begins anew for the store's length (it holds two lines for each of the most a start registers).
static int store_line(const char* text, u32 n) {
    Kept k;
    u32 at = 0, d = 0;
    k.version = 0;
    while (at < n && at < 8u && hex_digit(text[at], &d)) k.version = (k.version << 4) | d, ++at;
    if (at == 0 || at + 3u >= n || text[at] != ' ' || (text[at + 1] != '0' && text[at + 1] != '1') || text[at + 2] != ' ') return 0;
    k.made = text[at + 1] == '1' ? 1u : 0u;
    at += 3u;
    u32 len = n - at;
    if (len >= (u32)NAME) return 0;
    for (u32 c = 0; c < (u32)NAME; ++c) {
        if (c < len && text[at + c] == 0) return 0;                                 // a zero inside would end the name early
        k.name[c] = c < len ? text[at + c] : 0;
    }
    if (!plain_name(k.name, NAME)) return 0;
    for (u32 i = 0; i < kept_count; ++i)
        if (same_text(kept[i].name, k.name, NAME)) return 1;
    if (kept_count < (u32)STORE_LINES) {
        kept[kept_count++] = k;
        return 1;
    }
    if (!registered_named(k.name)) return 1;
    for (u32 i = kept_count; i-- != 0u;)
        if (!registered_named(kept[i].name)) {
            kept[i] = k;
            break;
        }
    return 1;
}

// The store read in pieces, line by line, so that its length and a line's do not matter: a line too long is passed over
// to its end, and a last line with no newline is one cut short, its name not to be trusted. At most
// OP1F_STORE_READ_MOST bytes, far more than the base writes.
static void store_read() {
    kept_count = 0;
    int size = STOCK_FILE_SIZE(STORE_PATH);
    if (size <= 0) return;
    int handle = STOCK_OPEN(STORE_PATH, READ_MODE);
    if (handle < 0) return;
    char line[LINE_MOST];
    u32 left = (u32)size < (u32)OP1F_STORE_READ_MOST ? (u32)size : (u32)OP1F_STORE_READ_MOST;
    u32 cut = (u32)size > left ? 1u : 0u, n = 0, over = 0, passed = 0;
    while (left != 0) {
        u32 ask = left < (u32)STORE_MOST ? left : (u32)STORE_MOST;
        int got = STOCK_READ(file_text, 1, ask, handle);
        if (got <= 0 || (u32)got > ask) { cut = 1; break; }
        left -= (u32)got;
        for (u32 i = 0; i < (u32)got; ++i) {
            char c = file_text[i];
            if (c != '\n') {
                if (n < (u32)LINE_MOST - 1u) line[n++] = c;
                else over = 1;
                continue;
            }
            if (over || !store_line(line, n)) ++passed;
            n = 0;
            over = 0;
        }
    }
    STOCK_CLOSE(handle);
    if (n != 0 || cut) ++passed;                                                    // the end missing
    if (passed)
        op1f_log(2, LOG_FILE, 16, "engine: %s holds %u line(s) the base cannot read, passed over: the sounds of an engine named there are written once more where they are missing",
                 STORE_PATH, passed);
}

static Kept* kept_of(const char* name) {
    for (u32 i = 0; i < kept_count; ++i)
        if (same_text(kept[i].name, name, NAME)) return &kept[i];
    if (kept_count == (u32)STORE_LINES) return 0;
    Kept* k = &kept[kept_count++];
    k->version = 0;
    k->made = 0;
    copy_name(k->name, name);
    return k;
}

// The store written whole: answers the write's answer, below 0 when it did not land.
static int store_write() {
    u32 at = 0;
    for (u32 i = 0; i < kept_count; ++i) {
        char digits[9];
        u32 v = kept[i].version, d = 0;
        for (int s = 28; s >= 0; s -= 4) {
            u32 x = (v >> (u32)s) & 15u;
            if (x != 0 || d != 0 || s == 0) digits[d++] = (char)(x < 10u ? '0' + x : 'a' + x - 10u);
        }
        digits[d] = 0;
        at = put(file_text, at, STORE_MOST + 1u, digits);
        at = put(file_text, at, STORE_MOST + 1u, kept[i].made ? " 1 " : " 0 ");
        at = put(file_text, at, STORE_MOST + 1u, kept[i].name);
        at = put(file_text, at, STORE_MOST + 1u, "\n");
    }
    int answer = op1f_folders_write_base(STORE_PATH, file_text, at);
    if (answer >= 0) store_dirty = 0;
    return answer;
}

// A sound's text held to what the unit's own synth sounds hold (module/build_r6_card.h, Op1fSound): 0 when it is one the
// base can write, else the reason.
struct Scan { const char* at; const char* end; int depth; };

static void scan_space(Scan* s) {
    while (s->at < s->end && (*s->at == ' ' || *s->at == '\t' || *s->at == '\n' || *s->at == '\r')) ++s->at;
}

// A string: 1 and its characters into `out` (`room` with the zero; longer ones are cut there), with no escape.
static int scan_text(Scan* s, char* out, u32 room) {
    scan_space(s);
    if (s->at >= s->end || *s->at != '"') return 0;
    ++s->at;
    u32 n = 0;
    while (s->at < s->end && *s->at != '"') {
        u8 c = (u8)*s->at;
        if (c < 0x20 || c == '\\' || c > 0x7e) return 0;
        if (n + 1u < room) out[n++] = (char)c;
        ++s->at;
    }
    if (s->at >= s->end) return 0;
    ++s->at;
    out[n] = 0;
    return 1;
}

// A number: 1 with `whole` set when it has no fraction or exponent, and its value (held to 32 bits) in `value`.
static int scan_number(Scan* s, int* whole, int* value) {
    scan_space(s);
    const char* start = s->at;
    int negative = 0;
    u32 v = 0, digits = 0;
    if (s->at < s->end && *s->at == '-') negative = 1, ++s->at;
    while (s->at < s->end && *s->at >= '0' && *s->at <= '9') {
        if (v < 100000000u) v = v * 10u + (u32)(*s->at - '0');
        ++s->at;
        ++digits;
    }
    if (digits == 0) return 0;
    *whole = 1;
    if (s->at < s->end && (*s->at == '.' || *s->at == 'e' || *s->at == 'E')) {
        *whole = 0;
        while (s->at < s->end && ((*s->at >= '0' && *s->at <= '9') || *s->at == '.' || *s->at == 'e' || *s->at == 'E' || *s->at == '+' || *s->at == '-')) ++s->at;
    }
    *value = negative ? -(int)v : (int)v;
    return s->at != start;
}

static int scan_word(Scan* s, const char* word) {
    scan_space(s);
    u32 n = 0;
    while (word[n]) {
        if (s->at + n >= s->end || s->at[n] != word[n]) return 0;
        ++n;
    }
    s->at += n;
    return 1;
}

// Any value, nested at most DEPTH_MOST deep; `ints` counts the whole numbers of an array met at the top of it.
static int scan_value(Scan* s);

static int scan_array(Scan* s, int* ints, int* lows, int* highs, int low, int high, u32 most) {
    scan_space(s);
    if (s->at >= s->end || *s->at != '[') return 0;
    ++s->at;
    *ints = 0;
    *lows = *highs = 0;
    scan_space(s);
    if (s->at < s->end && *s->at == ']') { ++s->at; return 1; }
    for (u32 n = 0;; ++n) {
        if (n >= most) return 0;
        int whole = 0, value = 0;
        scan_space(s);
        if (s->at < s->end && (*s->at == '-' || (*s->at >= '0' && *s->at <= '9'))) {
            if (!scan_number(s, &whole, &value) || !whole) return 0;
            ++*ints;
            if (value < low) ++*lows;
            if (value > high) ++*highs;
        } else {
            return 0;
        }
        scan_space(s);
        if (s->at < s->end && *s->at == ',') { ++s->at; continue; }
        if (s->at < s->end && *s->at == ']') { ++s->at; return 1; }
        return 0;
    }
}

static int scan_value(Scan* s) {
    scan_space(s);
    if (s->at >= s->end) return 0;
    char c = *s->at;
    if (c == '"') {
        char skip[4];
        return scan_text(s, skip, 4);
    }
    if (c == '-' || (c >= '0' && c <= '9')) {
        int whole = 0, value = 0;
        return scan_number(s, &whole, &value);
    }
    if (c == 't') return scan_word(s, "true");
    if (c == 'f') return scan_word(s, "false");
    if (c == 'n') return scan_word(s, "null");
    if (c != '[' && c != '{') return 0;
    if (++s->depth > (int)DEPTH_MOST) return 0;
    char close = c == '[' ? ']' : '}';
    ++s->at;
    scan_space(s);
    if (s->at < s->end && *s->at == close) {
        ++s->at;
        --s->depth;
        return 1;
    }
    for (;;) {
        if (close == '}') {
            char key[4];
            if (!scan_text(s, key, 4)) return 0;
            scan_space(s);
            if (s->at >= s->end || *s->at != ':') return 0;
            ++s->at;
        }
        if (!scan_value(s)) return 0;
        scan_space(s);
        if (s->at < s->end && *s->at == ',') { ++s->at; continue; }
        if (s->at < s->end && *s->at == close) { ++s->at; --s->depth; return 1; }
        return 0;
    }
}

enum { SOUND_FINE = 0, SOUND_NOT_OBJECT = 1, SOUND_MEMBER = 2, SOUND_TYPE = 3, SOUND_KNOBS = 4, SOUND_OTHER_ENGINE = 5, SOUND_TWICE = 6, SOUND_VALUE = 7 };

static const char* sound_reason(u32 why) {
    switch (why) {
    case SOUND_NOT_OBJECT: return "it is not one JSON object";
    case SOUND_MEMBER: return "it holds a member the unit's sounds do not hold";
    case SOUND_TYPE: return "its type is not dsynth";
    case SOUND_KNOBS: return "its knobs are not eight whole numbers inside dsynth's rows";
    case SOUND_OTHER_ENGINE: return "it names another engine";
    case SOUND_TWICE: return "it holds a member twice";
    default: return "one of its members does not hold what the unit's sounds hold there";
    }
}

// Base 89: the base's own members in an engine's sound, in the shapes the base itself writes them (issue 365). Strict: a
// member of another shape refuses the sound, as any member's does. No name of an effect or a layer is looked up: packs
// register in any order, and one that is away is met at the sound's load, as with a sound the owner saved.

enum { RIDE_TEXT_MOST = 63 };                                                       // what the LFO unit's room for the member's text holds

// The next key of an object into `key`, its ':' read through.
static int scan_key(Scan* s, char* key, u32 room) {
    if (!scan_text(s, key, room)) return 0;
    scan_space(s);
    if (s->at >= s->end || *s->at != ':') return 0;
    ++s->at;
    return 1;
}

// Behind a value of an object: 1 at a ',', 2 at its end, 0 at anything else.
static int scan_next(Scan* s) {
    scan_space(s);
    if (s->at >= s->end) return 0;
    char c = *s->at;
    if (c != ',' && c != '}') return 0;
    ++s->at;
    return c == ',' ? 1 : 2;
}

static int scan_open(Scan* s) {
    scan_space(s);
    if (s->at >= s->end || *s->at != '{') return 0;
    ++s->at;
    return 1;
}

// A name of one to fifteen characters into `name` (24 bytes).
static int scan_name(Scan* s, char* name) {
    if (!scan_text(s, name, 24)) return 0;
    u32 n = 0;
    while (name[n]) ++n;
    return n >= 1u && n < (u32)NAME;
}

// op1f_effect, {"name": "...", "on": 0 or 1}, and op1f_lfo, {"name": "..."} (`with_on` 0). A layer of the effects has no "on".
static int scan_ride(Scan* s, int with_on) {
    scan_space(s);
    const char* start = s->at;
    u32 named = 0, switched = 0;
    if (!scan_open(s)) return 0;
    for (;;) {
        char key[8], name[24];
        if (!scan_key(s, key, 8)) return 0;
        if (!named && same_text(key, "name", 8)) {
            if (!scan_name(s, name)) return 0;
            named = 1;
        } else if (with_on && !switched && same_text(key, "on", 8)) {
            int whole = 0, value = 0;
            if (!scan_word(s, "true") && !scan_word(s, "false") && (!scan_number(s, &whole, &value) || !whole || value < 0 || value > 1)) return 0;
            switched = 1;
        } else {
            return 0;
        }
        int next = scan_next(s);
        if (next == 0) return 0;
        if (next == 2) return named != 0 && s->at - start <= (int)RIDE_TEXT_MOST;
    }
}

// A part of op1f_more, {"name": "...", "values": [whole numbers], "lfo": n}, "lfo" or not. Its name into `name`.
static int scan_more_part(Scan* s, char* name, u32* has_lfo) {
    u32 named = 0, valued = 0;
    *has_lfo = 0;
    if (!scan_open(s)) return 0;
    for (;;) {
        char key[8];
        int ints = 0, lows = 0, highs = 0, whole = 0, value = 0;
        if (!scan_key(s, key, 8)) return 0;
        if (!named && same_text(key, "name", 8)) {
            if (!scan_name(s, name)) return 0;
            named = 1;
        } else if (!valued && same_text(key, "values", 8)) {
            if (!scan_array(s, &ints, &lows, &highs, -0x7fffffff, 0x7fffffff, (u32)OP1F_MORE_MOST)) return 0;
            valued = 1;
        } else if (!*has_lfo && same_text(key, "lfo", 8)) {
            if (!scan_number(s, &whole, &value) || !whole || value < 0 || value >= (int)OP1F_MORE_MOST) return 0;
            *has_lfo = 1;
        } else {
            return 0;
        }
        int next = scan_next(s);
        if (next == 0) return 0;
        if (next == 2) return named != 0 && valued != 0;
    }
}

// op1f_more, {"engine": a part, "effect": a part}, one of them or both, "lfo" in one at most: SOUND_FINE, SOUND_VALUE, or
// SOUND_OTHER_ENGINE when its engine part names another engine than the sound's.
static u32 scan_more(Scan* s, const Engine* e) {
    u32 had = 0, lfos = 0;
    if (!scan_open(s)) return SOUND_VALUE;
    for (;;) {
        char key[8], name[24];
        u32 has_lfo = 0;
        if (!scan_key(s, key, 8)) return SOUND_VALUE;
        u32 part = same_text(key, "engine", 8) ? 1u : same_text(key, "effect", 8) ? 2u : 0u;
        if (part == 0 || (had & part) != 0) return SOUND_VALUE;
        had |= part;
        if (!scan_more_part(s, name, &has_lfo)) return SOUND_VALUE;
        if (part == 1u && !same_text(name, e->name, NAME)) return SOUND_OTHER_ENGINE;
        lfos += has_lfo;
        int next = scan_next(s);
        if (next == 0 || lfos > 1u) return SOUND_VALUE;
        if (next == 2) return SOUND_FINE;
    }
}

static u32 sound_check(const Engine* e, const Op1fSound* sound, u32* has_member) {
    Scan s;
    s.at = sound->text;
    s.end = sound->text + sound->bytes;
    s.depth = 0;
    *has_member = 0;
    scan_space(&s);
    if (s.at >= s.end || *s.at != '{') return SOUND_NOT_OBJECT;
    ++s.at;
    s.depth = 1;
    u32 seen = 0, typed = 0, knobbed = 0;
    scan_space(&s);
    if (s.at < s.end && *s.at == '}') return SOUND_TYPE;
    for (;;) {
        char key[16];
        if (!scan_text(&s, key, 16)) return SOUND_NOT_OBJECT;
        u32 which = 0;
        while (SOUND_MEMBERS[which][0] && !same_text(key, SOUND_MEMBERS[which], 16)) ++which;
        if (!SOUND_MEMBERS[which][0]) return SOUND_MEMBER;
        if (seen & (1u << which)) return SOUND_TWICE;
        seen |= 1u << which;
        scan_space(&s);
        if (s.at >= s.end || *s.at != ':') return SOUND_NOT_OBJECT;
        ++s.at;
        int ints = 0, lows = 0, highs = 0, whole = 0, value = 0;
        char text[24];
        if (which == (u32)M_KNOBS) {
            const int* rl = is_input(e) ? amp_low : dsynth_low;                     // base 85: the host's rows
            const int* rh = is_input(e) ? amp_high : dsynth_high;
            int low = rl[0], high = rh[0];
            for (u32 i = 1; i < 8u; ++i) {                                          // the narrowest of dsynth's eight rows holds every knob
                if (rl[i] > low) low = rl[i];
                if (rh[i] < high) high = rh[i];
            }
            if (!scan_array(&s, &ints, &lows, &highs, low, high, 8u) || ints != 8 || lows || highs) return SOUND_KNOBS;
            knobbed = 1;
        } else if (which == (u32)M_ADSR || which == (u32)M_FX_PARAMS || which == (u32)M_LFO_PARAMS) {
            if (!scan_array(&s, &ints, &lows, &highs, -32768, 32767, 8u) || ints != 8 || lows || highs) return SOUND_VALUE;
        } else if (which == (u32)M_TYPE) {
            if (!scan_text(&s, text, 24)) return SOUND_TYPE;
            if (!same_text(text, is_input(e) ? AMP_NAME : DSYNTH_NAME, 24)) return SOUND_TYPE;   // base 85: amp for an input engine
            typed = 1;
        } else if (which == (u32)M_ENGINE) {
            if (!scan_text(&s, text, 24) || !same_text(text, e->name, NAME)) return SOUND_OTHER_ENGINE;
            *has_member = 1;
        } else if (which == (u32)M_FX_TYPE || which == (u32)M_LFO_TYPE) {
            if (!scan_text(&s, text, 16) || !in_list(text, which == (u32)M_FX_TYPE ? SOUND_EFFECTS : SOUND_LFOS)) return SOUND_VALUE;
        } else if (which == (u32)M_NAME || which == (u32)M_ORIGINAL_FOLDER) {
            if (!scan_text(&s, text, 24)) return SOUND_VALUE;
        } else if (which == (u32)M_EFFECT || which == (u32)M_LFO) {                 // base 89
            if (!scan_ride(&s, which == (u32)M_EFFECT)) return SOUND_VALUE;
        } else if (which == (u32)M_MORE) {
            u32 why = scan_more(&s, e);
            if (why != SOUND_FINE) return why;
        } else if (which == (u32)M_FX_ACTIVE || which == (u32)M_LFO_ACTIVE) {   // true or false, or 0 or 1 as some of the unit's own sounds hold
            if (!scan_word(&s, "true") && !scan_word(&s, "false") && (!scan_number(&s, &whole, &value) || !whole || value < 0 || value > 1)) return SOUND_VALUE;
        } else if (which == (u32)M_OCTAVE) {
            if (!scan_number(&s, &whole, &value) || !whole || value < -8 || value > 8) return SOUND_VALUE;
        } else if (which == (u32)M_SYNTH_VERSION) {
            if (!scan_number(&s, &whole, &value) || !whole || value < 0 || value > 1000) return SOUND_VALUE;
        } else {                                                                    // mtime: a number
            if (!scan_number(&s, &whole, &value)) return SOUND_VALUE;
        }
        scan_space(&s);
        if (s.at < s.end && *s.at == ',') { ++s.at; continue; }
        if (s.at < s.end && *s.at == '}') { ++s.at; break; }
        return SOUND_NOT_OBJECT;
    }
    scan_space(&s);
    if (s.at != s.end) return SOUND_NOT_OBJECT;
    if (!typed) return SOUND_TYPE;
    if (!knobbed) return SOUND_KNOBS;
    return SOUND_FINE;
}

// Every sound of every registered engine checked once (dsynth's rows are read by then): an engine with a sound the base
// cannot write writes none, with a line.
static void check_sounds(Engine* e) {
    if (e->sounds_checked) return;
    e->sounds_checked = 1;
    for (u32 i = 0; i < e->table->sounds; ++i) {
        u32 member = 0, why = sound_check(e, &e->table->sound[i], &member);
        if (why == SOUND_FINE) continue;
        e->sounds_checked = 2;
        char words[160];
        u32 at = put(words, 0, 160, "its sound '");
        at = put(words, at, 160, e->table->sound[i].name);
        at = put(words, at, 160, "' is not one the base can write: ");
        put(words, at, 160, sound_reason(why));
        op1f_log(2, LOG_FILE, 17, "engine: '%s' writes no sounds: %s", e->name, words);
        return;
    }
}

static u32 folder_path(char* out, const Engine* e, int slash) {
    u32 at = put(out, 0, PATH, SOUNDS_ROOT);
    at = put(out, at, PATH, e->name);
    if (slash) at = put(out, at, PATH, "/");
    return at;
}

// The text the base writes for one of an engine's sounds: the pack's own, or, when it has no member "op1f_engine", '{',
// that member with the engine's name, and what followed the pack's '{', made in file_text. Its size into `bytes`. The
// sound written and its record (R36) both take it from here, so that the record holds the CRC-32 of what is written.
static const char* sound_text(const Engine* e, const Op1fSound* sound, u32* bytes) {
    u32 member = 0;
    sound_check(e, sound, &member);
    const char* text = sound->text;
    u32 n = sound->bytes;
    if (!member) {                                                                  // '{' and what follows it, with the member between
        u32 open = 0;
        while (open < n && text[open] != '{') ++open;
        u32 rest = open + 1u;
        while (rest < n && (text[rest] == ' ' || text[rest] == '\t' || text[rest] == '\n' || text[rest] == '\r')) ++rest;
        u32 at = put(file_text, 0, SOUND_ROOM, "{\"op1f_engine\": \"");
        at = put(file_text, at, SOUND_ROOM, e->name);
        at = put(file_text, at, SOUND_ROOM, rest < n && text[rest] == '}' ? "\"" : "\", ");
        for (u32 k = rest; k < n && at + 1u < (u32)SOUND_ROOM; ++k) file_text[at++] = text[k];
        text = file_text;
        n = at;
    }
    *bytes = n;
    return text;
}

// One sound written into its engine's folder, its text as sound_text makes it: to the base's temporary file, then given
// its name, only when no file of that name is there. Answers 1 when it landed.
static u32 temporary_made;

static int write_sound(const Engine* e, const Op1fSound* sound, const char* path) {
    u32 bytes = 0;
    const char* text = sound_text(e, sound, &bytes);
    if (!temporary_made) temporary_made = STOCK_MAKE_FOLDERS(TEMPORARY_FOLDER) != 0 ? 1u : 0u;   // the firmware's own, there on every unit; made if not
    int handle = STOCK_OPEN(TEMPORARY, WRITE_MODE);
    if (handle < 0) return 0;
    int done = STOCK_WRITE(text, 1, bytes, handle);
    STOCK_CLOSE(handle);
    if (done != (int)bytes) return 0;
    if (STOCK_FILE_SIZE(path) >= 0) return 0;                                       // a file of that name came meanwhile: never written over
    if (!STOCK_RENAME(TEMPORARY, path)) return 0;
    return STOCK_FILE_SIZE(path) == (int)bytes;
}

static u32 sounds_next;                                // the engine whose sounds come next
static u32 room[ENGINES];                              // R6d: 0 not weighed this start, ROOM_GIVEN, ROOM_REFUSED
static u32 room_taken;                                 // the sounds given room this start: the firmware counts them from the next
static u32 sounds_written[ENGINES];                    // this start's, an engine
static u32 sound_failures[ENGINES];
static u8 settled[ENGINES];                            // base 46: 1 when nothing more of the engine's sounds is done this start, so that a frame passes it by

// R6d: the sounds of an engine's list that its folder does not hold (all of them where it has no folder).
static u32 missing_sounds(const Engine* e, int there) {
    if (!there) return e->table->sounds;
    u32 missing = 0;
    for (u32 i = 0; i < e->table->sounds; ++i) {
        char path[PATH];
        u32 at = folder_path(path, e, 1);
        at = put(path, at, PATH, e->table->sound[i].name);
        put(path, at, PATH, ".json");
        if (STOCK_FILE_SIZE(path) < 0) ++missing;
    }
    return missing;
}

// R6d: whether an engine's missing sounds may be written this start, weighed once: all of them when the unit's user
// sounds (the firmware's count, with those given room earlier this start) and these leave USER_FREE free for the
// owner's own saves, else none; a line either way (none where nothing is missing: the version is then recorded). 0
// while the count is not to be had. Base 48: while a pack holds the firmware's check before a user sound is added, the
// base no longer knows the most the unit takes: it asks that check, once the count was to be had, and its answer gives
// room to all the missing sounds (1) or to none (0), with no margin of the base's own. The check is asked once for all
// of them, at the count before the base's own sounds of this start: a pack's check that keeps a limit of its own may be
// passed by those few. The count is asked again right before the check (the disk was read since): a pack's check may
// ask the count itself, which stops the unit while the firmware counts again.
static int weigh_room(u32 k, int there) {
    Engine* e = &engines[k];
    u32 count = 0, most = 0;
    if (!user_sounds(&count, &most)) return 0;
    u32 missing = missing_sounds(e, there), held = count + room_taken;
    if (missing != 0 && check_is_a_pack_s()) {
        if (!user_sounds(&count, &most)) return 0;                                  // a count began since: a later frame
        if (STOCK_MAY_ADD() != 0) {
            room[k] = ROOM_GIVEN;
            room_taken += missing;
            op1f_log(3, LOG_FILE, 24, "engine: '%s' writes its %u sound(s): the unit holds %u user sound(s), and the check before a sound is added is a pack's, which takes more",
                     e->name, missing, held);
        } else {
            room[k] = ROOM_REFUSED;
            op1f_log(2, LOG_FILE, 25, "engine: '%s' writes no sounds: the unit holds %u user sound(s), and the check before a sound is added is a pack's, which takes no more",
                     e->name, held);
        }
        return 1;
    }
    if (missing == 0 || held + missing + (u32)USER_FREE <= most) {
        room[k] = ROOM_GIVEN;
        room_taken += missing;
        if (missing)
            op1f_log(3, LOG_FILE, 21, "engine: '%s' writes its %u sound(s): the unit holds %u user sound(s) of the %u it takes, %u stay free after them", e->name,
                     missing, held, most, most - held - missing);
    } else {
        room[k] = ROOM_REFUSED;
        op1f_log(2, LOG_FILE, 22, "engine: '%s' writes no sounds: the unit holds %u user sound(s) of the %u it takes, and its %u would leave fewer than %u free",
                 e->name, held, most, missing, (u32)USER_FREE);
    }
    return 1;
}

// R36: the record of the sounds the base wrote into an engine's folder (module/build_r36_hidden.h), made or checked for
// one engine at a time, a step a frame from sounds_frame: step 0 the record read, step 1 + i the pack's sound i held to
// its file, then the record written whole. Its text is read and made in file_text, which no other step uses meanwhile.
// A sound of the pack's has a line while its file holds the text this version writes, or still the one its line of an
// earlier version holds (a file never written over). When the record is full, a line of one of the pack's sounds takes
// the place of a sound the pack no longer holds; a line that still does not fit is dropped, and its file then counts as
// the owner's: the folder stays in the sound list.
// At a folder's first record (step 0 found no record file, or a test build's of the version alone), after the pack's
// sounds and before the write (the owner's word, 2026-12-02): the folder listed in one step, then a step for each name
// it kept, a line for a file whose text names the engine (`"op1f_engine": "<engine>"`), such as an earlier version's
// sound written by an older base before records were made; while the record has room, never in another line's place.
// Any file then in the folder that names the engine counts as the base's, one of the pack's whose text changed too. A
// record of this form adopts none, whether it reads whole or not.
enum {
    RECORD_LINE_MOST = 9 + 1 + 8 + 1 + (OP1F_RECORD_NAME - 1) + 1,  // a size of nine digits at most, the CRC, a name, two spaces, the end
    RECORD_MOST = 8 + 2 + 1 + OP1F_RECORD_LINES * RECORD_LINE_MOST, // the version's line with the form, and every other at its longest
    RECORD_TRIES = 3,
    DIR_NAME_AT = 11, ENTRY_NAME_MOST = 256, SUFFIX_BYTES = 5,      // an entry's name at +11; ".json"
    MEMBER_TEXT = 16 + NAME + 1                                     // "op1f_engine": "<engine>" and its ending zero
};
static_assert((u32)TEXT_ROOM >= (u32)RECORD_MOST + 1u, "the buffer holds a record's text and its ending zero");
static_assert((u32)OP1F_RECORD_NAME == (u32)SOUND_NAME, "a record's name holds a sound's");
struct RecordLine { u32 size, crc; char name[OP1F_RECORD_NAME]; };
static struct {
    u32 engine;                                        // the engine's number + 1 whose record is being made; 0 for none
    u32 step;
    u32 failures;                                      // the write's, a refusal while the disk mode is open not counted
    u32 count;                                         // the lines held
    u32 adopt;                                         // 1: the folder's first record, its sounds that name the engine taken
    u32 found, next;                                   // the names the listing kept in `adoptable`, the next to read
    u32 adopted;                                       // the lines of those
    RecordLine line[OP1F_RECORD_LINES];
} record;
static char adoptable[OP1F_RECORD_LINES][OP1F_RECORD_NAME];
static const char RECORD_FORM_END[] = {' ', OP1F_RECORD_FORM, '\n', 0};

static void record_path(char* out, const Engine* e) {
    u32 at = put(out, 0, PATH, OP1F_RECORD_PREFIX);
    put(out, at, PATH, e->name);
}

// zlib's CRC-32 of `n` bytes.
static u32 crc_of(const char* bytes, u32 n) { return op1f_crc32_add(0xffffffffu, (const unsigned char*)bytes, n) ^ 0xffffffffu; }

// A number in lowercase hexadecimal, `least` digits at least (the store's versions have no leading zero, a CRC eight
// digits); and in decimal, by divided().
static u32 put_hex(char* out, u32 at, u32 room, u32 v, u32 least) {
    u32 started = 0;
    for (u32 d = 8u; d-- != 0u;) {
        u32 x = (v >> (4u * d)) & 15u;
        if (x == 0 && !started && d >= least) continue;
        started = 1;
        if (at + 1u < room) out[at++] = (char)(x < 10u ? '0' + x : 'a' + x - 10u);
    }
    out[at] = 0;
    return at;
}

static u32 put_decimal(char* out, u32 at, u32 room, u32 v) {
    char digits[10];
    u32 d = 0;
    do {
        u32 q = divided(v, 10u);
        digits[d++] = (char)('0' + (v - 10u * q));
        v = q;
    } while (v != 0 && d < 10u);
    while (d != 0 && at + 1u < room) out[at++] = digits[--d];
    out[at] = 0;
    return at;
}

// A line copied field by field (the module links no runtime to copy a structure with).
static void line_copy(RecordLine* to, const RecordLine* from) {
    to->size = from->size;
    to->crc = from->crc;
    for (u32 c = 0; c < (u32)OP1F_RECORD_NAME; ++c) to->name[c] = from->name[c];
}

// The line at `i` taken out, the others kept in their order.
static void record_remove(u32 i) {
    for (; i + 1u < record.count; ++i) line_copy(&record.line[i], &record.line[i + 1u]);
    --record.count;
}

static int sound_of_pack(const Engine* e, const char* name) {
    for (u32 i = 0; i < e->table->sounds; ++i)
        if (same_text(e->table->sound[i].name, name, SOUND_NAME)) return 1;
    return 0;
}

// Room for a line of one of the pack's sounds: in a full record, the last line of a sound the pack no longer holds gives
// its place, never a line of the pack's. 1 when there is room.
static int record_room(const Engine* e) {
    if (record.count < (u32)OP1F_RECORD_LINES) return 1;
    for (u32 i = record.count; i-- != 0u;)
        if (!sound_of_pack(e, record.line[i].name)) {
            record_remove(i);
            return 1;
        }
    return 0;
}

// A record that does not read whole: taken as none, no line held.
static int record_none() {
    record.count = 0;
    return 0;
}

// The engine's record read into `record`, its first line into `version`: 1 when it reads whole, else 0 and no line held.
// A first line of the version alone (an unreleased test build's) does not read. `first` set when the folder has had no
// record: there is no file (never while the disk mode is open: sounds_frame), or a test build's; never for a record of
// this form that fails to read, so that a file added after the first record is never taken in.
static int record_read(const Engine* e, u32* version, u32* first) {
    record.count = 0;
    *first = 0;
    char path[PATH];
    record_path(path, e);
    int size = STOCK_FILE_SIZE(path);
    if (size < 0) {
        *first = 1;
        return 0;
    }
    if (size == 0 || size > (int)RECORD_MOST) return 0;
    int handle = STOCK_OPEN(path, READ_MODE);
    if (handle < 0) return 0;
    int got = STOCK_READ(file_text, 1, (u32)size, handle);
    STOCK_CLOSE(handle);
    if (got != size) return 0;
    file_text[size] = 0;                                                            // a zero inside stops every field below
    u32 at = 0, d = 0, digits = 0;
    *version = 0;
    while (digits < 8u && hex_digit(file_text[at], &d)) *version = (*version << 4) | d, ++at, ++digits;
    if (digits != 0 && file_text[at] == '\n') {                                     // the version alone: a test build's
        *first = 1;
        return 0;
    }
    if (digits == 0 || file_text[at] != ' ' || file_text[at + 1] != OP1F_RECORD_FORM || file_text[at + 2] != '\n') return 0;
    at += 3u;
    while (at < (u32)size) {
        if (record.count == (u32)OP1F_RECORD_LINES) return record_none();          // more lines than a record holds
        RecordLine* l = &record.line[record.count];
        l->size = 0;
        l->crc = 0;
        for (digits = 0; digits < 9u && file_text[at] >= '0' && file_text[at] <= '9'; ++digits, ++at) l->size = 10u * l->size + (u32)(file_text[at] - '0');
        if (digits == 0 || file_text[at] != ' ') return record_none();
        ++at;
        for (digits = 0; digits < 8u && hex_digit(file_text[at], &d); ++digits, ++at) l->crc = (l->crc << 4) | d;
        if (digits != 8u || file_text[at] != ' ') return record_none();
        ++at;
        u32 len = 0;
        while (len < (u32)OP1F_RECORD_NAME && file_text[at + len] && file_text[at + len] != '\n') ++len;
        if (len == 0 || len == (u32)OP1F_RECORD_NAME || file_text[at + len] != '\n') return record_none();
        for (u32 c = 0; c < (u32)OP1F_RECORD_NAME; ++c) l->name[c] = c < len ? file_text[at + c] : 0;
        if (!plain_name(l->name, OP1F_RECORD_NAME)) return record_none();
        at += len + 1u;
        ++record.count;
    }
    return 1;
}

// The adoption's words are set at step 0, where the record is read (one run of stores for all of them compiled to bytes
// the publication check finds in the firmware).
static void record_begin(u32 k) {
    record.engine = k + 1u;
    record.step = 0;
    record.failures = 0;
    record.count = 0;
}

static int record_has(const char* name) {
    for (u32 i = 0; i < record.count; ++i)
        if (same_text(record.line[i].name, name, OP1F_RECORD_NAME)) return 1;
    return 0;
}

// The engine's folder listed, in one step: into `adoptable`, at most OP1F_RECORD_LINES names of the sounds the walk takes
// in it (the hidden-folders unit's rule: five characters or more ending in ".json"; here ".json" in lower case, as a
// line's name is held to it there), not starting with ".", whose name without ".json" is plain and fits a line, and
// that have no line yet. The folder opened and closed in the step.
static void adopt_list(const Engine* e) {
    record.found = 0;
    record.next = 0;
    char path[PATH];
    folder_path(path, e, 0);                                                        // a folder is opened without the slash
    void* dir = STOCK_DIR_OPEN(path);
    if (dir == 0) return;
    while (record.found < (u32)OP1F_RECORD_LINES) {
        const char* entry = (const char*)STOCK_DIR_NEXT(dir);
        if (entry == 0) break;
        const char* name = entry + DIR_NAME_AT;
        u32 n = 0;
        while (n < (u32)ENTRY_NAME_MOST && name[n]) ++n;
        if (n <= (u32)SUFFIX_BYTES || n >= (u32)ENTRY_NAME_MOST || name[0] == '.') continue;
        u32 stem = n - (u32)SUFFIX_BYTES;
        if (stem >= (u32)OP1F_RECORD_NAME || !same_text(name + stem, ".json", (u32)SUFFIX_BYTES + 1u)) continue;
        char* held = adoptable[record.found];
        for (u32 c = 0; c < (u32)OP1F_RECORD_NAME; ++c) held[c] = c < stem ? name[c] : 0;
        if (!plain_name(held, OP1F_RECORD_NAME) || record_has(held)) continue;
        ++record.found;
    }
    STOCK_DIR_CLOSE(dir);
}

// Base 86 (#307): 1 when the folder (no ending slash) lists nothing but "." and "..". One it cannot open is not empty.
static int folder_empty(const char* path) {
    void* dir = STOCK_DIR_OPEN(path);
    if (dir == 0) return 0;
    int empty = 1;
    for (const char* entry; empty && (entry = (const char*)STOCK_DIR_NEXT(dir)) != 0;) {
        const char* name = entry + DIR_NAME_AT;
        if (!(name[0] == '.' && (name[1] == 0 || (name[1] == '.' && name[2] == 0)))) empty = 0;
    }
    STOCK_DIR_CLOSE(dir);
    return empty;
}

// 1 when the `n` bytes of `text` hold `"op1f_engine": "<the engine's name>"` anywhere.
static int names_engine(const Engine* e, const char* text, u32 n) {
    char member[MEMBER_TEXT];
    u32 m = put(member, 0, MEMBER_TEXT, "\"op1f_engine\": \"");
    m = put(member, m, MEMBER_TEXT, e->name);
    m = put(member, m, MEMBER_TEXT, "\"");
    for (u32 at = 0; at + m <= n; ++at) {
        u32 i = 0;
        while (i < m && text[at + i] == member[i]) ++i;
        if (i == m) return 1;
    }
    return 0;
}

// One name the listing kept, in one step: a line when its file (above 0 bytes, below SOUND_ROOM, read whole) names the
// engine. The record has room: the caller asks.
static void adopt_one(const Engine* e, const char* name) {
    if (record_has(name)) return;
    char path[PATH];
    u32 at = folder_path(path, e, 1);
    at = put(path, at, PATH, name);
    put(path, at, PATH, ".json");
    int size = STOCK_FILE_SIZE(path);
    if (size <= 0 || size >= (int)SOUND_ROOM) return;
    int handle = STOCK_OPEN(path, READ_MODE);
    if (handle < 0) return;
    int got = STOCK_READ(file_text, 1, (u32)size, handle);
    STOCK_CLOSE(handle);
    if (got != size || !names_engine(e, file_text, (u32)size)) return;
    RecordLine* l = &record.line[record.count++];
    l->size = (u32)size;
    l->crc = crc_of(file_text, (u32)size);
    for (u32 c = 0; c < (u32)OP1F_RECORD_NAME; ++c) l->name[c] = name[c];
    ++record.adopted;
}

static void record_end(u32 k) {
    settled[k] = 1;                                                                 // nothing more of this engine's sounds this start
    record.engine = 0;
}

// One step of the record being made; at most one file or folder opened. The steps write no sound and leave the store as it is.
static void record_step() {
    u32 k = record.engine - 1u;
    const Engine* e = &engines[k];
    if (record.step == 0) {
        u32 version = 0, first = 0;
        int whole = record_read(e, &version, &first);
        if (whole && version == e->version) {                                       // made at this version: nothing more this start
            record_end(k);
            return;
        }
        record.adopt = first;                                                       // no record yet, or a test build's: the folder's first record
        record.adopted = 0;
        record.next = 0;
        record.found = 0;
        record.step = 1;                                                            // every line kept: those of the pack's sounds are settled at their steps
        return;
    }
    if (record.step <= e->table->sounds) {                                          // a line where the file holds what the base wrote for the sound
        const Op1fSound* sound = &e->table->sound[record.step - 1u];
        ++record.step;
        u32 was = 0, was_size = 0, was_crc = 0;                                     // the line an earlier version left for it, taken out
        for (u32 i = record.count; i-- != 0u;)
            if (same_text(record.line[i].name, sound->name, OP1F_RECORD_NAME)) {
                was = 1;
                was_size = record.line[i].size;
                was_crc = record.line[i].crc;
                record_remove(i);
            }
        u32 n = 0;
        const char* text = sound_text(e, sound, &n);                                // its size known before the CRC is taken
        u32 crc = crc_of(text, n);
        char path[PATH];
        u32 at = folder_path(path, e, 1);
        at = put(path, at, PATH, sound->name);
        put(path, at, PATH, ".json");
        int size = STOCK_FILE_SIZE(path);
        if (size <= 0 || size >= (int)SOUND_ROOM || ((u32)size != n && (!was || (u32)size != was_size))) return;   // missing, or the size of neither
        int handle = STOCK_OPEN(path, READ_MODE);
        if (handle < 0) return;
        int got = STOCK_READ(file_text, 1, (u32)size, handle);                      // the sound's text is not needed past its CRC
        STOCK_CLOSE(handle);
        if (got != size) return;
        u32 found = crc_of(file_text, (u32)size);
        if ((u32)size != n || found != crc) {
            if (!was || (u32)size != was_size || found != was_crc) return;          // neither this version's text nor its earlier line's
            n = was_size;                                                           // an earlier version's, never written over: its line kept
            crc = was_crc;
        }
        if (!record_room(e)) return;
        RecordLine* l = &record.line[record.count++];
        l->size = n;
        l->crc = crc;
        u32 c = 0;
        for (; c + 1u < (u32)OP1F_RECORD_NAME && sound->name[c]; ++c) l->name[c] = sound->name[c];
        for (; c < (u32)OP1F_RECORD_NAME; ++c) l->name[c] = 0;
        return;
    }
    if (record.step == e->table->sounds + 1u) {                                     // the folder's first record: the folder listed, a step of its own
        record.step = e->table->sounds + 2u;
        if (record.adopt && record.count < (u32)OP1F_RECORD_LINES) {
            adopt_list(e);
            return;
        }
    }
    if (record.next < record.found && record.count < (u32)OP1F_RECORD_LINES) {      // then a name a step, while the record has room
        adopt_one(e, adoptable[record.next++]);
        return;
    }
    u32 at = put_hex(file_text, 0, RECORD_MOST + 1u, e->version, 1u);
    at = put(file_text, at, RECORD_MOST + 1u, RECORD_FORM_END);
    for (u32 i = 0; i < record.count; ++i) {
        at = put_decimal(file_text, at, RECORD_MOST + 1u, record.line[i].size);
        at = put(file_text, at, RECORD_MOST + 1u, " ");
        at = put_hex(file_text, at, RECORD_MOST + 1u, record.line[i].crc, 8u);
        at = put(file_text, at, RECORD_MOST + 1u, " ");
        at = put(file_text, at, RECORD_MOST + 1u, record.line[i].name);
        at = put(file_text, at, RECORD_MOST + 1u, "\n");
    }
    char path[PATH];
    record_path(path, e);
    int answer = op1f_folders_write_base(path, file_text, at);
    if (answer == OP1F_NOT_NOW) return;                                             // the disk mode came: again at a later frame
    if (answer < 0) {
        if (++record.failures < (u32)RECORD_TRIES) return;
        op1f_log(2, LOG_FILE, 27, "engine: '%s' keeps no record of the sounds the base wrote into synth_presets/%s this start: %s could not be written (%d)",
                 e->name, e->name, path, answer);
        record_end(k);
        return;
    }
    if (record.adopted)
        op1f_log(3, LOG_FILE, 26, "engine: '%s' recorded %u sound(s) the base wrote into synth_presets/%s, %u of them found there naming it", e->name,
                 record.count, e->name, record.adopted);
    else
        op1f_log(3, LOG_FILE, 26, "engine: '%s' recorded %u sound(s) the base wrote into synth_presets/%s", e->name, record.count, e->name);
    record_end(k);
}

// Base 86 (#307): the store's write tried three times, then no more this start, with a line, so that it holds up no other
// engine; the next start tries again. What the store could not say is not acted on:
//   - a folder the base has not made (none there, an empty one, the owner's) gets nothing before a write of the store
//     has landed in this start, its mark in it (store_first). When none lands the mark is taken back, its room given
//     back, and the engine waits for the next start: no folder of the base's without its mark, and no sound written
//     that a store which never lands would bring back at each start
//   - a folder the base made goes on without the store: its record holds the version once its sounds are there, and the
//     next start takes the version from it (version_from_record), so that a sound deleted since does not come back
enum { STORE_TRIES = 3 };
static u32 store_failures;                             // the failed tries of the write at hand; STORE_TRIES: given up for this start
static u32 store_waits, store_room;                    // the engine's number + 1 that waits for the write, 0 for none, and its room

static void store_leave(u32 k, u32 taken) {
    room_taken -= taken;
    settled[k] = 1;
}

static void store_step() {
    int answer = store_write();
    if (answer >= 0) {
        store_failures = 0;
        store_waits = 0;
        return;
    }
    if (answer == OP1F_NOT_NOW || ++store_failures < (u32)STORE_TRIES) return;      // the disk mode came: no try
    if (store_waits) {
        Kept* st = kept_of(engines[store_waits - 1u].name);
        if (st) st->made = 0;
        store_leave(store_waits - 1u, store_room);
        store_waits = 0;
    }
    op1f_log(2, LOG_FILE, 29, "engine: %s could not be written (%d): tried again at the next start, and an engine whose folder the base has not made writes no sounds until then",
             STORE_PATH, answer);
}

// Engine `k`, whose folder the base has not made and which was given the room of `taken` sounds, waits for the store.
static void store_first(u32 k, Kept* st, int ours, u32 taken) {
    if (store_failures >= (u32)STORE_TRIES) {
        store_leave(k, taken);
        return;
    }
    if (ours) st->made = 1;
    store_waits = k + 1u;
    store_room = taken;
    store_dirty = 1;
}

// A folder the base made, the store at another version and the record at the pack's: this version's sounds were all
// there once and the store could not be written then. Looked at once a start, one file read.
static void version_from_record(const Engine* e, Kept* st) {
    u32 version = 0, first = 0;
    if (!st->made || st->version == e->version || !record_read(e, &version, &first) || version != e->version) return;
    st->version = version;
    store_dirty = 1;
}

// At most one file a frame, after the first frame, never while the disk mode is open: for the next engine whose pack's
// version has not all its sounds in its folder, the folder made, or one missing sound written; R36: once they are all
// there and the base made the folder, a step of its record, the record's steps alone until it ends. The version is in the
// store once they are all there, whoever made the folder: a sound the owner deletes after that is written again only
// when the pack's version changes, never at the next start.
static void sounds_frame() {
    u32 n = op1f_engines_registered;
    if (n == 0 || RD32(DISK_OPEN) != 0) return;
    if (store_dirty && store_failures < (u32)STORE_TRIES) {
        store_step();
        return;
    }
    if (record.engine) {                                                            // R36: a record being made goes on, a step a frame
        record_step();
        return;
    }
    for (u32 tries = 0; tries < n; ++tries) {
        u32 k = sounds_next;
        sounds_next = sounds_next + 1u >= n ? 0u : sounds_next + 1u;
        Engine* e = &engines[k];
        if (settled[k]) continue;
        // Base 46: what holds for the rest of the start is marked once, so that a frame of many engines looks at each in a
        // byte: no sounds, three failures, a sound the base cannot write, no line in the store, this version's sounds all
        // written, no room this start.
        if (e->table->sounds == 0 || sound_failures[k] >= 3u || room[k] == (u32)ROOM_REFUSED) { settled[k] = 1; continue; }
        if (e->sounds_checked == 0) {                                               // base 46: one engine's sounds checked a frame
            check_sounds(e);
            Kept* line = e->sounds_checked == 1u ? kept_of(e->name) : 0;
            if (line == 0) settled[k] = 1;
            else version_from_record(e, line);
            return;
        }
        if (e->sounds_checked != 1u) { settled[k] = 1; continue; }
        Kept* st = kept_of(e->name);
        if (st == 0) { settled[k] = 1; continue; }
        if (st->version == e->version) {                                            // this version's sounds all in the folder
            if (!st->made) { settled[k] = 1; continue; }
            record_begin(k);                                                        // R36: a folder the base made: its record made or checked first
            record_step();
            return;
        }
        char folder[PATH];
        folder_path(folder, e, 0);
        int there = STOCK_IS_FOLDER(folder);
        // Base 86 (#307): a folder the base did not make (an older pack's, the owner's) stays unmarked, so never hidden
        // from the sound list, and gets only the sounds it is missing, the room weighed for those alone. One with nothing
        // in it counts as gone, the base's: looked at once, in the frame that gives the room, before the first sound. The
        // store says so before the folder is made or a sound is written.
        if (room[k] == 0) {                                                         // R6d: the room weighed first, once a start, a frame of its own
            u32 before = room_taken;
            if (weigh_room(k, there) && room[k] == (u32)ROOM_GIVEN && !st->made) store_first(k, st, !there || folder_empty(folder), room_taken - before);
            return;
        }
        if (room[k] != (u32)ROOM_GIVEN) continue;                                   // no room: nothing of this engine's this start
        if (!there) {
            if (!st->made) { settled[k] = 1; continue; }                            // taken away since the room was given: the next start's
            char made[PATH];
            folder_path(made, e, 1);
            if (!STOCK_MAKE_FOLDERS(made) || !STOCK_IS_FOLDER(folder)) {
                if (++sound_failures[k] == 3u) op1f_log(2, LOG_FILE, 18, "engine: '%s' writes no sounds: the folder %s could not be made", e->name, folder);
            }
            return;
        }
        for (u32 i = 0; i < e->table->sounds; ++i) {
            const Op1fSound* sound = &e->table->sound[i];
            char path[PATH];
            u32 at = folder_path(path, e, 1);
            at = put(path, at, PATH, sound->name);
            put(path, at, PATH, ".json");
            if (STOCK_FILE_SIZE(path) >= 0) continue;                               // there: never written over
            if (write_sound(e, sound, path)) ++sounds_written[k];
            else if (++sound_failures[k] == 3u) op1f_log(2, LOG_FILE, 18, "engine: '%s' writes no sounds: %s could not be written", e->name, path);
            return;
        }
        st->version = e->version;                                                   // every sound of this version is in the folder
        store_dirty = 1;
        op1f_log(3, LOG_FILE, 19, "engine: '%s' wrote %u sound(s) into synth_presets/%s", e->name, sounds_written[k], e->name);
        return;
    }
}
