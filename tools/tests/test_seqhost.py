"""The sequencers hosted by a sequencer (module/build_r6_seq.cpp) on the PC: tools/tests/host/seqhost_test.cpp,
the sequencer unit itself over tools/tests/host/mock_seq_r5.h and driven by seq_sim_r5.h, built with emscripten for a
32-bit target and run with node. Skipped where either tool is missing."""
import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HOST = os.path.join(ROOT, "tools", "tests", "host")


@unittest.skipUnless(shutil.which("em++") and shutil.which("node"), "needs em++ and node")
class SeqHost(unittest.TestCase):
    def test_a_sequencer_hosts_another(self):
        with tempfile.TemporaryDirectory() as out:
            js = os.path.join(out, "seqhost_test.js")
            subprocess.run(["em++", "-std=c++11", "-DOP1F_HOST", "-I", os.path.join(ROOT, "module"), "-I", HOST,
                            os.path.join(HOST, "seqhost_test.cpp"), "-o", js], check=True, capture_output=True)
            done = subprocess.run(["node", js], capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertIn("seqhost host test: ok", done.stdout)

    def test_names_and_mark_are_exported_and_documented(self):
        import json
        exported = json.load(open(os.path.join(ROOT, "packs", "base.json")))["exports"]
        names = ("op1f_seq_other", "op1f_guest_tick", "op1f_guest_key", "op1f_guest_run",
                 "op1f_guest_bends", "op1f_guest_show", "op1f_seqhost_1")
        doc = open(os.path.join(ROOT, "docs", "level-5.md"), encoding="utf-8").read()
        for name in names:
            self.assertIn(name, exported)
            self.assertIn(name, doc)


if __name__ == "__main__":
    unittest.main()
