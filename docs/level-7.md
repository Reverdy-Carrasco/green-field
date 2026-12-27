# Level 7: Per-Tape and Per-Sound Persistence, and Persistent Pages

Up through level 6, a pack stores its settings in its own folder, shared globally across every tape and sound. Level 7 lets a pack store data **inside the OP-1 Field's own sound and tape files**. Switching tapes automatically loads that tape's values, saving a synth preset bundles your values into the preset, and duplicating a tape copies them along with the audio.

Each stored value is a top-level JSON member inside the firmware's file under a key chosen by your pack, read and written as JSON text. The base never modifies or removes stock fields, so files containing pack values remain valid stock files that load cleanly on units without your pack or without open-field.

Level 7 also introduces `OP1F_PAGE_STAYS`, a flag that keeps a page attached to its mode across mode switches (below). Any pack at any level can use it.

From base 55, a pack can also keep a synth or drum slot's whole sound in a file of its own folder and put it back on a slot later ([sound files](#sound-files-base-55)).

The API definitions live in `module/build_r6e_card.h`. Where this document and the header disagree, the header is authoritative.

## The example: `dub`

[`dub`](../examples/dub/README.md) is the tempo-synced echo introduced in [level 6](level-6.md). It stores its three parameters (delay time, feedback, and wet level) in each tape file under the `dub_echo` key:

```json
"dub_echo": {"back":3,"level":0,"time":6,"version":1}
```

How this behaves in use:

- **Loading a tape** switches `dub` to that tape's saved parameters. Adjusting a knob updates the pending value, which is written out the next time the firmware saves the tape. Switching to another tape and back restores your settings.
- **Creating a new tape** initializes `dub` to its default dry settings, matching how the unit resets stock tape parameters.
- **Copying a tape** duplicates the `dub_echo` member along with the tape file, preserving the echo settings.
- **Opening an older tape** that lacks `dub_echo` loads `dub`'s fallback values from `dub.bin` and persists them into the tape going forward.

The inner `version` field belongs to `dub`'s own schema so future updates can migrate older data cleanly. Include a similar version field in your own stored objects.

## The ask

A card that stores values in firmware files specifies level 7 and includes one `keeps` ask. Here is `dub`'s:

```json
{ "kind": "keeps", "name": "dub", "changed": "dub_changed",
  "keys": [ { "name": "dub_echo", "files": [ "tape" ] } ] }
```

| Field | Description |
| --- | --- |
| `name` | Identifier used for the ask in log messages |
| `changed` | Callback notified when stored values load, change, or save (below), or `null` |
| `keys` | Up to 8 top-level keys, each specifying its `name` and which `files` store it: any combination of `"synth"`, `"drum"`, `"tape"`, and (from level 8) `"master"` |

Each card may have one `keeps` ask. Its generated source references `op1f_level_7`.

**Key names** must be 1 to 31 characters from `a`–`z`, `0`–`9`, and `_`. Keys already used by stock firmware files are never overwritten and are rejected by the pack tool. Prefix keys with your pack's name (like `dub_echo`) to avoid collisions. The four open-field packs use `op1f`, `op1f_mixer_ext`, `op1f_track`, and `op1f_duck`, and the base reserves `op1f_effect` and `op1f_engine` ([level 8](level-8.md) and [level 9](level-9.md))—the pack tool rejects those reserved names as well. If two packs claim the same key name, the pack whose filename sorts earlier wins and the later pack's key is ignored with a log message.

**Storage scopes** (`where` parameter in helpers and `changed`):

| Recipe file name | Header constant | Storage location |
| --- | --- | --- |
| `"synth"` | `OP1F_KEEP_SYNTH` | Synth presets and each of the 8 synth slots |
| `"drum"` | `OP1F_KEEP_DRUM` | Drum presets and each of the 8 drum slots |
| `"tape"` | `OP1F_KEEP_TAPE` | The active tape's metadata file |
| `"master"` | `OP1F_KEEP_MASTER` | Master effect storage managed by the base (the firmware has no user-writable master file); requires a level 8+ card ([level 8](level-8.md)) |

`which` selects the slot index (`0` to `7`) for synth and drum, and is `0` for tape and master. From base 79, `op1f_tape_place` tells a pack which places of the unit's tape list hold a tape, which one is loaded, and the pack's own value kept with the tape in each ([base 79](base.md#base-79-the-tapes-on-the-unit-and-sub-folders)).

## What a value can be

Supported JSON types are 32-bit signed integers (`-2147483648` to `2147483647`), `true`, `false`, `null`, strings (containing no NUL bytes), and arrays or objects of these nested up to four levels deep. Object keys must be unique within an object.

- **Integers only—no floats.** Numbers with decimal points or exponents are rejected: `op1f_value_set` returns `OP1F_BAD_VALUE`, and any member containing one in a file is skipped on load. Represent fractional quantities as scaled integers or strings.
- Object keys are serialized in alphabetical order after round-tripping through a file. Do not depend on key insertion order.
- A single value's JSON text cannot exceed 2,048 bytes. All pack values stored on a single slot or tape share a 4 KiB budget in the base (roughly equal to their JSON text size); exceeding it causes `op1f_value_set` to return `OP1F_TOO_LARGE`.

## Being told: `changed`

```cpp
extern "C" void dub_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (unsigned)OP1F_KEEP_TAPE || which != 0 || how > 31u) return;
    told |= 1u << how;
    if (how == (unsigned)OP1F_KEPT_LOADED || how == (unsigned)OP1F_KEPT_MADE) last_load = how;   // of two loads in one frame, the later counts
}
```

The base invokes `changed` on the display thread before frame functions run, outside your frame function. Like level 5's `shown`, **record the notification in simple flags and do nothing else there**; read the updated values in your frame function. `how` is one of:

| `how` | Event |
| --- | --- |
| `OP1F_KEPT_LOADED` | A preset was loaded into the slot, or the unit switched to an existing tape |
| `OP1F_KEPT_MADE` | (Tape only) A newly created tape (tape list T3, containing no pack values) or a copied tape (shift + T3, carrying the source tape's values) was loaded |
| `OP1F_KEPT_ENGINE` | The slot's engine changed; stored values remain attached to the slot |
| `OP1F_KEPT_SAVED` | Values were written out to a saved preset or to the tape file |
| `OP1F_KEPT_START` | Boot initialization: the slot's previously persisted values are ready (or none existed) |
| `OP1F_KEPT_DROPPED` | Boot initialization: stored values for the slot no longer matched the sound currently in that slot and were discarded |

**Preset browsing triggers frequent loads.** The firmware previews presets as the user scrolls through the sound list, so `changed` can deliver `OP1F_KEPT_LOADED` for the same slot on consecutive frames. Read your values each time and keep load handling lightweight.

**`OP1F_KEPT_MADE` replaces `OP1F_KEPT_LOADED`** for newly created or copied tapes. Read any stored values first, then reset tape-scoped pack state to match stock behavior for a new or copied tape (for example, the firmware resets tracks 1–4 levels and pans, and `8 tracks` does the same for tracks 5–8). Switching to an existing tape (`OP1F_KEPT_LOADED`) preserves its saved state.

## Reading and setting

| Helper | Behavior |
| --- | --- |
| `op1f_value_get(card, where, which, key, out, room)` | Writes the value's NUL-terminated JSON text into `out` (up to `room` bytes) and returns its length in bytes |
| `op1f_value_set(card, where, which, key, text)` | Parses and stores `text` as the value, or clears the pending value when `text` is `0`. Returns `0` on success |

Both helpers may only be called from your frame function. Error returns:

| Return code | `op1f_value_get` | `op1f_value_set` |
| --- | --- | --- |
| `OP1F_NO_FILE` | No value stored for that key | — |
| `OP1F_TOO_LARGE` | `room` is too small (nothing written) | JSON exceeds 2,048 bytes, or slot/tape 4 KiB budget would be exceeded |
| `OP1F_BAD_VALUE` | — | Invalid JSON or unsupported value type |
| `OP1F_BAD_NAME` | Key is not listed in your ask for that `where` scope | Same |
| `OP1F_NOT_NOW` | Called outside your frame function | Called outside your frame function, **a tape just loaded before `changed` notified your pack**, or another thread modified the slot concurrently |

### When the base says not now

During a tape switch, there is a brief window where the new tape has loaded but `changed` has not yet notified your pack. During that window, `op1f_value_set` returns `OP1F_NOT_NOW` for the tape so stale values from the previous tape cannot overwrite the newly loaded tape.

**Retry silently on the next frame.** On the following frame, `changed` delivers the load notification first, your frame function reads the new tape's values, and subsequent writes succeed. `OP1F_NOT_NOW` is normal on every tape switch—do not log it as an error or fall back to local storage. `dub` handles it like this:

```cpp
static void tape_keep() {
    if (!keeps.tape || keeps.load_waits) return;              // nothing set over a tape whose load is still to be taken
    if (keeps.held && keeps.held_time == state.time && keeps.held_back == state.back && keeps.held_level == state.level) return;
    text_kept(state.time, state.back, state.level);
    int answer = op1f_value_set(&op1f_card_dub, OP1F_KEEP_TAPE, 0, KEPT, keeps.text);
    if (answer == OP1F_NOT_NOW) return;                   // not now: set at the next frame, nothing said
    if (answer != 0) {
        keeps_off(answer);
        state.changed = 1;                                // dub.bin keeps them now: written at the page's close
        return;
    }
    ...
}
```

Reads follow the same pattern—if `op1f_value_get` returns `OP1F_NOT_NOW`, keep the pending load flag set and retry on the next frame:

```cpp
static void tape_loaded(int made) {
    int got = op1f_value_get(&op1f_card_dub, OP1F_KEEP_TAPE, 0, KEPT, keeps.text, sizeof keeps.text);
    if (got == OP1F_NOT_NOW) return;                      // not now: asked again at the next frame, nothing said
    ...
}
```

Any other error code indicates a real failure; `dub` then falls back to `dub.bin` and logs the switch once.

## When values reach the files

**Packs cannot force the firmware to save.** Your values are written whenever the firmware saves the enclosing file—into a preset when the user saves a patch, and into the tape file when the unit flushes tape metadata. Until then, the base holds your values in memory and emits `OP1F_KEPT_SAVED` once they are written.

For synth and drum slots, the base also caches each slot's values across reboots in `user/pf/.sounds`. At boot, you receive `OP1F_KEPT_START` for each slot with cached values. If the user loaded a different sound into a slot while your pack or the base was absent, the cached values no longer match that sound; the base discards them and sends `OP1F_KEPT_DROPPED`.

**Clearing a value** (`op1f_value_set` with `text == 0`) stops the base from writing that member in future saves, but the base only adds or updates members and never strips existing keys from a file. To explicitly clear a value already present in a tape file, set it to `null`.

## Sound files (base 55)

Two calls let a pack keep the whole sound of a synth or drum slot in a file of its own folder and put it back on a slot later: its engine and settings, its effect and LFO, the values packs keep on the slot, and, for a sampler or drum kit, its recording. The loading is done by the unit's own sound list, so a sound comes back as it does when the user picks it from the list.

```cpp
extern "C" int op1f_sound_save(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot, unsigned flags);
extern "C" int op1f_sound_load(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot);
```

| Argument | Meaning |
| --- | --- |
| `folder` | One of your card's [folders](base.md#folders-none-one-or-several), as for `op1f_write` |
| `name` | The sound's name: 1 to 34 printable ASCII characters, no `/`, not starting with `.`. The base adds `.json` and `.raw` |
| `kind` | `OP1F_KEEP_SYNTH` or `OP1F_KEEP_DRUM` |
| `slot` | `0` to `7` |
| `flags` | Save only: `0`, or `OP1F_SOUND_KEEP_RECORDING` (below) |

A pack that calls either one imports it as a required symbol, so a base older than 55 skips the pack and logs `nobody offers the name it needs`. The base also exports the capability mark `op1f_sounds_1` (a constant `1`). Neither call needs a `keeps` ask, but a pack hears that a load has landed only through one (below).

### The files

A save writes two files into the folder:

- `<name>.json`: the slot's sound in the form the unit gives a sound it saves, with the values packs keep on that slot as members, as a preset the user saves carries them.
- `<name>.raw`: the slot's recording. It is written for a sampler (synth) or a drum kit (drum) sound only. For a sound of any other engine, no `<name>.raw` is written, even when the slot still holds a recording from an earlier sampler or kit, and a `<name>.raw` left by an earlier save under the same name is removed.

Each file is written to a temporary file under `tmp/` and renamed over yours, as `op1f_write` does, so neither is ever half-written. Both are ordinary files of your folder: `op1f_list` lists them, `op1f_remove` deletes them, and disk mode shows them if the folder is shown. They do not appear in the unit's sound list. A load reads `<name>.json` and, for a sampler or drum sound, `<name>.raw` beside it; a sound file the unit wrote itself loads the same way once it sits in your folder with its recording beside it under the same name.

### Saving

`op1f_sound_save` writes the files inside the call, and may only be called from your frame function. It answers:

| Answer | Meaning |
| --- | --- |
| `1` | Written |
| `0` | Not now, nothing written: disk mode is open; the unit's sound list is loading a sound (yours or the user's, on any slot), or was in the last two frames; a load of this slot is waiting or has not reached the slot yet; the slot's recording is not yet in the slot's own file (just after a load, or a recording into the slot); the unit is still writing a change of this slot (a knob just turned) into its own record of the slots, or that record holds no sound for the slot; another save already copied a recording in this frame |
| `OP1F_NO_FILE` | The slot holds a sampler or drum kit whose recording file on the unit is missing or empty. Nothing is written or removed; the line on the log says which file |
| `OP1F_NOT_NOW` | Called from somewhere other than your frame function |
| `OP1F_BAD_VALUE` | `kind` is neither `OP1F_KEEP_SYNTH` nor `OP1F_KEEP_DRUM`, or `slot` is above `7` |
| `OP1F_BAD_NAME` | `name` is empty, longer than 34 characters, starts with `.`, or holds `/` or a character outside printable ASCII |
| `OP1F_NO_FOLDER` | The card is not in use, or `folder` is not one of its folders |
| `OP1F_FAILED` | The disk did not take a file; the line on the log says which step. Each file under that name is either the old one or the new one, never half of one: save again |

**`0` is normal; ask again at the next frame.** Right after a batch of loads, every save waits until the last recording is in place. Do not log it or fall back to anything else.

**The frame waits for the copy.** The recording is copied inside the call, and a recording can run to megabytes. A recording's copy takes a frame of its own: in the same frame, a second save that would copy one answers `0`, and goes through at a later frame. `OP1F_SOUND_KEEP_RECORDING` skips the copy when the base knows the slot's recording already is the one in `<name>.raw`: the slot was last loaded from that file or last saved into it, nothing has changed the recording since (no other load onto the slot, no recording into it), and both are still the same size. The line on the log then says `kept`. Without the flag, every save copies the recording. The base sees a recording changed on the unit, but not one brought in from a computer: such a recording of exactly the same size would be taken as unchanged. Leave the flag off when your pack cannot rule that out.

**A save tells nothing.** The unit's own sound was not saved, so no `OP1F_KEPT_SAVED` comes.

### Loading

`op1f_sound_load` asks for `<name>.json` to be put on the slot. It may be called from your frame, input or `changed` function. It only queues the request; the unit's sound list does the loading a moment later, on its own thread. It answers:

| Answer | Meaning |
| --- | --- |
| `1` | Queued |
| `0` | Not now: disk mode is open, or 16 loads (from all packs together) are already waiting. Ask again at a later frame |
| `OP1F_NO_FILE` | Your folder holds no `<name>.json` |
| `OP1F_BAD_VALUE`, `OP1F_BAD_NAME`, `OP1F_NO_FOLDER` | As for the save |

The sound comes back as when the user picks it from the sound list: its engine and settings, its effect and LFO, the values packs keep on it (the base's own members), and, for a sampler or drum kit, its recording, which the unit also copies into the slot's own file so that the slot keeps it through a restart. A sound file names the folder it came from (the unit's `original_folder` member); a loaded sound keeps the one its file names, and a file without one takes your folder's name, as a pick from the list takes the folder it was read from. A synth sound loaded onto the slot that is playing stops the notes it was sounding, as a pick from the list does.

**Many loads at once.** Up to 16 loads can wait at once, from all packs together, and they reach their slots in the order they were asked. Every slot follows, not only the one on screen: each takes its new engine, the page shows it when the user goes there, and the base redraws the screen when the slot on screen changed. Sixteen loads put back all eight synth and eight drum sounds in one go. While disk mode is open, the loads already queued wait until it closes. The unit builds the sound that plays (its engine, effect and LFO) in one place for both instruments, so a load on any slot but the one that plays leaves the playing sound as it is, its effect included: the loaded slot's engine, effect and LFO are built when the unit goes to that slot (from base 65). Before, a note sounding during such a load, or the next one after it, could stop the unit: in bases 63 and 64 only while the load ran, as they built the playing sound again after it. While the synth plays, a load on any slot ends the notes it was playing, as a pick from the list does; while the drum plays, a load on another drum slot ends its notes and a load on a synth slot lets them ring. While the unit goes to another instrument or to another slot, the loads wait until it is there.

**Being told.** When the sound is on the slot, the base tells `changed(kind, slot, OP1F_KEPT_LOADED)`, as for a sound the user picks, to every pack whose `keeps` ask keeps a key in that kind's files; it does not say whose load it was. A pack with no such ask is not told. A sampler's or drum kit's recording may still be loading at that moment: a save of the slot answers `0` until it is in place. If the unit cannot read the file as a sound, or a newer load of the same slot (yours, or the user browsing the sound list on that slot) takes its place first, no `changed` comes for it, and the base's line counts it as stopped.

Saving slot 3's synth sound as `a3`, and later loading it back. Both wait for a key the input function records:

```cpp
static volatile unsigned want_save, want_load;    // set by mine_input, done by the frame
static volatile unsigned slot3_loaded;             // set by mine_changed, read by the frame

extern "C" void mine_frame(const Op1fFrame* now) {
    if (want_save) {
        int answer = op1f_sound_save(&op1f_card_mine, 0, "a3", OP1F_KEEP_SYNTH, 3, OP1F_SOUND_KEEP_RECORDING);
        if (answer != 0) want_save = 0;            // 1 written, below 0 refused; 0: again at the next frame, nothing said
    }
    if (want_load) {
        int answer = op1f_sound_load(&op1f_card_mine, 0, "a3", OP1F_KEEP_SYNTH, 3);
        if (answer != 0) want_load = 0;            // 1 queued; OP1F_NO_FILE: nothing saved as a3 yet
    }
    if (slot3_loaded) {
        slot3_loaded = 0;
        ...                                        // read your values of slot 3 again
    }
}

extern "C" void mine_changed(unsigned where, unsigned which, unsigned how) {
    if (where == (unsigned)OP1F_KEEP_SYNTH && which == 3 && how == (unsigned)OP1F_KEPT_LOADED) slot3_loaded = 1;
}
```

## Sound sets and moved recordings (base 58)

Four more calls keep all eight sounds of a kind as one file and move recordings instead of copying them, so a pack can swap whole sets of sounds (one set a tape, say) without copying megabytes each time.

```cpp
extern "C" int op1f_sound_set_save(const Op1fCard* card, unsigned folder, const char* name, unsigned kind);
extern "C" int op1f_sound_give(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot);
extern "C" int op1f_sound_set_load(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot, unsigned flags);
extern "C" int op1f_sound_busy(int kind, int slot);
```

The base exports the mark `op1f_sounds_2` with them. From the same base, every `name` of the five sound calls may be `<sub>/<file>`: one sub folder of 1 to 16 characters from `a-z`, `0-9`, `_` and `-`, then a file name as before. `t3/synth_slots` is `t3/synth_slots.json` in your folder. Two slashes, a slash at either end, `.` or `..`, or any other character is `OP1F_BAD_NAME`. A call that writes (the two saves and the give) makes the sub folder when it is missing.

**`op1f_sound_set_save`** writes `<name>.json` shaped like the unit's own slots file of that kind (`user/synth_slots.json` or `user/drum_slots.json`): its eight sounds in slot order, each with the values packs keep on that slot as members. The base reads the unit's file once for the eight. It touches no recording. Frame function only. Call it once a frame until it answers `1`: from base 79 the base does its work in steps over frames (the file is the same), and a save with no call at a frame is dropped, so its next call starts it again. It answers `1` written, or `0` not now or not yet (the work is under way; disk mode is open; the unit's sound list is loading a sound, or was in the last two frames; a load of a slot of that kind is waiting or has not reached its slot; the unit is still writing a change of that kind into its own record; that record gave no set), and below `0` as `op1f_sound_save` does.

**`op1f_sound_give`** renames the slot's own recording file (`user/audio/synth/synth_N.raw` or `user/audio/drum/drum_N.raw`) to `<name>.raw` in your folder, replacing a file of that name there. Nothing is copied. The slot keeps playing its sound from memory; its own file is gone until a load puts one there, so give a slot's recording only when you load another sound onto that slot next. Frame function only. It answers `1` moved, `0` not now (as `op1f_sound_save`), `OP1F_NO_FILE` when the slot has no recording file to give (a sound with no recording, or the file is missing or empty; nothing is touched), and below `0` otherwise as `op1f_sound_save`. A sound that is neither a sampler nor a kit has no recording to give, even when an older recording file of the slot is still there (the slot's engine changed away from the sampler, say): the give answers `OP1F_NO_FILE`, and the next load onto that slot removes that file, as any load of the sound list does.

**`op1f_sound_set_load`** is `op1f_sound_load` for element `[slot]` of the set `<name>.json`. A sampler's or kit's recording is the file beside the set named as the unit names it: `synth_N.raw` or `drum_N.raw`, `N` the slot. A file that is not a set loads as with `op1f_sound_load`. `flags` is `0` or `OP1F_SOUND_TAKE_FILE`: where the load keeps the recording in the slot's own file, the base renames your file there instead of copying it, and it is gone from your folder afterwards. When the load is stopped by a newer load of that slot, or the rename cannot be made, the recording is copied as without the flag and your file stays. The unit's load removes the slot's own recording file when it starts. A call whose file for that slot is not beside the set while the slot's own recording file is there must come from your frame function (`OP1F_NOT_NOW` otherwise), and only one such call is made a frame: the others answer `0` until the next frame. So when your file for that slot is not beside the set at the call (a switch asked again after a power cut, its recording already renamed onto the slot), the slot's own file is there, and both the slot's sound and the set's sound for that slot are a sampler or kit (or of a type not known), the call first renames the slot's file beside the set as `synth_N.raw` or `drum_N.raw`, and the load takes it back onto the slot as with any take: the recording is never copied and is in one file at every moment. If that rename cannot be made it answers `OP1F_FAILED`, with the slot's file where it was and nothing queued. Every other take is queued as before, from any of the three functions. When neither file is there, the sound loads as a set's sound whose recording file is missing does: its engine and settings, with no recording (a sampler or kit with no sample, and the unit's `samplebuffer: No file` line). With the flag the call answers `0` while a load of that slot is waiting, running or ran in the last two frames, because a second load would find the file already taken. Otherwise it answers as `op1f_sound_load`, and `changed(kind, slot, OP1F_KEPT_LOADED)` comes the same way.

**`op1f_sound_busy`** answers `1` while a load of that slot that a pack asked for (`op1f_sound_load` or `op1f_sound_set_load`) has not ended: it is waiting, posted, its job is running, or the recording is not yet renamed or copied into the slot's own file. It answers `0` once the job has ended (a frame or two after its last write) or when no load was asked, and `OP1F_BAD_VALUE` for a kind or slot out of range. It only reads, from any of your callbacks. **`OP1F_KEPT_LOADED` comes before that end**: the sound is on the slot when you are told, but its recording may still be in your folder. A pack that moves recordings counts a slot done only when it has been told and `op1f_sound_busy` answers `0`.

**One file at every moment.** Each move is one rename, and the unit's file system replaces a target in one step. If a rename answers that it was not made while both files are there, the base removes the target and renames again. A power cut between the two leaves your recording in its source file and the old target gone. A give, or a take that renames, never leaves the same recording in two files, and never removes your file before the slot's file holds it. A take that falls back to the copy (the load was stopped, or the rename was not made) leaves the recording in both, as a load without the flag does. What a cut leaves at each step:

| Move | Before the rename | After it |
| --- | --- | --- |
| give | the slot's file; your older `<name>.raw`, if any | your `<name>.raw` holds the recording; no slot file |
| take | your `synth_N.raw` / `drum_N.raw` (the load removed the slot's old file when it started) | the slot's file holds the recording; your file is gone |
| take, the slot's own moved beside the set first | the slot's file | your `synth_N.raw` / `drum_N.raw` holds the recording; no slot file, as before any take |

A cut can also come between a give and the take that follows it. The slot then has no file at the next start and starts empty, while its recording sits in your folder. A pack that moves sets should note, before its first move, which move it is in, and finish that move at the next start.

Swapping the synth sounds of tape A for tape B's, as steps of the frame function. Each step goes on to the next only when every call of its own has its final answer; a call that answers `0` is made again at the next frame. A take goes over a recording that was never moved out, so it must wait for every give before it:

1. Save A's set: `op1f_sound_set_save(card, 0, "t1/synth_slots", OP1F_KEEP_SYNTH)` until it answers `1`.
2. Give each slot's recording: `op1f_sound_give(card, 0, "t1/synth_N", OP1F_KEEP_SYNTH, N)` for `N` 0 to 7, each until it answers `1` or `OP1F_NO_FILE` (no recording to give). Any other answer below `0` stops the switch here, with nothing taken yet.
3. Load B's set with the take: `op1f_sound_set_load(card, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, N, OP1F_SOUND_TAKE_FILE)` for each `N`, each until it answers `1`.
4. The switch has ended when every slot has been told `OP1F_KEPT_LOADED` and `op1f_sound_busy(OP1F_KEEP_SYNTH, N)` answers `0` for all eight.

```cpp
static unsigned step, done;                       // done: a bit a slot finished in this step
static volatile unsigned told;                    // a bit a slot, set by mine_changed on OP1F_KEPT_LOADED

extern "C" void mine_frame(const Op1fFrame* now) {
    if (step == 1) {
        int a = op1f_sound_set_save(&op1f_card_mine, 0, "t1/synth_slots", OP1F_KEEP_SYNTH);
        if (a == 1) { step = 2; done = 0; }
        else if (a < 0) step = 0;                 // refused: nothing moved
    } else if (step == 2) {
        char name[] = "t1/synth_0";
        for (unsigned s = 0; s < 8; ++s) {
            if (done & (1u << s)) continue;
            name[9] = (char)('0' + s);
            int a = op1f_sound_give(&op1f_card_mine, 0, name, OP1F_KEEP_SYNTH, s);
            if (a == 1 || a == OP1F_NO_FILE) done |= 1u << s;
            else if (a < 0) { step = 0; return; } // stopped before any take
        }
        if (done == 0xffu) { step = 3; done = 0; told = 0; }
    } else if (step == 3) {
        for (unsigned s = 0; s < 8; ++s)
            if (!(done & (1u << s)) && op1f_sound_set_load(&op1f_card_mine, 0, "t2/synth_slots", OP1F_KEEP_SYNTH, s, OP1F_SOUND_TAKE_FILE) == 1)
                done |= 1u << s;
        if (done == 0xffu) step = 4;
    } else if (step == 4) {
        unsigned busy = 0;
        for (int s = 0; s < 8; ++s) busy |= op1f_sound_busy(OP1F_KEEP_SYNTH, s) != 0;
        if (told == 0xffu && !busy) step = 0;     // ended: every recording is in its slot's own file
    }
}
```

A slot whose load the user replaced (a pick from the sound list on that slot) is never told; give step 4 a limit of your own.

## When your pack, or the base, is away

- **Pack uninstalled.** The base preserves unknown pack keys across preset re-saves and tapes for all active asks plus up to 64 key names remembered from earlier boots.
- **Base absent** (booted with help held, or open-field uninstalled). Stock firmware parses its files normally and ignores unrecognized JSON members; no stock data is affected.
- **A sound copied onto the unit's disk** (base 74). A synth sound or drum kit (an `.aif` file) copied onto the unit over disk mode or MTP is checked by the unit as it takes the file in, and the check keeps only the members the unit knows. The base puts every other member at the top of the sound back as the file held it: the base's own (`op1f_engine`, `op1f_effect`, `op1f_lfo`, `op1f_more`) and your pack's, even while your pack is away. A member with a name the unit's own files use stays as the unit's check left it. Before base 74 such a sound arrived without them.
- **Safe writes.** The base never creates, edits, or deletes stock firmware keys. It writes only declared pack keys from validated JSON, and if a write cannot complete cleanly it aborts the write entirely and logs the failure.

One rare race condition to be aware of: if the firmware is already in the middle of saving the old tape at the exact moment a tape switch begins, a value from the old tape can land in the new tape's file. If the new tape has its own value for that key, the base corrects it automatically; if the new tape had none, the stray value persists until your pack writes that key again, and the base logs a warning. Writing your pack's current values after every load (as `dub` does) ensures this has no lasting effect.

## A page that stays with its mode

By default, switching modes closes any open pack page. Passing `OP1F_PAGE_STAYS` to `op1f_page_show` keeps the page associated with its mode instead:

```cpp
op1f_page_show(&op1f_card_mine, document, OP1F_PAGE_STAYS);
```

- **Mode switches preserve the page.** When the user switches to another mode, the page is hidden rather than closed (`page` becomes `0` and input routes normally). Returning to the original mode restores your page immediately with no intermediate frame of the stock screen—pressing the synth key from the mixer returns straight to your page rather than the synth's default screen.
- **Temporary shelving.** If another pack's page or a stand-in sequencer page takes the screen while you are in another mode, your persistent page is shelved. Once that page closes, your page resumes waiting, and switching back to its mode still restores it immediately (even directly from the other page).
- **Coexistence with stand-in pages.** If your mode also has an active stand-in page (such as a pack effect page on T3 or an engine page on T1), your persistent page restores on top with the stand-in underneath, preserving the original stack order.
- **Closing conditions.** The page closes (with a log message) if your pack calls `op1f_page_close` from any mode, if the active instrument changes while it is waiting (a synth page does not reappear after switching to drum), or if another `OP1F_PAGE_STAYS` page takes its place.
- **Single persistent slot.** Only one page can persist at a time—the top page when a mode change occurs, provided it has `OP1F_PAGE_STAYS`. Any pages stacked beneath it close normally. Pages pushed over it within its own mode behave like normal stacked pages.
- The base's confirmation overlay can appear over a persistent page without disturbing it.
- If your pack calls `op1f_page_show` while its persistent page is waiting in another mode, the new page replaces it in the current mode and only persists if `OP1F_PAGE_STAYS` is passed again.

`OP1F_PAGE_STAYS` requires no capability symbol. `fx train` uses this flag so its chain view reappears immediately when returning from the mixer or tape.

## The lines the base writes

| Log prefix | Meaning |
| --- | --- |
| `keeps: '<pack>' keeps <n> value(s) in <files>` | `keeps` ask active, logged once at boot |
| `keeps: '<pack>' asks to keep '<name>', which ...: left aside` | Key rejected, with the reason |
| `keeps: '<name>' of '<pack>' written into the tape (<n> bytes)` | Value flushed to the tape file (sound writes name the preset or slot) |
| `keeps: '<name>' of '<pack>' not written into ...: <why>` | Write aborted and why |
| `keeps: '<name>' of '<pack>' was not taken from a file: <why>` | Stored JSON member could not be loaded as a valid value |
| `keeps: the tape loaded as a new tape or a copy` | `OP1F_KEPT_MADE`, including how many pack values were present |
| `keeps: '<name>' of '<pack>' of the tape before may have reached the tape loaded during its save` | The rare save-during-switch race described above |
| `keeps: <n> slot(s) of sounds with values read from the base's file, <n> let go` | Boot summary of slot values restored vs. dropped |
| `keeps: <n> sound(s) taken in kept <n> member(s) the unit's check leaves out` | Base 74: sounds copied onto the unit's disk and taken in since the last such line, and how many members of the base and of packs were put back in them |
| `page: '<pack>' stays with mode <n> while the unit is in mode <n>` | Persistent page waiting for its mode |
| `page: '<pack>' shown again in mode <n>, as it stayed` | Persistent page restored upon returning to its mode |
| `page: '<pack>' set aside while another page takes the screen in mode <n>` | Persistent page temporarily shelved while another page is active in another mode |
| `sounds: <n> posted (<slots>), <n> applied (<slots>), the screen asked: <n>` | One line for each batch of sound loads: the loads handed to the unit's sound list, the slots they reached (`synth 2 5, drum 1`, or `none`), and how many times the base asked for the screen to be drawn again because the slot on screen changed |
| `sounds: <n> posted (<slots>), <n> applied (<slots>), <n> stopped (<slots>), the screen asked: <n>` | The same, when some loads never reached their slot: a newer load of that slot took their place, or the file could not be read |
| `sounds: saved <synth or drum> <slot> as <path>, <n> bytes, <n> member(s) of the base; its recording <copied, kept or none>, <n> bytes, <n> cycles (400 a microsecond)` | A save written: the size of `<name>.json` and how many pack values it carries; whether the recording was copied, kept (`OP1F_SOUND_KEEP_RECORDING`) or there was none, its size, and how long the save took to copy it |
| `sounds: could NOT save <path>: <step> (<n>)` | `OP1F_FAILED`, with the step that failed |
| `sounds: <synth or drum> <slot> is a <sampler or drum>, its recording <path> missing or empty: NOT saved` | `OP1F_NO_FILE`: the slot's sound has a recording, but the slot's own recording file is missing or empty; nothing was written or removed. Said once a start |
| `sounds: the slots file gave no sound for <synth or drum> <slot>: not now` | A save answered `0` because the unit's record of the slots held no sound for that slot; said once a start |
| `sounds: the list jobs' busy byte stood set 3 s with no job running (a stopped job's): saves go on` | The unit's sound list looked busy for 3 seconds with nothing loading (a load was stopped); saves no longer wait for it. Said once a start |
| `sounds: <n> draw(s) of an engine page kept its knob words: the slot's engine is not the page's` | While the slot on screen was changing engine, the old engine's page was drawn `<n>` times with its last knob values rather than the new engine's, until the new engine's page came up |
| `sounds: saved the <synth or drum> set as <path>, <n> bytes, <n> member(s) of the base` | A set written by `op1f_sound_set_save`: its size and how many pack values it carries over the eight sounds |
| `sounds: the <synth or drum> set's steps: ms read <n>, parse <n> (the costliest element), write <n>, end <n>; <n> set save(s) dropped since the start` | Base 79: right after the line above, how long the save's steps took, each in its own frame (the slots file read, the slowest element's parse, the write, the rename), and how many saves were begun and then not called again at the next frame |
| `sounds: the <synth or drum> slots file gave no set: not now` | A set's save answered `0` because the unit's record of that kind could not be read as a set; said once a start |
| `sounds: gave <slot's file> to <path>, <n> bytes, <n> us (types <n> us, <n> reads)` | `op1f_sound_give` moved a slot's recording into your folder; how long the call took, and (base 79) the part of it spent reading the slot's type from the slots file, read at most once a frame for each kind |
| `sounds: could NOT give <slot's file> to <path>: the rename was not made` | `OP1F_FAILED`: the slot's file is where it was; your older `<name>.raw` may be gone, if the base removed it before a second rename that failed |
| `sounds: could NOT move <slot's file> beside the set as <path> for a take: the rename was not made` | `OP1F_FAILED` from `op1f_sound_set_load`: the slot's file is where it was, nothing queued |
| `sounds: <n> recording(s) taken into their slots' files by rename, <n> of the slots' own moved beside the set first, <n> copied as before (not renamed), <n> in neither file` | Loads with `OP1F_SOUND_TAKE_FILE` since the last such line, said once no load runs: how many recordings were moved onto their slots; how many slots' own files were moved beside the set at the call because your folder had none for them (then taken back); how many were copied instead because the rename was not made (your file then stays); and how many loads found the recording in neither place |

The base writes at most 48 `sounds:` lines a start; after that, loads and saves go on with nothing said.

## Limits, in one place

| Limit | Value |
| --- | --- |
| `keeps` asks per card | 1 |
| Keys | 8 per ask, 64 names remembered across boots |
| Key name | 1 to 31 characters from `a`–`z`, `0`–`9`, `_` |
| Single value | 2,048 bytes of JSON text, nested up to 4 levels deep, integers only |
| Combined values per slot or tape | 4 KiB |
| Persistent (`OP1F_PAGE_STAYS`) pages | 1 at a time |
| Sound file name | 1 to 34 printable ASCII characters, no `/`, not starting with `.` (the base adds `.json` and `.raw`) |
| Sound loads waiting | 16, all packs together |
| Sound saves | From your frame function only, one a call, written inside the call |
| `sounds:` lines on the log | 48 a start |
