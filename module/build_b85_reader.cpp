// Base 85: a pack's manual read on the unit, a full page of the base opened from PACKS (piece 83, the reader).
//
// PACKS (module/build_b85_packs.cpp) hands the blue knob's press on the chosen pack here (packs_open_manual). The
// reader reads that pack's notes file (user/pf/manuals/<name>.ofn, the contract of piece 83, sections 3 to 5) whole into
// a block of working memory (op1f_memory_more), in slices of SLICE bytes a frame, holds it to every refusal of the PC's
// model (tools/unit_notes.py, `read`) and shows the manual as the base's top page, with the picture reader.svg:
//
//   - its first screen: the pack's name in the unit's own letters (the picture's text place rd_t, centred where the
//     unit's USER GUIDE has its title), `MANUAL - n CHAPTERS` under it, the cover picture centred (at most 160 x 96),
//     a line naming the knobs, and four pills over T1 to T4 (PREV, PG DN, PG UP, NEXT; their words are the picture's
//     text places rd_p0 to rd_p3, the pills painted here in the keys' colours);
//   - the layout: a window 480 x 224 at the manual's place, drawn as the model's `draw` draws it (texts from the
//     glyphs of module/build_b85_letters.h with the model's blending, rules, bars, frames, dots, pictures), into a
//     window of its own in the same block when the place changed, and copied onto each frame with a scroll mark at the
//     right edge (x 472 to 474: a dark track, a lighter thumb at the window's share and place).
//
// A file that is refused leaves PACKS up with one line in the place of its manual's (op1f_reader_note):
// `THIS MANUAL CANNOT BE READ`, or `SEND THE MANUALS AGAIN FROM THE INSTALL PAGE` when it was laid out for other
// letters (its letters' version is not OP1F_LETTERS_VERSION).
//
// The keys (the contract's section 6): T1 PREV the chapter before (from the first chapter's top: the first screen), T2
// PG DN and T3 PG UP 190 px, T4 NEXT the next chapter, a turn of the blue or the red knob 19 px a step; from the first
// screen T2, T4 or a turn down opens the layout at its top, and T3, T1 or a turn up at the top goes back to it. The
// place never passes the layout's end (the last window ends at its height) nor its start. The ochre press goes back to
// PACKS, the same pack chosen; the grey press pins or unpins the manual shown (op1f_manuals_pin of
// module/build_b85_state.cpp) and the grey turn goes to the next or the previous pinned manual at its own place
// (op1f_manuals_pin_step), each said by a small line at the top right for FLASH_MS. A screen key (tempo, synth, drum,
// tape, mixer, the sequencer, COM) closes the page and goes on to the unit; shift passes; everything else is the page's.
//
// The place in each manual is kept while the unit is on (PLACES_KEPT names; the oldest one gives way), and opening a
// manual again shows it where it was left. op1f_reader_open, _is_open, _name, _place and _close (module/build_b85_packs.h)
// are for the units that come next (the shortcut, the pins).
//
// No division but by powers of two (udiv by shift and subtraction, the blending's fifteenths by a multiply and a shift),
// no runtime. Compiled for the PC with OP1F_HOST defined by tools/tests/host/reader_test.cpp: the reading, the
// refusals, the drawing into a frame of its own and the place, held there against tools/unit_notes.py.

#include "build_r6e_card.h"
#include "build_b85_packs.h"
#include "build_b85_letters.h"

namespace reader {

typedef unsigned int u32;
typedef int i32;
typedef unsigned short u16;
typedef unsigned char u8;

enum { WIDE = 480, TALL = 224, LAST_X = WIDE - 1, COLUMN = 256, HEAD = 256, CHAPTER = 32, MOST = 1048576, CHAPTERS_MOST = 25,
       PICTURES_MOST = 12, FORMAT = 1, NAME_ROOM = 17, STEP_PX = 19, PAGE_PX = 190, COVER_W = 160, COVER_H = 96,
       CACHE_BYTES = WIDE * TALL * 2, MARK_X = 472, MARK_W = 3, FIRST_SCREEN = -1, HEIGHT_MOST = 0x40000000 };
// The ops' measures (the contract's section 4, the model's MEASURES): a layout at most LAYOUT_MOST px tall, at most
// OPS_MOST ops, texts of at most CODES_MOST codes in all, each picture drawn by one op at most, a bar at most BAR_W_MOST
// px wide and BAR_H_MOST tall, a frame at most FRAME_H_MOST px tall, a frame's or a dot's radius at most RADIUS_MOST. A glyph's box
// stands at most 128 px left of its pen (its `left` is a signed byte).
enum { LAYOUT_MOST = 262144, BAR_W_MOST = 32, BAR_H_MOST = 4096, FRAME_H_MOST = 4096, OPS_MOST = 32768, CODES_MOST = 131072, RADIUS_MOST = 16, GLYPH_LEFT_MOST = 128 };

// ---------------------------------------------------------------- pure: numbers, the file

static u32 load16(const u8* p) { return (u32)p[0] | (u32)p[1] << 8; }
static u32 load32(const u8* p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }
// a / d by shift and subtraction.
static u32 udiv(u32 a, u32 d) {
    if (!d) return 0;
    u32 q = 0, r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((a >> i) & 1u);
        if (r >= d) { r -= d; q |= 1u << i; }
    }
    return q;
}
static char low(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }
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
// Bounded appends: `s` (or the number `v`) after `at`, never past `end`, the buffer's last byte, kept for the ending zero.
static char* add_s(char* at, char* end, const char* s) {
    while (*s && at < end) *at++ = *s++;
    *at = 0;
    return at;
}
static char* add_u(char* at, char* end, u32 v) {
    char digits[12];
    u32 n = 0;
    do { u32 q = udiv(v, 10u); digits[n++] = (char)('0' + (v - q * 10u)); v = q; } while (v && n < 11u);
    while (n && at < end) *at++ = digits[--n];
    *at = 0;
    return at;
}
// The grey turn's small line, `NAME - 2 OF 3 PINNED`, into `out` of `room` bytes.
static void pin_line(char* out, u32 room, const char* name, u32 rank, u32 there) {
    if (!room) return;
    char* end = out + room - 1u;
    char* a = add_s(out, end, name);
    a = add_u(add_s(a, end, " - "), end, rank);
    add_s(add_u(add_s(a, end, " OF "), end, there), end, " PINNED");
}

// The fixed bytes of each op kind (1 to 6) behind its head, as the model's FIELDS.
static const u8 FIXED[7] = { 0, 9, 10, 13, 15, 9, 7 };

// A text field: a zero inside its `room` bytes.
static int ended(const u8* p, u32 room) {
    for (u32 i = 0; i < room; ++i) if (p[i] == 0) return 1;
    return 0;
}

// One picture's data held to the model's `_picture`: 0 when in form, else the reason.
static const char* picture_refused(const u8* d, u32 w, u32 h, u32 where, u32 size) {
    if (w == 0 || h == 0) return "a picture of no size";
    if (4u * h > size) return "a picture's row starts run past its part";
    u32 end = where + size;
    for (u32 y = 0; y < h; ++y) {
        u32 at = load32(d + where + 4u * y);
        if (at < 4u * h || at >= size) return "a picture's row begins outside its part";
        u32 p = where + at, got = 0;
        while (got < w) {
            if (p >= end) return "a picture's row runs past its part";
            u32 c = d[p++];
            if (c == 0u || c == 128u) return "a picture's row has a piece of 0 or 128";
            u32 count = c < 128u ? c : c - 126u, many = c < 128u ? 2u * c : 2u;
            if (p + many > end) return "a picture's row runs past its part";
            got += count;
            p += many;
        }
        if (got != w) return "a picture's row gives another count of pixels";
    }
    return 0;
}

// An op of a known kind held to its measures (the model's `_measure`): 0 when in measure, else the reason. Its top (a
// text's baseline, a rule's y, a bar's and a frame's y0, a dot's centre less its radius, a picture's y) lies above the
// layout's height; nothing of it starts right of the window; a bar, a frame and a dot keep to their sizes.
static const char* out_of_measure(const u8* d, u32 kind, const u8* b, u32 height, u32 table_at) {
    if (kind == 1u) {
        if (load16(b) >= (u32)WIDE) return "a text begins right of the window";
        if (load32(b + 2) >= height) return "a text below the layout's height";
    } else if (kind == 2u) {
        u32 x0 = load16(b), x1 = load16(b + 2);
        if (x0 >= x1 || x1 > (u32)WIDE) return "a rule out of measure";
        if (load32(b + 4) >= height) return "a rule below the layout's height";
    } else if (kind == 3u) {
        u32 y0 = load32(b + 2), y1 = load32(b + 6);
        if (load16(b) >= (u32)WIDE || b[10] > (u32)BAR_W_MOST || y0 >= y1 || y1 - y0 > (u32)BAR_H_MOST) return "a bar out of measure";
        if (y0 >= height) return "a bar below the layout's height";
    } else if (kind == 4u) {
        u32 x0 = load16(b), y0 = load32(b + 2), x1 = load16(b + 6), y1 = load32(b + 8);
        if (x0 >= x1 || x1 > (u32)WIDE || y0 >= y1 || y1 - y0 > (u32)FRAME_H_MOST || b[12] > (u32)RADIUS_MOST) return "a frame out of measure";
        if (y0 >= height) return "a frame below the layout's height";
    } else if (kind == 5u) {
        u32 y = load32(b + 2), r = b[6];
        if (load16(b) >= (u32)WIDE || r > (u32)RADIUS_MOST) return "a dot out of measure";
        if ((y > r ? y - r : 0u) >= height) return "a dot below the layout's height";
    } else if (kind == 6u) {
        u32 w = load16(d + table_at + 12u * b[6]);
        if (load16(b) + w > (u32)WIDE) return "a picture out of measure";
        if (load32(b + 2) >= height) return "a picture below the layout's height";
    }
    return 0;
}

// A notes file whole in memory, held to every refusal of the model's `read`: 0 when the unit reads it, else the reason.
static const char* refused(const u8* d, u32 size) {
    if (size > (u32)MOST) return "the file is over a megabyte";
    if (size < (u32)HEAD) return "the file is shorter than its header";
    if (d[0] != 'O' || d[1] != 'F' || d[2] != 'N' || d[3] != '1') return "the file does not begin with OFN1";
    if (load16(d + 4) != (u32)FORMAT) return "another format's version";
    if (load32(d + 8) != size) return "its size is not the header's";
    u32 chapters = d[18], pictures = d[19], ops_at = load32(d + 24), ops_size = load32(d + 28), table_at = load32(d + 32), cover = d[36];
    u32 height = load32(d + 20);
    if (height > (u32)LAYOUT_MOST) return "the layout is taller than 262144 px";
    if (chapters > (u32)CHAPTERS_MOST) return "too many chapters";
    if (pictures > (u32)PICTURES_MOST) return "too many pictures";
    u32 end = (u32)HEAD + (u32)CHAPTER * chapters;
    if (end > size) return "the chapters run past the file";
    if (ops_at == 0) {
        if (ops_size) return "ops but no place for them";
    } else {
        if (ops_at < end) return "the ops begin inside the header or the chapters";
        if (ops_at > size || ops_size > size - ops_at) return "the ops run past the file";
        end = ops_at + ops_size;
    }
    if (pictures) {
        if (table_at < end) return "the picture table begins inside an earlier part";
        if (table_at > size || 12u * pictures > size - table_at) return "the picture table runs past the file";
        end = table_at + 12u * pictures;
    }
    if (cover != 0xffu && cover >= pictures) return "the cover is not among the pictures";
    if (!ended(d + 64, 32u) || !ended(d + 96, 16u) || !ended(d + 112, 144u)) return "a fact has no ending zero";
    for (u32 i = 0; i < chapters; ++i)
        if (!ended(d + HEAD + CHAPTER * i + 4u, (u32)CHAPTER - 4u)) return "a chapter's title has no ending zero";
    for (u32 n = 0; n < pictures; ++n) {
        const u8* t = d + table_at + 12u * n;
        u32 w = load16(t), h = load16(t + 2), where = load32(t + 4), psize = load32(t + 8);
        if (where < end || where > size || psize > size - where) return "a picture runs outside the pictures' part";
        const char* why = picture_refused(d, w, h, where, psize);
        if (why) return why;
    }
    u32 p = ops_at, stop = ops_at + ops_size, count = 0, codes = 0, drawn = 0;   // drawn: the pictures an op draws, a bit each
    while (p < stop) {
        if (p + 2u > stop) return "an op's head runs past the ops";
        if (++count > (u32)OPS_MOST) return "more than 32768 ops";
        u32 kind = d[p], n = d[p + 1];
        if (p + 2u + n > stop) return "an op runs past the ops";
        const u8* body = d + p + 2;
        p += 2u + n;
        if (kind < 1u || kind > 6u) continue;                     // a kind the unit does not know: skipped by its n
        if (n < FIXED[kind]) return "an op shorter than its kind";
        if (kind == 1u && body[6] >= (u32)OP1F_LETTERS_FACES) return "a text in a face the unit has not";
        if (kind == 6u && body[6] >= pictures) return "a picture op names a picture not there";
        const char* why = out_of_measure(d, kind, body, height, table_at);
        if (why) return why;
        if (kind == 1u && (codes += n - 9u) > (u32)CODES_MOST) return "the texts hold more than 131072 codes";
        if (kind == 6u) {
            if (drawn & (1u << body[6])) return "a picture drawn by a second op";
            drawn |= 1u << body[6];
        }
    }
    return 0;
}

// ---------------------------------------------------------------- pure: drawing a window of the layout

// The window: 480 columns of TALL pixels, the column of x = 479 first, as the frame's columns stand (less their 32
// unseen pixels), so that a frame takes it a column at a time.
struct Window { u16* px; u32 top; };

static void put(const Window* w, i32 x, u32 y, u16 c) {
    if (x < 0 || x >= (i32)WIDE || y < w->top || y - w->top >= (u32)TALL) return;
    w->px[(u32)(LAST_X - x) * (u32)TALL + (y - w->top)] = c;
}
// A row of the window from its top (0 to TALL - 1) and a column.
static void put_row(const Window* w, i32 x, u32 row, u16 c) {
    if (x < 0 || x >= (i32)WIDE || row >= (u32)TALL) return;
    w->px[(u32)(LAST_X - x) * (u32)TALL + row] = c;
}
// The model's blending: (s k + d (15 - k) + 7) / 15 a channel, in 5-6-5 units; v * 1093 >> 14 is v / 15 rounded down
// for every v up to 999 (the largest is 63 * 15 + 7).
static u32 fifteenth(u32 v) { return (v * 1093u) >> 14; }
static void mix_row(const Window* w, i32 x, i32 row, u16 c, u32 k) {
    if (k == 0 || x < 0 || x >= (i32)WIDE || row < 0 || row >= (i32)TALL) return;
    u16* at = w->px + (u32)(LAST_X - x) * (u32)TALL + (u32)row;
    u32 d = *at, j = 15u - k;
    u32 r = fifteenth((u32)(c >> 11) * k + (d >> 11) * j + 7u);
    u32 g = fifteenth((u32)((c >> 5) & 63u) * k + ((d >> 5) & 63u) * j + 7u);
    u32 b = fifteenth((u32)(c & 31u) * k + (d & 31u) * j + 7u);
    *at = (u16)((r << 11) | (g << 5) | b);
}

static const Op1fLetter* const FACE[OP1F_LETTERS_FACES] = { op1f_letters_0, op1f_letters_1, op1f_letters_2 };
static const u8* const COVERAGE[OP1F_LETTERS_FACES] = { op1f_letters_coverage_0, op1f_letters_coverage_1, op1f_letters_coverage_2 };

static void draw_text(const Window* w, i32 x, u32 y, u32 face, u16 colour, const u8* codes, u32 count) {
    // a glyph stands at most 64 px from its baseline: a text whose baseline is farther from the window is left out
    u32 lo = w->top > 64u ? w->top - 64u : 0u;
    if (y < lo || y - lo > (u32)TALL + 128u) return;
    i32 base = (i32)(y - lo) - (i32)(w->top - lo);              // the baseline's row in the window
    const Op1fLetter* glyphs = FACE[face];
    const u8* cover = COVERAGE[face];
    i32 pen = x;
    for (u32 n = 0; n < count; ++n) {
        if (pen >= (i32)WIDE + (i32)GLYPH_LEFT_MOST) break;         // every glyph on stands right of the window
        u32 code = codes[n];
        if (code < (u32)OP1F_LETTERS_FIRST) continue;
        const Op1fLetter* g = &glyphs[code - (u32)OP1F_LETTERS_FIRST];
        u32 stride = ((u32)g->w + 1u) >> 1;
        i32 left = pen + g->left, row0 = base - g->top;
        // the glyph's rows and columns cut to the window before they are walked
        i32 j0 = row0 < 0 ? -row0 : 0, j1 = (i32)TALL - row0, i0 = left < 0 ? -left : 0, i1 = (i32)WIDE - left;
        if (j1 > (i32)g->h) j1 = (i32)g->h;
        if (i1 > (i32)g->w) i1 = (i32)g->w;
        for (i32 j = j0; j < j1; ++j) {
            const u8* line = cover + g->at + (u32)j * stride;
            for (i32 i = i0; i < i1; ++i) {
                u32 b = line[(u32)i >> 1];
                mix_row(w, left + i, row0 + j, colour, ((u32)i & 1u) ? (b & 15u) : (b >> 4));
            }
        }
        pen += g->advance;
    }
}

// The window's rows a stretch [y0, y1) of the layout covers, as [*a, *b) of rows; 0 when none.
static int rows_of(const Window* w, u32 y0, u32 y1, u32* a, u32* b) {
    u32 lo = y0 > w->top ? y0 : w->top;
    u32 hi = y1;
    if (w->top <= 0xffffffffu - (u32)TALL && hi > w->top + (u32)TALL) hi = w->top + (u32)TALL;
    if (lo >= hi) return 0;
    *a = lo - w->top;
    *b = hi - w->top;
    return 1;
}

static void draw_frame(const Window* w, u32 x0, u32 y0, u32 x1, u32 y1, u32 r, u16 c) {
    if (x1 <= x0 || y1 <= y0) return;
    u32 half_w = (x1 - x0) >> 1, half_h = (y1 - y0) >> 1;
    if (r > half_w) r = half_w;
    if (r > half_h) r = half_h;
    u32 xa = x0 + r, xb = x1 - r > (u32)WIDE ? (u32)WIDE : x1 - r;   // the edges' span cut to the window
    u32 a, b;
    if (rows_of(w, y0, y0 + 1u, &a, &b)) for (u32 x = xa; x < xb; ++x) put_row(w, (i32)x, a, c);
    if (rows_of(w, y1 - 1u, y1, &a, &b)) for (u32 x = xa; x < xb; ++x) put_row(w, (i32)x, a, c);
    if (rows_of(w, y0 + r, y1 - r, &a, &b))
        for (u32 row = a; row < b; ++row) { put_row(w, (i32)x0, row, c); put_row(w, (i32)x1 - 1, row, c); }
    if (!rows_of(w, y0, y1, &a, &b)) return;                        // the corners lie outside the window
    for (u32 i = 0; i < r; ++i)
        for (u32 j = 0; j < r; ++j) {
            i32 di = (i32)(2u * r - 2u * i - 1u), dj = (i32)(2u * r - 2u * j - 1u);
            u32 d = (u32)(di * di + dj * dj), in = 4u * (r - 1u) * (r - 1u), out = 4u * r * r;
            if (d < in || d >= out) continue;
            put(w, (i32)(x0 + i), y0 + j, c);
            put(w, (i32)(x1 - 1u - i), y0 + j, c);
            put(w, (i32)(x0 + i), y1 - 1u - j, c);
            put(w, (i32)(x1 - 1u - i), y1 - 1u - j, c);
        }
}

static void draw_dot(const Window* w, i32 cx, u32 cy, i32 r, u16 c) {
    u32 a, b;                                                    // the dot's rows and columns cut to the window first
    u32 from = cy > (u32)r ? cy - (u32)r : 0u, to = cy + (u32)r + 1u;
    if (to < cy || !rows_of(w, from, to, &a, &b)) return;
    i32 dx0 = cx - r < 0 ? -cx : -r, dx1 = cx + r >= (i32)WIDE ? (i32)WIDE - 1 - cx : r;
    for (u32 row = a; row < b; ++row) {
        i32 dy = (i32)(w->top + row - cy);
        for (i32 dx = dx0; dx <= dx1; ++dx)
            if (dx * dx + dy * dy <= r * r + r) put_row(w, cx + dx, row, c);
    }
}

// One row of a picture (its row starts from `data`, a row's pieces), its pixels from x on, at a row of the window;
// only the pixels from `from` to `to` of the row (the cover's middle).
static void picture_row(const u8* data, u32 j, u32 pw, i32 x, u32 from, u32 to, u16* out_fb, const Window* w, u32 row) {
    const u8* p = data + load32(data + 4u * j);
    u32 i = 0;
    while (i < pw) {
        u32 c = *p++;
        if (c < 128u) {
            for (u32 k = 0; k < c; ++k, p += 2, ++i)
                if (i >= from && i < to) {
                    u16 v = (u16)load16(p);
                    if (w) put_row(w, x + (i32)(i - from), row, v);
                    else if (x + (i32)(i - from) >= 0 && x + (i32)(i - from) < (i32)WIDE) out_fb[((u32)(LAST_X - (x + (i32)(i - from))) << 8) + row] = v;
                }
        } else {
            u16 v = (u16)load16(p);
            p += 2;
            for (u32 k = 0; k < c - 126u; ++k, ++i)
                if (i >= from && i < to) {
                    if (w) put_row(w, x + (i32)(i - from), row, v);
                    else if (x + (i32)(i - from) >= 0 && x + (i32)(i - from) < (i32)WIDE) out_fb[((u32)(LAST_X - (x + (i32)(i - from))) << 8) + row] = v;
                }
        }
    }
}

// The window whose top is `top` px down the layout of a notes file that passed `refused`: black, then every op in
// its order, as the model's `draw`.
static void draw_window(u16* px, const u8* d, u32 top) {
    for (u32 i = 0; i < (u32)WIDE * (u32)TALL; ++i) px[i] = 0;
    Window win = { px, top };
    const Window* w = &win;
    u32 ops_at = load32(d + 24), stop = ops_at + load32(d + 28), table_at = load32(d + 32);
    u32 p = ops_at;
    while (p < stop) {
        u32 kind = d[p], n = d[p + 1];
        const u8* b = d + p + 2;
        p += 2u + n;
        if (kind == 1u) {
            draw_text(w, (i32)load16(b), load32(b + 2), b[6], (u16)load16(b + 7), b + 9, n - 9u);
        } else if (kind == 2u) {
            u32 x0 = load16(b), x1 = load16(b + 2), y = load32(b + 4);
            u16 c = (u16)load16(b + 8);
            if (y >= top && y - top < (u32)TALL)
                for (u32 x = x0; x < x1 && x < (u32)WIDE; ++x) put_row(w, (i32)x, y - top, c);
        } else if (kind == 3u) {
            u32 x = load16(b), y0 = load32(b + 2), y1 = load32(b + 6), bw = b[10];
            u16 c = (u16)load16(b + 11);
            u32 ra, rb;
            if (x + bw > (u32)WIDE) bw = x < (u32)WIDE ? (u32)WIDE - x : 0u;   // its columns cut to the window
            if (rows_of(w, y0, y1, &ra, &rb))
                for (u32 i = 0; i < bw; ++i) {
                    u16* at = w->px + (u32)(LAST_X - (i32)(x + i)) * (u32)TALL;
                    for (u32 row = ra; row < rb; ++row) at[row] = c;
                }
        } else if (kind == 4u) {
            draw_frame(w, load16(b), load32(b + 2), load16(b + 6), load32(b + 8), b[12], (u16)load16(b + 13));
        } else if (kind == 5u) {
            draw_dot(w, (i32)load16(b), load32(b + 2), (i32)b[6], (u16)load16(b + 7));
        } else if (kind == 6u) {
            u32 x = load16(b), y = load32(b + 2);
            const u8* t = d + table_at + 12u * b[6];
            u32 pw = load16(t), ph = load16(t + 2);
            const u8* data = d + load32(t + 4);
            u32 ra, rb;                                           // its rows cut to the window
            if (y + ph >= y && rows_of(w, y, y + ph, &ra, &rb))
                for (u32 row = ra; row < rb; ++row) picture_row(data, top + row - y, pw, (i32)x, 0u, pw, 0, w, row);
        }
    }
}

// ---------------------------------------------------------------- pure: the place

// The deepest place: the last window ends at the layout's height.
static i32 deepest(u32 height) {
    if (height > (u32)HEIGHT_MOST) height = (u32)HEIGHT_MOST;
    return height > (u32)TALL ? (i32)(height - (u32)TALL) : 0;
}
static i32 clamp(i32 place, u32 height) {
    if (place < 0) return 0;
    i32 most = deepest(height);
    return place > most ? most : place;
}
static i32 chapter_top(const u8* d, u32 i, u32 height) {
    u32 top = load32(d + HEAD + CHAPTER * i);
    return clamp(top > (u32)HEIGHT_MOST ? (i32)HEIGHT_MOST : (i32)top, height);
}
// T1: the last chapter whose top lies above the place; the first screen when none does (or from the first screen).
static i32 chapter_before(const u8* d, i32 place, u32 height) {
    if (place < 0) return FIRST_SCREEN;
    u32 chapters = d[18];
    i32 found = FIRST_SCREEN;
    for (u32 i = 0; i < chapters; ++i) {
        i32 t = chapter_top(d, i, height);
        if (t < place && t > found) found = t;
    }
    return found;
}
// T4: the first chapter whose top lies below the place (from the first screen: the first chapter's); the place as it
// was when none does.
static i32 chapter_after(const u8* d, i32 place, u32 height) {
    u32 chapters = d[18];
    i32 found = -2;
    for (u32 i = 0; i < chapters; ++i) {
        i32 t = chapter_top(d, i, height);
        if (t > place && (found == -2 || t < found)) found = t;
    }
    return found == -2 ? place : found;
}
// A move by `px` (a turn's steps, PG DN, PG UP): from the first screen down to the layout's top; up from the top, the
// first screen.
static i32 moved(i32 place, i32 px, u32 height) {
    if (px == 0) return place;
    if (place < 0) return px > 0 ? 0 : FIRST_SCREEN;
    if (px < 0 && place == 0) return FIRST_SCREEN;
    return clamp(place + px, height);
}

// Whether a reading under way goes on (and a manual read whole opens): not while another unit's top page is asked for or
// up (`others_up`: the door's word), not after a screen key was pressed since it began (`keys_then`, `keys_now`: the
// shortcut's count of them), not when it was asked from PACKS and PACKS is not up any more.
static int reading_goes_on(u32 others_up, u32 keys_then, u32 keys_now, u32 from_packs, u32 packs_open) {
    if (others_up) return 0;
    if (keys_now != keys_then) return 0;
    if (from_packs && !packs_open) return 0;
    return 1;
}

// The ochre press: the page handed to PACKS only when PACKS will open (not while the door is busy); else it closes.
static int back_now(u32 others_up) { return others_up ? 0 : 1; }
// A frame after the page was handed to PACKS: 1 when it is still the top page (PACKS did not open), to be closed.
static int left_up(u32 handed, u32 still_ours) { return handed && still_ours ? 1 : 0; }

// The scroll mark: the thumb's first row and its rows for a window at `place` of a layout `height` tall.
static void thumb(i32 place, u32 height, u32* from, u32* rows) {
    if (height <= (u32)TALL || place < 0) { *from = 0; *rows = (u32)TALL; return; }
    if (height > (u32)HEIGHT_MOST) height = (u32)HEIGHT_MOST;
    u32 r = udiv((u32)TALL * (u32)TALL, height);
    if (r < 8u) r = 8u;
    if (r > (u32)TALL) r = (u32)TALL;
    u32 room = (u32)TALL - r, depth = height - (u32)TALL, at = (u32)place;
    // place * room / depth: room is below 224, so the product fits while the place is below 2^24; deeper, in 256ths
    u32 f = at < (1u << 24) ? udiv(at * room, depth) : udiv((at >> 8) * room, depth >> 8);
    *from = f > room ? room : f;
    *rows = r;
}

// The window copied onto a frame (480 columns of 256 pixels, the column of x = 479 first), with the scroll mark.
static void show_window(u16* fb, const u16* window, i32 place, u32 height, u16 track, u16 lit) {
    for (u32 col = 0; col < (u32)WIDE; ++col) {
        u16* to = fb + (col << 8);
        const u16* from = window + col * (u32)TALL;
        for (u32 j = 0; j < (u32)TALL; ++j) to[j] = from[j];
    }
    u32 a, n;
    thumb(place, height, &a, &n);
    for (u32 x = MARK_X; x < (u32)MARK_X + (u32)MARK_W; ++x) {
        u16* to = fb + ((u32)(LAST_X - (i32)x) << 8);
        for (u32 j = 0; j < (u32)TALL; ++j) to[j] = j >= a && j < a + n ? lit : track;
    }
}

}  // namespace reader

#ifndef OP1F_HOST
// ---------------------------------------------------------------- the unit

using namespace reader;

extern "C" int op1f_paint_text_base(void* canvas, int x, int y, const char* text, unsigned colour, int scale) OP1F_NAMED("op1f_paint_text_base");
extern "C" void* op1f_base_picture(const char* name) OP1F_NAMED("op1f_base_picture");
extern "C" int op1f_text_base_set(void* document, const char* part, const char* text, int width, unsigned align) OP1F_NAMED("op1f_text_base_set");
extern "C" void op1f_top_open(void* document, int (*keys)(const Op1fInput* e)) OP1F_NAMED("op1f_top_open");
extern "C" unsigned op1f_top_is(void* document) OP1F_NAMED("op1f_top_is");
extern "C" void op1f_top_close_of(void* document) OP1F_NAMED("op1f_top_close_of");
extern "C" int op1f_memory_more(unsigned bytes, unsigned align, const char* whose) OP1F_NAMED("op1f_memory_more");
extern "C" void* op1f_memory_block(int handle) OP1F_NAMED("op1f_memory_block");
extern "C" int op1f_memory_less(int handle, const char* whose) OP1F_NAMED("op1f_memory_less");

static const char LOG_FILE[] = "../src/main/op1f_reader.cpp";
static const char WHOSE[] = "the manual reader";
static const char CANNOT[] = "THIS MANUAL CANNOT BE READ";
static const char AGAIN[] = "SEND THE MANUALS AGAIN FROM THE INSTALL PAGE";
static const char OPENING[] = "OPENING THE MANUAL...";
enum { SLICE = 65536, PLACES_KEPT = 16, KNOB_BLUE = 0, KNOB_OCHRE = 1, KNOB_GREY = 2, KNOB_RED = 3, KEY_T1 = 6, KEY_T2 = 7,
       KEY_T3 = 8, KEY_T4 = 9, CLICK0 = 54, STEP_SHIFT = 12, KEY_TAKEN = 0, KEY_CLOSES = 1, KEY_PASSES = 2, KEY_SHIFT = 38,
       TITLE_Y = 30, TITLE_H = 30, CHAPTERS_Y = 64, COVER_TOP = 78, LEGEND_Y = 184, PILL_Y = 201, PILL_H = 21, PILL_W = 74,
       FLASH_MS = 1000, FLASH_RIGHT = 468, FLASH_Y = 4 };
enum { R_IDLE = 0, R_BLOCK = 1, R_READING = 2 };

#define C(r, g, b) ((u16)OP1F_COLOUR(r, g, b))
static const u16 BLUE = C(0x3c, 0x60, 0x87), BLUE_L = C(0x4c, 0x7d, 0xa8);
static const u16 OCHRE = C(0x8a, 0x65, 0x3c), OCHRE_L = C(0xad, 0x89, 0x59);
static const u16 GREY = C(0xa2, 0xa4, 0xa6), GREY_L = C(0xcd, 0xd0, 0xc2), GREY_D = C(0x5b, 0x66, 0x70);
static const u16 RED = C(0xe5, 0x28, 0x17), WHITE = C(0xff, 0xff, 0xff), TRACK = C(0x26, 0x2c, 0x31), BLACK = 0;

struct Counts { volatile u32 t1, t2, t3, t4, scroll, ochre_click, grey_click, grey_turn; };
struct Kept { char name[NAME_ROOM]; i32 place; u32 used; };

static struct {
    // asked from the frame work of PACKS, or of the next units
    u32 asked, asked_from_packs, asked_index, asked_keys;
    i32 asked_place;
    char asked_name[NAME_ROOM];
    volatile u32 close_asked;
    // the reading
    u32 state, from_packs, index, size, got;
    i32 start_place;
    int handle;
    u32 room;
    u8* block;                       // the window (CACHE_BYTES), then the file
    char name[NAME_ROOM];
    char path[OP1F_PACKS_PATH];
    // the note PACKS shows for a pack whose manual did not open
    char note_name[NAME_ROOM];
    const char* note;
    // the page
    u32 open, height, cached, cache_ok;
    i32 place, cached_place;
    void* document;
    Counts k;
    u32 t1_t, t2_t, t3_t, t4_t, scroll_t, ochre_t, grey_t, grey_turn_t;
    i32 scroll_raw, grey_raw;
    u32 clock;
    Kept kept[PLACES_KEPT];
    u32 switching;                   // another manual asked over this one: the top page stays up meanwhile
    u32 keys_then;                   // the shortcut's count of screen keys when the reading began
    u32 handed;                      // the page was handed to PACKS at the last frame work
    char flash[40];                  // the small line at the top right (a pin, the grey turn), until flash_until
    u32 flash_until, flash_waits;    // flash_waits: shown from the next manual's opening
} r;

static u8* file_bytes() { return r.block + CACHE_BYTES; }
static u16* window_px() { return (u16*)r.block; }

// ---------------------------------------------------------------- the places kept

static Kept* kept_of(const char* name) {
    for (u32 i = 0; i < (u32)PLACES_KEPT; ++i) if (r.kept[i].name[0] && same_name(r.kept[i].name, name)) return &r.kept[i];
    return 0;
}
static void keep_place(const char* name, i32 place) {
    Kept* k = kept_of(name);
    if (!k) {
        k = &r.kept[0];
        for (u32 i = 0; i < (u32)PLACES_KEPT; ++i) {
            if (!r.kept[i].name[0]) { k = &r.kept[i]; break; }
            if (r.kept[i].used < k->used) k = &r.kept[i];
        }
        copy_name(k->name, name);
    }
    k->place = place;
    k->used = ++r.clock;
}

// ---------------------------------------------------------------- the texts of the picture

enum { P_T = 0, P_PILL = 1, PLACES = 5, SAID = 24 };
static const char* const PLACE[PLACES] = { "rd_t", "rd_p0", "rd_p1", "rd_p2", "rd_p3" };
static const char PILLS[] = "prev\0pg dn\0pg up\0next";                    // the four words in one run, each right after the last
static const char* const PILL[4] = { PILLS, PILLS + 5, PILLS + 11, PILLS + 17 };
static char said[PLACES][SAID];
static void say(u32 place, const char* text) {
    char* was = said[place];
    u32 i = 0;
    while (text[i] && was[i] == text[i]) ++i;
    if (text[i] == 0 && was[i] == 0) return;
    u32 n = 0;
    while (text[n] && n < (u32)SAID - 1u) { was[n] = text[n]; ++n; }
    was[n] = 0;
    op1f_text_base_set(r.document, PLACE[place], was, place == (u32)P_T ? 440 : 70, (u32)OP1F_CENTRE);
}
static void say_none() { for (u32 i = 0; i < (u32)PLACES; ++i) say(i, ""); }

// ---------------------------------------------------------------- what PACKS and the next units call

extern "C" void packs_open_manual(unsigned index) {
    const char* name = op1f_packs_name(index);
    if (!name) return;
    Kept* k = kept_of(name);
    copy_name(r.asked_name, name);
    r.asked_place = k ? k->place : FIRST_SCREEN;
    r.asked_from_packs = 1;
    r.asked_index = index;
    r.asked_keys = op1f_manuals_screen_keys();
    r.asked = 1;
}
extern "C" void op1f_reader_open(const char* name, int place) {
    if (!name || !name[0]) return;
    copy_name(r.asked_name, name);
    r.asked_place = place < 0 ? FIRST_SCREEN : place;
    r.asked_from_packs = 0;
    r.asked_index = 0xffffffffu;
    r.asked_keys = op1f_manuals_screen_keys();
    r.asked = 1;
}
extern "C" void op1f_reader_keep(const char* name, int place) {
    if (name && name[0]) keep_place(name, place < 0 ? FIRST_SCREEN : place);
}
extern "C" int op1f_reader_kept(const char* name) {
    Kept* k = name ? kept_of(name) : 0;
    return k ? k->place : FIRST_SCREEN;
}
extern "C" int op1f_reader_is_open() { return r.open ? 1 : 0; }
extern "C" const char* op1f_reader_name() { return r.open ? r.name : 0; }
extern "C" int op1f_reader_place() { return r.open ? r.place : FIRST_SCREEN; }
extern "C" void op1f_reader_close() { r.close_asked = 1; }
extern "C" const char* op1f_reader_note(const char* name) {
    if (!name) return 0;
    if (r.state != (u32)R_IDLE && r.from_packs && same_name(r.name, name)) return OPENING;
    return r.note && same_name(r.note_name, name) ? r.note : 0;
}

// ---------------------------------------------------------------- the keys (the key thread: counts only)

static int key_route(u32 what, u32 key) {
    if (what != (u32)OP1F_DOWN && what != (u32)OP1F_DOWN_SHIFT) return KEY_TAKEN;
    if ((key >= 1u && key <= 5u) || key == 21u || key == 44u) return KEY_CLOSES;
    return key == (u32)KEY_SHIFT ? KEY_PASSES : KEY_TAKEN;
}
static int keys(const Op1fInput* e) {
    int route = key_route(e->what, e->key);
    if (route == KEY_CLOSES) op1f_top_close_of(r.document);     // the page closes and the key goes on to the unit
    if (route != KEY_TAKEN) return 0;
    Counts* k = &r.k;
    if (e->what == (u32)OP1F_TURN) {
        if (e->key == (u32)KNOB_BLUE || e->key == (u32)KNOB_RED) k->scroll = k->scroll + (u32)e->turn;
        else if (e->key == (u32)KNOB_GREY) k->grey_turn = k->grey_turn + (u32)e->turn;
    } else if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) {
        if (e->key == (u32)KEY_T1) k->t1 = k->t1 + 1u;
        else if (e->key == (u32)KEY_T2) k->t2 = k->t2 + 1u;
        else if (e->key == (u32)KEY_T3) k->t3 = k->t3 + 1u;
        else if (e->key == (u32)KEY_T4) k->t4 = k->t4 + 1u;
        else if (e->key == (u32)(CLICK0 + KNOB_OCHRE)) k->ochre_click = k->ochre_click + 1u;
        else if (e->key == (u32)(CLICK0 + KNOB_GREY)) k->grey_click = k->grey_click + 1u;
    }
    return 1;
}
static int steps(i32* raw, u32 counted, u32* taken) {
    *raw += (i32)(counted - *taken);
    *taken = counted;
    i32 st = *raw >= 0 ? *raw >> STEP_SHIFT : -((-*raw) >> STEP_SHIFT);
    *raw -= st * (1 << STEP_SHIFT);
    return st;
}

// ---------------------------------------------------------------- painting (the frame: 480 columns of 256 pixels)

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
// The picture's white text on black, in a rectangle, made `colour` on `ground` (as PACKS does).
static void recolour(u16* fb, int x, int y, int w, int h, u16 colour, u16 ground) {
    if (x < 0) { w += x; x = 0; }
    if (x + w > WIDE) w = WIDE - x;
    if (y + h > TALL) h = TALL - y;
    int cr = colour >> 11, cg = (colour >> 5) & 63, cb = colour & 31, gr = ground >> 11, gg = (ground >> 5) & 63, gb = ground & 31;
    for (int cx = x; cx < x + w; ++cx) {
        u16* at = fb + (((u32)(LAST_X - cx)) << 8) + (u32)y;
        for (int j = 0; j < h; ++j) {
            int c = (at[j] >> 5) & 63;
            c += c >> 5;
            int rr = gr + (((cr - gr) * c) >> 6), g = gg + (((cg - gg) * c) >> 6), b = gb + (((cb - gb) * c) >> 6);
            at[j] = (u16)((rr << 11) | (g << 5) | b);
        }
    }
}
static int text(u16* fb, int x, int y, const char* t, u16 colour) { return op1f_paint_text_base(fb, x, y, t, colour, 1); }
static int text_width(const char* t) { int n = 0; while (t[n]) ++n; return n ? n * 6 - 1 : 0; }
static void dot(u16* fb, int x, int y, u16 colour) { fill(fb, x + 1, y, 3, 5, colour); fill(fb, x, y + 1, 5, 3, colour); }
// A pill over a key: its word (the picture's, white on black) made light on the key's colour, its ends round.
static void pill(u16* fb, int x, u16 colour) {
    recolour(fb, x, PILL_Y, PILL_W, PILL_H, WHITE, colour);
    int rad = PILL_H >> 1;                                       // ends of a half circle: the rows outside it black again
    for (int i = 0; i < rad; ++i) {
        int dx = rad - i;                                        // from the end's centre, in half pixels' sense
        for (int j = 0; j < PILL_H; ++j) {
            int dy = 2 * j - (PILL_H - 1);                       // twice the distance from the middle row
            if (4 * dx * dx - 4 * dx + dy * dy > 4 * rad * rad) {
                fill(fb, x + i, PILL_Y + j, 1, 1, BLACK);
                fill(fb, x + PILL_W - 1 - i, PILL_Y + j, 1, 1, BLACK);
            }
        }
    }
}
static void paint_first(u16* fb) {
    const u8* d = file_bytes();
    recolour(fb, 0, TITLE_Y, WIDE, TITLE_H, GREY_L, BLACK);
    char t[40];
    char* tend = t + sizeof t - 1u;
    u32 chapters = d[18];
    add_s(add_u(add_s(t, tend, "MANUAL - "), tend, chapters), tend, chapters == 1u ? " CHAPTER" : " CHAPTERS");
    text(fb, 240 - (text_width(t) >> 1), CHAPTERS_Y, t, GREY);
    u32 cover = d[36];
    if (cover != 0xffu) {
        const u8* e = d + load32(d + 32) + 12u * cover;
        u32 pw = load16(e), ph = load16(e + 2);
        const u8* data = d + load32(e + 4);
        u32 w = pw > (u32)COVER_W ? (u32)COVER_W : pw, h = ph > (u32)COVER_H ? (u32)COVER_H : ph;
        u32 from_x = (pw - w) >> 1, from_y = (ph - h) >> 1;       // a larger picture: its middle
        int x = 240 - (int)(w >> 1), y = COVER_TOP + (int)(((u32)COVER_H - h) >> 1);
        for (u32 j = 0; j < h; ++j) picture_row(data, from_y + j, pw, x, from_x, from_x + w, fb, 0, (u32)y + j);
    }
    static const char* const WORDS[3] = { "TURN: READ", "PRESS: BACK TO PACKS", "PRESS: PIN" };
    static const u16 DOT[3] = { BLUE, OCHRE, GREY };
    static const u16 INK[3] = { BLUE_L, OCHRE_L, GREY_L };
    int wide = 0;
    for (u32 i = 0; i < 3u; ++i) wide += 8 + text_width(WORDS[i]) + (i < 2u ? 22 : 0);
    int x = 240 - (wide >> 1);
    for (u32 i = 0; i < 3u; ++i) {
        dot(fb, x, LEGEND_Y + 1, DOT[i]);
        x += 8 + text(fb, x + 8, LEGEND_Y, WORDS[i], INK[i]) + 22;
    }
    static const int PILL_X[4] = { 0, 135, 270, 405 };
    static const u16 PILL_C[4] = { BLUE, OCHRE, GREY, RED };
    for (u32 i = 0; i < 4u; ++i) pill(fb, PILL_X[i], PILL_C[i]);
}

// ---------------------------------------------------------------- the reading (the display thread)

static void note_for(const char* name, const char* note) { copy_name(r.note_name, name); r.note = note; }
// No descriptor is held from one frame to the next (each slice opens, seeks, reads and closes): nothing to close here.
static void stop_reading() { r.state = R_IDLE; }
// A reading under way dropped without a note: another page took the top place, or a screen key was pressed.
static void drop_reading(const char* why) {
    op1f_log(3, LOG_FILE, 7, "reader: the reading of the manual of '%s' is dropped: %s", r.name, why);
    stop_reading();
    if (r.switching) { r.switching = 0; r.flash_waits = 0; op1f_top_close_of(r.document); }   // only while the top page is ours
}
static int goes_on() {
    return reading_goes_on(op1f_door_installing != 0 ? 1u : 0u, r.keys_then, op1f_manuals_screen_keys(), r.from_packs, (u32)op1f_packs_is_open());
}
static int path_of(const char* name, char* out) {
    static const char FOLDER[] = "user/pf/manuals/", TAIL[] = ".ofn";
    u32 n = 0;
    while (name[n]) { if (name[n] == '/' || name[n] == '\\' || name[n] == '.') return 0; ++n; }
    if (!n || n + sizeof FOLDER + sizeof TAIL > (u32)OP1F_PACKS_PATH) return 0;
    char* end = out + OP1F_PACKS_PATH - 1;
    add_s(add_s(add_s(out, end, FOLDER), end, name), end, TAIL);
    return 1;
}
static void refuse(const char* note, const char* why) {
    op1f_log(2, LOG_FILE, 1, "reader: the manual of '%s' is not shown: %s", r.name, why);
    stop_reading();
    note_for(r.name, note);
    if (r.switching) { r.switching = 0; r.flash_waits = 0; op1f_top_close_of(r.document); }   // the page kept up for it goes
}

static void start_reading() {
    r.asked = 0;
    stop_reading();
    if (r.open) {                                                // another manual over this one: the block is read anew,
        r.open = 0;                                              // the top page kept up (no flash of the screen under it)
        keep_place(r.name, r.place);
        say_none();
        r.switching = op1f_top_is(r.document) != 0 ? 1u : 0u;
    }
    copy_name(r.name, r.asked_name);
    r.from_packs = r.asked_from_packs;
    r.index = r.asked_index;
    r.start_place = r.asked_place;
    r.note = 0;
    r.keys_then = r.asked_keys;
    if (!path_of(r.name, r.path)) { refuse(CANNOT, "its name makes no path"); return; }
    if (B85_DISK_OPEN != 0) { refuse(CANNOT, "the disk mode is open"); return; }      // nothing asked of the disk then
    if (!goes_on()) { drop_reading("another page is up, or a screen key was pressed"); return; }
    int size = B85_FILE_SIZE(r.path);
    if (size < 0) { refuse(CANNOT, "no notes file"); return; }
    if (size > (int)MOST || size < (int)HEAD) { refuse(CANNOT, "the file's size is out of form"); return; }
    r.size = (u32)size;
    r.got = 0;
    u32 need = (u32)CACHE_BYTES + ((r.size + 3u) & ~3u);
    if (r.handle <= 0 || r.room < need) {
        if (r.handle > 0) op1f_memory_less(r.handle, WHOSE);
        r.handle = op1f_memory_more(need, 4u, WHOSE);
        r.room = r.handle > 0 ? need : 0u;
        if (r.handle <= 0) { r.handle = 0; refuse(CANNOT, "no working memory"); return; }
    }
    r.state = R_BLOCK;
}

static void open_page();

static void go_on_reading() {
    if (B85_DISK_OPEN != 0) { refuse(CANNOT, "the disk mode opened"); return; }
    if (!goes_on()) { drop_reading("another page is up, or a screen key was pressed"); return; }
    if (r.state == (u32)R_BLOCK) {
        r.block = (u8*)op1f_memory_block(r.handle);
        if (!r.block) return;                                    // cleared over the frames
        r.cache_ok = 0;
        r.state = R_READING;
        return;
    }
    // a slice a frame: the file opened, the place sought, the slice read and the file closed in this frame's work
    u32 want = r.size - r.got > (u32)SLICE ? (u32)SLICE : r.size - r.got;
    int fd = B85_FILE_OPEN(r.path, B85_READ_MODE);
    if (fd < 0) { refuse(CANNOT, "the file does not open"); return; }
    int at = r.got ? B85_FILE_SEEK(fd, r.got, 0u, 0) : 0;
    int got = at == (int)r.got ? B85_FILE_READ(file_bytes() + r.got, 1, (int)want, fd) : -1;
    B85_FILE_CLOSE(fd);
    if (got <= 0) { refuse(CANNOT, at == (int)r.got ? "the file ends before its size" : "its place could not be sought"); return; }
    r.got += (u32)got;
    if (r.got < r.size) return;
    r.state = R_IDLE;
    const u8* d = file_bytes();
    const char* why = refused(d, r.size);
    if (why) { refuse(CANNOT, why); return; }
    if (load16(d + 6) != (u32)OP1F_LETTERS_VERSION) { refuse(AGAIN, "it was laid out for other letters"); return; }
    if (load32(d + 28) == 0 || load32(d + 20) == 0) { refuse(CANNOT, "the file holds no manual"); return; }
    if (!goes_on()) {                                            // PACKS left, another page up, a screen key: nothing opens
        if (r.switching) { r.switching = 0; r.flash_waits = 0; op1f_top_close_of(r.document); }
        op1f_log(3, LOG_FILE, 7, "reader: the manual of '%s' is read but not opened: another page is up, PACKS was left or a screen key was pressed", r.name);
        return;
    }
    op1f_log(3, LOG_FILE, 2, "reader: the manual of '%s' is read, %u bytes, %u chapters, %u px", r.name, r.size, (u32)d[18], load32(d + 20));
    open_page();
}

static void open_page() {
    if (!r.document) r.document = op1f_base_picture("reader.svg");
    if (!r.document) { op1f_log(1, LOG_FILE, 3, "reader: the picture reader.svg was not made"); return; }
    const u8* d = file_bytes();
    r.height = load32(d + 20);
    if (r.index == 0xffffffffu) {                                // opened by name: its row of PACKS, for the pin
        int n = op1f_packs_count();
        for (int i = 0; i < n; ++i) { const char* s = op1f_packs_name((unsigned)i); if (s && same_name(s, r.name)) { r.index = (u32)i; break; } }
    }
    r.place = r.start_place < 0 ? FIRST_SCREEN : clamp(r.start_place, r.height);
    for (u32 i = 0; i < (u32)PLACES; ++i) { said[i][0] = (char)1; said[i][1] = 0; }
    r.t1_t = r.k.t1; r.t2_t = r.k.t2; r.t3_t = r.k.t3; r.t4_t = r.k.t4; r.scroll_t = r.k.scroll; r.ochre_t = r.k.ochre_click; r.grey_t = r.k.grey_click;
    r.grey_turn_t = r.k.grey_turn;
    r.scroll_raw = 0;
    r.grey_raw = 0;
    r.close_asked = 0;
    r.cache_ok = 0;
    r.open = 1;
    r.switching = 0;
    if (r.flash_waits) { r.flash_waits = 0; r.flash_until = op1f_ms() + (u32)FLASH_MS; }
    else r.flash_until = op1f_ms();
    keep_place(r.name, r.place);
    op1f_top_open(r.document, keys);
    op1f_log(3, LOG_FILE, 4, "reader: the manual of '%s' opens at %d", r.name, r.place);
}

static void close_page(int back_to_packs) {
    r.open = 0;
    keep_place(r.name, r.place);
    say_none();
    // PACKS takes the top page in this same frame; while the door is busy it will not open, and this page goes itself
    if (back_to_packs && back_now(op1f_door_installing != 0 ? 1u : 0u)) { op1f_packs_back(); r.handed = 1; }
    else op1f_top_close_of(r.document);
    op1f_log(3, LOG_FILE, 5, "reader: the manual of '%s' closes at %d%s", r.name, r.place, back_to_packs ? ", back to PACKS" : "");
}

// Once a frame, from PACKS's frame work (op1f_packs_frame), before it.
extern "C" void op1f_reader_frame(u16* fb) {
    if (r.handed) {                                              // handed to PACKS: when PACKS did not take the top page
        r.handed = 0;                                            // after all, this page is not left up unpainted
        if (left_up(1u, op1f_top_is(r.document) != 0 ? 1u : 0u)) {
            op1f_top_close_of(r.document);
            op1f_log(2, LOG_FILE, 8, "reader: PACKS did not open: the manual's page closes");
        }
    }
    if (r.asked) start_reading();
    if (r.state != (u32)R_IDLE) go_on_reading();
    if (!r.open) return;
    u32 top = op1f_top_is(r.document);
    if (top == 0) {                                              // a screen key, the door, another page
        r.open = 0;
        keep_place(r.name, r.place);
        say_none();
        op1f_log(3, LOG_FILE, 6, "reader: the manual of '%s' is closed at %d", r.name, r.place);
        return;
    }
    if (r.close_asked) { r.close_asked = 0; close_page(0); return; }
    if (r.k.ochre_click != r.ochre_t) { r.ochre_t = r.k.ochre_click; close_page(1); return; }
    if (r.k.grey_click != r.grey_t) {                            // a pin put on or taken off, said for a second
        r.grey_t = r.k.grey_click;
        int now = op1f_manuals_pin(r.name, r.place);
        add_s(r.flash, r.flash + sizeof r.flash - 1u, now > 0 ? "PINNED" : now == 0 ? "NOT PINNED ANY MORE" : "16 MANUALS PINNED ALREADY");
        r.flash_until = op1f_ms() + (u32)FLASH_MS;
    }
    i32 g = steps(&r.grey_raw, r.k.grey_turn, &r.grey_turn_t);
    if (g) {                                                     // the next or the previous pinned manual, at its place
        int place = FIRST_SCREEN;
        unsigned rank = 0, there = 0;
        const char* name = op1f_manuals_pin_step(r.name, g, &place, &rank, &there);
        if (name) {
            char up_name[NAME_ROOM];
            u32 n = 0;
            for (; name[n] && n < (u32)NAME_ROOM - 1u; ++n) up_name[n] = name[n] >= 'a' && name[n] <= 'z' ? (char)(name[n] - 32) : name[n];
            up_name[n] = 0;
            pin_line(r.flash, sizeof r.flash, up_name, rank, there);
            if (same_name(name, r.name)) r.flash_until = op1f_ms() + (u32)FLASH_MS;   // the one pin: this manual stays
            else { r.flash_waits = 1; op1f_reader_open(name, place); }
        }
    }
    const u8* d = file_bytes();
    i32 place = r.place;
    while (r.k.t1 != r.t1_t) { ++r.t1_t; place = chapter_before(d, place, r.height); }
    while (r.k.t4 != r.t4_t) { ++r.t4_t; place = chapter_after(d, place, r.height); }
    while (r.k.t2 != r.t2_t) { ++r.t2_t; place = moved(place, PAGE_PX, r.height); }
    while (r.k.t3 != r.t3_t) { ++r.t3_t; place = moved(place, -(i32)PAGE_PX, r.height); }
    i32 st = steps(&r.scroll_raw, r.k.scroll, &r.scroll_t);
    if (st) place = moved(place, st * (i32)STEP_PX, r.height);
    if (place != r.place) { r.place = place; keep_place(r.name, place); }
    if (r.place < 0) {
        char t[NAME_ROOM];
        u32 n = 0;
        for (; r.name[n] && n < (u32)NAME_ROOM - 1u; ++n) t[n] = low(r.name[n]);   // the unit's own letters: capitals
        t[n] = 0;
        say(P_T, t);
        for (u32 i = 0; i < 4u; ++i) say(P_PILL + i, PILL[i]);
    } else say_none();
    if (top != 2u) return;                                       // only a frame drawn from this page
    if (r.place < 0) paint_first(fb);
    else {
        if (!r.cache_ok || r.cached_place != r.place) {
            draw_window(window_px(), d, (u32)r.place);
            r.cached_place = r.place;
            r.cache_ok = 1;
        }
        show_window(fb, window_px(), r.place, r.height, TRACK, GREY);
    }
    if ((int)(op1f_ms() - r.flash_until) < 0) {                  // the small line at the top right, on a black ground
        int w = text_width(r.flash);
        fill(fb, FLASH_RIGHT - w - 4, FLASH_Y - 3, w + 8, 13, BLACK);
        text(fb, FLASH_RIGHT - w, FLASH_Y, r.flash, OCHRE_L);
    }
}
#endif
