// Made for OS 1.7.3 from this source's OS 1.7.0 form; every address the code uses is 1.7.3's; an address in a comment that the code does not use may still be 1.7.0's.
// Step R5, the base pack 28: working memory (OS 1.7.0+0). A sibling of base 24's memory unit (which
// stays as it was): everything that unit does stands here as it was, and one thing is added, memory asked after the
// start for the base's own use, by the same machinery and inside the same limits (op1f_memory_more, op1f_memory_block,
// module/build_r5_base.h): the effects unit asks it for an effect's working memory at a place.
//
// The OS heap's top-up (module/build_r31_heap.cpp): the spare memory's second stretch ends at block 0x8a00, 31.75 MiB,
// 63.75 MiB in all (95.75 MiB up to base 49): the 32 MiB above it are the reserve of that top-up, which no pack is given.
//
// Base 47: the base's own blocks are given back and handed out again. Up to base 46 the base could ask 16 blocks of its
// own a session (base 46: and one an engine of the packs, 144 in one pool) and kept each to the end, so browsing pack
// effects in the unit's lists used them up and every pack effect after the last block played dry until a restart
// (open-field issue 80). Now:
//   - op1f_memory_less gives a block of the base's own back: its record is FREE, its block and its room (the bytes the
//     block holds) are kept, and op1f_memory_block answers 0 for it;
//   - op1f_memory_more hands out first the FREE block with the least room that holds the ask on its alignment, cleared
//     again over the frames as a new block is, under that record's handle; only when none holds it does it take a new
//     block, inside the same limits as before (the heap's bytes counted once, when the block is first taken);
//   - the base may hold MORE blocks of its own at once (OP1F_MEMORY_MORE, 640 with on-demand tickets, 576 from base 63, 448 from base 49, 224 in bases 47 and 48): what the
//     units that ask can hold together (module/build_r5_base.h). With the table full and every FREE block too small,
//     the FREE record with the least room takes a new block, and its old one is left behind, with a line (the spare
//     memory's pointer only moves forward, and the base gives the heap nothing back);
//   - a refusal's reason is kept for the unit that asked (op1f_memory_refusal), so that its line says the same.
// A returned block at the end of a stretch can grow in place when no
// returned block fits. Packs can also park a ready block for a brief return.
// Parked blocks are FREE for all callers. Startup asks keep their addresses.
//
// Base 70: where a line says that a pack's ask is left aside or refused at the start, the lost-place unit is told which
// pack and why (op1f_lost_add), and each block given to a pack tells it what the pack holds (op1f_lost_hold), so that the
// screen names the pack (module/build_b70_lost.cpp). Every line is as before; the base's own asks tell it nothing.
//
// Base 41 (step R19): the memory comes first from the unit's spare memory, then from the heap as before (below), and the
// limits are wider: one ask at most BYTES_MOST (32 MiB), MOST asks of the packs (64), MORE of the base's own (16 a
// session up to base 45, 144 (16 + one an engine) in base 46, 224 held at once in bases 47 and 48, 448 from base 49, for 128
// effects of packs), at most HEAP_MOST (16 MiB) of all asks together from the heap. Base 40 gave 16 MiB for one ask and
// for all asks together, and 16 asks. The mark op1f_memory_2 says so to the packs.
//
// Any pack may ask, through its card, for a block of working memory (OP1F_ASK_MEMORY, its table an Op1fMemory,
// module/build_r5_card.h). The spare memory is two stretches, in their order (SPARE_FROM, SPARE_TO); each has a pointer
// from its first byte that only moves forward. An ask goes to the first stretch where the pointer, moved up to the
// ask's alignment, leaves room for the ask's bytes rounded up to 4; the pointer then stands right behind them. When
// neither stretch holds it, the memory comes from the C runtime's first heap of the firmware, which hands out blocks and
// answers 0 when it has no room; it takes no lock, so the base asks it only from the display thread, with interrupts
// masked around each call. A block of a pack's is never given back while the unit runs.
//
// The registration, once, at the base's first frame (op1f_memory_frame, from the cards unit, on the display thread,
// before the stages unit's frame work): every card the base uses (op1f_cards_verdict) that says level 6 or later and
// is of level 4's size, in the list's order, is looked through for asks of this kind, each in its card's order. An ask
// is held to its form: its table's bytes at least an Op1fMemory's and the same as its head says, its name one to
// fifteen characters of a-z, 0-9, '-' and '_' with its end, no flag, no `shown`, `bytes` not 0 and `align` a power of
// two from 4 to OP1F_MEMORY_ALIGN_MOST; an ask not in order is left aside with a line, its card still used. Then, in
// that order, each ask is refused with a line when it asks more than BYTES_MOST, when it would be the sixty-fifth, or
// when the spare memory has no room for it and the heap cannot give it: the asks given from the heap before it and it
// would take more than HEAP_MOST together, the heap's free space after it would be under OP1F_MEMORY_KEPT, or the heap
// answers 0. A block given has its line, with its address and what stays: of the spare memory (both stretches' rest),
// or free in the heap.
//
// The base's own asks (op1f_memory_more, from the display thread, at any frame): each is held to the same limits, its
// bytes counted with the packs' where they come from the heap, and has the same lines with the name it is handed
// (`whose`) in the place of the ask's and the pack's. They are records of the same table behind the packs' asks, at
// most MORE; a record of the base's own matches no card's slot, so that no stage waits for it. The handle is the
// record's number + 1. Base 47: a record given back (op1f_memory_less) is handed out again before a new one is made.
//
// A block from the heap is asked for its bytes and its alignment more, and begins at the first multiple of the
// alignment inside it. Each block is then cleared to 0 by the display thread, a quarter of a megabyte a frame, its bytes
// rounded up to 4 and nothing else; only when the whole of it is cleared is it handed over: op1f_memory and
// op1f_memory_block answer it from then on, and op1f_memory_state, which the stages unit asks for a stage that waits for
// its memory, answers 1. First the early blocks, those base 40 would have counted inside its 16 MiB (a block is early
// when its bytes and the early blocks before it come to at most EARLY_MOST together), then the others, each group in
// the records' order: so every block base 40 gives is handed over by the frame base 40 hands it over (the example
// dub, examples/dub/dub.cpp, counts on it), and the rest follow. The record of each ask is written whole before the word that
// says how many records there are, and the word that says a block is handed over is written after the last word of it
// was cleared, so that a reader on any thread finds a record whole or none.
//
// Nothing is divided (the module links no runtime). Compiled for the PC as it is, with OP1F_HOST defined: the
// stand-ins come in through headers of the PC's own (for tests this tree does not hold); a harness without the spare
// memory's gives no spare memory, and every ask goes to the heap.

#include "build_r5_base.h"
#include "build_b70_lost.h"                            // base 70: a pack's memory that loses its place, named on the screen

typedef unsigned int u32;
typedef unsigned char u8;

#ifdef OP1F_HOST
#ifdef OP1F_EFFECTS_R5_HOST
#include "mock_effects_r5.h"                           // the effects unit's stand-ins: the heap, the masks
#else
#include "mock_stages_r4.h"                            // level 6's stand-ins: the heap, the masks
#endif
#define HEAP_TAKE(index, bytes) mock_heap_take(index, bytes)
#define HEAP_FREE(index) mock_heap_free(index)
#define MASK_OFF(mask) ((void)((mask) = mock_mask()))
#define MASK_ON(mask) mock_unmask(mask)
#define BARRIER() ((void)0)
#ifdef OP1F_SPARE_R19_HOST
#include "mock_spare_r19.h"                            // R19's stand-ins: PC memory standing for the spare memory's addresses
#define SPARE_THERE 1
#define SPARE_WORDS(address, bytes) mock_spare_words(address, bytes)
#else
#define SPARE_THERE 0                                  // a harness without them gives no spare memory
#define SPARE_WORDS(address, bytes) ((u32*)0)
#endif
#else
typedef void* (*HeapTakeFn)(int index, u32 bytes);
typedef int (*HeapFreeFn)(int index);
// The C runtime's heaps: a block of a heap (0 when it has no room), and the heap's free space in bytes (-1 for no such
// heap). Heap 0 is the one the base takes from.
#define HEAP_TAKE(index, bytes) (((HeapTakeFn)0x8fcc5a68u)(index, bytes))
#define HEAP_FREE(index) (((HeapFreeFn)0x8fcc51fcu)(index))
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#define BARRIER() asm volatile("" : : : "memory")
#define SPARE_THERE 1
#define SPARE_WORDS(address, bytes) ((u32*)(address))  // the unit's own address
#endif

// R20 (base 42): the cards unit's list is op1f_cards_2 (module/build_r3_base.h), up to OP1F_SLOTS_MOST slots,
// read past op1f_cards_lists (or a name of the cards unit's that calls it).

enum { MOST = 64, MORE = OP1F_MEMORY_MORE, RECORDS = MOST + MORE, CARDS = OP1F_SLOTS_MOST, NAME = OP1F_KIND_NAME, TABLE_BYTES = 36,
       CARD_4_BYTES = OP1F_CARD_LEVEL_4_BYTES, HEAP = 0, ALIGN_LEAST = 4, CLEAR_A_FRAME = 256 * 1024, WHOSE = 48, STRETCHES = 2 };
// Base 41's limits, named here where module/build_r6e_card.h ("Level 6: working memory") is not read; the header this
// unit reads (module/build_r5_card.h) keeps base 40's, 16 MiB for one ask and for all asks together, and 16 asks.
//   BYTES_MOST   the most one ask may have (OP1F_MEMORY_MOST of module/build_r6e_card.h)
//   HEAP_MOST    the most all asks together take from the heap (OP1F_MEMORY_HEAP_MOST)
//   EARLY_MOST   what base 40 gave of all asks together: the early blocks, cleared first, come to at most this
//   SPARE_BYTES  the spare memory, both stretches (OP1F_MEMORY_SPARE)
//   MOST, MORE   how many asks the packs may make (OP1F_MEMORIES_MOST), and how many blocks the base may hold for its
//                own at once (16 asks a session up to base 45; base 46: 144 asks a session, 16 + one an engine of the
//                packs, in one pool; bases 47 and 48: 224 held, OP1F_MEMORY_MORE; base 49: 448, for 128 effects of packs; base 63: 576, for 128 drum engines that sound; 640 with the packs' 64 live tickets)
static const u32 BYTES_MOST = 32u << 20, HEAP_MOST = 16u << 20, EARLY_MOST = (u32)OP1F_MEMORY_MOST, SPARE_BYTES = 66846720u;
static const u32 KEPT = (u32)OP1F_MEMORY_KEPT, ALIGN_MOST = (u32)OP1F_MEMORY_ALIGN_MOST;
static const u32 BASES = 0xffffffffu;                  // the slot of a record of the base's own: no card's
static_assert(sizeof(Op1fMemory) == TABLE_BYTES, "a memory's table is 36 bytes at level 6");
static_assert(EARLY_MOST == (16u << 20) && BYTES_MOST >= EARLY_MOST && (u32)MOST >= (u32)OP1F_MEMORIES_MOST && (u32)MORE >= 16u,
              "base 41 gives every ask base 40 gave");
static_assert((u32)MORE == 640u, "the count the refusal's line names");                    // 224 in bases 47 and 48, 448 in 49 to 62, 576 from 63

// The spare memory: the room our base hands out first for working memory, 63.75 MiB (95.75 MiB from base 41 to base
// 49). Two stretches, in this order, written as 64 KiB block numbers (the port to 1.7.3 stops on a word that
// looks like one of the firmware's addresses): 32 MiB from block
// 0x8600 to block 0x8800, then 31.75 MiB from block 0x8804 to block 0x8a00 (to block 0x8c00 up to base 49: the 32 MiB
// from block 0x8a00 are now the reserve of the OS heap's top-up, module/build_r31_heap.cpp).
static constexpr u32 SPARE_FROM[STRETCHES] = { 0x8600u << 16, 0x8804u << 16 };
static constexpr u32 SPARE_TO[STRETCHES] = { 0x8800u << 16, 0x8a00u << 16 };
static_assert(SPARE_TO[0] - SPARE_FROM[0] == 32u << 20 && SPARE_FROM[1] - SPARE_TO[0] == 256u << 10 &&
              SPARE_TO[0] - SPARE_FROM[0] + (SPARE_TO[1] - SPARE_FROM[1]) == SPARE_BYTES, "the spare memory: 32 MiB, a gap of 256 KiB, 31.75 MiB");

// The stretches an ask looks through, in their order: the two above, and room for stretches of memory that nothing
// else uses at this start, found once at the base's first frame before the registration (FOUND_MOST of them, find_more). Each has its first byte, the byte behind its last, and its pointer in bytes from its first byte,
// which only moves forward. Set up at the first look (stretches_ready): zeroed data, no constructor.
enum { FOUND_MOST = 3, STRETCHES_MOST = STRETCHES + FOUND_MOST };
struct Stretch {
    u32 from, to, used;
    u32 closed;                                        // a found stretch whose guard was found changed: it gives no more blocks
    u32 guard_at;                                      // a found stretch: the guards' next word to read back, in bytes
    const char* what;                                  // a found stretch: what it is
};
static Stretch stretches[STRETCHES_MOST];
static u32 stretch_count;                              // 0 until stretches_ready
static u32 found_count;                                // the found stretches, first in the order

static void stretches_ready() {
    if (stretch_count != 0) return;
    for (u32 k = 0; k < (u32)STRETCHES; ++k) {
        stretches[k].from = SPARE_FROM[k];
        stretches[k].to = SPARE_TO[k];
        stretches[k].used = 0;
    }
    stretch_count = STRETCHES;
}

static const char LOG_FILE[] = "../src/main/op1f_memory.cpp";

// Why an ask is refused (the line's end); the first two make op1f_memory_more answer OP1F_TOO_LARGE.
static const char TOO_LARGE[] = "more than 32 MiB";
static const char HEAP_PASSED[] = "no room for it in the spare memory, and the packs would take more than 16 MiB of the heap";
static const char HEAP_KEPT[] = "no room for it in the spare memory, and less than 8 MiB of the heap would stay free";
static const char HEAP_NONE[] = "no room for it in the spare memory, and the heap has no such room";
// Base 47: the base's own asks' other two (op1f_memory_more answers OP1F_FAILED).
static const char NOT_IN_ORDER_ASK[] = "its alignment or its size is not in order";
static const char ALL_HELD[] = "the base holds 640 blocks of its own already";         // MORE's (224 in bases 47 and 48, 448 in 49 to 62, 576 from 63)

// Base 41: the mark of a base with these limits. A pack that counts on 32 MiB an ask or more than 16 asks names it, and
// an older base's loader then leaves the pack out with the name in its line.
extern "C" const unsigned op1f_memory_2 OP1F_NAMED("op1f_memory_2");
const unsigned op1f_memory_2 = 1;

enum { CLEARING = 0, GIVEN = 1, REFUSED = 2, FREE = 3 };   // base 47: FREE, a block of the base's own given back

struct Memory {
    u32 slot, ask;                                     // the card's slot in op1f_cards_2, the ask's number in its list (BASES for the base's own)
    u32 bytes;                                         // the ask's: what is cleared and handed over
    u32* block;                                        // on its alignment; 0 when refused
    u32 cleared;                                       // the words cleared so far
    u32 early;                                         // base 41: 1 for a block base 40 would have counted inside its 16 MiB
    volatile u32 state;
    u32 room;                                          // the current capacity, rounded up to 4 bytes
    union {
        char name[NAME];                               // startup ask
        struct {                                       // reusable block (slot == BASES)
            u32 spare;                                 // original address in spare RAM, zero for heap blocks
            u32 owner, parked, since;                  // optional, revocable cache entry
        } pool;
    };
};

static Memory memories[RECORDS];

static struct {
    u32 enrolled;                                      // the registration was made
    volatile u32 count;                                // records in the table, each whole
    u32 heap;                                          // the bytes given from the heap so far
    u32 early;                                         // the bytes of the early blocks so far
    u32 packs;                                        // records of the packs' asks
    u32 bases;                                         // records of the base's own
} unit;

// ---------------------------------------------------------------- the helpers, from any thread

static const Memory* find(u32 slot, u32 ask) {
    u32 count = unit.count;
    BARRIER();
    for (u32 i = 0; i < count && i < (u32)RECORDS; ++i)
        if (memories[i].slot == slot && memories[i].ask == ask) return &memories[i];
    return 0;
}

extern "C" int op1f_memory_state(unsigned slot, unsigned ask) OP1F_NAMED("op1f_memory_state");
extern "C" int op1f_memory_state(unsigned slot, unsigned ask) {
    if (!unit.enrolled || slot == BASES) return 0;
    const Memory* m = find(slot, ask);
    if (m == 0) return -1;
    u32 state = m->state;
    return state == (u32)GIVEN ? 1 : state == (u32)REFUSED ? -1 : 0;
}

extern "C" void* op1f_memory(const Op1fCard* card, unsigned ask) {
    op1f_cards_lists();                                                             // R20 (base 42)
    u32 seen = op1f_cards_2.count > (u32)CARDS ? (u32)CARDS : op1f_cards_2.count;
    if (card == 0) return 0;
    for (u32 i = 0; i < seen; ++i) {
        if (op1f_cards_2.slots[i].card != card) continue;
        if (op1f_cards_verdict(i) != 0) return 0;
        const Memory* m = find(i, ask);
        if (m == 0 || m->state != (u32)GIVEN) return 0;
        BARRIER();
        return m->block;
    }
    return 0;
}

extern "C" void* op1f_memory_block(int handle) {
    u32 count = unit.count;
    BARRIER();
    if (handle <= 0 || (u32)handle > count) return 0;
    const Memory* m = &memories[handle - 1];
    if (m->slot != BASES || m->state != (u32)GIVEN) return 0;
    BARRIER();
    return m->block;
}

// ---------------------------------------------------------------- the registration, on the display thread

static int plain_name(const char* name) {
    u32 n = 0;
    for (; n < (u32)NAME && name[n]; ++n) {
        char c = name[n];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) return 0;
    }
    return n != 0 && n < (u32)NAME;
}

// Why an ask of this kind is left aside, or 0; `a` and `b` for the line when its table is not in order:
//   (the ask's bytes, the bytes of an Op1fMemory)   its table is too small, or there is none
//   (the bytes its head says, the ask's bytes)      the two differ
//   (its flags, 0)                                  a flag is set
//   (its `shown`'s place from the pack's first byte, 0)   a `shown` (the kind has no page)
//   (its bytes, 0)                                  no bytes
//   (its alignment, 4096)                           not a power of two from 4 to 4096
enum { IN_ORDER = 0, NOT_IN_ORDER = 1, NOT_A_NAME = 2 };
static int refused(const Op1fAsk* ask, const Op1fCardSlot* slot, u32* a, u32* b, int* plain) {
    *plain = 0;
    const Op1fMemory* table = (const Op1fMemory*)ask->what;
    if (table == 0 || ask->bytes < (u32)TABLE_BYTES) {
        *a = ask->bytes;
        *b = TABLE_BYTES;
        return NOT_IN_ORDER;
    }
    if (!plain_name(table->head.name)) return NOT_A_NAME;
    *plain = 1;
    if (table->head.bytes != ask->bytes) {
        *a = table->head.bytes;
        *b = ask->bytes;
        return NOT_IN_ORDER;
    }
    if (table->head.flags != 0) {
        *a = table->head.flags;
        *b = 0;
        return NOT_IN_ORDER;
    }
    if (table->head.shown != 0) {
        *a = (u32)table->head.shown - slot->first;
        *b = 0;
        return NOT_IN_ORDER;
    }
    if (table->bytes == 0) {
        *a = 0;
        *b = 0;
        return NOT_IN_ORDER;
    }
    u32 align = table->align;
    if (align < (u32)ALIGN_LEAST || align > ALIGN_MOST || (align & (align - 1u)) != 0) {
        *a = align;
        *b = ALIGN_MOST;
        return NOT_IN_ORDER;
    }
    return IN_ORDER;
}

// Base 41: the spare memory asked for `bytes` (at most BYTES_MOST) on `align`: the block's address on the unit, in the
// first stretch that has room for it, or 0. Sizes are compared, never ends.
static u32 take_from_spare(u32 bytes, u32 align) {
    if (!SPARE_THERE) return 0;
    stretches_ready();
    u32 need = (bytes + 3u) & ~3u;
    for (u32 k = 0; k < stretch_count; ++k) {
        Stretch* s = &stretches[k];
        u32 at = s->from + s->used;
        u32 skip = ((at + align - 1u) & ~(align - 1u)) - at;                        // to the alignment
        u32 room = s->to - s->from - s->used;
        if (s->closed || room < skip || room - skip < need) continue;
        s->used += skip + need;                                                     // the pointer right behind the block
        return at + skip;
    }
    return 0;
}

// What stays of the spare memory, every stretch that still gives blocks (a closed one's rest is not free), in bytes.
static u32 spare_left_bytes() {
    stretches_ready();
    u32 left = 0;
    for (u32 k = 0; k < stretch_count; ++k)
        if (!stretches[k].closed) left += stretches[k].to - stretches[k].from - stretches[k].used;
    return left;
}

// What stays of the spare memory, every stretch, in KiB.
static u32 spare_left() {
    return spare_left_bytes() >> 10;
}

// Base 75: what stays of the spare memory, every stretch, in bytes, for the measuring unit (module/build_b75_usage.cpp).
extern "C" unsigned op1f_memory_spare_bytes() OP1F_NAMED("op1f_memory_spare_bytes");
extern "C" unsigned op1f_memory_spare_bytes() {
    return spare_left_bytes();
}

// ---------------------------------------------------------------- more spare memory, found at the first frame

// A stretch found at the start: kept only from FOUND_LEAST bytes, its ends on FOUND_ALIGN (the most an ask's alignment
// may be). Each has its line: where it lies and what it is, or why there is none.
static const u32 FOUND_LEAST = 1u << 20, FOUND_ALIGN = (u32)OP1F_MEMORY_ALIGN_MOST;

// The guards: GUARD_BYTES at each end of a found stretch are never handed out. At the first frame each of their words is
// set to a pattern of its own address; every frame GUARD_STEP words of each guard are read back on the display thread, so
// each guard is read whole every GUARD_BYTES / 4 / GUARD_STEP frames (four seconds or so). A word that changed says that
// something other than the blocks' owners wrote at the stretch's edge (the firmware, a DMA, a neighbour's block or one of
// the stretch's own written past its end). Its line names the stretch and the word, and a line names each pack's block
// in that stretch; the stretch is closed: it gives no more blocks, a block of the base's own given back in it is not
// handed out again, a pack's parked block in it is not taken back, and its rest no longer counts as free. Nothing is
// switched off and no pack is told it lost its place: a pack keeps its block, and the screen's box stays as it is.
enum { GUARD_BYTES = 4096, GUARD_STEP = 16, GUARD_SAY_SHIFT = 12, GUARD_SAY_AT = 1 << GUARD_SAY_SHIFT };   // said once, after about a minute
static_assert(GUARD_BYTES % OP1F_MEMORY_ALIGN_MOST == 0 && (GUARD_BYTES & (GUARD_BYTES - 1)) == 0, "a guard keeps the stretch's ends on the alignment");
static inline u32 guard_word(u32 address) { return address ^ 0x6d6f7265u; }
static void guard_set(u32 from) {
    u32* w = SPARE_WORDS(from, (u32)GUARD_BYTES);
    for (u32 i = 0; i < (u32)GUARD_BYTES / 4u; ++i) w[i] = guard_word(from + 4u * i);
}

// A stretch found never overlaps the fixed stretches (with the gap between them) or a stretch already in the table, a
// found one's guards included: it is cut to its part below the first such stretch it meets, or above it when it begins
// inside one. Cutting only shrinks it, so one pass holds it clear of every one. 1 when it was cut.
static u32 found_clear(u32* from, u32* to) {
    u32 cut = 0;
    for (u32 k = 0; k <= stretch_count && *from < *to; ++k) {
        u32 guard = k < found_count ? (u32)GUARD_BYTES : 0u;
        u32 a = k == stretch_count ? SPARE_FROM[0] : stretches[k].from - guard;
        u32 b = k == stretch_count ? SPARE_TO[STRETCHES - 1] : stretches[k].to + guard;
        if (b <= *from || a >= *to) continue;
        if (a > *from) *to = a;
        else *from = b;
        cut = 1;
    }
    return cut;
}

static void found_add(u32 from, u32 to, const char* what) {
    from = (from + FOUND_ALIGN - 1u) & ~(FOUND_ALIGN - 1u);
    to &= ~(FOUND_ALIGN - 1u);
    if (to > from && found_clear(&from, &to))
        op1f_log(2, LOG_FILE, 18, "memory: more spare memory from %s is cut to 0x%08x to 0x%08x: it met a stretch of the spare memory", what, from, to);
    if (stretch_count == (u32)STRETCHES_MOST || to <= from || to - from < FOUND_LEAST + 2u * (u32)GUARD_BYTES) {
        op1f_log(2, LOG_FILE, 13, "memory: no more spare memory from %s: %u bytes from 0x%08x, too little", what, to > from ? to - from : 0u, from);
        return;
    }
    // The found stretches come first, in the order found: an ask fills them before the two fixed stretches, which
    // stay whole longer for the asks that only they can hold (an ask larger than any found stretch). Each stretch is
    // moved with its pointer.
    u32 at = found_count++;
    for (u32 k = stretch_count++; k > at; --k) stretches[k] = stretches[k - 1];
    Stretch* s = &stretches[at];
    guard_set(from);
    guard_set(to - (u32)GUARD_BYTES);
    s->from = from + (u32)GUARD_BYTES;
    s->to = to - (u32)GUARD_BYTES;
    s->used = 0;
    s->closed = 0;
    s->guard_at = 0;
    s->what = what;
    op1f_log(3, LOG_FILE, 12, "memory: more spare memory: %u KiB from 0x%08x to 0x%08x, %s (4 KiB of it a guard at each end)", (to - from) >> 10, from, to, what);
}

// The guards read back: GUARD_STEP words of each guard of each found stretch not yet closed, a frame.
static u32 guard_frames, guard_most, guard_sum;
static inline u32 guard_cycles() {
#ifdef OP1F_HOST
    return 0;
#else
    u32 c;
    asm volatile("%0 = CYCLES;" : "=d"(c));
    return c;
#endif
}
// Whether a record's block lies in a stretch that a guard closed.
static u32 in_closed(const Memory* m) {
    for (u32 k = 0; k < found_count; ++k) {
        const Stretch* s = &stretches[k];
        if (!s->closed || m->block == 0) continue;
        const u32* lo = SPARE_WORDS(s->from, s->to - s->from);
        if (m->block >= lo && m->block < lo + ((s->to - s->from) >> 2)) return 1;
    }
    return 0;
}

// The pack that holds a block of the base's own through a ticket (module/build_pack_memory.cpp): its slot, or -1.
extern "C" int op1f_pack_memory_holder(int handle) OP1F_NAMED("op1f_pack_memory_holder");

static void guard_trip(Stretch* s, u32 address, u32 held) {
    s->closed = 1;
    u32 from = s->from - (u32)GUARD_BYTES, to = s->to + (u32)GUARD_BYTES;
    op1f_log(1, LOG_FILE, 15, "memory: a guard of the spare memory is changed: 0x%08x holds 0x%08x, not 0x%08x, at the %s end of %s (0x%08x to 0x%08x): it gives no more blocks",
             address, held, guard_word(address), address < s->from ? "first" : "last", s->what, from, to);
    const u32* lo = SPARE_WORDS(s->from, s->to - s->from);
    const u32* hi = lo + ((s->to - s->from) >> 2);
    u32 count = unit.count;
    BARRIER();
    for (u32 i = 0; i < count && i < (u32)RECORDS; ++i) {
        const Memory* m = &memories[i];
        if (m->block == 0 || m->block < lo || m->block >= hi) continue;
        // A pack's ask at the start: its name and its pack's. A block of the base's own (its name shares its room with
        // the pool's words): held, the pack that holds it through a ticket; given back, nothing to name.
        if (m->slot < (u32)CARDS) {
            const Op1fCard* card = op1f_cards_2.slots[m->slot].card;
            op1f_log(1, LOG_FILE, 16, "memory: '%s' of '%s' lies in it, %u bytes at 0x%08x", m->name, card ? card->name : "?", m->bytes, (u32)m->block);
        } else if (m->slot == BASES && m->state != (u32)FREE) {
            int slot = op1f_pack_memory_holder((int)i + 1);
            const Op1fCard* card = slot >= 0 && (u32)slot < (u32)CARDS ? op1f_cards_2.slots[slot].card : 0;
            op1f_log(1, LOG_FILE, 16, "memory: a block of %s lies in it, %u bytes at 0x%08x", card ? card->name : "the base", m->bytes, (u32)m->block);
        }
    }
}
static void guards_check() {
    if (found_count == 0) return;
    u32 t0 = guard_cycles();
    for (u32 k = 0; k < found_count; ++k) {
        Stretch* s = &stretches[k];
        if (s->closed) continue;
        u32 low = s->from - (u32)GUARD_BYTES, high = s->to;
        const u32* a = SPARE_WORDS(low, (u32)GUARD_BYTES);
        const u32* b = SPARE_WORDS(high, (u32)GUARD_BYTES);
        u32 at = s->guard_at;
        for (u32 n = 0; n < (u32)GUARD_STEP && !s->closed; ++n, at = (at + 4u) & ((u32)GUARD_BYTES - 1u)) {
            u32 x = a[at >> 2], y = b[at >> 2];
            if (x != guard_word(low + at)) guard_trip(s, low + at, x);
            else if (y != guard_word(high + at)) guard_trip(s, high + at, y);
        }
        s->guard_at = at;
    }
    u32 spent = guard_cycles() - t0;
    if (spent > guard_most) guard_most = spent;
    guard_sum += spent;
    if (++guard_frames == (u32)GUARD_SAY_AT)                                        // once: what the reading costs (the most with the thread's interruptions)
        op1f_log(3, LOG_FILE, 17, "memory: the guards of %u found stretch(es) read back over %u frames, %u words a frame, %u cycles a frame on average, at most %u",
                 found_count, guard_frames, found_count * 2u * (u32)GUARD_STEP, guard_sum >> GUARD_SAY_SHIFT, guard_most);
}

// Heap 1, the C runtime's second heap (24 MiB from 0x82000000), which the firmware hardly uses: its rest at the first
// frame, less HEAP_1_KEPT and a step of FOUND_ALIGN, taken as one block through the runtime's own allocator, with
// interrupts masked as the heap's other calls (it takes no lock), and never given back. A pack that takes a block of
// heap 1 at the firmware's start (before the base's first frame) keeps it; one that asks later finds HEAP_1_KEPT.
static const u32 HEAP_1_KEPT = 1u << 20;
enum { HEAP_1 = 1 };
static const char HEAP_1_WHAT[] = "the rest of heap 1";

static void find_heap_1() {
    u32 mask;
    void* got = 0;
    u32 want = 0;
    MASK_OFF(mask);
    int space = HEAP_FREE(HEAP_1);
    if (space > 0 && (u32)space >= HEAP_1_KEPT + FOUND_LEAST + 2u * FOUND_ALIGN) {
        want = ((u32)space - HEAP_1_KEPT - FOUND_ALIGN) & ~(FOUND_ALIGN - 1u);
        got = HEAP_TAKE(HEAP_1, want);
    }
    int after = HEAP_FREE(HEAP_1);
    MASK_ON(mask);
    if (want == 0) {
        op1f_log(3, LOG_FILE, 13, "memory: no more spare memory from %s: %d bytes free there", HEAP_1_WHAT, space);
        return;
    }
    if (got == 0) {
        op1f_log(2, LOG_FILE, 13, "memory: no more spare memory from %s: no block of %u bytes there (%d free)", HEAP_1_WHAT, want, space);
        return;
    }
    found_add((u32)got, (u32)got + want, HEAP_1_WHAT);
    op1f_log(3, LOG_FILE, 14, "memory: heap 1 keeps %d KiB free", after < 0 ? 0 : after >> 10);
}

// The loader N2's pack room above the packs (16 MiB from 0x85000000): packs are placed in it only at the start, one
// behind the other, and nothing else of the unit writes there. From the end the door works out from the set on disk
// (module/build_r4c_door.cpp op1f_door_room_rest) or the end of the last card's pack, whichever is higher, and
// ROOM_GUARD more, to the room's end; none when the door cannot say (loader N1 among them), and its line says why.
extern "C" int op1f_door_room_rest(unsigned* first, unsigned* end) OP1F_NAMED("op1f_door_room_rest");
static const u32 ROOM_GUARD = 64u << 10;
static const char ROOM_WHAT[] = "the loader's pack room above the packs";
static const char* const ROOM_WHY[] = {                // the door's ROOM_REST_* (module/build_r4c_door.cpp)
    "", "not the loader N2", "a message or an apply under way", "an apply finished or failed at this start", "more entries than it counts",
    "a file of an older pack format", "a read of user/pk failed", "the packs take more than the room" };

static void find_pack_room() {
    u32 first = 0, end = 0;
    if (!op1f_door_room_rest(&first, &end)) {
        op1f_log(3, LOG_FILE, 13, "memory: no more spare memory from %s: the door cannot say where the packs end at this start (%s)", ROOM_WHAT,
                 first != 0 && first < sizeof ROOM_WHY / sizeof ROOM_WHY[0] ? ROOM_WHY[first] : "no reason given");
        return;
    }
    op1f_cards_lists();
    u32 seen = op1f_cards_2.count > (u32)CARDS ? (u32)CARDS : op1f_cards_2.count;
    for (u32 i = 0; i < seen; ++i)
        if (op1f_cards_2.slots[i].card != 0 && op1f_cards_2.slots[i].end > first) first = op1f_cards_2.slots[i].end;
    found_add(first + ROOM_GUARD, end, ROOM_WHAT);
}

// The stretches found, once, at the first frame, before the registration.
static void find_more() {
    stretches_ready();
    if (!SPARE_THERE) return;
    find_heap_1();
    find_pack_room();
}

// The heap asked for `bytes` on `align`, inside the limits: the block on its alignment, or 0 with `why` set.
static u32* take_from_heap(u32 bytes, u32 align, const char** why, u32* free_after) {
    void* got = 0;
    if (bytes > HEAP_MOST - unit.heap) *why = HEAP_PASSED;
    else {
        u32 want = bytes + align;                                                   // room to move the block onto its alignment
        u32 mask;
        MASK_OFF(mask);
        int space = HEAP_FREE(HEAP);
        if (space >= 0 && (u32)space >= want && (u32)space - want >= KEPT) got = HEAP_TAKE(HEAP, want);
        int after = HEAP_FREE(HEAP);
        MASK_ON(mask);
        *free_after = after < 0 ? 0u : (u32)after;
        if (space < 0 || (u32)space < want || (u32)space - want < KEPT) *why = HEAP_KEPT;
        else if (got == 0) *why = HEAP_NONE;
    }
    if (*why) return 0;
    unit.heap += bytes;
    return (u32*)(((u32)got + align - 1u) & ~(align - 1u));
}

// An ask in order, from the spare memory or else the heap: the block on its alignment, or 0 with `why` set; `spare` the
// block's address on the unit when it came from the spare memory.
static u32* take_any(u32 bytes, u32 align, const char** why, u32* free_after, u32* spare) {
    *why = 0;
    *free_after = 0;
    *spare = 0;
    if (bytes > BYTES_MOST) {
        *why = TOO_LARGE;
        return 0;
    }
    u32 address = take_from_spare(bytes, align);
    if (address != 0) {
        *spare = address;
        return SPARE_WORDS(address, bytes);
    }
    return take_from_heap(bytes, align, why, free_after);
}

// One ask, in order: given, or refused with its line. Answers the block on its alignment, or 0.
static u32* take(const char* name, const char* pack, u32 bytes, u32 align) {
    const char* why = 0;
    u32 free_after = 0, spare = 0;
    u32* at = take_any(bytes, align, &why, &free_after, &spare);
    if (why) {
        op1f_log(1, LOG_FILE, 2, "memory: '%s' of '%s' is refused %u bytes: %s", name, pack, bytes, why);
        return 0;
    }
    if (spare != 0)
        op1f_log(3, LOG_FILE, 7, "memory: '%s' of '%s' is given %u bytes at 0x%08x; %u KiB of the spare memory stay", name, pack, bytes, spare, spare_left());
    else
        op1f_log(3, LOG_FILE, 1, "memory: '%s' of '%s' is given %u bytes at 0x%08x; %u KiB stay free", name, pack, bytes, (u32)at, free_after >> 10);
    return at;
}

// Base 41: whether a block given is early, counted when it is.
static u32 early(u32 bytes) {
    if (bytes > EARLY_MOST - unit.early) return 0;
    unit.early += bytes;
    return 1;
}

static void enrol() {
    op1f_cards_lists();                                                             // R20 (base 42)
    u32 seen = op1f_cards_2.count > (u32)CARDS ? (u32)CARDS : op1f_cards_2.count;
    u32 n = unit.count;                                                             // behind any record of the base's own
    for (u32 i = 0; i < seen; ++i) {
        if (op1f_cards_verdict(i) != 0) continue;                                   // a card the base does not use
        const Op1fCardSlot* slot = &op1f_cards_2.slots[i];
        const Op1fCard* card = slot->card;
        if (card->bytes < (u32)CARD_4_BYTES || card->level < 6u || card->asks == 0) continue;
        u32 asks = card->ask_count > (u32)OP1F_ASKS_MOST ? (u32)OP1F_ASKS_MOST : card->ask_count;
        for (u32 k = 0; k < asks; ++k) {
            const Op1fAsk* ask = &card->asks[k];
            if (ask->kind != (u32)OP1F_ASK_MEMORY) continue;
            u32 a = 0, b = 0;
            int plain = 0, why = refused(ask, slot, &a, &b, &plain);
            const Op1fMemory* table = (const Op1fMemory*)ask->what;
            const char* name = plain ? table->head.name : "?";
            if (why == NOT_A_NAME) {
                op1f_log(2, LOG_FILE, 3, "memory: '%s' of '%s' is left aside: %s", name, card->name, "its name is not one the log can show");
                op1f_lost_add(i, card->name, OP1F_LOST_FORM);
                continue;
            }
            if (why == NOT_IN_ORDER) {
                op1f_log(2, LOG_FILE, 4, "memory: '%s' of '%s' is left aside: its table is not in order (%u, %u)", name, card->name, a, b);
                op1f_lost_add(i, card->name, OP1F_LOST_FORM);
                continue;
            }
            if (unit.packs == (u32)MOST) {
                op1f_log(1, LOG_FILE, 2, "memory: '%s' of '%s' is refused %u bytes: %s", name, card->name, table->bytes, "it would be the sixty-fifth");
                op1f_lost_add(i, card->name, OP1F_LOST_MEMORY);
                continue;
            }
            Memory* m = &memories[n];
            m->slot = i;
            m->ask = k;
            m->bytes = table->bytes;
            m->cleared = 0;
            for (u32 c = 0; c < (u32)NAME; ++c) m->name[c] = table->head.name[c];
            m->block = take(m->name, card->name, table->bytes, table->align);
            if (m->block == 0) op1f_lost_add(i, card->name, OP1F_LOST_MEMORY);       // base 70: refused, its line said
            else op1f_lost_hold(i, card->name, 0, m->bytes);                         // base 70: what its pack holds of the memory
            m->early = m->block != 0 ? early(m->bytes) : 0u;
            m->state = m->block != 0 ? (u32)CLEARING : (u32)REFUSED;
            BARRIER();                                                              // the record is whole before the word that counts it
            ++unit.packs;
            unit.count = ++n;
        }
    }
}

// Base 47: why op1f_memory_more refused its last ask (the display thread's).
static const char* refusal = "";

// Base 47: a FREE record of the base's own: with `bytes` 0 the one with the least room of all, else the one with the least
// room that holds `bytes` on `align`. 0 for none.
static Memory* free_record(u32 bytes, u32 align) {
    Memory* best = 0;
    u32 count = unit.count;
    for (u32 i = 0; i < count && i < (u32)RECORDS; ++i) {
        Memory* m = &memories[i];
        if (m->slot != BASES || m->state != (u32)FREE || in_closed(m)) continue;    // a closed stretch's: not handed out again
        if (bytes != 0 && (m->room < bytes || ((u32)m->block & (align - 1u)) != 0)) continue;
        if (best == 0 || m->room < best->room) best = m;
    }
    return best;
}

// Base 47: a record handed `bytes` to clear again over the frames and hand over, as a new block is. Its handle.
static int clear_again(Memory* m, u32 bytes) {
    m->pool.parked = 0;
    m->bytes = bytes;
    m->cleared = 0;
    BARRIER();                                                                      // the record whole before the word that sets it clearing
    m->state = CLEARING;
    return (int)(m - memories) + 1;
}

// A succession of growing requests would otherwise leave every smaller
// allocation behind. Only extend a free block ending exactly at the cursor
// of its own stretch. Startup asks, heap blocks and live addresses stay put.
// Every stretch of the table is walked, the found ones too.
static Memory* grow_free_tail(u32 bytes, u32 align) {
    stretches_ready();
    u32 need = (bytes + 3u) & ~3u;
    for (u32 i = 0; i < unit.count; ++i) {
        Memory* m = &memories[i];
        if (m->slot != BASES || m->state != (u32)FREE || m->room >= need) continue;
        u32 start = m->pool.spare;
        if (!start || (start & (align - 1u))) continue;
        for (u32 k = 0; k < stretch_count; ++k) {
            Stretch* s = &stretches[k];
            if (start < s->from || start >= s->to) continue;                       // not its stretch
            if (s->closed || start + m->room != s->from + s->used) break;            // closed, or not at the stretch's pointer
            if (need > s->to - start) break;
            // Charge the additional capacity against the early clearing
            // budget. Larger blocks fall back to the second pass.
            if (m->early) m->early = early(need - m->room);
            s->used += need - m->room;
            m->room = need;
            return m;
        }
    }
    return 0;
}

// R5: a block for the base's own use. The display thread.
extern "C" int op1f_memory_more(unsigned bytes, unsigned align, const char* whose) {
    if (whose == 0) whose = "the base";
    if (bytes == 0 || align < (u32)ALIGN_LEAST || align > ALIGN_MOST || (align & (align - 1u)) != 0) {
        refusal = NOT_IN_ORDER_ASK;
        op1f_log(1, LOG_FILE, 6, "memory: %s is refused %u bytes: %s", whose, bytes, refusal);
        return OP1F_FAILED;
    }
    if (bytes > BYTES_MOST) {                                                       // base 47: before a block given back is looked at
        refusal = TOO_LARGE;
        op1f_log(1, LOG_FILE, 6, "memory: %s is refused %u bytes: %s", whose, bytes, refusal);
        return OP1F_TOO_LARGE;
    }
    Memory* back = free_record(bytes, align);                                       // base 47: a block given back that holds it
    if (!back) back = grow_free_tail(bytes, align);
    if (back != 0) {
        op1f_log(3, LOG_FILE, 9, "memory: %s is given %u bytes at 0x%08x again, a block of %u bytes given back", whose, bytes, (u32)back->block, back->room);
        return clear_again(back, bytes);
    }
    Memory* over = unit.bases == (u32)MORE ? free_record(0, ALIGN_LEAST) : 0;       // base 47: the table full, a FREE record too small
    if (unit.bases == (u32)MORE && over == 0) {
        refusal = ALL_HELD;
        op1f_log(1, LOG_FILE, 6, "memory: %s is refused %u bytes: %s", whose, bytes, refusal);
        return OP1F_FAILED;
    }
    const char* why = 0;
    u32 free_after = 0, spare = 0;
    u32* at = take_any(bytes, align, &why, &free_after, &spare);
    if (why) {
        refusal = why;
        op1f_log(1, LOG_FILE, 6, "memory: %s is refused %u bytes: %s", whose, bytes, why);
        return why == TOO_LARGE || why == HEAP_PASSED ? OP1F_TOO_LARGE : OP1F_FAILED;
    }
    if (spare != 0)
        op1f_log(3, LOG_FILE, 8, "memory: %s is given %u bytes at 0x%08x; %u KiB of the spare memory stay", whose, bytes, spare, spare_left());
    else
        op1f_log(3, LOG_FILE, 5, "memory: %s is given %u bytes at 0x%08x; %u KiB stay free", whose, bytes, (u32)at, free_after >> 10);
    if (over != 0) {                                                                // base 47: its old block left behind
        op1f_log(2, LOG_FILE, 11, "memory: the base's %u bytes given back at 0x%08x are left behind: it holds %u blocks of its own", over->room, (u32)over->block,
                 (u32)MORE);
        over->pool.spare = spare;
        over->block = at;
        over->room = (bytes + 3u) & ~3u;
        over->early = early(bytes);
        return clear_again(over, bytes);
    }
    u32 n = unit.count;
    Memory* m = &memories[n];
    m->slot = BASES;
    m->ask = n;
    m->bytes = bytes;
    m->cleared = 0;
    m->pool.spare = spare;
    m->pool.parked = 0;
    m->block = at;
    m->room = (bytes + 3u) & ~3u;
    m->early = early(bytes);
    m->state = CLEARING;
    BARRIER();                                                                      // the record is whole before the word that counts it
    ++unit.bases;
    unit.count = n + 1u;
    return (int)(n + 1u);
}

// Base 47: a block of the base's own given back. The display thread.
extern "C" int op1f_memory_less(int handle, const char* whose) {
    if (whose == 0) whose = "the base";
    u32 count = unit.count;
    if (handle <= 0 || (u32)handle > count) return OP1F_FAILED;
    Memory* m = &memories[handle - 1];
    if (m->slot != BASES || (m->state != (u32)CLEARING && m->state != (u32)GIVEN)) return OP1F_FAILED;
    m->state = FREE;
    BARRIER();
    op1f_log(3, LOG_FILE, 10, "memory: %s gives back %u bytes at 0x%08x", whose, m->room, (u32)m->block);
    return 0;
}

// A parked block is already FREE. Every ordinary allocation clears its
// ticket before zeroing starts. Only the original owner may skip clearing,
// and only while its exact contents are still present.
extern "C" int op1f_memory_keep(int handle, u32 owner, u32 ticket) OP1F_NAMED("op1f_memory_keep");
extern "C" int op1f_memory_keep(int handle, u32 owner, u32 ticket) {
    if (!op1f_memory_block(handle)) return OP1F_FAILED;
    Memory* m = &memories[handle - 1];
    m->pool.owner = owner;
    m->pool.parked = ticket;
    m->pool.since = op1f_ms();
    BARRIER();
    m->state = FREE;
    return 0;
}

extern "C" int op1f_memory_retake(u32 owner, u32 ticket, u32* bytes) OP1F_NAMED("op1f_memory_retake");
extern "C" int op1f_memory_retake(u32 owner, u32 ticket, u32* bytes) {
    for (u32 i = 0; i < unit.count; ++i) {
        Memory* m = &memories[i];
        if (m->slot != BASES || m->state != (u32)FREE || m->pool.parked != ticket || m->pool.owner != owner) continue;
        m->pool.parked = 0;
        if (op1f_ms() - m->pool.since >= 2000u || in_closed(m)) return 0;         // a closed stretch's: the pack asks anew
        *bytes = m->bytes;
        BARRIER();
        m->state = GIVEN;
        return (int)i + 1;
    }
    return 0;
}

extern "C" const char* op1f_memory_refusal() {
    return refusal;
}

// ---------------------------------------------------------------- once a frame, on the display thread

// Up to `budget` words of the blocks still to clear of one group (the early ones, or the others), in their order; a
// block cleared whole is handed over. Answers what is left of the budget.
static u32 clear_group(u32 group, u32 budget) {
    u32 count = unit.count;
    for (u32 i = 0; i < count && budget != 0; ++i) {
        Memory* m = &memories[i];
        if (m->state != (u32)CLEARING || m->early != group) continue;
        u32 words = (m->bytes + 3u) >> 2;                                           // the block's bytes rounded up to 4, and nothing else
        u32 end = m->cleared + budget < words ? m->cleared + budget : words;
        volatile u32* block = m->block;
        for (u32 w = m->cleared; w < end; ++w) block[w] = 0;
        budget -= end - m->cleared;
        m->cleared = end;
        if (end == words) {
            BARRIER();                                                              // every word cleared before the word that hands it over
            m->state = GIVEN;
        }
    }
    return budget;
}

// Up to a quarter of a megabyte a frame: the early blocks first, then the others.
static void clear_some() {
    u32 budget = clear_group(1u, (u32)CLEAR_A_FRAME >> 2);                         // words
    clear_group(0u, budget);
}

extern "C" void op1f_memory_frame() OP1F_NAMED("op1f_memory_frame");
extern "C" void op1f_memory_frame() {
    if (!unit.enrolled) {
        find_more();
        enrol();
        BARRIER();
        unit.enrolled = 1;                                                          // the records counted before the word that says they were looked at
        return;
    }
    guards_check();
    clear_some();
}
