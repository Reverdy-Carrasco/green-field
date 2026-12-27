"""Step R36: an engine pack's sounds' folder left out of the sound list while the pack is off, on the PC. Two units on
one disk in memory: the engines unit (module/build_r6d_engines.cpp) writes an engine's sounds and the record
user/pf/.sounds-<engine> of what it wrote; the hidden-folders unit (module/build_r36_hidden.cpp) reads it at the
firmware's walk of the sound folders. Base 86 (#307): an engine's folder the base did not make, a sound the owner
deletes over the next starts, and lines of the store user/pf/.engines that do not read, in both units. tools/tests/host/engines_hidden_test.cpp is built once for a 32-bit target and
run once, every case inside, each a named check this test holds; the first record's lines are held to zlib's CRC-32
of the files they name. Built with emscripten and node where both are at hand, else with Visual Studio's compiler for
x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is."""
import os
import re
import shutil
import subprocess
import tempfile
import unittest
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HOST = os.path.join(ROOT, "tools", "tests", "host")
MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(HOST, "engines_hidden_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")

CHECKS = [
    "the harness's CRC-32 is zlib's",
    "one counter word for both units: 0x08023a84",
    # the record (the engines unit)
    "record: the sound files written byte for byte as the elder wrote them",
    "record: written once, after every sound and the store's line of the version",
    "record: the version first, a line a sound with its file's size and CRC-32",
    "record: its line said",
    "record: an up-to-date record makes no write",
    "record: a version that changes a sound's text keeps the line of its earlier file, never written over",
    "record: a file of the owner's under a pack sound's name gets no line",
    "record: an unreadable record of this form is made again, taking nothing in",
    "record: a full record gives up earlier versions' lines first",
    "record: at most one file opened a frame",
    "record: line 26 with the sounds found naming the engine, as before without them",
    # a folder's first record: the sounds in it that name the engine (the owner's word, 2026-12-02)
    "adopt: with no record, the folder's sounds that name the engine get lines",
    "adopt: the folder then left out once the engine is not registered",
    "adopt: none for a file without the member",
    "adopt: none for a file naming another engine",
    "adopt: none for a file too big or empty, one byte under the room taken",
    "adopt: none for a name not plain, too long or not ending in .json, 23 characters taken",
    "adopt: none with a whole record of this form at the same version",
    "adopt: none at a version bump of a whole record",
    "adopt: an elder-form record keeps the folder listed, no record, until it is made again",
    "adopt: an elder-form record made again, with the folder's sounds that name the engine",
    "adopt: a full record stops adopting, no line given up, no file read after",
    "adopt: at most one file or folder opened a frame, each closed in its frame",
    # end to end
    "end to end: the record the engines unit wrote is the one the walk takes, the folder left out",
    "end to end: the disk mode's count less the sounds left out",
    "end to end: the folder listed again once the engine is registered",
    "end to end: the record of 2b, with the earlier file's line, leaves the folder out",
    "end to end: the owner's file keeps the folder listed, said by its name",
    "end to end: a full record still leaves the folder out",
    "end to end: an older base's store line, no record: the folder listed",
    "end to end: an older base's store line at the same version: no sound written again",
    "end to end: the record made for an older base's folder leaves it out at the next start",
    # the walk (the hidden-folders unit)
    "walk: nothing left out before op1f_engines_known()",
    "walk: left out when every sound file is in the record as written",
    "walk: kept for a file not in the record",
    "walk: kept for a file of the same size and other bytes",
    "walk: kept for a file of another size",
    "walk: kept with no record",
    "walk: kept for a store line with MADE 0, its record never read",
    "walk: kept for an engine registered, its record never read",
    "walk: a folder of the owner's listed",
    "walk: an empty folder left out",
    "walk: the counter raised at the end of the user's pass by the sounds left out",
    "walk: the factory's pass untouched",
    "walk: each top entry held while its folder is listed",
    "walk: the disk mode's count less the sounds left out",
    "walk: the disk mode's count never below 0, the firmware's 0 as it is",
    "walk: every folder and file closed",
    "walk: the drum's passes untouched",
    "walk: the store read once a start",
    "walk: a second walk meeting one under way leaves nothing out",
    "walk: a record that does not read whole keeps its folder, 64 lines read whole",
    "walk: a store with no candidate: the walk that read it ends, the next begins and ends, nothing stuck",
    # the line (op1f_hidden_frame)
    "line: none before the engines are known",
    "line: one for a walk whose result changed, said once",
    "line: none for a walk with the same result",
    "line: one when a walk's result changes",
    "line: a frame during a walk says nothing, the next after it says the walk's",
    "line: the widest under 260 with the logger's prefix",
    # base 86 (#307): a folder there before the base first listed the engine
    "empty folder: not listed while the unit's count is not to be had",
    "empty folder: listed once, in the frame that gives the room",
    "empty folder: it counts as the base's and gets every sound",
    "empty folder: left out of the list once the pack is off, as one the base made",
    "empty folder: with no room nothing is written and it stays unmarked",
    "not made: a folder the base did not make gets the missing sounds",
    "not made: what is there is never written over",
    "not made: the room weighed for the missing sounds alone",
    "not made: listed once, the version kept, no mark and no record",
    "not made: never left out of the list",
    # a sound the owner deletes
    "deleted: gone for good at the next starts, a folder the base made",
    "deleted: back once with a new version, a folder the base made",
    "deleted: gone for good at the next starts, a folder it did not make",
    "deleted: back once with a new version, a folder it did not make",
    "deleted: back once when the engine's line did not read, then gone for good",
    # a line of the store user/pf/.engines that does not read
    "bad line: the base reads on, the engine after it keeps its line",
    "bad line: the walk reads on, the folder after it is left out",
    "bad line: the store written next holds every good line",
    "bad line: each unit tells the lines passed over once, under 260 with the logger's prefix",
    "bad line: a last line with no newline is not trusted, those before it count",
    "bad line: with more lines than the store holds, the registered engine's is kept",
    "bad line: with more lines than the store holds, the walk reads the last",
    "bad line: a store past the most read ends there, its first lines count",
    "bad line: at most one file opened a frame, every one closed",
    # a store that cannot be written
    "store fails: tried three times in a start, told once",
    "store fails: the sounds of the engine whose folder the base made go on, its record too",
    "store fails: no folder made or written into without its line, the room given back",
    "store fails: a deleted sound stays gone at the next start, the store failing still",
    "store fails: at the next start that lands every line is right and the others get their sounds",
    "store fails: twice, then it lands: all as with no failure, nothing told",
    "store fails: after the marks landed, none is lost and a deleted sound comes back once at the most",
]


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


def build_and_run(out, harness=HARNESS, module=MODULE):
    """The harness built and run once: its output, or None when no compiler is at hand."""
    if shutil.which("em++") and shutil.which("node"):
        js = os.path.join(out, "engines_hidden.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", module, "-I", HOST, harness, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /I "%s" /Fe:engines_hidden.exe "%s" || exit /b 1\n'
                % (found, module, HOST, harness))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "engines_hidden.exe")], capture_output=True, text=True, errors="replace")


class TheFolderOfAnEngineTakenOff(unittest.TestCase):
    done = None

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as out:
            cls.done = build_and_run(out)

    def setUp(self):
        if self.done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")

    def test_every_named_check_of_the_record_the_walk_and_the_line_holds(self):
        text = self.done.stdout + self.done.stderr
        found = {name: status for status, name in re.findall(r"^check (ok|FAIL): (.+?)\r?$", self.done.stdout, re.M)}
        self.assertEqual(sorted(found), sorted(CHECKS), "the harness's checks are the ones this test holds")
        self.assertEqual([name for name in CHECKS if found[name] != "ok"], [], text)
        self.assertEqual(self.done.returncode, 0, text)
        self.assertIn("engines hidden host test: ok", self.done.stdout)

    def test_the_first_record_s_lines_hold_zlib_s_crc_32_of_the_files_written(self):
        lines = re.findall(r"^zlib (\d+) ([0-9a-f]{8}) ([0-9a-f]*)$", self.done.stdout, re.M)
        self.assertEqual(len(lines), 3, self.done.stdout)
        for size, crc, data in lines:
            data = bytes.fromhex(data)
            self.assertEqual(len(data), int(size))
            self.assertEqual(zlib.crc32(data), int(crc, 16))


if __name__ == "__main__":
    unittest.main()
