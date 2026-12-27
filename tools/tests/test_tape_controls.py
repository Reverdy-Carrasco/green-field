"""The tape's controls for a pack (module/build_b87_tape_controls.cpp) on the PC: tools/tests/host/tape_controls_test.cpp,
built once for a 32-bit target and run, every case in that one program. Built with emscripten and node where both are at
hand, else with Visual Studio's compiler for x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is. Also the
tree's side: the names exported, the source listed, the header's declarations, the places it rides, the firmware's calls
described, and the log's name for every ending of a recording."""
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
HARNESS = os.path.join(HOST, "tape_controls_test.cpp")
UNIT = "module/build_b87_tape_controls.cpp"
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")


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
        js = os.path.join(out, "tape_controls_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /Fe:tape_controls_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "tape_controls_test.exe")], capture_output=True, text=True, errors="replace")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


NAMES = ("op1f_tape_control", "op1f_tape_control_state", "op1f_tape_control_end", "op1f_tape_control_1")
INNER = ("op1f_tape_controls_block", "op1f_tape_controls_turn", "op1f_tape_controls_frame", "op1f_tape_capture_card")


class TapeControls(unittest.TestCase):
    def test_the_controls_on_the_pc(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("tape controls host test: ok", done.stdout)

    def test_the_base_offers_them(self):
        recipe = load("packs", "base.json")
        for name in NAMES:
            self.assertIn(name, recipe["exports"])
        for inner in INNER:
            self.assertNotIn(inner, recipe["exports"])                      # the base's own calls between its units
        self.assertIn(UNIT, recipe["sources"])
        header = load("module", "build_r6e_card.h")
        self.assertIn('extern "C" const char op1f_tape_control_1 OP1F_NAMED("op1f_tape_control_1");', header)   # strong: a pack adds the weak
        self.assertIn("int op1f_tape_control(const Op1fCard* card, const Op1fTapeControl* control)", header)
        self.assertIn("int op1f_tape_control_state(const Op1fCard* card, unsigned* place)", header)
        self.assertIn("void op1f_tape_control_end(const Op1fCard* card)", header)

    def test_the_places_they_ride(self):
        sounds = load("module", "build_b55_sounds.cpp")
        turn = sounds[sounds.index("extern \"C\" void op1f_sounds_key_turn() {"):]
        turn = turn[:turn.index("\n}\n")]
        self.assertEqual(turn.count("op1f_tape_controls_turn();"), 1)       # once, at every key turn, behind the write's and the asks'
        self.assertLess(turn.index("op1f_tape_write_turn();"), turn.index("op1f_tape_controls_turn();"))
        self.assertLess(turn.index("op1f_tape_asks_turn();"), turn.index("op1f_tape_controls_turn();"))
        cards = load("module", "build_r6d_cards.cpp")
        self.assertLess(cards.index("op1f_tape_asks_frame();"), cards.index("op1f_tape_controls_frame();"))
        gain = load("module", "build_b56_tape_gain.cpp")
        self.assertEqual(len(re.findall(r"^\s+op1f_tape_controls_block\(\);", gain, re.M)), 1)

    def test_the_firmware_s_calls_are_described(self):
        words = load("profiles", "op1f-1.7.3-interfaces.json")["functions"]
        page = load("docs", "firmware-interfaces.md")
        unit = load(*UNIT.split("/"))
        calls = re.findall(r"#define STOCK_\w+ \(\(\w+\)(0x[0-9a-f]{8})u\)", unit)
        self.assertEqual(len(calls), 15)
        for address in calls:
            if address in ("0x8c0b2530", "0x8fca81f0"):                     # the key loop's wake and the sleep: the base's own business
                continue
            self.assertIn(address, words)
            self.assertIn("| `%s` |" % address, page)

    def test_every_ending_names_its_pack(self):
        unit = load(*UNIT.split("/"))
        for words in ("ended the recording at %u\"", "ended the recording at %u, asked for %u\"", "stopped the tape at %u%s\""):
            self.assertIn("tape control: '%.16s' " + words, unit)


if __name__ == "__main__":
    unittest.main()
