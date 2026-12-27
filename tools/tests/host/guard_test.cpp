// Host test of the base's guard (module/build_b76_guard.cpp, base 76): the block's time judged from the audio handler's
// counters, the eighth over block of a window and the part it switches off (the one that grew, else the heaviest), a
// tripped part never chosen again, a window change and a jump of the count, a taking-off within the block, another go,
// the snapshot handed to the red box, the part past the list's room, the lines at their widest. The audio handler's
// counters, the cards, the log and the red box are stand-ins. Built for a 32-bit target (the card header holds
// four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -DOP1F_GUARD_UNIT -I module tools/tests/host/guard_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_b76_guard.py runs it.
#define __attribute__(x)                                // Visual Studio's compiler has no inlining attributes
#include <cstdio>
#include <cstring>
#include <cstdarg>

typedef unsigned int u32;

enum { MOCK_SLOTS = 128, PREFIX = 36 };
static u32 verdicts[MOCK_SLOTS];                        // op1f_cards_verdict: 0 the card is used
static char lines[16][400];
static int levels[16];
static int line_count;
struct Told { u32 slot; const char* pack; u32 cycles; };
static Told told[MOCK_SLOTS * 2];
static int told_count;

#include "../../../module/build_r6e_card.h"
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H
#endif
#include "../../../module/build_r3_base.h"

Op1fCards2 op1f_cards_2;
static u32 mock_ms;
extern "C" unsigned op1f_ms() { return mock_ms; }
extern "C" int op1f_cards_verdict(unsigned slot) { return (int)verdicts[slot]; }
extern "C" void op1f_cards_lists() {}
extern "C" void op1f_log(int level, const char* file, int line, const char* format, ...) {
    (void)file; (void)line;
    va_list a;
    va_start(a, format);
    if (line_count < 16) {
        vsnprintf(lines[line_count], sizeof lines[0], format, a);
        levels[line_count] = level;
    }
    va_end(a);
    ++line_count;
}
extern "C" void op1f_lost_cycles(unsigned slot, const char* pack, unsigned cycles) {
    if (told_count < MOCK_SLOTS * 2) {
        told[told_count].slot = slot;
        told[told_count].pack = pack;
        told[told_count].cycles = cycles;
    }
    ++told_count;
}

#include "../../../module/build_b76_guard.cpp"

volatile unsigned op1f_usage_audio[3];                  // op1f_audio: the audio handler's cycles, blocks and longest block
Op1fUsageRows op1f_usage_rows[2];                       // base 77: the measuring unit's split of each block, by count & 1
volatile unsigned op1f_usage_watch[2];                  // the block the guard watches + 1, its whole
volatile unsigned op1f_usage_phase;                     // (count << 2) | phase around the live render
volatile unsigned op1f_usage_extra_now;                 // base 59's extra sound + 1 while it renders
static u32 rows_now[4], live_now, rows_on;              // base 77: written into op1f_usage_rows for each block of `blocks`

static int failures, cases;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
#define CASE(name) do { ++cases; printf("case: %s\n", name); } while (0)

static Op1fCard cards[4];
static const char* const NAMES[4] = { "fx train", "maestro", "lfo", "zz lost a" };
static Op1fGuardPart parts[PARTS_MOST + 2];
static Op1fGuardPart* const A = &parts[0];              // slot 0
static Op1fGuardPart* const B = &parts[1];              // slot 1
static Op1fGuardPart* const C = &parts[2];              // slot 1 too
static Op1fGuardPart* extra[2];                         // more parts called in every block of `blocks`, after C
static u32 extra_took[2];

static void fresh_start() {
    memset((void*)&guard, 0, sizeof guard);
    memset(&said, 0, sizeof said);
    memset(parts, 0, sizeof parts);
    for (u32 k = 0; k < PARTS_MOST + 2u; ++k) parts[k].slot = 2;
    A->slot = 0;
    B->slot = 1;
    C->slot = 1;
    op1f_usage_audio[0] = 1000000u;                     // whatever the handler counted before
    op1f_usage_audio[1] = 0;
    op1f_usage_audio[2] = 0;
    memset(verdicts, 0, sizeof verdicts);
    memset(&op1f_cards_2, 0, sizeof op1f_cards_2);
    memset(cards, 0, sizeof cards);
    op1f_cards_2.count = 4;
    for (u32 i = 0; i < 4; ++i) {
        strncpy(cards[i].name, NAMES[i], 15);
        op1f_cards_2.slots[i].card = &cards[i];
    }
    line_count = 0;
    told_count = 0;
    mock_ms = 5000;
    extra[0] = extra[1] = 0;
    extra_took[0] = extra_took[1] = 0;
    memset(op1f_usage_rows, 0, sizeof op1f_usage_rows);
    op1f_usage_watch[0] = op1f_usage_watch[1] = 0;
    op1f_usage_phase = 0;
    op1f_usage_extra_now = 0;
    memset(rows_now, 0, sizeof rows_now);
    live_now = 0;
    rows_on = 0;
}

// `many` blocks, each of `time` cycles: the calls of A, B and C (0: not called) on the sound's thread, then the
// handler's counters after the block.
static void blocks(u32 many, u32 time, u32 a, u32 b, u32 c) {
    for (u32 n = 0; n < many; ++n) {
        if (rows_on) {                                  // base 77: the measuring unit's split of this block
            u32 count = op1f_usage_audio[OP1F_AUDIO_COUNT];
            Op1fUsageRows* r = &op1f_usage_rows[count & 1u];
            r->block = count;
            r->live = live_now;
            for (u32 k = 0; k < 4u; ++k) r->row[k] = rows_now[k];
            op1f_usage_phase = count << 2 | (u32)OP1F_USAGE_PHASE_LIVE;   // the parts in the live render
        }
        if (a) op1f_guard_add(A, a);
        if (b) op1f_guard_add(B, b);
        if (c) op1f_guard_add(C, c);
        for (u32 k = 0; k < 2u; ++k)
            if (extra[k] && extra_took[k]) op1f_guard_add(extra[k], extra_took[k]);
        op1f_usage_audio[OP1F_AUDIO_BUSY] += time;
        op1f_usage_audio[OP1F_AUDIO_COUNT] += 1;
    }
}

// The count moved on to `block` with no part called (the busy cycles grow too).
static void jump_to(u32 block) {
    op1f_usage_audio[OP1F_AUDIO_BUSY] += (block - op1f_usage_audio[OP1F_AUDIO_COUNT]) * 300000u;
    op1f_usage_audio[OP1F_AUDIO_COUNT] = block;
}

static void frame() {
    line_count = 0;
    told_count = 0;
    op1f_guard_frame();
}

// A whole window before (window 0: blocks 0 to 511) at A, B and C's levels, then the count at block 512.
static void levels_set(u32 a, u32 b, u32 c) { blocks(512, 330000u, a, b, c); }

int main() {
    static_assert(sizeof(void*) == 4, "the card header's addresses are four bytes");
    {
        CASE("the line: 90 % of a block");
        CHECK(GUARD_LINE == 522448u);
        CHECK(BLOCK_CYCLES == 580498u);
    }
    {
        CASE("no block over: nothing; a block at the line is not over, one past it is");
        fresh_start();
        levels_set(300000u, 20000u, 0);
        blocks(600, 500000u, 300000u, 20000u, 0);
        blocks(20, GUARD_LINE, 300000u, 20000u, 0);
        CHECK(guard.over == 0 && guard.trips == 0 && A->tripped == 0 && B->tripped == 0);
        blocks(1, GUARD_LINE + 1u, 300000u, 20000u, 0);
        blocks(1, 300000u, 300000u, 20000u, 0);         // the block over judged at the next one's first call
        CHECK(guard.over == 1 && guard.most == GUARD_LINE + 1u);
        frame();
        CHECK(line_count == 0 && told_count == 0);
    }
    {
        CASE("seven blocks over in a window: nothing");
        fresh_start();
        levels_set(300000u, 20000u, 0);
        blocks(7, 560000u, 300000u, 250000u, 0);
        blocks(1, 330000u, 300000u, 20000u, 0);
        CHECK(guard.over == 7);
        CHECK(guard.trips == 0 && A->tripped == 0 && B->tripped == 0);
        frame();
        CHECK(line_count == 0 && told_count == 0);
    }
    {
        CASE("eight in a window: the part that grew goes, its means; not the heavier part that stayed steady");
        fresh_start();
        levels_set(300000u, 20000u, 0);
        CHECK(guard.over == 0);
        blocks(7, 560000u, 300000u, 250000u, 0);
        blocks(1, 570000u, 300000u, 250000u, 0);        // the longest
        blocks(1, 330000u, 300000u, 20000u, 0);
        CHECK(B->tripped == 250000u && B->from == 20000u);
        CHECK(A->tripped == 0 && A->from == 0);
        CHECK(guard.trips == 1 && guard.over == 0 && A->words[W_OVER] == 0 && B->words[W_OVER] == 0);
        frame();
        CHECK(line_count == 1 && levels[0] == 2);
        CHECK(strcmp(lines[0], "guard: the sound ran past 90% of its block eight times in a window (the most 570000 cycles of 580498): "
                               "a part of 'maestro' switched off, 250000 cycles a block in those blocks, 20000 before") == 0);
        printf("line: %s\n", lines[0]);
        frame();                                        // said once
        CHECK(line_count == 0 && told_count == 0);
    }
    {
        CASE("none grew: the heaviest goes; a growth under an eighth of its level is none");
        fresh_start();
        levels_set(300000u, 250000u, 0);
        blocks(8, 600000u, 330000u, 250000u, 0);        // A 30,000 above its 300,000: under 37,500
        blocks(1, 330000u, 300000u, 250000u, 0);
        CHECK(A->tripped == 330000u && A->from == 300000u && B->tripped == 0);
        fresh_start();
        levels_set(0, 1000u, 0);                        // and 2,000 cycles or less is none (blocks the packs' parts
        blocks(8, 524000u, 3000u, 2500u, 0);            // bring under the line): A from 0 grew 3,000; B grew 1,500
        blocks(1, 330000u, 3000u, 2500u, 0);
        CHECK(A->tripped == 3000u && A->from == 0 && B->tripped == 0);
        fresh_start();
        levels_set(0, 1000u, 0);
        blocks(8, 524000u, 1500u, 2500u, 0);            // A grew 1,500, B 1,500: none; B the heavier
        blocks(1, 330000u, 1500u, 2500u, 0);
        CHECK(B->tripped == 2500u && B->from == 1000u && A->tripped == 0);
    }
    {
        CASE("the unit's own sound over alone (the packs' parts small): no part goes, it is counted, its line once in ten seconds");
        fresh_start();
        levels_set(1000u, 2000u, 0);
        blocks(7, 600000u, 1000u, 2000u, 0);
        blocks(1, 600008u, 1000u, 2000u, 0);
        blocks(1, 330000u, 1000u, 2000u, 0);
        CHECK(A->tripped == 0 && B->tripped == 0 && guard.trips == 0);
        CHECK(guard.owns == 1 && guard.own_mean == 600001u && guard.own_packs == 3000u);
        CHECK(guard.over == 0 && guard.time == 0 && A->words[W_OVER] == 0 && B->words[W_OVER] == 0);
        frame();
        CHECK(line_count == 1 && levels[0] == 2 && told_count == 0);
        CHECK(strcmp(lines[0], "guard: the unit's own sound ran past 90% of its block eight times (600001 cycles a block, "
                               "the packs' parts 3000 of them): no pack part switched off") == 0);
        printf("line: %s\n", lines[0]);
        blocks(8, 610000u, 1000u, 2000u, 0);            // again, within ten seconds: counted, said later
        blocks(1, 330000u, 1000u, 2000u, 0);
        CHECK(guard.owns == 2 && A->tripped == 0 && B->tripped == 0);
        mock_ms += 9999u;
        frame();
        CHECK(line_count == 0);
        mock_ms += 1u;
        frame();
        CHECK(line_count == 1 && strstr(lines[0], "(610000 cycles a block, the packs' parts 3000 of them)") != 0);
        frame();
        CHECK(line_count == 0);
    }
    {
        CASE("the same blocks with a pack part whose going brings the mean under the line: that part goes");
        fresh_start();
        levels_set(1000u, 2000u, 0);
        blocks(8, 600000u, 1000u, 80000u, 0);           // 600,000 less 81,000: under 522,448
        blocks(1, 330000u, 1000u, 2000u, 0);
        CHECK(B->tripped == 80000u && B->from == 2000u && A->tripped == 0);
        CHECK(guard.owns == 0 && guard.trips == 1);
        frame();
        CHECK(line_count == 1 && strstr(lines[0], "a part of 'maestro' switched off, 80000 cycles") != 0);
    }
    {
        CASE("a part its unit already silenced (one call past its limit, tripped 0) is no candidate: the part still adding goes");
        fresh_start();
        levels_set(200000u, 5000u, 0);
        blocks(1, 600000u, 200000u, 300000u, 0);        // B's one call of 300,000 against its 5,000; then silent
        blocks(7, 600000u, 200000u, 0, 0);
        blocks(1, 330000u, 200000u, 0, 0);
        CHECK(B->tripped == 0);
        CHECK(A->tripped == 200000u && A->from == 200000u && guard.trips == 1);
        frame();
        CHECK(line_count == 1 && strstr(lines[0], "a part of 'fx train' switched off") != 0);
    }
    {
        CASE("no part added to the eighth over block: none goes, the count begins again, no line");
        fresh_start();
        Op1fGuardPart* D = &parts[3];                   // never added: its taking-offs are looks alone
        levels_set(300000u, 100000u, 0);
        blocks(7, 600000u, 300000u, 100000u, 0);
        op1f_guard_sub(D, 1u);                          // the eighth: no part's add in it
        op1f_usage_audio[OP1F_AUDIO_BUSY] += 600000u;
        op1f_usage_audio[OP1F_AUDIO_COUNT] += 1;
        op1f_guard_sub(D, 1u);                          // the look that judges it
        CHECK(A->tripped == 0 && B->tripped == 0 && guard.trips == 0 && guard.owns == 0);
        CHECK(guard.over == 0 && guard.time == 0 && A->words[W_OVER] == 0 && B->words[W_OVER] == 0);
        frame();
        CHECK(line_count == 0 && told_count == 0);
    }
    {
        CASE("a tripped part never chosen again; two trips between frames: two lines; all tripped: no trip");
        fresh_start();
        levels_set(300000u, 250000u, 0);
        blocks(8, 600000u, 300000u, 250000u, 0);
        blocks(1, 330000u, 300000u, 250000u, 0);
        CHECK(A->tripped == 300000u && B->tripped == 0);
        blocks(8, 600000u, 300000u, 250000u, 0);        // A still called before its unit switches it off
        blocks(1, 330000u, 0, 250000u, 0);
        CHECK(B->tripped == 250000u && B->from == 250000u && A->tripped == 300000u);
        CHECK(guard.trips == 2);
        frame();
        CHECK(line_count == 2);
        CHECK(strstr(lines[0], "a part of 'fx train' switched off, 300000 cycles a block in those blocks, 300000 before") != 0);
        CHECK(strstr(lines[1], "a part of 'maestro' switched off, 250000 cycles a block in those blocks, 250000 before") != 0);
        blocks(8, 600000u, 300000u, 250000u, 0);
        blocks(1, 330000u, 300000u, 250000u, 0);
        CHECK(guard.trips == 2 && guard.over == 0);
        frame();
        CHECK(line_count == 0 && told_count == 0);
    }
    {
        CASE("eight over blocks across a window change: nothing");
        fresh_start();
        levels_set(300000u, 20000u, 0);
        blocks(508, 330000u, 300000u, 20000u, 0);       // to block 1020
        CHECK(op1f_usage_audio[OP1F_AUDIO_COUNT] == 1020u);
        blocks(8, 560000u, 300000u, 250000u, 0);        // 1020 to 1023 in window 1, 1024 to 1027 in window 2
        blocks(1, 330000u, 300000u, 20000u, 0);
        CHECK(guard.over == 4 && guard.trips == 0 && B->tripped == 0 && A->tripped == 0);
        CHECK(B->words[W_OVER] == 4u * 250000u);
    }
    {
        CASE("a jump of the count (blocks with no part's call): no block judged");
        fresh_start();
        levels_set(300000u, 20000u, 0);
        for (u32 n = 0; n < 10u; ++n) {
            blocks(1, 560000u, 300000u, 250000u, 0);
            jump_to(op1f_usage_audio[OP1F_AUDIO_COUNT] + 1u);   // a block over in which no part was called
            op1f_usage_audio[OP1F_AUDIO_BUSY] += 260000u;
        }
        blocks(1, 330000u, 300000u, 20000u, 0);
        CHECK(guard.over == 0 && guard.trips == 0 && B->tripped == 0);
    }
    {
        CASE("a taking-off within the block: the part's sum without the run counted to another; a sub on a part never added does nothing");
        fresh_start();
        Op1fGuardPart* D = &parts[3];
        op1f_guard_sub(D, 5000u);
        CHECK(guard.parts == 0 && D->words[W_MARK] == 0);
        blocks(1, 300000u, 1000u, 1000u, 0);
        for (u32 n = 0; n < 8u; ++n) {
            op1f_guard_add(B, 100000u);                 // B ran inside A's rack
            op1f_guard_sub(A, 100000u);
            if (n == 0) CHECK(A->words[W_SUM] == 0u - 100000u);   // below 0 until A's add
            op1f_guard_add(A, 350000u);
            if (n == 0) CHECK(A->words[W_SUM] == 250000u);
            op1f_usage_audio[OP1F_AUDIO_BUSY] += 600000u;
            op1f_usage_audio[OP1F_AUDIO_COUNT] += 1;
        }
        blocks(1, 300000u, 1000u, 1000u, 0);
        CHECK(A->tripped == 250000u && A->from == 0 && B->tripped == 0);
        CHECK(guard.parts == 2);
    }
    {
        CASE("another go: tripped, from and the measures cleared, its place kept; it may go again");
        fresh_start();
        levels_set(300000u, 20000u, 0);
        blocks(8, 560000u, 300000u, 250000u, 0);
        blocks(1, 330000u, 300000u, 250000u, 0);
        CHECK(B->tripped == 250000u);
        u32 mark = B->words[W_MARK];
        op1f_guard_rearm(B);
        CHECK(B->tripped == 0 && B->from == 0 && B->words[W_MARK] == mark && mark == 2u);
        int cleared = 1;
        for (u32 k = 1; k < (u32)OP1F_GUARD_WORDS; ++k) if (B->words[k] != 0) cleared = 0;
        CHECK(cleared);
        blocks(8, 560000u, 300000u, 250000u, 0);
        blocks(1, 330000u, 300000u, 250000u, 0);
        CHECK(guard.parts == 2);
        CHECK(B->tripped == 250000u && B->from == 0 && A->tripped == 0);   // its level begun anew
        CHECK(guard.trips == 2);
    }
    {
        CASE("the snapshot to the red box: a slot's parts summed, the slots of 2 % of a block or more alone (11,610 told, "
             "11,609 not), 0 for one told before that held less, the card's name");
        fresh_start();
        Op1fGuardPart* E = &parts[3];                   // slot 2: 11,609 a block, under 2 %
        Op1fGuardPart* F = &parts[4];                   // slot 3: 11,610, its card not used: '?'
        F->slot = 3;
        verdicts[3] = 1;
        extra[0] = E;
        extra_took[0] = 11609u;
        extra[1] = F;
        extra_took[1] = 11610u;
        levels_set(300000u, 20000u, 50000u);
        blocks(8, 650000u, 300000u, 250000u, 50000u);
        blocks(1, 330000u, 300000u, 20000u, 50000u);
        CHECK(B->tripped == 250000u && C->tripped == 0 && A->tripped == 0 && E->tripped == 0 && F->tripped == 0);
        CHECK(guard.held[2] == 11609u && guard.held[3] == 11610u);
        frame();
        CHECK(told_count == 3);
        CHECK(told[0].slot == 0 && told[0].cycles == 300000u && told[0].pack == cards[0].name);
        CHECK(told[1].slot == 1 && told[1].cycles == 300000u && told[1].pack == cards[1].name);
        CHECK(told[2].slot == 3 && told[2].cycles == 11610u && strcmp(told[2].pack, "?") == 0);
        frame();
        CHECK(told_count == 0);
        extra_took[0] = extra_took[1] = 0;              // E and F silent
        blocks(8, 750000u, 300000u, 0, 400000u);        // the next trip: C grew; B switched off
        blocks(1, 330000u, 300000u, 0, 50000u);
        CHECK(C->tripped == 400000u && C->from == 50000u);
        frame();
        CHECK(told_count == 3);
        CHECK(told[0].slot == 0 && told[0].cycles == 300000u && told[1].slot == 1 && told[1].cycles == 400000u);
        CHECK(told[2].slot == 3 && told[2].cycles == 0);   // told before, nothing now: 0, no figure left over
    }
    {
        CASE("the 129th part is not guarded, said once; a part its unit cleared keeps its place");
        fresh_start();
        for (u32 k = 0; k < PARTS_MOST; ++k) op1f_guard_add(&parts[k], 10u);
        CHECK(guard.parts == PARTS_MOST);
        Op1fGuardPart* last = &parts[PARTS_MOST];
        op1f_guard_add(last, 600000u);
        CHECK(guard.parts == PARTS_MOST && last->words[W_MARK] == NOT_GUARDED && last->words[W_SUM] == 0);
        CHECK(guard.refused == 3u);
        op1f_guard_add(&parts[PARTS_MOST + 1], 10u);    // a 130th: the first refused is said
        CHECK(guard.refused == 3u);
        frame();
        CHECK(line_count == 1 && levels[0] == 2 && strcmp(lines[0], "guard: a part of 'lfo' is not guarded: the guard knows 128 parts at most") == 0);
        frame();
        CHECK(line_count == 0);
        memset(&parts[5].words, 0, sizeof parts[5].words);
        op1f_guard_add(&parts[5], 10u);
        CHECK(guard.parts == PARTS_MOST && parts[5].words[W_MARK] == 6u);
    }
    {
        CASE("every line at its widest under 260 characters with the log's prefix; trips written over are not said");
        fresh_start();
        memcpy(cards[1].name, "abcdefghijklmnop", 16);  // sixteen bytes, no 0
        guard.trip[0].slot = 1;
        guard.trip[0].tripped = 0xffffffffu;
        guard.trip[0].from = 0xffffffffu;
        guard.trip[0].most = 0xffffffffu;
        guard.trips = 1;
        guard.refused = 2;
        guard.own_mean = 0xffffffffu;
        guard.own_packs = 0xffffffffu;
        guard.owns = 1;
        frame();
        CHECK(line_count == 3);
        for (int k = 0; k < line_count && k < 16; ++k) {
            printf("line: %s (%u)\n", lines[k], (unsigned)strlen(lines[k]));
            CHECK(strlen(lines[k]) + PREFIX < 260u);
            if (k < 2) CHECK(strstr(lines[k], "'abcdefghijklmnop'") != 0);
        }
        CHECK(strstr(lines[2], "(4294967295 cycles a block, the packs' parts 4294967295 of them)") != 0);
        CHECK(strstr(lines[1], "(the most 4294967295 cycles of 580498)") != 0);
        fresh_start();
        for (u32 k = 0; k < 11u; ++k) {                 // eleven trips before a frame: the last eight said
            guard.trip[k & (TRIPS - 1u)].slot = 0;
            guard.trip[k & (TRIPS - 1u)].tripped = 1000u + k;
        }
        guard.trips = 11;
        frame();
        CHECK(line_count == 8);
        CHECK(strstr(lines[0], "switched off, 1003 cycles") != 0 && strstr(lines[7], "switched off, 1010 cycles") != 0);
    }
    {
        CASE("base 77: a trip keeps its moment: the blocks over's mean whole, the unit's rows of the measuring unit's split, "
             "the part's level and mean, the packs that held the most, the part's place in the live render");
        fresh_start();
        levels_set(300000u, 20000u, 0);
        rows_on = 1;
        live_now = 2;                                   // synth 3 in play
        rows_now[0] = 100000u; rows_now[1] = 40000u; rows_now[2] = 30000u; rows_now[3] = 8000u;
        blocks(7, 560000u, 300000u, 250000u, 0);
        blocks(1, 570000u, 300000u, 250000u, 0);
        blocks(1, 330000u, 300000u, 20000u, 0);
        CHECK(B->tripped == 250000u && guard.trips == 1);
        CHECK(guard.unit_over[0] == 0 && guard.unit_over[1] == 0);     // begun again with the count
        Op1fGuardMoment m;
        memset(&m, 0, sizeof m);
        CHECK(op1f_guard_moment(1, &m) == 1);
        CHECK(m.total == (7u * 560000u + 570000u) >> 3);
        CHECK(m.from == 20000u && m.to == 250000u);
        CHECK(m.unit[0] == 100000u && m.unit[1] == 40000u && m.unit[2] == 30000u && m.unit[3] == 8000u);
        CHECK(m.live == 2u && m.place == (u32)OP1F_USAGE_AT_ENGINE + 1u);
        CHECK(m.packs == 550000u);
        CHECK(m.count == 2u && m.slot[0] == 0u && m.held[0] == 300000u && m.slot[1] == 1u && m.held[1] == 250000u);
        CHECK(op1f_guard_moment(0, &m) == 0);           // no trip took a part of slot 0
        CHECK(op1f_guard_moment(1, &m) == 1 && m.to == 250000u);       // asked again: its newest
    }
    {
        CASE("base 77: two trips of one pack before its lines: their moments in their order, then the newest; the part's "
             "own pack kept among the heaviest when nine are heavier");
        fresh_start();
        levels_set(300000u, 20000u, 20000u);
        blocks(8, 560000u, 300000u, 250000u, 20000u);
        blocks(1, 330000u, 300000u, 20000u, 20000u);
        CHECK(B->tripped == 250000u && C->tripped == 0);
        blocks(8, 560000u, 300000u, 0, 240000u);        // B is called no more; C grows
        blocks(1, 330000u, 300000u, 0, 20000u);
        CHECK(C->tripped == 240000u && guard.trips == 2);
        Op1fGuardMoment m;
        CHECK(op1f_guard_moment(1, &m) == 1 && m.to == 250000u && m.from == 20000u);
        CHECK(op1f_guard_moment(1, &m) == 1 && m.to == 240000u);
        CHECK(op1f_guard_moment(1, &m) == 1 && m.to == 240000u);
        fresh_start();                                  // nine slots heavier than the part's own
        for (u32 k = 0; k < 9u; ++k) parts[3 + k].slot = 10u + k;
        for (u32 n = 0; n < 512u + 9u; ++n) {           // the nine steady from window 0; then eight blocks over
            for (u32 k = 0; k < 9u; ++k) op1f_guard_add(&parts[3 + k], 50000u + k * 1000u);
            if (n >= 512u) op1f_guard_add(A, 4000u);    // A grew from 0: it goes
            op1f_usage_audio[OP1F_AUDIO_BUSY] += n >= 512u ? 560000u : 330000u;
            op1f_usage_audio[OP1F_AUDIO_COUNT] += 1;
        }
        CHECK(A->tripped == 4000u);
        CHECK(op1f_guard_moment(0, &m) == 1 && m.count == 8u && m.slot[0] == 18u && m.held[0] == 58000u);
        CHECK(m.slot[7] == 0u && m.held[7] == 4000u);   // in the last place
    }
    {
        CASE("base 77: a call past the lowest one-call limit: its level, its place in an extra, its block's whole once "
             "the measuring unit gives it; a call under the limit asked of is none; another go forgets it");
        fresh_start();
        levels_set(300000u, 20000u, 0);
        CHECK(SLOW_LEAST == 120000u);
        u32 block = op1f_usage_audio[OP1F_AUDIO_COUNT];
        op1f_usage_extra_now = 4;                       // inside the extra of sound 4
        op1f_guard_add(B, 150000u);
        op1f_usage_extra_now = 0;
        CHECK(op1f_usage_watch[0] == block + 1u && op1f_usage_watch[1] == 0);
        Op1fGuardSlow g;
        memset(&g, 0, sizeof g);
        CHECK(op1f_guard_slow(1, (u32)OP1F_ENGINE_OFF, &g) == 1);
        CHECK(g.took == 150000u && g.from == 20000u && g.place == (u32)OP1F_USAGE_AT_EXTRA + 3u + 1u && g.whole == 0);
        op1f_usage_watch[1] = 700000u;                  // the measuring unit's whole of that block
        CHECK(op1f_guard_slow(1, (u32)OP1F_ENGINE_OFF, &g) == 1 && g.whole == 700000u);
        CHECK(op1f_guard_slow(1, (u32)OP1F_STAGE_CYCLES_OFF, &g) == 0);   // under a stage's limit
        CHECK(op1f_guard_slow(2, (u32)OP1F_ENGINE_OFF, &g) == 0);         // no part of slot 2 past it
        CHECK(op1f_guard_slow(0, (u32)OP1F_STAGE_CYCLES_OFF, &g) == 1 && g.took == 300000u && g.whole == 0);   // A's, not watched now
        blocks(3, 330000u, 300000u, 100000u, 0);        // calls under the limit move no watch
        CHECK(op1f_usage_watch[0] == block + 1u);
        CHECK(op1f_guard_slow(1, (u32)OP1F_ENGINE_OFF, &g) == 1 && g.took == 150000u);
        op1f_guard_rearm(B);
        CHECK(op1f_guard_slow(1, (u32)OP1F_ENGINE_OFF, &g) == 0);
    }
    if (failures == 0) printf("guard host test: ok, %d cases\n", cases);
    else printf("guard host test: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
