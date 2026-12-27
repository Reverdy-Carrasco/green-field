// Step R36: the sounds' folder of an engine pack taken off, left out of the sound list. What the engines unit
// (module/build_r6d_engines.cpp, which writes an engine's sounds and their record) and the hidden-folders unit
// (module/build_r36_hidden.cpp, which reads the records when the unit walks its sound folders) share. Included after a
// card header, which defines OP1F_NAMED.
//
// The record user/pf/.sounds-<engine>: the sounds the base wrote into user/synth_presets/<engine>/, a folder the base
// made (its line in user/pf/.engines holds MADE 1). Written whole by the engines unit, from the display thread, once
// every sound of the pack's version is in the folder; read by the hidden-folders unit while that engine is not
// registered, so that the folder is left out of the sound list only while every sound in it is one the base wrote.
// The store user/pf/.engines keeps its format: an older base reads it as before and never reads a record. Base 86 (#307):
// both units read it line by line, pass over a line they cannot read and go on with the next, up to
// OP1F_STORE_READ_MOST bytes. The record's text:
//   the first line  the pack's version the record was made at, in hexadecimal, as the store's lines hold it, a space
//                   and the record's form, OP1F_RECORD_FORM ("2a 1")
//   every other     SIZE CRC NAME: the file's size in bytes (decimal), the CRC-32 of its bytes (zlib's, eight lowercase
//                   hexadecimal digits), and its name without ".json" (1 to 23 characters)
// At most OP1F_RECORD_LINES lines after the first, each ending in a newline. A record that does not read whole is taken
// as no record: its folder stays in the sound list. A record whose first line is the version alone was made by an
// unreleased test build (only the owner's unit holds one): both units take it as no record, the engines unit makes it
// again, and the hidden-folders unit keeps its folder in the list until then.
//
// The first record of a folder (no record file, or a test build's of the version alone): besides the pack's sounds, a
// sound already in the folder whose text holds `"op1f_engine": "<engine>"` (that engine's own name) gets a line, as
// written by an older base before records were made (the owner's word, 2026-12-02); a sound added after it keeps the
// folder listed. A record of this form, at any version and whether it reads whole or not, adds none.
#ifndef OP1F_R36_HIDDEN_H
#define OP1F_R36_HIDDEN_H

#ifndef OP1F_NAMED
#error "include a card header before build_r36_hidden.h"
#endif

#define OP1F_RECORD_PREFIX "user/pf/.sounds-"
#define OP1F_RECORD_FORM '1'                            // the record's form, after the version and a space
enum { OP1F_RECORD_LINES = 64, OP1F_RECORD_NAME = 24 };
enum { OP1F_STORE_READ_MOST = 32768 };                  // the most either unit reads of the store, over four times the base's longest

// zlib's CRC-32, a piece at a time: crc = 0xffffffff, then crc = op1f_crc32_add(crc, bytes, n) for each piece, and the
// value is crc ^ 0xffffffff (op1f_sample_crc8 of module/build_r17_sample.h is the same for eight bytes).
static inline unsigned op1f_crc32_add(unsigned crc, const unsigned char* bytes, unsigned n) {
    for (unsigned i = 0; i < n; ++i) {
        crc ^= bytes[i];
        for (unsigned k = 0; k < 8u; ++k) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return crc;
}

// From the engines unit, for any thread: 1 once this start's first read of the unit's catalog has looked for the packs'
// engines (and registered them, or found none); 1 when an engine of that name is registered at this start. Both read
// words the catalog read sets before the start's walk of the sound folders, and never changes after.
extern "C" int op1f_engines_known() OP1F_NAMED("op1f_engines_known");
extern "C" int op1f_engines_is_registered(const char* name) OP1F_NAMED("op1f_engines_is_registered");

#endif
