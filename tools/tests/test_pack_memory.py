"""Run the pack API against the real allocator with simulated spare RAM.

tools/tests/host/pack_memory/test.cpp built with module/build_r5_memory.cpp and module/build_pack_memory.cpp for a
32-bit target and run. Built with emscripten and node where both are at hand, else with Visual Studio's compiler for x86
(found by vswhere, or OP1F_VCVARSALL); skipped where neither is.

  python -I -m unittest discover -s tools/tests -p "test_pack_memory.py"
"""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
MODULE = ROOT / "module"
HOST = ROOT / "tools" / "tests" / "host" / "pack_memory"
SOURCES = [MODULE / "build_r5_memory.cpp", MODULE / "build_pack_memory.cpp", HOST / "test.cpp"]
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
        js = Path(out) / "pack_memory.js"
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-DOP1F_SPARE_R19_HOST", "-I", str(MODULE), "-I", str(HOST),
                        "-sINITIAL_MEMORY=100663296", *map(str, SOURCES), "-o", str(js)], check=True, capture_output=True)
        return subprocess.run(["node", str(js)], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    # msvc.h, included before each source, takes away the GNU attributes the module's headers carry.
    script = Path(out) / "build.bat"
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /DOP1F_SPARE_R19_HOST '
                '/FI"%s" /I "%s" /I "%s" /Fe:pack_memory.exe %s || exit /b 1\n'
                % (found, HOST / "msvc.h", MODULE, HOST, " ".join('"%s"' % s for s in SOURCES)))
    built = subprocess.run(["cmd", "/d", "/c", str(script)], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([str(Path(out) / "pack_memory.exe")], capture_output=True, text=True, errors="replace")


class PackMemory(unittest.TestCase):
    def test_on_demand_memory(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("pack memory tests passed", done.stdout)
