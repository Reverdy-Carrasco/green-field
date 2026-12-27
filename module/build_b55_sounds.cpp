// Base 55: sound files, the load side (level 7, mark op1f_sounds_1). A pack asks for a sound file of one of its
// folders, user/pf/<place>/<name>.json, to be put on a synth or drum slot as the unit's own sound list puts a sound:
// the unit's own load job (the list's poster) reads it, puts it on the slot, loads its recording, and the base applies
// the slot on the key thread so that the engine and page follow on every slot, not only the one shown.
//
// Six places of the firmware (profiles/op1f-1.7.3.json, group base; the stubs in module/build_b55_sounds.s):
//   - the key loop, the last instruction before its call of the consumer of the jobs' apply flag when its queue of
//     events is empty (0x8c0b26f4, the load of the flag word's address): every wake of the key loop passes there
//     before it waits again. When that byte is set, the loop's own call before the consumer (0x8f0091d8) first, in
//     the loop's order; then ours calls the consumer, posts the queued loads, applies the slots the base listed in
//     the firmware's own bracket (the active instrument's current slot last) and asks for the screen when it applied
//     the shown slot; then the firmware's load, then its own call of the consumer (a second pass of it, as after
//     any key event).
//   - the synth and drum jobs' calls of their apply flag (0x8d4ece6c, 0x8d4ec598): the slot of a job whose path
//     begins with user/pf/ goes into the base's list, then the firmware's flag as before.
//   - the synth and drum jobs' calls of their recording load (0x8d4ecf28, 0x8d4ec522): for a job whose path begins
//     with user/pf/ and ends with .json, the recording is <the same path>.raw; every other job loads as before.
//   - the synth and drum jobs' calls that copy the recording into the slot's own file, after its load (0x8d4ecdce,
//     0x8d4ec42c; the copy 0x8d4ea984 (destination, source) reads its source first): the source of a job of ours is
//     the recording it loaded, the same <path>.raw, so that the slot keeps it through a restart; every other job
//     copies from its own source as before.
//   - the entry of the knob words' read 0x8d514790 (slot), which every synth engine page asks on the display thread
//     for the slot's eight knob words scaled by the row of the slot's type: while the screen the GUI shows is the page
//     of another engine than the slot's type (an apply wrote the type, the screen request has not landed yet), the
//     read hands back its vector as it stands, unfilled, so that a page never draws another engine's words (the
//     sampler page stops the unit on them). It closes the firmware's own gap after a pick from the list too.
//
// The voices: the list's pick (0x8c0d5e78) puts the six synth voices to rest (0x8f009260) right after its post of a
// synth sound, on the key thread, and its apply comes later with no rest; the base does the same after it posts a
// synth sound onto the slot the synth's voices play.
//
// Threads: op1f_sound_load from any of a pack's callbacks that runs on a task (frame: the display thread; input: the
// key thread; changed); the queue's few stores are made with the interrupts masked (cli/sti, as the base's other
// units), so a call on one thread cannot meet one on another half done; the key thread alone takes from it. The
// jobs run on the background worker, one at a time: it alone counts a slot flagged, the key thread alone counts it
// applied, so neither count is written by two threads. The key loop is woken with the firmware's own give of its
// semaphore (0x8c0b2530), as the jobs wake it from the background worker.
//
// Base 58 (mark op1f_sounds_2; base 55's two calls unchanged): sets and moved recordings, with no new place.
//   - A name may hold one sub folder, <sub>/<file>: sub one to sixteen of a-z 0-9 _ -, the file as before; a save
//     makes the sub folder when it is missing.
//   - op1f_sound_set_save: a kind's eight documents with the base's members, as one file shaped as the unit's own
//     slots file (the keeps unit's op1f_keeps_sound_set: that file read once). Base 79: in steps, one a frame, each
//     with one of the firmware's heavy calls (the file's bytes read, one element parsed, the write, the rename), answering 0
//     until the file has landed: a drum set in one call took up to 135 ms of a frame on an emulated unit with the unit's
//     timing. Before the rename the slots file's types are read again (as a give's): a change since the save's read
//     (a write of a slot between two steps, no hold seen) begins the save anew.
//   - op1f_sound_give: the slot's own recording file renamed into the pack's folder. Base 79: the slot's type from the
//     slots file's bytes read in that frame (once a frame a kind for all of the frame's gives) and scanned, no parse.
//   - op1f_sound_set_load: element [slot] of a set (taken at the list job's read, module/build_b55_folder.h, the slot
//     being the job's), its recording the stock-named file beside the set (synth_N.raw, drum_N.raw); with
//     OP1F_SOUND_TAKE_FILE the copy places rename that file onto the slot's own instead of copying it.
//   A rename replaces a target that is there in one step (docs/firmware-interfaces.md, rename); where it answers that
//   it was not made while both files are there, the target is removed and the rename made again: a cut between the
//   two leaves the source whole and the target gone, so the recording is still in one file.
//
// Compiled for the PC as it is, with OP1F_HOST defined, by a harness that defines the stand-ins below before it takes
// this file in (tools/tests/host/sound_files_test.cpp).

#include "build_r6e_card.h"

typedef unsigned int u32;
typedef unsigned char u8;
typedef decltype(sizeof(0)) usize;

// The firmware's std::string: 0x1c bytes; the characters inline at +4 while the capacity (+0x18) is under 16, else a
// pointer to them at +4; the size at +0x14 (read in the job's ctor 0x8d4e95f0, and at 0x8d4ece88 in the synth job).
struct FwString {
    u32 head;
    union { char inline_chars[16]; const char* pointer; } chars;
    u32 size, capacity;
};
static_assert(sizeof(FwString) == 0x1c || sizeof(void*) != 4, "the firmware's string");

typedef void (*PostFn)(u32 slot, const FwString* path);
typedef void (*StringCtorFn)(void* string, const char* text);
typedef void (*FreeFn)(void* pointer);
typedef int (*FileSizeFn)(const char* path);
typedef void (*VoidFn)();
typedef void (*SlotFn)(u32 slot);
typedef u32 (*SlotAnswerFn)(u32 slot);
typedef u32 (*TypeAnswerFn)(u32 type);
typedef void (*TwoFn)(u32 a, u32 b);
typedef void (*AddressFn)(u32 address);
typedef void (*DeltaFn)(int delta);
typedef int (*JsonWriteFn)(const FwString* path, const void* document);
typedef void (*JsonDestroyFn)(void* value);
typedef int (*RenameFn)(const char* from, const char* to);
typedef int (*RemoveFn)(const char* path);
typedef int (*MakeFoldersFn)(const char* path);
typedef void (*FileCopyFn)(const FwString* destination, const FwString* source);
typedef void (*KindFn)(u32 kind);
typedef void (*TypeFn)(u32 type);
typedef void (*IndexFn)(u32 index);

// Base 55, the save: the base's other units (module/build_r6d_cards.cpp, module/build_r6b_keeps.cpp).
extern "C" u32 op1f_cards_calling() OP1F_NAMED("op1f_cards_calling");
extern "C" int op1f_cards_slot(const Op1fCard* card) OP1F_NAMED("op1f_cards_slot");
extern "C" int op1f_keeps_sound_document(u32 host, u32 slot, void* json, char* type, u32 room) OP1F_NAMED("op1f_keeps_sound_document");
// Base 58: a kind's slots file read once: `json` (when not 0) the set to write, `types` (when not 0) the eight
// elements' types, `room` bytes each (module/build_r6b_keeps.cpp).
extern "C" int op1f_keeps_sound_set(u32 host, void* json, char* types, u32 room) OP1F_NAMED("op1f_keeps_sound_set");
// Base 58: element [slot] of a set: its type into `type` (`room` bytes); 1 an object, -1 none (module/build_r6b_keeps.cpp).
extern "C" int op1f_keeps_set_type(const char* path, u32 slot, char* type, u32 room) OP1F_NAMED("op1f_keeps_set_type");
// Base 79: op1f_keeps_sound_set in parts, with no copy: `list` made empty and the slots file's bytes read into the
// firmware string `text` (its bytes, or -1); then one element a call, parsed from its text (a firmware string) into a
// new element at the end of `list`, its type and the slot's values taken (the members put, or -1 not parsed).
extern "C" int op1f_keeps_set_text(u32 host, void* list, void* text) OP1F_NAMED("op1f_keeps_set_text");
extern "C" int op1f_keeps_set_element(u32 host, void* list, u32 index, void* element, char* type, u32 room) OP1F_NAMED("op1f_keeps_set_element");
// Base 72: the tape write's turn, at the end of every key turn (module/build_b72_tape_write.cpp).
extern "C" void op1f_tape_write_turn(void) OP1F_NAMED("op1f_tape_write_turn");
// Behind base 82: a tape asked for by a pack (module/build_b83_tape_asks.cpp), behind the write's.
extern "C" void op1f_tape_asks_turn(void) OP1F_NAMED("op1f_tape_asks_turn");
// Base 84: a tape whose map the disk had no room for, saved again (module/build_b84_map_whole.cpp), behind it.
extern "C" void op1f_map_turn(void) OP1F_NAMED("op1f_map_turn");
extern "C" void op1f_tape_controls_turn(void) OP1F_NAMED("op1f_tape_controls_turn");     // Base 87: the tape's controls for a pack (module/build_b87_tape_controls.cpp)

#ifdef OP1F_HOST
// The harness's: STOCK_LOG, STOCK_POST_SYNTH, STOCK_POST_DRUM, STOCK_STRING_CTOR, STOCK_FREE, STOCK_FILE_SIZE,
// STOCK_CONSUMER, STOCK_FLAG_SYNTH, STOCK_FLAG_DRUM, STOCK_WAKE, STOCK_SCREEN, the bracket's STOCK_APPLY_BEGIN,
// STOCK_APPLY_STATE, STOCK_APPLY_MODE, STOCK_SYNTH_VOICES, STOCK_SYNTH_RECORD_APPLY, STOCK_SYNTH_VOICES_MOVE,
// STOCK_SYNTH_VOICES_DONE, STOCK_DRUM_RECORD_APPLY, STOCK_DRUM_DONE, STOCK_APPLY_END, the apply's STOCK_SYNTH_LFO_CLEAR,
// STOCK_DRUM_LFO_CLEAR, STOCK_SYNTH_LFO_SET, STOCK_DRUM_LFO_SET, STOCK_SYNTH_ENGINE_SET, STOCK_DRUM_ENGINE_SET, STOCK_VOICES_REST,
// STOCK_SCREEN_OF_TYPE, the save's STOCK_JSON_WRITE to STOCK_FILE_COPY, CYCLES_NOW, SLOW_NOW, RD32, RD8, MASK_OFF, MASK_ON,
// BARRIER, op1f_path.
#else
extern "C" void op1f_log(int level, const char* file, int line, const char* format, ...) asm("op1f_log");
#define STOCK_LOG op1f_log
#define STOCK_POST_SYNTH ((PostFn)0x8d4eb200u)                 // the synth list's poster (slot, path): the job copies the path
#define STOCK_POST_DRUM ((PostFn)0x8d4eb0c8u)                  // the drum list's
#define STOCK_STRING_CTOR ((StringCtorFn)0x8c03e434u)          // a string made from a C text, as the loader makes one
#define STOCK_FREE ((FreeFn)0x8d4e63ccu)
#define STOCK_FILE_SIZE ((FileSizeFn)0x8c051f9cu)              // -1 when there is no file
#define STOCK_CONSUMER ((VoidFn)0x8c0b1ef8u)                   // the key loop's consumer of the jobs' apply flag
#define STOCK_FLAG_SYNTH ((SlotFn)0x8c0b1e4cu)                 // [0x8497c7ec] = slot, B[0x8400dbcc] = 1
#define STOCK_FLAG_DRUM ((SlotFn)0x8c0b1e30u)                  // [0x8497c7ec] = slot, B[0x8400dbcd] = 1
#define STOCK_WAKE ((VoidFn)0x8c0b2530u)                       // the give of the key loop's semaphore [0x8497c7e8]
#define STOCK_SCREEN ((VoidFn)0x8c0b2554u)                     // the key loop's screen request, after a key event
// The consumer's bracket of an apply (0x8c0b1fb4-0x8c0b2002 drum, 0x8c0b202c-0x8c0b20a6 synth).
#define STOCK_APPLY_BEGIN ((VoidFn)0x8d504148u)                // B[0x11902dfc] = 1
#define STOCK_APPLY_STATE ((TwoFn)0x8fca81f0u)                 // (0, 2)
#define STOCK_APPLY_MODE ((SlotFn)0x8fc97720u)                 // (1) before, (0) after
#define STOCK_SYNTH_VOICES ((SlotAnswerFn)0x8f0070a4u)         // (slot), before and after the record's apply
#define STOCK_SYNTH_RECORD_APPLY ((AddressFn)0x8d4f7334u)      // (0x080235dc + 0x34 slot)
#define STOCK_SYNTH_VOICES_MOVE ((DeltaFn)0x8f0090ccu)         // (after - before)
#define STOCK_SYNTH_VOICES_DONE ((VoidFn)0x8f008950u)
#define STOCK_DRUM_RECORD_APPLY ((AddressFn)0x8d4f5608u)       // (0x0802377c + 0x34 slot)
#define STOCK_DRUM_DONE ((VoidFn)0x8f0082dcu)
#define STOCK_APPLY_END ((VoidFn)0x8d504134u)                  // B[0x11902dfc] = 0
#define STOCK_VOICES_REST ((VoidFn)0x8f009260u)                // the six synth voices' envelopes to rest (the pick's)
#define STOCK_SCREEN_OF_TYPE ((TypeAnswerFn)0x8fc274acu)       // a synth type's engine page (the screen picker's map)
// What a sound's apply makes of the objects the audio plays, each called from one place of the apply, whose call is
// ours (the base table; see build_passed): the effect member's clear of the effect pointer of index 0 (0x8d4f6372
// synth, 0x8d4f4e42 drum), the LFO member's clear of its instrument's LFO pointers (0x8d4f64d6, 0x8d4f4fa6) and its
// build of them (0x8d4f65d8, 0x8d4f50a8), and the engine's build at the record's end (0x8f008ca4, 0x8f008d6c).
#define STOCK_EFFECT_CLEAR ((IndexFn)0x8f008dbcu)              // (0): the effect pointer of index 0 to 0
#define STOCK_SYNTH_LFO_CLEAR ((VoidFn)0x8f008e94u)            // the synth's lane and six voice LFO pointers to 0
#define STOCK_DRUM_LFO_CLEAR ((VoidFn)0x8f008ebcu)             // the drum's lane and eight
#define STOCK_SYNTH_LFO_SET ((KindFn)0x8f008ea8u)              // (LFO kind): the synth's lane and six voice LFOs
#define STOCK_DRUM_LFO_SET ((KindFn)0x8f008ed0u)               // (LFO kind): the drum's lane and eight voice LFOs
#define STOCK_SYNTH_ENGINE_SET ((TypeFn)0x8d505344u)           // (engine type): the synth's engine objects, its built slot
#define STOCK_DRUM_ENGINE_SET ((TypeFn)0x8d505368u)            // (engine type): the drum's, its built slot
// The save (base 55).
#define STOCK_JSON_WRITE ((JsonWriteFn)0x8c053168u)            // a document written to a file (the firmware's string of its path)
#define STOCK_JSON_DESTROY ((JsonDestroyFn)0x8c0844e0u)
#define STOCK_RENAME ((RenameFn)0x8c051f88u)                   // 1 when it was made
#define STOCK_FILE_REMOVE ((RemoveFn)0x8fcbefb4u)
#define STOCK_MAKE_FOLDERS ((MakeFoldersFn)0x8c05206cu)
#define STOCK_FILE_COPY ((FileCopyFn)0x8d4ea984u)              // the jobs' copy (destination, source): opens the source first
#define RD32(a) (*(volatile u32*)(a))
#define RD8(a) (*(volatile u8*)(a))
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#define BARRIER() asm volatile("" : : : "memory")
#define CYCLES_NOW() cycles_now()
static inline u32 cycles_now() {
    u32 c;
    asm volatile("%0 = CYCLES;" : "=d"(c) : : "memory");
    return c;
}
// The core's cycle counter, its 64 bits in units of 2^24 cycles (41.9 ms at 400 MHz), as the door unit reads it
// (module/build_r4c_door.cpp, slow_clock): CYCLES alone wraps in 10.7 s, too soon for a wait of three seconds. Its two
// halves read with the interrupts masked, so that no other thread's turn comes between them.
#define SLOW_NOW() slow_now()
static inline u32 slow_now() {
    u32 low, high, mask;
    MASK_OFF(mask);
    asm volatile("%0 = CYCLES; %1 = CYCLES2;" : "=d"(low), "=d"(high) : : "memory");
    MASK_ON(mask);
    return high << 8 | low >> 24;
}
#endif

static const char LOG_FILE[] = "op1f/build_b55_sounds.cpp";

static const u32 DISK_OPEN = 0x84d25bccu;              // not 0 while the disk mode is open
static const u32 FLAG_SYNTH = 0x8400dbccu, FLAG_DRUM = 0x8400dbcdu, FLAG_SLOT = 0x8497c7ecu;
static const u32 ACTIVE_A = 0x11902da4u, ACTIVE_B = 0x84d21088u;   // 0 synth, 1 drum: the consumer asks both
static const u32 LIVE_SYNTH = 0x84a01524u, LIVE_DRUM = 0x84a01528u;   // the slot the voices play (0x8d504238, 0x8d504224)
static const u32 SHOWN_SYNTH = 0x11904704u, SHOWN_DRUM = 0x11904708u;
static const u32 RECORDS_SYNTH = 0x080235dcu, RECORDS_DRUM = 0x0802377cu, RECORD_BYTES = 0x34u;
static const u32 JOB_PATH_ROOM = 0x20u, JOB_PATH_CHARS = 0xcu, JOB_PATH_SIZE = 0x1cu;   // the job's string at +8
// The knob words' read (0x8d514790) and the screen picker's map of a synth type to its page (0x8fc274ac).
static const u32 SCREEN_UP = 0x848d2540u;              // the screen the GUI shows (its own loop's checks read it)
static const u32 TYPES_SYNTH = 0x11904714u;            // a synth slot's engine type: the read scales by it, the apply writes it
static const u32 SCREEN_CASES = 0x848d2968u;           // the map's cases, one a type below 16
static const u32 NO_SCREEN = 0x8fc274c8u;              // the map's case of a type with no page (it logs, answers another screen)
static const u32 KNOBS_MADE = 0x84ab3d98u;             // not 0 once the read's static vector is made (its first call makes it)
static const u32 KNOBS = 0x849c14d0u;                  // the read's static vector, which it fills and hands back

// The save: a byte set while a list job is busy (0x08022ffc; not enough alone, see jobs_busy), and the slots' recording
// bytes (set while a slot's recording is not yet written to its file: synth slot s at +0xe+s, drum slot s at +6+s).
static const u32 JOBS_BUSY = 0x08022ffcu;
static const u32 RECORDING = 0x08023214u, RECORDING_DRUM = 6u, RECORDING_SYNTH = 0xeu;
static const u32 JOB_SLOT = 4u;                         // the job's slot (the word its flag call is handed)
static const u32 LOST_TICKS = 72u;                      // three seconds (and 0.02) of the slow clock: a wait given up
static const u32 IDLE_TICKS = 2u;                       // the background worker seen with no job at every frame this long
// The background worker (read in its loop 0x8d4eadbc): the word of the job it runs (0 between jobs), and its ring of
// the jobs posted, 128 pointers, the index of the next to run at +0x200, of the next free at +0x204. A job's first
// word is its table. SLOT_WRITE_JOB is the table of the job that writes a slot's element into the slots file, its
// kind byte at +4 (0 synth, 1 drum), its slot at +8 (read in its poster 0x8d4eb488).
static const u32 JOB_RUNNING = 0x08022788u;
static const u32 JOB_RING = 0x08023000u, RING_NEXT = 0x200u, RING_FREE = 0x204u, RING = 128u;
static const u32 SLOT_WRITE_JOB = 0x8401e940u;
// The list jobs' tables (read in the synth list's poster 0x8d4eb200, which makes its job with 0x8d4e95f0, and the drum
// list's 0x8d4eb0c8 with 0x8d4e935e), the slot at +4 (JOB_SLOT). Such a job may flag its apply before it has read or
// written a recording file (read in the jobs, 0x8d4ecb04 synth, 0x8d4ec194 drum), so the save waits while any runs or
// waits.
static const u32 LIST_JOB_SYNTH = 0x8401e88cu, LIST_JOB_DRUM = 0x8401e760u;
static const u32 LIST_CLEAR = 2u;                       // frames in a row that found no list job of a slot: then clear
static const char SAVE_TEMPORARY_JSON[] = "tmp/op1f_sound.json";
static const char SAVE_TEMPORARY_RAW[] = "tmp/op1f_sound.raw";
// Base 58: the byte set when a list job is stopped: a take then leaves the pack's file.
static const u32 JOB_STOPPED = 0x8f002f98u;

// PATH: user/pf/, a place of fifteen, a sub folder of sixteen, a name of thirty-four, .json, the slashes and the end.
enum { SYNTH = 0, DRUM = 1, SLOTS = 8, QUEUE = 16, PATH = 96, NAME_MOST = 34, SUB_MOST = 16, LINES_SAID = 48, TYPES = 16, TYPE_ROOM = 16 };

// What the base knows of a slot's recording: the pack's file a job it posted copied it from, and that file's size.
// Written by the background worker (the copy and flag places) and the display thread (the frame's look, the save),
// each inside a mask.
struct Known { u32 valid; const void* job; int size; char path[PATH]; };

struct Request { u32 kind, slot, flags; char path[PATH]; };

// Base 58: what the base last posted on a slot (the key thread writes it before the post, inside a mask), so that a set's
// job takes the flags it was posted with: the path and OP1F_SOUND_TAKE_FILE.
struct Mark { u32 valid, flags; char path[PATH]; };

// Base 79: a set save under way, keyed by its card, folder, path and kind: its step (SET_NONE: none), the frame of its
// last call; the list it writes (a JSON value of the firmware's, sixteen bytes), the slots file's text (a firmware
// string) and the scan's place in it, the elements parsed, the members put; the cycles of the read, of the costliest
// element, of the write and of the end; the eight types of the text it read (types_scan), for the end's comparison.
struct SetSave {
    u32 step, kind, folder, last;
    const Op1fCard* card;
    char path[PATH];
    u32 document[4];
    u32 text[7];
    u32 at, elements;
    int members;
    u32 took[4];
    char types[SLOTS][TYPE_ROOM];
};

static struct {
    Request queue[QUEUE];
    volatile u32 in, out;                       // in: written with the interrupts masked; out: the key thread's
    volatile u32 flagged[2][SLOTS];             // the background worker's: a job of ours flagged the slot
    u32 applied[2][SLOTS];                      // the key thread's: the count of flags it has applied
    u32 lines;
    char raw[2][PATH];                          // the background worker's: the recording's path a job loads
    FwString raw_string[2];
    u32 screen_of[TYPES];                       // the display thread's: each type's engine page, 0 for none
    u32 screens_known;
    volatile u32 pages_kept;                    // the display thread's: reads handed back unfilled
    u32 pages_said;                             // the key thread's: of them, the count said on the log
    // The key thread's batch, said in one line: the loads posted and the jobs' flags applied since the last line, the
    // slots of each (a bit a slot, synth and drum), the screen requests made.
    u32 batch_open, batch_posted, batch_applied, batch_screens, batch_stopped;
    u32 batch_posted_slots[2], batch_applied_slots[2], batch_stopped_slots[2];
    // The save: the key thread's posts a slot and the slow clock at the last; what is known of each recording.
    volatile u32 posted[2][SLOTS], posted_at[2][SLOTS];
    Known known[2][SLOTS];
    u32 temporary_made, saves;
    // A post whose job never flagged (stopped or dropped for a newer job of the same slot, or its file not read): the
    // key thread's count of them a slot, given up once nothing of ours moved for LOST_TICKS with the worker idle; the
    // slow clock at the last post (key thread) and at the last flag of a job of ours (background worker).
    volatile u32 gone[2][SLOTS];
    volatile u32 post_last, flag_last;
    // The display thread's, once a frame: the worker idle (no job running) since, and the busy byte set with the worker
    // idle since; the wake given for a stall (its stamp); the busy byte's and the slots file's lines said.
    volatile u32 idle, idle_since, busy_idle, busy_since, stall_woken;
    u32 busy_said, document_said;
    // The display thread's, once a frame: the frames in a row (up to LIST_CLEAR) that found no list job of the slot
    // running or waiting; the line of a recording missing said.
    u32 list_clear[2][SLOTS];
    u32 recording_said;
    // The display thread's: a save copied a recording in this frame (cleared by the frame's call, op1f_sounds_frame).
    u32 copied_this_frame;
    // Base 58. The key thread's marks of its last post a slot; the background worker's binding of the set job it runs
    // (set at the job's read, read at its recording's load and copy); the takes made and the ones that fell back to the
    // job's copy (the worker's counts), said by the display thread; the types of a kind's eight slots read this frame
    // (for the gives, cleared by the frame's call; base 79: 1 read, 2 the read gave none).
    Mark mark[2][SLOTS];
    const void* volatile set_job[2];
    u32 set_slot[2], set_take[2];
    volatile u32 taken, take_failed, take_missing, take_kept;
    u32 taken_said, take_failed_said, take_missing_said, take_kept_said;
    u32 types_known[2];
    char types[2][SLOTS][TYPE_ROOM];
    u32 sets_saved, given;
    // The display thread's: a take moved a slot's own recording beside its set in this frame (cleared by the frame's call).
    u32 moved_this_frame;
    // For op1f_sound_busy: a count a slot raised at each post of ours (key thread), each flag of a job of ours and each
    // pass of a job of ours at the copy place (background worker); the display thread's count, a slot, of the frames in
    // a row since that count last moved with no list job of the slot seen (up to LIST_CLEAR), and the count it last saw.
    volatile u32 touched[2][SLOTS];
    u32 touched_seen[2][SLOTS], calm[2][SLOTS];
    // The key thread's: listed slots left for a later turn while the unit goes to another instrument or slot (settled);
    // the display thread wakes the key loop for them at its next frame.
    volatile u32 held_back;
    // Base 79, the display thread's: the frames, counted by the frame's call; the set save under way (op1f_sound_set_save,
    // one step a frame) and the frame + 1 of the last step of any; the set saves dropped since the start; the set's
    // temporary file left by a drop while the disk mode was open, for the first frame outside it.
    u32 frame;
    SetSave set;
    u32 set_stepped, sets_dropped, set_left;
    // Base 79, the display thread's: the gives' reads of the slots files for the types since the start, the last one's cycles.
    u32 types_reads, types_took;
} sounds;

extern "C" const unsigned op1f_sounds_1 = 1;
extern "C" const unsigned op1f_sounds_2 = 1;

static int may_say() {
    if (sounds.lines >= (u32)LINES_SAID) return 0;
    ++sounds.lines;
    return 1;
}

// A sound's file name: one to thirty-four plain characters (with .json the folders' thirty-nine), no slash, not
// beginning with a dot (module/build_r2_folders.cpp, file_name); `end` the character that ends it.
static int file_part(const char* name, char end) {
    if (name == 0 || name[0] == 0 || name[0] == '.') return 0;
    u32 n = 0;
    for (; name[n] && name[n] != end; ++n) {
        if (n == (u32)NAME_MOST) return 0;
        if ((u8)name[n] < 0x20 || (u8)name[n] > 0x7e || name[n] == '/') return 0;
    }
    return 1;
}

// A name, base 58: <file>, or <sub>/<file> with one sub folder of one to sixteen of a-z 0-9 _ - (so never . or ..).
// Answers the length of the sub folder (0 for none), or -1 for a name refused.
static int sound_name(const char* name) {
    if (name == 0) return -1;
    u32 slash = 0;
    while (name[slash] && name[slash] != '/') ++slash;
    if (!name[slash]) return file_part(name, 0) ? 0 : -1;
    if (slash == 0 || slash > (u32)SUB_MOST) return -1;
    for (u32 i = 0; i < slash; ++i) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return -1;
    }
    return file_part(name + slash + 1, 0) ? (int)slash : -1;    // a second slash is refused by the file's part
}

// The path of a name of the card's folder with its ending (.json, .raw): user/pf/<place>/[<sub>/]<file><ending>. Answers
// its length, or below 0: OP1F_BAD_NAME, OP1F_NO_FOLDER, OP1F_TOO_LARGE.
static int sound_path(const Op1fCard* card, unsigned folder, const char* name, const char* ending, char* out) {
    int sub = sound_name(name);
    if (sub < 0) return OP1F_BAD_NAME;
    char part[NAME_MOST + 6];
    const char* file = sub ? name + sub + 1 : name;
    u32 n = 0;
    for (; file[n]; ++n) part[n] = file[n];
    for (u32 i = 0; ending[i]; ++i) part[n++] = ending[i];
    part[n] = 0;
    if (!sub) return op1f_path(card, folder, part, out, (unsigned)PATH);
    char sub_name[SUB_MOST + 1];
    for (u32 i = 0; i < (u32)sub; ++i) sub_name[i] = name[i];
    sub_name[sub] = 0;
    int got = op1f_path(card, folder, sub_name, out, (unsigned)PATH);
    if (got < 0) return got;
    if ((u32)got + 1u + n + 1u > (u32)PATH) return OP1F_TOO_LARGE;
    out[got++] = '/';
    for (u32 i = 0; i <= n; ++i) out[got + (int)i] = part[i];
    return got + (int)n;
}

// The sub folder of a path made when the name has one (a save's): the path up to its last slash, the slash kept.
static void sub_folder_make(const char* name, const char* path) {
    if (sound_name(name) <= 0) return;
    char folder[PATH];
    u32 last = 0, n = 0;
    for (; path[n] && n < (u32)PATH - 1u; ++n) {
        folder[n] = path[n];
        if (path[n] == '/') last = n;
    }
    folder[last + 1] = 0;
    STOCK_MAKE_FOLDERS(folder);
}

// The stock-named recording beside a set: <the set's folder>/synth_N.raw or drum_N.raw. Answers its length.
static u32 set_raw_text(const char* set_path, u32 kind, u32 slot, char* out) {
    u32 folder = 0, n = 0;
    for (; set_path[n] && n < (u32)PATH; ++n)
        if (set_path[n] == '/') folder = n + 1;
    u32 at = 0;
    for (; at < folder && at < (u32)PATH - 12u; ++at) out[at] = set_path[at];
    const char* word = kind == (u32)DRUM ? "drum_" : "synth_";
    for (u32 i = 0; word[i]; ++i) out[at++] = word[i];
    out[at++] = (char)('0' + (slot & (u32)(SLOTS - 1)));
    const char* tail = ".raw";
    for (u32 i = 0; i < 5u; ++i) out[at + i] = tail[i];
    return at + 4;
}

// The slot's own recording file, user/audio/synth/synth_N.raw or user/audio/drum/drum_N.raw. Answers its length.
static u32 slot_raw_text(u32 kind, u32 slot, char* out) {
    const char* head = kind == (u32)DRUM ? "user/audio/drum/drum_" : "user/audio/synth/synth_";
    u32 at = 0;
    for (; head[at]; ++at) out[at] = head[at];
    out[at++] = (char)('0' + (slot & (u32)(SLOTS - 1)));
    const char* tail = ".raw";
    for (u32 i = 0; i < 5u; ++i) out[at + i] = tail[i];
    return at + 4;
}

// A load queued (op1f_sound_load, op1f_sound_set_load): `flags` the request's (OP1F_SOUND_TAKE_FILE).
static int queue_load(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot, u32 flags) {
    if (kind != (unsigned)OP1F_KEEP_SYNTH && kind != (unsigned)OP1F_KEEP_DRUM) return OP1F_BAD_VALUE;
    if (slot >= (unsigned)SLOTS) return OP1F_BAD_VALUE;
    char path[PATH];
    int got = sound_path(card, folder, name, ".json", path);
    if (got < 0) return got;                                     // OP1F_NO_FOLDER, OP1F_BAD_NAME, OP1F_TOO_LARGE
    if (RD32(DISK_OPEN)) return 0;
    if (STOCK_FILE_SIZE(path) < 0) return OP1F_NO_FILE;
    u32 k = kind == (unsigned)OP1F_KEEP_DRUM ? (u32)DRUM : (u32)SYNTH;
    u32 mask;
    MASK_OFF(mask);
    u32 at = sounds.in;
    if (at - sounds.out >= (u32)QUEUE) {
        MASK_ON(mask);
        return 0;
    }
    // A take: not while a load of the slot waits in the queue, looked at in the same mask as the queue's own store, so
    // that two takes of one slot from two threads cannot both be queued.
    if (flags & (u32)OP1F_SOUND_TAKE_FILE)
        for (u32 q = sounds.out; q != at; ++q) {
            const Request* o = &sounds.queue[q & (u32)(QUEUE - 1)];
            if (o->kind == k && o->slot == slot) {
                MASK_ON(mask);
                return 0;
            }
        }
    Request* r = &sounds.queue[at & (u32)(QUEUE - 1)];
    r->kind = k;
    r->slot = slot;
    r->flags = flags;
    for (u32 i = 0; i <= (u32)got; ++i) r->path[i] = path[i];
    BARRIER();
    sounds.in = at + 1;
    MASK_ON(mask);
    STOCK_WAKE();
    return 1;
}

extern "C" int op1f_sound_load(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot) {
    return queue_load(card, folder, name, kind, slot, 0);
}

// The batch's slots in words: "synth 2 5, drum 1", or "none".
static const char* slots_text(char* out, const u32* slots) {
    u32 at = 0;
    for (u32 kind = 0; kind < 2u; ++kind) {
        if (!slots[kind]) continue;
        const char* word = kind == (u32)DRUM ? "drum" : "synth";
        if (at) { out[at++] = ','; out[at++] = ' '; }
        for (u32 i = 0; word[i]; ++i) out[at++] = word[i];
        for (u32 slot = 0; slot < (u32)SLOTS; ++slot)
            if (slots[kind] & (1u << slot)) { out[at++] = ' '; out[at++] = (char)('0' + slot); }
    }
    if (!at) { const char* none = "none"; for (; none[at]; ++at) out[at] = none[at]; }
    out[at] = 0;
    return out;
}

enum { SLOTS_TEXT = 48 };                       // "synth 0 1 2 3 4 5 6 7, drum 0 1 2 3 4 5 6 7" and its end

// The batch said in one line, and closed.
static void batch_say() {
    if (!sounds.batch_open) return;
    sounds.batch_open = 0;
    if (!may_say()) return;
    char posted[SLOTS_TEXT], applied[SLOTS_TEXT], stopped[SLOTS_TEXT];
    if (sounds.batch_stopped)
        STOCK_LOG(3, LOG_FILE, 1, "sounds: %u posted (%s), %u applied (%s), %u stopped (%s), the screen asked: %u", sounds.batch_posted,
                  slots_text(posted, sounds.batch_posted_slots), sounds.batch_applied, slots_text(applied, sounds.batch_applied_slots),
                  sounds.batch_stopped, slots_text(stopped, sounds.batch_stopped_slots), sounds.batch_screens);
    else
        STOCK_LOG(3, LOG_FILE, 1, "sounds: %u posted (%s), %u applied (%s), the screen asked: %u", sounds.batch_posted,
                  slots_text(posted, sounds.batch_posted_slots), sounds.batch_applied, slots_text(applied, sounds.batch_applied_slots),
                  sounds.batch_screens);
}

static void batch_begin() {
    if (sounds.batch_open) return;
    sounds.batch_open = 1;
    sounds.batch_posted = sounds.batch_applied = sounds.batch_screens = sounds.batch_stopped = 0;
    sounds.batch_posted_slots[0] = sounds.batch_posted_slots[1] = 0;
    sounds.batch_applied_slots[0] = sounds.batch_applied_slots[1] = 0;
    sounds.batch_stopped_slots[0] = sounds.batch_stopped_slots[1] = 0;
}

// A slot's flags applied: `jobs` jobs of ours, by the base or by the firmware's consumer.
static void batch_took(u32 kind, u32 slot, u32 jobs) {
    batch_begin();
    sounds.batch_applied += jobs;
    sounds.batch_applied_slots[kind] |= 1u << slot;
}

// The queued loads posted, oldest first, on the key thread; none while the disk mode is open (they wait). A batch
// holds sixteen posts at most: the seventeenth says it first, so that a job that never flags (a file it could not
// read) cannot hold the line back for good once more loads come.
static void post_queued() {
    while (sounds.out != sounds.in && !RD32(DISK_OPEN)) {
        if (sounds.batch_open && sounds.batch_posted >= (u32)QUEUE) batch_say();
        batch_begin();
        Request* r = &sounds.queue[sounds.out & (u32)(QUEUE - 1)];
        {                                                         // base 58: the mark before the post, so its job finds it
            u32 mask;
            MASK_OFF(mask);
            Mark* m = &sounds.mark[r->kind == (u32)DRUM ? DRUM : SYNTH][r->slot & (u32)(SLOTS - 1)];
            m->flags = r->flags;
            for (u32 i = 0; i < (u32)PATH; ++i) {
                m->path[i] = r->path[i];
                if (!r->path[i]) break;
            }
            m->valid = 1;
            MASK_ON(mask);
        }
        u32 text[7];
        for (u32 i = 0; i < 7u; ++i) text[i] = 0;
        STOCK_STRING_CTOR(text, r->path);
        if (r->kind == (u32)DRUM) STOCK_POST_DRUM(r->slot, (const FwString*)text);
        else STOCK_POST_SYNTH(r->slot, (const FwString*)text);
        if (text[6] >= 16u && text[1]) STOCK_FREE((void*)(usize)text[1]);   // the text was on the heap; the job keeps its copy
        if (r->kind == (u32)SYNTH && r->slot == RD32(LIVE_SYNTH)) STOCK_VOICES_REST();   // as the pick, after its post
        sounds.batch_posted = sounds.batch_posted + 1;
        sounds.batch_posted_slots[r->kind == (u32)DRUM ? DRUM : SYNTH] |= 1u << (r->slot & (u32)(SLOTS - 1));
        u32 pk = r->kind == (u32)DRUM ? (u32)DRUM : (u32)SYNTH, ps = r->slot & (u32)(SLOTS - 1);
        sounds.posted_at[pk][ps] = sounds.post_last = SLOW_NOW();
        BARRIER();
        sounds.posted[pk][ps] = sounds.posted[pk][ps] + 1;           // the save reads it: a load between post and apply
        sounds.touched[pk][ps] = sounds.touched[pk][ps] + 1;
        BARRIER();
        sounds.out = sounds.out + 1;
    }
}

// A job's path, the characters of its string at +8.
static const char* job_path(const void* job) {
    const u8* j = (const u8*)job;
    u32 room = *(const u32*)(j + JOB_PATH_ROOM);
    return room >= 16u ? *(const char* const*)(j + JOB_PATH_CHARS) : (const char*)(j + JOB_PATH_CHARS);
}

static int ours(const void* job) {
    if (job == 0) return 0;
    const char* p = job_path(job);
    const char* mine = "user/pf/";
    for (u32 i = 0; mine[i]; ++i)
        if (p == 0 || p[i] != mine[i]) return 0;
    return 1;
}

// What is known of a slot's recording forgotten (inside a mask).
static void forget(u32 kind, u32 slot) {
    u32 mask;
    MASK_OFF(mask);
    sounds.known[kind][slot].valid = 0;
    sounds.known[kind][slot].job = 0;
    MASK_ON(mask);
}

static void flagged(u32 kind, u32 slot, const void* job) {
    if (slot < (u32)SLOTS) {                    // every job: one that did not copy the recording the base knows forgets it
        u32 mask;
        MASK_OFF(mask);
        Known* k = &sounds.known[kind][slot];
        if (k->job != job || job == 0) k->valid = 0;
        k->job = 0;
        MASK_ON(mask);
    }
    if (slot < (u32)SLOTS && ours(job)) {
        sounds.flag_last = SLOW_NOW();
        sounds.flagged[kind][slot] = sounds.flagged[kind][slot] + 1;   // before the firmware's flag: see the key turn
        sounds.touched[kind][slot] = sounds.touched[kind][slot] + 1;
        BARRIER();
    }
}

// The jobs' flags (the background worker): the slot of a job of ours listed, then the firmware's flag as it was.
extern "C" void op1f_sounds_flag_synth(u32 slot, const void* job) OP1F_NAMED("op1f_sounds_flag_synth");
extern "C" void op1f_sounds_flag_synth(u32 slot, const void* job) {
    flagged(SYNTH, slot, job);
    STOCK_FLAG_SYNTH(slot);
}

extern "C" void op1f_sounds_flag_drum(u32 slot, const void* job) OP1F_NAMED("op1f_sounds_flag_drum");
extern "C" void op1f_sounds_flag_drum(u32 slot, const void* job) {
    flagged(DRUM, slot, job);
    STOCK_FLAG_DRUM(slot);
}

// The jobs' recording loads, and their copies of it into the slot's file after (the background worker): the path to
// load or copy from. For a job of ours whose path ends with .json, the same path ending with .raw, so that each sound
// file's recording sits beside it; else the job's own. The copy asks again after the load and gets the same text; it
// reads the string and never frees it.
// Base 58: a job the base bound as a set's at its read (op1f_sounds_set_read) loads the stock-named recording beside the
// set, <the set's folder>/synth_N.raw or drum_N.raw, N its slot.
static const FwString* raw_path(u32 kind, const void* job, const FwString* stock) {
    if (!ours(job)) return stock;
    const char* p = job_path(job);
    u32 n = 0;
    while (p[n] && n < (u32)PATH) ++n;
    if (n >= (u32)PATH || n < 6u || p[n - 5] != '.' || p[n - 4] != 'j' || p[n - 3] != 's' || p[n - 2] != 'o' || p[n - 1] != 'n') return stock;
    char* out = sounds.raw[kind];
    u32 at = 0;
    if (job == sounds.set_job[kind]) {
        at = set_raw_text(p, kind, sounds.set_slot[kind], out);
        // A take's recording not beside the set when the job loads it (the slot's own was removed at the job's start):
        // the read fails and the job goes on with no recording and no copy; at the copy place, copy_source's guard.
        if (sounds.set_take[kind] && STOCK_FILE_SIZE(out) < 0) sounds.take_missing = sounds.take_missing + 1;
    } else {
        for (; at < n - 5; ++at) out[at] = p[at];
        const char* tail = ".raw";
        for (u32 i = 0; i < 5u; ++i) out[at + i] = tail[i];
        at += 4;
    }
    FwString* s = &sounds.raw_string[kind];
    s->head = 0;
    s->chars.pointer = out;                    // the pointer form, which a capacity of sixteen or more names
    s->size = at;
    s->capacity = (u32)PATH - 1;               // the room of sounds.raw: a short path (user/pf/p/n.raw) read as a pointer too
    return s;
}

// Base 58: at a list job's read (the background worker, from the keeps unit through module/build_b55_folder.h), `set`
// whether the file it read is a list, a set. For a set: the job is the background worker's job (JOB_RUNNING), a list job
// of that kind whose path is `path`, of a pack's folder; it is bound as a set's (its recording's load and copy) with the
// flags of the base's last post of its slot when that post was of the same path; answers its slot. Else -1, and no job
// is bound: every read of a list job unbinds the one before.
extern "C" int op1f_sounds_set_read(u32 host, const char* path, int set) OP1F_NAMED("op1f_sounds_set_read");
extern "C" int op1f_sounds_set_read(u32 host, const char* path, int set) {
    if (host >= 2u) return -1;
    sounds.set_job[host] = 0;
    sounds.set_take[host] = 0;
    if (!set || path == 0) return -1;
    u32 job = RD32(JOB_RUNNING);
    if (job == 0u || (job & 3u)) return -1;
    const void* j = (const void*)(usize)job;
    if (*(const u32*)j != (host ? LIST_JOB_DRUM : LIST_JOB_SYNTH) || !ours(j)) return -1;
    const char* p = job_path(j);
    for (u32 i = 0; i < (u32)PATH; ++i) {
        if (p[i] != path[i]) return -1;
        if (!p[i]) break;
    }
    u32 slot = *(const u32*)((const u8*)j + JOB_SLOT);
    if (slot >= (u32)SLOTS) return -1;
    u32 take = 0, mask;
    MASK_OFF(mask);
    const Mark* m = &sounds.mark[host][slot];
    int same = m->valid != 0;
    for (u32 i = 0; same && i < (u32)PATH; ++i) {
        if (m->path[i] != path[i]) same = 0;
        if (!path[i]) break;
    }
    if (same) take = m->flags & (u32)OP1F_SOUND_TAKE_FILE;
    MASK_ON(mask);
    sounds.set_slot[host] = slot;
    sounds.set_take[host] = take;
    BARRIER();
    sounds.set_job[host] = j;
    return (int)slot;
}

// A firmware string's characters.
static const char* fw_text(const FwString* s) {
    return s->capacity >= 16u ? s->chars.pointer : s->chars.inline_chars;
}

// A file renamed onto another: in one step where the rename replaces the target. Where it answers that it was not made
// while both files are there, the target is removed and the rename made again (a cut between the two leaves the source
// whole). Answers 1 when the target is the source's file afterwards and the source is gone.
static int move_file(const char* from, const char* to) {
    int size = STOCK_FILE_SIZE(from);
    if (size < 0) return 0;
    if (!STOCK_RENAME(from, to)) {
        if (STOCK_FILE_SIZE(from) != size || STOCK_FILE_SIZE(to) < 0) return 0;
        STOCK_FILE_REMOVE(to);
        if (!STOCK_RENAME(from, to)) return 0;
    }
    return STOCK_FILE_SIZE(to) == size && STOCK_FILE_SIZE(from) < 0 ? 1 : 0;
}

extern "C" const void* op1f_sounds_raw_synth(const void* job, const FwString* stock) OP1F_NAMED("op1f_sounds_raw_synth");
extern "C" const void* op1f_sounds_raw_synth(const void* job, const FwString* stock) { return raw_path(SYNTH, job, stock); }
extern "C" const void* op1f_sounds_raw_drum(const void* job, const FwString* stock) OP1F_NAMED("op1f_sounds_raw_drum");
extern "C" const void* op1f_sounds_raw_drum(const void* job, const FwString* stock) { return raw_path(DRUM, job, stock); }

// The copy places (the background worker): the source as raw_path answers it; for a job the base posted, the pack's
// file and its size are what the slot's recording now is (until the job's flag, another job, the recording's byte or
// another size says otherwise); for any other job, nothing is known.
// Base 58: a set's job bound with OP1F_SOUND_TAKE_FILE renames the pack's file onto the slot's own (`destination`, the
// copy's), unless the job was stopped (the pack's file then stays); answers 0 when it did, and the stub skips the job's
// copy. A rename that was not made leaves the job's copy as before; a pack's file that is not there is counted apart.
// The copy place is the last place where the two list jobs write to the disk for the slot: each pass of a job of ours
// touches the slot for op1f_sound_busy, which then waits for the job to be gone from the background worker.
static const FwString* copy_source(u32 kind, const void* job, const FwString* stock, const FwString* destination) {
    const FwString* s = raw_path(kind, job, stock);
    u32 slot = job ? *(const u32*)((const u8*)job + JOB_SLOT) : (u32)SLOTS;
    if (slot >= (u32)SLOTS) return s;
    if (s == stock) {
        forget(kind, slot);
        return s;
    }
    sounds.touched[kind][slot] = sounds.touched[kind][slot] + 1;
    // A take whose recording is no longer beside the set by now: no copy from a file that is not there, and no rename.
    if (job == sounds.set_job[kind] && sounds.set_take[kind] && STOCK_FILE_SIZE(sounds.raw[kind]) < 0) {
        forget(kind, slot);
        return 0;
    }
    if (job == sounds.set_job[kind] && sounds.set_take[kind] && destination != 0 && !RD8(JOB_STOPPED)) {
        if (move_file(sounds.raw[kind], fw_text(destination))) {
            forget(kind, slot);                                   // the pack's file is gone: nothing of it to keep
            sounds.taken = sounds.taken + 1;
            return 0;
        }
        sounds.take_failed = sounds.take_failed + 1;
    }
    int size = STOCK_FILE_SIZE(sounds.raw[kind]);
    u32 mask;
    MASK_OFF(mask);
    Known* k = &sounds.known[kind][slot];
    u32 n = 0;
    for (; sounds.raw[kind][n] && n < (u32)PATH - 1u; ++n) k->path[n] = sounds.raw[kind][n];
    k->path[n] = 0;
    k->size = size;
    k->job = job;
    k->valid = size > 0 ? 1u : 0u;
    MASK_ON(mask);
    return s;
}

extern "C" const void* op1f_sounds_copy_synth(const void* job, const FwString* stock, const FwString* destination) OP1F_NAMED("op1f_sounds_copy_synth");
extern "C" const void* op1f_sounds_copy_synth(const void* job, const FwString* stock, const FwString* destination) {
    return copy_source(SYNTH, job, stock, destination);
}
extern "C" const void* op1f_sounds_copy_drum(const void* job, const FwString* stock, const FwString* destination) OP1F_NAMED("op1f_sounds_copy_drum");
extern "C" const void* op1f_sounds_copy_drum(const void* job, const FwString* stock, const FwString* destination) {
    return copy_source(DRUM, job, stock, destination);
}

// A post of ours whose job never flagged, given up (the key thread; the display thread asks the same to wake it). Seen
// in the jobs (their flag calls are skipped at 0x8d4ec314 drum, 0x8d4eccb4 synth) and on the unit: a job of ours may
// never flag when a newer load of the same slot comes (the pack's own, or the list turned on that slot), or when its
// file could not be read; posting it again would undo the newer one, or fail again. Given up once nothing of ours was
// posted or flagged for LOST_TICKS and the worker's job word (JOB_RUNNING) has been 0 for IDLE_TICKS (a job of the
// unit's own, a long one, holds the count). Answers whether a slot has such posts; with `take`, counts them gone.
static int stall(int take) {
    u32 now = SLOW_NOW();
    u32 since_post = now - sounds.post_last, since_flag = now - sounds.flag_last;
    u32 quiet = since_post < since_flag ? since_post : since_flag;
    int idle = sounds.idle && now - sounds.idle_since >= IDLE_TICKS;
    int any = 0;
    for (u32 kind = 0; kind < 2u; ++kind)
        for (u32 slot = 0; slot < (u32)SLOTS; ++slot) {
            u32 posted = sounds.posted[kind][slot], flagged = sounds.flagged[kind][slot];
            int open = (int)(posted - sounds.gone[kind][slot] - flagged);
            if (open < 0) {                                   // a flag after its post was given up: not gone after all
                if (take) sounds.gone[kind][slot] = posted - flagged;
                continue;
            }
            if (open == 0 || quiet < LOST_TICKS || !idle) continue;
            any = 1;
            if (!take) continue;
            sounds.gone[kind][slot] = sounds.gone[kind][slot] + (u32)open;
            batch_begin();
            sounds.batch_stopped += (u32)open;
            sounds.batch_stopped_slots[kind] |= 1u << slot;
        }
    return any;
}

// Once a frame (the display thread, from the cards unit, before any pack's frame function): a slot whose recording
// byte is set has a recording not yet written to its file: what the base knew of it is forgotten. The worker's job
// word and the busy byte looked at (seen on the unit: the byte may stay set with no job running after a drum job that
// never flagged, until the next job); a stall of our posts wakes the key loop once, so that its turn gives them up and
// says the batch's line. The list jobs of each slot looked for: a slot's count of frames in a row with none, for the
// save. A new frame: a save may copy a recording again, the gives read the types anew. Base 79: a set save under way
// that had no call at the last frame is dropped; the set's temporary file left by a drop in the disk mode is removed
// once the disk mode is closed.
static u32 jobs_holding(int writes);
static void set_drop();
static void set_temporary_gone();
extern "C" void op1f_sounds_frame() OP1F_NAMED("op1f_sounds_frame");
extern "C" void op1f_sounds_frame() {
    sounds.frame = sounds.frame + 1u;
    if (sounds.set.step && sounds.frame - sounds.set.last > 1u) set_drop();
    if (sounds.set_left && !RD32(DISK_OPEN)) set_temporary_gone();
    sounds.types_known[0] = sounds.types_known[1] = 0;
    sounds.copied_this_frame = 0;
    sounds.moved_this_frame = 0;
    u32 lists = jobs_holding(0);
    // Base 58: the takes since the last line, said once no list job runs or waits.
    u32 taken = sounds.taken, failed = sounds.take_failed, missing = sounds.take_missing, kept = sounds.take_kept;
    if ((taken != sounds.taken_said || failed != sounds.take_failed_said || missing != sounds.take_missing_said || kept != sounds.take_kept_said) && lists == 0u) {
        if (may_say())
            STOCK_LOG(3, LOG_FILE, 9, "sounds: %u recording(s) taken into their slots' files by rename, %u of the slots' own moved beside the set first, "
                      "%u copied as before (not renamed), %u in neither file", taken - sounds.taken_said, kept - sounds.take_kept_said,
                      failed - sounds.take_failed_said, missing - sounds.take_missing_said);
        sounds.taken_said = taken;
        sounds.take_failed_said = failed;
        sounds.take_missing_said = missing;
        sounds.take_kept_said = kept;
    }
    for (u32 kind = 0; kind < 2u; ++kind)
        for (u32 slot = 0; slot < (u32)SLOTS; ++slot) {
            u32 touched = sounds.touched[kind][slot];                 // op1f_sound_busy's frames of calm
            if (touched != sounds.touched_seen[kind][slot] || (lists & (1u << (slot + (u32)SLOTS * kind)))) {
                sounds.touched_seen[kind][slot] = touched;
                sounds.calm[kind][slot] = 0;
            } else if (sounds.calm[kind][slot] < LIST_CLEAR) sounds.calm[kind][slot] = sounds.calm[kind][slot] + 1;
            if (sounds.known[kind][slot].valid && RD8(RECORDING + (kind == (u32)DRUM ? RECORDING_DRUM : RECORDING_SYNTH) + slot)) forget(kind, slot);
            if (lists & (1u << (slot + (u32)SLOTS * kind))) sounds.list_clear[kind][slot] = 0;
            else if (sounds.list_clear[kind][slot] < LIST_CLEAR) sounds.list_clear[kind][slot] = sounds.list_clear[kind][slot] + 1;
        }
    u32 now = SLOW_NOW();
    int running = RD32(JOB_RUNNING) != 0u;
    if (running) sounds.idle = 0;
    else if (!sounds.idle) {
        sounds.idle_since = now;
        BARRIER();
        sounds.idle = 1;
    }
    if (RD8(JOBS_BUSY) && !running) {
        if (!sounds.busy_idle) {
            sounds.busy_since = now;
            sounds.busy_idle = 1;
        }
    } else sounds.busy_idle = 0;
    u32 stamp = sounds.post_last ^ (sounds.flag_last << 1) ^ 1u;
    if (sounds.stall_woken != stamp && stall(0)) {
        sounds.stall_woken = stamp;
        STOCK_WAKE();
    }
    if (sounds.held_back) {                           // listed slots the key turn left while the unit was between two
        sounds.held_back = 0;
        STOCK_WAKE();
    }
}

// The busy byte, for the save (the display thread): set holds the save, except when it has stood set with no job
// running for LOST_TICKS (seen after a drum job that never flagged): said once a start. Clear is not enough: it may be
// clear while a list job has yet to read or copy a recording file (read in the jobs 0x8d4ecb04, 0x8d4ec194), so the
// save also looks for the list jobs themselves (jobs_holding).
static int jobs_busy() {
    if (!RD8(JOBS_BUSY)) return 0;
    if (!sounds.busy_idle || SLOW_NOW() - sounds.busy_since < LOST_TICKS) return 1;
    if (!sounds.busy_said) {
        sounds.busy_said = 1;
        if (may_say()) STOCK_LOG(3, LOG_FILE, 6, "sounds: the list jobs' busy byte stood set 3 s with no job running (a stopped job's): saves go on");
    }
    return 0;
}

// The jobs of the background worker that hold a save of a slot, as bits (slot s of kind k: bit 8 k + s): a list job of
// the slot, and with `writes` a job that writes the slot's element into the slots file. The worker's job, then its ring
// from the next to run to the next free. Read without the ring's lock, which the base cannot take: a pointer read is
// one the ring held; a job taken from the ring and not yet the worker's job, or freed meanwhile, is missed or seen a
// frame late, so a slot is counted clear of list jobs only once LIST_CLEAR frames in a row found none (the frame's).
static u32 job_holds(u32 job, int writes) {
    if (job == 0u || (job & 3u)) return 0;
    u32 table = RD32(job);
    if (table == LIST_JOB_SYNTH || table == LIST_JOB_DRUM) {
        u32 slot = RD32(job + JOB_SLOT);
        return slot < (u32)SLOTS ? 1u << (slot + (table == LIST_JOB_DRUM ? (u32)SLOTS : 0u)) : 0u;
    }
    if (writes && table == SLOT_WRITE_JOB) {
        u32 kind = RD8(job + 4u), slot = RD32(job + 8u);
        return kind < 2u && slot < (u32)SLOTS ? 1u << (slot + (u32)SLOTS * kind) : 0u;
    }
    return 0;
}
static u32 jobs_holding(int writes) {
    u32 held = job_holds(RD32(JOB_RUNNING), writes);
    u32 at = RD32(JOB_RING + RING_NEXT) & (RING - 1u), end = RD32(JOB_RING + RING_FREE) & (RING - 1u);
    for (u32 n = 0; at != end && n < RING; ++n, at = (at + 1u) & (RING - 1u))
        held |= job_holds(RD32(JOB_RING + 4u * at), writes);
    return held;
}

// ---------------------------------------------------------------- the save

static u32 text_put(char* out, u32 at, const char* text) {
    for (u32 i = 0; text[i]; ++i) out[at++] = text[i];
    out[at] = 0;
    return at;
}

// A firmware string made from a C text, handed to `fn`, and freed when it was on the heap.
static void with_string(const char* text, u32* s) {
    for (u32 i = 0; i < 7u; ++i) s[i] = 0;
    STOCK_STRING_CTOR(s, text);
}
static void string_done(u32* s) {
    if (s[6] >= 16u && s[1]) STOCK_FREE((void*)(usize)s[1]);
}

// A load of the slot waits in the queue, or was posted and its apply has not come (a post given up, or older than
// LOST_TICKS, no longer counts).
static int load_pending(u32 kind, u32 slot) {
    u32 mask;
    MASK_OFF(mask);
    int pending = 0;
    for (u32 at = sounds.out; at != sounds.in; ++at) {
        const Request* r = &sounds.queue[at & (u32)(QUEUE - 1)];
        if (r->kind == kind && r->slot == slot) pending = 1;
    }
    MASK_ON(mask);
    if (pending) return 1;
    return (int)(sounds.posted[kind][slot] - sounds.gone[kind][slot] - sounds.applied[kind][slot]) > 0
        && SLOW_NOW() - sounds.posted_at[kind][slot] < LOST_TICKS;
}

static int save_failed(const char* path, const char* step, int a, void* document) {
    if (document) STOCK_JSON_DESTROY(document);
    STOCK_FILE_REMOVE(SAVE_TEMPORARY_JSON);
    STOCK_FILE_REMOVE(SAVE_TEMPORARY_RAW);
    if (may_say()) STOCK_LOG(1, LOG_FILE, 5, "sounds: could NOT save %s: %s (%d)", path, step, a);
    return OP1F_FAILED;
}

// The holds of a save, of a set's save and of a give: the disk mode open, the list jobs' busy byte, a list job of any
// slot (the unit's own or one the base posted) running or waiting, or seen at either of the last two frames (it may
// still read a recording file, a pack's among them, that the save would rename over); and a job that writes one of the
// `writes` slots' elements into the slots file (bit 8 kind + slot).
static int save_held(u32 writes) {
    if (RD32(DISK_OPEN) || jobs_busy()) return 1;
    for (u32 kk = 0; kk < 2u; ++kk)
        for (u32 ss = 0; ss < (u32)SLOTS; ++ss)
            if (sounds.list_clear[kk][ss] < LIST_CLEAR) return 1;
    return jobs_holding(0) != 0u || (jobs_holding(1) & writes) != 0u;
}

// Base 79: what makes a set save of kind k answer 0, as a hold of that kind's slots file: the save's holds (the disk
// mode, the busy byte, a list job of any slot now or at either of the last two frames, a write of an element of that
// kind's slots file) and a load of a slot of the kind queued, or posted and not yet applied.
static int kind_held(u32 k) {
    if (save_held(0xffu << ((u32)SLOTS * k))) return 1;
    for (u32 s = 0; s < (u32)SLOTS; ++s)
        if (load_pending(k, s)) return 1;
    return 0;
}

static int recording_open(u32 k, u32 slot) {
    return RD8(RECORDING + (k == (u32)DRUM ? RECORDING_DRUM : RECORDING_SYNTH) + slot) != 0;
}

// The pack's frame function only (the display thread).
static int from_frame(const Op1fCard* card) {
    int at = op1f_cards_slot(card);
    return at >= 0 && op1f_cards_calling() == (u32)at + 1u;
}

extern "C" int op1f_sound_save(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot, unsigned flags) {
    if (kind != (unsigned)OP1F_KEEP_SYNTH && kind != (unsigned)OP1F_KEEP_DRUM) return OP1F_BAD_VALUE;
    if (slot >= (unsigned)SLOTS) return OP1F_BAD_VALUE;
    char json_path[PATH], raw_path_text[PATH];
    int got = sound_path(card, folder, name, ".json", json_path);
    if (got < 0) return got;
    got = sound_path(card, folder, name, ".raw", raw_path_text);
    if (got < 0) return got;
    if (!from_frame(card)) return OP1F_NOT_NOW;
    u32 k = kind == (unsigned)OP1F_KEEP_DRUM ? (u32)DRUM : (u32)SYNTH;
    u32 bit = 1u << (slot + (u32)SLOTS * k);
    if (save_held(bit) || recording_open(k, slot) || load_pending(k, slot)) return 0;
    sub_folder_make(name, json_path);

    // The document first, as the unit's own save takes it: the slot's element of the slots file, with the base's
    // members, and its type. Not read (or no object): not now, and nothing written.
    u32 document[4] = { 0, 0, 0, 0 };
    char type[16];
    int members = op1f_keeps_sound_document(k, slot, document, type, (u32)sizeof type);
    if (members < 0) {
        STOCK_JSON_DESTROY(document);
        if (!sounds.document_said) {
            sounds.document_said = 1;
            if (may_say()) STOCK_LOG(3, LOG_FILE, 7, "sounds: the slots file gave no sound for %s %u: not now", k == (u32)DRUM ? "drum" : "synth", slot);
        }
        return 0;
    }
    // Whether the sound has a recording, by its type: a sampler (synth) or a kit (drum) has one; any other type has
    // none; no type said, not known.
    const char* recorded_type = k == (u32)DRUM ? "drum" : "sampler";
    u32 t = 0;
    while (type[t] && type[t] == recorded_type[t]) ++t;
    int recorded = type[t] == recorded_type[t];
    int plain = type[0] != 0 && !recorded;

    // The recording first: the slot's own file, copied when the type has one (or is not said), it is there and not
    // empty, and it is not the one the base knows. A sound that has a recording and whose file is missing or empty,
    // once nothing above holds the save: refused (OP1F_NO_FILE), nothing written or removed, one line a start.
    char source[PATH];
    u32 s = text_put(source, 0, k == (u32)DRUM ? "user/audio/drum/drum_" : "user/audio/synth/synth_");
    source[s++] = (char)('0' + slot);
    text_put(source, s, ".raw");
    int size = plain ? -1 : STOCK_FILE_SIZE(source);           // a type with none: a slot's file left from before is not its
    if (recorded && size <= 0) {
        STOCK_JSON_DESTROY(document);
        if (!sounds.recording_said) {
            sounds.recording_said = 1;
            if (may_say()) STOCK_LOG(3, LOG_FILE, 8, "sounds: %s %u is a %s, its recording %s missing or empty: NOT saved", k == (u32)DRUM ? "drum" : "synth", slot,
                                     recorded_type, source);
        }
        return OP1F_NO_FILE;
    }
    int kept = 0, copied = 0;
    u32 took = 0;
    if (size > 0 && (flags & (unsigned)OP1F_SOUND_KEEP_RECORDING)) {
        u32 mask;
        MASK_OFF(mask);
        const Known* known = &sounds.known[k][slot];
        int same = known->valid && known->size == size;
        for (u32 i = 0; same && i < (u32)PATH; ++i) {
            if (known->path[i] != raw_path_text[i]) same = 0;
            if (!raw_path_text[i]) break;
        }
        MASK_ON(mask);
        kept = same && STOCK_FILE_SIZE(raw_path_text) == size;
    }
    // A recording's copy takes a frame of its own (up to a few hundred KB, on the display thread): a second save that
    // would copy one in the same frame is not now, and the pack asks again at a later frame.
    int copy = size > 0 && !plain && !kept;
    if (copy && sounds.copied_this_frame) {
        STOCK_JSON_DESTROY(document);
        return 0;
    }
    if (!sounds.temporary_made) sounds.temporary_made = STOCK_MAKE_FOLDERS("tmp/") != 0 ? 1u : 0u;
    if (copy) {
        sounds.copied_this_frame = 1;
        u32 from[7], to[7];
        with_string(source, from);
        with_string(SAVE_TEMPORARY_RAW, to);
        u32 began = CYCLES_NOW();
        STOCK_FILE_COPY((const FwString*)to, (const FwString*)from);
        took = CYCLES_NOW() - began;
        string_done(from);
        string_done(to);
        int landed = STOCK_FILE_SIZE(SAVE_TEMPORARY_RAW);
        if (landed != size) return save_failed(json_path, "the recording was not copied whole", landed, document);
        if (!STOCK_RENAME(SAVE_TEMPORARY_RAW, raw_path_text)) return save_failed(json_path, "the recording could not be renamed over the pack's file", 0, document);
        copied = 1;
    } else if (plain && STOCK_FILE_SIZE(raw_path_text) >= 0) {
        STOCK_FILE_REMOVE(raw_path_text);                         // a stale recording of an earlier save: only for a type with none
    }
    // What is known: no slot's recording is the pack's file now but this slot's, when it has one.
    {
        u32 mask;
        MASK_OFF(mask);
        for (u32 kk = 0; kk < 2u; ++kk)
            for (u32 ss = 0; ss < (u32)SLOTS; ++ss) {
                Known* o = &sounds.known[kk][ss];
                u32 i = 0;
                while (i < (u32)PATH && o->path[i] == raw_path_text[i] && raw_path_text[i]) ++i;
                if (o->valid && i < (u32)PATH && o->path[i] == raw_path_text[i]) o->valid = 0;
            }
        if (size > 0 && !plain) {
            Known* mine = &sounds.known[k][slot];
            text_put(mine->path, 0, raw_path_text);
            mine->size = size;
            mine->job = 0;
            mine->valid = 1;
        }
        MASK_ON(mask);
    }
    // The document written to the temporary file and renamed over the pack's.
    u32 temporary[7];
    with_string(SAVE_TEMPORARY_JSON, temporary);
    STOCK_JSON_WRITE((const FwString*)temporary, document);
    string_done(temporary);
    STOCK_JSON_DESTROY(document);
    int written = STOCK_FILE_SIZE(SAVE_TEMPORARY_JSON);
    if (written <= 0) return save_failed(json_path, "the temporary file was not written", written, 0);
    if (!STOCK_RENAME(SAVE_TEMPORARY_JSON, json_path)) return save_failed(json_path, "it could not be renamed over the pack's file", 0, 0);
    if (STOCK_FILE_SIZE(json_path) != written) return save_failed(json_path, "the file's size afterwards is not what was written", STOCK_FILE_SIZE(json_path), 0);
    ++sounds.saves;
    if (may_say())
        STOCK_LOG(3, LOG_FILE, 4, "sounds: saved %s %u as %s, %d bytes, %d member(s) of the base; its recording %s, %d bytes, %u cycles (400 a microsecond)", k == (u32)DRUM ? "drum" : "synth",
                  slot, json_path, written, members, copied ? "copied" : kept ? "kept" : "none", size > 0 ? size : 0, took);
    return 1;
}

// ---------------------------------------------------------------- base 58: sets and moved recordings

// Whether a type has a recording: 1 a sampler (synth) or kit (drum), 0 another type, -1 no type said.
static int type_recorded(u32 k, const char* type) {
    if (!type[0]) return -1;
    const char* recorded = k == (u32)DRUM ? "drum" : "sampler";
    u32 t = 0;
    while (type[t] && type[t] == recorded[t]) ++t;
    return type[t] == recorded[t] ? 1 : 0;
}

// Base 79: the set save's steps, one a frame, each with one of the firmware's heavy calls: the slots file's bytes read
// (then SET_TEXT), one element of its list parsed a frame, straight into the list made, with the slot's values (SET_PARSED
// once the list's end is found), the list written to the set's own temporary file (SET_WRITTEN), then the list freed and
// that file renamed over the pack's (answers 1). Its own temporary file, so that a sound's save between two steps
// (SAVE_TEMPORARY_JSON) cannot touch it.
enum { SET_NONE = 0, SET_TEXT = 1, SET_PARSED = 2, SET_WRITTEN = 3 };
static const char SET_TEMPORARY_JSON[] = "tmp/op1f_set.json";

static int same_path(const char* a, const char* b) {
    for (u32 i = 0; i < (u32)PATH; ++i) {
        if (a[i] != b[i]) return 0;
        if (!a[i]) return 1;
    }
    return 1;
}

// Whole milliseconds at 400 MHz: 1024 cycles are 671 / 2^18 of a millisecond (no division by 400,000: no runtime).
static u32 ms_of(u32 cycles) { return ((cycles >> 10) * 671u) >> 18; }

// Whole microseconds at 400 MHz below 2^24 cycles (8 cycles are 1311 / 2^16 of 50 microseconds), else by the
// milliseconds: no division by 400, no runtime.
static u32 us_of(u32 cycles) { return cycles < (1u << 24) ? ((cycles >> 3) * 1311u) >> 16 : ms_of(cycles) * 1000u; }

// The slots file's text the save holds: its characters and its bytes.
static char* set_chars() {
    FwString* s = (FwString*)sounds.set.text;
    return s->capacity >= 16u ? (char*)s->chars.pointer : s->chars.inline_chars;
}
static u32 set_bytes() { return ((const FwString*)sounds.set.text)->size; }

// From `at`, past white space: the place of the next character (`n` at the text's end).
static u32 set_skip(const char* t, u32 at, u32 n) {
    while (at < n && (t[at] == ' ' || t[at] == '\t' || t[at] == '\n' || t[at] == '\r')) ++at;
    return at;
}

// The end of the text whose opening quote is at `at`: the place just after its closing quote (a backslash takes the
// character after it into the text); `n` when it is not closed.
static u32 text_end(const char* t, u32 at, u32 n) {
    for (++at; at < n; ++at) {
        if (t[at] == '\\') ++at;
        else if (t[at] == '"') return at + 1u;
    }
    return n;
}

// The end of the value that begins at `at`: the place of the first , ] or } outside every text and every bracket of
// the value's own; `n` when there is none.
static u32 value_end(const char* t, u32 at, u32 n) {
    u32 depth = 0;
    while (at < n) {
        char c = t[at];
        if (c == '"') {
            at = text_end(t, at, n);
            continue;
        }
        if (c == '[' || c == '{') ++depth;
        else if (c == ']' || c == '}' || c == ',') {
            if (depth == 0) return at;
            if (c != ',') --depth;
        }
        ++at;
    }
    return n;
}

// The end of the list's element that begins at `at`: the place of the , or ] after it; `n` when there is none.
static u32 set_element_end(const char* t, u32 at, u32 n) {
    u32 end = value_end(t, at, n);
    return end < n && t[end] == '}' ? n : end;
}

// Base 79: the eight types of a slots file's text (`n` bytes), as the plain reader's would give them: each of its
// list's first eight elements' own member "type" when that is a text (its characters, a backslash's taken as it comes,
// at most TYPE_ROOM - 1), else empty (not an object, no such member, another value; the last such member counts);
// found by a scan that respects texts, escapes and nesting, no parse. 1 known, 0 no list or one that breaks off before
// its end or its eighth element.
static int types_scan(const char* t, u32 n, char types[SLOTS][TYPE_ROOM]) {
    for (u32 s = 0; s < (u32)SLOTS; ++s) types[s][0] = 0;
    u32 at = set_skip(t, 0, n);
    if (at >= n || t[at] != '[') return 0;
    at = set_skip(t, at + 1u, n);
    if (at < n && t[at] == ']') return 1;
    for (u32 slot = 0; slot < (u32)SLOTS; ++slot) {
        if (at >= n) return 0;
        if (t[at] == '{') {
            at = set_skip(t, at + 1u, n);
            while (at < n && t[at] == '"') {
                u32 key = at + 1u, key_end = text_end(t, at, n);
                at = set_skip(t, key_end, n);
                if (at >= n || t[at] != ':') return 0;
                at = set_skip(t, at + 1u, n);
                if (key_end - key == 5u && t[key] == 't' && t[key + 1u] == 'y' && t[key + 2u] == 'p' && t[key + 3u] == 'e') {
                    u32 c = 0;
                    if (at < n && t[at] == '"')
                        for (u32 v = at + 1u; v < n && t[v] != '"' && c + 1u < (u32)TYPE_ROOM; ++v) {
                            if (t[v] == '\\' && v + 1u < n) ++v;
                            types[slot][c++] = t[v];
                        }
                    types[slot][c] = 0;
                }
                at = value_end(t, at, n);
                if (at >= n || t[at] != ',') break;
                at = set_skip(t, at + 1u, n);
            }
            if (at >= n || t[at] != '}') return 0;
            at = set_skip(t, at + 1u, n);
        } else
            at = value_end(t, at, n);
        if (at >= n) return 0;
        if (t[at] == ']') return 1;
        if (t[at] != ',') return 0;
        at = set_skip(t, at + 1u, n);
    }
    return 1;
}

// The eight types of a kind's slots for this frame's gives (the display thread): 1 known, 0 the slots file gave none.
// Base 79: the file's bytes read at most once a frame a kind (forgotten at each frame's start, op1f_sounds_frame: a
// write of a slot may begin and end between two frames unseen), scanned (types_scan), freed.
static int types_of(u32 k) {
    if (sounds.types_known[k]) return sounds.types_known[k] == 1u;
    u32 began = CYCLES_NOW();
    u32 text[7];
    with_string("", text);
    int bytes = op1f_keeps_set_text(k, 0, text);
    int got = bytes > 0 ? types_scan(fw_text((const FwString*)text), (u32)bytes, sounds.types[k]) : 0;
    string_done(text);
    sounds.types_took = CYCLES_NOW() - began;
    sounds.types_reads = sounds.types_reads + 1u;
    sounds.types_known[k] = got ? 1u : 2u;
    return got;
}

// Whether two rooms of eight types (TYPE_ROOM bytes each) hold the same texts.
static int types_same(const char* a, const char* b) {
    for (u32 s = 0; s < (u32)SLOTS * (u32)TYPE_ROOM; s += (u32)TYPE_ROOM)
        for (u32 c = s; c < s + (u32)TYPE_ROOM; ++c) {
            if (a[c] != b[c]) return 0;
            if (!a[c]) break;
        }
    return 1;
}

// The list's end reached: the text freed. Its types serve no give: read at an earlier frame.
static void set_parsed() {
    string_done(sounds.set.text);
    sounds.set.step = SET_PARSED;
}

// The set's temporary file removed; left while the disk mode is open (no file work then), for the first frame outside
// it (op1f_sounds_frame) or the next set's write.
static void set_temporary_gone() {
    if (RD32(DISK_OPEN)) {
        sounds.set_left = 1;
        return;
    }
    sounds.set_left = 0;
    STOCK_FILE_REMOVE(SET_TEMPORARY_JSON);
}

// The save under way dropped: its list freed, its text freed while held, its temporary file removed once written.
static void set_drop() {
    if (sounds.set.step == (u32)SET_NONE) return;
    STOCK_JSON_DESTROY(sounds.set.document);
    if (sounds.set.step == (u32)SET_TEXT) string_done(sounds.set.text);
    if (sounds.set.step == (u32)SET_WRITTEN) set_temporary_gone();
    sounds.set.step = SET_NONE;
    sounds.sets_dropped = sounds.sets_dropped + 1u;
}

// Its last step failed (its list freed already): the temporary file removed, said, OP1F_FAILED.
static int set_failed(const char* path, const char* step, int a) {
    sounds.set.step = SET_NONE;
    set_temporary_gone();
    if (may_say()) STOCK_LOG(1, LOG_FILE, 5, "sounds: could NOT save %s: %s (%d)", path, step, a);
    return OP1F_FAILED;
}

// The slots file gave no set (not read, not a list, an element that does not parse): not now, said once a start.
static int set_none(u32 k) {
    if (!sounds.document_said) {
        sounds.document_said = 1;
        if (may_say()) STOCK_LOG(3, LOG_FILE, 7, "sounds: the %s slots file gave no set: not now", k == (u32)DRUM ? "drum" : "synth");
    }
    return 0;
}

// One save under way, keyed by card, folder, path and kind; it moves only inside a call from its pack's frame function,
// one step a frame (and no step of any set save twice in a frame). A call for another save answers 0 while it is under
// way; one that had no call at the last frame was dropped at this frame's start (op1f_sounds_frame), and the call begins
// anew. Every hold of the save's (kind_held), seen at any step, drops the work, so that the file written is the slots as
// read; and so does, at the last step before the rename, a slot's type in the slots file read again that is not the
// one the save read (a write of a slot begun and ended between two steps, no hold seen), or a read again that fails.
extern "C" int op1f_sound_set_save(const Op1fCard* card, unsigned folder, const char* name, unsigned kind) {
    if (kind != (unsigned)OP1F_KEEP_SYNTH && kind != (unsigned)OP1F_KEEP_DRUM) return OP1F_BAD_VALUE;
    char json_path[PATH];
    int got = sound_path(card, folder, name, ".json", json_path);
    if (got < 0) return got;
    if (!from_frame(card)) return OP1F_NOT_NOW;
    u32 k = kind == (unsigned)OP1F_KEEP_DRUM ? (u32)DRUM : (u32)SYNTH;
    SetSave* job = &sounds.set;
    int mine = job->step != (u32)SET_NONE && job->card == card && job->folder == (u32)folder && job->kind == k && same_path(job->path, json_path);
    if (job->step != (u32)SET_NONE && !mine) return 0;
    if (mine) job->last = sounds.frame;
    if (sounds.set_stepped == sounds.frame + 1u) return 0;
    if (kind_held(k)) {
        if (mine) set_drop();
        return 0;
    }
    sounds.set_stepped = sounds.frame + 1u;
    u32 began = CYCLES_NOW();
    if (!mine) {
        // The kind's slots file's bytes, read once: a list, or no set.
        with_string("", job->text);
        int bytes = op1f_keeps_set_text(k, job->document, job->text);
        u32 n = bytes > 0 ? (u32)bytes : 0u, at = 0;
        const char* t = set_chars();
        if (n) at = set_skip(t, 0, n);
        if (at >= n || t[at] != '[' || !types_scan(t, n, job->types)) {
            STOCK_JSON_DESTROY(job->document);
            string_done(job->text);
            return set_none(k);
        }
        job->card = card;
        job->folder = folder;
        job->kind = k;
        text_put(job->path, 0, json_path);
        job->last = sounds.frame;
        job->members = 0;
        job->elements = 0;
        job->took[1] = 0;
        job->step = SET_TEXT;
        at = set_skip(t, at + 1u, n);
        job->at = at;
        if (at < n && t[at] == ']') set_parsed();                  // an empty list
        job->took[0] = CYCLES_NOW() - began;
        return 0;
    }
    if (job->step == (u32)SET_TEXT) {
        // One element: its text up to its , or ], parsed into the list with the slot's values.
        char* t = set_chars();
        u32 n = set_bytes(), at = job->at, end = set_element_end(t, at, n);
        if (end >= n) {
            set_drop();
            return set_none(k);
        }
        char after = t[end];
        t[end] = 0;
        u32 element[7];
        with_string(t + at, element);
        t[end] = after;
        u32 index = job->elements;
        int put = op1f_keeps_set_element(k, job->document, index, element, 0, 0);
        string_done(element);
        if (put < 0) {
            set_drop();
            return set_none(k);
        }
        job->members += put;
        job->elements = index + 1u;
        job->at = end + 1u;
        if (after == ']') set_parsed();
        u32 took = CYCLES_NOW() - began;
        if (took > job->took[1]) job->took[1] = took;
        return 0;
    }
    if (job->step == (u32)SET_PARSED) {
        sub_folder_make(name, json_path);
        if (!sounds.temporary_made) sounds.temporary_made = STOCK_MAKE_FOLDERS("tmp/") != 0 ? 1u : 0u;
        u32 temporary[7];
        with_string(SET_TEMPORARY_JSON, temporary);
        STOCK_JSON_WRITE((const FwString*)temporary, job->document);
        string_done(temporary);
        sounds.set_left = 0;                                         // a file left by a drop: this write's now
        job->step = SET_WRITTEN;
        job->took[2] = CYCLES_NOW() - began;
        return 0;
    }
    // The slots file read again (this frame's read of the gives' when one was made), its types scanned as the save's
    // were: another type, or no read, drops the work with nothing renamed; the next call begins anew.
    if (!types_of(k) || !types_same(&job->types[0][0], &sounds.types[k][0][0])) {
        set_drop();
        return 0;
    }
    STOCK_JSON_DESTROY(job->document);
    int written = STOCK_FILE_SIZE(SET_TEMPORARY_JSON);
    if (written <= 0) return set_failed(json_path, "the temporary file was not written", written);
    if (!STOCK_RENAME(SET_TEMPORARY_JSON, json_path)) return set_failed(json_path, "it could not be renamed over the pack's file", 0);
    int landed = STOCK_FILE_SIZE(json_path);
    if (landed != written) return set_failed(json_path, "the file's size afterwards is not what was written", landed);
    job->step = SET_NONE;
    job->took[3] = CYCLES_NOW() - began;
    ++sounds.sets_saved;
    if (may_say()) {
        STOCK_LOG(3, LOG_FILE, 10, "sounds: saved the %s set as %s, %d bytes, %d member(s) of the base", k == (u32)DRUM ? "drum" : "synth", json_path,
                  written, job->members);
        STOCK_LOG(3, LOG_FILE, 14, "sounds: the %s set's steps: ms read %u, parse %u (the costliest element), write %u, end %u; %u set save(s) dropped since the start",
                  k == (u32)DRUM ? "drum" : "synth", ms_of(job->took[0]), ms_of(job->took[1]), ms_of(job->took[2]), ms_of(job->took[3]), sounds.sets_dropped);
    }
    return 1;
}

extern "C" int op1f_sound_give(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot) {
    if (kind != (unsigned)OP1F_KEEP_SYNTH && kind != (unsigned)OP1F_KEEP_DRUM) return OP1F_BAD_VALUE;
    if (slot >= (unsigned)SLOTS) return OP1F_BAD_VALUE;
    char target[PATH];
    int got = sound_path(card, folder, name, ".raw", target);
    if (got < 0) return got;
    if (!from_frame(card)) return OP1F_NOT_NOW;
    u32 k = kind == (unsigned)OP1F_KEEP_DRUM ? (u32)DRUM : (u32)SYNTH;
    u32 bit = 1u << (slot + (u32)SLOTS * k);
    if (save_held(bit) || recording_open(k, slot) || load_pending(k, slot)) return 0;
    u32 began = CYCLES_NOW();
    if (!types_of(k)) return 0;
    // The slot's own recording file: a sampler or kit's, or one of a slot whose type is not said; a type with none has
    // no recording to give (a file left from an earlier sound stays where it is).
    char source[PATH];
    u32 s = text_put(source, 0, k == (u32)DRUM ? "user/audio/drum/drum_" : "user/audio/synth/synth_");
    source[s++] = (char)('0' + slot);
    text_put(source, s, ".raw");
    int size = type_recorded(k, sounds.types[k][slot]) == 0 ? -1 : STOCK_FILE_SIZE(source);
    if (size <= 0) return OP1F_NO_FILE;
    sub_folder_make(name, target);
    if (!move_file(source, target)) {
        if (may_say()) STOCK_LOG(1, LOG_FILE, 11, "sounds: could NOT give %s to %s: the rename was not made", source, target);
        return OP1F_FAILED;
    }
    // What is known: the slot's own recording file is gone, and no slot's recording is the pack's file now.
    u32 mask;
    MASK_OFF(mask);
    for (u32 kk = 0; kk < 2u; ++kk)
        for (u32 ss = 0; ss < (u32)SLOTS; ++ss) {
            Known* o = &sounds.known[kk][ss];
            u32 i = 0;
            while (i < (u32)PATH && o->path[i] == target[i] && target[i]) ++i;
            if (o->valid && i < (u32)PATH && o->path[i] == target[i]) o->valid = 0;
        }
    sounds.known[k][slot].valid = 0;
    MASK_ON(mask);
    ++sounds.given;
    u32 took = CYCLES_NOW() - began;
    if (may_say())
        STOCK_LOG(3, LOG_FILE, 12, "sounds: gave %s to %s, %d bytes, %u us (types %u us, %u reads)", source, target, size, us_of(took),
                  us_of(sounds.types_took), sounds.types_reads);
    return 1;
}

// Base 58: whether a take whose recording is not beside the set moves the slot's own file there first (the slot's own
// file there, asked before): the slot's sound has a recording or its type is not said (as a give's), and so has the
// set's element for the slot, which is an object. Reads the unit's slots file and the set, each with the plain reader,
// into the caller's own room: from the display thread or the key thread, as the reads allow.
static int move_wanted(u32 k, u32 slot, const char* set_path) {
    char types[SLOTS][TYPE_ROOM];
    if (op1f_keeps_sound_set(k, 0, &types[0][0], (u32)TYPE_ROOM) >= 0 && type_recorded(k, types[slot]) == 0) return 0;
    char element[TYPE_ROOM];
    if (op1f_keeps_set_type(set_path, slot, element, (u32)TYPE_ROOM) < 0) return 0;
    return type_recorded(k, element) != 0 ? 1 : 0;
}

extern "C" int op1f_sound_set_load(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot, unsigned flags) {
    if (flags & ~(unsigned)OP1F_SOUND_TAKE_FILE) return OP1F_BAD_VALUE;
    if (kind != (unsigned)OP1F_KEEP_SYNTH && kind != (unsigned)OP1F_KEEP_DRUM) return OP1F_BAD_VALUE;
    if (slot >= (unsigned)SLOTS) return OP1F_BAD_VALUE;
    char path[PATH];
    int got = sound_path(card, folder, name, ".json", path);
    if (got < 0) return got;
    if (flags & (unsigned)OP1F_SOUND_TAKE_FILE) {
        // A take holds while a load of the slot waits or runs: a second job on the slot would find the file taken.
        // The queued ones are looked at again by queue_load inside the queue's mask.
        u32 k = kind == (unsigned)OP1F_KEEP_DRUM ? (u32)DRUM : (u32)SYNTH;
        if (load_pending(k, slot) || (jobs_holding(0) & (1u << (slot + (u32)SLOTS * k))) || sounds.list_clear[k][slot] < LIST_CLEAR) return 0;
        // Its recording not beside the set (renamed onto the slot before a cut, say): a list job removes the slot's own
        // recording file when it starts, before anything of ours runs in it, so the slot's own recording is moved beside
        // the set first and the job takes it back by rename. A cut between the two leaves it beside the set, as before a
        // take. A call whose file is not beside the set while the slot's own is there is held to the frame function and
        // to one a frame before anything is read: whether a move is wanted (move_wanted) reads two files.
        // Neither file there: the take goes on, and the sound loads with no recording (counted at the job's load).
        if (RD32(DISK_OPEN)) return 0;
        char beside[PATH], own[PATH];
        set_raw_text(path, k, slot, beside);
        slot_raw_text(k, slot, own);
        if (STOCK_FILE_SIZE(beside) < 0 && STOCK_FILE_SIZE(own) > 0) {
            if (!from_frame(card)) return OP1F_NOT_NOW;
            if (RD32(DISK_OPEN) || recording_open(k, slot) || sounds.moved_this_frame || sounds.in - sounds.out >= (u32)QUEUE) return 0;
            sounds.moved_this_frame = 1;
            if (!move_wanted(k, slot, path)) return queue_load(card, folder, name, kind, slot, flags);
            sub_folder_make(name, beside);
            if (!move_file(own, beside)) {
                if (may_say()) STOCK_LOG(1, LOG_FILE, 13, "sounds: could NOT move %s beside the set as %s for a take: the rename was not made", own, beside);
                return OP1F_FAILED;
            }
            forget(k, slot);
            u32 mask;
            MASK_OFF(mask);
            sounds.take_kept = sounds.take_kept + 1;
            MASK_ON(mask);
        }
    }
    return queue_load(card, folder, name, kind, slot, flags);
}

// 1 while a load of the slot that a pack asked for has not ended: queued; posted and not yet flagged (until given up);
// its job, or any list job of the slot, running or waiting; or fewer than LIST_CLEAR frames since the slot's last post,
// flag or pass at the copy place with no list job of the slot seen. The copy place is the jobs' last write to the disk
// for the slot, so 0 means the recording is in the slot's own file (renamed or copied) and the job has ended. Reads
// only; from any of the pack's callbacks.
extern "C" int op1f_sound_busy(int kind, int slot) {
    if (kind != OP1F_KEEP_SYNTH && kind != OP1F_KEEP_DRUM) return OP1F_BAD_VALUE;
    if (slot < 0 || slot >= SLOTS) return OP1F_BAD_VALUE;
    u32 k = kind == OP1F_KEEP_DRUM ? (u32)DRUM : (u32)SYNTH, s = (u32)slot;
    u32 mask;
    MASK_OFF(mask);
    int queued = 0;
    for (u32 q = sounds.out; q != sounds.in; ++q) {
        const Request* r = &sounds.queue[q & (u32)(QUEUE - 1)];
        if (r->kind == k && r->slot == s) queued = 1;
    }
    MASK_ON(mask);
    if (queued) return 1;
    if ((int)(sounds.posted[k][s] - sounds.gone[k][s] - sounds.flagged[k][s]) > 0) return 1;
    if (jobs_holding(0) & (1u << (s + (u32)SLOTS * k))) return 1;
    if (sounds.touched[k][s] != sounds.touched_seen[k][s] || sounds.calm[k][s] < LIST_CLEAR) return 1;
    return 0;
}

// The engine, effect and LFO objects the audio plays live in one pool for both instruments (from 0x119062d8: the engine
// objects, the effect object of index 0 at 0x11906918, the LFO objects from 0x11906d18). A sound's apply builds its own
// instrument's objects there, whichever instrument plays and whichever slot it applies: its effect member clears the
// effect pointer of index 0 (and builds the effect again only for the shown slot of the instrument that plays: the
// firmware's own test), its LFO member clears its instrument's LFO pointers and builds its LFOs with the slot's kind,
// its end builds the engine of the slot's type for its instrument's built slot. The unit's own applies are made only on
// the instrument it plays and its built slot (its start builds the instrument it starts on after applying every slot),
// so that what it builds is what plays. The base applies any slot of either instrument (a pack's load): the voices of
// the instrument that plays go on sounding through it, and a build of the other instrument's objects under them stops
// the unit at its next block (a voice render or an LFO start on a word that is no table, or the drum's midi LFO's apply
// asking the drum sampler for a knob of the synth's: drum_sampler_param.cpp:72), as LFO pointers cleared under them
// would; an effect pointer cleared leaves the playing sound dry. So the clears and builds are called through ours, and
// while the base applies a slot that is not, at that moment, the built slot of the instrument that plays, ours passes
// them by: the pool and the pointers keep the playing sound's objects all through, and the slot's own are built when
// the unit goes to it, as after its start. Base 63 built the playing sound again after such an apply instead, which
// left it on the other's objects from the build to the rebuild.
static volatile u32 applying;                   // 1 + the kind of the slot the base applies, 0 outside its applies
static volatile u32 applying_slot;

static int build_passed(u32 kind) {
    if (applying != kind + 1u) return 0;        // the firmware's own apply (or another kind's, which never comes)
    return kind != RD32(ACTIVE_A) || applying_slot != RD32(kind == (u32)DRUM ? LIVE_DRUM : LIVE_SYNTH);
}

extern "C" void op1f_sounds_synth_effect_clear(u32 index) OP1F_NAMED("op1f_sounds_synth_effect_clear");
extern "C" void op1f_sounds_synth_effect_clear(u32 index) {
    if (!build_passed(SYNTH)) STOCK_EFFECT_CLEAR(index);
}
extern "C" void op1f_sounds_drum_effect_clear(u32 index) OP1F_NAMED("op1f_sounds_drum_effect_clear");
extern "C" void op1f_sounds_drum_effect_clear(u32 index) {
    if (!build_passed(DRUM)) STOCK_EFFECT_CLEAR(index);
}
extern "C" void op1f_sounds_synth_lfo_clear() OP1F_NAMED("op1f_sounds_synth_lfo_clear");
extern "C" void op1f_sounds_synth_lfo_clear() {
    if (!build_passed(SYNTH)) STOCK_SYNTH_LFO_CLEAR();
}
extern "C" void op1f_sounds_drum_lfo_clear() OP1F_NAMED("op1f_sounds_drum_lfo_clear");
extern "C" void op1f_sounds_drum_lfo_clear() {
    if (!build_passed(DRUM)) STOCK_DRUM_LFO_CLEAR();
}
extern "C" void op1f_sounds_synth_lfo_set(u32 kind) OP1F_NAMED("op1f_sounds_synth_lfo_set");
extern "C" void op1f_sounds_synth_lfo_set(u32 kind) {
    if (!build_passed(SYNTH)) STOCK_SYNTH_LFO_SET(kind);
}
extern "C" void op1f_sounds_drum_lfo_set(u32 kind) OP1F_NAMED("op1f_sounds_drum_lfo_set");
extern "C" void op1f_sounds_drum_lfo_set(u32 kind) {
    if (!build_passed(DRUM)) STOCK_DRUM_LFO_SET(kind);
}
extern "C" void op1f_sounds_synth_engine_set(u32 type) OP1F_NAMED("op1f_sounds_synth_engine_set");
extern "C" void op1f_sounds_synth_engine_set(u32 type) {
    if (!build_passed(SYNTH)) STOCK_SYNTH_ENGINE_SET(type);
}
extern "C" void op1f_sounds_drum_engine_set(u32 type) OP1F_NAMED("op1f_sounds_drum_engine_set");
extern "C" void op1f_sounds_drum_engine_set(u32 type) {
    if (!build_passed(DRUM)) STOCK_DRUM_ENGINE_SET(type);
}

// Whether the unit stands on one instrument and one slot of it: the audio's instrument word is the keys', and the
// built slot of the instrument that plays is its shown slot. Between two, the audio builds the sound it goes to in its
// own block (0x11a05f90 drum, 0x11a05fe8 synth, from 0x11a0603a a slot): a build of ours must not run beside it. The
// firmware's own consumer applies only then too (0x8c0b1ef8).
static int settled() {
    u32 a = RD32(ACTIVE_A);
    if (a != RD32(ACTIVE_B)) return 0;
    if (a == (u32)SYNTH) return RD32(LIVE_SYNTH) == RD32(SHOWN_SYNTH);
    if (a == (u32)DRUM) return RD32(LIVE_DRUM) == RD32(SHOWN_DRUM);
    return 1;
}

// One slot applied as the consumer applies the slot of a flag (its bracket, read in 0x8c0b1ef8), the builds of a slot
// that does not play passed by (build_passed). The steps after the record that take the held notes over (the synth's
// count before and after, its move and its end; the drum's end, 0x8f0082dc) walk the one list of held notes with the
// applied instrument's objects: made for the instrument that plays alone, as the firmware makes them; on the other's
// they would run on objects that are not built (the drum's: Core.cpp:1508 s_drum_producers[instance] on a unit started
// on the synth). The lock of a record's apply is one for both instruments: a synth note let go during a drum sound's
// apply is not ended, so the synth's voices are put to rest after it (the pick's own call), as base 63's build again
// ended them.
static void apply(u32 kind, u32 slot) {
    u32 plays = kind == RD32(ACTIVE_A) ? 1u : 0u;
    STOCK_APPLY_BEGIN();
    STOCK_APPLY_STATE(0, 2);
    STOCK_APPLY_MODE(1);
    applying_slot = slot;
    applying = kind + 1u;
    if (kind == (u32)DRUM) {
        STOCK_DRUM_RECORD_APPLY(RECORDS_DRUM + RECORD_BYTES * slot);
        applying = 0;
        if (plays) STOCK_DRUM_DONE();
        else if (RD32(ACTIVE_A) == (u32)SYNTH) STOCK_VOICES_REST();
    } else {
        u32 before = plays ? STOCK_SYNTH_VOICES(slot) : 0u;
        STOCK_SYNTH_RECORD_APPLY(RECORDS_SYNTH + RECORD_BYTES * slot);
        applying = 0;
        if (plays) {
            u32 after = STOCK_SYNTH_VOICES(slot);
            if (slot == RD32(LIVE_SYNTH)) STOCK_SYNTH_VOICES_MOVE((int)(after - before));   // the held notes, by the playing slot's octave alone
            STOCK_SYNTH_VOICES_DONE();
        }
    }
    STOCK_APPLY_MODE(0);
    STOCK_APPLY_END();
}

// The key thread's turn, at every wake of the key loop before it waits again.
extern "C" void op1f_sounds_key_turn() OP1F_NAMED("op1f_sounds_key_turn");
extern "C" void op1f_sounds_key_turn() {
    // Whether the consumer applies a flag this pass, by the words it was found to test (read in 0x8c0b1ef8): the
    // flag's byte, the two active words, the slot word against the playing and the shown slot. The counts are read
    // after the flag: a job counts before it flags.
    u32 active_a = RD32(ACTIVE_A), active_b = RD32(ACTIVE_B);
    u32 word = RD32(FLAG_SLOT);
    int stock_kind = -1;
    if (RD8(FLAG_SYNTH) && active_a == 0u && active_b == 0u && RD32(LIVE_SYNTH) == word && RD32(SHOWN_SYNTH) == word) stock_kind = SYNTH;
    else if (RD8(FLAG_DRUM) && active_a == 1u && active_b == 1u && RD32(LIVE_DRUM) == word && RD32(SHOWN_DRUM) == word) stock_kind = DRUM;
    u32 seen = stock_kind >= 0 && word < (u32)SLOTS ? sounds.flagged[stock_kind][word] : 0;
    STOCK_CONSUMER();
    if (stock_kind >= 0 && word < (u32)SLOTS) {                // applied by the firmware this pass
        u32 jobs = seen - sounds.applied[stock_kind][word];
        sounds.applied[stock_kind][word] = seen;
        if (jobs) batch_took((u32)stock_kind, word, jobs);
    }

    post_queued();

    // The listed slots: the instrument not active first, then the active one; in each, its playing slot last. None
    // while the unit goes to another instrument or slot (settled).
    sounds.held_back = 0;
    u32 active = active_a == 1u ? (u32)DRUM : (u32)SYNTH;
    u32 order[2] = { active == (u32)DRUM ? (u32)SYNTH : (u32)DRUM, active };
    int shown_applied = 0;
    for (u32 k = 0; k < 2u; ++k) {
        u32 kind = order[k];
        u32 live = RD32(kind == (u32)DRUM ? LIVE_DRUM : LIVE_SYNTH);
        u32 shown = RD32(kind == (u32)DRUM ? SHOWN_DRUM : SHOWN_SYNTH);
        for (u32 pass = 0; pass < 2u; ++pass) {
            for (u32 slot = 0; slot < (u32)SLOTS; ++slot) {
                if ((slot == live) != (pass == 1u)) continue;
                u32 now = sounds.flagged[kind][slot];
                if (now == sounds.applied[kind][slot]) continue;
                if (!settled()) {                                // for a later turn: the frame wakes the key loop
                    sounds.held_back = 1;
                    continue;
                }
                u32 jobs = now - sounds.applied[kind][slot];
                sounds.applied[kind][slot] = now;
                apply(kind, slot);
                batch_took(kind, slot, jobs);
                if (kind == active && slot == shown && active_a == active_b) shown_applied = 1;
            }
        }
    }
    if (shown_applied) {
        STOCK_SCREEN();
        sounds.batch_screens = sounds.batch_screens + 1;
    }
    // One line a batch: said once nothing it posted waits in the queue and every job it posted has been applied or
    // given up (a slot flagged twice before a turn counts its two jobs, applied once).
    stall(1);
    if (sounds.batch_open && sounds.out == sounds.in && sounds.batch_applied + sounds.batch_stopped >= sounds.batch_posted) batch_say();
    u32 kept = sounds.pages_kept;
    if (kept != sounds.pages_said && may_say()) {
        STOCK_LOG(3, LOG_FILE, 3, "sounds: %u draw(s) of an engine page kept its knob words: the slot's engine is not the page's", kept - sounds.pages_said);
        sounds.pages_said = kept;
    }
    op1f_tape_write_turn();
    op1f_tape_asks_turn();
    op1f_map_turn();
    op1f_tape_controls_turn();
}

// The knob words' read, at its entry (the display thread): the read's own vector, to be handed back as it stands,
// while the screen the GUI shows is the page of another engine than the slot's type; else 0, and the read fills it
// as before. Never before the read has made its vector, nor for a type with no page, nor for a screen that is no
// engine's page. The map of a type to its page is the firmware's own, asked once for the sixteen types it knows.
extern "C" u32 op1f_sounds_page_kept(u32 slot) OP1F_NAMED("op1f_sounds_page_kept");
extern "C" u32 op1f_sounds_page_kept(u32 slot) {
    if (slot >= (u32)SLOTS || !RD8(KNOBS_MADE)) return 0;
    if (!sounds.screens_known) {
        for (u32 t = 0; t < (u32)TYPES; ++t)
            sounds.screen_of[t] = RD32(SCREEN_CASES + 4u * t) == NO_SCREEN ? 0u : STOCK_SCREEN_OF_TYPE(t);
        sounds.screens_known = 1;
    }
    u32 type = RD32(TYPES_SYNTH + 4u * slot);
    u32 up = RD32(SCREEN_UP);
    if (type >= (u32)TYPES || sounds.screen_of[type] == 0u || sounds.screen_of[type] == up) return 0;
    for (u32 t = 0; t < (u32)TYPES; ++t)
        if (sounds.screen_of[t] != 0u && sounds.screen_of[t] == up) {
            sounds.pages_kept = sounds.pages_kept + 1;
            return KNOBS;
        }
    return 0;
}
