// Host test of the PACKS page's pure parts (module/build_b85_packs.cpp, base 85): which files are listed, a pack file's
// header, the sort by name, the ochre knob's letter jump, a notes file's head and its refusals (the contract of piece 83,
// section 3), the description wrapped at whole words, the size in words. Built for a 32-bit target, once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/packs_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_b85_packs.py runs it.
#include <cstdio>
#include <cstring>
#include <string>

#include "../../../module/build_b85_packs.cpp"

static int failed;
static void same(const char* what, const char* got, const char* want) {
    printf("case: %s: %s\n", what, got);
    if (strcmp(got, want) != 0) { printf("FAILED: %s: got '%s', want '%s'\n", what, got, want); ++failed; }
}
static void equal(const char* what, unsigned got, unsigned want) {
    printf("case: %s: %u\n", what, got);
    if (got != want) { printf("FAILED: %s: got %u, want %u\n", what, got, want); ++failed; }
}
static void put32(unsigned char* p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static void put16(unsigned char* p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }

// A notes file's head: facts alone, or with a manual of `chapters` chapters and `ops` bytes of ops.
static unsigned char head[256];
static unsigned make_notes(unsigned chapters, unsigned ops, const char* description) {
    memset(head, 0, sizeof head);
    memcpy(head, "OFN1", 4);
    put16(head + 4, 1);
    unsigned at = 256 + 32 * chapters, size = at + ops;
    put32(head + 8, size);
    put16(head + 16, 33);
    head[18] = (unsigned char)chapters;
    put32(head + 20, chapters ? 2000 : 0);
    put32(head + 24, ops ? at : 0);
    put32(head + 28, ops);
    head[36] = 0xff;
    strcpy((char*)head + 64, "faust");
    strcpy((char*)head + 96, "effect");
    strncpy((char*)head + 112, description, 144);
    return size;
}

int main() {
    char t[64];
    char name[20];
    // the files listed
    equal("fx train.pack listed", (unsigned)pack_file("fx train.pack", name), 1); same("its name less .pack", name, "fx train");
    equal("base.pack left out", (unsigned)pack_file("base.pack", name), 0);
    equal("BASE.PACK left out", (unsigned)pack_file("BASE.PACK", name), 0);
    equal("bases.pack listed", (unsigned)pack_file("bases.pack", name), 1);
    equal("a hidden file left out", (unsigned)pack_file(".x.pack", name), 0);
    equal("another kind left out", (unsigned)pack_file("notes.txt", name), 0);
    equal(".pack alone left out", (unsigned)pack_file(".pack", name), 0);
    equal("LFO.PACK listed", (unsigned)pack_file("LFO.PACK", name), 1);
    // a pack file's header
    unsigned char h[96];
    memset(h, 0, sizeof h);
    put32(h, 0x4631504fu); put32(h + 4, 0x4b434150u); put32(h + 8, 3); put32(h + 12, 96); put32(h + 72, 33);
    memcpy(h + 40, "fx train", 8);
    unsigned version = 0;
    equal("a header read", (unsigned)pack_header(h, 96, name, &version), 1); same("its name", name, "fx train"); equal("its version", version, 33);
    equal("a header cut short", (unsigned)pack_header(h, 95, name, &version), 0);
    put32(h + 8, 2);
    equal("a header of format 2", (unsigned)pack_header(h, 96, name, &version), 0);
    put32(h + 8, 3); memcpy(h + 40, "abcdefghijklmnopq", 16);
    equal("a name of sixteen", (unsigned)pack_header(h, 96, name, &version), 1); same("cut at sixteen", name, "abcdefghijklmnop");
    // names
    equal("same name, case and underscore", (unsigned)same_name("FX_TRAIN", "fx train"), 1);
    equal("not the same name", (unsigned)same_name("fx train", "fx trains"), 0);
    equal("8 tracks before fx train", (unsigned)name_before("8 tracks", "fx train"), 1);
    equal("Lfo before maestro", (unsigned)name_before("Lfo", "maestro"), 1);
    equal("maestro not before LFO", (unsigned)name_before("maestro", "LFO"), 0);
    // the sort and the letter jump
    static const char* const NAMES[8] = { "lfo", "fx train", "Felt", "maestro", "fugue", "lanes", "8 tracks", "footage" };
    for (unsigned i = 0; i < 8; ++i) { memset(&entry[i], 0, sizeof entry[i]); strcpy(entry[i].name, NAMES[i]); }
    sort_entries(entry, 8, order);
    t[0] = 0;
    for (unsigned i = 0; i < 8; ++i) { strcat(t, entry[order[i]].name); strcat(t, i < 7 ? "," : ""); }
    same("sorted by name", t, "8 tracks,Felt,footage,fugue,fx train,lanes,lfo,maestro");
    equal("jump from 8 to f", letter_jump(entry, order, 8, 0, 1), 1);
    equal("jump from felt to l", letter_jump(entry, order, 8, 1, 1), 5);
    equal("jump from fugue to l", letter_jump(entry, order, 8, 3, 1), 5);
    equal("two jumps from 8", letter_jump(entry, order, 8, 0, 2), 5);
    equal("jump past the end holds", letter_jump(entry, order, 8, 7, 1), 7);
    equal("back from lfo to f", letter_jump(entry, order, 8, 6, -1), 1);
    equal("back from felt to 8", letter_jump(entry, order, 8, 1, -1), 0);
    equal("back from the first holds", letter_jump(entry, order, 8, 0, -1), 0);
    equal("back from maestro to l", letter_jump(entry, order, 8, 7, -1), 5);
    // the notes file's head
    Notes n;
    unsigned size = make_notes(13, 4000, "A chain of effects on every sound and on the master, with its presets kept as files.");
    equal("notes with a manual read", (unsigned)notes_parse(head, 256, size, &n), 1);
    equal("its manual", n.manual, 1); equal("its chapters", n.chapters, 13); equal("its pack version", n.pack_version, 33);
    same("its author", n.author, "faust"); same("its kind", n.kind, "effect");
    size = make_notes(0, 0, "Four loopers.");
    equal("notes with facts alone read", (unsigned)notes_parse(head, 256, size, &n), 1);
    equal("no manual", n.manual, 0);
    same("the description", n.description, "Four loopers.");
    equal("a file of another size refused", (unsigned)notes_parse(head, 256, size + 1, &n), 0);
    head[4] = 2;
    equal("another format's version refused", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(0, 0, "x"); head[0] = 'X';
    equal("another magic refused", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(2, 100, "x"); put32(head + 8, 2000000);
    equal("over a megabyte refused", (unsigned)notes_parse(head, 256, 2000000, &n), 0);
    size = make_notes(2, 100, "x"); put32(head + 28, 200);
    equal("ops past the end refused", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(2, 100, "x"); head[18] = 26;
    equal("26 chapters refused", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(2, 100, "x"); put32(head + 24, 256);
    equal("ops over the chapters refused", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(0, 0, "x"); head[19] = 1; put32(head + 32, 256);
    equal("a picture table past the end refused", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(0, 0, "x");
    equal("a head read short refused", (unsigned)notes_parse(head, 255, size, &n), 0);
    size = make_notes(0, 0, "x"); memset(head + 112, 'a', 144);
    equal("a description with no zero refused, as the model does", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(0, 0, "x"); memset(head + 64, 'a', 32);
    equal("an author with no zero refused", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(0, 0, "x"); memset(head + 96, 'a', 16);
    equal("a kind with no zero refused", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(0, 0, "x"); memset(head + 112, 'a', 143);
    equal("a description of 143 and its zero, read", (unsigned)notes_parse(head, 256, size, &n), 1);
    equal("all of it", (unsigned)strlen(n.description), 143);
    size = make_notes(2, 100, "x"); put32(head + 20, 262145);
    equal("a layout taller than 262144 px refused", (unsigned)notes_parse(head, 256, size, &n), 0);
    size = make_notes(2, 100, "x"); put32(head + 20, 262144);
    equal("a layout of 262144 px read", (unsigned)notes_parse(head, 256, size, &n), 1);
    {   // the line VERSION n - KIND - BY AUTHOR at its greatest, in a buffer guarded on both sides
        static const unsigned GUARD = 64;
        static unsigned char room[GUARD + INFO_ROOM + GUARD];
        // the greatest a file in form gives: a kind of 15, an author of 31, the largest version
        size = make_notes(0, 0, "x"); memset(head + 64, 'w', 31); head[95] = 0; memset(head + 96, 'k', 15); head[111] = 0;
        equal("the greatest facts read", (unsigned)notes_parse(head, 256, size, &n), 1);
        memset(room, 0xab, sizeof room);
        unsigned len = info_line((char*)room + GUARD, INFO_ROOM, 1, 0xffffffffu, n.kind, n.author);
        unsigned spoilt = 0;
        for (unsigned i = 0; i < GUARD; ++i) spoilt += room[i] != 0xab || room[GUARD + INFO_ROOM + i] != 0xab;
        equal("the greatest line: nothing written past its buffer", spoilt, 0);
        equal("the greatest line: cut at 48 characters", len, 48); equal("and ended there", (unsigned)strlen((char*)room + GUARD), 48);
        same("its start", std::string((char*)room + GUARD, 30).c_str(), "VERSION 4294967295 - KKKKKKKKK");
        // fields of their whole rooms (no zero inside), handed whole: still inside the buffer
        char kind[KIND + 1], author[AUTHOR + 1];
        memset(kind, 'k', KIND); kind[KIND] = 0; memset(author, 'w', AUTHOR); author[AUTHOR] = 0;
        memset(room, 0xab, sizeof room);
        info_line((char*)room + GUARD, INFO_ROOM, 1, 0xffffffffu, kind, author);
        spoilt = 0;
        for (unsigned i = 0; i < GUARD; ++i) spoilt += room[i] != 0xab || room[GUARD + INFO_ROOM + i] != 0xab;
        equal("fields of their whole rooms: nothing written past the buffer", spoilt, 0);
        // a buffer smaller than the line: held to it
        memset(room, 0xab, sizeof room);
        len = info_line((char*)room + GUARD, 12, 1, 0xffffffffu, kind, author);
        spoilt = 0;
        for (unsigned i = GUARD + 12; i < sizeof room; ++i) spoilt += room[i] != 0xab;
        equal("a room of 12: 11 characters and nothing past", spoilt + (len != 11), 0);
        len = info_line((char*)room + GUARD, INFO_ROOM, 0, 0, 0, 0);
        equal("no facts: an empty line", len, 0);
        info_line((char*)room + GUARD, INFO_ROOM, 1, 33, "effect", "faust");
        same("a plain line", (char*)room + GUARD, "VERSION 33 - EFFECT - BY FAUST");
    }
    // the page never opens over the door's: asked while the door's word stands, it gives up; after the door's own decline
    // it opens at once
    equal("asked, nothing up: opens", (unsigned)may_open(1, 0), 1);
    equal("asked while the door's page is asked for or up: gives up", (unsigned)may_open(1, 1), 0);
    equal("back after the door declined, its word still set: opens", (unsigned)may_open(OPEN_AFTER_DOOR, 1), 1);
    equal("not asked: nothing", (unsigned)may_open(0, 0), 0);
    // a blue press while the door is busy: said, as a refused removal
    same("the blue press while the door is busy", manual_words(1), "BUSY WITH THE INSTALL PAGE: TRY AGAIN");
    equal("the door idle: the manual opens", manual_words(0) == 0, 1);
    same("a seventeenth pin while the list is read", LIST_READING, "THE LIST IS STILL READING");
    // the description wrapped
    char lines[7][LINE_MOST + 1];
    unsigned k = wrap("A chain of effects on every sound and on the master, with its presets kept as files.", lines, 7);
    equal("fx train's lines", k, 4);
    same("line 1", lines[0], "a chain of effects on every");
    same("line 2", lines[1], "sound and on the master,");
    same("line 3", lines[2], "with its presets kept as");
    same("line 4", lines[3], "files.");
    k = wrap("abcdefghijklmnopqrstuvwxyzabcdefgh ij", lines, 7);
    equal("a long word cut", k, 2); same("its first part", lines[0], "abcdefghijklmnopqrstuvw"); same("its rest", lines[1], "xyzabcdefgh ij");
    k = wrap("exactly twenty eight letters on the next", lines, 7);
    same("a word past the edge goes on the next line", lines[0], "exactly twenty eight"); same("the next line", lines[1], "letters on the next");
    // maestro's: the word melody lost its last letter when lines were cut by characters
    k = wrap("Chords from one key, with the next chords or a melody on the right half of the keyboard.", lines, 7);
    equal("maestro's lines", k, 4);
    same("maestro 1", lines[0], "chords from one key, with");
    same("maestro 2", lines[1], "the next chords or a");
    same("maestro 3", lines[2], "melody on the right half");
    same("maestro 4", lines[3], "of the keyboard.");
    {   // every line of a long text fits the place, and breaks only between words
        const char* text = "MMMM WWWW mmmm wwww iiii llll Wide words: MAXIMUM WOMBAT MEMORY; narrow ones: il il il il il il il il il il il il il.";
        k = wrap(text, lines, 7);
        unsigned bad = 0, at = 0;
        for (unsigned i = 0; i < k; ++i) {
            unsigned w = 0, len = (unsigned)strlen(lines[i]);
            for (unsigned j = 0; j < len; ++j) w += advance_of(lines[i][j]);
            if (!fits(w) || len > LINE_MOST) ++bad;
            while (text[at] == ' ') ++at;
            if (i > 0 && text[at - 1] != ' ') ++bad;               // a line starts after a space
            at += len;
            if (text[at] && text[at] != ' ') ++bad;                // and ends before one or at the end
        }
        equal("wide and narrow lines fit and break between words", bad, 0);
    }
    {   // a description of 140 characters, the wide letters of 8 tracks' and maestro's words, takes at most 6 lines
        const char* text = "Eight tape tracks instead of four, on the tape and in the mixer, with chords from one key and a melody on the right half of the keyboard, s.";
        equal("140 characters", (unsigned)strlen(text), 140);
        k = wrap(text, lines, 7);
        equal("140 characters in at most 6 lines", k <= 6, 1);
    }
    equal("a wide line measured past the place", fits(29 * 13), 0);
    equal("a line at the edge fits", fits(208), 1);
    k = wrap("one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen twenty", lines, 3);
    equal("held to the lines asked", k, 3);
    k = wrap("", lines, 7); equal("nothing", k, 0);
    k = wrap("a \x86 b \x8a" "c\x8b", lines, 7); same("the codes folded", lines[0], "a - b \"c\"");
    // the marks: a red press puts one on and takes it off; a new listing keeps those whose files are still there
    for (unsigned i = 0; i < 8; ++i) { snprintf(entry[i].file, sizeof entry[i].file, "%s.pack", NAMES[i]); entry[i].marked = 0; }
    s.count = 8;
    packs_mark(4);                                                   // fx train, the fifth by name
    equal("a red press marks", entry[order[4]].marked, 1); equal("one marked", marks_count(entry, 8), 1);
    packs_mark(4);
    equal("a second takes it off", entry[order[4]].marked, 0); equal("none marked", marks_count(entry, 8), 0);
    packs_mark(4); packs_mark(7); packs_mark(0);                     // fx train, maestro, 8 tracks
    equal("three marked", marks_count(entry, 8), 3);
    packs_mark(99);
    equal("a press past the list does nothing", marks_count(entry, 8), 3);
    unsigned kept = marks_save(entry, 8, kept_marks);
    equal("three kept", kept, 3);
    static const char* const AGAIN[6] = { "maestro.pack", "lanes.pack", "fx train.pack", "new.pack", "lfo.pack", "Felt.pack" };
    for (unsigned i = 0; i < 6; ++i) { memset(&entry[i], 0, sizeof entry[i]); strcpy(entry[i].file, AGAIN[i]); entry[i].marked = 1; }
    marks_restore(entry, 6, kept_marks, kept);
    t[0] = 0;
    for (unsigned i = 0; i < 6; ++i) if (entry[i].marked) { strcat(t, entry[i].file); strcat(t, ";"); }
    same("the marks kept over a new listing by name", t, "maestro.pack;fx train.pack;");
    equal("two marked now", marks_count(entry, 6), 2);
    memset(entry, 0, sizeof entry); s.count = 0;
    // the door's answers in words
    equal("taken: no words", ask_words(0) == 0, 1);
    same("busy", ask_words(1), "BUSY WITH THE INSTALL PAGE: TRY AGAIN");
    same("the disk mode", ask_words(2), "NOT WHILE THE DISK MODE IS OPEN");
    same("the tape", ask_words(7), "STOP THE TAPE FIRST");
    equal("switching off: no words", ask_words(8) == 0, 1);
    same("switch off and on", ask_words(9), "SWITCH THE UNIT OFF AND ON FIRST");
    static const int REST[7] = { 3, 4, 5, 6, 10, 11, 12 };
    for (unsigned i = 0; i < 7; ++i) { snprintf(t, sizeof t, "answer %d", REST[i]); same(t, ask_words(REST[i]), "CANNOT REMOVE NOW"); }
    // not running: what the header alone tells
    memset(h, 0, sizeof h);
    put32(h, 0x4631504fu); put32(h + 4, 0x4b434150u); put32(h + 8, 3); put32(h + 12, 96); put32(h + 16, 0x1aeb34d1u);
    put32(h + 24, 1000); put32(h + 64, 200); put32(h + 68, 4); memcpy(h + 40, "fx train", 8);
    equal("a header the loader takes", header_why(h, 96, 1300), 0);
    equal("its size not its header's", header_why(h, 96, 1301), 3);
    equal("a file shorter than a header", header_why(h, 40, 40), 1);
    equal("a header not read", header_why(h, -1, 1300), (unsigned)WHY_UNREAD);
    put32(h + 16, 0x12345678u);
    equal("another firmware's", header_why(h, 96, 1300), 2);
    put32(h + 16, 0x1aeb34d1u); put32(h + 8, 2);
    equal("format 2", header_why(h, 96, 1300), 1);
    put32(h + 8, 3); memset(h + 40, 0, 16); memcpy(h + 40, "BASE", 4);
    equal("the name base on another file", header_why(h, 96, 1300), 5);
    why_text(t, 2); same("its banner", t, "NOT RUNNING: ANOTHER FIRMWARE'S FILE");
    why_text(t, 5); same("the base's name", t, "NOT RUNNING: THE PACK NAME BASE ON ANOTHER FILE");
    why_text(t, WHY_UNREAD); same("no words for it", t, "NOT RUNNING");
    off_words(t, 2); same("a pack left out, PERFS's words", t, "OFF: TOO MANY SOUND PACKS");
    off_words(t, 5); same("a part switched off", t, "OFF: ONE CALL TOOK TOO LONG");
    // the size
    size_text(t, 491289); same("491 KB", t, "491 KB");
    size_text(t, 12000); same("12 KB", t, "12 KB");
    size_text(t, 499); same("0 KB", t, "0 KB");
    size_text(t, 1234567); same("1.2 MB", t, "1.2 MB");
    // the notes path
    notes_path_of("fx train", t, sizeof t); same("the notes path", t, "user/pf/manuals/fx train.ofn");
    equal("a name with a slash makes none", (unsigned)notes_path_of("a/b", t, sizeof t), 0);
    equal("too small a room makes none", (unsigned)notes_path_of("fx train", t, 20), 0);
    // the keys
    equal("synth closes", (unsigned)key_route(OP1F_DOWN, 2), (unsigned)KEY_CLOSES);
    equal("com closes", (unsigned)key_route(OP1F_DOWN_SHIFT, 44), (unsigned)KEY_CLOSES);
    equal("shift passes", (unsigned)key_route(OP1F_DOWN, 38), (unsigned)KEY_PASSES);
    equal("t4 taken", (unsigned)key_route(OP1F_DOWN, 9), (unsigned)KEY_TAKEN);
    Counts c; memset((void*)&c, 0, sizeof c);
    count_key(&c, OP1F_DOWN, 56, 0); count_key(&c, OP1F_DOWN, 57, 0); count_key(&c, OP1F_DOWN, 9, 0); count_key(&c, OP1F_TURN, 1, 4096);
    equal("grey click counted", c.grey_click, 1); equal("red click counted", c.red_click, 1); equal("t4 counted", c.t4, 1); equal("ochre turned", c.ochre, 4096);
    if (failed) { printf("packs host test: %d FAILED\n", failed); return 1; }
    printf("packs host test: ok\n");
    return 0;
}
