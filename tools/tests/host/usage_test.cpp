// Host test of the base's measuring unit (module/build_b75_usage.cpp, base 75): per mille from cycles and from
// microseconds over a period, the totals' growth across a wrap, the first period's start, peaks and new peaks, the
// history ring, `off` following base 70's earliest reason still standing (base 76: and back to 0, the pack on again,
// its line once), the memory sums (itself, asks and blocks), the parts, the unit's totals, the order and the cut of the
// period line, the off line once. The other units' answers and the cycle
// counter are stand-ins. Built for a 32-bit target (the card header holds four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/usage_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_b75_usage.py runs it.
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <vector>

typedef unsigned int u32;

enum { MOCK_SLOTS = 128 };
u32 mock_cycles, mock_cycles_high;
static u32 verdicts[MOCK_SLOTS];             // op1f_cards_verdict: 0 the card is used
static u32 lost_first[MOCK_SLOTS], lost_bytes[MOCK_SLOTS], stage_parts[MOCK_SLOTS], lfo_parts[MOCK_SLOTS];
static u32 effect_parts[MOCK_SLOTS], effect_bytes[MOCK_SLOTS], engine_parts[MOCK_SLOTS], engine_bytes[MOCK_SLOTS];
static u32 drum_parts[MOCK_SLOTS], drum_bytes[MOCK_SLOTS];
static u32 spare;
static char lines[16][400];
static int line_count;

#include "../../../module/build_r6e_card.h"
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H
#endif
#include "../../../module/build_r3_base.h"

Op1fCards2 op1f_cards_2;
extern "C" int op1f_cards_verdict(unsigned slot) { return (int)verdicts[slot]; }
extern "C" int op1f_cards_slot(const Op1fCard* card);   // base 88: the test's card i has slot i
extern "C" void op1f_cards_lists() {}
static char stack_line[400];                     // base 77: the stack's line, kept apart from the packs' lines
static int stack_lines;
extern "C" void op1f_log(int level, const char* file, int line, const char* format, ...) {
    (void)level; (void)file;
    va_list a;
    va_start(a, format);
    if (line == 4) {
        vsnprintf(stack_line, sizeof stack_line, format, a);
        ++stack_lines;
        va_end(a);
        return;
    }
    if (line_count < 16) vsnprintf(lines[line_count], sizeof lines[0], format, a);
    va_end(a);
    ++line_count;
}
extern "C" unsigned op1f_lost_first(unsigned slot) { return lost_first[slot]; }
extern "C" unsigned op1f_lost_bytes(unsigned slot) { return lost_bytes[slot]; }
extern "C" unsigned op1f_memory_spare_bytes() { return spare; }
extern "C" u32 op1f_stages_usage(u32 slot) { return stage_parts[slot]; }
extern "C" u32 op1f_lfos_usage(u32 slot) { return lfo_parts[slot]; }
extern "C" u32 op1f_effects_usage(u32 slot, u32* bytes) { *bytes += effect_bytes[slot]; return effect_parts[slot]; }
extern "C" u32 op1f_engines_usage(u32 slot, u32* bytes) { *bytes += engine_bytes[slot]; return engine_parts[slot]; }
extern "C" u32 op1f_drums_usage(u32 slot, u32* bytes) { *bytes += drum_bytes[slot]; return drum_parts[slot]; }
extern "C" void op1f_guard_frame() {}                   // base 76: the guard's frame (tools/tests/test_b76_guard.py tests it)
static u32 mock_ms;                                     // base 77: the base's clock, for an event's seconds
extern "C" unsigned op1f_ms() { return mock_ms; }

static u32 dynamic_bytes[MOCK_SLOTS];
extern "C" unsigned op1f_pack_memory_bytes(unsigned slot) { return dynamic_bytes[slot]; }

#include "../../../module/build_b75_usage.cpp"

// Base 77: the guard's answers for the events (tools/tests/test_b76_guard.py tests the guard's own).
static Op1fGuardMoment mock_moment;
static Op1fGuardSlow mock_slow;
static u32 mock_moment_slot, mock_slow_slot, mock_slow_least;
extern "C" unsigned op1f_guard_moment(unsigned slot, Op1fGuardMoment* out) {
    if (slot != mock_moment_slot) return 0;
    *out = mock_moment;
    return 1;
}
extern "C" unsigned op1f_guard_slow(unsigned slot, unsigned least, Op1fGuardSlow* out) {
    mock_slow_least = least;
    if (slot != mock_slow_slot) return 0;
    *out = mock_slow;
    return 1;
}

volatile unsigned op1f_usage_audio[3];                  // op1f_audio: the audio handler's cycles, blocks and longest block
u32 op1f_measure_block_most;
extern "C" {
u32 mock_record_start[2];                               // base 77: the start words of the ENGINE and FX AND LFO rows
u32 mock_record_last[4];                                // the four rows' duration words: ENGINE, FX AND LFO, MASTER EFFECT, TAPE
volatile unsigned op1f_usage_extra_now;                 // base 59's extra sound + 1 while it renders
u32 mock_drum_built, mock_engine[16], mock_effect[17];  // base 88: the drum slot, a sound's engine and effect, the master's last
}

static int failures, cases;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
#define CASE(name) do { ++cases; printf("case: %s\n", name); } while (0)

static Op1fCard cards[4];
extern "C" int op1f_cards_slot(const Op1fCard* card) {
    for (int i = 0; i < 4; ++i) if (card == &cards[i]) return i;
    return -1;
}
static const char* const NAMES[4] = { "fx train", "maestro", "lfo", "zz lost a" };

static void fresh_start() {
    memset(&unit, 0, sizeof unit);
    memset(records, 0, sizeof records);
    memset(&all, 0, sizeof all);
    memset(op1f_usage_sound, 0, sizeof op1f_usage_sound);
    memset(op1f_usage_screen_most, 0, sizeof op1f_usage_screen_most);
    op1f_measure_block_most = 0;
    op1f_usage_audio[1] = op1f_usage_audio[2] = 0;
    memset((void*)op1f_usage_calls, 0, sizeof op1f_usage_calls);
    memset(op1f_usage_screen, 0, sizeof op1f_usage_screen);
    memset(&op1f_cards_2, 0, sizeof op1f_cards_2);
    memset(lost_first, 0, sizeof lost_first);
    memset(lost_bytes, 0, sizeof lost_bytes);
    memset(stage_parts, 0, sizeof stage_parts);
    memset(lfo_parts, 0, sizeof lfo_parts);
    memset(effect_parts, 0, sizeof effect_parts);
    memset(effect_bytes, 0, sizeof effect_bytes);
    memset(engine_parts, 0, sizeof engine_parts);
    memset(engine_bytes, 0, sizeof engine_bytes);
    memset(drum_parts, 0, sizeof drum_parts);
    memset(drum_bytes, 0, sizeof drum_bytes);
    spare = 0;
    op1f_usage_audio[0] = 0;
    memset(verdicts, 0, sizeof verdicts);
    mock_cycles_high = 7;
    line_count = 0;
    memset(cards, 0, sizeof cards);
    op1f_cards_2.count = 4;
    for (u32 i = 0; i < 4; ++i) {
        strncpy(cards[i].name, NAMES[i], 15);
        op1f_cards_2.slots[i].card = &cards[i];
        op1f_cards_2.slots[i].first = 0x10000000u + i * 0x100000u;
        op1f_cards_2.slots[i].end = op1f_cards_2.slots[i].first + 1000u * (i + 1u);
    }
    mock_drum_built = 0;                                // base 88
    memset(mock_engine, 0, sizeof mock_engine);
    memset(mock_effect, 0, sizeof mock_effect);
    memset(&sa, 0, sizeof sa);                          // base 77: the stack
    memset(&sd, 0, sizeof sd);
    memset(&stack, 0, sizeof stack);
    memset(op1f_usage_parts, 0, sizeof op1f_usage_parts);
    op1f_usage_phase = 0;
    op1f_usage_extra_now = 0;
    memset(events, 0, sizeof events);                   // base 77: the events and the guard's answers
    events_made = 0;
    memset(op1f_usage_rows, 0, sizeof op1f_usage_rows);
    op1f_usage_watch[0] = op1f_usage_watch[1] = 0;
    memset(&mock_moment, 0, sizeof mock_moment);
    memset(&mock_slow, 0, sizeof mock_slow);
    mock_moment_slot = mock_slow_slot = 0xffffffffu;
    mock_slow_least = 0;
    mock_ms = 0;
    stack_lines = 0;
    mock_cycles = 0xfff00000u;                          // the counter wraps inside the first period
    op1f_usage_frame();                                 // the first frame: the start
}

// One period of `cycles` gone by: the frame that ends it.
static void next_period(u32 cycles) {
    mock_cycles += cycles;
    line_count = 0;
    op1f_usage_frame();
}

int main() {
    static_assert(sizeof(void*) == 4, "the card header's addresses are four bytes");
    {
        CASE("PERFS includes live on-demand blocks until release");
        fresh_start();
        dynamic_bytes[0] = 1024;
        next_period(1600000000u);
        CHECK(op1f_usage_of(0)->working == 1024 && op1f_usage_all()->held == 1024);
        dynamic_bytes[0] = 0;
        next_period(1600000000u);
        CHECK(!op1f_usage_of(0)->working && !op1f_usage_all()->held);
    }
    {
        CASE("per mille from cycles and microseconds");
        CHECK(per_mille(0, 1600000000u) == 0);
        CHECK(per_mille(160000000u, 1600000000u) == 100);
        CHECK(per_mille(1600000000u, 1600000000u) == 1000);
        CHECK(per_mille(4000000000u, 1600000000u) == 1000);
        CHECK(per_mille(5, 0) == 0);
        CHECK(per_mille(1, 1000) == 1);
        CHECK(per_mille(1, 1600000000u) == 1);                         // a pack that ran at all is not free
        CHECK(per_mille(1599999u, 1600000000u) == 1);                  // rounded: 0.999...
        CHECK(per_mille(2500000u, 1600000000u) == 2);                  // 1.56, rounded up
        CHECK(per_mille(4194302u, 4194303u) == 1000);
        CHECK(per_mille(as_cycles(400000u), 1600000000u) == 100);      // 0.4 s of a 4 s period
        CHECK(as_cycles(0xffffffffu) == 0xffffffffu);
        CHECK(divided(1000u * 999u, 1000u) == 999u);
    }
    {
        CASE("a period's shares from the totals' growth, across a wrap of the counter and of a total");
        fresh_start();
        op1f_usage_sound[0].cycles = 0xffffff00u;             // a total near its wrap at the start
        unit.sound_at[0] = 0xffffff00u;
        next_period(1000000u);                          // not yet a period
        CHECK(all.periods == 0);
        op1f_usage_sound[0].cycles += 160000000u;             // 100 per mille of 1.6 G, wrapped
        op1f_usage_calls[1] += 16000000u;               // 10 per mille, a sequencer's calls
        op1f_usage_sound[1].cycles += 16000000u;              // and 10 more on the sound's thread
        op1f_usage_screen[1] += 80000u;                 // 80 ms of 4 s: 20 per mille
        next_period(1599000000u);
        CHECK(all.periods == 1);
        CHECK(all.count == 4);
        CHECK(op1f_usage_of(0)->sound_now == 100);
        CHECK(op1f_usage_of(1)->sound_now == 20);
        CHECK(op1f_usage_of(1)->screen_now == 20);
        CHECK(op1f_usage_of(2)->sound_now == 0);
        CHECK(op1f_usage_of(4) == 0);
        CHECK(strcmp(op1f_usage_of(1)->name, "maestro") == 0);
        CHECK(all.packs_now == 120);
    }
    {
        CASE("the first period begins at the first frame, not at the start's totals");
        fresh_start();
        CHECK(true);
        memset(&unit, 0, sizeof unit);
        op1f_usage_sound[0].cycles = 800000000u;              // counted before the first frame
        op1f_usage_frame();
        op1f_usage_sound[0].cycles += 16000000u;
        next_period(1600000000u);
        CHECK(op1f_usage_of(0)->sound_now == 10);
    }
    {
        CASE("peaks: the heaviest block, its parts summed within it; the tripping call above 1000; frames; new peaks");
        fresh_start();
        op1f_usage_audio[1] = 10;
        op1f_usage_add(0, 100000u);                     // block 10: two parts, 290,000 together: 500 of a block
        op1f_usage_add(0, 190000u);
        op1f_usage_audio[1] = 11;
        op1f_usage_add(0, 200000u);                     // block 11: 200,000, not added to block 10's
        op1f_usage_add(1, 601130u);                     // the call that trips the watchdog: one block of 601,130
        op1f_usage_sub(1, 1130u);                       // a run inside it, another pack's, taken off within the block
        op1f_usage_add(2, 1130u);
        op1f_measure_block_most = 638548u;              // the unit's heaviest block: 1.1 blocks
        op1f_usage_screen_most[2] = 20000u;             // 20 ms in one frame
        op1f_usage_screen_most[3] = 60000u;             // 60 ms in one frame
        for (u32 f = 0; f < 99u; ++f) { mock_cycles += 16000000u; op1f_usage_frame(); }   // 100 frames of 40 ms
        next_period(16000000u);
        CHECK(op1f_usage_of(0)->sound_peak == 500);
        CHECK(op1f_usage_of(0)->sound_now == 1);        // the same adds in the average: 490,000 of 1.6 G, at least 1
        CHECK(op1f_usage_of(1)->sound_peak == 1034);   // 600,000 of 580,498: above 1000
        CHECK(op1f_usage_of(1)->sound_now == 1);        // and the period's average, at least 1
        CHECK(op1f_usage_of(2)->sound_peak == 2);
        CHECK(op1f_usage_of(2)->screen_peak == 0);     // the first period's frames, the start's, give no screen peak
        CHECK(op1f_usage_of(3)->screen_peak == 0);
        CHECK(op1f_usage_all()->sound_peak == 1100);
        for (u32 p = 1; p < 6u; ++p) {                  // nor the next five: the start's first 24 seconds
            op1f_usage_screen_most[2] = 20000u;
            op1f_usage_screen_most[3] = 60000u;
            for (u32 f = 0; f < 99u; ++f) { mock_cycles += 16000000u; op1f_usage_frame(); }
            next_period(16000000u);
            CHECK(op1f_usage_of(2)->screen_peak == 0);
            CHECK(op1f_usage_of(3)->screen_peak == 0);
        }
        op1f_usage_screen_most[2] = 20000u;             // the same frames in the second period: peaks
        op1f_usage_screen_most[3] = 60000u;
        for (u32 f = 0; f < 99u; ++f) { mock_cycles += 16000000u; op1f_usage_frame(); }
        next_period(16000000u);
        CHECK(op1f_usage_of(2)->screen_peak == 500);     // the seventh period's frames: peaks
        CHECK(op1f_usage_of(3)->screen_peak == 1500);
        CHECK(op1f_usage_sound[0].most == 0 && op1f_usage_sound[0].sum == 0);   // read and cleared
        op1f_usage_audio[1] = 12;
        op1f_usage_add(0, 58050u);                      // 100 of a block: lower, the peak holds
        next_period(1600000000u);
        CHECK(op1f_usage_of(0)->sound_peak == 500);
        CHECK(op1f_usage_of(1)->sound_peak == 1034);
        op1f_usage_new_peaks();
        op1f_usage_audio[1] = 13;
        op1f_usage_add(0, 58050u);
        op1f_usage_audio[2] = 290249u;                      // the unit's: 500
        next_period(1600000000u);
        CHECK(op1f_usage_of(0)->sound_peak == 100);
        CHECK(op1f_usage_of(1)->sound_peak == 0);
        CHECK(op1f_usage_of(3)->screen_peak == 0);
        CHECK(op1f_usage_all()->sound_peak == 500);
        CHECK(per_mille_over(580498u * 70u, 580498u) == 65535u);
        CHECK(per_mille_over(580498u * 2u + 58050u, 580498u) == 2100u);
    }
    {
        CASE("the history ring: the newest last, the oldest dropped");
        fresh_start();
        for (u32 p = 1; p <= (u32)OP1F_USAGE_HISTORY + 3u; ++p) {
            op1f_usage_sound[2].cycles += p * 1600000u;
            op1f_usage_screen[2] += p * 4000u;          // p per mille of the screen
            next_period(1600000000u);
        }
        const Op1fUsage* r = op1f_usage_of(2);
        CHECK(r->sound_history[OP1F_USAGE_HISTORY - 1] == OP1F_USAGE_HISTORY + 3);
        CHECK(r->sound_history[0] == 4);
        CHECK(r->screen_history[OP1F_USAGE_HISTORY - 1] == OP1F_USAGE_HISTORY + 3);
        CHECK(r->screen_history[0] == 4);
    }
    {
        CASE("off: base 70's earliest reason still standing, its line said once; a reason giving way to another says none");
        fresh_start();
        lost_first[3] = OP1F_LOST_MEMORY;
        next_period(1600000000u);
        CHECK(op1f_usage_of(3)->off == OP1F_LOST_MEMORY);
        CHECK(line_count >= 1 && strcmp(lines[0], "usage: 'zz lost a' is off: no memory left (3)") == 0);
        lost_first[3] = OP1F_LOST_SLOW;                 // base 76: the memory back in, the slowness still standing
        next_period(1600000000u);
        CHECK(op1f_usage_of(3)->off == OP1F_LOST_SLOW);
        for (int k = 0; k < line_count; ++k) CHECK(strstr(lines[k], "is off") == 0 && strstr(lines[k], "is on again") == 0);
        CHECK(op1f_usage_of(0)->off == 0);
    }
    {
        CASE("memory: itself from the slot, working from the asks and the blocks; the parts; the totals");
        fresh_start();
        lost_bytes[0] = 1000000u;
        effect_bytes[0] = 4096u;
        engine_bytes[0] = 6u * 512u;
        drum_bytes[1] = 8u * 256u;
        stage_parts[0] = 1;
        effect_parts[0] = 2;
        engine_parts[0] = 1;
        lfo_parts[2] = 4;
        drum_parts[1] = 1;
        spare = 60000000u;
        next_period(1600000000u);
        CHECK(op1f_usage_of(0)->itself == 1000u);
        CHECK(op1f_usage_of(3)->itself == 4000u);
        CHECK(op1f_usage_of(0)->working == 1000000u + 4096u + 3072u);
        CHECK(op1f_usage_of(1)->working == 2048u);
        CHECK(op1f_usage_of(0)->parts == 4);
        CHECK(op1f_usage_of(2)->parts == 4);
        CHECK(op1f_usage_of(1)->parts == 1);
        CHECK(op1f_usage_all()->held == 1000000u + 4096u + 3072u + 2048u);
        CHECK(op1f_usage_all()->free == 60000000u);
    }
    {
        CASE("the period line: the three costliest first, the totals, under 260 characters");
        fresh_start();
        op1f_usage_sound[0].cycles += 140u * 1600000u;        // fx train 140
        op1f_usage_sound[1].cycles += 10u * 1600000u;         // maestro 10 + screen 30
        op1f_usage_screen[1] += 30u * 4000u;
        op1f_usage_sound[2].cycles += 60u * 1600000u;         // lfo 60
        lost_bytes[0] = 2400000u;
        op1f_usage_audio[0] += 412u * 1600000u;
        next_period(1600000000u);
        int found = -1;
        for (int k = 0; k < line_count; ++k)
            if (strncmp(lines[k], "usage: unit ", 12) == 0) found = k;
        CHECK(found >= 0);
        if (found >= 0) {
            const char* l = lines[found];
            printf("line: %s\n", l);
            CHECK(strncmp(l, "usage: unit 412/0 packs 210 held 2400000 free 0 off 0 of 4; 'fx train' sound 140/0 screen 0/0 memory 2401000; 'lfo' sound 60/0", 122) == 0);
            CHECK(strstr(l, "; 'maestro' sound 10/0 screen 30/0 memory 2000") != 0);
            CHECK(strstr(l, "'zz lost a'") == 0);
            CHECK(strlen(l) < 260u);
        }
        u32 top[SHOWN];
        CHECK(costliest(4, top) == 3 && top[0] == 0 && top[1] == 2 && top[2] == 1);
    }
    {
        CASE("an uneven period: the shares are of the cycles that went by, not of four seconds");
        fresh_start();
        op1f_usage_sound[0].cycles += 100000000u;             // 100 M of 2 G: 50 per mille (80 had it been of 1.25 G)
        op1f_usage_screen[0] += 250000u;                // 0.25 s of 5 s: 50 per mille
        op1f_usage_audio[0] += 400000000u;                  // 200 per mille
        next_period(2000000000u);
        CHECK(op1f_usage_of(0)->sound_now == 50);
        CHECK(op1f_usage_of(0)->screen_now == 50);
        CHECK(op1f_usage_all()->sound_now == 200);
        op1f_usage_sound[0].cycles += 100000000u;
        op1f_usage_audio[0] += 100000000u;
        next_period(1700000000u);                       // a later frame: 1.7 G
        CHECK(op1f_usage_of(0)->sound_now == 59);
        CHECK(op1f_usage_all()->sound_now == 59);
    }
    {
        CASE("a total that went down (a pack's subtraction before the add around it) gives 0 and keeps its start");
        fresh_start();
        op1f_usage_sound[1].cycles += 16000000u;              // maestro: 10 per mille
        next_period(1600000000u);
        CHECK(op1f_usage_of(1)->sound_now == 10);
        op1f_usage_calls[1] -= 3200000u;                // a note heard inside its tick, taken off; the tick's add comes later
        op1f_usage_sound[0].cycles += 3200000u;               // to the pack whose code ran
        next_period(1600000000u);
        CHECK(op1f_usage_of(1)->sound_now == 0);
        CHECK(op1f_usage_of(0)->sound_now == 2);
        op1f_usage_calls[1] += 3200000u + 8000000u;     // the tick: its own 5 per mille and the note's 2 inside it
        next_period(1600000000u);
        CHECK(op1f_usage_of(1)->sound_now == 5);
        CHECK(op1f_usage_all()->packs_now == 5);
    }
    {
        CASE("no frame for 2^32 cycles or more: the period is dropped, the next begins anew");
        fresh_start();
        op1f_usage_sound[0].cycles += 500000000u;
        mock_cycles += 1700000000u;                     // 2^32 + 1.7 G cycles went by: the low word wraps, the high word
        mock_cycles_high += 2;                          // counts two
        line_count = 0;
        op1f_usage_frame();
        CHECK(all.periods == 0);
        op1f_usage_sound[0].cycles += 16000000u;
        next_period(1600000000u);
        CHECK(all.periods == 1);
        CHECK(op1f_usage_of(0)->sound_now == 10);
        mock_cycles_high = 0;                           // a high word that does not count: the low word's difference stands
        op1f_usage_frame();
        op1f_usage_sound[0].cycles += 32000000u;
        next_period(1600000000u);
        CHECK(all.periods == 2);
        CHECK(op1f_usage_of(0)->sound_now == 20);
    }
    {
        CASE("a slot whose card the base does not use is named '?', its pointer never read");
        fresh_start();
        verdicts[2] = 1;
        op1f_cards_2.slots[2].card = (const Op1fCard*)0x10;      // an address no read may touch
        next_period(1600000000u);
        CHECK(strcmp(op1f_usage_of(2)->name, "?") == 0);
        CHECK(strcmp(op1f_usage_of(1)->name, "maestro") == 0);
    }
    {
        CASE("off reaches the record at the next frame, not the next period (a stage switched off while playing)");
        fresh_start();
        next_period(1600000000u);
        CHECK(op1f_usage_of(3)->off == 0);
        lost_first[3] = OP1F_LOST_SLOW;
        mock_cycles += 16000000u;                       // one frame later, mid-period
        line_count = 0;
        op1f_usage_frame();
        CHECK(all.periods == 1);
        CHECK(op1f_usage_of(3)->off == OP1F_LOST_SLOW);
        CHECK(line_count == 1 && strcmp(lines[0], "usage: 'zz lost a' is off: too slow (5)") == 0);
        next_period(1600000000u);
        for (int k = 0; k < line_count; ++k) CHECK(strstr(lines[k], "is off") == 0);
    }
    {
        CASE("base 76: off follows a back at the next frame: the pack runs again, its line once; a later off says its own again");
        fresh_start();
        next_period(1600000000u);
        lost_first[3] = OP1F_LOST_BUDGET;               // a stage left aside for the budget
        mock_cycles += 16000000u;
        line_count = 0;
        op1f_usage_frame();
        CHECK(op1f_usage_of(3)->off == OP1F_LOST_BUDGET);
        CHECK(line_count == 1 && strcmp(lines[0], "usage: 'zz lost a' is off: the sound budget was full (1)") == 0);
        lost_first[3] = 0;                              // it came in later: every part back in
        mock_cycles += 16000000u;
        line_count = 0;
        op1f_usage_frame();
        CHECK(all.periods == 1);
        CHECK(op1f_usage_of(3)->off == 0);
        CHECK(line_count == 1 && strcmp(lines[0], "usage: 'zz lost a' is on again") == 0);
        next_period(1600000000u);                       // said once, and nothing for the packs never off
        for (int k = 0; k < line_count; ++k) CHECK(strstr(lines[k], "is on again") == 0 && strstr(lines[k], "is off") == 0);
        CHECK(op1f_usage_of(3)->off == 0);
        lost_first[3] = OP1F_LOST_SLOW;                 // off again later: its line again
        mock_cycles += 16000000u;
        line_count = 0;
        op1f_usage_frame();
        CHECK(op1f_usage_of(3)->off == OP1F_LOST_SLOW);
        CHECK(line_count == 1 && strcmp(lines[0], "usage: 'zz lost a' is off: too slow (5)") == 0);
        lost_first[3] = 0;                              // and back once more, seen at a period's end: the same one line
        next_period(1600000000u);
        int on = 0;
        for (int k = 0; k < line_count; ++k) if (strcmp(lines[k], "usage: 'zz lost a' is on again") == 0) ++on;
        CHECK(on == 1 && op1f_usage_of(3)->off == 0);
    }
    {
        CASE("base 76: an effect or a wave off for one call is too slow (base 85: every part, its reason's number tells which)");
        fresh_start();
        next_period(1600000000u);
        lost_first[3] = OP1F_LOST_SLOW_PICK;
        mock_cycles += 16000000u;
        line_count = 0;
        op1f_usage_frame();
        CHECK(op1f_usage_of(3)->off == OP1F_LOST_SLOW_PICK);
        CHECK(line_count == 1 && strcmp(lines[0], "usage: 'zz lost a' is off: too slow (7)") == 0);
    }
    {
        CASE("the gate holds no measure: shares that wobble under the same packs say no line past the first and the hold");
        fresh_start();
        int said = 0;
        for (u32 p = 0; p < 12; ++p) {
            op1f_usage_sound[0].cycles += (100u + (p & 1u) * 90u) * 1600000u;   // 100, 190, 100, ...: the order stays
            op1f_usage_sound[2].cycles += (20u + (p & 1u) * 30u) * 1600000u;
            next_period(1600000000u);
            if (p >= (u32)QUIET_FIRST)
                for (int k = 0; k < line_count; ++k)
                    if (strncmp(lines[k], "usage: unit", 11) == 0) ++said;
        }
        CHECK(said == 0);
        op1f_usage_sound[1].cycles += 500u * 1600000u;        // another pack among the three: a line
        next_period(1600000000u);
        CHECK(line_count == 1 && strncmp(lines[0], "usage: unit", 11) == 0);
    }
    {
        CASE("a line cut at 260 characters");
        char line[LINE];
        Writer w = { line, line + LINE - 1 };
        for (int k = 0; k < 40; ++k) put(&w, "0123456789");
        CHECK(strlen(line) == 259u);
        put_u32(&w, 7);
        CHECK(strlen(line) == 259u);
        Writer v = { line, line + LINE - 1 };
        put_u32(&v, 0);
        put(&v, " ");
        put_u32(&v, 4294967295u);
        CHECK(strcmp(line, "0 4294967295") == 0);
    }
    {
        CASE("base 77: a pack's part is placed by its kind and the phase, and taken off the unit's row it ran in");
        fresh_start();
        op1f_usage_audio[1] = 100;                                      // block 100
        op1f_usage_part_add(0, 5000, OP1F_USAGE_KIND_STAGE);            // before the live render: the master's stage
        op1f_usage_part_add(0, 7000, OP1F_USAGE_KIND_EFFECT);           // the master's effect, a pack's
        op1f_usage_extra_now = 3;                                       // an extra on synth 3
        op1f_usage_part_add(1, 2000, OP1F_USAGE_KIND_ENGINE);
        op1f_usage_extra_now = 0;
        op1f_usage_live();
        op1f_usage_part_add(1, 30000, OP1F_USAGE_KIND_ENGINE);          // the live engine
        mock_record_start[0] = 1000; mock_record_start[1] = 900;        // FX AND LFO's word began first: a wave to ENGINE
        op1f_usage_part_add(2, 1000, OP1F_USAGE_KIND_LFO);
        mock_record_start[1] = 1100;                                    // FX AND LFO's word began later: a wave to FX AND LFO
        op1f_usage_part_add(2, 500, OP1F_USAGE_KIND_LFO);
        op1f_usage_part_add(0, 20000, OP1F_USAGE_KIND_EFFECT);          // fx train's train in the sound's effect
        op1f_usage_sub(0, 4000);                                        // kind 0 here: the same pack's run inside it
        u32 keys = 0;
        for (u32 k = 0; k < (u32)OP1F_USAGE_PARTS; ++k) if (op1f_usage_parts[k].key) ++keys;
        CHECK(keys == 8);                                               // the sub of kind 0 a part of its own
        mock_record_last[0] = 100000; mock_record_last[1] = 40000; mock_record_last[2] = 30000; mock_record_last[3] = 8000;
        u32 sounds[1] = { 2 }, costs[1] = { 50000 };
        op1f_usage_audio[0] = 1000000;
        op1f_usage_block(1, 1, sounds, costs);
        CHECK(sa.pending.unit[U_ENGINE] == 100000u - 30000u - 1000u);
        CHECK(sa.pending.unit[U_EFFECT] == 40000u - 500u - 20000u);
        CHECK(sa.pending.unit[U_MASTER] == 0u);                         // base 88: known once the block is whole
        CHECK(sa.pending.unit[U_TAPE] == 8000u);
        CHECK(sa.pending.extra[0] == 48000u);
        CHECK(sa.pending.parts == 7u);                                  // the kind-0 sub alone stands below 0: left out
        op1f_usage_part_add(0, 1500, OP1F_USAGE_KIND_STAGE);            // after the live render, where the master's work is: a
        op1f_usage_part_add(1, 2500, OP1F_USAGE_KIND_EFFECT);           // stage and an effect there, inside its time (base 88)
        op1f_usage_part_add(2, 100, OP1F_USAGE_KIND_LFO);               // and a wave, outside it
        op1f_usage_audio[1] = 101;                                      // the next block: the one before gets its whole
        op1f_usage_audio[0] = 1000000 + 400000;
        op1f_usage_block(1, 0, sounds, costs);
        CHECK(sa.top_n == 1 && sa.top[0].whole == 400000u && sa.top[0].block == 100u);
        CHECK(sa.top[0].unit[U_MASTER] == 30000u - 7000u - 1500u - 2500u);
        CHECK(op1f_usage_rows[0].block == 100u && op1f_usage_rows[0].row[U_MASTER] == 19000u && sa.unit_most[U_MASTER] == 19000u);
        CHECK(sa.rest_most == 400000u - (69000u + 19500u + 19000u + 8000u + 48000u + 5000u + 7000u + 2000u + 30000u + 1000u + 500u + 20000u + 1500u + 2500u + 100u));
    }
    {
        CASE("base 77: the moment is a window's eighth heaviest block; the stack adds up; FREE; the line");
        fresh_start();
        u32 busy = 0, sounds[1] = { 0 }, costs[1] = { 0 };
        for (u32 b = 512; b < 512u * 3u + 2u; ++b) {                     // two windows whole, of blocks 300,000 cycles
            op1f_usage_audio[1] = b;
            op1f_usage_live();
            op1f_usage_part_add(0, 60000, OP1F_USAGE_KIND_ENGINE);
            mock_record_last[0] = 160000; mock_record_last[1] = 40000; mock_record_last[2] = 30000; mock_record_last[3] = 20000;
            op1f_usage_block(3, 0, sounds, costs);
            busy += (b == 600u || b == 700u) ? 560000u : 300000u;       // two heavy blocks in the first window: no moment
            op1f_usage_audio[0] = busy;
        }
        CHECK(sa.peak_seq >= 1u && sa.peak[3].whole == 300000u);
        op1f_usage_audio[0] += 0;
        next_period(1600000000u);
        CHECK(stack.total_peak == 517u);                                // 300,000 of 580,498
        CHECK(stack.free == 0u);                                        // the period's two heavy blocks in the replay: the
        CHECK(op1f_sound_free() == 0u);                                 // rest's heaviest block 534 + the other rows' 430
        u32 sum = 0, found = 0;
        for (u32 i = 0; i < stack.count; ++i) {
            sum += stack.row[i].peak;
            if (strcmp(stack.row[i].name, "fx train") == 0 && strcmp(stack.row[i].where, "ENGINE") == 0 && stack.row[i].unit == 0) found = 1;
            if (i > 0) CHECK(stack.row[i - 1u].peak >= stack.row[i].peak);
        }
        CHECK(found);
        CHECK(sum == stack.total_peak);
        CHECK(strcmp(stack.row[stack.count - 1u].name, "THE REST") == 0 || stack.row[stack.count - 1u].peak <= stack.row[0].peak);
        CHECK(stack.live == 3u);
        CHECK(stack_lines == 1 && strncmp(stack_line, "usage: stack synth 4: ", 22) == 0 && strlen(stack_line) < 260u);
        printf("  %s\n", stack_line);
        // A pack's effect coupled after the moment, in the same window (no new moment): its heaviest block counts at once.
        for (u32 b = 512u * 3u + 2u; b < 1900u; ++b) {
            op1f_usage_audio[1] = b;
            op1f_usage_live();
            op1f_usage_part_add(0, 60000, OP1F_USAGE_KIND_ENGINE);
            op1f_usage_part_add(1, 58050, OP1F_USAGE_KIND_EFFECT);      // 100 per mille, inside the effect's record
            mock_record_last[1] = 40000u + 58050u;
            op1f_usage_block(3, 0, sounds, costs);
            busy += 300000u + 58050u;
            op1f_usage_audio[0] = busy;
        }
        u32 seq = sa.peak_seq;
        next_period(1600000000u);
        CHECK(sa.peak_seq == seq && stack.total_peak == 517u);          // the moment as it was
        CHECK(stack.free == 900u - (430u + 87u + 100u));                 // the replay: 617
        CHECK(op1f_sound_free() == 283u);
        for (u32 b = 1900u; b < 2000u; ++b) {                           // the effect taken off again
            op1f_usage_audio[1] = b;
            op1f_usage_live();
            op1f_usage_part_add(0, 60000, OP1F_USAGE_KIND_ENGINE);
            mock_record_last[1] = 40000u;
            op1f_usage_block(3, 0, sounds, costs);
            busy += 300000u;
            op1f_usage_audio[0] = busy;
        }
        next_period(1600000000u);
        CHECK(stack.free == 900u - 517u);                               // a part gone drops out
    }
    {
        CASE("base 77: the widest stack line stays under 260 characters with its prefix");
        fresh_start();
        stack.count = OP1F_STACK_ROWS;
        stack.live = 8;
        stack.total_now = 65535; stack.total_peak = 65535;
        for (u32 i = 0; i < stack.count; ++i) {
            memcpy(stack.row[i].name, "ABCDEFGHIJKLMNO", 16);
            memcpy(stack.row[i].where, "EXTRA 16", 9);
            stack.row[i].now = 65535; stack.row[i].peak = 65535;
        }
        say_stack(1);
        CHECK(stack_lines == 1 && strlen(stack_line) + 36u <= 260u + 36u && strlen(stack_line) == 259u);
    }
    {
        CASE("base 77: events from the start: a memory ask refused (what the card's ask asked, what was free, who held the "
             "most in KB), its stage left aside (the same), a file not in order and too many packs (pack and reason alone); "
             "seq, seconds, the newest four kept");
        fresh_start();
        static Op1fMemory first, second;
        first.bytes = 4096u;
        second.bytes = 2000000u;
        static Op1fAsk asks[3];
        asks[0].kind = OP1F_ASK_STAGE;
        asks[1].kind = OP1F_ASK_MEMORY; asks[1].what = &first;
        asks[2].kind = OP1F_ASK_MEMORY; asks[2].what = &second;
        cards[3].bytes = OP1F_CARD_LEVEL_4_BYTES;
        cards[3].level = 6;
        cards[3].asks = asks;
        cards[3].ask_count = 3;
        lost_bytes[0] = 300u * 1024u;                   // fx train holds 300 KB, maestro 1,000 bytes, zz lost a its first ask
        lost_bytes[1] = 1000u;
        lost_bytes[3] = 4096u;
        spare = 123456u;
        mock_ms = 2500u;
        CHECK(op1f_usage_events() == 0 && op1f_usage_event(0) == 0);
        op1f_usage_lost(3, OP1F_LOST_MEMORY, OP1F_LOST_KIND_MEMORY, 1, 0xffu);   // its second memory ask
        const Op1fUsageEvent* e = op1f_usage_event(0);
        CHECK(op1f_usage_events() == 1 && e != 0 && e->seq == 1u && e->seconds == 2u);
        CHECK(e->reason == OP1F_LOST_MEMORY && e->pack == 3u && e->kind == 6u && e->where[0] == 0);
        CHECK(e->asked == 2000000u && e->free == 123456u && e->total == 0 && e->to == 0);
        CHECK(e->count == 3u && strcmp(e->row[0].name, "fx train") == 0 && e->row[0].share == 300u && e->row[0].unit == 0);
        CHECK(strcmp(e->row[1].name, "zz lost a") == 0 && e->row[1].share == 4u && e->row[1].pack == 3u);
        CHECK(strcmp(e->row[2].name, "maestro") == 0 && e->row[2].share == 1u);
        mock_ms = 61000u;
        op1f_usage_lost(3, OP1F_LOST_ITS_MEMORY, 1, 0, 0xffu);                  // a stage of it, left aside for it
        e = op1f_usage_event(0);
        CHECK(e->host == 0xffu && e->seq == 2u && e->seconds == 61u && e->kind == 1u && e->asked == 2000000u && e->free == 123456u && e->count == 3u);
        op1f_usage_lost(1, OP1F_LOST_FORM, 1, 0, 200u);                        // a host it does not know: none
        op1f_usage_lost(2, OP1F_LOST_TOO_MANY, 1, 0, 0xffu);
        e = op1f_usage_event(0);
        CHECK(op1f_usage_events() == 4u && e->seq == 4u && e->reason == OP1F_LOST_TOO_MANY && e->pack == 2u && e->count == 0);
        CHECK(op1f_usage_event(1)->reason == OP1F_LOST_FORM && op1f_usage_event(1)->host == 0xffu && op1f_usage_event(1)->asked == 0 && op1f_usage_event(1)->count == 0);
        CHECK(op1f_usage_event(3)->seq == 1u && op1f_usage_event(4) == 0);
        op1f_usage_lost(0, OP1F_LOST_FORM, OP1F_LOST_KIND_MEMORY, 0, 0xffu);   // a fifth: the first gives way
        CHECK(op1f_usage_events() == 5u && op1f_usage_event(3)->seq == 2u && op1f_usage_event(0)->seq == 5u);
        op1f_usage_lost(OP1F_SLOTS_MOST, OP1F_LOST_FORM, 1, 0, 0xffu);         // a slot it does not know: none
        CHECK(op1f_usage_events() == 5u);
    }
    {
        CASE("base 77: SOUND BUDGET FULL: the guard's moment as shares of a block, largest first, the unit's rows by "
             "name (SOUND FX), THE REST, the part's pack holding its share; where by its place; its pack kept when "
             "seven rows are larger");
        fresh_start();
        mock_moment_slot = 0;
        mock_moment.live = 2;
        mock_moment.place = (u32)OP1F_USAGE_AT_EFFECT + 1u;
        mock_moment.total = 600000u;
        mock_moment.from = 20000u;
        mock_moment.to = 250000u;
        mock_moment.unit[0] = 100000u; mock_moment.unit[1] = 40000u; mock_moment.unit[2] = 30000u; mock_moment.unit[3] = 0;
        mock_moment.packs = 330000u;
        mock_moment.count = 2;
        mock_moment.slot[0] = 0; mock_moment.held[0] = 250000u;
        mock_moment.slot[1] = 1; mock_moment.held[1] = 80000u;
        op1f_usage_lost(0, OP1F_LOST_BUDGET, 2, 0, 1u);                       // run in the rack of slot 1
        const Op1fUsageEvent* e = op1f_usage_event(0);
        CHECK(e->reason == OP1F_LOST_BUDGET && e->kind == 2u && strcmp(e->where, "SYNTH 3") == 0 && e->host == 1u);
        CHECK(e->total == held_over(600000u) && e->from == held_over(20000u) && e->to == held_over(250000u));
        CHECK(e->count == 6u);
        CHECK(strcmp(e->row[0].name, "fx train") == 0 && e->row[0].unit == 0 && e->row[0].pack == 0 && e->row[0].share == e->to);
        u32 sum = 0, rest = 0, fx = 0;
        for (u32 i = 0; i < e->count; ++i) {
            sum += e->row[i].share;
            if (i > 0) CHECK(e->row[i - 1u].share >= e->row[i].share);
            if (strcmp(e->row[i].name, "THE REST") == 0 && e->row[i].unit && e->row[i].pack == 0xff) rest = e->row[i].share;
            if (strcmp(e->row[i].name, "SOUND FX") == 0 && e->row[i].unit) fx = e->row[i].share;
            CHECK(strcmp(e->row[i].name, "TAPE") != 0);  // a row of 0 left out
        }
        CHECK(rest == held_over(100000u) && fx == held_over(40000u));
        CHECK(sum + 3u >= e->total && sum <= e->total + 3u);
        fresh_start();                                  // seven rows larger than the part's own pack
        mock_moment_slot = 3;
        mock_moment.live = 8;
        mock_moment.place = (u32)OP1F_USAGE_AT_MASTER_FX + 1u;
        mock_moment.total = 2000000u;
        for (u32 r = 0; r < 4u; ++r) mock_moment.unit[r] = 100000u + r;
        mock_moment.count = 4;
        for (u32 j = 0; j < 3u; ++j) { mock_moment.slot[j] = j; mock_moment.held[j] = 200000u + j; }
        mock_moment.slot[3] = 3; mock_moment.held[3] = 5000u;
        mock_moment.packs = 605003u;
        op1f_usage_lost(3, OP1F_LOST_BUDGET, 1, 0, 0xffu);
        e = op1f_usage_event(0);
        CHECK(strcmp(e->where, "MASTER") == 0 && e->count == (u32)OP1F_MOMENT_ROWS);
        CHECK(e->row[7].pack == 3u && e->row[7].unit == 0 && strcmp(e->row[7].name, "zz lost a") == 0);
        CHECK(strcmp(e->row[0].name, "THE REST") == 0);  // 2,000,000 less the rest
        u32 drum = 0;
        for (u32 i = 0; i < e->count; ++i) if (strcmp(e->row[i].name, "DRUM") == 0) drum = 1;
        CHECK(drum);
        mock_moment_slot = 0xffffffffu;                 // no moment kept: pack, kind and reason alone
        op1f_usage_lost(2, OP1F_LOST_BUDGET, 5, 0, 0xffu);
        e = op1f_usage_event(0);
        CHECK(e->pack == 2u && e->kind == 5u && e->count == 0 && e->total == 0 && e->where[0] == 0);
    }
    {
        CASE("base 77: TOO SLOW: that call's block, the part's level before, the call, its pack's row; the limit asked "
             "by the unit's kind; where in an extra (a drum's) or not known");
        fresh_start();
        mock_slow_slot = 1;
        mock_slow.place = (u32)OP1F_USAGE_AT_EXTRA + 9u + 1u;
        mock_slow.whole = 700000u;
        mock_slow.from = 20000u;
        mock_slow.took = 300000u;
        op1f_usage_lost(1, OP1F_LOST_SLOW, 3, 0, 0xffu);
        const Op1fUsageEvent* e = op1f_usage_event(0);
        CHECK(mock_slow_least == (u32)OP1F_ENGINE_OFF);
        CHECK(strcmp(e->where, "DRUM") == 0 && e->total == held_over(700000u) && e->from == held_over(20000u) && e->to == held_over(300000u));
        CHECK(e->count == 2u && strcmp(e->row[0].name, "THE REST") == 0 && e->row[0].unit == 1u
              && e->row[0].share == e->total - e->to);                // the block's other work, largest first here
        CHECK(strcmp(e->row[1].name, "maestro") == 0 && e->row[1].share == e->to && e->row[1].pack == 1u);
        mock_slow.whole = 0;                                            // its block's whole not known: the pack's row alone
        op1f_usage_lost(1, OP1F_LOST_SLOW, 3, 0, 0xffu);
        CHECK(op1f_usage_event(0)->count == 1u && strcmp(op1f_usage_event(0)->row[0].name, "maestro") == 0);
        mock_slow.whole = 700000u;
        mock_slow.place = (u32)OP1F_USAGE_AT_EXTRA + 1u + 1u;
        op1f_usage_lost(1, OP1F_LOST_SLOW_PICK, 2, 0, 0xffu);
        CHECK(mock_slow_least == (u32)OP1F_STAGE_CYCLES_OFF && strcmp(op1f_usage_event(0)->where, "SYNTH 2") == 0);
        mock_slow.place = 0;
        op1f_usage_lost(1, OP1F_LOST_SLOW, 1, 0, 0xffu);
        CHECK(mock_slow_least == (u32)OP1F_STAGE_CYCLES_OFF && op1f_usage_event(0)->where[0] == 0);
        mock_slow.place = (u32)OP1F_USAGE_AT_AFTER + 1u;                // after the live render: a stage at the master
        op1f_usage_lost(1, OP1F_LOST_SLOW, 4, 0, 0xffu);
        CHECK(mock_slow_least == (u32)OP1F_ENGINE_OFF && strcmp(op1f_usage_event(0)->where, "MASTER") == 0);
        op1f_usage_lost(2, OP1F_LOST_SLOW, 3, 0, 0xffu);                       // no such call: no figures
        CHECK(op1f_usage_event(0)->count == 0 && op1f_usage_event(0)->to == 0);
    }
    {
        CASE("base 77: FREE counts each row's second heaviest block of the period: one stray heavy block holds no room "
             "back, two do; the stack's effect row is SOUND FX, where FX AND LFO");
        fresh_start();
        u32 busy = 0, sounds[1] = { 0 }, costs[1] = { 0 };
        u32 heavy[2] = { 0, 0 };
        auto run = [&](u32 from, u32 to) {
            for (u32 b = from; b < to; ++b) {
                op1f_usage_audio[1] = b;
                op1f_usage_live();
                op1f_usage_part_add(0, 60000, OP1F_USAGE_KIND_ENGINE);
                mock_record_last[0] = 160000; mock_record_last[1] = 40000; mock_record_last[2] = 30000; mock_record_last[3] = 20000;
                op1f_usage_block(3, 0, sounds, costs);
                busy += (b == heavy[0] || b == heavy[1]) ? 560000u : 300000u;
                op1f_usage_audio[0] = busy;
            }
        };
        run(512, 512u * 3u + 2u);
        next_period(1600000000u);
        u32 calm = stack.free;
        CHECK(calm >= 380u && calm <= 386u);            // 900 less the moment of 300,000 cycles: 517
        u32 fx = 0;
        for (u32 i = 0; i < stack.count; ++i)
            if (strcmp(stack.row[i].name, "SOUND FX") == 0 && strcmp(stack.row[i].where, "FX AND LFO") == 0 && stack.row[i].unit) fx = 1;
        CHECK(fx);
        for (u32 i = 0; i < stack.count; ++i)           // the unit's rows: at most 9 letters, PERFS's name column
            if (stack.row[i].unit) CHECK(strlen(stack.row[i].name) <= 9u);
        for (u32 r = 0; r < (u32)UNIT_ROWS; ++r) CHECK(strlen(unit_name(r, 8)) <= 9u && strlen(unit_name(r, 0)) <= 9u);
        heavy[0] = 1700;                                // one block of 560,000: a sound built
        run(512u * 3u + 2u, 1900);
        next_period(1600000000u);
        CHECK(stack.free == calm && op1f_sound_free() == calm);
        for (u32 i = 0; i < stack.count; ++i)           // MOST still shows the heaviest
            if (strcmp(stack.row[i].name, "THE REST") == 0) CHECK(stack.row[i].most >= 534u);
        heavy[0] = 1950; heavy[1] = 2010;               // two: the replay takes the second
        run(1900, 2100);
        next_period(1600000000u);
        CHECK(stack.free == 0u);
    }
    {
        CASE("base 77: a part's two heaviest blocks folded by two compares; the rows' ring and the watch for the guard");
        fresh_start();
        u32 sums[5] = { 300, 900, 500, 700, 100 };
        for (u32 b = 0; b < 5u; ++b) {
            op1f_usage_audio[1] = 10u + b;
            op1f_usage_part_add(1, sums[b], OP1F_USAGE_KIND_EFFECT);
        }
        op1f_usage_audio[1] = 20u;
        op1f_usage_part_add(1, 1, OP1F_USAGE_KIND_EFFECT);              // the last folded
        CHECK(op1f_usage_parts[0].most == 900u && op1f_usage_parts[0].second == 700u);
        u32 sounds[1] = { 0 }, costs[1] = { 0 };
        mock_record_last[0] = 11; mock_record_last[1] = 22; mock_record_last[2] = 33; mock_record_last[3] = 44;
        op1f_usage_audio[0] = 1000u;
        op1f_usage_audio[1] = 41u;
        op1f_usage_watch[0] = 42u;                      // the guard watches block 41
        op1f_usage_block(5, 0, sounds, costs);
        CHECK(op1f_usage_rows[1].block == 41u && op1f_usage_rows[1].live == 5u && op1f_usage_rows[1].row[3] == 44u);
        op1f_usage_audio[0] = 1000u + 650000u;
        op1f_usage_audio[1] = 42u;
        op1f_usage_block(5, 0, sounds, costs);
        CHECK(op1f_usage_watch[1] == 650000u && op1f_usage_rows[0].block == 42u && op1f_usage_rows[1].block == 41u);
    }
    // The blocks of the cases below: the live engine (fx train's part) in each, a pack's effect inside the sound's effect
    // and a master stage after the live render when asked; 300,000 cycles a block, the effect's on top.
    u32 busy = 0;
    auto blocks = [&](u32 from, u32 to, u32 live, u32 effect, u32 after) {
        u32 sounds[1] = { 0 }, costs[1] = { 0 };
        for (u32 b = from; b < to; ++b) {
            op1f_usage_audio[1] = b;
            op1f_usage_live();
            op1f_usage_part_add(0, 60000, OP1F_USAGE_KIND_ENGINE);
            if (effect) op1f_usage_part_add(1, effect, OP1F_USAGE_KIND_EFFECT);
            mock_record_last[0] = 160000; mock_record_last[1] = 40000u + effect; mock_record_last[2] = 30000; mock_record_last[3] = 20000;
            op1f_usage_block(live, 0, sounds, costs);
            if (after) op1f_usage_part_add(2, after, OP1F_USAGE_KIND_STAGE);
            busy += 300000u + effect;
            op1f_usage_audio[0] = busy;
        }
    };
    auto pack_row = [&](const char* where) -> const Op1fStackRow* {
        for (u32 i = 0; i < stack.count; ++i)
            if (!stack.row[i].unit && strcmp(stack.row[i].where, where) == 0) return &stack.row[i];
        return 0;
    };
    {
        CASE("base 77 review: a pack's effect off for a period, then back in the same place: it counts from 0 again "
             "(NOW and FREE), not from its old total");
        fresh_start();
        busy = 0;
        blocks(512, 512u * 3u + 2u, 3, 58050, 0);                      // the effect in the moment: 100 per mille
        next_period(1600000000u);
        const Op1fStackRow* fx = pack_row("EFFECT");
        CHECK(fx != 0 && fx->now > 0u && fx->peak == 100u);
        blocks(512u * 3u + 2u, 1700, 3, 0, 0);                          // off for a period: its place freed
        next_period(1600000000u);
        u32 keys = 0;
        for (u32 k = 0; k < (u32)OP1F_USAGE_PARTS; ++k)
            if (((op1f_usage_parts[k].key >> 16) & 0xffu) == (u32)OP1F_USAGE_KIND_EFFECT) ++keys;
        CHECK(keys == 0);
        fx = pack_row("EFFECT");
        CHECK(fx != 0 && fx->now == 0u && fx->peak == 100u);           // the moment's part, gone since
        u32 off = stack.free;
        blocks(1700, 1800, 3, 58050, 0);                                // back, fewer blocks than its old total
        next_period(1600000000u);
        fx = pack_row("EFFECT");
        CHECK(fx != 0 && fx->now > 0u && fx->peak == 100u);
        CHECK(stack.free + 90u <= off);                                 // counted in FREE again
    }
    {
        CASE("base 77, the unit's round: a pack's part that ran in a period and stopped before its close (a wagon walked "
             "past) is not in FREE at that close; one still running is");
        fresh_start();
        busy = 0;
        blocks(512, 512u * 3u + 2u, 3, 0, 0);                           // the moment, no effect
        next_period(1600000000u);
        u32 calm = stack.free;
        CHECK(calm >= 380u && calm <= 386u);
        blocks(512u * 3u + 2u, 1600, 3, 58050, 0);                      // the effect, 100 per mille, for 62 blocks
        blocks(1600, 1700, 3, 0, 0);                                    // then stopped, 100 blocks before the close
        next_period(1600000000u);
        const Op1fStackRow* fx = pack_row("EFFECT");
        CHECK(fx != 0 && fx->now > 0u);                                 // its row as before: it ran in the period
        CHECK(stack.free == calm && op1f_sound_free() == calm);         // FREE: not in it
        blocks(1700, 1800, 3, 58050, 0);                                // running at the close
        next_period(1600000000u);
        CHECK(stack.free + 90u <= calm && stack.free + 110u >= calm);
        blocks(1800, 1890, 3, 58050, 0);                                // stopped 10 blocks before the close: within
        blocks(1890, 1900, 3, 0, 0);                                    // STILL_BLOCKS, still counted
        next_period(1600000000u);
        CHECK(stack.free + 90u <= calm);
        blocks(1900, 1980, 3, 58050, 0);                                // 17 blocks: past them
        blocks(1980, 1997, 3, 0, 0);
        next_period(1600000000u);
        CHECK(stack.free == calm);
        u32 none[1] = { 0 };
        for (u32 b = 1997; b < 2100; ++b) {                             // a pack's engine resting between notes for
            op1f_usage_audio[1] = b;                                    // the period's last 40 blocks: still counted
            op1f_usage_live();
            if (b < 2060) op1f_usage_part_add(0, 60000, OP1F_USAGE_KIND_ENGINE);
            mock_record_last[0] = b < 2060 ? 160000u : 100000u;
            mock_record_last[1] = 40000; mock_record_last[2] = 30000; mock_record_last[3] = 20000;
            op1f_usage_block(3, 0, none, none);
            busy += b < 2060 ? 300000u : 240000u;                       // the block lighter by the engine's part
            op1f_usage_audio[0] = busy;
        }
        next_period(1600000000u);
        CHECK(stack.free == calm);
    }
    {
        CASE("base 77 review: a master stage after the live render is in its block's split: its PEAK, off THE REST, "
             "counted once in FREE, its where MASTER");
        fresh_start();
        busy = 0;
        blocks(512, 512u * 3u + 2u, 3, 0, 29025);                       // 50 per mille, after the live render
        next_period(1600000000u);
        const Op1fStackRow* stage = pack_row("MASTER");
        CHECK(stage != 0 && stage->peak == 50u && stage->now > 0u);
        u32 sum = 0;
        for (u32 i = 0; i < stack.count; ++i) sum += stack.row[i].peak;
        CHECK(sum == stack.total_peak && stack.total_peak == 517u);
        CHECK(stack.free >= 380u && stack.free <= 386u);                // as with no stage: inside the same 300,000
        CHECK(sa.rest_most == 0u);                                      // read at the period; the last block's rest:
        blocks(512u * 3u + 2u, 512u * 3u + 4u, 3, 0, 29025);
        CHECK(sa.rest_most == 300000u - (100000u + 40000u + 30000u + 20000u + 60000u) && sa.master_last == 30000u - 29025u);
    }
    {
        CASE("base 88: PEAK's sound is the sound in play, as NOW's (up to base 87 the moment's); base 77 review: the "
             "moment's age in seconds holds past 2^32 / 1522 blocks");
        fresh_start();
        busy = 0;
        CHECK(stack.peak_live == 0u);
        blocks(512, 512u * 3u + 2u, 3, 0, 0);                           // the moment on synth 4
        next_period(1600000000u);
        CHECK(stack.live == 3u && stack.peak_live == 3u);
        blocks(512u * 3u + 2u, 1700, 8, 0, 0);                          // the drum, no moment of its own yet
        next_period(1600000000u);
        CHECK(stack.live == 8u && stack.peak_live == 8u && stack.peak_age == 0u);
        blocks(1700, 2050, 3, 0, 0);                                    // back on synth 4: its moment as it was
        next_period(1600000000u);
        CHECK(stack.live == 3u && stack.peak_live == 3u && stack.total_peak == 517u);
        u32 at = sd.peak.block;
        op1f_usage_audio[1] = at + 689u;                                // a second
        next_period(1600000000u);
        CHECK(stack.peak_age == 1u);
        op1f_usage_audio[1] = at + 0x40000000u;                         // about 18 days
        next_period(1600000000u);
        CHECK(stack.peak_age >= 1558000u && stack.peak_age <= 1559300u);
        op1f_usage_audio[1] = at + 0xffffffffu;
        next_period(1600000000u);
        CHECK(stack.peak_age >= 6233000u && stack.peak_age <= 6235000u);
    }
    // Base 88's cases: blocks of a sound with its own engine and effect cost beside a tape and a master effect; the rest
    // of a block is 50,000 cycles (86 per mille).
    u32 at88 = 512, busy88 = 0;
    auto play = [&](u32 count, u32 live, u32 engine, u32 effect, u32 master, u32 tape) {
        u32 none[1] = { 0 };
        for (u32 k = 0; k < count; ++k, ++at88) {
            op1f_usage_audio[1] = at88;
            op1f_usage_live();
            mock_record_last[0] = engine; mock_record_last[1] = effect; mock_record_last[2] = master; mock_record_last[3] = tape;
            op1f_usage_block(live, 0, none, none);
            busy88 += engine + effect + master + tape + 50000u;
            op1f_usage_audio[0] = busy88;
        }
    };
    auto frames = [&](u32 count) { for (u32 k = 0; k < count; ++k) op1f_usage_frame(); };
    // As on the unit: the clock goes on with the blocks and a frame comes every twelve, so the periods close by themselves.
    // `ran` are packs' parts: at 0 before the live render (the master's), 1 in it, 2 after it.
    struct Part { u32 slot, cycles, kind, at; };
    u32 rest88 = 50000u;
    auto run = [&](u32 count, u32 live, u32 engine, u32 effect, u32 master, u32 tape, const std::vector<Part>& ran) {
        u32 none[1] = { 0 };
        for (u32 k = 0; k < count; ++k, ++at88) {
            op1f_usage_audio[1] = at88;
            u32 last[4] = { engine, effect, master, tape }, whole = engine + effect + master + tape + rest88;
            for (const Part& r : ran) {
                whole += r.cycles;
                if (r.at == 0) op1f_usage_part_add(r.slot, r.cycles, r.kind);
                if (r.at == 1) last[r.kind == OP1F_USAGE_KIND_ENGINE ? 0 : 1] += r.cycles;
                else if (r.at == 2 || r.kind == OP1F_USAGE_KIND_EFFECT) last[2] += r.cycles;
            }
            op1f_usage_live();
            for (const Part& r : ran) if (r.at == 1) op1f_usage_part_add(r.slot, r.cycles, r.kind);
            for (u32 i = 0; i < 4; ++i) if (i != 2) mock_record_last[i] = last[i];
            op1f_usage_block(live, 0, none, none);
            mock_record_last[2] = last[2];                              // the master's work comes after
            for (const Part& r : ran) if (r.at == 2) op1f_usage_part_add(r.slot, r.cycles, r.kind);
            busy88 += whole;
            op1f_usage_audio[0] = busy88;
            u32 before = mock_cycles;
            mock_cycles += 580498u;
            if (mock_cycles < before) ++mock_cycles_high;
            if (at88 % 12u == 0) op1f_usage_frame();
        }
    };
    auto about = [&](u32 free) { return op1f_sound_free() + 3u >= free && op1f_sound_free() <= free + 3u; };
    const u32 TENTH = 80;                                               // blocks: ANEW_BLOCKS and a frame
    auto start88 = [&]() { fresh_start(); at88 = 512; busy88 = 0; };
    const u32 SECONDS_4 = 2756;                                         // blocks in a period
    {
        CASE("base 88: a heavy synth holds no room back from a light drum; the tape and the master effect it played beside do");
        start88();                                                      // a heavy synth with the tape, then a light drum, in cycles
        play(SECONDS_4, 4, 217000, 47600, 12000, 123000);               // synth 5: 374, 82, 21 and the tape 212 per mille
        next_period(1600000000u);
        CHECK(stack.live == 4u && stack.total_peak >= 772u && stack.total_peak <= 776u);
        u32 heavy = stack.free;
        CHECK(heavy >= 124u && heavy <= 128u);
        mock_drum_built = 1;                                            // drum 2, the tape stopped
        play(1, 8, 8000, 24000, 12000, 8000);
        frames(1);
        CHECK(op1f_sound_free() == heavy && stack.live == 4u);          // not measured yet
        run(TENTH, 8, 8000, 24000, 12000, 8000, {});
        CHECK(stack.live == 8u);                                        // PERFS follows too
        CHECK(op1f_sound_free() >= 523u && op1f_sound_free() <= 527u);  // before the period's close: 900 less the master's 21,
                                                                        // the tape's 212, THE REST's 86, its own 14 and 41
        play(SECONDS_4, 8, 8000, 24000, 12000, 8000);
        next_period(1600000000u);
        CHECK(stack.live == 8u && stack.peak_live == 8u);
        CHECK(stack.free >= 523u && stack.free <= 527u && op1f_sound_free() == stack.free);
        u32 sum = 0, tape = 0;
        for (u32 i = 0; i < stack.count; ++i) {
            sum += stack.row[i].peak;
            if (strcmp(stack.row[i].name, "TAPE") == 0) tape = stack.row[i].peak;
        }
        CHECK(sum == stack.total_peak && tape == 212u);                 // PEAK shows the tape as FREE counts it
        CHECK(stack.total_peak + stack.free >= 898u && stack.total_peak + stack.free <= 902u);
        run(TENTH, 4, 5000, 47600, 12000, 8000, {});                    // back on synth 5, silent: its chord still counts
        CHECK(op1f_sound_free() >= 124u && op1f_sound_free() <= 128u);
        play(SECONDS_4, 4, 5000, 47600, 12000, 8000);
        next_period(1600000000u);
        CHECK(stack.free >= 124u && stack.free <= 128u);
    }
    {
        CASE("base 88: the period in which the sound changes: FREE is not held back by the sound before");
        start88();
        play(SECONDS_4, 0, 290000, 58000, 0, 0);
        next_period(1600000000u);
        play(1500, 0, 290000, 58000, 0, 0);                             // half the period still on synth 1
        play(1200, 2, 58000, 0, 0, 0);                                  // then synth 3, 100 per mille
        next_period(1600000000u);
        CHECK(stack.live == 2u && stack.free >= 711u && stack.free <= 716u);   // 900 less 100 and 86
        for (u32 i = 0; i < stack.count; ++i)                           // MOST still holds synth 1's
            if (strcmp(stack.row[i].name, "SYNTH") == 0) CHECK(stack.row[i].most == 500u);
    }
    {
        CASE("base 88: two drum sounds are two sounds");
        start88();
        mock_drum_built = 0;
        play(SECONDS_4, 8, 290000, 0, 0, 0);
        next_period(1600000000u);
        CHECK(stack.free >= 312u && stack.free <= 316u);
        mock_drum_built = 1;
        play(SECONDS_4, 8, 29000, 0, 0, 0);
        next_period(1600000000u);
        CHECK(stack.free >= 762u && stack.free <= 766u);
        CHECK(sa.peak[8].whole == 340000u && sa.peak[9].whole == 79000u);
    }
    {
        CASE("base 88: another engine on the sound: its moment is forgotten, the blocks the change took too");
        start88();
        play(600, 1, 290000, 58000, 0, 0);
        frames(1);
        play(SECONDS_4, 1, 290000, 58000, 0, 0);
        next_period(1600000000u);
        CHECK(stack.free >= 212u && stack.free <= 216u);
        mock_engine[1] = 7;
        play(12, 1, 290000, 58000, 0, 0);                               // a frame's blocks still the old engine's
        frames(SETTLE + 1);
        CHECK(sa.peak[1].whole == 0u && sa.top_n == 0u);
        play(SECONDS_4, 1, 58000, 58000, 0, 0);
        next_period(1600000000u);
        CHECK(stack.free >= 612u && stack.free <= 616u);
    }
    {
        CASE("base 88: another effect on the sound, seen by the base or told by a pack: its share is forgotten, the engine's "
             "stays; the master's effect the same");
        for (u32 told = 0; told < 2u; ++told) {
            start88();
            play(600, 1, 290000, 116000, 58000, 0);
            frames(1);
            play(SECONDS_4, 1, 290000, 116000, 58000, 0);
            next_period(1600000000u);
            CHECK(stack.free >= 12u && stack.free <= 16u);              // 500, 200, 100, 86
            play(200, 1, 5000, 0, 58000, 0);                            // the effect taken off, the keys let go
            if (told) op1f_sound_effect_new(&cards[0], 1); else mock_effect[1] = 5;
            frames(SETTLE + 1);
            CHECK(sa.peak[1].whole == 398000u && sa.peak[1].unit[U_EFFECT] == 0u);
            play(SECONDS_4, 1, 5000, 0, 58000, 0);
            next_period(1600000000u);
            CHECK(stack.free >= 212u && stack.free <= 216u);            // the engine's 500 still counted
            play(200, 1, 5000, 0, 0, 0);
            if (told) op1f_sound_effect_new(&cards[0], 16); else mock_effect[16] = 3;
            frames(SETTLE + 1);
            play(SECONDS_4, 1, 5000, 0, 0, 0);
            next_period(1600000000u);
            CHECK(stack.free >= 312u && stack.free <= 316u);
            op1f_sound_effect_new(&cards[0], 17);                                  // no such sound
            CHECK(sd.effect_new == 0u);
        }
    }
    {
        CASE("base 88: a share forgotten as a period ends: the close waits until the new one is measured, a second and a half at most");
        start88();
        play(600, 1, 290000, 116000, 0, 0);
        frames(1);
        play(SECONDS_4, 1, 290000, 116000, 0, 0);
        next_period(1600000000u);
        CHECK(stack.free >= 112u && stack.free <= 116u);                // 500, 200, 86
        play(SECONDS_4 - 8u, 1, 290000, 116000, 0, 0);
        op1f_sound_effect_new(&cards[0], 1);                                       // 200 taken off, 100 put on in its place
        play(8, 1, 290000, 58000, 0, 0);
        frames(SETTLE);
        next_period(1600000000u);                                       // the share goes in the frame the period would close
        CHECK(sa.peak[1].unit[U_EFFECT] == 0u && sa.anew_left == ANEW_BLOCKS);
        CHECK(stack.free >= 112u && stack.free <= 116u);                // not 314: nothing measured yet
        play(ANEW_BLOCKS, 1, 290000, 58000, 0, 0);
        next_period(0);
        CHECK(stack.free >= 212u && stack.free <= 216u);
        op1f_sound_effect_new(&cards[0], 1);
        frames(SETTLE);
        next_period(1600000000u);                                       // no block since: the sound stands still
        u32 closes = stack.count;
        stack.count = 0;
        next_period(ANEW_CYCLES - 1u);
        CHECK(stack.count == 0u);
        next_period(1u);
        CHECK(stack.count == closes);
    }
    {
        CASE("base 88: an effect changed on a sound not in play: its share stays counted until it plays and is measured");
        start88();
        play(SECONDS_4, 1, 290000, 116000, 0, 0);
        next_period(1600000000u);
        play(SECONDS_4, 2, 29000, 0, 0, 0);
        next_period(1600000000u);
        op1f_sound_effect_new(&cards[0], 1);
        frames(SETTLE + 3);
        CHECK(sa.peak[1].unit[U_EFFECT] == 116000u && sd.effect_new == 2u);
        run(TENTH, 1, 29000, 58000, 0, 0, {});                          // back on it, 100 per mille on now
        CHECK(about(114));                                              // held to the old share until the change is measured
        run(SETTLE * 12u + TENTH, 1, 29000, 58000, 0, 0, {});
        CHECK(about(214) && sd.effect_new == 0u);                       // 500, 86 and the 100 measured since
        run(1024, 1, 29000, 58000, 0, 0, {});
        CHECK(sa.peak[1].unit[U_EFFECT] == 58000u && sa.peak[1].unit[U_ENGINE] == 290000u);   // the moment has the new share
        play(SECONDS_4, 1, 29000, 58000, 0, 0);
        next_period(1600000000u);
        CHECK(stack.free >= 212u && stack.free <= 216u);
    }
    {
        CASE("base 88: a sound first played since the last close: its engine and effect count as measured, before its moment");
        start88();
        play(SECONDS_4, 1, 290000, 116000, 0, 0);
        next_period(1600000000u);
        run(TENTH, 3, 58000, 116000, 0, 0, {});
        CHECK(sa.peak[3].whole == 0u);
        CHECK(op1f_sound_free() >= 511u && op1f_sound_free() <= 516u);  // 900 less 100, 200 and THE REST's 86
    }
    // The review's sequences (2026-12-23). A pack's part of 1000 cycles is 1.7 per mille; THE REST is 86.
    const u32 FX = OP1F_USAGE_KIND_EFFECT, ENGINE = OP1F_USAGE_KIND_ENGINE, STAGE = OP1F_USAGE_KIND_STAGE;
    {
        CASE("base 88 review 1: a wagon turned from a heavy effect to a light one: the old one still plays for a dozen blocks "
             "after the change was told, and is forgotten all the same");
        start88();
        run(SECONDS_4 * 2, 1, 58000, 116000, 0, 0, {});
        CHECK(about(514));                                              // 100, 200, 86
        op1f_sound_effect_new(&cards[0], 1);
        run(130, 1, 58000, 116000, 0, 0, {});                           // nine frames' rest and more
        run(400, 1, 58000, 29000, 0, 0, {});
        CHECK(about(664));                                              // within the second: 100, 50, 86
        run(SECONDS_4 * 3, 1, 58000, 29000, 0, 0, {});
        CHECK(about(664));
    }
    {
        CASE("base 88 review 2: the master's train: a pack's effect and stage there made lighter, seen on every sound");
        start88();
        run(SECONDS_4 + 600, 1, 58000, 0, 0, 0, { { 0, 97000, FX, 0 }, { 0, 58000, STAGE, 2 }, { 2, 29000, STAGE, 2 } });
        run(SECONDS_4 + 600, 2, 116000, 0, 0, 0, { { 0, 97000, FX, 0 }, { 0, 58000, STAGE, 2 }, { 2, 29000, STAGE, 2 } });
        CHECK(about(297));                                              // 200, 167, 100, another pack's stage 50, 86
        op1f_sound_effect_new(&cards[0], 16);
        run(400, 2, 116000, 0, 0, 0, { { 0, 10000, FX, 0 }, { 0, 5800, STAGE, 2 }, { 2, 5800, STAGE, 2 } });
        CHECK(about(537));                                              // 200, 17, 10, the other pack's 50 held, 86
        run(400, 1, 58000, 0, 0, 0, { { 0, 10000, FX, 0 }, { 0, 5800, STAGE, 2 }, { 2, 5800, STAGE, 2 } });
        CHECK(about(637));
        run(SECONDS_4 * 2, 1, 58000, 0, 0, 0, { { 0, 10000, FX, 0 }, { 0, 5800, STAGE, 2 }, { 2, 5800, STAGE, 2 } });
        CHECK(about(637));
    }
    {
        CASE("base 88 review 3: an effect put on, another sound and back within the period: the figure has it on return");
        start88();
        run(SECONDS_4 + 600, 1, 290000, 0, 0, 0, {});
        run(SECONDS_4 + 600, 2, 58000, 0, 0, 0, {});
        run(600, 1, 290000, 0, 0, 0, {});
        CHECK(about(314));
        run(300, 1, 290000, 0, 0, 0, { { 1, 116000, FX, 1 } });         // a pack's effect the base was not told of
        run(200, 2, 58000, 0, 0, 0, {});
        CHECK(about(714));
        run(TENTH + 12, 1, 290000, 0, 0, 0, { { 1, 116000, FX, 1 } });
        CHECK(about(114));
    }
    {
        CASE("base 88 review 4: a pack's effect on the master put on beside another sound, and a pack's engine first played: in "
             "the figure as soon as the sound is");
        start88();
        run(SECONDS_4 + 600, 3, 58000, 0, 0, 0, {});
        run(SECONDS_4 + 600, 2, 58000, 0, 0, 0, {});
        run(300, 2, 58000, 0, 0, 0, { { 1, 116000, FX, 0 } });
        run(TENTH + 12, 3, 5000, 0, 0, 0, { { 1, 116000, FX, 0 } });
        CHECK(about(514));                                              // 100, 200, 86
        while (at88 % 512u > 100u) run(1, 3, 5000, 0, 0, 0, { { 1, 116000, FX, 0 } });   // no window ends below
        run(TENTH + 12, 5, 0, 0, 0, 0, { { 1, 116000, FX, 0 }, { 2, 174000, ENGINE, 1 } });
        CHECK(sa.peak[5].whole == 0u && about(314));                    // 300, 200, 86
    }
    {
        CASE("base 88: a pack's part begun anew for another sound keeps its heaviest block of the period for MOST");
        start88();
        run(SECONDS_4 + 600, 1, 58000, 0, 0, 0, { { 1, 29000, ENGINE, 1 } });
        while (mock_cycles - unit.began > 20u * 580498u) run(1, 1, 58000, 0, 0, 0, { { 1, 29000, ENGINE, 1 } });
        run(300, 1, 58000, 0, 0, 0, { { 1, 116000, ENGINE, 1 } });
        run(300, 2, 58000, 0, 0, 0, { { 1, 29000, ENGINE, 1 } });
        CHECK(pack_row("ENGINE") != 0 && pack_row("ENGINE")->most == 200u);
        while (mock_cycles - unit.began > 20u * 580498u) run(1, 2, 58000, 0, 0, 0, { { 1, 29000, ENGINE, 1 } });
        CHECK(pack_row("ENGINE") != 0 && pack_row("ENGINE")->most == 200u && about(664));   // 100, 50, 86
    }
    {
        CASE("base 88 review 5: another effect, then a lighter chord: the loud chord's engine stays counted beside it");
        start88();
        run(SECONDS_4 + 600, 1, 290000, 58000, 0, 0, {});
        mock_effect[1] = 4;
        run(400, 1, 290000, 116000, 0, 0, {});
        CHECK(about(114));                                              // 500, 200, 86
        run(SECONDS_4 * 2, 1, 185600, 116000, 0, 0, {});
        CHECK(about(114) && sa.peak[1].unit[U_ENGINE] == 290000u);
        mock_effect[1] = 5;                                             // and with the light chord right behind the change
        run(TENTH, 1, 185600, 116000, 0, 0, {});
        run(SECONDS_4, 1, 185600, 174000, 0, 0, {});
        CHECK(about(14) && sa.peak[1].unit[U_ENGINE] == 290000u);       // 500, 300, 86
    }
    {
        CASE("base 88 review 6: one pack's effect gives way to the same pack's lighter one, seen by the base (its ride) or told");
        for (u32 told = 0; told < 2u; ++told) {
            start88();
            run(SECONDS_4 + 600, 1, 58000, 0, 0, 0, { { 1, 116000, FX, 1 }, { 1, 58000, ENGINE, 1 } });
            CHECK(about(414));                                          // 100, 200, the same pack's engine 100, 86
            if (told) op1f_sound_effect_new(&cards[0], 1); else mock_effect[1] = 2u << 16;
            run(400, 1, 58000, 0, 0, 0, { { 1, 29000, FX, 1 } });       // its engine at rest: its share stays
            CHECK(about(564));
            run(SECONDS_4, 1, 58000, 0, 0, 0, { { 1, 29000, FX, 1 }, { 1, 58000, ENGINE, 1 } });
            CHECK(about(564));
        }
    }
    {
        CASE("base 88: THE REST beside the sound before does not count on the next one, and stays in MOST");
        start88();
        run(SECONDS_4 + 600, 2, 58000, 0, 0, 0, {});
        run(600, 1, 58000, 0, 0, 0, {});
        while (mock_cycles - unit.began > 20u * 580498u) run(1, 1, 58000, 0, 0, 0, {});
        rest88 = 108000u;                                               // 100 more of THE REST beside synth 2
        run(600, 1, 58000, 0, 0, 0, {});
        rest88 = 50000u;
        run(TENTH + 12, 2, 58000, 0, 0, 0, {});
        CHECK(about(714));
        for (u32 i = 0; i < stack.count; ++i)
            if (strcmp(stack.row[i].name, "THE REST") == 0) CHECK(stack.row[i].most >= 184u && stack.row[i].most <= 188u);
    }
    {
        CASE("base 88 second review A: a light chord beside a new heavy effect, while the change is still to be forgotten: the "
             "loud chord's engine stays in the moment");
        start88();
        run(SECONDS_4 + 600, 1, 174000, 29000, 0, 0, {});
        CHECK(about(464));                                              // 300, 50, 86
        for (u32 k = 0; k < 60u; ++k) {                                 // browsed for a second: two windows end meanwhile
            op1f_sound_effect_new(&cards[0], 1);
            run(12, 1, 87000, 145000, 0, 0, {});
        }
        run(1600, 1, 87000, 145000, 0, 0, {});
        CHECK(about(264));                                              // 300, 250, 86
        run(SECONDS_4 * 3, 1, 87000, 145000, 0, 0, {});
        CHECK(about(264) && sa.refill == 0u && sa.changing == 0u);
    }
    {
        CASE("base 88 second review B: two stray heavy blocks right after a change are gone with their period");
        start88();
        run(SECONDS_4 + 600, 1, 58000, 116000, 0, 0, {});
        op1f_sound_effect_new(&cards[0], 1);
        run(260, 1, 58000, 58000, 0, 0, {});
        run(2, 1, 58000, 232000, 0, 0, {});
        run(SECONDS_4 * 2 + 600, 1, 58000, 58000, 0, 0, {});
        CHECK(about(614));                                              // 100, 100, 86
    }
    {
        CASE("base 88 second review C: a knob turned without rest past the close's wait: the stack is made again once the new "
             "share is measured, whatever the frame of the close");
        for (u32 late = 0; late < 40u; ++late) {
            start88();
            run(SECONDS_4 + 600, 1, 58000, 0, 0, 0, {});
            while (mock_cycles - unit.began < 1500000000u) run(1, 1, 58000, 0, 0, 0, {});
            u32 periods = all.periods, rests = 2200000000u - late * 12u * 580498u;      // the knob rests that near the close
            while (mock_cycles - unit.began < rests && all.periods == periods) {
                op1f_sound_effect_new(&cards[0], 1);
                run(12, 1, 58000, 116000, 0, 0, {});
            }
            run(600, 1, 58000, 116000, 0, 0, {});
            CHECK(about(514));                                          // 100, 200, 86
        }
    }
    {
        CASE("base 88 second review E: a loud chord soon after a sound came into play counts before the period's close");
        start88();
        run(SECONDS_4 + 600, 2, 58000, 0, 0, 0, {});
        while (mock_cycles - unit.began > 20u * 580498u) run(1, 2, 58000, 0, 0, 0, {});
        u32 periods = all.periods;
        run(TENTH + 12, 1, 5800, 0, 0, 0, {});
        CHECK(about(804));                                              // 10, 86
        run(1100, 1, 174000, 0, 0, 0, {});
        CHECK(all.periods == periods && about(514));                    // 300, 86
    }
    {
        CASE("base 88 third look: a change just before the count of blocks goes round: the moment still takes the new share");
        start88();
        at88 = 0xffffffffu - 700u;
        run(100, 1, 290000, 58000, 0, 0, {});
        sa.peak[1].whole = 398000u; sa.peak[1].sound = 1; sa.peak[1].unit[U_ENGINE] = 290000u; sa.peak[1].unit[U_EFFECT] = 58000u;
        op1f_sound_effect_new(&cards[0], 1);
        run(3000, 1, 58000, 116000, 0, 0, {});
        CHECK(sa.refill == 0u && sa.changing == 0u && sa.peak[1].unit[U_EFFECT] == 116000u && sa.peak[1].unit[U_ENGINE] == 290000u);
    }
    {
        CASE("base 88 review 7: a period does not close between a change and its measure; a knob that never rests holds it a "
             "second and a half");
        start88();
        run(SECONDS_4 + 600, 1, 58000, 0, 0, 0, {});
        u32 periods = all.periods;
        while (mock_cycles - unit.began < 1600000000u - 40u * 580498u) run(1, 1, 58000, 0, 0, 0, {});
        op1f_sound_effect_new(&cards[0], 1);
        run(100, 1, 58000, 0, 0, 0, {});
        CHECK(all.periods == periods && about(714));
        run(300, 1, 58000, 116000, 0, 0, {});
        CHECK(all.periods == periods + 1u && about(514));
        for (u32 k = 0; k < 340u; ++k) {                                // turned on and on for six seconds
            op1f_sound_effect_new(&cards[0], 1);
            run(12, 1, 58000, 116000, 0, 0, {});
        }
        CHECK(all.periods == periods + 2u && about(514));
    }
    {
        CASE("base 88: the stack made between two closes leaves the period whole: NOW and MOST at the close, a pack's engine at "
             "rest since a close still counted");
        start88();
        run(SECONDS_4 + 600, 1, 58000, 0, 0, 0, { { 1, 116000, ENGINE, 1 } });
        while (mock_cycles - unit.began > 20u * 580498u) run(1, 1, 58000, 0, 0, 0, { { 1, 116000, ENGINE, 1 } });
        op1f_sound_effect_new(&cards[0], 1);
        run(400, 1, 58000, 29000, 0, 0, {});                            // no key since the close
        CHECK(about(464));                                              // 100, the engine's 200, 50, 86
        CHECK(op1f_usage_of(1)->parts == 0u && unit.began != mock_cycles);
        while (mock_cycles - unit.began > 20u * 580498u) run(1, 1, 58000, 29000, 0, 0, {});
        for (u32 i = 0; i < stack.count; ++i)
            if (strcmp(stack.row[i].name, "SYNTH") == 0) CHECK(stack.row[i].now >= 98u && stack.row[i].now <= 102u);
    }
    {
        CASE("base 88: a sound left and found with another engine; new peaks forget every sound");
        start88();
        play(600, 1, 290000, 0, 0, 58000);
        frames(1);
        play(1200, 2, 58000, 0, 0, 0);                                  // a whole window of its own among them
        frames(1);
        mock_engine[1] = 3;                                             // loaded while synth 3 plays
        frames(20);
        CHECK(sa.peak[1].whole == 398000u);
        play(1, 1, 5000, 0, 0, 0);
        frames(SETTLE + 1);
        CHECK(sa.peak[1].whole == 0u && sa.peak[2].whole != 0u && sa.tape_most == 58000u);
        play(SECONDS_4, 1, 5000, 0, 0, 0);
        op1f_usage_new_peaks();
        next_period(1600000000u);
        play(600, 1, 5000, 0, 0, 0);
        CHECK(sa.peak[2].whole == 0u && sa.tape_most == 0u && sa.peak[1].whole == 55000u);
    }
    {
        CASE("base 76: a card's sequencer ticks, the period's growth, across a wrap of the total");
        fresh_start();
        op1f_usage_seq[1] = 0xfffffff0u;
        unit.seq_at[1] = 0xfffffff0u;
        next_period(1600000000u);
        op1f_usage_seq[1] += 100u;                      // 100 ticks, wrapped
        op1f_usage_seq[2] += 7u;
        next_period(1600000000u);
        CHECK(op1f_usage_of(1)->seq_ticks == 100u);
        CHECK(op1f_usage_of(2)->seq_ticks == 7u);
        CHECK(op1f_usage_of(0)->seq_ticks == 0u);
        next_period(1600000000u);                       // not running: 0 again
        CHECK(op1f_usage_of(1)->seq_ticks == 0u);
    }
    if (failures == 0) printf("usage host test: ok, %d cases\n", cases);
    else printf("usage host test: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
