// Base 79: the tapes on the unit (module/build_r6e_card.h, "Base 79: the tapes on the unit, and sub folders", says the
// interface and its rules; the sub folders of the same part are the folders unit's, module/build_r2_folders.cpp).
// op1f_tape_place tells a pack which places of the unit's tape list hold a tape, which one is loaded, and a value the
// pack keeps with the tape (level 7) as each tape holds it, so that the pack can let go of what it keeps for a tape
// that is gone. Nothing in it is made for one pack.
//
// What it reads, on the display thread inside the pack's own frame function, and nothing else:
//   - the unit's index of its tapes, user/tape_index.json: a list, an entry a place of the tape list, each
//     {"active": true or false, "label": "<text>"}. The unit writes it at once (a temporary file renamed over) when a
//     tape is made, copied or deleted. A place holds a tape when its label is not "(empty)" (an empty label or any
//     other text is a tape's: when unsure, keep); an entry with no label is not as the unit writes it. A deleted tape's
//     entry becomes {"active": false, "label": "(empty)"} and its file, user/tapeNN.json (NN the place + 1, in two
//     digits), is left with the members it held: a file with members is no tape, so the file of a place labelled
//     "(empty)" is never read. A new tape or a copy takes the first entry labelled "(empty)"; a new tape's file is the
//     template's, a copy's is its original's, members and all.
//     "active" marks the selected tape, one entry at most, and says nothing of whether a place holds a tape: not read.
//   - the word 0x848cfcec: the loaded tape's place, 0 to 7, or -1 while no tape is open (during a copy);
//   - the word 0x84d25bcc: not 0 while the disk mode is open;
//   - the file of one tape, read whole with the plain reader, when a value of a place that holds a tape and is not the
//     loaded one is asked for. The loaded tape's value is the one the base holds now (op1f_value_get's own), whatever
//     its file still says: the unit writes the file only at its own save.
// The firmware's calls: the size 0x8c051f9c (-1 for no file, and no line), the plain reader 0x8c0534d0 (into a value
// made first), and the JSON library's calls on a value, each as the keeps unit binds it (module/build_r6b_keeps.cpp).
// The keeps unit says whether a key is one of the card's own kept with the tape, whether a tape load waits to be told
// to the packs, which place its held values belong to, and makes a value's text (op1f_keeps_tape_key,
// op1f_keeps_tape_untold, op1f_keeps_tape_held, op1f_keeps_value_text).
//
// A tape load on the key's thread may come between two reads of one call (the thread waits on the disk while it reads
// a tape's file): the loaded word and the keeps unit's word are read again at the call's end, and a call that saw
// either move answers OP1F_NOT_NOW, whatever it read. And the word may move before the load's hook has put the new
// tape's values into the base (the keeps unit records, with the values, the word as the hook read it): the loaded
// tape's held value is answered only while the word is that recorded place, OP1F_NOT_NOW otherwise. The keeps unit
// forgets that place whenever it sees the word at -1 (each frame, and here: a call that reads -1 asks it), so that a
// tape opened at the place of the one closed is not taken for it. A close and an open with no frame and no call between
// them leave the place as it was: the header says so to the packs.
//
// Nothing is divided. Compiled for the PC with OP1F_HOST defined, by a harness (tools/tests/host/tapes_test.cpp) that
// defines the stand-ins named below before it takes this file in.

#include "build_r6e_card.h"

typedef unsigned int u32;
typedef int i32;
typedef unsigned char u8;

struct Json { u32 words[4]; };                       // a value of the firmware's JSON library is 12 bytes; 16 here, as the keeps unit's

typedef int (*FileSizeFn)(const char* path);
typedef int (*JsonReadFileFn)(const char* path, void* document);
typedef void (*JsonMakeFn)(void* value, int kind);
typedef void (*JsonDestroyFn)(void* value);
typedef int (*JsonHasFn)(const void* value, const char* key);
typedef const void* (*JsonMemberFn)(const void* value, const char* key);
typedef u32 (*JsonSizeFn)(const void* value);
typedef const void* (*JsonElementFn)(const void* value, u32 index);
typedef const char* (*JsonCStringFn)(const void* value);

#ifdef OP1F_HOST
// The harness's: STOCK_FILE_SIZE, STOCK_JSON_READ_FILE, STOCK_JSON_MAKE, STOCK_JSON_DESTROY, STOCK_JSON_HAS,
// STOCK_JSON_MEMBER, STOCK_JSON_SIZE, STOCK_JSON_ELEMENT, STOCK_JSON_CSTRING, W_TAPE, W_DISK.
#else
#define STOCK_FILE_SIZE ((FileSizeFn)0x8c051f9cu)          // a file's bytes, -1 when there is none
#define STOCK_JSON_READ_FILE ((JsonReadFileFn)0x8c0534d0u)   // a file read into a value: not 0 when it was read
#define STOCK_JSON_MAKE ((JsonMakeFn)0x8c085ba8u)          // a value of a kind: 0 null
#define STOCK_JSON_DESTROY ((JsonDestroyFn)0x8c0844e0u)
#define STOCK_JSON_HAS ((JsonHasFn)0x8c085068u)            // whether an object (or null) has a member of that name
#define STOCK_JSON_MEMBER ((JsonMemberFn)0x8c084f74u)      // an object's member, the library's shared null when none
#define STOCK_JSON_SIZE ((JsonSizeFn)0x8c084c22u)
#define STOCK_JSON_ELEMENT ((JsonElementFn)0x8c084ee0u)    // a list's element, the shared null when none
#define STOCK_JSON_CSTRING ((JsonCStringFn)0x8c084748u)    // a text's characters: only for a value of the kind of a text
#define W_TAPE (*(volatile i32*)0x848cfcecu)               // the loaded tape's place, -1 none
#define W_DISK (*(volatile i32*)0x84d25bccu)               // 0 while the disk mode is shut
#endif

// The base's other units: the cards unit's slot of a card and the slot whose frame function runs now
// (module/build_r6d_cards.cpp); the keeps unit's four (module/build_r6b_keeps.cpp).
extern "C" int op1f_cards_slot(const Op1fCard* card) OP1F_NAMED("op1f_cards_slot");
extern "C" u32 op1f_cards_calling() OP1F_NAMED("op1f_cards_calling");
extern "C" int op1f_keeps_tape_key(const Op1fCard* card, const char* key) OP1F_NAMED("op1f_keeps_tape_key");
extern "C" u32 op1f_keeps_tape_untold() OP1F_NAMED("op1f_keeps_tape_untold");
extern "C" int op1f_keeps_tape_held() OP1F_NAMED("op1f_keeps_tape_held");
extern "C" int op1f_keeps_value_text(const void* value, char* out, unsigned room) OP1F_NAMED("op1f_keeps_value_text");

static const char TAPES_LOG[] = "../src/main/op1f_tapes.cpp";
static const char INDEX_PATH[] = "user/tape_index.json";
enum {
    KIND_NULL = 0, KIND_STRING = 4, KIND_BOOL = 5, KIND_LIST = 6, KIND_OBJECT = 7, KIND_AT = 4,   // the library's kinds, its kind byte
    PLACES_MOST = 99,                                  // NN of user/tapeNN.json is two digits
    LABEL = 16, TAPE_PATH = 24                         // user/tapeNN.json: sixteen characters and the end
};
static_assert(sizeof(Op1fTapePlace) == 28 && LABEL == sizeof(((Op1fTapePlace*)0)->label), "the record of a tape's place is 28 bytes");

const unsigned op1f_tapes_1 = 1;                       // the mark: its address is not 0 on base 79 on

static struct {
    u32 calls;                                         // calls past the refusals, since the start
    u32 index_failures, tape_failures;                 // the index or a tape's file not read: the first of each said
    u32 entry_failures;                                // an entry of the index with no label: the first said
    u32 moved;                                         // calls that saw a tape load come during them
    u32 unheld;                                        // calls for the loaded tape's value while the base held another's
} tapes;

static u32 kind_of(const void* value) {
    return ((const volatile u8*)value)[KIND_AT];
}

// Whether a text is the label of an entry that holds no tape, "(empty)", exactly.
static u32 is_no_tape(const char* chars) {
    const char* empty = "(empty)";
    u32 i = 0;
    for (; empty[i]; ++i)
        if (chars[i] != empty[i]) return 0;
    return chars[i] == 0 ? 1u : 0u;
}

// An object's member by name, or 0 when it has none or the value is not an object.
static const void* member_of(const void* object, const char* key) {
    if (object == 0 || kind_of(object) != (u32)KIND_OBJECT || !STOCK_JSON_HAS(object, key)) return 0;
    return STOCK_JSON_MEMBER(object, key);
}

// user/tapeNN.json for a place of 0 to 98: NN the place + 1 in two digits, by subtraction (nothing is divided).
static void tape_path(char* out, u32 place) {
    const char* head = "user/tape";
    u32 at = 0;
    for (; head[at]; ++at) out[at] = head[at];
    u32 ones = place + 1u, tens = 0;
    while (ones >= 10u) { ones -= 10u; ++tens; }
    out[at++] = (char)('0' + tens);
    out[at++] = (char)('0' + ones);
    const char* tail = ".json";
    for (u32 i = 0; i < 6u; ++i) out[at + i] = tail[i];
}

// A file not read: OP1F_FAILED, said the first time of each kind (the index, line 1; a tape's file, line 2; an entry
// of the index with no label, line 3).
static int tapes_failed(u32* count, int line, const Op1fCard* card, const char* path, const char* why) {
    if (++*count == 1u)
        op1f_log(1, TAPES_LOG, line, "tapes: '%.16s' asked for a tape's place: %s could NOT be read (%s); said once", card->name, path, why);
    return OP1F_FAILED;
}

// The member `key` at the top of a tape's file, read whole, as text into `text`: its bytes, 0 when the file holds no
// such member (or one the base would not take), OP1F_TOO_LARGE, or OP1F_FAILED (the file not there or not an object).
static int tape_value(const Op1fCard* card, const char* path, const char* key, char* text, unsigned room) {
    Json file;
    STOCK_JSON_MAKE(&file, KIND_NULL);
    const char* fault = 0;
    int got = 0;
    if (STOCK_FILE_SIZE(path) < 0) fault = "there is no such file";
    else if (!STOCK_JSON_READ_FILE(path, &file)) fault = "it is not JSON";
    else if (kind_of(&file) != (u32)KIND_OBJECT) fault = "it is not an object";
    else got = op1f_keeps_value_text(member_of(&file, key), text, room);
    STOCK_JSON_DESTROY(&file);
    return fault ? tapes_failed(&tapes.tape_failures, 2, card, path, fault) : got;
}

extern "C" int op1f_tape_place(const Op1fCard* card, unsigned place, const char* key, Op1fTapePlace* out, char* text, unsigned room) {
    if (out) {
        out->places = out->there = out->loaded = 0;
        for (u32 i = 0; i < (u32)LABEL; ++i) out->label[i] = 0;
    }
    int slot = card ? op1f_cards_slot(card) : -1;
    if (slot < 0 || op1f_cards_calling() != (u32)slot + 1u) return OP1F_NOT_NOW;   // the card's frame function only
    if (W_DISK != 0 || op1f_keeps_tape_untold()) return OP1F_NOT_NOW;              // the computer owns the disk; a load the packs are not yet told of
    i32 loaded = W_TAPE;
    if (loaded < 0) {                                                               // no tape open: a copy is being made, or a tape closed and the next not yet open
        (void)op1f_keeps_tape_held();                                               // which forgets the place the held values belong to
        return OP1F_NOT_NOW;
    }
    if (key) {
        int why = op1f_keeps_tape_key(card, key);                                   // a pack reads its own values only
        if (why) return why;
    }
    ++tapes.calls;
    // The index: the place's entry, read whole; the document given back before anything else is read.
    u32 places = 0, there = 0;
    char label[LABEL];
    for (u32 i = 0; i < (u32)LABEL; ++i) label[i] = 0;                          // all sixteen go out: none left as the stack had it
    const char* fault = 0;
    u32* failures = &tapes.index_failures;
    int line = 1;
    Json index;
    STOCK_JSON_MAKE(&index, KIND_NULL);
    if (STOCK_FILE_SIZE(INDEX_PATH) < 0) fault = "there is no such file";
    else if (!STOCK_JSON_READ_FILE(INDEX_PATH, &index)) fault = "it is not JSON";
    else if (kind_of(&index) != (u32)KIND_LIST) fault = "it is not a list";
    else {
        places = STOCK_JSON_SIZE(&index);
        if (places == 0 || places > (u32)PLACES_MOST) {
            fault = "it does not hold one to 99 places";
            places = 0;
        } else if (place < places) {
            // A tape there unless its label is "(empty)"; "active" (the selected tape only) is not read.
            const void* entry = STOCK_JSON_ELEMENT(&index, place);
            const void* name = member_of(entry, "label");
            const char* chars = name != 0 && kind_of(name) == (u32)KIND_STRING ? STOCK_JSON_CSTRING(name) : 0;
            if (chars == 0) {
                fault = "an entry has no label";
                failures = &tapes.entry_failures;
                line = 3;
                places = 0;
            } else {
                there = is_no_tape(chars) ? 0u : 1u;
                u32 n = 0;
                if (there)
                    for (; n + 1u < (u32)LABEL && chars[n]; ++n) label[n] = chars[n];   // cut, with its end
                label[n] = 0;
            }
        }
    }
    STOCK_JSON_DESTROY(&index);
    if (fault) return tapes_failed(failures, line, card, INDEX_PATH, fault);
    if (out) out->places = places;
    if (place >= places) return OP1F_BAD_VALUE;
    u32 is_loaded = place == (u32)loaded ? 1u : 0u;
    if (out) {
        out->there = there;
        out->loaded = is_loaded;
        for (u32 i = 0; i < (u32)LABEL; ++i) out->label[i] = label[i];
    }
    // The value: none for a place that holds no tape (its file's members are a deleted tape's), the base's own for the
    // loaded tape, the file's for another.
    int got = 0;
    if (key && there) {
        if (is_loaded) {
            if (op1f_keeps_tape_held() != loaded) {                                 // the word moved and the load's hook has not run: the held values are another tape's
                ++tapes.unheld;
                return OP1F_NOT_NOW;
            }
            got = op1f_value_get(card, OP1F_KEEP_TAPE, 0, key, text, room);
            if (got == OP1F_NO_FILE) got = 0;
        } else {
            char path[TAPE_PATH];
            tape_path(path, place);
            got = tape_value(card, path, key, text, room);
        }
    }
    if (W_TAPE != loaded || op1f_keeps_tape_untold()) {                            // a tape load came during the call
        (void)op1f_keeps_tape_held();                                               // the word at -1 now: the held place forgotten
        ++tapes.moved;
        return OP1F_NOT_NOW;
    }
    return got;
}
