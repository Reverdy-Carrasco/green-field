"""The spare memory of the memory unit (module/build_r5_memory.cpp): tools/tests/host/spare_test.cpp built once for a
32-bit target and run, one case a run (the unit keeps its state in its own statics). Built with emscripten and run under
node where both are at hand, else with Visual Studio's clang (clang-cl, for x86, found by vswhere, or OP1F_VCVARSALL),
as test_b75_usage.py finds Visual Studio's compiler; skipped where neither is. clang, as the memory unit's headers use
GNU attributes that Visual Studio's own compiler does not take. Each case must print "case: NAME ok".

  python -I -m unittest discover -s tools/tests -p "test_spare.py"
"""
import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HOST = os.path.join(ROOT, "tools", "tests", "host")
MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(HOST, "spare_test.cpp")
SOURCES = [HARNESS, os.path.join(MODULE, "build_pack_memory.cpp")]   # the pack memory unit: a guard names a ticket's pack
FEWEST_CASES = 16
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")


def visual_studio_clang():
    """Visual Studio's vcvarsall.bat and its clang-cl.exe, or None."""
    given = os.environ.get("OP1F_VCVARSALL", "")
    if given and os.path.exists(given):
        root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(given))))
    elif os.name == "nt" and os.path.exists(VSWHERE):
        found = subprocess.run([VSWHERE, "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Llvm.Clang",
                                "-property", "installationPath"], capture_output=True, text=True)
        root = found.stdout.strip()
    else:
        return None
    bat = os.path.join(root, "VC", "Auxiliary", "Build", "vcvarsall.bat")
    clang = os.path.join(root, "VC", "Tools", "Llvm", "bin", "clang-cl.exe")
    return (bat, clang) if root and os.path.exists(bat) and os.path.exists(clang) else None


def build(out):
    """The harness built once: the command line that runs it (a case's name follows), or None when no compiler is at hand."""
    if shutil.which("em++") and shutil.which("node"):
        js = os.path.join(out, "spare_test.js")
        built = subprocess.run(["em++", "-std=c++17", "-O1", "-DOP1F_HOST", "-DOP1F_SPARE_R19_HOST", "-sALLOW_MEMORY_GROWTH=1",
                                "-I", MODULE, "-I", os.path.join(HOST, "spare")] + SOURCES + ["-o", js], capture_output=True, text=True)
        if built.returncode:
            raise AssertionError("the harness does not build: " + built.stdout + built.stderr)
        return ["node", js]
    found = visual_studio_clang()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\n"%s" -m32 /nologo /std:c++17 /EHsc /Od /DOP1F_HOST /DOP1F_SPARE_R19_HOST /I "%s" /I "%s" '
                '/Fe:spare_test.exe %s || exit /b 1\n' % (found[0], found[1], MODULE, os.path.join(HOST, "spare"), " ".join('"%s"' % s for s in SOURCES)))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return [os.path.join(out, "spare_test.exe")]


class SpareMemory(unittest.TestCase):
    def test_every_case_on_the_pc(self):
        with tempfile.TemporaryDirectory() as out:
            run = build(out)
            if run is None:
                self.skipTest("needs em++ and node, or Visual Studio's clang")
            names = subprocess.run(run + ["list"], capture_output=True, text=True, check=True).stdout.split()
            self.assertGreaterEqual(len(names), FEWEST_CASES, names)
            failed = []
            for name in names:
                done = subprocess.run(run + [name], capture_output=True, text=True, errors="replace")
                if done.returncode != 0 or ("case: %s ok" % name) not in done.stdout:
                    failed.append(done.stdout + done.stderr)
            self.assertEqual(failed, [], "\n".join(failed))


if __name__ == "__main__":
    unittest.main()
