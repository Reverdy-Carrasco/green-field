// Base 86: room in the unit's list of what can be saved, made early. Nothing in it is made for one pack.
//
// From regguard, a pack by atticusmas (https://github.com/atticusmas/open-field-regguard), who found the stop, replayed it in
// his emulator and ran the pack on his own unit (open-field issue 115); the look at the background worker is his too. MIT
// License, Copyright (c) 2026 atticusmas: the notice is in builder/regguard.LICENSE, and THIRD-PARTY.md says what came from it.
//
// What it prevents. The unit saves changed sounds and settings in the background: its background worker goes through a
// list of everything that can be saved. After a start that list is nearly full, and the finger and the pattern
// sequencer join it only when they are first used. A list that is full moves to a bigger block, and a worker that is in
// the middle of a long save (a drum sound with a long recording) goes on reading the old one: the unit stops. So shift +
// T1 in the sequencer, soon after a drum sound was changed, could stop it.
//
// What it does (op1f_save_list_frame, once a frame from the base's frame function, on the display thread, until it is
// finished): once a start, while the worker rests, it moves the list itself to a bigger block of the firmware's heap,
// with ROOM_MADE places free, and gives the old block back. The list then has room for the rest of the session. It holds
// the same entries in the same order; nothing is asked of a sequencer, no setting is read, nothing is written to the
// disk, and no place of the firmware is changed for it.
//
// When. The base's first frame comes after the start's last step, so the settings are read and the sounds loaded. From
// there it waits until the worker rested in RESTED frames in a row with the disk mode closed; a frame in which the
// worker is busy or the disk mode is open begins the count again. After TRIES frames in all without it (those with the
// disk mode open not counted) it gives up and says so: the unit is then as it was without this part.
//
// When not. With ROOM_ENOUGH places free the list is left alone (a pack that does the same, regguard itself, came
// first). So is one of more than LIST_MOST entries, which would hold the interrupts off too long. And the heap keeps
// HEAP_KEPT beyond the block, or the list is left alone: its allocator never answers "no room", it stops the unit.
//
// Who else holds the list, and why the move is safe for them. The firmware has three users of it, and each looks the list up
// anew when it begins:
//   - the worker, for as long as a save takes. It alone runs below the display thread, so it is seen resting or not, and
//     while it rests it holds nothing of the list;
//   - what joins the list, and what leaves it. Those run on this thread or on threads above it, and wait for nothing on the
//     way but the heap's lock, which a joining of a full list asks for in its middle.
// What can come between, while this thread asks for its block: a joining or a leaving that is over, a job for the worker,
// and a joining that is not over: a thread above that waited for the lock this thread held is ready once the lock is given,
// but does not cut in at once, so this thread runs on with that joining half done and the list's words still the old
// ones. So the block is taken first, and then, with the interrupts off, everything is looked at again: the disk mode, the
// worker, the list's three words, which must be those the block was made for, and that no thread above this one is ready
// to run. Only then are the entries copied and the words set, in the same stretch: about a hundred words after a start,
// LIST_MOST at the most. Anything else: the new block is given back and it is tried again at a later quiet frame.
//
// What it may wait for: the heap's lock, for as long as another thread's call of the heap takes, as every other
// request of the display thread for memory. No division, no runtime. Compiled for the PC with OP1F_HOST defined, by a
// harness (tools/tests/host/save_list_test.cpp) that defines the stand-ins named below before it takes this file in.

typedef unsigned int u32;

typedef void* (*NewFn)(u32 bytes);                                          // 0x8d4e63bc: never 0
typedef void (*FreeFn)(void* memory);                                       // 0x8d4e63cc

extern "C" unsigned op1f_heap_room(unsigned* largest) asm("op1f_heap_room");   // module/build_r31_heap.cpp
#ifdef OP1F_HOST
// The harness's: RD32, WR32, MASK_OFF, MASK_ON, op1f_log, op1f_heap_room, STOCK_NEW, STOCK_FREE.
#else
extern "C" void op1f_log(int level, const char* file, int line, const char* format, ...) asm("op1f_log");
#define RD32(a) (*(const volatile u32*)(a))
#define WR32(a, v) (*(volatile u32*)(a) = (v))
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#define STOCK_NEW ((NewFn)0x8d4e63bcu)                       // the allocator, the one the list's own block is from
#define STOCK_FREE ((FreeFn)0x8d4e63ccu)
#endif

static const char LOG_FILE[] = "../src/main/op1f_save_list.cpp";
static const u32 LIST_MADE = 0x84d21090u;                    // not 0 once the list is there (its first byte)
static const u32 LIST = 0x84d21098u;                         // the list: +4 its first entry, +8 its end, +0xc the end of its room
static const u32 DISK_OPEN = 0x84d25bccu;                    // not 0 while the disk mode is open
static const u32 WORKER = 0x849350d0u;                       // the background worker's task: +0 where its registers are kept, +52 its name
static const u32 WORKER_NAME = 0x6f576742u;                  // "BgWo", the name's first four letters
static const u32 RESTS_IN = 0x8c04fea2u;                     // the address a task that waits goes on from
static const u32 RESTS_FOR = 0x8d4eadfeu;                    // and the one the worker's own wait for a job answers to
static const u32 READY = 0x11802f34u;                        // a bit for each priority that has a thread ready to run
enum { ABOVE = 3 };                                          // the first priority above the display thread's
enum { KEPT_PC = 0xac, KEPT_FP = 0x18, MEMORY = 0x84000000, MEMORY_END = 0x90000000 };
enum { RESTED = 30, TRIES = 36000 };                         // half a second; ten minutes, for an owner who plays from the start on
enum { ROOM_ENOUGH = 16, ROOM_MADE = 48, LIST_MOST = 256 };  // places; places; entries
enum { HEAP_KEPT = 1 << 20 };                                // what the heap's largest free piece keeps, as for the cards' tables

static struct {
    u32 finished;                                            // 1 once there is nothing more to do in this start
    u32 rested;                                              // frames in a row the worker rested in
    u32 tries;                                               // frames looked at
} at;

static int in_memory(u32 a) { return a >= (u32)MEMORY && a < (u32)MEMORY_END && (a & 3u) == 0; }

// 1 while the background worker waits for its next job.
static int worker_rests() {
    if (RD32(WORKER + 52u) != WORKER_NAME) return 0;
    u32 kept = RD32(WORKER);
    if (!in_memory(kept) || RD32(kept + (u32)KEPT_PC) != RESTS_IN) return 0;
    u32 frame = RD32(kept + (u32)KEPT_FP);
    return in_memory(frame) && RD32(frame + 4u) == RESTS_FOR;
}

// 1 while no thread above the display thread is ready: none of them is in the middle of a joining.
static int none_above_ready() { return (RD32(READY) >> (u32)ABOVE) == 0; }

extern "C" void op1f_save_list_frame() asm("op1f_save_list_frame");
extern "C" void op1f_save_list_frame() {
    if (at.finished) return;
    if (RD32(DISK_OPEN) != 0) { at.rested = 0; return; }
    u32 first = RD32(LIST + 4u), end = RD32(LIST + 8u), top = RD32(LIST + 12u);
    u32 entries = (end - first) >> 2, places = (top - first) >> 2;
    if (at.tries == (u32)TRIES) {
        at.finished = 1;
        op1f_log(2, LOG_FILE, 1, "save list: no quiet moment in %u frames: left as it is, %u of %u", at.tries, entries, places);
        return;
    }
    ++at.tries;
    if ((RD32(LIST_MADE) & 0xffu) == 0 || !worker_rests()) { at.rested = 0; return; }
    if (at.rested < (u32)RESTED) { ++at.rested; return; }
    if (places - entries >= (u32)ROOM_ENOUGH || entries > (u32)LIST_MOST) {
        at.finished = 1;
        op1f_log(3, LOG_FILE, 2, "save list: %u of %u, %s: left as it is (frame %u)", entries, places, entries > (u32)LIST_MOST ? "too long to move" : "room enough", at.tries);
        return;
    }
    u32 bytes = (entries + (u32)ROOM_MADE) << 2;
    unsigned largest = 0;
    op1f_heap_room(&largest);
    if (largest < bytes + (u32)HEAP_KEPT) {
        at.finished = 1;
        op1f_log(2, LOG_FILE, 3, "save list: the heap is low, its largest free piece %u KiB: left as it is, %u of %u (frame %u)", largest >> 10, entries, places, at.tries);
        return;
    }
    u32 block = (u32)STOCK_NEW(bytes);
    u32 back = block;                                        // the block that is given back: the new one, or the old one after the move
    u32 mask;
    MASK_OFF(mask);
    if (RD32(DISK_OPEN) == 0 && worker_rests() && none_above_ready() && RD32(LIST + 4u) == first && RD32(LIST + 8u) == end
        && RD32(LIST + 12u) == top) {
        for (u32 i = 0; i < end - first; i += 4u) WR32(block + i, RD32(first + i));
        WR32(LIST + 4u, block);
        WR32(LIST + 8u, block + (end - first));
        WR32(LIST + 12u, block + bytes);
        back = first;
    }
    MASK_ON(mask);
    STOCK_FREE((void*)back);
    if (back == block) { at.rested = 0; return; }
    at.finished = 1;
    op1f_log(3, LOG_FILE, 4, "save list: moved in a quiet moment, %u of %u before, %u of %u now (frame %u)", entries, places, entries, entries + (u32)ROOM_MADE, at.tries);
}
