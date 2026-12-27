"""A pack's manual laid out for the unit's screen (builder/unit-manual.mjs): the notes file the install page makes, held
to tools/unit_notes.py, the computer's model of the base's reader.

The manual here is made up: it uses every construct of the manual's format once or more. Node runs the page's module
once for the whole class; the tests read what it wrote. Skipped when node is not at hand.
"""

import json
import os
import shutil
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

LETTERS = json.load(open(os.path.join(BUILDER, "unit-letters.json"), encoding="utf-8"))
RIGHT = 462
GREYER = unit_notes.rgb565(150, 154, 146)
BLUE = unit_notes.rgb565(57, 97, 132)
OCHRE = unit_notes.rgb565(140, 101, 57)

# A made-up manual: a title, a lead, five cards, and in them every kind of block and run the format knows.
MANUAL = """# made-up pack

A lead of **two** sentences, with _italic_ words and a [link](https://example.org/a). Caf\u00e9, na\u00efve \u2192 \u2026 \u2014 \u201cquoted\u201d \u2264 \U0001F3B9.

## Keys and knobs

`shift` + `T3`

1. Hold `shift` and press `T3`: the list.
2. Turn the `blue` knob to pick a wagon, a sentence long enough to wrap onto a second line of the unit's screen here.
3. Press `T3` again.

- `blue`: the cutoff
- `ochre` - the resonance
- `grey` the drive
- `red`: the mix

## Lists, notes and words

- a plain item
- a second item that is long enough to wrap: it runs on and on past the right edge of the unit's screen, twice over.
  and its indented line

> A made-up note, greyer, beside an ochre bar, long enough to need a second line on the unit's narrow screen.

### A sub heading

Averyveryveryveryveryveryveryveryveryveryveryveryveryveryveryveryveryveryveryveryveryverylongwordwithoutanyspaceinitwhatsoever ends it.

## A table

| Key | What it does |
| --- | --- |
| turn | Changes the value. |
| `shift` + turn | Moves the wagon one step along the train, a row long enough to wrap. |
| hold | |

## Pictures and code

![A picture given to the page](shots/one.png)

![A picture not given, its words shown in the frame instead](shots/two.png)

![Out of form](../outside.png)

```
a fenced line
    indented, as it is
```

## Last
"""
CARDS = 5

# A made-up manual: one chapter whose title wraps onto a second line, and eighty key caps with no space between them.
WRAP = ("# made-up\n\nThe lead.\n\n## A chapter title long enough to wrap onto a second line of the unit's screen, made up"
        " for this test\n\n" + "`a`" * 80 + "\n")

SCRIPT = r"""
import { readFileSync, writeFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import { join } from "node:path";
const job = JSON.parse(process.argv[process.argv.length - 1]);
const M = await import(pathToFileURL(join(job.builder, "unit-manual.mjs")).href);
const R = await import(pathToFileURL(join(job.builder, "manual.mjs")).href);
const letters = JSON.parse(readFileSync(join(job.builder, "unit-letters.json"), "utf8"));
const manual = readFileSync(job.manual);
const shade = (w, h) => Array.from({ length: w * h }, (_, i) => (i % w < w / 2 ? 0x39c7 : (i * 7) & 0xffff));
const pictures = { "shots/one.png": { w: 240, h: 112, pixels: shade(240, 112) } };
const facts = { name: "made-up", version: 7, author: "someone", kind: "effect", description: "A made-up pack for a test." };
const cover = { w: 160, h: 96, pixels: shade(160, 96) };
const put = (name, bytes) => writeFileSync(join(job.out, name), bytes);
put("one.ofn", M.notesFile({ ...facts, manual, manualPath: "manual.md", pictures, cover }, letters));
put("two.ofn", M.notesFile({ ...facts, manual: manual.toString("utf8"), manualPath: "manual.md", pictures, cover }, letters));
put("facts.ofn", M.notesFile({ ...facts, manual: null }, letters));
const tree = R.readManual(manual.toString("utf8"), "manual.md");
const layout = M.layoutManual(tree, letters, pictures);
let large = "";
// past 1 MB within the ops' and letters' caps: twelve pictures of noise and 16,000 key caps
let seed = 1;
const noisy = () => Array.from({ length: 240 * 112 }, () => (seed = (seed * 1103515245 + 12345) & 0x7fffffff) >> 15 & 0xffff);
const noise = Object.fromEntries(Array.from({ length: 12 }, (_, n) => ["n" + n + ".png", { w: 240, h: 112, pixels: noisy() }]));
const heavy = Array.from({ length: 12 }, (_, n) => "![n](n" + n + ".png)\n\n").join("") + "`a`".repeat(16000) + "\n";
try { M.notesFile({ ...facts, name: "too-large", manual: heavy, pictures: noise }, letters); } catch (e) { large = String(e.message); }
// a chapter title that wraps, and a row of key caps with no space between them
put("wrap.ofn", M.notesFile({ ...facts, manual: job.wrap, manualPath: "manual.md" }, letters));
// the unit's measures: the made-up manual's own ops (from the layout, not read back), a note of 300 lines, and the cap of ops
const plain = (l) => ({ height: l.height, ops: l.ops.map((o) => ({ ...o, codes: undefined })), pictures: l.pictures.map((p) => ({ w: p.w, h: p.h })) });
const longNote = M.layoutManual(R.readManual("# made-up\n\n> " + "noted ".repeat(4000) + "\n", "manual.md"), letters, null);
let capped = "";
try { M.notesFile({ ...facts, name: "capped", manual }, letters, { opsMost: 50 }); } catch (e) { capped = String(e.message); }
writeFileSync(join(job.out, "layouts.json"), JSON.stringify({ made: plain(layout), note: plain(longNote), capped,
  most: { ops: M.NOTES_OPS_MOST, bar: M.BAR_TALLEST } }));
let lettered = "";
try { M.notesFile({ ...facts, name: "lettered", manual }, letters, { codesMost: 100 }); } catch (e) { lettered = String(e.message); }
const marks = { joined: M.codesOf("Cafe\u0301 nai\u0308ve"), lone: M.codesOf("\u0301x\u0308"), tab: M.codesOf("a\tb") };
writeFileSync(join(job.out, "said.json"), JSON.stringify({ cards: tree.cards.length, chapters: layout.chapters,
  version: M.UNIT_MANUAL_LAYOUT, codes: M.codesOf("a\u00e9\u2192\u2026\u2264\u00a0\u{1F3B9}"), large, marks,
  letters: layout.ops.reduce((n, o) => n + (o.kind === "text" ? o.codes.length : 0), 0), lettersMost: M.NOTES_CODES_MOST, lettered }));
"""


class AManualOnTheUnit(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        node = shutil.which("node")
        if not node:
            raise unittest.SkipTest("node is needed")
        cls.folder = tempfile.mkdtemp(prefix="open-field-unit-manual-")
        cls.manual_path = os.path.join(cls.folder, "manual.md")
        with open(cls.manual_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(MANUAL)
        job = json.dumps({"builder": BUILDER, "manual": cls.manual_path, "out": cls.folder, "wrap": WRAP})
        done = subprocess.run([node, "--input-type=module", "-e", SCRIPT, job], capture_output=True, text=True,
                              timeout=120)
        if done.returncode:
            raise AssertionError("node: " + done.stdout + done.stderr)
        with open(os.path.join(cls.folder, "said.json"), encoding="utf-8") as f:
            cls.said = json.load(f)
        cls.notes = unit_notes.read(os.path.join(cls.folder, "one.ofn"))

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.folder, ignore_errors=True)

    def width(self, face, codes):
        advance = LETTERS["faces"][face]["advance"]
        return sum(advance[c - 0x20] for c in codes if c >= 0x20)

    def texts(self):
        return [op for op in self.notes["ops"] if op[0] == "text"]

    def text_op(self, words):
        found = [op for op in self.texts() if words in unit_notes.letters.decode(op[5])]
        self.assertTrue(found, "no text op holds %r" % words)
        return found[0]

    def exact(self, words):
        found = [op for op in self.texts() if unit_notes.letters.decode(op[5]) == words]
        self.assertTrue(found, "no text op is %r" % words)
        return found[0]

    def on_line(self, base, kind):
        """The ops of a kind whose top or centre lies on the line of a baseline."""
        out = []
        for op in self.notes["ops"]:
            if op[0] != kind:
                continue
            y = {"frame": lambda o: o[2] + 13, "dot": lambda o: o[2] + 5, "text": lambda o: o[2],
                 "bar": lambda o: o[2] + 12, "rule": lambda o: o[3]}[kind](op)
            if abs(y - base) <= 1:
                out.append(op)
        return out

    def test_the_model_reads_it_with_its_facts_and_tag(self):
        notes = self.notes
        self.assertEqual(notes["format"], 1)
        self.assertEqual(notes["letters_version"], LETTERS["version"])
        self.assertEqual((notes["author"], notes["kind"], notes["pack_version"]), ("someone", "effect", 7))
        self.assertEqual(notes["description"], "A made-up pack for a test.")
        with open(self.manual_path, "rb") as f:
            source = f.read()
        self.assertEqual(notes["tag"], zlib.crc32(str(self.said["version"]).encode(), zlib.crc32(source)))
        self.assertGreater(notes["height"], 0)
        self.assertEqual(len(notes["pictures"]), 2)                 # the one given and the cover
        self.assertEqual(notes["cover"], 1)
        self.assertEqual((notes["pictures"][1]["w"], notes["pictures"][1]["h"]), (160, 96))

    def test_the_chapters_are_the_cards_and_the_lead(self):
        self.assertEqual(self.said["cards"], CARDS)
        chapters = self.notes["chapters"]
        self.assertEqual(len(chapters), CARDS + 1)
        self.assertEqual(chapters[0], (0, "about"))
        self.assertEqual([t for _, t in chapters[1:]], ["Keys and knobs", "Lists, notes and words", "A table",
                                                         "Pictures and code", "Last"])
        tops = [top for top, _ in chapters]
        self.assertEqual(tops, sorted(tops))
        self.assertTrue(all(top < self.notes["height"] for top in tops))
        for n, (top, title) in enumerate(chapters, 1):
            head = self.text_op("%d. %s" % (n, title))
            self.assertEqual(head[3], 1)                             # the heading in face 1
            self.assertTrue(self.on_line(head[2] + 6, "rule"))      # and a rule under it

    def test_the_ops_are_sorted_by_their_top_edge(self):
        def top(op):
            name = op[0]
            if name == "text":
                return op[2] - LETTERS["faces"][op[3]]["ascent"]
            if name == "dot":
                return op[2] - op[3]
            return op[3] if name == "rule" else op[2]
        tops = [top(op) for op in self.notes["ops"]]
        self.assertEqual(tops, sorted(tops))

    def test_every_text_ends_at_or_left_of_the_text_s_right_edge(self):
        for op in self.texts():
            self.assertLessEqual(op[1] + self.width(op[3], op[5]), RIGHT, unit_notes.letters.decode(op[5]))
            self.assertGreaterEqual(op[1], 12)
        for op in self.notes["ops"]:
            if op[0] == "frame":
                self.assertLessEqual(op[3], RIGHT)

    def test_a_keys_line_is_key_caps_and_their_joiner(self):
        plus = [op for op in self.texts() if unit_notes.letters.decode(op[5]) == "+"][0]
        frames = self.on_line(plus[2], "frame")
        self.assertEqual(len(frames), 2)
        caps = [unit_notes.letters.decode(op[5]) for op in self.on_line(plus[2] - 1, "text") if op[3] == 2]
        self.assertEqual(caps, ["shift", "T3"])
        left, right = sorted(frames, key=lambda op: op[1])
        self.assertTrue(left[3] <= plus[1] and plus[1] + self.width(0, plus[5]) <= right[1])

    def test_steps_carry_their_number_in_ochre_and_hang(self):
        two = self.exact("2.")
        self.assertEqual(two[4], unit_notes.rgb565(173, 138, 90))
        turn = [op for op in self.on_line(two[2], "text") if op[1] > two[1]]
        self.assertTrue(turn)
        after = [op for op in self.texts() if op[2] == two[2] + 19]
        self.assertEqual(min(op[1] for op in after), min(op[1] for op in turn))

    def test_a_knob_legend_is_a_dot_in_the_knob_s_colour_then_its_text(self):
        for words, colour in (("the cutoff", BLUE), ("the resonance", OCHRE), ("the mix", unit_notes.rgb565(231, 40, 16))):
            text = self.text_op(words)
            self.assertEqual(unit_notes.letters.decode(text[5]), words)
            dots = self.on_line(text[2], "dot")
            self.assertEqual([(op[1], op[4]) for op in dots], [(17, colour)])
        inline = self.text_op("Turn the")                       # a knob named inside a sentence: its dot, then the word
        self.assertTrue([op for op in self.on_line(inline[2], "dot") if op[4] == BLUE])

    def test_a_note_is_greyer_text_beside_an_ochre_bar(self):
        note = self.text_op("A made-up note")
        self.assertEqual(note[4], GREYER)
        bars = [op for op in self.notes["ops"] if op[0] == "bar" and op[2] <= note[2] < op[3]]
        self.assertEqual(len(bars), 1)
        self.assertEqual((bars[0][1], bars[0][4], bars[0][5]), (12, 2, OCHRE))
        self.assertGreater(bars[0][3], note[2] + 19)               # the bar runs down both lines

    def test_a_table_is_one_row_a_line_its_heading_greyer(self):
        head = self.text_op("Key - What it does")
        self.assertEqual((head[3], head[4]), (0, GREYER))                    # the heading row: greyer, not bold
        name = self.exact("turn")                                            # a row's first cell in face 1
        self.assertEqual((name[1], name[3]), (12, 1))
        self.assertNotEqual(name[4], GREYER)
        rest = [op for op in self.on_line(name[2], "text") if op[1] > name[1]]
        self.assertEqual([unit_notes.letters.decode(op[5]) for op in rest], ["- Changes the value."])
        self.assertEqual((rest[0][3], rest[0][4]), (0, name[4]))
        self.assertEqual(self.exact("hold")[3], 1)

    def test_a_picture_is_framed_and_one_not_given_shows_its_words(self):
        pictures = [op for op in self.notes["ops"] if op[0] == "picture"]
        self.assertEqual(len(pictures), 1)
        _, x, y, index = pictures[0]
        self.assertEqual((x, index), (120, 0))
        self.assertEqual((self.notes["pictures"][0]["w"], self.notes["pictures"][0]["h"]), (240, 112))
        frame = [op for op in self.notes["ops"] if op[0] == "frame" and op[1:5] == (119, y - 1, 361, y + 113)]
        self.assertEqual(len(frame), 1)
        words = self.text_op("A picture not given")
        self.assertEqual(words[3], 2)
        around = [op for op in self.notes["ops"] if op[0] == "frame" and op[1] == 119 and op[2] < words[2] < op[4]]
        self.assertEqual(len(around), 1)
        self.assertTrue(self.text_op("Out of form"))

    def test_marks_and_faces(self):
        self.assertEqual(self.exact("two")[3], 1)                 # bold
        self.assertEqual(self.text_op("italic")[3], 0)
        self.assertEqual(self.text_op("Caf\u00e9")[3], 0)
        lead = " ".join(unit_notes.letters.decode(op[5]) for op in self.texts() if op[3] == 0 and op[2] < 100)
        self.assertIn("\u2192 \u2026 \u2014 \u201cquoted\u201d <= ?.", lead)
        self.assertEqual(self.said["codes"], [0x61, 0xE9, 0x80, 0x85, 0x3C, 0x3D, 0x20, 0x3F])
        self.assertEqual(self.text_op("a fenced line")[4], GREYER)
        indented = self.text_op("indented, as it is")
        self.assertTrue(unit_notes.letters.decode(indented[5]).startswith("    "))
        long = self.text_op("Averyvery")                            # a word wider than a line is cut where it ends
        self.assertEqual(long[1], 12)
        self.assertGreater(self.width(0, long[5]), 430)

    def test_the_same_inputs_give_the_same_bytes(self):
        with open(os.path.join(self.folder, "one.ofn"), "rb") as a, open(os.path.join(self.folder, "two.ofn"), "rb") as b:
            self.assertEqual(a.read(), b.read())

    def test_a_pack_with_no_manual_has_its_facts_alone(self):
        notes = unit_notes.read(os.path.join(self.folder, "facts.ofn"))
        self.assertEqual((notes["chapters"], notes["ops"], notes["pictures"]), ([], [], []))
        self.assertEqual((notes["height"], notes["tag"], notes["letters_version"], notes["cover"]), (0, 0, 0, 0xFF))
        self.assertEqual((notes["author"], notes["pack_version"]), ("someone", 7))
        self.assertEqual(notes["size"], 256)

    def test_an_accent_written_as_a_mark_joins_its_letter_and_a_tab_is_a_space(self):
        marks = self.said["marks"]
        self.assertEqual(marks["joined"], [ord(c) for c in "Caf\u00e9 na\u00efve"])
        self.assertEqual(marks["lone"], [0x78])                          # a mark that joins no letter is dropped
        self.assertEqual(marks["tab"], [0x61, 0x20, 0x62])

    def test_a_wrapped_chapter_title_has_its_rule_under_its_last_line(self):
        notes = unit_notes.read(os.path.join(self.folder, "wrap.ofn"))
        title = [op for op in notes["ops"] if op[0] == "text" and op[3] == 1 and "about" not in unit_notes.letters.decode(op[5])]
        self.assertGreaterEqual(len(title), 2)                          # it wraps
        rule = [op for op in notes["ops"] if op[0] == "rule"][-1]
        self.assertEqual(rule[3], max(op[2] for op in title) + 6)
        self.assertFalse([op for op in title if op[2] > rule[3]])       # no line of it below its rule

    def test_a_row_of_key_caps_never_ends_past_the_text_s_right_edge(self):
        notes = unit_notes.read(os.path.join(self.folder, "wrap.ofn"))
        caps = [op for op in notes["ops"] if op[0] == "frame"]
        self.assertEqual(len(caps), 80)                                 # every cap, none cut
        self.assertTrue(all(op[3] <= RIGHT for op in caps), max(op[3] for op in caps))
        self.assertGreater(len({op[2] for op in caps}), 1)              # on more than one line
        letters = [op for op in notes["ops"] if op[0] == "text" and op[3] == 2]
        self.assertEqual("".join(unit_notes.letters.decode(op[5]) for op in letters), "a" * 80)

    def layouts(self):
        with open(os.path.join(self.folder, "layouts.json"), encoding="utf-8") as f:
            return json.load(f)

    def test_the_made_up_manual_s_ops_are_within_every_measure_of_the_unit(self):
        made = self.layouts()["made"]
        self.assertLessEqual(len(made["ops"]), 32768)
        self.assertLessEqual(made["height"], 262144)
        indexes = [op["index"] for op in made["ops"] if op["kind"] == "picture"]
        self.assertEqual(len(indexes), len(set(indexes)))                  # no picture drawn by two ops
        self.assertLessEqual(self.said["letters"], 131072)                 # the codes of its texts, in all
        for op in made["ops"]:
            kind = op["kind"]
            if kind == "text":
                self.assertLess(op["x"], 480, op)
            elif kind == "rule":
                self.assertLessEqual(op["x1"], 480, op)
            elif kind == "frame":
                self.assertLessEqual(op["x1"], 480, op)
                self.assertLessEqual(op["y1"] - op["y0"], 4096, op)
                self.assertLessEqual(op["radius"], 16, op)
            elif kind == "bar":
                self.assertLessEqual(op["w"], 32, op)
                self.assertLessEqual(op["y1"] - op["y0"], 4096, op)
            elif kind == "dot":
                self.assertLessEqual(op["radius"], 16, op)
            elif kind == "picture":
                self.assertLessEqual(op["x"] + made["pictures"][op["index"]]["w"], 480, op)
            else:
                self.fail("an op of kind %s" % kind)

    def test_a_note_of_300_lines_has_bars_within_measure_that_meet(self):
        said = self.layouts()
        self.assertEqual((said["most"]["ops"], said["most"]["bar"]), (32768, 4096))
        note = said["note"]
        lines = [op for op in note["ops"] if op["kind"] == "text" and op["x"] == 24]
        self.assertGreaterEqual(len(lines), 300)
        bars = [op for op in note["ops"] if op["kind"] == "bar"]
        self.assertGreater(len(bars), 1)
        self.assertTrue(all(0 < op["y1"] - op["y0"] <= 4096 for op in bars), bars)
        for a, b in zip(bars, bars[1:]):                                 # one under the other, the same bar where they meet
            self.assertEqual(b["y0"], a["y1"])
            self.assertEqual((a["x"], a["w"], a["colour"]), (b["x"], b["w"], b["colour"]))
        self.assertEqual(bars[0]["y0"], min(op["y"] for op in lines) - 14 + 2)
        self.assertGreater(bars[-1]["y1"], max(op["y"] for op in lines))  # down to the last line

    def test_a_manual_past_the_unit_s_ops_is_refused_by_name(self):
        capped = self.layouts()["capped"]
        self.assertIn("capped", capped)
        self.assertIn("at most 50", capped)

    def test_a_manual_past_the_unit_s_letters_is_refused_by_name(self):
        self.assertEqual(self.said["lettersMost"], 131072)
        self.assertIn("lettered", self.said["lettered"])
        self.assertIn("at most 100", self.said["lettered"])

    def test_a_file_past_the_unit_s_most_is_refused_by_name(self):
        self.assertIn("too-large", self.said["large"])
        self.assertIn("1048576", self.said["large"])


if __name__ == "__main__":
    unittest.main()
