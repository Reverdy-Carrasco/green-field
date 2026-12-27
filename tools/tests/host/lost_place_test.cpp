// Host test of the base's lost-place box (module/build_b70_lost.cpp, base 70): each reason's words, three packs' lines
// then AND N MORE, a pack named once with the reason of its first ask lost, MOST HELD BY for one kind of shortage and
// for two (summed a pack, the packs the box names left out, none for the reasons that are no shortage, no line when no
// other pack holds any), the 8 s from the newest pack and their restart, a new box after the end, the box under the
// heap's notice LOW MEMORY and back at its corner, a held page drawn whole again when the box ends or moves, and a line
// cut at the screen's edge. Base 76: the measured cycles (set, the last kept, MOST HELD BY by them), and a pack's parts
// back in (out of op1f_lost_first and of the box when no reason is left, else the earliest still standing; a back on a
// pack the box does not name changes no line), the parts counted by slot and reason (a back leaves a reason another
// part still holds; the count a byte held at 255), and TOO SLOW for an effect or a wave. Base 85: TOO SLOW for a stage
// or an engine too (no UNTIL RESTART: every part switched off can come back from PERFS), and op1f_lost_can_back, PERFS's
// question whether a pack has such a part. The paint unit's words are a stand-in that records each call; the box's red
// is read from the canvas. Built for a 32-bit target (the card header holds four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/lost_place_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_lost_place.py runs it.
#include <cstdio>
#include <cstring>

typedef unsigned int u32;
typedef unsigned short u16;

// The stand-ins: the base's clock, the heap's notice, the cards unit's redraw, the paint unit's words.
static u32 now_ms;
static int notice_end;
static int redraws;
struct Said { int x, y, scale; unsigned colour; char text[200]; };
static Said said[16];
static int says;
extern "C" unsigned op1f_ms() { return now_ms; }
extern "C" int op1f_heap_notice_end() { return notice_end; }
extern "C" void op1f_cards_redraw_whole() { ++redraws; }
extern "C" int op1f_paint_text_base(void* canvas, int x, int y, const char* text, unsigned colour, int scale) {
    (void)canvas;
    int n = (int)strlen(text);
    if (says < 16) {
        Said* s = &said[says];
        s->x = x;
        s->y = y;
        s->scale = scale;
        s->colour = colour;
        snprintf(s->text, sizeof s->text, "%s", text);
    }
    ++says;
    return (n * 6 - 1) * scale;
}

// Base 77: the measuring unit's events, a stand-in that records each call.
struct Handed { u32 slot, why, kind, ask, host; };
static Handed handed[16];
static int hands;
extern "C" void op1f_usage_lost(unsigned slot, unsigned why, unsigned kind, unsigned ask, unsigned host) {
    if (hands < 16) {
        handed[hands].slot = slot;
        handed[hands].why = why;
        handed[hands].kind = kind;
        handed[hands].ask = ask;
        handed[hands].host = host;
    }
    ++hands;
}

#include "../../../module/build_b70_lost.cpp"

static int failures, cases;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
#define SAID(i, words) do { if (says <= (i) || strcmp(said[i].text, words) != 0) { ++failures; \
    printf("FAIL line %d: line %d is '%s', not '%s'\n", __LINE__, (int)(i), says > (i) ? said[i].text : "(none)", words); } } while (0)

static u16 canvas[480 * 256];
static u16 pixel(int x, int y) { return canvas[((u32)(479 - x) << 8) + (u32)y]; }
static void frame() {
    says = 0;
    memset(canvas, 0, sizeof canvas);
    op1f_lost_frame(canvas);
}
static void fresh_start() {                                         // a new start: nothing held, no box
    memset(&held, 0, sizeof held);
    memset(&box, 0, sizeof box);
    notice_end = 0;
    redraws = 0;
    now_ms = 1000;
    hands = 0;
}
static void passed(const char* name) {
    ++cases;
    printf("case: %s\n", name);
}

int main() {
    const u16 red = (u16)OP1F_COLOUR(0xe5, 0x28, 0x17), light = (u16)OP1F_COLOUR(0xff, 0xff, 0xff);

    // Each reason's words, the box at the heap notice's corner in its look.
    static const char* const words[] = { 0, "DUB IS OFF: SOUND BUDGET FULL", "DUB IS OFF: TOO MANY SOUND PACKS", "DUB IS OFF: NO MEMORY LEFT",
                                         "DUB IS OFF: ITS FILE IS NOT IN ORDER", "DUB IS OFF: TOO SLOW", "DUB IS OFF: NO MEMORY LEFT",
                                         "DUB IS OFF: TOO SLOW" };   // base 76: OP1F_LOST_SLOW_PICK; base 85: SLOW without UNTIL RESTART
    for (u32 why = OP1F_LOST_BUDGET; why <= OP1F_LOST_SLOW_PICK; ++why) {
        fresh_start();
        op1f_lost_add(2, "dub", why);
        frame();
        CHECK(says == 1);
        SAID(0, words[why]);
        CHECK(said[0].x == 34 && said[0].y == 6 && said[0].scale == 1 && said[0].colour == light);
        int wide = (int)strlen(words[why]) * 6 - 1 + 8;
        CHECK(pixel(30, 3) == red && pixel(29, 3) == 0 && pixel(30, 2) == 0);
        CHECK(pixel(30 + wide - 1, 3) == red && pixel(30 + wide, 3) == 0);
        CHECK(pixel(30, 3 + 13 - 1) == red && pixel(30, 3 + 13) == 0);
    }
    fresh_start();
    op1f_lost_add(2, "dub", 0);
    op1f_lost_add(2, "dub", OP1F_LOST_SLOW_PICK + 1);
    op1f_lost_add(OP1F_SLOTS_MOST, "dub", OP1F_LOST_BUDGET);
    frame();
    CHECK(!box.showing && says == 0 && pixel(30, 3) == 0);
    passed("each reason's words, in the LOW MEMORY notice's look and corner; no box for a reason or a slot it does not know");

    // Three packs' lines, then AND N MORE.
    fresh_start();
    op1f_lost_add(0, "alpha", OP1F_LOST_SLOW);
    op1f_lost_add(1, "beta", OP1F_LOST_FORM);
    op1f_lost_add(2, "gamma", OP1F_LOST_SLOW);
    frame();
    CHECK(says == 3);
    SAID(0, "ALPHA IS OFF: TOO SLOW");
    SAID(1, "BETA IS OFF: ITS FILE IS NOT IN ORDER");
    SAID(2, "GAMMA IS OFF: TOO SLOW");
    CHECK(said[1].y == 16 && said[2].y == 26);
    op1f_lost_add(3, "delta", OP1F_LOST_SLOW);
    op1f_lost_add(4, "epsilon", OP1F_LOST_SLOW);
    frame();
    CHECK(says == 4);
    SAID(2, "GAMMA IS OFF: TOO SLOW");
    SAID(3, "AND 2 MORE");
    CHECK(pixel(30, 3 + 4 * 10 - 3 + 6 - 1) == red && pixel(30, 3 + 4 * 10 - 3 + 6) == 0);
    for (u32 slot = 5; slot < 15; ++slot) op1f_lost_add(slot, "more", OP1F_LOST_SLOW);
    frame();
    CHECK(says == 4);
    SAID(3, "AND 12 MORE");
    passed("three packs' lines, then AND N MORE");

    // A pack named once, with the reason of its first ask lost; naming it again does not start the time again.
    fresh_start();
    op1f_lost_add(1, "dub", OP1F_LOST_FORM);
    now_ms = 5000;
    op1f_lost_add(1, "dub", OP1F_LOST_FORM);
    op1f_lost_add(1, "dub", OP1F_LOST_SLOW);
    op1f_lost_add(1, "dub", OP1F_LOST_ITS_MEMORY);
    frame();
    CHECK(says == 1 && box.count == 1 && box.until == 9000);
    SAID(0, "DUB IS OFF: ITS FILE IS NOT IN ORDER");
    passed("a pack named once, its first reason kept");

    // MOST HELD BY, one kind: the sound budget, the declared cycles summed a pack, the pack the box names left out.
    fresh_start();
    op1f_lost_hold(5, "drone", 40000, 0);
    op1f_lost_hold(6, "dub", 80000, 0);
    op1f_lost_hold(7, "tiny", 1000, 0);
    op1f_lost_hold(2, "heavy", 100000, 0);
    op1f_lost_hold(6, "dub", 10000, 0);
    op1f_lost_hold(8, "big", 0, 30u << 20);
    op1f_lost_add(2, "heavy", OP1F_LOST_BUDGET);
    frame();
    CHECK(says == 2);
    SAID(0, "HEAVY IS OFF: SOUND BUDGET FULL");
    SAID(1, "MOST HELD BY DUB, DRONE");
    now_ms += 8000;
    frame();
    op1f_lost_add(2, "heavy", OP1F_LOST_TOO_MANY);                  // the stages' count: the same holders
    frame();
    SAID(0, "HEAVY IS OFF: TOO MANY SOUND PACKS");
    SAID(1, "MOST HELD BY DUB, DRONE");
    // The memory: the bytes given, the pack named left out.
    fresh_start();
    op1f_lost_hold(5, "drone", 40000, 1u << 20);
    op1f_lost_hold(8, "big", 0, 30u << 20);
    op1f_lost_hold(3, "sampler", 0, 32u << 20);
    op1f_lost_hold(9, "small", 0, 4096);
    op1f_lost_add(3, "sampler", OP1F_LOST_MEMORY);
    frame();
    CHECK(says == 2);
    SAID(0, "SAMPLER IS OFF: NO MEMORY LEFT");
    SAID(1, "MOST HELD BY BIG, DRONE");
    // One pack holds: one name.
    fresh_start();
    op1f_lost_hold(5, "drone", 40000, 0);
    op1f_lost_add(2, "heavy", OP1F_LOST_BUDGET);
    frame();
    CHECK(says == 2);
    SAID(1, "MOST HELD BY DRONE");
    // No other pack holds any: no line; a holding told while the box shows joins it at the next frame.
    fresh_start();
    op1f_lost_hold(2, "heavy", 100000, 0);
    op1f_lost_add(2, "heavy", OP1F_LOST_BUDGET);
    frame();
    CHECK(says == 1);
    op1f_lost_hold(4, "late", 3000, 0);
    frame();
    CHECK(says == 2);
    SAID(1, "MOST HELD BY LATE");
    // No such line for the reasons that are no shortage.
    fresh_start();
    op1f_lost_hold(5, "drone", 40000, 1u << 20);
    op1f_lost_add(1, "slow", OP1F_LOST_SLOW);
    op1f_lost_add(2, "odd", OP1F_LOST_FORM);
    op1f_lost_add(3, "waited", OP1F_LOST_ITS_MEMORY);
    frame();
    CHECK(says == 3);
    SAID(2, "WAITED IS OFF: NO MEMORY LEFT");
    passed("MOST HELD BY with one kind: summed a pack, the named packs left out, one name, none, not for the others");

    // Two kinds: the budget and the memory both ran out.
    fresh_start();
    op1f_lost_hold(5, "drone", 40000, 1u << 20);
    op1f_lost_hold(6, "dub", 90000, 0);
    op1f_lost_hold(8, "big", 0, 30u << 20);
    op1f_lost_add(3, "sampler", OP1F_LOST_MEMORY);
    op1f_lost_add(2, "heavy", OP1F_LOST_BUDGET);
    frame();
    CHECK(says == 4);
    SAID(0, "SAMPLER IS OFF: NO MEMORY LEFT");
    SAID(1, "HEAVY IS OFF: SOUND BUDGET FULL");
    SAID(2, "SOUND MOST HELD BY DUB, DRONE");
    SAID(3, "MEMORY MOST HELD BY BIG, DRONE");
    // A pack named for the budget whose memory is refused after: still named once, both lines, the time started again.
    fresh_start();
    op1f_lost_hold(5, "drone", 40000, 1u << 20);
    op1f_lost_add(2, "heavy", OP1F_LOST_BUDGET);
    frame();
    CHECK(says == 2 && box.until == 9000);
    SAID(1, "MOST HELD BY DRONE");
    now_ms = 3000;
    op1f_lost_add(2, "heavy", OP1F_LOST_MEMORY);
    frame();
    CHECK(says == 3 && box.count == 1 && box.until == 11000);
    SAID(0, "HEAVY IS OFF: SOUND BUDGET FULL");
    SAID(1, "SOUND MOST HELD BY DRONE");
    SAID(2, "MEMORY MOST HELD BY DRONE");
    // A stage whose memory was left aside for its form says no shortage of memory.
    fresh_start();
    op1f_lost_hold(5, "drone", 40000, 1u << 20);
    op1f_lost_add(2, "odd", OP1F_LOST_FORM);
    op1f_lost_add(2, "odd", OP1F_LOST_ITS_MEMORY);
    frame();
    CHECK(says == 1);
    passed("MOST HELD BY with two kinds, SOUND and MEMORY");

    // The 8 s, from the newest pack named; a pack named while it shows starts them again.
    fresh_start();
    op1f_lost_add(0, "alpha", OP1F_LOST_SLOW);
    frame();
    now_ms = 8999;
    frame();
    CHECK(box.showing && says == 1 && pixel(30, 3) == red);
    now_ms = 9000;
    frame();
    CHECK(!box.showing && says == 0 && pixel(30, 3) == 0 && redraws == 1);
    frame();
    CHECK(says == 0 && redraws == 1);
    fresh_start();
    op1f_lost_add(0, "alpha", OP1F_LOST_SLOW);
    frame();
    now_ms = 5000;
    op1f_lost_add(1, "beta", OP1F_LOST_SLOW);
    now_ms = 12999;
    frame();
    CHECK(box.showing && says == 2 && redraws == 0);
    now_ms = 13000;
    frame();
    CHECK(!box.showing && says == 0 && redraws == 1);
    // A pack named after the end has a box of its own.
    now_ms = 20000;
    op1f_lost_add(2, "gamma", OP1F_LOST_FORM);
    frame();
    CHECK(says == 1);
    SAID(0, "GAMMA IS OFF: ITS FILE IS NOT IN ORDER");
    // A pack named once the time is up, before the frame that ends the box: a box of its own too.
    now_ms = 28000;
    op1f_lost_add(3, "delta", OP1F_LOST_SLOW);
    CHECK(redraws == 2);
    frame();
    CHECK(says == 1);
    SAID(0, "DELTA IS OFF: TOO SLOW");
    passed("the 8 s from the newest pack, started again by a pack that joins, a new box after the end");

    // The box under the heap's notice LOW MEMORY while it is up, back at its corner after; a held page drawn whole again
    // when it moves.
    fresh_start();
    notice_end = 3 + 13;                                            // the heap's NOTICE_TOP + NOTICE_TALL
    op1f_lost_add(0, "alpha", OP1F_LOST_SLOW);
    frame();
    CHECK(pixel(30, 18) == red && pixel(30, 17) == 0 && pixel(30, 3) == 0 && said[0].y == 21 && redraws == 0);
    notice_end = 0;
    frame();
    CHECK(pixel(30, 3) == red && said[0].y == 6 && redraws == 1);
    frame();
    CHECK(redraws == 1);
    notice_end = 16;
    frame();
    CHECK(pixel(30, 18) == red && said[0].y == 21 && redraws == 2);
    passed("the box under LOW MEMORY, back at its corner after it, a held page drawn again when it moves");

    // Base 76: what the stages hold by measure, set and not added; MOST HELD BY by it; the declared cycles no more.
    fresh_start();
    op1f_lost_cycles(5, "drone", 40000);
    op1f_lost_cycles(5, "drone", 30000);
    CHECK(held.cycles[5] == 30000);
    op1f_lost_hold(5, "drone", 100000, 0);                          // declared, after the measure: not counted
    CHECK(held.cycles[5] == 30000);
    op1f_lost_hold(8, "big", 200000, 0);                            // declared, then measured: the measure
    op1f_lost_cycles(8, "big", 1000);
    CHECK(held.cycles[8] == 1000);
    fresh_start();
    op1f_lost_cycles(5, "drone", 90000);
    op1f_lost_cycles(6, "dub", 50000);
    op1f_lost_cycles(7, "tiny", 10000);
    op1f_lost_add(2, "heavy", OP1F_LOST_BUDGET);
    frame();
    CHECK(says == 2);
    SAID(1, "MOST HELD BY DRONE, DUB");
    op1f_lost_cycles(5, "drone", 5000);                             // it held the most; now it holds less: not named
    CHECK(box.changed == 1);
    frame();
    CHECK(says == 2);
    SAID(1, "MOST HELD BY DUB, TINY");
    passed("base 76: the measured cycles set, the last kept; MOST HELD BY follows them; the declared ones no more");

    // Base 76: back for the only reason: out of op1f_lost_first and out of the box, the next pack moving up.
    fresh_start();
    op1f_lost_cycles(9, "drone", 40000);
    op1f_lost_add(0, "alpha", OP1F_LOST_SLOW);
    op1f_lost_add(1, "beta", OP1F_LOST_BUDGET);
    op1f_lost_add(2, "gamma", OP1F_LOST_FORM);
    op1f_lost_add(3, "delta", OP1F_LOST_SLOW);
    op1f_lost_add(4, "epsilon", OP1F_LOST_SLOW);
    frame();
    CHECK(says == 5);
    SAID(1, "BETA IS OFF: SOUND BUDGET FULL");
    SAID(3, "AND 2 MORE");
    SAID(4, "MOST HELD BY DRONE");
    CHECK(op1f_lost_first(1) == OP1F_LOST_BUDGET);
    now_ms = 3000;
    op1f_lost_back(1, OP1F_LOST_BUDGET);
    CHECK(op1f_lost_first(1) == 0 && box.count == 4 && box.until == 9000);   // the time not started again
    frame();
    CHECK(says == 4 && redraws == 1);                               // shorter: a held page drawn whole again
    SAID(0, "ALPHA IS OFF: TOO SLOW");
    SAID(1, "GAMMA IS OFF: ITS FILE IS NOT IN ORDER");
    SAID(2, "DELTA IS OFF: TOO SLOW");
    SAID(3, "AND 1 MORE");                                           // the sound budget's line gone with the pack
    op1f_lost_back(0, OP1F_LOST_SLOW);
    op1f_lost_back(2, OP1F_LOST_FORM);
    op1f_lost_back(3, OP1F_LOST_SLOW);
    frame();
    CHECK(says == 1 && box.showing && redraws == 2);
    SAID(0, "EPSILON IS OFF: TOO SLOW");
    op1f_lost_back(4, OP1F_LOST_SLOW);                              // it names no pack: it ends, with its redraw
    CHECK(!box.showing && redraws == 3);
    frame();
    CHECK(says == 0 && pixel(30, 3) == 0 && redraws == 3);
    now_ms = 4000;
    op1f_lost_add(1, "beta", OP1F_LOST_BUDGET);                     // named again later: its line again, its own time
    frame();
    CHECK(says == 2 && box.until == 12000 && op1f_lost_first(1) == OP1F_LOST_BUDGET);
    SAID(0, "BETA IS OFF: SOUND BUDGET FULL");
    SAID(1, "MOST HELD BY DRONE");
    passed("base 76: back for the only reason, out of the box and of op1f_lost_first, the next moved up, the box ended");

    // Base 76: back for one of two reasons: the other stands, first; the earliest still standing, not the lowest.
    fresh_start();
    op1f_lost_hold(5, "drone", 0, 1u << 20);
    op1f_lost_add(2, "dub", OP1F_LOST_MEMORY);
    op1f_lost_add(2, "dub", OP1F_LOST_SLOW);
    frame();
    CHECK(says == 2);
    SAID(0, "DUB IS OFF: NO MEMORY LEFT");
    SAID(1, "MOST HELD BY DRONE");
    op1f_lost_back(2, OP1F_LOST_MEMORY);
    CHECK(op1f_lost_first(2) == OP1F_LOST_SLOW && box.showing && box.count == 1);
    frame();
    CHECK(says == 1);
    SAID(0, "DUB IS OFF: TOO SLOW");
    fresh_start();
    op1f_lost_add(2, "dub", OP1F_LOST_SLOW);
    op1f_lost_add(2, "dub", OP1F_LOST_FORM);
    op1f_lost_add(2, "dub", OP1F_LOST_BUDGET);
    op1f_lost_add(2, "dub", OP1F_LOST_FORM);                        // a reason told twice: two parts lost for it, kept once in the order
    op1f_lost_back(2, OP1F_LOST_FORM);
    CHECK(op1f_lost_first(2) == OP1F_LOST_SLOW && standing_has(held.standing[2], OP1F_LOST_FORM));   // one part still lost for it
    op1f_lost_back(2, OP1F_LOST_FORM);
    CHECK(op1f_lost_first(2) == OP1F_LOST_SLOW && !standing_has(held.standing[2], OP1F_LOST_FORM));
    frame();
    SAID(0, "DUB IS OFF: TOO SLOW");                  // its own reason stands: its line as it was
    op1f_lost_add(2, "dub", OP1F_LOST_FORM);
    op1f_lost_back(2, OP1F_LOST_SLOW);
    CHECK(op1f_lost_first(2) == OP1F_LOST_BUDGET);                  // the earliest left, before FORM told again
    frame();
    SAID(0, "DUB IS OFF: SOUND BUDGET FULL");
    op1f_lost_back(2, OP1F_LOST_BUDGET);
    CHECK(op1f_lost_first(2) == OP1F_LOST_FORM && box.showing);
    op1f_lost_back(2, OP1F_LOST_FORM);
    CHECK(op1f_lost_first(2) == 0 && !box.showing);
    passed("base 76: back for one of two reasons leaves the other first, the earliest still standing");

    // Base 76: a back on a pack the box does not name, or for a reason it did not lose a part for, changes no line.
    fresh_start();
    op1f_lost_add(6, "earlier", OP1F_LOST_FORM);
    now_ms = 20000;
    frame();                                                        // its box ended
    CHECK(!box.showing && redraws == 1);
    op1f_lost_cycles(9, "drone", 40000);
    op1f_lost_add(0, "alpha", OP1F_LOST_BUDGET);
    frame();
    CHECK(says == 2 && !box.changed);
    op1f_lost_back(6, OP1F_LOST_FORM);                              // not named in this box
    op1f_lost_back(0, OP1F_LOST_SLOW);                              // not lost for it
    op1f_lost_back(7, OP1F_LOST_BUDGET);                            // never lost
    op1f_lost_back(OP1F_SLOTS_MOST, OP1F_LOST_BUDGET);
    op1f_lost_back(0, 0);
    op1f_lost_back(0, OP1F_LOST_SLOW_PICK);                         // a reason it knows, not lost for it
    op1f_lost_back(0, OP1F_LOST_SLOW_PICK + 1);
    CHECK(!box.changed && box.count == 1 && redraws == 1 && op1f_lost_first(6) == 0 && op1f_lost_first(0) == OP1F_LOST_BUDGET);
    frame();
    CHECK(says == 2 && redraws == 1);
    SAID(0, "ALPHA IS OFF: SOUND BUDGET FULL");
    SAID(1, "MOST HELD BY DRONE");
    passed("base 76: a back on a pack not named, or for a reason not lost, changes no line");

    // Base 76: the parts counted by slot and reason. A pack with an engine off for the budget (until the next start) and
    // an effect off for it too: the effect back at a pick leaves the reason standing, the box naming the pack, until
    // every part lost for it is back. A back for the effect's one-call reason (too slow until a pick) is its own.
    fresh_start();
    op1f_lost_add(4, "both", OP1F_LOST_BUDGET);                    // the engine
    op1f_lost_add(4, "both", OP1F_LOST_BUDGET);                    // an effect at a place
    op1f_lost_add(4, "both", OP1F_LOST_SLOW_PICK);                 // a wave, one call over the limit
    frame();
    SAID(0, "BOTH IS OFF: SOUND BUDGET FULL");
    op1f_lost_back(4, OP1F_LOST_BUDGET);                            // the effect picked again
    CHECK(op1f_lost_first(4) == OP1F_LOST_BUDGET && box.showing && box.count == 1 && !box.changed);
    frame();
    SAID(0, "BOTH IS OFF: SOUND BUDGET FULL");
    op1f_lost_back(4, OP1F_LOST_SLOW_PICK);                         // the wave picked again
    CHECK(op1f_lost_first(4) == OP1F_LOST_BUDGET && box.count == 1);
    op1f_lost_back(4, OP1F_LOST_BUDGET);                            // a back more than were lost: the count stays at 0
    op1f_lost_back(4, OP1F_LOST_BUDGET);
    CHECK(op1f_lost_first(4) == 0 && held.count[4][OP1F_LOST_BUDGET] == 0 && !box.showing);
    fresh_start();
    for (u32 k = 0; k < 300u; ++k) op1f_lost_add(5, "many", OP1F_LOST_SLOW_PICK);   // held at 255, never wrapped to 0
    CHECK(held.count[5][OP1F_LOST_SLOW_PICK] == 255);
    frame();
    SAID(0, "MANY IS OFF: TOO SLOW");
    for (u32 k = 0; k < 254u; ++k) op1f_lost_back(5, OP1F_LOST_SLOW_PICK);
    CHECK(op1f_lost_first(5) == OP1F_LOST_SLOW_PICK && box.showing);
    op1f_lost_back(5, OP1F_LOST_SLOW_PICK);
    CHECK(op1f_lost_first(5) == 0 && !box.showing);
    passed("base 76: the parts counted by slot and reason: a back leaves a reason another part holds; a byte held, never wrapped");

    // A line cut at the screen's edge: 73 characters at most, the box's right edge inside the 480 columns.
    CHECK(CHARS_MOST == 73);
    {
        char text[101];
        memset(text, 'x', 100);
        text[100] = 0;
        char line[CHARS_MOST + 1];
        Writer w = { line, 0 };
        put(&w, "and ", ~0u);
        put(&w, text, ~0u);
        CHECK(w.n == 73 && strlen(line) == 73 && line[0] == 'A' && line[4] == 'X' && line[72] == 'X');
        put(&w, "more", ~0u);
        CHECK(w.n == 73 && strlen(line) == 73);
        fresh_start();
        op1f_lost_add(0, "alpha", OP1F_LOST_SLOW);
        frame();
        memcpy(box.line[0], line, sizeof line);                       // the longest line a box may hold
        box.widest = 73;
        frame();
        CHECK(says == 1 && strlen(said[0].text) == 73);
        CHECK(pixel(30 + 73 * 6 - 1 + 8 - 1, 3) == red && 30 + 73 * 6 - 1 + 8 <= 480 && 30 + 74 * 6 - 1 + 8 > 480);
        char name[17];
        memset(name, 'n', 16);
        name[16] = 'z';                                               // a card's name has sixteen bytes; nothing past them is read
        Writer v = { line, 0 };
        put(&v, name, NAME);
        CHECK(v.n == 16 && line[15] == 'N');
    }
    passed("a line cut at the screen's edge");

    // Base 77: each ask lost and each part switched off handed on to the measuring unit's events, with the kind of the
    // unit that told, before the box takes it; the memory unit's asks counted a slot, its blocks given included; a back
    // and a call with no reason hand nothing on.
    {
        fresh_start();
        op1f_lost_told(2, "dub", OP1F_LOST_BUDGET, 3, 0xffu);           // an engine, switched off by the guard
        op1f_lost_hold(5, "sampler", 0, 4096);                          // the memory unit: its first ask given
        op1f_lost_told(5, "sampler", OP1F_LOST_MEMORY, OP1F_LOST_KIND_MEMORY, 0xffu);   // its second refused
        op1f_lost_told(5, "sampler", OP1F_LOST_FORM, OP1F_LOST_KIND_MEMORY, 0xffu);     // its third not in order
        op1f_lost_told(5, "sampler", OP1F_LOST_ITS_MEMORY, 1, 0xffu);   // a stage of it, left aside for it
        op1f_lost_add(2, "dub", OP1F_LOST_SLOW);                        // the header's call: this file's kind, none, no rack
        op1f_lost_add(3, "zz heavy", OP1F_LOST_BUDGET, 1);              // an effect run in the rack of slot 1
        op1f_lost_back(2, OP1F_LOST_BUDGET);
        op1f_lost_told(2, "dub", 0, 3, 0xffu);
        CHECK(hands == 6);
        CHECK(handed[0].slot == 2 && handed[0].why == OP1F_LOST_BUDGET && handed[0].kind == 3 && handed[0].ask == 0 && handed[0].host == 0xffu);
        CHECK(handed[1].slot == 5 && handed[1].why == OP1F_LOST_MEMORY && handed[1].kind == 6 && handed[1].ask == 1);
        CHECK(handed[2].why == OP1F_LOST_FORM && handed[2].ask == 2);
        CHECK(handed[3].why == OP1F_LOST_ITS_MEMORY && handed[3].kind == 1 && handed[3].ask == 0);
        CHECK(handed[4].slot == 2 && handed[4].why == OP1F_LOST_SLOW && handed[4].kind == 0 && handed[4].host == 0xffu);
        CHECK(handed[5].slot == 3 && handed[5].why == OP1F_LOST_BUDGET && handed[5].host == 1u);   // base 77: the rack's pack
        frame();
        SAID(0, "DUB IS OFF: TOO SLOW");                 // the box as before: the budget's part back
        SAID(1, "SAMPLER IS OFF: NO MEMORY LEFT");
    }
    passed("base 77: each one handed on to the events, the kind of the unit that told, the memory unit's ask counted");
    {
        CHECK(op1f_lost_kind("module/build_r5_stages.cpp") == 1);
        CHECK(op1f_lost_kind("module/build_r6d_effects.cpp") == 2);
        CHECK(op1f_lost_kind("module/build_r6d_engines.cpp") == 3);
        CHECK(op1f_lost_kind("module/build_b63_drum_voices.cpp") == 4);
        CHECK(op1f_lost_kind("module/build_r11_lfos.cpp") == 5);
        CHECK(op1f_lost_kind("module/build_r5_memory.cpp") == (u32)OP1F_LOST_KIND_MEMORY);
        CHECK(op1f_lost_kind("module/build_b70_lost.cpp") == 0 && op1f_lost_kind("") == 0);
        static_assert(op1f_lost_kind("C:\\t\\module\\build_r5_memory.cpp") == 6u, "a constant, from any path");
    }
    passed("base 77: the kind of each unit by its source name");

    // Base 85: PERFS's question, whether a pack has a part switched off that can come back: for the guard's reason and
    // the two one-call reasons, not for an ask left aside at the start; no longer once each such part is back, though
    // a reason of the start still stands; none for a slot past the cards.
    {
        fresh_start();
        CHECK(op1f_lost_can_back(2) == 0);
        op1f_lost_add(2, "dub", OP1F_LOST_TOO_MANY);
        op1f_lost_add(2, "dub", OP1F_LOST_MEMORY);
        op1f_lost_add(2, "dub", OP1F_LOST_FORM);
        op1f_lost_add(2, "dub", OP1F_LOST_ITS_MEMORY);
        CHECK(op1f_lost_can_back(2) == 0 && op1f_lost_first(2) == OP1F_LOST_TOO_MANY);   // off, but nothing to bring back
        static const u32 back[3] = { OP1F_LOST_BUDGET, OP1F_LOST_SLOW, OP1F_LOST_SLOW_PICK };
        for (u32 i = 0; i < 3u; ++i) {
            op1f_lost_add(3, "zap", back[i]);
            CHECK(op1f_lost_can_back(3) == 1 && op1f_lost_can_back(2) == 0);
            op1f_lost_back(3, back[i]);
            CHECK(op1f_lost_can_back(3) == 0);
        }
        op1f_lost_add(2, "dub", OP1F_LOST_SLOW);                        // a stage too slow, beside its asks left aside
        op1f_lost_add(2, "dub", OP1F_LOST_BUDGET);                      // an effect, by the guard
        op1f_lost_add(2, "dub", OP1F_LOST_BUDGET);                      // an engine, by the guard
        CHECK(op1f_lost_can_back(2) == 1);
        op1f_lost_back(2, OP1F_LOST_SLOW);
        op1f_lost_back(2, OP1F_LOST_BUDGET);
        CHECK(op1f_lost_can_back(2) == 1);                              // one part still off for the budget
        op1f_lost_back(2, OP1F_LOST_BUDGET);
        CHECK(op1f_lost_can_back(2) == 0 && op1f_lost_first(2) == OP1F_LOST_TOO_MANY);   // the start's reasons stand
        CHECK(op1f_lost_can_back(OP1F_SLOTS_MOST) == 0 && op1f_lost_can_back(0xffffffffu) == 0);
        fresh_start();
        op1f_lost_add(4, "slow", OP1F_LOST_SLOW);
        frame();
        CHECK(says == 1);
        SAID(0, "SLOW IS OFF: TOO SLOW");                               // no UNTIL RESTART: it can come back
    }
    passed("base 85: whether a pack has a part that can come back, and TOO SLOW without UNTIL RESTART");

    printf(failures ? "%d failure(s)\n" : "lost place host test: ok, %d cases\n", failures ? failures : cases);
    return failures ? 1 : 0;
}
