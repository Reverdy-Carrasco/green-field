// Base 60: the effects hidden. Any number of packs leave the unit's own effects out of the unit's effect lists, each
// with a function of its own that says which; the base leaves out of the lists what any of them hides, and answers
// op1f_effect_shown(type) for a pack that makes a list of the unit's effects of its own (module/build_r6e_card.h,
// "Base 60: the effects hidden", says the interface and its rules).
//
// Where it meets the firmware (the base's table, profiles/op1f-1.7.3.json): the unit's effect list, the one list of
// effects it shows for a synth sound (shift + T3), a drum sound and the master on the mixer, is a vector of rows at
// 0x0802339c, made from the catalog's list `fx_types` by the firmware's walk of a catalog list (0x8d4f11b4), which
// serves six other lists too. For each row the walk reads its `type` into a string object on its frame (at FP - 0x2c)
// and, before it appends the row, leaves out the fazer while the unit keeps it locked: the eight bytes at 0x8d4f135a
// load the byte that says fazer is unlocked (0x8401f0f4, through P5) into R0 and the address of the text "fazer" from
// the walk's frame (SP + 0x30) into R1; when R0 is 0 the walk compares the row's type with R1's text and, when they are
// the same, passes the row by as it does a locked fazer (the string freed, no append). The base's place takes those
// eight bytes: its stub (module/build_b60_effect_hide.s) makes the two loads as they were, then asks
// op1f_effect_hide_row with the list's vector (the walk's first argument, kept at SP + 0x38) and the row's string
// object. For a row of a hidden effect in the effect list it answers that effect's name, and the stub hands the walk
// 0 in R0 and that name in R1, so that the walk's own comparison passes the row by; for every other row it answers 0
// and the walk goes on with the loads as the firmware made them. Nothing else of the firmware is written.
//
// The unit's effect list is made once and kept: the firmware makes it again at its next opening only when its byte
// 0x8401f0f5 is set, which the firmware's function 0x8d4efd30 does (the firmware calls it when fazer is unlocked). The
// base calls it when a function joins and when a pack says its answers changed (op1f_effect_hide_changed).
//
// The list of joined functions: a joiner writes the function first and the count after, one word each, inside
// op1f_mask's section, so two joiners cannot take the same place; a reader reads the count once, then the functions
// below it, so it never calls a place not yet written. Nothing is ever taken off the list.
//
// Threads: op1f_effect_hide_join and op1f_effect_hide_changed from a frame function (the display thread: the join logs);
// op1f_effect_shown from any thread; op1f_effect_hide_row on the thread that makes the list (the key thread for a
// sound's list, the mixer's for the master's), from the place: no line logged, nothing of a runtime. Compiled for the
// PC with OP1F_HOST defined, by a harness (tools/tests/host/effect_hide_test.cpp) that defines the stand-ins named
// below before it takes this file in.
//
// Base 86: the rows of every other list the place sees go to the sequencers' unit (op1f_seq_hide_row,
// module/build_r6_seq.cpp), which passes by the row of a sequencer for the drum only in the synth's list of sequencers.

#include "build_r6e_card.h"

typedef unsigned int u32;
typedef unsigned char u8;
typedef void (*VoidFn)();

#ifdef OP1F_HOST
extern "C" volatile u8 mock_fazer_unlocked;                // the stand-ins for the fazer's byte, the list's mark,
extern "C" void mock_effects_stale();                      // the list's vector and the effects the packs registered
extern "C" u32 mock_effect_list;
extern "C" volatile unsigned mock_effects_registered;
#define FAZER_UNLOCKED() (mock_fazer_unlocked)
#define EFFECTS_STALE mock_effects_stale
#define EFFECT_LIST ((u32)&mock_effect_list)
#define EFFECTS_REGISTERED() (mock_effects_registered)
#else
#define STOCK_EFFECTS_STALE ((VoidFn)0x8d4efd30u)           // the effect list to be made again at its next opening
#define FAZER_UNLOCKED() (*(const volatile u8*)0x8401f0f4u) // not 0 while the unit has fazer unlocked
#define EFFECTS_STALE STOCK_EFFECTS_STALE
#define EFFECT_LIST 0x0802339cu                             // the effect list's vector (a sound's, a drum's, the master's)
extern "C" volatile unsigned op1f_effects_registered OP1F_NAMED("op1f_effects_registered");   // the effects unit's
#define EFFECTS_REGISTERED() (op1f_effects_registered)
#endif

extern "C" const char* op1f_seq_hide_row(u32 rows, const void* type) OP1F_NAMED("op1f_seq_hide_row");   // base 86: the sequencers' unit's

static const char LOG_FILE[] = "../src/main/op1f_effect_hide.cpp";
enum { TYPES = OP1F_EFFECT_TYPES, JOINS = OP1F_EFFECT_HIDE_JOINS, VOCODER = 8, FAZER = 10, NAME = 12 };

// The unit's effects by the firmware's number (the effects unit's order, module/build_r6d_effects.cpp).
static const char NAMES[TYPES][NAME] = {"delay", "grid", "punch", "phone", "spring", "mother", "nitro", "cwo", "vocoder", "terminal", "fazer"};
static const u32 LISTED = ((1u << TYPES) - 1u) & ~(1u << VOCODER);   // the effects the list can show: all but the vocoder

const char op1f_effect_hide_1 = 1;                       // the mark: its address is not 0 on base 60 on

static Op1fEffectHideFn volatile joined[JOINS];          // the joined functions, in the order they joined
extern "C" volatile u32 op1f_effect_hide_joins OP1F_NAMED("op1f_effect_hide_joins");     // how many: written after the function
volatile u32 op1f_effect_hide_joins;
extern "C" u32 op1f_effect_hide_refused OP1F_NAMED("op1f_effect_hide_refused");          // joins answered 0
u32 op1f_effect_hide_refused;
extern "C" volatile u32 op1f_effect_hide_rows_out OP1F_NAMED("op1f_effect_hide_rows_out"); // rows the place left out
volatile u32 op1f_effect_hide_rows_out;
extern "C" volatile u32 op1f_effect_hide_guarded OP1F_NAMED("op1f_effect_hide_guarded");   // rows kept so that the list is not empty
volatile u32 op1f_effect_hide_guarded;

// The effects some joined function hides now (bit t for the firmware's number t), the list's guard applied: when the
// unit's list would show no row at all (no pack's effect registered, and every effect it can show hidden), nothing is
// hidden. The vocoder never counts (the list never shows it); fazer counts only while unlocked.
static u32 hidden_now(int* guarded) {
    u32 count = op1f_effect_hide_joins;                  // once: the functions below it are written
    u32 hidden = 0;
    for (u32 k = 0; k < count; ++k) {
        Op1fEffectHideFn fn = joined[k];
        for (u32 t = 0; t < (u32)TYPES; ++t)
            if (((LISTED >> t) & 1u) != 0 && ((hidden >> t) & 1u) == 0 && fn(t) != 0) hidden |= 1u << t;
    }
    u32 showable = LISTED & ~(FAZER_UNLOCKED() ? 0u : 1u << FAZER);
    if (guarded) *guarded = 0;
    if (hidden != 0 && EFFECTS_REGISTERED() == 0 && (showable & ~hidden) == 0) {
        if (guarded) *guarded = 1;
        return 0;
    }
    return hidden;
}

extern "C" int op1f_effect_hide_join(const Op1fCard* card, Op1fEffectHideFn fn) {
    if (card == 0 || fn == 0) {
        ++op1f_effect_hide_refused;
        return 0;
    }
    int answer = 1, added = 0;
    u32 count;
    unsigned was = op1f_mask();
    count = op1f_effect_hide_joins;
    u32 k = 0;
    while (k < count && joined[k] != fn) ++k;
    if (k == count) {                                    // a new one: the function first, then the count
        if (count < (u32)JOINS) {
            joined[count] = fn;
            op1f_effect_hide_joins = count + 1;
            added = 1;
        } else {
            answer = 0;
            ++op1f_effect_hide_refused;
        }
    }
    op1f_unmask(was);
    if (added) {
        EFFECTS_STALE();                                 // a list made before the join is made again at its next opening
        op1f_log(3, LOG_FILE, 1, "effects hidden: '%.16s' joined (%u of %u)", card->name, count + 1, (u32)JOINS);
    } else if (!answer) {
        op1f_log(2, LOG_FILE, 2, "effects hidden: '%.16s' not joined: the list is full (%u)", card->name, (u32)JOINS);
    }
    return answer;
}

extern "C" void op1f_effect_hide_changed(void) {
    if (op1f_effect_hide_joins != 0) EFFECTS_STALE();
}

extern "C" int op1f_effect_shown(unsigned type) {
    if (type >= (unsigned)TYPES) return 1;               // not one of the unit's effects: the base hides none of those
    if (type == (unsigned)VOCODER) return 0;             // the unit's list never shows it
    if (type == (unsigned)FAZER && !FAZER_UNLOCKED()) return 0;
    return ((hidden_now(0) >> type) & 1u) ? 0 : 1;
}

// The text of the firmware's string object, as its walk keeps a row's type: the size at +0x14, the room at +0x18, the
// text in place at +4 while the room is under 16, else behind the pointer at +4. 0 for a size that cannot be.
static const char* text_of(const void* string) {
    const u8* s = (const u8*)string;
    u32 size = *(const u32*)(const void*)(s + 0x14), room = *(const u32*)(const void*)(s + 0x18);
    if (size > room || size >= (u32)NAME) return 0;      // no name of the unit's is that long
    if (room < 16u) return (const char*)(s + 4);
    return *(const char* const*)(const void*)(s + 4);
}

static int same(const char* a, const char* b) {
    for (u32 i = 0; i < (u32)NAME; ++i) {
        if (a[i] != b[i]) return 0;
        if (a[i] == 0) return 1;
    }
    return 0;
}

// At the place, for each row of every list the walk makes: the name to hand the walk's comparison so that it passes
// the row by (the row's own type), or 0 to let the walk go on as the firmware's loads say. Of the effect list's rows
// only the unit's effects some joined function hides; any other list's rows are the sequencers' unit's to say (base 86).
extern "C" const char* op1f_effect_hide_row(u32 rows, const void* type) OP1F_NAMED("op1f_effect_hide_row");
extern "C" const char* op1f_effect_hide_row(u32 rows, const void* type) {
    if (rows != (u32)EFFECT_LIST) return op1f_seq_hide_row(rows, type);
    if (op1f_effect_hide_joins == 0 || type == 0) return 0;
    const char* text = text_of(type);
    if (text == 0) return 0;
    u32 t = 0;
    while (t < (u32)TYPES && !same(text, NAMES[t])) ++t;
    if (t == (u32)TYPES || ((LISTED >> t) & 1u) == 0) return 0;     // a pack's effect, or the vocoder: as the firmware
    int guarded = 0;
    u32 hidden = hidden_now(&guarded);
    if (guarded) op1f_effect_hide_guarded = op1f_effect_hide_guarded + 1u;
    if (((hidden >> t) & 1u) == 0) return 0;
    op1f_effect_hide_rows_out = op1f_effect_hide_rows_out + 1u;
    return NAMES[t];
}
