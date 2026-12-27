"""Base 85, the PACKS page (module/build_b85_packs.cpp): tools/tests/host/packs_test.cpp built once for a 32-bit target
and run, every case in that one program (the files listed, a pack's header, the sort, the letter jump, a notes file's
head and its refusals, the description wrapped, the size). Built with emscripten and node where both are at hand, else
with Visual Studio's compiler for x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is. Also the tree's
side: the source and the picture listed, the page's frame work beside PERFS's, the row ALL PACKS in the options unit,
and the picture's places.

  python -I -m unittest discover -s tools/tests -p "test_b85_packs.py"
"""
import os
import re
import tempfile
import unittest

from test_b75_perfs import ROOT, HOST, load, vcvarsall  # noqa: F401  (the same compiler search)
import shutil
import subprocess

MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(HOST, "packs_test.cpp")
FEWEST_CASES = 60


def build_and_run(out):
    """The harness built and run once: its output, or None when no compiler is at hand."""
    if shutil.which("em++") and shutil.which("node"):
        js = os.path.join(out, "packs_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /Fe:packs_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "packs_test.exe")], capture_output=True, text=True, errors="replace")


class Packs(unittest.TestCase):
    def test_the_pure_parts_on_the_pc(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("packs host test: ok", done.stdout)
        self.assertGreaterEqual(len(re.findall(r"^case: ", done.stdout, re.M)), FEWEST_CASES, done.stdout)

    def test_the_base_takes_it_in(self):
        recipe = load("packs", "base.json")
        self.assertEqual(recipe["sources"].count("module/build_b85_packs.cpp"), 1)
        self.assertIn({"name": "packs.svg", "file": "pictures/base/packs.svg.make"}, recipe["pictures"])
        for name in ("op1f_packs_frame", "op1f_packs_count", "op1f_packs_ask_open", "packs_open_manual"):
            self.assertNotIn(name, recipe["exports"], name)       # names between the base's units, no pack's
        measure = load("module", "build_r2_measure.cpp")
        packs = measure.index("if (&op1f_packs_frame != 0) op1f_packs_frame(fb);")
        self.assertLess(measure.index("if (&op1f_perfs_frame != 0) op1f_perfs_frame(fb);"), packs)
        self.assertLess(packs, measure.index("if (&op1f_heap_frame != 0) op1f_heap_frame(fb);"))
        options = load("module", "build_r8_options.cpp")
        self.assertIn('STOCK_LINE_NAME(screen, i, "all packs");', options)
        self.assertIn("op1f_packs_ask_open(1u);", options)

    def test_the_firmware_id_is_the_loaders_and_the_doors(self):
        page = re.search(r"PACKS_OS_ID = (0x[0-9a-f]+)u;", load("module", "build_b85_packs.cpp")).group(1)
        loader = re.search(r"OS_ID = (0x[0-9a-f]+)u;", load("module", "build_m4_loader.cpp")).group(1)
        door = re.search(r"DOOR_OS_ID = (0x[0-9a-f]+)u,", load("module", "build_r4c_door.cpp")).group(1)
        self.assertEqual(page, loader)
        self.assertEqual(page, door)

    def test_the_removal_goes_through_the_door_alone(self):
        source = load("module", "build_b85_packs.cpp")
        self.assertIn("op1f_door_ask_remove(names, k)", source)
        self.assertIn("op1f_door_remove_asked()", source)
        for call in ("remove(", "unlink(", "B85_FILE_DELETE", "FILE_REMOVE"):   # nothing of the page deletes a file
            self.assertNotIn(call, source.replace("ask_remove(", "").replace("_remove_", ""), call)

    def test_every_place_the_page_names_is_in_its_picture(self):
        source = load("module", "build_b85_packs.cpp")
        picture = load("pictures", "base", "packs.svg.make")
        table = source[source.index("PLACE[PLACES] = {"):]
        table = table[:table.index("};")]
        names = re.findall(r'"(pk_\w+)"', table)
        self.assertEqual(len(names), 24)
        for name in names:
            self.assertEqual(picture.count('id="%s"' % name), 1, name)
        self.assertNotRegex(picture, r' d="[^"]*[AaQqTt]', "only the path commands a stock picture uses")


if __name__ == "__main__":
    unittest.main()
