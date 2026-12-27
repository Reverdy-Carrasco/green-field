// Host test of step R36: an engine pack's sounds' folder left out of the sound list while the pack is off. Two units on
// one disk in memory: the engines unit (module/build_r6d_engines.cpp: sound_text, write_sound, record_step and its
// helpers, run frame by frame through sounds_frame) writes an engine's sounds and the record user/pf/.sounds-<engine>;
// the hidden-folders unit (module/build_r36_hidden.cpp: op1f_hidden_next at the walk of the sound folders,
// op1f_hidden_disk_count, op1f_hidden_frame) reads it. Built for a 32-bit target (the card headers hold four-byte
// addresses), once, and run once for every case: tools/tests/test_engines_hidden.py, with emscripten and node,
//   em++ -std=c++17 -DOP1F_HOST -I module -I tools/tests/host tools/tests/host/engines_hidden_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. VERBOSE=1 prints the units' lines.
//
// Each case is a named check: one line "check ok: <name>" or "check FAIL: <name>" at the end, the Python test holding
// every name. For each line of the first record the engines unit writes, a line "zlib <size> <crc> <bytes in hex>" of
// the file it names, which the Python test holds to zlib's CRC-32.
//
// The engines unit comes in first, with its stand-ins (tools/tests/host/mock_engines_r6d.h); the hidden-folders unit
// after it inside a namespace of its own (both units keep file-local names of the same spelling), on the same disk:
// its file size, open, read, close and count are the engines unit's stand-ins, its folder listing and logger are
// below, and the firmware's word 0x08023a84 (the synth sounds' total, the counter of the synth passes of the walk) is
// one word for both. No byte of the firmware is in this file.
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#define __attribute__(x)                                // Visual Studio's compiler has no weak names: the harness defines them
#endif
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "../../../module/build_r6d_engines.cpp"

// ---------------------------------------------------------------- the checks

struct Named { unsigned calls, fails; };
static std::vector<std::string> named_order;
static std::map<std::string, Named> named;
static const char* now_case = "";

static void check(const char* name, bool ok, const std::string& detail = std::string()) {
    if (!named.count(name)) named_order.push_back(name);
    Named& n = named[name];
    ++n.calls;
    if (ok) return;
    ++n.fails;
    printf("  FAIL in %s: %s%s%s\n", now_case, name, detail.empty() ? "" : ": ", detail.c_str());
}

static void fatal(const char* what, unsigned a) {
    printf("FATAL in %s: %s 0x%08x\n", now_case, what, a);
    exit(2);
}

static std::string shown(const std::string& s) {
    std::string out;
    for (char c : s) out += c == '\n' ? std::string("\\n") : std::string(1, c);
    return out;
}

// zlib's CRC-32 by its table, apart from the units' op1f_crc32_add.
static unsigned crc_table[256];
static unsigned zlib_crc(const std::string& s) {
    if (!crc_table[1])
        for (unsigned i = 0; i < 256; ++i) {
            unsigned c = i;
            for (int k = 0; k < 8; ++k) c = c & 1u ? 0xedb88320u ^ (c >> 1) : c >> 1;
            crc_table[i] = c;
        }
    unsigned c = 0xffffffffu;
    for (unsigned char b : s) c = crc_table[(c ^ b) & 0xffu] ^ (c >> 8);
    return c ^ 0xffffffffu;
}

// ---------------------------------------------------------------- the disk

static std::map<std::string, std::string> disk;      // files by path
static std::set<std::string> folders;                // folders by path, no ending slash
struct OpenFile { std::string path; size_t at; };
static std::map<int, OpenFile> files_open;
static int next_handle = 3;
static std::map<std::string, unsigned> opened;       // the opens of each path, since the last clear
static unsigned opens_this_frame, most_opens_in_a_frame, frames_run;
static std::vector<std::string> landed;              // the files written whole, in order: a sound by its rename, the base's writes
static unsigned writes_opened;                       // files opened to write
static unsigned base_writes;

static std::string parent_of(const std::string& p) {
    size_t slash = p.rfind('/');
    return slash == std::string::npos ? std::string() : p.substr(0, slash);
}
static void make_folder(std::string p) {
    while (!p.empty() && p.back() == '/') p.pop_back();
    while (!p.empty()) {
        folders.insert(p);
        p = parent_of(p);
    }
}
static void put_file(const std::string& path, const std::string& bytes) {
    make_folder(parent_of(path));
    disk[path] = bytes;
}

// The firmware's words the units read and write: the synth sounds' total is the counter of the synth passes.
static unsigned synth_word, drum_word, disk_open;
static int user_count;

unsigned int mock_rd32(unsigned int a) {
    if (a == (unsigned)SYNTH_TOTAL) return synth_word;
    if (a == (unsigned)DRUM_TOTAL) return drum_word;
    if (a == (unsigned)DISK_OPEN) return disk_open;
    fatal("a word the model does not hold", a);
    return 0;
}
unsigned int mock_rd16(unsigned int a) { fatal("a halfword the model does not hold", a); return 0; }
unsigned int mock_rd8(unsigned int a) {
    if (a == (unsigned)SYNTH_COUNTING || a == (unsigned)DRUM_COUNTING) return 0;
    if (a >= (unsigned)MAY_ADD_ENTRY && a < (unsigned)MAY_ADD_ENTRY + 8u) return 0;   // not stock's: a pack's check, which answers 1
    fatal("a byte the model does not hold", a);
    return 0;
}
void mock_wr32(unsigned int a, unsigned int) { fatal("a write the model does not take", a); }
unsigned int mock_cycles() { return 0; }
unsigned int mock_mask() { return 0; }
void mock_unmask(unsigned int) {}
int mock_user_sounds() { return user_count; }
unsigned int mock_classic() { return 0; }
static unsigned may_add = 1;                          // what the pack's check of the room answers
unsigned int mock_may_add() { return may_add; }

int mock_file_size(const char* p) {
    auto f = disk.find(p);
    return f == disk.end() ? -1 : (int)f->second.size();
}
int mock_is_folder(const char* p) { return folders.count(p) ? 1 : 0; }
int mock_make_folders(const char* p) {
    make_folder(p);
    return 1;
}
int mock_open(const char* p, const char* mode) {
    ++opens_this_frame;
    ++opened[p];
    if (strcmp(mode, "rb") == 0) {
        if (!disk.count(p)) return -1;
    } else if (strcmp(mode, "w+b") == 0) {
        if (!folders.count(parent_of(p))) return -1;
        ++writes_opened;
        disk[p] = "";
    } else {
        fatal("an open of a mode the model does not take", 0);
    }
    files_open[next_handle] = OpenFile{p, 0};
    return next_handle++;
}
int mock_read(void* buffer, unsigned size, unsigned count, int handle) {
    auto h = files_open.find(handle);
    if (h == files_open.end() || size == 0) fatal("a read of no open file", (unsigned)handle);
    const std::string& s = disk[h->second.path];
    size_t n = (size_t)size * count;
    if (n > s.size() - h->second.at) n = s.size() - h->second.at;
    n -= n % size;
    memcpy(buffer, s.data() + h->second.at, n);
    h->second.at += n;
    return (int)(n / size);
}
int mock_write(const void* data, unsigned size, unsigned count, int handle) {
    auto h = files_open.find(handle);
    if (h == files_open.end()) fatal("a write to no open file", (unsigned)handle);
    std::string& s = disk[h->second.path];
    s.resize(h->second.at);
    s.append((const char*)data, (size_t)size * count);
    h->second.at = s.size();
    return (int)count;
}
void mock_close(int handle) {
    if (!files_open.erase(handle)) fatal("a close of no open file", (unsigned)handle);
}
int mock_rename(const char* from, const char* to) {
    if (!disk.count(from) || disk.count(to) || !folders.count(parent_of(to))) return 0;
    disk[to] = disk[from];
    disk.erase(from);
    landed.push_back(to);
    return 1;
}

// The folders unit's write of a base's file, whole; an answer of the case's for the next `refusals` calls.
static int refusal_answer, refusals;
static std::string refused_path;                      // not empty: a path whose writes fail while `path_failures` is above 0,
static int path_lands, path_failures;                 // after `path_lands` that land
static unsigned path_tries;
extern "C" int op1f_folders_write_base(const char* path, const void* data, unsigned bytes) {
    ++opens_this_frame;
    ++base_writes;
    if (refusals > 0) {
        --refusals;
        return refusal_answer;
    }
    if (refused_path == path) {
        ++path_tries;
        if (path_lands > 0) {
            --path_lands;
        } else if (path_failures > 0) {
            --path_failures;
            return OP1F_FAILED;
        }
    }
    put_file(path, std::string((const char*)data, bytes));
    landed.push_back(path);
    return (int)bytes;
}

#define UNUSED(name, ret, ...) ret name(__VA_ARGS__) { fatal(#name " (not in this harness)", 0); return (ret)0; }
#define UNUSED_VOID(name, ...) void name(__VA_ARGS__) { fatal(#name " (not in this harness)", 0); }
UNUSED_VOID(mock_room_pick, unsigned, unsigned)
UNUSED_VOID(mock_knob_set, unsigned, const unsigned*)
UNUSED(mock_engine_screen, unsigned, unsigned)
UNUSED(mock_engine_cursor, unsigned, unsigned, unsigned char*)
UNUSED(mock_json_member, const void*, const void*, const char*)
UNUSED(mock_json_size, unsigned, const void*)
UNUSED(mock_json_element, const void*, const void*, unsigned)
UNUSED_VOID(mock_json_make, void*, int)
UNUSED(mock_json_place, void*, void*, const char*)
UNUSED(mock_json_append, void*, void*, const void*)
UNUSED(mock_json_assign, void*, void*, const void*)
UNUSED_VOID(mock_json_destroy, void*)
UNUSED_VOID(mock_json_text, void*, const char*)
UNUSED_VOID(mock_json_number, void*, int)
UNUSED(mock_json_int, int, const void*)

// The other units' names the engines unit links to; none is reached here.
Op1fCards2 op1f_cards_2;
volatile unsigned op1f_lfos_waves, op1f_screen_asked, op1f_stand_screens[2 * OP1F_STAND_ENTRIES], op1f_effects_wave_ticks[2];
extern "C" UNUSED_VOID(op1f_cards_lists)
extern "C" UNUSED(op1f_cards_verdict, int, unsigned)
extern "C" UNUSED_VOID(op1f_cards_call_in, unsigned, unsigned, Op1fCallKept*)
extern "C" UNUSED_VOID(op1f_cards_call_out, unsigned, const Op1fCallKept*)
extern "C" UNUSED(op1f_memory_more, int, unsigned, unsigned, const char*)
extern "C" UNUSED(op1f_memory_block, void*, int)
extern "C" UNUSED(op1f_memory_refusal, const char*)
extern "C" UNUSED(op1f_keeps_engine_get, int, unsigned, char*, unsigned)
extern "C" UNUSED(op1f_keeps_engine_set, int, unsigned, const char*)

static std::vector<std::string> engine_lines, hidden_lines;
static void keep_line(std::vector<std::string>* lines, const char* who, int level, const char* format, va_list args) {
    char text[2048];
    vsnprintf(text, sizeof text, format, args);
    lines->push_back(text);
    if (getenv("VERBOSE")) printf("  %s %d %s\n", who, level, text);
}
extern "C" void op1f_log(int level, const char*, int, const char* format, ...) {
    va_list args;
    va_start(args, format);
    keep_line(&engine_lines, "engines", level, format, args);
    va_end(args);
}

// ---------------------------------------------------------------- the hidden-folders unit, on the same disk

// A folder's listing: the handle, and the entry it answers (its name at +11), the handle itself as on the unit.
enum { ENTRY_NAME_AT = 11 };
struct Listing {
    char entry[ENTRY_NAME_AT + 260];
    std::vector<std::string> names;
    size_t at;
};
static int listings_open;

static void* host_dir_open(const char* path) {
    std::string p = path;
    if (!folders.count(p)) return 0;                  // a path with the ending slash opens nothing
    Listing* l = new Listing();
    l->names.push_back(".");
    l->names.push_back("..");
    std::set<std::string> inside;
    std::string head = p + "/";
    for (const auto& f : disk)
        if (f.first.compare(0, head.size(), head) == 0 && f.first.find('/', head.size()) == std::string::npos) inside.insert(f.first.substr(head.size()));
    for (const auto& f : folders)
        if (f.compare(0, head.size(), head) == 0 && f.find('/', head.size()) == std::string::npos) inside.insert(f.substr(head.size()));
    for (const auto& n : inside) l->names.push_back(n);
    l->at = 0;
    ++listings_open;
    return l;
}
static void* host_dir_next(void* handle) {
    Listing* l = (Listing*)handle;
    if (l->at >= l->names.size()) return 0;
    memset(l->entry, 0x55, sizeof l->entry);
    strncpy(l->entry + ENTRY_NAME_AT, l->names[l->at++].c_str(), 259);
    l->entry[ENTRY_NAME_AT + 259] = 0;
    return l;
}
static int host_dir_close(void* handle) {
    delete (Listing*)handle;
    --listings_open;
    return 0;
}

// The engines unit's listing of an engine's folder at its first record (R36): the same listing, a folder opened counted
// with the frame's files.
static unsigned dir_opens;                           // folders the engines unit opened
static bool left_open;                               // a folder or a file of the engines unit's still open after a frame
void* mock_dir_open(const char* path) {
    ++opens_this_frame;
    ++dir_opens;
    return host_dir_open(path);
}
void* mock_dir_next(void* handle) { return host_dir_next(handle); }
int mock_dir_close(void* handle) { return host_dir_close(handle); }
static void hidden_log(int level, const char*, int, const char* format, ...) {
    va_list args;
    va_start(args, format);
    keep_line(&hidden_lines, "hidden", level, format, args);
    va_end(args);
}

#define STOCK_LOG hidden_log
#undef STOCK_DIR_OPEN                                   // the engines unit's stand-ins count its opens: the walk's are its own
#undef STOCK_DIR_NEXT
#undef STOCK_DIR_CLOSE
#define STOCK_DIR_OPEN host_dir_open
#define STOCK_DIR_NEXT host_dir_next
#define STOCK_DIR_CLOSE host_dir_close
#define SYNTH_TOTAL synth_word
#define OP1F_BUILD_R1_CARD_H                            // the engines unit's card header brought OP1F_NAMED; level 1's would declare the card's types again
namespace hidden_unit {
#include "../../../module/build_r36_hidden.cpp"
}
#undef SYNTH_TOTAL
#undef STOCK_LOG

static const unsigned SYNTH_COUNTER_WORD = 0x08023a84u, DRUM_COUNTER_WORD = 0x08023a88u;

// ---------------------------------------------------------------- starts

static Op1fSound pack_sounds[OP1F_ENGINE_SOUNDS_MOST];
static std::string pack_texts[OP1F_ENGINE_SOUNDS_MOST];
static Op1fEngine pack_table;

static void set_sound(unsigned i, const char* name, const std::string& text) {
    memset(pack_sounds[i].name, 0, sizeof pack_sounds[i].name);
    strncpy(pack_sounds[i].name, name, sizeof pack_sounds[i].name - 1);
    pack_texts[i] = text;
    pack_sounds[i].text = pack_texts[i].c_str();
    pack_sounds[i].bytes = (unsigned)pack_texts[i].size();
}

// The engines unit at a start: the pack's engine `name` registered (or no engine, the pack off), the catalog read
// (op1f_engines_known), the store read at the first frame.
static void engines_start(const char* name, unsigned version, unsigned sounds, int registered) {
    Engine* e = &engines[0];
    memset(e, 0, sizeof *e);
    memset(&pack_table, 0, sizeof pack_table);
    pack_table.sounds = sounds;
    pack_table.sound = pack_sounds;
    e->table = &pack_table;
    e->number = 0;
    strncpy(e->name, name, sizeof e->name - 1);
    e->version = version;
    op1f_engines_registered = registered ? 1u : 0u;
    known = 1;
    for (unsigned i = 0; i < 8u; ++i) dsynth_low[i] = 0, dsynth_high[i] = 32767;
    store_dirty = 0;
    store_failures = store_waits = store_room = 0;
    sounds_next = 0;
    room_taken = 0;
    temporary_made = 0;
    for (u32 k = 0; k < (u32)ENGINES; ++k) room[k] = 0, sounds_written[k] = 0, sound_failures[k] = 0, settled[k] = 0;
    memset(&record, 0, sizeof record);
    if (synth_word == 0) synth_word = 612;              // the firmware's count was had before the first frame
    drum_word = 342;
    user_count = 40;
    store_read();
}

// Engines registered by name only, for the walk's cases (the engines unit's answers read the names and `known`).
static void engines_named(int is_known, const std::vector<std::string>& names) {
    known = is_known ? 1u : 0u;
    for (u32 k = 0; k < (u32)names.size(); ++k) {
        memset(&engines[k], 0, sizeof engines[k]);
        strncpy(engines[k].name, names[k].c_str(), sizeof engines[k].name - 1);
    }
    op1f_engines_registered = (unsigned)names.size();
}

static void frames(int count) {
    for (int f = 0; f < count; ++f) {
        opens_this_frame = 0;
        sounds_frame();
        if (opens_this_frame > most_opens_in_a_frame) most_opens_in_a_frame = opens_this_frame;
        if (listings_open != 0 || !files_open.empty()) left_open = true;
        ++frames_run;
    }
}

// The hidden-folders unit at a start: every word of its own as a start finds it.
static void hidden_start() {
    memset(&hidden_unit::published, 0, sizeof hidden_unit::published);
    memset(&hidden_unit::seen, 0, sizeof hidden_unit::seen);
    hidden_unit::result_walks = 0;
    hidden_unit::hidden_last = 0;
    hidden_unit::walking = 0;
    hidden_unit::candidates_read = 0;
    hidden_unit::candidate_count = 0;
    hidden_unit::said_walks = 0;
    hidden_unit::said_sum = 0;
    hidden_unit::said_once = 0;
    hidden_unit::store_passed = 0;
    hidden_unit::passed_looked = 0;
}

// ---------------------------------------------------------------- the firmware's walk of the sound folders

// The stack below a call written with bytes that differ at each call: a byte of the hidden-folders unit's that it does
// not set holds another value at each walk.
static unsigned scribble_seed = 1;
static void scribble() {
    volatile unsigned char pad[16384];
    unsigned seed = scribble_seed++;
    for (unsigned i = 0; i < (unsigned)sizeof pad; ++i) pad[i] = (unsigned char)(seed * 101u + i * 7u);
}

struct Walk {
    std::vector<std::string> listed;   // the top entries the walk takes, "." ones passed over
    unsigned counted;                  // the sounds the walk itself counted
    unsigned raised;                   // the counter's raise at the call that ended the pass
    unsigned opens;                    // files opened during the pass
    bool entry_held;                   // each top entry stayed as it was while its folder was listed
    bool closed;                       // no folder and no file left open at the end
};

static bool has(const std::vector<std::string>& v, const char* s) {
    for (const auto& x : v)
        if (x == s) return true;
    return false;
}

// One pass of the walker over `top`: its call of folder_next for the top folder, made through the place
// (op1f_hidden_next with the counter's address and the pass's content); each folder inside listed through a handle of
// its own while the top entry is held; the counter stepped for each name of five characters or more ending in ".json".
static Walk walk_pass(const char* top, unsigned counter, unsigned content) {
    unsigned* word = counter == SYNTH_COUNTER_WORD ? &synth_word : &drum_word;
    Walk w;
    w.counted = w.raised = 0;
    w.entry_held = true;
    unsigned opens_before = 0;
    for (const auto& o : opened) opens_before += o.second;
    void* handle = host_dir_open(top);
    if (!handle) fatal("a walk of no folder", 0);
    for (;;) {
        unsigned before = *word;
        scribble();
        void* entry = hidden_unit::op1f_hidden_next(handle, counter, content);
        if (!entry) {
            w.raised = *word - before;
            break;
        }
        std::string name = (const char*)entry + ENTRY_NAME_AT;
        if (name[0] == '.') continue;
        w.listed.push_back(name);
        void* inside = host_dir_open((std::string(top) + "/" + name).c_str());
        if (!inside) continue;
        for (void* e; (e = host_dir_next(inside)) != 0;) {
            const char* n = (const char*)e + ENTRY_NAME_AT;
            size_t len = strlen(n);
            if (len >= 5 && strcmp(n + len - 5, ".json") == 0) ++*word, ++w.counted;
        }
        host_dir_close(inside);
        if (name != (const char*)entry + ENTRY_NAME_AT) w.entry_held = false;
    }
    host_dir_close(handle);
    unsigned opens_after = 0;
    for (const auto& o : opened) opens_after += o.second;
    w.opens = opens_after - opens_before;
    w.closed = listings_open == 0 && files_open.empty();
    return w;
}

static Walk factory_walk;

// The synth half of the walk: the counter set to 0, the factory's pass, then the user's.
static Walk walk_synth() {
    synth_word = 0;
    factory_walk = walk_pass("content/synth_presets", SYNTH_COUNTER_WORD, 1);
    return walk_pass("user/synth_presets", SYNTH_COUNTER_WORD, 0);
}

// ---------------------------------------------------------------- the disk's start

static void fresh_disk() {
    disk.clear();
    folders.clear();
    files_open.clear();
    opened.clear();
    landed.clear();
    make_folder("user/synth_presets");
    make_folder("user/drum_presets");
    make_folder("user/pf");
    make_folder("tmp");
    put_file("content/synth_presets/bows/factory one.json", "{\"f\":1}");
    put_file("content/synth_presets/bows/factory two.json", "{\"f\":2}");
    put_file("content/synth_presets/keys/factory three.json", "{\"f\":3}");
}
static const unsigned FACTORY_SOUNDS = 3;

static std::string record_line(const std::string& stem, const std::string& bytes) {
    char b[128];
    snprintf(b, sizeof b, "%u %08x %s\n", (unsigned)bytes.size(), zlib_crc(bytes), stem.c_str());
    return b;
}

// A record's lines after its first, in order of their text: a record's lines have no order of their own.
static std::vector<std::string> lines_of(const std::string& text, std::string* first) {
    std::vector<std::string> lines;
    size_t at = 0;
    while (at < text.size()) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size() - 1;
        lines.push_back(text.substr(at, end + 1 - at));
        at = end + 1;
    }
    if (first) *first = lines.empty() ? std::string() : lines[0];
    if (!lines.empty()) lines.erase(lines.begin());
    std::sort(lines.begin(), lines.end());
    return lines;
}

// The text the elder engines unit wrote for a pack's sound: the pack's own, or, with no member "op1f_engine", that
// member with the engine's name put in after the '{' (the spaces after it dropped).
static std::string elder_text(const std::string& engine, const std::string& text) {
    if (text.find("\"op1f_engine\"") != std::string::npos) return text;
    size_t rest = text.find('{') + 1;
    while (rest < text.size() && (text[rest] == ' ' || text[rest] == '\t' || text[rest] == '\n' || text[rest] == '\r')) ++rest;
    return "{\"op1f_engine\": \"" + engine + (rest < text.size() && text[rest] == '}' ? "\"" : "\", ") + text.substr(rest);
}

static std::string sound_path_of(const char* engine, const char* sound) {
    return std::string("user/synth_presets/") + engine + "/" + sound + ".json";
}
static int index_in(const std::vector<std::string>& v, const std::string& s, int last) {
    int found = -1;
    for (int i = 0; i < (int)v.size(); ++i)
        if (v[i] == s) {
            found = i;
            if (!last) break;
        }
    return found;
}

// ---------------------------------------------------------------- the record (the engines unit)

static const char* RECORD = "user/pf/.sounds-bows";
static const char* STORE = "user/pf/.engines";

static void the_record() {
    set_sound(0, "soft pad", "{\"type\": \"dsynth\", \"knobs\": [1, 2, 3, 4, 5, 6, 7, 8]}");
    set_sound(1, "with-member", "{\"op1f_engine\": \"bows\", \"type\": \"dsynth\", \"knobs\": [8, 7, 6, 5, 4, 3, 2, 1]}");
    set_sound(2, "spaced_one", "  {\n  \"knobs\": [0, 0, 0, 0, 32767, 32767, 32767, 32767],\n  \"type\": \"dsynth\"\n}\n");

    now_case = "the first start of version 2a";
    fresh_disk();
    hidden_start();
    engines_start("bows", 0x2a, 3, 1);
    base_writes = writes_opened = 0;
    frames(40);
    {
        bool same = true;
        for (unsigned i = 0; i < 3; ++i) {
            std::string p = sound_path_of("bows", pack_sounds[i].name);
            if (!disk.count(p) || disk[p] != elder_text("bows", pack_texts[i])) same = false;
        }
        check("record: the sound files written byte for byte as the elder wrote them", same);
        int record_at = index_in(landed, RECORD, 0), last_sound = -1;
        for (unsigned i = 0; i < 3; ++i) {
            int at = index_in(landed, sound_path_of("bows", pack_sounds[i].name), 1);
            if (at > last_sound) last_sound = at;
        }
        int last_store = index_in(landed, STORE, 1);
        check("record: written once, after every sound and the store's line of the version",
              record_at >= 0 && index_in(landed, RECORD, 1) == record_at && last_sound >= 0 && record_at > last_sound && record_at > last_store &&
                  disk[STORE] == "2a 1 bows\n",
              "the store " + shown(disk[STORE]));
        std::string first, expected_first;
        std::string want = "2a 1\n";
        for (unsigned i = 0; i < 3; ++i) want += record_line(pack_sounds[i].name, disk[sound_path_of("bows", pack_sounds[i].name)]);
        check("record: the version first, a line a sound with its file's size and CRC-32",
              lines_of(disk[RECORD], &first) == lines_of(want, &expected_first) && first == "2a 1\n", shown(disk[RECORD]));
        // zlib's CRC-32 of each file, for the Python test: from the record as the unit wrote it.
        for (const std::string& l : lines_of(disk[RECORD], 0)) {
            unsigned size = 0, crc = 0;
            char name[64] = {0};
            if (sscanf(l.c_str(), "%u %8x %63[^\n]", &size, &crc, name) != 3) continue;
            std::string& bytes = disk[std::string("user/synth_presets/bows/") + name + ".json"];
            printf("zlib %u %08x ", size, crc);
            for (unsigned char c : bytes) printf("%02x", c);
            printf("\n");
        }
        bool said = false;
        for (const auto& l : engine_lines)
            if (l == "engine: 'bows' recorded 3 sound(s) the base wrote into synth_presets/bows") said = true;
        check("record: its line said", said);
    }

    now_case = "the next start of version 2a";
    std::string record_2a = disk[RECORD], store_2a = disk[STORE];
    engines_start("bows", 0x2a, 3, 1);
    base_writes = writes_opened = 0;
    landed.clear();
    frames(20);
    check("record: an up-to-date record makes no write",
          base_writes == 0 && writes_opened == 0 && landed.empty() && disk[RECORD] == record_2a && disk[STORE] == store_2a && settled[0] == 1);

    // End to end: the pack taken off; at the next start no engine is registered, and the walk leaves the folder out.
    now_case = "the pack taken off after 2a";
    engines_start("bows", 0x2a, 3, 0);
    hidden_start();
    user_count = 57;
    Walk w = walk_synth();
    check("end to end: the record the engines unit wrote is the one the walk takes, the folder left out",
          !has(w.listed, "bows") && w.raised == 3 && synth_word == FACTORY_SOUNDS + 3 && hidden_unit::hidden_last == 3 && w.closed);
    check("end to end: the disk mode's count less the sounds left out", hidden_unit::op1f_hidden_disk_count() == 54);
    now_case = "the pack back after 2a";
    engines_start("bows", 0x2a, 3, 1);
    hidden_start();
    w = walk_synth();
    check("end to end: the folder listed again once the engine is registered",
          has(w.listed, "bows") && w.raised == 0 && w.counted == 3 && hidden_unit::hidden_last == 0 && hidden_unit::op1f_hidden_disk_count() == 40);

    // A new version changes one sound's text and adds one: the earlier file stays, its earlier line with it.
    now_case = "version 2b";
    std::string spaced_2a = disk[sound_path_of("bows", "spaced_one")];
    set_sound(2, "spaced_one", "{\"type\": \"dsynth\", \"knobs\": [9, 9, 9, 9, 9, 9, 9, 9]}");
    set_sound(3, "new one", "{\"type\": \"dsynth\", \"knobs\": [2, 2, 2, 2, 2, 2, 2, 2]}");
    engines_start("bows", 0x2b, 4, 1);
    writes_opened = 0;
    frames(40);
    {
        std::string want = "2b 1\n" + record_line("soft pad", disk[sound_path_of("bows", "soft pad")]) +
                           record_line("with-member", disk[sound_path_of("bows", "with-member")]) + record_line("spaced_one", spaced_2a) +
                           record_line("new one", elder_text("bows", pack_texts[3]));
        std::string first;
        check("record: a version that changes a sound's text keeps the line of its earlier file, never written over",
              disk[sound_path_of("bows", "spaced_one")] == spaced_2a && disk[sound_path_of("bows", "new one")] == elder_text("bows", pack_texts[3]) &&
                  writes_opened == 1 && lines_of(disk[RECORD], &first) == lines_of(want, 0) && first == "2b 1\n",
              shown(disk[RECORD]));
        engines_start("bows", 0x2b, 4, 0);
        hidden_start();
        w = walk_synth();
        check("end to end: the record of 2b, with the earlier file's line, leaves the folder out", !has(w.listed, "bows") && w.raised == 4);
    }

    // A file of the owner's under a pack sound's name: other bytes of the same size, then a version that remakes the record.
    now_case = "the owner's soft pad, version 2c";
    std::string& soft = disk[sound_path_of("bows", "soft pad")];
    std::string owners = soft;
    owners[20] = owners[20] == 'X' ? 'Y' : 'X';
    soft = owners;
    engines_start("bows", 0x2c, 4, 1);
    writes_opened = 0;
    frames(40);
    {
        std::string first;
        std::vector<std::string> lines = lines_of(disk[RECORD], &first);
        bool none = true;
        for (const auto& l : lines)
            if (l.find(" soft pad\n") != std::string::npos) none = false;
        check("record: a file of the owner's under a pack sound's name gets no line",
              first == "2c 1\n" && lines.size() == 3 && none && disk[sound_path_of("bows", "soft pad")] == owners && writes_opened == 0, shown(disk[RECORD]));
        engines_start("bows", 0x2c, 4, 0);
        hidden_start();
        hidden_lines.clear();
        w = walk_synth();
        hidden_unit::op1f_hidden_frame();
        check("end to end: the owner's file keeps the folder listed, said by its name",
              has(w.listed, "bows") && w.raised == 0 && hidden_lines.size() == 1 &&
                  hidden_lines[0].find("bows (holds soft pad.json, not the base's)") != std::string::npos,
              hidden_lines.empty() ? std::string("no line") : hidden_lines[0]);
    }

    // A record of this form that does not read: made again, whole, with no sound written. Its earlier versions' lines are
    // lost with it, and it takes nothing in (only a folder with no record, or a test build's, does): spaced_one's file of
    // 2a, which names the engine but may have come after the first record, gets no line and keeps the folder listed.
    now_case = "an unreadable record";
    soft = elder_text("bows", pack_texts[0]);
    std::string want_2c = "2c 1\n" + record_line("soft pad", soft) + record_line("with-member", disk[sound_path_of("bows", "with-member")]) +
                          record_line("new one", disk[sound_path_of("bows", "new one")]);
    disk[RECORD] = "2c 1\n12 0000000g x\n";
    engines_start("bows", 0x2c, 4, 1);
    base_writes = writes_opened = 0;
    std::string store_2c = disk[STORE];
    frames(40);
    {
        std::string first;
        check("record: an unreadable record of this form is made again, taking nothing in",
              lines_of(disk[RECORD], &first) == lines_of(want_2c, 0) && first == "2c 1\n" && base_writes == 1 && writes_opened == 0 && disk[STORE] == store_2c,
              shown(disk[RECORD]));
    }

    // A full record: lines of sounds the pack no longer holds give their places, never a line of the pack's.
    now_case = "a full record, version 2d";
    {
        std::string full = "1 1\n" + record_line("soft pad", soft) + record_line("spaced_one", spaced_2a);
        for (int i = 1; i <= 62; ++i) full += "76 0000000a old " + std::to_string(i) + "\n";
        disk[RECORD] = full;
        engines_start("bows", 0x2d, 4, 1);
        frames(40);
        std::string first;
        std::vector<std::string> lines = lines_of(disk[RECORD], &first);
        std::string r = disk[RECORD];
        check("record: a full record gives up earlier versions' lines first",
              first == "2d 1\n" && lines.size() == 64 && r.find(" soft pad\n") != std::string::npos && r.find(" with-member\n") != std::string::npos &&
                  r.find(" spaced_one\n") != std::string::npos && r.find(" new one\n") != std::string::npos && r.find(" old 60\n") != std::string::npos &&
                  r.find(" old 61\n") == std::string::npos && r.find(" old 62\n") == std::string::npos,
              shown(r));
        engines_start("bows", 0x2d, 4, 0);
        hidden_start();
        w = walk_synth();
        check("end to end: a full record still leaves the folder out", !has(w.listed, "bows") && w.raised == 4);
    }

    // A store line of an older base (no record): the folder listed while the pack is off; with the pack on, the store's
    // version equal, no sound is written again, and the record made then leaves the folder out at the next start.
    now_case = "an older base's store";
    fresh_disk();
    set_sound(2, "spaced_one", "  {\n  \"knobs\": [0, 0, 0, 0, 32767, 32767, 32767, 32767],\n  \"type\": \"dsynth\"\n}\n");
    put_file(STORE, "2a 1 bows\n");
    for (unsigned i = 0; i < 3; ++i) put_file(sound_path_of("bows", pack_sounds[i].name), elder_text("bows", pack_texts[i]));
    engines_start("bows", 0x2a, 3, 0);
    hidden_start();
    w = walk_synth();
    check("end to end: an older base's store line, no record: the folder listed", has(w.listed, "bows") && w.raised == 0 && w.counted == 3);
    engines_start("bows", 0x2a, 3, 1);
    base_writes = writes_opened = 0;
    landed.clear();
    frames(40);
    check("end to end: an older base's store line at the same version: no sound written again",
          writes_opened == 0 && base_writes == 1 && landed.size() == 1 && landed[0] == RECORD && disk[STORE] == "2a 1 bows\n");
    engines_start("bows", 0x2a, 3, 0);
    hidden_start();
    w = walk_synth();
    check("end to end: the record made for an older base's folder leaves it out at the next start", !has(w.listed, "bows") && w.raised == 3);

    check("record: at most one file opened a frame", most_opens_in_a_frame <= 1, std::to_string(most_opens_in_a_frame) + " in a frame");
}

// ---------------------------------------------------------------- a folder's first record (the engines unit)

// The sounds of pluck's first version on the owner's unit, as an older base wrote them before records were made.
static const char* const PLUCK_V1[] = {"bass", "bowed", "koto", "steel"};
static const char* PLUCK_RECORD = "user/pf/.sounds-pluck";

static std::string naming(const std::string& engine, int i) {
    return "{\"op1f_engine\": \"" + engine + "\", \"type\": \"dsynth\", \"knobs\": [" + std::to_string(i) + ", 0, 0, 0, 0, 0, 0, 0]}";
}

// A sound of `bytes` bytes that names `engine`.
static std::string naming_sized(const std::string& engine, size_t bytes) {
    std::string head = "{\"op1f_engine\": \"" + engine + "\", \"pad\": \"", tail = "\"}";
    return head + std::string(bytes - head.size() - tail.size(), 'x') + tail;
}

static bool engine_said(const std::string& line) {
    for (const auto& l : engine_lines)
        if (l == line) return true;
    return false;
}

static bool line_held(const std::vector<std::string>& lines, const std::string& stem, const std::string& bytes) {
    return std::find(lines.begin(), lines.end(), record_line(stem, bytes)) != lines.end();
}

static bool no_line(const std::vector<std::string>& lines, const std::string& stem) {
    for (const auto& l : lines)
        if (l.size() > stem.size() + 1 && l.compare(l.size() - stem.size() - 2, stem.size() + 2, " " + stem + "\n") == 0) return false;
    return true;
}

static void the_first_record() {
    set_sound(0, "pluck one", "{\"type\": \"dsynth\", \"knobs\": [1, 1, 1, 1, 1, 1, 1, 1]}");
    set_sound(1, "pluck two", "{\"op1f_engine\": \"pluck\", \"type\": \"dsynth\", \"knobs\": [2, 2, 2, 2, 2, 2, 2, 2]}");
    const std::string one = elder_text("pluck", pack_texts[0]), two = pack_texts[1];
    std::string want_six = "3 1\n" + record_line("pluck one", one) + record_line("pluck two", two);
    for (int i = 0; i < 4; ++i) want_six += record_line(PLUCK_V1[i], naming("pluck", i));
    const char* SAID_SIX = "engine: 'pluck' recorded 6 sound(s) the base wrote into synth_presets/pluck, 4 of them found there naming it";

    // The owner's unit: pluck's first version's four sounds in its folder, the store at that version, no record. The
    // pack's version 3 writes its two sounds; its first record takes the four, and the folder is left out once it is off.
    now_case = "pluck's first version's sounds, no record";
    fresh_disk();
    put_file(STORE, "2 1 pluck\n");
    for (int i = 0; i < 4; ++i) put_file(sound_path_of("pluck", PLUCK_V1[i]), naming("pluck", i));
    engines_start("pluck", 3, 2, 1);
    engine_lines.clear();
    base_writes = writes_opened = dir_opens = 0;
    frames(60);
    {
        std::string first;
        check("adopt: with no record, the folder's sounds that name the engine get lines",
              disk[STORE] == "3 1 pluck\n" && disk[sound_path_of("pluck", "pluck one")] == one && disk[sound_path_of("pluck", "pluck two")] == two &&
                  writes_opened == 2 && base_writes == 2 && dir_opens == 1 && lines_of(disk[PLUCK_RECORD], &first) == lines_of(want_six, 0) && first == "3 1\n",
              shown(disk[PLUCK_RECORD]));
        check("record: line 26 with the sounds found naming the engine, as before without them", engine_said(SAID_SIX));
        engines_start("pluck", 3, 2, 0);
        hidden_start();
        Walk w = walk_synth();
        check("adopt: the folder then left out once the engine is not registered", !has(w.listed, "pluck") && w.raised == 6 && w.closed);
    }

    // Files that are not taken, beside two that are taken at the edges: one byte under the room, a name of 23 characters.
    now_case = "files that are not taken";
    fresh_disk();
    put_file(STORE, "3 1 pluck\n");
    put_file(sound_path_of("pluck", "pluck one"), one);
    put_file(sound_path_of("pluck", "pluck two"), two);
    const std::string edge = naming_sized("pluck", (size_t)SOUND_ROOM - 1), long23 = "abcdefghijklmnopqrstuvw";
    put_file(sound_path_of("pluck", "plain"), "{\"type\": \"dsynth\", \"knobs\": [0, 0, 0, 0, 0, 0, 0, 0]}");
    put_file(sound_path_of("pluck", "spaced"), "{\"op1f_engine\" : \"pluck\", \"type\": \"dsynth\"}");
    put_file(sound_path_of("pluck", "other"), naming("bows", 1));
    put_file(sound_path_of("pluck", "longer"), naming("pluck2", 1));
    put_file(sound_path_of("pluck", "big"), naming_sized("pluck", (size_t)SOUND_ROOM));
    put_file(sound_path_of("pluck", "edge"), edge);
    put_file(sound_path_of("pluck", "empty"), "");
    put_file(sound_path_of("pluck", "Upper"), naming("pluck", 1));
    put_file(sound_path_of("pluck", "dot.name"), naming("pluck", 1));
    put_file(sound_path_of("pluck", long23.c_str()), naming("pluck", 23));
    put_file(sound_path_of("pluck", "abcdefghijklmnopqrstuvwx"), naming("pluck", 24));
    put_file("user/synth_presets/pluck/.hidden.json", naming("pluck", 1));
    put_file("user/synth_presets/pluck/loud.JSON", naming("pluck", 1));
    put_file("user/synth_presets/pluck/notes.txt", naming("pluck", 1));
    engines_start("pluck", 3, 2, 1);
    engine_lines.clear();
    frames(60);
    {
        std::string first;
        std::vector<std::string> lines = lines_of(disk[PLUCK_RECORD], &first);
        bool four = first == "3 1\n" && lines.size() == 4 && line_held(lines, "pluck one", one) && line_held(lines, "pluck two", two);
        std::string r = shown(disk[PLUCK_RECORD]);
        check("adopt: none for a file without the member", four && no_line(lines, "plain") && no_line(lines, "spaced"), r);
        check("adopt: none for a file naming another engine", four && no_line(lines, "other") && no_line(lines, "longer"), r);
        check("adopt: none for a file too big or empty, one byte under the room taken",
              four && no_line(lines, "big") && no_line(lines, "empty") && line_held(lines, "edge", edge), r);
        check("adopt: none for a name not plain, too long or not ending in .json, 23 characters taken",
              four && no_line(lines, "Upper") && no_line(lines, "dot.name") && no_line(lines, "abcdefghijklmnopqrstuvwx") && no_line(lines, ".hidden") &&
                  no_line(lines, "loud") && no_line(lines, "notes") && line_held(lines, long23, naming("pluck", 23)),
              r);
        check("record: line 26 with the sounds found naming the engine, as before without them",
              engine_said("engine: 'pluck' recorded 4 sound(s) the base wrote into synth_presets/pluck, 2 of them found there naming it"));
    }

    // A record of this form that reads whole: none taken, at the same version or at a version bump.
    const std::string pack_lines = record_line("pluck one", one) + record_line("pluck two", two);
    now_case = "a whole record at the same version";
    fresh_disk();
    put_file(STORE, "3 1 pluck\n");
    put_file(sound_path_of("pluck", "pluck one"), one);
    put_file(sound_path_of("pluck", "pluck two"), two);
    for (int i = 0; i < 4; ++i) put_file(sound_path_of("pluck", PLUCK_V1[i]), naming("pluck", i));
    put_file(PLUCK_RECORD, "3 1\n" + pack_lines);
    engines_start("pluck", 3, 2, 1);
    base_writes = dir_opens = 0;
    frames(20);
    check("adopt: none with a whole record of this form at the same version",
          disk[PLUCK_RECORD] == "3 1\n" + pack_lines && base_writes == 0 && dir_opens == 0 && settled[0] == 1);
    now_case = "a whole record at a version bump";
    put_file(PLUCK_RECORD, "2 1\n" + pack_lines);
    engines_start("pluck", 3, 2, 1);
    engine_lines.clear();
    base_writes = dir_opens = 0;
    frames(20);
    {
        std::string first;
        bool said_longer = false;
        for (const auto& l : engine_lines)
            if (l.find("naming it") != std::string::npos) said_longer = true;
        check("adopt: none at a version bump of a whole record",
              lines_of(disk[PLUCK_RECORD], &first) == lines_of("3 1\n" + pack_lines, 0) && first == "3 1\n" && base_writes == 1 && dir_opens == 0,
              shown(disk[PLUCK_RECORD]));
        check("record: line 26 with the sounds found naming the engine, as before without them",
              engine_said("engine: 'pluck' recorded 2 sound(s) the base wrote into synth_presets/pluck") && !said_longer);
    }

    // A record of the elder form (the version alone, an unreleased test build's): the folder listed while the pack is off;
    // with the pack on, the record made again as the folder's first, and the folder left out once the pack is off.
    now_case = "an elder-form record";
    put_file(PLUCK_RECORD, "3\n" + pack_lines);
    engines_start("pluck", 3, 2, 0);
    hidden_start();
    hidden_lines.clear();
    Walk w = walk_synth();
    hidden_unit::op1f_hidden_frame();
    check("adopt: an elder-form record keeps the folder listed, no record, until it is made again",
          has(w.listed, "pluck") && w.raised == 0 && w.counted == 6 && hidden_unit::hidden_last == 0 && hidden_lines.size() == 1 &&
              hidden_lines[0].find("pluck (no record)") != std::string::npos,
          hidden_lines.empty() ? std::string("no line") : hidden_lines[0]);
    engines_start("pluck", 3, 2, 1);
    engine_lines.clear();
    base_writes = writes_opened = dir_opens = 0;
    frames(40);
    {
        std::string first;
        bool remade = lines_of(disk[PLUCK_RECORD], &first) == lines_of(want_six, 0) && first == "3 1\n" && base_writes == 1 && writes_opened == 0 &&
                      dir_opens == 1 && engine_said(SAID_SIX);
        std::string r = shown(disk[PLUCK_RECORD]);
        engines_start("pluck", 3, 2, 0);
        hidden_start();
        w = walk_synth();
        check("adopt: an elder-form record made again, with the folder's sounds that name the engine",
              remade && !has(w.listed, "pluck") && w.raised == 6, r);
    }

    // A full record stops taking: an engine of the longest name, two sounds of the pack's and 70 that name it in its
    // folder; the listing keeps 64 names, 62 are taken, the record full, no line given up, no file read after.
    now_case = "a full record stops taking";
    const std::string longest = "pluck-fifteen-x";                                  // 15 characters, the most a name holds
    set_sound(1, "pluck two", "{\"type\": \"dsynth\", \"knobs\": [2, 2, 2, 2, 2, 2, 2, 2]}");
    fresh_disk();
    put_file(STORE, "3 1 " + longest + "\n");
    for (unsigned i = 0; i < 2; ++i) put_file(sound_path_of(longest.c_str(), pack_sounds[i].name), elder_text(longest, pack_texts[i]));
    std::vector<std::string> seventy;
    for (int i = 0; i < 70; ++i) {
        char n[8];
        snprintf(n, sizeof n, "s%02d", i);
        seventy.push_back(n);
        put_file(sound_path_of(longest.c_str(), n), naming(longest, i));
    }
    engines_start(longest.c_str(), 3, 2, 1);
    engine_lines.clear();
    opened.clear();
    frames(100);
    {
        std::string first, record_path = "user/pf/.sounds-" + longest;
        std::vector<std::string> lines = lines_of(disk[record_path], &first);
        bool full = first == "3 1\n" && lines.size() == 64 && line_held(lines, "pluck one", elder_text(longest, pack_texts[0])) &&
                    line_held(lines, "pluck two", elder_text(longest, pack_texts[1]));
        for (int i = 0; i < 62; ++i) full = full && line_held(lines, seventy[i], naming(longest, i));
        for (int i = 62; i < 70; ++i) full = full && no_line(lines, seventy[i]) && opened[sound_path_of(longest.c_str(), seventy[i].c_str())] == 0;
        check("adopt: a full record stops adopting, no line given up, no file read after", full, shown(disk[record_path]));
        std::string said = "engine: '" + longest + "' recorded 64 sound(s) the base wrote into synth_presets/" + longest + ", 62 of them found there naming it";
        printf("widest line 26: %u characters, %u with the logger's prefix of 40\n", (unsigned)said.size(), (unsigned)said.size() + 40u);
        check("record: line 26 with the sounds found naming the engine, as before without them", engine_said(said) && said.size() + 40u < 260u);
    }

    check("adopt: at most one file or folder opened a frame, each closed in its frame", most_opens_in_a_frame <= 1 && !left_open,
          std::to_string(most_opens_in_a_frame) + " in a frame");
}

// ---------------------------------------------------------------- the walk (the hidden-folders unit)

static std::string f1 = "{\"a\":1}", f2 = "{\"b\":22222}";

static void walk_disk() {
    fresh_disk();
    put_file(STORE, "3 1 foo\n2 1 bar\n1 0 baz\n5 1 live\na 1 empty\n7 1 norec\n4 1 same\n6 1 size\n");
    put_file("user/synth_presets/foo/one.json", f1);
    put_file("user/synth_presets/foo/two.json", f2);
    put_file("user/synth_presets/foo/notes.txt", "the owner's");
    put_file("user/pf/.sounds-foo", "3 1\n" + record_line("one", f1) + record_line("two", f2) + record_line("gone", "x"));
    put_file("user/synth_presets/bar/one.json", f1);
    put_file("user/synth_presets/bar/x.json", "mine");
    put_file("user/pf/.sounds-bar", "2 1\n" + record_line("one", f1));
    put_file("user/synth_presets/same/one.json", f1);
    put_file("user/pf/.sounds-same", "4 1\n" + record_line("one", "{\"a\":2}"));
    put_file("user/synth_presets/size/one.json", f1);
    put_file("user/pf/.sounds-size", "6 1\n" + record_line("one", f1 + " "));
    put_file("user/synth_presets/baz/one.json", f1);
    put_file("user/pf/.sounds-baz", "1 1\n" + record_line("one", f1));
    put_file("user/synth_presets/live/one.json", f1);
    put_file("user/pf/.sounds-live", "5 1\n" + record_line("one", f1));
    make_folder("user/synth_presets/empty");
    put_file("user/pf/.sounds-empty", "a 1\n" + record_line("one", f1));
    put_file("user/synth_presets/norec/one.json", f1);
    put_file("user/synth_presets/mine/m.json", f1);
    put_file("user/drum_presets/foo/kick.json", "{\"d\":1}");
}
// The user's synth sounds the walk counts itself with foo and empty left out: bar 2, same, size, baz, live, norec, mine.
static const unsigned LISTED_SOUNDS = 8, LEFT_OUT_SOUNDS = 2;

static void the_walk() {
    now_case = "the walk";
    walk_disk();
    hidden_start();
    engines_named(0, {"live"});
    hidden_lines.clear();
    opened.clear();
    Walk w = walk_synth();
    check("walk: nothing left out before op1f_engines_known()",
          has(w.listed, "foo") && has(w.listed, "empty") && w.listed.size() == 9 && w.raised == 0 && w.opens == 0 && hidden_unit::candidates_read == 0 &&
              synth_word == FACTORY_SOUNDS + LISTED_SOUNDS + LEFT_OUT_SOUNDS);
    hidden_unit::op1f_hidden_frame();
    check("line: none before the engines are known", hidden_lines.empty());

    engines_named(1, {"live"});
    opened.clear();
    w = walk_synth();
    check("walk: left out when every sound file is in the record as written", !has(w.listed, "foo"));
    check("walk: kept for a file not in the record", has(w.listed, "bar"));
    check("walk: kept for a file of the same size and other bytes", has(w.listed, "same"));
    check("walk: kept for a file of another size", has(w.listed, "size"));
    check("walk: kept with no record", has(w.listed, "norec"));
    check("walk: kept for a store line with MADE 0, its record never read", has(w.listed, "baz") && opened["user/pf/.sounds-baz"] == 0);
    check("walk: kept for an engine registered, its record never read", has(w.listed, "live") && opened["user/pf/.sounds-live"] == 0);
    check("walk: a folder of the owner's listed", has(w.listed, "mine"));
    check("walk: an empty folder left out", !has(w.listed, "empty") && w.listed.size() == 7);
    check("walk: the counter raised at the end of the user's pass by the sounds left out",
          w.raised == LEFT_OUT_SOUNDS && w.counted == LISTED_SOUNDS && synth_word == FACTORY_SOUNDS + LISTED_SOUNDS + LEFT_OUT_SOUNDS &&
              hidden_unit::hidden_last == LEFT_OUT_SOUNDS);
    check("walk: the factory's pass untouched",
          factory_walk.listed == std::vector<std::string>({"bows", "keys"}) && factory_walk.raised == 0 && factory_walk.opens == 0 &&
              factory_walk.counted == FACTORY_SOUNDS);
    check("walk: each top entry held while its folder is listed", w.entry_held && factory_walk.entry_held);
    user_count = 40;
    check("walk: the disk mode's count less the sounds left out", hidden_unit::op1f_hidden_disk_count() == 40 - (int)LEFT_OUT_SOUNDS);
    user_count = 1;
    int count_at_one = hidden_unit::op1f_hidden_disk_count();
    user_count = 0;
    int count_at_zero = hidden_unit::op1f_hidden_disk_count();
    user_count = 40;
    check("walk: the disk mode's count never below 0, the firmware's 0 as it is", count_at_one == 0 && count_at_zero == 0);
    check("walk: every folder and file closed", w.closed && factory_walk.closed);

    // The drum's passes, the factory's and the user's, with a folder of a candidate's name: as they were.
    unsigned synth_before = synth_word, opens_before = opened["user/pf/.engines"];
    drum_word = 0;
    Walk d0 = walk_pass("user/drum_presets", DRUM_COUNTER_WORD, 1);
    Walk d1 = walk_pass("user/drum_presets", DRUM_COUNTER_WORD, 0);
    check("walk: the drum's passes untouched",
          has(d0.listed, "foo") && has(d1.listed, "foo") && d0.opens == 0 && d1.opens == 0 && d0.raised == 0 && d1.raised == 0 && drum_word == 2 &&
              synth_word == synth_before && opened["user/pf/.engines"] == opens_before && hidden_unit::hidden_last == LEFT_OUT_SOUNDS);

    // The line: one for the walk whose result changed; none for a walk with the same result.
    hidden_unit::op1f_hidden_frame();
    hidden_unit::op1f_hidden_frame();
    {
        const std::string l = hidden_lines.empty() ? std::string() : hidden_lines[0];
        check("line: one for a walk whose result changed, said once",
              hidden_lines.size() == 1 && l.find("hidden: 2 folder(s)") == 0 && l.find("their 2 sound(s) still counted") != std::string::npos &&
                  l.find("foo (2)") != std::string::npos && l.find("empty (0)") != std::string::npos &&
                  l.find("bar (holds x.json, not the base's)") != std::string::npos && l.find("norec (no record)") != std::string::npos &&
                  l.find(" (+2 more)") != std::string::npos &&                     // same and size: told by their count, the line full
                  l.find("baz") == std::string::npos && l.find("live") == std::string::npos && l.find("mine") == std::string::npos,
              l);
    }
    for (int i = 0; i < 3; ++i) {
        w = walk_synth();
        hidden_unit::op1f_hidden_frame();
    }
    check("line: none for a walk with the same result", hidden_lines.size() == 1 && !has(w.listed, "foo"),
          hidden_lines.size() > 1 ? hidden_lines.back() : std::string());

    // The store is read once a start: a line taken out of it now changes nothing before the next start.
    std::string store = disk[STORE];
    disk[STORE] = "2 1 bar\n";
    w = walk_synth();
    check("walk: the store read once a start", opened["user/pf/.engines"] == 1 && !has(w.listed, "foo") && w.raised == LEFT_OUT_SOUNDS);
    disk[STORE] = store;

    // A sound changed: one line, by the file's name.
    put_file("user/synth_presets/foo/two.json", "{\"b\":22223}");
    w = walk_synth();
    hidden_unit::op1f_hidden_frame();
    check("line: one when a walk's result changes", has(w.listed, "foo") && hidden_lines.size() == 2 && hidden_lines[1].find("foo (two.json changed)") != std::string::npos,
          hidden_lines.back());
    put_file("user/synth_presets/foo/two.json", f2);

    // A frame while a walk is under way says nothing; the walk's line comes at the first frame after it.
    {
        void* a = host_dir_open("user/synth_presets");
        synth_word = 0;
        void* first = hidden_unit::op1f_hidden_next(a, SYNTH_COUNTER_WORD, 0);
        hidden_unit::op1f_hidden_frame();
        size_t during = hidden_lines.size();
        while (hidden_unit::op1f_hidden_next(a, SYNTH_COUNTER_WORD, 0) != 0) {}
        host_dir_close(a);
        hidden_unit::op1f_hidden_frame();
        check("line: a frame during a walk says nothing, the next after it says the walk's", first != 0 && during == 2 && hidden_lines.size() == 3);
    }

    // A second walk that meets one under way leaves nothing out; the first goes on as its own.
    {
        void* a = host_dir_open("user/synth_presets");
        synth_word = 0;
        void* first = hidden_unit::op1f_hidden_next(a, SYNTH_COUNTER_WORD, 0);
        std::vector<std::string> aseen;
        if (first) aseen.push_back((const char*)first + ENTRY_NAME_AT);
        Walk b = walk_pass("user/synth_presets", SYNTH_COUNTER_WORD, 0);
        for (void* e; (e = hidden_unit::op1f_hidden_next(a, SYNTH_COUNTER_WORD, 0)) != 0;) aseen.push_back((const char*)e + ENTRY_NAME_AT);
        unsigned raised_by_a = synth_word - b.counted;
        host_dir_close(a);
        check("walk: a second walk meeting one under way leaves nothing out",
              has(b.listed, "foo") && has(b.listed, "empty") && b.raised == 0 && !has(aseen, "foo") && !has(aseen, "empty") &&
                  raised_by_a == LEFT_OUT_SOUNDS && hidden_unit::walking == 0 && listings_open == 0 && files_open.empty());
    }

    // A record that does not read whole keeps its folder.
    {
        std::string good = disk["user/pf/.sounds-foo"];
        std::vector<std::pair<std::string, std::string>> bad = {
            {"its last line unended", good.substr(0, good.size() - 1)},
            {"a version that does not read", "3x 1\n" + good.substr(4)},
            {"the version alone, an unreleased build's", "3\n" + good.substr(4)},
            {"another form", "3 2\n" + good.substr(4)},
            {"a CRC in upper case", "3 1\n" + record_line("one", f1) + "11 ABCDEF01 two\n"},
            {"65 lines", ""},
        };
        for (int i = 0; i < 65; ++i) bad.back().second += record_line("s" + std::to_string(i), "x");
        bad.back().second = "3 1\n" + bad.back().second;
        std::string which;
        for (const auto& b : bad) {
            disk["user/pf/.sounds-foo"] = b.second;
            if (!has(walk_synth().listed, "foo")) which += b.first + "; ";
        }
        std::string sixty_four = "3 1\n" + record_line("one", f1) + record_line("two", f2);
        for (int i = 0; i < 62; ++i) sixty_four += record_line("s" + std::to_string(i), "x");
        disk["user/pf/.sounds-foo"] = sixty_four;
        bool whole_out = !has(walk_synth().listed, "foo");
        disk["user/pf/.sounds-foo"] = good;
        check("walk: a record that does not read whole keeps its folder, 64 lines read whole", which.empty() && whole_out, which);
    }
    check("walk: every folder and file closed", listings_open == 0 && files_open.empty());
}

// A start whose store names no candidate (a line with MADE 0, an engine registered): the walk that read the store goes
// on to its end, so that no walk stays this unit's for the rest of the start; the walks after it leave nothing out.
static void the_walk_with_no_candidate() {
    now_case = "a store with no candidate";
    walk_disk();
    put_file(STORE, "1 0 baz\n5 1 live\n");
    hidden_start();
    engines_named(1, {"live"});
    hidden_lines.clear();
    opened.clear();
    user_count = 40;
    Walk first = walk_synth();
    bool first_ended = hidden_unit::walking == 0 && hidden_unit::result_walks == 2u && hidden_unit::candidates_read == 1 && hidden_unit::candidate_count == 0;
    hidden_unit::op1f_hidden_frame();
    Walk next = walk_synth();
    hidden_unit::op1f_hidden_frame();
    check("walk: a store with no candidate: the walk that read it ends, the next begins and ends, nothing stuck",
          first_ended && first.listed.size() == 9 && next.listed.size() == 9 && first.raised == 0 && next.raised == 0 &&
              synth_word == FACTORY_SOUNDS + LISTED_SOUNDS + LEFT_OUT_SOUNDS && hidden_unit::walking == 0 && (hidden_unit::result_walks & 1u) == 0 &&
              hidden_unit::hidden_last == 0 && hidden_unit::op1f_hidden_disk_count() == 40 && hidden_lines.empty() && opened[STORE] == 1 &&
              first.closed && next.closed,
          "walking " + std::to_string(hidden_unit::walking != 0) + ", walks " + std::to_string(hidden_unit::result_walks));
}

// ---------------------------------------------------------------- the widest line

static void the_widest_line() {
    now_case = "the widest line";
    fresh_disk();
    hidden_start();
    engines_named(1, {});
    hidden_lines.clear();
    std::string store;
    for (int i = 0; i < 70; ++i) {
        char n[32];
        snprintf(n, sizeof n, "engine-%08d", i);                                   // 15 characters, the most a name holds
        store += std::string("ffffffff 1 ") + n + "\n";
        std::string folder = std::string("user/synth_presets/") + n;
        if (i % 2) {
            put_file(folder + "/a-very-long-sound-name-of-the-owners.json", "x");
        } else {
            std::string rec = "ffffffff 1\n";
            for (int k = 0; k < 64; ++k) {
                std::string s = "sound-number-" + std::to_string(k);
                put_file(folder + "/" + s + ".json", "x");
                rec += record_line(s, "x");
            }
            put_file(std::string("user/pf/.sounds-") + n, rec);
        }
    }
    put_file(STORE, store);
    Walk w = walk_synth();
    hidden_unit::op1f_hidden_frame();
    for (int i = 0; i < 70; i += 2) {                                               // every folder kept now, for a sound of the owner's
        char n[32];
        snprintf(n, sizeof n, "engine-%08d", i);
        put_file(std::string("user/synth_presets/") + n + "/zz-another-long-name-of-the-owners.json", "y");
    }
    walk_synth();
    hidden_unit::op1f_hidden_frame();
    size_t widest = 0;
    for (const auto& l : hidden_lines)
        if (l.size() > widest) widest = l.size();
    printf("widest line: %u characters, %u with the logger's prefix of 40\n", (unsigned)widest, (unsigned)widest + 40u);
    check("line: the widest under 260 with the logger's prefix",
          hidden_unit::candidate_count == 64 && hidden_unit::hidden_last == 0 && w.raised == 32u * 64u && hidden_lines.size() == 2 && widest + 40u < 260u &&
              hidden_lines[0].find(" more)") != std::string::npos && hidden_lines[1].find(" more)") != std::string::npos);
    check("walk: every folder and file closed", listings_open == 0 && files_open.empty());
}

// ---------------------------------------------------------------- base 86 (#307): a folder the base did not make

static void three_sounds() {
    set_sound(0, "soft pad", "{\"type\": \"dsynth\", \"knobs\": [1, 2, 3, 4, 5, 6, 7, 8]}");
    set_sound(1, "with-member", "{\"op1f_engine\": \"bows\", \"type\": \"dsynth\", \"knobs\": [8, 7, 6, 5, 4, 3, 2, 1]}");
    set_sound(2, "spaced_one", "{\"type\": \"dsynth\", \"knobs\": [0, 0, 0, 0, 32767, 32767, 32767, 32767]}");
}
static bool there(const char* sound) { return disk.count(sound_path_of("bows", sound)) != 0; }
static bool all_there() { return there("soft pad") && there("with-member") && there("spaced_one"); }
static bool engine_said_part(const std::string& part) {
    for (const auto& l : engine_lines)
        if (l.find(part) != std::string::npos) return true;
    return false;
}

// The folder there before the base first lists the engine: empty, it is the base's; with a file in it, it gets the
// sounds it is missing, nothing written over, and stays unmarked, so it is listed once the pack is off.
static void a_folder_there_before() {
    three_sounds();
    now_case = "an empty folder there before";
    fresh_disk();
    make_folder("user/synth_presets/bows");
    engines_start("bows", 0x2a, 3, 1);
    engine_lines.clear();
    synth_word = 0;                                     // the firmware's count not to be had yet
    dir_opens = writes_opened = base_writes = 0;
    frames(50);
    check("empty folder: not listed while the unit's count is not to be had", dir_opens == 0 && writes_opened == 0 && base_writes == 0,
          std::to_string(dir_opens) + " listings");
    synth_word = 612;
    frames(1);
    frames(1);                                          // the engine's turn: its room weighed, the folder looked at
    check("empty folder: listed once, in the frame that gives the room", dir_opens == 1 && room[0] == (u32)ROOM_GIVEN && writes_opened == 0);
    frames(40);
    check("empty folder: it counts as the base's and gets every sound", all_there() && disk[STORE] == "2a 1 bows\n" && disk.count(RECORD) == 1, shown(disk[STORE]));
    engines_start("bows", 0x2a, 3, 0);
    hidden_start();
    Walk w = walk_synth();
    check("empty folder: left out of the list once the pack is off, as one the base made", !has(w.listed, "bows") && w.raised == 3);

    now_case = "an empty folder there before, no room";
    fresh_disk();
    make_folder("user/synth_presets/bows");
    may_add = 0;
    engines_start("bows", 0x2a, 3, 1);
    base_writes = writes_opened = 0;
    frames(50);
    check("empty folder: with no room nothing is written and it stays unmarked", base_writes == 0 && writes_opened == 0 && !disk.count(STORE) && settled[0] == 1);
    may_add = 1;

    now_case = "a folder there before, with files";
    fresh_disk();
    put_file("user/synth_presets/bows/mine.json", "{}");
    put_file(sound_path_of("bows", "soft pad"), "old");
    engines_start("bows", 0x2a, 3, 1);
    engine_lines.clear();
    dir_opens = 0;
    frames(60);
    check("not made: a folder the base did not make gets the missing sounds", there("with-member") && there("spaced_one"));
    check("not made: what is there is never written over", disk[sound_path_of("bows", "soft pad")] == "old" && disk["user/synth_presets/bows/mine.json"] == "{}");
    check("not made: the room weighed for the missing sounds alone", engine_said_part("engine: 'bows' writes its 2 sound(s): ") && room_taken == 2);
    check("not made: listed once, the version kept, no mark and no record", dir_opens == 1 && disk[STORE] == "2a 0 bows\n" && !disk.count(RECORD), shown(disk[STORE]));
    engines_start("bows", 0x2a, 3, 0);
    hidden_start();
    w = walk_synth();
    check("not made: never left out of the list", has(w.listed, "bows") && w.raised == 0 && w.counted == 4);
}

// A sound the owner deletes is not written again at a start of the same version, whoever made the folder; once at the
// next version. The same after the store lost the engine's line: once, then no more.
static void a_deleted_sound() {
    three_sounds();
    for (int made = 1; made >= 0; --made) {
        now_case = made ? "a sound deleted from the base's folder" : "a sound deleted from a folder the base did not make";
        const char* stays = made ? "deleted: gone for good at the next starts, a folder the base made" : "deleted: gone for good at the next starts, a folder it did not make";
        const char* once = made ? "deleted: back once with a new version, a folder the base made" : "deleted: back once with a new version, a folder it did not make";
        fresh_disk();
        if (!made) put_file("user/synth_presets/bows/mine.json", "{}");
        engines_start("bows", 0x2a, 3, 1);
        frames(60);
        bool first = all_there();
        disk.erase(sound_path_of("bows", "with-member"));
        for (int start = 0; start < 2; ++start) {
            engines_start("bows", 0x2a, 3, 1);
            writes_opened = 0;
            frames(60);
            check(stays, first && !there("with-member") && writes_opened == 0 && settled[0] == 1);
        }
        engines_start("bows", 0x2b, 3, 1);
        frames(60);
        bool back = all_there() && disk[STORE] == (made ? "2b 1 bows\n" : "2b 0 bows\n");
        disk.erase(sound_path_of("bows", "with-member"));
        engines_start("bows", 0x2b, 3, 1);
        frames(60);
        check(once, back && !there("with-member"), shown(disk[STORE]));
    }

    now_case = "the engine's own line does not read";
    fresh_disk();
    put_file(STORE, "2a 1 bo%ws\n3 1 pluck\n");
    put_file(sound_path_of("bows", "soft pad"), elder_text("bows", pack_texts[0]));
    engines_start("bows", 0x2a, 3, 1);
    frames(60);
    bool written = all_there() && disk[STORE] == "3 1 pluck\n2a 0 bows\n";
    disk.erase(sound_path_of("bows", "with-member"));
    engines_start("bows", 0x2a, 3, 1);
    engine_lines.clear();
    frames(60);
    check("deleted: back once when the engine's line did not read, then gone for good", written && !there("with-member") && !engine_said_part("cannot read"),
          shown(disk[STORE]));
}

// ---------------------------------------------------------------- base 86 (#307): a line of the store that does not read

// The store with `bad` between good lines, read by both units: every good line counts, the bad ones are passed over and
// told once, and the store written next holds the good lines alone.
static void a_bad_line() {
    three_sounds();
    std::vector<std::pair<std::string, std::string>> bad = {
        {"no name", "2a 1 \n"},
        {"a sign that is no name", "2a 1 li%lith\n"},
        {"a capital", "2a 1 Lilith\n"},
        {"a name of 16 characters", "2a 1 abcdefghijklmnop\n"},
        {"a line past the walk's buffer", "2a 1 " + std::string(60, 'x') + "\n"},
        {"a line longer than a piece of either", "2a 1 " + std::string(9000, 'x') + "\n"},
        {"nine digits", "123456789 1 lilith\n"},
        {"no version", " 1 lilith\n"},
        {"another mark", "2a 7 lilith\n"},
        {"cut to its version", "2a\n"},
        {"cut after its mark", "2a 1\n"},
        {"an empty line", "\n"},
        {"a line's end of another system", "2a 1 lilith\r\n"},
        {"a zero inside the name", std::string("2a 1 li\0ith\n", 12)},
        {"a block of zeros", std::string(512, '\0') + "\n"},
        {"bytes above 127", "\xff\xfe\x80 1 lilith\n"},
        {"two of them", "??\n2a 1 li%lith\n"},
    };
    std::string many;
    for (int i = 0; i < 300; ++i) many += "no line of the base's " + std::to_string(i) + "\n";
    bad.push_back({"three hundred of them", many});
    std::string base_wrong, walk_wrong, written_wrong, told_wrong;
    for (const auto& b : bad) {
        now_case = b.first.c_str();
        unsigned count = (unsigned)std::count(b.second.begin(), b.second.end(), '\n');
        std::string told = "user/pf/.engines holds " + std::to_string(count) + " line(s)";
        fresh_disk();
        put_file(STORE, "1 0 mine\n" + b.second + "2a 1 bows\n3 1 pluck\n");
        put_file(sound_path_of("bows", "soft pad"), elder_text("bows", pack_texts[0]));   // the two others deleted by the owner
        put_file(RECORD, "2a 1\n" + record_line("soft pad", elder_text("bows", pack_texts[0])));
        engine_lines.clear();
        engines_start("bows", 0x2a, 3, 1);
        writes_opened = base_writes = 0;
        frames(60);
        if (kept_count != 3 || writes_opened != 0 || base_writes != 0 || there("with-member")) base_wrong += b.first + "; ";
        unsigned lines = 0;
        for (const auto& l : engine_lines) lines += l.find(told) != std::string::npos && l.size() + 40u < 260u;
        // the walk at the start with the pack off: the line after the bad one names the folder it leaves out
        engines_start("bows", 0x2a, 3, 0);
        hidden_start();
        hidden_lines.clear();
        Walk w = walk_synth();
        hidden_unit::op1f_hidden_frame();
        hidden_unit::op1f_hidden_frame();
        if (has(w.listed, "bows") || w.raised != 1 || hidden_unit::candidate_count != 2 || !w.closed) walk_wrong += b.first + "; ";
        unsigned walk_lines = 0;
        for (const auto& l : hidden_lines) walk_lines += l.find(told) != std::string::npos && l.size() + 40u < 260u;
        if (lines != 1 || walk_lines != 1) told_wrong += b.first + "; ";
        // the next version's write of the store
        engines_start("bows", 0x2b, 3, 1);
        frames(60);
        if (!all_there() || disk[STORE] != "1 0 mine\n2b 1 bows\n3 1 pluck\n") written_wrong += b.first + ": " + shown(disk[STORE]) + "; ";
    }
    check("bad line: the base reads on, the engine after it keeps its line", base_wrong.empty(), base_wrong);
    check("bad line: the walk reads on, the folder after it is left out", walk_wrong.empty(), walk_wrong);
    check("bad line: the store written next holds every good line", written_wrong.empty(), written_wrong);
    check("bad line: each unit tells the lines passed over once, under 260 with the logger's prefix", told_wrong.empty(), told_wrong);

    now_case = "a last line cut short";
    fresh_disk();
    put_file(STORE, "2a 1 bows\n3 1 plu");
    engine_lines.clear();
    engines_start("bows", 0x2a, 3, 1);
    bool one = kept_count == 1 && same_text(kept[0].name, "bows", NAME) && engine_said_part("holds 1 line(s)");
    engines_named(1, {});
    hidden_start();
    walk_synth();
    check("bad line: a last line with no newline is not trusted, those before it count", one && hidden_unit::candidate_count == 1 && hidden_unit::store_passed == 1);

    // More good lines than the store holds (and more bytes than the elder walk read): the registered engine's is kept.
    now_case = "more lines than the store holds";
    fresh_disk();
    std::string full;
    for (int i = 0; i < 400; ++i) {
        char l[64];
        snprintf(l, sizeof l, "abcdef%02x 0 other-%08d\n", i & 255, i);
        full += l;
    }
    put_file(STORE, full + "2a 1 bows\n");
    put_file(sound_path_of("bows", "soft pad"), elder_text("bows", pack_texts[0]));
    put_file(RECORD, "2a 1\n" + record_line("soft pad", elder_text("bows", pack_texts[0])));
    engine_lines.clear();
    engines_start("bows", 0x2a, 3, 1);
    writes_opened = 0;
    frames(60);
    bool kept_it = kept_count == (u32)STORE_LINES && writes_opened == 0 && !there("with-member") && settled[0] == 1 && !engine_said_part("cannot read");
    engines_start("bows", 0x2b, 3, 1);
    frames(60);
    check("bad line: with more lines than the store holds, the registered engine's is kept",
          kept_it && (unsigned)std::count(disk[STORE].begin(), disk[STORE].end(), '\n') == (unsigned)STORE_LINES && disk[STORE].find("\n2b 1 bows\n") != std::string::npos);
    put_file(STORE, full + "2b 1 bows\n");
    engines_start("bows", 0x2b, 3, 0);
    hidden_start();
    Walk w = walk_synth();
    check("bad line: with more lines than the store holds, the walk reads the last", !has(w.listed, "bows") && w.raised == 3 && hidden_unit::store_passed == 0);

    // A file far past the most either reads: its first lines count, the reading ends.
    now_case = "a store past the most read";
    fresh_disk();
    put_file(STORE, "2a 1 bows\n" + std::string((size_t)OP1F_STORE_READ_MOST, 'x') + "\n3 1 pluck\n");
    opened.clear();
    engines_start("bows", 0x2a, 3, 1);
    bool bounded = kept_count == 1 && files_open.empty();
    engines_named(1, {});
    hidden_start();
    walk_synth();
    check("bad line: a store past the most read ends there, its first lines count", bounded && hidden_unit::candidate_count == 1 && hidden_unit::store_passed == 1);
    check("bad line: at most one file opened a frame, every one closed", most_opens_in_a_frame <= 1 && !left_open && listings_open == 0 && files_open.empty());
}

// ---------------------------------------------------------------- base 86 (#307): a store that cannot be written

// Three engines at one start: 'new' with no folder, 'mine' whose folder the owner made, 'bows' whose folder the base
// made at an earlier version. The writes of the store alone fail: `lands` of them land first, then `fails` do not.
static void three_engines(int lands, int fails) {
    static const char* const NAMES[3] = {"new", "mine", "bows"};
    for (unsigned i = 0; i < 3; ++i) set_sound(i, i == 0 ? "one" : i == 1 ? "two" : "three", "{\"type\": \"dsynth\", \"knobs\": [1, 2, 3, 4, 5, 6, 7, 8]}");
    engines_start("new", 0x2a, 3, 1);
    for (u32 k = 1; k < 3u; ++k) {
        memcpy(&engines[k], &engines[0], sizeof engines[0]);
        memset(engines[k].name, 0, sizeof engines[k].name);
        strncpy(engines[k].name, NAMES[k], sizeof engines[k].name - 1);
        engines[k].number = k;
    }
    op1f_engines_registered = 3;
    engine_lines.clear();
    refused_path = STORE;
    path_lands = lands;
    path_failures = fails;
    path_tries = 0;
}
static void three_engines_disk() {
    fresh_disk();
    put_file(STORE, "29 1 bows\n");
    put_file(sound_path_of("bows", "one"), elder_text("bows", "{\"type\": \"dsynth\", \"knobs\": [1, 2, 3, 4, 5, 6, 7, 8]}"));
    put_file("user/synth_presets/mine/owners.json", "{}");
}
static unsigned sounds_of(const char* engine) {
    unsigned n = 0;
    for (const char* s : {"one", "two", "three"}) n += disk.count(sound_path_of(engine, s)) != 0;
    return n;
}
static unsigned lines_with(const char* part) {
    unsigned n = 0;
    for (const auto& l : engine_lines) n += l.find(part) != std::string::npos && l.size() + 40u < 260u;
    return n;
}

static void a_store_that_fails() {
    const char* SAID = "user/pf/.engines could not be written (-6)";
    now_case = "a store that never lands";
    three_engines_disk();
    three_engines(0, 1 << 30);
    frames(300);
    check("store fails: tried three times in a start, told once", path_tries == 3 && lines_with(SAID) == 1, std::to_string(path_tries) + " tries");
    check("store fails: the sounds of the engine whose folder the base made go on, its record too",
          sounds_of("bows") == 3 && disk[RECORD].compare(0, 5, "2a 1\n") == 0 && disk[STORE] == "29 1 bows\n");
    check("store fails: no folder made or written into without its line, the room given back",
          sounds_of("new") == 0 && !folders.count("user/synth_presets/new") && sounds_of("mine") == 0 && room_taken == 2,
          std::to_string(room_taken) + " taken");
    disk.erase(sound_path_of("bows", "two"));
    three_engines(0, 1 << 30);
    frames(300);
    check("store fails: a deleted sound stays gone at the next start, the store failing still", !disk.count(sound_path_of("bows", "two")) && path_tries == 3);

    now_case = "the store lands at the start after";
    three_engines(0, 0);
    frames(300);
    std::vector<std::string> lines = lines_of(disk[STORE], 0);
    lines.push_back(disk[STORE].substr(0, disk[STORE].find('\n') + 1));
    std::sort(lines.begin(), lines.end());
    check("store fails: at the next start that lands every line is right and the others get their sounds",
          lines == std::vector<std::string>({"2a 0 mine\n", "2a 1 bows\n", "2a 1 new\n"}) && sounds_of("new") == 3 && sounds_of("mine") == 3 &&
              !disk.count(sound_path_of("bows", "two")) && lines_with(SAID) == 0,
          shown(disk[STORE]));

    now_case = "a store that fails twice";
    three_engines_disk();
    three_engines(0, 2);
    frames(300);
    check("store fails: twice, then it lands: all as with no failure, nothing told",
          sounds_of("new") == 3 && sounds_of("mine") == 3 && sounds_of("bows") == 3 && lines_with(SAID) == 0 && path_failures == 0 &&
              lines_of(disk[STORE], 0).size() == 2 && disk[STORE].find("2a 1 new\n") != std::string::npos &&
              disk[STORE].find("2a 0 mine\n") != std::string::npos && disk[STORE].find("2a 1 bows\n") != std::string::npos,
          shown(disk[STORE]));

    // The marks land, the versions do not: no mark is lost, and what the owner deletes comes back once at the most.
    now_case = "a store that lands, then fails";
    three_engines_disk();
    three_engines(2, 1 << 30);
    frames(300);
    bool marked = disk[STORE].find("0 1 new\n") != std::string::npos && disk[STORE].find("0 0 mine\n") != std::string::npos;
    disk.erase(sound_path_of("new", "two"));
    disk.erase(sound_path_of("mine", "two"));
    three_engines(0, 0);
    frames(300);
    disk.erase(sound_path_of("mine", "two"));
    three_engines(0, 0);
    frames(300);
    check("store fails: after the marks landed, none is lost and a deleted sound comes back once at the most",
          marked && !disk.count(sound_path_of("new", "two")) && !disk.count(sound_path_of("mine", "two")) &&
              disk[STORE].find("2a 1 new\n") != std::string::npos && disk[STORE].find("2a 0 mine\n") != std::string::npos,
          shown(disk[STORE]));
    refused_path.clear();
    check("bad line: at most one file opened a frame, every one closed", most_opens_in_a_frame <= 1 && !left_open && listings_open == 0 && files_open.empty());
}

int main() {
    check("the harness's CRC-32 is zlib's", zlib_crc("123456789") == 0xcbf43926u);
    check("one counter word for both units: 0x08023a84",
          (unsigned)SYNTH_TOTAL == SYNTH_COUNTER_WORD && hidden_unit::SYNTH_COUNTER == SYNTH_COUNTER_WORD && (unsigned)DRUM_TOTAL == DRUM_COUNTER_WORD);
    the_record();
    the_first_record();
    the_walk();
    the_walk_with_no_candidate();
    the_widest_line();
    a_folder_there_before();
    a_deleted_sound();
    a_bad_line();
    a_store_that_fails();

    unsigned failed = 0;
    for (const auto& n : named_order) {
        const Named& c = named[n];
        printf("check %s: %s\n", c.fails ? "FAIL" : "ok", n.c_str());
        if (c.fails) ++failed;
    }
    printf("%u checks, %u engines frames\n", (unsigned)named_order.size(), frames_run);
    if (failed) {
        printf("engines hidden host test: %u of %u check(s) failed\n", failed, (unsigned)named_order.size());
        return 1;
    }
    printf("engines hidden host test: ok\n");
    return 0;
}
