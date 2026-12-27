// Host test of the tapes asked for by a pack (module/build_b83_tape_asks.cpp, as it is): what an ask's record and moment
// must be; one ask at a time, and none beside a capture or a write; a load run only while the display thread stands
// still, in the order the unit needs, and DONE only behind the packs' `changed`; the display thread let go when the key
// thread does not come or does not end; what makes a load give up with nothing changed; the members that follow; a new
// tape in the list's own order, or no room; a delete, a label; an ask ended while it waits and while it runs; the places
// hidden, the tape the list's delete loads next; the word that a tape stands beside another; the list's row; the undo steps
// kept over a switch and put back only on the tape they are of, the room and the parts they are kept with, the four blocks given
// back; the tape left with its place and settings as they were at that moment, whatever the background worker has to do, and
// nothing of one tape in the other's document; the list on the screen made anew.
//
// The firmware is a model here: eight places with a label, a type and a document, the loaded place, the transport, the
// saver asked and run by the background worker, the edit queue, the tape's service, the undo's eight records with the chunks'
// bytes, the tapes' files, the list's rows. The threads are one: a wake runs the key thread's turn at once, as its rank does on the
// unit, a sleep of the display thread too; a sleep anywhere moves the time and the worker. The words the frame side and the turn share
// are the unit's own, so a run that does not end is made by hand.
// Built for a 32-bit target (the card header holds four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/tape_asks_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_tape_asks.py runs it. VERBOSE=1 prints the base's lines.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

typedef unsigned int u32;
static bool verbose = getenv("VERBOSE") != 0;
static std::vector<std::string> lines;
extern "C" void op1f_log(int level, const char*, int, const char* format, ...) {
    char line[300];
    va_list a; va_start(a, format); vsnprintf(line, sizeof line, format, a); va_end(a);
    lines.push_back(line);
    if (verbose) fprintf(stderr, "[%d] %s\n", level, line);
}

#include "../../../module/build_r6e_card.h"

// ---------------------------------------------------------------- the model

struct Value { int number; unsigned char kind, rest[3]; u32 more[2]; };          // the kind at +4, as the units read it
struct Tape { std::string label; int type; std::map<std::string, Value> doc; };
static Tape tapes[8];
static u32 entries = 8;                                                          // of the index
static volatile int w_transport, w_tape, w_disk, w_version;
static volatile unsigned char w_recording, w_held[24 * 28];
static bool saver_asked, worker_runs, worker_in;                                  // the worker: asked, running now, inside the unit's function
static u32 worker_rank = 1, saves, saves_by_key;                                  // its rank; the runs of the unit's function, and the key thread's of them
static void (*in_save)();                                                        // run in the middle of the worker's
static volatile u32 w_mode, w_screen;
static unsigned char* volatile w_list;
static u32 index_word[4], index_lock;
static int lock_depth, mask_depth, wrong;                                        // wrong: a call the firmware would stop on
static u32 now_ms, now_cycles, sleeps, calls_now;
static bool key_away, key_runs, key_turns_on, untold, capture_busy, write_busy;
static u32 tape_lock;
static int saver_left, edits_left, flush_left, slept_before_load;                // what is left of their work: sleeps (the saver's: until its turn), calls; -1 without end
static int audio_left, place_left, document_lock, document_takes;                // the audio of a recording still to write; the sleeps the worker is in the function; the document's lock
static bool load_stuck, load_lost, clear_lost, play_again;
static int values_live;
static std::string calls;                                                        // the firmware's calls, in order
static std::map<std::string, Value> in_use;                                      // what the unit plays with: the saver's source
static std::map<std::string, Value> read_at_load;                                // the document as the unit's own load reads it
static void (*in_clear)();                                                       // run inside the delete's own call
static std::vector<const Op1fCard*> cards;
static void (*told)();                                                           // the packs' `changed`
static std::string picked;

static Value number(int n, int kind = 2) { Value v; memset(&v, 0, sizeof v); v.number = n; v.kind = (unsigned char)kind; return v; }
extern "C" void op1f_tape_saver(void* saver);
static int saver_object;
// The unit's function that puts what is in use into the loaded tape's document: the worker's, or the base's own call.
static void model_save(void* saver) {
    if (saver != &saver_object || mask_depth || (!worker_runs && !key_runs)) ++wrong;
    if (worker_in) ++wrong;                                                      // two in it at once
    ++saves; if (!worker_runs) ++saves_by_key;
    if (w_tape < 0) return;
    if (w_transport != 0 && !worker_runs) ++wrong;                               // the place of a tape that still runs
    if (worker_runs && in_save) { worker_in = true; in_save(); worker_in = false; }
    for (auto& m : in_use) tapes[w_tape].doc[m.first] = m.second;
}
static void worker() {                                                           // its loop comes to the saver
    if (!saver_asked) return;
    saver_asked = false; worker_runs = true;
    op1f_tape_saver(&saver_object);
    worker_runs = false;
}
static void saver_step() {
    if (audio_left > 0 && --audio_left == 0) w_held[28 * 2 + 4] = 0;
    if (saver_left > 0 && --saver_left == 0 && !key_runs) worker();
}
extern "C" void op1f_tape_asks_turn(void);
static void inside_ends();
static void model_sleep(int seconds, int ms) {
    u32 all = (u32)(seconds * 1000 + ms);
    sleeps += all;
    for (u32 i = 0; i < all; ++i) { now_cycles += 400000u; saver_step(); if (edits_left > 0) --edits_left; if (place_left > 0 && --place_left == 0) inside_ends(); }
    if (!key_runs && !key_away) { key_runs = true; op1f_tape_asks_turn(); key_runs = false; }
}
static int model_edits_busy() { return edits_left != 0; }

// The loaded tape's undo as the firmware keeps it, what the tapes' files hold of it, and another pack's table beside each record.
enum { RECORD = 22160, MAP = 3876, CHUNKS = 8192, EXT = 20 };
static unsigned char u_records[8 * RECORD], u_refs[CHUNKS];
static volatile int u_live, u_steps, u_cursor;
static u32 u_ext[8][EXT];                                                        // the other pack's chunks: 0 none, else the chunk + 1
static void* volatile u_fades[4];
static std::set<void*> fades_out;                                                // the blocks of that heap not given back
static u32 fade_next, tape_depth, parts_called;
static struct Disk { unsigned short map[MAP]; std::map<int, std::vector<u32>> clips; u32 ext[EXT], sound[CHUNKS]; } disk[8];
static void (*opened)();                                                         // run right behind the open, before the base's look
static bool edits_in_lock, ext_by_part;                                          // ext_by_part: the pack clears and fills its table itself, as `8 tracks` does
static unsigned short* map_of(int r) { return (unsigned short*)(u_records + r * RECORD); }
static u32* clip_of(int r, int c) { return (u32*)(u_records + r * RECORD + 7752 + c * 28); }
static unsigned char* bits_of(int r) { return u_records + r * RECORD + 22088; }
static u32* tag_of(int r) { return (u32*)(u_records + r * RECORD + 22156); }
static void undo_open(int place) {
    memset(u_refs, 0, sizeof u_refs); memset(u_ext, 0, sizeof u_ext);
    for (int r = 0; r < 8; ++r) memset(map_of(r), 0xff, MAP * 2);
    u_live = u_cursor = 0; u_steps = 1;
    memcpy(map_of(0), disk[place].map, MAP * 2);
    for (int e = 0; e < MAP; ++e) if (map_of(0)[e] != 0xffff) u_refs[map_of(0)[e]] |= 1;
    memset(bits_of(0), 0, 64);
    for (auto& c : disk[place].clips) { memcpy(clip_of(0, c.first), c.second.data(), 28); bits_of(0)[c.first >> 3] |= 1 << (c.first & 7); }
    *(u32*)(u_records + 22152) = 512 - (u32)disk[place].clips.size();
    for (int i = 0; i < EXT; ++i) if ((u_ext[0][i] = disk[place].ext[i]) != 0) u_refs[u_ext[0][i] - 1] |= 1;
    for (auto& f : u_fades) { void* block = (void*)(size_t)(0x1000 + 16 * ++fade_next); f = block; fades_out.insert(block); }
}
static void undo_close(int place) {
    memcpy(disk[place].map, map_of(u_live), MAP * 2);
    memcpy(disk[place].ext, u_ext[u_live], sizeof u_ext[0]);
    disk[place].clips.clear();
    for (int c = 0; c < 512; ++c) if (bits_of(u_live)[c >> 3] >> (c & 7) & 1) disk[place].clips[c] = std::vector<u32>(clip_of(u_live, c), clip_of(u_live, c) + 7);
}
static void model_undo_live(int r) {
    if (tape_depth != 1 || r < 0 || r >= u_steps || !key_runs) ++wrong;
    u_live = r;
}
static void model_block_free(void* block) {                                      // the background worker's, at its own rank, with no other thread between
    if (mask_depth != 1 || !worker_runs || worker_rank != 1 || !fades_out.erase(block)) ++wrong;
    for (auto& f : u_fades) if (f == block) ++wrong;
}
static int chunk_free() { for (int n = 0; n < CHUNKS; ++n) { int c = (u_cursor + n) % CHUNKS; if (!u_refs[c]) { u_cursor = (c + 1) % CHUNKS; return c; } } ++wrong; return 0; }
// An edit of the owner's: a step begun as the unit begins one, a chunk of a track written, a clip put there; `ext`: one of the other pack's too.
static void edit(int entry, u32 sound, bool ext = false) {
    if (u_live == 7) {
        for (int r = 0; r < 7; ++r) { memcpy(u_records + r * RECORD, u_records + (r + 1) * RECORD, RECORD); memcpy(u_ext[r], u_ext[r + 1], sizeof u_ext[0]); }
        for (auto& b : u_refs) b >>= 1;
        --u_live;
    }
    int now = u_live + 1;
    for (auto& b : u_refs) { b &= (1 << now) - 1; if (b >> u_live & 1) b |= 1 << now; }
    memcpy(u_records + now * RECORD, u_records + u_live * RECORD, RECORD);
    memcpy(u_ext[now], u_ext[u_live], sizeof u_ext[0]);
    u_live = now; u_steps = now + 1;
    *tag_of(now) = sound * 3;
    auto held = [&](int c) { return c >= 0 && u_refs[c] == 1 << now; };
    int old = map_of(now)[entry] == 0xffff ? -1 : map_of(now)[entry], c = held(old) ? old : chunk_free();
    if (old >= 0) u_refs[old] &= ~(1 << now);
    u_refs[c] |= 1 << now; map_of(now)[entry] = (unsigned short)c; disk[w_tape].sound[c] = sound;
    int slot = (int)(sound * 7 % 512);
    u32 clip[7] = { (u32)entry / 969, 0xffffffffu, sound, 5, 0xffffffffu, (u32)entry * 16384, (u32)entry * 16384 + sound };
    memcpy(clip_of(now, slot), clip, 28); bits_of(now)[slot >> 3] |= 1 << (slot & 7);
    if (ext) {
        int i = (int)(sound % EXT), was = (int)u_ext[now][i] - 1, e = held(was) ? was : chunk_free();
        if (was >= 0) u_refs[was] &= ~(1 << now);
        u_refs[e] |= 1 << now; u_ext[now][i] = (u32)e + 1; disk[w_tape].sound[e] = sound + 1000;
    }
}
static void undo() { if (u_live > 0) --u_live; }
static void redo() { if (u_live + 1 < u_steps) ++u_live; }
// Everything the unit and the ear can tell of the undo: the words, the chunks' bytes, and for each record its map, its clips,
// its tag, the other pack's chunks, and the sound under each of them.
static std::string undo_state() {
    std::string out;
    auto add = [&](const void* p, size_t n) { out.append((const char*)p, n); };
    int words[3] = { u_live, u_steps, u_cursor };
    add(words, sizeof words); add(u_refs, sizeof u_refs);
    for (int r = 0; r < u_steps; ++r) {
        add(map_of(r), MAP * 2); add(bits_of(r), 64); add(tag_of(r), 4); add(u_ext[r], sizeof u_ext[0]);
        for (int c = 0; c < 512; ++c) if (bits_of(r)[c >> 3] >> (c & 7) & 1) add(clip_of(r, c), 28);
        for (int e = 0; e < MAP; ++e) if (map_of(r)[e] != 0xffff) add(&disk[w_tape].sound[map_of(r)[e]], 4);
        for (u32 x : u_ext[r]) if (x) add(&disk[w_tape].sound[x - 1], 4);
    }
    return out;
}
static void ext_take(unsigned r, void* to) { if (tape_depth != 1 || !key_runs) ++wrong; ++parts_called; for (int i = 0; i < EXT; ++i) ((unsigned short*)to)[i] = (unsigned short)(u_ext[r][i] - 1); }   // half-words, 0xffff for none
static void ext_put(unsigned r, const void* from) { if (tape_depth != 1 || !key_runs) ++wrong; ++parts_called; for (int i = 0; i < EXT; ++i) u_ext[r][i] = (((const unsigned short*)from)[i] + 1) & 0xffff; }
static u32 u_word[8];                                                            // a second part's, one word a record
static void word_take(unsigned r, void* to) { *(u32*)to = u_word[r]; }
static void word_put(unsigned r, const void* from) { u_word[r] = *(const u32*)from; }
static u32 ask_held_now();
static void (*in_switch)();                                                      // run where the tape left goes, and under its lock before it
static int model_service(int flush) {
    if (flush != 1) ++wrong;
    if (play_again) { play_again = false; w_transport = 1; }
    if (flush_left < 0) return 1;
    if (flush_left > 0) { --flush_left; return 1; }
    calls += "flushed ";
    return 0;
}
static int wakes;
static bool wake_runs = true;
static long long disk_free = 1ll << 33;                  // the disk's free bytes, more than a word holds
static unsigned disk_looks;
static long long model_free_space(const char* path) {    // the disk's lock may be held long by another thread: never under the hold
    ++disk_looks;
    if (!key_runs || ask_held_now() || strcmp(path, "/yaffs2") != 0) ++wrong;
    return disk_free;
}
static void model_wake() {                                                       // the key thread's rank is over the display thread's
    ++wakes;
    if (mask_depth) ++wrong;
    if (wake_runs && !key_runs && !key_away) { key_runs = true; op1f_tape_asks_turn(); key_runs = false; }
}
static void model_stop() { calls += "stop "; w_transport = 0; }
extern "C" void op1f_tape_ask_loading(int fresh);
static void model_eject() {
    if (w_tape < 0) return;
    if (worker_in) ++wrong;                                                      // the worker at work on a document that goes
    if (in_switch) in_switch();
    calls += "eject ";
    w_transport = 0;
    undo_close(w_tape);
    w_tape = -1;
}
static int model_empty(int place) {
    if (lock_depth || place < 0 || (u32)place >= entries) { ++wrong; return 1; }
    return tapes[place].label == "(empty)";
}
static void model_load(int place, int fresh) {
    calls += "load" + std::to_string(place) + (fresh ? "fresh " : " ");
    if (!key_runs || model_empty(place)) ++wrong;
    slept_before_load = (int)sleeps;
    model_eject();
    if (load_lost) return;
    w_tape = place;
    undo_open(place);
    if (opened) opened();
    if (in_switch) in_switch();                                                  // the tape loaded, what is in use still the other's
    op1f_tape_ask_loading(fresh);                                                // the base's place at the settings' load
    read_at_load = tapes[place].doc;
    if (!fresh) in_use = tapes[place].doc;
    untold = true;
}
static int model_free() { for (u32 i = 0; i < entries; ++i) if (tapes[i].label == "(empty)") return (int)i; return -1; }
static void model_label(int place, const void* text) { tapes[place].label = *(const char* const*)text; calls += "label" + std::to_string(place) + " "; }
static void model_clear(int place) {
    calls += "clear" + std::to_string(place) + " ";
    if (in_clear) in_clear();
    if (!clear_lost) tapes[place].label = "(empty)";
}
static void model_select(int place) { picked += "select" + std::to_string(place) + " "; }
static int model_place_type(int place) { if (model_empty(place)) ++wrong; return tapes[place].type; }
static void model_format(int place, int type, int empty) {
    if (w_tape >= 0 || empty != 1) ++wrong;
    calls += "format" + std::to_string(place) + "type" + std::to_string(type) + " ";
    tapes[place].type = type;
    tapes[place].doc.clear();
    memset(disk[place].map, 0xff, sizeof disk[place].map); memset(disk[place].ext, 0, sizeof disk[place].ext); disk[place].clips.clear();
}
static int model_tape_type() { if (w_tape < 0) { ++wrong; return 0; } return tapes[w_tape].type; }
static void model_pick(int place, int type) { picked += "stock" + std::to_string(place) + "type" + std::to_string(type) + " "; }
static void model_text(void* text, const char* chars) {
    for (u32 i = 0; i < 7; ++i) if (((u32*)text)[i] != 0) ++wrong;                  // zeroed, as the base's other units hand it
    *(const char**)text = chars;
}
static void model_lock(void* lock) {
    if (lock == &document_lock) { if (!key_runs || ask_held_now() || worker_in) ++wrong; ++document_takes; return; }
    if (lock == &tape_lock) { if (tape_depth++ || !key_runs) ++wrong; if (edits_in_lock) edits_left = 1; if (edits_in_lock && in_switch) in_switch(); return; }
    if (lock != &index_lock || lock_depth) ++wrong;
    ++lock_depth;
}
static void model_unlock(void* lock) {
    if (lock == &document_lock) return;
    if (lock == &tape_lock) { if (tape_depth-- != 1) ++wrong; return; }
    if (lock != &index_lock || lock_depth != 1) ++wrong;
    --lock_depth;
}
static void* model_saver() { return &saver_object; }
static int saver_takes;                                                          // the sleeps until the worker comes to a save
static void model_notify(void* saver) { if (saver != &saver_object) ++wrong; saver_asked = true; saver_left = saver_takes; }
static Value root_value;
static void* model_root() { if (w_tape < 0) ++wrong; return &root_value; }
static int model_set(int db, const char* key, const void* value) { if (db != 2 || w_tape < 0) ++wrong; tapes[w_tape].doc[key] = *(const Value*)value; return 0; }
static void model_make(void* value, int kind) { memset(value, 0, 12); ((Value*)value)->kind = (unsigned char)kind; ++values_live; }
static void* model_assign(void* to, const void* from) { memcpy(to, from, 12); return to; }
static void model_destroy(void*) { --values_live; }
static int model_has(const void* value, const char* key) { if (value != &root_value) ++wrong; return tapes[w_tape].doc.count(key) ? 1 : 0; }
static const void* model_member(const void*, const char* key) { return &tapes[w_tape].doc[key]; }
static u32 model_size(const void* value) { if (value != index_word || lock_depth != 1) ++wrong; return entries; }

// The tape list's object and what its functions do of it: a row for each place the base's place lets through, of the type shown,
// then the rows a pack adds behind the builder's end.
static struct { unsigned char bytes[0x100]; std::vector<u32> rows; std::string did; int type; u32 added; } list_model;
static float list_row() { float f; memcpy(&f, list_model.bytes + 0x84, 4); return f; }
static void list_row(float f) { memcpy(list_model.bytes + 0x84, &f, 4); }
static u32& list_word(u32 at) { return *(u32*)(list_model.bytes + at); }
extern "C" int op1f_tape_row(int place);
static void model_list_rows(void* list, int to_loaded) {
    if (list != list_model.bytes || !key_runs || mask_depth || !(list_row() >= 0.5f)) ++wrong;
    auto& r = list_model.rows; r.clear();
    for (u32 i = 0; i < entries; ++i) if (!op1f_tape_row((int)i) && tapes[i].type == list_model.type) r.push_back(i);
    for (u32 i = 0; i < list_model.added; ++i) r.push_back(8 + i);
    if (to_loaded) for (size_t i = 0; i < r.size(); ++i) if ((int)r[i] == w_tape) list_row((float)i + 0.5f);
    if (!r.empty() && (u32)list_row() >= r.size()) ++wrong;                      // a row past the last: the unit stops
    *(u32**)(list_model.bytes + 0x60) = r.data(); *(u32**)(list_model.bytes + 0x64) = r.data() + r.size();
    list_model.did += "rows ";
}
static void model_list_use(void* list) { if (list != list_model.bytes || !key_runs) ++wrong; list_model.did += "use" + (list_model.rows.empty() ? "- " : std::to_string(list_model.rows.at((size_t)list_row())) + " "); }
static void model_list_step(void* list, int step) { if (list != list_model.bytes || !key_runs) ++wrong; list_word(0x58) = (u32)step; list_model.did += "step" + std::to_string(step) + " "; }

extern "C" unsigned op1f_mask() { if (mask_depth++) ++wrong; return 7; }
extern "C" void op1f_unmask(unsigned was) { if (was != 7 || --mask_depth) ++wrong; }
extern "C" unsigned op1f_ms() { return now_ms; }
extern "C" int op1f_cards_slot(const Op1fCard* card) { for (size_t i = 0; i < cards.size(); ++i) if (cards[i] == card) return (int)i; return -1; }
extern "C" u32 op1f_cards_calling() { return calls_now; }
extern "C" u32 op1f_keeps_tape_untold() { return untold ? 1u : 0u; }
extern "C" int op1f_tape_capture_busy(void) { return capture_busy; }
extern "C" int op1f_tape_write_busy(void) { return write_busy; }

#define W_TRANSPORT w_transport
#define W_RECORDING w_recording
#define W_TAPE w_tape
#define W_DISK w_disk
#define W_HELD w_held
#define W_RANK worker_rank
#define W_VERSION w_version
#define W_INDEX ((void*)index_word)
#define INDEX_LOCK_WORD ((void*)&index_lock)
#define TAPE_LOCK_WORD ((void*)&tape_lock)
#define DOCUMENT_LOCK_WORD ((void*)&document_lock)
#define STOCK_SAVER_RUN model_save
#define STOCK_LIST_ROWS model_list_rows
#define STOCK_LIST_USE model_list_use
#define STOCK_LIST_STEP model_list_step
#define W_RECORDS u_records
#define W_REFS u_refs
#define W_LIVE u_live
#define W_STEPS u_steps
#define W_CURSOR u_cursor
#define W_FADES u_fades
#define STOCK_UNDO_LIVE model_undo_live
#define STOCK_BLOCK_FREE model_block_free
#define W_MODE w_mode
#define W_SCREEN w_screen
#define W_CONTROLLER w_list
#define STOCK_EDITS_BUSY model_edits_busy
#define STOCK_TAPE_SERVICE model_service
#define STOCK_WAKE model_wake
#define STOCK_FREE_SPACE model_free_space
#define STOCK_SLEEP model_sleep
#define STOCK_TAPE_STOP model_stop
#define STOCK_TAPE_EJECT model_eject
#define STOCK_TAPE_LOAD model_load
#define STOCK_PLACE_EMPTY model_empty
#define STOCK_PLACE_FREE model_free
#define STOCK_PLACE_LABEL model_label
#define STOCK_PLACE_CLEAR model_clear
#define STOCK_PLACE_SELECT model_select
#define STOCK_PLACE_TYPE model_place_type
#define STOCK_TAPE_FORMAT model_format
#define STOCK_TAPE_TYPE model_tape_type
#define STOCK_LIST_PICK model_pick
#define STOCK_TEXT_MAKE model_text
#define STOCK_LOCK model_lock
#define STOCK_UNLOCK model_unlock
#define STOCK_TAPE_SAVER model_saver
#define STOCK_NOTIFY model_notify
#define STOCK_TAPE_ROOT model_root
#define STOCK_TAPE_SET model_set
#define STOCK_JSON_MAKE model_make
#define STOCK_JSON_ASSIGN model_assign
#define STOCK_JSON_DESTROY model_destroy
#define STOCK_JSON_HAS model_has
#define STOCK_JSON_MEMBER model_member
#define STOCK_JSON_SIZE model_size
#define CYCLES_NOW() now_cycles
#include "../../../module/build_b83_tape_asks.cpp"
static u32 ask_held_now() { return ask_held; }
static void inside_ends() { saver_inside = 0; }

// The cards unit's three input functions and its count of events, their own text: the cards unit is compiled for the unit
// only, so tools/tests/test_tape_asks.py writes this part of it into cards_input.inc, and what it calls stands in here.
namespace cards_unit {
enum { HELD_KEYS = 64, HOSTED_HELD = 0xfe, MOST = 4 };
static struct { volatile u32 down, up, turns, taken, took_down[MOST], took_up[MOST], took_turn[MOST], last_down, last_down_ms, last_up, last_up_ms; volatile unsigned char held[HELD_KEYS]; } input;
static struct { u32 ms, seen; Op1fSlotSet inputs; } state;
static std::string who_saw;
static u32 seen_at_first, taker;                                                 // the count as the first pack's function read it; who takes
static bool top_takes;
extern "C" unsigned op1f_input_events(void);
static void count(volatile u32* word) { u32 was = op1f_mask(); *word = *word + 1; op1f_unmask(was); }
static int top_input(u32, u32, int, const u32*) { if (top_takes) who_saw += "top "; return top_takes; }
static int checked() { return 1; }
static void event_of(Op1fInput* e, u32, u32, int, const u32*) { memset(e, 0, sizeof *e); }
static u32 offer(const Op1fInput*) { seen_at_first = op1f_input_events(); who_saw += "first "; if (taker != 1) who_saw += "second "; return taker; }
static int hosted_takes(const Op1fInput*) { return 0; }
static void tell_watchers(u32, u32) {}
static u32 input_page(const Op1fInput*) { return 0; }
static int input_call(u32, const Op1fCard*, const Op1fInput*) { return 1; }
static int owed_up(u32, u32, int) { return 0; }
static u32 op1f_key_pass_owed(u32) { return 0; }
static void op1f_key_pass_took(const u32*, int, u32) {}
static int op1f_options_down(u32) { return 0; }
static struct { u32 wanted, shown; } top;                                        // base 85: the top page's two words the shortcut reads
static int op1f_manuals_key(u32, u32, u32, u32) { return 0; }                    // base 85: the manuals' shortcut takes nothing here
static int op1f_lfo_more_down(const u32*, int) { return 0; }
static int op1f_lfo_more_up(int) { return 0; }
static int op1f_lfo_more_turn(int, int) { return 0; }
static Op1fCards2 op1f_cards_2;
#include "cards_input.inc"
}

// ---------------------------------------------------------------- the cases

static int failed;
static void check(const char* name, bool ok) {
    if (wrong) { ok = false; fprintf(stderr, "%d call(s) the firmware would not take\n", wrong); wrong = 0; }
    printf("check %s: %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) ++failed;
}
static Op1fCard card_store[12];
static char names[12][16];
static const Op1fCard *A, *B;

static void fresh_unit() {                               // everything back: the model's words and the unit's own
    for (int i = 0; i < 8; ++i) {
        tapes[i].label = i < 4 ? "tape " + std::to_string(i + 1) : "(empty)";
        tapes[i].type = 0;
        tapes[i].doc.clear();
        tapes[i].doc["tempobpmdecimal"] = number(1000 + i);
        tapes[i].doc["tempometronomelevel"] = number(i, 3);
        tapes[i].doc["tempometronometype"] = number(i);
        tapes[i].doc["temposyncout"] = number(i);
        tapes[i].doc["temposynctype"] = number(i);
        tapes[i].doc["tape_type"] = number(i);
        tapes[i].doc["loop_in"] = number(50 + i);
        tapes[i].doc["pos"] = number(9000 + i);
    }
    entries = 8;
    w_transport = w_disk = w_version = 0; w_tape = 0; w_recording = 0;
    for (auto& b : w_held) b = 0;
    saver_asked = worker_runs = worker_in = false; worker_rank = 1; saves = saves_by_key = 0; in_save = in_switch = 0;
    saver_inside = saver_shut = saver_missed = 0; audio_left = place_left = document_takes = 0; wake_runs = true;
    w_mode = w_screen = 0; w_list = 0; list_stale = 0; memset(list_model.bytes, 0, sizeof list_model.bytes); list_model.rows.clear(); list_model.did.clear(); list_model.type = 0; list_model.added = 0;
    memset(index_word, 0, sizeof index_word); ((unsigned char*)index_word)[4] = 6;
    memset(&root_value, 0, sizeof root_value); root_value.kind = 7;
    key_away = key_runs = untold = capture_busy = write_busy = load_lost = clear_lost = play_again = false;
    saver_left = edits_left = flush_left = 0; saver_takes = 3; wakes = 0; sleeps = 0;
    disk_free = 1ll << 33; disk_looks = disk_seen = 0;
    in_clear = 0; told = 0; calls.clear(); picked.clear(); lines.clear(); read_at_load.clear();
    in_use = tapes[0].doc; in_use["tempobpmdecimal"] = number(1234); in_use["tempometronometype"] = number(2);   // turned since the last save
    for (auto& a : askers) { a.card = 0; a.state = 0; a.place = 0; }
    ask_live = -1; ask_ready = ask_held = ask_running = ask_over = ask_dropped = follow_armed = hides_all = 0;
    for (auto& a : asides) a = 0;
    for (auto& h : hides) h = 0;
    memset(rooms, 0, sizeof rooms); memset(parts, 0, sizeof parts); parts_said = keep_armed = 0;
    memset((void*)fades_spent, 0, sizeof fades_spent); memset((void*)fades_wait, 0, sizeof fades_wait);
    opened = 0; edits_in_lock = false; fades_out.clear(); fade_next = tape_depth = parts_called = 0;
    memset(u_records, 0xcc, sizeof u_records); memset(u_word, 0, sizeof u_word);
    for (auto& d : disk) { memset(d.map, 0xff, sizeof d.map); memset(d.ext, 0, sizeof d.ext); memset(d.sound, 0, sizeof d.sound); d.clips.clear(); }
    undo_open(0);
}
static Op1fTapeAsk record(u32 what, u32 place = 0, const char* label = "", u32 flags = 0) {
    Op1fTapeAsk a; memset(&a, 0, sizeof a);
    a.bytes = sizeof a; a.what = what; a.place = place; a.flags = flags; strncpy(a.label, label, sizeof a.label);
    return a;
}
static int ask(const Op1fCard* card, const Op1fTapeAsk& a) {
    calls_now = (u32)op1f_cards_slot(card) + 1u;
    int got = op1f_tape_ask(card, &a);
    calls_now = 0;
    return got;
}
static int hide(const Op1fCard* card, u32 places) {
    calls_now = (u32)op1f_cards_slot(card) + 1u;
    int got = op1f_tape_hide(card, places);
    calls_now = 0;
    return got;
}
static int state(const Op1fCard* card, u32* place = 0) { return op1f_tape_ask_state(card, place); }
static void frame() {                                    // a frame's work, as the cards unit makes it
    now_ms += 16;
    op1f_tape_asks_hold();
    if (untold) { op1f_tape_aside_clear(); if (told) told(); untold = false; }
    op1f_tape_asks_frame();
    for (int i = 0; i < 16; ++i) { now_cycles += 400000u; saver_step(); if (edits_left > 0) --edits_left; if (place_left > 0 && --place_left == 0) inside_ends(); }
}
static void key_wakes() { key_runs = true; op1f_tape_asks_turn(); key_runs = false; }
static bool line_has(const char* text) { for (auto& l : lines) if (l.find(text) != std::string::npos) return true; return false; }
static bool refused(const Op1fCard* card, const Op1fTapeAsk& a, const char* says) {
    lines.clear();
    return ask(card, a) == OP1F_TAPE_ASK_REFUSED && lines.size() == 1 && line_has(says) && ask_live < 0 && state(card) == 0;
}

static void the_take() {
    fresh_unit();
    Op1fTapeAsk good = record(OP1F_TAPE_LOAD, 1), bad = good;
    bool ok = op1f_tape_ask(A, &good) == OP1F_TAPE_ASK_REFUSED && op1f_tape_ask(0, &good) == OP1F_TAPE_ASK_REFUSED;
    calls_now = 2; ok = ok && op1f_tape_ask(A, &good) == OP1F_TAPE_ASK_REFUSED;              // another card's function
    calls_now = 1; ok = ok && op1f_tape_ask(A, 0) == OP1F_TAPE_ASK_REFUSED && lines.size() == 4; calls_now = 0;
    bad.bytes = 28; ok = ok && refused(A, bad, "under 32 bytes");
    ok = ok && refused(A, record(0, 1), "nothing this base knows") && refused(A, record(5, 1), "nothing this base knows");
    ok = ok && refused(A, record(OP1F_TAPE_LOAD, 8), "over 7") && refused(A, record(OP1F_TAPE_DELETE, 9), "over 7") && refused(A, record(OP1F_TAPE_LABEL, 8, "x"), "over 7");
    ok = ok && refused(A, record(OP1F_TAPE_LOAD, 1, "", 4), "flag") && refused(A, record(OP1F_TAPE_NEW, 0, "x", OP1F_TAPE_FOLLOW), "flag")
         && refused(A, record(OP1F_TAPE_DELETE, 1, "", OP1F_TAPE_KEEP_UNDO), "flag") && refused(A, record(OP1F_TAPE_LABEL, 1, "x", OP1F_TAPE_KEEP_UNDO), "flag");
    check("ask: the record, the card and the moment looked at: each refusal with one line, nothing taken", ok && calls.empty());

    fresh_unit();
    Op1fTapeAsk full = record(OP1F_TAPE_NEW); memset(full.label, 'a', 16);
    ok = refused(A, full, "label") && refused(A, record(OP1F_TAPE_NEW), "label") && refused(A, record(OP1F_TAPE_LABEL, 1, "a\x01"), "label")
         && refused(A, record(OP1F_TAPE_LABEL, 1, "\xc3\xa9"), "label") && refused(A, record(OP1F_TAPE_NEW, 0, "(empty)"), "label");
    ok = ok && ask(A, record(OP1F_TAPE_LABEL, 1, "fifteen signs.a")) == 0;
    check("ask: a label is 1 to 15 printable signs and never the unit's word for no tape", ok);

    fresh_unit();
    w_transport = 1; ok = refused(A, good, "records"); w_transport = 0; w_recording = 1; ok = ok && refused(A, good, "records"); w_recording = 0;
    w_transport = 3; ok = ok && refused(A, good, "winds"); w_transport = 0;
    w_disk = 1; ok = ok && refused(A, good, "disk mode"); w_disk = 0;
    w_tape = -1; ok = ok && refused(A, good, "no tape"); w_tape = 0;
    w_transport = 2; ok = ok && ask(A, good) == 0;
    check("ask: refused while the tape records or winds, the disk mode is open or no tape is loaded; a playing tape is no refusal", ok);

    fresh_unit();
    ok = refused(A, record(OP1F_TAPE_LOAD, 0), "loaded one") && refused(A, record(OP1F_TAPE_DELETE, 0), "loaded one") && ask(A, record(OP1F_TAPE_LABEL, 0, "new name")) == 0;
    check("ask: a load and a delete of the loaded tape refused, its label taken", ok);

    fresh_unit();
    u32 place = 9;
    ok = op1f_tape_ask_busy() == 0 && state(A, &place) == OP1F_TAPE_ASK_NONE && place == 0xffffffffu;
    ok = ok && ask(A, good) == 0 && lines.size() == 1 && line_has("taken: load, place 2") && state(A, &place) == OP1F_TAPE_ASK_WAITING && place == 1 && op1f_tape_ask_busy() == 1;
    ok = ok && ask(A, good) == OP1F_TAPE_ASK_BUSY && ask(B, good) == OP1F_TAPE_ASK_BUSY && lines.size() == 3 && state(B) == OP1F_TAPE_ASK_NONE;
    frame();
    ok = ok && state(A) == OP1F_TAPE_ASK_DONE && op1f_tape_ask_busy() == 0 && ask(B, record(OP1F_TAPE_LOAD, 2)) == 0;
    check("ask: one at a time on the unit: a second, the card's own or another's, answers BUSY until the first is told", ok);

    fresh_unit();
    capture_busy = true; ok = ask(A, good) == OP1F_TAPE_ASK_BUSY && line_has("capture"); capture_busy = false;
    write_busy = true; ok = ok && ask(A, good) == OP1F_TAPE_ASK_BUSY && line_has("a write"); write_busy = false;
    check("ask: BUSY while a capture or a write waits or runs", ok && state(A) == 0 && ask_live < 0);

    fresh_unit();
    ok = true;
    for (int i = 0; i < 8; ++i) { ok = ok && ask(cards[i], record(OP1F_TAPE_LABEL, 1, "n")) == 0; key_wakes(); frame(); ok = ok && state(cards[i]) == OP1F_TAPE_ASK_DONE; }
    ok = ok && refused(cards[8], record(OP1F_TAPE_LABEL, 1, "n"), "eight other packs");
    op1f_tape_ask_end(cards[3]);
    ok = ok && ask(cards[8], record(OP1F_TAPE_LABEL, 1, "n")) == 0 && state(cards[2]) == OP1F_TAPE_ASK_DONE;
    check("ask: a ninth card's refused while eight keep a state, taken once one has ended its own", ok);
}

static int aside_in_changed, state_in_changed;
static void list_load(int place);
static void lent_unit(bool ext);
static void the_tape_left();
static void the_load() {
    fresh_unit();
    u32 place = 9;
    told = [] { state_in_changed = state(A); };
    bool ok = ask(A, record(OP1F_TAPE_LOAD, 2)) == 0;
    key_wakes(); key_wakes();
    ok = ok && calls.empty() && w_tape == 0;                                                 // the display thread does not stand
    frame();
    ok = ok && calls == "flushed load2 eject " && w_tape == 2 && state_in_changed == OP1F_TAPE_ASK_WAITING && state(A, &place) == OP1F_TAPE_ASK_DONE && place == 2
         && ask_held == 0 && line_has("done: load, place 3, ");
    key_wakes(); frame();
    check("load: run once, only while the display thread stands still, and DONE only behind the packs' changed", ok && calls == "flushed load2 eject ");

    fresh_unit();
    w_transport = 2; flush_left = 7; edits_left = 5;
    ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0;
    frame(); ok = ok && w_tape == 0 && sleeps == 0; frame();                                 // an edit: with the frames running
    ok = ok && calls == "stop flushed load1 eject " && sleeps < 5 && state(A) == OP1F_TAPE_ASK_DONE;
    check("load: the edits waited for, a playing tape stopped, its work written out, then the load", ok);

    the_tape_left();

    fresh_unit();
    saver_inside = 1; place_left = 40;                                                       // the worker in the middle of it
    ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0;
    frame(); ok = ok && sleeps == 0 && w_tape == 0; frame(); ok = ok && sleeps == 0 && saves == 0; frame(); frame();
    ok = ok && w_tape == 1 && state(A) == OP1F_TAPE_ASK_DONE && sleeps < 5 && saves_by_key == 1;
    check("load: the saver at work waited for with the frames running, the display thread held only then", ok);

    fresh_unit();
    w_held[28 * 2 + 4] = 3; audio_left = 70;                                                 // a recording just stopped
    ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0;
    for (int i = 0; i < 4; ++i) { frame(); ok = ok && sleeps == 0 && w_tape == 0; }
    frame(); frame();
    ok = ok && w_tape == 1 && state(A) == OP1F_TAPE_ASK_DONE && document_takes == 1;
    check("load: the audio of a recording just stopped waited for with the frames running, then the document's lock had once", ok);

    const char* why_not[] = { "settings", "edits were at work", "pending work", "work of its own again", "records" };
    ok = true;
    for (int i = 0; i < 5; ++i) {
        fresh_unit();
        if (i == 0) saver_inside = 1;
        if (i == 1) edits_left = -1;
        if (i == 2) flush_left = -1;
        if (i == 3) w_held[28 * 23 + 2] = 1;
        if (i == 4) { w_transport = 2; play_again = true; }                                  // a recording begun between the two looks
        ok = ok && ask(A, record(OP1F_TAPE_LOAD, 1, "", i == 0 ? 0 : 0)) == 0;
        int frames = 0;
        while (state(A) == OP1F_TAPE_ASK_WAITING && frames < 200) { frame(); ++frames; }
        ok = ok && state(A) == OP1F_TAPE_ASK_UNIT_BUSY && w_tape == 0 && calls.find("load") == std::string::npos && line_has(why_not[i]) && sleeps < 300
             && (i < 2 ? frames > 50 && frames < 70 : i == 3 ? frames > 10 && frames < 20 : frames == 1) && saver_shut == 0;
    }
    fresh_unit();
    w_held[28 * 3 + 5] = 1;                                                                  // the half-word's upper byte
    ask(A, record(OP1F_TAPE_LOAD, 1)); for (int i = 0; i < 20; ++i) frame();
    check("load: settings, edits or work that do not end, audio not saved, a recording begun: UNIT_BUSY, nothing loaded", ok && state(A) == OP1F_TAPE_ASK_UNIT_BUSY && w_tape == 0);

    fresh_unit();
    key_away = true;
    ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0;
    for (int i = 0; i < 62; ++i) frame();                                                    // the second in which it is to be made ready
    ok = ok && sleeps == 0; frame();
    ok = ok && sleeps == 500 && state(A) == OP1F_TAPE_ASK_UNIT_BUSY && line_has("other work") && ask_held == 0;
    key_away = false; key_wakes(); frame();
    check("load: the key thread away: the ask taken back after half a second, UNIT_BUSY, and nothing runs later", ok && calls.empty() && w_tape == 0);

    fresh_unit();
    key_away = true;
    ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0;
    ask_ready = ask_running = 1;                                                             // claimed, and at it without end
    frame();
    ok = ok && sleeps == 20000 && line_has("still at it") && state(A) == OP1F_TAPE_ASK_WAITING && ask_held == 0;
    frame(); frame();
    ok = ok && sleeps == 20000;                                                              // never held again
    op1f_tape_ask_end(A);
    ok = ok && state(A) == OP1F_TAPE_ASK_WAITING && op1f_tape_ask_busy() == 1;
    ask_running = 0; ask_result = OP1F_TAPE_ASK_DONE; ask_over = 1; untold = true;           // through behind this frame's `changed`
    op1f_tape_asks_frame();
    ok = ok && op1f_tape_ask_busy() == 1;                                                    // not told before the packs are
    frame();
    check("load: one that does not end: the screen goes on after twenty seconds, is not held again, and the end is told when it comes", ok && state(A) == OP1F_TAPE_ASK_NONE && op1f_tape_ask_busy() == 0);

    fresh_unit();
    ok = ask(A, record(OP1F_TAPE_LOAD, 6)) == 0; frame(); ok = ok && state(A) == OP1F_TAPE_ASK_GONE && line_has("holds no tape");
    entries = 3; ok = ok && ask(A, record(OP1F_TAPE_LOAD, 5)) == 0; frame(); ok = ok && state(A) == OP1F_TAPE_ASK_GONE; entries = 8;
    ((unsigned char*)index_word)[4] = 0; ok = ok && ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; frame(); ok = ok && state(A) == OP1F_TAPE_ASK_GONE; ((unsigned char*)index_word)[4] = 6;
    ok = ok && ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; w_disk = 1; frame(); ok = ok && state(A) == OP1F_TAPE_ASK_GONE && line_has("disk mode"); w_disk = 0;
    ok = ok && ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; w_tape = 1; frame(); ok = ok && state(A) == OP1F_TAPE_ASK_UNIT_BUSY && line_has("loaded meanwhile");
    check("load: a place with no tape or past the index, the disk mode opened meanwhile: GONE; the tape loaded meanwhile: UNIT_BUSY", ok && calls.empty());

    fresh_unit();
    load_lost = true;
    ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; frame();
    check("load: the unit opens no tape: FAILED", ok && state(A) == OP1F_TAPE_ASK_FAILED && line_has("did not open"));
}

static void the_follow() {
    fresh_unit();
    in_use["temposyncout"] = number(7);
    bool ok = ask(A, record(OP1F_TAPE_LOAD, 2, "", OP1F_TAPE_FOLLOW)) == 0 && line_has(", following");
    frame(); frame();
    auto& doc = tapes[2].doc;
    ok = ok && w_tape == 2 && read_at_load["tempobpmdecimal"].number == 1234 && read_at_load["tempometronometype"].number == 2 && read_at_load["temposyncout"].number == 7
         && read_at_load["temposynctype"].number == 0 && read_at_load["tape_type"].number == 0 && read_at_load["tempometronomelevel"].number == 0 && read_at_load["tempometronomelevel"].kind == 3;
    check("follow: the six members as in use on the tape left, in the loaded tape's document before the unit reads it there, and kept", ok && doc["tempobpmdecimal"].number == 1234 && state(A) == OP1F_TAPE_ASK_DONE);
    check("follow: everything else is the tape's own", read_at_load["loop_in"].number == 52 && tapes[0].doc["tempobpmdecimal"].number == 1234);

    fresh_unit();
    tapes[0].doc.erase("temposyncout"); in_use.erase("temposyncout");
    in_use["temposynctype"] = number(1, 4); in_use["tape_type"] = number(3, 6);
    ask(A, record(OP1F_TAPE_LOAD, 2, "", OP1F_TAPE_FOLLOW)); frame(); frame();
    ok = read_at_load["temposyncout"].number == 2 && read_at_load["temposynctype"].number == 2 && read_at_load["temposynctype"].kind == 2 && read_at_load["tape_type"].number == 2 && read_at_load["tempobpmdecimal"].number == 1234;
    fresh_unit();
    root_value.kind = 0;
    ask(A, record(OP1F_TAPE_LOAD, 2, "", OP1F_TAPE_FOLLOW)); frame(); frame();
    check("follow: a member missing, or no number, left as the tape has it; a document that is none carries nothing", ok && w_tape == 2 && read_at_load["tempobpmdecimal"].number == 1002);

    fresh_unit();
    ask(A, record(OP1F_TAPE_LOAD, 2)); frame();
    check("follow: without the flag the tape loaded keeps its own", read_at_load["tempobpmdecimal"].number == 1002 && tapes[0].doc["tempobpmdecimal"].number == 1234);

    fresh_unit();
    ok = values_live == 0;
    load_lost = true;
    ask(A, record(OP1F_TAPE_LOAD, 2, "", OP1F_TAPE_FOLLOW)); frame(); frame();
    ok = ok && state(A) == OP1F_TAPE_ASK_FAILED && values_live == 0 && follow_armed == 0;
    load_lost = false; w_tape = 0; key_runs = true; model_load(3, 0); key_runs = false;          // a load of the owner's, from the list
    check("follow: every value copied is given back, also when the load never reaches its settings, and no later load takes one", ok && read_at_load["tempobpmdecimal"].number == 1003);
}

static void the_full_disk() {
    const long long ENOUGH = 2 * 1024 * 1024;
    bool ok = OP1F_TAPE_ASK_DISK_FULL == -5;
    for (int i = 0; i < 4; ++i) {                        // a load and a new tape, one byte short and not
        fresh_unit();
        bool fresh = (i & 1) != 0, full = i < 2;
        w_transport = 2; disk_free = full ? ENOUGH - 1 : ENOUGH;
        ok = ok && ask(A, record(fresh ? OP1F_TAPE_NEW : OP1F_TAPE_LOAD, 1, fresh ? "x" : "", fresh ? 0 : OP1F_TAPE_FOLLOW)) == 0;
        frame();
        if (full) ok = ok && state(A) == OP1F_TAPE_ASK_DISK_FULL && lines.size() == 2 && line_has("not done (-5): ") && line_has("under 2 MiB is free") && calls.empty() && w_transport == 2
                       && w_tape == 0 && saves_by_key == 0 && tapes[4].label == "(empty)" && values_live == 0 && saver_shut == 0 && op1f_tape_ask_busy() == 0 && sleeps < 5;
        else ok = ok && state(A) == OP1F_TAPE_ASK_DONE && w_tape == (fresh ? 4 : 1);
    }
    check("a full disk: under 2 MiB free a load and a new tape are DISK_FULL, one line each, nothing written or stopped; at 2 MiB they run", ok);

    fresh_unit();
    disk_free = -1;
    ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; frame();
    ok = ok && state(A) == OP1F_TAPE_ASK_DISK_FULL && line_has("could not be read") && calls.empty() && w_tape == 0;
    disk_free = 0; disk_looks = 0;
    ok = ok && ask(A, record(OP1F_TAPE_DELETE, 2)) == 0; key_wakes(); frame(); ok = ok && state(A) == OP1F_TAPE_ASK_DONE;
    ok = ok && ask(A, record(OP1F_TAPE_LABEL, 1, "n")) == 0; key_wakes(); frame(); ok = ok && state(A) == OP1F_TAPE_ASK_DONE && disk_looks == 0;
    check("a full disk: a free space that cannot be read is DISK_FULL too, a delete and a label run all the same", ok);

    fresh_unit();                                        // (model_free_space counts a look under the hold, or off the key thread, as wrong)
    edits_left = 100;
    ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; frame(); frame(); ok = ok && state(A) == OP1F_TAPE_ASK_WAITING && disk_looks >= 2;
    disk_free = 4096;                                    // filled while the ask waited for the unit's edits
    for (int i = 0; i < 12 && state(A) == OP1F_TAPE_ASK_WAITING; ++i) frame();
    ok = ok && state(A) == OP1F_TAPE_ASK_DISK_FULL && calls.empty();
    disk_free = ENOUGH;                                  // room made: the next ask has a look of its own
    ok = ok && ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; frame(); ok = ok && state(A) == OP1F_TAPE_ASK_DONE && w_tape == 1;
    calls.clear(); disk_looks = 0; key_away = true;
    ok = ok && ask(A, record(OP1F_TAPE_LOAD, 2)) == 0;
    for (int i = 0; i < 62; ++i) frame();
    key_away = false; frame();                           // the key thread's first turn is under the hold
    ok = ok && state(A) == OP1F_TAPE_ASK_UNIT_BUSY && line_has("not read yet") && calls.empty() && w_tape == 1 && disk_looks == 0;
    check("a full disk: the space read with the frames running, at the last look before the hold; not read by then: UNIT_BUSY, nothing touched", ok);
}

static void the_rest_of_the_asks() {
    fresh_unit();
    u32 place = 9;
    tapes[0].type = 3; w_transport = 2; in_use["tempobpmdecimal"] = number(1500);
    bool ok = ask(A, record(OP1F_TAPE_NEW, 77, "my draft")) == 0 && state(A, &place) == OP1F_TAPE_ASK_WAITING && place == 0xffffffffu && line_has("taken: new");
    frame();
    ok = ok && calls == "stop flushed eject label4 format4type3 load4fresh " && tapes[4].label == "my draft" && w_version == 1 && w_tape == 4 && in_use["tempobpmdecimal"].number == 1500;
    check("new: the first free place, in the list's own order, of the loaded tape's type, the tempo in use kept", ok);
    check("new: DONE with the place made", state(A, &place) == OP1F_TAPE_ASK_DONE && place == 4 && line_has("done: new, place 5"));

    fresh_unit();
    for (auto& t : tapes) t.label = "full";
    w_transport = 2;
    ok = ask(A, record(OP1F_TAPE_NEW, 0, "x")) == 0; frame();
    check("new: no free place: NO_ROOM, nothing changed and the tape plays on", ok && state(A) == OP1F_TAPE_ASK_NO_ROOM && calls.empty() && w_transport == 2 && w_tape == 0);

    fresh_unit();
    w_transport = 2; wakes = 0; wake_runs = false;
    ok = ask(A, record(OP1F_TAPE_DELETE, 2)) == 0 && wakes == 1 && calls.empty(); wake_runs = true;
    key_wakes(); ok = ok && state(A) == OP1F_TAPE_ASK_WAITING; frame();
    ok = ok && sleeps == 0 && calls == "clear2 " && state(A, &place) == OP1F_TAPE_ASK_DONE && place == 2 && w_transport == 2 && w_tape == 0;
    ok = ok && ask(A, record(OP1F_TAPE_DELETE, 2)) == 0; key_wakes(); frame(); ok = ok && state(A) == OP1F_TAPE_ASK_GONE;
    clear_lost = true; ok = ok && ask(A, record(OP1F_TAPE_DELETE, 3)) == 0; key_wakes(); frame();
    check("delete: at the key thread's next turn, the screen never held, the tape plays on; an empty place GONE, a label that stays FAILED", ok && state(A) == OP1F_TAPE_ASK_FAILED);

    fresh_unit();
    wake_runs = false; ok = ask(A, record(OP1F_TAPE_DELETE, 2)) == 0; w_tape = 2; key_wakes(); frame();
    check("delete: the tape loaded meanwhile is not deleted: UNIT_BUSY", ok && state(A) == OP1F_TAPE_ASK_UNIT_BUSY && calls.empty());

    fresh_unit();
    Op1fTapeAsk name = record(OP1F_TAPE_LABEL, 3, "tape 1 scratch");
    wake_runs = false; ok = ask(A, name) == 0; memset(&name, 0xff, sizeof name); key_wakes(); frame(); wake_runs = true;              // the record the pack's again at once
    ok = ok && tapes[3].label == "tape 1 scratch" && state(A) == OP1F_TAPE_ASK_DONE;
    ok = ok && ask(A, record(OP1F_TAPE_LABEL, 7, "x")) == 0; key_wakes(); frame();
    check("label: the place's label set from the base's own copy of the record; an empty place GONE", ok && state(A) == OP1F_TAPE_ASK_GONE && tapes[7].label == "(empty)");
}

static void the_end() {
    fresh_unit();
    bool ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0;
    op1f_tape_ask_end(B); ok = ok && state(A) == OP1F_TAPE_ASK_WAITING;
    op1f_tape_ask_end(A); ok = ok && state(A) == OP1F_TAPE_ASK_NONE && op1f_tape_ask_busy() == 0 && line_has("withdrawn");
    frame(); key_wakes();
    check("end: a waiting ask withdrawn, nothing runs; another card's end changes nothing", ok && calls.empty() && sleeps == 0);

    fresh_unit();
    static int seen; seen = 9;
    in_clear = [] { op1f_tape_ask_end(A); seen = state(A); };
    ok = ask(A, record(OP1F_TAPE_DELETE, 2)) == 0; key_wakes();
    ok = ok && seen == OP1F_TAPE_ASK_WAITING && state(A) == OP1F_TAPE_ASK_WAITING && ask(A, record(OP1F_TAPE_DELETE, 3)) == OP1F_TAPE_ASK_BUSY;
    frame();
    check("end: an ask ended while it runs goes to its end, WAITING until then, then NONE", ok && state(A) == OP1F_TAPE_ASK_NONE && tapes[2].label == "(empty)" && ask_live < 0);

    fresh_unit();
    ask(A, record(OP1F_TAPE_LABEL, 1, "a")); key_wakes(); frame(); ok = state(A) == OP1F_TAPE_ASK_DONE;
    op1f_tape_ask_end(A);
    check("end: a state read and ended is NONE", ok && state(A) == OP1F_TAPE_ASK_NONE);
}

static void hidden_places() {
    fresh_unit();
    bool ok = op1f_tape_hidden() == 0 && hide(A, 0x06) == 1 && hide(B, 0x44) == 1 && op1f_tape_hidden() == 0x46;
    ok = ok && hide(A, 0x08) == 1 && op1f_tape_hidden() == 0x4c && hide(B, 0) == 1 && op1f_tape_hidden() == 0x08;
    check("hide: every card's places together, a card's next word in place of its last", ok);
    ok = hide(A, 0x100) == 0 && op1f_tape_hide(A, 1) == 0 && op1f_tape_hide(0, 1) == 0;
    calls_now = 2; ok = ok && op1f_tape_hide(A, 1) == 0; calls_now = 0;
    check("hide: a bit above 7, or not from the card's frame function: 0 and the word before holds", ok && op1f_tape_hidden() == 0x08);

    fresh_unit();
    ok = true;
    for (int i = 0; i < 8; ++i) ok = ok && op1f_tape_row(i) == (i < 4 ? 0 : 1);
    hide(A, 0x05); hide(B, 0x28);                                                              // 0 loaded, 2, 3 and an empty one
    ok = ok && op1f_tape_row(0) == 0 && op1f_tape_row(1) == 0 && op1f_tape_row(2) != 0 && op1f_tape_row(3) != 0 && op1f_tape_row(5) != 0;
    w_tape = 2; ok = ok && op1f_tape_row(0) != 0 && op1f_tape_row(2) == 0;
    check("row: a hidden place's left out of the list, the loaded tape's never; with nothing hidden the unit's own answer", ok);

    fresh_unit();
    op1f_tape_next(0, 5); ok = picked == "stock0type5 "; picked.clear();
    tapes[4].label = "five"; tapes[4].type = 1; tapes[6].label = "seven"; w_tape = 2;
    hide(A, 0x02);
    op1f_tape_next(2, 0); ok = ok && picked == "select0 "; picked.clear();                     // down from it, the hidden 1 passed by
    op1f_tape_next(0, 0); ok = ok && picked == "select6 "; picked.clear();                     // none below: from the top down
    op1f_tape_next(6, 1); ok = ok && picked == "select4 "; picked.clear();                     // the same type first
    op1f_tape_next(4, 1); ok = ok && picked == "select0 "; picked.clear();                     // none of the type: the first of any
    check("next: the unit's order without the hidden places and the one deleted; with nothing hidden the unit's own pick", ok);
    fresh_unit();
    tapes[2].label = tapes[3].label = "(empty)"; hide(A, 0x02);
    op1f_tape_next(0, 4);
    check("next: only hidden tapes left: the unit's own pick", picked == "stock0type4 ");
}

// ---- the undo steps kept

enum { KEEP = OP1F_TAPE_KEEP_UNDO, ROOM = 512 * 1024 };
static u32 room_memory[ROOM / 4 + 64];
static int lend(const Op1fCard* card, void* buffer, u32 bytes) {
    calls_now = (u32)op1f_cards_slot(card) + 1u;
    int got = op1f_tape_undo_room(card, buffer, bytes);
    calls_now = 0;
    return got;
}
static Op1fTapeUndoPart part_of(u32 each, void (*take)(unsigned, void*), void (*put)(unsigned, const void*), u32 flags = 0, u32 bytes = 20) {
    Op1fTapeUndoPart p = { bytes, each, take, put, flags };
    return p;
}
static int join(const Op1fCard* card, const Op1fTapeUndoPart* part) {
    calls_now = (u32)op1f_cards_slot(card) + 1u;
    int got = op1f_tape_undo_part(card, part);
    calls_now = 0;
    return got;
}
static const Op1fTapeUndoPart EXT_PART = { 20, EXT * 2, ext_take, ext_put, OP1F_TAPE_UNDO_CHUNKS };
static bool flip(int place, u32 flags = KEEP, const Op1fCard* card = 0) {
    const Op1fCard* c = card ? card : A;
    bool ok = ask(c, record(OP1F_TAPE_LOAD, (u32)place, "", flags)) == 0;
    frame(); frame();
    ok = ok && state(c) == OP1F_TAPE_ASK_DONE && w_tape == place;
    op1f_tape_ask_end(c);
    return ok;
}
static void list_load(int place) { key_runs = true; model_load(place, 0); key_runs = false; frame(); }
static int held() { int n = 0; for (auto& r : rooms) n += (int)r.n; return n; }
static void lent_unit(bool ext = false) {                // a room lent, guarded behind its end, tape 1 loaded
    fresh_unit();
    for (auto& w : room_memory) w = 0x5a5a5a5au;
    lend(A, room_memory, ROOM);
    if (ext) join(B, &EXT_PART);
}
static bool room_whole() { for (u32 i = ROOM / 4; i < ROOM / 4 + 64; ++i) if (room_memory[i] != 0x5a5a5a5au) return false; return true; }
static void some_edits(int n, u32 seed, bool ext = false) { for (int i = 0; i < n; ++i) edit((int)((seed + i * 971) % MAP), seed + (u32)i, ext && i % 2 == 0); }

static void the_undo() {
    // The same edits, steps back and forward, on two tapes: once with switches between, once each in one go.
    bool ok = true, after = true;
    for (int ext = 0; ext < 2; ++ext) {
        std::string one[3], two[3];
        for (int away = 1; away >= 0; --away) {
            lent_unit(ext != 0);
            auto go = [&](int place) { if (away) ok = ok && flip(place); };
            some_edits(5, 100, ext != 0); undo(); undo();
            if (away) one[0] = undo_state(); else ok = ok && undo_state() == one[0];
            if (away) {
                go(1); some_edits(3, 40, ext != 0); undo(); two[0] = undo_state();
                for (int i = 0; i < 10; ++i) { go(i & 1); ok = ok && undo_state() == (i & 1 ? two[0] : one[0]) && held() == 1 && line_has("has its steps again"); lines.clear(); }
                go(0); ok = ok && undo_state() == one[0] && room_whole();
            }
            redo(); std::string a = undo_state(); go(1); go(0); ok = ok && undo_state() == a;
            some_edits(2, 300, ext != 0); undo(); go(1); go(0); redo(); go(1); go(0); undo(); undo(); undo();
            if (away) one[1] = undo_state(); else after = after && undo_state() == one[1];
        }
        for (int away = 1; away >= 0; --away) {                                  // the second tape's own, in one go
            lent_unit(ext != 0);
            if (away) { some_edits(4, 100, ext != 0); ok = ok && flip(1); } else list_load(1);
            some_edits(3, 40, ext != 0); undo();
            if (away) { ok = ok && flip(0) && flip(1); }
            redo(); some_edits(7, 900, ext != 0); undo(); undo();
            if (away) ok = ok && flip(0) && flip(1);
            if (away) two[1] = undo_state(); else after = after && undo_state() == two[1];
        }
    }
    check("undo: two tapes' steps kept over ten flips, every record, chunk and word as it was left, with and without another pack's part", ok);
    check("undo: edits, steps back and forward behind the flips come out as in a run that never left", after);

    lent_unit();
    some_edits(12, 10); for (int i = 0; i < 7; ++i) undo();
    std::string was = undo_state();
    ok = u_live == 0 && u_steps == 8 && flip(1) && flip(0) && undo_state() == was;
    for (int i = 0; i < 7; ++i) redo();
    was = undo_state(); ok = ok && flip(1) && flip(0) && undo_state() == was && u_live == 7;
    check("undo: eight records, the live one the first or the last", ok);

    lent_unit();
    ok = flip(1) && held() == 0 && u_steps == 1 && !line_has("tape undo");
    some_edits(2, 5); ok = ok && flip(0) && held() == 1 && flip(1) && held() == 0 && u_steps == 3;
    u_steps = 1; memcpy(u_records, u_records + 2 * RECORD, RECORD); for (auto& b : u_refs) b = b >> 2 & 1; u_live = 0;   // its steps gone meanwhile
    ok = ok && flip(0) && held() == 0 && flip(1) && u_steps == 1;
    check("undo: a tape with no step back or forward keeps nothing and gets nothing", ok);

    // Every way a history is dropped: the tape is then as the unit loads it.
    ok = true;
    for (int way = 0; way < 9; ++way) {
        lent_unit();
        some_edits(3, 20);
        ok = ok && flip(1) && held() == 1;
        lines.clear();
        if (way == 0) list_load(2);                                              // the list, a copy, the disk mode's end
        if (way == 1) ok = ok && flip(2, 0);                                     // this pack's, without the flag
        if (way == 2) ok = ok && flip(2, OP1F_TAPE_FOLLOW, B);                   // another pack's
        if (way == 3) { ok = ok && ask(A, record(OP1F_TAPE_NEW, 0, "x")) == 0; frame(); frame(); }
        if (way == 4) { load_lost = true; ask(A, record(OP1F_TAPE_LOAD, 2, "", KEEP)); frame(); frame(); load_lost = false; ok = ok && state(A) == OP1F_TAPE_ASK_FAILED; w_tape = 1; }
        if (way == 5) { ask(A, record(OP1F_TAPE_DELETE, 0)); key_wakes(); frame(); ok = ok && line_has("it is deleted"); tapes[0].label = "back"; }
        if (way == 6) ok = ok && lend(A, 0, 0) == 1 && lend(A, room_memory, ROOM) == 1;
        if (way == 7) ok = ok && lend(A, room_memory + 8, ROOM - 64) == 1;
        if (way == 8) { key_runs = true; op1f_tape_ask_loading(0); key_runs = false; }  // the loaded tape loaded anew
        ok = ok && held() == 0 && line_has("dropped");
        op1f_tape_ask_end(A);
        if (w_tape != 1) ok = ok && flip(1);
        ok = ok && flip(0) && u_steps == 1 && u_live == 0;
        if (!ok) { fprintf(stderr, "way %d\n", way); break; }
    }
    check("undo: dropped at a load without the flag (the list, a pack, a new tape), at one that fails, at its place's delete, with its room", ok);

    lent_unit();
    some_edits(3, 20); was = undo_state();
    ok = flip(1); some_edits(2, 60); std::string other = undo_state();
    ask(A, record(OP1F_TAPE_DELETE, 3)); key_wakes(); frame(); op1f_tape_ask_end(A);
    ok = ok && held() == 1 && flip(0) && undo_state() == was && flip(1) && undo_state() == other;
    ok = ok && ask(A, record(OP1F_TAPE_NEW, 0, "scratch", KEEP)) == 0; frame(); frame(); op1f_tape_ask_end(A);
    ok = ok && w_tape == 3 && held() == 2 && flip(0, KEEP, B) && undo_state() == was && flip(1) && undo_state() == other;
    check("undo: kept over a new tape with the flag, another pack's ask with it, and the delete of another place", ok);

    // A tape changed while it was away: no history, and one line that says so.
    ok = true;
    const char* says[] = { "not what it was", "clips are not", "clips are not", "a clip", "a clip", "storage", "storage", "storage", "as a load leaves it", "as a load leaves it", "a pack keeps", "0x", "work of its own" };
    for (int way = 0; way < 13; ++way) {
        lent_unit(true);
        some_edits(4, 20, true); undo();
        was = undo_state();
        ok = ok && flip(1);
        lines.clear();
        int slot = disk[0].clips.rbegin()->first;
        if (way == 0) disk[0].map[3875] = 4000;
        if (way == 1) disk[0].clips.erase(slot);
        if (way == 2) disk[0].clips[511] = disk[0].clips[slot];
        if (way == 3) disk[0].clips[slot][6] += 1;                               // its end
        if (way == 4) disk[0].clips[disk[0].clips.begin()->first][1] = 7;        // a word the unit keeps beside it
        if (way == 5) opened = [] { if (w_tape == 0) u_refs[8191] = 1; };
        if (way == 6) opened = [] { if (w_tape == 0) u_refs[map_of(0)[20]] = 0; };
        if (way == 7) opened = [] { if (w_tape == 0) u_refs[map_of(0)[20]] = 3; };
        if (way == 8) opened = [] { if (w_tape == 0) u_steps = 2; };
        if (way == 9) opened = [] { if (w_tape == 0) u_live = 1; };
        if (way == 10) opened = [] { if (w_tape == 0) { for (u32& x : u_ext[0]) if (x) { x = 0; break; } } };   // its table, the bytes as they were
        if (way == 11) { u_records[7752 + 28 * 300] ^= 1; opened = [] { if (w_tape == 0) { *tag_of(0) = 77; memset(clip_of(0, 301), 0x11, 28); } }; }   // nothing of the tape's
        if (way == 12) opened = [] { if (w_tape == 0) edits_left = 60; };
        ok = ok && flip(0) && held() == 0;
        if (way == 11) ok = ok && undo_state() == was;
        else ok = ok && line_has("in place 1 dropped") && line_has(says[way]) && !line_has("again") && u_live == (way == 9 ? 1 : 0) && u_steps == (way == 8 ? 2 : 1);
        if (!ok) { fprintf(stderr, "way %d\n", way); break; }
    }
    check("undo: a tape changed behind the base's back (map, clip, chunk, a part's byte, a step) gets no history; what the files do not hold is no change", ok);
}

static void the_undo_room() {
    const u32 three = 4 * RECORD + CHUNKS;                                       // a history of three edits
    fresh_unit();
    bool ok = lend(A, room_memory, three - 4) == 1;
    some_edits(3, 20); ok = ok && flip(1) && held() == 0 && line_has("place 1 are not kept") && line_has("too small") && flip(0) && u_steps == 1;
    fresh_unit();
    ok = ok && lend(A, room_memory, three) == 1; some_edits(3, 20); std::string was = undo_state();
    ok = ok && flip(1) && held() == 1 && flip(0) && undo_state() == was;
    check("undo room: a history one word too long is not kept, with a line; one that just fits is", ok);

    fresh_unit();
    for (auto& w : room_memory) w = 0x5a5a5a5au;
    lend(A, room_memory, 2 * three + 3);
    some_edits(3, 20); ok = flip(1); some_edits(3, 50); std::string second = undo_state();
    ok = ok && flip(2) && held() == 2; some_edits(3, 80); std::string third = undo_state();
    lines.clear(); ok = ok && flip(3) && held() == 2 && line_has("1 other tape dropped");           // the first one's, the oldest
    ok = ok && flip(1) && undo_state() == second && flip(2) && undo_state() == third && flip(0) && u_steps == 1 && room_memory[2 * three / 4] == 0x5a5a5a5au;
    fresh_unit();
    lend(A, room_memory, 2 * three - 4);
    some_edits(3, 20); was = undo_state(); ok = ok && flip(1); some_edits(3, 50); lines.clear();
    ok = ok && flip(0) && undo_state() == was && line_has("too small for both") && held() == 0 && flip(1) && u_steps == 1;
    for (u32 spare = 36; spare <= 40; spare += 4) {                              // a part's longest bytes stay free for the compare
        fresh_unit(); join(B, &EXT_PART);
        lend(A, room_memory, 2 * (three + 4 * 40) + spare);
        some_edits(3, 20, true); was = undo_state(); ok = ok && flip(1); some_edits(3, 50, true); second = undo_state(); lines.clear();
        ok = ok && flip(0) && undo_state() == was && line_has("too small for both") == (spare == 36) && flip(1) && (undo_state() == second) == (spare == 40);
    }
    check("undo room: the oldest history goes for a new one, never that of the tape being loaded", ok);

    fresh_unit();
    ok = lend(A, 0, 64) == 0 && lend(A, (char*)room_memory + 2, 64) == 0 && lend(A, room_memory, 3) == 0 && op1f_tape_undo_room(A, room_memory, ROOM) == 0 && op1f_tape_undo_room(0, 0, 0) == 0 && lines.size() == 5;
    ok = ok && lend(A, 0, 0) == 1 && lines.size() == 5;                          // nothing to give back
    for (int i = 0; i < 4; ++i) ok = ok && lend(cards[i], room_memory + i * 64, 256) == 1;
    ok = ok && lend(cards[4], room_memory + 999, 256) == 0 && line_has("four other packs") && lend(cards[2], 0, 0) == 1 && lend(cards[4], room_memory + 999, 256) == 1;
    ask_running = 1; ok = ok && lend(A, 0, 0) == 0 && lend(A, room_memory, 512) == 0 && join(A, &EXT_PART) == 0 && line_has("an ask runs") && rooms[0].bytes == 256; ask_running = 0;
    lent_unit(); some_edits(3, 20); was = undo_state(); ok = ok && flip(1) && lend(A, room_memory, ROOM) == 1 && held() == 1 && flip(0) && undo_state() == was;
    check("undo room: refused with no buffer, from elsewhere, for a fifth pack and while an ask runs; the same one said again holds", ok);

    fresh_unit();
    some_edits(3, 20); ok = flip(1) && line_has("lent no room") && held() == 0 && flip(0) && u_steps == 1;
    lent_unit(); some_edits(3, 20);
    ok = ok && flip(1, KEEP, B) && held() == 0 && line_has("lent no room");
    check("undo room: without one the switch is made and nothing is kept, with a line", ok);

    ok = true;
    for (int way = 0; way < 5; ++way) {
        lent_unit(); some_edits(3, 20); lines.clear();
        if (way == 0) u_steps = 9;
        if (way == 1) u_live = 4;
        if (way == 2) u_steps = 0;
        if (way == 3) u_refs[map_of(1)[20]] = 0;
        if (way == 4) map_of(1)[7] = 9000;
        ok = ok && flip(1);
        ok = ok && held() == 0 && line_has("not in a state the base knows");
        if (!ok) { fprintf(stderr, "way %d\n", way); break; }
    }
    check("undo: a state the base does not know is not kept", ok);

    lent_unit(); some_edits(3, 20); was = undo_state();
    edits_in_lock = true;
    ok = ask(A, record(OP1F_TAPE_LOAD, 1, "", KEEP)) == 0; frame(); frame();
    ok = ok && state(A) == OP1F_TAPE_ASK_UNIT_BUSY && w_tape == 0 && undo_state() == was && calls.find("load") == std::string::npos && held() == 0;
    edits_in_lock = false; edits_left = 0; op1f_tape_ask_end(A);
    check("undo: an edit of the unit's found under the lock: UNIT_BUSY, the tape loaded still and its steps there", ok && flip(1) && held() == 1);
}

static void the_undo_parts() {
    lent_unit();
    some_edits(3, 20, true);
    bool ok = flip(1) && held() == 0 && line_has("another pack keeps audio") && flip(0) && u_steps == 1;
    Op1fTapeUndoPart words = part_of(4, word_take, word_put);
    lent_unit(); ok = ok && join(B, &words) == 1; some_edits(3, 20, true);
    ok = ok && flip(1) && held() == 0 && line_has("another pack keeps audio");                  // a part that does not say it keeps audio
    lent_unit(); some_edits(3, 20, true); some_edits(4, 700); for (int i = 0; i < 4; ++i) undo();
    lines.clear(); ok = ok && flip(1) && held() == 0 && line_has("another pack keeps audio");   // in the redo's records too
    check("undo part: chunks of another pack's beside a step and no part that says so: nothing is kept", ok);

    // The same with a part that says it keeps chunks, but not these: another pack's, or the same pack's with one left out.
    ok = true;
    for (int way = 0; way < 5; ++way) {
        lent_unit();
        static u32 table[EXT];
        Op1fTapeUndoPart others = part_of(4, word_take, word_put, OP1F_TAPE_UNDO_CHUNKS);
        for (u32& w : u_word) w = 0xffffffffu;                                    // a pack whose records hold no chunk
        Op1fTapeUndoPart short_of = part_of(EXT * 2, [](unsigned r, void* to) { ext_take(r, to); unsigned short* h = (unsigned short*)to; for (int i = 0; i < EXT; ++i) if (h[i] != 0xffff && r == 2) { h[i] = 0xffff; break; } }, ext_put, OP1F_TAPE_UNDO_CHUNKS);
        some_edits(4, 20, true);
        if (way == 0 || way == 4) ok = ok && join(B, &others) == 1;
        if (way == 1) ok = ok && join(B, &short_of) == 1;
        if (way == 2) { ok = ok && join(B, &EXT_PART) == 1 && join(cards[2], &others) == 1; u_word[1] = 0xffff0000u | 7777u; }   // one that nobody marks
        if (way == 3) { ok = ok && join(B, &EXT_PART) == 1 && join(cards[2], &others) == 1; u_word[1] = 0xffff0000u | 8192u; }   // one the storage has not
        if (way == 4) { for (int i = 2; i < 6; ++i) ok = ok && join(cards[i], &others) == (i < 5 ? 1 : 0); ok = ok && line_has("four other packs"); }   // the one that holds them refused
        memcpy(table, u_ext[u_live], sizeof table);
        lines.clear();
        ok = ok && flip(1) && held() == 0 && line_has("place 1 are not kept") && line_has(way == 2 ? "not in a state" : way == 3 ? "no tape has" : "another pack keeps audio");
        parts_called = 0;
        ok = ok && flip(0) && u_steps == 1 && u_live == 0 && parts_called == 0 && !memcmp(table, u_ext[0], sizeof table);      // the table as the unit's load left it
        if (!ok) { fprintf(stderr, "way %d\n", way); break; }
    }
    check("undo part: every chunk held looked for in the map and in the parts' tables, one by one: one left over and nothing is kept, the live table untouched", ok);

    lent_unit(true); ok = join(cards[2], &words) == 1;
    some_edits(5, 20, true); undo(); std::string was = undo_state();
    u_word[3] = 0; for (int i = 0; i < 8; ++i) u_word[i] = 0x100u + (u32)i;
    parts_called = 0; ok = ok && flip(1) && parts_called == 6;
    for (u32& w : u_word) w = 0;
    u_word[0] = 0x100u + 4u; ok = ok && flip(0) && parts_called == 13 && undo_state() == was && u_word[0] == 0x100u && u_word[5] == 0x105u && u_word[6] == 0;
    u_word[4] = 0x99u; ok = ok && flip(1); lines.clear(); u_word[0] = 0x98u; ok = ok && flip(0) && u_steps == 1 && line_has("what a pack keeps");
    check("undo part: two packs' bytes taken and put back record by record, under the lock, and compared", ok);

    ok = true;
    for (int way = 0; way < 5; ++way) {
        lent_unit(way != 0); some_edits(3, 20); ok = ok && flip(1) && held() == 1;
        Op1fTapeUndoPart more = EXT_PART; more.each = 4 * EXT;
        if (way == 0) ok = ok && join(B, &EXT_PART) == 1;                        // joined late
        if (way == 1) ok = ok && join(B, &more) == 1;
        if (way == 2) ok = ok && join(B, 0) == 1;
        if (way == 3) ok = ok && join(cards[2], &words) == 1;
        if (way == 4) ok = ok && join(B, &EXT_PART) == 1;                        // the same again: nothing new
        lines.clear(); if (way == 1) join(B, &EXT_PART);                         // and back: still another set
        ok = ok && flip(0) && u_steps == (way == 4 ? 4 : 1) && (way == 4 || line_has("not what it was"));
        some_edits(2, 90); was = undo_state(); ok = ok && flip(1) && flip(0) && undo_state() == was;   // and from then on
        if (!ok) { fprintf(stderr, "way %d\n", way); break; }
    }
    check("undo part: joined late, changed or taken back: what was held before is not put back, what comes after is", ok);

    fresh_unit();
    Op1fTapeUndoPart bad[] = { part_of(4, word_take, word_put, 0, 12), part_of(0, word_take, word_put), part_of(6, word_take, word_put), part_of(0x40004, word_take, word_put),
                               part_of(4, 0, word_put), part_of(4, word_take, 0), part_of(4, word_take, word_put, 2) };
    ok = true; for (auto& p : bad) ok = ok && join(A, &p) == 0;
    ok = ok && op1f_tape_undo_part(A, &words) == 0 && lines.size() == 8 && join(A, 0) == 1 && parts_said == 0;
    Op1fTapeUndoPart old = part_of(4, word_take, word_put, 99, 16); ok = ok && join(A, &old) == 1 && parts[0].part.flags == 0;   // a record without the flags' word
    for (int i = 1; i < 4; ++i) ok = ok && join(cards[i], &words) == 1;
    ok = ok && join(cards[4], &words) == 0 && line_has("four other packs");
    check("undo part: a record that is no good, a fifth pack's or one from elsewhere refused, each with a line", ok);
}

static void the_four_blocks() {
    lent_unit();
    bool ok = fades_out.size() == 4;
    for (int i = 0; i < 6; ++i) ok = ok && flip(1 + (i & 1), i & 2 ? KEEP : 0u) && fades_out.size() == 4;
    ask(A, record(OP1F_TAPE_NEW, 0, "x")); frame(); frame(); op1f_tape_ask_end(A); ok = ok && fades_out.size() == 4;
    list_load(0); ok = ok && fades_out.size() == 8; frame(); ok = ok && fades_out.size() == 8;
    ok = ok && flip(1) && fades_out.size() == 8;
    load_lost = true; ask(A, record(OP1F_TAPE_LOAD, 2)); frame(); frame(); load_lost = false; ok = ok && fades_out.size() == 8;
    check("blocks: the four a load leaves behind given back once, on the background worker, behind the base's own loads only", ok);

    lent_unit();
    saver_takes = -1;                                                            // the worker does not come round
    ok = true; for (int i = 1; i <= 16; ++i) ok = ok && flip(2 - (i & 1)) && fades_out.size() == 4u + 4u * (u32)i && !line_has("stay taken");
    ok = ok && flip(1) && fades_out.size() == 72 && line_has("19008 bytes");
    worker_rank = 2; worker(); ok = ok && fades_out.size() == 72;                // raised by one of its jobs, or lent a higher thread's rank: not now
    worker_rank = 1; saver_asked = true; worker(); ok = ok && fades_out.size() == 8;
    ok = ok && flip(2) && flip(1) && fades_out.size() == 16 && saves == saves_by_key + 2;       // the worker never at its savers: in a sound's job
    worker_runs = true; op1f_tape_fades_back(); worker_runs = false; ok = ok && fades_out.size() == 8;
    saver_takes = 3; for (int i = 0; i < 4; ++i) ok = ok && flip(2 - (i & 1)) && fades_out.size() == 8;
    check("blocks: sixteen loads' wait at most, given back only at the worker's own rank; more stay taken, with a line", ok);
}

// The tape left: its place, loop and settings as they are in use at the moment it goes, in its own document.
static void the_tape_left() {
    bool ok = true;
    for (int how = 0; how < 12; ++how) {
        fresh_unit();
        if (how & 1) w_transport = 2;                                            // it plays
        in_use["pos"] = number(4711); in_use["loop_in"] = number(88);            // moved, the worker not asked, or asked and behind its queue
        if (how & 2) { model_notify(&saver_object); saver_left = 500; }
        u32 what = how < 8 ? (u32)OP1F_TAPE_LOAD : (u32)OP1F_TAPE_NEW;
        ok = ok && ask(A, record(what, 1, what == OP1F_TAPE_NEW ? "x" : "", how & 4 ? (u32)OP1F_TAPE_FOLLOW : 0u)) == 0;
        frame();
        ok = ok && state(A) == OP1F_TAPE_ASK_DONE && sleeps < 5 && tapes[0].doc["pos"].number == 4711 && tapes[0].doc["loop_in"].number == 88 && saves_by_key == 1;
        ok = ok && (what == OP1F_TAPE_NEW || (read_at_load["pos"].number == 9001 && read_at_load["loop_in"].number == 51));
        op1f_tape_ask_end(A); list_load(0); ok = ok && in_use["pos"].number == 4711;
        if (!ok) { fprintf(stderr, "how %d\n", how); break; }
    }
    check("left: a load and a new tape leave the place, the loop and the settings as they were, at rest and playing, the worker asked before or not, in one frame", ok);

    // The worker's turn in the middle of the switch: what is in use is one tape's there, the document the other's.
    fresh_unit();
    in_use["pos"] = number(4711); saver_takes = 30;
    in_switch = [] { saver_asked = true; bool was = key_runs; key_runs = false; worker(); key_runs = was; };
    ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; frame(); in_switch = 0;
    ok = ok && state(A) == OP1F_TAPE_ASK_DONE && tapes[0].doc["pos"].number == 4711 && read_at_load["pos"].number == 9001 && saves == 1;
    in_use["pos"] = number(333);
    for (int i = 0; i < 3; ++i) frame();
    ok = ok && saves == 2 && tapes[1].doc["pos"].number == 333 && tapes[0].doc["pos"].number == 4711 && tapes[1].doc["tempobpmdecimal"].number == 1001;
    check("left: the worker's turn while the tape changes writes nothing, and is asked for again behind it", ok);

    fresh_unit();
    load_lost = true; ok = ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; frame(); load_lost = false;
    ok = ok && state(A) == OP1F_TAPE_ASK_FAILED && saver_shut == 0;
    fresh_unit();
    flush_left = -1; ok = ok && ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; frame(); flush_left = 0;
    saver_asked = true; worker(); ok = ok && state(A) == OP1F_TAPE_ASK_UNIT_BUSY && saves == 1 && tapes[0].doc["tempobpmdecimal"].number == 1234;
    lent_unit(false); saver_takes = 30;
    edits_in_lock = true; in_switch = [] { in_switch = 0; saver_asked = true; key_runs = false; worker(); key_runs = true; };   // its turn right before the copy finds work
    ok = ok && ask(A, record(OP1F_TAPE_LOAD, 1, "", OP1F_TAPE_KEEP_UNDO)) == 0; frame(); edits_in_lock = false; edits_left = 0;
    ok = ok && state(A) == OP1F_TAPE_ASK_UNIT_BUSY && w_tape == 0; in_use["pos"] = number(333); for (int i = 0; i < 3; ++i) frame();
    ok = ok && saves == 2 && tapes[0].doc["pos"].number == 333;
    check("left: behind a switch that did not come to its end the worker writes again, what it missed too", ok);
}

static void beside_another() {
    fresh_unit();
    bool ok = op1f_tape_aside() == 0;
    op1f_tape_aside_say(0, 1); Op1fCard stranger; memset(&stranger, 0, sizeof stranger); op1f_tape_aside_say(&stranger, 1); ok = ok && op1f_tape_aside() == 0;
    op1f_tape_aside_say(A, 1); ok = ok && op1f_tape_aside() == 1;
    told = [] { aside_in_changed = op1f_tape_aside(); };
    aside_in_changed = 9; key_runs = true; model_load(1, 0); key_runs = false;                   // a load of the owner's
    ok = ok && op1f_tape_aside() == 0;
    op1f_tape_aside_say(A, 1);                                                               // a late word of the tape before
    frame();
    check("aside: a card's word, ended by every load before the packs are told", ok && aside_in_changed == 0 && op1f_tape_aside() == 0);
    told = [] { op1f_tape_aside_say(A, 1); };
    ask(A, record(OP1F_TAPE_LOAD, 2)); frame(); frame();
    check("aside: said in the pack's changed it stays until the next load", op1f_tape_aside() == 1);
    op1f_tape_aside_say(B, 0); ok = op1f_tape_aside() == 1;                                  // it said nothing
    op1f_tape_aside_say(B, 7); op1f_tape_aside_say(A, 0); ok = ok && op1f_tape_aside() == 1;
    op1f_tape_aside_say(B, 0); ok = ok && op1f_tape_aside() == 0;
    op1f_tape_aside_say(A, 1); ok = ok && op1f_tape_aside() == 1; op1f_tape_aside_say(A, 0); ok = ok && op1f_tape_aside() == 0;
    check("aside: a card takes its own word back while the tape stays loaded, never another's", ok);
}

static void the_list() {
    fresh_unit();
    static u32 rows[4] = { 0, 2, 3, 9 };
    static unsigned char object[0x100]; memset(object, 0, sizeof object);
    *(u32*)(object + 4) = 12; *(const u32**)(object + 0x60) = rows; *(const u32**)(object + 0x64) = rows + 4;
    w_list = object; w_mode = 12; w_screen = 50;
    auto at = [&](float row, u32* place) { memcpy(object + 0x84, &row, 4); return op1f_tape_list(place); };
    u32 p = 5;
    bool ok = at(0.5f, &p) == 1 && p == 0 && at(1.5f, &p) == 1 && p == 2 && at(2.75f, &p) == 1 && p == 3 && at(3.5f, &p) == 1 && p == 9 && at(1.5f, 0) == 1;
    ok = ok && at(4.5f, &p) == 1 && p == 0xffffffffu && at(-1.0f, &p) == 1 && p == 0 && at(1e20f, &p) == 1 && p == 0xffffffffu;
    *(const u32**)(object + 0x64) = rows; ok = ok && at(0.5f, &p) == 1 && p == 0xffffffffu; *(const u32**)(object + 0x64) = rows + 4;
    check("list: the highlighted row's place, a row another pack added, none past the last or with no row", ok);
    *(u32*)(object + 0x58) = 1; ok = at(1.5f, &p) == 2 && p == 2; *(u32*)(object + 0x58) = 2; ok = ok && at(1.5f, &p) == 3 && p == 2;
    *(u32*)(object + 0x58) = 7; ok = ok && at(1.5f, &p) == 1; *(u32*)(object + 0x58) = 0; ok = ok && at(1.5f, &p) == 1;
    check("list: 2 while a name is typed, 3 while a delete is asked, 1 for its rows", ok);
    w_screen = 27; ok = at(1.5f, &p) == 0 && p == 0xffffffffu; w_screen = 50; w_mode = 3; ok = ok && at(1.5f, &p) == 0; w_mode = 12;
    *(u32*)(object + 4) = 3; ok = ok && at(1.5f, &p) == 0; w_list = 0; ok = ok && op1f_tape_list(&p) == 0;
    w_mode = w_screen = 0;
    check("list: 0 in another mode, on another screen, or while the mode's object is another's", ok);
}

static void list_shown(std::vector<u32> rows, float row) {                       // the unit's list on the screen as it stands
    list_model.rows = rows; list_row(row); list_word(4) = 12;
    *(u32**)(list_model.bytes + 0x60) = list_model.rows.data(); *(u32**)(list_model.bytes + 0x64) = list_model.rows.data() + rows.size();
    w_list = list_model.bytes; w_mode = 12; w_screen = 50;
}
static bool shows(std::vector<u32> rows, float row) { return list_model.rows == rows && list_row() == row; }
static void the_list_anew() {
    fresh_unit();
    list_shown({ 0, 1, 2, 3 }, 2.75f);
    bool ok = ask(A, record(OP1F_TAPE_DELETE, 2)) == 0; frame();
    ok = ok && shows({ 0, 1, 3 }, 2.5f) && list_model.did == "rows rows use3 ";                // the highlighted one's: the row that took its place
    ok = ok && state(A) == OP1F_TAPE_ASK_DONE; op1f_tape_ask_end(A); list_model.did.clear();
    ok = ok && ask(A, record(OP1F_TAPE_DELETE, 3)) == 0; frame(); op1f_tape_ask_end(A);
    ok = ok && shows({ 0, 1 }, 1.5f); list_row(1.1f);
    tapes[2].label = "back"; ok = ok && ask(A, record(OP1F_TAPE_LABEL, 1, "new")) == 0; frame(); op1f_tape_ask_end(A);
    ok = ok && shows({ 0, 1, 2 }, 1.5f);
    list_shown({ 0, 1, 2 }, 2.5f); ok = ok && ask(A, record(OP1F_TAPE_DELETE, 1)) == 0; frame(); op1f_tape_ask_end(A);
    ok = ok && shows({ 0, 2 }, 1.5f);                                                          // one above it: it stays on its tape
    check("list: a delete and a name make the rows anew, the highlight on its tape, or on a row that is there", ok);

    fresh_unit();
    list_shown({ 0, 1, 2, 3 }, 3.5f); list_model.added = 2;
    ok = hide(A, 0x08) == 1 && shows({ 0, 1, 2, 8, 9 }, 3.5f) && list_model.did == "rows rows use8 ";
    list_row(4.5f); list_model.did.clear();
    ok = ok && hide(A, 0x08) == 1 && list_model.did.empty() && hide(B, 0x08) == 1 && list_model.did.empty();   // the same places: nothing new
    ok = ok && hide(A, 0x02) == 1 && shows({ 0, 2, 8, 9 }, 3.5f) && hide(A, 0) == 1 && hide(B, 0) == 1 && shows({ 0, 1, 2, 3, 8, 9 }, 5.5f);
    list_row(1.5f); ok = ok && ask(A, record(OP1F_TAPE_LOAD, 1)) == 0; list_model.did.clear(); frame(); ok = ok && shows({ 0, 1, 2, 3, 8, 9 }, 1.5f) && list_model.did == "rows rows use1 ";
    check("list: a change of the hidden places and a load too; a pack's own rows behind them, the highlight held there as well", ok);

    ok = true;
    for (u32 step = 0; step < 3; ++step)
        for (u32 gone = 1; gone < 3; ++gone) {
            fresh_unit();
            list_shown({ 0, 1, 2, 3 }, 1.5f); list_word(0x58) = step;                          // the second's being named or deleted
            ok = ok && ask(A, record(OP1F_TAPE_DELETE, gone)) == 0; frame();
            ok = ok && list_word(0x58) == (gone == 1 ? 0 : step) && (list_model.did.find("step0") != std::string::npos) == (gone == 1 && step != 0);
        }
    check("list: a name or a delete begun there is given up when its tape is gone, and only then", ok);

    fresh_unit();
    for (int i = 0; i < 4; ++i) tapes[i].type = i == 2 ? 1 : 0;
    list_model.type = 1; list_shown({ 2 }, 0.5f);
    ok = ask(A, record(OP1F_TAPE_DELETE, 2)) == 0; frame(); ok = ok && shows({}, 0.5f) && list_model.did == "rows use- ";
    fresh_unit();
    list_shown({ 0, 1, 2, 3 }, 0.5f); w_mode = 3;
    ok = ok && ask(A, record(OP1F_TAPE_DELETE, 2)) == 0 && hide(A, 2) == 1; frame(); ok = ok && list_model.did.empty();
    w_mode = 12; list_word(4) = 3; key_wakes(); ok = ok && hide(A, 4) == 1 && list_model.did.empty() && list_stale == 0;
    check("list: none left of the type shown: no row; in another mode nothing is made", ok);
    w_mode = w_screen = 0; w_list = 0;
}

static void the_input_count() {
    using namespace cards_unit;
    op1f_slot_set(&cards_unit::state.inputs, 0); op1f_slot_set(&cards_unit::state.inputs, 1);
    u32 record[4] = { 20, 0, 0, 0 };
    taker = 1;
    bool ok = op1f_input_events() == 0 && op1f_input_down(record, 0) == 1 && who_saw == "first " && seen_at_first == 1 && op1f_input_events() == 1;
    ok = ok && op1f_input_turn(2, -1) == 1 && seen_at_first == 2 && op1f_input_events() == 2 && op1f_input_down(record, 1) == 1 && op1f_input_events() == 3;
    check("events: a down and a turn the first pack takes are counted, before its function is called", ok);
    taker = 0;
    ok = op1f_input_down(record, 0) == 0 && op1f_input_events() == 4 && op1f_input_turn(0, 1) == 0 && op1f_input_events() == 5;
    top_takes = true; ok = ok && op1f_input_down(record, 0) == 1 && op1f_input_events() == 6; top_takes = false;
    op1f_input_up(20); op1f_input_down(0, 0);
    check("events: one the unit gets and one the base's page takes are counted, a key's up is not", ok && op1f_input_events() == 6);
}

int main() {
    for (int i = 0; i < 12; ++i) {
        memset(&card_store[i], 0, sizeof card_store[i]);
        snprintf(names[i], sizeof names[i], "card %d", i);
        *(const char**)&card_store[i].name = names[i];
        cards.push_back(&card_store[i]);
    }
    A = cards[0]; B = cards[1];
    the_take(); the_load(); the_follow(); the_full_disk(); the_rest_of_the_asks(); the_end(); hidden_places(); beside_another(); the_undo(); the_undo_room(); the_undo_parts(); the_four_blocks(); the_list(); the_list_anew(); the_input_count();
    printf("tape asks host test: %s\n", failed ? "FAILED" : "ok");
    return failed ? 1 : 0;
}
