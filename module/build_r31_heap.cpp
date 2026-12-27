// The OS heap: its real free memory in the base's `os heap:` line, and a top-up from a reserve when it has no room
// (OS 1.7.3+0). A unit of its own.
//
// Where it meets the firmware. What this unit relies on: the OS heap's state and chunks are those of Doug Lea's
// dlmalloc 2.8.6 (public domain) as an mspace on a 32-bit target, without footers or a lock field, in one segment; at
// the two places below the heap's lock is already held, and an answer of 0 there ends in the firmware's own stop with
// the log line `op1_heap_malloc error` or `op1_heap_memalign error`. How that was found: those two log lines lead to
// the two functions op1_heap_malloc (0x8d4e42a4) and op1_heap_memalign (0x8d4e4324); the functions they call were
// matched to dlmalloc 2.8.6's mspace_malloc, mspace_memalign and mspace_free by their arguments and by the fields they
// read in the state; tools/bfin_callers.py finds no other caller of those two outside the allocator. A request that
// reaches them from inside the allocator itself (a realloc or a calloc, should the firmware use one) is not topped up
// and stops as before. The state's fields this unit reads are those of dlmalloc 2.8.6's malloc_state (the offsets
// below); a step of the reserve is handed over as the chunk that source's free takes.
//
//   0x8c058c4c  void* malloc(state, bytes)                  the internal malloc; 0 when there is no room
//   0x8c05968a  void* memalign(state, alignment, bytes)     the internal memalign; 0 when there is no room
//   0x8c05904e  void free(state, memory)                    the internal free
//   0x8c04fdc4  int take(lock, ticks)                       takes the heap's lock (a mutex, not recursive); ticks -1
//   0x8c050090  int give(lock, item, ticks, position)       gives it back: (lock, 0, 0, 0)
//   0x080226e8  the heap's lock; 0x080226ec its state; 0x080226f0 a byte, 1 once the heap is made
//
// The two places (profiles/op1f-1.7.3.json, group base): the call of the internal malloc inside op1_heap_malloc
// (0x8d4e42ce) and of the internal memalign inside op1_heap_memalign (0x8d4e4352), eight bytes each, become calls of
// op1f_heap_malloc_call and op1f_heap_memalign_call, which take the same arguments and answer as the internal function.
// They run on whatever task asked, with the heap's lock held: they call only the internal malloc, memalign and free and
// write words; they never log and never call the OS's malloc or free nor any of the base's functions. Each asks the
// internal function first; when it answers 0, a step of the reserve is handed to the heap and the function is asked
// again, until it answers or the reserve cannot hold the request; then 0 is answered and the firmware's own stop
// follows, as without this unit.
//
// The reserve: 32 MiB from block 0x8a00 to block 0x8c00 (64 KiB blocks), memory no record of the firmware names, kept for
// this alone (module/build_r5_memory.cpp's spare memory ends below it). It is given from its bottom up, a step of STEP
// (4 MiB), or a larger step rounded up to a MiB when the request needs one; the last step is what is left when that
// still holds the request. A step: least_addr (state + 0x10) lowered to the step's first byte when it is below it; one
// chunk over the whole step but its last 8 bytes, its head (step - 8) | PINUSE | CINUSE; a fence in those 8 bytes, its
// head FENCE_HEAD, as dlmalloc's own fencepost; then the internal free of the chunk. The chunk never merges with the heap
// or with another step (PINUSE set at its head, the fence in use at its end). Then the step is counted (topped: the
// steps, the bytes given, the last request; the count of steps written last).
//
// The display thread (op1f_heap_frame, called by op1f_on_frame of module/build_r2_measure.cpp after the cards' frame
// work) sees a new step by the count: one line (what was given, where, for which request, the total and the reserve,
// and the real free memory after it), and the notice LOW MEMORY for NOTICE_MS by the base's clock, painted at every
// frame over everything, in a box of the field palette's red at the fixed corner (NOTICE_LEFT, NOTICE_TOP); when it
// ends, the cards unit is asked to draw a held page whole again (op1f_cards_redraw_whole), so that no held picture keeps
// it. Base 70: op1f_heap_notice_end says where the notice ends while it is up, for the lost-place box
// (module/build_b70_lost.cpp), which stands under it then. Base 84: op1f_notice_say puts other words of the base's
// own there for as long (module/build_b84_map_whole.cpp); one notice at a time, the newest.
//
// The real free memory (op1f_heap_line, the `os heap:` line, at once; module/build_r2_measure.cpp calls it every 16th
// second as its line 13): the top chunk, the designated
// victim and every chunk of the small bins (by smallmap) and of the tree bins (by treemap), the count of free pieces and
// the largest, under the heap's own lock (taken, the bins walked, given back). At most VISITS_MOST chunks are visited;
// every pointer is held 8-aligned and inside the heap's segment (state + 0x1c0 its base, + 0x1c4 its size) or inside the
// steps given; a walk that meets one that is not, or too many, stops and says so in the line.
//
// Nothing is divided (the module links no runtime). Compiled for the PC as it is, with OP1F_HOST defined, by tools/tests/
// host/heap_test.cpp, which defines the stand-ins below before it takes this file in (dlmalloc 2.8.6 itself for the
// internal functions, PC memory for the reserve): tools/tests/test_heap.py.

#include "build_r1_card.h"

typedef unsigned int u32;
typedef unsigned short u16;

#ifdef OP1F_HOST
// The harness's: HEAP_MALLOC, HEAP_MEMALIGN, HEAP_FREE, LOCK_TAKE, LOCK_GIVE, OS_HEAP_MADE, OS_HEAP_STATE, STOCK_LOG,
// RESERVE_FROM (the first byte of the reserve's stand-in), REDRAW_WHOLE_THERE and op1f_cards_redraw_whole.
#else
typedef void* (*HeapMallocFn)(u32 state, u32 bytes);
typedef void* (*HeapMemalignFn)(u32 state, u32 alignment, u32 bytes);
typedef void (*HeapFreeChunkFn)(u32 state, void* memory);
typedef int (*LockTakeFn)(u32 lock, int ticks);
typedef int (*LockGiveFn)(u32 lock, const void* item, int ticks, int position);
typedef void (*LogFn)(int level, const char* file, int line, const char* format, ...);
#define STOCK_HEAP_MALLOC ((HeapMallocFn)0x8c058c4cu)          // the OS heap's internal malloc
#define STOCK_HEAP_MEMALIGN ((HeapMemalignFn)0x8c05968au)      // the OS heap's internal memalign
#define STOCK_HEAP_FREE ((HeapFreeChunkFn)0x8c05904eu)         // the OS heap's internal free
#define STOCK_LOCK_TAKE ((LockTakeFn)0x8c04fdc4u)              // take(lock, ticks): -1 waits as long as it takes
#define STOCK_LOCK_GIVE ((LockGiveFn)0x8c050090u)              // give(lock, 0, 0, 0)
#define STOCK_LOG ((LogFn)0x8c053a20u)                         // log(level, file, line, fmt, ...)
#define HEAP_MALLOC(state, bytes) (STOCK_HEAP_MALLOC(state, bytes))
#define HEAP_MEMALIGN(state, alignment, bytes) (STOCK_HEAP_MEMALIGN(state, alignment, bytes))
#define HEAP_FREE(state, memory) (STOCK_HEAP_FREE(state, memory))
#define OS_HEAP_LOCK (*(volatile const u32*)0x080226e8u)       // the heap's lock
#define OS_HEAP_STATE (*(volatile const u32*)0x080226ecu)      // the heap's state
#define OS_HEAP_MADE (*(volatile const unsigned char*)0x080226f0u)   // 1 once the heap is made
#define LOCK_TAKE() ((void)STOCK_LOCK_TAKE(OS_HEAP_LOCK, -1))
#define LOCK_GIVE() ((void)STOCK_LOCK_GIVE(OS_HEAP_LOCK, 0, 0, 0))
// The reserve's first byte, written as a 64 KiB block number, as the memory unit writes its spare memory.
static const u32 RESERVE_FROM = 0x8a00u << 16;
#define REDRAW_WHOLE_THERE (&op1f_cards_redraw_whole != 0)
#endif

// The cards unit's (module/build_r6d_cards.cpp): a held page drawn whole again at its next frame. Weak, so that the unit
// links without it.
#ifdef OP1F_HOST
extern "C" void op1f_cards_redraw_whole();
#else
extern "C" void op1f_cards_redraw_whole() OP1F_NAMED("op1f_cards_redraw_whole") __attribute__((weak));
#endif
// The paint unit's (module/build_r6b_paint.cpp): the base's own words, from the base's frame work.
extern "C" int op1f_paint_text_base(void* canvas, int x, int y, const char* text, unsigned colour, int scale) OP1F_NAMED("op1f_paint_text_base");

static_assert(sizeof(void*) == 4, "the heap's words are addresses of four bytes");

// The reserve and its steps.
static const u32 MIB = 1u << 20, RESERVE_BYTES = 32u << 20, STEP = 4u << 20, FENCE = 8, FENCE_HEAD = 7;
// dlmalloc 2.8.6's malloc_state (32 bits, no lock in it) and chunks, as that source lays them out.
enum { SMALLMAP = 0x0, TREEMAP = 0x4, DV_SIZE = 0x8, TOP_SIZE = 0xc, LEAST = 0x10, TOP = 0x18, SMALL_BINS = 0x28,
       TREE_BINS = 0x130, FOOTPRINT = 0x1b0, SEGMENT_BASE = 0x1c0, SEGMENT_SIZE = 0x1c4 };
enum { HEAD = 4, FD = 8, CHILD_0 = 16, CHILD_1 = 20, TREE_CHUNK = 32, CHUNK_LEAST = 16, LARGE_LEAST = 256, BINS = 32,
       PINUSE = 1, CINUSE = 2, FLAGS = 7 };
// The walk's limits, and why a walk is cut short.
enum { VISITS_MOST = 4096, DEPTH = 64 };
enum { WHOLE = 0, CUT_PLACE = 1, CUT_SIZE = 2, CUT_VISITS = 3, CUT_DEPTH = 4, CUTS = 5 };
static const char* const CUT_WORDS[CUTS] = { "", "; walk cut: pointer", "; walk cut: size", "; walk cut: visits", "; walk cut: depth" };
// The notice: its corner, its look, how long.
enum { NOTICE_LEFT = 30, NOTICE_TOP = 3, NOTICE_PAD_X = 4, NOTICE_PAD_Y = 3, NOTICE_SCALE = 1, NOTICE_MS = 5000 };
enum { GLYPH_TALL = 7, ADVANCE = 6, WIDE = 480, TALL = 224, LAST_X = WIDE - 1 };
static const char NOTICE_TEXT[] = "LOW MEMORY";
enum { NOTICE_MOST = 32 };                               // the longest words, in signs
static constexpr int notice_wide(int signs) { return (signs * (int)ADVANCE - 1) * (int)NOTICE_SCALE + 2 * (int)NOTICE_PAD_X; }
static const int NOTICE_WIDE = notice_wide((int)sizeof(NOTICE_TEXT) - 1);
static const int NOTICE_TALL = (int)GLYPH_TALL * (int)NOTICE_SCALE + 2 * (int)NOTICE_PAD_Y;
static const unsigned NOTICE_RED = OP1F_COLOUR(0xe5, 0x28, 0x17);      // the field palette's red (its knob's)
static const unsigned NOTICE_LIGHT = OP1F_COLOUR(0xff, 0xff, 0xff);
static_assert(NOTICE_LEFT + notice_wide(NOTICE_MOST) <= WIDE && NOTICE_TOP + NOTICE_TALL <= TALL, "the notice inside the screen");

static const char LOG_FILE[] = "../src/main/op1f_heap.cpp";
static const char MEASURE_FILE[] = "../src/main/op1f_cfw.cpp";   // the `os heap:` line keeps the measure unit's tag, line 13

#define WORD(address) (*(volatile u32*)(address))

// Written by the two calls on the asking task, under the heap's lock; read by the display thread. `steps` last.
static volatile struct {
    u32 steps;                       // steps given
    u32 given;                       // bytes of the reserve given, from its first byte
    u32 block;                       // the last step's first byte
    u32 step;                        // its bytes
    u32 request;                     // the request it was given for: its bytes
    u32 alignment;                   // and its alignment, 0 for a malloc
} topped;

// The display thread's.
static struct {
    u32 seen;                        // steps already said
    u32 until;                       // the clock's ms at which the notice ends
    u32 showing;                     // 1 while the notice is up
    const char* words;               // its words
    u32 least_top;                   // the least top chunk seen at a frame, in bytes
    u32 least_seen;                  // 1 once one was seen
} shown;

// ---------------------------------------------------------------- the top-up (under the heap's lock, on any task)

// dlmalloc's request2size: the chunk a request of `bytes` takes.
static u32 chunk_of(u32 bytes) {
    return bytes < 12u ? (u32)CHUNK_LEAST : (bytes + 11u) & ~7u;
}

// The bytes of a step that holds the request, its fence included; 0 when no step of the reserve can. An aligned request
// is asked of the internal malloc as dlmalloc 2.8.6's internal_memalign asks it: the chunk, the alignment and 12 more.
static u32 need_of(u32 bytes, u32 alignment) {
    if (bytes >= RESERVE_BYTES || alignment >= RESERVE_BYTES) return 0;
    u32 chunk = chunk_of(bytes);
    if (alignment > 8u) {
        u32 power = CHUNK_LEAST;
        while (power < alignment) power <<= 1;
        chunk = chunk_of(chunk + power + 12u);
    }
    return chunk + FENCE;
}

// One step of the reserve handed to the heap at `state` for a request; 0 when the reserve cannot hold it.
static int top_up(u32 state, u32 bytes, u32 alignment) {
    u32 given = topped.given;
    u32 left = RESERVE_BYTES - given;
    u32 need = need_of(bytes, alignment);
    if (need == 0 || need > left) return 0;
    u32 step = STEP;
    if (need > step) step = (need + MIB - 1u) & ~(MIB - 1u);
    if (step > left) step = left;                                     // the last step: what is left, which holds it
    u32 block = RESERVE_FROM + given;
    if (block < WORD(state + LEAST)) WORD(state + LEAST) = block;
    WORD(block) = 0;
    WORD(block + HEAD) = (step - FENCE) | (u32)PINUSE | (u32)CINUSE;
    WORD(block + step - FENCE) = 0;
    WORD(block + step - FENCE + HEAD) = FENCE_HEAD;
    topped.given = given + step;
    HEAP_FREE(state, (void*)(block + 8u));
    topped.block = block;
    topped.step = step;
    topped.request = bytes;
    topped.alignment = alignment;
    topped.steps = topped.steps + 1u;
    return 1;
}

// At the place 0x8d4e42ce: R0 the heap's state, R1 the bytes; the heap's lock held. Answers as the internal malloc.
extern "C" void* op1f_heap_malloc_call(void* state, unsigned bytes) OP1F_NAMED("op1f_heap_malloc_call");
extern "C" void* op1f_heap_malloc_call(void* state, unsigned bytes) {
    for (;;) {
        void* memory = HEAP_MALLOC((u32)state, bytes);
        if (memory || !top_up((u32)state, bytes, 0)) return memory;
    }
}

// At the place 0x8d4e4352: R0 the heap's state, R1 the alignment, R2 the bytes; the heap's lock held. Answers as the
// internal memalign.
extern "C" void* op1f_heap_memalign_call(void* state, unsigned alignment, unsigned bytes) OP1F_NAMED("op1f_heap_memalign_call");
extern "C" void* op1f_heap_memalign_call(void* state, unsigned alignment, unsigned bytes) {
    for (;;) {
        void* memory = HEAP_MEMALIGN((u32)state, alignment, bytes);
        if (memory || !top_up((u32)state, bytes, alignment)) return memory;
    }
}

// ---------------------------------------------------------------- the walk (under the heap's lock, display thread)

struct Walk {
    u32 free;                        // bytes free: top, dv and every chunk of the bins
    u32 pieces;                      // how many free pieces
    u32 largest;                     // the largest
    u32 visits;                      // chunks of the bins visited
    u32 cut;                         // WHOLE or why it stopped
};

// `bytes` from `at` lie inside the heap's segment or inside the steps given, and `at` is 8-aligned.
static int placed(u32 base, u32 size, u32 at, u32 bytes) {
    if (at & 7u) return 0;
    u32 into = at - base;
    if (into < size && bytes <= size - into) return 1;
    u32 given = topped.given;
    into = at - RESERVE_FROM;
    return into < given && bytes <= given - into;
}

static void count(Walk* w, u32 size) {
    w->free += size;
    ++w->pieces;
    if (size > w->largest) w->largest = size;
}

// dlmalloc's compute_tree_index: the tree bin of a size of 256 bytes or more.
static u32 tree_index(u32 bytes) {
    u32 x = bytes >> 8;
    if (x == 0) return 0;
    if (x > 0xffffu) return BINS - 1u;
    u32 k = 0;
    while (x >> (k + 1u)) ++k;
    return (k << 1) + ((bytes >> (k + 7u)) & 1u);
}

static void walk_bins(u32 state, Walk* w) {
    u32 base = WORD(state + SEGMENT_BASE), size = WORD(state + SEGMENT_SIZE);
    u32 map = WORD(state + SMALLMAP);
    for (u32 i = 0; i < (u32)BINS; ++i) {
        if (!(map & (1u << i))) continue;
        u32 bin = state + SMALL_BINS + (i << 3);
        for (u32 p = WORD(bin + FD); p != bin; p = WORD(p + FD)) {
            if (++w->visits > (u32)VISITS_MOST) { w->cut = CUT_VISITS; return; }
            if (!placed(base, size, p, CHUNK_LEAST)) { w->cut = CUT_PLACE; return; }
            u32 bytes = WORD(p + HEAD) & ~(u32)FLAGS;
            if (bytes != (i << 3) || !placed(base, size, p, bytes)) { w->cut = CUT_SIZE; return; }
            count(w, bytes);
        }
    }
    map = WORD(state + TREEMAP);
    u32 stack[DEPTH];
    for (u32 i = 0; i < (u32)BINS; ++i) {
        if (!(map & (1u << i))) continue;
        stack[0] = WORD(state + TREE_BINS + (i << 2));
        u32 n = 1;
        while (n) {
            u32 t = stack[--n];
            if (!placed(base, size, t, TREE_CHUNK)) { w->cut = CUT_PLACE; return; }
            u32 bytes = WORD(t + HEAD) & ~(u32)FLAGS;
            u32 c = t;
            do {                                                     // the chunks of one size: a ring through fd
                if (++w->visits > (u32)VISITS_MOST) { w->cut = CUT_VISITS; return; }
                if (!placed(base, size, c, TREE_CHUNK)) { w->cut = CUT_PLACE; return; }
                if ((WORD(c + HEAD) & ~(u32)FLAGS) != bytes || bytes < (u32)LARGE_LEAST || tree_index(bytes) != i ||
                    !placed(base, size, c, bytes)) {
                    w->cut = CUT_SIZE;
                    return;
                }
                count(w, bytes);
                c = WORD(c + FD);
            } while (c != t);
            for (u32 k = 0; k < 2u; ++k) {
                u32 child = WORD(t + (k ? (u32)CHILD_1 : (u32)CHILD_0));
                if (!child) continue;
                if (n == (u32)DEPTH) { w->cut = CUT_DEPTH; return; }
                stack[n++] = child;
            }
        }
    }
}

// The real free memory of the heap at `state`, under its lock. Display thread (or any task that holds no heap lock).
static void walk(u32 state, Walk* w) {
    w->free = w->pieces = w->largest = w->visits = 0;
    w->cut = WHOLE;
    LOCK_TAKE();
    u32 dv = WORD(state + DV_SIZE), top = WORD(state + TOP_SIZE);
    if (top) count(w, top);
    if (dv) count(w, dv);
    walk_bins(state, w);
    LOCK_GIVE();
}

// ---------------------------------------------------------------- the lines and the notice (display thread)

// The `os heap:` line, at once: the measure unit's line 13 with its old numbers, and the real free memory.
extern "C" void op1f_heap_line() OP1F_NAMED("op1f_heap_line");
extern "C" void op1f_heap_line() {
    if (!OS_HEAP_MADE) return;
    u32 state = OS_HEAP_STATE;
    Walk w;
    walk(state, &w);
    STOCK_LOG(3, MEASURE_FILE, 13, "os heap: %u KiB in all, %u KiB free at its top, the least seen %u KiB; state at %08x, top chunk at %08x; "
              "free %u KiB in %u pieces, largest %u KiB, %u KiB topped up%s",
              WORD(state + FOOTPRINT) >> 10, WORD(state + TOP_SIZE) >> 10, (shown.least_seen ? shown.least_top : WORD(state + TOP_SIZE)) >> 10,
              state, WORD(state + TOP), w.free >> 10, w.pieces, w.largest >> 10, topped.given >> 10,
              CUT_WORDS[w.cut < (u32)CUTS ? w.cut : (u32)CUT_PLACE]);
}

// Base 64: the heap's real free memory and its largest free piece, as the `os heap:` line reads them, for a unit that
// asks the heap for a block of its own and holds back when the block would leave too little (the cards unit's tables
// of a pack picture's named parts): a request the heap cannot meet is topped up from the reserve or stops the unit.
// 0 and 0 before the heap is made. Display thread (or any task that holds no heap lock).
extern "C" unsigned op1f_heap_room(unsigned* largest) OP1F_NAMED("op1f_heap_room");
extern "C" unsigned op1f_heap_room(unsigned* largest) {
    *largest = 0;
    if (!OS_HEAP_MADE) return 0;
    Walk w;
    walk(OS_HEAP_STATE, &w);
    *largest = w.largest;
    return w.free;
}

// A box of the canvas, held inside it, painted as the paint unit's fill does (module/build_r6b_paint.cpp): 480 columns of
// 256 pixels, the column of x = 479 first.
static void fill(u16* canvas, int x, int y, int w, int h, u16 colour) {
    for (int cx = x; cx < x + w; ++cx) {
        u16* at = canvas + (((u32)(LAST_X - cx)) << 8) + (u32)y;
        for (int j = 0; j < h; ++j) at[j] = colour;
    }
}

static void paint_notice(u16* canvas, const char* words) {
    int signs = 0;
    while (signs < (int)NOTICE_MOST && words[signs]) ++signs;
    fill(canvas, NOTICE_LEFT, NOTICE_TOP, notice_wide(signs), NOTICE_TALL, (u16)NOTICE_RED);
    op1f_paint_text_base(canvas, NOTICE_LEFT + NOTICE_PAD_X, NOTICE_TOP + NOTICE_PAD_Y, words, NOTICE_LIGHT, NOTICE_SCALE);
}

// The notice with these words, from now for NOTICE_MS, in place of one that is up. `words` is kept, not copied. The
// display thread, before op1f_heap_frame.
extern "C" void op1f_notice_say(const char* words) OP1F_NAMED("op1f_notice_say");
extern "C" void op1f_notice_say(const char* words) {
    if (shown.showing && shown.words != words && REDRAW_WHOLE_THERE) op1f_cards_redraw_whole();      // nothing of longer words kept
    shown.words = words;
    shown.until = op1f_ms() + (u32)NOTICE_MS;
    shown.showing = 1;
}

// Once a frame, from op1f_on_frame after the cards' frame work: the least top seen, a new step's line and the notice.
extern "C" void op1f_heap_frame(u16* fb) OP1F_NAMED("op1f_heap_frame");
extern "C" void op1f_heap_frame(u16* fb) {
    if (OS_HEAP_MADE) {                                              // one word read a frame; a dip between two frames is not seen
        u32 top = WORD(OS_HEAP_STATE + TOP_SIZE);
        if (!shown.least_seen || top < shown.least_top) shown.least_top = top;
        shown.least_seen = 1;
    }
    u32 steps = topped.steps;
    if (steps != shown.seen) {
        u32 since = steps - shown.seen;
        shown.seen = steps;
        u32 block = topped.block, step = topped.step, request = topped.request, alignment = topped.alignment, given = topped.given;
        Walk w;
        walk(OS_HEAP_STATE, &w);
        STOCK_LOG(2, LOG_FILE, 1, "os heap topped up: %u KiB at %08x for %u bytes aligned %u, step %u (%u new), %u of %u KiB given; "
                  "free after %u KiB in %u pieces, largest %u KiB%s",
                  step >> 10, block, request, alignment, steps, since, given >> 10, RESERVE_BYTES >> 10,
                  w.free >> 10, w.pieces, w.largest >> 10, CUT_WORDS[w.cut < (u32)CUTS ? w.cut : (u32)CUT_PLACE]);
        op1f_notice_say(NOTICE_TEXT);
    }
    if (!shown.showing) return;
    if ((int)(op1f_ms() - shown.until) >= 0) {
        shown.showing = 0;
        if (REDRAW_WHOLE_THERE) op1f_cards_redraw_whole();
        return;
    }
    if (fb) paint_notice(fb, shown.words);
}

// Base 70: the first row under the notice while it is up, 0 while it is not, so that the lost-place box
// (module/build_b70_lost.cpp), painted after this unit's frame work, stands under it. The display thread.
extern "C" int op1f_heap_notice_end() OP1F_NAMED("op1f_heap_notice_end");
extern "C" int op1f_heap_notice_end() {
    return shown.showing ? NOTICE_TOP + NOTICE_TALL : 0;
}
