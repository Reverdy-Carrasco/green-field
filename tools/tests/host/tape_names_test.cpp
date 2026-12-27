// Host test of the part that names the tapes of the disk mode's folders (module/build_b86_tape_names.cpp, as it is), over a
// model of the unit's eight places for tapes.
//
// The model is the firmware's way as far as our code meets it: the text objects of 28 bytes, their characters inside while
// the room is under 16, else in a block of the heap (every block is counted); the list of labels it copies out; the name's
// first 12 letters in lower case, the text handed in cut as well; the word that tells whether the folders are built; and
// what stands behind the two places. Behind 0x8fcbbe16: the tape of that label, else a new tape in the first free place,
// else no folder. Behind 0x8fcbbcde: the first place with the folder's name gets the new one, and the folder too. A delete
// goes to the first place that has the folder's name.
// Built with OP1F_BEFORE defined, both places run the firmware's own call. With OP1F_FIRST, a whole name is looked for in
// every case and a new one is the firmware's: the state in which two tapes could get one name. The checks of each mend fail.
// Built for a 32-bit target, once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/tape_names_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_tape_names.py runs it.
#define _CRT_SECURE_NO_WARNINGS
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>

struct Held { unsigned head; union { char inside[16]; char* block; } chars; unsigned length, room; };     // a text object, as the unit lays it out
static_assert(sizeof(Held) == 28, "a 32-bit target");

static std::vector<std::string> lines;
static int wrong;                                             // a block given back twice, or a text used that was not made
extern "C" void op1f_log(int, const char*, int, const char* format, ...) {
    char line[600];
    va_list a; va_start(a, format); vsnprintf(line, sizeof line, format, a); va_end(a);
    lines.push_back(line);
}

// ---------------------------------------------------------------- the texts
static std::set<char*> blocks;
static const char* chars_of(const void* text) { const Held* t = (const Held*)text; if (t->room >= 16 && !blocks.count(t->chars.block)) { ++wrong; return ""; } return t->room < 16 ? t->chars.inside : t->chars.block; }
static void model_make(void* out, const char* text) {
    Held* t = (Held*)out;
    memset(t, 0xa5, sizeof *t);                               // what the caller hands over is not zeroed
    t->length = (unsigned)strlen(text);
    t->room = t->length < 16 ? 15 : (t->length | 15);
    char* to = t->chars.inside;
    if (t->room >= 16) { to = (char*)malloc(t->room + 1); blocks.insert(to); t->chars.block = to; }
    memcpy(to, text, t->length + 1);
}
static void give_back(Held* t) { if (t->room >= 16) { if (!blocks.erase(t->chars.block)) ++wrong; else free(t->chars.block); } }

// ---------------------------------------------------------------- the unit's tapes
enum { PLACES = 8 };
static const char EMPTY[] = "(empty)";
static std::string labels[PLACES];
static int made;                                              // the new tapes since fresh()
static int place_of(const std::string& name) { for (int i = 0; i < PLACES; ++i) if (labels[i] == name) return i; return -1; }
static int model_known(const void* text) { return place_of(chars_of(text)) >= 0; }
static std::string shortened(const std::string& name) {
    std::string s;
    size_t at = 0;
    for (int letters = 0; letters < 12 && at < name.size(); ++letters) {
        unsigned char c = (unsigned char)name[at];
        size_t n = c < 0x80 ? 1 : (c & 0xe0) == 0xc0 ? 2 : (c & 0xf0) == 0xe0 ? 3 : (c & 0xf8) == 0xf0 ? 4 : 1;
        if (n == 1 && (c >= 0x80 || c < 0x20)) { s += '?'; ++at; continue; }
        for (size_t i = 0; i < n && at < name.size(); ++i, ++at) s += name[at] >= 'A' && name[at] <= 'Z' ? (char)(name[at] + 32) : name[at];
    }
    return s;
}
static void model_short(void* out, void* text) {
    std::string s = shortened(chars_of(text));
    give_back((Held*)text);
    model_make(text, s.c_str());
    model_make(out, s.c_str());
}
static void model_free(void* block) { if (!blocks.erase((char*)block)) ++wrong; else free(block); }

// The list of labels the firmware copies out: an entry of 32 bytes for each place.
struct Entry { Held name; unsigned selected; };
struct List { unsigned head; Entry* begin; Entry* end; Entry* room; };
static int lists;                                             // the lists not given back
static void model_labels(void* list) {
    List* l = (List*)list;
    memset(l, 0xa5, sizeof *l);
    l->begin = (Entry*)malloc(PLACES * sizeof(Entry));
    l->end = l->room = l->begin + PLACES;
    for (int i = 0; i < PLACES; ++i) { model_make(&l->begin[i].name, labels[i].c_str()); l->begin[i].selected = 0xa5a5a500u | (i == 0); }
    ++lists;
}
static void model_labels_end(void* list) {
    List* l = (List*)list;
    for (Entry* e = l->begin; e != l->end; ++e) give_back(&e->name);
    free(l->begin);
    --lists;
}
static unsigned folders;                                      // the disk mode's word: not 0 once its folders are built

#define STOCK_LABELS model_labels
#define STOCK_LABELS_END model_labels_end
#define STOCK_TEXT_MAKE model_make
#define STOCK_NAME_SHORT model_short
#define STOCK_FREE model_free
#define W_FOLDERS folders
#include "build_b86_tape_names.cpp"

#if defined(OP1F_BEFORE)
static void at_the_folder(Held* out, Held* name) { model_short(out, name); }
static void at_the_rename(Held* out, Held* name, const Held*) { model_short(out, name); }
#elif defined(OP1F_FIRST)
static void at_the_folder(Held* out, Held* name) { if (model_known(name)) model_make(out, chars_of(name)); else model_short(out, name); }
static void at_the_rename(Held* out, Held* name, const Held*) { model_short(out, name); }
#else
static void at_the_folder(Held* out, Held* name) { op1f_tape_folder_name((FwText*)out, (FwText*)name); }
static void at_the_rename(Held* out, Held* name, const Held* present) { op1f_tape_new_name((FwText*)out, (FwText*)name, (const FwText*)present); }
#endif

// The firmware's function around the first place: the folder of a name, its object holding the name it was found by; none when
// no tape has it and no place is free.
struct Folder { bool there; std::string holds; };
static Folder folder(const char* name) {
    Held whole, asked;
    model_make(&whole, name);
    at_the_folder(&asked, &whole);
    give_back(&whole);
    Folder f = { true, chars_of(&asked) };
    if (!model_known(&asked)) {
        int free_place = place_of(EMPTY);
        if (free_place < 0) f.there = false;
        else { labels[free_place] = f.holds; ++made; }
    }
    give_back(&asked);
    return f;
}
static int opens(const char* name) { Folder f = folder(name); return f.there ? place_of(f.holds) : -1; }
static void deleted(const Folder& f) { int at = place_of(f.holds); if (at >= 0) labels[at] = EMPTY; }                            // by the computer
static Folder computers(const char* name) { folders = 1; Folder f = folder(name); folders = 0; return f; }                          // made on the computer
static void renamed(Folder& f, const char* name) {                                                                                // around the second place
    Held given, asked, present;
    model_make(&given, name); model_make(&present, f.holds.c_str());
    folders = 1;
    at_the_rename(&asked, &given, &present);
    folders = 0;
    give_back(&given);
    int at = place_of(f.holds);
    f.holds = chars_of(&asked);
    if (at >= 0) labels[at] = f.holds; else ++wrong;                                                                              // the firmware stops there
    give_back(&asked); give_back(&present);
}
static void fresh(std::vector<const char*> names) {
    for (int i = 0; i < PLACES; ++i) labels[i] = i < (int)names.size() ? names[i] : EMPTY;
    made = 0;
    lines.clear();
}

static int failures, faults;
#define HOLD(x) do { if (!(x)) { ++faults; printf("  line %d: %s\n", __LINE__, #x); } } while (0)
static void done(const char* name) { printf("check %s: %s\n", faults ? "FAIL" : "ok", name); failures += faults != 0; faults = 0; }

int main() {
    static const char LONGEST[] = "the longest name the unit lets me ty";                                        // 36
    fresh({ "2026-257#01", "i go home fin" });
    HOLD(opens("i go home fin") == 1); HOLD(made == 0); HOLD(labels[2] == EMPTY);
    HOLD(opens("2026-257#01") == 0); HOLD(made == 0);
    done("a tape with a long name: its folder opens it, and no tape is made");

    fresh({ "i go home final", "i go home fi", "i go home fin" });
    HOLD(opens("i go home fin") == 2); HOLD(opens("i go home final") == 0); HOLD(opens("i go home fi") == 1); HOLD(made == 0);
    done("two tapes with the same first twelve letters, and one named by those twelve: each its own folder");

    fresh({ "tape1", "abcdefghijkl", "tape2" });
    HOLD(opens("tape1") == 0); HOLD(opens("abcdefghijkl") == 1); HOLD(opens("tape2") == 2); HOLD(made == 0);
    done("a name of twelve letters or fewer opens its own tape, as before");

    fresh({ "Draft", "draft" });
    HOLD(opens("Draft") == 0); HOLD(opens("draft") == 1); HOLD(made == 0);
    fresh({ "DRAFT" });
    HOLD(opens("DRAFT") == 0); HOLD(made == 0); HOLD(labels[1] == EMPTY);
    done("a short name with capitals, as a pack may give: its own tape too");

    fresh({ LONGEST, "123456789012345", "1234567890123456", "\xc3\xa5ngstr\xc3\xb6m \xc3\xa9t\xc3\xa9 la nuit" });       // 36 bytes; 15, inside the text; 16, in a block; letters of two bytes
    HOLD(strlen(LONGEST) == 36);
    for (int i = 0; i < 4; ++i) { std::string name = labels[i]; HOLD(opens(name.c_str()) == i); }
    HOLD(made == 0);
    done("thirty-six letters, fifteen and sixteen bytes, letters of two bytes: whole");

    fresh({ "one", "i go home fin", "three", "four", "five", "six", "seven", "eight" });
    HOLD(opens("i go home fin") == 1); HOLD(opens("eight") == 7);
    HOLD(!folder("a folder of the computer's").there); HOLD(made == 0);
    done("all eight places taken: the long name has its folder, and a folder of the computer's gets none");

    fresh({ "one" });
    HOLD(computers("From The Computer").holds == "from the com"); HOLD(made == 1); HOLD(labels[1] == "from the com");
    HOLD(opens("From The Computer") == 1); HOLD(opens("from the com") == 1); HOLD(made == 1);
    HOLD(computers("\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9").holds == "\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9 "); HOLD(made == 2);
    done("a folder made on the computer: its name shortened as before, one tape made, and found when the folders are built");

    fresh({ "one", "i go home fin" });
    { Folder f = folder("i go home fin"); deleted(f); HOLD(labels[0] == "one"); HOLD(labels[1] == EMPTY); HOLD(place_of("i go home fin") < 0);
      HOLD(computers("i go home fin").holds == "i go home fi"); HOLD(made == 1); }
    done("a long name's folder deleted on the computer: its own tape goes; the same name brought again is a new one's");

    fresh({ "i go home fin", "i go home final" });
    { Folder f = folder("i go home fin"); renamed(f, "A New Name For It"); HOLD(labels[0] == "a new name f"); HOLD(labels[1] == "i go home final"); HOLD(place_of(f.holds) == 0); HOLD(made == 0); }
    done("a long name's folder given a new name on the computer: its own tape gets it, shortened as before");

    fresh({ "", "one" });
    HOLD(opens("") == 0); HOLD(made == 0); HOLD(folder(EMPTY).holds == EMPTY); HOLD(made == 0);
    fresh({ "one" });
    HOLD(computers("").holds.empty()); HOLD(made == 1);
    done("no name at all, and the words of an empty place: as before");

    fresh({ LONGEST, "tape1" });
    opens("tape1"); HOLD(lines.empty());
    opens(LONGEST); HOLD(lines.size() == 1 && strstr(lines[0].c_str(), LONGEST));
    { std::string most; for (int i = 0; i < 36; ++i) most += "\xf0\x9f\x8e\xb9"; labels[2] = most; HOLD(opens(most.c_str()) == 2);       // 144 bytes
      HOLD(lines.size() == 2 && lines[1].size() + 36 < 260 && strstr(lines[1].c_str(), most.c_str())); }
    done("one line in the log for a long name, whole at its longest");

    // the owner's recording in place 0, and the empty tape an older base left in place 1
    fresh({ "i go home final", "i go home fi" });
    { Folder real = folder("i go home final"), twin = folder("i go home fi");
      renamed(real, "i go home final v2"); HOLD(labels[0] == "i go home final v2"); HOLD(labels[1] == "i go home fi"); HOLD(place_of(real.holds) == 0); HOLD(place_of(twin.holds) == 1);
      deleted(twin); HOLD(labels[0] == "i go home final v2"); HOLD(labels[1] == EMPTY); }
    done("a new name whose short form is an empty twin's: whole, and the twin's delete leaves the recording");

    fresh({ "i go home final", "i go home finch" });
    { Folder a = folder("i go home final"), b = folder("i go home finch");
      renamed(a, "i go home final mix"); renamed(b, "i go home finch mix");
      HOLD(labels[0] == "i go home fi"); HOLD(labels[1] == "i go home finch mix"); HOLD(place_of(a.holds) == 0); HOLD(place_of(b.holds) == 1);
      deleted(b); HOLD(labels[0] == "i go home fi"); HOLD(labels[1] == EMPTY); }
    done("two tapes given new names that begin alike: two names, and the second's delete leaves the first");

    fresh({ "i go home final", "i go home fi", "i go home final v2" });
    { Folder f = folder("i go home final"); lines.clear();
      renamed(f, "I Go Home Final V2"); HOLD(labels[0] == "i go home final"); HOLD(f.holds == "i go home final"); HOLD(lines.size() == 1 && strstr(lines[0].c_str(), "'i go home final' keeps its name"));
      renamed(f, "i go home final, the very last one 37"); HOLD(labels[0] == "i go home final"); HOLD(lines.size() == 2);                  // 37 letters
      renamed(f, "i go home final, the very last one "); HOLD(labels[0] == "i go home final, the very last one ");                       // 35
      HOLD(labels[1] == "i go home fi"); HOLD(labels[2] == "i go home final v2"); }
    fresh({ "tape1", "abcdefghijkl" });
    { Folder f = folder("tape1"); renamed(f, "ABCDEFGHIJKL"); HOLD(labels[0] == "tape1"); renamed(f, "abcdefghijkl"); HOLD(labels[0] == "tape1"); renamed(f, EMPTY); HOLD(labels[0] == "tape1"); }
    done("a new name another tape has, or over thirty-six letters: the tape keeps its own, and the log says so");

    fresh({ "i go home fi", "one" });
    { Folder f = folder("i go home fi"); renamed(f, "I go home finally"); HOLD(labels[0] == "i go home fi"); HOLD(f.holds == "i go home fi"); HOLD(lines.empty());
      renamed(f, "i go home fi"); HOLD(labels[0] == "i go home fi"); HOLD(lines.empty()); renamed(f, "two"); HOLD(labels[0] == "two"); HOLD(labels[1] == "one"); }
    done("a new name whose short form the tape has already: as before");

    fresh({ "twice", "twice", "one" });                      // two places with one name, as an older base could leave them: the folder is the first's
    { Folder f = folder("twice"); renamed(f, "twice"); HOLD(labels[0] == "twice"); renamed(f, "three"); HOLD(labels[0] == "three"); HOLD(labels[1] == "twice"); }
    done("two places with one name already: the first is the folder's");

    fresh({ "i go home final", "i go home fi" });
    { Folder f = computers("i go home final - copy"); HOLD(f.there); HOLD(place_of(f.holds) == 2); HOLD(labels[2] == "i go home final - copy"); HOLD(made == 1);
      deleted(f); HOLD(labels[0] == "i go home final"); HOLD(labels[1] == "i go home fi"); HOLD(labels[2] == EMPTY); }
    fresh({ "i go home final" });
    HOLD(computers("I go home final - copy").holds == "i go home fi"); HOLD(labels[0] == "i go home final"); HOLD(labels[1] == "i go home fi");
    { Folder a = folder("i go home final"); deleted(a); Folder b = folder("i go home fi"); renamed(b, "tape9"); HOLD(labels[1] == "tape9"); }
    done("a folder copied on the computer: a tape of its own, and none that is there is opened");

    fresh({ "i go home fi", "i go home final" });
    HOLD(computers("I Go Home Final").holds == "i go home final 2"); HOLD(computers("i go home final").holds == "i go home final 3"); HOLD(made == 2);
    HOLD(computers("tape1").holds == "tape1"); HOLD(computers("tape1").holds == "tape1 2"); HOLD(made == 4); HOLD(labels[0] == "i go home fi"); HOLD(labels[1] == "i go home final");
    fresh({ "the longest " , LONGEST });
    { std::string longer = std::string(LONGEST) + "pe, and more"; HOLD(computers(longer.c_str()).holds == "the longest name the unit lets me  2"); HOLD(made == 1); HOLD(place_of("the longest name the unit lets me  2") == 2); }
    fresh({ "a", "a 2", "a 3", "a 4", "a 5", "a 6", "a 7", "a 8" });
    HOLD(!computers("a").there); HOLD(made == 0); HOLD(labels[7] == "a 8");
    fresh({ "(empty) 2", "(empty) 3", "(empty) 4", "(empty) 5", "(empty) 6", "(empty) 7", "(empty) 8", "(empty) 9" });
    HOLD(!computers(EMPTY).there); HOLD(made == 0);
    done("a folder made with a name a tape has: a number behind it, and with no place free no folder");

    fresh({ "tape1", "abc?" });
    { Folder f = folder("tape1"); renamed(f, "abc\xff"); HOLD(labels[0] == "tape1"); renamed(f, "abc\x01"); HOLD(labels[0] == "tape1"); renamed(f, "\xc3\xa9T\xc3\xa9 \xc3\xa9T\xc3\xa9 \xc3\xa9T\xc3\xa9 \xc3\xa9T\xc3\xa9"); HOLD(labels[0] == "\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9 ");
      labels[1] = labels[0]; labels[0] = f.holds = "tape1"; renamed(f, "\xc3\xa9T\xc3\xa9 \xc3\xa9T\xc3\xa9 \xc3\xa9T\xc3\xa9 \xc3\xa9T\xc3\xa9"); HOLD(labels[0] == "\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9"); }
    done("new names with letters of two bytes, and a byte that is no letter's");

    HOLD(!wrong); HOLD(blocks.empty()); HOLD(!lists);
    done("every block of a text given back once");
    printf("tape names host test: %s\n", failures ? "FAILED" : "ok");
    return failures ? 1 : 0;
}
