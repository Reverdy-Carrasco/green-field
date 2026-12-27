// Host test of the manual reader's pure parts (module/build_b85_reader.cpp, base 85): a notes file held to every
// refusal of the PC's model (tools/unit_notes.py, `read`), the window of its layout drawn into a frame of the unit's
// form (480 columns of 256 pixels) as the model's `draw` draws it, the scroll mark, and the place (T1, T4, PG DN, PG UP,
// a turn). Built for a 32-bit target, once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/reader_test.cpp -o <out>.js && node <out>.js <jobs>
// or Visual Studio's compiler for x86. tools/tests/test_b85_reader.py runs it, with a file of jobs, one a line:
//   check <file.ofn>                  prints "verdict: <file>: read" or "verdict: <file>: refused: <why>"
//   draw <file.ofn> <top> <out.raw>   the frame shown at that place: 480 x 224 pixels, row by row, 16 bits each (LE)
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../../../module/build_b85_reader.cpp"

using namespace reader;

static int failed;
static void equal(const char* what, long got, long want) {
    printf("case: %s: %ld\n", what, got);
    if (got != want) { printf("FAILED: %s: got %ld, want %ld\n", what, got, want); ++failed; }
}

static unsigned char* load(const char* path, unsigned* size) {
    FILE* f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char* d = (unsigned char*)malloc(n > 0 ? (size_t)n : 1u);
    *size = (unsigned)fread(d, 1, (size_t)n, f);
    fclose(f);
    return d;
}

static void put32(unsigned char* p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }

// The place: a layout 1000 px tall with chapters at 0, 300, 900 (900 lies past the deepest place, 776).
static void places() {
    unsigned char d[256 + 3 * 32];
    memset(d, 0, sizeof d);
    d[18] = 3;
    put32(d + 256, 0); put32(d + 288, 300); put32(d + 320, 900);
    unsigned h = 1000;
    equal("the deepest place", deepest(h), 776);
    equal("a layout shorter than the window: the deepest is 0", deepest(100), 0);
    equal("T4 from the first screen: the first chapter", chapter_after(d, -1, h), 0);
    equal("T4 from 0: the second chapter", chapter_after(d, 0, h), 300);
    equal("T4 from 300: the third, held at the deepest", chapter_after(d, 300, h), 776);
    equal("T4 at the deepest: stays", chapter_after(d, 776, h), 776);
    equal("T1 from 776: the second chapter", chapter_before(d, 776, h), 300);
    equal("T1 from 450: the second chapter", chapter_before(d, 450, h), 300);
    equal("T1 from 300: the first chapter", chapter_before(d, 300, h), 0);
    equal("T1 from the first chapter's top: the first screen", chapter_before(d, 0, h), -1);
    equal("T1 from the first screen: the first screen", chapter_before(d, -1, h), -1);
    equal("PG DN from the first screen: the top", moved(-1, 190, h), 0);
    equal("PG DN from 0", moved(0, 190, h), 190);
    equal("PG DN past the end: the deepest", moved(700, 190, h), 776);
    equal("PG UP from 100: the top", moved(100, -190, h), 0);
    equal("PG UP from the top: the first screen", moved(0, -190, h), -1);
    equal("PG UP from the first screen: stays", moved(-1, -190, h), -1);
    equal("a turn of 3 steps", moved(0, 57, h), 57);
    equal("clamp below 0", clamp(-5, h), 0);
    unsigned a, n;
    thumb(0, h, &a, &n);
    equal("the thumb at the top: its first row", (long)a, 0);
    equal("the thumb: 224 * 224 / 1000 rows", (long)n, 50);
    thumb(776, h, &a, &n);
    equal("the thumb at the deepest: it ends at the bottom", (long)(a + n), 224);
    thumb(388, h, &a, &n);
    equal("the thumb half way", (long)a, 87);
    thumb(0, 200, &a, &n);
    equal("a short layout: the thumb is the whole track", (long)n, 224);
    for (unsigned v = 0; v < 1000; ++v)
        if (fifteenth(v) != v / 15) { equal("the fifteenths", (long)v, -1); break; }
    equal("the fifteenths: v * 1093 >> 14 is v / 15 up to 999", 1, 1);
}

static void put16(unsigned char* p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }

// A file of one chapter and `count` copies of the op `op` (its kind, n and body), a layout `height` tall; with one
// picture 240 x 2 when `picture` (a picture op names 0).
static unsigned char* hostile_file(const unsigned char* op, unsigned oplen, unsigned count, unsigned height, int picture, unsigned* size) {
    unsigned ops_at = 256 + 32, ops = oplen * count, table = ops_at + ops, pic = picture ? 12u + 8u + 2u * 6u : 0u;
    *size = table + pic;
    unsigned char* d = (unsigned char*)calloc(*size, 1);
    memcpy(d, "OFN1", 4); put16(d + 4, 1); put16(d + 6, OP1F_LETTERS_VERSION); put32(d + 8, *size);
    d[18] = 1; d[19] = picture ? 1 : 0; put32(d + 20, height); put32(d + 24, ops_at); put32(d + 28, ops); put32(d + 32, picture ? table : 0); d[36] = 0xff;
    for (unsigned i = 0; i < count; ++i) memcpy(d + ops_at + i * oplen, op, oplen);
    if (picture) {                                  // 240 x 2: each row one piece of 129 + one of 111, repeated pixels
        unsigned char* t = d + table;
        put16(t, 240); put16(t + 2, 2); put32(t + 4, table + 12); put32(t + 8, 8 + 12);
        unsigned char* p = t + 12;
        put32(p, 8); put32(p + 4, 14);
        p[8] = 255; put16(p + 9, 0x1234); p[11] = 237; put16(p + 12, 0x1234);
        p[14] = 255; put16(p + 15, 0x4321); p[17] = 237; put16(p + 18, 0x4321);
    }
    return d;
}
static const char* verdict_of(const unsigned char* op, unsigned oplen, unsigned height, int picture) {
    unsigned size;
    unsigned char* d = hostile_file(op, oplen, 1, height, picture, &size);
    const char* why = refused(d, size);
    free(d);
    return why;
}

// Ops out of measure refused, those at their measure read (the contract's section 4); the worst files of the base's
// review refused; the worst files in measure drawn inside the window.
static void measures() {
    // text: x 0, y 100, face 0, colour, "A"
    unsigned char text[12] = { 1, 10, 0,0, 100,0,0,0, 0, 0xff,0xff, 'A' };
    equal("a text at x 0 read", verdict_of(text, 12, 1000, 0) == 0, 1);
    put16(text + 2, 479); equal("a text at x 479: read", verdict_of(text, 12, 1000, 0) == 0, 1);
    put16(text + 2, 480); equal("a text at x 480: refused", verdict_of(text, 12, 1000, 0) != 0, 1);
    put16(text + 2, 0); put32(text + 4, 1000); equal("a text whose baseline is the height: refused", verdict_of(text, 12, 1000, 0) != 0, 1);
    put32(text + 4, 999); equal("a text whose baseline is above the height: read", verdict_of(text, 12, 1000, 0) == 0, 1);
    // rule: x0, x1, y, colour
    unsigned char rule[12] = { 2, 10, 0,0, 0xe0,1, 10,0,0,0, 0,0 };
    equal("a rule to 480 read", verdict_of(rule, 12, 1000, 0) == 0, 1);
    unsigned char rule2[12] = { 2, 10, 0,0, 0xe1,1, 10,0,0,0, 0,0 };
    equal("a rule to 481 refused", verdict_of(rule2, 12, 1000, 0) != 0, 1);
    put16(rule2 + 2, 5); put16(rule2 + 4, 5); equal("a rule of no length refused", verdict_of(rule2, 12, 1000, 0) != 0, 1);
    // bar: x, y0, y1, w, colour
    unsigned char bar[15] = { 3, 13, 0,0, 0,0,0,0, 0xe8,3,0,0, 32, 0xff,0xff };
    equal("a bar 32 wide read", verdict_of(bar, 15, 1000, 0) == 0, 1);
    bar[12] = 33; equal("a bar 33 wide refused", verdict_of(bar, 15, 1000, 0) != 0, 1);
    bar[12] = 32; put32(bar + 4, 10); put32(bar + 8, 4106); equal("a bar 4096 tall read", verdict_of(bar, 15, 1000, 0) == 0, 1);
    put32(bar + 8, 4107); equal("a bar 4097 tall refused", verdict_of(bar, 15, 1000, 0) != 0, 1);
    put32(bar + 4, 0); put32(bar + 8, 1000);
    {   // the ops a file holds: 32768 read, one more refused
        unsigned size;
        unsigned char r1[12] = { 2, 10, 0,0, 1,0, 10,0,0,0, 0,0 };
        unsigned char* d = hostile_file(r1, 12, 32768, 1000, 0, &size);
        equal("32768 ops read", refused(d, size) == 0, 1);
        free(d);
        d = hostile_file(r1, 12, 32769, 1000, 0, &size);
        equal("32769 ops refused", refused(d, size) != 0, 1);
        free(d);
    }
    bar[12] = 2; put32(bar + 8, 0); equal("a bar of no height refused", verdict_of(bar, 15, 1000, 0) != 0, 1);
    put32(bar + 8, 1000); put16(bar + 2, 480); equal("a bar at x 480 refused", verdict_of(bar, 15, 1000, 0) != 0, 1);
    // frame: x0, y0, x1, y1, r, colour
    unsigned char frame[17] = { 4, 15, 0,0, 0,0,0,0, 0xe0,1, 0,0x10,0,0, 16, 0xff,0xff };
    equal("a frame 480 wide, 4096 tall, radius 16: read", verdict_of(frame, 17, 5000, 0) == 0, 1);
    frame[14] = 17; equal("radius 17 refused", verdict_of(frame, 17, 5000, 0) != 0, 1);
    frame[14] = 3; put32(frame + 10, 4097); equal("4097 tall refused", verdict_of(frame, 17, 5000, 0) != 0, 1);
    put32(frame + 10, 100); put16(frame + 8, 481); equal("x1 481 refused", verdict_of(frame, 17, 5000, 0) != 0, 1);
    // dot: x, y, r, colour
    unsigned char dot[11] = { 5, 9, 100,0, 100,0,0,0, 16, 0xff,0xff };
    equal("a dot of radius 16 read", verdict_of(dot, 11, 1000, 0) == 0, 1);
    dot[8] = 17; equal("a dot of radius 17 refused", verdict_of(dot, 11, 1000, 0) != 0, 1);
    dot[8] = 4; put32(dot + 4, 1003); equal("a dot whose top is above the height: read", verdict_of(dot, 11, 1000, 0) == 0, 1);
    put32(dot + 4, 1004); equal("a dot whose top is the height: refused", verdict_of(dot, 11, 1000, 0) != 0, 1);
    // picture: x, y, index
    unsigned char pic[9] = { 6, 7, 240,0, 10,0,0,0, 0 };
    equal("a picture 240 wide at x 240 read", verdict_of(pic, 9, 1000, 1) == 0, 1);
    put16(pic + 2, 241); equal("at x 241 refused", verdict_of(pic, 9, 1000, 1) != 0, 1);
    // the layout's height
    put16(pic + 2, 0);
    equal("a layout of 262144 px read", verdict_of(pic, 9, 262144, 1) == 0, 1);
    equal("a layout of 262145 px refused", verdict_of(pic, 9, 262145, 1) != 0, 1);
    // a picture drawn by one op at most; the texts' codes, 131072 in all at most
    {
        unsigned size;
        unsigned char two[18];
        memcpy(two, pic, 9); memcpy(two + 9, pic, 9);
        unsigned char* d = hostile_file(two, 18, 1, 1000, 1, &size);
        equal("a picture drawn by a second op: refused", refused(d, size) != 0, 1);
        free(d);
        d = hostile_file(pic, 9, 32768, 1000, 1, &size);
        equal("the review's 32768 ops of one picture: refused", refused(d, size) != 0, 1);
        free(d);
        static unsigned char t200[2 + 9 + 200];
        t200[0] = 1; t200[1] = 9 + 200; t200[4] = 100; t200[9] = t200[10] = 0xff;
        for (unsigned i = 0; i < 200; ++i) t200[11 + i] = 'W';
        d = hostile_file(t200, sizeof t200, 655, 1000, 0, &size);                       // 131000 codes
        equal("texts of 131000 codes: read", refused(d, size) == 0, 1);
        free(d);
        d = hostile_file(t200, sizeof t200, 656, 1000, 0, &size);                       // 131200 codes
        equal("texts of 131200 codes: refused", refused(d, size) != 0, 1);
        free(d);
        unsigned char t72[2 + 9 + 72];
        memcpy(t72, t200, 11); t72[1] = 9 + 72; memset(t72 + 11, 'W', 72);
        static unsigned char exact[655 * sizeof t200 + sizeof t72];
        for (unsigned i = 0; i < 655; ++i) memcpy(exact + i * sizeof t200, t200, sizeof t200);
        memcpy(exact + 655 * sizeof t200, t72, sizeof t72);                              // 131072 codes exactly
        d = hostile_file(exact, sizeof exact, 1, 1000, 0, &size);
        equal("texts of 131072 codes exactly: read", refused(d, size) == 0, 1);
        free(d);
    }
    // the ochre press: handed to PACKS only when PACKS opens; a page left up a frame later closes
    equal("the door idle: back to PACKS", back_now(0), 1);
    equal("the door busy: the page closes itself", back_now(1), 0);
    equal("handed, still the top page a frame later: closed", left_up(1, 1), 1);
    equal("handed, PACKS took it: nothing", left_up(1, 0), 0);
    equal("not handed: nothing", left_up(0, 1), 0);
    // the review's worst files (its probe): refused now
    unsigned char wide_frames[17] = { 4, 15, 0,0, 0,0,0,0, 0xff,0xff, 0xe8,3,0,0, 0, 0xff,0xff };
    equal("the review's frames from x 0 to 65535: refused", verdict_of(wide_frames, 17, 100000, 0) != 0, 1);
    unsigned char great_dots[11] = { 5, 9, 100,0, 100,0,0,0, 255, 0xff,0xff };
    equal("the review's dots of radius 255: refused", verdict_of(great_dots, 11, 100000, 0) != 0, 1);
    unsigned char tall_bars[15] = { 3, 13, 0,0, 0,0,0,0, 0xff,0xff,0xff,0xff, 255, 0xff,0xff };
    equal("the review's bars of 255 px the whole height: refused", verdict_of(tall_bars, 15, 100000, 0) != 0, 1);
    // the worst in measure, drawn at a window over them: nothing written past the window
    static unsigned short win[WIDE * TALL + 64];
    const unsigned char* worst[5] = { frame, dot, bar, pic, text };
    unsigned lens[5] = { 17, 11, 15, 9, 12 };
    put32(frame + 10, 4096); frame[14] = 16; put16(frame + 8, 480); put32(dot + 4, 100); dot[8] = 16; dot[2] = 0xdf; dot[3] = 1;
    put16(bar + 2, 448); put32(bar + 8, 4096); bar[12] = 32; put16(pic + 2, 240); put16(text + 2, 470); put32(text + 4, 100);
    unsigned spoilt = 0;
    for (unsigned k = 0; k < 5; ++k) {
        unsigned size;
        unsigned char* d = hostile_file(worst[k], lens[k], k == 3 ? 1u : 500u, 262144, k == 3, &size);
        if (refused(d, size)) { ++spoilt; printf("worst %u refused: %s\n", k, refused(d, size)); }
        for (unsigned i = WIDE * TALL; i < WIDE * TALL + 64; ++i) win[i] = 0xbeef;
        draw_window(win, d, 0); draw_window(win, d, 50); draw_window(win, d, 262144 - 224);
        for (unsigned i = WIDE * TALL; i < WIDE * TALL + 64; ++i) spoilt += win[i] != 0xbeef;
        free(d);
    }
    equal("the worst ops in measure, at their edges: read and drawn inside the window", spoilt, 0);
    // the grey turn's line, at its greatest, in a guarded buffer
    static char room[64 + 40 + 64];
    memset(room, 0x5a, sizeof room);
    pin_line(room + 64, 40, "ABCDEFGHIJKLMNOP", 16, 16);
    spoilt = 0;
    for (unsigned i = 0; i < 64; ++i) spoilt += room[i] != 0x5a || room[64 + 40 + i] != 0x5a;
    equal("the pin line at its greatest: inside its buffer", spoilt, 0);
    equal("and whole", strcmp(room + 64, "ABCDEFGHIJKLMNOP - 16 OF 16 PINNED") == 0, 1);
    memset(room, 0x5a, sizeof room);
    pin_line(room + 64, 10, "ABCDEFGHIJKLMNOP", 16, 16);
    spoilt = 0;
    for (unsigned i = 64 + 10; i < sizeof room; ++i) spoilt += room[i] != 0x5a;
    equal("a room of 10: held to it", spoilt + (strlen(room + 64) != 9), 0);
    // a reading goes on only while no other page is asked for or up, no screen key came, and PACKS is up when it asked
    equal("nothing in the way: the reading goes on", reading_goes_on(0, 3, 3, 0, 0), 1);
    equal("the door's page asked for or up: dropped", reading_goes_on(1, 3, 3, 0, 0), 0);
    equal("a screen key since it began: dropped", reading_goes_on(0, 3, 4, 0, 0), 0);
    equal("asked from PACKS, PACKS left: dropped", reading_goes_on(0, 3, 3, 1, 0), 0);
    equal("asked from PACKS, PACKS up: goes on", reading_goes_on(0, 3, 3, 1, 1), 1);
}

int main(int argc, char** argv) {
    places();
    measures();
    static unsigned short window[WIDE * TALL];
    static unsigned short fb[WIDE * 256];
    if (argc > 1) {
        FILE* jobs = fopen(argv[1], "r");
        if (!jobs) { printf("FAILED: no jobs file\n"); return 1; }
        char line[2048];
        while (fgets(line, sizeof line, jobs)) {
            char* nl = strchr(line, '\n');
            if (nl) *nl = 0;
            char* tab1 = strchr(line, '\t');
            if (!tab1) continue;
            *tab1 = 0;
            char* path = tab1 + 1;
            char* tab2 = strchr(path, '\t');
            if (tab2) *tab2 = 0;
            unsigned size = 0;
            unsigned char* d = load(path, &size);
            if (!d) { printf("FAILED: %s does not open\n", path); ++failed; continue; }
            const char* why = refused(d, size);
            if (strcmp(line, "check") == 0) {
                if (why) printf("verdict: %s: refused: %s\n", path, why);
                else printf("verdict: %s: read\n", path);
            } else if (strcmp(line, "draw") == 0 && tab2) {
                char* tab3 = strchr(tab2 + 1, '\t');
                if (!tab3) continue;
                *tab3 = 0;
                unsigned top = (unsigned)strtoul(tab2 + 1, 0, 10);
                if (why) { printf("FAILED: %s is refused (%s), not drawn\n", path, why); ++failed; free(d); continue; }
                for (unsigned i = 0; i < WIDE * 256u; ++i) fb[i] = 0x1234;      // what the frame held: every visible pixel is drawn
                draw_window(window, d, top);
                show_window(fb, window, (int)top, load32(d + 20), 0x2104, 0xa514);
                FILE* out = fopen(tab3 + 1, "wb");
                for (unsigned y = 0; y < (unsigned)TALL; ++y)
                    for (unsigned x = 0; x < (unsigned)WIDE; ++x) {
                        unsigned short v = fb[((LAST_X - x) << 8) + y];
                        unsigned char b[2] = { (unsigned char)v, (unsigned char)(v >> 8) };
                        fwrite(b, 1, 2, out);
                    }
                fclose(out);
                printf("drawn: %s at %u\n", path, top);
            }
            free(d);
        }
        fclose(jobs);
    }
    if (failed) { printf("reader host test: %d FAILED\n", failed); return 1; }
    printf("reader host test: ok\n");
    return 0;
}
