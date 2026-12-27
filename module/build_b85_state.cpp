// Base 85: the manuals' shortcut, the pinned manuals and the small file that keeps them over a restart (piece 83, the
// last part of the base's side; the contract's sections 6 and 7).
//
// The shortcut, from any screen (op1f_manuals_key, called by the cards unit's key path, module/build_r6d_cards.cpp,
// before the base's top page and the packs are offered a key): it opens the last manual read at its place when its
// pack and its notes file are still there, else the PACKS page; when PACKS or a manual is up it closes it, and the
// screen under it comes back as it was. Its form is the setting MANUAL KEY (the options unit's PACKS list,
// module/build_r8_options.cpp): SHIFT TWICE (shift pressed, let go and pressed again within TWICE_MS of the base's
// frame clock, op1f_ms, with no other key pressed and no knob turned between; shift's presses go on to the unit as
// ever), HELP + COM (COM pressed while help is held; that press of COM and its release are the shortcut's alone) or
// OFF. Nothing in the first QUIET_MS after a start, and nothing while another unit's top page (the door's own, PERFS)
// is up, the door is busy (op1f_door_installing) or the disk mode is open; a screen key pressed after the shortcut and
// before its frame work makes it do nothing. The key thread only counts (the shortcuts, the screen keys it did not take:
// op1f_manuals_screen_keys, by which the reader drops a reading under way); the frame work (op1f_manuals_frame, from
// op1f_packs_frame) opens and closes.
//
// The pins: at most OP1F_MANUALS_PINS manuals, each a pack's name and its place. PACKS's grey press pins or unpins the
// chosen pack's manual (packs_pin); the reader's grey press the manual it shows, its grey turn goes to the next or the
// previous pinned manual at its own place (op1f_manuals_pin, op1f_manuals_pin_step). A pin whose pack or notes file is
// not found is passed over (the grey turn, the count) and stays, so that a pack that comes back has its pin back; only a
// seventeenth pin takes the place of the oldest pin whose pack is not there.
//
// The file user/pf/.manuals (the contract's section 7): `VERSION 1`, `KEY <0|1|2>`, `LAST <name> <place>`, a
// `PIN <name> <place>` a pinned manual; a place is px down the manual's layout, -1 its first screen. Read once, at the
// first frame work after the start (out of form: read as empty); written whole by op1f_folders_write_base (a temporary
// file renamed over it in one step) from the frame work when a pin or the setting changed, another manual became the
// last read, or a manual was left with a new place (`follow`): never for scrolling alone, never in the disk mode; a line
// the unit does not know is not written again.
//
// No division but by powers of two, no runtime. Compiled for the PC with OP1F_HOST defined by
// tools/tests/host/state_test.cpp, for the pure parts: the detector and the key counts, the file's text both ways, the
// pins' order and their seventeenth, when the file is written.

#include "build_r6e_card.h"
#include "build_b85_packs.h"

namespace manuals {

typedef unsigned int u32;
typedef int i32;
typedef unsigned char u8;

enum { PINS_MOST = OP1F_MANUALS_PINS, NAME_ROOM = 17, FILE_MOST = 1024, PLACE_MOST = 0x40000000, KEY_HELP = 0,
       KEY_SHIFT = 38, KEY_COM = 44, TWICE_MS = 350, QUIET_MS = 3000, RETRY_MS = 2000, RETRIES = 3 };
enum { SET_SHIFT_TWICE = OP1F_MANUALS_SHIFT_TWICE, SET_HELP_COM = OP1F_MANUALS_HELP_COM, SET_OFF = OP1F_MANUALS_OFF };

// ---------------------------------------------------------------- pure: names

static char low(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }
// The same name as the unit takes it: letters in either case, an underscore a space, at most 16 characters.
static int same_name(const char* a, const char* b) {
    for (u32 i = 0; i < 16u; ++i) {
        char x = low(a[i]), y = low(b[i]);
        if (x == '_') x = ' ';
        if (y == '_') y = ' ';
        if (x != y) return 0;
        if (x == 0) return 1;
    }
    return 1;
}
static void copy_name(char* out, const char* name) {
    u32 n = 0;
    while (name && name[n] && n < (u32)NAME_ROOM - 1u) { out[n] = name[n]; ++n; }
    out[n] = 0;
}

// ---------------------------------------------------------------- pure: the shortcut's detector (the key thread)

// What a key or a turn makes of the shortcut: TAKE, the event is the shortcut's and reaches nothing else; FIRE, the
// shortcut is asked (its frame work opens or closes).
enum { TAKE = 1, FIRE = 2 };
enum { P_NONE = 0, P_DOWN = 1, P_UP = 2 };
struct Detector { u32 phase, at, help, com_taken; };

// `ms` the base's frame clock (ms since its first frame); `blocked` another unit's top page is up.
static u32 detect(Detector* d, u32 setting, u32 what, u32 key, u32 ms, u32 blocked) {
    if (what == (u32)OP1F_UP) {
        if (key == (u32)KEY_COM && d->com_taken) { d->com_taken = 0; return TAKE; }   // the up of a COM the shortcut took
        if (key == (u32)KEY_HELP) d->help = 0;
        if (key == (u32)KEY_SHIFT && d->phase == (u32)P_DOWN) d->phase = P_UP;
        return 0;
    }
    if (what == (u32)OP1F_TURN) { d->phase = P_NONE; return 0; }
    if (what != (u32)OP1F_DOWN && what != (u32)OP1F_DOWN_SHIFT) return 0;
    if (key == (u32)KEY_HELP) { d->help = 1; d->phase = P_NONE; return 0; }
    if (ms < (u32)QUIET_MS || blocked || setting == (u32)SET_OFF) { d->phase = P_NONE; return 0; }
    if (setting == (u32)SET_HELP_COM) {
        d->phase = P_NONE;
        if (key == (u32)KEY_COM && d->help) { d->com_taken = 1; return TAKE | FIRE; }
        return 0;
    }
    if (setting != (u32)SET_SHIFT_TWICE) return 0;
    if (key != (u32)KEY_SHIFT) { d->phase = P_NONE; return 0; }
    if (d->phase == (u32)P_UP && ms - d->at <= (u32)TWICE_MS) { d->phase = P_NONE; return FIRE; }
    d->phase = P_DOWN;
    d->at = ms;
    return 0;
}

// A screen key (the pages' KEY_CLOSES): tempo, synth, drum, tape, mixer (1 to 5), the sequencer (21), COM (44), pressed
// with or without shift.
static int screen_key(u32 what, u32 key) {
    if (what != (u32)OP1F_DOWN && what != (u32)OP1F_DOWN_SHIFT) return 0;
    return (key >= 1u && key <= 5u) || key == 21u || key == (u32)KEY_COM;
}
// The key thread's counts: the shortcuts asked, the screen keys the shortcut did not take, and the count of shortcuts
// when the last such key came. A shortcut followed by a screen key before the frame work took it does nothing: the owner
// went to that screen.
struct Keys { volatile u32 fired, screen, dropped_at; };
static void key_seen(Keys* k, u32 made, u32 what, u32 key) {
    if (made & FIRE) k->fired = k->fired + 1u;
    else if (!(made & TAKE) && screen_key(what, key)) { k->screen = k->screen + 1u; k->dropped_at = k->fired; }
}
// The frame work's: 1 when a shortcut was asked since `taken` and no screen key came after it.
static int shortcut_stands(const Keys* k, u32 taken) { return k->fired != taken && k->dropped_at != k->fired; }

// ---------------------------------------------------------------- pure: the file's text

struct Manual { char name[NAME_ROOM]; i32 place; };
struct State { u32 key, has_last, pins; Manual last; Manual pin[PINS_MOST]; };

static void state_empty(State* st) {
    st->key = SET_SHIFT_TWICE;
    st->has_last = 0;
    st->pins = 0;
    st->last.name[0] = 0;
    st->last.place = -1;
}
static int starts(const char* p, u32 n, const char* word) {
    u32 i = 0;
    for (; word[i]; ++i) if (i >= n || p[i] != word[i]) return 0;
    return (int)i;
}
// A place: -1, or decimal digits up to PLACE_MOST.
static int parse_place(const char* p, u32 n, i32* out) {
    if (n == 2u && p[0] == '-' && p[1] == '1') { *out = -1; return 1; }
    if (n == 0 || n > 10u) return 0;
    u32 v = 0;
    for (u32 i = 0; i < n; ++i) {
        if (p[i] < '0' || p[i] > '9') return 0;
        if (v > 107374182u) return 0;                                         // past the most after this digit
        v = (v << 3) + (v << 1) + (u32)(p[i] - '0');
        if (v > (u32)PLACE_MOST) return 0;
    }
    *out = (i32)v;
    return 1;
}
// `<name> <place>`: the name one to sixteen plain characters, the place after the last space.
static int parse_manual(const char* p, u32 n, Manual* m) {
    u32 space = n;
    for (u32 i = 0; i < n; ++i) if (p[i] == ' ') space = i;
    if (space == n || space == 0 || space > 16u) return 0;
    if (!parse_place(p + space + 1, n - space - 1u, &m->place)) return 0;
    for (u32 i = 0; i < space; ++i) m->name[i] = p[i];
    m->name[space] = 0;
    if (m->name[0] == ' ' || m->name[space - 1u] == ' ') return 0;
    return 1;
}
// The file's text into `st`: 1 when in form; else 0 and `st` empty. A line the unit does not know is passed over; a pin
// past OP1F_MANUALS_PINS or a second pin of a name is left out.
static int parse_state(const char* text, u32 size, State* st) {
    state_empty(st);
    if (size > (u32)FILE_MOST) return 0;
    for (u32 i = 0; i < size; ++i) {
        u8 c = (u8)text[i];
        if (c != '\n' && c != '\r' && (c < 0x20 || c > 0x7e)) return 0;
    }
    u32 at = 0, line = 0;
    State got;
    state_empty(&got);
    while (at < size) {
        u32 end = at;
        while (end < size && text[end] != '\n') ++end;
        u32 n = end - at;
        if (n && text[at + n - 1u] == '\r') --n;
        const char* p = text + at;
        at = end + 1u;
        if (line++ == 0) {
            if (n != 9u || !starts(p, n, "VERSION 1")) return 0;
            continue;
        }
        if (n == 0) continue;
        int w;
        if ((w = starts(p, n, "KEY ")) != 0) {
            if (n != 5u || p[4] < '0' || p[4] > '2') return 0;
            got.key = (u32)(p[4] - '0');
        } else if ((w = starts(p, n, "LAST ")) != 0) {
            if (!parse_manual(p + w, n - (u32)w, &got.last)) return 0;
            got.has_last = 1;
        } else if ((w = starts(p, n, "PIN ")) != 0) {
            Manual m;
            if (!parse_manual(p + w, n - (u32)w, &m)) return 0;
            u32 twice = 0;
            for (u32 k = 0; k < got.pins; ++k) if (same_name(got.pin[k].name, m.name)) twice = 1;
            if (!twice && got.pins < (u32)PINS_MOST) got.pin[got.pins++] = m;
        }                                                                     // another line: not known, passed over
    }
    if (line == 0) return 0;
    *st = got;
    return 1;
}
static u32 put_text(char* out, u32 at, u32 room, const char* t) {
    while (*t && at < room) out[at++] = *t++;
    return at;
}
static u32 put_place(char* out, u32 at, u32 room, i32 place) {
    if (place < 0) return put_text(out, at, room, "-1");
    char digits[12];
    u32 n = 0, v = (u32)place;
    do {
        u32 q = 0, r = 0;                                                     // v / 10 by shift and subtraction
        for (int i = 31; i >= 0; --i) {
            r = (r << 1) | ((v >> i) & 1u);
            if (r >= 10u) { r -= 10u; q |= 1u << i; }
        }
        digits[n++] = (char)('0' + r);
        v = q;
    } while (v && n < 11u);
    while (n && at < room) out[at++] = digits[--n];
    return at;
}
// The file's text from `st`, pins with keep[i] 0 left out (keep 0: all kept): its length.
static u32 write_state(const State* st, const u8* keep, char* out, u32 room) {
    u32 at = put_text(out, 0, room, "VERSION 1\nKEY ");
    char k[2] = { (char)('0' + (st->key <= 2u ? st->key : 0u)), 0 };
    at = put_text(out, at, room, k);
    at = put_text(out, at, room, "\n");
    if (st->has_last && st->last.name[0]) {
        at = put_text(out, at, room, "LAST ");
        at = put_text(out, at, room, st->last.name);
        at = put_text(out, at, room, " ");
        at = put_place(out, at, room, st->last.place);
        at = put_text(out, at, room, "\n");
    }
    for (u32 i = 0; i < st->pins && i < (u32)PINS_MOST; ++i) {
        if (keep && !keep[i]) continue;
        at = put_text(out, at, room, "PIN ");
        at = put_text(out, at, room, st->pin[i].name);
        at = put_text(out, at, room, " ");
        at = put_place(out, at, room, st->pin[i].place);
        at = put_text(out, at, room, "\n");
    }
    return at;
}

// ---------------------------------------------------------------- pure: the pins

static i32 pin_of(const State* st, const char* name) {
    if (!name) return -1;
    for (u32 i = 0; i < st->pins; ++i) if (same_name(st->pin[i].name, name)) return (i32)i;
    return -1;
}
// The grey turn's pin: from the manual `from`, `by` pins on (wrapping), passing over those `ok` says are gone. From a
// manual that is not pinned (or gone): the first pin there. -1 when none is there.
static i32 pin_step(const State* st, const u8* ok, const char* from, i32 by) {
    u32 n = st->pins, there = 0;
    i32 first = -1;
    for (u32 i = 0; i < n; ++i) if (ok[i]) { ++there; if (first < 0) first = (i32)i; }
    if (!there) return -1;
    i32 at = pin_of(st, from);
    if (at < 0 || !ok[at]) return first;
    while (by > 0) { do { at = at + 1 >= (i32)n ? 0 : at + 1; } while (!ok[at]); --by; }
    while (by < 0) { do { at = at == 0 ? (i32)n - 1 : at - 1; } while (!ok[at]); ++by; }
    return at;
}
// A pin's rank among those there, from 1, and how many are there.
static u32 pin_rank(const State* st, const u8* ok, u32 index, u32* there) {
    u32 rank = 0;
    *there = 0;
    for (u32 i = 0; i < st->pins; ++i) if (ok[i]) { ++*there; if (i <= index) ++rank; }
    return rank;
}
// The pin at `at` taken out, the order kept (`ok` with it, when given).
static void pin_out(State* st, u8* ok, u32 at) {
    for (u32 i = at; i + 1u < st->pins; ++i) { st->pin[i] = st->pin[i + 1u]; if (ok) ok[i] = ok[i + 1u]; }
    --st->pins;
}
// A pin put on (at the end) or taken off: 1 pinned now, 0 not pinned any more, -1 refused (OP1F_MANUALS_PINS already, all
// of packs that are there). A pin is never dropped because its pack is not found: only when a seventeenth is wanted does
// the oldest pin whose pack is not there (`ok` 0; `ok` none: all there) give its place, and only when `whole`, the
// list those looks came from read whole (a list read again names packs by their files for a while): else nothing
// changes and the answer is OP1F_MANUALS_LIST_READING.
static int pin_toggle(State* st, const char* name, i32 place, u8* ok, u32 whole) {
    i32 at = pin_of(st, name);
    if (at >= 0) { pin_out(st, ok, (u32)at); return 0; }
    if (!name || !name[0]) return -1;
    if (st->pins >= (u32)PINS_MOST) {
        if (!whole) return OP1F_MANUALS_LIST_READING;
        u32 gone = st->pins;
        if (ok) for (u32 i = 0; i < st->pins; ++i) if (!ok[i]) { gone = i; break; }
        if (gone == st->pins) return -1;
        pin_out(st, ok, gone);
    }
    copy_name(st->pin[st->pins].name, name);
    st->pin[st->pins].place = place;
    if (ok) ok[st->pins] = 1;
    ++st->pins;
    return 1;
}
// The pins whose packs are there.
static u32 pins_there(const State* st, const u8* ok) {
    u32 n = 0;
    for (u32 i = 0; i < st->pins; ++i) n += ok[i] ? 1u : 0u;
    return n;
}

// ---------------------------------------------------------------- pure: when the file is written

// The manual the reader shows, followed at each frame work: its place kept in `st` (the last read, its pin), the file
// written (1) when another manual becomes the last read, and when a manual is left (closed, another one opened, back to
// PACKS) with a new place since the last write, and when the unit's switch-off notice comes up (`ending`) with a place
// not yet written; never for scrolling alone. `name` 0 when no manual is shown.
struct Follow { char name[NAME_ROOM]; u32 moved, ending; };
static u32 follow(Follow* f, State* st, const char* name, i32 place, u32 ending) {
    u32 write = 0, began = ending && !f->ending ? 1u : 0u;
    f->ending = ending;
    if (f->name[0] && (!name || !same_name(f->name, name))) {        // the manual followed is left
        if (f->moved) write = 1;
        f->moved = 0;
        f->name[0] = 0;
    }
    if (!name) return write;
    if (!f->name[0]) copy_name(f->name, name);
    if (!st->has_last || !same_name(name, st->last.name)) {          // another manual becomes the last read
        copy_name(st->last.name, name);
        st->last.place = place;
        st->has_last = 1;
        write = 1;
    } else if (st->last.place != place) { st->last.place = place; f->moved = 1; }
    i32 at = pin_of(st, name);
    if (at >= 0 && st->pin[at].place != place) { st->pin[at].place = place; f->moved = 1; }
    if (began && f->moved) write = 1;                               // the notice just came up: the place kept now
    return write;
}

// A write that failed is tried again RETRY_MS later, RETRIES times at most; a new change begins anew. `failures` the
// writes failed since the change.
static int write_due(u32 dirty, u32 failures, u32 failed_at, u32 now) {
    if (!dirty || failures > (u32)RETRIES) return 0;
    return failures == 0 || now - failed_at >= (u32)RETRY_MS;
}

}  // namespace manuals

#ifndef OP1F_HOST
// ---------------------------------------------------------------- the unit

using namespace manuals;

extern "C" int op1f_folders_write_base(const char* path, const void* data, unsigned bytes) OP1F_NAMED("op1f_folders_write_base");

static const char LOG_FILE[] = "../src/main/op1f_manuals.cpp";
static const char PATH[] = "user/pf/.manuals";

static struct {
    volatile u32 setting;                       // the key thread reads it
    Detector d;                                 // the key thread's
    Keys keys;                                  // the key thread's counts: shortcuts asked, screen keys
    u32 fired_t;
    u32 read, dirty, written, failed, failures, failed_at;   // failures: the writes failed since the last change
    State st;
    u8 ok[PINS_MOST];                           // whether each pin's pack and notes file are there, at the last look
    Follow follow;                              // the manual the reader shows, followed for the file
} m;

// A pack's manual still there: its notes file, and its pack among the listed ones (when the list was read). Never in the
// disk mode (its callers look first).
static int manual_there(const char* name) {
    char path[OP1F_PACKS_PATH];
    static const char FOLDER[] = "user/pf/manuals/", TAIL[] = ".ofn";
    u32 n = 0, at = 0;
    while (name[n]) { if (name[n] == '/' || name[n] == '\\' || name[n] == '.') return 0; ++n; }
    if (!n || n + sizeof FOLDER + sizeof TAIL > sizeof path) return 0;
    for (u32 i = 0; FOLDER[i]; ++i) path[at++] = FOLDER[i];
    for (u32 i = 0; name[i]; ++i) path[at++] = name[i];
    for (u32 i = 0; TAIL[i]; ++i) path[at++] = TAIL[i];
    path[at] = 0;
    if (B85_FILE_SIZE(path) < 256) return 0;
    return op1f_packs_has(name) != 0;           // -1, not listed yet: taken as there
}
// Each pin's look: 1 there; in the disk mode nothing is asked of the disk and every pin is taken as there. Nothing is
// dropped by it: a pin whose pack is not found is passed over, and comes back with its pack.
static void check_pins() {
    u32 disk = B85_DISK_OPEN != 0 ? 1u : 0u;
    for (u32 i = 0; i < m.st.pins; ++i) m.ok[i] = disk ? (u8)1 : (u8)manual_there(m.st.pin[i].name);
}
static void changed() { m.dirty = 1; m.failures = 0; }

static void read_file() {
    static char text[FILE_MOST + 1];
    int size = B85_FILE_SIZE(PATH);
    state_empty(&m.st);
    if (size < 0) { op1f_log(3, LOG_FILE, 1, "manuals: no %s yet: the shortcut is SHIFT TWICE, no manual pinned", PATH); return; }
    int got = -1;
    if (size <= (int)FILE_MOST) {
        int fd = B85_FILE_OPEN(PATH, B85_READ_MODE);
        if (fd >= 0) { got = B85_FILE_READ(text, 1, size, fd); B85_FILE_CLOSE(fd); }
    }
    if (got != size || !parse_state(text, (u32)size, &m.st)) {
        state_empty(&m.st);
        op1f_log(2, LOG_FILE, 2, "manuals: %s is out of form (%d bytes, %d read): read as empty", PATH, size, got);
        return;
    }
    for (u32 i = 0; i < m.st.pins; ++i) op1f_reader_keep(m.st.pin[i].name, m.st.pin[i].place);
    if (m.st.has_last) op1f_reader_keep(m.st.last.name, m.st.last.place);
    op1f_log(3, LOG_FILE, 3, "manuals: %s read: the shortcut %u, %u manual(s) pinned, the last read '%s' at %d", PATH, m.st.key, m.st.pins,
             m.st.has_last ? m.st.last.name : "", m.st.has_last ? m.st.last.place : -1);
}

// The file written whole, every pin in it (one whose pack is not found too). op1f_folders_write_base writes it under a
// temporary name of the base's own and renames that over the file in one step (module/build_r2_folders.cpp): a cut
// during the write leaves the file as it was.
static void write_file() {
    static char text[FILE_MOST];
    u32 n = write_state(&m.st, 0, text, sizeof text);
    int answer = op1f_folders_write_base(PATH, text, n);
    if (answer == OP1F_NOT_NOW) return;                       // the disk mode: at a later frame
    if (answer != (int)n) {                                   // kept to write: tried again RETRY_MS later, RETRIES times at most
        ++m.failures;
        m.failed_at = op1f_ms();
        if (m.failed < 8u) { ++m.failed; op1f_log(1, LOG_FILE, 5, "manuals: %s could NOT be written (%d), failure %u of %u", PATH, answer, m.failures, (u32)RETRIES + 1u); }
        return;
    }
    m.dirty = 0;
    m.failures = 0;
    m.written = 1;
    m.follow.moved = 0;                                       // the place shown is in the file now
}

// ---------------------------------------------------------------- what the other units call

extern "C" int op1f_manuals_key(unsigned what, unsigned key, unsigned ms, unsigned top_up) {
    u32 blocked = top_up && !op1f_packs_is_open() && !op1f_reader_is_open() ? 1u : 0u;
    u32 r = detect(&m.d, m.setting, what, key, ms, blocked);
    key_seen(&m.keys, r, what, key);
    return (r & TAKE) ? 1 : 0;
}
extern "C" unsigned op1f_manuals_screen_keys() { return m.keys.screen; }
extern "C" unsigned op1f_manuals_setting() { return m.setting; }
extern "C" void op1f_manuals_setting_set(unsigned value) {
    if (value > (u32)SET_OFF || value == m.setting) return;
    m.setting = value;
    m.st.key = value;
    changed();
    op1f_log(3, LOG_FILE, 6, "manuals: the shortcut is now %s", value == 0 ? "SHIFT TWICE" : value == 1 ? "HELP + COM" : "OFF");
}
extern "C" int op1f_manuals_pinned(const char* name) { return pin_of(&m.st, name) >= 0 ? 1 : 0; }
// The pins whose packs are listed (no file work: PACKS asks it at each frame it paints).
extern "C" unsigned op1f_manuals_pins() {
    u8 listed[PINS_MOST];
    for (u32 i = 0; i < m.st.pins; ++i) listed[i] = op1f_packs_has(m.st.pin[i].name) != 0 ? (u8)1 : (u8)0;
    return pins_there(&m.st, listed);
}
extern "C" int op1f_manuals_pin(const char* name, int place) {
    check_pins();
    int was = pin_toggle(&m.st, name, place, m.ok, (u32)op1f_packs_list_whole());
    if (was >= 0) changed();
    op1f_log(3, LOG_FILE, 7, "manuals: '%s' %s, %u pinned", name ? name : "", was > 0 ? "pinned" : was == 0 ? "no longer pinned" :
             was == OP1F_MANUALS_LIST_READING ? "NOT pinned yet: the list is still read" : "NOT pinned: 16 already",
             m.st.pins);
    return was;
}
extern "C" int packs_pin(unsigned index) {
    const char* name = op1f_packs_name(index);
    if (!name || !op1f_packs_has_manual(index)) return -1;
    return op1f_manuals_pin(name, op1f_reader_kept(name));
}
extern "C" const char* op1f_manuals_pin_step(const char* from, int by, int* place, unsigned* rank, unsigned* there) {
    if (B85_DISK_OPEN != 0) return 0;                         // nothing asked of the disk in the disk mode
    check_pins();
    i32 at = pin_step(&m.st, m.ok, from, by);
    if (at < 0) return 0;
    *place = m.st.pin[at].place;
    *rank = pin_rank(&m.st, m.ok, (u32)at, there);
    return m.st.pin[at].name;
}

// ---------------------------------------------------------------- the frame work (the display thread)

static void shortcut() {
    if (op1f_reader_is_open()) { op1f_log(3, LOG_FILE, 8, "manuals: the shortcut closes the manual of '%s'", op1f_reader_name()); op1f_reader_close(); return; }
    if (op1f_packs_is_open()) { op1f_log(3, LOG_FILE, 8, "manuals: the shortcut closes %s", "PACKS"); op1f_packs_close(); return; }
    // nothing opens in the disk mode (no file is asked about then) nor while the door's page is asked for or up
    if (B85_DISK_OPEN != 0 || op1f_door_installing != 0) {
        op1f_log(3, LOG_FILE, 10, "manuals: the shortcut does nothing: %s", B85_DISK_OPEN != 0 ? "the disk mode is open" : "the door is busy");
        return;
    }
    if (m.st.has_last && manual_there(m.st.last.name)) {
        op1f_log(3, LOG_FILE, 9, "manuals: the shortcut opens the manual of '%s' at %d", m.st.last.name, m.st.last.place);
        op1f_reader_open(m.st.last.name, m.st.last.place);
        return;
    }
    op1f_log(3, LOG_FILE, 9, "manuals: the shortcut opens %s", "PACKS");
    op1f_packs_ask_open(0u);
}

// Once a frame, from op1f_packs_frame, before the reader's.
extern "C" void op1f_manuals_frame() {
    if (!m.read) {
        if (B85_DISK_OPEN != 0) return;
        read_file();
        m.setting = m.st.key;
        m.read = 1;
        m.fired_t = m.keys.fired;
        op1f_packs_count();                                   // the packs listed, for the pins and the last manual
        return;
    }
    if (m.keys.fired != m.fired_t) {
        u32 stands = (u32)shortcut_stands(&m.keys, m.fired_t);   // a screen key after it: the owner went to that screen
        m.fired_t = m.keys.fired;
        if (stands) shortcut();
    }
    const char* name = op1f_reader_is_open() ? op1f_reader_name() : 0;
    u32 ending = B85_POWER_POPUP != 0 ? 1u : 0u;              // the unit's switch-off notice: a place not yet kept is written
    if (follow(&m.follow, &m.st, name, name ? op1f_reader_place() : -1, ending)) changed();
    if (B85_DISK_OPEN == 0 && write_due(m.dirty, m.failures, m.failed_at, op1f_ms())) write_file();
}
#endif
