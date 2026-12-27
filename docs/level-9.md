# Level 9: custom synth engines

Level 9 lets your pack register a synth engine in the OP-1 Field's built-in engine list. Select it with **shift** + **T1** on a synth patch, just like `fm` or `string`. Keyboard notes play your engine, T1 opens its page, the four knobs adjust parameters 1–4 (and **shift** + knobs adjust 5–8), LFOs modulate them, and saving a patch preserves it. An engine can also bundle preset patches, which appear in the sound browser under a folder named after the engine—all without your pack patching the firmware directly.

The API definitions are in `module/build_r6e_card.h`. If this document and the header disagree, the header is authoritative.

## The two examples: `pluck` and `fold`

[`pluck`](../examples/pluck/README.md) is a plucked string synth. Each voice uses a short delay line excited by a noise burst whose loudness and brightness scale with velocity. It exposes eight parameters (using the knobs both with and without shift) and allocates 16 KiB of working memory per voice.

[`fold`](../examples/fold/README.md) folds a sine wave over itself for a hollow, buzzy tone with subtle left/right asymmetry. It renders two channels, exposes four parameters, and requires no working memory.

To try them, place `base.pack`, `pluck.pack`, and `fold.pack` in `packs`:

- On a synth patch, hold **shift** + **T1**. The list is sorted alphabetically, so `fold` appears right after `fm` and `pluck` right after `phase`. Select one and play.
- Press **T1** to view its page, showing live parameter values in the knob colors.
- Reboot once, then open the sound browser as usual. A `pluck` folder contains `nylon` and `harp`, and a `fold` folder contains `hollow` and `buzz`, provided the device had enough preset slots available (see below).

## The ask

A card that adds an engine targets level 9 or later and includes one `engine` ask per engine. Its generated source references the capability symbol `op1f_level_9` (for a level 9 card), so on an older base the loader skips the pack and logs the missing symbol. The pack tool generates the descriptor table from the recipe and rejects configurations the base would ignore. Here is `pluck`'s ask, with six of its eight parameters omitted:

```json
"asks": [
  {
    "kind": "engine", "name": "pluck", "stereo": false,
    "cycles": 33000, "voice_bytes": 16384, "voice_align": 32,
    "render": "pluck_render", "reset": "pluck_reset", "shown": "pluck_shown",
    "params": [
      {"name": "tone", "low": 0, "high": 100, "start": 60},
      {"name": "decay", "low": 0, "high": 100, "start": 70},
      ...
    ],
    "sounds": [
      {"name": "nylon", "file": "nylon.json"},
      {"name": "harp", "file": "harp.json"}
    ]
  }
]
```

The tool generates an `Op1fEngine` struct:

| In the recipe | In the table | Description |
| --- | --- | --- |
| `name` | `head.name` | Display name in the engine list and sound browser folder. 1 to 15 characters from `a`-`z`, `0`-`9`, space, `-`, and `_` |
| `stereo` | `head.flags` | `OP1F_ENGINE_STEREO`: engine renders two interleaved channels (see below) |
| `input` | `head.flags` | Base 85: `OP1F_ENGINE_INPUT`, an [input engine](#an-input-engine-base-85) on the unit's amp: the live input once a block, no notes |
| `shown` | `head.shown` | Callback invoked when the page enters or leaves the screen. May be null |
| `cycles` | `cycles` | Maximum CPU cycles per `render` call for one voice, 1 to 40,000 |
| `voice_bytes`, `voice_align` | `voice_bytes`, `voice_align` | Working memory per voice, 0 to 1 MiB, and alignment (power of two from 4 to 4,096) |
| `render` | `render` | DSP callback rendering one block for a single voice on the audio thread |
| `reset` | `reset` | Clears a single voice's memory on the display thread. May be null |
| `params` | `count`, `params` | 1 to 8 parameters, in the same format as [level 8](level-8.md) effects |
| `sounds` | `sounds`, `sound` | 0 to 32 bundled presets, each a JSON file next to the recipe (see below) |

From base 65 an engine may declare up to 64 values beside its eight parameters (`more`), kept with the sound, handed to `render` every block and moved by LFO layers' waves: [more values](more-values.md) tells their recipe and their limits.

**Name constraints.** The name cannot match any built-in engine (`amp`, `cluster`, `digital`, `dimension`, `dna`, `dr.wave`, `drwave`, `dsynth`, `fm`, `phase`, `pulse`, `string`, `vocoder`, `voltage`), nor `sampler` or `fazer`. **If two packs register the same name, the pack whose filename sorts earlier keeps it**, and the later ask is ignored with a log message. Up to 128 pack engines can be registered in total; the 129th and beyond are ignored. (Prior to base 46, the limit was 8.)

**List order.** The firmware sorts the engine list alphabetically, placing pack engines alongside built-in ones. In the engine list, a pack engine's row has no presets listed under it (its presets live in the sound browser; see below). Stepping sequentially from preset to preset skips any engine row without sub-entries—including built-in `fm` and `phase` as well as pack engines—so browse the engine list by name. Once selected, the patch adopts your engine's name, just like `fm`. Reopening the list on that patch highlights your engine's row.

**Synth only.** Level 9 applies strictly to synth patches; drum patches use a different architecture. Starting in base 43, packs can add a [drum engine](drum-engine.md) to the drum engine list instead (riding on the drum sampler with a custom page rather than custom audio synthesis).

**A label in the list (base 82).** `"label": "v-op4"` shows `v-op4` in the engine list in place of the name. The tool puts it at the end of the table (308 bytes; the label at +292). The label is what the list shows; everything else keeps the name: the saved sound or choice, other packs' lookups, the log's other lines. A label must be 1–15 characters of those the name takes. The base leaves it aside, logs a line and shows the name instead in two cases: the label is not in order, or it matches the text of another row in the same list (a stock row, another pack's name, or a label registered earlier). The pack tool refuses such a label at build time, as far as it can see: the stock rows, and the card's own asks. A table without a label, or a base before 82 (which reads only the bytes it knows), shows the name. The base knows its own rows by their number (`id`), never by the text they show. The log's registration line ends `, shown as '<label>'`. A refused label gets its own line: `engine: the label '<label>' of '<name>' of '<pack>' is left aside: ...`.

## What the unit keeps doing

Your engine only renders one voice's audio block from its parameters and pitch. The firmware handles voice allocation, voice stealing (for a 7th note), play modes, glide/portamento, the ADSR envelope, velocity gain scaling, panning, and voice mixing before and after your callback. **Do not apply the envelope, velocity amplitude scaling, panning, or voice mix inside `render`**—the firmware applies them afterward, so applying them yourself doubles them. Using velocity to shape timbre is up to you (`pluck` excites the string more brightly at higher velocities). Built-in effects and LFOs work on your patch just like on any stock engine.

Note-on and note-off events do not invoke separate callbacks; they are reported in the `events` bitmask on that voice's next `render` call.

## What `render` is handed

`render` runs on the audio thread once per block for each active voice, sequentially—never concurrently for two voices. It receives an `Op1fVoiceBlock`:

| Field | Description |
| --- | --- |
| `bytes` | Struct size: 52 at level 9. Newer bases may pass a larger struct, so only read fields you know |
| `slot` | Active synth slot, `0` to `7` |
| `voice` | Voice index, `0` to `5` |
| `frames` | `128` |
| `rate` | Sample rate in Hz: `88,200` |
| `out` | Output buffer that `render` must fill completely: `frames` signed 32-bit Q1.31 samples (`-2^31` to `2^31 - 1`). With `OP1F_ENGINE_STEREO`, `2 × frames` interleaved samples (left, right, left, right) |
| `values` | Array of `count` parameter values in your declared ranges, incorporating knobs, LFOs, MIDI, and the random key for this block |
| `step` | Phase increment per sample at the note's frequency, where `2^32` equals one full cycle. Includes glide and pitch bend; constant for the block. A4 (440 Hz) with no bend is `21,426,141` |
| `velocity` | Note velocity from `0` (softest) to about `0x7f000000` (hardest): MIDI velocity `0`–`127` in the top byte |
| `events` | Bitmask of events since this voice's previous block (see below) |
| `period` | Duration of 1/96 of a beat in frames at 44,100 Hz, scaled by 2^18 (same as [level 6](level-6.md)) |
| `playing` | Non-zero while tape playback is running |
| `state` | Pointer to this voice's working memory, or `0` if `voice_bytes` is 0 |

The block struct is valid only for the duration of the call. Never store pointers to the struct or `out`.

**`events`** bits can be combined (a very short note sets both `BEGINS` and `ENDS` in the same block):

| Bit | Meaning |
| --- | --- |
| `OP1F_VOICE_BEGINS` | A note started on this voice |
| `OP1F_VOICE_ENDS` | The key was released. The firmware's release envelope continues and `render` keeps being called until the envelope finishes |
| `OP1F_VOICE_FRESH` | The voice was just handed to your engine (engine selected, patch loaded, slot switched, or boot). Discard any prior voice state |

A voice can be rendered before `OP1F_VOICE_BEGINS` arrives (for example, when a note began just before your engine was selected). **Render silence until `OP1F_VOICE_BEGINS` arrives.** `pluck` guards this with a flag:

```cpp
if (now->events & (u32)OP1F_VOICE_FRESH) {           // handed anew: what it held is not this note's (the reset cleared the line)
    v->burst = 0;
    v->sounding = 0;
    ...
}
...
if (!v->sounding) {                                   // nothing plucked yet: silence, and the line left as it is
    for (u32 k = 0; k < (u32)FRAMES; ++k) out[k] = 0;
    return;
}
```

**Audio-thread rules are stricter than level 6.** `render` must not block, allocate memory, log, call firmware functions, or call *any* base helper—not even `op1f_mask`. Avoid non-power-of-two integer division, 64-bit multiplication, and floating-point arithmetic. Stack usage is capped at 1 KiB (`OP1F_STAGE_STACK_MOST`) including callees. Write every sample of `out` on every call. Share state with your frame function only through single-word variables.

**Sequential voice execution** means per-voice state stored in your pack's static data needs no locking or interrupt masking. `fold` stores its two phase accumulators per voice in static data and requests no working memory.

## The cost you declare

`"cycles"` declares the worst-case CPU cycle count for one voice's `render` call, from 1 to 40,000 (`OP1F_ENGINE_CYCLES_MOST`). Because up to six voices can sound simultaneously, actual per-block CPU load can reach six times this value. Engine cycles are not counted against the level 6 stage budget, because your engine replaces a built-in engine of comparable cost.

The base times every `render` call (including any interrupts serviced during the call), and from base 76 disables nothing for what it declares. **Your engine is disabled until the owner brings it back with the red knob on PERFS** (base 84 and earlier: until the next reboot) only when the unit's whole sound runs out of time and your engine grew the most (eight audio blocks within 512 over 90 % of the block's time: the part whose measured cost rose the most against the blocks before goes, or the heaviest when none rose; [level 6](level-6.md#a-sound-stage)), or if any single render exceeds 120,000 cycles (`OP1F_ENGINE_OFF`). Bases 75 and earlier also disabled it when eight renders within one second exceeded both `2 × cycles` and `cycles + 20,000`. Once disabled, its patches output silence, T1 displays `switched off`, the base logs the reason, and the red box names its pack. Periodically, the base logs render count, peak cycles, average cycles, and overrun count.

**Declare from peak cycles, not average.** The first version of `pluck` declared 24,000 cycles; on hardware it averaged ~18,000 per render but peaked at 29,415, logging 245 overruns across 32 of 40 reporting periods (it was not disabled: it stayed below `2 × cycles`, the rule of bases 75 and earlier). The current recipe declares 33,000: the measured peak plus ~11% headroom, rounded up to the nearest thousand. `fold` was adjusted the same way from 16,000 to 25,000 after peaking at 22,235 cycles. Take your peak with a computer holding the unit's USB audio open: many owners play that way, and it adds 15,000 to 30,000 cycles to the peak the base logs (measured by hooligan333 on several engines and effects). Measured with the computer's audio closed, your peak comes out that much lower.

## Working memory

`voice_bytes` specifies the working memory required per voice, up to 1 MiB (`OP1F_ENGINE_VOICE_MOST`). On the first frame, the base allocates six blocks—one per voice—from the level 6 working-memory pool within its limits (the six count as one allocation request). They are zeroed and never freed. **If allocation fails**, patches using your engine output silence, the base logs the reason, and T1 displays `no room`.

Tables shared across all voices (such as wavetables) do not belong in per-voice memory. Store them in your pack's static data or request them with a [level 6](level-6.md) memory ask.

`reset(slot, voice, state)` is optional. The base calls it on the display thread on the frame after a voice is handed to your engine, before that voice's next `render`, and the voice stays silent until `reset` returns. **Use `reset` to clear large per-voice buffers**, such as a string's delay line (`pluck` clears its 16 KiB buffer here). Without `reset`, `OP1F_VOICE_FRESH` is set on the voice's next block and rendering begins immediately.

## Your engine's own sounds

An engine can bundle up to 32 presets, each stored as a JSON file next to the recipe and identified by `name` (1 to 23 characters using the same character set as engine names, unique within the engine). The base writes them into the device's sound library at `user/synth_presets/<engine>/<sound>.json`, and **the folder appears after the next reboot**. A file already there is never written over, and a folder that was there before gets only the presets it is missing (base 86; see the installation rules below).

Each preset is a single JSON object matching the firmware's synth preset format, with `"type": "dsynth"`, `"knobs"` containing eight integers from `0` to `32767`, and only standard preset fields (from base 89 also [the base's own](#a-sound-with-an-effect-an-lfo-layer-or-more-values-base-89)), at most 2,048 bytes in size. If `"op1f_engine"` is missing, the base inserts it with your engine's name at the top level. Here is `pluck`'s `nylon`:

```json
{"op1f_engine": "pluck", "adsr": [64, 9600, 0, 9000, 4000, 4800, 18432, 23909], "fx_active": false, "fx_params": [10000, 12000, 8000, 16000, 0, 0, 0, 0], "fx_type": "delay", "knobs": [14745, 23592, 18021, 6553, 13106, 1638, 0, 26213], "lfo_active": false, "lfo_params": [9280, 32606, 1296, 9200, 0, 0, 0, 0], "lfo_type": "value", "name": "nylon", "octave": 0, "synth_version": 3, "type": "dsynth"}
```

`knobs` holds raw firmware knob values: `0` maps to your parameter's `low` and `32767` maps to `high`. For example, `pluck`'s `tone` at 45 (out of 0–100) is `14745`.

**`adsr` holds the amplitude envelope and four additional synth settings** as eight integers. The firmware rejects any preset with an out-of-range value (logging `invalid json patch` and leaving the current patch unchanged), so keep every element within bounds:

| Index | Field | Range | Notes |
| --- | --- | --- | --- |
| 0 | attack | 64 to 16320 | Higher is slower; linear ramp: 64 is instant, 4096 ~20 ms, 8192 ~0.25 s, 12288 ~4 s, 16320 ~13 s |
| 1 | decay | 64 to 16320 | Higher is longer. At sustain 0, fades by 60 dB after 0.1 s at 64, 0.6 s at 4096, 1.4 s at 8192, 3.7 s at 12288, and ~23 s at 16320 |
| 2 | sustain | 0 to 32767 | Level held while a key stays down. 0 terminates the voice even while the key is held |
| 3 | release | 64 to 16320 | **Higher is shorter** (the decay scale inverted): 64 fades over ~24 s, 4096 ~3.6 s, 8192 ~1.4 s, 12288 ~0.6 s, 15040 ~0.2 s, 16320 a few hundredths of a second |
| 4 | play mode | 2048 to 14336 | Value divided by 4096: 0 poly, 1 mono, 2 legato, 3 unison (`4000` is poly) |
| 5 | portamento | 64 to 16448 | Glide time between notes. Up to 4800 (used in the examples): no measurable glide; 8192 ~35 ms/octave, 12288 ~0.2 s, 16448 >1 s |
| 6 | bend range | 2048 to 18432 | Value divided by 4096: 0 = 1 semitone, 1 = 2, 2 = 4, 3 = 7, 4 = 1 octave |
| 7 | volume | 3276 to 32767 | Linear patch output gain (halving drops 6 dB). Built-in patches typically use ~12600 to 32767 |

The firmware applies the release envelope to your engine's output after key-up, on top of whatever your engine does upon receiving `OP1F_VOICE_ENDS`. A voice remains active—and `render` continues to run—until the release completes, so a long release keeps all six voices busy long after keys are released. If your engine damps notes internally, give the preset a release only slightly longer than that decay time.

Use `volume` to match your engine's loudness to built-in patches: `pluck`'s presets use `23909`, while the louder `fold` engine uses `4000`.

### A sound with an effect, an LFO layer or more values (base 89)

A sound the owner saves keeps the pack effect, the LFO layer and the [more values](more-values.md) it plays with, in members of the base's own. From base 89, a bundled preset may hold the same three members. Here is a preset that opens with a pack's effect `smear` on, in an engine `bloom` with two more values:

```json
{"op1f_engine": "bloom", "type": "dsynth", "name": "glass pad", "knobs": [16384, 20000, 9000, 16384, 16384, 16384, 16384, 16384], "adsr": [64, 8192, 32767, 9000, 4000, 4800, 18432, 23909], "fx_type": "delay", "fx_active": false, "fx_params": [6553, 9830, 13107, 16384, 0, 0, 0, 0], "lfo_type": "value", "lfo_active": false, "lfo_params": [9280, 32606, 1296, 9200, 0, 0, 0, 0], "octave": 0, "synth_version": 3, "op1f_effect": {"name": "smear", "on": 1}, "op1f_more": {"engine": {"name": "bloom", "values": [50, 0]}, "effect": {"name": "smear", "values": [12]}}}
```

| Member | Holds |
| --- | --- |
| `op1f_effect` | `{"name": "<effect>", "on": 1}`: a pack's effect, on (`1`) or off (`0`). `fx_type` names the stock effect it stands on (its `rides`), `fx_params` holds its four knob values, and `fx_active` is `false`. For an [effect layer](layers.md), leave `"on"` out; `fx_type`, `fx_params` and `fx_active` are then the stock effect's under it |
| `op1f_lfo` | `{"name": "<layer>"}`: an LFO layer. `lfo_type`, `lfo_params` and `lfo_active` are the stock LFO's under it |
| `op1f_more` | `{"engine": {"name", "values"}, "effect": {"name", "values"}}`, one part or both: the more values in your own units, in the order of the table. One part may also hold `"lfo"`, the number of the more value the sound's own LFO moves |

- **The effect may be another pack's.** The base does not look the name up when it writes the preset. While that pack is away the sound plays dry, and the effect is back when the pack is, as with a sound the owner saved.
- **What the pack tool checks.** The shape of the three members, and that `fx_active` is off under an effect with a switch. When the effect is in the same card, also that `fx_type` is the effect it stands on; and for the engine's own more values and those of an effect in the card, that there are no more of them than the table has and that each is in its range.
- **On an older base.** A base before 89 refuses the three members. It then writes none of that engine's presets, with a line in the log, and the engine and the rest of the pack work as before. The presets are written at the first start with base 89. The pack tool adds no mark for this.
- **Presets already on a unit are never written over.** To give an existing preset an effect, ship it under a new name.

**Installation rules:**

- Written once per pack version. The base tracks which version's presets it wrote in a small state file. If the user deletes a preset or folder, it stays deleted at every later start, and is only recreated, once, when another version of the pack is installed.
- **Only installed if space remains for all bundled presets plus 20 spare user slots.** The OP-1 Field holds 500 user presets total across synth and drum (100 when set to classic content) and refuses further saves with "full". The base counts existing presets first, and of yours only those the folder is missing; if space is insufficient, it writes none, logs a warning, and rechecks on the next boot. Installation is all-or-nothing. From base 48, when a pack has replaced the firmware's check that runs before a preset is added (so that the unit accepts more), the base asks that check instead: if it accepts one more, all bundled presets are installed, with no 20 spare slots kept; if not, none are.
- Never overwrites existing files.
- **A folder of that name the base did not make** (an older pack's, or the user's), from base 86: it gets the presets it is missing, once per pack version, and is never left out of the sound browser. With nothing in it, it counts as the base's own. Bases 85 and earlier wrote nothing into such a folder.
- The base never deletes files from disk.
- **When the pack is taken off** (from base 53), the sound browser leaves the engine's folder out while the engine is not on the unit, as long as every preset in it is one the base wrote. Nothing is deleted or moved, the presets still count toward the 500, and the folder is back at the first start with the pack on again. A preset the user saved or copied into that folder keeps the folder in the list. The base knows its own presets by a record in `user/pf/.sounds-<engine>` (each file's name, size and CRC-32), made once a version's presets are in the folder, or at the first start with base 53 for a folder an older base wrote. When it makes that first record, the presets already in the folder that name the engine (`"op1f_engine": "<engine>"`) count as the base's too, so that the presets of an earlier version of your pack do not keep the folder listed; a preset added after that keeps it listed. A folder whose pack was taken off before base 53 stays in the list until the pack is back on once.

**Keep your preset list short.** Every bundled preset uses one of the user's 500 slots; the examples bundle two each.

## A sound saved with your engine

The firmware saves patches using your engine as `dsynth` patches (with all eight knobs inside `dsynth`'s ranges), and the base adds `"op1f_engine"` with your engine's name at the top level. Consequently:

- **With open-field and your pack installed**, loading the patch restores your engine.
- **With open-field installed but your pack absent**, the patch outputs silence. T1 shows a placeholder page with your engine's name at the top and `'pluck' is not on this unit` underneath in the built-in font, and the base logs this once per boot. Nothing is lost; reinstalling your pack restores playback.
- **On stock firmware** (or when holding the help key at power-on), the patch plays the built-in `dsynth` engine with its knobs in their saved positions.

Patch data is never reset in either case.

## The page on T1, the knobs, the LFOs

While a synth patch using your engine is on its engine page (T1), **your page stands in for the built-in page**, just like a sequencer page at [level 5](level-5.md) or an effect page at [level 8](level-8.md). Until you call `op1f_page_stand_in(card, ask, document)`, the base shows a blank page with your engine's name. `pluck` and `fold` request the blank page (`document = 0`) and draw onto `canvas`:

```cpp
if (!page.stood) {                                    // the base's blank page, to paint on
    if (op1f_page_stand_in(&op1f_card_pluck, ASK, 0)) page.stood = 1;
    ...
}
u32 how = shown_how, where = shown_where;
if (now->page == &op1f_card_pluck && now->canvas != 0 && (how & (u32)OP1F_SHOWN_UP)) paint(now->canvas, where, how);
```

**`shown(where, how)`** reports which synth slot's page is visible (`where`, `0` to `7`), with `OP1F_SHOWN_UP`, optionally ORed with `OP1F_SHOWN_OFF` while your engine is disabled for cycle overruns, or `0` when the page leaves the screen.

**Knobs.** Parameters 1–4 map to the four knobs (**blue**, **second**, **third**, **red**), and parameters 5–8 map to the same knobs with **shift** held. Keys and knobs go to your input function first, and unhandled inputs pass through to the firmware to update your parameters. The base maps each knob's full travel bidirectionally onto your parameter range, while step sizes and LFO scaling follow `dsynth`.

**LFOs.** Built-in LFOs, MIDI, and the random key modulate your parameters just like `dsynth` knobs, and LFO pages display your parameter names. To show live modulated values on your page, use [level 10](level-10.md).

If the base disables your engine (out of memory or cycle overruns), its fallback page displays `no room` or `switched off` below the title. `pluck` and `fold` also render `switched off` themselves when `OP1F_SHOWN_OFF` is set.

## The helpers

Level 9 adds no new helpers. The level 8 parameter helpers work identically for synth engines, using the synth slot (`0` to `7`) as `place`:

| Helper | Description | Callable from |
| --- | --- | --- |
| `op1f_param_get(card, ask, slot, index, &out)` | Reads parameter `index` on synth `slot` (unmodulated knob setting, in your units). Returns `OP1F_NOT_HERE` if that slot is not running your engine | Frame and input functions |
| `op1f_param_set(card, ask, slot, index, value)` | Sets parameter `index` (clamped to range) as if turned by the knob; audible on the next block and persisted on save | Frame function |
| `op1f_riding(card, ask)` | Returns a bitmask of synth slots currently running your engine: bit `n` for slot `n` | Frame and input functions |

[Level 10](level-10.md)'s `op1f_param_heard` also works for engines.

Starting in base 39, a synth patch running your engine can receive a lifted tape clip into its sample buffer (like the sampler), and your engine can read any patch's sample buffer; see [your engine's sample](sample.md).

## Two engines

Multiple engine packs can be assigned to different synth slots simultaneously. The unit plays one synth patch at a time, so without extra sounds only one engine renders at a time; switching patches hands the voices to the newly active engine with `OP1F_VOICE_FRESH`. Each engine has its own per-voice working memory.

**Your engine as an extra sound (base 59).** A pack may play a sound on your engine beside the one the unit is on ([extra sounds](base.md#base-59-extra-sounds)). Each extra that plays your engine gets a set of voice memory of its own, the size of the unit's, asked by the base: within a second of the first join for the engines the synth's sounds are on then, else at the first note that extra is given on your engine. That note is refused with `OP1F_EXTRA_WHY_NOT_READY`, and the notes from a moment later on play; when the unit cannot give the memory, the notes are refused with `OP1F_EXTRA_WHY_PACK_ENGINE`. As the only sound on your engine, an extra needs nothing from you. To sound on several sounds at once (the unit's sound and an extra, or both extras) your pack says so from its frame function with `op1f_extra_engine_twice(card, name)`, a weak name like the rest of the part, called every frame until it answers 1; without it such a note is refused, or the extra let go (`OP1F_EXTRA_WHY_TWICE`). Call it only when a note's whole state lives in the voice memory `render` is handed, nothing in statics kept by voice number, which the two sounds would share. `pluck` calls it; `fold` keeps phases in statics by voice number and does not.

**Zero overhead when unused:** if no engine pack is installed and no patch references one, level 9 adds zero instructions to the audio path and logs a single startup line.

## An input engine (base 85)

An engine whose ask says `"input": true` is an **input engine**: it plays the live input, not notes. It rides the unit's amp engine (its catalog row `amp`) in place of `dsynth`, and the unit's amp path calls `render` once a block, whatever the keys do, with no envelope; what `render` leaves plays through the sound's effect, its LFO and anything on the slot, as the amp's sound does. Use it for a tool that works on what comes in: a channel strip for recording, a guitar amp, a vocal chain.

What `render` is handed:

| Field | An input engine gets |
| --- | --- |
| `voice` | 0, always |
| `frames`, `rate` | 64 (`OP1F_INPUT_FRAMES`), 44,100 (`OP1F_INPUT_RATE`) |
| `out` | the input block itself, from the source the unit's input page picks (mic, line in, USB, radio): 2 × 64 words, left and right in turn, Q1.31. Read it, then write the sound over it, every word; two channels always |
| `step`, `velocity` | 0: there is no note |
| `events` | `OP1F_VOICE_FRESH` when the engine was just handed the sound, else 0 |
| `state` | `voice_bytes` of working memory, given once (not once per voice) |

`cycles` is the cost of that one call a block. The engine's own sounds are `"type": "amp"` sounds. T1 shows the engine's page standing in on the unit's amp page (screen 25); the amp page turns knob words 1 to 4 (shift turns them in finer steps), so values 5 to 8 move only by the LFOs and by the pack's own page (`op1f_param_set`). The engine list and the sound list show it as any engine.

The pack tool adds the mark `op1f_input_engines_1` to the card's needs, so a base before 85 (which would play the engine as a keyed engine on `dsynth`) leaves the pack out instead of playing it wrong. A sound that names an input engine whose pack is not on the unit plays as the unit's amp. When no slot rides an input engine, the base adds nothing to the amp path: TE's amp plays as before.

How it works, for the record: when the unit builds an amp engine for the synth slot shown and that slot rides an input engine, the base points the unit's voice object 0 at a copy of the amp engine's table whose render is the base's; that render calls the pack's `render` for the slot that rides the engine and falls back to TE's amp render for any other slot. No firmware place is taken, so input engines from several packs coexist.

## The lines the base writes

Synth slots are formatted as `synth 1`–`synth 8`. The log tag is `op1f_engines`.

| Line prefix | Meaning |
| --- | --- |
| `engine: none registered and no sound names one: level 9 is at rest` | Logged once at boot when no engine pack is installed and no patch references one |
| `engine: '<name>' of '<pack>' rides dsynth, entry <n> of the engine list, <c> cycles a voice declared, <b> bytes a voice` | Engine registered in the list (once per boot; from base 46, logged individually for the first 16 engines) |
| `engine: <n> more ride dsynth, entries <a> to <b> of the engine list, from '<name>' to '<name>': not said one by one` | Summary line for engines beyond the 16th so startup logs do not overflow the log buffer. Each engine's memory line (`memory: the six voices of '<name>' is given ...`) still names it |
| `engine: '<name>' of '<pack>' is left aside: ...` | Registration rejected: invalid name, cycle budget, or table, or already at the 128-engine limit (from base 46; limit was 8 previously) |
| `engine: the knob rows of dsynth: ...` | The eight `dsynth` knob ranges mapped onto engine parameters (logged once per boot) |
| `engine: '<name>' value <n> '<value>' stands at <v>: the knob row of dsynth has no span` | Underlying `dsynth` knob has zero span, so parameter stays fixed at `start` |
| `engine: '<name>' has <bytes> bytes for its six voices at ...` | Per-voice working memory allocated (from base 46, logged for the first 16 engines) |
| `engine: '<name>' has no room for its six voices: ...` | Working memory allocation failed and why; patches output silence |
| `engine: synth <n> rides '<name>'` | Engine selected on `synth <n>`, or restored there at boot |
| `engine: synth <n> rides nothing now: ...` | Engine detached: another engine was selected, a patch without it was loaded, or the firmware initialized a different engine |
| `engine: synth <n> names '<name>', which is not on this unit: it is silent` | Saved patch references an uninstalled engine pack |
| `engine: '<name>' this period: ...` | Periodic timing summary (rate-limited): render count, peak cycles, average cycles, and overrun count |
| `engine: '<name>' is switched off until PERFS brings it back: ...` | One render over 120,000 cycles, or (base 76) the guard chose it when the unit's sound ran out of time (bases 75 and earlier: overruns in one second) |
| `engine: the unit holds <n> user sound(s) of the <m> it takes, synth and drum together` | Current user preset count at boot when at least one engine is registered |
| `engine: '<name>' writes its <n> sound(s): the unit holds ...` | Sufficient preset slots available; installing bundled presets |
| `engine: '<name>' writes no sounds: the unit holds ...` | Warning: installing bundled presets would leave fewer than 20 spare slots; rechecked at next boot |
| `engine: the unit holds <n> user sound(s), synth and drum together, and the check before a sound is added is a pack's` | Base 48: current user preset count at boot when a pack has replaced the firmware's check |
| `engine: '<name>' writes its <n> sound(s): ... the check before a sound is added is a pack's, which takes more` | Base 48: that check accepts one more; installing bundled presets |
| `engine: '<name>' writes no sounds: ... the check before a sound is added is a pack's, which takes no more` | Base 48: warning: that check refuses; rechecked at next boot |
| `engine: '<name>' writes no sounds: ...` | Preset installation skipped for another reason (invalid preset file, or write error) |
| `engine: user/pf/.engines holds <n> line(s) the base cannot read, passed over: ...` | Warning: the base's list of the engines whose presets it wrote is damaged there. The other lines count (base 86; earlier bases read nothing after the first such line). An engine whose own line was lost gets its missing presets written once more |
| `engine: user/pf/.engines could not be written (<n>): ...` | Base 86: warning: three tries failed. Tried again at the next boot; until then an engine whose folder the base has not made gets no presets, the others go on |
| `engine: '<name>' wrote <n> sound(s) into synth_presets/<name>` | Preset installation complete for this pack version (`0` if all files were already present) |
| `engine: '<name>' recorded <n> sound(s) the base wrote into synth_presets/<name>` | From base 53: the record of the presets the base wrote, made or brought up to this pack version (once per version). At the first record, `, <m> of them found there naming it` when presets already in the folder named the engine |
| `engine: '<name>' keeps no record of the sounds the base wrote into synth_presets/<name> this start: ...` | From base 53: the record could not be written after three tries; the folder stays in the sound browser while the pack is off; tried again at the next boot |
| `hidden: <n> folder(s) of engines taken off left out of the sound list, their <m> sound(s) still counted: <name> (<m>)` | From base 53: folders left out of the sound browser. Said after a scan of the sound folders whose result changed, so once at boot and again only when a folder goes or comes back |
| `hidden: no folder left out of the sound list; kept in the list: <name> (...)` | From base 53: a folder of an engine taken off stays listed, and why: `holds <file>, not the base's` (a preset the base did not write), `<file> changed` (a preset edited since), or `no record`. The same list follows `; kept in the list:` on the line above |
| `hidden: user/pf/.engines holds <n> line(s) that cannot be read, passed over: ...` | Base 86: the same list read at the scan of the sound folders; the folder of an engine whose own line was lost stays in the sound browser |
| `page: '<pack>' stands in for the engine's page of synth <n>, ...` | Engine's T1 page activated |
| `page: the base's own page says '<name>' is not on this unit, for synth <n>` | Placeholder T1 page shown for an uninstalled engine |

## Limits, in one place

| Limit | Value |
| --- | --- |
| Pack engines | 128 total, entries 32 to 159 of the engine list (8 prior to base 46, entries 32 to 39) |
| Visibility | Built-in synth engine list (`shift` + `T1` on a synth patch), sorted alphabetically with stock engines; synth only |
| MIDI selection | The firmware's MIDI engine-select message only addresses 0–127, so entries 128–159 cannot be selected via MIDI; select them from the on-device list |
| Name | 1 to 15 characters from `a`-`z`, `0`-`9`, space, `-`, `_`; cannot match built-in engines, `sampler`, or `fazer` |
| Parameters | 1 to 8, range span at most 65,535; 1–4 on knobs, 5–8 with shift |
| Render block | 128 frames at 88,200 Hz, mono or stereo |
| Declared cost | 1 to 40,000 cycles per voice render |
| Disable threshold | Base 76: the unit's sound out of time (8 blocks within 512 over 90 %) and this engine grew the most, or 1 render exceeding 120,000 cycles; bases 75 and earlier: also 8 renders in 1 second exceeding both `2 × cycles` and `cycles + 20,000` |
| Stack | 1 KiB per `render` call, including callees |
| Working memory | Up to 1 MiB per voice (six voices total), allocated from the level 6 pool within its limits ([level 6](level-6.md#limits-in-one-place)) |
| Bundled presets | Up to 32 per engine, 2,048 bytes each, installed only if room remains for all of them plus 20 spare user slots |

## How `pluck` works

Each voice is a delay line tuned to one period of the note (Karplus-Strong synthesis). On note-on, a noise burst excites the line for one period, louder and brighter with higher velocity and `tone`. The delay line feeds back through a gentle low-pass filter (`damping`, darker as it increases) and a feedback gain just below unity (`decay`, longer as it increases). Output is read at the note's pitch with a comb filter modeling pick position (`pick`), subtle body warmth (`body`), slow pitch wander (`drift`), a continuous breath of noise to sustain vibration (`noise`), and an output `level`.

The delay length is `2^32 / step` samples, computed once per block using shifts and subtractions (since packs do not link division), with linear interpolation for the fractional part. Each voice uses 16 KiB: a short header and an 8,160-sample delay line, enough for pitches down to 10.8 Hz. `pluck_reset` clears the buffer on the display thread so `render` never has to.

## How `fold` works

A sine wave at the note's pitch is boosted past full scale by `fold` (and slightly by velocity) and folded back each time it crosses ±full scale, turning each cycle over on itself repeatedly. `symmetry` shifts the fold threshold in opposite directions on left and right to widen the stereo image. `sub` mixes in a sine wave one octave down, and `drive` pushes the sum into a soft clipper. The sine oscillator uses a parabolic approximation with no lookup table and no division, and folding takes a single mask and subtraction. Each render writes 256 interleaved samples (left and right).
