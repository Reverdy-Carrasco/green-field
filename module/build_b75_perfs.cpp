// Base 75: PERFS, what each pack costs, in the unit's own settings (shift + COM, T1). A unit of its own, new at base 75;
// base 77 (PERFS 2) gives it the views below, on the measuring unit's stack and events (module/build_b75_usage.h).
//
// The options unit (module/build_r8_options.cpp) adds a row "perfs" behind its own "packs" (op1f_perfs_row, a weak
// name there). Its right pane is the unit's own category screen with a summary in its name and value lines (SOUND,
// PEAK, FREE, OFF), or NOTHING MEASURED YET before the first period. The ochre knob's click there opens the page: the
// base's top page (module/build_r6d_cards.cpp, op1f_top_open) with the picture perfs.svg, whose white text places
// take the unit's own font; this unit paints the rest (bars, small words, the chosen band) on the frame and recolours
// each text place's pixels to its colour (op1f_perfs_frame, called by op1f_on_frame of module/build_r2_measure.cpp).
//
// Base 77, the views, which the ochre turn steps through:
//   WHAT HAPPENED (only while an event exists): the newest switch-off (or ask refused at the start) in red, how long
//     ago, the part and where, why in plain words; for a sound reason the moment's block as one bar with the guard's
//     line and its rows (the switched part red, with what it was before); for memory what it asked, what was free and
//     who held the most; below, the older events, a line each. Base 85: an event of a part switched off whose pack
//     has nothing off any more that could come back says BACK ON in grey beside its time (the newest, right of its time,
//     which is when it went off: "58 SEC AGO  BACK ON"; an older one, at its line's right end), so that the history does not look current.
//   YOUR SOUND: the stack of the sound in play, the whole block as one bar of the rows' segments (the unit's parts
//     grey, the packs' blue, a part that is off red), the guard's line and FREE; then a row a part, largest first.
//   PACKS BY SOUND, BY SCREEN, BY MEMORY: two totals (SOUND: the unit's own share and the packs', a tick at the peak;
//     MEMORY: held and free), a header, a row a pack (by the view's column, largest first by the figure shown; a pack
//     that is off first), at most ROWS rows: past them the smallest fold into one row "N MORE", which a blue click
//     unfolds.
// One pack's page: its figures, its history and its parts in the sound in play.
// It opens on WHAT HAPPENED when there are more events than it last showed, else on YOUR SOUND; always on PEAK.
// The knobs: blue turn a row (one pack's page: the next pack), blue click opens a pack's page from a pack's row (the
// fold: unfolds); ochre turn the view, ochre click back from one pack's page; grey turn the figures NOW or PEAK for
// that visit; red click new peaks (op1f_usage_new_peaks). Base 85: when the line chosen belongs to a pack with a part
// the base switched off (for the sound budget or for one call over a limit: op1f_lost_can_back), the red hint reads
// BACK ON instead of NEW PEAKS, and the red click gives every such part of that pack another go (the five units' calls
// of module/build_b85_back.h), then new peaks. The line chosen: WHAT HAPPENED, the line's pack; YOUR SOUND, the chosen
// row's pack (not the unit's own); a pack list, the chosen pack's row (not the fold's); one pack's page, that pack.
// T1: one pack's page back to its view, a view back to the settings. A screen key (tempo, synth, drum, tape, mixer, the
// sequencer, COM, with or without shift) closes the page and opens that screen.
//
// The measuring unit's stack and events (op1f_usage_stack, op1f_usage_events, op1f_usage_event) are taken weakly: a
// base without them shows NOTHING MEASURED YET in YOUR SOUND and no WHAT HAPPENED.
//
// The key thread only counts; the display thread does the rest. No division but by powers of two, no runtime.
// Compiled for the PC with OP1F_HOST defined by tools/tests/host/perfs_test.cpp, for the pure parts.

#include "build_r6e_card.h"
#include "build_b70_lost.h"
#include "build_b75_usage.h"
#include "build_b85_back.h"                              // Base 85: the parts back, PERFS's red press

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

enum { ROWS = 8, SORT_SOUND = 0, SORT_SCREEN = 1, SORT_MEMORY = 2, SORTS = 3, MOST = 128, WORD = 96, NO_PACK = 0xff };

// ---------------------------------------------------------------- pure: figures in words

static char* put_s(char* at, const char* s) { while (*s) *at++ = *s++; *at = 0; return at; }
// At most n characters of s (a field that need not end in a zero).
static char* put_n(char* at, const char* s, u32 n) { for (u32 i = 0; i < n && s[i]; ++i) *at++ = s[i]; *at = 0; return at; }
static u32 tenth_of(u32 x) { return (x * 0xcccdu) >> 19; }          // x / 10, exact for x below 81920
static u32 tenth_any(u32 x) { u32 q = 0; while (x >= 81920u) { x -= 81920u; q += 8192u; } return q + tenth_of(x); }
// a / d by shift and subtraction (d below 2^31), for the few divisions that are not by ten.
static u32 udiv(u32 a, u32 d) {
    if (!d) return 0;
    u32 q = 0, r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((a >> i) & 1u);
        if (r >= d) { r -= d; q |= 1u << i; }
    }
    return q;
}
static char* put_u(char* at, u32 v) {
    char digits[12];
    u32 n = 0;
    do {
        u32 q = tenth_any(v);
        digits[n++] = (char)('0' + (v - q * 10u));
        v = q;
    } while (v && n < 11u);
    while (n) *at++ = digits[--n];
    *at = 0;
    return at;
}
// Per mille as a whole percent, rounded: 214 -> "21%".
static char* percent_text(char* at, u32 per_mille) { at = put_u(at, tenth_any(per_mille + 5u)); *at++ = '%'; *at = 0; return at; }
// Bytes, in small letters for the unit's own font: below a megabyte (as KB rounds it) in KB ("412 kb"); else MB with one
// decimal ("2.3 mb"), from 100 MB whole.
static char* bytes_text(char* at, u32 bytes) {
    u32 kb = (bytes + 512u) >> 10;
    if (kb < 1000u) { at = put_u(at, kb); return put_s(at, " kb"); }
    u32 tenths = (((bytes >> 10) * 10u) + 512u) >> 10;
    if (tenths >= 1000u) { at = put_u(at, tenth_any(tenths + 5u)); return put_s(at, " mb"); }
    u32 whole = tenth_of(tenths);
    at = put_u(at, whole);
    *at++ = '.';
    *at++ = (char)('0' + (tenths - whole * 10u));
    return put_s(at, " mb");
}
// Base 77: why, in plain words, on every view of the page (the red box keeps base 70's words).
static const char* const WHY[OP1F_LOST_SLOW_PICK + 1] = { "", "THE SOUND RAN OUT OF TIME", "TOO MANY SOUND PACKS", "NO MEMORY LEFT",
                                                         "ITS FILE IS NOT IN ORDER", "ONE CALL TOOK TOO LONG", "NO MEMORY LEFT",
                                                         "ONE CALL TOOK TOO LONG" };
static const char* why_text(u32 reason) { return reason <= (u32)OP1F_LOST_SLOW_PICK ? WHY[reason] : ""; }
static char* off_text(char* at, u32 off) {
    at = put_s(at, "OFF: ");
    return put_s(at, off ? why_text(off) : "");
}
// An ask refused at the start (LEFT OUT), not a part switched off while it played (SWITCHED OFF).
static u32 left_out(u32 reason) {
    return reason == (u32)OP1F_LOST_TOO_MANY || reason == (u32)OP1F_LOST_MEMORY || reason == (u32)OP1F_LOST_FORM
        || reason == (u32)OP1F_LOST_ITS_MEMORY;
}
// A reason of the sound's time (the moment's bar and its shares), or of memory (what it asked, who held it).
static u32 sound_reason(u32 reason) { return reason == (u32)OP1F_LOST_BUDGET || reason == (u32)OP1F_LOST_SLOW || reason == (u32)OP1F_LOST_SLOW_PICK; }
static u32 memory_reason(u32 reason, u32 asked) { return reason == (u32)OP1F_LOST_MEMORY && asked != 0; }   // base 77: with what it asked
static const char* const SORT_NAME[SORTS] = { "SOUND", "SCREEN", "MEMORY" };
// "2 OF 16 IN SOUND"
static char* rank_text(char* at, u32 rank, u32 of, u32 sort) {
    at = put_u(at, rank);
    at = put_s(at, " OF ");
    at = put_u(at, of);
    at = put_s(at, " IN ");
    return put_s(at, SORT_NAME[sort < (u32)SORTS ? sort : 0u]);
}
// A card's name for the unit's own font, at most 15 letters: written in small letters; an underscore a space.
static char* name_text(char* at, const char* name) {
    for (u32 i = 0; i < 15u && name[i]; ++i) { char c = name[i]; *at++ = c >= 'A' && c <= 'Z' ? (char)(c + 32) : c == '_' ? ' ' : c; }
    *at = 0;
    return at;
}
// Words for the base's 5x7 font, in capitals; for the unit's own font, in small letters.
static void upper(char* t) { for (; *t; ++t) if (*t >= 'a' && *t <= 'z') *t = (char)(*t - 32); }
static void lower(char* t) { for (; *t; ++t) if (*t >= 'A' && *t <= 'Z') *t = (char)(*t + 32); }
// The sound in play: "SYNTH 2", "DRUM".
static char* live_text(char* at, u32 live) {
    if (live >= 8u) return put_s(at, "DRUM");
    at = put_s(at, "SYNTH ");
    return put_u(at, live + 1u);
}
// How long ago: "JUST NOW" under 5 seconds, "25 SEC AGO" under a minute, else "3 MIN AGO".
static char* ago_text(char* at, u32 seconds) {
    if (seconds < 5u) return put_s(at, "JUST NOW");
    if (seconds < 60u) { at = put_u(at, seconds); return put_s(at, " SEC AGO"); }
    at = put_u(at, udiv(seconds, 60u));
    return put_s(at, " MIN AGO");
}
// "fx train switched off", "fx train left out": for the unit's own font.
static char* headline_text(char* at, const char* name, u32 reason) {
    at = name_text(at, name);
    return put_s(at, left_out(reason) ? " left out" : " switched off");
}
// The part and where: "ITS EFFECT ON SYNTH 2". Base 77: a part run in another pack's rack (`host` its name, else 0),
// "ITS EFFECT IN FX TRAIN, SYNTH 2", or the words without the rack when those are longer than a line of the page holds.
enum { SAID_MOST = 31 };                                // the characters a place of the page takes (SAID below)
static const char* const KIND[7] = { "A PART", "ITS STAGE", "ITS EFFECT", "ITS ENGINE", "ITS DRUM ENGINE", "ITS LFO WAVE", "ITS MEMORY ASK" };
static char* part_text(char* at, u32 kind, const char* where, const char* host) {
    char* from = at;
    at = put_s(at, KIND[kind < 7u ? kind : 0u]);
    if (host) {
        char* a = put_s(at, " IN ");
        char* name = a;
        a = name_text(a, host);
        upper(name);
        if (where[0]) { a = put_s(a, ", "); a = put_n(a, where, 12u); }
        if (a - from <= (int)SAID_MOST) return a;
        *at = 0;                                        // too long: the words without the rack
    }
    if (where[0]) { at = put_s(at, " ON "); at = put_n(at, where, 12u); }
    return at;
}
// An older event's line: "FX TRAIN SWITCHED OFF, 12 MIN AGO: ONE CALL TOOK TOO LONG".
static char* older_text(char* at, const char* name, u32 reason, u32 age) {
    char* from = at;
    at = headline_text(at, name, reason);
    at = put_s(at, ", ");
    at = ago_text(at, age);
    const char* why = why_text(reason);
    if (why[0]) { at = put_s(at, ": "); at = put_s(at, why); }
    upper(from);
    return at;
}

// ---------------------------------------------------------------- pure: the views

enum { V_HAPPENED = 0, V_SOUND = 1, V_BY_SOUND = 2, V_BY_SCREEN = 3, V_BY_MEMORY = 4, VIEWS = 5 };
static const char* const VIEW_NAME[VIEWS] = { "HAPPENED", "YOUR SOUND", "BY SOUND", "BY SCREEN", "BY MEMORY" };
// The view the page opens on: WHAT HAPPENED when there are more events than it last showed, else YOUR SOUND.
static u32 opening_view(u32 events, u32 shown) { return events > shown ? (u32)V_HAPPENED : (u32)V_SOUND; }
// The ochre turn's next view, held at both ends; WHAT HAPPENED only while an event exists.
static u32 view_step(u32 view, int by, u32 events) {
    int least = events ? (int)V_HAPPENED : (int)V_SOUND, v = (int)view + by;
    if (v < least) v = least;
    if (v > (int)V_BY_MEMORY) v = (int)V_BY_MEMORY;
    return (u32)v;
}
// The column a pack list sorts by: its view's; SOUND for a pack's page opened from another view.
static u32 sort_of(u32 view) { return view >= (u32)V_BY_SOUND && view <= (u32)V_BY_MEMORY ? view - (u32)V_BY_SOUND : (u32)SORT_SOUND; }

// The value a pack's row sorts by: the figure it shows (NOW or PEAK), or its bytes.
static u32 key_of(const Op1fUsage* u, u32 sort, u32 peak) {
    if (sort == (u32)SORT_SCREEN) return peak ? u->screen_peak : u->screen_now;
    if (sort == (u32)SORT_MEMORY) return u->itself + u->working;
    return peak ? u->sound_peak : u->sound_now;
}
// The order: packs that are off first (in slot order), then by the key, largest first; equal keys in slot order.
static u32 sort_rows(const Op1fUsage* const* rec, u32 n, u32 sort, u32 peak, u8* order) {
    u32 m = 0;
    for (u32 i = 0; i < n; ++i) {
        if (!rec[i]) continue;
        u32 k = key_of(rec[i], sort, peak), off = rec[i]->off != 0;
        u32 j = m;
        while (j > 0) {
            const Op1fUsage* p = rec[order[j - 1]];
            u32 poff = p->off != 0;
            if (poff > off || (poff == off && (off || key_of(p, sort, peak) >= k))) break;
            order[j] = order[j - 1];
            --j;
        }
        order[j] = (u8)i;
        ++m;
    }
    return m;
}
// Where `slot` stands in an order of m, or m.
static u32 index_in(const u8* order, u32 m, u32 slot) {
    for (u32 i = 0; i < m; ++i) if (order[i] == slot) return i;
    return m;
}
// The pack `by` rows from `slot` in the order, held at both ends; the first when `slot` is not in it.
static u32 next_slot(const u8* order, u32 m, u32 slot, int by) {
    if (!m) return slot;
    u32 i = index_in(order, m, slot);
    if (i >= m) return order[0];
    int j = (int)i + by;
    if (j < 0) j = 0;
    if (j >= (int)m) j = (int)m - 1;
    return order[j];
}
// The stack's rows by the figure shown, largest first; equal figures in the stack's order.
static u32 figure_of(const Op1fStackRow* r, u32 peak) { return peak ? r->peak : r->now; }
// Base 77. The sound a figure belongs to: at PEAK the sound in play at the heaviest moment, else the sound in play now.
static u32 shown_live(const Op1fStack* st, u32 peak) { return peak ? st->peak_live : st->live; }
// A row's name as shown: the unit's engine row at PEAK named by the moment's sound (the rows' names are NOW's).
static const char* stack_row_name(const Op1fStack* st, const Op1fStackRow* r, u32 peak) {
    static const char ENGINE[] = "ENGINE";
    u32 k = 0;
    while (k < 7u && r->where[k] == ENGINE[k] && ENGINE[k]) ++k;
    if (!peak || !r->unit || k != 6u || r->where[6] != 0) return r->name;
    return st->peak_live >= 8u ? "DRUM" : "SYNTH";
}
static u32 sort_stack(const Op1fStack* st, u32 peak, u8* order) {
    u32 n = st ? (st->count < (u32)OP1F_STACK_ROWS ? st->count : (u32)OP1F_STACK_ROWS) : 0u;
    for (u32 i = 0; i < n; ++i) {
        u32 k = figure_of(&st->row[i], peak), j = i;
        while (j > 0 && figure_of(&st->row[order[j - 1]], peak) < k) { order[j] = order[j - 1]; --j; }
        order[j] = (u8)i;
    }
    return n;
}
// The moment's rows in use.
static u32 moment_rows(const Op1fUsageEvent* e) { return e->count < (u32)OP1F_MOMENT_ROWS ? e->count : (u32)OP1F_MOMENT_ROWS; }
// The row of the moment that is the part switched off: its pack's row with the share it had in the moment, else its
// pack's first row; moment_rows when none is.
static u32 switched_row(const Op1fUsageEvent* e) {
    u32 n = moment_rows(e), any = n;
    for (u32 i = 0; i < n; ++i) {
        const Op1fMomentRow* r = &e->row[i];
        if (r->unit || r->pack != e->pack) continue;
        if (r->share == e->to) return i;
        if (any == n) any = i;
    }
    return any;
}
// Base 77: WAS on the switched row, its pack's share before the moment. The row's share is the whole pack's in the moment
// (all its parts that ran there: two effects of one pack, say), while `from` and `to` are the switched part's own level
// before and in it; so the pack before is its share less what that part grew by, share - (to - from), at least 0 (the
// pack's other parts taken as they ran in the moment).
static u32 was_share(const Op1fUsageEvent* e, u32 share) {
    if (e->to < e->from) return share + (e->from - e->to);
    u32 grew = e->to - e->from;
    return share > grew ? share - grew : 0u;
}
// WHAT HAPPENED's lines, which the blue knob chooses: 0 the newest event, then its moment's rows, then the older events
// (`ev` newest first, `n` of them). The pack a line names (NO_PACK for one of the unit's own rows or past the lines).
static u32 happened_lines(const Op1fUsageEvent* const* ev, u32 n) { return n ? 1u + moment_rows(ev[0]) + (n - 1u) : 0u; }
static u32 happened_pack(const Op1fUsageEvent* const* ev, u32 n, u32 line) {
    if (!n || line >= happened_lines(ev, n)) return (u32)NO_PACK;
    if (line == 0) return ev[0]->pack;
    u32 rows = moment_rows(ev[0]);
    if (line <= rows) { const Op1fMomentRow* r = &ev[0]->row[line - 1u]; return r->unit ? (u32)NO_PACK : r->pack; }
    return ev[line - rows]->pack;
}

// How many packs show a row each: all when they fit or when unfolded, else ROWS - 1 and the fold's row.
static u32 rows_shown(u32 n, u32 unfolded) { return n <= (u32)ROWS || unfolded ? n : (u32)ROWS - 1u; }
struct Fold { u32 count, sound, screen, bytes; };
static Fold fold_of(const Op1fUsage* const* rec, const u8* order, u32 n, u32 from, u32 peak) {
    Fold f = { 0, 0, 0, 0 };
    for (u32 i = from; i < n; ++i) {
        const Op1fUsage* u = rec[order[i]];
        ++f.count;
        if (peak) {                                                                 // peaks of different moments do not add up:
            if (u->sound_peak > f.sound) f.sound = u->sound_peak;                   // the highest of them
            if (u->screen_peak > f.screen) f.screen = u->screen_peak;
        } else {
            f.sound += u->sound_now;                                                // averages over the same period do
            f.screen += u->screen_now;
        }
        f.bytes += u->itself + u->working;
    }
    return f;
}
// a * wide / whole, by subtraction (wide at most 512).
static u32 share(u32 a, u32 whole, u32 wide) {
    while (whole > 0xffffu) { whole >>= 1; a >>= 1; }
    if (whole == 0) return 0;
    if (a >= whole) return wide;
    u32 x = a * wide, q = 0;
    while (x >= whole) { x -= whole; ++q; }
    return q;
}

// The keys while the page is up (the key thread): counts only. A knob's click is counted once, by its own key (54 to
// 57, at its release): the press that comes before it (61 to 64) is not counted.
enum { KNOB_BLUE = 0, KNOB_OCHRE = 1, KNOB_GREY = 2, KNOB_RED = 3, KEY_T1 = 6, CLICK0 = 54, STEP_SHIFT = 12 };
struct Counts { volatile u32 blue, ochre, grey, blue_click, ochre_click, red_click, t1; };
static void count_key(Counts* k, u32 what, u32 key, int turn) {
    if (what == (u32)OP1F_TURN) {
        if (key == (u32)KNOB_BLUE) k->blue = k->blue + (u32)turn;
        else if (key == (u32)KNOB_OCHRE) k->ochre = k->ochre + (u32)turn;
        else if (key == (u32)KNOB_GREY) k->grey = k->grey + (u32)turn;
    } else if (what == (u32)OP1F_DOWN || what == (u32)OP1F_DOWN_SHIFT) {
        if (key == (u32)KEY_T1) k->t1 = k->t1 + 1u;
        else if (key == (u32)(CLICK0 + KNOB_BLUE)) k->blue_click = k->blue_click + 1u;
        else if (key == (u32)(CLICK0 + KNOB_OCHRE)) k->ochre_click = k->ochre_click + 1u;
        else if (key == (u32)(CLICK0 + KNOB_RED)) k->red_click = k->red_click + 1u;
    }
}
// Where a key goes while the page is up. The unit's screen keys, tempo 1, synth 2, drum 3, tape 4, mixer 5, the
// sequencer 21 and COM 44, pressed with or without shift, close the page and go on to the unit, which shows that
// screen, as it would from the settings the page opened from (KEY_CLOSES). Shift 38 goes on to the unit and the page
// stays (KEY_PASSES): the unit keeps its own word of shift held from that key, so that shift + tape opens the tape
// list and not the tape. Everything else is the page's (KEY_TAKEN).
enum { KEY_TAKEN = 0, KEY_CLOSES = 1, KEY_PASSES = 2, KEY_SHIFT = 38 };
static int key_route(u32 what, u32 key) {
    if (what != (u32)OP1F_DOWN && what != (u32)OP1F_DOWN_SHIFT) return KEY_TAKEN;
    if ((key >= 1u && key <= 5u) || key == 21u || key == 44u) return KEY_CLOSES;
    return key == (u32)KEY_SHIFT ? KEY_PASSES : KEY_TAKEN;
}
// Whole steps of a knob's count since the last call, 4096 a step (four clicks, as the unit's own lists), rounded toward
// zero either way: the rest waits for the next turn, so one click each way comes back to where it was.
static int steps(int* raw, u32 counted, u32* taken) {
    *raw += (int)(counted - *taken);
    *taken = counted;
    int st = *raw >= 0 ? *raw >> STEP_SHIFT : -((-*raw) >> STEP_SHIFT);
    *raw -= st * (1 << STEP_SHIFT);
    return st;
}
// The row a pack list opens on: the first pack that runs (packs that are off lead the list), else the first.
static u32 first_running(const Op1fUsage* const* rec, const u8* order, u32 m) {
    for (u32 i = 0; i < m; ++i) if (!rec[order[i]]->off) return i;
    return 0;
}

// Base 85: the red knob. The pack of the line chosen, NO_PACK for none: YOUR SOUND's chosen row of a pack (none for one
// of the unit's own rows; `n` the rows, `sorder` their order); a pack list's chosen row of a pack (none for the fold's
// row; `shown` the rows of a pack). WHAT HAPPENED's is happened_pack; one pack's page's, that pack.
static u32 sound_pack(const Op1fStack* st, const u8* sorder, u32 n, u32 chosen) {
    if (!st || chosen >= n) return (u32)NO_PACK;
    const Op1fStackRow* r = &st->row[sorder[chosen]];
    return r->unit ? (u32)NO_PACK : (u32)r->pack;
}
static u32 list_pack(const u8* order, u32 shown, u32 chosen) { return chosen < shown ? (u32)order[chosen] : (u32)NO_PACK; }
// Whether the red knob brings that pack's parts back: it has a part the base switched off that can come back (for the
// sound budget or one call over a limit; module/build_b70_lost.cpp). The red hint's words for it.
static u32 red_back(u32 slot) { return slot < (u32)NO_PACK && op1f_lost_can_back(slot) ? 1u : 0u; }
static const char* red_words(u32 slot) { return red_back(slot) ? "PRESS: BACK ON" : "PRESS: NEW PEAKS"; }
// The red press, on the display thread: every part of that pack the base switched off given another go by its unit (the
// five calls of module/build_b85_back.h, each telling the red box for each part back), then the peaks begun anew. How
// many parts came back: 0 when none was off any more (only new peaks), or on a line of no such pack.
static u32 red_press(u32 slot) {
    u32 back = 0;
    if (red_back(slot)) {
        back += op1f_stages_back(slot);
        back += op1f_effects_back(slot);
        back += op1f_engines_back(slot);
        back += op1f_drums_back(slot);
        back += op1f_lfos_back(slot);
    }
    op1f_usage_new_peaks();
    return back;
}
// WHAT HAPPENED: an event of a part switched off whose pack has nothing off any more that could come back, BACK ON. An
// ask left out at the start never comes back without a start: none.
static u32 event_back(const Op1fUsageEvent* e) {
    return !left_out(e->reason) && e->pack < (u32)NO_PACK && !op1f_lost_can_back(e->pack) ? 1u : 0u;
}

#ifndef OP1F_HOST
// ---------------------------------------------------------------- the unit

extern "C" int op1f_paint_text_base(void* canvas, int x, int y, const char* text, unsigned colour, int scale) OP1F_NAMED("op1f_paint_text_base");
extern "C" void* op1f_base_picture(const char* name) OP1F_NAMED("op1f_base_picture");
extern "C" int op1f_text_base_set(void* document, const char* part, const char* text, int width, unsigned align) OP1F_NAMED("op1f_text_base_set");
extern "C" void op1f_top_open(void* document, int (*keys)(const Op1fInput* e)) OP1F_NAMED("op1f_top_open");
// The cards unit's (module/build_r6d_cards.cpp, base 75): whether the base's top page is this document (0: another's or
// none; 1: asked for or up; 2: up, and drawn in this frame's picture and the one before, with no power popup), and its
// close only while it is this document.
extern "C" unsigned op1f_top_is(void* document) OP1F_NAMED("op1f_top_is");
extern "C" void op1f_top_close_of(void* document) OP1F_NAMED("op1f_top_close_of");
extern "C" int op1f_cards_in_use(unsigned slot) OP1F_NAMED("op1f_cards_in_use");
// Base 77: the measuring unit's stack and events (module/build_b75_usage.h), weak: 0 in a base without them.
extern "C" const Op1fStack* op1f_usage_stack() OP1F_NAMED("op1f_usage_stack") __attribute__((weak));
extern "C" unsigned op1f_usage_events() OP1F_NAMED("op1f_usage_events") __attribute__((weak));
extern "C" const Op1fUsageEvent* op1f_usage_event(unsigned back) OP1F_NAMED("op1f_usage_event") __attribute__((weak));

typedef void* (*NewFn)(u32 bytes);
typedef void (*ScreenMakeFn)(void* screen, const char* name);
typedef void (*ScreenDrawFn)(void* screen, void* context);
typedef void (*LineFn)(void* screen, u32 line, const char* text);
#define STOCK_NEW ((NewFn)0x8d4e63bcu)                       // the allocator
#define STOCK_SCREEN_MAKE ((ScreenMakeFn)0x8fc64c68u)        // the category screen's maker
#define STOCK_SCREEN_DRAW ((ScreenDrawFn)0x8fc64de0u)        // its draw
#define STOCK_LINE_NAME ((LineFn)0x8fc64c2cu)                // a line's name into the shared seven
#define STOCK_LINE_VALUE ((LineFn)0x8fc64c08u)               // a line's value
#define SETTINGS_CHOSEN 0x84c9b928u                          // the settings' chosen row, an index into their list
#define SETTINGS_LIST 0x84c9b97cu                            // that list: +4 first, +8 end
#define RD32(a) (*(volatile u32*)(a))
#define WR32(a, v) (*(volatile u32*)(a) = (u32)(v))
#define BARRIER() asm volatile("" : : : "memory")
static const char LOG_FILE[] = "../src/main/op1f_perfs.cpp";         // a source path: the logger prints a name of another form empty
enum { SCREEN_LINE = 0x08, SCREEN_COUNT = 0x0c, SCREEN_BYTES = 0x2c, NAME_WIDE = 104, TITLE_WIDE = 300, LINE_WIDE = 460, WIDE = 480,
       TALL = 224, LAST_X = WIDE - 1, ROW_TOP = 57, ROW_STEP = 19, SAID = SAID_MOST + 1 };

#define C(r, g, b) ((u16)OP1F_COLOUR(r, g, b))
static const u16 BLUE = C(0x3c, 0x60, 0x87), BLUE_L = C(0x4c, 0x7d, 0xa8), BLUE_D = C(0x2b, 0x42, 0x61);
static const u16 OCHRE = C(0x8a, 0x65, 0x3c), OCHRE_L = C(0xad, 0x89, 0x59), OCHRE_D = C(0x5e, 0x55, 0x4b);
static const u16 GREY = C(0xa2, 0xa4, 0xa6), GREY_L = C(0xcd, 0xd0, 0xc2), GREY_D = C(0x5b, 0x66, 0x70);
static const u16 RED = C(0xe5, 0x28, 0x17), RED_L = C(0xff, 0x37, 0x10), WHITE = C(0xff, 0xff, 0xff), BAND = C(0x26, 0x2c, 0x31), BLACK = 0;

enum { P_SL = 0, P_ML = 1, P_SV = 2, P_MV = 3, P_ROW = 4, P_T = 36, P_PSL = 37, P_PSN = 38, P_PSP = 39, P_PCL = 40, P_PCN = 41,
       P_PCP = 42, P_PML = 43, P_PMV = 44, P_WP = 45, P_WW = 46, PLACES = 47 };
// The places of the picture (pictures/base/perfs.svg.make), in the order above.
static const char* const PLACE[PLACES] = {
    "pf_sl", "pf_ml", "pf_sv", "pf_mv",
    "pf_n0", "pf_s0", "pf_c0", "pf_m0", "pf_n1", "pf_s1", "pf_c1", "pf_m1", "pf_n2", "pf_s2", "pf_c2", "pf_m2",
    "pf_n3", "pf_s3", "pf_c3", "pf_m3", "pf_n4", "pf_s4", "pf_c4", "pf_m4", "pf_n5", "pf_s5", "pf_c5", "pf_m5",
    "pf_n6", "pf_s6", "pf_c6", "pf_m6", "pf_n7", "pf_s7", "pf_c7", "pf_m7",
    "pp_t", "pp_sl", "pp_sn", "pp_sp", "pp_cl", "pp_cn", "pp_cp", "pp_ml", "pp_mv",
    "pw_p", "pw_w" };

static struct {
    volatile u32 open_asked;
    Counts k;                                            // the key thread's counts
    u32 blue_t, ochre_t, grey_t, blue_click_t, ochre_click_t, red_click_t, t1_t;          // taken
    int blue_raw, ochre_raw, grey_raw;
    u32 open, view, sort, peak, chosen, first, unfolded;
    u32 pack_open, pack_slot, pack_sort;                 // one pack's page: up, its card slot, the order it steps in
    u32 shown_events;                                    // the events WHAT HAPPENED last showed
    void* document;
    void* screen;
    char said[PLACES][SAID];                             // the text last set in each place
} s;

static void say(u32 place, const char* text) {
    char* was = s.said[place];
    u32 i = 0;
    while (text[i] && was[i] == text[i]) ++i;
    if (text[i] == 0 && was[i] == 0) return;
    u32 n = 0;
    while (text[n] && n < (u32)SAID - 1u) { was[n] = text[n]; ++n; }
    was[n] = 0;
    u32 row = place >= (u32)P_ROW && place < (u32)P_T, right = row && ((place - (u32)P_ROW) & 3u) != 0;
    int width = row && !right ? (int)NAME_WIDE : place == (u32)P_T ? (int)TITLE_WIDE : place >= (u32)P_WP ? (int)LINE_WIDE : 0;
    op1f_text_base_set(s.document, PLACE[place], was, width, right ? (u32)OP1F_RIGHT : (u32)OP1F_LEFT);   // a longer one shortened with a mark
}
// Every place from `from` up to `to` emptied.
static void say_none(u32 from, u32 to) { for (u32 i = from; i < to; ++i) say(i, ""); }

// ---------------------------------------------------------------- painting (the canvas: 480 columns of 256 pixels)

static void fill(u16* fb, int x, int y, int w, int h, u16 colour) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > WIDE) w = WIDE - x;
    if (y + h > TALL) h = TALL - y;
    for (int cx = x; cx < x + w; ++cx) {
        u16* at = fb + (((u32)(LAST_X - cx)) << 8) + (u32)y;
        for (int j = 0; j < h; ++j) at[j] = colour;
    }
}
// The picture's white text on black, in a rectangle, made `colour` on `ground`: each pixel's green is its cover.
static void recolour(u16* fb, int x, int y, int w, int h, u16 colour, u16 ground) {
    if (x < 0) { w += x; x = 0; }
    if (x + w > WIDE) w = WIDE - x;
    if (y + h > TALL) h = TALL - y;
    int cr = colour >> 11, cg = (colour >> 5) & 63, cb = colour & 31, gr = ground >> 11, gg = (ground >> 5) & 63, gb = ground & 31;
    for (int cx = x; cx < x + w; ++cx) {
        u16* at = fb + (((u32)(LAST_X - cx)) << 8) + (u32)y;
        for (int j = 0; j < h; ++j) {
            int c = (at[j] >> 5) & 63;
            c += c >> 5;                                 // 0 to 64: a whole cover is the colour itself
            int r = gr + (((cr - gr) * c) >> 6), g = gg + (((cg - gg) * c) >> 6), b = gb + (((cb - gb) * c) >> 6);
            at[j] = (u16)((r << 11) | (g << 5) | b);
        }
    }
}
static int text(u16* fb, int x, int y, const char* t, u16 colour) { return op1f_paint_text_base(fb, x, y, t, colour, 1); }
static void text_right(u16* fb, int right, int y, const char* t, u16 colour) {
    int n = 0;
    while (t[n]) ++n;
    text(fb, right - n * 6 + 1, y, t, colour);
}
static void dot(u16* fb, int x, int y, u16 colour) { fill(fb, x + 1, y, 3, 5, colour); fill(fb, x, y + 1, 5, 3, colour); }
static void arrow(u16* fb, int x, int y, u16 c) { fill(fb, x, y, 5, 1, c); fill(fb, x + 1, y + 1, 3, 1, c); fill(fb, x + 2, y + 2, 1, 1, c); }
// A bar `wide` pixels long for `full` per mille: now filled, up to the peak paler, a tick at the peak.
static void bar(u16* fb, int x, int y, int wide, int h, u32 now, u32 peak, u32 full, u16 dark, u16 colour, u16 light) {
    u32 n = share(now, full, (u32)wide), p = share(peak, full, (u32)wide);
    if (p > n) fill(fb, x + (int)n, y, (int)(p - n), h, dark);
    fill(fb, x, y, (int)n, h, colour);
    if (p) fill(fb, x + (int)p - 1, y - 1, 2, h + 2, light);
}
// Base 85: `slot` the pack of the line chosen (NO_PACK for none), for the red hint.
static void legend(u16* fb, const char* blue, const char* ochre, const char* ochre2, u32 slot) {
    fill(fb, 0, 209, WIDE, 1, GREY_D);
    dot(fb, 4, 214, BLUE); text(fb, 12, 213, blue, BLUE_L);
    dot(fb, 124, 214, OCHRE); int w = op1f_paint_text_base(fb, 132, 213, ochre, OCHRE_L, 1); text(fb, 132 + w + 1, 213, ochre2, OCHRE_L);
    dot(fb, 248, 214, GREY); text(fb, 256, 213, s.peak ? "SHOW: PEAK" : "SHOW: NOW", GREY_L);
    dot(fb, 360, 214, RED); text(fb, 368, 213, red_words(slot), RED);
}
static void view_legend(u16* fb, const char* blue, u32 slot) { legend(fb, blue, "VIEW: ", VIEW_NAME[s.view < (u32)VIEWS ? s.view : 0u], slot); }

// One block as a bar: a frame, the parts' segments in order (each `segment` per mille of a whole block, clamped at the
// bar's end, a black gap behind each that is wide enough), the guard's line marked white. `colour` gives a segment's.
enum { BLOCK_X = 8, BLOCK_WIDE = 380, BLOCK_H = 10, WHOLE = 1000 };
static void block_frame(u16* fb, int y) {
    fill(fb, BLOCK_X - 1, y - 1, BLOCK_WIDE + 2, BLOCK_H + 2, GREY_D);
    fill(fb, BLOCK_X, y, BLOCK_WIDE, BLOCK_H, BLACK);
}
static u32 block_segment(u16* fb, int y, u32 before, u32 part, u16 colour) {
    u32 a = before > (u32)WHOLE ? (u32)WHOLE : before, b = before + part > (u32)WHOLE ? (u32)WHOLE : before + part;
    u32 x0 = share(a, WHOLE, BLOCK_WIDE), x1 = share(b, WHOLE, BLOCK_WIDE);
    if (x1 > x0) fill(fb, BLOCK_X + (int)x0, y, (int)(x1 - x0) - (x1 - x0 > 2u ? 1 : 0), BLOCK_H, colour);
    return before + part;
}
static void block_line(u16* fb, int y, u32 line) {
    fill(fb, BLOCK_X + (int)share(line, WHOLE, BLOCK_WIDE) - 1, y - 3, 2, BLOCK_H + 6, WHITE);
}

// ---------------------------------------------------------------- the records

static const Op1fUsage* rec[MOST];
static u8 order[MOST];
static u32 records() {
    const Op1fUsageAll* all = op1f_usage_all();
    u32 n = all ? all->count : 0u;
    if (n > (u32)MOST) n = (u32)MOST;
    for (u32 i = 0; i < n; ++i) {                       // a slot no pack uses is left out, unless its pack is off
        const Op1fUsage* u = op1f_usage_of(i);
        rec[i] = u && (u->off || op1f_cards_in_use(i)) ? u : 0;
    }
    return n;
}
static const Op1fStack* stack_now() { return &op1f_usage_stack != 0 ? op1f_usage_stack() : 0; }
static u32 events_now() { return &op1f_usage_events != 0 ? op1f_usage_events() : 0u; }
// The events kept, newest first: how many.
static const Op1fUsageEvent* ev[OP1F_EVENTS];
static u32 events_kept() {
    u32 n = events_now(), m = 0;
    if (n > (u32)OP1F_EVENTS) n = (u32)OP1F_EVENTS;
    if (&op1f_usage_event == 0) return 0;
    for (u32 i = 0; i < n; ++i) { const Op1fUsageEvent* e = op1f_usage_event(i); if (!e) break; ev[m++] = e; }
    return m;
}
static const char* pack_name(u32 slot) {
    const Op1fUsage* u = slot < (u32)MOST ? op1f_usage_of(slot) : 0;
    return u && u->name[0] ? u->name : "A PACK";
}
static u32 seconds_now() { return udiv(op1f_ms(), 1000u); }

// ---------------------------------------------------------------- the keys (the key thread: counts only)

static int keys(const Op1fInput* e) {
    int route = key_route(e->what, e->key);
    if (route == KEY_CLOSES) op1f_top_close_of(s.document);   // the page closes and the key goes on to the unit
    if (route != KEY_TAKEN) return 0;                         // 0: not taken, the unit has it
    count_key(&s.k, e->what, e->key, e->turn);
    return 1;
}

// A view is entered: its first row chosen (a pack list: the first pack that runs).
static void enter_view(u32 n) {
    s.chosen = 0;
    s.first = 0;
    s.unfolded = 0;
    s.sort = sort_of(s.view);
    if (s.view >= (u32)V_BY_SOUND) s.chosen = first_running(rec, order, sort_rows(rec, n, s.sort, s.peak, order));
}
static void open_pack(u32 slot, u32 sort) {
    if (slot >= (u32)MOST || !rec[slot]) return;              // a slot no pack uses: no page
    s.pack_open = 1;
    s.pack_slot = slot;
    s.pack_sort = sort;
}

static void open_page(u32 n) {
    if (!s.document) s.document = op1f_base_picture("perfs.svg");
    if (!s.document) { op1f_log(1, LOG_FILE, 1, "perfs: the picture perfs.svg was not made"); return; }
    for (u32 i = 0; i < (u32)PLACES; ++i) { s.said[i][0] = (char)1; s.said[i][1] = 0; }   // every place set again
    u32 events = events_now();
    s.peak = 1;                                                // every visit opens on PEAK
    s.view = opening_view(events, s.shown_events);
    s.pack_open = 0;
    enter_view(n);
    s.blue_t = s.k.blue; s.ochre_t = s.k.ochre; s.grey_t = s.k.grey;
    s.blue_click_t = s.k.blue_click; s.ochre_click_t = s.k.ochre_click; s.red_click_t = s.k.red_click; s.t1_t = s.k.t1;
    s.blue_raw = s.ochre_raw = s.grey_raw = 0;
    s.open = 1;
    op1f_top_open(s.document, keys);
    op1f_log(3, LOG_FILE, 2, "perfs: the page opens on view %u, %u pack(s) measured, %u event(s)", s.view, n, events);
}

// The chosen line and the first line shown, held to `lines`, `shown` a time.
static void scroll(u32 lines, u32 shown) {
    if (s.chosen >= lines) s.chosen = lines ? lines - 1u : 0u;
    if (s.chosen < s.first) s.first = s.chosen;
    if (s.chosen >= s.first + shown) s.first = s.chosen + 1u - shown;
    if (s.first + shown > lines) s.first = lines > shown ? lines - shown : 0u;
}

// ---------------------------------------------------------------- the pack lists

struct Lines { u32 m, shown, lines; };
static Lines lines_of(u32 n) {
    Lines l;
    l.m = sort_rows(rec, n, s.sort, s.peak, order);
    l.shown = rows_shown(l.m, s.unfolded);
    l.lines = l.shown + (l.shown < l.m ? 1u : 0u);
    return l;
}

// The largest of a column's peaks (at least FULL_LEAST per mille): its bars are drawn to it.
enum { FULL_LEAST = 10 };
static u32 full_of(const Lines& l, u32 screen) {
    u32 most = (u32)FULL_LEAST;
    for (u32 i = 0; i < l.m; ++i) {
        const Op1fUsage* u = rec[order[i]];
        u32 v = screen ? u->screen_peak : u->sound_peak;
        if (v > most) most = v;
    }
    return most;
}

// A row's band from `yb`: the text places named in `mask` (bit 0 name, 1 sound, 2 screen, 3 memory) recoloured on
// `ground`, the rest of the band filled with it. Only the places are recoloured: about 4,000 pixels a row.
static const int TX[4] = { 4, 196, 308, 400 }, TW[4] = { 110, 48, 48, 76 };
enum { TEXT_TOP = 1, TEXT_TALL = 14 };
static void row_band(u16* fb, int yb, u16 ground, const u16* colour, u32 mask) {
    if (ground != BLACK) {
        fill(fb, 0, yb, WIDE, TEXT_TOP, ground);
        fill(fb, 0, yb + TEXT_TOP + TEXT_TALL, WIDE, ROW_STEP - TEXT_TOP - TEXT_TALL, ground);
        int x = 0;
        for (u32 i = 0; i < 4u; ++i) {
            fill(fb, x, yb + TEXT_TOP, TX[i] - x, TEXT_TALL, ground);
            if (!(mask & (1u << i))) fill(fb, TX[i], yb + TEXT_TOP, TW[i], TEXT_TALL, ground);
            x = TX[i] + TW[i];
        }
        fill(fb, x, yb + TEXT_TOP, WIDE - x, TEXT_TALL, ground);
    }
    for (u32 i = 0; i < 4u; ++i) if (mask & (1u << i)) recolour(fb, TX[i], yb + TEXT_TOP, TW[i], TEXT_TALL, colour[i], ground);
}

// A pack list: the texts of the picture's places (drawn in the next frame's picture); then, on a frame to paint, those
// places recoloured and the rest painted over the picture. `fb` 0: the texts only.
static void paint_main(u16* fb, u32 n, const Op1fUsageAll* all) {
    char t[WORD];
    Lines l = lines_of(n);
    scroll(l.lines, ROWS);
    say_none(P_T, PLACES);
    // the texts, for the next frame's picture
    say(P_SL, "sound");
    say(P_ML, "memory");
    u32 measured = all && all->periods;
    u32 snow = all ? all->sound_now : 0u, speak = all ? all->sound_peak : 0u, packs = all ? all->packs_now : 0u;
    if (measured) percent_text(t, s.peak ? speak : snow); else t[0] = 0;
    say(P_SV, t);
    if (measured) bytes_text(t, all->held); else t[0] = 0;
    say(P_MV, t);
    for (u32 r = 0; r < (u32)ROWS; ++r) {
        u32 line = s.first + r, p = (u32)P_ROW + (r << 2);
        if (line >= l.lines) { say_none(p, p + 4u); continue; }
        if (line >= l.shown) {
            Fold f = fold_of(rec, order, l.m, l.shown, s.peak);
            put_s(put_u(t, f.count), " more"); say(p, t);
            percent_text(t, f.sound); say(p + 1, t);
            percent_text(t, f.screen); say(p + 2, t);
            bytes_text(t, f.bytes); say(p + 3, t);
            continue;
        }
        const Op1fUsage* u = rec[order[line]];
        name_text(t, u->name); say(p, t);
        if (u->off) { say_none(p + 1u, p + 4u); continue; }
        percent_text(t, s.peak ? u->sound_peak : u->sound_now); say(p + 1, t);
        percent_text(t, s.peak ? u->screen_peak : u->screen_now); say(p + 2, t);
        bytes_text(t, u->itself + u->working); say(p + 3, t);
    }
    if (!fb) return;                                    // not a frame to paint: the texts only
    // the picture's text in its colours: its places recoloured on their row's ground, the rest of a band filled
    recolour(fb, 4, 2, 74, 15, GREY_L, BLACK);
    recolour(fb, 4, 20, 74, 15, GREY_L, BLACK);
    recolour(fb, 304, 2, 90, 15, WHITE, BLACK);
    recolour(fb, 304, 20, 90, 15, WHITE, BLACK);
    for (u32 r = 0; r < (u32)ROWS && s.first + r < l.lines; ++r) {
        u32 line = s.first + r, chosen = line == s.chosen;
        int yb = ROW_TOP + (int)r * ROW_STEP - 1;
        u16 g = chosen ? BAND : BLACK;
        if (line >= l.shown) {
            const u16 c[4] = { chosen ? WHITE : GREY_D, chosen ? WHITE : BLUE_D, chosen ? WHITE : OCHRE_D, chosen ? WHITE : GREY_D };
            row_band(fb, yb, g, c, 15u);
            continue;
        }
        const Op1fUsage* u = rec[order[line]];
        if (u->off) {                                     // under PEAK a red band; the chosen one paler, marked at its left
            g = s.peak ? (chosen ? RED_L : RED) : g;
            const u16 c[4] = { s.peak || chosen ? WHITE : RED, 0, 0, 0 };
            row_band(fb, yb, g, c, 1u);
            if (chosen) fill(fb, 0, yb, 3, ROW_STEP, WHITE);
            continue;
        }
        const u16 c[4] = { chosen ? WHITE : GREY_L, chosen ? WHITE : BLUE_L, chosen ? WHITE : OCHRE_L, chosen ? WHITE : GREY_L };
        row_band(fb, yb, g, c, 15u);
    }
    // the totals' bars and words
    fill(fb, 78, 4, 222, 12, GREY_D);
    fill(fb, 79, 5, 220, 10, BLACK);
    u32 wu = share(snow > packs ? snow - packs : 0u, 1000u, 220u), wp = share(packs, 1000u, 220u);
    if (wu + wp > 220u) wp = 220u - wu;
    fill(fb, 79, 5, (int)wu, 10, GREY_D);
    fill(fb, 79 + (int)wu, 5, (int)wp, 10, BLUE);
    u32 wk = share(speak, 1000u, 220u);
    if (wk > 218u) wk = 218u;
    if (wu > 30u) text(fb, 82, 7, "OP-1", WHITE);                    // a word only where its part is wide enough for it
    if (wp > 34u) text(fb, 84 + (int)wu, 7, "PACKS", WHITE);
    if (measured) fill(fb, 79 + (int)wk, 2, 2, 16, RED);
    if (measured) { char* a = put_s(t, "PEAK "); percent_text(a, speak); text_right(fb, 472, 6, t, RED); }
    else text_right(fb, 472, 6, "NOTHING MEASURED YET", GREY);
    u32 held = all ? all->held : 0u, room = held + (all ? all->free : 0u);
    fill(fb, 78, 22, 222, 12, GREY_D);
    fill(fb, 79, 23, 220, 10, BLACK);
    fill(fb, 79, 23, (int)share(held, room, 220u), 10, GREY_D);
    text(fb, 82, 25, "HELD", WHITE);
    if (measured) { char* a = bytes_text(t, all->free); put_s(a, " FREE"); upper(t); text_right(fb, 472, 24, t, GREY); }
    fill(fb, 0, 39, WIDE, 1, GREY_D);
    // the header
    text(fb, 8, 44, "PACK", GREY_L);
    text(fb, 118, 44, "SOUND", s.sort == (u32)SORT_SOUND ? WHITE : BLUE_L);
    text(fb, 270, 44, "SCREEN", s.sort == (u32)SORT_SCREEN ? WHITE : OCHRE_L);
    text_right(fb, 472, 44, "MEMORY", s.sort == (u32)SORT_MEMORY ? WHITE : GREY_L);
    if (s.sort == (u32)SORT_SOUND) arrow(fb, 150, 45, WHITE);
    else if (s.sort == (u32)SORT_SCREEN) arrow(fb, 308, 45, WHITE);
    else arrow(fb, 428, 45, WHITE);
    // the rows' bars and small words
    u32 full_sound = full_of(l, 0), full_screen = full_of(l, 1);
    for (u32 r = 0; r < (u32)ROWS && s.first + r < l.lines; ++r) {
        u32 line = s.first + r, chosen = line == s.chosen;
        int y = ROW_TOP + (int)r * ROW_STEP;
        if (line >= l.shown) { text(fb, 118, y + 2, s.peak ? "THEIR HIGHEST" : "ALL TOGETHER", chosen ? WHITE : GREY_D); continue; }
        const Op1fUsage* u = rec[order[line]];
        if (u->off) {
            char* a = s.peak ? put_s(t, "IS ") : t;
            off_text(a, u->off);
            text(fb, 118, y + 2, t, s.peak || chosen ? WHITE : RED);
            continue;
        }
        bar(fb, 118, y + 1, 56, 8, u->sound_now, u->sound_peak, full_sound, BLUE_D, BLUE, BLUE_L);
        bar(fb, 270, y + 1, 24, 8, u->screen_now, u->screen_peak, full_screen, OCHRE_D, OCHRE, OCHRE_L);
    }
    view_legend(fb, "PRESS: OPEN", list_pack(order, l.shown, s.chosen));
}

// ---------------------------------------------------------------- YOUR SOUND

static u8 sorder[OP1F_STACK_ROWS];
enum { SOUND_BAR_Y = 26, PART_BAR_X = 196, PART_BAR_WIDE = 196 };
static u16 part_colour(const Op1fStackRow* r, u32 chosen) {
    if (r->off) return chosen ? RED_L : RED;
    if (r->unit) return chosen ? GREY_L : GREY;
    return chosen ? BLUE_L : BLUE;
}
static void paint_sound(u16* fb) {
    char t[WORD];
    const Op1fStack* st = stack_now();
    u32 n = sort_stack(st, s.peak, sorder);
    scroll(n, ROWS);
    say_none(P_SL, P_ROW);
    say_none(P_PSL, PLACES);
    if (st) { live_text(t, shown_live(st, s.peak)); lower(t); say(P_T, t); } else say(P_T, "your sound");
    for (u32 r = 0; r < (u32)ROWS; ++r) {
        u32 line = s.first + r, p = (u32)P_ROW + (r << 2);
        say(p + 1, ""); say(p + 2, "");
        if (line >= n) { say(p, ""); say(p + 3, ""); continue; }
        const Op1fStackRow* row = &st->row[sorder[line]];
        name_text(t, stack_row_name(st, row, s.peak)); say(p, t);
        u32 f = figure_of(row, s.peak);
        if (row->off && !f) t[0] = 0; else percent_text(t, f);
        say(p + 3, t);
    }
    if (!fb) return;                                    // not a frame to paint: the texts only
    recolour(fb, 0, 0, 312, 26, WHITE, BLACK);
    if (!st || !n) {
        text_right(fb, 472, 6, "NOTHING MEASURED YET", GREY);
        view_legend(fb, "", NO_PACK);
        return;
    }
    if (s.peak) { char* a = put_s(t, "AT ITS HEAVIEST, "); ago_text(a, st->peak_age); }
    else put_s(t, "LAST 4 SECONDS");
    text_right(fb, 472, 6, t, GREY_L);
    // the whole block: the rows' segments in their order, the guard's line, what is free under it
    block_frame(fb, SOUND_BAR_Y);
    u32 sum = 0;
    for (u32 i = 0; i < n; ++i) {
        const Op1fStackRow* row = &st->row[sorder[i]];
        sum = block_segment(fb, SOUND_BAR_Y, sum, figure_of(row, s.peak), part_colour(row, i == s.chosen));
    }
    block_line(fb, SOUND_BAR_Y, st->line);
    { char* a = put_s(t, "FREE "); percent_text(a, st->free); text_right(fb, 472, SOUND_BAR_Y + 2, t, st->free ? WHITE : RED); }
    fill(fb, 0, 41, WIDE, 1, GREY_D);
    text(fb, 8, 45, "PART", GREY_L);
    text(fb, 118, 45, "WHERE", GREY_L);
    text(fb, PART_BAR_X, 45, "OF THE BLOCK", GREY_L);
    text_right(fb, 472, 45, s.peak ? "PEAK" : "NOW", GREY_L);
    for (u32 r = 0; r < (u32)ROWS && s.first + r < n; ++r) {
        u32 line = s.first + r, chosen = line == s.chosen;
        const Op1fStackRow* row = &st->row[sorder[line]];
        int yb = ROW_TOP + (int)r * ROW_STEP - 1, y = yb + 1;
        u16 g = row->off ? (chosen ? RED_L : RED) : chosen ? BAND : BLACK;
        u16 light = row->off || chosen ? WHITE : row->unit ? GREY_L : BLUE_L;
        const u16 c[4] = { light, 0, 0, light };
        row_band(fb, yb, g, c, 9u);
        if (chosen) fill(fb, 0, yb, 3, ROW_STEP, WHITE);
        put_n(t, row->where, 12u);
        text(fb, 118, y + 2, t, row->off || chosen ? WHITE : GREY);
        if (row->off) { char* a = put_s(t, "OFF: "); put_s(a, why_text(row->off)); text(fb, PART_BAR_X, y + 2, t, WHITE); continue; }
        u32 w = share(figure_of(row, s.peak), WHOLE, PART_BAR_WIDE);
        if (figure_of(row, s.peak) && !w) w = 1;
        fill(fb, PART_BAR_X, y + 1, (int)w, 8, row->unit ? (chosen ? GREY_L : GREY_D) : (chosen ? BLUE_L : BLUE));
    }
    const Op1fStackRow* c = s.chosen < n ? &st->row[sorder[s.chosen]] : 0;
    view_legend(fb, c && !c->unit ? "PRESS: OPEN PACK" : "TURN: A PART", sound_pack(st, sorder, n, s.chosen));
}

// ---------------------------------------------------------------- WHAT HAPPENED

enum { HAPPENED_INFO = 63, HAPPENED_ROWS = 78, HAPPENED_STEP = 11, MOMENT_BAR_X = 118, MOMENT_BAR_WIDE = 200 };
static void paint_happened(u16* fb, u32 kept) {
    char t[WORD];
    const Op1fUsageEvent* e = ev[0];
    s.shown_events = events_now();
    u32 rows = moment_rows(e), lines = happened_lines(ev, kept), sound = sound_reason(e->reason), memory = memory_reason(e->reason, e->asked);
    if (s.chosen >= lines) s.chosen = lines - 1u;
    say_none(P_SL, P_T);
    say_none(P_PSL, P_WP);
    headline_text(t, pack_name(e->pack), e->reason); say(P_T, t);
    part_text(t, e->kind, e->where, e->host != (u32)NO_PACK && e->host != e->pack ? pack_name(e->host) : 0); lower(t); say(P_WP, t);
    put_s(t, why_text(e->reason)); lower(t); say(P_WW, t);
    if (!fb) return;                                    // not a frame to paint: the texts only
    recolour(fb, 0, 0, 312, 24, RED, BLACK);
    recolour(fb, 0, 24, 476, 16, GREY_L, BLACK);
    recolour(fb, 0, 40, 476, 16, WHITE, BLACK);
    if (s.chosen == 0) fill(fb, 0, 3, 3, 18, WHITE);
    u32 now = seconds_now();
    ago_text(t, now > e->seconds ? now - e->seconds : 0u);
    int back = event_back(e) ? 7 * 6 + 12 : 0;          // base 85: BACK ON right of its time, two spaces between
    text_right(fb, 472 - back, 6, t, GREY_L);
    if (back) text_right(fb, 472, 6, "BACK ON", GREY);
    fill(fb, 0, 58, WIDE, 1, GREY_D);
    int y = HAPPENED_INFO;
    u32 sw = sound ? switched_row(e) : rows, most = 1;
    if (sound) {                                        // the moment's block: its rows' segments, the guard's line
        block_frame(fb, y);
        u32 sum = 0;
        for (u32 i = 0; i < rows; ++i) {
            const Op1fMomentRow* r = &e->row[i];
            sum = block_segment(fb, y, sum, r->share, i == sw ? RED : r->unit ? GREY : BLUE);
        }
        block_line(fb, y, 900u);
        { char* a = put_s(t, "BLOCK "); percent_text(a, e->total); text_right(fb, 472, y + 2, t, WHITE); }
    } else if (memory) {
        char* a = put_s(t, "IT ASKED ");
        a = bytes_text(a, e->asked);
        a = put_s(a, ", ");
        a = bytes_text(a, e->free);
        put_s(a, rows ? " WAS FREE. WHO HELD THE MOST:" : " WAS FREE");
        upper(t);
        text(fb, 8, y + 2, t, WHITE);
        for (u32 i = 0; i < rows; ++i) if (e->row[i].share > most) most = e->row[i].share;
    }
    int yr = sound || memory ? HAPPENED_ROWS : HAPPENED_INFO;
    for (u32 i = 0; i < rows; ++i) {
        const Op1fMomentRow* r = &e->row[i];
        u32 chosen = s.chosen == i + 1u, red = i == sw;
        int yi = yr + (int)i * HAPPENED_STEP;
        if (chosen) { fill(fb, 0, yi - 2, WIDE, HAPPENED_STEP, BAND); fill(fb, 0, yi - 2, 3, HAPPENED_STEP, WHITE); }
        u16 light = red ? RED_L : chosen ? WHITE : r->unit ? GREY_L : BLUE_L;
        put_n(t, r->name, 16u); upper(t);
        text(fb, 8, yi, t, light);
        u32 w = memory && !sound ? share(r->share, most, MOMENT_BAR_WIDE) : share(r->share, WHOLE, MOMENT_BAR_WIDE);
        if (r->share && !w) w = 1;
        fill(fb, MOMENT_BAR_X, yi, (int)w, 7, red ? RED : r->unit ? GREY_D : BLUE);
        if (memory && !sound) { char* a = put_u(t, r->share); put_s(a, " KB"); }
        else percent_text(t, r->share);
        text_right(fb, 372, yi, t, light);
        if (red) { char* a = put_s(t, "WAS "); percent_text(a, was_share(e, r->share)); text(fb, 384, yi, t, RED_L); }
    }
    int yo = rows ? yr + (int)rows * HAPPENED_STEP + 4 : yr;
    for (u32 k = 1; k < kept && yo < 200; ++k) {
        u32 chosen = s.chosen == rows + k;
        if (chosen) { fill(fb, 0, yo - 2, WIDE, HAPPENED_STEP, BAND); fill(fb, 0, yo - 2, 3, HAPPENED_STEP, WHITE); }
        older_text(t, pack_name(ev[k]->pack), ev[k]->reason, now > ev[k]->seconds ? now - ev[k]->seconds : 0u);
        text(fb, 8, yo, t, chosen ? WHITE : GREY);
        if (event_back(ev[k])) text_right(fb, 472, yo, "BACK ON", GREY);     // base 85: its line's longest ends left of it
        yo += HAPPENED_STEP;
    }
    u32 slot = happened_pack(ev, kept, s.chosen);
    view_legend(fb, slot != (u32)NO_PACK ? "PRESS: OPEN PACK" : "TURN: A ROW", slot);
}

// ---------------------------------------------------------------- one pack's page

static void paint_pack(u16* fb, u32 n) {
    char t[WORD];
    u32 m = sort_rows(rec, n, s.pack_sort, s.peak, order), at = index_in(order, m, s.pack_slot);
    say_none(0, P_T);
    say_none(P_WP, PLACES);
    if (!m) { say_none(P_T, P_WP); return; }
    if (at >= m) { at = 0; s.pack_slot = order[0]; }
    const Op1fUsage* u = rec[s.pack_slot];
    name_text(t, u->name); say(P_T, t);
    say(P_PSL, "sound"); say(P_PCL, "screen"); say(P_PML, "memory");
    percent_text(t, u->sound_now); say(P_PSN, t);
    percent_text(t, u->sound_peak); say(P_PSP, t);
    percent_text(t, u->screen_now); say(P_PCN, t);
    percent_text(t, u->screen_peak); say(P_PCP, t);
    bytes_text(t, u->itself + u->working); say(P_PMV, t);
    if (!fb) return;                                    // not a frame to paint: the texts only
    recolour(fb, 0, 0, 210, 30, WHITE, BLACK);
    recolour(fb, 0, 34, 104, 18, BLUE, BLACK);
    recolour(fb, 0, 52, 104, 22, WHITE, BLACK);
    recolour(fb, 104, 52, 106, 22, BLUE_L, BLACK);
    recolour(fb, 0, 82, 104, 18, OCHRE, BLACK);
    recolour(fb, 0, 100, 104, 22, WHITE, BLACK);
    recolour(fb, 104, 100, 106, 22, OCHRE_L, BLACK);
    recolour(fb, 0, 130, 104, 18, GREY, BLACK);
    recolour(fb, 0, 148, 210, 22, WHITE, BLACK);
    if (u->off) { off_text(t, u->off); text_right(fb, 472, 6, t, RED); }
    else text_right(fb, 472, 6, "RUNNING", GREY_L);
    rank_text(t, at + 1u, m, s.pack_sort);
    text_right(fb, 472, 16, t, GREY);
    fill(fb, 0, 30, WIDE, 1, GREY_D);
    text(fb, 70, 62, "NOW", GREY); text(fb, 170, 62, "PEAK", GREY);
    text(fb, 70, 110, "NOW", GREY); text(fb, 170, 110, "PEAK", GREY);
    { char* a = put_u(t, u->parts); put_s(a, u->parts == 1u ? " SOUND PART" : " SOUND PARTS"); }
    text(fb, 8, 178, t, GREY);
    // base 77: its parts in the sound in play (the stack's rows of this pack), two columns of two
    const Op1fStack* st = stack_now();
    u32 rows = st ? (st->count < (u32)OP1F_STACK_ROWS ? st->count : (u32)OP1F_STACK_ROWS) : 0u, shown = 0, more = 0;
    for (u32 i = 0; i < rows; ++i) {
        const Op1fStackRow* r = &st->row[i];
        if (r->unit || r->pack != s.pack_slot) continue;
        if (shown >= 4u) { ++more; continue; }
        char* a = t;
        a = r->where[0] ? put_n(a, r->where, 12u) : put_s(a, "PART");
        if (r->off) { a = put_s(a, "  "); off_text(a, r->off); }
        else { a = put_s(a, "  NOW "); a = percent_text(a, r->now); a = put_s(a, "  PEAK "); percent_text(a, r->peak); }
        text(fb, (shown & 1u) ? 248 : 8, (shown >> 1) ? 199 : 189, t, r->off ? RED : BLUE_L);
        ++shown;
    }
    if (st) {
        char* a = put_s(t, shown ? "IN " : "NOTHING IN ");
        a = live_text(a, st->live);
        if (more) { a = put_s(a, ", "); a = put_u(a, more); put_s(a, " MORE"); }
        text_right(fb, 472, 178, t, GREY);
    }
    // the last periods: sound and screen, a bar a period, the newest right, drawn to the highest of these periods (their
    // averages: a peak is a single block or frame, far above any average, and would leave the bars flat), which the
    // figure at the right says
    u32 hs = 0, hc = 0;
    for (u32 i = 0; i < (u32)OP1F_USAGE_HISTORY; ++i) {
        if (u->sound_history[i] > hs) hs = u->sound_history[i];
        if (u->screen_history[i] > hc) hc = u->screen_history[i];
    }
    u32 fs = hs > (u32)FULL_LEAST ? hs : (u32)FULL_LEAST, fc = hc > (u32)FULL_LEAST ? hc : (u32)FULL_LEAST;
    text(fb, 216, 38, "LAST MINUTE", GREY);
    percent_text(t, hs); text_right(fb, 472, 38, t, BLUE_L);
    text(fb, 216, 96, "LAST MINUTE", GREY);
    percent_text(t, hc); text_right(fb, 472, 96, t, OCHRE_L);
    for (u32 i = 0; i < (u32)OP1F_USAGE_HISTORY; ++i) {
        u32 h = share(u->sound_history[i], fs, 40u), c = share(u->screen_history[i], fc, 20u);
        if (u->sound_history[i] && !h) h = 1;
        if (u->screen_history[i] && !c) c = 1;
        fill(fb, 216 + (int)i * 16, 88 - (int)h, 12, (int)h, BLUE);
        fill(fb, 216 + (int)i * 16, 128 - (int)c, 12, (int)c, OCHRE);
    }
    for (int x = 216; x < 472; x += 4) { fill(fb, x, 47, 2, 1, BLUE_D); fill(fb, x, 107, 2, 1, OCHRE_D); }   // the peak's line
    { char* a = put_s(t, "ITSELF "); bytes_text(a, u->itself); upper(t); text(fb, 216, 140, t, GREY_L); }
    { char* a = put_s(t, "WORKING ROOM "); bytes_text(a, u->working); upper(t); text_right(fb, 472, 140, t, GREY_L); }
    u32 wi = share(u->itself, u->itself + u->working, 256u);
    fill(fb, 216, 152, (int)wi, 16, GREY_D);
    if (wi < 255u) fill(fb, 216 + (int)wi + 1, 152, 255 - (int)wi, 16, GREY);
    legend(fb, "OTHER PACK", "PRESS: BACK", "", s.pack_slot);
}

// Base 85: the pack of the line chosen, as the page last showed it (each view's order made again here), for the red press.
static u32 chosen_now(u32 n, u32 kept) {
    if (s.pack_open) return s.pack_slot;
    if (s.view == (u32)V_HAPPENED) return happened_pack(ev, kept, s.chosen);
    if (s.view == (u32)V_SOUND) {
        const Op1fStack* st = stack_now();
        return sound_pack(st, sorder, sort_stack(st, s.peak, sorder), s.chosen);
    }
    Lines l = lines_of(n);
    return list_pack(order, l.shown, s.chosen);
}

// Once a frame from op1f_on_frame (module/build_r2_measure.cpp), after the cards' frame work, before the heap's notice.
extern "C" void op1f_perfs_frame(u16* fb) OP1F_NAMED("op1f_perfs_frame");
extern "C" void op1f_perfs_frame(u16* fb) {
    if (!s.open && !s.open_asked) return;
    u32 n = records();
    if (!s.open) { s.open_asked = 0; open_page(n); return; }
    s.open_asked = 0;
    u32 top = op1f_top_is(s.document);
    if (top == 0) {                                     // the top page is another's (the door's) or was taken off: ours is closed
        s.open = 0;
        say_none(0, PLACES);
        op1f_log(3, LOG_FILE, 3, "perfs: the page is closed: the base's top page is no longer it");
        return;
    }
    if (s.k.t1 != s.t1_t) {
        s.t1_t = s.k.t1;
        if (s.pack_open) s.pack_open = 0;               // one pack's page back to its view
        else {                                          // back to the settings: the places emptied, so that no frame shows them unpainted
            s.open = 0;
            say_none(0, PLACES);
            op1f_top_close_of(s.document);
            return;
        }
    }
    u32 kept = events_kept();
    if (s.view == (u32)V_HAPPENED && !kept) { s.view = V_SOUND; enter_view(n); }
    if (s.k.ochre_click != s.ochre_click_t) { s.ochre_click_t = s.k.ochre_click; s.pack_open = 0; }
    if (s.k.red_click != s.red_click_t) {                // base 85: BACK ON on a line of a pack with a part off, then new peaks
        s.red_click_t = s.k.red_click;
        u32 slot = chosen_now(n, kept), asked = red_back(slot), back = red_press(slot);
        if (asked) op1f_log(3, LOG_FILE, 4, "perfs: the red knob on '%s': %u part(s) given another go, and new peaks", pack_name(slot), back);
    }
    s.sort = sort_of(s.view);
    int b = steps(&s.blue_raw, s.k.blue, &s.blue_t);
    if (b && s.pack_open) { u32 m = sort_rows(rec, n, s.pack_sort, s.peak, order); s.pack_slot = next_slot(order, m, s.pack_slot, b); }
    else if (b < 0 && (u32)(-b) > s.chosen) s.chosen = 0;
    else s.chosen = (u32)((int)s.chosen + b);
    int o = steps(&s.ochre_raw, s.k.ochre, &s.ochre_t);
    if (o && !s.pack_open) { u32 v = view_step(s.view, o, kept); if (v != s.view) { s.view = v; enter_view(n); } }
    int g = steps(&s.grey_raw, s.k.grey, &s.grey_t);
    if (g > 0) s.peak = 1; else if (g < 0) s.peak = 0;
    if (s.k.blue_click != s.blue_click_t) {
        s.blue_click_t = s.k.blue_click;
        if (!s.pack_open && s.view >= (u32)V_BY_SOUND) {
            Lines l = lines_of(n);
            if (s.chosen >= l.shown && l.shown < l.m) s.unfolded = 1;
            else if (s.chosen < l.m) open_pack(order[s.chosen], s.sort);
        } else if (!s.pack_open && s.view == (u32)V_SOUND) {
            const Op1fStack* st = stack_now();
            u32 m = sort_stack(st, s.peak, sorder);
            if (s.chosen < m && !st->row[sorder[s.chosen]].unit) open_pack(st->row[sorder[s.chosen]].pack, SORT_SOUND);
        } else if (!s.pack_open) {
            u32 slot = happened_pack(ev, kept, s.chosen);
            if (slot != (u32)NO_PACK) open_pack(slot, SORT_SOUND);
        }
    }
    u16* paint = top == 2u ? fb : 0;                    // only a frame drawn from our page, twice in a row, with no popup
    if (s.pack_open) paint_pack(paint, n);
    else if (s.view == (u32)V_HAPPENED) paint_happened(paint, kept);
    else if (s.view == (u32)V_SOUND) paint_sound(paint);
    else paint_main(paint, n, op1f_usage_all());
}

// ---------------------------------------------------------------- the row in the settings

static u32 chosen_screen() {
    u32 i = RD32(SETTINGS_CHOSEN), first = RD32(SETTINGS_LIST + 4u), end = RD32(SETTINGS_LIST + 8u);
    if (end < first || i >= (end - first) >> 2) return 0;
    return RD32(first + (i << 2));
}
// Our screen's draw (the display thread): the summary into the shared seven, then the unit's own draw.
static void row_draw(void* screen, void* context) {
    if (chosen_screen() != (u32)screen) return;
    const Op1fUsageAll* all = op1f_usage_all();
    u32 count;
    char v[WORD];
    if (!all || !all->periods) {
        STOCK_LINE_NAME(screen, 0, "not measured");
        STOCK_LINE_VALUE(screen, 0, "yet");
        count = 1;
    } else {
        u32 n = records(), off = 0;
        for (u32 i = 0; i < n; ++i) if (rec[i] && rec[i]->off) ++off;
        percent_text(v, all->sound_now); STOCK_LINE_NAME(screen, 0, "sound"); STOCK_LINE_VALUE(screen, 0, v);
        percent_text(v, all->sound_peak); STOCK_LINE_NAME(screen, 1, "peak"); STOCK_LINE_VALUE(screen, 1, v);
        bytes_text(v, all->free); STOCK_LINE_NAME(screen, 2, "free"); STOCK_LINE_VALUE(screen, 2, v);
        count = 3;
        if (off) { put_s(put_u(v, off), off == 1u ? " pack" : " packs"); STOCK_LINE_NAME(screen, 3, "off"); STOCK_LINE_VALUE(screen, 3, v); count = 4; }
    }
    BARRIER();
    if (chosen_screen() != (u32)screen) return;
    WR32((u32)screen + SCREEN_LINE, 0u);
    WR32((u32)screen + SCREEN_COUNT, count);
    STOCK_SCREEN_DRAW(screen, context);
}
static const char ROW_NAME[] = "perfs";
static const char* row_name(void*) { return ROW_NAME; }
static const void* const SCREEN_TABLE[2] = { (const void*)row_name, (const void*)row_draw };

static void row_turn(void*, u32, u32) {}
static void row_key(void*, u32) {}
static void row_click(void*, u32 knob) { if (knob == (u32)KNOB_OCHRE) s.open_asked = 1; }
static void row_nothing(void*) {}
static void* row_screen_of(void*) { return s.screen; }
static const void* const ROW_TABLE[8] = { (const void*)row_turn, (const void*)row_key, (const void*)row_click, (const void*)row_nothing,
                                          (const void*)row_nothing, (const void*)row_screen_of, (const void*)row_nothing, (const void*)row_nothing };
struct RowController { const void* const* table; };
static RowController row_controller = { ROW_TABLE };

// From the options unit at the start, behind its own row: our row's controller, or 0.
extern "C" void* op1f_perfs_row() OP1F_NAMED("op1f_perfs_row");
extern "C" void* op1f_perfs_row() {
    if (s.screen) return 0;
    void* screen = STOCK_NEW(SCREEN_BYTES);
    if (screen == 0) return 0;
    STOCK_SCREEN_MAKE(screen, ROW_NAME);
    WR32(screen, (u32)SCREEN_TABLE);
    s.screen = screen;
    return &row_controller;
}
#endif
