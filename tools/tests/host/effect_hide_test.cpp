// Host test of the base's effects hidden (module/build_b60_effect_hide.cpp, base 60): the join's answers and lines, the
// list marked to be made again at a join and at op1f_effect_hide_changed (and not before any join), the place's answer
// for rows of the effect list and of other lists, the unit's effects by name in both string forms (the text in place
// and behind a pointer), a pack's effect and the vocoder never hidden, several functions together, the guard that
// keeps the list from being empty, fazer while locked, and op1f_effect_shown. Built for a 32-bit target (the card
// header holds four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/effect_hide_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_effect_hide.py runs it. VERBOSE=1 prints the base's lines.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

typedef unsigned int u32;
static int lines, masks_open;
static char last_line[300];
static bool verbose = getenv("VERBOSE") != 0;
extern "C" void op1f_log(int level, const char*, int, const char* format, ...) {
    ++lines;
    va_list a; va_start(a, format); vsnprintf(last_line, sizeof last_line, format, a); va_end(a);
    if (verbose) fprintf(stderr, "[%d] %s\n", level, last_line);
}
extern "C" unsigned op1f_mask() { ++masks_open; return 0x55u; }
extern "C" void op1f_unmask(unsigned was) { if (was == 0x55u) --masks_open; }

extern "C" volatile unsigned char mock_fazer_unlocked;
volatile unsigned char mock_fazer_unlocked;
static int stale_calls;
extern "C" void mock_effects_stale() { ++stale_calls; }
extern "C" u32 mock_effect_list;
u32 mock_effect_list;
extern "C" volatile unsigned mock_effects_registered;
volatile unsigned mock_effects_registered;
static u32 other_list;
// The sequencers' unit (base 86), asked for every other list's rows: what it was asked last, and what it answers.
static u32 seq_asked_list; static const void* seq_asked_row; static int seq_asked; static const char* seq_answer;
extern "C" const char* op1f_seq_hide_row(u32 rows, const void* type) { ++seq_asked; seq_asked_list = rows; seq_asked_row = type; return seq_answer; }

#include "../../../module/build_b60_effect_hide.cpp"

static int failures;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static Op1fCard card(const char* name) { Op1fCard c; memset(&c, 0, sizeof c); strncpy(c.name, name, 16); return c; }

// The firmware's string object as the walk keeps a row's type: 28 bytes, the size at +0x14, the room at +0x18, the
// text in place at +4 while the room is under 16, else a pointer at +4.
struct Str { u32 w0; union { char in[16]; const char* out; } t; u32 size, room; };
static_assert(sizeof(Str) == 28, "the string object's size");
static Str in_place(const char* s) { Str x; memset(&x, 0, sizeof x); strcpy(x.t.in, s); x.size = (u32)strlen(s); x.room = 15; return x; }
static Str behind(const char* s) { Str x; memset(&x, 0, sizeof x); x.t.out = s; x.size = (u32)strlen(s); x.room = 31; return x; }

static const char* row(const char* type, u32 list = 0) {
    Str s = in_place(type);
    return op1f_effect_hide_row(list ? list : (u32)&mock_effect_list, &s);
}

// The packs' functions.
static volatile u32 set_a = 0, set_b = 0;
static int hides_a(unsigned t) { return (int)((set_a >> t) & 1u); }
static int hides_b(unsigned t) { return (int)((set_b >> t) & 1u); }
static int f1(unsigned) { return 0; } static int f2(unsigned) { return 0; } static int f3(unsigned) { return 0; }
static int f4(unsigned) { return 0; } static int f5(unsigned) { return 0; } static int f6(unsigned) { return 0; }
static int f7(unsigned) { return 0; }

enum { DELAY = 0, GRID = 1, PUNCH = 2, PHONE = 3, SPRING = 4, MOTHER = 5, NITRO = 6, CWO = 7, VOC = 8, TERMINAL = 9, FAZ = 10 };

int main() {
    Op1fCard a = card("tidyTE"), b = card("other"), c = card("crowd");
    mock_fazer_unlocked = 0;
    mock_effects_registered = 0;

    // Nothing joined: every row as the firmware, nothing marked, every effect the list shows is shown.
    CHECK(row("delay") == 0);
    CHECK(row("fazer") == 0);
    op1f_effect_hide_changed();
    CHECK(stale_calls == 0);
    CHECK(op1f_effect_shown(DELAY) == 1 && op1f_effect_shown(TERMINAL) == 1);
    CHECK(op1f_effect_shown(VOC) == 0);                      // never in the list
    CHECK(op1f_effect_shown(FAZ) == 0);                      // locked
    mock_fazer_unlocked = 1;
    CHECK(op1f_effect_shown(FAZ) == 1);
    mock_fazer_unlocked = 0;
    CHECK(op1f_effect_shown(11) == 1 && op1f_effect_shown(1000) == 1);   // not the unit's

    // The join: refusals, a line, the list marked; a second join of the same function changes nothing.
    CHECK(op1f_effect_hide_join(0, hides_a) == 0);
    CHECK(op1f_effect_hide_join(&a, 0) == 0);
    CHECK(op1f_effect_hide_refused == 2);
    CHECK(op1f_effect_hide_joins == 0 && stale_calls == 0);
    int before = lines;
    CHECK(op1f_effect_hide_join(&a, hides_a) == 1);
    CHECK(op1f_effect_hide_joins == 1 && stale_calls == 1 && lines == before + 1);
    CHECK(strstr(last_line, "'tidyTE' joined (1 of 8)") != 0);
    CHECK(op1f_effect_hide_join(&a, hides_a) == 1);
    CHECK(op1f_effect_hide_joins == 1 && stale_calls == 1 && lines == before + 1);
    CHECK(masks_open == 0);

    // Joined, hiding nothing: every row as the firmware.
    CHECK(row("delay") == 0 && row("cwo") == 0);
    op1f_effect_hide_changed();
    CHECK(stale_calls == 2);

    // Hiding delay and cwo: their rows passed by with their own names, in both string forms; the others as the firmware.
    set_a = (1u << DELAY) | (1u << CWO);
    const char* d = row("delay");
    CHECK(d != 0 && strcmp(d, "delay") == 0);
    Str far = behind("cwo");
    const char* w = op1f_effect_hide_row((u32)&mock_effect_list, &far);
    CHECK(w != 0 && strcmp(w, "cwo") == 0);
    CHECK(row("grid") == 0 && row("terminal") == 0);
    CHECK(op1f_effect_hide_rows_out == 2);
    CHECK(op1f_effect_shown(DELAY) == 0 && op1f_effect_shown(CWO) == 0 && op1f_effect_shown(GRID) == 1);

    // Another list of the walk (the engines', the LFOs'): never touched, whatever its rows are called. Its rows are handed
    // to the sequencers' unit as they came, and its answer is the place's (base 86); the effect list's never are.
    CHECK(seq_asked == 0);
    CHECK(row("delay", (u32)&other_list) == 0);
    CHECK(seq_asked == 1 && seq_asked_list == (u32)&other_list);
    Str drummy = in_place("kilo"); seq_answer = "kilo";
    CHECK(op1f_effect_hide_row((u32)&other_list, &drummy) == seq_answer && seq_asked_row == &drummy);
    seq_answer = 0;
    CHECK(op1f_effect_hide_rows_out == 2 && row("grid") == 0 && seq_asked == 2);
    // A pack's effect, a name not the unit's, a name that only begins like one, the vocoder: as the firmware.
    set_a |= 1u << VOC;
    CHECK(row("juneaux") == 0 && row("delayed") == 0 && row("dela") == 0 && row("vocoder") == 0 && row("") == 0);
    CHECK(op1f_effect_hide_row((u32)&mock_effect_list, 0) == 0);
    // A string object whose size cannot be: as the firmware.
    Str bad = in_place("delay"); bad.size = 40; bad.room = 15;
    CHECK(op1f_effect_hide_row((u32)&mock_effect_list, &bad) == 0);
    set_a &= ~(1u << VOC);

    // Fazer: hidden by a function while unlocked, its row passed by; locked, the firmware passes it by itself and
    // op1f_effect_shown says 0 either way.
    set_a |= 1u << FAZ;
    mock_fazer_unlocked = 1;
    CHECK(row("fazer") != 0 && op1f_effect_shown(FAZ) == 0);
    set_a &= ~(1u << FAZ);
    CHECK(row("fazer") == 0 && op1f_effect_shown(FAZ) == 1);
    mock_fazer_unlocked = 0;
    CHECK(op1f_effect_shown(FAZ) == 0);

    // Two functions: what either hides is hidden.
    CHECK(op1f_effect_hide_join(&b, hides_b) == 1 && op1f_effect_hide_joins == 2 && stale_calls == 3);
    set_b = 1u << SPRING;
    CHECK(row("spring") != 0 && row("delay") != 0 && row("punch") == 0);
    CHECK(op1f_effect_shown(SPRING) == 0 && op1f_effect_shown(DELAY) == 0 && op1f_effect_shown(PUNCH) == 1);

    // The guard: every effect the list can show hidden (fazer locked) and no pack's effect: nothing hidden.
    set_a = 0x7ffu & ~(1u << FAZ);
    set_b = 0;
    u32 guarded = op1f_effect_hide_guarded;
    CHECK(row("delay") == 0 && row("terminal") == 0);
    CHECK(op1f_effect_hide_guarded > guarded);
    CHECK(op1f_effect_shown(DELAY) == 1 && op1f_effect_shown(MOTHER) == 1);
    // Fazer unlocked and shown: it is a row that stays, so the others are hidden.
    mock_fazer_unlocked = 1;
    CHECK(row("delay") != 0 && row("fazer") == 0 && op1f_effect_shown(DELAY) == 0 && op1f_effect_shown(FAZ) == 1);
    mock_fazer_unlocked = 0;
    // A pack's effect registered: its row stays, so the unit's are hidden.
    mock_effects_registered = 1;
    CHECK(row("delay") != 0 && row("terminal") != 0 && op1f_effect_shown(DELAY) == 0);
    mock_effects_registered = 0;
    // One of the unit's left shown: the rest hidden.
    set_a &= ~(1u << NITRO);
    CHECK(row("delay") != 0 && row("nitro") == 0 && op1f_effect_shown(NITRO) == 1 && op1f_effect_shown(GRID) == 0);
    set_a = 0;

    // The list full: a ninth function refused with a warning, nothing written past the list.
    CHECK(op1f_effect_hide_join(&c, f1) == 1 && op1f_effect_hide_join(&c, f2) == 1 && op1f_effect_hide_join(&c, f3) == 1);
    CHECK(op1f_effect_hide_join(&c, f4) == 1 && op1f_effect_hide_join(&c, f5) == 1 && op1f_effect_hide_join(&c, f6) == 1);
    CHECK(op1f_effect_hide_joins == 8);
    u32 refused = op1f_effect_hide_refused;
    int stale = stale_calls;
    CHECK(op1f_effect_hide_join(&c, f7) == 0);
    CHECK(op1f_effect_hide_joins == 8 && op1f_effect_hide_refused == refused + 1 && stale_calls == stale);
    CHECK(strstr(last_line, "not joined: the list is full (8)") != 0);
    CHECK(op1f_effect_hide_join(&a, hides_a) == 1);          // already on the list
    CHECK(masks_open == 0);

    if (failures) { printf("effect hide host test: %d failure(s)\n", failures); return 1; }
    printf("effect hide host test: ok\n");
    return 0;
}
