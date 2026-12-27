# Level 8: custom effects

Level 8 lets your pack register an effect in the OP-1 Field's built-in effect lists for synth patches, drum patches, and the master bus. You select it just like `delay` or `punch`. The built-in toggle key turns it on and off, T3 opens its page, the four knobs adjust its parameters, LFOs modulate them, and saving a patch preserves it—without your pack patching the firmware directly.

Level 8 also maintains a registry of all pack-provided effects and lets any pack run them inside its own audio processing. An effect chain can offer your effect on each slot, or a mixer lane can list it alongside its other choices; `fx train` uses this interface for its wagons.

The API definitions are in `module/build_r6e_card.h`. If this document and the header disagree, the header is authoritative.

## The two examples: `ping` and `crush`

[`ping`](../examples/ping/README.md) is a tempo-synced ping-pong echo. It rides on `delay`, allocates 1 MiB of working memory per instance, and lets its echoes ring out after being switched off.

[`crush`](../examples/crush/README.md) reduces bit depth and sample rate. It rides on `punch`, requires no working memory, and keeps no state between blocks.

To try them, place `base.pack`, `crush.pack`, and `ping.pack` in `packs`:

- **On a synth patch**: hold **shift** + **T3** and select `crush`. The list is sorted alphabetically, so it appears near the top, just before `cwo`. Play a note to hear the effect, and press **T3** to view its page.
- **On the master bus**: on the mixer, open the master effect list as usual and select `ping`, between `phone` and `punch`. All audio now echoes in time with the beat. Press **T3** on the mixer to view its page.
- Toggle `ping` off on its page and the remaining echoes ring out naturally.

Neither example handles keys or knobs directly. The firmware adjusts their parameters, and their pages display the live values as played. Reading modulated values requires [level 10](level-10.md), which is why both cards target level 10. The code snippets below come from these examples.

## The ask

A card that adds an effect targets level 8 or later and includes one `effect` ask per effect. Its generated source references the capability symbol `op1f_level_8` (for a level 8 card), so on an older base the loader skips the pack and logs the missing symbol. As with other ask kinds, the pack tool generates the descriptor table from the recipe and rejects configurations the base would ignore. Here is `ping`'s ask:

```json
"asks": [
  {
    "kind": "effect", "name": "ping", "rides": "delay", "mono": false, "tails": true,
    "cycles": 42000, "state_bytes": 1048576, "state_align": 32,
    "process": "ping_process", "reset": "ping_reset", "shown": "ping_shown", "wagons": true,
    "params": [
      {"name": "time", "low": 1, "high": 4, "start": 3},
      {"name": "feedback", "low": 0, "high": 90, "start": 40},
      {"name": "spread", "low": 0, "high": 100, "start": 100},
      {"name": "mix", "low": 0, "high": 100, "start": 30}
    ]
  }
]
```

The tool generates an `Op1fEffect` struct:

| In the recipe | In the table | Description |
| --- | --- | --- |
| `name` | `head.name` | Display name in the effect lists. 1 to 15 characters from `a`-`z`, `0`-`9`, space, `-`, and `_` |
| `mono`, `tails` | `head.flags` | `OP1F_EFFECT_MONO`, `OP1F_EFFECT_TAILS` (see below) |
| `shown` | `head.shown` | Callback invoked when the page enters or leaves the screen (see below). May be null |
| `rides` | `rides` | Built-in effect that your effect rides on (see below) |
| `cycles` | `cycles` | Maximum CPU cycles per `process` call, 1 to 84,000 |
| `state_bytes`, `state_align` | `state_bytes`, `state_align` | Working memory per instance, 0 to 8 MiB, and alignment (power of two from 4 to 4,096) |
| `process` | `process` | DSP callback, invoked once per block on the audio thread |
| `reset` | `reset` | Clears instance memory on the display thread. May be null |
| `params` | `count`, `params` | 1 to 4 parameters, mapped to the four knobs |
| `wagons` | with `true`, the word at `+184`; with `false`, none | Required: `true` or `false`, whether your effect plays on a host's wagons at places of its own ([below](#your-effect-on-a-wagon-its-own-page-and-settings-base-44)) |

**Name constraints.** The name cannot match any of the eleven built-in effects: `delay`, `grid`, `punch`, `phone`, `spring`, `mother`, `nitro`, `cwo`, `vocoder`, `terminal`, `fazer`. **If two packs register the same name, the pack whose filename sorts earlier keeps it**, and the later ask is ignored with a log message; the rest of that pack still runs. Up to 128 pack effects can be registered in total; the 129th and beyond are ignored. Before base 49 the limit was 16.

**List order and numbering.** The firmware sorts effect lists alphabetically by name, so pack effects appear interspersed with built-in ones (`crush` before `cwo`, `ping` between `phone` and `punch`). At each boot, the base assigns each pack effect an ID starting at 15 (built-in effects use lower IDs), ordered by pack filename and then ask order within each card. Any pack that persists an effect selection must store its name, never its numeric ID.

### A label in the lists (base 82)

`"label": "v-eq"` shows `v-eq` in the lists of effects in place of the name. The tool puts the label at the end of the table (212 bytes; the label at +196, behind base 65's more values, which stay 0 when the effect has none). It applies to an effect that is a [layer](layers.md) too. The label is what the list shows; everything else keeps the name: the saved sound or choice, other packs' lookups, the log's other lines. A label must be 1–15 characters of those the name takes. The base leaves it aside, logs a line and shows the name instead in two cases: the label is not in order, or it matches the text of another row in the same list (a stock row, another pack's name, or a label registered earlier). The pack tool refuses such a label at build time, as far as it can see: the stock rows, and the card's own asks. A table without a label, or a base before 82 (which reads only the bytes it knows), shows the name. The base knows its own rows by their number (`id`), never by the text they show. The firmware sorts the list by the text shown, so a labelled effect sits where its label sorts.

## What your effect stands on

Every pack effect rides on one of eight built-in effects: `delay`, `grid`, `punch`, `phone`, `spring`, `nitro`, `cwo`, or `terminal`. That stock effect is what the firmware saves in patch files: its name, its four knob values (within that stock effect's ranges), and **bypassed (off)**. The base separately records which pack effect is assigned and whether it is enabled, storing this alongside presets and in a small dedicated state file for each slot.

This choice has three noticeable consequences:

- **Parameter feel and modulation match the underlying stock effect.** The base maps each knob's full travel bidirectionally onto your parameter range, while knob resolution, step sizes, and LFO scaling follow the stock effect.
- **Without your pack installed, saved patches play dry.** The same applies to the master bus. Opening the effect list highlights the underlying stock effect, T3 shows that stock effect's page with the knobs in their saved positions and the effect bypassed, and pressing T3 again turns the stock effect on. Behavior on stock firmware is identical.
- **With open-field installed but your pack absent**, behavior is the same, and the base logs once per boot: `effect: synth 3 rides 'crush', whose pack is not here: the sound plays dry`. Nothing is lost; reinstalling your pack restores the effect automatically.

Choose the stock effect closest in character to yours (`ping` rides on `delay`, `crush` on `punch`).

## The values

Each effect defines 1 to 4 parameters. Parameter 1 maps to the **blue** knob, 2 to the **second**, 3 to the **third**, and 4 to the **red** knob, matching the built-in effects.

| Field | Description |
| --- | --- |
| `name` | Label shown on LFO pages and your effect page: 1 to 15 characters from `a`-`z`, `0`-`9`, space, `-`, and `_` |
| `low`, `high` | Integer range in your own units: `low` < `high`, span at most 65,535. Negative values are allowed |
| `start` | Default value when the effect is selected, within `[low, high]` |

`process` receives parameter values already scaled to your declared ranges, incorporating knob positions, LFO modulation, and the random key for that block. You never handle raw knob words directly.

**Extra state beyond four parameters** (modes, patterns, toggles) can be stored using [level 7](level-7.md) key-value persistence attached to the patch. For the master bus, cards at level 8 or later can also store level 7 values by including `"master"` in the key's `files` (`OP1F_KEEP_MASTER`). Because the firmware does not provide a writable master file for packs, the base keeps these values in its own store.

From base 65 an effect may declare up to 64 values beside its four knob values, kept with the sound, handed to `process` every block and moved by LFO layers' waves: [more values](more-values.md) tells their recipe and their limits.

## What `process` is handed

`process` is called once per 64-frame block where the firmware runs its built-in effect: on the active synth or drum patch, or on the master bus. It receives an `Op1fEffectBlock`:

| Field | Description |
| --- | --- |
| `bytes` | Struct size: 44 at level 8. Newer bases may pass a larger struct, so only read fields you know |
| `place` | Instance location: 0–7 for synth slots, `OP1F_PLACE_DRUM` (8) + slot for drum slots, `OP1F_PLACE_MASTER` (16) for the master bus, or `OP1F_PLACE_HOSTED` (32) + host slot when another pack runs your effect (see below) |
| `frames` | 64 |
| `left`, `right` | Stereo buffers of signed 32-bit Q1.31 samples (same format as [level 6](level-6.md)). Modify in place and saturate every sum to full scale |
| `values` | Array of `count` parameter values in your declared ranges |
| `on` | `1` when active; `0` only for effects with `OP1F_EFFECT_TAILS` while bypassed |
| `fresh` | `1` on the first block after the instance is initialized (effect selected, patch loaded, slot switched, or boot), or when a host pack sets it |
| `period` | Duration of 1/96 of a beat in frames, scaled by 2^18 (same as level 6): a 16th note is `((period >> 6) × 24) >> 12` frames |
| `playing` | Non-zero while tape playback is running |
| `state` | Pointer to this instance's working memory, or `0` if `state_bytes` is 0 |

The block struct is valid only for the duration of the call. Never store pointers to the struct, its audio buffers, or `state`: your memory is yours only while the base hands it to you, in `process` and in `reset`. From base 47 it goes to another effect once no slot plays yours.

**Audio-thread rules match level 6 in full.** Do not allocate memory, access files, block, log, or call firmware functions. Avoid non-power-of-two integer division, 64-bit multiplication, and floating-point arithmetic. **Saturate every sum to full scale.** Stack usage is capped at 1 KiB (`OP1F_STAGE_STACK_MOST`), so store delay lines in `state`, never on the stack. Among base helpers, `process` may call only `op1f_memory`, `op1f_stage`, `op1f_mask`, `op1f_unmask`, and `op1f_rack_run`. To log diagnostic events, increment counters in `process` and log them from your frame function.

**Multiple instances.** Your effect can be assigned to several patches and the master bus simultaneously. Because only one synth or drum patch plays at a time, at most two built-in slots run concurrently: the active patch and the master bus. Switching to another patch that uses your effect reinitializes the patch instance and sets `fresh = 1`, matching built-in effects; tails do not carry over between patches.

## Two flags

**`"mono": true`** (`OP1F_EFFECT_MONO`): signals that your effect processes a single channel. The base averages left and right into `left` (with `right` pointing to the same buffer) before calling `process`, then copies `left` to both channels afterward. Stereo input is therefore collapsed to mono **even when mix is 0**. `crush` omits this flag—it processes both channels independently at low cost so that mix 0 passes stereo audio untouched.

**`"tails": true`** (`OP1F_EFFECT_TAILS`): keeps calling `process` every block with `on = 0` while bypassed, running after the dry signal so echoes or reverbs can ring out. Without this flag, a bypassed effect is skipped and audio passes dry. When using `OP1F_EFFECT_TAILS`:

- **Stop feeding new input while `on == 0`.** Sum your decaying tail onto the dry signal without altering the incoming audio.
- **Exit early once the tail decays to silence.** `process` continues to be called every block for as long as the effect remains bypassed (potentially for hours). `ping` counts how many frames have elapsed since non-zero audio entered its delay lines and returns immediately once the entire buffer is quiet:

```cpp
if (!on && lines->quiet >= (u32)LINE) return;         // switched off, and the lines hold nothing: the sound goes by
```

## The cost you declare

`"cycles"` declares the worst-case CPU cycle count for one `process` call, from 1 to 84,000 (`OP1F_EFFECT_CYCLES_MOST`)—roughly the budget of the heaviest built-in effect. Effect cycles are not counted against the level 6 stage budget, because your effect replaces a built-in effect of comparable cost.

The base times every call **per instance**, just as it does for level 6 stages, and from base 76 disables nothing for what it declares. An instance is **disabled at that place until an effect is selected there again** only when the unit's whole sound runs out of time and this instance grew the most (eight audio blocks within 512 over 90 % of the block's time: the part whose measured cost rose the most against the blocks before goes, or the heaviest when none rose; [level 6](level-6.md#a-sound-stage)), or if any single call exceeds 290,000 cycles. Bases 75 and earlier also disabled it when eight calls within one second exceeded both `2 × cycles` and `cycles + 20,000`. When disabled, that instance passes audio dry, its page displays `switched off`, the log records the effect name, place, and cycle count, and the red box names its pack. Selecting any entry in the effect list at that place (even re-selecting the stock effect it rides on) re-enables it, and from base 85 so does the owner switching the effect on again with its key, or the red knob on PERFS. Periodically, the base logs call count, peak cycles, average cycles, and overrun count; use these measurements on hardware to tune `cycles`. Take your peak with a computer holding the unit's USB audio open: many owners play that way, and it adds 15,000 to 30,000 cycles to the peak the base logs (measured by hooligan333 on several engines and effects). Measured with the computer's audio closed, your peak comes out that much lower.

Before testing on hardware, estimate the cycle count from the compiled assembly: take the worst-case instruction count for one loop iteration, multiply by 64 frames, add per-block overhead, multiply by ~2 cycles per instruction (matching hardware measurements of `dub`'s stage for a loop accessing main memory), and add 50% headroom. That gave 42,000 for `ping` and 31,000 for `crush`. On hardware, periodic logs later showed peaks of 25,299 cycles for `ping` and 17,427 for `crush`, with zero overruns.

**Avoid branches in inner loops where possible.** Branchless loops have predictable execution time regardless of signal amplitude and will not spike during loud passages. Both examples saturate sums branchlessly:

```cpp
static inline int add_held(int a, int b) {
    u32 s = (u32)a + (u32)b;
    u32 over = 0u - ((~((u32)a ^ (u32)b) & ((u32)a ^ s)) >> 31);   // all ones when the sum went past full scale
    u32 most = ((u32)a >> 31) + 0x7fffffffu;                        // full scale on a's side: 2^31 - 1, or -2^31
    return (int)((s & ~over) | (most & over));
}
```

## Working memory

`state_bytes` specifies the working memory required per instance, up to 8 MiB (`OP1F_EFFECT_STATE_MOST`). You do not need a separate memory ask; the base allocates it from the level 6 working-memory pool within its limits (starting in base 41: spare memory first, then up to 16 MiB of the firmware heap while keeping 8 MiB free; before base 41: 16 MiB total across all packs, keeping 8 MiB free):

- **One allocation for the active patch** (shared across all synth and drum slots, since only one plays at a time) and **one for the master bus**, each allocated on first use, and again after it was released (below).
- **One allocation per hosted slot** when another pack runs your effect (see below), allocated on first request. Once no slot runs it, the base can recycle it for another hosted slot of the same effect, zeroing it again first.

Each allocation is zeroed incrementally across display frames at 256 KiB per frame; the instance passes audio dry until zeroing finishes. **If allocation fails**, the base logs the reason, the instance passes audio dry, and its page displays `no room`. If `state_bytes` is 0, `state` is `0`.

**From base 47, an allocation is released** once nothing rides your effect at that place: the patch's allocation once no synth or drum slot rides it, the master's once the master bus rides another effect, and a hosted slot's when another effect takes over that slot and your memory does not fit it (memory that fits is handed on, zeroed again, as before). The base first waits about 1.5 seconds (1,024 audio blocks), so a selection that comes straight back finds your memory as it was. After that, the next ride allocates afresh: zeroed, with `reset` called before its first block, as on the first ride. So the stock lists can be browsed for as long as the owner likes: the effects the cursor passed over release their memory. A refusal lasts until nothing rides your effect there; the next ride tries again. Before base 47 an allocation was kept until the end of the session, and the base had 16 of them for all packs' effects and engines together (base 46: plus one per engine).

## Starting anew: `fresh` and `reset`

`fresh` is `1` on the first block after an instance is initialized or reinitialized. Clear any per-block state when it is set.

`reset(place, state)` is optional. The base calls it on the display thread before that first audio block whenever the effect initializes on a patch, the master bus, or a hosted slot. Audio passes dry until `reset` returns. **Use `reset` to clear large buffers**, since zeroing 1 MiB on the audio thread would consume most of a block's budget. `ping` clears its full megabyte in `reset`:

```cpp
for (u32 i = 0; i < (u32)(STATE_BYTES >> 2); ++i) word[i] = 0;
((Lines*)state)->quiet = LINE;                        // nothing in the lines
```

**However, `fresh` can arrive without a preceding `reset`.** A host pack running your effect can restart an instance (for example, when rebuilding a chain or switching patches) by setting `fresh = 1` without invoking `reset`. Your `process` callback must therefore handle `fresh` cheaply on its own. Rather than clearing its delay lines in `process`, `ping` resets its write position and valid-sample count so it never reads stale samples:

```cpp
if (now->fresh) {                                     // started anew: the lines forgotten, not cleared
    lines->at = 0;
    lines->filled = 0;
    lines->quiet = LINE;
}
```

Stateless effects need neither. `crush` keeps no state across blocks, omits `reset`, and ignores `fresh`.

## The page on T3

While a patch using your effect is on its effect page (T3), or the mixer displays the master effect page, **your page stands in for the built-in page**, just like a sequencer page at [level 5](level-5.md). You do not open or close it manually. Until you call `op1f_page_stand_in` for the ask, the base displays a blank page with your effect's name at the top, and your frame function draws onto `canvas` below the title using level 4 drawing helpers. Alternatively, pass a custom picture document with `op1f_page_stand_in(card, ask, document)`. Built-in popups render over it as with any pack page ([level 4](level-4.md)).

**`shown(where, how)`** runs on the display thread before frame functions whenever the page's visibility or bypass state changes. `where` identifies the place whose page is visible. `how` is `OP1F_SHOWN_UP`, optionally ORed with `OP1F_SHOWN_OFF` while that instance is bypassed, or `0` when the page leaves the screen. Starting on the frame `OP1F_SHOWN_UP` is reported, `frame->page` points to your card. As with any `shown` callback, store the reported values in single-word variables and do no other work.

**Keys and knobs** are delivered to your input function first, as on any pack page. Unhandled inputs pass through to the firmware: T3 toggles the effect on and off, and the four knobs adjust your parameters. If you intercept a knob yourself, record the turn in your input function and apply the update in your frame function via `op1f_param_set`.

**Indicate bypass status yourself.** Because it is not confirmed whether the firmware draws a bypass indicator on substituted effect pages, both examples paint `off` whenever `shown` sets `OP1F_SHOWN_OFF`. If the base forces an instance dry due to memory exhaustion or cycle overruns, the base draws `no room` or `switched off` below the title itself.

Both examples draw each parameter's value in its knob's color above its name. From `crush`:

```cpp
if (op1f_param_heard(&op1f_card_crush, ASK, where, i, &value) == 0) {
...
paint_centred(canvas, middle, VALUE_Y, text, KNOB[i], VALUE_SCALE);
paint_centred(canvas, middle, NAME_Y, effect->params[i].name, LIGHT_GREY, NAME_SCALE);
```

`op1f_param_heard` is a [level 10](level-10.md) helper that returns the live modulated value so LFO movement is visible on screen. A pack targeting level 8 calls `op1f_param_get` with the same arguments to display the unmodulated knob setting. Parameter names come directly from the generated effect descriptor table so your page always matches the LFO pages.

## The helpers

| Helper | Description | Callable from |
| --- | --- | --- |
| `op1f_param_get(card, ask, place, index, &out)` | Reads parameter `index` of your effect at `place` (unmodulated knob setting, in your units) | Frame and input functions |
| `op1f_param_set(card, ask, place, index, value)` | Sets parameter `index` (clamped to range) as if turned by the knob; audible on the next block and persisted on save (in the patch file for synth/drum, or the base's store for master) | Frame function |
| `op1f_riding(card, ask)` | Returns a bitmask of places currently running your effect: bit `n` for patch slot `n`, bit 16 for master | Frame and input functions |
| `op1f_rack_at(card, place)` | Returns the numeric ID of the pack effect assigned to patch slot `place` (0–15) or master (16), or `0` for a built-in effect or none. Callable by any pack | Frame and input functions |
| `op1f_rack_list(card, &count)` | Returns the list of all registered pack effects (see below) | Frame and input functions |
| `op1f_rack_ready(card, which, id)` | Prepares an effect instance in one of your pack's hosted slots | Frame function |
| `op1f_rack_run(card, which, &run)` | Runs that prepared effect on your audio buffers | Audio thread (e.g., stage `process`) |
| `op1f_rack_off(card, which)` | Base 85, mark `op1f_rack_back_1`. Answers 1 while the effect made ready at `which` is switched off by the base, 0 while it runs or when nothing is made ready there, `OP1F_BAD_NAME` for a card or place the base does not know; an answer only, not an ask | Frame and input functions |
| `op1f_rack_again(card, which)` | Base 85, same mark. Gives that effect another go at once: 0 when done or nothing was off, `OP1F_NOT_HERE` when nothing is made ready there, `OP1F_NOT_NOW` outside the frame function, `OP1F_BAD_NAME` for a card or place the base does not know | Frame function |

`op1f_param_get` and `op1f_param_set` return `0` on success, or `OP1F_NOT_HERE` (your effect is not active at `place`), `OP1F_BAD_NAME` (invalid ask or parameter index), or `OP1F_NOT_NOW` (called from a disallowed context). Values passed to `op1f_param_set` are clamped to `[low, high]`; values returned by `op1f_param_get` are always within range.

## Running another pack's effect inside yours

`op1f_rack_list` returns a pointer to the base's static registry, unchanged from boot onward, with one `Op1fRackEntry` per registered effect ordered by ID:

| Field | Description |
| --- | --- |
| `bytes` | Struct size: 20 at level 8 |
| `id` | Assigned effect ID |
| `pack` | Name of the pack that registered the effect |
| `effect` | Pointer to the pack's `Op1fEffect` descriptor (name, flags, parameters, cycle budget) |
| `rides` | Built-in effect ID it rides on, in the firmware's effect ordering |

To run a registered effect inside your own audio processing:

1. **Prepare the instance in a hosted slot** from your frame function: call `op1f_rack_ready(card, which, id)`, where `which` is `0` to `7` (your own slot index, such as a chain link or mixer lane). On the first call, the base allocates working memory (or recycles an unused buffer) and invokes `reset`, returning `OP1F_NOT_NOW` until ready—keep calling on subsequent frames until it returns `0`. Polling `op1f_rack_ready` every frame with the same effect ID costs only a few comparisons. It returns `OP1F_TOO_LARGE` or `OP1F_FAILED` if memory allocation fails (with a log message), and `OP1F_NOT_HERE` if the effect was disabled at that slot for exceeding its cycle budget. From base 85 `op1f_rack_off` tells that it is off and `op1f_rack_again` re-enables it at once (PERFS brings it back too; see [base 85](base.md#base-85-a-part-switched-off-comes-back)); switching that slot to another effect and back, or stopping requests and runs for a few frames before requesting it again, re-enables it as well.
2. **Execute it** from your audio callback (such as a level 6 stage's `process`): call `op1f_rack_run(card, which, &run)`. The base invokes the effect's `process` on your buffers with `place = OP1F_PLACE_HOSTED + which` and that slot's working memory. It returns `0` if the effect ran, or an error code leaving your buffers untouched. It never logs or blocks.

An `Op1fRackRun` holds `bytes` (36), `id`, `form`, `frames` (64), `left`, `right`, `values`, `on`, and `fresh`:

- **`form`**: `OP1F_RACK_VALUES` passes `count` values in the effect's own parameter units (each clamped to range). `OP1F_RACK_WORDS` passes four raw firmware knob words for the underlying stock effect (values left-shifted by 16 within that knob's range), useful for packs that maintain firmware knob words with built-in LFO modulation.
- **`on`**: `1` when active, or `0` to let a `tails` effect ring out after bypass.
- **`fresh`**: set to `1` to reinitialize the effect at that slot. The base automatically passes `fresh = 1` on the first run after `op1f_rack_ready` prepares an instance.

A pack hosting a lane on the master bus can prepare the selected effect in its frame function and run it in its stage:

```cpp
static const Op1fRackEntry* rack;                 // the base's list, once
static unsigned rack_count, chosen;               // the owner's choice, an index into the list
static volatile unsigned lane;                    // the effect the stage runs, 0 for none: written by the frame
static int lane_values[4];                        // its values in its own numbers: single words the frame writes

extern "C" void lane_frame(const Op1fFrame* now) {
    if (rack == 0) rack = op1f_rack_list(&op1f_card_lane, &rack_count);
    unsigned id = chosen < rack_count ? rack[chosen].id : 0;
    lane = id != 0 && op1f_rack_ready(&op1f_card_lane, 0, id) == 0 ? id : 0;
}

extern "C" void lane_process(const Op1fBlock* now) {
    unsigned id = lane;
    if (id == 0) return;
    Op1fRackRun run = { 36, id, OP1F_RACK_VALUES, now->frames, now->left, now->right, lane_values, 1, 0 };
    op1f_rack_run(&op1f_card_lane, 0, &run);      // 0 when it ran; otherwise the sound went by untouched
}
```

Three details to keep in mind:

- **Your stage is timed including the hosted effect.** Include the costliest effect your stage might run in its declared cycle budget. The hosted effect is also timed on its own at your slot, and its cycles are taken off yours; if the base disables it there (a single call over 290,000 cycles, or, from base 76, the unit's sound running out of time while it grew the most; bases 75 and earlier also at twice its declared cost), `op1f_rack_run` returns `OP1F_NOT_HERE` until you select another effect there (or stop requesting it for a few frames) and re-select it.
- **Provide standard audio block invariants.** Apart from `place`, the hosted effect cannot distinguish your slot from a patch slot. Pass 64 frames of Q1.31 audio and parameter values within their ranges.
- **Instance reuse and limits.** Each hosted slot retains working memory for the last effect it ran; switching to a different effect prepares a fresh instance. Once an instance goes unused across all packs for two frames, the base recycles it for the next request—preferring requests for the same effect, zeroing its memory at 256 KiB per frame (returning `OP1F_NOT_NOW` meanwhile), and calling `reset`, just like a new allocation. Stepping a slot through the effect list therefore does not exhaust memory. The base maintains at most 64 hosted instances across all packs combined; once all 64 exist, a new request reuses a spare instance with no memory or one whose buffer is large enough, or returns `OP1F_FAILED` with a log message if none fits.

**`fx train` is a host pack.** With `fx train` installed, your effect also appears on train wagons in the same alphabetical order as the built-in list. From version 18 onward, it is excluded from the lamp wagon (which holds the patch's own effect), and tapping a wagon holding your effect opens nothing. A wagon holding your effect shows your effect's name in the built-in font, with the picture your effect brings (below) from fx train 26 onward, or the art of the stock effect it rides on when it brings none. If your pack is removed, the wagon stays on the train silently, preserves its name, and resumes playing once your pack is reinstalled.

**Custom wagon artwork.** Your effect can supply custom sprite art for host trains that support it (such as hasis's `snowtrain`, and `fx train` from its version 26; trains unaware of the field ignore it). Add `"wagon"` to your ask, naming a `const Op1fWagonArt` symbol (`module/op1f_wagon_art.h`):

```json
{"kind": "effect", "name": "boost", "rides": "punch", "wagon": "wagon_art", ...}
```

With `"wagons": false` the pack tool then emits a 184-byte `Op1fEffect` table with the artwork pointer at offset `+180`; with `"wagons": true`, a 188-byte one with the same pointer ([below](#your-effect-on-a-wagon-its-own-page-and-settings-base-44)). Any level 8 base accepts the extended table as is. Artwork is at most 80 × 64 pixels: 1 byte per pixel indexing a palette of up to 256 RGB565 colors, with index `0` transparent. Match the train's visual style: `#A2A4A6` line art, near-black `#000005` opaque fills to hide what lies behind, and soft edges premixed against black. Supporting trains render it on `canvas` in the character position, following wagon motion and sway, and dimming it to grey on the siding. If `"wagon"` is omitted or violates the header limits, the train falls back to the underlying stock effect's artwork.

## Your effect on a wagon: its own page and settings (base 44)

Starting in base 44, a host train can display your effect's T3 page for an individual wagon and persist per-wagon settings. See the "Base 44: hosted pages" section of `module/build_r6e_card.h` for the complete interface.

**Every effect ask says `"wagons"`, `true` or `false`; a new effect says `true`:**

```json
{"kind": "effect", "name": "boost", "rides": "punch", "wagons": true, ...}
```

The pack tool refuses an effect ask that leaves the key out (an effect layer may leave it out, and may not say `true`). `"wagons": false` keeps an effect that runs without wagons today as it is, on the fallback below. `"wagons": true` is for code written to take places 32 to 95 (`OP1F_PLACE_HOSTED + n`) and keep its own settings per wagon, by the rules below; a new effect is written that way and says `true`. The catalog takes a new effect, in a new pack or in a new version of a listed one, only when it says `true`; an effect it listed without wagons may stay so ([catalog](catalog.md)).

With `"wagons": true` the pack tool emits a 188-byte `Op1fEffect` table: the artwork pointer at `+180` (`0` if `"wagon"` is omitted) and `OP1F_HOSTED_WAGONS` at `+184`. Because this is an appended field rather than a flag bit, bases prior to 44 read the table as a standard level 8 descriptor and run your effect normally—the same `.pack` file works on base 43 as well. With `"wagons": true`, your effect identifies each hosted wagon instance by its index `n` (`0` to `63`):

- `process`, `reset`, and `shown` receive `place = OP1F_PLACE_HOSTED + n`, and `op1f_param_get`, `op1f_param_heard`, and `op1f_param_set` operate on that wagon's parameters at that `place`. `op1f_param_set` works while that wagon's page is visible.
- `op1f_value_get` and `op1f_value_set` with `where = OP1F_KEEP_HOSTED` and `which = n` read and write per-wagon settings: members of a single small JSON object up to 44 bytes total (sized so three wagons on a patch always fit inside a saved train). Any valid level 7 key name works. The train saves this object with the wagon in its files and saved trains.
- When the train loads another wagon's settings, your keeps ask's `changed` callback receives `changed(OP1F_KEEP_HOSTED, n, 0)` before your frame function.
- Nothing in your pack may assume a place below 17: a table indexed by `place` or `where` holds an entry for every place up to 95, or maps the hosted places itself; no bit mask by place (`1u << place`) is sized for 17 places; and a setting your effect keeps by sound (`OP1F_KEEP_SYNTH`, `OP1F_KEEP_DRUM`, `OP1F_KEEP_MASTER`) it keeps by wagon with `OP1F_KEEP_HOSTED` at a hosted place. `examples/crush/` and `examples/ping/` declare wagons and keep nothing by place.

**Backward-compatibility fallback for pre-base-44 packs.** An effect without `"wagons": true` (a pack built before base 44, or an ask that says `false`: an effect that runs without wagons today, kept as it is) still gets its page on a wagon. While the wagon's patch rides the train, the base presents the wagon to your pack as if the patch itself rode your effect: `process`, `reset`, and `shown` receive the patch's `place`, `op1f_riding` sets that patch's bit, and parameter helpers at that `place` access the wagon whose page is visible. Extra level 7 settings remain patch-scoped, so two wagons of the same effect on one patch share them. This fallback exists only for effects that run without wagons today; do not rely on it in a new effect, as it will eventually be deprecated or removed (which would leave legacy packs without a wagon page, with no other breakage).

**Writing a host train** requires three helpers called from the frame function and the capability symbol `op1f_hosted_1`: `op1f_rack_place` binds a wagon to a patch and supplies its saved settings before `op1f_rack_ready`; `op1f_rack_kept` retrieves what the effect pack wrote so the train can save it with the wagon; and `op1f_rack_page` requests the effect's page for a wagon each frame and returns any knob words changed by that page.

Starting in base 45 (release 0.27), the hosted effect page opens regardless of whether your layer passed a built-in page or a custom page to `op1f_layer_page`. If your train draws a custom page over a built-in page (as `fx train` does on the master bus, over the mixer), the hosted effect page sits beneath yours and `op1f_rack_page`'s return value sets `OP1F_HOSTED_PAGE_READY` (512): close your custom page and the effect's page appears. Bases prior to 45 never set this bit, so a train that waits for it shows nothing new there.

Starting in base 57, a host can also show a wagon's effect page over its own page in any mode (a tape pack's slots, a mixer's lanes), not only on T3 of a sound or the master: `op1f_rack_page_show(card, which, words)` from the frame function, once a frame while the host wants it, with its own page open. It works for an effect that declares wagons only; the knobs go to the effect, every other key to the host, and `words` and the answer read as `op1f_rack_page`'s. A host that calls it imports the mark `op1f_hosted_2`. The details are in the header, "Base 57: a hosted page anywhere".

Starting in base 81, a host can run effects at up to 32 places of its own (`which` 0 to 31) instead of 8. Places 0 to 7 are every host's, as before. Places 8 to 31 go to the first four packs that ask for one: the first `op1f_rack_ready` or `op1f_rack_place` past 7 gives the pack its own table of them until the unit starts again, and a fifth pack's call past 7 answers `OP1F_TOO_LARGE` (one line in the log) while its places 0 to 7 still work. Until a pack holds that table, a place past 7 holds nothing: `op1f_rack_run`, `op1f_rack_kept`, `op1f_rack_page` and `op1f_rack_page_show` answer `OP1F_NOT_HERE` there. An effect without `"wagons": true` is told `OP1F_PLACE_HOSTED + which`, so 40 to 63 at places 8 to 31. All packs together still run at most 64 pack effects at once, and for most effects the processor runs out well before that: plan for `op1f_rack_run` answering `OP1F_NOT_HERE` when the base switches an effect off for its cost. A host imports the count `op1f_rack_places` weakly and holds to 8 on an older base:

```cpp
extern "C" const unsigned op1f_rack_places OP1F_NAMED("op1f_rack_places") __attribute__((weak));

static unsigned places_of_mine() {
    return &op1f_rack_places != 0 ? op1f_rack_places : OP1F_RACK_PLACES;
}
```

## Two packs, and your pack's own places

- **Multiple effect packs coexist.** Effects from different packs can run concurrently in different places (one on a patch and one on the master bus, or on separate patches). Each place runs one effect at a time, matching built-in behavior.
- **No firmware patch sites required.** If an existing effect pack patches the firmware's audio path directly, migrate it to an `effect` ask. The [level 6](level-6.md) conflict warning about two packs patching the same address then no longer applies.
- **Extra sounds (base 59).** A sound whose effect is your pack's effect plays dry when another pack plays it as an [extra sound](base.md#base-59-extra-sounds): your `process` is not called for it. A sound on a layer plays the stock effect under the layer there ([layers](layers.md#for-every-ride-from-base-35-on)).

## The lines the base writes

Places are formatted as `synth 1`–`synth 8`, `drum 1`–`drum 8`, and `the master`. The log tag is `op1f_effects`.

| Line prefix | Meaning |
| --- | --- |
| `effect: '<name>' of '<pack>' stands on <effect>, entry <n> of the lists, <c> cycles a block declared` | Effect registered in the lists (logged once per boot) |
| `effect: <k> more in the unit's lists of effects, ids <a> to <b>, from '<x>' to '<y>'` | Summary line for the effects past the 16th (from base 49; the first 16 get one line each), so that many effects do not push the first boot lines out of the log file |
| `effect: '<name>' of '<pack>' is left aside: ...` | Registration rejected: invalid name, underlying effect, cycle budget, or table, or the base already holds 128 pack effects (before base 49, the 16-effect limit) |
| `effect: ..., shown as '<label>'` | From base 82, the end of the registration line of an effect with a label |
| `effect: the label '<label>' of '<name>' of '<pack>' is left aside: ...` | From base 82, the label was refused, either because it is not in order or because another row of the lists shows it or is named so. The row shows the name |
| `effect: the knob rows of <effect>: ...` | Knob ranges of the underlying built-in effect, as held by the firmware (logged once per boot) |
| `effect: <place> rides '<name>'` | Effect selected at `<place>`, or restored there at boot |
| `effect: <place> rides nothing now: ...` | Effect detached: another effect was selected, a patch without it was loaded, or the firmware replaced it |
| `effect: <place> rides '<name>', whose pack is not here: ...` | Saved patch or master bus references an uninstalled effect pack; plays dry |
| `effect: '<name>' has <bytes> bytes for <place> at ...` | Working memory allocated for `<place>` |
| `effect: '<name>' has no room for <place>: ...` | Working memory allocation failed (the reason is in the memory line just before it); or `the base keeps 64 runs inside packs`, all packs together already running 64 pack effects; or (base 81) `the base keeps places past 7 for four packs`, a fifth pack asking for a place past 7 (`effect: no room for <place>: ...` when it was `op1f_rack_place` that asked) |
| `memory: <name> for <place> is given <bytes> bytes at ...` | A new allocation for that slot; `... again, a block of <n> bytes given back` when it reuses one released earlier (base 47) |
| `memory: <name> for <place> gives back <bytes> bytes at ...` | Allocation released: nothing rides your effect at that slot any more (base 47) |
| `effect: '<name>' this period: ...` | Periodic timing summary (rate-limited): call count, peak cycles, average cycles, and overrun count |
| `effect: '<name>' at <place> is switched off until ...: ...` | One call over 290,000 cycles, or (base 76) `the sound ran out of time and it grew or took the most, ...`: the guard chose it (bases 75 and earlier: overruns in one second). Suffix is `it is switched on again` for a patch or master (its effect switch is put off too; a pick there brings it back as well), or `it is given another go` for a hosted slot. A part that comes back writes `effect: '<name>' at <place> is back: ...` |
| `effect: '<name>' value <n> '<value>' stands at <v>: the knob row of <effect> has no span` | Underlying stock knob has zero span, so parameter stays fixed at `start` |
| `effect: <place> waited <n> frames for the loaded sound's <effect>, which did not come: ...` | Warning: a patch was loaded onto a slot (for example over MIDI to a non-visible slot) and the firmware never applied it; the base reads the slot's current state |

## Limits, in one place

| Limit | Value |
| --- | --- |
| Pack effects | 128 total, numbered 15 to 142 (16 before base 49, numbered 15 to 30) |
| Visibility | Built-in effect lists for every synth/drum patch and the master bus, sorted alphabetically with stock effects |
| Name | 1 to 15 characters from `a`-`z`, `0`-`9`, space, `-`, `_`; cannot match the 11 built-in effects |
| Underlying stock effects | `delay`, `grid`, `punch`, `phone`, `spring`, `nitro`, `cwo`, `terminal` |
| Parameters | 1 to 4, range span at most 65,535 |
| Declared cost | 1 to 84,000 cycles per call |
| Disable threshold | Base 76: the unit's sound out of time (8 blocks within 512 over 90 %) and this instance grew the most, or 1 call exceeding 290,000 cycles; bases 75 and earlier: also 8 calls in 1 second exceeding both `2 × cycles` and `cycles + 20,000` |
| Stack | 1 KiB per `process` call, including callees |
| Working memory | Up to 8 MiB per instance, allocated from the level 6 pool within its limits ([level 6](level-6.md#limits-in-one-place)) |
| Built-in slots running concurrently | 2: the active patch and the master bus (in addition to hosted slots) |
| Hosted slots per host pack | 8 (`which` 0 to 7); from base 81, 32 (`which` 0 to 31, `op1f_rack_places`) for the first four host packs that ask past 7 |

## How `ping` works

`ping` consists of one `effect` ask and a frame function that draws its page—no input function, no data folder, and no custom picture assets.

**Echo topology**, per sample frame, where `a` and `b` are the samples `delay` frames back in the left and right delay lines:

```
in              the mean of the two sides; nothing while switched off
left line       gets in + feedback × b      held at full scale: the right's echo comes back on the left
right line      gets      feedback × a      the left's echo goes over to the right
wet left        a - far × (a - b), wet right b + far × (a - b), far = (1 - spread) / 2
out             each side × (1 - mix) + its wet × mix; switched off, each side as it came + its wet × mix
```

Echoes alternate left, right, left, decaying by `feedback` on each repeat. At 100% `spread`, each channel hears its own delay line; at 0%, both hear the mono average of the two lines.

**Delay time** is computed from `period` without division and clamped to the buffer length:

```cpp
static inline u32 delay_of(u32 period, u32 sixteenths) {
    u32 p = period >> 6;                                  // a 96th of a beat, in frames times 2^12
    if (p > PERIOD_MOST) return LINE - 1;                // slower than the lines can hold anyway
    u32 d = (p * (sixteenths * (u32)SIXTEENTH)) >> 12;
    if (d < 1u) return 1u;
    return d > (u32)(LINE - 1) ? (u32)(LINE - 1) : d;
}
```

At 120 BPM, one 16th note is 5,512.5 frames, and `ping`'s four settings land on 5,512, 11,025, 16,537, and 22,050 frames (exact sample counts rounded down). At any tempo, the result is within one frame of the exact value.

**Memory layout:** the 1 MiB allocation holds a four-word header followed by two delay lines of 131,070 frames each (~3 seconds). Quarter notes at very slow tempos clamp to this maximum.

**Audio safety invariants** (each verified by host-side unit tests):

- Every sum saturates to full scale; full-scale input across all parameter extremes never wraps.
- Feedback is capped at 0.9, guaranteeing strictly decaying echoes.
- Every product rounds toward zero so tails decay to exact zero, allowing `ping` to short-circuit when bypassed.
- At `mix = 0`, buffers are not written and audio passes bit-for-bit unchanged.

## How `crush` works

Processed identically on left and right channels:

- **Sample-rate reduction (`rate`).** Each channel is divided into runs of 2^`rate` frames, holding the first frame across the entire run. Because a 64-frame block contains an integer number of runs at every setting, no state carries across blocks.
- **Drive (`drive`).** Multiplies the held sample by 2^`drive`, saturating to full scale.
- **Bit-depth reduction (`bits`).** Quantizes magnitude to steps of 2^(32 − `bits`), rounding toward zero so silence stays silent.
- **Wet/dry mix (`mix`).** Computes `sample × (1 − mix) + crushed × mix`. At `mix = 0`, the buffer is left untouched.

```cpp
for (u32 i = 0; i < frames; i += run) {
    int crushed = scaled(rough(side[i], drive, steps), mix);
    u32 end = i + run > frames ? frames : i + run;
    for (u32 k = i; k < end; ++k) side[k] = add_held(scaled(side[k], keep), crushed);
}
```

At `drive = 0`, no output sample exceeds the peak amplitude of the input block. At full sample rate, no output sample exceeds the corresponding input sample.
