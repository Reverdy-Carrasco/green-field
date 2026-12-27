// open-field: a pack's manual laid out for the unit's own screen, and the notes file that carries it.
//
// The install page reads a pack's manual into a tree (manual.mjs: readManual) and draws it in a panel. For the unit it
// lays the same tree out as a column 480 px wide, in the letters built into the base (builder/unit-letters.json holds
// their advances; the base holds their glyphs, so both agree to the pixel), and writes the result as a notes file:
// the pack's facts, the chapters, the drawing as a list of plain ops (text, rule, bar, frame, dot, picture) and the
// pictures. The base reads the file and shows a window of it, 480 x 224; tools/unit_notes.py is the computer's model of
// that reader.
//
// Pure: no browser object, no Node API, no fetch. The same inputs give the same bytes, so the page can tell by a hash
// whether the unit already holds the file it would send.

import { readManual } from "./manual.mjs";

export const UNIT_MANUAL_LAYOUT = 1;              // the layout's version: part of the source's tag
export const NOTES_FORMAT = 1;
export const NOTES_LARGEST = 1048576;             // bytes: the unit refuses a larger file
export const NOTES_CHAPTERS_MOST = 25;
export const NOTES_PICTURES_MOST = 12;
export const NOTES_OPS_MOST = 32768;              // the unit refuses a file of more ops
export const BAR_TALLEST = 4096;                  // px: the unit refuses a taller bar (a long note's bar is several)
export const NOTES_CODES_MOST = 131072;           // the unit refuses a file whose text ops hold more codes in all

const HEAD = 256, CHAPTER = 32, FIRST = 0x20, COUNT = 224;
const WIDTH = 480;
const LEFT = 12, RIGHT = 462;                     // the text's room; the unit draws its scroll mark right of it
const PITCH = 19;                                 // px from a line's baseline to the next
const BASE = 14;                                  // a line's baseline below its top
const START = 8;                                  // the first line's top
const CHAPTER_ABOVE = 8;                          // a chapter's top is this far above its heading's line
const ITEM_GAP = 3;                               // between two items of a list, two rows of a table
const PICTURE_W = 240, PICTURE_H = 112;           // a manual's picture, inside a frame 1 px larger all round
const COVER_W = 160, COVER_H = 96;
const KEY_PAD = 4, KEY_RADIUS = 3;                // a key cap: its letters this far in from its frame
const DOT_ROOM = 11, DOT_RADIUS = 4;              // a knob's dot: its room in a line, its radius
const JOIN = 2;                                   // between a key cap or a dot and what touches it

const rgb = (r, g, b) => ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
const WHITE = rgb(206, 211, 198);                 // the text
const GREYER = rgb(150, 154, 146);                // a note's text, a fenced block, a table's heading row
const GREY = rgb(165, 166, 165);                  // a sub heading, the bullets, a picture's words
const RULE = rgb(90, 101, 115);                   // a chapter's rule, a picture's frame
const KEY_LINE = rgb(118, 122, 114);
const KEY_TEXT = rgb(190, 194, 182);
const OCHRE = rgb(140, 101, 57);                  // a note's bar
const LIGHT_OCHRE = rgb(173, 138, 90);            // the steps' numbers
const KNOB_COLOURS = { blue: rgb(57, 97, 132), ochre: OCHRE, grey: GREY, orange: rgb(231, 40, 16) };

// ---- the letters' codes ---------------------------------------------------------------------------------------------

// The codes 0x80 to 0x8B and what they stand for (tools/unit_letters.py: EXTRA).
const EXTRA = ["\u2192", "\u2190", "\u2191", "\u2193", "\u2022", "\u2026", "\u2013", "\u2014", "\u2018", "\u2019",
  "\u201c", "\u201d"];
const BULLET = 0x84;
const FOLD = { "\u2212": "-", "\u00a0": " ", "\u2009": " ", "\u202f": " ", "\u2010": "-", "\u2011": "-",
  "\u2264": "<=", "\u2265": ">=", "\u2032": "'", "\u2033": "\"", "\u266f": "#", "\u266d": "b" };

function codeOfChar(ch) {
  const c = ch.codePointAt(0);
  if ((c >= 0x20 && c <= 0x7e) || (c >= 0xa1 && c <= 0xff)) return c;
  const k = EXTRA.indexOf(ch);
  return k >= 0 ? 0x80 + k : -1;
}

// A text's characters as the letters' codes: a character that has none is folded to its plain form, or to `?`. The text
// is composed first (NFC), so an accent written as a separate mark joins its letter; a mark that joins none is dropped;
// a tab is a space.
export function codesOf(text) {
  const out = [];
  for (const ch of String(text ?? "").normalize("NFC").replace(/\t/g, " ")) {
    if (/^\p{M}$/u.test(ch)) continue;
    const folded = FOLD[ch] ?? ch;
    let whole = true;
    for (const f of folded) if (codeOfChar(f) < 0) whole = false;
    if (whole) { for (const f of folded) out.push(codeOfChar(f)); continue; }
    const plain = folded.normalize("NFKD").replace(/\p{M}/gu, "");
    if (!plain) { out.push(0x3f); continue; }
    for (const p of plain) { const c = codeOfChar(p); out.push(c < 0 ? 0x3f : c); }
  }
  return out;
}

function advances(letters) {
  if (!letters || !Array.isArray(letters.faces) || letters.faces.length !== 3) throw new Error("the letters' table has not three faces");
  return letters.faces.map((face) => {
    if (!Array.isArray(face.advance) || face.advance.length !== COUNT) throw new Error("a face of the letters' table has not 224 advances");
    return face.advance;
  });
}

function widthOf(adv, face, codes) {
  let w = 0;
  for (const c of codes) if (c >= FIRST) w += adv[face][c - FIRST];
  return w;
}

// ---- lines: runs into words, words into lines -------------------------------------------------------------------------

// A run of the tree into atoms: text in a face and a colour, a key cap, a knob's dot. A word is atoms with no space
// between them; the words of runs are what the lines are filled with.
function wordsOf(runs, adv, colour, face = 0) {
  const words = [];
  let word = [];
  const end = () => { if (word.length) words.push(word); word = []; };
  for (const run of runs) {
    if (run.t === "key") {
      const codes = codesOf(run.text);
      word.push({ a: "key", codes, w: widthOf(adv, 2, codes) + 2 * KEY_PAD });
      continue;
    }
    if (run.t === "knob") {
      word.push({ a: "dot", colour: KNOB_COLOURS[run.knob] ?? GREY, w: DOT_ROOM });
      // its word follows its dot, as one word
      const codes = codesOf(run.text);
      word.push({ a: "text", codes, face, colour, w: widthOf(adv, face, codes) });
      continue;
    }
    const f = run.t === "b" ? 1 : face;
    const parts = String(run.text).split(/( +)/);
    for (const part of parts) {
      if (!part) continue;
      if (part[0] === " ") { end(); continue; }
      const codes = codesOf(part);
      word.push({ a: "text", codes, face: f, colour, w: widthOf(adv, f, codes) });
    }
  }
  end();
  return words;
}

const gapBetween = (a, b) => (a && (a.a !== "text" || b.a !== "text") ? JOIN : 0);

function wordWidth(word) {
  let w = 0, prev = null;
  for (const a of word) { w += gapBetween(prev, a) + a.w; prev = a; }
  return w;
}

// An atom cut to at most `room` px: a text keeps its first codes, a key cap its first letters. [cut, rest or null].
function cutAtom(adv, atom, room) {
  if (atom.a === "dot") return [atom, null];
  const face = atom.a === "key" ? 2 : atom.face;
  const pad = atom.a === "key" ? 2 * KEY_PAD : 0;
  let w = pad, k = 0;
  while (k < atom.codes.length && w + adv[face][atom.codes[k] - FIRST] <= room) { w += adv[face][atom.codes[k] - FIRST]; k++; }
  if (k === 0) k = 1, w = pad + adv[face][atom.codes[0] - FIRST];
  const head = { ...atom, codes: atom.codes.slice(0, k), w };
  if (atom.a === "key" || k >= atom.codes.length) return [head, null];
  const codes = atom.codes.slice(k);
  return [head, { ...atom, codes, w: widthOf(adv, face, codes) }];
}

// Words into lines of placed atoms, [{x, atom}], the first line from `first`, the others from `x0`, none past `x1`.
// Lines break at whole words; a word wider than a line is cut where the line ends.
function linesOf(words, adv, first, x0, x1) {
  const lines = [];
  let line = [], x = first;
  const newLine = () => { lines.push(line); line = []; x = x0; };
  for (const word of words) {
    // the space before a word is the space of the face it begins in
    const space = adv[word[0].a === "text" ? word[0].face : 0][0];
    if (line.length) {
      if (x + space + wordWidth(word) <= x1) x += space;
      else newLine();
    }
    let prev = null;
    const queue = word.slice();
    while (queue.length) {
      const atom = queue.shift(), gap = gapBetween(prev, atom);
      if (x + gap + atom.w <= x1) { x += gap; line.push({ x, atom }); x += atom.w; prev = atom; continue; }
      // only a word wider than a whole line comes here: it is cut where the line ends
      const room = x1 - x - gap;
      // a dot or a key cap that does not fit starts a new line (a cap is cut only when it is wider than a whole line)
      if (line.length && (room < 8 || atom.a === "dot" || atom.a === "key")) { newLine(); prev = null; queue.unshift(atom); continue; }
      const [head, rest] = cutAtom(adv, atom, room);
      x += gap; line.push({ x, atom: head }); x += head.w; prev = head;
      if (rest) { newLine(); prev = null; queue.unshift(rest); }
    }
  }
  if (line.length) lines.push(line);
  return lines;
}

// ---- the layout ------------------------------------------------------------------------------------------------------

class Layout {
  constructor(adv, pictures, room) {
    this.adv = adv;
    this.ops = [];
    this.y = START;
    this.chapters = [];
    this.pictures = pictures && typeof pictures === "object" ? pictures : {};
    this.room = room;
    this.used = [];                               // the pictures given an index, in order: {path, picture}
  }

  text(x, y, face, colour, codes) {
    for (let k = 0; k < codes.length; k += 246) this.ops.push({ kind: "text", x, y, face, colour, codes: codes.slice(k, k + 246) });
  }

  // One line of placed atoms, its top at `top`: texts of one face and colour that follow each other with a space
  // between them are one op.
  line(placed, top) {
    const base = top + BASE, adv = this.adv;
    let run = null;
    const flush = () => { if (run) this.text(run.x, base, run.face, run.colour, run.codes); run = null; };
    for (const { x, atom } of placed) {
      if (atom.a === "text") {
        const space = adv[atom.face][0];
        if (run && run.face === atom.face && run.colour === atom.colour && (x === run.end || x === run.end + space)) {
          if (x !== run.end) run.codes.push(0x20);
          run.codes.push(...atom.codes);
          run.end = x + atom.w;
          continue;
        }
        flush();
        run = { x, face: atom.face, colour: atom.colour, codes: atom.codes.slice(), end: x + atom.w };
        continue;
      }
      flush();
      if (atom.a === "key") {
        this.ops.push({ kind: "frame", x0: x, y0: base - 13, x1: x + atom.w, y1: base + 4, radius: KEY_RADIUS, colour: KEY_LINE });
        this.text(x + KEY_PAD, base - 1, 2, KEY_TEXT, atom.codes);
      } else if (atom.a === "dot") {
        this.ops.push({ kind: "dot", x: x + 5, y: base - 5, radius: DOT_RADIUS, colour: atom.colour });
      }
    }
    flush();
  }

  // Runs as lines from x0 (the first line from `first`) to RIGHT; the top of the first line and of the line after.
  runs(runs, { x0 = LEFT, first = x0, colour = WHITE, face = 0 } = {}) {
    const lines = linesOf(wordsOf(runs, this.adv, colour, face), this.adv, first, x0, RIGHT);
    const top = this.y;
    for (const placed of lines) { this.line(placed, this.y); this.y += PITCH; }
    return [top, this.y];
  }

  gap() { this.y += PITCH; }

  heading(number, title) {
    const top = this.y;
    this.chapters.push({ top: Math.max(0, top - CHAPTER_ABOVE), title });
    const [, after] = this.runs([{ t: "text", text: number + ". " + title }], { face: 1 });
    // the rule under the heading's last line
    this.ops.push({ kind: "rule", x0: LEFT, x1: RIGHT, y: after - PITCH + BASE + 6, colour: RULE });
    this.gap();
  }

  picture(block) {
    const frameTop = this.y + 2, x0 = (WIDTH - PICTURE_W) / 2;
    this.ops.push({ kind: "frame", x0: x0 - 1, y0: frameTop, x1: x0 + PICTURE_W + 1, y1: frameTop + PICTURE_H + 2, radius: 0, colour: RULE });
    const given = block.path ? this.pictures[block.path] : null;
    let index = -1;
    // each use of a picture takes a slot of its own (the unit draws a slot by one op at most): none left, its words
    if (given) {
      if (this.used.length < this.room) {
        const picture = checkPicture(given, PICTURE_W, PICTURE_H, block.path);
        this.used.push({ path: block.path, picture });
        index = this.used.length - 1;
      }
    }
    if (index >= 0) {
      const { w, h } = this.used[index].picture;
      this.ops.push({ kind: "picture", x: x0 + ((PICTURE_W - w) >> 1), y: frameTop + 1 + ((PICTURE_H - h) >> 1), index });
    } else {
      // its words in the small letters, centred in the frame
      const words = wordsOf([{ t: "text", text: block.alt || "picture" }], this.adv, GREY, 2);
      const lines = linesOf(words, this.adv, x0 + 8, x0 + 8, x0 + PICTURE_W - 8).slice(0, 7);
      const pitch = 14, first = frameTop + 1 + ((PICTURE_H - pitch * lines.length) >> 1) + 11;
      lines.forEach((placed, n) => {
        const last = placed[placed.length - 1], w = last.x + last.atom.w - placed[0].x;
        const shift = x0 + ((PICTURE_W - w) >> 1) - placed[0].x;
        let run = [];
        for (const { atom } of placed) { if (run.length) run.push(0x20); run.push(...atom.codes); }
        this.text(placed[0].x + shift, first + n * pitch, 2, GREY, run);
      });
    }
    this.y = frameTop + PICTURE_H + 2 + 2;
  }

  block(block) {
    const adv = this.adv;
    switch (block.kind) {
      case "p": case "keys":
        this.runs(block.runs);
        break;
      case "sub":
        this.runs([{ t: "text", text: block.text }], { face: 1, colour: GREY });
        break;
      case "note": {
        const [top, bottom] = this.runs(block.runs, { x0: LEFT + 12, colour: GREYER });
        // bars of at most BAR_TALLEST px, one under the other
        for (let y = top + 2; y < bottom - 1; y += BAR_TALLEST) this.ops.push({ kind: "bar", x: LEFT, y0: y, y1: Math.min(y + BAR_TALLEST, bottom - 1), w: 2, colour: OCHRE });
        break;
      }
      case "steps": {
        const numbers = block.items.map((_, n) => codesOf(n + 1 + "."));
        const hang = LEFT + Math.max(16, ...numbers.map((c) => widthOf(adv, 0, c) + 4));
        block.items.forEach((runs, n) => {
          if (n) this.y += ITEM_GAP;
          this.text(LEFT, this.y + BASE, 0, LIGHT_OCHRE, numbers[n]);
          this.runs(runs, { x0: hang });
        });
        break;
      }
      case "list":
        block.items.forEach((runs, n) => {
          if (n) this.y += ITEM_GAP;
          this.text(LEFT + 2, this.y + BASE, 0, GREY, [BULLET]);
          this.runs(runs, { x0: LEFT + 14 });
        });
        break;
      case "knobs":
        for (const row of block.rows) {
          this.ops.push({ kind: "dot", x: LEFT + 5, y: this.y + BASE - 5, radius: DOT_RADIUS, colour: KNOB_COLOURS[row.knob] ?? GREY });
          if (row.runs.length) this.runs(row.runs, { x0: LEFT + 18 });
          else this.y += PITCH;
        }
        break;
      case "table": {
        // the heading row greyer; a row's first cell in face 1, as the row's name (its key caps and knobs as they are)
        const bold = (cell) => cell.map((run) => (run.t === "key" || run.t === "knob" ? run : { ...run, t: "b" }));
        const rows = [];
        if (block.head.some((cell) => cell.length)) rows.push([block.head, GREYER, false]);
        for (const row of block.rows) rows.push([row, WHITE, true]);
        rows.forEach(([cells, colour, named], n) => {
          if (n) this.y += ITEM_GAP;
          const runs = [];
          cells.forEach((cell, k) => {
            if (!cell.length) return;
            if (runs.length) runs.push({ t: "text", text: " - " });
            runs.push(...(named && k === 0 ? bold(cell) : cell));
          });
          if (runs.length) this.runs(runs, { x0: LEFT + 16, first: LEFT, colour });
          else this.y += PITCH;
        });
        break;
      }
      case "code":
        for (const text of String(block.text).split("\n")) {
          const codes = codesOf(text);
          let w = 0, k = 0;
          while (k < codes.length && LEFT + 8 + w + adv[0][codes[k] - FIRST] <= RIGHT) w += adv[0][codes[k++] - FIRST];
          const shown = codes.slice(0, k);
          while (shown.length && shown[shown.length - 1] === 0x20) shown.pop();
          if (shown.length) this.text(LEFT + 8, this.y + BASE, 0, GREYER, shown);
          this.y += PITCH;
        }
        break;
      case "pic":
        this.picture(block);
        break;
      default:
        return false;
    }
    return true;
  }
}

function topOf(op, adv, letters) {
  switch (op.kind) {
    case "text": return op.y - letters.faces[op.face].ascent;
    case "rule": return op.y;
    case "bar": return op.y0;
    case "frame": return op.y0;
    case "dot": return op.y - op.radius;
    default: return op.y;
  }
}

// A manual's tree laid out for the unit's screen: {height, chapters: [{top, title}], ops, pictures}. The lead is the
// first chapter, titled `about` (with nothing in it, `about` holds the text given as options.about); each card is a
// chapter after it. `pictures` maps a picture's path in the tree to {w, h, pixels}, its pixels 16-bit, at most
// 240 x 112; a picture not given is its frame with its words in it. The result's `pictures` are those given an index,
// in order (at most options.room of them, 12 when not said).
export function layoutManual(tree, letters, pictures, options = {}) {
  const adv = advances(letters);
  const room = Number.isInteger(options.room) ? Math.max(0, Math.min(NOTES_PICTURES_MOST, options.room)) : NOTES_PICTURES_MOST;
  const t = tree && typeof tree === "object" ? tree : {};
  const lead = Array.isArray(t.lead) ? t.lead : [], cards = Array.isArray(t.cards) ? t.cards : [];
  const out = new Layout(adv, pictures, room);
  out.heading(1, "about");
  const shown = lead.length ? lead : options.about ? [{ kind: "p", runs: [{ t: "text", text: String(options.about) }] }] : [];
  for (const block of shown) if (out.block(block)) out.gap();
  cards.slice(0, NOTES_CHAPTERS_MOST - 1).forEach((card, n) => {
    out.gap();
    out.heading(n + 2, String(card.title ?? ""));
    for (const block of Array.isArray(card.blocks) ? card.blocks : []) if (out.block(block)) out.gap();
  });
  const ops = out.ops.map((op, n) => ({ op, n, top: topOf(op, adv, letters) }));
  ops.sort((a, b) => a.top - b.top || a.n - b.n);
  return { height: out.y, chapters: out.chapters, ops: ops.map((o) => o.op), pictures: out.used.map((u) => ({ path: u.path, ...u.picture })) };
}

// ---- the pictures ----------------------------------------------------------------------------------------------------

function checkPicture(given, mostW, mostH, what) {
  const { w, h, pixels } = given || {};
  if (!Number.isInteger(w) || !Number.isInteger(h) || w < 1 || h < 1 || w > mostW || h > mostH) throw new Error(`the picture ${what} is not 1 x 1 to ${mostW} x ${mostH}`);
  if (!pixels || pixels.length !== w * h) throw new Error(`the picture ${what} has not ${w * h} pixels`);
  return { w, h, pixels };
}

// A row's pixels as pieces: runs of three or more as one repeated pixel, the rest as they are.
function packRow(pixels, from, w, out) {
  let lone = [];
  const flush = () => {
    while (lone.length) {
      const part = lone.slice(0, 127);
      lone = lone.slice(127);
      out.push(part.length);
      for (const p of part) out.push(p & 0xff, (p >> 8) & 0xff);
    }
  };
  for (let i = 0; i < w;) {
    let run = 1;
    while (i + run < w && pixels[from + i + run] === pixels[from + i] && run < 129) run++;
    if (run >= 3) {
      flush();
      out.push(126 + run, pixels[from + i] & 0xff, (pixels[from + i] >> 8) & 0xff);
    } else for (let k = 0; k < run; k++) lone.push(pixels[from + i + k]);
    i += run;
  }
  flush();
}

// A picture's data from its pixels (16-bit, 5-6-5, row by row): its rows' starts, then the rows.
export function packPicture(w, h, pixels) {
  checkPicture({ w, h, pixels }, 0xffff, 0xffff, "given");
  const rows = [];
  for (let y = 0; y < h; y++) { const row = []; packRow(pixels, y * w, w, row); rows.push(row); }
  const size = 4 * h + rows.reduce((n, row) => n + row.length, 0);
  const out = new Uint8Array(size), view = new DataView(out.buffer);
  let at = 4 * h;
  rows.forEach((row, y) => { view.setUint32(4 * y, at, true); out.set(row, at); at += row.length; });
  return out;
}

// ---- the file ----------------------------------------------------------------------------------------------------------

let crcTable = null;
function crc32(bytes, crc = 0) {
  if (!crcTable) {
    crcTable = new Uint32Array(256);
    for (let n = 0; n < 256; n++) {
      let c = n;
      for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
      crcTable[n] = c >>> 0;
    }
  }
  crc = ~crc >>> 0;
  for (const b of bytes) crc = crcTable[(crc ^ b) & 0xff] ^ (crc >>> 8);
  return ~crc >>> 0;
}

const utf8 = (text) => new TextEncoder().encode(text);

const FIELDS = {
  text: (op) => [["u16", op.x], ["u32", op.y], ["u8", op.face], ["u16", op.colour]],
  rule: (op) => [["u16", op.x0], ["u16", op.x1], ["u32", op.y], ["u16", op.colour]],
  bar: (op) => [["u16", op.x], ["u32", op.y0], ["u32", op.y1], ["u8", op.w], ["u16", op.colour]],
  frame: (op) => [["u16", op.x0], ["u32", op.y0], ["u16", op.x1], ["u32", op.y1], ["u8", op.radius], ["u16", op.colour]],
  dot: (op) => [["u16", op.x], ["u32", op.y], ["u8", op.radius], ["u16", op.colour]],
  picture: (op) => [["u16", op.x], ["u32", op.y], ["u8", op.index]],
};
const KIND = { text: 1, rule: 2, bar: 3, frame: 4, dot: 5, picture: 6 };
const SIZE = { u8: 1, u16: 2, u32: 4 };

function opBytes(op) {
  const fields = FIELDS[op.kind](op), rest = op.kind === "text" ? op.codes : [];
  const n = fields.reduce((s, [t]) => s + SIZE[t], 0) + rest.length;
  const out = new Uint8Array(2 + n), view = new DataView(out.buffer);
  out[0] = KIND[op.kind]; out[1] = n;
  let at = 2;
  for (const [t, v] of fields) {
    if (t === "u8") view.setUint8(at, v);
    else if (t === "u16") view.setUint16(at, v, true);
    else view.setUint32(at, v, true);
    at += SIZE[t];
  }
  out.set(rest, at);
  return out;
}

function putText(out, at, room, text) {
  const codes = codesOf(text).slice(0, room - 1);
  out.set(codes, at);
}

// A pack's notes file: its facts and, when it has a manual, the manual laid out. `manual` is the manual file's text
// (a string, or its bytes in UTF-8), or nothing; `manualPath` its path in its repository, against whose folder its
// pictures resolve; `pictures` maps a picture's path to {w, h, pixels} (at most 240 x 112); `cover` is the pack's
// picture, {w, h, pixels} at most 160 x 96, or nothing. The bytes; an error naming the pack when the file would pass
// 1,048,576 bytes or its manual's layout would pass NOTES_OPS_MOST ops or NOTES_CODES_MOST letters in its texts.
// `opsMost`, `codesMost`: lower caps, for a test alone.
export function notesFile({ name = "", version = 0, author = "", kind = "", description = "", manual = null, manualPath = "", pictures = null, cover = null } = {}, letters, { opsMost = NOTES_OPS_MOST, codesMost = NOTES_CODES_MOST } = {}) {
  const bytes = typeof manual === "string" ? utf8(manual) : manual instanceof Uint8Array ? manual : null;
  const text = bytes ? new TextDecoder().decode(bytes) : "";
  const coverPicture = cover ? checkPicture(cover, COVER_W, COVER_H, "cover") : null;
  let layout = null;
  if (text.trim()) {
    const tree = readManual(text, manualPath);
    layout = layoutManual(tree, letters, pictures, { room: NOTES_PICTURES_MOST - (coverPicture ? 1 : 0), about: description });
    const most = Math.min(NOTES_OPS_MOST, opsMost);
    if (layout.ops.length > most) throw new Error(`the manual of ${name || "a pack"} would be ${layout.ops.length} ops on the unit, and the unit reads at most ${most}`);
    const codes = layout.ops.reduce((n, op) => n + (op.kind === "text" ? op.codes.length : 0), 0), codesCap = Math.min(NOTES_CODES_MOST, codesMost);
    if (codes > codesCap) throw new Error(`the manual of ${name || "a pack"} would be ${codes} letters on the unit, and the unit reads at most ${codesCap}`);
  }
  const pics = layout ? layout.pictures.map((p) => ({ w: p.w, h: p.h, pixels: p.pixels })) : [];
  if (coverPicture) pics.push(coverPicture);

  const chapters = layout ? layout.chapters : [];
  const opParts = layout ? layout.ops.map(opBytes) : [];
  const opsSize = opParts.reduce((n, b) => n + b.length, 0);
  const opsAt = layout ? HEAD + CHAPTER * chapters.length : 0;
  const tableAt = pics.length ? (layout ? opsAt + opsSize : HEAD) : 0;
  const datas = pics.map((p) => packPicture(p.w, p.h, p.pixels));
  const size = (layout ? opsAt + opsSize : HEAD) + 12 * pics.length + datas.reduce((n, d) => n + d.length, 0);
  if (size > NOTES_LARGEST) throw new Error(`the notes file of ${name || "a pack"} would be ${size} bytes, and the unit reads at most ${NOTES_LARGEST}`);

  const out = new Uint8Array(size), view = new DataView(out.buffer);
  out.set([0x4f, 0x46, 0x4e, 0x31], 0);                                   // OFN1
  view.setUint16(4, NOTES_FORMAT, true);
  view.setUint16(6, layout ? letters.version : 0, true);
  view.setUint32(8, size, true);
  view.setUint32(12, layout ? crc32(utf8(String(UNIT_MANUAL_LAYOUT)), crc32(bytes)) : 0, true);
  view.setUint16(16, (Number(version) >>> 0) & 0xffff, true);
  out[18] = chapters.length;
  out[19] = pics.length;
  view.setUint32(20, layout ? layout.height : 0, true);
  view.setUint32(24, opsAt, true);
  view.setUint32(28, opsSize, true);
  view.setUint32(32, tableAt, true);
  out[36] = coverPicture ? pics.length - 1 : 0xff;
  putText(out, 64, 32, author);
  putText(out, 96, 16, kind);
  putText(out, 112, 144, String(description ?? "").slice(0, 140));
  chapters.forEach((chapter, n) => {
    view.setUint32(HEAD + CHAPTER * n, chapter.top, true);
    putText(out, HEAD + CHAPTER * n + 4, CHAPTER - 4, chapter.title);
  });
  let at = opsAt;
  for (const part of opParts) { out.set(part, at); at += part.length; }
  at = tableAt + 12 * pics.length;
  datas.forEach((data, n) => {
    view.setUint16(tableAt + 12 * n, pics[n].w, true);
    view.setUint16(tableAt + 12 * n + 2, pics[n].h, true);
    view.setUint32(tableAt + 12 * n + 4, at, true);
    view.setUint32(tableAt + 12 * n + 8, data.length, true);
    out.set(data, at);
    at += data.length;
  });
  return out;
}
