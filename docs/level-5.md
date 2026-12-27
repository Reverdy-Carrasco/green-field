# Level 5: Custom Sequencers and Note Monitoring

Level 5 lets a pack register a custom sequencer in the OP-1 Field's sequencer list—immediately after the seven built-in sequencers—without patching the firmware. You provide a name and a set of callbacks; the base inserts your sequencer into the list, drives your clock and key callbacks, plays the notes you request, cleans up any hanging notes on stop, and displays your custom page in place of the sequencer screen. Level 5 also allows any pack to passively monitor every note sent to the synth or drum engine.

The API definitions live in `module/build_r6e_card.h`. Where this document and the header disagree, the header is authoritative.

## The example: `echo`

[`echo`](../examples/echo/README.md) is a delay-style note repeater. Select `echo` in the synth or drum sequencer list and enable it. Each played note sounds immediately and then repeats in time, fading in velocity on each repeat. On its page, the **blue** knob sets the repeat count (`0` to `7`) and the **second** knob sets the repeat interval, from a quarter note down to a thirty-second note.

`echo` intercepts every key and drives the instrument notes itself, so held keys are never cut off by an echo and retriggered keys start cleanly. MIDI notes outside the two-octave keyboard range are echoed as well. The code excerpts below come from `echo`.

## Asks

Level 4 added the **asks** array to the card. Level 5 defines the first two ask kinds:

| Kind | Recipe value | Struct type |
| --- | --- | --- |
| Sequencer | `"kind": "sequencer"` | `Op1fSequencer` |
| Note listener | `"kind": "notes"` | `Op1fNotes` |

Every ask struct begins with a common header, `Op1fKindHead`, containing its size, name, flags, and a `shown` callback for asks that have a screen. Later levels add new ask kinds following the same layout, and existing structs only ever grow at the end.

You never write ask structs by hand. List your asks in the recipe's `card` object, and the pack build tool generates the card, the asks array, and each struct, binding your callbacks by symbol name. Here is `echo`'s card:

```json
"card": {
  "level": 5,
  "frame": "echo_frame",
  "pick": null,
  "pictures": false,
  "input": "echo_input",
  "folders": [ { "shown": false } ],
  "asks": [
    {
      "kind": "sequencer",
      "name": "echo",
      "synth_only": false,
      "all_midi": true,
      "shown": "echo_shown",
      "tick": "echo_tick",
      "key": "echo_key",
      "run": "echo_run",
      "octave": null,
      "playing": null
    }
  ]
}
```

A level 5 card is still 64 bytes. Its generated source adds an undefined reference to `op1f_level_5`, so an older base skips the pack and logs the missing capability symbol.

The pack tool rejects invalid asks at build time. The base re-validates every ask at boot and ignores any malformed ask with a log message; the rest of your pack continues to run.

## A sequencer's name

- 1 to 15 characters from `a`–`z`, `0`–`9`, `-`, and `_`. This name appears in the sequencer list and is what the firmware saves as the user's selection.
- Cannot match any of the seven stock sequencers: `pattern`, `endless`, `tombola`, `finger`, `sketch`, `arpeggio`, `hold`.
- **On name collisions, the pack whose filename sorts earlier wins.** The later pack still loads, without that sequencer.
- Up to 16 pack sequencers can be registered across all packs; the 17th is ignored.

Pack sequencers are appended after the seven stock sequencers, ordered by pack filename and then by ask order within each card. The firmware assigns numeric IDs dynamically at boot and persists selections by name.

Note: the sequencer list has not been tested on hardware with more than eight rows.

**A label in the list (base 82).** `"label": "v-echo"` shows `v-echo` in the sequencer list in place of the name. The tool puts it at the end of the table (64 bytes; the label at +48), and the label takes the name's characters (no space). The label is what the list shows; everything else keeps the name: the saved sound or choice, other packs' lookups, the log's other lines. A label must be 1–15 characters of those the name takes. The base leaves it aside, logs a line and shows the name instead in two cases: the label is not in order, or it matches the text of another row in the same list (a stock row, another pack's name, or a label registered earlier). The pack tool refuses such a label at build time, as far as it can see: the stock rows, and the card's own asks. A table without a label, or a base before 82 (which reads only the bytes it knows), shows the name. The base knows its own rows by their number (`id`), never by the text they show. The firmware keeps saving the owner's choice as the name. When it looks up a sequencer by the text of its row, the base answers to the label as well as the name. The log's registration line ends `, shown as '<label>'`. A refused label gets its own line: `seq: the label '<label>' of '<name>' of '<pack>' is left aside: ...`.

### Which instrument it is for

`"for"` in the ask says which lists the sequencer is in:

| `"for"` | The synth's list | The drum's list | |
| --- | --- | --- | --- |
| `"both"`, or not said | yes | yes | |
| `"synth"` | yes | no | The same as `"synth_only": true`, which keeps working. Every base knows it |
| `"drum"` | no | yes | From base 86. An older base does not read it and shows the sequencer in both lists |

For a drum sequencer: `{ "kind": "sequencer", "name": "hats", "for": "drum", "tick": "hats_tick", "key": "hats_key" }`.

- The pack tool refuses a `synth_only` that says something else than `for`. Use one of the two.
- `"drum"` is a word behind the label at the end of the table (68 bytes; `OP1F_SEQ_DRUM_ONLY` at +64, and the label's sixteen bytes 0 where there is none). It is not a bit of `head.flags`: a base leaves a sequencer with a flag it does not know out of both lists.
- An update of your pack may make a sequencer drum only that an owner uses on the synth. At the next start the synth is on `endless`, the unit's own, and the log says `seq: the synth was set to '<name>', which is for the drum only: it has another now`. The drum keeps it if it was set to it. The same holds for the drum when a sequencer becomes synth only.
- The base never calls a drum only sequencer for the synth (`host` 0). On a base before 86 the owner can still pick it there, so do nothing harmful when `host` is 0.
- A host pack may play a guest only on the instrument the guest is for: `op1f_guest_tick`, `op1f_guest_key` and `op1f_guest_run` answer `OP1F_BAD_NAME` on the other.

## The five functions

You must provide at least `tick` or `key`. The other three callbacks may be `null`.

| Callback | When called | Thread |
| --- | --- | --- |
| `tick(now)` | On every clock pulse (96 pulses per quarter note) while the sequencer is enabled, its instrument is active, and no patch is loading | Sequencer thread |
| `key(event)` | For every keyboard key and MIDI note (down and up) while the sequencer is enabled, before the instrument plays it | Whichever thread delivers the key: key thread, **audio thread**, or MIDI handler thread |
| `run(host, how)` | `OP1F_RUN_ON` when enabled; `OP1F_RUN_STOP` when the sequencer must stop sounding (disabled, another sequencer selected for that instrument, or instrument switched) | Key thread, MIDI handler thread, or startup thread |
| `octave(host, steps)` | On the clock pulse following an octave key press while the sequencer is enabled | Sequencer thread |
| `playing(host)` | When the UI draws the "playing" indicator; nonzero shows the indicator. If `null`, the indicator is shown | Display thread |

In addition, `Op1fKindHead`'s `shown(where, how)` callback notifies you of page visibility changes (below) on the display thread.

`host` identifies the instrument: `0` for synth, `1` for drum. Each instrument maintains its own selected sequencer, just like stock sequencers. If your sequencer is selected on both instruments, you receive callbacks for both one at a time, though only the currently active instrument ticks.

**Callback rules.** `tick`, `key`, `run`, and `octave` follow the same rules as an input callback: no logging, no blocking, no firmware calls, and fast returns. Because `key` may run on the audio thread, a slow `key` handler directly stalls audio. These callbacks may call `op1f_note_on`, `op1f_note_off`, `op1f_note_bend`, `op1f_note_on_at`, `op1f_seq_restart`, `op1f_mask`, `op1f_unmask`, and `op1f_ms`. Accumulate diagnostic counters in memory and log them from your frame function.

`shown` and `playing` run on the display thread outside your frame function. Only store their state into single words—do not paint, update text, touch files, or open/close pages there.

**Concurrency.** Callbacks can preempt one another or your frame function—for instance, `key` on the audio thread can preempt `tick`. Communicate via single-word reads/writes or protect shared data structures with `op1f_mask` / `op1f_unmask` (below).

## What `tick` is handed

| Field | Description |
| --- | --- |
| `bytes` | Struct size (`32` at level 5). Newer bases may append fields, so check `bytes` before reading extensions |
| `host` | Active instrument (`0` = synth, `1` = drum) |
| `pulse` | Firmware pulse counter, `0` to `47`. Wraps around and resets to `0` when the tape starts or a sequencer restarts the clock |
| `count` | Monotonic tick counter maintained by the base since the sequencer was enabled or last stopped, starting at `0`. **Never reset otherwise**—use this for note timing |
| `tempo` | Tempo in hundredths of a BPM (`12000` = 120 BPM) |
| `us` | Microseconds per pulse at the current tempo |
| `clock` | Clock source: `OP1F_CLOCK_OWN` (internal), `OP1F_CLOCK_TAPE` (tape playback), or `OP1F_CLOCK_MIDI` (external MIDI clock) |
| `jumped` | Nonzero if the firmware reset `pulse` since the previous tick |

A quarter note is 96 pulses, an eighth note is 48, a sixteenth note is 24, and a thirty-second note is 12. `echo` stores its step divisions in a table of these four values.

## What `key` is handed

| Field | Description |
| --- | --- |
| `what` | `OP1F_DOWN`, or `OP1F_UP` for a key whose key-down was consumed by your `key` callback |
| `host` | Instrument (`0` = synth, `1` = drum) |
| `key` | Keyboard index (`0` to `23` from the left), or `MIDI note - 53` for MIDI input. **Match key-ups to key-downs by `key`**: an octave shift between down and up changes `note` |
| `note` | Resulting MIDI note number (`0` to `127`) with the current octave applied |
| `velocity` | `1` to `127` for key-down, `0` for key-up |
| `shift` | Nonzero if shift was held when the key was pressed |
| `from` | Input source: `OP1F_FROM_KEYS` or `OP1F_FROM_MIDI` |

Return nonzero from `key` to consume the event: the instrument does not play it directly, and the matching key-up will be delivered to `key`. Return `0` to let the instrument play it normally.

**Consume the key-down if you need the key-up.** Your `key` callback only receives key-up events for key-downs it consumed. A key-down you pass through (`0`) belongs to the instrument, which handles both note-on and note-off without notifying your sequencer on release. This applies to both the keyboard and MIDI. A sequencer that needs key-hold durations must consume the key and drive the note itself with `op1f_note_on` on down and `op1f_note_off` on up. If you only need to observe notes without intercepting keys, use a `notes` ask instead (below).

`echo` consumes every key. On key-down, it stops any sounding note it already holds on that pitch, starts the new note at the played velocity, and enqueues the key for echoing. On key-up, it ends that note unless another held key still maps to the same pitch:

```cpp
extern "C" int echo_key(const Op1fKey* e) {
    ...                                     // a down or an up of a note 0 to 127, or nothing
    int place = e->key + PLACE_OF_KEY;      // a MIDI key may lie anywhere: held only within the list's bounds
    if (place < 0 || place >= (int)PLACES) return 0;
    ...
    u32 was = op1f_mask();
    ...                                     // the key held or let go by its number, the queue filled
    if (!down) {
        op1f_unmask(was);
        if (ended) end_note(ended - 1u);
        return 1;
    }
    ...
    op1f_unmask(was);
    if (ended) end_note(ended - 1u);
    if (ending) op1f_note_off(&op1f_card_echo, note, 0);
    if (!op1f_note_on(&op1f_card_echo, note, e->velocity, 0)) ++refused;
    return 1;
}
```

Any key index outside `echo`'s table bounds is passed through to the instrument without echoing, because `echo` cannot track its key-up.

By default, while a sequencer is active, MIDI notes outside the keyboard's two-octave range are dropped (matching stock sequencers that ignore out-of-range MIDI). Setting `"all_midi": true` delivers those notes to `key` as well, with `key < 0` or `key > 23`. `echo` enables `all_midi` so it can repeat any MIDI note. **Always bounds-check `key` before indexing an array.**

## Notes out

| Helper | Behavior |
| --- | --- |
| `op1f_note_on(card, note, velocity, flags)` | Triggers a note on the active instrument (`note` `0`–`127`, `velocity` `1`–`127`) |
| `op1f_note_off(card, note, flags)` | Stops a note previously started by your pack |

Both helpers also transmit MIDI according to the unit's MIDI settings unless `flags` includes `OP1F_NOTE_NO_MIDI`.

**Allowed call sites.** Only from your `tick`, `key`, `run`, `octave`, or input callback while the base is invoking it, and only while the active instrument has your sequencer selected. Never call them from your frame function, `shown`, `playing`, or a `notes` listener. Invalid calls play nothing and increment a refusal counter logged under your pack's name.

**Return value.** Returns `1` if the note was forwarded to the engine, or `0` if rejected (inactive card, `note > 127`, `velocity == 0` or `> 127`, note already active in your pack's list on `note_on`, note not active on `note_off`, or disallowed call site). **Forwarded does not guarantee audible sound**: the synth has six voices (a seventh note steals a voice), and no sound plays while a patch is loading.

**Note tracking.** The base tracks active notes per pack and per instrument, which is why a duplicate `op1f_note_on` for an already-sounding note is rejected. **Stop a note before retriggering it.** `echo` does this whenever a key press or scheduled repeat lands on a pitch it already holds.

**How a note ends:**

- Your pack calls `op1f_note_off`.
- **Any stop event.** When the sequencer is disabled, another sequencer is chosen, or the active instrument changes, the base calls `run(host, OP1F_RUN_STOP)`. After `run` returns, the base automatically sends note-offs for every note your pack left active.
- Voice stealing on the synth when a seventh note allocates a voice. The note remains in the base's tracking list; a later `op1f_note_off` is harmless.
- With a sustain pedal held, the engine may sustain a released note until the pedal lifts, though the base already considers it ended.

**Interaction with held keys.** The engine stops notes by pitch regardless of who triggered them and ignores note-on requests for pitches already sounding. Keys passed through to the instrument are not tracked in your pack's list, so calling `op1f_note_off` for that pitch would cut off a user-held key. Consuming all keys—as `echo` does—keeps every note in the base's tracking list so they stay cleanly separated. `echo` never stops a note it did not start; if a repeat fires while that pitch is already held, `op1f_note_on` returns `0` and `echo` skips and counts the repeat, preventing echoes from cutting off held notes while letting later repeats sound after release. Because the base owns all notes your pack started, a stop event silences them even if the key is still physically held.

Octave keys do not transpose notes your pack already started. If you want sounding notes to follow octave shifts, stop and restart them in your `octave` callback.

**Notes on other sounds (base 59).** A sequencer, or a pack that hears the notes, may also play on up to four sounds other than the one the unit is on, with `op1f_extra_note_on` and `op1f_extra_note_off`. They only put the note on the base's list and return, so they may be called from `tick`, `key`, `run`, `octave` and a `note` listener alike. Call `op1f_extra_stop` from `run(OP1F_RUN_STOP)` so that the notes your pack has on the extras end with the sequencer. See [extra sounds](base.md#base-59-extra-sounds).

## Four more helpers

| Helper | Behavior |
| --- | --- |
| `op1f_note_bend(card, note, cents)` | Pitch-bends one of your sounding notes on the synth (`cents` in `-4800` to `4800`; `0` returns to unbent pitch). The note retains its original note number for `op1f_note_off`. If the engine is also playing that pitch from a direct key press, both bend together. Always returns `0` on the drum |
| `op1f_note_on_at(card, note, velocity, flags, cents)` | Triggers a note on the synth that starts at a pitch offset (`cents` in `-4800` to `4800`, as for `op1f_note_bend`; `0` is the unbent pitch). The pitch is passed to the engine together with the note-on, so it applies whichever voice the note gets. A bend sent right after `op1f_note_on` can be lost when the note does not get a free voice (mono, unison, or a stolen voice). Otherwise identical to `op1f_note_on`: same checks, tracking, and return values. Stop the note with `op1f_note_off`; `op1f_note_bend` can move it later. Requires base 51 (capability mark `op1f_note_at_1`). On the drum, from base 69 (capability mark `op1f_note_at_drum_1`), it plays pad `note` of the loaded kit at `cents` rounded to the nearest whole semitone (half away from zero; the drum takes whole semitones), held so that the semitones plus twelve per step of the drum sound's octave stay within `-48` to `47` (at the top octave, +4, the pad plays as it is or lower). On an emulated unit a kit of samples followed the offset, and one of the unit's drum sounds made by an engine with no samples kept its pitch. The kit is not changed; stop the note with `op1f_note_off` of the same pad. If a synth sound is loaded while such a drum note sounds, the unit restarts its held notes and the pad then plays without the offset. From base 69 a pack that calls `op1f_note_on_at` while the unit is on the drum plays the pad there, where a base 51 to 68 returned `0` and played nothing; a pack that needs the drum imports `op1f_note_at_drum_1` |
| `op1f_seq_restart(card)` | Resets the clock phase to step 0, matching stock sequencers on a first key press. No-op when synced to an external clock. On the next tick, `pulse` restarts and `jumped` is nonzero; `count` continues uninterrupted |
| `op1f_mask()`, `op1f_unmask(was)` | Enters and exits a brief critical section during which no other code on the unit runs. Pass the value returned by `op1f_mask()` back to `op1f_unmask()` |

`op1f_note_bend`, `op1f_note_on_at`, and `op1f_seq_restart` follow the same call-site rules and refusal behavior as the note helpers.

A pack that calls `op1f_note_on_at` imports it as a required symbol, so a base older than 51 skips the pack and logs `nobody offers the name it needs`. The base also exports the capability mark `op1f_note_at_1` (a constant `1`) for packs that prefer to import the capability by its mark, like the other additions after level 10. From base 69 it exports `op1f_note_at_drum_1` too, for a pack that plays `op1f_note_on_at` on the drum.

**Keep masked sections to a few microseconds.** Never call base helpers or block inside a masked section. Read or update shared state inside the critical section, unmask, and then perform any helper calls. `echo`'s `tick` dequeues pending keys one at a time like this:

```cpp
u32 was = op1f_mask();
...                          // one waiting key taken off the queue and put into a free place, or into the
                             // oldest echo's place; whether that echo's note was sounding noted
op1f_unmask(was);
if (ending) end_note(note);  // the call, after the section
```

Never disable interrupts directly. `op1f_mask` synchronizes safely across all threads, including the audio thread.

## The page that stands in

When your sequencer is selected and the user opens the sequencer screen, **your page replaces the stock sequencer screen**. The base manages opening and closing it automatically.

```cpp
op1f_page_stand_in(&op1f_card_echo, 0, 0);    // ask 0, the base's blank page, which echo paints
```

| Parameter | Description |
| --- | --- |
| `ask` | Zero-based index of the sequencer ask in your card's asks array |
| `document` | A handle from `op1f_picture`, or `0` for the base's blank page (drawn by your frame function) |

Call `op1f_page_stand_in` from your frame function. It takes effect on the next frame and remains in place until you call it again with a different document. It returns `1` on success, or `0` for an inactive card, an ask without a page, a document not created by your card, or a call outside the frame function. Until you call it, the base shows the blank page with your sequencer's name at the top in light grey.

While your stand-in page is active:

- **The frame's `page` field points to your card.** Draw onto `canvas` when `page == &your_card`. Both the frame struct's `mode` and the input struct's `mode` are `7` while the sequencer screen is open.
- **All key and knob events reach your input function first**, with `mine` nonzero, just like any other pack page. Events you return `0` for fall through to sequencer controls (sequencer key toggles on/off, octave keys shift octave), then to stock keys, and finally keyboard keys reach the instrument (and your `key` callback).
- **Observe thread constraints.** Keys 13–53 (the musical keyboard and shift, key 38) may arrive on the audio thread; all other keys and knob turns arrive on the key thread. Check `thread` in the input struct ([level 4](level-4.md)).
- Any page pushed with `op1f_page_show` stacks above the stand-in page and reveals it again when closed.

`echo` handles the blue and second knobs while its page is open and passes everything else through:

```cpp
extern "C" int echo_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_2 || !e->mine || e->what != (u32)OP1F_TURN) return 0;
    if (e->key == (u32)KNOB_BLUE) turned_repeats = turned_repeats + (u32)(e->turn >> 10);     // 1024 a step; more than 0 up
    else if (e->key == (u32)KNOB_SECOND) turned_step = turned_step + (u32)(e->turn >> 10);
    else return 0;
    ++turns;
    return 1;
}
```

**`shown(where, how)`** is called before frame functions whenever visibility state changes. Starting on the frame where `how` includes `OP1F_SHOWN_UP`, the frame's `page` field equals your card. `where` is the instrument (`0` or `1`). `how` is `0` when your page leaves the screen; otherwise it is `OP1F_SHOWN_UP` optionally combined with:

| Flag | Meaning |
| --- | --- |
| `OP1F_SHOWN_OFF` | The instrument's sequencer is currently disabled |
| `OP1F_SHOWN_COVERED` | The stock SEQ OFF overlay is covering your page (below) |

If another pack pushes a page over yours, `shown` is called with `0`, and called again with `OP1F_SHOWN_UP` when that page closes.

**Octave keys** (keys 36 and 37) shift the instrument's octave as usual. To observe them without blocking them, return `OP1F_SEEN` in your input function ([level 4](level-4.md), "Watching a key"). To react to the shift itself, implement `octave(host, steps)`: return nonzero to transpose notes currently held on the keyboard immediately, or `0` to leave them unchanged.

## When the unit says SEQ OFF

Disabling the sequencer while its screen is open briefly displays the stock SEQ OFF notice. On built-in sequencers, the firmware dims the screen and draws the notice on top. **The base reproduces this automatically over your page**, with no work needed on your part.

While the notice is visible, `shown` sets `OP1F_SHOWN_COVERED` and `page` still points to your card. Continue painting normally. After all pack frame functions finish, the base dims the entire framebuffer (including your drawing) and overlays the SEQ OFF notice. Once the notice disappears, your page renders at full brightness on the next frame.

`echo` paints its UI regardless of `shown`, so its dots and numbers remain visible dimmed beneath the notice.

## The owner's choice, kept

The firmware saves the selected sequencer by name. The base also mirrors that selection in `user/pf/.seq` so it survives boots where your pack is temporarily removed:

- **Pack removed.** On the next boot, the firmware does not recognize the saved name, logs a message, and falls back to `endless`. The base retains your sequencer's name in `user/pf/.seq`.
- **Pack reinstalled.** On the next boot, the base sees that the firmware fell back to `endless`, restores your sequencer, and logs the restoration.
- **User selects another sequencer while your pack is absent.** The base records the new selection and respects it when your pack returns.

**One edge case where your sequencer is restored unexpectedly:** if the user selects `endless` while both your pack **and the base** are uninstalled, the base cannot observe that change. When both are reinstalled, the base sees `endless` alongside your sequencer's name in `user/pf/.seq` and switches back to yours.

## Hosting other packs' sequencers

A sequencer may play other packs' sequencers as parts of its own (a train of cars, each car another pack's sequencer). It never calls another pack's table itself; it asks the base, which calls the guest as it calls a chosen sequencer and hands the notes the guest begins and ends to the host's sink instead of the instrument. The guest runs as built and knows nothing of it. The full rules are in `module/build_r6e_card.h`, "Sequencers hosted by a sequencer".

- `op1f_seq_other(card, which)`: the other packs' sequencers, one by one (`0` past the last).
- `op1f_guest_tick`, `op1f_guest_key`, `op1f_guest_run`: one call of the guest's `tick`, `key` or `run`, its notes to your sink (`Op1fNoteSink`). Only from inside your own `tick`, `key`, `run`, `octave` or input function; `OP1F_NOT_NOW` otherwise, `OP1F_BUSY` while the guest is chosen for an instrument or in another hosted call, while two hosted calls are running already (a host whose sink calls another guest, as a train of hosted cars does: two levels at once at most), or while the base has too few call records free (each hosted level takes two of the table's eight, and three are kept for other threads' calls; the two hosted calls at once are counted over all threads, so a guest's key or run from another thread can answer `OP1F_BUSY` while a two-level tick runs). A guest that answers `OP1F_BUSY` was not called: the note it would have played is yours to play or drop. A hosted tick counts for the usage page as a sequencer's own tick does. Notes your sink plays on with `op1f_note_on` are yours, and the base ends them when your sequencer stops.
- `op1f_guest_bends(card)`: from then on a guest's `op1f_note_bend` inside a hosted call reaches your sink as `OP1F_NOTE_BENDS`, the cents (`-4800` to `4800`) in `velocity`, and a guest's `op1f_note_on_at` as a begin followed by such a bend (without it, a guest's bend answers `0` and its `op1f_note_on_at` begins a plain note). A guest that tunes its notes (a maqam) needs it.
- `op1f_guest_show(card, guest)`: while your sequencer is chosen and its screen is up, the guest's own page stands in for the sequencer's screen in place of yours, with the keys and knobs; `guest` `0`, or leaving the screen, gives your page back.

An older base has none of them. Import the mark `op1f_seqhost_1` and the names weakly, and play no guest while the mark's address is `0`:

```cpp
extern "C" const unsigned op1f_seqhost_1 OP1F_NAMED("op1f_seqhost_1") __attribute__((weak));
extern "C" const Op1fSequencer* op1f_seq_other(const Op1fCard*, unsigned) OP1F_NAMED("op1f_seq_other") __attribute__((weak));
const Op1fSequencer* guest = (&op1f_seqhost_1 != 0) ? op1f_seq_other(&card, 0) : 0;
```

A pack in a repository of its own declares these itself (with `OP1F_NAMED`, as the examples of `op1f_key_pass_1` and `op1f_sub_folders_1` do), without `module/build_r6e_card.h`.

## Your sequencer's settings

Store sequencer settings and patterns in your pack's own folder ([level 3](base.md#level-3-folders-files-and-text)), reading them in your frame function into shared words. Never write to the base's internal files or stock firmware settings. `echo` stores its two parameters in `echo.bin` inside a hidden folder (not visible in disk mode). It reads the file on its first frame and writes it once values have changed and remained steady for one second, or when its page closes—and never while disk mode is open.

To store sequencer settings per sound or per tape instead, see [level 7](level-7.md).

## The notes heard

Any pack can subscribe to **every note start and end sent to the instrument**, regardless of source: keyboard, MIDI, built-in sequencers, or pack sequencers. This is designed for passive listeners such as recorders or visualizers. A pack that needs to alter or intercept notes should register a sequencer with a `key` callback instead.

```json
"asks": [ { "kind": "notes", "name": "meter", "note": "meter_note" } ]
```

The base invokes `note(event)` for each note before the instrument processes it, **on whichever thread generated the note**, including the audio thread. Input-function constraints apply. The callback returns `void`, modifies nothing, and cannot call note output helpers.

| Field | Description |
| --- | --- |
| `what` | `OP1F_NOTE_BEGINS` or `OP1F_NOTE_ENDS` |
| `host` | Active instrument (`0` = synth, `1` = drum), or another value when neither is active (MIDI-only output) |
| `note` | MIDI note number, `0` to `127` |
| `velocity` | `1` to `127` on note start, `0` on note end |
| `flags` | `OP1F_NOTE_NO_MIDI` if the note is not also sent out over MIDI |

**Limitations.** A `notes` listener observes note requests sent to the engine, not actual sounding voices:

- Internal engine stops produce no callbacks (switching instruments, loading a patch, or voice stealing by a seventh note).
- Duplicate note-ends or note-ends for unstarted notes can occur.
- Note-starts arrive even if the engine ignores them (already-sounding pitch or patch currently loading).

If you track active notes, treat the set as an upper bound and clear it whenever the frame's `mode` changes. Up to 8 `notes` asks are supported across all packs; a 9th is ignored.

## The lines the base writes

| Log prefix | Meaning |
| --- | --- |
| `seq: '<name>' of '<pack>' is in the list of sequencers as number <n>, for the synth and the drum` | Assigned sequencer index and the instruments it is for, logged once at boot |
| `seq: '<pack>' asks for a sequencer '<name>', which ...: left aside` | Reason a sequencer ask was rejected |
| `seq: the synth's sequencer is '<name>'` | Active sequencer changed (or `the drum's` for drum) |
| `seq: '<name>' put back for the synth` | Sequencer restored after a boot without the pack |
| `seq: the synth was set to '<name>', which is for the drum only: it has another now` | Base 86: the saved choice is not for that instrument (or `the drum`, for one that is synth only) |
| `seq: '<name>' this period:` | Periodic summary: ticks, keys (consumed), notes on/off, notes cleaned up on stop, and refused calls |
| `page: '<pack>' stands in for the sequencer's screen of the synth` | Stand-in page activated (closing also logs the reason) |
| `page: the unit's own notice drawn over the page of '<pack>', the page darkened under it` | Stock SEQ OFF overlay rendered over your page |
| `notes: '<name>' of '<pack>' hears the notes` | Note listener registered, logged once at boot |

A nonzero refused-call count indicates that your pack called a note helper from a disallowed context or called `op1f_note_off` for a note it did not have active.

## Limits, in one place

| Limit | Value |
| --- | --- |
| Pack sequencers | 16 total |
| Sequencer name | 1 to 15 characters from `a`–`z`, `0`–`9`, `-`, `_` |
| Note listener asks | 8 total |
| Tracked notes per pack | 128 per instrument |
| Velocity | 1 to 127 |
| Stand-in pages | 1 per sequencer |
| Masked critical section | A few microseconds |

## Moving a sequencer that changes the firmware over to an ask

Before level 5, a sequencer pack had to patch firmware code directly: the player switch, the two name-to-ID lookups, the two controller getters, factory catalog read/write, and typically the sequencer list, selection handler, note functions, key/knob dispatchers, and frame loop. **A level 5 base owns all of those sequencer patch sites itself**, along with the note entry points.

**When two packs patch the same firmware address, the loader keeps the pack whose filename sorts first** and skips the other. The base is itself a pack (`base.pack`). Any pack sorting after `base.pack` that patches a base-owned site is skipped (logging the conflict and showing `1 left out` on the boot screen). Worse, a pack whose filename sorts *before* `base.pack` (starting with a digit, uppercase letter, or `a`) claims the patch site and **causes `base.pack` to be skipped instead**, taking down every pack that depends on the base. A pack using a level 5 sequencer ask patches none of these sites regardless of filename. Legacy sequencer packs that still patch them must either be removed or migrated to an ask:

1. **Remove those patch entries from your table**: the player switch, name lookups, controller getters, catalog read/write, list and selection hooks, note functions, key/knob dispatchers, and frame loop. The base provides clean replacements for all of them.
2. **Delete the supporting glue code**: player construction using firmware constructors and copied vtables, controller copies, vtable comparison guards, hard-coded type IDs and list IDs, catalog row insertion, and factory-file filtering. The base assigns IDs at boot and manages catalog entries automatically.
3. **Port each component to the level 5 API:**

| Legacy approach | Level 5 replacement |
| --- | --- |
| Player key-down and key-up vtable slots | `key` callback: return nonzero to consume (receive key-up and drive notes yourself), `0` to pass through (no key-up) |
| Player clock-step slot and custom tick counters | `tick` callback with `count`, `tempo`, `us`, `clock`, and `jumped` |
| Player start, stop, and reset slots | `run` callback with `OP1F_RUN_ON` and `OP1F_RUN_STOP` |
| Reading global instrument and sequencer type words | `host` parameter passed to every callback |
| Controller screen slot opening a page directly | Call `op1f_page_stand_in` once from your frame function; track visibility via `shown` |
| Reading back a marker pixel from the framebuffer | `shown` callback and the frame's `page` field |
| Drawing into the framebuffer from a custom hook | Paint onto `canvas` inside your frame function while `page` equals your card |
| Controller key/knob slots and dispatcher hooks | Input function checking `mine`; consume only the controls your page uses |
| Intercepting octave keys manually | Return `OP1F_SEEN` to monitor them, and implement `octave` to handle shifts |
| Direct calls to firmware note functions | `op1f_note_on` and `op1f_note_off` |
| Hooks on firmware note functions to observe notes | A `notes` ask |
| Custom note queue drained with interrupts disabled | Guard data shared between `key` and `tick` with `op1f_mask` / `op1f_unmask`, and call note helpers after unmasking |
| Retriggering a note shared between chords | Same rule: call `op1f_note_off`, then `op1f_note_on` (the base rejects duplicate note-ons) |
| Storing settings in a stock player's struct | Pack folder (level 3) or [level 7](level-7.md) |
| `synth_only` in the catalog entry | `"for": "synth"` in the sequencer ask (or `"synth_only": true`) |
| Firmware logger | `op1f_log`, called from your frame function only |

4. **Update the recipe**: set card level to 5, declare the sequencer ask with your callback symbols, and list any folders you need. Regenerate the card source with the pack tool ([the base](base.md), "The card").
5. **Build and verify.** Your patch table should now be empty; running `check` with `tools/pack_build.py` should report zero firmware patches and display your ask. On hardware, your sequencer appears at the end of the list and its assigned index is logged at boot.

Any symbols your pack exports to other packs continue to work through the loader's inter-pack symbol resolution as before.
