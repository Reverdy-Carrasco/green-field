"""Base 75, the measuring unit (module/build_b75_usage.cpp): tools/tests/host/usage_test.cpp built once for a 32-bit
target and run, every case in that one program. Built with emscripten and node where both are at hand, else with Visual
Studio's compiler for x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is. Also the tree's side: the
source listed, its frame work after the lost-place box's, and each unit's one add where it already counts a call.

  python -I -m unittest discover -s tools/tests -p "test_b75_usage.py"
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
HARNESS = os.path.join(HOST, "usage_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
FEWEST_CASES = 55                                         # base 77: the events, FREE by the second heaviest, the review, a part stopped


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
        js = os.path.join(out, "usage_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /Fe:usage_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "usage_test.exe")], capture_output=True, text=True, errors="replace")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


class Usage(unittest.TestCase):
    def test_the_arithmetic_on_the_pc(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("usage host test: ok", done.stdout)
        self.assertGreaterEqual(len(re.findall(r"^case: ", done.stdout, re.M)), FEWEST_CASES, done.stdout)

    def test_the_base_takes_it_in(self):
        recipe = load("packs", "base.json")
        self.assertEqual(recipe["sources"].count("module/build_b75_usage.cpp"), 1)
        for name in ("op1f_usage_cycles", "op1f_usage_calls", "op1f_usage_screen", "op1f_usage_frame"):
            self.assertNotIn(name, recipe["exports"], name)       # names between the base's units, no pack's
        measure = load("module", "build_r2_measure.cpp")
        lost = measure.index("if (&op1f_lost_frame != 0) op1f_lost_frame(fb);")
        usage = measure.index("if (&op1f_usage_frame != 0) op1f_usage_frame();")
        self.assertLess(lost, usage)

    def test_parts_whatever_their_state(self):
        stages = load("module", "build_r5_stages.cpp")
        body = stages[stages.index("extern \"C\" u32 op1f_stages_usage(u32 slot) {"):]
        body = body[:body.index("\n}\n")]
        self.assertNotIn("RUNNING", body)                   # a stage switched off by the watchdog is still its pack's part

    def test_one_add_where_each_unit_counts(self):
        for source, add in (("build_r5_stages.cpp", "USAGE_ADD(s->slot, took);"), ("build_r6d_effects.cpp", "USAGE_ADD(e->slot, took);"),
                            ("build_r6d_engines.cpp", "USAGE_ADD(e->slot, took);"), ("build_b63_drum_voices.cpp", "USAGE_ADD(e->card, took);"),
                            ("build_r11_lfos.cpp", "USAGE_ADD(l->slot, took);"), ("build_r6d_cards.cpp", "USAGE_SCREEN_ADD(i, took > audio ? took - audio : 0u);"),
                            ("build_r6d_cards.cpp", "USAGE_CALLS_ADD(who - 1u, took);"), ("build_r6d_cards.cpp", "USAGE_CALLS_SUB(outer - 1u, took);"),
                            ("build_r6d_effects.cpp", "if (usage_running == (u32)slot + 1u) USAGE_SUB((u32)slot, took);")):
            text = load("module", source)
            self.assertEqual(text.count(add), 1, (source, add))

    def test_one_tick_count_per_sequencer_tick(self):                # (and per hosted guest tick: seqhost)
        text = load("module", "build_r6_seq.cpp")             # the sequencer's tick counts for the usage too
        self.assertEqual(text.count("++op1f_usage_seq[reg[n].slot];"), 2)   # seq_tick's, and a hosted guest's tick (guest_call)


    def test_base_77_free_for_packs_and_the_live_render_marked(self):
        recipe = load("packs", "base.json")
        for name in ("op1f_sound_free", "op1f_sound_free_1", "op1f_sound_effect_new", "op1f_sound_effect_new_1"):
            self.assertEqual(recipe["exports"].count(name), 1, name)
        for name in ("op1f_usage_stack", "op1f_usage_block", "op1f_usage_live", "op1f_usage_parts"):
            self.assertNotIn(name, recipe["exports"], name)       # the page's and the units', no pack's
        source = load("module", "build_b75_usage.cpp")
        self.assertIn('extern "C" const unsigned op1f_sound_free_1 OP1F_NAMED("op1f_sound_free_1");', source)
        self.assertIn("const unsigned op1f_sound_free_1 = 1;", source)
        extra = load("module", "build_b59_extra.cpp")
        body = extra[extra.index("static u32 live_timed("):]
        body = body[:body.index("\n}\n")]
        self.assertLess(body.index("USAGE_LIVE();"), body.index("live_render(r0, r1, r2)"))
        self.assertLess(body.index("live_render(r0, r1, r2)"), body.index("USAGE_BLOCK("))
        self.assertIn("| 77 |", load("docs", "base.md"))
        self.assertIn("`op1f_sound_free_1`", load("docs", "base.md"))
        self.assertIn("`op1f_sound_effect_new_1`", load("docs", "base.md"))      # base 88

    def test_base_77_each_kind_named_by_a_unit_of_the_base(self):
        # The kind of a part comes from its unit's own source name (__BASE_FILE__): a unit renamed would give kind 0.
        sources = load("packs", "base.json")["sources"]
        for header, start, least in (("build_b75_usage_add.h", "constexpr unsigned op1f_usage_kind(", 5),
                                     ("build_b70_lost.h", "constexpr unsigned op1f_lost_kind(", 6)):
            text = load("module", header)
            body = text[text.index(start):]
            body = body[:body.index("\n}\n")]
            names = re.findall(r'"(build_\w+)"', body)
            self.assertGreaterEqual(len(set(names)), least, (header, names))
            for name in names:
                self.assertEqual(sources.count("module/%s.cpp" % name), 1, (header, name))
                self.assertTrue(os.path.exists(os.path.join(MODULE, name + ".cpp")), (header, name))

    def test_what_packs_are_told_to_use_is_exported(self):
        # op1f_usage_of was declared OP1F_NAMED for packs but never in packs/base.json, so the usage pack's weak
        # import was 0 on every base. Every name the header gives packs must be declared there, defined, and exported once.
        exports = load("packs", "base.json")["exports"]
        header, source = load("module", "build_b75_usage.h"), load("module", "build_b75_usage.cpp")
        for name in ("op1f_usage_of", "op1f_usage_all", "op1f_usage_1", "op1f_sound_free", "op1f_sound_free_1"):
            self.assertEqual(exports.count(name), 1, name + " is not exported by packs/base.json")
            self.assertIn('OP1F_NAMED("%s")' % name, header + load("module", "build_r6e_card.h"), name)
            self.assertRegex(source, r"\b%s\b\s*(\(|=)" % name, name)
        self.assertIn("const unsigned op1f_usage_1 = 1;", source)
        self.assertIn("`op1f_usage_1`", load("docs", "base.md"))

if __name__ == "__main__":
    unittest.main()
