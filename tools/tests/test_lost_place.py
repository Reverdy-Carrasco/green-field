"""Base 70, the lost-place box (module/build_b70_lost.cpp): tools/tests/host/lost_place_test.cpp built once for a 32-bit
target and run, every case in that one program. Built with emscripten and node where both are at hand, else with Visual
Studio's compiler for x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is. Also the tree's side: the
source listed, the box's frame work after the heap's, and the stages and memory units telling the unit at their lines.

  python -I -m unittest discover -s tools/tests -p "test_lost_place.py"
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
HARNESS = os.path.join(HOST, "lost_place_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
FEWEST_CASES = 16                                         # base 85: whether a pack has a part that can come back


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
        js = os.path.join(out, "lost_place_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /Fe:lost_place_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "lost_place_test.exe")], capture_output=True, text=True, errors="replace")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


class LostPlace(unittest.TestCase):
    def test_the_box_on_the_pc(self):
        with tempfile.TemporaryDirectory() as out:
            done = build_and_run(out)
        if done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("lost place host test: ok", done.stdout)
        self.assertGreaterEqual(len(re.findall(r"^case: ", done.stdout, re.M)), FEWEST_CASES, done.stdout)

    def test_the_base_takes_it_in(self):
        recipe = load("packs", "base.json")
        self.assertEqual(recipe["sources"].count("module/build_b70_lost.cpp"), 1)
        for name in ("op1f_lost_add", "op1f_lost_hold", "op1f_lost_cycles", "op1f_lost_back", "op1f_lost_frame", "op1f_heap_notice_end"):
            self.assertNotIn(name, recipe["exports"], name)       # names between the base's units, no pack's
        measure = load("module", "build_r2_measure.cpp")
        heap = measure.index("if (&op1f_heap_frame != 0) op1f_heap_frame(fb);")
        lost = measure.index("if (&op1f_lost_frame != 0) op1f_lost_frame(fb);")
        self.assertLess(heap, lost)
        self.assertIn('extern "C" void __attribute__((weak)) op1f_lost_frame(u16* fb) asm("op1f_lost_frame");', measure)

    def test_the_units_tell_it_at_their_lines(self):
        """Each line of a stage or a memory ask that loses its place is followed by the call that names its pack."""
        stages = load("module", "build_r5_stages.cpp")
        memory = load("module", "build_r5_memory.cpp")
        for text, line, why in (
                (stages, '"its name is not one the log can show");', "OP1F_LOST_FORM"),
                (stages, 'is left aside: its table is not in order (%u, %u)", name, card->name, a, b);', "OP1F_LOST_FORM"),
                (stages, '"its cost is not between 1 and 116000");', "OP1F_LOST_FORM"),
                (stages, '"it would be the seventeenth");', "OP1F_LOST_TOO_MANY"),
                (stages, '"its memory was refused");', "OP1F_LOST_ITS_MEMORY"),
                (stages, "s->off_cycles, s->cycles);", "OP1F_LOST_SLOW"),                      # one call over half a block
                (stages, "s->guard.tripped, s->guard.from);", "OP1F_LOST_BUDGET"),            # base 76: the guard's
                (memory, '"its name is not one the log can show");', "OP1F_LOST_FORM"),
                (memory, 'is left aside: its table is not in order (%u, %u)", name, card->name, a, b);', "OP1F_LOST_FORM"),
                (memory, '"it would be the sixty-fifth");', "OP1F_LOST_MEMORY")):
            after = text[text.index(line) + len(line):].lstrip()
            self.assertTrue(after.startswith("op1f_lost_add(") and why in after.split("\n", 1)[0], line)
        self.assertEqual(stages.count("OP1F_LOST_SLOW"), 2)                     # base 85: and kept for its go back
        self.assertIn("s->lost = OP1F_LOST_SLOW;", stages)
        # Base 76: nothing left aside for what the stages declare together, no declared cycles held; the guard's line
        # is the only one with the budget's reason, and says what the guard measured.
        self.assertEqual(stages.count("OP1F_LOST_BUDGET);"), 1)
        self.assertNotIn("174000", stages)
        self.assertNotIn("op1f_lost_hold(", stages)
        self.assertIn("the sound ran out of time and it grew or took the most, %u cycles a block in the blocks over, %u before", stages)
        self.assertIn("if (m->block == 0) op1f_lost_add(i, card->name, OP1F_LOST_MEMORY);", memory)
        self.assertIn("else op1f_lost_hold(i, card->name, 0, m->bytes);", memory)

    def test_the_parts_back_at_a_pick(self):
        """Base 76: an effect or a wave off for one call is too slow until a pick (OP1F_LOST_SLOW_PICK), and each part
        that comes back is told once (the box counts them); the engines keep OP1F_LOST_SLOW (base 85: back from PERFS,
        the reason kept for that go)."""
        for name, back in (("build_r6d_effects.cpp", "static void lost_back(Budget* b) {"), ("build_r11_lfos.cpp", "static void lost_backs() {")):
            text = load("module", name)
            self.assertEqual(text.count("u32 why = guard ? (u32)OP1F_LOST_BUDGET : (u32)OP1F_LOST_SLOW_PICK;"), 1, name)
            self.assertNotIn("OP1F_LOST_SLOW;", text, name)
            body = text[text.index(back):]
            body = body[:body.index("\n}\n")]
            self.assertEqual(body.count("op1f_lost_back("), 1, name)          # once for each part, with no look at the others
            self.assertNotIn("if (", body[body.index("b->lost = 0;"):], name)
            self.assertIn("the sound ran out of time and it grew or took the most", text, name)
        for name in ("build_r6d_engines.cpp", "build_b63_drum_voices.cpp"):
            text = load("module", name)
            self.assertIn("OP1F_LOST_BUDGET : (u32)OP1F_LOST_SLOW", text, name)     # base 85: told, or kept for its go back
            self.assertIn("the sound ran out of time and it grew or took the most", text, name)

    def test_the_parts_back_from_perfs(self):
        """Base 85: a stage and a wave switched off are given another go by PERFS's call: one the guard marked and not
        yet off is switched off first (masked), the guard's part re-armed, the flag the audio thread reads written last,
        the box told once with the reason kept at the off line, a line for each, the count answered."""
        stages = load("module", "build_r5_stages.cpp")
        body = stages[stages.index('extern "C" unsigned op1f_stages_back(unsigned slot) {'):]
        body = body[:body.index("\n}\n")]
        order = [body.index(s) for s in ("MASK_OFF(mask);", "s->guard.tripped != 0", "s->state = OFF;", "MASK_ON(mask);",
                                          "why = s->off_said ? s->lost : 0u;", "s->off_said = 0;", "s->calls_at[0] = s->calls_at[1] = 0;",
                                          "op1f_guard_rearm(&s->guard);",
                                          "BARRIER();", "s->state = RUNNING;", "op1f_lost_back(s->slot, why);", "op1f_log(3, LOG_FILE, 7,", "return back;")]
        self.assertEqual(order, sorted(order))
        self.assertEqual(body.count("op1f_lost_back("), 1)
        self.assertEqual(stages.count("s->lost = OP1F_LOST_BUDGET;"), 1)
        run = stages[stages.index("if (s->state != (u32)RUNNING) continue;"):]
        self.assertLess(run.index("continue;"), run.index("s->guard.tripped"))  # an OFF stage is passed by before its guard's part
        # the packs' effects a stage runs (op1f_rack_run) counted to their own packs: put to 0 before its call, off its
        # cycles after, before the one-call limit, its pack's total and the guard's part see them; weak, for a build without them
        order = [run.index(s) for s in ("if (inner != 0) *inner = 0;", "s->process(&block);", "u32 hosted = *inner;",
                                        "took = took > hosted ? took - hosted : 0u;", "account(s, took);", "USAGE_ADD(s->slot, took);",
                                        "op1f_guard_add(&s->guard, took);")]
        self.assertEqual(order, sorted(order))
        self.assertIn('extern "C" volatile u32 op1f_rack_inner OP1F_NAMED("op1f_rack_inner") __attribute__((weak));', stages)
        effects = load("module", "build_r6d_effects.cpp")
        rack_run = effects[effects.index('extern "C" int op1f_rack_run('):]
        rack_run = rack_run[:rack_run.index("\n}\n")]
        self.assertLess(rack_run.index("u32 took = run("), rack_run.index("if (usage_running == 0) op1f_rack_inner = op1f_rack_inner + took;"))
        lfos = load("module", "build_r11_lfos.cpp")
        body = lfos[lfos.index('extern "C" unsigned op1f_lfos_back(unsigned slot) {'):]
        body = body[:body.index("\n}\n")]
        order = [body.index(s) for s in ("MASK_OFF(mask);", "b->off || b->guard.tripped != 0", "if (off) budget_rearm(b);", "MASK_ON(mask);",
                                         "op1f_log(3, LOG_FILE, 9,", "return back;")]
        self.assertEqual(order, sorted(order))
        self.assertNotIn("op1f_lost_back(", body)                                # the frame's lost_backs tells the box
        rearm = lfos[lfos.index("static __attribute__((noinline)) void budget_rearm(Budget* b) {"):]
        rearm = rearm[:rearm.index("\n}\n")]
        self.assertLess(rearm.index("b->off_said = 0;"), rearm.index("b->off = 0;"))
        for text in (stages, lfos):
            self.assertIn('#include "build_b85_back.h"', text)


if __name__ == "__main__":
    unittest.main()
