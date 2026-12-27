"""Base 76, the guard of the unit's whole sound (module/build_b76_guard.cpp): tools/tests/host/guard_test.cpp built once
for a 32-bit target and run, every case in that one program. Built with emscripten and node where both are at hand, else
with Visual Studio's compiler for x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is. Also the tree's
side: the source listed after the measuring unit's, its frame called from that unit's, its names no pack's, and its
sound's half without a line, a mask, a call of its own or a division.

  python -I -m unittest discover -s tools/tests -p "test_b76_guard.py"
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
HARNESS = os.path.join(HOST, "guard_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
FEWEST_CASES = 20                                         # base 77: the moment, the order of trips, the slow call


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
        js = os.path.join(out, "guard_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-DOP1F_GUARD_UNIT", "-I", MODULE, HARNESS, "-o", js],
                       check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /DOP1F_GUARD_UNIT /I "%s" '
                '/Fe:guard_test.exe "%s" /link /INCREMENTAL:NO || exit /b 1\n' % (found, MODULE, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "guard_test.exe")], capture_output=True, text=True, errors="replace")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


def without_comments(text):
    return re.sub(r"//[^\n]*", "", text)


class Guard(unittest.TestCase):
    def test_the_guard_on_the_pc(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("guard host test: ok", done.stdout)
        self.assertGreaterEqual(len(re.findall(r"^case: ", done.stdout, re.M)), FEWEST_CASES, done.stdout)

    def test_the_base_takes_it_in(self):
        sources = load("packs", "base.json")["sources"]
        self.assertEqual(sources.count("module/build_b76_guard.cpp"), 1)
        self.assertEqual(sources.index("module/build_b76_guard.cpp"), sources.index("module/build_b75_usage.cpp") + 1)
        exports = load("packs", "base.json").get("exports", [])
        for name in ("op1f_guard_add", "op1f_guard_sub", "op1f_guard_rearm", "op1f_guard_frame"):
            self.assertNotIn(name, exports, name)                     # names between the base's units, no pack's
        usage = load("module", "build_b75_usage.cpp")
        frame = usage[usage.index('extern "C" void op1f_usage_frame() {'):]
        frame = frame[:frame.index("\n}\n")]
        self.assertEqual(without_comments(frame).count("op1f_guard_frame();"), 1)

    def test_the_sounds_half(self):
        source = load("module", "build_b76_guard.cpp")
        sound = source[source.index("// ---------------------------------------------------------------- the sound's thread"):
                       source.index("// ---------------------------------------------------------------- the display thread")]
        code = without_comments(sound)
        for word in ("op1f_log", "cli", "sti", "MASK", " / ", "/=", " % ", "%="):
            self.assertNotIn(word, code, word)
        for helper in re.findall(r"^static [^\n]*", code, re.M):     # every helper inlined: no call of its own
            self.assertTrue(helper.startswith("static inline __attribute__((always_inline))"), helper)
        self.assertEqual(sorted(re.findall(r'^extern "C" void (op1f_guard_\w+)', code, re.M)),
                         ["op1f_guard_add", "op1f_guard_rearm", "op1f_guard_sub"])


if __name__ == "__main__":
    unittest.main()
