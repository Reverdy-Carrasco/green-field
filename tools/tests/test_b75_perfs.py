"""Base 75, the PERFS page (module/build_b75_perfs.cpp): tools/tests/host/perfs_test.cpp built once for a 32-bit target
and run, every case in that one program (the figures in words, the reasons, the rank, the order, the fold). Built with
emscripten and node where both are at hand, else with Visual Studio's compiler for x86 (found by vswhere, or
OP1F_VCVARSALL); skipped where neither is. Also the tree's side: the source and the picture listed, the row added behind
PACKS by the options unit, the page's frame work before the heap's notice, and the picture's places.

  python -I -m unittest discover -s tools/tests -p "test_b75_perfs.py"
"""
import json
import os
import re
import shutil
import subprocess
import unittest
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HOST = os.path.join(ROOT, "tools", "tests", "host")
MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(HOST, "perfs_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
FEWEST_CASES = 30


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
        js = os.path.join(out, "perfs_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /Fe:perfs_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "perfs_test.exe")], capture_output=True, text=True, errors="replace")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


class Perfs(unittest.TestCase):
    def test_the_words_and_the_order_on_the_pc(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("perfs host test: ok", done.stdout)
        self.assertGreaterEqual(len(re.findall(r"^case: ", done.stdout, re.M)), FEWEST_CASES, done.stdout)

    def test_the_base_takes_it_in(self):
        recipe = load("packs", "base.json")
        self.assertEqual(recipe["sources"].count("module/build_b75_perfs.cpp"), 1)
        self.assertIn({"name": "perfs.svg", "file": "pictures/base/perfs.svg.make"}, recipe["pictures"])
        for name in ("op1f_perfs_row", "op1f_perfs_frame"):
            self.assertNotIn(name, recipe["exports"], name)       # names between the base's units, no pack's
        measure = load("module", "build_r2_measure.cpp")
        perfs = measure.index("if (&op1f_perfs_frame != 0) op1f_perfs_frame(fb);")
        self.assertLess(measure.index("op1f_cards_frame();"), perfs)
        self.assertLess(perfs, measure.index("if (&op1f_heap_frame != 0) op1f_heap_frame(fb);"))
        options = load("module", "build_r8_options.cpp")
        add = options.index("STOCK_ADD(owner, &row_controller);")
        self.assertLess(add, options.index("void* perfs = &op1f_perfs_row != 0 ? op1f_perfs_row() : 0;"))

    def test_the_red_press_on_the_display_thread(self):
        """Base 85: the key thread only counts the red click; the frame's work presses on the line the page last showed,
        new peaks only through the red press, the red hint's words only from the pack of the line chosen."""
        source = load("module", "build_b75_perfs.cpp")
        self.assertIn('#include "build_b85_back.h"', source)
        keys = source[source.index("static void count_key("):source.index("// Where a key goes while the page is up.")]
        self.assertNotIn("red_press", keys)
        frame = source[source.index('extern "C" void op1f_perfs_frame(u16* fb) {'):]
        frame = frame[:frame.index("\n}\n")]
        self.assertEqual(frame.count("red_press(slot)"), 1)
        self.assertIn("u32 slot = chosen_now(n, kept)", frame)
        self.assertEqual(source.count("op1f_usage_new_peaks();"), 1)           # inside red_press, after the five
        self.assertEqual(source.count('"PRESS: NEW PEAKS"'), 1)
        self.assertIn("text(fb, 368, 213, red_words(slot), RED);", source)
        self.assertNotIn("UNTIL RESTART", source)
        happened = source[source.index("static void paint_happened("):source.index("// ---------------------------------------------------------------- one pack's page")]
        self.assertEqual(happened.count('"BACK ON", GREY);'), 2)                # the newest event and an older one

    def test_every_place_the_page_names_is_in_its_picture(self):
        source = load("module", "build_b75_perfs.cpp")
        picture = load("pictures", "base", "perfs.svg.make")
        table = source[source.index("PLACE[PLACES] = {"):]
        table = table[:table.index("};")]
        names = re.findall(r'"(p[fpw]_\w+)"', table)
        self.assertEqual(len(names), 47)                          # base 77: pw_p and pw_w, WHAT HAPPENED's part and why
        for name in names:
            self.assertEqual(picture.count('id="%s"' % name), 1, name)
        self.assertNotRegex(picture, r' d="[^"]*[AaQqTt]', "only the path commands a stock picture uses")


if __name__ == "__main__":
    unittest.main()
