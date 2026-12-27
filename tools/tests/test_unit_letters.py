"""The letters of a pack's manual on the unit and the computer's model of a notes file (tools/unit_letters.py,
tools/unit_notes.py).

  python -I -m unittest discover -s tools/tests -p "test_unit_letters.py"

Needs no font: the header and the widths are held to each other and to the header's SHA-256; a sample notes file is
written, read back, refused where the unit refuses, and its first window is drawn.
"""

import importlib.util
import os
import struct
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOLS = os.path.join(ROOT, "tools")


def tool(name):
    spec = importlib.util.spec_from_file_location("letters_" + name, os.path.join(TOOLS, name + ".py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


letters = tool("unit_letters")
notes_tool = tool("unit_notes")
SAMPLE = notes_tool.sample()


class TheLetters(unittest.TestCase):
    def test_check(self):
        self.assertEqual(letters.check(), [])

    def test_codes(self):
        self.assertEqual(letters.encode("a\u2192\u201c\u00e9\u0101\u4e00"), b"a\x80\x8a\xe9a?")
        self.assertEqual(letters.decode(b"\x85\x87"), "\u2026\u2014")

    def test_nothing_where_no_code(self):
        held = letters.parse_header()
        for face in held["faces"]:
            self.assertEqual(face["glyphs"][0x7F - 0x20]["advance"], 0)
            self.assertGreater(face["glyphs"][ord("m") - 0x20]["w"], 0)
            self.assertGreater(face["glyphs"][0x80 - 0x20]["w"], 0)

    def test_a_changed_glyph_is_found(self):
        with open(letters.HEADER, encoding="utf-8") as f:
            text = f.read()
        j = text.index("0x", text.index("{", text.index("op1f_letters_coverage_0[")))
        changed = text[:j] + ("0x11" if text[j:j + 4] != "0x11" else "0x22") + text[j + 4:]
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, "letters.h")
            with open(path, "w", encoding="utf-8") as f:
                f.write(changed)
            self.assertTrue(letters.check(header=path))


class TheSample(unittest.TestCase):
    def setUp(self):
        self.notes = notes_tool.parse(SAMPLE)

    def test_fields(self):
        n = self.notes
        self.assertEqual((n["format"], n["letters_version"], n["size"]), (1, letters.VERSION, len(SAMPLE)))
        self.assertEqual((n["author"], n["kind"], n["pack_version"], n["cover"]), ("open-field", "utility", 3, 0))
        self.assertTrue(n["description"].startswith("A sample notes file"))
        self.assertEqual([t for _, t in n["chapters"]], ["about", "Latin-1 and the marks"])
        self.assertEqual(n["chapters"][0][0], 0)
        kinds = {op[0] for op in n["ops"]}
        self.assertEqual(kinds, set(notes_tool.KINDS.values()))
        self.assertEqual({op[3] for op in n["ops"] if op[0] == "text"}, {0, 1, 2})
        self.assertEqual((n["pictures"][0]["w"], n["pictures"][0]["h"]), (240, 112))
        self.assertGreater(n["height"], max(op[2] for op in n["ops"] if op[0] == "text"))

    def test_read_from_a_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, "sample.ofn")
            with open(path, "wb") as f:
                f.write(SAMPLE)
            self.assertEqual(notes_tool.read(path), self.notes)

    def test_written_again_is_the_same(self):
        n = self.notes
        pictures = [(p["w"], p["h"], [c for row in p["rows"] for c in row]) for p in n["pictures"]]
        again = notes_tool.write(author=n["author"], kind=n["kind"], description=n["description"],
                                 pack_version=n["pack_version"], chapters=n["chapters"], ops=n["ops"],
                                 pictures=pictures, cover=n["cover"], height=n["height"], tag=n["tag"])
        self.assertEqual(again, SAMPLE)

    def test_no_manual(self):
        data = notes_tool.write(author="someone", kind="effect", description="Facts alone.", pack_version=1)
        n = notes_tool.parse(data)
        self.assertEqual((n["letters_version"], n["chapters"], n["ops"], n["height"]), (0, [], [], 0))
        self.assertEqual(struct.unpack_from("<III", data, 24), (0, 0, 0))

    def test_an_unknown_kind_is_skipped(self):
        data = bytearray(notes_tool.write(ops=[("rule", 0, 10, 5, 0xFFFF)], height=20))
        ops_at, ops_size = struct.unpack_from("<II", data, 24)
        data[ops_at + ops_size:ops_at + ops_size] = bytes((9, 3, 1, 2, 3))
        struct.pack_into("<I", data, 28, ops_size + 5)
        struct.pack_into("<I", data, 8, len(data))
        self.assertEqual([op[0] for op in notes_tool.parse(bytes(data))["ops"]], ["rule", "unknown"])


def changed(data=SAMPLE, **at):
    out = bytearray(data)
    for name, (offset, form, value) in at.items():
        struct.pack_into(form, out, offset, value)
    return bytes(out)


class TheRefusals(unittest.TestCase):
    def refused(self, data, word):
        with self.assertRaises(notes_tool.Refused) as e:
            notes_tool.parse(data)
        self.assertIn(word, str(e.exception))

    def test_magic(self):
        self.refused(b"OFN2" + SAMPLE[4:], "OFN1")

    def test_format_version(self):
        self.refused(changed(fmt=(4, "<H", 2)), "format version")

    def test_size_in_the_header(self):
        self.refused(changed(size=(8, "<I", len(SAMPLE) + 1)), "the header says")
        self.refused(SAMPLE + b"\0", "the header says")

    def test_too_large(self):
        big = notes_tool.write(pictures=[(1, 1, [0])])
        big = big + bytes(notes_tool.MOST + 1 - len(big))
        self.refused(changed(big, size=(8, "<I", len(big))), "over")
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, "big.ofn")
            with open(path, "wb") as f:
                f.write(big)
            with self.assertRaises(notes_tool.Refused):
                notes_tool.read(path)

    def test_short(self):
        self.refused(SAMPLE[:200], "shorter")

    def test_counts(self):
        self.refused(changed(c=(18, "<B", 26)), "chapters")
        self.refused(changed(p=(19, "<B", 13)), "pictures")

    def test_parts_that_do_not_add_up(self):
        ops_at, ops_size, table_at = struct.unpack_from("<III", SAMPLE, 24)
        self.refused(changed(o=(24, "<I", 200)), "the ops begin inside")
        self.refused(changed(o=(28, "<I", len(SAMPLE))), "the ops run past")
        self.refused(changed(t=(32, "<I", ops_at + ops_size - 4)), "the picture table begins inside")
        self.refused(changed(t=(32, "<I", len(SAMPLE) - 4)), "the picture table runs past")
        self.refused(changed(c=(36, "<B", 1)), "the cover")

    def test_an_op_past_its_part(self):
        ops_at, ops_size = struct.unpack_from("<II", SAMPLE, 24)
        self.refused(changed(o=(28, "<I", ops_size - 3)), "runs past the ops")
        data = bytearray(SAMPLE)
        data[ops_at + 1] = 8                                # the first op, a text, said shorter than its fields
        self.refused(bytes(data), "at least")

    def test_a_picture_past_its_part(self):
        table_at = struct.unpack_from("<I", SAMPLE, 32)[0]
        where, size = struct.unpack_from("<II", SAMPLE, table_at + 4)
        self.refused(changed(s=(table_at + 8, "<I", size + 1)), "outside the pictures' part")
        self.refused(changed(s=(table_at + 8, "<I", size - 1)), "runs past its part")
        self.refused(changed(r=(where + 4, "<I", size)), "begins outside its part")
        first = struct.unpack_from("<I", SAMPLE, where)[0]
        self.refused(changed(r=(where + first, "<B", 0)), "a piece of 0")

    def test_a_text_without_its_zero(self):
        data = bytearray(SAMPLE)
        data[64:96] = b"x" * 32
        self.refused(bytes(data), "no ending zero")

    def test_ops_out_of_measure(self):
        """The contract's section 4: each measure refused one past it, and read at it."""
        def one(op, height=1000, pictures=()):
            return notes_tool.write(ops=[op], height=height, chapters=[(0, "x")], pictures=pictures)
        pic = (240, 1, [0x1234] * 240)
        for op, height, pictures in ((("text", 479, 999, 0, 1, "A"), 1000, ()), (("rule", 0, 480, 999, 1), 1000, ()),
                                     (("bar", 479, 0, 1000, 32, 1), 1000, ()), (("frame", 0, 999, 480, 5095, 16, 1), 1000, ()),
                                     (("dot", 479, 1015, 16, 1), 1000, ()), (("picture", 240, 999, 0), 1000, (pic,)),
                                     (("rule", 0, 1, 262143, 1), 262144, ())):
            notes_tool.parse(one(op, height, pictures))
        for op, height, pictures in ((("text", 480, 10, 0, 1, "A"), 1000, ()), (("text", 0, 1000, 0, 1, "A"), 1000, ()),
                                     (("rule", 0, 481, 10, 1), 1000, ()), (("rule", 5, 5, 10, 1), 1000, ()),
                                     (("bar", 480, 0, 10, 2, 1), 1000, ()), (("bar", 0, 0, 10, 33, 1), 1000, ()),
                                     (("bar", 0, 10, 10, 2, 1), 1000, ()), (("frame", 0, 0, 481, 10, 0, 1), 1000, ()),
                                     (("frame", 5, 0, 5, 10, 0, 1), 1000, ()), (("frame", 0, 10, 10, 10, 0, 1), 1000, ()),
                                     (("frame", 0, 0, 10, 4097, 0, 1), 1000, ()), (("frame", 0, 0, 100, 100, 17, 1), 1000, ()),
                                     (("dot", 480, 10, 2, 1), 1000, ()), (("dot", 10, 10, 17, 1), 1000, ()),
                                     (("dot", 10, 1016, 16, 1), 1000, ()), (("picture", 241, 10, 0), 1000, (pic,)),
                                     (("picture", 0, 1000, 0), 1000, (pic,)), (("rule", 0, 1, 10, 1), 262145, ())):
            with self.assertRaises(notes_tool.Refused, msg=repr((op, height))):
                notes_tool.parse(one(op, height, pictures))
        notes_tool.parse(one(("bar", 0, 10, 4106, 2, 1)))
        self.refused(one(("bar", 0, 10, 4107, 2, 1)), "out of measure")
        rule = ("rule", 0, 1, 10, 1)
        many = notes_tool.write(ops=[rule] * 32768, height=1000, chapters=[(0, "x")])
        self.assertEqual(len(notes_tool.parse(many)["ops"]), 32768)
        self.refused(notes_tool.write(ops=[rule] * 32769, height=1000, chapters=[(0, "x")]), "more than 32768 ops")
        pic = (240, 1, [0x1234] * 240)
        notes_tool.parse(notes_tool.write(ops=[("picture", 0, 10, 0)], height=1000, chapters=[(0, "x")], pictures=[pic]))
        self.refused(notes_tool.write(ops=[("picture", 0, 10, 0)] * 2, height=1000, chapters=[(0, "x")], pictures=[pic]),
                     "second op")
        texts = [("text", 0, 100, 0, 1, "W" * 200)] * 655 + [("text", 0, 100, 0, 1, "W" * 72)]
        notes_tool.parse(notes_tool.write(ops=texts, height=1000, chapters=[(0, "x")]))                # 131072 codes
        texts[-1] = ("text", 0, 100, 0, 1, "W" * 73)
        self.refused(notes_tool.write(ops=texts, height=1000, chapters=[(0, "x")]), "131072 codes")


class TheWindow(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.notes = notes_tool.parse(SAMPLE)
        cls.img = notes_tool.draw(cls.notes, 0)

    def test_size(self):
        self.assertEqual(self.img.size, (480, 224))
        self.assertEqual(self.img.getpixel((479, 223)), (0, 0, 0))

    def test_the_first_text_is_lit(self):
        _, x, y, face, _, codes = next(op for op in self.notes["ops"] if op[0] == "text")
        held = letters.parse_header()["faces"][face]
        right = x + notes_tool.text_width(face, codes)
        lit = [(i, j) for i in range(x, right) for j in range(y - held["ascent"], y + held["descent"])
               if self.img.getpixel((i, j)) != (0, 0, 0)]
        self.assertTrue(lit)

    def test_the_rule(self):
        _, x0, x1, y, colour = next(op for op in self.notes["ops"] if op[0] == "rule")
        want = notes_tool.rgb888(colour)
        self.assertEqual({self.img.getpixel((x, y)) for x in range(x0, x1)}, {want})
        self.assertNotEqual(self.img.getpixel((x1, y)), want)

    def test_the_dot(self):
        _, x, y, r, colour = next(op for op in self.notes["ops"] if op[0] == "dot")
        self.assertEqual(self.img.getpixel((x, y)), notes_tool.rgb888(colour))
        self.assertEqual(self.img.getpixel((x + r + 1, y)), (0, 0, 0))

    def test_a_lower_window(self):
        _, x, y, _ = next(op for op in self.notes["ops"] if op[0] == "picture")
        img = notes_tool.draw(self.notes, y)
        self.assertEqual(img.getpixel((x, 0)), notes_tool.rgb888(self.notes["pictures"][0]["rows"][0][0]))


if __name__ == "__main__":
    unittest.main()
