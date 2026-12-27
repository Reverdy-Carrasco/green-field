// Base 70: a pack that lost its place, named on the screen (OS 1.7.3+0). A unit of its own, new at base 70.
//
// When a sound stage or the working memory of a pack loses its place, the stages unit and the memory unit say so in a
// line of the log, as before. This unit also shows it on the unit's screen: a box at the top left in the look of the
// heap's notice LOW MEMORY (module/build_r31_heap.cpp), the field palette's red with white words in the base's own font,
// which names each pack that is off and why, and the packs that hold the most of what ran out.
//
// Where it meets the stages unit (module/build_r5_stages.cpp) and the memory unit (module/build_r5_memory.cpp): they
// tell it, on the display thread, where they say their lines (module/build_b70_lost.h names the calls and the reasons).
// At the base's first frame, as they look through the cards' asks: an ask that loses its place (op1f_lost_add) and an
// ask taken in, with what it holds (op1f_lost_hold); at a later frame: a stage left aside because its memory was
// refused, and a stage switched off (op1f_lost_add; base 85: until PERFS gives it another go). Refusals of
// op1f_memory_more after the start are not said here: the unit that asked is told, and may ask for less. Base 76: the
// effects, LFO, engines and drum voices units tell it too, at their lines of a part switched off
// (module/build_b70_lost.h).
//
// The box (op1f_lost_frame, called once a frame by op1f_on_frame of module/build_r2_measure.cpp, after the heap's frame
// work): a line for each pack that lost its place, its card's name in capitals, `<NAME> IS OFF: <WHY>`, at most
// SHOWN_MOST, then `AND <N> MORE`; a pack is named once, with the reason of the first of its asks lost. The words:
//   SOUND BUDGET FULL           OP1F_LOST_BUDGET
//   TOO MANY SOUND PACKS        OP1F_LOST_TOO_MANY
//   NO MEMORY LEFT              OP1F_LOST_MEMORY, OP1F_LOST_ITS_MEMORY
//   ITS FILE IS NOT IN ORDER    OP1F_LOST_FORM
//   TOO SLOW                    OP1F_LOST_SLOW, OP1F_LOST_SLOW_PICK (base 85: every part switched off can come back from
//                               PERFS, so no line says UNTIL RESTART any more)
// Then, when the stages' budget or their count ran out (OP1F_LOST_BUDGET, OP1F_LOST_TOO_MANY) or the memory did
// (OP1F_LOST_MEMORY), `MOST HELD BY <A>, <B>`: the one or two packs, of those the box does not name, that hold the most
// of it, by the declared cycles of their stages or by the bytes of their memory, summed a pack; `SOUND MOST HELD BY` and
// `MEMORY MOST HELD BY` when both ran out; no such line when no other pack holds any. Every line is cut to the width the
// screen leaves it (CHARS_MOST characters).
//
// The box stands at the corner of the heap's notice (LEFT, TOP), or just under that notice while it is up
// (op1f_heap_notice_end), and is painted at every frame over everything, for SHOW_MS by the base's clock from the newest
// pack it names: a pack named while it shows, or a shortage first known while it shows, joins it and starts the time
// again. When it ends, and when it moves or shrinks, the cards unit is asked to draw a held page whole again
// (op1f_cards_redraw_whole), so that no held picture keeps it. The packs it named are then forgotten: a pack that loses
// its place later has a box of its own. What the packs hold is kept to the next start.
//
// Base 76: nothing is switched off for what a pack declares. The guard of the unit's whole sound
// (module/build_b76_guard.cpp) switches off the part that grew or took the most when the sound runs out of time
// (OP1F_LOST_BUDGET, told by the unit of that part), and tells, at any frame, what each pack held of the blocks that ran
// over (op1f_lost_cycles: set, not added; from then on the sound's MOST HELD BY counts that pack by it, and its declared
// cycles from op1f_lost_hold no more). The effects and LFO units tell, once for each part that comes back at a pick,
// that it is back in (op1f_lost_back); base 85: and every such unit, once for each part PERFS gives another go
// (module/build_b85_back.h), which asks first whether a pack has one (op1f_lost_can_back). A slot counts its parts lost
// by reason (a byte each, held at 255, never wrapped): each add one more, each back one less, and a reason stands while
// its count is above 0, so that a part back in one unit leaves a reason another unit's part still holds. A slot keeps
// the reasons standing in the order first lost; a reason whose count comes to 0 is taken out, and op1f_lost_first
// answers the earliest still standing (0 for none). A back that leaves the count above 0 changes nothing. When the box
// shows and names that pack: with no reason left, the pack is taken out of it (the next named pack moves up into the
// lines shown, AND N MORE counted again); else its line takes the earliest reason still standing, should its own be the
// one back. What ran out is then only what a pack the box still names lacks yet; the box ends, with its redraw, when it
// names no pack. A back that leaves the box's packs as they were changes no line. A pack taken out and named again
// later gets its line again, the time started again.
//
// Base 77: every ask lost and every part switched off that a unit tells (op1f_lost_told, with that unit's kind) is
// handed on to the measuring unit as an event for PERFS's WHAT HAPPENED (op1f_usage_lost), before the box takes it; a
// part back takes no event away. The memory unit's asks are counted a slot, so that its event names the card's ask.
//
// The display thread only: nothing here runs on the audio thread. Nothing is divided or allocated (the module links no
// runtime). Compiled for the PC as it is, with OP1F_HOST defined, by tools/tests/host/lost_place_test.cpp, which defines
// the stand-ins (op1f_ms, op1f_paint_text_base, op1f_heap_notice_end, op1f_cards_redraw_whole) before it takes this file
// in: tools/tests/test_lost_place.py.

#include "build_r6e_card.h"
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H                            // so that build_r3_base.h brings what the base's units share and not level 5's words again
#endif
#include "build_r3_base.h"                              // OP1F_SLOTS_MOST, Op1fSlotSet
#include "build_b70_lost.h"

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

// The heap unit's (module/build_r31_heap.cpp): the first row under its notice while the notice is up, else 0. The cards
// unit's (module/build_r6d_cards.cpp): a held page drawn whole again at its next frame. Weak, so that the unit links
// without them.
#ifdef OP1F_HOST
extern "C" int op1f_heap_notice_end();
extern "C" void op1f_cards_redraw_whole();
#define THERE(name) 1
#else
extern "C" int op1f_heap_notice_end() OP1F_NAMED("op1f_heap_notice_end") __attribute__((weak));
extern "C" void op1f_cards_redraw_whole() OP1F_NAMED("op1f_cards_redraw_whole") __attribute__((weak));
#define THERE(name) (&name != 0)
#endif
// The paint unit's (module/build_r6b_paint.cpp): the base's own words, from the base's frame work.
extern "C" int op1f_paint_text_base(void* canvas, int x, int y, const char* text, unsigned colour, int scale) OP1F_NAMED("op1f_paint_text_base");
// Base 77, the measuring unit's (module/build_b75_usage.cpp): an event for PERFS's WHAT HAPPENED, on the display thread:
// the pack's slot, the reason, the kind of the unit that told (module/build_b70_lost.h), and for the memory unit's the
// number of the card's memory ask it told of (its asks are told in order, each once: a block given, op1f_lost_hold,
// or an ask left out, op1f_lost_add), else 0; the slot of the pack whose rack ran the part, 0xff none.
extern "C" void op1f_usage_lost(unsigned slot, unsigned why, unsigned kind, unsigned ask, unsigned host) OP1F_NAMED("op1f_usage_lost");

// The packs' slots, a card's name (sixteen bytes, zero padded), the box's lines: the packs', AND N MORE, two of who holds.
enum { SLOTS = OP1F_SLOTS_MOST, NAME = 16, SHOWN_MOST = 3, LINES = SHOWN_MOST + 3 };
// The box: the heap notice's corner and look, a line every LINE_STEP rows, GAP rows under the heap's notice, how long.
enum { LEFT = 30, TOP = 3, PAD_X = 4, PAD_Y = 3, GAP = 2, SCALE = 1, SHOW_MS = 8000 };
enum { GLYPH_TALL = 7, ADVANCE = 6, LINE_STEP = GLYPH_TALL + 3, WIDE = 480, TALL = 224, LAST_X = WIDE - 1 };
// The most characters of a line: as many as the box holds with its right edge inside the screen.
enum { CHARS_MOST = (WIDE - LEFT - 2 * PAD_X + 1) / ADVANCE };
static_assert(SCALE == 1, "the box's sizes below are those of scale 1");
static_assert(LEFT + CHARS_MOST * ADVANCE - 1 + 2 * PAD_X <= WIDE && LEFT + (CHARS_MOST + 1) * ADVANCE - 1 + 2 * PAD_X > WIDE,
              "the longest line reaches the screen's edge and no further");
static_assert(TOP + LINES * LINE_STEP + 2 * PAD_Y <= TALL, "the box inside the screen at its corner");
static const unsigned RED = OP1F_COLOUR(0xe5, 0x28, 0x17);      // the field palette's red (its knob's), the heap notice's
static const unsigned LIGHT = OP1F_COLOUR(0xff, 0xff, 0xff);

// The words of each reason (module/build_b70_lost.h), and what ran out.
enum { REASONS = OP1F_LOST_SLOW_PICK + 1, SOUND = 1, MEMORY = 2, COUNT_MOST = 255 };
static const char* const WORDS[REASONS] = { "", "SOUND BUDGET FULL", "TOO MANY SOUND PACKS", "NO MEMORY LEFT", "ITS FILE IS NOT IN ORDER",
                                            "TOO SLOW", "NO MEMORY LEFT", "TOO SLOW" };   // base 85: no UNTIL RESTART
static const u32 TENS[10] = { 1000000000u, 100000000u, 10000000u, 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u };

// What the packs hold, to the next start: their names as their cards have them, the stages' declared cycles a block, the
// memory's bytes.
static struct {
    const char* name[SLOTS];
    u32 cycles[SLOTS];                                 // base 76: by measure once op1f_lost_cycles told it (`measured`)
    u32 bytes[SLOTS];
    u32 standing[SLOTS];                               // base 76: the reasons a slot's pack lost a part for and still
                                                       // lacks, four bits each, the earliest in the lowest four; 0 for none
    u8 count[SLOTS][REASONS];                          // base 76: its parts lost for each reason and not back, held at COUNT_MOST
    Op1fSlotSet measured;                              // base 76: the slots op1f_lost_cycles told of
    u8 asks[SLOTS];                                    // base 77: its memory asks the memory unit told of, held at COUNT_MOST
} held;

// The box.
static struct {
    u32 showing;                     // 1 while it is up
    u32 until;                       // the clock's ms at which it ends
    u32 changed;                     // its lines to be written again at the next frame
    Op1fSlotSet named;               // the packs it names
    u32 count;                       // how many
    u8 slot[SLOTS];                  // base 76: every one of them in the order named (each slot once), so that one taken
    u8 why[SLOTS];                   // out lets the next move up; and why each is named. Their names: held.name
    u32 short_of;                    // SOUND, MEMORY: what ran out
    char line[LINES][CHARS_MOST + 1];
    u32 lines;                       // lines written
    u32 widest;                      // the most characters of one
    u32 painted;                     // 1 once painted, at `top` with its sizes
    int top, wide, tall;
} box;

static u32 ran_out(u32 why) {
    return why == (u32)OP1F_LOST_BUDGET || why == (u32)OP1F_LOST_TOO_MANY ? (u32)SOUND : why == (u32)OP1F_LOST_MEMORY ? (u32)MEMORY : 0u;
}

static void redraw_whole() {
    if (THERE(op1f_cards_redraw_whole)) op1f_cards_redraw_whole();
}

static void end_box() {
    box.showing = 0;
    box.changed = 0;
    for (u32 w = 0; w < (u32)OP1F_SLOT_WORDS; ++w) box.named.w[w] = 0;
    box.count = 0;
    box.short_of = 0;
    box.lines = 0;
    box.widest = 0;
    box.painted = 0;
    redraw_whole();
}

// Base 76: a slot's reasons still standing, four bits each in the order first lost (module/build_b70_lost.h's reasons
// are 1 to 7, so seven of them take 28 bits): whether `why` is among them, `why` put at the end, `why` taken out and those
// after it moved down.
static_assert(REASONS - 1 <= 8, "every reason fits in a word, four bits each");
static u32 standing_has(u32 q, u32 why) {
    for (; q != 0; q >>= 4)
        if ((q & 15u) == why) return 1;
    return 0;
}
static u32 standing_put(u32 q, u32 why) {
    u32 at = 0;
    while (at < 32u && ((q >> at) & 15u) != 0) at += 4;
    return at < 32u ? q | why << at : q;
}
static u32 standing_out(u32 q, u32 why) {
    for (u32 at = 0; at < 32u && ((q >> at) & 15u) != 0; at += 4) {
        if (((q >> at) & 15u) != why) continue;
        u32 below = q & ((1u << at) - 1u);
        u32 above = at + 4u < 32u ? q >> (at + 4u) : 0u;
        return below | above << at;
    }
    return q;
}

// ---------------------------------------------------------------- from the stages unit and the memory unit

// Base 77: op1f_lost_add (module/build_b70_lost.h) with the kind of the unit that tells and the rack's pack, handed on to
// the measuring unit's events.
extern "C" void op1f_lost_told(unsigned slot, const char* pack, unsigned why, unsigned kind, unsigned host) {
    if (slot >= (u32)SLOTS || why == 0 || why >= (u32)REASONS) return;
    u32 ask = 0;
    if (kind == (u32)OP1F_LOST_KIND_MEMORY) {                                       // base 77: the memory unit's asks in order
        ask = held.asks[slot];
        if (held.asks[slot] < (u8)COUNT_MOST) ++held.asks[slot];
    }
    op1f_usage_lost(slot, why, kind, ask, host);                                    // base 77: PERFS's event
    if (held.count[slot][why] < (u8)COUNT_MOST) ++held.count[slot][why];           // base 76: one part more, never wrapped
    if (!standing_has(held.standing[slot], why)) held.standing[slot] = standing_put(held.standing[slot], why);   // base 76
    if (pack != 0) held.name[slot] = pack;                                          // base 76: the box's lines name it from here
    else if (held.name[slot] == 0) held.name[slot] = "?";
    if (box.showing && (int)(op1f_ms() - box.until) >= 0) end_box();              // its time is up: a box of its own
    u32 fresh = op1f_slot_test(&box.named, slot) ? 0u : 1u;
    u32 short_now = box.short_of | ran_out(why);
    if (!fresh && short_now == box.short_of) return;                               // named already, and nothing new ran out
    if (fresh) {
        op1f_slot_set(&box.named, slot);
        box.slot[box.count] = (u8)slot;                                             // each slot named once: count < SLOTS
        box.why[box.count] = (u8)why;
        ++box.count;
    }
    box.short_of = short_now;
    box.changed = 1;
    box.showing = 1;
    box.until = op1f_ms() + (u32)SHOW_MS;
}

static u32 added(u32 a, u32 b) {
    u32 sum = a + b;
    return sum < a ? 0xffffffffu : sum;                                             // held at the top, never wrapped
}

// Base 75: for the measuring unit (module/build_b75_usage.cpp), on the display thread: the first reason a slot's pack
// lost its place (0 for none), and the bytes of working memory given to its asks at the start. Base 76: the earliest
// reason still standing, 0 once every part is back in.
extern "C" unsigned op1f_lost_first(unsigned slot) OP1F_NAMED("op1f_lost_first");
extern "C" unsigned op1f_lost_first(unsigned slot) { return slot < (u32)SLOTS ? held.standing[slot] & 15u : 0u; }
// Base 85: for PERFS (module/build_b75_perfs.cpp), on the display thread: whether the pack has a part switched off that
// can come back, by its counts of the guard's reason and the two one-call reasons (module/build_b70_lost.h).
extern "C" unsigned op1f_lost_can_back(unsigned slot) {
    if (slot >= (u32)SLOTS) return 0;
    const u8* c = held.count[slot];
    return c[OP1F_LOST_BUDGET] != 0 || c[OP1F_LOST_SLOW] != 0 || c[OP1F_LOST_SLOW_PICK] != 0 ? 1u : 0u;
}
extern "C" unsigned op1f_lost_bytes(unsigned slot) OP1F_NAMED("op1f_lost_bytes");
extern "C" unsigned op1f_lost_bytes(unsigned slot) { return slot < (u32)SLOTS ? held.bytes[slot] : 0u; }

extern "C" void op1f_lost_hold(unsigned slot, const char* pack, unsigned cycles, unsigned bytes) {
    if (slot >= (u32)SLOTS) return;
    if (held.asks[slot] < (u8)COUNT_MOST) ++held.asks[slot];                       // base 77: one memory ask more (the
    if (pack == 0) return;                                                          // memory unit's alone since base 76)
    held.name[slot] = pack;
    if (!op1f_slot_test(&held.measured, slot)) held.cycles[slot] = added(held.cycles[slot], cycles);   // base 76: the measure rules
    held.bytes[slot] = added(held.bytes[slot], bytes);
    if (box.showing) box.changed = 1;
}

// Base 76: what a pack's stages hold of the sound budget now, by measure: set, not added.
extern "C" void op1f_lost_cycles(unsigned slot, const char* pack, unsigned cycles) {
    if (slot >= (u32)SLOTS || pack == 0) return;
    held.name[slot] = pack;
    op1f_slot_set(&held.measured, slot);
    held.cycles[slot] = cycles;
    if (box.showing) box.changed = 1;
}

// Base 76: what still ran out, of what the box had: what a pack it names lacks yet.
static u32 still_short() {
    u32 short_now = 0;
    for (u32 p = 0; p < box.count; ++p)
        for (u32 q = held.standing[box.slot[p]]; q != 0; q >>= 4) short_now |= ran_out(q & 15u);
    return box.short_of & short_now;
}

// Base 76: one of a pack's parts lost for `why` is back in; the reason goes once none is left (its count at 0).
extern "C" void op1f_lost_back(unsigned slot, unsigned why) {
    if (slot >= (u32)SLOTS || why == 0 || why >= (u32)REASONS || held.count[slot][why] == 0) return;
    if (--held.count[slot][why] != 0) return;                                       // another part still lost for it: as it was
    if (!standing_has(held.standing[slot], why)) return;
    held.standing[slot] = standing_out(held.standing[slot], why);
    if (box.showing && (int)(op1f_ms() - box.until) >= 0) end_box();              // its time is up: the frame would end it
    if (!box.showing || !op1f_slot_test(&box.named, slot)) return;                 // a pack the box does not name: no line changes
    u32 at = 0;
    while (at < box.count && (u32)box.slot[at] != slot) ++at;
    if (at == box.count) return;
    u32 first = held.standing[slot] & 15u;
    if (first == 0) {                                                               // nothing lost any more: out of the box, the
        for (u32 p = at; p + 1u < box.count; ++p) {                                 // next ones moved up
            box.slot[p] = box.slot[p + 1u];
            box.why[p] = box.why[p + 1u];
        }
        --box.count;
        op1f_slot_clear(&box.named, slot);
    } else if ((u32)box.why[at] == why) {
        box.why[at] = (u8)first;                                                    // still off: for the earliest reason left
    }
    box.short_of = still_short();
    box.changed = 1;
    if (box.count == 0 && box.short_of == 0) end_box();                            // names no pack, nothing ran out: it ends
}

// ---------------------------------------------------------------- the lines

struct Writer {
    char* at;
    u32 n;
};

// At most `most` characters of `text`, up to its end, in capitals; the line cut at CHARS_MOST.
static void put(Writer* w, const char* text, u32 most) {
    for (u32 i = 0; i < most && text[i] && w->n < (u32)CHARS_MOST; ++i) {
        char c = text[i];
        w->at[w->n++] = c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c;
    }
    w->at[w->n] = 0;
}

static void put_number(Writer* w, u32 v) {
    char digits[11];
    u32 n = 0;
    for (u32 k = 0; k < 10u; ++k) {
        char d = '0';
        while (v >= TENS[k]) {
            v -= TENS[k];
            ++d;
        }
        if (n != 0 || d != '0' || k == 9u) digits[n++] = d;
    }
    digits[n] = 0;
    put(w, digits, n);
}

static Writer line_begin() {
    Writer w = { box.line[box.lines], 0 };
    w.at[0] = 0;
    return w;
}

static void line_end(const Writer* w) {
    if (w->n > box.widest) box.widest = w->n;
    ++box.lines;
}

// The one or two packs the box does not name that hold the most by `amount`, after `head`; no line when none holds any.
static void held_line(const char* head, const u32* amount) {
    u32 first = SLOTS, second = SLOTS;
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        if (amount[s] == 0 || held.name[s] == 0 || op1f_slot_test(&box.named, s)) continue;
        if (first == (u32)SLOTS || amount[s] > amount[first]) {
            second = first;
            first = s;
        } else if (second == (u32)SLOTS || amount[s] > amount[second]) {
            second = s;
        }
    }
    if (first == (u32)SLOTS) return;
    Writer w = line_begin();
    put(&w, head, ~0u);
    put(&w, held.name[first], NAME);
    if (second != (u32)SLOTS) {
        put(&w, ", ", ~0u);
        put(&w, held.name[second], NAME);
    }
    line_end(&w);
}

static void write_lines() {
    box.lines = 0;
    box.widest = 0;
    u32 shown = box.count < (u32)SHOWN_MOST ? box.count : (u32)SHOWN_MOST;
    for (u32 i = 0; i < shown; ++i) {
        Writer w = line_begin();
        const char* name = held.name[box.slot[i]];                                  // base 76: told with the pack
        put(&w, name != 0 ? name : "?", NAME);
        put(&w, " IS OFF: ", ~0u);
        put(&w, WORDS[box.why[i]], ~0u);
        line_end(&w);
    }
    if (box.count > (u32)SHOWN_MOST) {
        Writer w = line_begin();
        put(&w, "AND ", ~0u);
        put_number(&w, box.count - (u32)SHOWN_MOST);
        put(&w, " MORE", ~0u);
        line_end(&w);
    }
    u32 both = box.short_of == (u32)(SOUND | MEMORY);
    if (box.short_of & (u32)SOUND) held_line(both ? "SOUND MOST HELD BY " : "MOST HELD BY ", held.cycles);
    if (box.short_of & (u32)MEMORY) held_line(both ? "MEMORY MOST HELD BY " : "MOST HELD BY ", held.bytes);
}

// ---------------------------------------------------------------- the box, once a frame (display thread)

// A box of the canvas, held inside it, painted as the paint unit's fill does (module/build_r6b_paint.cpp): 480 columns of
// 256 pixels, the column of x = 479 first.
static void fill(u16* canvas, int x, int y, int w, int h, u16 colour) {
    for (int cx = x; cx < x + w; ++cx) {
        u16* at = canvas + (((u32)(LAST_X - cx)) << 8) + (u32)y;
        for (int j = 0; j < h; ++j) at[j] = colour;
    }
}

// From op1f_on_frame, after the heap's frame work, so that the box lies over everything but the heap's notice.
extern "C" void op1f_lost_frame(u16* fb) OP1F_NAMED("op1f_lost_frame");
extern "C" void op1f_lost_frame(u16* fb) {
    if (!box.showing) return;
    if ((int)(op1f_ms() - box.until) >= 0) {
        end_box();
        return;
    }
    if (box.changed) {
        box.changed = 0;
        write_lines();
    }
    int wide = (int)box.widest * (int)ADVANCE - 1 + 2 * (int)PAD_X;
    int tall = (int)box.lines * (int)LINE_STEP - ((int)LINE_STEP - (int)GLYPH_TALL) + 2 * (int)PAD_Y;
    int top = TOP;
    int under = THERE(op1f_heap_notice_end) ? op1f_heap_notice_end() : 0;          // the heap's notice is up: under it
    if (under > 0 && under + (int)GAP + tall <= (int)TALL) top = under + (int)GAP;
    if (box.painted && (top != box.top || wide < box.wide || tall < box.tall)) redraw_whole();   // nothing of the old box kept
    box.painted = 1;
    box.top = top;
    box.wide = wide;
    box.tall = tall;
    if (!fb) return;
    fill(fb, LEFT, top, wide, tall, (u16)RED);
    for (u32 i = 0; i < box.lines; ++i)
        op1f_paint_text_base(fb, LEFT + PAD_X, top + PAD_Y + (int)i * (int)LINE_STEP, box.line[i], LIGHT, SCALE);
}
