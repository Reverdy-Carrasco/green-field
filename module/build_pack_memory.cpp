// Working memory requested from a pack's frame function. Keep the allocator's
// reusable handles private. A ticket belongs to one card and one allocation,
// even when the allocator immediately reuses the same block for that card.
#include "build_r6e_card.h"

extern "C" int op1f_cards_slot(const Op1fCard*) OP1F_NAMED("op1f_cards_slot");
extern "C" unsigned op1f_cards_calling() OP1F_NAMED("op1f_cards_calling");
extern "C" int op1f_memory_more(unsigned, unsigned, const char*) OP1F_NAMED("op1f_memory_more");
extern "C" void* op1f_memory_block(int) OP1F_NAMED("op1f_memory_block");
extern "C" int op1f_memory_less(int, const char*) OP1F_NAMED("op1f_memory_less");
extern "C" int op1f_memory_keep(int, unsigned, unsigned) OP1F_NAMED("op1f_memory_keep");
extern "C" int op1f_memory_retake(unsigned, unsigned, unsigned*) OP1F_NAMED("op1f_memory_retake");

const unsigned op1f_memory_dynamic_1 = 1;

struct PackBlock {
    int ticket, handle;
    unsigned slot, bytes;
};

static PackBlock blocks[OP1F_DYNAMIC_BLOCKS_MOST];
static unsigned last_ticket;

static int frame_slot(const Op1fCard* card) {
    int slot = card ? op1f_cards_slot(card) : -1;
    return slot >= 0 && op1f_cards_calling() == (unsigned)slot + 1u ? slot : -1;
}

static PackBlock* owned_block(int slot, int ticket) {
    if (slot < 0 || ticket <= 0) return 0;
    for (PackBlock& b : blocks)
        if (b.ticket == ticket && b.slot == (unsigned)slot) return &b;
    return 0;
}

// A card name can occupy all sixteen bytes. The allocator logs a C string.
static const char* owner_name(const Op1fCard* card, char (&name)[17]) {
    for (unsigned i = 0; i < sizeof card->name; ++i) name[i] = card->name[i];
    name[16] = 0;
    return name;
}

static PackBlock* available_block() {
    // Never wrap a ticket into a stale one or a negative error code.
    if (last_ticket == 0x7fffffffu) return 0;
    for (PackBlock& b : blocks)
        if (!b.ticket) return &b;
    return 0;
}

static int issue(PackBlock* b, unsigned slot, int handle, unsigned bytes) {
    b->slot = slot;
    b->bytes = bytes;
    b->handle = handle;
    b->ticket = (int)++last_ticket;
    return b->ticket;
}

extern "C" int op1f_memory_request(const Op1fCard* card, unsigned bytes, unsigned align) {
    int slot = frame_slot(card);
    if (slot < 0) return OP1F_NOT_NOW;
    PackBlock* b = available_block();
    if (!b) return OP1F_FAILED;
    char name[17];
    int handle = op1f_memory_more(bytes, align, owner_name(card, name));
    return handle > 0 ? issue(b, slot, handle, bytes) : handle;
}

extern "C" int op1f_memory_park(const Op1fCard* card, int ticket) {
    int slot = frame_slot(card);
    if (slot < 0) return OP1F_NOT_NOW;
    PackBlock* b = owned_block(slot, ticket);
    if (!b) return OP1F_FAILED;
    int result = op1f_memory_keep(b->handle, slot, ticket);
    if (result == 0) b->ticket = 0;
    return result;
}

extern "C" int op1f_memory_resume(const Op1fCard* card, int ticket) {
    int slot = frame_slot(card);
    if (slot < 0) return OP1F_NOT_NOW;
    if (ticket <= 0) return 0;
    PackBlock* b = available_block();
    if (!b) return OP1F_FAILED;
    unsigned bytes = 0;
    int handle = op1f_memory_retake(slot, ticket, &bytes);
    return handle > 0 ? issue(b, slot, handle, bytes) : handle;
}

extern "C" void* op1f_memory_ready(const Op1fCard* card, int ticket) {
    PackBlock* b = owned_block(frame_slot(card), ticket);
    return b ? op1f_memory_block(b->handle) : 0;
}

extern "C" int op1f_memory_release(const Op1fCard* card, int ticket) {
    int slot = frame_slot(card);
    if (slot < 0) return OP1F_NOT_NOW;
    PackBlock* b = owned_block(slot, ticket);
    if (!b) return OP1F_FAILED;
    char name[17];
    int result = op1f_memory_less(b->handle, owner_name(card, name));
    if (result == 0) b->ticket = 0;
    return result;
}

// PERFS counts requests while clearing, and stops counting on release.
extern "C" unsigned op1f_pack_memory_bytes(unsigned slot) OP1F_NAMED("op1f_pack_memory_bytes");
extern "C" unsigned op1f_pack_memory_bytes(unsigned slot) {
    unsigned bytes = 0;
    for (const PackBlock& b : blocks)
        if (b.ticket && b.slot == slot) bytes += b.bytes;
    return bytes;
}

// The memory unit's guard names the pack that holds a block of the base's own through a ticket: the slot of the live
// ticket on `handle`, or -1 (a block the base holds for itself, or one given back).
extern "C" int op1f_pack_memory_holder(int handle) OP1F_NAMED("op1f_pack_memory_holder");
extern "C" int op1f_pack_memory_holder(int handle) {
    for (const PackBlock& b : blocks)
        if (b.ticket && b.handle == handle) return (int)b.slot;
    return -1;
}
