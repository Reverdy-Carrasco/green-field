"""Base 48: the room of the engines' sounds (module/build_r6d_engines.cpp) on the PC: tools/tests/host/engines_room_test.cpp
built once for a 32-bit target and run once, every case inside. While the firmware's check before a user sound is
added is its own (its first eight bytes hold stock's CRC-32), an engine's missing sounds are written only when 20 stay
free under 500 (100 with the classic content); once a pack holds the check, the check's answer gives the room or
refuses it. Base 85: an engine switched off, by one render or by the guard, brought back from PERFS
(op1f_engines_back), the same harness. Built with emscripten and node where both are at hand, else with Visual Studio's
compiler for x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is."""
import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HOST = os.path.join(ROOT, "tools", "tests", "host")
MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(HOST, "engines_room_test.cpp")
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
        js = os.path.join(out, "engines_room.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, "-I", HOST, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /I "%s" /Fe:engines_room.exe "%s" || exit /b 1\n'
                % (found, MODULE, HOST, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "engines_room.exe")], capture_output=True, text=True, errors="replace")


class TheRoomOfTheEnginesSounds(unittest.TestCase):
    def test_the_base_s_limits_with_the_firmware_s_check_and_the_check_s_answer_with_a_pack_s(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("engines room host test: ok", done.stdout)

    def test_the_unit_holds_the_check_s_checksum_and_names_the_check_once(self):
        with open(os.path.join(MODULE, "build_r6d_engines.cpp"), encoding="utf-8") as f:
            text = f.read()
        self.assertIn("static const u32 MAY_ADD_STOCK_CRC = 0x71785ad2u;", text)
        self.assertIn("#define STOCK_MAY_ADD ((MayAddFn)0x8d4fef04u)", text)
        self.assertIn("MAY_ADD_ENTRY = 0x8d4fef04u", text)
        self.assertNotIn("more sounds", text)


if __name__ == "__main__":
    unittest.main()
