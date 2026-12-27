"""Base 85, the manuals' shortcut, pins and state file (module/build_b85_state.cpp): tools/tests/host/state_test.cpp built
once for a 32-bit target and run, every case in that one program (the shortcut's detector under each setting, the file's
text both ways, the pins' order). Built with emscripten and node where both are at hand, else with Visual Studio's
compiler for x86; skipped where neither is. Also the tree's side: the source listed, the key path's check before the top
page in the down, the up and the turn, the frame work before the reader's, the row MANUAL KEY in the options unit.

  python -I -m unittest discover -s tools/tests -p "test_b85_state.py"
"""
import os
import re
import shutil
import subprocess
import tempfile
import unittest

from test_b75_perfs import ROOT, HOST, load, vcvarsall  # noqa: F401  (the same compiler search)

MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(HOST, "state_test.cpp")
FEWEST_CASES = 100


def build_and_run(out):
    """The harness built and run once: its output, or None when no compiler is at hand."""
    if shutil.which("em++") and shutil.which("node"):
        js = os.path.join(out, "state_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /Fe:state_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "state_test.exe")], capture_output=True, text=True, errors="replace")


class State(unittest.TestCase):
    def test_the_pure_parts_on_the_pc(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("state host test: ok", done.stdout)
        self.assertGreaterEqual(len(re.findall(r"^case: ", done.stdout, re.M)), FEWEST_CASES, done.stdout)

    def test_the_base_takes_it_in(self):
        recipe = load("packs", "base.json")
        self.assertEqual(recipe["sources"].count("module/build_b85_state.cpp"), 1)
        for name in ("op1f_manuals_key", "op1f_manuals_frame", "op1f_manuals_pin", "packs_pin"):
            self.assertNotIn(name, recipe["exports"], name)       # names between the base's units, no pack's
        packs = load("module", "build_b85_packs.cpp")
        self.assertLess(packs.index("op1f_manuals_frame();"), packs.index("op1f_reader_frame(fb);"))
        self.assertNotIn("extern \"C\" void packs_pin(", packs)    # the pins' unit has it
        self.assertNotIn("AFTER_DECLINE_MS", packs)                # PACKS back at once after a decline

    def test_the_key_path_offers_the_shortcut_first(self):
        cards = load("module", "build_r6d_cards.cpp")
        for fn, top in (("op1f_input_down(const u32* record, int shifted) {", "if (top_input(shifted ?"),
                        ("op1f_input_up(int key) {", "if (top_input(OP1F_UP, (u32)key, 0, 0))"),
                        ("op1f_input_turn(int knob, int turn) {", "if (top_input(OP1F_TURN, (u32)knob, turn, 0))")):
            body = cards[cards.index(fn):]
            self.assertLess(body.index("op1f_manuals_key("), body.index(top), fn)

    def test_the_setting_row(self):
        options = load("module", "build_r8_options.cpp")
        self.assertIn('STOCK_LINE_NAME(screen, i, "manual key");', options)
        self.assertIn('{ "shift x2", "help+com", "off" }', options)
        self.assertIn("op1f_manuals_setting_set(w);", options)


if __name__ == "__main__":
    unittest.main()
