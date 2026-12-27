// Base 72: a write into a tape track. A pack hands frames of its own for one of tape tracks 1 to 4 over a range, from
// its frame function (op1f_tape_write); the key thread writes them at its next turn, as one step of the unit's own
// undo (op1f_tape_write_state, op1f_tape_write_end). module/build_r6e_card.h, "Base 72: a write into a tape track",
// says the interface and its rules.
//
// Where it meets the firmware. It takes no place of its own: its turn rides the sound files' place in the key loop
// (module/build_b55_sounds.cpp, op1f_sounds_key_turn calls op1f_tape_write_turn at every wake of the key loop), and a
// take wakes the key loop with the firmware's own give of its semaphore (0x8c0b2530), as the sound files' queue does.
// The turn follows the unit's undo key (0x8c0c3c6e) and its drop (0x8f00ac36, the copy 0x8f02112a), in this order:
//   1. The gate, by words: the loaded tape the one at the take and the disk mode shut, else LEFT; the tape standing
//      (transport 0, its speed and the previous block's speed 0: no block is read) and not recording, else MOVED. Then
//      the unit's edit queue idle (0x8f00bfbc answers 0), else UNIT_BUSY.
//   2. The flush: 0x8f01f6b8(1) until it answers 0, at most FLUSH_TRIES calls (else UNIT_BUSY, nothing changed).
//   3. The tape's lock (the word 0x84c62214, taken by 0x8fca825a, given back by 0x8fca8272), held to the end. Under
//      it, before anything changes: the gate's words read again (LEFT, MOVED); the edit queue asked again (an edit
//      the unit queued while the flush ran: UNIT_BUSY); the 24 records at 0x84c68ae8 read, and any with its byte at
//      +2 or its half-word at +4 not 0 (the tape holds audio not yet saved): UNIT_BUSY.
//   4. The room: n = the chunks (16,384 frames of a track) the range touches; the reference bytes' chunks with no bit
//      of the live record (free, or held only by other records, which the undo step may let go) must be n or more,
//      else ROOM. Then a mark of ours in the live record's tag, the undo step begun (0x8fc23128(k, -1): k = 0 when the
//      free chunks, a reference byte of 0, already number n, else n), and the mark looked for on the record below
//      the new live one: there, the step began (that tag put back as it was); not there, another pack's hook
//      swallowed it (the live record's tag put back, UNIT_BUSY).
//   5. The write through 0x8f01f728(track, frame x 8, frames x 8, frames), a chunk at a time; an answer short of the
//      bytes asked: one step back (0x8fc231a4), FAILED.
//   6. The two calls the unit's own edits make after theirs, after every write: 0x8fc218f8(from, from + frames) and
//      0x8fc2337c(from, from + frames, loop in, loop out, 1 << track).
//   7. The lock given back. DONE.
//
// The words it reads, all of OS 1.7.3; it writes one: the tag of a record, for the length of the step's call.
//   0x11905a04   the transport: 0 stopped, 1 recording, 2 playing, 3 winding
//   0x11905a0c   the tape's speed (0 once it stands)
//   0x11905a74   the speed of the block before (0 once it stands)
//   0x848ce538   a byte, not 0 while the tape records
//   0x848cfcec   the loaded tape's index (-1: none): a change means another tape
//   0x84d25bcc   0 while the disk mode is shut
//   0x84c62220   the loop's first frame; 0x84c62224 the frame after its last
//   0x84c68d88   the undo step's records: 8 of 22,160 bytes, the word at +0x568c of each its tag
//   0x848cff90   the live record's index, 0 to 7
//   0x84c94208   8,192 bytes, one a chunk of the tape's storage: bit r set while record r holds it, 0 while free
//   0x84c68ae8   24 records of 28 bytes: a byte at +2 and a half-word at +4 of each, all 0 when the tape holds no
//                audio not yet saved (found where 0x8fc217a0 and 0x8fc218f8 read them)
//
// Threads: op1f_tape_write and op1f_tape_write_end on the display thread (the pack's frame function); the turn on the
// key thread; op1f_tape_write_state and op1f_tape_write_busy (the capture's take asks it) on any. The take and the end
// change the shared words inside op1f_mask's section; the turn claims the waiting write inside one (`running`), runs it
// unmasked, and stores its outcome inside another.
// An end while the key thread runs the write cannot stop it: the state stays WAITING until it is over, then NONE.
// Compiled for the PC with OP1F_HOST defined, by a harness (tools/tests/host/tape_write_test.cpp) that defines the
// stand-ins named below before it takes this file in.

#include "build_r6e_card.h"

typedef unsigned int u32;
typedef int i32;
typedef unsigned char u8;

// The firmware's calls, as their callers in the listing make them (the undo key 0x8c0c3c6e, the drop 0x8f00ac36 and
// its copy 0x8f02112a, the chunks' reload 0x8fc2185a): the first three arguments in R0 to R2, the rest on the stack.
typedef int (*EditsBusyFn)();                                   // 0 while the unit's edit queue is idle
typedef int (*TapeServiceFn)(int flush);                        // (1): not 0 while work is left; takes the tape's lock itself
typedef void (*TapeLockFn)(void* lock);                         // the lock's word, not its value
typedef void (*UndoBeginFn)(int chunks, int tag);               // the step begun: (chunks that must be free, or 0; -1)
typedef int (*UndoStepFn)(int* first, int* last);               // one step back: 1, or 0 at the first record; both may be 0
typedef int (*TrackWriteFn)(int track, u32 offset, u32 bytes, const int* frames);   // the fourth on the stack: the bytes written
typedef void (*ChunksStaleFn)(int from, int to);                // frames: the first and the one after the last
typedef void (*EdgesStaleFn)(int from, int to, int loop_in, int loop_out, u32 tracks);   // the fourth and fifth on the stack
typedef void (*WakeFn)();

// The capture's (module/build_b71_tape_capture.cpp): 1 while a capture waits or runs. Any thread.
extern "C" int op1f_tape_capture_busy(void) OP1F_NAMED("op1f_tape_capture_busy");
extern "C" int op1f_tape_ask_busy(void) OP1F_NAMED("op1f_tape_ask_busy");   // a pack's ask for a tape (module/build_b83_tape_asks.cpp)

#ifdef OP1F_HOST
extern "C" volatile i32 mock_tape_speed, mock_tape_transport, mock_tape_loop_in, mock_tape_loop_out, mock_tape_index,
    mock_disk_mode, mock_tape_speed_before, mock_undo_current;
extern "C" volatile u8 mock_tape_recording;
extern "C" u32 mock_undo_records[], mock_undo_refs[], mock_tape_held[];
extern "C" i32 mock_tape_lock_word;
extern "C" int mock_edits_busy();
extern "C" int mock_tape_service(int flush);
extern "C" void mock_tape_lock(void* lock);
extern "C" void mock_tape_unlock(void* lock);
extern "C" void mock_undo_begin(int chunks, int tag);
extern "C" int mock_undo_step(int* first, int* last);
extern "C" int mock_track_write(int track, u32 offset, u32 bytes, const int* frames);
extern "C" void mock_chunks_stale(int from, int to);
extern "C" void mock_edges_stale(int from, int to, int loop_in, int loop_out, u32 tracks);
extern "C" void mock_wake();
#define W_SPEED mock_tape_speed
#define W_TRANSPORT mock_tape_transport
#define W_RECORDING mock_tape_recording
#define W_LOOP_IN mock_tape_loop_in
#define W_LOOP_OUT mock_tape_loop_out
#define W_TAPE mock_tape_index
#define W_DISK mock_disk_mode
#define W_PREV_SPEED mock_tape_speed_before
#define W_CURRENT mock_undo_current
#define W_RECORDS ((volatile u8*)mock_undo_records)
#define W_REFS ((volatile u8*)mock_undo_refs)
#define W_HELD ((volatile u8*)mock_tape_held)
#define TAPE_LOCK_WORD ((void*)&mock_tape_lock_word)
#define STOCK_EDITS_BUSY mock_edits_busy
#define STOCK_TAPE_SERVICE mock_tape_service
#define STOCK_TAPE_LOCK mock_tape_lock
#define STOCK_TAPE_UNLOCK mock_tape_unlock
#define STOCK_UNDO_BEGIN mock_undo_begin
#define STOCK_UNDO_STEP mock_undo_step
#define STOCK_TRACK_WRITE mock_track_write
#define STOCK_CHUNKS_STALE mock_chunks_stale
#define STOCK_EDGES_STALE mock_edges_stale
#define STOCK_WRITE_WAKE mock_wake
#else
#define W_SPEED (*(volatile i32*)0x11905a0cu)          // its speed: 0x08000000 normal forward
#define W_TRANSPORT (*(volatile i32*)0x11905a04u)      // 0 stopped, 1 recording, 2 playing, 3 winding
#define W_RECORDING (*(volatile u8*)0x848ce538u)       // not 0 while the tape records
#define W_LOOP_IN (*(volatile i32*)0x84c62220u)        // the loop's first frame
#define W_LOOP_OUT (*(volatile i32*)0x84c62224u)       // the frame after its last
#define W_TAPE (*(volatile i32*)0x848cfcecu)           // the loaded tape's index, -1 none
#define W_DISK (*(volatile i32*)0x84d25bccu)           // 0 while the disk mode is shut
#define W_PREV_SPEED (*(volatile i32*)0x11905a74u)     // the speed of the block before: 0 once the tape stands
#define W_CURRENT (*(volatile i32*)0x848cff90u)        // the live record's index, 0 to 7
#define W_RECORDS ((volatile u8*)0x84c68d88u)          // the undo step's records, RECORD_BYTES each
#define W_REFS ((volatile u8*)0x84c94208u)             // a byte a chunk of the tape's storage, bit r: record r holds it
#define W_HELD ((volatile u8*)0x84c68ae8u)             // HELD_RECORDS of HELD_BYTES: +2 and +4 all 0, no audio unsaved
#define TAPE_LOCK_WORD ((void*)0x84c62214u)            // the tape's lock: its word, handed to the lock's take and give
#define STOCK_EDITS_BUSY ((EditsBusyFn)0x8f00bfbcu)            // the unit's edit queue: 0 idle (the undo key's test)
#define STOCK_TAPE_SERVICE ((TapeServiceFn)0x8f01f6b8u)        // (1) until 0: the undo key's flush
#define STOCK_TAPE_LOCK ((TapeLockFn)0x8fca825au)              // (lock word): waits as long as it takes
#define STOCK_TAPE_UNLOCK ((TapeLockFn)0x8fca8272u)            // (lock word)
#define STOCK_UNDO_BEGIN ((UndoBeginFn)0x8fc23128u)            // (chunks, -1): the drop's call before its copy
#define STOCK_UNDO_STEP ((UndoStepFn)0x8fc231a4u)              // (&first, &last): the undo key's step back
#define STOCK_TRACK_WRITE ((TrackWriteFn)0x8f01f728u)          // (track, frame x 8, frames x 8, frames): the drop copy's write
#define STOCK_CHUNKS_STALE ((ChunksStaleFn)0x8fc218f8u)        // (from, to): the drop copy's last call
#define STOCK_EDGES_STALE ((EdgesStaleFn)0x8fc2337cu)          // (from, to, loop in, loop out, tracks): the reload's call
#define STOCK_WRITE_WAKE ((WakeFn)0x8c0b2530u)                 // the give of the key loop's semaphore [0x8497c7e8]
#endif

static const char WRITE_LOG[] = "../src/main/op1f_tape_write.cpp";
enum { WRITERS = 8,                                  // the cards whose state is kept
       UNDO_RECORDS = 8, RECORD_BYTES = 22160, RECORD_TAG = 0x568c,
       STORE_CHUNKS = 8192,                          // the reference bytes: the chunks of the tape's storage
       CHUNK_SHIFT = 14,                             // a chunk: 16,384 frames of a track
       FLUSH_TRIES = 256,                            // the flush's calls at most
       HELD_RECORDS = 24, HELD_BYTES = 28,           // the records at W_HELD
       HELD_PENDING = 2, HELD_MASK = 4 };            // in each: a byte and a half-word, both 0 when its audio is saved
static const i32 WRITE_MARK = 0x0f1e0249;            // the tag's mark: a value the unit never stores there (-1 or a frame)
static const u32 WRITE_END = (u32)OP1F_TAPE_FRAMES;
static_assert(sizeof(Op1fTapeWrite) == 24, "the write's record is 24 bytes");

const char op1f_tape_write_1 = 1;                    // the mark: its address is not 0 on base 72 on

// A card's record: its state. One write at a time waits or runs: `write_live` names its record while it does.
struct Writer {
    const Op1fCard* card;
    volatile i32 state;
};
static Writer writers[WRITERS];
static volatile i32 write_live = -1;                 // the record whose write waits or runs; -1 none
static volatile u32 write_running;                   // the key thread has claimed it
static volatile u32 write_dropped;                   // its card ended it while it ran: NONE once it is over

// The write taken: a copy of the pack's record, written by the take while no write waits or runs.
static struct {
    u32 track, from, frames, tape;
    const int* buffer;
} job;
// What the turn found, for its line.
static struct {
    const char* why;
    u32 at;                                          // the frame a short write began at
    int answer;                                      // the short write's answer
} told;

static volatile i32* tag_of(u32 record) { return (volatile i32*)(W_RECORDS + record * (u32)RECORD_BYTES + (u32)RECORD_TAG); }

// 1 when the tape holds audio not yet saved: a record at W_HELD with its byte at +2 or its half-word at +4 not 0.
static u32 audio_unsaved() {
    for (u32 r = 0; r < (u32)HELD_RECORDS; ++r) {
        volatile u8* held = W_HELD + r * (u32)HELD_BYTES;
        if (held[HELD_PENDING] != 0 || *(volatile unsigned short*)(held + HELD_MASK) != 0) return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- the key thread's turn

// Step 1's words (read again under the lock): 0 when the write may go on.
static i32 write_gate() {
    if (W_TAPE != (i32)job.tape) {
        told.why = "another tape was loaded";
        return OP1F_TAPE_WRITE_LEFT;
    }
    if (W_DISK != 0) {
        told.why = "the disk mode opened";
        return OP1F_TAPE_WRITE_LEFT;
    }
    if (W_RECORDING != 0 || W_TRANSPORT != 0 || W_SPEED != 0 || W_PREV_SPEED != 0) {
        told.why = "the tape moved or recorded";
        return OP1F_TAPE_WRITE_MOVED;
    }
    return 0;
}

// Steps 4 to 6, with the tape's lock held.
static i32 write_locked() {
    u32 from = job.from, end = job.from + job.frames;
    u32 n = ((end - 1u) >> CHUNK_SHIFT) - (from >> CHUNK_SHIFT) + 1u;
    i32 cur = W_CURRENT;
    if (cur < 0 || cur >= UNDO_RECORDS) {
        told.why = "the unit's undo was not in a state the base knows";
        return OP1F_TAPE_WRITE_UNIT_BUSY;
    }
    // 4. The room: chunks no bit of the live record holds (free, or only other records'); the free ones alone.
    u32 live_bit = 1u << (u32)cur, room = 0, free_now = 0;
    for (u32 c = 0; c < (u32)STORE_CHUNKS; ++c) {
        u32 held = W_REFS[c];
        if ((held & live_bit) == 0) ++room;
        if (held == 0) ++free_now;
    }
    if (room < n) {
        told.why = "the tape has not room enough";
        return OP1F_TAPE_WRITE_ROOM;
    }
    volatile i32* live_tag = tag_of((u32)cur);
    i32 kept = *live_tag;
    *live_tag = WRITE_MARK;
    STOCK_UNDO_BEGIN(free_now >= n ? 0 : (int)n, -1);   // 0: no older step need go for the room
    i32 now = W_CURRENT;
    if (now >= 1 && now < UNDO_RECORDS && *tag_of((u32)now - 1u) == WRITE_MARK) {
        *tag_of((u32)now - 1u) = kept;
    } else {
        if (now >= 0 && now < UNDO_RECORDS) *tag_of((u32)now) = kept;
        told.why = "another pack's edit holds the undo step";
        return OP1F_TAPE_WRITE_UNIT_BUSY;
    }
    // 5. The write, a chunk at a time.
    for (u32 f = from; f < end;) {
        u32 next = ((f >> CHUNK_SHIFT) + 1u) << CHUNK_SHIFT;
        if (next > end) next = end;
        u32 bytes = (next - f) << 3;
        int wrote = STOCK_TRACK_WRITE((int)job.track, f << 3, bytes, job.buffer + ((f - from) << 1));
        if (wrote != (int)bytes) {
            int first = -1, last = -1;
            STOCK_UNDO_STEP(&first, &last);
            told.at = f;
            told.answer = wrote;
            return OP1F_TAPE_WRITE_FAILED;
        }
        f = next;
    }
    // 6. The unit's own two calls after an edit.
    STOCK_CHUNKS_STALE((int)from, (int)end);
    STOCK_EDGES_STALE((int)from, (int)end, W_LOOP_IN, W_LOOP_OUT, 1u << job.track);
    return OP1F_TAPE_WRITE_DONE;
}

static i32 write_run() {
    i32 s = write_gate();                            // 1.
    if (s != 0) return s;
    if (STOCK_EDITS_BUSY() != 0) {
        told.why = "the unit's edits were at work";
        return OP1F_TAPE_WRITE_UNIT_BUSY;
    }
    u32 tries = 0;                                   // 2.
    while (STOCK_TAPE_SERVICE(1) != 0)
        if (++tries == (u32)FLUSH_TRIES) {
            told.why = "the tape's pending work did not end";
            return OP1F_TAPE_WRITE_UNIT_BUSY;
        }
    STOCK_TAPE_LOCK(TAPE_LOCK_WORD);                 // 3.
    s = write_gate();
    if (s == 0 && STOCK_EDITS_BUSY() != 0) {
        told.why = "the unit queued an edit of its own";
        s = OP1F_TAPE_WRITE_UNIT_BUSY;
    }
    if (s == 0 && audio_unsaved()) {
        told.why = "the tape still holds audio not saved";
        s = OP1F_TAPE_WRITE_UNIT_BUSY;
    }
    if (s == 0) s = write_locked();                  // 4. to 6.
    STOCK_TAPE_UNLOCK(TAPE_LOCK_WORD);               // 7.
    return s;
}

// The outcome in the log, once.
static void write_say(const Op1fCard* card, i32 s) {
    const char* name = card != 0 ? card->name : "?";
    u32 last = job.from + job.frames - 1u;
    if (s == OP1F_TAPE_WRITE_DONE)
        op1f_log(3, WRITE_LOG, 3, "tape write: '%.16s' done: track %u, frames %u to %u", name, job.track + 1u, job.from,
                 last);
    else if (s == OP1F_TAPE_WRITE_FAILED)
        op1f_log(1, WRITE_LOG, 4, "tape write: '%.16s' failed: the write of track %u stopped at frame %u (answer %d), undone: the track is as it was, the unit's redo would bring the part back",
                 name, job.track + 1u, told.at, told.answer);
    else
        op1f_log(2, WRITE_LOG, 5, "tape write: '%.16s' not written (%d): %s; track %u, frames %u to %u as they were", name, (int)s,
                 told.why, job.track + 1u, job.from, last);
}

// At every wake of the key loop (module/build_b55_sounds.cpp): the write that waits, whole, in this turn.
extern "C" void op1f_tape_write_turn(void) OP1F_NAMED("op1f_tape_write_turn");
extern "C" void op1f_tape_write_turn(void) {
    if (write_live < 0) return;
    unsigned was = op1f_mask();
    i32 at = write_live;
    u32 go = at >= 0 && writers[at].state == OP1F_TAPE_WRITE_WAITING && !write_running ? 1u : 0u;
    if (go) write_running = 1;
    op1f_unmask(was);
    if (!go) return;
    told.why = "";
    i32 s = write_run();
    was = op1f_mask();
    writers[at].state = write_dropped ? (i32)OP1F_TAPE_WRITE_NONE : s;
    write_dropped = 0;
    write_live = -1;
    write_running = 0;
    op1f_unmask(was);
    write_say(writers[at].card, s);
}

// ---------------------------------------------------------------- the frame side

static int writer_of(const Op1fCard* card) {
    for (u32 i = 0; i < (u32)WRITERS; ++i)
        if (writers[i].card == card) return (int)i;
    return -1;
}

// Why a take is refused, or 0.
static const char* write_refusal(const Op1fCard* card, const Op1fTapeWrite* w) {
    if (card == 0 || w == 0) return "no card or no record";
    if (w->bytes < 24u) return "its record is under 24 bytes";
    if (w->track > 3u) return "its track is over 3";
    if (w->frames == 0) return "it asks for no frames";
    if (w->from >= WRITE_END || w->frames > WRITE_END - w->from) return "its range runs past the tape's end";
    if (w->buffer == 0 || ((u32)w->buffer & 3u) != 0) return "no buffer, or a buffer not on 4 bytes";
    if (w->flags != 0) return "it names a flag this base does not know";
    if (W_RECORDING != 0 || W_TRANSPORT == 1) return "the tape records";
    if (W_TRANSPORT == 3) return "the tape winds";
    if (W_TRANSPORT != 0 || W_SPEED != 0 || W_PREV_SPEED != 0) return "the tape moves";
    if (W_DISK != 0) return "the disk mode is open";
    if (W_TAPE < 0) return "no tape is loaded";
    return 0;
}

extern "C" int op1f_tape_write(const Op1fCard* card, const Op1fTapeWrite* w) {
    const char* why = write_refusal(card, w);
    const char* name = card != 0 ? card->name : "?";
    if (why != 0) {
        op1f_log(2, WRITE_LOG, 1, "tape write: '%.16s' refused: %s", name, why);
        return OP1F_TAPE_WRITE_REFUSED;
    }
    int answer = 0;
    unsigned was = op1f_mask();
    int mine = writer_of(card);
    if (write_live >= 0) {
        answer = OP1F_TAPE_WRITE_BUSY;
        why = "a write waits or runs";
    } else if (op1f_tape_capture_busy()) {
        answer = OP1F_TAPE_WRITE_BUSY;
        why = "a capture waits or runs";
    } else if (op1f_tape_ask_busy()) {
        answer = OP1F_TAPE_WRITE_BUSY;
        why = "a tape a pack asked for waits or runs";
    } else {
        for (u32 i = 0; i < (u32)WRITERS && mine < 0; ++i)
            if (writers[i].card == 0 || writers[i].state == OP1F_TAPE_WRITE_NONE) mine = (int)i;
        if (mine < 0) {
            answer = OP1F_TAPE_WRITE_REFUSED;
            why = "eight other packs keep a write's state";
        } else {
            job.track = w->track;
            job.from = w->from;
            job.frames = w->frames;
            job.tape = (u32)W_TAPE;
            job.buffer = w->buffer;
            writers[mine].card = card;
            writers[mine].state = OP1F_TAPE_WRITE_WAITING;
            write_dropped = 0;
            write_live = mine;
        }
    }
    op1f_unmask(was);
    if (answer != 0) {
        op1f_log(2, WRITE_LOG, 1, "tape write: '%.16s' refused: %s", name, why);
        return answer;
    }
    op1f_log(3, WRITE_LOG, 2, "tape write: '%.16s' taken: track %u, frames %u to %u", name, w->track + 1u, w->from,
             w->from + w->frames - 1u);
    STOCK_WRITE_WAKE();
    return 0;
}

extern "C" int op1f_tape_write_state(const Op1fCard* card) {
    int i = card != 0 ? writer_of(card) : -1;
    return i >= 0 ? writers[i].state : (i32)OP1F_TAPE_WRITE_NONE;
}

// 1 while a write waits or runs, for the capture's take (module/build_b71_tape_capture.cpp): one at a time on the unit.
// Any thread.
extern "C" int op1f_tape_write_busy(void) OP1F_NAMED("op1f_tape_write_busy");
extern "C" int op1f_tape_write_busy(void) {
    return write_live >= 0 ? 1 : 0;
}

extern "C" void op1f_tape_write_end(const Op1fCard* card) {
    int i = card != 0 ? writer_of(card) : -1;
    if (i < 0) return;
    u32 withdrawn = 0;
    unsigned was = op1f_mask();
    if (write_live == i && write_running) {
        write_dropped = 1;                           // the key thread writes it now: NONE once it is over
    } else {
        if (write_live == i) {
            write_live = -1;
            withdrawn = 1;
        }
        writers[i].state = OP1F_TAPE_WRITE_NONE;
    }
    op1f_unmask(was);
    if (withdrawn)
        op1f_log(3, WRITE_LOG, 6, "tape write: '%.16s' withdrawn before its turn: track %u as it was", card->name, job.track + 1u);
}
