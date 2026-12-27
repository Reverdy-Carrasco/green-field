"""Base 55: sound files, the load side, on the PC (module/build_b55_sounds.cpp): the queue of op1f_sound_load (sixteen
held, 0 when full or while the disk mode is open, below 0 for a bad name, slot, kind, folder or a missing file), its
posts on the key thread, the order of the applies (the instrument not active first, the active one's playing slot
last; a slot the firmware's consumer applied that pass skipped), the voices put to rest as the list's pick does, the
recording's path of a job the base posted and stock's left for every other (for its load and for its copy into the slot's
own file), one log line a batch of loads, and the guard of the knob words' read. Base 58: names with one sub folder, a
kind's set saved from the slots file read once (base 79: one step a frame, an element a frame), a slot's recording given by rename
(base 79: its type scanned from the slots file's bytes read that frame), element [slot] of a set loaded with
its stock-named recording, and the take (a rename in place of the job's copy), with a cut between every two disk steps.
tools/tests/host/sound_files_test.cpp is built once for a 32-bit target and run once, every case inside, each a named
check this test holds. Built with emscripten and node where both are at hand, else with Visual Studio's compiler for
x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is."""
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
HARNESS = os.path.join(HOST, "sound_files_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")

CHECKS = [
    # the queue
    "queue: a request answers 1 and wakes the key loop",
    "queue: nothing posted before the key turn",
    "queue: sixteen held, the seventeenth answers 0",
    "queue: the sixteen posted at the key turn, each text freed once",
    "queue: room again once posted",
    "queue: a bad name refused below 0, thirty-four characters taken",
    "queue: a bad slot refused below 0",
    "queue: a bad kind refused below 0",
    "queue: a missing file refused below 0",
    "queue: a folder not the card's refused below 0",
    "queue: the disk mode open answers 0, nothing queued",
    "queue: none posted while the disk mode is open",
    "queue: posted oldest first, each to its kind's poster with the folder's path",
    "voices: put to rest after a synth post onto the slot the voices play, after no other post",
    "queue: nothing posted twice",
    # the applies
    "apply: a job of ours lists its slot, the firmware's flag set as before",
    "apply: a job not of ours lists nothing, the firmware's flag set as before",
    "apply: each listed slot applied in the firmware's bracket",
    "apply: nothing applied again at the next turn",
    "apply: the instrument not active first, the active one's playing slot last",
    "apply: the screen asked only when the active instrument's shown slot is applied",
    "apply: with the drum active, the synth first and the drum's playing slot last",
    "apply: the screen asked once, after the applies, when the shown slot was applied",
    "apply: a slot the firmware's consumer applied this pass is skipped",
    "apply: the screen left to the firmware when its consumer applied the shown slot",
    "apply: a slot whose flag the consumer lost applied by the base, the screen asked",
    "apply: a slot flagged twice before the turn applied once",
    "apply: its line said",
    "live: the drum's built slot applied while the synth plays: its clears and builds passed by, no drum end, the synth's voices put to rest",
    "live: another synth slot applied while the synth plays, nothing cleared or built over its built slot",
    "live: the built slot of the instrument that plays applied, cleared and built as the firmware's own apply does",
    "live: the synth's built slot and another drum slot applied while the drum plays, passed by; the drum's built slot built",
    "live: the synth's slot applied while the drum plays, none of the synth's steps on the held notes, nothing put to rest",
    "live: outside the base's applies (the firmware's own) every clear and build goes through",
    "settled: between two instruments nothing applied, the frame wakes the key loop",
    "settled: between two slots nothing applied",
    "settled: once the unit stands on one slot, applied; no wake asked for it after",
    # the recording's path
    "recording: a job of ours loads <name>.raw beside its file",
    "recording: the drum job's too",
    "recording: a path held inline read as one",
    "recording: stock's path for a job not of ours",
    "recording: stock's path for a drum job not of ours",
    "recording: stock's path for a job of ours not ending in .json",
    "recording: stock's path with no job",
    # the copy of the recording into the slot's own file
    "copy: a job the base posted copies from the recording it loaded, <name>.raw beside its file",
    "copy: the drum job's too",
    "copy: stock's source for every job the base did not post",
    "copy: a short path's source read as a pointer by its room",
    # the save
    "save: written, answers 1",
    "save: the json through the temporary file renamed over the pack's",
    "save: the recording copied whole through its temporary file",
    "keep: a recording the save wrote is not copied again with the flag",
    "frame: a second save that would copy a recording in the same frame answers 0, nothing written",
    "keep: another size copies again",
    "keep: the recording byte seen set at a frame forgets",
    "not now: the slot's recording byte set answers 0",
    "keep: a job the base posted remembers the file it copied from",
    "keep: any other job on the slot forgets",
    "refused: not from the pack's frame function",
    "refused: a bad name, slot, kind or folder",
    "not now: the disk mode open",
    "not now: the list job running",
    "not now: a load of that slot queued",
    "not now: a load of that slot posted and not applied",
    "save: a post never flagged holds the slot no longer than three seconds",
    "save: a stale recording removed when the slot has none",
    "not now: the slots file gave no sound, nothing written",
    "not now: the slots file's line said once",
    "save: the document taken before the recording is copied",
    "not now: a write of the slot's element running",
    "not now: a write of the slot's element waiting in the worker's ring",
    "save: a write of another slot's or kind's element holds nothing",
    "busy: the busy byte with a job running holds the save past three seconds",
    "busy: set three seconds with no job running taken as left over, said once",
    "busy: set again, held again",
    # the save and the list jobs (the fault of round 6)
    "not now: a synth list job of the slot running",
    "not now: a drum list job of the slot waiting in the worker's ring, found at the save",
    "not now: a list job of another slot or kind holds every save",
    "not now: a list job seen at the last frame and missed at the save",
    "not now: a slot clear of list jobs one frame only",
    "save: a slot clear of list jobs two frames in a row saved",
    "not now: another slot's list job seen at the last frame",
    "save: every slot clear two frames, saved",
    "fault of round 6: a save after the drum job's apply and before its recording answers 0, the pack's recording kept",
    "fault of round 6: saved two frames after the job's end, its recording copied whole",
    "fault of round 6: an older recording in the slot's file not copied while the job runs",
    # the save and the slot's type
    "type: a sampler whose recording file is missing refused, OP1F_NO_FILE, nothing written or removed",
    "type: a sampler whose recording file is empty refused, OP1F_NO_FILE",
    "type: the line of a recording missing said once",
    "type: a drum kit whose recording file is missing refused, OP1F_NO_FILE",
    "type: no type said: saved, the pack's recording kept",
    "type: a type with no recording removes a stale one",
    "type: a drum type with no recording removes a stale one",
    "type: a type with no recording copies none left in the slot's file, the pack's stale one removed",
    "type: no type said: a recording in the slot's file copied as before",
    "frame: a save with no recording to copy goes in the frame of a copy",
    # a sound file's own original_folder (module/build_b55_folder.h)
    "folder: a pack's file keeps its own at the synth list job's read and put",
    "folder: and at the drum list job's",
    "folder: a path not of a pack's folder left to the job",
    "folder: a file with none takes the job's",
    "folder: a member not a text left to the job",
    "folder: sixty-three characters kept, sixty-four left to the job",
    "folder: a read that failed left to the job",
    "folder: the synth's and the drum's kept apart",
    "folder: a put with no read of ours before it assigns nothing",
    # a post whose job never flagged
    "stopped: none given up while the worker runs a job",
    "stopped: the frame wakes the key loop once for a stall",
    "stopped: a post never flagged given up once nothing moved three seconds with the worker idle, said in the batch's line",
    "stopped: given up once",
    "stopped: a post given up holds no save",
    "stopped: a flag after the give-up applied, the count mended",
    "stopped: none given up before three seconds",
    # the guard of the knob words' read
    "guard: the read fills as before when the page up is the slot's engine's",
    "guard: the map asked once for each type with a page, never for one without",
    "guard: the vector handed back as it stands while the page up is another engine's",
    "guard: the map not asked again",
    "guard: the read fills again once the page up is the slot's engine's",
    "guard: the read fills as before under a screen that is no engine's page",
    "guard: the read fills as before under screen 0",
    "guard: the read fills as before for a type with no page or unknown",
    "guard: the read fills as before for a slot past the eighth",
    "guard: the read fills as before until it has made its vector",
    "guard: the draws it kept said once on the key thread's log",
    # the line
    "line: no line while a batch waits on its jobs",
    "line: one line a batch, its posts and applies with their slots, the firmware's apply counted",
    "line: the screen requests of a batch counted",
    "line: a batch whose jobs never ended said as it stands at the seventeenth post",
    "line: the next batch its own line",
    "line: the widest under 260 with the logger's prefix",
    "line: no more than forty-eight lines said a start",
    # base 58: names with a sub folder, sets, moved recordings
    "name: a sub folder taken, sixteen characters and a name of thirty-four, posted with its path",
    "name: two slashes, a slash at either end, . and .., a character not of a-z 0-9 _ - refused by every call",
    "name: a sub folder of seventeen or a name of thirty-five refused",
    "name: a save makes the sub folder, then writes into it",
    "set save: written, answers 1, the stock slots file read once",
    "set save: the file is the stock file's eight documents, each with the base's members",
    "set save: through the temporary file renamed over the pack's, the sub folder made",
    "set save: touches no recording",
    "set save: the drum's set from the drum's slots file",
    "set save: not now while the disk mode is open, a list job runs, a write of the kind's element runs, a load of the kind waits",
    "set save: refused: not from the pack's frame function, a bad kind, a folder not the card's",
    "set save: the slots file gave no set: not now, nothing written",
    "set save, base 79: one step a frame (the file's bytes, each element, the write, the rename), 0 until the file landed, a second call in a frame moves nothing",
    "set save, base 79: the list's elements found by a scan that respects texts, escapes and their own brackets",
    "set save, base 79: an element that does not parse, a file that is no list or a list not closed: not now, nothing written, said once",
    "set save, base 79: a slot's type changed between two frames with no hold seen: the next frame's give finds the new type (after a give, after a set save), the file stays",
    "give, base 79: the slot's type by a scan of the slots file's bytes (texts, escapes, nesting, the element's own member), read once a frame, no parse; no list: not now",
    "set save, base 79: a hold at any step drops the work (its list and text freed, its temporary file removed), the save begins again from the read",
    "set save, base 79: a drop while the disk mode is open leaves the temporary file (no file work), removed at the first frame outside the disk mode",
    "set save, base 79: a slot's type changed between two steps with no hold seen: the last step drops the work (nothing renamed, the set file as it was) and the save begins anew",
    "set save, base 79: another save answers 0 while one is under way, one with no call at the last frame dropped and the new one begun",
    "set save, base 79: a sound's save between two steps leaves the set's temporary file alone",
    "set save, base 79: a rename not made answers OP1F_FAILED, the temporary file removed, the next call begins anew",
    "give: a rename that does not replace: the pack's older file removed, then the rename; a cut between leaves the recording in one file",
    "give: the slot's recording moved byte for byte, the slot's file gone, the pack's older one replaced, answers 1",
    "give: a cut between each two steps leaves the recording in one file",
    "give: the drum's too",
    "give: OP1F_NO_FILE for a slot with no recording file, an empty one or a type with none; nothing touched",
    "give: a slot whose type is not said gives the file it has",
    "give: the slots file read once a frame a kind for the types",
    "give: not now as the save (its recording not yet in its file, the disk mode, a list job, a load of the slot), refused outside the frame",
    "set load: queued and posted as op1f_sound_load, a bad flag refused",
    "set load: element [slot] of the set taken at the job's read",
    "set load: the stock-named recording beside the set, synth_N.raw and drum_N.raw",
    "set load: a read that is not a set unbinds the job before: <name>.raw as op1f_sound_load",
    "set load: a set with no element for the slot: a null document, the read answers failed",
    "set load: no job running, a job of another path or kind: not taken, the read answers failed",
    "set load: a list read for a job not of a pack's folder left as it is",
    "take: the pack's file renamed onto the slot's own, no copy, gone from the pack's folder",
    "take: a cut between each two steps leaves the recording in one file",
    "take: said in one line once no list job runs",
    "take: the same over the slot's old file",
    "take: a rename that does not replace: the slot's old file removed, then the rename",
    "take: without the flag the recording copied, the pack's file stays",
    "take: a stopped job copies as before, the pack's file stays",
    "take: a rename not made leaves the job's copy, the pack's file stays",
    "take: answers 0 while a load of the slot waits, runs or was seen at the last frame; another slot or no flag queued",
    "take after a cut: the slot's own moved beside the set at the call, the job's removal finds none, loaded from beside, renamed back: its bytes kept",
    "take after a cut: a cut between each two steps leaves the recording in one file",
    "take after a cut: said as moved beside the set first",
    "take, neither file: queued, nothing renamed or removed at the call, the load from beside the set (no file), said as in neither",
    "take after a cut: a type with no recording not moved; not from the frame function OP1F_NOT_NOW; a move not made OP1F_FAILED, said, nothing queued",
    "take, no move wanted: queued from the input function with no slot file; the slot's file there: OP1F_NOT_NOW from the input function and 0 for a second in the frame, nothing read for them; not moved when the set's sound has no recording",
    "take, one move a frame: the second answers 0 with its file in place, moved at the next frame",
    "take, disk mode open: 0, no size asked, nothing read, renamed or queued",
    "take: the set's recording gone by the copy place: nothing copied or renamed, counted in neither",
    "take: the queue's own look, in its mask, queues one take a slot",
    "busy: 1 from a take's call through its post, its job and its apply (told loaded) until the rename, 0 once the job is gone and two frames saw nothing move",
    "busy: the same when the take falls back to the job's copy",
    "busy: a bad kind or slot refused below 0",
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
        js = os.path.join(out, "sound_files.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", module, "-I", HOST, harness, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /DOP1F_HOST /I "%s" /I "%s" /Fe:sound_files.exe "%s" || exit /b 1\n'
                % (found, module, HOST, harness))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "sound_files.exe")], capture_output=True, text=True, errors="replace")


class SoundFilesTheLoadSide(unittest.TestCase):
    done = None

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as out:
            cls.done = build_and_run(out)

    def setUp(self):
        if self.done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")

    def test_every_named_check_of_the_queue_the_applies_the_recording_and_the_guard_holds(self):
        text = self.done.stdout + self.done.stderr
        found = {name: status for status, name in re.findall(r"^check (ok|FAIL): (.+?)\r?$", self.done.stdout, re.M)}
        self.assertEqual(sorted(found), sorted(CHECKS), "the harness's checks are the ones this test holds")
        self.assertEqual([name for name in CHECKS if found[name] != "ok"], [], text)
        self.assertEqual(self.done.returncode, 0, text)
        self.assertIn("sound files host test: ok", self.done.stdout)


class SoundFilesTheCopyIntoTheSlotsFile(unittest.TestCase):
    """The two places where a job copies the recording into the slot's own file go to stubs that ask the same
    functions as the recording's load, with the job and the copy's own source, and end in the job's own copy."""

    PLACES = {"0x8d4ecdce": ("op1f_sounds_copy_synth_at", "op1f_sounds_copy_synth"),
              "0x8d4ec42c": ("op1f_sounds_copy_drum_at", "op1f_sounds_copy_drum")}

    def test_both_profiles_hold_both_places_and_their_stubs_ask_ours_then_jump_to_the_copy(self):
        for name in ("op1f-1.7.3.json", "op1f-1.7.3-n2.json"):
            with open(os.path.join(ROOT, "profiles", name), encoding="utf-8") as f:
                profile = json.load(f)
            patches = {p["address"]: p for p in profile["patches"]}
            entries = {e["address"]: e for t in profile["tables"] if t["part"] == "base" for e in t["entries"]}
            for place, (stub, _) in self.PLACES.items():
                self.assertEqual((patches[place]["length"], patches[place]["group"]), (8, "base"), name + " " + place)
                self.assertEqual((entries[place]["form"], entries[place]["target"]), ("call", stub), name + " " + place)
        with open(os.path.join(MODULE, "build_b55_sounds.s"), encoding="ascii") as f:
            source = f.read()
        for stub, asks in self.PLACES.values():
            body = re.search(r"^%s:\n(.*?)^\.size" % stub, source, re.M | re.S)
            self.assertIsNotNone(body, stub)
            code = [line.split("/*")[0].strip() for line in body.group(1).splitlines() if line.split("/*")[0].strip()]
            self.assertIn("CALL %s;" % asks, code, stub)
            self.assertEqual(code[-3:], ["P1.H = 0x8d4e;", "P1.L = 0xa984;", "JUMP (P1);"], stub)
            self.assertEqual(code[code.index("CALL %s;" % asks) - 1], "R0 = P5;", stub)
            # base 58: the destination handed as the third argument; an answer 0 (a take) returns with no copy
            self.assertEqual(code[code.index("CALL %s;" % asks) - 2], "R2 = R0;", stub)
            after = code[code.index("CALL %s;" % asks):]
            self.assertIn("CC = R1 == 0;", after, stub)
            self.assertEqual(after[after.index("CC = R1 == 0;") + 2], "RTS;", stub)
            self.assertTrue(after[after.index("CC = R1 == 0;") + 1].startswith("IF !CC JUMP"), stub)


class SoundFilesTheKeyLoopsOrder(unittest.TestCase):
    """The key loop's stub: while the byte the loop tests next (0x0802bdec) is set, the loop's own call 0x8f0091d8 is
    made before ours, which calls the consumer, as the loop orders them; then the stub redoes the load it replaced."""

    def test_the_stub_calls_the_loops_own_call_first_when_the_byte_is_set_and_redoes_its_load(self):
        with open(os.path.join(MODULE, "build_b55_sounds.s"), encoding="ascii") as f:
            source = f.read()
        body = re.search(r"^op1f_sounds_key_stub:\n(.*?)^\.size", source, re.M | re.S)
        self.assertIsNotNone(body)
        code = [line.split("/*")[0].strip() for line in body.group(1).splitlines() if line.split("/*")[0].strip()]
        self.assertEqual(code[:9], ["[--SP] = RETS;", "SP += -12;", "P1.H = 0x0802;", "P1.L = 0xbdec;", "R0 = B[P1] (Z);", "CC = R0 == 0;",
                                    "IF CC JUMP .Lkey_turn;", "P1.H = 0x8f00;", "P1.L = 0x91d8;"])
        self.assertLess(code.index("CALL (P1);"), code.index("CALL op1f_sounds_key_turn;"))
        self.assertEqual(code[-5:], ["SP += 12;", "RETS = [SP++];", "P1.H = 0x0802;", "P1.L = 0xbdec;", "RTS;"])


class SoundFilesTheFolderInTheKeepsUnit(unittest.TestCase):
    """The keeps unit takes the original_folder's decision in from module/build_b55_folder.h (the harness checks it):
    each list job's read takes the file's own after the plain reader, and its put assigns it back before the
    firmware's put."""

    def body(self, source, name):
        found = re.search(r"^extern \"C\" [^\n;]*\b%s\([^\n;]*\) \{\n(.*?)^\}" % name, source, re.M | re.S) or \
            re.search(r"^static [^\n;]*\b%s\([^\n;]*\) \{\n(.*?)^\}" % name, source, re.M | re.S)
        self.assertIsNotNone(found, name)
        return found.group(1)

    def test_the_reads_take_and_the_puts_assign_before_the_firmwares_put(self):
        with open(os.path.join(MODULE, "build_r6b_keeps.cpp"), encoding="utf-8") as f:
            source = f.read()
        self.assertIn('#include "build_b55_folder.h"', source)
        self.assertNotIn("static char list_folder", source, "the decision lives in the header alone")
        for name, host in (("op1f_keeps_read_list_synth", 0), ("op1f_keeps_read_list_drum", 1)):
            code = self.body(source, name)
            self.assertLess(code.index("STOCK_JSON_READ_FILE(path, json)"), code.index("list_folder_take(%d, path, ok, json)" % host), name)
            # base 58: a set's element taken right after the read, before the members and the folder are taken
            self.assertLess(code.index("STOCK_JSON_READ_FILE(path, json)"), code.index("ok = list_set_take(%d, path, ok, json)" % host), name)
            self.assertLess(code.index("ok = list_set_take(%d, path, ok, json)" % host), code.index("waiting_take("), name)
        code = self.body(source, "list_put")
        self.assertLess(code.index("list_folder_put(host, json)"), code.index("(host ? STOCK_DRUM_PUT : STOCK_SYNTH_PUT)(record, slot, json, flag)"))
        for name, host in (("op1f_keeps_put_synth", 0), ("op1f_keeps_put_drum", 1)):
            self.assertIn("list_put(%d, record, slot, json, flag)" % host, self.body(source, name), name)


if __name__ == "__main__":
    unittest.main()
