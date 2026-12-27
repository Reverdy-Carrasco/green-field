// Made for OS 1.7.3 from this source's OS 1.7.0 form; every address the code uses is 1.7.3's; an address in a comment that the code does not use may still be 1.7.0's.
// Base 76: nothing is switched off for what a pack declares (the owner's rule, 2026-12-13). A layer's wave is switched
// off for two things only: one call over OP1F_STAGE_CYCLES_OFF, at once, as before; or the guard of the unit's whole
// sound (module/build_b76_guard.h), when the sound runs out of time while it plays and this wave grew or took the most. Each
// layer's Budget holds the guard's part of it (Op1fGuardPart, its slot the layer's card's, set at the catalog's first
// read), and each timed call's cycles are told to it beside the measuring unit's add. A wave the guard marks `tripped`
// is switched off the unit's own way before its next call (until its row is picked again), marked as the guard's
// (`off_guard`), and not called: the place's block passes as handed, as for any wave switched off. The rule of
// OP1F_STAGE_OVER_CALLS calls in one second over twice the declared cost and over it and OP1F_STAGE_CYCLES_SPARE is gone:
// what a wave declares is said in the lines and counted in the period line's "over", and switches nothing off. Each off
// line names the pack in the red box (op1f_lost_add: OP1F_LOST_BUDGET for the guard's, OP1F_LOST_SLOW_PICK for one
// call's, back at the next pick); a pick of the row re-arms the guard's part too (also a wave the guard marked that was
// not called since), and at the next frame the box is told that this wave is back (op1f_lost_back, once for each wave;
// the box counts the parts). Wherever the text below says a wave is timed and held to its cost, it is timed for the guard and held to
// these two rules.
//
// Base 85: a wave switched off is also given another go from PERFS (op1f_lfos_back, module/build_b85_back.h), re-armed
// as a pick of its row re-arms it: "until its row is picked again" means until then or until that go.
//
// Base 65: more values (module/build_r6e_card.h, "Base 65: more values"; the more unit, module/build_b64_more.h). A wave
// is handed an Op1fWaveBlockMore (216 bytes, OP1F_WAVE_MORE_BYTES), whatever its pack was built for: base 47's block as
// before, then the more values of the place's effect and of its engine, as the more unit hands them for the block's
// tick (op1f_more_wave_in) into the unit's own static copy (the audio thread's, 64 values a kind with their ranges);
// after the wave each value is held to its range and handed back (op1f_more_wave_out), for each kind with a count.
// Never for the master, which has no wave. The more unit's names are weak: away, the counts are 0.
//
// Step R11, base 35: the LFO unit, new. Layers of a sound's list of LFOs (module/build_r6e_card.h, "Base 35: layers").
// A pack asks for one with an ask of kind OP1F_ASK_LFO (11), its table the head of a kind
// (Op1fLfo, 28 bytes at base 35). The layer is a row of the list of LFO kinds (shift and T4) that rides over the unit's
// own LFO of the place: the unit's LFO stays under it and plays as always, and the row never reaches the firmware.
// Step R13: drum sounds ride again, the lists' start held at one head hook, LH, in place of the
// synth list's L1.
//
// What this unit does, by where it runs:
//   the catalog's read (the start's thread, op1f_lfos_catalog_read, called by the sequencer unit after the engines'
//       rows): the first call looks through the asks of kind 11 of the cards in use and registers those in order, ids
//       16 and on, with the row ids of the unit's six LFO kinds; every call adds the layers' rows to `lfo_types` (their
//       `default_params` copied from tremolo's row). op1f_lfos_row_is names those rows at the catalog's write
//   the start of a list of LFO kinds, the synth's or the drum's (the key thread, LH: op1f_lfo_start_do, at the head of
//       the firmware's LFO start (record), which both lists' starts call with their slot's record): the firmware's own
//       start through LH's room, then, for a synth or drum slot's record, the place's LFO as it stands taken (its kind
//       word, its eight words, its switch), the place marked as having its list open, and the start answered: the
//       layer's id where the place rides one, else the firmware's. Any other record: the firmware's answer alone
//   the LFO pick (the key thread, LG: op1f_lfo_pick_do, at the head of the firmware's pick): a layer's id is never
//       handed on (the guard). Picked in the open list, the place rides it, and the unit's LFO of the list's opening is
//       put back under it through the firmware's own pick of that kind, the eight words into the document and the
//       record's LFO apply; the switch the controller sets after the pick is put back at the next two frames after the
//       pick has returned. A layer without OP1F_LFO_DRUM picked on a drum's record: no ride, nothing handed on. Any
//       other id goes on unchanged; while the place's list is open it ends the place's ride first. With no layer
//       registered every call goes on at once
//   a frame (the display thread, op1f_lfos_frame, called by the effects unit at the end of its frame): the lines, the
//       member op1f_lfo read and written through the values unit (op1f_keeps_lfo_get, _set, told by op1f_lfos_changed),
//       the switch put back, the list's mark cleared once the screen asked is no longer the list's (45)
//   the page (op1f_lfos_standing, op1f_lfos_ahead, for the cards unit's stand-in entry 3): a place that rides a layer
//       whose pack chose its own page (OP1F_LAYER_PAGE_OWN), on the LFO screen of the kind the place holds now
//   the helpers' part for kind 11 (op1f_lfos_layer_start, _end, _page, called by the effects unit's op1f_layer_start,
//       op1f_layer_end and op1f_layer_page), from the pack's frame function
// Nothing of it ran on the audio thread up to base 46: an LFO layer had no function there. Base 47 adds one,
// below.
//
// Base 47: an LFO layer's wave (module/build_r6e_card.h, "Base 47"). A layer's table of 36 bytes or more may
// carry a function `wave` (not 0) and its cost behind the head. At the catalog's first read enrol keeps both and counts
// the layers with a wave in op1f_lfos_waves, before layer_count. Every write of a place's ride writes the place's byte
// op1f_lfos_wave_ride right behind it (the layer's number + 1 when that layer has a wave, else 0), and a ride that
// begins counts in ride_begins. On the audio thread the effects unit fills a block and calls op1f_lfos_wave_run once a
// block for a played place whose byte is not 0: the engines unit's part filled (weak names: away, the count is 0),
// `fresh` said, the wave called on a copy of the block, timed and held to the one-call limit and (base 76) told to the
// guard as an effect is (a Budget and account, the effects unit's rules), each written value held to its range, and
// the engines unit told. A switched-off
// wave is not called; a pick of its row (any place) re-arms it, R16's way, and so does a start. The frame says the
// lines: the switch-off, and the period line behind a quiet gate. The mark op1f_wave_1 is here.
//
// A place is 0 to 7 for a synth sound (its slot), 8 to 15 for a drum sound (8 + its slot), the drum's only for a layer
// with OP1F_LFO_DRUM (step R13). The drum's list shows every layer's row (the unit builds it from the same rows): a pick
// there of a layer without the flag starts no ride and hands the firmware nothing. Never the master. The checks of an
// ask are the cards unit's (its lfo_verdict, which says the line of a refusal): this unit says none of its own for a
// refusal.
//
// What the firmware needs of these, where the code meets it: the LFO start (record) answers a row's id; the LFO pick
// (record, id) puts the catalog row of that id onto the record (its kind and its default words) and applies it; the
// controller switches the LFO on after the pick; the kind word is 0 to 5 in the order tremolo, value, random, element,
// midi, velocity (6 for a name the firmware does not know), the catalog's ids 1 to 6. The catalog's rows are jsoncpp
// values of twelve bytes, the kind byte at +4. Nothing waits; the period line's average is divided by shifts. Compiled for the PC with OP1F_HOST
// defined: the stand-ins come in through a header of the PC's own (for tests this tree does not hold).

#include "build_b64_more.h"                             // base 65: the more unit's names, and with them module/build_r6e_card.h, first
#include "build_r6d_base.h"
#include "build_b70_lost.h"                            // Base 76: a pack's wave switched off, named in the red box
#include "build_b76_guard.h"                           // Base 76: the guard of the unit's whole sound, a part in each Budget
#include "build_b82_label.h"                           // Base 82: a label in the unit's lists
#include "build_b85_back.h"                            // Base 85: op1f_lfos_back, PERFS's call
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"     // the gate's half for the power popup, which this unit does not use
#endif
#include "build_q_quiet.h"                             // the gate of the waves' period line
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

typedef unsigned int u32;
typedef unsigned char u8;

typedef int (*StartRoomFn)(void* record);
typedef void (*WordsDocFn)(void* record, const u32* words);
typedef void (*ActiveDocFn)(void* record, int on);
typedef void (*OnSetFn)(u32 slot, int on);
typedef u32 (*OnReadFn)(u32 slot);
typedef void (*ApplyFn)(void* record);
typedef u32 (*ScreenOfFn)(u32 kind);
typedef void (*PickFn)(void* record, int id);
typedef const void* (*JsonMemberFn)(const void* value, const char* key);
typedef u32 (*JsonSizeFn)(const void* value);
typedef const void* (*JsonElementFn)(const void* value, u32 index);
typedef void (*JsonMakeFn)(void* value, int kind);
typedef void* (*JsonPlaceFn)(void* value, const char* key);
typedef void* (*JsonAppendFn)(void* array, const void* value);
typedef void* (*JsonAssignFn)(void* to, const void* from);
typedef void (*JsonDestroyFn)(void* value);
typedef void (*JsonTextFn)(void* value, const char* text);
typedef void (*JsonNumberFn)(void* value, int number);
typedef int (*JsonIntFn)(const void* value);

// LG's room (module/build_r11_layers.s): the firmware's LFO pick as it always was.
extern "C" u8 op1f_layer_lg_room[] OP1F_NAMED("op1f_layer_lg_room");
// LH's room (module/build_r11_layers.s): the firmware's LFO start (record) as it always was.
extern "C" u8 op1f_layer_lh_room[] OP1F_NAMED("op1f_layer_lh_room");

#ifdef OP1F_HOST
#include "mock_lfos_r11.h"                              // the PC's stand-ins: the firmware's memory and calls, the masks
#else
#define RD32(a) (*(volatile u32*)(a))
#define WR32(a, v) (*(volatile u32*)(a) = (u32)(v))
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#define BARRIER() asm volatile("" : : : "memory")
// the processor's cycle counter, read with a memory clobber, as the effects unit reads it (the PC's stand-ins
// bring their own).
static inline u32 cycles_now() {
    u32 c;
    asm volatile("%0 = CYCLES;" : "=d"(c) : : "memory");
    return c;
}
#define STOCK_LFO_WORDS_DOC ((WordsDocFn)0x8d4f3c84u)
#define STOCK_LFO_ACTIVE_DOC ((ActiveDocFn)0x8d4f3d0cu)
#define STOCK_LFO_ON_SYNTH ((OnSetFn)0x8d504308u)
#define STOCK_LFO_ON_SYNTH_READ ((OnReadFn)0x8d504290u)
#define STOCK_LFO_ON_DRUM ((OnSetFn)0x8d5042d8u)
#define STOCK_LFO_ON_DRUM_READ ((OnReadFn)0x8d504260u)
#define STOCK_LFO_APPLY_SYNTH ((ApplyFn)0x8d4f64c0u)
#define STOCK_LFO_APPLY_DRUM ((ApplyFn)0x8d4f4f90u)
#define STOCK_LFO_SCREEN_OF ((ScreenOfFn)0x8fc275e4u)
#define STOCK_JSON_MEMBER ((JsonMemberFn)0x8c084f74u)
#define STOCK_JSON_SIZE ((JsonSizeFn)0x8c084c22u)
#define STOCK_JSON_ELEMENT ((JsonElementFn)0x8c084ee0u)
#define STOCK_JSON_MAKE ((JsonMakeFn)0x8c085ba8u)
#define STOCK_JSON_PLACE ((JsonPlaceFn)0x8c085e84u)
#define STOCK_JSON_APPEND ((JsonAppendFn)0x8c085d54u)
#define STOCK_JSON_ASSIGN ((JsonAssignFn)0x8c0845b8u)
#define STOCK_JSON_DESTROY ((JsonDestroyFn)0x8c0844e0u)
#define STOCK_JSON_TEXT ((JsonTextFn)0x8c084430u)
#define STOCK_JSON_NUMBER ((JsonNumberFn)0x8c083b1cu)
#define STOCK_JSON_INT ((JsonIntFn)0x8c084840u)
#define ROOM_PICK(record, id) ((PickFn)(void*)op1f_layer_lg_room)((void*)(record), (int)(id))
#define ROOM_START(record) ((StartRoomFn)(void*)op1f_layer_lh_room)((void*)(record))
#endif

// The firmware's words (an enum of their own: they do not fit a signed number).
enum : u32 {
    SYNTH_KINDS = 0x119035a0u,          // a slot's LFO kind, a word a slot; the drum's behind them
    DRUM_KINDS = 0x119035c0u,
    SYNTH_WORDS = 0x119037e0u,          // a slot's eight LFO words, 32 bytes a slot
    DRUM_WORDS = 0x11903ae0u,
    SYNTH_SHOWN = 0x11904704u,          // the slot the GUI shows, the synth's and the drum's
    DRUM_SHOWN = 0x11904708u,
    CURRENT_MODE = 0x8400f978u,         // the mode: 0 synth, 1 drum, 2 tape, 3 mixer
    SYNTH_RECORDS = 0x080235dcu,        // a slot's record, 52 bytes a slot
    DRUM_RECORDS = 0x0802377cu
};

// Base 35's words (module/build_r6e_card.h), named here where that header is not read, as the cards unit does.
#ifndef OP1F_BUILD_R6E_CARD_H
enum { OP1F_ASK_LFO = 11, OP1F_LFO_DRUM = 1, OP1F_LFOS_MOST = 8 };
enum { OP1F_LAYER_PAGE_UNIT = 0, OP1F_LAYER_PAGE_OWN = 1 };
#endif

enum {
    LAYERS = OP1F_LFOS_MOST, SLOTS = 8, DRUM = OP1F_PLACE_DRUM, PLACES = DRUM + SLOTS, WORDS = 8, KINDS = 6, ID_FIRST = 16, NAME = OP1F_KIND_NAME,
    TABLE_BYTES = 28, CARDS = OP1F_SLOTS_MOST, CARD_4_BYTES = OP1F_CARD_LEVEL_4_BYTES, RECORD_BYTES = 52, LIST_SCREEN = 45,
    OPEN_FRAMES = 64, BACK_FRAMES = 2, RIDE_LINES = 32, MEMBER_ROOM = 64,
    KIND_INT = 1, KIND_UINT = 2, KIND_STRING = 4, KIND_ARRAY = 6, KIND_OBJECT = 7, KIND_AT = 4
};
static_assert(sizeof(Op1fKindHead) == TABLE_BYTES, "an LFO layer's table is the head, 28 bytes at base 35");

// Base 47: a table with a wave, the most a wave declares; the budget's limit, level 6's one-call limit as the effects
// unit takes it (Base 76: the only one); the period of the lines.
enum { WAVE_TABLE_BYTES = OP1F_LFO_WAVE_BYTES, WAVE_CYCLES_MOST = OP1F_WAVE_CYCLES_MOST, WAVE_EFFECT_VALUES = 4, WAVE_ENGINE_VALUES = 8,
       PERIOD_FRAMES = 256 };
static_assert(sizeof(Op1fLfoWave) == WAVE_TABLE_BYTES, "an LFO layer with a wave is 36 bytes at base 47");
static const u32 CYCLES_OFF = (u32)OP1F_STAGE_CYCLES_OFF;

static const char LOG_FILE[] = "../src/main/op1f_lfos.cpp";
static const char KEY_LIST[] = "lfo_types";
static const char KEY_TYPE[] = "type";
static const char KEY_ID[] = "id";
static const char KEY_DEFAULTS[] = "default_params";

// The unit's six LFO kinds, by the kind word's number.
static const char KIND_NAMES[KINDS][NAME] = {"tremolo", "value", "random", "element", "midi", "velocity"};

// ---- from the cards unit ----

// R20 (base 42): the cards unit's list is op1f_cards_2 (module/build_r3_base.h), up to OP1F_SLOTS_MOST slots,
// read past op1f_cards_lists (or a name of the cards unit's that calls it).
// The card's slot + 1 while the base calls that card's frame function on the caller's stack, else 0.
extern "C" u32 op1f_cards_calling() OP1F_NAMED("op1f_cards_calling");

// ---- from the values unit (module/build_r6b_keeps.cpp): the base's third member, op1f_lfo ----

extern "C" int op1f_keeps_lfo_get(unsigned where, unsigned which, char* out, unsigned room) OP1F_NAMED("op1f_keeps_lfo_get");
extern "C" int op1f_keeps_lfo_set(unsigned where, unsigned which, const char* text) OP1F_NAMED("op1f_keeps_lfo_set");

// ---- what this unit offers ----

extern "C" void op1f_lfos_catalog_read(void* document) OP1F_NAMED("op1f_lfos_catalog_read");
extern "C" int op1f_lfos_row_is(const void* row) OP1F_NAMED("op1f_lfos_row_is");
extern "C" void op1f_lfos_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("op1f_lfos_changed");
extern "C" int op1f_lfo_start_do(void* record) OP1F_NAMED("op1f_lfo_start_do");
extern "C" void op1f_lfo_pick_do(unsigned record, unsigned id) OP1F_NAMED("op1f_lfo_pick_do");
extern "C" void op1f_lfos_frame() OP1F_NAMED("op1f_lfos_frame");
extern "C" int op1f_lfos_standing(Op1fStanding* out, unsigned* mode, unsigned* screen) OP1F_NAMED("op1f_lfos_standing");
extern "C" int op1f_lfos_ahead(Op1fStanding* out, unsigned* mode, unsigned* screen) OP1F_NAMED("op1f_lfos_ahead");
extern "C" int op1f_lfos_layer_start(const Op1fCard* card, unsigned ask, unsigned place) OP1F_NAMED("op1f_lfos_layer_start");
extern "C" int op1f_lfos_layer_end(const Op1fCard* card, unsigned ask, unsigned place) OP1F_NAMED("op1f_lfos_layer_end");
extern "C" int op1f_lfos_layer_page(const Op1fCard* card, unsigned ask, unsigned which) OP1F_NAMED("op1f_lfos_layer_page");
extern "C" unsigned op1f_lfos_riding(const Op1fCard* card, unsigned ask) OP1F_NAMED("op1f_lfos_riding");

// ---- Base 47: what this unit offers for the waves (module/build_r5_base.h, module/build_r6d_base.h) ----

volatile unsigned op1f_lfos_waves;
volatile unsigned char op1f_lfos_wave_ride[16];
static_assert(sizeof(op1f_lfos_wave_ride) == (unsigned)OP1F_PLACE_DRUM * 2u, "a byte for each place, the synth's eight and the drum's eight");
extern "C" const unsigned op1f_wave_1 OP1F_NAMED("op1f_wave_1");
const unsigned op1f_wave_1 = 1;

// ---------------------------------------------------------------- the registry

// a wave's budget, the effects unit's Budget: the audio thread writes it, the display thread reads it, the key
// thread re-arms it while `off` (R16's rule), or masked (Base 76: a wave the guard marked).
struct Budget {
    volatile u32 off;                                  // switched off until the layer's row is picked again, or the next start
    volatile u32 off_cycles;                           // the one call's cycles; Base 76: the guard's, the wave's mean cycles a block in the blocks over
    volatile u32 off_from, off_guard;                  // Base 76: the guard's, its mean before them; 1 when the guard switched it off
    u32 off_said;
    u32 lost;                                          // Base 76: the red box's reason told at the off line (0 none): the display thread's
    Op1fGuardPart guard;                               // Base 76: the guard's part: the audio thread adds, a re-arm clears
};

struct Layer {
    const Op1fKindHead* head;
    u32 slot, ask;                                     // the card's slot in op1f_cards_2, the ask's number in its list
    u32 flags;                                         // the head's, OP1F_LFO_DRUM
    volatile u32 page;                                // OP1F_LAYER_PAGE_UNIT or _OWN, the pack's choice
    char name[NAME];
    void (*wave)(Op1fWaveBlock* now);                  // the wave, 0 for none (a 28-byte table)
    u32 cycles;                                        // its cost, 1 to WAVE_CYCLES_MOST
    Budget budget;
    volatile u32 calls, sum, most, over;               // this period's: the audio thread writes, the display thread reads and clears masked
};
static Layer layers[LAYERS];
// Base 82: a layer's label, by its number: the text its row shows (in its pack's table), 0 for its name; and why one it
// carries does not show (OP1F_B82_...). Beside the records.
static const char* labels[LAYERS];
static u8 label_why[LAYERS];
static volatile u32 layer_count;                       // the layers registered, written once at the catalog's first read

struct Candidate { const Op1fKindHead* head; u32 slot, ask; };
static Candidate candidates[LAYERS];
static u32 candidate_count;
static u32 checked;
enum { LIST_NOT_OBJECT = 1, LIST_NOT_ARRAY = 2, LIST_NO_KIND = 3 };
static u32 list_state;                                 // 0 when the layers were registered, else why not
static u32 stock_ids[KINDS];                           // the row id of each of the unit's kinds, 0 where the catalog has none
static u32 kind_screens[KINDS];                        // the LFO screen of each kind, read at the first frame
static volatile u32 rows_added;

// ---------------------------------------------------------------- the places: the synth's eight slots, the drum's eight

struct Place {
    volatile u32 ride;                                 // the layer's number + 1, 0 for none
    u32 member_dirty;                                  // the member to be written again at a frame (OP1F_NOT_NOW)
    u32 absent_said;
    // The place's LFO as it stood when its list opened (the key thread writes it, at LH).
    u32 snap_kind, snap_on;
    u32 snap_words[WORDS];
    // The switch to put back after a layer's pick: the ride it is for, the switch, the frames left (the display thread's).
    volatile u32 back_ride, back_on;
    u32 back_frames;
    u32 open_frames;
};
static Place places[PLACES];

// What the key thread and the values unit tell the display thread: a bit a place, set and taken under a mask.
static volatile u32 picked;                            // a ride begun by a pick
static volatile u32 ended;                             // a ride ended by a pick
static volatile u32 told;                              // the values unit told a load, a start, a drop
static volatile u32 back;                              // a switch to put back
static volatile u32 list_open;                         // the place's list of LFO kinds is open (LH)
static volatile u32 list_seen;                         // and the frame saw its screen asked

// a place's rides begun (a pick, op1f_layer_start, a load or a start found by read_member), for `fresh`.
static volatile u32 ride_begins[PLACES];

// the audio thread's own words of a place's last call of a wave: the ride_begins it saw, the tick it was in.
struct WaveSeen { u32 called, begins, tick; };
static WaveSeen wave_seen[PLACES];

static struct {
    u32 first_done;
    u32 ride_lines;
    int countdown;                                     // frames to the next period line
    QuietGate gate;
} unit;

// ---------------------------------------------------------------- small helpers

static int same_text(const char* a, const char* b, u32 most) {
    for (u32 i = 0; i < most; ++i) {
        if (a[i] != b[i]) return 0;
        if (a[i] == 0) return 1;
    }
    return 1;
}

static void copy_name(char* to, const char* from) {
    u32 i = 0;
    for (; i + 1 < (u32)NAME && from[i]; ++i) to[i] = from[i];
    for (; i < (u32)NAME; ++i) to[i] = 0;
}

static u32 place_kind(u32 place) {
    return place < (u32)DRUM ? RD32(SYNTH_KINDS + 4u * place) : RD32(DRUM_KINDS + 4u * (place - (u32)DRUM));
}

static u32 place_words(u32 place) {
    return place < (u32)DRUM ? SYNTH_WORDS + 32u * place : DRUM_WORDS + 32u * (place - (u32)DRUM);
}

static u32 place_on(u32 place) {
    return (place < (u32)DRUM ? STOCK_LFO_ON_SYNTH_READ(place) : STOCK_LFO_ON_DRUM_READ(place - (u32)DRUM)) != 0 ? 1u : 0u;
}

static u32 place_record(u32 place) {
    return place < (u32)DRUM ? SYNTH_RECORDS + (u32)RECORD_BYTES * place : DRUM_RECORDS + (u32)RECORD_BYTES * (place - (u32)DRUM);
}

// A record's place, by its address: 1 and `place` for one of the sixteen slots' records, else 0.
static int record_place(u32 record, u32* place) {
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        if (record == SYNTH_RECORDS + (u32)RECORD_BYTES * s) { *place = s; return 1; }
        if (record == DRUM_RECORDS + (u32)RECORD_BYTES * s) { *place = (u32)DRUM + s; return 1; }
    }
    return 0;
}

// The switch of a place's LFO set as its own key sets it: the on byte, and the record's document.
static void set_switch(u32 place, u32 on) {
    if (place < (u32)DRUM) STOCK_LFO_ON_SYNTH(place, (int)on);
    else STOCK_LFO_ON_DRUM(place - (u32)DRUM, (int)on);
    STOCK_LFO_ACTIVE_DOC((void*)place_record(place), (int)on);
}

// The record's LFO apply, the synth's or the drum's.
static void apply(u32 place, u32 record) {
    if (place < (u32)DRUM) STOCK_LFO_APPLY_SYNTH((void*)record);
    else STOCK_LFO_APPLY_DRUM((void*)record);
}

// May the layer ride the place: every synth slot; a drum slot with OP1F_LFO_DRUM.
static int may_ride(const Layer* l, u32 place) {
    return place < (u32)DRUM || (place < (u32)PLACES && (l->flags & (u32)OP1F_LFO_DRUM) != 0);
}

static const Layer* riding(u32 place) {
    u32 r = places[place].ride;
    if (r == 0 || r > layer_count) return 0;
    return &layers[r - 1u];
}

// a place's ride written, and right behind it the place's byte for the waves: the layer's number + 1 when that
// layer has a wave, else 0. `begins` 1 when a ride begins (counted for `fresh`). Inside the caller's mask, where it has
// one.
static void ride_is(u32 place, u32 r, u32 begins) {
    places[place].ride = r;
    op1f_lfos_wave_ride[place] = (u8)(r != 0 && r <= layer_count && layers[r - 1u].wave != 0 ? r : 0u);
    if (begins) ++ride_begins[place];
}

static int slot_of(const Op1fCard* card) {
    op1f_cards_lists();                                                             // R20 (base 42)
    u32 seen = op1f_cards_2.count > (u32)CARDS ? (u32)CARDS : op1f_cards_2.count;
    if (card == 0) return -1;
    for (u32 i = 0; i < seen; ++i)
        if (op1f_cards_2.slots[i].card == card) return op1f_cards_verdict(i) == 0 ? (int)i : -1;
    return -1;
}

static u32 kind(const void* value) {
    return ((const volatile u8*)value)[KIND_AT];
}

static const char* text_of(const void* value) {
    if (kind(value) != (u32)KIND_STRING) return 0;
    const char* text = *(const char* const*)value;
    return text ? text : "";
}

// ---------------------------------------------------------------- the registration, at the catalog's read

static int plain_name(const char* name) {
    u32 n = 0;
    for (; n < (u32)NAME && name[n]; ++n) {
        char c = name[n];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_')) return 0;
    }
    return n != 0 && n < (u32)NAME;
}

static int inside(u32 at, const Op1fCardSlot* slot, u32 bytes) {
    return at >= slot->first && at < slot->end && slot->end - at >= bytes;
}

// Whether an ask of kind 11 is in order, by the cards unit's rules (its lfo_verdict): its table at least the head, in
// its pack on a word, the head saying the ask's bytes; its name plain, 1 to 15 characters, none of the unit's kinds nor
// a layer's taken before it; no flag but OP1F_LFO_DRUM; its `shown` 0 or of its pack on an even address; eight at most.
// Base 47: a table of 36 bytes or more whose wave is not 0 carries one: the wave of its pack on an even address
// and its cost 1 to WAVE_CYCLES_MOST. Any other table of 28 or more is a plain layer, as on base 46.
static int in_order(const Op1fAsk* ask, const Op1fCardSlot* slot) {
    const Op1fKindHead* h = (const Op1fKindHead*)ask->what;
    if (h == 0 || ask->bytes < (u32)TABLE_BYTES || ask->bytes > (u32)OP1F_ASK_BYTES_MOST) return 0;
    if (!inside((u32)h, slot, ask->bytes >= (u32)WAVE_TABLE_BYTES ? (u32)WAVE_TABLE_BYTES : (u32)TABLE_BYTES) || ((u32)h & 3u) != 0 || h->bytes != ask->bytes) return 0;
    if (!plain_name(h->name)) return 0;
    for (u32 k = 0; k < (u32)KINDS; ++k)
        if (same_text(h->name, KIND_NAMES[k], NAME)) return 0;
    for (u32 c = 0; c < candidate_count; ++c)
        if (same_text(candidates[c].head->name, h->name, NAME)) return 0;
    if ((h->flags & ~(u32)OP1F_LFO_DRUM) != 0) return 0;
    u32 f = (u32)h->shown;
    if (f != 0 && (f < slot->first || f >= slot->end || (f & 1u) != 0)) return 0;
    const Op1fLfoWave* w = (const Op1fLfoWave*)h;
    if (ask->bytes >= (u32)WAVE_TABLE_BYTES && w->wave != 0) {
        u32 wave = (u32)w->wave;
        if (wave < slot->first || wave >= slot->end || (wave & 1u) != 0) return 0;
        if (w->cycles < 1u || w->cycles > (u32)WAVE_CYCLES_MOST) return 0;
    }
    return candidate_count < (u32)LAYERS;
}

// The asks of kind OP1F_ASK_LFO of the cards the base uses, in the list's order and each card's.
static void look_through() {
    op1f_cards_lists();                                                             // R20 (base 42)
    u32 seen = op1f_cards_2.count > (u32)CARDS ? (u32)CARDS : op1f_cards_2.count;
    for (u32 i = 0; i < seen; ++i) {
        if (op1f_cards_verdict(i) != 0) continue;
        const Op1fCardSlot* slot = &op1f_cards_2.slots[i];
        const Op1fCard* card = slot->card;
        if (card->bytes < (u32)CARD_4_BYTES || card->level < 8u || card->asks == 0) continue;
        u32 asks = card->ask_count > (u32)OP1F_ASKS_MOST ? (u32)OP1F_ASKS_MOST : card->ask_count;
        for (u32 k = 0; k < asks; ++k) {
            const Op1fAsk* ask = &card->asks[k];
            if (ask->kind != (u32)OP1F_ASK_LFO || !in_order(ask, slot)) continue;
            Candidate* c = &candidates[candidate_count++];
            c->head = (const Op1fKindHead*)ask->what;
            c->slot = i;
            c->ask = k;
        }
    }
}

// The row of `list` whose `type` is the text `name`, or 0.
static const void* row_named(const void* list, const char* name) {
    u32 count = STOCK_JSON_SIZE(list);
    for (u32 i = 0; i < count; ++i) {
        const void* row = STOCK_JSON_ELEMENT(list, i);
        if (kind(row) != (u32)KIND_OBJECT) continue;
        const char* text = text_of(STOCK_JSON_MEMBER(row, KEY_TYPE));
        if (text && same_text(text, name, NAME)) return row;
    }
    return 0;
}

// The row a layer's `default_params` are copied from: tremolo's, else the first of the unit's kinds the list holds.
static const void* source_row(const void* list) {
    for (u32 k = 0; k < (u32)KINDS; ++k) {
        const void* row = row_named(list, KIND_NAMES[k]);
        if (row) return row;
    }
    return 0;
}

// Base 82: whether a label is a text of the unit's own rows: a row of the list as the first read holds it (the unit's
// own, before the packs' rows), or one of the unit's own LFO kinds.
static int label_theirs(const void* list, const char* label) {
    if (row_named(list, label) != 0) return 1;
    for (u32 k = 0; k < (u32)KINDS; ++k)
        if (same_text(label, KIND_NAMES[k], NAME)) return 1;
    return 0;
}

// Base 82: a row's number in the list (its `id`), or -1 for a row with none. The base knows its own rows by it: their
// text is a label where one shows.
static int row_number(const void* row) {
    if (kind(row) != (u32)KIND_OBJECT) return -1;
    const void* id = STOCK_JSON_MEMBER(row, KEY_ID);
    if (id == 0 || (kind(id) != (u32)KIND_INT && kind(id) != (u32)KIND_UINT)) return -1;
    return STOCK_JSON_INT(id);
}

// Base 82: whether `list` holds the row of number `id`.
static int row_there(const void* list, u32 id) {
    u32 count = STOCK_JSON_SIZE(list);
    for (u32 i = 0; i < count; ++i)
        if (row_number(STOCK_JSON_ELEMENT(list, i)) == (int)id) return 1;
    return 0;
}

// The candidates registered in order, ids 16 and on, with the row ids of the unit's kinds; none when the list holds
// none of the unit's kinds.
static void enrol(const void* list) {
    u32 found = 0, waves = 0;
    for (u32 k = 0; k < (u32)KINDS; ++k) {
        const void* row = row_named(list, KIND_NAMES[k]);
        const void* id = row ? STOCK_JSON_MEMBER(row, KEY_ID) : 0;
        stock_ids[k] = id != 0 && (kind(id) == (u32)KIND_INT || kind(id) == (u32)KIND_UINT) ? (u32)STOCK_JSON_INT(id) : 0u;
        if (stock_ids[k] != 0) ++found;
    }
    if (found == 0) {
        list_state = LIST_NO_KIND;
        return;
    }
    for (u32 c = 0; c < candidate_count; ++c) {
        Layer* l = &layers[c];
        l->head = candidates[c].head;
        l->slot = candidates[c].slot;
        l->ask = candidates[c].ask;
        l->flags = l->head->flags;
        l->page = OP1F_LAYER_PAGE_UNIT;
        copy_name(l->name, l->head->name);
        const Op1fLfoWave* w = (const Op1fLfoWave*)l->head;
        if (l->head->bytes >= (u32)WAVE_TABLE_BYTES && w->wave != 0) {             // a wave and its cost
            l->wave = w->wave;
            l->cycles = w->cycles;
            l->budget.guard.slot = l->slot;                                         // Base 76: the guard's part's pack, before any call
            ++waves;
        }
        u32 why = 0;                                                                // base 82: its label, behind base 47's wave
        labels[c] = op1f_b82_label_in(l->head, l->head->bytes, (u32)OP1F_B82_AT_LFO, 1, &why);
        label_why[c] = (u8)why;
    }
    op1f_b82_hold(labels, label_why, candidate_count, layers[0].name, (u32)sizeof(Layer), list, label_theirs);   // base 82: before any row is added
    op1f_lfos_waves = waves;                                                        // before the objects are made, and before the count
    BARRIER();                                                                      // every record whole before the word that counts them
    layer_count = candidate_count;
}

static void add_row(void* list, u32 n, const void* source) {
    u32 row[3], value[3];
    STOCK_JSON_MAKE(row, KIND_OBJECT);
    STOCK_JSON_TEXT(value, labels[n] ? labels[n] : layers[n].name);              // base 82: its label where one shows
    STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(row, KEY_TYPE), value);
    STOCK_JSON_DESTROY(value);
    STOCK_JSON_NUMBER(value, (int)((u32)ID_FIRST + n));
    STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(row, KEY_ID), value);
    STOCK_JSON_DESTROY(value);
    STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(row, KEY_DEFAULTS), STOCK_JSON_MEMBER(source, KEY_DEFAULTS));
    STOCK_JSON_APPEND(list, row);
    STOCK_JSON_DESTROY(row);
}

extern "C" void op1f_lfos_catalog_read(void* document) {
    if (!checked) {
        checked = 1;
        look_through();
        if (candidate_count == 0) return;
        if (kind(document) != (u32)KIND_OBJECT) list_state = LIST_NOT_OBJECT;
        else if (kind(STOCK_JSON_MEMBER(document, KEY_LIST)) != (u32)KIND_ARRAY) list_state = LIST_NOT_ARRAY;
        if (list_state) return;
        enrol(STOCK_JSON_MEMBER(document, KEY_LIST));
    }
    u32 n = layer_count;
    if (n == 0 || kind(document) != (u32)KIND_OBJECT) return;
    const void* list = STOCK_JSON_MEMBER(document, KEY_LIST);
    if (kind(list) != (u32)KIND_ARRAY) return;
    const void* source = source_row(list);
    if (source == 0) return;
    for (u32 i = 0; i < n; ++i) {
        if (row_there(list, (u32)ID_FIRST + i)) continue;                           // base 82: by its number, not its text
        add_row(STOCK_JSON_PLACE(document, KEY_LIST), i, source);
        ++rows_added;
    }
}

// At the catalog's write, under the database's lock: only the JSON functions' readers are called.
// Base 82: a row the base added is known by its number, ids 16 to 16 + the count - 1, whatever its text (a label).
extern "C" int op1f_lfos_row_is(const void* row) {
    u32 n = layer_count;
    if (n == 0) return 0;
    int id = row_number(row);
    return id >= (int)ID_FIRST && (u32)id - (u32)ID_FIRST < n ? 1 : 0;
}

// ---------------------------------------------------------------- LH: a list of LFO kinds opens

// The place's LFO as it stands taken, the list marked open; the start the list opens on answered.
static u32 list_starts(u32 place, u32 start) {
    Place* p = &places[place];
    u32 bit = 1u << place, mask;
    u32 words = place_words(place);
    MASK_OFF(mask);
    p->snap_kind = place_kind(place);
    for (u32 i = 0; i < (u32)WORDS; ++i) p->snap_words[i] = RD32(words + 4u * i);
    MASK_ON(mask);
    u32 on = place_on(place);
    MASK_OFF(mask);
    p->snap_on = on;
    list_open |= bit;
    list_seen &= ~bit;
    p->open_frames = 0;
    u32 r = p->ride;
    MASK_ON(mask);
    if (r != 0 && r <= layer_count) return (u32)ID_FIRST + r - 1u;
    return start;
}

// The head of the firmware's LFO start (record), from LH's entry: the key thread, the synth's list and the drum's (their
// starts of a slot call it with the slot's record, and nothing else calls it). The firmware's answer first, through
// the room; then, for a slot's record, the snapshot and the mark. Any other record: the firmware's answer alone.
extern "C" int op1f_lfo_start_do(void* record) {
    int start = ROOM_START(record);
    u32 place = 0;
    if (layer_count == 0 || !record_place((u32)record, &place)) return start;
    return (int)list_starts(place, (u32)start);
}

// ---------------------------------------------------------------- the wave, on the audio thread

// R16's way (the effects unit's budget_rearm): another go after a switch-off, the counters first, `off` last. Called
// masked (Base 76: op1f_lfo_pick_do), and so while `off` is set too, when the audio thread leaves the budget alone
// (op1f_lfos_wave_run calls no wave then). Base 76: the guard's part re-armed too (`tripped` cleared, its measures begun
// anew) before `off` is; the red box is told at the next frame (lost_backs: `off_said` cleared here is the mark).
static __attribute__((noinline)) void budget_rearm(Budget* b) {
    b->off_cycles = b->off_from = b->off_guard = 0;
    b->off_said = 0;
    op1f_guard_rearm(&b->guard);                                                    // Base 76
    BARRIER();
    b->off = 0;
}

// A call timed and counted, as the effects unit's account: counted for the period line ("over": over what the wave
// declares, which switches nothing off), and off at once over CYCLES_OFF. Base 76: that is the only rule here; the rule
// of OP1F_STAGE_OVER_CALLS calls in one second over twice the declared cost is gone, and the guard decides the rest
// (guard_off).
// Base 75: each pack's cycles on the sound's thread, a running total by its card's slot, the measuring unit's to read
// (module/build_b75_usage.cpp): one add a call.
#ifndef OP1F_HOST
#include "build_b75_usage_add.h"                    // the slot's total and its heaviest block
#define USAGE_ADD(slot, took) op1f_usage_add(slot, took)
#define USAGE_SUB(slot, took) op1f_usage_sub(slot, took)
#else
#define USAGE_ADD(slot, took) ((void)0)
#define USAGE_SUB(slot, took) ((void)0)
#endif

// Base 75: how many of a slot's layers have a wave, for the measuring unit (module/build_b75_usage.cpp). The display
// thread.
extern "C" u32 op1f_lfos_usage(u32 slot) OP1F_NAMED("op1f_lfos_usage");
extern "C" u32 op1f_lfos_usage(u32 slot) {
    u32 parts = 0, n = layer_count;
    for (u32 i = 0; i < n && i < (u32)LAYERS; ++i)
        if (layers[i].slot == slot && layers[i].wave != 0) ++parts;
    return parts;
}

static void account(Layer* l, u32 took) {
    Budget* b = &l->budget;
    u32 sum = l->sum + took;
    l->sum = sum < took ? 0xffffffffu : sum;
    ++l->calls;
    if (took > l->most) l->most = took;
    if (took > l->cycles) ++l->over;
    if (took > CYCLES_OFF) {
        b->off_guard = 0;
        b->off_cycles = took;
        b->off = 1;                                                                 // last
    }
}

// Base 76: a wave the guard marked (`tripped`) switched off the unit's own way, before its next call: the guard's two
// figures kept for the line, marked as the guard's, `off` last. Nothing is done for a wave switched off already.
static void guard_off(Budget* b) {
    if (b->off) return;
    b->off_cycles = b->guard.tripped;
    b->off_from = b->guard.from;
    b->off_guard = 1;
    b->off = 1;                                                                     // last
}

static int held(int v, int low, int high) {
    return v < low ? low : v > high ? high : v;
}

// Base 65: the more values a wave is handed, of the effect and of the engine, the LFO unit's own copy for the call (the
// audio thread's alone, never on its stack): the values in and out, their ranges. The more unit fills them
// (op1f_more_wave_in) and takes what the wave left (op1f_more_wave_out).
enum { MORE_KINDS = 2 };
static int more_values[MORE_KINDS][OP1F_MORE_MOST], more_low[MORE_KINDS][OP1F_MORE_MOST], more_high[MORE_KINDS][OP1F_MORE_MOST];

// The effects unit's call, once a block for a played place, the block's effect part filled. 0, and the block as
// handed, when the place rides no wave or the wave is switched off; else the wave called on a copy of the block, each
// value it wrote held to the range handed, the engines unit told, and 1. Base 65: the copy is an Op1fWaveBlockMore, the
// more values of the place's effect and engine behind base 47's block (their counts 0 when the more unit is away or
// the place has none), each held to its range after the wave and handed back to the more unit.
extern "C" int op1f_lfos_wave_run(Op1fWaveBlock* b) {
    u32 place = b->place;
    if (place >= (u32)PLACES) return 0;
    u32 r = op1f_lfos_wave_ride[place];
    if (r == 0 || r > layer_count) return 0;
    Layer* l = &layers[r - 1u];
    if (l->wave == 0) return 0;
    if (l->budget.guard.tripped != 0) guard_off(&l->budget);                       // Base 76: marked by the guard: off, not called
    if (l->budget.off) return 0;
    WaveSeen* seen = &wave_seen[place];
    u32 begins = ride_begins[place];
    b->fresh = !seen->called || seen->begins != begins || seen->tick + 1u != b->blocks ? 1u : 0u;
    seen->called = 1;
    seen->begins = begins;
    seen->tick = b->blocks;
    int engines = place < (u32)SLOTS && &op1f_engines_wave_in != 0 && &op1f_engines_wave_out != 0;
    if (engines) op1f_engines_wave_in(place, b);
    else b->engine_count = 0;
    Op1fWaveBlockMore now;                                                          // the pack writes the copy: the counts and ranges stay ours
    now.wave = *b;
    now.wave.bytes = OP1F_WAVE_MORE_BYTES;                                          // base 65: the more values behind base 47's block
    u32 more[MORE_KINDS] = {0, 0};                                                  // [OP1F_MORE_ENGINE], [OP1F_MORE_EFFECT]
    if (&op1f_more_wave_in != 0 && &op1f_more_wave_out != 0)
        for (u32 k = 0; k < (u32)MORE_KINDS; ++k) {
            u32 n = op1f_more_wave_in(place, k, b->blocks, more_values[k], more_low[k], more_high[k]);
            more[k] = n > (u32)OP1F_MORE_MOST ? 0u : n;
        }
    now.effect_more_count = more[OP1F_MORE_EFFECT];
    now.effect_more = more_values[OP1F_MORE_EFFECT];
    now.effect_more_low = more_low[OP1F_MORE_EFFECT];
    now.effect_more_high = more_high[OP1F_MORE_EFFECT];
    now.engine_more_count = more[OP1F_MORE_ENGINE];
    now.engine_more = more_values[OP1F_MORE_ENGINE];
    now.engine_more_low = more_low[OP1F_MORE_ENGINE];
    now.engine_more_high = more_high[OP1F_MORE_ENGINE];
    u32 began = cycles_now();
    l->wave(&now.wave);
    u32 took = cycles_now() - began;
    account(l, took);
    USAGE_ADD(l->slot, took);                                                       // base 75
    op1f_guard_add(&l->budget.guard, took);                                         // Base 76: the guard's measure of the wave
    u32 effects = b->effect_count > (u32)WAVE_EFFECT_VALUES ? (u32)WAVE_EFFECT_VALUES : b->effect_count;
    for (u32 i = 0; i < effects; ++i) b->effect_values[i] = held(now.wave.effect_values[i], b->effect_low[i], b->effect_high[i]);
    u32 values = b->engine_count > (u32)WAVE_ENGINE_VALUES ? (u32)WAVE_ENGINE_VALUES : b->engine_count;
    for (u32 i = 0; i < values; ++i) b->engine_values[i] = held(now.wave.engine_values[i], b->engine_low[i], b->engine_high[i]);
    if (engines) op1f_engines_wave_out(place, b);
    for (u32 k = 0; k < (u32)MORE_KINDS; ++k) {                                     // base 65: held, and handed back (a wave_in with a count has its wave_out)
        if (more[k] == 0) continue;
        for (u32 i = 0; i < more[k]; ++i) more_values[k][i] = held(more_values[k][i], more_low[k][i], more_high[k][i]);
        op1f_more_wave_out(place, k, more_values[k]);
    }
    return 1;
}

// ---------------------------------------------------------------- LG: the LFO pick

// A pick of another row ends the place's ride, while its list is open. Inside no mask.
static void end_by_pick(u32 place) {
    u32 bit = 1u << place, mask;
    MASK_OFF(mask);
    if (places[place].ride != 0 && (list_open & bit) != 0) {
        ride_is(place, 0, 0);
        ended |= bit;
        picked &= ~bit;
        back &= ~bit;
    }
    MASK_ON(mask);
}

// The head of the firmware's pick (record, id), from LG's entry: the key thread, and `lfo` 11's own calls.
extern "C" void op1f_lfo_pick_do(unsigned record, unsigned id) {
    u32 n = layer_count;
    if (n == 0) {                                                                   // no layer: the firmware's pick at once
        ROOM_PICK(record, id);
        return;
    }
    int ours = id >= (u32)ID_FIRST && id < (u32)ID_FIRST + n;
    u32 place = 0;
    if (!record_place(record, &place)) {
        if (!ours) ROOM_PICK(record, id);                                           // the guard: a layer's id never goes on
        return;
    }
    if (!ours) {
        end_by_pick(place);
        ROOM_PICK(record, id);
        return;
    }
    u32 k = id - (u32)ID_FIRST, bit = 1u << place, mask;
    Budget* b = &layers[k].budget;
    if (b->off || b->guard.tripped != 0) {                                          // a wave switched off gets another go (R16's rule); Base 76:
        MASK_OFF(mask);                                                             // and one the guard marked, not called since: masked, as
        budget_rearm(b);                                                            // the audio thread may call it meanwhile
        MASK_ON(mask);
    }
    if (!may_ride(&layers[k], place)) {                                             // a layer the drum does not take: no ride, nothing handed on
        end_by_pick(place);                                                         // the cursor left the row the place rode
        return;
    }
    Place* p = &places[place];
    MASK_OFF(mask);
    u32 open = list_open & bit;
    u32 was = p->ride;
    u32 again = was == k + 1u && open && place_kind(place) == p->snap_kind;          // the list's own pick of the row it opened on
    ride_is(place, k + 1u, was != k + 1u ? 1u : 0u);
    if (was != k + 1u) {
        picked |= bit;
        ended &= ~bit;
    }
    u32 kind_then = p->snap_kind, on_then = p->snap_on;
    u32 words[WORDS];
    for (u32 i = 0; i < (u32)WORDS; ++i) words[i] = p->snap_words[i];
    MASK_ON(mask);
    if (!open) return;                                                              // outside the list: the ride over the LFO as it stands
    u32 stock = !again && kind_then < (u32)KINDS ? stock_ids[kind_then] : 0u;
    if (stock != 0) {
        ROOM_PICK(record, stock);                                                   // the unit's LFO of the list's opening: its kind
        STOCK_LFO_WORDS_DOC((void*)record, words);                                 // its eight words, into the document and applied
        apply(place, record);
        u32 at = place_words(place);
        for (u32 i = 0; i < (u32)WORDS; ++i) WR32(at + 4u * i, words[i]);          // as they were, to the last bit
    }
    // The controller switches the LFO on behind the pick (+0x54): the switch of the opening is asked back only now that
    // the firmware's pick has returned, so that no frame run while the key thread waited inside it counts (the effects'
    // walk on the unit, 2026-11-24); the next two frames then come after the controller's switch.
    MASK_OFF(mask);
    p->back_ride = k + 1u;
    p->back_on = on_then;
    p->back_frames = 0;
    back |= bit;
    MASK_ON(mask);
}

// ---------------------------------------------------------------- the base's member, op1f_lfo

static u32 keep_where(u32 place) {
    return place < (u32)DRUM ? (u32)OP1F_KEEP_SYNTH : (u32)OP1F_KEEP_DRUM;
}

static u32 keep_which(u32 place) {
    return place < (u32)DRUM ? place : place - (u32)DRUM;
}

// The member's text read: 1 with the name (one to fifteen characters); 0 when the text is not an object with a member
// "name" holding a text (`name` then "?").
static int member_of(const char* text, char* name) {
    copy_name(name, "?");
    u32 at = 0;
    while (text[at] == ' ' || text[at] == '\t' || text[at] == '\n' || text[at] == '\r') ++at;
    if (text[at] != '{') return 0;
    for (u32 i = at; text[i]; ++i) {
        if (text[i] != '"' || !same_text(text + i + 1, "name\"", 5)) continue;
        u32 k = i + 6;
        while (text[k] == ' ' || text[k] == ':') ++k;
        if (text[k] != '"') return 0;
        ++k;
        u32 len = 0;
        while (text[k + len] && text[k + len] != '"') ++len;
        if (len == 0 || len >= (u32)NAME || text[k + len] != '"') return 0;
        for (u32 c = 0; c < len; ++c) name[c] = text[k + c];
        for (u32 c = len; c < (u32)NAME; ++c) name[c] = 0;
        return 1;
    }
    return 0;
}

static u32 put(char* out, u32 at, const char* text) {
    while (*text && at + 1u < (u32)MEMBER_ROOM) out[at++] = *text++;
    out[at] = 0;
    return at;
}

// The member written as the place rides, or taken away when it rides nothing: again at the next frame only when the
// values unit answered OP1F_NOT_NOW.
static void write_member(u32 place) {
    const Layer* l = riding(place);
    int answer;
    if (l) {
        char text[MEMBER_ROOM];
        u32 at = put(text, 0, "{\"name\": \"");
        at = put(text, at, l->name);
        put(text, at, "\"}");
        answer = op1f_keeps_lfo_set(keep_where(place), keep_which(place), text);
    } else {
        answer = op1f_keeps_lfo_set(keep_where(place), keep_which(place), 0);
    }
    places[place].member_dirty = answer == OP1F_NOT_NOW ? 1u : 0u;
}

extern "C" void op1f_lfos_changed(unsigned where, unsigned which, unsigned how) {
    if (how != (u32)OP1F_KEPT_LOADED && how != (u32)OP1F_KEPT_START && how != (u32)OP1F_KEPT_DROPPED) return;
    if (which >= (u32)SLOTS) return;
    u32 place = where == (u32)OP1F_KEEP_SYNTH ? which : where == (u32)OP1F_KEEP_DRUM ? (u32)DRUM + which : (u32)PLACES;
    if (place >= (u32)PLACES) return;
    u32 mask;
    MASK_OFF(mask);
    told |= 1u << place;
    MASK_ON(mask);
}

// ---------------------------------------------------------------- the frame's work

static const char* place_words_for_log(u32 place, char* out) {
    const char* host = place < (u32)DRUM ? "synth " : "drum ";
    u32 at = 0;
    while (*host) out[at++] = *host++;
    out[at++] = (char)('1' + (place & 7u));
    out[at] = 0;
    return out;
}

static void say_ride(u32 place, const char* what, const char* why) {
    if (unit.ride_lines >= (u32)RIDE_LINES) return;
    ++unit.ride_lines;
    char words[12];
    const char* p = place_words_for_log(place, words);
    if (what) op1f_log(3, LOG_FILE, 2, "lfo: %s rides '%s'", p, what);
    else op1f_log(3, LOG_FILE, 3, "lfo: %s rides nothing now: %s", p, why);
}

// The member of a place read after a start or a load: the place rides the layer it names when its pack is here (and
// the drum's place takes it); else the ride is let go, and the member left as the values unit holds it. Nothing of the
// unit's LFO changes: it is the owner's.
static void read_member(u32 place) {
    char text[MEMBER_ROOM];
    int got = op1f_keeps_lfo_get(keep_where(place), keep_which(place), text, (u32)MEMBER_ROOM);
    char name[NAME];
    int named = got >= 0 && member_of(text, name);
    u32 n = layer_count, found = 0, known = 0;
    for (u32 i = 0; named && i < n; ++i) {
        if (!same_text(name, layers[i].name, NAME)) continue;
        known = 1;                                                                  // a layer of a pack that is here
        if (may_ride(&layers[i], place)) found = i + 1u;
    }
    u32 was = places[place].ride, mask;
    MASK_OFF(mask);
    ride_is(place, found, found != 0 ? 1u : 0u);                                  // a load or a start that finds a ride begins it
    if (found != was) back &= ~(1u << place);
    MASK_ON(mask);
    if (found == 0) {
        if (named && !known && !places[place].absent_said) {
            places[place].absent_said = 1;
            char words[12];
            op1f_log(2, LOG_FILE, 4, "lfo: %s rides '%s', whose pack is not here: the sound plays its own LFO", place_words_for_log(place, words), name);
        }
        if (was) say_ride(place, 0, known ? "the drum does not take the layer it names" : named ? "the layer it names is not here" : "a sound without it was loaded");
        return;
    }
    if (was != found) say_ride(place, layers[found - 1u].name, 0);
}

static void first_frame() {
    u32 n = layer_count;
    if (list_state) op1f_log(2, LOG_FILE, 5, "lfo: the unit's list of LFOs could not be read (%u): no LFO layer is registered", list_state);
    for (u32 k = 0; k < n; ++k) {
        const char* drum = (layers[k].flags & (u32)OP1F_LFO_DRUM) ? ", the drum's too" : "";
        if (layers[k].wave)                                                         // the wave's cost said too
            op1f_log(3, LOG_FILE, 1, "lfo: '%s' of '%s' is a layer of the lists of LFOs, entry %u%s, a wave of %u cycles a block declared", layers[k].name,
                     op1f_cards_2.slots[layers[k].slot].card->name, (u32)ID_FIRST + k, drum, layers[k].cycles);
        else
            op1f_log(3, LOG_FILE, 1, "lfo: '%s' of '%s' is a layer of the lists of LFOs, entry %u%s", layers[k].name, op1f_cards_2.slots[layers[k].slot].card->name,
                     (u32)ID_FIRST + k, drum);
        if (labels[k])                                                              // base 82: its label, and one that does not show
            op1f_log(3, LOG_FILE, 40, "lfo: '%s' of '%s' is shown as '%s' in the lists of LFOs", layers[k].name, op1f_cards_2.slots[layers[k].slot].card->name,
                     labels[k]);
        else if (label_why[k] == (u8)OP1F_B82_TAKEN)
            op1f_log(2, LOG_FILE, 41, "lfo: the label '%s' of '%s' of '%s' is left aside: another row of the lists of LFOs shows it or is named so; its row shows its name",
                     (const char*)layers[k].head + (u32)OP1F_B82_AT_LFO, layers[k].name, op1f_cards_2.slots[layers[k].slot].card->name);
        else if (label_why[k] == (u8)OP1F_B82_NOT_IN_ORDER)
            op1f_log(2, LOG_FILE, 41, "lfo: the label of '%s' of '%s' is left aside: it is not 1 to 15 characters of a-z, 0-9, ' ', '-' and '_'; its row shows its name",
                     layers[k].name, op1f_cards_2.slots[layers[k].slot].card->name);
    }
    unit.countdown = PERIOD_FRAMES;
    if (n == 0) return;
    for (u32 k = 0; k < (u32)KINDS; ++k) kind_screens[k] = STOCK_LFO_SCREEN_OF(k);
    for (u32 p = 0; p < (u32)PLACES; ++p) read_member(p);
}

// n / d by shifts and subtractions, d not 0 (the module links no runtime).
static u32 divided(u32 n, u32 d) {
    u32 q = 0, r = 0;
    for (int bit = 31; bit >= 0; --bit) {
        r = (r << 1) | ((n >> bit) & 1u);
        if (r >= d) {
            r -= d;
            q |= 1u << bit;
        }
    }
    return q;
}

// a wave switched off, said once a switch-off, as the effects unit's say_off words it: line 6, one call over the limit,
// as before; Base 76: line 7, the guard's (in place of the rule of calls over twice the declared cost; at its widest
// 197 characters, 233 with the logger's prefix of 36), and after either the red box told which pack lost a part
// (op1f_lost_add: OP1F_LOST_SLOW_PICK for one call, the wave being back at a pick), kept for lost_backs.
static void say_off(Layer* l) {
    Budget* b = &l->budget;
    if (!b->off || b->off_said) return;
    b->off_said = 1;
    u32 guard = b->off_guard;
    if (!guard)
        op1f_log(1, LOG_FILE, 6, "lfo: the wave of '%s' is switched off until its row is picked or PERFS brings it back: %u cycles in one call, %u declared", l->name, b->off_cycles, l->cycles);
    else
        op1f_log(1, LOG_FILE, 7, "lfo: the wave of '%s' is switched off until its row is picked or PERFS brings it back: the sound ran out of time and it grew or took the most, %u cycles a block in blocks over, %u before",
                 l->name, b->off_cycles, b->off_from);
    u32 why = guard ? (u32)OP1F_LOST_BUDGET : (u32)OP1F_LOST_SLOW_PICK;
    b->lost = why;
    op1f_lost_add(l->slot, op1f_cards_2.slots[l->slot].card->name, why);           // Base 76: the red box names the pack
}

// Base 76: a wave whose off line named its pack in the red box and that has had another go since (a pick of its row
// clears `off_said`) is back; the box is told (op1f_lost_back), once for this wave: the box counts a pack's parts by
// reason, so a reason another part still holds (another wave, or another unit's part) stands. The re-arm comes on the
// key thread; the red box is the display thread's, so it is told here, at each frame, before the off lines.
static void lost_backs() {
    u32 n = layer_count;
    for (u32 k = 0; k < n && k < (u32)LAYERS; ++k) {
        Budget* b = &layers[k].budget;
        if (b->lost == 0 || b->off_said) continue;
        u32 why = b->lost;
        b->lost = 0;
        op1f_lost_back(layers[k].slot, why);
    }
}

// the lines of the waves at a frame: a switch-off, and every PERIOD_FRAMES frames the period's calls, behind the
// quiet gate as the effects unit's period line.
static void waves_frame() {
    u32 n = layer_count;
    lost_backs();                                                                   // Base 76: before this frame's off lines
    for (u32 k = 0; k < n; ++k)
        if (layers[k].wave) say_off(&layers[k]);
    if (--unit.countdown > 0) return;
    unit.countdown = PERIOD_FRAMES;
    u32 calls[LAYERS], sum[LAYERS], most[LAYERS], over[LAYERS];
    u32 signature = quiet_mix(quiet_start(), n);
    int activity = 0;
    for (u32 k = 0; k < n; ++k) {                                                   // read and cleared, whatever the gate says
        Layer* l = &layers[k];
        u32 mask;
        MASK_OFF(mask);
        calls[k] = l->calls;
        sum[k] = l->sum;
        most[k] = l->most;
        over[k] = l->over;
        l->calls = 0;
        l->sum = 0;
        l->most = 0;
        l->over = 0;
        MASK_ON(mask);
        signature = quiet_mix(signature, calls[k] != 0 ? 1u : 0u);
        signature = quiet_mix(signature, over[k] != 0 ? 1u : 0u);
        signature = quiet_mix(signature, l->budget.off);
        if (over[k] != 0) activity = 1;
    }
    for (u32 p = 0; p < (u32)PLACES; ++p) signature = quiet_mix(signature, op1f_lfos_wave_ride[p]);
    if (!quiet_period(&unit.gate, signature, activity)) return;
    for (u32 k = 0; k < n; ++k) {
        if (calls[k] == 0) continue;
        op1f_log(3, LOG_FILE, 8, "lfo: the wave of '%s' this period: %u call(s), %u cycles at most, %u on average, %u over", layers[k].name, calls[k], most[k],
                 divided(sum[k], calls[k]), over[k]);
    }
}

// Base 85: each wave of a layer of the pack in card slot `slot` that is switched off, or that the guard marked and was
// not called since, is given another go, from PERFS (module/build_b85_back.h), on the display thread: re-armed as a
// pick of its row re-arms it, masked, `off` last (budget_rearm), so that it is called again at its place's next block
// if a place rides it. The red box is told at the next frame (lost_backs), once for each wave whose off line named its
// pack. A line for each. How many came back.
extern "C" unsigned op1f_lfos_back(unsigned slot) {
    u32 back = 0, n = layer_count;
    for (u32 k = 0; k < n && k < (u32)LAYERS; ++k) {
        Layer* l = &layers[k];
        if (l->slot != slot || l->wave == 0) continue;
        Budget* b = &l->budget;
        u32 mask;
        MASK_OFF(mask);
        u32 off = b->off || b->guard.tripped != 0 ? 1u : 0u;
        u32 guard = b->off ? b->off_guard : 1u;                                     // not off yet: the guard's mark
        if (off) budget_rearm(b);
        MASK_ON(mask);
        if (!off) continue;
        op1f_log(3, LOG_FILE, 9, "lfo: the wave of '%s' is back: given another go after it was switched off %s", l->name,
                 guard ? "when the sound ran out of time" : "for one call over the limit");
        ++back;
    }
    return back;
}

extern "C" void op1f_lfos_frame() {
    if (!unit.first_done) {
        unit.first_done = 1;
        first_frame();
        return;
    }
    if (layer_count == 0) return;
    if (op1f_lfos_waves != 0) waves_frame();
    for (u32 p = 0; p < (u32)PLACES; ++p)                                           // a member refused with OP1F_NOT_NOW at an earlier frame
        if (places[p].member_dirty) write_member(p);
    u32 mask;
    MASK_OFF(mask);
    u32 began = picked, stopped = ended, loaded = told, again = back;
    picked = 0;
    ended = 0;
    told = 0;
    MASK_ON(mask);
    for (u32 p = 0; p < (u32)PLACES; ++p) {
        u32 bit = 1u << p;
        if (stopped & bit) {
            if (places[p].ride == 0) say_ride(p, 0, "another LFO was picked");
            write_member(p);
        }
        if ((began & bit) && places[p].ride != 0) {
            say_ride(p, riding(p)->name, 0);
            write_member(p);
        }
        if (again & bit) {                                                          // after a layer's pick: the switch of the list's opening
            if ((loaded & bit) == 0 && places[p].ride == places[p].back_ride && place_on(p) != places[p].back_on) set_switch(p, places[p].back_on);
            MASK_OFF(mask);
            if (++places[p].back_frames >= (u32)BACK_FRAMES) {
                back &= ~bit;
                places[p].back_frames = 0;
            }
            MASK_ON(mask);
        }
        if (loaded & bit) read_member(p);
    }
    u32 asked = op1f_screen_asked, open = list_open;
    for (u32 p = 0; open != 0 && p < (u32)PLACES; ++p) {                           // the list's mark, cleared once its screen is no longer asked
        u32 bit = 1u << p;
        if ((open & bit) == 0) continue;
        MASK_OFF(mask);
        if (asked == (u32)LIST_SCREEN) list_seen |= bit;
        else if ((list_seen & bit) != 0 || ++places[p].open_frames >= (u32)OPEN_FRAMES) {
            list_open &= ~bit;
            list_seen &= ~bit;
        }
        MASK_ON(mask);
    }
}

// ---------------------------------------------------------------- the page: stand-in entry 3

// Does an LFO layer's page stand in now, or would it if the controller asked for its screen? `asked` 1: only while the
// screen asked is the LFO screen of the kind the place holds (op1f_lfos_standing); 0: whatever screen (op1f_lfos_ahead).
static int stand(Op1fStanding* out, unsigned* mode, unsigned* screen, int asked) {
    if (layer_count == 0 || !unit.first_done) return 0;
    u32 m = RD32(CURRENT_MODE);
    if (m > 1u) return 0;                                                           // the synth's and the drum's modes alone
    u32 place = m == 0 ? (RD32(SYNTH_SHOWN) & 7u) : (u32)DRUM + (RD32(DRUM_SHOWN) & 7u);
    const Layer* l = riding(place);
    if (l == 0 || l->page != (u32)OP1F_LAYER_PAGE_OWN) return 0;
    u32 k = place_kind(place);
    if (k >= (u32)KINDS || kind_screens[k] == 0) return 0;
    if (asked && op1f_screen_asked != kind_screens[k]) return 0;
    out->slot = l->slot;
    out->ask = l->ask;
    out->where = place;
    out->how = place_on(place) ? 0u : (u32)OP1F_SHOWN_OFF;
    *mode = m;
    *screen = kind_screens[k];
    return 1;
}

extern "C" int op1f_lfos_standing(Op1fStanding* out, unsigned* mode, unsigned* screen) {
    return stand(out, mode, screen, 1);
}

extern "C" int op1f_lfos_ahead(Op1fStanding* out, unsigned* mode, unsigned* screen) {
    return stand(out, mode, screen, 0);
}

// ---------------------------------------------------------------- the helpers' part for kind 11

static int layer_of(int slot, u32 ask) {
    u32 n = layer_count;
    for (u32 i = 0; i < n; ++i)
        if (layers[i].slot == (u32)slot && layers[i].ask == ask) return (int)i;
    return -1;
}

static int from_frame(int slot) {
    return op1f_cards_calling() == (u32)slot + 1u;
}

// The ride begun over the place's LFO as it stands: nothing of the unit's put back or changed.
extern "C" int op1f_lfos_layer_start(const Op1fCard* card, unsigned ask, unsigned place) {
    int slot = slot_of(card);
    int k = slot < 0 ? -1 : layer_of(slot, ask);
    if (k < 0 || !may_ride(&layers[k], place)) return OP1F_BAD_NAME;               // a drum's place without the flag among them
    if (!from_frame(slot) || (told & (1u << place)) != 0) return OP1F_NOT_NOW;
    if (places[place].ride == (u32)k + 1u) return 0;
    u32 mask;
    MASK_OFF(mask);
    ride_is(place, (u32)k + 1u, 1);
    back &= ~(1u << place);
    MASK_ON(mask);
    say_ride(place, layers[k].name, 0);
    write_member(place);
    return 0;
}

// The ride ended: the member taken away, the unit's LFO left as it is.
extern "C" int op1f_lfos_layer_end(const Op1fCard* card, unsigned ask, unsigned place) {
    int slot = slot_of(card);
    int k = slot < 0 ? -1 : layer_of(slot, ask);
    if (k < 0 || place >= (u32)PLACES) return OP1F_BAD_NAME;                       // 0 to 15: a synth's place or a drum's
    if (!from_frame(slot)) return OP1F_NOT_NOW;
    if (places[place].ride != (u32)k + 1u) return OP1F_NOT_HERE;
    u32 mask;
    MASK_OFF(mask);
    ride_is(place, 0, 0);
    back &= ~(1u << place);
    MASK_ON(mask);
    say_ride(place, 0, "its pack ended the ride");
    write_member(place);
    return 0;
}

// Which page T4 shows for a place that rides the layer.
extern "C" int op1f_lfos_layer_page(const Op1fCard* card, unsigned ask, unsigned which) {
    int slot = slot_of(card);
    int k = slot < 0 ? -1 : layer_of(slot, ask);
    if (k < 0 || (which != (u32)OP1F_LAYER_PAGE_UNIT && which != (u32)OP1F_LAYER_PAGE_OWN) || !from_frame(slot)) return 0;
    layers[k].page = which;
    return 1;
}

// The places that ride the card's LFO layer `ask` now, a bit a place (synth 0 to 7, drum 8 to 15); 0 for no such layer.
// For the effects unit's op1f_riding, which hands kind 11 here; from any thread, as op1f_riding.
extern "C" unsigned op1f_lfos_riding(const Op1fCard* card, unsigned ask) {
    int slot = slot_of(card);
    int k = slot < 0 ? -1 : layer_of(slot, ask);
    if (k < 0) return 0;
    u32 bits = 0;
    for (u32 p = 0; p < (u32)PLACES; ++p)
        if (places[p].ride == (u32)k + 1u) bits |= 1u << p;
    return bits;
}
