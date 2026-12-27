// Base 80: a key's press handed on later. A pack that took a key's down from its input function may hand that press to
// the unit afterwards, as if it had not taken it: the unit's own handling of the key runs then, as an answer of 0 would
// have let it run at the press (module/build_r6e_card.h, "Base 80: a key's press handed on later", says the interface
// and its rules).
//
// What the unit is handed. The cards unit (module/build_r6d_cards.cpp) tells this unit every down it offered to the
// packs, with the slot + 1 of the pack that took it (op1f_key_pass_took): for a taken one, the firmware's sixteen-byte
// record of the press is copied here, since the record the firmware hands lives only for the call. op1f_key_pass hands
// that copy to the cards unit (op1f_cards_key_hand), which does with it now what an answer of 0 at the press would have
// done, the packs aside, which are not offered it again: the base's own takers after the packs (the top page, T1 back to
// the list of packs, the LFO page's red tap, the hosted page), and else the unit's own key-down function, the plain or
// the shifted one as the press came, from the room the base's input stub runs it from (module/build_r5_input.s), so
// that the packs' offer is not made again. The unit's handling runs inside the call, on the caller's thread, and its
// time is left out of the pack's.
//
// The up. An up goes where its down went: the cards unit asks op1f_key_pass_owed at the key's up, after the pack that
// took the down was told it as before, and sends the up where the press went (op1f_cards_key_hand's answer, kept
// here). It asks too before any new down of a key, so that an up still owed is sent first and the key never stays
// down. The press kept is let go at the ask, so a press is handed on at most once, and never after its up has gone.
//
// From where. Inside the card's own input function only (op1f_cards_input_now): in the call that tells it that key's
// up, on whichever thread it came; or in any call that came on the key thread, for a key that comes on the key thread
// (outside 13 to 53, the keys that may come on the audio thread). So the press, the hand-on and the up of one key are
// never on two threads at once. The keys 0 to 64 only, the firmware's.
//
// Threads: the key thread, or the thread that hands a key of 13 to 53 in; nothing is logged, nothing waited for. The
// words of one key are written in masked instants. Compiled for the PC with OP1F_HOST defined, by a harness
// (tools/tests/host/key_pass_test.cpp) that defines the cards unit's stand-ins before it takes this file in.

#include "build_r6e_card.h"

typedef unsigned int u32;

enum { KEYS = 65, NOTE_KEYS_FIRST = 13, NOTE_KEYS_LAST = 53, RECORD_WORDS = 4 };
// op1f_cards_input_now's answer (module/build_r6d_cards.cpp): inside the card's input call, the event on the key
// thread, its what in bits 8 to 15, its key in bits 16 to 23.
enum { NOW_IN = 1, NOW_KEYED = 2 };

const unsigned op1f_key_pass_1 = 1;                     // the mark: its address is not 0 on base 80 on

// The cards unit's: the slot of a card the base has in use, or -1; and the event of the card's input call around the
// caller, 0 when there is none.
extern "C" int op1f_cards_slot(const Op1fCard* card) OP1F_NAMED("op1f_cards_slot");
extern "C" unsigned op1f_cards_input_now(const Op1fCard* card) OP1F_NAMED("op1f_cards_input_now");

// The cards unit's: the press handed on now, what an answer of 0 at the press would have done (the packs aside): where
// it went, 1 to 5, or 0 when not from the card's input call (nothing done).
extern "C" unsigned op1f_cards_key_hand(const Op1fCard* card, const u32* record, int shifted) OP1F_NAMED("op1f_cards_key_hand");

#ifdef OP1F_HOST
#define MASK_OFF(mask) ((void)((mask) = 0))
#define MASK_ON(mask) ((void)(mask))
#else
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#endif

// A key at a time, by its number.
static struct {
    u32 who[KEYS];                                      // the slot + 1 of the pack that took the down and may hand it on; 0 none
    u32 shifted[KEYS];                                  // it came through the shifted key-down function
    u32 record[KEYS][RECORD_WORDS];                     // the firmware's record of the press, copied
    u32 owed[KEYS];                                     // the down was handed on: where it went (op1f_cards_key_hand), its up owed there
} keys;

// From the cards unit, at every down it offered to the packs: the record, whether it came shifted, and the slot + 1 of
// the pack that took it (0: none took it, and nothing of an earlier press of that key is kept).
extern "C" void op1f_key_pass_took(const unsigned* record, int shifted, unsigned who) OP1F_NAMED("op1f_key_pass_took");
extern "C" void op1f_key_pass_took(const unsigned* record, int shifted, unsigned who) {
    if (record == 0 || record[0] >= (u32)KEYS) return;
    u32 key = record[0], mask;
    MASK_OFF(mask);
    keys.who[key] = 0;                                  // an up still owed was sent before this down (op1f_key_pass_owed)
    if (who != 0) {
        for (u32 w = 0; w < (u32)RECORD_WORDS; ++w) keys.record[key][w] = record[w];
        keys.shifted[key] = shifted ? 1u : 0u;
        keys.who[key] = who;
    }
    MASK_ON(mask);
}

// From the cards unit, at the up of a key a pack took (after that pack was told it), and before any new down of a key:
// where the up is owed, 0 for nowhere (the down was not handed on), else op1f_cards_key_hand's answer, and the up goes
// there. The press kept and the debt are let go either way.
extern "C" unsigned op1f_key_pass_owed(unsigned key) OP1F_NAMED("op1f_key_pass_owed");
extern "C" unsigned op1f_key_pass_owed(unsigned key) {
    if (key >= (u32)KEYS) return 0;
    u32 mask, owed;
    MASK_OFF(mask);
    owed = keys.owed[key];
    keys.owed[key] = 0;
    keys.who[key] = 0;
    MASK_ON(mask);
    return owed;
}

extern "C" int op1f_key_pass(const Op1fCard* card, const Op1fInput* event) {
    int slot = op1f_cards_slot(card);
    if (slot < 0 || event == 0) return OP1F_BAD_NAME;
    if (event->what != (u32)OP1F_DOWN && event->what != (u32)OP1F_DOWN_SHIFT) return OP1F_BAD_NAME;   // a turn, an up
    u32 key = event->key;
    if (key >= (u32)KEYS) return OP1F_BAD_NAME;
    u32 now = op1f_cards_input_now(card);
    if ((now & (u32)NOW_IN) == 0) return OP1F_NOT_NOW;                             // not inside this card's input function
    u32 its_up = ((now >> 8) & 0xffu) == (u32)OP1F_UP && ((now >> 16) & 0xffu) == key;
    u32 keyed = (now & (u32)NOW_KEYED) != 0 && (key < (u32)NOTE_KEYS_FIRST || key > (u32)NOTE_KEYS_LAST);
    if (!its_up && !keyed) return OP1F_NOT_NOW;
    u32 record[RECORD_WORDS], shifted, mask;
    MASK_OFF(mask);
    if (keys.who[key] != (u32)slot + 1u) {
        MASK_ON(mask);
        return OP1F_EMPTY;                                                          // no press of that key kept for this pack
    }
    for (u32 w = 0; w < (u32)RECORD_WORDS; ++w) record[w] = keys.record[key][w];
    shifted = keys.shifted[key];
    keys.who[key] = 0;                                                              // handed on once
    MASK_ON(mask);
    u32 to = op1f_cards_key_hand(card, record, (int)shifted);
    if (to == 0) {                                                                  // not from the card's input call after all
        keys.who[key] = (u32)slot + 1u;
        return OP1F_NOT_NOW;
    }
    keys.owed[key] = to;
    return 0;
}
