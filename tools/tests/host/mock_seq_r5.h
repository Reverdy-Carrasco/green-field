// The PC's stand-ins for module/build_r6_seq.cpp (OP1F_HOST): the firmware's words as a map of addresses, its calls
// (the note functions write into a list the test reads; the catalog's JSON answers nothing, unless a test defines
// OP1F_MOCK_JSON_OWN and gives its own before it takes the unit in: seq_lists_test.cpp), the mask as nothing
// (one thread), and the cards unit's names the sequencer unit calls: the second list of cards, and the records of
// the calls into packs as a stack, the nearest the last, which is what the cards unit's walk finds on one thread.
// Included by the unit itself before its code; tools/tests/host/seq_sim_r5.h, included after it, drives it.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static std::map<u32, u32> mock_words;
static std::map<u32, u8> mock_bytes;
static bool mock_verbose = getenv("VERBOSE") != 0;
static int mock_lines;
static std::vector<std::string> mock_said;              // the base's lines, in order

#define W32(a) (*(volatile u32*)&mock_words[(u32)(a)])
#define W8(a) (*(volatile u8*)&mock_bytes[(u32)(a)])
#define MASK_OFF(mask) ((mask) = 0)
#define MASK_ON(mask) ((void)(mask))

static void mock_log(int level, const char*, int, const char* format, ...) {
    ++mock_lines;
    char line[400];
    va_list a; va_start(a, format); vsnprintf(line, sizeof line, format, a); va_end(a);
    mock_said.push_back(line);
    if (mock_verbose) fprintf(stderr, "[%d] %s\n", level, line);
}

// What reached the instrument: "+60/100" a note begun, "-60" one ended, in order.
static std::vector<std::string> mock_played;
static void mock_note_on(int note, int velocity, int, int, int, int, int) { mock_played.push_back("+" + std::to_string(note) + "/" + std::to_string(velocity)); }
static void mock_note_off(int note, int, int, int, int, int) { mock_played.push_back("-" + std::to_string(note)); }
static int mock_octave;                                 // the keyboard's octave: key 0 plays 53 + 12 x this
static NoteRecord mock_note_record(int key, int velocity) { NoteRecord r = { (u32)(53 + key + 12 * mock_octave), (u32)velocity, 0, 0 }; return r; }
static void mock_bend(int, int) {}
static int mock_restart_allowed() { return 1; }
static void mock_restart() {}
static u32 mock_player_word;
static u32* mock_player() { return &mock_player_word; }
static void* mock_current_player() { return 0; }
static int mock_overlay_match(void*, u32) { return 0; }
#ifndef OP1F_MOCK_JSON_OWN
static int mock_json_read(const char*, void*) { return 0; }
static int mock_json_write(void*, void*) { return 0; }
static const void* mock_json_member(const void*, const char*) { return 0; }
static u32 mock_json_size(const void*) { return 0; }
static const void* mock_json_element(const void*, u32) { return 0; }
static void mock_json_make(void*, int) {}
static void* mock_json_place(void*, const char*) { return 0; }
static void* mock_json_append(void*, const void*) { return 0; }
static void* mock_json_assign(void*, const void*) { return 0; }
static void mock_json_destroy(void*) {}
static void mock_json_text(void*, const char*) {}
static void mock_json_number(void*, int) {}
static int mock_json_int(const void*) { return 0; }
#endif
static u32 mock_synth_list;                             // where the synth's list of sequencers stands
static u32 (*mock_seq_row)(u32 type);                   // the firmware's lookup of the row a list opens on
static int mock_file_size(const char*) { return -1; }
static int mock_file_open(const char*, const char*) { return -1; }
static int mock_file_read(void*, int, int, int) { return 0; }
static int mock_file_close(int) { return 0; }

#define STOCK_LOG mock_log
#define STOCK_NOTE_ON mock_note_on
#define STOCK_NOTE_OFF mock_note_off
#define STOCK_NOTE_RECORD mock_note_record
#define STOCK_BEND mock_bend
#define STOCK_RESTART_ALLOWED mock_restart_allowed
#define STOCK_RESTART mock_restart
#define STOCK_PLAYER_WORD mock_player
#define STOCK_CURRENT_PLAYER mock_current_player
#define STOCK_OVERLAY_MATCH mock_overlay_match
#define STOCK_JSON_READ mock_json_read
#define STOCK_JSON_WRITE mock_json_write
#define STOCK_JSON_MEMBER mock_json_member
#define STOCK_JSON_SIZE mock_json_size
#define STOCK_JSON_ELEMENT mock_json_element
#define STOCK_JSON_MAKE mock_json_make
#define STOCK_JSON_PLACE mock_json_place
#define STOCK_JSON_APPEND mock_json_append
#define STOCK_JSON_ASSIGN mock_json_assign
#define STOCK_JSON_DESTROY mock_json_destroy
#define STOCK_JSON_TEXT mock_json_text
#define STOCK_JSON_NUMBER mock_json_number
#define STOCK_JSON_TRUTH mock_json_number
#define STOCK_JSON_INT mock_json_int
#define STOCK_SEQ_ROW mock_seq_row
#define SYNTH_LIST ((u32)&mock_synth_list)
#define STOCK_FILE_SIZE mock_file_size
#define STOCK_FILE_OPEN mock_file_open
#define STOCK_FILE_READ mock_file_read
#define STOCK_FILE_CLOSE mock_file_close
#define STOCK_READ_MODE "rb"

// ---- the cards unit's names
Op1fCards2 op1f_cards_2;
unsigned op1f_cards_stand_in_shown;
static u32 mock_now_ms;
extern "C" unsigned op1f_ms() { return mock_now_ms; }
void op1f_cards_lists() {}
int op1f_cards_verdict(unsigned slot) { return slot < op1f_cards_2.count && op1f_cards_2.slots[slot].card ? 0 : 1; }
int op1f_cards_in_use(unsigned slot) { return op1f_cards_verdict(slot) == 0; }
int op1f_folders_write_base(const char*, const void*, unsigned bytes) { return (int)bytes; }

struct MockRecord { unsigned kind, slot; };
static std::vector<MockRecord> mock_records;            // the calls into packs running now, the nearest last
static unsigned mock_records_most = 8;                  // the table's places (RECORDS_MOST)
static int mock_free_claimed = -1;                      // a test's own answer for the free places, -1: the true count
static bool mock_refuse_next;                           // a test's: a call finds every place taken, after mock_refuse_skip calls that get theirs
static int mock_refuse_skip;
void op1f_cards_call_in(unsigned kind, unsigned slot, Op1fCallKept* kept) {
    kept->sp = 0;
    if (mock_refuse_next) { if (mock_refuse_skip > 0) --mock_refuse_skip; else { mock_refuse_next = false; kept->who = 0; return; } }
    if (mock_records.size() >= mock_records_most) { kept->who = 0; return; }
    kept->who = (unsigned)mock_records.size() + 1u;
    mock_records.push_back({kind, slot});
}
unsigned op1f_cards_records_free(void) {
    return mock_free_claimed >= 0 ? (unsigned)mock_free_claimed : mock_records_most - (unsigned)mock_records.size();
}
void op1f_cards_call_out(unsigned, const Op1fCallKept* kept) {
    if (kept->who == 0) return;                         // no place was taken
    if (kept->who != mock_records.size()) { fprintf(stderr, "mock: a call record given back out of order\n"); abort(); }
    mock_records.pop_back();
}
int op1f_cards_inside(const Op1fCard* card) {
    if (mock_records.empty()) return 0;
    const MockRecord& r = mock_records.back();
    return r.kind <= (unsigned)OP1F_CALL_INPUT && r.slot < op1f_cards_2.count && op1f_cards_2.slots[r.slot].card == card;
}
