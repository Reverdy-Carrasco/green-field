// Base 56: the tape gain. Any number of packs lower the tape's tracks at once, each with a function of its own, and the
// base multiplies what they ask into one gain a track (module/build_r6e_card.h, "Base 56: the tape gain", says the
// interface and its rules).
//
// Where it meets the firmware (the base's table, profiles/op1f-1.7.3.json): once a block of 64 frames, while the tape
// moves, the tape's block driver calls the firmware's function 0x8f01eab8 just before it reads the tape's block (the
// call at 0x11a08242, in L1 code; on a stopped tape the driver reads no block and makes no such call). The base's
// place takes that call. op1f_tape_gain_place makes the firmware's call first, as it was (one argument, a pointer to
// a word of the driver's; nothing on the stack; the driver uses nothing the function returns, but reads the word
// behind the pointer again after the call, and the function may write it: ours hands the pointer on as it came and
// leaves that word alone), then multiplies the joined functions' gains for tracks 1 to 4 into the four words of the
// tape's own gain for this block at 0x11905aa8 (Q1.31, tracks 1 to 4 in order). The driver sets each of those words before this call, full or 0 for a track a held track key solos
// out, and the block's read multiplies them into the tracks' sound after it; so a gain written here lowers what is
// heard in this block and nothing else. Nothing else of the firmware is read or written here (base 71's capture,
// asked at the same place, reads words of its own: module/build_b71_tape_capture.cpp).
//
// The list: a joiner writes the function first and the count after, one word each, inside op1f_mask's section, so two
// joiners cannot take the same place; the audio thread reads the count once a block, then the functions below it, so
// it never calls a place not yet written. Nothing is ever taken off the list.
//
// Threads: op1f_tape_gain_join from a frame function (the display thread: it logs); op1f_tape_gain from any thread;
// op1f_tape_gain_place on the audio thread, from the place (no line logged, no float, no division, nothing of a
// runtime). Compiled for the PC with OP1F_HOST defined, by a harness (tools/tests/host/tape_gain_test.cpp) that
// defines the stand-ins named below before it takes this file in.

#include "build_r6e_card.h"

typedef unsigned int u32;
typedef int i32;

typedef void (*TapeBeforeReadFn)(int* word);      // a pointer to a word of the driver's, read again after the call

#ifdef OP1F_HOST
extern "C" volatile i32 mock_tape_words[4];          // the stand-ins for the tape's four gain words and the function
extern "C" void mock_before_read(int* word);
#define TAPE_WORDS mock_tape_words
#define BEFORE_READ mock_before_read
static inline i32 mult_t(i32 a, i32 b) {             // the fraction multiply, truncated, for gains 0 to full
    return (i32)(((long long)a * (long long)b) >> 31);
}
#else
#define STOCK_TAPE_BEFORE_READ ((TapeBeforeReadFn)0x8f01eab8u)   // called by the tape's block driver just before its read
#define TAPE_WORDS ((volatile i32*)0x11905aa8u)                  // tracks 1 to 4: the tape's own gain for this block, Q1.31
#define BEFORE_READ STOCK_TAPE_BEFORE_READ
static inline i32 mult_t(i32 a, i32 b) {             // the fraction multiply, truncated
    i32 r;
    asm("%0 = %1 * %2 (T);" : "=d"(r) : "d"(a), "d"(b));
    return r;
}
#endif

static const char LOG_FILE[] = "../src/main/op1f_tape_gain.cpp";
enum { TRACKS = OP1F_TAPE_GAIN_TRACKS, STOCK_TRACKS = 4, JOINS = OP1F_TAPE_GAIN_JOINS };
static const i32 FULL = 0x7fffffff;

const char op1f_tape_gain_1 = 1;                     // the mark: its address is not 0 on base 56 on

static Op1fTapeGainFn volatile joined[JOINS];        // the joined functions, in the order they joined
extern "C" volatile u32 op1f_tape_gain_joins OP1F_NAMED("op1f_tape_gain_joins");       // how many: written after the function
volatile u32 op1f_tape_gain_joins;
extern "C" u32 op1f_tape_gain_refused OP1F_NAMED("op1f_tape_gain_refused");            // joins answered 0
u32 op1f_tape_gain_refused;
extern "C" u32 op1f_tape_gain_blocks OP1F_NAMED("op1f_tape_gain_blocks");              // blocks the place saw (audio thread)
u32 op1f_tape_gain_blocks;
extern "C" u32 op1f_tape_gain_lowered OP1F_NAMED("op1f_tape_gain_lowered");            // of them, blocks it lowered a track 1-4 in
u32 op1f_tape_gain_lowered;
static volatile i32 product[TRACKS] = { FULL, FULL, FULL, FULL, FULL, FULL, FULL, FULL };   // this block's gain a track
static i32 asked[TRACKS];                            // the eight words a joined function is handed, full before each call

extern "C" int op1f_tape_gain_join(const Op1fCard* card, Op1fTapeGainFn fn) {
    if (card == 0 || fn == 0) {
        ++op1f_tape_gain_refused;
        return 0;
    }
    int answer = 1, added = 0;
    u32 count;
    unsigned was = op1f_mask();
    count = op1f_tape_gain_joins;
    u32 k = 0;
    while (k < count && joined[k] != fn) ++k;
    if (k == count) {                                // a new one: the function first, then the count
        if (count < (u32)JOINS) {
            joined[count] = fn;
            op1f_tape_gain_joins = count + 1;
            added = 1;
        } else {
            answer = 0;
            ++op1f_tape_gain_refused;
        }
    }
    op1f_unmask(was);
    if (added) op1f_log(3, LOG_FILE, 1, "tape gain: '%.16s' joined (%u of %u)", card->name, count + 1, (u32)JOINS);
    else if (!answer) op1f_log(2, LOG_FILE, 2, "tape gain: '%.16s' not joined: the list is full (%u)", card->name, (u32)JOINS);
    return answer;
}

extern "C" const volatile int* op1f_tape_gain(void) {
    return product;
}

// Audio thread, once a block, at the place: the firmware's call as it was, then every joined function's gains
// multiplied, in the order they joined, into one gain a track; tracks 1 to 4's into the tape's own gain words. With no
// function joined and no capture waiting or running it writes nothing.
//
// Base 71: a capture of one stock track (module/build_b71_tape_capture.cpp) is asked first, after the firmware's call:
// while it waits or runs, op1f_tape_capture_block answers the track it hears, and the other three stock tracks are
// set to 0 for this block after the joined functions' product, and tracks 5 to 8 to 0 in op1f_tape_gain's words.
extern "C" int op1f_tape_capture_block(void) OP1F_NAMED("op1f_tape_capture_block");
// Base 87: and the recordings a pack has asked to end at a place (module/build_b87_tape_controls.cpp): it changes no gain.
extern "C" void op1f_tape_controls_block(void) OP1F_NAMED("op1f_tape_controls_block");
static u32 capture_lowered;                          // the last block's words carry a capture's zeros
extern "C" void op1f_tape_gain_place(int* word) OP1F_NAMED("op1f_tape_gain_place");
extern "C" void op1f_tape_gain_place(int* word) {
    BEFORE_READ(word);
    ++op1f_tape_gain_blocks;
    op1f_tape_controls_block();
    int heard = op1f_tape_capture_block();           // Base 71: -1, or the one stock track a capture hears
    u32 count = op1f_tape_gain_joins;                // once: the functions below it are written
    if (count == 0 && heard < 0) {
        if (capture_lowered) {                       // a capture's zeros taken back: full, as with nothing joined
            capture_lowered = 0;
            for (u32 t = 0; t < (u32)TRACKS; ++t) product[t] = FULL;
        }
        return;
    }
    i32 now[TRACKS];
    for (u32 t = 0; t < (u32)TRACKS; ++t) now[t] = FULL;
    for (u32 k = 0; k < count; ++k) {
        Op1fTapeGainFn fn = joined[k];
        for (u32 t = 0; t < (u32)TRACKS; ++t) asked[t] = FULL;
        fn(asked);
        for (u32 t = 0; t < (u32)TRACKS; ++t) {
            i32 g = asked[t];
            if (g == FULL) continue;                 // full: nothing to multiply
            if (g < 0) g = 0;
            now[t] = now[t] == FULL ? g : mult_t(now[t], g);
        }
    }
    if (heard >= 0)                                  // Base 71: the capture's track alone heard
        for (u32 t = 0; t < (u32)TRACKS; ++t)
            if (t != (u32)heard) now[t] = 0;
    capture_lowered = heard >= 0 ? 1u : 0u;
    u32 lowered = 0;
    for (u32 t = 0; t < (u32)STOCK_TRACKS; ++t) {
        i32 p = now[t];
        if (p == FULL) continue;                     // the word stays as the driver left it
        i32 w = TAPE_WORDS[t];
        TAPE_WORDS[t] = w == FULL ? p : mult_t(w, p);
        lowered = 1;
    }
    for (u32 t = 0; t < (u32)TRACKS; ++t) product[t] = now[t];
    op1f_tape_gain_lowered += lowered;
}
