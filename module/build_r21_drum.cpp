// Made for OS 1.7.3 from this source's OS 1.7.0 form; every address the code uses is 1.7.3's; an address in a comment that the code does not use may still be 1.7.0's.
// Step R21, base 43: a pack's drum engine. A unit of its own, new at base 43.
//
// Base 47: up to DRUMS (128, the header's OP1F_DRUM_ENGINES_MOST) drum engines of packs in all, 1 before. Every ask of
// this kind of every card the base uses is one engine with its own name, found in the list's order (the packs' file
// names) and each card's asks in theirs, and registered as ids 32 to 159 of `drum_types`; each drum sound keeps which
// one it rides. An ask past the most, or whose name the list already shows, is left aside with a line.
//
// Base 65: more values (module/build_r6e_card.h, "Base 65: more values"). A drum slot's ride is told to the more values
// unit through the drum voices unit (op1f_drum_voices_ride) at the frame, where the member is written or read: as a
// pick (OP1F_MORE_PICKED) where a pick began, moved or ended the ride or a load in the pick's grace kept it, as a load
// (OP1F_MORE_LOADED) where a sound loaded, the store read at the start or a drop is read back.
//
// Base 78: a card's own drum engine's rides. op1f_riding (the effects unit's, level 8) hands an ask with no values here
// (op1f_drum_riding): a bit a drum slot that rides the card's drum engine of that ask, plays the drum sampler and is
// read back. op1f_drum_engine_pick, from the card's frame function, begins that engine's ride on a drum slot that plays
// the drum sampler and rides no engine, as the list's pick begins it but with no grace and no kit asked again; a slot
// that rides another engine or plays dbox is left as it is. A pack learns of no other engine's rides.
//
// A pack adds an engine to the drum's own engine list (shift and T1 in the drum's mode) through an ask of its card
// (OP1F_ASK_DRUM_ENGINE, 12, its table a level-5 head, module/build_r6e_card.h). The engine rides the unit's drum
// sampler: the unit keeps the drum sampler in the sound and in its files (its kit, its sample, its keys' points), and
// the pack's engine is a page on T1 (the cards unit's, by the engine's entry of the table of screens) and a name in the
// list and in the sound's file. It makes no sound of its own.
//
// What this unit does, by where it runs:
//   the catalog's read (the start's thread, op1f_drum_catalog_read, called by the sequencer unit): the first call finds
//       the engines and registers those whose names are free, as ids 32 on of `drum_types`; every call adds the rows
//       of those the document's `drum_types` lacks (each with the dbox row's `default_params`). No line: the lines
//       come at the first frame
//   the catalog's write (op1f_drum_row_is, from the sequencer unit): their rows are left out of what is written
//   a pick in the drum's engine list or by MIDI (D1, op1f_drum_pick_do, the key thread or MIDI's): an engine picked on
//       a drum sound that plays the drum sampler begins the ride, or moves it to that engine, and the firmware's pick
//       is not made (the sound stays as it is); picked on one that plays another engine, nothing changes and a line
//       says why; any other pick ends the ride and goes on to the firmware's pick. The list picks every row its cursor
//       stops on: each kit row the cursor passes on the way to an engine's row is loaded (the list's own preview), and
//       the unit loads in turn, a job at a time, so on the unit some of those loads land after the engine's pick (0.1
//       to 2 s on). A load within GRACE_FRAMES of the pick, or of the load kept before it, keeps the ride and its
//       engine, and the member is written into the kit loaded. When the list loaded a kit on that sound before an
//       engine's row was reached, the base asks the firmware's pick for the kit the sound had before the list's
//       previews, behind them: the sound ends with its own kit, as a pick of any of the engines promises
//   the kit a drum sound has: the id of the last kit picked there (the list's or MIDI's), taken as the sound's own kit
//       while the list is closed (a frame that shows another screen than the list); with none picked since the start,
//       the firmware's own answer for the sound, the one the list opens on, asked at the list's first preview, on the
//       list's own pick only (told by the pick's return) and before any other pick of that slot while the list shows
//   a frame (the display thread, op1f_drum_frame, from the cards unit): the lines; the base's member op1f_engine of a
//       drum sound written or taken away (through the values unit, as for a synth sound) after a pick; a drum sound
//       loaded, or the store read at the start, read back into its ride
//   the cards unit asks which engine a drum sound rides (op1f_drum_ride, op1f_drum_rides) and whether an ask is an
//       engine registered (op1f_drum_holds), to stand the pack's page in on T1
//   base 63: an engine whose head says OP1F_DRUM_ENGINE_VOICES sounds: the drum voices unit
//       (module/build_b63_drum_voices.cpp) checks its table at the registration (op1f_drum_voices_check), reads which
//       engine a drum sound rides from any thread (op1f_drum_engine_on, op1f_drum_engine_ask) and has its frame's work
//       called from this unit's frame (op1f_drum_voices_frame)
//
// What the firmware needs of these, where the code meets it (OS 1.7.3):
//   the drum's pick (0x8d4eb160) takes the catalog id picked and the drum slot: an id of `drum_types` (dbox is 1) or,
//       0 and below, a kit of the drum sampler; it hands the work to the background worker and returns. The worker
//       takes the work in the order it was handed over
//   the drum's sound list calls the pick with the id of each row its cursor stops on, from the key thread; closing it
//       picks nothing. Its screen is 45, the id in [0x848d2540] while it shows. The pick has two callers: the list's,
//       at 0x8c0b706c (its return 0x8c0b7074), and MIDI's path; the entry hands the return on, and only the list's
//       pick asks the sound's kit id below
//   the sound's kit id (0x8d4f7ba2) takes the drum slot and a byte to write: the id the list opens its cursor on for
//       that sound (a kit, 0 or below, or a type of `drum_types`), and 1 in the byte when the sound was found there, 0
//       and the id 0 when not. The list calls it on the key thread as it opens; so does our code, inside the list's
//       own pick, on the key thread. Its entry is ours (op1f_drum_row_entry): a sound riding a pack's engine opens the
//       list on the engine's row, and our own lookups call the firmware's function through the trampoline
//   the drum's engine list is made from `drum_types` of the catalog (and the drum sampler's kits), as the synth's is
//       from `synth_types`: a row the base adds there shows as the base's rows for synth engines show
//   a drum slot's engine type, a word a slot at 0x11904734 (9 the drum sampler, 10 dbox)
//   the catalog's rows are jsoncpp values of twelve bytes, the kind byte at +4 (as the engines unit reads them)
//
// The threads. The registration on the thread of the start, before the first frame; a pick on the key thread or MIDI's;
// the frame and the member's work on the display thread. What the pick writes is single words and bytes inside a short
// mask. Nothing here says a line but from the display thread, nothing waits, and nothing runs on the audio thread.

#include "build_r6d_base.h"
#include "build_b82_label.h"                            // Base 82: a label in the unit's lists

typedef unsigned int u32;
typedef unsigned char u8;

typedef void (*PickFn)(u32 id, u32 slot);
typedef int (*KitIdFn)(u32 slot, u8* found);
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
typedef int (*JsonIntFn)(const void* value);            // Base 82: a row's number

// The room of the pick's entry (module/build_r21_drum.s): the firmware's pick as it always was.
extern "C" u8 op1f_drum_pick_room[] OP1F_NAMED("op1f_drum_pick_room");
extern "C" u8 op1f_drum_row_room[] OP1F_NAMED("op1f_drum_row_room");

#define RD32(a) (*(volatile u32*)(a))
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#define BARRIER() asm volatile("" : : : "memory")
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
#define STOCK_JSON_INT ((JsonIntFn)0x8c084840u)          // Base 82: an integer value's number, as the engines unit reads a row's id
#define STOCK_DRUM_KIT_ID ((KitIdFn)(void*)op1f_drum_row_room)  // the firmware's own answer, through the trampoline
#define ROOM_PICK ((PickFn)(void*)op1f_drum_pick_room)

// The kind of ask, as the header of base 43 (module/build_r6e_card.h) names it; this unit reads base 29's header.
#ifndef OP1F_BUILD_R21_DRUM_H
enum { OP1F_ASK_DRUM_ENGINE = 12 };
#endif

#ifdef OP1F_HOST
// The harness's stand-ins (tools/tests/host/drum_rides_test.cpp, defined before it takes this file in) in place of the
// firmware's words, the masks and its functions above.
#undef RD32
#undef MASK_OFF
#undef MASK_ON
#undef BARRIER
#undef STOCK_JSON_MEMBER
#undef STOCK_JSON_SIZE
#undef STOCK_JSON_ELEMENT
#undef STOCK_JSON_MAKE
#undef STOCK_JSON_PLACE
#undef STOCK_JSON_APPEND
#undef STOCK_JSON_ASSIGN
#undef STOCK_JSON_DESTROY
#undef STOCK_JSON_TEXT
#undef STOCK_JSON_NUMBER
#undef STOCK_JSON_INT
#undef STOCK_DRUM_KIT_ID
#undef ROOM_PICK
#define RD32(a) mock_word(a)
#define MASK_OFF(mask) ((mask) = mock_mask_off())
#define MASK_ON(mask) mock_mask_on(mask)
#define BARRIER()
#define STOCK_JSON_MEMBER mock_json_member
#define STOCK_JSON_SIZE mock_json_size
#define STOCK_JSON_ELEMENT mock_json_element
#define STOCK_JSON_MAKE mock_json_make
#define STOCK_JSON_PLACE mock_json_place
#define STOCK_JSON_APPEND mock_json_append
#define STOCK_JSON_ASSIGN mock_json_assign
#define STOCK_JSON_DESTROY mock_json_destroy
#define STOCK_JSON_TEXT mock_json_text
#define STOCK_JSON_NUMBER mock_json_number
#define STOCK_JSON_INT mock_json_int
#define STOCK_DRUM_KIT_ID mock_kit_id
#define ROOM_PICK mock_pick
#endif

enum : u32 {
    DRUM_TYPES = 0x11904734u,           // a drum slot's engine type, a word a slot (9 the drum sampler)
    CURRENT_SCREEN = 0x848d2540u,       // the id of the screen the GUI shows
    KIT_UNKNOWN = 0x7fffffffu,          // kit_now: no kit picked on the slot since the start
    KIT_NONE = 0x7ffffffeu              // kit_now: an engine of the unit's was picked there last, not a kit
};

enum {
    SLOTS = 8, DRUM_SAMPLER = 9, ID_FIRST = 32, NAME = OP1F_KIND_NAME, HEAD_BYTES = 28, CARDS = OP1F_SLOTS_MOST,
    KIND_INT = 1, KIND_UINT = 2, KIND_STRING = 4, KIND_ARRAY = 6, KIND_OBJECT = 7, KIND_AT = 4, MEMBER_ROOM = 64, RIDE_LINES = 32,
    DRUMS = 128,                        // base 47: the most drum engines of packs, the header's OP1F_DRUM_ENGINES_MOST (this unit reads base 29's header)
    ROW_WORDS = (DRUMS + 31) / 32, ASIDES_KEPT = 16, SAID_ONE_BY_ONE = 16,
    GRACE_FRAMES = 150,                // frames after a pick of an engine, or after a load kept, in which a load keeps the ride
    LIST_SCREEN = 45                   // the drum's sound list (shift and T1 in the drum's mode)
};
enum : u32 { LIST_RETURN = 0x8c0b7074u };  // the return of the list's call of the pick (at 0x8c0b706c): the list's pick
enum : u32 { VOICES_FLAG = 2u };            // base 63: OP1F_DRUM_ENGINE_VOICES of module/build_r6e_card.h (this unit reads base 29's header)
static_assert(sizeof(Op1fKindHead) == HEAD_BYTES, "level 5's head, 28 bytes");
static_assert(DRUMS >= 1 && DRUMS <= 255 && CARDS <= 256 && OP1F_ASKS_MOST <= 256, "an engine's number, a card's slot and an ask are bytes");
#ifdef OP1F_BUILD_R21_DRUM_H
static_assert(DRUMS == OP1F_DRUM_ENGINES_MOST, "the header's most");
#endif

static const char LOG_FILE[] = "../src/main/op1f_drum.cpp";
static const char KEY_LIST[] = "drum_types";
static const char KEY_TYPE[] = "type";
static const char KEY_ID[] = "id";
static const char KEY_DEFAULTS[] = "default_params";
static const char DBOX_NAME[] = "dbox";

// Names no pack's drum engine may take: the unit's own drum engines as the catalog and the list may name them. Fixed
// fields of 16 bytes; the empty name ends the list. The name is also held against every row of `drum_types`.
static const char REFUSED_NAMES[][16] = {"dbox", "drum", "drums", "sampler", "drum sampler", "drum_sampler", "synth", ""};

// The mark of a base of base 43's drum engine (a constant 1): a pack with an ask of kind OP1F_ASK_DRUM_ENGINE names it.
extern "C" const unsigned op1f_drum_engine_1 OP1F_NAMED("op1f_drum_engine_1");
const unsigned op1f_drum_engine_1 = 1;

#include "build_r3_base.h"                              // R20 (base 42): op1f_cards_2, op1f_cards_lists

// Base 63: the drum voices unit (module/build_b63_drum_voices.cpp): why a table of a drum engine that sounds is left
// aside (0 when it is in order), and its frame's work.
extern "C" unsigned op1f_drum_voices_check(const Op1fAsk* ask, const Op1fCardSlot* slot) OP1F_NAMED("op1f_drum_voices_check");
extern "C" void op1f_drum_voices_frame() OP1F_NAMED("op1f_drum_voices_frame");
// Base 65: a drum slot's ride told to the more values unit, through the drum voices unit (the display thread). `how` as
// module/build_b64_more.h has it, named here where that header is not read (this unit reads base 29's header).
extern "C" void op1f_drum_voices_ride(unsigned slot, unsigned how) OP1F_NAMED("op1f_drum_voices_ride");
#ifndef OP1F_BUILD_B64_MORE_H
enum { OP1F_MORE_PICKED = 1, OP1F_MORE_LOADED = 2 };
#endif

// Base 78: whose frame function the cards unit is calling (module/build_r6d_cards.cpp): its card's slot + 1, or 0.
extern "C" u32 op1f_cards_calling() OP1F_NAMED("op1f_cards_calling");

// The values unit's pair for the base's member op1f_engine at a drum slot (module/build_r6b_keeps.cpp): as
// op1f_keeps_engine_get and op1f_keeps_engine_set for a synth slot. From the display thread only.
extern "C" int op1f_keeps_drum_engine_get(unsigned slot, char* out, unsigned room) OP1F_NAMED("op1f_keeps_drum_engine_get");
extern "C" int op1f_keeps_drum_engine_set(unsigned slot, const char* text) OP1F_NAMED("op1f_keeps_drum_engine_set");

// ---- the words other units read ----

extern "C" volatile unsigned op1f_drum_awake OP1F_NAMED("op1f_drum_awake");
volatile unsigned op1f_drum_awake;                     // not 0 once an engine is registered: the pick's entry reads it

// ---- this unit's state ----

enum { WHY_NONE = 0, WHY_TAKEN = 1, WHY_NAME = 2, WHY_LIST = 3, WHY_DBOX = 4, WHY_FULL = 5, WHY_VOICES = 6 };

// The engines registered, in the order of their ids (32 on). Written at the first catalog read, before the count.
struct Drum { char name[NAME]; u8 slot, ask; };         // the card's slot, its ask (base 63: its table, the card's ask)
static Drum drums[DRUMS];
// Base 82: an engine's label, by its number: the text its row shows (in its pack's table), 0 for its name; and why one it
// carries does not show (OP1F_B82_...). Beside the records.
static const char* labels[DRUMS];
static u8 label_why[DRUMS];
static volatile u32 drum_count;                        // the engines registered: 0 before the first catalog read and without any
static u32 held[CARDS];                                // a bit an ask of each card's slot: a drum engine registered (op1f_drum_holds)
static_assert(OP1F_ASKS_MOST <= 32, "a card's asks are bits of one word");

// The asks left aside, the first ASIDES_KEPT of them; the others counted.
struct Aside { u8 slot, ask, why; };
static Aside asides[ASIDES_KEPT];
static u32 aside_count, aside_more;

static struct {
    u32 checked;                                       // the first catalog read made
    u32 said;                                          // the start's lines said
    u32 ride_lines;
} unit;

static volatile u32 rides;                             // a bit a drum slot: it rides a pack's engine, engine_of says which
static volatile u8 engine_of[SLOTS];                   // a drum slot's engine: the one it rides, or last rode (its number in `drums`)
static volatile u32 member_due;                        // a bit a drum slot: its member to be written at a frame
static volatile u32 more_due;                          // base 65: a bit a drum slot: its ride to be told as a pick at a frame
static volatile u32 refused;                           // a bit a drum slot: an engine was picked on another engine
static volatile u8 refused_of[SLOTS];                  // the engine so picked
static volatile u32 told;                              // a bit a drum slot: a sound was loaded there, its member to read
static u32 said_rides;                                 // the rides the lines last said
static u8 said_of[SLOTS];                              // the engine the lines last said of a slot that rides
static volatile u32 frames;                            // the frames this unit has seen, written by the display thread
static volatile u32 grace_until[SLOTS];                // the frame up to which a kit loaded on that slot keeps the ride
static volatile u32 kept;                              // a bit a drum slot: a load after the pick was taken into the ride
static volatile u32 loads[SLOTS];                      // the sounds loaded onto each drum slot since the start (the sample unit's `dropped`)
// The kit a drum sound has, so that a pick of any engine in the list can give it back after the list's previews.
static volatile u32 kit_now[SLOTS];                    // the kit (its id, 0 or below) picked last on each slot, KIT_UNKNOWN or KIT_NONE
static volatile u32 kit_kept[SLOTS];                   // the sound's own kit: kit_now, copied at every frame the list is closed
static volatile u32 previewed;                         // a bit a drum slot: the list loaded a kit there since it was last closed or an engine picked
static volatile u32 asked;                             // a bit a drum slot: a pick of it handed on while the list shows, since it was last closed
static volatile u32 restored;                          // a bit a drum slot: its own kit asked again after the list's previews (for a line)
static volatile u32 unknown;                           // a bit a drum slot: an engine picked after previews, its own kit not known (for a line)
static volatile u32 looked_up;                         // a bit a drum slot: its own kit taken from the firmware's answer (for a line)
static volatile u32 restored_id[SLOTS];                // the kit asked again, for the line
static volatile u32 dbox_last;                         // a bit a drum slot: the list's last preview there was dbox (its load may not have landed)
static volatile u32 via_stock;                         // a bit a drum slot: an engine picked after the list moved the sound onto dbox
static volatile u32 from_dbox;                         // a bit a drum slot: an engine picked on a dbox sound, a kit loaded for it (for a line)
static volatile u32 from_dbox_kit[SLOTS];              // that kit, for the line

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

static u32 put(char* out, u32 at, u32 room, const char* text) {
    while (*text && at + 1u < room) out[at++] = *text++;
    out[at] = 0;
    return at;
}

static int plain_name(const char* name, u32 field) {
    u32 n = 0;
    for (; n < field && name[n]; ++n) {
        char c = name[n];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_')) return 0;
    }
    return n != 0 && n < field;
}

static int refused_name(const char* name) {
    for (u32 i = 0; REFUSED_NAMES[i][0]; ++i)
        if (same_text(name, REFUSED_NAMES[i], 16)) return 1;
    return 0;
}

static u32 kind(const void* value) {
    return ((const volatile u8*)value)[KIND_AT];
}

static const char* text_of(const void* value) {
    if (kind(value) != (u32)KIND_STRING) return 0;
    const char* text = *(const char* const*)value;
    return text ? text : "";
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

// The number of the registered engine named `name` (a field of NAME bytes or a text), through `e`: 1, or 0 for none.
static int engine_named(const char* name, u32 n, u32* e) {
    for (u32 k = 0; k < n; ++k)
        if (same_text(name, drums[k].name, NAME)) {
            *e = k;
            return 1;
        }
    return 0;
}

// A drum slot's engine, held below the count (a slot never told of one: the first).
static u32 engine_at(u32 slot, u32 n) {
    u32 e = engine_of[slot];
    return e < n ? e : 0u;
}

// A kit to put under an engine picked on a sound that plays dbox (no kit of its own there): the slot's own last kit
// when one is known, else the kit another drum sound plays (the one picked there, or the firmware's answer for a
// sound of the drum sampler). KIT_UNKNOWN when none is known. Called on the list's own pick only (the key thread),
// where the owner picked the engine: it may ask the firmware. Not under the mask.
static u32 kit_for_dbox(u32 slot) {
    if ((int)kit_kept[slot] <= 0) return kit_kept[slot];
    for (u32 s = 0; s < (u32)SLOTS; ++s)
        if (s != slot && (int)kit_kept[s] <= 0) return kit_kept[s];
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        if (s == slot || RD32(DRUM_TYPES + 4u * s) != (u32)DRUM_SAMPLER) continue;
        u8 found = 0;
        int was = STOCK_DRUM_KIT_ID(s, &found);
        if (found && was <= 0) return (u32)was;
    }
    return KIT_UNKNOWN;
}

static const char* pack_of(u32 card_slot) {
    return op1f_cards_2.slots[card_slot].card->name;
}

// ---------------------------------------------------------------- the catalog

static void set_aside(u32 slot, u32 ask, u32 why) {
    if (aside_count >= (u32)ASIDES_KEPT) {
        ++aside_more;
        return;
    }
    Aside* s = &asides[aside_count++];
    s->slot = (u8)slot;
    s->ask = (u8)ask;
    s->why = (u8)why;
}

// Base 82: whether a label is a text of the unit's own rows: a row of the list as the first read holds it (the unit's
// own, before the packs' rows), or a name the base refuses a drum engine.
static int label_theirs(const void* list, const char* label) {
    return (list != 0 && row_named(list, label) != 0) || refused_name(label);
}

// Base 82: a row's number in the list (its `id`), or -1 for a row with none. The base knows its own rows by it: their
// text is a label where one shows.
static int row_number(const void* row) {
    if (kind(row) != (u32)KIND_OBJECT) return -1;
    const void* id = STOCK_JSON_MEMBER(row, KEY_ID);
    if (id == 0 || (kind(id) != (u32)KIND_INT && kind(id) != (u32)KIND_UINT)) return -1;
    return STOCK_JSON_INT(id);
}

// The engines: every ask of this kind whose table is a head, of every card the base uses of level 8 or later, in the
// list's order and each card's; registered in that order while their names are free and the list has room. The cards
// unit takes the pages by the same rule (module/build_r6d_cards.cpp, head_of, through op1f_drum_holds).
static void find_drums(const void* document) {
    op1f_cards_lists();                                                             // R20 (base 42)
    const void* list = 0;
    u32 why_all = WHY_NONE, looked = 0, n = 0;
    int dbox = 0;
    u32 seen = op1f_cards_2.count > (u32)CARDS ? (u32)CARDS : op1f_cards_2.count;
    for (u32 i = 0; i < seen; ++i) {
        if (op1f_cards_verdict(i) != 0) continue;
        const Op1fCard* card = op1f_cards_2.slots[i].card;
        if (card->bytes < (u32)OP1F_CARD_LEVEL_8_BYTES || card->level < 8u || card->asks == 0) continue;
        u32 asks = card->ask_count > (u32)OP1F_ASKS_MOST ? (u32)OP1F_ASKS_MOST : card->ask_count;
        for (u32 k = 0; k < asks; ++k) {
            const Op1fAsk* a = &card->asks[k];
            if (a->kind != (u32)OP1F_ASK_DRUM_ENGINE || a->what == 0 || a->bytes < (u32)HEAD_BYTES) continue;
            if (!looked) {                                                          // the list, read once at the first such ask
                looked = 1;
                if (kind(document) != (u32)KIND_OBJECT || kind(STOCK_JSON_MEMBER(document, KEY_LIST)) != (u32)KIND_ARRAY) why_all = WHY_LIST;
                else list = STOCK_JSON_MEMBER(document, KEY_LIST);
                dbox = list != 0 && row_named(list, DBOX_NAME) != 0;
            }
            const Op1fKindHead* head = (const Op1fKindHead*)a->what;
            u32 e = 0;
            if (!plain_name(head->name, NAME)) set_aside(i, k, WHY_NAME);
            else if (refused_name(head->name) || engine_named(head->name, n, &e)) set_aside(i, k, WHY_TAKEN);
            else if (why_all) set_aside(i, k, why_all);
            else if (row_named(list, head->name)) set_aside(i, k, WHY_TAKEN);
            else if (!dbox) set_aside(i, k, WHY_DBOX);
            else if (n >= (u32)DRUMS) set_aside(i, k, WHY_FULL);
            else if ((head->flags & VOICES_FLAG) != 0 && op1f_drum_voices_check(a, &op1f_cards_2.slots[i]) != 0)
                set_aside(i, k, WHY_VOICES);                                        // base 63: a table that sounds, not in order
            else {
                copy_name(drums[n].name, head->name);
                drums[n].slot = (u8)i;
                drums[n].ask = (u8)k;
                held[i] |= 1u << k;
                u32 why = 0;                                                        // base 82: its label, behind base 65's tail
                labels[n] = op1f_b82_label_in(head, a->bytes, (u32)OP1F_B82_AT_DRUM_ENGINE, 1, &why);
                label_why[n] = (u8)why;
                ++n;
            }
        }
    }
    op1f_b82_hold(labels, label_why, n, drums[0].name, (u32)sizeof(Drum), list, label_theirs);   // base 82: before any row is added
    for (u32 s = 0; s < (u32)SLOTS; ++s) kit_now[s] = kit_kept[s] = KIT_UNKNOWN;    // no kit picked since the start
    BARRIER();                                                                      // every record whole before the word that counts them
    drum_count = n;
    if (n) op1f_drum_awake = 1;
}

static void add_row(void* list, u32 e, const void* dbox) {
    u32 row[3], value[3];
    STOCK_JSON_MAKE(row, KIND_OBJECT);
    STOCK_JSON_TEXT(value, labels[e] ? labels[e] : drums[e].name);               // base 82: its label where one shows
    STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(row, KEY_TYPE), value);
    STOCK_JSON_DESTROY(value);
    STOCK_JSON_NUMBER(value, (int)((u32)ID_FIRST + e));
    STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(row, KEY_ID), value);
    STOCK_JSON_DESTROY(value);
    STOCK_JSON_ASSIGN(STOCK_JSON_PLACE(row, KEY_DEFAULTS), STOCK_JSON_MEMBER(dbox, KEY_DEFAULTS));
    STOCK_JSON_APPEND(list, row);
    STOCK_JSON_DESTROY(row);
}

extern "C" void op1f_drum_catalog_read(void* document) OP1F_NAMED("op1f_drum_catalog_read");
extern "C" void op1f_drum_catalog_read(void* document) {
    if (!unit.checked) {
        unit.checked = 1;
        find_drums(document);
    }
    u32 n = drum_count;
    if (n == 0 || kind(document) != (u32)KIND_OBJECT) return;
    const void* list = STOCK_JSON_MEMBER(document, KEY_LIST);
    if (kind(list) != (u32)KIND_ARRAY) return;
    // One pass over the list's rows: the dbox row, and which engines' rows are there already (base 82: by their numbers,
    // not their text, which is a label where one shows).
    u32 there[ROW_WORDS];
    for (u32 w = 0; w < (u32)ROW_WORDS; ++w) there[w] = 0;
    const void* dbox = 0;
    u32 count = STOCK_JSON_SIZE(list);
    for (u32 i = 0; i < count; ++i) {
        const void* row = STOCK_JSON_ELEMENT(list, i);
        if (kind(row) != (u32)KIND_OBJECT) continue;
        int id = row_number(row);
        if (id >= (int)ID_FIRST && (u32)id - (u32)ID_FIRST < n) {
            u32 e = (u32)id - (u32)ID_FIRST;
            there[e >> 5] |= 1u << (e & 31u);
            continue;
        }
        const char* text = text_of(STOCK_JSON_MEMBER(row, KEY_TYPE));
        if (text != 0 && dbox == 0 && same_text(text, DBOX_NAME, NAME)) dbox = row;
    }
    if (dbox == 0) return;
    for (u32 e = 0; e < n; ++e)
        if (((there[e >> 5] >> (e & 31u)) & 1u) == 0) add_row(STOCK_JSON_PLACE(document, KEY_LIST), e, dbox);
}

extern "C" int op1f_drum_row_is(const void* row) OP1F_NAMED("op1f_drum_row_is");
// Base 82: a row the base added is known by its number, ids 32 to 32 + the count - 1, whatever its text (a label).
extern "C" int op1f_drum_row_is(const void* row) {
    u32 n = drum_count;
    if (n == 0) return 0;
    int id = row_number(row);
    return id >= (int)ID_FIRST && (u32)id - (u32)ID_FIRST < n ? 1 : 0;
}

// ---------------------------------------------------------------- D1: a pick in the drum's engine list, or by MIDI

// `from` is the pick's return, as the entry found it (module/build_r21_drum.s): LIST_RETURN for the list's pick.
extern "C" void op1f_drum_pick_do(unsigned id, unsigned slot, unsigned from) OP1F_NAMED("op1f_drum_pick_do");
extern "C" void op1f_drum_pick_do(unsigned id, unsigned slot, unsigned from) {
    u32 mask, n = drum_count;
    if (slot >= (u32)SLOTS || n == 0) {
        ROOM_PICK(id, slot);
        return;
    }
    u32 bit = 1u << slot;
    u32 list = RD32(CURRENT_SCREEN) == (u32)LIST_SCREEN;
    if (id >= (u32)ID_FIRST && id - (u32)ID_FIRST < n) {                           // any of the engines registered
        u32 e = id - (u32)ID_FIRST, again = KIT_UNKNOWN;
        // On a sound that plays dbox and was not moved there by the list on the way: when the owner picked the engine
        // in the list, a kit is loaded for it (the sampler it rides), when one is known (kit_for_dbox), and the ride
        // starts as on the drum sampler. A pick by MIDI or a pack's own there is refused, as before: no kit is put
        // under a sound with no one looking. A sound the list's last preview put on dbox counts as on dbox even while
        // that load has not landed yet.
        u32 dbox_kit = KIT_UNKNOWN;
        u32 on_dbox = RD32(DRUM_TYPES + 4u * slot) != (u32)DRUM_SAMPLER || (list && (dbox_last & bit) != 0);
        if (on_dbox && list && from == (u32)LIST_RETURN && !((previewed & bit) != 0 && (int)kit_kept[slot] <= 0))
            dbox_kit = kit_for_dbox(slot);
        MASK_OFF(mask);
        // The list sorts its rows by name, so an engine's row may stand above dbox's: the cursor on its way loads dbox
        // on the sound (the list's preview). When that sound's own kit is known, the pick is taken as on the drum
        // sampler, and the sound's own kit asked again behind the preview, as behind a kit's.
        on_dbox = RD32(DRUM_TYPES + 4u * slot) != (u32)DRUM_SAMPLER || (list && (dbox_last & bit) != 0);
        u32 passed = on_dbox && list && (previewed & bit) != 0 && (int)kit_kept[slot] <= 0;
        dbox_last &= ~bit;
        if (!on_dbox || passed || (int)dbox_kit <= 0) {
            if (passed || (int)dbox_kit <= 0) via_stock |= bit;
            if ((rides & bit) == 0 || engine_of[slot] != e) {
                member_due |= bit;
                more_due |= bit;                                                    // base 65: a ride begun or moved
            }
            engine_of[slot] = (u8)e;
            rides |= bit;
            told &= ~bit;
            grace_until[slot] = frames + (u32)GRACE_FRAMES;                         // the list's loads still on their way keep it
            if ((previewed & bit) != 0) {                                           // the list loaded kits on the way here
                previewed &= ~bit;
                u32 own = kit_kept[slot];
                if ((int)own <= 0) {
                    again = own;                                                    // the sound's own kit, asked again behind them
                    kit_now[slot] = own;
                    restored_id[slot] = own;
                    restored |= bit;
                    if (list) asked |= bit;
                } else {
                    unknown |= bit;                                                 // not known: the list's last kit stays
                }
            }
            if (on_dbox && !passed) {                                               // on dbox: the kit found loaded under it
                again = dbox_kit;
                kit_now[slot] = dbox_kit;
                from_dbox_kit[slot] = dbox_kit;
                from_dbox |= bit;
                if (list) asked |= bit;
            }
        } else {
            refused_of[slot] = (u8)e;
            refused |= bit;                                                         // the sound stays as it is
        }
        MASK_ON(mask);
        if (again != KIT_UNKNOWN) ROOM_PICK(again, slot);                           // the firmware's own pick of that kit
        return;                                                                     // the drum sampler plays on: no pick of the firmware's
    }
    if ((int)id <= 0) {                                                             // a kit of the drum sampler
        // None picked since the start: the firmware's answer, the one the list opened on, asked only on the list's own
        // pick (its return LIST_RETURN, the key thread) and only before any pick of that slot was handed on while the
        // list shows (the answer is the sound as it was, before this pick's load). Otherwise the kit stays unknown.
        u8 found = 0;
        int was = 0;
        if (list && from == (u32)LIST_RETURN && kit_kept[slot] == KIT_UNKNOWN && (asked & bit) == 0)
            was = STOCK_DRUM_KIT_ID(slot, &found);
        MASK_OFF(mask);
        if (found && was <= 0 && kit_kept[slot] == KIT_UNKNOWN) {
            kit_kept[slot] = (u32)was;
            looked_up |= bit;
        }
        kit_now[slot] = id;
        dbox_last &= ~bit;
        if (list) { previewed |= bit; asked |= bit; }                               // the list's preview: the sound's own kit stays as it was
        else { kit_kept[slot] = id; previewed &= ~bit; }                           // by MIDI: the sound's own kit at once
        MASK_ON(mask);
    } else {
        // An engine of the unit's (dbox). On the list's way to an engine's row it is a preview like a kit's: the
        // sound's own kit is looked up as there (before this pick's load) and asked again at the engine's pick.
        u8 found = 0;
        int was = 0;
        if (list && from == (u32)LIST_RETURN && kit_kept[slot] == KIT_UNKNOWN && (asked & bit) == 0 &&
            RD32(DRUM_TYPES + 4u * slot) == (u32)DRUM_SAMPLER)
            was = STOCK_DRUM_KIT_ID(slot, &found);
        MASK_OFF(mask);
        if (found && was <= 0 && kit_kept[slot] == KIT_UNKNOWN) {
            kit_kept[slot] = (u32)was;
            looked_up |= bit;
        }
        kit_now[slot] = KIT_NONE;                                                   // an engine of the unit's: no kit
        if (list) { asked |= bit; previewed |= bit; dbox_last |= bit; }             // marked at the pick: its load lands later
        else { kit_kept[slot] = KIT_NONE; previewed &= ~bit; dbox_last &= ~bit; }
        MASK_ON(mask);
    }
    if ((rides & bit) != 0) {                                                       // any other pick ends the ride: the list's
        MASK_OFF(mask);                                                             // cursor left the engine's row
        rides &= ~bit;
        via_stock &= ~bit;
        member_due |= bit;
        more_due |= bit;                                                            // base 65: told as a pick of none
        told &= ~bit;
        MASK_ON(mask);
    }
    ROOM_PICK(id, slot);
}

// ---------------------------------------------------------------- the row the drum's list opens on

// The firmware's drum_kit_id (0x8d4f7ba2), as the list asks it while it opens (the key thread): a drum sound that rides
// a pack's engine and plays the drum sampler opens the list on the engine's row, found; any other the firmware's own
// answer (its kit, or dbox's row). The base's own lookups of a sound's kit call the room, the firmware's function.
extern "C" int op1f_drum_row_do(unsigned slot, u8* found) OP1F_NAMED("op1f_drum_row_do");
extern "C" int op1f_drum_row_do(unsigned slot, u8* found) {
    u32 n = drum_count;
    if (slot < (u32)SLOTS && n != 0 && ((rides >> slot) & 1u) != 0 && RD32(DRUM_TYPES + 4u * slot) == (u32)DRUM_SAMPLER) {
        if (found) *found = 1;
        return (int)((u32)ID_FIRST + engine_at(slot, n));
    }
    return STOCK_DRUM_KIT_ID(slot, found);
}

// ---------------------------------------------------------------- the member, op1f_engine, of a drum sound

// What the values unit tells of the member at a drum slot (module/build_r6b_keeps.cpp, from op1f_keeps_frame on the
// display thread): a sound loaded there, the store read at the start, a value dropped. Read back at the next frame.
extern "C" void op1f_drum_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("op1f_drum_changed");
extern "C" void op1f_drum_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (u32)OP1F_KEEP_DRUM || which >= (u32)SLOTS || drum_count == 0) return;
    if (how != (u32)OP1F_KEPT_LOADED && how != (u32)OP1F_KEPT_START && how != (u32)OP1F_KEPT_DROPPED) return;
    u32 mask, bit = 1u << which;
    MASK_OFF(mask);
    if (how == (u32)OP1F_KEPT_LOADED) loads[which] = loads[which] + 1u;
    u32 sampler = RD32(DRUM_TYPES + 4u * which) == (u32)DRUM_SAMPLER;
    if (how == (u32)OP1F_KEPT_LOADED && (rides & bit) != 0 && (int)(grace_until[which] - frames) > 0 &&
        (sampler || (via_stock & bit) != 0)) {                                      // the review's mend: a sound of the drum sampler only, as the pick
        if (sampler) via_stock &= ~bit;                                             // (or dbox's preview landing before the kit asked again)
        member_due |= bit;                                                          // a load the list asked before the pick, or the sound's own kit
        more_due |= bit;                                                            // asked again: the ride and its engine stay, its member written
        kept |= bit;                                                                // (base 65: and the more values told as the pick's)
        told &= ~bit;
        grace_until[which] = frames + (u32)GRACE_FRAMES;                            // the unit loads a job at a time: the next may follow
    } else {
        told |= bit;
        member_due &= ~bit;                                                         // the loaded sound's member decides
        more_due &= ~bit;
    }
    MASK_ON(mask);
}

// The member's text: 1 when it is the JSON string of a registered engine's name, its number through `e`.
static int member_engine(const char* text, u32 n, u32* e) {
    u32 at = 0;
    while (text[at] == ' ' || text[at] == '\t' || text[at] == '\n' || text[at] == '\r') ++at;
    if (text[at] != '"') return 0;
    ++at;
    u32 len = 0;
    while (text[at + len] && text[at + len] != '"' && len < (u32)NAME) ++len;
    if (len == 0 || len >= (u32)NAME || text[at + len] != '"') return 0;
    char name[NAME];
    for (u32 c = 0; c < (u32)NAME; ++c) name[c] = c < len ? text[at + c] : (char)0;
    return engine_named(name, n, e);
}

static void read_member(u32 slot, u32 n) {
    char text[MEMBER_ROOM];
    int got = op1f_keeps_drum_engine_get(slot, text, (unsigned)MEMBER_ROOM);
    u32 e = 0;
    int ours = got > 0 && member_engine(text, n, &e);
    u32 bit = 1u << slot, mask;
    MASK_OFF(mask);
    if (ours && RD32(DRUM_TYPES + 4u * slot) == (u32)DRUM_SAMPLER) {
        engine_of[slot] = (u8)e;
        rides |= bit;
    } else {
        rides &= ~bit;                                                              // none, another's, or a sound on another engine
    }
    told &= ~bit;
    MASK_ON(mask);
}

static void write_member(u32 slot, u32 n) {
    u32 bit = 1u << slot;
    u32 riding = rides & bit, e = engine_at(slot, n);
    int answer;
    if (riding) {
        char text[MEMBER_ROOM];
        u32 at = put(text, 0, MEMBER_ROOM, "\"");
        at = put(text, at, MEMBER_ROOM, drums[e].name);
        put(text, at, MEMBER_ROOM, "\"");
        answer = op1f_keeps_drum_engine_set(slot, text);
    } else {
        answer = op1f_keeps_drum_engine_set(slot, 0);
    }
    if (answer == OP1F_NOT_NOW) return;                                             // again at the next frame
    u32 mask;
    MASK_OFF(mask);
    if ((rides & bit) == riding && (!riding || engine_of[slot] == e)) member_due &= ~bit;   // a pick since: written again at the next frame
    MASK_ON(mask);
}

// ---------------------------------------------------------------- the frame's work

static const char* why_text(u32 why) {
    switch (why) {
    case WHY_TAKEN: return "its name is one the drum's engine list already shows";
    case WHY_NAME: return "its name is not one the drum's engine list can show";
    case WHY_LIST: return "the unit's catalog holds no list of drum engines";
    case WHY_DBOX: return "the unit's list of drum engines holds no row for dbox";
    case WHY_FULL: return "the base takes 128 drum engines of packs already";
    case WHY_VOICES: return "its table of a drum engine that sounds is not in order (base 63)";
    }
    return "?";
}

// The start's lines, at the first frame: the first SAID_ONE_BY_ONE engines one line each and the others in one line,
// the first ASIDES_KEPT asks left aside one line each and the others counted, so that many engines do not crowd the
// start's first lines out of the log's file.
static void say_start(u32 n) {
    for (u32 e = 0; e < n && e < (u32)SAID_ONE_BY_ONE; ++e)
        op1f_log(3, LOG_FILE, 1, "drum: '%s' of '%s' rides the drum sampler, entry %u of the drum's engine list%s%s%s", drums[e].name, pack_of(drums[e].slot),
                 (u32)ID_FIRST + e, labels[e] ? ", shown as '" : "", labels[e] ? labels[e] : "", labels[e] ? "'" : "");   // base 82: its label
    for (u32 e = 0; e < n; ++e) {                                                   // base 82: a label that does not show, each
        if (label_why[e] == (u8)OP1F_B82_TAKEN)
            op1f_log(2, LOG_FILE, 40, "drum: the label '%s' of '%s' of '%s' is left aside: another row of the drum's engine list shows it or is named so; its row shows its name",
                     (const char*)op1f_cards_2.slots[drums[e].slot].card->asks[drums[e].ask].what + (u32)OP1F_B82_AT_DRUM_ENGINE, drums[e].name,
                     pack_of(drums[e].slot));
        else if (label_why[e] == (u8)OP1F_B82_NOT_IN_ORDER)
            op1f_log(2, LOG_FILE, 40, "drum: the label of '%s' of '%s' is left aside: it is not 1 to 15 characters of a-z, 0-9, ' ', '-' and '_'; its row shows its name",
                     drums[e].name, pack_of(drums[e].slot));
    }
    if (n > (u32)SAID_ONE_BY_ONE)
        op1f_log(3, LOG_FILE, 6, "drum: %u more ride the drum sampler, entries %u to %u of the drum's engine list, from '%s' to '%s': not said one by one",
                 n - (u32)SAID_ONE_BY_ONE, (u32)ID_FIRST + (u32)SAID_ONE_BY_ONE, (u32)ID_FIRST + n - 1u, drums[SAID_ONE_BY_ONE].name, drums[n - 1u].name);
    for (u32 i = 0; i < aside_count; ++i) {
        const Aside* s = &asides[i];
        op1f_log(2, LOG_FILE, 2, "drum: the drum engine of '%s' (its ask %u) is left aside: %s", pack_of(s->slot), (u32)s->ask, why_text(s->why));
    }
    if (aside_more) op1f_log(2, LOG_FILE, 7, "drum: %u more drum engine ask(s) left aside, not said", aside_more);
}

extern "C" void op1f_drum_frame() OP1F_NAMED("op1f_drum_frame");
extern "C" void op1f_drum_frame() {
    frames = frames + 1u;
    u32 n = drum_count;
    if (n == 0 && aside_count == 0) return;
    if (!unit.said) {
        unit.said = 1;
        say_start(n);
    }
    if (n == 0) return;
    u32 g = restored | unknown | looked_up;
    if (g) {
        u32 mask, rs, un, lu;
        MASK_OFF(mask);
        rs = restored; un = unknown; lu = looked_up;
        restored = 0; unknown = 0; looked_up = 0;
        MASK_ON(mask);
        for (u32 s = 0; s < (u32)SLOTS; ++s) {
            if (unit.ride_lines >= (u32)RIDE_LINES) break;
            u32 bit = 1u << s;
            const char* name = drums[engine_at(s, n)].name;
            if (lu & bit) {
                ++unit.ride_lines;
                op1f_log(3, LOG_FILE, 8, "drum: drum %u's own kit, as the list opened on it: %d", s + 1u, (int)kit_kept[s]);
            }
            if (rs & bit) {
                ++unit.ride_lines;
                op1f_log(3, LOG_FILE, 9, "drum: drum %u rides '%s' with its own kit (%d), asked again behind the kits the list loaded on the way", s + 1u, name, (int)restored_id[s]);
            }
            if (un & bit) {
                ++unit.ride_lines;
                op1f_log(2, LOG_FILE, 10, "drum: drum %u rides '%s' over the kit the list loaded last: its own kit is not known", s + 1u, name);
            }
        }
    }
    if (RD32(CURRENT_SCREEN) != (u32)LIST_SCREEN) {                                 // the list is closed: what it left is the sound's own kit
        u32 mask;                                                                   // (after the lines, which read the kit looked up)
        MASK_OFF(mask);
        for (u32 s = 0; s < (u32)SLOTS; ++s) kit_kept[s] = kit_now[s];
        previewed = 0;
        asked = 0;
        dbox_last = 0;
        MASK_ON(mask);
    }
    u32 r = refused;
    if (r) {
        u8 picked[SLOTS];
        u32 mask;
        MASK_OFF(mask);
        r = refused;
        refused = 0;
        for (u32 s = 0; s < (u32)SLOTS; ++s) picked[s] = refused_of[s];
        MASK_ON(mask);
        for (u32 s = 0; s < (u32)SLOTS; ++s)
            if (((r >> s) & 1u) && unit.ride_lines < (u32)RIDE_LINES) {
                ++unit.ride_lines;
                u32 e = picked[s] < n ? (u32)picked[s] : 0u;
                op1f_log(2, LOG_FILE, 3, "drum: '%s' picked on drum %u, which plays another engine: pick the drum sampler there first", drums[e].name, s + 1u);
            }
    }
    u32 d = from_dbox;
    if (d) {
        u32 kits[SLOTS];
        u32 mask;
        MASK_OFF(mask);
        d = from_dbox;
        from_dbox = 0;
        for (u32 s = 0; s < (u32)SLOTS; ++s) kits[s] = from_dbox_kit[s];
        MASK_ON(mask);
        for (u32 s = 0; s < (u32)SLOTS; ++s)
            if (((d >> s) & 1u) && unit.ride_lines < (u32)RIDE_LINES) {
                ++unit.ride_lines;
                op1f_log(3, LOG_FILE, 13, "drum: drum %u played dbox: '%s' rides a kit loaded for it (%d)", s + 1u, drums[engine_at(s, n)].name, (int)kits[s]);
            }
    }
    u32 k = kept;
    if (k) {
        u32 mask;
        MASK_OFF(mask);
        k = kept;
        kept = 0;
        MASK_ON(mask);
        for (u32 s = 0; s < (u32)SLOTS; ++s)
            if (((k >> s) & 1u) && unit.ride_lines < (u32)RIDE_LINES) {
                ++unit.ride_lines;
                op1f_log(3, LOG_FILE, 5, "drum: drum %u keeps '%s' over the kit loaded just after the pick", s + 1u, drums[engine_at(s, n)].name);
            }
    }
    u32 picks, mask;                                                                // base 65: the rides picked since the last frame
    MASK_OFF(mask);
    picks = more_due;
    more_due = 0;
    MASK_ON(mask);
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        u32 bit = 1u << s;
        if ((told & bit) != 0) {
            read_member(s, n);
            op1f_drum_voices_ride(s, (u32)OP1F_MORE_LOADED);                        // base 65: a load, the start or a drop, read back
        } else if ((member_due & bit) != 0) {
            write_member(s, n);
        }
        if ((picks & bit) != 0) op1f_drum_voices_ride(s, (u32)OP1F_MORE_PICKED);    // base 65: where the member is written after a pick
    }
    u32 now = rides;
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        u32 bit = 1u << s, e = engine_at(s, n);
        u32 on = now & bit;
        if (on == (said_rides & bit) && (on == 0 || said_of[s] == e)) continue;     // a ride begun, ended, or moved to another engine
        said_rides = (said_rides & ~bit) | on;
        if (on) said_of[s] = (u8)e;
        if (unit.ride_lines >= (u32)RIDE_LINES) continue;
        ++unit.ride_lines;
        if (on) op1f_log(3, LOG_FILE, 4, "drum: drum %u rides '%s'", s + 1u, drums[e].name);
        else op1f_log(3, LOG_FILE, 4, "drum: drum %u plays the drum sampler's own page again", s + 1u);
    }
    op1f_drum_voices_frame();                                                       // base 63: the voices of the engines that sound
}

// For the cards unit: 1 while drum slot `drum` rides the engine of the ask `ask` of the card in slot `slot`, and still
// plays the drum sampler (while a sound loaded there is not read back yet: the engine it last rode).
extern "C" int op1f_drum_rides(unsigned drum, unsigned slot, unsigned ask) OP1F_NAMED("op1f_drum_rides");
extern "C" int op1f_drum_rides(unsigned drum, unsigned slot, unsigned ask) {
    u32 n = drum_count;
    if (n == 0 || drum >= (u32)SLOTS || ((rides >> drum) & 1u) == 0) return 0;
    const Drum* d = &drums[engine_at(drum, n)];
    if ((u32)d->slot != slot || (u32)d->ask != ask) return 0;
    return RD32(DRUM_TYPES + 4u * drum) == (u32)DRUM_SAMPLER ? 1 : 0;
}

// Base 88: for the measuring unit (module/build_b75_usage.cpp): the pack's drum engine drum slot `slot` rides, its number and
// 1, or 0 for none. Any thread: two words read.
extern "C" u32 op1f_drum_ride_of(u32 slot) OP1F_NAMED("op1f_drum_ride_of");
extern "C" u32 op1f_drum_ride_of(u32 slot) { return slot < (u32)SLOTS && ((rides >> slot) & 1u) != 0 ? engine_of[slot] + 1u : 0u; }

// For the cards unit: 1 when the ask `ask` of the card in slot `card_slot` is a drum engine registered.
extern "C" int op1f_drum_holds(unsigned card_slot, unsigned ask) OP1F_NAMED("op1f_drum_holds");
extern "C" int op1f_drum_holds(unsigned card_slot, unsigned ask) {
    if (drum_count == 0 || card_slot >= (u32)CARDS || ask >= (u32)OP1F_ASKS_MOST) return 0;
    return (held[card_slot] >> ask) & 1u;              // the review's note: one word, not a pass over the engines, for every page's call
}

// Base 78: the mark of a base whose op1f_riding answers for a drum engine ask and that offers op1f_drum_engine_pick.
extern "C" const unsigned op1f_drum_rides_1 OP1F_NAMED("op1f_drum_rides_1");
const unsigned op1f_drum_rides_1 = 1;

// Base 78, for the effects unit's op1f_riding (an ask with no values): a bit a drum slot that rides the drum engine of
// the ask `ask` of the card in slot `card_slot`, plays the drum sampler and whose sound loaded last is read back; 0 for
// an ask that is not a drum engine registered. Any thread: single words.
extern "C" unsigned op1f_drum_riding(unsigned card_slot, unsigned ask) OP1F_NAMED("op1f_drum_riding");
extern "C" unsigned op1f_drum_riding(unsigned card_slot, unsigned ask) {
    if (!op1f_drum_holds(card_slot, ask)) return 0;
    u32 bits = 0, now = rides & ~told;
    for (u32 s = 0; s < (u32)SLOTS; ++s)
        if (((now >> s) & 1u) != 0 && op1f_drum_rides(s, card_slot, ask)) bits |= 1u << s;
    return bits;
}

// Base 78: op1f_drum_engine_pick (module/build_r6e_card.h words it): the ride of drum slot `slot` asked by the pack of
// the card's drum engine `ask`, from its frame function. No firmware pick, no grace, no kit asked again, no line.
extern "C" int op1f_drum_engine_pick(const Op1fCard* card, unsigned ask, unsigned slot) OP1F_NAMED("op1f_drum_engine_pick");
extern "C" int op1f_drum_engine_pick(const Op1fCard* card, unsigned ask, unsigned slot) {
    u32 n = drum_count, c = 0, e = 0;
    u32 seen = op1f_cards_2.count > (u32)CARDS ? (u32)CARDS : op1f_cards_2.count;
    while (c < seen && op1f_cards_2.slots[c].card != card) ++c;
    if (card == 0 || c == seen || !op1f_drum_holds(c, ask) || slot >= (u32)SLOTS) return OP1F_BAD_NAME;
    if (op1f_cards_calling() != c + 1u || RD32(CURRENT_SCREEN) == (u32)LIST_SCREEN) return OP1F_NOT_NOW;
    while (e < n && ((u32)drums[e].slot != c || (u32)drums[e].ask != ask)) ++e;
    u32 bit = 1u << slot, mask;
    int answer = 0;
    MASK_OFF(mask);
    if ((told & bit) != 0) answer = OP1F_NOT_NOW;                                  // a sound loaded there, not read back yet
    else if (RD32(DRUM_TYPES + 4u * slot) != (u32)DRUM_SAMPLER) answer = OP1F_NOT_HERE;
    else if ((rides & bit) != 0) answer = engine_of[slot] == e ? 0 : OP1F_NOT_HERE;
    else {
        engine_of[slot] = (u8)e;
        rides |= bit;
        member_due |= bit;
        more_due |= bit;                                                            // base 65: told as a pick
        grace_until[slot] = frames;                                                 // no grace: a load after it is read as any load
    }
    MASK_ON(mask);
    return answer;
}

// For the sample unit (module/build_r17_sample.cpp), in the engines unit's words (op1f_engines_ride): drum slot `slot`'s
// ride, 0 none, 1 with `card` (the card's slot) and `ask` of the engine it rides, 2 the same while a sound loaded there
// is not read back yet (the engine it last rode); `loads` the sounds loaded onto the slot since the start. Any thread:
// single words.
extern "C" unsigned op1f_drum_ride(unsigned slot, unsigned* card, unsigned* ask, unsigned* count) OP1F_NAMED("op1f_drum_ride");
extern "C" unsigned op1f_drum_ride(unsigned slot, unsigned* card, unsigned* ask, unsigned* count) {
    if (slot >= (u32)SLOTS) return 0;
    if (count) *count = loads[slot];
    u32 n = drum_count;
    if (n == 0) return 0;
    const Drum* d = &drums[engine_at(slot, n)];
    if (card) *card = d->slot;
    if (ask) *ask = d->ask;
    if ((told >> slot) & 1u) return 2;
    if (((rides >> slot) & 1u) == 0 || RD32(DRUM_TYPES + 4u * slot) != (u32)DRUM_SAMPLER) return 0;
    return 1;
}

// Base 63, for the drum voices unit: the number of the engine drum slot `slot` rides (0 on), while it rides one and
// plays the drum sampler; -1 else. Any thread: single words.
extern "C" int op1f_drum_engine_on(unsigned slot) OP1F_NAMED("op1f_drum_engine_on");
extern "C" int op1f_drum_engine_on(unsigned slot) {
    u32 n = drum_count;
    if (n == 0 || slot >= (u32)SLOTS || ((rides >> slot) & 1u) == 0 || RD32(DRUM_TYPES + 4u * slot) != (u32)DRUM_SAMPLER) return -1;
    return (int)engine_at(slot, n);
}

// Base 63, for the drum voices unit: how many engines are registered (0 before the first catalog read), and the ask of
// engine `e` with its card's slot, or 0 past the count. Any thread.
extern "C" unsigned op1f_drum_engine_count() OP1F_NAMED("op1f_drum_engine_count");
extern "C" unsigned op1f_drum_engine_count() {
    return drum_count;
}

extern "C" const Op1fAsk* op1f_drum_engine_ask(unsigned e, unsigned* card_slot) OP1F_NAMED("op1f_drum_engine_ask");
extern "C" const Op1fAsk* op1f_drum_engine_ask(unsigned e, unsigned* card_slot) {
    if (e >= drum_count) return 0;
    const Drum* d = &drums[e];
    if (card_slot) *card_slot = d->slot;
    return &op1f_cards_2.slots[d->slot].card->asks[d->ask];
}
