// Base 87: the tape's controls for a pack: a place gone to, the loop's ends and its switch, a recording ended while the
// tape plays on, the tape stopped (module/build_r6e_card.h, "The tape's controls for a pack", says the interface and its
// rules). Nothing in it is made for one pack.
//
// An ask (op1f_tape_control) is taken on the display thread, inside the pack's frame function, and run by the key thread,
// the thread the unit's own tape keys work on: some of the firmware's functions here sleep. Its turn rides the sound files'
// place in the key loop, behind the tape write's, the tape asks' and the tape map's (module/build_b55_sounds.cpp,
// op1f_sounds_key_turn). What forbids an ask (`forbids`) is looked at when it is taken and again at its turn.
//
// A recording ended at a place. The audio thread watches for it: once a block of 64 frames, while the tape moves, before
// the block is read and recorded (op1f_tape_controls_block, called at the tape gain's place, module/build_b56_tape_gain.cpp).
// From the block that calls for the end until the recording's last block two blocks go by: the one that is about to begin,
// behind which the key thread runs, and one more that the unit records while it fades out. So the end is called for at the
// last block from which two blocks still end at the place or before it: with less than LOOK_AHEAD blocks to go. What is
// recorded lies a fixed way behind the tape's own place (BEHIND_ON, BEHIND_BACK: measured, the same at every speed), so the
// tape is let that much past the place. Now and then the unit closes a recording before its last block: it ends a block
// earlier then, which is why the promise is two blocks. W_CLIP_OPEN tells which it was. Distances are counted in 64ths of a frame along the way the tape moves: forward or
// backwards, at any speed, over the loop's return.
// The audio thread only sets a word and gives the key loop's semaphore, as the unit's own threads do.
//
// What the ending does: the unit's own word for what its record and play keys are at (W_KEYS) is set to "playing, no key
// held", and the unit's own function brings the tape in line with it. That is what letting go of REC does in a recording
// made with REC held while the tape played. A recording begun by the input's key has the input's own path open besides:
// it is put back first, with the calls letting go of REC makes there.
//
// The stop is the STOP key's function. Two things around it: with REC held while the tape plays that function leaves the
// tape as it is, so the recording is ended first, as above; and the word says "STOP held" behind it, which the key's
// release ends for a hand: here nobody lets go, so it is ended at once.
//
// A recording ended leaves the unit an edit to make: its clip. An END_TAKE and a STOP stay WAITING until the recording's last
// block is through and the unit's edit queue is empty, so that a pack that reads DONE finds the recording on the track, and
// its end where the state says; SETTLE_FRAMES at most.
//
// The loop's words are changed in one piece, under the mask, with functions of the firmware that wait for nothing: no
// block of audio sees one end new and the other old. The loop is switched as the unit switches it, with one difference: its
// return is armed only while the tape stands inside the ends (the unit's own test), so a pack that switches it on does
// not move the tape.
//
// The words it reads and writes, all of OS 1.7.3 (the tape's place and loop are the capture's, module/build_b71_tape_capture.cpp):
//   0x848ce528   W_KEYS, what the record and play keys are at: 1 STOP held, 3 recording, 4 recording with REC held while
//                the tape played, 6 recording begun by the input's key, 7 playing with PLAY held, 8 playing. Written: 8 before
//                an ending, 0 behind a stop
//   0x84c680d4   not 0 while a recording counts in
//   0x11905a80   W_CLIP_OPEN, not 0 while the blocks recorded still count for the recording's clip. Read
//   0x11902e3c, 0x11902e3d   not 0 while the tape is wound
//   0x11905a4d, 0x11905a4e   the loop's switch and its return, written
//
// Threads: op1f_tape_control and op1f_tape_control_end the display thread's; op1f_tape_controls_turn the key thread's;
// op1f_tape_controls_block the audio thread's; op1f_tape_control_state any. A record's words change under the mask.
//
// Compiled for the PC with OP1F_HOST defined, by a harness (tools/tests/host/tape_controls_test.cpp) that defines the
// stand-ins named below before it takes this file in. No firmware byte, and nothing divided.

#include "build_r6e_card.h"
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H                         // so that build_r3_base.h brings the base's shared names, the card's words being r6e's
#endif
#include "build_r3_base.h"                           // OP1F_SLOTS_MOST, the cards' slots

typedef unsigned int u32;
typedef int i32;
typedef unsigned char u8;

typedef void (*TapeGoFn)(int frame);
typedef void (*LoopEndFn)(int frame);
typedef void (*TapeCallFn)();
typedef void (*StopKeyFn)(int from_loop);
typedef void (*InputWordFn)(int what);
typedef int (*EditsBusyFn)();
typedef void (*WakeFn)();
typedef void (*SleepFn)(int seconds, int ms);
typedef void* (*SaverFn)();
typedef void (*NotifyFn)(void* saver);

#ifdef OP1F_HOST
// The harness's: every name of the list below.
#else
#define W_PLACE (*(volatile i32*)0x11905a18u)          // the tape's place, 64ths of a frame
#define W_SPEED (*(volatile i32*)0x11905a0cu)          // its speed: 0x08000000 normal forward
#define W_TRANSPORT (*(volatile i32*)0x11905a04u)      // 0 stopped, 1 recording, 2 playing, 3 winding
#define W_RECORDING (*(volatile u8*)0x848ce538u)       // not 0 while the tape records
#define W_LOOP_ON (*(volatile u8*)0x11905a4du)         // not 0 while the loop is on
#define W_LOOP_ARMED (*(volatile u8*)0x11905a4eu)      // not 0 while the loop's return is armed
#define W_LOOP_IN (*(volatile i32*)0x84c62220u)        // the loop's first frame
#define W_LOOP_OUT (*(volatile i32*)0x84c62224u)       // the frame after its last
#define W_TAPE (*(volatile i32*)0x848cfcecu)           // the loaded tape's place in the list, -1 none
#define W_DISK (*(volatile i32*)0x84d25bccu)           // 0 while the disk mode is shut
#define W_KEYS (*(volatile i32*)0x848ce528u)           // what the record and play keys are at
#define W_CLIP_OPEN (*(volatile u8*)0x11905a80u)       // not 0 while the blocks recorded count for the clip
#define W_COUNTS (*(volatile u8*)0x84c680d4u)          // not 0 while a recording counts in
#define W_WINDS_BACK (*(volatile u8*)0x11902e3cu)      // not 0 while the tape is wound
#define W_WINDS_ON (*(volatile u8*)0x11902e3du)
#define STOCK_TAPE_GO ((TapeGoFn)0x8f01ff94u)              // (frame): the tape there, at the audio's next block
#define STOCK_LOOP_IN ((LoopEndFn)0x8f020144u)             // (frame): the loop's first frame
#define STOCK_LOOP_OUT ((LoopEndFn)0x8f0201a8u)            // (frame): the frame after its last
#define STOCK_LOOP_ARM ((TapeCallFn)0x8c0c342cu)           // the loop's return armed while it is on and the tape inside it
#define STOCK_LOOP_SHOW ((TapeCallFn)0x8fc809e8u)          // the tape screen's loop drawn anew
#define STOCK_TAPE_FOLLOW ((TapeCallFn)0x8c0c3888u)        // the tape brought in line with W_KEYS
#define STOCK_STOP_KEY ((StopKeyFn)0x8c0cd9e8u)            // (0): what STOP going down does
#define STOCK_INPUT_OFF_1 ((InputWordFn)0x8d50439cu)       // (2), and
#define STOCK_INPUT_OFF_2 ((TapeCallFn)0x8fc613d0u)        // then this, and
#define STOCK_INPUT_OFF_3 ((InputWordFn)0x8fc61374u)       // (2): the input's path as REC let go leaves it
#define STOCK_EDITS_BUSY ((EditsBusyFn)0x8f00bfbcu)        // the unit's edit queue: 0 idle
#define STOCK_WAKE ((WakeFn)0x8c0b2530u)                   // the give of the key loop's semaphore
#define STOCK_SLEEP ((SleepFn)0x8fca81f0u)                 // (seconds, ms): the calling thread sleeps
#define STOCK_TAPE_SAVER ((SaverFn)0x8c0c1dd0u)            // the tape's saver
#define STOCK_NOTIFY ((NotifyFn)0x8fca1ed2u)               // a saver asked to save, the background worker woken
#endif

// The base's other units: the cards unit's slot of a card and the slot whose frame function runs now
// (module/build_r6d_cards.cpp); whether a tape load waits to be told to the packs (module/build_r6b_keeps.cpp); the card
// whose capture waits or runs (module/build_b71_tape_capture.cpp); the write's and the asks' word.
extern "C" int op1f_cards_slot(const Op1fCard* card) OP1F_NAMED("op1f_cards_slot");
extern "C" u32 op1f_cards_calling() OP1F_NAMED("op1f_cards_calling");
extern "C" u32 op1f_keeps_tape_untold() OP1F_NAMED("op1f_keeps_tape_untold");
extern "C" const Op1fCard* op1f_tape_capture_card(void) OP1F_NAMED("op1f_tape_capture_card");
extern "C" int op1f_tape_write_busy(void) OP1F_NAMED("op1f_tape_write_busy");
extern "C" int op1f_tape_ask_busy(void) OP1F_NAMED("op1f_tape_ask_busy");

static const char CONTROLS_LOG[] = "../src/main/op1f_controls.cpp";
enum {
    OWNERS = 8, CARDS = OP1F_SLOTS_MOST,
    KEYS_IDLE = 0, KEYS_REC_AND_PLAY = 3, KEYS_REC_HELD = 4, KEYS_INPUT = 6, KEYS_PLAY_HELD = 7, KEYS_PLAY = 8, KEYS_STOP_HELD = 1,
    RECORDING = 1, PLAYING = 2, WINDING = 3,
    STEP_SHIFT = 15,                                 // speed to 64ths of a frame a block: 0x08000000 is 64 frames
    LOOK_AHEAD = 3,                                  // blocks (the head)
    BEHIND_ON = 31, BEHIND_BACK = 32,                // frames: a recording's end behind the tape's place, forward and backwards
    SETTLE_FRAMES = 60,                              // the frames an END_TAKE and a STOP wait for the unit's edits, at most
    LOOP_ASKS = OP1F_TAPE_SET_LOOP | OP1F_TAPE_LOOP_ON | OP1F_TAPE_LOOP_OFF,
    MOVES = OP1F_TAPE_GO | LOOP_ASKS
};
static const u32 NO_PLACE = 0xffffffffu, TAPE_END = (u32)OP1F_TAPE_FRAMES;
static_assert(sizeof(Op1fTapeControl) == 24, "the record is 24 bytes");

const char op1f_tape_control_1 = 1;                  // the mark: its address is not 0 on the bases that have this part

// A card's record: its last ask, its state and what it came to.
struct Owner {
    const Op1fCard* card;
    volatile i32 state;
    volatile u32 place;                              // what op1f_tape_control_state answers
    u32 slot, what, at, loop_in, loop_out;
    i32 tape;                                        // the tape loaded at the take
    u32 ended;                                       // `ended` at the take: an END_TAKE is for the recording that ran then
    volatile u32 due;                                // it may run: an END_TAKE with a place only once the tape comes there
    volatile u32 never;                              // the audio's: the tape will not come there any more
    volatile u32 at_work;                            // 1 the key thread runs it, 2 it ran and waits for the unit's edits
    volatile u32 dropped;                            // its card ended it meanwhile: NONE once it is over
    volatile u32 frames;                             // the display thread's: frames since it ran, while at_work is 2
    u32 cut;                                         // a recording ended with it
};
static Owner owners[OWNERS];
static volatile u32 watched;                         // bit i: owners[i] waits for the tape to come to its place (the audio's work)
static const char* said[CARDS];                      // the last refusal of each card in the log
static u32 moved_said[OP1F_SLOT_WORDS], looped_said[OP1F_SLOT_WORDS];   // the cards whose first GO, or loop, is in the log

// The audio thread's: how many recordings have ended since the start, their last block through; where the last of them
// ended; whether a recording runs, or its last block is still to come; and where one that runs has come to.
static volatile u32 ended, take_end, was_recording;
static u32 take_now;

// ---------------------------------------------------------------- the way to a place

// The loop as the tape plays it now: `on` while its return is armed; its ends in 64ths of a frame (under 2^30).
struct Loop { u32 on, first, last; };

static Loop loop_now() {
    const i32 in = W_LOOP_IN, out = W_LOOP_OUT;
    Loop l;
    l.on = W_LOOP_ON != 0 && W_LOOP_ARMED != 0 && in >= 0 && out > in ? 1u : 0u;
    l.first = (u32)in << 6;
    l.last = (u32)out << 6;
    return l;
}

// A place as the tape plays it: past the loop's end as far past its start, before its start as far before its end. The
// ends themselves stay: a recording that has come to the loop's end is there, not at its start.
static u32 folded(i32 word, const Loop& l) {
    if (!l.on) return word < 0 ? 0u : (u32)word;
    const i32 first = (i32)l.first, last = (i32)l.last, length = last - first;
    for (u32 n = 0; n < 8u; ++n) {                   // a block is shorter than eight of the shortest loops
        if (word > last) word -= length;
        else if (word < first) word += length;
        else return (u32)word;
    }
    return l.first;
}

// How far the tape has to go to `at`, in 64ths of a frame, the way it moves; NO_PLACE where it will not come there: behind
// it, or past the loop's return.
static u32 way_to(u32 at, i32 word, i32 speed) {
    const Loop l = loop_now();
    const u32 here = folded(word, l), there = at << 6;
    if (l.on && (there < l.first || there > l.last)) return NO_PLACE;
    if (speed >= 0) {
        if (there >= here) return there - here;
        return l.on ? (l.last - here) + (there - l.first) : NO_PLACE;
    }
    if (there <= here) return here - there;
    return l.on ? (here - l.first) + (l.last - there) : NO_PLACE;
}

// ---------------------------------------------------------------- the audio thread

// How far behind the tape's place, in 64ths of a frame, what it records ends.
static i32 behind(i32 speed) { return speed < 0 ? (i32)BEHIND_BACK << 6 : (i32)BEHIND_ON << 6; }

// Once a block while the tape moves, before the block is read and recorded: the recordings to be ended at a place.
extern "C" void op1f_tape_controls_block(void) OP1F_NAMED("op1f_tape_controls_block");
extern "C" void op1f_tape_controls_block(void) {
    const i32 transport = W_TRANSPORT, word = W_PLACE, speed = W_SPEED, step = speed >> STEP_SHIFT;
    if ((transport == RECORDING || was_recording) && W_CLIP_OPEN != 0)   // this block is recorded: where it ends
        take_now = folded(word + step + (speed < 0 ? behind(speed) : -behind(speed)), loop_now()) >> 6;
    if (transport == RECORDING) {
        was_recording = 1;
    } else if (was_recording) {
        take_end = take_now;
        ended = ended + 1u;
        was_recording = 0;
    }
    u32 left = watched;
    if (left == 0 || transport != RECORDING || W_COUNTS != 0 || speed == 0) return;
    const i32 block = step < 0 ? -step : step;
    i32 ahead = (i32)LOOK_AHEAD * block - behind(speed);
    if (ahead < block) ahead = block;                // a slow tape: before it is past the place
    u32 wake = 0;
    for (u32 i = 0; i < (u32)OWNERS; ++i) {
        if (((left >> i) & 1u) == 0) continue;
        Owner* o = &owners[i];
        const u32 way = way_to(o->at, word, speed);
        if (way == NO_PLACE) o->never = 1;           // the loop was changed, or a recording asked for before it set off went the other way
        else if ((i32)way >= ahead) continue;
        o->due = 1;
        watched = watched & ~(1u << i);
        wake = 1;
    }
    if (wake) STOCK_WAKE();
}

// ---------------------------------------------------------------- what forbids an ask (the display thread and the key thread)

static u32 winds() { return W_TRANSPORT == WINDING || W_WINDS_BACK != 0 || W_WINDS_ON != 0 ? 1u : 0u; }

// 0, or the number below 0 the card is given, and `no` the log's words for it. `tape`: the tape the ask was taken for.
static i32 forbids(const Op1fCard* card, u32 what, u32 at, i32 tape, const char** no) {
    const i32 transport = W_TRANSPORT;
    if (W_DISK != 0) { *no = "the disk mode is open"; return OP1F_TAPE_CONTROL_LEFT; }
    if (W_TAPE < 0) { *no = "no tape is loaded"; return OP1F_TAPE_CONTROL_LEFT; }
    if (W_TAPE != tape) { *no = "another tape was loaded"; return OP1F_TAPE_CONTROL_LEFT; }
    if (winds()) { *no = "the tape winds"; return OP1F_TAPE_CONTROL_WINDS; }
    if (what == (u32)OP1F_TAPE_END_TAKE) {
        if (transport != RECORDING) { *no = "no recording runs"; return OP1F_TAPE_CONTROL_NOT_RECORDING; }
        if (at == (u32)OP1F_TAPE_HERE && W_COUNTS != 0) { *no = "the recording counts in"; return OP1F_TAPE_CONTROL_NOT_RECORDING; }
        return 0;
    }
    if (op1f_tape_ask_busy() || op1f_keeps_tape_untold()) { *no = "a tape is being loaded, made, named or deleted"; return OP1F_TAPE_CONTROL_BUSY; }
    if (what == (u32)OP1F_TAPE_STOP && transport != RECORDING && transport != PLAYING) {
        *no = "the tape stands already";
        return OP1F_TAPE_CONTROL_STANDS;
    }
    const Op1fCard* captures = op1f_tape_capture_card();
    if (captures != 0 && captures != card) { *no = "another pack's capture waits or runs"; return OP1F_TAPE_CONTROL_BUSY; }
    if (op1f_tape_write_busy()) { *no = "a write into the tape waits or runs"; return OP1F_TAPE_CONTROL_BUSY; }
    if ((what & (u32)MOVES) != 0 && (transport == RECORDING || W_RECORDING != 0)) { *no = "the tape records"; return OP1F_TAPE_CONTROL_RECORDS; }
    return 0;
}

static const char* const LOOP_EMPTY = "the loop has no ends to switch on";
static u32 loop_empty() { return W_LOOP_IN >= W_LOOP_OUT ? 1u : 0u; }

// A refusal in the log, unless it is the one this card had last.
static void say_no(const Op1fCard* card, int slot, const char* no) {
    if (slot >= 0 && slot < (int)CARDS) {
        if (said[slot] == no) return;
        said[slot] = no;
    }
    op1f_log(2, CONTROLS_LOG, 1, "tape control: '%.16s' not done: %s", card != 0 ? card->name : "?", no);
}

// ---------------------------------------------------------------- the key thread

static void set_loop(const Owner* o) {
    unsigned was = op1f_mask();                      // one piece for the audio thread; nothing in it waits
    u8 on = W_LOOP_ON;
    if ((o->what & (u32)OP1F_TAPE_SET_LOOP) != 0) {
        STOCK_LOOP_IN((int)o->loop_in);
        STOCK_LOOP_OUT((int)o->loop_out);
    }
    if ((o->what & (u32)OP1F_TAPE_LOOP_ON) != 0) on = 1;
    if ((o->what & (u32)OP1F_TAPE_LOOP_OFF) != 0) on = 0;
    W_LOOP_ON = on;
    STOCK_LOOP_ARM();
    op1f_unmask(was);
    STOCK_NOTIFY(STOCK_TAPE_SAVER());                // kept with the tape, as behind the unit's own loop keys
    STOCK_LOOP_SHOW();
}

static void end_take() {                             // the tape records: from here on it plays
    if (W_KEYS == KEYS_INPUT) {
        STOCK_INPUT_OFF_1(2);
        STOCK_INPUT_OFF_2();
        STOCK_INPUT_OFF_3(2);
    }
    W_KEYS = KEYS_PLAY;
    STOCK_TAPE_FOLLOW();
}

static void stop_tape() {
    const i32 keys = W_KEYS;
    if (keys != KEYS_REC_AND_PLAY && keys != KEYS_INPUT && keys != KEYS_PLAY_HELD && keys != KEYS_PLAY) end_take();   // REC held: the key's function would let it run on
    STOCK_STOP_KEY(0);
    if (W_KEYS == KEYS_STOP_HELD) W_KEYS = KEYS_IDLE;
}

static void over(Owner* o, i32 state) {
    unsigned was = op1f_mask();
    o->state = o->dropped ? (i32)OP1F_TAPE_CONTROL_NONE : state;
    o->at_work = 0;
    op1f_unmask(was);
}

static u32 first_time(u32* words, u32 slot) {
    u32 bit = 1u << (slot & 31u), before = words[slot >> 5] & bit;
    words[slot >> 5] |= bit;
    return before == 0 ? 1u : 0u;
}

static void say_moved(const Owner* o) {
    if ((o->what & (u32)LOOP_ASKS) != 0 && first_time(looped_said, o->slot))
        op1f_log(3, CONTROLS_LOG, 2, "tape control: '%.16s' sets the loop: %u to %u, %s", o->card->name, (u32)W_LOOP_IN, (u32)W_LOOP_OUT, W_LOOP_ON != 0 ? "on" : "off");
    if ((o->what & (u32)OP1F_TAPE_GO) != 0 && first_time(moved_said, o->slot))
        op1f_log(3, CONTROLS_LOG, 3, "tape control: '%.16s' moves the tape: to %u", o->card->name, o->at);
}

static void say_cut(const Owner* o) {
    if (o->what == (u32)OP1F_TAPE_STOP)
        op1f_log(3, CONTROLS_LOG, 5, "tape control: '%.16s' stopped the tape at %u%s", o->card->name, o->place, o->cut ? ", a recording with it" : "");
    else if (o->at == (u32)OP1F_TAPE_HERE)
        op1f_log(3, CONTROLS_LOG, 4, "tape control: '%.16s' ended the recording at %u", o->card->name, o->place);
    else
        op1f_log(3, CONTROLS_LOG, 4, "tape control: '%.16s' ended the recording at %u, asked for %u", o->card->name, o->place, o->at);
}

static void turn_of(Owner* o) {
    if (o->state != OP1F_TAPE_CONTROL_WAITING) return;
    if (o->at_work == 2u) {                          // it ran: the recording's clip made by now?
        const u32 through = ended != o->ended ? 1u : 0u;
        if (((was_recording && !through) || STOCK_EDITS_BUSY() != 0) && o->frames < (u32)SETTLE_FRAMES) return;
        if (through && o->cut) o->place = take_end;
        say_cut(o);
        over(o, OP1F_TAPE_CONTROL_DONE);
        return;
    }
    if (o->at_work != 0) return;
    const char* no = 0;
    i32 s = forbids(o->card, o->what, o->at, o->tape, &no);
    if (s == 0 && o->what == (u32)OP1F_TAPE_END_TAKE && ended != o->ended) {
        no = "that recording is over, another one runs";
        s = OP1F_TAPE_CONTROL_NOT_RECORDING;
    }
    if (s == 0 && !o->due) return;                   // an END_TAKE whose place is still to come
    if (s == 0 && o->never) {
        no = "the tape does not come to that place any more";
        s = OP1F_TAPE_CONTROL_NEVER;
    }
    if (s == 0 && (o->what & (u32)MOVES) != 0) {
        if (STOCK_EDITS_BUSY() != 0) {
            no = "the unit's own edits are at work";
            s = OP1F_TAPE_CONTROL_BUSY;
        } else if ((o->what & (u32)OP1F_TAPE_LOOP_ON) != 0 && (o->what & (u32)OP1F_TAPE_SET_LOOP) == 0 && loop_empty()) {
            no = LOOP_EMPTY;
            s = OP1F_TAPE_CONTROL_REFUSED;
        }
    }
    unsigned was = op1f_mask();                      // claimed: an end from its card waits for it from here on
    o->at_work = 1;
    watched = watched & ~(1u << (u32)(o - owners));
    op1f_unmask(was);
    if (s != 0) {
        say_no(o->card, (int)o->slot, no);
        over(o, s);
        return;
    }
    said[o->slot] = 0;
    if ((o->what & (u32)MOVES) != 0) {
        if ((o->what & (u32)LOOP_ASKS) != 0) set_loop(o);
        if ((o->what & (u32)OP1F_TAPE_GO) != 0) {
            STOCK_TAPE_GO((int)o->at);
            STOCK_SLEEP(0, 2);                       // a block of audio: the tape stands there, or plays from there
            o->place = o->at;
        }
        say_moved(o);
        over(o, OP1F_TAPE_CONTROL_DONE);
        return;
    }
    const i32 here = W_PLACE;
    o->place = here < 0 ? 0u : (u32)here >> 6;       // of a tape that only plays, and of a recording with no block yet
    o->cut = W_TRANSPORT == RECORDING && W_COUNTS == 0 ? 1u : 0u;
    o->ended = ended;
    if (o->what == (u32)OP1F_TAPE_STOP) stop_tape();
    else end_take();
    o->at_work = 2;
    turn_of(o);
}

extern "C" void op1f_tape_controls_turn(void) OP1F_NAMED("op1f_tape_controls_turn");
extern "C" void op1f_tape_controls_turn(void) {
    for (u32 i = 0; i < (u32)OWNERS; ++i) turn_of(&owners[i]);
}

// ---------------------------------------------------------------- the display thread

// Once a frame: the key loop woken while an ask has something to come to. One that waits for its place needs it only when
// something else ended it.
extern "C" void op1f_tape_controls_frame(void) OP1F_NAMED("op1f_tape_controls_frame");
extern "C" void op1f_tape_controls_frame(void) {
    u32 wake = 0;
    for (u32 i = 0; i < (u32)OWNERS; ++i) {
        Owner* o = &owners[i];
        if (o->state != OP1F_TAPE_CONTROL_WAITING) continue;
        if (o->at_work == 2u) o->frames = o->frames + 1u;
        if (o->due || o->at_work || W_TRANSPORT != RECORDING || W_TAPE != o->tape || W_DISK != 0) wake = 1;
    }
    if (wake) STOCK_WAKE();
}

// Why the ask itself is none this base can do, or 0.
static const char* no_ask(const Op1fTapeControl* c) {
    if (c == 0 || c->bytes < 24u) return "no record, or one under 24 bytes";
    const u32 what = c->what;
    if (what == 0 || (what & ~(u32)(MOVES | OP1F_TAPE_END_TAKE | OP1F_TAPE_STOP)) != 0) return "it asks for nothing this base knows";
    if (c->flags != 0) return "it names a flag this base does not know";
    if ((what & (u32)(OP1F_TAPE_END_TAKE | OP1F_TAPE_STOP)) != 0 && what != (u32)OP1F_TAPE_END_TAKE && what != (u32)OP1F_TAPE_STOP)
        return "an end and a stop stand alone";
    if ((what & (u32)OP1F_TAPE_LOOP_ON) != 0 && (what & (u32)OP1F_TAPE_LOOP_OFF) != 0) return "the loop on and off at once";
    if ((what & (u32)OP1F_TAPE_GO) != 0 && c->place > TAPE_END) return "its place is past the tape's end";
    if (what == (u32)OP1F_TAPE_END_TAKE && c->place != (u32)OP1F_TAPE_HERE && c->place > TAPE_END) return "its place is past the tape's end";
    if ((what & (u32)OP1F_TAPE_SET_LOOP) != 0) {
        if (c->loop_out > TAPE_END || c->loop_in > c->loop_out) return "its loop ends before its start, or past the tape's end";
        if ((what & (u32)OP1F_TAPE_LOOP_OFF) == 0 && c->loop_out - c->loop_in < (u32)OP1F_TAPE_LOOP_LEAST) return "its loop is under 128 frames long";
    }
    if ((what & (u32)OP1F_TAPE_LOOP_ON) != 0 && (what & (u32)OP1F_TAPE_SET_LOOP) == 0 && loop_empty()) return LOOP_EMPTY;
    return 0;
}

static int owner_of(const Op1fCard* card) {
    for (u32 i = 0; i < (u32)OWNERS; ++i)
        if (owners[i].card == card) return (int)i;
    return -1;
}

extern "C" int op1f_tape_control(const Op1fCard* card, const Op1fTapeControl* c) {
    int slot = card != 0 ? op1f_cards_slot(card) : -1;
    if (slot < 0 || slot >= (int)CARDS || op1f_cards_calling() != (u32)slot + 1u) {
        say_no(card, slot, "not from its own frame function");
        return OP1F_TAPE_CONTROL_REFUSED;
    }
    const char* no = no_ask(c);
    i32 answer = no != 0 ? (i32)OP1F_TAPE_CONTROL_REFUSED : 0;
    if (answer == 0) {
        const u32 what = c->what, at = what == (u32)OP1F_TAPE_STOP ? NO_PLACE : c->place;
        const u32 waits = what == (u32)OP1F_TAPE_END_TAKE && at != (u32)OP1F_TAPE_HERE ? 1u : 0u;
        const i32 tape = W_TAPE;
        unsigned was = op1f_mask();
        const i32 speed = W_SPEED;                   // 0: the recording has not set off yet, and which way it goes shows then
        answer = forbids(card, what, at, tape, &no);
        if (answer == 0 && waits && speed != 0 && way_to(at, W_PLACE, speed) == NO_PLACE) {
            answer = OP1F_TAPE_CONTROL_NEVER;
            no = "the tape has passed that place, or its loop returns before it";
        }
        int mine = owner_of(card);
        if (answer == 0 && mine >= 0 && owners[mine].state == OP1F_TAPE_CONTROL_WAITING && owners[mine].at_work) {
            answer = OP1F_TAPE_CONTROL_BUSY;
            no = "its ask before is being carried out";
        }
        for (u32 i = 0; answer == 0 && (what & (u32)MOVES) != 0 && i < (u32)OWNERS; ++i)
            if ((int)i != mine && owners[i].state == OP1F_TAPE_CONTROL_WAITING && (owners[i].what & (u32)MOVES) != 0) {
                answer = OP1F_TAPE_CONTROL_BUSY;
                no = "another pack moves the tape or its loop";
            }
        for (u32 i = 0; answer == 0 && mine < 0 && i < (u32)OWNERS; ++i)
            if (owners[i].card == 0 || owners[i].state == OP1F_TAPE_CONTROL_NONE) mine = (int)i;
        if (answer == 0 && mine < 0) {
            answer = OP1F_TAPE_CONTROL_REFUSED;
            no = "eight other packs keep a tape control's state";
        }
        if (answer == 0) {
            Owner* o = &owners[mine];
            o->card = card;
            o->slot = (u32)slot;
            o->what = what;
            o->at = at;
            o->loop_in = c->loop_in;
            o->loop_out = c->loop_out;
            o->tape = tape;
            o->ended = ended;
            o->place = NO_PLACE;
            o->due = waits ? 0u : 1u;
            o->never = o->at_work = o->dropped = o->frames = o->cut = 0;
            o->state = OP1F_TAPE_CONTROL_WAITING;
            watched = waits ? watched | (1u << (u32)mine) : watched & ~(1u << (u32)mine);
        }
        op1f_unmask(was);
    }
    if (answer != 0) {
        say_no(card, slot, no);
        return answer;
    }
    STOCK_WAKE();
    return 0;
}

extern "C" int op1f_tape_control_state(const Op1fCard* card, unsigned* place) {
    int i = card != 0 ? owner_of(card) : -1;
    const i32 state = i >= 0 ? owners[i].state : (i32)OP1F_TAPE_CONTROL_NONE;
    if (place) *place = state == OP1F_TAPE_CONTROL_DONE ? owners[i].place : NO_PLACE;
    return state;
}

extern "C" void op1f_tape_control_end(const Op1fCard* card) {
    int i = card != 0 ? owner_of(card) : -1;
    if (i < 0) return;
    unsigned was = op1f_mask();
    Owner* o = &owners[i];
    if (o->state == OP1F_TAPE_CONTROL_WAITING && o->at_work) {
        o->dropped = 1;                              // it runs: NONE once it is over
    } else {
        o->state = OP1F_TAPE_CONTROL_NONE;
        watched = watched & ~(1u << (u32)i);
    }
    op1f_unmask(was);
}
