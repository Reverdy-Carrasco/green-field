"""Base 78, a drum engine's own rides and the list's stop on dbox (module/build_r21_drum.cpp):
tools/tests/host/drum_rides_test.cpp built once for a 32-bit target and run (emscripten and node; skipped where they are
not at hand), and the tree's side: the names exported, op1f_riding's hand-off, the header's declarations."""
import json
import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MODULE = os.path.join(ROOT, "module")
HARNESS = os.path.join(ROOT, "tools", "tests", "host", "drum_rides_test.cpp")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


class DrumRides(unittest.TestCase):
    def test_the_rides_on_the_pc(self):
        if not (shutil.which("em++") and shutil.which("node")):
            self.skipTest("needs em++ and node")
        with tempfile.TemporaryDirectory() as out:
            js = os.path.join(out, "drum_rides_test.js")
            subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, HARNESS, "-o", js], check=True, capture_output=True)
            done = subprocess.run(["node", js], capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("all drum rides cases passed", done.stdout)

    def test_the_base_offers_it(self):
        exports = load("packs", "base.json")["exports"]
        for name in ("op1f_drum_engine_pick", "op1f_drum_rides_1", "op1f_riding"):
            self.assertIn(name, exports)
        self.assertNotIn("op1f_drum_riding", exports)                       # between the base's units only
        header = load("module", "build_r6e_card.h")
        self.assertIn('extern "C" int op1f_drum_engine_pick(const Op1fCard* card, unsigned ask, unsigned slot) OP1F_NAMED("op1f_drum_engine_pick");', header)
        self.assertIn('extern "C" const unsigned op1f_drum_rides_1 OP1F_NAMED("op1f_drum_rides_1");', header)
        effects = load("module", "build_r6d_effects.cpp")
        self.assertIn('extern "C" unsigned op1f_drum_riding(unsigned card_slot, unsigned ask) OP1F_NAMED("op1f_drum_riding") __attribute__((weak));', effects)
        self.assertIn("op1f_drum_riding((u32)slot, ask)", effects)


if __name__ == "__main__":
    unittest.main()
