"""Base 86: a sequencer for the synth, the drum or both, and the row the unit's list of sequencers opens on.

The base's side (module/build_r6_seq.cpp) on the PC: tools/tests/host/seq_lists_test.cpp, the sequencer unit itself with a
model of the two lists and of the firmware's lookup, built once for a 32-bit target and run, every case in that one
program. Built with emscripten and node where both are at hand, else with Visual Studio's compiler for x86 (found by
vswhere, or OP1F_VCVARSALL); skipped where neither is. The program asks the same openings of the model without the base's
part, where three must be wrong: so it does see the fault. The pack tool's side: `for` in the recipe, the table it
writes, a linked table held to it and read back, and the refusals. And the tree's: the header, the place in both
profiles, the docs.

  python -I -m unittest discover -s tools/tests -p "test_seq_lists.py"
"""
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import pack_build  # noqa: E402

HOST = os.path.join(ROOT, "tools", "tests", "host")
MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(HOST, "seq_lists_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
PLACE = "0x8c0c106e"


def vcvarsall():
    given = os.environ.get("OP1F_VCVARSALL", "")
    if given and os.path.exists(given):
        return given
    if os.name != "nt" or not os.path.exists(VSWHERE):
        return None
    found = subprocess.run([VSWHERE, "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                            "-property", "installationPath"], capture_output=True, text=True)
    path = os.path.join(found.stdout.strip(), "VC", "Auxiliary", "Build", "vcvarsall.bat") if found.stdout.strip() else ""
    return path if path and os.path.exists(path) else None


def build_and_run(out):
    """The harness built and run once: its output, or None when no compiler is at hand."""
    if shutil.which("em++") and shutil.which("node"):
        js = os.path.join(out, "seq_lists_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, "-I", HOST, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /D_CRT_SECURE_NO_WARNINGS /DOP1F_HOST /I "%s" /I "%s" '
                '/Fe:seq_lists_test.exe "%s" || exit /b 1\n' % (found, MODULE, HOST, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "seq_lists_test.exe")], capture_output=True, text=True, errors="replace")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


class TheLists(unittest.TestCase):
    def test_the_two_lists_and_the_row_they_open_on(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("with the part: 23 openings, 0 on another row", done.stdout)
        self.assertIn("without the part: 20 openings, 3 on another row synth:bravo drum:bravo drum:zulu", done.stdout)
        self.assertIn("sequencer lists host test: ok", done.stdout)


def sequencer(**changed):
    return dict({"kind": "sequencer", "name": "hats", "tick": "hats_tick"}, **changed)


def held(ask, level=5):
    return pack_build.asks_of_card([ask], level)[0]


class TheRecipe(unittest.TestCase):
    def test_what_for_says(self):
        for changed, flags, size, words in (({}, 0, 48, "synth and drum"), ({"for": "both"}, 0, 48, "synth and drum"), ({"for": "synth"}, 1, 48, "synth only"),
                                            ({"synth_only": True}, 1, 48, "synth only"), ({"for": "drum"}, 0, 68, "drum only"),
                                            ({"for": "drum", "label": "v-hats"}, 0, 68, "drum only"), ({"for": "synth", "label": "v-hats"}, 1, 64, "synth only"),
                                            ({"for": "drum", "all_midi": True}, 2, 68, "drum only"), ({"for": "synth", "synth_only": True}, 1, 48, "synth only"),
                                            ({"for": "drum", "synth_only": False}, 0, 68, "drum only"), ({"for": "both", "synth_only": False}, 0, 48, "synth and drum")):
            for level in (5, 10):
                with self.subTest(changed=changed, level=level):
                    ask = held(sequencer(**changed), level)
                    self.assertEqual(ask[2], flags)          # the head's flags: never a bit an older base leaves the sequencer aside for
                    self.assertEqual(pack_build.table_bytes_of(ask), size)
                    self.assertTrue(pack_build.ask_words(*ask).startswith("sequencer 'hats', %s" % words), pack_build.ask_words(*ask))

    def test_synth_and_both_are_the_tables_of_before(self):
        source = lambda **changed: pack_build.ask_table_source("op1f_card_hats", 0, held(sequencer(**changed)))   # noqa: E731
        self.assertEqual(source(**{"for": "synth"}), source(synth_only=True))
        self.assertEqual(source(**{"for": "both"}), source())
        self.assertEqual(source(synth_only=False), source())

    def test_the_drum_s_table(self):
        plain = pack_build.ask_table_source("op1f_card_hats", 0, held(sequencer(**{"for": "drum"})))
        self.assertIn("    .long 68\n", plain)
        self.assertTrue(plain.endswith("    .fill 16, 1, 0\n    .long 1\n.size op1f_card_hats_ask_0, .-op1f_card_hats_ask_0\n"), plain)
        labelled = pack_build.ask_table_source("op1f_card_hats", 0, held(sequencer(**{"for": "drum", "label": "v-hats"})))
        self.assertTrue(labelled.endswith('    .ascii "v-hats"\n    .fill 10, 1, 0\n    .long 1\n.size op1f_card_hats_ask_0, .-op1f_card_hats_ask_0\n'), labelled)

    def test_every_refusal(self):
        for changed, said in (({"for": "drums"}, 'its `for` is "synth", "drum" or "both", the instruments whose list it is in, not \'drums\''),
                              ({"for": None}, 'its `for` is "synth", "drum" or "both"'), ({"for": True}, 'its `for` is "synth", "drum" or "both"'),
                              ({"for": ["drum"]}, 'its `for` is "synth", "drum" or "both"'),
                              ({"for": "drum", "synth_only": True}, '`for` says "drum" and `synth_only` says true, which are not the same'),
                              ({"for": "both", "synth_only": True}, '`for` says "both" and `synth_only` says true, which are not the same'),
                              ({"for": "synth", "synth_only": False}, '`for` says "synth" and `synth_only` says false, which are not the same')):
            with self.subTest(changed=changed), self.assertRaisesRegex(ValueError, re.escape(said)):
                held(sequencer(**changed))
        with self.assertRaisesRegex(ValueError, "has 'for', which such an ask has not"):
            pack_build.asks_of_card([{"kind": "notes", "name": "ear", "note": "ear_note", "for": "drum"}], 5)


ORIGIN = 0x40000000


class Linked(unittest.TestCase):
    """A linked table held to its recipe (linked_asks) and read back as `check` reads it (ask_table_5, read_label)."""
    VALUES = {"op1f_card_t_ask_0": ORIGIN + 0x100, "hats_tick": ORIGIN + 0x50, "op1f_card_t_asks": ORIGIN + 0x80}

    def body(self, ask, more=1):
        size = pack_build.table_bytes_of(ask)
        table = (pack_build.KIND_HEAD.pack(size, ask[1].encode("ascii"), ask[2], 0) + struct.pack("<5I", self.VALUES["hats_tick"], 0, 0, 0, 0)
                 + ask[4].get("label", "").encode("ascii").ljust(16, b"\0") + struct.pack("<I", more))[:size]
        body = bytearray(0x200)
        body[0x80:0x8c] = pack_build.ASK.pack(1, size, self.VALUES["op1f_card_t_ask_0"])
        body[0x100:0x100 + size] = table
        return bytes(body), size

    def linked(self, ask, more=1):
        body, _size = self.body(ask, more)
        places = [(0x88, pack_build.KIND_WORD, None, ORIGIN + 0x100), (0x100 + 28, pack_build.KIND_WORD, None, self.VALUES["hats_tick"])]
        return pack_build.linked_asks([ask], "op1f_card_t", lambda name: name in self.VALUES, self.VALUES, body, ORIGIN, ORIGIN + 0x80, places)

    def read(self, ask, more=1):
        body, size = self.body(ask, more)
        fields = {"load_address": ORIGIN, "body_bytes": len(body), "bss_bytes": 0, "lists": {"imports": [], "exports": [], "places": []}}
        _kind, _size, _what, read, wrong = pack_build.read_label(fields, body, pack_build.ask_table_5(fields, body, 1, size, ORIGIN + 0x100))
        self.assertIsNone(wrong)
        return pack_build.ask_words(*read)

    def test_as_linked_and_read_back(self):
        plain, labelled = held(sequencer(**{"for": "drum"})), held(sequencer(**{"for": "drum", "label": "v-hats"}))
        for ask in (plain, labelled):
            with self.subTest(ask=ask):
                self.assertEqual(self.linked(ask), ORIGIN + 0x80)
                with self.assertRaisesRegex(ValueError, "write it again with `card`"):
                    self.linked(ask, more=0)                # the sources' card says both, the recipe the drum
        self.assertEqual(self.read(plain), "sequencer 'hats', drum only, tick")
        self.assertEqual(self.read(labelled), "sequencer 'hats', drum only, tick, label 'v-hats'")
        self.assertEqual(self.read(plain, more=2), "sequencer 'hats', synth and drum, tick")          # as the base takes a bit it does not know
        self.assertEqual(self.read(plain[:2] + (1,) + plain[3:]), "sequencer 'hats', synth only, tick")    # both said: the synth's


class TheTree(unittest.TestCase):
    def test_the_header_the_base_and_the_tool_agree(self):
        header, unit = load("module", "build_r6e_card.h"), load("module", "build_r6_seq.cpp")
        at, size, bit = pack_build.SEQ_MORE_AT, pack_build.SEQ_MORE_BYTES, pack_build.SEQ_DRUM_ONLY
        self.assertEqual((at, size), (pack_build.LABELLED_BYTES[1], pack_build.LABELLED_BYTES[1] + 4))       # behind the label
        self.assertIn("enum { OP1F_SEQUENCER_MORE_AT = %d, OP1F_SEQUENCER_MORE_BYTES = %d };" % (at, size), header)
        self.assertIn("enum { OP1F_SEQ_DRUM_ONLY = %d };" % bit, header)
        self.assertIn("SEQ_MORE_AT = %d, SEQ_MORE_BYTES = %d, SEQ_DRUM_ONLY = %d " % (at, size, bit), unit)
        self.assertIn("enum { OP1F_SEQ_SYNTH_ONLY = 1, OP1F_SEQ_ALL_MIDI = 2 };", header)     # the head's flags stay the ones every base knows
        self.assertIn("SEQ_FLAGS = OP1F_SEQ_SYNTH_ONLY | OP1F_SEQ_ALL_MIDI,", unit)

    def test_the_place_in_both_profiles_and_the_table(self):
        for profile in ("op1f-1.7.3.json", "op1f-1.7.3-n2.json"):
            d = load("profiles", profile)
            patches = [p for p in d["patches"] if p["address"] == PLACE]
            self.assertEqual([(p["length"], p["group"]) for p in patches], [(8, "base")], profile)
            entries = [e for t in d["tables"] if t["part"] == "base" for e in t["entries"] if e["address"] == PLACE]
            self.assertEqual([(e["form"], e["target"]) for e in entries], [("call", "op1f_seq_list_row")], profile)
        table = load("module", "build_r6d_base_table.s")
        self.assertEqual(table.count("    .long 0x00000012, 0x8c0c106e, op1f_seq_list_row, "), 1)

    def test_the_docs_say_it(self):
        page = load("docs", "level-5.md")
        self.assertIn('`"for"`', page)
        self.assertIn("OP1F_SEQ_DRUM_ONLY", page)
        self.assertIn("| 86 | [A sequencer for one instrument](level-5.md#which-instrument-it-is-for)", load("docs", "base.md"))


if __name__ == "__main__":
    unittest.main()
