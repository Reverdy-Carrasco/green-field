"""Base 85, the manual reader (module/build_b85_reader.cpp): tools/tests/host/reader_test.cpp built once for a 32-bit
target and run once on a list of jobs. The notes files: tools/unit_notes.py's sample, one the install page's code makes
through node from a made-up manual (builder/validate-unit-manual.mjs), and variants of the sample bent in every way the
model's `read` refuses, plus a seeded run of bytes changed at random. Each verdict of the reader's (read or refused)
is the model's; each window it draws at several places, as the unit's frame shows it, equals the model's `draw` at that
place pixel for pixel but the scroll mark's columns (x 472 to 475), where the mark stands. Also the place (T1, T4, PG
DN, PG UP, a turn) and the thumb, inside the harness. Built with emscripten and node where both are at hand, else with
Visual Studio's compiler for x86; skipped where neither is. And the tree's side: the source and the picture listed,
the picture's places, the reader's frame work called from PACKS's.

  python -I -m unittest discover -s tools/tests -p "test_b85_reader.py"
"""
import os
import random
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

from test_b75_perfs import ROOT, HOST, load, vcvarsall  # noqa: F401  (the same compiler search)

sys.path.insert(0, os.path.join(ROOT, "tools"))
import unit_notes  # noqa: E402

MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(HOST, "reader_test.cpp")
W, H = 480, 224
MARK = range(472, 476)
FEWEST_REFUSED = 42

MANUAL = """# made up

A manual made up for the test: every kind of line the page lays out, with **bold** words and `shift` + `T3` keys.

## First steps

`shift` + `T3`

1. Hold `shift` and press `T1`: the first step, long enough to wrap onto a second line of the window's text.
2. Turn the **blue** knob.
3. Press `T4`.

> A note: greyer text beside an ochre bar, which runs on over two lines of the layout to show the bar's height.

## The knobs

- `blue` the first
- `ochre` the second
- `grey` the third
- `orange` the fourth

| Key | What it does |
| --- | --- |
| `T1` | Back. |
| `T2` | On, \u2192 and \u2190, caf\u00e9 \u2014 \u201cquoted\u201d. |

## A long chapter

""" + "\n\n".join("Paragraph %d of the long chapter, which only makes the layout taller than a few windows so that the "
                  "place can go deep into it." % i for i in range(1, 13)) + "\n"


def build(out):
    """The harness built: the command that runs it, or None when no compiler is at hand."""
    if shutil.which("em++") and shutil.which("node"):
        js = os.path.join(out, "reader_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
        return ["node", js]
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /O2 /DOP1F_HOST /I "%s" /Fe:reader_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return [os.path.join(out, "reader_test.exe")]


def bent(sample):
    """Variants of the sample, each bent in one way: (name, bytes)."""
    notes = unit_notes.parse(sample)
    head = struct.unpack_from("<4sHHIIHBBIIIIB", sample, 0)
    chapters, pictures, ops_at, ops_size, table_at = head[6], head[7], head[9], head[10], head[11]
    out = []

    def patch(name, at, fmt, value, data=sample):
        b = bytearray(data)
        struct.pack_into(fmt, b, at, value)
        out.append((name, bytes(b)))

    def sized(b):
        b = bytearray(b)
        struct.pack_into("<I", b, 8, len(b))
        return bytes(b)

    out.append(("shorter than its header", sample[:200]))
    out.append(("over a megabyte", sized(sample + bytes(1048577 - len(sample)))))
    patch("another magic", 0, "<4s", b"OFN2")
    patch("format 2", 4, "<H", 2)
    patch("a size not the file's", 8, "<I", len(sample) + 1)
    out.append(("a byte more than the header says", sample + b"\0"))
    patch("26 chapters", 18, "<B", 26)
    patch("13 pictures", 19, "<B", 13)
    patch("the ops inside the chapters", 24, "<I", 256 + 32 * chapters - 4)
    patch("the ops past the file", 28, "<I", len(sample))
    patch("ops with no place", 24, "<I", 0)
    patch("the picture table inside the ops", 32, "<I", ops_at + 4)
    patch("the picture table past the file", 32, "<I", len(sample) - 4)
    patch("the cover not among the pictures", 36, "<B", pictures)
    patch("an author with no zero", 64, "<32s", b"x" * 32)
    patch("a kind with no zero", 96, "<16s", b"x" * 16)
    patch("a description with no zero", 112, "<144s", b"x" * 144)
    patch("a chapter's title with no zero", 256 + 4, "<28s", b"x" * 28)
    pic = table_at
    patch("a picture of width 0", pic, "<H", 0)
    patch("a picture of height 0", pic + 2, "<H", 0)
    patch("a picture before the table's end", pic + 4, "<I", table_at)
    patch("a picture past the file", pic + 8, "<I", len(sample))
    where = struct.unpack_from("<I", sample, pic + 4)[0]
    patch("a picture's row starting inside its starts", where, "<I", 4)
    patch("a picture's row starting past its part", where + 4, "<I", 0xFFFFFF)
    first_row = where + struct.unpack_from("<I", sample, where)[0]
    patch("a piece of 0", first_row, "<B", 0)
    patch("a piece of 128", first_row, "<B", 128)
    patch("a picture one pixel narrower", pic, "<H", notes["pictures"][0]["w"] - 1)
    patch("a picture one pixel wider", pic, "<H", notes["pictures"][0]["w"] + 1)
    # the ops, found one by one
    p, ops = ops_at, []
    while p < ops_at + ops_size:
        ops.append(p)
        p += 2 + sample[p + 1]
    text = next(q for q in ops if sample[q] == 1)
    picture_op = next(q for q in ops if sample[q] == 6)
    patch("a text in face 3", text + 2 + 6, "<B", 3)
    patch("a picture op naming picture 1", picture_op + 2 + 6, "<B", 1)
    patch("a text op of 8 bytes", text + 1, "<B", 8)
    patch("an op running past the ops", ops[-1] + 1, "<B", 250)
    patch("the ops one byte short", 28, "<I", ops_size - 1)
    # ops out of measure (the contract's section 4), and the review's worst ops, refused by both
    rule, bar, frame, dot = (next(q for q in ops if sample[q] == k) for k in (2, 3, 4, 5))
    height = struct.unpack_from("<I", sample, 20)[0]
    patch("a text at x 480", text + 2, "<H", 480)
    patch("a text on the layout's height", text + 4, "<I", height)
    patch("a rule to x 481", rule + 4, "<H", 481)
    patch("a rule of no length", rule + 4, "<H", struct.unpack_from("<H", sample, rule + 2)[0])
    patch("a bar 33 wide", bar + 12, "<B", 33)
    patch("a bar 255 wide", bar + 12, "<B", 255)
    patch("a bar of no height", bar + 8, "<I", struct.unpack_from("<I", sample, bar + 4)[0])
    patch("a bar at x 480", bar + 2, "<H", 480)
    patch("a bar 4097 tall", bar + 8, "<I", struct.unpack_from("<I", sample, bar + 4)[0] + 4097)
    patch("a bar 4096 tall (read)", bar + 8, "<I", struct.unpack_from("<I", sample, bar + 4)[0] + 4096)
    patch("a frame of radius 17", frame + 14, "<B", 17)
    patch("a frame 4097 tall", frame + 10, "<I", struct.unpack_from("<I", sample, frame + 4)[0] + 4097)
    patch("a frame to x 65535", frame + 8, "<H", 65535)
    patch("a dot of radius 17", dot + 8, "<B", 17)
    patch("a dot of radius 255", dot + 8, "<B", 255)
    patch("a dot at x 480", dot + 2, "<H", 480)
    patch("a picture at x 241", picture_op + 2, "<H", 480 - notes["pictures"][0]["w"] + 1)
    patch("a picture on the layout's height", picture_op + 4, "<I", height)
    patch("a layout 262145 px tall", 20, "<I", 262145)
    # what is read
    tall = bytearray(sample)
    struct.pack_into("<I", tall, frame + 10, struct.unpack_from("<I", sample, frame + 4)[0] + 4096)
    patch("a frame 4096 tall, radius 16", frame + 14, "<B", 16, data=bytes(tall))
    patch("a picture at x 240", picture_op + 2, "<H", 480 - notes["pictures"][0]["w"])
    patch("an op of a kind the unit does not know", ops[1], "<B", 9)
    patch("a cover of none", 36, "<B", 0xFF)
    patch("letters of another version (read, not drawn)", 6, "<H", 7)
    return out


def fuzzed(sample, count, seed=83):
    rng = random.Random(seed)
    out = []
    for n in range(count):
        b = bytearray(sample)
        for _ in range(rng.choice((1, 1, 2, 3))):
            at = rng.randrange(0, 600) if rng.random() < 0.6 else rng.randrange(len(b))
            b[at] = rng.randrange(256)
        out.append(("random %d" % n, bytes(b)))
    return out


def model_verdict(data):
    try:
        return unit_notes.parse(data), None
    except unit_notes.Refused as e:
        return None, str(e)


class Reader(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dir = tempfile.mkdtemp(prefix="reader-")
        cls.run_cmd = build(cls.dir)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.dir, ignore_errors=True)

    def notes_from_node(self):
        if not shutil.which("node"):
            self.skipTest("needs node")
        md = os.path.join(self.dir, "manual.md")
        with open(md, "w", encoding="utf-8") as f:
            f.write(MANUAL)
        ofn = os.path.join(self.dir, "made up.ofn")
        done = subprocess.run(["node", os.path.join(ROOT, "builder", "validate-unit-manual.mjs"), md, ofn, "--name", "made up",
                               "--version", "3", "--author", "someone", "--kind", "utility", "--description",
                               "A made-up manual."], capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        with open(ofn, "rb") as f:
            return f.read()

    def test_reading_and_drawing_as_the_model(self):
        if self.run_cmd is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        sample = unit_notes.sample()
        made = self.notes_from_node()
        files = [("sample", sample), ("made up", made)] + bent(sample) + fuzzed(sample, 300)
        paths, jobs, draws = {}, [], []
        for n, (name, data) in enumerate(files):
            path = os.path.join(self.dir, "f%03d.ofn" % n)
            with open(path, "wb") as f:
                f.write(data)
            paths[path] = (name, data)
            jobs.append("check\t%s" % path)
        fuzz_drawn = 0
        for path, (name, data) in paths.items():
            notes, why = model_verdict(data)
            if notes is None:
                continue
            if name in ("sample", "made up"):
                deepest = max(0, notes["height"] - H)
                tops = sorted({0, 19, 190, deepest // 3, deepest // 2 + 7, deepest})
            elif name.startswith("random"):
                if fuzz_drawn >= 12:
                    continue
                fuzz_drawn += 1
                tops = [0, 100]
            else:
                tops = [0]
            for top in tops:
                raw = os.path.join(self.dir, "w%04d.raw" % len(draws))
                draws.append((path, top, raw))
                jobs.append("draw\t%s\t%d\t%s" % (path, top, raw))
        job_file = os.path.join(self.dir, "jobs.txt")
        with open(job_file, "w", encoding="utf-8") as f:
            f.write("\n".join(jobs) + "\n")
        done = subprocess.run(self.run_cmd + [job_file], capture_output=True, text=True, errors="replace")
        self.assertEqual(done.returncode, 0, done.stdout[-3000:] + done.stderr)
        self.assertIn("reader host test: ok", done.stdout)
        self.assertGreaterEqual(len(re.findall(r"^case: ", done.stdout, re.M)), 25, done.stdout)
        verdicts = dict(re.findall(r"^verdict: (.+?): (read|refused)", done.stdout, re.M))
        refused = 0
        for path, (name, data) in paths.items():
            notes, why = model_verdict(data)
            self.assertIn(path, verdicts, name)
            self.assertEqual(verdicts[path], "read" if notes else "refused", "%s: the model says %s" % (name, why or "read"))
            refused += notes is None
        self.assertGreaterEqual(refused, FEWEST_REFUSED)
        for path, top, raw in draws:
            name, data = paths[path]
            want = unit_notes.draw(unit_notes.parse(data), top).tobytes()
            with open(raw, "rb") as f:
                got565 = struct.unpack("<%dH" % (W * H), f.read())
            differ, mark_lit = 0, 0
            for i, c in enumerate(got565):
                x = i % W
                rgb = unit_notes.rgb888(c)
                if x in MARK:
                    mark_lit += x < 475 and c in (0x2104, 0xa514)
                    continue
                if tuple(want[3 * i:3 * i + 3]) != rgb:
                    differ += 1
            self.assertEqual(differ, 0, "%s at %d: %d pixels differ from the model's" % (name, top, differ))
            self.assertEqual(mark_lit, 3 * H, "%s at %d: the scroll mark is three columns of its two colours" % (name, top))
        self.assertGreaterEqual(len(draws), 20)

    def test_the_base_takes_it_in(self):
        recipe = load("packs", "base.json")
        self.assertEqual(recipe["sources"].count("module/build_b85_reader.cpp"), 1)
        self.assertIn({"name": "reader.svg", "file": "pictures/base/reader.svg.make"}, recipe["pictures"])
        for name in ("op1f_reader_open", "op1f_reader_frame", "packs_open_manual", "op1f_packs_back"):
            self.assertNotIn(name, recipe["exports"], name)
        packs = load("module", "build_b85_packs.cpp")
        self.assertNotIn("void packs_open_manual(unsigned index) {", packs)
        self.assertIn("op1f_reader_frame(fb);", packs)
        reader = load("module", "build_b85_reader.cpp")
        self.assertIn('extern "C" void packs_open_manual(unsigned index) {', reader)
        picture = load("pictures", "base", "reader.svg.make")
        table = reader[reader.index("PLACE[PLACES] = {"):]
        table = table[:table.index("};")]
        names = re.findall(r'"(rd_\w+)"', table)
        self.assertEqual(len(names), 5)
        for name in names:
            self.assertEqual(picture.count('id="%s"' % name), 1, name)
        self.assertNotRegex(picture, r' d="[^"]*[AaQqTt]', "only the path commands a stock picture uses")


if __name__ == "__main__":
    unittest.main()
