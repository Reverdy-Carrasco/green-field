# Level 6: Audio Stages, Working Memory, Picture Overrides, and Settings

Level 6 lets a pack process audio directly without patching the firmware. You supply a DSP callback, and the base calls it once per audio block at your chosen insertion point. Level 6 also adds large working-memory allocations (far larger than a pack file can embed), explicit declarations for which stock SVGs your pack overrides, and (from base 32) pack entries inside the OP-1 Field's system settings menu.

The API definitions live in `module/build_r6e_card.h`. Where this document and the header disagree, the header is authoritative.

## The example: `dub`

[`dub`](../examples/dub/README.md) applies a tempo-synced stereo echo to the unit's full output—synths, drums, and tape alike. Hold **shift** and press the **metronome** key in any mode to open its page. The **blue** knob sets the delay length (1 to 8 sixteenth notes), the **second** knob sets feedback, and the **third** knob sets the wet level. While open, `dub` consumes all four knobs so underlying parameters are not adjusted blindly.

`dub` defaults to wet level `0`, leaving the unit's audio bit-identical until you raise the third knob. The code excerpts below come from `dub`.

`sketch` and `yoyo` use the same shift + metronome shortcut. Because `dub`'s filename sorts first, installing `dub` blocks access to those two examples.

## The three kinds of ask

| Kind | Recipe value | Struct type |
| --- | --- | --- |
| Audio stage | `"kind": "stage"` | `Op1fStage` |
| Working memory | `"kind": "memory"` | `Op1fMemory` |
| Picture overrides | `"kind": "places"` | `Op1fPlaces` |

Base 32 adds a fourth ask kind, `"kind": "options"`, for adding pack settings to the unit's settings menu ([below](#settings-base-32)).

Each struct starts with the common ask header ([level 5](level-5.md), "Asks"). Its `name` identifies the ask in log messages. None of these asks has a stand-in page, so `shown` is always `0`.

Cards using any of these asks specify level 6 and reference `op1f_level_6`, causing older bases to skip the pack and log the missing capability symbol. As with other asks, the pack tool generates the structs from the recipe and rejects invalid configurations at build time.

Here are `dub`'s two level 6 asks (its third ask, for per-tape parameter storage, is covered in [level 7](level-7.md)):

```json
"asks": [
  { "kind": "memory", "name": "dub", "bytes": 1048576, "align": 32 },
  { "kind": "stage", "name": "dub", "point": "master_out", "cycles": 40000,
    "listens": false, "memory": "dub", "process": "dub_process" }
]
```

## A sound stage

**Insertion points.** A stage attaches to one of three points in the signal chain:

| `"point"` | Header constant | Signal passed to `process` |
| --- | --- | --- |
| `instrument` | `OP1F_AT_INSTRUMENT` | Instrument output after its insert effect. Called separately for synth (`host == 0`) and drum (`host == 1`) |
| `master_in` | `OP1F_AT_MASTER_IN` | Full mix before the master effect (`host == 2`) |
| `master_out` | `OP1F_AT_MASTER_OUT` | Full mix after the master effect—the final output (`host == 2`) |

At every point, all subsequent stock processing runs normally after the pack stages finish.

**Callback signature and block layout.** `process` runs once per 64-frame block at 44,100 Hz (~690 calls per second) and receives an `Op1fBlock`:

| Field | Description |
| --- | --- |
| `point`, `host` | Insertion point and source (`host` is `2` at both master points) |
| `frames` | `64` |
| `left`, `right` | Stereo sample buffers of `frames` 32-bit signed integers in Q1.31 format (full scale is `-2^31` to `2^31 - 1`, not 24-bit samples inside 32-bit words). Modifying stages write back in place |
| `period` | Duration of 1/96th of a beat at the current tempo, in frames multiplied by `2^18` (~60,211,200 at 120 BPM). Multiplying by 96 overflows 32 bits. Compute one beat as `(period × 3) >> 13` frames (valid above 5 BPM) and one sixteenth note as `((period >> 6) × 24) >> 12`—no division required |
| `playing` | Nonzero while the tape is playing |
| `block` | Count of prior invocations of this stage at this point and host |

The `Op1fBlock` struct and its buffer pointers are valid only for the duration of the call. Never cache them.

**Multiple stages at one point.** Any number of stages can attach to the same point. Modifying stages run first, sorted by pack filename and then ask order. Listening stages (`"listens": true`) run afterward in the same order; they receive a copy of the post-modification audio so anything they write is discarded.

**Audio-thread rules.** `process` executes synchronously on the audio thread. Overrunning causes audible dropouts. Follow these rules strictly:

- No memory allocation, file I/O, blocking, or logging. Store diagnostic counters in variables and log them from your frame function.
- Only call `op1f_memory`, `op1f_stage`, `op1f_mask`, and `op1f_unmask`. Never call other base helpers or firmware functions.
- No division by non-powers-of-two, no 64-bit multiplication, and no floating point. Packs link no C runtime library, so emitting helper calls either fails the build or crashes the unit. Use shifts, lookup tables, and 32-bit integer arithmetic.
- Share state with your frame function using single-word reads/writes or brief `op1f_mask` critical sections (a few microseconds at most).
- **Saturate all sums.** Signed overflow wraps to the opposite rail and produces a loud pop. Clamp every sum to full scale.
- **Keep stack usage under 1 KiB** (`OP1F_STAGE_STACK_MOST`), including all functions called by `process`. `process` runs on the audio thread's small stack below firmware frames. Placing a multi-kilobyte delay buffer on the stack corrupts memory on every block. Allocate delay lines, tables, and buffers in working memory (below) or static pack data.

**Cycle budget.** `"cycles"` declares your stage's maximum CPU cost per block. One 64-frame block has roughly 580,000 CPU cycles total, much of which is consumed by stock firmware. A single stage may declare `1` to `116,000` cycles; a declaration outside that range is ignored at boot with a log message, while the rest of the pack loads normally.

From base 76 the base switches nothing off for what it declares. Every stage starts, whatever the others declare, and runs as long as the unit's sound keeps its time:

- **The guard.** The base times every audio block whole: the unit's own sound and every pack's stages, effects, engines and LFO waves. When eight blocks within 512 (about three quarters of a second) take more than 90 % of the block's time, the sound is about to crackle, and the base switches off one part: the one whose cost grew the most against the blocks before (the heaviest one when none grew; none at all when the unit's own sound alone runs past the line, which switching packs off would not mend). A stage switched off this way stays off **until the owner brings it back with the red knob on PERFS** (base 84 and earlier: until the next reboot); the red box names its pack with `SOUND BUDGET FULL` and the packs that took the most of those blocks. A sound still over loses its next part at the next eight blocks. From base 77 the settings' PERFS page keeps it under WHAT HAPPENED: which part went, where it ran, and the moment that caused it, the packs that held the most of it beside the unit's own parts.
- **One call over `290,000` cycles** (half a block) switches the stage off at once (`TOO SLOW`). From base 85 PERFS can bring it back (see [base 85](base.md#base-85-a-part-switched-off-comes-back)); up to base 84 it stayed off until the next start.

Once disabled, audio bypasses the stage untouched and the base logs the pack name and why. Measurements span call entry to return and therefore include any interrupts serviced mid-call: with a computer holding the unit's USB audio open, many owners' way of playing, that adds 15,000 to 30,000 cycles to a peak (measured by hooligan333 on several engines and effects). Periodic log output reports each stage's call count, peak cycles, and average cycles; the settings' PERFS page shows what each pack costs.

Declare from your measured peak plus a margin: the base no longer acts on it, but packs and tools read it (fx train counts a wagon at its declaration until it has measured it). Bases 75 and earlier let stages in at boot only while all declarations together stayed within `174,000` cycles a block (`instrument` stages counted twice), and disabled a stage when eight calls within one second exceeded both `2 × cycles` and `cycles + 20,000` (`OP1F_STAGE_CYCLES_SPARE`).

`op1f_stage(card, ask)` returns `1` while the stage is actively running and `0` if it was ignored, is waiting for memory, had its memory refused, or was disabled. Your frame function can query this to display status on your UI.

## Working memory

Static zero-initialized pack data is tightly bounded, and pack-code memory is shared across all installed packs. For large buffers (delay lines, loop buffers, large tables), request working memory from the base:

```json
{ "kind": "memory", "name": "dub", "bytes": 1048576, "align": 32 }
```

- **Capacity**: starting with base 41, `1` byte to `32 MiB` per ask and up to `64` asks across all packs. The base allocates first from the unit's `63.75 MiB` spare memory pool (`95.75 MiB` in bases 41 to 49; later bases keep 32 MiB of it in reserve for the firmware's own heap, which they top up when it runs out) and falls back to the firmware heap (up to `16 MiB` total for all packs) only when an ask does not fit in spare memory. Bases prior to 41 cap asks at `16 MiB` each, `16 MiB` combined, and `16` asks total. `align` must be a power of two from `4` to `4,096` (default `4`).
- **Allocation and zeroing**: the base allocates requests on its first frame, ordered by pack filename and then ask order. Memory is zeroed incrementally at `256 KiB` per frame and only exposed once fully cleared. The first `16 MiB` of asks are zeroed first in order, followed by the remainder. `op1f_memory(card, ask)` returns `0` until clearing completes, and returns the stable base pointer thereafter from any thread. One megabyte becomes ready about 4 frames after boot, the first 16 MiB within ~66 frames (matching older bases), and each additional 32 MiB takes ~128 more frames.
- **More spare memory: heap 1**: at its first frame, before it gives any ask, the base also takes the rest of the firmware's second C heap (`heap_malloc(1)`, 24 MiB at `0x82000000`, which the firmware hardly uses) as a stretch of spare memory of its own, through the C runtime's own allocator, and keeps 1 MiB of that heap free. A pack that takes a block of heap 1 at the firmware's start, before the base's first frame, keeps it; one that asks later finds the 1 MiB. The log says `memory: more spare memory: <KiB> KiB from <first> to <end>, the rest of heap 1`, or why there is none.
- **More spare memory: the pack room**: under the loader N2, the rest of its 16 MiB pack room (from `0x85000000`) above the packs it placed at this start is a stretch of spare memory too. Packs are placed there only at the start, so the base takes it from the end of the packs, worked out by the door from `user/pk` as an install's room is, or from the end of the last card's pack when that is higher, plus 64 KiB, to the room's end. There is none under the loader N1, and none at a start that finished an install cut short (the log says why). The log says `memory: more spare memory: <KiB> KiB from <first> to <end>, the loader's pack room above the packs`.
- **Order of the stretches**: an ask takes the first stretch with room for it, and the stretches found at the start (above) come before the two fixed ones. Smaller asks fill them first, and the fixed stretches (32 MiB and 31.75 MiB) stay whole longer for the asks only they can hold: with a large set, two asks of 30 MB each can both be given.
- **Guards**: each stretch found at the start keeps 4 KiB at each end that is never handed out, filled with a pattern and read back a little every frame. When a word of it has changed, the log says `memory: a guard of the spare memory is changed: ...`, with a line for each block in that stretch and the pack that holds it, and the stretch gives no more blocks: a block given back or parked in it is not handed out again, and its rest no longer counts as free. No pack is switched off and none is told it lost its place: a pack keeps the blocks it has.
- **Refusal**: an ask is refused if it exceeds 32 MiB, would be the 65th ask, or cannot fit in either spare memory or the heap (which caps pack usage at 16 MiB and reserves 8 MiB free for the firmware). The base logs the refusal with your pack's name and requested size, `op1f_memory` permanently returns `0`, and your pack runs without it. **Handle a `0` return safely** and surface the error on your pack's UI.
- **The `op1f_memory_2` symbol**: if your pack requires base 41's expanded limits (an ask larger than 16 MiB, or more asks than older bases allow), reference `op1f_memory_2` in your code (for example, by logging it). Older bases will then skip the pack and log the missing symbol.
- A startup memory ask keeps its block until restart.

**Stages automatically wait for their memory.** Set `"memory"` on a stage ask to the name of your memory ask. The base will not invoke `process` until that block is zeroed and ready, and will never invoke it if the allocation was refused. `process` can assume the pointer is valid (though checking it once, as `dub` does, is effectively free).

### On-demand working memory

For a feature used only some of the time, such as a sequencer's sound capture, request a block when the feature starts. Omit the corresponding startup ask from the recipe. A pack that keeps both will reserve both. The capability mark is `op1f_memory_dynamic_1`. A required import of the new functions makes older bases skip the pack. To support older bases, use weak imports and check availability before offering the feature.

Call these functions only from the requesting card's frame callback. The base checks the calling frame and the owner of the ticket.

- `op1f_memory_request(card, bytes, align)` returns a positive ticket. The size and alignment limits above apply. Up to 64 tickets can be live across all packs, sharing the base's pool of reusable blocks with effects and engines. The pool has a place for each of them, so tickets never take one an effect or engine needs. A request can fail at runtime. Handle `OP1F_TOO_LARGE` or `OP1F_FAILED` by keeping the feature off and telling the user. Retry on a new user action.
- `op1f_memory_ready(card, ticket)` returns the zeroed address once clearing finishes. Poll once per frame with the same ticket. A null result means clearing is pending, the ticket is invalid or the caller is outside the owning frame.
- `op1f_memory_release(card, ticket)` returns 0 on success or `OP1F_FAILED` for an invalid ticket. It can cancel a pending request. Both request and release return `OP1F_NOT_NOW` outside the card's frame.

#### One page per active track

`op1f_memory_page(card)` requests a standard 1 MiB block aligned to 32 bytes. Each page is an independent allocation. Keep one ticket per track or work item and request pages only for the ones in use. A tool with eight tracks and two active captures can start with two pages. Use a separate page for temporary recording space only while needed. Pages can land at unrelated addresses.

For a short break, `op1f_memory_park(card, ticket)` makes a ready block available to other users immediately. On success (0), discard every pointer and keep the old ticket only as a cache key. A block still clearing returns `OP1F_FAILED` and keeps its ticket, so use release to cancel it. A parked block counts against neither the live ticket limit nor the pack's PERFS total.

Within two seconds, `op1f_memory_resume(card, key)` can return a **new positive ticket** to the same data. A result of 0 means the cache missed. Request a fresh block and rebuild the contents. A negative result indicates an error. Both calls require the owning frame. Parking is useful for data that can be recreated. Save edits before parking and discard the key when the track or project changes.

This example runs on the display thread. Call `start` once per activation, poll `ready` each frame and call `stop` when done. A positive start result here means the cache hit, so the caller can skip reloading the same track.

```cpp
struct TrackBuffer {
    int ticket, key;

    int start(const Op1fCard* card) {
        if (ticket) return OP1F_FAILED;
        int result = key ? op1f_memory_resume(card, key) : 0;
        if (result < 0) return result;
        key = 0;
        bool hit = result > 0;
        if (!hit) result = op1f_memory_page(card);
        if (result < 0) return result;
        ticket = result;
        return hit ? 1 : 0;
    }

    void* ready(const Op1fCard* card) {
        return ticket ? op1f_memory_ready(card, ticket) : nullptr;
    }

    int stop(const Op1fCard* card) {
        if (!ticket) return 0;
        bool cache = ready(card) != nullptr;
        int result = cache ? op1f_memory_park(card, ticket)
                           : op1f_memory_release(card, ticket);
        if (result == 0) {
            key = cache ? ticket : 0;
            ticket = 0;
        }
        return result;
    }
};

static TrackBuffer tracks[8];
```

For audio, keep the stage running dry until the block is ready. Publish its pointer under the audio mask. Before parking or releasing, detach it under the mask and ensure no reader retains a pointer into it. Unmask before calling the memory API. Closing a page alone does not stop playback.

PERFS counts requested bytes from acceptance through release or parking, including clearing time. The allocator first reuses a fitting free block and clears it before a fresh handoff. If none fits, it can extend a free block at the end of either spare RAM region in place. Separate blocks stay separate and the heap and spare-memory cursors do not rewind, so the free-space figure may stay unchanged. A release cannot revive a startup ask that was refused.

## Pictures that take a place

Stock screens load their SVG assets by filename (such as `tape.svg` or `sketch.svg`). Prior to level 6, any SVG bundled in a pack whose name matched a stock asset automatically replaced that stock screen. While convenient for UI theming, it is also hazardous: stock screens look up required SVG part names at startup, and substituting a mismatched SVG (for example, a pack inadvertently naming its own page `sketch.svg`) can hang boot.

**Starting at level 6, a pack only overrides stock SVGs explicitly listed in a `places` ask:**

```json
{ "kind": "places", "name": "tapes", "names": [ "tape.svg" ] }
```

Any other SVG bundled in your pack remains private regardless of its filename. Your pack loads it with `op1f_picture(card, name)`, while stock screens continue to receive the built-in asset. The base logs this once: `cards: '<pack>' carries a picture named <name> and does not take its place: the unit's own is shown`.

- Up to 256 filenames per ask. Each card may have one plain `places` ask, plus (from base 31) one `gives_way` ask after it (below).
- For every listed filename, the pack tool verifies that a stock SVG of that name exists and that your SVG contains every required part from the stock asset. Otherwise the build fails. Do not bypass this check—it prevents unbootable units.
- **Level 1–5 cards retain the legacy rule**: every SVG they carry is matched against stock screen requests. Build at level 6, or run `tools/picture_make.py census` to audit your SVG names.
- Namespace your private SVG filenames anyway (`dub-page.svg` rather than `page.svg`) to avoid accidental collisions when examples are copied.

### Giving way (base 31)

If two packs override the same stock screen, filename sort order normally picks the winner arbitrarily. Some overrides are purely cosmetic (such as a color theme), while others add functional UI (such as `sidechain`'s ducking page on the signal-flow screen). Cosmetic packs should yield to functional ones by setting `"gives_way": true`:

```json
"asks": [
  { "kind": "places", "name": "looks", "names": [ "master.svg" ] },
  { "kind": "places", "name": "flow", "names": [ "signalflow.svg" ], "gives_way": true }
]
```

An SVG in a `gives_way` list is served only if no other pack serves that filename. Any pack listing the filename in a plain `places` ask (or overriding it from level 5 or lower) takes precedence, unless that pack's `pick` callback returns `0` for the name. No pack needs to know about or reference other packs.

- Place the plain `places` ask before the `gives_way` ask. The pack tool enforces this ordering because bases prior to 31 only inspect the first `places` ask and would otherwise miss your plain list.
- On bases prior to 31, the `gives_way` ask is ignored with a log message and the stock SVG is shown, ensuring cosmetic overrides never hide another pack's UI on older bases.
- The pack tool runs the same required-parts check on both lists.
- Ties between two plain asks or two `gives_way` asks still resolve by pack filename order, with a log message.
- When a `gives_way` pack yields to another pack, the base logs once: `cards: '<pack that gives way>' gives way to '<pack served>' for the picture <name>`.
- In the header, this sets the `OP1F_PLACES_GIVES_WAY` bit in `Op1fKindHead.flags`.

## Settings (base 32)

Packs can expose user-configurable settings directly inside the unit's system settings menu (**shift + COM**, then **T1**). They look and behave like built-in settings, and the base persists them across reboots. (The initial design was contributed by hasis in PR 20.)

**The ask.** A level 6+ card may include one `options` ask containing 1 to 8 options:

```json
{ "kind": "options", "name": "mine", "changed": "mine_changed", "open": null,
  "options": [
    { "name": "dot",   "choices": null, "first": false, "category": "keyboard" },
    { "name": "speed", "choices": [ "slow", "mid", "fast" ], "first": 1, "category": "midi" },
    { "name": "depth", "low": 0, "high": 100, "first": 50 }
  ] }
```

Option names must be 1 to 15 characters from `A`–`Z`, `a`–`z`, `0`–`9`, space, and `. + # % - /` (no `_`), displayed in uppercase by the UI, and unique within the ask.

**Option types:**

| Type | Recipe fields | Display | `first` (default) |
| --- | --- | --- | --- |
| Toggle | `"choices": null` | `OFF` or `ON` | `false` or `true` |
| List | `"choices"`: 2 to 8 strings of 1 to 7 valid characters | The selected string | Zero-based index |
| Integer | `"low"` and `"high"` (`-128` to `127`, `high > low`), no `choices` | The numeric value | Starting integer (defaults to `low` if omitted) |

**Menu placement.** `"category"` selects the left-hand section in settings:

- `"keyboard"`, `"system"`, `"midi"`: appended after the stock entries in KEYBOARD, SYSTEM, or MIDI. Because the right pane displays seven rows, there is room for 4 pack entries in KEYBOARD, 1 in SYSTEM, and 2 in MIDI, allocated in pack filename order. **If a category is full, the option falls back to your pack's page under PACKS**, and the base logs this once at boot. Write your pack so it works regardless of where its options land.
- `"packs"` (or omitted): displayed on your pack's subpage under PACKS, a category the base adds below the six stock categories. The PACKS list shows every pack that has options there or defines an `open` callback, one pack per row.

Controls match the stock settings menu: the **ochre** knob selects a row and the **red** knob adjusts the value (4 detents per step for toggles and lists, 1 detent per step for integers, clamped at both ends). Under PACKS, pressing the ochre knob on a pack name opens that pack's options in the right pane—or invokes its custom page (`open`, below). **T1** returns to the pack list, and pressing T1 on the pack list exits settings. Lists longer than seven rows scroll to keep the selection visible.

`"where"` defaults to `"unit"` (one value unit-wide). `"tape"` is reserved for per-tape settings; base 32 does not implement per-tape options yet and stores them unit-wide.

**Reading values (positions).** `op1f_option(card, i)` returns option `i` (zero-based, matching ask order) as a `0`–`255` position across all types: `0`/`1` for a toggle, the zero-based index for a list, and `value - low` for an integer. **Add `low` to recover a signed integer**: with `low == -20`, a position of `17` represents `-3`. Before the base reads its settings file on the first frame, `op1f_option` returns the option's `first` value. An inactive card, missing/ignored ask, or out-of-range index returns a negative error code. Because it performs a single-byte read, `op1f_option` is safe to call from any thread.

```cpp
int p = op1f_option(&op1f_card_mine, 2);
int depth = p < 0 ? 50 : p;                       // below 0: no such option here, keep the start
```

**Change notifications.** If `changed` is non-null, `changed(option, value)` is called on the display thread on the frame after a user edit, before any frame functions, with the new position. Treat it like level 7's `changed`: record the value and return quickly. Set `changed` to `null` if you prefer polling `op1f_option` each frame.

**Custom settings page (`open`).** Providing an `open` callback lists your pack under PACKS. Pressing the ochre knob on your pack's name invokes `open` on the display thread before frame functions, where you open your custom page (`op1f_page_open`) and close it when finished. When `open` is set, the base does not render a default PACKS options list for your pack; update values from your custom page via `op1f_option_set(card, i, position)`. Options placed in KEYBOARD, SYSTEM, or MIDI still appear in those categories.

`op1f_option_set` takes a position (in the same format returned by `op1f_option`) and is callable only from your frame function (returning `OP1F_NOT_NOW` elsewhere). Passing an out-of-range position (above `1` for toggles, `count - 1` for lists, or `high - low` for integers) or an unknown card/index returns `OP1F_BAD_NAME`. On success it returns `0`, updates the stored value, schedules a disk write, and refreshes any visible settings row. Setting a value programmatically does not invoke `changed`.

**Persistence.** The base stores all pack options in `user/pf/.options` as `<pack>/<option>=<position>` lines. It reads the file on the first frame (accepting both LF and CRLF line endings) and writes updates roughly 1.5 seconds after the last change. Entries belonging to currently uninstalled packs are preserved verbatim, so removing and reinstalling a pack retains its settings.

- **Changes made within the last ~1.5 seconds before power-off are not written.**
- Files larger than 4,096 bytes are neither read nor overwritten; values stay in memory until power-off and a warning is logged.
- If a stored value exceeds an option's valid range (for example, after an option definition changed), it is discarded and reset to `first`.

**Validation.** The base rejects the entire ask (logging the reason) if it has `0` or more than `8` options, contains an invalid option definition (unknown type, out-of-range count or `first`, name outside 1–15 characters), or specifies a `changed` or `open` pointer outside the pack. The pack tool enforces the same checks at build time.

**Compatibility with older bases.** Bases before 32 do not recognize the `options` ask kind: they ignore it with an unknown-kind log line and run the rest of your pack, and they do not export `op1f_option` or `op1f_option_set`. Declare both helpers as optional symbols ([packs](packs.md), "Names: how packs find each other") and fall back to each option's `first` value whenever the symbol is `0` or returns a negative error. Note that `tools/catalog_check.py` rejects catalog entries containing an `options` ask if the cataloged base is older than 32 ([the listing](catalog.md)).

Header details: ask kind `OP1F_ASK_OPTIONS`, struct `Op1fOptions` (712 bytes with `open` at offset `+708`; a 708-byte struct omits `open`), option struct `Op1fOption`, and capability symbol `op1f_options_1`.

### Words your pack names while it runs (base 44)

Static list choices are baked into the card at build time. When the available choices are only known at runtime (such as themes or skins registered by other packs on the first frame), provide a callback instead of a fixed `choices` array:

```json
{ "name": "look", "words": "my_look_word", "first": 0 }
```

```cpp
extern "C" const char* my_look_word(unsigned choice) OP1F_NAMED("my_look_word");
extern "C" const char* my_look_word(unsigned choice) { return choice < count ? names[choice] : 0; }
```

`word(choice)` returns the label for zero-based index `choice` (1 to 15 renderable characters) or `0` past the last choice; the base queries at most 32 choices. It is called only on the display thread—return a pointer from existing pack state without side effects. The option appears on your pack's page under PACKS, and the **red** knob steps through the currently available choices at four detents per step. `op1f_option` returns the selected index, and `changed` and `op1f_option_set` work identically to a static list.

**Persistence by name.** The settings file stores `<pack>/<option>=<word>` rather than a numeric index. On the first frame, before peer packs have registered their items, the option starts at `first`. On subsequent frames, while the persisted word does not match the current index, the base scans `word(0..31)` for a match; once found, it selects that index and calls `changed`. Adding or removing other packs therefore does not shift the user's selection, and a temporarily missing choice keeps its line in the file until the user picks another option.

**Ordering and compatibility.** Dynamic-word options must come **last** in the `options` ask. `Op1fOptions.count` counts only the preceding static options; dynamic-word options sit past `count`, where bases 43 and earlier do not read. As a result, **older bases run the ask without them**: your static options appear normally and `op1f_option` returns a negative error for dynamic-word indices. An ask containing *only* dynamic-word options has `count == 0` and is skipped with a log message on older bases. Base 44 validates each dynamic-word option (1–15 character name, `count == 0`, `first < 32`, callback inside the pack; invalid entries reject the whole ask). Base 44 persists words for up to 8 dynamic-word options unit-wide; a 9th works during the session but resets to `first` on reboot. In the header: `OP1F_OPTION_WORDS` (kind 3), with the callback pointer stored in the first four bytes of `choices`.

## How `dub` works

`dub` consists of one modifying `master_out` stage, 1 MiB of working memory for two stereo delay lines (`2^17` samples per channel, roughly 3 seconds), a blank-page UI, and three parameters. It patches no firmware sites and references no firmware addresses.

**Signal flow**, per frame on both left and right channels:

```
delayed = the line, `delay` frames back
line    = input + back × delayed        held at full scale
output  = input + level × delayed       held at full scale, only when the level is not 0
```

The delay length in samples is derived from `block->period` without division:

```cpp
static inline u32 delay_of(u32 period, u32 steps) {
    u32 p = period >> 6;                                  // a 96th of a beat, in frames times 2^12
    if (p > PERIOD_MOST) return LINE - 1;                 // slower than the lines can hold anyway
    u32 d = (p * (steps * (u32)SIXTEENTH)) >> 12;
    if (d < 1u) return 1u;
    return d > (u32)(LINE - 1) ? (u32)(LINE - 1) : d;
}
```

Shifting right by 6 before multiplying prevents 32-bit overflow across the full tempo range. At very slow tempos where eight sixteenth notes exceed the buffer length, the delay clamps to `LINE - 1`.

**Audio safety invariants**, each verified by host unit tests:

- Every addition saturates to full scale, preventing wrap-around clipping under full-scale input at any parameter setting.
- `back` is capped at 0.6 and `level` just below 1.0, so feedback always decays and stays below full scale.
- Multiplications round toward zero rather than toward negative infinity. Rounding down would leave a `-1` sample stuck at `-1` indefinitely (`-1 * 0.6 -> -1`); rounding toward zero ensures silence decays to exact zero.
- At `level == 0`, the stage leaves the audio buffers untouched, producing a bit-exact bypass.
- Parameters are read once per block as single words; block and clip counters are written only by the stage and logged by the frame function.

**CPU budget.** `dub` declares `40,000` cycles per block. Its inner loop takes roughly 200 cycles per frame (~13,000 per block), with additional cycles spent accessing the delay lines in main RAM (slower than tightly coupled SRAM). On hardware, periodic logs measured a peak of 19,581 cycles per block with zero overruns.

**UI.** `dub` renders directly onto the base's blank page, drawing the `dub` title, three parameter values, and three knob-colored bars. If working memory was refused or the stage was disabled, a single red status line reports the condition.

**Persistence.** Parameters are stored per tape using [level 7](level-7.md). When no tape is loaded or on an older base, `dub` falls back to `dub.bin` in its own hidden folder.

## The lines the base writes

| Log prefix | Meaning |
| --- | --- |
| `stage: '<name>' of '<pack>' at <point>, <n> cycles a block declared` | Stage registered at boot |
| `stage: '<name>' of '<pack>' is left aside: ...` | Stage rejected (a seventeenth stage, invalid struct, or memory refused; bases 75 and earlier also the 174,000 budget) |
| `stage: '<name>' this period: ...` | Periodic timing stats: calls, peak cycles, average cycles (base 75 and earlier also overruns) |
| `stage: '<name>' of '<pack>' is switched off until PERFS brings it back: <n> cycles in one call, ...` | One call over 290,000 cycles |
| `stage: '<name>' of '<pack>' is switched off until PERFS brings it back: the sound ran out of time and it grew or took the most, ...` | Base 76: the guard chose this stage; its mean cycles a block in the blocks over, and before |
| `guard: the sound ran past 90% of its block eight times in a window ...: a part of '<pack>' switched off, ...` | Base 76: the guard tripped; the part's own line follows |
| `guard: the unit's own sound ran past 90% of its block eight times ...: no pack part switched off` | Base 76: the unit's own sound alone was over the line; said once, then at most every 10 seconds |
| `memory: '<name>' of '<pack>' is given <bytes> bytes at ...` | Memory granted, with remaining space (`of the spare memory stay` or `stay free` for heap) |
| `memory: '<name>' of '<pack>' is refused <bytes> bytes: ...` | Memory request refused and why |
| `cards: '<pack>' carries a picture named ... and does not take its place` | A stock screen requested an SVG name that your pack bundles but did not list in `places` |
| `options: <n> pack(s) with options, <n> value(s) read from user/pf/.options ...` | Boot summary (base 32+): loaded values, packs under PACKS, and slots used in KEYBOARD, SYSTEM, and MIDI |
| `options: '<pack>': <n> option(s) on its page under PACKS, full: ...` | Options moved to PACKS because their requested category was full |
| `options: '<pack>' asks for options not in order (...): left aside` | Invalid `options` ask rejected |
| `options: wrote user/pf/.options, ...` | Options file saved after an edit, or `could NOT write` |
| `options: '<pack>' opens its page` | User pressed the ochre knob on your pack under PACKS, invoking `open` |

**On the screen (base 70).** When the base leaves a pack's stage or memory ask aside, or switches a stage off, the unit shows it too, with the log lines above unchanged: a red box at the top left, in the look of the `LOW MEMORY` notice (just under that notice while it is up), one line a pack, such as `DUB IS OFF: SOUND BUDGET FULL`, at most three, then `AND 2 MORE`. The reasons read `SOUND BUDGET FULL` (base 76: the unit's sound ran out of time and this part grew the most, or took the most when none grew; bases 70 to 75: the 174,000 cycles a block the declarations shared), `TOO MANY SOUND PACKS` (a seventeenth stage), `NO MEMORY LEFT` (a memory ask refused at the start, or a stage whose memory was refused), `ITS FILE IS NOT IN ORDER` (an ask whose name, table or declared cost the base cannot take) and `TOO SLOW` (a part switched off for one call; up to base 84 `TOO SLOW, UNTIL RESTART` for a stage or an engine). When the sound or the memory ran out, a last line, `MOST HELD BY ECHO, DRONE`, names the one or two other packs that hold the most of it: for the sound, from base 76 what they took of the blocks that ran out of time, measured, each at least 2 % of a block (bases 70 to 75: their stages' declared cycles, and for the count of stages too), bytes for the memory; `SOUND MOST HELD BY` and `MEMORY MOST HELD BY` when both ran out. The box comes at the start, and when a part is switched off while it plays (from base 76 a pack's effect, engine or LFO wave too, not only a stage), and stays 8 seconds, counted again each time another pack or another shortage joins it. Memory asked after the start, for a pack's effect or engine, is not in it: the pack is told and may ask for less. From base 76 a pack whose effect or wave is picked again after a switch-off leaves the box. From base 75, the PERFS entry of the settings shows what each pack costs, measured ([base](base.md#base-75-what-each-pack-costs-on-a-page)).

## Limits, in one place

| Limit | Value |
| --- | --- |
| Insertion points | 3: `instrument` (post-FX), `master_in` (pre-FX), `master_out` (post-FX) |
| Declared cost per stage | `1` to `116,000` cycles per block |
| Combined cost | None from base 76: every stage starts. Bases 75 and earlier: `174,000` cycles per block of declarations (`instrument` stages counted twice) |
| Disabled until PERFS brings it back (base 84 and earlier: until the next reboot) | Base 76: 8 blocks within 512 over 90 % of the block's time, and this stage grew the most (or, none grown, cost the most); bases 75 and earlier: 8 calls in 1 second exceeding both `2 × cycles` and `cycles + 20,000`. Always: 1 call exceeding `290,000` cycles |
| `process` stack limit | 1 KiB total including callees |
| Total stages | 16 across all packs |
| Working memory (base 41+) | Up to 32 MiB per ask, 64 asks total, alignment 4–4,096; 63.75 MiB spare pool first (95.75 MiB in bases 41 to 49), then up to 16 MiB heap with 8 MiB kept free |
| Working memory (before base 41) | Up to 16 MiB per ask and combined, 8 MiB heap kept free, alignment 4–4,096, 16 asks total |
| Picture override names | 256 per ask, 1 plain `places` ask per card (plus 1 `gives_way` ask from base 31) |
| Settings (base 32+) | 1 ask per card, 1–8 options; lists 2–8 strings; integers `-128` to `127`; 4 pack slots in KEYBOARD, 1 in SYSTEM, 2 in MIDI; 4,096-byte settings file |

## Two packs at one place of the firmware

This conflict can disable every open-field pack at once.

**When two packs patch the same firmware address, the loader keeps the pack whose filename sorts first** and skips the other. The base is loaded as a pack (`base.pack`), and starting at level 6 it owns the audio-path patch sites. If a pack whose filename sorts *before* `base.pack` (starting with a digit, uppercase letter, or `a`) patches any base-owned site, that pack claims the site and **`base.pack` is skipped instead**, along with every pack that depends on the base. Nothing in open-field runs on that boot, and the boot screen reports how many packs were skipped.

A pack that processes audio through a level 6 stage patches no firmware sites regardless of filename. Migrate any legacy pack that patches the audio path directly to a stage. If a pack genuinely requires a direct firmware patch, verify first that the address is not already owned by the base in [the change list](changes.md).

From base 59 the instrument's render and note functions also run for [extra sounds](base.md#base-59-extra-sounds), the sounds a pack plays beside the one the unit is on. A pack with places of its own inside those functions reads `op1f_extra_now` and steps aside while it is not 0: the call is then for an extra, not for the unit's own sound. The pack reads `op1f_extra_now` and never writes it (the header declares it `const` for a pack); it declares the name weak like the rest of the part and takes an address of 0 as "always 0", so that it still runs on an older base. A sound stage in an instrument's path is not run for an extra and does not get its sound, which the base adds behind the instrument's render; a stage at the master gets the unit's whole sound, the extras in it.
