"""Base 86, room in the unit's list of what can be saved (module/build_b86_save_list.cpp): tools/tests/host/save_list_test.cpp
built once for a 32-bit target and run, every case in that one program. Built with emscripten and node where both are at
hand, else with Visual Studio's compiler for x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is. Built once
more without the part (OP1F_BEFORE), where the unit must stop. Also the tree's side: the source listed, no place of the firmware and
no name offered for it, where the base calls it, and the credit.

  python -I -m unittest discover -s tools/tests -p "test_save_list.py"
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
HARNESS = os.path.join(HOST, "save_list_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
# The harness's checks, by name. STOPS: the three that hold the stop itself, which the unit without the part must fail.
CHECKS = [
    "a start with 92 of 94: 92 of 140 within a second, the same entries in the same order, the old block given back, one line",
    "a full list, a long save, and the finger sequencer's first use: the unit goes on",
    "both sequencers' first use in one long save: the unit goes on",
    "79 to 94 entries of 94: each list gets 48 free places, and takes 48 more without a move",
    "16 places free or more, or a pack that made the room: left as it is",
    "a list too long for a short stretch: left as it is",
    "a busy worker: nothing until it rested in thirty frames in a row",
    "a worker that rests twenty-nine frames at a time: nothing yet",
    "a worker that never rests: given up after 36000 frames with one line, and nothing later",
    "the disk mode open: nothing and no frame counted; closed again: done after thirty frames",
    "an entry joins while the block is asked for: that block is given back, and the next quiet moment moves all 93",
    "an entry leaves while the block is asked for: the same, with 91",
    "the list moves by itself while the block is asked for: the block is given back, the list has its room",
    "one leaves and one joins meanwhile, the three words the same: the entries of that moment are the ones moved",
    "the worker wakes while the block is asked for: that block is given back, and the save has its list to the end",
    "the disk mode opens while the block is asked for: that block is given back, done once it is closed",
    "a joining half done by a thread above while the block is asked for: that block is given back, and the joining ends well",
    "the same, and the part does not see that thread: the unit stops",
    "a thread above ready at each look: every block given back, done once none is",
    "a list that changes every time: every block given back, and given up after 36000 frames",
    "no room in the heap: no block is asked for, the list is left as it is, one line",
    "a list the start has not made yet: waited for",
    "a firmware whose worker is not the one known (its name, where it rests, where its registers are kept): nothing is touched",
    "once a start",
]
STOPS = (1, 2, 3)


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
    """The harness built as it is and once without the part, both run: their outputs, or None when no compiler is at hand."""
    if shutil.which("em++") and shutil.which("node"):
        done = []
        for name, more in (("now", []), ("before", ["-DOP1F_BEFORE"])):
            js = os.path.join(out, name + ".js")
            subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST"] + more + ["-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
            done.append(subprocess.run(["node", js], capture_output=True, text=True))
        return done
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    line = 'cl /nologo /std:c++17 /EHsc /W3 /Od /RTCs /DOP1F_HOST %s /I "%s" /Fo:%s.obj /Fe:%s.exe "%s" || exit /b 1\n'
    with open(script, "w", encoding="ascii", newline="\r\n") as f:                   # /RTCs: a byte left unset shows on every build
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\n' % found + line % ("", MODULE, "now", "now", HARNESS)
                + line % ("/DOP1F_BEFORE", MODULE, "before", "before", HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return [subprocess.run([os.path.join(out, name + ".exe")], capture_output=True, text=True, errors="replace") for name in ("now", "before")]


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


def checks_of(run):
    return {name: status for status, name in re.findall(r"^check (ok|FAIL): (.+?)\r?$", run.stdout, re.M)}


class SaveList(unittest.TestCase):
    done = None

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as out:
            cls.done = build_and_run(out)

    def test_every_named_check_holds(self):
        if self.done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        now = self.done[0]
        found = checks_of(now)
        self.assertEqual(list(found), CHECKS, now.stdout + now.stderr)
        self.assertEqual([name for name in CHECKS if found[name] != "ok"], [], now.stdout + now.stderr)
        self.assertEqual(now.returncode, 0)
        self.assertIn("save list host test: ok", now.stdout)

    def test_the_unit_without_the_part_stops(self):
        if self.done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        before = checks_of(self.done[1])
        self.assertEqual([before[CHECKS[i]] for i in STOPS], ["FAIL"] * len(STOPS), self.done[1].stdout)

    def test_the_base_takes_it_in_and_offers_nothing_for_it(self):
        recipe = load("packs", "base.json")
        self.assertEqual(recipe["sources"].count("module/build_b86_save_list.cpp"), 1)
        self.assertEqual([name for name in recipe["exports"] if "save_list" in name], [])
        for file in ("op1f-1.7.3.json", "op1f-1.7.3-n2.json"):
            self.assertNotIn("save_list", json.dumps(load("profiles", file)["tables"]), file)

    def test_where_the_base_calls_it(self):
        """Once a frame, after the cards' frame functions: their first frame makes what they need first."""
        measure = load("module", "build_r2_measure.cpp")
        self.assertEqual(measure.count("op1f_save_list_frame();"), 1)
        self.assertLess(measure.index("    op1f_cards_frame();"), measure.index("if (&op1f_save_list_frame != 0) op1f_save_list_frame();"))

    def test_the_credit(self):
        source = load("module", "build_b86_save_list.cpp")
        for words in ("atticusmas", "Copyright (c) 2026 atticusmas", "builder/regguard.LICENSE"):
            self.assertIn(words, source, words)
        self.assertIn("Copyright (c) 2026 atticusmas (regguard)", load("builder", "regguard.LICENSE"))
        self.assertIn("| `module/build_b86_save_list.cpp` | `builder/regguard.LICENSE` |", load("THIRD-PARTY.md"))


if __name__ == "__main__":
    unittest.main()
