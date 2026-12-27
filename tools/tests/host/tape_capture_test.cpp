// Host test of the base's tape place and capture (module/build_b71_tape_capture.cpp, base 71), with the tape gain it
// rides (module/build_b56_tape_gain.cpp): op1f_tape_now's fields, its place folded into the loop; each refusal; a
// waiting capture's lowered tracks and quiet zeros; a capture in the middle of a straight play; a whole loop that
// begins and ends in blocks that cross the loop's end; the settle and a lead; between frames without and with
// OP1F_TAPE_CAPTURE_BETWEEN (straight, another fraction, the loop's end); the first block unconfirmed (back to
// waiting); done before a recording, the disk mode or another tape right after the last frame; no quiet zeros while
// the tape records; STOPPED (no block, and the slowing tape), JUMPED (a jump, the loop's return inside the range),
// SPEED, RECORDED, LEFT; an end in each state; BUSY (another capture, and a tape write of base 72, by a stand-in for
// its op1f_tape_write_busy); a done capture's state kept while another runs, and the tracks
// heard again. A small tape model plays blocks of 64 frames (a fraction of a frame kept until the loop's return):
// the gain place while it moves, the synth's place and the master's after its effect by the stubs' rule (called while
// the stages' word is not 0), each master sample numbered so that the buffer shows which sample went where. Built for
// a 32-bit target (the card header holds four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/tape_capture_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_tape_capture.py runs it. VERBOSE=1 prints the base's lines.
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

extern "C" volatile int mock_tape_words[4];
volatile int mock_tape_words[4];
extern "C" void mock_before_read(int*) {}

extern "C" volatile int mock_tape_place, mock_tape_speed, mock_tape_speed_before, mock_tape_transport, mock_tape_loop_in, mock_tape_loop_out,
    mock_tape_track, mock_tape_index, mock_disk_mode;
volatile int mock_tape_place, mock_tape_speed, mock_tape_speed_before, mock_tape_transport, mock_tape_loop_in, mock_tape_loop_out, mock_tape_track,
    mock_tape_index, mock_disk_mode;
extern "C" volatile unsigned char mock_tape_recording, mock_tape_loop_on, mock_tape_loop_armed;
volatile unsigned char mock_tape_recording, mock_tape_loop_on, mock_tape_loop_armed;

static unsigned wanted;                                  // the stages' words a capture keeps one higher, bit a place
extern "C" void op1f_stages_want(unsigned places) { wanted = places; }
static int write_busy;                                   // the tape write's answer (base 72): 1 while a write waits or runs
extern "C" int op1f_tape_write_busy(void) { return write_busy; }
static int ask_busy;                                     // and a pack's ask for a tape (module/build_b83_tape_asks.cpp)
extern "C" int op1f_tape_ask_busy(void) { return ask_busy; }
extern "C" void op1f_tape_controls_block(void) {}         // the tape's controls for a pack: their own harness, tape_controls_test.cpp

#include "../../../module/build_b56_tape_gain.cpp"
#include "../../../module/build_b71_tape_capture.cpp"

static int failures, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static const int F = 0x7fffffff, HALF = 0x40000000, NSPEED = 0x08000000;
static Op1fCard card(const char* name) { Op1fCard c; memset(&c, 0, sizeof c); strncpy(c.name, name, 16); return c; }

// The tape model: its place in 64ths, speed and transport; whether the driver reads a block (the tape moves).
static struct { long long pos; int speed, transport; bool moves; } m = { 0, NSPEED, 2, true };
static int counter;                                      // the master's samples, numbered from 0
static int frame_of[1 << 20];                            // the tape frame each played, -1 when the tape stood
static int inst_l[64], inst_r[64], master_l[64], master_r[64], gains_seen[4], driver_word;
static bool inst_zeroed;
static int blocks_to_frame = 10;

static void at(unsigned frame) { m.pos = (long long)frame << 6; }
static bool looping() { return mock_tape_loop_on && mock_tape_loop_armed && mock_tape_loop_out > mock_tape_loop_in; }
static unsigned played(unsigned f) {                     // a frame as the tape plays it: past the loop's end, from its start
    if (looping() && f >= (unsigned)mock_tape_loop_out)
        return mock_tape_loop_in + (f - mock_tape_loop_out) % (unsigned)(mock_tape_loop_out - mock_tape_loop_in);
    return f;
}

static void run_block() {
    mock_tape_place = (int)m.pos;
    mock_tape_speed = m.moves ? m.speed : 0;
    mock_tape_transport = m.transport;
    if (m.moves) {
        for (int t = 0; t < 4; ++t) mock_tape_words[t] = F;
        op1f_tape_gain_place(&driver_word);
        for (int t = 0; t < 4; ++t) gains_seen[t] = mock_tape_words[t];
    }
    for (int k = 0; k < 64; ++k) { inst_l[k] = 7; inst_r[k] = -7; }
    if (wanted & 1u) op1f_tape_capture_place(0, inst_l, inst_r);
    inst_zeroed = true;
    for (int k = 0; k < 64; ++k) if (inst_l[k] != 0 || inst_r[k] != 0) inst_zeroed = false;
    unsigned head = (unsigned)(m.pos >> 6);
    for (int k = 0; k < 64; ++k) {
        master_l[k] = counter;
        master_r[k] = -counter;
        frame_of[counter] = m.moves ? (int)played(head + k) : -1;
        ++counter;
    }
    if (wanted & 8u) op1f_tape_capture_place(3, master_l, master_r);
    if (m.moves) {                                       // the advance, then the loop's return at the block's end
        m.pos += 64LL * (m.speed >> 21);
        unsigned h = (unsigned)(m.pos >> 6);
        if (mock_tape_loop_armed && mock_tape_loop_out > mock_tape_loop_in && h > (unsigned)mock_tape_loop_out)
            at(mock_tape_loop_in + (h - mock_tape_loop_out) % (unsigned)(mock_tape_loop_out - mock_tape_loop_in));
        mock_tape_place = (int)m.pos;                    // after the block, the word holds the next block's head
    }
    if (--blocks_to_frame == 0) {                        // the display thread's frame, every tenth block
        blocks_to_frame = 10;
        op1f_tape_capture_frame();
    }
}
static int state(const Op1fCard* c, unsigned* frames = 0) { return op1f_tape_capture_state(c, frames); }
// Blocks until the card's capture neither waits nor runs (at most n): the blocks it took, or -1.
static int until_over(const Op1fCard* c, int n) {
    for (int i = 0; i < n; ++i) {
        int s = state(c);
        if (s != OP1F_TAPE_CAPTURE_WAITING && s != OP1F_TAPE_CAPTURE_RUNNING) return i;
        run_block();
    }
    return -1;
}
static int until_running(const Op1fCard* c, int n) {
    for (int i = 0; i < n; ++i) {
        if (state(c) == OP1F_TAPE_CAPTURE_RUNNING) return i;
        run_block();
    }
    return -1;
}
// The buffer holds `frames` samples heard one after the other, the first of them at frame `from`.
static bool in_order(const int* buf, unsigned from, unsigned frames) {
    int c0 = buf[0];
    if (c0 < 0 || frame_of[c0] != (int)from) return false;
    for (unsigned i = 0; i < frames; ++i)
        if (buf[2 * i] != c0 + (int)i || buf[2 * i + 1] != -(c0 + (int)i) || frame_of[c0 + i] != (int)(from + i)) return false;
    return true;
}
static bool words_are(int a, int b, int c, int d) { return gains_seen[0] == a && gains_seen[1] == b && gains_seen[2] == c && gains_seen[3] == d; }
static void loop_set(int in, int out, bool on) {
    mock_tape_loop_in = in; mock_tape_loop_out = out;
    mock_tape_loop_on = on ? 1 : 0; mock_tape_loop_armed = on ? 1 : 0;
}
static void tape_plays() { m.moves = true; m.speed = NSPEED; m.transport = 2; }

static int buffer[2 * 20000];
static Op1fTapeCapture ask(unsigned track, unsigned from, unsigned frames, unsigned lead = 0, unsigned flags = 0) {
    Op1fTapeCapture c;
    c.bytes = 32; c.track = track; c.from = from; c.frames = frames; c.lead = lead; c.flags = flags;
    c.buffer = buffer; c.room = sizeof buffer;
    return c;
}
static void track2_half(int* g) { g[1] = HALF; g[6] = HALF; }

int main() {
    Op1fCard a = card("bounce"), b = card("other"), z = card("ninth");
    mock_tape_index = 3;
    tape_plays();

    // ---- the tape now
    mock_tape_place = (12345 << 6) | 5; mock_tape_speed = NSPEED; mock_tape_transport = 2; mock_tape_track = 2;
    loop_set(100, 20000, true);
    Op1fTapeNow now; memset(&now, 0xee, sizeof now); now.bytes = 40;
    CHECK(op1f_tape_now(&now) == 0);
    CHECK(now.bytes == 32 && now.place == 12345 && now.fraction == 5 && now.loop_in == 100 && now.loop_out == 20000);
    CHECK(now.flags == (OP1F_TAPE_LOOP | OP1F_TAPE_PLAYS | OP1F_TAPE_NORMAL | OP1F_TAPE_MOVES) && now.track == 2 && now.blocks == 0);
    // the place folded into the loop while its return is armed, by the capture's rule: loop_out itself, past it by up
    // to a block, more than a pass past it; not folded with the return unarmed
    loop_set(100, 200, true);
    mock_tape_place = (200 << 6) | 5;
    CHECK(op1f_tape_now(&now) == 0 && now.place == 100 && now.fraction == 5 && now.loop_out == 200);
    mock_tape_place = 263 << 6;
    CHECK(op1f_tape_now(&now) == 0 && now.place == 163 && now.fraction == 0);
    mock_tape_place = 12345 << 6;
    CHECK(op1f_tape_now(&now) == 0 && now.place == 145);
    mock_tape_place = 199 << 6;
    CHECK(op1f_tape_now(&now) == 0 && now.place == 199);
    mock_tape_loop_armed = 0; mock_tape_place = 263 << 6;
    CHECK(op1f_tape_now(&now) == 0 && now.place == 263 && (now.flags & OP1F_TAPE_LOOP) != 0);
    loop_set(100, 200, true);
    mock_tape_speed = -NSPEED; mock_tape_transport = 3; mock_tape_loop_on = 0;
    CHECK(op1f_tape_now(&now) == 0 && now.flags == (OP1F_TAPE_WINDS | OP1F_TAPE_REVERSE | OP1F_TAPE_MOVES));
    // stopped but still slowing: the speed, or the block before's, not 0; at rest only when both are 0
    mock_tape_transport = 0; mock_tape_speed = NSPEED / 3;
    CHECK(op1f_tape_now(&now) == 0 && now.flags == OP1F_TAPE_MOVES);
    mock_tape_speed = 0; mock_tape_speed_before = NSPEED / 5;
    CHECK(op1f_tape_now(&now) == 0 && now.flags == OP1F_TAPE_MOVES);
    mock_tape_speed_before = 0;
    CHECK(op1f_tape_now(&now) == 0 && now.flags == 0);
    mock_tape_speed = NSPEED; mock_tape_transport = 1; mock_tape_recording = 1;
    CHECK(op1f_tape_now(&now) == 0 && now.flags == (OP1F_TAPE_PLAYS | OP1F_TAPE_RECORDS | OP1F_TAPE_NORMAL | OP1F_TAPE_MOVES));
    mock_tape_recording = 0;
    Op1fTapeNow small; memset(&small, 0xee, sizeof small); small.bytes = 31;
    CHECK(op1f_tape_now(&small) != 0 && small.bytes == 31 && small.place == 0xeeeeeeeeu);
    CHECK(op1f_tape_now(0) != 0);
    loop_set(0, 0, false);
    at(0);
    for (int i = 0; i < 3; ++i) run_block();
    now.bytes = 32;
    CHECK(op1f_tape_now(&now) == 0 && now.blocks == 3 && now.place == 3 * 64 && now.fraction == 0);
    CHECK(wanted == 0 && words_are(F, F, F, F));          // no capture: nothing lowered, the master's place not asked for

    // ---- the refusals: an answer of 1, a line that says why, nothing changed
    Op1fTapeCapture r = ask(0, 1000, 100);
    lines = 0;
    CHECK(op1f_tape_capture(0, &r) == OP1F_TAPE_CAPTURE_REFUSED && strstr(last_line, "no card or no record"));
    CHECK(op1f_tape_capture(&a, 0) == OP1F_TAPE_CAPTURE_REFUSED && strstr(last_line, "no card or no record"));
    r.bytes = 31; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "under 32 bytes")); r.bytes = 32;
    r.track = 4; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "track is over 3")); r.track = 3;
    r.frames = 0; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "no frames")); r.frames = 100;
    r.flags = 4; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "does not know")); r.flags = 0;
    r.from = 15876000 - 10; r.frames = 11; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "past the tape's end"));
    r.from = 1000; r.frames = 100;
    r.buffer = 0; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "not on 4 bytes"));
    r.buffer = (int*)((char*)buffer + 2); CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "not on 4 bytes")); r.buffer = buffer;
    r.room = 799; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "under 8 bytes a frame")); r.room = sizeof buffer;
    mock_tape_recording = 1; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "the tape records")); mock_tape_recording = 0;
    mock_disk_mode = 1; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "the disk mode is open")); mock_disk_mode = 0;
    loop_set(1000, 2000, true);
    r.from = 1500; r.frames = 600; CHECK(op1f_tape_capture(&a, &r) == 1 && strstr(last_line, "over the loop's end"));
    CHECK(lines == 13 && op1f_tape_capture_refused == 13 && masks_open == 0);
    CHECK(state(&a) == OP1F_TAPE_CAPTURE_NONE && wanted == 0);
    r.frames = 500;                                      // up to the loop's last frame: taken
    CHECK(op1f_tape_capture(&a, &r) == 0 && state(&a) == OP1F_TAPE_CAPTURE_WAITING && wanted == 8u);
    op1f_tape_capture_end(&a);
    CHECK(state(&a) == OP1F_TAPE_CAPTURE_NONE && wanted == 0);
    loop_set(0, 0, false);

    // ---- waiting: the other tracks lowered after the product, the synth's sound left out with QUIET
    at(0);
    r = ask(1, 900000, 100, 0, OP1F_TAPE_CAPTURE_QUIET);
    lines = 0;
    CHECK(op1f_tape_capture(&a, &r) == 0 && lines == 1 && strstr(last_line, "'bounce' taken: track 2, frames 900000 to 900099, lead 0, quiet"));
    CHECK(wanted == 0xbu && state(&a) == OP1F_TAPE_CAPTURE_WAITING);
    run_block();
    CHECK(words_are(0, F, 0, 0) && inst_zeroed);
    const volatile int* product = op1f_tape_gain();
    CHECK(product[0] == 0 && product[1] == F && product[2] == 0 && product[4] == 0 && product[7] == 0);
    m.moves = false; run_block(); m.moves = true;       // a stopped tape: still waiting, the synth still left out
    CHECK(state(&a) == OP1F_TAPE_CAPTURE_WAITING && inst_zeroed);
    op1f_tape_capture_end(&a);                           // end while waiting
    CHECK(state(&a) == OP1F_TAPE_CAPTURE_NONE && wanted == 0);
    run_block();
    CHECK(words_are(F, F, F, F) && !inst_zeroed && product[0] == F && product[4] == F);
    r = ask(0, 900000, 100);                             // without QUIET: the synth's place is not asked for
    CHECK(op1f_tape_capture(&a, &r) == 0 && wanted == 8u);
    run_block();
    CHECK(words_are(F, 0, 0, 0) && !inst_zeroed);
    op1f_tape_capture_end(&a);

    // ---- a capture in the middle of a straight play: the settle passed long before frame `from`
    at(0);
    r = ask(2, 10017, 300);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    lines = 0;
    unsigned frames = 0, was = 0;
    bool grew = true;
    for (int i = 0; i < 400 && state(&a, &frames) != OP1F_TAPE_CAPTURE_DONE; ++i) {
        if (frames < was) grew = false;
        was = frames;
        run_block();
    }
    CHECK(grew && state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 300);
    CHECK(in_order(buffer, 10017, 300));
    CHECK(words_are(F, F, F, F));                        // heard again in the block it ended
    for (int i = 0; i < 10; ++i) run_block();
    CHECK(wanted == 0 && lines == 1 && strcmp(last_line, "tape capture: 'bounce' done: 300 frames") == 0);
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 300);   // kept until the card ends it
    op1f_tape_capture_end(&a);
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_NONE && frames == 0);

    // ---- a whole loop [A, B): it begins in a block that crosses B (frames past B played from A) and ends in one
    const int A = 50000, B = 53000;
    loop_set(A, B, true);
    at(A + 100);
    r = ask(0, A, B - A);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    int took = counter;
    CHECK(until_running(&a, 400) >= 0);
    state(&a, &frames);
    int first_block_frames = (int)frames;
    CHECK(first_block_frames > 0 && first_block_frames < 64);   // begun inside a block, at the loop's start
    was = frames;
    bool ended_crossing = false;
    for (int i = 0; i < 100 && state(&a, &frames) == OP1F_TAPE_CAPTURE_RUNNING; ++i) {
        run_block();
        unsigned now_frames = 0;
        int s = state(&a, &now_frames);
        if (s == OP1F_TAPE_CAPTURE_RUNNING && now_frames == (unsigned)(B - A) && was < now_frames)
            ended_crossing = frame_of[counter - 1] >= A && frame_of[counter - 1] < A + 64;   // the block went on past B
        was = now_frames;
    }
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == (unsigned)(B - A) && ended_crossing);
    CHECK(in_order(buffer, A, B - A));
    CHECK(buffer[0] - took >= 4096);                     // the settle: 4096 frames moved before it began
    op1f_tape_capture_end(&a);

    // ---- the settle and a lead, counted in frames the tape moved since the take
    at(B - 1000);
    r = ask(0, A, 500);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    took = counter;
    CHECK(until_over(&a, 400) >= 0 && state(&a) == OP1F_TAPE_CAPTURE_DONE && in_order(buffer, A, 500));
    CHECK(buffer[0] - took >= 4096 && buffer[0] - took < 4096 + (B - A));   // the first pass after the settle
    op1f_tape_capture_end(&a);
    at(B - 1000);
    r = ask(0, A, 500, 5000);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    took = counter;
    CHECK(until_over(&a, 600) >= 0 && state(&a) == OP1F_TAPE_CAPTURE_DONE && in_order(buffer, A, 500));
    CHECK(buffer[0] - took >= 9096 && buffer[0] - took < 9096 + (B - A));
    op1f_tape_capture_end(&a);

    // ---- between frames (a stop, then play): no beginning in a block without the loop's return; at the first return,
    // which lands on a whole frame, the capture begins with the frames after it
    const int LA = 100000, LB = 110000;
    loop_set(LA, LB, true);
    m.pos = ((long long)(LA + 1000) << 6) | 4;           // four sixty-fourths past a frame
    r = ask(0, LA, 500);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    took = counter;
    CHECK(until_over(&a, 400) >= 0 && state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 500 && in_order(buffer, LA, 500));
    CHECK(buffer[0] - took == LB - (LA + 1000));         // at the first return, not a pass later
    op1f_tape_capture_end(&a);
    loop_set(0, 0, false);
    m.pos = 4;                                           // a straight play between frames, the settle long past at 9000: it waits
    r = ask(0, 9000, 300);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    for (int i = 0; i < 200; ++i) run_block();
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_WAITING && frames == 0);
    op1f_tape_capture_end(&a);

    // ---- OP1F_TAPE_CAPTURE_BETWEEN: the same straight play between frames begins at frame 9000 (the sample read at
    // 9000 x 64 + 4), each block confirmed on the same fraction
    m.pos = 4;
    r = ask(0, 9000, 300, 0, OP1F_TAPE_CAPTURE_BETWEEN);
    lines = 0;
    CHECK(op1f_tape_capture(&a, &r) == 0 && strstr(last_line, "lead 0, between frames"));
    took = counter;
    CHECK(until_over(&a, 400) >= 0 && state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 300 && in_order(buffer, 9000, 300));
    CHECK(buffer[0] - took == 9000 && (m.pos & 63) == 4);
    op1f_tape_capture_end(&a);
    // another fraction in the block after it began is a jump: back to waiting after the first block, JUMPED later
    m.pos = 4;
    CHECK(op1f_tape_capture(&a, &r) == 0 && until_running(&a, 400) >= 0);
    run_block();
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_RUNNING && frames == 88);   // 24 frames, then a block of 64
    m.pos = (m.pos & ~63LL) | 9;
    run_block();
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_JUMPED && frames == 88);
    op1f_tape_capture_end(&a);
    // the loop on: the range [LB - 300, LB) begins between frames on the first pass. From LA + 1000 its last block
    // crosses the loop's end and the next place, on a whole frame after the return, confirms it; from LA + 976 a
    // block's head lands on LB itself, still between frames, and confirms it on the same fraction (op1f_tape_now
    // folds that place to LA). op1f_tape_now's place stays inside the loop all the while. Without the flag: the next
    // pass, after the return.
    loop_set(LA, LB, true);
    for (int start = LA + 1000; start >= LA + 976; start -= 24) {
        m.pos = ((long long)start << 6) | 4;
        r = ask(0, LB - 300, 300, 0, OP1F_TAPE_CAPTURE_BETWEEN);
        CHECK(op1f_tape_capture(&a, &r) == 0);
        took = counter;
        bool inside = true, on_end = false;
        for (int i = 0; i < 400 && (state(&a) == OP1F_TAPE_CAPTURE_WAITING || state(&a) == OP1F_TAPE_CAPTURE_RUNNING); ++i) {
            run_block();
            if (mock_tape_place == (LB << 6 | 4)) on_end = true;
            now.bytes = 32;
            if (op1f_tape_now(&now) != 0 || now.place >= (unsigned)LB || now.place < (unsigned)LA) inside = false;
        }
        CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 300 && in_order(buffer, LB - 300, 300));
        CHECK(buffer[0] - took == (LB - 300) - start && inside && on_end == (start == LA + 976));
        op1f_tape_capture_end(&a);
    }
    m.pos = ((long long)(LA + 1000) << 6) | 4;
    r = ask(0, LB - 300, 300);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    took = counter;
    CHECK(until_over(&a, 600) >= 0 && state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 300 && in_order(buffer, LB - 300, 300));
    CHECK(buffer[0] - took == (LB - (LA + 1000)) + (LB - 300 - LA));
    op1f_tape_capture_end(&a);
    loop_set(0, 0, false);

    // ---- the first block unconfirmed: back to waiting, its frames forgotten; then taken in full
    at(0);
    r = ask(0, 6010, 500);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    CHECK(until_running(&a, 200) >= 0 && state(&a, &frames) == OP1F_TAPE_CAPTURE_RUNNING && frames == 6);
    at(20000);
    run_block();
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_WAITING && frames == 0);
    at(5000);
    CHECK(until_over(&a, 200) >= 0 && state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 500 && in_order(buffer, 6010, 500));
    op1f_tape_capture_end(&a);

    // ---- the tape stops right after the block that wrote the last frame: done
    at(0);
    r = ask(0, 8000, 128);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    for (int i = 0; i < 200 && !(state(&a, &frames) == OP1F_TAPE_CAPTURE_RUNNING && frames == 128); ++i) run_block();
    m.moves = false; run_block(); m.moves = true;
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 128 && in_order(buffer, 8000, 128));
    op1f_tape_capture_end(&a);

    // ---- done before the failures: the tape records (playing on, or standing), the disk mode opens or another tape
    // comes in the block right after the last frame, or the frame side sees the disk mode first: done, said once
    for (int n = 0; n < 5; ++n) {
        tape_plays();
        at(0);
        r = ask(0, 8000, 128);
        CHECK(op1f_tape_capture(&a, &r) == 0);
        for (int i = 0; i < 200 && !(state(&a, &frames) == OP1F_TAPE_CAPTURE_RUNNING && frames == 128); ++i) run_block();
        CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_RUNNING && frames == 128);
        lines = 0;
        switch (n) {
        case 0: mock_tape_recording = 1; m.transport = 1; break;
        case 1: mock_tape_recording = 1; m.moves = false; break;
        case 2: mock_disk_mode = 1; break;
        case 3: mock_tape_index = 4; break;
        case 4: mock_disk_mode = 1; break;
        }
        if (n == 4) op1f_tape_capture_frame(); else run_block();
        CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 128 && in_order(buffer, 8000, 128));
        mock_tape_recording = 0; mock_disk_mode = 0; mock_tape_index = 3;
        tape_plays();
        for (int i = 0; i < 10; ++i) run_block();
        CHECK(lines == 1 && strcmp(last_line, "tape capture: 'bounce' done: 128 frames") == 0 && wanted == 0);
        op1f_tape_capture_end(&a);
    }

    // ---- a quiet capture zeroes nothing at the synth's and the drum's places while the tape records (they run
    // before the tape's record step): the recording byte, or the transport at 1; the tape standing or moving
    at(0);
    r = ask(0, 900000, 100, 0, OP1F_TAPE_CAPTURE_QUIET);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    run_block();
    CHECK(inst_zeroed && state(&a) == OP1F_TAPE_CAPTURE_WAITING);
    for (int n = 0; n < 3; ++n) {
        for (int k = 0; k < 64; ++k) { inst_l[k] = 7; inst_r[k] = -7; }
        if (n == 0) mock_tape_recording = 1;
        if (n == 1) mock_tape_transport = 1;
        op1f_tape_capture_place(0, inst_l, inst_r);
        CHECK((n < 2) == (inst_l[0] == 7 && inst_r[63] == -7));
        for (int k = 0; k < 64; ++k) { inst_l[k] = 7; inst_r[k] = -7; }
        op1f_tape_capture_place(1, inst_l, inst_r);
        CHECK((n < 2) == (inst_l[63] == 7 && inst_r[0] == -7) && state(&a) == OP1F_TAPE_CAPTURE_WAITING);
        mock_tape_recording = 0; mock_tape_transport = 2;
    }
    m.moves = false; mock_tape_recording = 1;           // the tape standing: the synth's place before the master's
    run_block();
    CHECK(!inst_zeroed && state(&a) == OP1F_TAPE_CAPTURE_RECORDED);
    mock_tape_recording = 0; m.moves = true;
    op1f_tape_capture_end(&a);

    // ---- the failures while it runs; each keeps the frames written; each said once
    struct Fail { int expect; const char* words; } fails[] = {
        { OP1F_TAPE_CAPTURE_STOPPED, "the tape stopped" },      // no block read
        { OP1F_TAPE_CAPTURE_STOPPED, "the tape stopped" },      // the slowing tape: blocks read, the transport at 0
        { OP1F_TAPE_CAPTURE_STOPPED, "the tape stopped" },      // winding
        { OP1F_TAPE_CAPTURE_JUMPED, "did not follow on" },      // a jump after the first block
        { OP1F_TAPE_CAPTURE_SPEED, "left normal speed" },
        { OP1F_TAPE_CAPTURE_RECORDED, "the tape recorded" },
        { OP1F_TAPE_CAPTURE_LEFT, "another tape" },             // another tape
        { OP1F_TAPE_CAPTURE_LEFT, "another tape" },             // the disk mode
    };
    for (int n = 0; n < 8; ++n) {
        tape_plays();
        at(0);
        r = ask(0, 7000, 2000);
        CHECK(op1f_tape_capture(&a, &r) == 0);
        CHECK(until_running(&a, 200) >= 0);
        run_block();
        run_block();
        state(&a, &frames);
        unsigned before = frames;
        CHECK(before > 64 && state(&a) == OP1F_TAPE_CAPTURE_RUNNING);
        switch (n) {
        case 0: m.moves = false; break;
        case 1: m.transport = 0; break;
        case 2: m.transport = 3; m.speed = 8 * NSPEED; break;
        case 3: at(30000); break;
        case 4: m.speed = 0x09000000; break;
        case 5: mock_tape_recording = 1; break;
        case 6: mock_tape_index = 4; break;
        case 7: mock_disk_mode = 1; break;
        }
        lines = 0;                                       // the frame side may say it in this block already
        run_block();
        CHECK(state(&a, &frames) == fails[n].expect && frames == before);
        if (n == 7) { m.moves = false; }
        for (int i = 0; i < 10; ++i) run_block();
        CHECK(lines == 1 && strstr(last_line, fails[n].words) && wanted == 0);
        CHECK(state(&a, &frames) == fails[n].expect && frames == before);   // kept
        mock_tape_recording = 0; mock_tape_index = 3; mock_disk_mode = 0;
        tape_plays();
        run_block();
        CHECK(words_are(F, F, F, F));
        op1f_tape_capture_end(&a);
        CHECK(state(&a) == OP1F_TAPE_CAPTURE_NONE);
    }

    // ---- the loop's return inside the range: the loop put on while it runs over the loop's end
    loop_set(50000, 53000, false);
    at(47000);
    r = ask(0, 52000, 2000);
    CHECK(op1f_tape_capture(&a, &r) == 0);               // the loop is off: taken
    CHECK(until_running(&a, 200) >= 0);
    mock_tape_loop_on = 1; mock_tape_loop_armed = 1;
    CHECK(until_over(&a, 100) >= 0 && state(&a, &frames) == OP1F_TAPE_CAPTURE_JUMPED && frames == 1000);
    op1f_tape_capture_end(&a);
    loop_set(0, 0, false);

    // ---- recorded while waiting, the tape standing; left by the disk mode while waiting, no block at all
    at(0);
    r = ask(0, 90000, 100);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    m.moves = false; mock_tape_recording = 1;
    run_block();
    CHECK(state(&a) == OP1F_TAPE_CAPTURE_RECORDED);
    mock_tape_recording = 0; m.moves = true;
    op1f_tape_capture_end(&a);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    mock_disk_mode = 1;
    op1f_tape_capture_frame();                           // the frame side alone
    CHECK(state(&a) == OP1F_TAPE_CAPTURE_LEFT && wanted == 0);
    mock_disk_mode = 0;
    op1f_tape_capture_end(&a);

    // ---- an end while it runs: nothing more written
    at(0);
    r = ask(0, 7000, 2000);
    CHECK(op1f_tape_capture(&a, &r) == 0 && until_running(&a, 200) >= 0);
    op1f_tape_capture_end(&a);
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_NONE && frames == 0 && wanted == 0);
    for (int i = 0; i < 2 * 2000; ++i) buffer[i] = -1;
    for (int i = 0; i < 40; ++i) run_block();
    bool untouched = true;
    for (int i = 0; i < 2 * 2000; ++i) if (buffer[i] != -1) untouched = false;
    CHECK(untouched && words_are(F, F, F, F));

    // ---- one at a time: BUSY for another card and for the same; a done capture's state kept while another runs
    at(0);
    r = ask(0, 7000, 100);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    lines = 0;
    CHECK(op1f_tape_capture(&b, &r) == OP1F_TAPE_CAPTURE_BUSY && strstr(last_line, "a capture waits or runs"));
    CHECK(op1f_tape_capture(&a, &r) == OP1F_TAPE_CAPTURE_BUSY && lines == 2);
    CHECK(op1f_tape_capture_card() == &a);                // whose it is, for the tape's controls: 0 once it is over (below)
    CHECK(until_over(&a, 200) >= 0 && state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 100);
    CHECK(op1f_tape_capture_card() == 0);
    static int other[2 * 50];
    Op1fTapeCapture rb = ask(3, 20000, 50);
    rb.buffer = other; rb.room = sizeof other;
    CHECK(op1f_tape_capture(&b, &rb) == 0);              // a's capture is done: b may take one
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 100);
    run_block();
    CHECK(words_are(0, 0, 0, F));
    CHECK(until_over(&b, 400) >= 0 && state(&b, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 50 && in_order(other, 20000, 50));
    CHECK(state(&a, &frames) == OP1F_TAPE_CAPTURE_DONE && frames == 100 && in_order(buffer, 7000, 100));
    run_block();
    CHECK(words_are(F, F, F, F));
    op1f_tape_capture_end(&b);

    // ---- a write (base 72) waits or runs: BUSY, a line, nothing taken; taken again once it is over
    write_busy = 1;
    lines = 0;
    unsigned refused_before = op1f_tape_capture_refused;
    CHECK(op1f_tape_capture(&b, &rb) == OP1F_TAPE_CAPTURE_BUSY && lines == 1 && strstr(last_line, "a write waits or runs"));
    CHECK(state(&b) == OP1F_TAPE_CAPTURE_NONE && wanted == 0 && op1f_tape_capture_refused == refused_before + 1);
    run_block();
    CHECK(words_are(F, F, F, F));
    write_busy = 0;
    CHECK(op1f_tape_capture(&b, &rb) == 0 && state(&b) == OP1F_TAPE_CAPTURE_WAITING);
    op1f_tape_capture_end(&b);

    // ---- eight packs keep their states: a ninth is refused until one ends
    static Op1fCard many[7];
    char name[16];
    for (int i = 0; i < 7; ++i) {
        snprintf(name, sizeof name, "keeper %d", i);
        many[i] = card(name);
        CHECK(op1f_tape_capture(&many[i], &r) == 0);
        mock_tape_recording = 1; run_block(); mock_tape_recording = 0;
        CHECK(state(&many[i]) == OP1F_TAPE_CAPTURE_RECORDED);
    }
    CHECK(state(&a) == OP1F_TAPE_CAPTURE_DONE);          // a and the seven: eight
    lines = 0;
    CHECK(op1f_tape_capture(&z, &r) == OP1F_TAPE_CAPTURE_REFUSED && strstr(last_line, "eight other packs"));
    op1f_tape_capture_end(&many[3]);
    CHECK(op1f_tape_capture(&z, &r) == 0 && state(&z) == OP1F_TAPE_CAPTURE_WAITING);
    op1f_tape_capture_end(&z);
    CHECK(op1f_tape_capture(&a, &r) == 0 && state(&a) == OP1F_TAPE_CAPTURE_WAITING);   // a new one replaces a's done state
    op1f_tape_capture_end(&a);

    // ---- a joined tape gain: the capture's track keeps its gain, the others are 0 after the product
    CHECK(op1f_tape_gain_join(&b, track2_half) == 1);
    r = ask(1, 900000, 10);
    CHECK(op1f_tape_capture(&a, &r) == 0);
    run_block();
    CHECK(words_are(0, HALF, 0, 0) && product[1] == HALF && product[6] == 0 && product[0] == 0);
    op1f_tape_capture_end(&a);
    run_block();
    CHECK(words_are(F, HALF, F, F) && product[6] == HALF && product[0] == F);
    CHECK(masks_open == 0);

    printf("tape capture host test: %s (%d checks, %d failures)\n", failures ? "FAILED" : "ok", checks, failures);
    return failures ? 1 : 0;
}
