// Host test of the base's write into a tape track (module/build_b72_tape_write.cpp, base 72), with the capture whose
// state it asks (module/build_b71_tape_capture.cpp): each refusal; BUSY at the take (another write, a capture), and a
// capture's take BUSY while a write waits or runs; a write taken, the key loop woken, and done at the turn with the
// firmware's calls in the design's order; the chunk-at-a-time writes covering exactly from to from + frames (byte
// offsets frame x 8, the frames' words 2 x (frame - from)); the room read (free chunks and chunks only other records
// hold count, chunks the live record holds do not) and ROOM with no call after it but the lock's release; the step
// begun with 0 when the free chunks already number the range's, with the range's chunks otherwise; the step's mark
// found after a full history let its oldest go; a swallowed step (the mark not found) giving UNIT_BUSY with both tags
// as they were; a short write giving the step back and FAILED; the flush that never ends; the unit's edits busy, and an
// edit queued while the flush ran; the tape's audio not yet saved (a record's byte at +2 or half-word at +4); MOVED and
// LEFT before the turn, and under the lock; the loop's edges' call after every write; end() withdrawing a waiting
// write, and an end while the key thread writes; eight cards' states. The firmware's calls are stand-ins that note
// each call in order.
// Built for a 32-bit target (the card header holds four-byte addresses), once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/tape_write_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_tape_write.py runs it. VERBOSE=1 prints the base's lines.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

typedef unsigned int u32;
static int lines, masks_open;
static char last_line[400];
static bool verbose = getenv("VERBOSE") != 0;
extern "C" void op1f_log(int level, const char*, int, const char* format, ...) {
    ++lines;
    va_list a; va_start(a, format); vsnprintf(last_line, sizeof last_line, format, a); va_end(a);
    if (verbose) fprintf(stderr, "[%d] %s\n", level, last_line);
}
extern "C" unsigned op1f_mask() { ++masks_open; return 0x55u; }
extern "C" void op1f_unmask(unsigned was) { if (was == 0x55u) --masks_open; }

// The firmware's words.
extern "C" volatile int mock_tape_place, mock_tape_speed, mock_tape_transport, mock_tape_loop_in, mock_tape_loop_out,
    mock_tape_track, mock_tape_index, mock_disk_mode, mock_tape_speed_before, mock_undo_current;
volatile int mock_tape_place, mock_tape_speed, mock_tape_transport, mock_tape_loop_in, mock_tape_loop_out, mock_tape_track,
    mock_tape_index, mock_disk_mode, mock_tape_speed_before, mock_undo_current;
extern "C" volatile unsigned char mock_tape_recording, mock_tape_loop_on, mock_tape_loop_armed;
volatile unsigned char mock_tape_recording, mock_tape_loop_on, mock_tape_loop_armed;
enum { RECORD = 22160, TAG = 0x568c, CHUNKS = 8192 };
enum { HELD = 24, HELD_SIZE = 28 };                      // the records of the tape's audio in memory
extern "C" u32 mock_undo_records[8 * RECORD / 4], mock_undo_refs[CHUNKS / 4], mock_tape_held[HELD * HELD_SIZE / 4];
u32 mock_undo_records[8 * RECORD / 4], mock_undo_refs[CHUNKS / 4], mock_tape_held[HELD * HELD_SIZE / 4];
extern "C" int mock_tape_lock_word;
int mock_tape_lock_word;

static unsigned wanted;                                  // the capture's stages' words
extern "C" void op1f_stages_want(unsigned places) { wanted = places; }

// The firmware's calls: each noted, in order, in `events`.
static std::string events;
static void note(const char* format, ...) {
    char one[160];
    va_list a; va_start(a, format); vsnprintf(one, sizeof one, format, a); va_end(a);
    events += one;
    events += ";";
}
struct Piece { int track; u32 offset, bytes; const int* frames; };
static std::vector<Piece> pieces;
static int edits_busy, service_left, services, locked, swallow, wakes, short_piece = -1, short_answer;
static int moves_at_service = -1;                        // the tape starts at this service call
static int queues_at_service = -1;                       // the unit queues an edit of its own at this service call
static void (*during_write)();                           // called inside the first write
static int tag(int r) { return *(int*)((char*)mock_undo_records + r * RECORD + TAG); }
static void set_tag(int r, int v) { *(int*)((char*)mock_undo_records + r * RECORD + TAG) = v; }
static unsigned char* refs() { return (unsigned char*)mock_undo_refs; }
static unsigned char* held(int r) { return (unsigned char*)mock_tape_held + r * HELD_SIZE; }

extern "C" int mock_edits_busy() { note("busy"); return edits_busy; }
extern "C" int mock_tape_service(int flush) {
    note("service %d", flush);
    ++services;
    if (services == moves_at_service) mock_tape_transport = 2;
    if (services == queues_at_service) edits_busy = 1;
    if (service_left > 0) { --service_left; return 1; }
    return 0;
}
extern "C" void mock_tape_lock(void* lock) { note("lock"); if (lock != &mock_tape_lock_word) note("WRONG LOCK"); ++locked; }
extern "C" void mock_tape_unlock(void* lock) { note("unlock"); if (lock != &mock_tape_lock_word) note("WRONG LOCK"); --locked; }
// As the unit's: the live record copied to the next one (the oldest let go first when all eight are used), then the
// tag stored on the new live record; a swallowed one (another pack's hook) stores the tag on the live record alone.
// "drop" noted when fewer chunks than asked are free (a reference byte of 0): the oldest steps would be let go.
extern "C" void mock_undo_begin(int chunks, int t) {
    note("begin %d %d", chunks, t);
    int free_now = 0;
    for (int c = 0; c < CHUNKS; ++c) free_now += refs()[c] == 0;
    if (chunks > 0 && free_now < chunks) note("drop");
    if (!swallow) {
        char* r = (char*)mock_undo_records;
        if (mock_undo_current + 1 >= 8) {
            memmove(r, r + RECORD, 7 * RECORD);
            mock_undo_current = mock_undo_current - 1;
        }
        memcpy(r + (mock_undo_current + 1) * RECORD, r + mock_undo_current * RECORD, RECORD);
        mock_undo_current = mock_undo_current + 1;
    }
    set_tag(mock_undo_current, t);
}
extern "C" int mock_undo_step(int* first, int* last) {
    note("undo");
    if (first == 0 || last == 0) note("NO POINTERS");
    if (mock_undo_current == 0) return 0;
    mock_undo_current = mock_undo_current - 1;
    *first = *last = -1;
    return 1;
}
extern "C" int mock_track_write(int track, u32 offset, u32 bytes, const int* frames) {
    note("write %d %u %u", track, offset, bytes);
    pieces.push_back(Piece{ track, offset, bytes, frames });
    if (pieces.size() == 1 && during_write) during_write();
    if ((int)pieces.size() - 1 == short_piece) return short_answer;
    return (int)bytes;
}
extern "C" void mock_chunks_stale(int from, int to) { note("stale %d %d", from, to); }
extern "C" void mock_edges_stale(int from, int to, int in, int out, u32 tracks) { note("edges %d %d %d %d %u", from, to, in, out, tracks); }
extern "C" void mock_wake() { ++wakes; }

static int ask_busy;                                     // a pack's ask for a tape (module/build_b83_tape_asks.cpp): 1 while one waits or runs
extern "C" int op1f_tape_ask_busy(void) { return ask_busy; }
#include "../../../module/build_b71_tape_capture.cpp"
#include "../../../module/build_b72_tape_write.cpp"

static int failures, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static const unsigned END = 15876000;
static Op1fCard card(const char* name) { Op1fCard c; memset(&c, 0, sizeof c); strncpy(c.name, name, 16); return c; }
static int buffer[2 * 50000];
static Op1fTapeWrite ask(unsigned track, unsigned from, unsigned frames) {
    Op1fTapeWrite w;
    w.bytes = 24; w.track = track; w.from = from; w.frames = frames; w.buffer = buffer; w.flags = 0;
    return w;
}
static int state(const Op1fCard* c) { return op1f_tape_write_state(c); }
static void stands() {                                   // the tape stands, loaded, the disk mode shut
    mock_tape_transport = 0; mock_tape_speed = 0; mock_tape_speed_before = 0; mock_tape_recording = 0;
    mock_disk_mode = 0; mock_tape_index = 3;
}
// The undo's records: `live` the live one, tags 100 + r; every chunk free (the room ample).
static void undo_at(int live) {
    memset(mock_undo_records, 0, sizeof mock_undo_records);
    memset(mock_undo_refs, 0, sizeof mock_undo_refs);
    for (int r = 0; r < 8; ++r) set_tag(r, 100 + r);
    mock_undo_current = live;
}
static void clear() {
    events.clear(); pieces.clear();
    lines = 0; wakes = 0; services = 0;
    edits_busy = 0; service_left = 0; swallow = 0; short_piece = -1; moves_at_service = -1; queues_at_service = -1;
    during_write = 0;
}
// The pieces cover from to from + frames, one chunk each, the frames' words at 2 x (frame - from).
static bool covers(unsigned track, unsigned from, unsigned frames) {
    unsigned f = from;
    for (size_t i = 0; i < pieces.size(); ++i) {
        const Piece& p = pieces[i];
        if (p.track != (int)track || p.offset != f * 8u || p.bytes == 0 || (p.bytes & 7u) != 0) return false;
        unsigned k = p.bytes / 8u;
        if ((f >> 14) != ((f + k - 1u) >> 14)) return false;                       // inside one chunk
        if (((f + k) & 0x3fffu) != 0 && f + k != from + frames) return false;      // up to a chunk's end, or the range's
        if (p.frames != buffer + 2u * (f - from)) return false;
        f += k;
    }
    return f == from + frames;
}
static Op1fCard a, b;
static void end_a() {                                    // inside the write: it runs, so busy, and an end cannot stop it
    CHECK(state(&a) == OP1F_TAPE_WRITE_WAITING && op1f_tape_write_busy() == 1);
    op1f_tape_write_end(&a);
    CHECK(state(&a) == OP1F_TAPE_WRITE_WAITING && op1f_tape_write_busy() == 1);
}

int main() {
    a = card("bounce"); b = card("other");
    Op1fCard z = card("ninth");
    stands();
    undo_at(2);
    for (int i = 0; i < 2 * 50000; ++i) buffer[i] = i;

    // ---- the refusals: an answer of 1, a line that says why, no call, nothing changed
    clear();
    Op1fTapeWrite w = ask(0, 1000, 100);
    CHECK(op1f_tape_write(0, &w) == OP1F_TAPE_WRITE_REFUSED && strstr(last_line, "no card or no record"));
    CHECK(op1f_tape_write(&a, 0) == OP1F_TAPE_WRITE_REFUSED && strstr(last_line, "no card or no record"));
    w.bytes = 23; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "under 24 bytes")); w.bytes = 24;
    w.track = 4; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "track is over 3")); w.track = 3;
    w.frames = 0; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "no frames")); w.frames = 100;
    w.from = END - 10; w.frames = 11; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "past the tape's end"));
    w.from = END; w.frames = 1; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "past the tape's end"));
    w.from = 5; w.frames = 0xfffffffeu; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "past the tape's end"));
    w.from = 1000; w.frames = 100;
    w.buffer = 0; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "not on 4 bytes"));
    w.buffer = (const int*)((const char*)buffer + 2); CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "not on 4 bytes")); w.buffer = buffer;
    w.flags = 1; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "does not know")); w.flags = 0;
    mock_tape_recording = 1; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "the tape records")); mock_tape_recording = 0;
    mock_tape_transport = 1; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "the tape records"));
    mock_tape_transport = 3; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "the tape winds"));
    mock_tape_transport = 2; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "the tape moves")); mock_tape_transport = 0;
    mock_tape_speed = 4055; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "the tape moves")); mock_tape_speed = 0;   // slowing after the stop key
    mock_tape_speed_before = 12; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "the tape moves")); mock_tape_speed_before = 0;
    mock_disk_mode = 1; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "the disk mode is open")); mock_disk_mode = 0;
    mock_tape_index = -1; CHECK(op1f_tape_write(&a, &w) == 1 && strstr(last_line, "no tape is loaded")); mock_tape_index = 3;
    CHECK(lines == 19 && events.empty() && wakes == 0 && masks_open == 0);
    CHECK(state(&a) == OP1F_TAPE_WRITE_NONE && state(0) == OP1F_TAPE_WRITE_NONE);
    op1f_tape_write_turn();
    CHECK(events.empty());

    // ---- a write taken, the key loop woken, done at the turn: the calls in the design's order
    clear();
    w = ask(1, 10000, 40000);
    CHECK(op1f_tape_write(&a, &w) == 0 && state(&a) == OP1F_TAPE_WRITE_WAITING && wakes == 1 && events.empty());
    CHECK(lines == 1 && strstr(last_line, "'bounce' taken: track 2, frames 10000 to 49999"));
    w.from = 0; w.track = 3;                             // the record may be used again at once: the base kept a copy
    service_left = 2;
    op1f_tape_write_turn();
    CHECK(state(&a) == OP1F_TAPE_WRITE_DONE);
    // (every chunk free: the step begun with 0, no older step let go; the edges' call after every write)
    CHECK(events == "busy;service 1;service 1;service 1;lock;busy;begin 0 -1;write 1 80000 51072;write 1 131072 131072;"
                    "write 1 262144 131072;write 1 393216 6784;stale 10000 50000;edges 10000 50000 0 0 2;unlock;");
    CHECK(covers(1, 10000, 40000));
    CHECK(mock_undo_current == 3 && tag(2) == 102 && tag(3) == -1 && tag(1) == 101);   // the mark gone, the old tag back
    CHECK(lines == 2 && strstr(last_line, "'bounce' done: track 2, frames 10000 to 49999") && !strstr(last_line, "chunk"));
    CHECK(locked == 0 && masks_open == 0);
    clear();
    op1f_tape_write_turn();                              // nothing waits: no call
    CHECK(events.empty() && state(&a) == OP1F_TAPE_WRITE_DONE);

    // ---- one chunk, the last ones of the tape, a range on whole chunks
    const unsigned starts[] = { 0, 16384, 16383, END - 1, END - 16000 };
    const unsigned counts[] = { 1, 16384, 2, 1, 16000 };
    for (int i = 0; i < 5; ++i) {
        clear();
        w = ask(i & 3, starts[i], counts[i]);
        CHECK(op1f_tape_write(&a, &w) == 0);
        op1f_tape_write_turn();
        CHECK(state(&a) == OP1F_TAPE_WRITE_DONE && covers(i & 3, starts[i], counts[i]));
        unsigned n = ((starts[i] + counts[i] - 1) >> 14) - (starts[i] >> 14) + 1;
        CHECK(events.find("lock;busy;begin 0 -1;write") != std::string::npos && pieces.size() == n);
    }
    CHECK(mock_undo_current == 7 && tag(0) == 101 && tag(1) == 102 && tag(6) == -1 && tag(7) == -1);   // five more steps: the oldest let go

    // ---- a full history: the oldest let go, the mark on the record below the live one, the write done
    undo_at(7);
    clear();
    w = ask(0, 0, 100);
    CHECK(op1f_tape_write(&a, &w) == 0);
    op1f_tape_write_turn();
    CHECK(state(&a) == OP1F_TAPE_WRITE_DONE && mock_undo_current == 7);
    CHECK(tag(6) == 107 && tag(7) == -1 && tag(5) == 106 && tag(0) == 101);

    // ---- a swallowed step: the mark not found, UNIT_BUSY, both tags as they were, nothing written
    for (int live = 0; live < 8; live += 7) {
        undo_at(live);
        clear();
        swallow = 1;
        CHECK(op1f_tape_write(&a, &w) == 0);
        op1f_tape_write_turn();
        CHECK(state(&a) == OP1F_TAPE_WRITE_UNIT_BUSY && pieces.empty());
        CHECK(events == "busy;service 1;lock;busy;begin 0 -1;unlock;");
        CHECK(mock_undo_current == live && tag(live) == 100 + live && (live == 0 || tag(live - 1) == 99 + live));
        CHECK(lines == 2 && strstr(last_line, "another pack's edit holds the undo step"));
    }

    // ---- the room: free chunks and chunks only other records hold count; the live record's do not. The step begun with
    // the range's 4 chunks when fewer are free (the unit lets the oldest go), with 0 when 4 or more are
    w = ask(2, 10000, 40000);                            // 4 chunks
    for (int k = 0; k < 5; ++k) {
        undo_at(2);
        clear();
        memset(refs(), 0x05, CHUNKS);                    // every chunk held by the live record (bit 2) and record 0
        const int frees[] = { 1, 2, 2, 4, 5 }, other[] = { 2, 1, 2, 0, 3 };   // 3, 3, 4, 4, 8 in all
        int free_ones = frees[k], others = other[k];
        for (int c = 0; c < free_ones; ++c) refs()[100 + c] = 0;
        for (int c = 0; c < others; ++c) refs()[200 + c] = (unsigned char)(c ? 0x08 : 0x01);   // a later record's, the oldest's
        CHECK(op1f_tape_write(&a, &w) == 0);
        op1f_tape_write_turn();
        if (k < 2) {                                     // short by one: no call after the room's read but the release
            CHECK(state(&a) == OP1F_TAPE_WRITE_ROOM && events == "busy;service 1;lock;busy;unlock;");
            CHECK(mock_undo_current == 2 && tag(2) == 102 && tag(1) == 101 && strstr(last_line, "not room enough"));
        } else {
            CHECK(state(&a) == OP1F_TAPE_WRITE_DONE && covers(2, 10000, 40000));
            CHECK(events.find(k == 2 ? "lock;busy;begin 4 -1;drop;write" : "lock;busy;begin 0 -1;write") != std::string::npos);
            CHECK((events.find("drop") != std::string::npos) == (k == 2));
        }
    }
    // a swallowed step with every chunk but the range's held: begun with 0, nothing let go, UNIT_BUSY
    undo_at(2);
    clear();
    memset(refs(), 0x05, CHUNKS);
    for (int c = 0; c < 4; ++c) refs()[300 + c] = 0;
    swallow = 1;
    CHECK(op1f_tape_write(&a, &w) == 0);
    op1f_tape_write_turn();
    CHECK(state(&a) == OP1F_TAPE_WRITE_UNIT_BUSY && events == "busy;service 1;lock;busy;begin 0 -1;unlock;" && pieces.empty());
    CHECK(mock_undo_current == 2 && tag(2) == 102 && tag(1) == 101);
    undo_at(2);

    // ---- a short write: one step back, FAILED, no stale marks
    for (int k = 0; k < 2; ++k) {
        undo_at(2);
        clear();
        short_piece = k == 0 ? 1 : 0;
        short_answer = k == 0 ? 131072 - 8 : -1;
        CHECK(op1f_tape_write(&a, &w) == 0);
        op1f_tape_write_turn();
        CHECK(state(&a) == OP1F_TAPE_WRITE_FAILED && mock_undo_current == 2 && tag(2) == 102);
        CHECK(events == (k == 0 ? "busy;service 1;lock;busy;begin 0 -1;write 2 80000 51072;write 2 131072 131072;undo;unlock;"
                                : "busy;service 1;lock;busy;begin 0 -1;write 2 80000 51072;undo;unlock;"));
        CHECK(lines == 2 && strstr(last_line, "undone") && strstr(last_line, k == 0 ? "frame 16384" : "frame 10000"));
    }

    // ---- the flush never ends: UNIT_BUSY after 256 calls, no lock
    undo_at(2);
    clear();
    service_left = 1 << 30;
    CHECK(op1f_tape_write(&a, &w) == 0);
    op1f_tape_write_turn();
    CHECK(state(&a) == OP1F_TAPE_WRITE_UNIT_BUSY && services == 256 && events.find("lock") == std::string::npos);
    CHECK(strstr(last_line, "pending work did not end") && mock_undo_current == 2);

    // ---- the unit's edits at work: UNIT_BUSY, its test the only call
    clear();
    edits_busy = 1;
    CHECK(op1f_tape_write(&a, &w) == 0);
    op1f_tape_write_turn();
    CHECK(state(&a) == OP1F_TAPE_WRITE_UNIT_BUSY && events == "busy;" && strstr(last_line, "edits were at work"));

    // ---- an edit the unit queued while the flush ran: asked again under the lock, UNIT_BUSY, nothing changed
    undo_at(2);
    clear();
    service_left = 2;
    queues_at_service = 2;
    CHECK(op1f_tape_write(&a, &w) == 0);
    op1f_tape_write_turn();
    CHECK(state(&a) == OP1F_TAPE_WRITE_UNIT_BUSY && events == "busy;service 1;service 1;service 1;lock;busy;unlock;");
    CHECK(pieces.empty() && mock_undo_current == 2 && tag(2) == 102 && locked == 0);
    CHECK(lines == 2 && strstr(last_line, "queued an edit of its own"));

    // ---- the tape's audio not yet saved: a record's byte at +2 or half-word at +4 (the first record, the last);
    // other bytes of a record do not count
    const struct { int record, at; unsigned char value; bool busy; } unsaved[] = {
        { 0, 2, 1, true }, { 23, 2, 0x80, true }, { 0, 4, 1, true }, { 23, 5, 0x80, true }, { 11, 4, 8, true },
        { 5, 0, 1, false }, { 5, 1, 1, false }, { 5, 6, 0xff, false }, { 5, 3, 0xff, false }, { 23, 27, 0xff, false },
    };
    for (int i = 0; i < 10; ++i) {
        undo_at(2);
        clear();
        memset(mock_tape_held, 0, sizeof mock_tape_held);
        held(unsaved[i].record)[unsaved[i].at] = unsaved[i].value;
        CHECK(op1f_tape_write(&a, &w) == 0);
        op1f_tape_write_turn();
        if (unsaved[i].busy) {
            CHECK(state(&a) == OP1F_TAPE_WRITE_UNIT_BUSY && events == "busy;service 1;lock;busy;unlock;" && pieces.empty());
            CHECK(mock_undo_current == 2 && tag(2) == 102 && strstr(last_line, "the tape still holds audio not saved"));
        } else {
            CHECK(state(&a) == OP1F_TAPE_WRITE_DONE && covers(2, 10000, 40000));
        }
    }
    memset(mock_tape_held, 0, sizeof mock_tape_held);

    // ---- before the turn: the tape moved, recorded or slowed (MOVED), another tape or the disk mode (LEFT): no call
    for (int k = 0; k < 6; ++k) {
        clear();
        stands();
        CHECK(op1f_tape_write(&a, &w) == 0);
        if (k == 0) mock_tape_transport = 2;
        if (k == 1) mock_tape_recording = 1;
        if (k == 2) mock_tape_speed = 100;
        if (k == 3) mock_tape_speed_before = 100;
        if (k == 4) mock_tape_index = 4;
        if (k == 5) mock_disk_mode = 1;
        op1f_tape_write_turn();
        CHECK(state(&a) == (k < 4 ? OP1F_TAPE_WRITE_MOVED : OP1F_TAPE_WRITE_LEFT) && events.empty() && lines == 2);
    }
    stands();

    // ---- the tape starts during the flush: MOVED under the lock, nothing written
    clear();
    service_left = 3;
    moves_at_service = 4;
    CHECK(op1f_tape_write(&a, &w) == 0);
    op1f_tape_write_turn();
    CHECK(state(&a) == OP1F_TAPE_WRITE_MOVED && events == "busy;service 1;service 1;service 1;service 1;lock;unlock;");
    stands();

    // ---- the loop's edges: their call after the stale marks, after every write, with the loop's ends and the track's bit
    mock_tape_loop_in = 20000; mock_tape_loop_out = 30000;
    struct { unsigned track, from, frames; } near[] = {
        { 2, 25000, 10000 },                             // over the loop's end
        { 0, 15000, 6000 },                              // over its start
        { 0, 100000, 1000 },                             // far away
        { 1, 20100, 100 },                               // inside, just after the start
        { 1, 19500, 200 },                               // before the start, not reaching it
        { 3, 29800, 100 },                               // inside, just before the end
        { 3, 22000, 1000 },                              // inside, far from both ends
    };
    for (int i = 0; i < 7; ++i) {
        clear();
        w = ask(near[i].track, near[i].from, near[i].frames);
        CHECK(op1f_tape_write(&a, &w) == 0);
        op1f_tape_write_turn();
        char stale[120];
        unsigned to = near[i].from + near[i].frames;
        snprintf(stale, sizeof stale, "stale %u %u;edges %u %u 20000 30000 %u;unlock;", near[i].from, to, near[i].from, to, 1u << near[i].track);
        CHECK(state(&a) == OP1F_TAPE_WRITE_DONE && events.size() >= strlen(stale) && events.compare(events.size() - strlen(stale), strlen(stale), stale) == 0);
    }
    mock_tape_loop_in = 0; mock_tape_loop_out = 0;

    // ---- BUSY at the take: another write waits, a capture waits; a capture's take BUSY while a write waits
    undo_at(2);
    clear();
    w = ask(0, 0, 100);
    CHECK(op1f_tape_write_busy() == 0);
    CHECK(op1f_tape_write(&b, &w) == 0 && state(&b) == OP1F_TAPE_WRITE_WAITING && op1f_tape_write_busy() == 1);
    CHECK(op1f_tape_write(&a, &w) == OP1F_TAPE_WRITE_BUSY && strstr(last_line, "a write waits or runs") && state(&a) == OP1F_TAPE_WRITE_DONE);
    CHECK(op1f_tape_write(&b, &w) == OP1F_TAPE_WRITE_BUSY && state(&b) == OP1F_TAPE_WRITE_WAITING);
    int cbuf[2 * 100];
    Op1fTapeCapture c;
    c.bytes = 32; c.track = 0; c.from = 1000; c.frames = 100; c.lead = 0; c.flags = 0; c.buffer = cbuf; c.room = sizeof cbuf;
    CHECK(op1f_tape_capture(&a, &c) == OP1F_TAPE_CAPTURE_BUSY && strstr(last_line, "a write waits or runs"));
    CHECK(op1f_tape_capture_state(&a, 0) == OP1F_TAPE_CAPTURE_NONE && op1f_tape_capture_busy() == 0 && wanted == 0);
    // end() withdraws the waiting write: nothing written, a line, the next take allowed
    lines = 0;
    op1f_tape_write_end(&b);
    CHECK(state(&b) == OP1F_TAPE_WRITE_NONE && lines == 1 && strstr(last_line, "'other' withdrawn before its turn"));
    CHECK(op1f_tape_write_busy() == 0);
    op1f_tape_write_turn();
    CHECK(events.empty() && wakes == 1);
    CHECK(op1f_tape_capture(&b, &c) == 0 && op1f_tape_capture_busy() == 1);
    CHECK(op1f_tape_write(&a, &w) == OP1F_TAPE_WRITE_BUSY && strstr(last_line, "a capture waits or runs"));
    op1f_tape_capture_end(&b);
    CHECK(op1f_tape_capture_busy() == 0);
    CHECK(op1f_tape_write(&a, &w) == 0 && wakes == 2);
    op1f_tape_write_turn();
    CHECK(state(&a) == OP1F_TAPE_WRITE_DONE);
    op1f_tape_write_end(&a);
    CHECK(state(&a) == OP1F_TAPE_WRITE_NONE);
    ask_busy = 1;                                        // a tape asked for by a pack waits or runs: both takes BUSY
    CHECK(op1f_tape_write(&a, &w) == OP1F_TAPE_WRITE_BUSY && strstr(last_line, "a tape a pack asked for waits or runs") && state(&a) == OP1F_TAPE_WRITE_NONE);
    CHECK(op1f_tape_capture(&b, &c) == OP1F_TAPE_CAPTURE_BUSY && strstr(last_line, "a tape a pack asked for waits or runs"));
    ask_busy = 0;

    // ---- an end while the key thread writes: the write runs to its end, WAITING until then, NONE after it
    undo_at(2);
    clear();
    during_write = end_a;
    CHECK(op1f_tape_write(&a, &w) == 0);
    op1f_tape_write_turn();
    CHECK(state(&a) == OP1F_TAPE_WRITE_NONE && events.find("stale 0 100;edges 0 100 0 0 1;unlock;") != std::string::npos);
    CHECK(op1f_tape_write_busy() == 0);
    CHECK(lines == 2 && strstr(last_line, "'bounce' done"));
    CHECK(op1f_tape_write(&a, &w) == 0);                 // a new take
    op1f_tape_write_end(&a);
    CHECK(state(&a) == OP1F_TAPE_WRITE_NONE);

    // ---- eight cards keep their states: a ninth is refused until one ends
    static Op1fCard many[8];
    char name[16];
    for (int i = 0; i < 8; ++i) {
        snprintf(name, sizeof name, "keeper %d", i);
        many[i] = card(name);
        CHECK(op1f_tape_write(&many[i], &w) == 0);
        mock_tape_index = 9; op1f_tape_write_turn(); mock_tape_index = 3;
        CHECK(state(&many[i]) == OP1F_TAPE_WRITE_LEFT);
    }
    CHECK(op1f_tape_write(&z, &w) == OP1F_TAPE_WRITE_REFUSED && strstr(last_line, "eight other packs"));
    op1f_tape_write_end(&many[5]);
    CHECK(op1f_tape_write(&z, &w) == 0 && state(&z) == OP1F_TAPE_WRITE_WAITING && state(&many[5]) == OP1F_TAPE_WRITE_NONE);
    op1f_tape_write_turn();
    CHECK(state(&z) == OP1F_TAPE_WRITE_DONE && state(&many[4]) == OP1F_TAPE_WRITE_LEFT);
    CHECK(op1f_tape_write(&many[4], &w) == 0);           // a new take replaces its failed state
    op1f_tape_write_turn();
    CHECK(state(&many[4]) == OP1F_TAPE_WRITE_DONE);

    CHECK(masks_open == 0 && locked == 0);
    printf("tape write host test: %s (%d checks, %d failures)\n", failures ? "FAILED" : "ok", checks, failures);
    return failures ? 1 : 0;
}
