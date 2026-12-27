# Pack catalog: listing your pack on the install page

The install page displays packs from the catalog in [`catalog/`](../catalog/), grouped by category. Each pack has its own JSON entry at `catalog/packs/<id>.json`, while `catalog/listing.json` holds shared metadata (categories and schema settings) and `catalog/changes.json` open-field's own release notes ([What's new](#whats-new)).

To list a pack, open a pull request adding `catalog/packs/<id>.json`. Feature pack binaries are never committed to this repository (only `base.pack` is bundled here): your `.pack` file stays in your own public GitHub repository, and your catalog entry references it by commit hash and SHA-256. The install page fetches the file directly from GitHub and verifies its SHA-256 before sending anything to a device ([On the install page](#on-the-install-page)).

Alternatively, an entry can track a branch in your repository so new commits publish automatically without opening a PR here ([Following a branch](#following-a-branch)).

If you haven't built a pack yet, start with [A first pack](first-pack.md).

## An entry

Each entry lives in `catalog/packs/<id>.json`, named identically to its `id`. Example pinned entry (`catalog/packs/notes.json`):

```json
{
  "id": "notes",
  "author": "your-github-name",
  "status": "listed",
  "categories": ["tools"],
  "description": "Shift and the help key open a page of notes kept in its own folder.",
  "repository": "https://github.com/your-github-name/notes-pack",
  "commit": "the full commit id, forty digits of 0-9 and a-f",
  "path": "notes.pack",
  "sha256": "the file's SHA-256, sixty-four digits of 0-9 and a-f",
  "bytes": 5120,
  "version": 1,
  "firmware": "1.7.3",
  "places": 0,
  "needs": [],
  "level": 3,
  "folders": [{"name": "notes", "place": "notes"}],
  "files": [{"path": "start.txt", "sha256": "the file's SHA-256", "bytes": 120, "to": "notes/start.txt"}]
}
```

(`files` is optional: see [Files for the pack's folders](#files-for-the-packs-folders).)

| Field | Description |
| --- | --- |
| `id` | Pack name matching the pack header (`recipe.json`'s `name`). Used as `<id>.pack` on the device: 1–15 ASCII characters, none of `/ \ : * ? " < > |`, no leading or trailing space/dot. Permanently reserved once registered. |
| `author` | Display name shown next to the pack (GitHub username, org name, or handle). Up to 39 letters, digits, and single hyphens. Cannot be `open-field` (reserved for base/examples). |
| `status` | `reserved`, `bundled`, `listed`, or `retired` ([Status](#status)). |
| `categories` | 1–3 valid category IDs ([Categories](#categories)). |
| `description` | Single-line summary shown on the install page (max 140 ASCII characters). |
| `repository`, `commit`, `path` | Public GitHub repo URL, full 40-char commit hash, and repo-relative path to the `.pack` file. |
| `follow` | Branch-tracking entries only (replaces `commit`): branch name (1–100 chars of `A-Za-z0-9_.-`, no leading `.` or `-`, no `..`, no trailing `.` or `.lock`, no `/`). |
| `sha256`, `bytes` | Expected SHA-256 hex digest and byte length of the `.pack` file (pinned entries only). |
| `version` | Pack header version. Must monotonically increase on updates (except when moving to a new firmware version). In branch-tracking entries: minimum accepted version. |
| `firmware` | Target OS version matching a profile in `profiles/op1f-<version>.json` (currently `1.7.3`). |
| `places` | Number of patched firmware sites (`0` for pure card-based packs). |
| `needs` | Required dependency pack IDs (`["base"]` for non-card packs that import base symbols; `[]` for card-based packs). In branch-tracking entries: allowlist of dependencies the pack may require. |
| `level` | Required base level for card-based packs, `1`–`10` ([docs/base.md](base.md)). |
| `folders` | 0–8 disk folders declared by the card under `user/pf/`, each with `name` (shown in disk mode) and `place` (subdirectory name). In branch-tracking entries: allowlist of folders the pack may request. |
| `picture` | Optional thumbnail for `listed` entries: `{"path": ..., "sha256": ..., "bytes": ...}` (pinned) or `{"path": ...}` (branch-tracking). See [A picture](#a-picture). |
| `files` | Optional extra files for the pack's own folders, 0–8 items, `listed` entries only: `{"path": ..., "sha256": ..., "bytes": ..., "to": ...}` (pinned) or `{"path": ..., "to": ...}` (branch-tracking). See [Files for the pack's folders](#files-for-the-packs-folders). |
| `changes` | Optional notes on what is new in each version, shown on the install page: `{"path": "<file>.json"}`, a file in your repository that you change without a pull request here (the base's entry has none: open-field's own notes are `catalog/changes.json`). See [What's new](#whats-new). |
| `manual` | Optional manual for `listed` entries, shown in a panel on the install page: `{"path": "<file>.md"}`, a Markdown file in your repository that you change without a pull request here. See [A manual](#a-manual). |
| `formerly` | Optional, for a pack that takes a new name: the `id` of the `retired` entry it replaces. See [A new name](#a-new-name). |
| `note` | Optional, `retired` entries only: one sentence (max 140 ASCII characters), what replaces the pack or what to do. The install page shows it to an owner who still has the pack's file on the unit. |
| `stage` | Optional, for a pack still being worked on: `"beta"`, its one value, on a `listed` entry that follows a branch and names `changes`. See [A beta](#a-beta). |
| `beta` | Optional, for a stable pack's next version in test: `{"follow": "<branch>"}`, plus `"path"` when the file lies elsewhere on that branch. Only on a `listed` entry without `stage`, which names `changes`. See [A beta](#a-beta). |
| `report` | Optional, only with `stage` or `beta`: where testers tell you what breaks, one `https://` address of at most 300 characters with no spaces. Without it, the page links `<repository>/issues`. |

`base.pack`'s entry uses `offers_level` instead of `level` to advertise the highest base level it provides. Entries requiring a higher level are rejected.

Some post-level-6 features require a minimum base version rather than a higher level: yielding `places` asks ([level 6](level-6.md#giving-way-base-31)) require base 31+, and custom `options` settings ([level 6](level-6.md#settings-base-32)) require base 32+ (older bases ignore those asks while loading the rest of the pack). Features added after level 10 use capability symbols (`op1f_hold_1` from base 33, `op1f_layer_1` from base 35, `op1f_parts_1` from base 36, `op1f_sample_1` from base 39, `op1f_memory_2` from base 41, `op1f_drum_engine_1` from base 43), causing older bases to skip the pack cleanly ([docs/base.md](base.md#after-level-10-parts-with-a-mark-of-their-own)). `catalog_check.py` rejects entries requiring a newer base than currently listed.

Every new effect the catalog lists runs on a host's wagons. A pack listed for the first time (a new entry, or a reserved one listed at last) declares `"wagons": true` on each of its effects except a layer ([level 8](level-8.md), "Your effect on a wagon"), or `catalog_check.py` rejects it. A new version of a pack listed before, and a pack that takes a new name with `formerly` (held against the entry it replaces), may keep an effect its listed file had without wagons, so its fixes still reach owners; an effect that file declared wagons on keeps them, and an effect that file did not have declares them. The pull request's check downloads the file listed before to compare; when it cannot be downloaded or read, the check does not refuse but says `its wagons not held` on the entry's line, for the reviewer. A beta's file, and the later versions pushed to a followed branch, are not held to this rule.

Fields from `version` onward are verified directly against the `.pack` header. Run `python -I tools/pack_build.py check --pack <file>` to inspect `name`, `version`, `entries` (`places`), `works with` (`needs`), `wants` (`op1f_level_<n>`), and `folders`.

Example branch-tracking entry (following `main`):

```json
{
  "id": "notes",
  "author": "your-github-name",
  "status": "listed",
  "categories": ["tools"],
  "description": "Shift and the help key open a page of notes kept in its own folder.",
  "repository": "https://github.com/your-github-name/notes-pack",
  "follow": "main",
  "path": "notes.pack",
  "version": 1,
  "firmware": "1.7.3",
  "needs": [],
  "folders": [{"name": "notes", "place": "notes"}],
  "files": [{"path": "start.txt", "to": "notes/start.txt"}]
}
```

Branch-tracking entries omit `commit`, `sha256`, `bytes`, `places`, and `level`—the install page inspects those dynamically from the downloaded binary.

## Files for the pack's folders

Some packs need data beside the pack file: a sample, a set of presets. An entry may list such files in `files`, and the install page puts them into the pack's own folders when it installs the pack. For example, a pack called `felt` that keeps a sample in its folder `felt`:

```json
"files": [{"path": "felt.msb", "sha256": "the file's SHA-256", "bytes": 721356, "to": "felt/felt.msb"}]
```

A branch-tracking entry names the path and the destination only, as the file at the head of the branch moves:

```json
"files": [{"path": "felt.msb", "to": "felt/felt.msb"}]
```

The rules:

- `files` holds 0 to 8 items and only `listed` entries may have it (`reserved`, `bundled` and `retired` entries may not).
- `path` is repo-relative in the pack's own `repository`, at the entry's `commit` (or the head of its branch): 1–200 characters in parts separated by single `/`, each part of `A-Z a-z 0-9`, space, `.`, `_`, `(`, `)`, `+` and `-`, and none `.` or `..`.
- `bytes` is 1 to 33,554,432 (32 MiB). A pinned item has `sha256` and `bytes`; a branch-tracking item has neither.
- `to` is the path under `user/pf/` on the unit: 3 to 39 bytes in 2 to 4 parts separated by single `/`. Each part is 1 to 31 characters of `A-Z a-z 0-9`, space, `_`, `-` and `.`, and does not begin or end with a dot or a space. The first part is at most 15 characters and is one of the entry's `folders[].place`, so a pack puts files nowhere but in its own folders.
- No two items have the same `to`, ignoring capitals.
- No item's `to` is a folder on another's: `felt/kit` and `felt/kit/a.wav` in one entry are refused, ignoring capitals.

The install page downloads each file from your repository at the entry's commit, checks its size and SHA-256, and puts it in place in the same change as the pack, making the folders it needs. `catalog_check.py --fetch` holds the files the same way as the pack. A file whose SHA-256 changes in an update is sent again.

Files need a base newer than release 0.33 (its door places files in a pack's folder). On a unit with an older base, the install page puts its own base on first and sends the files right after the restart, once its own base is one that places them; until then it does not install the pack there. Files stay on the unit when the pack is removed.

## What's new

Your pack can say what changed in each version. The install page shows these notes in two places. With a unit connected, it lists what every update would bring: the notes of each version between the one on the unit and the newest. And on the pack's tile, the version number opens the pack's whole history.

The notes live in a file in your own repository, so you change them whenever you like, without a pull request here. Your entry only names it:

```json
"changes": {"path": "changes.json"}
```

The file holds a list under one key, newest first:

```json
{"changes": [
  {"version": 3, "date": "2026-12-04", "items": ["The blue knob scrolls a long note."]},
  {"version": 2, "items": ["Notes are kept over a restart.", "Long lines no longer run off the screen."]}
]}
```

Where the page reads it: for a branch-tracking entry, the head of the branch it follows; for a pinned entry, the head of your repository's default branch (`HEAD`), not the pinned commit. So you can write the next version's note before its pull request is merged: the page leaves out notes above the version it offers, and shows them once that version is listed. It reads the file when a visitor's unit has an older version of your pack, or when they open your pack's history.

The rules:

- `changes` is optional. A pack's entry (`listed`) holds the path alone: a repo-relative `.json` path under the same rules as a picture's path. A list in a pack's entry is refused, and `reserved` and `retired` entries have no `changes`.
- The file is UTF-8 JSON of at most 64 KB (65,536 bytes): an object with the one key `changes`.
- The list holds 1 to 30 notes, newest first, each version once.
- `version` is a whole number from 1. In a branch-tracking pack's file, it goes no higher than the version of the `.pack` on the branch; a pinned pack's may go higher than its entry's (the page waits for it).
- `items` holds 1 to 8 lines, each 1 to 160 plain ASCII characters, not spaces alone.
- `date` is optional: the day the version came out, as `YYYY-MM-DD`, a day the calendar has.
- A note has no other keys.

Write the lines for the people who play your pack: what they will see, hear or press that they could not before. "Hold shift and turn blue to scroll" tells them more than "refactored the scroll handler". For a file in use, see [fx train's](https://github.com/LaP0573/open-field-packs/blob/main/fx%20train/changes.json), named by its entry, `catalog/packs/fx train.json`.

open-field's own notes, the base's, are the one exception: they live here, in `catalog/changes.json`, a file of the same form, and each note also names the `release` it came out in, such as `"0.36"`, and goes no higher than the base entry's `version`. They are not in `catalog/packs/base.json`, which changes only when a base is released, so a note can be added or mended any day. When the site is published, the notes are put into the base's entry in `packs.json`, where the page reads them.

`catalog_check.py` holds the path, and `--fetch` downloads the file from where the page reads it and holds it to these rules. The install page trusts none of it: a note out of form is left out, and the rest are shown. Notes may be corrected at any time, a typo in an old one included.

## A manual

Your pack can carry a manual that owners read on the install page, without leaving it. When your entry names one, the pack's tile shows a `manual` button, and a press opens the manual in a panel: cards with a title each, the keys to press drawn as key caps, the knobs as dots in their colours, pictures of the screen, short text.

The manual is a Markdown file in your own repository, so it reads well on GitHub too, and you change it whenever you like, without a pull request here. Your entry only names it:

```json
"manual": {"path": "manual.md"}
```

The page reads it where it reads your notes file: for a branch-tracking entry, the head of the branch it follows; for a pinned entry, the head of your repository's default branch (`HEAD`), not the pinned commit.

A short manual, complete:

```markdown
# notes

A page of notes kept in the pack's own folder.

![The notes page](pictures/page.png)

## Open the notes

`shift` + `help`

The screen shows the newest note at the top.

- `blue`: scroll through the notes
- `ochre`: pick a note
- `orange`: delete the note picked

> A note is saved as soon as you leave the page.
```

What the page draws (a blank line ends a block):

- `# title`: the manual's title. The panel's header names the pack, so the title is not drawn as a card.
- Everything before the first `## ` heading: the lead, a few lines on what the pack is, maybe a picture.
- `## heading`: starts a card. `### heading`: a smaller heading inside a card.
- A paragraph: its lines joined into one.
- `- item` or `* item`: a list. `1. item` or `1) item`: numbered steps. One level only: an indented item belongs to the same list, and an indented line with no marker continues the item above it.
- `> text`: a note, drawn as a tip. Lines in a row that start with `>` make one note.
- `![alt](path.png)` alone on its line: a picture (a `"title"` after the path is ignored).
- A table: a row `| a | b |`, a row of dashes `|---|---|` (colons allowed), then its rows.
- A fenced block (three backticks before and after): plain text in a box.
- A line of three or more `-`, `*` or `_`: ignored.
- Inside text: `` `x` `` is a key, drawn as a key cap. `` `blue` ``, `` `ochre` ``, `` `grey` `` (or `` `gray` ``) and `` `orange` `` (or `` `red` ``) are the four knobs, drawn as a dot in that knob's colour. `**bold**` or `__bold__`, `*italic*` or `_italic_`, with nothing nested inside. `[text](https://...)` is a link when the address starts with `https://`, has no spaces and is at most 300 characters; otherwise the text alone. A backslash before a punctuation character gives that character plain.
- A keys line: a paragraph made only of keys and knobs, joined by `+`, `,`, `/`, `then`, `or`, `and`, `hold`, `tap`, `turn` or `press`, is drawn as a row of key caps, such as `` `shift` + `T3` `` or `` hold `shift`, turn `blue` ``.
- A knobs legend: a list (not numbered steps) whose every item begins with a knob, such as `` - `blue`: speed ``, is drawn as a legend of the knobs.

Anything else is shown as the plain text it is. The page never treats any part of the file as HTML or as code.

Pictures are PNG files in the same repository, beside the manual: the path is relative to the manual's folder, as GitHub reads it, and stays inside the repository (no `https://`, no leading `/`, no `.` or `..` part; each part of `A-Z a-z 0-9`, space, `.`, `_`, `(`, `)`, `+` and `-`; at most 200 characters from the top of the repository). The page downloads them from the same branch head as the manual when the panel opens. A picture it cannot show, or past the twelfth, shows its alt text instead, and one with no alt text is left out.

The limits:

- `manual` is optional, and only a `listed` entry has one: a repo-relative `.md` path (any case) under the same rules as a picture's path, and optionally a second one, `unit`, for the unit's screen (see "On the unit" below). `reserved`, `bundled` and `retired` entries have none.
- The file is UTF-8 text of at most 64 KB (65,536 bytes), with no NUL character.
- At most 12 pictures, each a PNG of at most 300 KB (307,200 bytes) and 1600 pixels each side.
- At most 24 cards and 400 blocks in all; the rest is left out. A table shows at most 4 columns and 40 rows.
- A card's title or a smaller heading is cut at 80 characters, a picture's alt text at 160.

Write it for someone holding the unit. Name the keys and knobs as they are printed or coloured on it (`shift`, `T3`, `blue`), say what to press in the order they press it, and say what the screen shows when they have. One card for each thing the pack does tells them more than one long page. For a file in use, see [fx train's](https://github.com/LaP0573/open-field-packs/blob/main/fx%20train/manual.md), named by its entry, `catalog/packs/fx train.json`.

`catalog_check.py` holds the path, and `--fetch` downloads the file from where the page reads it and holds it to its size, to UTF-8 text with no NUL character, and to 12 pictures at most (it counts them and downloads none). The install page holds the rest itself as it draws the manual.

### On the unit

Owners can read your manual on the unit too, from its list of packs, without the install page open. You have nothing to do for that: when the page puts your pack on a unit, it lays the same manual out for the unit's screen and sends it along, with your entry's author, first category and description.

What carries over and what changes on the way:

- The lead becomes a first chapter called `about`, and each card a numbered chapter after it. Key caps, knob dots, steps, lists, notes and fenced blocks look much as they do on the page, in letters made for the unit's screen.
- Pictures are shrunk to fit 240 by 112 pixels, half the screen each way, and never blown up. A screenshot of the whole screen comes out at half size, so crop to the part that matters. One that can't be downloaded or read shows its alt text in a frame: for the unit, save your pictures with 8 bits a channel and without interlacing (most tools do); a 16-bit or interlaced PNG shows on the page but not on the unit. The same goes for your pack's picture below.
- A table is one row a line: the first cell in bold, then the others after a dash. Keep tables to two or three short columns.
- A link shows its text alone; the unit can't open it.
- Letters outside Western European ones and a few marks (arrows, dashes, curly quotes, the bullet) are swapped for their plain form, or `?`. Emoji come out as `?`.
- Your pack's picture opens the manual, drawn for the unit's black screen: the clear ground turns black, black and grey lines turn light, coloured parts keep their colour.

A manual written for the page can be long for a screen this size. If you'd rather the unit showed a shorter one, or other words, write a second file in the same format and name it with `unit`:

```json
"manual": {"path": "manual.md", "unit": "manual-unit.md"}
```

The unit then shows that file, and the page's panel still shows `path`'s. `unit` follows every rule `path` does (the path, where it's read, the limits, its pictures beside it), `--fetch` holds it the same way, and an entry can't name `unit` without `path`.

## A picture

`listed` entries may optionally include a thumbnail displayed on the pack tile (150×120 px on desktop, 130×104 px on mobile). Line art on a transparent background works better than screenshots. Packs without a valid thumbnail show a default parcel icon.

Pinned entry format:

```json
"picture": {"path": "thumbs/notes.png", "sha256": "the picture's SHA-256", "bytes": 3012}
```

Requirements:
- Located in the same `repository` and `commit` as the pack, with a repo-relative `.png` path.
- PNG with transparency (alpha channel or `tRNS` chunk).
- Exact **5:4** aspect ratio, max **600×480 px** (300×240 is plenty), max **100 KB** (102,400 bytes).

Branch-tracking entries omit `sha256` and `bytes` and load the image from the head of the tracked branch (replacing the PNG at the same path requires no PR):

```json
"picture": {"path": "thumbs/notes.png"}
```

**Design for light mode.** In dark mode, the install page inverts lightness while preserving hue (black lines become near-white; blue stays blue), so one image works in both themes.

Both `catalog_check.py` and the install page validate PNG signatures, IHDR dimensions/aspect ratio, transparency, size limits, and (for pinned entries) exact size and SHA-256. Invalid or unreachable images fall back to the default icon.

## Categories

| Key | Display label |
| --- | --- |
| `tape` | tape |
| `effects` | effects |
| `synths` | synths |
| `drums` | drums |
| `modulation` | modulation |
| `sequencing` | sequencing |
| `mixer` | mixer |
| `looks` | screens and looks |
| `tools` | tools |
| `examples` | examples |
| `library` | library |

Category definitions are maintained in `catalog/listing.json`. Mention in your PR if you need a new category.

## A new name

An `id` never changes. A pack that takes a new name gets a new entry, under its new `id`, that names its old one in `formerly`, and the old entry becomes `retired` (in the same pull request or before). For example, a pack once listed as `old name`:

```json
"id": "new name",
"formerly": "old name"
```

- `formerly` is the `id` of a `retired` entry of the listing, spelled exactly alike, which names no `formerly` of its own: a pack is renamed once. That entry was `listed` or `retired` before the pull request that names it (`listed` then and `retired` in the same pull request is fine), never one the same pull request adds.
- Only a `listed` or `retired` entry has it, it is not the entry's own `id`, and no two entries name the same one (ignoring capitals).
- It comes with the entry's first listing and then never changes nor goes away, as an `id`.

The install page counts the new entry's likes under the old `id`, so its likes and the hearts already given carry over. Over USB, it takes the old pack's file off the unit (the file whose header names the old `id`; with no header read, the one whose SHA-256 the listing gives for it; with neither, `<old id>.pack`) in the same change that puts the new pack's file on, before it, so the two never run together, and it names the old file on the unit as the old name of the new pack. A file of the old pack picked on the computer does not go on beside the new one.

## Status

- **`reserved`**: reserves an `id` and folder names for an in-progress pack; omits `repository`/`commit` and is not shown on the install page.
- **`bundled`**: binary lives in `builder/` in this repository and is installed automatically (`base.pack` only). Verified locally against `builder/base.pack`.
- **`listed`**: published on the install page.
- **`retired`**: delisted from the install page, while permanently keeping its `id` and folder names reserved to avoid collisions for existing users. While its file is still on a connected unit, the install page says so near the top of the packs, with the entry's `note`.

Entries transition forward only and are never deleted.

## Every author alike

All pack authors follow the same listing process. First-party packs (`8 tracks`, `fx train`, `lfo`, `sidechain`) live in [open-field-packs](https://github.com/LaP0573/open-field-packs) and are listed like any third-party pack. (The folder names `fx` and `lfo` are reserved for `fx train` and `lfo` for backward compatibility with bases ≤20.)

The eleven card-based examples (`wink`, `yoyo`, `list`, `sketch`, `echo`, `duet`, `dub`, `crush`, `ping`, `pluck`, `fold`) have `reserved` entries to protect their IDs and folders (`list`, `sketch`, `echo`, `dub`) without cluttering the install page. `trampolines` has no catalog entry.

## On the install page

During GitHub Pages deployment (`.github/workflows/pages.yml`), `catalog/` is merged into a single `packs.json` alongside `index.html`. That file also carries a `listed` map from each listed pack's `id` to the date it was first listed, read from `main`'s git history; the page puts the packs in order by it when "new" is the order chosen (the packs have an order: new, liked or a–z, new at first). A pack with `stage` has no date there; once it drops `stage`, its date is the first day `main` lists it without one. The install page displays:

- `base.pack` (always installed; not toggleable).
- All `listed` entries matching the unit's firmware, grouped under their first category with description, author, version, dependencies, size, and selection toggle.
- A `latest from <author>'s <branch>` badge on branch-tracking entries.
- A `beta` tab, last in the row: the packs with `stage`, and the stable packs whose `beta` has a build ahead of them, newest build first ([A beta](#a-beta)). A pack with `stage` is in that tab alone.
- What is new ([What's new](#whats-new)): with a unit connected, the notes of every version between the unit's and the newest, for the base and for each pack with an update out; and each pack's whole history behind the version number on its tile. A pack's notes file is fetched from its repository when it is first needed: the head of the followed branch, or of the default branch for a pinned pack. The base's notes come with the listing.
- The security notice: **a pack is a program that can read and write the files on your unit: take packs only from people you trust**.

**Downloads and verification:**
- **Pinned entries**: fetched on selection from `https://raw.githubusercontent.com/<owner>/<repo>/<commit>/<path>` and verified against `bytes` and `sha256`. Mismatches are rejected and deselected. Required dependencies are auto-selected.
- **Branch-tracking entries**: fetched once on page load from `https://raw.githubusercontent.com/<owner>/<repo>/refs/heads/<branch>/<path>` and validated against the rules in [Following a branch](#following-a-branch). The validated bytes are reused on install without a second fetch. Entries that fail validation are hidden and logged.
- **A stable entry's `beta`**: fetched on page load the same way, from the head of the beta's branch, and held to its entry ([A beta](#a-beta)). A beta file that fails is left out and logged, and the stable pack is still offered. One that is not ahead of the stable version is left out quietly.
- **Memory calculation**: the page also downloads listed packs currently installed on the device (matched by SHA-256) to inspect their memory footprint (branch-tracking packs reuse their already-fetched bytes).

These `raw.githubusercontent.com` fetches are the page's only external requests for packs (enforced by `tools/tests/test_tree.py`, `ThePagesOnAHost`). The one other site the page talks to is the like counter (`LIKES` in `builder/catalog.mjs`, [likes/README.md](../likes/README.md)): it reads the like counts on load and sends a pack's id when a visitor presses its like button. Its counts give the "liked" order, the packs with the most likes first.

Feature packs are transferred over USB MIDI from the packs section after open-field is installed, requiring on-device T1 confirmation ([docs/guide.md](guide.md#adding-a-feature)).

## Bundles

A bundle is a named set of listed packs that the install page adds in one press, say everything you need to use the tape as a studio. The bundles live in `catalog/bundles.json`: an `about` and a list `bundles`, in the order the page shows them. Each bundle has:

- `id`: its name, up to 24 characters, none of `/ \ : * ? " < > |`, no two alike ignoring capitals.
- `description`: one sentence, up to 140 characters.
- `packs`: 2 to 32 pack ids, each written exactly as in its entry, none twice. Only `listed` packs, and no pack with a `stage`.
- `tip` (optional): one thing to do on the unit afterwards, up to 160 characters.
- `standin` (optional): one of its own packs, whose picture the page shows for the bundle.
- `picture` (optional): a file name like `essentials.svg` (small letters, digits and dashes) in `builder/bundles/`: a drawing made for the bundle's colour ([builder/bundles/README.md](../builder/bundles/README.md)).

Only the maintainer adds or changes bundles. You can share your own set already: pick your packs on the install page and send the link it gives you. If you think it should be on the page for everyone, open an issue with the [Suggest a bundle](../.github/ISSUE_TEMPLATE/bundle.yml) form; thumbs-ups on it count as interest.

If your pull request takes a pack off the listing (retires it), take it out of every bundle in `catalog/bundles.json` in the same pull request, or the check refuses it.

## Getting your pack listed

1. **Build and test on hardware.** Automated checks cannot execute your pack; reviewers will ask what you tested on an OP-1 Field.
2. **Commit the `.pack` file to a public GitHub repository.** Commit it directly to the repo rather than attaching it only to a GitHub Release—browsers can fetch raw repo files over CORS, whereas release attachment redirects fail browser fetch policies.
3. **Create `catalog/packs/<id>.json`** referencing the full commit SHA or tracked branch. The filename must match `id` exactly (including case and spaces), must be case-insensitively unique across all entries, and cannot use Windows reserved device names (`con`, `aux`, `nul`, `com1`, etc.).
4. **Validate locally** with your `.pack` file in a folder:

```bash
python -I tools/catalog_check.py --files <folder>
```

   This validates catalog syntax and checks your binary against your entry (printing actual size/SHA-256 on mismatch). Other authors' entries without local binaries are schema-checked and marked `its file not held`. If you author multiple entries and provide one local file, all of your entries must have matching files in that folder.
5. **Open a PR touching only `catalog/packs/<id>.json`** (avoiding merge conflicts with other authors). Describe what the pack does, how you tested it, and where its source lives. `.github/workflows/listing.yml` automatically fetches your binary and validates the entry.
6. **Review.** The maintainer reviews your source, tests the pack on hardware, and merges or provides feedback. Once merged, the next site publish makes it live.

To release a new version of a pinned pack, open a PR updating `commit`, `sha256`, `bytes`, and bumping `version`. Switching between pinned and branch-tracking also goes through a PR. The version's note goes into your notes file, in your own repository, with no PR ([What's new](#whats-new)).

## A pull request that still changes catalog/packs.json

Prior to 2026-11-25, all entries lived in a single `catalog/packs.json` file, causing frequent merge conflicts. That file has been removed and is rejected by `catalog_check.py`.

If you have an older PR modifying `catalog/packs.json`:
- **Update your branch**: rebase/merge `main`, delete `catalog/packs.json`, move your entry into `catalog/packs/<id>.json`, and push; or
- **Leave a comment** asking the maintainer to migrate your entry during merge.

## Following a branch

Branch-tracking entries specify `"follow": "<branch>"` instead of `"commit"`. The install page loads the `.pack` from the branch head on every visit. `version` sets the minimum accepted version (initially the reviewed version) and can never decrease.

**Publishing updates:** push a new `.pack` at the same path on that branch with a higher `version` in its recipe—no PR to `open-field` is needed (GitHub's CDN may cache the previous file for up to 5 minutes). Push the version's note in your notes file with it ([What's new](#whats-new)). Changing `folders`, `needs`, `firmware`, `repository`, `path`, or `follow` still requires a PR.

**Client-side validation performed in the browser before offering a branch-tracking pack:**
1. File size ≤ 2 MB (2,097,152 bytes).
2. Valid format-3 pack: header sizes match file size, CRC-32 matches, section tables parse cleanly, and card offset is valid.
3. Header pack name equals `id`.
4. Target firmware hash matches `firmware`.
5. Header version ≥ entry `version`.
6. Every required dependency is in `needs`.
7. Required base level ≤ currently listed base's `offers_level`.
8. Every requested card folder (`name` and `place`) is listed in `folders`.

Failures hide the pack and log the reason. Run `python -I tools/catalog_check.py --fetch` (or `--files <dir>`) after pushing to verify everything passes.

Users see the badge `latest from <author>'s <branch>` with the tooltip: *"This file comes straight from `<author>`'s branch `<branch>` as it stands today: its new versions reach this page without a review."*

**Trade-offs of branch tracking:**
- Updates reach users immediately with no maintainer review.
- Users installing on different days may receive different binaries, and older versions are not pinned here.
- CI and maintainer review only inspected the initial version.

Pinned entries avoid all of these trade-offs because every update is reviewed and hash-locked.

## A beta

A beta lets owners try your pack before it is stable. The install page shows betas in a tab of their own, `beta`, and tells owners that nobody reviews a beta's builds. A beta is one of two kinds.

**A pack still being worked on.** Its entry is listed with `"stage": "beta"`. It follows a branch, as in [Following a branch](#following-a-branch), and names its notes:

```json
{
  "id": "grain",
  "author": "your-github-name",
  "status": "listed",
  "stage": "beta",
  "categories": ["synths"],
  "description": "A granular engine: it plays small pieces of the sample under your keys.",
  "repository": "https://github.com/your-github-name/grain-pack",
  "follow": "beta",
  "path": "grain.pack",
  "version": 1,
  "firmware": "1.7.3",
  "needs": [],
  "folders": [{"name": "grain", "place": "grain"}],
  "changes": {"path": "changes.json"},
  "report": "https://github.com/your-github-name/grain-pack/issues"
}
```

Owners can install it, keep it updated and like it, but it shows in the `beta` tab alone: not in `all`, `new`, `top` or the categories.

**The next version of a stable pack.** The entry stays as it is, pinned or following a branch, and adds a `beta`: the branch your test builds go to.

```json
"changes": {"path": "changes.json"},
"beta": {"follow": "next"}
```

The pack keeps its place on the page and shows in the `beta` tab too. Its tile gets a switch, `stable v12 | beta v13`, and the owner picks which one goes on their unit. Add a `path` to the `beta` only when the file lies at another path on that branch: `"beta": {"follow": "next", "path": "build/drift.pack"}`.

The beta's file keeps to the entry the way a followed file does (the eight checks of [Following a branch](#following-a-branch)): its name is the `id`, it is built for the entry's `firmware`, and it needs no pack and asks for no folder that the entry does not name. The entry's `files` go with it, read from the beta's branch at the same `path` and `to`. Its manual is the stable one's.

**How a build reaches testers.** Push a new `.pack` with a higher `version` to the branch. No pull request here: the page reads the head of the branch each time it opens. A stable pack's beta is offered only while its version is above the stable one, which is the entry's `version` for a pinned pack and the followed file's for a followed one. Once the stable version catches up, the beta is not offered until your next build. That is not an error: `catalog_check.py --fetch` says `not ahead` and passes.

**Notes.** A beta names `changes`; one without it is refused. Push each build's note with the build, and give it a `date`. The `beta` tab puts the newest builds first, by the `date` of each beta's newest note. A beta whose newest note is older than 90 days, or has no date, shows as quiet: dimmed, and last. A stable pack's beta reads your notes file as it stands on the beta's branch.

**Going stable.** Open a pull request that drops `stage` (and `report`, unless the entry adds a `beta` for its next version). The same pull request may pin a commit in place of `follow`. A pack goes that way only: an entry listed without `stage` never gains it, while a new entry may come with it. If you retire a beta, drop `stage` in the same pull request. In the `new` tab, the pack's date is the day it went stable.

**Numbering.** Give the stable release a version above every beta build. A unit with a beta build on it then sees the stable release as an update.

**`report`.** Where testers tell you what breaks: one `https://` address of at most 300 characters, with no spaces. Only an entry with `stage` or `beta` has one. Without it, the page links your repository's issues, `<repository>/issues`.

**The review.** A beta's listing is reviewed for the listing check and for harm to the unit, not for how well the pack works: finding that out is what testers are for. Later builds are not reviewed at all.

The rules, held by `catalog_check.py`:

- `stage` is only on a `listed` entry, and its one value is `"beta"`. That entry follows a branch (a pinned beta is refused), names `changes`, and has no `beta`.
- `beta` is only on a `listed` entry without `stage`, pinned or followed, and that entry names `changes`. It holds `follow`, under the rules of `follow`, and when the entry follows a branch itself, another one. It holds `path` only when the file lies elsewhere on that branch, under the rules of `path`. No other key.
- `report` is only on an entry with `stage` or `beta`.
- An entry listed without `stage` never gains it. Dropping it is going stable.

`catalog_check.py --fetch` holds a `stage` entry as any followed entry. For a `beta`, it downloads the file at the head of the beta's branch and holds it as a followed file, with its version above the stable one; it holds the beta's files and notes from the same branch.

## One firmware for each entry

Each pack ID has one catalog entry targeting one OS version. Because `.pack` files embed a target firmware hash, the loader skips packs built for a different OS version.

When open-field migrates to a newer OS version:
1. Rebuild your pack against the new firmware profile.
2. Commit the new `.pack` file to your repository (leaving old commits intact).
3. Open a PR updating `commit`, `sha256`, `bytes`, and `firmware` (`version` may stay the same during a firmware migration—the only case where changing the binary without bumping `version` is allowed).

Do not delete or force-push away commits holding older firmware builds, as archived install pages may still reference them. For branch-tracking entries, move the new firmware build to a separate branch and update `follow` and `firmware` via PR so the old branch stays valid for older OS users.

## Running catalog checks locally

Validate catalog schema and naming rules:

```bash
python -I tools/catalog_check.py
```

This verifies that `catalog/` contains only `listing.json`, valid `packs/<id>.json` files and open-field's own notes, `changes.json`, with exact filename matching, case-insensitive uniqueness, and no Windows reserved names.

Validate local build outputs (`base.pack`, examples, and a local checkout of `open-field-packs`):

```bash
python -I tools/catalog_check.py --files out/packs --files out/examples --files <path to open-field-packs>
```

When `--files` contains at least one file for a given author, every file-backed entry by that author is verified (missing files fail); other authors' entries are schema-checked only. Every passed `--files` folder must contain at least one matching pack file.

Fetch and verify every listed entry from GitHub:

```bash
python -I tools/catalog_check.py --fetch
```

Each entry prints `ok` or `REFUSED` with a reason; exit code `0` means all checks passed. An entry whose file was read also prints an `info` line when its card declares cycles or memory, in an ask for a stage, memory, an effect, an engine, a drum engine that sounds or an LFO layer with a wave: the line names each of them with its cycles and its bytes. A card with none of those asks, or a file not read as the entry's, gets no line. That line is information only and never refuses an entry: what a pack declares within the base's limits is its maker's choice.

## What is held, and what is not

The catalog enforces global uniqueness (case-insensitive) for pack `id`s and disk-mode folder names/places. Folder names cannot collide with reserved directories: `synth`, `drum`, `tapes`, `mixdown` (stock), `packs` (loader), `logs` (base), or `manuals` (base, for the descriptions and manuals the install page sends).

Keybindings are not reserved in the catalog; if two packs claim the same key combination, their authors coordinate directly.

A pack's notes ([What's new](#whats-new)) and its manual ([A manual](#a-manual)) are held to their form, not read for what they say: they are the author's own words, and they can change at any time without a pull request here.

## Security notice

Packs run native code inside the firmware with no sandboxing. Maintainer review checks source code and tests on hardware at the time of listing, but is not a security guarantee—and subsequent pushes to branch-tracking packs are completely unreviewed.

A beta's builds are pushes to a branch too, whether the pack has `stage` or a stable pack names a `beta`: nobody reviews them, as any followed branch's ([A beta](#a-beta)).

A pack's "what's new" notes and its manual are its author's words, read from their repository when the page shows them, shown as text and never treated as HTML. Nobody here reviews them.
