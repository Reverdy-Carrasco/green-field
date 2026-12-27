// Base 71: the tape's place and a capture. A pack reads where the tape is, its loop's ends and what it does
// (op1f_tape_now), and takes what the master hears of one stock tape track, after the master effect, into a buffer of
// its own (op1f_tape_capture, op1f_tape_capture_state, op1f_tape_capture_end). module/build_r6e_card.h, "Base 71: the
// tape's place and a capture", says the interface and its rules.
//
// Where it meets the firmware. It takes no place of its own: it rides two of the base's.
//   - The tape gain's place (module/build_b56_tape_gain.cpp): once a block of 64 frames while the tape moves, just
//     before the tape's block is read, op1f_tape_gain_place calls op1f_tape_capture_block first. That counts the block
//     and, while a capture waits or runs, reads the words below for this block and answers the one stock track the
//     capture hears; the tape gain then sets the other three stock tracks' gains, and tracks 5 to 8's in its own
//     words, to 0 for this block, after the joined functions' product.
//   - The sound stages' places (module/build_r5_stages.cpp, the stubs of module/build_r4_stages.s): at the end of
//     op1f_stages_run, after every stage, op1f_tape_capture_place(place, left, right). At place 3 (the master after
//     its effect) the 64 samples of the block are mapped to tape frames and the frames of the range written into the
//     pack's buffer; at places 0 and 1 (the synth and the drum after their effects) a quiet capture zeroes the two
//     buffers, for an extra sound's render too, but never while the tape records: these two places run before the
//     tape's record step, so the first block of a recording keeps its sound. A stub calls op1f_stages_run only while
//     its word, op1f_stages_at, is not 0: while a capture waits or runs this unit has the stages unit keep place 3's
//     word one higher, and places 0 and 1's too for a quiet one (op1f_stages_want). The stages unit calls
//     op1f_tape_capture_frame once a frame.
// The block read at the gain place is the one heard at place 3 in the same block (no latency between the two).
//
// The words it reads, all of OS 1.7.3, none written:
//   0x11905a18   the tape's place, in 64ths of a frame: at the gain place, the first frame of the block read now
//   0x11905a0c   the tape's speed: 0x08000000 forward at normal speed, below 0 backwards
//   0x11905a04   the transport: 0 stopped, 1 recording, 2 playing, 3 winding
//   0x848ce538   a byte, not 0 while the tape records
//   0x11905a4d   a byte, not 0 while the loop is on
//   0x11905a4e   a byte, not 0 while the loop's return is armed: the tape goes back to the loop's start at its end
//   0x84c62220   the loop's first frame
//   0x84c62224   the frame after the loop's last
//   0x11905a08   the selected track
//   0x848cfcec   the loaded tape's index (-1: none): a change means another tape
//   0x84d25bcc   0 while the disk mode is shut
// The tape is OP1F_TAPE_FRAMES frames long. While the loop's return is armed, a frame at or past the loop's end
// plays as the frame that far past its start, also inside a block that crosses the end: that is how sample k of a
// block is mapped to the frame head + k + CAPTURE_SAMPLE_OFFSET, folded into the loop.
//
// Between frames. After a stop the place word keeps a fraction (its low six bits not 0) until the loop's return or a
// jump, which land on a whole frame. Sample k is then frame head + k read that fraction of a frame later. A capture
// begins there only with OP1F_TAPE_CAPTURE_BETWEEN; without it, only on a whole frame or after the loop's return
// inside the block.
//
// The confirmation. A block's mapping is confirmed by the next block's place, which must be the predicted one: head +
// 64, folded the same way, on a whole frame (for a capture with OP1F_TAPE_CAPTURE_BETWEEN, on the block's own fraction
// too). The block that began a capture, unconfirmed, sends it back to waiting (its frames forgotten); a later
// unconfirmed block fails it JUMPED. A capture is done once the block that wrote its last frame is confirmed, or when
// the tape stops right after it, and that is answered before any failure: a recording, the disk mode or another tape
// right after the last frame leave it done.
//
// The states, one record per card (eight at most): written by the frame side (take and end) inside op1f_mask's
// section, by the audio thread at the two places, and read as single words by anyone. One capture at a time waits or
// runs: `live` names its record while it does. The audio side keeps its own words (this block's reading, the pending
// block), written only by the audio thread, and set afresh by a take. op1f_tape_now folds the place into the loop by
// the same rule while the loop's return is armed.
//
// Threads: op1f_tape_capture, op1f_tape_capture_end and op1f_tape_capture_frame on the display thread (they log);
// op1f_tape_now and op1f_tape_capture_state on any thread; op1f_tape_capture_block and op1f_tape_capture_place on the
// audio thread (no line logged, no float, no division, nothing of a runtime). Compiled for the PC with OP1F_HOST
// defined, by a harness (tools/tests/host/tape_capture_test.cpp) that defines the stand-ins named below before it
// takes this file in.

#include "build_r6e_card.h"

typedef unsigned int u32;
typedef int i32;
typedef unsigned char u8;

#ifdef OP1F_HOST
extern "C" volatile i32 mock_tape_place, mock_tape_speed, mock_tape_speed_before, mock_tape_transport, mock_tape_loop_in, mock_tape_loop_out,
    mock_tape_track, mock_tape_index, mock_disk_mode;
extern "C" volatile u8 mock_tape_recording, mock_tape_loop_on, mock_tape_loop_armed;
#define W_PLACE mock_tape_place
#define W_SPEED mock_tape_speed
#define W_SPEED_BEFORE mock_tape_speed_before
#define W_TRANSPORT mock_tape_transport
#define W_RECORDING mock_tape_recording
#define W_LOOP_ON mock_tape_loop_on
#define W_LOOP_ARMED mock_tape_loop_armed
#define W_LOOP_IN mock_tape_loop_in
#define W_LOOP_OUT mock_tape_loop_out
#define W_TRACK mock_tape_track
#define W_TAPE mock_tape_index
#define W_DISK mock_disk_mode
#else
#define W_PLACE (*(volatile i32*)0x11905a18u)          // the tape's place, 64ths of a frame
#define W_SPEED (*(volatile i32*)0x11905a0cu)          // its speed: 0x08000000 normal forward
#define W_SPEED_BEFORE (*(volatile i32*)0x11905a74u)   // the speed of the block read before
#define W_TRANSPORT (*(volatile i32*)0x11905a04u)      // 0 stopped, 1 recording, 2 playing, 3 winding
#define W_RECORDING (*(volatile u8*)0x848ce538u)       // not 0 while the tape records
#define W_LOOP_ON (*(volatile u8*)0x11905a4du)         // not 0 while the loop is on
#define W_LOOP_ARMED (*(volatile u8*)0x11905a4eu)      // not 0 while the loop's return is armed
#define W_LOOP_IN (*(volatile i32*)0x84c62220u)        // the loop's first frame
#define W_LOOP_OUT (*(volatile i32*)0x84c62224u)       // the frame after its last
#define W_TRACK (*(volatile i32*)0x11905a08u)          // the selected track
#define W_TAPE (*(volatile i32*)0x848cfcecu)           // the loaded tape's index, -1 none
#define W_DISK (*(volatile i32*)0x84d25bccu)           // 0 while the disk mode is shut
#endif

// From the stages unit: the places whose word it keeps one higher (bit p for place p), for this unit's calls. From the
// display thread; a few words written, no line.
extern "C" void op1f_stages_want(u32 places) OP1F_NAMED("op1f_stages_want");
// From the tape write (module/build_b72_tape_write.cpp, base 72): 1 while a write waits or runs. Any thread.
extern "C" int op1f_tape_write_busy(void) OP1F_NAMED("op1f_tape_write_busy");
extern "C" int op1f_tape_ask_busy(void) OP1F_NAMED("op1f_tape_ask_busy");   // a pack's ask for a tape (module/build_b83_tape_asks.cpp)

static const char CAPTURE_LOG[] = "../src/main/op1f_tape_capture.cpp";
enum { OWNERS = 8, BLOCK = 64, PLAYING = 2, WINDING = 3 };
static const u32 TAPE_END = (u32)OP1F_TAPE_FRAMES, NORMAL = 0x08000000u, SETTLE = (u32)OP1F_TAPE_CAPTURE_SETTLE;
// Sample k of a block is frame head + k + CAPTURE_SAMPLE_OFFSET: where the tape's playback centres a sample on the
// frames it reads, to be set by a measurement on an emulated unit.
static const i32 CAPTURE_SAMPLE_OFFSET = 0;
static_assert(sizeof(Op1fTapeNow) == 32 && sizeof(Op1fTapeCapture) == 32, "the two records are 32 bytes");

const char op1f_tape_capture_1 = 1;                  // the mark: its address is not 0 on base 71 on

extern "C" volatile u32 op1f_tape_blocks OP1F_NAMED("op1f_tape_blocks");                  // blocks the tape has read (audio thread)
volatile u32 op1f_tape_blocks;
extern "C" u32 op1f_tape_capture_refused OP1F_NAMED("op1f_tape_capture_refused");         // takes answered not 0
u32 op1f_tape_capture_refused;

// A card's record: its state and the frames written. `said` is the frame side's: the end of this capture is in the log.
struct Owner {
    const Op1fCard* card;
    volatile i32 state;
    volatile u32 frames;
    u32 said;
};
static Owner owners[OWNERS];
static volatile i32 live = -1;                       // the record of the capture that waits or runs, or last did; -1 none

// The capture taken: a copy of the pack's record, written by the take while no capture waits or runs.
static struct {
    u32 track, from, frames, need, quiet, between, tape;   // need: the frames the tape must move before it may begin
    int* buffer;
} cap;

struct Loop { u32 on, in, out; };                    // on: the loop's return is armed and the loop is not empty

// The audio side's words: this block's reading at the gain place, and the block that waits for its confirmation.
static struct {
    volatile u32 fresh;                              // the gain place ran in this block (cleared at place 3, and by a take)
    u32 moved;                                       // frames the tape moved since the take, held at the top
    i32 word;                                        // this block's place, 64ths of a frame
    i32 speed, transport;
    Loop loop;
    u32 moved_before;                                // `moved` before this block
    u32 predicted;                                   // the pending block's: the next block's head it predicts, folded
    u32 pending_fraction;                            // the pending block's place between frames, 0 to 63
    Loop pending_loop;
    u32 first, last;                                 // the pending block began the capture; it wrote the last frame
} au;

static inline u32 add_held(u32 a, u32 b) { return a + b < a ? 0xffffffffu : a + b; }

// n mod d by shifts and subtractions, d not 0 (no runtime division).
static u32 rem(u32 n, u32 d) {
    if (n < d) return n;
    u32 r = 0;
    for (int bit = 31; bit >= 0; --bit) {
        r = (r << 1) | ((n >> bit) & 1u);
        if (r >= d) r -= d;
    }
    return r;
}

// A frame as the tape plays it: at or past the loop's end, as far past its start.
static inline u32 fold(u32 f, const Loop& l) {
    return l.on && f >= l.out ? l.in + rem(f - l.out, l.out - l.in) : f;
}

static Loop loop_now() {
    Loop l;
    i32 in = W_LOOP_IN, out = W_LOOP_OUT;
    l.on = W_LOOP_ON != 0 && W_LOOP_ARMED != 0 && in >= 0 && out > in ? 1u : 0u;
    l.in = (u32)in;
    l.out = (u32)out;
    return l;
}

static inline int waits_or_runs(i32 s) { return s == OP1F_TAPE_CAPTURE_WAITING || s == OP1F_TAPE_CAPTURE_RUNNING; }

// This block's place confirms the pending block: the predicted head, folded the same way, on a whole frame (the loop's
// return lands there), or, for a capture between frames, on the pending block's fraction.
static inline u32 follows_on(i32 word) {
    if (word < 0) return 0u;
    u32 fraction = (u32)word & 63u;
    if (fraction != 0u && (cap.between == 0u || fraction != au.pending_fraction)) return 0u;
    return fold((u32)word >> 6, au.pending_loop) == au.predicted ? 1u : 0u;
}

// Another tape, the disk mode, or a recording: the capture fails. Audio thread, or the frame side masked.
static int fails_now(Owner* o) {
    if (W_TAPE != (i32)cap.tape || W_DISK != 0) {
        o->state = OP1F_TAPE_CAPTURE_LEFT;
        return 1;
    }
    if (W_RECORDING != 0) {
        o->state = OP1F_TAPE_CAPTURE_RECORDED;
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- the tape now, any thread

extern "C" int op1f_tape_now(Op1fTapeNow* now) {
    if (now == 0 || now->bytes < 32u) return 1;
    i32 word = W_PLACE, speed = W_SPEED, transport = W_TRANSPORT;
    const Loop loop = loop_now();
    now->place = word < 0 ? 0u : fold((u32)word >> 6, loop);   // with the loop's return armed: inside the loop, as the tape plays it
    now->fraction = word < 0 ? 0u : (u32)word & 63u;
    now->loop_in = loop.in;
    now->loop_out = loop.out;
    u32 flags = 0;
    if (W_LOOP_ON != 0) flags |= OP1F_TAPE_LOOP;
    if (transport == 1 || transport == PLAYING) flags |= OP1F_TAPE_PLAYS;
    if (W_RECORDING != 0) flags |= OP1F_TAPE_RECORDS;
    if (transport == WINDING) flags |= OP1F_TAPE_WINDS;
    if (speed < 0) flags |= OP1F_TAPE_REVERSE;
    if ((u32)speed == NORMAL) flags |= OP1F_TAPE_NORMAL;
    if (speed != 0 || W_SPEED_BEFORE != 0) flags |= OP1F_TAPE_MOVES;
    now->flags = flags;
    now->track = (u32)W_TRACK;
    now->blocks = op1f_tape_blocks;
    now->bytes = 32u;
    return 0;
}

// ---------------------------------------------------------------- the audio thread

// At the tape gain's place, once a block while the tape moves, before the block is read: the block counted; while a
// capture waits or runs, this block's reading kept, the pending block confirmed or not, and the stock track the
// capture hears answered (the tape gain lowers the others). -1: lower nothing.
extern "C" int op1f_tape_capture_block(void) OP1F_NAMED("op1f_tape_capture_block");
extern "C" int op1f_tape_capture_block(void) {
    op1f_tape_blocks = op1f_tape_blocks + 1u;
    i32 at = live;
    if (at < 0) return -1;
    Owner* o = &owners[at];
    i32 s = o->state;
    if (!waits_or_runs(s)) return -1;
    au.fresh = 1;
    i32 word = W_PLACE;
    u32 confirmed = s == OP1F_TAPE_CAPTURE_RUNNING ? follows_on(word) : 0u;
    if (confirmed && au.last) {                      // done, before the failures: what comes after its last frame leaves it done
        o->state = OP1F_TAPE_CAPTURE_DONE;
        return -1;
    }
    if (fails_now(o)) return -1;
    au.word = word;
    au.speed = W_SPEED;
    au.transport = W_TRANSPORT;
    au.loop = loop_now();
    au.moved_before = au.moved;
    au.moved = add_held(au.moved, (u32)BLOCK);
    if (s == OP1F_TAPE_CAPTURE_RUNNING) {
        if (!confirmed) {
            if (!au.first) {
                o->state = OP1F_TAPE_CAPTURE_JUMPED;
                return -1;
            }
            o->frames = 0;                           // the block that began it: back to waiting, its frames forgotten
            o->state = OP1F_TAPE_CAPTURE_WAITING;
        } else if (au.transport != PLAYING) {        // stopping (the tape slows with the transport at 0) or winding
            o->state = OP1F_TAPE_CAPTURE_STOPPED;
            return -1;
        } else if ((u32)au.speed != NORMAL) {
            o->state = OP1F_TAPE_CAPTURE_SPEED;
            return -1;
        }
    }
    return (int)cap.track;
}

// At the end of op1f_stages_run, after every stage: place 3 maps this block's samples to tape frames and writes the
// range's; places 0 and 1 zero the synth's or the drum's sound for a quiet capture.
extern "C" void op1f_tape_capture_place(u32 place, int* left, int* right) OP1F_NAMED("op1f_tape_capture_place");
extern "C" void op1f_tape_capture_place(u32 place, int* left, int* right) {
    i32 at = live;
    if (at < 0) return;
    Owner* o = &owners[at];
    i32 s = o->state;
    if (!waits_or_runs(s)) return;
    if (place < 2u) {                                // these run before the tape's record step: a recording's first block keeps its sound
        if (cap.quiet && W_RECORDING == 0 && W_TRANSPORT != 1)
            for (u32 k = 0; k < (u32)BLOCK; ++k) {
                left[k] = 0;
                right[k] = 0;
            }
        return;
    }
    if (place != 3u) return;
    u32 fresh = au.fresh;
    au.fresh = 0;
    if (!fresh && s == OP1F_TAPE_CAPTURE_RUNNING && au.last) {   // the tape stands right after the last frame: done, before the failures
        o->state = OP1F_TAPE_CAPTURE_DONE;
        return;
    }
    if (fails_now(o)) return;
    if (!fresh) {                                    // no tape block read in this block: the tape stands
        if (s == OP1F_TAPE_CAPTURE_RUNNING) o->state = OP1F_TAPE_CAPTURE_STOPPED;
        return;
    }
    i32 word = au.word;
    if (word < 0) return;
    const Loop loop = au.loop;
    u32 head = (u32)word >> 6;
    u32 f = fold((u32)((i32)head + CAPTURE_SAMPLE_OFFSET), loop);   // sample 0's frame
    u32 k = 0, written = o->frames, first = 0;
    if (s == OP1F_TAPE_CAPTURE_WAITING) {
        if ((u32)au.speed != NORMAL || au.transport != PLAYING) return;
        u32 whole = 0;                               // the first sample it may begin on
        if ((word & 63) != 0 && !cap.between) {      // between frames, unasked: only after the loop's return, which lands on a whole frame
            i32 to_return = (i32)loop.out - ((i32)head + CAPTURE_SAMPLE_OFFSET);
            if (!loop.on || to_return >= BLOCK) return;
            whole = to_return < 0 ? 0u : (u32)to_return;
        }
        for (; k < (u32)BLOCK; ++k) {
            if (k >= whole && f == cap.from && add_held(au.moved_before, k) >= cap.need) break;
            ++f;
            if (loop.on && f == loop.out) f = loop.in;
        }
        if (k == (u32)BLOCK) return;
        written = 0;
        first = 1;
        o->frames = 0;
        o->state = OP1F_TAPE_CAPTURE_RUNNING;
    }
    int* out = cap.buffer;
    u32 next = cap.from + written;
    for (; k < (u32)BLOCK && written < cap.frames; ++k) {
        if (f != next) {                             // the loop's return inside the range
            o->frames = written;
            o->state = OP1F_TAPE_CAPTURE_JUMPED;
            return;
        }
        out[written << 1] = left[k];
        out[(written << 1) + 1u] = right[k];
        ++written;
        ++next;
        ++f;
        if (loop.on && f == loop.out) f = loop.in;
    }
    o->frames = written;
    au.predicted = fold(head + (u32)BLOCK, loop);
    au.pending_fraction = (u32)word & 63u;
    au.pending_loop = loop;
    au.first = first;
    au.last = written == cap.frames ? 1u : 0u;
}

// ---------------------------------------------------------------- the frame side

static const char* failure_words(i32 s) {
    switch (s) {
    case OP1F_TAPE_CAPTURE_STOPPED: return "the tape stopped";
    case OP1F_TAPE_CAPTURE_JUMPED: return "the tape's place did not follow on";
    case OP1F_TAPE_CAPTURE_SPEED: return "the tape left normal speed";
    case OP1F_TAPE_CAPTURE_RECORDED: return "the tape recorded";
    default: return "another tape, or the disk mode";
    }
}

// The end of a capture in the log, once: done, or failed and why.
static void say_end(Owner* o) {
    i32 s = o->state;
    if (o->said || waits_or_runs(s) || s == OP1F_TAPE_CAPTURE_NONE) return;
    o->said = 1;
    if (s == OP1F_TAPE_CAPTURE_DONE)
        op1f_log(3, CAPTURE_LOG, 3, "tape capture: '%.16s' done: %u frames", o->card->name, o->frames);
    else
        op1f_log(2, CAPTURE_LOG, 4, "tape capture: '%.16s' failed: %s, %u frames written", o->card->name, failure_words(s), o->frames);
}

static int owner_of(const Op1fCard* card) {
    for (u32 i = 0; i < (u32)OWNERS; ++i)
        if (owners[i].card == card) return (int)i;
    return -1;
}

// Why a take is refused, or 0.
static const char* refusal(const Op1fCard* card, const Op1fTapeCapture* c) {
    if (card == 0 || c == 0) return "no card or no record";
    if (c->bytes < 32u) return "its record is under 32 bytes";
    if (c->track > 3u) return "its track is over 3";
    if (c->frames == 0) return "it asks for no frames";
    if ((c->flags & ~(u32)(OP1F_TAPE_CAPTURE_QUIET | OP1F_TAPE_CAPTURE_BETWEEN)) != 0) return "it names a flag this base does not know";
    if (c->from >= TAPE_END || c->frames > TAPE_END - c->from) return "its range runs past the tape's end";
    if (c->buffer == 0 || ((u32)c->buffer & 3u) != 0) return "no buffer, or a buffer not on 4 bytes";
    if ((c->room >> 3) < c->frames) return "its buffer holds under 8 bytes a frame";
    if (W_RECORDING != 0) return "the tape records";
    if (W_DISK != 0) return "the disk mode is open";
    i32 out = W_LOOP_OUT;
    if (W_LOOP_ON != 0 && out >= 0 && c->from < (u32)out && (u32)out < c->from + c->frames) return "its range runs over the loop's end";
    return 0;
}

extern "C" int op1f_tape_capture(const Op1fCard* card, const Op1fTapeCapture* c) {
    const char* why = refusal(card, c);
    const char* name = card != 0 ? card->name : "?";
    if (why != 0) {
        ++op1f_tape_capture_refused;
        op1f_log(2, CAPTURE_LOG, 2, "tape capture: '%.16s' refused: %s", name, why);
        return OP1F_TAPE_CAPTURE_REFUSED;
    }
    i32 at = live;
    if (at >= 0) say_end(&owners[at]);               // a capture that ended before the frame side said so
    int answer = 0;
    const char* busy = "a capture waits or runs";
    unsigned was = op1f_mask();
    at = live;
    int mine = owner_of(card);
    if (at >= 0 && waits_or_runs(owners[at].state)) {
        answer = OP1F_TAPE_CAPTURE_BUSY;
    } else if (op1f_tape_write_busy()) {             // base 72: one at a time on the unit
        answer = OP1F_TAPE_CAPTURE_BUSY;
        busy = "a write waits or runs";
    } else if (op1f_tape_ask_busy()) {               // behind base 82: a tape asked for by a pack
        answer = OP1F_TAPE_CAPTURE_BUSY;
        busy = "a tape a pack asked for waits or runs";
    } else {
        if (mine < 0) {
            for (u32 i = 0; i < (u32)OWNERS && mine < 0; ++i)
                if (owners[i].card == 0 || (owners[i].state == OP1F_TAPE_CAPTURE_NONE && (i32)i != at)) mine = (int)i;
        }
        if (mine < 0) {
            answer = OP1F_TAPE_CAPTURE_REFUSED;
        } else {
            cap.track = c->track;
            cap.from = c->from;
            cap.frames = c->frames;
            cap.need = add_held(c->lead, SETTLE);
            cap.quiet = (c->flags & (u32)OP1F_TAPE_CAPTURE_QUIET) != 0 ? 1u : 0u;
            cap.between = (c->flags & (u32)OP1F_TAPE_CAPTURE_BETWEEN) != 0 ? 1u : 0u;
            cap.tape = (u32)W_TAPE;
            cap.buffer = c->buffer;
            au.fresh = 0;
            au.moved = 0;
            au.pending_fraction = 0;
            au.first = 0;
            au.last = 0;
            Owner* o = &owners[mine];
            o->card = card;
            o->frames = 0;
            o->said = 0;
            o->state = OP1F_TAPE_CAPTURE_WAITING;
            live = mine;
            op1f_stages_want(cap.quiet ? 0xbu : 0x8u);  // place 3, and the synth's and the drum's for a quiet one
        }
    }
    op1f_unmask(was);
    if (answer == OP1F_TAPE_CAPTURE_BUSY) {
        ++op1f_tape_capture_refused;
        op1f_log(2, CAPTURE_LOG, 2, "tape capture: '%.16s' refused: %s", name, busy);
    } else if (answer != 0) {
        ++op1f_tape_capture_refused;
        op1f_log(2, CAPTURE_LOG, 2, "tape capture: '%.16s' refused: %s", name, "eight other packs keep a capture's state");
    } else {
        op1f_log(3, CAPTURE_LOG, 1, "tape capture: '%.16s' taken: track %u, frames %u to %u, lead %u%s%s", name, c->track + 1u,
                 c->from, c->from + c->frames - 1u, c->lead, cap.quiet ? ", quiet" : "", cap.between ? ", between frames" : "");
    }
    return answer;
}

extern "C" int op1f_tape_capture_state(const Op1fCard* card, unsigned* frames) {
    int i = card != 0 ? owner_of(card) : -1;
    i32 s = i >= 0 ? owners[i].state : (i32)OP1F_TAPE_CAPTURE_NONE;
    if (frames != 0) *frames = i >= 0 && s != OP1F_TAPE_CAPTURE_NONE ? owners[i].frames : 0u;
    return s;
}

extern "C" void op1f_tape_capture_end(const Op1fCard* card) {
    int i = card != 0 ? owner_of(card) : -1;
    if (i < 0) return;
    Owner* o = &owners[i];
    say_end(o);
    unsigned was = op1f_mask();
    if (live == i) {
        live = -1;
        op1f_stages_want(0);
    }
    o->state = OP1F_TAPE_CAPTURE_NONE;
    o->frames = 0;
    op1f_unmask(was);
}

// Base 72: 1 while a capture waits or runs, for the tape write's take (module/build_b72_tape_write.cpp). Any thread.
extern "C" int op1f_tape_capture_busy(void) OP1F_NAMED("op1f_tape_capture_busy");
extern "C" int op1f_tape_capture_busy(void) {
    i32 at = live;
    return at >= 0 && waits_or_runs(owners[at].state) ? 1 : 0;
}

// Base 87: the card whose capture waits or runs, 0 for none, for the tape's controls (module/build_b87_tape_controls.cpp). Any thread.
extern "C" const Op1fCard* op1f_tape_capture_card(void) OP1F_NAMED("op1f_tape_capture_card");
extern "C" const Op1fCard* op1f_tape_capture_card(void) {
    i32 at = live;
    return at >= 0 && waits_or_runs(owners[at].state) ? owners[at].card : 0;
}

// Once a frame, from the stages unit's frame work: another tape or the disk mode fail a capture that waits or runs
// (the audio may not run then), unless its last frame is written: that one is done, as when the tape stops right
// after it. A capture that is done or failed has its line, and the stages' words go back.
extern "C" void op1f_tape_capture_frame(void) OP1F_NAMED("op1f_tape_capture_frame");
extern "C" void op1f_tape_capture_frame(void) {
    i32 at = live;
    if (at < 0) return;
    Owner* o = &owners[at];
    unsigned was = op1f_mask();
    i32 s = o->state;
    if (waits_or_runs(s) && (W_TAPE != (i32)cap.tape || W_DISK != 0))
        o->state = s == OP1F_TAPE_CAPTURE_RUNNING && au.last ? OP1F_TAPE_CAPTURE_DONE : OP1F_TAPE_CAPTURE_LEFT;
    u32 over = !waits_or_runs(o->state) ? 1u : 0u;
    if (over) {
        live = -1;
        op1f_stages_want(0);
    }
    op1f_unmask(was);
    if (over) say_end(o);
}
