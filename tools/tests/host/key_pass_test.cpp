// Host test of the base's key press handed on later (module/build_b80_key_pass.cpp, base 80): a pack takes a key's
// press and, at the key's up with no other key pressed meanwhile, hands the press to the unit, which sees it (its
// record as the firmware handed it in, through the plain or the shifted key-down function) and then the up; with
// another key pressed meanwhile it hands nothing on and the unit sees neither. Refused: from the frame function, from
// another card's input call, for a knob's turn or an up, for a key past 64, for a card not in use, for a press the card
// did not take, twice, after the up went by, and for a key of 13 to 53 outside its own up's call; a key outside 13 to
// 53 handed on from another key's call on the key thread, its up then going to the unit. Where the base's own takers
// would take the press now, they get it and its up, not the unit: the hosted page drops a knob's press, the top page
// takes a key. An up still owed when a new down of the key comes goes first. The cards unit's side (the offer, the up
// to whom the down went, whose input call runs now, op1f_cards_key_hand and the owed up) is a stand-in here that does
// as module/build_r6d_cards.cpp does: the cards unit itself is compiled for the unit only (its PC stand-ins for the
// firmware are not in this tree), and tools/tests/test_key_pass.py holds its text to the same order.
// Built for a 32-bit target (the card header holds four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/key_pass_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_key_pass.py runs it.
#include <cstdio>
#include <cstring>

typedef unsigned int u32;

#include "../../../module/build_r6e_card.h"

// What the unit was handed, in order: 'D' a down (its record), 'S' a shifted down, 'U' an up.
static char unit_kind[32];
static u32 unit_record[32][4];
static u32 unit_count;
static void unit_saw(char kind, const u32* record, u32 key) {
    if (unit_count < 32) {
        unit_kind[unit_count] = kind;
        for (int w = 0; w < 4; ++w) unit_record[unit_count][w] = record ? record[w] : (w == 0 ? key : 0u);
    }
    ++unit_count;
}
// The base's own takers after the packs, as the cards unit asks them: the top page (it takes every key while it is up)
// and the hosted page (it drops a knob's click or press, 54 to 57 and 61 to 64). 'T' and 'H' in the unit's list mark
// what they were handed instead of the unit.
static u32 top_up, hosted_up;
enum { TO_UNIT = 1, TO_TOP = 2, TO_HOSTED = 5 };
static u32 base_takes(u32 key) {
    if (top_up) return TO_TOP;
    if (hosted_up && ((key >= 54 && key <= 57) || (key >= 61 && key <= 64))) return TO_HOSTED;
    return 0;
}
static const Op1fCard* now_card;
extern "C" unsigned op1f_cards_key_hand(const Op1fCard* card, const u32* record, int shifted) {
    if (card == 0 || card != now_card) return 0;
    u32 to = base_takes(record[0]);
    if (to == TO_TOP) { unit_saw('T', record, 0); return to; }
    if (to == TO_HOSTED) { unit_saw('H', record, 0); return to; }
    unit_saw(shifted ? 'S' : 'D', record, 0);
    return TO_UNIT;
}

// The cards unit's stand-ins: the cards served, and the input call running now (its card, its event, its thread).
static const Op1fCard* served[4];
extern "C" int op1f_cards_slot(const Op1fCard* card) {
    for (int i = 0; i < 4; ++i) if (card != 0 && served[i] == card) return i;
    return -1;
}
static u32 now_what, now_key, now_keyed;
extern "C" unsigned op1f_cards_input_now(const Op1fCard* card) {
    if (card == 0 || card != now_card) return 0;
    return 1u | (now_keyed ? 2u : 0u) | (now_what & 0xffu) << 8 | (now_key & 0xffu) << 16;
}

#include "../../../module/build_b80_key_pass.cpp"

static int failures;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

// The pack: it takes the keys in `takes`, keeps the press it took, and at the key's up hands it on when no other key
// went down meanwhile. A test may also have it hand on a given press during another key's down (`pass_at_down`).
static Op1fCard pack_card, other_card, stranger;
static u32 takes[128];
static Op1fInput kept_press[128];
static u32 other_down_since[128];
static int answer_at_up[128];
static u32 pass_at_down = 0xffffffffu, pass_at_down_key;
static int answer_at_down;
static u32 told_up[128];

static int call_input(const Op1fCard* card, const Op1fInput* e, int (*fn)(const Op1fInput*)) {
    const Op1fCard* was_card = now_card;
    u32 was_what = now_what, was_key = now_key, was_keyed = now_keyed;
    now_card = card; now_what = e->what; now_key = e->key; now_keyed = e->thread;
    int answer = fn(e);
    now_card = was_card; now_what = was_what; now_key = was_key; now_keyed = was_keyed;
    return answer;
}

static int pack_input(const Op1fInput* e) {
    if (e->what == (u32)OP1F_UP) {
        ++told_up[e->key];
        if (!other_down_since[e->key]) answer_at_up[e->key] = op1f_key_pass(&pack_card, &kept_press[e->key]);
        return 0;
    }
    if (e->what == (u32)OP1F_TURN) return 0;
    for (u32 k = 0; k < 128; ++k) other_down_since[k] = 1;   // any down: the keys held saw another key
    if (pass_at_down == e->key) answer_at_down = op1f_key_pass(&pack_card, &kept_press[pass_at_down_key]);
    if (!takes[e->key]) return 0;
    kept_press[e->key] = *e;                                  // the pack's own copy; `record` is not kept by the base's rules
    kept_press[e->key].record = 0;
    other_down_since[e->key] = 0;
    return 1;
}

// The cards unit's dispatch, as module/build_r6d_cards.cpp does it: the down offered to the pack, the record handed
// to op1f_key_pass_took with the taker; a down nobody took goes to the unit. An up goes where its down went: to the
// pack that took the down (told, its answer not looked at), then to the unit when op1f_key_pass_up says the down was
// handed on.
enum { HELD_TOP = 0xff, HELD_HOSTED = 0xfe };
static u32 held[128];
static u32 clock_word = 1000;
static void owed_up(u32 key, u32 to) {
    if (to == TO_TOP) unit_saw('t', 0, key);
    else if (to == TO_UNIT) unit_saw('U', 0, key);            // the hosted page drops it
}
static void down(u32 key, int shifted) {
    u32 record[4] = { key, 127u, ++clock_word, 0x55u };
    u32 owed = op1f_key_pass_owed(key);                       // an up still owed goes first
    if (owed) owed_up(key, owed);
    if (top_up) { held[key] = HELD_TOP; unit_saw('T', record, 0); return; }
    Op1fInput e; memset(&e, 0, sizeof e);
    e.bytes = sizeof e; e.what = shifted ? OP1F_DOWN_SHIFT : OP1F_DOWN; e.key = key; e.record = record;
    e.thread = key < 13 || key > 53 ? (u32)OP1F_KEY_THREAD : 0u;
    u32 who = call_input(&pack_card, &e, pack_input) ? 2u : 0u;   // the pack serves in slot 1
    op1f_key_pass_took(record, shifted, who);
    held[key] = who;
    if (who != 0) return;
    if (base_takes(key) == TO_HOSTED) { held[key] = HELD_HOSTED; unit_saw('H', record, 0); return; }
    unit_saw(shifted ? 'S' : 'D', record, 0);
}
static void up(u32 key) {
    u32 who = held[key];
    held[key] = 0;
    if (who == HELD_TOP) { unit_saw('t', 0, key); return; }
    if (who == HELD_HOSTED) return;
    if (who == 0) { unit_saw('U', 0, key); return; }
    Op1fInput e; memset(&e, 0, sizeof e);
    e.bytes = sizeof e; e.what = OP1F_UP; e.key = key;
    e.thread = key < 13 || key > 53 ? (u32)OP1F_KEY_THREAD : 0u;
    call_input(&pack_card, &e, pack_input);
    u32 owed = op1f_key_pass_owed(key);
    if (owed) owed_up(key, owed);
}

static void fresh() {
    unit_count = 0;
    memset(takes, 0, sizeof takes);
    memset(answer_at_up, 0x7f, sizeof answer_at_up);
    memset(told_up, 0, sizeof told_up);
    pass_at_down = 0xffffffffu;
    answer_at_down = 0x7f7f7f7f;
    top_up = hosted_up = 0;
}

int main() {
    memset(&pack_card, 0, sizeof pack_card); strncpy(pack_card.name, "seqkey", 16);
    memset(&other_card, 0, sizeof other_card); strncpy(other_card.name, "other", 16);
    memset(&stranger, 0, sizeof stranger); strncpy(stranger.name, "not served", 16);
    served[1] = &pack_card;
    served[2] = &other_card;
    CHECK(&op1f_key_pass_1 != 0 && op1f_key_pass_1 == 1u);

    // 1. Pressed alone: the press is taken, and handed on at the up; the unit sees the press, its record as it came,
    // and then the up.
    fresh();
    takes[15] = 1;
    down(15, 0);
    CHECK(unit_count == 0);
    u32 clock_at_press = clock_word;
    up(15);
    CHECK(answer_at_up[15] == 0);
    CHECK(told_up[15] == 1);
    CHECK(unit_count == 2);
    CHECK(unit_kind[0] == 'D' && unit_record[0][0] == 15u && unit_record[0][1] == 127u && unit_record[0][2] == clock_at_press && unit_record[0][3] == 0x55u);
    CHECK(unit_kind[1] == 'U' && unit_record[1][0] == 15u);

    // 2. Held with another key pressed meanwhile (the pack takes that one too): nothing handed on, the unit sees
    // neither the press nor the up of either.
    fresh();
    takes[15] = 1; takes[36] = 1;
    down(15, 0);
    down(36, 0);
    up(36);
    up(15);
    CHECK(answer_at_up[15] == 0x7f7f7f7f);
    CHECK(answer_at_up[36] == 0);                             // 36 alone since its own down: handed on
    CHECK(unit_count == 2 && unit_kind[0] == 'D' && unit_record[0][0] == 36u && unit_kind[1] == 'U' && unit_record[1][0] == 36u);

    // 3. A shifted press goes back through the shifted key-down function.
    fresh();
    takes[5] = 1;
    down(5, 1);
    up(5);
    CHECK(answer_at_up[5] == 0);
    CHECK(unit_count == 2 && unit_kind[0] == 'S' && unit_record[0][0] == 5u && unit_kind[1] == 'U');

    // 4. From the frame function (no input call around it): refused, nothing handed; the up then stays the pack's.
    fresh();
    takes[5] = 1;
    down(5, 0);
    now_card = 0;
    CHECK(op1f_key_pass(&pack_card, &kept_press[5]) == OP1F_NOT_NOW);
    // ... and from another card's input call
    now_card = &other_card; now_what = OP1F_DOWN; now_key = 6; now_keyed = 1;
    CHECK(op1f_key_pass(&pack_card, &kept_press[5]) == OP1F_NOT_NOW);
    // ... and another card naming a press it did not take, from its own call
    CHECK(op1f_key_pass(&other_card, &kept_press[5]) == OP1F_EMPTY);
    now_card = 0;
    CHECK(unit_count == 0);
    other_down_since[5] = 1;                                  // the pack hands nothing on at the up
    up(5);
    CHECK(unit_count == 0);

    // 5. A knob's turn, an up, a key past 64, no event, a card not in use: refused, from the card's own input call.
    fresh();
    takes[5] = 1;
    down(5, 0);
    now_card = &pack_card; now_what = OP1F_DOWN; now_key = 6; now_keyed = 1;
    Op1fInput turn; memset(&turn, 0, sizeof turn); turn.bytes = sizeof turn; turn.what = OP1F_TURN; turn.key = 0; turn.turn = 1024;
    CHECK(op1f_key_pass(&pack_card, &turn) == OP1F_BAD_NAME);
    Op1fInput let_go = kept_press[5]; let_go.what = OP1F_UP;
    CHECK(op1f_key_pass(&pack_card, &let_go) == OP1F_BAD_NAME);
    Op1fInput far = kept_press[5]; far.key = 65;
    CHECK(op1f_key_pass(&pack_card, &far) == OP1F_BAD_NAME);
    CHECK(op1f_key_pass(&pack_card, 0) == OP1F_BAD_NAME);
    CHECK(op1f_key_pass(&stranger, &kept_press[5]) == OP1F_BAD_NAME);
    CHECK(op1f_key_pass(0, &kept_press[5]) == OP1F_BAD_NAME);
    CHECK(unit_count == 0);
    // 6. Handed on from another key's call on the key thread while held: then not twice; its up goes to the unit
    // after the pack is told it.
    CHECK(op1f_key_pass(&pack_card, &kept_press[5]) == 0);
    CHECK(unit_count == 1 && unit_kind[0] == 'D' && unit_record[0][0] == 5u);
    CHECK(op1f_key_pass(&pack_card, &kept_press[5]) == OP1F_EMPTY);
    now_card = 0;
    other_down_since[5] = 1;
    up(5);
    CHECK(told_up[5] == 1);
    CHECK(unit_count == 2 && unit_kind[1] == 'U' && unit_record[1][0] == 5u);

    // 7. After the up went by (nothing handed on): refused, nothing handed.
    fresh();
    takes[7] = 1;
    down(7, 0);
    other_down_since[7] = 1;
    up(7);
    now_card = &pack_card; now_what = OP1F_DOWN; now_key = 6; now_keyed = 1;
    CHECK(op1f_key_pass(&pack_card, &kept_press[7]) == OP1F_EMPTY);
    now_card = 0;
    CHECK(unit_count == 0);

    // 8. A key of 13 to 53 only in its own up's call: from another key's down on the key thread it is refused.
    fresh();
    takes[15] = 1;
    down(15, 0);
    pass_at_down = 6; pass_at_down_key = 15;
    down(6, 0);                                               // not taken: goes to the unit
    CHECK(answer_at_down == OP1F_NOT_NOW);
    CHECK(unit_count == 1 && unit_kind[0] == 'D' && unit_record[0][0] == 6u);
    up(6);
    up(15);                                                   // another key went down meanwhile: nothing handed
    CHECK(unit_count == 2 && unit_kind[1] == 'U' && unit_record[1][0] == 6u);

    // 9. A key outside 13 to 53 handed on from another key's down on the key thread: the unit sees it before that
    // key, which nobody took.
    fresh();
    takes[5] = 1;
    down(5, 0);
    pass_at_down = 6; pass_at_down_key = 5;
    down(6, 0);
    CHECK(answer_at_down == 0);
    CHECK(unit_count == 2 && unit_kind[0] == 'D' && unit_record[0][0] == 5u && unit_kind[1] == 'D' && unit_record[1][0] == 6u);
    up(6);
    up(5);
    CHECK(unit_count == 4 && unit_kind[2] == 'U' && unit_record[2][0] == 6u && unit_kind[3] == 'U' && unit_record[3][0] == 5u);

    // 10. A press the pack did not take (the unit had it): nothing kept, nothing handed.
    fresh();
    down(5, 0);
    now_card = &pack_card; now_what = OP1F_DOWN; now_key = 6; now_keyed = 1;
    Op1fInput untaken; memset(&untaken, 0, sizeof untaken); untaken.what = OP1F_DOWN; untaken.key = 5;
    CHECK(op1f_key_pass(&pack_card, &untaken) == OP1F_EMPTY);
    now_card = 0;
    up(5);
    CHECK(unit_count == 2 && unit_kind[0] == 'D' && unit_kind[1] == 'U');

    // 11. Under the hosted page a host takes the knob's press 61 and hands it on at its up: the hosted page drops it,
    // as it would have at the press, and its up; the unit sees neither.
    fresh();
    takes[61] = 1;
    hosted_up = 1;
    down(61, 0);
    up(61);
    CHECK(answer_at_up[61] == 0);
    CHECK(told_up[61] == 1);
    CHECK(unit_count == 1 && unit_kind[0] == 'H' && unit_record[0][0] == 61u);
    // ... and a click the host does not take is dropped there at the press, as before
    down(55, 0);
    up(55);
    CHECK(unit_count == 2 && unit_kind[1] == 'H');

    // 12. The top page comes up while the key is held: the press handed on at the up goes to the top page, and so does
    // its up; the unit sees neither.
    fresh();
    takes[5] = 1;
    down(5, 0);
    top_up = 1;
    up(5);
    CHECK(answer_at_up[5] == 0);
    CHECK(unit_count == 2 && unit_kind[0] == 'T' && unit_record[0][0] == 5u && unit_kind[1] == 't' && unit_record[1][0] == 5u);

    // 13. A press handed on while held, then a new down of the same key before its up: the up owed goes to the unit
    // first, then the new down is handled as any (taken again by the pack); its up is the pack's.
    fresh();
    takes[5] = 1;
    down(5, 0);
    pass_at_down = 6; pass_at_down_key = 5;
    down(6, 0);
    CHECK(answer_at_down == 0);
    pass_at_down = 0xffffffffu;
    down(5, 0);
    CHECK(unit_count == 3 && unit_kind[0] == 'D' && unit_record[0][0] == 5u && unit_kind[1] == 'D' && unit_record[1][0] == 6u
          && unit_kind[2] == 'U' && unit_record[2][0] == 5u);
    other_down_since[5] = 1;
    up(5);
    up(6);
    CHECK(unit_count == 4 && unit_kind[3] == 'U' && unit_record[3][0] == 6u);

    if (failures) { printf("key pass host test: %d failure(s)\n", failures); return 1; }
    printf("key pass host test: ok\n");
    return 0;
}
