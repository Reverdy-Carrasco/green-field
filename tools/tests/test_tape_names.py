"""Base 86, the names of the tapes of the disk mode's folders (module/build_b86_tape_names.cpp):
tools/tests/host/tape_names_test.cpp built once for a 32-bit target and run, every case in that one program. Built with
emscripten and node where both are at hand, else with Visual Studio's compiler for x86 (found by vswhere, or
OP1F_VCVARSALL); skipped where neither is. Built once more with the firmware's own call at both places (OP1F_BEFORE), and
once with the whole name found but every new name the firmware's (OP1F_FIRST), where two tapes could get one name: the
checks of each mend must fail there. Also the tree's side: the sources listed, nothing exported, the two places in both
profiles, and what the stubs do with the registers they are handed.

  python -I -m unittest discover -s tools/tests -p "test_tape_names.py"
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
HARNESS = os.path.join(HOST, "tape_names_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
# The harness's checks, by name. SAME: those that hold with the firmware's own call too; SAME_FIRST: with the whole
# name found and every new name the firmware's.
CHECKS = [
    "a tape with a long name: its folder opens it, and no tape is made",
    "two tapes with the same first twelve letters, and one named by those twelve: each its own folder",
    "a name of twelve letters or fewer opens its own tape, as before",
    "a short name with capitals, as a pack may give: its own tape too",
    "thirty-six letters, fifteen and sixteen bytes, letters of two bytes: whole",
    "all eight places taken: the long name has its folder, and a folder of the computer's gets none",
    "a folder made on the computer: its name shortened as before, one tape made, and found when the folders are built",
    "a long name's folder deleted on the computer: its own tape goes; the same name brought again is a new one's",
    "a long name's folder given a new name on the computer: its own tape gets it, shortened as before",
    "no name at all, and the words of an empty place: as before",
    "one line in the log for a long name, whole at its longest",
    "a new name whose short form is an empty twin's: whole, and the twin's delete leaves the recording",
    "two tapes given new names that begin alike: two names, and the second's delete leaves the first",
    "a new name another tape has, or over thirty-six letters: the tape keeps its own, and the log says so",
    "a new name whose short form the tape has already: as before",
    "two places with one name already: the first is the folder's",
    "a folder copied on the computer: a tape of its own, and none that is there is opened",
    "a folder made with a name a tape has: a number behind it, and with no place free no folder",
    "new names with letters of two bytes, and a byte that is no letter's",
    "every block of a text given back once",
]
BUILDS = (("now", ""), ("before", "OP1F_BEFORE"), ("first", "OP1F_FIRST"))
SAME = (2, 6, 9, 14, 15, 19)
SAME_FIRST = (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 14, 15, 19)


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
    """The harness built each way of BUILDS and run: their outputs, or None when no compiler is at hand."""
    if shutil.which("em++") and shutil.which("node"):
        done = []
        for name, way in BUILDS:
            js = os.path.join(out, name + ".js")
            subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST"] + (["-D" + way] if way else []) + ["-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
            done.append(subprocess.run(["node", js], capture_output=True, text=True, encoding="utf-8", errors="replace"))
        return done
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    line = 'cl /nologo /std:c++17 /EHsc /W3 /Od /RTCs /DOP1F_HOST %s /I "%s" /Fo:%s.obj /Fe:%s.exe "%s" || exit /b 1\n'
    with open(script, "w", encoding="ascii", newline="\r\n") as f:                   # /RTCs: a byte left unset shows on every build
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\n' % found
                + "".join(line % ("/D" + way if way else "", MODULE, name, name, HARNESS) for name, way in BUILDS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return [subprocess.run([os.path.join(out, name + ".exe")], capture_output=True, text=True, encoding="utf-8", errors="replace") for name, _ in BUILDS]


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


def checks_of(run):
    return {name: status for status, name in re.findall(r"^check (ok|FAIL): (.+?)\r?$", run.stdout, re.M)}


class TapeNames(unittest.TestCase):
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
        self.assertIn("tape names host test: ok", now.stdout)

    def test_the_checks_fail_with_the_firmwares_own_call(self):
        if self.done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        for run, same in ((self.done[1], SAME), (self.done[2], SAME_FIRST)):
            found = checks_of(run)
            self.assertEqual([i for i, name in enumerate(CHECKS) if found[name] == "ok"], list(same))

    def test_the_base_takes_it_in(self):
        recipe = load("packs", "base.json")
        for source in ("module/build_b86_tape_names.cpp", "module/build_b86_tape_names.s"):
            self.assertEqual(recipe["sources"].count(source), 1, source)
        for name in ("op1f_tape_folder_name", "op1f_tape_folder_stub", "op1f_tape_new_name", "op1f_tape_rename_stub"):
            self.assertNotIn(name, recipe["exports"], name)                     # the base's own, no pack's

    def test_the_places_in_both_profiles(self):
        """The two places: where a folder's tape is looked for, and where a folder is given a new name. The whole of what shortens a name."""
        for file in ("op1f-1.7.3.json", "op1f-1.7.3-n2.json"):
            profile = load("profiles", file)
            patches = [p for p in profile["patches"] if 0x8fcbbbae <= int(p["address"], 16) < 0x8fcbbf88]
            self.assertEqual([(p["address"], p["length"], p["group"]) for p in patches], [("0x8fcbbe16", 8, "base"), ("0x8fcbbcde", 8, "base")], file)
            table = {e["address"]: e for t in profile["tables"] for e in t["entries"]}
            for address, stub in (("0x8fcbbe16", "op1f_tape_folder_stub"), ("0x8fcbbcde", "op1f_tape_rename_stub")):
                self.assertEqual((table[address]["form"], table[address]["target"]), ("call", stub), file)

    def test_the_stubs_keep_what_the_firmware_goes_on_with(self):
        """The arguments before the call, the argument space around it, and behind the first 16 in R5."""
        source = load("module", "build_b86_tape_names.s")
        for stub, before, call, behind in (
                ("op1f_tape_folder_stub", ["R0 = R7;"], "op1f_tape_folder_name", ["R5 = 16 (X);"]),
                ("op1f_tape_rename_stub", ["R1 = R6;", "R0 = R6;", "R0 += 28;", "R2 = R7;", "R2 += 4;"], "op1f_tape_new_name", [])):
            code = [line.split("/*")[0].strip() for line in source.split(stub + ":\n", 1)[1].split(".size", 1)[0].splitlines()]
            self.assertEqual([line for line in code if line],
                             ["[--SP] = RETS;", "SP += -12;"] + before + ["CALL %s;" % call, "SP += 12;", "RETS = [SP++];"] + behind + ["RTS;"], stub)


if __name__ == "__main__":
    unittest.main()
