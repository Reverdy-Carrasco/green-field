# Pack Format and Loader

A **pack** is a single binary file containing a feature: compiled Blackfin code and, as needed, a **card** describing what it requests from the base, a patch table listing firmware hook sites, and build instructions for SVG graphics. The **loader** is the small resident component injected into the firmware image. On every boot it scans the unit's storage for pack files, validates them, loads and relocates those that fit into memory, resolves cross-pack symbols, applies their patches, and passes their cards to the base.

**The base** (`base.pack`) is itself a pack—the shared runtime that every other pack relies on. Every unit running open-field must have it installed. Its API is documented in [the base](base.md).

This document specifies the `.pack` binary format and walks through the loader's boot sequence and log messages. If you have not built a pack yet, start with [a first pack](first-pack.md).

Everything here applies to OS 1.7.3 and this repository's loader (`module/build_m4_loader.cpp`).

## Where pack files lie

Pack files live in `user/pk` on the unit's internal storage, which USB disk mode exposes at the drive root as `packs`.

The loader scans every file in `user/pk` ending in `.pack` (case-insensitive). Filenames must be 6 to 39 plain ASCII characters including `.pack`, cannot contain `/ \ : * ? " < > |`, and cannot begin with a dot or space. A pack's identity comes from its binary header, not its filename. Loader N2 (the default on the install page) scans up to 128 pack files; loader N1 scans up to 32 ([below](#two-loaders-n1-and-n2)).

No pack—not even `base.pack`—is embedded in the firmware image.

## Two loaders, N1 and N2

Two loader generations exist, and every `.pack` file runs unchanged on both. The web installer supports both: loader v2 (**N2**) has been the default since 2026-11-26, while loader v1 (**N1**) remains available via `?loader=1.7.3-v1` in the URL for rollback.

| | N1 (loader v1) | N2 (loader v2) |
| --- | --- | --- |
| Pack memory pool | 2,031,616 bytes starting at `0x8d2f4234` | 16 MiB starting at `0x85000000` |
| Max pack files scanned | 32 | 128 |
| First loader log line | `M4 at the load point` | `N2 at the load point` |

The boot screen looks identical under both loaders. You can tell them apart from the first loader log line or by connecting to the install page (which notes when a unit is still on N1). Upgrading from N1 to N2 requires flashing a new firmware image from the install page, with the same procedure and risk as the initial install; existing pack files remain untouched. With 128 pack files installed, N2 adds roughly 1.3 seconds to boot time.

Base 40 and later read pool size and file limits dynamically from the loader. Older bases enforce N1's limits even on N2, so the web installer will reject changes that exceed 32 files or N1's memory pool even though the unit could run them.

**How many packs go on in one go.** One change takes at most so many files and so many packs coming off, and the door says both in its `hello`: 32 each up to base 63, 128 each from base 64, as many as N2 runs. The install page never refuses a change for it: one that holds more goes in as many goes as it needs, each right after the restart before it, your OP-1 asking for T1 each time, and the page says how many before the first. When more packs come off than one go takes, the first go takes packs off and nothing else, so it never needs more room than the unit has now; otherwise it takes the base and what fits. After a go that brought base 64 or later the rest goes 128 at a time, else as many as the door said. A page reloaded or closed between two goes sends the rest when it finds your OP-1 again.

**Recovering from more than 32 files on an older base.** If `user/pk` holds more than 32 files while running a base older than 40, the web installer will reject all changes—including updating `base.pack`—because the resulting count still exceeds 32. To recover, enter USB disk mode (whose `packs` folder shows all files under N2), either delete files down to 32 or copy the new `base.pack` manually, then reboot.

**Downgrading from N2 to N1.** Before flashing an N1 firmware image, trim `packs` to at most 32 files fitting within N1's 2,031,616-byte pool, ensuring `base.pack` is included. N1 scans the first 32 directory entries in filesystem order (not alphabetical order), so exceeding 32 files can silently hide `base.pack` or cause random packs to load.

## What is in the file

A `.pack` file consists of three or four contiguous sections. All integer fields are 32-bit little-endian.

**1. Header (96 bytes).**

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 8 | Magic bytes: `OP1FPACK` |
| 8 | 4 | Format version (`3`) |
| 12 | 4 | Header size (`96`) |
| 16 | 4 | Target firmware ID: first 4 bytes of the stock firmware file's SHA-256 |
| 20 | 4 | Link-time base address of the body |
| 24 | 4 | Body size in bytes (multiple of 4) |
| 28 | 4 | Size of code and constant data within the body (contains the patch table and card) |
| 32 | 4 | BSS (zero-initialized data) size following the body |
| 36 | 4 | CRC-32 of the body and lists sections combined |
| 40 | 16 | Pack name: 1 to 15 plain ASCII characters, zero-padded |
| 56 | 8 | Start and end addresses of the patch table, as linked. Packs with no firmware patches set both to the body's base address |
| 64 | 4 | Size of the lists section in bytes |
| 68 | 4 | Size of the trailing pictures section (not loaded into RAM) |
| 72 | 4 | Pack version (monotonically increasing integer) |
| 76 | 4 | Interface version number |
| 80 | 4 | Maximum internal alignment (power of two, up to 32 bytes) |
| 84 | 4 | Flags: bit `1`, omit pack name from boot screen (unused by this loader, which never lists pack names); bit `2`, log a checksum of the pack's memory |
| 88 | 4 | Body offset of a 48-byte buffer where the loader writes this pack's file path, or `0` |
| 92 | 4 | Body offset of the pack's card struct, or `0` if none |

**2. Body.** Compiled code, read-only data, and initialized data linked for the base address recorded in the header.

**3. Lists.** Six count words, followed by five metadata tables and a string pool:

| Table | Entry fields | Purpose |
| --- | --- | --- |
| `works` | name, interface number, `needed` flag (`1` = required) | Pack-level dependencies and compatibility constraints |
| `exports` | name, byte offset from pack base | Functions or data symbols exported to other packs |
| `imports` | name, `needed` flag (`1` = required) | Symbols imported from other packs |
| `places` | body offset, kind, value | Relocation sites in the body patched once the load address is known |
| `marks` | patch-table entry index, `works` table index | Conditional patches applied only when the referenced pack is absent |
| `names` | null-terminated ASCII strings | String pool referenced by the tables above |

Each relocation (`places`) entry has one of four kinds: high-half register load, low-half register load, 32-bit data word, or direct call. Its `value` holds either the link-time address (for internal relocations) or an addend applied to an imported symbol's address.

**4. Pictures** (optional). Concatenated SVG build instructions. The loader does not copy this section into RAM; the pack body contains a picture directory, and the base reads individual recipes from the `.pack` file on demand ([the base](base.md), "Level 1: pictures").

Pack files are generated from JSON recipes by `tools/pack_build.py`, which can also inspect any built `.pack`:

```bash
python -I tools/pack_build.py check --pack out/examples/trampolines.pack
```

## The recipe

A recipe is a JSON file describing how to build a pack. See `examples/wink/recipe.json` for a minimal card-based pack, `examples/trampolines/recipe.json` for a direct-patching pack, and [the recipe of `lfo`](https://github.com/LaP0573/open-field-packs/blob/main/lfo/recipe.json) in open-field-packs for a full-featured example.

| Field | Description |
| --- | --- |
| `name` | Pack identifier (1–15 plain ASCII characters), shown in logs and referenced by other packs |
| `version` | Monotonically increasing integer. If multiple files share a pack name, the highest version wins |
| `interface` | Version bumped whenever exported symbols change semantics |
| `build` | Base name for intermediate build artifacts in `build/` |
| `sources` | Assembly and C++ source files in link order, including generated patch tables, cards, and picture directories |
| `works_with` | List of peer packs: each specifies `name`, expected `interface`, and `needed` (`true` if mandatory) |
| `exports` | Symbols exported publicly to any pack |
| `serves` | Co-built packs whose imported symbols from this pack are exported automatically without manual listing |
| `pictures` | List of `{ "name", "file" }` entries mapping screen SVG names to instruction files |
| `card` | Base API descriptor: level, frame callback, pictures flag, input callback, folders, and `asks` ([the base](base.md), "The card") |
| `release` | Base pack only: short release string (1–8 characters) shown on the boot screen |
| `marks` | Conditional patch entries applied only when another pack is absent: `{ "site", "away" }` |
| `named` | Setting `false` sets header flag `1` (currently a no-op since this loader does not list pack names on the boot screen) |
| `sum` | Setting `true` instructs the loader to log a checksum of the pack's loaded image |
| `path` | Symbol name of a 48-byte buffer populated with the pack's disk path, or `null` (automatically wired for packs with pictures) |

## What a pack is, once it runs

Packs have no startup entry point or `main()` function. **Pack code executes only when reached via a firmware patch or invoked by the base through its card**:

- Patch table entries redirect a call site, jump from a function prologue (with a trampoline), or replace a function pointer in a dispatch table.
- Card callbacks register a per-frame display callback and an input event filter ([the base](base.md)).

A pack may use either mechanism or both. Every example except `trampolines` uses a card with no patch table; `trampolines` uses a patch table with no card.

Pack code is freestanding Blackfin C++ and assembly with no standard library:

- No `malloc`/`new`, `memcpy`/`memset`, or `printf`.
- No integer division/modulo by a runtime variable, and no compiler-emitted software floating-point helpers.
- No global C++ constructors—nothing runs before the first patch or frame callback fires.

Runtime guarantees provided by the loader:

- BSS is zeroed and initialized data matches the built binary before any pack function executes.
- All internal addresses and imported symbols are relocated for the pack's actual load address.
- Patch tables are applied atomically: either every patch for a pack is installed, or the pack is skipped entirely.

## What the loader does at a start

The loader executes once early in boot on the main thread, immediately after storage is mounted and before the tape engine, DSP, and UI initialize. All loader log messages use the tag `op1f_loader`.

**1. Self-check.** The loader verifies its own three firmware patches and runs a self-test DDR code write on one of its own functions. The opening log line identifies the loader (`M4` for N1, `N2` for N2, which logs `N2 at the load point` and `packs are loaded from 0x85000000, room 16777216 bytes`):

```
loader: M4 at the load point: control 0x00000207, packs are loaded from 0x8d2f4234, room 2031616 bytes; 3 of its own 3 changes of stock pass their check, 3 by a checksum
loader: self-test of a code write in DDR: 1 before, 2 after
```

If the self-test write fails, the loader aborts without patching anything and boots stock firmware.

**2. Safe start check.** The loader polls the keyboard controller. If the Help key is held, it skips all packs ([below](#the-safe-start)):

```
loader: keys at the start 00000000 00000000 (answer 0x42, 8 bytes, 2079803 cycles): the help key is not held
```

**3. Directory scan.** The loader lists `user/pk` and reads each `.pack` file header:

```
loader: the folder user/pk listed: 8 pack(s) of the new kind and 0 of the old in 8 file(s); 0 more not looked at, 0 other name(s)
```

`of the old` refers to a legacy pack format no longer built by this repository. N1 still supports it as a fallback when no format-3 packs run; N2 rejects it as an unknown format and counts it as left out on the boot screen.

**4. Placement and relocation.** Valid packs are placed contiguously in the memory pool—16 MiB at `0x85000000` under N2 (or 2,031,616 bytes at `0x8d2f4234` under N1)—sorted by filename. Each pack's body and lists are read directly into their target slot, where their CRC-32 is verified against the header.

Each pack consumes `body_size + max(lists_size, bss_size)` bytes, rounded up to a 4-byte boundary. Trailing picture recipes consume no RAM. Both the base's management endpoint and the web installer (`builder/room.mjs`) use this exact calculation.

Packs are always linked at `0x8d2f4234` (the start of N1's pool) and relocated at load time. Each pack is aligned to the next address that preserves its offset modulo 32 bytes from its link address, and every internal relocation entry is adjusted by the load delta:

```
loader: user/pk/base.pack 'base' version 17 is placed at 0x8d3626b4, 451712 from where it was linked: 2683 places of its own moved
loader: its 107396 bytes read in 3155090 cycles, checksum 6309e0a3 ok in 1440202 cycles
```

The output above is from N1. Under N2, the first pack lands at `0x85000014` (a negative delta of `-137314848` because the N2 pool sits below the link address).

If two files declare the same pack name, the higher `version` is selected and the older file is skipped with a log message ending `stands by and is not read: ... holds this pack, version 2`. Note that a newer version shadows an older one even if the newer version later fails validation.

**5. Validation and dependency resolution.** Before writing to any firmware memory, the loader runs all validation checks ([below](#why-a-pack-is-left-out-and-what-the-log-says)). Because dropping one pack can break dependencies of others, this pass iterates until no more packs are excluded. If no packs survive, the unit boots stock firmware unmodified.

**6. Symbol linking, BSS zeroing, and card handoff.** The loader resolves every imported symbol into the importing pack's relocation sites (unresolved optional imports become `0`), zeros each pack's BSS region, writes active card pointers into the base's card list in filename order, and flushes/invalidates the processor caches so newly loaded code is visible to instruction fetch:

```
loader: 3 card(s) handed to 'base', its list at 0x8d375510; 0 more than the list holds
```

The primary list holds 32 cards (excess cards are counted as overflow). When the base exports `op1f_cards_2`, N2 also populates that 128-slot list and logs a second line for it.

**7. Applying firmware patches.** The loader installs its own patches first, then applies each pack's patch table. Packs are patched after any packs that depend on them (by `works_with` or symbol import), ensuring `base.pack` is patched last. For each entry, the loader re-reads and re-verifies the target checksum, generates any trampoline, writes the patch, and reads it back to confirm:

```
loader: the disk mode's folder 'packs' is the loader's: 1 word, 1 in DDR code written and read back; a pack's folders after it: yes
loader: 'wink' runs: 0 words, 0 in DDR code, 0 in L1 code written and read back, 0 already there, 0 left to another pack
loader: 'wink' is joined: 5 names of other packs in 6 places, 0 optional names nobody offers; its sum as linked 57204c57
loader: 'base' runs: 2 words, 12 in DDR code, 0 in L1 code written and read back, 0 already there, 0 left to another pack
loader: 'base' has 14 of its changes held by a checksum in place of stock's bytes; 5 trampolines made in its zeroed data
loader: done: 8 pack(s) run, 0 left out, control 0x00000207, 49158269 cycles
```

**8. Updating the boot screen version string** ([below](#what-the-start-screen-says)):

```
loader: the start screen's version text is followed by ' - open-field 0.25': 1 in DDR code written and read back, 0 already there
loader: the start screen says '1.7.3 - open-field 0.25'
```

If a patch that passed validation fails to write or read back—or if target memory changed between validation and patching—the loader **halts boot** and logs `loader: STOPPED`, avoiding a partially patched firmware state. This has never occurred on hardware.

## Why a pack is left out, and what the log says

Skipped packs emit an error-level (`E`) log line formatted as `loader: <file> '<pack>' is left out: <reason>` (or `loader: '<pack>' is left out, <reason>` for patch-table errors). Search the log for `: E ` to find them. Skipped packs are counted on the boot screen while all other valid packs still run.

| Log message | Meaning |
| --- | --- |
| `is left out: its header could not be read` | File could not be opened or was shorter than 96 bytes |
| `is left out: a pack of format N, which this loader does not know` | Unsupported pack format version |
| `is left out: its header does not fit this loader` | Invalid header field: wrong firmware ID, inconsistent section sizes, or patch table outside code range (header dump follows on next line) |
| `is left out: it could not be read` | Short file read |
| `is left out: its checksum is not its header's` | CRC-32 mismatch (corrupt or truncated file) |
| `is left out: its card is not in order` | Card offset is misaligned, lacks a valid card header, or extends past the body (details follow on next line) |
| `is left out: its lists are not in order` | Lists section is inconsistent with its own table counts |
| `is left out: no room is left for it` | Pack memory pool is full |
| `is left out: it needs the pack X` | Required `works_with` dependency `X` is not running (**`it needs the pack base`**: install `base.pack`) |
| `is left out: it was made for another interface of the pack X` | Running pack `X` has a different `interface` number than required |
| `is left out: it offers a name the loader keeps to itself, X` | Exported symbol starts with the reserved prefix `op1f_loader_` |
| `is left out: an earlier pack offers the same name X` | Symbol collision; the earlier pack by filename keeps the export (note: a file sorting before `base.pack` that re-exports a base symbol will exclude `base.pack`) |
| `is left out: nobody offers the name it needs, X` | Unresolved required import. For a level mark like `op1f_level_3`, `base.pack` is missing or too old; for `op1f_loader_2`, the pack requires loader N2 |
| `is left out: a direct call does not reach the name X` | Direct call relocation out of range (should not happen within the pool) |
| `is left out, a kind this loader does not know` | Patch table entry uses a patch kind unsupported by this loader |
| `is left out, a site outside stock's memory or off its alignment` | Patch target address is outside valid firmware memory or misaligned |
| `is left out, a target outside the code it came with` | Patch handler address lies outside the pack's code section |
| `is left out, not the stock bytes at the site` | **CRC-32 mismatch at the patch site.** Unit is running a different firmware version, or the address/checksum in the profile is wrong |
| `is left out, two entries on the same bytes` | Two patch entries within the same pack overlap |
| `is left out, a trampoline's room outside the zeroed data, or shared` | Trampoline buffer is outside BSS, odd-aligned, or reused by two entries |
| `is left out, a load entry on a site that holds no load of a register` | `load` patch applied to an instruction that is not a register address load |
| `is left out: one of its changes of stock, at A, meets one of X` | Patch site conflicts with the loader or an earlier pack; the earlier owner keeps it |

Patch-table error lines also include the entry index, address, actual checksum, and expected checksum.

Even if the loader loads a pack, the base may still reject its card if malformed or exceeding limits. That is not reflected on the boot screen; check the log for `cards: the card of the pack at ... is not used: ...` ([the base](base.md)).

## The table of changes

A patch table specifies every firmware address a pack hooks and the handler function installed there. Tables are generated as assembly sources from a pack's profile by `tools/table_build.py` ([a first pack](first-pack.md), "A pack that changes the firmware"). Each entry is five 32-bit words:

| Word | Description |
| --- | --- |
| `kind` | `0x10`, plus the patch form code (below), plus the trampoline copy length in the upper 16 bits |
| `place` | Target address in firmware memory |
| `target` | Handler function address in the pack (populated by the linker) |
| `sum` | Expected CRC-32 of the stock firmware bytes replaced by the patch (or copied into the trampoline, if longer) |
| `room` | Address of the pack's BSS trampoline buffer, or `0` |

**Patch forms** (as written in profile JSON):

| Form | Kind code | Loader action |
| --- | --- | --- |
| `word` | 0 | Overwrites a 4-byte data word (such as a function-table slot) with the handler address |
| `call` | 1 (L1 code), 2 (DDR) | Replaces 8 bytes of code with a call to the handler |
| `jump` | 3 (L1 code), 4 (DDR) | Replaces 8 bytes of code with a jump to the handler |
| `load` | 5 | Rewrites an 8-byte register-address load instruction to load the handler address instead |

*L1 code* (`0x11a00000`–`0x11a0c000`) is fast on-chip SRAM used by audio DSP code. *DDR* (`0x80000000`–`0x90000000`) is main memory. The table distinguishes them because writing to L1 instruction SRAM requires a different procedure than writing to DDR.

**Checksum protection.** Before patching any address, the loader hashes the live stock bytes at that address and compares the CRC-32 against `sum`. If they differ, the pack is skipped. Thus OS 1.7.3 packs will not corrupt another firmware version, and typos in addresses are caught safely. Neither profiles, tables, nor `.pack` files contain stock firmware bytes—compute checksums from your own `os.ldr` with `tools/place_sum.py` ([methods](methods.md)).

**Trampolines.** When hooking a function entry with `jump`, the 8-byte jump overwrites the function's opening instructions. To let the handler chain back to the original function without embedding stock instructions in the pack, the loader copies those displaced instructions from live firmware memory into a BSS trampoline buffer (`room`) and appends an 8-byte jump back to the instruction immediately following them. Your handler runs its logic and jumps to `room` to execute the original function.

- Because Blackfin instructions are 2, 4, or 8 bytes long, the instructions covered by an 8-byte patch end at offset 8, 10, 12, or 14. The trampoline copies that exact span, so the BSS buffer must be `copied_bytes + 8` bytes long.
- PC-relative instructions (short branches, relative calls, hardware loop setups) break if moved to another address and cannot be placed in a trampoline.
- Only `call` and `jump` entries support trampolines.

**Conditional patches (`marks` in the recipe).** When two packs need to hook the same firmware site, the secondary pack can mark its patch entry with `"away": "<other pack>"` so the loader applies it only when the primary pack is not running. For example, `sidechain` uses `marks` on four sites it shares with `8 tracks`.

## Names: how packs find each other

Packs are compiled independently and dynamically linked by symbol name at boot:

- **Exports:** functions or data declared with an explicit `asm("...")` symbol name and listed in the recipe's `exports`.
- **Imports:** referenced external symbols. Normal declarations are **required** (missing symbols exclude the pack); `__attribute__((weak))` declarations are **optional** (unresolved symbols link to `0`, and code must check for non-zero before use):

```cpp
extern "C" void __attribute__((weak)) op1f_duck_frame() asm("op1f_duck_frame");

if (&op1f_duck_frame != 0) op1f_duck_frame();     // the pack that offers it may be away
```

The build tool extracts export and import tables directly from compiled object files. It rejects direct calls to weak symbols—always guard optional calls with a null check.

A required import can also serve purely as a **capability mark**—a sentinel symbol that is never called or dereferenced:

- The base exports `op1f_level_1` through `op1f_level_10`. Generated card sources automatically import the mark for their declared level ([the base](base.md), "The levels, and their marks").
- The base also exports marks for its parts after level 10: `op1f_hold_1`, `op1f_layer_1`, `op1f_parts_1`, `op1f_sample_1`, `op1f_memory_2`, `op1f_drum_engine_1` (base 43), `op1f_hosted_1` (base 44), `op1f_hosted_2` (base 57, for `op1f_rack_page_show`), `op1f_wave_1` (base 47), `op1f_note_at_1` (base 51), `op1f_sounds_1` (base 55), `op1f_tape_view_1` (base 55), `op1f_tape_view_2` (base 61, the tape view's second form), `op1f_tape_gain_1` (base 56), `op1f_sounds_2` (base 58), `op1f_extra_1` (base 59), `op1f_effect_hide_1` (base 60), `op1f_late_1` (base 61), `op1f_tape_capture_1` (base 71), `op1f_tape_write_1` (base 72), `op1f_under_1` (base 73), `op1f_drum_rides_1` (base 78), `op1f_tapes_1` and `op1f_sub_folders_1` (base 79), `op1f_key_pass_1` (base 80), `op1f_seqhost_1` (base 84, [hosting other packs' sequencers](level-5.md#hosting-other-packs-sequencers)), `op1f_tape_asks_1` (base 84, [tapes asked for by a pack](base.md#base-84-tapes-asked-for-by-a-pack)), `op1f_tape_control_1` (base 87, [the tape's controls](base.md#base-87-the-tapes-controls-for-a-pack)), each imported by a pack that uses that part ([the base](base.md), "After level 10"). A card that uses a part imports its mark, so a base older than that part skips the pack; `op1f_tape_view_1`, `op1f_tape_view_2`, `op1f_tape_gain_1`, `op1f_extra_1`, `op1f_effect_hide_1`, `op1f_late_1`, `op1f_tape_capture_1`, `op1f_tape_write_1`, `op1f_under_1`, `op1f_drum_rides_1`, `op1f_tapes_1`, `op1f_sub_folders_1`, `op1f_key_pass_1`, `op1f_seqhost_1` and `op1f_tape_control_1` are meant as weak imports instead, so a pack that uses the tape view still runs on an older base with its own stock numbers, a pack that uses the tape gain still runs there unheard, a pack that plays extra sounds still runs there without them, a pack that uses the effects hidden still runs there with every effect shown, a pack that joins a late paint call still runs there and paints from its frame function, a pack that captures the tape still runs there with nothing captured, a pack that writes into a tape track still runs there with nothing written, a pack that joins the under paint call still runs there and paints from its frame function, and a pack that asks for its drum engine's rides still runs there with `op1f_riding` answering 0 for its drum engine, a pack that asks for the tapes' places still runs there without them, a pack that keeps files in sub folders still runs there, where a name with a sub folder answers `OP1F_BAD_NAME`, a pack that hands a key's press on later still runs there, letting the press go at the down, a pack that hosts other packs' sequencers still runs there and plays no guest, and a pack that works the tape's controls still runs there and leaves the tape to its owner.
- The loader exports `op1f_loader_1` ("supports card handoff"), which `base.pack` imports. Packs requiring features from a newer loader import its mark so older loaders skip them cleanly.
- Loader N2 also exports `op1f_loader_2`, pointing to a 6-word (24-byte) info struct: struct size in bytes (`24`), loader generation (`2`), pack pool base address, pack pool size in bytes, maximum pack files scanned (`128`), and secondary card-list capacity (`128`). Always inspect the size field first and only read fields within it; future loaders may append fields without changing existing ones. Under N1, `op1f_loader_2` resolves to `0`, allowing weak-import detection of N1 vs N2.

## What the start screen says

The loader appends a status suffix to the stock OS version text on the boot screen:

| Boot screen text | Meaning |
| --- | --- |
| `1.7.3 - open-field 0.33` | Packs loaded with no errors (`0.33` stands for the base's release string) |
| `1.7.3 - open-field 0.33 (1 left out)` | One pack file was skipped (check the log for the reason) |
| `1.7.3 - open-field 0.33 (1 needs foo)` | One pack was skipped because required pack `foo` is absent from `user/pk` |
| `1.7.3 - open-field` | Packs loaded, but none exported a release string (`base.pack` is not running) |
| `1.7.3 stock (no pack)` | No `.pack` files found; running stock firmware |
| `1.7.3 stock (4 need base)` | Four packs are present, none running because `base.pack` is missing |
| `1.7.3 stock (2 left out)` | Pack files are present, but all were skipped |
| `1.7.3 stock (help key)` | Safe start triggered via the Help key |
| `1.7.3` | Loader did not run or failed to patch the version text |

Individual running pack names are listed in the log rather than on screen. If the status line would exceed available display width, skipped packs are collapsed into a single count, and if still too wide the release string is omitted.

A missing dependency is named (`needs foo`) only when no file in `user/pk` provides `foo`. If a file for `foo` is present but failed to load, it is counted as `left out` and explained in the log.

## The safe start

Hold the **Help** key while powering on the unit until the first screen appears. The loader skips all packs for that boot and starts stock firmware, while keeping the `packs` folder accessible in USB disk mode so you can remove a faulty pack. The log records:

```
loader: keys at the start 00000000 00000001 (answer 0x42, 8 bytes, 1842053 cycles): the help key is held, no pack is read
loader: no pack runs: the unit starts as stock firmware
```

Safe start recovers from any pack that passes validation but hangs or crashes at runtime (such as a wedged frame callback). It does not recover from a broken loader; for that, follow the restore instructions in [the guide](guide.md).

## Reading the placed code

Because packs are relocated at runtime, addresses reported in crash logs (`RETX`) do not match link-time addresses. `tools/pack_build.py placed` relinks a set of packs at the exact addresses the loader assigns when they reside together in `user/pk` and writes disassembly listings into `build/`. Run it after building, since it reuses object files from `build/`.

Disassembling `trampolines` standalone:

```bash
python -I tools/pack_build.py placed --recipe examples/trampolines/recipe.json --profile examples/trampolines/profile.json --folder out/examples --name example
```

Disassembling `wink` loaded after `base.pack` (build both into one folder first):

```bash
python -I tools/pack_build.py build3 --recipe packs/base.json --recipe examples/wink/recipe.json --profile profiles/op1f-1.7.3.json --out-dir out/set
```

```bash
python -I tools/pack_build.py placed --recipe packs/base.json --recipe examples/wink/recipe.json --profile profiles/op1f-1.7.3.json --folder out/set --name example
```

The command prints each pack's runtime load address and expected `its sum as linked` checksum. If that checksum matches the unit's log, the disassembly matches the bytes in RAM identically. Include every `.pack` file present on the unit so all load addresses match.

## Limits

| Resource | Limit |
| --- | --- |
| Pack memory pool | 16 MiB under N2; 2,031,616 bytes under N1 (code + data + BSS combined). The loader accepts any pack that fits; this repository's build tools currently link within a 2,031,616-byte window. Under N1, `base.pack` takes 526,512 bytes and `base` plus the four open-field-packs features take 1,296,388 bytes, leaving 735,228 bytes. Put large delay lines, loop buffers, or lookup tables in [working memory](level-6.md#working-memory) instead (up to 16 MiB across all packs) |
| Pack files scanned | 128 under N2; 32 under N1 |
| Pack name length | 15 characters |
| Pack filename length | 39 characters (including `.pack`) |
| Patch table entries per pack | 4,096 |
| Conditional (`marks`) patches per pack | 64 |
| Max internal alignment | 32 bytes |
| Picture name length | 23 characters |
| Picture size | 1 MiB |
| Active cards served by base | 128 under N2 with base 42+; 32 under N1 or older bases. Excess card packs still load and run, but their cards are not served (first packs alphabetically win) |
| Folders per card / total | 8 per card; 64 total |
| Dynamic texts on pages | 64 total |

## What a change to the loader means

Regular packs—including `base.pack`—are standalone files updated simply by copying onto the unit and rebooting ([the base](base.md), "A change to the base").

The loader, however, is embedded inside the firmware image. Changing it requires building a new loader binary under a new version identifier, generating its manifest, and reinstalling firmware on each unit. You can build and test a loader locally using your own stock `os.ldr` ([building](build.md), "A change to the loader"). New loader versions sit alongside the current default in the web builder until tested on hardware and promoted by the maintainer.
