// Host test of the part that keeps a tape's map whole (module/build_b84_map_whole.cpp, as it is): the firmware's save of a
// map against a disk with every count of bytes left, in the two ways a full disk loses a write, and what the swap makes of
// it; the tape not saved, its notice and its later save; the list's new tape and copy not begun without room.
//
// The disk is a model: files by their path, a count of bytes left, and two ways to be full. SHORT: a write takes what
// still fits and answers less than was asked. LATE: the disk gives room in pieces of 4,096 bytes, one for the file itself;
// every write is taken in and answered whole; a piece that finds no room when the file is closed is lost: it reads as
// zeros, the length stays and the close says nothing. A file replaced or removed gives its bytes back. The firmware's
// save is a model too: the temporary written and closed with no answer looked at, then the place the base stands on. Its
// load and its save open the map through one function, whose call of the disk's open is a place of the base's as well; both
// take the handle 0 for no file and leave it open. The disk hands out the lowest free handle; the log's file holds 0.
// Built with OP1F_BEFORE defined, the places run the firmware's own rename, new tape and copy: the checks fail then.
// Built for a 32-bit target, once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/map_whole_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_map_whole.py runs it. VERBOSE=1 prints the base's lines.
#define _CRT_SECURE_NO_WARNINGS
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

typedef unsigned char u8;
typedef unsigned int u32;
typedef std::vector<u8> Bytes;

static bool verbose = getenv("VERBOSE") != 0;
static std::vector<std::string> lines, notices;
static void model_log(int level, const char*, int, const char* format, ...) {
    char line[300];
    va_list a; va_start(a, format); vsnprintf(line, sizeof line, format, a); va_end(a);
    lines.push_back(line);
    if (verbose) fprintf(stderr, "[%d] %s\n", level, line);
}

// ---------------------------------------------------------------- the disk
enum Way { SHORT, LATE };
enum { PIECE_BYTES = 4096, ROOMY = 1 << 30 };
static Way way;
static std::map<std::string, Bytes> files;
static long long left;                                        // what a write may still take
static bool unreadable, open_fails, rename_fails, rename_lies, rename_loses;
static struct Open { bool used, writes; std::string path; size_t at; Bytes data; } opens[8];          // the first is the log's
static int wrong;                                             // a call the firmware would stop on, or a file left open

static long long takes(const Bytes& b) { return way == LATE ? ((long long)(b.size() + PIECE_BYTES - 1) / PIECE_BYTES + 1) * PIECE_BYTES : (long long)b.size(); }
static void drop(const std::string& path) { auto f = files.find(path); if (f != files.end()) { left += takes(f->second); files.erase(f); } }
static int model_size(const char* path) { auto f = files.find(path); return f == files.end() ? -1 : (int)f->second.size(); }
static int model_remove(const char* path) { if (!files.count(path)) return -1; drop(path); return 0; }
static int model_open(const char* path, const char* mode) {
    bool writes = mode[0] == 'w';
    if (writes ? open_fails : !files.count(path)) return -1;
    for (int i = 0; i < 8; ++i) if (!opens[i].used) {
        opens[i].used = true; opens[i].writes = writes; opens[i].path = path; opens[i].at = 0; opens[i].data.clear();
        if (writes) {
            drop(path);
            if (way == LATE) { if (left < PIECE_BYTES) { opens[i].used = false; return -1; } left -= PIECE_BYTES; }
            files[path] = Bytes();
        }
        return i;
    }
    ++wrong; return -1;
}
static int model_read(void* to, u32 size, u32 count, int handle) {
    if (handle < 0 || handle > 7 || !opens[handle].used || opens[handle].writes || size != 1) { ++wrong; return 0; }
    Bytes& b = files[opens[handle].path];
    size_t n = b.size() - opens[handle].at < count ? b.size() - opens[handle].at : count;
    if (n) memcpy(to, b.data() + opens[handle].at, n);
    opens[handle].at += n;
    return (int)n;
}
static int model_write(const void* from, u32 size, u32 count, int handle) {
    if (handle < 0) return 0;
    Open& o = opens[handle];
    size_t n = (size_t)size * count;
    if (way == SHORT) { if ((long long)n > left) n = (size_t)left; left -= (long long)n; }
    o.data.insert(o.data.end(), (const u8*)from, (const u8*)from + n);
    return (int)(n / size);
}
static void model_close(int handle) {
    if (handle < 0) return;
    Open& o = opens[handle];
    if (!o.used) { ++wrong; return; }
    if (o.writes) {
        if (way == LATE) for (size_t at = 0; at < o.data.size(); at += PIECE_BYTES) {
            if (left >= PIECE_BYTES) { left -= PIECE_BYTES; continue; }
            for (size_t i = at; i < o.data.size() && i < at + PIECE_BYTES; ++i) o.data[i] = 0;
        }
        files[o.path] = o.data;
    }
    o.used = false;
}
static int model_rename(const char* from, const char* to) {
    if (rename_loses) { drop(to); return 0; }                 // as the unit's disk may: the old one unlinked, the new name not written
    if (rename_fails || !files.count(from)) return 0;
    Bytes b = files[from];
    drop(to);
    files.erase(from);
    files[to] = b;
    return rename_lies ? 0 : 1;
}
static int model_open_at(void* top, const char* path, int flags, int mode) {
    if (top != (void*)0x1234 || mode != 0x100 || (flags != 0 && flags != 0x242)) ++wrong;
    return model_open(path, flags ? "w" : "r");
}
static long long model_free(const char* path) { if (strcmp(path, "/yaffs2")) ++wrong; return unreadable ? -1 : left; }

// ---------------------------------------------------------------- the unit
enum { RECORD = 0x5690, MAP_BYTES = 7752, FILE_BYTES = 7756 };
static u8 w_records[8 * RECORD];
static volatile u32 w_live;
static volatile int w_loaded, w_selected;
static volatile u8 w_dirty;
static u32 now_ms, wakes;
static int news, copies;
static void* handed;
extern "C" unsigned op1f_ms() { return now_ms; }
extern "C" void op1f_map_turn(void);
static void model_wake() { ++wakes; op1f_map_turn(); }        // the key thread runs at once, as its rank does on the unit
static int model_selected() { return w_selected; }
static void model_new(void* list) { ++news; handed = list; }
static void model_copy(void* list) { ++copies; handed = list; }

#define STOCK_LOG model_log
#define STOCK_FILE_SIZE model_size
#define STOCK_FILE_REMOVE model_remove
#define STOCK_OPEN model_open
#define STOCK_OPEN_AT model_open_at
#define STOCK_READ model_read
#define STOCK_CLOSE model_close
#define STOCK_RENAME model_rename
#define STOCK_FREE_SPACE model_free
#define STOCK_PLACE_SELECTED model_selected
#define STOCK_WAKE model_wake
#define STOCK_NEW_RUN model_new
#define STOCK_COPY_RUN model_copy
#define W_RECORDS ((const volatile unsigned char*)w_records)
#define W_LIVE w_live
#define W_LOADED w_loaded
#define W_DIRTY w_dirty

#include "../../../module/build_b84_map_whole.cpp"
static const char cards[2] = { 0, 0 };                        // two packs', in the slots 3 and 40
static const Op1fCard* const ONE = (const Op1fCard*)&cards[0]; static const Op1fCard* const TWO = (const Op1fCard*)&cards[1];
extern "C" int op1f_cards_slot(const Op1fCard* card) { return card == ONE ? 3 : card == TWO ? 40 : -1; }
extern "C" void op1f_notice_say(const char* words) { notices.push_back(words); if (verbose) fprintf(stderr, "notice: %s\n", words); }

#ifdef OP1F_BEFORE                                            // the firmware as it is without the part
static void swap_place(const char* path) { model_rename(path + 0x20, path); }
static int open_place(const char* path, int flags) { return model_open_at((void*)0x1234, path, flags, 0x100); }
static void new_place(void* list) { model_new(list); }
static void copy_place(void* list) { model_copy(list); }
#else
static void swap_place(const char* path) { op1f_map_swap(path); }
static int open_place(const char* path, int flags) { return op1f_map_open((void*)0x1234, path, flags, 0x100); }
static void new_place(void* list) { op1f_map_new(list); }
static void copy_place(void* list) { op1f_map_copy(list); }
#endif

static std::string map_path(int place) { char p[32]; snprintf(p, sizeof p, "user/tape%02d_map.bin", place + 1); return p; }
static std::string made_path(int place) { char p[32]; snprintf(p, sizeof p, "user/tape%02d_map.tmp", place + 1); return p; }
static void (*behind)();                                      // run behind the place, in the same save: a pack's own file
static void (*in_save)();                                     // run between the write and the place: a change the lock does not hold off

static void save(int place) {                                 // the firmware's: no answer looked at
    char paths[64]; memset(paths, 0x55, sizeof paths);
    strcpy(paths, map_path(place).c_str()); strcpy(paths + 0x20, made_path(place).c_str());
    const u8* tables = w_records + w_live * RECORD;
    int h = open_place(paths + 0x20, 0x242);
    if (h == 0) return;                                       // no file, says the firmware
    model_write("MB", 2, 1, h); model_write("\x01\0", 2, 1, h);
    for (int t = 0; t < 4; ++t) model_write(tables + t * MAP_BYTES / 4, 2, MAP_BYTES / 8, h);
    model_close(h);
    if (in_save) in_save();
    swap_place(paths);
    if (behind) behind();
    w_dirty = 0;
}
static void load(int place) {                                 // and its load: the empty layout when there is no map to read
    u8* t = w_records + w_live * RECORD;
    u8 head[4]; int h = files.count(map_path(place)) ? open_place(map_path(place).c_str(), 0) : -1;
    bool got = h != 0 && h != -1 && model_read(head, 1, 4, h) == 4 && model_read(t, 1, MAP_BYTES, h) == MAP_BYTES;
    if (h > 0) model_close(h);
    if (!got) for (int i = 0; i < MAP_BYTES / 2; ++i) { t[2 * i] = (u8)i; t[2 * i + 1] = (u8)(i >> 8); }
    w_loaded = place;
}
static void service() { if (w_dirty && w_loaded != -1) { save(w_loaded); w_dirty = 0; } }        // the idle flush: it clears the byte whatever came of it
static void unload() { if (w_loaded != -1) save(w_loaded); w_loaded = -1; }
static void frame(u32 ms = 16) { now_ms += ms; op1f_map_frame(); service(); }
static void frames(u32 ms) { for (u32 t = 0; t < ms; t += 16) frame(); }

static u32 seed = 1;
static u32 dice() { seed = seed * 1664525u + 1013904223u; return seed >> 16; }             // the low bits repeat too soon
static void change_map(int record) { u8* t = w_records + record * RECORD; for (int i = 0; i < MAP_BYTES; ++i) t[i] = (u8)(dice() | 1); }       // no byte is 0, so a lost piece always shows
static Bytes live_map() {
    Bytes b = { 'M', 'B', 1, 0 };
    const u8* t = w_records + w_live * RECORD;
    b.insert(b.end(), t, t + MAP_BYTES);
    return b;
}
static void fresh(Way w = SHORT) {
    memset((void*)&kept, 0, sizeof kept); memset((void*)packs, 0, sizeof packs); next_ms = counting = apart_ms = apart = zeros = 0;
    for (auto& o : opens) o.used = false;
    opens[0].used = true; opens[0].writes = false; opens[0].path = "the log";
    files.clear(); lines.clear(); notices.clear();
    way = w; left = ROOMY; unreadable = open_fails = rename_fails = rename_lies = rename_loses = false; in_save = behind = 0;
    w_live = 0; w_loaded = w_selected = 0; w_dirty = 0; now_ms = 1000; wakes = 0; news = copies = 0; handed = 0;
    change_map(0); save(0); save(1);                          // tape 1 loaded, its good map on the disk, and tape 2's
    lines.clear(); notices.clear();
}

static int failures, bad;
static void done(const char* name) { printf("check %s: %s\n", bad ? "FAIL" : "ok", name); if (bad) ++failures; bad = 0; }
#define HOLD(c) do { if (!(c)) { if (++bad < 4) printf("  line %d: %s\n", __LINE__, #c); } } while (0)

// One save at `bytes` left: the good map afterwards is the one before or the one in memory, whole, and nothing else is left.
static void one_count(long long bytes, int* kept_old, int* took_new) {
    Bytes before = files[map_path(0)];
    change_map(0);
    Bytes now = live_map();
    left = bytes;
    save(0);
    Bytes after = files[map_path(0)];
    HOLD(after == before || after == now);
    HOLD(!files.count(made_path(0)));
    HOLD(files[map_path(1)].size() == FILE_BYTES);
    after == now ? ++*took_new : ++*kept_old;
    if (after != now) { HOLD(kept.unsaved == 1 && kept.place == 0); HOLD(lines.size() == 1); } else HOLD(lines.empty());
    files[map_path(0)] = before; lines.clear(); memset((void*)&kept, 0, sizeof kept);
}

int main() {
    fresh(); change_map(0); save(0);
    HOLD(files[map_path(0)] == live_map()); HOLD(!files.count(made_path(0))); HOLD(lines.empty()); HOLD(!kept.unsaved); HOLD(!wrong);
    w_live = 5; change_map(5); save(0);
    HOLD(files[map_path(0)] == live_map()); HOLD(lines.empty());
    done("a map written whole takes the good one's place, whichever undo record is the live one, with no line");

    for (int w = 0; w < 2; ++w) {
        int old = 0, took = 0;
        fresh((Way)w);
        long long most = w == LATE ? 4 * PIECE_BYTES + 8 : FILE_BYTES + 300;
        for (long long bytes = 0; bytes <= most; ++bytes) one_count(bytes, &old, &took);
        HOLD(old == (w == LATE ? 3 * PIECE_BYTES : FILE_BYTES)); HOLD(took > 0); HOLD(!wrong);
        done(w == LATE ? "every count of bytes left, a disk that loses pieces at the close: the good map is the one before or the new one, whole"
                       : "every count of bytes left, a disk that cuts the write short: the good map is the one before or the new one, whole");
    }

    fresh(LATE); Bytes good = files[map_path(0)]; change_map(0); left = 2 * PIECE_BYTES; unload();
    HOLD(files[map_path(0)] == good); HOLD(lines.size() == 1 && strstr(lines[0].c_str(), "tape 1: its new map is not what is in memory (7756 of 7756 bytes): the one on the disk is kept"));
    done("an unload with a piece lost, the length whole: the good map stays, a line says so");

    fresh(); good = files[map_path(0)]; Bytes stale = good; stale[100] ^= 0x40;
    files[made_path(0)] = stale; open_fails = true; change_map(0); save(0);
    HOLD(files[map_path(0)] == good); HOLD(!files.count(made_path(0))); HOLD(kept.unsaved);
    open_fails = false; files[made_path(0)] = Bytes(); save(0);
    HOLD(files[map_path(0)] == live_map()); HOLD(!kept.unsaved);
    done("a temporary that could not be opened: an older one beside the map is not taken for it, and goes");

    fresh(); good = files[map_path(0)]; change_map(0); rename_fails = true; save(0);
    HOLD(files[map_path(0)] == good); HOLD(!files.count(made_path(0))); HOLD(kept.unsaved); HOLD(lines.size() == 1);
    fresh(); change_map(0); rename_lies = true; save(0);
    HOLD(files[map_path(0)] == live_map()); HOLD(kept.unsaved); HOLD(lines.size() == 1 && strstr(lines[0].c_str(), "could not take the old one's place"));
    rename_lies = false; frames(11000); HOLD(!kept.unsaved); HOLD(files[map_path(0)] == live_map()); HOLD(lines.size() == 2);
    done("a rename the disk refuses: the good map stays; one whose new name shows although it was refused is made again");

    fresh(); left = 10; unload();
    HOLD(files[map_path(0)] == live_map()); HOLD(lines.size() == 1 && strstr(lines[0].c_str(), "holds the same")); HOLD(!kept.unsaved);
    w_loaded = 1; frames(12000); HOLD(notices.empty());
    done("an unload on a full disk with nothing new to save: a line, no notice");

    fresh();
    {
        Bytes whole = live_map();
        std::string made = made_path(0);
        int refused = 0;
        for (int i = 0; i < 9; ++i) {
            Bytes b = whole;
            if (i < 4) b[i] ^= 1; else if (i == 4) b[4] ^= 1; else if (i == 5) b[FILE_BYTES - 1] ^= 1; else if (i == 6) b.push_back(0); else if (i == 7) b.pop_back(); else b[1024] ^= 1;
            files[made] = b; if (!is_the_map(made.c_str())) ++refused;
        }
        HOLD(refused == 9); files[made] = whole; HOLD(is_the_map(made.c_str()));
        w_live = 8; HOLD(!is_the_map(made.c_str())); w_live = 0xffffffffu; HOLD(!is_the_map(made.c_str()));
        for (int i = 1; i < 8; ++i) HOLD(!opens[i].used);
    }
    done("the compare sees every byte of the head, the first, a middle and the last of the map, and the length");

    fresh(); change_map(0); left = 3000; w_dirty = 1; frame();
    HOLD(kept.unsaved); HOLD(notices.empty());
    left = 3000; frame(); frame();
    HOLD(notices.size() == 1 && notices[0] == "DISK FULL: TAPE NOT SAVED");
    frames(60000); HOLD(notices.size() == 1); HOLD(lines.size() == 1); HOLD(w_dirty == 0);
    done("a recording on a full disk: the notice within two frames, once, and the disk left alone while it stays full");

    left = 256 * 1024 - 1; frames(20000); HOLD(kept.unsaved); HOLD(lines.size() == 1);
    left = 256 * 1024; frames(10100);
    HOLD(!kept.unsaved); HOLD(files[map_path(0)] == live_map()); HOLD(lines.size() == 2 && strstr(lines[1].c_str(), "tape 1: its map on the disk is up to date again"));
    { u32 w = wakes; frames(30000); HOLD(wakes == w); HOLD(notices.size() == 1 && lines.size() == 2); }
    done("room made again: the tape saves itself within ten seconds, a line says so, and no more is asked");

    fresh(); change_map(0); left = 3000; w_dirty = 1; frames(64); HOLD(notices.size() == 1);
    change_map(0); left = 2000; w_dirty = 1; frames(64); HOLD(notices.size() == 2); HOLD(lines.size() == 1);
    for (int i = 0; i < 200; ++i) { change_map(0); left = 2000; w_dirty = 1; frames(370); } HOLD(lines.size() == 1); HOLD(kept.unsaved);       // a minute of it: a save at every piece, one line
    done("the next recording on the full disk says it again, the log does not");

    fresh(); change_map(0); in_save = [] { w_records[50] ^= 2; in_save = 0; }; w_dirty = 1; frames(64);
    HOLD(!kept.unsaved); HOLD(notices.empty()); HOLD(files[map_path(0)] == live_map());
    done("a map that changed while it was written: saved at the next try, no notice");

    fresh(); change_map(0); rename_fails = true; w_dirty = 1; frames(200);
    HOLD(notices.size() == 1 && notices[0] == "TAPE NOT SAVED"); HOLD(kept.unsaved);
    frames(60000); HOLD(notices.size() == 1); HOLD(lines.size() == 1);
    rename_fails = false; frames(10100); HOLD(!kept.unsaved); HOLD(files[map_path(0)] == live_map()); HOLD(lines.size() == 2);
    done("a save that fails with room there: TAPE NOT SAVED once, tried every ten seconds, saved when it can be");

    fresh(); good = files[map_path(0)]; change_map(0); left = 3000; unload();
    w_loaded = 1; { Bytes two = files[map_path(1)]; left = 3000; frames(200);
        HOLD(notices.size() == 1 && notices[0] == "DISK FULL: TAPE NOT SAVED"); HOLD(!kept.unsaved); HOLD(lines.size() == 2 && strstr(lines[1].c_str(), "tape 1: unloaded as its last whole map has it"));
        left = ROOMY; frames(30000); HOLD(w_dirty == 0); HOLD(files[map_path(1)] == two); HOLD(files[map_path(0)] == good); }
    fresh(); change_map(0); rename_fails = true; w_dirty = 1; frames(5100); HOLD(kept.unsaved && kept.said);
    { size_t before = lines.size(); u32 tries = apart_ms; for (int i = 0; i < 12000 && apart_ms == tries; ++i) frame(); unload(); w_loaded = 1; frames(100);           // within the second of the base's own try
        HOLD(!kept.unsaved); HOLD(lines.size() > before && strstr(lines.back().c_str(), "tape 1: unloaded as its last whole map has it")); }
    done("a tape unloaded while it is not saved: said once more, and nothing is asked for the tape loaded after it");

    fresh(); w_loaded = -1; w_selected = -1; change_map(0); left = 100; save(0); frame(); frames(200);
    HOLD(notices.size() == 1 && notices[0] == "DISK FULL"); HOLD(!kept.unsaved); HOLD(lines.size() == 1);
    done("a new tape's first map that was not written whole: DISK FULL, and nothing to save later");

    int list = 0;
    fresh(); left = 2048 * 1024 - 1; new_place(&list); frame();
    HOLD(news == 0); HOLD(notices.size() == 1 && notices[0] == "DISK FULL"); HOLD(lines.size() == 1 && strstr(lines[0].c_str(), "a new tape: not begun, 2047 KiB free"));
    left = 2048 * 1024; new_place(&list); HOLD(news == 1 && handed == &list);
    unreadable = true; new_place(&list); HOLD(news == 1);
    unreadable = false; left = 0; w_selected = -1; handed = 0; new_place(&list); HOLD(news == 2 && handed == &list);
    done("the list's new tape: not begun under 2 MiB, or with a space that cannot be read; the one behind the last tape's delete goes on");

    fresh(); left = 2048 * 1024 - 1; copy_place(&list); frame();
    HOLD(copies == 0); HOLD(notices.size() == 1 && notices[0] == "DISK FULL"); HOLD(lines.size() == 1);
    left = 2048 * 1024; copy_place(&list); HOLD(copies == 1 && handed == &list);
    done("the list's copy of a tape: not begun under 2 MiB, run at 2 MiB");

    fresh(); left = 1000; op1f_tape_unsaved(ONE, 0, 1); frames(100);
    HOLD(notices.size() == 1 && notices[0] == "DISK FULL: TAPE NOT SAVED"); HOLD(w_dirty == 0);
    op1f_tape_unsaved(ONE, 1, 0); HOLD(kept.unsaved); op1f_tape_unsaved(0, 0, 0); HOLD(kept.unsaved);
    left = ROOMY; now_ms += 10000; op1f_map_frame(); HOLD(w_dirty == 1); w_dirty = 0;
    op1f_tape_unsaved(ONE, 0, 0); HOLD(!kept.unsaved); HOLD(lines.size() == 1);
    op1f_tape_unsaved(ONE, 0, 0); op1f_tape_unsaved(0, 0, 1); HOLD(lines.size() == 1); HOLD(!kept.unsaved);
    notices.clear(); op1f_tape_unsaved(ONE, 1, 1); frame(); HOLD(notices.size() == 1 && notices[0] == "DISK FULL"); HOLD(!kept.unsaved);
    done("a pack's own file beside the map: the same notice and the same later save for the loaded tape; DISK FULL for one not loaded");

    fresh(); change_map(0); left = 3000; behind = [] { op1f_tape_unsaved(ONE, 0, 0); }; w_dirty = 1; frames(100);
    HOLD(kept.unsaved); HOLD(notices.size() == 1 && notices[0] == "DISK FULL: TAPE NOT SAVED"); HOLD(lines.size() == 1);
    left = ROOMY; frames(10100); HOLD(!kept.unsaved); HOLD(files[map_path(0)] == live_map()); HOLD(lines.size() == 2);
    fresh(); change_map(0); in_save = [] { op1f_tape_unsaved(ONE, 0, 1); }; left = 3000; w_dirty = 1; frame(); left = ROOMY; in_save = 0; w_dirty = 1; frame();
    HOLD(files[map_path(0)] == live_map()); HOLD(kept.unsaved); op1f_tape_unsaved(TWO, 0, 0); HOLD(kept.unsaved); op1f_tape_unsaved(ONE, 0, 0); HOLD(!kept.unsaved);
    fresh(); op1f_tape_unsaved(ONE, 0, 1); op1f_tape_unsaved(TWO, 0, 1); op1f_tape_unsaved(ONE, 0, 0); HOLD(kept.unsaved); op1f_tape_unsaved(TWO, 0, 0); HOLD(!kept.unsaved);
    done("the map and two packs' files in one save: saved only when none of them says it is not, in any order");

    fresh(); { static int saves; saves = 0; behind = [] { ++saves; op1f_tape_unsaved(ONE, 0, 1); }; w_dirty = 1; frames(60000);
        HOLD(saves >= 5 && saves <= 9); HOLD(notices.size() == 1 && notices[0] == "TAPE NOT SAVED"); HOLD(lines.empty());
        saves = 0; rename_fails = true; change_map(0); w_dirty = 1; frames(60000); HOLD(saves >= 5 && saves <= 9); HOLD(notices.size() == 2); HOLD(lines.size() == 1); }
    done("a pack's file that never can be written, alone or with the map: a try every ten seconds and no more, one notice");

    fresh(); change_map(0); rename_fails = true; unload(); w_loaded = 1; frames(200);
    HOLD(notices.size() == 1 && notices[0] == "TAPE NOT SAVED"); HOLD(!kept.unsaved); HOLD(lines.size() == 2);
    done("an unload that could not save with room there: the notice says it too");

    fresh(); change_map(0); rename_loses = true; save(0);
    HOLD(!files.count(map_path(0))); HOLD(files[made_path(0)] == live_map()); HOLD(lines.size() == 1 && strstr(lines[0].c_str(), "there is none on the disk"));
    rename_loses = false; save(0); HOLD(files[map_path(0)] == live_map()); HOLD(!files.count(made_path(0)));
    done("a refused rename that took the good map away: the whole temporary is left, and the next save puts it in place");

    fresh(); { Bytes whole = files[map_path(0)];
        opens[0].used = false; w_loaded = -1; load(0);        // a start on a full disk: the log has no file
        HOLD(live_map() == whole); HOLD(lines.size() == 1 && strstr(lines[0].c_str(), "its handle was 0"));
        for (int i = 0; i < 8; ++i) HOLD(!opens[i].used);
        u8* t = w_records + w_live * RECORD; t[10] ^= 2; w_dirty = 1; frames(100);
        Bytes b = files[map_path(0)]; HOLD(b == live_map()); int far = 0; for (size_t i = 0; i < b.size() && i < whole.size(); ++i) far += b[i] != whole[i]; HOLD(far == 1);
        for (int i = 0; i < 8; ++i) HOLD(!opens[i].used);
        load(1); HOLD(live_map() == files[map_path(1)]); HOLD(lines.size() == 1);
        files.erase(map_path(0)); HOLD(open_place(map_path(0).c_str(), 0) == -1); HOLD(!opens[0].used); opens[0].used = true; }
    done("a start without the log's file: the map is read and saved all the same, with no handle left open");

    HOLD(!wrong); for (int i = 1; i < 8; ++i) HOLD(!opens[i].used);
    done("no file left open, no call out of order");
    printf("map whole host test: %s\n", failures ? "FAILED" : "ok");
    return failures ? 1 : 0;
}
