// Host test of the base's drum voices (module/build_b63_drum_voices.cpp, base 63): the check of a drum engine's table
// that sounds; nothing swapped before the first frame, for another type, another place, a slot that rides no engine or
// an engine that is a page alone; the swap at the factory and from the frame; the render's block (velocity, step, key,
// the key's words, events begun, let go, cut and fresh), one channel put on both sides, the answer that frees a voice;
// silence while the memory clears, with a reset owed, or when switched off; the swap out giving back the drum sampler's
// objects and freeing every voice; the hand over to another engine. Base 65: a table of 56 bytes in order; the render
// handed the 64-byte block with the more values when the more values unit answers some, the 56-byte block when it
// answers none or the table has no tail; a drum slot's ride told to that unit for a pick, a load and an end. Base 85: an
// engine switched off brought back (op1f_drums_back): its voices reset and fresh, the red box told back. Built for a
// 32-bit target, once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/drum_voices_test.cpp -o <out>.js && node <out>.js
// tools/tests/test_drum_voices.py runs it. VERBOSE=1 prints the base's lines.
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "build_r6e_card.h"
#include "build_b64_more.h"

typedef unsigned int u32;
static int lines, masks_open;
static char last_line[300];
static bool verbose = getenv("VERBOSE") != 0;
extern "C" void op1f_log(int level, const char*, int, const char* format, ...) {
    ++lines;
    va_list a; va_start(a, format); vsnprintf(last_line, sizeof last_line, format, a); va_end(a);
    if (verbose) fprintf(stderr, "[%d] %s\n", level, last_line);
}

// The firmware's words.
static volatile u32 mock_voice_words[8];
static volatile unsigned char mock_busy[8];
static volatile u32 mock_keys[8];
static volatile u32 mock_built_slot, mock_types[8], mock_velocity, mock_pitch, mock_period, mock_transport;
static volatile u32 mock_stock_table[11];
static u32 mock_clock;
static u32 mock_cycles() { return mock_clock; }
static u32 mock_mask_off() { ++masks_open; return 0x55u; }
static void mock_mask_on(u32 was) { if (was == 0x55u) --masks_open; }

// The memory: a handle, then the block once cleared (the second poll).
static unsigned char memory[8 * 256 + 64];
static int memory_asks, memory_polls, memory_refuse;
static unsigned memory_bytes;
extern "C" int op1f_memory_more(unsigned bytes, unsigned, const char*) {
    ++memory_asks; memory_bytes = bytes;
    return memory_refuse ? 0 : 7;
}
extern "C" void* op1f_memory_block(int handle) { return handle == 7 && ++memory_polls >= 2 ? (void*)(((unsigned)memory + 63u) & ~63u) : 0; }
extern "C" const char* op1f_memory_refusal() { return "no room"; }

// The drum unit's answers.
static int ride_of[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
static unsigned engines_counted;
static Op1fAsk asks[3];
extern "C" int op1f_drum_engine_on(unsigned slot) { return slot < 8 && mock_types[slot] == 9u ? ride_of[slot] : -1; }
extern "C" unsigned op1f_drum_engine_count() { return engines_counted; }
extern "C" const Op1fAsk* op1f_drum_engine_ask(unsigned e, unsigned* card) { if (e >= engines_counted) return 0; if (card) *card = 0; return &asks[e]; }

// The extra sounds unit's word (module/build_b59_extra.cpp): an extra's sound + 1 while it is swapped in, else 0.
static volatile u32 mock_extra_now;

// Base 65: the effects unit's count of the drum's blocks, and the more values unit's two calls: each ride told kept,
// the hand's arguments kept and `more_answer` values answered (100, 101, ...).
static volatile u32 mock_drum_tick;
struct Told { unsigned place, which, how; const void* table; };
static Told told[8];
static int told_count;
extern "C" void op1f_more_ride(unsigned place, unsigned which, const void* table, unsigned how) {
    if (told_count < 8) told[told_count] = {place, which, how, table};
    ++told_count;
}
static unsigned more_answer, hands, hand_place, hand_which, hand_tick;
static const void* hand_table;
extern "C" unsigned op1f_more_hand(unsigned place, unsigned which, const void* table, unsigned tick, int* out) {
    ++hands; hand_place = place; hand_which = which; hand_table = table; hand_tick = tick;
    for (unsigned k = 0; k < more_answer; ++k) out[k] = 100 + (int)k;
    return more_answer;
}

// Base 85: the red box told that an engine is back (op1f_lost_back), kept.
static unsigned backs, back_slot, back_why;
static void told_back(unsigned slot, unsigned why) { ++backs; back_slot = slot; back_why = why; }
#define LOST_BACK(slot, why) told_back(slot, why)

#include "../../../module/build_b63_drum_voices.cpp"

static int failures;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

// The pack's engines: "tick" (mono, 64 bytes a voice, a reset), "tock" (stereo, no memory), "page" (a page alone).
static Op1fDrumVoiceBlock seen;
static int renders, resets, reset_voice, answer = 1, took = 100;
static void* seen_state;
static unsigned seen_more_count;                                              // base 65: what the block's more values were
static int seen_more[4];
static unsigned tick_render(const Op1fDrumVoiceBlock* b) {
    ++renders; seen = *b; seen_state = b->state;
    const int* m = op1f_more_of_drum_voice(b, &seen_more_count);               // they live for the call only
    for (unsigned k = 0; k < seen_more_count && k < 4u; ++k) seen_more[k] = m[k];
    for (u32 k = 0; k < b->frames; ++k) b->out[k] = (int)(k + 1);           // one channel: 128 words
    mock_clock += (u32)took;
    return (unsigned)answer;
}
static void tick_reset(unsigned, unsigned voice, void*) { ++resets; reset_voice = (int)voice; }
static unsigned tock_render(const Op1fDrumVoiceBlock* b) {
    ++renders; seen = *b;
    for (u32 k = 0; k < 2u * b->frames; ++k) b->out[k] = -(int)(k + 1);
    return 1;
}
static Op1fDrumVoices tick, tock;
static Op1fKindHead page;
static u32 stock_objects[8][4];

static void table_of(Op1fDrumVoices* t, const char* name, unsigned flags, unsigned (*render)(const Op1fDrumVoiceBlock*),
                     void (*reset)(unsigned, unsigned, void*), unsigned voice_bytes) {
    memset(t, 0, sizeof *t);
    t->head.bytes = 48; strncpy(t->head.name, name, sizeof t->head.name - 1); t->head.flags = flags;
    t->cycles = 9000; t->voice_bytes = voice_bytes; t->voice_align = 16; t->render = render; t->reset = reset;
}

static void stock() {
    for (u32 v = 0; v < 8; ++v) { stock_objects[v][0] = STOCK_TABLE; mock_voice_words[v] = (u32)stock_objects[v]; }
}
static bool ours() { for (u32 v = 0; v < 8; ++v) if (mock_voice_words[v] != (u32)&voices[v]) return false; return true; }
static bool all_stock() { for (u32 v = 0; v < 8; ++v) if (mock_voice_words[v] != (u32)stock_objects[v]) return false; return true; }
typedef u32 (*RenderFn)(void*, int*, const u32*);
typedef u32 (*OneFn)(void*);
typedef u32 (*StartFn)(void*, const u32*);
static void* object(u32 v) { return (void*)mock_voice_words[v]; }
static const void* const* table(u32 v) { return *(const void* const* const*)object(v); }
static int out[256];
static u32 key_words[8] = {0x12345, 1, 2, 3, 4, 5, 6, 7};
static u32 render(u32 v) { for (int& w : out) w = 0x7777; return ((RenderFn)table(v)[2])(object(v), out, key_words); }
static u32 sounding(u32 v) { return ((OneFn)table(v)[4])(object(v)); }

int main() {
    for (u32 w = 0; w < 11; ++w) mock_stock_table[w] = 0x8d000000u + 4u * w;
    table_of(&tick, "tick", OP1F_DRUM_ENGINE_VOICES, tick_render, tick_reset, 200);
    table_of(&tock, "tock", OP1F_DRUM_ENGINE_VOICES | OP1F_ENGINE_STEREO, tock_render, 0, 0);
    memset(&page, 0, sizeof page); page.bytes = 28; strcpy(page.name, "page");
    asks[0] = {12, 48, &tick}; asks[1] = {12, 48, &tock}; asks[2] = {12, 28, &page};

    // The check, as the drum unit calls it at the registration.
    {
        Op1fCardSlot slot = {0, 0, 0};
        unsigned lo = (unsigned)&tick < (unsigned)&tock ? (unsigned)&tick : (unsigned)&tock;
        slot.first = 0; slot.end = 0xfffffff0u;
        // On the PC a function's pointer is no address (a table's index, odd or even): the check's tables name even ones.
        static Op1fDrumVoices good, good2;
        good = tick; good.render = (unsigned (*)(const Op1fDrumVoiceBlock*))0x1000; good.reset = (void (*)(unsigned, unsigned, void*))0x1002;
        good2 = tock; good2.render = good.render;
        Op1fAsk g1 = {12, 48, &good}, g2 = {12, 48, &good2};
        CHECK(op1f_drum_voices_check(&g1, &slot) == 0);
        CHECK(op1f_drum_voices_check(&g2, &slot) == 0);
        Op1fDrumVoices bad = good; Op1fAsk a = {12, 48, &bad};
        bad.render = (unsigned (*)(const Op1fDrumVoiceBlock*))0x1001; CHECK(op1f_drum_voices_check(&a, &slot) != 0);
        bad = good; bad.reset = (void (*)(unsigned, unsigned, void*))0x1003; CHECK(op1f_drum_voices_check(&a, &slot) != 0);
        bad = good; bad.cycles = 0; CHECK(op1f_drum_voices_check(&a, &slot) != 0);
        bad = good; bad.cycles = 40001; CHECK(op1f_drum_voices_check(&a, &slot) != 0);
        bad = good; bad.voice_align = 24; CHECK(op1f_drum_voices_check(&a, &slot) != 0);
        bad = good; bad.voice_bytes = (1u << 20) + 1u; CHECK(op1f_drum_voices_check(&a, &slot) != 0);
        bad = good; bad.head.flags |= 4u; CHECK(op1f_drum_voices_check(&a, &slot) != 0);
        bad = good; bad.render = 0; CHECK(op1f_drum_voices_check(&a, &slot) != 0);
        bad = good; bad.head.bytes = 44; CHECK(op1f_drum_voices_check(&a, &slot) != 0);
        Op1fAsk shortish = {12, 28, &good}; CHECK(op1f_drum_voices_check(&shortish, &slot) != 0);
        Op1fCardSlot elsewhere = {0, lo + 0x100000u, lo + 0x200000u};
        CHECK(op1f_drum_voices_check(&g1, &elsewhere) != 0);            // the table outside its pack
        // Base 65: a table with more values, 56 bytes, in order (its tail the more values unit's to judge); its head and
        // its ask still agree.
        static Op1fDrumVoicesMore longer;
        longer.voices = good; longer.voices.head.bytes = 56; longer.more.count = 0; longer.more.values = 0;
        Op1fAsk g3 = {12, 56, &longer}, g4 = {12, 48, &longer};
        CHECK(op1f_drum_voices_check(&g3, &slot) == 0);
        CHECK(op1f_drum_voices_check(&g4, &slot) != 0);
    }

    // Before the first frame: nothing awake, nothing swapped.
    stock();
    mock_types[2] = 9; ride_of[2] = 0; mock_built_slot = 2;
    engines_counted = 3;
    CHECK(op1f_drum_voices_awake == 0);
    op1f_drum_voices_built(9, (unsigned)&mock_voice_words[0], 2);
    CHECK(all_stock());

    // The first frame: the table, the memory asked (eight voices of 208 bytes, 200 aligned on 16), awake; the frame then
    // swaps in for the built slot, which rides tick.
    op1f_drum_voices_frame();
    CHECK(op1f_drum_voices_awake == 1);
    CHECK(memory_asks == 1 && memory_bytes == 8u * 208u);
    CHECK(engines[2].table == 0);                                              // a page alone: not taken
    CHECK(ours());
    CHECK(voice_table[7] == (const void*)mock_stock_table[7] && voice_table[10] == (const void*)mock_stock_table[10]);
    CHECK(masks_open == 0);

    // While the memory clears: silence, and the voice freed.
    CHECK(render(0) == 0 && out[0] == 0 && out[255] == 0 && sounding(0) == 0 && renders == 0);

    // The memory ready at the next frame, and the resets owed made there, then a note on voice 3.
    op1f_drum_voices_frame();
    CHECK(engines[0].memory == (u32)READY && resets == 8);
    ((StartFn)table(3)[3])(object(3), key_words);
    CHECK(sounding(3) == 1);
    mock_velocity = 100u << 16; mock_pitch = 1u << 30; mock_keys[3] = 17; mock_period = 1234; mock_transport = 1;
    answer = 1;
    render(3);
    CHECK(renders == 1);
    CHECK(seen.bytes == 56 && seen.slot == 2 && seen.voice == 3 && seen.frames == 128 && seen.rate == 88200);
    CHECK(seen.velocity == (int)(100u << 16) && seen.step == (1u << 30) && seen.key == 17 && seen.period == 1234 && seen.playing == 1);
    CHECK(seen.values == (const int*)key_words);
    CHECK(seen.events == ((u32)OP1F_VOICE_BEGINS | (u32)OP1F_VOICE_FRESH));
    CHECK(seen_state == (void*)((((unsigned)memory + 63u) & ~63u) + 3u * 208u));
    CHECK(out[0] == 1 && out[1] == 1 && out[2] == 2 && out[3] == 2 && out[254] == 128 && out[255] == 128);   // one channel on both sides
    CHECK(sounding(3) == 1);
    render(3);
    CHECK(seen.events == 0);
    ((OneFn)table(3)[5])(object(3));                                          // let go
    render(3);
    CHECK(seen.events == (u32)OP1F_VOICE_ENDS);
    ((OneFn)table(3)[6])(object(3));                                          // cut by the group
    answer = 0;
    render(3);
    CHECK(seen.events == (u32)OP1F_VOICE_CUT && sounding(3) == 0);            // the pack's 0 frees the voice
    CHECK(masks_open == 0);

    // A key word past 23 is held to 23.
    mock_keys[4] = 99; answer = 1; render(4); CHECK(seen.key == 23);

    // Built again for the same slot (a sound loaded): the factory's objects replaced, each fresh again.
    stock();
    op1f_drum_voices_built(9, (unsigned)&mock_voice_words[0], 2);
    CHECK(ours());
    int was = renders;
    render(4); CHECK(renders == was && out[0] == 0);                         // a reset owed: silence until the frame
    op1f_drum_voices_frame(); CHECK(resets == 16);
    render(4); CHECK(seen.events & (u32)OP1F_VOICE_FRESH);
    // Another type, another place, a slot that rides nothing: the factory's objects kept.
    stock();
    op1f_drum_voices_built(10, (unsigned)&mock_voice_words[0], 2); CHECK(all_stock());
    op1f_drum_voices_built(9, (unsigned)&mock_voice_words[1], 2); CHECK(all_stock());
    op1f_drum_voices_built(9, (unsigned)&mock_voice_words[0], 5); CHECK(all_stock());
    ride_of[5] = 2; mock_types[5] = 9;
    op1f_drum_voices_built(9, (unsigned)&mock_voice_words[0], 5); CHECK(all_stock());   // a page alone
    op1f_drum_voices_built(9, (unsigned)&mock_voice_words[0], 2); CHECK(ours());
    // An extra (base 59) built for a slot that rides an engine that sounds: the factory's objects kept, and the base's
    // eight stay the unit's own sound's; the extras refuse such a sound (op1f_drum_voices_rides).
    stock();
    mock_extra_now = 11;
    op1f_drum_voices_built(9, (unsigned)&mock_voice_words[0], 2); CHECK(all_stock());
    mock_extra_now = 0;
    CHECK(op1f_drum_voices_rides(2) == 1 && op1f_drum_voices_rides(5) == 0 && op1f_drum_voices_rides(3) == 0);
    op1f_drum_voices_built(9, (unsigned)&mock_voice_words[0], 2); CHECK(ours());

    // The engine picked on the slot changes to tock: handed over at the frame, fresh, stereo as it came.
    ride_of[2] = 1;
    op1f_drum_voices_frame();
    CHECK(ours() && voices[0].engine == 1);
    render(1);
    CHECK((seen.events & (u32)OP1F_VOICE_FRESH) && out[0] == -1 && out[1] == -2 && out[255] == -256 && seen.state == 0);

    // The ride ends: the drum sampler's objects back, every voice free.
    for (u32 v = 0; v < 8; ++v) mock_busy[v] = 1;
    u32 kept[8]; for (u32 v = 0; v < 8; ++v) kept[v] = voices[v].stock;
    ride_of[2] = -1;
    op1f_drum_voices_frame();
    bool back = true; for (u32 v = 0; v < 8; ++v) back = back && mock_voice_words[v] == kept[v] && mock_busy[v] == 0;
    CHECK(back);
    CHECK(strstr(last_line, "plays its own voices again") != 0);
    // The ride begins by a pick, no build: swapped in from the frame.
    ride_of[2] = 0;
    op1f_drum_voices_frame();
    CHECK(ours());
    op1f_drum_voices_frame();
    // The built slot's type is not the drum sampler's (dbox picked): swapped out.
    mock_types[2] = 10;
    op1f_drum_voices_frame();
    CHECK(!ours());
    mock_types[2] = 9;
    op1f_drum_voices_frame();
    CHECK(ours());
    op1f_drum_voices_frame();

    // Base 65: tick with more values (56 bytes). The render asks the more values unit for place 8 + slot, tick's table,
    // at the drum's block count, and hands the 64-byte block with the values when it answers some; the 56-byte block
    // when it answers none. A table of 48 bytes is not asked.
    static Op1fParam more_params[2];
    static Op1fDrumVoicesMore tick_more;
    tick_more.voices = tick; tick_more.voices.head.bytes = 56; tick_more.more.count = 2; tick_more.more.values = more_params;
    asks[0] = {12, 56, &tick_more};
    engines[0].table = &tick_more.voices;
    mock_drum_tick = 77; more_answer = 2; answer = 1;
    render(2);
    CHECK(hands == 1 && hand_place == 10 && hand_which == (unsigned)OP1F_MORE_ENGINE && hand_table == (const void*)&tick_more && hand_tick == 77);
    CHECK(seen.bytes == 64 && seen_more_count == 2 && seen_more[0] == 100 && seen_more[1] == 101 && seen.slot == 2 && seen.voice == 2);
    more_answer = 0;
    render(2);
    CHECK(hands == 2 && seen.bytes == 56 && seen_more_count == 0);
    engines[0].table = &tick;
    more_answer = 2;
    render(2);
    CHECK(hands == 2 && seen.bytes == 56 && seen_more_count == 0);            // no tail: not asked
    engines[0].table = &tick_more.voices;

    // Base 65: a drum slot's ride told for the drum unit (op1f_drum_voices_ride, the display thread): a pick of tick on
    // drum 3, a load that rides tock, a load or a pick that ends the ride, a slot that plays another engine.
    told_count = 0;
    op1f_drum_voices_ride(2, (unsigned)OP1F_MORE_PICKED);
    CHECK(told_count == 1 && told[0].place == 10 && told[0].which == (unsigned)OP1F_MORE_ENGINE && told[0].how == (unsigned)OP1F_MORE_PICKED &&
          told[0].table == (const void*)&tick_more);
    ride_of[2] = 1;
    op1f_drum_voices_ride(2, (unsigned)OP1F_MORE_LOADED);
    CHECK(told_count == 2 && told[1].place == 10 && told[1].how == (unsigned)OP1F_MORE_LOADED && told[1].table == (const void*)&tock);
    ride_of[2] = -1;
    op1f_drum_voices_ride(2, (unsigned)OP1F_MORE_LOADED);
    op1f_drum_voices_ride(2, (unsigned)OP1F_MORE_PICKED);
    CHECK(told_count == 4 && told[2].table == 0 && told[2].how == (unsigned)OP1F_MORE_LOADED && told[3].table == 0 && told[3].how == (unsigned)OP1F_MORE_PICKED);
    ride_of[5] = 0; mock_types[5] = 10;
    op1f_drum_voices_ride(5, (unsigned)OP1F_MORE_LOADED);
    CHECK(told_count == 5 && told[4].place == 13 && told[4].table == 0);
    ride_of[5] = 2; mock_types[5] = 9;
    op1f_drum_voices_ride(5, (unsigned)OP1F_MORE_PICKED);
    CHECK(told_count == 6 && told[5].table == (const void*)&page);            // a page alone: the more values unit finds none
    op1f_drum_voices_ride(8, (unsigned)OP1F_MORE_PICKED);
    CHECK(told_count == 6);
    ride_of[2] = 0;
    op1f_drum_voices_frame();
    CHECK(ours());

    // The budget: one render over 120,000 cycles switches tick off; silence then, and one line.
    took = 130000; answer = 1;
    render(2);
    CHECK(engines[0].budget.off == 1);
    int before = renders;
    render(2);
    CHECK(renders == before && out[0] == 0 && sounding(2) == 0);
    lines = 0;
    op1f_drum_voices_frame();
    CHECK(engines[0].off_said == 1 && lines >= 1);
    CHECK(masks_open == 0);

    // Base 85: another go (op1f_drums_back, from PERFS). A card slot with nothing off answers 0, tells nothing. A note
    // begun on voice 2 while tick is off; then tick's card: 1, the red box told back once with the line's reason, one
    // line; every voice handed to tick owed a reset and fresh, silent until the frame makes the resets, then rendered
    // again, fresh, the note begun while off not an event.
    CHECK(engines[0].lost == (u32)OP1F_LOST_SLOW);
    lines = 0;
    CHECK(op1f_drums_back(3) == 0 && backs == 0 && lines == 0);
    ((StartFn)table(2)[3])(object(2), key_words);
    int resets_before = resets;
    CHECK(op1f_drums_back(0) == 1);
    CHECK(engines[0].budget.off == 0 && engines[0].budget.off_cycles == 0 && engines[0].off_said == 0 && engines[0].lost == 0);
    CHECK(backs == 1 && back_slot == 0 && back_why == (unsigned)OP1F_LOST_SLOW);
    CHECK(lines == 1 && strstr(last_line, "drum voices: 'tick' is back: given another go after it was switched off for one render") == last_line);
    CHECK(strlen(last_line) + 40 <= 260);
    { bool all = true; for (u32 v = 0; v < 8; ++v) all = all && voices[v].due == 1 && voices[v].fresh == 1; CHECK(all); }
    took = 100; before = renders;
    render(2);
    CHECK(renders == before && out[0] == 0);                                  // a reset owed
    op1f_drum_voices_frame();
    CHECK(resets == resets_before + 8);
    render(2);
    CHECK(renders == before + 1 && seen.events == (u32)OP1F_VOICE_FRESH && out[0] == 1 && out[1] == 1);
    CHECK(op1f_drums_back(0) == 0 && backs == 1);                             // nothing off now
    CHECK(masks_open == 0);

    // Base 85: the guard's. Marked and not rendered since: switched off first, then back, the red box not told (no line
    // of its switch-off was said, none is now), the guard's part re-armed.
    engines[0].budget.guard.tripped = 7000; engines[0].budget.guard.from = 3000;
    lines = 0;
    CHECK(op1f_drums_back(0) == 1 && backs == 1 && lines == 1 && strstr(last_line, "when the sound ran out of time") != 0);
    CHECK(engines[0].budget.guard.tripped == 0 && engines[0].budget.off == 0 && engines[0].budget.off_guard == 0);
    op1f_drum_voices_frame();
    // Marked, then rendered: switched off, its line said at the frame with the guard's reason, then back: told back.
    engines[0].budget.guard.tripped = 7000;
    render(2);
    CHECK(engines[0].budget.off == 1 && engines[0].budget.off_guard == 1);
    op1f_drum_voices_frame();
    CHECK(engines[0].off_said == 1 && engines[0].lost == (u32)OP1F_LOST_BUDGET);
    CHECK(op1f_drums_back(0) == 1 && backs == 2 && back_why == (unsigned)OP1F_LOST_BUDGET && engines[0].budget.off == 0);
    op1f_drum_voices_frame();
    before = renders;
    render(2);
    CHECK(renders == before + 1);
    CHECK(masks_open == 0);

    printf(failures ? "%d failure(s)\n" : "all drum voices cases passed\n", failures);
    return failures ? 1 : 0;
}
