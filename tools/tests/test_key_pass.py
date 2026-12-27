"""The base's key press handed on later (module/build_b80_key_pass.cpp, base 80) on the PC:
tools/tests/host/key_pass_test.cpp built once for a 32-bit target and run, every case in that one program (a press
taken and handed on at its up, the unit seeing it and then the up; refused from the frame function and for a knob).
Built with emscripten and node where both are at hand, else with Visual Studio's compiler for x86 (found by vswhere, or
OP1F_VCVARSALL); skipped where neither is. Also the tree's side: the names exported and no inner one, the source
listed, the header's block, the cards unit's two asks in the input path and the record's event, the pages.

  python -I -m unittest discover -s tools/tests -p "test_key_pass.py"
"""
import json
import os
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HOST = os.path.join(ROOT, "tools", "tests", "host")
MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(HOST, "key_pass_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
NAMES = ("op1f_key_pass", "op1f_key_pass_1")
INNER = ("op1f_key_pass_took", "op1f_key_pass_owed", "op1f_cards_input_now", "op1f_cards_key_hand")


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
        js = os.path.join(out, "key_pass_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /Fe:key_pass_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "key_pass_test.exe")], capture_output=True, text=True, errors="replace")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


def between(text, start, end):
    """The text from the line `start` begins to the next `end` (or the end of the text)."""
    at = text.index(start)
    stop = text.find(end, at + len(start))
    return text[at:] if stop < 0 else text[at:stop]


class KeyPass(unittest.TestCase):
    def test_every_case_on_the_pc(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("key pass host test: ok", done.stdout)

    def test_the_base_exports_the_part_and_nothing_inner(self):
        recipe = load("packs", "base.json")
        exports = recipe["exports"]
        for name in NAMES:
            self.assertEqual(exports.count(name), 1, name)
        for name in INNER:
            self.assertNotIn(name, exports)
        self.assertEqual(recipe["sources"].count("module/build_b80_key_pass.cpp"), 1)

    def test_the_header_block(self):
        text = between(load("module", "build_r6e_card.h"), "// Base 80: a key's press handed on later", "\n// Base ")
        self.assertEqual(sorted(set(re.findall(r'OP1F_NAMED\("(\w+)"\)', text))), sorted(NAMES))
        self.assertIn('extern "C" int op1f_key_pass(const Op1fCard* card, const Op1fInput* event) OP1F_NAMED("op1f_key_pass");', text)
        self.assertIn('extern "C" const unsigned op1f_key_pass_1 OP1F_NAMED("op1f_key_pass_1");', text)
        self.assertIn("__attribute__((weak))", text)                                  # how a pack takes them as optional

    def test_the_cards_unit_asks_in_the_input_path(self):
        """The down: an up still owed for the key sent first, before the top page; the taker told right after the
        offer, before anything else decides on it. The up: asked after the taker was told, before the up is counted as
        taken, and sent where the press went. Every input call's record holds its event, cleared with it."""
        cards = load("module", "build_r6d_cards.cpp")
        down = between(cards, 'extern "C" int op1f_input_down(const u32* record, int shifted) {', "\n}\n")
        steps = ["count(&input.down);", "u32 to = op1f_key_pass_owed(key);", "if (to != 0) owed_up(key, to, 0);",
                 "if (top_input(shifted ?", "u32 who = offer(&e);", "op1f_key_pass_took(record, shifted, who);", "if (who == 0) {"]
        places = [down.find(s) for s in steps]
        self.assertNotIn(-1, places, steps)
        self.assertEqual(places, sorted(places))
        up = between(cards, 'extern "C" int op1f_input_up(int key) {', "\n}\n")
        steps = ["input_call(who - 1, op1f_cards_2.slots[who - 1].card, &e);",
                 "u32 to = op1f_key_pass_owed((u32)key);", "if (to != 0) return owed_up((u32)key, to, 1);",
                 "count(&input.took_up[who - 1]);"]
        places = [up.find(s) for s in steps]
        self.assertNotIn(-1, places, steps)
        self.assertEqual(places, sorted(places))
        call = between(cards, "static inline __attribute__((always_inline)) int input_call(", "\n}\n")
        self.assertIn("records[kept.who - 1u].event = EVENT_OF(e->what, e->key);", call)
        self.assertLess(call.index("EVENT_OF(e->what, e->key)"), call.index("card->input(e)"))
        for f in ('extern "C" OP1F_APART void op1f_cards_call_in(', 'extern "C" OP1F_APART void op1f_cards_call_out('):
            self.assertIn(".event = 0;", between(cards, f, "\n}\n"), f)
        self.assertIn('extern "C" unsigned op1f_cards_input_now(const Op1fCard* card) OP1F_NAMED("op1f_cards_input_now");', cards)

    def test_the_hand_on_does_what_a_0_at_the_press_would(self):
        """op1f_cards_key_hand: the base's own takers in op1f_input_down's order (the top page, T1's list of packs, the
        LFO page's red tap, the hosted page), the unit's own key-down function only where none takes it; the taking
        pack's mark kept; the call's time moved out of the pack's record, set aside meanwhile so that no call inside it
        takes its time off the pack's. The owed up goes where the press went; the unit's own up through its room."""
        cards = load("module", "build_r6d_cards.cpp")
        hand = between(cards, 'extern "C" OP1F_APART unsigned op1f_cards_key_hand(', "\n}\n")
        steps = ["u8 was = input.held[key];", "records[place - 1u].aside = 1;", "if (top_input(what, key, 0, record)) to = (u32)KEY_TO_TOP;",
                 "op1f_options_down(key)) to = (u32)KEY_TO_OPTIONS;", "op1f_lfo_more_down(record, shifted)) to = (u32)KEY_TO_LFO;",
                 "if (hosted_takes(&e)) to = (u32)KEY_TO_HOSTED;", "UNIT_DOWN(shifted, record);", "input.held[key] = was;",
                 "records[place - 1u].began += took;", "records[place - 1u].busy += audio;", "records[place - 1u].aside = 0;"]
        places = [hand.find(s) for s in steps]
        self.assertNotIn(-1, places, steps)
        self.assertEqual(places, sorted(places))
        owed = between(cards, "static OP1F_APART int owed_up(u32 key, u32 to, int in_up) {", "\n}\n")
        for s in ("input.held[key] = (u8)TOP_HELD;", "top_input(OP1F_UP, key, 0, 0);", "op1f_lfo_more_up((int)key);",
                  "if (in_up) return 0;", "UNIT_UP(key);"):
            self.assertIn(s, owed, s)
        out = between(cards, 'extern "C" OP1F_APART void op1f_cards_call_out(', "\n}\n")
        self.assertIn("records[i].aside", out)
        for room in ("op1f_input_down_room", "op1f_input_shift_room", "op1f_input_up_room"):
            self.assertIn('OP1F_NAMED("%s")' % room, cards)
        unit = load("module", "build_b80_key_pass.cpp")
        self.assertIn("op1f_cards_key_hand(card, record, (int)shifted);", unit)
        self.assertIsNone(re.search(r"0x8[0-9a-f]{7}", unit))

    def test_the_pages(self):
        base = load("docs", "base.md")
        page = between(base, "### Base 80: a key's press handed on later", "\n### ")
        for name in NAMES + ("OP1F_EMPTY", "OP1F_NOT_NOW", "OP1F_BAD_NAME"):
            self.assertIn(name, page, name)
        self.assertIn("[A key's press handed on later](#base-80-a-keys-press-handed-on-later)", base)
        self.assertIn("`op1f_key_pass_1` (base 80)", load("docs", "packs.md"))


if __name__ == "__main__":
    unittest.main()
