// Host test of the manuals' shortcut, pins and state file (module/build_b85_state.cpp, base 85): the shortcut's
// detector fed with keys, turns and the base's frame clock under each setting; the file's text both ways (16 pins at
// most, a line not known dropped, a file out of form read as empty); the pins' order for the reader's grey turn.
// Built for a 32-bit target, once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/state_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_b85_state.py runs it.
#include <cstdio>
#include <cstring>

#include "../../../module/build_b85_state.cpp"

using namespace manuals;

static int failed;
static void same(const char* what, const char* got, const char* want) {
    printf("case: %s: %s\n", what, got);
    if (strcmp(got, want) != 0) { printf("FAILED: %s: got '%s', want '%s'\n", what, got, want); ++failed; }
}
static void equal(const char* what, long got, long want) {
    printf("case: %s: %ld\n", what, got);
    if (got != want) { printf("FAILED: %s: got %ld, want %ld\n", what, got, want); ++failed; }
}

enum { HELP = 0, T1 = 6, SHIFT = 38, COM = 44, BLUE = 0 };
// A run of events: `d` keys down (shift's own presses through the plain down), `u` up, `t` a turn; each with its ms.
struct Ev { char kind; unsigned key, ms; };
// What the run made: the count of FIRE, and of TAKE.
static void run(Detector* d, unsigned setting, const Ev* ev, unsigned n, unsigned blocked, unsigned* fires, unsigned* takes) {
    *fires = *takes = 0;
    for (unsigned i = 0; i < n; ++i) {
        unsigned what = ev[i].kind == 'd' ? (unsigned)OP1F_DOWN : ev[i].kind == 's' ? (unsigned)OP1F_DOWN_SHIFT : ev[i].kind == 'u' ? (unsigned)OP1F_UP : (unsigned)OP1F_TURN;
        unsigned r = detect(d, setting, what, ev[i].key, ev[i].ms, blocked);
        if (r & FIRE) ++*fires;
        if (r & TAKE) ++*takes;
    }
}
static void shortcut_case(const char* what, unsigned setting, const Ev* ev, unsigned n, unsigned blocked, unsigned fires, unsigned takes) {
    Detector d;
    memset(&d, 0, sizeof d);
    unsigned f, t;
    run(&d, setting, ev, n, blocked, &f, &t);
    char name[160];
    snprintf(name, sizeof name, "%s: fired", what); equal(name, f, fires);
    snprintf(name, sizeof name, "%s: taken", what); equal(name, t, takes);
}

int main() {
    // ---- the detector, SHIFT TWICE
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'d', SHIFT, 5200}, {'u', SHIFT, 5260} };
      shortcut_case("shift twice in 200 ms", SET_SHIFT_TWICE, e, 4, 0, 1, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'d', SHIFT, 5350} };
      shortcut_case("shift twice in 350 ms exactly", SET_SHIFT_TWICE, e, 3, 0, 1, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'d', SHIFT, 5351} };
      shortcut_case("shift twice in 351 ms: too slow", SET_SHIFT_TWICE, e, 3, 0, 0, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'d', SHIFT, 5600}, {'u', SHIFT, 5650}, {'d', SHIFT, 5800} };
      shortcut_case("too slow, then two in time from the second", SET_SHIFT_TWICE, e, 5, 0, 1, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'d', T1, 5100}, {'u', T1, 5150}, {'d', SHIFT, 5200} };
      shortcut_case("a key between", SET_SHIFT_TWICE, e, 5, 0, 0, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'s', T1, 5040}, {'u', T1, 5060}, {'u', SHIFT, 5080}, {'d', SHIFT, 5200} };
      shortcut_case("a key under shift between", SET_SHIFT_TWICE, e, 5, 0, 0, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'t', BLUE, 5100}, {'d', SHIFT, 5200} };
      shortcut_case("a turn between", SET_SHIFT_TWICE, e, 4, 0, 0, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'d', SHIFT, 5100} };
      shortcut_case("two downs with no up between", SET_SHIFT_TWICE, e, 2, 0, 0, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'d', SHIFT, 5200}, {'u', SHIFT, 5260}, {'d', SHIFT, 5400}, {'u', SHIFT, 5460}, {'d', SHIFT, 5560} };
      shortcut_case("four presses: twice", SET_SHIFT_TWICE, e, 7, 0, 2, 0); }
    { Ev e[] = { {'d', SHIFT, 2700}, {'u', SHIFT, 2780}, {'d', SHIFT, 2900} };
      shortcut_case("in the first three seconds", SET_SHIFT_TWICE, e, 3, 0, 0, 0); }
    { Ev e[] = { {'d', SHIFT, 2800}, {'u', SHIFT, 2900}, {'d', SHIFT, 3050} };
      shortcut_case("the first press inside the three seconds", SET_SHIFT_TWICE, e, 3, 0, 0, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'d', SHIFT, 5200} };
      shortcut_case("another unit's top page up", SET_SHIFT_TWICE, e, 3, 1, 0, 0); }
    { Ev e[] = { {'d', HELP, 5000}, {'d', COM, 5100}, {'u', COM, 5150}, {'u', HELP, 5200} };
      shortcut_case("help + com under SHIFT TWICE: nothing", SET_SHIFT_TWICE, e, 4, 0, 0, 0); }
    // ---- HELP + COM
    { Ev e[] = { {'d', HELP, 5000}, {'d', COM, 5100}, {'u', COM, 5150}, {'u', HELP, 5200} };
      shortcut_case("help + com", SET_HELP_COM, e, 4, 0, 1, 2); }
    { Ev e[] = { {'d', HELP, 5000}, {'d', COM, 5100}, {'u', HELP, 5120}, {'u', COM, 5150} };
      shortcut_case("help let go before com: com's up still taken", SET_HELP_COM, e, 4, 0, 1, 2); }
    { Ev e[] = { {'d', HELP, 5000}, {'u', HELP, 5050}, {'d', COM, 5100}, {'u', COM, 5150} };
      shortcut_case("com after help was let go", SET_HELP_COM, e, 4, 0, 0, 0); }
    { Ev e[] = { {'d', COM, 5100}, {'u', COM, 5150} };
      shortcut_case("com alone", SET_HELP_COM, e, 2, 0, 0, 0); }
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'d', SHIFT, 5200} };
      shortcut_case("shift twice under HELP + COM: nothing", SET_HELP_COM, e, 3, 0, 0, 0); }
    { Ev e[] = { {'d', HELP, 2000}, {'d', COM, 2100}, {'u', COM, 2150}, {'u', HELP, 2200} };
      shortcut_case("help + com in the first three seconds", SET_HELP_COM, e, 4, 0, 0, 0); }
    { Ev e[] = { {'d', HELP, 2500}, {'d', COM, 3100}, {'u', COM, 3150}, {'u', HELP, 3200} };
      shortcut_case("help held from inside the three seconds, com after", SET_HELP_COM, e, 4, 0, 1, 2); }
    { Ev e[] = { {'d', HELP, 5000}, {'d', COM, 5100}, {'u', COM, 5150} };
      shortcut_case("help + com with another unit's top page", SET_HELP_COM, e, 3, 1, 0, 0); }
    { Ev e[] = { {'d', HELP, 5000}, {'d', COM, 5100}, {'u', COM, 5150}, {'d', COM, 5300}, {'u', COM, 5350}, {'u', HELP, 5400} };
      shortcut_case("help held, com twice", SET_HELP_COM, e, 6, 0, 2, 4); }
    // ---- OFF
    { Ev e[] = { {'d', SHIFT, 5000}, {'u', SHIFT, 5080}, {'d', SHIFT, 5200}, {'d', HELP, 6000}, {'d', COM, 6100}, {'u', COM, 6150} };
      shortcut_case("OFF: neither", SET_OFF, e, 6, 0, 0, 0); }

    // ---- the file's text
    State st;
    static char out[2048];
    const char* f1 = "VERSION 1\nKEY 1\nLAST fx train 380\nPIN fx train 380\nPIN maestro -1\n";
    equal("a file in form", parse_state(f1, (unsigned)strlen(f1), &st), 1);
    equal("its key", st.key, 1);
    same("its last", st.last.name, "fx train"); equal("its last's place", st.last.place, 380);
    equal("its pins", st.pins, 2); same("the second pin", st.pin[1].name, "maestro"); equal("its place", st.pin[1].place, -1);
    unsigned n = write_state(&st, 0, out, sizeof out); out[n] = 0;
    same("written back the same", out, f1);
    const char* f2 = "VERSION 1\r\nKEY 2\r\nSOMETHING NEW 3\r\nPIN lfo 19\r\n\r\n";
    equal("a file with CR LF, a line not known and a blank one", parse_state(f2, (unsigned)strlen(f2), &st), 1);
    n = write_state(&st, 0, out, sizeof out); out[n] = 0;
    same("the line not known dropped", out, "VERSION 1\nKEY 2\nPIN lfo 19\n");
    const char* bad[] = { "", "VERSION 2\nKEY 0\n", "KEY 0\nVERSION 1\n", "VERSION 1\nKEY 3\n", "VERSION 1\nKEY x\n", "VERSION 1\nLAST fx train\n",
                          "VERSION 1\nLAST fx train 12a\n", "VERSION 1\nPIN abcdefghijklmnopq 3\n", "VERSION 1\nPIN  3\n", "VERSION 1\nLAST x 1073741825\n",
                          "VERSION 1\nLAST x 99999999999\n", "VERSION 1\nPIN x -2\n", "version 1\n" };
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; ++i) {
        char what[96];
        snprintf(what, sizeof what, "out of form %u read as empty", i);
        st.pins = 9; st.key = 2;
        unsigned ok = (unsigned)parse_state(bad[i], (unsigned)strlen(bad[i]), &st);
        equal(what, ok == 0 && st.pins == 0 && st.key == 0 && st.has_last == 0, 1);
    }
    { char z[] = "VERSION 1\nKEY 1\nPIN a\x01 3\n"; equal("a control byte: out of form", parse_state(z, (unsigned)strlen(z), &st), 0); }
    { static char big[1100]; memset(big, 'x', sizeof big); memcpy(big, "VERSION 1\n", 10);
      equal("over 1024 bytes: out of form", parse_state(big, sizeof big, &st), 0); }
    { const char* top = "VERSION 1\nLAST x 1073741824\n"; equal("the deepest place", parse_state(top, (unsigned)strlen(top), &st), 1); equal("read", st.last.place, 1073741824); }
    // 20 pins: 16 kept, a second pin of a name dropped
    {
        char many[1024]; unsigned at = 0;
        at += (unsigned)snprintf(many + at, sizeof many - at, "VERSION 1\nKEY 0\nPIN pack 0 5\n");
        for (unsigned i = 0; i < 20; ++i) at += (unsigned)snprintf(many + at, sizeof many - at, "PIN pack %u %u\n", i, i * 19);
        equal("twenty pins read", parse_state(many, at, &st), 1);
        equal("sixteen kept", st.pins, 16);
        same("the first", st.pin[0].name, "pack 0"); equal("its place, the first line's", st.pin[0].place, 5);
        same("the sixteenth", st.pin[15].name, "pack 15");
        n = write_state(&st, 0, out, sizeof out); out[n] = 0;
        unsigned lines = 0; for (unsigned i = 0; i < n; ++i) lines += out[i] == '\n';
        equal("written: 16 pins and two lines", lines, 18);
        equal("a seventeenth pin refused", pin_toggle(&st, "another", 0, 0, 1), -1);
        equal("a pin taken off", pin_toggle(&st, "pack 3", 0, 0, 1), 0);
        equal("fifteen", st.pins, 15);
        same("the order kept", st.pin[3].name, "pack 4");
        equal("pinned again: at the end", pin_toggle(&st, "PACK_3", 57, 0, 1), 1);
        same("the last", st.pin[15].name, "PACK_3");
    }
    // pins gone left out of the write
    {
        parse_state(f1, (unsigned)strlen(f1), &st);
        u8 keep[16] = { 0, 1 };
        n = write_state(&st, keep, out, sizeof out); out[n] = 0;
        same("a pin gone not written", out, "VERSION 1\nKEY 1\nLAST fx train 380\nPIN maestro -1\n");
        State empty; state_empty(&empty);
        n = write_state(&empty, 0, out, sizeof out); out[n] = 0;
        same("an empty state", out, "VERSION 1\nKEY 0\n");
    }

    // ---- the pins' order for the grey turn
    {
        const char* f = "VERSION 1\nPIN fx train 380\nPIN maestro -1\nPIN lfo 57\n";
        parse_state(f, (unsigned)strlen(f), &st);
        u8 ok[16] = { 1, 1, 1 };
        equal("from fx train, on", pin_step(&st, ok, "fx train", 1), 1);
        equal("from maestro, on", pin_step(&st, ok, "maestro", 1), 2);
        equal("from lfo, on: wraps", pin_step(&st, ok, "lfo", 1), 0);
        equal("from fx train, back: wraps", pin_step(&st, ok, "fx train", -1), 2);
        equal("from maestro, two on", pin_step(&st, ok, "MAESTRO", 2), 0);
        equal("from one not pinned: the first", pin_step(&st, ok, "8 tracks", -1), 0);
        unsigned there = 0;
        equal("maestro's rank", pin_rank(&st, ok, 1, &there), 2); equal("of", there, 3);
        ok[1] = 0;
        equal("maestro gone: passed over", pin_step(&st, ok, "fx train", 1), 2);
        equal("lfo's rank with maestro gone", pin_rank(&st, ok, 2, &there), 2); equal("of", there, 2);
        equal("from maestro gone: the first there", pin_step(&st, ok, "maestro", 1), 0);
        ok[0] = 0;
        equal("one there: from it, itself", pin_step(&st, ok, "lfo", 1), 2);
        ok[2] = 0;
        equal("none there", pin_step(&st, ok, "lfo", 1), -1);
        State none; state_empty(&none);
        equal("none pinned", pin_step(&none, ok, "lfo", 1), -1);
    }

    // ---- the screen keys: counted when the shortcut did not take them; one after a shortcut asked makes it do nothing
    {
        Keys k; memset((void*)&k, 0, sizeof k);
        key_seen(&k, 0, OP1F_DOWN, 2);                                  // synth
        key_seen(&k, 0, OP1F_DOWN_SHIFT, 44);                           // shift + COM
        key_seen(&k, 0, OP1F_DOWN, 6);                                  // T1: not a screen key
        key_seen(&k, 0, OP1F_UP, 2);                                    // an up: not counted
        equal("two screen keys counted", k.screen, 2);
        key_seen(&k, TAKE | FIRE, OP1F_DOWN, 44);                       // COM under help: the shortcut's own
        equal("COM taken by the shortcut: not a screen key", k.screen, 2);
        equal("a shortcut asked stands", shortcut_stands(&k, 0), 1);
        key_seen(&k, 0, OP1F_DOWN, 4);                                  // tape, before the frame work took it
        equal("a screen key after it: it does nothing", shortcut_stands(&k, 0), 0);
        key_seen(&k, FIRE, OP1F_DOWN, 38);
        equal("the next shortcut stands", shortcut_stands(&k, 1), 1);
        equal("taken already: nothing", shortcut_stands(&k, 2), 0);
    }
    // ---- when the file is written: never for scrolling alone
    {
        State s2; state_empty(&s2);
        Follow f; memset(&f, 0, sizeof f);
        unsigned writes = 0;
        writes += follow(&f, &s2, "fx train", -1, 0);
        equal("a manual opened becomes the last read: written", writes, 1);
        writes = 0;
        for (int p = 0; p < 2000; p += 19) writes += follow(&f, &s2, "fx train", p, 0);   // a long scroll, frame by frame
        equal("scrolling alone: never written", writes, 0);
        equal("its place followed in memory", s2.last.place, 1995);
        writes += follow(&f, &s2, 0, -1, 0);
        equal("the manual left with a new place: written once", writes, 1);
        writes += follow(&f, &s2, 0, -1, 0);
        equal("nothing shown: nothing more", writes, 1);
        writes = 0;
        writes += follow(&f, &s2, "fx train", 1995, 0);
        writes += follow(&f, &s2, 0, -1, 0);
        equal("opened again and left where it was: not written", writes, 0);
        writes += follow(&f, &s2, "fx train", 1995, 0);
        writes += follow(&f, &s2, "fx train", 2014, 0);
        f.moved = 0;                                                    // a pin's write meanwhile took the place (write_file)
        writes += follow(&f, &s2, 0, -1, 0);
        equal("left after a write took its place: not written again", writes, 0);
        writes += follow(&f, &s2, "fx train", 2014, 0);
        writes += follow(&f, &s2, "fx train", 2033, 0);
        writes += follow(&f, &s2, "maestro", -1, 0);                       // the grey turn: another manual
        equal("switched to another manual: the place left and the new last read, written", writes > 0, 1);
        same("the last read now", s2.last.name, "maestro");
        pin_toggle(&s2, "maestro", -1, 0, 1);
        writes = 0;
        for (int p = 0; p < 400; p += 19) writes += follow(&f, &s2, "maestro", p, 0);
        equal("a pinned manual scrolled: not written", writes, 0);
        equal("its pin's place followed", s2.pin[0].place, 399);
        writes += follow(&f, &s2, 0, -1, 0);
        equal("left: written", writes, 1);
    }
    // ---- pins never dropped because their pack is not found
    {
        const char* f3 = "VERSION 1\nKEY 0\nPIN fx train 380\nPIN maestro -1\nPIN lfo 57\n";
        parse_state(f3, (unsigned)strlen(f3), &st);
        u8 ok[16] = { 0, 0, 0 };                                        // PACKS reading its list again: names by files
        n = write_state(&st, 0, out, sizeof out); out[n] = 0;
        same("every pin written while none is found", out, f3);
        equal("none there to count", pins_there(&st, ok), 0);
        equal("the grey turn passes over them", pin_step(&st, ok, "lfo", 1), -1);
        ok[0] = ok[1] = ok[2] = 1;                                      // the list read: they are back
        equal("the grey turn finds them again", pin_step(&st, ok, "fx train", 1), 1);
        equal("three there", pins_there(&st, ok), 3);
        // sixteen pins, two of packs not there: a seventeenth takes the place of the oldest of those
        char many[1024]; unsigned at = 0;
        at += (unsigned)snprintf(many + at, sizeof many - at, "VERSION 1\n");
        for (unsigned i = 0; i < 16; ++i) at += (unsigned)snprintf(many + at, sizeof many - at, "PIN pack %u %u\n", i, i);
        parse_state(many, at, &st);
        u8 ok16[16];
        memset(ok16, 1, sizeof ok16);
        equal("sixteen, all there: a seventeenth refused", pin_toggle(&st, "new", 0, ok16, 1), -1);
        ok16[5] = 0; ok16[9] = 0;
        equal("two gone: a seventeenth pinned", pin_toggle(&st, "new", 7, ok16, 1), 1);
        equal("still sixteen", st.pins, 16);
        same("the oldest gone gave its place: pack 5 out", pin_of(&st, "pack 5") < 0 ? "out" : "in", "out");
        same("pack 9 kept", pin_of(&st, "pack 9") >= 0 ? "in" : "out", "in");
        same("the new one last", st.pin[15].name, "new");
        equal("its look moved with it", ok16[15], 1);
        equal("pack 9's look moved with it", ok16[8], 0);
    }

    // ---- a seventeenth pin waits for a whole list; the switch-off notice; a failed write tried again
    {
        char many[1024]; unsigned at = 0;
        at += (unsigned)snprintf(many + at, sizeof many - at, "VERSION 1\n");
        for (unsigned i = 0; i < 16; ++i) at += (unsigned)snprintf(many + at, sizeof many - at, "PIN pack %u %u\n", i, i);
        parse_state(many, at, &st);
        u8 ok16[16];
        memset(ok16, 0, sizeof ok16);                                    // a list read again: every pack by its file
        equal("sixteen, the list still read: a seventeenth waits", pin_toggle(&st, "new", 0, ok16, 0), OP1F_MANUALS_LIST_READING);
        equal("nothing given up", st.pins == 16 && pin_of(&st, "pack 0") == 0 && pin_of(&st, "new") < 0, 1);
        equal("a pin taken off while it is read: done", pin_toggle(&st, "pack 15", 0, ok16, 0), 0);
        equal("fifteen: a new pin while it is read, done", pin_toggle(&st, "pack 15", 15, ok16, 0), 1);
        equal("the list whole: the oldest gone gives its place", pin_toggle(&st, "new", 0, ok16, 1), 1);
        equal("pack 0 out", pin_of(&st, "pack 0") < 0, 1);
        // the switch-off notice
        State s3; state_empty(&s3);
        Follow f; memset(&f, 0, sizeof f);
        unsigned w = follow(&f, &s3, "lfo", -1, 0);
        w = 0;
        for (int p = 0; p < 300; p += 19) w += follow(&f, &s3, "lfo", p, 0);
        equal("scrolled: nothing written", w, 0);
        w += follow(&f, &s3, "lfo", 285, 1);
        equal("the switch-off notice comes up with a place not written: written once", w, 1);
        w += follow(&f, &s3, "lfo", 285, 1);
        f.moved = 0;
        w += follow(&f, &s3, "lfo", 285, 1);
        equal("the notice stays: not again", w, 1);
        w += follow(&f, &s3, "lfo", 285, 0);
        w += follow(&f, &s3, "lfo", 285, 1);
        equal("the notice again, the place written already: nothing", w, 1);
        // the retries: a write failed is tried again 2 s later, three times at most
        equal("nothing to write", write_due(0, 0, 0, 100), 0);
        equal("a change: written at once", write_due(1, 0, 0, 100), 1);
        equal("failed once: not before 2 s", write_due(1, 1, 100, 2099), 0);
        equal("failed once: again at 2 s", write_due(1, 1, 100, 2100), 1);
        equal("failed three times: a third try again", write_due(1, 3, 100, 2100), 1);
        equal("failed four times (three tries again): given up", write_due(1, 4, 100, 9000), 0);
    }

    if (failed) { printf("state host test: %d FAILED\n", failed); return 1; }
    printf("state host test: ok\n");
    return 0;
}
