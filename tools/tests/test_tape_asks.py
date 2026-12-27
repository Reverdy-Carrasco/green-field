"""Tapes asked for by a pack (module/build_b83_tape_asks.cpp), on the PC: tools/tests/host/tape_asks_test.cpp built once
for a 32-bit target and run once, every case inside, each a named check this test holds: every refusal, one ask at a
time and none beside a capture or a write, a load run while the display thread stands still and told behind the packs'
`changed`, the display thread let go in every case, the members that follow, a new tape and no room, a delete and a
label, an ask ended while it waits and while it runs, the places hidden by two packs, the word that a tape stands beside
another, the list's row, the count of the input's events, the undo steps kept over a switch and put back only on the tape
they are of, the room and the parts they are kept with; the tape left with its place and settings whatever the background
worker does, the rows of the list on the screen made anew. Built with emscripten and node where both are at hand, else with Visual Studio's compiler for
x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is. Also the tree's side: the names exported and no
inner one, the sources listed, the header's block, the three places in both profiles, where the base's other units call it.

  python -I -m unittest discover -s tools/tests -p "test_tape_asks.py"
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
HARNESS = os.path.join(HOST, "tape_asks_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
NAMES = ("op1f_tape_ask", "op1f_tape_ask_state", "op1f_tape_ask_end", "op1f_tape_hide", "op1f_tape_hidden", "op1f_tape_aside_say",
         "op1f_tape_aside", "op1f_tape_list", "op1f_input_events", "op1f_tape_undo_room", "op1f_tape_undo_part", "op1f_tape_asks_1")
INNER = ("op1f_tape_asks_turn", "op1f_tape_asks_hold", "op1f_tape_asks_frame", "op1f_tape_ask_loading", "op1f_tape_ask_busy",
         "op1f_tape_aside_clear", "op1f_tape_row", "op1f_tape_next", "op1f_tape_next_stub", "op1f_tape_saver", "op1f_tape_saver_room",
         "op1f_tape_fades_back")
PLACES = {"0x8c0d7246": "op1f_tape_row", "0x8c0d865c": "op1f_tape_next_stub"}

CHECKS = [
    "ask: the record, the card and the moment looked at: each refusal with one line, nothing taken",
    "ask: a label is 1 to 15 printable signs and never the unit's word for no tape",
    "ask: refused while the tape records or winds, the disk mode is open or no tape is loaded; a playing tape is no refusal",
    "ask: a load and a delete of the loaded tape refused, its label taken",
    "ask: one at a time on the unit: a second, the card's own or another's, answers BUSY until the first is told",
    "ask: BUSY while a capture or a write waits or runs",
    "ask: a ninth card's refused while eight keep a state, taken once one has ended its own",
    "load: run once, only while the display thread stands still, and DONE only behind the packs' changed",
    "load: the edits waited for, a playing tape stopped, its work written out, then the load",
    "load: the saver at work waited for with the frames running, the display thread held only then",
    "left: a load and a new tape leave the place, the loop and the settings as they were, at rest and playing, the worker asked before or not, in one frame",
    "left: the worker's turn while the tape changes writes nothing, and is asked for again behind it",
    "left: behind a switch that did not come to its end the worker writes again, what it missed too",
    "load: the audio of a recording just stopped waited for with the frames running, then the document's lock had once",
    "load: settings, edits or work that do not end, audio not saved, a recording begun: UNIT_BUSY, nothing loaded",
    "load: the key thread away: the ask taken back after half a second, UNIT_BUSY, and nothing runs later",
    "load: one that does not end: the screen goes on after twenty seconds, is not held again, and the end is told when it comes",
    "load: a place with no tape or past the index, the disk mode opened meanwhile: GONE; the tape loaded meanwhile: UNIT_BUSY",
    "load: the unit opens no tape: FAILED",
    "follow: the six members as in use on the tape left, in the loaded tape's document before the unit reads it there, and kept",
    "follow: everything else is the tape's own",
    "follow: a member missing, or no number, left as the tape has it; a document that is none carries nothing",
    "follow: without the flag the tape loaded keeps its own",
    "follow: every value copied is given back, also when the load never reaches its settings, and no later load takes one",
    "a full disk: under 2 MiB free a load and a new tape are DISK_FULL, one line each, nothing written or stopped; at 2 MiB they run",
    "a full disk: a free space that cannot be read is DISK_FULL too, a delete and a label run all the same",
    "a full disk: the space read with the frames running, at the last look before the hold; not read by then: UNIT_BUSY, nothing touched",
    "new: the first free place, in the list's own order, of the loaded tape's type, the tempo in use kept",
    "new: DONE with the place made",
    "new: no free place: NO_ROOM, nothing changed and the tape plays on",
    "delete: at the key thread's next turn, the screen never held, the tape plays on; an empty place GONE, a label that stays FAILED",
    "delete: the tape loaded meanwhile is not deleted: UNIT_BUSY",
    "label: the place's label set from the base's own copy of the record; an empty place GONE",
    "end: a waiting ask withdrawn, nothing runs; another card's end changes nothing",
    "end: an ask ended while it runs goes to its end, WAITING until then, then NONE",
    "end: a state read and ended is NONE",
    "hide: every card's places together, a card's next word in place of its last",
    "hide: a bit above 7, or not from the card's frame function: 0 and the word before holds",
    "row: a hidden place's left out of the list, the loaded tape's never; with nothing hidden the unit's own answer",
    "next: the unit's order without the hidden places and the one deleted; with nothing hidden the unit's own pick",
    "next: only hidden tapes left: the unit's own pick",
    "aside: a card's word, ended by every load before the packs are told",
    "aside: said in the pack's changed it stays until the next load",
    "aside: a card takes its own word back while the tape stays loaded, never another's",
    "undo: two tapes' steps kept over ten flips, every record, chunk and word as it was left, with and without another pack's part",
    "undo: edits, steps back and forward behind the flips come out as in a run that never left",
    "undo: eight records, the live one the first or the last",
    "undo: a tape with no step back or forward keeps nothing and gets nothing",
    "undo: dropped at a load without the flag (the list, a pack, a new tape), at one that fails, at its place's delete, with its room",
    "undo: kept over a new tape with the flag, another pack's ask with it, and the delete of another place",
    "undo: a tape changed behind the base's back (map, clip, chunk, a part's byte, a step) gets no history; what the files do not hold is no change",
    "undo room: a history one word too long is not kept, with a line; one that just fits is",
    "undo room: the oldest history goes for a new one, never that of the tape being loaded",
    "undo room: refused with no buffer, from elsewhere, for a fifth pack and while an ask runs; the same one said again holds",
    "undo room: without one the switch is made and nothing is kept, with a line",
    "undo: a state the base does not know is not kept",
    "undo: an edit of the unit's found under the lock: UNIT_BUSY, the tape loaded still and its steps there",
    "undo part: chunks of another pack's beside a step and no part that says so: nothing is kept",
    "undo part: every chunk held looked for in the map and in the parts' tables, one by one: one left over and nothing is kept, the live table untouched",
    "undo part: two packs' bytes taken and put back record by record, under the lock, and compared",
    "undo part: joined late, changed or taken back: what was held before is not put back, what comes after is",
    "undo part: a record that is no good, a fifth pack's or one from elsewhere refused, each with a line",
    "blocks: the four a load leaves behind given back once, on the background worker, behind the base's own loads only",
    "blocks: sixteen loads' wait at most, given back only at the worker's own rank; more stay taken, with a line",
    "list: the highlighted row's place, a row another pack added, none past the last or with no row",
    "list: 0 in another mode, on another screen, or while the mode's object is another's",
    "list: 2 while a name is typed, 3 while a delete is asked, 1 for its rows",
    "list: a delete and a name make the rows anew, the highlight on its tape, or on a row that is there",
    "list: a change of the hidden places and a load too; a pack's own rows behind them, the highlight held there as well",
    "list: a name or a delete begun there is given up when its tape is gone, and only then",
    "list: none left of the type shown: no row; in another mode nothing is made",
    "events: a down and a turn the first pack takes are counted, before its function is called",
    "events: one the unit gets and one the base's page takes are counted, a key's up is not",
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


def build_and_run(out):
    """The harness built and run once, with the cards unit's input functions as they are: its output, or None when no
    compiler is at hand."""
    cards = load("module", "build_r6d_cards.cpp")
    with open(os.path.join(out, "cards_input.inc"), "w", encoding="utf-8") as f:
        f.write(between(cards, 'extern "C" int op1f_input_down(const u32* record, int shifted) OP1F_NAMED', "\n// -----"))
    if shutil.which("em++") and shutil.which("node"):
        js = os.path.join(out, "tape_asks_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, "-I", HOST, "-I", out, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:                   # /RTCs: a byte left unset shows on every build
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /RTCs /DOP1F_HOST /I "%s" /I "%s" /I . /Fe:tape_asks_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HOST, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "tape_asks_test.exe")], capture_output=True, text=True, errors="replace")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


def between(text, start, end):
    """The text from the line `start` begins to the next `end` (or the end of the text)."""
    at = text.index(start)
    stop = text.find(end, at + len(start))
    return text[at:] if stop < 0 else text[at:stop]


class TapesAskedFor(unittest.TestCase):
    done = None

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as out:
            cls.done = build_and_run(out)

    def test_every_named_check_holds(self):
        if self.done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        text = self.done.stdout + self.done.stderr
        found = {name: status for status, name in re.findall(r"^check (ok|FAIL): (.+?)\r?$", self.done.stdout, re.M)}
        self.assertEqual(sorted(found), sorted(CHECKS), "the harness's checks are the ones this test holds")
        self.assertEqual([name for name in CHECKS if found[name] != "ok"], [], text)
        self.assertEqual(self.done.returncode, 0, text)
        self.assertIn("tape asks host test: ok", self.done.stdout)

    def test_the_base_exports_the_part_and_nothing_inner(self):
        recipe = load("packs", "base.json")
        for name in NAMES:
            self.assertEqual(recipe["exports"].count(name), 1, name)
        for name in INNER:
            self.assertNotIn(name, recipe["exports"])
        for source in ("module/build_b83_tape_asks.cpp", "module/build_b83_tape_asks.s"):
            self.assertEqual(recipe["sources"].count(source), 1, source)
        unit = load("module", "build_b83_tape_asks.cpp")
        self.assertIn('static const char ASKS_LOG[] = "../src/main/op1f_tape_asks.cpp";', unit)
        self.assertIn("const unsigned op1f_tape_asks_1 = 1;", unit)

    def test_the_header_block(self):
        text = between(load("module", "build_r6e_card.h"), "// Base 84: tapes asked for by a pack", "\n// Base ")   # to the next part, or the end
        self.assertEqual(sorted(set(re.findall(r'OP1F_NAMED\("(\w+)"\)', text))), sorted(NAMES))
        self.assertIn('extern "C" const unsigned op1f_tape_asks_1 OP1F_NAMED("op1f_tape_asks_1");', text)      # strong: a pack adds the weak
        self.assertIn("enum { OP1F_TAPE_LOAD = 1, OP1F_TAPE_NEW = 2, OP1F_TAPE_DELETE = 3, OP1F_TAPE_LABEL = 4 };", text)
        self.assertIn("enum { OP1F_TAPE_FOLLOW = 1 };", text)
        self.assertIn("enum { OP1F_TAPE_KEEP_UNDO = 2 };", text)
        self.assertIn("enum { OP1F_TAPE_UNDO_CHUNKS = 1 };", text)
        self.assertIn('extern "C" int op1f_tape_undo_room(const Op1fCard* card, void* buffer, unsigned bytes) OP1F_NAMED("op1f_tape_undo_room");', text)
        self.assertIn('extern "C" int op1f_tape_undo_part(const Op1fCard* card, const Op1fTapeUndoPart* part) OP1F_NAMED("op1f_tape_undo_part");', text)
        self.assertIn('extern "C" int op1f_tape_ask(const Op1fCard* card, const Op1fTapeAsk* ask) OP1F_NAMED("op1f_tape_ask");', text)
        self.assertIn('extern "C" int op1f_tape_hide(const Op1fCard* card, unsigned places) OP1F_NAMED("op1f_tape_hide");', text)
        self.assertIn('extern "C" int op1f_tape_list(unsigned* place) OP1F_NAMED("op1f_tape_list");', text)
        self.assertIn('extern "C" void op1f_tape_aside_say(const Op1fCard* card, int aside) OP1F_NAMED("op1f_tape_aside_say");', text)
        for name, value in (("NONE", "0"), ("WAITING", "1"), ("DONE", "2"), ("UNIT_BUSY", "-1"), ("NO_ROOM", "-2"), ("GONE", "-3"), ("FAILED", "-4"), ("DISK_FULL", "-5"), ("REFUSED", "1"), ("BUSY", "2")):
            self.assertRegex(text, r"\bOP1F_TAPE_ASK_%s = %s\b" % (name, value))

    def test_the_three_places_in_both_profiles(self):
        for file in ("op1f-1.7.3.json", "op1f-1.7.3-n2.json"):
            profile = load("profiles", file)
            patches = {p["address"]: p for p in profile["patches"]}
            table = {e["address"]: e for t in profile["tables"] for e in t["entries"]}
            for address, target in PLACES.items():
                self.assertEqual((patches[address]["length"], patches[address]["group"]), (8, "base"), file)
                self.assertEqual((table[address]["form"], table[address]["target"]), ("call", target), file)
                self.assertNotIn("room", table[address])
            self.assertEqual((patches["0x8c0c1b1c"]["length"], patches["0x8c0c1b1c"]["group"]), (8, "base"), file)
            saver = table["0x8c0c1b1c"]                                              # an entry: the eight bytes are run from the room
            self.assertEqual((saver["form"], saver["target"], saver["room"], saver["copies"]), ("jump", "op1f_tape_saver", "op1f_tape_saver_room", 8), file)

    def test_where_the_base_calls_the_part(self):
        """The turn behind the write's in the key loop; the display thread's stand right before the values unit's frame, the
        outcome right behind it; the load's own hook before the firmware's function, with its arguments put back."""
        key = between(load("module", "build_b55_sounds.cpp"), 'extern "C" void op1f_sounds_key_turn', "\n}\n")
        self.assertLess(key.index("op1f_tape_write_turn();"), key.index("op1f_tape_asks_turn();"))
        cards = between(load("module", "build_r6d_cards.cpp"), "op1f_stages_frame();\n    if (&op1f_tape_asks_hold", "op1f_options_frame();")
        self.assertLess(cards.index("op1f_tape_asks_hold();"), cards.index("op1f_keeps_frame();"))
        self.assertLess(cards.index("op1f_keeps_frame();"), cards.index("op1f_tape_asks_frame();"))
        told = between(load("module", "build_r6b_keeps.cpp"), 'extern "C" void op1f_keeps_frame() {', "\n}\n")
        self.assertLess(told.index("op1f_tape_aside_clear();"), told.index("tell_cards("))
        for read in ("op1f_keeps_read_preset", "op1f_keeps_read_sampler", "op1f_keeps_read_drum", "op1f_keeps_read_list_synth", "op1f_keeps_read_list_drum"):      # the background worker's jobs
            body = between(load("module", "build_r6b_keeps.cpp"), 'OP1F_NAMED("%s");' % read, "\n}\n")
            self.assertLess(body.index("tape_blocks_back();"), body.index("int ok = "), read)
        stub = between(load("module", "build_r4_keeps.s"), "\nop1f_keeps_tape_load:", "\nop1f_keeps_tape_load_after:")
        code = [re.sub(r"\s*/\*.*", "", line).strip() for line in stub.strip().splitlines()[1:11]]
        self.assertEqual(code, ["[--SP] = RETS;", "[--SP] = R0;", "[--SP] = R1;", "R0 = R1;", "SP += -12;", "CALL op1f_tape_ask_loading;",
                                "SP += 12;", "R1 = [SP++];", "R0 = [SP++];", "RETS = [SP++];"])
        for file in ("build_b71_tape_capture.cpp", "build_b72_tape_write.cpp"):
            self.assertEqual(load("module", file).count("} else if (op1f_tape_ask_busy()) {"), 1, file)


if __name__ == "__main__":
    unittest.main()
