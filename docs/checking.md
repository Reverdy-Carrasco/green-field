# Pre-commit firmware check

No stock firmware material may ever enter this repository: no code bytes, no copied artwork, and no bulk string dumps. Rather than relying on manual review alone, `tools/publish_check.py` scans files automatically, and a Git pre-commit hook blocks any commit unless it exits `0`.

## What the tool does

```bash
python -I tools/publish_check.py --strict --stock <dumped OS 1.7.3 os.ldr records> --stock <dumped bootloader.ldr records> --display <stock display folder> --profile profiles/op1f-1.7.3.json <files or folders>
```

Exit codes:
- **`0`**: clean (no findings).
- **`1`**: firmware material detected.
- **`2`**: check could not complete (configuration or I/O error).

Each finding reports the triggered rule, file path, line/byte offset, and matching firmware location.

| Rule | Detects |
| --- | --- |
| `name` | Forbidden filenames regardless of contents: firmware images, update packages, storage dumps, or device logs. |
| `table` | Raw firmware bytes embedded in a patch table. |
| `site` | Firmware bytes from any patched site listed in the profile, anywhere in the file. |
| `bytes` | 16 or more consecutive bytes matching stock firmware. |
| `text` | Bulk firmware strings: consecutive strings matching firmware memory layout, or a single file quoting ≥64 distinct firmware strings or ≥4,096 bytes of firmware strings. Individual quotes are allowed (see [Quoting what the device shows](#quoting-what-the-device-shows)). |
| `picture` | Copied shapes, glyphs, or long byte runs from stock display artwork. Simple shapes and a drawing program's boilerplate are allowed (see [What matches by chance](#what-matches-by-chance)). |
| `hex` | Stock firmware bytes written out as hexadecimal text. |
| `listing` | Disassembly listing lines of firmware code. |
| `quote` | Two or more firmware instructions quoted beside a firmware address. |
| `log` | Files consisting primarily of device log output. |

With `--strict`, any file type the tool cannot inspect (such as raster images like photos or screenshots) is flagged so a human reviews it explicitly.

## Reference files and local setup

The full check compares repository files against your **local** stock files: dumped records of `os.ldr` and `bootloader.ldr`, plus your unit's stock `content/display/` artwork folder. None of those files are ever committed, so the full check runs locally before commits—never in public CI.

Unpack your firmware records once into a directory **outside** the repository:

```bash
python -I tools/ldr_dump_records.py <your os.ldr> --out <dir outside repo>
```

Configure Git in your local clone to enable the hook and point it at your stock files (these settings stay local and are not pushed):

```bash
git config core.hooksPath hooks
```

```bash
git config --add openfield.stock <dir of dumped OS 1.7.3 os.ldr records>
```

```bash
git config --add openfield.stock <dir of dumped bootloader.ldr records>
```

```bash
git config openfield.display <copy of your unit's content/display folder>
```

## The hook

`hooks/pre-commit` invokes `tools/commit_check.py`, which runs `publish_check.py --strict` over the entire staged tree. It loads patch sites from `profiles/op1f-1.7.3.json` (via `build.json`) and from every direct-patching example (`examples/<name>/profile.json`) so none of those sites' bytes can slip in. If the `openfield.*` git config keys are missing, the hook refuses every commit rather than silently skipping checks. Every run is logged to `.git/open-field-check.log`.

Review changes to the checker itself carefully, since they directly affect enforcement.

## Running without firmware (CI and contributors)

Without local firmware files, you can run the format-only checks:

```bash
python -I tools/publish_check.py --forms-only <files or folders>
```

This checks forbidden filenames, device logs, disassembly listings, and quoted instructions beside addresses. **Passing `--forms-only` does not replace the full check**: it cannot detect raw firmware bytes, bulk strings, or artwork, and it does not inspect binary files (with `--strict`, any binary triggers an error). Treat it as a secondary safeguard.

### CI checks on every change

On every pull request and push to `main`, GitHub Actions runs `.github/workflows/checks.yml` on `windows-latest` (without any firmware files):

- Full build (`python -I tools/build_all.py`) verified against `packs/built.json`, using the cached open-xy toolchain ([docs/build.md](build.md)).
- Unit tests (`python -I -m unittest discover -s tools/tests`).
- Installer checks (`node builder/validate-builder.mjs` without `--stock`, `node builder/validate-devmode.mjs`, `node builder/validate-install.mjs`, and `node builder/validate-ble.mjs`).
- Format-only leakage check (`--forms-only`) across the entire tree.

`.github/workflows/helper.yml` runs two lighter jobs without the compiler: Linux runs the unit tests (including macOS/Linux helper tests skipped on Windows) plus `validate-devmode.mjs`, `validate-install.mjs`, and `validate-ble.mjs`; macOS runs the helper tests. GitHub Pages deployment depends only on `checks`, so helper job failures do not block site publishing.

PRs modifying the pack catalog also run `.github/workflows/listing.yml` (`tools/catalog_check.py`) against the previous catalog state and any changed pack files ([docs/catalog.md](catalog.md)).

**A green CI run is not a complete verification.** CI cannot check for stock firmware bytes or assets, and passing CI does not verify hardware behavior. The maintainer runs the full local firmware check and tests on hardware before merging.

## Quoting what the device shows

Docs and comments may quote UI labels, menu items, boot screen text, and device log lines—visible device output is useful and allowed. The checker identifies these quotes, counts them, and reports them as `quoted` without failing.

Bulk string dumps are rejected: any file quoting ≥64 distinct firmware strings or ≥4,096 bytes of firmware strings, or listing strings laid out as in firmware memory, fails the `text` rule. (The largest historical working note quoted 32 phrases, whereas raw string dumps contain hundreds.)

`--allow <file>` accepts a newline-delimited allowlist of manually reviewed strings (the hook passes `publish-allow.txt` at the repo root if present, though none is currently needed). There is no allowlist mechanism for raw firmware bytes.

## What matches by chance

Some things in your files will match the firmware without being copied from it. The check lets these through and counts them in its report, so you can still see them:

- **Plain shapes** (`plain`). Anyone drawing on the 480×220 screen ends up with some of the same numbers as a stock picture. The usual one is the background: many stock pictures put a 480 by 220 rectangle behind everything, so `<rect width="480" height="220"/>` used to fail. A match is plain when it has fewer than eight numbers and each one is a whole or half pixel: a rectangle, a line across the screen, a small dot.
- **The format's and the drawing program's words** (`words`). `<?xml version="1.0" encoding="utf-8"?>`, Adobe Illustrator's "Generator" comment, `<g display="inline">`, closing tags, and any tag with no numbers and no name in it. The canvas size a drawing program writes in its first `<svg>` tag (`width="480px" height="220px" viewBox="0 0 480 220"`) is not counted as a shape either.
- **A name on its own** (`names`). A tag with an `id` and no numbers.
- **Tables a public formula makes** (`formula`). A CRC lookup table is the same in every program that uses that CRC, so carrying one is fine, whatever its width (CRC-8 to CRC-64). When a table sits next to other bytes, such as padding or a second table, what is around it is judged on its own.
- **Common compiler output** (`habits`). Some of the places the loader patches begin with ordinary instructions that a compiler writes all over a program, like the start of a function. Your compiled code can begin the same way by chance. Inside a patch table they still fail.

What still fails:

- a number with a finer fraction (`x="0.444"` is what a drawing program's export looks like, and it does not come up by chance);
- a shape with eight numbers or more, such as a path;
- eight or more different plain shapes or names in one file that all come from the same stock picture, however they are spaced or split over several pictures: at that point it is a copy, not chance (the same shape repeated, such as one divider line on every page, counts once);
- a long attribute value from a stock picture (256 bytes or more, such as an embedded image or a long style), whatever numbers it has;
- 16 or more bytes in a row of the firmware's own code or data that are none of the above.

## Limitations

A `0` exit code means no automated rule fired—not an absolute guarantee. Automated checks cannot detect:

- Reimplemented firmware logic written in another language or with different register allocation.
- An assembly instruction quoted without an address, or a single instruction beside an address (permitted for descriptions).
- Custom UI layouts visually resembling stock screens.
- Prose descriptions of firmware behavior.
- Material from a firmware version other than the reference dump provided.

These remain the responsibility of human review.
