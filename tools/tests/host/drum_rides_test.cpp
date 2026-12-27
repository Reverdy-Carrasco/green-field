// Host test of the base's drum unit (module/build_r21_drum.cpp), base 78: the rides of a card's own drum engine
// (op1f_drum_riding, which op1f_riding hands a drum engine ask to, and op1f_drum_engine_pick: its answers, a sound of
// another engine or of dbox left as it is, no grace of its own and none left over from an earlier pick in the list);
// and a label (module/build_b82_label.h): the text the row shows, one taken by another name left aside with a line, and
// the base's rows known by their number, not their text.
// Built for a 32-bit target, once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/drum_rides_test.cpp -o <out>.js && node <out>.js
// tools/tests/test_drum_rides.py runs it. VERBOSE=1 prints the base's lines.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

typedef unsigned int u32;
typedef unsigned char u8;

static int failures, lines, masks_open, label_aside, label_shown;
static char last_line[300];
static bool verbose = getenv("VERBOSE") != 0;

// The firmware's words: the eight drum slots' engine types and the screen shown.
static u32 mock_types[8], mock_screen = 21;
static u32 mock_word(u32 address) {
    if (address == 0x848d2540u) return mock_screen;
    if (address >= 0x11904734u && address < 0x11904754u) return mock_types[(address - 0x11904734u) >> 2];
    ++failures;
    printf("FAIL: a word read at %08x\n", address);
    return 0;
}
static u32 mock_mask_off() { ++masks_open; return 0x55u; }
static void mock_mask_on(u32 was) { if (was == 0x55u) --masks_open; }

// The catalog: jsoncpp values of twelve bytes, the kind byte at +4; the document, its `drum_types` and dbox's row.
struct Value { const void* p; u8 kind, pad[7]; };
static_assert(sizeof(Value) == 12, "a value is twelve bytes");
static Value doc = {0, 7}, list = {0, 6}, dbox_row = {0, 7}, dbox_type = {"dbox", 4}, none = {0, 0}, scratch = {0, 0};
// Base 82: two rows as the catalog's write is handed them: one of the base's, its number 33 and its text a label; one
// with the same text and a number of the unit's own.
static Value ours_row = {0, 7}, ours_id = {(const void*)33, 1}, theirs_row = {0, 7}, theirs_id = {(const void*)5, 1}, label_type = {"tk", 4};
static int rows_added;
static char texts[8][16];                              // the texts of the rows added, in their order
static int text_count;
static const void* mock_json_member(const void* v, const char* key) {
    if (v == &doc && !strcmp(key, "drum_types")) return &list;
    if (v == &dbox_row && !strcmp(key, "type")) return &dbox_type;
    if ((v == &ours_row || v == &theirs_row) && !strcmp(key, "type")) return &label_type;
    if (v == &ours_row && !strcmp(key, "id")) return &ours_id;
    if (v == &theirs_row && !strcmp(key, "id")) return &theirs_id;
    return &none;
}
static int mock_json_int(const void* v) { return (int)(long)((const Value*)v)->p; }
static u32 mock_json_size(const void* v) { return v == &list ? 1u : 0u; }
static const void* mock_json_element(const void* v, u32 i) { return v == &list && i == 0 ? &dbox_row : &none; }
static void mock_json_make(void*, int) {}
static void* mock_json_place(void* v, const char*) { return v == &doc ? (void*)&list : (void*)&scratch; }
static void* mock_json_append(void* v, const void*) { if (v == &list) ++rows_added; return &scratch; }
static void* mock_json_assign(void* to, const void*) { return to; }
static void mock_json_destroy(void*) {}
static void mock_json_text(void*, const char* text) { if (text_count < 8) strncpy(texts[text_count++], text, 15); }
static void mock_json_number(void*, int) {}

// The firmware's answer for the row the list opens on (the sound's kit), and its pick: each pick handed on kept.
static int kit_answer = -10;
static u8 kit_found = 1;
static int kit_asks;
static int mock_kit_id(u32, u8* found) { ++kit_asks; *found = kit_found; return kit_found ? kit_answer : 0; }
struct Pick { u32 id, slot; };
static Pick picks[64];
static int pick_count;
static void mock_pick(u32 id, u32 slot) { if (pick_count < 64) picks[pick_count] = {id, slot}; ++pick_count; }

#include "../../../module/build_r21_drum.cpp"

// The cards: slot 0 "pa" with the drum engine "tick" (engine 0, id 32), slot 1 "pb" with "tock" (engine 1, id
// 33) as its second ask (its first a kind the drum unit does not take), slot 2 "pc" with no drum engine. Base 82: each
// table carries a label (a drum engine of a page: its head, zeros to +56, the label): tick's "tock", tock's name, left
// aside; tock's "tk", shown.
struct Labelled { Op1fKindHead head; u8 zeros[28]; char label[16]; };
static_assert(sizeof(Labelled) == 72, "a drum engine with a label is 72 bytes");
static Labelled tick_t = {{72, "tick", 0, 0}, {0}, "tock"}, tock_t = {{72, "tock", 0, 0}, {0}, "tk"};
static Op1fKindHead& tick = tick_t.head;
static Op1fKindHead& tock = tock_t.head;
static Op1fAsk asks_a[1] = {{12, 72, &tick}}, asks_b[2] = {{1, 28, &tock}, {12, 72, &tock}}, asks_c[1] = {{1, 28, &tock}};
static Op1fCard card_a, card_b, card_c;
Op1fCards2 op1f_cards_2;
static u32 calling;                                    // the card's slot + 1 whose frame function is called, or 0
extern "C" void op1f_cards_lists() {}
extern "C" int op1f_cards_verdict(unsigned slot) { return slot < op1f_cards_2.count ? 0 : 1; }
extern "C" u32 op1f_cards_calling() { return calling; }
extern "C" void op1f_log(int level, const char*, int, const char* format, ...) {
    ++lines;
    va_list a; va_start(a, format); vsnprintf(last_line, sizeof last_line, format, a); va_end(a);
    if (strstr(last_line, "drum: the label 'tock' of 'tick' of 'pa' is left aside: another row")) ++label_aside;   // base 82
    if (strstr(last_line, "drum: 'tock' of 'pb' rides the drum sampler, entry 33 of the drum's engine list, shown as 'tk'")) ++label_shown;
    if (verbose) fprintf(stderr, "[%d] %s\n", level, last_line);
}

// The values unit's member op1f_engine of each drum slot: what the sound holds; a sound loaded comes with its own.
static char member[8][64];
extern "C" int op1f_keeps_drum_engine_get(unsigned slot, char* out, unsigned room) {
    if (!member[slot][0]) return 0;
    strncpy(out, member[slot], room - 1); out[room - 1] = 0;
    return (int)strlen(out);
}
extern "C" int op1f_keeps_drum_engine_set(unsigned slot, const char* text) { strcpy(member[slot], text ? text : ""); return 0; }
extern "C" unsigned op1f_drum_voices_check(const Op1fAsk*, const Op1fCardSlot*) { return 0; }
extern "C" void op1f_drum_voices_frame() {}
extern "C" void op1f_drum_voices_ride(unsigned, unsigned) {}

#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void card(Op1fCard* c, const char* name, const Op1fAsk* asks, unsigned count) {
    memset(c, 0, sizeof *c);
    c->bytes = 64; c->level = 10; strcpy(c->name, name); c->asks = asks; c->ask_count = count;
}
static void frame() { op1f_drum_frame(); }
static void step(int n) { for (int i = 0; i < n; ++i) frame(); }
// A sound landing on a drum slot, the worker's job done: its type, the member its file holds ("" none), told.
static void land(u32 slot, u32 type, const char* engine) {
    mock_types[slot] = type;
    strcpy(member[slot], engine);
    op1f_drum_changed(OP1F_KEEP_DRUM, slot, OP1F_KEPT_LOADED);
}
static bool picked(u32 id, u32 slot, int from) {
    for (int i = from; i < pick_count && i < 64; ++i) if (picks[i].id == id && picks[i].slot == slot) return true;
    return false;
}
static const u32 LIST = 0x8c0b7074u, KIT = (u32)-10, TICK = 32;

int main() {
    card(&card_a, "pa", asks_a, 1); card(&card_b, "pb", asks_b, 2); card(&card_c, "pc", asks_c, 1);
    op1f_cards_2.count = 3;
    op1f_cards_2.slots[0].card = &card_a; op1f_cards_2.slots[1].card = &card_b; op1f_cards_2.slots[2].card = &card_c;
    for (u32 s = 0; s < 8; ++s) mock_types[s] = 9;
    mock_types[2] = 10;                                                     // drum 3 plays dbox
    op1f_drum_catalog_read(&doc);
    CHECK(drum_count == 2 && rows_added == 2);
    // Base 82: the rows show tick's name (its label is tock's name) and tock's label; the base knows its row by number.
    CHECK(text_count == 2 && !strcmp(texts[0], "tick") && !strcmp(texts[1], "tk"));
    CHECK(op1f_drum_row_is(&ours_row) == 1 && op1f_drum_row_is(&theirs_row) == 0 && op1f_drum_row_is(&dbox_row) == 0);
    step(2);
    CHECK(label_aside == 1 && label_shown == 1);

    // The owner picks tick on drum 1 (a kit) in the list, and closes it.
    mock_screen = 45;
    int from = pick_count;
    op1f_drum_pick_do(TICK, 0, LIST);
    CHECK(pick_count == from);                                              // no firmware pick: the sound stays as it is
    mock_screen = 21;
    step(2);
    CHECK(op1f_drum_engine_on(0) == 0 && !strcmp(member[0], "\"tick\""));

    // 1. op1f_drum_riding, the drum unit's answer to op1f_riding: a card's own engine's rides only.
    CHECK(op1f_drum_riding(0, 0) == 1u);                                    // tick's: drum 1
    CHECK(op1f_drum_riding(1, 1) == 0u && op1f_drum_riding(1, 0) == 0u && op1f_drum_riding(2, 0) == 0u);
    CHECK(op1f_drum_riding(9, 0) == 0u);

    // 2. op1f_drum_engine_pick: tock's pack asks for drum 4, a plain kit. No firmware pick, no grace.
    calling = 2;
    from = pick_count;
    CHECK(op1f_drum_engine_pick(&card_b, 1, 3) == 0);
    CHECK(pick_count == from);
    frame();
    CHECK(op1f_drum_engine_on(3) == 1 && !strcmp(member[3], "\"tock\""));
    CHECK(op1f_drum_riding(1, 1) == 8u);
    CHECK(op1f_drum_engine_pick(&card_b, 1, 3) == 0);                       // again: nothing changes
    CHECK(op1f_drum_engine_pick(&card_b, 1, 0) == OP1F_NOT_HERE);           // rides tick
    CHECK(op1f_drum_engine_pick(&card_b, 1, 2) == OP1F_NOT_HERE);           // plays dbox
    CHECK(op1f_drum_engine_on(0) == 0 && mock_types[2] == 10u);
    CHECK(op1f_drum_engine_pick(&card_b, 0, 4) == OP1F_BAD_NAME);           // not its drum engine ask
    CHECK(op1f_drum_engine_pick(&card_b, 1, 8) == OP1F_BAD_NAME);
    CHECK(op1f_drum_engine_pick(&card_c, 0, 4) == OP1F_BAD_NAME);           // no drum engine
    CHECK(op1f_drum_engine_pick(0, 1, 4) == OP1F_BAD_NAME);
    calling = 1;
    CHECK(op1f_drum_engine_pick(&card_b, 1, 4) == OP1F_NOT_NOW);            // another card's frame
    calling = 2;
    mock_screen = 45;
    CHECK(op1f_drum_engine_pick(&card_b, 1, 4) == OP1F_NOT_NOW);            // the list shows
    mock_screen = 21;
    frame();
    land(4, 9, "");                                                         // a sound loaded, not read back yet
    CHECK(op1f_drum_engine_pick(&card_b, 1, 4) == OP1F_NOT_NOW);
    frame();
    CHECK(op1f_drum_engine_pick(&card_b, 1, 4) == 0);
    frame();
    CHECK(op1f_drum_riding(1, 1) == 0x18u);

    // 3. No grace after a pack's pick: a sound saved on tick, loaded at once, rides tick; a plain kit ends it.
    land(4, 9, "\"tick\"");
    CHECK(op1f_drum_riding(1, 1) == 8u);                                    // drum 5 not read back yet: not said
    frame();
    CHECK(op1f_drum_engine_on(4) == 0 && op1f_drum_riding(0, 0) == 0x11u);
    land(3, 9, "");
    frame();
    CHECK(op1f_drum_engine_on(3) == -1);

    // 4. Nor the grace of an earlier pick in the list: tick picked on drum 6, the cursor on to a kit, the list
    // closed; tock's pick then, and a sound saved on tick loaded: it rides tick.
    mock_screen = 45;
    op1f_drum_pick_do(TICK, 5, LIST);
    op1f_drum_pick_do(KIT, 5, LIST);
    land(5, 9, "");
    mock_screen = 21;
    step(2);
    CHECK(op1f_drum_engine_pick(&card_b, 1, 5) == 0);
    frame();
    land(5, 9, "\"tick\"");
    frame();
    CHECK(op1f_drum_engine_on(5) == 0);

    // 5. A pick in the list ends a ride the pack's pick began, as any ride.
    CHECK(op1f_drum_engine_pick(&card_b, 1, 7) == 0);
    frame();
    mock_screen = 45;
    op1f_drum_pick_do(KIT, 7, LIST);
    frame();
    CHECK(op1f_drum_engine_on(7) == -1);
    mock_screen = 21;
    step(2);

    CHECK(masks_open == 0);
    if (failures) { printf("%d failure(s)\n", failures); return 1; }
    printf("all drum rides cases passed\n");
    return 0;
}
