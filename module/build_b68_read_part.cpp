// Base 68: a part of a file (op1f_read_part, module/build_r6e_card.h, "Base 68: a part of a file"). A pack reads a
// large file of its own folder a piece a frame, from where it likes, without holding its frame function for the whole
// file: op1f_read reads a file whole, which for a file of tens of megabytes stops the display for a long time.
//
// What it does, on the display thread inside the pack's own frame function: the file's path as op1f_path makes it (the
// same names and folders as op1f_read), refused while the disk mode is open, held to OP1F_READ_PART_FRAME bytes a pack
// a frame (all its calls of one frame together; op1f_ms, which moves once a frame, tells one frame from the next), and
// then the firmware's own file family the base's pictures use: the size (0x8c051f9c, -1 when there is no file, no
// line), the open 0x8fc8a9d8 with the firmware's own "rb" text (a descriptor, negative after a line of its own), the
// seek 0x8c0a3630 (descriptor, offset low word, high word, from 0: the start; the new place's low word), the read
// 0x8fc8a9a8 (buffer, 1, bytes, descriptor: the count read) and the close 0x8fc8a994. One open, seek, read and close a
// call: nothing is kept open between frames. Nothing is divided. Compiled for the PC with OP1F_HOST defined, by
// tools/tests/host/read_part_test.cpp, which defines the stand-ins below before it takes this file in.

#include "build_r6e_card.h"

typedef unsigned int u32;

typedef int (*FileSizeFn)(const char* path);                                         // 0x8c051f9c: -1 when there is no file
typedef int (*FileOpenFn)(const char* path, const char* mode);                       // 0x8fc8a9d8: a descriptor, negative on a failure
typedef int (*FileReadFn)(void* buffer, int size, int count, int descriptor);        // 0x8fc8a9a8: the count read
typedef int (*FileCloseFn)(int descriptor);                                          // 0x8fc8a994
typedef int (*FileSeekFn)(int descriptor, u32 offset_low, u32 offset_high, int from);   // 0x8c0a3630: the new place's low word

#ifdef OP1F_HOST
#define STOCK_FILE_SIZE mock_file_size
#define STOCK_FILE_OPEN mock_file_open
#define STOCK_FILE_READ mock_file_read
#define STOCK_FILE_CLOSE mock_file_close
#define STOCK_FILE_SEEK mock_file_seek
#define STOCK_READ_MODE "rb"
#define DISK_OPEN_WORD mock_disk_open
#else
#define STOCK_FILE_SIZE ((FileSizeFn)0x8c051f9cu)
#define STOCK_FILE_OPEN ((FileOpenFn)0x8fc8a9d8u)
#define STOCK_FILE_READ ((FileReadFn)0x8fc8a9a8u)
#define STOCK_FILE_CLOSE ((FileCloseFn)0x8fc8a994u)
#define STOCK_FILE_SEEK ((FileSeekFn)0x8c0a3630u)
#define STOCK_READ_MODE ((const char*)0x848daec0u)         // the text "rb", which the open compares its mode with
#define DISK_OPEN_WORD (*(volatile u32*)0x84d25bccu)       // not 0 while the disk mode is open
#endif

// The base's own names it uses: the cards unit's slot of a card and the slot whose frame function runs now.
extern "C" int op1f_cards_slot(const Op1fCard* card) OP1F_NAMED("op1f_cards_slot");
extern "C" u32 op1f_cards_calling() OP1F_NAMED("op1f_cards_calling");

static const char LOG_FILE[] = "../src/main/op1f_folders.cpp";
enum { SLOTS = 128, PATH = 96, LINES_SAID = 16 };        // SLOTS: the cards unit's OP1F_SLOTS_MOST (module/build_r3_base.h); PATH: base 79, a name with a sub folder (module/build_r2_folders.cpp)

// The mark of a base that offers op1f_read_part (a constant 1).
const unsigned op1f_read_part_1 = 1;

static struct {
    u32 ms[SLOTS];          // the frame (op1f_ms) of the pack's last read, and what it read in it
    u32 used[SLOTS];
    u32 failures;
} part;

extern "C" int op1f_read_part(const Op1fCard* card, unsigned folder, const char* name, unsigned offset, void* buffer, unsigned bytes) {
    int slot = card ? op1f_cards_slot(card) : -1;
    if (slot < 0 || slot >= (int)SLOTS) return OP1F_NO_FOLDER;
    if (!name) return OP1F_BAD_NAME;                                          // op1f_path answers the folder itself for no name
    char path[PATH];
    int n = op1f_path(card, folder, name, path, sizeof path);                 // the folder and the name, held as op1f_read holds them
    if (n < 0) return n;
    if (op1f_cards_calling() != (u32)slot + 1u || DISK_OPEN_WORD != 0) return OP1F_NOT_NOW;
    if (bytes > (u32)OP1F_READ_PART_FRAME || (buffer == 0 && bytes != 0)) return OP1F_TOO_LARGE;
    u32 now = op1f_ms();
    if (part.ms[slot] != now) {                                                // a new frame: its allowance anew
        part.ms[slot] = now;
        part.used[slot] = 0;
    }
    if (bytes > (u32)OP1F_READ_PART_FRAME - part.used[slot]) return OP1F_NOT_NOW;
    int size = STOCK_FILE_SIZE(path);
    if (size < 0) return OP1F_NO_FILE;
    if (offset >= (u32)size || bytes == 0) return 0;
    u32 want = (u32)size - offset < bytes ? (u32)size - offset : bytes;
    part.used[slot] += want;
    int descriptor = STOCK_FILE_OPEN(path, STOCK_READ_MODE);
    if (descriptor < 0) {
        if (++part.failures <= (u32)LINES_SAID)
            op1f_log(1, LOG_FILE, 9, "files: '%s' could NOT read a part of %s: it could not be opened (%d)", card->name, path, descriptor);
        return OP1F_FAILED;
    }
    int at = offset ? STOCK_FILE_SEEK(descriptor, offset, 0, 0) : 0;
    int got = (u32)at == offset ? STOCK_FILE_READ(buffer, 1, (int)want, descriptor) : -1;
    STOCK_FILE_CLOSE(descriptor);
    if (got != (int)want) {
        if (++part.failures <= (u32)LINES_SAID)
            op1f_log(1, LOG_FILE, 9, "files: '%s' could NOT read a part of %s: %s (%d of %u bytes from %u)", card->name, path,
                     (u32)at != offset ? "the seek did not reach it" : "it was not read whole", got, want, offset);
        return OP1F_FAILED;
    }
    return got;
}
