// Base 86: on the computer, the folder of a tape with a long name is that tape's, and no name given there costs a
// recording. Nothing in it is made for one pack.
//
// When the disk mode opens, the firmware makes a folder for each tape, named as the tape is, and asks for the tape of each
// folder by its name (the place 0x8fcbbe16). It asks for the name's first 12 letters, in lower case. A name typed on the
// unit may be longer, and one a pack gave (op1f_tape_ask) may hold capitals: no tape has the shortened name, so the firmware
// made a new, empty tape of that name in the first free place, and the folder of the owner's tape showed that one. With no
// place free the tape had no folder at all.
//
// The folders of the tapes (op1f_tape_folder_name, from its stub in module/build_b86_tape_names.s). While the firmware
// builds its folders, a name that a tape on the unit has as it stands is handed on whole: what follows finds that tape, and
// makes nothing. So two tapes whose first 12 letters are the same, and a tape whose whole name is another's shortened one,
// each have their own folder.
//
// From there on a folder of a long-named tape is the owner's recording, where it was the empty tape before, and whatever
// the computer does with it (files, a delete, a new name) finds the first place that has the folder's name. So two places
// must never get one name from the computer, and a folder made there must never open a tape that is there already:
//   - A folder made on the computer (the same place, once the folders are built): its first 12 letters in lower case, as
//     before, when no tape has that name. Else a copy of a folder would write over another recording. Then the whole name,
//     up to MOST letters, in lower case; and when a tape has that too, its first letters with 2 to 9 behind. With no place
//     free there is no folder, as before.
//   - A new name given to a folder on the computer (op1f_tape_new_name, the place 0x8fcbbcde): the same first choice, which
//     the folder's own tape may have already; else the whole new name in lower case, when it has MOST letters at most and
//     no tape has it; else the tape keeps the name it has, and a line in the log says so.
//   The word of a place with no tape, "(empty)", counts as taken: a tape named so would be gone.
//   What the computer shows: the name it was given, for as long as the disk mode is open; the tape's own from the next time on.
//   Who calls: the disk mode's thread, which holds the lock of its folders once they are built.
//
// The firmware's text objects: the one handed out is made with the firmware's own call and given back by the firmware's
// code behind the place, which looks at its room: more than fifteen bytes stand in a block of the heap. One of ours that is
// put in its place is made after the first is given back. The firmware's shortening cuts the text it is handed as well: the
// whole name is copied before it.
// An empty tape made under an older base is a tape like any other, and stays until the owner deletes it.
#include "build_r6e_card.h"

typedef unsigned int u32;

typedef void (*LabelsFn)(void* list);
typedef void (*TextMakeFn)(void* out, const char* text);
typedef void (*NameShortFn)(void* out, void* name);
typedef void (*FreeFn)(void* memory);

#ifndef OP1F_HOST                                           // the harness has its own of each
#define STOCK_LABELS ((LabelsFn)0x8d4fc298u)               // (list object, any bytes): the labels of the unit's places, copied
#define STOCK_LABELS_END ((LabelsFn)0x8c0d7068u)           // (list object): its memory given back
#define STOCK_TEXT_MAKE ((TextMakeFn)0x8c03e434u)          // a text object from a C text
#define STOCK_NAME_SHORT ((NameShortFn)0x8fcbbbaeu)        // (text object to make, text object): its first 12 letters, in lower case; the second is cut too
#define STOCK_FREE ((FreeFn)0x8d4e63ccu)
#define W_FOLDERS (*(volatile u32*)0x84d25bc4u)            // the disk mode's folders: 0 until all are built, and once it is shut
#endif

// The firmware's text object, 28 bytes: the characters inside it while its room is under 16, else a pointer to them.
struct FwText {
    u32 head;
    union { char inside[16]; char* block; } chars;
    u32 length, room;
};
struct FwLabel { FwText name; u32 selected; };              // a place's, in the list's order; its low byte: the selected tape
struct FwLabels { u32 head; const FwLabel* begin; const FwLabel* end; const FwLabel* room; };
static_assert(sizeof(FwLabel) == 32 || sizeof(void*) != 4, "the firmware's list of labels");

static const char TAPES_LOG[] = "../src/main/op1f_tapes.cpp";
static const char NO_TAPE[] = "(empty)";
enum { INSIDE = 16, SHORT = 12, MOST = 36, ROOM = MOST * 4 + 4 };   // MOST: the letters the unit lets a name have, of four bytes at most

static const char* chars_of(const FwText* text) {
    return text->room < (u32)INSIDE ? text->chars.inside : text->chars.block;
}

static int same(const char* a, const char* b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

// The first place with this name, `but` left out; -1 for none.
static int place_named(const FwLabels* labels, const char* name, int but) {
    int place = 0;
    for (const FwLabel* at = labels->begin; at != labels->end; ++at, ++place)
        if (place != but && same(chars_of(&at->name), name)) return place;
    return -1;
}

static int taken(const FwLabels* labels, const char* name, int but) {
    return same(name, NO_TAPE) || place_named(labels, name, but) >= 0;
}

// The bytes of the letter at `at`, 1 to 4; 0 for a byte that begins none.
static u32 letter_bytes(const char* at) {
    u32 c = (unsigned char)at[0];
    u32 bytes = c < 0x80 ? 1 : (c & 0xe0) == 0xc0 ? 2 : (c & 0xf0) == 0xe0 ? 3 : (c & 0xf8) == 0xf0 ? 4 : 0;
    for (u32 i = 1; i < bytes; ++i)
        if ((at[i] & 0xc0) != 0x80) return 0;
    return bytes;
}

// The first `letters` letters of a name, as the firmware writes one from the computer: in lower case, a byte that is no
// letter's as '?'. Answers its bytes; `whole` whether nothing is left out.
static u32 name_copy(char* out, const char* from, u32 letters, int* whole) {
    u32 at = 0;
    for (; letters && *from; --letters) {
        u32 bytes = letter_bytes(from);
        if (bytes > 1) {
            while (bytes--) out[at++] = *from++;
            continue;
        }
        char c = *from++;
        out[at++] = bytes == 0 || (unsigned char)c < ' ' ? '?' : c >= 'A' && c <= 'Z' ? (char)(c + ('a' - 'A')) : c;
    }
    *whole = *from == 0;
    out[at] = 0;
    return at;
}

static void put_instead(FwText* text, const char* name) {
    if (text->room >= (u32)INSIDE) STOCK_FREE(text->chars.block);
    STOCK_TEXT_MAKE(text, name);
}

// At the place 0x8fcbbe16: the name under which the tape of a folder is looked for, and made when there is none.
extern "C" void op1f_tape_folder_name(FwText* out, FwText* name) OP1F_NAMED("op1f_tape_folder_name");
extern "C" void op1f_tape_folder_name(FwText* out, FwText* name) {
    int made_there = W_FOLDERS != 0;                        // the computer makes this folder
    FwLabels labels;
    STOCK_LABELS(&labels);
    if (!made_there && place_named(&labels, chars_of(name), -1) >= 0) {
        STOCK_TEXT_MAKE(out, chars_of(name));
        if (name->length > (u32)SHORT) op1f_log(3, TAPES_LOG, 4, "tapes: the disk mode's folder '%.150s' opens the tape of that name", chars_of(name));
    } else {
        char own[ROOM];
        int whole;
        name_copy(own, chars_of(name), MOST, &whole);
        STOCK_NAME_SHORT(out, name);
        if (made_there && taken(&labels, chars_of(out), -1)) {
            if (taken(&labels, own, -1)) {
                char fewer[ROOM];
                u32 at = name_copy(fewer, own, MOST - 2, &whole);
                fewer[at] = ' ';
                fewer[at + 1] = '2';
                fewer[at + 2] = 0;
                while (fewer[at + 1] < 'z' && taken(&labels, fewer, -1)) ++fewer[at + 1];       // one more than the eight places is free at the latest
                put_instead(out, fewer);
            } else put_instead(out, own);
            op1f_log(3, TAPES_LOG, 5, "tapes: a new folder takes the name '%.150s': another tape has the short one", chars_of(out));
        }
    }
    STOCK_LABELS_END(&labels);
}

// At the place 0x8fcbbcde: the name the tape of a folder gets when the folder is given a new one on the computer.
// `present` is the folder's own text, the name its tape has.
extern "C" void op1f_tape_new_name(FwText* out, FwText* name, const FwText* present) OP1F_NAMED("op1f_tape_new_name");
extern "C" void op1f_tape_new_name(FwText* out, FwText* name, const FwText* present) {
    char all[ROOM];
    int whole;
    name_copy(all, chars_of(name), MOST, &whole);
    FwLabels labels;
    STOCK_LABELS(&labels);
    int own = place_named(&labels, chars_of(present), -1);  // the first, as the firmware finds it for the folder
    STOCK_NAME_SHORT(out, name);
    if (taken(&labels, chars_of(out), own)) {
        if (whole && !taken(&labels, all, own)) {
            put_instead(out, all);
            op1f_log(3, TAPES_LOG, 6, "tapes: the new name '%.150s' is kept whole: another tape has the short one", all);
        } else {
            put_instead(out, chars_of(present));
            op1f_log(2, TAPES_LOG, 7, "tapes: '%.150s' keeps its name: the new one is another tape's, or too long", chars_of(out));
        }
    }
    STOCK_LABELS_END(&labels);
}
