// Host test of the memory unit's spare memory (module/build_r5_memory.cpp): where packs' asks and the base's own are
// given, stretch by stretch, with the stretches of memory found at the start. One case a run (the unit keeps its state
// in its own statics), named by the first argument; `list` names them all. Built for a 32-bit target (the card header
// holds four-byte addresses):
//   em++ -std=c++17 -DOP1F_HOST -DOP1F_SPARE_R19_HOST -sALLOW_MEMORY_GROWTH=1 -I module -I tools/tests/host/spare
//        tools/tests/host/spare_test.cpp -o <out>.js && node <out>.js <case>
// tools/tests/test_spare.py runs it, every case.
//
// The stand-ins: the unit's addresses 0x82000000..0x8a000000 are PC memory (mock_spare_words); heap 0 hands out PC
// memory up to its free count; heap 1 hands out the unit's addresses from where its last block ended, as the C
// runtime's heap does from its top; the door answers the rest of the loader's room as a case sets it; the cards list
// holds the cases' cards. Every heap call must come with interrupts masked.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

typedef unsigned int u32;

static const u32 RAM_FROM = 0x82000000u, RAM_TO = 0x8a000000u;
static u32* ram;
static int failures;
static char lines[256][200];
static int line_count;

#define CHECK(c) do { if (!(c)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

unsigned* mock_spare_words(unsigned address, unsigned bytes) {
    if (address < RAM_FROM || address > RAM_TO || bytes > RAM_TO - address) {
        std::printf("FAIL: spare words outside the stand-in: 0x%08x, %u bytes\n", address, bytes);
        std::exit(2);
    }
    return ram + ((address - RAM_FROM) >> 2);
}

static unsigned masked;
static int unmasked_heap_calls;
unsigned mock_mask() {
    ++masked;
    return 0;
}
void mock_unmask(unsigned) {
    --masked;
}

// Heap 0: PC memory. Heap 1: the unit's addresses, from heap1_next on, heap1_free bytes free.
static u32 heap0_free = 0;
static u32 heap1_next = 0x82c00048u, heap1_free = 0, heap1_takes = 0, heap1_largest_cut = 0;
void* mock_heap_take(int index, unsigned bytes) {
    if (!masked) ++unmasked_heap_calls;
    if (index == 0) {
        if (bytes > heap0_free) return 0;
        heap0_free -= bytes;
        return std::calloc(1, bytes);
    }
    if (index == 1) {
        ++heap1_takes;
        if (bytes + 8u > heap1_free - heap1_largest_cut || heap1_free < 8u) return 0;
        u32 at = heap1_next + 8u;                       // a block's head before it, as the runtime's heap keeps one
        heap1_next += bytes + 8u;
        heap1_free -= bytes + 8u;
        return (void*)(unsigned long)at;
    }
    return 0;
}
int mock_heap_free(int index) {
    if (!masked) ++unmasked_heap_calls;
    return index == 0 ? (int)heap0_free : index == 1 ? (int)heap1_free : -1;
}

#include "../../../module/build_r5_memory.cpp"

// The cards unit, the log, the lost-place box and the door.
Op1fCards2 op1f_cards_2;
static u32 cards_used;
extern "C" void op1f_cards_lists() {}
extern "C" int op1f_cards_verdict(unsigned slot) {
    return slot < cards_used ? 0 : 1;
}
extern "C" void op1f_log(int, const char*, int, const char* format, ...) {
    va_list a;
    va_start(a, format);
    if (line_count < 256) std::vsnprintf(lines[line_count++], sizeof lines[0], format, a);
    va_end(a);
}
static char lost_names[16][17];
static u32 lost_count;
extern "C" void op1f_lost_told(unsigned, const char* pack, unsigned why, unsigned, unsigned) {
    if (lost_count < 16 && why == OP1F_LOST_MEMORY) std::snprintf(lost_names[lost_count++], 17, "%s", pack);
}
static int lost_named(const char* name) {
    for (u32 i = 0; i < lost_count; ++i)
        if (std::strcmp(lost_names[i], name) == 0) return 1;
    return 0;
}
extern "C" void op1f_lost_hold(unsigned, const char*, unsigned, unsigned) {}
// The pack memory unit (module/build_pack_memory.cpp, linked beside): the calling card's slot, and the clock.
static unsigned calling, now_ms;
extern "C" int op1f_cards_slot(const Op1fCard* card) {
    for (u32 i = 0; i < op1f_cards_2.count; ++i)
        if (op1f_cards_2.slots[i].card == card) return (int)i;
    return -1;
}
extern "C" unsigned op1f_cards_calling() { return calling; }
extern "C" unsigned op1f_ms() { return now_ms; }
extern "C" int op1f_memory_request(const Op1fCard* card, unsigned bytes, unsigned align);
extern "C" int op1f_memory_park(const Op1fCard* card, int ticket);
extern "C" int op1f_memory_resume(const Op1fCard* card, int ticket);
extern "C" void* op1f_memory_ready(const Op1fCard* card, int ticket);
extern "C" int op1f_memory_release(const Op1fCard* card, int ticket);
static int door_answers = 0;
static u32 door_first = 0, door_end = 0, door_why = 0;
extern "C" int op1f_door_room_rest(unsigned* first, unsigned* end) {
    if (!door_answers) {
        *first = door_why;                              // why it cannot say (the door's ROOM_REST_*)
        return 0;
    }
    *first = door_first;
    *end = door_end;
    return 1;
}

// A pack's card with its memory asks (up to eight), in the cards list's next slot; its pack's room from `first` to `end`.
struct Pack {
    Op1fCard card;
    Op1fAsk asks[8];
    Op1fMemory tables[8];
};
static Pack packs[32];
static void pack(const char* name, const u32* bytes, u32 count, u32 first = 0x85000000u, u32 end = 0x85010000u) {
    Pack* p = &packs[cards_used];
    std::memset(p, 0, sizeof *p);
    p->card.bytes = OP1F_CARD_LEVEL_4_BYTES;
    p->card.level = 6;
    std::snprintf(p->card.name, sizeof p->card.name, "%s", name);
    for (u32 k = 0; k < count; ++k) {
        Op1fMemory* t = &p->tables[k];
        t->head.bytes = sizeof(Op1fMemory);
        std::snprintf(t->head.name, sizeof t->head.name, "m%u", k);
        t->bytes = bytes[k];
        t->align = 32;
        p->asks[k].kind = OP1F_ASK_MEMORY;
        p->asks[k].bytes = sizeof(Op1fMemory);
        p->asks[k].what = t;
    }
    p->card.asks = p->asks;
    p->card.ask_count = count;
    op1f_cards_2.slots[cards_used].card = &p->card;
    op1f_cards_2.slots[cards_used].first = first;
    op1f_cards_2.slots[cards_used].end = end;
    op1f_cards_2.count = ++cards_used;
}

// The frames until every block is handed over (at most `most`).
static void frames(int most = 2000) {
    for (int f = 0; f < most; ++f) op1f_memory_frame();
}

// Where the line of ask `ask` of `name` says it was given (its unit address, spare or heap), or 0 when refused.
static u32 given_at(const char* name, u32 ask) {
    char head[64];
    std::snprintf(head, sizeof head, "memory: 'm%u' of '%s' is given ", ask, name);
    for (int i = 0; i < line_count; ++i) {
        if (std::strncmp(lines[i], head, std::strlen(head)) != 0) continue;
        const char* at = std::strstr(lines[i], " at 0x");
        return at ? (u32)std::strtoul(at + 4, 0, 16) : 0;
    }
    return 0;
}
static int refused(const char* name, u32 ask) {
    char head[64];
    std::snprintf(head, sizeof head, "memory: 'm%u' of '%s' is refused", ask, name);
    for (int i = 0; i < line_count; ++i)
        if (std::strncmp(lines[i], head, std::strlen(head)) == 0) return 1;
    return 0;
}
static int line_has(const char* part) {
    for (int i = 0; i < line_count; ++i)
        if (std::strstr(lines[i], part)) return 1;
    return 0;
}
static void dump() {
    for (int i = 0; i < line_count; ++i) std::printf("  | %s\n", lines[i]);
}

// Every block a case's packs were given: handed over whole and cleared, and none overlapping another (unit addresses).
static void blocks_whole() {
    u32 n = 0, from[64], to[64];
    for (u32 c = 0; c < cards_used; ++c) {
        const Pack* p = &packs[c];
        for (u32 k = 0; k < p->card.ask_count; ++k) {
            u32 at = given_at(p->card.name, k);
            if (at == 0) continue;
            u32* block = (u32*)op1f_memory(&p->card, k);
            CHECK(block != 0);
            if (block == 0) continue;
            int zero = 1;
            for (u32 w = 0; w < (p->tables[k].bytes + 3u) >> 2; w += 4093) zero &= block[w] == 0;
            CHECK(zero);
            CHECK((at & 31u) == 0);
            if (at >= RAM_FROM && at < RAM_TO) {
                from[n] = at;
                to[n++] = at + p->tables[k].bytes;
            }
        }
    }
    for (u32 i = 0; i < n; ++i)
        for (u32 j = i + 1; j < n; ++j) CHECK(to[i] <= from[j] || to[j] <= from[i]);
}

static const u32 MIB = 1u << 20;

// Today's first fit with nothing found: the two fixed stretches in order, then heap 0.
static void case_fixed_first_fit() {
    u32 a[] = {9 * MIB, 30000000u, 20 * MIB};            // each larger than any stretch found here
    pack("alpha", a, 3);
    frames();
    CHECK(given_at("alpha", 0) == 0x86000000u);
    CHECK(given_at("alpha", 1) == 0x88040000u);
    CHECK(given_at("alpha", 2) == 0x86900000u);
    blocks_whole();
    CHECK(op1f_memory_spare_bytes() >= 66846720u - 9 * MIB - 30000000u - 20 * MIB);
}

// The two fixed stretches full and nothing found: a further ask goes to heap 0, and with heap 0 short it is refused.
static void case_fixed_full_then_heap() {
    heap0_free = 20 * MIB;                              // 8 MiB kept: 12 MiB can be given
    u32 a[] = {32 * MIB, 33292288u, 9 * MIB, 11 * MIB};
    pack("alpha", a, 4);
    frames();
    CHECK(given_at("alpha", 0) == 0x86000000u);
    CHECK(given_at("alpha", 1) == 0x88040000u);
    CHECK(given_at("alpha", 2) != 0 && given_at("alpha", 2) < RAM_FROM);   // heap 0's PC memory
    CHECK(refused("alpha", 3));
    blocks_whole();
}

// Heap 1's rest: taken once at the first frame, less what it keeps free, and a stretch of its own.
static void case_heap1_rest() {
    heap1_free = 12582912u;                             // 8 tracks' cache took the other 12 MiB before the base's first frame
    u32 a[] = {32 * MIB, 33292288u, 11000000u};
    pack("alpha", a, 3);
    frames();
    u32 at = given_at("alpha", 2);
    CHECK(at >= 0x82c00048u && at + 11000000u <= 0x83800000u);
    CHECK(heap1_takes == 1);
    CHECK(heap1_free >= 1 * MIB && heap1_free < 1 * MIB + 64 * 1024);     // about a megabyte kept free in heap 1
    CHECK(unmasked_heap_calls == 0);
    CHECK(line_has("of heap 1"));
    blocks_whole();
}

// Heap 1 with less than a stretch's least free, or a take it answers 0 for: nothing taken from it, a line, no stretch.
static void case_heap1_none() {
    heap1_free = 1 * MIB + 512 * 1024;
    u32 a[] = {32 * MIB, 33292288u, 9 * MIB};
    pack("alpha", a, 3);
    frames();
    CHECK(heap1_takes == 0);
    CHECK(refused("alpha", 2));
    CHECK(line_has("heap 1"));
}
static void case_heap1_refuses() {
    heap1_free = 12582912u;
    heap1_largest_cut = 12582912u;                      // free, but in no block large enough
    u32 a[] = {32 * MIB, 33292288u, 9 * MIB};
    pack("alpha", a, 3);
    frames();
    CHECK(heap1_takes == 1);
    CHECK(refused("alpha", 2));
    CHECK(line_has("heap 1"));
    CHECK(unmasked_heap_calls == 0);
}

// The loader N2's room above the packs: from the end the door works out from the set on disk, or the end of the last
// card's pack when that is higher, to the room's end.
static void case_pack_room() {
    door_answers = 1;
    door_first = 0x85634000u;
    door_end = 0x86000000u;
    u32 a[] = {32 * MIB, 33292288u, 9 * MIB};
    pack("alpha", a, 3, 0x85000000u, 0x85100000u);
    frames();
    u32 at = given_at("alpha", 2);
    CHECK(at >= 0x85634000u && at + 9 * MIB <= 0x86000000u);
    CHECK(line_has("pack room"));
    blocks_whole();
}
static void case_pack_room_card_higher() {
    door_answers = 1;
    door_first = 0x85634000u;
    door_end = 0x86000000u;
    u32 b[] = {32 * MIB, 33292288u};
    pack("alpha", b, 2, 0x85000000u, 0x85100000u);
    u32 a[] = {6 * MIB};
    pack("beta", a, 1, 0x85600000u, 0x85700010u);       // a card's pack ends above what the door said
    frames();
    u32 at = given_at("beta", 0);
    CHECK(at >= 0x85700010u && at + 6 * MIB <= 0x86000000u);
}
static void case_pack_room_unknown() {
    door_answers = 0;                                   // the door cannot say (loader N1, an apply under way, ...)
    u32 a[] = {32 * MIB, 33292288u, 9 * MIB};
    pack("alpha", a, 3);
    frames();
    CHECK(refused("alpha", 2));
    CHECK(line_has("pack room"));
}
// A read of user/pk that failed in the door's walk: the door answers no stretch, and the line says why.
static void case_pack_room_read_failed() {
    door_answers = 0;
    door_why = 6;                                       // ROOM_REST_READ
    u32 a[] = {32 * MIB, 33292288u, 9 * MIB};
    pack("alpha", a, 3);
    frames();
    CHECK(refused("alpha", 2));
    CHECK(line_has("a read of user/pk failed"));
    CHECK(!line_has("more spare memory: "));
}

// Where a found stretch's line says it lies: its first byte and the byte behind it, or 0.
static void found_at(const char* what, u32* from, u32* to) {
    *from = *to = 0;
    for (int i = 0; i < line_count; ++i) {
        const char* f = std::strstr(lines[i], "KiB from 0x");
        if (!std::strstr(lines[i], "more spare memory: ") || !std::strstr(lines[i], what) || !f) continue;
        *from = (u32)std::strtoul(f + 9, 0, 16);
        *to = (u32)std::strtoul(std::strstr(f, " to 0x") + 4, 0, 16);
    }
}
// The door's room end past the first fixed stretch's first byte (a loader's record that says more than N2's 16 MiB):
// the stretch stops where that fixed stretch begins, and an ask that only fitted across it is refused, not given there.
static void case_pack_room_clear_of_fixed() {
    door_answers = 1;
    door_first = 0x85634000u;
    door_end = 0x86400000u;
    u32 a[] = {32 * MIB, 33292288u, 10 * MIB};
    pack("alpha", a, 3);
    frames();
    u32 from = 0, to = 0;
    found_at("pack room", &from, &to);
    CHECK(from != 0 && to <= 0x86000000u);
    CHECK(line_has("is cut to"));
    CHECK(given_at("alpha", 0) == 0x86000000u);
    CHECK(refused("alpha", 2));                         // 10 MiB: more than the room's rest
    blocks_whole();
}
// The door's first byte inside heap 1's stretch: the pack room's stretch begins behind it.
static void case_pack_room_clear_of_found() {
    heap1_free = 12582912u;
    door_answers = 1;
    door_first = 0x83000000u;
    door_end = 0x86000000u;
    u32 a[] = {32 * MIB, 33292288u, 9 * MIB, 9 * MIB};
    pack("alpha", a, 4, 0x82f00000u, 0x82f10000u);       // its card's pack below the door's first byte
    frames();
    u32 hf = 0, ht = 0, rf = 0, rt = 0;
    found_at("heap 1", &hf, &ht);
    found_at("pack room", &rf, &rt);
    CHECK(hf != 0 && rf != 0);
    CHECK(rf >= ht && rt <= 0x86000000u);
    CHECK(line_has("is cut to"));
    blocks_whole();
}

// The found stretches come first: a small ask lands in one of them, and the fixed stretches stay whole for the large.
// A real 50-pack set in short: 21.8 MB of medium asks, then two asks of 30,000,000 bytes, both given.
static void case_found_first() {
    heap1_free = 12582912u;
    door_answers = 1;
    door_first = 0x85634000u;
    door_end = 0x86000000u;
    u32 medium[] = {3145728u, 2953780u, 2430000u, 2097152u, 917504u, 917504u, 1048576u, 930816u};
    pack("alpha", medium, 8);
    u32 more[] = {786432u, 211200u, 211200u, 211200u, 211200u, 163840u, 1048576u, 1048576u};
    pack("beta", more, 8);
    u32 big1[] = {30000000u};
    pack("memtest", big1, 1);
    u32 big2[] = {30000000u};
    pack("superior", big2, 1);
    u32 late[] = {1048576u, 2097152u, 524288u};
    pack("vtape", late, 3);
    frames();
    CHECK(given_at("alpha", 0) != 0 && given_at("alpha", 0) < 0x86000000u);   // in a found stretch
    CHECK(given_at("memtest", 0) != 0);
    CHECK(given_at("superior", 0) != 0);
    for (u32 c = 0; c < cards_used; ++c)
        for (u32 k = 0; k < packs[c].card.ask_count; ++k) CHECK(!refused(packs[c].card.name, k));
    blocks_whole();
}

// The base's own asks use the found stretches too, and the spare memory's count holds them.
static void case_base_own() {
    heap1_free = 12582912u;
    u32 a[] = {32 * MIB, 33292288u};
    pack("alpha", a, 2);
    frames(1);                                          // the registration
    u32 left = op1f_memory_spare_bytes();
    CHECK(left > 10 * MIB);                             // heap 1's stretch, less the fixed stretches' bytes
    int handle = op1f_memory_more(4 * MIB, 32, "test");
    CHECK(handle > 0);
    CHECK(op1f_memory_spare_bytes() == left - 4 * MIB);
    frames();
    CHECK(op1f_memory_block(handle) != 0);
}

// The guards at each found stretch's ends: the first block given from a found stretch starts behind its first guard, the
// guard words hold their pattern, and frames that change nothing say nothing.
static void case_guard_set() {
    heap1_free = 12582912u;
    door_answers = 1;
    door_first = 0x85634000u;
    door_end = 0x86000000u;
    u32 a[] = {32 * MIB, 33292288u, 9 * MIB, 6 * MIB};
    pack("alpha", a, 4);
    frames();
    u32 h = given_at("alpha", 2), r = given_at("alpha", 3);
    CHECK(h == 0x82c01000u + 4096u);                    // heap 1's stretch from 0x82c01000, its first guard before the block
    CHECK(r >= 0x85634000u + 65536u + 4096u);           // the pack room's stretch, behind the 64 KiB and the guard
    CHECK(*mock_spare_words(0x82c01000u, 4) != 0);      // a guard word holds its pattern
    frames(200);
    CHECK(!line_has("is changed"));
    blocks_whole();
}
// Where heap 1's stretch ends, its last guard included (its line's " to 0x"), or 0.
static u32 heap1_to() {
    u32 to = 0;
    for (int i = 0; i < line_count; ++i)
        if (std::strstr(lines[i], "the rest of heap 1") && std::strstr(lines[i], " to 0x")) to = (u32)std::strtoul(std::strstr(lines[i], " to 0x") + 4, 0, 16);
    return to;
}
// A word of a guard written by someone else: one line names the stretch and the word, one the pack's ask in it; no pack
// is told it lost its place (nothing was switched off, and no memory ran out); the stretch gives no more blocks (a base
// ask after it goes elsewhere), and its rest no longer counts in the spare memory's free bytes (PERFS's FREE).
static void case_guard_trip() {
    heap1_free = 12582912u;
    heap0_free = 12 * MIB;                              // 8 MiB kept: room for the base's ask once the stretch is closed
    u32 a[] = {32 * MIB, 33292288u, 9 * MIB};
    pack("alpha", a, 3);
    u32 b[] = {1 * MIB};
    pack("beta", b, 1);
    frames();
    CHECK(given_at("alpha", 2) == 0x82c02000u);
    u32 to = heap1_to();
    CHECK(to > 0x82c02000u);
    u32 free_before = op1f_memory_spare_bytes();
    u32 rest = (to - 4096u) - (0x82c02000u + 9 * MIB) - 1 * MIB;   // heap 1's stretch after alpha's and beta's asks
    *mock_spare_words(to - 4096u + 8u, 4) = 0x12345678u;   // inside the high guard of heap 1's stretch
    frames(200);
    CHECK(line_has("is changed"));
    CHECK(line_has("the rest of heap 1"));
    CHECK(line_has("'m2' of 'alpha' lies in it"));
    CHECK(line_has("'m0' of 'beta' lies in it"));
    CHECK(lost_count == 0);                             // no OP1F_LOST_MEMORY: not "IS OFF: NO MEMORY LEFT"
    CHECK(op1f_memory_spare_bytes() == free_before - rest);
    int handle = op1f_memory_more(256 * 1024, 32, "test");
    frames();
    u32 at = (u32)(unsigned long)op1f_memory_block(handle);
    CHECK(handle > 0 && at != 0 && (at < 0x82c01000u || at >= to));   // not from the tripped stretch, which had room for it
}
// A pack's on-demand blocks (tickets, module/build_pack_memory.cpp) in a found stretch that a guard closes: the line names
// the pack that holds a ticket's block, a block parked in it is not taken back, and neither a block given back in it nor
// its pointer's end hands memory out again: a new ask goes elsewhere.
static void case_guard_trip_tickets() {
    heap1_free = 12582912u;
    heap0_free = 12 * MIB;
    u32 a[] = {32 * MIB, 33292288u};                    // the fixed stretches full: the tickets go to heap 1's stretch
    pack("alpha", a, 2);
    pack("beta", 0, 0);
    frames();
    const Op1fCard* beta = &packs[1].card;
    calling = 2;                                        // beta's frame
    int t1 = op1f_memory_request(beta, 1 * MIB, 32);
    int t2 = op1f_memory_request(beta, 1 * MIB, 32);
    int t3 = op1f_memory_request(beta, 512 * 1024, 32);
    CHECK(t1 > 0 && t2 > 0 && t3 > 0);
    frames();
    u32 to = heap1_to();
    u32 p1 = (u32)(unsigned long)op1f_memory_ready(beta, t1);
    CHECK(p1 == (u32)(unsigned long)mock_spare_words(0x82c02000u, 4));   // the first block of heap 1's stretch
    CHECK(op1f_memory_park(beta, t2) == 0);
    CHECK(op1f_memory_release(beta, t3) == 0);
    *mock_spare_words(0x82c01000u + 16u, 4) = 0;        // inside the low guard of heap 1's stretch
    frames(200);
    CHECK(line_has("is changed"));
    CHECK(line_has("a block of beta lies in it"));
    CHECK(lost_count == 0);
    CHECK(op1f_memory_resume(beta, t2) <= 0);           // parked in the closed stretch: not taken back
    const u32* lo = mock_spare_words(0x82c01000u, 4);
    const u32* hi = mock_spare_words(to - 4u, 4) + 1;
    int t4 = op1f_memory_request(beta, 900 * 1024, 32); // t2's parked megabyte would hold it
    int t5 = op1f_memory_request(beta, 2 * MIB, 32);    // t3's block, at the stretch's pointer, would grow to it
    CHECK(t4 > 0 && t5 > 0);
    frames();
    const u32* p4 = (const u32*)op1f_memory_ready(beta, t4);
    const u32* p5 = (const u32*)op1f_memory_ready(beta, t5);
    CHECK(p4 != 0 && (p4 < lo || p4 >= hi));
    CHECK(p5 != 0 && (p5 < lo || p5 >= hi));
    calling = 0;
}

struct Case { const char* name; void (*run)(); };
static const Case CASES[] = {
    {"fixed_first_fit", case_fixed_first_fit}, {"fixed_full_then_heap", case_fixed_full_then_heap},
    {"heap1_rest", case_heap1_rest}, {"heap1_none", case_heap1_none}, {"heap1_refuses", case_heap1_refuses},
    {"pack_room", case_pack_room}, {"pack_room_card_higher", case_pack_room_card_higher},
    {"pack_room_unknown", case_pack_room_unknown}, {"pack_room_read_failed", case_pack_room_read_failed},
    {"pack_room_clear_of_fixed", case_pack_room_clear_of_fixed}, {"pack_room_clear_of_found", case_pack_room_clear_of_found},
    {"found_first", case_found_first}, {"base_own", case_base_own},
    {"guard_set", case_guard_set}, {"guard_trip", case_guard_trip}, {"guard_trip_tickets", case_guard_trip_tickets},
};

int main(int argc, char** argv) {
    if (argc < 2 || std::strcmp(argv[1], "list") == 0) {
        for (const Case& c : CASES) std::printf("%s\n", c.name);
        return 0;
    }
    // On the unit's alignment, so that a block's PC address is on its alignment as its unit address is (4 KiB, the most).
    char* raw = (char*)std::calloc(((RAM_TO - RAM_FROM) >> 2) + 1024, 4);
    if (!raw) return 3;
    ram = (u32*)(raw + ((4096u - (u32)((unsigned long)raw & 4095u)) & 4095u));
    for (const Case& c : CASES) {
        if (std::strcmp(c.name, argv[1]) != 0) continue;
        c.run();
        if (failures) dump();
        std::printf("case: %s %s\n", c.name, failures ? "FAILED" : "ok");
        return failures ? 1 : 0;
    }
    std::printf("no case %s\n", argv[1]);
    return 4;
}
