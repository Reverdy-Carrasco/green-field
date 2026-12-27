# Layers: custom entries over stock effects and LFOs (bases 35, 37 and 47)

A [level 8](level-8.md) effect attaches to a stock effect and replaces it: wherever the pack effect is active, the stock effect is bypassed. A **layer** does not replace anything. It adds a custom entry to one of the stock lists, and when a slot rides it, the underlying stock effect or LFO remains active and runs as usual — regardless of what the user, another pack, or MIDI selects underneath. Your pack's behavior runs on top.

- **Base 35** introduces layers: an effect ask can be declared as a layer in the effect lists, and a new ask kind, `lfo`, adds a layer to the LFO list. Three helper functions start a ride, end a ride, and choose which page is shown.
- **Base 37** extends LFO layers to drum sounds.
- **Base 47** lets an LFO layer carry a **wave**: a pack function the base calls once per audio block, which modulates an effect's knob values and a pack engine's parameters for that block ([below](#an-lfo-layers-wave-base-47)).

None of these increments the card level, which stays at 10. A card with a layer references the marker symbol `op1f_layer_1`, so the loader skips it on bases earlier than 35.

For complete real-world examples, see [open-field-packs](https://github.com/LaP0573/open-field-packs): `lfo` (from version 12) is an LFO layer whose `ufo` entry in every synth and drum sound's LFO list drives four custom LFOs; `fx train` (from version 18) is an effect layer with no `process` callback whose `train` entry in every synth and drum sound's effect list manages four effect slots rendered by the pack itself, with T3 showing its custom page.

The API declarations are in `module/build_r6e_card.h`, under "Base 35: layers". If this document and the header disagree, the header is authoritative.

## What the owner meets

Suppose your pack defines an effect layer named `halo`. On a sound slot or the master bus:

- **The list.** Shift+T3 opens the effect list (or the master effect list from the mixer). `halo` appears alongside stock and pack effects for every synth sound, every drum sound, and the master bus. While a slot rides `halo`, opening the list places the cursor on `halo`.
- **Selection.** Because the stock list activates entries as you scroll, navigating to `halo` steps through intermediate rows and selects each one temporarily. When the cursor stops on `halo`, the slot begins riding it, and the base restores the underlying stock effect that was active when the list opened (its type, knob values, and on/off state). Scrolling off the row ends the ride; returning to it starts the ride again over that same underlying effect.
- **Audio.** The underlying stock effect runs normally: its key toggles it on/off, the knobs control its parameters, and stock LFOs modulate it. Your `process` callback then runs once per audio block wherever the slot plays.
- **Changing the underlying effect.** While riding a layer, the underlying stock effect can still be changed via its own page, another pack, or MIDI. The ride continues over the new effect.
- **Ending the ride.** A ride ends when another row in the list is selected, when a preset without the layer (or with a different one) is loaded into the slot, or when your pack calls `op1f_layer_end`.
- **Saved files.** The underlying stock effect is saved as the user left it, including its on/off state. When the base switches the layer off (base 85), it also puts the stock effect's switch off, as the owner's key does, and the effect's key brings the layer back. The base writes the layer name to the `op1f_effect` field in the sound file. The master bus's active ride is saved in the base's store.
- **Page.** T3 displays the underlying stock effect's page as if no layer were active, until your pack switches to its custom page via `op1f_layer_page` (see below).

An LFO layer behaves identically in a sound's LFO list: Shift+T4 opens the list, T4 opens the page, the underlying stock LFO (type, parameters, and on/off state) is preserved from when the list opened, and the saved sound stores the layer name in `op1f_lfo` alongside `op1f_effect` and `op1f_engine`.

**Without your pack** (on bases before 35, or on stock firmware), the sound plays its underlying stock effect or LFO as saved. Under open-field when the pack is missing, the base logs a warning once per boot (see below). When the pack is reinstalled, any sound still naming the layer rides it again.

## For every ride, from base 35 on

Starting in base 35, opening the effect list (Shift+T3, including on the mixer) places the cursor on the active pack effect's row. Earlier bases opened the list on the underlying stock effect instead. This applies automatically to level 8 effects as well, with no pack changes required.

From base 59 a pack may play a sound as an [extra sound](base.md#base-59-extra-sounds), beside the one the unit is on. A sound that rides your effect layer then plays the stock effect under the layer, and your pack's own part is not run for the extra: a part inside the render or the note functions reads `op1f_extra_now` and steps aside while it is not 0. The pack reads `op1f_extra_now` and never writes it (the header declares it `const` for a pack); it declares the name weak like the rest of the part and takes an address of 0 as "always 0", so that it still runs on an older base. When the layer's pack is not installed, the extra plays what the unit plays for that sound: the stock effect as the sound's own switch stands. An extra plays its sound's stock LFO.

## An effect that is a layer

Declare an `effect` ask with `"layer": true`:

```json
"asks": [
  { "kind": "effect", "name": "halo", "layer": true, "process": "halo_process", "cycles": 30000,
    "reset": null, "shown": "halo_shown" }
]
```

This generates level 8's `Op1fEffect` descriptor with the `OP1F_EFFECT_LAYER` flag set in its header:

| Recipe field | Layer behavior |
| --- | --- |
| `name` | Same rules as level 8: 1–15 characters from `a`–`z`, `0`–`9`, space, `-`, and `_`; must not match any of the 11 stock effects, any stock LFO, or any pack LFO layer |
| `rides` | Omit — a layer does not replace a specific stock effect |
| `params` | Omit — layers have no parameters of their own. The knobs control the underlying stock effect, so `op1f_param_get`, `op1f_param_set`, and `op1f_param_heard` return `OP1F_BAD_NAME` for a layer, and LFO pages list the stock effect's knobs |
| `process` | Callback function or `null`. When `null`, the layer still provides a list entry, ride state, saved metadata field, and page, while any audio work is done elsewhere in your pack (such as a [level 6](level-6.md) stage or an effect run via `op1f_rack_run`) |
| `cycles` | `0` or omitted when `process` is `null`; otherwise same as level 8 |
| `reset`, `state_bytes`, `state_align`, `shown` | Same as level 8 |
| `mono` | Same as level 8. `tails` has no effect on a layer; `process` is called on every audio block where the slot plays |

**What `process` receives.** Level 8's `Op1fEffectBlock`, with the following field meanings:

- `on` is `1` when the underlying stock effect ran in this block (enabled), or `0` when it was bypassed. Your `process` callback runs after the stock effect when enabled, and in its place in the signal path when bypassed.
- `values` is `0` (null).
- `fresh` is `1` on the first call after a ride begins (list selection, preset load, `op1f_layer_start`, or boot) and after the underlying stock effect is recreated (switching stock effects or loading another sound).

`op1f_riding` and `op1f_rack_at` work for layers just as for standard effects. `op1f_rack_ready` returns `OP1F_BAD_NAME`, because a layer only runs over a stock slot.

A base earlier than 35 skips an effect with `OP1F_EFFECT_LAYER` as an invalid descriptor and loads the rest of the card. However, a card with a layer references `op1f_layer_1`, so the loader rejects it before reaching that stage.

## An LFO layer

Declare an `lfo` ask on a card of level 8 or later:

```json
"asks": [ { "kind": "lfo", "name": "ufo", "drum": true, "shown": "lfo_ufo_shown" } ]
```

| Recipe field | Table field | Meaning |
| --- | --- | --- |
| `name` | `head.name` | Display name in the LFO list. 1–15 characters from `a`–`z`, `0`–`9`, space, `-`, and `_`. Must not match any stock LFO (`tremolo`, `value`, `random`, `element`, `midi`, `velocity`) or an LFO layer registered by an earlier pack. Effect and LFO lists are separate, but the pack builder rejects reusing the same name for an effect and an LFO layer on the same card |
| `drum` | `head.flags` | `OP1F_LFO_DRUM`: allows drum sounds to ride this LFO layer as well (see below) |
| `shown` | `head.shown` | Called when your custom page enters or leaves the screen. May be `null` |

The descriptor is `Op1fLfo` — just the 28-byte header. An LFO layer has **no audio-thread callback**, except its wave from base 47 (next section). A pack that modifies audio without a wave does so via level 6 stages or, like `lfo`, through its own patch table.

**A label in the list (base 82).** `"label": "v-wob"` shows `v-wob` in the lists of LFOs in place of the name. The tool puts it at the end of the table (52 bytes; the label at +36, behind base 47's wave and cycles, which stay 0 for a layer without a wave). An effect layer's label is the effect's ([level 8](level-8.md#a-label-in-the-lists-base-82)). The label is what the list shows; everything else keeps the name: the saved sound or choice, other packs' lookups, the log's other lines. A label must be 1–15 characters of those the name takes. The base leaves it aside, logs a line and shows the name instead in two cases: the label is not in order, or it matches the text of another row in the same list (a stock row, another pack's name, or a label registered earlier). The pack tool refuses such a label at build time, as far as it can see: the stock rows, and the card's own asks. A table without a label, or a base before 82 (which reads only the bytes it knows), shows the name. The base knows its own rows by their number (`id`), never by the text they show. The log says `lfo: '<name>' of '<pack>' is shown as '<label>' in the lists of LFOs`, or `lfo: the label '<label>' of '<name>' of '<pack>' is left aside: ...`.

## An LFO layer's wave (base 47)

An LFO layer may carry a **wave**: a function in your pack that the base calls on the audio thread once per block. A block is 64 frames, about 1.45 ms. The wave may modulate the four knob values of the slot's effect and the eight parameters of a pack engine, for that block only. The knob itself does not move: the base writes no stored word, and the saved sound stays as the owner left it.

```json
"asks": [ { "kind": "lfo", "name": "sway", "drum": true, "shown": null, "wave": "sway_wave", "cycles": 3000 } ]
```

`wave` and `cycles` must be given together or not at all. `wave` names a function of your pack, at an even address. `cycles` is the most one call takes, 1 to 8,000. The descriptor is `Op1fLfoWave`, 36 bytes: the header, then `wave` at +28 and `cycles` at +32. Without them the descriptor is the 28-byte LFO layer as before. The base reads only what it knows: a descriptor of 36 bytes or more whose `wave` is not 0 carries a wave, and any other descriptor of 28 bytes or more is a plain layer, as on base 46.

```cpp
void sway_wave(Op1fWaveBlock* now);
```

**The block struct** is `Op1fWaveBlock`, 184 bytes at base 47 (read `bytes`: a later base may pass more). It is valid only for the duration of the call: read it and write its values inside the call, and never store a pointer to it.

| Field | Meaning |
| --- | --- |
| `place` | 0 to 7 for a synth slot, 8 to 15 for a drum slot |
| `frames` | Frames in the block, 64 |
| `period` | A 96th of a beat, in samples times 2^18, as in an effect's block |
| `playing` | 1 while the tape plays |
| `fresh` | 1 on the first call after a ride began (a selection, a load, `op1f_layer_start`, a boot), and when the previous call at this slot was not in the instrument's block just before |
| `blocks` | The instrument's blocks since boot. The synth and the drum count separately |
| `on` | 1 when the slot's effect is switched on |
| `effect_count`, `effect_values`, `effect_low`, `effect_high` | The effect's values, in and out, with their ranges. Up to 4 |
| `engine_count`, `engine_values`, `engine_low`, `engine_high` | A pack engine's values, in and out, with their ranges. Up to 8 |

Values beyond the count are not read. The base clamps every written value to its range.

**From base 65 the block is longer.** Every wave is handed `Op1fWaveBlockMore`, 216 bytes: the fields above, then the [more values](more-values.md#moved-by-an-lfo-layers-wave) of the slot's effect and of its pack engine (a synth slot's engine or a drum slot's drum engine that sounds), with their ranges, under the same rules as the knob values. `op1f_more_of_wave(now)` answers the longer block, or 0 on an older base. A wave built for base 47 reads only the first 184 bytes.

**When it is called.** Once per block, for every slot that rides the layer and whose sound the instrument's block is playing now: a synth slot, a drum slot with `OP1F_LFO_DRUM`, never the master bus. The call comes before the slot's effect processes that block, whether the effect is switched on or not (`on` tells which). It does not come for a slot that does not ride the layer, while another sound plays, or while the wave is switched off for exceeding its cost.

**What it modulates.**

- For a pack effect the slot rides, `effect_values` are in the pack's own units and `effect_low`, `effect_high` are its ranges.
- For a stock effect (alone, or under an effect layer), each value is the upper half of the knob's word and the range is that knob's row. `effect_count` is 0 for a block where the base cannot reach the knobs: the effect has already run, or the rows of its type are not in order. When the effect is on and its object was created before the base knew of waves, for a second of the sound's blocks in a row, the log says so once (below).
- For a pack engine on a synth slot, the eight parameters in the engine's own units.
- **Never stock engines, the envelope, or a drum sound's engine:** `engine_count` is 0 there. A pack's drum engine (base 43) counts as a drum sound's engine too.
- **Never the wagons a pack runs itself.** With `fx train`, only the wagon under the lamp is modulated. The other wagons are left alone: the wave never reaches them. They run on `fx train`'s own objects or through `op1f_rack_run`, and a wagon's page shows its value unmodulated.

**A modulation lasts one block.** The next call receives the value as set again. An effect's modulation applies in the same block. **An engine's modulation applies one block late**, about 1.45 ms, because the voices of that block were rendered before the call. It is dropped at once when the wave was not called in the following block, so selecting another LFO restores the value immediately.

**Only changed values are written back.** Writing a value back unchanged counts as no change: a knob left as received keeps its word to the last bit. A changed value goes into the knob's word with its lower 16 bits cleared.

**`fresh`** tells a wave that its counters are stale: restart the wave's phase.

**Cost.** `cycles` is the most one call takes. A call over `OP1F_STAGE_CYCLES_OFF` switches the wave off at once; from base 76 so does the unit's whole sound running out of time when this wave grew the most (bases 75 and earlier: `OP1F_STAGE_OVER_CALLS` calls in one second over both twice `cycles` and `cycles` plus `OP1F_STAGE_CYCLES_SPARE`). Once off, it is never called and modulates nothing until its row is picked again in an LFO list, on any slot, or until PERFS brings it back (up to base 84: or until the next boot). A block is about 580,000 cycles and at most two waves run per block (the synth's and the drum's), so a wave that computes a dozen numbers is cheap and 8,000 is plenty. The cost is not counted in level 6's total, just as an effect's is not.

**The mark.** A card with a wave references `op1f_wave_1` in a word after `op1f_layer_1`; `tools/pack_build.py card` generates it from the recipe. Bases 35 to 46 would treat the 36-byte descriptor as a plain layer and never call the wave, so under those bases the loader skips the pack.

**Notes played since the last call are not passed in.** A wave that needs them subscribes to level 5's notes heard itself and reads its own counter.

The declarations are in the header, section "Base 47: an LFO layer's wave". Where this page and the header disagree, the header is right.

An earlier build of this change, on base 42's sources, was tested on one unit on 2026-11-27 with a test pack, `sway`. The wave was called once per block, about 689 times a second, and only for the sound that played and rode it: with the effect on and off, on a synth sound and on a drum sound. Its modulation was heard on a stock effect (`nitro`) and on a pack engine (`sid`), and seen on a pack effect's page (`crush`). The stored knob values stayed unchanged, and one call far over its cost switched the wave off until its row was picked again. One warning was false: an effect "made before the waves", logged once while a sound's effect was being changed. The base now logs it only after a second of such blocks in a row.

The ranges of the stock effects are not listed here: a wave receives each knob's lowest and highest value in the block (`effect_low`, `effect_high`).

This change on base 44's sources was tested on the same unit the same night, alongside `lfo` 12, `fx train` 18 and thirty more packs, with the same results, and the false warning did not recur. Not yet tested on a unit: `vocoder`, a train with more than one wagon, a reboot with a sound that rides a wave, and a unit with no wave pack on this base.


**The firmware never sees the layer name.** No selection, saved file, or firmware-written list ever contains the LFO layer's name. Saved sounds always retain their underlying stock LFO, while the base's `op1f_lfo` field records the layer.

**Valid slots.** Synth slots `0`–`7`. With `OP1F_LFO_DRUM`, also drum slots `OP1F_PLACE_DRUM` + slot (`8`–`15`) starting in base 37. Never the master bus, which has no LFO.

**Drum sounds and `OP1F_LFO_DRUM`.** The entry appears in the drum LFO list regardless of the flag, because the firmware populates synth and drum LFO lists from the same table. Without the flag — or on bases 35 and 36 — selecting it on a drum sound starts no ride and passes nothing to the firmware, leaving the drum sound's LFO wherever the cursor previously left it. Bases 35 and 36 accept the flag but restrict rides to synth sounds.

**`shown(where, how)`** follows the same contract as an effect's `shown` callback ([level 8](level-8.md), "The page on T3"): `where` is the slot (`0`–`15`), `how` is `OP1F_SHOWN_UP` (OR'd with `OP1F_SHOWN_OFF` while the underlying stock LFO is disabled), and `0` when your page leaves the screen. It is not called while the stock LFO page is shown.

`op1f_riding(card, ask)` returns a bitmask with bit `n` set for slot `n`, just as for effects. Parameter helpers return `OP1F_BAD_NAME`.

**Up to 8 LFO layers** are supported across all loaded packs combined (`OP1F_LFOS_MOST`). Excess or invalid asks are skipped with a log message while the rest of the card loads.

## The helpers

Each helper takes your card, the 0-based index of the ask in your card's ask list (an `effect` ask with `"layer": true`, or an `lfo` ask), and either a slot (`place`) or a page mode (`which`). All three may be called only from your frame callback.

```cpp
int op1f_layer_start(const Op1fCard* card, unsigned ask, unsigned place);
int op1f_layer_end(const Op1fCard* card, unsigned ask, unsigned place);
int op1f_layer_page(const Op1fCard* card, unsigned ask, unsigned which);
```

**`op1f_layer_start`** begins riding the layer on `place` (`0`–`15`, or `OP1F_PLACE_MASTER` for an effect), similar to selecting it from the list, except the slot's current stock effect or LFO is left untouched (nothing is restored or changed). Any other pack effect or layer currently riding that slot ends first. The base writes its metadata field, and `fresh` is set on the next audio block. Use this to restore pack-managed state — for example, a sound saved before the layer existed.

| Return value | Meaning |
| --- | --- |
| `0` | The slot is riding the layer (including if it was already riding it) |
| `OP1F_BAD_NAME` | No matching layer ask on this card, or an invalid slot (the master bus for an LFO, or a drum slot for an LFO without `OP1F_LFO_DRUM` or on bases 35–36) |
| `OP1F_NOT_NOW` | Called outside your frame callback, or a preset load into that slot has not finished notifying the base yet — retry on the next frame |

**`op1f_layer_end`** ends the ride on `place`. The base removes its metadata field and leaves the underlying stock effect or LFO untouched (same type, knobs, and on/off state). Returns `0`, `OP1F_NOT_HERE` (slot is not riding this layer), `OP1F_BAD_NAME`, or `OP1F_NOT_NOW` (called outside your frame callback).

**`op1f_layer_page`** chooses which page T3 (for an effect) or T4 (for an LFO) displays for any slot riding the layer:

- `OP1F_LAYER_PAGE_UNIT`: the stock page of the underlying effect or LFO, as if no layer were active. Every ride starts in this mode.
- `OP1F_LAYER_PAGE_OWN`: your custom page — the document registered with `op1f_page_stand_in` ([level 5](level-5.md)), or the base's blank stand-in page showing the layer's name until you register one.

This setting applies to all slots riding the layer until changed again, and you can switch modes as often as needed. If either page is currently on screen, the switch takes effect the next time the firmware queries which screen to show. While your custom page is active, all keys and knobs go to your input callback first, as on any custom page. While the stock page is active, your input callback receives events as for a card without an active page. Returns `1` on success, or `0` if the ask is not a layer on this card, `which` is invalid, or the call came from outside your frame callback.

`lfo` 12 uses both modes: its four-UFO screen is `OP1F_LAYER_PAGE_OWN`, tapping T4 there switches to the underlying stock LFO page (`OP1F_LAYER_PAGE_UNIT`), and tapping T4 on the stock page (captured by its input callback) switches back to the UFOs (`OP1F_LAYER_PAGE_OWN`). The input callback only records the key event; the frame callback calls `op1f_layer_page`.

## Starting a ride after a load

**Wait a few frames after a sound loads into a slot before calling `op1f_layer_start` — do not call it on the load frame itself.** A ride started on the load frame can be ended by the base one frame later as a sound loaded without the layer (as noted at `op1f_layer_start` in the header). Wait a few frames after the load, call `op1f_layer_start`, and retry on subsequent frames while it returns `OP1F_NOT_NOW`. `lfo` 12 waits 4 frames, then retries once per frame for up to 120 frames.

## The mark

**From base 47, also `op1f_wave_1` for a wave (above).** A card containing an effect ask with `"layer": true` or an `lfo` ask emits `op1f_layer_1` right after its level marker; `tools/pack_build.py card` generates this automatically from the recipe. On bases before 35, the loader skips the pack with `nobody offers the name it needs, op1f_layer_1`. There is no separate marker symbol for drum LFO support: a pack that requires drum rides can check the return value of `op1f_layer_start` (`OP1F_BAD_NAME` on bases 35–36), and selecting the entry in the drum LFO list does nothing on those bases.

## The lines the base writes

Slots are logged as `synth 1`–`synth 8`, `drum 1`–`drum 8`, and `the master`.

| Tag | Line prefix | Meaning |
| --- | --- | --- |
| `op1f_effects` | `effect: '<name>' of '<pack>' stands on the unit's own effect, a layer, entry <n> of the lists, <c> cycles a block declared` | Effect layer registered in the lists (logged once per boot) |
| `op1f_effects` | `effect: <place> rides '<name>'`, `effect: <place> rides nothing now: ...` | Same as standard effects ([level 8](level-8.md), "The lines the base writes") |
| `op1f_lfos` | `lfo: '<name>' of '<pack>' is a layer of the lists of LFOs, entry <n>, the drum's too` | LFO layer registered in the lists (logged once per boot); `the drum's too` appears when `OP1F_LFO_DRUM` is set |
| `op1f_lfos` | `..., a wave of <c> cycles a block declared` | Appended to the line above for a layer with a wave (base 47) |
| `op1f_lfos` | `lfo: the wave of '<name>' is switched off until its row is picked or PERFS brings it back: <n> cycles in one call, <c> declared` | One call over `OP1F_STAGE_CYCLES_OFF` (base 47). From base 76 the other form reads `the sound ran out of time and it grew or took the most, <m> cycles a block in blocks over, <b> before` (bases 47 to 75: `<n> calls in one second over twice its cost and its allowance, the most <m> cycles, <c> declared`) |
| `op1f_lfos` | `lfo: the wave of '<name>' this period: <n> call(s), <m> cycles at most, <a> on average, <o> over` | Periodic timing summary of a wave (base 47) |
| `op1f_effects` | `effect: a wave rides <place>, whose effect was made before the waves: its knobs are out of reach until it is made anew` | Warning (base 47): that effect object was created before the base knew of waves, so the wave gets none of its knobs until the firmware creates it again. Logged once, and only after a full second of the sound's blocks in a row with the effect on and that object in place: while the firmware changes a sound's effect, a block or two like that can come and go without a line |
| `op1f_effects` | `effect: a wave is handed no knob of <type>: its knob rows are not in order (<lo>..<hi>, <lo>..<hi>, <lo>..<hi>, <lo>..<hi>)` | Warning (base 47): the base reads the first four knobs of each effect type from the firmware's knob rows and found them out of order, so that type's wave gets `effect_count` 0 |
| `op1f_lfos` | `lfo: <place> rides '<name>'` | Layer selected, started via helper, or restored at boot on that slot |
| `op1f_lfos` | `lfo: <place> rides nothing now: ...` | Ride ended: another LFO was selected, a sound without the layer was loaded, the referenced layer is missing, or the drum slot does not accept that layer |
| `op1f_lfos` | `lfo: <place> rides '<name>', whose pack is not here: the sound plays its own LFO` | Warning: a loaded sound references a layer whose pack is not installed |
| `op1f_lfos` | `lfo: the unit's list of LFOs could not be read ...` | Warning: no LFO layers were registered on this boot |
| `op1f_cards` | `cards: '<pack>' asks for an LFO layer (its ask <n>) that is left aside: ...` | Skipped ask: invalid descriptor (28 bytes or more; with a wave, `its wave does not lie in its pack on an even address` or `its wave's cost is not between 1 and 8000 cycles a call`), invalid name, unknown flag, or limit reached |
| `op1f_cards` | `page: '<pack>' stands in for the LFO's page of <place>, its document at <address>` | Your custom page was displayed on T4 |

## Limits, in one place

| | |
| --- | --- |
| Effect layers | Counted toward the 128-effect total across all packs (same as level 8) |
| LFO layers | 8 across all packs combined |
| Card level | Level 8 or later required for an `lfo` ask |
| Valid slots (effect layer) | All 8 synth sounds, all 8 drum sounds, and the master bus |
| Valid slots (LFO layer) | All 8 synth sounds; all 8 drum sounds with `OP1F_LFO_DRUM` from base 37 |
| Knobs / parameters | None owned by the layer; knobs belong to the underlying stock effect or LFO |
| LFO layer audio processing | No audio-thread callback via the ask, except its wave from base 47 |
| LFO descriptor size | 28 bytes or more; a wave at 36 or more when `wave` is not 0, otherwise a plain layer |
| Wave cost | 1 to 8,000 cycles per call, declared; switched off when exceeded, until its row is picked again or PERFS brings it back |
| What a wave modulates | An effect's four knob values and a pack engine's eight parameters, for one block. Never stock engines, the envelope, or a stored knob word |
| Engine modulation latency | One block late |
| With `fx train` | Only the wagon under the lamp is modulated, never the other wagons |
| Helper calling context | Frame callback only |
| Starting a ride after load | Wait a few frames after load; retry on `OP1F_NOT_NOW` |
| Marker symbols | `op1f_layer_1` (base 35 or later); `op1f_wave_1` for a wave (base 47 or later) |

Base 35 was tested on an OP-1 Field with a test pack running an effect layer on the master bus and a synth sound, and an LFO layer on a synth sound, covering list selection, page switching, and reboot persistence. Base 37 was tested with the same test pack on drum effect and LFO lists, and with `lfo` 12 running `ufo` on both synth and drum sounds alongside other packs. No example pack in this repository uses layers yet. For waves, see [their section](#an-lfo-layers-wave-base-47).
