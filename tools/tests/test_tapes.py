"""Base 79: the tapes on the unit (module/build_b79_tapes.cpp) and sub folders (module/build_r2_folders.cpp), on the PC:
tools/tests/host/tapes_test.cpp built once for a 32-bit target and run once, every case inside, each a named check this
test holds: a deleted tape's leftover members never read, the loaded tape's held value answered over its stale file, a
key not the card's refused, the refusals while not now, a load during a call, the index and a tape's file not read;
names with one sub folder taken and refused, a write that makes its sub folder, the sub folders and a sub folder's
files listed, a sub folder removed only when it holds nothing. Built with emscripten and node where both are at hand,
else with Visual Studio's compiler for x86 (found by vswhere, or OP1F_VCVARSALL); skipped where neither is. Also the
tree's side: the names exported and no inner one, the source listed, the header's block, the keeps unit's three names.

  python -I -m unittest discover -s tools/tests -p "test_tapes.py"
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
HARNESS = os.path.join(HOST, "tapes_test.cpp")
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
NAMES = ("op1f_tape_place", "op1f_tapes_1", "op1f_folders", "op1f_list_in", "op1f_remove_folder", "op1f_sub_folders_1")
INNER = ("op1f_keeps_tape_key", "op1f_keeps_tape_untold", "op1f_keeps_tape_held", "op1f_keeps_value_text")

CHECKS = [
    "the pack's folder settled and made",
    # the tapes
    "tapes: a place that holds a tape answers its file's member, its label and places",
    "tapes: one index read and at most one tape's file a call",
    "tapes: a deleted tape's leftover members never read: answers 0, its file not asked for",
    "tapes: a deleted tape's leftover members never read, another place",
    "tapes: the loaded tape's held value answered over its stale file, its file not read",
    "tapes: the loaded tape with no held value answers 0, never its file's",
    "tapes: key 0 reads no tape's file and answers 0, the places told",
    "tapes: a key not the card's refused before anything is read",
    "tapes: a place past the last: OP1F_BAD_VALUE with places set, no tape's file read",
    "tapes: not the frame function, the disk mode, no tape open, a load untold, no card: OP1F_NOT_NOW, nothing read",
    "tapes: a tape load during the call: OP1F_NOT_NOW",
    "tapes: the word moved before the load's hook: OP1F_NOT_NOW; after the hook, the held value",
    "tapes: the word seen at -1: the held place forgotten; a tape opened at the same place: OP1F_NOT_NOW until its hook",
    "tapes: room too small: OP1F_TOO_LARGE, nothing written",
    "tapes: a member missing from a tape's file answers 0",
    "tapes: a label cut to fifteen characters with its end",
    "tapes: an index as a unit writes it: every labelled place holds a tape, its label, its file's member (the loaded one held)",
    "tapes: a place labelled (empty) whose old file holds the member: there 0, no value, its file not asked for",
    "tapes: loaded from the word alone: a labelled place not active answers there 1, loaded as the word says",
    "tapes: an entry with no label: OP1F_FAILED, a line once; the other entries as before",
    "tapes: the index missing, not JSON or not a list of places: OP1F_FAILED, a line once",
    "tapes: a tape's file missing, not JSON or not an object: OP1F_FAILED, a line once",
    "tapes: every document made is given back",
    # the sub folders
    "names: <sub>/<file> taken, the path the sub folder's",
    "names: a bad sub folder or file refused, OP1F_BAD_NAME",
    "names: a plain name and the folder as before",
    "write: a name with a sub folder makes the folder and lands",
    "write: the sub folder there, nothing made; a plain name as before",
    "write: a sub folder that cannot be made: OP1F_FAILED, said, nothing written",
    "read: through a sub folder",
    "list: the pack's folder's files, no sub folder among them",
    "folders: the sub folders whose names are a sub folder's, no file",
    "list in: a sub folder's files",
    "list in: no such sub folder OP1F_NO_FILE, a bad name OP1F_BAD_NAME",
    "folders and list in: not the frame function, OP1F_NOT_NOW",
    "remove: a file of a sub folder",
    "remove folder: a full one answers its entries, nothing removed",
    "remove folder: a hidden file counts as an entry",
    "remove folder: the disk mode open or not the frame function, OP1F_NOT_NOW, the folder stays",
    "remove folder: a removal that answers 0 with the folder still there: OP1F_FAILED, said",
    "remove folder: an empty one (. and .. passed by) taken off the disk, said",
    "remove folder: none there OP1F_NO_FILE, a file of the name OP1F_NO_FILE, a bad name OP1F_BAD_NAME",
    "folders: every listing closed",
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
    """The harness built and run once: its output, or None when no compiler is at hand."""
    if shutil.which("em++") and shutil.which("node"):
        js = os.path.join(out, "tapes_test.js")
        subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", MODULE, "-I", HOST, HARNESS, "-o", js], check=True, capture_output=True)
        return subprocess.run(["node", js], capture_output=True, text=True)
    found = vcvarsall()
    if found is None:
        return None
    script = os.path.join(out, "build.bat")
    # /RTCs: the stack filled before each call (0xCC), so a byte the code leaves unset shows on every build, not only
    # where a compiler's frames happen to leave something there (the label's tail, seen on a newer Visual Studio).
    with open(script, "w", encoding="ascii", newline="\r\n") as f:
        f.write('@echo off\ncall "%s" x64_x86 >nul 2>&1\ncl /nologo /std:c++17 /EHsc /W3 /Od /RTCs /DOP1F_HOST /I "%s" /I "%s" /Fe:tapes_test.exe "%s" || exit /b 1\n'
                % (found, MODULE, HOST, HARNESS))
    built = subprocess.run(["cmd", "/d", "/c", script], cwd=out, capture_output=True, text=True, errors="replace")
    if built.returncode:
        raise AssertionError("the harness does not build: " + built.stdout[-4000:])
    return subprocess.run([os.path.join(out, "tapes_test.exe")], capture_output=True, text=True, errors="replace")


def load(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return json.load(f) if parts[-1].endswith(".json") else f.read()


def between(text, start, end):
    """The text from the line `start` begins to the next `end` (or the end of the text)."""
    at = text.index(start)
    stop = text.find(end, at + len(start))
    return text[at:] if stop < 0 else text[at:stop]


class TapesAndSubFolders(unittest.TestCase):
    done = None

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as out:
            cls.done = build_and_run(out)

    def test_every_named_check_of_the_tapes_and_the_sub_folders_holds(self):
        if self.done is None:
            self.skipTest("needs em++ and node, or Visual Studio's compiler")
        text = self.done.stdout + self.done.stderr
        found = {name: status for status, name in re.findall(r"^check (ok|FAIL): (.+?)\r?$", self.done.stdout, re.M)}
        self.assertEqual(sorted(found), sorted(CHECKS), "the harness's checks are the ones this test holds")
        self.assertEqual([name for name in CHECKS if found[name] != "ok"], [], text)
        self.assertEqual(self.done.returncode, 0, text)
        self.assertIn("tapes host test: ok", self.done.stdout)

    def test_the_base_exports_the_part_and_nothing_inner(self):
        recipe = load("packs", "base.json")
        exports = recipe["exports"]
        for name in NAMES:
            self.assertEqual(exports.count(name), 1, name)
        for name in INNER:
            self.assertNotIn(name, exports)
        self.assertEqual(recipe["sources"].count("module/build_b79_tapes.cpp"), 1)
        unit = load("module", "build_b79_tapes.cpp")
        self.assertIn('static const char TAPES_LOG[] = "../src/main/op1f_tapes.cpp";', unit)
        self.assertIn("const unsigned op1f_tapes_1 = 1;", unit)
        folders = load("module", "build_r2_folders.cpp")
        self.assertIn("const unsigned op1f_sub_folders_1 = 1;", folders)
        keeps = load("module", "build_r6b_keeps.cpp")
        for name in INNER:
            self.assertRegex(keeps, r'extern "C" \w+ %s\([^)]*\) OP1F_NAMED\("%s"\);' % (name, name))

    def test_the_header_block(self):
        text = between(load("module", "build_r6e_card.h"), "// Base 79: the tapes on the unit, and sub folders", "\n// Base ")   # to the next part, or the end
        self.assertEqual(sorted(set(re.findall(r'OP1F_NAMED\("(\w+)"\)', text))), sorted(NAMES))
        self.assertIn('extern "C" const unsigned op1f_tapes_1 OP1F_NAMED("op1f_tapes_1");', text)          # strong: a pack adds the weak
        self.assertIn('extern "C" const unsigned op1f_sub_folders_1 OP1F_NAMED("op1f_sub_folders_1");', text)
        self.assertIn("struct Op1fTapePlace {", text)
        self.assertIn('extern "C" int op1f_tape_place(const Op1fCard* card, unsigned place, const char* key, Op1fTapePlace* out, char* text, unsigned room) OP1F_NAMED("op1f_tape_place");', text)
        self.assertIn('extern "C" int op1f_folders(const Op1fCard* card, unsigned folder, char* names, unsigned room) OP1F_NAMED("op1f_folders");', text)
        self.assertIn('extern "C" int op1f_list_in(const Op1fCard* card, unsigned folder, const char* sub, char* names, unsigned room) OP1F_NAMED("op1f_list_in");', text)
        self.assertIn('extern "C" int op1f_remove_folder(const Op1fCard* card, unsigned folder, const char* sub) OP1F_NAMED("op1f_remove_folder");', text)

    def test_the_unit_reads_no_deleted_tape_and_the_file_calls_take_a_sub_folder(self):
        """The value of a place is read only when the index says it holds a tape, the loaded one's from the base; the
        four file calls hold a name to the rule with a sub folder, and the disk mode's own names stay plain."""
        unit = load("module", "build_b79_tapes.cpp")
        body = between(unit, 'extern "C" int op1f_tape_place(', "\n}\n")
        self.assertIn("if (key && there) {", body)
        self.assertLess(body.index("op1f_keeps_tape_key(card, key)"), body.index("STOCK_FILE_SIZE(INDEX_PATH)"))
        self.assertLess(body.index("got = op1f_value_get(card, OP1F_KEEP_TAPE, 0, key, text, room);"), body.index("got = tape_value(card, path, key, text, room);"))
        self.assertIn("if (W_TAPE != loaded || op1f_keeps_tape_untold()) {", body)
        self.assertLess(body.index("if (op1f_keeps_tape_held() != loaded) {"), body.index("got = op1f_value_get(card, OP1F_KEEP_TAPE, 0, key, text, room);"))
        keeps = load("module", "build_r6b_keeps.cpp")             # the place recorded with the load's values, in put_in's mask
        hook = between(keeps, 'extern "C" void op1f_keeps_tape_loaded(int flag) {', "\n}\n")
        self.assertIn("u32 place = (u32)(TAPE_PLACE_WORD + 1);", hook)
        self.assertIn("tape_take(&tape_load_copy, (u32)flag, place);", hook)
        self.assertIn("tape_early_place = place;", hook)
        self.assertIn("tape_take(&display_copy, tape_early_flag, tape_early_place);", keeps)
        put = between(keeps, "static int put_in(u32 index, const Holder* copy, u32 how, int when, u32 place = 0) {", "\n}\n")
        self.assertLess(put.index("MASK_OFF(mask);"), put.index("tape_place_held = place;"))
        self.assertLess(put.index("tape_place_held = place;"), put.index("MASK_ON(mask);\n    return 1;"))
        self.assertIn("#define TAPE_PLACE_WORD (*(volatile i32*)0x848cfcecu)", keeps)
        now = between(keeps, "static i32 tape_held_now() {", "\n}\n")         # forgotten when the word is -1, in a mask
        self.assertLess(now.index("MASK_OFF(mask);"), now.index("if (TAPE_PLACE_WORD < 0) tape_place_held = 0;"))
        self.assertLess(now.index("if (TAPE_PLACE_WORD < 0) tape_place_held = 0;"), now.index("MASK_ON(mask);"))
        frame = between(keeps, 'extern "C" void op1f_keeps_frame() {', "\n}\n")
        self.assertIn("(void)tape_held_now();", frame)
        self.assertIn("return (int)tape_held_now();", between(keeps, 'extern "C" int op1f_keeps_tape_held() {', "\n}\n"))
        self.assertLess(body.index("if (loaded < 0) {"), body.index("(void)op1f_keeps_tape_held();"))
        folders = load("module", "build_r2_folders.cpp")
        for name in ("op1f_path", "op1f_read", "op1f_write", "op1f_remove"):
            code = between(folders, 'extern "C" int %s(' % name, "\n}\n")
            self.assertIn("pack_name_of(name)", code, name)
            self.assertNotIn("file_name(name)", code, name)
        lookup = between(folders, 'extern "C" void* op1f_folders_lookup(', "\n}\n")
        self.assertIn("!file_name(name)", lookup)                         # the computer's names stay plain
        self.assertIn("PATH = 96", folders)
        self.assertIn("PATH = 96", load("module", "build_b68_read_part.cpp"))


if __name__ == "__main__":
    unittest.main()
