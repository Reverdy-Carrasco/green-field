# Drum engines (base 43)

At [level 9](level-9.md), a pack adds a synth engine that rides the stock `dsynth`. From base 43 onward, a pack can also add an entry to the **drum** engine list (Shift+T1 in drum mode, alongside the stock drum sampler and `dbox`). A drum engine rides the stock **drum sampler** and, unless it asks to sound ([base 63](#a-drum-engine-that-sounds-base-63)), produces no audio of its own: underneath, the drum sampler runs normally with its kit, sample buffer, and slice points, and the firmware saves and loads the kit as usual. Your pack provides the engine name in the list and in saved sound files, plus a custom T1 page that receives key and knob events first. This fits packs that edit or manipulate drum kits — for example, slicing a kit's sample across keys.

This does not increment the card level, which remains 10. Base 43 adds one ask kind, `OP1F_ASK_DRUM_ENGINE` (12), valid on cards of level 8 or later, and the marker symbol `op1f_drum_engine_1` ([below](#the-mark)). From base 47 the base accepts up to 128 drum engines across all packs ([below](#the-ask)); before, one.

The API declarations are in `module/build_r6e_card.h`, under "Base 43: a drum engine". If this document and the header disagree, the header is authoritative.

## What the owner meets

- **Drum engine list** (Shift+T1 in drum mode): displays your engine's name alongside the stock engines. Because the firmware sorts the list alphabetically (just like the synth list), your engine appears in alphabetical order rather than at the end. Its entry has no preset list underneath it.
- **Selected on a drum sound playing the drum sampler**: the sound remains unchanged (same kit, same slice points) and T1 displays your page. Until your frame callback registers a document with `op1f_page_stand_in(card, ask, document)`, the base shows a blank stand-in page with your ask name for direct painting (document pointer `0`), just like a synth engine page.
- **Selected on a drum sound playing `dbox`**: your engine rides the drum sampler, so when the owner picks it in the list the base loads a kit under it and starts the ride: the slot's own last kit when one is known since boot, otherwise the kit another drum sound plays. The kit is not heard while your engine plays, but a sound saved this way keeps it underneath: loaded without your pack, it plays that kit, not `dbox`. When no kit is known at all (no drum sound plays the drum sampler), nothing changes, the base logs a message, and the owner picks a kit first. A pick by MIDI or by a pack's own code on a sound playing `dbox` is refused the same way: the base puts no kit under a sound the owner did not pick in the list.
- **Keys and knobs**: delivered to your input callback first, as on any custom page (all four encoders, Shift, and the keyboard). Events your callback does not consume pass through to the stock drum sampler page: keys trigger slices and encoders adjust the stock parameters.
- **Other screens** (T2–T4, Shift+T1, or another mode): hide your page like any stand-in page, and pressing T1 brings it back immediately.
- **The list loads every kit its cursor passes**: each row the cursor stops on is selected right away. A folder's row loads that folder's first kit, and a kit's row loads that kit. So on the way to your engine's row, the list loads the kits of the folders it passes, and the unit loads them one after another, some of them after your pick (0.1–2 s on hardware). When the list loaded kits on that sound on the way, the base then asks the unit, after them, for the kit the sound had before: the kit the list was last closed on or, if nothing has been picked since boot, the kit the list's cursor opened on (looked up at the list's first pick on that sound, never on a pick over MIDI). The sound ends up with its own kit. A kit loaded within about 2.5 s of your pick, or of the previous kept load, preserves the ride. If the sound's own kit is not known (the list cannot find the sound among its rows, and nothing has been picked since boot), the last kit the list loaded stays, and a log line says so.
- **Passing `dbox` on the way**: the list sorts its rows by name, so an engine whose name sorts before `dbox` stands above it, and a cursor moving up to it stops on `dbox`'s row and loads `dbox` on the sound. When the sound played a kit before (its own kit known, as above), your pick is taken as on the drum sampler: the ride starts and the base asks the unit for the sound's own kit again behind `dbox`. This holds whether or not `dbox`'s load has landed by the time your row is picked: the base marks the sound at the `dbox` pick itself, and a ride keeps over `dbox`'s load landing late. On a sound that played `dbox` when the list opened, see the point above.
- **Opening the list again**: on a drum sound that rides your engine, the list opens with its cursor on your engine's row.
- **Moving the cursor off your engine's row**: moving to a kit or to a stock engine ends the ride immediately, like any pick; moving to another pack's drum engine moves the ride there. Coming back to an engine's row from a kit's row starts the ride again and asks for the sound's own kit again. This applies to every drum engine in the list.
- **Ending the ride**: ends when the user selects the drum sampler (one of its kits) or `dbox` from the list on that slot, or loads a sound that does not name your engine. T1 returns to the stock page.
- **Saved files**: the sound file records your engine name in the base's `op1f_engine` field, just like a synth sound riding a pack engine ([level 9](level-9.md)). Reloading the file restores the ride. Without your pack — or on stock firmware — the same file loads as the drum sampler with its kit and slice points intact, because all stock fields remain untouched.
- **`shown(where, how)`**: notified when your page enters or leaves the screen. `where` is the drum slot (`OP1F_PLACE_DRUM + slot`, `8`–`15`); `how` is `OP1F_SHOWN_UP` when shown and `0` when hidden.

Each of the eight drum slots rides one engine or none, independently; selecting your engine on one drum slot does not affect the others. Selecting another pack's drum engine on a slot that already rides one moves the ride, and T1 shows that engine's page.

MIDI drum engine selection (CC 111) carries 7 bits, so it reaches only entries up to 127; the on-screen list reaches all of them.

## The ask

```cpp
static const Op1fDrumEngine chop_engine = {{sizeof(Op1fDrumEngine), "chop", 0, chop_shown}};
static const Op1fAsk asks[] = {{OP1F_ASK_DRUM_ENGINE, &chop_engine, sizeof chop_engine}};
```

In a recipe, declare the ask as `{"kind": "drum engine", "name": "chop", "shown": "chop_shown"}` (`shown` may be `null`); `tools/pack_build.py card` generates the descriptor table and marker reference automatically.

The descriptor is level 5's 28-byte header: `name` must be 1–15 characters from `a`–`z`, `0`–`9`, space, `-`, and `_`, excluding reserved stock names (`dbox`, `drum`, `drums`, `sampler`, `drum sampler`, `drum_sampler`, `synth`) and any name already present in the drum list; `flags` is `0`; `shown` is your callback or `0`. It references no firmware addresses.

**Up to 128 drum engines.** From base 47 the base accepts up to 128 drum engines across all packs (before, one). Each gets its own row in the drum engine list, entries 32 to 159, in load order: packs by filename, then each card's asks in order. The first 128 are registered; the rest are skipped, and those packs load without them. The log has a line for each of the first 16 skipped, then one line counting the rest ([below](#the-lines-the-base-writes)).

A card may request several drum engines, each with its own name. The pack tool rejects two with the same name on one card. A name already in the list (a stock engine, or an earlier pack's drum engine) is skipped with a log message. Only request this ask if your pack needs it.

**A label in the list (base 82).** `"label": "v-chop"` shows `v-chop` in the drum engine list in place of the name. The tool puts it at the end of the table (72 bytes; the label at +56, behind base 63's voices and base 65's more values, which stay 0 for a drum engine that only shows a page). The label is what the list shows; everything else keeps the name: the saved sound or choice, other packs' lookups, the log's other lines. A label must be 1–15 characters of those the name takes. The base leaves it aside, logs a line and shows the name instead in two cases: the label is not in order, or it matches the text of another row in the same list (a stock row, another pack's name, or a label registered earlier). The pack tool refuses such a label at build time, as far as it can see: the stock rows, and the card's own asks. A table without a label, or a base before 82 (which reads only the bytes it knows), shows the name. The base knows its own rows by their number (`id`), never by the text they show. The log's registration line ends `, shown as '<label>'`. A refused label gets its own line: `drum: the label '<label>' of '<name>' of '<pack>' is left aside: ...`.

## Beside the other pages

The drum engine page shares the base's engine screen-table entry with synth engine pages: because synth engines belong to synth mode and drum engines belong to drum mode, the two never conflict. Full-mode overlays (pages opened with `op1f_page_open` or sequencer stand-in pages) sit above it just as over any single-screen stand-in page. Pack drum effect pages (T3) and drum LFO pages (T4) occupy separate screen entries and coexist independently.

## The mark

A pack with a drum engine ask references `op1f_drum_engine_1` (constant `1`) so bases earlier than 43 skip loading it. On an earlier base, a pack that omits the marker symbol loads with the unrecognized ask skipped and logged.

## The lines the base writes

| Line | Meaning |
| --- | --- |
| `drum: '<name>' of '<pack>' rides the drum sampler, entry <n> of the drum's engine list` | Drum engine registered in the list (logged once per boot; one line each for the first 16 engines) |
| `drum: <k> more ride the drum sampler, entries <a> to <b> of the drum's engine list, from '<x>' to '<y>': not said one by one` | Summary line for the other registered drum engines |
| `drum: the drum engine of '<pack>' (its ask <n>) is left aside: <why>` | Registration skipped: invalid or conflicting name, the base already holds 128 pack drum engines, or the catalog is missing its drum engine list or `dbox` entry (one line each for the first 16) |
| `drum: <k> more drum engine ask(s) left aside, not said` | Summary line for the other skipped asks |
| `drum: '<name>' picked on drum <n>, which plays another engine: pick the drum sampler there first` | Selected on a slot running `dbox` with no kit known to load under it; nothing changed |
| `drum: drum <n> played dbox: '<name>' rides a kit loaded for it (<id>)` | Selected on a slot running `dbox`: the base loaded that kit under your engine and the ride started |
| `drum: drum <n> rides '<name>'` | Drum slot is now riding your engine (via selection or preset load) |
| `drum: drum <n> plays the drum sampler's own page again` | Ride ended on that drum slot |
| `drum: drum <n> keeps '<name>' over the kit loaded just after the pick` | A kit the list requested landed after your pick (within ~2.5 s of it, or of the previous kept load); the ride persists and your engine name is written into that kit's sound |
| `drum: drum <n> rides '<name>' with its own kit (<id>), asked again behind the kits the list loaded on the way` | The list loaded kits on that sound on the way to your engine's row, so the base requested the sound's own kit again after them |
| `drum: drum <n> rides '<name>' over the kit the list loaded last: its own kit is not known` | Same situation, but the sound's own kit is not known, so the last kit the list loaded stays |
| `drum: drum <n>'s own kit, as the list opened on it: <id>` | No kit has been picked on that sound since boot, so the base used the kit the list's cursor opened on |
| `cards: '<pack>' asks for a drum engine (its ask <n>) that is left aside: its table is not a head` | Ask descriptor pointer is null or smaller than 28 bytes |
| `page: '<pack>' stands in for the drum engine's page of drum <n>, its document at 0x...` | Your custom page was displayed |

The `drum:` lines originate from `../src/main/op1f_drum.cpp` in the log. The pick, ride and kit messages (picked on another engine, rides, plays the drum sampler's own page again, keeps over the kit, and its own kit) are rate-limited to 32 log lines combined per boot.

## A drum engine's own rides (base 78)

A pack can learn which drum sounds ride its own engine, and put a drum sound on its engine by itself: for example a pack whose engine works on every kit, with a setting that lets the owner choose that. It learns nothing about any other engine: not which one a sound rides, nor whose it is.

- **`op1f_riding(card, ask)`** ([level 8](level-8.md)) answers for an ask of kind `OP1F_ASK_DRUM_ENGINE` too: bit `n` is set while drum sound `n` (0–7) rides that engine, plays the drum sampler, and the sound loaded there last has been read back by the base (a sound just loaded answers 0 until the base's next frame). Call it where you call it for the other kinds. On a base before 78 it answers 0 for a drum engine ask.
- **`op1f_drum_engine_pick(card, ask, slot)`** begins the ride of drum sound `slot` on the card's drum engine `ask`, as the list does when the owner picks the engine's row, but only on a sound that plays the drum sampler and rides no engine. The sound stays as it is: no kit is loaded or asked for again, and the grace the list gets after a pick is not given, so a sound loaded on that slot afterwards rides whatever its file names. The base writes `op1f_engine` at its next frame and tells the [more values](more-values.md) as for a pick. It writes no log line. Call it from the card's frame function only. It returns `0` when the sound rides your engine (now, or already), or, with nothing changed:
  - `OP1F_NOT_NOW`: not called from the card's frame function, the drum's sound list is showing, or a sound loaded on that slot is not read back yet. Ask again at a later frame.
  - `OP1F_NOT_HERE`: the sound rides another engine, or plays `dbox`.
  - `OP1F_BAD_NAME`: the card is not in use, the ask is not a registered drum engine of the card, or `slot` is past 7.

The owner's own picks (the list, MIDI) and sounds loaded afterwards decide as they do after the list's pick of your engine.

A pack that also runs on older bases declares the names weak and uses them only while the mark's address is not 0:

```cpp
extern "C" const unsigned op1f_drum_rides_1 OP1F_NAMED("op1f_drum_rides_1") __attribute__((weak));
extern "C" int op1f_drum_engine_pick(const Op1fCard* card, unsigned ask, unsigned slot) OP1F_NAMED("op1f_drum_engine_pick") __attribute__((weak));

// in the frame function, never while the drum's sound list shows:
if (&op1f_drum_rides_1 != 0 && &op1f_drum_engine_pick != 0) {
    const unsigned mine = op1f_riding(&my_card, MY_DRUM_ASK);         // bit n: drum sound n rides my engine
    if (!((mine >> slot) & 1u)) op1f_drum_engine_pick(&my_card, MY_DRUM_ASK, slot);   // 0 taken; OP1F_NOT_HERE another engine's
}
```

Asking one or two sounds a frame is enough; `OP1F_NOT_HERE` stays the answer until the owner changes that sound.

## A lifted cut dropped into the drum sound

Your engine can drop lifted tape audio into the drum sound it rides using the base's [sample helpers](sample.md): call `op1f_sample_drop(card, ask, OP1F_PLACE_DRUM + slot)` from your input callback (typically key 11, Drop, on your page), then poll `done` with `op1f_sample_get` in your frame callback. The firmware runs the stock drum sampler page's asynchronous drop job. This patches one additional firmware site — the entry point of the drum drop job (`0x8f00ba38`, [the change list](changes.md)) — while drops not requested by a pack proceed unchanged.

## A sample your pack wrote itself

If your pack writes directly into a drum sound's sample buffer (for example, `veffchop` pasting a copied slice's audio after the kit's sample data), call `op1f_sample_changed(card, ask, OP1F_PLACE_DRUM + slot)` to tell the firmware to persist the modified buffer. Like a drop, this may only be called from your input callback on an `OP1F_KEY_THREAD` event — a pack that writes the buffer in its frame callback calls it on the next eligible input event on its page; calling from anywhere else returns `OP1F_NOT_NOW` without queuing anything. When the job executes asynchronously, the base marks the drum sound modified (just as the stock drum drop does after importing), so the firmware saves the sample buffer as it does for a dropped clip. Returns a positive ticket (poll `done` with `op1f_sample_get`; `answer` is `0` once marked) or an error code (`OP1F_NOT_NOW`, `OP1F_BAD_NAME`, `OP1F_NOT_HERE`, `OP1F_BUSY`, or `OP1F_FAILED`), matching `op1f_sample_drop`. Logs `sample: mark <t> into drum <n> for '<name>': queued` and `sample: mark <t>: drum <n> marked changed after <k> frame(s): the unit keeps its sample`.

## A drum engine that sounds (base 63)

From base 63 a drum engine may play the drum sound's notes itself, the way a [level 9](level-9.md) engine plays a synth sound's. The drum sampler keeps everything around the voices: the 24 keys and their settings, which voice takes which note, the play mode's choke group, velocity, the sequencers and MIDI, the drum's level, the sound's effect (T3) and LFO (T4), and the saved file. The pack renders the voices. The drum sampler's own render is then not called at all, so the kit underneath costs nothing and is not heard. What the engine renders goes through the drum's level, the sound's effect and the mixer exactly as the kit's sound does.

An engine without the new flag works exactly as on bases 43 to 62: a page and a name, with the drum sampler sounding underneath.

In a recipe, add the cost, the memory and the render function to the ask:

```json
{"kind": "drum engine", "name": "thump", "shown": null, "render": "thump_render", "reset": null,
 "cycles": 16000, "voice_bytes": 64, "voice_align": 4, "stereo": false}
```

`tools/pack_build.py card` then writes an `Op1fDrumVoices` table (48 bytes: base 43's head with `OP1F_DRUM_ENGINE_VOICES` in its flags, then `cycles`, `voice_bytes`, `voice_align`, `render` and `reset`) and makes the card need `op1f_drum_voices_1` beside `op1f_drum_engine_1`, so a base before 63 skips the pack instead of treating the ask as a page-only engine. The declarations are in `module/build_r6e_card.h`, "Base 63: a drum engine that sounds"; [`examples/thump`](../examples/thump/README.md) is a complete engine.

From base 65 a drum engine that sounds may declare up to 64 values of its own (`more`), kept with the sound, handed to `render` every block and moved by LFO layers' waves; a drum engine of a page only has none. [More values](more-values.md) tells their recipe and their limits.

**`render(const Op1fDrumVoiceBlock* now)`** is called once per audio block for each voice that sounds, on the audio thread. The block is level 9's `Op1fVoiceBlock` field for field, with `key` added:

| Field | Meaning |
| --- | --- |
| `bytes` | 56 at base 63; a later base may hand more |
| `slot`, `voice` | The drum sound (0–7) and the voice (0–7) |
| `frames`, `rate` | 128 frames at 88,200 per second |
| `out` | The voice's sound, written whole: `frames` words (signed Q1.31) for a mono engine, which the base copies to both sides, or `2 × frames` words, left and right in turn, with `"stereo": true` |
| `values` | The struck key's eight settings as the unit plays them this block (with its LFO applied): pitch, start, end, play mode, direction, pan, fade, gain ([the header](../module/build_r6e_card.h) gives their formats) |
| `step` | The drum sampler's playback rate for the key's pitch and the note: `2^27` with the key's pitch and the sound's octave at 0 (a sample at its own speed), twice that an octave up |
| `velocity` | The note's velocity, 0 to about `0x7f000000` (MIDI's 0–127 in the top byte) |
| `events` | Since the voice's last block: `OP1F_VOICE_BEGINS` (a note began), `OP1F_VOICE_ENDS` (the key was released), `OP1F_VOICE_CUT` (the voice was cut short by the choke group or taken for another note: end it quickly without a click), `OP1F_VOICE_FRESH` (handed to this engine anew) |
| `period`, `playing` | A 96th of a beat as level 6 gives it; whether the tape plays |
| `state` | This voice's working memory (`voice_bytes`, cleared when given), or 0 |
| `key` | The struck key, 0–23 |

Unlike a synth engine's output, nothing is applied after `render`: the drum sampler applies the key's gain, pan, fade and the velocity inside its own render, which this one replaces, so an engine that wants them applies them itself. `render` returns nonzero while the voice still sounds and 0 once it has ended; the unit then gives the voice to the next note. The rules of level 9's `render` apply: no waiting, allocating, logging, file access or calls into the base or firmware, at most `OP1F_STAGE_STACK_MOST` bytes of stack.

**`reset(slot, voice, state)`**, if not null, is called on the display thread in the frame after a voice is handed to the engine, before that voice renders again. Until it has returned, the voice is silent.

**Cost and memory** follow level 9: `cycles` is 1 to 40,000 per call for one voice, and up to eight voices sound at once. An engine is switched off, and its drum sounds are silent until PERFS brings it back (up to base 84: until the next start), when one render takes over 120,000 cycles, or, from base 76, when the unit's whole sound runs out of time and this engine grew the most (bases 75 and earlier: also 8 renders in one second over twice its declared cost and 20,000 cycles more); the red box names its pack. Take your peak with a computer holding the unit's USB audio open: many owners play that way, and it adds 15,000 to 30,000 cycles to the peak the base logs (measured by hooligan333 on several engines and effects). Measured with the computer's audio closed, your peak comes out that much lower. `voice_bytes` (0 to 1 MiB) is given eight times at the first frame, from level 6's memory; refused, the engine's drum sounds are silent and the log says why.

**Saved files.** As on base 43, a sound records the engine's name in `op1f_engine` and keeps the drum sampler's kit. Without the pack, or on a stock unit, the sound plays its kit. An engine whose sound differs from its kit may leave a kit that sounds close to it, or a silent one.

**What the owner meets.** Picking the engine on a drum sound playing the drum sampler makes it sound at once; a note still sounding on the drum sampler ends. Picking a kit, `dbox` or a page-only engine gives the drum sampler its voices back at the next frame, and a note the engine was playing ends. The engine plays the drum sound the unit is on: a pack's [extra sound](base.md#base-59-extra-sounds) on a drum sound that rides it is refused with `OP1F_EXTRA_WHY_PACK_ENGINE` for as long as the sound rides it.

**What the base changes of the firmware.** One more site: the entry of the drum's voice factory (`0x8f01150c`, [the change list](changes.md)), the function that makes a drum sound's eight voice objects when a sound is put on the drum. After the firmware's factory returns, the base puts its own eight voice objects in place of the drum sampler's while the drum sound built rides an engine that sounds; it does the same from its frame when a pick starts or ends a ride without a rebuild. Its objects answer the firmware's calls for a note's start, release and cut by counting them, and its render calls the pack. Every other drum sound and engine is left to the firmware. The base also reads the drum's eight voice object pointers, each voice's busy flag (cleared when it gives the drum sampler's voices back), the key each voice plays, the drum slot whose voices are built, and the velocity and pitch words the drum's audio stage writes before each voice's render, all at fixed addresses named in `module/build_b63_drum_voices.cpp`. It calls no function of the firmware's.

| Line | Meaning |
| --- | --- |
| `drum voices: '<name>' plays the drum's voices itself, <n> cycles a voice declared, <b> bytes a voice[, stereo]` | Engine that sounds registered (first frame; one line each for the first 16) |
| `drum voices: drum <n>'s voices play '<name>'` | The base's voices stand in for the drum sampler's on that drum sound |
| `drum voices: the drum sampler plays its own voices again` | The drum sampler's voices are back |
| `drum voices: '<name>' this period: <r> renders, <c> cycles in all, most <m>, <o> over <d>` | Cost figures, about every 17 s while it sounds |
| `drum voices: '<name>' is switched off until PERFS brings it back: ...` | One render over 120,000 cycles, or (base 76) the guard chose it when the unit's sound ran out of time |
| `drum voices: '<name>' has no room for its eight voices: <why>` | Memory refused |
| `drum: the drum engine of '<pack>' (its ask <n>) is left aside: its table of a drum engine that sounds is not in order (base 63)` | Table invalid (cost, memory, alignment or functions outside the pack) |

The `drum voices:` lines come from `../src/main/op1f_drum_voices.cpp` in the log; the two swap lines are limited to 32 per boot.

## What the base reads and changes of the firmware

Three firmware sites are patched: the entry point of the drum engine selection function called by the drum engine list and MIDI with the selected engine ID and drum slot ([the change list](changes.md), `0x8d4eb160`), the entry point of the function the drum engine list asks for the row its cursor opens on (`0x8d4f7ba2`: on a sound that rides your engine the base answers with your engine's row, so the list opens on it; otherwise the firmware's own answer), and the entry point of the drum drop job ([above](#a-lifted-cut-dropped-into-the-drum-sound)). Selecting your engine on a slot playing the drum sampler is intercepted completely — the firmware's selection function is skipped and the sound remains unchanged; if the list loaded kits on the way, the base calls the firmware's selection function once more itself, with the sound's own kit. Every other selection passes through to the firmware after the base ends any active ride. The base records the kit of every pick (its id: 0 or below) and treats it as the sound's own kit while the list is closed (any frame that shows a screen other than the list, 45).

The base inserts your engine's entry into `drum_types` when reading the catalog (just as level 9 inserts synth engines into `synth_types`) and strips it when writing the catalog back. The `op1f_engine` field on drum sounds is handled by the base's values unit, which already reads and writes base metadata fields in drum sound files. The base also reads the currently selected drum slot, each drum slot's active engine type and the screen shown, and calls the drum's own firmware function that maps a drum engine type to its screen (once) and, at the list's first pick after boot, the one that gives the row the list's cursor opens on for a sound (through its trampoline) ([the firmware's functions](firmware-interfaces.md)).
