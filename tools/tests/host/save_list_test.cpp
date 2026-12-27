// Host test of the room made early in the unit's list of what can be saved (module/build_b86_save_list.cpp, base 86).
// The unit is a small model: its heap (blocks at the unit's own addresses, taken and given back; one given back holds
// nothing to read), the list in one of them (what joins a full list moves it to a bigger block, as the firmware does), the
// background worker (at rest, or in the middle of a save, when it goes on through the block it began with) and the disk
// mode. A worker that reads a block given back is the stop the part is there against. What another thread does while the
// part waits for the heap is a case's `meanwhile`; one of them is a joining that is only half done when the part goes on:
// the firmware reads the list's end before it asks the heap for the bigger block, and its first entry after. An address the part has no business with, a block given back twice, or
// a call with the interrupts off ends the test. Built with OP1F_BEFORE it is the unit without the part. For a 32-bit target:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/save_list_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_save_list.py runs it.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

typedef unsigned int u32;

enum { AT_REST = 0, IN_A_SAVE = 1 };
enum { KEPT = 0x84934f7c, FRAME = 0x84934fa0, BLOCKS = 0x8c200000, APART = 0x4000, BLOCKS_MOST = 1280, WORDS = 1024 };
struct Unit {
    u32 first, end, top, made;               // the list's three words, and whether it is there
    int worker;                              // AT_REST, IN_A_SAVE
    u32 walks, walks_to;                     // where the worker is in the block it began with
    u32 name, rests_in, rests_for, kept;     // what the worker's task shows
    u32 disk;                                // the disk mode
    u32 ready;                               // a bit for each priority that has a thread ready to run
    int blind;                               // the part sees no thread ready
    unsigned largest;                        // the heap's largest free piece
    int taken, given;                        // the part's blocks
    int masked;                              // the interrupts are off
    int masked_words;                        // entries copied with them off
    int stopped;                             // the unit stopped
    void (*meanwhile)();                     // what another thread does while the part waits for the heap
};
static Unit u;
static u32 heap[BLOCKS_MOST][WORDS];         // the blocks' words
static u32 held[BLOCKS_MOST];                // a block's words, 0 when it is given back
static int blocks;
static u32 joined;                           // the entries made so far: each its own number
static char lines[8][320];
static int said;

static void wrong(const char* what, u32 a) { printf("%s 0x%08x\n", what, a); exit(3); }
static u32 block_of(u32 a) { return (a - (u32)BLOCKS) / (u32)APART; }
static u32* word_at(u32 a) {                                     // a word of a block that is held
    u32 b = block_of(a), w = ((a - (u32)BLOCKS) % (u32)APART) >> 2;
    if (a < (u32)BLOCKS || (a & 3u) || b >= (u32)blocks || w >= held[b]) return 0;
    return &heap[b][w];
}
static u32 take(u32 bytes) {
    if (blocks == BLOCKS_MOST || bytes > sizeof heap[0] || (bytes & 3u)) wrong("a block of so many bytes:", bytes);
    held[blocks] = bytes >> 2;
    return (u32)BLOCKS + (u32)APART * (u32)blocks++;
}
static void give(u32 a) {
    u32 b = block_of(a);
    if (a != (u32)BLOCKS + (u32)APART * b || b >= (u32)blocks || !held[b]) wrong("given back, and no block that is held:", a);
    held[b] = 0;
}

// The firmware's side of the list.
static u32 entries_now() { return (u.end - u.first) >> 2; }
static u32 places_now() { return (u.top - u.first) >> 2; }
static u32 joins_end;                        // what a joining in its middle keeps: the list's end as it was
static void join_begins() { joins_end = u.end; }
static void join_ends() {                                        // a full list's joining from where it has its block
    u32 n = (joins_end - u.first) >> 2, more = places_now() + (places_now() >> 1), to = take(more << 2);
    if (n > more) { u.stopped = 1; return; }                      // the list went elsewhere: from its new start to its old end
    for (u32 i = 0; i < n; ++i) {
        u32* w = word_at(u.first + 4u * i);
        if (!w) { u.stopped = 1; return; }
        *word_at(to + 4u * i) = *w;
    }
    *word_at(to + 4u * n) = ++joined;
    give(u.first);
    u.first = to;
    u.end = to + 4u * n + 4u;
    u.top = to + 4u * more;
}
static void join() {
    if (u.end == u.top) { join_begins(); join_ends(); return; }
    *word_at(u.end) = ++joined;
    u.end += 4u;
}
static void leave() { u.end -= 4u; }
static void save_begins() { u.worker = IN_A_SAVE; u.walks = u.first; u.walks_to = u.end; }
static void save_ends() {                                        // the rest of the worker's way through the list
    for (; u.walks != u.walks_to; u.walks += 4u) if (!word_at(u.walks)) u.stopped = 1;
    u.worker = AT_REST;
}
static int in_order() {                                          // every entry there, once, in the order they joined
    for (u32 i = 0; i < entries_now(); ++i) { u32* w = word_at(u.first + 4u * i); if (!w || *w != i + 1u) return 0; }
    return u.end <= u.top;
}

// The part's side.
static u32 read_word(u32 a) {
    switch (a) {
    case 0x84d21090u: return u.made;
    case 0x84d2109cu: return u.first;
    case 0x84d210a0u: return u.end;
    case 0x84d210a4u: return u.top;
    case 0x84d25bccu: return u.disk;
    case 0x11802f34u: return u.blind ? 1u << 2 : u.ready;
    case 0x849350d0u: return u.kept;
    case 0x849350d0u + 52u: return u.name;
    case KEPT + 0xacu: return u.worker == AT_REST ? u.rests_in : 0x8c0a1234u;
    case KEPT + 0x18u: return FRAME;
    case FRAME + 4u: return u.worker == AT_REST ? u.rests_for : 0x8fca1eb0u;
    }
    u32* w = word_at(a);
    if (!w) wrong("read where the part has no business:", a);
    return *w;
}
static void write_word(u32 a, u32 v) {
    if (!u.masked) wrong("written with the interrupts on:", a);
    if (a == 0x84d2109cu) { u.first = v; return; }
    if (a == 0x84d210a0u) { u.end = v; return; }
    if (a == 0x84d210a4u) { u.top = v; return; }
    u32* w = word_at(a);
    if (!w) wrong("written where the part has no business:", a);
    ++u.masked_words;
    *w = v;
}
static void not_masked(const char* what) { if (u.masked) wrong(what, 0); }
static void* part_takes(u32 bytes) {
    not_masked("a block asked for with the interrupts off:");
    ++u.taken;
    u32 a = take(bytes);
    if (u.meanwhile) { void (*now)() = u.meanwhile; u.meanwhile = 0; now(); }
    return (void*)a;
}
static void part_gives(void* memory) { not_masked("a block given back with the interrupts off:"); ++u.given; give((u32)memory); }
extern "C" unsigned op1f_heap_room(unsigned* largest);
extern "C" void op1f_log(int level, const char* file, int line, const char* format, ...) {
    not_masked("a line with the interrupts off:");
    (void)level; (void)file; (void)line;
    va_list more;
    va_start(more, format);
    vsnprintf(lines[said < 7 ? said : 7], sizeof lines[0], format, more);
    va_end(more);
    ++said;
}

#define RD32(a) read_word(a)
#define WR32(a, v) write_word(a, v)
#define MASK_OFF(mask) (mask = 1u, u.masked = 1)
#define MASK_ON(mask) (u.masked = mask ? 0 : 1)
#define STOCK_NEW part_takes
#define STOCK_FREE part_gives
#if defined(_MSC_VER)
#define asm(name)                                                // a name for the linker: this one program needs none
#endif
#include "../../../module/build_b86_save_list.cpp"
extern "C" unsigned op1f_heap_room(unsigned* largest) { not_masked("the heap's room asked with the interrupts off:"); *largest = u.largest; return u.largest; }

static int failures;
static void check(int ok, const char* name) {
    printf("check %s: %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) { ++failures; printf("  %u of %u, blocks %d taken %d given, %d lines, the last: %s\n", entries_now(), places_now(), u.taken, u.given, said, said ? lines[said < 8 ? said - 1 : 7] : ""); }
}

static void start(u32 entries, u32 room) {                       // a new start of the unit
    memset(&u, 0, sizeof u);
    memset(&at, 0, sizeof at);
    memset(lines, 0, sizeof lines);
    memset(held, 0, sizeof held);
    said = 0;
    blocks = 0;
    joined = 0;
    u.first = u.end = take(room << 2);
    u.top = u.first + (room << 2);
    for (u32 i = 0; i < entries; ++i) join();
    u.made = 1;
    u.kept = KEPT;
    u.name = 0x6f576742u;
    u.rests_in = 0x8c04fea2u;
    u.rests_for = 0x8d4eadfeu;
    u.largest = 14u << 20;
    u.ready = 1u << 2 | 1u;                                       // the display thread itself, and the idle one
}
static void frames(int n) {
    for (int i = 0; i < n; ++i) {
#ifndef OP1F_BEFORE
        op1f_save_list_frame();
#endif
    }
}
static int held_blocks() { int n = 0; for (int i = 0; i < blocks; ++i) n += held[i] != 0; return n; }
static int untouched(u32 entries, u32 places) {                  // the list as it was, and no block of the part's kept
    return u.first == (u32)BLOCKS && entries_now() == entries && places_now() == places && in_order() && u.taken == u.given && held_blocks() == 1 && !u.stopped;
}
static int moved(u32 entries, u32 places) {                      // the list in a block of the part's, the old one given back
    return u.first != (u32)BLOCKS && entries_now() == entries && places_now() == places && in_order() && u.taken == u.given && held_blocks() == 1 && !u.stopped;
}
static int line_is(const char* words) { return said == 1 && strcmp(lines[0], words) == 0; }

static void one_joins() { join(); }
static void one_leaves() { leave(); }
static void the_last_leaves() { leave(); --joined; }              // and the next to join has its number
static void one_leaves_one_joins() { leave(); --joined; join(); }
static void three_join() { join(); join(); join(); }              // the list of 92 of 94 moves by itself
static void worker_wakes() { save_begins(); }
static void disk_opens() { u.disk = 1; }
enum { KEYS = 5, NEXT_ABOVE = 3 };                               // the key thread's priority; the first above the display thread's
static void keys_begin_a_join() { join_begins(); u.ready |= 1u << KEYS; }   // it waited for the heap's lock, which is given now
static void keys_go_on() { join_ends(); u.ready &= ~(1u << KEYS); }
static void one_is_ready() { u.ready |= 1u << NEXT_ABOVE; }

int main() {
    start(92, 94);
    frames(200);
    check(moved(92, 140) && u.masked_words == 92 && line_is("save list: moved in a quiet moment, 92 of 94 before, 92 of 140 now (frame 31)"),
          "a start with 92 of 94: 92 of 140 within a second, the same entries in the same order, the old block given back, one line");

    start(93, 94);
    frames(200);
    save_begins();
    join();
    join();                                                      // the finger sequencer's first use
    save_ends();
    check(!u.stopped && in_order(), "a full list, a long save, and the finger sequencer's first use: the unit goes on");
    start(92, 94);
    frames(200);
    save_begins();
    for (int i = 0; i < 4; ++i) join();
    save_ends();
    check(!u.stopped && in_order(), "both sequencers' first use in one long save: the unit goes on");

    int all = 1;
    for (u32 n = 79; n <= 94; ++n) {
        start(n, 94);
        frames(200);
        all = all && moved(n, n + 48u) && said == 1;
        save_begins();
        for (int i = 0; i < 48; ++i) join();                      // as many more as it has places for
        all = all && held_blocks() == 1;
        save_ends();
        all = all && !u.stopped && in_order();
    }
    check(all, "79 to 94 entries of 94: each list gets 48 free places, and takes 48 more without a move");
    all = 1;
    for (u32 n = 60; n <= 78; ++n) { start(n, 94); frames(200); all = all && untouched(n, 94) && u.taken == 0 && said == 1; }
    start(96, 141);
    frames(200);
    check(all && untouched(96, 141) && u.taken == 0 && line_is("save list: 96 of 141, room enough: left as it is (frame 31)"),
          "16 places free or more, or a pack that made the room: left as it is");
    start(300, 301);
    frames(200);
    check(untouched(300, 301) && u.taken == 0 && line_is("save list: 300 of 301, too long to move: left as it is (frame 31)"), "a list too long for a short stretch: left as it is");

    start(92, 94);
    save_begins();
    frames(100);
    int before = untouched(92, 94) && u.taken == 0 && said == 0;
    save_ends();
    frames(30);
    before = before && u.taken == 0;
    frames(1);
    check(before && moved(92, 140) && said == 1, "a busy worker: nothing until it rested in thirty frames in a row");
    start(92, 94);
    for (int i = 0; i < 40; ++i) { frames(29); save_begins(); frames(1); save_ends(); }
    check(untouched(92, 94) && u.taken == 0 && said == 0, "a worker that rests twenty-nine frames at a time: nothing yet");
    start(92, 94);
    save_begins();
    frames(37000);
    int gave_up = untouched(92, 94) && line_is("save list: no quiet moment in 36000 frames: left as it is, 92 of 94");
    save_ends();
    frames(5000);
    check(gave_up && untouched(92, 94) && u.taken == 0 && said == 1, "a worker that never rests: given up after 36000 frames with one line, and nothing later");

    start(92, 94);
    u.disk = 1;
    frames(9000);
    int shut = untouched(92, 94) && u.taken == 0 && said == 0;
    u.disk = 0;
    frames(30);
    shut = shut && u.taken == 0;
    frames(1);
    check(shut && moved(92, 140) && said == 1, "the disk mode open: nothing and no frame counted; closed again: done after thirty frames");

    // What another thread does between the choice of the block and the stretch with the interrupts off.
    struct { void (*what)(); u32 entries, places; const char* name; } between[] = {
        { one_joins, 93, 94, "an entry joins while the block is asked for: that block is given back, and the next quiet moment moves all 93" },
        { one_leaves, 91, 94, "an entry leaves while the block is asked for: the same, with 91" },
        { three_join, 95, 141, "the list moves by itself while the block is asked for: the block is given back, the list has its room" },
    };
    for (auto& b : between) {
        start(92, 94);
        u.meanwhile = b.what;
        frames(31);
        int first_time = u.taken == 1 && u.given == 1 && u.masked_words == 0 && entries_now() == b.entries && places_now() == b.places && in_order() && said == 0;
        frames(31);
        int then = b.places == 94 ? moved(b.entries, b.entries + 48u) && u.taken == 2 : entries_now() == b.entries && places_now() == b.places && in_order() && u.taken == 1;
        check(first_time && then && said == 1 && held_blocks() == 1, b.name);
    }
    start(92, 94);
    u.meanwhile = one_leaves_one_joins;
    frames(31);
    check(moved(92, 140) && said == 1, "one leaves and one joins meanwhile, the three words the same: the entries of that moment are the ones moved");
    start(92, 94);
    u.meanwhile = worker_wakes;
    frames(31);
    int kept_off = untouched(92, 94) && u.taken == 1 && said == 0;
    frames(200);
    kept_off = kept_off && untouched(92, 94) && u.taken == 1;
    save_ends();
    frames(31);
    check(kept_off && moved(92, 140) && u.taken == 2 && said == 1, "the worker wakes while the block is asked for: that block is given back, and the save has its list to the end");
    start(92, 94);
    u.meanwhile = disk_opens;
    frames(500);
    int away = untouched(92, 94) && u.taken == 1 && said == 0;
    u.disk = 0;
    frames(31);
    check(away && moved(92, 140) && said == 1, "the disk mode opens while the block is asked for: that block is given back, done once it is closed");
    start(94, 94);
    u.meanwhile = keys_begin_a_join;
    frames(31);
    int half = untouched(94, 94) && u.taken == 1 && said == 0;
    keys_go_on();
    half = half && !u.stopped && entries_now() == 95 && places_now() == 141 && in_order();
    frames(31);
    check(half && entries_now() == 95 && places_now() == 141 && in_order() && u.taken == 1 && !u.stopped && said == 1,
          "a joining half done by a thread above while the block is asked for: that block is given back, and the joining ends well");
    start(94, 94);
    u.blind = 1;
    u.meanwhile = keys_begin_a_join;
    frames(31);
    keys_go_on();
#ifdef OP1F_BEFORE
    check(1, "the same, and the part does not see that thread: the unit stops");
#else
    check(u.stopped, "the same, and the part does not see that thread: the unit stops");
#endif
    start(92, 94);
    u.meanwhile = one_is_ready;
    frames(200);
    int stays = untouched(92, 94) && u.taken > 1 && said == 0;
    u.ready &= ~(1u << NEXT_ABOVE);
    frames(31);
    check(stays && moved(92, 140) && said == 1, "a thread above ready at each look: every block given back, done once none is");

    start(92, 94);
    for (int i = 0; i < 37000; ++i) { u.meanwhile = entries_now() > 92 ? the_last_leaves : one_joins; frames(1); }
    check(u.first == (u32)BLOCKS && in_order() && u.taken == 1161 && u.given == 1161 && line_is("save list: no quiet moment in 36000 frames: left as it is, 93 of 94"),
          "a list that changes every time: every block given back, and given up after 36000 frames");

    start(92, 94);
    u.largest = 1u << 20;
    frames(200);
    int low = untouched(92, 94) && u.taken == 0 && line_is("save list: the heap is low, its largest free piece 1024 KiB: left as it is, 92 of 94 (frame 31)");
    u.largest = 14u << 20;
    frames(5000);
    int none = untouched(92, 94) && u.taken == 0 && said == 1;
    start(92, 94);
    u.largest = 0;
    frames(200);
    none = none && untouched(92, 94) && u.taken == 0 && said == 1;
    start(92, 94);
    u.largest = (1u << 20) + 4u * 140u;
    frames(200);
    check(low && none && moved(92, 140), "no room in the heap: no block is asked for, the list is left as it is, one line");

    start(92, 94);
    u.made = 0;
    frames(100);
    int waits = untouched(92, 94) && u.taken == 0 && said == 0;
    u.made = 1;
    frames(100);
    check(waits && moved(92, 140), "a list the start has not made yet: waited for");

    none = 1;
    for (int which = 0; which < 5; ++which) {
        start(92, 94);
        if (which == 0) u.name = 0x6e69616du;
        if (which == 1) u.rests_in = 0x8c04fea4u;
        if (which == 2) u.rests_for = 0x8d4eae00u;
        if (which == 3) u.kept = 0x11802ff4u;
        if (which == 4) u.kept = 0;
        frames(37000);
        none = none && untouched(92, 94) && u.taken == 0 && said == 1;
    }
    check(none, "a firmware whose worker is not the one known (its name, where it rests, where its registers are kept): nothing is touched");

    start(92, 94);
    frames(20000);
    check(moved(92, 140) && u.taken == 1 && said == 1, "once a start");

    if (!failures) printf("save list host test: ok\n");
    return failures ? 1 : 0;
}
