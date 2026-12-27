# The Base Pack

**The base** (`base.pack`) is the shared pack that every other pack depends on. It lives in `user/pk` on the unit alongside other `.pack` files and provides the common API used by all packs, with no pack-specific logic: per-frame callbacks, SVG graphics, custom UI pages with key and knob input, disk folders and files, and dynamic text (levels 1–3, covered on this page), followed by canvas drawing and stacked pages (level 4), custom sequencers and note monitoring (level 5), audio insertion stages and working memory (level 6), values persisted inside stock tape and preset files (level 7), custom effects in the stock effect lists (level 8), custom synth engines in the stock engine list (level 9), and live modulated parameter values (level 10), each documented on its own page. Beyond level 10, newer features use dedicated capability marks rather than new levels: held pages and dirty-rectangle redraws (bases 33 and 36), effect and LFO layers (bases 35 and 37), dropping lifted tape clips into a custom synth engine's sample slot (base 39), expanded working memory backed by spare RAM (base 41), a custom drum engine (base 43), LFO layer waves, called once per audio block to modulate an effect's or an engine's parameters (base 47), a note-on that starts the note at a pitch (base 51), and up to 64 more values beside an engine's, an effect's or a drum engine's knob values, kept with the sound and moved by LFO layer waves (base 64).

The base is a standard pack ([packs](packs.md)), built from `packs/base.json`. Two things make it special: **every unit running open-field requires it**, and its release string is shown on the boot screen. Without `base.pack`, no card-based pack runs and the boot screen displays `1.7.3 stock (4 need base)`.

| | |
| --- | --- |
| Name | `base` |
| Version | The released one is in [`builder/base-pack.json`](../builder/base-pack.json) |
| Release | In the same file; the boot screen shows it after `open-field`, for example `1.7.3 - open-field 0.33` |
| Level | 10 (exports `op1f_level_1` through `op1f_level_10`) |
| Interface number | 3 |
| On the start screen | Not listed by name; its release string is shown instead |
| Firmware patches | Counted and listed in [the change list](changes.md), "The base, `base.pack`" |

Because the base is a pack file, upgrading it only requires copying a new `base.pack` into `user/pk`—no firmware reinstall is needed. The **loader**, our small resident component inside the firmware image, only reads, relocates, links, and patches pack files. It hands pack descriptors to the base and knows nothing about the base API itself.

## The card

A pack that uses the base API includes a **card**: a descriptor struct in its binary declaring what it needs. The base reads each card and dispatches callbacks accordingly. The base never hardcodes pack names, and card-only packs never reference firmware addresses.

Cards are generated from the pack recipe by `tools/pack_build.py card` rather than written by hand. For example, here is the card entry in `examples/wink/recipe.json`:

```json
"card": { "level": 1, "frame": "wink_frame", "pick": null, "pictures": true }
```

| Field | Description |
| --- | --- |
| `level` | Highest base API level the pack requires: 1 to 10 (see below) |
| `frame` | Callback invoked every display frame, or `null` |
| `pictures` | `true` if the base should serve SVG pictures from the recipe's `pictures` list |
| `pick` | Callback that maps a requested SVG filename to one of the pack's pictures at runtime, or `null` |
| `input` | Level 2: callback offered every key and knob event, or `null` |
| `folders` | Level 3: list of 0 to 8 pack folders ([below](#level-3-folders-files-and-text)) |
| `asks` | Level 4+: up to 16 additional resource requests: sequencers and note hooks ([level 5](level-5.md)), audio stages, working memory, stock screen overrides, and settings ([level 6](level-6.md)), persisted parameters ([level 7](level-7.md)), custom effects ([level 8](level-8.md)), and synth engines ([level 9](level-9.md)) |

The generated card assembly file is listed in the recipe's `sources` (for example, `examples/wink/wink_card.s`). Regenerate it into a new file with:

```bash
python -I tools/pack_build.py card --recipe examples/wink/recipe.json --out <the file to write>
```

`tools/pack_build.py check` inspects and prints a pack's card. At boot, the loader locates each pack's card from the last word of its header and passes all active cards to the base in filename order.

### The levels, and their marks

| Level | Additions | Card size | Required capability mark |
| --- | --- | --- | --- |
| 1 | Per-frame callback, stock and custom SVG pictures, SVG node helpers, logging | 44 bytes | `op1f_level_1` |
| 2 | Custom UI page with key and knob input | 48 bytes | `op1f_level_2` |
| 3 | Disk folders, file I/O, and dynamic text on pages | 56 bytes | `op1f_level_3` |
| 4 | [Page enhancements](level-4.md): stacked pages, blank paintable canvas, 2D drawing primitives, aligned/measured text, file deletion, key state queries, event thread info, and the `asks` array | 64 bytes | `op1f_level_4` |
| 5 | [Custom sequencer](level-5.md) in the stock sequencer list, plus note monitoring | 64 bytes | `op1f_level_5` |
| 6 | [Audio stages](level-6.md), working memory, and named stock picture overrides; from base 31, overrides that [yield](level-6.md#giving-way-base-31) to other packs; from base 32, pack [settings](level-6.md#settings-base-32) in the system menu | 64 bytes | `op1f_level_6` |
| 7 | [Persisted values](level-7.md) stored in stock tape and sound files | 64 bytes | `op1f_level_7` |
| 8 | [Custom effects](level-8.md) in stock instrument and master effect lists, plus a shared effect registry usable by other packs | 64 bytes | `op1f_level_8` |
| 9 | [Custom synth engines](level-9.md) in the stock engine list, with bundled presets in the sound browser | 64 bytes | `op1f_level_9` |
| 10 | [Modulated parameter values](level-10.md) including LFO movement, for UI rendering | 64 bytes | `op1f_level_10` |

A **mark** (capability symbol) is a linker symbol that advertises a base capability. It is never called or read. The generated card source automatically imports the mark for its declared level. If the installed `base.pack` does not export that mark, the loader skips the pack, logs `nobody offers the name it needs, op1f_level_3`, and counts it as left out on the boot screen. If `base.pack` is missing altogether, card-based packs are skipped the same way.

Every base exports all marks up through its current level, so packs built for older levels continue to run unchanged. **Cards only grow by appending fields**: levels 1–4 append fields at the end of the struct, and from level 4 onward the card stays 64 bytes while new levels add new `asks` kinds. Level 10 adds neither fields nor `asks` kinds; its mark simply indicates the extra helper is available.

### After level 10: parts with a mark of their own

Starting with base 33, new capabilities are added without incrementing the level beyond 10. Each feature adds helpers, `asks` kinds, or flags behind existing ones along with its own capability mark. The card stays at level 10 and 64 bytes. On an older base, a pack importing that mark is skipped by the loader with a log message naming the missing symbol, just like a level mark.

| Base | Additions | Capability mark |
| --- | --- | --- |
| 33 | [Held pages](held-page.md): skips full SVG redraw on the next frame so the pack can repaint only changed areas | `op1f_hold_1` |
| 34 | Exposes unit logs in USB disk mode under `logs` ([methods](methods.md), "The log"); requires no opt-in from packs | none |
| 35 | [Layers](layers.md): registers a pack's effect or LFO as a row in the stock lists, riding on top of a stock effect or LFO that continues running underneath; also opens the effect list on the active custom effect's row | `op1f_layer_1` |
| 36 | [Partial redraws on held pages](held-page.md#redrawing-only-the-parts-that-changed-base-36): lets a pack specify dirty rectangles and which SVG subtrees to redraw within them | `op1f_parts_1` |
| 37 | [LFO layers on drum sounds](layers.md#an-lfo-layer) when opted in | none (`op1f_layer_start` handles drum slots) |
| 38 | Re-enables effects disabled for excessive CPU time once re-selected; releases embedded effect instances when no longer active ([level 8](level-8.md)); sets `canvas` to 0 while the base's own top page is open ([level 4](level-4.md)) | none |
| 39 | [Engine sample support](sample.md): lets a synth sound using a pack's engine receive a lifted tape clip as its sample (persisted across reboots), and allows reading any synth or drum sound's sample | `op1f_sample_1` |
| 40 | Prepares for loader N2 (higher pack count and memory pool): reads loader metadata from N2 and exports a 128-slot card list ([below](#base-40-and-the-next-loader)). Under N1, behaves like base 39 except that non-growing changes are allowed even when `user/pk` exceeds the file limit | none |
| 41 | [Expanded working memory](level-6.md#working-memory): allocates from spare RAM before falling back to the OS heap; raises limits to 32 MiB per allocation and 64 allocations total | `op1f_memory_2` (import only if these higher limits are required) |
| 42 | Serves up to 128 cards from N2's extended card list ([below](#base-40-and-the-next-loader)). Under N1, behaves like base 41 | none |
| 43 | [Custom drum engine](drum-engine.md): registers a pack's engine in the drum engine list riding the drum sampler; when selected, its page appears on T1 with first priority on keys and knobs, and the drum preset stores its name; from base 47 the base accepts up to 128 of them across all packs | `op1f_drum_engine_1` |
| 47 | [Effect working memory is released](level-8.md#working-memory) once no slot plays the effect, and allocated again later: browsing the stock lists no longer uses it up. The base can hold 224 blocks for pack effects and engines at once, where before it could allocate 16 per session (base 46: plus one per engine). Requires no opt-in from packs | none |
| 47 | [LFO layer waves](layers.md#an-lfo-layers-wave-base-47): a pack function called once per audio block for each slot riding the layer, which modulates the effect's four knob values and a pack engine's eight parameters for that block | `op1f_wave_1` |
| 47 | Up to 128 [drum engines](drum-engine.md#the-ask) across all packs, each with its own entry in the drum engine list; before, one pack held the single drum engine. Requires no opt-in from packs | none |
| 48 | An engine's [bundled presets](level-9.md#your-engines-own-sounds) follow the firmware's check that runs before a preset is added, when a pack has replaced that check: the base asks that check instead of capping the count at 500 (100 with classic content) minus 20, which remains the rule under the stock check. Requires no opt-in from packs | none |
| 49 | Up to 128 [pack effects](level-8.md#limits-in-one-place) in total, ids 15 to 142 in the stock effect lists (16 before, 15 to 30); boot log lines past the 16th effect are collapsed into one line; the base's memory holds 448 blocks for pack effects and engines (224 before). A preset keeps its effect by name. A pack that reads `op1f_rack_list` reads `count`, never a hard-coded number. No other change is required from packs | none |
| 51 | [`op1f_note_on_at`](level-5.md#four-more-helpers): a note-on that starts the note at a pitch offset, passed to the engine with the note so that it applies whichever voice the note gets | `op1f_note_at_1` |
| 55 | [Sound files](level-7.md#sound-files-base-55): `op1f_sound_save` writes a synth or drum slot's whole sound, its recording included, into a file of the pack's folder, and `op1f_sound_load` puts such a file back on a slot as the unit's sound list does, every slot following, not only the one on screen | `op1f_sounds_1` |
| 55 | [The tape view](#base-55-the-tape-view): one record of where each tape track is drawn on the tape screen and how tape time maps to columns, which a pack that moves the tracks says and a pack that draws on them reads | `op1f_tape_view_1` (imported weak) |
| 56 | [The tape gain](#base-56-the-tape-gain): any number of packs lower the tape's tracks at once, each with a function of its own called every audio block while the tape moves; the base multiplies their gains into tracks 1 to 4 and offers tracks 5 to 8's to a pack that adds tracks | `op1f_tape_gain_1` (imported weak) |
| 57 | [A hosted page anywhere](level-8.md): `op1f_rack_page_show` lets a host show a wagon's effect page over its own page in any mode (a tape pack's slots, a mixer's lanes), the knobs going to the effect and every other key to the host; for effects that declare wagons | `op1f_hosted_2` |
| 58 | [Sound sets and moved recordings](level-7.md#sound-sets-and-moved-recordings-base-58): `op1f_sound_set_save` writes a kind's eight sounds as one file shaped like the unit's slots file, `op1f_sound_give` moves a slot's recording into the pack's folder, `op1f_sound_set_load` loads a sound of such a set and, with `OP1F_SOUND_TAKE_FILE`, moves its recording onto the slot instead of copying it; names of the sound calls may hold one sub folder | `op1f_sounds_2` |
| 59 | [Extra sounds](#base-59-extra-sounds): a pack plays notes on up to four more synth or drum sounds beside the one the unit is on, rendered in the same audio block; what the unit itself plays is never touched | `op1f_extra_1` (imported weak) |
| 60 | [The effects hidden](#base-60-the-effects-hidden): any number of packs leave the unit's own effects out of the unit's effect lists, each with a function that says which, and `op1f_effect_shown` tells a pack that makes its own list of the unit's effects which ones the lists show | `op1f_effect_hide_1` (imported weak) |
| 61 | [The late paint call](#base-61-the-late-paint-call): a pack joins a function of its own that the base calls once a frame after every card's frame function, so that its marks on a stock screen lie over a pack that paints the whole screen | `op1f_late_1` (imported weak) |
| 61 | [The tape view's second form](#base-55-the-tape-view): the stock rows are the tape screen's own four bands, the stock time follows the tape screen's own view and zoom each frame, the record holds the band of the time ruler (64 bytes; its own part, `OP1F_TAPE_VIEW_RULER`), and `op1f_tape_view_column` sets the column also when it answers 0 | `op1f_tape_view_2` (imported weak) |
| 63 | [A drum engine that sounds](drum-engine.md#a-drum-engine-that-sounds-base-63): a drum engine whose table says `OP1F_DRUM_ENGINE_VOICES` renders the drum sound's eight voices itself, in place of the drum sampler, before the sound's effect; the base's memory holds 576 blocks for pack effects and engines (448 before). Drum engines without the flag are unchanged | `op1f_drum_voices_1` |
| 65 | [More values](more-values.md): an engine, an effect or a drum engine that sounds declares up to 64 values beside its knob values; the base keeps them per sound, saves them in the sound's file (`op1f_more`), hands them to `render` and `process` every block, and lets an LFO layer's wave move them. The LFO page (T4) [reaches them too](more-values.md#moved-by-the-units-own-lfo): its red knob and tap go on past the last parameter into the more values, and a pack reads and sets that choice (`op1f_lfo_more_get`, `op1f_lfo_more_set`). Tables without them are unchanged | `op1f_more_1`; `op1f_more_2` for the LFO page |
| 68 | [A part of a file](#files): `op1f_read_part` reads a file of the pack's folder from an offset, at most 256 KiB a pack a frame, so a large file loads over many frames without stopping the display | `op1f_read_part_1` |
| 69 | [`op1f_note_on_at` on the drum](level-5.md#four-more-helpers): plays the pad of the loaded kit at the nearest whole semitone to `cents`, the kit untouched, ended by `op1f_note_off` of the same pad; a base 51 to 68 returns `0` on the drum | `op1f_note_at_drum_1` |
| 70 | [A pack left out, named on the screen](level-6.md#the-lines-the-base-writes): when the base leaves a pack's sound stage or working memory aside, or switches a stage off, a red box at the top left names the pack and why for 8 seconds, and the packs that hold the most of what ran out; the log lines are as before. Requires nothing of a pack | none |
| 71 | [The tape's place and a capture](#base-71-the-tapes-place-and-a-capture): `op1f_tape_now` reads where the tape is, where its loop's ends are and what it does; `op1f_tape_capture` takes what the master hears of one of tracks 1 to 4, after the master effect, into a buffer of the pack's, frame by frame as the tape plays the range once in real time | `op1f_tape_capture_1` (imported weak) |
| 72 | [A write into a tape track](#base-72-a-write-into-a-tape-track): `op1f_tape_write` puts frames of the pack's over a range of one of tracks 1 to 4, the tape stopped, as one step of the unit's own undo: the tape key held with the left arrow brings back what the track held there, the right arrow the write again. A capture's buffer (base 71) goes back as it came | `op1f_tape_write_1` (imported weak) |
| 73 | [Paint under the unit's notices](#base-73-paint-under-the-units-notices): a pack joins a function of its own that the base calls once a frame after the unit has drawn the screen and before the unit's own popups and notices, on a stock screen and a pack's page alike, so that a pack that recolours or restyles a stock screen never covers the octave, undo or power-off notices | `op1f_under_1` (imported weak) |
| 74 | [A sound copied onto the unit's disk keeps its values](level-7.md#when-your-pack-or-the-base-is-away): a synth sound or drum kit copied onto the unit over the disk mode or MTP keeps, as the unit takes it in, the base's members (`op1f_engine`, `op1f_effect`, `op1f_lfo`, `op1f_more`) and every value a pack keeps with it, a pack that is away included; before, the unit's check of the file left them out. Requires nothing of a pack | none |
| 75 | [What each pack costs, on a page](#base-75-what-each-pack-costs-on-a-page): an eighth entry PERFS in the settings' left list (shift + COM, T1) and a page of the base's that lists every pack costliest first, with the sound and screen time and the memory the base measures it taking while the unit runs, never what a pack declares; a pack that is off leads the list in red with its reason. Requires nothing of a pack | none |
| 76 | [Nothing switched off for what a pack declares](#base-76-nothing-switched-off-for-what-a-pack-declares): every pack starts, whatever the packs declare; a stage, effect, engine, drum engine or LFO wave is switched off only when the unit's whole sound runs out of time while it plays (eight blocks within 512 over 90 % of a block), and then the part that grew the most, named in the red box. The rules of twice the declared cost and of 174,000 declared cycles for all stages go. Requires nothing of a pack | none |
| 77 | [The sound's block split, and what is free](#base-77-the-sounds-block-split-and-what-is-free): the base splits the sound's block into the unit's own parts (its engine, its effect, the master effect, the tape, each extra sound, the rest) and each pack's part by name and place, now and at the heaviest moment; `op1f_sound_free()` tells a pack how much of a block is free under the guard's line at that moment replayed with what runs now, the figure PERFS shows as FREE | `op1f_sound_free_1` |
| 78 | [A drum engine's own rides](drum-engine.md#a-drum-engines-own-rides-base-78): `op1f_riding` answers for a drum engine ask (a bit a drum sound that rides the pack's own engine), and `op1f_drum_engine_pick` puts a drum sound that plays the drum sampler and rides no engine on the pack's own engine; nothing of any other engine is told | `op1f_drum_rides_1` (imported weak) |
| 79 | [The tapes on the unit, and sub folders](#base-79-the-tapes-on-the-unit-and-sub-folders): `op1f_tape_place` tells a pack which places of the unit's tape list hold a tape, which one is loaded, and the pack's own kept value in each; the file calls take `<sub>/<file>`, and `op1f_folders`, `op1f_list_in` and `op1f_remove_folder` list and remove a pack's sub folders; `op1f_sound_set_save` does its work over frames | `op1f_tapes_1` and `op1f_sub_folders_1` (imported weak) |
| 80 | [A key's press handed on later](#base-80-a-keys-press-handed-on-later): a pack that took a key's press in its input function hands it to the unit later with `op1f_key_pass`, as if it had not taken it, and the key's up then goes where the press went; so a key can do one thing held with another key and the unit's own thing pressed alone | `op1f_key_pass_1` (imported weak) |
| 81 | [More places of a pack's own](#base-81-more-places-of-a-packs-own): a host runs pack effects at up to 32 places of its own (`which` 0 to 31) instead of 8; places 8 to 31 go to the first four packs that ask, and a fifth gets `OP1F_TOO_LARGE` there while its places 0 to 7 work | `op1f_rack_places` (imported weak) |
| 82 | [A label in the unit's lists](level-8.md#a-label-in-the-lists-base-82): a sequencer, an effect (a layer too), a synth engine, an LFO layer or a drum engine may carry a `label`, the text its row shows in the unit's list in place of its name, which stays what identifies it everywhere else; the base leaves aside, with a line, a label another row of the list shows or is named so, and an older base shows the name | none |
| 82 | [What each pack costs, for packs](#base-75-what-each-pack-costs-on-a-page): `op1f_usage_of` and `op1f_usage_all` exported, with a sequencer's `seq_ticks` | `op1f_usage_1` |
| 82 | [On-demand working memory](level-6.md#on-demand-working-memory) requested and released from a pack's frame function | `op1f_memory_dynamic_1` |
| 84 | [Hosting other packs' sequencers](level-5.md#hosting-other-packs-sequencers): `op1f_seq_other` gives a sequencer the other packs' sequencers one by one; `op1f_guest_tick`, `op1f_guest_key` and `op1f_guest_run` call one of them inside its own, the notes going to its sink | `op1f_seqhost_1` (imported weak) |
| 84 | [Tapes asked for by a pack](#base-84-tapes-asked-for-by-a-pack): `op1f_tape_ask` loads, makes, deletes or names one of the unit's tapes for a pack; `op1f_tape_hide` leaves places out of the unit's tape list; `op1f_tape_aside` tells whether a pack said the loaded tape stands beside another; `op1f_tape_list` the list's highlighted row; `op1f_input_events` counts the key downs and turns, whoever took them; `op1f_tape_undo_room` lends the memory in which the undo steps of a tape are kept over such a load | `op1f_tape_asks_1` (imported weak) |
| 84 | [A full disk and the tapes](#base-84-a-full-disk-and-the-tapes): a tape's map is replaced only by one that was written whole; `op1f_tape_unsaved` says the same of a pack's own file beside it | none: the name is imported weak |
| 85 | [Input engines](level-9.md#an-input-engine-base-85): a synth engine whose ask says `"input": true` rides the unit's amp engine and plays the live input once a block, whatever the keys do, through the sound's effect, its LFO and the slot; its sounds are amp sounds and its page stands in on the amp page | `op1f_input_engines_1` |
| 86 | A tape with a long name opens on the computer: in the disk mode the folder of a tape whose name is longer than 12 letters, or holds capitals, is that tape's own. Before, the unit made a new, empty tape under the first 12 letters in lower case, and the folder showed that one (with no place free there was no folder). A copy of such a folder made under an older base holds the empty tape's tracks: make the copy again, and do not copy the old one back. No name given on the computer takes a name another tape has, since a delete there would reach the wrong tape. A new name is shortened to 12 letters as before; when another tape has that one the whole new name is used, and when a tape has that too, or it is over 36 letters, the tape keeps the name it has. A folder made there never opens a tape that is there already: it gets the shortened name, the whole one, or a number behind it. To put a saved tape back, copy its files into that tape's folder, or delete that tape first: a new folder needs a free place among the eight tapes. The computer shows the name it was given until the disk mode is opened again | none |
| 86 | [A sequencer for one instrument](level-5.md#which-instrument-it-is-for): `"for"` in a sequencer's ask says `"synth"`, `"drum"` or `"both"`, and it is in the lists of those only. The unit's list of sequencers opens on the one in use where its row shows a label, too | none: an older base shows a drum sequencer in both lists |
| 86 | Room for the unit's background saves: once a start, in a quiet moment within its first seconds, the base gives the unit's list of what can be saved a longer block, so that the first use of the finger or the pattern sequencer while a long sound is being saved no longer stops the unit. After atticusmas's pack regguard, which a unit with this base does not need. Requires nothing of a pack | none |
| 87 | [The tape's controls](#base-87-the-tapes-controls-for-a-pack): `op1f_tape_control` sends the tape to a place, sets the loop's ends and its switch, ends the recording that runs while the tape plays on (now, or when the tape comes to a place), and stops the tape | `op1f_tape_control_1` (imported weak) |
| 88 | [The room of the sound in play](#base-88-the-room-of-the-sound-in-play): `op1f_sound_free` and PERFS's YOUR SOUND view (PEAK and FREE) speak of the sound in play alone, each sound with its own heaviest moment, so that a heavy sound played earlier holds nothing back on a light one; `op1f_sound_effect_new` tells the base that what a pack runs inside its own effect on a sound, the unit's effects or other packs', changed | `op1f_sound_effect_new_1` (imported weak) |
| 89 | [An engine's own sounds with an effect](level-9.md#a-sound-with-an-effect-an-lfo-layer-or-more-values-base-89): a preset an engine bundles may name a pack's effect and an LFO layer and hold more values (`op1f_effect`, `op1f_lfo`, `op1f_more`), as a sound the owner saves does. An older base writes none of that engine's presets and runs the rest of the pack | none |

A pack with a card does not need to list `base` in its recipe's `works_with`—the level mark handles that dependency. The four packs in [open-field-packs](https://github.com/LaP0573/open-field-packs) (`8 tracks`, `fx train`, `lfo`, and `sidechain`) only list each other in `works_with` for symbols they exchange directly (`8 tracks` with `sidechain`, and `fx train` with `lfo`).

### Base 55: the tape view

Some packs draw the tape's tracks somewhere other than the stock tape screen does: taller lanes, a zoom in time, a second bank of tracks. Other packs draw something on a track: a marker, a note, a level. Without help, each pack of the second kind would have to know each pack of the first kind. The base holds one small record instead, an `Op1fTapeView`: where each tape track's band is on the screen now (`track[8]`, a top row and a height in rows each, 0 rows for a track not shown), from base 61 the band of the tape screen's time ruler (`ruler`, where a pack hangs its flags off the ruler), and how tape time maps to columns (`head`, `left`, `right`, `frames256`). A pack that moves the tracks says so; a pack that draws on them reads it. Neither needs to know the other.

- **A pack that moves the tracks** calls `op1f_tape_view_say(card, parts, &view)` from its frame function, in every frame in which it draws the tracks its own way. `parts` names any of three parts: `OP1F_TAPE_VIEW_ROWS` (the base reads `track[]`), `OP1F_TAPE_VIEW_TIME` (it reads `head`, `left`, `right` and `frames256`) and, from base 61, `OP1F_TAPE_VIEW_RULER` (it reads `ruler`, and `view.bytes` must then be 64 or more); the parts not named are left alone. `view.bytes` is 60 or more; a later, larger base still takes base 55's 60 bytes. It answers 0 when taken and not 0 when refused (no card, no view, `bytes` under 60, `parts` 0 or with unknown bits, the ruler named with `bytes` under 64, or a part rule 8 refuses); a refused call changes nothing. When the pack stops drawing that way, it just stops calling.
- **A pack that draws on the tracks** calls `op1f_tape_view()` in each frame (or page paint) and places its marks by the record it answers. The pointer is never 0. Read the record in that frame; do not keep its contents for later frames. Read past the first 60 bytes only when `bytes` says the record is that long: `ruler` when `bytes` is 64 or more (base 61 on). The record is about the tape screen only: the reader still checks, as before, that the tape screen is showing and that no pack's page is over it.
- **Two helpers** do the sums by the record that holds in this frame, so that no pack needs a division (a pack links no runtime): `op1f_tape_view_column(frame, place, &column)` answers 1 when tape frame `frame`, the tape being at frame `place`, is drawn from `left` to `right - 1`, and 0 when it lies outside or for a `column` pointer of 0. From base 61 it sets `column` in both cases, to the column rounded to the nearest and held within 8,192 columns of `head` (a frame further away is set at `head - 8192` or `head + 8192`), so a flag or a long note can slide in from the edge; bases 55 to 60 left `column` alone when they answered 0. A pack that tests the answer, not a value it left in `column`, behaves the same on every base. `op1f_tape_view_at(column, place)` answers the tape frame drawn at `column`, 0 for a column before the tape's start. It rounds down while `op1f_tape_view_column` rounds to the nearest, so where a column covers fewer than two tape frames (`frames256` under 512) the column of the frame at column `c` may come back as `c - 1`.

The rules:

1. What is said holds for the frame it is said in (`Op1fFrame.frame`) and for the next one. After that the base answers with the stock layout for that part again.
2. The rows, the time scale and, from base 61, the ruler are separate parts: one pack may say the rows, another the time scale and a third the ruler. The latest saying of a part wins. Frame functions run in pack file-name order, so of two packs in one frame, the later file wins.
3. A reader whose frame function runs before the sayer's sees what was said in the previous frame (rule 1 keeps it valid), so a change of layout reaches it one frame late.
4. Use the two helpers for columns and tape frames. A pack that wants its own sums keeps them inside 32 bits this way: with `W = frames256 >> 8` and `F = frames256 & 255`, the frame at column `c` is `place + n * W + ((n * F) >> 8)` for `n = c - head`. Marks are drawn only from `left` to `right - 1`. The reader reads the tape's position itself, as before.
5. With nobody saying a part, the record holds the stock tape screen's layout. `rows_said` and `time_said` are 0 then, and otherwise the frame the part was said in (the ruler part has no such field). From base 61 (the mark `op1f_tape_view_2`):
   - Rows: tracks 1 to 4 on the tape screen's four bands (top rows 187, 195, 203 and 211, 7 rows each), tracks 5 to 8 with 0 rows.
   - Ruler: `ruler` on the tape screen's time ruler (top row 170, 11 rows).
   - Time, read from the tape screen in every frame: `left` 0, `right` 480, `frames256` 44,100 × 256 divided by the columns per second the tape screen draws now (so it follows the screen's zoom), and `head` the column where the tape's place lies among the clips drawn in this frame: the column nearest 239.5 + (place − the time at the screen's centre) × the columns per second, a half going up, and so does up to 1/32 of a column under a half, so a view settled on the place reads 240. The play head line stays at columns 239 and 240. While the clips sit on it, `head` is 240. For a few frames after the tape jumps (a loop's return, say), while the clips are still moving to the line, `head` is where the place lies among them. In a frame where a value the base reads is out of its range, or rule 8 would refuse the answer, the time is `head` 240 and `frames256` 282,240.

   Bases 55 to 60 answered the older layout, and a pack that finds `op1f_tape_view_1` but not `op1f_tape_view_2` gets it: tracks 1 to 4 at top rows 166, 173, 180 and 187, 5 rows each, no `ruler` (`bytes` 60); `head` 240, `left` 0, `right` 480, `frames256` 282,240 (1,102.5 tape frames per column, 40 columns per second at any tempo and zoom) in every frame.
6. The record says where the bands are, not who paints last. A pack that paints the whole screen after another pack's marks still covers them. A pack whose marks must lie over such a pack's paint paints them from a [late paint call](#base-61-the-late-paint-call) (base 61).
7. The log stays short: one line for a card's first say of a part (the base remembers up to 16 cards a part, also across fall backs; a further card's say is taken without a line), and one line for a fall back to stock only when the part had been said in at least 60 frames in a row; after such a line, the part's next say gets its line again. A pack that says a part only now and then logs its first say and nothing after.
8. A say that would make a reader paint outside the 480 by 224 picture is refused, and nothing changes. Rows: a track (or, for the ruler part, the ruler) with fewer than 0 rows, or with rows and a `top` under 0 or `top + rows` above 224. Time: `left` under 0, `right` above 480, `right` not above `left`, `frames256` under 256 or at 8,388,608 (2^23) and above, `head` under -4096 or above 4096.
9. From base 61 the ruler is a part of its own, `OP1F_TAPE_VIEW_RULER` (4), with its own hold, fall back and log lines like the other two. A say reads `ruler` only when `parts` names it, and then `view.bytes` must be 64 or more, else the say is refused and nothing changes. A say of the rows or the time never reads or changes the ruler, whatever `bytes` says, so a pack built for base 55 that copies the record into its own 60-byte struct and says it back is safe. Bases 55 to 60 refuse the bit as unknown, and with it the whole say: a pack names the ruler only when `op1f_tape_view_2`'s address is not 0.

A pack using the tape view still runs on an older base if it declares the names it uses as weak imports and checks the marks first; on an older base it uses its own numbers for the stock tape screen, and on a base 55 to 60 it knows the stock answer is the older one of rule 5:

```cpp
extern "C" const char op1f_tape_view_1 OP1F_NAMED("op1f_tape_view_1") __attribute__((weak));
extern "C" const char op1f_tape_view_2 OP1F_NAMED("op1f_tape_view_2") __attribute__((weak));
extern "C" const Op1fTapeView* op1f_tape_view(void) OP1F_NAMED("op1f_tape_view") __attribute__((weak));
extern "C" int op1f_tape_view_say(const Op1fCard* card, unsigned parts, const Op1fTapeView* view) OP1F_NAMED("op1f_tape_view_say") __attribute__((weak));
extern "C" int op1f_tape_view_column(unsigned frame, unsigned place, int* column) OP1F_NAMED("op1f_tape_view_column") __attribute__((weak));
extern "C" unsigned op1f_tape_view_at(int column, unsigned place) OP1F_NAMED("op1f_tape_view_at") __attribute__((weak));

if (&op1f_tape_view_1 != 0) {
    const Op1fTapeView* v = op1f_tape_view();          /* place marks by v */
    bool ruler = &op1f_tape_view_2 != 0 && v->bytes >= 64;   /* v->ruler is there */
} else { /* the stock tape screen's own numbers */ }

/* a pack that moves the ruler: the part named only on base 61 on, with a 64-byte record */
if (&op1f_tape_view_2 != 0) { Op1fTapeView mine = {}; mine.bytes = 64; /* mine.ruler = ... */ op1f_tape_view_say(&my_card, OP1F_TAPE_VIEW_RULER, &mine); }
```

### Base 56: the tape gain

Some packs change how loud the tape's tracks are heard: a sidechain duck, level marks along the tape, a tremolo. Each could patch the tape's playback on its own, but two packs cannot patch the same place of the firmware, so only one of them would run. The base holds that place once instead and hands it to any number of packs: each pack gives the base a function, the base calls every function once per audio block while the tape moves, and multiplies the gains they ask for into one gain per track. What is heard changes, and so does what the album records; what is recorded on the tape, lifted or dropped never changes.

- **Joining.** From its frame function, a pack calls `op1f_tape_gain_join(card, fn)` once. It answers 1 when `fn` is on the list (joined now, or already), and 0 when `card` or `fn` is 0 or the list is full (`OP1F_TAPE_GAIN_JOINS`, 8 functions). A second call with the same function changes nothing, so a pack may call it every frame until it answers 1. There is no leave: a pack with nothing to say leaves its gains full.
- **The function.** `fn(gains)` runs on the audio thread once per 64-frame block while the tape moves, before the tape's block is read. On a stopped tape no block is read and nothing is called. `gains[0]` to `gains[7]` are tape tracks 1 to 8 in Q1.31, each `0x7fffffff` (full, as recorded) on entry. The function writes the gain it wants for a track in this block, from 0 (silent) to `0x7fffffff`; a gain below 0 counts as 0, and a gain never raises a track. Every function gets the same eight words, set full again before each call; it keeps no pointer to them after it returns.
- **Audio-thread rules.** The same as a [level 6 stage](level-6.md#a-sound-stage): no logging, no floating point, no division except by powers of two, no 64-bit arithmetic, no calls to the base or the firmware, no waiting. Keep it to a few hundred cycles. Read your own variables as single words where another thread writes them, and write only `gains[0..7]`.
- **What the base does with them.** It multiplies the functions' gains, in the order they joined, into one gain per track. For tracks 1 to 4 it multiplies that into the tape's own gain of the track for this block, which also carries a held track key's solo, so the solo, these gains and anything else that lowers the tracks there multiply. The stock tape has no tracks 5 to 8: their gains are offered to a pack that adds tape tracks.
- **Reading the gains.** `op1f_tape_gain()` answers where the base keeps each of the eight tracks' gain of the last block that reached its place (the product: a track nobody lowers is full, and all eight are full until a function has joined). The base writes them only on a block, while the tape moves: once a function has joined, a stopped tape leaves the last block's gains there, so a pack that shows or applies them checks that the tape moves. The address never changes: ask once and keep the pointer, then read single words on any thread. A pack that adds tape tracks applies tracks 5 to 8's to its own; tracks 1 to 4's are already applied by the base.
- **One way per track.** A pack that adds tape tracks may offer its own way to lower all of them with the same function type (`8 tracks` offers `op1f_track_gain_join`). A track lowered through both ways is lowered twice, so a pack hands its function to one of the two, never both: where that pack's own way is offered, use it; otherwise use this one.
- **The log.** One line when a card's function joins (`tape gain: '<pack>' joined (1 of 8)`), one warning when the list is full.

A pack using the tape gain still runs on an older base if it declares the names as weak imports and checks them first; on an older base its gains are simply not heard:

```cpp
extern "C" const char op1f_tape_gain_1 OP1F_NAMED("op1f_tape_gain_1") __attribute__((weak));
extern "C" int op1f_tape_gain_join(const Op1fCard* card, Op1fTapeGainFn fn) OP1F_NAMED("op1f_tape_gain_join") __attribute__((weak));

static void my_gains(int* gains) { gains[0] = 0x40000000; }   // track 1 at half (-6 dB) in every block

// in the frame function, until it answers 1:
if (&op1f_tape_gain_1 != 0 && &op1f_tape_gain_join != 0 && !joined) joined = op1f_tape_gain_join(&my_card, my_gains);
```

The base's place is the tape's block driver's call at `0x11a08242`, just before the block is read ([the change list](changes.md)). A pack that patches that place directly would take it from the base (see [two packs at one place](level-6.md#two-packs-at-one-place-of-the-firmware)): join the list instead.

### Base 59: extra sounds

The unit plays one sound at a time, the synth or drum sound it is on. From base 59 a pack may play notes on other sounds as well, up to four at once: a bass line on synth sound 3 while the owner plays sound 1, a hit on a drum sound under a synth part. The base renders each of these extras in the same audio block as the unit's own sound and adds it in. What the unit itself plays is never touched: when the sound block grows too costly, the extras lose first.

A sound is one number: 0 to 7 for the synth's sounds 1 to 8, 8 to 15 for the drum's sounds 1 to 8, whichever instrument the unit is on.

- **Joining.** From its frame function, a pack calls `op1f_extra_join(card)`. It answers 1 when the card is on the list (joined now, or already), and 0 when `card` is 0 or the list already holds `OP1F_EXTRA_PACKS` (8) packs. A pack may call it every frame until it answers 1. There is no leave. At the first join of any pack the base asks for the extras' memory (below, "The extras' memory").
- **Notes.** `op1f_extra_note_on(card, sound, note, velocity)` and `op1f_extra_note_off(card, sound, note)` put the note on the base's list of waiting notes and return; the audio thread takes the list at its next block. They answer 1 when the note is on the list, and 0 when it is refused at the call: the card has not joined, `sound` is above 15, `note` is above 127 or not a key of a drum sound, `velocity` is 0 or above 127, or the list is full (32 notes). On the list does not mean heard: a note on that could not sound is told by a lost record. When a note off finds the list full, the base lets every extra go, so that no note is left on.
- **A note belongs to the sound.** Two packs that play the same note on the same sound share one note, and either one's note off ends it. `op1f_extra_stop(card)` ends every note this pack has on any extra, the waiting ones too: the notes whose latest note on was this pack's. A note another pack played later on the same sound stays that pack's and sounds on. A note on for a note that is already held is handed to the unit's note on again; the note is then the pack's whose note on came last, and the base keeps it as one note, which one note off ends. It answers 1 when taken, 0 when the card has not joined. A sequencer calls it from `run(OP1F_RUN_STOP)`.
- **Lost notes.** Every note on a pack put on the list that does not sound until its own note off is told once, by a record in the pack's ring of 16. `op1f_extra_lost(card, &lost)` answers 1 and fills an `Op1fExtraLost` (`sound`, `note`, `how`, `why`) with the oldest record not read yet; 0 when there is none, the card has not joined or the pointer is 0. `how` is `OP1F_EXTRA_REFUSED` when the note never began and `OP1F_EXTRA_LET_GO` when it had begun and the base ended it; `why` is one of the header's `OP1F_EXTRA_WHY_*` reasons. A shared note's record goes to the pack whose note on came last. A ring that is ended is not a note and is not told, nor is a note off that finds no note, nor a note ended by `op1f_extra_stop`. A pack that reads too slowly loses its oldest records, and the next read answers one record with `how` `OP1F_EXTRA_MISSED` (`sound`, `note` and `why` 0) and ends every note the pack put on the list before it, as `op1f_extra_stop` does: take every note of yours as ended.
- **The reasons** (`why`, and the words in the log): `OP1F_EXTRA_WHY_QUEUE` (1) the list of waiting notes was full; `OP1F_EXTRA_WHY_ENGINE` (2) the sound's engine plays no notes; `OP1F_EXTRA_WHY_TWICE` (3) the sound is on a pack's engine that already plays elsewhere and may not play twice; `OP1F_EXTRA_WHY_LIVE` (4) the unit is on that sound; `OP1F_EXTRA_WHY_NOTES` (5) the extra holds 32 notes; `OP1F_EXTRA_WHY_NO_MEMORY` (6) the unit has no memory left for what this sound needs as an extra, which lasts until the restart; `OP1F_EXTRA_WHY_PACK_ENGINE` (7) the sound's pack engine is gone, switched off, or got no memory for the extra's voices, or the sound is a drum sound that rides [a drum engine that sounds](drum-engine.md#a-drum-engine-that-sounds-base-63) (base 63), which plays the unit's own drum sound only; `OP1F_EXTRA_WHY_NOT_READY` (8) the memory this note needs is being asked for: try again in a moment; `OP1F_EXTRA_WHY_LOAD` (9) the load guard; `OP1F_EXTRA_WHY_TAKEN` (10) every extra is taken by another sound; `OP1F_EXTRA_WHY_INSTALL` (11) packs are being installed; `OP1F_EXTRA_WHY_STOPPED` (12) the sound was loaded, changed or built again while the note sounded.
- **The extras' memory.** At the first join of any pack the base asks for the extras' memory: the lines of a delay or cwo effect and each extra's lines for the String engine. Until it is there, `ready` is 0 and a note that needs it (a String sound, a sound with a delay or cwo) is refused with `OP1F_EXTRA_WHY_NOT_READY`. `ready` is 1 once every ask is answered, given or refused; a note that needs memory the unit refused is refused with `OP1F_EXTRA_WHY_NO_MEMORY` until the restart. A sound on a pack's engine needs a set of voice memory for each extra, asked once a start for each extra and engine: within a second of the first join for the engines the synth's sounds are on then, else at the first note that extra is given on that engine. That note is refused with `OP1F_EXTRA_WHY_NOT_READY`, and the notes from a moment later on play. A set the unit refused is told with `OP1F_EXTRA_WHY_PACK_ENGINE`.
- **The base's fast memory.** In every sound block an extra plays, the base puts the unit's sound state aside, puts the extra's in, and swaps them back after its render. It keeps the words it swaps in the processor's fast on-chip memory, in a part the firmware leaves unused: from `0x08030000`, 32 KiB at most (27,640 bytes with four extras). That memory is the base's: a pack must not read or write it.
- **What is free.** `op1f_extra_state()` answers the address of one `Op1fExtraState`, never 0 and always the same: ask once, keep the pointer, read single words on any thread. `bytes` is the record's size, 60 in base 59 (a later base may add words behind). `most` is how many extras sound at once, 4. `ready` is 1 once every ask for the extras' memory is answered, given or refused (rule 1). `live` is the sound the unit is on, 0 to 15, never an extra. `sound[i]` is extra i's sound, -1 while it is free, and `notes[i]` the notes it holds; only the first `most` are used. `free` is how many more sounds could get an extra now (empty extras, idle ones and ones that only ring). `room` is not 0 while one more note on an extra already set up has room under the load guard; a note that needs its sound set up asks more (what setting it up cost) and may be refused while `room` reads 1. `load` is the sound block's load as the guard sees it, 256 at the guard's budget.
- **Inside the render.** `op1f_extra_now` is 0 while the unit's own sound renders, and the extra's sound + 1 (1 to 8 a synth sound, 9 to 16 a drum sound) from just before an extra's notes and render until just after them, on the audio thread. It counts from 1 so that 0 is the unit's own sound; the calls and the state record count sounds from 0. A pack with places of its own inside the render or the note functions reads it and steps aside while it is not 0. A pack reads it and never writes it (the header declares it `const` for a pack). It declares the name weak like the rest of the part and takes an address of 0 as "always 0", so that it still runs on an older base: `(&op1f_extra_now != 0 && op1f_extra_now != 0)`.
- **A pack's engine on several sounds.** A pack with a synth engine of its own ([level 9](level-9.md#two-engines)) calls `op1f_extra_engine_twice(card, name)` from its frame function when that engine keeps a note's whole state in the voice memory `render` is handed: the engine may then sound on the unit's own sound and on extras at once. It answers 1 when noted, 0 when the card has no engine of that name; a pack may call it every frame until it answers 1.
- **A sound that goes first** (base 66). `op1f_extra_first(card, sound)` marks this pack's one sound that goes first (0 to 15; -1 for none; a later call replaces it). When the load guard would refuse a note on of that sound for room, the oldest tails of the other extras end early, oldest first, only as many as the note's room needs. A tail is a voice that still sounds with its key up, its release ringing. A synth sound's tail fades in 1.45 ms, as the unit fades a voice it takes for another note, and is freed, while its sound and its held notes go on. Drum sounds give fewer tails: a drum sampler key in one-shot or group mode (where letting the key go does not stop the sample) is ended by the unit's own choke at that key's release setting, and only when that fade is over within three blocks (4.4 ms); a drum sampler key in its other modes already fades when let go, and a dbox voice has no faster end than its own decay, so neither is ended. A sound's tails are ended only once the base has learned what one more voice of it costs (after it has played one voice and several). The note waits meanwhile and starts once the tails are silent: one or two blocks later (3 ms) for synth tails, up to four (6 ms) for drum ones. Never a voice whose key is held, never the unit's own sound, never a tail of another sound that goes first. When the tails there are cannot free the note's room, or after four blocks, the note is refused as before (`OP1F_EXTRA_WHY_LOAD`). A sequencer marks the part it most needs heard, a melody over a bass's tails, and marks none while that part plays on the unit's own sound. It answers 1 when noted, 0 when the card has not joined. Declare it weak: on an older base its address is 0.
- **Threads.** `op1f_extra_join` and `op1f_extra_engine_twice` from the frame function only: they log, and the join asks for memory. The note calls, `op1f_extra_first`, `op1f_extra_stop` and `op1f_extra_lost` from any function of the pack on any thread: the frame function, an input function, a sequencer's `tick`, `key`, `run` and `octave`, a `note` listener of the notes heard, on the audio thread too. They call no firmware, log nothing and never wait. The state record is read on any thread.

What you can count on:

- Four extras at once. A note on for a fifth sound takes the extra idle longest, else ends one that only rings, else is refused (`OP1F_EXTRA_WHY_TAKEN`).
- A sound's long release or echo holds its extra while it rings, so a fifth sound is refused meanwhile. An extra's echo tail lasts 11.9 s at most.
- When the sound block grows too costly, notes go missing in this order: an echo's tail first, then a new note does not start and the note held longest is let go, then one extra is faded out. What is played on the unit itself is never touched. Every note of a pack refused or let go this way is told in its lost records (`OP1F_EXTRA_WHY_LOAD`). A new note on an extra that already sounds needs room only for what one of its voices cost in the last block, so a melody on an extra can go on where a note that starts an extra would be refused. A note that has to set up its sound on an extra asks for what setting that sound up cost the last time (186,000 cycles the first time), and one sound is set up a block at most: another waits for the next block, its notes kept. A sound the guard let go stays set up: its next note asks the room of a note that starts an extra already set up, not a new setup.
- A synth extra plays note numbers as pitches: the octave keys do not move it. A drum extra takes the notes 53 to 76, its sound's 24 keys, and plays them at its sound's own octave.
- An extra plays its sound's own stock effect and stock LFO. Spring and mother exist once in the unit: while the unit's own sound or another extra has the same one, the extra plays without it. A pack's effect on that sound plays dry on the extra. A sound on a pack's [layer](layers.md) plays the stock effect under the layer. A sound whose effect or layer names a pack that is not installed plays as an extra what the unit plays for it: the stock effect as the sound's own switch stands.
- An extra's sound is added to the sound of the instrument the unit is on, behind that instrument's own effect, and goes on from there with it. A pack's [sound stage](level-6.md) in an instrument's path runs once a block, for the unit's own sound: it is not run for an extra and does not get an extra's sound. A stage at the master gets the whole.
- The extras' notes pass no dispatcher: no other pack hears them, no `notes` listener is called, and no MIDI goes out.
- When the unit goes onto an extra's sound, the extra is let go (`OP1F_EXTRA_WHY_LIVE`). A sound loaded, changed or built again while it sounds as an extra lets its notes go (`OP1F_EXTRA_WHY_STOPPED`).
- While packs are being installed, from the first file the install page sends until the unit restarts, or until no transfer has run for two seconds, the extras rest: a sounding extra fades out and its notes are told (`OP1F_EXTRA_LET_GO`), new notes are refused (`OP1F_EXTRA_WHY_INSTALL`) and `room` reads 0.
- An extra holds 32 notes at most (`OP1F_EXTRA_WHY_NOTES`). A sound on an engine that plays no notes, such as AMP, plays nothing as an extra (`OP1F_EXTRA_WHY_ENGINE`).
- A pack's engine plays as an extra when no other sound on it sounds. Beside itself (the unit's sound or another extra on the same engine) it sounds only when its pack has said so with `op1f_extra_engine_twice(card, name)` ([level 9](level-9.md#two-engines)); otherwise such a note is refused, or the extra let go (`OP1F_EXTRA_WHY_TWICE`).
- No pitch bend and no pitch offset for an extra yet.

A pack using the extras still runs on an older base if it declares the names as weak imports and checks them first; on an older base `op1f_extra_join` is 0 and no extra plays:

```cpp
extern "C" const char op1f_extra_1 OP1F_NAMED("op1f_extra_1") __attribute__((weak));
extern "C" int op1f_extra_join(const Op1fCard* card) OP1F_NAMED("op1f_extra_join") __attribute__((weak));
extern "C" int op1f_extra_note_on(const Op1fCard* card, unsigned sound, unsigned note, unsigned velocity) OP1F_NAMED("op1f_extra_note_on") __attribute__((weak));
extern "C" int op1f_extra_note_off(const Op1fCard* card, unsigned sound, unsigned note) OP1F_NAMED("op1f_extra_note_off") __attribute__((weak));
extern "C" int op1f_extra_lost(const Op1fCard* card, Op1fExtraLost* out) OP1F_NAMED("op1f_extra_lost") __attribute__((weak));
extern "C" const volatile Op1fExtraState* op1f_extra_state(void) OP1F_NAMED("op1f_extra_state") __attribute__((weak));

static volatile int joined;          // 1 once the join answered 1: never on an older base

// in the frame function, until it answers 1:
if (&op1f_extra_1 != 0 && &op1f_extra_join != 0 && !joined && op1f_extra_join(&my_card)) joined = 1;

// then from any function, once joined: note 48 on synth sound 2 (number 1), key 53 on drum sound 1 (number 8)
if (joined) {
    op1f_extra_note_on(&my_card, 1, 48, 100);
    op1f_extra_note_on(&my_card, 8, 53, 127);
}
// ... and later
if (joined) {
    op1f_extra_note_off(&my_card, 1, 48);
    op1f_extra_note_off(&my_card, 8, 53);
}

// in the frame function, once joined: what was lost, and what is free
if (joined) {
    Op1fExtraLost lost;
    while (op1f_extra_lost(&my_card, &lost)) { /* lost.sound, lost.note: that note is over */ }
    const volatile Op1fExtraState* s = op1f_extra_state();
    if (s->free == 0 || s->room == 0) { /* a new sound or a new note would be refused now */ }
}
```

The log's lines start `extra sounds:`. One line when a pack joins (`extra sounds: '<pack>' joined (1 of 8)`), one warning when the list is full. One line, `extra sounds: resting while packs are installed`, at the start of a transfer, and `extra sounds: playing again` when the extras play again (both once a pack has joined). One line when a pack did not read its lost notes in time (`... '<pack>' did not read its lost notes in time: <n> record(s) dropped in all`), once a period at most. A line when the memory for a String engine's lines or for a delay or cwo effect is refused. Now and then, only when their numbers moved: a line for each extra that rendered (its sound, engine type and cycles a block), the counts (`notes on`, `off`, `refused` with the last reason in words, `let go`, and `effect left out`, the blocks an extra played without its effect because a spring or mother already served another sound), and the load guard's limits, counts (with the tails shortened for a sound that goes first) and cost.

The example [`duet`](../examples/duet/README.md) shows it: each synth note doubled an octave lower on the next synth sound, with a hit on the first drum sound.

### Base 60: the effects hidden

Some packs leave the unit's own effects out of the unit's effect lists: an owner who never uses DELAY or PHONE wants them gone from shift + T3. A pack could patch how the list is made on its own, but two packs cannot patch the same place of the firmware, and a pack that makes a list of the unit's effects of its own (a train's wagon picker, say) could only follow one such pack by its name. The base holds the place once instead and hands it to any number of packs: each pack gives the base a function that says which of the unit's effects to hide, the base leaves out of the lists what any of them hides, and any pack can ask the base which effects the lists show.

- **The effects.** The calls name the unit's effects by the firmware's number, `type`: 0 delay, 1 grid, 2 punch, 3 phone, 4 spring, 5 mother, 6 nitro, 7 cwo, 8 vocoder, 9 terminal, 10 fazer (`OP1F_EFFECT_TYPES`, 11).
- **Joining.** From its frame function, a pack calls `op1f_effect_hide_join(card, fn)` once. It answers 1 when `fn` is on the list (joined now, or already), and 0 when `card` or `fn` is 0 or the list is full (`OP1F_EFFECT_HIDE_JOINS`, 8 functions). A second call with the same function changes nothing, so a pack may call it every frame until it answers 1. There is no leave: a pack that hides nothing answers 0 for every type.
- **The function.** `fn(type)` answers not 0 to hide the unit's effect `type`, and 0 to leave it to the others. The base asks it while the unit makes its effect list, on the thread that opens the list, and in `op1f_effect_shown`, on the caller's thread. It reads the pack's own words (single words where another thread writes them) and answers: no logging, no files, no calls to the base or the firmware, no waiting.
- **The lists.** The unit's effect list is the one list of effects it shows for a synth sound (shift + T3), a drum sound and the master on the mixer. The unit makes it once and keeps it. It is made again at its next opening after a function joins, and after a pack calls `op1f_effect_hide_changed()` from its frame function: a pack whose answers change calls it then. The list never shows the vocoder, and shows fazer only while the unit has it unlocked, whatever the functions answer. When every effect the list could show is hidden and no pack's effect has a row, the list hides nothing, so that it is never empty.
- **What stays.** A pack's effect has a row of its own in the lists, under its own name, and is never hidden this way, even when it stands on a hidden effect. A sound whose effect is hidden still loads, plays, shows its effect's page and saves: hidden means out of the list only. Its list opens on the first row and picks nothing until the blue knob turns.
- **Asking.** `op1f_effect_shown(type)` answers 1 when the unit's effect list shows the unit's effect `type` as things stand, and 0 when it leaves it out: a joined function hides it, it is the vocoder, or it is fazer while locked. A type past the unit's answers 1. From any thread.
- **The log.** One line when a card's function joins (`effects hidden: '<pack>' joined (1 of 8)`), one warning when the list is full.

A pack that hides effects, or one that asks, still runs on an older base if it declares the names as weak imports and checks them first. On an older base nothing is hidden by the base, and a pack that asks treats every effect as shown:

```cpp
extern "C" const char op1f_effect_hide_1 OP1F_NAMED("op1f_effect_hide_1") __attribute__((weak));
extern "C" int op1f_effect_hide_join(const Op1fCard* card, Op1fEffectHideFn fn) OP1F_NAMED("op1f_effect_hide_join") __attribute__((weak));
extern "C" int op1f_effect_shown(unsigned type) OP1F_NAMED("op1f_effect_shown") __attribute__((weak));

static volatile unsigned hidden;                      // bit t: the unit's effect t hidden, set by the frame function
static int my_hide(unsigned type) { return (hidden >> type) & 1u; }

// in the frame function, until it answers 1:
if (&op1f_effect_hide_1 != 0 && &op1f_effect_hide_join != 0 && !joined) joined = op1f_effect_hide_join(&my_card, my_hide);

// in a pack that makes its own list of the unit's effects:
int shown = &op1f_effect_shown != 0 ? op1f_effect_shown(type) : 1;
```

The base's place is in the firmware's walk of a catalog list at `0x8d4f135a`, once a row, where the walk leaves out a locked fazer ([the change list](changes.md)). A pack that patches that place directly would take it from the base (see [two packs at one place](level-6.md#two-packs-at-one-place-of-the-firmware)): join the list instead.

### Base 61: the late paint call

The base calls the cards' frame functions once a frame in the order of the pack files' names. A pack that paints marks on a stock screen from its frame function, such as a mark on each tape track, is covered when a pack later in that order paints the whole screen. From base 61 a pack may join a late function: the base calls it once a frame after every card's frame function, so what it paints lies over what they painted.

- **Joining.** From its frame function, a pack calls `op1f_late_join(card, fn)` once, with `fn` an `Op1fLateFn`, `void fn(const Op1fFrame* frame)`. It answers 1 when `fn` is on the list for that card (joined now, or already: a second call with the same card and function changes nothing), and 0 when `card` or `fn` is 0, the card is not one of the cards the base serves, or the list is full (`OP1F_LATE_JOINS`, 16 functions). There is no leave: a function with nothing to paint in a frame returns at once.
- **The call.** Each frame, after every card's frame function and before the unit's own popups are drawn over a pack's page, the base calls each joined function in the order they joined, with the same `Op1fFrame` the frame functions got. It calls only a function whose card's frame function was called in this frame: a card switched off or left out is passed by, and so is every card in a frame in which the base calls no frame function. A function joined during these calls is called from the next frame on. Two late functions paint in the order they joined, so the later one's marks lie over the earlier one's.
- **Inside it.** Everything a frame function may do works the same way: the paint helpers on the frame's `canvas`, text, files, the log and the page calls. The base counts the call as one of the card's own, as it does its frame function, and adds its time to the card's frame call in its measure: the log's `frame call` line counts a frame function and its late functions together, so every limit the base keeps per card applies to both together.
- **Threads.** The display thread only: join from the frame function. Like a frame function, the late function must return promptly, because the display waits on it.
- **The log.** One line when a card's function joins (`late paint: '<pack>' joined (1 of 16)`), and one warning the first time the list is found full.

A pack using the late paint call still runs on an older base if it declares the names as weak imports and checks them first; on an older base it paints from its frame function instead:

```cpp
extern "C" const char op1f_late_1 OP1F_NAMED("op1f_late_1") __attribute__((weak));
extern "C" int op1f_late_join(const Op1fCard* card, Op1fLateFn fn) OP1F_NAMED("op1f_late_join") __attribute__((weak));

static void my_marks(const Op1fFrame* now) { /* paint the marks on now->canvas */ }
static int late;                     // 1 once the join answered 1: never on an older base

// in the frame function:
if (!late && &op1f_late_1 != 0 && &op1f_late_join != 0) late = op1f_late_join(&my_card, my_marks);
if (!late) my_marks(now);            // an older base, or a full list: paint here as before
```

### Base 71: the tape's place and a capture

A pack that bounces a track, prints an effect or follows the loop needs two things the stock tape does not hand out: the tape's exact place and the loop's ends, and the sound of one track as the master plays it, after the master effect, frame by frame. This part gives both. The base only listens: the pack plays the tape itself, or leaves that to the owner. Writing back into the tape is not part of this base; it is [base 72](#base-72-a-write-into-a-tape-track)'s.

- **The tape now.** `op1f_tape_now(now)` fills an `Op1fTapeNow` record and answers 0. It may be called from any thread, the audio thread included: it reads a few words, takes no lock and calls nothing. The caller sets `now->bytes` to the record's size, 32 or more; the base fills at most that many bytes and sets `bytes` to what it filled. It answers not 0, and writes nothing, when `now` is 0 or `bytes` is under 32. The record holds `place` (the first frame of the block the tape reads next; while the loop is on and the tape goes back to its start at its end, `place` is inside the loop as the tape plays it, below `loop_out`: a place at or past `loop_out` is given as `loop_in + (place - loop_out)` modulo the loop's length), `fraction` (the place's sixty-fourths of a frame, 0 to 63; 0 whenever the tape stands on a whole frame, and after the loop's return; after a stop the tape plays between two frames, `fraction` not 0, until the loop's return or a jump), `loop_in` and `loop_out` (the loop plays `loop_in` to `loop_out - 1`, and the frame after `loop_out - 1` is `loop_in`), `flags`, `track` (the selected track, 0 to 3 for tracks 1 to 4) and `blocks` (the 64-frame blocks the tape has read since the start; it grows while the tape moves). `flags` holds `OP1F_TAPE_LOOP` (the loop is on), `OP1F_TAPE_PLAYS`, `OP1F_TAPE_RECORDS`, `OP1F_TAPE_WINDS`, `OP1F_TAPE_REVERSE` `OP1F_TAPE_NORMAL` (it moves forward at normal speed, one frame a frame) and `OP1F_TAPE_MOVES` (it moves at all: it plays, winds, or still slows down after the stop key; clear once it stands still). The values are read one after the other: on a thread other than the audio thread, `place` and `blocks` may belong to two blocks 1.5 ms apart.
- **Real time only.** A capture is taken while the tape plays the range once, forward at normal speed, in real time: there is no faster way. It works on tracks 1 to 4 (`track` 0 to 3). A range of `frames` frames needs 8 bytes a frame (352,800 bytes a second), so a 32 MiB ask of working memory holds about 95 seconds; a longer range is captured in pieces, one pass each: each piece is a capture of its own, taken once the one before is done, with the next `from` and the buffer further on (or the same buffer once the pack has read it out).
- **Taking a capture.** From its frame function, a pack calls `op1f_tape_capture(card, capture)` with an `Op1fTapeCapture`: `bytes` (the record's size, 32 or more), `track`, `from` (the first frame), `frames` (how many: `from` to `from + frames - 1`), `lead`, `flags`, `buffer` (`2 x frames` words, left then right, Q1.31, as a stage's block; on 4 bytes) and `room` (the buffer's size in bytes, `8 x frames` or more). The base keeps a copy of the record, so the pack may reuse the record at once; the buffer is the base's to write until the capture is done, failed or ended. It answers 0 when taken. It answers `OP1F_TAPE_CAPTURE_REFUSED`, with a line in the log that says why and nothing changed, when there is no card or record, `bytes` is under 32, `track` is over 3, `frames` is 0, a flag is not known, `from + frames` is past the tape's end (`OP1F_TAPE_FRAMES`, 15,876,000 frames: 6 minutes at 44,100 a second), `buffer` is 0 or not on 4 bytes, `room` is under `8 x frames`, the tape records, the disk mode is open, the loop is on and the range runs over the loop's end (`from < loop_out < from + frames`: the tape would never play it in order), or eight other packs keep the state of a capture of theirs. It answers `OP1F_TAPE_CAPTURE_BUSY` while a capture, this card's or another's, waits or runs: one at a time on the unit.
- **Waiting.** A taken capture waits. From the next block on, while the tape moves, the base lowers the three other stock tracks to silence, after every pack's tape gain ([base 56](#base-56-the-tape-gain)), and `op1f_tape_gain()` says 0 for tracks 5 to 8. Tracks 5 to 8 fall silent only when the pack that plays them applies `op1f_tape_gain()` to them; `8 tracks` up to version 21 does not, so with it they are heard in the capture as they play: leave them empty, or mute them, for a capture. With `OP1F_TAPE_CAPTURE_QUIET` in `flags` it also leaves out the synth's and the drum's sound, after their effects and their stages, extra sounds ([base 59](#base-59-extra-sounds)) included, but never while the tape records: a recording fails the capture and keeps the synth and the drum from its first moment. The capture runs when three things hold: the tape has moved `OP1F_TAPE_CAPTURE_SETTLE` (4,096) plus `lead` frames since the capture was taken (64 frames a block it moves, whatever its speed; the settle time is what the other tracks need to fade out), it moves forward at normal speed on a whole frame (or comes back to a whole frame at the loop's return; between two frames too with `OP1F_TAPE_CAPTURE_BETWEEN`, below), and it reaches frame `from`. While it waits the tape's place may go anywhere, and waiting has no time limit: the pack ends it when the owner gives up. If the place does not follow on right after the block that began the capture, it waits again and its frames are forgotten.
- **When it begins.** The frames the tape moves are counted from the take, so the capture begins the first time the tape reaches `from` after it has moved `OP1F_TAPE_CAPTURE_SETTLE + lead` frames. A loop played over and over is the usual case: with `from` at the loop's start, the capture takes the first pass that starts at least `OP1F_TAPE_CAPTURE_SETTLE + lead` frames after the take. A take made while the tape stands at the loop's start waits one pass and takes the second (a later one when the loop is shorter than `OP1F_TAPE_CAPTURE_SETTLE + lead` frames, about a tenth of a second with no `lead`). With the loop off, the tape must be playing at least `OP1F_TAPE_CAPTURE_SETTLE + lead` frames before it reaches `from`; a take made at `from` itself, or just before it, waits until the tape comes to `from` again. To hear the loop as it sounds when it has played once already (an echo's tail from its end into its start), give a `lead` of a pass's length.
- **A master effect's tail.** The settle is the time the other tracks take to fade out; it does not wait for the master effect. A delay or reverb on the master still rings with what played before the take, and that ring is in the first frames of the capture. For a master effect with a long tail, give a `lead` as long as the tail.
- **Between frames.** After a stop the tape plays between two frames (`fraction` not 0 in `op1f_tape_now`) until the loop's return or a jump. A capture does not begin there unless `OP1F_TAPE_CAPTURE_BETWEEN` (2) is in `flags`: with the loop on it begins after the loop's return, and with the loop off it waits until a jump puts the tape back on a whole frame. With `OP1F_TAPE_CAPTURE_BETWEEN` it begins between frames too, and frame `f` of the buffer is then the sample the tape reads `fraction` sixty-fourths of a frame after frame `f`, under one frame late.
- **Running.** Each frame the master hears after the master effect, after every pack's stage there (as a listening stage hears it), goes into `buffer` at `2 x (frame - from)`, until frame `from + frames - 1`. The capture follows the tape frame by frame, across the loop's return in the middle of a block too.
- **Done.** `op1f_tape_capture_state` answers `OP1F_TAPE_CAPTURE_DONE`, all `frames` frames are in the buffer, and the other tracks, the synth and the drum are heard again from the block it ended. Once the last frame is written and the tape plays on (or stops) after it, the capture is done even when the tape records, another tape is loaded or the disk mode opens right after that last frame.
- **The failures.** A running capture fails, keeping the frames written so far, when the tape stops or winds (`OP1F_TAPE_CAPTURE_STOPPED`), when its place does not follow on: a jump, the loop's ends moved, the loop's return inside the range (`OP1F_TAPE_CAPTURE_JUMPED`), or when it leaves normal forward speed (`OP1F_TAPE_CAPTURE_SPEED`). A waiting or running capture fails when the tape records (`OP1F_TAPE_CAPTURE_RECORDED`), and when another tape is loaded or the disk mode opens (`OP1F_TAPE_CAPTURE_LEFT`). In every failure the other tracks are heard again.
- **The state.** `op1f_tape_capture_state(card, frames)`, from any thread, answers the card's state: `OP1F_TAPE_CAPTURE_NONE` (0: never taken, or ended), `_WAITING` (1), `_RUNNING` (2), `_DONE` (3), or the failures above (`_STOPPED` -1, `_JUMPED` -2, `_SPEED` -3, `_RECORDED` -4, `_LEFT` -5). When `frames` is not 0, the frames written into the buffer so far are put there. A done or failed capture keeps its state until the card ends it or takes a new one.
- **Ending it.** `op1f_tape_capture_end(card)`, from the pack's frame function, ends the card's capture in any state; its state is `OP1F_TAPE_CAPTURE_NONE` after it, and the base writes no more into its buffer. The base keeps the states of eight packs' captures at most, so a pack ends its capture once it has read what it needs.
- **What a frame holds.** Frame `f` of the buffer holds what the master hears at the sample the tape plays frame `f` (with `OP1F_TAPE_CAPTURE_BETWEEN`, a fraction of a frame later): the tape's own playback, the track's level and pan in the mixer, any pack's tape gain on that track, the loop's crossfade at its return, the master effect and the stages after it, and in the first frames a master effect's tail of what played before the take. A pack that bounces a track and puts the buffer back on it, or plays it again, puts these in a second time.
- **The log.** One line when a capture is taken, one when it is refused (and why), one when it is done or fails. Nothing is said on the audio thread.

A pack that uses this part still runs on an older base if it declares the names as weak imports and checks the mark first; on an older base `op1f_tape_capture` is 0 and nothing is captured:

```cpp
extern "C" const char op1f_tape_capture_1 OP1F_NAMED("op1f_tape_capture_1") __attribute__((weak));
extern "C" int op1f_tape_now(Op1fTapeNow* now) OP1F_NAMED("op1f_tape_now") __attribute__((weak));
extern "C" int op1f_tape_capture(const Op1fCard* card, const Op1fTapeCapture* capture) OP1F_NAMED("op1f_tape_capture") __attribute__((weak));
extern "C" int op1f_tape_capture_state(const Op1fCard* card, unsigned* frames) OP1F_NAMED("op1f_tape_capture_state") __attribute__((weak));
extern "C" void op1f_tape_capture_end(const Op1fCard* card) OP1F_NAMED("op1f_tape_capture_end") __attribute__((weak));

// in the frame function: capture one pass of the loop on track 1 into the pack's working memory (my_room bytes,
// 8 a frame). It begins on the first pass that starts at least OP1F_TAPE_CAPTURE_SETTLE (4,096) frames after the
// take: taken while the tape stands at the loop's start, it waits one pass and takes the second.
if (&op1f_tape_capture_1 != 0 && &op1f_tape_capture != 0) {
    if (!taken) {
        Op1fTapeNow now = { sizeof now };
        if (op1f_tape_now(&now) == 0 && (now.flags & OP1F_TAPE_LOOP) != 0 && now.loop_out > now.loop_in
            && now.loop_out - now.loop_in <= my_room / 8) {
            Op1fTapeCapture c = { sizeof c, 0, now.loop_in, now.loop_out - now.loop_in, 0, OP1F_TAPE_CAPTURE_QUIET, my_buffer, my_room };
            taken = (op1f_tape_capture(&my_card, &c) == 0);
        }
    } else {
        unsigned got = 0;
        int st = op1f_tape_capture_state(&my_card, &got);
        if (st == OP1F_TAPE_CAPTURE_DONE) { use(my_buffer, got); op1f_tape_capture_end(&my_card); taken = 0; }
        else if (st < 0) { op1f_tape_capture_end(&my_card); taken = 0; }   // the tape stopped, jumped, recorded...
    }
}
```

### Base 72: a write into a tape track

A pack that bounces a track takes a capture of it ([base 71](#base-71-the-tapes-place-and-a-capture)), works on it or not, and puts it back over the same range; a pack that prints an effect or renders a part of its own does the same with frames it made. This part makes that write. The pack hands the base a buffer of frames, and the base puts them into one of tape tracks 1 to 4 over the range, as one step of the unit's own undo: the tape key held with the left arrow brings back what the track held there, as after the unit's own edits, and the right arrow brings the write back again. A capture's buffer goes back as it came, in the same layout. It also carries what the capture heard (base 71, "What a frame holds"): the track's level and pan in the mixer, the master effect and the stages after it are in the frames, and the track written back plays through them again.

- **The tape stands.** A write is made only while the tape stands: it does not play, record or wind, and it no longer slows down after the stop key. The tape slows down for about two seconds after the stop key; it stands once `op1f_tape_now` (base 71) no longer shows `OP1F_TAPE_MOVES`. A tape must be loaded and the disk mode shut.
- **Taking a write.** From its frame function, a pack calls `op1f_tape_write(card, write)` with an `Op1fTapeWrite`: `bytes` (the record's size, 24 or more), `track` (0 to 3: tracks 1 to 4), `from` (the first frame written), `frames` (how many: `from` to `from + frames - 1`), `buffer` (`2 x frames` words, left then right, Q1.31, as a stage's block and as a capture's buffer comes; on 4 bytes) and `flags` (0: this base knows none). The base keeps a copy of the record, so the pack may reuse the record at once; the buffer it reads later (below). It answers 0 when taken.
- **Refused.** It answers `OP1F_TAPE_WRITE_REFUSED` (1), with a line in the log that says why and nothing changed, when there is no card or record, `bytes` is under 24, `track` is over 3, `frames` is 0, `from + frames` is past the tape's end (`OP1F_TAPE_FRAMES`, 15,876,000 frames), `buffer` is 0 or not on 4 bytes, `flags` names a flag this base does not know, the tape records, winds, plays or still slows down after the stop key, the disk mode is open, no tape is loaded, or eight other packs keep the state of a write of theirs (below, "Ending it"). It answers `OP1F_TAPE_WRITE_BUSY` (2), with a line in the log too, while a write, this card's or another's, or a capture (base 71) waits or runs: one at a time on the unit. For the same reason, from base 72 on a capture taken while a write waits or runs answers `OP1F_TAPE_CAPTURE_BUSY`, with the line `tape capture: '<pack>' refused: a write waits or runs`.
- **The write.** A taken write waits for the key thread's next turn, which the base asks for at once: it comes within milliseconds. There the whole write is made in one go. Words `2 x (f - from)` (left) and the next (right) of `buffer` replace what the track holds at frame `f`, for every frame from `from` to `from + frames - 1`, as they are: no level and no fade at the range's ends. A fade there, if the pack wants one, is in its buffer.
- **The buffer.** The buffer is the base's to read while the state is `OP1F_TAPE_WRITE_WAITING`. Keep it as it is until the state is something else; then free it or change it.
- **Done.** `op1f_tape_write_state` answers `OP1F_TAPE_WRITE_DONE` (2), and the track plays the new frames from then on. The tape key held with the left arrow brings back what the track held, and the right arrow the write again, as for the unit's own edits. Like them, the write may let the oldest undo steps go to make its room, and after a restart the unit offers no undo of it: the written frames stay. Nothing else changes: the other tracks, the track outside the range, the clips, the mixer, the effects and the unit's clipboard stay as they were. Until the unit has saved the tape, which it does by itself once it is idle, a power cut leaves the track as it was.
- **Not written.** Each of these comes with a line in the log, and leaves the track as it was: `OP1F_TAPE_WRITE_UNIT_BUSY` (-1: the unit's own edits were at work or one was queued, the tape still held audio the unit had not yet saved, which it does by itself once it is idle, or another pack's edit holds the undo step; ask again later), `OP1F_TAPE_WRITE_MOVED` (-2: the tape played, recorded or wound before the turn), `OP1F_TAPE_WRITE_ROOM` (-3: the tape has not room enough for the write even with every older undo step let go; the base then lets none go), `OP1F_TAPE_WRITE_FAILED` (-4: the write itself failed and was undone) and `OP1F_TAPE_WRITE_LEFT` (-5: another tape was loaded, or the disk mode opened).
- **After a failed write.** After `OP1F_TAPE_WRITE_FAILED` the track is as it was, but until the next edit the unit's redo (the tape key held with the right arrow) would bring back the part written before the write stopped. Tell the owner on the pack's page not to press it.
- **The state.** `op1f_tape_write_state(card)`, from any thread, answers the card's state: `OP1F_TAPE_WRITE_NONE` (0: never taken, or ended), `_WAITING` (1: taken, made at the key thread's next turn), `_DONE` (2), or one of the five above (`_UNIT_BUSY` -1, `_MOVED` -2, `_ROOM` -3, `_FAILED` -4, `_LEFT` -5). A done or unwritten write keeps its state until the card ends it or takes a new one.
- **Ending it.** `op1f_tape_write_end(card)`, from the pack's frame function, puts the card's state back to `OP1F_TAPE_WRITE_NONE`, and a write that still waits is withdrawn: nothing is written. When the key thread has already begun it, it runs to its end, and the state stays `OP1F_TAPE_WRITE_WAITING` until then (a fraction of a second), then becomes `OP1F_TAPE_WRITE_NONE`: here too, free or change the buffer only once the state is not `_WAITING`. The base keeps the states of eight packs' writes at most, so a pack ends its write once it has read the state.
- **The log.** The lines start `tape write:`. One line when a write is taken (`tape write: '<pack>' taken: track 1, frames 0 to 44099`) or refused, a busy answer included (`tape write: '<pack>' refused: the tape moves`); one when it is done, not written (its state's number and why, the range as it was), failed (undone, and the redo that would bring the part back), or withdrawn before its turn.

A pack that uses this part still runs on an older base if it declares the names as weak imports and checks the mark first; on an older base `op1f_tape_write` is 0 and nothing is written:

```cpp
extern "C" const char op1f_tape_write_1 OP1F_NAMED("op1f_tape_write_1") __attribute__((weak));
extern "C" int op1f_tape_write(const Op1fCard* card, const Op1fTapeWrite* write) OP1F_NAMED("op1f_tape_write") __attribute__((weak));
extern "C" int op1f_tape_write_state(const Op1fCard* card) OP1F_NAMED("op1f_tape_write_state") __attribute__((weak));
extern "C" void op1f_tape_write_end(const Op1fCard* card) OP1F_NAMED("op1f_tape_write_end") __attribute__((weak));
// op1f_tape_now and the capture's names: declared weak as in base 71's example

// in the frame function: a capture of track 1, my_from to my_from + my_frames - 1, is done into my_buffer (base 71's
// example), and the pack has worked on it (bounce = 1). Put it back over the same range once the tape stands.
if (&op1f_tape_write_1 != 0 && &op1f_tape_write != 0 && bounce) {
    if (!writing) {
        Op1fTapeNow now = { sizeof now };
        if (op1f_tape_now(&now) == 0 && (now.flags & OP1F_TAPE_MOVES) == 0) {   // stands: no longer slowing down
            Op1fTapeWrite w = { sizeof w, 0, my_from, my_frames, my_buffer, 0 };
            writing = (op1f_tape_write(&my_card, &w) == 0);
        }
    } else {
        int st = op1f_tape_write_state(&my_card);
        if (st != OP1F_TAPE_WRITE_WAITING) {          // until then my_buffer is the base's to read: keep it as it is
            if (st == OP1F_TAPE_WRITE_FAILED) dont_press_redo = 1;   // the track as it was: the page tells the owner not to press tape + right arrow
            op1f_tape_write_end(&my_card);
            writing = 0;
            bounce = 0;                               // done, or not written (after UNIT_BUSY the pack may ask again later)
        }
    }
}
```

### Base 73: paint under the unit's notices

The base calls the cards' frame functions once a frame after the unit has drawn the screen. On a pack's page the unit's own popups and notices are drawn over what they paint ([level 4](level-4.md#the-units-own-popups-over-your-page)); on a stock screen what they paint lies over those notices. A pack that recolours or restyles a stock screen must never cover them. From base 73 a pack may join an under function: the base calls it once a frame after the unit has drawn the screen and before the unit's own popups and notices are drawn, on every screen, so what it paints always lies under them.

- **Joining.** From its frame function, a pack calls `op1f_under_join(card, fn)` once, with `fn` an `Op1fUnderFn`, `void fn(const Op1fFrame* frame)`. It answers 1 when `fn` is on the list for that card (joined now, or already: a second call with the same card and function changes nothing), and 0 when `card` or `fn` is 0, the card is not one of the cards the base serves, or the list is full (`OP1F_UNDER_JOINS`, 16 functions). There is no leave: a function with nothing to paint in a frame returns at once.
- **The call.** Each frame, once the unit has drawn the screen, the base calls each joined function in the order they joined, with the same `Op1fFrame` the frame functions get. It calls them before the unit's own popups and notices are drawn (octave, count-in, undo, save, help, the sequencer-off notice, the power-off countdown and the others) and before any card's frame function, on every screen: a stock screen and a pack's page alike. It calls only a function whose card's frame function is called in this frame: a card switched off or left out is passed by, and so is every card in a frame in which the base calls no frame function. A function joined in one frame is first called in the next. Two under functions paint in the order they joined, so the later one's paint lies over the earlier one's, and what the frame functions paint lies over both. What frame functions and late functions paint stays where it was: on a stock screen over the notices, on a pack's page under them. While at least one function is joined, the base holds the unit's popups on a stock screen until the joined functions have painted; with none joined, nothing changes. The hold is asked a frame ahead: in the first frame in which a joined card's frame function is called (after the card was switched on, say), its under function's paint may lie over a popup once.
- **Inside it.** The function paints with the paint helpers on the frame's `canvas`, as a frame function does. `canvas` is 0 while the base's confirmation overlay is requested or visible: paint nothing then. `frame->screen` says which screen is shown, and the function decides itself whether it paints on that screen: the base calls it on every one. The base adds its time to the card's frame call in its measure: the log's `frame call` line counts a frame function, its late functions and its under functions together.
- **Threads.** The display thread only: join from the frame function. Like a frame function, the under function must return promptly, because the display waits on it. A fault inside it stops the display: start the unit with the help key held to come back without packs ([packs](packs.md), "The safe start").
- **The log.** One line when a card's function joins (`under paint: '<pack>' joined (1 of 16)`), and one warning the first time the list is found full. The first times one of the unit's own popups is drawn over the paint under it, a line says so: `under paint: the unit's own popup of screen <n> drawn over the paint under it; <k> time(s) since the start`.

A pack using the under paint call still runs on an older base if it declares the names as weak imports and checks them first; on an older base it paints from its frame function instead, and on a stock screen its paint then lies over the unit's notices:

```cpp
extern "C" const char op1f_under_1 OP1F_NAMED("op1f_under_1") __attribute__((weak));
extern "C" int op1f_under_join(const Op1fCard* card, Op1fUnderFn fn) OP1F_NAMED("op1f_under_join") __attribute__((weak));

static void my_look(const Op1fFrame* now)
{
    if (now->canvas == 0 || now->screen != 42) return;   // the confirmation overlay, or not the tempo screen
    /* recolour the tempo screen on now->canvas */
}
static int under;                    // 1 once the join answered 1: never on an older base

// in the frame function:
if (!under && &op1f_under_1 != 0 && &op1f_under_join != 0) under = op1f_under_join(&my_card, my_look);
if (!under) my_look(now);            // an older base, or a full list: paint here, over the unit's notices
```

### Base 77: the sound's block split, and what is free

From base 77 the base splits each sound block into the parts the owner reads on PERFS: the unit's own (the live sound's engine, its effect and LFO (`SOUND FX`, where `FX AND LFO`), the master effect (`MASTER FX`), the tape, each extra sound of base 59, and THE REST, the block less every other part) and each pack's part, named by its pack and by where it runs (`ENGINE`, `EFFECT`, `STAGE`, `LFO`, `MASTER`, `EXTRA n`). A pack's part is taken off the unit's part it runs inside (a pack's engine off the engine, fx train's train off the effect, a pack's master effect off the master effect), so that the parts add up to the block. Each part has its average over the last four seconds (NOW) and its share of the heaviest moment (PEAK).

- **The heaviest moment** is the guard's own measure: in each window of 512 blocks (about three quarters of a second) the eighth heaviest block, and of those windows the heaviest since the start or since PERFS asked for new peaks, from base 88 [for each sound apart](#base-88-the-room-of-the-sound-in-play). A single block that is heavy by itself (a sound built in one block) makes no moment; eight such blocks in a window are what the guard switches a part off for.
- **`unsigned op1f_sound_free()`**: per mille of a block the unit has free under the guard's line (900) at its heaviest moment replayed with what runs now: over the parts that run now (the unit's own always; an extra sound or a pack's engine, which may rest between notes, while it ran in the last four seconds; a pack's effects, stages or waves at one place, together, while they ran in them and still run, so that an effect passed over, such as a wagon walked past, counts no more once it stopped, unless another effect of the same pack still runs on that sound), each counts the larger of its share in the moment and its second heaviest block in the last four seconds, so that a part added after the moment counts once it ran two blocks, a part gone drops out, and one stray heavy block (a sound built when you switch sounds) holds no room back; at least 0, and 900 before the first four seconds. Example: a moment of engine 500, effect 20 and the rest 80 is 600; a pack effect coupled since raises the effect's second heaviest block to 100, so the replay is 680 and 220 is free. A pack that adds sound work (a wagon of fx train) asks it before it adds, so that it refuses only what the unit cannot take. From the display thread; the figure changes once a period (four seconds), from base 88 also when another sound comes into play, other effects run or a heavier moment comes. Declare it weak with its mark, `op1f_sound_free_1`, so that a pack still runs on an older base:

```c
extern "C" unsigned op1f_sound_free() __attribute__((weak));
extern "C" const unsigned op1f_sound_free_1 __attribute__((weak));
unsigned room = (&op1f_sound_free_1 != 0) ? op1f_sound_free() : 900;   // an older base: no figure
```

- **What happened.** Each ask left out and each part switched off since the start, at the start too, is kept for PERFS's WHAT HAPPENED, the newest four (a part that comes back takes none away): its pack, the kind of part (stage, effect, engine, drum engine, LFO wave, memory ask), where it ran (`SYNTH 2`, `DRUM`, `MASTER`, when known), the second it happened, and by the red box's reason:
  - `SOUND BUDGET FULL`: the mean whole block of the blocks that ran over, the part's level before them and in them, and their split, per mille, the largest first: the unit's own parts (`SYNTH` or `DRUM`, `SOUND FX`, `MASTER FX`, `TAPE`, `THE REST`) and the packs that held the most, the part's own pack among them.
  - `TOO SLOW` (up to base 84 also `TOO SLOW, UNTIL RESTART`): the whole of the block of that one call, the part's level before, and the call.
  - `NO MEMORY LEFT`: the bytes the ask asked for, the bytes free then, and the packs that held the most, in KB; a stage left aside for its memory, the same figures.
  - `TOO MANY SOUND PACKS`, `ITS FILE IS NOT IN ORDER`: the pack and the reason.
- **The log.** Once a period when the parts change, through the quiet gate: `usage: stack synth N: <now>/<peak>; <part> [<where>] <now>/<peak>; ...`, per mille, the largest peak first.

### Base 76: nothing switched off for what a pack declares

Until base 75 the base judged a pack by the cycles it declares: at the start it let sound stages in only while their declarations together stayed within 174,000 cycles a block, so a pack that claimed much and used little could keep a later pack's stage out (the red box said `SOUND BUDGET FULL`); and while the unit played it switched off any stage, effect, engine or LFO wave whose calls went past twice what it declared. Base 76 drops both. Every pack starts, and a part is switched off only when the unit's sound really runs out of time while it plays:

- **The guard.** The base takes each audio block's whole time, the unit's own sound and every pack's parts together, as the PERFS page shows it. When eight blocks within 512 (about three quarters of a second) take more than 90 % of a block's time, the sound is about to crackle, and one part goes: the part whose measured cost grew the most against the blocks before, or, when none grew (the unit's own sounds took the time), the heaviest; a part that did not run in the last of those blocks (already off, or silent) is not chosen. A sound still over loses its next part at the next eight blocks. When the unit's own sound alone runs past the line, so that switching every pack part off would not bring it back, no part goes, and the log says so.
- **The parts.** A sound stage, an effect at one place (or inside a pack's rack), a synth engine, a drum engine, an LFO layer's wave. Up to base 84 each stayed off: a stage, an engine and a drum engine until the next start, an effect until an effect is picked at its place again, a wave until its row is picked again. From base 85 each can come back without a restart ([base 85](#base-85-a-part-switched-off-comes-back)).
- **What stays.** One call over the hard limit still switches a part off at once (290,000 cycles for a stage, an effect or a wave, 120,000 for one render of an engine): a part stuck in one call. A declared cost outside its range still makes the ask not in order, and the seventeenth stage is still left aside. Memory is held and refused as before.
- **On the screen.** The red box names the pack of a part switched off, any of the five kinds: `SOUND BUDGET FULL` for the guard's; for one call over the limit `TOO SLOW` (up to base 84 a stage or an engine said `TOO SLOW, UNTIL RESTART`); and under them `MOST HELD BY` the one or two packs that took the most of the blocks that ran over, each at least 2 % of a block. A pack leaves the box when each of its parts the box counted is back. A pack whose part comes back leaves the box, and PERFS shows it running again.
- **The log.** `guard: the sound ran past 90% of its block eight times in a window (the most <n> cycles of 580498): a part of '<pack>' switched off, <n> cycles a block in those blocks, <n> before`, then the part's own line from its unit.
- **What a pack declares** is kept as information: the registration lines say it, and packs and tools may read it (fx train counts a wagon at its declaration until it has measured it). Requires nothing of a pack.

### Base 75: what each pack costs, on a page

When the base switches a pack's part off or leaves it aside ([the red box of base 70](level-6.md#the-lines-the-base-writes)), the next question is which pack costs the most. From base 75 the settings answer it: an eighth entry, PERFS, under PACKS in the left list (shift + COM, then T1). Its right pane sums up the unit (SOUND, PEAK, FREE, how many packs are off, or NOT MEASURED until the first four seconds have passed); a click of the ochre knob there opens a page of the base's own.

- **What is measured.** The base times every part of a pack it calls and counts it to that pack, measured while the unit runs, never what the pack declares. SOUND is the processor's time a pack's parts take on the sound's thread: its sound stages, its effects (in the unit's lists or run inside another pack, then counted to the effect's own pack, not to its host), its synth and drum engines (an extra sound's render included), its LFO waves and the calls the base makes to it (a call that another pack's call or the sound's work interrupts gives that time back). SCREEN is the time its frame, late and under functions take on the display thread. MEMORY is the pack's own loaded size and the working memory it holds now: its asks at the start, live [on-demand blocks](level-6.md#on-demand-working-memory) and the blocks of its effects and engines.
- **Now and peak.** NOW is the average of the last four seconds, as a share of the whole processor (SOUND) or of the display thread (SCREEN). PEAK is the heaviest single sound block, as a share of one block's time, or the heaviest single frame, as a share of a frame's time, since the start or since the red knob's click asked for new peaks: a pack that took longer than a block in one call shows above 100%, which is what makes the sound crackle and gets a stage switched off. The start's first 24 seconds, where packs read their files and draw their first screens, give no SCREEN peak.
- **The page.** On top, the unit's whole sound load (the unit's own share in grey, the packs' in blue, a red mark at the peak) and the memory held and free. Then one row a pack, costliest first: a blue bar and figure for SOUND, an ochre one for SCREEN (filled to NOW, a paler part and a mark to PEAK), and its memory. A pack whose ask lost its place leads the list in red with base 70's reason; the packs that cost the least fold into one row, N MORE, which a blue click unfolds: its NOW figures are added up (ALL TOGETHER), its PEAK figures are the highest among them (THEIR HIGHEST: peaks of different moments do not add up), its memory is added up. A blue turn chooses a row (four clicks a row, as the unit's lists), a blue click opens that pack's own page (its figures, the last sixteen periods as bars, its memory split into itself and its working room); an ochre turn sorts by SOUND, SCREEN or MEMORY and an ochre click goes back from a pack's page; a grey turn shows NOW or PEAK; a red click starts the peaks anew (from base 85, on a line of a pack with a part switched off, it brings the parts back first: [base 85](#base-85-a-part-switched-off-comes-back)). T1 goes back, from a pack's page to the list and from the list to the settings. A screen key (synth, drum, tape, mixer, tempo, the sequencer or COM, with or without shift) closes the page and opens that screen, as it would from the settings: shift goes on to the unit while the page stays, so shift + tape opens the tape list. With a pack off, the page opens on PEAK.
- **What it cannot see.** Code a pack runs from places it changes in the firmware's own code, outside any call of the base's, is counted to no pack: its time lies in the unit's own share of the total. Packs without a card are not listed: the loader hands the base the cards only.
- **For packs (mark `op1f_usage_1`).** `const Op1fUsage* op1f_usage_of(unsigned slot)` (the record of the card in slot `slot` of the base's list of cards, 0 past the last one) and `const Op1fUsageAll* op1f_usage_all()` are exported from base 82 (module/build_b75_usage.h has the records); they were not before, so a pack's weak import of them was 0 on every earlier base. Test the mark, not the function, so that a pack still runs on a base without them:

```c
extern "C" const Op1fUsage* op1f_usage_of(unsigned slot) OP1F_NAMED("op1f_usage_of") __attribute__((weak));
extern "C" const unsigned op1f_usage_1 OP1F_NAMED("op1f_usage_1") __attribute__((weak));
const Op1fUsage* u = (&op1f_usage_1 != 0) ? op1f_usage_of(slot) : 0;
```

- **The log.** Every four seconds, when the costliest packs or the packs that are off change (no line while only the figures move): `usage: unit <now>/<peak> packs <now> held <bytes> free <bytes> off <n> of <count>; '<pack>' sound <now>/<peak> screen <now>/<peak> memory <bytes>; ...`, per mille, the three costliest; and once for each pack found off: `usage: '<pack>' is off: <reason> (<n>)`.

### Base 79: the tapes on the unit, and sub folders

A pack that keeps values with the tape ([level 7](level-7.md#reading-and-setting)) can learn which places of the unit's tape list hold a tape, which one is loaded, and its own value in each, so that it can let go of what it keeps for a tape that is gone. Any pack may also keep files in sub folders of its own folders. No new level and no new kind of ask: this part only adds names behind the earlier bases'.

- **A tape's place.** `op1f_tape_place(card, place, key, out, text, room)` answers for one place of the unit's tape list, `place` 0 for the first, as the unit's index of its tapes (`user/tape_index.json`) holds it. When `out` is not 0 it fills an `Op1fTapePlace` record (28 bytes): `places` (the index's places, 8), `there` (1 when the place holds a tape), `loaded` (1 when it is the tape loaded now) and `label` (the tape's label as the index has it, cut to fifteen characters with its end; empty when the place holds no tape).
- **A value of the tape.** With `key` 0 no value is read and the call answers 0. Otherwise `key` is a key of one of the card's own asks of values kept ([level 7](level-7.md)) whose `files` hold `OP1F_KEEP_TAPE`: a pack reads its own values only. `text` (`room` bytes) gets the value's JSON text, in the form `op1f_value_get` gives. For the tape loaded, it is the value the base holds now (what `op1f_value_get` answers, whatever the tape's file still says). For another place that holds a tape, it is the member `key` at the top of that tape's file, as the unit last wrote it. For a place that holds no tape, nothing. A tape deleted on the unit leaves its file behind with the members it held: those are never read. A tape made anew holds none; a copy holds its original's, as its file does.
- **The answers.** The text's bytes, 0 for no such value, or less than 0:

| Answer | Cause |
| --- | --- |
| `OP1F_NOT_NOW` | Not from the card's frame function; the disk mode is open; no tape is open (while the unit makes a copy); a tape load not yet told to the packs (`changed` tells it at the next frame), one that came during the call, or one whose values the base has not taken yet (asked for the loaded tape's value). Ask again at a later frame |
| `OP1F_BAD_VALUE` | `place` is past the index's last (`out->places` is set) |
| `OP1F_BAD_NAME` | `key` is not one of the card's own kept with the tape |
| `OP1F_TOO_LARGE` | `room` is too small for the text (nothing written) |
| `OP1F_FAILED` | The index, or the tape's file, is not there or not as the unit writes it (a line says so, once) |

- **The cost.** A call reads the index and at most one tape's file, whole, on the display thread: a pack asks for one place a frame, not for every place in one frame. From the card's frame function only.
- **Sub folders.** The `name` of `op1f_path`, `op1f_read`, `op1f_write` and `op1f_remove` (and of `op1f_read_part`, which takes the names `op1f_read` takes) may be `<sub>/<file>`: one sub folder of one to sixteen of `a-z 0-9 _ -` (the sound calls' rule, [base 58](level-7.md#sound-sets-and-moved-recordings-base-58)), then the file's name as before. `op1f_write` makes the sub folder when it is missing. Such a path has at most 80 characters. Before base 79 such a name answers `OP1F_BAD_NAME`; a plain name is taken as before.
- **Listing and removing.** `op1f_folders(card, folder, names, room)` hands the sub folders of one of the pack's folders whose names are a sub folder's, as `op1f_list` hands names: each name and a zero behind it, as many as fit whole in `room`. It answers how many it wrote, or less than 0 as `op1f_list`. `op1f_list_in(card, folder, sub, names, room)` hands the files of one sub folder the same way, and answers how many it wrote, or less than 0 as `op1f_list`, `OP1F_NO_FILE` (no such sub folder) or `OP1F_BAD_NAME` (`sub` is not a sub folder's name). `op1f_remove_folder(card, folder, sub)` takes the sub folder off the disk when it holds nothing. It answers 0 when it is gone; more than 0, the number of entries it still holds (nothing is removed); or less than 0: `OP1F_NO_FILE` (no such sub folder), `OP1F_NOT_NOW` (not from the pack's frame function, or the disk mode is open), `OP1F_NO_FOLDER`, `OP1F_BAD_NAME`, or `OP1F_FAILED` (the folder is still there afterwards; a line says so).
- **Where from.** The three calls for sub folders are made from the pack's own frame function only. The disk mode does not show a pack's sub folders or their files, as it never showed a folder inside a pack's folder.
- **A set save over frames.** `op1f_sound_set_save` ([level 7](level-7.md#sound-sets-and-moved-recordings-base-58)) is called once a frame until it answers 1, and from base 79 does its work in steps over frames, so that a drum set's save no longer holds one frame for about a tenth of a second. The file is the same.

A pack that also runs on an older base takes these names as optional (weak) ones on its own declarations, and uses them only while the mark's address is not 0 (an older base answers `OP1F_BAD_NAME` to a name with a sub folder):

```cpp
extern "C" const unsigned op1f_tapes_1 OP1F_NAMED("op1f_tapes_1") __attribute__((weak));
extern "C" int op1f_tape_place(const Op1fCard*, unsigned, const char*, Op1fTapePlace*, char*, unsigned) OP1F_NAMED("op1f_tape_place") __attribute__((weak));
extern "C" const unsigned op1f_sub_folders_1 OP1F_NAMED("op1f_sub_folders_1") __attribute__((weak));
extern "C" int op1f_remove_folder(const Op1fCard*, unsigned, const char*) OP1F_NAMED("op1f_remove_folder") __attribute__((weak));

// in the frame function: one place a frame
if (&op1f_tapes_1 != 0 && &op1f_tape_place != 0) {
    Op1fTapePlace here;
    char text[64];
    int got = op1f_tape_place(&my_card, place, "mine", &here, text, sizeof text);
    if (got >= 0 && here.there) { /* the value of the tape in this place: text, got bytes */ }
}
```

`op1f_folders` and `op1f_list_in` are declared the same way.

### Base 80: a key's press handed on later

A pack that took a key's press in its input function (answered not 0) may hand that press to the unit later, as if it had not taken it. A key that does one thing when held with another key and the unit's own thing when pressed alone takes the press, and hands it on when the key is let go with no other key pressed meanwhile. "No other key" means no other key the pack was offered: a key the base's top page takes, or `T1` going back to the list of packs in the settings, never reaches a pack's input function, so the pack cannot see it. No new level and no new kind of ask: this part only adds names behind the earlier bases'.

- **The call.** `op1f_key_pass(card, event)`: `event` names the press, a key's `OP1F_DOWN` or `OP1F_DOWN_SHIFT`; the pack's own copy of the event it took serves (the base reads its `what` and `key`). The base keeps its own copy of the firmware's record of that press, and at the call does with it what an answer of `0` at the press would have done, as things stand at the call, except that the other packs are not offered it again. In order: the base's own top page (PERFS) takes it if it is up and takes that key; then `T1` while a pack's settings show under PACKS goes back to the list of packs; then the LFO page's red tap; then, while a hosted effect page is up, a knob's click (54 to 57) or press (61 to 64) is dropped; and if none of these takes it, the unit's own key-down handling gets it, plain or shifted as the press came. The call answers `0` in every one of these cases.
- **What the unit sees.** When the unit gets the press, it arrives later than the key went down, at the call, with the press's own time in its record. The unit's handling runs inside the call, on the caller's thread: what it starts (a sequencer, a page, a sound) may call the pack's other functions before `op1f_key_pass` returns. PERFS counts the time of the call's hand-on to no pack.
- **The up.** An up goes where its down went: once the press was handed on, the key's up goes where the press went (the unit, the top page or the LFO page; the hosted page drops it, as it drops a knob's up), after the pack that took the press is told it as before (its answer to the up does not matter). A pack never hands on an up. Should a new press of the same key come before that up, the base sends the owed up first.
- **Where from.** From the card's own input function only: in the call that tells it that key's up, on whichever thread it came; or in any call whose event came on the key thread (`thread` is `OP1F_KEY_THREAD`), for a key outside 13 to 53. A press is handed on at most once, and not after its up has gone by.
- **The answers.** `0` when the press was handed on (to the unit or one of the base's takers above), or less than 0, nothing handed:

| Answer | Cause |
| --- | --- |
| `OP1F_NOT_NOW` | Not from the card's own input function, or from a call that may not hand that key on (above) |
| `OP1F_BAD_NAME` | The card is not in use; `event` is `0`, a turn or an up; the key is past 64 |
| `OP1F_EMPTY` | No press of that key is kept for this card: it did not take the press (another pack or the unit did, or it answered `OP1F_SEEN`), it handed it on already, or the up has gone by |

A pack that also runs on an older base takes these names as optional (weak) ones on its own declarations, and uses them only while the mark's address is not 0; on an older base it lets the press go at the down (`0` or `OP1F_SEEN`), as before:

```cpp
extern "C" const unsigned op1f_key_pass_1 OP1F_NAMED("op1f_key_pass_1") __attribute__((weak));
extern "C" int op1f_key_pass(const Op1fCard*, const Op1fInput*) OP1F_NAMED("op1f_key_pass") __attribute__((weak));

static Op1fInput press;                   // the press taken, the pack's own copy
static volatile unsigned other;           // another key went down while it was held

extern "C" int my_input(const Op1fInput* e) OP1F_NAMED("my_input");
extern "C" int my_input(const Op1fInput* e) {
    int can = &op1f_key_pass_1 != 0 && &op1f_key_pass != 0;
    if (e->key == MY_KEY && e->what == OP1F_DOWN) {
        if (!can) return 0;               // an older base: the unit has the key at once
        press = *e;
        other = 0;
        return 1;
    }
    if (e->key == MY_KEY && e->what == OP1F_UP) {
        if (!other) op1f_key_pass(&my_card, &press);   // pressed alone: the unit's own, now
        return 0;
    }
    if (e->what != OP1F_TURN && e->what != OP1F_UP) other = 1;   // keys the top page or T1 takes never come here
    return 0;
}
```

### Base 81: more places of a pack's own

A host pack may run effects at up to `op1f_rack_places` (32) places of its own, `which` 0 to 31, in `op1f_rack_ready`, `op1f_rack_run`, `op1f_rack_place`, `op1f_rack_kept`, `op1f_rack_page` and `op1f_rack_page_show`, instead of `OP1F_RACK_PLACES` (8, still the number an older base holds). No new level and no new kind of ask: this part only adds a name behind the earlier bases'.

- **Who gets them.** Places 0 to 7 are every pack's, as before. Places 8 to 31 go to the first four packs that ask for one: a pack's first `op1f_rack_ready` or `op1f_rack_place` past 7 gives it its own table of them, kept until the unit starts again. A fifth pack's `op1f_rack_ready` or `op1f_rack_place` past 7 answers `OP1F_TOO_LARGE`, with one line in the log the first time; its places 0 to 7 still work.
- **Before the table.** A place past 7 of a pack that holds no table holds nothing: `op1f_rack_run`, `op1f_rack_kept`, `op1f_rack_page` and `op1f_rack_page_show` answer `OP1F_NOT_HERE` there, the buffers untouched. A host may still call `op1f_rack_place` before `op1f_rack_ready`: past 7, that call takes the table.
- **Past the count.** A `which` of 32 or more answers `OP1F_BAD_NAME`, as 8 or more does on an older base.
- **The place an effect is told.** An effect that does not declare wagons is told `OP1F_PLACE_HOSTED + which`: 40 to 63 at places 8 to 31. An effect that declares them keeps its own place, `OP1F_PLACE_HOSTED + n` (32 to 95).
- **The shared limit.** All packs together run at most 64 pack effects at once, as before: past that `op1f_rack_ready` answers `OP1F_FAILED`, with the line `the base keeps 64 runs inside packs`. For most effects the unit's processor runs out long before; the base then switches the heaviest off (base 76), and `op1f_rack_run` answers `OP1F_NOT_HERE` for it.

A pack that also runs on an older base takes the name as an optional (weak) one, and holds to 8 places while its address is 0:

```cpp
extern "C" const unsigned op1f_rack_places OP1F_NAMED("op1f_rack_places") __attribute__((weak));

static unsigned places_of_mine() {
    return &op1f_rack_places != 0 ? op1f_rack_places : OP1F_RACK_PLACES;
}
```

### Base 84: tapes asked for by a pack

A pack may ask the base to load one of the unit's tapes, to make an empty one, to delete one or to name one, as the unit's own tape list does. It may also leave places out of that list, say that the loaded tape stands beside another one, and learn whether any key or knob came between two moments. No new level and no new kind of ask: this part only adds names behind the earlier bases'. A place is 0 to 7, as `op1f_tape_place` ([base 79](#base-79-the-tapes-on-the-unit-and-sub-folders)) counts them.

- **The ask.** From its frame function, a pack calls `op1f_tape_ask(card, ask)` with an `Op1fTapeAsk` (32 bytes): `bytes` (the record's size), `what`, `place`, `flags` and `label` (1 to 15 printable ASCII signs and an end). The base keeps a copy. It answers `0` when taken; `OP1F_TAPE_ASK_REFUSED` when the record is no good, the tape records or winds, the disk mode is open, no tape is loaded, or a load or a delete names the loaded tape; `OP1F_TAPE_ASK_BUSY` while an ask, a capture ([base 71](#base-71-the-tapes-place-and-a-capture)) or a write ([base 72](#base-72-a-write-into-a-tape-track)) waits or runs: one at a time on the unit, and theirs answer their own busy while an ask does.

| `what` | What it does |
| --- | --- |
| `OP1F_TAPE_LOAD` | Loads the tape at `place`. A tape that plays is stopped. The tape left keeps its position, its loop and its settings as they are at that moment; of one that played, the position where it was stopped. With the flag `OP1F_TAPE_FOLLOW`, the tape loaded takes the tempo, the metronome, the sync and the tape type of the tape left, and keeps them from then on as its own; everything else of it stays its own |
| `OP1F_TAPE_NEW` | Makes an empty tape in the first free place, named `label`, of the type of the tape loaded now, and loads it. The tempo in use stays |
| `OP1F_TAPE_DELETE` | Deletes the tape at `place` as the list deletes one. Never the loaded one |
| `OP1F_TAPE_LABEL` | Names the tape at `place` `label`. The loaded one too |

- **While it runs.** A load and a new tape hold the screen: the picture stands still and no frame function is called until the tape is loaded. The screen then is the one it was. Where the unit still has work of its own with the tape, as right after a recording, the base waits for it first, a second at most, with the screen running. A delete and a name do not hold the screen, and the tape plays on.
- **The state.** `op1f_tape_ask_state(card, &place)`, from any thread. A load or a new tape is `DONE` only once every pack's `changed` has told it ([level 7](level-7.md)), `OP1F_KEPT_LOADED` or `OP1F_KEPT_MADE`. `place` gets the place the ask was about; for a new tape the place made.

| State | Meaning |
| --- | --- |
| `OP1F_TAPE_ASK_NONE` | The card has no ask |
| `OP1F_TAPE_ASK_WAITING` | Taken, waiting or running |
| `OP1F_TAPE_ASK_DONE` | Done |
| `OP1F_TAPE_ASK_UNIT_BUSY` | The unit had work of its own with the tape. Nothing changed but that a tape that played may stand: ask again |
| `OP1F_TAPE_ASK_NO_ROOM` | A new tape, and every place holds one. Nothing changed |
| `OP1F_TAPE_ASK_GONE` | The place holds no tape, or the disk mode opened meanwhile. Nothing changed |
| `OP1F_TAPE_ASK_FAILED` | Begun, and the unit does not show it done: look with `op1f_tape_place` |
| `OP1F_TAPE_ASK_DISK_FULL` | A load or a new tape, and under 2 MiB is free on the unit's disk, or that cannot be read. Nothing changed: on a full disk the tape left could be lost |

- **Undo kept.** The unit forgets a tape's undo steps at every load. With the flag `OP1F_TAPE_KEEP_UNDO`, of a load or a new tape, the base keeps those of the tape left, and puts them back when a later ask with the flag loads that tape again: undo and redo are as they were left.
  - **The room.** The pack lends the memory, once, from its frame function: `op1f_tape_undo_room(card, buffer, bytes)`, on 4 bytes. It answers `1` when held, `0` when refused (a line in the log says why; while an ask runs, say it again in a later frame). The memory is the base's until the pack gives it back with `0, 0`. 512 KiB hold the steps of two tapes at their longest. When it is full the oldest go first, never those of the tape being loaded. Without a room the switch is made and nothing is kept.
  - **Only on the tape they are of.** The base compares the tape it finds with the one it left, and drops the steps where anything differs. It also drops every tape's steps when a tape is loaded any other way (the tape list, the disk mode, a copy, a delete, a new tape, a pack without the flag), and one tape's when a pack deletes it. Each comes with a line in the log, `tape undo:`.
  - **A pack with more to keep.** A pack that keeps something of its own with each undo step joins a part, `op1f_tape_undo_part(card, part)`, an `Op1fTapeUndoPart`: `each` (its bytes for one undo record, a multiple of 4), `take` and `put` (copy them out and in, called on the key thread), and `flags`. A pack that keeps audio of the tape with the steps, as more tracks than the unit's four do, sets `OP1F_TAPE_UNDO_CHUNKS`. Its bytes are then half-words and nothing else, each the number of a chunk of the tape's storage that record holds, or `0xffff` for none. The base holds every chunk marked as held against the unit's own map and these tables. One that neither names, and that tape's steps are not kept, whoever has joined a part: no audio is lost that way. Four packs may have a part; a fifth is refused, with a line in the log.
- **The end.** `op1f_tape_ask_end(card)`, from the frame function, puts the state back to `NONE` and withdraws an ask that still waits. One that runs goes to its end first. The base keeps the states of eight packs' asks, so a pack ends its ask once it has read the state.
- **Places left out of the list.** `op1f_tape_hide(card, places)`, from the frame function: a bit a place, in place of what the card said before; `0` for none. It answers `1`, or `0` when refused. The word holds until the card's next one or the next start. The loaded tape's row always shows. The unit still counts a hidden place as taken. After a delete in the list, the unit loads a hidden tape only when no other is there. A list on the screen is made anew when the places left out change, and behind every ask that is done; the highlight stays on its tape, or on the same row where the tape is gone. `op1f_tape_hidden()` answers every card's places together.
- **Beside another.** `op1f_tape_aside_say(card, 1)` says that the loaded tape stands beside another one, as a draft's does beside its master's, and `op1f_tape_aside_say(card, 0)` that it does not any more. The word is the card's own: `0` takes back what that card said, nothing of another's. A pack says it in its `changed` when a load is told, or in its frame function; each load of a tape ends every word before any `changed` is called. Another pack that shows or keeps something of the loaded tape asks `op1f_tape_aside()` in its frame function.
- **The list on the screen.** `op1f_tape_list(&place)`, from the frame function, answers `1` while the unit's tape list shows its rows, `2` while a name is being typed there (the letters' keyboard covers the left half), `3` while the unit asks about a delete, and `0` when the list is not on the screen. `place` gets the highlighted row's: 0 to 7, 8 and more for a row another pack added, `0xffffffff` for none.
- **The input's events.** `op1f_input_events()`, from any thread, is a count that goes up by one at every key down and every knob's turn the unit hands in, whoever takes it: an earlier pack, the base's own page, a page that holds the input, or the unit. It is raised before the first pack's input function is called for the event. Key ups, notes a pack or the base makes, and a press handed on later ([base 80](#base-80-a-keys-press-handed-on-later)) do not count. A pack that answered `OP1F_SEEN` to a key's down and waits for its up learns from it whether another key or knob came between, also one an earlier pack took.

A pack that also runs on an older base takes these names as optional (weak) ones on its own declarations, and uses them only while the mark's address is not 0:

```cpp
extern "C" const unsigned op1f_tape_asks_1 OP1F_NAMED("op1f_tape_asks_1") __attribute__((weak));
extern "C" int op1f_tape_ask(const Op1fCard*, const Op1fTapeAsk*) OP1F_NAMED("op1f_tape_ask") __attribute__((weak));

// in the frame function: the tape in place 3, at the tempo of the one left
if (&op1f_tape_asks_1 != 0) {
    Op1fTapeAsk ask = { sizeof ask, OP1F_TAPE_LOAD, 2, OP1F_TAPE_FOLLOW, "" };
    if (op1f_tape_ask(&my_card, &ask) == 0) { /* op1f_tape_ask_state in the frames that follow */ }
}
```

The other names are declared the same way.

### Base 84: a full disk and the tapes

A tape's recordings are found through its map, a small file the unit writes anew after every change and at every unload. On a full disk the unit used to put a map cut short in the place of the good one, and the recordings of that tape were lost. With this base it does not. A pack that writes the map in place of the unit, as `8 tracks` does, has to do the same in its own code: `8 tracks` does from version 24 on, and with an older one neither the line on the map nor the one on the screen holds.

- **The map.** The new map is read back and compared, byte for byte, before it takes the good one's place. When it is not whole, the good one stays, with a line in the log.
- **A start on a full disk.** The unit could then begin with an empty layout for the loaded tape although its map was whole, and save that over the good one at the next recording. The base opens the map so that it is always read, also when the tape is copied.
- **On the screen.** When something was recorded that the good map does not hold, a red notice at the top left says DISK FULL: TAPE NOT SAVED for five seconds. While that tape stays loaded, the base looks every ten seconds, and once 256 KiB are free the tape is saved, with a line in the log. So make room on the unit itself, for example by deleting a sound, before loading another tape or opening the disk mode: a tape unloaded before that is the one its last whole map describes, without what was recorded after the disk was full. Do not go on recording over the same places for long meanwhile: a recording replaced more than eight steps ago gives its room on the tape back, and a newer one may take it.
- **A new tape and a copy.** With less than 2 MiB free, NEW and the copy in the unit's tape list are not begun, and the screen says DISK FULL.

**For a pack with a file of its own beside the map.** Write the file beside the good one, close it, read it back and compare it, and only then rename it over the good one. On a full disk neither the answer of the close nor the file's length says that something was lost. After each try, on the thread that writes the file, call `op1f_tape_unsaved(card, place, unsaved)` (`module/build_r6e_card.h`): `1` when it could not be written whole, `0` when it was. The base then shows the same notice, and asks the unit to save the tape again once there is room. Take the name as an optional (weak) one: an older base does not have it.

### Base 85: a part switched off comes back

Up to base 84 a part the base switched off (for the sound budget, the guard of base 76, or for one call over the limit of one call) stayed off: a sound stage, a synth engine and a drum engine until the next start; an effect until an effect was picked again at its place; an LFO layer's wave until its row was picked again; an effect run inside a pack's rack until the host switched that place to another effect and back, or paused its asks for a few frames. From base 85 every one of them can come back without a restart.

- **From PERFS** (shift + COM, T1, PERFS). When the chosen line belongs to a pack with a part switched off, the red hint at the bottom reads `PRESS: BACK ON` instead of `PRESS: NEW PEAKS`, and a red press brings back every part of that pack the base switched off, then starts the peaks anew. The line's pack is: on WHAT HAPPENED, the event's pack; on YOUR SOUND, the chosen row's pack; on the pack lists, the chosen pack's row; on one pack's page, that pack. On other lines red still starts new peaks. On WHAT HAPPENED an event whose pack has nothing off any more shows a grey `BACK ON` beside its time.
- **An effect at a sound's place or the master's** (a level 8 effect or a layer). When the base switches it off it also puts that place's effect switch off, as the owner's own key does, so the effect shows off on its screen. Switching the effect on again with its key (T3 on its page) brings it back with its measures begun anew. A pick in the effect list at that place still brings it back too. For pack makers: a layer's underlying stock effect is switched off in that case (see [layers](layers.md)); a level 8 effect's sound saved while it is off keeps it off, as after the owner's own key.
- **A host's rack** (level 8). Two calls, mark `op1f_rack_back_1`: `int op1f_rack_off(const Op1fCard* card, unsigned which)` answers 1 while the effect made ready at the host's place `which` is switched off by the base, 0 while it runs or when nothing is made ready there, and `OP1F_BAD_NAME` for a card or place the base does not know; it is an answer only and does not count as an ask. `int op1f_rack_again(const Op1fCard* card, unsigned which)`, from the frame function, gives that effect another go at once: 0 when done or when nothing was off, `OP1F_NOT_HERE` when nothing is made ready there, `OP1F_NOT_NOW` outside the frame function, `OP1F_BAD_NAME` for a card or place the base does not know. A host shows a switched-off effect as off in its own way (fx train uncouples the wagon, and coupling it again calls `op1f_rack_again`); when `op1f_rack_off` turns to 0 by itself, PERFS brought it back.
- **Counting.** A pack's effect that a host runs from its sound stage (`op1f_rack_run` inside a stage's `process`) is counted once, to the effect's own pack, and taken off the stage's own cycles, so the guard switches off the effect that grew rather than the whole stage. Before, it was counted to both.
- **The red box.** `TOO SLOW, UNTIL RESTART` is now `TOO SLOW` for every part.
- **The log.** The off lines now say what brings the part back (the table in [level 6](level-6.md#the-lines-the-base-writes)), and each part that comes back writes one line, for example `effect: '<name>' at <place> is back: ...`, `stage: '<name>' of '<pack>' is back: ...`, `engine: '<name>' is back: ...`, `drum voices: '<name>' is back: ...`, `lfo: the wave of '<name>' is back: ...`.

`module/build_r6e_card.h` declares them; a host that must also run on an older base declares them weak once more, with their mark:

```c
extern "C" const unsigned op1f_rack_back_1 OP1F_NAMED("op1f_rack_back_1") __attribute__((weak));
extern "C" int op1f_rack_off(const Op1fCard* card, unsigned which) OP1F_NAMED("op1f_rack_off") __attribute__((weak));
extern "C" int op1f_rack_again(const Op1fCard* card, unsigned which) OP1F_NAMED("op1f_rack_again") __attribute__((weak));
// in the frame function, for the effect made ready at place `which`
if (&op1f_rack_back_1 != 0) {
    if (op1f_rack_off(&my_card, which) == 1) show_wagon_off(which);     // the base switched it off
    else if (my_wagon_coupled_again(which)) op1f_rack_again(&my_card, which);   // 0 done or nothing was off
}
```

### Base 87: the tape's controls for a pack

A pack works the tape as your hands do: it sends the tape to a place, sets the loop's ends and switches the loop on or off, ends a recording while the tape plays on, and stops the tape. Up to base 86 a pack could read the tape's place ([base 71](#base-71-the-tapes-place-and-a-capture)) and write into a track ([base 72](#base-72-a-write-into-a-tape-track)), but the moves were the owner's alone. There is nothing to announce beforehand, and it works on whatever is going on: a recording the owner began too. The owner chose to install the pack, and the pack answers for what it does. No new level and no new kind of ask: this part only adds names behind the earlier bases'.

- **The ask.** From its frame function, a pack calls `op1f_tape_control(card, control)` with an `Op1fTapeControl` (24 bytes): `bytes` (the record's size), `what`, `place`, `loop_in`, `loop_out` and `flags` (0). The base keeps a copy. It answers `0` when taken, and the thing is done within a few milliseconds (an end of a recording at a place: when the tape comes there). A number below 0 means nothing was done and nothing changed, and says why (the table of answers below).

| `what` | What it does |
| --- | --- |
| `OP1F_TAPE_GO` (1) | The tape goes to frame `place` (0 to `OP1F_TAPE_FRAMES`), standing or playing. One that plays plays on from there |
| `OP1F_TAPE_SET_LOOP` (2) | The loop's ends become `loop_in` and `loop_out`: it plays `loop_in` to `loop_out - 1`. At least `OP1F_TAPE_LOOP_LEAST` (128) frames, `loop_out` at most `OP1F_TAPE_FRAMES`. The switch stays as it was. Together with `OP1F_TAPE_LOOP_OFF` the ends may lie closer, or on one frame |
| `OP1F_TAPE_LOOP_ON` (4), `OP1F_TAPE_LOOP_OFF` (8) | The loop's switch alone, as the loop key: switched off, the loop keeps its ends, and switched on it has them again |
| `OP1F_TAPE_END_TAKE` (16) | The recording that runs ends and the tape plays on. `place`: `OP1F_TAPE_HERE` for now, or the frame it is to end at |
| `OP1F_TAPE_STOP` (32) | The tape stops, as with the STOP key, and a recording ends with it |

- **Together.** The loop's ends, one of its two switches and a `GO` may be one ask: `OP1F_TAPE_SET_LOOP | OP1F_TAPE_LOOP_ON | OP1F_TAPE_GO`. The loop comes first, the tape goes right behind it. `OP1F_TAPE_END_TAKE` and `OP1F_TAPE_STOP` stand alone.
- **How a jump sounds.** It is a cut. On a tape that plays, the sound dips for about 4 ms when the unit still has the sound of the new place in memory, because it played there a moment ago. Otherwise the sound stops at once, which may click, and it is silent until the new place has been read: 35 to 80 ms where we measured it, on an emulated unit. To repeat a part in time use the loop: its return has no gap.
- **The loop.** Neither its ends nor its switch moves the tape. A tape outside the ends stays or plays on where it is, and goes round once it comes into the loop. A jump out of a running loop is a jump out: the tape plays on from there. Ends changed while the tape plays inside the loop give no gap.
- **The loop is the owner's.** Its ends and its switch are kept with the tape, over a restart too, and the unit's undo does not bring back the ones before. A pack that needs the loop for a while reads it first with `op1f_tape_now`, and sets it back when it is done. Many tapes hold a loop that was never set, switched off with both ends at 0: that one can be given back too.
- **Ending a recording at a place.** The recording runs on until the tape comes to `place`, forward or backwards, over the loop's return too. The unit records in blocks of 64 frames, 1.5 ms. The recording mostly ends less than one block before the place, now and then between one and two blocks, and never past it (a faster tape has longer blocks: 128 frames at double speed). The state gives the exact frame. Ask a tenth of a second ahead or more: one asked for in the last few milliseconds before the place ends late, and in a running loop a place that has just gone by is the next pass's. What was recorded stands on the track as if the owner had ended it, and one press of the unit's undo takes the whole of it back. The tape's own sound goes on without a gap.
- **The stop.** The tape runs out over about two seconds, as after the key; `OP1F_TAPE_MOVES` in `op1f_tape_now` says when it stands. On a tape that stands it answers `OP1F_TAPE_CONTROL_STANDS` and does nothing: the key's second press, back to the start, is never sent. An armed recording stays armed.
- **The state.** `op1f_tape_control_state(card, &place)`, from any thread, answers one of the numbers below. Once it is done, `place` gets the frame the tape went to, the frame the recording ended at (the one after its last; for a tape that ran backwards, its first), or the frame the tape was stopped at. It is `0xffffffff` for the loop and until then. An end and a stop are `DONE` once what was recorded stands on the track (the base waits for that a second at most), so from then on the pack may read it, lift it or go elsewhere.

| State or answer | Meaning |
| --- | --- |
| `OP1F_TAPE_CONTROL_NONE` (0) | The card asked for nothing, or ended it |
| `OP1F_TAPE_CONTROL_WAITING` (1) | Taken |
| `OP1F_TAPE_CONTROL_DONE` (2) | Done |
| `OP1F_TAPE_CONTROL_REFUSED` (-1) | The ask is none the base can do: a wrong record, a place past the tape's end, a loop too short, a loop switched on that has no ends, not from the pack's own frame function, or eight other packs keep a state. The log says which. Asking again does not help |
| `OP1F_TAPE_CONTROL_BUSY` (-2) | The pack's own ask before is just being carried out, another pack's jump or loop, capture or write is at work, a tape is being loaded, made, named or deleted, or the unit has an edit of its own to finish. Ask again in the next frame |
| `OP1F_TAPE_CONTROL_WINDS` (-3) | The tape winds |
| `OP1F_TAPE_CONTROL_RECORDS` (-4) | A jump or the loop, and the tape records |
| `OP1F_TAPE_CONTROL_NOT_RECORDING` (-5) | An end, and no recording runs, or it was over before the place |
| `OP1F_TAPE_CONTROL_STANDS` (-6) | A stop, and the tape stands |
| `OP1F_TAPE_CONTROL_NEVER` (-7) | An end at a place the tape has passed, or its loop returns before. The recording runs on |
| `OP1F_TAPE_CONTROL_LEFT` (-8) | No tape is loaded, another one was loaded meanwhile, or the disk mode is open |

- **Several packs.** One jump or loop at a time on the unit: the second pack in the same moment gets `OP1F_TAPE_CONTROL_BUSY`. Ends of recordings do not stand in each other's way: every pack may have one, the first place the tape comes to ends the recording, and the others read `OP1F_TAPE_CONTROL_NOT_RECORDING`. A jump, a changed loop and a stop are refused while another pack's capture or any write runs, since they would break it. An end of a recording never is.
- **Asked anew.** A pack's new ask takes the place of its own that still waits. So an end of a recording is moved by asking again with another place.
- **The end.** `op1f_tape_control_end(card)`, from the frame function, puts the state back to `NONE` and withdraws an ask that still waits: the recording runs on. One that is just being carried out goes to its end first, and the state is `NONE` then. The base keeps the states of eight packs at most, so say it once the state is read.
- **The log.** Every recording a pack ends and every stop writes a line with the pack's name and the frame: `tape control: '<pack>' ended the recording at 176385, asked for 176400`. A pack's first jump and first loop write one too, and a refusal writes one when it is not the pack's last again.

A pack that also runs on an older base takes the names as optional (weak) ones on its own declarations, and uses them only while the mark's address is not 0. This one ends the recording that runs after four bars:

```cpp
extern "C" const char op1f_tape_control_1 OP1F_NAMED("op1f_tape_control_1") __attribute__((weak));
extern "C" int op1f_tape_now(Op1fTapeNow* now) OP1F_NAMED("op1f_tape_now") __attribute__((weak));
extern "C" int op1f_tape_control(const Op1fCard*, const Op1fTapeControl*) OP1F_NAMED("op1f_tape_control") __attribute__((weak));
extern "C" int op1f_tape_control_state(const Op1fCard*, unsigned*) OP1F_NAMED("op1f_tape_control_state") __attribute__((weak));
extern "C" void op1f_tape_control_end(const Op1fCard*) OP1F_NAMED("op1f_tape_control_end") __attribute__((weak));

// in the frame function; bar: the frames of one bar at the tape's tempo; asked, was_recording: the pack's own, 0 at first
if (&op1f_tape_control_1 != 0) {
    Op1fTapeNow now = { sizeof now };
    op1f_tape_now(&now);
    unsigned records = now.flags & OP1F_TAPE_RECORDS;
    if (records && !was_recording && !(now.flags & OP1F_TAPE_REVERSE)) {
        unsigned start = 0;                                  // the bar line the recording began at, or the one before it
        while (start + bar <= now.place) start += bar;
        Op1fTapeControl c = { sizeof c, OP1F_TAPE_END_TAKE, start + 4 * bar };
        asked = op1f_tape_control(&my_card, &c) == 0;
    }
    was_recording = records;
    if (asked) {
        unsigned ended_at;
        int st = op1f_tape_control_state(&my_card, &ended_at);
        if (st != OP1F_TAPE_CONTROL_WAITING) {               // done, or the owner was first: STOP before the four bars
            op1f_tape_control_end(&my_card);
            asked = 0;
        }
    }
}
```

And this one plays eight seconds from a place round and round, then gives the loop back as it was:

```cpp
// begin: the loop as it is now kept, then ours and the tape sent to its start
Op1fTapeNow now = { sizeof now };
op1f_tape_now(&now);
Op1fTapeControl mine = { sizeof mine, OP1F_TAPE_SET_LOOP | OP1F_TAPE_LOOP_ON | OP1F_TAPE_GO, from, from, from + 8 * 44100 };
if (op1f_tape_control(&my_card, &mine) == 0) before = now;

// done with it, in every later frame until `done`: the loop as it was; asked and done, both 0 at first. While something
// is in the way (the tape records, another pack is at it), at the ask or at its turn: again in the next frame
int st = op1f_tape_control_state(&my_card, 0);
if (asked && st == OP1F_TAPE_CONTROL_DONE) {
    op1f_tape_control_end(&my_card);
    done = 1;
} else if (st != OP1F_TAPE_CONTROL_WAITING) {
    unsigned what = OP1F_TAPE_SET_LOOP;
    what |= before.flags & OP1F_TAPE_LOOP ? OP1F_TAPE_LOOP_ON : OP1F_TAPE_LOOP_OFF;
    Op1fTapeControl back = { sizeof back, what, 0, before.loop_in, before.loop_out };
    int answer = op1f_tape_control(&my_card, &back);
    asked = answer == 0;
    if (answer == OP1F_TAPE_CONTROL_REFUSED) done = 1;       // the ends it had are none a running loop can have
}
```

### Base 88: the room of the sound in play

Up to base 87 the base kept one heaviest moment since the start, whichever sound had played in it. A heavy synth sound played once then held its room back on every other sound until PERFS's red knob asked for new peaks: a light drum could show almost nothing free, and fx train refused effects the unit had time for. From base 88:

- **Each sound has its own heaviest moment**: the eight synth sounds and the eight drum sounds. `op1f_sound_free()` and PEAK and FREE in PERFS's YOUR SOUND view speak of the sound in play and follow about a tenth of a second after you switch to another one. A sound that has not played yet counts what is measured of it in that time. The PEAK of PERFS's lists of packs stays the heaviest block of any sound until the red knob.
- **The tape and the master effect play beside any sound**, so they count at the heaviest they were, whichever sound was in play then.
- **An engine or an effect no longer on a sound is not counted.** Another engine on a sound, the unit's or a pack's, forgets that sound's moment. Another effect, or an effect switched on or off, forgets the effects' share of it, and another master effect the master's; the new share is measured and in the figure about half a second after the change. The unit's LFO is in the share called `SOUND FX`: a change of the LFO alone is not seen, and its share stays until the effect changes or the red knob asks for new peaks.
- **`void op1f_sound_effect_new(const Op1fCard* card, unsigned sound)`**, mark `op1f_sound_effect_new_1`: for a pack that runs other effects inside its own, the unit's or other packs', as fx train does in its wagons, where the base cannot see them change. `sound` is 0 to 7 for the synth's sounds, 8 to 15 for the drum's, 16 for the master. Call it from the frame function when such an effect was put on, taken off, switched or replaced; the change must be in the sound within 20 frames of the last call. For a sound that does not play it takes effect when that sound plays. Declare both names weak, so that the pack still runs on an older base:

```c
extern "C" void op1f_sound_effect_new(const Op1fCard* card, unsigned sound) __attribute__((weak));
extern "C" const unsigned op1f_sound_effect_new_1 __attribute__((weak));
if (&op1f_sound_effect_new_1 != 0) op1f_sound_effect_new(&my_card, 8 + drum_sound);   // the drum sound's effects changed
```

What packs run on the master, their stages before and after the master effect and their effects there (fx train's wagons on the master among them), is no longer in `MASTER FX` too, only in the pack's own row: up to base 87 it stood in both, so such a part took twice its time from FREE.

The red knob on PERFS still clears every sound's figures. The guard, which switches a part off when the unit's sound really runs out of time, is unchanged.

### Base 40 and the next loader

Base 40 adds support for loader N2, which has been the default on the install page since 2026-11-26. Under loader N1, the base management endpoint behaves as before. Packs do not need any changes for either loader.

- **Optional `op1f_loader_2` import.** N1 does not export this symbol, so it resolves to 0. N2 exports the address of a 6-word info struct: struct size in bytes, loader generation, pack memory pool base address, pool size in bytes, maximum pack files scanned, and maximum card slots.
- **Dynamic limits in the management door.** The base reads the pool address, pool size, and maximum file count from `op1f_loader_2`, falling back to N1's limits (2,031,616 bytes and 32 files) when absent. It now tracks up to 192 files in `user/pk`. Starting in base 40, any operation that does not increase the file count is permitted even if the folder already exceeds the limit, so an overloaded unit can still delete packs or update `base.pack`.
- **`hello 04` handshake.** Returns the 68 bytes of `hello 03` plus 8 additional bytes: loader generation (1 for N1, 2 for N2), maximum pack files, and memory pool size in bytes. `hello 03` is unchanged. A base older than 40 replies to `hello 04` with the original 68 bytes, and the web page assumes N1's limits.
- **Extended card list (`op1f_cards_2`).** Base 40 exports a second 128-slot card list. Loaders that support it (N2) populate both lists, and base 42+ serves up to 128 cards from it (bases 40 and 41 serve the first 32). Under N1, the base serves the original 32-slot list.
- **Paginated `user/pk` listing.** Starting in base 42, the directory listing command accepts a starting index from 0 to 191 so the web page can fetch all 192 entries in chunks. Older bases only list the first 64.

### The words a pack includes

`module/build_r6e_card.h` is the authoritative C/C++ header for the base API. It defines the card struct, frame and input event structs, all `asks` kinds, and every helper from levels 1–10 and post-level-10 extensions, along with the allowed calling thread for each. It contains no firmware addresses. If this document and the header ever disagree, the header is authoritative.

## The examples, one or two for each level

| Example | Level | What it demonstrates | How to trigger it |
| --- | --- | --- | --- |
| [`wink`](../examples/wink/README.md) | 1 | Per-frame callback and one SVG override: a blinking red dot on the tempo screen | Press the metronome key |
| [`yoyo`](../examples/yoyo/README.md) | 2 | Custom UI page with key and knob handling | Shift + metronome; blue knob moves the yoyo |
| [`list`](../examples/list/README.md) | 3 | Dedicated folder exposed in USB disk mode, plus dynamic text on a page | Shift + help; blue knob scrolls |
| [`sketch`](../examples/sketch/README.md) | 4 | Drawing board: per-frame canvas painting, centered/measured text, file deletion | Shift + metronome; blue and second knobs draw |
| [`echo`](../examples/echo/README.md) | 5 | Custom sequencer in the stock sequencer list that repeats played notes in time | Select `echo` in the sequencer list and enable it |
| [`dub`](../examples/dub/README.md) | 6 & 7 | Master echo using 1 MiB of working memory, with settings saved per tape | Shift + metronome; third knob raises echo wet level |
| [`crush`](../examples/crush/README.md) | 8 & 10 | Bitcrusher effect in the stock effect lists, riding on `punch` | Shift + T3 on a sound, select `crush`; T3 opens its page |
| [`ping`](../examples/ping/README.md) | 8 & 10 | Beat-synced ping-pong delay riding on `delay`, with tail ring-out on bypass | Open the mixer master effect list, select `ping`; T3 opens its page |
| [`pluck`](../examples/pluck/README.md) | 9 & 10 | Karplus-Strong plucked string synth engine, 8 parameters, per-voice memory, 2 bundled presets | Shift + T1 on a synth sound, select `pluck`; T1 opens its page |
| [`fold`](../examples/fold/README.md) | 9 & 10 | Stereo wavefolder synth engine with 2 bundled presets | Shift + T1 on a synth sound, select `fold`; T1 opens its page |
| [`duet`](../examples/duet/README.md) | 5 (base 59) | Two extra sounds beside the one you play: each synth note doubled an octave lower on the next synth sound, with a hit on the first drum sound | Install it and play the synth |
| [`thump`](../examples/thump/README.md) | 10 (base 63) | Drum engine that sounds: kick, snare and hat synthesized across the 24 keys, through the drum sound's own effect | Shift + T1 on a drum sound playing the drum sampler, select `thump`; play the keys |

`dub`, `sketch`, and `yoyo` all bind Shift + metronome. Because events are offered in filename order, only the earliest file alphabetically receives the shortcut, so install only one of those three at a time. The level 8 and 9 examples bind no global shortcuts—they appear directly in the stock lists and display live modulated parameter values on their pages (level 10). `duet` binds no shortcut either: it plays along with the notes you play.

None of these examples patch firmware code or reference firmware addresses. Running `python -I tools/build_all.py` builds them all into `out/examples/`, and each example's README gives the command to build it standalone. See [a first pack](first-pack.md) for a walkthrough of `wink`.

## Level 1: a call every frame

The display thread renders at roughly 60 Hz. Before each frame is presented, the base's frame hook runs, invoking **each card's frame callback in filename order** (including the four packs from open-field-packs) and then updating its own screens so changes made during the frame appear immediately.

A frame callback receives an `Op1fFrame` pointer and returns `void`:

```cpp
extern "C" void wink_frame(const Op1fFrame* now) OP1F_NAMED("wink_frame");
```

| Field | Description |
| --- | --- |
| `bytes` | Struct size in bytes: 28 at level 1, 32 at level 2, 36 at level 3, 40 from level 4 onward. Newer bases may append fields; check `bytes` if needed |
| `frame` | Monotonic frame counter maintained by the base |
| `ms` | Milliseconds elapsed since the base's first frame (updated once per frame) |
| `mode` | Current unit mode: `0` synth, `1` drum, `2` tape, `3` mixer. Packs with a sequencer also see `7` while the sequencer screen is active ([level 5](level-5.md)) |
| `screen` | Active screen ID (the tempo screen is `42`) |
| `shift` | Non-zero while Shift is held |
| `popup` | Non-zero while the power-off popup is displayed (last opportunity to flush a log line) |
| `page` | Level 2: pointer to the card whose custom page is currently visible, or `0` ([below](#level-2-a-page-with-keys-and-knobs)) |
| `disk` | Level 3: non-zero while USB disk mode is active ([below](#the-disk-mode)) |
| `canvas` | Level 4: pointer to the current frame's framebuffer for 2D drawing ([level 4](level-4.md), "Painting"). From base 38 onward, `0` while the base's own top page is requested or active |

Rules for frame callbacks:

- **Return quickly every frame.** The display stalls for the duration of the callback. All built-in open-field frame work combined takes 0.5–1 ms.
- **Never block or hang.** A frame callback that never returns freezes the display permanently with no log message identifying the culprit. Booting while holding the Help key recovers from this ([packs](packs.md), "The safe start").
- The base profiles every callback and logs aggregate timing every 256 frames: `cards: 'wink' frame call: 256 calls, 2216 us in all, 1 least, 585 most`. Slow packs are reported in the log, not disabled. Measured durations include preemption by higher-priority threads.
- Logging is safe here, making the frame callback the right place to report counters incremented on other threads.
- Assembly frame callbacks must preserve all callee-saved registers required by the Blackfin ABI ([methods](methods.md), section 7).

## Level 1: pictures

Stock screens load their SVG artwork by filename. The base hooks the firmware's SVG loader: if a pack provides an entry for a requested filename, the base builds and supplies it; otherwise the firmware loads the stock asset normally. This mechanism powers both stock screen modifications and custom pack pages.

**Resolution order.** The base queries cards in pack filename order, checking each pack's `pick` callback first. Level 6+ cards only intercept stock screen names they explicitly declare ([level 6](level-6.md), "Pictures that take a place"), so private SVGs cannot accidentally shadow stock screens. The first matching pack serves the asset, unless it yields: starting in base 31, a pack can mark overrides as yielding so another pack takes precedence ([level 6](level-6.md), "Giving way"). For example, a recolor of the signal-flow screen can coexist with a pack that hosts an interactive UI on that screen without either pack knowing about the other. If two non-yielding packs claim the same filename, the earlier file alphabetically wins and the base logs the conflict.

**Private pack pictures.** For a custom UI page, choose a filename the firmware never requests. Call `op1f_picture(card, name)` to look it up exclusively in that pack's picture directory and parse it into a firmware SVG **document**, whose elements can then be queried by `id`.

**The `pick` callback.** If specified on the card, `pick` is called before searching the pack's picture directory. It receives the requested filename and returns the picture name to load from the pack, or `0` to decline. It runs whenever the firmware loads an SVG—during boot, when loading a tape, or when opening a base page—and later calls do not always occur on the display thread. Keep `pick` read-only, fast, and limited to atomic single-word shared state.

**Recipe-based pictures (no stock assets bundled).** A pack never embeds stock OP-1 Field SVGs or derivatives of them. Instead, it embeds *build instructions*, and the base assembles the SVG on the unit at runtime from the unit's own stock files. Two instruction formats exist, identified by their header line.

*Format 1* takes a single stock SVG and inserts custom SVG markup right before its closing tag. Here is `examples/wink/tempo.svg.make` in full:

```
op1f picture 1
size 44094
from tempo.svg 43996 eb050950
add end 98
<circle id="wink_dot" fill="#E52817" stroke="#E52817" stroke-width="2" cx="228.8" cy="30" r="3"/>
```

This starts from the stock tempo screen (43,996 bytes, CRC-32 `eb050950`) and appends a 98-byte red dot named `wink_dot`.

*Format 2* assembles an SVG sequentially from slices of up to eight stock SVGs (copied verbatim or scaled/translated) interleaved with custom SVG fragments:

| Directive | Meaning |
| --- | --- |
| `op1f picture 2` | Format 2 header |
| `size N` | Exact byte length of the assembled SVG |
| `from NAME BYTES CRC` | Declares a source stock SVG by filename, byte size, and CRC-32 (up to 8 sources, indexed from 0) |
| `c S OFFSET LENGTH` | Copies `LENGTH` bytes from source `S` starting at `OFFSET` verbatim |
| `m S OFFSET LENGTH SCALE DX DY` | Copies the same slice while transforming coordinates: `x' = SCALE/1000 · x + DX/1000` (and likewise for `y`) |
| `a BYTES` | Appends the next `BYTES` literal bytes from the instruction stream |

`examples/yoyo/yoyo.svg.make` and `examples/list/list.svg.make` use Format 2 to reuse the SVG header and closing tag from `tempo.svg` around custom vector artwork.

Every `from` directive checks the stock file's exact size and CRC-32. If the stock file on a unit does not match, the base refuses to assemble the picture, falls back to the stock screen (or declines to build the custom page), and logs the mismatch.

`tools/picture_make.py` implements the same assembler on the host so you can validate instructions and render the output locally against a copy of your unit's `content/display` folder (stored outside the repository):

```bash
python -I tools/picture_make.py check --instructions examples/list/list.svg.make --display <a copy of your unit's content/display>
```

**Firmware SVG parser constraints.** The stock SVG parser only supports the subset of SVG used by Teenage Engineering's own assets. Unsupported constructs can hang the unit at boot without an error message:

- Path commands: `M L H V C S` and `z` (case-insensitive). **No arc commands (`A`/`a`).**
- Use only elements, attributes, and values present in stock SVGs. There is no `display` attribute; toggle visibility from code with `op1f_show`.
- `<text>` elements are not supported. Static labels must be vector paths; dynamic text uses `op1f_text` ([below](#text)).
- Use colors from the stock palette (`content/display/palette.svg`) to match the native UI.
- Maximum assembled SVG size is 1 MiB. The base rejects any card whose directory contains a larger picture.
- Avoid `_x` in element `id` attributes unless it starts an Illustrator-style hex escape like `_x2D_` (for `-`). Names such as `knob_x`, `knob_x1`, or `my_xml_page` crash the firmware at boot with an on-screen error.
- Keep numeric literals to at most 4 decimal places (`1.2345` passes; `1.23456` crashes at boot).
- `matrix(...)` requires 6 numbers; `translate(...)` and `scale(...)` require 2 numbers separated by a comma or space (`translate(10)` crashes at boot).

`tools/picture_make.py check` rejects SVGs violating the last three rules and reports the offending `id`, number, or transform.

Generate a pack's picture directory assembly source (for example `examples/wink/wink_pictures.s`) from its recipe into a new file with:

```bash
python -I tools/pack_build.py pictures --recipe examples/wink/recipe.json --out <the file to write>
```

## Level 1: the helpers

Calling any base helper adds an imported symbol to the pack, which the loader resolves against `base.pack`. Helper symbol names sort alphabetically after capability marks, so on an outdated base the loader reports the missing level mark first.

| Helper | Description | Allowed threads |
| --- | --- | --- |
| `op1f_log(level, file, line, format, ...)` | Writes a line to the unit log. `level`: `1` error, `2` warning, `3` info. The tag is extracted from `file` between the last `/` and `.`. While the firmware's log ring is nearly full (the first seconds of a start), the line is held by the base and written in order as soon as there is room ([methods](methods.md), "The log") | Frame callback only (never an input callback) |
| `op1f_ms()` | Milliseconds since the base's first frame | Any thread |
| `op1f_screen(number)` | Returns the SVG document for stock screen `1`–`85`, or `0` if not yet initialized (retry on a later frame) | Display thread |
| `op1f_node(document, name)` | Finds an element in `document` by its `id`, or returns `0` | Display thread |
| `op1f_show(part, on)` | Shows (`on != 0`) or hides (`on == 0`) an element and its children | Display thread |
| `op1f_move(part, matrix)` | Applies an affine transform to an element. `matrix` holds 9 fixed-point integers in 1/1024ths: `[1024, 0, 0, 0, 1024, 0, 1024*x, 1024*y, 1024]` translates by `(x, y)` pixels | Display thread |
| `op1f_picture(card, name)` | Assembles and parses one of the pack's own SVGs into a document, or returns `0` | Display thread |

**Call `op1f_picture` once per picture and cache the result**, even if it returns `0`. Every call reads the `.pack` file, allocates memory, and logs an error on failure. The base tracks up to 8 documents per card for page display and `op1f_text`.

On a document from `op1f_picture`, `op1f_node` is fast after its first call on that document from the card's frame function: the first call walks the document once and keeps a table of its `id`s (base 64), and later calls answer from it, with the same answers. A name the table does not hold is looked up by the firmware as before. One case is outside what the table sees: an element that a pack adds with its own firmware calls, before an element of the same `id` that `op1f_node` already found, is not returned; the earlier-found element is.

Log lines are truncated around 260 characters (including the logger prefix). Avoid logging every frame; log only when state changes.

## Level 2: a page with keys and knobs

Because only one screen is displayed at a time, the base shares screen 77 across all packs (including `fx train`). Packs never reference screen numbers directly. Level 4 extends this with stacked pages ([level 4](level-4.md), "Pages that stack").

To display a custom page, load your SVG document with `op1f_picture`, cache any node handles with `op1f_node`, and open the page:

| Helper | Description | Allowed threads |
| --- | --- | --- |
| `op1f_page_open(card, document)` | Opens a custom page displaying `document` in the current mode, replacing the mode's screen. Returns non-zero if the request was accepted | Frame callback or input callback |
| `op1f_page_close(card)` | Closes the page if it is currently active, restoring the mode's screen | Frame callback or input callback |

- Requests take effect on the base's next frame and become visible the frame after. While active, `now->page` points to your card—**compare `now->page` against your card's address to check whether your page is currently visible.**
- A page closes when the pack calls `op1f_page_close`, **when the unit switches modes**, or when another pack opens its page (last opener wins).
- A pending open request can be silently dropped if the mode changes before the next frame. Always rely on `now->page` as the source of truth.
- **Open pages in response to an input event**, never unconditionally every frame—otherwise you will immediately close every other pack's page.
- `document` must be a document created by `op1f_picture` for the same card; otherwise `op1f_page_open` returns `0`. The base never frees the document, and the pack may update its nodes on every frame whether visible or hidden.
- A pack with no `input` callback can still open a page from its frame callback; all keys and knobs simply pass through to the firmware.

### Keys and knobs

A card's `input` callback is offered every key and encoder event **before the firmware's mode handler**:

```cpp
extern "C" int yoyo_input(const Op1fInput* e) OP1F_NAMED("yoyo_input");
```

Return non-zero to consume the event (suppressing it from later packs and the stock firmware), or `0` to pass it through.

**Dispatch order.** Events are offered first to the pack whose page is currently open, then to all remaining cards with an `input` callback in pack filename order, until one consumes the event. Unclaimed events continue to the stock firmware.

**Matched key-up routing.** Whichever pack consumes a key-down event automatically receives the matching key-up event (regardless of what it returns for the key-up), and no other pack sees it. Key-up events whose key-down went to the firmware go straight to the firmware.

| Field | Description |
| --- | --- |
| `bytes` | Struct size in bytes: 36 at level 2 |
| `what` | `OP1F_DOWN`, `OP1F_DOWN_SHIFT` (pressed while Shift was held), `OP1F_UP`, or `OP1F_TURN` |
| `key` | Key ID, or encoder index for `OP1F_TURN`: `0` blue, `1` ochre/second, `2` grey/third, `3` orange/red |
| `turn` | Encoder delta for `OP1F_TURN`: 1024 per detent, positive clockwise |
| `mode`, `screen`, `shift` | Same values as in `Op1fFrame` |
| `mine` | Non-zero if this pack's page is currently displayed |
| `record` | Pointer to the firmware's 16-byte key-down record: key ID, velocity/value (`127` for buttons, or strike velocity for piano keys), and two timestamp words. `0` for `OP1F_UP` and `OP1F_TURN`. Valid only for the duration of the callback—copy what you need and never retain the pointer |

| Key IDs | Controls |
| --- | --- |
| 0 | Help |
| 1 | Metronome |
| 2–5 | Synth, Drum, Tape, Mixer |
| 6–9 | T1–T4 (four keys below the screen) |
| 10 | Lift |
| 11 | Drop |
| 38 | Shift |
| 54–57 | Encoder click (synthetic down+up generated when an encoder is pressed and released without turning) |
| 61–64 | Encoder press and release |

**Shortcut conflicts.** Packs choose their own shortcuts freely; there is no central registry. If two packs claim the same key combination, **the pack whose filename sorts earlier wins**. Stock-level hooks in `8 tracks`, `sidechain`, `fx train`, and `lfo` run inside mode code, so a card's input callback gets first priority over them:

| Shortcut | Used by |
| --- | --- |
| Hold Tape + T1–T4; hold Mixer | `8 tracks` |
| Shift + Mixer | `sidechain` |
| T3 and encoders on a synth/drum sound riding `fx train`'s `train` row | `fx train` (v18+; Shift + T3 remains stock) |
| T4 and encoders on a synth/drum sound riding `lfo`'s `ufo` row | `lfo` (v12+; Shift + T4 remains stock) |
| Shift + Metronome | Examples `dub`, `sketch`, and `yoyo` (earliest filename wins) |
| Shift + Help | Example `list` |

**Unhandled controls still reach the underlying mode.** While your page is visible, any key or encoder you do not consume is still processed by the hidden stock screen (for example, adjusting mixer levels or effect parameters unseen). If your page should own all four encoders, consume all four while `e->mine` is non-zero. The examples intentionally consume only the specific keys and encoders they use.

### The threads

- **Frame callbacks run on the display thread.** They may log and (at level 3+) perform file I/O.
- **Input callbacks run on the key-handling thread, never the display thread.** For musical keyboard keys, the firmware may dispatch events directly on the thread that generated them, **which can be the audio thread**. Therefore, an input callback must follow audio-thread rules: no logging, no blocking, no firmware calls, and fast return. Record state or counters and let the frame callback act on them. The only helpers safe to call from `input` are `op1f_page_open`, `op1f_page_close`, and (from base 39, on the key thread) `op1f_sample_drop`, which enqueues a drop request asynchronously ([your engine's sample](sample.md)), and (from base 80) `op1f_key_pass`, which hands a press the pack took to the unit ([base 80](#base-80-a-keys-press-handed-on-later)).
- Share only atomic single words between `input` and `frame`, never multi-word structs, since either thread can preempt the other mid-update. See `examples/yoyo/yoyo.cpp` for this pattern.

## Level 3: folders, files and text

### Folders: none, one or several

**Most packs do not need a folder.** If a card declares no folders, nothing on disk is created for it. A pack that stores settings or user-supplied files can declare **0 to 8 folders** in its card:

| Field | Description |
| --- | --- |
| `name` | Folder name exposed to the host computer in USB disk mode, alongside `synth`, `drum`, `tapes`, `mixdown`, `packs`, `logs`, and other packs' folders (for example, `fx train` exposes `fx` and `lfo` exposes `lfo`) |
| `place` | Subdirectory under `user/pf/` on the unit's internal storage |
| `shown` | Whether the folder appears in USB disk mode. Setting `false` creates a private folder (e.g., for internal settings) |

Fields with sensible defaults may be omitted: for a single folder, `name` defaults to the pack's name, `place` defaults to `name`, and `shown` defaults to `true`. File helpers reference folders by 0-based index in this array.

**No folders.** Level 1 and 2 cards have none. A level 3 card that only needs `op1f_text` omits `folders` or sets it to `[]`:

```json
"card": { "level": 3, "frame": "clock_frame", "pick": null, "pictures": true, "input": "clock_input", "folders": [] }
```

**One folder** (as in `examples/list/`). An empty object `{}` derives all fields from the pack name: `list` at `user/pf/list/`, visible in disk mode:

```json
"folders": [ {} ]
```

**Multiple folders.** Specify each entry explicitly. Here folder `0` is visible to the host and folder `1` is private:

```json
"folders": [ { "name": "grooves", "place": "grooves" }, { "name": "settings", "place": "groove-settings", "shown": false } ]
```

This creates `user/pf/grooves/` (shown as `grooves`) and `user/pf/groove-settings/` (hidden), accessed as folder `0` and folder `1`.

**Naming constraints.** Both `name` and `place` must be 1–15 characters from `A`–`Z`, `a`–`z`, `0`–`9`, space, `_`, `-`, and `.`. They cannot start with a space, `.`, or `-`, and cannot end with a space or `.`. Both the build tool and the base reject invalid names.

**Conflict resolution.** Conflicts are resolved in pack filename order, then folder list order, **case-insensitively** (since the host filesystem is case-insensitive):

- **Duplicate `name`** matching a stock folder (`synth`, `drum`, `tapes`, `mixdown`), the loader folder (`packs`), the base folders (`logs`, and `manuals`, for the descriptions and manuals the install page sends), or an earlier shown folder: the folder is hidden from disk mode and the conflict is logged, but the pack still owns its directory on disk.
- **Duplicate `place`** matching an earlier folder: the folder is rejected and logged; file helpers return `OP1F_NO_FOLDER` for that index.

Conflicts within a single pack are rejected at build time.

**Creation timing.** On the base's first frame—before any pack frame callback runs—the base creates `user/pf/` and each valid pack folder, logging one line per folder:

```
folders: 'list' folder 1 of 1, 'list' at user/pf/list/: shown in the disk mode, already on the disk
folders: 1 folder(s) of 1 card(s): 1 shown in the disk mode, 0 the pack's alone, 0 not the pack's, 0 more than the base holds
```

Folders remain on disk if a pack is removed. Nothing reads them, and they can be removed from a computer using the bootloader's USB drive mode.

A pack that needs data in its folder from the start (a sample, a set of presets) can have the install page put it there: its catalog entry lists the files, and the page sends them with the pack ([docs/catalog.md](catalog.md#files-for-the-packs-folders)).

### The disk mode

Users access pack folders through the unit's normal USB disk mode (plug in USB, press COM, and mount the unit as a drive):

- **Each visible folder appears at the drive root**, alongside the stock folders, `packs`, other packs' folders, and (since base 34) `logs`, which exposes the unit's log files ([methods](methods.md), "The log").
- **Flat, single-level listing:** files with names of 1–39 plain ASCII characters not starting with `.` are shown, up to the first 64 files. Subdirectories inside a pack folder are hidden.
- **Host read, write, and delete:** deleting removes the file from disk. Newly copied files must satisfy the same naming rules or they are rejected. An interrupted copy leaves an empty file that can be deleted from the host.
- **Static snapshot:** the firmware builds the virtual directory tree once when disk mode opens. Files created by a pack afterward appear the next time disk mode is entered.

While disk mode is active, `now->disk` is non-zero and **the host owns the folders**. `op1f_write` returns `OP1F_NOT_NOW`, while `op1f_read` reads what is currently on disk. When `now->disk` transitions back to `0`, the host may have added, modified, or deleted files; packs that cache file contents should reload them then.

The base logs both the directory snapshot and each file uploaded by the host:

```
folders: the disk mode shows 'list' with 1 of the 1 file(s) of user/pf/list/ (listed); 0 more, 0 folder(s) inside and 0 other name(s) not shown
folders: the computer brings a new file, user/pf/list/note 01.txt: a place is made for it
```

### Files

Pack files are untyped byte arrays. Packs address them by `(folder_index, filename)`, never by raw disk paths.

| Helper | Description |
| --- | --- |
| `op1f_list(card, folder, names, room)` | Writes null-terminated filenames from `folder` sequentially into `names` (up to `room` bytes) in filesystem order, applying the same filters as disk mode (skipping subdirectories, leading dots, and names over 39 characters). Returns the number of filenames written |
| `op1f_read(card, folder, name, buffer, room)` | Reads the entire file into `buffer`. Returns the byte count (`0` for an empty file) |
| `op1f_read_part(card, folder, name, offset, buffer, bytes)` | Base 68: reads up to `bytes` bytes from byte `offset` into `buffer`. Returns the bytes read (fewer at the file's end, `0` at or past it). A pack reads at most `OP1F_READ_PART_FRAME` (256 KiB) per frame across all its calls ([below](#files)) |
| `op1f_write(card, folder, name, data, bytes)` | Writes `bytes` bytes to `name` (creating or replacing it). Returns `bytes` on success. Maximum size: 1 MiB |
| `op1f_path(card, folder, name, out, room)` | Writes the null-terminated internal disk path (e.g. `user/pf/list/list.txt`, or the folder path if `name` is `0`) into `out` for logging or UI display |
| `op1f_folders(card, folder, names, room)` | Base 79: writes the names of the sub folders of `folder` as `op1f_list` writes file names. Returns how many it wrote |
| `op1f_list_in(card, folder, sub, names, room)` | Base 79: writes the file names of the sub folder `sub` as `op1f_list` does. Returns how many it wrote |
| `op1f_remove_folder(card, folder, sub)` | Base 79: takes the sub folder `sub` off the disk when it holds nothing. Returns `0` when it is gone, or the number of entries it still holds (nothing removed) |

**Sub folders (base 79).** The `name` of `op1f_path`, `op1f_read`, `op1f_read_part`, `op1f_write` and `op1f_remove` may be `<sub>/<file>`: one sub folder of one to sixteen of `a-z 0-9 _ -`, then the file's name as above, at most 80 characters in all. `op1f_write` makes the sub folder when it is missing. Before base 79 such a name answers `OP1F_BAD_NAME`. The three calls above are made from the pack's own frame function only ([base 79](#base-79-the-tapes-on-the-unit-and-sub-folders)).

**Error return codes.** On failure, file helpers return a negative error code:

| Code | Cause |
| --- | --- |
| `OP1F_NO_FILE` (-1) | `op1f_read`: file does not exist (not logged) |
| `OP1F_TOO_LARGE` (-2) | `op1f_read`: file exceeds `room` bytes (nothing read). `op1f_read_part`: `bytes` over `OP1F_READ_PART_FRAME`, or no buffer. `op1f_path`: `room` is too small for the path |
| `OP1F_NOT_NOW` (-3) | Called outside this pack's own frame callback, `op1f_write` or `op1f_read_part` called while disk mode is active, or `op1f_read_part` asked for more than is left of this frame's allowance (nothing read; ask again next frame) |
| `OP1F_NO_FOLDER` (-4) | Card is inactive, or `folder` index is invalid / was rejected |
| `OP1F_BAD_NAME` (-5) | Filename is empty, over 39 characters, starts with `.`, contains `/`, or contains non-ASCII/control characters |
| `OP1F_FAILED` (-6) | Underlying filesystem error (the failing step is logged) |

**Frame-callback restriction.** `op1f_list`, `op1f_read`, and `op1f_write` return `OP1F_NOT_NOW` unless called synchronously from the requesting pack's own frame callback on the display thread. This guarantees the key and audio threads never touch storage. If an input callback needs to trigger a read or write, set a flag word and perform the I/O in the frame callback. `op1f_path` may be called from any thread once the base's first frame has initialized folders.

**Large files, a part a frame (base 68).** `op1f_read` holds the frame callback, and so the display, until the whole file is read: a file of tens of megabytes stops the screen for seconds. `op1f_read_part` reads a part from any offset, so a pack loads a large file over many frames and shows its progress meanwhile. Each pack may read `OP1F_READ_PART_FRAME` bytes (256 KiB) per frame across all its calls; a call that asks for more than is left reads nothing and returns `OP1F_NOT_NOW`. Each call opens, seeks, reads and closes the file, so nothing is held open between frames and the file may change between two calls. A pack that uses it references `op1f_read_part_1` (calling `op1f_read_part` does so), so bases before 68 skip it.

```cpp
static unsigned at;                                    // where the next part starts
int got = op1f_read_part(&op1f_card_mine, 0, "samples.raw", at, memory + at, OP1F_READ_PART_FRAME);
if (got > 0) at += got;                                // progress: at / size
else if (got == 0) { /* the whole file is in memory */ }
```

**Atomic writes.** `op1f_write` writes to a temporary file under `tmp/`, verifies the written size, and renames it over the target—matching how the stock firmware writes files—so a file is never left half-written. All failed writes and the first few successful writes are logged:

```
files: 'list' wrote user/pf/list/list.txt, 45 bytes: it landed (1 written since the start)
```

**Avoid unnecessary I/O.** File operations run synchronously on the display thread and stall rendering for a few milliseconds. Read files once (on the first frame, when opening a page, or after disk mode closes) and write only when data actually changes. For example, `examples/list/list.cpp` scans its folder when opened or when disk mode closes, and writes `list.txt` on page close only if the list changed and `now->disk == 0` (deferring the write until disk mode closes).

### Text

`op1f_text(document, part, text, width)` renders dynamic text into a placeholder element of a document loaded with `op1f_picture`, using the stock UI font.

- **Placeholder element:** a group (`<g id="...">`) containing a stroked `<path>`. The path's top-left corner sets the text origin, and its stroke color sets the text color. In `examples/list/list.svg.make`, each row is a 15-pixel vertical stroke:

```
<g id="list_row1"><path fill="none" stroke="#CDD0C2" stroke-width="1.3" stroke-linecap="square" d="M56,61V46"/></g>
```

- On first use, the placeholder is converted into a text element permanently. Subsequent calls update the string only when it changes.
- `width`: maximum width in pixels before truncating with an ellipsis mark (`0` uses the screen width). Passing an empty string clears the text.
- **Lowercase only.** The stock font has no uppercase glyphs; uppercase ASCII letters render as lowercase. Bytes outside printable ASCII (`0x20`–`0x7E`) render as `?`.
- Returns `1` on success, or `0` on failure (invalid document/part, placeholder is not a group with a stroked path, part `id` exceeds 23 characters, text pool exhausted—512 global / 256 per pack—or called outside a frame callback). Initial refusals are logged.
- Level 4 adds center/right alignment, width measurement, and repositioning ([level 4](level-4.md), "Text, placed and measured").
- **Frame callback only**, on the display thread.

## The lines the base writes into the log

Base log lines report pack loading, runtime behavior, and performance. Each line starts with a timestamp, severity letter, and tag.

| Tag | Prefix | What it reports |
| --- | --- | --- |
| `op1f_cards` | `cards:` | Cards received from the loader, each card's level and capabilities, SVG name conflicts and winner, and per-pack frame timing every 256 frames (rate-limited) |
| `op1f_cards` | `page:` | Page opens (with mode) and closes (with reason); from base 33, held-page activity ([held pages](held-page.md#the-lines-the-base-writes)) |
| `op1f_cards` | `input:` | Key and encoder event counts and how many each pack consumed; last key-down and key-up on screen transitions |
| `op1f_folders` | `folders:` | Folder paths and disk-mode visibility; disk-mode directory snapshots; files uploaded or deleted by the host |
| `op1f_folders` | `files:` | Successful writes, read/write failures, and rejected calls |
| `op1f_text` | `text:` | Placeholder conversions and rejected text calls |
| `op1f_cards` | `paint:` | Level 4: rejected canvas drawing calls |
| `op1f_seq` | `seq:` | Level 5: registered sequencers, per-instrument selection, and sequencer periods |
| `op1f_notes` | `notes:` | Level 5: packs subscribed to note events |
| `op1f_stages` | `stage:` | Level 6: registered audio stages, CPU cost, and why any stage was skipped or disabled |
| `op1f_memory` | `memory:` | Level 6: working memory allocations granted or refused |
| `op1f_options` | `options:` | Level 6 (base 32+): packs with settings, values loaded, menu placement, full categories, settings file writes, and custom settings page opens |
| `op1f_keeps` | `keeps:` | Level 7: persisted parameters written to and read from stock files |
| `op1f_effects` | `effect:` | Level 8: registered effects, active slot assignments, memory usage, and execution timing |
| `op1f_lfos` | `lfo:` | Base 35: registered LFO layers and active slot assignments ([layers](layers.md#the-lines-the-base-writes)) |
| `op1f_engines` | `engine:` | Level 9: registered synth engines, active sounds, memory usage, timing, bundled presets, and user sound count |
| `op1f_sample` | `sample:` | Base 39: sample drop requests, completed frame counts, refusals with reasons, and stock sampler drop counts ([your engine's sample](sample.md#the-lines-the-base-writes)) |
| `op1f_sample_restore` | `sample:` | Base 39: lifted clips restored into pack-engine sounds after reboot, or why restoration was skipped |
| `op1f_drum` | `drum:` | Base 43: registered drum engines, which drum sounds ride which, and when each ride ends ([a drum engine](drum-engine.md#the-lines-the-base-writes)) |
| `op1f_tape_art` | `artwork` | SVGs assembled on the unit and their source byte counts |
| | `aud` | Every 16 seconds: audio-thread CPU load, longest block duration, and blocks per second |
| | `os heap:` | Every 16 seconds: free space at the top of the firmware heap and its low-water mark, then its real free memory (all free pieces together, how many, the largest) and how much of the base's reserve was given to it |
| `op1f_heap` | `os heap topped up:` | When the firmware heap ran out of room and the base gave it a step of its 32 MiB reserve: the step, the request it was for, the total given, and the free memory after it. The screen shows LOW MEMORY at its top left for 5 seconds. When the reserve cannot hold a request, the unit stops with `op1_heap_malloc error` as it does without open-field |
| `op1f_map` | `tape` | A tape's map that was not written whole, or is not what is in memory, with how much of it was read back, and that the good one is kept; a map that had to be opened again, once a start; the tape saved once the disk had room again; one unloaded before that; a new tape or a copy not begun on a nearly full disk |
| | `frame cost:` | On screen changes and periodically: frame time broken down into firmware pre-draw work, firmware rendering, and open-field frame callbacks |

Sample log output from a unit running the first three examples:

```
cards: 3 card(s) from the loader, 3 in use, 0 not used, 0 more than the list holds
cards: 'list' version 1, level 3: a frame call yes, 1 picture(s), a choice among them no, an input function yes
artwork list.svg: put together on the unit, 1694 bytes: 378 from 1 of the unit's own picture(s) and 1316 from user/pk/list.pack, in 2706450 cycles
page: 'list' opened in mode 4, its document at 0x8cb5b0c8 under screen 77, the train's
text: 'list' made a text of the part list_title of its picture
page: 'list' closed: the pack closed it; 1 opened since the start
input: 'list' took 3 down, 3 up, 0 turns since the start
```

A pack that overloads the audio thread shows up in `aud`, and slow UI code shows up in `frame cost:`. `module/build_q_quiet.h` provides a small rate-limiting helper so periodic diagnostic logs emit immediately when values change and stay quiet when idle (used by the examples).

## The four packs of open-field-packs

`8 tracks`, `fx train`, `lfo`, and `sidechain` are standard card-based packs hosted in a separate repository, [open-field-packs](https://github.com/LaP0573/open-field-packs), and serve as full-scale reference implementations of the base API. They rely on the same public interfaces available to any pack: frame callbacks, recipe-built SVGs, pack folders (`fx` for `fx train` presets, `lfo` for `lfo` presets), level 7 persistence in tape and sound files, and mode-scoped pages. From v12 onward, `lfo` registers as an LFO layer (`ufo` in the stock LFO list for synth and drum sounds, [layers](layers.md)). From v18 onward, `fx train` registers as an effect layer (`train` in the stock effect lists for synth and drum sounds) and exposes every level 8 pack effect on its wagons via the shared effect registry. The base has no special-case code for any of them. Anything not yet covered by the base API is handled through each pack's own patch table generated from its `profile.json`.

## What the base does not offer yet

- **Audio stages before an instrument's effect, or per tape track.** Level 6 provides three tap points: post-effect on an instrument, and pre-/post-effect on the master bus.
- **More than eight voices on a drum engine.** A drum engine that sounds (base 63) plays the drum's own eight voices; level 9 engines play the synth's six.
- **More than four knobs on an effect, or eight on a synth engine.** Extra parameters must be persisted via level 7 and edited on a custom page.
- **More from an extra sound.** No pitch bend, pitch offset or per-note level change for an extra, and no more than four extras at once ([base 59](#base-59-extra-sounds)).
- **Subdirectories in USB disk mode.** From [base 79](#base-79-the-tapes-on-the-unit-and-sub-folders) a pack keeps files in sub folders of its own folders (`<sub>/<file>`) and lists and removes them with `op1f_folders`, `op1f_list_in` and `op1f_remove_folder`; USB disk mode still hides them, as `op1f_list` skips them.
- **File writes from an input callback.** Always rejected (`OP1F_NOT_NOW`); defer writes to the frame callback.
- **Global settings inside the firmware's own settings file.** Starting in base 32, pack settings appear in the system settings menu and are persisted by the base in its own settings file ([level 6](level-6.md#settings-base-32)); anything else goes in a pack's level 3 folder.
- **Direct firmware patching through the card.** Packs that must hook stock firmware code directly carry a patch table, as shown in `examples/trampolines/` ([a first pack](first-pack.md), "A pack that changes the firmware"). Two packs cannot patch the same address: the later pack by filename is skipped, and if `base.pack` is skipped, every pack depending on the base is skipped too ([level 6](level-6.md), "Two packs at one place of the firmware").

Extending the base to add a missing capability requires a base change ([below](#a-change-to-the-base)). Open an issue before starting work ([CONTRIBUTING.md](../CONTRIBUTING.md)).

## A change to the base

Because the base is a pack, changing it produces a new `base.pack` from `packs/base.json` and its source files, which is copied onto the unit without reinstalling firmware.

1. **Sources.** `packs/base.json` lists modular source units for cards, pages, input, folders/files, text/canvas painting, sequencers, notes, audio stages, memory, persisted values, effects, and engines. Public API declarations live in `module/build_r6e_card.h`.
2. **Adding capabilities.** Preserve every existing struct field, `asks` kind, and symbol semantics so packs built for older bases continue working unchanged. New levels add a header and a new mark (e.g. `op1f_level_11`); post-level-10 extensions keep the 64-byte card and add a dedicated mark.
3. **Version and release fields in `packs/base.json`.** Leave `version` and `release` untouched in feature PRs—the maintainer bumps them during the base release step after merge ([building](build.md#a-change-to-the-base-and-its-release)). Only bump `interface` if an exported symbol changes semantics, in which case dependent packs must also be rebuilt against the new interface number.
4. **Build output.** `build_all.py` will report `ahead` for `base.pack`, which is expected when sources are ahead of the last release. Do not modify `builder/base.pack`, `builder/base-pack.json`, `catalog/packs/base.json`, or the `base.pack` entry in `packs/built.json`; PR checks reject changes to release artifacts.
5. **Hardware testing.** Copy `out/packs/base.pack` onto the unit over the existing file, reboot, and verify the log.

Changes to the base that also require new loader functionality are much rarer and require a loader update and firmware reinstall ([building](build.md), "A change to the loader"). In that case the base imports the new loader's capability mark so older loaders cleanly skip it and log the missing mark.
