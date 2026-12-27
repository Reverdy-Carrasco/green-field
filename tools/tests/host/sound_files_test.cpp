// Host test of base 55's sound files, the load side (module/build_b55_sounds.cpp): the queue of op1f_sound_load, its
// posts on the key thread, the order of the applies, the recording's path of a job, and the guard of the knob words'
// read. Built for a 32-bit target (the firmware's string and a job's path hold four-byte pointers), once, and run once
// for every case: tools/tests/test_sounds.py, with emscripten and node,
//   em++ -std=c++17 -DOP1F_HOST -I module -I tools/tests/host tools/tests/host/sound_files_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. VERBOSE=1 prints the unit's lines.
//
// Each case is a named check: one line "check ok: <name>" or "check FAIL: <name>" at the end, the Python test holding
// every name. The firmware is modelled by what the unit reads and calls, each stand-in named by the address it stands
// for in the unit: the words and bytes it reads, a disk of file sizes, the list's posters, the jobs' apply flags and
// their consumer (it applies only the active instrument's slot that is both played and shown, then clears the flag),
// the bracket of an apply, the screen request, the voices' rest and the map of a synth type to its page (here a made
// up page per type, two types with none). No byte of the firmware is in this file.
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#define __attribute__(x)
#endif
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

// ---------------------------------------------------------------- the stand-ins the unit takes in

static std::map<unsigned, unsigned> words;          // the firmware's words the unit reads, by address
static std::map<unsigned, unsigned> bytes;          // its bytes
static unsigned rd32(unsigned a) { auto f = words.find(a); return f == words.end() ? 0u : f->second; }
static unsigned rd8(unsigned a) { auto f = bytes.find(a); return f == bytes.end() ? 0u : f->second; }

static std::vector<std::string> events;             // what the unit called, in order
static std::vector<std::string> lines;              // its log lines
static unsigned wakes, frees, rests, map_asked, map_asked_none;
static std::map<std::string, int> sizes;            // the disk: a file's size by path
static std::map<std::string, std::string> contents; // base 58: the bytes of the files a case gives bytes
static bool rename_replaces = true;                 // base 58: the file system's rename replaces a target
static bool rename_fails = false;                   // base 58: every rename answers that it was not made
static bool steps_kept = false;                     // base 58: the disk kept after every change, for the cuts
static std::vector<std::map<std::string, std::string>> steps;
static void step_keep() {
    if (!steps_kept) return;
    std::map<std::string, std::string> disk;
    for (const auto& f : sizes) disk[f.first] = contents.count(f.first) ? contents[f.first] : std::string("#") + std::to_string(f.second);
    steps.push_back(disk);
}

static std::string format(const char* f, ...) {
    char text[512];
    va_list a;
    va_start(a, f);
    vsnprintf(text, sizeof text, f, a);
    va_end(a);
    return text;
}

static void stock_log(int level, const char* file, int line, const char* f, ...) {
    char text[1024];
    va_list a;
    va_start(a, f);
    vsnprintf(text, sizeof text, f, a);
    va_end(a);
    // the logger's prefix, as wide as it gets: "[  12345.678] I op1f/build_b55_sounds.cpp:3 "
    lines.push_back(format("[%10u.%03u] %c %s:%d ", 4294967u, 295u, level == 3 ? 'I' : 'E', file, line) + text);
    if (getenv("VERBOSE")) printf("    %s\n", lines.back().c_str());
}

static std::string string_text(const void* s) {
    const unsigned char* p = (const unsigned char*)s;
    unsigned capacity = *(const unsigned*)(p + 0x18);
    return capacity >= 16u ? std::string(*(const char* const*)(p + 4)) : std::string((const char*)(p + 4));
}

static void post_synth(unsigned slot, const void* path) { events.push_back(format("post synth %u %s", slot, string_text(path).c_str())); }
static void post_drum(unsigned slot, const void* path) { events.push_back(format("post drum %u %s", slot, string_text(path).c_str())); }

// The firmware's string from a C text: inline under sixteen characters, else on the heap.
static void string_ctor(void* s, const char* text) {
    unsigned char* p = (unsigned char*)s;
    size_t n = strlen(text);
    memset(p, 0, 0x1c);
    if (n < 16) {
        memcpy(p + 4, text, n + 1);
        *(unsigned*)(p + 0x18) = 15;
    } else {
        char* heap = (char*)malloc(n + 1);
        memcpy(heap, text, n + 1);
        *(char**)(p + 4) = heap;
        *(unsigned*)(p + 0x18) = (unsigned)n;
    }
    *(unsigned*)(p + 0x14) = (unsigned)n;
}
static void stock_free(void* p) { ++frees; free(p); }
static unsigned size_asks;                          // base 58: the sizes asked, for a take that must touch no file
static int file_size(const char* path) { ++size_asks; auto f = sizes.find(path); return f == sizes.end() ? -1 : f->second; }

// The addresses the unit names, for the stand-ins below.
enum : unsigned {
    A_FLAG_SYNTH = 0x8400dbccu, A_FLAG_DRUM = 0x8400dbcdu, A_FLAG_SLOT = 0x8497c7ecu,
    A_ACTIVE_A = 0x11902da4u, A_ACTIVE_B = 0x84d21088u, A_LIVE_SYNTH = 0x84a01524u, A_LIVE_DRUM = 0x84a01528u,
    A_SHOWN_SYNTH = 0x11904704u, A_SHOWN_DRUM = 0x11904708u, A_DISK = 0x84d25bccu,
    A_SCREEN_UP = 0x848d2540u, A_TYPES = 0x11904714u, A_CASES = 0x848d2968u, A_NO_SCREEN = 0x8fc274c8u,
    A_MADE = 0x84ab3d98u, A_KNOBS = 0x849c14d0u,
    A_RECORDS_SYNTH = 0x080235dcu, A_RECORDS_DRUM = 0x0802377cu,
};

static void flag_synth(unsigned slot) { words[A_FLAG_SLOT] = slot; bytes[A_FLAG_SYNTH] = 1; }
static void flag_drum(unsigned slot) { words[A_FLAG_SLOT] = slot; bytes[A_FLAG_DRUM] = 1; }

// The consumer (0x8c0b1ef8) as the study read it: a flag set applies only the active instrument's slot that is both
// played and shown; the flags are cleared either way.
static void consumer() {
    unsigned slot = rd32(A_FLAG_SLOT), a = rd32(A_ACTIVE_A), b = rd32(A_ACTIVE_B);
    if (rd8(A_FLAG_SYNTH) && a == 0 && b == 0 && rd32(A_LIVE_SYNTH) == slot && rd32(A_SHOWN_SYNTH) == slot)
        events.push_back(format("stock applies synth %u", slot));
    if (rd8(A_FLAG_DRUM) && a == 1 && b == 1 && rd32(A_LIVE_DRUM) == slot && rd32(A_SHOWN_DRUM) == slot)
        events.push_back(format("stock applies drum %u", slot));
    bytes[A_FLAG_SYNTH] = 0;
    bytes[A_FLAG_DRUM] = 0;
}
static void wake() { ++wakes; }
static void screen() { events.push_back("screen"); }
static void apply_begin() { events.push_back("begin"); }
static void apply_state(unsigned a, unsigned b) { events.push_back(format("state %u %u", a, b)); }
static void apply_mode(unsigned m) { events.push_back(format("mode %u", m)); }
static unsigned voices_of[8];
static unsigned synth_voices(unsigned slot) { events.push_back(format("voices %u", slot)); return voices_of[slot & 7]; }
// A record's apply calls these eight through the base's call sites (the base table): the effect member's clear, the
// LFO member's clear and build, then the engine's build at the record's end. The module's, defined below.
extern "C" void op1f_sounds_synth_effect_clear(unsigned index);
extern "C" void op1f_sounds_drum_effect_clear(unsigned index);
extern "C" void op1f_sounds_synth_lfo_clear();
extern "C" void op1f_sounds_drum_lfo_clear();
extern "C" void op1f_sounds_synth_lfo_set(unsigned kind);
extern "C" void op1f_sounds_drum_lfo_set(unsigned kind);
extern "C" void op1f_sounds_synth_engine_set(unsigned type);
extern "C" void op1f_sounds_drum_engine_set(unsigned type);
static void synth_record_apply(unsigned address) {
    unsigned slot = (address - A_RECORDS_SYNTH) / 0x34u;
    events.push_back(format("apply synth %u", slot));
    voices_of[slot & 7] += 2;                              // the engine applied plays two voices more
    op1f_sounds_synth_effect_clear(0);
    op1f_sounds_synth_lfo_clear();
    op1f_sounds_synth_lfo_set(slot + 1);                   // a made-up LFO kind and engine type a slot
    op1f_sounds_synth_engine_set(10 + slot);
}
static void synth_voices_move(int d) { events.push_back(format("move %d", d)); }
static void synth_voices_done() { events.push_back("voices done"); }
static void drum_record_apply(unsigned address) {
    unsigned slot = (address - A_RECORDS_DRUM) / 0x34u;
    events.push_back(format("apply drum %u", slot));
    op1f_sounds_drum_effect_clear(0);
    op1f_sounds_drum_lfo_clear();
    op1f_sounds_drum_lfo_set(slot + 1);
    op1f_sounds_drum_engine_set(slot < 4 ? 9 : 10);         // the drum sampler or dbox
}
static void drum_done() { events.push_back("drum done"); }
static void apply_end() { events.push_back("end"); }
// The firmware's seven behind those call sites: the objects the audio plays, cleared or built.
static void effect_clear(unsigned index) { events.push_back(format("build: effect %u cleared", index)); }
static void synth_lfo_clear() { events.push_back("build: synth lfo cleared"); }
static void drum_lfo_clear() { events.push_back("build: drum lfo cleared"); }
static void synth_lfo_set(unsigned kind) { events.push_back(format("build: synth lfo %u", kind)); }
static void drum_lfo_set(unsigned kind) { events.push_back(format("build: drum lfo %u", kind)); }
static void synth_engine_set(unsigned type) { events.push_back(format("build: synth engine %u", type)); }
static void drum_engine_set(unsigned type) { events.push_back(format("build: drum engine %u", type)); }
static void voices_rest() { ++rests; events.push_back("rest"); }
static unsigned screen_of_type(unsigned type) {
    ++map_asked;
    if (type == 9 || type == 10 || type >= 16) { ++map_asked_none; return 86; }
    return 100 + type;                                    // a made-up page per type
}

#define STOCK_LOG stock_log
#define STOCK_POST_SYNTH post_synth
#define STOCK_POST_DRUM post_drum
#define STOCK_STRING_CTOR string_ctor
#define STOCK_FREE stock_free
#define STOCK_FILE_SIZE file_size
#define STOCK_CONSUMER consumer
#define STOCK_FLAG_SYNTH flag_synth
#define STOCK_FLAG_DRUM flag_drum
#define STOCK_WAKE wake
#define STOCK_SCREEN screen
#define STOCK_APPLY_BEGIN apply_begin
#define STOCK_APPLY_STATE apply_state
#define STOCK_APPLY_MODE apply_mode
#define STOCK_SYNTH_VOICES synth_voices
#define STOCK_SYNTH_RECORD_APPLY synth_record_apply
#define STOCK_SYNTH_VOICES_MOVE synth_voices_move
#define STOCK_SYNTH_VOICES_DONE synth_voices_done
#define STOCK_DRUM_RECORD_APPLY drum_record_apply
#define STOCK_DRUM_DONE drum_done
#define STOCK_APPLY_END apply_end
#define STOCK_EFFECT_CLEAR effect_clear
#define STOCK_SYNTH_LFO_CLEAR synth_lfo_clear
#define STOCK_DRUM_LFO_CLEAR drum_lfo_clear
#define STOCK_SYNTH_LFO_SET synth_lfo_set
#define STOCK_DRUM_LFO_SET drum_lfo_set
#define STOCK_SYNTH_ENGINE_SET synth_engine_set
#define STOCK_DRUM_ENGINE_SET drum_engine_set
#define STOCK_VOICES_REST voices_rest
#define STOCK_SCREEN_OF_TYPE screen_of_type
// The save's (base 55): the disk as `sizes`, the calls as events; the slow clock in its ticks (41.9 ms each); the
// keeps unit's answer for the slot's document (below 0: the slots file gave none).
static unsigned cycles, slow, calling = 1, documents_made, documents_freed;
static int document_answer = 2;
static std::string document_type[2];                // the keeps unit's answer of the slot's type, synth and drum
static std::map<const void*, std::string> json_texts;
static int json_write(const void* path, const void* document) {
    auto t = json_texts.find(document);
    std::string text = t == json_texts.end() ? std::string("document") : t->second;
    sizes[string_text(path)] = t == json_texts.end() ? 120 : (int)text.size();
    contents[string_text(path)] = text;
    events.push_back(format("json write %s", string_text(path).c_str()));
    step_keep();
    return 1;
}
// The JSON values the original_folder's decision reads (module/build_b55_folder.h): sixteen bytes, the kind byte at +4
// as the keeps unit's kind_of reads it; an object's members and a value's text kept beside, by the value's address.
enum { KIND_NULL = 0, KIND_STRING = 4, KIND_LIST = 6, KIND_OBJECT = 7 };
static std::map<const void*, std::map<std::string, unsigned*>> json_members;
static std::map<const void*, std::vector<unsigned*>> json_lists;
static std::vector<unsigned*> json_made;
static void json_destroy(void* value) { ++documents_freed; json_texts.erase(value); json_members.erase(value); json_lists.erase(value); }
static int file_rename(const char* from, const char* to) {
    auto f = sizes.find(from);
    if (f == sizes.end() || rename_fails) return 0;
    if (!rename_replaces && sizes.count(to) && std::string(from) != to) {
        events.push_back(format("rename refused %s %s", from, to));
        return 0;
    }
    sizes[to] = f->second;
    sizes.erase(f);
    if (contents.count(from)) contents[to] = contents[from]; else contents.erase(to);
    contents.erase(from);
    events.push_back(format("rename %s %s", from, to));
    step_keep();
    return 1;
}
static int file_remove(const char* path) {
    events.push_back(format("remove %s", path));
    contents.erase(path);
    int gone = sizes.erase(path) ? 0 : -1;
    step_keep();
    return gone;
}
static int make_folders(const char* path) { events.push_back(format("make %s", path)); return 1; }
static void file_copy(const void* to, const void* from) {
    events.push_back(format("copy %s %s", string_text(from).c_str(), string_text(to).c_str()));
    auto f = sizes.find(string_text(from));
    if (f != sizes.end()) {
        sizes[string_text(to)] = f->second;
        if (contents.count(string_text(from))) contents[string_text(to)] = contents[string_text(from)];
    }
    cycles += 4000;
    step_keep();
}
#define STOCK_JSON_WRITE json_write
#define STOCK_JSON_DESTROY json_destroy
#define STOCK_RENAME file_rename
#define STOCK_FILE_REMOVE file_remove
#define STOCK_MAKE_FOLDERS make_folders
#define STOCK_FILE_COPY file_copy
#define CYCLES_NOW() (cycles)
#define SLOW_NOW() (slow)
#define RD32(a) rd32((unsigned)(a))
#define RD8(a) rd8((unsigned)(a))
#define MASK_OFF(mask) ((void)((mask) = 0))
#define MASK_ON(mask) ((void)(mask))
#define BARRIER() ((void)0)

#include "../../../module/build_b55_sounds.cpp"

// The base's op1f_path: folder 0 of a card is user/pf/tp/, every other one is no folder of the card's.
extern "C" int op1f_path(const Op1fCard* card, unsigned folder, const char* name, char* out, unsigned room) {
    (void)card;
    if (folder != 0) return OP1F_NO_FOLDER;
    std::string p = std::string("user/pf/tp/") + name;
    if (p.size() + 1 > room) return OP1F_TOO_LARGE;
    memcpy(out, p.c_str(), p.size() + 1);
    return (int)p.size();
}

// The tape write's turn (base 72), called at the end of every key turn: its own harness tests it.
static int tape_write_turns;
extern "C" void op1f_tape_write_turn(void) { ++tape_write_turns; }
extern "C" void op1f_tape_asks_turn(void) {}               // and behind it a pack's ask for a tape: its own harness too
extern "C" void op1f_map_turn(void) {}                     // base 84: its own harness too
extern "C" void op1f_tape_controls_turn(void) {}           // the tape's controls for a pack, the last: its own harness too

// The base's cards and keeps units, for the save: the card's place 0, its frame function called while `calling` is 1.
extern "C" u32 op1f_cards_calling() { return calling; }
extern "C" int op1f_cards_slot(const Op1fCard* card) { (void)card; return 0; }
extern "C" int op1f_keeps_sound_document(u32 host, u32 slot, void* json, char* type, u32 room) {
    (void)json;
    ++documents_made;
    events.push_back(format("document %u %u", host, slot));
    if (room) type[0] = 0;
    if (document_answer >= 0 && room) snprintf(type, room, "%s", document_type[host & 1].c_str());
    return document_answer;
}

// Base 58: the keeps unit's set: the stock slots files modelled as eight documents each (`stock_slots`, their types in
// `stock_types`), each written with the base's members as "<document>+m"; one read counted a call.
static std::vector<std::string> stock_slots[2], stock_types[2];
static unsigned sets_read, sets_parsed_whole;
static bool stock_unread;
extern "C" int op1f_keeps_sound_set(u32 host, void* json, char* types, u32 room) {
    ++sets_read;
    ++sets_parsed_whole;
    events.push_back(format("set read %u", host));
    if (types && room) for (unsigned s = 0; s < 8; ++s) types[s * room] = 0;
    if (stock_unread || host > 1) return -1;
    std::string text = "[";
    for (size_t i = 0; i < stock_slots[host].size(); ++i) {
        text += (i ? "," : "") + stock_slots[host][i] + "+m";
        if (types && room && i < 8) snprintf(types + i * room, room, "%s", stock_types[host][i].c_str());
    }
    if (json) json_texts[json] = text + "]";
    return (int)stock_slots[host].size();
}
// Base 79: the same in parts, the read of the file's bytes (one read counted, a read with no list, for the types, in
// types_read; the text the stock slots joined, with white space around each element, or `set_text_given` when a case
// gives one; a list made when one is given) and one element
// a call (one parse counted, its text trimmed and given "+m" below eight; a text holding BAD does not parse); the
// list's text kept as json_texts.
static std::map<const void*, std::vector<std::string>> set_lists;
static unsigned sets_put;
static std::string set_text_given;
static unsigned types_read;
extern "C" int op1f_keeps_set_text(u32 host, void* list, void* text) {
    if (list) {
        ++sets_read;
        events.push_back(format("set read %u", host));
        set_lists[list].clear();
        json_texts[list] = "[]";
    } else {
        ++types_read;
        events.push_back(format("types read %u", host));
    }
    if (stock_unread || host > 1) return -1;
    std::string t = set_text_given;
    if (t.empty()) {
        t = "[\n";
        for (size_t i = 0; i < stock_slots[host].size(); ++i) t += std::string(i ? ",\n" : "") + "  " + stock_slots[host][i];
        t += "\n]\n";
    }
    if (*(unsigned*)((unsigned char*)text + 0x18) >= 16u) free(*(char**)((unsigned char*)text + 4));
    string_ctor(text, t.c_str());
    *(unsigned*)((unsigned char*)text + 0x14) = (unsigned)t.size();
    return (int)t.size();
}
extern "C" int op1f_keeps_set_element(u32 host, void* list, u32 index, void* element, char* type, u32 room) {
    ++sets_put;
    std::string t = string_text(element);
    size_t a = t.find_first_not_of(" \t\r\n"), b = t.find_last_not_of(" \t\r\n");
    t = a == std::string::npos ? std::string() : t.substr(a, b - a + 1);
    events.push_back(format("set element %u %u %s", host, index, t.c_str()));
    if (type && room) type[0] = 0;
    if (t.empty() || t.find("BAD") != std::string::npos) return -1;
    std::vector<std::string>& l = set_lists[list];
    l.push_back(t + (index < 8 ? "+m" : ""));
    std::string text = "[";
    for (size_t i = 0; i < l.size(); ++i) text += (i ? "," : "") + l[i];
    json_texts[list] = text + "]";
    if (type && room && host < 2 && index < stock_types[host].size()) snprintf(type, room, "%s", stock_types[host][index].c_str());
    return index < 8 ? 1 : 0;
}

// Base 58: the keeps unit's read of a set's element type: the sets of a pack's folder modelled as their elements' types
// (`set_types`, "(none)" an element that is not an object); one read counted a call.
static std::map<std::string, std::vector<std::string>> set_types;
static unsigned set_type_reads;
extern "C" int op1f_keeps_set_type(const char* path, u32 slot, char* type, u32 room) {
    ++set_type_reads;
    if (type && room) type[0] = 0;
    auto f = set_types.find(path);
    if (f == set_types.end() || slot >= f->second.size() || f->second[slot] == "(none)") return -1;
    if (type && room) snprintf(type, room, "%s", f->second[slot].c_str());
    return 1;
}

// ---------------------------------------------------------------- the original_folder's decision, as the keeps unit
// takes it in (module/build_r6b_keeps.cpp: the list jobs' read, L1 and L3, and their put, L2 and L4)

static unsigned json_kind(const void* v) { return ((const unsigned char*)v)[4]; }
#define kind_of json_kind
static int json_has(const void* v, const char* key) {
    auto f = json_members.find(v);
    return f != json_members.end() && f->second.count(key) ? 1 : 0;
}
static const void* json_member(const void* v, const char* key) {
    auto f = json_members.find(v);
    if (f == json_members.end() || !f->second.count(key)) return nullptr;
    return f->second[key];
}
static const char* json_cstring(const void* v) {
    auto f = json_texts.find(v);
    return f == json_texts.end() ? nullptr : f->second.c_str();
}
static unsigned* json_value(unsigned kind) {
    unsigned* v = new unsigned[4]();
    ((unsigned char*)v)[4] = (unsigned char)kind;
    json_made.push_back(v);
    return v;
}
static void* json_place(void* v, const char* key) {
    std::map<std::string, unsigned*>& m = json_members[v];
    if (!m.count(key)) m[key] = json_value(KIND_NULL);
    return m[key];
}
static void json_text(void* v, const char* text) {
    memset(v, 0, 16);
    ((unsigned char*)v)[4] = KIND_STRING;
    json_texts[v] = text;
}
static unsigned json_assign(void* to, const void* from) {
    if (to == from) return 0;
    std::map<std::string, unsigned*> members;
    std::vector<unsigned*> list;
    if (json_members.count(from)) members = json_members[from];
    if (json_lists.count(from)) list = json_lists[from];
    memcpy(to, from, 16);
    json_members.erase(to);
    json_lists.erase(to);
    if (!members.empty() || ((const unsigned char*)from)[4] == KIND_OBJECT) json_members[to] = members;
    if (!list.empty()) json_lists[to] = list;
    auto f = json_texts.find(from);
    if (f != json_texts.end()) json_texts[to] = f->second;
    else json_texts.erase(to);
    events.push_back(format("assign %s", f == json_texts.end() ? "" : f->second.c_str()));
    return 0;
}
#define STOCK_JSON_HAS json_has
#define STOCK_JSON_MEMBER json_member
#define STOCK_JSON_CSTRING json_cstring
#define STOCK_JSON_PLACE json_place
#define STOCK_JSON_TEXT json_text
#define STOCK_JSON_ASSIGN json_assign
// Base 58: a list's size and element, and a value made of a kind.
static unsigned json_size(const void* v) { auto f = json_lists.find(v); return f == json_lists.end() ? 0u : (unsigned)f->second.size(); }
static unsigned json_null[4];
static const void* json_element(const void* v, unsigned i) {
    auto f = json_lists.find(v);
    return f == json_lists.end() || i >= f->second.size() ? (const void*)json_null : (const void*)f->second[i];
}
static void json_make(void* v, int kind) { memset(v, 0, 16); ((unsigned char*)v)[4] = (unsigned char)kind; }
#define STOCK_JSON_SIZE json_size
#define STOCK_JSON_ELEMENT json_element
#define STOCK_JSON_MAKE json_make

#include "../../../module/build_b55_folder.h"

// A sound file's document: an object, with `original_folder` a text when `folder` is given (or a number when `number`).
static unsigned* json_document(const char* folder, bool number = false) {
    unsigned* d = json_value(KIND_OBJECT);
    json_members[d];
    if (folder || number) {
        unsigned* m = json_value(number ? 1u : (unsigned)KIND_STRING);
        if (!number) json_texts[m] = folder;
        json_members[d]["original_folder"] = m;
    }
    return d;
}
static std::string folder_of(const void* d) {
    const void* m = json_member(d, "original_folder");
    if (m == nullptr) return "(none)";
    const char* t = json_kind(m) == KIND_STRING ? json_cstring(m) : nullptr;
    return t ? t : "(not a text)";
}
// The list job as the study read it: its read of the file, then the member set to the path's last folder, then the put.
static std::string list_job(unsigned host, const char* path, unsigned* document, int ok = 1) {
    list_folder_take(host, path, ok, document);
    std::string p = path, last = p.substr(0, p.rfind('/'));
    last = last.substr(last.rfind('/') + 1);
    void* place = json_place(document, "original_folder");
    unsigned text[4];
    json_text(text, last.c_str());
    json_assign(place, text);
    json_texts.erase(text);
    list_folder_put(host, document);
    return folder_of(document);
}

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

static std::string joined(const std::vector<std::string>& v) {
    std::string out;
    for (const std::string& s : v) out += (out.empty() ? "" : " | ") + s;
    return out;
}

// The events that name an apply or a post, in order.
static std::vector<std::string> picked(const char* head) {
    std::vector<std::string> out;
    size_t n = strlen(head);
    for (const std::string& e : events)
        if (e.compare(0, n, head) == 0) out.push_back(e);
    return out;
}

static void fresh(const char* name) {
    now_case = name;
    memset(&sounds, 0, sizeof sounds);
    words.clear();
    bytes.clear();
    events.clear();
    lines.clear();
    sizes.clear();
    contents.clear();
    rename_replaces = true;
    rename_fails = false;
    steps_kept = false;
    steps.clear();
    stock_unread = false;
    sets_read = 0;
    sets_parsed_whole = 0;
    types_read = 0;
    sets_put = 0;
    set_lists.clear();
    set_text_given.clear();
    documents_made = documents_freed = 0;
    set_types.clear();
    set_type_reads = 0;
    memset(voices_of, 0, sizeof voices_of);
    wakes = frees = rests = map_asked = map_asked_none = 0;
    slow = 1000;
    document_answer = 2;
    document_type[0] = "fm";                                          // types with no recording, unless a case says
    document_type[1] = "dbox";
    for (unsigned t = 0; t < 16; ++t) words[A_CASES + 4 * t] = t == 9 || t == 10 ? (unsigned)A_NO_SCREEN : 0x8fc27500u + 8 * t;
    op1f_sounds_frame();                                              // two frames with no list job: every slot clear
    op1f_sounds_frame();
    wakes = 0;
    size_asks = 0;
}

// The frames of the display thread, `n` of them.
static void frames(unsigned n) {
    for (unsigned i = 0; i < n; ++i) op1f_sounds_frame();
}

static const Op1fCard* const CARD = nullptr;

// A job of the list as the unit reads it: its path's string at +8 (the characters at +0xc, the room at +0x20).
struct Job { unsigned char b[0x40]; std::string heap; };
static void job_make(Job& j, const std::string& path) {
    memset(j.b, 0, sizeof j.b);
    j.heap = path;
    if (path.size() < 16) {
        memcpy(j.b + 0xc, path.c_str(), path.size() + 1);
        *(unsigned*)(j.b + 0x20) = 15;
    } else {
        *(const char**)(j.b + 0xc) = j.heap.c_str();
        *(unsigned*)(j.b + 0x20) = (unsigned)path.size();
    }
}

static void set_active(unsigned drum) { words[A_ACTIVE_A] = drum; words[A_ACTIVE_B] = drum; }

// ---------------------------------------------------------------- the queue

static void queue_cases() {
    fresh("queue");
    sizes["user/pf/tp/pad.json"] = 900;
    sizes["user/pf/tp/kit.json"] = 900;
    int got = op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3);
    check("queue: a request answers 1 and wakes the key loop", got == 1 && wakes == 1, format("%d, %u wakes", got, wakes));
    check("queue: nothing posted before the key turn", picked("post").empty(), joined(events));
    unsigned held = 1;
    for (unsigned i = 0; i < 15; ++i) held += op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, i & 7) == 1;
    int seventeenth = op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 1);
    check("queue: sixteen held, the seventeenth answers 0", held == 16 && seventeenth == 0, format("%u held, %d", held, seventeenth));
    op1f_sounds_key_turn();
    check("queue: the sixteen posted at the key turn, each text freed once", picked("post").size() == 16 && frees == 16,
          format("%zu posts, %u frees", picked("post").size(), frees));
    check("queue: room again once posted", op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 1) == 1);

    fresh("queue refusals");
    sizes["user/pf/tp/pad.json"] = 900;
    std::string long_name(35, 'a'), longest(34, 'a');
    sizes["user/pf/tp/" + longest + ".json"] = 1;
    bool names = op1f_sound_load(CARD, 0, "", OP1F_KEEP_SYNTH, 0) < 0 && op1f_sound_load(CARD, 0, ".pad", OP1F_KEEP_SYNTH, 0) < 0
        && op1f_sound_load(CARD, 0, "a/b/c", OP1F_KEEP_SYNTH, 0) < 0 && op1f_sound_load(CARD, 0, "p\x01", OP1F_KEEP_SYNTH, 0) < 0
        && op1f_sound_load(CARD, 0, long_name.c_str(), OP1F_KEEP_SYNTH, 0) < 0 && op1f_sound_load(CARD, 0, nullptr, OP1F_KEEP_SYNTH, 0) < 0;
    check("queue: a bad name refused below 0, thirty-four characters taken",
          names && op1f_sound_load(CARD, 0, longest.c_str(), OP1F_KEEP_SYNTH, 0) == 1);
    check("queue: a bad slot refused below 0", op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 8) < 0);
    check("queue: a bad kind refused below 0", op1f_sound_load(CARD, 0, "pad", 0, 0) < 0 && op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_TAPE, 0) < 0
          && op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH | OP1F_KEEP_DRUM, 0) < 0);
    check("queue: a missing file refused below 0", op1f_sound_load(CARD, 0, "none", OP1F_KEEP_SYNTH, 0) == OP1F_NO_FILE);
    check("queue: a folder not the card's refused below 0", op1f_sound_load(CARD, 4, "pad", OP1F_KEEP_SYNTH, 0) == OP1F_NO_FOLDER);
    unsigned before = sounds.in;
    words[A_DISK] = 1;
    int open = op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 0);
    check("queue: the disk mode open answers 0, nothing queued", open == 0 && sounds.in == before, format("%d", open));

    fresh("queue posts");
    sizes["user/pf/tp/pad.json"] = 900;
    sizes["user/pf/tp/kit.json"] = 900;
    set_active(0);
    words[A_LIVE_SYNTH] = 2;
    op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 5);
    op1f_sound_load(CARD, 0, "kit", OP1F_KEEP_DRUM, 1);
    op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 2);
    words[A_DISK] = 1;
    op1f_sounds_key_turn();
    check("queue: none posted while the disk mode is open", picked("post").empty(), joined(events));
    words[A_DISK] = 0;
    op1f_sounds_key_turn();
    std::vector<std::string> want = { "post synth 5 user/pf/tp/pad.json", "post drum 1 user/pf/tp/kit.json", "post synth 2 user/pf/tp/pad.json" };
    check("queue: posted oldest first, each to its kind's poster with the folder's path", picked("post") == want, joined(picked("post")));
    check("voices: put to rest after a synth post onto the slot the voices play, after no other post",
          rests == 1 && events.size() >= 4 && events[2] == "post synth 2 user/pf/tp/pad.json" && events[3] == "rest", joined(events));
    events.clear();
    op1f_sounds_key_turn();
    check("queue: nothing posted twice", picked("post").empty(), joined(events));
}

// ---------------------------------------------------------------- the applies

static void listed(unsigned kind, unsigned slot, const char* path) {
    Job j;
    job_make(j, path);
    if (kind == DRUM) op1f_sounds_flag_drum(slot, j.b);
    else op1f_sounds_flag_synth(slot, j.b);
}

static void apply_cases() {
    fresh("flags");
    listed(SYNTH, 4, "user/pf/tp/pad.json");
    check("apply: a job of ours lists its slot, the firmware's flag set as before",
          sounds.flagged[SYNTH][4] == 1 && rd8(A_FLAG_SYNTH) == 1 && rd32(A_FLAG_SLOT) == 4);
    listed(DRUM, 6, "user/drum/kit.json");
    listed(SYNTH, 1, "user/synth/x.json");
    check("apply: a job not of ours lists nothing, the firmware's flag set as before",
          sounds.flagged[DRUM][6] == 0 && sounds.flagged[SYNTH][1] == 0 && rd8(A_FLAG_DRUM) == 1 && rd32(A_FLAG_SLOT) == 1);

    fresh("bracket");
    set_active(0);
    words[A_LIVE_SYNTH] = 7;
    words[A_SHOWN_SYNTH] = 7;
    listed(SYNTH, 3, "user/pf/tp/pad.json");
    bytes[A_FLAG_SYNTH] = 0;                                  // the firmware's consumer has had its turn
    listed(DRUM, 2, "user/pf/tp/kit.json");
    bytes[A_FLAG_DRUM] = 0;
    events.clear();
    op1f_sounds_key_turn();
    std::vector<std::string> want = { "begin", "state 0 2", "mode 1", "apply drum 2", "rest", "mode 0", "end",
                                      "begin", "state 0 2", "mode 1", "voices 3", "apply synth 3", "voices 3", "voices done",
                                      "mode 0", "end" };
    check("apply: each listed slot applied in the firmware's bracket", events == want, joined(events));
    events.clear();
    op1f_sounds_key_turn();
    check("apply: nothing applied again at the next turn", picked("apply").empty() && picked("begin").empty(), joined(events));

    fresh("order synth active");
    set_active(0);
    words[A_LIVE_SYNTH] = 2;
    words[A_SHOWN_SYNTH] = 2;
    words[A_LIVE_DRUM] = 3;
    words[A_SHOWN_DRUM] = 3;
    listed(SYNTH, 2, "user/pf/tp/a.json");
    listed(SYNTH, 5, "user/pf/tp/b.json");
    listed(DRUM, 3, "user/pf/tp/c.json");
    listed(DRUM, 1, "user/pf/tp/d.json");
    events.clear();
    op1f_sounds_key_turn();
    want = { "apply drum 1", "apply drum 3", "apply synth 5", "apply synth 2" };
    check("apply: the instrument not active first, the active one's playing slot last", picked("apply") == want, joined(picked("apply")));
    listed(SYNTH, 5, "user/pf/tp/b.json");
    listed(DRUM, 1, "user/pf/tp/d.json");
    events.clear();
    op1f_sounds_key_turn();
    check("apply: the screen asked only when the active instrument's shown slot is applied",
          picked("apply").size() == 2 && picked("screen").empty(), joined(events));

    fresh("order drum active");
    set_active(1);
    words[A_LIVE_SYNTH] = 2;
    words[A_LIVE_DRUM] = 0;
    words[A_SHOWN_DRUM] = 0;
    listed(DRUM, 0, "user/pf/tp/a.json");
    listed(DRUM, 4, "user/pf/tp/b.json");
    listed(SYNTH, 2, "user/pf/tp/c.json");
    events.clear();
    op1f_sounds_key_turn();
    want = { "apply synth 2", "apply drum 4", "apply drum 0" };
    check("apply: with the drum active, the synth first and the drum's playing slot last", picked("apply") == want, joined(picked("apply")));
    check("apply: the screen asked once, after the applies, when the shown slot was applied",
          !events.empty() && events.back() == "screen" && picked("screen").size() == 1, joined(events));

    fresh("stock's own");
    set_active(0);
    words[A_LIVE_SYNTH] = 3;
    words[A_SHOWN_SYNTH] = 3;
    listed(SYNTH, 3, "user/pf/tp/pad.json");                 // flag still set: the consumer applies it this pass
    events.clear();
    op1f_sounds_key_turn();
    check("apply: a slot the firmware's consumer applied this pass is skipped",
          picked("stock applies") == std::vector<std::string>{ "stock applies synth 3" } && picked("apply").empty(), joined(events));
    check("apply: the screen left to the firmware when its consumer applied the shown slot", picked("screen").empty(), joined(events));
    listed(SYNTH, 3, "user/pf/tp/pad.json");
    bytes[A_FLAG_SYNTH] = 0;                                  // the next flag lost to another's: the base applies it
    events.clear();
    op1f_sounds_key_turn();
    check("apply: a slot whose flag the consumer lost applied by the base, the screen asked",
          picked("apply") == std::vector<std::string>{ "apply synth 3" } && picked("screen").size() == 1, joined(events));

    fresh("twice");
    set_active(0);
    words[A_LIVE_SYNTH] = 0;
    listed(SYNTH, 6, "user/pf/tp/a.json");
    listed(SYNTH, 6, "user/pf/tp/b.json");
    bytes[A_FLAG_SYNTH] = 0;
    events.clear();
    op1f_sounds_key_turn();
    check("apply: a slot flagged twice before the turn applied once", picked("apply") == std::vector<std::string>{ "apply synth 6" }, joined(events));
    check("apply: its line said", lines.size() == 1 && lines.back().find("sounds: 0 posted (none), 2 applied (synth 6), the screen asked: 0") != std::string::npos,
          joined(lines));

    // The objects the audio plays (one pool for both instruments): a record's apply of a slot that is not the built
    // slot of the instrument that plays clears and builds nothing (build_passed); that slot's apply clears and builds
    // as the firmware's own apply does; outside the base's applies every call goes through.
    fresh("live kept, synth plays");
    set_active(0);
    words[A_LIVE_SYNTH] = 2;
    words[A_SHOWN_SYNTH] = 2;
    words[A_LIVE_DRUM] = 0;
    words[A_SHOWN_DRUM] = 0;
    listed(DRUM, 0, "user/pf/tp/kit.json");
    bytes[A_FLAG_DRUM] = 0;
    events.clear();
    op1f_sounds_key_turn();
    want = { "begin", "state 0 2", "mode 1", "apply drum 0", "rest", "mode 0", "end" };
    check("live: the drum's built slot applied while the synth plays: its clears and builds passed by, no drum end, the synth's voices put to rest",
          events == want, joined(events));
    listed(SYNTH, 5, "user/pf/tp/lead.json");
    bytes[A_FLAG_SYNTH] = 0;
    events.clear();
    op1f_sounds_key_turn();
    check("live: another synth slot applied while the synth plays, nothing cleared or built over its built slot",
          picked("build").empty() && picked("apply").size() == 1 && picked("move").empty() && picked("voices done").size() == 1, joined(events));
    listed(SYNTH, 2, "user/pf/tp/pad.json");
    bytes[A_FLAG_SYNTH] = 0;
    events.clear();
    op1f_sounds_key_turn();
    want = { "build: effect 0 cleared", "build: synth lfo cleared", "build: synth lfo 3", "build: synth engine 12" };
    check("live: the built slot of the instrument that plays applied, cleared and built as the firmware's own apply does",
          picked("build") == want && picked("apply").size() == 1 && picked("move").size() == 1 && picked("voices done").size() == 1 && picked("rest").empty(), joined(events));

    fresh("live kept, drum plays");
    set_active(1);
    words[A_LIVE_SYNTH] = 1;
    words[A_SHOWN_SYNTH] = 1;
    words[A_LIVE_DRUM] = 3;
    words[A_SHOWN_DRUM] = 3;
    listed(SYNTH, 1, "user/pf/tp/pad.json");
    bytes[A_FLAG_SYNTH] = 0;
    listed(DRUM, 5, "user/pf/tp/kit.json");
    bytes[A_FLAG_DRUM] = 0;
    listed(DRUM, 3, "user/pf/tp/kit2.json");
    bytes[A_FLAG_DRUM] = 0;
    events.clear();
    op1f_sounds_key_turn();
    want = { "build: effect 0 cleared", "build: drum lfo cleared", "build: drum lfo 4", "build: drum engine 9" };
    check("live: the synth's built slot and another drum slot applied while the drum plays, passed by; the drum's built slot built",
          picked("build") == want && picked("apply").size() == 3, joined(events));
    check("live: the synth's slot applied while the drum plays, none of the synth's steps on the held notes, nothing put to rest",
          picked("voices").empty() && picked("move").empty() && picked("rest").empty() && picked("drum done").size() == 2, joined(events));

    fresh("live, the firmware's own");
    set_active(0);
    words[A_LIVE_SYNTH] = 2;
    events.clear();
    op1f_sounds_synth_effect_clear(0);
    op1f_sounds_drum_effect_clear(1);
    op1f_sounds_drum_lfo_clear();
    op1f_sounds_drum_lfo_set(4);
    op1f_sounds_drum_engine_set(10);
    op1f_sounds_synth_lfo_clear();
    op1f_sounds_synth_lfo_set(1);
    op1f_sounds_synth_engine_set(12);
    want = { "build: effect 0 cleared", "build: effect 1 cleared", "build: drum lfo cleared", "build: drum lfo 4", "build: drum engine 10",
             "build: synth lfo cleared", "build: synth lfo 1", "build: synth engine 12" };
    check("live: outside the base's applies (the firmware's own) every clear and build goes through", events == want, joined(events));

    // Between two instruments or two slots the audio builds the sound it goes to: the listed slots wait, and the frame
    // wakes the key loop for them.
    fresh("settled");
    set_active(0);
    words[A_ACTIVE_B] = 1;                                    // the keys on the drum, the audio not yet
    words[A_LIVE_SYNTH] = 2;
    words[A_SHOWN_SYNTH] = 2;
    listed(DRUM, 4, "user/pf/tp/kit.json");
    bytes[A_FLAG_DRUM] = 0;
    events.clear();
    op1f_sounds_key_turn();
    wakes = 0;
    op1f_sounds_frame();
    check("settled: between two instruments nothing applied, the frame wakes the key loop", picked("apply").empty() && wakes == 1,
          format("%u wakes: ", wakes) + joined(events));
    set_active(1);
    words[A_LIVE_DRUM] = 0;
    words[A_SHOWN_DRUM] = 3;                                  // on the drum, its slot 3 shown, the audio still on slot 0
    events.clear();
    op1f_sounds_key_turn();
    check("settled: between two slots nothing applied", picked("apply").empty(), joined(events));
    words[A_LIVE_DRUM] = 3;
    events.clear();
    op1f_sounds_key_turn();
    wakes = 0;
    op1f_sounds_frame();
    op1f_sounds_frame();
    check("settled: once the unit stands on one slot, applied; no wake asked for it after", picked("apply") == std::vector<std::string>{ "apply drum 4" } && wakes == 0,
          format("%u wakes: ", wakes) + joined(events));
}

// ---------------------------------------------------------------- the batch's line

static void batch_cases() {
    fresh("batch");
    sizes["user/pf/tp/pad.json"] = 900;
    sizes["user/pf/tp/kit.json"] = 900;
    set_active(0);
    words[A_LIVE_SYNTH] = 2;
    words[A_SHOWN_SYNTH] = 2;
    op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 5);
    op1f_sound_load(CARD, 0, "kit", OP1F_KEEP_DRUM, 1);
    op1f_sounds_key_turn();
    op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 2);          // a load queued after the first posts joins them
    op1f_sounds_key_turn();
    listed(SYNTH, 5, "user/pf/tp/pad.json");                       // the jobs end one at a time, a turn after each
    op1f_sounds_key_turn();
    listed(DRUM, 1, "user/pf/tp/kit.json");
    op1f_sounds_key_turn();
    check("line: no line while a batch waits on its jobs", lines.empty(), joined(lines));
    listed(SYNTH, 2, "user/pf/tp/pad.json");                       // the shown slot: the firmware's consumer applies it
    op1f_sounds_key_turn();
    op1f_sounds_key_turn();
    check("line: one line a batch, its posts and applies with their slots, the firmware's apply counted",
          lines.size() == 1 && lines[0].find("sounds: 3 posted (synth 2 5, drum 1), 3 applied (synth 2 5, drum 1), the screen asked: 0") != std::string::npos
          && picked("stock applies") == std::vector<std::string>{ "stock applies synth 2" }, joined(lines));

    lines.clear();
    set_active(1);
    words[A_LIVE_DRUM] = 4;
    words[A_SHOWN_DRUM] = 4;
    op1f_sound_load(CARD, 0, "kit", OP1F_KEEP_DRUM, 4);
    op1f_sounds_key_turn();
    listed(DRUM, 4, "user/pf/tp/kit.json");
    bytes[A_FLAG_DRUM] = 0;                                   // the firmware's consumer has had its turn
    op1f_sounds_key_turn();
    check("line: the screen requests of a batch counted", lines.size() == 1
          && lines[0].find("sounds: 1 posted (drum 4), 1 applied (drum 4), the screen asked: 1") != std::string::npos, joined(lines));

    fresh("batch held");
    sizes["user/pf/tp/pad.json"] = 900;
    for (unsigned i = 0; i < 16; ++i) op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, i & 7);
    op1f_sounds_key_turn();                                         // sixteen jobs that never flag (files they could not read)
    op1f_sounds_key_turn();
    bool held = lines.empty();
    op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3);
    op1f_sounds_key_turn();
    check("line: a batch whose jobs never ended said as it stands at the seventeenth post", held && lines.size() == 1
          && lines[0].find("sounds: 16 posted (synth 0 1 2 3 4 5 6 7), 0 applied (none), the screen asked: 0") != std::string::npos, joined(lines));
    listed(SYNTH, 3, "user/pf/tp/pad.json");
    bytes[A_FLAG_SYNTH] = 0;
    op1f_sounds_key_turn();
    check("line: the next batch its own line", lines.size() == 2 && lines[1].find("sounds: 1 posted (synth 3), 1 applied (synth 3)") != std::string::npos,
          joined(lines));
}

// ---------------------------------------------------------------- the recording's path

static void raw_cases() {
    fresh("recording");
    unsigned char stock[0x1c] = { 0 };
    Job j;
    job_make(j, "user/pf/tp/a long pad name.json");
    const void* got = op1f_sounds_raw_synth(j.b, (const FwString*)stock);
    check("recording: a job of ours loads <name>.raw beside its file",
          got != stock && string_text(got) == "user/pf/tp/a long pad name.raw" && *(const unsigned*)((const unsigned char*)got + 0x14) == 30,
          got == stock ? std::string("stock's") : string_text(got));
    job_make(j, "user/pf/tp/kit.json");
    got = op1f_sounds_raw_drum(j.b, (const FwString*)stock);
    check("recording: the drum job's too", got != stock && string_text(got) == "user/pf/tp/kit.raw", got == stock ? std::string("stock's") : string_text(got));
    job_make(j, "user/pf/a.json");                                    // under sixteen: the job's string holds it inline
    got = op1f_sounds_raw_synth(j.b, (const FwString*)stock);
    check("recording: a path held inline read as one", got != stock && string_text(got) == "user/pf/a.raw", got == stock ? std::string("stock's") : string_text(got));
    job_make(j, "user/synth/pad/x.json");
    check("recording: stock's path for a job not of ours", op1f_sounds_raw_synth(j.b, (const FwString*)stock) == (const void*)stock);
    job_make(j, "user/drum/kit.json");
    check("recording: stock's path for a drum job not of ours", op1f_sounds_raw_drum(j.b, (const FwString*)stock) == (const void*)stock);
    job_make(j, "user/pf/tp/pad.aif");
    check("recording: stock's path for a job of ours not ending in .json", op1f_sounds_raw_synth(j.b, (const FwString*)stock) == (const void*)stock);
    check("recording: stock's path with no job", op1f_sounds_raw_synth(nullptr, (const FwString*)stock) == (const void*)stock);

    // The copy into the slot's own file, after the load (module/build_b55_sounds.s, CS and CD): the stubs hand the
    // job and the copy's own source string, which still holds the path the job made, to the same functions.
    fresh("copy");
    unsigned char source[0x1c] = { 0 };
    string_ctor(source, "user/synth/tp/a long pad name.aif");
    job_make(j, "user/pf/tp/a long pad name.json");
    const void* loaded = op1f_sounds_raw_synth(j.b, (const FwString*)stock);
    std::string loaded_text = string_text(loaded);
    got = op1f_sounds_raw_synth(j.b, (const FwString*)source);
    check("copy: a job the base posted copies from the recording it loaded, <name>.raw beside its file",
          got != source && string_text(got) == "user/pf/tp/a long pad name.raw" && loaded_text == string_text(got),
          got == source ? std::string("stock's") : string_text(got));
    job_make(j, "user/pf/tp/kit.json");
    got = op1f_sounds_raw_drum(j.b, (const FwString*)source);
    check("copy: the drum job's too", got != source && string_text(got) == "user/pf/tp/kit.raw", got == source ? std::string("stock's") : string_text(got));
    job_make(j, "user/synth/pad/x.json");
    bool synth_stock = op1f_sounds_raw_synth(j.b, (const FwString*)source) == (const void*)source;
    job_make(j, "user/drum/kit.json");
    check("copy: stock's source for every job the base did not post", synth_stock
          && op1f_sounds_raw_drum(j.b, (const FwString*)source) == (const void*)source
          && op1f_sounds_raw_drum(nullptr, (const FwString*)source) == (const void*)source);
    job_make(j, "user/pf/a.json");                                    // a short one: the copy reads +4 by the room at +0x18
    got = op1f_sounds_raw_drum(j.b, (const FwString*)source);
    unsigned room = got == source ? 0u : *(const unsigned*)((const unsigned char*)got + 0x18);
    check("copy: a short path's source read as a pointer by its room", got != source && room >= 16u && string_text(got) == "user/pf/a.raw",
          format("room %u", room));
    free(*(char**)(source + 4));
}

// ---------------------------------------------------------------- the save

static void save_cases() {
    fresh("save");
    calling = 1;
    documents_made = documents_freed = 0;
    document_type[0] = "sampler";
    sizes["user/audio/synth/synth_3.raw"] = 5000;
    int a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("save: written, answers 1", a == 1, format("%d", a));
    check("save: the json through the temporary file renamed over the pack's",
          sizes.count("user/pf/tp/pad.json") && !sizes.count("tmp/op1f_sound.json") && documents_made == 1 && documents_freed == 1, joined(events));
    check("save: the recording copied whole through its temporary file", sizes["user/pf/tp/pad.raw"] == 5000 && !sizes.count("tmp/op1f_sound.raw"), joined(events));
    events.clear();
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, OP1F_SOUND_KEEP_RECORDING);
    check("keep: a recording the save wrote is not copied again with the flag", a == 1 && picked("copy").empty(), joined(events));
    sizes["user/audio/synth/synth_3.raw"] = 5002;
    events.clear();
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, OP1F_SOUND_KEEP_RECORDING);
    check("frame: a second save that would copy a recording in the same frame answers 0, nothing written",
          a == 0 && picked("copy").empty() && picked("rename").empty() && picked("json").empty(), format("%d: ", a) + joined(events));
    frames(1);
    events.clear();
    op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, OP1F_SOUND_KEEP_RECORDING);
    check("keep: another size copies again", picked("copy").size() == 1, joined(events));
    events.clear();
    bytes[0x08023214u + 0xeu + 3u] = 1;
    op1f_sounds_frame();
    check("keep: the recording byte seen set at a frame forgets", !sounds.known[0][3].valid);
    check("not now: the slot's recording byte set answers 0", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
    bytes[0x08023214u + 0xeu + 3u] = 0;
    // A job the base posted: its copy place remembers the pack's file; its flag keeps it; another job's flag forgets.
    Job j;
    job_make(j, "user/pf/tp/pad.json");
    *(unsigned*)(j.b + 4) = 3;
    unsigned char source[0x1c] = { 0 };
    sizes["user/pf/tp/pad.raw"] = 5002;
    op1f_sounds_copy_synth(j.b, (const FwString*)source, nullptr);
    op1f_sounds_flag_synth(3, j.b);
    check("keep: a job the base posted remembers the file it copied from", sounds.known[0][3].valid && sounds.known[0][3].size == 5002);
    Job other;
    job_make(other, "user/synth/x/y.json");
    op1f_sounds_flag_synth(3, other.b);
    check("keep: any other job on the slot forgets", !sounds.known[0][3].valid);
    // Refusals and not now.
    calling = 0;
    check("refused: not from the pack's frame function", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == OP1F_NOT_NOW);
    calling = 1;
    check("refused: a bad name, slot, kind or folder", op1f_sound_save(CARD, 0, "", OP1F_KEEP_SYNTH, 3, 0) == OP1F_BAD_NAME
          && op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 8, 0) == OP1F_BAD_VALUE && op1f_sound_save(CARD, 0, "pad", 4, 3, 0) == OP1F_BAD_VALUE
          && op1f_sound_save(CARD, 1, "pad", OP1F_KEEP_SYNTH, 3, 0) == OP1F_NO_FOLDER);
    words[A_DISK] = 1;
    check("not now: the disk mode open", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
    words[A_DISK] = 0;
    bytes[0x08022ffcu] = 1;
    check("not now: the list job running", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_DRUM, 3, 0) == 0);
    bytes[0x08022ffcu] = 0;
    sizes["user/pf/tp/kit.json"] = 10;
    op1f_sound_load(CARD, 0, "kit", OP1F_KEEP_DRUM, 2);
    check("not now: a load of that slot queued", op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 2, 0) == 0);
    op1f_sounds_key_turn();
    check("not now: a load of that slot posted and not applied", op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 2, 0) == 0);
    slow += LOST_TICKS;
    check("save: a post never flagged holds the slot no longer than three seconds", op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 2, 0) == 1);
    // No recording: a stale one of an earlier save removed.
    sizes["user/pf/tp/kit.raw"] = 77;
    op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 2, 0);
    check("save: a stale recording removed when the slot has none", !sizes.count("user/pf/tp/kit.raw"), joined(events));

    // The slots file gave no sound: not now, before anything is written.
    fresh("save document");
    document_type[0] = "sampler";
    sizes["user/audio/synth/synth_3.raw"] = 5000;
    document_answer = -1;
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("not now: the slots file gave no sound, nothing written", a == 0 && picked("copy").empty() && picked("rename").empty()
          && picked("json").empty() && !sizes.count("user/pf/tp/pad.raw"), format("%d: ", a) + joined(events));
    op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("not now: the slots file's line said once", lines.size() == 1 && lines[0].find("gave no sound for synth 3") != std::string::npos, joined(lines));
    document_answer = 2;
    events.clear();
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("save: the document taken before the recording is copied", a == 1 && !events.empty() && events[0] == "document 0 3", joined(events));

    // A write of the slot's element into the slots file running or waiting on the background worker: not now.
    fresh("save slot write");
    const unsigned JOB = 0x0a000100u, OTHER = 0x0a000200u;
    words[JOB] = 0x8401e940u; bytes[JOB + 4] = 0; words[JOB + 8] = 3;
    words[OTHER] = 0x8401e940u; bytes[OTHER + 4] = 1; words[OTHER + 8] = 3;
    words[0x08022788u] = JOB;
    check("not now: a write of the slot's element running", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
    words[0x08022788u] = 0;
    words[0x08023000u + 4 * 126] = OTHER;                              // the ring from 126 round to 1
    words[0x08023000u + 4 * 127] = 0x0a000300u;
    words[0x08023000u + 4 * 0] = JOB;
    words[0x08023200u] = 126;
    words[0x08023204u] = 1;
    check("not now: a write of the slot's element waiting in the worker's ring", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
    words[0x08023204u] = 0;                                            // the slot's job past the next free: not waiting
    check("save: a write of another slot's or kind's element holds nothing", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 1);

    // The busy byte: held while a job runs, taken as left over after three seconds set with no job running.
    fresh("save busy");
    bytes[0x08022ffcu] = 1;
    words[0x08022788u] = 0x0a000400u;
    op1f_sounds_frame();
    slow += LOST_TICKS + 10;
    op1f_sounds_frame();
    check("busy: the busy byte with a job running holds the save past three seconds", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
    words[0x08022788u] = 0;
    op1f_sounds_frame();
    slow += LOST_TICKS - 1;
    op1f_sounds_frame();
    bool held = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0;
    slow += 1;
    op1f_sounds_frame();
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    size_t said = 0;
    for (const std::string& l : lines) said += l.find("busy byte stood set 3 s with no job running") != std::string::npos;
    check("busy: set three seconds with no job running taken as left over, said once", held && a == 1 && said == 1, format("%d %d %zu ", held, a, said) + joined(lines));
    bytes[0x08022ffcu] = 0;
    op1f_sounds_frame();
    bytes[0x08022ffcu] = 1;
    op1f_sounds_frame();
    check("busy: set again, held again", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
}

// ---------------------------------------------------------------- the save and the list jobs (the fault of round 6)

static const unsigned A_RUNNING = 0x08022788u, A_RING = 0x08023000u, A_RING_NEXT = 0x08023200u, A_RING_FREE = 0x08023204u;
static const unsigned LIST_SYNTH = 0x8401e88cu, LIST_DRUM = 0x8401e760u;

// A list job as the worker holds it, at a made-up address of the words: its table, its slot at +4.
static unsigned list_job_at(unsigned address, unsigned table, unsigned slot) {
    words[address] = table;
    words[address + 4] = slot;
    return address;
}

static void list_job_cases() {
    fresh("save list job");
    document_type[0] = "sampler";
    document_type[1] = "drum";
    sizes["user/audio/synth/synth_3.raw"] = 5000;
    sizes["user/audio/synth/synth_6.raw"] = 10;
    sizes["user/audio/drum/drum_5.raw"] = 10;
    sizes["user/audio/drum/drum_6.raw"] = 7000;
    words[A_RUNNING] = list_job_at(0x0a000600u, LIST_SYNTH, 3);
    frames(1);
    check("not now: a synth list job of the slot running", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
    words[A_RUNNING] = 0;
    words[A_RING + 4 * 5] = list_job_at(0x0a000700u, LIST_DRUM, 6);
    words[A_RING_NEXT] = 5;
    words[A_RING_FREE] = 6;
    check("not now: a drum list job of the slot waiting in the worker's ring, found at the save",
          op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 6, 0) == 0);
    words[A_RUNNING] = 0;
    frames(2);                                                         // the synth job gone two frames, the drum job still waiting
    check("not now: a list job of another slot or kind holds every save", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 6, 0) == 0
          && op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 5, 0) == 0 && op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
    frames(1);                                                         // the frame sees the drum job in the ring
    words[A_RING_NEXT] = 6;                                            // taken from the ring, not yet the worker's job
    check("not now: a list job seen at the last frame and missed at the save", op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 6, 0) == 0);
    check("not now: a slot clear of list jobs one frame only", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
    frames(1);
    check("not now: a slot clear of list jobs one frame only", op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 6, 0) == 0);
    frames(1);
    int first = op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 6, 0);
    frames(1);
    check("save: a slot clear of list jobs two frames in a row saved", first == 1 && op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 1);
    // Another slot's list job seen at the last frame only: every save waits.
    words[A_RING + 4 * 6] = list_job_at(0x0a000900u, LIST_SYNTH, 1);
    words[A_RING_FREE] = 7;
    frames(1);
    words[A_RING_NEXT] = 7;                                            // gone from the ring at the save
    check("not now: another slot's list job seen at the last frame", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 0);
    frames(2);
    check("save: every slot clear two frames, saved", op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0) == 1);

    // Round 6: a drum load of the base's own flags its apply, then loads and copies the recording into drum_6.raw; a
    // save asked between the apply and the copy found no recording, said "none" and removed the pack's kit.raw.
    for (unsigned stale = 0; stale < 2; ++stale) {
        fresh(stale ? "round 6, an older recording in the slot's file" : "round 6");
        document_type[1] = "drum";
        sizes["user/pf/tp/kit.json"] = 10;
        sizes["user/pf/tp/kit.raw"] = 7000;                            // saved before, loaded now
        if (stale) sizes["user/audio/drum/drum_6.raw"] = 3000;         // the slot's file still the sound before
        set_active(0);
        op1f_sound_load(CARD, 0, "kit", OP1F_KEEP_DRUM, 6);
        op1f_sounds_key_turn();
        words[A_RUNNING] = list_job_at(0x0a000800u, LIST_DRUM, 6);
        frames(1);
        listed(DRUM, 6, "user/pf/tp/kit.json");                        // its apply flagged, its recording not yet written
        bytes[A_FLAG_DRUM] = 0;
        op1f_sounds_key_turn();
        frames(1);
        events.clear();
        int early = op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 6, 0);
        check(stale ? "fault of round 6: an older recording in the slot's file not copied while the job runs"
                    : "fault of round 6: a save after the drum job's apply and before its recording answers 0, the pack's recording kept",
              early == 0 && sizes.count("user/pf/tp/kit.raw") && sizes["user/pf/tp/kit.raw"] == 7000 && picked("copy").empty() && picked("remove").empty(),
              format("%d: ", early) + joined(events));
        sizes["user/audio/drum/drum_6.raw"] = 7000;                    // the job's copy, then its end
        words[A_RUNNING] = 0;
        frames(1);
        bool held = op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 6, 0) == 0;
        frames(1);
        events.clear();
        int a = op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 6, 0);
        if (!stale)
            check("fault of round 6: saved two frames after the job's end, its recording copied whole",
                  held && a == 1 && sizes["user/pf/tp/kit.raw"] == 7000 && picked("copy").size() == 1 && picked("remove").empty(),
                  format("%d %d: ", held, a) + joined(events));
    }
}

// ---------------------------------------------------------------- the save and the slot's type

static void type_cases() {
    fresh("save type");
    document_type[0] = "sampler";
    sizes["user/pf/tp/pad.raw"] = 5000;
    int a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("type: a sampler whose recording file is missing refused, OP1F_NO_FILE, nothing written or removed", a == OP1F_NO_FILE && sizes.count("user/pf/tp/pad.raw")
          && picked("json").empty() && picked("remove").empty() && picked("copy").empty() && picked("rename").empty(), format("%d: ", a) + joined(events));
    sizes["user/audio/synth/synth_3.raw"] = 0;
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("type: a sampler whose recording file is empty refused, OP1F_NO_FILE", a == OP1F_NO_FILE && sizes.count("user/pf/tp/pad.raw"), format("%d: ", a) + joined(events));
    size_t said = 0;
    for (const std::string& l : lines) said += l.find("sounds: synth 3 is a sampler, its recording user/audio/synth/synth_3.raw missing or empty: NOT saved") != std::string::npos;
    check("type: the line of a recording missing said once", said == 1 && lines.size() == 1, joined(lines));
    document_type[1] = "drum";
    sizes["user/pf/tp/kit.raw"] = 9;
    a = op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 2, 0);
    check("type: a drum kit whose recording file is missing refused, OP1F_NO_FILE", a == OP1F_NO_FILE && sizes.count("user/pf/tp/kit.raw"), format("%d: ", a) + joined(events));
    sizes.erase("user/audio/synth/synth_3.raw");
    document_type[0] = "";
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("type: no type said: saved, the pack's recording kept", a == 1 && sizes.count("user/pf/tp/pad.raw"), format("%d: ", a) + joined(events));
    document_type[0] = "samplers";
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("type: a type with no recording removes a stale one", a == 1 && !sizes.count("user/pf/tp/pad.raw"), format("%d: ", a) + joined(events));
    document_type[1] = "dbox";
    a = op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 2, 0);
    check("type: a drum type with no recording removes a stale one", a == 1 && !sizes.count("user/pf/tp/kit.raw"), format("%d: ", a) + joined(events));
    // A type with no recording and a recording left in the slot's file from an earlier sampler: not copied.
    sizes["user/audio/synth/synth_3.raw"] = 4000;
    sizes["user/pf/tp/pad.raw"] = 5000;
    document_type[0] = "fm";
    frames(1);
    events.clear();
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("type: a type with no recording copies none left in the slot's file, the pack's stale one removed",
          a == 1 && picked("copy").empty() && !sizes.count("user/pf/tp/pad.raw") && !sounds.known[0][3].valid, format("%d: ", a) + joined(events));
    document_type[0] = "";
    frames(1);
    events.clear();
    a = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    check("type: no type said: a recording in the slot's file copied as before", a == 1 && picked("copy").size() == 1 && sizes["user/pf/tp/pad.raw"] == 4000,
          format("%d: ", a) + joined(events));
    // A save with nothing to copy goes in a frame where another save copied.
    document_type[1] = "dbox";
    a = op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 2, 0);
    check("frame: a save with no recording to copy goes in the frame of a copy", a == 1, format("%d: ", a) + joined(events));
}

// ---------------------------------------------------------------- a sound file's own original_folder

static void folder_cases() {
    fresh("folder");
    memset(list_folder_has, 0, sizeof list_folder_has);
    check("folder: a pack's file keeps its own at the synth list job's read and put",
          list_job(0, "user/pf/tp/a.json", json_document("own-smp")) == "own-smp");
    check("folder: and at the drum list job's", list_job(1, "user/pf/tp/k.json", json_document("own-drm")) == "own-drm");
    check("folder: a path not of a pack's folder left to the job", list_job(0, "user/synth/pads/a.json", json_document("own-fm")) == "pads"
          && list_job(1, "user/drum/kits/k.json", json_document("own-drm")) == "kits");
    check("folder: a file with none takes the job's", list_job(0, "user/pf/tp/a.json", json_document(nullptr)) == "tp");
    check("folder: a member not a text left to the job", list_job(0, "user/pf/tp/a.json", json_document(nullptr, true)) == "tp");
    std::string longest(63, 'f'), longer(64, 'f');
    bool kept = list_job(1, "user/pf/tp/k.json", json_document(longest.c_str())) == longest;
    check("folder: sixty-three characters kept, sixty-four left to the job", kept && list_job(1, "user/pf/tp/k.json", json_document(longer.c_str())) == "tp");
    check("folder: a read that failed left to the job", list_job(0, "user/pf/tp/a.json", json_document("own"), 0) == "tp");
    unsigned* synth = json_document("one");
    unsigned* drum = json_document("two");
    list_folder_take(0, "user/pf/tp/a.json", 1, synth);
    list_folder_take(1, "user/pf/tp/k.json", 1, drum);
    unsigned* put_synth = json_document("x");
    unsigned* put_drum = json_document("y");
    list_folder_put(1, put_drum);
    list_folder_put(0, put_synth);
    check("folder: the synth's and the drum's kept apart", folder_of(put_synth) == "one" && folder_of(put_drum) == "two",
          folder_of(put_synth) + " " + folder_of(put_drum));
    unsigned* again = json_document("z");
    events.clear();
    list_folder_put(0, again);
    list_folder_put(5, again);
    check("folder: a put with no read of ours before it assigns nothing", folder_of(again) == "z" && picked("assign").empty(), joined(events));
    for (unsigned* v : json_made) delete[] v;
    json_made.clear();
    json_members.clear();
    json_texts.clear();
}

// ---------------------------------------------------------------- a post whose job never flagged

static void stopped_cases() {
    fresh("stopped");
    sizes["user/pf/tp/kit.json"] = 10;
    sizes["user/pf/tp/pad.json"] = 10;
    set_active(0);
    op1f_sound_load(CARD, 0, "kit", OP1F_KEEP_DRUM, 3);
    op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 5);
    op1f_sounds_key_turn();                                          // both posted
    listed(SYNTH, 5, "user/pf/tp/pad.json");                         // the synth's job flags; the drum's was stopped
    bytes[A_FLAG_SYNTH] = 0;
    op1f_sounds_key_turn();
    op1f_sounds_frame();
    slow += LOST_TICKS;
    words[0x08022788u] = 0x0a000500u;                                // a job of the unit's own runs
    op1f_sounds_frame();
    op1f_sounds_key_turn();
    check("stopped: none given up while the worker runs a job", lines.empty() && sounds.gone[DRUM][3] == 0, joined(lines));
    words[0x08022788u] = 0;
    unsigned woke = wakes;
    op1f_sounds_frame();
    slow += IDLE_TICKS;
    op1f_sounds_frame();
    op1f_sounds_frame();
    check("stopped: the frame wakes the key loop once for a stall", wakes == woke + 1, format("%u", wakes - woke));
    op1f_sounds_key_turn();
    check("stopped: a post never flagged given up once nothing moved three seconds with the worker idle, said in the batch's line",
          lines.size() == 1 && lines[0].find("sounds: 2 posted (synth 5, drum 3), 1 applied (synth 5), 1 stopped (drum 3), the screen asked: 0") != std::string::npos,
          joined(lines));
    op1f_sounds_key_turn();
    check("stopped: given up once", lines.size() == 1 && sounds.gone[DRUM][3] == 1, joined(lines));
    sizes["user/audio/drum/drum_3.raw"] = 0;
    check("stopped: a post given up holds no save", op1f_sound_save(CARD, 0, "kit", OP1F_KEEP_DRUM, 3, 0) == 1, joined(events));
    listed(DRUM, 3, "user/pf/tp/kit.json");                          // its flag after all
    bytes[A_FLAG_DRUM] = 0;
    op1f_sounds_key_turn();
    check("stopped: a flag after the give-up applied, the count mended", sounds.gone[DRUM][3] == 0 && picked("apply drum").size() == 1, joined(events));

    fresh("stopped quiet");
    sizes["user/pf/tp/kit.json"] = 10;
    op1f_sound_load(CARD, 0, "kit", OP1F_KEEP_DRUM, 3);
    op1f_sounds_key_turn();
    op1f_sounds_frame();
    slow += LOST_TICKS - 1;
    op1f_sounds_frame();
    op1f_sounds_key_turn();
    check("stopped: none given up before three seconds", lines.empty() && sounds.gone[DRUM][3] == 0, joined(lines));
}

// ---------------------------------------------------------------- the guard of the knob words' read

static void guard_cases() {
    fresh("guard");
    bytes[A_MADE] = 1;
    words[A_TYPES + 4 * 3] = 7;
    words[A_SCREEN_UP] = 107;                                         // the page of type 7
    check("guard: the read fills as before when the page up is the slot's engine's", op1f_sounds_page_kept(3) == 0);
    check("guard: the map asked once for each type with a page, never for one without", map_asked == 14 && map_asked_none == 0,
          format("%u asked, %u without", map_asked, map_asked_none));
    words[A_TYPES + 4 * 3] = 2;                                       // an apply wrote another engine's type
    check("guard: the vector handed back as it stands while the page up is another engine's", op1f_sounds_page_kept(3) == A_KNOBS);
    check("guard: the map not asked again", map_asked == 14, format("%u", map_asked));
    words[A_SCREEN_UP] = 102;                                         // the screen request landed
    check("guard: the read fills again once the page up is the slot's engine's", op1f_sounds_page_kept(3) == 0);
    words[A_SCREEN_UP] = 77;                                          // a screen that is no engine's page
    check("guard: the read fills as before under a screen that is no engine's page", op1f_sounds_page_kept(3) == 0);
    words[A_SCREEN_UP] = 0;
    check("guard: the read fills as before under screen 0", op1f_sounds_page_kept(3) == 0);
    words[A_SCREEN_UP] = 107;
    words[A_TYPES + 4 * 3] = 9;                                       // a type with no page
    bool none = op1f_sounds_page_kept(3) == 0;
    words[A_TYPES + 4 * 3] = 40;                                      // a type the map does not know
    check("guard: the read fills as before for a type with no page or unknown", none && op1f_sounds_page_kept(3) == 0 && map_asked_none == 0);
    words[A_TYPES + 4 * 3] = 2;
    check("guard: the read fills as before for a slot past the eighth", op1f_sounds_page_kept(8) == 0 && op1f_sounds_page_kept(0xffffffffu) == 0);
    bytes[A_MADE] = 0;
    check("guard: the read fills as before until it has made its vector", op1f_sounds_page_kept(3) == 0);
    bytes[A_MADE] = 1;
    unsigned kept = sounds.pages_kept;
    op1f_sounds_page_kept(3);
    op1f_sounds_page_kept(3);
    lines.clear();
    op1f_sounds_key_turn();
    op1f_sounds_key_turn();
    check("guard: the draws it kept said once on the key thread's log", lines.size() == 1 && kept == 1
          && lines[0].find("sounds: 3 draw(s) of an engine page kept its knob words") != std::string::npos, joined(lines));
}

// ---------------------------------------------------------------- the line

static void line_cases() {
    fresh("line");
    size_t widest = 0;
    set_active(0);
    for (unsigned i = 0; i < 16; ++i) {
        std::string name(34, (char)('a' + i));
        sizes["user/pf/tp/" + name + ".json"] = 1;
        op1f_sound_load(CARD, 0, name.c_str(), i < 8 ? OP1F_KEEP_SYNTH : OP1F_KEEP_DRUM, i & 7);   // every slot of both
    }
    for (unsigned k = 0; k < 2; ++k)
        for (unsigned s = 0; s < 8; ++s) listed(k, s, "user/pf/tp/x.json");
    bytes[A_FLAG_SYNTH] = bytes[A_FLAG_DRUM] = 0;
    bytes[A_MADE] = 1;
    words[A_TYPES] = 2;
    words[A_SCREEN_UP] = 107;
    for (unsigned i = 0; i < 1000; ++i) op1f_sounds_page_kept(0);
    op1f_sounds_key_turn();
    // The widest a batch's line can be: every slot posted, applied and stopped, two-digit counts.
    sounds.batch_open = 1;
    sounds.batch_posted = sounds.batch_applied = sounds.batch_stopped = sounds.batch_screens = 16;
    for (unsigned k = 0; k < 2; ++k) sounds.batch_posted_slots[k] = sounds.batch_applied_slots[k] = sounds.batch_stopped_slots[k] = 0xff;
    batch_say();
    for (const std::string& l : lines) widest = l.size() > widest ? l.size() : widest;
    check("line: the widest under 260 with the logger's prefix", widest > 0 && widest < 260, format("%zu", widest));
    for (unsigned i = 0; i < 100; ++i) {
        sounds.pages_kept = sounds.pages_kept + 1;
        op1f_sounds_key_turn();
    }
    check("line: no more than forty-eight lines said a start", lines.size() == 48, format("%zu", lines.size()));
}

// ---------------------------------------------------------------- base 58: names with a sub folder, sets, moved recordings

static const unsigned A_STOPPED = 0x8f002f98u;
static const unsigned LIST_SYNTH_56 = 0x8401e88cu, LIST_DRUM_56 = 0x8401e760u;

// The disk at every step kept (`steps`, the first the disk before): at each, the recording `bytes` is in exactly one of
// the two files, and no other file holds it.
static bool one_file_each_step(const std::string& bytes, const std::string& a, const std::string& b, std::string* why) {
    for (size_t i = 0; i < steps.size(); ++i) {
        unsigned in = 0;
        for (const auto& f : steps[i]) in += f.second == bytes;
        bool there = (steps[i].count(a) && steps[i].at(a) == bytes) || (steps[i].count(b) && steps[i].at(b) == bytes);
        if (in != 1 || !there) {
            *why = format("step %zu: the recording in %u file(s)", i, in);
            return false;
        }
    }
    return true;
}

// A set's job as the worker runs it: its table, slot and path, the worker's job word pointing at it.
static void set_job(Job& j, unsigned table, unsigned slot, const std::string& path) {
    job_make(j, path);
    *(unsigned*)(j.b + 0) = table;
    *(unsigned*)(j.b + 4) = slot;
    words[A_RUNNING] = (unsigned)(size_t)j.b;
}

// A set as the plain reader leaves it: a list of eight objects, each with its name.
static unsigned* set_document(unsigned count = 8) {
    unsigned* list = json_value(KIND_LIST);
    for (unsigned i = 0; i < count; ++i) {
        unsigned* d = json_document(nullptr);
        unsigned* n = json_value(KIND_STRING);
        json_texts[n] = format("sound %u", i);
        json_members[d]["name"] = n;
        json_lists[list].push_back(d);
    }
    return list;
}
static std::string name_of(const void* d) {
    const void* m = json_member(d, "name");
    return m == nullptr ? std::string("(none)") : json_cstring(m) ? json_cstring(m) : "(not a text)";
}

// The list job of the set modelled: its read through the keeps unit's take, then its recording's copy place (the stub:
// the copy made only when the C function answers a source).
static int job_read(unsigned host, Job& j, unsigned* document) {
    return list_set_take(host, string_text(j.b + 8).c_str(), 1, document);
}
static const void* job_copy(unsigned host, Job& j, const char* slot_file) {
    unsigned char stock[0x1c], destination[0x1c];
    string_ctor(stock, "user/audio/preset_synth/x/stock.raw");
    string_ctor(destination, slot_file);
    const void* got = host ? op1f_sounds_copy_drum(j.b, (const FwString*)stock, (const FwString*)destination)
                           : op1f_sounds_copy_synth(j.b, (const FwString*)stock, (const FwString*)destination);
    if (got) file_copy(destination, got);
    free(*(char**)(stock + 4));
    free(*(char**)(destination + 4));
    return got;
}

static void names_cases() {
    fresh("names");
    calling = 1;
    sizes["user/pf/tp/t1/pad.json"] = 10;
    std::string sub16(16, 's'), file34(34, 'f');
    sizes["user/pf/tp/" + sub16 + "/" + file34 + ".json"] = 10;
    int a = op1f_sound_load(CARD, 0, "t1/pad", OP1F_KEEP_SYNTH, 0);
    int b = op1f_sound_load(CARD, 0, (sub16 + "/" + file34).c_str(), OP1F_KEEP_SYNTH, 1);
    int c = op1f_sound_load(CARD, 0, "a-z_09/pad", OP1F_KEEP_SYNTH, 2);
    op1f_sounds_key_turn();
    check("name: a sub folder taken, sixteen characters and a name of thirty-four, posted with its path",
          a == 1 && b == 1 && c == OP1F_NO_FILE && picked("post").size() == 2 && picked("post")[0] == "post synth 0 user/pf/tp/t1/pad.json",
          format("%d %d %d ", a, b, c) + joined(events));
    const char* refused[] = { "a/b/c", "a//b", "../x", "..", "../../x", "/x", "x/", "T1/x", "t.1/x", "t 1/x", "t1/.x", "t1/../x" };
    bool all = true;
    std::string which;
    for (const char* n : refused) {
        sizes[std::string("user/pf/tp/") + n + ".json"] = 1;
        int got[5] = { op1f_sound_load(CARD, 0, n, OP1F_KEEP_SYNTH, 0), op1f_sound_save(CARD, 0, n, OP1F_KEEP_SYNTH, 0, 0),
                       op1f_sound_set_save(CARD, 0, n, OP1F_KEEP_SYNTH), op1f_sound_give(CARD, 0, n, OP1F_KEEP_SYNTH, 0),
                       op1f_sound_set_load(CARD, 0, n, OP1F_KEEP_SYNTH, 0, 0) };
        for (int g : got) if (g != OP1F_BAD_NAME) { all = false; which += std::string(n) + format(" %d; ", g); }
    }
    check("name: two slashes, a slash at either end, . and .., a character not of a-z 0-9 _ - refused by every call", all, which);
    std::string sub17(17, 's'), file35(35, 'f');
    check("name: a sub folder of seventeen or a name of thirty-five refused",
          op1f_sound_load(CARD, 0, (sub17 + "/pad").c_str(), OP1F_KEEP_SYNTH, 0) == OP1F_BAD_NAME
          && op1f_sound_load(CARD, 0, ("t1/" + file35).c_str(), OP1F_KEEP_SYNTH, 0) == OP1F_BAD_NAME
          && op1f_sound_give(CARD, 0, (sub17 + "/pad").c_str(), OP1F_KEEP_SYNTH, 0) == OP1F_BAD_NAME);
    fresh("names save");
    document_type[0] = "fm";
    events.clear();
    a = op1f_sound_save(CARD, 0, "t2/pad", OP1F_KEEP_SYNTH, 3, 0);
    check("name: a save makes the sub folder, then writes into it", a == 1 && sizes.count("user/pf/tp/t2/pad.json") && !picked("make user/pf/tp/t2/").empty()
          && events.size() > 0, format("%d ", a) + joined(events));
}

// Base 79: a set save asked once a frame, as a pack's frame function asks it, until it answers other than 0 (at most
// `most` frames): its answer; the frames taken in `taken`.
static int set_save_frames(const char* name, unsigned kind, unsigned most = 16, unsigned* taken = nullptr) {
    int a = 0;
    unsigned n = 0;
    while (n < most && a == 0) {
        op1f_sounds_frame();
        ++n;
        a = op1f_sound_set_save(CARD, 0, name, kind);
    }
    if (taken) *taken = n;
    return a;
}

// The stock slots files' elements as the unit writes them, each its type (`stock_types`, none when empty) and a name.
static void typed_slots() {
    for (unsigned k = 0; k < 2; ++k) {
        stock_slots[k].clear();
        for (size_t i = 0; i < stock_types[k].size(); ++i)
            stock_slots[k].push_back(stock_types[k][i].empty() ? format("{\"name\": \"sound %zu\"}", i)
                                                               : format("{\"type\": \"%s\", \"name\": \"sound %zu\"}", stock_types[k][i].c_str(), i));
    }
}

static void set_slots_made() {
    for (unsigned k = 0; k < 2; ++k) {
        stock_types[k].clear();
        for (unsigned i = 0; i < 8; ++i) stock_types[k].push_back(k ? (i < 6 ? "drum" : "dbox") : (i % 2 ? "fm" : "sampler"));
    }
    typed_slots();
}

// The set file a save writes of a kind's stock slots: each element with the base's members.
static std::string set_written(unsigned k) {
    std::string t = "[";
    for (size_t i = 0; i < stock_slots[k].size(); ++i) t += (i ? "," : "") + stock_slots[k][i] + "+m";
    return t + "]";
}

static void set_save_cases() {
    fresh("set save");
    calling = 1;
    set_slots_made();
    sizes["user/audio/synth/synth_0.raw"] = 4;
    contents["user/audio/synth/synth_0.raw"] = "rec0";
    events.clear();
    unsigned taken = 0;
    int a = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH, 16, &taken);
    std::string want = set_written(0), last_kit = stock_slots[1][7] + "+m]";
    check("set save: written, answers 1, the stock slots file read once", a == 1 && sets_read == 1, format("%d %u ", a, sets_read) + joined(events));
    check("set save: the file is the stock file's eight documents, each with the base's members", contents["user/pf/tp/t1/synth_slots.json"] == want,
          contents["user/pf/tp/t1/synth_slots.json"]);
    check("set save: through the temporary file renamed over the pack's, the sub folder made", !sizes.count("tmp/op1f_set.json")
          && !picked("rename tmp/op1f_set.json user/pf/tp/t1/synth_slots.json").empty() && !picked("make user/pf/tp/t1/").empty(), joined(events));
    bool raw = false;
    for (const std::string& e : events) raw = raw || e.find(".raw") != std::string::npos;
    check("set save: touches no recording", !raw && contents["user/audio/synth/synth_0.raw"] == "rec0", joined(events));
    a = set_save_frames("t1/drum_slots", OP1F_KEEP_DRUM);
    check("set save: the drum's set from the drum's slots file", a == 1 && contents["user/pf/tp/t1/drum_slots.json"].find(last_kit) != std::string::npos,
          contents["user/pf/tp/t1/drum_slots.json"]);
    // Not now.
    frames(1);
    words[A_DISK] = 1;
    bool disk = op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH) == 0;
    words[A_DISK] = 0;
    words[A_RUNNING] = list_job_at(0x0a000600u, LIST_SYNTH, 5);
    bool list = op1f_sound_set_save(CARD, 0, "t1/drum_slots", OP1F_KEEP_DRUM) == 0;
    words[A_RUNNING] = 0;
    frames(2);
    words[A_RUNNING] = 0x0a000100u;
    words[0x0a000100u] = 0x8401e940u; bytes[0x0a000100u + 4] = 1; words[0x0a000100u + 8] = 6;   // a drum element's write
    bool write_drum = set_save_frames("t1/drum_slots", OP1F_KEEP_DRUM, 6) == 0;
    bool write_other = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH) == 1;
    words[A_RUNNING] = 0;
    sizes["user/pf/tp/kit.json"] = 10;
    op1f_sound_load(CARD, 0, "kit", OP1F_KEEP_DRUM, 4);
    bool queued = set_save_frames("t1/drum_slots", OP1F_KEEP_DRUM, 6) == 0;
    check("set save: not now while the disk mode is open, a list job runs, a write of the kind's element runs, a load of the kind waits",
          disk && list && write_drum && write_other && queued, format("%d %d %d %d %d", disk, list, write_drum, write_other, queued));
    calling = 0;
    bool frame = op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH) == OP1F_NOT_NOW;
    calling = 1;
    check("set save: refused: not from the pack's frame function, a bad kind, a folder not the card's", frame
          && op1f_sound_set_save(CARD, 0, "t1/x", 4) == OP1F_BAD_VALUE && op1f_sound_set_save(CARD, 1, "t1/x", OP1F_KEEP_SYNTH) == OP1F_NO_FOLDER);
    fresh("set save unread");
    stock_unread = true;
    events.clear();
    frames(1);
    a = op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
    check("set save: the slots file gave no set: not now, nothing written", a == 0 && picked("json").empty() && picked("rename").empty(),
          format("%d ", a) + joined(events));

    // Base 79: one step a frame.
    fresh("set save, one step a frame");
    calling = 1;
    set_slots_made();
    std::vector<std::string> per_frame;
    std::vector<int> answers;
    bool again_moves = false;
    for (unsigned f = 0; f < 11; ++f) {
        op1f_sounds_frame();
        events.clear();
        answers.push_back(op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH));
        size_t seen = events.size();
        bool again = op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH) == 0;   // a second call in the frame
        again_moves = again_moves || !again || events.size() != seen;
        per_frame.push_back(joined(events));
    }
    bool steps = per_frame[0] == "set read 0" && per_frame[9].find("json write tmp/op1f_set.json") != std::string::npos
                 && per_frame[9].find("rename") == std::string::npos
                 && per_frame[10].find("rename tmp/op1f_set.json user/pf/tp/t1/synth_slots.json") != std::string::npos;
    for (unsigned i = 0; i < 8; ++i) steps = steps && per_frame[1 + i] == format("set element 0 %u ", i) + stock_slots[0][i];
    for (unsigned i = 0; i < 10; ++i) steps = steps && answers[i] == 0;
    std::string order;
    for (const std::string& p : per_frame) order += p + " / ";
    check("set save, base 79: one step a frame (the file's bytes, each element, the write, the rename), 0 until the file landed, a second call in a frame moves nothing",
          steps && answers[10] == 1 && !again_moves && contents["user/pf/tp/t1/synth_slots.json"] == want && documents_freed == 1 && sets_read == 1
          && types_read == 1 && sets_put == 8 && frees == 11, format("%d %d freed %u frees %u ", answers[10], again_moves, documents_freed, frees) + order);
    // The elements found by a scan that respects texts, escapes and the elements' own brackets.
    fresh("set save, the scan");
    calling = 1;
    set_slots_made();
    stock_slots[0] = { "{\"n\": \"a, b\"}", "{\"n\": \"] }\"}", "{\"n\": \"x\\\"], {\"}", "[1, [2, 3], {\"k\": 4}]", "{\"o\": {\"p\": [5, 6]}, \"q\": \"\\\\\"}",
                       "null", "{\"n\": \"{\"}", "{}" };
    a = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH, 16, &taken);
    std::string scanned = "[";
    for (unsigned i = 0; i < 8; ++i) scanned += (i ? "," : "") + stock_slots[0][i] + "+m";
    scanned += "]";
    check("set save, base 79: the list's elements found by a scan that respects texts, escapes and their own brackets",
          a == 1 && taken == 11 && contents["user/pf/tp/t1/synth_slots.json"] == scanned, format("%d %u ", a, taken) + contents["user/pf/tp/t1/synth_slots.json"]);
    fresh("set save, no list");
    calling = 1;
    set_slots_made();
    stock_slots[0][3] = "BAD";
    a = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH, 16);
    bool bad = a == 0 && sets_read == 4 && sounds.sets_dropped == 3 && picked("json write").empty() && lines.size() == 1;
    std::string bad_said = format("%d %u %u %zu ", a, sets_read, sounds.sets_dropped, lines.size());
    fresh("set save, no list: not a list");
    calling = 1;
    set_slots_made();
    set_text_given = "{\"not\": \"a list\"}";
    int not_list = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH, 3);
    bool none = not_list == 0 && sets_read == 3 && sets_put == 0 && frees == 3 && documents_freed == 3 && lines.size() == 1;
    fresh("set save, no list: not closed");
    calling = 1;
    set_slots_made();
    set_text_given = "[{}, {}";
    int open_list = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH, 3);
    bool open = open_list == 0 && sets_read == 3 && sets_put == 0 && sounds.sets_dropped == 0 && picked("json write").empty() && lines.size() == 1;
    check("set save, base 79: an element that does not parse, a file that is no list or a list not closed: not now, nothing written, said once",
          bad && none && open, bad_said + format("%d %d %d %u %u", none, open, open_list, sets_read, sets_put));
    // A slot's type changed between two frames with no hold seen (a write of its element begun and ended between two
    // frames): the give of the next frame finds the new type, after a give and after a set save alike.
    fresh("set save, a type changed between two frames");
    calling = 1;
    set_slots_made();
    typed_slots();
    sizes["user/audio/synth/synth_0.raw"] = 4;
    sizes["user/audio/synth/synth_2.raw"] = 5;
    op1f_sounds_frame();
    int gave = op1f_sound_give(CARD, 0, "t1/synth_0", OP1F_KEEP_SYNTH, 0);   // a sampler's: given, the types read
    stock_types[0][2] = "fm";                                                   // slot 2 a sampler before, an fm sound now
    typed_slots();
    op1f_sounds_frame();
    int after_give = op1f_sound_give(CARD, 0, "t1/synth_2", OP1F_KEEP_SYNTH, 2);
    unsigned reads_gives = types_read;
    stock_types[0][2] = "sampler";
    typed_slots();
    a = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH, 16);
    stock_types[0][2] = "fm";
    typed_slots();
    op1f_sounds_frame();
    int after_set = op1f_sound_give(CARD, 0, "t1/synth_2", OP1F_KEEP_SYNTH, 2);
    check("set save, base 79: a slot's type changed between two frames with no hold seen: the next frame's give finds the new type (after a give, after a set save), the file stays",
          gave == 1 && after_give == OP1F_NO_FILE && reads_gives == 2 && a == 1 && after_set == OP1F_NO_FILE && sizes.count("user/audio/synth/synth_2.raw")
          && !sizes.count("user/pf/tp/t1/synth_2.raw") && sets_read == 1 && types_read == 4 && sets_parsed_whole == 0,
          format("%d %d %u %d %d %u %u %u ", gave, after_give, reads_gives, a, after_set, sets_read, types_read, sets_parsed_whole) + joined(events));
    // The give's types found by a scan of the bytes that respects texts, escapes and nesting: element [slot]'s own "type".
    fresh("give, the types' scan");
    calling = 1;
    set_slots_made();
    stock_slots[0] = { "{\"n\": \"\\\"type\\\": \\\"sampler\\\"\", \"o\": {\"type\": \"sampler\"}, \"type\": \"fm\"}",
                       "{\"o\": {\"type\": \"fm\"}, \"l\": [\"type\", \"fm\"], \"type\": \"sampler\"}",
                       "{\"type\": \"samp\\\"ler\"}",
                       "{ \"type\" : \"sampler\" , \"x\": \"\\\\\" }",
                       "{\"x\": \"\\\\\", \"type\": \"fm\"}",
                       "[\"type\", \"sampler\"]",
                       "{\"type\": 7, \"n\": \"type\"}",
                       "{\"types\": \"sampler\", \"type\": \"fm\", \"z\": {}}" };
    stock_types[0] = { "fm", "sampler", "samp\"ler", "sampler", "fm", "", "", "fm" };
    for (unsigned i = 0; i < 8; ++i) sizes[format("user/audio/synth/synth_%u.raw", i)] = 4;
    op1f_sounds_frame();
    int scan_answers[8];
    for (unsigned i = 0; i < 8; ++i) scan_answers[i] = op1f_sound_give(CARD, 0, format("t1/synth_%u", i).c_str(), OP1F_KEEP_SYNTH, i);
    int want_scan[8] = { OP1F_NO_FILE, 1, OP1F_NO_FILE, 1, OP1F_NO_FILE, 1, 1, OP1F_NO_FILE };
    bool scan_ok = types_read == 1 && sets_parsed_whole == 0;
    std::string scan_said;
    for (unsigned i = 0; i < 8; ++i) {
        scan_ok = scan_ok && scan_answers[i] == want_scan[i] && sizes.count(format("user/audio/synth/synth_%u.raw", i)) == (want_scan[i] == 1 ? 0u : 1u);
        scan_said += format("%d ", scan_answers[i]);
    }
    set_text_given = "{\"not\": \"a list\"}";
    op1f_sounds_frame();
    sizes["user/audio/synth/synth_1.raw"] = 4;
    bool no_list = op1f_sound_give(CARD, 0, "t1/synth_1", OP1F_KEEP_SYNTH, 1) == 0 && op1f_sound_give(CARD, 0, "t1/synth_1", OP1F_KEEP_SYNTH, 1) == 0
                    && types_read == 2 && sizes.count("user/audio/synth/synth_1.raw");
    check("give, base 79: the slot's type by a scan of the slots file's bytes (texts, escapes, nesting, the element's own member), read once a frame, no parse; no list: not now",
          scan_ok && no_list, scan_said + format("%d %u %u", no_list, types_read, sets_parsed_whole));
    // A hold seen at a step drops the work; it begins again from the read.
    fresh("set save, a hold at a step");
    calling = 1;
    set_slots_made();
    for (unsigned f = 0; f < 4; ++f) {                                 // the bytes, three elements
        op1f_sounds_frame();
        op1f_sound_set_save(CARD, 0, "t1/drum_slots", OP1F_KEEP_DRUM);
    }
    op1f_sounds_frame();
    words[A_DISK] = 1;
    a = op1f_sound_set_save(CARD, 0, "t1/drum_slots", OP1F_KEEP_DRUM);
    words[A_DISK] = 0;
    bool text_dropped = a == 0 && documents_freed == 1 && frees == 4;     // the text and three elements' strings
    for (unsigned f = 0; f < 10; ++f) {                                // the bytes, eight elements, written
        op1f_sounds_frame();
        op1f_sound_set_save(CARD, 0, "t1/drum_slots", OP1F_KEEP_DRUM);
    }
    bool written = sizes.count("tmp/op1f_set.json") != 0;
    op1f_sounds_frame();
    words[A_RUNNING] = 0x0a000100u;
    words[0x0a000100u] = 0x8401e940u; bytes[0x0a000100u + 4] = 1; words[0x0a000100u + 8] = 6;   // a drum element's write
    events.clear();
    a = op1f_sound_set_save(CARD, 0, "t1/drum_slots", OP1F_KEEP_DRUM);
    words[A_RUNNING] = 0;
    bool dropped = a == 0 && !sizes.count("tmp/op1f_set.json") && documents_freed == 2 && !sizes.count("user/pf/tp/t1/drum_slots.json")
                   && !picked("remove tmp/op1f_set.json").empty();
    events.clear();
    a = set_save_frames("t1/drum_slots", OP1F_KEEP_DRUM, 16, &taken);
    check("set save, base 79: a hold at any step drops the work (its list and text freed, its temporary file removed), the save begins again from the read",
          text_dropped && written && dropped && a == 1 && taken == 11 && sets_read == 3 && picked("set read").size() == 1
          && contents["user/pf/tp/t1/drum_slots.json"].find(last_kit) != std::string::npos,
          format("%d %d %d %d %u %u ", text_dropped, written, dropped, a, taken, sets_read) + joined(events));
    // The disk mode open at a drop: no file work then; the temporary file removed at the first frame outside it.
    fresh("set save, the disk mode at a drop");
    calling = 1;
    set_slots_made();
    for (unsigned f = 0; f < 10; ++f) {                                // the bytes, eight elements, written
        op1f_sounds_frame();
        op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
    }
    bool made = sizes.count("tmp/op1f_set.json") != 0;
    op1f_sounds_frame();
    words[A_DISK] = 1;
    events.clear();
    a = op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);   // held: dropped
    frames(2);
    bool left = a == 0 && sounds.sets_dropped == 1 && documents_freed == 1 && sizes.count("tmp/op1f_set.json") && picked("remove").empty();
    words[A_DISK] = 0;
    frames(1);
    bool removed_after = !sizes.count("tmp/op1f_set.json") && picked("remove") == std::vector<std::string>{ "remove tmp/op1f_set.json" };
    for (unsigned f = 0; f < 10; ++f) {                                // again, then no call while the disk mode opens
        op1f_sounds_frame();
        op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
    }
    bool made_again = sizes.count("tmp/op1f_set.json") != 0;
    words[A_DISK] = 1;
    events.clear();
    frames(3);                                                         // dropped at the second frame's start
    bool left_again = sounds.sets_dropped == 2 && sizes.count("tmp/op1f_set.json") && picked("remove").empty();
    words[A_DISK] = 0;
    a = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH, 16, &taken);
    bool anew = a == 1 && taken == 11 && picked("remove tmp/op1f_set.json").size() == 1 && contents["user/pf/tp/t1/synth_slots.json"] == want;
    check("set save, base 79: a drop while the disk mode is open leaves the temporary file (no file work), removed at the first frame outside the disk mode",
          made && left && removed_after && made_again && left_again && anew,
          format("%d %d %d %d %d %d ", made, left, removed_after, made_again, left_again, anew) + joined(events));
    // A slot's type changed between two steps with no hold seen (a write of its element begun and ended between them):
    // the last step's read again finds it, drops the work with nothing renamed, and the save begins anew.
    {
        fresh("set save, a type changed between two steps");
        calling = 1;
        set_slots_made();
        a = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH, 16);
        std::string before = contents["user/pf/tp/t1/synth_slots.json"];
        for (unsigned f = 0; f < 4; ++f) {                             // the bytes, three elements
            op1f_sounds_frame();
            op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
        }
        stock_types[0][2] = "fm";                                        // a sampler at the save's read
        typed_slots();
        events.clear();
        int answered = 0;
        for (unsigned f = 0; f < 7; ++f) {                             // five elements, the write, the last step
            op1f_sounds_frame();
            answered |= op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
        }
        bool restarted = a == 1 && answered == 0 && sounds.sets_dropped == 1 && contents["user/pf/tp/t1/synth_slots.json"] == before
                         && picked("rename").empty() && !sizes.count("tmp/op1f_set.json") && picked("remove tmp/op1f_set.json").size() == 1;
        std::string restarted_said = format("%d %d %u ", a, answered, sounds.sets_dropped) + joined(events);
        for (unsigned f = 0; f < 10; ++f) {                            // anew: the bytes, eight elements, the write
            op1f_sounds_frame();
            op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
        }
        op1f_sounds_frame();
        unsigned types_before = types_read;
        int give = op1f_sound_give(CARD, 0, "t1/synth_0", OP1F_KEEP_SYNTH, 0);   // a give of the frame reads the types
        int landed = op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
        bool shared = give == OP1F_NO_FILE && types_read == types_before + 1u;
        check("set save, base 79: a slot's type changed between two steps with no hold seen: the last step drops the work (nothing renamed, the set file as it was) and the save begins anew",
              restarted && shared && landed == 1 && contents["user/pf/tp/t1/synth_slots.json"] == set_written(0) && set_written(0) != before,
              restarted_said + format(" / %d %d %d", shared, landed, give));
    }
    // One save under way: another answers 0 while it is called each frame; dropped once a frame passes with no call.
    fresh("set save, one under way");
    calling = 1;
    set_slots_made();
    op1f_sounds_frame();
    int first = op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);   // the read
    int other_same_frame = op1f_sound_set_save(CARD, 0, "t1/drum_slots", OP1F_KEEP_DRUM);
    op1f_sounds_frame();
    int other = op1f_sound_set_save(CARD, 0, "t1/drum_slots", OP1F_KEEP_DRUM);      // the synth one called at the last frame
    unsigned reads_before = sets_read;
    op1f_sounds_frame();                                                              // no call of the synth one at the last frame
    bool gone = documents_freed == 1 && frees == 1;
    int fresh_one = op1f_sound_set_save(CARD, 0, "t1/drum_slots", OP1F_KEEP_DRUM);
    a = set_save_frames("t1/drum_slots", OP1F_KEEP_DRUM, 16);
    check("set save, base 79: another save answers 0 while one is under way, one with no call at the last frame dropped and the new one begun",
          first == 0 && other_same_frame == 0 && other == 0 && reads_before == 1 && gone && fresh_one == 0 && sets_read == 2 && a == 1
          && contents["user/pf/tp/t1/drum_slots.json"].find(last_kit) != std::string::npos && !sizes.count("user/pf/tp/t1/synth_slots.json"),
          format("%d %d %d %u %d %d %d %u", first, other_same_frame, other, reads_before, gone, fresh_one, a, sets_read));
    // A sound's save between two steps leaves the set's temporary file alone.
    fresh("set save, a sound's save between");
    calling = 1;
    set_slots_made();
    document_type[0] = "fm";
    for (unsigned f = 0; f < 10; ++f) {
        op1f_sounds_frame();
        op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
    }
    int sound = op1f_sound_save(CARD, 0, "pad", OP1F_KEEP_SYNTH, 3, 0);
    bool kept = sizes.count("tmp/op1f_set.json") != 0;
    op1f_sounds_frame();
    a = op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
    check("set save, base 79: a sound's save between two steps leaves the set's temporary file alone",
          sound == 1 && kept && a == 1 && contents["user/pf/tp/t1/synth_slots.json"] == want && sizes.count("user/pf/tp/pad.json"),
          format("%d %d %d ", sound, kept, a) + joined(events));
    // The last step's failures: OP1F_FAILED, the temporary file removed, the next call begins anew.
    fresh("set save, a rename not made");
    calling = 1;
    set_slots_made();
    for (unsigned f = 0; f < 10; ++f) {
        op1f_sounds_frame();
        op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
    }
    rename_fails = true;
    op1f_sounds_frame();
    a = op1f_sound_set_save(CARD, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
    rename_fails = false;
    bool removed = !sizes.count("tmp/op1f_set.json") && documents_freed == 1;
    int after = set_save_frames("t1/synth_slots", OP1F_KEEP_SYNTH, 16, &taken);
    check("set save, base 79: a rename not made answers OP1F_FAILED, the temporary file removed, the next call begins anew",
          a == OP1F_FAILED && removed && after == 1 && taken == 11 && sets_read == 2, format("%d %d %d %u %u", a, removed, after, taken, sets_read));
}

static void give_cases() {
    for (unsigned replaces = 0; replaces < 2; ++replaces) {
        fresh(replaces ? "give" : "give, a rename that does not replace");
        calling = 1;
        rename_replaces = replaces != 0;
        for (unsigned k = 0; k < 2; ++k) {
            stock_slots[k].assign(8, "{}");
            stock_types[k].clear();
            for (unsigned i = 0; i < 8; ++i) stock_types[k].push_back(k ? (i == 7 ? "dbox" : "drum") : (i == 1 ? "fm" : i == 2 ? "" : "sampler"));
        }
        typed_slots();
        sizes["user/audio/synth/synth_0.raw"] = 6;
        contents["user/audio/synth/synth_0.raw"] = "A-rec0";
        sizes["user/pf/tp/t1/synth_0.raw"] = 3;                       // an older give of that tape: replaced
        contents["user/pf/tp/t1/synth_0.raw"] = "old";
        sizes["user/audio/drum/drum_3.raw"] = 7;
        contents["user/audio/drum/drum_3.raw"] = "A-kit-3";
        steps_kept = true;
        step_keep();
        int a = op1f_sound_give(CARD, 0, "t1/synth_0", OP1F_KEEP_SYNTH, 0);
        std::string why;
        bool cut = one_file_each_step("A-rec0", "user/audio/synth/synth_0.raw", "user/pf/tp/t1/synth_0.raw", &why);
        if (replaces) {
            check("give: the slot's recording moved byte for byte, the slot's file gone, the pack's older one replaced, answers 1",
                  a == 1 && contents["user/pf/tp/t1/synth_0.raw"] == "A-rec0" && !sizes.count("user/audio/synth/synth_0.raw") && picked("copy").empty(),
                  format("%d ", a) + joined(events));
            check("give: a cut between each two steps leaves the recording in one file", cut && steps.size() == 2, why + " " + joined(events));
        } else {
            check("give: a rename that does not replace: the pack's older file removed, then the rename; a cut between leaves the recording in one file",
                  a == 1 && contents["user/pf/tp/t1/synth_0.raw"] == "A-rec0" && cut && steps.size() == 3
                  && picked("remove") == std::vector<std::string>{ "remove user/pf/tp/t1/synth_0.raw" }, format("%d ", a) + why + " " + joined(events));
        }
        if (!replaces) continue;
        a = op1f_sound_give(CARD, 0, "t1/drum_3", OP1F_KEEP_DRUM, 3);
        check("give: the drum's too", a == 1 && contents["user/pf/tp/t1/drum_3.raw"] == "A-kit-3" && !sizes.count("user/audio/drum/drum_3.raw"), joined(events));
        events.clear();
        sizes["user/audio/synth/synth_1.raw"] = 5;                    // left from a sampler before: the fm sound has none
        sizes["user/audio/synth/synth_4.raw"] = 0;
        sizes["user/audio/drum/drum_7.raw"] = 5;
        int none[5] = { op1f_sound_give(CARD, 0, "t1/synth_0", OP1F_KEEP_SYNTH, 0),   // given already: its file gone
                        op1f_sound_give(CARD, 0, "t1/synth_1", OP1F_KEEP_SYNTH, 1), op1f_sound_give(CARD, 0, "t1/synth_4", OP1F_KEEP_SYNTH, 4),
                        op1f_sound_give(CARD, 0, "t1/synth_5", OP1F_KEEP_SYNTH, 5), op1f_sound_give(CARD, 0, "t1/drum_7", OP1F_KEEP_DRUM, 7) };
        bool all = true;
        for (int n : none) all = all && n == OP1F_NO_FILE;
        check("give: OP1F_NO_FILE for a slot with no recording file, an empty one or a type with none; nothing touched",
              all && picked("rename").empty() && picked("remove").empty() && sizes.count("user/audio/synth/synth_1.raw") && sizes.count("user/audio/drum/drum_7.raw"),
              format("%d %d %d %d %d ", none[0], none[1], none[2], none[3], none[4]) + joined(events));
        sizes["user/audio/synth/synth_2.raw"] = 4;
        check("give: a slot whose type is not said gives the file it has", op1f_sound_give(CARD, 0, "t1/synth_2", OP1F_KEEP_SYNTH, 2) == 1);
        check("give: the slots file read once a frame a kind for the types", types_read == 2 && sets_read == 0 && sets_parsed_whole == 0,
              format("%u %u %u", types_read, sets_read, sets_parsed_whole));
        frames(1);
        sizes["user/audio/synth/synth_6.raw"] = 4;
        bytes[0x08023214u + 0xeu + 6u] = 1;
        bool recording = op1f_sound_give(CARD, 0, "t1/synth_6", OP1F_KEEP_SYNTH, 6) == 0;
        bytes[0x08023214u + 0xeu + 6u] = 0;
        words[A_DISK] = 1;
        bool disk = op1f_sound_give(CARD, 0, "t1/synth_6", OP1F_KEEP_SYNTH, 6) == 0;
        words[A_DISK] = 0;
        words[A_RUNNING] = list_job_at(0x0a000600u, LIST_DRUM, 1);
        bool list = op1f_sound_give(CARD, 0, "t1/synth_6", OP1F_KEEP_SYNTH, 6) == 0;
        words[A_RUNNING] = 0;
        frames(2);
        sizes["user/pf/tp/pad.json"] = 10;
        op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 6);
        bool queued = op1f_sound_give(CARD, 0, "t1/synth_6", OP1F_KEEP_SYNTH, 6) == 0;
        calling = 0;
        bool frame = op1f_sound_give(CARD, 0, "t1/synth_6", OP1F_KEEP_SYNTH, 6) == OP1F_NOT_NOW;
        check("give: not now as the save (its recording not yet in its file, the disk mode, a list job, a load of the slot), refused outside the frame",
              recording && disk && list && queued && frame && sizes.count("user/audio/synth/synth_6.raw"), format("%d %d %d %d %d", recording, disk, list, queued, frame));
    }
}

static void set_load_cases() {
    fresh("set load");
    calling = 1;
    sizes["user/pf/tp/t2/synth_slots.json"] = 100;
    sizes["user/pf/tp/t2/drum_slots.json"] = 100;
    int a = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 3, 0);
    int b = op1f_sound_set_load(CARD, 0, "t2/drum_slots", OP1F_KEEP_DRUM, 5, OP1F_SOUND_TAKE_FILE);
    op1f_sounds_key_turn();
    check("set load: queued and posted as op1f_sound_load, a bad flag refused", a == 1 && b == 1 && picked("post").size() == 2
          && op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 3, 1) == OP1F_BAD_VALUE, format("%d %d ", a, b) + joined(events));
    Job j;
    set_job(j, LIST_SYNTH_56, 3, "user/pf/tp/t2/synth_slots.json");
    unsigned* document = set_document();
    int ok = job_read(0, j, document);
    check("set load: element [slot] of the set taken at the job's read", ok == 1 && json_kind(document) == KIND_OBJECT && name_of(document) == "sound 3",
          format("%d ", ok) + name_of(document));
    unsigned char stock[0x1c] = { 0 };
    const void* got = op1f_sounds_raw_synth(j.b, (const FwString*)stock);
    Job d;
    set_job(d, LIST_DRUM_56, 5, "user/pf/tp/t2/drum_slots.json");
    unsigned* kit = set_document();
    job_read(1, d, kit);
    const void* got_drum = op1f_sounds_raw_drum(d.b, (const FwString*)stock);
    check("set load: the stock-named recording beside the set, synth_N.raw and drum_N.raw", got != stock && string_text(got) == "user/pf/tp/t2/synth_3.raw"
          && got_drum != stock && string_text(got_drum) == "user/pf/tp/t2/drum_5.raw" && name_of(kit) == "sound 5",
          string_text(got) + " " + (got_drum == stock ? std::string("stock's") : string_text(got_drum)));
    Job plain;
    set_job(plain, LIST_SYNTH_56, 3, "user/pf/tp/t2/pad.json");
    unsigned* object = json_document(nullptr);
    ok = list_set_take(0, "user/pf/tp/t2/pad.json", 1, object);
    got = op1f_sounds_raw_synth(plain.b, (const FwString*)stock);
    check("set load: a read that is not a set unbinds the job before: <name>.raw as op1f_sound_load", ok == 1 && sounds.set_job[0] == nullptr
          && string_text(got) == "user/pf/tp/t2/pad.raw", string_text(got));
    set_job(j, LIST_SYNTH_56, 3, "user/pf/tp/t2/synth_slots.json");
    unsigned* short_set = set_document(2);
    ok = job_read(0, j, short_set);
    check("set load: a set with no element for the slot: a null document, the read answers failed", ok == 0 && json_kind(short_set) == KIND_NULL,
          format("%d %u", ok, json_kind(short_set)));
    set_job(j, LIST_SYNTH_56, 3, "user/pf/tp/t2/synth_slots.json");
    words[A_RUNNING] = 0;
    unsigned* nobody = set_document();
    bool none = job_read(0, j, nobody) == 0;
    words[A_RUNNING] = (unsigned)(size_t)j.b;
    unsigned* elsewhere = set_document();
    bool other = list_set_take(0, "user/pf/tp/t3/synth_slots.json", 1, elsewhere) == 0;
    words[A_RUNNING] = (unsigned)(size_t)d.b;                          // a drum job running at a synth read
    unsigned* crossed = set_document();
    bool cross = job_read(0, j, crossed) == 0;
    check("set load: no job running, a job of another path or kind: not taken, the read answers failed", none && other && cross && sounds.set_job[0] == nullptr,
          format("%d %d %d", none, other, cross));
    unsigned* stock_list = set_document();
    set_job(j, LIST_SYNTH_56, 3, "user/synth/x/list.json");
    check("set load: a list read for a job not of a pack's folder left as it is", list_set_take(0, "user/synth/x/list.json", 1, stock_list) == 1
          && json_kind(stock_list) == KIND_LIST && json_size(stock_list) == 8);
    for (unsigned* v : json_made) delete[] v;
    json_made.clear();
    json_members.clear();
    json_lists.clear();
    json_texts.clear();
}

// Base 58: the unit's synth slots and the set t2/synth_slots, every slot a sampler but slot 1, an fm sound.
static void sampler_sets() {
    stock_slots[0].assign(8, "{}");
    stock_types[0].assign(8, "sampler");
    stock_types[0][1] = "fm";
    set_types["user/pf/tp/t2/synth_slots.json"] = stock_types[0];
}

static void take_cases() {
    // The take with the slot's old file removed by the job before (the job may delete it) and with it there.
    for (unsigned old = 0; old < 3; ++old) {
        fresh(old == 0 ? "take" : old == 1 ? "take over the slot's file" : "take, a rename that does not replace");
        rename_replaces = old != 2;
        sizes["user/pf/tp/t2/synth_slots.json"] = 100;
        sizes["user/pf/tp/t2/synth_4.raw"] = 6;
        contents["user/pf/tp/t2/synth_4.raw"] = "B-rec4";
        if (old) { sizes["user/audio/synth/synth_4.raw"] = 6; contents["user/audio/synth/synth_4.raw"] = "A-rec4"; }
        int a = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        op1f_sounds_key_turn();
        Job j;
        set_job(j, LIST_SYNTH_56, 4, "user/pf/tp/t2/synth_slots.json");
        job_read(0, j, set_document());
        steps_kept = true;
        step_keep();
        events.clear();
        const void* got = job_copy(0, j, "user/audio/synth/synth_4.raw");
        std::string why;
        bool cut = one_file_each_step("B-rec4", "user/pf/tp/t2/synth_4.raw", "user/audio/synth/synth_4.raw", &why);
        bool moved = a == 1 && got == nullptr && contents["user/audio/synth/synth_4.raw"] == "B-rec4" && !sizes.count("user/pf/tp/t2/synth_4.raw") && picked("copy").empty();
        if (old == 0)
            check("take: the pack's file renamed onto the slot's own, no copy, gone from the pack's folder", moved && steps.size() == 2, joined(events));
        else if (old == 1)
            check("take: the same over the slot's old file", moved && steps.size() == 2 && picked("remove").empty(), joined(events));
        else
            check("take: a rename that does not replace: the slot's old file removed, then the rename", moved && steps.size() == 3
                  && picked("remove") == std::vector<std::string>{ "remove user/audio/synth/synth_4.raw" }, joined(events));
        check("take: a cut between each two steps leaves the recording in one file", cut, why + " " + joined(events));
        if (old) continue;
        words[A_RUNNING] = 0;
        frames(1);
        check("take: said in one line once no list job runs", lines.size() == 1
              && lines[0].find("sounds: 1 recording(s) taken into their slots' files by rename, 0 of the slots' own moved beside the set first, 0 copied as before (not renamed), 0 in neither file") != std::string::npos, joined(lines));
        for (unsigned* v : json_made) delete[] v;
        json_made.clear(); json_members.clear(); json_lists.clear(); json_texts.clear();
    }
    // Without the flag, a stopped job, a rename not made: the job's copy, the pack's file stays.
    for (unsigned way = 0; way < 3; ++way) {
        fresh(way == 0 ? "take, no flag" : way == 1 ? "take, stopped" : "take, not renamed");
        sizes["user/pf/tp/t2/drum_slots.json"] = 100;
        sizes["user/pf/tp/t2/drum_2.raw"] = 6;
        contents["user/pf/tp/t2/drum_2.raw"] = "B-kit2";
        op1f_sound_set_load(CARD, 0, "t2/drum_slots", OP1F_KEEP_DRUM, 2, way == 0 ? 0u : (unsigned)OP1F_SOUND_TAKE_FILE);
        op1f_sounds_key_turn();
        Job j;
        set_job(j, LIST_DRUM_56, 2, "user/pf/tp/t2/drum_slots.json");
        job_read(1, j, set_document());
        if (way == 1) bytes[A_STOPPED] = 1;
        if (way == 2) rename_fails = true;
        events.clear();
        const void* got = job_copy(1, j, "user/audio/drum/drum_2.raw");
        bool copied = got != nullptr && string_text(got) == "user/pf/tp/t2/drum_2.raw" && sizes.count("user/pf/tp/t2/drum_2.raw") && picked("copy").size() == 1;
        if (way == 0) check("take: without the flag the recording copied, the pack's file stays", copied && contents["user/audio/drum/drum_2.raw"] == "B-kit2", joined(events));
        if (way == 1) check("take: a stopped job copies as before, the pack's file stays", copied && picked("rename").empty(), joined(events));
        if (way == 2) check("take: a rename not made leaves the job's copy, the pack's file stays", copied && sounds.take_failed == 1, joined(events));
        for (unsigned* v : json_made) delete[] v;
        json_made.clear(); json_members.clear(); json_lists.clear(); json_texts.clear();
    }
    // A take holds while a load of the slot waits or runs.
    fresh("take held");
    sizes["user/pf/tp/t2/synth_slots.json"] = 100;
    sizes["user/pf/tp/pad.json"] = 10;
    op1f_sound_load(CARD, 0, "pad", OP1F_KEEP_SYNTH, 1);
    bool queued = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 1, OP1F_SOUND_TAKE_FILE) == 0;
    bool other = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 2, OP1F_SOUND_TAKE_FILE) == 1;
    bool plain = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 1, 0) == 1;
    op1f_sounds_key_turn();
    words[A_RUNNING] = list_job_at(0x0a000600u, LIST_SYNTH, 5);
    frames(1);
    bool running = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 5, OP1F_SOUND_TAKE_FILE) == 0;
    words[A_RUNNING] = 0;
    frames(1);
    bool seen = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 5, OP1F_SOUND_TAKE_FILE) == 0;
    frames(1);
    bool clear = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 5, OP1F_SOUND_TAKE_FILE) == 1;
    check("take: answers 0 while a load of the slot waits, runs or was seen at the last frame; another slot or no flag queued",
          queued && other && plain && running && seen && clear, format("%d %d %d %d %d %d", queued, other, plain, running, seen, clear));

    // A take asked again after a cut: the recording already renamed onto the slot's own file, none beside the set. The
    // list job removes the slot's own recording file when it starts (0x8d4eac64, the first call of 0x8d4ecb04 and of
    // 0x8d4ec194), before its read: so the call moves it beside the set, and the job takes it back by rename.
    {
        fresh("take, the slot's own moved beside the set first");
        set_active(0);
        sampler_sets();
        sizes["user/pf/tp/t2/synth_slots.json"] = 100;
        sizes["user/audio/synth/synth_4.raw"] = 6;
        contents["user/audio/synth/synth_4.raw"] = "B-rec4";
        steps_kept = true;
        step_keep();
        int a = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        std::string at_call = joined(picked("rename"));
        op1f_sounds_key_turn();
        Job j;
        set_job(j, LIST_SYNTH_56, 4, "user/pf/tp/t2/synth_slots.json");
        int removed = file_remove("user/audio/synth/synth_4.raw");                // the job's start
        unsigned* element = set_document();
        int ok = job_read(0, j, element);
        unsigned char stock[0x1c] = { 0 };
        std::string load = string_text(op1f_sounds_raw_synth(j.b, (const FwString*)stock));
        bool there = sizes.count(load) && contents[load] == "B-rec4";
        const void* got = job_copy(0, j, "user/audio/synth/synth_4.raw");
        std::string why;
        bool cut = one_file_each_step("B-rec4", "user/audio/synth/synth_4.raw", "user/pf/tp/t2/synth_4.raw", &why);
        words[A_RUNNING] = 0;
        frames(1);
        std::string said = joined(lines);
        check("take after a cut: the slot's own moved beside the set at the call, the job's removal finds none, loaded from beside, renamed back: its bytes kept",
              a == 1 && at_call == "rename user/audio/synth/synth_4.raw user/pf/tp/t2/synth_4.raw" && removed == -1 && ok == 1 && name_of(element) == "sound 4"
              && load == "user/pf/tp/t2/synth_4.raw" && there && got == nullptr && contents["user/audio/synth/synth_4.raw"] == "B-rec4"
              && !sizes.count("user/pf/tp/t2/synth_4.raw") && picked("copy").empty(), at_call + " | " + load + " | " + joined(events));
        check("take after a cut: a cut between each two steps leaves the recording in one file", cut, why + " " + joined(events));
        check("take after a cut: said as moved beside the set first",
              said.find("sounds: 1 recording(s) taken into their slots' files by rename, 1 of the slots' own moved beside the set first, 0 copied as before (not renamed), 0 in neither file") != std::string::npos, said);
        for (unsigned* v : json_made) delete[] v;
        json_made.clear(); json_members.clear(); json_lists.clear(); json_texts.clear();
    }
    // Neither file: the take goes on; the job's read of the recording fails, and it makes no copy (the sound with no
    // recording).
    {
        fresh("take, neither file");
        set_active(0);
        sizes["user/pf/tp/t2/synth_slots.json"] = 100;
        int a = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        bool quiet = picked("rename").empty() && picked("remove").empty();
        op1f_sounds_key_turn();
        Job j;
        set_job(j, LIST_SYNTH_56, 4, "user/pf/tp/t2/synth_slots.json");
        unsigned* element = set_document();
        int ok = job_read(0, j, element);
        unsigned char stock[0x1c] = { 0 };
        std::string load = string_text(op1f_sounds_raw_synth(j.b, (const FwString*)stock));
        words[A_RUNNING] = 0;
        frames(1);
        std::string said = joined(lines);
        check("take, neither file: queued, nothing renamed or removed at the call, the load from beside the set (no file), said as in neither",
              a == 1 && quiet && ok == 1 && load == "user/pf/tp/t2/synth_4.raw" && !sizes.count("user/audio/synth/synth_4.raw")
              && said.find("0 of the slots' own moved beside the set first, 0 copied as before (not renamed), 1 in neither file") != std::string::npos,
              load + " | " + joined(events) + " | " + said);
        for (unsigned* v : json_made) delete[] v;
        json_made.clear(); json_members.clear(); json_lists.clear(); json_texts.clear();
    }
    // A slot whose type has no recording: its file is not moved (the job's own removal as before); not from the frame
    // function: OP1F_NOT_NOW; a move not made: OP1F_FAILED, the slot's file whole, nothing queued.
    {
        fresh("take, the slot's own not moved");
        set_active(0);
        sampler_sets();
        sizes["user/pf/tp/t2/synth_slots.json"] = 100;
        sizes["user/audio/synth/synth_1.raw"] = 6;                                 // slot 1: an fm sound
        sizes["user/audio/synth/synth_4.raw"] = 6;
        contents["user/audio/synth/synth_4.raw"] = "B-rec4";
        int fm = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 1, OP1F_SOUND_TAKE_FILE);
        bool fm_still = picked("rename").empty() && sizes.count("user/audio/synth/synth_1.raw");
        calling = 0;
        int input = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        calling = 1;
        sounds.moved_this_frame = 0;                                               // the next frame (fm's check was this one's)
        rename_fails = true;
        int failed = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        rename_fails = false;
        check("take after a cut: a type with no recording not moved; not from the frame function OP1F_NOT_NOW; a move not made OP1F_FAILED, said, nothing queued",
              fm == 1 && fm_still && input == OP1F_NOT_NOW && failed == OP1F_FAILED && sounds.in == 1 && contents["user/audio/synth/synth_4.raw"] == "B-rec4"
              && !sizes.count("user/pf/tp/t2/synth_4.raw") && lines.size() == 1 && lines[0].find("could NOT move user/audio/synth/synth_4.raw beside the set") != std::string::npos,
              format("%d %d %d ", fm, input, failed) + joined(events) + " | " + joined(lines));
    }
    // No move wanted. The slot has no file of its own: nothing read, queued at once, from the input function too. The
    // slot's file there: from the frame function only, held before anything is read (OP1F_NOT_NOW from the input
    // function, 0 for a second such call in the frame); the set's sound for the slot has no recording: the slot's file
    // left to the job's own removal, as the unit's load does, and queued.
    {
        fresh("take, no move wanted");
        set_active(0);
        sampler_sets();
        set_types["user/pf/tp/t2/synth_slots.json"][4] = "fm";
        sizes["user/pf/tp/t2/synth_slots.json"] = 100;
        sizes["user/audio/synth/synth_4.raw"] = 6;
        sizes["user/audio/synth/synth_6.raw"] = 6;
        contents["user/audio/synth/synth_4.raw"] = "A-rec4";
        calling = 0;
        int none = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 5, OP1F_SOUND_TAKE_FILE);
        int input = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        unsigned reads = sets_read + set_type_reads;
        calling = 1;
        int fm = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        unsigned checked = sets_read + set_type_reads;
        int again = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 6, OP1F_SOUND_TAKE_FILE);
        check("take, no move wanted: queued from the input function with no slot file; the slot's file there: OP1F_NOT_NOW from the input function and 0 for a second in the frame, nothing read for them; not moved when the set's sound has no recording",
              none == 1 && input == OP1F_NOT_NOW && reads == 0 && fm == 1 && again == 0 && sets_read + set_type_reads == checked && sounds.in == 2
              && picked("rename").empty() && contents["user/audio/synth/synth_4.raw"] == "A-rec4" && sizes.count("user/audio/synth/synth_6.raw")
              && sounds.take_kept == 0, format("%d %d %u %d %d ", none, input, reads, fm, again) + joined(events));
    }
    // One move a frame: a second take that wants one answers 0 until the next frame.
    {
        fresh("take, one move a frame");
        set_active(0);
        sampler_sets();
        sizes["user/pf/tp/t2/synth_slots.json"] = 100;
        sizes["user/audio/synth/synth_4.raw"] = 6;
        sizes["user/audio/synth/synth_6.raw"] = 6;
        int first = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        int second = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 6, OP1F_SOUND_TAKE_FILE);
        bool one = picked("rename").size() == 1 && sizes.count("user/audio/synth/synth_6.raw");
        frames(1);
        int next = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 6, OP1F_SOUND_TAKE_FILE);
        check("take, one move a frame: the second answers 0 with its file in place, moved at the next frame", first == 1 && second == 0 && one && next == 1
              && sizes.count("user/pf/tp/t2/synth_6.raw") && !sizes.count("user/audio/synth/synth_6.raw") && sounds.take_kept == 2, format("%d %d %d ", first, second, next) + joined(events));
    }
    // Disk mode open: 0 before any file call.
    {
        fresh("take, disk mode open");
        sampler_sets();
        sizes["user/pf/tp/t2/synth_slots.json"] = 100;
        sizes["user/audio/synth/synth_4.raw"] = 6;
        words[A_DISK] = 1;
        int a = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        words[A_DISK] = 0;
        check("take, disk mode open: 0, no size asked, nothing read, renamed or queued", a == 0 && size_asks == 0 && sets_read == 0 && set_type_reads == 0
              && events.empty() && sounds.in == 0, format("%d %u ", a, size_asks) + joined(events));
    }
    // Beside the set at the call and at the job's read, gone by the copy place: still no copy over the slot's file.
    fresh("take, gone at the copy place");
    sizes["user/pf/tp/t2/synth_slots.json"] = 100;
    sizes["user/pf/tp/t2/synth_4.raw"] = 6;
    sizes["user/audio/synth/synth_4.raw"] = 5;
    contents["user/audio/synth/synth_4.raw"] = "A-old";
    int beside_there = op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
    bool not_moved = picked("rename").empty();
    op1f_sounds_key_turn();
    {
        Job j;
        set_job(j, LIST_SYNTH_56, 4, "user/pf/tp/t2/synth_slots.json");
        job_read(0, j, set_document());
        sizes.erase("user/pf/tp/t2/synth_4.raw");
        events.clear();
        const void* got = job_copy(0, j, "user/audio/synth/synth_4.raw");
        check("take: the set's recording gone by the copy place: nothing copied or renamed, counted in neither", beside_there == 1 && not_moved && got == nullptr
              && events.empty() && contents["user/audio/synth/synth_4.raw"] == "A-old" && sounds.take_kept == 0 && sounds.take_missing == 1, joined(events));
        for (unsigned* v : json_made) delete[] v;
        json_made.clear(); json_members.clear(); json_lists.clear(); json_texts.clear();
    }

    // The queue's own look at a take, inside its mask (two threads asking a take of one slot at once).
    fresh("take queued once");
    sizes["user/pf/tp/t2/synth_slots.json"] = 100;
    int first = queue_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 3, OP1F_SOUND_TAKE_FILE);
    int second = queue_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 3, OP1F_SOUND_TAKE_FILE);
    int third = queue_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 3, 0);
    check("take: the queue's own look, in its mask, queues one take a slot", first == 1 && second == 0 && third == 1 && sounds.in == 2,
          format("%d %d %d", first, second, third));

    // op1f_sound_busy through a take: 1 until the rename and the job's end, 0 two frames after; the same after a copy.
    for (unsigned fallback = 0; fallback < 2; ++fallback) {
        fresh(fallback ? "busy, a copy" : "busy");
        set_active(0);
        rename_fails = fallback != 0;
        sizes["user/pf/tp/t2/synth_slots.json"] = 100;
        sizes["user/pf/tp/t2/synth_4.raw"] = 6;
        contents["user/pf/tp/t2/synth_4.raw"] = "B-rec4";
        bool none = op1f_sound_busy(OP1F_KEEP_SYNTH, 4) == 0;
        op1f_sound_set_load(CARD, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, 4, OP1F_SOUND_TAKE_FILE);
        std::string seen = format("%d", op1f_sound_busy(OP1F_KEEP_SYNTH, 4));              // queued
        op1f_sounds_key_turn();
        seen += format("%d", op1f_sound_busy(OP1F_KEEP_SYNTH, 4));                         // posted
        Job j;
        set_job(j, LIST_SYNTH_56, 4, "user/pf/tp/t2/synth_slots.json");
        job_read(0, j, set_document());
        frames(2);
        seen += format("%d", op1f_sound_busy(OP1F_KEEP_SYNTH, 4));                         // its job runs
        listed(SYNTH, 4, "user/pf/tp/t2/synth_slots.json");
        bytes[A_FLAG_SYNTH] = 0;
        op1f_sounds_key_turn();
        frames(2);
        seen += format("%d", op1f_sound_busy(OP1F_KEEP_SYNTH, 4));                         // applied, told loaded; no rename yet
        bool before = sizes.count("user/pf/tp/t2/synth_4.raw") && !sizes.count("user/audio/synth/synth_4.raw");
        job_copy(0, j, "user/audio/synth/synth_4.raw");
        seen += format("%d", op1f_sound_busy(OP1F_KEEP_SYNTH, 4));                         // renamed or copied, the job still running
        words[A_RUNNING] = 0;
        frames(1);
        seen += format("%d", op1f_sound_busy(OP1F_KEEP_SYNTH, 4));                         // the job gone one frame
        frames(2);
        seen += format("%d", op1f_sound_busy(OP1F_KEEP_SYNTH, 4));                         // two frames more with nothing moving: ended
        bool landed = contents["user/audio/synth/synth_4.raw"] == "B-rec4" && sizes.count("user/pf/tp/t2/synth_4.raw") == (fallback ? 1u : 0u);
        if (!fallback)
            check("busy: 1 from a take's call through its post, its job and its apply (told loaded) until the rename, 0 once the job is gone and two frames saw nothing move",
                  none && before && landed && seen == "1111110", seen + " " + joined(events));
        else
            check("busy: the same when the take falls back to the job's copy", none && before && landed && seen == "1111110", seen + " " + joined(events));
        for (unsigned* v : json_made) delete[] v;
        json_made.clear(); json_members.clear(); json_lists.clear(); json_texts.clear();
    }
    check("busy: a bad kind or slot refused below 0", op1f_sound_busy(0, 0) < 0 && op1f_sound_busy(OP1F_KEEP_TAPE, 0) < 0 && op1f_sound_busy(OP1F_KEEP_DRUM, 8) < 0
          && op1f_sound_busy(OP1F_KEEP_DRUM, -1) < 0);
}

int main() {
    queue_cases();
    apply_cases();
    batch_cases();
    raw_cases();
    save_cases();
    list_job_cases();
    type_cases();
    folder_cases();
    stopped_cases();
    guard_cases();
    names_cases();
    set_save_cases();
    give_cases();
    set_load_cases();
    take_cases();
    line_cases();
    unsigned failed = 0;
    for (const std::string& name : named_order) {
        const Named& n = named[name];
        printf("check %s: %s\n", n.fails ? "FAIL" : "ok", name.c_str());
        failed += n.fails ? 1 : 0;
    }
    if (failed) {
        printf("sound files host test: %u check(s) failed\n", failed);
        return 1;
    }
    printf("sound files host test: ok\n");
    return 0;
}
