// Host test of the tape's controls for a pack (module/build_b87_tape_controls.cpp): each refusal at the take and again at
// the turn, and nothing done by a refused ask; a place gone to, stopped and playing; the loop's ends and its switch, each
// alone and together, changed in one piece under the mask, the ends kept when it is switched off, the tape asked to be
// saved; a recording ended at a place on a small model of the tape (blocks of 64 frames, the recording's last block one
// behind the call, what is recorded a fixed way behind the tape's place), forward and backwards, at ten speeds, over the
// loop's return, less than a block before the place, or two where the unit closes the recording early, and never past it; one ended now; an end behind the tape or
// past the loop's return; an end moved, withdrawn, overtaken by the owner's STOP and by another pack's end; a recording
// begun with the input's key and one made with REC held; the stop, from every state of the keys; DONE only once the unit's
// edits are through; the log's lines; eight packs' states. The firmware's calls are stand-ins that note each call in order.
// Built for a 32-bit target (the card header holds four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/tape_controls_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_tape_controls.py runs it. VERBOSE=1 prints the base's lines.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static std::vector<std::string> lines;
static int masks_open;
static bool verbose = getenv("VERBOSE") != 0;
extern "C" void op1f_log(int level, const char*, int, const char* format, ...) {
    char one[400];
    va_list a; va_start(a, format); vsnprintf(one, sizeof one, format, a); va_end(a);
    lines.push_back(one);
    if (verbose) fprintf(stderr, "[%d] %s\n", level, one);
}
extern "C" unsigned op1f_mask() { ++masks_open; return 0x55u; }
extern "C" void op1f_unmask(unsigned was) { if (was == 0x55u) --masks_open; }

// The firmware's words and calls.
static volatile int place_, speed_, transport_, loop_in_, loop_out_, tape_, disk_, keys_;
static volatile unsigned char recording_, clip_open_, loop_on_, loop_armed_, counts_, winds_back_, winds_on_;
static int edits_busy, wakes, waited_masked, bare_loop;
static std::string events;
static void note(const char* format, ...) {
    char one[160];
    va_list a; va_start(a, format); vsnprintf(one, sizeof one, format, a); va_end(a);
    events += one;
    events += ";";
}
static void waits() { if (masks_open) ++waited_masked; }  // a call that may wait, made under the mask: a fault
static void tape_go(int frame) { waits(); note("go %d", frame); place_ = frame << 6; if (frame < loop_in_ || frame >= loop_out_) loop_armed_ = 0; }
static void loop_end_in(int frame) { if (!masks_open) ++bare_loop; note("in %d", frame); loop_in_ = frame; }
static void loop_end_out(int frame) { if (!masks_open) ++bare_loop; note("out %d", frame); loop_out_ = frame; }
static void loop_arm() { if (!masks_open) ++bare_loop; note("arm"); int f = place_ >> 6; loop_armed_ = loop_on_ && f >= loop_in_ && f < loop_out_; }
static void loop_show() { waits(); note("show"); }
static bool closes_early;                                 // the unit closes the recording before its last block
static void closed() { if (closes_early) clip_open_ = 0; }   // else behind that block: block() below
static void follow() { waits(); note("follow %d", keys_); closed(); if (keys_ == 8) { transport_ = 2; recording_ = 0; } if (keys_ == 0) { transport_ = 0; recording_ = 0; } }
static void stop_key(int from) {                          // as the unit's: with REC held while the tape plays it leaves the tape as it is
    waits(); note("stop %d in %d", from, keys_);
    if (keys_ == 2 || keys_ == 4) return;
    closed(); transport_ = 0; recording_ = 0; counts_ = 0; keys_ = 1;
}
static void input_1(int w) { note("input1 %d", w); }
static void input_2() { note("input2"); }
static void input_3(int w) { note("input3 %d", w); }
static int busy() { waits(); return edits_busy; }
static void wake_keys() { ++wakes; }
static void sleep_(int s, int ms) { waits(); note("sleep %d %d", s, ms); }
static int saver_mark;
static void* saver() { return &saver_mark; }
static void notify(void* s) { waits(); note(s == &saver_mark ? "save" : "WRONG SAVER"); }

#define W_PLACE place_
#define W_SPEED speed_
#define W_TRANSPORT transport_
#define W_RECORDING recording_
#define W_LOOP_ON loop_on_
#define W_LOOP_ARMED loop_armed_
#define W_LOOP_IN loop_in_
#define W_LOOP_OUT loop_out_
#define W_TAPE tape_
#define W_DISK disk_
#define W_KEYS keys_
#define W_COUNTS counts_
#define W_CLIP_OPEN clip_open_
#define W_WINDS_BACK winds_back_
#define W_WINDS_ON winds_on_
#define STOCK_TAPE_GO tape_go
#define STOCK_LOOP_IN loop_end_in
#define STOCK_LOOP_OUT loop_end_out
#define STOCK_LOOP_ARM loop_arm
#define STOCK_LOOP_SHOW loop_show
#define STOCK_TAPE_FOLLOW follow
#define STOCK_STOP_KEY stop_key
#define STOCK_INPUT_OFF_1 input_1
#define STOCK_INPUT_OFF_2 input_2
#define STOCK_INPUT_OFF_3 input_3
#define STOCK_EDITS_BUSY busy
#define STOCK_WAKE wake_keys
#define STOCK_SLEEP sleep_
#define STOCK_TAPE_SAVER saver
#define STOCK_NOTIFY notify
#include "../../../module/build_b87_tape_controls.cpp"

// The base's other units.
enum { PACKS = 10 };
static Op1fCard cards[PACKS];
static u32 calling;                                       // the slot whose frame function runs, plus 1
static u32 untold;
static const Op1fCard* capturing;
static int write_busy, ask_busy;
extern "C" int op1f_cards_slot(const Op1fCard* c) { for (int i = 0; i < PACKS; ++i) if (c == &cards[i]) return i * 7; return -1; }
extern "C" u32 op1f_cards_calling() { return calling; }
extern "C" u32 op1f_keeps_tape_untold() { return untold; }
extern "C" const Op1fCard* op1f_tape_capture_card(void) { return capturing; }
extern "C" int op1f_tape_write_busy(void) { return write_busy; }
extern "C" int op1f_tape_ask_busy(void) { return ask_busy; }

static int failures, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++failures; printf("FAIL line %d: %s   [%s]\n", __LINE__, #c, events.c_str()); } } while (0)

enum { NORMAL = 0x08000000, FRAMES = 15876000 };
static Op1fTapeControl control(unsigned what, unsigned place = 0, unsigned in = 0, unsigned out = 0) {
    Op1fTapeControl c = { sizeof(Op1fTapeControl), what, place, in, out, 0 };
    return c;
}
static int ask(int pack, unsigned what, unsigned place = 0, unsigned in = 0, unsigned out = 0) {
    Op1fTapeControl c = control(what, place, in, out);
    calling = (u32)pack * 7u + 1u;
    int r = op1f_tape_control(&cards[pack], &c);
    calling = 0;
    CHECK(masks_open == 0);
    return r;
}
static int state(int pack, unsigned* where = 0) { return op1f_tape_control_state(&cards[pack], where); }
static unsigned where(int pack) { unsigned p = 1; op1f_tape_control_state(&cards[pack], &p); return p; }
static void turn() { op1f_tape_controls_turn(); CHECK(masks_open == 0); }
static bool said_now(const char* words) { return !lines.empty() && lines.back().find(words) != std::string::npos; }

static void fresh() {                                     // a tape that stands at 100000, the loop off, nothing asked
    edits_busy = 0; transport_ = 0; op1f_tape_controls_block();   // what still runs comes to its end
    clip_open_ = 0; closes_early = false;
    for (int i = 0; i < PACKS; ++i) op1f_tape_control_end(&cards[i]);
    turn();
    memset(said, 0, sizeof said);
    for (int i = 0; i < PACKS; ++i) op1f_tape_control_end(&cards[i]);
    place_ = 100000 << 6; speed_ = 0; transport_ = 0; keys_ = 0; recording_ = 0; tape_ = 3; disk_ = 0; counts_ = 0; winds_back_ = winds_on_ = 0;
    loop_in_ = 88200; loop_out_ = 176400; loop_on_ = loop_armed_ = 0; edits_busy = 0; untold = 0; capturing = 0; write_busy = ask_busy = 0;
    op1f_tape_controls_block();
    wakes = 0; events.clear(); lines.clear();
}
static void plays(int speed = NORMAL) { transport_ = 2; speed_ = speed; keys_ = 8; }
static void records(int speed = NORMAL) { transport_ = 1; recording_ = clip_open_ = 1; speed_ = speed; keys_ = 3; op1f_tape_controls_block(); }

// One block of the tape: the base's call, the tape moved on, over the loop's return where it is armed; then the key thread,
// if it was woken. `ended_at`: where what was recorded ends, as the unit leaves it: BEHIND the place after the last block.
static double ended_at;
static int folded_64(long long p) {
    if (loop_on_ && loop_armed_) {
        long long in = (long long)loop_in_ << 6, out = (long long)loop_out_ << 6;
        while (p > out) p -= out - in;
        while (p < in) p += out - in;
    }
    return (int)p;
}
static void block() {
    static bool was;
    bool now = transport_ == 1;
    int woken = wakes;
    op1f_tape_controls_block();
    int step = speed_ >> 15;
    if ((now || was) && clip_open_) {
        long long end = (long long)place_ + step + (step < 0 ? 32 * 64 : -31 * 64);
        ended_at = folded_64(end) / 64.0;
    }
    was = now;
    if (!now) clip_open_ = 0;
    place_ = folded_64((long long)place_ + step);
    if (wakes != woken) turn();
}
static void blocks(int n) { while (n-- > 0) block(); }

static void refusals() {
    Op1fTapeControl c;
    // the ask itself
    struct { unsigned what, place, in, out; } bad[] = {
        { 0, 0, 0, 0 }, { 64, 0, 0, 0 }, { OP1F_TAPE_LOOP_ON | OP1F_TAPE_LOOP_OFF, 0, 0, 0 }, { OP1F_TAPE_GO | OP1F_TAPE_STOP, 0, 0, 0 },
        { OP1F_TAPE_END_TAKE | OP1F_TAPE_LOOP_ON, 0, 0, 0 }, { OP1F_TAPE_END_TAKE | OP1F_TAPE_STOP, 0, 0, 0 }, { OP1F_TAPE_GO, FRAMES + 1, 0, 0 },
        { OP1F_TAPE_GO, OP1F_TAPE_HERE, 0, 0 }, { OP1F_TAPE_END_TAKE, FRAMES + 1, 0, 0 }, { OP1F_TAPE_SET_LOOP, 0, 1000, 1127 },
        { OP1F_TAPE_SET_LOOP, 0, 2000, 1000 }, { OP1F_TAPE_SET_LOOP, 0, 1000, FRAMES + 1 }, { OP1F_TAPE_SET_LOOP | OP1F_TAPE_LOOP_OFF, 0, 2000, 1999 },
        { OP1F_TAPE_SET_LOOP | OP1F_TAPE_LOOP_OFF, 0, 0, FRAMES + 1 }, { OP1F_TAPE_SET_LOOP | OP1F_TAPE_LOOP_ON, 0, 0, 0 }, { OP1F_TAPE_SET_LOOP, 0, 0x80000000u, 0x80001000u },
        { OP1F_TAPE_SET_LOOP | OP1F_TAPE_GO, FRAMES + 1, 1000, 2000 } };
    fresh();
    for (auto& b : bad) { CHECK(ask(0, b.what, b.place, b.in, b.out) == OP1F_TAPE_CONTROL_REFUSED); CHECK(state(0) == OP1F_TAPE_CONTROL_NONE); }
    CHECK(events.empty() && wakes == 0);
    calling = 1;
    c = control(OP1F_TAPE_STOP); c.bytes = 20; CHECK(op1f_tape_control(&cards[0], &c) == OP1F_TAPE_CONTROL_REFUSED);
    c = control(OP1F_TAPE_GO); c.flags = 1; CHECK(op1f_tape_control(&cards[0], &c) == OP1F_TAPE_CONTROL_REFUSED);
    CHECK(op1f_tape_control(&cards[0], 0) == OP1F_TAPE_CONTROL_REFUSED);
    c = control(OP1F_TAPE_GO);
    CHECK(op1f_tape_control(&cards[1], &c) == OP1F_TAPE_CONTROL_REFUSED);        // another pack's frame function runs
    CHECK(op1f_tape_control(0, &c) == OP1F_TAPE_CONTROL_REFUSED);
    calling = 0;
    CHECK(op1f_tape_control(&cards[0], &c) == OP1F_TAPE_CONTROL_REFUSED);        // from no frame function
    Op1fTapeControl longer[2] = { control(OP1F_TAPE_GO, 5), control(0) };
    longer[0].bytes = 48; calling = 1;
    CHECK(op1f_tape_control(&cards[0], longer) == 0);                            // a later base's longer record
    calling = 0; turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE);

    // what the unit is at, at the take and again at the turn: each {set it, the answer to GO, LOOP_OFF, END_TAKE now, STOP}
    struct Now { void (*set)(); int go, loop, end, stop; };
    Now all[] = {
        { [] { disk_ = 1; }, -8, -8, -8, -8 },
        { [] { tape_ = -1; }, -8, -8, -8, -8 },
        { [] { transport_ = 3; }, -3, -3, -3, -3 },
        { [] { winds_back_ = 1; }, -3, -3, -3, -3 },
        { [] { winds_on_ = 1; }, -3, -3, -3, -3 },
        { [] { ask_busy = 1; }, -2, -2, 0, -2 },
        { [] { untold = 1; }, -2, -2, 0, -2 },
        { [] { capturing = &cards[5]; }, -2, -2, 0, -2 },
        { [] { write_busy = 1; }, -2, -2, 0, -2 },
        { [] { counts_ = 1; }, -4, -4, -5, 0 },
        { [] { transport_ = 2; }, -4, -4, -5, 0 },        // a recording that has just ended: its last block is still to come
        { [] {}, -4, -4, 0, 0 },
    };
    unsigned asks[] = { OP1F_TAPE_GO, OP1F_TAPE_LOOP_OFF, OP1F_TAPE_END_TAKE, OP1F_TAPE_STOP };
    for (auto& n : all) {
        int want[] = { n.go, n.loop, n.end, n.stop };
        for (int k = 0; k < 4; ++k) {
            fresh(); records(); n.set();
            CHECK(ask(0, asks[k], asks[k] == OP1F_TAPE_END_TAKE ? OP1F_TAPE_HERE : 0) == want[k]);
            if (want[k]) { CHECK(state(0) == OP1F_TAPE_CONTROL_NONE); CHECK(wakes == 0); turn(); CHECK(events.empty()); CHECK(lines.size() == 1); }
            // at the turn: taken while all was well (a GO and the loop: a tape that plays), then this came about
            fresh();
            if (k < 2) plays(); else records();
            CHECK(ask(0, asks[k], asks[k] == OP1F_TAPE_END_TAKE ? OP1F_TAPE_HERE : 0) == 0);
            CHECK(state(0) == OP1F_TAPE_CONTROL_WAITING && wakes == 1);
            if (k < 2) records();
            n.set(); events.clear(); turn();
            if (want[k]) { CHECK(state(0) == want[k]); CHECK(events.empty()); CHECK(where(0) == 0xffffffffu); }
            else { op1f_tape_controls_block(); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE); }
        }
    }
    fresh();
    CHECK(ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE) == OP1F_TAPE_CONTROL_NOT_RECORDING);
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 200000) == OP1F_TAPE_CONTROL_NOT_RECORDING);
    CHECK(ask(0, OP1F_TAPE_STOP) == OP1F_TAPE_CONTROL_STANDS);
    plays();
    CHECK(ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE) == OP1F_TAPE_CONTROL_NOT_RECORDING);
    CHECK(events.empty());
    // the pack's own capture does not stand in its way
    capturing = &cards[0]; CHECK(ask(0, OP1F_TAPE_GO, 7) == 0); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE);
    // the unit's own edits at work: at the turn, a GO and the loop only
    fresh(); plays(); edits_busy = 1;
    CHECK(ask(0, OP1F_TAPE_GO, 7) == 0); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_BUSY && events.empty());
    CHECK(ask(0, OP1F_TAPE_SET_LOOP, 0, 0, 128) == 0); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_BUSY && events.empty());
    // another tape loaded between the take and the turn
    fresh(); CHECK(ask(0, OP1F_TAPE_GO, 7) == 0); tape_ = 4; turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_LEFT && events.empty());
    // a loop with no ends
    fresh(); loop_in_ = loop_out_ = 500; CHECK(ask(0, OP1F_TAPE_LOOP_ON) == OP1F_TAPE_CONTROL_REFUSED);
    CHECK(ask(0, OP1F_TAPE_LOOP_ON | OP1F_TAPE_SET_LOOP, 0, 0, 128) == 0); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE);
    fresh(); CHECK(ask(0, OP1F_TAPE_LOOP_ON) == 0); loop_in_ = loop_out_; turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_REFUSED && events.empty());
    // a refusal said once, until another comes
    fresh();
    ask(0, OP1F_TAPE_STOP); ask(0, OP1F_TAPE_STOP); CHECK(lines.size() == 1 && said_now("stands already"));
    ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE); CHECK(lines.size() == 2 && said_now("no recording runs"));
    ask(0, OP1F_TAPE_STOP); CHECK(lines.size() == 3);
}

static void moves() {
    fresh();
    CHECK(ask(0, OP1F_TAPE_GO, 441017) == 0); CHECK(state(0) == OP1F_TAPE_CONTROL_WAITING && where(0) == 0xffffffffu && events.empty());
    turn(); CHECK(events == "go 441017;sleep 0 2;"); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE && where(0) == 441017);
    CHECK(lines.size() == 1 && lines[0] == "tape control: 'pack0' moves the tape: to 441017");
    turn(); CHECK(events == "go 441017;sleep 0 2;");      // once
    CHECK(ask(0, OP1F_TAPE_GO, 0) == 0); turn(); CHECK(where(0) == 0 && lines.size() == 1);   // the first of each pack is said
    CHECK(ask(0, OP1F_TAPE_GO, FRAMES) == 0); turn(); CHECK(where(0) == FRAMES);
    op1f_tape_control_end(&cards[0]); CHECK(state(0) == OP1F_TAPE_CONTROL_NONE);

    fresh();                                              // the loop: the ends, the switch, each alone
    CHECK(ask(0, OP1F_TAPE_SET_LOOP, 0, 1000, 1128) == 0); turn();
    CHECK(events == "in 1000;out 1128;arm;save;show;"); CHECK(loop_in_ == 1000 && loop_out_ == 1128 && !loop_on_ && !loop_armed_);
    CHECK(state(0) == OP1F_TAPE_CONTROL_DONE && where(0) == 0xffffffffu);
    CHECK(said_now("'pack0' sets the loop: 1000 to 1128, off"));
    events.clear(); CHECK(ask(0, OP1F_TAPE_LOOP_ON) == 0); turn(); CHECK(events == "arm;save;show;");
    CHECK(loop_on_ && !loop_armed_ && place_ == 100000 << 6);                    // the tape stands outside: not moved, the return not armed
    CHECK(ask(0, OP1F_TAPE_SET_LOOP, 0, 88200, FRAMES - 1) == 0); turn(); CHECK(loop_on_ == 1 && loop_armed_);   // the switch as it was
    events.clear(); CHECK(ask(0, OP1F_TAPE_LOOP_OFF) == 0); turn(); CHECK(events == "arm;save;show;");
    CHECK(!loop_on_ && !loop_armed_ && loop_in_ == 88200 && loop_out_ == FRAMES - 1);   // the ends stay
    CHECK(ask(0, OP1F_TAPE_LOOP_ON | OP1F_TAPE_SET_LOOP | OP1F_TAPE_GO, 5000, 5000, 9000) == 0); events.clear(); turn();
    CHECK(events == "in 5000;out 9000;arm;save;show;go 5000;sleep 0 2;"); CHECK(loop_on_ && where(0) == 5000);
    CHECK(ask(0, OP1F_TAPE_LOOP_OFF | OP1F_TAPE_SET_LOOP, 0, 6000, 7000) == 0); turn(); CHECK(!loop_on_ && loop_in_ == 6000);
    fresh(); loop_on_ = 1;                                // any loop a tape holds given back, switched off: one never set, one at the tape's end
    CHECK(ask(0, OP1F_TAPE_LOOP_OFF | OP1F_TAPE_SET_LOOP, 0, 0, 0) == 0); turn(); CHECK(loop_in_ == 0 && loop_out_ == 0 && !loop_on_ && !loop_armed_);
    CHECK(ask(0, OP1F_TAPE_LOOP_OFF | OP1F_TAPE_SET_LOOP, 0, FRAMES, FRAMES) == 0); turn(); CHECK(loop_in_ == FRAMES && loop_out_ == FRAMES && !loop_on_);
    CHECK(ask(0, OP1F_TAPE_LOOP_ON | OP1F_TAPE_SET_LOOP, 0, 6199200, FRAMES) == 0); turn(); CHECK(loop_out_ == FRAMES && loop_on_ && !loop_armed_);
    CHECK(bare_loop == 0);

    fresh();                                              // two packs at once
    CHECK(ask(0, OP1F_TAPE_GO, 1) == 0); CHECK(ask(1, OP1F_TAPE_GO, 2) == OP1F_TAPE_CONTROL_BUSY); CHECK(ask(1, OP1F_TAPE_LOOP_ON) == OP1F_TAPE_CONTROL_BUSY);
    CHECK(ask(0, OP1F_TAPE_GO, 3) == 0);                  // its own that waits: replaced
    turn(); CHECK(events == "go 3;sleep 0 2;"); CHECK(ask(1, OP1F_TAPE_GO, 2) == 0); turn(); CHECK(where(1) == 2 && where(0) == 3);
    CHECK(ask(0, OP1F_TAPE_GO, 9) == 0); events.clear(); op1f_tape_control_end(&cards[0]); turn(); CHECK(events.empty() && state(0) == 0);   // withdrawn
    fresh();                                              // the base keeps eight packs' states
    for (int i = 0; i < 8; ++i) { CHECK(ask(i, OP1F_TAPE_GO, i) == 0); turn(); }
    CHECK(ask(8, OP1F_TAPE_GO, 8) == OP1F_TAPE_CONTROL_REFUSED); CHECK(ask(3, OP1F_TAPE_GO, 33) == 0); turn(); CHECK(where(3) == 33 && where(7) == 7);
    op1f_tape_control_end(&cards[2]); CHECK(ask(8, OP1F_TAPE_GO, 8) == 0); turn(); CHECK(where(8) == 8 && state(2) == 0);
    CHECK(state(9) == 0 && op1f_tape_control_state(0, 0) == 0);
    op1f_tape_control_end(0); op1f_tape_control_end(&cards[9]);
}

// A recording ended at a place: the tape's model runs until it is over. How far before the place it ended, in frames.
static double end_at(unsigned at, int most) {
    size_t before = lines.size();
    CHECK(ask(0, OP1F_TAPE_END_TAKE, at) == 0);
    for (int n = 0; n < most && transport_ == 1; ++n) block();
    CHECK(transport_ == 2 && keys_ == 8 && !recording_);
    blocks(3); turn();
    CHECK(state(0) == OP1F_TAPE_CONTROL_DONE);
    double off = speed_ < 0 ? ended_at - at : at - ended_at;
    int told = (int)where(0) - (int)ended_at;             // the state says the same place, whole frames
    CHECK(told == 0);
    CHECK(lines.size() == before + 1 && said_now("ended the recording at"));
    return off;
}

static void ends() {
    int speeds[] = { NORMAL, NORMAL / 2, NORMAL / 4, NORMAL / 13, NORMAL / 40, NORMAL * 2, NORMAL * 3 / 2, NORMAL + 12345678, NORMAL / 3, NORMAL / 100 * 97 };
    double worst = 0, over = 0;
    srand(88);
    for (int speed : speeds)
        for (int way = 1; way >= -1; way -= 2)
            for (int n = 0; n < 60; ++n) {
                fresh(); records(speed * way);
                closes_early = n % 6 == 5;
                const int step = speed >> 15;
                blocks(3 + rand() % 40);
                place_ = place_ + rand() % 64;
                const int here = place_ >> 6, far = 3 * step / 64 + 40 + rand() % 3000;
                double off = end_at((unsigned)(here + way * far), 200000);
                if (closes_early) { CHECK(off >= 0 && off < (step > 32 * 64 ? step / 32.0 : 64)); continue; }   // two blocks
                if (off < over) over = off;
                double most = step / 64.0 > 64 ? step / 64.0 : 64;                   // what the docs promise: under 64 frames, on a faster tape under a block
                if (step < 64 * 64) CHECK(off < 64);
                if (off / most > worst) worst = off / most;
            }
    CHECK(over >= 0); CHECK(worst <= 1.0 && worst > 0.9);
    if (verbose) printf("ends: %f to %f of a block before the place\n", over, worst);

    for (int way = 1; way >= -1; way -= 2)                // over the loop's return, in short loops and long ones
        for (int n = 0; n < 400; ++n) {
            fresh();
            int length = n & 1 ? 128 + rand() % 300 : 1000 + rand() % 90000;
            loop_in_ = 50000 + rand() % 1000; loop_out_ = loop_in_ + length; loop_on_ = loop_armed_ = 1;
            place_ = (loop_in_ + rand() % length) << 6;
            records(NORMAL * way);
            blocks(rand() % 50);
            unsigned at = (unsigned)(loop_in_ + rand() % (length + 1));
            size_t before = lines.size();
            double ahead = way > 0 ? at - place_ / 64.0 : place_ / 64.0 - at;
            if (ahead < 0) ahead += length;
            CHECK(ask(0, OP1F_TAPE_END_TAKE, at) == 0);
            for (int k = 0; k < 3000 && transport_ == 1; ++k) block();
            CHECK(transport_ == 2);
            blocks(3); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE && lines.size() == before + 1);
            double off = way > 0 ? at - ended_at : ended_at - at;
            if (off < 0) off += length;
            if (ahead >= 4 * 64) CHECK(off < 64);         // one taken later than that ends where it can
        }

    fresh(); records();                                   // now
    CHECK(ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE) == 0); CHECK(wakes == 1); turn(); block(); turn();
    CHECK(events == "follow 8;" && transport_ == 2); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE);
    CHECK(said_now("tape control: 'pack0' ended the recording at "));

    fresh(); records(); blocks(20);                       // behind the tape, and past the loop's return
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 100000) == OP1F_TAPE_CONTROL_NEVER); CHECK(transport_ == 1);
    loop_on_ = loop_armed_ = 1; CHECK(ask(0, OP1F_TAPE_END_TAKE, 100000) == 0); op1f_tape_control_end(&cards[0]);
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 176401) == OP1F_TAPE_CONTROL_NEVER); CHECK(ask(0, OP1F_TAPE_END_TAKE, 88199) == OP1F_TAPE_CONTROL_NEVER);
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 176400) == 0); blocks(5);
    loop_out_ = 150000; blocks(1);                        // the loop changed meanwhile: it will not come there
    turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_NEVER && transport_ == 1); CHECK(events.empty());

    fresh(); records();                                   // moved, then withdrawn
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 110000) == 0); blocks(10); CHECK(ask(0, OP1F_TAPE_END_TAKE, 130000) == 0);
    blocks(300); CHECK(transport_ == 1 && state(0) == OP1F_TAPE_CONTROL_WAITING); op1f_tape_control_end(&cards[0]); CHECK(state(0) == 0);
    blocks(300); CHECK(transport_ == 1 && events.empty() && lines.empty());

    fresh(); records();                                   // the owner's STOP before the place: the frame call wakes the key thread
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 130000) == 0); wakes = 0; op1f_tape_controls_frame(); CHECK(wakes == 0);   // while it waits: nothing
    transport_ = 0; recording_ = 0; op1f_tape_controls_frame(); CHECK(wakes == 1); turn();
    CHECK(state(0) == OP1F_TAPE_CONTROL_NOT_RECORDING && events.empty());
    for (int k = 0; k < 2; ++k) {                         // another tape, or the disk mode: the same, whatever the transport's word says
        fresh(); records(); CHECK(ask(0, OP1F_TAPE_END_TAKE, 130000) == 0); wakes = 0;
        if (k) disk_ = 1; else tape_ = 4;
        op1f_tape_controls_frame(); CHECK(wakes == 1); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_LEFT && events.empty());
    }

    fresh(); records();                                   // it ended and another began before the key thread looked: that one runs on
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 130000) == 0); transport_ = 0; blocks(2); records(); blocks(2);
    turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_NOT_RECORDING && transport_ == 1 && events.empty() && said_now("another one runs"));
    fresh(); transport_ = 1; recording_ = 1; speed_ = NORMAL; keys_ = 3;          // one the audio has not seen a block of yet
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 110000) == 0); blocks(400); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE);
    fresh(); records(); blocks(50); transport_ = 0; blocks(3);                    // an end and a stop before its first block: not the end of the one before
    for (unsigned what : { (unsigned)OP1F_TAPE_END_TAKE, (unsigned)OP1F_TAPE_STOP }) {
        place_ = 5000000 << 6; transport_ = 1; recording_ = 1; keys_ = 3;
        CHECK(ask(0, what, OP1F_TAPE_HERE) == 0); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE && where(0) == 5000000 && said_now("at 5000000"));
        transport_ = 0; recording_ = 0; op1f_tape_controls_block();
    }
    fresh(); records(); blocks(30); edits_busy = 1;       // another recording begun while the ended one's clip is made: the place is the ended one's
    CHECK(ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE) == 0); turn(); blocks(2);
    { const int told = (int)ended_at; records(); blocks(20); edits_busy = 0; turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE && (int)where(0) == told && transport_ == 1); }

    fresh(); records();                                   // two packs' ends: the first place counts, one line
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 120000) == 0); CHECK(ask(1, OP1F_TAPE_END_TAKE, 110000) == 0); blocks(400); turn();
    CHECK(state(1) == OP1F_TAPE_CONTROL_DONE); op1f_tape_controls_frame(); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_NOT_RECORDING);
    CHECK(events == "follow 8;"); CHECK(where(1) > 110000 - 64 && where(1) <= 110000);
    fresh(); records();                                   // and at the same place
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 110000) == 0); CHECK(ask(1, OP1F_TAPE_END_TAKE, 110000) == 0); blocks(400); turn();
    CHECK(state(0) == OP1F_TAPE_CONTROL_DONE && state(1) == OP1F_TAPE_CONTROL_NOT_RECORDING && events == "follow 8;");

    fresh(); records(); counts_ = 1;                      // one that counts in: an end with a place waits
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 100010) == 0); op1f_tape_controls_block(); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_WAITING);
    counts_ = 0; blocks(8); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE);

    for (int way = 1; way >= -1; way -= 2) {              // one that has not set off: any place, and the way it goes decides
        fresh(); records(0); CHECK(ask(0, OP1F_TAPE_END_TAKE, 95000) == 0); CHECK(ask(1, OP1F_TAPE_END_TAKE, 105000) == 0);
        op1f_tape_controls_block(); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_WAITING && state(1) == OP1F_TAPE_CONTROL_WAITING && events.empty());
        speed_ = NORMAL * way; blocks(1); turn();
        CHECK(state(way > 0 ? 0 : 1) == OP1F_TAPE_CONTROL_NEVER && state(way > 0 ? 1 : 0) == OP1F_TAPE_CONTROL_WAITING && events.empty());
        blocks(200); turn(); CHECK(state(way > 0 ? 1 : 0) == OP1F_TAPE_CONTROL_DONE);
        CHECK(way > 0 ? where(1) > 105000 - 64 && where(1) <= 105000 : where(0) >= 95000 && where(0) < 95000 + 64);
    }

    fresh(); records(); keys_ = 6;                        // begun with the input's key
    CHECK(ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE) == 0); turn(); block(); turn(); CHECK(events == "input1 2;input2;input3 2;follow 8;");
    fresh(); records(); keys_ = 4;                        // REC held while the tape played
    CHECK(ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE) == 0); turn(); CHECK(events == "follow 8;");

    fresh(); records(); edits_busy = 1;                   // DONE once the unit's edits are through
    CHECK(ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE) == 0); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_WAITING && transport_ == 2);
    CHECK(ask(0, OP1F_TAPE_GO, 0) == OP1F_TAPE_CONTROL_BUSY);                    // its own ask at work stands in the way
    for (int i = 0; i < 5; ++i) { wakes = 0; op1f_tape_controls_frame(); CHECK(wakes == 1); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_WAITING); }
    CHECK(lines.size() == 1);                             // the BUSY above alone
    edits_busy = 0; block(); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE && events == "follow 8;");
    fresh(); records(); edits_busy = 1;                   // and for a second at most
    CHECK(ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE) == 0); turn();
    for (int i = 0; i < 60; ++i) { op1f_tape_controls_frame(); turn(); }
    CHECK(state(0) == OP1F_TAPE_CONTROL_DONE);
    fresh(); records(); edits_busy = 1;                   // the second counts from its end, not from the ask
    CHECK(ask(0, OP1F_TAPE_END_TAKE, 130000) == 0);
    for (int i = 0; i < 200; ++i) op1f_tape_controls_frame();
    blocks(480); turn(); CHECK(transport_ == 2 && state(0) == OP1F_TAPE_CONTROL_WAITING); edits_busy = 0; turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE);
    fresh(); records(); edits_busy = 1;                   // ended by its pack while it is at work: the recording is over, the state NONE
    CHECK(ask(0, OP1F_TAPE_END_TAKE, OP1F_TAPE_HERE) == 0); turn(); op1f_tape_control_end(&cards[0]); edits_busy = 0; block(); turn();
    CHECK(state(0) == OP1F_TAPE_CONTROL_NONE && transport_ == 2 && said_now("ended the recording"));
}

static void stops() {
    struct { int keys; const char* did; } all[] = {
        { 8, "stop 0 in 8;" }, { 7, "stop 0 in 7;" }, { 3, "stop 0 in 3;" }, { 6, "stop 0 in 6;" },
        { 4, "follow 8;stop 0 in 8;" }, { 2, "follow 8;stop 0 in 8;" }, { 1, "follow 8;stop 0 in 8;" }, { 0, "follow 8;stop 0 in 8;" } };
    for (auto& a : all) {
        fresh(); records(); keys_ = a.keys; blocks(10);
        CHECK(ask(0, OP1F_TAPE_STOP, 77) == 0); turn(); block(); turn();
        CHECK(events == a.did); CHECK(transport_ == 0 && keys_ == 0);           // STOP let go
        CHECK(state(0) == OP1F_TAPE_CONTROL_DONE); CHECK(said_now(", a recording with it"));
    }
    fresh(); records(); blocks(100); CHECK(ask(0, OP1F_TAPE_STOP) == 0); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_WAITING);   // its last block is still to come
    blocks(2); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE && where(0) == (unsigned)ended_at && where(0) == 100000 + 101 * 64 - 31);
    fresh(); plays(); CHECK(ask(0, OP1F_TAPE_STOP) == 0); turn(); CHECK(where(0) == 100000 && lines.size() == 1);
    CHECK(lines[0] == "tape control: 'pack0' stopped the tape at 100000");
    fresh(); records(); counts_ = 1; CHECK(ask(0, OP1F_TAPE_STOP) == 0); turn(); block(); turn(); CHECK(where(0) == 100000 && said_now("at 100000"));   // counting in: nothing recorded
    fresh(); records(); blocks(10); CHECK(ask(0, OP1F_TAPE_STOP) == 0); transport_ = 0; blocks(2);   // another recording by the time it runs: that one's end
    place_ = 5000000 << 6; records(); blocks(5); turn(); blocks(2); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_DONE && where(0) == (unsigned)ended_at && where(0) > 5000000);
    fresh(); plays(); CHECK(ask(0, OP1F_TAPE_STOP) == 0); transport_ = 0; turn();   // the owner was first: the key's function would rewind
    CHECK(state(0) == OP1F_TAPE_CONTROL_STANDS && events.empty());
    fresh(); records(); CHECK(ask(0, OP1F_TAPE_END_TAKE, 130000) == 0); CHECK(ask(1, OP1F_TAPE_STOP) == 0);   // over another's waiting end
    turn(); block(); turn(); CHECK(state(1) == OP1F_TAPE_CONTROL_DONE); turn(); CHECK(state(0) == OP1F_TAPE_CONTROL_NOT_RECORDING);
}

int main() {
    for (int i = 0; i < PACKS; ++i) { memset(&cards[i], 0, sizeof cards[i]); snprintf(cards[i].name, 16, "pack%d", i); }
    refusals();
    memset(looped_said, 0, sizeof looped_said); memset(moved_said, 0, sizeof moved_said);
    moves();
    ends();
    stops();
    CHECK(waited_masked == 0);                            // nothing that may wait was called under the mask
    CHECK(op1f_tape_control_1 == 1);
    printf("tape controls host test: %s, %d checks, %d failures\n", failures ? "FAILED" : "ok", checks, failures);
    return failures ? 1 : 0;
}
