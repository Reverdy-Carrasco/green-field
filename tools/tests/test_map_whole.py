"""Base 84, a tape's map kept whole (module/build_b84_map_whole.cpp): tools/tests/host/map_whole_test.cpp built once
for a 32-bit target and run, every case in that one program, every count of bytes left on the disk among them. Built with
emscripten and node where both are at hand, else with Visual Studio's compiler for x86 (found by vswhere, or
OP1F_VCVARSALL); skipped where neither is. Built once more without the part (OP1F_BEFORE), where the checks must fail: so
they do see a map lost. Also the tree's side: the sources and the one name listed, the five places in both profiles, and
where the base calls the part.

  python -I -m unittest discover -s tools/tests -p "test_map_whole.py"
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
HARNESS = os.path.join(HOST, "map_whole_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
# The harness's checks, by name. SAME: those that hold without the part too.
CHECKS = [
    "a map written whole takes the good one's place, whichever undo record is the live one, with no line",
    "every count of bytes left, a disk that cuts the write short: the good map is the one before or the new one, whole",
    "every count of bytes left, a disk that loses pieces at the close: the good map is the one before or the new one, whole",
    "an unload with a piece lost, the length whole: the good map stays, a line says so",
    "a temporary that could not be opened: an older one beside the map is not taken for it, and goes",
    "a rename the disk refuses: the good map stays; one whose new name shows although it was refused is made again",
    "an unload on a full disk with nothing new to save: a line, no notice",
    "the compare sees every byte of the head, the first, a middle and the last of the map, and the length",
    "a recording on a full disk: the notice within two frames, once, and the disk left alone while it stays full",
    "room made again: the tape saves itself within ten seconds, a line says so, and no more is asked",
    "the next recording on the full disk says it again, the log does not",
    "a map that changed while it was written: saved at the next try, no notice",
    "a save that fails with room there: TAPE NOT SAVED once, tried every ten seconds, saved when it can be",
    "a tape unloaded while it is not saved: said once more, and nothing is asked for the tape loaded after it",
    "a new tape's first map that was not written whole: DISK FULL, and nothing to save later",
    "the list's new tape: not begun under 2 MiB, or with a space that cannot be read; the one behind the last tape's delete goes on",
    "the list's copy of a tape: not begun under 2 MiB, run at 2 MiB",
    "a pack's own file beside the map: the same notice and the same later save for the loaded tape; DISK FULL for one not loaded",
    "the map and two packs' files in one save: saved only when none of them says it is not, in any order",
    "a pack's file that never can be written, alone or with the map: a try every ten seconds and no more, one notice",
    "an unload that could not save with room there: the notice says it too",
    "a refused rename that took the good map away: the whole temporary is left, and the next save puts it in place",
    "a start without the log's file: the map is read and saved all the same, with no handle left open",
    "no file left open, no call out of order",
]
SAME = (0, 7, 17, 23)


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


def between(text, start, end):
    at = text.index(start)
    return text[at:text.index(end, at + len(start))]


def checks_of(run):
    return {name: status for status, name in re.findall(r"^check (ok|FAIL): (.+?)\r?$", run.stdout, re.M)}


class MapWhole(unittest.TestCase):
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
        self.assertEqual(list(found), CHECKS, "the harness's checks are the ones this test holds")
        self.assertEqual([name for name in CHECKS if found[name] != "ok"], [], now.stdout + now.stderr)
        self.assertEqual(now.returncode, 0)
        self.assertIn("map whole host test: ok", now.stdout)

    def test_the_checks_fail_without_the_part(self):
        if self.done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        before = checks_of(self.done[1])
        self.assertEqual([i for i, name in enumerate(CHECKS) if before[name] == "ok"], list(SAME))

    def test_the_base_takes_it_in(self):
        recipe = load("packs", "base.json")
        for source in ("module/build_b84_map_whole.cpp", "module/build_b84_map_whole.s"):
            self.assertEqual(recipe["sources"].count(source), 1, source)
        self.assertEqual(recipe["exports"].count("op1f_tape_unsaved"), 1)
        for name in ("op1f_map_swap", "op1f_map_open", "op1f_map_turn", "op1f_map_frame", "op1f_map_new", "op1f_map_copy", "op1f_notice_say"):
            self.assertNotIn(name, recipe["exports"], name)                     # names between the base's units, no pack's
        self.assertIn('extern "C" void op1f_tape_unsaved(const Op1fCard* card, int place, int unsaved) OP1F_NAMED("op1f_tape_unsaved");', load("module", "build_r6e_card.h"))

    def test_the_places_in_both_profiles(self):
        for file in ("op1f-1.7.3.json", "op1f-1.7.3-n2.json"):
            profile = load("profiles", file)
            patches = {p["address"]: p for p in profile["patches"]}
            table = {e["address"]: e for t in profile["tables"] for e in t["entries"]}
            for address, form, target, room in (("0x8fc22e44", "call", "op1f_map_swap", None), ("0x8fc221da", "call", "op1f_map_open", None), ("0x8d4fb41a", "call", "op1f_map_open", None),
                                                ("0x8c0d79cc", "jump", "op1f_map_new", "op1f_map_new_room"),
                                                ("0x8c0d838c", "jump", "op1f_map_copy", "op1f_map_copy_room")):
                self.assertEqual((patches[address]["length"], patches[address]["group"]), (8, "base"), file)
                entry = table[address]
                self.assertEqual((entry["form"], entry["target"], entry.get("room"), entry.get("copies")), (form, target, room, 8 if room else None), file)

    def test_where_the_base_calls_the_part(self):
        """The turn at the end of the key turn; the frame's before the notice is painted, so that it shows in the same frame."""
        key = between(load("module", "build_b55_sounds.cpp"), 'extern "C" void op1f_sounds_key_turn() {', "\n}\n")
        self.assertLess(key.index("op1f_tape_asks_turn();"), key.index("op1f_map_turn();"))
        measure = load("module", "build_r2_measure.cpp")
        self.assertLess(measure.index("if (&op1f_map_frame != 0) op1f_map_frame();"), measure.index("if (&op1f_heap_frame != 0) op1f_heap_frame(fb);"))


if __name__ == "__main__":
    unittest.main()
