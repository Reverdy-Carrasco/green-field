// Step R36: the sounds' folder of an engine pack taken off, left out of the unit's sound list (OS 1.7.3+0). A unit of
// its own: the hidden-folders unit.
//
// What it does. When an engine pack is taken off, its sounds stay in user/synth_presets/<engine>/ and the unit's sound
// list shows a folder whose sounds play an engine that is not there. While that engine is not registered, this unit
// leaves the folder out of the list at the unit's own walk of the sound folders, when every sound in it is one the base
// wrote (the record user/pf/.sounds-<engine>, module/build_r36_hidden.h); the sounds still count toward the unit's limit
// of 500 user sounds. Nothing on the disk is touched: the walk alone does not see the folder. When the pack comes back,
// its engine is registered at the next start and the folder is in the list again.
//
// A folder is left out when all of these hold: the store user/pf/.engines holds a line `VERSION 1 NAME` for it (the
// base made the folder); no engine of that name is registered at this start (op1f_engines_is_registered); its record
// reads whole; and every entry of the folder that the walk takes as a sound is in the record with the same size (asked
// by the file's size) and the same CRC-32 (the file read in pieces of PIECE bytes). A sound of the owner's in it, a
// sound changed, or no record: the folder stays in the list, as without this unit. A folder with no sound left in it,
// its record whole, is left out.
//
// Where it meets the firmware. What this unit relies on:
//
//   0x8c051e28  void* folder_open(path)        0 when the folder cannot be opened (a path without the ending slash)
//   0x8c0a4bd0  void* folder_next(handle)      an entry, its name at +11; 0 at the end
//   0x8c0a57d4  int folder_close(handle)
//   0x8c051f9c  int file_size(path)            -1 when there is no file
//   0x8fcba988  int open(path, mode)           a handle, negative when the file cannot be opened
//   0x8fcba954  int read(buffer, 1, n, handle) the count read
//   0x8fcba8ac  void close(handle)
//   0x8d4fee88  int user_sounds()              the count of user sounds, synth and drum together, the one the check
//                                              against the limit of 500 and the base's own room take
//   0x08023a84  the word that count reads as the synth sounds' total, the counter of the synth passes of the walk
//   0x8c053a20  the logger
// These are the calls module/build_r10_logs.cpp, module/build_r6d_engines.cpp and module/build_r2_folders.cpp make, at
// the same addresses. An entry folder_next answers stays as it was while another folder is listed through a handle of
// its own, as the walk itself does (read in a listing, tools/bfin_sweep.py).
//
// The two places (profiles/op1f-1.7.3.json and profiles/op1f-1.7.3-n2.json, group base, form "call"):
//   - 0x8d4fd55e, in the walker of the sound folders (0x8d4fd510; tools/bfin_callers.py finds four calls of it, two for
//     each kind of sound, each passing the counter's address as its third argument and 1 for the factory's pass, 0 for
//     the user's, as its fourth): its call of folder_next for the top folder it walks. It becomes a call of
//     op1f_hidden_next_stub (module/build_r36_hidden.s), which calls op1f_hidden_next(handle, counter, content). What
//     this unit relies on there: the walk takes as a sound each entry of a folder whose name has 5 or more characters
//     and ends in ".json", and steps the counter of its pass by one for each; it passes over a top entry whose name
//     starts with "."; it sets the counter to 0 before its first pass. So a folder passed over here gets no row, no
//     sound and no step, its sounds added to the counter at the walk's end are counted as the walk would have, and an
//     add made once a walk never doubles; the gap this leaves in the ids after the last user sound is harmless (read in
//     a listing).
//   - 0x8fcaab4a, in the disk mode's job: its call of user_sounds, whose answer (and 16 more) the job takes for the
//     total of a percent figure while it walks only the sounds in the list. It becomes a call of op1f_hidden_disk_count,
//     which answers the firmware's count less the sounds the last walk left out. user_sounds stops the unit when either
//     total is 0 (module/build_r6d_engines.cpp reads the two first for that reason); here it is called where the
//     firmware called it, so nothing changes in that.
//
// Threads. The start's walk runs on the main thread during the start, after the first read of the unit's catalog
// (which registers the packs' engines); later walks (after a delete, a rename) on the key thread. A walk is this unit's
// while its handle is the word `walking`, taken under a short mask at its first call: a walk that meets another under
// way leaves nothing out, and its folders are counted by the walk itself. Before op1f_engines_known() answers 1 nothing
// is left out and nothing is kept. The candidates (the store's lines with MADE 1 whose engine is not registered) are
// read from the store once a start, at the first walk after that; the records and the folders at every walk, since the
// owner may copy a file in between. A walk calls only the firmware's calls above and the engines unit's two answers;
// it never logs. Its buffers are this unit's own and serve one walk at a time.
//
// The display thread (op1f_hidden_frame, called by op1f_on_frame of module/build_r2_measure.cpp) reads the last walk's
// result through a count that is odd while a walk writes it, and says one line, level 3, for each walk whose result
// differs from the last said: the folders left out and the sounds in them, still counted, and the folders kept, with
// the file the base did not write. A line is at most LINE_ROOM - 1 characters, so that the logger's prefix of 36 leaves
// it under 260. Base 86 (#307): a line of the store the walk could not read is passed over, and the display thread says
// how many once a start.
//
// Bounded: at most CANDIDATES candidates (the rest stay in the list), OP1F_RECORD_LINES lines of a record. Nothing is
// divided (the module links no runtime) and nothing is copied whole as a structure. Compiled for the PC as it is, with
// OP1F_HOST defined, by a harness that defines the stand-ins below before it takes this file in.

#include "build_r1_card.h"
#include "build_r36_hidden.h"

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

typedef void (*LogFn)(int level, const char* file, int line, const char* format, ...);
typedef void* (*DirOpenFn)(const char* path);
typedef void* (*DirNextFn)(void* handle);
typedef int (*DirCloseFn)(void* handle);
typedef int (*FileSizeFn)(const char* path);
typedef int (*OpenFn)(const char* path, const char* mode);
typedef int (*ReadFn)(void* buffer, u32 size, u32 count, int handle);
typedef void (*CloseFn)(int handle);
typedef int (*CountFn)();

#ifdef OP1F_HOST
// The harness's: STOCK_LOG, STOCK_DIR_OPEN, STOCK_DIR_NEXT, STOCK_DIR_CLOSE, STOCK_FILE_SIZE, STOCK_OPEN, STOCK_READ,
// STOCK_CLOSE, STOCK_USER_SOUNDS, SYNTH_TOTAL (the counter's word), MASK_OFF, MASK_ON, BARRIER, and the engines unit's
// two answers.
#else
extern "C" void op1f_log(int level, const char* file, int line, const char* format, ...) asm("op1f_log");
#define STOCK_LOG op1f_log                             // R32: the log's room (module/build_r32_logroom.cpp) before the firmware's logger
#define STOCK_DIR_OPEN ((DirOpenFn)0x8c051e28u)                // 0 when the folder cannot be opened
#define STOCK_DIR_NEXT ((DirNextFn)0x8c0a4bd0u)                // an entry, its name at +11; 0 at the end
#define STOCK_DIR_CLOSE ((DirCloseFn)0x8c0a57d4u)
#define STOCK_FILE_SIZE ((FileSizeFn)0x8c051f9cu)              // -1 when there is no file
#define STOCK_OPEN ((OpenFn)0x8fcba988u)                       // a handle, negative when it cannot be opened
#define STOCK_READ ((ReadFn)0x8fcba954u)                       // the count read
#define STOCK_CLOSE ((CloseFn)0x8fcba8acu)
#define STOCK_USER_SOUNDS ((CountFn)0x8d4fee88u)               // the user sounds, synth and drum together
#define SYNTH_TOTAL (*(volatile u32*)0x08023a84u)              // the synth sounds' total, the counter of the synth passes
#define MASK_OFF(mask) asm volatile("cli %0;" : "=d"(mask) : : "memory")
#define MASK_ON(mask) asm volatile("sti %0;" : : "d"(mask) : "memory")
#define BARRIER() asm volatile("" : : : "memory")
#endif

// The counter's address as the walk hands it for its synth passes, and the content of the user's pass: the folder
// user/synth_presets.
static const u32 SYNTH_COUNTER = 0x08023a84u, USER_PASS = 0;

enum {
    DIR_NAME_AT = 11, NAME = 16, CANDIDATES = 64, PIECE = 128, PATH = 96, ENTRY_NAME_MOST = 256, JSON = 5,
    STORE_LINE_ROOM = 8 + 3 + (NAME - 1) + 1,                                      // a line of the store at its longest, and its end
    RECORD_NAME = OP1F_RECORD_NAME, RECORD_LINES = OP1F_RECORD_LINES,
    RECORD_LINE_ROOM = 10 + 1 + 8 + 1 + (RECORD_NAME - 1) + 1,                     // SIZE CRC NAME at its longest, and its end
    RECORD_MOST = 8 + 2 + 1 + RECORD_LINES * RECORD_LINE_ROOM,                    // the version's line with the form, and the others
    LINE_ROOM = 220, LOGGER_PREFIX = 36, TAIL = 16, FRAGMENT = 80, FILE_SHOWN = 24
};
static_assert(LINE_ROOM - 1 + LOGGER_PREFIX < 260, "a line and the logger's prefix under 260 characters");
static_assert(STORE_LINE_ROOM <= RECORD_LINE_ROOM, "one line buffer holds a line of either");

// How a folder of a candidate was judged at a walk.
enum { LEFT_OUT = 1, KEPT_FOREIGN = 2, KEPT_CHANGED = 3, KEPT_NO_RECORD = 4, KEPT_NOT_LISTED = 5 };

static const char LOG_FILE[] = "../src/main/op1f_hidden.cpp";
static const char STORE_PATH[] = "user/pf/.engines";
static const char SOUNDS_ROOT[] = "user/synth_presets/";
static const char SUFFIX[] = ".json";
static const char READ_MODE[] = "rb";

// ---------------------------------------------------------------- what a walk writes and the display thread reads

struct Item {
    u8 candidate;                    // its index among the candidates
    u8 how;                          // LEFT_OUT or why it was kept
    u16 sounds;                      // the sounds the walk takes in it (left out: still counted)
    char file[FILE_SHOWN];           // kept for a sound: that file's name, cut to FILE_SHOWN - 1 characters
};
struct Result {
    u32 count;                       // items
    u32 hidden;                      // the sounds left out, added to the counter at the walk's end
    Item items[CANDIDATES];
};
static Result published;             // the walk's, while `result_walks` is odd
static volatile u32 result_walks;    // odd while a walk writes `published`, one more when it ends
static volatile u32 hidden_last;     // the sounds the last walk left out: what the disk mode's count is less
static void* volatile walking;       // the handle of the walk that is this unit's, or 0

// ---------------------------------------------------------------- the walk's own (one walk at a time)

static char candidates[CANDIDATES][NAME];
static u32 candidate_count;
static volatile u32 candidates_read;                       // the store was read (once a start)
static u32 store_passed;                                   // its lines passed over, set before candidates_read

struct RecordLine { u32 size, crc; char name[RECORD_NAME]; };
static RecordLine record[RECORD_LINES];
static u32 record_count;
static u32 record_versioned;                               // the record's first line was read

static char piece[PIECE];
static char line[RECORD_LINE_ROOM];
static char path[PATH];
static char sound_path[PATH];
static u32 walk_total;

// ---------------------------------------------------------------- small helpers

static u32 length_of(const char* s, u32 most) {
    u32 n = 0;
    while (n < most && s[n]) ++n;
    return n;
}

// `text` put at `at` in `out` of `room` bytes (with its ending zero), cut where it does not fit; answers the new end.
static u32 put(char* out, u32 at, u32 room, const char* text) {
    while (*text && at + 1u < room) out[at++] = *text++;
    if (at < room) out[at] = 0;
    return at;
}

// `n` characters of `text`.
static u32 put_some(char* out, u32 at, u32 room, const char* text, u32 n) {
    for (u32 i = 0; i < n && text[i] && at + 1u < room; ++i) out[at++] = text[i];
    if (at < room) out[at] = 0;
    return at;
}

// A number in decimal, by subtraction (nothing is divided).
static u32 put_number(char* out, u32 at, u32 room, u32 v) {
    static const u32 TENS[10] = {1000000000u, 100000000u, 10000000u, 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u};
    char digits[11];
    u32 d = 0;
    for (u32 i = 0; i < 10u; ++i) {
        char c = '0';
        while (v >= TENS[i]) v -= TENS[i], ++c;
        if (c != '0' || d != 0 || i == 9u) digits[d++] = c;
    }
    digits[d] = 0;
    return put(out, at, room, digits);
}

static int same_n(const char* a, const char* b, u32 n) {
    for (u32 i = 0; i < n; ++i)
        if (a[i] != b[i]) return 0;
    return 1;
}

static int lower_hex(char c, u32* d) {
    if (c >= '0' && c <= '9') { *d = (u32)(c - '0'); return 1; }
    if (c >= 'a' && c <= 'f') { *d = (u32)(c - 'a') + 10u; return 1; }
    return 0;
}

// The engines unit's rule of an engine's name (module/build_r6d_engines.cpp, plain_name): a to z, 0 to 9, space, - and _.
static int plain_name(const char* name, u32 n) {
    if (n == 0 || n >= (u32)NAME) return 0;
    for (u32 i = 0; i < n; ++i) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_')) return 0;
    }
    return 1;
}

// ---------------------------------------------------------------- reading a text file in pieces

enum { READ_WHOLE = 0, READ_NONE = 1, READ_SHORT = 2, READ_LONG_LINE = 3, READ_BAD_LINE = 4, READ_UNENDED = 5 };
typedef int (*LineFn)(const char* text, u32 n);           // 1: read on; 0: a line that does not read

// The file at `file` (at most `most` bytes) read in pieces of PIECE, each line (without its newline, a zero behind it)
// handed to `on_line`; READ_WHOLE when every byte was read, every line read and the last one ended in a newline. Base 86
// (#307): with `passed` (not 0), a line that does not read or is too long is counted there and passed over, and the
// next one is read; an end that is missing (a last line with no newline, or what lies past `most`) counts as one.
static int read_lines(const char* file, u32 most, LineFn on_line, u32* passed) {
    int size = STOCK_FILE_SIZE(file);
    if (size <= 0 || ((u32)size > most && !passed)) return READ_NONE;
    int handle = STOCK_OPEN(file, READ_MODE);
    if (handle < 0) return READ_NONE;
    u32 cut = (u32)size > most ? 1u : 0u, left = cut ? most : (u32)size, n = 0, over = 0;
    int why = READ_WHOLE;
    while (left != 0 && why == READ_WHOLE) {
        u32 ask = left < (u32)PIECE ? left : (u32)PIECE;
        int got = STOCK_READ(piece, 1, ask, handle);
        if (got <= 0 || (u32)got > ask) { why = READ_SHORT; break; }
        left -= (u32)got;
        for (u32 i = 0; i < (u32)got; ++i) {
            char c = piece[i];
            if (c == '\n') {
                line[n] = 0;
                if (over || !on_line(line, n)) {
                    if (!passed) { why = READ_BAD_LINE; break; }
                    ++*passed;
                }
                n = 0;
                over = 0;
                continue;
            }
            if (n + 1u < (u32)RECORD_LINE_ROOM) { line[n++] = c; continue; }
            if (!passed) { why = READ_LONG_LINE; break; }
            over = 1;                                                               // the rest of it, to its newline
        }
    }
    STOCK_CLOSE(handle);
    if (why == READ_WHOLE && n != 0) why = READ_UNENDED;
    if (passed && (cut || why != READ_WHOLE)) ++*passed;                             // the end missing
    return why;
}

// ---------------------------------------------------------------- the candidates, from the store (once a start)

// A line of the store user/pf/.engines, "VERSION MADE NAME": read as the engines unit's store_read reads it (the other
// reader of that format, module/build_r6d_engines.cpp): a line that does not read, its name not plain among them, is
// passed over and the ones after it count. A line with MADE 1 whose engine is not registered names a candidate.
static int on_store_line(const char* text, u32 n) {
    u32 at = 0, d = 0;
    while (at < n && at < 8u && lower_hex(text[at], &d)) ++at;
    if (at == 0 || at + 3u > n || text[at] != ' ' || (text[at + 1] != '0' && text[at + 1] != '1') || text[at + 2] != ' ') return 0;
    const char* name = text + at + 3;
    u32 len = n - at - 3u;
    if (!plain_name(name, len)) return 0;                                           // none, too long, or a sign no name holds, a zero too
    if (text[at + 1] != '1') return 1;
    for (u32 k = 0; k < candidate_count; ++k)
        if (length_of(candidates[k], NAME) == len && same_n(candidates[k], name, len)) return 1;
    char held[NAME];
    for (u32 i = 0; i < (u32)NAME; ++i) held[i] = i < len ? name[i] : 0;
    if (op1f_engines_is_registered(held)) return 1;
    if (candidate_count == (u32)CANDIDATES) return 1;                              // bounded: the rest stay in the list
    for (u32 i = 0; i < (u32)NAME; ++i) candidates[candidate_count][i] = held[i];
    ++candidate_count;
    return 1;
}

static void read_candidates() {
    candidate_count = 0;
    store_passed = 0;
    (void)read_lines(STORE_PATH, OP1F_STORE_READ_MOST, on_store_line, &store_passed);   // every line that reads counts
}

// The index of the candidate named `name` (an entry's name), or -1.
static int candidate_of(const char* name) {
    u32 n = length_of(name, NAME);
    if (n == 0 || n >= (u32)NAME) return -1;
    for (u32 k = 0; k < candidate_count; ++k)
        if (same_n(candidates[k], name, n + 1u)) return (int)k;
    return -1;
}

// ---------------------------------------------------------------- a record and a folder (every walk)

// A line of a record (module/build_r36_hidden.h): the version and the record's form first, then "SIZE CRC NAME". A first
// line of the version alone (an unreleased test build's) does not read: no record, the folder kept.
static int on_record_line(const char* text, u32 n) {
    u32 at = 0, d = 0;
    if (!record_versioned) {
        while (at < n && at < 8u && lower_hex(text[at], &d)) ++at;
        if (at == 0 || at + 2u != n || text[at] != ' ' || text[at + 1] != OP1F_RECORD_FORM) return 0;
        record_versioned = 1;
        return 1;
    }
    if (record_count == (u32)RECORD_LINES) return 0;
    RecordLine* r = &record[record_count];
    u32 size = 0;
    while (at < n && text[at] >= '0' && text[at] <= '9' && at < 10u) {
        u32 digit = (u32)(text[at] - '0');
        if (size > 429496729u || (size == 429496729u && digit > 5u)) return 0;      // past 32 bits
        size = size * 10u + digit;
        ++at;
    }
    if (at == 0 || at >= n || text[at] != ' ') return 0;
    ++at;
    u32 crc = 0, digits = 0;
    while (digits < 8u && at < n && lower_hex(text[at], &d)) crc = (crc << 4) | d, ++at, ++digits;
    if (digits != 8u || at >= n || text[at] != ' ') return 0;
    ++at;
    u32 len = n - at;
    if (len == 0 || len >= (u32)RECORD_NAME) return 0;
    for (u32 i = 0; i < len; ++i) {
        char c = text[at + i];
        if (c < 0x20 || c > 0x7e || c == '/' || c == '\\') return 0;
    }
    r->size = size;
    r->crc = crc;
    for (u32 i = 0; i < (u32)RECORD_NAME; ++i) r->name[i] = i < len ? text[at + i] : 0;
    ++record_count;
    return 1;
}

// 1 when the record of the candidate `c` reads whole.
static int read_record(u32 c) {
    record_count = 0;
    record_versioned = 0;
    u32 at = put(path, 0, PATH, OP1F_RECORD_PREFIX);
    put(path, at, PATH, candidates[c]);
    return read_lines(path, RECORD_MOST, on_record_line, 0) == READ_WHOLE && record_versioned;
}

// An entry the walk takes as a sound: a name of JSON or more characters that ends in ".json", in any case here, so that
// a name the walk might take is never passed over (it keeps the folder). A name longer than this unit reads is taken
// as one too.
static int taken_as_sound(const char* name, u32 n) {
    if (n >= (u32)ENTRY_NAME_MOST) return 1;
    if (n < (u32)JSON) return 0;
    for (u32 i = 0; i < (u32)JSON; ++i) {
        char c = name[n - (u32)JSON + i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + ('a' - 'A'));
        if (c != SUFFIX[i]) return 0;
    }
    return 1;
}

// The record's line of the sound file `name` (n characters, ".json" in lower case at its end), or 0.
static const RecordLine* record_of(const char* name, u32 n) {
    if (n >= (u32)ENTRY_NAME_MOST || n <= (u32)JSON || !same_n(name + n - (u32)JSON, SUFFIX, (u32)JSON)) return 0;
    u32 stem = n - (u32)JSON;
    if (stem >= (u32)RECORD_NAME) return 0;
    for (u32 i = 0; i < record_count; ++i)
        if (record[i].name[stem] == 0 && same_n(record[i].name, name, stem)) return &record[i];
    return 0;
}

// 1 when the file `name` in the folder at `path` holds the record's size and CRC-32.
static int as_written(const char* name, const RecordLine* r) {
    u32 at = put(sound_path, 0, PATH, path);
    at = put(sound_path, at, PATH, "/");
    u32 end = put(sound_path, at, PATH, name);
    if (end + 1u >= (u32)PATH) return 0;                                            // cut: never the file
    int size = STOCK_FILE_SIZE(sound_path);
    if (size < 0 || (u32)size != r->size) return 0;
    int handle = STOCK_OPEN(sound_path, READ_MODE);
    if (handle < 0) return 0;
    u32 left = r->size, crc = 0xffffffffu;
    while (left != 0) {
        u32 ask = left < (u32)PIECE ? left : (u32)PIECE;
        int got = STOCK_READ(piece, 1, ask, handle);
        if (got <= 0 || (u32)got > ask) break;
        crc = op1f_crc32_add(crc, (const unsigned char*)piece, (u32)got);
        left -= (u32)got;
    }
    STOCK_CLOSE(handle);
    return left == 0 && (crc ^ 0xffffffffu) == r->crc;
}

// The folder of the candidate `c` judged: LEFT_OUT or why it stays, the sounds the walk takes in it, the file that keeps it.
static u32 judge(u32 c, u32* sounds, char* file) {
    *sounds = 0;
    for (u32 k = 0; k < (u32)FILE_SHOWN; ++k) file[k] = 0;                         // whole: the frame compares every byte of it
    if (!read_record(c)) return KEPT_NO_RECORD;
    u32 at = put(path, 0, PATH, SOUNDS_ROOT);
    put(path, at, PATH, candidates[c]);                                             // a folder is opened without the slash
    void* dir = STOCK_DIR_OPEN(path);
    if (dir == 0) return KEPT_NOT_LISTED;
    u32 how = LEFT_OUT, n = 0;
    for (;;) {
        const char* entry = (const char*)STOCK_DIR_NEXT(dir);
        if (!entry) break;
        const char* name = entry + DIR_NAME_AT;
        u32 len = length_of(name, ENTRY_NAME_MOST);
        if (!taken_as_sound(name, len)) continue;
        ++n;
        const RecordLine* r = record_of(name, len);
        if (r == 0 || !as_written(name, r)) {
            how = r == 0 ? (u32)KEPT_FOREIGN : (u32)KEPT_CHANGED;
            put_some(file, 0, FILE_SHOWN, name, (u32)FILE_SHOWN - 1u);
            break;
        }
    }
    STOCK_DIR_CLOSE(dir);
    *sounds = n;
    return how;
}

static void note(u32 c, u32 how, u32 sounds, const char* file) {
    u32 i = published.count;
    if (i >= (u32)CANDIDATES) return;
    Item* item = &published.items[i];
    item->candidate = (u8)c;
    item->how = (u8)how;
    item->sounds = (u16)(sounds > 0xffffu ? 0xffffu : sounds);
    for (u32 k = 0; k < (u32)FILE_SHOWN; ++k) item->file[k] = file[k];
    published.count = i + 1u;
}

// ---------------------------------------------------------------- the place in the walk

// 1 when the walk of `handle` is this unit's (and `fresh` set when it begins here); 0 when another is under way.
static int take(void* handle, int* fresh) {
    u32 mask;
    int mine = 0;
    *fresh = 0;
    MASK_OFF(mask);
    if (walking == 0) {
        walking = handle;
        *fresh = 1;
        mine = 1;
    } else if (walking == handle) {
        mine = 1;
    }
    MASK_ON(mask);
    return mine;
}

static void begin() {
    result_walks = result_walks + 1u;                                               // odd: the display thread waits
    BARRIER();
    published.count = 0;
    published.hidden = 0;
    walk_total = 0;
    if (!candidates_read) {
        read_candidates();
        BARRIER();
        candidates_read = 1;
    }
}

static void end() {
    SYNTH_TOTAL = SYNTH_TOTAL + walk_total;
    hidden_last = walk_total;
    published.hidden = walk_total;
    BARRIER();
    result_walks = result_walks + 1u;                                               // even: the result stands
    BARRIER();
    walking = 0;
}

// At the place 0x8d4fd55e, through op1f_hidden_next_stub: the top folder's handle, the counter of the pass, 1 for the
// factory's pass. Answers as the firmware's call: an entry, or 0 at the end.
extern "C" void* op1f_hidden_next(void* handle, u32 counter, u32 content) OP1F_NAMED("op1f_hidden_next");
extern "C" void* op1f_hidden_next(void* handle, u32 counter, u32 content) {
    if (counter != SYNTH_COUNTER || content != USER_PASS || !op1f_engines_known()) return STOCK_DIR_NEXT(handle);
    // No folder to leave out at this start: but the walk that read the store goes on to its end, which frees `walking`.
    if (candidates_read && candidate_count == 0 && walking != handle) return STOCK_DIR_NEXT(handle);
    int fresh = 0;
    if (!take(handle, &fresh)) return STOCK_DIR_NEXT(handle);                       // another walk under way: this one leaves nothing out
    if (fresh) begin();
    for (;;) {
        void* entry = STOCK_DIR_NEXT(handle);
        if (entry == 0) {
            end();
            return 0;
        }
        int c = candidate_of((const char*)entry + DIR_NAME_AT);
        if (c < 0) return entry;
        u32 sounds = 0;
        char file[FILE_SHOWN];
        u32 how = judge((u32)c, &sounds, file);
        if (how != (u32)KEPT_NOT_LISTED) note((u32)c, how, sounds, file);
        if (how != (u32)LEFT_OUT) return entry;
        walk_total += sounds;                                                       // passed over: the next entry instead
    }
}

// At the place 0x8fcaab4a: the firmware's count of user sounds less the sounds the last walk left out of the list.
extern "C" int op1f_hidden_disk_count() OP1F_NAMED("op1f_hidden_disk_count");
extern "C" int op1f_hidden_disk_count() {
    int count = STOCK_USER_SOUNDS();
    u32 hidden = hidden_last;
    if (count <= 0 || hidden == 0) return count;
    return (u32)count > hidden ? count - (int)hidden : 0;
}

// ---------------------------------------------------------------- the line (display thread)

static Result seen;                  // the display thread's copy of the last walk's result
static u32 said_walks;               // the walk whose result was looked at
static u32 said_sum;                 // the CRC-32 of the last result said
static u32 said_once;
static u32 passed_looked;            // base 86: the store's lines passed over were looked at (once a start)

static void copy_result(Result* to, const Result* from) {
    u32 n = from->count > (u32)CANDIDATES ? (u32)CANDIDATES : from->count;
    to->count = n;
    to->hidden = from->hidden;
    for (u32 i = 0; i < n; ++i) {
        to->items[i].candidate = from->items[i].candidate;
        to->items[i].how = from->items[i].how;
        to->items[i].sounds = from->items[i].sounds;
        for (u32 k = 0; k < (u32)FILE_SHOWN; ++k) to->items[i].file[k] = from->items[i].file[k];
    }
}

static u32 sum_of(const Result* r) {
    u32 crc = 0xffffffffu;
    unsigned char word[4];
    for (u32 i = 0; i < r->count; ++i) {
        const Item* item = &r->items[i];
        word[0] = item->candidate;
        word[1] = item->how;
        word[2] = (unsigned char)item->sounds;
        word[3] = (unsigned char)(item->sounds >> 8);
        crc = op1f_crc32_add(crc, word, 4);
        crc = op1f_crc32_add(crc, (const unsigned char*)item->file, FILE_SHOWN);
    }
    return crc ^ 0xffffffffu;
}

static char line_text[LINE_ROOM];
static char fragment[FRAGMENT];

// One folder's words into `fragment`.
static void words_of(const Item* item) {
    const char* name = item->candidate < candidate_count ? candidates[item->candidate] : "?";
    u32 at = put(fragment, 0, FRAGMENT, name);
    switch (item->how) {
    case LEFT_OUT:
        at = put(fragment, at, FRAGMENT, " (");
        at = put_number(fragment, at, FRAGMENT, item->sounds);
        put(fragment, at, FRAGMENT, ")");
        break;
    case KEPT_FOREIGN:
        at = put(fragment, at, FRAGMENT, " (holds ");
        at = put(fragment, at, FRAGMENT, item->file);
        put(fragment, at, FRAGMENT, ", not the base's)");
        break;
    case KEPT_CHANGED:
        at = put(fragment, at, FRAGMENT, " (");
        at = put(fragment, at, FRAGMENT, item->file);
        put(fragment, at, FRAGMENT, " changed)");
        break;
    default:
        put(fragment, at, FRAGMENT, " (no record)");
        break;
    }
}

// The folders of one kind (left out, or kept) after `head`, as many as fit with room for the tail; the others counted.
static u32 put_folders(u32 at, const Result* r, int left_out, const char* head, u32* untold) {
    int first = 1;
    for (u32 i = 0; i < r->count; ++i) {
        const Item* item = &r->items[i];
        if ((item->how == (u8)LEFT_OUT) != (left_out != 0)) continue;
        words_of(item);
        u32 want = length_of(fragment, FRAGMENT) + (first ? length_of(head, LINE_ROOM) : 2u);
        if (*untold != 0 || at + want + (u32)TAIL >= (u32)LINE_ROOM) { ++*untold; continue; }
        at = put(line_text, at, LINE_ROOM, first ? head : ", ");
        at = put(line_text, at, LINE_ROOM, fragment);
        first = 0;
    }
    return at;
}

static void say(const Result* r) {
    u32 left = 0, kept = 0, untold = 0;
    for (u32 i = 0; i < r->count; ++i) {
        if (r->items[i].how == (u8)LEFT_OUT) ++left;
        else ++kept;
    }
    u32 at;
    if (left != 0) {
        at = put(line_text, 0, LINE_ROOM, "hidden: ");
        at = put_number(line_text, at, LINE_ROOM, left);
        at = put(line_text, at, LINE_ROOM, " folder(s) of engines taken off left out of the sound list, their ");
        at = put_number(line_text, at, LINE_ROOM, r->hidden);
        at = put(line_text, at, LINE_ROOM, " sound(s) still counted");
        at = put_folders(at, r, 1, ": ", &untold);
    } else {
        at = put(line_text, 0, LINE_ROOM, "hidden: no folder left out of the sound list");
    }
    at = put_folders(at, r, 0, "; kept in the list: ", &untold);
    if (untold != 0) {
        at = put(line_text, at, LINE_ROOM, " (+");
        at = put_number(line_text, at, LINE_ROOM, untold);
        put(line_text, at, LINE_ROOM, " more)");
    }
    STOCK_LOG(3, LOG_FILE, 1, "%s", line_text);
}

// Once a frame, from op1f_on_frame: a line for a walk whose result differs from the last said; base 86: before it, once
// a start, one for the store's lines passed over.
extern "C" void op1f_hidden_frame() OP1F_NAMED("op1f_hidden_frame");
extern "C" void op1f_hidden_frame() {
    if (candidates_read && !passed_looked) {
        passed_looked = 1;
        if (store_passed)
            STOCK_LOG(2, LOG_FILE, 2, "hidden: %s holds %u line(s) that cannot be read, passed over: the folder of an engine named there stays in the sound list",
                      STORE_PATH, store_passed);
    }
    u32 walks = result_walks;
    if ((walks & 1u) != 0 || walks == said_walks) return;                         // a walk writing, or nothing new
    BARRIER();
    copy_result(&seen, &published);
    BARRIER();
    if (result_walks != walks) return;                                              // a walk began meanwhile: the next frame
    said_walks = walks;
    u32 sum = sum_of(&seen);
    if (said_once ? sum == said_sum : seen.count == 0) {
        said_once = 1;
        said_sum = sum;
        return;
    }
    said_once = 1;
    said_sum = sum;
    say(&seen);
}
