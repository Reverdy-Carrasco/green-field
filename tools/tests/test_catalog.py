"""The listing of packs, the folder catalog/ (listing.json and one file a pack, packs/<id>.json), and its check,
tools/catalog_check.py (docs/catalog.md).

  python -I -m unittest discover -s tools/tests -p "test_catalog.py"

Everything here needs nothing but this tree: the pack files the check reads are made by tools/pack_build.py's own
maker, with no compiler, and the downloads are answered from memory. Two tests need more and are skipped without it:
the entries whose files this repository builds (the base and the examples; a listed pack's file is built in its own
repository) held to those files (tools/build_all.py, which needs the toolchain: docs/build.md), in
out/packs/ and out/examples/, or in the folders named by the environment's OPEN_FIELD_PACKS, parted by the system's
path separator; and two listings merged at once, which needs git 2.38 or later. The dates of listing, read from a
small repository's history, need git 2.31 or later.
"""

import copy
import datetime
import hashlib
import importlib.util
import io
import json
import os
import pathlib
import re
import shutil
import stat
import struct
import subprocess
import tarfile
import tempfile
import unittest
import zlib
from contextlib import redirect_stdout
from unittest import mock

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def tool(name):
    spec = importlib.util.spec_from_file_location("test_catalog_" + name, os.path.join(ROOT, "tools", name + ".py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


check = tool("catalog_check")
pb = check.pack_build
FIRMWARES = check.firmwares()
OS_173 = next(word for word, version in FIRMWARES.items() if version == "1.7.3")
COMMIT = "0123456789abcdef0123456789abcdef01234567"
REPOSITORY = "https://github.com/someone/some-pack"


def pack(name="tester", version=2, target_os=OS_173, works=(), imports=(), exports=()):
    """A pack file as the loader reads one: a body of zeros that changes no place of the firmware."""
    link = pb.ROOM_START
    return pb.make3(bytes(64), link, 64, 0, name, target_os, (link, link), version=version, works=works, imports=imports,
                    exports=exports, no_table=True)


def entry_for(data, **change):
    """A listed entry that says what the file says."""
    fields, _body = pb.parse(data)
    entry = {"id": fields["name"], "author": "someone", "status": "listed", "categories": ["tools"],
             "description": "A pack made for the tests.", "repository": REPOSITORY, "commit": COMMIT, "path": "build/%s.pack" % fields["name"],
             "sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data), "version": fields["version"], "firmware": "1.7.3",
             "places": 0, "needs": [], "folders": []}
    entry.update(change)
    return entry


def base_entry(level=3):
    """A base held, with no file: what the other entries need, and the level they may ask for."""
    return {"id": "base", "author": "open-field", "status": "reserved", "categories": ["library"], "description": "The base.",
            "offers_level": level}


def listing(*entries):
    return {"about": "A listing for the tests.", "categories": {"tools": "tools", "library": "library", "examples": "examples"},
            "packs": [base_entry()] + list(entries)}


def run(the_listing, **options):
    lines, in_order = check.check(the_listing, FIRMWARES, **options)
    return "\n".join(lines), in_order


def reserved(name, folder=None):
    """A reserved entry, made up: its id held, and with `folder` that folder too, which a reserved entry names with
    all of its file (a file nobody needs here)."""
    entry = {"id": name, "author": "someone", "status": "reserved", "categories": ["tools"], "description": "Held for later."}
    if folder:
        entry.update(sha256="0" * 64, bytes=1000, version=1, firmware="1.7.3", places=0, needs=[], folders=[{"name": folder, "place": folder}])
    return entry


def files_of(the_listing):
    """A listing as its folder holds it: {path inside the folder: bytes}, listing.json and one file a pack."""
    shared = {key: the_listing[key] for key in ("about", "categories")}
    files = {check.SHARED: check.joined_text(shared).encode("utf-8")}
    for entry in the_listing["packs"]:
        files["%s/%s.json" % (check.PACKS, entry["id"])] = check.joined_text(entry).encode("utf-8")
    return files


def write_files(folder, files):
    for path, data in files.items():
        full = os.path.join(folder, *path.split("/"))
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "wb") as f:
            f.write(data)


def tree_listing():
    """This tree's listing, its folder catalog/ joined into one: (listing, the folder's faults)."""
    return check.read_listing(check.CATALOG)


def card_pack(name="tester", version=2, folders=(("notes", "notes"),), card_version=None, folders_at=None):
    """A pack file with a card of level 3 that lists these folders, each (name, place), as the base reads one; the
    list where the pack's body puts it, or at the linked address `folders_at`."""
    link, at = pb.ROOM_START, 4
    listed = at + pb.CARD_3_BYTES
    address = link + listed if folders_at is None else folders_at
    table = pb.folder_table([(folder_name, place, True) for folder_name, place in folders])
    body = bytearray(listed + len(table))
    pb.CARD_3.pack_into(body, at, pb.CARD_MARK, pb.CARD_3_BYTES, 3, version if card_version is None else card_version,
                        name.encode("ascii"), 0, 0, 0, 0, address if folders else 0, len(folders))
    body[listed:] = table
    places = [(at + pb.CARD_2_BYTES, pb.KIND_WORD, None, address)] if folders else []
    return pb.make3(bytes(body), link, len(body), 0, name, OS_173, (link, link), version=version,
                    imports=[("op1f_level_3", True)], places=places, card_place=at, no_table=True)


def followed_for(data, **change):
    """A listed entry that follows the branch main of its repository, for a file that stands at its head."""
    entry = {key: value for key, value in entry_for(data).items() if key not in ("commit", "sha256", "bytes", "places")}
    entry["follow"] = "main"
    entry.update(change)
    return entry


def png(width, height, colour=6):
    """A made-up PNG for the tests, no picture of anything: its signature, an IHDR of this width, height and colour
    type (6 colour with alpha, 2 colour with none), and twelve bytes of zeros."""
    ihdr = struct.pack(">IIBBBBB", width, height, 8, colour, 0, 0, 0)
    return check.PNG_SIGNATURE + struct.pack(">I", 13) + b"IHDR" + ihdr + struct.pack(">I", zlib.crc32(b"IHDR" + ihdr)) + bytes(12)


class TheTreesListing(unittest.TestCase):
    def test_the_listing_of_this_tree_is_in_order(self):
        the_listing, faults = tree_listing()
        self.assertEqual(faults, [])
        said, in_order = run(the_listing)
        self.assertTrue(in_order, said)
        notes = os.path.join(check.CATALOG, check.NOTES)              # open-field's own notes, when there: in the base's joined entry
        if os.path.isfile(notes):
            base = next(entry for entry in the_listing["packs"] if entry["id"] == check.BASE_ID)
            self.assertEqual(base["changes"], check.read_json(notes)["changes"])

    def test_the_bundles_of_this_tree_are_in_order_and_their_pictures_lie_in_builder_bundles(self):
        the_listing, faults = tree_listing()
        self.assertEqual(faults, [])
        if not os.path.isfile(os.path.join(check.CATALOG, check.BUNDLES_FILE)):
            self.assertNotIn(check.BUNDLES, the_listing)
            return
        bundles = the_listing[check.BUNDLES]
        self.assertEqual(bundles, check.read_json(os.path.join(check.CATALOG, check.BUNDLES_FILE))[check.BUNDLES])
        self.assertEqual(check.bundles_faults(bundles, the_listing["packs"]), [])
        for bundle in bundles:
            if check.PICTURE in bundle:
                self.assertTrue(os.path.isfile(os.path.join(ROOT, *check.BUNDLE_PICTURES.split("/"), bundle[check.PICTURE])),
                                (bundle["id"], bundle[check.PICTURE]))

    def test_every_entry_of_this_tree_names_one_of_its_categories_and_a_firmware_it_has_a_profile_for(self):
        the_listing = tree_listing()[0]
        for entry in the_listing["packs"]:
            self.assertTrue(set(entry["categories"]) <= set(the_listing["categories"]), entry["id"])
            self.assertIn(entry.get("firmware", "1.7.3"), FIRMWARES.values(), entry["id"])

    def test_the_examples_are_held_and_never_offered_to_owners(self):
        """The example packs are for people who write packs: their sources lie in examples/, the build makes their
        files, and the install page offers only listed entries. Their entries stay reserved, so that their names and
        their folders stay held."""
        the_listing = tree_listing()[0]
        examples = [entry for entry in the_listing["packs"] if "examples" in entry["categories"]]
        self.assertTrue(examples)
        for entry in examples:
            self.assertEqual(entry["status"], "reserved", entry["id"])
            self.assertTrue(os.path.isdir(os.path.join(ROOT, "examples", entry["id"])), entry["id"])

    def test_the_firmware_word_is_read_from_the_profile(self):
        self.assertEqual(FIRMWARES[OS_173], "1.7.3")
        with open(os.path.join(ROOT, "profiles", "op1f-1.7.3.json"), encoding="utf-8") as f:
            self.assertEqual(pb.os_id(json.load(f)["stock_sha256"]), OS_173)


class AnEntryHeldToItsFile(unittest.TestCase):
    def held(self, data, entry):
        with tempfile.TemporaryDirectory() as folder:
            with open(os.path.join(folder, os.path.basename(entry["path"])), "wb") as f:
                f.write(data)
            return run(listing(entry), folders=[folder])

    def test_a_file_that_says_what_its_entry_says_is_in_order(self):
        data = pack(works=[("base", 2, True)], imports=[("op1f_level_2", True)])
        said, in_order = self.held(data, entry_for(data, needs=["base"], level=2))
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, its file held)", said)

    def test_each_thing_the_file_says_is_held_to_the_entry(self):
        data = pack(works=[("base", 2, True), ("other", 1, False)], imports=[("op1f_level_2", True)])
        right = entry_for(data, needs=["base"], level=2)
        for change, words in (({"version": 3}, "the file's version is 2"),
                              ({"places": 1}, "the file's places is 0"),
                              ({"needs": []}, 'the file\'s needs is ["base"]'),
                              ({"level": 1}, "the file's level is 2"),
                              ({"offers_level": 1}, "the file's offers level is null"),
                              ({"folders": [{"name": "mine", "place": "mine"}]}, "the file's folders is []"),
                              ({"id": "testers"}, 'the file\'s id is "tester"')):
            with self.subTest(change=change):
                entry = dict(right, **change)
                if "id" in change:
                    entry["path"] = right["path"]
                said, in_order = self.held(data, entry)
                self.assertFalse(in_order)
                self.assertIn(words, said)

    def test_a_pack_for_another_firmware_is_named_as_such(self):
        data = pack(target_os=0x12345678)
        said, in_order = self.held(data, entry_for(data))
        self.assertFalse(in_order)
        self.assertIn("one this repository has no profile for (0x12345678)", said)

    def test_the_base_says_the_highest_level_it_offers(self):
        data = pack(name="mybase", exports=[("op1f_level_1", 0), ("op1f_level_2", 4), ("op1f_level_3", 8)])
        said, in_order = self.held(data, entry_for(data, offers_level=3))
        self.assertTrue(in_order, said)

    def test_another_file_is_refused_by_its_size_and_its_sha256(self):
        data, other = pack(), pack(version=5)
        entry = entry_for(data)
        said, in_order = self.held(other, entry)
        self.assertFalse(in_order)
        self.assertIn("the file's SHA-256 is %s, not the entry's" % hashlib.sha256(other).hexdigest(), said)
        self.assertNotIn("version", said.split("SHA-256", 1)[1])         # another file: what it says of itself is not read

    def test_a_file_that_is_no_pack_is_refused(self):
        data = b"no pack at all, " * 8
        said, in_order = self.held(data, entry_for(pack(), sha256=hashlib.sha256(data).hexdigest(), bytes=len(data)))
        self.assertFalse(in_order)
        self.assertIn("the file is no pack the loader takes", said)

    def test_folders_that_hold_no_entry_s_file_are_refused(self):
        folder = tempfile.gettempdir() + os.sep + "no-such-folder"
        said, in_order = run(listing(entry_for(pack())), folders=[folder])
        self.assertFalse(in_order)
        self.assertIn("REFUSED: the folders given (%s) hold no entry's file" % folder, said)


class FoldersOfSomeAuthorsFiles(unittest.TestCase):
    """With --files, an author with a file in the folders is held whole, and one with none there is held to the form:
    the maintainer gives the folders of a build of this repository, with every file it makes and none of another
    author's, and an author gives a folder with their own file alone (docs/catalog.md)."""

    def setUp(self):
        self.ours = [pack(name="mine"), pack(name="also mine")]
        self.theirs = [pack(name="theirs"), pack(name="theirs too")]
        self.followed = card_pack(name="followed")
        self.listing = listing(*[entry_for(data, author="open-field", status="reserved", categories=["examples"]) for data in self.ours]
                               + [entry_for(data) for data in self.theirs]
                               + [followed_for(self.followed, folders=[{"name": "notes", "place": "notes"}])])
        for entry in self.listing["packs"][1:3]:                # held as the examples are: a file, no repository
            del entry["repository"], entry["commit"]

    def held(self, *files):
        with tempfile.TemporaryDirectory() as folder:
            for data in files:
                with open(os.path.join(folder, pb.parse(data)[0]["name"] + ".pack"), "wb") as f:
                    f.write(data)
            return run(self.listing, folders=[folder])

    def test_the_folders_of_a_build_hold_ours_and_pass_another_author_s_entries_on_their_form(self):
        said, in_order = self.held(*self.ours)
        self.assertTrue(in_order, said)
        for name in ("mine", "also mine"):
            self.assertIn("ok: %s (reserved, its file held)" % name, said)
        for name in ("theirs", "theirs too"):
            self.assertIn("ok: %s (listed, its file not held: no file of someone's in the folders given)" % name, said)
        self.assertIn("ok: followed (listed, follows main, its file not held: no file of someone's in the folders given)", said)

    def test_one_of_ours_missing_is_refused(self):
        said, in_order = self.held(self.ours[0])
        self.assertFalse(in_order)
        self.assertIn("REFUSED: also mine: its file is not in", said)
        self.assertIn("ok: mine (reserved, its file held)", said)

    def test_an_author_s_own_folder_holds_their_file_and_passes_ours_on_their_form(self):
        said, in_order = self.held(*self.theirs, self.followed)
        self.assertTrue(in_order, said)
        self.assertIn("ok: theirs (listed, its file held)", said)
        self.assertIn("ok: followed (listed, follows main, its file held)", said)
        self.assertIn("ok: mine (reserved, its file not held: no file of open-field's in the folders given)", said)

    def test_an_author_with_one_file_there_and_another_missing_is_refused(self):
        said, in_order = self.held(self.theirs[0])
        self.assertFalse(in_order)
        self.assertIn("REFUSED: theirs too: its file is not in", said)
        self.assertIn("REFUSED: followed: its file is not in", said)
        self.assertIn("ok: theirs (listed, its file held)", said)

    def test_a_file_held_is_still_held_to_its_entry(self):
        said, in_order = self.held(self.theirs[0], pack(name="theirs too", version=5), self.followed)
        self.assertFalse(in_order)
        self.assertIn("REFUSED: theirs too: the file's SHA-256 is", said)


class Downloads(unittest.TestCase):
    def test_a_listed_entry_is_downloaded_from_its_repository_at_its_commit(self):
        data = pack(name="two words")
        entry = entry_for(data, path="packs/two words.pack")
        asked = []

        def get(url):
            asked.append(url)
            return data
        said, in_order = run(listing(entry), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertEqual(asked, ["https://raw.githubusercontent.com/someone/some-pack/%s/packs/two%%20words.pack" % COMMIT])

    def test_with_the_listing_before_only_what_changed_is_downloaded(self):
        data, newer = pack(), pack(version=3)
        old = entry_for(data)
        new = entry_for(newer, commit="f" * 40)
        asked = []

        def get(url):
            asked.append(url)
            return newer
        said, in_order = run(listing(old), before=listing(old), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertEqual(asked, [])
        said, in_order = run(listing(new), before=listing(old), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertEqual(len(asked), 1)
        self.assertIn("f" * 40, asked[0])

    def test_a_picture_is_downloaded_from_the_same_repository_at_the_same_commit_and_held(self):
        data = pack()

        def entry_with(picture_bytes):
            return entry_for(data, picture={"path": "thumbs/tester.png", "sha256": hashlib.sha256(picture_bytes).hexdigest(), "bytes": len(picture_bytes)})
        good = png(300, 240)
        asked = []

        def get(url):
            asked.append(url)
            return good if url.endswith(".png") else data
        said, in_order = run(listing(entry_with(good)), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertIn("its picture held", said)
        self.assertEqual(asked[1], "https://raw.githubusercontent.com/someone/some-pack/%s/thumbs/tester.png" % COMMIT)
        for picture, words in ((png(320, 240), "not exactly 5:4"), (png(700, 560), "at most 600x480"), (png(300, 240, 2), "no transparency"),
                               (b"\xff\xd8\xff" + bytes(40), "not a PNG")):
            said, in_order = run(listing(entry_with(picture)), download=True, get=lambda url, p=picture: p if url.endswith(".png") else data)
            self.assertFalse(in_order, words)
            self.assertIn(words, said)
        other = entry_with(good)
        said, in_order = run(listing(other), download=True, get=lambda url: png(5, 4) if url.endswith(".png") else data)
        self.assertIn("picture's SHA-256", said)

    def test_a_picture_s_form(self):
        data = pack()
        for picture in ({"path": "a.jpg", "sha256": "0" * 64, "bytes": 5}, {"path": "../a.png", "sha256": "0" * 64, "bytes": 5},
                        {"path": "a.png", "sha256": "0" * 64, "bytes": 100 * 1024 + 1}, {"path": "a.png", "sha256": "0" * 64},
                        {"path": "a.png"}):
            said, in_order = run(listing(entry_for(data, picture=picture)))
            self.assertFalse(in_order, picture)
        reserved = {"id": "later", "author": "someone", "status": "reserved", "categories": ["tools"], "description": "Later.",
                    "picture": {"path": "a.png", "sha256": "0" * 64, "bytes": 5}}
        said, in_order = run(listing(reserved))
        self.assertIn("only a listed entry has a picture", said)

    def test_a_followed_entry_s_picture_names_its_path_alone(self):
        """The head of its branch moves: its picture says where, never what. The entries are made up."""
        data = pack()
        followed = followed_for(data, picture={"path": "thumbs/a picture (1).png"})
        self.assertEqual(check.entry_faults(followed, {"tools": "tools"}, FIRMWARES), [])
        said, in_order = run(listing(followed))
        self.assertTrue(in_order, said)
        for picture in ({"path": "a.png", "sha256": "0" * 64, "bytes": 5}, {"path": "a.png", "sha256": "0" * 64},
                        {"path": "a.png", "bytes": 5}, {}, "a.png"):
            with self.subTest(picture=picture):
                said, in_order = run(listing(followed_for(data, picture=picture)))
                self.assertFalse(in_order, said)
                self.assertIn("its picture is not a path alone", said)
        for picture, words in (({"path": "a.jpg"}, "ending in .png"), ({"path": 5}, "ending in .png"),
                               ({"path": "../a.png"}, "not a plain path inside the repository"),
                               ({"path": "/a.png"}, "not a plain path inside the repository")):
            with self.subTest(picture=picture):
                said, in_order = run(listing(followed_for(data, picture=picture)))
                self.assertFalse(in_order, said)
                self.assertIn(words, said)
        said, in_order = run(listing(dict(followed, status="retired")))
        self.assertFalse(in_order, said)
        self.assertIn("only a listed entry has a picture", said)

    def test_a_followed_entry_s_picture_is_downloaded_from_the_head_of_its_branch_and_held(self):
        """Made-up files: a pack of zeros, and PNGs that are a signature and an IHDR."""
        data = pack()
        entry = followed_for(data, picture={"path": "thumbs/tester.png"})
        good = png(300, 240)
        asked = []

        def get(url):
            asked.append(url)
            return good if url.endswith(".png") else data
        said, in_order = run(listing(entry), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, follows main, its file held, its picture held)", said)
        self.assertEqual(asked, ["https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/build/tester.pack",
                                 "https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/thumbs/tester.png"])
        largest = good + bytes(check.PICTURE_LARGEST - len(good))
        said, in_order = run(listing(entry), download=True, get=lambda url: largest if url.endswith(".png") else data)
        self.assertTrue(in_order, said)
        for picture, words in ((largest + b"\0", "the picture has 102401 bytes, and a picture has at most 102400"),
                               (png(320, 240), "not exactly 5:4"), (png(700, 560), "at most 600x480"),
                               (png(300, 240, 2), "no transparency"), (b"\xff\xd8\xff" + bytes(40), "not a PNG")):
            with self.subTest(words=words):
                said, in_order = run(listing(entry), download=True, get=lambda url, p=picture: p if url.endswith(".png") else data)
                self.assertFalse(in_order, said)
                self.assertIn(words, said)

        def lost(url):
            if url.endswith(".png"):
                raise OSError("nobody home")
            return data
        said, in_order = run(listing(entry), download=True, get=lost)
        self.assertFalse(in_order, said)
        self.assertIn("its picture could not be downloaded from https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/thumbs/tester.png", said)

    def test_a_link_that_does_not_answer_is_the_entry_s_fault(self):
        def get(url):
            raise OSError("nobody home")
        said, in_order = run(listing(entry_for(pack())), download=True, get=get)
        self.assertFalse(in_order)
        self.assertIn("could not be downloaded", said)
        self.assertIn("nobody home", said)

    def test_a_reserved_entry_is_not_downloaded(self):
        def get(url):
            raise AssertionError("asked for %s" % url)
        said, in_order = run(listing(), download=True, get=get)
        self.assertTrue(in_order, said)

    def test_with_the_listing_before_a_followed_entry_is_downloaded_only_when_it_changed(self):
        data = pack(version=3)
        old = followed_for(data)
        asked = []

        def get(url):
            asked.append(url)
            return data
        for new in (old, dict(old, version=3, description="Said again.")):    # its file is read again when the page opens, not here
            with self.subTest(new=new):
                said, in_order = run(listing(new), before=listing(old), download=True, get=get)
                self.assertTrue(in_order, said)
                self.assertEqual(asked, [])
        for new, link in ((dict(old, follow="release"), "/refs/heads/release/build/tester.pack"),
                          (dict(old, path="packs/tester.pack"), "/refs/heads/main/packs/tester.pack"),
                          (dict(old, needs=["base"]), "/refs/heads/main/build/tester.pack"),         # what the file is held to changed: held again
                          (dict(old, folders=[{"name": "notes", "place": "notes"}]), "/refs/heads/main/build/tester.pack"),
                          (dict(old, version=2), None),
                          (dict(old, repository="https://github.com/someone/other-pack"), "/other-pack/refs/heads/main/"),
                          (followed_for(data, id="new one"), None)):
            with self.subTest(new=new):
                del asked[:]
                said, in_order = run(listing(new), before=listing(old), download=True, get=get)
                self.assertEqual(len(asked), 1, said)
                if link:
                    self.assertIn(link, asked[0])
                    self.assertTrue(in_order, said)
        del asked[:]
        pinned = entry_for(pack(version=2))
        said, in_order = run(listing(old), before=listing(pinned), download=True, get=get)       # a pinned entry comes to follow
        self.assertTrue(in_order, said)
        self.assertEqual(asked, ["https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/build/tester.pack"])


CHANGES = [{"version": 2, "date": "2026-12-04", "items": ["One line of words.", "Another."]}, {"version": 1, "items": ["The first."]}]
NOTES = {"path": "notes/changes.json"}                          # a listed entry's changes: a file in its own repository


def made_up_base(**change):
    """A bundled base's entry, made up: no file is read for it here."""
    entry = {"id": "base", "author": "open-field", "status": "bundled", "categories": ["library"], "description": "The base.",
             "path": "builder/base.pack", "sha256": "0" * 64, "bytes": 1000, "version": 27, "firmware": "1.7.3", "places": 0,
             "needs": [], "folders": [], "offers_level": 6}
    entry.update(change)
    return entry


def base_folder(notes=None, **change):
    """A listing's folder whose base is made_up_base(**change), with open-field's notes file catalog/changes.json
    holding `notes` (bytes as they are, anything else as JSON) when they are given."""
    files = files_of(dict(listing(), packs=[made_up_base(**change)]))
    if notes is not None:
        files[check.NOTES] = notes if isinstance(notes, bytes) else check.joined_text(notes).encode("utf-8")
    return files


class TheChangesOfEachVersion(unittest.TestCase):
    """`changes`: what is new in each version, which the install page shows. A listed entry's, pinned or followed, are
    a file in its own repository; the base's are open-field's own, the folder's catalog/changes.json, which the join
    puts into the base's joined entry as a list. The entries and files are made up."""

    def faults(self, entry):
        return "\n".join(check.entry_faults(entry, {"tools": "tools", "library": "library"}, FIRMWARES))

    def test_a_listed_entry_s_changes_name_a_path_alone_pinned_or_followed(self):
        data = pack()
        for made in (entry_for, followed_for):
            with self.subTest(entry=made.__name__):
                entry = made(data, changes={"path": "notes/changes (1).json"})
                self.assertEqual(self.faults(entry), "")
                said, in_order = run(listing(entry))
                self.assertTrue(in_order, said)
                for changes, words in (({"path": "a.json", "sha256": "0" * 64}, "not a path alone"), ({}, "not a path alone"),
                                       ("a.json", "not a path alone"), ({"path": "a.txt"}, "ending in .json"),
                                       ({"path": 5}, "ending in .json"), ({"path": "x" * 196 + ".json"}, "ending in .json"),
                                       ({"path": "../a.json"}, "not a plain path inside the repository"),
                                       ({"path": "/a.json"}, "not a plain path inside the repository")):
                    with self.subTest(changes=changes):
                        said, in_order = run(listing(made(data, changes=changes)))
                        self.assertFalse(in_order, said)
                        self.assertIn(words, said)
                said, in_order = run(listing(dict(entry, status="retired")))
                self.assertFalse(in_order, said)
                self.assertIn("only a listed or a bundled entry has changes", said)

    def test_a_list_in_a_listed_entry_is_refused_with_why(self):
        data = pack()
        for made in (entry_for, followed_for):
            with self.subTest(entry=made.__name__):
                said, in_order = run(listing(made(data, changes=copy.deepcopy(CHANGES))))
                self.assertFalse(in_order, said)
                self.assertIn("its changes are a list, and a pack's changes are a path alone: its notes live in the pack's "
                              "own repository, so its author can change them without a pull request here", said)

    def test_the_base_s_list_and_each_refusal_of_one(self):
        note = {"version": 27, "release": "0.12", "items": ["x"]}
        self.assertEqual(self.faults(made_up_base(changes=[dict(note, date="2026-12-04"), dict(note, version=26, release="0.11")])), "")
        for changes, words in (
                ({"path": "changes.json"}, "its changes are a path, and the base's changes are a list of notes, each naming its "
                                           "release: open-field's own, from catalog/changes.json"),
                ("notes", "not a list of one to 30 notes"),
                ([], "not a list of one to 30 notes"),
                ([dict(note) for _ in range(31)], "not a list of one to 30 notes"),
                (["x"], "its changes' note 1 is not an object"),
                ([dict(note, title="x")], "keys a note does not know: title"),
                ([{"release": "0.12", "items": ["x"]}], "its changes' note 1 lacks version"),
                ([{"version": 27, "release": "0.12"}], "its changes' note 1 lacks items"),
                ([{"version": 27, "items": ["x"]}], "note 1 lacks release"),
                ([dict(note, version="27")], "not a whole number from 1"),
                ([dict(note, version=True)], "not a whole number from 1"),
                ([dict(note, version=0)], "not a whole number from 1"),
                ([dict(note, version=28)], "version is 28, above the entry's version 27"),
                ([dict(note, version=26), dict(note, version=27)], "note 2's version is 27, not lower than the note before it (26)"),
                ([dict(note), dict(note)], "note 2's version is 27, not lower than the note before it (27)"),
                ([dict(note, date="2026-02-30")], "date is not a day YYYY-MM-DD"),
                ([dict(note, date="4 December")], "date is not a day YYYY-MM-DD"),
                ([dict(note, items=[])], "items are not one to 8 lines"),
                ([dict(note, items=["x"] * 9)], "items are not one to 8 lines"),
                ([dict(note, items=["x" * 161])], "items are not one to 8 lines"),
                ([dict(note, items=["one\ntwo"])], "items are not one to 8 lines"),
                ([dict(note, items=["   "])], "items are not one to 8 lines"),   # the page would leave such a line out
                ([dict(note, items="x")], "items are not one to 8 lines")):
            with self.subTest(changes=changes):
                self.assertIn(words, self.faults(made_up_base(changes=changes)))
        for release in ("12", "0.1234", "v0.12", 0.12, "1.2.3"):
            with self.subTest(release=release):
                self.assertIn("release is not one like 0.12", self.faults(made_up_base(changes=[dict(note, release=release)])))
        self.assertEqual(self.faults(made_up_base(changes=[dict(note, items=["x" * 160] * 8)])), "")
        self.assertEqual(self.faults(made_up_base(changes=[dict(note, version=n) for n in range(30, 0, -1)], version=30)), "")

    def test_only_a_listed_or_a_bundled_entry_has_changes(self):
        for status in ("reserved", "retired"):
            with self.subTest(status=status):
                entry = dict(reserved("later"), status=status, changes=dict(NOTES))
                said, in_order = run(listing(entry))
                self.assertFalse(in_order, said)
                self.assertIn("only a listed or a bundled entry has changes", said)

    def test_a_followed_entry_s_changes_file_is_downloaded_from_the_head_of_its_branch_and_held(self):
        data = pack(version=3)
        entry = followed_for(data, version=2, changes=dict(NOTES))
        good = json.dumps({"changes": [{"version": 3, "date": "2026-12-04", "items": ["x"]}, {"version": 2, "items": ["y"]}]}).encode("utf-8")
        asked = []

        def get(url):
            asked.append(url)
            return good if url.endswith(".json") else data
        said, in_order = run(listing(entry), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, follows main, its file held, its changes held)", said)
        self.assertEqual(asked[1], "https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/notes/changes.json")
        largest = good[:-1] + b" " * (check.CHANGES_LARGEST - len(good)) + b"}"
        said, in_order = run(listing(entry), download=True, get=lambda url: largest if url.endswith(".json") else data)
        self.assertTrue(in_order, said)
        above = json.dumps({"changes": [{"version": 4, "items": ["x"]}]}).encode("utf-8")
        for notes, words in ((largest + b" ", "its changes file has 65537 bytes, and a changes file has at most 65536"),
                             (b"not json", "its changes file is not JSON in UTF-8"),
                             (b"\xff\xfe", "its changes file is not JSON in UTF-8"),
                             (b"[]", "not an object with the one key changes"),
                             (b'{"changes": [], "more": 1}', "not an object with the one key changes"),
                             (b'{"changes": []}', "its changes file: its changes are not a list"),
                             (json.dumps({"changes": [{"version": 3, "release": "0.1", "items": ["x"]}]}).encode("utf-8"), "keys a note does not know: release"),
                             (above, "its changes file: its changes' note 1's version is 4, above the pack file's version 3")):
            with self.subTest(words=words):
                said, in_order = run(listing(entry), download=True, get=lambda url, n=notes: n if url.endswith(".json") else data)
                self.assertFalse(in_order, said)
                self.assertIn(words, said)

        def lost(url):
            if url.endswith(".json"):
                raise OSError("nobody home")
            return data
        said, in_order = run(listing(entry), download=True, get=lost)
        self.assertFalse(in_order, said)
        self.assertIn("its changes could not be downloaded from https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/notes/changes.json", said)

    def test_a_pinned_entry_s_changes_file_is_read_from_its_default_branch_and_may_be_ahead_of_its_pin(self):
        data = pack(version=2)
        entry = entry_for(data, changes={"path": "notes/two words.json"})
        ahead = json.dumps({"changes": [{"version": 5, "date": "2026-12-04", "items": ["Not pinned yet."]}, {"version": 2, "items": ["y"]}]}).encode("utf-8")
        asked = []

        def get(url):
            asked.append(url)
            return ahead if url.endswith(".json") else data
        said, in_order = run(listing(entry), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertIn("its file held, its changes held", said)
        self.assertEqual(asked[1], "https://raw.githubusercontent.com/someone/some-pack/HEAD/notes/two%20words.json")
        self.assertEqual(check.changes_link(entry), asked[1])
        self.assertNotIn(COMMIT, asked[1])
        for notes, words in ((b"not json", "its changes file is not JSON in UTF-8"),
                             (json.dumps({"changes": [{"version": 2, "items": ["x"]}, {"version": 2, "items": ["y"]}]}).encode("utf-8"), "not lower than the note before it"),
                             (json.dumps({"changes": [{"version": 2, "release": "0.1", "items": ["x"]}]}).encode("utf-8"), "keys a note does not know: release")):
            with self.subTest(words=words):
                said, in_order = run(listing(entry), download=True, get=lambda url, n=notes: n if url.endswith(".json") else data)
                self.assertFalse(in_order, said)
                self.assertIn(words, said)
        said, in_order = run(listing(entry), download=True, get=lambda url: (_ for _ in ()).throw(OSError("nobody home")) if url.endswith(".json") else data)
        self.assertFalse(in_order, said)
        self.assertIn("its changes could not be downloaded from https://raw.githubusercontent.com/someone/some-pack/HEAD/notes/two%20words.json", said)

    def test_a_changes_file_with_no_pack_file_at_hand_is_held_to_versions_from_1(self):
        notes = json.dumps({"changes": [{"version": 99, "items": ["x"]}]}).encode("utf-8")
        self.assertEqual(check.changes_file_faults({}, notes), [])
        self.assertIn("not a whole number from 1", "\n".join(check.changes_file_faults({}, json.dumps({"changes": [{"version": 0, "items": ["x"]}]}).encode("utf-8"))))

    def test_the_join_carries_them_unchanged(self):
        entry = entry_for(pack(), changes=dict(NOTES))
        joined, faults = check.join(files_of(listing(entry)))
        self.assertEqual(faults, [])
        self.assertEqual(next(e for e in joined["packs"] if e["id"] == "tester")["changes"], NOTES)
        self.assertEqual(json.loads(check.joined_text(joined))["packs"][1]["changes"], NOTES)

    BASE_NOTES = [{"version": 27, "release": "0.12", "date": "2026-12-04", "items": ["x"]}, {"version": 26, "release": "0.11", "items": ["y"]}]

    def test_open_field_s_notes_are_a_file_of_their_own_joined_into_the_base_s_entry(self):
        """catalog/changes.json: the base's entry is one of the release's own files and changes only at a release, and
        a note may change with none. Joined, the list is the base's entry's, where the install page reads it."""
        joined, faults = check.join(base_folder({"changes": self.BASE_NOTES}))
        self.assertEqual(faults, [])
        self.assertEqual(joined["packs"][0]["changes"], self.BASE_NOTES)
        self.assertEqual(check.listing_faults(joined, FIRMWARES), ([], {}))   # the form alone: the made-up base has no file
        again = json.loads(check.joined_text(joined))               # the joined file read back: its base's list is in order
        self.assertEqual(again, joined)
        self.assertEqual(check.listing_faults(again, FIRMWARES), ([], {}))
        plain, faults = check.join(base_folder())                    # no notes file: joined as before, the base with none
        self.assertEqual(faults, [])
        self.assertEqual(plain, dict(listing(), packs=[made_up_base()]))

    def test_open_field_s_notes_file_out_of_form_is_refused_and_left_out(self):
        note = self.BASE_NOTES[0]
        for notes, words in ((b'{"changes": [', "catalog/changes.json is not JSON in UTF-8: "),
                             (b"\xff\xfe", "catalog/changes.json is not JSON in UTF-8: "),
                             ([note], "catalog/changes.json is not a JSON object"),
                             ({"changes": [note], "more": 1}, "catalog/changes.json is not an object with the one key changes"),
                             ({"notes": [note]}, "catalog/changes.json is not an object with the one key changes"),
                             ({"changes": []}, "catalog/changes.json: its changes are not a list of one to 30 notes"),
                             ({"changes": [dict(note, version=28)]}, "catalog/changes.json: its changes' note 1's version is 28, above the base entry's version 27"),
                             ({"changes": [{"version": 27, "items": ["x"]}]}, "catalog/changes.json: its changes' note 1 lacks release")):
            with self.subTest(words=words):
                joined, faults = check.join(base_folder(notes))
                self.assertEqual(len(faults), 1, faults)
                self.assertTrue(faults[0].startswith(words), faults)
                self.assertNotIn("changes", joined["packs"][0])        # left out, and refused as a fault of the listing
                said, in_order = run(joined, layout=faults)
                self.assertFalse(in_order, said)
                self.assertIn("REFUSED: the listing: " + words, said)
        faults = check.join(dict(files_of(listing()), **{check.NOTES: check.joined_text({"changes": self.BASE_NOTES}).encode("utf-8")}))[1]
        self.assertEqual(faults, ["catalog/changes.json holds open-field's notes, and the listing has no bundled base's entry, "
                                  "catalog/packs/base.json, to carry them"])

    def test_changes_in_the_base_s_own_file_are_refused_with_where_they_go(self):
        for notes in (None, {"changes": self.BASE_NOTES}):
            with self.subTest(notes=notes):
                joined, faults = check.join(base_folder(notes, changes=self.BASE_NOTES))
                self.assertEqual(faults, ["catalog/packs/base.json holds changes: open-field's own notes go into catalog/changes.json, "
                                          "because the base's entry is one of the release's own files and changes only at a release, "
                                          "and a note may change with none"])
                said, in_order = run(joined, layout=faults)
                self.assertFalse(in_order, said)


MANUAL = {"path": "docs/manual.md"}                             # a listed entry's manual: a Markdown file in its own repository
MANUAL_TEXT = ("# Tester\n\nA pack that tests.\n\n![The page](page.png)\n\n## Play\n\n`shift` + `T3`\n\n"
               "- `blue`: the speed\n\n> A tip.\n").encode("utf-8")


class TheManual(unittest.TestCase):
    """`manual`: a listed entry's manual, a Markdown file in its own repository, which the install page shows in a
    panel. Named and read as a listed entry's changes file is. The entries and files are made up."""

    def faults(self, entry):
        return "\n".join(check.entry_faults(entry, {"tools": "tools", "library": "library"}, FIRMWARES))

    def test_a_listed_entry_s_manual_names_a_path_alone_pinned_or_followed(self):
        data = pack()
        for made in (entry_for, followed_for):
            with self.subTest(entry=made.__name__):
                entry = made(data, changes=dict(NOTES), manual={"path": "help/the manual (1).MD"})
                self.assertEqual(self.faults(entry), "")
                said, in_order = run(listing(entry))
                self.assertTrue(in_order, said)
                for manual, words in (({"path": "a.md", "sha256": "0" * 64}, "its manual is not a path alone"),
                                      ({}, "its manual is not a path alone"), ("a.md", "its manual is not a path alone"),
                                      ([{"path": "a.md"}], "its manual is not a path alone"),
                                      ({"path": "a.txt"}, "ending in .md"), ({"path": "a.json"}, "ending in .md"),
                                      ({"path": 5}, "ending in .md"), ({"path": "x" * 198 + ".md"}, "ending in .md"),
                                      ({"path": "aé.md"}, "ending in .md"),
                                      ({"path": "../a.md"}, "not a plain path inside the repository"),
                                      ({"path": "/a.md"}, "not a plain path inside the repository"),
                                      ({"path": "a//b.md"}, "not a plain path inside the repository"),
                                      ({"path": "./a.md"}, "not a plain path inside the repository"),
                                      ({"path": "a/b#c.md"}, "not a plain path inside the repository")):
                    with self.subTest(manual=manual):
                        said, in_order = run(listing(made(data, manual=manual)))
                        self.assertFalse(in_order, said)
                        self.assertIn(words, said)
                self.assertEqual(self.faults(made(data, manual={"path": "x" * 197 + ".md"})), "")

    def test_only_a_listed_entry_has_a_manual(self):
        for status in ("reserved", "retired"):
            with self.subTest(status=status):
                said, in_order = run(listing(dict(reserved("later"), status=status, manual=dict(MANUAL))))
                self.assertFalse(in_order, said)
                self.assertIn("only a listed entry has a manual", said)
        said = self.faults(made_up_base(manual=dict(MANUAL)))
        self.assertIn("only a listed entry has a manual", said)
        said, in_order = run(listing(dict(followed_for(pack()), status="retired", manual=dict(MANUAL))))
        self.assertFalse(in_order, said)
        self.assertIn("only a listed entry has a manual", said)

    def test_a_followed_entry_s_manual_is_downloaded_from_the_head_of_its_branch_and_held(self):
        data = pack(version=3)
        entry = followed_for(data, version=2, changes=dict(NOTES), manual=dict(MANUAL))
        notes = json.dumps({"changes": [{"version": 3, "items": ["x"]}]}).encode("utf-8")
        asked = []

        def get(url):
            asked.append(url)
            return MANUAL_TEXT if url.endswith(".md") else notes if url.endswith(".json") else data
        said, in_order = run(listing(entry), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, follows main, its file held, its changes held, its manual held)", said)
        self.assertEqual(asked[2], "https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/docs/manual.md")
        self.assertEqual(check.manual_link(entry), asked[2])
        self.assertFalse(any(url.endswith(".png") for url in asked))          # its pictures are counted, not downloaded
        largest = MANUAL_TEXT + b" " * (check.MANUAL_LARGEST - len(MANUAL_TEXT))
        twelve = b"".join(b"![%d](shots/%d.png)\n\n" % (n, n) for n in range(12))
        fenced = twelve + b"```\n![in a fence](x.png)\n```\n" + b"Text ![inline](y.png) is no picture alone.\n"
        for text in (largest, b"", twelve, fenced, MANUAL_TEXT.replace(b"\n", b"\r\n")):
            with self.subTest(text=text[:40]):
                said, in_order = run(listing(entry), download=True, get=lambda url, t=text: t if url.endswith(".md") else notes if url.endswith(".json") else data)
                self.assertTrue(in_order, said)
        for text, words in ((largest + b" ", "its manual file has 65537 bytes, and a manual file has at most 65536"),
                            (b"\xff\xfe", "its manual file is not text in UTF-8"),
                            (b"# A\n\x00\n", "its manual file holds a NUL character"),
                            (twelve + b"  ![thirteen](13.png)  \n", "its manual file names 13 pictures, and a manual names at most 12")):
            with self.subTest(words=words):
                said, in_order = run(listing(entry), download=True, get=lambda url, t=text: t if url.endswith(".md") else notes if url.endswith(".json") else data)
                self.assertFalse(in_order, said)
                self.assertIn("REFUSED: tester: " + words, said)
        # a picture is counted as the install page reads one: brackets in pairs in its alt text, parentheses in its
        # path, a title after it
        for line in ("![a](p(1).png)", "![a [1]](p1.png)", '![a](p1.png "t)")', "![a](p1.png 't')", "![a](p1.png (t))",
                     "  ![](p.png)\t", "![a \\] b](p.png)"):
            with self.subTest(line=line):
                self.assertTrue(check.manual_picture(line))
                thirteen = twelve + line.encode("utf-8") + b"\n"
                said, in_order = run(listing(entry), download=True, get=lambda url, t=thirteen: t if url.endswith(".md") else notes if url.endswith(".json") else data)
                self.assertFalse(in_order, said)
                self.assertIn("its manual file names 13 pictures", said)
        for line in ("![a](p.png) and more", "see ![a](p.png)", "![a] (p.png)", "![a](p.png t)", "[a](p.png)", "![a](p.png", "!["):
            with self.subTest(line=line):
                self.assertFalse(check.manual_picture(line))

        def lost(url):
            if url.endswith(".md"):
                raise OSError("nobody home")
            return notes if url.endswith(".json") else data
        said, in_order = run(listing(entry), download=True, get=lost)
        self.assertFalse(in_order, said)
        self.assertIn("REFUSED: tester: its manual could not be downloaded from https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/docs/manual.md", said)

    def test_a_pinned_entry_s_manual_is_read_from_its_default_branch(self):
        data = pack(version=2)
        entry = entry_for(data, manual={"path": "the manual.md"})
        asked = []

        def get(url):
            asked.append(url)
            return MANUAL_TEXT if url.endswith(".md") else data
        said, in_order = run(listing(entry), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertIn("its file held, its manual held", said)
        self.assertEqual(asked[1], "https://raw.githubusercontent.com/someone/some-pack/HEAD/the%20manual.md")
        self.assertEqual(check.manual_link(entry), asked[1])
        self.assertNotIn(COMMIT, asked[1])
        said, in_order = run(listing(entry), download=True, get=lambda url: b"\xc3" if url.endswith(".md") else data)
        self.assertFalse(in_order, said)
        self.assertIn("its manual file is not text in UTF-8", said)
        said, in_order = run(listing(entry), download=True, get=lambda url: (_ for _ in ()).throw(OSError("nobody home")) if url.endswith(".md") else data)
        self.assertFalse(in_order, said)
        self.assertIn("its manual could not be downloaded from https://raw.githubusercontent.com/someone/some-pack/HEAD/the%20manual.md", said)

    def test_with_the_listing_before_a_new_manual_is_a_change(self):
        data = pack(version=3)
        old = followed_for(data)
        asked = []

        def get(url):
            asked.append(url)
            return MANUAL_TEXT if url.endswith(".md") else data
        said, in_order = run(listing(old), before=listing(old), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertEqual(asked, [])
        named = dict(old, manual=dict(MANUAL))
        for new, then in ((named, old), (dict(old, manual={"path": "other.md"}), named)):   # named, or named otherwise
            with self.subTest(new=new):
                del asked[:]
                said, in_order = run(listing(new), before=listing(then), download=True, get=get)
                self.assertTrue(in_order, said)
                self.assertEqual(len(asked), 2, said)
                self.assertTrue(asked[1].endswith("/" + new[check.MANUAL]["path"]))
        del asked[:]
        said, in_order = run(listing(named), before=listing(named), download=True, get=get)   # the same manual: nothing read
        self.assertTrue(in_order, said)
        self.assertEqual(asked, [])

    def test_a_manual_for_the_unit_beside_the_path_is_judged_as_the_path_is(self):
        data = pack()
        for made in (entry_for, followed_for):
            with self.subTest(entry=made.__name__):
                good = made(data, manual={"path": "manual.md", "unit": "help/the unit (1).MD"})
                self.assertEqual(self.faults(good), "")
                said, in_order = run(listing(good))
                self.assertTrue(in_order, said)
                for unit, words in (("a.txt", "its manual's unit path is not one to two hundred plain characters ending in .md"),
                                    (5, "its manual's unit path is not one to two hundred plain characters ending in .md"),
                                    ("x" * 198 + ".md", "its manual's unit path is not one to two hundred"),
                                    ("../a.md", "its manual's unit path is not a plain path inside the repository"),
                                    ("a//b.md", "its manual's unit path is not a plain path inside the repository")):
                    with self.subTest(unit=unit):
                        said, in_order = run(listing(made(data, manual={"path": "manual.md", "unit": unit})))
                        self.assertFalse(in_order, said)
                        self.assertIn(words, said)
                for manual in ({"unit": "manual-unit.md"}, {"path": "manual.md", "unit": "u.md", "more": "x"}):
                    with self.subTest(manual=manual):
                        said, in_order = run(listing(made(data, manual=manual)))
                        self.assertFalse(in_order, said)
                        self.assertIn("its manual is not a path alone, or a path and a unit", said)

    def test_a_manual_for_the_unit_is_read_where_the_path_is_and_held_to_the_same_rules(self):
        data = pack(version=2)
        entry = entry_for(data, manual={"path": "the manual.md", "unit": "docs/unit.md"})
        asked = []

        def get(url):
            asked.append(url)
            return MANUAL_TEXT if url.endswith(".md") else data
        said, in_order = run(listing(entry), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertIn("its file held, its manual held, its unit manual held", said)
        self.assertEqual(asked[1:], ["https://raw.githubusercontent.com/someone/some-pack/HEAD/the%20manual.md",
                                     "https://raw.githubusercontent.com/someone/some-pack/HEAD/docs/unit.md"])
        self.assertEqual(check.manual_link(entry, "unit"), asked[2])
        too_many = b"".join(b"![%d](shots/%d.png)\n\n" % (n, n) for n in range(13))
        for text, words in ((b"\xc3", "its unit manual file is not text in UTF-8"),
                            (too_many, "its unit manual file names 13 pictures, and a manual names at most 12"),
                            (b" " * (check.MANUAL_LARGEST + 1), "its unit manual file has 65537 bytes")):
            with self.subTest(words=words):
                said, in_order = run(listing(entry), download=True,
                                     get=lambda url, t=text: t if url.endswith("unit.md") else MANUAL_TEXT if url.endswith(".md") else data)
                self.assertFalse(in_order, said)
                self.assertIn("REFUSED: tester: " + words, said)
                self.assertNotIn("its manual file", said)

        def lost(url):
            if url.endswith("unit.md"):
                raise OSError("nobody home")
            return MANUAL_TEXT if url.endswith(".md") else data
        said, in_order = run(listing(entry), download=True, get=lost)
        self.assertFalse(in_order, said)
        self.assertIn("its unit manual could not be downloaded from https://raw.githubusercontent.com/someone/some-pack/HEAD/docs/unit.md", said)

    def test_the_join_carries_it_unchanged(self):
        entry = entry_for(pack(), manual=dict(MANUAL))
        joined, faults = check.join(files_of(listing(entry)))
        self.assertEqual(faults, [])
        self.assertEqual(next(e for e in joined["packs"] if e["id"] == "tester")["manual"], MANUAL)
        self.assertEqual(json.loads(check.joined_text(joined))["packs"][1]["manual"], MANUAL)



class TheNoteOfARetiredPack(unittest.TestCase):
    """`note`: one sentence on a retired entry, which the install page shows to an owner who still has the pack."""

    def test_only_a_retired_entry_has_a_note_of_one_plain_line(self):
        entry = dict(reserved("later"), status="retired", note="Retired. Its effects are in wagons.")
        said, in_order = run(listing(entry))
        self.assertTrue(in_order, said)
        for note in ("", "x" * 141, "two\nlines", 5):
            with self.subTest(note=note):
                said, in_order = run(listing(dict(entry, note=note)))
                self.assertFalse(in_order, said)
                self.assertIn("its note is not one line", said)
        said, in_order = run(listing(dict(reserved("later"), note="soon")))
        self.assertFalse(in_order, said)
        self.assertIn("only a retired entry has a note", said)


class AFollowedEntry(unittest.TestCase):
    """An entry that follows a branch of its author's repository: the install page reads its file at the head of the
    branch each time it opens, so a new version needs no pull request."""

    def refused(self, entry, words):
        said, in_order = run(listing(entry))
        self.assertFalse(in_order, said)
        self.assertIn(words, said)

    def test_it_names_its_branch_and_what_the_file_may_ask_for(self):
        entry = followed_for(pack())
        self.assertEqual(sorted(entry), sorted(check.ALWAYS + ("repository", "path", "follow", "version", "firmware", "needs", "folders")))
        said, in_order = run(listing(entry))
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, follows main)", said)
        for key in ("repository", "path", "version", "firmware", "needs", "folders"):
            with self.subTest(lacks=key):
                self.refused({k: v for k, v in entry.items() if k != key}, "it lacks %s" % key)
        said, in_order = run(listing(dict(entry, status="retired")))
        self.assertTrue(in_order, said)

    def test_it_names_nothing_of_a_pinned_file(self):
        for key, value in (("commit", COMMIT), ("sha256", "0" * 64), ("bytes", 1000), ("places", 0), ("level", 3), ("offers_level", 3)):
            with self.subTest(names=key):
                self.refused(dict(followed_for(pack()), **{key: value}), "a followed entry names no %s" % key)

    def test_only_a_listed_or_a_retired_entry_follows_a_branch(self):
        reserved = {"id": "later", "author": "someone", "status": "reserved", "categories": ["tools"], "description": "Held.", "follow": "main"}
        self.refused(reserved, "only a listed or a retired entry follows a branch")
        bundled = dict(followed_for(pack(), path="builder/tester.pack"), status="bundled")
        del bundled["repository"]
        self.refused(bundled, "only a listed or a retired entry follows a branch")

    def test_the_form_of_a_branch_s_name(self):
        for good in ("main", "release-1.x", "v2_0", "_x", "9", "a" * 100, "lock"):
            with self.subTest(follow=good):
                self.assertEqual(check.entry_faults(followed_for(pack(), follow=good), {"tools": "tools"}, FIRMWARES), [])
        for bad in ("", ".hidden", "-x", "a..b", "ends.", "x.lock", "a/b", "refs/heads/main", "a" * 101, "two words", "é", 5, None, ["main"]):
            with self.subTest(follow=bad):
                self.refused(followed_for(pack(), follow=bad), "its follow is not a branch's name")

    def test_its_link_is_the_head_of_its_branch(self):
        entry = followed_for(pack(), path="packs/two words.pack", follow="v2.x")
        self.assertEqual(check.raw_link(entry), "https://raw.githubusercontent.com/someone/some-pack/refs/heads/v2.x/packs/two%20words.pack")
        self.assertEqual(check.raw_link(entry_for(pack())), "https://raw.githubusercontent.com/someone/some-pack/%s/build/tester.pack" % COMMIT)


class AFollowedFile(unittest.TestCase):
    """The file at the head of a followed entry's branch, held as the install page holds it before it offers it."""

    def fetched(self, data, entry, *others):
        asked = []

        def get(url):
            asked.append(url)
            return data
        said, in_order = run(listing(entry, *others), download=True, get=get)
        self.assertEqual(asked, [check.raw_link(entry)])
        return said, in_order

    def refused(self, data, entry, words, *others):
        said, in_order = self.fetched(data, entry, *others)
        self.assertFalse(in_order, said)
        self.assertIn(words, said)

    def test_a_file_that_keeps_to_its_entry_is_offered(self):
        data = card_pack(version=7)
        said, in_order = self.fetched(data, followed_for(data, version=5, folders=[{"name": "notes", "place": "notes"}]))
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, follows main, its file held)", said)

    def test_1_at_most_2_mb(self):
        data = pack()
        large = data + bytes(check.LARGEST + 1 - len(data))
        self.refused(large, followed_for(data), "the file has 2097153 bytes, and a pack has at most 2097152")

    def test_2_a_pack_of_format_3_whose_header_is_its_file_s(self):
        data = pack()
        entry = followed_for(data)
        broken = bytearray(data)
        broken[-1] ^= 1
        for other, words in ((b"no pack at all, " * 8, "the file is no pack the loader takes: Not a pack file"),
                             (data + bytes(4), "the file is no pack the loader takes: The header's sizes do not fit the file"),
                             (bytes(broken), "the file is no pack the loader takes: The checksum"),
                             (pb.make(bytes(64), pb.ROOM_START, 64, 0, "tester", OS_173), "the file is a pack of format 1, which the loader no longer takes")):
            with self.subTest(words=words):
                self.refused(other, entry, words)

    def test_3_its_name_is_the_entry_s_id(self):
        self.refused(pack(name="other"), followed_for(pack()), 'the file\'s name is "other", the entry\'s id is "tester"')

    def test_4_it_is_built_for_the_entry_s_firmware(self):
        self.refused(pack(target_os=0x12345678), followed_for(pack()),
                     "the file's firmware is one this repository has no profile for (0x12345678), the entry says 1.7.3")

    def test_5_its_version_is_the_entry_s_at_the_least(self):
        self.refused(pack(version=4), followed_for(pack(), version=5), "the file's version is 4, the listing takes 5 or higher")
        for version in (5, 6):
            with self.subTest(version=version):
                said, in_order = self.fetched(pack(version=version), followed_for(pack(), version=5))
                self.assertTrue(in_order, said)

    def test_6_it_needs_no_pack_its_entry_does_not_name(self):
        data = pack(works=[("base", 2, True), ("other", 1, False)])
        self.refused(data, followed_for(data), 'the file needs "base", which the entry\'s needs do not name')
        said, in_order = self.fetched(data, followed_for(data, needs=["base"]))
        self.assertTrue(in_order, said)

    def test_7_it_needs_no_level_the_listed_base_does_not_offer(self):
        data = pack(imports=[("op1f_level_4", True)])
        self.refused(data, followed_for(data), "the file needs level 4 of the base, and the listing's base offers 3")
        for imports in ([("op1f_level_3", True)], [("op1f_level_9", False)]):     # an optional name is no need
            with self.subTest(imports=imports):
                data = pack(imports=imports)
                said, in_order = self.fetched(data, followed_for(data))
                self.assertTrue(in_order, said)

    def test_2_a_name_longer_than_the_page_takes_is_refused_before_the_file_is_read(self):
        data = pack(imports=[("a" * (check.NAME_MOST + 1), True)] * 50)        # one long name mentioned many times
        self.refused(data, followed_for(data), "a name in its lists is longer than %d characters" % check.NAME_MOST)
        data = pack(imports=[("a" * check.NAME_MOST, False)])
        said, in_order = self.fetched(data, followed_for(data))
        self.assertTrue(in_order, said)

    def test_8_a_list_of_folders_outside_the_body_is_refused(self):
        data = card_pack(folders_at=pb.ROOM_START - pb.FOLDER.size)
        self.refused(data, followed_for(data, folders=[{"name": "notes", "place": "notes"}]),
                     "the file's card lists folders that cannot be read: its list does not lie in its body")

    def test_8_its_card_asks_for_no_folder_its_entry_does_not_name(self):
        data = card_pack(folders=[("notes", "notes"), ("more", "kept")])
        entry = followed_for(data, folders=[{"name": "notes", "place": "notes"}])
        self.refused(data, entry, 'the file\'s card asks for the folder {"name": "more", "place": "kept"}, which the entry\'s folders do not name')
        self.refused(data, dict(entry, folders=[{"name": "notes", "place": "notes"}, {"name": "more", "place": "more"}]),
                     '{"name": "more", "place": "kept"}')
        said, in_order = self.fetched(data, dict(entry, folders=[{"name": "more", "place": "kept"}, {"name": "notes", "place": "notes"},
                                                                 {"name": "spare", "place": "spare"}]))
        self.assertTrue(in_order, said)

    def test_its_card_is_held_as_a_pinned_file_s(self):
        data = card_pack(card_version=1, folders=())
        self.refused(data, followed_for(data), "its card: its version is not the pack's, 2")

    def test_what_cannot_be_read_in_it_is_a_fault_never_a_stop(self):
        data = card_pack(folders_at=pb.ROOM_START + 4096)                 # a list of folders outside the body
        entry = followed_for(data, folders=[{"name": "notes", "place": "notes"}])
        self.refused(data, entry, "the file's card lists folders that cannot be read")
        self.refused(data, entry, "its card cannot be read")

    def test_a_file_in_the_folders_given_is_held_the_same_way(self):
        data = pack(version=4)
        with tempfile.TemporaryDirectory() as folder:
            with open(os.path.join(folder, "tester.pack"), "wb") as f:
                f.write(data)
            said, in_order = run(listing(followed_for(data, version=5)), folders=[folder])
            self.assertFalse(in_order)
            self.assertIn("the file's version is 4, the listing takes 5 or higher", said)
            said, in_order = run(listing(followed_for(data, version=4)), folders=[folder])
            self.assertTrue(in_order, said)
            self.assertIn("ok: tester (listed, follows main, its file held)", said)

    def test_a_retired_followed_entry_is_not_downloaded(self):
        def get(url):
            raise AssertionError("asked for %s" % url)
        said, in_order = run(listing(dict(followed_for(pack()), status="retired")), download=True, get=get)
        self.assertTrue(in_order, said)


def places_pack(lists=((("tape.svg",), False), (("signalflow.svg",), True)), level=6, name="tester", version=2):
    """A pack file with a card of `level` whose asks are asks of places, each (its pictures' names, whether it gives
    way), as the base reads them: by default a firm one and then one that gives way."""
    link, at = pb.ROOM_START, 4
    asks = at + pb.CARD_4_BYTES
    size = pb.TABLE_BYTES_6[5]
    tables = asks + pb.ASK.size * len(lists)
    end = tables + size * len(lists)                            # where the next list of names goes
    body = bytearray(end + sum(pb.PLACE_NAME * len(names) for names, _gives in lists))
    pb.CARD_4.pack_into(body, at, pb.CARD_MARK, pb.CARD_4_BYTES, level, version, name.encode("ascii"), 0, 0, 0, 0, 0, 0,
                        link + asks, len(lists))
    places = [(at + pb.CARD_3_BYTES, pb.KIND_WORD, None, link + asks)]
    for number, (names, gives) in enumerate(lists):
        table = tables + size * number
        pb.ASK.pack_into(body, asks + pb.ASK.size * number, 5, size, link + table)
        pb.KIND_HEAD.pack_into(body, table, size, b"list%d" % number, pb.PLACES_GIVES_WAY if gives else 0, 0)
        struct.pack_into("<2I", body, table + pb.KIND_HEAD.size, len(names), link + end)
        for n, picture in enumerate(names):
            body[end + pb.PLACE_NAME * n:end + pb.PLACE_NAME * n + len(picture)] = picture.encode("ascii")
        places += [(asks + pb.ASK.size * number + 8, pb.KIND_WORD, None, link + table), (table + 32, pb.KIND_WORD, None, link + end)]
        end += pb.PLACE_NAME * len(names)
    return pb.make3(bytes(body), link, len(body), 0, name, OS_173, (link, link), version=version,
                    imports=[("op1f_level_%d" % level, True)], places=places, card_place=at, no_table=True)


def versioned_base(version, level=6, firmware="1.7.3"):
    """A base of that version held to its form, whose file is not at hand: its entry says what its file would."""
    return dict(base_entry(level), sha256="0" * 64, bytes=1000, version=version, firmware=firmware, places=0, needs=[], folders=[])


class ABaseOfTheVersionACardNeeds(unittest.TestCase):
    """What a card asks that a base serves only from one of its versions on (BASE_SINCE): places that give way, which
    base 31 serves and bases 24 to 30 leave aside."""

    SAID = ("REFUSED: tester: the file's card asks for places that give way, which the base serves from its version 31, "
            "and the listing's base for 1.7.3 is version 30")

    def held(self, data, entry, *bases):
        with tempfile.TemporaryDirectory() as folder:
            with open(os.path.join(folder, os.path.basename(entry["path"])), "wb") as f:
                f.write(data)
            return run(dict(listing(), packs=list(bases) + [entry]), folders=[folder])

    def test_the_file_is_read_as_its_card_asks(self):
        self.assertTrue(check.gives_way(places_pack()))
        self.assertEqual(check.base_needed(places_pack()), (31, "places that give way"))
        self.assertTrue(check.gives_way(places_pack(lists=((("signalflow.svg",), True),))))
        for data in (places_pack(lists=((("tape.svg",), False),)), card_pack(), pack()):
            self.assertFalse(check.gives_way(data))
            self.assertIsNone(check.base_needed(data))

    def test_a_pack_that_gives_way_is_listed_beside_base_31_or_later(self):
        data = places_pack()
        entry = entry_for(data, level=6)
        said, in_order = self.held(data, entry, versioned_base(30))
        self.assertFalse(in_order, said)
        self.assertIn(self.SAID, said)
        for version in (31, 32):
            with self.subTest(version=version):
                said, in_order = self.held(data, entry, versioned_base(version))
                self.assertTrue(in_order, said)
                self.assertIn("ok: tester (listed, its file held)", said)

    def test_a_pack_with_firm_places_only_is_listed_beside_any_base(self):
        data = places_pack(lists=((("tape.svg",), False),))
        said, in_order = self.held(data, entry_for(data, level=6), versioned_base(24))
        self.assertTrue(in_order, said)

    def test_a_listing_whose_base_has_no_file_has_no_version(self):
        data = places_pack()
        said, in_order = self.held(data, entry_for(data, level=6), base_entry(6))
        self.assertFalse(in_order, said)
        self.assertIn("and the listing's base for 1.7.3 is none with a file", said)

    def test_the_base_of_the_pack_s_own_firmware_counts_and_no_retired_one(self):
        bases = [versioned_base(31, firmware="1.7.0"), versioned_base(30), dict(versioned_base(32), status="retired")]
        self.assertEqual(check.base_version(bases, (), "1.7.3"), 30)
        self.assertEqual(check.base_version(bases, (), "1.7.0"), 31)
        self.assertEqual(check.base_version(bases, (1,), "1.7.3"), 0)          # an entry out of form is no base

    def test_a_followed_file_that_gives_way_is_held_so_too(self):
        data = places_pack()
        entry = followed_for(data)
        for version, in_order_then in ((30, False), (31, True)):
            with self.subTest(version=version):
                said, in_order = run(dict(listing(), packs=[versioned_base(version), entry]), download=True, get=lambda url: data)
                self.assertEqual(in_order, in_order_then, said)
                if not in_order_then:
                    self.assertIn(self.SAID, said)


def options_pack(level=6, name="tester", version=2, with_places=False):
    """A pack file with a card of `level` whose ask is an ask of options (the pack's settings, base 32) with one switch
    shown in KEYBOARD, as the base reads it; with `with_places`, a firm ask of places and one that gives way before it."""
    link, at = pb.ROOM_START, 4
    lists = ((("tape.svg",), False), (("signalflow.svg",), True)) if with_places else ()
    count = len(lists) + 1
    asks = at + pb.CARD_4_BYTES
    places_size, size = pb.TABLE_BYTES_6[5], pb.TABLE_BYTES_6[pb.OPTIONS]
    tables = asks + pb.ASK.size * count
    table = tables + places_size * len(lists)                   # the options' table, behind those of places
    end = table + size                                          # where the lists of names go
    body = bytearray(end + sum(pb.PLACE_NAME * len(names) for names, _gives in lists))
    pb.CARD_4.pack_into(body, at, pb.CARD_MARK, pb.CARD_4_BYTES, level, version, name.encode("ascii"), 0, 0, 0, 0, 0, 0,
                        link + asks, count)
    places = [(at + pb.CARD_3_BYTES, pb.KIND_WORD, None, link + asks)]
    for number, (names, gives) in enumerate(lists):
        place = tables + places_size * number
        pb.ASK.pack_into(body, asks + pb.ASK.size * number, 5, places_size, link + place)
        pb.KIND_HEAD.pack_into(body, place, places_size, b"list%d" % number, pb.PLACES_GIVES_WAY if gives else 0, 0)
        struct.pack_into("<2I", body, place + pb.KIND_HEAD.size, len(names), link + end)
        for n, picture in enumerate(names):
            body[end + pb.PLACE_NAME * n:end + pb.PLACE_NAME * n + len(picture)] = picture.encode("ascii")
        places += [(asks + pb.ASK.size * number + 8, pb.KIND_WORD, None, link + place), (place + 32, pb.KIND_WORD, None, link + end)]
        end += pb.PLACE_NAME * len(names)
    ask = asks + pb.ASK.size * len(lists)
    pb.ASK.pack_into(body, ask, pb.OPTIONS, size, link + table)
    pb.KIND_HEAD.pack_into(body, table, size, b"mine", 0, 0)
    struct.pack_into("<2I", body, table + pb.KIND_HEAD.size, 0, 1)             # no `changed`, one option
    option = table + pb.KIND_HEAD.size + 8
    body[option:option + 3] = b"dot"
    body[option + 16:option + 20] = bytes((pb.OPTION_SWITCH, 2, 0, pb.OPTION_CATEGORY["keyboard"] << 4))   # a switch, off at first, in KEYBOARD
    places.append((ask + 8, pb.KIND_WORD, None, link + table))
    return pb.make3(bytes(body), link, len(body), 0, name, OS_173, (link, link), version=version,
                    imports=[("op1f_level_%d" % level, True)], places=places, card_place=at, no_table=True)


class ABaseOfVersion32ForOptions(unittest.TestCase):
    """The second row of BASE_SINCE: a card that asks for options, the pack's settings in the unit's settings, which
    base 32 serves and bases before it leave aside (with their line for a kind they do not know)."""

    SAID = ("REFUSED: tester: the file's card asks for options, which the base serves from its version 32, "
            "and the listing's base for 1.7.3 is version %d")

    held = ABaseOfTheVersionACardNeeds.held

    def test_the_file_is_read_as_its_card_asks(self):
        data = options_pack()
        tables = pb.ask_tables(data)
        self.assertEqual([(kind, wrong) for kind, _size, _what, _ask, wrong in tables], [(pb.OPTIONS, None)])   # an ask in order
        self.assertTrue(check.asks_options(data))
        self.assertEqual(check.base_needed(data), (32, "options"))
        self.assertEqual(check.base_needed(options_pack(with_places=True)), (32, "options"))      # the later of the two bases asked for
        for data in (places_pack(), places_pack(lists=((("tape.svg",), False),)), card_pack(), pack()):
            self.assertFalse(check.asks_options(data))

    def test_a_pack_that_asks_for_options_is_listed_beside_base_32_or_later(self):
        data = options_pack()
        entry = entry_for(data, level=6)
        for version in (30, 31):
            with self.subTest(version=version):
                said, in_order = self.held(data, entry, versioned_base(version))
                self.assertFalse(in_order, said)
                self.assertIn(self.SAID % version, said)
        for version in (32, 33):
            with self.subTest(version=version):
                said, in_order = self.held(data, entry, versioned_base(version))
                self.assertTrue(in_order, said)
                self.assertIn("ok: tester (listed, its file held)", said)

    def test_a_followed_file_that_asks_for_options_is_held_so_too(self):
        data = options_pack()
        entry = followed_for(data)
        for version, in_order_then in ((31, False), (32, True)):
            with self.subTest(version=version):
                said, in_order = run(dict(listing(), packs=[versioned_base(version), entry]), download=True, get=lambda url: data)
                self.assertEqual(in_order, in_order_then, said)
                if not in_order_then:
                    self.assertIn(self.SAID % version, said)


def stage_pack(name="tester", version=2, cycles=40000, point="master_out", memory_bytes=1048576, pad=0, imports=()):
    """A pack file made up for the tests, with a card of level 6 whose asks are a memory ask and a stage that needs it,
    as the base reads them; the stage's process four bytes of zeros in the pack's own body, then `pad` bytes of zeros,
    and `imports` among the names it needs."""
    link, at = pb.ROOM_START, 4
    asks = at + pb.CARD_4_BYTES
    memory_size, stage_size = pb.TABLE_BYTES_6[4], pb.TABLE_BYTES_6[3]
    memory = asks + pb.ASK.size * 2                             # the memory ask's table, then the stage's, then its process
    stage = memory + memory_size
    process = stage + stage_size
    body = bytearray(process + 4 + pad)
    pb.CARD_4.pack_into(body, at, pb.CARD_MARK, pb.CARD_4_BYTES, 6, version, name.encode("ascii"), 0, 0, 0, 0, 0, 0, link + asks, 2)
    pb.ASK.pack_into(body, asks, 4, memory_size, link + memory)
    pb.KIND_HEAD.pack_into(body, memory, memory_size, b"lines", 0, 0)
    struct.pack_into("<2I", body, memory + pb.KIND_HEAD.size, memory_bytes, 4)
    pb.ASK.pack_into(body, asks + pb.ASK.size, 3, stage_size, link + stage)
    pb.KIND_HEAD.pack_into(body, stage, stage_size, b"dub", 0, 0)
    struct.pack_into("<4I", body, stage + pb.KIND_HEAD.size, pb.STAGE_POINTS[point], cycles, 1, link + process)   # the memory of ask 1
    places = [(at + pb.CARD_3_BYTES, pb.KIND_WORD, None, link + asks), (asks + 8, pb.KIND_WORD, None, link + memory),
              (asks + pb.ASK.size + 8, pb.KIND_WORD, None, link + stage), (stage + 40, pb.KIND_WORD, None, link + process)]
    return pb.make3(bytes(body), link, len(body), 0, name, OS_173, (link, link), version=version,
                    imports=[("op1f_level_6", True)] + list(imports), places=places, card_place=at, no_table=True)


class WhatAPackDeclares(unittest.TestCase):
    """The check prints what a file it reads declares of the unit's processor and memory, one line of information an
    entry: never a fault, and never a change of the check's answer."""

    held = ABaseOfTheVersionACardNeeds.held

    def test_a_read_file_s_cycles_and_memory_are_printed_and_change_no_answer(self):
        data = stage_pack()
        self.assertEqual([wrong for _kind, _size, _what, _ask, wrong in pb.ask_tables(data)], [None, None])   # asks in order
        told = "memory 'lines' 1048576 bytes; stage 'dub' 40000 cycles a block"
        self.assertEqual(check.declared(data), told)
        self.assertEqual(check.declared(stage_pack(point="instrument", cycles=9000)),
                         "memory 'lines' 1048576 bytes; stage 'dub' 9000 cycles a block, counted twice (the synth and the drum)")
        for nothing in (pack(), card_pack(), places_pack(), options_pack(), b"no pack at all"):
            self.assertIsNone(check.declared(nothing))
        line = check.DECLARES % ("tester", told)
        right = entry_for(data, level=6)
        for entry, in_order_then in ((right, True), (dict(right, version=3), False)):     # in order, and refused for its version
            with self.subTest(in_order=in_order_then):
                said, in_order = self.held(data, entry, base_entry(6))
                self.assertEqual(in_order, in_order_then, said)
                self.assertIn(line, said.splitlines())
                with mock.patch.object(check, "declared", return_value=None):
                    said_without, in_order_without = self.held(data, entry, base_entry(6))
                self.assertEqual(in_order_without, in_order)
                self.assertEqual([said_line for said_line in said.splitlines() if said_line != line], said_without.splitlines())
        said, in_order = run(dict(listing(), packs=[base_entry(6), right]))     # its file not read: no line
        self.assertTrue(in_order, said)
        self.assertNotIn("info:", said)

    def test_a_file_too_large_with_a_long_name_or_not_the_entry_s_is_not_read_and_the_answer_stays(self):
        told = check.declared(stage_pack())
        large = stage_pack(pad=check.LARGEST)
        long = stage_pack(imports=[("a" * (check.NAME_MOST + 1), False)] * 50)       # one long name mentioned many times
        for data, words in ((large, "the file has %d bytes, and a pack has at most %d" % (len(large), check.LARGEST)),
                            (long, "a name in its lists is longer than %d characters" % check.NAME_MOST)):
            with self.subTest(words=words):
                with mock.patch.object(check, "LARGEST", 2 * len(large)), mock.patch.object(check, "NAME_MOST", 2 * check.NAME_MOST):
                    self.assertEqual(check.declared(data), told)        # a card that declares: only the guard leaves it unread
                self.assertIsNone(check.declared(data))
                listed = dict(listing(), packs=[base_entry(6), followed_for(data)])
                said, in_order = run(listed, download=True, get=lambda url: data)
                with mock.patch.object(check, "declared", return_value=None):          # the answer without the line
                    self.assertEqual(run(listed, download=True, get=lambda url: data), (said, in_order))
                self.assertFalse(in_order, said)
                self.assertIn("REFUSED: tester: ", said)
                self.assertIn(words, said)
                self.assertNotIn("info:", said)
        other = stage_pack(cycles=9000)                                 # a pinned entry's file of another SHA-256: not the entry's
        said, in_order = self.held(other, dict(entry_for(stage_pack(), level=6), path="build/tester.pack"), base_entry(6))
        self.assertFalse(in_order, said)
        self.assertIn("the file's SHA-256 is %s, not the entry's" % hashlib.sha256(other).hexdigest(), said)
        self.assertNotIn("info:", said)


def effect_pack(name="tester", version=2, wagons=False, layer=False, effects=None, imports=()):
    """A pack file made up for the tests, with a card of level 8 whose one ask is an effect 'smear', as the base reads
    it: on delay with one value, declaring wagons or not, or a layer (the pack needs op1f_layer_1); its process four
    bytes of zeros in the pack's own body. With `effects`, [(name, wagons)], an effect ask each, in that order; and
    `imports` among the names it needs."""
    extra = list(imports)
    link, at = pb.ROOM_START, 4
    effects = effects or [("smear", wagons)]
    said = []
    for effect, declares in effects:
        ask = {"kind": "effect", "name": effect, "process": "smear_process", "cycles": 2000}
        ask.update({"layer": True} if layer else
                   {"rides": "delay", "params": [{"name": "k", "low": 0, "high": 10, "start": 1}], "wagons": declares})
        said.append(ask)
    helds = pb.asks_of_card_6(said, 8)
    sizes = [pb.table_bytes_of(held) for held in helds]
    asks = at + pb.CARD_4_BYTES
    tables = [asks + pb.ASK.size * len(helds) + sum(sizes[:number]) for number in range(len(helds))]   # the tables, then the process
    process = tables[-1] + sizes[-1]
    body = bytearray(process + 4)
    pb.CARD_4.pack_into(body, at, pb.CARD_MARK, pb.CARD_4_BYTES, 8, version, name.encode("ascii"), 0, 0, 0, 0, 0, 0, link + asks,
                        len(helds))
    places = [(at + pb.CARD_3_BYTES, pb.KIND_WORD, None, link + asks)]
    for number, (held, size, table) in enumerate(zip(helds, sizes, tables)):
        pb.ASK.pack_into(body, asks + pb.ASK.size * number, 7, size, link + table)
        words = pb.ask_table_words(held, lambda symbol: link + process)
        raw = pb.KIND_HEAD.pack(size, held[1].encode("ascii"), held[2], 0) + b"".join(
            word if isinstance(word, bytes) else struct.pack("<I", word) for word in words)
        assert len(raw) == size, (len(raw), size)
        body[table:table + size] = raw
        places += [(asks + pb.ASK.size * number + 8, pb.KIND_WORD, None, link + table), (table + 56, pb.KIND_WORD, None, link + process)]
    imports = [("op1f_level_8", True)] + ([(pb.LAYER_MARK, True)] if layer else []) + extra
    return pb.make3(bytes(body), link, len(body), 0, name, OS_173, (link, link), version=version, imports=imports,
                    places=places, card_place=at, no_table=True)


class EveryNewEffectOnWagons(unittest.TestCase):
    """Every new effect listed runs on a host's wagons: a pack listed for the first time declares "wagons": true on each
    of its effects but a layer, and a new version of a listed pack (or a new name's, against its former entry) keeps
    them where its file listed before declared them and declares them on an effect that file did not have. Held
    against the listing before the change; an entry that names the same file is never refused for it, a pack whose
    effects never declared them keeps its new versions, and what cannot be held is said, not refused."""

    NO = "REFUSED: tester: " + check.NO_WAGONS % "smear"
    DROPPED = "REFUSED: tester: " + check.DROPPED_WAGONS % "smear"
    OTHER = "fedcba9876543210fedcba9876543210fedcba98"

    def held(self, entries, before_entries, served=None, **options):
        """The listing of a base of level 8 and `entries`, held against the one before (the base and `before_entries`),
        each file downloaded from `served`, {link: bytes}: (what the check says, whether in order)."""
        before = dict(listing(), packs=[base_entry(8)] + list(before_entries))
        if served is not None:
            options.update(download=True, get=lambda url: served[url])
        return run(dict(listing(), packs=[base_entry(8)] + list(entries)), before=before, **options)

    def test_the_file_is_read_as_its_card_asks(self):
        two = effect_pack(effects=[("smear", False), ("blur", True)])
        for data, found in ((effect_pack(), {"smear": False}), (effect_pack(wagons=True), {"smear": True}),
                            (effect_pack(layer=True), {}), (pack(), {}), (stage_pack(), {}), (two, {"smear": False, "blur": True}),
                            (b"no pack at all", None)):
            with self.subTest(found=found):
                self.assertEqual(check.effect_wagons(data), found)
        for data in (effect_pack(), effect_pack(wagons=True), effect_pack(layer=True), two):
            self.assertEqual(pb.card_faults(data), [])
            self.assertEqual({table[4] for table in pb.ask_tables(data)}, {None})

    def test_a_new_entry_s_effects_declare_wagons_but_a_layer_s(self):
        for data, in_order_then in ((effect_pack(), False), (effect_pack(wagons=True), True), (effect_pack(layer=True), True)):
            for entry in (entry_for(data, level=8), followed_for(data)):
                with self.subTest(wagons=check.effect_wagons(data), follows=check.FOLLOW in entry):
                    said, in_order = self.held([entry], [], {check.raw_link(entry): data})
                    self.assertEqual(in_order, in_order_then, said)
                    self.assertEqual(self.NO in said.splitlines(), not in_order_then, said)
                    if in_order_then:
                        self.assertIn("ok: tester (listed", said)

    def test_a_reserved_entry_listed_at_last_is_a_new_listing(self):
        data = effect_pack()
        entry = entry_for(data, level=8)
        said, in_order = self.held([entry], [reserved("tester")], {check.raw_link(entry): data})
        self.assertFalse(in_order, said)
        self.assertIn(self.NO, said)

    def test_a_new_name_is_held_against_its_former_entry(self):
        for was, now, in_order_then, words in (
                ([("smear", False)], [("smear", False)], True, None),                           # an old effect, renamed: kept
                ([("smear", True)], [("smear", False)], False, check.DROPPED_WAGONS % "smear"),
                ([("smear", False)], [("smear", False), ("blur", False)], False, check.NO_WAGONS % "blur"),
                ([("smear", False)], [("smear", False), ("blur", True)], True, None)):
            with self.subTest(was=was, now=now):
                old_data, new_data = effect_pack(name="old name", effects=was), effect_pack(name="new name", effects=now)
                old = entry_for(old_data, level=8)
                renamed = entry_for(new_data, level=8, formerly="old name", commit=self.OTHER)
                for former in (old, dict(old, status="retired")):              # renamed now, or retired before the change
                    said, in_order = self.held([dict(old, status="retired"), renamed], [former],
                                               {check.raw_link(old): old_data, check.raw_link(renamed): new_data})
                    self.assertEqual(in_order, in_order_then, said)
                    if words:
                        self.assertIn("REFUSED: new name: " + words, said)
                    else:
                        self.assertIn("ok: new name (listed, its file held)", said)
                    self.assertNotIn("not held", said)

    def test_an_entry_that_names_the_same_file_is_never_refused_for_it(self):
        data = effect_pack()
        entry = entry_for(data, level=8)
        said, in_order = self.held([entry], [entry], {})               # not downloaded: it did not change
        self.assertTrue(in_order, said)
        with tempfile.TemporaryDirectory() as folder:                   # held to its file, which it named before
            with open(os.path.join(folder, "tester.pack"), "wb") as f:
                f.write(data)
            said, in_order = self.held([entry], [entry], folders=[folder])
            self.assertTrue(in_order, said)
            self.assertIn("ok: tester (listed, its file held)", said)
            said, in_order = self.held([dict(entry, picture={"path": "p.png", "sha256": "0" * 64, "bytes": 10})], [entry], folders=[folder])
            self.assertNotIn("wagons", said)                            # another picture, the same file
            said, in_order = run(dict(listing(), packs=[base_entry(8), entry]), folders=[folder])     # no listing before
            self.assertTrue(in_order, said)

    def test_a_new_version_keeps_the_wagons_its_file_listed_before_declared(self):
        for was, now, in_order_then in ((False, False, True), (True, False, False), (True, True, True), (False, True, True)):
            with self.subTest(was=was, now=now):
                old_data, new_data = effect_pack(wagons=was), effect_pack(version=3, wagons=now)
                old = entry_for(old_data, level=8)
                new = entry_for(new_data, level=8, commit=self.OTHER)
                said, in_order = self.held([new], [old], {check.raw_link(old): old_data, check.raw_link(new): new_data})
                self.assertEqual(in_order, in_order_then, said)
                self.assertEqual(self.DROPPED in said.splitlines(), not in_order_then, said)
                self.assertNotIn(self.NO, said)

    def test_a_followed_entry_on_another_branch_keeps_them_too(self):
        old_data, new_data = effect_pack(wagons=True), effect_pack(version=3)
        old = followed_for(old_data)
        for new, in_order_then in ((followed_for(new_data, follow="next", version=3), False),     # the file listed before: main's head
                                   (followed_for(new_data, version=3), True)):                     # the same branch: no other file to compare
            with self.subTest(follow=new["follow"]):
                said, in_order = self.held([new], [old], {check.raw_link(old): old_data, check.raw_link(new): new_data})
                self.assertEqual(in_order, in_order_then, said)
                self.assertEqual(self.DROPPED in said.splitlines(), not in_order_then, said)

    def test_a_new_version_s_new_effect_declares_wagons(self):
        old_data = effect_pack()                                        # 'smear', never with wagons
        old = entry_for(old_data, level=8)
        for now, in_order_then in (([("smear", False), ("blur", False)], False), ([("smear", False), ("blur", True)], True),
                                   ([("blur", False)], False), ([("blur", True)], True)):
            with self.subTest(now=now):
                new_data = effect_pack(version=3, effects=now)
                new = entry_for(new_data, level=8, commit=self.OTHER)
                said, in_order = self.held([new], [old], {check.raw_link(old): old_data, check.raw_link(new): new_data})
                self.assertEqual(in_order, in_order_then, said)
                self.assertEqual("REFUSED: tester: " + check.NO_WAGONS % "blur" in said.splitlines(), not in_order_then, said)
                self.assertNotIn(self.NO, said)                         # 'smear' was listed without them: kept so
                self.assertNotIn("not held", said)

    def test_a_new_file_whose_card_is_not_read_is_said_not_refused(self):
        data = effect_pack(imports=[("x" * (check.NAME_MOST + 1), False)])      # a name that would cost its reading dear
        self.assertIsNone(check.effect_wagons(data))
        said, in_order = self.held([entry_for(data, level=8)], [], {check.raw_link(entry_for(data)): data})
        self.assertTrue(in_order, said)                                  # pinned: no other check refuses it
        self.assertIn("ok: tester (listed, its file held, its wagons not held: its card's asks were not read: a name in its "
                      "lists is longer than %d characters)" % check.NAME_MOST, said)
        said, in_order = self.held([followed_for(data)], [], {check.raw_link(followed_for(data)): data})
        self.assertFalse(in_order, said)                                 # followed: its file's own faults refuse it, alone
        self.assertNotIn("not held", said)

    def test_a_file_listed_before_that_does_not_answer_is_said_not_refused(self):
        old = entry_for(effect_pack(wagons=True), level=8)
        new_data = effect_pack(version=3)
        new = entry_for(new_data, level=8, commit=self.OTHER)
        said, in_order = self.held([new], [old], {check.raw_link(new): new_data})
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, its file held, its wagons not held: its file listed before could not be downloaded "
                      "from %s" % check.raw_link(old), said)
        said, in_order = self.held([new], [old], {check.raw_link(new): new_data, check.raw_link(old): b"no pack at all"})
        self.assertTrue(in_order, said)
        self.assertIn("its wagons not held: its file listed before, from %s, could not be read" % check.raw_link(old), said)
        said, in_order = self.held([entry_for(effect_pack(version=3, wagons=True), level=8, commit=self.OTHER)], [old],
                                   {check.raw_link(new): effect_pack(version=3, wagons=True)})     # every effect declares them: nothing more read
        self.assertTrue(in_order, said)
        self.assertNotIn("not held", said)


class TheFormOfAnEntry(unittest.TestCase):
    def refused(self, entry, words):
        said, in_order = run(listing(entry))
        self.assertFalse(in_order, said)
        self.assertIn(words, said)

    def test_ids_that_cannot_name_a_file_or_fill_a_header_are_refused(self):
        for bad in ("a/b", "a:b", "ends ", " starts", ".dot", "dot.", "sixteen letters!", "", "tab\there", "é"):
            with self.subTest(id=bad):
                self.refused(entry_for(pack(), id=bad), "its id is not")
        for good in ("8 tracks", "fx train", "a", "x-1_y.z"):
            with self.subTest(id=good):
                self.assertEqual(check.entry_faults(entry_for(pack(), id=good), {"tools": "tools"}, FIRMWARES), [])

    def test_a_key_the_listing_does_not_know_is_refused(self):
        self.refused(entry_for(pack(), homepage="https://example.org"), "keys the listing does not know: homepage")

    def test_a_listed_entry_says_where_its_file_lies(self):
        entry = entry_for(pack())
        del entry["commit"]
        self.refused(entry, "it lacks commit")

    def test_a_reserved_entry_names_no_repository_or_commit(self):
        self.refused(entry_for(pack(), status="reserved"), "a reserved entry names no repository or commit")

    def test_a_reserved_entry_with_a_file_says_all_of_it(self):
        entry = {"id": "later", "author": "someone", "status": "reserved", "categories": ["tools"], "description": "Held for later.",
                 "sha256": "0" * 64}
        self.refused(entry, "it lacks bytes, version, firmware, places, needs, folders")
        del entry["sha256"]
        said, in_order = run(listing(entry))
        self.assertTrue(in_order, said)

    def test_the_fields_forms(self):
        for change, words in (({"categories": []}, "its categories are not"),
                              ({"categories": ["tools", "tools"]}, "its categories are not"),
                              ({"categories": ["tools", "library", "examples", "tools"]}, "its categories are not"),
                              ({"categories": ["sounds"]}, "its categories are not"),
                              ({"categories": [{"a": 1}]}, "its categories are not"),
                              ({"description": "two\nlines"}, "its description is not"),
                              ({"description": "x" * 141}, "its description is not"),
                              ({"author": "-someone"}, "its author is not"),
                              ({"repository": "https://gitlab.com/someone/pack"}, "its repository is not"),
                              ({"commit": "0123456"}, "its commit is not a full commit id"),
                              ({"path": "../out/x.pack"}, "its path is not a plain path"),
                              ({"path": "/x.pack"}, "its path is not a plain path"),
                              ({"path": "x.bin"}, "its path does not end in .pack"),
                              ({"path": "a\\x.pack"}, "its path is not a plain path"),
                              ({"sha256": "A" * 64}, "its sha256 is not"),
                              ({"bytes": True}, "its size is not"),
                              ({"bytes": 50}, "its size is not"),
                              ({"version": 0}, "its version is not"),
                              ({"firmware": "9.9.9"}, "its firmware is not one this repository has a profile for"),
                              ({"places": -1}, "its count of places is not"),
                              ({"needs": ["base", "base"]}, "what it needs is not"),
                              ({"level": 0}, "its level is not"),
                              ({"folders": [{"name": "a"}]}, "a folder is not a name and a place"),
                              ({"folders": [{"name": "a/b", "place": "a"}]}, "is not named as the base takes"),
                              ({"folders": [{"name": "f%d" % n, "place": "f%d" % n} for n in range(9)]}, "its folders are not a list"),
                              ({"status": "gone"}, "its status is not one of")):
            with self.subTest(change=change):
                self.refused(entry_for(pack(), **change), words)


class FilesForThePacksFolders(unittest.TestCase):
    CONTENT = b"sample data" * 10

    def item(self, **change):
        item = {"path": "felt.msb", "sha256": hashlib.sha256(self.CONTENT).hexdigest(), "bytes": len(self.CONTENT), "to": "felt/felt.msb"}
        item.update(change)
        return item

    def entry(self, *items, **change):
        return entry_for(pack(), folders=[{"name": "felt", "place": "felt"}], files=list(items), **change)

    def refused(self, entry, words):
        said, in_order = run(listing(entry))
        self.assertFalse(in_order, said)
        self.assertIn(words, said)

    def test_a_pinned_and_a_followed_entry_with_files_are_in_order(self):
        said, in_order = run(listing(self.entry(self.item())))
        self.assertTrue(in_order, said)
        data = pack()
        followed = followed_for(data, folders=[{"name": "felt", "place": "felt"}], files=[{"path": "felt.msb", "to": "felt/felt.msb"}])
        said, in_order = run(listing(followed))
        self.assertTrue(in_order, said)
        said, in_order = run(listing(self.entry()))                       # none is in order too
        self.assertTrue(in_order, said)

    def test_each_form_of_to(self):
        for to in ("felt", "f", "felt/", "felt//x.msb", "felt/a/b/c/d.msb", "other/x.msb", "felt/.x", "felt/ x", "felt/x.", "felt/x ",
                   "felt/x:y", "felt/x,y", "felt/é", "felt/" + "x" * 32, "felt/" + "x" * 35, "/felt/x"):
            with self.subTest(to=to):
                self.refused(self.entry(self.item(to=to)), "a file's `to`")
        self.refused(entry_for(pack(), folders=[{"name": "sixteen letters16", "place": "sixteen letters16"}],
                               files=[self.item(to="sixteen letters16/x")]), "a file's `to`")
        for to in ("felt/a.msb", "felt/sub dir/x y_z-1.msb", "felt/a/b/c.msb", "felt/" + "x" * 31):
            with self.subTest(to=to):
                self.assertEqual(check.entry_faults(self.entry(self.item(to=to)), {"tools": "tools"}, FIRMWARES), [])

    def test_the_first_part_is_one_of_the_entry_s_places_and_the_entry_has_to_have_one(self):
        self.refused(self.entry(self.item(to="felt2/felt.msb")), "does not begin with one of the entry's folders' places")
        self.refused(entry_for(pack(), files=[self.item()]), "does not begin with one of the entry's folders' places")
        self.refused(entry_for(pack(), folders=[{"name": "felt", "place": "felt"}], files=[self.item(to="Felt/felt.msb")]),
                     "does not begin with one of")

    def test_no_two_files_go_to_one_place_in_small_letters_or_capitals(self):
        self.refused(self.entry(self.item(), self.item(path="other.msb", to="felt/FELT.msb")), "two files go to")

    def test_no_file_goes_to_another_s_folder_in_small_letters_or_capitals(self):
        for first, second in (("felt/kit", "felt/kit/a.wav"), ("felt/kit/a.wav", "felt/kit"), ("felt/Kit", "felt/kit/A.wav")):
            with self.subTest(first=first, second=second):
                self.refused(self.entry(self.item(to=first), self.item(path="other.msb", to=second)), "and another inside it")
        said, in_order = run(listing(self.entry(self.item(to="felt/kit"), self.item(path="other.msb", to="felt/kit2/a.wav"))))
        self.assertTrue(in_order, said)                                 # a name that only begins the same is no folder

    def test_at_most_eight_files(self):
        many = [self.item(path="f%d.msb" % n, to="felt/f%d.msb" % n) for n in range(9)]
        self.refused(self.entry(*many), "its files are not a list of none to 8")
        said, in_order = run(listing(self.entry(*many[:8])))
        self.assertTrue(in_order, said)

    def test_the_size_form(self):
        for size in (0, -1, 33554433, True, "5"):
            with self.subTest(size=size):
                self.refused(self.entry(self.item(bytes=size)), "a file's size is not")
        said, in_order = run(listing(self.entry(self.item(bytes=33554432))))
        self.assertTrue(in_order, said)

    def test_the_path_form(self):
        for path in ("/felt.msb", "a\\b.msb", "../felt.msb", "a/../b", "a//b", "", "x" * 201, "a/./b", "samples/felt#1.msb", "a?b.msb", "a:b.msb"):
            with self.subTest(path=path):
                self.refused(self.entry(self.item(path=path)), "a file's path is not")
        self.assertEqual(check.entry_faults(self.entry(self.item(path="samples/felt (one)_2+x-y.msb")), {"tools": "tools"}, FIRMWARES), [])

    def test_the_keys_of_an_item(self):
        self.refused(self.entry(self.item(extra=1)), "a file is not a path, a sha256")
        item = self.item()
        del item["sha256"]
        self.refused(self.entry(item), "a file is not a path, a sha256")
        self.refused(self.entry(self.item(sha256="A" * 64)), "a file's sha256 is not")
        data = pack()
        self.refused(followed_for(data, folders=[{"name": "felt", "place": "felt"}], files=[self.item()]), "a file is not a path and a `to`")

    def test_only_a_listed_entry_has_files(self):
        for status in ("reserved", "retired"):
            with self.subTest(status=status):
                entry = self.entry(self.item(), status=status)
                for key in ("repository", "commit"):
                    if status == "reserved":
                        del entry[key]
                said, in_order = run(listing(entry))
                self.assertFalse(in_order, said)
                self.assertIn("only a listed entry has files", said)
        bundled = dict(base_entry(), status="bundled", path="builder/base.pack", files=[])
        self.assertIn("only a listed entry has files", " ".join(check.entry_faults(bundled, {"library": "library"}, FIRMWARES)))

    def test_the_files_are_downloaded_from_the_same_repository_and_held_to_their_size_and_sha256(self):
        data = card_pack(folders=(("felt", "felt"),))
        entry = entry_for(data, files=[self.item()], folders=[{"name": "felt", "place": "felt"}], level=3)
        asked = []

        def get(url, content=self.CONTENT):
            asked.append(url)
            return data if url.endswith(".pack") else content
        said, in_order = run(listing(entry), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertIn("1 of its files held", said)
        self.assertEqual(asked[1], "https://raw.githubusercontent.com/someone/some-pack/%s/felt.msb" % COMMIT)
        for content, words in ((self.CONTENT + b"x", "the entry says"), (b"X" * len(self.CONTENT), "not the entry's")):
            said, in_order = run(listing(entry), download=True, get=lambda url, c=content: data if url.endswith(".pack") else c)
            self.assertFalse(in_order, words)
            self.assertIn(words, said)

        def gone(url):
            if url.endswith(".pack"):
                return data
            raise OSError("404")
        said, in_order = run(listing(entry), download=True, get=gone)
        self.assertFalse(in_order, said)
        self.assertIn("its file could not be downloaded", said)

    def test_a_followed_entry_s_files_are_downloaded_from_the_head_of_its_branch(self):
        data = pack()
        entry = followed_for(data, folders=[{"name": "felt", "place": "felt"}], files=[{"path": "felt.msb", "to": "felt/felt.msb"}])
        asked = []

        def get(url):
            asked.append(url)
            return data if url.endswith(".pack") else self.CONTENT
        said, in_order = run(listing(entry), download=True, get=get)
        self.assertTrue(in_order, said)
        self.assertEqual(asked[1], "https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/felt.msb")

    def test_with_the_listing_before_a_change_of_files_is_downloaded_again(self):
        data = pack()
        old, new = self.entry(self.item()), self.entry(self.item(sha256="1" * 64))
        asked = []
        run(listing(old), before=listing(old), download=True, get=lambda url: asked.append(url))
        self.assertEqual(asked, [])
        run(listing(new), before=listing(old), download=True, get=lambda url: asked.append(url) or data)
        self.assertTrue(asked)


class TheListingAsAWhole(unittest.TestCase):
    def test_two_entries_never_share_an_id_in_small_letters_or_capitals(self):
        said, in_order = run(listing(entry_for(pack()), entry_for(pack(), id="Tester")))
        self.assertFalse(in_order)
        self.assertIn("its id is the id of 'tester'", said)

    def test_two_entries_never_share_a_folder(self):
        one = entry_for(pack(), folders=[{"name": "notes", "place": "notes"}])
        two = entry_for(pack(name="other"), folders=[{"name": "Notes", "place": "elsewhere"}])
        said, in_order = run(listing(one, two))
        self.assertFalse(in_order)
        self.assertIn("its folder's name 'Notes' is held by 'tester'", said)

    def test_a_folder_never_takes_a_name_the_disk_mode_shows_already(self):
        for taken in ("synth", "Packs", "fx", "manuals", "Manuals"):
            with self.subTest(name=taken):
                said, in_order = run(listing(entry_for(pack(), folders=[{"name": taken, "place": "mine"}])))
                self.assertFalse(in_order)
                self.assertIn("its folder's name %r is" % taken, said)

    def test_a_folder_never_takes_manuals_as_its_name_or_its_place(self):
        for part, other in (("name", "place"), ("place", "name")):
            with self.subTest(part=part):
                said, in_order = run(listing(entry_for(pack(), folders=[{part: "manuals", other: "mine"}])))
                self.assertFalse(in_order)
                self.assertIn("its folder's %s 'manuals' is the base's" % part, said)
        with self.assertRaisesRegex(ValueError, "'manuals' is the base's"):
            pb.folders_of_card("tester", [{"name": "manuals"}])

    def test_fx_and_lfo_are_kept_for_the_packs_fx_train_and_lfo(self):
        for kept, part, other in (("lfo", "name", "place"), ("LFO", "name", "place"), ("fx", "place", "name"), ("Fx", "place", "name")):
            with self.subTest(folder=kept, part=part):
                said, in_order = run(listing(entry_for(pack(), folders=[{part: kept, other: "mine"}])))
                self.assertFalse(in_order)
                self.assertIn("its folder's %s %r is kept for the pack %r" % (part, kept, check.KEPT[kept.casefold()]), said)

    def test_the_entry_fx_train_takes_fx_and_lfo_takes_lfo_whoever_their_author(self):
        for author in ("Faust", "someone"):
            with self.subTest(author=author):
                train = entry_for(pack(name="fx train"), author=author, folders=[{"name": "fx", "place": "fx"}])
                lfo = entry_for(pack(name="lfo"), author=author, folders=[{"name": "lfo", "place": "lfo"}, {"name": "lfo", "place": "lfomoved"}])
                said, in_order = run(listing(train, lfo))
                self.assertTrue(in_order, said)
                self.assertNotIn("kept for", said)

    def test_another_entry_never_takes_fx_or_lfo_whoever_its_author(self):
        for author in ("Faust", "someone"):
            for name, kept_for in (("fx", "fx train"), ("lfo", "lfo")):
                with self.subTest(author=author, folder=name):
                    train = entry_for(pack(name="fx train"), author="Faust", folders=[{"name": "fx", "place": "fx"}])
                    other = entry_for(pack(name="other"), author=author, folders=[{"name": name, "place": "other"}])
                    said, in_order = run(listing(train, other))
                    self.assertFalse(in_order)
                    self.assertIn("REFUSED: other: its folder's name %r is kept for the pack %r" % (name, kept_for), said)
                    self.assertIn("ok: fx train", said)
                    alone = run(listing(other))[0]                       # refused with the pack it is kept for absent too
                    self.assertIn("REFUSED: other: its folder's name %r is kept for the pack %r" % (name, kept_for), alone)

    def test_the_lfo_entry_never_takes_fx_nor_fx_train_lfo(self):
        for name, wrong, kept_for in (("lfo", "fx", "fx train"), ("fx train", "lfo", "lfo")):
            with self.subTest(entry=name):
                said, in_order = run(listing(entry_for(pack(name=name), author="Faust", folders=[{"name": wrong, "place": "elsewhere"}])))
                self.assertFalse(in_order)
                self.assertIn("its folder's name %r is kept for the pack %r" % (wrong, kept_for), said)

    def test_a_retired_entry_keeps_its_id_and_its_folders_held(self):
        retired = {"id": "old", "author": "someone", "status": "retired", "categories": ["tools"], "description": "No longer offered.",
                   "sha256": "0" * 64, "bytes": 1000, "version": 1, "firmware": "1.7.3", "places": 0, "needs": [],
                   "folders": [{"name": "old", "place": "old"}]}
        said, in_order = run(listing(retired, entry_for(pack(), folders=[{"name": "old", "place": "new"}])))
        self.assertFalse(in_order)
        self.assertIn("is held by 'old'", said)

    def test_a_pack_it_needs_is_in_the_listing_and_offered(self):
        said, in_order = run(listing(entry_for(pack(), needs=["nowhere"])))
        self.assertFalse(in_order)
        self.assertIn("it needs 'nowhere', which the listing does not offer", said)
        other = dict(entry_for(pack(name="other")), status="retired")
        said, in_order = run(listing(other, entry_for(pack(), needs=["other"])))
        self.assertFalse(in_order)
        self.assertIn("it needs 'other', which the listing does not offer", said)

    def test_no_pack_needs_a_level_the_base_does_not_offer(self):
        said, in_order = run(listing(entry_for(pack(), level=4)))
        self.assertFalse(in_order)
        self.assertIn("it needs level 4 of the base, and the listing's base offers 3", said)

    def test_the_listing_s_own_keys(self):
        for change in ({"extra": 1}, {"categories": {"Tools": "tools"}}, {"packs": {}}):
            with self.subTest(change=change):
                said, in_order = run(dict(listing(), **change))
                self.assertFalse(in_order, said)


class EveryAuthorAlike(unittest.TestCase):
    """No author and no repository is set apart: the listing names none, and every entry is held by the same rules.
    A listing before a change may still hold the key `ours`, which listings once had: only its packs are read."""

    THE_PACKS = "https://github.com/open-field-test/packs"

    def test_a_listing_with_ours_is_refused(self):
        for ours in ([self.THE_PACKS], [], "https://github.com/a/b"):
            with self.subTest(ours=ours):
                said, in_order = run(dict(listing(), ours=ours))
                self.assertFalse(in_order)
                self.assertIn("REFUSED: the listing: the listing is not an object with about, categories, packs, and nothing else", said)

    def test_every_maker_is_held_alike_in_any_repository(self):
        for author in ("Faust", "someone"):
            for repository in (self.THE_PACKS, REPOSITORY):
                with self.subTest(author=author, repository=repository):
                    said, in_order = run(listing(entry_for(pack(), author=author, repository=repository)))
                    self.assertTrue(in_order, said)

    def test_no_pack_in_a_repository_is_listed_under_the_project_s_name(self):
        for author in ("open-field", "Open-Field"):
            for repository in (self.THE_PACKS, REPOSITORY):
                with self.subTest(author=author, repository=repository):
                    said, in_order = run(listing(entry_for(pack(), author=author, repository=repository)))
                    self.assertFalse(in_order)
                    self.assertIn("its author is open-field, the name of this project", said)

    def test_a_listing_before_with_ours_refuses_nothing(self):
        mine = entry_for(pack(), author="Faust", repository=self.THE_PACKS)
        for ours in ([self.THE_PACKS], [], ["not even a repository"], 1):     # its form is not held: only its packs are read
            with self.subTest(ours=ours):
                before = dict(listing(dict(mine, author="open-field")), ours=ours)
                said, in_order = run(listing(mine), before=before)
                self.assertTrue(in_order, said)
                self.assertNotIn("REFUSED", said)

    def test_a_listing_before_with_ours_still_holds_its_packs(self):
        before = dict(listing(entry_for(pack(), author="Faust", repository=self.THE_PACKS)), ours=[self.THE_PACKS])
        said, in_order = run(listing(), before=before)
        self.assertFalse(in_order)
        self.assertIn("REFUSED: tester: it was taken out", said)

    def test_the_tree_s_listing_gives_fx_and_lfo_to_their_packs_alone(self):
        the_listing = tree_listing()[0]
        self.assertTrue(check.TOP_KEYS <= set(the_listing) <= check.TOP_KEYS | {check.BUNDLES}, sorted(the_listing))
        for entry in the_listing["packs"]:
            for folder in entry.get("folders") or []:
                for part in ("name", "place"):
                    kept_for = check.KEPT.get(folder[part].casefold())
                    if kept_for is not None:
                        self.assertEqual(entry["id"], kept_for, (entry["id"], folder))


class AChangeHeldToTheListingBefore(unittest.TestCase):
    def test_an_entry_is_never_taken_out(self):
        old = listing(entry_for(pack()))
        said, in_order = run(listing(), before=old)
        self.assertFalse(in_order)
        self.assertIn("REFUSED: tester: it was taken out", said)

    def test_a_status_never_moves_back(self):
        listed = entry_for(pack())
        reserved = {key: listed[key] for key in check.ALWAYS}
        reserved["status"] = "reserved"
        said, in_order = run(listing(reserved), before=listing(listed))
        self.assertFalse(in_order)
        self.assertIn("its status moved back, from listed to reserved", said)
        said, in_order = run(listing(dict(listed, status="retired")), before=listing(listed))
        self.assertTrue(in_order, said)

    def test_an_id_never_changes(self):
        said, in_order = run(listing(entry_for(pack(), id="Tester")), before=listing(entry_for(pack())))
        self.assertFalse(in_order)
        self.assertIn("its id was 'tester'", said)

    def test_a_new_file_comes_with_a_higher_version(self):
        old_data = pack(version=2)
        old = entry_for(old_data)
        same_version = dict(old, sha256="1" * 64, commit="f" * 40)
        said, in_order = run(listing(same_version), before=listing(old))
        self.assertFalse(in_order)
        self.assertIn("its file changed and its version did not grow past 2", said)
        said, in_order = run(listing(dict(same_version, version=3)), before=listing(old))
        self.assertTrue(in_order, said)

    def test_the_same_version_for_another_firmware_this_repository_has_a_profile_for(self):
        """A move of the project to another firmware: the same pack, built again for it, keeps its version; its
        entry names the new firmware, and the old file stays at its old commit."""
        old = entry_for(pack(version=2), firmware="1.7.0")
        moved = dict(entry_for(pack(version=2, works=[("base", 1, False)])), commit="f" * 40)
        self.assertNotEqual(moved["sha256"], old["sha256"])
        known = dict(FIRMWARES)
        known[0x12345678] = "1.7.0"                                     # the old firmware need not have a profile here

        def held(new, before, firmwares=known):
            lines, in_order = check.check(listing(new), firmwares, before=listing(before))
            return "\n".join(lines), in_order
        said, in_order = held(moved, old)
        self.assertTrue(in_order, said)
        said, in_order = held(moved, old, FIRMWARES)                    # 1.7.0 has no profile: the old entry is still the old one
        self.assertTrue(in_order, said)
        said, in_order = held(dict(moved, version=1), old)              # the version never goes down
        self.assertFalse(in_order)
        self.assertIn("its version did not grow past 2", said)
        within = dict(entry_for(pack(version=2), firmware="1.7.3"))
        said, in_order = held(dict(moved), within)                      # within one firmware the version must grow
        self.assertFalse(in_order)
        self.assertIn("its file changed and its version did not grow past 2", said)
        said, in_order = held(dict(moved, version=3), within)
        self.assertTrue(in_order, said)

    def test_a_version_never_goes_down_a_followed_entry_s_lowest_included(self):
        followed = followed_for(pack(), version=5)
        pinned = entry_for(pack(version=5))
        for new, old, words in ((dict(followed, version=4), followed, "its version went down, from 5 to 4"),
                                (followed_for(pack(), version=4), pinned, "its version went down, from 5 to 4"),      # pinned, then followed
                                (entry_for(pack(version=4)), followed, "its version went down, from 5 to 4"),        # followed, then pinned
                                (dict(pinned, version=4), pinned, "its version went down, from 5 to 4")):
            with self.subTest(new=new, old=old):
                said, in_order = run(listing(new), before=listing(old))
                self.assertFalse(in_order)
                self.assertIn(words, said)
        for new, old in ((followed, followed), (dict(followed, version=6), followed), (followed, pinned),
                         (entry_for(pack(version=5)), followed), (entry_for(pack(version=7)), followed)):
            with self.subTest(new=new, old=old):
                said, in_order = run(listing(new), before=listing(old))
                self.assertTrue(in_order, said)

    def test_a_move_to_a_firmware_with_no_profile_here_keeps_no_version(self):
        old = entry_for(pack(version=2))
        moved = dict(old, sha256="1" * 64, commit="f" * 40, firmware="9.9.9")
        self.assertEqual(check.before_faults(listing(moved), listing(old), FIRMWARES)["tester"][0][:52],
                         "its file changed and its version did not grow past 2")
        self.assertIn("tester", check.before_faults(listing(dict(moved, firmware="1.7.3")), listing(dict(old, firmware="1.7.0"))))   # no firmwares known
        self.assertNotIn("tester", check.before_faults(listing(dict(moved, firmware="1.7.3")), listing(dict(old, firmware="1.7.0")), FIRMWARES))


def retired_entry(name="old name", **change):
    """A retired entry, made up: a pack no longer offered, held with no file."""
    entry = {"id": name, "author": "someone", "status": "retired", "categories": ["tools"], "description": "Made up: no longer offered."}
    entry.update(change)
    return entry


class AFormerId(unittest.TestCase):
    """A pack that takes a new name: a new entry that names the retired entry of its old name (`formerly`), so that its
    likes carry over and the install page takes the old file off. The entries are made up."""

    def renamed(self, **change):
        return entry_for(pack(name="new name"), **dict({"formerly": "old name"}, **change))

    def test_a_listed_entry_names_a_retired_one(self):
        said, in_order = run(listing(retired_entry(), self.renamed()))
        self.assertTrue(in_order, said)
        said, in_order = run(listing(retired_entry(), self.renamed(status="retired")))      # retired in its turn, it keeps it
        self.assertTrue(in_order, said)

    def test_its_form(self):
        for change, words in (({"status": "reserved"}, "only a listed or a retired entry names a former id"),
                              ({"formerly": "a/b"}, "its formerly is not an id"),
                              ({"formerly": 3}, "its formerly is not an id"),
                              ({"formerly": ""}, "its formerly is not an id"),
                              ({"formerly": "New Name"}, "its formerly is its own id")):
            with self.subTest(change=change):
                entry = self.renamed(**change)
                if change.get("status") == "reserved":
                    entry = {key: entry[key] for key in check.ALWAYS + ("formerly",)}
                said, in_order = run(listing(retired_entry(), entry))
                self.assertFalse(in_order)
                self.assertIn(words, said)

    def test_it_names_a_retired_entry_spelled_alike(self):
        for others, words in (((), "its formerly 'old name' names no entry of the listing"),
                              ((retired_entry("Old Name"),), "its formerly 'old name' names no entry of the listing"),
                              ((entry_for(pack(name="old name")),), "its formerly 'old name' names an entry that is not retired"),
                              ((retired_entry(formerly="older"), retired_entry("older")), "its formerly 'old name' names an entry that has a former id of its own")):
            with self.subTest(others=others):
                said, in_order = run(listing(*others, self.renamed()))
                self.assertFalse(in_order)
                self.assertIn("REFUSED: new name: " + words, said)

    def test_no_two_entries_name_the_same_former_id(self):
        other = entry_for(pack(name="other name"), formerly="old name")
        said, in_order = run(listing(retired_entry(), self.renamed(), other))
        self.assertFalse(in_order)
        self.assertIn("REFUSED: other name: its formerly 'old name' is named by 'new name' too", said)
        self.assertNotIn("REFUSED: new name", said)

    def test_once_named_it_never_changes_nor_goes_away(self):
        before = listing(retired_entry(), retired_entry("another"), self.renamed())
        for new, words in ((self.renamed(formerly="another"), "its formerly was 'old name'"),
                           ({key: value for key, value in self.renamed().items() if key != "formerly"}, "its formerly was 'old name'")):
            with self.subTest(new=new):
                said, in_order = run(listing(retired_entry(), retired_entry("another"), new), before=before)
                self.assertFalse(in_order)
                self.assertIn("REFUSED: new name: " + words, said)
        said, in_order = run(listing(retired_entry(), retired_entry("another"), self.renamed(status="retired")), before=before)
        self.assertTrue(in_order, said)

    def test_it_comes_with_the_entry_s_first_listing(self):
        plain = {key: value for key, value in self.renamed().items() if key != "formerly"}
        held = {key: plain[key] for key in check.ALWAYS}
        for before, in_order_then in ((listing(retired_entry()), True),                      # a new entry
                                      (listing(retired_entry(), dict(held, status="reserved")), True),
                                      (listing(entry_for(pack(name="old name")), plain), False)):
            with self.subTest(before=before):
                said, in_order = run(listing(retired_entry(), self.renamed()), before=before)
                self.assertEqual(in_order, in_order_then, said)
                if not in_order_then:
                    self.assertIn("REFUSED: new name: it names a former id after it was listed", said)
        said, in_order = run(listing(retired_entry(), self.renamed()), before=listing(entry_for(pack(name="old name"))))
        self.assertTrue(in_order, said)                                 # the old entry retired and the new one listed at once

    def test_it_names_a_pack_owners_had_before_the_change(self):
        for before in (listing(), listing(reserved("old name"))):      # new in the same change, or only held before
            with self.subTest(before=before):
                said, in_order = run(listing(retired_entry(), self.renamed()), before=before)
                self.assertFalse(in_order)
                self.assertIn("REFUSED: new name: its formerly 'old name' names no entry that was listed or retired before this change", said)
        for old in (retired_entry(), entry_for(pack(name="old name"))):
            with self.subTest(old=old):
                said, in_order = run(listing(retired_entry(), self.renamed()), before=listing(old))
                self.assertTrue(in_order, said)
        said, in_order = run(listing(retired_entry(), self.renamed()), before=listing(retired_entry(), self.renamed()))
        self.assertTrue(in_order, said)                                 # named before: held then


REPORT = "https://github.com/someone/some-pack/issues"
AT_PIN = "https://raw.githubusercontent.com/someone/some-pack/%s/" % COMMIT
AT_HEAD = "https://raw.githubusercontent.com/someone/some-pack/HEAD/"
AT_NEXT = "https://raw.githubusercontent.com/someone/some-pack/refs/heads/next/"
STABLE_NOTES = json.dumps({"changes": [{"version": 2, "date": "2026-12-01", "items": ["The first."]}]}).encode("utf-8")
BETA_NOTES = json.dumps({"changes": [{"version": 3, "date": "2026-12-08", "items": ["Next."]},
                                     {"version": 2, "date": "2026-12-01", "items": ["The first."]}]}).encode("utf-8")


def stage_entry(data=None, **change):
    """A pack still being worked on, made up: a listed entry with the stage beta that follows its branch beta, with
    its notes and where its testers tell its maker."""
    entry = followed_for(data or pack(), follow="beta", stage="beta", changes=dict(NOTES), report=REPORT)
    entry.update(change)
    return entry


def served(files, asked):
    """A download answered from memory: `files` maps each link to its bytes, and a link it does not hold does not
    answer. Each link asked is added to `asked`."""
    def get(url):
        asked.append(url)
        if url not in files:
            raise OSError("nobody home")
        return files[url]
    return get


class ABeta(unittest.TestCase):
    """A beta (docs/catalog.md, "A beta"): a pack still being worked on (`stage`), or a stable pack's next version in
    test on a branch of its own (`beta`), and where its testers tell its maker (`report`). The entries and files are
    made up, and the downloads answered from memory."""

    def faults(self, entry):
        return "\n".join(check.entry_faults(entry, {"tools": "tools"}, FIRMWARES))

    def refused(self, entry, words, **options):
        said, in_order = run(listing(entry), **options)
        self.assertFalse(in_order, said)
        self.assertIn(words, said)

    def stable(self, **change):
        """(its file, the entry): a stable pinned pack of version 2 with a card and its folder, a file for that
        folder, its notes, and a beta on the branch next."""
        data = card_pack(version=2)
        entry = entry_for(data, level=3, places=pb.parse(data)[0]["entries"], folders=[{"name": "notes", "place": "notes"}],
                          changes=dict(NOTES), beta={"follow": "next"}, report=REPORT,
                          files=[{"path": "data/start.txt", "sha256": hashlib.sha256(b"stable").hexdigest(), "bytes": 6, "to": "notes/start.txt"}])
        entry.update(change)
        return data, entry

    def served_files(self, data, beta=None):
        """What its repository answers: the stable file and its file at the commit, its notes at HEAD, and the beta's
        file (`beta`, version 3 by default), a newer file and the beta's notes at the head of next."""
        return {AT_PIN + "build/tester.pack": data, AT_PIN + "data/start.txt": b"stable", AT_HEAD + "notes/changes.json": STABLE_NOTES,
                AT_NEXT + "build/tester.pack": card_pack(version=3) if beta is None else beta,
                AT_NEXT + "data/start.txt": b"a newer start", AT_NEXT + "notes/changes.json": BETA_NOTES}

    # 1.1: stage, a pack still being worked on

    def test_a_stage_is_beta_on_a_listed_entry_that_follows_a_branch_and_names_its_notes(self):
        entry = stage_entry()
        self.assertEqual(self.faults(entry), "")
        self.assertEqual(self.faults({key: value for key, value in entry.items() if key != "report"}), "")   # a report is optional
        said, in_order = run(listing(entry))
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, a beta, follows beta)", said)
        for stage in ("Beta", "alpha", "", True, ["beta"], None):
            with self.subTest(stage=stage):
                self.refused(stage_entry(stage=stage), 'its stage is not "beta", its one value')
        for other in (dict(entry, status="retired"), dict(reserved("later"), stage="beta")):
            with self.subTest(status=other["status"]):
                self.refused(other, "only a listed entry has a stage")

    def test_a_pinned_beta_is_refused(self):
        self.refused(entry_for(pack(), stage="beta", changes=dict(NOTES)), "its stage is beta and it follows no branch")

    def test_a_beta_with_no_notes_is_refused(self):
        entry = stage_entry()
        del entry["changes"]
        self.refused(entry, "its stage is beta and it names no changes")

    def test_a_stage_entry_has_no_beta_block(self):
        self.refused(stage_entry(beta={"follow": "next"}), "its stage is beta and it has a beta")

    def test_a_stage_entry_is_fetched_as_a_followed_one(self):
        data = pack(version=3)
        at = "https://raw.githubusercontent.com/someone/some-pack/refs/heads/beta/"
        notes = json.dumps({"changes": [{"version": 3, "date": "2026-12-08", "items": ["x"]}]}).encode("utf-8")
        asked = []
        said, in_order = run(listing(stage_entry(data, version=2)), download=True,
                             get=served({at + "build/tester.pack": data, at + "notes/changes.json": notes}, asked))
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, a beta, follows beta, its file held, its changes held)", said)
        self.assertEqual(asked, [at + "build/tester.pack", at + "notes/changes.json"])
        for other, words in ((pack(name="other", version=3), 'the file\'s name is "other", the entry\'s id is "tester"'),
                             (pack(version=1), "the file's version is 1, the listing takes 2 or higher")):
            with self.subTest(words=words):
                self.refused(stage_entry(data, version=2), words, download=True,
                             get=served({at + "build/tester.pack": other, at + "notes/changes.json": notes}, []))

    def test_a_beta_goes_one_way_to_stable(self):
        """With the listing before: an entry owners had with no stage never gains one; dropping it is going stable,
        and may pin a commit in the same change; a beta that is retired drops it in that change."""
        beta = stage_entry(version=2)
        gone_stable = {key: value for key, value in beta.items() if key not in ("stage", "report")}
        for old in (followed_for(pack(), version=2), entry_for(pack(version=2)), dict(gone_stable, status="listed"),
                    dict(followed_for(pack(), version=2), status="retired")):
            with self.subTest(old=old):
                said, in_order = run(listing(beta), before=listing(old))
                self.assertFalse(in_order, said)
                self.assertIn("REFUSED: tester: it gained a stage, and it was %s without one: a beta goes one way, to stable" % old["status"], said)
        for new, old in ((beta, None),                                  # a new entry may come with it
                         (beta, reserved("tester")),                    # and a reserved one's first listing
                         (beta, beta), (gone_stable, beta),
                         (entry_for(pack(version=2), changes=dict(NOTES)), beta),                       # going stable, pinned at once
                         (entry_for(pack(version=3), changes=dict(NOTES), beta={"follow": "next"}), beta)):
            with self.subTest(new=new, old=old):
                said, in_order = run(listing(new), before=listing(*([old] if old else [])))
                self.assertTrue(in_order, said)
        self.refused(dict(beta, status="retired"), "only a listed entry has a stage", before=listing(beta))
        retired = {key: value for key, value in gone_stable.items() if key != "changes"}
        said, in_order = run(listing(dict(retired, status="retired")), before=listing(beta))
        self.assertTrue(in_order, said)

    # 1.2: beta, a stable pack's next version in test

    def test_a_beta_block_s_form_on_a_listed_entry_pinned_or_followed(self):
        data = pack()
        for made in (entry_for, followed_for):
            with self.subTest(entry=made.__name__):
                entry = made(data, changes=dict(NOTES), beta={"follow": "next"}, report=REPORT)
                self.assertEqual(self.faults(entry), "")
                self.assertEqual(self.faults(dict(entry, beta={"follow": "next", "path": "next/tester.pack"})), "")
                said, in_order = run(listing(entry))
                self.assertTrue(in_order, said)
                for beta, words in (("next", "its beta is not an object"),
                                    ({}, "its beta names no branch to follow"),
                                    ({"path": "next/tester.pack"}, "its beta names no branch to follow"),
                                    ({"follow": "next", "sha256": "0" * 64}, "its beta has keys a beta does not know: sha256"),
                                    ({"follow": "next", "version": 3, "commit": COMMIT}, "its beta has keys a beta does not know: commit, version"),
                                    ({"follow": "a/b"}, "its beta's follow is not a branch's name"),
                                    ({"follow": 5}, "its beta's follow is not a branch's name"),
                                    ({"follow": "next", "path": "build/tester.pack"}, "its beta's path is the entry's own"),
                                    ({"follow": "next", "path": "../tester.pack"}, "its beta's path is not a plain path inside the repository"),
                                    ({"follow": "next", "path": "tester.zip"}, "its beta's path does not end in .pack"),
                                    ({"follow": "next", "path": 5}, "its beta's path is not one to two hundred plain characters")):
                    with self.subTest(beta=beta):
                        self.refused(dict(entry, beta=beta), words)
                self.refused({key: value for key, value in entry.items() if key != "changes"}, "it has a beta and names no changes")
                self.refused(dict(entry, status="retired"), "only a listed entry has a beta")
        self.refused(followed_for(data, changes=dict(NOTES), beta={"follow": "main"}),
                     'its beta follows "main", the branch the entry itself follows: a beta\'s builds lie on another branch')
        self.assertEqual(self.faults(entry_for(data, changes=dict(NOTES), beta={"follow": "main"})), "")   # a pinned entry follows none

    def test_a_stable_entry_s_beta_is_downloaded_from_the_head_of_its_branch_and_held(self):
        data, entry = self.stable()
        asked = []
        said, in_order = run(listing(entry), download=True, get=served(self.served_files(data), asked))
        self.assertTrue(in_order, said)
        self.assertIn("ok: tester (listed, its file held, its changes held, 1 of its files held, its beta held: version 3 from next, "
                      "1 of its beta's files held, its beta's changes held)", said)
        self.assertEqual(asked, [AT_PIN + "build/tester.pack", AT_HEAD + "notes/changes.json", AT_PIN + "data/start.txt",
                                 AT_NEXT + "build/tester.pack", AT_NEXT + "data/start.txt", AT_NEXT + "notes/changes.json"])
        elsewhere = dict(entry, beta={"follow": "next", "path": "next/tester.pack"})
        files = self.served_files(data)
        files[AT_NEXT + "next/tester.pack"] = files.pop(AT_NEXT + "build/tester.pack")
        asked = []
        said, in_order = run(listing(elsewhere), download=True, get=served(files, asked))
        self.assertTrue(in_order, said)
        self.assertIn(AT_NEXT + "next/tester.pack", asked)

    def test_its_beta_s_file_is_held_as_a_followed_file_against_the_entry(self):
        data, entry = self.stable()
        large = card_pack(version=3)
        for beta, words in ((large + bytes(check.LARGEST + 1 - len(large)), "its beta: the file has 2097153 bytes, and a pack has at most 2097152"),
                            (b"no pack at all, " * 8, "its beta: the file is no pack the loader takes"),
                            (card_pack(name="other", version=3), 'its beta: the file\'s name is "other", the entry\'s id is "tester"'),
                            (pack(version=3, target_os=0x12345678), "its beta: the file's firmware is one this repository has no profile for"),
                            (pack(version=3, works=[("base", 2, True)]), 'its beta: the file needs "base", which the entry\'s needs do not name'),
                            (pack(version=3, imports=[("op1f_level_4", True)]), "its beta: the file needs level 4 of the base, and the listing's base offers 3"),
                            (card_pack(version=3, folders=[("notes", "notes"), ("more", "kept")]),
                             'its beta: the file\'s card asks for the folder {"name": "more", "place": "kept"}, which the entry\'s folders do not name')):
            with self.subTest(words=words):
                self.refused(entry, words, download=True, get=served(self.served_files(data, beta), []))
        files = self.served_files(data)
        del files[AT_NEXT + "build/tester.pack"]
        self.refused(entry, "its beta's file could not be downloaded from %sbuild/tester.pack: nobody home" % AT_NEXT,
                     download=True, get=served(files, []))
        said, in_order = run(listing(entry), download=True, get=served(self.served_files(data, pack(version=3)), []))
        self.assertTrue(in_order, said)                                 # fewer folders than the entry names: within them

    def test_a_beta_not_above_the_stable_version_is_not_ahead_and_no_fault(self):
        """Its maker's branch between two rounds: not offered, nothing else read from it."""
        data, entry = self.stable()
        for beta in (card_pack(version=2), card_pack(version=1), card_pack(name="other", version=2)):
            with self.subTest(beta=beta):
                asked = []
                said, in_order = run(listing(entry), download=True, get=served(self.served_files(data, beta), asked))
                self.assertTrue(in_order, said)
                self.assertIn("its beta not ahead: version %d on next, the stable 2" % pb.parse(beta)[0]["version"], said)
                self.assertEqual(asked[3:], [AT_NEXT + "build/tester.pack"])

    def test_a_followed_entry_s_stable_version_is_its_file_s(self):
        data = pack(version=5)
        entry = followed_for(data, version=3, changes=dict(NOTES), beta={"follow": "next"})
        at_main = "https://raw.githubusercontent.com/someone/some-pack/refs/heads/main/"
        notes = json.dumps({"changes": [{"version": 6, "items": ["x"]}, {"version": 5, "items": ["y"]}]}).encode("utf-8")
        for version, words in ((4, "its beta not ahead: version 4 on next, the stable 5"),
                               (5, "its beta not ahead: version 5 on next, the stable 5"),
                               (6, "its beta held: version 6 from next, its beta's changes held")):
            with self.subTest(version=version):
                files = {at_main + "build/tester.pack": data, at_main + "notes/changes.json": STABLE_NOTES,
                         AT_NEXT + "build/tester.pack": pack(version=version), AT_NEXT + "notes/changes.json": notes}
                said, in_order = run(listing(entry), download=True, get=served(files, []))
                self.assertTrue(in_order, said)
                self.assertIn("ok: tester (listed, follows main, its file held, its changes held, %s)" % words, said)

    def test_its_beta_s_files_and_notes_are_read_from_its_branch_as_a_followed_entry_s(self):
        data, entry = self.stable()
        with mock.patch.object(check, "FILES_LARGEST", 10):           # no size or SHA-256 of the branch's: the largest a file may be
            self.refused(entry, "REFUSED: tester: its beta: the file data/start.txt has more than 10 bytes", download=True,
                         get=served(self.served_files(data), []))
        ahead = json.dumps({"changes": [{"version": 4, "items": ["x"]}]}).encode("utf-8")
        for path, answer, words in (
                ("notes/changes.json", ahead, "its beta: its changes file: its changes' note 1's version is 4, above the pack file's version 3"),
                ("notes/changes.json", b"not json", "its beta: its changes file is not JSON in UTF-8"),
                ("notes/changes.json", None, "its beta's changes could not be downloaded from %snotes/changes.json" % AT_NEXT),
                ("data/start.txt", None, "its beta's file could not be downloaded from %sdata/start.txt" % AT_NEXT)):
            with self.subTest(words=words):
                files = self.served_files(data)
                if answer is None:
                    del files[AT_NEXT + path]
                else:
                    files[AT_NEXT + path] = answer
                self.refused(entry, words, download=True, get=served(files, []))

    def test_with_the_listing_before_a_beta_is_downloaded_when_it_is_new_or_changed(self):
        data, entry = self.stable()
        plain = {key: value for key, value in entry.items() if key not in ("beta", "report")}
        for old, links in ((entry, 0), (plain, 6), (dict(entry, beta={"follow": "other"}), 6)):
            with self.subTest(old=old.get("beta")):
                asked = []
                said, in_order = run(listing(entry), before=listing(old), download=True, get=served(self.served_files(data), asked))
                self.assertTrue(in_order, said)
                self.assertEqual(len(asked), links, asked)

    # 1.3: report, where testers tell the maker

    def test_a_report_is_one_https_address_on_a_beta(self):
        data = pack()
        for entry in (stage_entry(), entry_for(data, changes=dict(NOTES), beta={"follow": "next"}, report=REPORT)):
            with self.subTest(entry=entry):
                for good in (REPORT, "https://" + "a" * 292, "https://example.com/report?pack=tester&v=2#form"):
                    self.assertEqual(self.faults(dict(entry, report=good)), "", good)
                for bad in ("http://github.com/someone/some-pack/issues", "https://", "https://" + "a" * 293,
                            "https://example.com/two words", "https://example.com/\ttab", "https://example.com/\x7f",
                            "github.com/someone", "mailto:someone@example.invalid", 5, None, [REPORT]):
                    with self.subTest(report=bad):
                        self.refused(dict(entry, report=bad), "its report is not one https:// address of at most 300 characters with no spaces")
        for other in (entry_for(data), followed_for(data), entry_for(data, changes=dict(NOTES))):
            with self.subTest(other=other):
                self.refused(dict(other, report=REPORT), "it has a report and no stage or beta")


class TheFolder(unittest.TestCase):
    """The listing is a folder: listing.json, what the packs share, and one file a pack, packs/<id>.json, so that a
    pull request that lists a pack adds a file of its own. The check joins them into one listing (check.join), as the
    install page reads it. The entries are made up."""

    def test_the_files_are_joined_the_entries_sorted_by_their_ids(self):
        files = files_of(listing(*[reserved(name) for name in ("beta", "Alpha", "8 tracks", "alpha two", "Bet")]))
        joined, faults = check.join(files)
        self.assertEqual(faults, [])
        self.assertEqual(list(joined), ["about", "categories", "packs"])
        self.assertEqual((joined["about"], joined["categories"]), (listing()["about"], listing()["categories"]))
        self.assertEqual([entry["id"] for entry in joined["packs"]], ["8 tracks", "Alpha", "alpha two", "base", "Bet", "beta"])
        self.assertEqual(check.join(dict(reversed(list(files.items())))), (joined, []))      # whatever order the files come in
        self.assertEqual(check.joined_text(joined), json.dumps(joined, indent=2, ensure_ascii=False) + "\n")

    def test_a_pack_s_file_is_named_after_its_entry_s_id_exactly(self):
        files = files_of(listing(reserved("tester")))
        for name in ("Tester", "tester ", "other"):
            with self.subTest(name=name):
                moved = dict(files)
                moved["packs/%s.json" % name] = moved.pop("packs/tester.json")
                joined, faults = check.join(moved)
                self.assertEqual(faults, ['catalog/packs/%s.json holds the entry "tester": a pack\'s file is named after its '
                                          "entry's id exactly, catalog/packs/tester.json" % name])
                self.assertEqual([entry["id"] for entry in joined["packs"]], ["base", "tester"])       # its entry is held all the same
        faults = check.join(dict(files, **{"packs/nobody.json": b'{"author": "someone"}'}))[1]
        self.assertEqual(faults, ["catalog/packs/nobody.json holds an entry with no id to name its file after"])

    def test_two_files_named_alike_but_for_capitals_are_refused(self):
        """A Windows or Mac disk keeps one of them: the review of 2026-11-25 found a Windows checkout reading main's
        wink.json alone where a pull request added Wink.json. The listing's workflow runs on Linux, and the join refuses
        the pair there, --join included."""
        files = files_of(listing(reserved("wink"), reserved("Wink")))
        joined, faults = check.join(files)
        self.assertEqual(faults, ["catalog/packs/Wink.json and catalog/packs/wink.json are named alike but for small letters "
                                  "and capitals: a Windows or Mac computer keeps only one of them, so no two ids may differ "
                                  "in that alone"])
        self.assertEqual([entry["id"] for entry in joined["packs"]], ["base", "Wink", "wink"])
        self.assertEqual(check.join(files_of(listing(reserved("wink"), reserved("wink two"))))[1], [])

    def test_a_file_named_after_a_device_windows_keeps_is_refused(self):
        """Git for Windows cannot put catalog/packs/aux.json on the disk: a checkout of the whole repository would fail
        there, the host's checks included."""
        for name in ("aux", "CON", "nul.x", "com1", "LPT9", "conin$", "con "):
            with self.subTest(name=name):
                faults = check.join(files_of(listing(reserved(name))))[1]
                device = name.split(".")[0].rstrip(" ")
                self.assertEqual(faults, ["catalog/packs/%s.json: Windows keeps the name %s for a device, and git cannot put "
                                          "that file on a Windows computer: the pack needs another id" % (name, device)])
        for name in ("auxiliary", "console", "com10", "nullify", "a nul", "lpt"):
            with self.subTest(name=name):
                self.assertEqual(check.join(files_of(listing(reserved(name))))[1], [])

    def test_any_other_file_is_refused(self):
        files = files_of(listing())
        for stray in ("README.md", "packs/notes.txt", "packs/tester.JSON", "packs/more/tester.json", "listing/listing.json", "packs.json.bak",
                      "packs/changes.json.bak", "Changes.json", "notes/changes.json"):     # changes.json is known at the folder's top alone
            with self.subTest(stray=stray):
                joined, faults = check.join(dict(files, **{stray: b"{}"}))
                self.assertEqual(faults, ["catalog/%s is no part of the listing, which is catalog/listing.json, one file a pack, "
                                          "catalog/packs/<id>.json, and maybe open-field's own notes, catalog/changes.json, "
                                          "and its bundles, catalog/bundles.json" % stray])
                self.assertEqual([entry["id"] for entry in joined["packs"]], ["base"])

    def test_listing_json_holds_the_about_and_the_categories_and_nothing_else(self):
        files = files_of(listing(reserved("tester")))
        joined, faults = check.join({path: data for path, data in files.items() if path != "listing.json"})
        self.assertEqual(faults, ["catalog/listing.json is missing: it holds the listing's about and its categories"])
        self.assertEqual(list(joined), ["packs"])
        shared = dict(json.loads(files["listing.json"]), packs=[], ours=[])
        joined, faults = check.join(dict(files, **{"listing.json": check.joined_text(shared).encode("utf-8")}))
        self.assertEqual(faults, ["catalog/listing.json holds keys other than about and categories: ours, packs"])
        self.assertEqual([entry["id"] for entry in joined["packs"]], ["base", "tester"])        # the packs are the files' alone

    def test_packs_json_is_refused_with_words_of_its_own(self):
        files = files_of(listing(reserved("tester")))
        old = check.joined_text(listing(reserved("tester"), reserved("other"))).encode("utf-8")
        joined, faults = check.join(dict(files, **{"packs.json": old}))
        self.assertEqual(faults, ["catalog/packs.json: the listing is one file a pack since 2026-11-25, and each entry goes "
                                  "into catalog/packs/<id>.json (docs/catalog.md)"])
        self.assertEqual([entry["id"] for entry in joined["packs"]], ["base", "tester"])        # nothing of it is read

    def test_a_listing_of_one_file_is_taken_only_as_the_one_before_a_change(self):
        old = listing(reserved("tester"))
        files = {"packs.json": check.joined_text(old).encode("utf-8")}
        self.assertEqual(check.join(files, old_form=True), (old, []))
        joined, faults = check.join(files)
        self.assertEqual(joined, {"packs": []})
        self.assertEqual(len(faults), 2, faults)
        self.assertIn("catalog/packs.json: the listing is one file a pack since 2026-11-25", faults[0])
        self.assertIn("catalog/listing.json is missing", faults[1])
        for more in (files_of(old), {"README.md": b"{}"}):                   # beside other files it is refused, before a change too
            with self.subTest(more=sorted(more)):
                faults = check.join(dict(files, **more), old_form=True)[1]
                self.assertIn("one file a pack since 2026-11-25", " ".join(faults))
        self.assertEqual(check.join(files_of(old), old_form=True), check.join(files_of(old)))      # a folder of today's form, read alike

    def test_a_file_that_cannot_be_read_is_refused_and_left_out(self):
        files = files_of(listing(reserved("tester")))
        for data, words in ((b"\xff\xfe{}", "catalog/packs/tester.json is not JSON in UTF-8: "),
                            (b'{"id": "tester",', "catalog/packs/tester.json is not JSON in UTF-8: "),
                            (b'["tester"]', "catalog/packs/tester.json is not a JSON object"),
                            (b'"tester"', "catalog/packs/tester.json is not a JSON object")):
            with self.subTest(data=data):
                joined, faults = check.join(dict(files, **{"packs/tester.json": data}))
                self.assertEqual(len(faults), 1, faults)
                self.assertTrue(faults[0].startswith(words), faults)
                self.assertEqual([entry["id"] for entry in joined["packs"]], ["base"])
        joined, faults = check.join(dict(files, **{"listing.json": b"[]"}))
        self.assertEqual(faults, ["catalog/listing.json is not a JSON object"])
        self.assertEqual(list(joined), ["packs"])
        said, in_order = run(joined, layout=faults)                            # the check refuses it, a fault of the whole
        self.assertFalse(in_order)
        self.assertIn("REFUSED: the listing: catalog/listing.json is not a JSON object", said)

    def test_a_folder_is_read_whole_and_a_file_as_a_listing_joined_already(self):
        files = dict(files_of(listing(reserved("tester"))), **{"packs/deep/stray.json": b"{}"})
        with tempfile.TemporaryDirectory() as folder:
            write_files(folder, files)
            self.assertEqual(check.read_folder(folder), files)
            joined, faults = check.read_listing(folder)
            self.assertEqual(faults, ["catalog/packs/deep/stray.json is no part of the listing, which is catalog/listing.json, "
                                      "one file a pack, catalog/packs/<id>.json, and maybe open-field's own notes, catalog/changes.json, "
                                      "and its bundles, catalog/bundles.json"])
            path = os.path.join(folder, "joined.json")
            with open(path, "w", encoding="utf-8") as f:
                f.write(check.joined_text(joined))
            self.assertEqual(check.read_listing(path), (joined, []))

    def test_the_dates_of_listing_are_a_joined_file_s_and_never_listing_json_s(self):
        """A joined file may hold `listed`: ids of its listed entries, each with a day. listing.json never holds it,
        nor a pack's file."""
        dated = listing(entry_for(pack("alpha")), reserved("bravo"))
        said, in_order = run(dict(dated, listed={"alpha": "2026-11-18"}))
        self.assertTrue(in_order, said)
        self.assertTrue(run(dict(dated, listed={}))[1])
        for dates, fault in (({"bravo": "2026-11-18"}, 'its listed names "bravo", which is no listed entry\'s id'),
                             ({"alpha": "2026-13-01"}, 'its listed gives "alpha" a date that is not a day YYYY-MM-DD'),
                             ({"alpha": "18 November"}, 'its listed gives "alpha" a date that is not a day YYYY-MM-DD'),
                             (["alpha"], "its listed is not an object of ids and dates")):
            with self.subTest(dates=dates):
                said, in_order = run(dict(dated, listed=dates))
                self.assertFalse(in_order, said)
                self.assertIn("REFUSED: the listing: " + fault, said)
        files = files_of(dated)
        shared = dict(json.loads(files[check.SHARED]), listed={"alpha": "2026-11-18"})
        faults = check.join(dict(files, **{check.SHARED: check.joined_text(shared).encode("utf-8")}))[1]
        self.assertEqual(faults, ["catalog/listing.json holds keys other than about and categories: listed"])
        joined = check.join(files)[0]
        self.assertNotIn(check.LISTED, joined)
        said, in_order = run(listing(dict(entry_for(pack("alpha")), listed="2026-11-18")))
        self.assertIn("REFUSED: alpha: it has keys the listing does not know: listed", said)

    def test_the_listed_ids_of_a_file_of_either_form(self):
        """The ids listed in packs.json of before 2026-11-25, its packs a list or a map, and in one pack's file."""
        entries = [entry_for(pack("alpha")), reserved("bravo"), dict(entry_for(pack("gone")), status="retired")]
        as_list = check.joined_text(listing(*entries)).encode("utf-8")
        as_map = json.dumps({"packs": {entry["id"]: {k: v for k, v in entry.items() if k != "id"} for entry in entries}}).encode("utf-8")
        self.assertEqual(check.listed_ids(as_list, True), ["alpha"])
        self.assertEqual(check.listed_ids(as_map, True), ["alpha"])
        self.assertEqual(check.listed_ids(check.joined_text(entries[0]).encode("utf-8"), False), ["alpha"])
        self.assertEqual(check.listed_ids(check.joined_text(entries[1]).encode("utf-8"), False), [])
        for unreadable in (None, b"{", b"[]", "é".encode("latin-1"), b'{"packs": 3}'):
            self.assertEqual(check.listed_ids(unreadable, True), [])


def a_bundle(**change):
    """A bundle, made up: two of the made-up listing's packs (`bundled`)."""
    bundle = {"id": "starter", "description": "Two packs for the tests.", "packs": ["alpha", "bravo"]}
    bundle.update(change)
    return {key: value for key, value in bundle.items() if value is not None}


def bundled(*bundles, entries=None):
    """The made-up listing with three listed packs, alpha, bravo, charlie, and these bundles."""
    entries = entries if entries is not None else [entry_for(pack(name)) for name in ("alpha", "bravo", "charlie")]
    return dict(listing(*entries), bundles=list(bundles))


def bundles_file(about="Bundles for the tests.", bundles=(), **more):
    return check.joined_text(dict({"about": about, "bundles": list(bundles)}, **more)).encode("utf-8")


class Bundles(unittest.TestCase):
    """A bundle is a named list of packs the install page offers in one press, curated by the maintainer alone in
    catalog/bundles.json. Its form is held with the listing as a whole, in a folder and in a joined file alike."""

    def refused(self, the_listing, words):
        said, in_order = run(the_listing)
        self.assertFalse(in_order, said)
        self.assertTrue(any(line.startswith("REFUSED: the listing: ") and words in line for line in said.splitlines()), said)

    def test_a_bundle_in_form_is_in_order_and_joined_as_written(self):
        full = a_bundle(id="Starter two", tip="Press shift.", standin="bravo", picture="starter-2.svg")
        said, in_order = run(bundled(a_bundle(), full))
        self.assertTrue(in_order, said)
        files = dict(files_of(listing(*[entry_for(pack(name)) for name in ("alpha", "bravo")])),
                     **{check.BUNDLES_FILE: bundles_file(bundles=[full, a_bundle()])})
        joined, faults = check.join(files)
        self.assertEqual(faults, [])
        self.assertEqual(list(joined), ["about", "categories", "packs", "bundles"])
        self.assertEqual(joined["bundles"], [full, a_bundle()])             # in the order written, the about left out
        self.assertTrue(run(joined)[1])

    def test_no_bundles_json_no_bundles_key(self):
        joined, faults = check.join(files_of(listing(reserved("tester"))))
        self.assertEqual(faults, [])
        self.assertNotIn(check.BUNDLES, joined)

    def test_bundles_json_holds_the_about_and_the_bundles_alone(self):
        files = files_of(listing(entry_for(pack("alpha")), entry_for(pack("bravo"))))
        for data in (b'{"bundles": []}', b'{"about": "x"}', bundles_file(more=1)):
            with self.subTest(data=data):
                joined, faults = check.join(dict(files, **{check.BUNDLES_FILE: data}))
                self.assertEqual(faults, ["catalog/bundles.json is not an object with the keys about and bundles alone: a few "
                                          "words on what a bundle is, and the bundles in the order the install page shows them"])
                self.assertNotIn(check.BUNDLES, joined)
        faults = check.join(dict(files, **{check.BUNDLES_FILE: bundles_file(about="")}))[1]
        self.assertEqual(faults, ["catalog/bundles.json: its about is not one line of plain characters"])
        faults = check.join(dict(files, **{check.BUNDLES_FILE: b"[]"}))[1]
        self.assertEqual(faults, ["catalog/bundles.json is not a JSON object"])

    def test_the_bundles_are_a_list_of_objects(self):
        self.refused(dict(bundled(), bundles={}), "its bundles are not a list")
        self.refused(bundled("starter"), "bundle 1 of catalog/bundles.json is not an object")

    def test_a_bundle_has_an_id_a_description_and_packs(self):
        for key in ("id", "description", "packs"):
            with self.subTest(key=key):
                self.refused(bundled(a_bundle(**{key: None})), "it has no %s" % key)

    def test_a_bundle_has_no_other_key(self):
        self.refused(bundled(a_bundle(author="someone")), 'the bundle "starter": it has keys a bundle does not know: author')

    def test_its_id_is_a_name_of_1_to_24_plain_characters(self):
        for name in ("", "x" * 25, "a/b", 'a"b', "a:b", " starter", "starter.", ".x", "café", 3):
            with self.subTest(name=name):
                self.refused(bundled(a_bundle(id=name)), "its id is not 1 to 24 plain characters")
        for name in ("x" * 24, "tape studio", "8 tracks & more"):
            with self.subTest(name=name):
                self.assertTrue(run(bundled(a_bundle(id=name)))[1])

    def test_no_two_bundles_alike_ignoring_capitals(self):
        self.refused(bundled(a_bundle(), a_bundle(id="Starter")),
                     'the bundle "Starter": its id is the id of the bundle "starter", in small letters or capitals')

    def test_its_description_is_1_to_140_plain_characters(self):
        for text in ("", "x" * 141, "Line one.\nLine two.", 5):
            with self.subTest(text=text):
                self.refused(bundled(a_bundle(description=text)), "its description is not one sentence of 1 to 140 plain characters")
        self.assertTrue(run(bundled(a_bundle(description="x" * 140)))[1])

    def test_its_packs_are_2_to_32_ids(self):
        many = [entry_for(pack("p%d" % n)) for n in range(33)]
        for packs in (["alpha"], [], "alpha", ["alpha", 3], [p["id"] for p in many]):
            with self.subTest(packs=packs if len(packs) < 33 else 33):
                self.refused(bundled(a_bundle(packs=packs), entries=many + [entry_for(pack("alpha"))]),
                             "its packs are not a list of 2 to 32 pack ids")
        self.assertTrue(run(bundled(a_bundle(packs=[p["id"] for p in many[:32]]), entries=many))[1])

    def test_no_pack_twice_ignoring_capitals(self):
        self.refused(bundled(a_bundle(packs=["alpha", "bravo", "alpha"])), 'it names "alpha" twice')
        self.refused(bundled(a_bundle(packs=["alpha", "bravo", "Alpha"])), 'it names "Alpha" twice')

    def test_each_pack_is_named_by_its_exact_id(self):
        self.refused(bundled(a_bundle(packs=["Alpha", "bravo"])),
                     'it names "Alpha", and the listing\'s id is "alpha": name the pack by its id exactly')

    def test_each_pack_is_listed_and_one_taken_off_comes_out_of_the_bundle_in_the_same_change(self):
        retired = dict(entry_for(pack("bravo")), status="retired")
        for the_listing in (bundled(a_bundle(packs=["alpha", "nowhere"])),
                            bundled(a_bundle(packs=["alpha", "bravo"]), entries=[entry_for(pack("alpha")), retired])):
            with self.subTest(packs=[e["id"] + ":" + e["status"] for e in the_listing["packs"]]):
                gone = "nowhere" if "nowhere" in the_listing["bundles"][0]["packs"] else "bravo"
                self.refused(the_listing, 'the bundle "starter": it names "%s", which the listing does not list: take it out '
                                          "of catalog/bundles.json in the same pull request, or leave the pack listed" % gone)

    def test_a_pack_in_the_listing_but_never_listed_has_its_own_sentence(self):
        # the base (reserved in these made-up listings, bundled in the real one) and an id held for later
        cases = ((bundled(a_bundle(packs=["alpha", "base"])), "base", "reserved"),
                 (bundled(a_bundle(packs=["alpha", "bravo"]), entries=[entry_for(pack("alpha")), reserved("bravo")]), "bravo", "reserved"))
        for the_listing, named, status in cases:
            with self.subTest(named=named):
                self.refused(the_listing, 'the bundle "starter": it names "%s", which is in the listing but is no listed pack '
                                                 '(its status is "%s"): a bundle names only listed packs, those an owner can pick' % (named, status))
        real, faults = tree_listing()
        if any(e.get("id") == check.BASE_ID and e.get("status") == "bundled" for e in real.get("packs", [])):
            listed = [e["id"] for e in real["packs"] if e.get("status") == "listed"][:1]
            if listed:
                self.refused(dict(real, bundles=[a_bundle(packs=listed + ["base"])]),
                             'it names "base", which is in the listing but is no listed pack (its status is "bundled")')

    def test_no_beta_goes_into_a_bundle(self):
        entries = [entry_for(pack("alpha")), stage_entry(pack("bravo"))]
        self.refused(bundled(a_bundle(), entries=entries), 'it names "bravo", a beta (its stage): a pack still being worked on')

    def test_its_tip_is_1_to_160_plain_characters(self):
        for tip in ("", "x" * 161, ["a tip"]):
            with self.subTest(tip=tip):
                self.refused(bundled(a_bundle(tip=tip)), "its tip is not 1 to 160 plain characters")
        self.assertTrue(run(bundled(a_bundle(tip="x" * 160)))[1])

    def test_its_standin_is_one_of_its_own_packs(self):
        for standin in ("charlie", "Alpha", 1):
            with self.subTest(standin=standin):
                self.refused(bundled(a_bundle(standin=standin)), "is not one of its own packs")
        self.assertTrue(run(bundled(a_bundle(standin="alpha")))[1])

    def test_its_picture_is_an_svg_name_of_small_letters_digits_and_dashes(self):
        for picture in ("Starter.svg", "starter.png", "starter", "a b.svg", "../x.svg", "x/y.svg", ".svg", 1):
            with self.subTest(picture=picture):
                self.refused(bundled(a_bundle(picture=picture)), "is not a file name of small letters, digits and dashes ending in .svg")
        for picture in ("essentials.svg", "tape-studio-2.svg"):
            self.assertTrue(run(bundled(a_bundle(picture=picture)))[1])

    def test_a_joined_file_and_a_folder_are_held_alike(self):
        bad = a_bundle(packs=["alpha", "nowhere"])
        files = dict(files_of(listing(entry_for(pack("alpha")), entry_for(pack("bravo")))),
                     **{check.BUNDLES_FILE: bundles_file(bundles=[bad])})
        with tempfile.TemporaryDirectory() as folder:
            write_files(folder, files)
            joined, faults = check.read_listing(folder)
            self.assertEqual(faults, [])
            said, in_order = run(joined, layout=faults)
            self.assertFalse(in_order)
            path = os.path.join(folder, "joined.json")
            with open(path, "w", encoding="utf-8") as f:
                f.write(check.joined_text(joined))
            again = check.read_listing(path)[0]
            self.assertEqual(run(again), (said, in_order))
            self.assertIn('it names "nowhere", which the listing does not list', said)

    def test_join_writes_the_bundles(self):
        files = dict(files_of(listing(entry_for(pack("alpha")), entry_for(pack("bravo")))),
                     **{check.BUNDLES_FILE: bundles_file(bundles=[a_bundle()])})
        with tempfile.TemporaryDirectory() as folder:
            write_files(folder, files)
            out = os.path.join(folder, "packs.json")
            with redirect_stdout(io.StringIO()), mock.patch.object(check, "listed_dates", return_value=(None, "no history here")):
                self.assertEqual(check.main(["--catalog", folder, "--join", out]), 0)     # no git started: the dates left out
            self.assertEqual(check.read_json(out)[check.BUNDLES], [a_bundle()])


class TheCommand(unittest.TestCase):
    def main(self, *argv):
        out = io.StringIO()
        with redirect_stdout(out):
            answer = check.main(list(argv))
        return answer, out.getvalue()

    def test_it_answers_0_for_a_listing_in_order_and_1_otherwise(self):
        with tempfile.TemporaryDirectory() as folder:
            good, bad, odd = (os.path.join(folder, name) for name in ("good.json", "bad.json", "odd.json"))
            for path, value in ((good, listing()), (bad, listing(entry_for(pack(), id="a/b"))), (odd, ["not a listing"])):
                with open(path, "w", encoding="utf-8") as f:
                    json.dump(value, f)
            self.assertEqual(self.main("--catalog", good)[0], 0)
            answer, said = self.main("--catalog", bad)
            self.assertEqual(answer, 1)
            self.assertIn("REFUSED", said)
            self.assertEqual(self.main("--catalog", good, "--before", odd)[0], 1)
            self.assertEqual(self.main("--catalog", os.path.join(folder, "missing.json"))[0], 1)

    def test_a_folder_s_faults_are_refused_beside_every_other_check(self):
        with tempfile.TemporaryDirectory() as folder:
            write_files(folder, files_of(listing(reserved("tester"))))
            answer, said = self.main("--catalog", folder)
            self.assertEqual(answer, 0, said)
            self.assertIn("ok: tester (reserved)", said)
            write_files(folder, {"notes.txt": b"", "packs/other.json": check.joined_text(reserved("misnamed")).encode("utf-8")})
            answer, said = self.main("--catalog", folder)
            self.assertEqual(answer, 1)
            self.assertIn("REFUSED: the listing: catalog/notes.txt is no part of the listing", said)
            self.assertIn('REFUSED: the listing: catalog/packs/other.json holds the entry "misnamed"', said)
            self.assertIn("ok: misnamed (reserved)", said)                      # its entry is held all the same
            self.assertTrue(said.endswith("3 entries, REFUSED\n"), said)

    def test_join_writes_the_listing_joined_into_one_file_and_checks_nothing_else(self):
        the_listing = listing(reserved("zed"), dict(reserved("tester"), categories=["nowhere"]))      # tester is out of form
        with tempfile.TemporaryDirectory() as folder:
            catalog, out = os.path.join(folder, "catalog"), os.path.join(folder, "packs.json")
            write_files(catalog, files_of(the_listing))
            answer, said = self.main("--catalog", catalog, "--join", out)
            self.assertEqual(answer, 0, said)                                   # a folder no commit holds: no dates, and why
            self.assertRegex(said, r"\Athe dates of first listing are left out: [^\n]+\nthe listing joined into %s: 3 entries\n\Z"
                             % re.escape(out))
            with open(out, encoding="utf-8", newline="") as f:
                written = f.read()
            self.assertEqual(written, check.joined_text(dict(the_listing, packs=[the_listing["packs"][n] for n in (0, 2, 1)])))
            self.assertEqual(json.loads(written), check.join(files_of(the_listing))[0])
            answer, said = self.main("--catalog", catalog)                       # the check itself refuses tester
            self.assertEqual(answer, 1)
            self.assertIn("REFUSED: tester: its categories are not", said)

    def test_join_writes_nothing_when_the_folder_has_a_fault(self):
        with tempfile.TemporaryDirectory() as folder:
            catalog, out = os.path.join(folder, "catalog"), os.path.join(folder, "packs.json")
            write_files(catalog, dict(files_of(listing()), **{"packs.json": check.joined_text(listing()).encode("utf-8")}))
            answer, said = self.main("--catalog", catalog, "--join", out)
            self.assertEqual(answer, 1)
            self.assertIn("REFUSED: the listing: catalog/packs.json: the listing is one file a pack since 2026-11-25", said)
            self.assertFalse(os.path.exists(out))

    def test_the_listing_before_may_be_a_folder_of_either_form_or_one_file(self):
        old = listing(reserved("tester"))
        with tempfile.TemporaryDirectory() as folder:
            now, then, then_old, joined = (os.path.join(folder, name) for name in ("now", "then", "then-old", "joined.json"))
            write_files(now, files_of(listing(reserved("tester"), reserved("added"))))
            write_files(then, files_of(old))
            write_files(then_old, {"packs.json": check.joined_text(old).encode("utf-8")})
            with open(joined, "w", encoding="utf-8") as f:
                f.write(check.joined_text(old))
            for before in (then, then_old, joined):
                with self.subTest(before=os.path.basename(before)):
                    answer, said = self.main("--catalog", now, "--before", before)
                    self.assertEqual(answer, 0, said)
            answer, said = self.main("--catalog", then, "--before", now)
            self.assertEqual(answer, 1)
            self.assertIn("REFUSED: added: it was taken out", said)
            answer, said = self.main("--catalog", then_old)                      # the listing of today is never one file
            self.assertEqual(answer, 1)
            self.assertIn("REFUSED: the listing: catalog/packs.json: the listing is one file a pack since 2026-11-25", said)
            write_files(then, {"stray.txt": b""})
            answer, said = self.main("--catalog", now, "--before", then)
            self.assertEqual(answer, 1)
            self.assertIn("REFUSED: the listing before the change: catalog/stray.txt is no part of the listing", said)


def removed(folder):
    """A folder taken away, with the files git makes read-only in it."""
    for where, _folders, names in os.walk(folder):
        for name in names:
            os.chmod(os.path.join(where, name), stat.S_IREAD | stat.S_IWRITE)
    shutil.rmtree(folder, ignore_errors=True)


class TwoListingsAtOnce(unittest.TestCase):
    """The owner's ask: two pull requests that each list a pack, open at once, merge with no clash. Each adds a file
    of its own, so git merges them, and the listing they make together holds both and is in order. Beside it, what
    the listing as one file did: the same two entries, each put at the end of one packs.json, clash. All in one git
    repository of its own, made in one go by git fast-import, with no network."""

    NAME, EMAIL = "open-field tests", "tests@example.invalid"
    ONE, TWO = reserved("merge one", "mergeone"), reserved("merge two", "mergetwo")

    @classmethod
    def git(cls, *words, given=None):
        return subprocess.run([cls.git_path, "-c", "user.name=" + cls.NAME, "-c", "user.email=" + cls.EMAIL] + list(words),
                              input=given, capture_output=True, env=cls.env, cwd=cls.folder, timeout=60)

    @classmethod
    def setUpClass(cls):
        cls.git_path = shutil.which("git")
        if not cls.git_path:
            raise unittest.SkipTest("git is needed")
        cls.env = {key: value for key, value in os.environ.items() if not key.startswith("GIT_")}    # no repository of a hook's
        cls.folder = os.getcwd()
        version = re.search(rb"(\d+)\.(\d+)", cls.git("version").stdout)
        if not version or (int(version.group(1)), int(version.group(2))) < (2, 38):
            raise unittest.SkipTest("git merge-tree --write-tree needs git 2.38 or later")
        cls.folder = tempfile.mkdtemp(prefix="open-field-merge-")
        cls.addClassCleanup(removed, cls.folder)
        empty = os.path.join(cls.folder, "config")
        open(empty, "wb").close()
        cls.env.update(GIT_CONFIG_GLOBAL=empty, GIT_CONFIG_NOSYSTEM="1")     # none of this computer's settings
        cls.git("init", "-q", "--bare", "repository")
        cls.folder = os.path.join(cls.folder, "repository")
        cls.listing = tree_listing()[0]

        def joined_with(entry):
            return check.joined_text(dict(cls.listing, packs=cls.listing["packs"] + [entry])).encode("utf-8")
        base = {"catalog/" + path: data for path, data in check.read_folder(check.CATALOG).items()}
        base["packs.json"] = check.joined_text(cls.listing).encode("utf-8")
        branches = (("base", None, base),
                    ("one", "base", {"catalog/packs/merge one.json": check.joined_text(cls.ONE).encode("utf-8")}),
                    ("two", "base", {"catalog/packs/merge two.json": check.joined_text(cls.TWO).encode("utf-8")}),
                    ("joined-one", "base", {"packs.json": joined_with(cls.ONE)}),
                    ("joined-two", "base", {"packs.json": joined_with(cls.TWO)}))
        stream = b""
        for branch, parent, files in branches:
            stream += b"commit refs/heads/%s\ncommitter %s <%s> 0 +0000\ndata 1\n%s\n" % (
                branch.encode(), cls.NAME.encode(), cls.EMAIL.encode(), branch[:1].encode())
            stream += b"from refs/heads/%s\n" % parent.encode() if parent else b""
            for path, data in files.items():
                stream += b"M 100644 inline %s\ndata %d\n%s\n" % (json.dumps(path).encode(), len(data), data)
        made = cls.git("fast-import", "--quiet", given=stream)
        assert made.returncode == 0, made.stderr
        cls.merged = cls.git("merge-tree", "--write-tree", "one", "two")
        cls.clashed = cls.git("merge-tree", "--write-tree", "joined-one", "joined-two")

    def test_two_files_of_their_own_merge_and_the_listing_holds_both(self):
        self.assertEqual(self.merged.returncode, 0, self.merged.stdout + self.merged.stderr)
        tree = self.merged.stdout.split()[0].decode()
        archive = self.git("archive", "--format=tar", tree, "catalog")
        self.assertEqual(archive.returncode, 0, archive.stderr)
        files = {}
        with tarfile.open(fileobj=io.BytesIO(archive.stdout)) as tar:
            for member in tar.getmembers():
                if member.isfile():
                    files[member.name[len("catalog/"):]] = tar.extractfile(member).read()
        joined, faults = check.join(files)
        self.assertEqual(faults, [])
        ids = [entry["id"] for entry in joined["packs"]]
        self.assertEqual(sorted(ids), sorted([entry["id"] for entry in self.listing["packs"]] + ["merge one", "merge two"]))
        said, in_order = run(joined)
        self.assertTrue(in_order, said)
        self.assertIn("ok: merge one (reserved)", said)
        self.assertIn("ok: merge two (reserved)", said)

    def test_the_same_two_entries_at_the_end_of_one_file_clash(self):
        self.assertEqual(self.clashed.returncode, 1, self.clashed.stdout + self.clashed.stderr)
        self.assertIn(b"CONFLICT (content): Merge conflict in packs.json", self.clashed.stdout)


def committed_at(text):
    """A date and time with its offset, as git fast-import takes a committer's: <seconds> <+hhmm>."""
    when = datetime.datetime.fromisoformat(text)
    minutes = int(when.utcoffset().total_seconds()) // 60
    return b"%d %s%02d%02d" % (int(when.timestamp()), b"-" if minutes < 0 else b"+", abs(minutes) // 60, abs(minutes) % 60)


class TheDatesOfListing(unittest.TestCase):
    """--join writes beside the packs the date each listed pack was first listed (check.listed_dates): the committer's
    date, in UTC, of the first commit of HEAD's first-parent history in which its entry is listed, in the listing of
    either form, packs.json before 2026-11-25 and one file a pack since. All in one small git repository of its own,
    made once by git fast-import, and a shallow clone of it, with no network."""

    NAME, EMAIL = "open-field tests", "tests@example.invalid"
    ALPHA, GONE, DELTA = entry_for(pack("alpha")), entry_for(pack("gone")), entry_for(pack("delta"))
    BRAVO, CHARLIE = entry_for(pack("bravo")), entry_for(pack("charlie"))
    HOTEL, INDIA, JULIET = stage_entry(pack("hotel")), stage_entry(pack("india")), entry_for(pack("juliet"))   # in a folder of their own, beta/catalog
    HOTEL_STABLE = {key: value for key, value in HOTEL.items() if key not in ("stage", "report")}

    @classmethod
    def git(cls, *words, given=None, where=None):
        made = subprocess.run([cls.git_path] + list(words), input=given, capture_output=True, cwd=where or cls.folder, timeout=60)
        assert made.returncode == 0, made.stderr
        return made.stdout

    @classmethod
    def setUpClass(cls):
        cls.git_path = shutil.which("git")
        if not cls.git_path:
            raise unittest.SkipTest("git is needed")
        cls.folder = tempfile.mkdtemp(prefix="open-field-dates-")
        cls.addClassCleanup(removed, cls.folder)
        empty = os.path.join(cls.folder, "config")
        open(empty, "wb").close()
        env = {key: value for key, value in os.environ.items() if not key.startswith("GIT_")}   # no repository of a hook's
        env.update(GIT_CONFIG_GLOBAL=empty, GIT_CONFIG_NOSYSTEM="1",    # and none of this computer's settings, for the check's calls too,
                   GIT_CEILING_DIRECTORIES=os.path.dirname(cls.folder))  # nor a repository the temporary folder lies in
        patched = mock.patch.dict(os.environ, env, clear=True)
        patched.start()
        cls.addClassCleanup(patched.stop)
        version = re.search(rb"(\d+)\.(\d+)", cls.git("version"))
        if not version or (int(version.group(1)), int(version.group(2))) < (2, 31):
            raise unittest.SkipTest("git log --diff-merges needs git 2.31 or later")

        def text(value):
            return check.joined_text(value).encode("utf-8")
        old_form = {"catalog/" + path: data for path, data in files_of(listing(cls.ALPHA, cls.BRAVO, reserved("charlie"), cls.GONE)).items()}
        betas = {"beta/catalog/" + path: data for path, data in files_of(listing(cls.HOTEL, cls.INDIA, cls.JULIET)).items()}
        commits = (    # (mark, branch, committed, its first parent, the one it merges, the files it writes, or deletes with None)
            (1, "main", "2026-11-18T21:50:00+00:00", None, None,
             {"catalog/packs.json": text(listing(cls.ALPHA, reserved("bravo"), cls.GONE)),
              "packs/stray.json": text(dict(cls.ALPHA, id="stray"))}),                        # outside the listing's folder
            (2, "main", "2026-11-21T00:30:00+01:00", 1, None,                                   # the 20th in UTC
             {"catalog/packs.json": text(listing(cls.ALPHA, cls.BRAVO, cls.GONE))}),
            (3, "main", "2026-11-25T15:07:12+01:00", 2, None, dict(old_form, **{"catalog/packs.json": None})),
            (4, "main", "2026-11-27T09:00:00+00:00", 3, None,
             {"catalog/packs/charlie.json": text(cls.CHARLIE), "catalog/packs/gone.json": text(dict(cls.GONE, status="retired"))}),
            (5, "side", "2026-11-28T09:00:00+00:00", 4, None, {"catalog/packs/delta.json": text(cls.DELTA)}),
            (6, "main", "2026-11-30T09:00:00+00:00", 4, 5, {"catalog/packs/delta.json": text(cls.DELTA)}),
            (7, "main", "2026-12-01T10:00:00+00:00", 6, None, betas),                       # hotel and india listed as betas
            (8, "main", "2026-12-03T10:00:00+00:00", 7, None, {"beta/catalog/packs/hotel.json": text(cls.HOTEL_STABLE)}))
        stream = b""
        for mark, branch, committed, parent, merged, files in commits:
            stream += b"commit refs/heads/%s\nmark :%d\ncommitter %s <%s> %s\ndata 1\n%d\n" % (
                branch.encode(), mark, cls.NAME.encode(), cls.EMAIL.encode(), committed_at(committed), mark)
            stream += (b"from :%d\n" % parent if parent else b"") + (b"merge :%d\n" % merged if merged else b"")
            for path, data in files.items():
                if data is None:
                    stream += b"D %s\n" % json.dumps(path).encode()
                else:
                    stream += b"M 100644 inline %s\ndata %d\n%s\n" % (json.dumps(path).encode(), len(data), data)
        cls.git("init", "-q", "--initial-branch=main", "repository")
        cls.repository = os.path.join(cls.folder, "repository")
        cls.git("fast-import", "--quiet", given=stream, where=cls.repository)
        cls.git("reset", "-q", "--hard", where=cls.repository)
        cls.git("clone", "-q", "--depth", "1", pathlib.Path(cls.repository).as_uri(), "shallow")
        cls.catalog = os.path.join(cls.repository, "catalog")

    def join(self, catalog):
        out = os.path.join(tempfile.mkdtemp(dir=self.folder), "packs.json")
        said = io.StringIO()
        with redirect_stdout(said):
            answer = check.main(["--catalog", catalog, "--join", out])
        with open(out, encoding="utf-8") as f:
            return answer, said.getvalue(), json.load(f)

    def test_each_pack_s_date_is_the_first_commit_that_lists_it(self):
        """alpha and gone listed in the first commit; bravo reserved first, listed by a commit of the 21st at +01:00,
        the 20th in UTC; the folder moved to one file a pack with no date changed; charlie reserved there and listed
        later; delta listed on a side branch and dated by the merge into main. Nothing outside the folder is read."""
        self.assertEqual(check.listed_dates(self.catalog), ({"alpha": "2026-11-18", "gone": "2026-11-18", "bravo": "2026-11-20",
                                                             "charlie": "2026-11-27", "delta": "2026-11-30"}, None))

    def test_a_beta_has_no_date_until_it_drops_its_stage(self):
        """hotel and india listed as betas on the 1st, hotel gone stable on the 3rd, juliet listed stable on the 1st:
        a beta has no date, and one that went stable the first day it is listed without its stage."""
        catalog = os.path.join(self.repository, "beta", "catalog")
        dates = {"hotel": "2026-12-03", "juliet": "2026-12-01"}
        self.assertEqual(check.listed_dates(catalog), (dates, None))
        answer, said, joined = self.join(catalog)
        self.assertEqual(answer, 0, said)
        self.assertTrue(said.endswith(": 4 entries, 2 of its 2 listed dated from git's history\n"), said)
        self.assertEqual(joined[check.LISTED], dates)
        lines, in_order = check.check(joined, FIRMWARES)
        self.assertTrue(in_order, "\n".join(lines))
        self.assertEqual(check.with_dates(joined, dict(dates, india="2026-12-01"))[check.LISTED], dates)
        lines, in_order = check.check(dict(joined, **{check.LISTED: dict(dates, india="2026-12-01")}), FIRMWARES)
        self.assertFalse(in_order)
        self.assertIn('REFUSED: the listing: its listed names "india", a beta (its stage): a beta has no date of listing until it '
                      "drops its stage", lines)

    def test_the_joined_file_dates_its_listed_entries_alone_and_its_check_takes_them(self):
        answer, said, joined = self.join(self.catalog)                  # gone is retired, base reserved: no date
        self.assertEqual(answer, 0, said)
        self.assertTrue(said.endswith(": 6 entries, 4 of its 4 listed dated from git's history\n"), said)
        self.assertEqual(list(joined), ["about", "categories", "packs", check.LISTED])
        self.assertEqual(joined[check.LISTED], {"alpha": "2026-11-18", "bravo": "2026-11-20", "charlie": "2026-11-27", "delta": "2026-11-30"})
        self.assertEqual(dict(joined, **{check.LISTED: {}}), check.with_dates(check.join(check.read_folder(self.catalog))[0], {}))
        lines, in_order = check.check(joined, FIRMWARES)
        self.assertTrue(in_order, "\n".join(lines))

    def test_with_no_history_there_are_no_dates_and_the_join_says_why(self):
        shallow = os.path.join(self.folder, "shallow", "catalog")
        untracked = os.path.join(self.repository, "elsewhere")
        write_files(untracked, files_of(listing(self.ALPHA)))
        for catalog, git, why in ((shallow, "git", "the history is shallow"),
                                  (untracked, "git", "no commit of HEAD's history holds the folder elsewhere/"),
                                  (self.catalog, os.path.join(self.folder, "no-git"), "git is not at hand"),
                                  (self.folder, "git", "git rev-parse answered ")):
            with self.subTest(why=why):
                dates, said = check.listed_dates(catalog, git)
                self.assertIsNone(dates)
                self.assertTrue(said.startswith(why), said)
        answer, said, joined = self.join(shallow)
        self.assertEqual(answer, 0, said)
        self.assertTrue(said.startswith("the dates of first listing are left out: the history is shallow"), said)
        self.assertEqual(len(said.splitlines()), 2, said)
        self.assertNotIn(check.LISTED, joined)
        self.assertEqual([entry["id"] for entry in joined["packs"]], ["alpha", "base", "bravo", "charlie", "delta", "gone"])


def built_folders():
    named = os.environ.get("OPEN_FIELD_PACKS", "")
    folders = [f for f in named.split(os.pathsep) if f] if named else [os.path.join(ROOT, "out", "packs"), os.path.join(ROOT, "out", "examples")]
    return [f for f in folders if os.path.isdir(f)]


class ABundledEntry(unittest.TestCase):
    """base.pack lies in this repository beside the install page, which puts it on every unit it installs: its entry
    is `bundled`, and the check holds it to that file every time, with nothing downloaded."""

    @classmethod
    def setUpClass(cls):
        cls.listing = tree_listing()[0]
        cls.base = next(entry for entry in cls.listing["packs"] if entry["id"] == "base")

    def test_the_tree_s_base_is_bundled_and_held_to_the_file_beside_the_install_page(self):
        self.assertEqual((self.base["status"], self.base["path"]), ("bundled", "builder/base.pack"))
        said, in_order = run(copy.deepcopy(self.listing))
        self.assertTrue(in_order, said)
        self.assertIn("ok: base (bundled, its file held)", said)
        with open(os.path.join(ROOT, "builder", "base.pack"), "rb") as f:
            data = f.read()
        with open(os.path.join(ROOT, "builder", "base-pack.json"), encoding="utf-8") as f:
            named = json.load(f)
        with open(os.path.join(ROOT, "packs", "built.json"), encoding="utf-8") as f:
            built = json.load(f)["files"]["base.pack"]
        for said_of_it in ({"bytes": named["bytes"], "sha256": named["sha256"]}, {"bytes": built["bytes"], "sha256": built["sha256"]}):
            self.assertEqual(said_of_it, {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()})
        self.assertEqual((self.base["bytes"], self.base["sha256"], self.base["version"]), (len(data), hashlib.sha256(data).hexdigest(), named["version"]))
        self.assertEqual([entry["id"] for entry in self.listing["packs"] if entry["status"] == "bundled"], ["base"])

    def test_it_lies_beside_the_install_page_and_names_no_repository(self):
        said, in_order = run(listing(dict(self.base, path="packs/base.pack")))
        self.assertFalse(in_order)
        self.assertIn("its path begins with builder/", said)
        said, in_order = run(listing(dict(self.base, repository=REPOSITORY, commit=COMMIT)))
        self.assertFalse(in_order)
        self.assertIn("a bundled entry names no repository or commit", said)

    def test_its_file_is_read_from_this_repository_and_never_downloaded(self):
        def get(url):
            raise AssertionError("asked for %s" % url)
        said, in_order = run(listing(dict(self.base, id="base2", path="builder/no such file.pack")), download=True, get=get)
        self.assertFalse(in_order)
        self.assertIn("its file is not in this repository at builder/no such file.pack", said)

    def test_a_reserved_entry_may_become_bundled_and_a_listed_one_may_not(self):
        def alone(entry):
            return {"about": "A listing for the tests.", "categories": {"library": "library"}, "packs": [entry]}
        reserved = dict({key: self.base[key] for key in check.ALWAYS}, status="reserved", offers_level=3)
        said, in_order = run(alone(copy.deepcopy(self.base)), before=alone(reserved))       # the step of 2026-11-18
        self.assertTrue(in_order, said)
        listed = dict(copy.deepcopy(self.base), status="listed", repository=REPOSITORY, commit=COMMIT)
        said, in_order = run(alone(copy.deepcopy(self.base)), before=alone(listed))
        self.assertFalse(in_order)
        self.assertIn("its status moved back, from listed to bundled", said)


class TheListingHeldToBuiltFiles(unittest.TestCase):
    @unittest.skipUnless(built_folders(), "no built pack files: tools/build_all.py, or OPEN_FIELD_PACKS")
    def test_every_entry_this_repository_builds_is_the_file_a_build_gives(self):
        the_listing = tree_listing()[0]
        # a listed pack's file is built in its own repository: .github/workflows/listing.yml downloads and holds it
        the_listing["packs"] = [entry for entry in the_listing["packs"] if entry["status"] != "listed"]
        the_listing.pop(check.BUNDLES, None)                # a bundle names listed packs alone: they leave with them
        said, in_order = run(copy.deepcopy(the_listing), folders=built_folders())
        self.assertTrue(in_order, said)
        self.assertEqual(said.count("its file held"), sum(1 for e in the_listing["packs"] if e.get("sha256") and e["status"] != "retired"))


if __name__ == "__main__":
    unittest.main()
