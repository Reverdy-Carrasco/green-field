#!/usr/bin/env python3
"""Check the listing of packs, the folder catalog/: what the install page offers an owner (docs/catalog.md).

  python -I tools/catalog_check.py                                  # the listing's form: every entry, every name held once
  python -I tools/catalog_check.py --files out/packs --files out/examples   # and the entries of each author with a file there held to their files
  python -I tools/catalog_check.py --fetch                          # and every listed entry held to its file, downloaded at its commit or from its branch
  python -I tools/catalog_check.py --before before/catalog --fetch  # a pull request: against the listing before it, fetching what changed
  python -I tools/catalog_check.py --join builder/packs.json        # the listing joined into one file, as the install page reads it

The listing is a folder of files. catalog/listing.json holds what the packs share, its about and its categories. Each
pack has a file of its own, catalog/packs/<id>.json: its one entry, the file named after the entry's id exactly. So a
pull request that lists a pack adds a file of its own, and two of them never change the same file. The check joins the
files into one listing, the entries sorted by their ids, and holds that listing. It holds the folder too: a file that
is not JSON in UTF-8 or not an object, a pack's file not named after its entry's id, a listing.json that is missing or
holds more than the about and the categories, two pack files named alike but for small letters and capitals, a
pack file named after a device Windows keeps (con, aux, nul, com1 and the like: git cannot put it on a Windows
computer), and any other file but catalog/changes.json, open-field's own notes (below), and catalog/bundles.json, the
bundles (below), are refused. The listing was one file,
catalog/packs.json, before 2026-11-25: that file is refused with words of its own, and only a listing before a change
(`--before`) may still be one. With `--join`, the joined listing is written into one file when the folder is in order,
and nothing else is checked: the install page reads that file beside it, as packs.json. That file also holds, as
`listed`, the date each listed pack was first listed, read from the history of the git repository the folder lies in
(`listed_dates`); with no history to read, a shallow one or git failing, it holds none, and the join says why.

An entry names a pack file that lies in its author's own repository, at one commit, with the file's SHA-256; nothing
of a pack is copied into this repository, but base.pack. An entry is `reserved` (its id and its folders held, no file
to offer yet), `bundled` (its file lies in this repository beside the install page, under builder/, and the page puts
it on every unit it installs: base.pack alone), `listed` (offered on the install page) or `retired` (no longer
offered; its id and its folders stay held for good). It only moves that way.

A listed or retired entry may follow a branch instead (`follow`, the branch's name): its file is the one at the head
of that branch, as it stands when the install page opens, so its author puts out a new version with a commit and no
pull request. A followed entry names no commit, SHA-256, size, places or level: the page reads them from the file.
Its `version` is the lowest the page takes, its `needs` and its `folders` the most the file may ask for.

A pack that takes a new name is a new entry that names the old one (`formerly`, the old id): a listed or retired
entry, its former id the id of a retired entry of the same listing, spelled alike, that names no former id of its own.
No two entries name the same former id, and once named it never changes nor goes away; with `--before`, the entry it
names was listed or retired in the listing before, never new in the same change. The install page and the like
counter count the new entry's likes under its former id, so they carry over, and the page takes the old file
(`<former id>.pack`) off a unit before it puts the new one on. A former id comes with the entry's first listing: an
entry listed before under its own id keeps its likes there.

What is held, with nothing but this repository:

- the form of every entry, and that it holds the fields its status asks for and no other;
- that no two entries share an id or a folder, in small letters or capitals, and that no folder takes a name the
  firmware, the loader or the base already shows in the disk mode; the names fx and lfo are kept for the entries
  whose ids are `fx train` and `lfo`, whoever their author (the base showed those folders itself up to version 20,
  and from 21 they are those packs' folders; an id never changes and no two entries share one);
- that every pack an entry needs is in the listing, and that no pack needs a level the listed base does not offer.

A bundled entry is always held to its file in this repository. With a pack file at hand (`--files`, or `--fetch`,
which downloads it from its repository at the entry's commit):
its size and its SHA-256, and that what the file says of itself is what the entry says: its name, its version, the
firmware it is for, how many places of the firmware it changes, the packs it needs, the level of the base it needs
or offers, the folders its card asks for. The file is read by tools/pack_build.py, as `check` reads it. And that its
card asks for nothing the listing's base for its firmware is too old to serve (BASE_SINCE: an ask of places that gives
way needs base 31 or later, an ask of options base 32 or later), which is no level: an older base of the same level
leaves that ask aside and runs the rest of the pack.
An entry's picture (a transparent PNG thumbnail, 5:4, at most 600x480 and 100 KB) is held the same way, from the same
repository at the same commit: its size, its SHA-256, and what its IHDR and chunks say. A followed entry's picture
names its path alone, and its file is the one at the head of the branch, downloaded with the pack's: held to all of
that but the size and the SHA-256 it does not name, and to 100 KB at most.

A listed or bundled entry may also name its `changes`, what is new in each version, which the install page shows. A
listed entry's, pinned or followed, name a path alone, a .json file in the pack's own repository, so that its author
changes the notes without a pull request here: read at the head of the branch a followed entry follows, and at the
head of the repository's default branch (the ref HEAD) for a pinned one, never at its commit. That file, downloaded
with the pack's, is held to 64 KB at most, JSON in UTF-8, an object whose one key `changes` holds a list, newest
first: one to thirty notes, each a `version` (from 1, each lower than the one before), its `items` (one to eight lines
of one to 160 plain characters) and maybe a `date` (YYYY-MM-DD, one the calendar has). A followed entry's versions are
at most the version in the pack file's header; a pinned entry's default branch may be ahead of its pin, so its notes
may go above the entry's version (the page leaves those out). The base's notes, open-field's own, lie in a file of
their own, catalog/changes.json, an object whose one key `changes` holds the list under the same rules, its versions at
most the base entry's own, each note naming the `release` it came out in too (0.0 to 999.999), which no other's does.
The join puts that list into the base's joined entry, as `changes`, where the install page reads it. The base's file,
catalog/packs/base.json, holds none: it is one of the release's own files (tools/build_all.py), which change only at a
release, and a note may be mended with no release.

A listed entry, pinned or followed, may also name its `manual`, which the install page shows in a panel: a path alone,
a .md file in the pack's own repository, read where its changes file is read (the head of the branch it follows, or of
the default branch), so that its author changes it without a pull request here. That file, downloaded with the
pack's, is held to 64 KB at most, text in UTF-8 with no NUL character, and at most twelve pictures, each a Markdown
image alone on its line (outside a fenced block), which are counted and not downloaded. The base names none. Beside
its path it may name `unit`, a second such file laid out on the unit's own screen instead of the first: judged, read
and held exactly as the path is. A `unit` with no path is refused.

A listed entry may also name `files`, none to eight: extra files of its repository that the install page puts into the
pack's own folders (`to`, under user/pf/, its first part one of the entry's folders' places). A pinned entry names each
one's SHA-256 and size, held like the pack's wherever the pack is downloaded; a followed entry's names a path and a `to`.

A listed entry may be a beta, which owners try before it is stable, in one of two forms. A pack still being worked on
names its `stage`, "beta", its one value: it follows a branch, names its changes and has no beta block. A stable
entry, pinned or followed, may name a `beta`, its next version in test: {"follow": a branch, another than the one the
entry follows}, and a `path` when its file lies elsewhere on that branch; it names its changes too. With `--fetch`, the
file at the head of the beta's branch is held as a followed entry's file is, against the entry, and its version is
above the stable one (the entry's version, or its followed file's): a file that is not is not offered, which is no
fault, and the check says it is not ahead. Its files (the entry's `files`) and its notes (the entry's changes file)
are read from the same branch and held as a followed entry's. Either form may name its `report`, where its testers tell
its maker: one https:// address of at most 300 characters with no spaces. With `--before`, an entry that was listed
with no stage never gains one: a beta goes one way, to stable, dropping its stage (and maybe pinning a commit) in one
change. The date of listing of a beta is the day it went stable.

With `--files`, an author whose file lies in one of the folders is held whole: every entry of theirs that names a file
is held to it, and one whose file is not there is refused. So the entries whose files a build of this repository
makes are all held when the folders of that build are given, and an author's own are when their file is. An entry of
an author with no file there is held to its form only, and its line says so. Folders that hold no entry's file at all
are refused.

A followed entry's file (`--files`, or `--fetch`, which downloads it from the head of its branch) is held as the
install page holds it in the owner's browser before it offers it: at most 2 MB; a pack of format 3 whose header's
sizes and checksum are the file's, its lists readable, its card where the header says; its name the entry's id; built
for the entry's firmware; its version at least the entry's; no pack needed that the entry's `needs` do not name; no
level of the base above the one the listed base offers; no folder that the entry's `folders` do not name. Its card,
its release and the base's version it needs are held as a pinned file's are (the page does not hold the version: it
puts the listed base on the unit with every pack).

A bundle is a named list of packs that the install page offers in one press, curated by the maintainer alone in
catalog/bundles.json: an object with an `about` and its `bundles`, a list in the order the page shows them. Joined,
the listing holds that list as `bundles` (the about is not joined); with no bundles.json it holds none. A bundle has
an `id` (1 to 24 plain characters, as a file's name may have them; no two alike in small letters or capitals), a
`description` (1 to 140 plain characters) and its `packs` (2 to 32 ids, none twice, each the exact id of a listed
entry with no stage), and may have a `tip` (1 to 160 plain characters), a `standin` (one of its own packs, whose
picture the page shows) and a `picture` (small letters, digits and dashes, .svg, a file in builder/bundles/: a drawing, which the
publication check reads; a picture of pixels it cannot judge). A pull
request that takes a pack off the listing takes it out of the bundles too, or the listing is refused.

A listing joined into one holds its about, its categories and its packs, and nothing else but, written by `--join`,
the dates of listing: ids of its listed entries, each with a date YYYY-MM-DD, and the bundles. Every entry is held by the same rules,
whoever its author. The author `open-field` is the base's and the examples', which lie in this repository: an entry
that names a repository is listed under its maker's own name, never under this project's.

With `--before`, the listing before the change, its folder or one file (a listing of before 2026-11-25 included): no
entry is taken out, no status moves back, an id is never changed, a former id never changes nor goes away, is not
named first by an entry listed before and names an entry listed or retired before the change, a new file comes with
a higher version, and no
version goes down (a followed entry's lowest included). Only the packs of the listing before are read: a key at its
top that a listing no longer holds is passed over. One new file
may keep its version: the same pack built for another firmware, when the entry's `firmware` changed too and this
repository has a profile for the new one. A pinned entry may come to follow a branch, and back: that is a change like
any other. With `--fetch`, only the entries that are new or name another file or another branch are downloaded then,
a followed entry whose version, firmware, needs or folders changed, and an entry whose beta changed.

Every new effect the listing takes runs on a host's wagons (WAGONS_SINCE, a rule of the listing). So with `--before`, a
listed entry whose file is read is held to one rule more: an effect new to the listing, but a layer, declares wagons
("wagons": true). Listed for the first time in the change (new, or a reserved entry listed at last), each effect its
card asks for is new. Updating an entry offered before (one of the same id, or for a pack that takes a new name with
`formerly`, its former entry) with another file (another repository, commit, path, branch, SHA-256, version or
firmware), an effect its file listed before did not have is new, and an effect that file declared wagons on still
declares them; one that file had without them may stay so. That is held with `--fetch`, which then downloads the file
listed before too, from where the listing before named it, when the new file has an effect without wagons. What cannot
be held so is not refused but said on the entry's ok line, "its wagons not held: why", for the review: that file not
downloaded or not read, or the new file's card not read. An entry that names the same file is never refused for it. A
beta's file and a followed entry's later heads are not held to it.

What it does not hold, and the review does: that the source at the commit is what the author says, and that the
pack does what its description says on a unit. Nobody holds a followed entry's later versions so: each new commit on
its branch reaches owners unread. It answers 0 when the folder and every entry are in order, 1 otherwise.
"""

import argparse
import datetime
import hashlib
import importlib.util
import json
import os
import re
import struct
import subprocess
import sys
import urllib.parse
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CATALOG = os.path.join(ROOT, "catalog")                        # the listing: a folder of files, joined into one by `join`
SHARED = "listing.json"                                         # in it: what the packs share, the about and the categories
PACKS = "packs"                                                 # in it: one file a pack, packs/<id>.json, its one entry
NOTES = "changes.json"                                          # in it: open-field's own notes of each release, joined into the base's entry
BASE_ID = "base"                                                # the id of the base's entry, catalog/packs/base.json, which the joined notes go into
OLD = "packs.json"                                              # the listing as one file, before 2026-11-25
SHARED_KEYS = {"about", "categories"}                           # listing.json's keys, every one, and no other
SINCE = "2026-11-25"                                            # since when the listing is one file a pack
WINDOWS_DEVICES = ({"con", "prn", "aux", "nul", "conin$", "conout$"} | {"com%d" % n for n in range(10)}
                   | {"lpt%d" % n for n in range(10)})        # names Windows keeps for devices: no file of the folder takes one
PROFILES = os.path.join(ROOT, "profiles")


def tool(name):
    spec = importlib.util.spec_from_file_location("catalog_" + name, os.path.join(ROOT, "tools", name + ".py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


pack_build = tool("pack_build")

STATUSES = ("reserved", "bundled", "listed", "retired")          # the way an entry moves, never back
ALWAYS = ("id", "author", "status", "categories", "description")
LOCATION = ("repository", "commit", "path")                     # where a listed entry's file lies
BUNDLED_IN = "builder/"                                         # where a bundled entry's file lies in this repository: beside the install page
FILE_FACTS = ("sha256", "bytes", "version", "firmware", "places", "needs", "folders")   # what the file says, held to it
OPTIONAL = ("level", "offers_level")                            # a pack with a card needs a level; the base offers them
FOLLOW = "follow"                                               # the branch a followed entry's file is read from, instead of a commit
FOLLOWED = ("repository", "path", FOLLOW, "version", "firmware", "needs", "folders")   # what a followed entry says, with ALWAYS
PINNED = ("commit", "sha256", "bytes", "places") + OPTIONAL     # what a followed entry never says: the page reads it from the file
FOLLOWING = ("listed", "retired")                               # the statuses that may follow a branch
PICTURE = "picture"                                             # a listed entry's thumbnail, beside its pack
FILES = "files"                                                 # a listed entry's extra files, put into the pack's own folders on install
CHANGES = "changes"                                             # a listed or bundled entry's notes of each version, newest first
MANUAL = "manual"                                               # a listed entry's manual, a Markdown file in its own repository
MANUAL_KEYS = ("path", "unit")                                  # its files: the page's manual, and the unit's when it differs
FORMERLY = "formerly"                                           # a renamed pack's entry: the id of the retired entry it replaces
FORMERLY_HOLDERS = ("listed", "retired")                        # the statuses whose entries may name one
NOTE = "note"                                                   # a retired entry's one sentence to an owner who still has the pack
STAGE = "stage"                                                 # a listed pack still being worked on, a beta of its own
STAGES = ("beta",)                                              # its values: one
BETA = "beta"                                                   # a stable entry's next version in test: a branch of its own
BETA_KEYS = (FOLLOW, "path")                                    # its keys, follow always, path when its file lies elsewhere
REPORT = "report"                                               # where a beta's testers tell its maker: one https address
REPORT_LONGEST = 300                                            # its characters at most, as a manual's link (builder/manual.mjs)
REPORT_FORM = re.compile(r"https://[^\s\x00-\x1f\x7f]+")        # no space and no control character
OFFERED = ("listed", "retired")                                 # the statuses of an entry owners have had: none gains a stage
KEYS = set(ALWAYS + LOCATION + FILE_FACTS + OPTIONAL + (FOLLOW, PICTURE, FILES, CHANGES, MANUAL, FORMERLY, STAGE, BETA, REPORT, NOTE))
MANUAL_LARGEST = 64 * 1024                                      # a manual file at most this many bytes
MANUAL_PICTURES_MOST = 12                                       # pictures a manual names at most
FENCE = re.compile(r"[ \t]*```")                                # a fenced block's first or last line: no picture inside one
CHANGES_MOST = 30                                               # notes in `changes` at most
CHANGE_ITEMS_MOST = 8                                           # items in one note at most
CHANGE_ITEM_LONGEST = 160                                       # an item's characters at most
CHANGES_LARGEST = 64 * 1024                                     # a listed entry's changes file at most this many bytes
DEFAULT_HEAD = "HEAD"                                           # in a raw link for a ref: the head of the repository's default branch
CHANGES_HOLDERS = ("listed", "bundled")                         # the statuses whose entries may name changes
RELEASE_FORM = re.compile(r"[0-9]{1,3}\.[0-9]{1,3}")            # the base's notes: the release they came out in
FILES_MOST = 8                                                  # items in `files` at most
FILES_LARGEST = 32 * 1024 * 1024                                # one file at most this many bytes
FILE_TO_BYTES = (3, 39)                                         # the length of `to`, in bytes, from and to
FILE_TO_PARTS = (2, 4)                                          # its parts, parted by /
FILE_PART_MOST = 31                                             # a part's characters at most
FILE_FIRST_MOST = 15                                            # the first part's, which is a folder's place
TO_PART = re.compile(r"[A-Za-z0-9 _.-]+")                       # the door's own rule for a part, no more
TOP_KEYS = {"about", "categories", "packs"}                     # a listing's keys, every one, and no other
LISTED = "listed"                                               # and a joined file's, written by --join: {id: the date it was first listed}
BUNDLES = "bundles"                                             # and a joined file's when the folder has bundles.json: the bundles, in order
BUNDLES_FILE = "bundles.json"                                   # in the folder: the maintainer's bundles, {"about": ..., "bundles": [...]}
BUNDLES_FILE_KEYS = {"about", BUNDLES}                          # its keys, every one, and no other
BUNDLE_NEEDS = ("id", "description", "packs")                   # a bundle's keys, every one
BUNDLE_MAY = ("tip", "standin", PICTURE)                        # and those it may have, no other
BUNDLE_ID_MOST = 24
BUNDLE_PACKS = (2, 32)                                          # the packs of a bundle, at least and at most
TIP_MOST = 160
BUNDLE_PICTURE_FORM = re.compile(r"[a-z0-9-]+\.svg")            # a bundle's picture, a drawing: a file in BUNDLE_PICTURES
BUNDLE_PICTURES = "builder/bundles"
DATE_FORM = re.compile(r"\d{4}-\d{2}-\d{2}")
KEPT = {"fx": "fx train", "lfo": "lfo"}                         # a folder's name: the id of the one entry that may ask for it, whoever its author
KEPT_WHY = "kept for the pack %r: the base showed it itself up to version 20, and from 21 it is that pack's folder"
PROJECT = "open-field"                                          # the author of the base and the examples, and of no pack in a repository

NOT_IN_A_NAME = set('/\\:*?"<>|')                              # what no file name on the unit or on a computer holds
AUTHOR_FORM = re.compile(r"[A-Za-z0-9](?:[A-Za-z0-9-]{0,37}[A-Za-z0-9])?")             # a GitHub user or organisation
REPOSITORY_FORM = re.compile(r"https://github\.com/([A-Za-z0-9](?:[A-Za-z0-9-]{0,37}[A-Za-z0-9])?)/([A-Za-z0-9._-]{1,100})")
COMMIT_FORM = re.compile(r"[0-9a-f]{40}")
BRANCH_FORM = re.compile(r"[A-Za-z0-9_][A-Za-z0-9_.-]{0,99}")  # a branch's name as the listing takes one: no slash
SHA256_FORM = re.compile(r"[0-9a-f]{64}")
CATEGORY_FORM = re.compile(r"[a-z]{1,16}")
PATH_PART = re.compile(r"[A-Za-z0-9 _.()+-]+")
VERSION_FORM = re.compile(r"op1f-(\d+\.\d+\.\d+)\.json")       # a profile, profiles/op1f-<firmware>.json
LEVEL_NAME = "op1f_level_"
CATEGORIES_MOST = 3
DESCRIPTION_MOST = 140
FOLDERS_MOST = pack_build.FOLDERS_MOST
LARGEST = 2 * 1024 * 1024                                       # a pack file larger than this is not downloaded
PICTURE_LARGEST = 100 * 1024                                    # a picture larger than this is refused
PICTURE_SIDE_MOST = (600, 480)                                  # its width and its height at most, in pixels
PICTURE_ASPECT = (5, 4)                                         # its width to its height, exactly: the tile's picture slot
PICTURE_KINDS = (".png",)
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
RAW = "https://raw.githubusercontent.com/%s/%s/%s/%s"           # a file of a repository at a commit: a web page can read it too
BRANCH_HEAD = "refs/heads/"                                     # before a branch's name in that link: the head of the branch
UNREADABLE = (ValueError, IndexError, KeyError, TypeError, OverflowError, struct.error)   # what reading a file nobody built here may raise
NAME_MOST = 255                                                 # the longest name a followed file's lists may hold, as the install page takes it
PLACES_KIND = 6                                                 # the level from which a card may ask for places (and, from base 32, options)
GIVES_WAY = getattr(pack_build, "PLACES_GIVES_WAY", 1)          # the places ask's flag that it gives way


def gives_way(data):
    """Whether the file's card asks for places that give way (its ask head's flag OP1F_PLACES_GIVES_WAY)."""
    card = pack_build.card_in(data)
    if card is None or card["level"] < PLACES_KIND:
        return False
    places = pack_build.ASK_KINDS_OF_LEVEL[PLACES_KIND]["places"]
    return any(kind == places and ask is not None and ask[2] & GIVES_WAY for kind, _size, _what, ask, _wrong in pack_build.ask_tables(data))


OPTIONS_KIND = getattr(pack_build, "OPTIONS", 10)               # the kind of an ask of options, the pack's settings (base 32)


def asks_options(data):
    """Whether the file's card asks for options (an ask of kind OP1F_ASK_OPTIONS), on a card of level 6 or later."""
    card = pack_build.card_in(data)
    if card is None or card["level"] < PLACES_KIND:
        return False
    return any(kind == OPTIONS_KIND for kind, _size, _what, _ask, _wrong in pack_build.ask_tables(data))


def asks_option_words(data):
    """Whether the file's card asks for options of words (OP1F_OPTION_WORDS, base 44) in its ask of options."""
    card = pack_build.card_in(data)
    if card is None or card["level"] < PLACES_KIND:
        return False
    return any(kind == OPTIONS_KIND and any(o[1] == pack_build.OPTION_WORDS for o in ask[4].get("options", ()))
               for kind, _size, _what, ask, _wrong in pack_build.ask_tables(data) if ask)


# What a card may ask that a base serves only from one of its versions on, with no new level: (what, that version, how
# it is read in a file). A base of the same level before that version leaves the ask aside, says so in its log and
# runs the rest of the pack. A pack that asks it is listed only beside a base of that version or later for its
# firmware: the base the install page puts on the unit with every pack.
BASE_SINCE = (
    ("places that give way", 31, gives_way),
    ("options", 32, asks_options),
    ("options of words", 44, asks_option_words),
)


def base_needed(data):
    """(the base's lowest version that serves what the file's card asks, what it asks) for the highest of BASE_SINCE
    the file asks, or None."""
    asked = [(version, what) for what, version, asks in BASE_SINCE if asks(data)]
    return max(asked) if asked else None


def base_faults(entry, data, base):
    """What the file's card asks that the listing's base, of version `base` for the entry's firmware, is too old to
    serve, as texts."""
    needed = base_needed(data)
    if needed is None or needed[0] <= base:
        return []
    return ["the file's card asks for %s, which the base serves from its version %d, and the listing's base for %s is %s"
            % (needed[1], needed[0], entry["firmware"], "version %d" % base if base else "none with a file")]


DECLARES = "info: %s declares %s"                               # a line of information, never a fault


def declared(data):
    """What the file's card declares of the unit's processor and memory, as one text in its asks' order: "memory
    'lines' 1048576 bytes; stage 'dub' 40000 cycles a block". A stage, an effect, an engine, a drum engine that sounds
    and an LFO layer's wave say their cycles, an effect and an engine their memory too, a memory ask its bytes. None
    for a file whose card declares none of these or cannot be read; an ask not in order is left out (the card's
    faults say it). The check prints it for information only: what a pack declares within the base's limits is its
    maker's choice, so it never refuses an entry. A file too large, or with a name that would cost its reading dear,
    is not read, as followed_faults reads none: its faults say why."""
    if len(data) > LARGEST or long_name(data):
        return None
    try:
        card = pack_build.card_in(data)
        tables = pack_build.ask_tables(data) if card is not None and card["level"] >= PLACES_KIND else []
    except UNREADABLE:
        return None
    kinds = pack_build.ASK_KINDS_OF_LEVEL[max(pack_build.ASK_KINDS_OF_LEVEL)]
    said = []
    for kind, _size, _what, ask, wrong in tables:
        if ask is None or wrong or len(ask) < 5 or not isinstance(ask[4], dict):
            continue
        name, functions, extra = ask[1], ask[3], ask[4]
        if kind == kinds["stage"]:
            twice = ", counted twice (the synth and the drum)" if extra["point"] == pack_build.STAGE_POINTS["instrument"] else ""
            said.append("stage '%s' %d cycles a block%s" % (name, extra["cycles"], twice))
        elif kind == kinds["memory"]:
            said.append("memory '%s' %d bytes" % (name, extra["bytes"]))
        elif kind == kinds["effect"] and functions.get("process"):
            said.append("effect '%s' %d cycles a call" % (name, extra["cycles"])
                        + (", %d bytes an instance" % extra["state_bytes"] if extra["state_bytes"] else ""))
        elif kind in (kinds["engine"], pack_build.DRUM_PAGE) and "cycles" in extra:
            said.append("%s '%s' %d cycles a voice" % ("engine" if kind == kinds["engine"] else "drum engine", name, extra["cycles"])
                        + (", %d bytes a voice" % extra["voice_bytes"] if extra["voice_bytes"] else ""))
        elif kind == pack_build.LFO and "cycles" in extra:
            said.append("lfo layer '%s' %d cycles a wave" % (name, extra["cycles"]))
    return "; ".join(said) or None


WAGONS_SINCE = 81                                               # the base from which every new effect listed declares wagons
NO_WAGONS = ("its effect '%s' is new to the listing and does not declare wagons: \"wagons\": false keeps an effect that "
             "runs without wagons today as it is, one its file listed before had; \"wagons\": true is for code written to "
             "take places 32 to 95 (OP1F_PLACE_HOSTED + n) and keep its own settings per wagon, and a new effect is "
             "written that way and says true (docs/level-8.md, \"Your effect on a wagon\")")
DROPPED_WAGONS = ("its effect '%s' declared wagons and no longer does: a new version keeps \"wagons\": true on an effect "
                  "whose file listed before declared it (docs/level-8.md)")
WAGONS_NOT_HELD = ", its wagons not held: %s"                   # on the ok line, for the review: what the check could not hold


def effect_wagons(data):
    """The effects a file's card asks for, but layers, each with whether it declares wagons ("wagons": true, base 44):
    {name: True or False}, empty for a file whose card asks for no effect; an ask not in order is left out (the card's
    faults say it). None for a file whose card or asks cannot be read (`unread` says why): a file too large, or with a
    name that would cost its reading dear, is not read, as `declared` reads none."""
    if len(data) > LARGEST or long_name(data):
        return None
    try:
        card = pack_build.card_in(data)
        tables = pack_build.ask_tables(data) if card is not None and card["level"] >= PLACES_KIND else []
    except UNREADABLE:
        return None
    effect = pack_build.ASK_KINDS_OF_LEVEL[max(pack_build.ASK_KINDS_OF_LEVEL)]["effect"]
    return {ask[1]: bool(ask[4].get("wagons")) for kind, _size, _what, ask, wrong in tables
            if kind == effect and ask is not None and not wrong and len(ask) >= 5 and isinstance(ask[4], dict)
            and not ask[2] & pack_build.EFFECT_LAYER}


def unread(data):
    """Why effect_wagons reads no effect of a file, as a text."""
    if len(data) > LARGEST:
        return "the file has more than %d bytes" % LARGEST
    return long_name(data) or "its card or its asks cannot be read"


def is_int(value):
    return type(value) is int                                   # JSON's true and false are no numbers here


def plain(text, most):
    return isinstance(text, str) and 0 < len(text) <= most and all(0x20 <= ord(c) < 0x7f for c in text)


def id_in_form(text):
    """A pack's id: its name as its header holds it, one to fifteen plain characters, which the install page also
    names its file after on the unit (`<id>.pack`): none of / \\ : * ? " < > |, no space or dot at either end."""
    return plain(text, 15) and not NOT_IN_A_NAME & set(text) and text[0] not in " ." and text[-1] not in " ."


def branch_in_form(text):
    """A followed entry's branch: one to a hundred of A-Z a-z 0-9 _ . -, not beginning with a dot or a dash, no two
    dots together, not ending in a dot or in .lock. No slash, so that its link names the branch and nothing else."""
    return (isinstance(text, str) and BRANCH_FORM.fullmatch(text) is not None and ".." not in text
            and not text.endswith(".") and not text.endswith(".lock"))


def firmwares(folder=PROFILES):
    """The firmware versions this tree has a profile for, by the word a pack's header names its firmware with."""
    out = {}
    for name in sorted(os.listdir(folder)):
        found = VERSION_FORM.fullmatch(name)
        if found:
            with open(os.path.join(folder, name), encoding="utf-8") as f:
                out[pack_build.os_id(json.load(f)["stock_sha256"])] = found.group(1)
    return out


def path_faults(path):
    if not plain(path, 200):
        return ["its path is not one to two hundred plain characters"]
    parts = path.split("/")
    if not path.lower().endswith(".pack"):
        return ["its path does not end in .pack"]
    if any(part in ("", ".", "..") or not PATH_PART.fullmatch(part) for part in parts):
        return ["its path is not a plain path inside the repository: parts of letters, digits, spaces and . _ ( ) + -, parted by /"]
    return []


def picture_faults(picture, followed=False):
    """The form of an entry's picture: {path, sha256, bytes}, a transparent PNG in the pack's repository; a followed
    entry's {path} alone, the file at the head of its branch, which moves."""
    if followed:
        if not isinstance(picture, dict) or set(picture) != {"path"}:
            return ["its picture is not a path alone: a followed entry's picture is the one at the head of its branch, "
                    "which moves, so it names no sha256 or size"]
    elif not isinstance(picture, dict) or set(picture) != {"path", "sha256", "bytes"}:
        return ["its picture is not a path, a sha256 and a size in bytes"]
    faults = []
    path = picture["path"]
    if not plain(path, 200) or not path.lower().endswith(PICTURE_KINDS):
        faults.append("its picture's path is not one to two hundred plain characters ending in .png")
    elif any(part in ("", ".", "..") or not PATH_PART.fullmatch(part) for part in path.split("/")):
        faults.append("its picture's path is not a plain path inside the repository: parts of letters, digits, spaces and . _ ( ) + -, parted by /")
    if followed:
        return faults
    if not (isinstance(picture["sha256"], str) and SHA256_FORM.fullmatch(picture["sha256"])):
        faults.append("its picture's sha256 is not sixty-four digits of 0-9 and a-f")
    if not (is_int(picture["bytes"]) and 0 < picture["bytes"] <= PICTURE_LARGEST):
        faults.append("its picture's size is not a number of bytes from 1 to %d" % PICTURE_LARGEST)
    return faults


def changes_list_faults(changes, most_version=None, whose="the entry's", base=False):
    """The form of a list of changes, newest first: one to CHANGES_MOST notes, each {version, items} and maybe a date,
    the base's (`base`) with its release too. A version is at most `most_version` (`whose` version), when it is known."""
    if not isinstance(changes, list) or not 0 < len(changes) <= CHANGES_MOST:
        return ["its changes are not a list of one to %d notes, newest first" % CHANGES_MOST]
    needed = {"version", "items"} | ({"release"} if base else set())
    allowed = needed | {"date"}
    faults, before = [], None
    for number, note in enumerate(changes, 1):
        what = "its changes' note %d" % number
        if not isinstance(note, dict):
            faults.append("%s is not an object of a version, its items and maybe a date" % what)
            continue
        missing, other = sorted(needed - set(note)), sorted(set(note) - allowed)
        if missing:
            faults.append("%s lacks %s%s" % (what, ", ".join(missing), ": each of the base's notes names its release" if "release" in missing else ""))
        if other:
            faults.append("%s has keys a note does not know: %s (a note has a version, its items, maybe a date%s)"
                          % (what, ", ".join(other), " and its release" if base else "; only the base's notes name a release"))
        version = note.get("version")
        if "version" in note:
            if not (is_int(version) and version >= 1):
                faults.append("%s's version is not a whole number from 1" % what)
            elif most_version is not None and version > most_version:
                faults.append("%s's version is %d, above %s version %d" % (what, version, whose, most_version))
            elif before is not None and version >= before:
                faults.append("%s's version is %d, not lower than the note before it (%d): the notes go newest first, "
                              "each version once" % (what, version, before))
            if is_int(version) and version >= 1:
                before = version
        if "date" in note and not date_in_form(note["date"]):
            faults.append("%s's date is not a day YYYY-MM-DD that the calendar has" % what)
        if "items" in note:
            items = note["items"]
            if (not isinstance(items, list) or not 0 < len(items) <= CHANGE_ITEMS_MOST
                    or any(not plain(item, CHANGE_ITEM_LONGEST) or not item.strip() for item in items)):
                faults.append("%s's items are not one to %d lines, each of one to %d plain characters and not spaces alone"
                              % (what, CHANGE_ITEMS_MOST, CHANGE_ITEM_LONGEST))
        if base and "release" in note and not (isinstance(note["release"], str) and RELEASE_FORM.fullmatch(note["release"])):
            faults.append("%s's release is not one like 0.12: one to three digits, a dot, one to three digits" % what)
    return faults


def changes_faults(entry, status, followed):
    """The form of an entry's changes: a list in the bundled base's (changes_list_faults), as a joined listing holds it
    (the folder keeps it in catalog/changes.json, and `join` refuses one in catalog/packs/base.json); a path alone in a
    listed entry's, pinned or followed, a file in the pack's own repository (changes_link says where)."""
    changes = entry[CHANGES]
    faults = [] if status in CHANGES_HOLDERS else ["only a listed or a bundled entry has changes"]
    if status == "bundled":
        if isinstance(changes, dict):
            return faults + ["its changes are a path, and the base's changes are a list of notes, each naming its release: "
                             "open-field's own, from catalog/%s in this repository" % NOTES]
        most = entry["version"] if is_int(entry.get("version")) and entry["version"] >= 1 else None
        return faults + changes_list_faults(changes, most, "the entry's", True)
    if isinstance(changes, list):
        return faults + ["its changes are a list, and a pack's changes are a path alone: its notes live in the pack's "
                         "own repository, so its author can change them without a pull request here; name a .json file "
                         "there, {\"path\": \"changes.json\"}"]
    if not isinstance(changes, dict) or set(changes) != {"path"}:
        return faults + ["its changes are not a path alone: a pack's changes are a .json file in its own repository"]
    path = changes["path"]
    if not plain(path, 200) or not path.lower().endswith(".json"):
        faults.append("its changes' path is not one to two hundred plain characters ending in .json")
    elif any(part in ("", ".", "..") or not PATH_PART.fullmatch(part) for part in path.split("/")):
        faults.append("its changes' path is not a plain path inside the repository: parts of letters, digits, spaces and . _ ( ) + -, parted by /")
    return faults


def changes_file_faults(entry, data, most_version=None):
    """What is not in order with a listed entry's changes file, as texts: at most CHANGES_LARGEST bytes, JSON in
    UTF-8, an object whose one key `changes` holds a list as changes_list_faults takes one (no release), its versions
    at most `most_version` when it is given: a followed entry's pack file's header version. A pinned entry's file is
    read from its default branch, which may be ahead of the pin, so it is given none."""
    if len(data) > CHANGES_LARGEST:
        return ["its changes file has %d bytes, and a changes file has at most %d" % (len(data), CHANGES_LARGEST)]
    try:
        value = json.loads(data.decode("utf-8"))
    except ValueError as problem:                               # UnicodeDecodeError and JSONDecodeError both
        return ["its changes file is not JSON in UTF-8: %s" % problem]
    if not isinstance(value, dict) or set(value) != {"changes"}:
        return ["its changes file is not an object with the one key changes"]
    return ["its changes file: %s" % fault for fault in changes_list_faults(value["changes"], most_version, "the pack file's")]


def manual_files(entry):
    """The keys of a listed entry's manual that name a file, in the order they are read: `path`, the manual the install
    page shows, and `unit` when it is there, the one laid out for the unit's own screen."""
    manual = entry.get(MANUAL)
    return [key for key in MANUAL_KEYS if isinstance(manual, dict) and isinstance(manual.get(key), str)]


def manual_faults(entry, status):
    """The form of a listed entry's manual, pinned or followed: a path, a .md file in the pack's own repository
    (manual_link says where), judged as a changes path is; and, when it is there, `unit`, a second such file made for
    the unit's screen, judged exactly as the path is. A `unit` with no path is refused."""
    manual = entry[MANUAL]
    faults = [] if status == "listed" else ["only a listed entry has a manual"]
    if not isinstance(manual, dict) or "path" not in manual or not set(manual) <= set(MANUAL_KEYS):
        return faults + ["its manual is not a path alone, or a path and a unit: a pack's manual is a .md file in its own "
                         "repository, {\"path\": \"manual.md\"}, and the unit's may be a second one, "
                         "{\"path\": \"manual.md\", \"unit\": \"manual-unit.md\"}"]
    for key in MANUAL_KEYS:
        if key not in manual:
            continue
        path, what = manual[key], "its manual's path" if key == "path" else "its manual's unit path"
        if not plain(path, 200) or not path.lower().endswith(".md"):
            faults.append("%s is not one to two hundred plain characters ending in .md" % what)
        elif any(part in ("", ".", "..") or not PATH_PART.fullmatch(part) for part in path.split("/")):
            faults.append("%s is not a plain path inside the repository: parts of letters, digits, spaces and . _ ( ) + -, parted by /" % what)
    return faults


def manual_picture(line):
    """Whether a line is a picture alone on it, as the install page reads one (builder/manual.mjs's pictureLine):
    `![alt](path)` or `![alt](path "title")`, the whole of the line but for the blanks around it. The alt text may hold
    brackets in pairs, the path parentheses."""
    line = line.strip()
    if not line.startswith("![") or not line.endswith(")"):
        return False
    depth, k = 0, 1
    while k < len(line):
        if line[k] == "\\":
            k += 2
            continue
        if line[k] == "[":
            depth += 1
        elif line[k] == "]":
            depth -= 1
            if depth == 0:
                break
        k += 1
    if k >= len(line) or line[k + 1:k + 2] != "(":
        return False
    said = line[k + 2:-1].strip().partition(" ")[2].strip()
    return not said or (len(said) >= 2 and (said[0], said[-1]) in (('"', '"'), ("'", "'"), ("(", ")")))


def manual_file_faults(data, what="its manual"):
    """What is not in order with a listed entry's manual file, as texts: at most MANUAL_LARGEST bytes, text in UTF-8
    with no NUL character, and at most MANUAL_PICTURES_MOST pictures, each a Markdown image alone on its line outside a
    fenced block. The pictures are counted, not downloaded: the install page holds each one when it shows it. `what`
    names the file in the texts ("its unit manual" for the one made for the unit's screen, held to the same rules)."""
    if len(data) > MANUAL_LARGEST:
        return ["%s file has %d bytes, and a manual file has at most %d" % (what, len(data), MANUAL_LARGEST)]
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError as problem:
        return ["%s file is not text in UTF-8: %s" % (what, problem)]
    if "\0" in text:
        return ["%s file holds a NUL character: a manual is text" % what]
    pictures, fenced = 0, False
    for line in text.replace("\r\n", "\n").replace("\r", "\n").split("\n"):
        if FENCE.match(line):
            fenced = not fenced
        elif not fenced and manual_picture(line):
            pictures += 1
    if pictures > MANUAL_PICTURES_MOST:
        return ["%s file names %d pictures, and a manual names at most %d" % (what, pictures, MANUAL_PICTURES_MOST)]
    return []


def to_faults(to, places):
    """What is not in order with a file's `to`, the path under user/pf/ on the unit, as texts."""
    if not isinstance(to, str) or not FILE_TO_BYTES[0] <= len(to.encode("utf-8")) <= FILE_TO_BYTES[1]:
        return ["a file's `to` is not %d to %d bytes" % FILE_TO_BYTES]
    parts = to.split("/")
    if not FILE_TO_PARTS[0] <= len(parts) <= FILE_TO_PARTS[1]:
        return ["a file's `to` (%s) is not %d to %d parts parted by /" % ((to,) + FILE_TO_PARTS)]
    for number, part in enumerate(parts):
        if (not 0 < len(part) <= (FILE_FIRST_MOST if number == 0 else FILE_PART_MOST) or not TO_PART.fullmatch(part)
                or part[0] in " ." or part[-1] in " ."):
            return ["a file's `to` (%s) has a part that is not 1 to %d characters of A-Z a-z 0-9 space _ - . , "
                    "(the first at most %d), beginning or ending with neither a dot nor a space"
                    % (to, FILE_PART_MOST, FILE_FIRST_MOST)]
    if parts[0] not in places:
        return ["a file's `to` (%s) does not begin with one of the entry's folders' places" % to]
    return []


def files_faults(entry, status, followed):
    """The form of an entry's `files`: a list of none to FILES_MOST of {path, sha256, bytes, to} (pinned) or {path, to}
    (a followed entry's), each file in the pack's own repository, to go into one of the pack's own folders."""
    items = entry[FILES]
    if status != "listed":
        return ["only a listed entry has files"]
    if not isinstance(items, list) or len(items) > FILES_MOST:
        return ["its files are not a list of none to %d" % FILES_MOST]
    faults, seen = [], {}                                        # each `to` in small letters -> as written
    folders = entry.get("folders")
    places = {f["place"] for f in folders if isinstance(f, dict) and isinstance(f.get("place"), str)} if isinstance(folders, list) else set()
    keys = {"path", "to"} if followed else {"path", "sha256", "bytes", "to"}
    for item in items:
        if not isinstance(item, dict) or set(item) != keys:
            faults.append("a file is not %s" % ("a path and a `to`" if followed else "a path, a sha256, a size in bytes and a `to`"))
            continue
        path = item["path"]
        if not plain(path, 200):
            faults.append("a file's path is not one to two hundred plain characters")
        elif any(part in ("", ".", "..") or not PATH_PART.fullmatch(part) for part in path.split("/")):
            faults.append("a file's path is not a plain path inside the repository: parts of letters, digits, spaces and . _ ( ) + -, parted by /")
        if not followed:
            if not (isinstance(item["sha256"], str) and SHA256_FORM.fullmatch(item["sha256"])):
                faults.append("a file's sha256 is not sixty-four digits of 0-9 and a-f")
            if not (is_int(item["bytes"]) and 0 < item["bytes"] <= FILES_LARGEST):
                faults.append("a file's size is not a number of bytes from 1 to %d" % FILES_LARGEST)
        found = to_faults(item["to"], places)
        faults += found
        if not found:
            to = item["to"].casefold()
            if to in seen:
                faults.append("two files go to %s, in small letters or capitals" % item["to"])
            # a file's place that is another's folder: the unit would stop its change halfway
            for low, other in seen.items():
                if to.startswith(low + "/") or low.startswith(to + "/"):
                    outer, inner = (other, item["to"]) if to.startswith(low + "/") else (item["to"], other)
                    faults.append("a file goes to %s and another inside it, to %s, in small letters or capitals" % (outer, inner))
            seen.setdefault(to, item["to"])
    return faults


def file_item_faults(item, data):
    """What a downloaded file is that its item does not say: a followed item's names no size or SHA-256, so it is held
    to the largest a file may be."""
    if len(data) > FILES_LARGEST:
        return ["the file %s has more than %d bytes" % (item["path"], FILES_LARGEST)]
    faults = []
    if "bytes" in item and len(data) != item["bytes"]:
        faults.append("the file %s has %d bytes, the entry says %d" % (item["path"], len(data), item["bytes"]))
    if "sha256" in item and hashlib.sha256(data).hexdigest() != item["sha256"]:
        faults.append("the file %s has the SHA-256 %s, not the entry's" % (item["path"], hashlib.sha256(data).hexdigest()))
    return faults


def png_facts(data):
    """A PNG's (width, height, whether it has transparency), read from its IHDR and its chunks: or a text that says why not."""
    if data[:8] != PNG_SIGNATURE:
        return "it is not a PNG"
    if len(data) < 33 or data[12:16] != b"IHDR":
        return "it is a PNG with no IHDR first"
    width, height, colour = int.from_bytes(data[16:20], "big"), int.from_bytes(data[20:24], "big"), data[25]
    alpha = colour in (4, 6)                                    # grey or colour with an alpha channel
    at = 8
    while not alpha and at + 8 <= len(data):                     # or a palette or a colour made transparent by tRNS
        length, kind = int.from_bytes(data[at:at + 4], "big"), data[at + 4:at + 8]
        if kind == b"tRNS":
            alpha = True
        if kind in (b"IDAT", b"IEND"):
            break
        at += 12 + length
    return width, height, alpha


def picture_file_faults(picture, data):
    """What a picture's file is that the entry does not say, or that a picture may not be: none for one in order. A
    followed entry's picture names no size or SHA-256 (picture_faults): its file is held to the largest a picture may
    be instead, and to the rest alike."""
    faults = []
    if "bytes" not in picture:                                  # a followed entry's, from the head of its branch
        if len(data) > PICTURE_LARGEST:
            faults.append("the picture has %d bytes, and a picture has at most %d" % (len(data), PICTURE_LARGEST))
    elif len(data) != picture["bytes"]:
        faults.append("the picture has %d bytes, the entry says %d" % (len(data), picture["bytes"]))
    if "sha256" in picture and hashlib.sha256(data).hexdigest() != picture["sha256"]:
        return faults + ["the picture's SHA-256 is %s, not the entry's" % hashlib.sha256(data).hexdigest()]
    facts = png_facts(data)
    if isinstance(facts, str):
        return faults + ["the picture: %s" % facts]
    width, height, alpha = facts
    if not (0 < width <= PICTURE_SIDE_MOST[0] and 0 < height <= PICTURE_SIDE_MOST[1]):
        faults.append("the picture is %dx%d: it is at most %dx%d" % ((width, height) + PICTURE_SIDE_MOST))
    elif width * PICTURE_ASPECT[1] != height * PICTURE_ASPECT[0]:
        faults.append("the picture is %dx%d: its width to its height is not exactly %d:%d" % ((width, height) + PICTURE_ASPECT))
    if not alpha:
        faults.append("the picture has no transparency: a PNG with an alpha channel or a tRNS chunk")
    return faults


def folder_faults(folders):
    if not isinstance(folders, list) or len(folders) > FOLDERS_MOST:
        return ["its folders are not a list of none to %d" % FOLDERS_MOST]
    faults = []
    for folder in folders:
        if not isinstance(folder, dict) or set(folder) != {"name", "place"}:
            faults.append("a folder is not a name and a place")
        elif not all(isinstance(folder[key], str) and pack_build.FOLDER_FORM.fullmatch(folder[key]) for key in ("name", "place")):
            faults.append("the folder %r is not named as the base takes a folder's name" % (folder,))
    return faults


def stage_faults(entry, status):
    """The form of an entry's stage, a pack still being worked on (docs/catalog.md, "A beta"): "beta", its one value,
    on a listed entry that follows a branch and names its changes, with no beta block beside it."""
    faults = [] if status == "listed" else ["only a listed entry has a stage: a beta that is retired drops it in the same change"]
    if entry[STAGE] not in STAGES:
        faults.append("its stage is not %s, its one value" % json.dumps(STAGES[0]))
    if FOLLOW not in entry:
        faults.append("its stage is beta and it follows no branch: a beta's file is the one at the head of a branch, never "
                      "pinned (it may pin a commit in the change that drops its stage)")
    if CHANGES not in entry:
        faults.append("its stage is beta and it names no changes: a beta's testers read what each build brings")
    if BETA in entry:
        faults.append("its stage is beta and it has a beta: a pack still being worked on has no stable version for a beta "
                      "to stand beside")
    return faults


def beta_faults(entry, status):
    """The form of an entry's beta, a stable pack's next version in test (docs/catalog.md, "A beta"): {follow} and
    {path} when its file lies elsewhere on that branch, on a listed entry, pinned or followed, that names its changes.
    A beta on an entry with a stage is stage_faults' to say."""
    beta = entry[BETA]
    faults = [] if status == "listed" else ["only a listed entry has a beta"]
    if CHANGES not in entry:
        faults.append("it has a beta and names no changes: a beta's testers read what each build brings, from the entry's "
                      "notes file on the beta's branch")
    if not isinstance(beta, dict):
        return faults + ["its beta is not an object: the branch it follows, and maybe its path there"]
    other = sorted(set(beta) - set(BETA_KEYS))
    if other:
        faults.append("its beta has keys a beta does not know: %s (a beta has follow, the branch, and maybe path, when its "
                      "file lies elsewhere on that branch)" % ", ".join(other))
    if FOLLOW not in beta:
        faults.append("its beta names no branch to follow")
    elif not branch_in_form(beta[FOLLOW]):
        faults.append("its beta's follow is not a branch's name: one to a hundred of A-Z a-z 0-9 _ . -, not beginning with "
                      ". or -, no .., not ending in . or .lock, no slash")
    elif beta[FOLLOW] == entry.get(FOLLOW):
        faults.append("its beta follows %s, the branch the entry itself follows: a beta's builds lie on another branch"
                      % json.dumps(beta[FOLLOW]))
    if "path" in beta:
        if beta["path"] == entry.get("path"):
            faults.append("its beta's path is the entry's own: a beta names a path only when its file lies elsewhere on its branch")
        else:
            faults += ["its beta's %s" % fault[len("its "):] for fault in path_faults(beta["path"])]
    return faults


def report_in_form(text):
    """A report's address, as the install page takes a link (builder/manual.mjs's hrefOk): https://, no space and no
    control character, at most REPORT_LONGEST characters."""
    return isinstance(text, str) and len(text) <= REPORT_LONGEST and REPORT_FORM.fullmatch(text) is not None


def report_faults(entry):
    """The form of an entry's report, where a beta's testers tell its maker: on an entry with a stage or a beta alone."""
    faults = [] if STAGE in entry or BETA in entry else ["it has a report and no stage or beta: a report is where a "
                                                          "beta's testers tell its maker"]
    if not report_in_form(entry[REPORT]):
        faults.append("its report is not one https:// address of at most %d characters with no spaces" % REPORT_LONGEST)
    return faults


def entry_faults(entry, categories, known_firmwares):
    """What is not in order with one entry's form, as texts."""
    if not isinstance(entry, dict):
        return ["it is not an entry"]
    faults = []
    status = entry.get("status")
    if status not in STATUSES:
        return ["its status is not one of %s" % ", ".join(STATUSES)]
    unknown = sorted(set(entry) - KEYS)
    if unknown:
        faults.append("it has keys the listing does not know: %s" % ", ".join(unknown))
    missing = [key for key in ALWAYS if key not in entry]
    followed = FOLLOW in entry
    if followed and status in FOLLOWING:                        # its file is read from its branch: the entry says what may come
        missing += [key for key in FOLLOWED if key not in entry]
    elif status == "listed":
        missing += [key for key in LOCATION + FILE_FACTS if key not in entry]
    elif status == "bundled":
        missing += [key for key in ("path",) + FILE_FACTS if key not in entry]
    elif any(key in entry for key in FILE_FACTS):               # a reserved or retired entry with a file says all of it
        missing += [key for key in FILE_FACTS if key not in entry]
    if missing:
        faults.append("it lacks %s" % ", ".join(missing))
    if followed and status not in FOLLOWING:
        faults.append("only a listed or a retired entry follows a branch")
    named = [key for key in PINNED if key in entry]
    if followed and named:
        faults.append("a followed entry names no %s: the install page reads them from its file" % ", ".join(named))
    if followed and not branch_in_form(entry[FOLLOW]):
        faults.append("its follow is not a branch's name: one to a hundred of A-Z a-z 0-9 _ . -, not beginning with . or -, "
                      "no .., not ending in . or .lock, no slash")
    if status == "reserved" and any(key in entry for key in ("repository", "commit")):
        faults.append("a reserved entry names no repository or commit: it has no file to offer yet")
    if status == "bundled" and any(key in entry for key in ("repository", "commit")):
        faults.append("a bundled entry names no repository or commit: its file lies in this repository")
    if status == "bundled" and isinstance(entry.get("path"), str) and not entry["path"].startswith(BUNDLED_IN):
        faults.append("a bundled entry's file lies beside the install page: its path begins with %s" % BUNDLED_IN)
    if "id" in entry and not id_in_form(entry["id"]):
        faults.append("its id is not one to fifteen plain characters that can name a file: none of / \\ : * ? \" < > |, no space or dot at either end")
    if NOTE in entry:
        if status != "retired":
            faults.append("only a retired entry has a note")
        if not plain(entry[NOTE], DESCRIPTION_MOST):
            faults.append("its note is not one line of one to %d plain characters" % DESCRIPTION_MOST)
    if FORMERLY in entry:
        if status not in FORMERLY_HOLDERS:
            faults.append("only a listed or a retired entry names a former id")
        if not id_in_form(entry[FORMERLY]):
            faults.append("its formerly is not an id: one to fifteen plain characters that can name a file")
        elif isinstance(entry.get("id"), str) and entry[FORMERLY].casefold() == entry["id"].casefold():
            faults.append("its formerly is its own id")
    if "author" in entry and not (isinstance(entry["author"], str) and AUTHOR_FORM.fullmatch(entry["author"])):
        faults.append("its author is not a GitHub user's or organisation's name")
    if "categories" in entry:
        chosen = entry["categories"]
        if (not isinstance(chosen, list) or not 0 < len(chosen) <= CATEGORIES_MOST or len(set(map(str, chosen))) != len(chosen)
                or any(not isinstance(c, str) or c not in categories for c in chosen)):
            faults.append("its categories are not one to %d of the listing's: %s" % (CATEGORIES_MOST, ", ".join(categories)))
    if "description" in entry and not plain(entry["description"], DESCRIPTION_MOST):
        faults.append("its description is not one line of one to %d plain characters" % DESCRIPTION_MOST)
    if "repository" in entry and not (isinstance(entry["repository"], str) and REPOSITORY_FORM.fullmatch(entry["repository"])):
        faults.append("its repository is not https://github.com/<owner>/<name>")
    if "commit" in entry and not (isinstance(entry["commit"], str) and COMMIT_FORM.fullmatch(entry["commit"])):
        faults.append("its commit is not a full commit id: forty digits of 0-9 and a-f")
    if "path" in entry:
        faults += path_faults(entry["path"])
    if "sha256" in entry and not (isinstance(entry["sha256"], str) and SHA256_FORM.fullmatch(entry["sha256"])):
        faults.append("its sha256 is not sixty-four digits of 0-9 and a-f")
    if "bytes" in entry and not (is_int(entry["bytes"]) and pack_build.HEADER3_BYTES < entry["bytes"] <= LARGEST):
        faults.append("its size is not a number of bytes from %d to %d" % (pack_build.HEADER3_BYTES + 1, LARGEST))
    if "version" in entry and not (is_int(entry["version"]) and entry["version"] >= 1):
        faults.append("its version is not a whole number from 1")
    if "firmware" in entry and entry["firmware"] not in known_firmwares.values():
        faults.append("its firmware is not one this repository has a profile for: %s" % ", ".join(sorted(set(known_firmwares.values()))))
    if "places" in entry and not (is_int(entry["places"]) and entry["places"] >= 0):
        faults.append("its count of places is not a whole number from 0")
    if "needs" in entry and not (isinstance(entry["needs"], list) and all(isinstance(n, str) for n in entry["needs"])
                                 and len(set(entry["needs"])) == len(entry["needs"])):
        faults.append("what it needs is not a list of packs' ids, each once")
    for key in OPTIONAL:
        if key in entry and not (is_int(entry[key]) and entry[key] >= 1):
            faults.append("its %s is not a whole number from 1" % key.replace("_", " "))
    if "folders" in entry:
        faults += folder_faults(entry["folders"])
    if FILES in entry:
        faults += files_faults(entry, status, followed)
    if PICTURE in entry:
        if status != "listed":                                  # the base row shows no picture
            faults.append("only a listed entry has a picture")
        faults += picture_faults(entry[PICTURE], followed)      # a followed entry's: its path alone, at the head of its branch
    if CHANGES in entry:
        faults += changes_faults(entry, status, followed)       # a followed entry's: its path alone, as its picture's
    if MANUAL in entry:
        faults += manual_faults(entry, status)                  # a path alone, pinned or followed, read as the changes file is
    if STAGE in entry:
        faults += stage_faults(entry, status)                   # a pack still being worked on: followed, with notes
    if BETA in entry:
        faults += beta_faults(entry, status)                    # a stable pack's next version, on a branch of its own
    if REPORT in entry:
        faults += report_faults(entry)
    return faults


def base_offers(packs, out_of_form=(), firmware=None):
    """The highest level of the base the listing offers: the highest `offers_level` of an entry in order that is not
    retired, 0 for none. A pack's entry needs no higher level, and a followed pack's file needs none either: for it,
    only a base for its own firmware counts (`firmware`; an entry that names none counts for every one), as the
    install page takes the bundled base of the unit's firmware."""
    return max((entry["offers_level"] for number, entry in enumerate(packs) if number not in out_of_form and isinstance(entry, dict)
                and entry.get("status") != "retired" and is_int(entry.get("offers_level"))
                and (firmware is None or entry.get("firmware", firmware) == firmware)), default=0)


def base_version(packs, out_of_form=(), firmware=None):
    """The version of the base the listing offers for a firmware, as base_offers picks the base: the highest `version`
    of an entry in order that offers a level and is not retired, 0 for none with a file. What a pack's card asks needs
    no later version (BASE_SINCE)."""
    return max((entry["version"] for number, entry in enumerate(packs) if number not in out_of_form and isinstance(entry, dict)
                and entry.get("status") != "retired" and is_int(entry.get("offers_level")) and is_int(entry.get("version"))
                and (firmware is None or entry.get("firmware", firmware) == firmware)), default=0)


def date_in_form(text):
    """A day as YYYY-MM-DD, and one the calendar has."""
    if not (isinstance(text, str) and DATE_FORM.fullmatch(text)):
        return False
    try:
        datetime.date.fromisoformat(text)
    except ValueError:
        return False
    return True


def listed_faults(dates, packs):
    """What is not in order with a joined listing's dates of listing (`listed`), as texts: an object whose keys are ids
    of its listed entries, each with the date YYYY-MM-DD that entry was first listed. A listed entry may have none, and
    one with a stage, a beta, has none: it is in no tab of the stable packs, "new" included."""
    if not isinstance(dates, dict):
        return ["its %s is not an object of ids and dates" % LISTED]
    listed = {entry["id"]: STAGE in entry for entry in packs
              if isinstance(entry, dict) and entry.get("status") == "listed" and isinstance(entry.get("id"), str)}
    faults = []
    for name, date in dates.items():
        if name not in listed:
            faults.append("its %s names %s, which is no listed entry's id" % (LISTED, json.dumps(name, ensure_ascii=False)))
        elif listed[name]:
            faults.append("its %s names %s, a beta (its stage): a beta has no date of listing until it drops its stage"
                          % (LISTED, json.dumps(name, ensure_ascii=False)))
        if not date_in_form(date):
            faults.append("its %s gives %s a date that is not a day YYYY-MM-DD" % (LISTED, json.dumps(name, ensure_ascii=False)))
    return faults


def bundle_id_in_form(text):
    """A bundle's id, its name as the install page shows it: one to 24 plain characters, none of / \\ : * ? " < > |,
    no space or dot at either end."""
    return (plain(text, BUNDLE_ID_MOST) and not NOT_IN_A_NAME & set(text)
            and text[0] not in " ." and text[-1] not in " .")


def bundles_faults(bundles, packs):
    """What is not in order with the listing's bundles (catalog/bundles.json), as texts of the whole listing. A bundle
    names 2 to 32 packs, each the exact id of a listed entry with no stage, none twice; its standin is one of them."""
    if not isinstance(bundles, list):
        return ["its %s are not a list: catalog/%s holds {\"about\": ..., \"bundles\": [...]}" % (BUNDLES, BUNDLES_FILE)]
    entries = [entry for entry in packs if isinstance(entry, dict) and isinstance(entry.get("id"), str)]
    exact = {entry["id"]: entry for entry in entries}
    folded = {entry["id"].casefold(): entry["id"] for entry in entries}
    faults, held = [], {}
    for number, bundle in enumerate(bundles):
        if not isinstance(bundle, dict):
            faults.append("bundle %d of catalog/%s is not an object" % (number + 1, BUNDLES_FILE))
            continue
        name = bundle.get("id")
        label = "the bundle %s" % (json.dumps(name, ensure_ascii=False) if isinstance(name, str) else "%d" % (number + 1))
        say = lambda words: faults.append("%s: %s" % (label, words))
        missing = [key for key in BUNDLE_NEEDS if key not in bundle]
        if missing:
            say("it has no %s: a bundle has an id, a description and its packs" % ", ".join(missing))
        other = sorted(set(bundle) - set(BUNDLE_NEEDS + BUNDLE_MAY))
        if other:
            say("it has keys a bundle does not know: %s; a bundle has id, description, packs, and maybe tip, standin, picture"
                % ", ".join(other))
        if "id" in bundle:
            if not bundle_id_in_form(name):
                say("its id is not 1 to %d plain characters with none of / \\ : * ? \" < > | and no space or dot at either end"
                    % BUNDLE_ID_MOST)
            else:
                if name.casefold() in held:
                    say("its id is the id of the bundle %s, in small letters or capitals: give it another name"
                        % json.dumps(held[name.casefold()], ensure_ascii=False))
                held.setdefault(name.casefold(), name)
        if "description" in bundle and not plain(bundle["description"], DESCRIPTION_MOST):
            say("its description is not one sentence of 1 to %d plain characters" % DESCRIPTION_MOST)
        names = bundle.get("packs")
        if "packs" in bundle:
            if (not isinstance(names, list) or not BUNDLE_PACKS[0] <= len(names) <= BUNDLE_PACKS[1]
                    or not all(isinstance(one, str) for one in names)):
                say("its packs are not a list of %d to %d pack ids" % BUNDLE_PACKS)
                names = None
            else:
                seen = set()
                for one in names:
                    shown = json.dumps(one, ensure_ascii=False)
                    if one.casefold() in seen:
                        say("it names %s twice, in small letters or capitals: name each pack once" % shown)
                        continue
                    seen.add(one.casefold())
                    entry = exact.get(one)
                    if entry is None and one.casefold() in folded:
                        say("it names %s, and the listing's id is %s: name the pack by its id exactly"
                            % (shown, json.dumps(folded[one.casefold()], ensure_ascii=False)))
                    elif entry is not None and entry.get("status") in ("reserved", "bundled"):
                        # in the listing, but never a pack an owner picks (the bundled base, an id held for later)
                        say("it names %s, which is in the listing but is no listed pack (its status is %s): a bundle "
                            "names only listed packs, those an owner can pick"
                            % (shown, json.dumps(entry.get("status"), ensure_ascii=False)))
                    elif entry is None or entry.get("status") != "listed":
                        say("it names %s, which the listing does not list: take it out of catalog/%s in the same pull "
                            "request, or leave the pack listed" % (shown, BUNDLES_FILE))
                    elif STAGE in entry:
                        say("it names %s, a beta (its stage): a pack still being worked on goes into no bundle until it "
                            "drops its stage" % shown)
        if "tip" in bundle and not plain(bundle["tip"], TIP_MOST):
            say("its tip is not 1 to %d plain characters" % TIP_MOST)
        if "standin" in bundle:
            standin = bundle["standin"]
            if not isinstance(standin, str) or (names is not None and standin not in names):
                say("its standin %s is not one of its own packs: name one of them, whose picture the page shows for the bundle"
                    % json.dumps(standin, ensure_ascii=False))
        if PICTURE in bundle:
            picture = bundle[PICTURE]
            if not isinstance(picture, str) or not BUNDLE_PICTURE_FORM.fullmatch(picture):
                say("its picture %s is not a file name of small letters, digits and dashes ending in .svg, a file in %s/"
                    % (json.dumps(picture, ensure_ascii=False), BUNDLE_PICTURES))
    return faults


def listing_faults(listing, known_firmwares):
    """What is not in order with the listing: (faults of the whole, {index of an entry: its faults})."""
    whole, each = [], {}
    if not isinstance(listing, dict) or not TOP_KEYS <= set(listing) <= TOP_KEYS | {LISTED, BUNDLES}:
        return ["the listing is not an object with %s, and nothing else but, joined into one, %s and %s"
                % (", ".join(sorted(TOP_KEYS)), LISTED, BUNDLES)], each
    if not plain(listing["about"], 2000):
        whole.append("its about is not one line of plain characters")
    categories = listing["categories"]
    if (not isinstance(categories, dict) or not categories
            or not all(CATEGORY_FORM.fullmatch(key) and plain(label, 30) for key, label in categories.items())):
        whole.append("its categories are not words of a to z, each with a label of up to 30 plain characters")
        categories = {}
    packs = listing["packs"]
    if not isinstance(packs, list):
        return whole + ["its packs are not a list"], each
    if LISTED in listing:
        whole += listed_faults(listing[LISTED], packs)
    if BUNDLES in listing:
        whole += bundles_faults(listing[BUNDLES], packs)
    for number, entry in enumerate(packs):
        faults = entry_faults(entry, categories, known_firmwares)
        if faults:
            each[number] = faults
        elif entry["author"].casefold() == PROJECT and "repository" in entry:      # the base and the examples name none
            each[number] = ["its author is %s, the name of this project: a pack in a repository is listed under its maker's name" % PROJECT]
    held_ids, held_folders = {}, {}
    taken = {name.casefold(): whose for name, whose in pack_build.FOLDER_NAMES_TAKEN.items()}
    for number, entry in enumerate(packs):
        if number in each:                                      # an entry out of form is not held against the others
            continue
        key = entry["id"].casefold()
        if key in held_ids:
            each.setdefault(number, []).append("its id is the id of %r, in small letters or capitals" % held_ids[key])
        held_ids.setdefault(key, entry["id"])
        for folder in entry.get("folders", []):
            for part in ("name", "place"):
                word = folder[part].casefold()
                if word in taken:
                    each.setdefault(number, []).append("its folder's %s %r is %s" % (part, folder[part], taken[word]))
                elif word in KEPT and entry["id"] != KEPT[word]:    # by its id alone: the author plays no part
                    each.setdefault(number, []).append("its folder's %s %r is %s" % (part, folder[part], KEPT_WHY % KEPT[word]))
                elif (part, word) in held_folders and held_folders[(part, word)] != entry["id"]:
                    each.setdefault(number, []).append("its folder's %s %r is held by %r" % (part, folder[part], held_folders[(part, word)]))
                held_folders.setdefault((part, word), entry["id"])
    each = formerly_faults(packs, each)
    present = {entry["id"]: entry for number, entry in enumerate(packs) if number not in each}
    offered = base_offers(packs, each)
    for number, entry in enumerate(packs):
        if number in each:
            continue
        for needed in entry.get("needs", []):
            if needed not in present or present[needed]["status"] == "retired":
                each.setdefault(number, []).append("it needs %r, which the listing does not offer" % needed)
        if entry.get("level", 0) > offered:
            each.setdefault(number, []).append("it needs level %d of the base, and the listing's base offers %d" % (entry["level"], offered))
    return whole, each


def formerly_faults(packs, each):
    """The faults of the entries' former ids (`formerly`) against the listing, added to `each` ({index: faults}, the
    entries out of form left aside), which is given back: each names, spelled alike, a retired entry of the same
    listing that names no former id of its own (the likes and the file follow one rename), and no two name the same."""
    by_id = {entry["id"]: entry for entry in packs if isinstance(entry, dict) and isinstance(entry.get("id"), str)}
    named = {}
    for number, entry in enumerate(packs):
        if number in each or FORMERLY not in entry:
            continue
        former = entry[FORMERLY]
        old = by_id.get(former)
        if old is None:
            each.setdefault(number, []).append("its formerly %r names no entry of the listing (spelled alike)" % former)
        elif old.get("status") != "retired":
            each.setdefault(number, []).append("its formerly %r names an entry that is not retired" % former)
        elif FORMERLY in old:
            each.setdefault(number, []).append("its formerly %r names an entry that has a former id of its own: a pack's "
                                               "likes and its file follow one rename" % former)
        if former.casefold() in named:
            each.setdefault(number, []).append("its formerly %r is named by %r too, in small letters or capitals"
                                               % (former, named[former.casefold()]))
        named.setdefault(former.casefold(), entry["id"])
    return each


def level_of(names, needed_only):
    levels = [int(name[len(LEVEL_NAME):]) for name, flag in names if name.startswith(LEVEL_NAME) and name[len(LEVEL_NAME):].isdigit()
              and (flag or not needed_only)]
    return max(levels) if levels else None


def file_faults(entry, data, known_firmwares, base=None):
    """What the pack file says of itself that the entry does not, as texts: none for a file that is the entry's. With
    `base`, the version of the listing's base for the entry's firmware (base_version), also what its card asks that
    this base is too old to serve."""
    faults = []
    if len(data) != entry["bytes"]:
        faults.append("the file has %d bytes, the entry says %d" % (len(data), entry["bytes"]))
    if hashlib.sha256(data).hexdigest() != entry["sha256"]:
        faults.append("the file's SHA-256 is %s, not the entry's" % hashlib.sha256(data).hexdigest())
        return faults                                           # another file: what it says of itself does not matter
    try:
        fields, _body = pack_build.parse(data)
    except ValueError as problem:
        return faults + ["the file is no pack the loader takes: %s" % problem]
    if fields["format"] != pack_build.FORMAT_LINKED:
        return faults + ["the file is a pack of format %d, which the loader no longer takes" % fields["format"]]
    lists = fields["lists"]
    said = {
        "id": fields["name"],
        "version": fields["version"],
        "firmware": known_firmwares.get(fields["os_id"], "one this repository has no profile for (0x%08x)" % fields["os_id"]),
        "places": fields["entries"],
        "needs": sorted(name for name, _interface, needed in lists["works"] if needed),
        "level": level_of([(name, needed) for name, needed in lists["imports"]], True),
        "offers_level": level_of([(name, True) for name, _offset in lists["exports"]], False),
        "folders": [{"name": name, "place": place} for name, place, _shown in pack_build.folders_in(data)],
    }
    for key, value in said.items():
        stated = sorted(entry.get(key, [])) if key == "needs" else entry.get(key)
        if stated != value:
            faults.append("the file's %s is %s, the entry says %s" % (key.replace("_", " "), json.dumps(value), json.dumps(stated)))
    if pack_build.card_in(data) is not None:
        faults += ["its card: %s" % fault for fault in pack_build.card_faults(data)]
        if base is not None:
            faults += base_faults(entry, data, base)
    try:
        pack_build.release_in(data)
    except ValueError as problem:
        faults.append("its release: %s" % problem)
    return faults


def long_name(data):
    """A fault of a followed file's lists that would cost their reading dear, as a text, or None: a name longer than
    NAME_MOST characters. Read before tools/pack_build.py reads the file, which takes every name again for each mention
    of it, so that one long name mentioned many times cannot fill the memory. Anything else out of order is left to
    pack_build to say."""
    if len(data) < pack_build.HEADER3_BYTES or data[:8] != pack_build.MAGIC:
        return None
    header = pack_build.HEADER3.unpack_from(data)
    body_bytes, lists_bytes = header[5], header[12]
    lists = data[pack_build.HEADER3_BYTES + body_bytes:pack_build.HEADER3_BYTES + body_bytes + lists_bytes]
    if len(lists) < 24 or len(lists) != lists_bytes:
        return None
    works, exports, imports, places, marks, strings_n = struct.unpack_from("<6I", lists)
    if 24 + 12 * works + 8 * exports + 8 * imports + 12 * places + 8 * marks + strings_n != len(lists):
        return None
    strings = lists[len(lists) - strings_n:]
    mentions = [24 + 12 * n for n in range(works)] + [24 + 12 * works + 8 * n for n in range(exports + imports)]
    for offset in {struct.unpack_from("<I", lists, at)[0] for at in mentions}:
        if offset < len(strings) and strings.find(b"\0", offset, offset + NAME_MOST + 1) < 0 and len(strings) - offset > NAME_MOST:
            return "a name in its lists is longer than %d characters" % NAME_MOST
    return None


def followed_faults(entry, data, known_firmwares, offered, base=None):
    """What is not in order with the file at the head of a followed entry's branch, as texts: what the install page
    holds in the owner's browser before it offers the file (docs/catalog.md, "Following a branch"), and its card, its
    release and with `base` the base's version as `file_faults` holds a pinned file's. `offered` is the level the
    listed base offers (`base_offers`), `base` its version (`base_version`). Nobody here built the file: what cannot be
    read in it is a fault, never a stop."""
    if len(data) > LARGEST:                                     # 1: the size
        return ["the file has %d bytes, and a pack has at most %d" % (len(data), LARGEST)]
    long = long_name(data)                                      # 2, first: no name that would cost its reading dear
    if long:
        return ["the file is no pack the loader takes: %s" % long]
    try:                                                        # 2: a pack of format 3, its sizes, its checksum, its lists, its card's place
        fields, _body = pack_build.parse(data)
    except UNREADABLE as problem:
        return ["the file is no pack the loader takes: %s" % (str(problem) or type(problem).__name__)]
    if fields["format"] != pack_build.FORMAT_LINKED:
        return ["the file is a pack of format %d, which the loader no longer takes" % fields["format"]]
    faults = []
    lists = fields["lists"]
    if fields["name"] != entry["id"]:                           # 3: its name
        faults.append("the file's name is %s, the entry's id is %s" % (json.dumps(fields["name"]), json.dumps(entry["id"])))
    firmware = known_firmwares.get(fields["os_id"], "one this repository has no profile for (0x%08x)" % fields["os_id"])
    if firmware != entry["firmware"]:                           # 4: its firmware
        faults.append("the file's firmware is %s, the entry says %s" % (firmware, entry["firmware"]))
    if fields["version"] < entry["version"]:                    # 5: its version, the entry's at the least
        faults.append("the file's version is %d, the listing takes %d or higher" % (fields["version"], entry["version"]))
    for needed in sorted({name for name, _interface, flag in lists["works"] if flag} - set(entry["needs"])):   # 6: what it needs
        faults.append("the file needs %s, which the entry's needs do not name" % json.dumps(needed))
    level = level_of([(name, flag) for name, flag in lists["imports"]], True)
    if level is not None and level > offered:                   # 7: the level of the base it needs
        faults.append("the file needs level %d of the base, and the listing's base offers %d" % (level, offered))
    allowed = {(folder["name"], folder["place"]) for folder in entry["folders"]}
    try:                                                        # 8: the folders its card asks for, their list inside the body
        card = pack_build.card_in(data)
        at = card["folders"] - fields["load_address"] if card and card.get("folder_count") else 0
        if card and card.get("folder_count") and (at < 0 or at + pack_build.FOLDER.size * card["folder_count"] > fields["body_bytes"]):
            raise ValueError("its list does not lie in its body")
        asked = [(name, place) for name, place, _shown in pack_build.folders_in(data)]
    except UNREADABLE as problem:
        asked = []
        faults.append("the file's card lists folders that cannot be read: %s" % (str(problem) or type(problem).__name__))
    for name, place in asked:
        if (name, place) not in allowed:
            faults.append("the file's card asks for the folder %s, which the entry's folders do not name"
                          % json.dumps({"name": name, "place": place}))
    try:
        if pack_build.card_in(data) is not None:
            faults += ["its card: %s" % fault for fault in pack_build.card_faults(data)]
            if base is not None:
                faults += base_faults(entry, data, base)
    except UNREADABLE as problem:
        faults.append("its card cannot be read: %s" % (str(problem) or type(problem).__name__))
    try:
        pack_build.release_in(data)
    except ValueError as problem:
        faults.append("its release: %s" % problem)
    return faults


def moved_firmware(new, old, known_firmwares):
    """Whether an entry's new file is the same pack built for another firmware: its firmware changed to one this
    repository has a profile for, and its version did not go down."""
    return (known_firmwares is not None and isinstance(new.get("firmware"), str) and new.get("firmware") != old.get("firmware")
            and new["firmware"] in known_firmwares.values()
            and is_int(new.get("version")) and is_int(old.get("version")) and new["version"] >= old["version"])


def before_faults(listing, before, known_firmwares=None):
    """What a change to the listing may not do, held against the listing before it: {id: faults}. A file may change
    at the same version only with its firmware (`moved_firmware`); `known_firmwares` are those this repository has a
    profile for, and without them no such move is let through. No version goes down, a followed entry's lowest
    included; a pinned entry may come to follow a branch, and back, on that rule alone. A former id (`formerly`), as
    an id, never changes nor goes away; an entry listed or retired before names none it did not name then; and one
    named in this change names an entry listed or retired before it."""
    out = {}
    now = {entry.get("id", "").casefold(): entry for entry in listing["packs"] if isinstance(entry, dict) and isinstance(entry.get("id"), str)}
    for old in before.get("packs", []):
        if not isinstance(old, dict) or not isinstance(old.get("id"), str):
            continue
        new = now.get(old["id"].casefold())
        if new is None:
            out[old["id"]] = ["it was taken out: an entry stays for good, retired when its pack is no longer offered"]
            continue
        faults = []
        if new["id"] != old["id"]:
            faults.append("its id was %r: an id never changes" % old["id"])
        if FORMERLY in old and new.get(FORMERLY) != old[FORMERLY]:
            faults.append("its formerly was %r: a former id never changes nor goes away" % (old[FORMERLY],))
        elif FORMERLY in new and FORMERLY not in old and old.get("status") in FORMERLY_HOLDERS:
            faults.append("it names a former id after it was listed: its likes are counted under its own id, so a former "
                          "id comes with an entry's first listing")
        if new.get("status") in STATUSES and old.get("status") in STATUSES and STATUSES.index(new["status"]) < STATUSES.index(old["status"]):
            faults.append("its status moved back, from %s to %s" % (old["status"], new["status"]))
        # a beta goes one way, to stable: an entry owners had without a stage never gains one (a reserved entry's first
        # listing may be a beta's, as a new entry's may); dropping it is going stable
        if STAGE in new and STAGE not in old and old.get("status") in OFFERED:
            faults.append("it gained a stage, and it was %s without one: a beta goes one way, to stable, never back; a stable "
                          "pack's next version is tested under a beta of its entry" % old["status"])
        if (old.get("sha256") and new.get("sha256") and new["sha256"] != old["sha256"]
                and not (is_int(new.get("version")) and is_int(old.get("version")) and new["version"] > old["version"])
                and not moved_firmware(new, old, known_firmwares)):
            faults.append("its file changed and its version did not grow past %s (the same version is kept only by the "
                          "same pack built for another firmware this repository has a profile for)" % old.get("version"))
        elif is_int(new.get("version")) and is_int(old.get("version")) and new["version"] < old["version"]:
            faults.append("its version went down, from %d to %d: a version never goes down, and a followed entry's is the "
                          "lowest the install page takes from its branch" % (old["version"], new["version"]))
        if faults:
            out[new["id"]] = faults
    # a former id named in this change names a pack owners had: one listed or retired in the listing before (listed then
    # and retired now, as a rename does, included), never one that is new in the same change
    was = {old["id"]: old for old in before.get("packs", []) if isinstance(old, dict) and isinstance(old.get("id"), str)}
    for entry in listing["packs"]:
        if not (isinstance(entry, dict) and isinstance(entry.get("id"), str) and isinstance(entry.get(FORMERLY), str)):
            continue
        old = was.get(entry["id"])
        if old is not None and old.get(FORMERLY) == entry[FORMERLY]:     # named before: held then
            continue
        former = was.get(entry[FORMERLY])
        if former is None or former.get("status") not in FORMERLY_HOLDERS:
            out.setdefault(entry["id"], []).append("its formerly %r names no entry that was listed or retired before this "
                                                   "change: a new name replaces a pack owners had" % entry[FORMERLY])
    return out


def changed(entry, before):
    """Whether an entry is new, or names another file or another branch than it did before. A followed entry is also
    held to its file again when what the file is held to changed: its version, its firmware, its needs or its folders.
    An entry whose beta is new or changed is downloaded too, its beta's file with it."""
    keys = LOCATION + (FOLLOW, "sha256") + (FOLLOWED[3:] if FOLLOW in entry else ())
    for old in before.get("packs", []):
        if isinstance(old, dict) and old.get("id") == entry["id"]:
            return any(old.get(key) != entry.get(key) for key in keys + (PICTURE, FILES, CHANGES, MANUAL, BETA))
    return True


def offered_before(entry, before):
    """The entry of the listing before that this one updates, or None: then the entry is listed for the first time in
    this change, new or a reserved one listed at last. The entry of the same id, listed or bundled before; for a pack
    that takes a new name (`formerly`), the entry of its former id, listed or retired before, which it updates."""
    was = {old["id"]: old for old in before.get("packs", []) if isinstance(old, dict) and isinstance(old.get("id"), str)}
    old = was.get(entry["id"])
    if old is not None and old.get("status") in ("listed", "bundled"):
        return old
    former = was.get(entry[FORMERLY]) if isinstance(entry.get(FORMERLY), str) else None
    return former if former is not None and former.get("status") in FORMERLY_HOLDERS else None


def renewed(entry, old):
    """Whether an entry names another pack file than it did before (`old`): another repository, commit, path, branch,
    SHA-256, version or firmware."""
    return any(old.get(key) != entry.get(key) for key in LOCATION + (FOLLOW, "sha256", "version", "firmware"))


def wagons_held(entry, data, before, download, get):
    """The rule of wagons (WAGONS_SINCE) for a listed entry whose file `data` was read as its own, against the listing
    before the change: (faults, what the entry's ok line adds), as beta_held. Every effect new to the listing declares
    wagons (NO_WAGONS): each effect but a layer of an entry listed for the first time, and in an entry that updates one
    (offered_before, a new name's former entry included) and names another file, an effect its file listed before did
    not have. An effect that file had keeps wagons if it declared them (DROPPED_WAGONS), and may stay without them if it
    did not. That file is downloaded (`download`, from where the listing before named it) only when the new file has an
    effect without wagons. What cannot be held so is never refused but said on the ok line, "its wagons not held", for
    the review: the file listed before not downloaded or not read, or the new file's card not read (a file the other
    checks refuse shows their faults alone). An entry that names the same file is not held to it, so that the packs
    listed before keep their files and their bug fixes."""
    old = offered_before(entry, before)
    if old is not None and not renewed(entry, old):
        return [], ""
    found = effect_wagons(data)
    if found is None:
        return [], WAGONS_NOT_HELD % ("its card's asks were not read: %s" % unread(data))
    if old is None:
        return [NO_WAGONS % name for name, declares in found.items() if not declares], ""
    if all(found.values()):
        return [], ""
    if not download:
        return [], WAGONS_NOT_HELD % "its file listed before is read with --fetch only"
    try:
        link = raw_link(old)
    except (AttributeError, KeyError, TypeError):               # no file named, or the listing before out of form
        return [], WAGONS_NOT_HELD % "the listing before names no link to its file listed before"
    if link == raw_link(entry):                                 # a followed entry's own branch head: the file listed before is gone
        return [], WAGONS_NOT_HELD % ("its file listed before lay at its file's link now, %s" % link)
    try:
        earlier = effect_wagons(get(link))
    except Exception as problem:                                # gone, or a link that does not answer: the review reads it
        return [], WAGONS_NOT_HELD % ("its file listed before could not be downloaded from %s: %s" % (link, problem))
    if earlier is None:
        return [], WAGONS_NOT_HELD % ("its file listed before, from %s, could not be read" % link)
    return ([(DROPPED_WAGONS if name in earlier else NO_WAGONS) % name       # it dropped them, or it is new to the listing
             for name, declares in found.items() if not declares and earlier.get(name, True)], "")


def raw_link(entry, path=None):
    """Where the install page downloads an entry's file: its repository at its commit, or at the head of the branch
    it follows; or another path there (its picture's)."""
    owner, name = REPOSITORY_FORM.fullmatch(entry["repository"]).groups()
    at = BRANCH_HEAD + entry[FOLLOW] if FOLLOW in entry else entry["commit"]
    return RAW % (owner, name, at, urllib.parse.quote(path or entry["path"]))


def changes_link(entry):
    """Where the install page reads a listed entry's changes file: the head of the branch a followed entry follows, the
    head of the default branch (HEAD) for a pinned one, never its commit, so that its notes change without a new pin."""
    owner, name = REPOSITORY_FORM.fullmatch(entry["repository"]).groups()
    at = BRANCH_HEAD + entry[FOLLOW] if FOLLOW in entry else DEFAULT_HEAD
    return RAW % (owner, name, at, urllib.parse.quote(entry[CHANGES]["path"]))


def manual_link(entry, key="path"):
    """Where the install page reads a listed entry's manual, as its changes file (changes_link): the head of the branch
    a followed entry follows, the head of the default branch (HEAD) for a pinned one, never its commit. `key` "unit"
    for the manual made for the unit's screen, read at the same place."""
    owner, name = REPOSITORY_FORM.fullmatch(entry["repository"]).groups()
    at = BRANCH_HEAD + entry[FOLLOW] if FOLLOW in entry else DEFAULT_HEAD
    return RAW % (owner, name, at, urllib.parse.quote(entry[MANUAL][key]))


def beta_line(entry):
    """An entry's beta line as a followed entry: the branch its beta follows, the path there (the entry's own when its
    beta names none), and nothing of a pinned file, which the install page reads from the beta's file."""
    beta = entry[BETA]
    line = {key: value for key, value in entry.items() if key not in PINNED + (BETA,)}
    line.update({FOLLOW: beta[FOLLOW], "path": beta.get("path", entry["path"])})
    return line


def header_version(data):
    """The version a pack file's header names, or None when the file cannot be read as a pack of format 3 (what
    followed_faults says why of). A name that would cost the reading dear is looked for first, as there."""
    if len(data) > LARGEST or long_name(data):
        return None
    try:
        fields, _body = pack_build.parse(data)
    except UNREADABLE:
        return None
    return fields["version"] if fields["format"] == pack_build.FORMAT_LINKED else None


def beta_held(entry, data, followed, known_firmwares, offered, base, get):
    """A stable entry's beta line downloaded from the head of its beta's branch and held (docs/catalog.md, "A beta"):
    (faults, what the entry's ok line adds). Its file is held as a followed entry's file is (followed_faults, against
    the entry's needs and folders), and its version is above the stable version: the entry's own for a pinned entry,
    its file's (`data`) for a followed one. A file not above it is not offered, and is no fault: its maker's branch
    between two rounds. An offered line's files, the entry's `files` at the same paths, and its notes, the entry's
    changes file, are read from the same branch head, held as a followed entry's."""
    line = beta_line(entry)
    stable = entry["version"]
    if followed and data is not None and header_version(data) is not None:     # else its file's faults say why
        stable = header_version(data)
    link = raw_link(line)
    try:
        found = get(link)
    except Exception as problem:                                # a link that does not answer is the entry's fault
        return ["its beta's file could not be downloaded from %s: %s" % (link, problem)], ""
    version = header_version(found)
    if version is not None and version <= stable:
        return [], ", its beta not ahead: version %d on %s, the stable %d" % (version, line[FOLLOW], stable)
    faults = ["its beta: %s" % fault for fault in followed_faults(line, found, known_firmwares, offered, base)]
    held = ", its beta held: version %s from %s" % (version, line[FOLLOW])
    if FILES in entry:
        get_file = (lambda link: fetch(link, FILES_LARGEST)) if get is fetch else get
        shown = 0
        for item in entry[FILES]:
            link = raw_link(line, item["path"])
            try:
                found_file = get_file(link)
            except Exception as problem:
                faults.append("its beta's file could not be downloaded from %s: %s" % (link, problem))
                continue
            shown += 1
            faults += ["its beta: %s" % fault for fault in file_item_faults({"path": item["path"], "to": item["to"]}, found_file)]
        if shown:
            held += ", %d of its beta's files held" % shown
    if CHANGES in entry:
        link = changes_link(line)
        get_notes = (lambda link: fetch(link, CHANGES_LARGEST)) if get is fetch else get
        try:
            notes = get_notes(link)
        except Exception as problem:
            faults.append("its beta's changes could not be downloaded from %s: %s" % (link, problem))
        else:
            faults += ["its beta: %s" % fault for fault in changes_file_faults(line, notes, version)]
            held += ", its beta's changes held"
    return faults, held


def fetch(url, largest=LARGEST):
    """The file at a link, up to the largest a pack may be (or `largest`)."""
    request = urllib.request.Request(url, headers={"User-Agent": "open-field-catalog-check"})
    with urllib.request.urlopen(request, timeout=60) as answer:
        data = answer.read(largest + 1)
    if len(data) > largest:
        raise ValueError("it is larger than %d bytes" % largest)
    return data


def repository_file(path, root=None):
    """A bundled entry's file, from this repository: its bytes, or None."""
    full = os.path.join(root or ROOT, *path.split("/"))
    if not os.path.isfile(full):
        return None
    with open(full, "rb") as f:
        return f.read()


def local_file(entry, folders):
    name = os.path.basename(entry.get("path") or entry["id"] + ".pack")
    for folder in folders:
        path = os.path.join(folder, name)
        if os.path.isfile(path):
            with open(path, "rb") as f:
                return f.read()
    return None


def check(listing, known_firmwares, before=None, folders=(), download=False, get=None, layout=()):
    """Every entry with its faults: (lines to print, whether all is in order). `layout`: the faults of the folder the
    listing was joined from (`join`), each refused as one of the whole listing."""
    get = get or fetch
    whole, each = listing_faults(listing, known_firmwares)
    whole = list(layout) + whole
    lines = ["REFUSED: the listing: %s" % fault for fault in whole]
    packs = listing.get("packs", []) if isinstance(listing, dict) and isinstance(listing.get("packs"), list) else []
    earlier = before_faults(listing, before, known_firmwares) if before is not None else {}
    for gone, faults in earlier.items():                        # an entry taken out has no place among today's
        if not any(isinstance(e, dict) and e.get("id") == gone for e in packs):
            lines += ["REFUSED: %s: %s" % (gone, fault) for fault in faults]
    refused = bool(whole) or bool(earlier)
    with_a_file = [number for number, entry in enumerate(packs)
                   if number not in each and (entry.get("sha256") or (entry.get("status") == "listed" and FOLLOW in entry))
                   and entry["status"] != "retired"]
    found = {number: local_file(packs[number], folders) for number in with_a_file} if folders else {}
    at_hand = {packs[number]["author"] for number, data in found.items() if data is not None}   # whose files the folders hold
    looked = False
    for number, entry in enumerate(packs):
        label = entry.get("id", "entry %d" % (number + 1)) if isinstance(entry, dict) else "entry %d" % (number + 1)
        faults = list(each.get(number, [])) + (earlier.get(label, []) if isinstance(label, str) else [])
        held, told = "", None
        followed = number not in each and entry.get("status") == "listed" and FOLLOW in entry
        if number in with_a_file:
            data, where = None, None
            if entry["status"] == "bundled":
                data, where = repository_file(entry["path"]), "this repository"
                if data is None:
                    faults.append("its file is not in this repository at %s" % entry["path"])
            elif download and entry["status"] == "listed" and (before is None or changed(entry, before)):
                where = raw_link(entry)
                try:
                    data = get(where)
                except Exception as problem:                    # a link that does not answer is the entry's fault
                    faults.append("its file could not be downloaded from %s: %s" % (where, problem))
            elif folders:
                data, where, looked = found[number], "the folders given", True
                if data is None and entry["author"] in at_hand:      # another of its author's files is there: this one is missing
                    faults.append("its file is not in %s" % ", ".join(folders))
                elif data is None:                              # an author with no file at hand: held to its form only
                    held = ", its file not held: no file of %s's in the folders given" % entry["author"]
            base = base_version(packs, each, entry["firmware"])
            if data is not None and followed:
                faults += followed_faults(entry, data, known_firmwares, base_offers(packs, each, entry["firmware"]), base)
                held = ", its file held"
            elif data is not None:
                faults += file_faults(entry, data, known_firmwares, base)
                held = ", its file held"
            # only a file read as the entry's: a followed one, or a pinned one of the entry's SHA-256 (file_faults reads no other)
            if data is not None and (followed or hashlib.sha256(data).hexdigest() == entry.get("sha256")):
                told = declared(data)
                if before is not None and entry["status"] == "listed":     # every new effect listed declares wagons (WAGONS_SINCE)
                    found_faults, said = wagons_held(entry, data, before, download, get)
                    faults += found_faults
                    held += said
            if PICTURE in entry:
                picture, shown = entry[PICTURE], None
                if entry["status"] == "bundled":
                    shown = repository_file(picture["path"])
                    if shown is None:
                        faults.append("its picture is not in this repository at %s" % picture["path"])
                elif where is not None and where.startswith("https://"):   # downloaded: the picture too, at the same commit or branch head
                    link = raw_link(entry, picture["path"])
                    try:
                        shown = get(link)
                    except Exception as problem:
                        faults.append("its picture could not be downloaded from %s: %s" % (link, problem))
                if shown is not None:
                    faults += picture_file_faults(picture, shown)
                    held += ", its picture held"
            if (CHANGES in entry and isinstance(entry[CHANGES], dict) and isinstance(entry[CHANGES].get("path"), str)
                    and where is not None and where.startswith("https://")):   # downloaded: its changes file too, from a branch head
                link = changes_link(entry)
                get_notes = (lambda link: fetch(link, CHANGES_LARGEST)) if get is fetch else get
                try:
                    notes = get_notes(link)
                except Exception as problem:
                    faults.append("its changes could not be downloaded from %s: %s" % (link, problem))
                else:
                    try:                                        # a pinned entry's default branch may be ahead of its pin: no ceiling
                        most = pack_build.parse(data)[0]["version"] if followed and data is not None else None
                    except UNREADABLE:                          # the file's own faults say why
                        most = None
                    faults += changes_file_faults(entry, notes, most)
                    held += ", its changes held"
            if (MANUAL in entry and isinstance(entry[MANUAL], dict) and isinstance(entry[MANUAL].get("path"), str)
                    and where is not None and where.startswith("https://")):   # downloaded: its manual too, from a branch head
                get_manual = (lambda link: fetch(link, MANUAL_LARGEST)) if get is fetch else get
                for key in manual_files(entry):                 # the page's manual, then the unit's when it names one
                    what = "its manual" if key == "path" else "its unit manual"
                    link = manual_link(entry, key)
                    try:
                        manual = get_manual(link)
                    except Exception as problem:
                        faults.append("%s could not be downloaded from %s: %s" % (what, link, problem))
                    else:
                        faults += manual_file_faults(manual, what)
                        held += ", %s held" % what
            if FILES in entry and where is not None and where.startswith("https://"):   # downloaded: its files too, from the same place
                get_file = (lambda link: fetch(link, FILES_LARGEST)) if get is fetch else get
                shown = 0
                for item in entry[FILES]:
                    link = raw_link(entry, item["path"])
                    try:
                        found_file = get_file(link)
                    except Exception as problem:
                        faults.append("its file could not be downloaded from %s: %s" % (link, problem))
                        continue
                    shown += 1
                    faults += file_item_faults(item, found_file)
                if shown:
                    held += ", %d of its files held" % shown
            if BETA in entry and where is not None and where.startswith("https://"):   # downloaded: its beta line too, from its branch
                found_faults, said = beta_held(entry, data, followed, known_firmwares, base_offers(packs, each, entry["firmware"]),
                                               base, get)
                faults += found_faults
                held += said
        if followed:
            held = ", follows %s%s" % (entry[FOLLOW], held)
        if followed and STAGE in entry:                         # held as any followed entry: its stage asks nothing more of the file
            held = ", a beta%s" % held
        if faults:
            refused = True
            lines += ["REFUSED: %s: %s" % (label, fault) for fault in faults]
        else:
            lines.append("ok: %s (%s%s)" % (label, entry["status"], held))
        if told:                                                # information: it changes no answer
            lines.append(DECLARES % (label, told))
    if looked and not at_hand:                                  # a file named otherwise than its entry would pass unread
        refused = True
        lines.append("REFUSED: the folders given (%s) hold no entry's file: a file is looked for by the last part of its entry's"
                     " path, or as <id>.pack" % ", ".join(folders))
    lines.append("%d entries, %s" % (len(packs), "REFUSED" if refused else "all in order"))
    return lines, not refused


def read_json(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def parsed(path, data):
    """A file of the listing's folder read as JSON in UTF-8: (its object, None), or (None, a fault)."""
    try:
        value = json.loads(data.decode("utf-8"))
    except ValueError as problem:                               # UnicodeDecodeError and JSONDecodeError both
        return None, "catalog/%s is not JSON in UTF-8: %s" % (path, problem)
    if not isinstance(value, dict):
        return None, "catalog/%s is not a JSON object" % path
    return value, None


def device_name(name):
    """The name Windows keeps for a device that a file's name stands for (aux in aux.json, aux.x.json or "aux .json"),
    or None. Git for Windows refuses to put such a file on the disk."""
    stem = name.split(".")[0].rstrip(" ")
    return stem if stem.casefold() in WINDOWS_DEVICES else None


def join(files, old_form=False):
    """The listing's folder joined into one listing: (listing, faults). `files` maps each file's path inside the folder,
    parted by /, to its bytes. The listing holds the about and the categories of listing.json and the entries of the
    files in packs/, sorted by their ids, in small letters first. The faults are those of the folder, as texts: a file
    that is not JSON in UTF-8 or not an object (left out), a pack's file not named after its entry's id, listing.json
    missing or with keys other than the about and the categories, two pack files named alike but for small letters and
    capitals, a pack file named after a device Windows keeps (device_name), and any other file. A packs.json is refused with words
    of its own. With `old_form`, a folder that holds packs.json alone is a listing before 2026-11-25: that file's
    listing, with no fault.
    changes.json, when it is there, holds open-field's own notes, {"changes": [...]}, held as the base's list
    (changes_list_faults, its versions at most the base entry's): joined, the list is the base's entry's `changes`, as
    the install page reads it. The base's own file, packs/base.json, holds none: it is one of the release's own files,
    which change only at a release, and the notes must be able to change with none.
    bundles.json, when it is there, holds the maintainer's bundles, {"about": ..., "bundles": [...]}: joined, the list is
    the listing's `bundles`, as written (the about is not joined); their form is held with the listing's (bundles_faults)."""
    if old_form and set(files) == {OLD}:
        listing, fault = parsed(OLD, files[OLD])
        return (listing if listing is not None else {}), ([] if fault is None else [fault])
    listing, faults, packs, alike, notes, bundles = {}, [], [], {}, None, None
    for path in sorted(files):
        parts = path.split("/")
        if path == BUNDLES_FILE:
            value, fault = parsed(path, files[path])
            if fault:
                faults.append(fault)
            elif set(value) != BUNDLES_FILE_KEYS:
                faults.append("catalog/%s is not an object with the keys about and bundles alone: a few words on what a "
                              "bundle is, and the bundles in the order the install page shows them" % BUNDLES_FILE)
            elif not plain(value["about"], 2000):
                faults.append("catalog/%s: its about is not one line of plain characters" % BUNDLES_FILE)
            else:
                bundles = value[BUNDLES]
        elif path == NOTES:
            value, fault = parsed(path, files[path])
            if fault:
                faults.append(fault)
            elif set(value) != {CHANGES}:
                faults.append("catalog/%s is not an object with the one key changes: open-field's own notes, newest first" % NOTES)
            else:
                notes = value[CHANGES]
        elif path == OLD:
            faults.append("catalog/%s: the listing is one file a pack since %s, and each entry goes into "
                          "catalog/%s/<id>.json (docs/catalog.md)" % (OLD, SINCE, PACKS))
        elif path == SHARED:
            shared, fault = parsed(path, files[path])
            if fault:
                faults.append(fault)
                continue
            other = sorted(set(shared) - SHARED_KEYS)
            if other:
                faults.append("catalog/%s holds keys other than about and categories: %s" % (SHARED, ", ".join(other)))
            listing.update((key, shared[key]) for key in sorted(SHARED_KEYS) if key in shared)
        elif len(parts) == 2 and parts[0] == PACKS and parts[1].endswith(".json"):
            alike.setdefault(parts[1].casefold(), []).append(path)
            device = device_name(parts[1])
            if device:
                faults.append("catalog/%s: Windows keeps the name %s for a device, and git cannot put that file on a Windows "
                              "computer: the pack needs another id" % (path, device))
            entry, fault = parsed(path, files[path])
            if fault:
                faults.append(fault)
                continue
            named = entry.get("id")
            if not isinstance(named, str):
                faults.append("catalog/%s holds an entry with no id to name its file after" % path)
            elif parts[1] != named + ".json":
                faults.append("catalog/%s holds the entry %s: a pack's file is named after its entry's id exactly, "
                              "catalog/%s/%s.json" % (path, json.dumps(named, ensure_ascii=False), PACKS, named))
            packs.append((named if isinstance(named, str) else parts[1][:-len(".json")], entry))
        else:
            faults.append("catalog/%s is no part of the listing, which is catalog/%s, one file a pack, catalog/%s/<id>.json, "
                          "and maybe open-field's own notes, catalog/%s, and its bundles, catalog/%s"
                          % (path, SHARED, PACKS, NOTES, BUNDLES_FILE))
    for paths in alike.values():
        if len(paths) > 1:
            faults.append("%s are named alike but for small letters and capitals: a Windows or Mac computer keeps only one "
                          "of them, so no two ids may differ in that alone" % " and ".join("catalog/" + path for path in paths))
    if SHARED not in files:
        faults.append("catalog/%s is missing: it holds the listing's about and its categories" % SHARED)
    base = next((entry for named, entry in packs if named == BASE_ID and entry.get("status") == "bundled"), None)
    if base is not None and CHANGES in base:
        faults.append("catalog/%s/%s.json holds changes: open-field's own notes go into catalog/%s, because the base's entry "
                      "is one of the release's own files and changes only at a release, and a note may change with none"
                      % (PACKS, BASE_ID, NOTES))
    elif notes is not None and base is None:
        faults.append("catalog/%s holds open-field's notes, and the listing has no bundled base's entry, catalog/%s/%s.json, to carry them"
                      % (NOTES, PACKS, BASE_ID))
    elif notes is not None:
        most = base["version"] if is_int(base.get("version")) and base["version"] >= 1 else None
        found = ["catalog/%s: %s" % (NOTES, fault) for fault in changes_list_faults(notes, most, "the base entry's", True)]
        faults += found
        if not found:                                           # joined: the base's entry carries them, as the install page reads it
            packs = [(named, dict(entry, **{CHANGES: notes}) if entry is base else entry) for named, entry in packs]
    listing["packs"] = [entry for _key, entry in sorted(packs, key=lambda pair: (pair[0].casefold(), pair[0]))]
    if bundles is not None:                                     # the about stays in the folder: the page shows the bundles alone
        listing[BUNDLES] = bundles
    return listing, faults


def read_folder(folder):
    """Every file under a folder, however deep: {its path inside the folder, parted by /: its bytes}."""
    files = {}
    for where, folders, names in os.walk(folder):
        folders.sort()
        for name in sorted(names):
            full = os.path.join(where, name)
            with open(full, "rb") as f:
                files[os.path.relpath(full, folder).replace(os.sep, "/")] = f.read()
    return files


def read_listing(path, old_form=False):
    """A listing: (listing, faults). A folder is joined (`join`); a file is a listing joined into one already, as the
    install page reads it, and has no fault of a folder."""
    if os.path.isdir(path):
        return join(read_folder(path), old_form)
    return read_json(path), []


def joined_text(listing):
    """A listing joined into one file's text, as --join writes it."""
    return json.dumps(listing, indent=2, ensure_ascii=False) + "\n"


class NoHistory(Exception):
    """Why the dates of listing cannot be read from git."""


# What would point git at another repository than the one the folder lies in (a hook's, say): left out of its calls.
REPOSITORY_ENV = ("GIT_DIR", "GIT_WORK_TREE", "GIT_INDEX_FILE", "GIT_OBJECT_DIRECTORY", "GIT_ALTERNATE_OBJECT_DIRECTORIES",
                  "GIT_COMMON_DIR", "GIT_NAMESPACE")


def git_says(git, where, words, given=None):
    """What git answers in the folder `where`, as bytes; NoHistory when it cannot be run or answers otherwise than 0."""
    env = {key: value for key, value in os.environ.items() if key not in REPOSITORY_ENV}
    try:
        done = subprocess.run([git, "--literal-pathspecs", "-C", where] + list(words), input=given, capture_output=True,
                              env=env, timeout=60)
    except FileNotFoundError:
        raise NoHistory("git is not at hand") from None
    except (OSError, subprocess.SubprocessError) as problem:
        raise NoHistory("git could not be run: %s" % problem) from None
    if done.returncode:
        said = done.stderr.decode("utf-8", "replace").strip().splitlines()
        raise NoHistory("git %s answered %d%s" % (words[0], done.returncode, ": " + said[-1] if said else ""))
    return done.stdout


def listed_ids(data, old_form):
    """The ids of the entries with the status listed and no stage (a beta is listed as stable when it drops it) in a
    file of the listing's folder as it stood at a commit: the listing as one file of before 2026-11-25 (`old_form`; its
    packs a list of entries, or a map of them) or one pack's file. A file that cannot be read gives none."""
    try:
        value = json.loads(data.decode("utf-8"))
    except (AttributeError, ValueError):                        # no file (None), or not JSON in UTF-8
        return []
    if not isinstance(value, dict):
        return []
    if old_form:
        packs = value.get("packs")
        entries = packs.items() if isinstance(packs, dict) else enumerate(packs) if isinstance(packs, list) else ()
    else:
        entries = [(None, value)]
    named = [(entry.get("id", key), entry) for key, entry in entries if isinstance(entry, dict)]
    return [name for name, entry in named if isinstance(name, str) and entry.get("status") == "listed" and STAGE not in entry]


def listed_dates(folder, git="git"):
    """The date each pack was first listed, read from the history of the git repository the listing's folder lies in:
    ({id: "YYYY-MM-DD"}, None), or (None, why there are none). An id's date is the committer's date, in UTC, of the
    first commit of HEAD's first-parent history in which an entry of that id has the status listed and no stage, in the
    listing of either form: packs.json before 2026-11-25, packs/<id>.json since. A beta (`stage`) is dated by the
    first commit that lists it without one, the day it went stable. Only the commits that changed the folder are
    walked, and only the files each changed are read, all in one go. A shallow history, a folder no commit holds, or
    git failing or missing gives none."""
    try:
        said = git_says(git, folder, ["rev-parse", "--is-shallow-repository", "--show-toplevel", "--show-prefix"])
        shallow, top, prefix = said.decode("utf-8").split("\n")[:3]
        if shallow != "false":
            raise NoHistory("the history is shallow: a checkout of the whole history has them (fetch-depth: 0)")
        log = git_says(git, top, ["log", "--first-parent", "--reverse", "--diff-merges=first-parent", "--no-renames", "--raw",
                                  "--no-abbrev", "-z", "--no-color", "--no-show-signature", "--format=%x01%H %ct", "HEAD",
                                  "--", prefix or "."])
        old, one = prefix + OLD, prefix + PACKS + "/"
        commits = []                                            # [(its date, [(old form, the blob of a file it changed)])]
        for chunk in log.split(b"\x01")[1:]:
            head, _, rest = chunk.partition(b"\0")
            stamp = int(head.split()[1])
            fields = rest.lstrip(b"\n").split(b"\0")
            files = []
            for meta, path in zip(fields[0::2], fields[1::2]):  # :<old mode> <new mode> <old blob> <new blob> <status>, its path
                _old_mode, new_mode, _old_blob, blob, status = meta.decode("ascii").lstrip(":").split()
                path = path.decode("utf-8", "surrogateescape")
                if status[:1] == "D" or not new_mode.startswith("100"):
                    continue
                if path == old or (path.startswith(one) and path.endswith(".json") and "/" not in path[len(one):]):
                    files.append((path == old, blob))
            day = datetime.datetime.fromtimestamp(stamp, datetime.timezone.utc).date().isoformat()
            commits.append((day, files))
        if not commits:
            raise NoHistory("no commit of HEAD's history holds the folder %s" % (prefix or "at the repository's top"))
        wanted = sorted({blob for _day, files in commits for _old_form, blob in files})
        out = git_says(git, top, ["cat-file", "--batch"], given="".join(blob + "\n" for blob in wanted).encode("ascii")) if wanted else b""
        blobs, at = {}, 0
        for blob in wanted:                                     # <blob> blob <size>, its bytes; or <blob> missing
            end = out.index(b"\n", at)
            head = out[at:end].split()
            if head[-1] == b"missing":
                at = end + 1
                continue
            size = int(head[2])
            blobs[blob] = out[end + 1:end + 1 + size]
            at = end + 1 + size + 1
        dates = {}
        for day, files in commits:
            for old_form, blob in files:
                for name in listed_ids(blobs.get(blob), old_form):
                    dates.setdefault(name, day)
        return dates, None
    except NoHistory as why:
        return None, str(why)
    except (ValueError, IndexError, UnicodeDecodeError) as problem:
        return None, "git's answer could not be read: %s" % problem


def with_dates(listing, dates):
    """The listing with its dates of listing (`listed`): its listed entries' ids, in its order, each with the date that
    `dates` gives it; an entry the history does not list has none, and one with a stage, a beta, none either."""
    packs = listing.get("packs") if isinstance(listing.get("packs"), list) else []
    named = [entry["id"] for entry in packs if isinstance(entry, dict) and entry.get("status") == "listed"
             and STAGE not in entry and isinstance(entry.get("id"), str)]
    return dict(listing, **{LISTED: {name: dates[name] for name in named if name in dates}})


def main(argv=None):
    parser = argparse.ArgumentParser(description="Check the listing of packs, the folder catalog/.")
    parser.add_argument("--catalog", default=CATALOG, help="the listing: its folder, or a listing joined into one file (default: catalog/)")
    parser.add_argument("--before", help="the listing before the change, to hold the change against: its folder or one file, "
                                         "a listing of before %s included" % SINCE)
    parser.add_argument("--files", action="append", default=[], help="a folder with pack files to hold the entries to (more than one may be given)")
    parser.add_argument("--fetch", action="store_true", help="download each listed entry's file, at its commit or from the branch it follows, and hold the entry to it")
    parser.add_argument("--join", metavar="OUT", help="write the listing joined into one file, as the install page reads it, "
                                                      "when its folder is in order; nothing else is checked")
    args = parser.parse_args(argv)
    try:
        listing, layout = read_listing(args.catalog)
    except (OSError, ValueError) as problem:
        print("REFUSED: the listing cannot be read: %s" % problem)
        return 1
    if args.join:
        if layout:
            for fault in layout:
                print("REFUSED: the listing: %s" % fault)
            print("REFUSED: nothing written to %s" % args.join)
            return 1
        dated = ""
        if os.path.isdir(args.catalog):                         # a file is written as it was read
            dates, why = listed_dates(args.catalog)
            if dates is None:
                print("the dates of first listing are left out: %s" % why)
            else:
                listing = with_dates(listing, dates)
                listed = sum(1 for entry in listing["packs"]                   # a beta (its stage) is dated when it goes stable
                             if isinstance(entry, dict) and entry.get("status") == "listed" and STAGE not in entry)
                dated = ", %d of its %d listed dated from git's history" % (len(listing[LISTED]), listed)
        try:
            with open(args.join, "w", encoding="utf-8", newline="\n") as f:
                f.write(joined_text(listing))
        except OSError as problem:
            print("REFUSED: the listing cannot be written: %s" % problem)
            return 1
        packs = listing.get("packs") if isinstance(listing, dict) else None
        print("the listing joined into %s: %d entries%s" % (args.join, len(packs) if isinstance(packs, list) else 0, dated))
        return 0
    try:
        before, earlier = read_listing(args.before, old_form=True) if args.before else (None, [])
    except (OSError, ValueError) as problem:
        print("REFUSED: the listing before the change cannot be read: %s" % problem)
        return 1
    if earlier or (before is not None and not (isinstance(before, dict) and isinstance(before.get("packs"), list))):
        for fault in earlier:
            print("REFUSED: the listing before the change: %s" % fault)
        print("REFUSED: the listing before the change is not a listing")
        return 1
    lines, in_order = check(listing, firmwares(), before=before, folders=args.files, download=args.fetch, layout=layout)
    for line in lines:
        print(line)
    return 0 if in_order else 1


if __name__ == "__main__":
    sys.exit(main())
