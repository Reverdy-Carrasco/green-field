#!/usr/bin/env python3
"""The letters the base draws a pack's manual with on the unit's own screen, and their widths for the install page.

  python -I tools/unit_letters.py make --regular <DejaVuSansCondensed.ttf> --bold <DejaVuSansCondensed-Bold.ttf>
  python -I tools/unit_letters.py check

The install page lays a manual out for the unit's screen (480 x 224) and sends it as a notes file
(tools/unit_notes.py); the base draws its texts with a table of letters built into base.pack. Both must agree to the
pixel, so one run of this tool writes both sides:

  - module/build_b85_letters.h: the glyphs, for the base;
  - builder/unit-letters.json: each glyph's advance, for the page.

Three faces, from DejaVu Sans Condensed and DejaVu Sans Condensed Bold (THIRD-PARTY.md; the tree keeps no font
file, `make` takes the two files' paths):

  face 0  Condensed       14.5 px  the text
  face 1  Condensed Bold  14.5 px  bold, a chapter's heading
  face 2  Condensed       12 px    the letters inside a key cap, small print

Codes 0x20 to 0x7E are ASCII, 0xA0 to 0xFF Latin-1, and 0x80 to 0x8B, in order: right arrow, left arrow, up arrow,
down arrow, bullet, ellipsis, en dash, em dash, and the four curly quotes (left single, right single, left double,
right double). Any other code has advance 0 and no box.

Each glyph is drawn four times as large, its pen at a whole pixel and its baseline on a whole row, then boxed down
(each pixel the mean of a 4 x 4 square) to coverage of 4 bits a pixel (0 nothing, 15 full), row by row, two pixels a
byte, the left one in the high half, each row padded to a whole byte. The advance is the font's own advance at the
face's size, rounded to a whole pixel. No kerning.

`make` needs Pillow, to draw the glyphs from the font files, and imports it only when it runs. `check`, and everything
else here that the tests reach, needs plain Python alone and no font: `check` holds the header and the JSON file to
each other and the header's glyphs to the SHA-256 that `make` wrote into the header's first comment.
"""

import argparse
import hashlib
import json
import os
import re
import struct
import sys
import unicodedata

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEADER = os.path.join(ROOT, "module", "build_b85_letters.h")
WIDTHS = os.path.join(ROOT, "builder", "unit-letters.json")

VERSION = 1                     # OP1F_LETTERS_VERSION: a notes file names the letters its layout was made for
FIRST, COUNT = 0x20, 224        # codes 0x20 to 0xFF
SCALE = 4                       # drawn four times as large, then boxed down
FACES = (("regular", 14.5), ("bold", 14.5), ("regular", 12))

# The codes 0x80 to 0x8B and what they stand for.
EXTRA = ("\u2192", "\u2190", "\u2191", "\u2193", "\u2022", "\u2026", "\u2013", "\u2014",
         "\u2018", "\u2019", "\u201c", "\u201d")


def char_of(code):
    """The character a code stands for, or None (advance 0, no box)."""
    if 0x20 <= code <= 0x7E or 0xA0 <= code <= 0xFF:
        return chr(code)
    if 0x80 <= code < 0x80 + len(EXTRA):
        return EXTRA[code - 0x80]
    return None


CODE_OF = {char_of(c): c for c in range(FIRST, FIRST + COUNT) if char_of(c) is not None}
FOLD = {"\u2212": "-", "\u00a0": " ", "\u2009": " ", "\u202f": " ", "\u2192": "\u2192"}


def encode(text):
    """A text in the letters' codes: a character that has no code is folded to its plain form, or to '?'."""
    out = bytearray()
    for ch in text:
        ch = FOLD.get(ch, ch)
        if ch in CODE_OF:
            out.append(CODE_OF[ch])
            continue
        plain = "".join(c for c in unicodedata.normalize("NFKD", ch) if not unicodedata.combining(c))
        out.extend(CODE_OF.get(c, 0x3F) for c in plain or "?")
    return bytes(out)


def decode(codes):
    return "".join(char_of(c) or "?" for c in codes)


# ---- the font files' own tables ------------------------------------------------------------------------------------

def sfnt_tables(data):
    count = struct.unpack_from(">H", data, 4)[0]
    tables = {}
    for i in range(count):
        tag, _, offset, length = struct.unpack_from(">4sIII", data, 12 + 16 * i)
        tables[tag.decode("latin-1")] = (offset, length)
    return tables


def font_facts(path):
    """What the font file says of itself: units a em, ascender, descender and its name table's texts by id."""
    with open(path, "rb") as f:
        data = f.read()
    tables = sfnt_tables(data)
    head = tables["head"][0]
    hhea = tables["hhea"][0]
    upm = struct.unpack_from(">H", data, head + 18)[0]
    ascender, descender = struct.unpack_from(">hh", data, hhea + 4)
    names = {}
    base = tables["name"][0]
    _, count, strings = struct.unpack_from(">HHH", data, base)
    for i in range(count):
        platform, encoding, language, nid, length, offset = struct.unpack_from(">HHHHHH", data, base + 6 + 12 * i)
        raw = data[base + strings + offset: base + strings + offset + length]
        if platform == 3 and encoding == 1 and language == 0x409:
            names[nid] = raw.decode("utf-16-be")
        elif platform == 1 and encoding == 0 and nid not in names:
            names[nid] = raw.decode("mac-roman")
    return {"upm": upm, "ascender": ascender, "descender": descender, "names": names}


# ---- the glyphs ----------------------------------------------------------------------------------------------------

def make_face(path, size):
    from PIL import Image, ImageDraw, ImageFont

    facts = font_facts(path)
    upm = facts["upm"]
    big = ImageFont.truetype(path, size * SCALE)
    units = ImageFont.truetype(path, upm)                       # at one pixel a unit: the font's own advances
    ascent = round(facts["ascender"] * size / upm)
    descent = round(-facts["descender"] * size / upm)
    pad = 8                                                     # px of room round the pen and the line
    glyphs = []
    for code in range(FIRST, FIRST + COUNT):
        ch = char_of(code)
        if ch is None:
            glyphs.append({"advance": 0, "left": 0, "top": 0, "w": 0, "h": 0, "coverage": b""})
            continue
        advance = round(units.getlength(ch) * size / upm)
        width, height = advance + 2 * pad, ascent + descent + 2 * pad
        base = pad + ascent
        img = Image.new("L", (width * SCALE, height * SCALE), 0)
        ImageDraw.Draw(img).text((pad * SCALE, base * SCALE), ch, font=big, fill=255, anchor="ls")
        small = img.resize((width, height), Image.BOX)
        levels = [(v * 15 + 127) // 255 for v in small.tobytes()]
        lit = [(i % width, i // width) for i, v in enumerate(levels) if v]
        if not lit:
            glyphs.append({"advance": advance, "left": 0, "top": 0, "w": 0, "h": 0, "coverage": b""})
            continue
        x0, x1 = min(p[0] for p in lit), max(p[0] for p in lit) + 1
        y0, y1 = min(p[1] for p in lit), max(p[1] for p in lit) + 1
        if x0 == 0 or y0 == 0 or x1 == width or y1 == height:
            raise SystemExit("glyph 0x%02X of %s does not fit its room" % (code, os.path.basename(path)))
        coverage = bytearray()
        for y in range(y0, y1):
            row = [levels[y * width + x] for x in range(x0, x1)]
            if len(row) % 2:
                row.append(0)
            coverage.extend((row[i] << 4) | row[i + 1] for i in range(0, len(row), 2))
        glyphs.append({"advance": advance, "left": x0 - pad, "top": base - y0, "w": x1 - x0, "h": y1 - y0,
                       "coverage": bytes(coverage)})
    return {"size": size, "ascent": ascent, "descent": descent, "glyphs": glyphs}


def row_bytes(w):
    return (w + 1) // 2


def glyph_data(faces):
    """The bytes the SHA-256 is taken over: for each face its ascent and descent, then for each glyph its advance,
    left, top, w and h (one byte each, left and top signed) and its coverage."""
    out = bytearray()
    for face in faces:
        out += struct.pack("<BB", face["ascent"], face["descent"])
        for g in face["glyphs"]:
            out += struct.pack("<BbbBB", g["advance"], g["left"], g["top"], g["w"], g["h"]) + g["coverage"]
    return bytes(out)


def sha_of(faces):
    return hashlib.sha256(glyph_data(faces)).hexdigest()


# ---- the two files -------------------------------------------------------------------------------------------------

def header_text(faces, fonts):
    sha = sha_of(faces)
    lines = [
        "// Generated by tools/unit_letters.py: do not edit. The letters the base draws a pack's manual with",
        "// (tools/unit_notes.py reads the same tables on the computer); their widths for the install page are",
        "// builder/unit-letters.json, written by the same run:",
        "//",
        "//   python -I tools/unit_letters.py make --regular DejaVuSansCondensed.ttf --bold DejaVuSansCondensed-Bold.ttf",
        "//",
        "// From the fonts %s (%s)" % (fonts[0]["name"], fonts[0]["version"]),
        "// and %s (%s); their licence is in THIRD-PARTY.md." % (fonts[1]["name"], fonts[1]["version"]),
        "// Faces: 0 the text (14.5 px), 1 bold, a chapter's heading (14.5 px), 2 key caps and small print (12 px).",
        "// SHA-256 of the glyph data: %s" % sha,
        "",
        "#ifndef OP1F_BUILD_B85_LETTERS_H",
        "#define OP1F_BUILD_B85_LETTERS_H",
        "",
        "#define OP1F_LETTERS_VERSION %d" % VERSION,
        "#define OP1F_LETTERS_FIRST 0x%02X                // the first code; codes run to 0xFF" % FIRST,
        "#define OP1F_LETTERS_COUNT %d                 // glyphs a face" % COUNT,
        "#define OP1F_LETTERS_FACES %d" % len(faces),
        "",
        "// A glyph: the pen moves on by `advance`; the glyph's box stands `left` px right of the pen (may be negative)",
        "// and `top` px above the baseline, `w` x `h` px. Its coverage begins at `at` in its face's coverage table:",
        "// 4 bits a pixel (0 nothing, 15 full), row by row, two pixels a byte, the left one in the high half, each row",
        "// padded to a whole byte. A glyph with no box has w and h 0.",
        "typedef struct {",
        "    unsigned char advance;",
        "    signed char left;",
        "    signed char top;",
        "    unsigned char w;",
        "    unsigned char h;",
        "    unsigned short at;",
        "} Op1fLetter;",
        "",
        "// Each face's ascent and descent, px, whole: a line's room above and below its baseline.",
        "static const unsigned char op1f_letters_ascent[OP1F_LETTERS_FACES] = { %s };" % ", ".join(
            str(f["ascent"]) for f in faces),
        "static const unsigned char op1f_letters_descent[OP1F_LETTERS_FACES] = { %s };" % ", ".join(
            str(f["descent"]) for f in faces),
    ]
    for n, face in enumerate(faces):
        cover = b"".join(g["coverage"] for g in face["glyphs"])
        lines += ["", "// Face %d: %s px, %d bytes of coverage." % (n, face["size"], len(cover)),
                  "static const Op1fLetter op1f_letters_%d[OP1F_LETTERS_COUNT] = {" % n]
        at = 0
        for code, g in enumerate(face["glyphs"], FIRST):
            lines.append("    { %d, %d, %d, %d, %d, %d },  // 0x%02X" % (
                g["advance"], g["left"], g["top"], g["w"], g["h"], at, code))
            at += len(g["coverage"])
        if at > 0xFFFF:
            raise SystemExit("face %d holds more coverage than a glyph's `at` can reach" % n)
        lines.append("};")
        lines.append("static const unsigned char op1f_letters_coverage_%d[%d] = {" % (n, len(cover)))
        for i in range(0, len(cover), 24):
            lines.append("    " + ", ".join("0x%02x" % b for b in cover[i:i + 24]) + ",")
        lines.append("};")
    lines += ["", "#endif", ""]
    return "\n".join(lines)


def widths_text(faces):
    rows = ['  {"size": %s, "ascent": %d, "descent": %d, "advance": [%s]}' % (
        json.dumps(f["size"]), f["ascent"], f["descent"], ", ".join(str(g["advance"]) for g in f["glyphs"]))
        for f in faces]
    return '{"version": %d, "faces": [\n%s\n]}\n' % (VERSION, ",\n".join(rows))


def parse_header(path=HEADER):
    """The faces as the header holds them, its letters' version and the SHA-256 its first comment names."""
    with open(path, encoding="utf-8") as f:
        text = f.read()
    version = int(re.search(r"#define OP1F_LETTERS_VERSION (\d+)", text).group(1))
    sha = re.search(r"SHA-256 of the glyph data: ([0-9a-f]{64})", text).group(1)

    def numbers(name):
        m = re.search(r"%s\[[^\]]*\] = \{([^}]*)\}" % re.escape(name), text)
        if not m:
            raise ValueError("the header has no table %s" % name)
        return [int(v, 0) for v in re.findall(r"-?(?:0x)?[0-9a-fA-F]+", m.group(1))]

    ascent, descent = numbers("op1f_letters_ascent"), numbers("op1f_letters_descent")
    faces = []
    for n in range(len(ascent)):
        m = re.search(r"op1f_letters_%d\[OP1F_LETTERS_COUNT\] = \{\n(.*?)\n\};" % n, text, re.S)
        if not m:
            raise ValueError("the header has no glyphs for face %d" % n)
        rows = [[int(v) for v in re.match(r"\s*\{([^}]*)\}", line).group(1).split(",")]
                for line in m.group(1).split("\n")]
        cover = bytes(numbers("op1f_letters_coverage_%d" % n))
        if len(rows) != COUNT:
            raise ValueError("face %d has %d glyphs, not %d" % (n, len(rows), COUNT))
        glyphs, at = [], 0
        for code, (advance, left, top, w, h, start) in enumerate(rows, FIRST):
            size = row_bytes(w) * h
            if start != at:
                raise ValueError("face %d, glyph 0x%02X: its coverage begins at %d, not %d" % (n, code, start, at))
            glyphs.append({"advance": advance, "left": left, "top": top, "w": w, "h": h,
                           "coverage": cover[start:start + size]})
            at += size
        if at != len(cover):
            raise ValueError("face %d: %d bytes of coverage, its glyphs name %d" % (n, len(cover), at))
        faces.append({"ascent": ascent[n], "descent": descent[n], "glyphs": glyphs})
    return {"version": version, "sha": sha, "faces": faces}


def check(header=HEADER, widths=WIDTHS):
    """The faults found, or an empty list."""
    faults = []
    try:
        held = parse_header(header)
    except (OSError, ValueError, AttributeError) as e:
        return ["the header: %s" % e]
    if sha_of(held["faces"]) != held["sha"]:
        faults.append("the header's glyphs do not give the SHA-256 its first comment names")
    if held["version"] != VERSION:
        faults.append("the header's version is %d, this tool's %d" % (held["version"], VERSION))
    try:
        with open(widths, encoding="utf-8") as f:
            page = json.load(f)
    except (OSError, ValueError) as e:
        return faults + ["the widths: %s" % e]
    if page.get("version") != held["version"]:
        faults.append("the widths' version is not the header's")
    if len(page.get("faces", [])) != len(FACES) or len(held["faces"]) != len(FACES):
        return faults + ["not %d faces on both sides" % len(FACES)]
    for n, (face, kept, (_, size)) in enumerate(zip(page["faces"], held["faces"], FACES)):
        if face.get("size") != size:
            faults.append("face %d: the widths say %s px, not %s" % (n, face.get("size"), size))
        for key in ("ascent", "descent"):
            if face.get(key) != kept[key]:
                faults.append("face %d: the widths' %s is not the header's" % (n, key))
        if face.get("advance") != [g["advance"] for g in kept["glyphs"]]:
            faults.append("face %d: the widths' advances are not the header's" % n)
        for code, g in enumerate(kept["glyphs"], FIRST):
            if char_of(code) is None and (g["advance"] or g["w"] or g["h"]):
                faults.append("face %d: code 0x%02X stands for nothing but has a glyph" % (n, code))
    return faults


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="command", required=True)
    mk = sub.add_parser("make", help="write the header and the widths from the two font files")
    mk.add_argument("--regular", required=True, help="DejaVuSansCondensed.ttf")
    mk.add_argument("--bold", required=True, help="DejaVuSansCondensed-Bold.ttf")
    sub.add_parser("check", help="hold the header and the widths to each other and to the header's SHA-256")
    args = ap.parse_args(argv)
    if args.command == "make":
        paths = {"regular": args.regular, "bold": args.bold}
        fonts = []
        for key in ("regular", "bold"):
            names = font_facts(paths[key])["names"]
            fonts.append({"name": names.get(4, names.get(1, key)), "version": names.get(5, "no version")})
        faces = [make_face(paths[key], size) for key, size in FACES]
        with open(HEADER, "w", encoding="utf-8", newline="\n") as f:
            f.write(header_text(faces, fonts))
        with open(WIDTHS, "w", encoding="utf-8", newline="\n") as f:
            f.write(widths_text(faces))
        for n, face in enumerate(faces):
            print("face %d: %s px, ascent %d, descent %d, %d bytes of coverage" % (
                n, face["size"], face["ascent"], face["descent"], sum(len(g["coverage"]) for g in face["glyphs"])))
        print("module/build_b85_letters.h: %d bytes; sha256 %s" % (os.path.getsize(HEADER), sha_of(faces)))
    faults = check()
    for fault in faults:
        print("fault: " + fault)
    if not faults:
        print("the header and the widths agree")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
