// Base 84: tapes loaded, made, named, deleted and hidden by a pack (module/build_r6e_card.h, "Tapes asked for by a
// pack", says the interface and its rules). Nothing in it is made for one pack.
//
// An ask (op1f_tape_ask) is taken on the display thread, inside the pack's frame function, and run by the key thread, the
// thread the unit's own tape list works on: one at a time on the unit, and none while a capture (base 71) or a write
// (base 72) waits or runs. Its turn rides the sound files' place in the key loop, behind the tape write's
// (module/build_b55_sounds.cpp, op1f_sounds_key_turn). The outcome is published on the display thread, at the next frame
// (op1f_tape_asks_frame): so a state changes only there, and a load or a new tape is DONE only behind the packs' `changed`.
//
// The display thread held. The unit's tape load destroys the tape screen's view and makes another; the unit itself only
// loads with that screen away. So for a LOAD and a NEW the key thread waits for the display thread to stand still: at
// the start of a frame's work (op1f_tape_asks_hold, called by the cards unit right before the values unit's frame), behind
// the picture of the frame before, the display thread says it stands (`ask_held`), wakes the key loop and sleeps a
// millisecond at a time until the key thread is through. It cannot lock up:
//   - the hold is at one place, in the base's own frame work, never inside a pack's function, and the display thread holds
//     no lock there (the firmware's frame loop calls us between its drawing and its send of the picture, and takes none);
//   - the load waits for locks only: the tape index's (0x08023a74), the tape's (0x84c62214), the documents' (0x08023280), the
//     disk's and the heap's, each held by another thread for a piece of work that does not need the display thread; and for
//     sleeps of a fixed length. Nothing in it waits for a frame, a screen or a word the display thread writes;
//   - the key thread and the background worker run while the display thread sleeps;
//   - both waits are bounded. CLAIM_MS without the key thread's claim: the ask is taken back whole, under the mask the
//     claim is made in, and ends UNIT_BUSY. RUN_MS with the load still at work: the display thread goes on, with a line in
//     the log; the key thread ends the load when it can.
//
// Before the hold, with the frames running (make_ready, the key thread's, woken at the ask and then at each frame): the
// edit queue idle, the worker out of the settings saver, the audio of a recording just stopped written, and the document's
// lock had once. That lock is the worker's while it writes the document out; waiting for it there lends the worker this
// thread's rank, so the write ends at its full speed and the picture moves wherever it waits for the disk. READY_MS at most.
// And the disk's free space, read there at every look.
//
// A full disk. A tape that goes leaves its map in a file written anew and put over the one before, and nothing looks at whether
// the disk took it whole. On a full disk a good map is so lost to a short one, and with it the tape (shown on an emulated unit,
// with a load from the tape list). An ask makes a tape go, far more often than a hand does: so a LOAD and a NEW are refused
// (DISK_FULL) before anything is touched while less than DISK_KB is free, or the free space cannot be read.
//   - The number. One ask writes, at the very most: the map (8 KiB), the map of further tracks a pack keeps beside it (27 KiB, at
//     times twice), the tape's settings with every clip there can be, a pack's with them (140 KiB), the unit's own settings (19 KiB)
//     and its lists of sounds and of tapes (65 KiB): under 300 KiB, reckoned from the records' sizes (a switch seen on an emulated
//     unit: 11 to 18 KB). A dozen files, and each takes up to four of the disk's pieces of 4 KiB more than its bytes: under 200 KiB.
//     Twice all that is under 1 MiB. DISK_KB is 2 MiB, for what other threads (a pack's sounds at a load) write meanwhile.
//   - The cost. The disk keeps the count in memory: no scan, a few sums behind the disk's one lock. That lock may be another
//     thread's for the length of a write, so the count is read here, the frames running, never under the hold. Where the key thread
//     did not come to it before the hold began, nothing is known: UNIT_BUSY, and the ask may be made again.
//   - A DELETE and a LABEL make no tape go and are not refused: a delete is what frees a place.
// A LOAD, in order, on the key thread: the gate's words; the place still holds a tape; the unit's edit queue idle, waited
// for with short sleeps; the transport stopped, as the unit's own eject does; the tape's service until no work is left; the
// document of the tape left brought up to now (below); the gate, the queue and the audio not yet saved looked at again:
// anything left is UNIT_BUSY and nothing is changed. Then the unit's own load, whole.
// A NEW: the same preparation, then the calls of the tape list's own new tape in its order (eject, label, format, the
// version's word, the load with its flag 1), without its progress bar, which is drawing and sleeps only.
//
// The settings of the tape left. The unit puts what is in use (the tape's position and loop, the tempo, the mixer, the packs'
// values) into the tape's document in one function, a saver's, which its background worker runs once it was asked and has
// nothing else to do: behind every sound it loads, every other saver and the writing of the document itself, so up to two
// seconds late. The base does not wait for that: it calls the same function itself, on the key thread, right before the tape
// goes, and the unit's eject writes the document to the disk. The position is then the one the tape stands at once it is
// stopped: the sound ends there, and there the tape is found again.
//   - At the function's entry (0x8c0c1b1c) stands op1f_tape_saver. It says when the worker is inside (`saver_inside`): the two
//     bytes the unit keeps do not tell it, as a value changed during a run sets them again.
//   - From the base's own call until the tape asked for is loaded the worker's runs write nothing (`saver_shut`): there what is
//     in use belongs to one tape and the document to the other. A run that came meanwhile is asked for again behind it. An
//     ask to save left over from before finds the tape loaded whole, and writes that tape's own values into its own document.
//
// FOLLOW. The document of the tape left holds what is in use. Its six members are copied before the load, and set in the document
// of the tape loaded when the firmware has read its file and before it reads the members there: at the base's place at the
// load's entry 0x8c0c348c (module/build_r4_keeps.s calls op1f_tape_ask_loading). A member that is missing or no number is
// left as the tape has it: the JSON library stops the unit on a value of the wrong kind. The set marks the document changed,
// so the values are kept with the tape from then on.
//
// KEEP_UNDO. The unit keeps its undo steps in memory only and begins anew at every tape load. They are eight records of
// 22,160 bytes (the map of which chunk of the tape's storage stands where, the clips, a tag), three words (the live record,
// how many there are, where the search for a free chunk begins), and a byte for each chunk with bit r set while record r
// holds it. Behind the flush and before the load, under the tape's lock, all of it is copied into the room the asking pack
// lent (op1f_tape_undo_room), with what other packs keep beside each record (op1f_tape_undo_part). When a later ask with the
// flag loads that tape again, it goes back in, under the lock, the display thread still held, and the live record is
// made the one it was by the firmware's own call.
//   - A wrong history would cost audio, a lost one only undo. So it is put back only on a tape that is what it was. What
//     is compared, the live record as saved against record 0 as the unit loaded it from the tape's files: the whole map; which
//     clips there are, and all 28 bytes of each; every part's bytes; and for every chunk whether the live record holds it,
//     no chunk being held by another record. Not compared, as the files do not hold them: the bytes of a clip that is not
//     there, the count of free clips (it follows from which there are), the tag (the edit's, none of the tape's content).
//   - What is not seen that way is audio written under a chunk that only an undo step holds: so every history held is
//     dropped at any load of a tape that no ask with the flag makes (op1f_tape_ask_loading is called at each of them).
//   - A pack that keeps chunks of its own with the undo steps shows in the chunks' bytes: at the copy, every bit must
//     be a chunk of that record's map, or one that a part with OP1F_TAPE_UNDO_CHUNKS names in its bytes of that record. One
//     bit left over, whoever has joined a part: nothing is kept, for a step back would lose that audio. Behind the load none can
//     be left over unseen: the chunks' bytes, the map and every part's bytes are those of the copy, or nothing goes back.
//   - The histories of a room lie one behind the other, the oldest first; the longest part's bytes are left free at its end for the
//     compare. A history is gone from its room once its tape is loaded, put back or not.
//
// The four blocks. At every open of a tape the unit takes four blocks of 4,752 bytes from the C runtime's heap (the loop's
// fades; their addresses in the four words at 0x0802fe70) and never gives the old ones back. For the loads made here the base
// gives them back, on the background worker: in op1f_tape_saver, asked for behind each load, and where a sound's file is read
// in one of its jobs (module/build_r6b_keeps.cpp), as a pack that loads sounds at each load keeps it from its savers for long.
// Why there, and why it is safe:
//   - That heap takes no lock. Many threads use it, and one may have been stopped in the middle of a take or a give; masking
//     the interrupts elsewhere keeps others out from then on, and does nothing about that one.
//   - A thread stopped inside the heap's functions is ready to run, always: they wait for nothing and sleep nowhere (read whole:
//     the take 0x8fcc5a68, the give 0x8fcc5934, and what they call).
//   - The unit runs the ready thread of the highest rank. The worker's own is 1. Every other thread's is 2 to 15 and never
//     set lower (every place that makes a thread or sets a rank read, and the unit's own lists of threads), but the idle one's,
//     0, which never enters this heap. So none takes turns with the worker at rank 1, and while it runs at that rank no other
//     thread is ready: none is inside.
//   - The worker is not always at rank 1: some of its jobs raise it to 2, the display thread's, and a lock it holds while a higher
//     thread waits lends it that one's. Then another may be inside. So its rank is looked at before each give, inside the
//     mask, and another than 1 means not now. No other thread passes that look.
//   - From that look to the end of one give the interrupts are masked: no thread enters. One block at a time, so the mask is as
//     long as one give: a walk along the heap's free blocks (two of them on an emulated unit after many switches), no more.
//   - The blocks themselves: the audio thread alone reads and fills them, and takes the address from those words at each block
//     of audio: it is through with the old ones before any lower thread runs.
// Sixteen sets of four wait at most (304 KiB of the heap's 32 MiB): with a pack that loads sixteen sounds at every switch, the
// worker is in kits' jobs, at rank 2, for up to five seconds. With all waiting at a load, the blocks it leaves behind stay taken,
// with a line in the log.
//
// HIDE. The unit's list is built by walking the places and leaving out the one whose label says it holds no tape: at that
// test (0x8c0d7246) the base also answers so for a hidden place that is not the loaded tape's. The list's delete picks the
// tape to load next by the same label (its one call at 0x8c0d865c): while a place is hidden, the base picks in the unit's own
// order without the hidden places, and leaves the pick to the unit when nothing else is there.
//
// The list on the screen. An ask that is done, and a changed word of hidden places, make its rows anew where the list is up: on
// the key thread, which is the list's, with the calls its own delete makes (the builder 0x8c0d719c, what is shown of the row's
// tape 0x8c0d6e88; the list's step 0x8c0d6d92 where the tape being named or deleted there is gone), so a pack that stands in
// those functions sees them as ever. The highlight stays on its tape, or on the same row where the tape is gone.
//
// The words it reads, all of OS 1.7.3 (the transport's and the tape's are the tape write's, module/build_b72_tape_write.cpp):
//   0x08023280   the lock of the tapes' documents
//   0x11802f24   the thread that runs: its rank at +0x2c
//   0x08023a68   the unit's index of its tapes, a JSON list, behind its lock 0x08023a74
//   0x8400f978   the mode: 12 while the tape list is up; 0x848d2540 the screen shown: 50 for the list
//   0x08018bd4   the mode's object: its number at +4; for the tape list its step at +0x58 (0 the rows, 1 a name, 2 a delete
//                asked), the rows (places, words) from +0x60 to +0x64 and the highlighted row as a real number at +0x84
//   0x84c68d88, 0x848cff90, 0x84c94208, 0x0802fe70   the undo's records, words and bytes and the four blocks, above
// and it writes: 0x848ce52c, 1 before a new tape's load, as the list's own new tape does; the highlighted row, when the rows are
// made anew; and, when a history is put back, the undo's.
//
// Compiled for the PC with OP1F_HOST defined, by a harness (tools/tests/host/tape_asks_test.cpp) that defines the stand-ins
// named below before it takes this file in. No firmware byte, and nothing divided.

#include "build_r6e_card.h"
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H                         // so that build_r3_base.h brings the base's shared names, the card's words being r6e's
#endif
#include "build_r3_base.h"                           // OP1F_SLOTS_MOST, the cards' slots

typedef unsigned int u32;
typedef int i32;
typedef unsigned char u8;

struct Json { u32 words[4]; };                       // a value of the firmware's JSON library is 12 bytes; 16 here, as the keeps unit's
struct FwText { u32 words[12]; };                    // a text object of the firmware is 28 bytes, 48 zeroed ones here; up to 15 signs lie inside it

typedef int (*EditsBusyFn)();
typedef int (*TapeServiceFn)(int flush);
typedef void (*WakeFn)();
typedef void (*SleepFn)(int seconds, int ms);
typedef void (*TapeStopFn)();
typedef void (*TapeEjectFn)();
typedef void (*TapeLoadFn)(int place, int fresh);
typedef int (*PlaceEmptyFn)(int place);
typedef int (*PlaceFreeFn)();
typedef void (*PlaceLabelFn)(int place, const void* text);
typedef void (*PlaceClearFn)(int place);
typedef void (*PlaceSelectFn)(int place);
typedef int (*PlaceTypeFn)(int place);
typedef void (*TapeFormatFn)(int place, int type, int empty);
typedef int (*TapeTypeFn)();
typedef void (*ListPickFn)(int place, int type);
typedef void (*TextMakeFn)(void* text, const char* chars);
typedef void (*TapeLockFn)(void* lock);
typedef void* (*SaverFn)();
typedef void (*NotifyFn)(void* saver);
typedef void (*SaverRunFn)(void* saver);
typedef void (*ListFn)(void* list);
typedef void (*ListWordFn)(void* list, int word);
typedef void* (*TapeRootFn)();
typedef int (*TapeSetFn)(int db, const char* key, const void* value);
typedef void (*JsonMakeFn)(void* value, int kind);
typedef void* (*JsonAssignFn)(void* to, const void* from);
typedef void (*JsonDestroyFn)(void* value);
typedef int (*JsonHasFn)(const void* value, const char* key);
typedef const void* (*JsonMemberFn)(const void* value, const char* key);
typedef u32 (*JsonSizeFn)(const void* value);
typedef void (*UndoLiveFn)(int record);
typedef void (*BlockFreeFn)(void* block);
typedef long long (*FreeSpaceFn)(const char* path);

#ifdef OP1F_HOST
// The harness's: every name of the list below.
#else
#define W_TRANSPORT (*(volatile i32*)0x11905a04u)      // 0 stopped, 1 recording, 2 playing, 3 winding
#define W_RECORDING (*(volatile u8*)0x848ce538u)       // not 0 while the tape records
#define W_TAPE (*(volatile i32*)0x848cfcecu)           // the loaded tape's place, -1 none
#define W_DISK (*(volatile i32*)0x84d25bccu)           // 0 while the disk mode is shut
#define W_HELD ((volatile u8*)0x84c68ae8u)             // HELD_RECORDS of HELD_BYTES: +2 and +4 all 0, no audio unsaved
#define W_VERSION (*(volatile i32*)0x848ce52cu)        // the tape's version, 1 for a tape made now
#define W_INDEX ((void*)0x08023a68u)                   // the index of the tapes
#define INDEX_LOCK_WORD ((void*)0x08023a74u)           // its lock
#define TAPE_LOCK_WORD ((void*)0x84c62214u)            // the tape's lock
#define DOCUMENT_LOCK_WORD ((void*)0x08023280u)        // the lock of the tapes' documents
#define W_THREAD (*(const u8* volatile*)0x11802f24u)   // the thread that runs: its rank at +0x2c
#define W_RANK (*(const volatile u32*)(W_THREAD + 0x2cu))
#define W_MODE (*(volatile u32*)0x8400f978u)
#define W_SCREEN (*(volatile u32*)0x848d2540u)
#define W_CONTROLLER (*(u8* volatile*)0x08018bd4u)     // the mode's object
#define W_RECORDS ((u8*)0x84c68d88u)                   // the undo's eight records, RECORD_BYTES each
#define W_REFS ((u8*)0x84c94208u)                      // a byte for each chunk of the tape's storage: bit r, record r holds it
#define W_LIVE (*(volatile i32*)0x848cff90u)           // the live record
#define W_STEPS (*(volatile i32*)0x848cff94u)          // how many records there are, 1 to 8
#define W_CURSOR (*(volatile i32*)0x848cff98u)         // where the search for a free chunk begins
#define W_FADES ((void* volatile*)0x0802fe70u)         // the four blocks of the loop's fades
#define STOCK_UNDO_LIVE ((UndoLiveFn)0x8fc22498u)          // (record): makes it the live one, its clips too
#define STOCK_BLOCK_FREE ((BlockFreeFn)0x8fcc5934u)        // gives a block of the C runtime's heap back
#define STOCK_EDITS_BUSY ((EditsBusyFn)0x8f00bfbcu)        // the unit's edit queue: 0 idle
#define STOCK_TAPE_SERVICE ((TapeServiceFn)0x8f01f6b8u)    // (1) until 0: the tape's work written out
#define STOCK_FREE_SPACE ((FreeSpaceFn)0x8c0a4730u)        // the disk's free bytes, -1 on a failure
#define STOCK_WAKE ((WakeFn)0x8c0b2530u)                   // the give of the key loop's semaphore
#define STOCK_SLEEP ((SleepFn)0x8fca81f0u)                 // (seconds, ms): the calling thread sleeps
#define STOCK_TAPE_STOP ((TapeStopFn)0x8c0c3414u)          // the transport stopped, as the eject begins
#define STOCK_TAPE_EJECT ((TapeEjectFn)0x8c0d6c30u)        // the loaded tape written and closed
#define STOCK_TAPE_LOAD ((TapeLoadFn)0x8c0d6c84u)          // (place, 1 for a tape just made)
#define STOCK_PLACE_EMPTY ((PlaceEmptyFn)0x8d4fcb90u)      // (place): not 0 when its label says it holds no tape
#define STOCK_PLACE_FREE ((PlaceFreeFn)0x8d4fcc6cu)        // the first place that holds no tape, -1 none
#define STOCK_PLACE_LABEL ((PlaceLabelFn)0x8d4fca4cu)      // (place, text object)
#define STOCK_PLACE_CLEAR ((PlaceClearFn)0x8d4fcb38u)      // (place): its label the empty text
#define STOCK_PLACE_SELECT ((PlaceSelectFn)0x8d4fc9a0u)    // (place): the selected tape
#define STOCK_PLACE_TYPE ((PlaceTypeFn)0x8d4f2bf0u)        // (place): the type of the tape there
#define STOCK_TAPE_FORMAT ((TapeFormatFn)0x8d4fb720u)      // (place, type, 1): an empty tape's files
#define STOCK_TAPE_TYPE ((TapeTypeFn)0x8d4f2bc8u)          // the loaded tape's type
#define STOCK_LIST_PICK ((ListPickFn)0x8c0d8560u)          // (place, type): the list's pick of the tape to load next
#define STOCK_LIST_ROWS ((ListWordFn)0x8c0d719cu)          // (list, 0): its rows made anew, the highlight left where it is
#define STOCK_LIST_USE ((ListFn)0x8c0d6e88u)               // (list): what the list shows of the highlighted tape
#define STOCK_LIST_STEP ((ListWordFn)0x8c0d6d92u)          // (list, step): 0 the rows, 1 a name, 2 a delete asked
#define STOCK_TEXT_MAKE ((TextMakeFn)0x8c03e434u)          // a text object from a C text
#define STOCK_LOCK ((TapeLockFn)0x8fca825au)               // (lock word): waits as long as it takes
#define STOCK_UNLOCK ((TapeLockFn)0x8fca8272u)             // (lock word)
#define STOCK_TAPE_SAVER ((SaverFn)0x8c0c1dd0u)            // the tape's saver
#define STOCK_NOTIFY ((NotifyFn)0x8fca1ed2u)               // a saver asked to save, the background worker woken
extern "C" u8 op1f_tape_saver_room[] OP1F_NAMED("op1f_tape_saver_room");       // module/build_b83_tape_asks.s
#define STOCK_SAVER_RUN ((SaverRunFn)(void*)op1f_tape_saver_room)          // the saver's function, behind the base's place
#define STOCK_TAPE_ROOT ((TapeRootFn)0x8d4f2b80u)          // the loaded tape's document
#define STOCK_TAPE_SET ((TapeSetFn)0x8d4f24dcu)            // (2, key, value): a member of it set, under its lock
#define STOCK_JSON_MAKE ((JsonMakeFn)0x8c085ba8u)          // a value of a kind: 0 null
#define STOCK_JSON_ASSIGN ((JsonAssignFn)0x8c0845b8u)      // a copy of a value assigned
#define STOCK_JSON_DESTROY ((JsonDestroyFn)0x8c0844e0u)
#define STOCK_JSON_HAS ((JsonHasFn)0x8c085068u)            // whether an object has a member of that name
#define STOCK_JSON_MEMBER ((JsonMemberFn)0x8c084f74u)      // an object's member
#define STOCK_JSON_SIZE ((JsonSizeFn)0x8c084c22u)
static inline u32 cycles_now() {
    u32 c;
    asm volatile("%0 = CYCLES;" : "=d"(c));
    return c;
}
#define CYCLES_NOW() cycles_now()
#endif

// The base's other units: the cards unit's slot of a card and the slot whose frame function runs now
// (module/build_r6d_cards.cpp); whether a tape load waits to be told to the packs (module/build_r6b_keeps.cpp); the
// capture's and the write's word (module/build_b71_tape_capture.cpp, module/build_b72_tape_write.cpp).
extern "C" int op1f_cards_slot(const Op1fCard* card) OP1F_NAMED("op1f_cards_slot");
extern "C" u32 op1f_cards_calling() OP1F_NAMED("op1f_cards_calling");
extern "C" u32 op1f_keeps_tape_untold() OP1F_NAMED("op1f_keeps_tape_untold");
extern "C" int op1f_tape_capture_busy(void) OP1F_NAMED("op1f_tape_capture_busy");
extern "C" int op1f_tape_write_busy(void) OP1F_NAMED("op1f_tape_write_busy");

static const char ASKS_LOG[] = "../src/main/op1f_tape_asks.cpp";
static const char DISK[] = "/yaffs2";                // the disk, as the door unit names it (module/build_r4c_door.cpp)
enum {
    PLACES = 8, LABEL = 16, ASKERS = 8, CARDS = OP1F_SLOTS_MOST,
    FLUSH_TRIES = 256,                               // the service's calls at most
    SETTLE_MS = 250,                                 // the key thread's wait for the queue, and for the saver, the picture still
    READY_MS = 1000,                                 // the wait before the hold, the frames running
    AUDIO_MS = 200,                                  // and of it, for the audio of a recording just stopped
    CLAIM_MS = 500,                                  // the display thread's wait for the key thread's claim
    RUN_MS = 20000,                                  // and for the end of what it claimed
    TOLD_FRAMES = 120,                               // the frames a load may wait to be told
    DISK_KB = 2048,                                  // the disk's free KiB a LOAD and a NEW ask for (the head: a full disk)
    CYCLES_PER_MS = 400000,
    HELD_RECORDS = 24, HELD_BYTES = 28, HELD_PENDING = 2, HELD_MASK = 4,
    KIND_AT = 4, KIND_INT = 1, KIND_REAL = 3, KIND_LIST = 6, KIND_OBJECT = 7,   // the library's kinds: 1 to 3 the numbers
    TAPE_DB = 2,
    UNDO_RECORDS = 8, RECORD_BYTES = 22160, MAP_ENTRIES = 4 * 969, MAP_NONE = 0xffff, STORE_CHUNKS = 8192,
    CLIPS_AT = 7752, CLIPS = 512, CLIP_BYTES = 28, CLIP_BITS = 22088,          // in a record: the clips, and a bit for each that is there
    ROOMS = 4, PARTS = 4, PART_MOST = 0x40000, FADES = 4, FADE_SETS = 16, WORKER_RANK = 1,
    MODE_LIST = 12, SCREEN_LIST = 50, OBJECT_MODE = 4, LIST_STEP = 0x58, LIST_ROWS = 0x60, LIST_ROWS_END = 0x64, LIST_ROW = 0x84
};
static const u32 NO_PLACE = 0xffffffffu;
static_assert(sizeof(Op1fTapeAsk) == 32, "an ask's record is 32 bytes");
static_assert((u32)CLIPS_AT == 2u * (u32)MAP_ENTRIES && (u32)CLIP_BITS == (u32)CLIPS_AT + (u32)CLIPS * (u32)CLIP_BYTES, "the record's parts lie one behind the other");

const unsigned op1f_tape_asks_1 = 1;                 // the mark: its address is not 0 on the bases that have this part

// A card's record: the state of its last ask and the place it was about.
struct Asker {
    const Op1fCard* card;
    volatile i32 state;
    volatile u32 place;
};
static Asker askers[ASKERS];
static volatile i32 ask_live = -1;                   // the record whose ask is taken and not yet published; -1 none
static volatile u32 ask_ready;                       // a load's or a new tape's: nothing to wait for, the display thread may stand
static volatile u32 ask_held;                        // the display thread stands still for it
static volatile u32 ask_running;                     // the key thread has claimed it
static volatile u32 ask_over;                        // it is through: `ask_result` holds the outcome
static volatile i32 ask_result;
static volatile u32 ask_dropped;                     // its card ended it meanwhile: NONE once it is published
static u32 ask_since, ask_cycles;                    // the display thread's: the frame's ms and the cycles at the take
static u32 ask_left_behind, ask_untold;              // and: a hold given up; the frames a load waited to be told
static volatile u32 disk_seen;                       // the key thread's, of this ask: 0 not read yet, 1 enough, 2 too little, 3 unreadable

static struct {
    u32 what, place, flags;
    char label[LABEL];
} job;                                               // the ask taken, written while none is live
static const char* why = "";                         // what the key thread found, for the outcome's line

// FOLLOW's members, as the unit's saver writes them (numbers, every one), and the copies carried over. Each name in a
// field of 24 bytes, as the keeps unit's list: no run of names as the firmware lays its own out.
static const char FOLLOWED[][24] = { "tempobpmdecimal", "tempometronomelevel", "tempometronometype", "temposyncout", "temposynctype", "tape_type" };
enum { FOLLOWS = sizeof FOLLOWED / sizeof FOLLOWED[0] };
static Json carried[FOLLOWS];
static u32 carried_there;                            // bit k: carried[k] holds a copy
static volatile u32 follow_armed;                    // the load that comes next takes them

static u8 hides[CARDS];                              // each card's hidden places
static volatile u32 hides_all;                       // every card's together
static volatile u32 asides[OP1F_SLOT_WORDS];         // the cards that say the loaded tape stands beside another, a bit a slot
static volatile u32 list_stale;                      // the tape list's rows are to be made anew, where it is up

// The saver of the tape's settings, at its function's entry: see the head.
static volatile u32 saver_inside;                    // the background worker is in the unit's function
static volatile u32 saver_shut;                      // the key thread changes the tape: the worker writes nothing
static volatile u32 saver_missed;                    // and was asked to meanwhile

// KEEP_UNDO's. A room is taken and given back on the display thread, never while an ask runs; what it holds is the key
// thread's while one runs. In a room a history is its records, the chunks' bytes, then every part's bytes, record by record.
struct History { u32 place, at, bytes, steps, live, cursor, parts; };
struct Room {
    const Op1fCard* card;
    u8* buffer;
    u32 bytes, n;                                    // n: the histories held, the oldest first, with no room between them
    History held[PLACES];
};
static Room rooms[ROOMS];
struct UndoPart {
    const Op1fCard* card;
    Op1fTapeUndoPart part;
};
static UndoPart parts[PARTS];                        // `each` 0: none
static u32 parts_said;                               // goes up whenever one is joined, changed or taken back
static volatile u32 keep_armed;                      // the load that comes next is an ask's with the flag
static void* volatile fades_spent[FADE_SETS][FADES]; // blocks the loads left behind, for the background worker to give back
static volatile u32 fades_wait[FADE_SETS];           // the set is whole and waits: the key thread sets it, the worker clears it

static int slot_calling(const Op1fCard* card) {      // the card's slot inside its own frame function, else -1
    int slot = card ? op1f_cards_slot(card) : -1;
    return slot >= 0 && slot < (int)CARDS && op1f_cards_calling() == (u32)slot + 1u ? slot : -1;
}

static u32 same_text(const char* a, const char* b) {
    u32 i = 0;
    while (a[i] && a[i] == b[i]) ++i;
    return a[i] == b[i] ? 1u : 0u;
}

static u32 stands_still(u32 what) { return what == (u32)OP1F_TAPE_LOAD || what == (u32)OP1F_TAPE_NEW ? 1u : 0u; }

static u32 ms_since(u32 cycles) {                    // up to ten seconds, where the counter wraps; by subtraction
    u32 left = CYCLES_NOW() - cycles, ms = 0;
    while (left >= 100u * (u32)CYCLES_PER_MS) { left -= 100u * (u32)CYCLES_PER_MS; ms += 100u; }
    while (left >= (u32)CYCLES_PER_MS) { left -= (u32)CYCLES_PER_MS; ++ms; }
    return ms;
}

// ---------------------------------------------------------------- the index (the key thread)

// Whether a place holds a tape: the index has an entry there (the firmware stops the unit on a place past its end) and its
// label is not the empty one.
static u32 place_there(u32 place) {
    STOCK_LOCK(INDEX_LOCK_WORD);
    const void* index = W_INDEX;
    u32 entries = ((const volatile u8*)index)[KIND_AT] == (u32)KIND_LIST ? STOCK_JSON_SIZE(index) : 0u;
    STOCK_UNLOCK(INDEX_LOCK_WORD);
    return place < (u32)PLACES && place < entries && STOCK_PLACE_EMPTY((int)place) == 0 ? 1u : 0u;
}

static u32 hidden_place(u32 place) {                 // hidden and not the loaded tape's
    return place < (u32)PLACES && ((hides_all >> place) & 1u) != 0 && W_TAPE != (i32)place ? 1u : 0u;
}

// At the place 0x8c0d7246, in the stock test's stead, for each place the list's builder walks: not 0 leaves its row out.
extern "C" int op1f_tape_row(int place) OP1F_NAMED("op1f_tape_row");
extern "C" int op1f_tape_row(int place) {
    int empty = STOCK_PLACE_EMPTY(place);
    return empty != 0 ? empty : (int)hidden_place((u32)place);
}

// At the place 0x8c0d865c (module/build_b83_tape_asks.s), in the stead of the list's pick of the tape to load once the one
// at `place` is deleted: the unit's order (the same type downwards, then from the top down to it, then any from the first
// on) without the hidden places and without the one deleted. Nothing found, or nothing hidden: the unit's own pick.
static u32 may_follow(int k, int place) { return k != place && !hidden_place((u32)k) && place_there((u32)k) ? 1u : 0u; }
extern "C" void op1f_tape_next(int place, int type) OP1F_NAMED("op1f_tape_next");
extern "C" void op1f_tape_next(int place, int type) {
    if (hides_all != 0 && place >= 0 && place < (int)PLACES) {
        int pick = -1;
        for (int k = place - 1; k >= 0 && pick < 0; --k)
            if (may_follow(k, place) && STOCK_PLACE_TYPE(k) == type) pick = k;
        for (int k = (int)PLACES - 1; k > place && pick < 0; --k)
            if (may_follow(k, place) && STOCK_PLACE_TYPE(k) == type) pick = k;
        for (int k = 0; k < (int)PLACES && pick < 0; ++k)
            if (may_follow(k, place)) pick = k;
        if (pick >= 0) {
            STOCK_PLACE_SELECT(pick);
            return;
        }
    }
    STOCK_LIST_PICK(place, type);
}

// ---------------------------------------------------------------- the key thread's turn

static i32 ask_gate() {
    if (W_DISK != 0) { why = "the disk mode opened"; return OP1F_TAPE_ASK_GONE; }
    if (W_TAPE < 0) { why = "no tape is loaded"; return OP1F_TAPE_ASK_UNIT_BUSY; }
    if (W_RECORDING != 0 || W_TRANSPORT == 1) { why = "the tape records"; return OP1F_TAPE_ASK_UNIT_BUSY; }
    if (W_TRANSPORT == 3) { why = "the tape winds"; return OP1F_TAPE_ASK_UNIT_BUSY; }
    if (job.what == (u32)OP1F_TAPE_NEW) return 0;
    if (!place_there(job.place)) { why = "the place holds no tape"; return OP1F_TAPE_ASK_GONE; }
    if (job.what != (u32)OP1F_TAPE_LABEL && W_TAPE == (i32)job.place) { why = "that tape was loaded meanwhile"; return OP1F_TAPE_ASK_UNIT_BUSY; }
    return 0;
}

static u32 audio_unsaved() {                         // as the tape write's (module/build_b72_tape_write.cpp)
    for (u32 r = 0; r < (u32)HELD_RECORDS; ++r) {
        volatile u8* held = W_HELD + r * (u32)HELD_BYTES;
        if (held[HELD_PENDING] != 0 || *(volatile unsigned short*)(held + HELD_MASK) != 0) return 1;
    }
    return 0;
}

// The background worker, at rank 1 (the head says why here): the waiting sets' blocks given back, one under a mask.
extern "C" void op1f_tape_fades_back(void) OP1F_NAMED("op1f_tape_fades_back");
extern "C" void op1f_tape_fades_back(void) {
    for (u32 s = 0; s < (u32)FADE_SETS; ++s) {
        if (!fades_wait[s]) continue;
        u32 left = 0;
        for (u32 i = 0; i < (u32)FADES; ++i) {
            unsigned was = op1f_mask();
            if (W_RANK != (u32)WORKER_RANK) left = 1;
            else if (fades_spent[s][i] != 0) {
                STOCK_BLOCK_FREE(fades_spent[s][i]);
                fades_spent[s][i] = 0;
            }
            op1f_unmask(was);
        }
        if (!left) fades_wait[s] = 0;
    }
}

// At the entry of the saver's function 0x8c0c1b1c, the background worker's, whenever the tape's saver was asked.
extern "C" void op1f_tape_saver(void* saver) OP1F_NAMED("op1f_tape_saver");
extern "C" void op1f_tape_saver(void* saver) {
    op1f_tape_fades_back();
    unsigned was = op1f_mask();
    u32 shut = saver_shut;
    if (shut) saver_missed = 1;
    else saver_inside = 1;
    op1f_unmask(was);
    if (shut) return;
    STOCK_SAVER_RUN(saver);
    saver_inside = 0;
}

// The key thread: the worker kept out of it from now on. 0: it did not come out.
static u32 saver_out() {
    for (u32 slept = 0;; ++slept) {
        unsigned was = op1f_mask();
        if (!saver_inside) saver_shut = 1;
        op1f_unmask(was);
        if (saver_shut) return 1;
        if (slept == (u32)SETTLE_MS) return 0;
        STOCK_SLEEP(0, 1);
    }
}

// The ask through, the tape loaded whole or not changed: the worker let in again, and asked where it had come, or where
// blocks wait for it.
static void saver_in() {
    unsigned was = op1f_mask();
    u32 again = saver_missed;
    saver_missed = saver_shut = 0;
    op1f_unmask(was);
    for (u32 s = 0; s < (u32)FADE_SETS; ++s) again |= fades_wait[s];
    if (again) STOCK_NOTIFY(STOCK_TAPE_SAVER());
}

// Nothing of the tape left unwritten, what is in use in its document, the worker kept out of it: 0, the transport stopped; else
// the outcome, the tape's content as it was.
static i32 tape_ready() {
    u32 slept = 0;
    while (STOCK_EDITS_BUSY() != 0) {
        if (slept++ == (u32)SETTLE_MS) {
            why = "the unit's edits were at work";
            return OP1F_TAPE_ASK_UNIT_BUSY;
        }
        STOCK_SLEEP(0, 1);
    }
    i32 s = ask_gate();                              // no key comes meanwhile (they are this thread's work), other starts can
    if (s != 0) return s;
    if (W_TRANSPORT != 0) {
        STOCK_TAPE_STOP();
        STOCK_SLEEP(0, 2);                           // a block of audio, as the unit's eject waits
    }
    u32 tries = 0;
    while (STOCK_TAPE_SERVICE(1) != 0)
        if (++tries == (u32)FLUSH_TRIES) {
            why = "the tape's pending work did not end";
            return OP1F_TAPE_ASK_UNIT_BUSY;
        }
    s = ask_gate();
    if (s != 0) return s;
    if (!saver_out()) {
        why = "the tape's settings were still being written";
        return OP1F_TAPE_ASK_UNIT_BUSY;
    }
    STOCK_SAVER_RUN(STOCK_TAPE_SAVER());             // the position, the loop and the rest as they are now, behind the stop
    s = ask_gate();
    if (s != 0) return s;
    if (STOCK_EDITS_BUSY() != 0 || audio_unsaved()) {
        why = "the tape had work of its own again";
        return OP1F_TAPE_ASK_UNIT_BUSY;
    }
    return 0;
}

static void carried_drop() {
    follow_armed = 0;
    for (u32 k = 0; k < (u32)FOLLOWS; ++k)
        if ((carried_there >> k) & 1u) STOCK_JSON_DESTROY(&carried[k]);
    carried_there = 0;
}

static void carry() {                                // the members of the tape left, the worker kept out: nothing else writes them
    const void* root = STOCK_TAPE_ROOT();
    if (((const volatile u8*)root)[KIND_AT] != (u32)KIND_OBJECT) return;
    for (u32 k = 0; k < (u32)FOLLOWS; ++k) {
        if (!STOCK_JSON_HAS(root, FOLLOWED[k])) continue;
        const void* value = STOCK_JSON_MEMBER(root, FOLLOWED[k]);
        u32 kind = ((const volatile u8*)value)[KIND_AT];
        if (kind < (u32)KIND_INT || kind > (u32)KIND_REAL) continue;
        STOCK_JSON_MAKE(&carried[k], 0);
        STOCK_JSON_ASSIGN(&carried[k], value);
        carried_there |= 1u << k;
    }
    follow_armed = 1;
}

// ---------------------------------------------------------------- the undo steps kept (the key thread)

static void copy_words(void* to, const void* from, u32 bytes) {          // upwards: also a move down
    volatile u32* t = (volatile u32*)to;
    const volatile u32* f = (const volatile u32*)from;
    for (u32 n = bytes >> 2; n; --n) *t++ = *f++;
}

static u32 same_words(const void* a, const void* b, u32 bytes) {
    const volatile u32* x = (const volatile u32*)a;
    const volatile u32* y = (const volatile u32*)b;
    for (u32 n = bytes >> 2; n; --n)
        if (*x++ != *y++) return 0;
    return 1;
}

static u32 parts_each(u32* longest) {                // what the parts keep for one record together, and the longest of them
    u32 all = 0;
    *longest = 0;
    for (u32 i = 0; i < (u32)PARTS; ++i) {
        all += parts[i].part.each;
        if (parts[i].part.each > *longest) *longest = parts[i].part.each;
    }
    return all;
}

static u32 room_end(const Room* room) { return room->n != 0 ? room->held[room->n - 1u].at + room->held[room->n - 1u].bytes : 0u; }

static void history_out(Room* room, u32 k) {         // the k-th out of its room: those behind it move down
    u32 at = room->held[k].at;
    for (u32 i = k + 1u; i < room->n; ++i) {
        History h = room->held[i];
        copy_words(room->buffer + at, room->buffer + h.at, h.bytes);
        h.at = at;
        at += h.bytes;
        room->held[i - 1u] = h;
    }
    room->n -= 1u;
}

static Room* history_of(u32 place, u32* k) {
    for (u32 r = 0; r < (u32)ROOMS; ++r)
        for (u32 i = 0; i < rooms[r].n; ++i)
            if (rooms[r].held[i].place == place) {
                *k = i;
                return &rooms[r];
            }
    return 0;
}

static u32 history_forget(u32 place) {               // whether one was held
    u32 k = 0, any = 0;
    while (Room* room = history_of(place, &k)) {
        history_out(room, k);
        any = 1;
    }
    return any;
}

// Any thread that loads a tape: every history out of every room, with one line.
static void histories_drop(const char* because) {
    u32 any = 0;
    unsigned was = op1f_mask();
    for (u32 r = 0; r < (u32)ROOMS; ++r) {
        any += rooms[r].n;
        rooms[r].n = 0;
    }
    op1f_unmask(was);
    if (any) op1f_log(3, ASKS_LOG, 6, "tape undo: the steps held of %u tape%s dropped: %s", any, any == 1u ? "" : "s", because);
}

// The chunks a table of half-words names, marked as record r's in `held`. 0: one is no chunk.
static u32 chunks_named(u8* held, const void* table, u32 entries, u32 r) {
    const volatile unsigned short* chunk = (const volatile unsigned short*)table;
    for (; entries; --entries) {
        u32 c = *chunk++;
        if (c == (u32)MAP_NONE) continue;
        if (c >= (u32)STORE_CHUNKS) return 0;
        held[c] = (u8)(held[c] | (1u << r));
    }
    return 1;
}

// Whether the chunks' bytes are what the records' maps and the parts' tables say, chunk by chunk and record by record: 0, or
// why not. `held` (a byte a chunk) is worked in; `kept`: the parts' bytes, as take_locked has laid them.
static const char* chunks_fit(u8* held, const u8* kept, u32 steps) {
    for (u32 c = 0; c < (u32)STORE_CHUNKS; ++c) ((volatile u8*)held)[c] = 0;
    for (u32 r = 0; r < steps; ++r)
        if (!chunks_named(held, W_RECORDS + r * (u32)RECORD_BYTES, (u32)MAP_ENTRIES, r)) return "the unit's undo was not in a state the base knows";
    for (u32 i = 0; i < (u32)PARTS; ++i) {
        u32 each = parts[i].part.each;
        for (u32 r = 0; each != 0 && r < steps; ++r, kept += each)
            if ((parts[i].part.flags & (u32)OP1F_TAPE_UNDO_CHUNKS) != 0 && !chunks_named(held, kept, each >> 1, r))
                return "what a pack hands over names chunks no tape has";
    }
    u32 missing = 0, others = 0;
    for (u32 c = 0; c < (u32)STORE_CHUNKS; ++c) {
        u32 refs = ((const volatile u8*)W_REFS)[c];
        missing |= (u32)held[c] & ~refs;
        others |= refs & ~(u32)held[c];
    }
    if (missing != 0) return "the unit's undo was not in a state the base knows";
    return others != 0 ? "another pack keeps audio with them and does not hand it over" : 0;
}

// With the tape's lock held: the loaded tape's history into the pack's room. 0, or why it is not kept. `next`: the tape
// about to be loaded, whose history stays; `pushed`: how many older ones had to go for this one.
static const char* take_locked(const Op1fCard* card, u32 next, u32* pushed) {
    u32 place = (u32)W_TAPE;
    i32 steps = W_STEPS, live = W_LIVE;
    history_forget(place);
    if (steps == 1 && live == 0) return 0;           // no step back and none forward: as a load makes it
    if (steps < 1 || steps > (i32)UNDO_RECORDS || live < 0 || live >= steps) return "the unit's undo was not in a state the base knows";
    Room* room = 0;
    for (u32 r = 0; r < (u32)ROOMS; ++r)
        if (rooms[r].card == card) room = &rooms[r];
    if (room == 0) return "the pack lent no room";
    u32 longest, each = parts_each(&longest), records = (u32)steps * (u32)RECORD_BYTES;
    u32 bytes = records + (u32)STORE_CHUNKS + (u32)steps * each;
    if (longest > room->bytes || bytes > room->bytes - longest) return "the pack's room is too small";
    u32 most = room->bytes - longest - bytes;        // where it may begin at the latest
    while (room_end(room) > most) {
        u32 k = room->n != 0 && room->held[0].place == next ? 1u : 0u;
        if (k >= room->n) return "the pack's room is too small for both tapes";
        history_out(room, k);
        *pushed += 1u;
    }
    u32 at = room_end(room);
    u8* to = room->buffer + at;
    u8* kept = to + records + (u32)STORE_CHUNKS;
    for (u32 i = 0; i < (u32)PARTS; ++i)
        for (u32 r = 0; parts[i].part.each != 0 && r < (u32)steps; ++r, kept += parts[i].part.each) parts[i].part.take(r, kept);
    const char* no = chunks_fit(to + records, to + records + (u32)STORE_CHUNKS, (u32)steps);
    if (no != 0) return no;
    copy_words(to, W_RECORDS, records);
    copy_words(to + records, W_REFS, (u32)STORE_CHUNKS);
    History h = { place, at, bytes, (u32)steps, (u32)live, (u32)W_CURSOR, parts_said };
    room->held[room->n] = h;
    room->n += 1u;
    return 0;
}

// Behind tape_ready(), before the tape goes: 0, or the ask's outcome when the tape has work of its own again.
static i32 undo_take(u32 next) {
    const Op1fCard* card = askers[ask_live].card;
    u32 place = (u32)W_TAPE, pushed = 0;
    const char* no = 0;
    STOCK_LOCK(TAPE_LOCK_WORD);
    u32 busy = STOCK_EDITS_BUSY() != 0 || audio_unsaved() ? 1u : 0u;
    if (!busy) no = take_locked(card, next, &pushed);
    STOCK_UNLOCK(TAPE_LOCK_WORD);
    if (busy) {
        why = "the tape had work of its own again";
        return OP1F_TAPE_ASK_UNIT_BUSY;
    }
    if (pushed) op1f_log(2, ASKS_LOG, 6, "tape undo: the steps held of %u other tape%s dropped: the pack's room is full", pushed, pushed == 1u ? "" : "s");
    if (no) op1f_log(2, ASKS_LOG, 6, "tape undo: the steps of the tape in place %u are not kept: %s", place + 1u, no);
    return 0;
}

// Whether record 0, as the unit loaded it, is the live record saved: 0, or what is not the same.
static const char* loaded_differs(const Room* room, const History* h) {
    if (h->parts != parts_said) return "what the packs keep with them is not what it was";      // before the room's end is written: see take_locked
    if (W_STEPS != 1 || W_LIVE != 0) return "the unit's undo was not as a load leaves it";
    const u8* saved = room->buffer + h->at;
    const u8* refs = saved + h->steps * (u32)RECORD_BYTES;
    const u8* part = refs + (u32)STORE_CHUNKS;
    const u8* was = saved + h->live * (u32)RECORD_BYTES;
    if (!same_words(was, W_RECORDS, (u32)CLIPS_AT)) return "the tape is not what it was";
    if (!same_words(was + (u32)CLIP_BITS, W_RECORDS + (u32)CLIP_BITS, (u32)CLIPS >> 3)) return "its clips are not what they were";
    for (u32 c = 0; c < (u32)CLIPS; ++c) {
        u32 at = (u32)CLIPS_AT + c * (u32)CLIP_BYTES;
        if (((was[(u32)CLIP_BITS + (c >> 3)] >> (c & 7u)) & 1u) != 0 && !same_words(was + at, W_RECORDS + at, (u32)CLIP_BYTES))
            return "a clip is not what it was";
    }
    for (u32 c = 0; c < (u32)STORE_CHUNKS; ++c)
        if (((const volatile u8*)W_REFS)[c] != ((refs[c] >> h->live) & 1u)) return "its storage is not used as it was";
    u32 longest;
    parts_each(&longest);
    u8* now = room->buffer + room->bytes - longest;
    for (u32 i = 0; i < (u32)PARTS; ++i) {
        u32 each = parts[i].part.each;
        if (each == 0) continue;
        parts[i].part.take(0, now);
        if (!same_words(part + h->live * each, now, each)) return "what a pack keeps with it is not what it was";
        part += h->steps * each;
    }
    return 0;
}

static void record_back(const Room* room, const History* h, u32 r) {
    const u8* saved = room->buffer + h->at;
    copy_words(W_RECORDS + r * (u32)RECORD_BYTES, saved + r * (u32)RECORD_BYTES, (u32)RECORD_BYTES);
    const u8* part = saved + h->steps * (u32)RECORD_BYTES + (u32)STORE_CHUNKS;
    for (u32 i = 0; i < (u32)PARTS; ++i) {
        u32 each = parts[i].part.each;
        if (each != 0) parts[i].part.put(r, part + r * each);
        part += h->steps * each;
    }
}

// Behind the load: the history held of the tape loaded goes back in. Record 0 is the live one until the saved one, whose content is
// the same, has taken its place; only then is it overwritten.
static void undo_put(u32 place) {
    u32 k = 0;
    Room* room = history_of(place, &k);
    if (room == 0) return;
    const History h = room->held[k];
    STOCK_LOCK(TAPE_LOCK_WORD);
    const char* no = STOCK_EDITS_BUSY() != 0 || audio_unsaved() ? "the tape had work of its own already" : loaded_differs(room, &h);
    if (no == 0) {
        for (u32 r = 1; r < h.steps; ++r) record_back(room, &h, r);
        copy_words(W_REFS, room->buffer + h.at + h.steps * (u32)RECORD_BYTES, (u32)STORE_CHUNKS);
        W_STEPS = (i32)h.steps;
        W_CURSOR = (i32)h.cursor;
        STOCK_UNDO_LIVE((int)h.live);
        record_back(room, &h, 0);
    }
    STOCK_UNLOCK(TAPE_LOCK_WORD);
    history_forget(place);
    if (no) op1f_log(2, ASKS_LOG, 6, "tape undo: the steps held of the tape in place %u dropped: %s", place + 1u, no);
    else op1f_log(3, ASKS_LOG, 6, "tape undo: the tape in place %u has its steps again: %u back, %u forward", place + 1u, h.live, h.steps - 1u - h.live);
}

static i32 loaded_is(u32 place) {
    if (W_TAPE == (i32)place) return OP1F_TAPE_ASK_DONE;
    why = "the unit did not open the tape";
    return OP1F_TAPE_ASK_FAILED;
}

// The blocks a load left behind, put down for the worker.
static void fades_left(void* const* before) {
    u32 set = 0, any = 0;
    while (set < (u32)FADE_SETS && fades_wait[set]) ++set;
    for (u32 i = 0; i < (u32)FADES; ++i) {
        void* block = before[i] != W_FADES[i] ? before[i] : 0;
        if (block == 0) continue;
        any = 1;
        if (set < (u32)FADE_SETS) fades_spent[set][i] = block;
    }
    if (any && set < (u32)FADE_SETS) fades_wait[set] = 1;
    else if (any) op1f_log(2, ASKS_LOG, 8, "tape ask: the unit's background work did not come round in sixteen loads: 19008 bytes of the last tape's stay taken");
}

// The unit's own load with what goes around it: the flag's word for the place the settings are loaded at, the four blocks left
// behind, the history put back.
static i32 load_tape(int place, int fresh) {
    u32 keep = job.flags & (u32)OP1F_TAPE_KEEP_UNDO;
    void* before[FADES];
    for (u32 i = 0; i < (u32)FADES; ++i) before[i] = W_FADES[i];
    keep_armed = keep ? 1u : 0u;
    STOCK_TAPE_LOAD(place, fresh);
    keep_armed = 0;
    fades_left(before);
    i32 s = loaded_is((u32)place);
    if (s != OP1F_TAPE_ASK_DONE) histories_drop("the unit did not open the tape asked for");
    else if (keep) undo_put((u32)place);
    return s;
}

extern "C" void op1f_tape_aside_clear(void) OP1F_NAMED("op1f_tape_aside_clear");

// Before every load of a tape's settings (the base's place at 0x8c0c348c; the key thread, or the main task for the start's
// load), the tape's file read and its members not yet: what a pack said of the tape before is over, the histories held are dropped
// unless an ask with KEEP_UNDO makes the load, and FOLLOW's members go in.
extern "C" void op1f_tape_ask_loading(int fresh) OP1F_NAMED("op1f_tape_ask_loading");
extern "C" void op1f_tape_ask_loading(int fresh) {
    op1f_tape_aside_clear();
    if (!keep_armed || W_TAPE != (i32)job.place) histories_drop("a tape was loaded by other ways");
    if (!follow_armed || fresh != 0 || W_TAPE != (i32)job.place) return;
    for (u32 k = 0; k < (u32)FOLLOWS; ++k)
        if ((carried_there >> k) & 1u) STOCK_TAPE_SET(TAPE_DB, FOLLOWED[k], &carried[k]);
    carried_drop();
}

// The job's label as a text of the firmware: 15 signs at most lie inside the object, so nothing is to be given back.
static void name_place(int place) {
    FwText label;
    for (u32 i = 0; i < 12u; ++i) label.words[i] = 0;
    STOCK_TEXT_MAKE(&label, job.label);
    STOCK_PLACE_LABEL(place, &label);
}

static i32 run_new() {
    int place = STOCK_PLACE_FREE();
    if (place < 0 || place >= (int)PLACES) {
        why = "no place of the tape list is free";
        return OP1F_TAPE_ASK_NO_ROOM;
    }
    i32 s = tape_ready();
    if (s != 0) return s;
    if (job.flags & (u32)OP1F_TAPE_KEEP_UNDO) {
        history_forget((u32)place);                  // of a tape that is there no more
        s = undo_take(NO_PLACE);
        if (s != 0) return s;
    }
    int type = STOCK_TAPE_TYPE();
    job.place = (u32)place;
    STOCK_TAPE_EJECT();
    name_place(place);
    STOCK_TAPE_FORMAT(place, type, 1);
    W_VERSION = 1;
    return load_tape(place, 1);
}

// The disk's free space, with the frames running: what ask_run goes by.
static void disk_look() {
    long long left = STOCK_FREE_SPACE(DISK);
    disk_seen = left < 0 ? 3u : left < (long long)DISK_KB * 1024 ? 2u : 1u;
}

static i32 disk_gate() {
    if (disk_seen == 1) return 0;
    if (disk_seen == 0) { why = "the disk's free space was not read yet"; return OP1F_TAPE_ASK_UNIT_BUSY; }
    why = disk_seen == 2 ? "under 2 MiB is free on the disk" : "the disk's free space could not be read";
    return OP1F_TAPE_ASK_DISK_FULL;
}

static i32 ask_run() {
    i32 s = ask_gate();
    if (s == 0 && stands_still(job.what)) s = disk_gate();
    if (s != 0) return s;
    if (job.what == (u32)OP1F_TAPE_NEW) return run_new();
    if (job.what == (u32)OP1F_TAPE_LOAD) {
        s = tape_ready();
        if (s != 0) return s;
        if (job.flags & (u32)OP1F_TAPE_KEEP_UNDO) {
            s = undo_take(job.place);
            if (s != 0) return s;
        }
        if (job.flags & (u32)OP1F_TAPE_FOLLOW) carry();
        s = load_tape((int)job.place, 0);
        carried_drop();                              // nothing left but for a load that never came to its settings
        return s;
    }
    if (job.what == (u32)OP1F_TAPE_DELETE) {
        if (history_forget(job.place)) op1f_log(3, ASKS_LOG, 6, "tape undo: the steps held of the tape in place %u dropped: it is deleted", job.place + 1u);
        STOCK_PLACE_CLEAR((int)job.place);
        if (!place_there(job.place)) return OP1F_TAPE_ASK_DONE;
        why = "the place still holds its label";
        return OP1F_TAPE_ASK_FAILED;
    }
    name_place((int)job.place);                      // LABEL
    return OP1F_TAPE_ASK_DONE;
}

// The whole part of a real number's word: 0 for one below 1 and for a negative one. And the word of a row's middle, n + 0.5.
static u32 whole_of(u32 word) {
    u32 power = (word >> 23) & 0xffu;
    if ((word >> 31) != 0 || power < 127u) return 0;
    if (power > 150u) return NO_PLACE;
    return ((word & 0x7fffffu) | 0x800000u) >> (150u - power);
}
static u32 middle_of(u32 n) {
    u32 twice = 2u * n + 1u, top = 0;
    while ((twice >> top) > 1u) ++top;
    return ((126u + top) << 23) | ((twice << (23u - top)) & 0x7fffffu);
}

static u8* list_up() {                               // the tape list's object while that mode is on
    u8* list = W_MODE == (u32)MODE_LIST ? W_CONTROLLER : 0;
    return list != 0 && *(const volatile u32*)(list + OBJECT_MODE) == (u32)MODE_LIST ? list : 0;
}

static const u32* list_rows(const u8* list, u32* n) {
    const u32* rows = *(const u32* const volatile*)(list + LIST_ROWS);
    const u32* end = *(const u32* const volatile*)(list + LIST_ROWS_END);
    *n = rows != 0 && end > rows ? (u32)(end - rows) : 0u;
    return rows;
}

// The key thread: the rows of the list on the screen made anew, the highlight on the tape it was on, or on the same row (the
// last one at most) where that tape is gone. What was being named or deleted there is then given up as the list gives it up.
static void list_again() {
    list_stale = 0;
    u8* list = list_up();
    if (list == 0) return;
    volatile u32* highlight = (volatile u32*)(list + LIST_ROW);
    u32 n, row = whole_of(*highlight);
    const u32* rows = list_rows(list, &n);
    u32 place = row < n ? rows[row] : NO_PLACE, at = 0;
    *highlight = middle_of(0);                       // a row that is there, whatever comes
    STOCK_LIST_ROWS(list, 0);
    rows = list_rows(list, &n);
    while (at < n && rows[at] != place) ++at;
    u32 gone = at == n ? 1u : 0u;
    if (gone) at = n == 0 ? 0u : row < n ? row : n - 1u;
    if (at != 0) {
        *highlight = middle_of(at);
        STOCK_LIST_ROWS(list, 0);
    }
    STOCK_LIST_USE(list);
    if (gone && *(const volatile u32*)(list + LIST_STEP) != 0) STOCK_LIST_STEP(list, 0);
}

static u32 at_work() {                               // what a load or a new tape would have to wait for
    if (saver_inside || STOCK_EDITS_BUSY() != 0) return 1;
    return W_TRANSPORT == 0 && op1f_ms() - ask_since < (u32)AUDIO_MS && audio_unsaved() ? 1u : 0u;
}

// The key thread, the frames running: looked at again at the next frame where the unit is at work; else the worker's write of the
// document waited for, and the display thread may stand.
static void make_ready() {
    if (ask_ready) return;
    disk_look();
    if (at_work()) return;
    STOCK_LOCK(DOCUMENT_LOCK_WORD);
    STOCK_UNLOCK(DOCUMENT_LOCK_WORD);
    ask_ready = 1;
}

// At every wake of the key loop (module/build_b55_sounds.cpp), behind the tape write's turn: the ask that waits, whole; a
// LOAD and a NEW only while the display thread stands still. And the list's rows, where they are to be made anew.
extern "C" void op1f_tape_asks_turn(void) OP1F_NAMED("op1f_tape_asks_turn");
extern "C" void op1f_tape_asks_turn(void) {
    if (list_stale) list_again();
    if (ask_live < 0) return;
    if (stands_still(job.what) && !ask_held && !ask_over) {
        make_ready();
        return;
    }
    unsigned was = op1f_mask();
    u32 go = ask_live >= 0 && !ask_running && !ask_over && (ask_held || !stands_still(job.what)) ? 1u : 0u;
    if (go) ask_running = 1;
    op1f_unmask(was);
    if (!go) return;
    why = "";
    i32 s = ask_run();
    if (saver_shut) saver_in();
    if (s == OP1F_TAPE_ASK_DONE) list_again();
    was = op1f_mask();
    ask_result = s;
    ask_over = 1;
    ask_running = 0;
    op1f_unmask(was);
}

// ---------------------------------------------------------------- the display thread

// Once a frame, right before the values unit's frame (module/build_r6d_cards.cpp): the display thread stands still here
// while a LOAD or a NEW runs. The packs are told of the load in the same frame, right behind.
extern "C" void op1f_tape_asks_hold(void) OP1F_NAMED("op1f_tape_asks_hold");
extern "C" void op1f_tape_asks_hold(void) {
    if (ask_live < 0 || ask_over || ask_left_behind || !stands_still(job.what)) return;
    if (!ask_ready && op1f_ms() - ask_since < (u32)READY_MS) {               // the unit's own work first, the frames running
        STOCK_WAKE();
        if (!ask_ready) return;                      // the key thread, of the higher rank, has been there by now
    }
    ask_held = 1;
    STOCK_WAKE();
    for (u32 slept = 0; !ask_over; ++slept) {
        if (slept >= (u32)CLAIM_MS && !ask_running) {
            unsigned was = op1f_mask();
            u32 back = !ask_running && !ask_over ? 1u : 0u;
            if (back) {
                why = "the key thread was at other work";
                ask_result = OP1F_TAPE_ASK_UNIT_BUSY;
                ask_over = 1;
            }
            op1f_unmask(was);
            if (back) break;
        }
        if (slept >= (u32)RUN_MS) {
            ask_left_behind = 1;
            op1f_log(1, ASKS_LOG, 4, "tape ask: the unit is still at it after %u ms: the screen goes on without waiting", (u32)RUN_MS);
            break;
        }
        STOCK_SLEEP(0, 1);
    }
    ask_held = 0;
}

static const char* word_of(u32 what) {
    return what == (u32)OP1F_TAPE_LOAD ? "load" : what == (u32)OP1F_TAPE_NEW ? "new" : what == (u32)OP1F_TAPE_DELETE ? "delete" : "label";
}

// Once a frame, right behind the values unit's frame: an ask that is through is published.
extern "C" void op1f_tape_asks_frame(void) OP1F_NAMED("op1f_tape_asks_frame");
extern "C" void op1f_tape_asks_frame(void) {
    i32 at = ask_live;
    if (at < 0 || !ask_over) return;
    i32 s = ask_result;
    if (s == OP1F_TAPE_ASK_DONE && stands_still(job.what) && op1f_keeps_tape_untold() && ++ask_untold < (u32)TOLD_FRAMES) return;
    const Op1fCard* card = askers[at].card;
    const char* name = card != 0 ? card->name : "?";
    const char* word = word_of(job.what);
    u32 took = ms_since(ask_cycles), place = job.place;
    unsigned was = op1f_mask();
    askers[at].place = place;
    askers[at].state = ask_dropped ? (i32)OP1F_TAPE_ASK_NONE : s;
    ask_live = -1;
    op1f_unmask(was);
    if (s == OP1F_TAPE_ASK_DONE)
        op1f_log(3, ASKS_LOG, 2, "tape ask: '%.16s' done: %s, place %u, %u ms", name, word, place + 1u, took);
    else
        op1f_log(s == OP1F_TAPE_ASK_FAILED ? 1 : 2, ASKS_LOG, 3, "tape ask: '%.16s' not done (%d): %s, place %u: %s, %u ms", name, (int)s, word,
                 place + 1u, why, took);             // place 0: a new tape that came to none
}

static u32 label_taken(const char* label) {          // 1 to 15 printable signs and an end, not the unit's word for no tape
    u32 n = 0;
    for (; n < (u32)LABEL && label[n]; ++n)
        if (label[n] < 0x20 || label[n] > 0x7e) return 0;
    return n > 0 && n < (u32)LABEL && !same_text(label, "(empty)") ? 1u : 0u;
}

static u32 flags_of(u32 what) {
    return what == (u32)OP1F_TAPE_LOAD ? (u32)OP1F_TAPE_FOLLOW | (u32)OP1F_TAPE_KEEP_UNDO : what == (u32)OP1F_TAPE_NEW ? (u32)OP1F_TAPE_KEEP_UNDO : 0u;
}

// Why an ask is refused, or 0.
static const char* ask_refusal(const Op1fCard* card, const Op1fTapeAsk* a) {
    if (slot_calling(card) < 0) return "not from its own frame function";
    if (a == 0 || a->bytes < 32u) return "no record, or one under 32 bytes";
    if (a->what < (u32)OP1F_TAPE_LOAD || a->what > (u32)OP1F_TAPE_LABEL) return "it asks for nothing this base knows";
    if ((a->flags & ~flags_of(a->what)) != 0) return "it names a flag this base does not know there";
    if (a->what != (u32)OP1F_TAPE_NEW && a->place >= (u32)PLACES) return "its place is over 7";
    if ((a->what == (u32)OP1F_TAPE_NEW || a->what == (u32)OP1F_TAPE_LABEL) && !label_taken(a->label))
        return "its label is not 1 to 15 printable signs, or is the unit's word for no tape";
    if (W_RECORDING != 0 || W_TRANSPORT == 1) return "the tape records";
    if (W_TRANSPORT == 3) return "the tape winds";
    if (W_DISK != 0) return "the disk mode is open";
    if (W_TAPE < 0) return "no tape is loaded";
    if ((a->what == (u32)OP1F_TAPE_LOAD || a->what == (u32)OP1F_TAPE_DELETE) && W_TAPE == (i32)a->place) return "that tape is the loaded one";
    return 0;
}

static int asker_of(const Op1fCard* card) {
    for (u32 i = 0; i < (u32)ASKERS; ++i)
        if (askers[i].card == card) return (int)i;
    return -1;
}

extern "C" int op1f_tape_ask(const Op1fCard* card, const Op1fTapeAsk* a) {
    const char* no = ask_refusal(card, a);
    const char* name = card != 0 ? card->name : "?";
    int answer = no != 0 ? (int)OP1F_TAPE_ASK_REFUSED : 0;
    if (answer == 0) {
        unsigned was = op1f_mask();
        int mine = asker_of(card);
        if (ask_live >= 0) {
            answer = OP1F_TAPE_ASK_BUSY;
            no = "an ask waits or runs";
        } else if (op1f_tape_capture_busy()) {
            answer = OP1F_TAPE_ASK_BUSY;
            no = "a capture waits or runs";
        } else if (op1f_tape_write_busy()) {
            answer = OP1F_TAPE_ASK_BUSY;
            no = "a write waits or runs";
        } else {
            for (u32 i = 0; i < (u32)ASKERS && mine < 0; ++i)
                if (askers[i].card == 0 || askers[i].state == OP1F_TAPE_ASK_NONE) mine = (int)i;
            if (mine < 0) {
                answer = OP1F_TAPE_ASK_REFUSED;
                no = "eight other packs keep an ask's state";
            } else {
                job.what = a->what;
                job.place = a->what == (u32)OP1F_TAPE_NEW ? NO_PLACE : a->place;
                job.flags = a->flags;
                for (u32 i = 0; i < (u32)LABEL; ++i) job.label[i] = a->label[i];
                askers[mine].card = card;
                askers[mine].place = job.place;
                askers[mine].state = OP1F_TAPE_ASK_WAITING;
                ask_ready = ask_held = ask_running = ask_over = ask_dropped = 0;
                ask_left_behind = ask_untold = disk_seen = 0;
                ask_since = op1f_ms();
                ask_cycles = CYCLES_NOW();
                ask_live = mine;
            }
        }
        op1f_unmask(was);
    }
    if (answer != 0) {
        op1f_log(2, ASKS_LOG, 1, "tape ask: '%.16s' refused: %s", name, no);
        return answer;
    }
    u32 what = a->what, place = a->place, follows = a->flags & (u32)OP1F_TAPE_FOLLOW;
    if (what == (u32)OP1F_TAPE_NEW) op1f_log(3, ASKS_LOG, 1, "tape ask: '%.16s' taken: new", name);
    else op1f_log(3, ASKS_LOG, 1, "tape ask: '%.16s' taken: %s, place %u%s", name, word_of(what), place + 1u, follows ? ", following" : "");
    STOCK_WAKE();                                    // a delete and a label run now; a load is made ready, and runs at the next frame's hold
    return 0;
}

extern "C" int op1f_tape_ask_state(const Op1fCard* card, unsigned* place) {
    int i = card != 0 ? asker_of(card) : -1;
    if (place) *place = i >= 0 ? askers[i].place : NO_PLACE;
    return i >= 0 ? askers[i].state : (i32)OP1F_TAPE_ASK_NONE;
}

extern "C" void op1f_tape_ask_end(const Op1fCard* card) {
    int i = card != 0 ? asker_of(card) : -1;
    if (i < 0) return;
    u32 withdrawn = 0;
    unsigned was = op1f_mask();
    if (ask_live == i && (ask_running || ask_over)) {
        ask_dropped = 1;                             // it runs, or is through and not yet published: NONE once it is
    } else {
        if (ask_live == i) {
            ask_live = -1;
            withdrawn = 1;
        }
        askers[i].state = OP1F_TAPE_ASK_NONE;
    }
    op1f_unmask(was);
    if (withdrawn) op1f_log(3, ASKS_LOG, 5, "tape ask: '%.16s' withdrawn before its turn: %s, nothing changed", card->name, word_of(job.what));
}

// 1 while an ask waits, runs or is not yet published, for the takes of the capture and the write. Any thread.
extern "C" int op1f_tape_ask_busy(void) OP1F_NAMED("op1f_tape_ask_busy");
extern "C" int op1f_tape_ask_busy(void) {
    return ask_live >= 0 ? 1 : 0;
}

// ---------------------------------------------------------------- the room and the parts of the undo steps

// The room's and the parts' records change under the mask and never while an ask runs: a load from the list drops what a room
// holds on the key thread, which cuts in on this one.
extern "C" int op1f_tape_undo_room(const Op1fCard* card, void* buffer, unsigned bytes) {
    const char* name = card != 0 ? card->name : "?";
    const char* no = 0;
    u32 gone = 0;
    if (slot_calling(card) < 0) no = "not from its own frame function";
    else if (buffer == 0 ? bytes != 0 : ((u32)buffer & 3u) != 0 || bytes < 4u) no = "no buffer, or one not on 4 bytes";
    unsigned was = op1f_mask();
    if (no == 0 && ask_running) no = "an ask runs";
    if (no == 0) {
        Room* mine = 0;
        for (u32 r = 0; r < (u32)ROOMS; ++r)
            if (rooms[r].card == card) mine = &rooms[r];
        for (u32 r = 0; r < (u32)ROOMS && mine == 0 && buffer != 0; ++r)
            if (rooms[r].card == 0) mine = &rooms[r];
        if (mine == 0) {
            if (buffer != 0) no = "four other packs lend one";
        } else if (mine->card != card || mine->buffer != (u8*)buffer || mine->bytes != (bytes & ~3u)) {
            gone = mine->n;                          // the same room said again holds on to what it has
            mine->n = 0;
            mine->card = buffer != 0 ? card : 0;
            mine->buffer = (u8*)buffer;
            mine->bytes = bytes & ~3u;
        }
    }
    op1f_unmask(was);
    if (no) op1f_log(2, ASKS_LOG, 7, "tape undo: '%.16s': the room is refused: %s", name, no);
    if (gone) op1f_log(3, ASKS_LOG, 6, "tape undo: the steps held of %u tape%s dropped: '%.16s' took its room back", gone, gone == 1u ? "" : "s", name);
    return no == 0 ? 1 : 0;
}

extern "C" int op1f_tape_undo_part(const Op1fCard* card, const Op1fTapeUndoPart* part) {
    const char* no = 0;
    Op1fTapeUndoPart said = { 0, 0, 0, 0, 0 };
    if (part != 0) {
        said.bytes = part->bytes;
        said.each = part->each;
        said.take = part->take;
        said.put = part->put;
        if (part->bytes >= 20u) said.flags = part->flags;
    }
    if (slot_calling(card) < 0) no = "not from its own frame function";
    else if (part != 0 && (said.bytes < 16u || said.each == 0 || (said.each & 3u) != 0 || said.each > (u32)PART_MOST || said.take == 0 || said.put == 0))
        no = "its record is under 16 bytes, has no function, or keeps no bytes, over 262144 or no multiple of 4";
    else if ((said.flags & ~(u32)OP1F_TAPE_UNDO_CHUNKS) != 0) no = "it names a flag this base does not know";
    unsigned was = op1f_mask();
    if (no == 0 && ask_running) no = "an ask runs";
    if (no == 0) {
        UndoPart* mine = 0;
        for (u32 i = 0; i < (u32)PARTS; ++i)
            if (parts[i].card == card) mine = &parts[i];
        for (u32 i = 0; i < (u32)PARTS && mine == 0 && part != 0; ++i)
            if (parts[i].card == 0) mine = &parts[i];
        if (mine == 0) {
            if (part != 0) no = "four other packs have one";
        } else if (mine->card != card || mine->part.each != said.each || mine->part.take != said.take || mine->part.put != said.put || mine->part.flags != said.flags) {
            mine->card = part != 0 ? card : 0;
            mine->part = said;
            parts_said += 1u;                        // a history held from before is not put back
        }
    }
    op1f_unmask(was);
    if (no) op1f_log(2, ASKS_LOG, 7, "tape undo: '%.16s': its part is refused: %s", card != 0 ? card->name : "?", no);
    return no == 0 ? 1 : 0;
}

// ---------------------------------------------------------------- hidden, aside, the list on the screen

extern "C" int op1f_tape_hide(const Op1fCard* card, unsigned places) {
    int slot = slot_calling(card);
    if (slot < 0 || (places >> (u32)PLACES) != 0) return 0;
    hides[slot] = (u8)places;
    u32 all = 0;
    for (u32 i = 0; i < (u32)CARDS; ++i) all |= hides[i];
    if (all != hides_all) {
        hides_all = all;
        list_stale = 1;                              // the list on the screen, where it is up: the key thread's
        STOCK_WAKE();
    }
    return 1;
}

extern "C" unsigned op1f_tape_hidden(void) {
    return hides_all;
}

extern "C" void op1f_tape_aside_say(const Op1fCard* card, int aside) {
    int slot = card != 0 ? op1f_cards_slot(card) : -1;
    if (slot < 0 || slot >= (int)CARDS) return;
    u32 bit = 1u << ((u32)slot & 31u);
    unsigned was = op1f_mask();                      // the key thread clears them at a load
    u32 all = asides[(u32)slot >> 5];
    asides[(u32)slot >> 5] = aside != 0 ? all | bit : all & ~bit;
    op1f_unmask(was);
}

extern "C" int op1f_tape_aside(void) {
    u32 any = 0;
    for (u32 i = 0; i < (u32)OP1F_SLOT_WORDS; ++i) any |= asides[i];
    return any != 0 ? 1 : 0;
}

// Every card's word gone: at each load's entry; and the values unit's, right before it tells the packs of a tape load: a word
// said for the tape before, behind the load's own clearing (a pack's function may run on while the key thread loads), does
// not stay.
extern "C" void op1f_tape_aside_clear(void) {
    for (u32 i = 0; i < (u32)OP1F_SLOT_WORDS; ++i) asides[i] = 0;
}

// The rows are the key thread's, which cuts in on the display thread: read whole under the mask, with nothing called. 1 the
// rows, 2 a name being typed, 3 a delete being asked.
extern "C" int op1f_tape_list(unsigned* place) {
    if (place) *place = NO_PLACE;
    if (W_MODE != (u32)MODE_LIST || W_SCREEN != (u32)SCREEN_LIST) return 0;
    u32 found = NO_PLACE;
    int up = 0;
    unsigned was = op1f_mask();
    const u8* list = list_up();
    if (list != 0) {
        u32 step = *(const volatile u32*)(list + LIST_STEP);
        up = step == 1u || step == 2u ? (int)step + 1 : 1;
        u32 n, row = whole_of(*(const volatile u32*)(list + LIST_ROW));
        const u32* rows = list_rows(list, &n);
        if (row < n) found = rows[row];
    }
    op1f_unmask(was);
    if (place) *place = found;
    return up;
}
