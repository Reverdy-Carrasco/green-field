// Host test of base 79 (module/build_b79_tapes.cpp, and the sub folders of module/build_r2_folders.cpp, both as they
// are). The tapes: a place that holds a tape answers its label and its file's member; a deleted tape's leftover members
// are never read (its file not even asked for); the loaded tape answers the value the base holds, never its stale file;
// key 0 reads no tape's file; a key not the card's is refused before anything is read; a place past the last answers
// OP1F_BAD_VALUE with the places set; the refusals while not now (not the frame function, the disk mode, no tape open,
// a load not told) read nothing; a load during the call answers OP1F_NOT_NOW, and so does the loaded tape's value while
// the word has moved and the load's hook has not yet given the base its values; a short room writes nothing; a label is
// cut with its end; the index or a tape's file not read answers OP1F_FAILED with one line; every document read is given
// back; one index read and at most one tape's file a call. The sub folders: names with one sub folder taken and the bad
// ones refused (the path), a plain name as before, a write that makes its sub folder (and one whose folder cannot be
// made), a read through it, the pack's folder listed with no sub folder in it, the sub folders listed, a sub folder's
// files listed, the removals, a sub folder removed only when empty (its entries counted, . and .. passed by), the
// refusals, and a removal that answers 0 while the folder stays.
//
// The firmware is a model here: a disk of files and folders, its JSON library over the files' texts (a value's kind
// byte at +4, as the units read it), the keeps unit's four names and op1f_value_get, the cards unit's slot and call.
// Built for a 32-bit target (the card header holds four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/tapes_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_tapes.py runs it. VERBOSE=1 prints the base's lines.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <vector>

typedef unsigned int u32;
static int log_lines;
static char last_line[300];
static bool verbose = getenv("VERBOSE") != 0;
extern "C" void op1f_log(int level, const char*, int, const char* format, ...) {
    ++log_lines;
    va_list a; va_start(a, format); vsnprintf(last_line, sizeof last_line, format, a); va_end(a);
    if (verbose) fprintf(stderr, "[%d] %s\n", level, last_line);
}

#include "../../../module/build_r6e_card.h"
#ifndef OP1F_BUILD_R3_CARD_H
#define OP1F_BUILD_R3_CARD_H                            // so that build_r3_base.h brings the base's shared names, the card's words being r6e's
#endif

// ---------------------------------------------------------------- the disk

static std::map<std::string, std::string> disk;         // a file's path and its bytes
static std::set<std::string> folders_on;                 // a folder's path, without the slash
static std::map<std::string, int> sized, json_reads;     // the size asked of a path, the JSON reads of a path
static int make_fails, folder_removals, removal_lies, opens_now;
static std::vector<std::string> made_paths;            // each path handed to the folder maker
static volatile int mock_disk_mode, mock_tape_index;

static std::string parent_of(const std::string& p) { size_t s = p.rfind('/'); return s == std::string::npos ? std::string() : p.substr(0, s); }
static int model_file_size(const char* path) { ++sized[path]; auto f = disk.find(path); return f == disk.end() ? -1 : (int)f->second.size(); }
static int model_file_remove(const char* path) { return disk.erase(path) ? 0 : -1; }
static int model_make_folders(const char* path) {                       // the part before each slash
    made_paths.push_back(path);
    if (make_fails) return 0;
    std::string p = path;
    for (size_t s = p.find('/'); s != std::string::npos; s = p.find('/', s + 1)) folders_on.insert(p.substr(0, s));
    return 1;
}
static int model_is_folder(const char* path) { return folders_on.count(path) ? 1 : 0; }
struct ModelDir { std::vector<std::string> names; size_t at; char entry[11 + 64]; };
static int dirs_open;
static void* model_dir_open(const char* path) {
    if (!folders_on.count(path)) return 0;
    ModelDir* d = new ModelDir();
    std::string head = std::string(path) + "/";
    if (std::string(path).find("user/pf/tr/") == 0) { d->names.push_back("."); d->names.push_back(".."); }   // a sub folder lists these, as FAT's do
    for (auto& f : disk) if (f.first.compare(0, head.size(), head) == 0 && f.first.find('/', head.size()) == std::string::npos) d->names.push_back(f.first.substr(head.size()));
    for (auto& f : folders_on) if (f.compare(0, head.size(), head) == 0 && f.find('/', head.size()) == std::string::npos) d->names.push_back(f.substr(head.size()));
    d->at = 0;
    ++dirs_open;
    return d;
}
static void* model_dir_next(void* handle) {
    ModelDir* d = (ModelDir*)handle;
    if (d->at >= d->names.size()) return 0;
    memset(d->entry, 0, sizeof d->entry);
    snprintf(d->entry + 11, 64, "%s", d->names[d->at++].c_str());
    return d->entry;
}
static int model_dir_close(void* handle) { delete (ModelDir*)handle; --dirs_open; return 0; }
struct ModelHandle { std::string path; size_t pos; };
static std::map<int, ModelHandle> handles;
static int next_handle = 3;
static int model_open(const char* path, const char* mode) {
    if (strcmp(mode, "w+b") == 0) { if (!folders_on.count(parent_of(path))) return -1; disk[path] = ""; }
    else if (!disk.count(path)) return -1;
    handles[next_handle] = ModelHandle{ path, 0 };
    ++opens_now;
    return next_handle++;
}
static int model_read(void* buffer, u32 size, u32 count, int handle) {
    ModelHandle& h = handles[handle];
    std::string& d = disk[h.path];
    size_t n = size * count;
    if (h.pos + n > d.size()) n = d.size() - h.pos;
    memcpy(buffer, d.data() + h.pos, n);
    h.pos += n;
    return (int)(n / size);
}
static int model_write(const void* data, u32 size, u32 count, int handle) { disk[handles[handle].path].append((const char*)data, size * count); return (int)count; }
static void model_close(int handle) { handles.erase(handle); --opens_now; }
static int model_rename(const char* from, const char* to) {
    auto f = disk.find(from);
    if (f == disk.end() || !folders_on.count(parent_of(to))) return 0;
    std::string bytes = f->second;
    disk.erase(f);
    disk[to] = bytes;
    return 1;
}
static int model_remove_folder(const char* path) {
    ++folder_removals;
    if (removal_lies) return 0;                                          // answers removed, and the folder stays
    std::string head = std::string(path) + "/";
    for (auto& f : disk) if (f.first.compare(0, head.size(), head) == 0) return -1;
    for (auto& f : folders_on) if (f.compare(0, head.size(), head) == 0) return -1;
    return folders_on.erase(path) ? 0 : -1;
}
static void* model_nothing(void*, const char*) { return 0; }
static void* model_heap(u32) { return 0; }
static void model_ctor(void*, const char*) {}
static u32 model_rd32(u32 address) { return address == 0x84d25bccu ? (u32)mock_disk_mode : 0u; }

#define OP1F_HOST_FILES                                  // the folders unit takes these stand-ins, not the elder's header
#define STOCK_LOG op1f_log
#define STOCK_MAKE_FOLDER model_nothing
#define STOCK_ADD_FILE model_nothing
#define STOCK_HEAP_ALLOC model_heap
#define STOCK_FS_FILE_CTOR model_ctor
#define STOCK_FILE_SIZE model_file_size
#define STOCK_FILE_REMOVE model_file_remove
#define STOCK_MAKE_FOLDERS model_make_folders
#define STOCK_IS_FOLDER model_is_folder
#define STOCK_DIR_OPEN model_dir_open
#define STOCK_DIR_NEXT model_dir_next
#define STOCK_DIR_CLOSE model_dir_close
#define STOCK_OPEN model_open
#define STOCK_READ model_read
#define STOCK_WRITE model_write
#define STOCK_CLOSE model_close
#define STOCK_RENAME model_rename
#define STOCK_FS_EMPTY_DELETE 0u
#define STOCK_REMOVE_FOLDER model_remove_folder
#define RD32(a) model_rd32((u32)(a))

// ---------------------------------------------------------------- the JSON library over the files' texts

enum { J_NULL = 0, J_INT = 1, J_STRING = 4, J_BOOL = 5, J_LIST = 6, J_OBJECT = 7 };
// A value's sixteen bytes: the kind at +4; word 0 the node's number + 1 (a text, a list, an object), the truth (a bool)
// or the number. Nodes stay where they are made (a deque), so a member's address holds.
struct Node { unsigned char v[16]; int number; std::string text; std::vector<int> items; std::map<std::string, int> members; };
static std::deque<Node> nodes;
static unsigned char json_null_value[16];
static int json_made, json_given_back;
static std::string load_during;                          // a path whose read lets a tape load come (the loaded word moves)

static int node_new(unsigned kind) {
    nodes.push_back(Node());
    Node& n = nodes.back();
    memset(n.v, 0, 16);
    n.v[4] = (unsigned char)kind;
    n.number = 0;
    int id = (int)nodes.size() - 1;
    if (kind == J_STRING || kind == J_LIST || kind == J_OBJECT) { u32 w = (u32)id + 1u; memcpy(n.v, &w, 4); }
    return id;
}
static Node* node_of(const void* value) {
    const unsigned char* v = (const unsigned char*)value;
    if (v[4] != J_STRING && v[4] != J_LIST && v[4] != J_OBJECT) return 0;
    u32 w; memcpy(&w, v, 4);
    return w == 0 || w > nodes.size() ? 0 : &nodes[w - 1];
}
struct Parser { const char* s; size_t i; };
static void blank(Parser& p) { while (p.s[p.i] == ' ' || p.s[p.i] == '\n') ++p.i; }
static int parse_value(Parser& p);
static bool parse_text(Parser& p, std::string& out) {
    if (p.s[p.i] != '"') return false;
    ++p.i;
    while (p.s[p.i] && p.s[p.i] != '"') {
        if (p.s[p.i] == '\\') ++p.i;
        out += p.s[p.i++];
    }
    if (p.s[p.i] != '"') return false;
    ++p.i;
    return true;
}
static int parse_value(Parser& p) {
    blank(p);
    char c = p.s[p.i];
    if (c == '{' || c == '[') {
        int id = node_new(c == '{' ? J_OBJECT : J_LIST);
        ++p.i;
        blank(p);
        char end = c == '{' ? '}' : ']';
        if (p.s[p.i] == end) { ++p.i; return id; }
        for (;;) {
            blank(p);
            std::string key;
            if (c == '{') { if (!parse_text(p, key)) return -1; blank(p); if (p.s[p.i++] != ':') return -1; }
            int item = parse_value(p);
            if (item < 0) return -1;
            if (c == '{') nodes[id].members[key] = item; else nodes[id].items.push_back(item);
            blank(p);
            if (p.s[p.i] == ',') { ++p.i; continue; }
            if (p.s[p.i] == end) { ++p.i; return id; }
            return -1;
        }
    }
    if (c == '"') { int id = node_new(J_STRING); return parse_text(p, nodes[id].text) ? id : -1; }
    if (strncmp(p.s + p.i, "true", 4) == 0 || strncmp(p.s + p.i, "false", 5) == 0) {
        int id = node_new(J_BOOL);
        nodes[id].v[0] = p.s[p.i] == 't' ? 1 : 0;
        p.i += p.s[p.i] == 't' ? 4 : 5;
        return id;
    }
    if (strncmp(p.s + p.i, "null", 4) == 0) { p.i += 4; return node_new(J_NULL); }
    if (c == '-' || (c >= '0' && c <= '9')) {
        int id = node_new(J_INT);
        nodes[id].number = atoi(p.s + p.i);
        memcpy(nodes[id].v, &nodes[id].number, 4);
        ++p.i;
        while (p.s[p.i] >= '0' && p.s[p.i] <= '9') ++p.i;
        return id;
    }
    return -1;
}
static int model_json_read_file(const char* path, void* value) {
    ++json_reads[path];
    if (!load_during.empty() && load_during == path) mock_tape_index = 5;   // the key thread loads another tape meanwhile
    auto f = disk.find(path);
    if (f == disk.end()) return 0;
    Parser p = { f->second.c_str(), 0 };
    int id = parse_value(p);
    blank(p);
    if (id < 0 || p.s[p.i] != 0) return 0;
    memcpy(value, nodes[id].v, 16);
    return 1;
}
static void model_json_make(void* value, int kind) { ++json_made; memset(value, 0, 16); ((unsigned char*)value)[4] = (unsigned char)kind; }
static void model_json_destroy(void* value) { (void)value; ++json_given_back; }
static int model_json_has(const void* value, const char* key) { Node* n = node_of(value); return n && n->v[4] == J_OBJECT && n->members.count(key) ? 1 : 0; }
static const void* model_json_member(const void* value, const char* key) {
    Node* n = node_of(value);
    if (!n || !n->members.count(key)) return json_null_value;
    return nodes[n->members[key]].v;
}
static u32 model_json_size(const void* value) { Node* n = node_of(value); return n && n->v[4] == J_LIST ? (u32)n->items.size() : 0u; }
static const void* model_json_element(const void* value, u32 index) {
    Node* n = node_of(value);
    if (!n || index >= n->items.size()) return json_null_value;
    return nodes[n->items[index]].v;
}
static const char* model_json_cstring(const void* value) { Node* n = node_of(value); return n ? n->text.c_str() : ""; }

#define STOCK_JSON_READ_FILE model_json_read_file
#define STOCK_JSON_MAKE model_json_make
#define STOCK_JSON_DESTROY model_json_destroy
#define STOCK_JSON_HAS model_json_has
#define STOCK_JSON_MEMBER model_json_member
#define STOCK_JSON_SIZE model_json_size
#define STOCK_JSON_ELEMENT model_json_element
#define STOCK_JSON_CSTRING model_json_cstring
#define W_TAPE mock_tape_index
#define W_DISK mock_disk_mode

#include "../../../module/build_r2_folders.cpp"
#include "../../../module/build_b79_tapes.cpp"

// ---------------------------------------------------------------- the cards and keeps units

Op1fCards2 op1f_cards_2;
static u32 calling;                                       // the slot + 1 whose frame function runs
extern "C" void op1f_cards_lists() {}
extern "C" int op1f_cards_in_use(unsigned slot) { return slot < op1f_cards_2.count ? 1 : 0; }
extern "C" int op1f_cards_slot(const Op1fCard* card) {
    for (u32 i = 0; i < op1f_cards_2.count; ++i) if (card != 0 && op1f_cards_2.slots[i].card == card) return (int)i;
    return -1;
}
extern "C" u32 op1f_cards_calling() { return calling; }

// The keeps unit: the card's own key kept with the tape is "tr_sets"; the values the base holds for the loaded tape.
static std::map<std::string, std::string> held;
static u32 untold;
static int held_place;                                   // the place the held values belong to, as the load's hook recorded it
static int key_asks, value_gets;
extern "C" int op1f_keeps_tape_key(const Op1fCard* card, const char* key) {
    ++key_asks;
    if (op1f_cards_slot(card) < 0 || calling != (u32)op1f_cards_slot(card) + 1u) return OP1F_NOT_NOW;
    return key && strcmp(key, "tr_sets") == 0 ? 0 : OP1F_BAD_NAME;
}
extern "C" u32 op1f_keeps_tape_untold() { return untold; }
extern "C" int op1f_keeps_tape_held() {                 // as the keeps unit: the place forgotten when the word is -1
    if (mock_tape_index < 0) held_place = -1;
    return held_place;
}
static std::string text_of_node(const void* value) {
    const unsigned char* v = (const unsigned char*)value;
    Node* n = node_of(value);
    if (v[4] == J_NULL) return "null";
    if (v[4] == J_BOOL) return v[0] ? "true" : "false";
    if (v[4] == J_INT) { int x; memcpy(&x, v, 4); return std::to_string(x); }
    if (v[4] == J_STRING) return "\"" + n->text + "\"";
    std::string t = v[4] == J_LIST ? "[" : "{";
    bool first = true;
    if (v[4] == J_LIST) for (int i : n->items) { t += (first ? "" : ",") + text_of_node(nodes[i].v); first = false; }
    else for (auto& m : n->members) { t += (first ? "\"" : ",\"") + m.first + "\":" + text_of_node(nodes[m.second].v); first = false; }
    return t + (v[4] == J_LIST ? "]" : "}");
}
extern "C" int op1f_keeps_value_text(const void* value, char* out, unsigned room) {
    if (value == 0) return 0;
    std::string t = text_of_node(value);
    if (out == 0 || t.size() + 1 > room) return OP1F_TOO_LARGE;
    memcpy(out, t.c_str(), t.size() + 1);
    return (int)t.size();
}
extern "C" int op1f_value_get(const Op1fCard* card, unsigned where, unsigned which, const char* key, char* out, unsigned room) {
    ++value_gets;
    if (where != (unsigned)OP1F_KEEP_TAPE || which != 0) return OP1F_BAD_NAME;
    int k = op1f_keeps_tape_key(card, key);
    if (k) return k;
    auto f = held.find(key);
    if (f == held.end()) return OP1F_NO_FILE;
    if (out == 0 || f->second.size() + 1 > room) return OP1F_TOO_LARGE;
    memcpy(out, f->second.c_str(), f->second.size() + 1);
    return (int)f->second.size();
}

// ---------------------------------------------------------------- the checks

static int failures;
static void check(const char* name, bool ok) {
    printf("check %s: %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) ++failures;
}

// An index as the unit writes it: places that hold a tape labelled, the others "(empty)", and "active" on the selected
// tape alone, the loaded place 2.
static const char INDEX[] =
    "[{\"active\":false,\"label\":\"2026-340#01\"},{\"active\":false,\"label\":\"(empty)\"},{\"active\":true,\"label\":\"2026-341#02\"},"
    "{\"active\":false,\"label\":\"(empty)\"},{\"active\":false,\"label\":\"a label of more than fifteen\"},{\"active\":false,\"label\":\"(empty)\"},"
    "{\"active\":false,\"label\":\"(empty)\"},{\"active\":false,\"label\":\"(empty)\"}]";

// The shape of a unit's index seen on a real unit (made-up labels): six tapes, two places "(empty)" (2 and 6, a deleted
// tape's and a never used one's, their old files still holding members), "active" on the selected tape, place 1.
static const char SHAPED[] =
    "[{\"active\":false,\"label\":\"2026-101#02\"},{\"active\":true,\"label\":\"2026-105#01\"},{\"active\":false,\"label\":\"(empty)\"},"
    "{\"active\":false,\"label\":\"2026-097#01\"},{\"active\":false,\"label\":\"2026-097#02\"},{\"active\":false,\"label\":\"2026-097#03\"},"
    "{\"active\":false,\"label\":\"(empty)\"},{\"active\":false,\"label\":\"2026-101#01\"}]";
static const char* const SHAPED_LABELS[8] = { "2026-101#02", "2026-105#01", "", "2026-097#01", "2026-097#02", "2026-097#03", "", "2026-101#01" };

static void tapes_disk() {
    disk["user/tape_index.json"] = INDEX;
    disk["user/tape01.json"] = "{\"clips\":[1,2],\"tr_sets\":{\"id\":\"a1\",\"n\":3},\"version\":2}";
    disk["user/tape02.json"] = "{\"tr_sets\":{\"id\":\"deleted\"},\"version\":2}";         // a deleted tape's file, its members left
    disk["user/tape03.json"] = "{\"tr_sets\":{\"id\":\"stale\"},\"version\":2}";           // the loaded tape's file, as the unit last saved it
    disk["user/tape04.json"] = "{\"tr_sets\":{\"id\":\"deleted too\"}}";
    disk["user/tape05.json"] = "{\"version\":2}";
    held.clear();
    held["tr_sets"] = "{\"id\":\"fresh\"}";
    mock_tape_index = 2;
    held_place = 2;
    mock_disk_mode = 0;
    untold = 0;
    calling = 1;
    load_during.clear();
}

static int reads_of(const char* path) { return json_reads.count(path) ? json_reads[path] : 0; }
static int sizes_of(const char* path) { return sized.count(path) ? sized[path] : 0; }
static int tape_files_read() {
    int n = 0;
    for (auto& r : json_reads) if (r.first.find("user/tape0") == 0) n += r.second;
    return n;
}
// The record as the call fills it: every byte of the label after its end 0 (none left as the stack had it).
static bool out_is(const Op1fTapePlace& o, u32 places, u32 there, u32 loaded, const char* label) {
    for (size_t i = strlen(label); i < sizeof o.label; ++i)
        if (o.label[i] != 0) return false;
    return o.places == places && o.there == there && o.loaded == loaded && strcmp(o.label, label) == 0;
}

static void the_tapes(const Op1fCard* card, const Op1fCard* other) {
    Op1fTapePlace out;
    char text[64];
    int max_reads_a_call = 0;
    tapes_disk();

    json_reads.clear(); sized.clear();
    int got = op1f_tape_place(card, 0, "tr_sets", &out, text, sizeof text);
    check("tapes: a place that holds a tape answers its file's member, its label and places",
          got == (int)strlen("{\"id\":\"a1\",\"n\":3}") && strcmp(text, "{\"id\":\"a1\",\"n\":3}") == 0 && out_is(out, 8, 1, 0, "2026-340#01"));
    check("tapes: one index read and at most one tape's file a call",
          reads_of("user/tape_index.json") == 1 && reads_of("user/tape01.json") == 1 && tape_files_read() == 1);
    max_reads_a_call = tape_files_read();

    for (u32 place = 1; place <= 3; place += 2) {
        json_reads.clear(); sized.clear();
        strcpy(text, "untouched");
        got = op1f_tape_place(card, place, "tr_sets", &out, text, sizeof text);
        char path[24];
        snprintf(path, sizeof path, "user/tape%02u.json", place + 1u);
        check(place == 1 ? "tapes: a deleted tape's leftover members never read: answers 0, its file not asked for"
                         : "tapes: a deleted tape's leftover members never read, another place",
              got == 0 && strcmp(text, "untouched") == 0 && out_is(out, 8, 0, 0, "") && reads_of(path) == 0 && sizes_of(path) == 0 && tape_files_read() == 0);
    }

    json_reads.clear(); sized.clear();
    int gets = value_gets;
    got = op1f_tape_place(card, 2, "tr_sets", &out, text, sizeof text);
    check("tapes: the loaded tape's held value answered over its stale file, its file not read",
          got == (int)strlen("{\"id\":\"fresh\"}") && strcmp(text, "{\"id\":\"fresh\"}") == 0 && out_is(out, 8, 1, 1, "2026-341#02") &&
          value_gets == gets + 1 && reads_of("user/tape03.json") == 0 && sizes_of("user/tape03.json") == 0);

    held.clear();
    json_reads.clear(); sized.clear();
    strcpy(text, "untouched");
    got = op1f_tape_place(card, 2, "tr_sets", &out, text, sizeof text);
    check("tapes: the loaded tape with no held value answers 0, never its file's",
          got == 0 && strcmp(text, "untouched") == 0 && out_is(out, 8, 1, 1, "2026-341#02") && tape_files_read() == 0);
    tapes_disk();

    json_reads.clear(); sized.clear();
    bool all = true;
    for (u32 place = 0; place < 8; ++place) {
        got = op1f_tape_place(card, place, 0, &out, text, sizeof text);
        all = all && got == 0 && out.places == 8 && out.there == (place == 0 || place == 2 || place == 4 ? 1u : 0u) && out.loaded == (place == 2 ? 1u : 0u);
    }
    check("tapes: key 0 reads no tape's file and answers 0, the places told", all && tape_files_read() == 0 && reads_of("user/tape_index.json") == 8);

    json_reads.clear(); sized.clear();
    int asks = key_asks;
    got = op1f_tape_place(card, 0, "another_key", &out, text, sizeof text);
    int got_other = op1f_tape_place(other, 0, "tr_sets", &out, text, sizeof text);
    check("tapes: a key not the card's refused before anything is read",
          got == OP1F_BAD_NAME && key_asks == asks + 1 && json_reads.empty() && sized.empty() && out_is(out, 0, 0, 0, "") && got_other == OP1F_NOT_NOW);

    json_reads.clear();
    got = op1f_tape_place(card, 8, "tr_sets", &out, text, sizeof text);
    int got_far = op1f_tape_place(card, 1000, 0, &out, text, sizeof text);
    check("tapes: a place past the last: OP1F_BAD_VALUE with places set, no tape's file read",
          got == OP1F_BAD_VALUE && got_far == OP1F_BAD_VALUE && out_is(out, 8, 0, 0, "") && tape_files_read() == 0);

    json_reads.clear(); sized.clear();
    int made = json_made;
    calling = 0;
    int a = op1f_tape_place(card, 0, "tr_sets", &out, text, sizeof text);
    calling = 1;
    mock_disk_mode = 1;
    int b = op1f_tape_place(card, 0, "tr_sets", &out, text, sizeof text);
    mock_disk_mode = 0;
    mock_tape_index = -1;
    int c = op1f_tape_place(card, 0, "tr_sets", &out, text, sizeof text);
    mock_tape_index = 2;
    untold = 1;
    int d = op1f_tape_place(card, 0, 0, &out, text, sizeof text);
    untold = 0;
    int e = op1f_tape_place(0, 0, 0, &out, text, sizeof text);
    check("tapes: not the frame function, the disk mode, no tape open, a load untold, no card: OP1F_NOT_NOW, nothing read",
          a == OP1F_NOT_NOW && b == OP1F_NOT_NOW && c == OP1F_NOT_NOW && d == OP1F_NOT_NOW && e == OP1F_NOT_NOW && json_reads.empty() && sized.empty() && json_made == made);

    load_during = "user/tape01.json";
    got = op1f_tape_place(card, 0, "tr_sets", &out, text, sizeof text);
    mock_tape_index = 2;
    load_during = "user/tape_index.json";
    int got2 = op1f_tape_place(card, 0, 0, &out, text, sizeof text);
    mock_tape_index = 2;
    load_during.clear();
    check("tapes: a tape load during the call: OP1F_NOT_NOW", got == OP1F_NOT_NOW && got2 == OP1F_NOT_NOW);

    // The key thread moved the word to place 4 and waits on the disk: the load's hook has not yet put tape 5's values
    // into the base, whose values are still tape 3's. Place 4 is the loaded one now: no held value until the hook ran.
    json_reads.clear(); sized.clear();
    mock_tape_index = 4;
    gets = value_gets;
    strcpy(text, "untouched");
    got = op1f_tape_place(card, 4, "tr_sets", &out, text, sizeof text);
    bool before = got == OP1F_NOT_NOW && strcmp(text, "untouched") == 0 && value_gets == gets && tape_files_read() == 0;
    held_place = 4;                                                       // the hook ran: tape 5's values are the base's
    held["tr_sets"] = "{\"id\":\"tape5\"}";
    got = op1f_tape_place(card, 4, "tr_sets", &out, text, sizeof text);
    check("tapes: the word moved before the load's hook: OP1F_NOT_NOW; after the hook, the held value",
          before && got == (int)strlen("{\"id\":\"tape5\"}") && strcmp(text, "{\"id\":\"tape5\"}") == 0 && out_is(out, 8, 1, 1, "a label of more") &&
          value_gets == gets + 1 && tape_files_read() == 0);
    tapes_disk();

    // The loaded tape 3 closed (the word at -1) and a call sees it: the held place is forgotten. A tape opened then at
    // place 2 again (the closed one deleted, a new one made there): no held value until its load's hook ran.
    mock_tape_index = -1;
    gets = value_gets;
    got = op1f_tape_place(card, 2, "tr_sets", &out, text, sizeof text);
    bool closed = got == OP1F_NOT_NOW && held_place == -1;
    mock_tape_index = 2;
    strcpy(text, "untouched");
    got = op1f_tape_place(card, 2, "tr_sets", &out, text, sizeof text);
    bool reopened = got == OP1F_NOT_NOW && strcmp(text, "untouched") == 0 && value_gets == gets;
    held_place = 2;                                                       // the new tape's hook ran
    held["tr_sets"] = "{\"id\":\"new\"}";
    got = op1f_tape_place(card, 2, "tr_sets", &out, text, sizeof text);
    check("tapes: the word seen at -1: the held place forgotten; a tape opened at the same place: OP1F_NOT_NOW until its hook",
          closed && reopened && got == (int)strlen("{\"id\":\"new\"}") && strcmp(text, "{\"id\":\"new\"}") == 0 && value_gets == gets + 1);
    tapes_disk();

    char small[8];
    strcpy(small, "keep");
    got = op1f_tape_place(card, 0, "tr_sets", &out, small, sizeof small);
    char small2[8];
    strcpy(small2, "keep");
    int got_loaded = op1f_tape_place(card, 2, "tr_sets", &out, small2, sizeof small2);
    check("tapes: room too small: OP1F_TOO_LARGE, nothing written",
          got == OP1F_TOO_LARGE && strcmp(small, "keep") == 0 && got_loaded == OP1F_TOO_LARGE && strcmp(small2, "keep") == 0);

    json_reads.clear();
    strcpy(text, "untouched");
    got = op1f_tape_place(card, 4, "tr_sets", &out, text, sizeof text);
    check("tapes: a member missing from a tape's file answers 0", got == 0 && strcmp(text, "untouched") == 0 && reads_of("user/tape05.json") == 1);
    check("tapes: a label cut to fifteen characters with its end", out_is(out, 8, 1, 0, "a label of more"));

    log_lines = 0;
    disk.erase("user/tape_index.json");
    a = op1f_tape_place(card, 0, "tr_sets", &out, text, sizeof text);
    int said = log_lines;
    disk["user/tape_index.json"] = "{\"active\":true}";
    b = op1f_tape_place(card, 0, 0, &out, text, sizeof text);
    disk["user/tape_index.json"] = "[{\"active\":true";
    c = op1f_tape_place(card, 0, 0, &out, text, sizeof text);
    disk["user/tape_index.json"] = "[]";
    d = op1f_tape_place(card, 0, 0, &out, text, sizeof text);
    check("tapes: the index missing, not JSON or not a list of places: OP1F_FAILED, a line once",
          a == OP1F_FAILED && b == OP1F_FAILED && c == OP1F_FAILED && d == OP1F_FAILED && said == 1 && log_lines == 1 && out.places == 0 &&
          strstr(last_line, "user/tape_index.json could NOT be read") != 0 && strlen(last_line) + 36 < 260);
    tapes_disk();

    log_lines = 0;
    disk.erase("user/tape01.json");
    a = op1f_tape_place(card, 0, "tr_sets", &out, text, sizeof text);
    said = log_lines;
    disk["user/tape01.json"] = "{\"tr_sets\":";
    b = op1f_tape_place(card, 0, "tr_sets", &out, text, sizeof text);
    disk["user/tape01.json"] = "[1,2]";
    c = op1f_tape_place(card, 0, "tr_sets", &out, text, sizeof text);
    check("tapes: a tape's file missing, not JSON or not an object: OP1F_FAILED, a line once",
          a == OP1F_FAILED && b == OP1F_FAILED && c == OP1F_FAILED && said == 1 && log_lines == 1 && out_is(out, 8, 1, 0, "2026-340#01") &&
          strstr(last_line, "user/tape01.json could NOT be read") != 0);
    tapes_disk();

    // An index shaped as a real unit's: "active" marks the selected tape only.
    disk["user/tape_index.json"] = SHAPED;
    for (u32 place = 0; place < 8; ++place) {
        char path[24], member[64];
        snprintf(path, sizeof path, "user/tape%02u.json", place + 1u);
        snprintf(member, sizeof member, "{\"tr_sets\":{\"id\":\"%s\"},\"version\":2}", SHAPED_LABELS[place][0] ? SHAPED_LABELS[place] : "gone");
        disk[path] = member;
    }
    mock_tape_index = 1;
    held_place = 1;
    held["tr_sets"] = "{\"id\":\"held\"}";
    bool every = true;
    for (u32 place = 0; place < 8; ++place) {
        if (!SHAPED_LABELS[place][0]) continue;
        json_reads.clear(); sized.clear();
        strcpy(text, "untouched");
        got = op1f_tape_place(card, place, "tr_sets", &out, text, sizeof text);
        char want[40];
        snprintf(want, sizeof want, "{\"id\":\"%s\"}", place == 1 ? "held" : SHAPED_LABELS[place]);
        every = every && got == (int)strlen(want) && strcmp(text, want) == 0 && out_is(out, 8, 1, place == 1 ? 1u : 0u, SHAPED_LABELS[place]) &&
                tape_files_read() == (place == 1 ? 0 : 1);
    }
    check("tapes: an index as a unit writes it: every labelled place holds a tape, its label, its file's member (the loaded one held)", every);

    bool none = true;
    for (u32 place = 2; place <= 6; place += 4) {
        char path[24];
        snprintf(path, sizeof path, "user/tape%02u.json", place + 1u);
        json_reads.clear(); sized.clear();
        strcpy(text, "untouched");
        got = op1f_tape_place(card, place, "tr_sets", &out, text, sizeof text);
        none = none && got == 0 && strcmp(text, "untouched") == 0 && out_is(out, 8, 0, 0, "") && reads_of(path) == 0 && sizes_of(path) == 0;
    }
    check("tapes: a place labelled (empty) whose old file holds the member: there 0, no value, its file not asked for", none);

    mock_tape_index = 3;                                                      // the word says place 3, active on place 1
    held_place = 3;
    got = op1f_tape_place(card, 0, 0, &out, text, sizeof text);
    bool zero = got == 0 && out_is(out, 8, 1, 0, "2026-101#02");
    got = op1f_tape_place(card, 1, 0, &out, text, sizeof text);
    bool active_one = got == 0 && out_is(out, 8, 1, 0, "2026-105#01");
    got = op1f_tape_place(card, 3, 0, &out, text, sizeof text);
    bool word_one = got == 0 && out_is(out, 8, 1, 1, "2026-097#01");
    check("tapes: loaded from the word alone: a labelled place not active answers there 1, loaded as the word says",
          zero && active_one && word_one);
    tapes_disk();

    // An entry with no label, or a label that is not a text: not as the unit writes it.
    log_lines = 0;
    disk["user/tape_index.json"] =
        "[{\"active\":false,\"label\":\"2026-340#01\"},{\"active\":false},{\"active\":true,\"label\":\"2026-341#02\"},{\"label\":5}]";
    a = op1f_tape_place(card, 1, 0, &out, text, sizeof text);
    said = log_lines;
    b = op1f_tape_place(card, 3, "tr_sets", &out, text, sizeof text);
    c = op1f_tape_place(card, 0, 0, &out, text, sizeof text);
    check("tapes: an entry with no label: OP1F_FAILED, a line once; the other entries as before",
          a == OP1F_FAILED && b == OP1F_FAILED && said == 1 && log_lines == 1 && strstr(last_line, "an entry has no label") != 0 &&
          c == 0 && out_is(out, 4, 1, 0, "2026-340#01"));
    tapes_disk();

    check("tapes: every document made is given back", json_made == json_given_back);
    (void)max_reads_a_call;
}

static std::string names_text(const char* names, int count) {
    std::string t;
    for (int k = 0; k < count; ++k) { t += (k ? "," : "") + std::string(names); names += strlen(names) + 1; }
    return t;
}

static void the_sub_folders(const Op1fCard* card) {
    char path[96];
    calling = 1;
    mock_disk_mode = 0;
    bool taken = true;
    const char* good[] = { "sets/a.json", "a-b_c9/x", "abcdefghijklmnop/f", "s/ends with a space ", "0/123456789012345678901234567890123456789" };
    for (const char* n : good) {
        int got = op1f_path(card, 0, n, path, sizeof path);
        taken = taken && got == (int)strlen(path) && std::string(path) == std::string("user/pf/tr/") + n;
    }
    check("names: <sub>/<file> taken, the path the sub folder's", taken);
    bool all_refused = true;
    const char* bad[] = { "Sets/a.json", "abcdefghijklmnopq/f", "../a", "./a", "a/b/c", "/a", "a/", "a.b/c", "sub/.hidden", "s p/a", "",
                          "s/0123456789012345678901234567890123456789", "s//a" };
    for (const char* n : bad) all_refused = all_refused && op1f_path(card, 0, n, path, sizeof path) == OP1F_BAD_NAME;
    check("names: a bad sub folder or file refused, OP1F_BAD_NAME", all_refused);
    check("names: a plain name and the folder as before",
          op1f_path(card, 0, "a.json", path, sizeof path) == 17 && strcmp(path, "user/pf/tr/a.json") == 0 &&
          op1f_path(card, 0, 0, path, sizeof path) == 11 && strcmp(path, "user/pf/tr/") == 0 &&
          op1f_path(card, 0, "sets/a.json", path, 22) == OP1F_TOO_LARGE && op1f_path(card, 0, "sets/a.json", path, 23) == 22);

    made_paths.clear();
    int got = op1f_write(card, 0, "sets/one.json", "{\"one\":1}", 9);
    check("write: a name with a sub folder makes the folder and lands",
          got == 9 && folders_on.count("user/pf/tr/sets") == 1 && made_paths.size() >= 1 && made_paths[0] == "user/pf/tr/sets/" &&
          disk["user/pf/tr/sets/one.json"] == "{\"one\":1}" &&
          disk.count("tmp/op1f_00.part") == 0 && opens_now == 0);
    made_paths.clear();
    got = op1f_write(card, 0, "sets/two.json", "2", 1);
    int plain = op1f_write(card, 0, "plain.json", "p", 1);
    check("write: the sub folder there, nothing made; a plain name as before",
          got == 1 && plain == 1 && made_paths.empty() && disk["user/pf/tr/sets/two.json"] == "2" && disk["user/pf/tr/plain.json"] == "p");
    make_fails = 1;
    log_lines = 0;
    got = op1f_write(card, 0, "new/x.json", "x", 1);
    make_fails = 0;
    check("write: a sub folder that cannot be made: OP1F_FAILED, said, nothing written",
          got == OP1F_FAILED && log_lines == 1 && strstr(last_line, "its sub folder could not be made") != 0 && disk.count("user/pf/tr/new/x.json") == 0 &&
          folders_on.count("user/pf/tr/new") == 0 && opens_now == 0);
    char buffer[32] = { 0 };
    got = op1f_read(card, 0, "sets/one.json", buffer, sizeof buffer);
    check("read: through a sub folder", got == 9 && memcmp(buffer, "{\"one\":1}", 9) == 0 && op1f_read(card, 0, "sets/none.json", buffer, sizeof buffer) == OP1F_NO_FILE);

    folders_on.insert("user/pf/tr/Bad Dir");
    folders_on.insert("user/pf/tr/x.y");
    disk["user/pf/tr/.hidden"] = "h";
    disk["user/pf/tr/plainfile"] = "f";
    char names[256];
    got = op1f_list(card, 0, names, sizeof names);
    check("list: the pack's folder's files, no sub folder among them", got == 2 && names_text(names, got) == "plain.json,plainfile");
    got = op1f_folders(card, 0, names, sizeof names);
    check("folders: the sub folders whose names are a sub folder's, no file", got == 1 && names_text(names, got) == "sets");
    got = op1f_list_in(card, 0, "sets", names, sizeof names);
    check("list in: a sub folder's files", got == 2 && names_text(names, got) == "one.json,two.json");
    check("list in: no such sub folder OP1F_NO_FILE, a bad name OP1F_BAD_NAME",
          op1f_list_in(card, 0, "nosuch", names, sizeof names) == OP1F_NO_FILE && op1f_list_in(card, 0, "plainfile", names, sizeof names) == OP1F_NO_FILE &&
          op1f_list_in(card, 0, "Sets", names, sizeof names) == OP1F_BAD_NAME && op1f_list_in(card, 0, "x.y", names, sizeof names) == OP1F_BAD_NAME &&
          op1f_list_in(card, 0, 0, names, sizeof names) == OP1F_BAD_NAME && op1f_list_in(card, 1, "sets", names, sizeof names) == OP1F_NO_FOLDER);
    calling = 0;
    check("folders and list in: not the frame function, OP1F_NOT_NOW",
          op1f_folders(card, 0, names, sizeof names) == OP1F_NOT_NOW && op1f_list_in(card, 0, "sets", names, sizeof names) == OP1F_NOT_NOW);
    calling = 1;

    got = op1f_remove(card, 0, "sets/one.json");
    check("remove: a file of a sub folder", got == 0 && disk.count("user/pf/tr/sets/one.json") == 0 && op1f_remove(card, 0, "sets/one.json") == OP1F_NO_FILE);
    int removals = folder_removals;
    got = op1f_remove_folder(card, 0, "sets");
    check("remove folder: a full one answers its entries, nothing removed", got == 1 && folders_on.count("user/pf/tr/sets") == 1 && folder_removals == removals);
    disk["user/pf/tr/sets/.keep"] = "";
    got = op1f_remove_folder(card, 0, "sets");
    disk.erase("user/pf/tr/sets/.keep");
    check("remove folder: a hidden file counts as an entry", got == 2 && folder_removals == removals);
    op1f_remove(card, 0, "sets/two.json");
    mock_disk_mode = 1;
    int open = op1f_remove_folder(card, 0, "sets");
    mock_disk_mode = 0;
    calling = 0;
    int not_frame = op1f_remove_folder(card, 0, "sets");
    calling = 1;
    check("remove folder: the disk mode open or not the frame function, OP1F_NOT_NOW, the folder stays",
          open == OP1F_NOT_NOW && not_frame == OP1F_NOT_NOW && folders_on.count("user/pf/tr/sets") == 1 && folder_removals == removals);
    removal_lies = 1;
    log_lines = 0;
    got = op1f_remove_folder(card, 0, "sets");
    removal_lies = 0;
    check("remove folder: a removal that answers 0 with the folder still there: OP1F_FAILED, said",
          got == OP1F_FAILED && log_lines == 1 && strstr(last_line, "is STILL there (the removal answered 0)") != 0 && folders_on.count("user/pf/tr/sets") == 1);
    log_lines = 0;
    got = op1f_remove_folder(card, 0, "sets");
    check("remove folder: an empty one (. and .. passed by) taken off the disk, said",
          got == 0 && folders_on.count("user/pf/tr/sets") == 0 && folder_removals == removals + 2 && log_lines == 1 && strstr(last_line, "removed the folder user/pf/tr/sets: it is gone") != 0);
    check("remove folder: none there OP1F_NO_FILE, a file of the name OP1F_NO_FILE, a bad name OP1F_BAD_NAME",
          op1f_remove_folder(card, 0, "sets") == OP1F_NO_FILE && op1f_remove_folder(card, 0, "plainfile") == OP1F_NO_FILE &&
          op1f_remove_folder(card, 0, "Bad Dir") == OP1F_BAD_NAME && op1f_remove_folder(card, 0, "../tr") == OP1F_BAD_NAME &&
          op1f_remove_folder(card, 0, "") == OP1F_BAD_NAME && folder_removals == removals + 2 && folders_on.count("user/pf/tr") == 1);
    check("folders: every listing closed", dirs_open == 0);
}

int main() {
    folders_on.insert("tmp");
    static Op1fFolder folder = { "recall", "tr", 1 };
    static Op1fCard card, other;
    card.bytes = OP1F_CARD_LEVEL_4_BYTES;
    card.level = 7;
    snprintf(card.name, sizeof card.name, "tape recall");
    card.folders = &folder;
    card.folder_count = 1;
    other.bytes = OP1F_CARD_LEVEL_4_BYTES;
    other.level = 7;
    snprintf(other.name, sizeof other.name, "another");
    op1f_cards_2.count = 2;
    op1f_cards_2.slots[0].card = &card;
    op1f_cards_2.slots[1].card = &other;
    op1f_folders_settle();
    check("the pack's folder settled and made", folders_on.count("user/pf/tr") == 1 && op1f_tapes_1 == 1 && op1f_sub_folders_1 == 1);

    the_tapes(&card, &other);
    the_sub_folders(&card);

    if (failures) { printf("tapes host test: %d failure(s)\n", failures); return 1; }
    printf("tapes host test: ok\n");
    return 0;
}
