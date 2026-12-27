// Link the real memory unit and pack API, each against its own card header.
#include "build_r6e_card.h"
#define OP1F_BUILD_R3_CARD_H
#include "build_r3_base.h"
#include <cassert>
#include <cstdio>

Op1fCards2 op1f_cards_2;
static Op1fCard cards[2];
static unsigned calling, now;
extern "C" int op1f_cards_slot(const Op1fCard* card) {
    return card == cards ? 0 : card == cards + 1 ? 1 : -1;
}
extern "C" unsigned op1f_cards_calling() { return calling; }
extern "C" unsigned op1f_ms() { return now; }
extern "C" int op1f_cards_verdict(unsigned) { return 0; }
extern "C" void op1f_cards_lists() {}
extern "C" void op1f_log(int, const char*, int, const char*, ...) {}
extern "C" void op1f_lost_hold(unsigned, const char*, unsigned, unsigned) {}
extern "C" void op1f_lost_told(unsigned, const char*, unsigned, unsigned, unsigned) {}
// The door cannot say where the packs end (as under the loader N1): no stretch from the pack room.
extern "C" int op1f_door_room_rest(unsigned* first, unsigned*) {
    *first = 1;
    return 0;
}
extern "C" void op1f_memory_frame();
extern "C" unsigned op1f_memory_spare_bytes();
extern "C" unsigned op1f_pack_memory_bytes(unsigned);

static unsigned* page(int ticket) {
    for (unsigned i = 0; i < 4; ++i) {
        assert(!op1f_memory_ready(cards + calling - 1, ticket));
        op1f_memory_frame();
    }
    auto* p = static_cast<unsigned*>(op1f_memory_ready(cards + calling - 1, ticket));
    assert(p && !((unsigned)p & 31u));
    return p;
}

int main() {
    op1f_memory_frame();
    const unsigned initial = op1f_memory_spare_bytes();
    const unsigned size = OP1F_MEMORY_PAGE_BYTES;
    const unsigned last = size / sizeof(unsigned) - 1;
    assert(op1f_memory_page(cards) == OP1F_NOT_NOW);
    calling = 1;
    assert(op1f_memory_page(0) == OP1F_NOT_NOW);
    assert(op1f_memory_page(cards + 1) == OP1F_NOT_NOW);
    assert(op1f_memory_request(cards, OP1F_MEMORY_MOST + 1u, 32) == OP1F_TOO_LARGE);
    assert(op1f_memory_request(cards, 1024, 3) == OP1F_FAILED);
    assert(op1f_memory_spare_bytes() == initial);

    int a = op1f_memory_page(cards);
    assert(a > 0 && op1f_pack_memory_bytes(0) == size);
    assert(op1f_memory_park(cards, a) == OP1F_FAILED);  // still clearing
    assert(op1f_memory_release(cards, a) == 0);
    assert(op1f_memory_release(cards, a) == OP1F_FAILED);
    int b = op1f_memory_page(cards);
    assert(b > 0 && b != a && !op1f_memory_ready(cards, a));
    unsigned* p = page(b);
    p[0] = p[last] = 42;
    calling = 2;
    assert(!op1f_memory_ready(cards, b) && !op1f_memory_ready(cards + 1, b));
    assert(op1f_memory_release(cards, b) == OP1F_NOT_NOW);
    assert(op1f_memory_release(cards + 1, b) == OP1F_FAILED);
    assert(op1f_memory_park(cards + 1, b) == OP1F_FAILED);

    calling = 1;
    now = 0xffffff00u;
    assert(op1f_memory_park(cards, b) == 0 && !op1f_pack_memory_bytes(0));
    assert(!op1f_memory_ready(cards, b));
    calling = 2;
    assert(!op1f_memory_resume(cards + 1, b));
    calling = 1;
    now += 1999;
    int c = op1f_memory_resume(cards, b);
    assert(c > 0 && c != b && !op1f_memory_resume(cards, b));
    assert(op1f_memory_ready(cards, c) == p && p[0] == 42 && p[last] == 42);
    assert(op1f_memory_release(cards, b) == OP1F_FAILED);
    assert(op1f_memory_park(cards, c) == 0);
    now += 2000;
    assert(!op1f_memory_resume(cards, c));

    // Another pack can take the page immediately. It gets fresh zeros.
    int d = op1f_memory_page(cards);
    p = page(d);
    p[0] = p[last] = 99;
    assert(op1f_memory_park(cards, d) == 0);
    calling = 2;
    int e = op1f_memory_page(cards + 1);
    assert(page(e) == p && !p[0] && !p[last]);
    assert(!op1f_memory_release(cards + 1, e));
    calling = 1;
    assert(!op1f_memory_resume(cards, d));

    // The old allocator stranded 1 + 2 + ... MiB. Each free tail can grow
    // in place up to the end of its own stretch.
    for (unsigned n = 1; n <= 32; ++n) {
        int t = op1f_memory_request(cards, n * size, 32);
        assert(t > 0 && op1f_memory_spare_bytes() == initial - n * size);
        for (unsigned frame = 0; frame < 4 * n; ++frame) op1f_memory_frame();
        assert(op1f_memory_ready(cards, t) == p);
        assert(!p[0] && !p[n * size / sizeof(unsigned) - 1]);
        p[0] = 1;
        assert(!op1f_memory_release(cards, t));
    }

    // A live neighbour prevents growth through its storage.
    int big = op1f_memory_request(cards, 32 * size, 32);
    int small = op1f_memory_page(cards);
    int neighbour = op1f_memory_page(cards);
    assert(big > 0 && small > 0 && neighbour > 0);
    assert(!op1f_memory_release(cards, small));
    int larger = op1f_memory_request(cards, 2 * size, 32);
    assert(larger > 0 && op1f_memory_spare_bytes() == initial - 36 * size);
    assert(!op1f_memory_release(cards, larger));
    assert(!op1f_memory_release(cards, neighbour));
    assert(!op1f_memory_release(cards, big));

    int tickets[OP1F_DYNAMIC_BLOCKS_MOST];
    for (int& t : tickets) {
        t = op1f_memory_request(cards, 32, 32);
        assert(t > 0);
    }
    assert(op1f_memory_page(cards) == OP1F_FAILED);
    for (int t : tickets) assert(!op1f_memory_release(cards, t));
    assert(!op1f_pack_memory_bytes(0));
    puts("pack memory tests passed");
}
