#!/usr/bin/env python3
"""A pack's notes file on the computer: what the base reads and draws on the unit's screen, modelled here.

  python -I tools/unit_notes.py sample <out.ofn>
  python -I tools/unit_notes.py info <file.ofn>
  python -I tools/unit_notes.py show <file.ofn> --top N --out <window.png>

The install page lays a pack's manual out for the unit's screen and sends it, with the pack's facts, as a notes file
(`user/pf/manuals/<name>.ofn`); the base reads it and shows a window of it, 480 x 224, with the letters of
tools/unit_letters.py. This tool is the computer's model of the unit's side, for the page's work and the base's to be
held against:

  - `read(path)` reads a notes file and refuses, with a reason, what the unit refuses: another magic or format
    version, a file over 1,048,576 bytes, sizes that do not add up, an op or a picture that runs past its part, an op
    out of measure (`_measure`: a text's x below 480; a rule's x0 below x1 and x1 at most 480; a bar's x below 480,
    its width at most 32, y0 below y1, its height at most 4,096; a frame's x0 below x1, x1 at most 480, y0 below
    y1, its height at most 4,096, its radius at most 16; a dot's x below 480, its radius at most 16; a picture's x
    and width within 480; every op's top below the layout's height), more than 32,768 ops, a picture drawn by a
    second op, texts of more than 131,072 codes in all, or a layout taller than 262,144 px;
  - `draw(notes, top)` gives the window whose top is `top` px down the layout, as a picture on black: texts with the
    glyphs of module/build_b85_letters.h (read from the header itself), rules, bars, frames, dots and pictures;
  - `write(...)` builds a notes file from Python values, for tests.

The file, little-endian (the header is 256 bytes):

  0    "OFN1"                 24  u32 where the ops begin (0 with no manual)
  4    u16 format version 1   28  u32 the ops' size
  6    u16 letters' version   32  u32 where the picture table begins (0 with no picture)
  8    u32 the file's size    36  u8  the cover picture's index, 0xFF for none
  12   u32 the source's tag   37  zero to 64
  16   u16 the pack's version 64  the author (32 bytes), 96 the kind (16), 112 the description (144): texts in
  18   u8  chapters (<= 25)       the letters' codes, each ended by a zero inside its field
  19   u8  pictures (<= 12)   256 32 bytes a chapter: u32 its top, 28 bytes of its title
  20   u32 the layout's height    then the ops, then the picture table and the pictures

An op is `u8 kind, u8 n`, then n bytes; the unit skips a kind it does not know. Kinds: 1 text (u16 x, u32 y the
baseline, u8 face, u16 colour, then n - 9 codes), 2 rule (u16 x0, u16 x1, u32 y, u16 colour), 3 bar (u16 x, u32 y0,
u32 y1, u8 w, u16 colour), 4 frame (u16 x0, u32 y0, u16 x1, u32 y1, u8 radius, u16 colour), 5 dot (u16 x, u32 y,
u8 radius, u16 colour), 6 picture (u16 x, u32 y, u8 index). Ends (x1, y1) are not included. Colours are RGB 5-6-5.

The picture table: 12 bytes a picture, u16 w, u16 h, u32 where (from the file's start), u32 size. A picture's data:
h u32 row starts (from the data's start), then the rows; a row is pieces: a byte c, then for c 1 to 127 that many
pixels (u16 each), for c 129 to 255 one pixel to repeat c - 126 times. A row gives exactly w pixels.

How the model draws, which the base follows to the pixel:

  - a glyph's coverage k (0 to 15) mixes its colour s over what is there d, channel by channel in 5-6-5 units:
    (s * k + d * (15 - k) + 7) / 15, rounded down; the glyph's box stands at (pen + left, baseline - top);
  - a frame of radius r is its four edges, 1 px, with each corner's r x r square drawn as a quarter ring: the pixel
    i, j in from the corner is lit when 4 (r - 1)^2 <= (2r - 2i - 1)^2 + (2r - 2j - 1)^2 < 4 r^2; r is at most
    half the smaller side;
  - a dot of radius r lights every pixel dx, dy from its centre with dx^2 + dy^2 <= r^2 + r;
  - everything else is plain pixels of its colour; whatever lies outside the window is left out.
"""

import argparse
import importlib.util
import os
import struct
import sys
import zlib
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
MAGIC = b"OFN1"
FORMAT = 1
MOST = 1048576                  # bytes: a larger file is refused
HEAD = 256
CHAPTER = 32
MOST_CHAPTERS, MOST_PICTURES = 25, 12
W, H = 480, 224                 # the window
KINDS = {1: "text", 2: "rule", 3: "bar", 4: "frame", 5: "dot", 6: "picture"}
KIND_OF = {name: kind for kind, name in KINDS.items()}
FIELDS = {"text": "<HIBH", "rule": "<HHIH", "bar": "<HIIBH", "frame": "<HIHIBH", "dot": "<HIBH", "picture": "<HIB"}
FACTS = (("author", 64, 32), ("kind", 96, 16), ("description", 112, 144))
# The ops' measures (the contract's section 4): the layout's height, a bar's width, a frame's height, a frame's or a dot's
# radius, at most.
LAYOUT_MOST, BAR_W_MOST, FRAME_H_MOST, RADIUS_MOST = 262144, 32, 4096, 16
BAR_H_MOST, OPS_MOST = 4096, 32768      # a bar's height, the ops a file holds, at most
CODES_MOST = 131072                     # the codes of all the text ops of a file, at most


def _letters_module():
    spec = importlib.util.spec_from_file_location("unit_letters", os.path.join(HERE, "unit_letters.py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


letters = _letters_module()
_faces = None


def faces():
    """The three faces as module/build_b85_letters.h holds them."""
    global _faces
    if _faces is None:
        _faces = letters.parse_header()
    return _faces


class Refused(ValueError):
    """The unit would not read this file: the pack is shown as having no notes."""


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def rgb888(c):
    r, g, b = c >> 11, (c >> 5) & 63, c & 31
    return ((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2))


def text_width(face, text):
    """The advance of a text (str or codes) in a face, px."""
    codes = letters.encode(text) if isinstance(text, str) else text
    glyphs = faces()["faces"][face]["glyphs"]
    return sum(glyphs[c - letters.FIRST]["advance"] for c in codes if c >= letters.FIRST)


# ---- reading -------------------------------------------------------------------------------------------------------

def _field(data, at, size, what):
    raw = data[at:at + size]
    if 0 not in raw:
        raise Refused("%s has no ending zero inside its %d bytes" % (what, size))
    return raw[:raw.index(0)]


def _picture(data, w, h, where, size, n):
    if w == 0 or h == 0:
        raise Refused("picture %d is %d x %d" % (n, w, h))
    if 4 * h > size:
        raise Refused("picture %d: its row starts run past its part" % n)
    rows = []
    for y in range(h):
        at = struct.unpack_from("<I", data, where + 4 * y)[0]
        if at < 4 * h or at >= size:
            raise Refused("picture %d, row %d begins outside its part" % (n, y))
        p, end, row = where + at, where + size, []
        while len(row) < w:
            if p >= end:
                raise Refused("picture %d, row %d runs past its part" % (n, y))
            c = data[p]
            p += 1
            if c == 0 or c == 128:
                raise Refused("picture %d, row %d: a piece of %d" % (n, y, c))
            count, many = (c, 2 * c) if c < 128 else (c - 126, 2)
            if p + many > end:
                raise Refused("picture %d, row %d runs past its part" % (n, y))
            if c < 128:
                row.extend(struct.unpack_from("<%dH" % c, data, p))
            else:
                row.extend([struct.unpack_from("<H", data, p)[0]] * count)
            p += many
        if len(row) != w:
            raise Refused("picture %d, row %d gives %d pixels, not %d" % (n, y, len(row), w))
        rows.append(row)
    return {"w": w, "h": h, "rows": rows}


def parse(data):
    """A notes file's bytes as Python values, or Refused."""
    if len(data) > MOST:
        raise Refused("the file is over %d bytes" % MOST)
    if len(data) < HEAD:
        raise Refused("the file is shorter than its header")
    if data[:4] != MAGIC:
        raise Refused("the file does not begin with OFN1")
    (fmt, letters_version, size, tag, pack_version, chapters, pictures, height, ops_at, ops_size, table_at,
     cover) = struct.unpack_from("<HHIIHBBIIIIB", data, 4)
    if fmt != FORMAT:
        raise Refused("format version %d, not %d" % (fmt, FORMAT))
    if size != len(data):
        raise Refused("the header says %d bytes, the file has %d" % (size, len(data)))
    if chapters > MOST_CHAPTERS:
        raise Refused("%d chapters, at most %d" % (chapters, MOST_CHAPTERS))
    if pictures > MOST_PICTURES:
        raise Refused("%d pictures, at most %d" % (pictures, MOST_PICTURES))
    end = HEAD + CHAPTER * chapters
    if end > size:
        raise Refused("the chapters run past the file")
    if ops_at == 0:
        if ops_size:
            raise Refused("ops of %d bytes but no place for them" % ops_size)
    else:
        if ops_at < end:
            raise Refused("the ops begin inside the header or the chapters")
        if ops_at + ops_size > size:
            raise Refused("the ops run past the file")
        end = ops_at + ops_size
    if pictures:
        if table_at < end:
            raise Refused("the picture table begins inside an earlier part")
        if table_at + 12 * pictures > size:
            raise Refused("the picture table runs past the file")
        end = table_at + 12 * pictures
    if cover != 0xFF and cover >= pictures:
        raise Refused("the cover is picture %d of %d" % (cover, pictures))
    if height > LAYOUT_MOST:
        raise Refused("the layout is %d px tall, at most %d" % (height, LAYOUT_MOST))

    notes = {"format": fmt, "letters_version": letters_version, "size": size, "tag": tag,
             "pack_version": pack_version, "height": height, "cover": cover}
    for name, at, room in FACTS:
        notes[name] = letters.decode(_field(data, at, room, "the " + name))
    notes["chapters"] = []
    for i in range(chapters):
        top = struct.unpack_from("<I", data, HEAD + CHAPTER * i)[0]
        title = _field(data, HEAD + CHAPTER * i + 4, CHAPTER - 4, "chapter %d's title" % (i + 1))
        notes["chapters"].append((top, letters.decode(title)))

    notes["pictures"] = []
    for n in range(pictures):
        w, h, where, psize = struct.unpack_from("<HHII", data, table_at + 12 * n)
        if where < end or where + psize > size:
            raise Refused("picture %d runs outside the pictures' part" % n)
        notes["pictures"].append(_picture(data, w, h, where, psize, n))

    notes["ops"] = []
    codes, drawn = 0, set()
    p, stop = ops_at, ops_at + ops_size
    while p < stop:
        if len(notes["ops"]) >= OPS_MOST:
            raise Refused("more than %d ops" % OPS_MOST)
        if p + 2 > stop:
            raise Refused("an op's head runs past the ops")
        kind, n = data[p], data[p + 1]
        if p + 2 + n > stop:
            raise Refused("an op of kind %d runs past the ops" % kind)
        body = data[p + 2:p + 2 + n]
        p += 2 + n
        name = KINDS.get(kind)
        if name is None:
            notes["ops"].append(("unknown", kind, bytes(body)))
            continue
        fixed = struct.calcsize(FIELDS[name])
        if n < fixed:
            raise Refused("a %s op of %d bytes, at least %d" % (name, n, fixed))
        values = struct.unpack_from(FIELDS[name], body)
        if name == "text":
            if values[2] >= len(letters.FACES):
                raise Refused("a text in face %d" % values[2])
            values += (bytes(body[fixed:]),)
        if name == "picture" and values[2] >= pictures:
            raise Refused("a picture op names picture %d of %d" % (values[2], pictures))
        _measure(name, values, height, notes["pictures"])
        if name == "text":
            codes += len(values[-1])
            if codes > CODES_MOST:
                raise Refused("the texts hold more than %d codes" % CODES_MOST)
        if name == "picture":
            if values[2] in drawn:
                raise Refused("picture %d is drawn by a second op" % values[2])
            drawn.add(values[2])
        notes["ops"].append((name,) + values)
    return notes


def _measure(name, v, height, pictures):
    """An op held to its measures (the contract's section 4), or Refused: nothing of it starts right of the window, its
    top (a text's baseline, a rule's y, a bar's and a frame's y0, a dot's centre less its radius, a picture's y) lies
    above the layout's height, and a bar, a frame and a dot keep to their sizes. The unit draws a window in bounded time."""
    if name == "text":
        bad, top = v[0] >= W, v[1]
    elif name == "rule":
        bad, top = not (v[0] < v[1] <= W), v[2]
    elif name == "bar":
        bad, top = v[0] >= W or v[3] > BAR_W_MOST or v[1] >= v[2] or v[2] - v[1] > BAR_H_MOST, v[1]
    elif name == "frame":
        x0, y0, x1, y1, r = v[:5]
        bad, top = not (x0 < x1 <= W) or y0 >= y1 or y1 - y0 > FRAME_H_MOST or r > RADIUS_MOST, y0
    elif name == "dot":
        bad, top = v[0] >= W or v[2] > RADIUS_MOST, max(v[1] - v[2], 0)
    else:
        bad, top = v[0] + pictures[v[2]]["w"] > W, v[1]
    if bad:
        raise Refused("a %s op out of measure: %r" % (name, v[:6]))
    if top >= height:
        raise Refused("a %s op whose top, %d, is not above the layout's height, %d" % (name, top, height))


def read(path):
    """A notes file read as the unit reads it, or Refused with the reason."""
    if os.path.getsize(path) > MOST:
        raise Refused("the file is over %d bytes" % MOST)
    with open(path, "rb") as f:
        return parse(f.read())


# ---- drawing -------------------------------------------------------------------------------------------------------

class Window:
    def __init__(self, top):
        self.top = top
        self.px = [0] * (W * H)

    def put(self, x, y, c):
        y -= self.top
        if 0 <= x < W and 0 <= y < H:
            self.px[y * W + x] = c

    def mix(self, x, y, c, k):
        y -= self.top
        if not (0 <= x < W and 0 <= y < H) or k == 0:
            return
        d = self.px[y * W + x]
        out = 0
        for shift, mask in ((11, 31), (5, 63), (0, 31)):
            s_, d_ = (c >> shift) & mask, (d >> shift) & mask
            out |= ((s_ * k + d_ * (15 - k) + 7) // 15) << shift
        self.px[y * W + x] = out

    def image(self):
        return Pixels(W, H, b"".join(bytes(rgb888(c)) for c in self.px))


class Pixels:
    """A picture as plain RGB bytes, row by row (no library needed): `size`, `getpixel((x, y))` gives (r, g, b),
    `tobytes()` the bytes, `save(path)` writes a PNG."""

    def __init__(self, width, height, rgb):
        self.width, self.height, self.rgb = width, height, bytes(rgb)
        self.size = (width, height)

    def getpixel(self, xy):
        x, y = xy
        if not (0 <= x < self.width and 0 <= y < self.height):
            raise IndexError("pixel %d, %d is outside the picture" % (x, y))
        i = 3 * (y * self.width + x)
        return tuple(self.rgb[i:i + 3])

    def tobytes(self):
        return self.rgb

    def png(self):
        """The picture as a PNG file's bytes: 8-bit RGB, each row unfiltered, one zlib stream."""
        def chunk(tag, body):
            return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))
        stride = 3 * self.width
        raw = b"".join(b"\0" + self.rgb[y * stride:(y + 1) * stride] for y in range(self.height))
        return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", self.width, self.height, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))

    def save(self, path):
        with open(path, "wb") as f:
            f.write(self.png())


def _text(win, x, y, face, colour, codes):
    glyphs = faces()["faces"][face]["glyphs"]
    pen = x
    for code in codes:
        if code < letters.FIRST:
            continue
        g = glyphs[code - letters.FIRST]
        stride = (g["w"] + 1) // 2
        for j in range(g["h"]):
            for i in range(g["w"]):
                b = g["coverage"][j * stride + i // 2]
                win.mix(pen + g["left"] + i, y - g["top"] + j, colour, (b >> 4) if i % 2 == 0 else (b & 15))
        pen += g["advance"]


def _frame(win, x0, y0, x1, y1, r, colour):
    if x1 <= x0 or y1 <= y0:
        return
    r = min(r, (x1 - x0) // 2, (y1 - y0) // 2)
    for x in range(x0 + r, x1 - r):
        win.put(x, y0, colour)
        win.put(x, y1 - 1, colour)
    for y in range(y0 + r, y1 - r):
        win.put(x0, y, colour)
        win.put(x1 - 1, y, colour)
    for i in range(r):
        for j in range(r):
            d = (2 * r - 2 * i - 1) ** 2 + (2 * r - 2 * j - 1) ** 2
            if 4 * (r - 1) ** 2 <= d < 4 * r * r:
                win.put(x0 + i, y0 + j, colour)
                win.put(x1 - 1 - i, y0 + j, colour)
                win.put(x0 + i, y1 - 1 - j, colour)
                win.put(x1 - 1 - i, y1 - 1 - j, colour)


def draw(notes, top):
    """The window of the layout whose top is `top` px down, 480 x 224, as Pixels on black."""
    win = Window(top)
    for op in notes["ops"]:
        name = op[0]
        if name == "text":
            _, x, y, face, colour, codes = op
            _text(win, x, y, face, colour, codes)
        elif name == "rule":
            _, x0, x1, y, colour = op
            for x in range(x0, x1):
                win.put(x, y, colour)
        elif name == "bar":
            _, x, y0, y1, w, colour = op
            for y in range(max(y0, top), min(y1, top + H)):
                for i in range(w):
                    win.put(x + i, y, colour)
        elif name == "frame":
            _frame(win, *op[1:])
        elif name == "dot":
            _, cx, cy, r, colour = op
            for dy in range(-r, r + 1):
                for dx in range(-r, r + 1):
                    if dx * dx + dy * dy <= r * r + r:
                        win.put(cx + dx, cy + dy, colour)
        elif name == "picture":
            _, x, y, index = op
            pic = notes["pictures"][index]
            for j, row in enumerate(pic["rows"]):
                if top <= y + j < top + H:
                    for i, c in enumerate(row):
                        win.put(x + i, y + j, c)
    return win.image()


# ---- writing -------------------------------------------------------------------------------------------------------

def _codes(text):
    return letters.encode(text) if isinstance(text, str) else bytes(text)


def _row(pixels):
    out, i, lone = bytearray(), 0, []

    def flush():
        while lone:
            part, lone[:] = lone[:127], lone[127:]
            out.append(len(part))
            out.extend(struct.pack("<%dH" % len(part), *part))

    while i < len(pixels):
        run = 1
        while i + run < len(pixels) and pixels[i + run] == pixels[i] and run < 129:
            run += 1
        if run >= 3:
            flush()
            out.append(126 + run)
            out.extend(struct.pack("<H", pixels[i]))
        else:
            lone.extend(pixels[i:i + run])
        i += run
    flush()
    return bytes(out)


def picture_data(w, h, pixels):
    """A picture's data from its pixels (RGB 5-6-5, row by row)."""
    rows = [_row(pixels[y * w:(y + 1) * w]) for y in range(h)]
    starts, at = [], 4 * h
    for row in rows:
        starts.append(at)
        at += len(row)
    return struct.pack("<%dI" % h, *starts) + b"".join(rows)


def _picture_values(pic):
    if isinstance(pic, tuple):
        return pic
    raw = pic.tobytes()                                     # Pixels, or anything with width, height and RGB bytes
    return pic.width, pic.height, [rgb565(*raw[i:i + 3]) for i in range(0, len(raw), 3)]


def write(path=None, *, author="", kind="", description="", pack_version=0, chapters=(), ops=(), pictures=(),
          cover=0xFF, height=0, tag=0, letters_version=None, format_version=FORMAT):
    """A notes file from Python values; its bytes, and written to `path` when one is given.

    chapters: (top, title); ops: ("text", x, y, face, colour, text) (text a str or its codes), ("rule", x0, x1, y,
    colour), ("bar", x, y0, y1, w, colour), ("frame", x0, y0, x1, y1, radius, colour), ("dot", x, y, radius, colour),
    ("picture", x, y, index); pictures: Pixels or (w, h, [RGB 5-6-5 pixels])."""
    if letters_version is None:
        letters_version = letters.VERSION if ops else 0
    out = bytearray(HEAD)
    facts = {"author": author, "kind": kind, "description": description}
    for name, at, room in FACTS:
        value = _codes(facts[name])[:room - 1]
        out[at:at + len(value)] = value
    for top, title in chapters:
        out += struct.pack("<I", top) + _codes(title)[:CHAPTER - 5].ljust(CHAPTER - 4, b"\0")
    ops_at = len(out) if ops else 0
    for op in ops:
        name = op[0]
        values = list(op[1:])
        rest = b""
        if name == "text":
            rest = _codes(values.pop())
        body = struct.pack(FIELDS[name], *values) + rest
        out += bytes((KIND_OF[name], len(body))) + body
    ops_size = len(out) - ops_at if ops else 0
    pics = [_picture_values(p) for p in pictures]
    table_at = len(out) if pics else 0
    out += bytes(12 * len(pics))
    for n, (w, h, pixels) in enumerate(pics):
        data = picture_data(w, h, pixels)
        struct.pack_into("<HHII", out, table_at + 12 * n, w, h, len(out), len(data))
        out += data
    struct.pack_into("<4sHHIIHBBIIIIB", out, 0, MAGIC, format_version, letters_version, len(out), tag,
                     pack_version, len(chapters), len(pics), height, ops_at, ops_size, table_at, cover)
    if path:
        with open(path, "wb") as f:
            f.write(out)
    return bytes(out)


# ---- the sample ----------------------------------------------------------------------------------------------------

WHITE = rgb565(206, 211, 198)
GREYER = rgb565(150, 154, 146)
RULE = rgb565(90, 101, 115)
KEY_LINE = rgb565(118, 122, 114)
KEY_TEXT = rgb565(190, 194, 182)
OCHRE = rgb565(140, 101, 57)
LIGHT_OCHRE = rgb565(173, 138, 90)
BLUE = rgb565(57, 97, 132)
LEFT, RIGHT, PITCH = 12, 462, 19


def _key(ops, x, base, name):
    """A key cap round `name`; the x after it."""
    w = text_width(2, name) + 8
    ops.append(("frame", x, base - 13, x + w, base + 4, 3, KEY_LINE))
    ops.append(("text", x + 4, base - 1, 2, KEY_TEXT, name))
    return x + w


def _sample_picture():
    """The sample's picture, 240 x 112, as (w, h, [RGB 5-6-5 pixels]): three discs, an outline, a ground line and a
    band of shades (pieces of pixels as they are)."""
    w, h = 240, 112
    px = [rgb565(24, 28, 26)] * (w * h)
    for y in range(88, h):
        for x in range(w):
            px[y * w + x] = rgb565(40 + x // 2, 60 + x // 3, 90)
    for x in range(w):
        px[87 * w + x] = rgb565(165, 166, 165)
    for cx, colour in ((50, (57, 97, 132)), (110, (140, 101, 57)), (170, (165, 166, 165))):
        for y in range(30, 71):
            for x in range(cx - 20, cx + 21):
                if (x - cx) ** 2 + (y - 50) ** 2 <= 400:
                    px[y * w + x] = rgb565(*colour)
    for y in range(20, 81):
        for x in range(200, 226):
            if x in (200, 225) or y in (20, 80):
                px[y * w + x] = rgb565(206, 211, 198)
    return w, h, px


def sample():
    """A small notes file that uses every op kind, the three faces, two chapters, a picture and the facts."""
    ops = []
    base = 17
    ops.append(("text", LEFT, base, 1, WHITE, "1. about"))
    ops.append(("rule", LEFT, RIGHT, base + 6, RULE))
    base += 28
    ops.append(("text", LEFT, base, 0, WHITE, "A sample notes file: every kind of op, the three faces,"))
    base += PITCH
    ops.append(("text", LEFT, base, 0, WHITE, "two chapters and one picture."))
    base += PITCH + 8
    x = _key(ops, LEFT, base, "shift")
    ops.append(("text", x, base, 0, WHITE, " + "))
    x += text_width(0, " + ")
    _key(ops, x, base, "T3")
    base += PITCH + 8
    ops.append(("text", LEFT, base, 0, LIGHT_OCHRE, "1."))
    ops.append(("text", LEFT + 16, base, 0, WHITE, "Hold "))
    x = _key(ops, LEFT + 16 + text_width(0, "Hold "), base, "shift")
    ops.append(("text", x, base, 0, WHITE, " and turn the blue knob."))
    base += PITCH + 8
    ops.append(("bar", LEFT, base - 13, base + PITCH + 4, 2, OCHRE))
    ops.append(("text", LEFT + 10, base, 0, GREYER, "A note: greyer text beside an ochre bar,"))
    base += PITCH
    ops.append(("text", LEFT + 10, base, 0, GREYER, "two lines of it."))
    base += PITCH + 8
    ops.append(("dot", LEFT + 5, base - 5, 4, BLUE))
    ops.append(("text", LEFT + 16, base, 0, WHITE, "blue: the cutoff"))
    base += PITCH
    ops.append(("dot", LEFT + 5, base - 5, 4, OCHRE))
    ops.append(("text", LEFT + 16, base, 0, WHITE, "ochre: the resonance"))
    pic_top = base + 18
    ops.append(("frame", 119, pic_top - 1, 361, pic_top + 113, 0, RULE))
    ops.append(("picture", 120, pic_top, 0))
    second = pic_top + 130
    base = second + 17
    ops.append(("text", LEFT, base, 1, WHITE, "2. Latin-1 and the marks"))
    ops.append(("rule", LEFT, RIGHT, base + 6, RULE))
    base += 28
    ops.append(("text", LEFT, base, 0, WHITE,
                "Caf\u00e9, na\u00efve, \u00dcber: \u2192 \u2190 \u2191 \u2193 \u2022 \u2026 \u2013 \u2014 "
                "\u2018one\u2019 \u201ctwo\u201d \u00bd \u00b0"))
    base += PITCH
    ops.append(("text", LEFT, base, 0, WHITE, "The "))
    x = LEFT + text_width(0, "The ")
    ops.append(("text", x, base, 1, WHITE, "train"))
    x += text_width(1, "train")
    ops.append(("text", x, base, 0, WHITE, " is in bold, a run of its own."))
    base += PITCH
    ops.append(("text", LEFT, base, 2, GREYER, "Small print, in the key caps' letters."))
    height = base + 12
    manual = b"a sample manual"
    return write(author="open-field", kind="utility", pack_version=3,
                 description="A sample notes file: every op kind, the three faces, two chapters and a picture.",
                 chapters=[(0, "about"), (second, "Latin-1 and the marks")], ops=ops,
                 pictures=[_sample_picture()], cover=0, height=height,
                 tag=zlib.crc32(b"1", zlib.crc32(manual)))


# ---- the command ---------------------------------------------------------------------------------------------------

def info(notes):
    lines = ["format %d, letters' version %d (the header's: %d), %d bytes, tag 0x%08x, pack version %d" % (
        notes["format"], notes["letters_version"], letters.VERSION, notes["size"], notes["tag"],
        notes["pack_version"]),
        "height %d px, %d pictures, cover %s" % (
            notes["height"], len(notes["pictures"]), "none" if notes["cover"] == 0xFF else notes["cover"]),
        "author: %s" % notes["author"], "kind: %s" % notes["kind"], "description: %s" % notes["description"]]
    for n, (top, title) in enumerate(notes["chapters"], 1):
        lines.append("chapter %d at %d: %s" % (n, top, title))
    count = Counter(op[0] for op in notes["ops"])
    lines.append("ops: " + ", ".join("%d %s" % (count[k], k) for k in list(KINDS.values()) + ["unknown"]
                                     if count[k]))
    for n, pic in enumerate(notes["pictures"]):
        lines.append("picture %d: %d x %d" % (n, pic["w"], pic["h"]))
    return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="command", required=True)
    s = sub.add_parser("sample", help="write a small notes file that uses every kind of op")
    s.add_argument("out")
    i = sub.add_parser("info", help="print a notes file's header, facts, chapters and ops")
    i.add_argument("file")
    w = sub.add_parser("show", help="save a window of a notes file as a picture")
    w.add_argument("file")
    w.add_argument("--top", type=int, default=0)
    w.add_argument("--out", required=True)
    args = ap.parse_args(argv)
    if args.command == "sample":
        data = sample()
        with open(args.out, "wb") as f:
            f.write(data)
        print("%s: %d bytes" % (args.out, len(data)))
        return 0
    try:
        notes = read(args.file)
    except Refused as e:
        print("refused: %s" % e)
        return 1
    if args.command == "info":
        print(info(notes))
    else:
        draw(notes, args.top).save(args.out)
        print("%s: the window at %d" % (args.out, args.top))
    return 0


if __name__ == "__main__":
    sys.exit(main())
