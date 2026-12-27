"""A listed pack's notes file, from its listing entry to the file's bytes (builder/unit-notes.mjs), and the pictures in
it (builder/unit-pictures.mjs, the page's own PNG decoder), held to tools/unit_notes.py, the computer's model of the
base's reader.

Everything here is made up: the entries, the repository they name, the manuals and the PNG files, which this test makes
itself (every colour type and row filter the decoder reads, and the forms it refuses). Node runs the page's modules
twice, in two separate runs, with a stand-in download; the tests read what they wrote. Skipped when node is not at
hand.
"""

import json
import math
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
BUILDER = os.path.join(ROOT, "builder")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import unit_notes  # noqa: E402

PAGE_MANUAL = "# made-up pack\n\nThe page's manual.\n\n## On the page\n\nLong words for the page.\n"
UNIT_MANUAL = """# made-up pack

A made-up manual for the unit.

## Play

| Key | What it does |
| --- | --- |
| turn | Changes the value. |

![A picture given](shots/one.png)

## Pictures that fail

![Nobody serves this one](shots/gone.png)

![This one cannot be decoded](shots/bad.png)
"""
# Past the unit's 1,048,576 bytes within the page's limits (a manual of at most 64 KB): twelve pictures of noise (about
# 54 KB each on the unit) and a manual of 16,000 key caps of one letter (a frame and a text each, about 29 bytes: within
# the unit's 32,768 ops).
NOISE = 12                                      # pictures of noise, the most a manual may have without a cover
HEAVY = "# made-up pack\n\n" + "".join("![noise %d](shots/n%d.png)\n\n" % (n, n) for n in range(NOISE)) + "`a`" * 16000 + "\n"

# ---- PNG files, made here --------------------------------------------------------------------------------------------

CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}


def chunk(name, data):
    return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if pa <= pb and pa <= pc else b if pb <= pc else c


def filtered(kind, row, prev, bpp):
    out = bytearray()
    for i, x in enumerate(row):
        a = row[i - bpp] if i >= bpp else 0
        b = prev[i]
        c = prev[i - bpp] if i >= bpp else 0
        out.append((x - (0, a, b, (a + b) >> 1, paeth(a, b, c))[kind]) & 0xFF)
    return bytes(out)


def png(w, h, ctype, depth, rows, filters=(0, 1, 2, 3, 4), interlace=0, palette=None, trns=None):
    """A PNG of packed rows (each row's bytes as the colour type and depth lay them), each row under the next filter."""
    bpp = max(1, CHANNELS[ctype] * depth // 8)
    raw, prev = bytearray(), bytes(len(rows[0]))
    for y, row in enumerate(rows):
        kind = filters[y % len(filters)]
        raw.append(kind)
        raw += filtered(kind, row, prev, bpp)
        prev = row
    out = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, depth, ctype, 0, 0, interlace))
    if palette is not None:
        out += chunk(b"PLTE", palette)
    if trns is not None:
        out += chunk(b"tRNS", trns)
    return out + chunk(b"IDAT", zlib.compress(bytes(raw))) + chunk(b"IEND", b"")


def packed(values, depth):
    """Samples of `depth` bits packed into bytes, high bits first, the last byte padded."""
    out, acc, n = bytearray(), 0, 0
    for v in values:
        acc = (acc << depth) | v
        n += depth
        if n == 8:
            out.append(acc)
            acc, n = 0, 0
    if n:
        out.append(acc << (8 - n))
    return bytes(out)


def noise(seed, count, most=256):
    x, out = seed, []
    for _ in range(count):
        x = (x * 1103515245 + 12345) & 0x7FFFFFFF
        out.append((x >> 16) % most)
    return out


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def over_black(r, g, b, a):
    return rgb565((r * a + 127) // 255, (g * a + 127) // 255, (b * a + 127) // 255)


W, H = 7, 5                                     # 7 wide: rows of 1, 2 and 4 bits end inside a byte


def cases():
    """{name: (png bytes, the RGBA of each pixel as the standard reads it)}: each colour type and depth, five filters."""
    out = {}
    n = W * H
    for depth in (1, 2, 4, 8):
        most = (1 << depth) - 1
        v = noise(depth, n, most + 1)
        clear = v[3]
        rows = [packed(v[y * W:(y + 1) * W], depth) for y in range(H)]
        rgba = [(round(x * 255 / most),) * 3 + (0 if x == clear else 255,) for x in v]
        out["grey%d" % depth] = (png(W, H, 0, depth, rows, trns=struct.pack(">H", clear)), rgba)
        colours = min(most + 1, 9)
        pal = noise(100 + depth, 3 * colours)
        alphas = noise(200 + depth, colours - 1)            # the last colour has no alpha in tRNS: opaque
        idx = noise(300 + depth, n, colours)
        rows = [packed(idx[y * W:(y + 1) * W], depth) for y in range(H)]
        rgba = [tuple(pal[3 * i:3 * i + 3]) + (alphas[i] if i < len(alphas) else 255,) for i in idx]
        out["palette%d" % depth] = (png(W, H, 3, depth, rows, palette=bytes(pal), trns=bytes(alphas)), rgba)
    c = noise(7, 3 * n)
    clear = tuple(c[6:9])
    rows = [bytes(c[3 * W * y:3 * W * (y + 1)]) for y in range(H)]
    rgba = [tuple(c[3 * i:3 * i + 3]) + (0 if tuple(c[3 * i:3 * i + 3]) == clear else 255,) for i in range(n)]
    out["rgb"] = (png(W, H, 2, 8, rows, trns=struct.pack(">HHH", *clear)), rgba)
    c = noise(8, 2 * n)
    rows = [bytes(c[2 * W * y:2 * W * (y + 1)]) for y in range(H)]
    out["greyalpha"] = (png(W, H, 4, 8, rows), [(c[2 * i],) * 3 + (c[2 * i + 1],) for i in range(n)])
    c = noise(9, 4 * n)
    rows = [bytes(c[4 * W * y:4 * W * (y + 1)]) for y in range(H)]
    out["rgba"] = (png(W, H, 6, 8, rows), [tuple(c[4 * i:4 * i + 4]) for i in range(n)])
    return out


def scaled(w0, h0, rgba, width, height):
    """The decoder's scaling, worked out here: the area each target pixel covers, alpha-weighed, in whole numbers."""
    scale = min(1, width / w0, height / h0)
    w = max(1, min(width, math.floor(w0 * scale + 0.5)))
    h = max(1, min(height, math.floor(h0 * scale + 0.5)))

    def share(num, den):
        return (2 * num + den) // (2 * den)

    def cover(n, m, i):
        lo, hi = i * n, (i + 1) * n
        return [(k, min(hi, (k + 1) * m) - max(lo, k * m)) for k in range(n) if min(hi, (k + 1) * m) > max(lo, k * m)]
    out = []
    for j in range(h):
        for i in range(w):
            A = R = G = B = 0
            for y, wy in cover(h0, h, j):
                for x, wx in cover(w0, w, i):
                    r, g, b, a = rgba[y * w0 + x]
                    k = a * wx * wy
                    A, R, G, B = A + k, R + r * k, G + g * k, B + b * k
            a = share(A, w0 * h0)
            r, g, b = (share(R, A), share(G, A), share(B, A)) if A else (0, 0, 0)
            out.append(over_black(r, g, b, a))
    return w, h, out


def refused():
    """PNGs the decoder refuses, each with a word its reason holds."""
    rows = [bytes(noise(y, 3 * W)) for y in range(H)]
    good = png(W, H, 2, 8, rows)
    idat = good.index(b"IDAT")
    damaged = bytearray(good)
    damaged[idat + 8] ^= 0xFF                                    # a byte of the image data: its CRC no longer holds
    raw = bytes([5]) + bytes(3 * W)
    bad_filter = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, 1, 8, 2, 0, 0, 0)) + \
        chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")
    wide = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 5000, 1, 8, 2, 0, 0, 0)) + \
        chunk(b"IDAT", zlib.compress(bytes(1 + 3 * 5000))) + chunk(b"IEND", b"")
    return {
        "interlaced": (png(W, H, 2, 8, rows, interlace=1), "interlaced"),
        "sixteen": (png(W, H, 2, 16, [r + r for r in rows]), "16 bits"),
        "damaged": (bytes(damaged), "damaged"),
        "cut": (good[:len(good) // 2], "past its end"),
        "filter": (bad_filter, "filter"),
        "wide": (wide, "5000 x 1"),
        "index": (png(W, 1, 3, 8, [bytes([0, 1, 2, 3, 4, 5, 6])], palette=bytes(6)), "palette"),
        "text": (b"not a picture at all", "not a PNG"),
    }


# a picture for the page that is a real one: 480 x 224, a gradient, opaque; the pack's own, 200 x 160 with a clear ground
ONE = png(480, 224, 2, 8, [bytes((x + y) & 0xFF for x in range(480) for _ in range(3)) for y in range(224)])
COVER = png(200, 160, 6, 8, [bytes(v for x in range(200) for v in ((0, 0, 0, 0) if (x // 10 + y // 10) % 2 else (40, 40, 40, 255)))
                              for y in range(160)])
# the cover's turn, unscaled: clear, too faint, dark grey, coloured, half-clear light grey
TURN = png(5, 1, 6, 8, [bytes([0, 0, 0, 0, 90, 90, 90, 24, 50, 50, 50, 255, 200, 30, 30, 255, 220, 220, 220, 128])], filters=(0,))
NOISES = [png(240, 112, 2, 8, [bytes(noise(1000 * n + y, 3 * 240)) for y in range(112)], filters=(0,)) for n in range(NOISE)]

SCRIPT = r"""
import { readFileSync, writeFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import { join } from "node:path";
const job = JSON.parse(readFileSync(process.argv[process.argv.length - 1], "utf8"));
const N = await import(pathToFileURL(join(job.builder, "unit-notes.mjs")).href);
const D = await import(pathToFileURL(join(job.builder, "unit-pictures.mjs")).href);
const letters = JSON.parse(readFileSync(join(job.builder, "unit-letters.json"), "utf8"));
const bytesOf = (name) => new Uint8Array(readFileSync(join(job.pngs, name)));

const RAW = "https://raw.githubusercontent.com/someone/made-up/refs/heads/main/";
const asked = [];
const serve = (files) => async (url) => { asked.push(url); const f = files[url.slice(RAW.length)];
  if (f === undefined) return { ok: false, status: 404, arrayBuffer: async () => new ArrayBuffer(0) };
  const b = typeof f === "string" ? new TextEncoder().encode(f) : f;
  return { ok: true, status: 200, arrayBuffer: async () => b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength) }; };
const files = { "docs/manual.md": job.pageManual, "docs/unit.md": job.unitManual, "docs/shots/one.png": bytesOf("one.png"),
  "docs/shots/bad.png": bytesOf("interlaced.png"), "picture.png": bytesOf("cover.png") };

const entry = (more = {}) => ({ id: "made-up", author: "someone", status: "listed", categories: ["effects", "tools"],
  description: "A made-up pack for a test.", repository: "https://github.com/someone/made-up", follow: "main",
  path: "made-up.pack", version: 4, firmware: "1.7.3", needs: ["base"], folders: [], picture: { path: "picture.png" },
  manual: { path: "docs/manual.md", unit: "docs/unit.md" }, ...more });
const out = {};
const put = async (key, e, served = files, name, more = {}) => {
  asked.length = 0;
  const r = await N.notesForEntry(e, { name, get: serve(served), letters, ...more });
  writeFileSync(join(job.out, key + ".ofn"), r.bytes);
  out[key] = { path: r.path, manual: r.manual, pictures: r.pictures, cover: r.cover, asked: asked.slice() };
};
await put("unit", entry());
if (!job.once) {
  await put("again", entry());
  await put("path", entry({ manual: { path: "docs/manual.md" } }), files, "Made Up");
  await put("none", entry({ manual: undefined }));
  const lost = { ...files }; delete lost["docs/unit.md"];
  await put("lost", entry(), lost);
  await put("bare", entry({ manual: undefined, picture: undefined }));
  // past the unit's 1,048,576 bytes: the pictures go first, then the manual
  const noisy = { ...files, "docs/unit.md": job.heavy };
  for (let n = 0; n < job.noise; n++) noisy["docs/shots/n" + n + ".png"] = bytesOf("n" + n + ".png");
  await put("heavy", entry({ picture: undefined }), noisy);
  // past the unit's ops (a cap lowered for the test): the manual goes, the facts and the cover stay
  await put("capped", entry(), files, undefined, { opsMost: 5 });
  // past the unit's letters in the texts (a cap lowered for the test): the same
  await put("lettered", entry(), files, undefined, { codesMost: 40 });
  // one picture file shown twice: each use its own slot
  await put("twice", entry(), { ...files, "docs/unit.md": "# made-up pack\n\nTwice.\n\n![first](shots/one.png)\n\n![again](shots/one.png)\n" });
  let refused = "";
  try { await N.notesForEntry(entry(), { name: "a/b", get: serve(files), letters }); } catch (e) { refused = e.message; }
  out.refused = refused;
  out.node = [typeof N.notesForEntry, typeof N.browserPicturePixels];
  // the decoder alone: each case unscaled, a scaled one, the cover's turn, and what it refuses
  out.decoded = {};
  for (const name of job.cases) { const p = await D.pngPixels(bytesOf(name + ".png"), { width: 240, height: 112 }); out.decoded[name] = { w: p.w, h: p.h, pixels: Array.from(p.pixels) }; }
  const s = await D.pngPixels(bytesOf("rgba.png"), { width: 3, height: 3 });
  out.scaled = { w: s.w, h: s.h, pixels: Array.from(s.pixels) };
  const t = await D.pngPixels(bytesOf("turn.png"), { width: 160, height: 96, kind: "cover" });
  out.turn = Array.from(t.pixels);
  out.refusals = {};
  for (const name of job.refused) { try { await D.pngPixels(bytesOf(name + ".png"), { width: 240, height: 112 }); out.refusals[name] = null; } catch (e) { out.refusals[name] = e.message; } }
}
writeFileSync(join(job.out, "said.json"), JSON.stringify(out));
"""


def run_node(node, job, folder):
    path = os.path.join(folder, "job.json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump(job, f)
    done = subprocess.run([node, "--input-type=module", "-e", SCRIPT, path], capture_output=True, text=True, timeout=120)
    if done.returncode:
        raise AssertionError("node: " + done.stdout + done.stderr)
    with open(os.path.join(job["out"], "said.json"), encoding="utf-8") as f:
        return json.load(f)


class ANotesFileFromAnEntry(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        node = shutil.which("node")
        if not node:
            raise unittest.SkipTest("node is needed")
        cls.folder = tempfile.mkdtemp(prefix="open-field-unit-notes-")
        pngs = os.path.join(cls.folder, "pngs")
        os.mkdir(pngs)
        cls.cases, cls.refused = cases(), refused()
        made = {"one": ONE, "cover": COVER, "turn": TURN, "interlaced": cls.refused["interlaced"][0]}
        made.update({name: b for name, (b, _) in cls.cases.items()})
        made.update({name: b for name, (b, _) in cls.refused.items()})
        made.update({"n%d" % n: b for n, b in enumerate(NOISES)})
        for name, b in made.items():
            with open(os.path.join(pngs, name + ".png"), "wb") as f:
                f.write(b)
        job = {"builder": BUILDER, "out": cls.folder, "pngs": pngs, "pageManual": PAGE_MANUAL, "unitManual": UNIT_MANUAL,
               "heavy": HEAVY, "noise": NOISE, "cases": sorted(cls.cases), "refused": sorted(cls.refused)}
        cls.said = run_node(node, job, cls.folder)
        # a second, separate run from the same bytes: the same file
        cls.second = os.path.join(cls.folder, "second")
        os.mkdir(cls.second)
        run_node(node, dict(job, out=cls.second, once=True), cls.second)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.folder, ignore_errors=True)

    def notes(self, key):
        return unit_notes.read(os.path.join(self.folder, key + ".ofn"))     # raises on whatever the unit refuses

    def raw(self, key, folder=None):
        with open(os.path.join(folder or self.folder, key + ".ofn"), "rb") as f:
            return f.read()

    def test_the_file_is_read_with_the_entry_s_facts_under_the_pack_s_name(self):
        notes = self.notes("unit")
        self.assertEqual(self.said["unit"]["path"], "manuals/made-up.ofn")
        self.assertEqual(self.said["path"]["path"], "manuals/Made Up.ofn")
        self.assertEqual((notes["author"], notes["kind"], notes["pack_version"]), ("someone", "effects", 4))
        self.assertEqual(notes["description"], "A made-up pack for a test.")
        self.assertIn("a/b", self.said["refused"])
        self.assertEqual(self.said["node"], ["function", "undefined"])        # node needs no browser; no canvas decoder

    def test_the_unit_s_manual_is_taken_before_the_page_s(self):
        notes = self.notes("unit")
        self.assertEqual([t for _, t in notes["chapters"]], ["about", "Play", "Pictures that fail"])
        self.assertEqual(notes["tag"], zlib.crc32(b"1", zlib.crc32(UNIT_MANUAL.encode("utf-8"))))
        asked = self.said["unit"]["asked"]
        self.assertTrue(any(url.endswith("/docs/unit.md") for url in asked))
        self.assertFalse(any(url.endswith("/docs/manual.md") for url in asked))
        self.assertEqual(self.said["unit"]["manual"], {"path": "docs/unit.md", "forTheUnit": True, "chapters": 3, "error": None})
        path = self.notes("path")                                              # with no `unit`, the manual's own
        self.assertEqual([t for _, t in path["chapters"]], ["about", "On the page"])
        self.assertEqual(self.said["path"]["manual"]["forTheUnit"], False)

    def test_a_picture_that_fails_is_drawn_as_its_words_and_the_file_still_reads(self):
        notes = self.notes("unit")
        self.assertEqual(len([op for op in notes["ops"] if op[0] == "picture"]), 1)
        self.assertEqual((notes["pictures"][0]["w"], notes["pictures"][0]["h"]), (240, 112))
        small = [w for op in notes["ops"] if op[0] == "text" and op[3] == 2 for w in [unit_notes.letters.decode(op[5])]]
        self.assertIn("Nobody serves this one", " ".join(small))
        self.assertIn("This one cannot be decoded", " ".join(small))
        shown = [(p["path"], p["shown"]) for p in self.said["unit"]["pictures"]]
        self.assertEqual(shown, [("docs/shots/one.png", True), ("docs/shots/gone.png", False), ("docs/shots/bad.png", False)])
        errors = [p["error"] for p in self.said["unit"]["pictures"]]
        self.assertIsNone(errors[0])
        self.assertIn("404", errors[1])
        self.assertIn("interlaced", errors[2])

    def test_the_picture_s_pixels_are_the_png_s_scaled_down(self):
        notes = self.notes("unit")
        rows = notes["pictures"][0]["rows"]
        # one.png's pixel (x, y) is grey (x + y) & 255; each of the picture's is the average of a 2 x 2 square of them
        for x, y in ((0, 0), (5, 3), (100, 50), (239, 111)):
            s = (2 * x + 2 * y) % 256                                          # s, s + 1, s + 1, s + 2: none wraps here
            self.assertLessEqual(s, 253)
            self.assertEqual(rows[y][x], rgb565(s + 1, s + 1, s + 1), (x, y))

    def test_the_cover_s_index_is_the_header_s(self):
        notes = self.notes("unit")
        self.assertEqual(len(notes["pictures"]), 2)
        self.assertEqual(notes["cover"], 1)
        self.assertEqual((notes["pictures"][1]["w"], notes["pictures"][1]["h"]), (120, 96))
        self.assertEqual(self.said["unit"]["cover"], {"shown": True, "error": None})
        bare = self.notes("bare")
        self.assertEqual((bare["cover"], bare["pictures"]), (0xFF, []))
        self.assertIsNone(self.said["bare"]["cover"])

    def test_no_manual_gives_the_facts_and_no_chapters(self):
        for key in ("none", "lost"):
            with self.subTest(key=key):
                notes = self.notes(key)
                self.assertEqual((notes["chapters"], notes["ops"], notes["height"], notes["tag"]), ([], [], 0, 0))
                self.assertEqual(notes["description"], "A made-up pack for a test.")
                self.assertEqual(notes["cover"], 0)                            # the cover alone
        self.assertIsNone(self.said["none"]["manual"])
        self.assertEqual(self.said["none"]["pictures"], [])
        lost = self.said["lost"]["manual"]
        self.assertEqual((lost["path"], lost["chapters"]), ("docs/unit.md", 0))
        self.assertIn("404", lost["error"])

    def test_past_the_unit_s_most_the_pictures_go_first(self):
        # (the manual's own turn, after the pictures, can't come within the page's 64 KB manual: about 640 KB at most)
        self.assertLess(len(HEAVY.encode("utf-8")), 65536)
        heavy = self.notes("heavy")
        self.assertLessEqual(len(self.raw("heavy")), 1048576)
        self.assertGreater(len(heavy["ops"]), 30000)                            # the manual stays, whole
        self.assertEqual(heavy["pictures"], [])                                 # its pictures went
        self.assertFalse([op for op in heavy["ops"] if op[0] == "picture"])
        said = self.said["heavy"]
        self.assertIsNone(said["manual"]["error"])
        self.assertEqual(said["manual"]["chapters"], 1)
        self.assertEqual(len(said["pictures"]), NOISE)
        self.assertTrue(all(not p["shown"] and "1048576" in p["error"] for p in said["pictures"]), said["pictures"][0])
        small = " ".join(unit_notes.letters.decode(op[5]) for op in heavy["ops"] if op[0] == "text" and op[3] == 2)
        self.assertIn("noise 11", small)                                        # each shown as its words

    def test_past_the_unit_s_letters_the_manual_goes_and_the_facts_stay(self):
        lettered = self.notes("lettered")
        self.assertEqual((lettered["chapters"], lettered["ops"]), ([], []))
        self.assertEqual((lettered["description"], lettered["cover"]), ("A made-up pack for a test.", 0))
        error = self.said["lettered"]["manual"]["error"]
        self.assertIn("made-up", error)
        self.assertIn("letters", error)
        self.assertIn("at most 40", error)

    def test_a_picture_file_shown_twice_is_two_slots_each_drawn_once(self):
        raw = self.raw("twice")
        # from the file itself, not through the model: the picture ops' indexes
        ops_at, ops_size = struct.unpack_from("<II", raw, 24)
        at, indexes = ops_at, []
        while at < ops_at + ops_size:
            kind, n = raw[at], raw[at + 1]
            if kind == 6:
                indexes.append(raw[at + 2 + 6])
            at += 2 + n
        self.assertEqual(indexes, [0, 1])
        self.assertEqual(len(indexes), len(set(indexes)))
        twice = self.notes("twice")                                                # and the model reads it
        self.assertEqual(len(twice["pictures"]), 3)                                # two slots and the cover
        self.assertEqual(twice["pictures"][0]["rows"], twice["pictures"][1]["rows"])
        self.assertEqual([(p["path"], p["shown"]) for p in self.said["twice"]["pictures"]], [("docs/shots/one.png", True)])

    def test_past_the_unit_s_ops_the_manual_goes_and_the_facts_stay(self):
        capped = self.notes("capped")
        self.assertEqual((capped["chapters"], capped["ops"], capped["height"]), ([], [], 0))
        self.assertEqual(capped["description"], "A made-up pack for a test.")
        self.assertEqual(capped["cover"], 0)                                    # the cover stays
        said = self.said["capped"]
        self.assertIn("made-up", said["manual"]["error"])
        self.assertIn("at most 5", said["manual"]["error"])
        self.assertEqual(said["manual"]["chapters"], 0)

    def test_the_same_inputs_give_the_same_bytes_in_two_separate_runs(self):
        self.assertEqual(self.raw("unit"), self.raw("again"))
        self.assertEqual(self.raw("unit"), self.raw("unit", self.second))
        self.assertEqual(struct.unpack_from("<I", self.raw("unit"), 8)[0], len(self.raw("unit")))

    # the decoder alone (unit-pictures.mjs), held to what the PNG standard says each pixel is

    def test_every_colour_type_depth_and_filter_reads_as_the_standard_says(self):
        for name, (_, rgba) in self.cases.items():
            with self.subTest(case=name):
                got = self.said["decoded"][name]
                self.assertEqual((got["w"], got["h"]), (W, H))                  # never enlarged
                self.assertEqual(got["pixels"], [over_black(*p) for p in rgba])

    def test_a_picture_is_scaled_down_by_the_area_each_pixel_covers(self):
        w, h, pixels = scaled(W, H, self.cases["rgba"][1], 3, 3)
        self.assertEqual((self.said["scaled"]["w"], self.said["scaled"]["h"]), (w, h))
        self.assertEqual((w, h), (3, 2))
        self.assertEqual(self.said["scaled"]["pixels"], pixels)

    def test_the_cover_is_turned_for_the_unit_s_black(self):
        grey = 255 - 50                                                        # its lightness turned round
        half = 255 - 220
        self.assertEqual(self.said["turn"], [0, 0, rgb565(grey, grey, grey), rgb565(200, 30, 30), over_black(half, half, half, 128)])

    def test_what_it_cannot_read_is_refused_with_its_reason(self):
        for name, (_, word) in self.refused.items():
            with self.subTest(case=name):
                self.assertIsNotNone(self.said["refusals"][name])
                self.assertIn(word, self.said["refusals"][name])


if __name__ == "__main__":
    unittest.main()
