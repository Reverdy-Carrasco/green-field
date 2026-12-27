// Base 84: a tape's map takes the good one's place only when it was written whole. Nothing in it is made for one
// pack.
//
// A tape's map (user/tapeNN_map.bin) says which chunks of the unit's audio storage the tape is made of: without it the
// recordings are still there and no tape finds them. The firmware writes it anew into a temporary file beside it, at every
// change once the tape rests and at every unload, and renames that over the good one. It looks at no answer of the write,
// so on a full disk a map cut short took the good one's place.
//
// The swap (op1f_map_swap, at the place 0x8fc22e44, where the firmware renames). The temporary is read back and held
// against the map in memory, byte for byte, its length too. The length alone does not tell: the file system can take a
// write in, find no room for it when the file is closed, answer that all went well, and keep the length; what is missing
// then reads as zeros. Whole: renamed, as the firmware does it. Not whole, or the rename was refused: the temporary is
// removed and the good map stays, with one line in the log. Only a whole temporary beside no map at all is left there: a
// refused rename may have taken the good one away.
//   Who calls: the thread that writes the map, with the tape's lock held, or with no tape loaded (a new tape's first map).
//   So the map in memory is the one just written, and the buffer here has one user at a time.
//
// The handle 0 (op1f_map_open, at the places 0x8fc221da and 0x8d4fb41a, where the firmware opens a map and where a tape's copy does). The disk
// hands out the lowest handle that is free, 0 first, and the firmware takes a 0 for "no file": it leaves the file open,
// begins with an empty layout when it was reading a map, and writes nothing when it was saving one. The log's file holds 0
// as a rule. A start on a full disk cannot make that file: the loaded tape then showed none of its recordings, and the first
// save with room put that empty layout in the good map's place. So a map's file is never handed over with the handle 0: it
// is opened once more, which gives another, and the 0 is closed.
//
// The tape not saved (op1f_tape_unsaved). When the good map does not hold what is in memory, the tape is remembered as not
// saved while it stays loaded: the key thread looks at the disk's free space, has the display thread say DISK FULL: TAPE
// NOT SAVED in the red notice of the heap unit (op1f_notice_say), and every RETRY_MS, once ROOM_KB are free, asks the
// firmware to save the map again, by the byte the firmware's own edits set. So room made on the disk saves the tape by
// itself. A tape unloaded before that keeps its good map, without what was recorded after the disk was full; a line and the
// notice say so. A pack that keeps a file of its own beside the map says the same of it through op1f_tape_unsaved
// (build_r6e_card.h). The map's word and each card's are kept apart: the tape is saved when none of them says it is not.
//
// A new tape and a copy by hand, in the tape list (op1f_map_new, op1f_map_copy, at the two functions' entries). Both write
// a whole map for a place that may still have the map of a tape deleted there, and the copy writes over it without a
// temporary. With less than NEW_KB free neither is begun: the function returns as it does when no place is free, nothing
// is changed, and the notice says DISK FULL. The delete of the last tape makes a new one too; that one goes on, because
// the unit must have a tape.
#include "build_r6e_card.h"
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H                         // so that build_r3_base.h brings the base's shared names, the card's words being r6e's
#endif
#include "build_r3_base.h"                           // OP1F_SLOT_WORDS, the cards' slots

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef void (*LogFn)(int level, const char* file, int line, const char* format, ...);
typedef int (*FileSizeFn)(const char* path);                                 // 0x8c051f9c: -1 when there is no file
typedef int (*FileRemoveFn)(const char* path);                               // 0x8fcbefb4
typedef int (*OpenFn)(const char* path, const char* mode);                   // 0x8fcba988: a handle, -1 when it cannot be opened
typedef int (*ReadFn)(void* buffer, u32 size, u32 count, int handle);        // 0x8fcba954: the count read
typedef void (*CloseFn)(int handle);                                         // 0x8fcba8ac
typedef int (*OpenAtFn)(void* top, const char* path, int flags, int mode);   // 0x8c0a57a0: the disk's own open, a handle from 0 on, -1 for none
typedef int (*RenameFn)(const char* from, const char* to);                   // 0x8c051f88: 1 when it was made
typedef long long (*FreeSpaceFn)(const char* path);                          // 0x8c0a4730: -1 on a failure
typedef int (*PlaceFn)();                                                    // 0x8d4fc91c: the selected tape's place, -1 for none
typedef void (*VoidFn)();
typedef void (*ListFn)(void* list);

#ifdef OP1F_HOST
// The harness's: STOCK_LOG, STOCK_FILE_SIZE, STOCK_FILE_REMOVE, STOCK_OPEN, STOCK_OPEN_AT, STOCK_READ, STOCK_CLOSE, STOCK_RENAME,
// STOCK_FREE_SPACE, STOCK_PLACE_SELECTED, STOCK_WAKE, STOCK_NEW_RUN, STOCK_COPY_RUN, W_RECORDS, W_LIVE, W_LOADED, W_DIRTY.
#else
extern "C" void op1f_log(int level, const char* file, int line, const char* format, ...) asm("op1f_log");
#define STOCK_LOG op1f_log                                   // the log's room (module/build_r32_logroom.cpp) before the firmware's logger
#define STOCK_FILE_SIZE ((FileSizeFn)0x8c051f9cu)
#define STOCK_FILE_REMOVE ((FileRemoveFn)0x8fcbefb4u)
#define STOCK_OPEN ((OpenFn)0x8fcba988u)
#define STOCK_READ ((ReadFn)0x8fcba954u)
#define STOCK_CLOSE ((CloseFn)0x8fcba8acu)
#define STOCK_OPEN_AT ((OpenAtFn)0x8c0a57a0u)
#define STOCK_RENAME ((RenameFn)0x8c051f88u)
#define STOCK_FREE_SPACE ((FreeSpaceFn)0x8c0a4730u)
#define STOCK_PLACE_SELECTED ((PlaceFn)0x8d4fc91cu)
#define STOCK_WAKE ((VoidFn)0x8c0b2530u)                     // the give of the key loop's semaphore
extern "C" u8 op1f_map_new_room[] OP1F_NAMED("op1f_map_new_room");           // module/build_b84_map_whole.s
extern "C" u8 op1f_map_copy_room[] OP1F_NAMED("op1f_map_copy_room");
#define STOCK_NEW_RUN ((ListFn)(void*)op1f_map_new_room)     // the list's new tape, behind the base's place
#define STOCK_COPY_RUN ((ListFn)(void*)op1f_map_copy_room)   // and its copy
#define W_RECORDS ((const volatile u8*)0x84c68d88u)          // the undo's eight records, RECORD_BYTES each: a map's tables first
#define W_LIVE (*(volatile u32*)0x848cff90u)                 // the live record
#define W_LOADED (*(volatile int*)0x848cfcecu)               // the loaded tape's place, -1 none
#define W_DIRTY (*(volatile u8*)0x848cff9cu)                 // 1: the map changed, and is to be saved once the tape rests
#endif

extern "C" int op1f_cards_slot(const Op1fCard* card) OP1F_NAMED("op1f_cards_slot");           // a card's slot, -1 for none (module/build_r6d_cards.cpp)

// The heap unit's notice (module/build_r31_heap.cpp), from the display thread.
extern "C" void op1f_notice_say(const char* words) OP1F_NAMED("op1f_notice_say");

enum { HEAD = 4, TABLES = 4 * 969 * 2, WHOLE = HEAD + TABLES };              // "MB", the version 1, and four tables of 969 half-words
enum { RECORDS = 8, RECORD_BYTES = 0x5690, PIECE = 1024, TEMPORARY_AT = 0x20, DIGITS_AT = 9 };
enum { RETRY_MS = 10000, APART_MS = 5000, ONE_SAVE_MS = 1000, ROOM_KB = 256, NEW_KB = 2048 };
enum { SAY_NOTHING = 0, SAY_FULL = 1, SAY_FULL_TAPE = 2, SAY_TAPE = 3 };
static const u8 HEAD_BYTES[HEAD] = { 'M', 'B', 1, 0 };
static const char DISK[] = "/yaffs2", READ_MODE[] = "rb";
static const char LOG_FILE[] = "../src/main/op1f_map.cpp";
static const char* const WORDS[] = { "", "DISK FULL", "DISK FULL: TAPE NOT SAVED", "TAPE NOT SAVED" };

static u8 piece[PIECE];                                      // the swap's, one user at a time (above)

// The tape not saved. Written by the thread that saves and by the key thread, read by the display thread. `unsaved` last.
static volatile struct {
    int place;                       // the tape's
    u32 unsaved;                     // 1 while its files on the disk do not hold what is in memory
    u32 map;                         // 1 while that is said of the map
    u32 due;                         // 1: the key thread's turn is asked for
    u32 ours;                        // 1: the save that comes is the one the base asked for
    u32 heard;                       // 1: that save had a word already, and what comes until heard_ms is the same save's
    u32 heard_ms;
    u32 tried;                       // 1: such a save failed too
    u32 said;                        // 1: the notice was asked for since the last failure of the firmware's own save
    u32 words;                       // what the display thread says next, SAY_NOTHING for none
} kept;
static volatile u32 packs[OP1F_SLOT_WORDS];                  // the cards that say it of a file of their own, a bit a slot
static u32 next_ms;                                          // the display thread's: when the next turn is asked for
static u32 counting;                                         // 1 while next_ms holds
static u32 apart_ms;                                         // the key thread's: no save is asked for before it
static u32 apart;                                            // 1 while apart_ms holds
static u32 zeros;                                            // the maps opened again

// Whether the file is the map in memory, whole.
static int is_the_map(const char* path) {
    u32 live = W_LIVE;
    if (live >= (u32)RECORDS || STOCK_FILE_SIZE(path) != (int)WHOLE) return 0;
    const volatile u8* tables = W_RECORDS + live * (u32)RECORD_BYTES;
    int handle = STOCK_OPEN(path, READ_MODE);
    if (handle < 0) return 0;
    int same = 1;
    for (u32 at = 0; same && at < (u32)WHOLE; at += PIECE) {
        u32 count = (u32)WHOLE - at < (u32)PIECE ? (u32)WHOLE - at : (u32)PIECE;
        if (STOCK_READ(piece, 1, count, handle) != (int)count) { same = 0; break; }
        for (u32 i = 0; i < count; ++i) {
            u32 k = at + i;
            if (piece[i] != (k < (u32)HEAD ? HEAD_BYTES[k] : tables[k - (u32)HEAD])) { same = 0; break; }
        }
    }
    STOCK_CLOSE(handle);
    return same;
}

// One word of a tape's files, from the thread that writes them: of the map (slot -1) or of a card's own.
static void word(int place, int slot, int unsaved) {
    int known = kept.unsaved && kept.place == place;
    u32 at = slot < 0 ? 0u : (u32)slot >> 5, bit = slot < 0 ? 0u : 1u << ((u32)slot & 31u);
    if (!unsaved) {
        if (!known) return;
        if (slot < 0) kept.map = 0; else packs[at] &= ~bit;
        u32 any = kept.map;
        for (u32 i = 0; i < (u32)OP1F_SLOT_WORDS; ++i) any |= packs[i];
        if (any) return;
        kept.unsaved = 0;
        STOCK_LOG(2, LOG_FILE, 1, "tape %d: its map on the disk is up to date again", place + 1);
        return;
    }
    if (place != W_LOADED) {                                 // a new tape's first map: no tape is loaded that could be saved later
        kept.words = SAY_FULL;
        return;
    }
    if (!known) {
        kept.unsaved = 0;
        kept.place = place;
        kept.map = kept.ours = 0;
        for (u32 i = 0; i < (u32)OP1F_SLOT_WORDS; ++i) packs[i] = 0;
    }
    if (slot < 0) kept.map = 1; else packs[at] |= bit;
    u32 now = op1f_ms();
    if (kept.ours && (!kept.heard || (int)(now - kept.heard_ms) < 0)) {      // the base's own try: no second notice
        if (!kept.heard) { kept.heard_ms = now + (u32)ONE_SAVE_MS; kept.heard = 1; }
        kept.tried = 1;
        kept.due = !kept.said;
    } else {
        kept.ours = kept.tried = kept.said = 0;
        kept.due = 1;
    }
    kept.unsaved = 1;
}

extern "C" void op1f_tape_unsaved(const Op1fCard* card, int place, int unsaved) {
    int slot = card != 0 ? op1f_cards_slot(card) : -1;
    if (slot >= 0 && slot < (int)OP1F_SLOT_WORDS * 32) word(place, slot, unsaved);
}

// In place of the firmware's rename, with the good map's path; the temporary's stands TEMPORARY_AT bytes behind it.
extern "C" void op1f_map_swap(const char* path) OP1F_NAMED("op1f_map_swap");
extern "C" void op1f_map_swap(const char* path) {
    const char* made = path + TEMPORARY_AT;
    int place = (path[DIGITS_AT] - '0') * 10 + (path[DIGITS_AT + 1] - '0') - 1;
    int whole = is_the_map(made);
    if (whole && STOCK_RENAME(made, path) != 0) {
        word(place, -1, 0);
        return;
    }
    int size = STOCK_FILE_SIZE(made), held = is_the_map(path), there = STOCK_FILE_SIZE(path) >= 0;
    if (size >= 0 && (there || !whole)) STOCK_FILE_REMOVE(made);
    if (held || !kept.unsaved || !kept.map || kept.place != place)           // once while it stays so: a recording has a save at every piece
        STOCK_LOG(2, LOG_FILE, 2, "tape %d: its new map %s (%d of %d bytes): %s", place + 1,
                  whole ? "could not take the old one's place" : size == (int)WHOLE ? "is not what is in memory" : "was not written whole",
                  size < 0 ? 0 : size, (int)WHOLE,
                  held ? "the one on the disk is kept, and holds the same" : there ? "the one on the disk is kept" : "there is none on the disk");
    word(place, -1, whole || !held);                         // a refused rename is tried again, whatever the path shows now
}

// In place of the disk's open, where the firmware opens a map: to read it, to write it, and to copy a tape.
extern "C" int op1f_map_open(void* top, const char* path, int flags, int mode) OP1F_NAMED("op1f_map_open");
extern "C" int op1f_map_open(void* top, const char* path, int flags, int mode) {
    int handle = STOCK_OPEN_AT(top, path, flags, mode);
    if (handle != 0) return handle;
    handle = STOCK_OPEN_AT(top, path, flags, mode);
    STOCK_CLOSE(0);
    if (zeros++ == 0) STOCK_LOG(2, LOG_FILE, 5, "%s: its handle was 0, which the firmware takes for no file: opened again as %d", path, handle);
    return handle;
}

// The key thread's turn, at every wake of the key loop (module/build_b55_sounds.cpp).
extern "C" void op1f_map_turn(void) OP1F_NAMED("op1f_map_turn");
extern "C" void op1f_map_turn(void) {
    if (!kept.unsaved || !kept.due) return;
    kept.due = 0;
    int full = STOCK_FREE_SPACE(DISK) < (long long)ROOM_KB * 1024;                 // unreadable counts as full
    int gone = W_LOADED != kept.place;
    if (!kept.said && (full || kept.tried || gone)) {
        kept.said = 1;
        kept.words = full ? SAY_FULL_TAPE : SAY_TAPE;
    }
    if (gone) {
        kept.unsaved = 0;
        STOCK_LOG(2, LOG_FILE, 3, "tape %d: unloaded as its last whole map has it, without what came after", kept.place + 1);
        return;
    }
    u32 now = op1f_ms();
    if (full || (apart && (int)(now - apart_ms) < 0)) return;
    apart_ms = now + (u32)APART_MS;
    apart = 1;
    kept.heard = 0;
    kept.ours = 1;
    W_DIRTY = 1;
}

// Once a frame, before the heap unit's notice (module/build_r2_measure.cpp): the words said, the turn asked for.
extern "C" void op1f_map_frame(void) OP1F_NAMED("op1f_map_frame");
extern "C" void op1f_map_frame(void) {
    u32 words = kept.words;
    if (words != SAY_NOTHING) {
        kept.words = SAY_NOTHING;
        op1f_notice_say(WORDS[words]);
    }
    if (!kept.unsaved) { counting = 0; return; }
    u32 now = op1f_ms();
    if (!counting || (int)(now - next_ms) >= 0 || W_LOADED != kept.place) {        // at once when the tape is unloaded
        if (counting) kept.due = 1;
        counting = 1;
        next_ms = now + (u32)RETRY_MS;
    }
    if (kept.due) STOCK_WAKE();
}

static int no_room(const char* what) {
    long long left = STOCK_FREE_SPACE(DISK);
    if (left >= (long long)NEW_KB * 1024) return 0;
    STOCK_LOG(2, LOG_FILE, 4, "%s: not begun, %d KiB free on the disk, under %d", what, left < 0 ? -1 : (int)(left >> 10), (int)NEW_KB);
    kept.words = SAY_FULL;
    return 1;
}

// At the entries of the tape list's new tape and of its copy: the list in R0, as the firmware hands it.
extern "C" void op1f_map_new(void* list) OP1F_NAMED("op1f_map_new");
extern "C" void op1f_map_new(void* list) {
    if (STOCK_PLACE_SELECTED() != -1 && no_room("a new tape")) return;
    STOCK_NEW_RUN(list);
}

extern "C" void op1f_map_copy(void* list) OP1F_NAMED("op1f_map_copy");
extern "C" void op1f_map_copy(void* list) {
    if (no_room("a copy of a tape")) return;
    STOCK_COPY_RUN(list);
}
