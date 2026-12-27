# More values (base 65)

A pack engine has eight values on the knobs ([level 9](level-9.md)), a pack effect four ([level 8](level-8.md)), and a drum engine that sounds none of its own ([base 63](drum-engine.md#a-drum-engine-that-sounds-base-63)). A pack that needed more (a filter's envelope, a second oscillator's shape, a mode) used to keep them in its own memory and in [level 7](level-7.md) values, where no LFO could reach them.

From base 65, an engine, an effect or a drum engine that sounds may declare up to 64 **more values** beside its knob values. The base treats them like the knob values:

- they start at their `start` when the owner picks the engine or the effect on a sound;
- they are saved with the sound (below) and kept for the sound across a restart; the master's effect's are kept in the base's own store;
- they are handed to `render` and `process` every block, in your own units;
- an [LFO layer's wave](layers.md#an-lfo-layers-wave-base-47) may move them, as it moves the knob values;
- the sound's own LFO on the LFO page (T4) may move one of them ([below](#moved-by-the-units-own-lfo)).

No knob of the unit turns them. Your pack shows them and changes them on its own page, with the helpers below.

The declarations are in `module/build_r6e_card.h`, sections "Base 65: more values" and "Base 65: the unit's LFO reaches more values". Where this page and the header disagree, the header is right.

## The recipe

Add `more` to an `engine`, `effect` or `drum engine` ask, in the same form as `params`:

```json
{"kind": "engine", "name": "bloom", "cycles": 20000, "render": "bloom_render", "reset": null, "shown": "bloom_shown",
 "params": [{"name": "tone", "low": 0, "high": 100, "start": 60}],
 "more": [
   {"name": "env amount", "low": 0, "high": 100, "start": 50},
   {"name": "shape", "low": -64, "high": 63, "start": 0}
 ]}
```

`tools/pack_build.py card` writes the ask's table as before, then an 8-byte tail, `Op1fMoreTable`: the count and the address of the values, `Op1fParam` each, as the knob values are written. The table's `bytes` is the size of the whole:

| Ask | Table | Bytes |
| --- | --- | --- |
| `engine` | `Op1fEngineMore`: `Op1fEngine` (284 bytes), then the tail | 292 |
| `effect` | `Op1fEffectMore`: `Op1fEffect` (180 bytes), base 44's two words (the wagon's picture at +180, the wagons word at +184, each 0 when not asked; [level 8](level-8.md#your-effect-on-a-wagon-its-own-page-and-settings-base-44)), then the tail at +188 | 196 |
| `drum engine` that sounds | `Op1fDrumVoicesMore`: `Op1fDrumVoices` (48 bytes), then the tail | 56 |

An empty list, or no `more` at all, gives the table as before: no tail, no mark. The tool refuses a list the base would not take:

- at most 64 values, each `{"name", "low", "high", "start"}` and nothing else;
- a name of 1 to 15 characters from `a`-`z`, `0`-`9`, space, `-` and `_`, and no two names alike in the table, the knob values' names counted;
- whole numbers, `low` < `high`, at most 65,535 apart, and `start` within `[low, high]`.

An effect may have more values together with `wagon` and `wagons`. Two asks take no more values: a drum engine of a page only (without `render`), and an effect layer, which has no values of its own.

## Numbering

A more value's number is its place in the list: the first is 0. A sound keeps the values by number. A later version of your pack adds values at the end and never reorders or removes one, as with the knob values.

## What `render` and `process` are handed

A table with more values is handed a longer block: the same first fields, then `more` (the values as set and moved for this block, in your own units) and `more_count`. Like the block, `more` lives only for the call.

| Block | Its level's block | `bytes` |
| --- | --- | --- |
| `Op1fVoiceBlockMore` | `Op1fVoiceBlock` (level 9) | 60 |
| `Op1fDrumVoiceBlockMore` | `Op1fDrumVoiceBlock` (base 63) | 64 |
| `Op1fEffectBlockMore` | `Op1fEffectBlock` (level 8) | 52 |

Read them with the header's accessors, which answer 0 and a count of 0 for a shorter block (an older base, or a table without more values):

```cpp
unsigned count;
const int* more = op1f_more_of_voice(now, &count);        // an engine's render
const int* more = op1f_more_of_drum_voice(now, &count);   // a drum engine's render
const int* more = op1f_more_of_effect(now, &count);       // an effect's process
```

A table without more values is handed the block of its level, as on base 63.

**An effect run inside another pack** (`op1f_rack_run`, [level 8](level-8.md#running-another-packs-effect-inside-yours)) is handed its more values at their starts.

## Moved by an LFO layer's wave

From base 65 every wave is handed `Op1fWaveBlockMore`, 216 bytes: base 47's `Op1fWaveBlock`, then the more values of the slot's effect (`effect_more_count`, `effect_more`, `effect_more_low`, `effect_more_high`) and of the pack engine the slot plays, a synth slot's engine or a drum slot's drum engine that sounds (`engine_more_count`, `engine_more`, `engine_more_low`, `engine_more_high`). A count is 0 where there are none, and for the unit's own effects and engines. `op1f_more_of_wave(now)` answers the longer block, or 0 for a shorter one. A wave built for base 47 reads only what it knows.

The rules are the knob values': write the values inside the call; a value written lasts one block and is held to its range; an effect's move plays in the same block, an engine's at its next render, about 1.45 ms later; only a value written other than as handed counts as a move.

## Moved by the unit's own LFO

The LFO page (T4) of a synth or drum sound reaches the more values of the sound's pack engine (a synth sound's engine, a drum sound's drum engine that sounds) and of its pack effect, when the LFO's destination is that engine or effect. Nothing in your pack changes for it: the base does it for every table with more values.

- **Value, element and velocity.** Turning the red knob up past the last parameter steps on into the more values, one at a time, and stops at the last; turning it down steps back, and from the first more value back to the last parameter. A red tap from the last parameter goes to the first more value, then to the next; after the last more value it goes on as the unit does (back to the first parameter).
- **Random.** The red tap alone chooses: after the last single parameter it goes through the more values, then on to "all".
- **Midi and tremolo** are as they were.

The page shows the more value's name (your `more` entry's `name`) where the parameter's name is. While a more value is chosen, the LFO's move goes to it instead of the last parameter, which stays still:

```
offset = move * (high - low) >> 15        (move: the LFO's output, -32768 to 32767)
```

The offset is added to the value as set (and to any LFO layer wave's move), held to `[low, high]`, for that one block: each voice's `render`, or the effect's `process`, is handed the moved value, and `op1f_more_heard` answers it.

A sound has one such choice at a time (a more value of its engine or of its effect). It holds while it fits: the sound's LFO is of the value, element, velocity or random kind, its destination is that engine or effect, and its parameter sits at the target's last one. It is dropped when it stops fitting: another engine or effect picked on the sound, a sound loaded without it, the LFO's kind, destination or parameter changed. It is saved with the sound (`"lfo"`, [below](#kept-with-the-sound)).

**A pack that reads or sets the choice** uses the two helpers below. A choice is a number:

| Choice | Means |
| --- | --- |
| 0 | none: the LFO moves the unit's parameters as before |
| `OP1F_LFO_MORE_ENGINE + index` (1 to 64) | more value `index` of the place's engine |
| `OP1F_LFO_MORE_EFFECT + index` (65 to 128, `OP1F_LFO_MORE_LAST`) | more value `index` of the place's effect |

| Helper | What it does | Called from |
| --- | --- | --- |
| `op1f_lfo_more_get(card, place, &choice)` | The choice of the place's own LFO (synth slots 0 to 7, drum slots `OP1F_PLACE_DRUM` + slot) | Frame and input functions |
| `op1f_lfo_more_set(card, place, choice)` | Sets it (0 drops it), as the owner would on the page; saved with the sound | Frame and input functions |

Each answers 0, `OP1F_BAD_NAME` (no such place: the master has no LFO page of its own), `OP1F_NOT_NOW` (called from elsewhere), and `op1f_lfo_more_set` also `OP1F_BAD_VALUE` (the choice is not one of the place's engine's or effect's more values now, or it does not fit the place's LFO now, as above: a set that does not fit is refused, a choice that stops fitting is dropped). A pack that swaps LFOs of its own in and out of the sound's LFO reads the choice of the LFO leaving and sets the arriving one's once its LFO is in place.

**A pack that runs an LFO itself** (the value, element, velocity or random kind) calls `op1f_lfo_more_call(place, block, choice)` on the audio thread right before it, so that the base moves the place's more value for that call: `block` the LFO's, `choice` the more value it moves. With `OP1F_LFO_MORE_NOT_THE_PLACES` the base leaves the call to the unit. The call takes the mark, and the next mark replaces it.

A pack that should still run on a base before 65 imports these names weakly and tests them (`&op1f_lfo_more_call != 0`), or tests the mark `op1f_more_2`.

## The helpers

`ask` is the number of your ask whose table has more values, `place` where it plays (a synth slot 0 to 7, `OP1F_PLACE_DRUM` + slot for a drum sound, `OP1F_PLACE_MASTER` for an effect on the master), `index` the value's number.

| Helper | What it does | Called from |
| --- | --- | --- |
| `op1f_more_get(card, ask, place, index, &out)` | The value as set, in your units | Frame and input functions |
| `op1f_more_set(card, ask, place, index, value)` | Sets the value, held to its range: handed from the next block, saved with the sound at the unit's next save of it (the master's in the base's store) | Frame function only |
| `op1f_more_heard(card, ask, place, index, &out)` | The value as `render` or `process` was last handed it, the wave's moves applied; the value as set when the place has not played in the last eight blocks | Frame and input functions |

Each answers 0, `OP1F_NOT_HERE` (that place does not ride this engine or effect now), `OP1F_BAD_NAME` (no such ask with more values, no such value, no such place for it) or `OP1F_NOT_NOW` (called from elsewhere). An input function that turns a value notes the turn, and the frame function sets it.

## Kept with the sound

The base writes its own member `op1f_more` at the top of a synth or drum sound's file, beside `op1f_engine` and `op1f_effect`:

```json
"op1f_more": {"engine": {"name": "bloom", "values": [50, 0], "lfo": 1}, "effect": {"name": "smear", "values": [12]}}
```

`"lfo"` is in the part whose more value the sound's own LFO moves (its number), in one part at most; a sound whose LFO moves none has no `"lfo"`. On load it is taken with the part's values when it is a whole number below the table's count; otherwise the sound has no such choice.

Each part is there only while the slot's engine or effect has more values. On load, a part is taken back when its name is the engine or effect the sound rides: each whole number is held to its value's range, and a value the list does not hold (a shorter list, a member that is not a whole number) takes its start. A part whose pack is not installed is kept as loaded and written back unchanged, its `"lfo"` too, so the values and the choice return with the pack. Picking another engine or effect puts its more values at their starts.

From base 89, a preset an engine bundles may hold the member too ([level 9](level-9.md#a-sound-with-an-effect-an-lfo-layer-or-more-values-base-89)).

The unit itself, and a unit without open-field, leave the member as it is; the sound plays without the values.

## The mark

A card with any table that has more values references `op1f_more_1` in a word behind its other marks; `tools/pack_build.py card` writes it. A base before 65 would read the table its level knows and never the tail, so under those bases the loader skips the pack. On base 65, a table whose tail breaks a rule above is used without its more values, with a line in the log at the start; the rest of the card is used.

## Limits, in one place

| Limit | Value |
| --- | --- |
| More values a table | 0 to 64 (`OP1F_MORE_MOST`) |
| Asks that take them | `engine`, `effect` (not a layer; with or without `wagon` and `wagons`), `drum engine` that sounds |
| Name | 1 to 15 characters from `a`-`z`, `0`-`9`, space, `-`, `_`; unique in the table, the knob values counted |
| Range | Whole numbers, `low` < `high`, span at most 65,535, `start` within |
| Table bytes | 292 an engine, 196 an effect, 56 a drum engine that sounds |
| Block bytes | 60 an engine's voice, 64 a drum voice, 52 an effect, 216 a wave |
| Moved by | LFO layers' waves; the sound's own LFO (T4), one more value a sound |
| Marks | `op1f_more_1`; `op1f_more_2` (the LFO page reaches them) |
