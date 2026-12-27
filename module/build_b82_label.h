// Base 82: a label in the unit's lists (module/build_r6e_card.h, "Base 82: a label in the unit's lists"). What the five
// units that add rows to the unit's lists share (the sequencers', the effects', the engines', the LFO layers' and the
// drum engines'): where each kind's table holds its label, the label read from a table, and the rule that a label shows
// only where no other row of its list shows it or is named so. Each unit reads its own list's rows and says its own lines;
// nothing here calls the firmware or keeps a word. A unit that includes this header reads its own card header too: the
// places below are numbers of their own, held to the header's for packs where a unit reads that header.

#ifndef OP1F_BUILD_B82_LABEL_H
#define OP1F_BUILD_B82_LABEL_H

// Where the label stands in each kind's table, behind the kind's latest form, and its room.
enum {
    OP1F_B82_LABEL = 16,                // 1 to 15 characters, zero padded
    OP1F_B82_AT_SEQUENCER = 48,         // behind level 5's Op1fSequencer
    OP1F_B82_AT_EFFECT = 196,           // behind base 65's Op1fEffectMore
    OP1F_B82_AT_ENGINE = 292,           // behind base 65's Op1fEngineMore
    OP1F_B82_AT_LFO = 36,               // behind base 47's Op1fLfoWave
    OP1F_B82_AT_DRUM_ENGINE = 56        // behind base 65's Op1fDrumVoicesMore
};

// Why a label does not show (0: it shows, or the table has none).
enum { OP1F_B82_SHOWN = 0, OP1F_B82_NOT_IN_ORDER = 1, OP1F_B82_TAKEN = 2 };

// The label of a table whose head says `bytes` (the base uses no card whose ask's table does not lie whole in its pack):
// its text, ending inside its sixteen bytes; or 0, `*why` OP1F_B82_SHOWN, when the table is too short to hold one or the
// label's first byte is 0; or 0, `*why` OP1F_B82_NOT_IN_ORDER, when it is not 1 to 15 characters of a-z, 0-9, '-', '_'
// and, where `space`, ' ', then zeros to the sixteenth byte.
static inline const char* op1f_b82_label_in(const void* table, unsigned bytes, unsigned at, int space, unsigned* why) {
    *why = OP1F_B82_SHOWN;
    if (table == 0 || bytes < at + (unsigned)OP1F_B82_LABEL) return 0;
    const char* label = (const char*)table + at;
    if (label[0] == 0) return 0;
    unsigned n = 0;
    for (; n < (unsigned)OP1F_B82_LABEL && label[n] != 0; ++n) {
        char c = label[n];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || (space && c == ' '))) break;
    }
    unsigned end = n;
    while (n < (unsigned)OP1F_B82_LABEL && label[n] == 0) ++n;
    if (end == 0 || end >= (unsigned)OP1F_B82_LABEL || n != (unsigned)OP1F_B82_LABEL) {
        *why = OP1F_B82_NOT_IN_ORDER;
        return 0;
    }
    return label;
}

// Whether two texts are the same, each ending at its first zero or at its sixteenth byte.
static inline int op1f_b82_same(const char* a, const char* b) {
    for (unsigned i = 0; i < (unsigned)OP1F_B82_LABEL; ++i) {
        if (a[i] != b[i]) return 0;
        if (a[i] == 0) return 1;
    }
    return 1;
}

// The rule, in the order of registration: label k (labels[k], 0 for none) is taken when a row of the unit's own shows
// it or is named so (`theirs(list, label)`, the unit's answer: its list's rows as the catalog holds them before the
// packs' rows, and the names the unit refuses its kind), when another thing of the same list is named so (the names,
// `stride` bytes apart from `names`, the first registered first), or when a label held before it is the same. A
// taken label becomes 0 and its `why` OP1F_B82_TAKEN: the row shows its name. A label the same as its own name shows.
static inline void op1f_b82_hold(const char** labels, unsigned char* why, unsigned n, const char* names, unsigned stride, const void* list,
                                 int (*theirs)(const void* list, const char* label)) {
    for (unsigned k = 0; k < n; ++k) {
        const char* label = labels[k];
        if (label == 0) continue;
        int taken = theirs(list, label);
        for (unsigned i = 0; i < n && !taken; ++i)
            if (i != k && op1f_b82_same(label, names + stride * i)) taken = 1;
        for (unsigned i = 0; i < k && !taken; ++i)
            if (labels[i] != 0 && op1f_b82_same(label, labels[i])) taken = 1;
        if (taken) {
            labels[k] = 0;
            why[k] = (unsigned char)OP1F_B82_TAKEN;
        }
    }
}

#endif
