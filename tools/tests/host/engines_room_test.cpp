// Host test of base 48's room for the engines' sounds (module/build_r6d_engines.cpp: user_sounds, say_count,
// weigh_room): an engine's missing sounds weighed against the firmware's count of the user sounds, by the base's own
// limits (500, 100 with the classic content, 20 left free) while the check before a user sound is added is the
// firmware's own, and by that check's answer once a pack holds it. Base 85: an engine switched off, by one render or by
// the guard, brought back (op1f_engines_back): its voices reset and fresh, the red box told back once with the reason
// its line told. Built for a 32-bit target (the card header holds
// four-byte addresses), once, and run once for every case: tools/tests/test_engines_room.py, with emscripten and node,
//   em++ -std=c++17 -DOP1F_HOST -I module -I tools/tests/host tools/tests/host/engines_room_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. VERBOSE=1 prints the base's lines.
//
// The check's first eight bytes are made up here: four of our own and four worked out so that their CRC-32 is the one
// the unit holds for the firmware's (MAY_ADD_STOCK_CRC). No byte of the firmware is in this file.
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#define __attribute__(x)                                // Visual Studio's compiler has no weak names: the harness defines them
#endif
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// Base 85: the red box told that an engine is back (op1f_lost_back), kept.
static unsigned backs, back_slot, back_why;
static void told_back(unsigned slot, unsigned why) { ++backs; back_slot = slot; back_why = why; }
#define LOST_BACK(slot, why) told_back(slot, why)

#include "../../../module/build_r6d_engines.cpp"

// ---------------------------------------------------------------- the model

static unsigned synth_total, drum_total, synth_counting, drum_counting, classic_on, masked;
static int user_count;
static unsigned may_add_answer, may_add_calls, count_calls;
static int count_begins_at_disk_read;                 // a count of the firmware begins while the base reads the disk
static unsigned char head_bytes[8];
static unsigned fails;
static const char* now_case = "";
static std::vector<std::string> said;          // "<level> <line> <text>"

static void fatal(const char* what, unsigned a) {
    printf("FATAL in %s: %s 0x%08x\n", now_case, what, a);
    exit(2);
}

static unsigned clock_now, six_ours;                  // base 85: the clock a render moves; the six words hold the base's objects
unsigned int mock_rd32(unsigned int a) {
    if (a == (unsigned)SYNTH_TOTAL) return synth_total;
    if (a == (unsigned)DRUM_TOTAL) return drum_total;
    if (a == (unsigned)DISK_OPEN) return 0;
    if (a == (unsigned)VELOCITY || a == (unsigned)PITCH || a == (unsigned)PERIOD || a == (unsigned)TRANSPORT) return 0;   // base 85: a voice's render
    if (a >= (unsigned)SIX_WORDS && a < (unsigned)SIX_WORDS + 4u * (unsigned)VOICES && (a & 3u) == 0)
        return six_ours ? (unsigned)&voices[(a - (unsigned)SIX_WORDS) >> 2] : 0u;
    fatal("a word the model does not hold", a);
    return 0;
}
unsigned int mock_rd16(unsigned int a) { fatal("a halfword the model does not hold", a); return 0; }
unsigned int mock_rd8(unsigned int a) {
    if (a == (unsigned)SYNTH_COUNTING) return synth_counting;
    if (a == (unsigned)DRUM_COUNTING) return drum_counting;
    if (a >= (unsigned)MAY_ADD_ENTRY && a < (unsigned)MAY_ADD_ENTRY + 8u) return head_bytes[a - (unsigned)MAY_ADD_ENTRY];
    fatal("a byte the model does not hold", a);
    return 0;
}
void mock_wr32(unsigned int a, unsigned int) { fatal("a write the model does not take", a); }
unsigned int mock_cycles() { return clock_now; }
unsigned int mock_mask() { return masked++; }
void mock_unmask(unsigned int was) { masked = was; }

// The firmware's count stops the unit when a total is 0; the base reads it inside its mask.
int mock_user_sounds() {
    if (synth_total == 0 || drum_total == 0) fatal("the count with a total 0 (it stops the unit)", 0);
    if (!masked) fatal("the count outside the mask", 0);
    ++count_calls;
    return user_count;
}
unsigned int mock_classic() { return classic_on; }

static int head_is_stock() { return op1f_sample_crc8(head_bytes) == MAY_ADD_STOCK_CRC; }

// The check before a user sound is added: a pack's, which answers what the case sets. The firmware's own is never
// called, and no check is called before the count was to be had.
unsigned int mock_may_add() {
    if (head_is_stock()) fatal("the firmware's own check called", 0);
    if (synth_total == 0 || drum_total == 0 || synth_counting || drum_counting) fatal("the check called before the count was to be had", 0);
    if (count_calls == 0) fatal("the check called before the count", 0);
    ++may_add_calls;
    return may_add_answer;
}

static const char* files_there = "";                 // the ends of the paths of the files on the disk, one after the other
int mock_file_size(const char* path) {
    if (count_begins_at_disk_read) synth_counting = 1;
    const char* name = strrchr(path, '/');
    return name && strstr(files_there, name + 1) ? 10 : -1;
}
#define UNUSED(name, ret, ...) ret name(__VA_ARGS__) { fatal(#name " (not in this harness)", 0); return (ret)0; }
#define UNUSED_VOID(name, ...) void name(__VA_ARGS__) { fatal(#name " (not in this harness)", 0); }
UNUSED_VOID(mock_room_pick, unsigned, unsigned)
UNUSED_VOID(mock_knob_set, unsigned, const unsigned*)
UNUSED(mock_engine_screen, unsigned, unsigned)
UNUSED(mock_engine_cursor, unsigned, unsigned, unsigned char*)
UNUSED(mock_json_member, const void*, const void*, const char*)
UNUSED(mock_json_size, unsigned, const void*)
UNUSED(mock_json_element, const void*, const void*, unsigned)
UNUSED_VOID(mock_json_make, void*, int)
UNUSED(mock_json_place, void*, void*, const char*)
UNUSED(mock_json_append, void*, void*, const void*)
UNUSED(mock_json_assign, void*, void*, const void*)
UNUSED_VOID(mock_json_destroy, void*)
UNUSED_VOID(mock_json_text, void*, const char*)
UNUSED_VOID(mock_json_number, void*, int)
UNUSED(mock_json_int, int, const void*)
UNUSED(mock_is_folder, int, const char*)
UNUSED(mock_make_folders, int, const char*)
UNUSED(mock_open, int, const char*, const char*)
UNUSED(mock_read, int, void*, unsigned, unsigned, int)
UNUSED(mock_write, int, const void*, unsigned, unsigned, int)
UNUSED_VOID(mock_close, int)
UNUSED(mock_rename, int, const char*, const char*)
UNUSED(mock_dir_open, void*, const char*)
UNUSED(mock_dir_next, void*, void*)
UNUSED(mock_dir_close, int, void*)

// The other units' names the engines unit links to; none is reached by the room.
Op1fCards2 op1f_cards_2;
volatile unsigned op1f_lfos_waves, op1f_screen_asked, op1f_stand_screens[2 * OP1F_STAND_ENTRIES], op1f_effects_wave_ticks[2];
extern "C" UNUSED_VOID(op1f_cards_lists)
extern "C" UNUSED(op1f_cards_verdict, int, unsigned)
extern "C" void op1f_cards_call_in(unsigned, unsigned, Op1fCallKept*) {}            // base 85: around a voice's reset
extern "C" void op1f_cards_call_out(unsigned, const Op1fCallKept*) {}
extern "C" UNUSED(op1f_folders_write_base, int, const char*, const void*, unsigned)
extern "C" UNUSED(op1f_memory_more, int, unsigned, unsigned, const char*)
extern "C" UNUSED(op1f_memory_block, void*, int)
extern "C" UNUSED(op1f_memory_refusal, const char*)
extern "C" UNUSED(op1f_keeps_engine_get, int, unsigned, char*, unsigned)
extern "C" UNUSED(op1f_keeps_engine_set, int, unsigned, const char*)

extern "C" void op1f_log(int level, const char*, int line, const char* format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    char one[1100];
    snprintf(one, sizeof one, "%d %d %s", level, line, text);
    said.push_back(one);
    if (getenv("VERBOSE")) printf("  %s\n", one);
}

// ---------------------------------------------------------------- the check's head, made up

// zlib's CRC-32 register step, as op1f_sample_crc8 makes it bit by bit.
static unsigned step(unsigned r, unsigned char b) {
    r ^= b;
    for (int k = 0; k < 8; ++k) r = (r >> 1) ^ (0xedb88320u & (0u - (r & 1u)));
    return r;
}
static unsigned table_of(unsigned i) { return step(0u, (unsigned char)i); }

// Eight bytes whose CRC-32 is `crc`: the first four `lead`, the last four worked back from the register at the end.
static void head_with_crc(unsigned crc, const char* lead) {
    unsigned r = 0xffffffffu;
    for (int i = 0; i < 4; ++i) r = step(r, head_bytes[i] = (unsigned char)lead[i]);
    unsigned index[4], end = crc ^ 0xffffffffu;
    for (int i = 3; i >= 0; --i) {
        unsigned found = 256;
        for (unsigned j = 0; j < 256; ++j)
            if ((table_of(j) >> 24) == (end >> 24)) found = j;
        index[i] = found;
        end = (end ^ table_of(found)) << 8;
    }
    for (int i = 0; i < 4; ++i) {
        head_bytes[4 + i] = (unsigned char)((r ^ index[i]) & 0xffu);
        r = step(r, head_bytes[4 + i]);
    }
}
static void stock_head() { head_with_crc(MAY_ADD_STOCK_CRC, "op1f"); }
static void packs_head() { head_with_crc(MAY_ADD_STOCK_CRC ^ 0x00010000u, "pack"); }

// ---------------------------------------------------------------- the cases

static Op1fSound sound_list[8];
static Op1fEngine tables[2];

// Base 85: a pack's render and reset for the cases of another go: each render moves the clock by `back_took`.
static unsigned back_took, back_renders, back_resets, back_events;
static int back_out[256];
static void back_render(const Op1fVoiceBlock* b) { ++back_renders; back_events = b->events; clock_now += back_took; }
static void back_reset(unsigned, unsigned, void*) { ++back_resets; }

static void engine(u32 k, const char* name, u32 sounds) {
    Engine* e = &engines[k];
    memset(e, 0, sizeof *e);
    memset(&tables[k], 0, sizeof tables[k]);
    tables[k].sounds = sounds;
    tables[k].sound = sound_list;
    e->table = &tables[k];
    e->number = k;
    strncpy(e->name, name, sizeof e->name - 1);
}

static void begin(const char* name, int count, int pack_check, unsigned answer) {
    now_case = name;
    synth_total = 612; drum_total = 342; synth_counting = drum_counting = 0; classic_on = 0; masked = 0;
    user_count = count; may_add_answer = answer; may_add_calls = count_calls = 0;
    count_begins_at_disk_read = 0;
    if (pack_check) packs_head(); else stock_head();
    for (u32 k = 0; k < (u32)ENGINES; ++k) room[k] = 0;
    room_taken = 0;
    unit.count_said = 0;
    said.clear();
    engine(0, "bows", 3);
    engine(1, "reeds", 8);
}

static void expect(int ok, const char* what) {
    if (ok) return;
    ++fails;
    printf("FAIL %s: %s\n", now_case, what);
    for (const std::string& s : said) printf("    said: %s\n", s.c_str());
}
static void expect_said(const char* line) {
    for (const std::string& s : said)
        if (s == line) return;
    char what[600];
    snprintf(what, sizeof what, "no line \"%s\"", line);
    expect(0, what);
}

int main() {
    for (unsigned i = 0; i < 8; ++i) snprintf(sound_list[i].name, sizeof sound_list[i].name, "sound %u", i + 1);

    stock_head();
    expect(op1f_sample_crc8(head_bytes) == MAY_ADD_STOCK_CRC && !check_is_a_pack_s(), "the made-up head checks as stock's");
    packs_head();
    expect(op1f_sample_crc8(head_bytes) != MAY_ADD_STOCK_CRC && check_is_a_pack_s(), "another head checks as a pack's");

    // Today's rule, the firmware's own check: 3 missing at 470, 20 free after them.
    begin("stock at 470", 470, 0, 0);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_GIVEN && room_taken == 3, "room given");
    expect_said("3 21 engine: 'bows' writes its 3 sound(s): the unit holds 470 user sound(s) of the 500 it takes, 27 stay free after them");
    expect(said.size() == 1 && may_add_calls == 0, "one line, the check not called");

    begin("stock at 506", 506, 0, 1);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_REFUSED && room_taken == 0, "room refused");
    expect_said("2 22 engine: 'bows' writes no sounds: the unit holds 506 user sound(s) of the 500 it takes, and its 3 would leave fewer than 20 free");
    expect(said.size() == 1 && may_add_calls == 0, "one line, the check not called");

    begin("stock at the edge", 477, 0, 0);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_GIVEN, "477 + 3 + 20 = 500: given");
    begin("stock past the edge", 478, 0, 0);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_REFUSED, "478 + 3 + 20 = 501: refused");

    begin("stock, classic", 70, 0, 0);
    classic_on = 1;
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_GIVEN, "70 of 100: given");
    expect_said("3 21 engine: 'bows' writes its 3 sound(s): the unit holds 70 user sound(s) of the 100 it takes, 27 stay free after them");
    begin("stock, classic, refused", 78, 0, 0);
    classic_on = 1;
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_REFUSED, "78 of 100: refused");

    // Base 86 (#307): a folder there before, two of the three sounds in it: the one missing alone is weighed.
    files_there = "sound 1.json sound 3.json";
    begin("stock, a folder there with two of the three", 479, 0, 0);
    expect(weigh_room(0, 1) == 1 && room[0] == (u32)ROOM_GIVEN && room_taken == 1, "479 + 1 + 20 = 500: given, one taken");
    expect_said("3 21 engine: 'bows' writes its 1 sound(s): the unit holds 479 user sound(s) of the 500 it takes, 20 stay free after them");
    begin("stock, a folder there with two of the three, past the edge", 480, 0, 0);
    expect(weigh_room(0, 1) == 1 && room[0] == (u32)ROOM_REFUSED && room_taken == 0, "480 + 1 + 20 = 501: refused");
    files_there = "";

    begin("stock, two engines", 470, 0, 0);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_GIVEN, "the first given");
    expect(weigh_room(1, 0) == 1 && room[1] == (u32)ROOM_REFUSED, "the second counts the first's");
    expect_said("2 22 engine: 'reeds' writes no sounds: the unit holds 473 user sound(s) of the 500 it takes, and its 8 would leave fewer than 20 free");

    begin("stock, nothing missing", 506, 0, 0);
    engine(0, "bows", 0);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_GIVEN && said.empty(), "given, no line");

    begin("stock, the count said", 470, 0, 0);
    say_count();
    expect(unit.count_said == 1, "said");
    expect_said("3 20 engine: the unit holds 470 user sound(s) of the 500 it takes, synth and drum together");

    // The check a pack's.
    begin("a pack's check answering 1 at 506", 506, 1, 1);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_GIVEN && room_taken == 3, "room given");
    expect_said("3 24 engine: 'bows' writes its 3 sound(s): the unit holds 506 user sound(s), and the check before a sound is added is a pack's, which takes more");
    expect(said.size() == 1 && may_add_calls == 1 && count_calls == 2, "one line, the count asked again and the check called once after it");

    begin("a pack's check, a count begins while the disk is read", 506, 1, 1);
    count_begins_at_disk_read = 1;
    expect(weigh_room(0, 1) == 0 && room[0] == 0 && room_taken == 0, "not weighed: a later frame asks again");
    expect(said.empty() && may_add_calls == 0 && count_calls == 1, "no line, the check not called");
    count_begins_at_disk_read = 0; synth_counting = 0;
    expect(weigh_room(0, 1) == 1 && room[0] == (u32)ROOM_GIVEN && may_add_calls == 1, "weighed at the next frame");

    begin("a pack's check answering 0", 506, 1, 0);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_REFUSED && room_taken == 0, "room refused");
    expect_said("2 25 engine: 'bows' writes no sounds: the unit holds 506 user sound(s), and the check before a sound is added is a pack's, which takes no more");
    expect(said.size() == 1 && may_add_calls == 1, "one line, the check called once");

    begin("a pack's check answering 1 at 30, no margin", 30, 1, 1);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_GIVEN, "given");
    begin("a pack's check answering 0 at 30", 30, 1, 0);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_REFUSED, "refused: the check's answer, not the base's limit");

    begin("a pack's check, two engines", 506, 1, 1);
    expect(weigh_room(0, 0) == 1 && weigh_room(1, 0) == 1 && room[0] == (u32)ROOM_GIVEN && room[1] == (u32)ROOM_GIVEN, "both given");
    expect_said("3 24 engine: 'reeds' writes its 8 sound(s): the unit holds 509 user sound(s), and the check before a sound is added is a pack's, which takes more");
    expect(may_add_calls == 2, "asked for each");

    begin("a pack's check, nothing missing", 506, 1, 0);
    engine(0, "bows", 0);
    expect(weigh_room(0, 0) == 1 && room[0] == (u32)ROOM_GIVEN && said.empty() && may_add_calls == 0, "given, no line, the check not called");

    begin("a pack's check, the count said", 506, 1, 0);
    say_count();
    expect_said("3 23 engine: the unit holds 506 user sound(s), synth and drum together, and the check before a sound is added is a pack's");
    expect(may_add_calls == 0, "the check not called for the count");

    // No count to be had: neither the count nor the check is called, and the room is weighed at a later frame.
    for (int pack = 0; pack < 2; ++pack) {
        begin(pack ? "a pack's check, no count yet" : "stock, no count yet", 506, pack, 1);
        drum_total = 0;
        expect(weigh_room(0, 0) == 0 && room[0] == 0 && count_calls == 0 && may_add_calls == 0, "a total 0: not weighed");
        say_count();
        expect(unit.count_said == 0 && said.empty(), "a total 0: no count said");
        begin(pack ? "a pack's check, counting" : "stock, counting", 506, pack, 1);
        synth_counting = 1;
        expect(weigh_room(0, 0) == 0 && room[0] == 0 && count_calls == 0 && may_add_calls == 0, "counting: not weighed");
    }

    // Every new line within the logger's 260 characters with its prefix (40), at the longest name and numbers.
    begin("the longest lines", 506, 1, 1);
    engine(0, "abcdefghijklmno", 3);
    tables[0].sounds = 8;
    user_count = 2147483647;
    room_taken = 0;
    weigh_room(0, 0);
    may_add_answer = 0;
    room[0] = 0;
    weigh_room(0, 0);
    say_count();
    for (const std::string& s : said) expect(s.size() - s.find(' ', 2) - 1 + 40 <= 260, "a line too long");
    expect(said.size() == 3, "three lines");

    // Base 85: another go (op1f_engines_back, from PERFS). 'bows' of card slot 3 rides synth slot 3 (index 2), its six
    // live voices standing in the six words and voice 4 of extra 1 on the same slot; 'reeds' of card slot 5 rides none.
    begin("base 85: an engine switched off by one render, brought back", 470, 0, 0);
    tables[0].render = back_render; tables[0].reset = back_reset;
    engines[0].slot = 3; engines[1].slot = 5;
    engines[0].memory = READY; engines[1].memory = READY; engines[0].memory_x[1] = READY;
    op1f_engines_registered = 2;
    rides[2] = 1;
    for (u32 v = 0; v < (u32)VOICES; ++v) {
        Voice* o = &voices[v];
        o->table = voice_table; o->voice = v; o->slot = 2; o->set = 0; o->due = 0; o->fresh = 0;
    }
    Voice* xo = &voices_x[1][4];
    xo->table = voice_table; xo->voice = 4; xo->slot = 2; xo->set = 2; xo->due = 0;
    six_ours = 1;
    u32 words[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    back_took = 100;
    voice_render(&voices[0], back_out, words);
    expect(back_renders == 1 && engines[0].budget.off == 0, "rendered, on");
    back_took = 130000;                                                            // past the one-call limit
    voice_render(&voices[0], back_out, words);
    expect(back_renders == 2 && engines[0].budget.off == 1 && engines[0].budget.off_cycles == 130000, "switched off by one render");
    say_off(&engines[0]);
    expect(engines[0].budget.off_said == 1 && engines[0].budget.lost == (u32)OP1F_LOST_SLOW, "its line said, its reason kept");
    voices[1].begins = voices[1].begins + 1u;                                       // a note begun while it is off
    said.clear();
    expect(op1f_engines_back(5) == 0 && op1f_engines_back(4) == 0 && backs == 0 && said.empty(), "nothing off: 0, nothing told");
    expect(op1f_engines_back(3) == 1, "one came back");
    expect(engines[0].budget.off == 0 && engines[0].budget.off_cycles == 0 && engines[0].budget.off_said == 0 && engines[0].budget.lost == 0,
           "its budget begun anew");
    expect(backs == 1 && back_slot == 3 && back_why == (unsigned)OP1F_LOST_SLOW, "the red box told back once, the line's reason");
    expect_said("3 28 engine: 'bows' is back: given another go after it was switched off for one voice's render over its limit");
    expect(said.size() == 1, "one line");
    bool owed = true;
    for (u32 v = 0; v < (u32)VOICES; ++v) owed = owed && voices[v].due == 1 && voices[v].fresh == 1 && voices[v].seen_begins == voices[v].begins;
    expect(owed && xo->due == 1 && xo->fresh == 1 && voices_x[0][0].due == 0, "every voice that rides it owed a reset, fresh");
    back_took = 100;
    voice_render(&voices[1], back_out, words);
    expect(back_renders == 2, "silent while a reset is owed");
    resets();
    resets_x();
    expect(back_resets == 7 && voices[1].due == 0 && xo->due == 0, "the resets made at the frame: six and the extra's");
    voice_render(&voices[1], back_out, words);
    expect(back_renders == 3 && back_events == (u32)OP1F_VOICE_FRESH, "rendered again, fresh, the note begun while off no event");
    expect(op1f_engines_back(3) == 0 && backs == 1, "nothing off now: 0");

    // The guard's: marked and not rendered since, switched off first and brought back, the red box not told (its line was
    // not said, and is not now); then marked and rendered, its line said with the guard's reason, and brought back.
    begin("base 85: an engine the guard chose, brought back", 470, 0, 0);
    tables[0].render = back_render; tables[0].reset = back_reset;
    engines[0].slot = 3; engines[1].slot = 5;
    engines[0].memory = READY; engines[1].memory = READY;
    engines[0].budget.guard.tripped = 9000; engines[0].budget.guard.from = 4000;
    expect(op1f_engines_back(3) == 1 && backs == 1 && engines[0].budget.guard.tripped == 0 && engines[0].budget.off == 0, "marked: back, not told");
    expect_said("3 28 engine: 'bows' is back: given another go after it was switched off when the sound ran out of time");
    resets();
    engines[0].budget.guard.tripped = 9000;
    int was = back_renders;
    voice_render(&voices[2], back_out, words);
    expect(back_renders == was && engines[0].budget.off == 1 && engines[0].budget.off_guard == 1, "marked: switched off at its render");
    say_off(&engines[0]);
    expect(engines[0].budget.lost == (u32)OP1F_LOST_BUDGET, "the guard's reason kept");
    expect(op1f_engines_back(3) == 1 && backs == 2 && back_slot == 3 && back_why == (unsigned)OP1F_LOST_BUDGET, "told back, the guard's reason");
    resets();
    voice_render(&voices[2], back_out, words);
    expect(back_renders == was + 1, "rendered again");
    engine(0, "abcdefghijklmno", 3);                                               // the longest line
    engines[0].slot = 3; engines[0].budget.off = 1;
    expect(op1f_engines_back(3) == 1, "the longest name back");
    for (const std::string& s : said) expect(s.size() - s.find(' ', 2) - 1 + 40 <= 260, "a line too long");
    expect(masked == 0, "every mask given back");

    if (fails) {
        printf("engines room host test: %u failure(s)\n", fails);
        return 1;
    }
    printf("engines room host test: ok\n");
    return 0;
}
