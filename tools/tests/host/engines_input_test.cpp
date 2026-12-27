// Host test of base 85's input engines (module/build_r6d_engines.cpp, "Base 85: input engines"): an engine whose head
// says OP1F_ENGINE_INPUT passes the base's check, rides amp (its pick is amp's, its page amp's screen, its sounds amp
// sounds), and is played on the amp path: when the factory has built amp for a slot that rides it, the unit's voice
// object 0 calls the base's render, which hands the pack's render the input block in place (64 frames, two channels,
// 44,100 a second, voice 0, no note, OP1F_VOICE_FRESH once), and falls back to the unit's own render for a slot that
// rides no input engine. A dsynth build never puts the base's voices in for an input engine, and a dsynth engine's
// slot on amp gets no swap. Built for a 32-bit target, once, and run once for every case: tools/tests/test_engines_input.py,
//   em++ -std=c++17 -DOP1F_HOST -I module -I tools/tests/host tools/tests/host/engines_input_test.cpp -o <out>.js && node <out>.js
// VERBOSE=1 prints the base's lines. The unit's memory is a model of a few words; no byte of the firmware is in this file.
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#define __attribute__(x)
#endif
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "../../../module/build_r6d_engines.cpp"

// ---------------------------------------------------------------- the model

static unsigned fails, masked;
static const char* now_case = "";
static std::vector<std::string> said;
static std::map<unsigned, unsigned> words;            // the unit's words the base reads, by address
static unsigned objects[6][13];                        // the unit's six voice objects (the first word: the table)
static unsigned stock_renders, picked_id, picked_slot, picks;

static void fatal(const char* what, unsigned a) {
    printf("FATAL in %s: %s 0x%08x\n", now_case, what, a);
    exit(2);
}
static unsigned* object_word(unsigned a) {
    unsigned first = (unsigned)(size_t)&objects[0][0], end = first + (unsigned)sizeof objects;
    return a >= first && a + 4u <= end && ((a - first) & 3u) == 0 ? (unsigned*)(size_t)a : 0;
}
unsigned int mock_rd32(unsigned int a) {
    if (unsigned* w = object_word(a)) return *w;
    std::map<unsigned, unsigned>::const_iterator it = words.find(a);
    if (it == words.end()) fatal("a word the model does not hold", a);
    return it->second;
}
unsigned int mock_rd16(unsigned int a) {
    if (a >= (unsigned)KNOB_ROWS && a < (unsigned)KNOB_ROWS + 16u * (unsigned)ROW_BYTES) return ((a - (unsigned)KNOB_ROWS) & 7u) == 0 ? 0u : 32767u;
    fatal("a halfword the model does not hold", a);
    return 0;
}
unsigned int mock_rd8(unsigned int a) { fatal("a byte the model does not hold", a); return 0; }
void mock_wr32(unsigned int a, unsigned int v) {
    if (unsigned* w = object_word(a)) { *w = v; return; }
    if (words.count(a)) { words[a] = v; return; }
    fatal("a write the model does not take", a);
}
unsigned int mock_cycles() { return 0; }
unsigned int mock_mask() { return masked++; }
void mock_unmask(unsigned int was) { masked = was; }

void mock_room_pick(unsigned id, unsigned slot) { picked_id = id; picked_slot = slot; ++picks; }
unsigned mock_engine_screen(unsigned type) { return type == 14u ? 25u : 7u; }

#define UNUSED(name, ret, ...) ret name(__VA_ARGS__) { fatal(#name " (not in this harness)", 0); return (ret)0; }
#define UNUSED_VOID(name, ...) void name(__VA_ARGS__) { fatal(#name " (not in this harness)", 0); }
UNUSED_VOID(mock_knob_set, unsigned, const unsigned*)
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
UNUSED(mock_file_size, int, const char*)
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
UNUSED(mock_user_sounds, int)
UNUSED(mock_classic, unsigned int)
UNUSED(mock_may_add, unsigned int)

Op1fCards2 op1f_cards_2;
volatile unsigned op1f_lfos_waves, op1f_screen_asked, op1f_stand_screens[2 * OP1F_STAND_ENTRIES], op1f_effects_wave_ticks[2];
extern "C" UNUSED_VOID(op1f_cards_lists)
extern "C" UNUSED(op1f_cards_verdict, int, unsigned)
extern "C" UNUSED_VOID(op1f_cards_call_in, unsigned, unsigned, Op1fCallKept*)
extern "C" UNUSED_VOID(op1f_cards_call_out, unsigned, const Op1fCallKept*)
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

// The unit's own render of amp, and the two packs' renders.
static unsigned stock_render(unsigned, int* out, const unsigned*) {
    ++stock_renders;
    out[0] = 0x5157;
    return 0;
}
static Op1fVoiceBlock seen;
static int seen_in[128];
static unsigned input_renders, voice_renders;
static void line_render(const Op1fVoiceBlock* now) {
    ++input_renders;
    seen = *now;
    for (unsigned k = 0; k < 128u; ++k) {
        seen_in[k] = now->out[k];
        now->out[k] = now->out[k] / 2;                 // half the input, both channels
    }
}
static void other_render(const Op1fVoiceBlock* now) {
    ++voice_renders;
    for (unsigned k = 0; k < now->frames; ++k) now->out[k] = 0;
}
static void nothing(unsigned, unsigned) {}
static void line_reset(unsigned, unsigned, void*) {}

static Op1fEngine tables[2];

static void engine(u32 k, const char* name, u32 flags, void (*render)(const Op1fVoiceBlock*)) {
    Engine* e = &engines[k];
    memset(e, 0, sizeof *e);
    memset(&tables[k], 0, sizeof tables[k]);
    tables[k].head.bytes = (u32)TABLE_BYTES;
    strncpy(tables[k].head.name, name, sizeof tables[k].head.name - 1);
    tables[k].head.flags = flags;
    tables[k].cycles = 9000;
    tables[k].render = render;
    tables[k].count = 4;
    for (u32 i = 0; i < 4u; ++i) {
        snprintf(tables[k].params[i].name, sizeof tables[k].params[i].name, "v%u", i + 1u);
        tables[k].params[i].low = 0;
        tables[k].params[i].high = 100;
        tables[k].params[i].start = 50;
    }
    e->table = &tables[k];
    e->number = k;
    e->flags = flags;
    e->cycles = 9000;
    e->count = 4;
    for (u32 i = 0; i < 4u; ++i) {
        e->low[i] = 0;
        e->high[i] = 100;
        e->start[i] = 50;
    }
    e->memory = READY;
    strncpy(e->name, name, sizeof e->name - 1);
}

static void begin(const char* name) {
    now_case = name;
    said.clear();
    masked = 0;
    words.clear();
    words[(unsigned)GUI_SLOT] = 2;
    words[(unsigned)BUILT_SLOT] = 2;
    for (unsigned s = 0; s < 8u; ++s) words[(unsigned)TYPE_WORDS + 4u * s] = 12;
    words[(unsigned)TYPE_WORDS + 8u] = 14;             // synth 3 an amp sound
    for (unsigned v = 0; v < 6u; ++v) {
        words[(unsigned)SIX_WORDS + 4u * v] = (unsigned)(size_t)&objects[v][0];
        objects[v][0] = (unsigned)AMP_TABLE;           // amp built: its objects
    }
    for (unsigned w = 0; w < (unsigned)TABLE_WORDS; ++w) {
        words[(unsigned)AMP_TABLE + 4u * w] = 0x100u + w;
        words[(unsigned)DSYNTH_TABLE + 4u * w] = 0x200u + w;
    }
    words[(unsigned)AMP_TABLE + 8u] = (unsigned)(size_t)&stock_render;
    words[(unsigned)PERIOD] = 1234;
    words[(unsigned)TRANSPORT] = 0;
    words[(unsigned)PLAYING] = 0;
    words[(unsigned)CURRENT_MODE] = 0;
    for (unsigned s = 0; s < 8u; ++s) rides[s] = 0;
    stock_renders = input_renders = voice_renders = picks = 0;
    settling = 0;
    engine(0, "line", (u32)OP1F_ENGINE_INPUT, line_render);
    engine(1, "keyed", 0, other_render);
    op1f_engines_registered = 2;
    op1f_engines_awake = 1;
    dsynth_id = 9;
    amp_id = 12;
    engine_screen = 7;
    amp_screen = 25;
    make_table();
    map_all();
    in_amp.slot = (u32)SLOTS;
    in_amp.fresh = in_amp.due = 0;
}

static void expect(int ok, const char* what) {
    if (ok) return;
    ++fails;
    printf("FAIL %s: %s\n", now_case, what);
    for (const std::string& s : said) printf("    said: %s\n", s.c_str());
}

typedef unsigned (*ObjectRender)(unsigned object, int* out, const unsigned* words);
static void amp_path(int* block) {                     // what the amp path does: voice 0's table word +8, on the block
    unsigned o = mock_rd32((unsigned)SIX_WORDS);
    unsigned t = mock_rd32(o);
    unsigned f = t == (unsigned)AMP_TABLE ? mock_rd32((unsigned)AMP_TABLE + 8u) : (unsigned)(size_t)((const void* const*)(size_t)t)[2];
    static const unsigned knobs[8] = {0x7fff0000u, 0x40000000u, 0, 0, 0, 0, 0, 0};
    ((ObjectRender)(size_t)f)(o, block, knobs);
}

int main() {
    // The check: an input engine's flag is in order; a flag the base does not know is not.
    begin("the check");
    {
        Op1fEngine t = tables[0];
        t.render = (void (*)(const Op1fVoiceBlock*))(size_t)0x1000u;
        Op1fAsk ask = {(unsigned)OP1F_ASK_ENGINE, (unsigned)TABLE_BYTES, &t};
        Op1fCardSlot slot = {0, 0x10u, 0x7ffffff0u};
        u32 a = 0, b = 0;
        if ((size_t)&t < 0x10u || (size_t)&t > 0x7fffff00u) fatal("the table's place", (unsigned)(size_t)&t);
        expect(check(&ask, &slot, &a, &b) == 0, "an input engine is in order");
        t.head.flags = 4u;
        expect(check(&ask, &slot, &a, &b) == (u32)WHY_ORDER, "an unknown flag is not");
    }

    begin("amp built for a slot riding the input engine");
    rides[2] = 1;
    op1f_engine_built(14, (unsigned)SIX_WORDS);
    expect(objects[0][0] == (unsigned)(size_t)input_table, "object 0 calls the base's table");
    expect(objects[1][0] == (unsigned)AMP_TABLE, "objects 1 to 5 stay amp's");
    expect(input_table[3] == (const void*)(size_t)0x103u && input_table[7] == (const void*)(size_t)0x107u, "every other word amp's own");
    int block[128];
    for (unsigned k = 0; k < 128u; ++k) block[k] = (int)(k * 1000u) - 64000;
    amp_path(block);
    expect(input_renders == 1 && stock_renders == 0, "the pack's render, not the unit's");
    expect(seen.frames == 64u && seen.rate == 44100u && seen.voice == 0u && seen.slot == 2u, "64 frames at 44,100, voice 0, synth 3");
    expect(seen.out == block && seen_in[5] == 5000 - 64000 && block[5] == (5000 - 64000) / 2, "the input block, in place");
    expect(seen.step == 0u && seen.velocity == 0 && seen.events == (u32)OP1F_VOICE_FRESH, "no note, fresh once");
    expect(seen.values[0] == 100 && seen.values[1] == 50, "the knob words as values");
    amp_path(block);
    expect(input_renders == 2 && seen.events == 0u, "the next block not fresh");

    begin("swap_if_due once, not every frame");
    rides[2] = 1;
    swap_if_due();
    expect(objects[0][0] == (unsigned)(size_t)input_table && in_amp.fresh == 1, "swapped at a frame");
    in_amp.fresh = 0;
    swap_if_due();
    expect(in_amp.fresh == 0, "not again");

    begin("a slot of the unit's amp after the swap: the unit's render");
    rides[2] = 1;
    op1f_engine_built(14, (unsigned)SIX_WORDS);
    rides[2] = 0;                                      // a sound of the unit's amp loaded, no build yet
    amp_path(block);
    expect(stock_renders == 1 && input_renders == 0 && block[0] == 0x5157, "the unit's own render");

    begin("an input engine switched off: silence");
    rides[2] = 1;
    op1f_engine_built(14, (unsigned)SIX_WORDS);
    engines[0].budget.off = 1;
    for (unsigned k = 0; k < 128u; ++k) block[k] = 77;
    amp_path(block);
    int quiet = 1;
    for (unsigned k = 0; k < 128u; ++k) quiet &= block[k] == 0;
    expect(quiet && input_renders == 0 && stock_renders == 0, "every word 0");

    begin("an input engine the guard switched off, back from PERFS: fresh, its reset owed, then played");
    rides[2] = 1;
    op1f_engine_built(14, (unsigned)SIX_WORDS);
    in_amp.fresh = 0;
    tables[0].reset = line_reset;
    engines[0].slot = 5;
    engines[0].budget.guard.tripped = 4000;
    voices[0].table = voice_table;                     // a record left standing for synth 3 by a ride before
    voices[0].slot = 2;
    voices[0].due = voices[0].fresh = 0;
    amp_path(block);
    expect(engines[0].budget.off == 1 && engines[0].budget.off_guard == 1 && input_renders == 0, "the guard's mark: off, silent");
    expect(op1f_engines_back(5) == 1, "one back");
    expect(engines[0].budget.off == 0 && engines[0].budget.off_guard == 0 && engines[0].budget.guard.tripped == 0, "on, the guard re-armed");
    expect(in_amp.fresh == 1 && in_amp.due == 1, "handed over fresh, its reset owed");
    expect(voices[0].due == 0 && voices[0].fresh == 0, "no voice of the live set handed over for it");
    amp_path(block);
    expect(input_renders == 0, "silent until its reset is made");
    in_amp.due = 0;                                    // reset_input's, at the next frame
    amp_path(block);
    expect(input_renders == 1 && seen.events == (u32)OP1F_VOICE_FRESH && seen.slot == 2u, "played, fresh once");
    expect(op1f_engines_back(5) == 0, "nothing more to bring back");
    voices[0].table = 0;

    begin("records owing a reset for a slot that now rides an input engine: no reset on its one voice's memory");
    rides[2] = 1;                                      // synth 3 picked an input engine while a keyed engine's reset waited
    tables[0].reset = line_reset;                      // the input engine has a reset: without the mend it would run on voices 0 to 5
    for (unsigned v = 0; v < (unsigned)VOICES; ++v) {
        words[(unsigned)SIX_WORDS + 4u * v] = (unsigned)(size_t)&voices[v];
        voices[v].slot = 2;
        voices[v].due = 1;
        voices_x[0][v].slot = 2;
        voices_x[0][v].due = 1;
    }
    resets();                                          // the harness stops at any reset call (op1f_cards_call_in)
    resets_x();
    int none_owed = 1;
    for (unsigned v = 0; v < (unsigned)VOICES; ++v) none_owed &= voices[v].due == 0 && voices_x[0][v].due == 0;
    expect(none_owed, "none owed, none made");
    for (unsigned v = 0; v < (unsigned)VOICES; ++v) {
        words[(unsigned)SIX_WORDS + 4u * v] = (unsigned)(size_t)&objects[v][0];
        voices[v].slot = voices_x[0][v].slot = 0;
    }
    tables[0].reset = 0;

    begin("amp built for a slot riding a keyed engine, or an engine away: no swap");
    rides[2] = 2;
    op1f_engine_built(14, (unsigned)SIX_WORDS);
    expect(objects[0][0] == (unsigned)AMP_TABLE, "keyed: none");
    rides[2] = (u32)RIDE_AWAY;
    op1f_engine_built(14, (unsigned)SIX_WORDS);
    expect(objects[0][0] == (unsigned)AMP_TABLE, "away: none, the unit's amp plays");
    expect(host_holds((u32)RIDE_AWAY, 14) && host_holds((u32)RIDE_AWAY, 12) && !host_holds((u32)RIDE_AWAY, 4), "an away ride holds on either host");

    begin("dsynth built for a slot riding the input engine: never the voices");
    words[(unsigned)TYPE_WORDS + 8u] = 12;
    for (unsigned v = 0; v < 6u; ++v) objects[v][0] = (unsigned)DSYNTH_TABLE;
    rides[2] = 1;
    op1f_engine_built(12, (unsigned)SIX_WORDS);
    expect(mock_rd32((unsigned)SIX_WORDS) == (unsigned)(size_t)&objects[0][0], "the unit's objects stay");
    expect(!host_holds(1, 12) && host_holds(1, 14) && host_holds(2, 12) && !host_holds(2, 14), "the hosts");

    begin("the pick");
    op1f_engine_pick_do(32, 2);
    expect(picks == 1 && picked_id == 12u && picked_slot == 2u && rides[2] == 1u, "an input engine picked as amp");
    expect(op1f_stand_screens[2u * (u32)OP1F_STAND_ENGINE + 1u] == 25u, "amp's page next");
    op1f_engine_pick_do(33, 2);
    expect(picks == 2 && picked_id == 9u && rides[2] == 2u, "a keyed engine as dsynth");
    expect(op1f_stand_screens[2u * (u32)OP1F_STAND_ENGINE + 1u] == 7u, "dsynth's page next");

    begin("the page stands in on amp's screen");
    rides[2] = 1;
    Op1fStanding st;
    unsigned mode = 9, screen = 0;
    const char* name = 0;
    op1f_screen_asked = 25;
    expect(op1f_engines_standing(&st, &mode, &screen, &name) == 1 && screen == 25u && name && strcmp(name, "line") == 0, "stands on 25");
    op1f_screen_asked = 7;
    expect(op1f_engines_standing(&st, &mode, &screen, &name) == 0, "not on dsynth's");

    begin("the sounds: amp's type for an input engine");
    {
        static const char amp_sound[] = "{\"knobs\": [16384, 0, 0, 0, 0, 0, 0, 0], \"type\": \"amp\"}";
        static const char dsynth_sound[] = "{\"knobs\": [16384, 0, 0, 0, 0, 0, 0, 0], \"type\": \"dsynth\"}";
        Op1fSound s1 = {"a", amp_sound, (unsigned)strlen(amp_sound)}, s2 = {"b", dsynth_sound, (unsigned)strlen(dsynth_sound)};
        u32 has = 0;
        expect(sound_check(&engines[0], &s1, &has) == 0, "an amp sound for the input engine");
        expect(sound_check(&engines[0], &s2, &has) == (u32)SOUND_TYPE, "a dsynth sound refused for it");
        expect(sound_check(&engines[1], &s2, &has) == 0 && sound_check(&engines[1], &s1, &has) == (u32)SOUND_TYPE, "and the other way for a keyed one");
    }

    begin("the sounds: the base's own members (base 89)");
    {
        struct { const char* members; u32 answer; const char* what; } const rows[] = {
            {"\"op1f_effect\": {\"name\": \"smear\", \"on\": 1}", SOUND_FINE, "an effect, on"},
            {"\"op1f_effect\": { \"on\" : false , \"name\" : \"smear\" }", SOUND_FINE, "the other order, spaces, a word"},
            {"\"op1f_effect\": {\"name\": \"veil\"}", SOUND_FINE, "an effect layer: no switch"},
            {"\"op1f_effect\": {\"on\": 1}", SOUND_VALUE, "no name"},
            {"\"op1f_effect\": {\"name\": \"\", \"on\": 1}", SOUND_VALUE, "an empty name"},
            {"\"op1f_effect\": {\"name\": \"sixteen letters.\", \"on\": 1}", SOUND_VALUE, "a name of sixteen"},
            {"\"op1f_effect\": {\"name\": \"smear\", \"on\": 2}", SOUND_VALUE, "a switch of 2"},
            {"\"op1f_effect\": {\"name\": \"smear\", \"on\": 1, \"mix\": 3}", SOUND_VALUE, "another key"},
            {"\"op1f_effect\": {\"name\": \"smear\", \"name\": \"smear\"}", SOUND_VALUE, "a name twice"},
            {"\"op1f_effect\": {}", SOUND_VALUE, "an empty object"},
            {"\"op1f_effect\": \"smear\"", SOUND_VALUE, "a text"},
            {"\"op1f_effect\": {\"name\": \"smear\",                                               \"on\": 1}", SOUND_VALUE, "longer than the base's room"},
            {"\"op1f_effect\": {\"name\": \"a\"}, \"op1f_effect\": {\"name\": \"a\"}", SOUND_TWICE, "the member twice"},
            {"\"op1f_lfo\": {\"name\": \"wob\"}", SOUND_FINE, "an LFO layer"},
            {"\"op1f_lfo\": {\"name\": \"wob\", \"on\": 1}", SOUND_VALUE, "an LFO layer has no switch"},
            {"\"op1f_more\": {\"engine\": {\"name\": \"@\", \"values\": [50, -3], \"lfo\": 1}, \"effect\": {\"name\": \"smear\", \"values\": []}}", SOUND_FINE, "more values, both parts"},
            {"\"op1f_more\": {\"effect\": {\"values\": [1], \"name\": \"smear\"}}", SOUND_FINE, "more values, the effect's alone"},
            {"\"op1f_more\": {\"engine\": {\"name\": \"other\", \"values\": [1]}}", SOUND_OTHER_ENGINE, "more values of another engine"},
            {"\"op1f_more\": {\"engine\": {\"name\": \"@\"}}", SOUND_VALUE, "a part with no values"},
            {"\"op1f_more\": {\"engine\": {\"name\": \"@\", \"values\": [1.5]}}", SOUND_VALUE, "a value not whole"},
            {"\"op1f_more\": {\"engine\": {\"name\": \"@\", \"values\": [1], \"lfo\": 64}}", SOUND_VALUE, "an lfo past the most"},
            {"\"op1f_more\": {\"engine\": {\"name\": \"@\", \"values\": [1], \"lfo\": 0}, \"effect\": {\"name\": \"a\", \"values\": [1], \"lfo\": 0}}", SOUND_VALUE, "an lfo in both"},
            {"\"op1f_more\": {\"drum\": {\"name\": \"a\", \"values\": [1]}}", SOUND_VALUE, "another part"},
            {"\"op1f_more\": {}", SOUND_VALUE, "no part"},
            {"\"op1f_other\": 1", SOUND_MEMBER, "a member the base does not know"},
        };
        for (unsigned r = 0; r < sizeof rows / sizeof rows[0]; ++r) {
            char text[512];
            unsigned at = (unsigned)snprintf(text, sizeof text, "{\"knobs\": [16384, 0, 0, 0, 0, 0, 0, 0], \"type\": \"dsynth\", ");
            for (const char* m = rows[r].members; *m; ++m)                          // '@': the engine's own name
                if (*m == '@') at += (unsigned)snprintf(text + at, sizeof text - at, "%s", engines[1].name);
                else text[at++] = *m;
            text[at++] = '}';
            Op1fSound s = {"a", text, at};
            u32 has = 0;
            expect(sound_check(&engines[1], &s, &has) == rows[r].answer, rows[r].what);
            for (unsigned cut = 1; cut < at; ++cut) {                               // a text that ends early is never taken
                Op1fSound c = {"a", text, cut};
                if (sound_check(&engines[1], &c, &has) == (u32)SOUND_FINE) { expect(0, "a text cut short"); break; }
            }
        }
    }

    begin("no extra sound plays an input engine");
    rides[2] = 1;
    expect(op1f_engines_extra_may(2, 0) == 2u, "refused");

    if (fails) {
        printf("engines input host test: %u failure(s)\n", fails);
        return 1;
    }
    printf("engines input host test: ok\n");
    return 0;
}
