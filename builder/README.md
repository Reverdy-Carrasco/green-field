# Web installer and firmware builder

This directory contains the browser-based install page, platform helper scripts for device file I/O (Windows, macOS, and Linux), and the JavaScript firmware patcher. Everything runs locally in your browser on your own firmware file—nothing is uploaded, and no stock firmware is stored here.

| File | Purpose |
| --- | --- |
| `index.html` | Web installer UI: checks the connected OP-1 Field over USB MIDI, builds the patched firmware image, plans the flash layout, and manages packs. |
| `open-field-helper.ps1` | Windows PowerShell helper. Because browsers cannot directly access the OP-1 Field drive on Windows, this script dumps your stock firmware and logs, lists the disk, waits for the page's install plan, copies the patched firmware (plus any pad file and `base.pack`) onto the unit, and verifies each copied file by SHA-256. Before listing the disk, it clears `user/pkin` (the base's staging directory) so stale pending pack updates don't interfere with an install. |
| `open-field-helper.py` | macOS/Linux Python helper. Performs the same workflow (including clearing `user/pkin`) using only the Python 3 standard library and `libusb` over USB MTP. |
| `door.mjs` | Web MIDI client for the base's pack-management protocol ("door"): lists installed packs, verifies SHA-256 hashes, uploads packs to the staging folder, marks packs for removal, and triggers the on-device confirmation prompt (T1 confirms, T2 cancels). |
| `ble.mjs` | The door's second way in: Bluetooth MIDI over Web Bluetooth, with the packet framing done in the page. Each message goes whole in one Bluetooth packet; after the unit restarts it connects to the same OP-1 again without asking you to pick it. Chrome and Edge on a computer or Android. |
| `packs-live.mjs` | Pack manager UI logic: reconciles installed packs against the catalog (installed, update available, modified, unlisted, pending removal) and turns selections into an update batch (applying `base.pack` last). |
| `room.mjs` | Pack memory budget calculator: estimates memory footprint per pack, simulates loader placement before and after pending changes, and checks file, engine, and effect slot limits. |
| `after.html` | The old wait page for a restart over USB, no longer used (`index.html` now follows the restart itself); kept for a tab loaded before that change, which still goes there. |
| `install.mjs` | Install planner: computes files to write and the exact expected post-copy disk listing from the helper's disk snapshot. |
| `catalog.mjs` | Catalog loader and pack downloader: fetches selected packs from their author repositories and verifies size and SHA-256 ([docs/catalog.md](../docs/catalog.md)). |
| `manual.mjs` | Pack manual reader: turns a pack's Markdown manual (named by its listing entry, hosted in its author's repository) into a tree of cards, key lines, knob legends, lists, notes, pictures and tables that the page draws as plain text. Never treats the file as HTML; pictures must stay inside the pack's repository. |
| `paper.mjs` | The manuals of the packs on the unit as one document to print: which packs, in what order, and each one's part (its manual, or a short entry). `index.html` draws it and hands it to the browser's own print dialog. |
| `ferret.mjs` | USB MIDI bootloader client: queries bootloader version and toggles the developer menu. |
| `patch.mjs`, `ldr.mjs` | Firmware patcher and `.ldr` parser/writer: generates the patched open-field firmware image from stock `os.ldr`. |
| `placement.mjs` | Flash placement calculator: simulates where the bootloader's write will land based on the disk listing and computes the pad file size needed for safe alignment. |
| `loader.json` | Active loader manifest: specifies the two image edits, the loader binary to inject, and the expected output SHA-256. |
| `loader-1.7.3-v2.bin` | Current default loader binary (N2), built from this repository. Packs (including `base.pack`) live separately on device storage. |
| `loader-1.7.3-v1.json`, `loader-1.7.3-v1.bin` | Previous loader binary (N1) and manifest, kept for rollback via `?loader=1.7.3-v1`. Built from the same sources with lower pack limits. |
| `base.pack` | Released base pack installed alongside the patched firmware. Verified byte-for-byte against `packs/built.json`. |
| `base-pack.json` | Metadata (size, SHA-256, version, release) used by the installer to verify `base.pack`. |
| `build-image.mjs` | CLI firmware patcher using the same patching logic as the web page. |
| `write-manifest.mjs` | Generates a versioned loader binary and manifest from a local build and stock `os.ldr` (used when updating the loader). |
| `validate-builder.mjs`, `validate-devmode.mjs`, `validate-install.mjs` | Automated tests for the firmware patcher, bootloader MIDI protocol, and install planner. |
| `validate-door.mjs`, `validate-packs-live.mjs`, `validate-ble.mjs` | Automated tests for the door protocol (against a mock device, over USB and over Bluetooth), pack-manager state logic, and the page's connection to the unit (over Bluetooth against a simulated Bluetooth stack, over USB against simulated MIDI ports). |
| `validate-room.mjs` | Automated tests for the pack memory calculator using synthetic pack files and `base.pack`. |
| `ferret.LICENSE`, `open-xy.LICENSE` | MIT licenses for reused third-party code. |

## Opening the page

Because the page loads ES modules and uses Web MIDI, serve it over HTTP(S) rather than opening it via `file://`:

```bash
python -m http.server 8000 --directory builder
```

On macOS or Linux, use `python3`. Open `http://localhost:8000/` in a supported browser ([the guide](../docs/guide.md#what-you-need)). The helper command generated by the page automatically points to the server's URL.

When served locally, `packs.json` does not exist in `builder/` (GitHub Pages generates it during deployment), so the packs list will be empty. To populate it locally, run:

```bash
python -I tools/catalog_check.py --join builder/packs.json
```

Do not commit the generated `packs.json`.

## What the page shows

Initially, the page displays the header and pack catalog. After clicking **connect**:

- **Stock OP-1 Field (no open-field)**: shows an **install open-field** button that expands the eight-step install flow in place.
- **OP-1 Field running open-field**: shows a device summary (OS version, open-field release, installed packs, last boot status) and enables live pack installation/removal over USB MIDI. Above the pack list, a memory usage bar shows current and projected loader placement along with pack file, engine, and effect counts against device limits.
- **Reinstall / restore**: clicking **reinstall or go back to the original firmware** below the summary opens the same install steps; selecting **my backup of the original firmware** in step 5 restores stock firmware.

The URL keeps `#install` while the install flow is open so reloading returns to it. The page only opens OP-1 MIDI ports during active communication and releases them before step 1 talks to the bootloader.

## How the page and the helper share the work

The web page and helper script coordinate through a single working directory chosen by the user in step 3 (remembered in browser storage for future visits). Because browsers only expose a directory's name—not its full path—the page writes a session marker file (`page.json`) containing a random session ID (regenerated every time step 1 detects a device, preventing stale helpers from attaching) and embeds the ID and folder name in the helper command:

- **Windows**: `$openFieldPage = '<id>'; $openFieldFolder = '<name>'; irm '…' | iex` (or `-Page <id> -FolderName <name>`, or `-Folder <path>` directly)
- **macOS / Linux**: `curl -fsSL '<url>' | python3 -I - --page '<id>' --folder-name='<name>'` (or `--folder <path>` directly)

The helper searches for a directory matching that name and marker inside the current directory, home directory, Desktop, Documents, and Downloads (plus one subdirectory deep). If zero or multiple matches exist, it prompts once (a folder picker on Windows, a path prompt on macOS/Linux). It validates the marker before touching any files, refusing to run if the marker is missing or mismatched.

Workflow:
1. The helper dumps stock `os.ldr` and log files from the OP-1 Field into the working directory, writes a disk listing, and waits.
2. The web page validates the firmware image, builds the patched image, copies its verified `base.pack` into `<working-dir>/packs/` (archiving any differing `base.pack` into `replaced/` by the first 12 hex digits of its SHA-256), computes flash placement with `placement.mjs`, and writes the patched firmware, optional pad file, `base.pack`, and install plan (last). Other `.pack` files already in `packs/` are ignored during install and logged; restoring stock firmware copies no packs.
3. The helper re-scans the disk (aborting if anything changed unexpectedly), executes the plan, verifies the resulting disk listing row-for-row against the plan, and verifies SHA-256 hashes of every written file. The page then re-runs placement validation on the final listing and logs the details at the bottom of the page.

Files the helper touches on the OP-1 Field:
- **Removes**: log files in `logs/`, stale staged files in `user/pkin/`, and old pad files (`open-field-pad.bin`, `open-field-pad-2.bin`, etc.—never touching other filenames). Never deletes directories.
- **Writes**: `os.ldr` in the drive root, the planned pad file (if needed), and `base.pack` in `user/pk/` (creating `user/pk/` if absent).

## The checks

```bash
node builder/validate-devmode.mjs
```

```bash
node builder/validate-builder.mjs --stock <your os.ldr>
```

```bash
node builder/validate-install.mjs
```

```bash
node builder/validate-ble.mjs
```

```bash
node builder/validate-room.mjs
```

- `validate-devmode.mjs`: tests bootloader MIDI handshakes against a mock bootloader (does not touch real MIDI ports).
- `validate-builder.mjs`: patches your stock `os.ldr` and verifies its SHA-256 matches the manifest (without `--stock`, runs only firmware-independent checks).
- `validate-install.mjs`: tests install planning and placement math on synthetic disk layouts.
- `validate-ble.mjs`: tests how the page connects, follows a restart, and notices a unit that goes away or comes back, by running the code in `index.html` against simulated Bluetooth and MIDI ports. A change to that code in `index.html` usually needs a change here.
- `validate-room.mjs`: tests pack memory calculations on synthetic packs and `base.pack`.

You can also test a full helper run without hardware by passing `-Source <dir>` (PowerShell) or `--source <dir>` (Python) to simulate a device disk, then running `node builder/validate-install.mjs --play <working-dir> --bootloader <version> --stock <your os.ldr>` to act as the web page.

## More than one version of the loader

Loader binaries are versioned. For OS 1.7.3, `v2` (N2) is the default served by `loader.json`, while `v1` (N1) remains available via `?loader=1.7.3-v1` for rollback. Published loader versions are immutable—any loader change gets a new version name and manifest. (Base pack updates do not require new loader versions since `base.pack` is just a file on device storage.)

| File in `builder/` | Role | Who receives it |
| --- | --- | --- |
| `loader.json` and its referenced `.bin` | Default loader version | All users opening the page normally |
| `loader-<os>-<ver>.json` and its `.bin` (e.g., `loader-1.7.3-v1.json`) | Alternate or staging loader version | Users explicitly requesting `?loader=1.7.3-v1` |

The page displays the manifest's `status` string (`ran on a unit (...)` or `not run on a unit yet`) next to the active loader version.

`write-manifest.mjs` generates versioned loader binaries and manifests. Pass `--profile profiles/op1f-1.7.3-n2.json` for `v2` builds (defaulting to `v1`'s profile if omitted). See [docs/build.md](../docs/build.md#a-change-to-the-loader) for the full procedure. Promoting a version to `loader.json` is done by the maintainer after hardware verification.

The CLI tools also accept `--loader`:

```bash
node builder/validate-builder.mjs --loader 1.7.3-v1 --stock <your os.ldr>
```

```bash
node builder/build-image.mjs --loader 1.7.3-v1 <your os.ldr> <output file>
```

`--loader` and `?loader=` work regardless of whether the version is currently `loader.json` or a side-by-side manifest.

## On a host's pages

Web MIDI and the File System Access API require HTTPS or `localhost`. `.github/workflows/pages.yml` deploys `builder/` to GitHub Pages after CI checks pass on `main`:

- **Static directory only**: deploys `builder/` along with `packs.json` generated from `catalog/` via `tools/catalog_check.py --join`. The page loads only relative local files, plus listed pack binaries/thumbnails from `raw.githubusercontent.com` (verified by size and SHA-256), plus the pack likes from the like counter named by `LIKES` in `builder/catalog.mjs` (an `https://….workers.dev` address; [likes/README.md](../likes/README.md)): the counts, and a pack's id when a visitor presses its like button. `tools/tests/test_tree.py` (`ThePagesOnAHost`) enforces this restriction.
- **MIME types**: `.mjs` files must be served with a JavaScript MIME type.
- **Helper scripts**: `open-field-helper.ps1` and `open-field-helper.py` are fetched over HTTP(S) from the page's own origin URL.
- **Binary integrity**: `base.pack` and loader `.bin` files must be served unmodified; the page rejects SHA-256 mismatches.
- **GitHub Pages setup**: enable GitHub Pages in repository settings using GitHub Actions as the source.

## What the page cannot do

- **No automated device keystrokes**: flashing always requires pressing keys physically on the OP-1 Field.
- **No direct browser USB file I/O**: file operations on the device drive always go through the helper script on Windows, macOS, and Linux (WebUSB MTP in the browser is not implemented).
- **Bootloader support**: the placement model supports only bootloaders `1000.1.1` and `1000.2.0`. For `1000.2.0`, three constants come from a contributor's reading and the rest is the same as for `1000.1.1`. Step 1 rejects all other bootloader versions.

See [the owner's guide](../docs/guide.md) for the complete user walkthrough.
