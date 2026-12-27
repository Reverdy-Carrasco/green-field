# Level 4: Page Stacking, Drawing, Text, and Input

Levels 1 through 3 get a page onto the screen. Level 4 adds the APIs needed for rich custom UIs: stacking pages over existing screens, a shared blank canvas page, aligned and measurable SVG text, direct framebuffer drawing primitives, file deletion, non-consuming key monitoring, and input thread identification.

Level 4 also adds the **asks** list to a pack's card—declarative requests that a pack makes of the base. Level 4 itself defines no ask kinds; levels 5 through 9 populate them ([level 5](level-5.md), [level 6](level-6.md), [level 7](level-7.md), [level 8](level-8.md), [level 9](level-9.md)).

The API definitions live in `module/build_r6e_card.h`, which your pack includes. It references no firmware addresses. Where this document and the header disagree, the header is authoritative.

## The example: `sketch`

[`sketch`](../examples/sketch/README.md) is a simple drawing board. Hold **shift** and press the **metronome** key in any mode to open its page: a black board with a small blue cross in the center and a title at the top. Turning the **blue** knob moves the cross horizontally, turning the **second** knob moves it vertically, and each movement leaves a line behind. Pressing the **red** knob clears the board. Pressing the **third** knob toggles between `sketch`'s SVG page and the base's blank page. Shift + metronome closes it.

`sketch` stores the drawing in `sketch.bin` inside its own folder, which is visible in disk mode. Clearing the board deletes the file. The code excerpts below come directly from `sketch`.

Shift + metronome opens three of the examples: `dub`, `sketch`, and `yoyo`. Because packs handle input in alphabetical filename order, the earliest filename claims the shortcut—with `dub` installed, `sketch` and `yoyo` cannot be opened, and with `sketch` installed, `yoyo` cannot be opened. Keep only one of the three installed at a time.

## The card at level 4

A level 4 card is 64 bytes. After level 3's folder fields, it adds two fields: a pointer to the asks array and its count. You never populate either by hand. Here is `sketch`'s card in its recipe:

```json
"card": { "level": 4, "frame": "sketch_frame", "pick": null, "pictures": true, "input": "sketch_input", "folders": [ {} ], "asks": [] }
```

The generated card source adds an undefined reference to `op1f_level_4`. If the installed base does not export `op1f_level_4`, the loader skips your pack and logs the missing capability symbol. A level 4 base also exports the symbols for levels 1 through 3, so packs built for earlier levels run unchanged.

At level 4, the struct passed to your frame function grows to 40 bytes (indicated by its `bytes` field), adding `canvas` (below). The struct passed to your input function also grows to 40 bytes, adding `thread` (below). Always check `bytes` before reading fields introduced by a newer level.

## Pages that stack

Level 2's `op1f_page_open` replaces whatever is currently on screen. Level 4 adds `op1f_page_show`, which pushes your page **above** the current page.

| Helper | Behavior | Allowed context |
| --- | --- | --- |
| `op1f_page_show(card, document, flags)` | Shows your page above the current page in the current mode. `document` is a handle returned by `op1f_picture`, or `0` for the base's blank page. `flags` is `0` or `OP1F_PAGE_STAYS` ([level 7](level-7.md), "A page that stays with its mode"). Returns `1` if the base accepted the request | Frame function or input function |
| `op1f_page_close(card)` | Closes your page and reveals the page beneath it | Frame function or input function |

Stacking behavior:

- **The top page is visible**, and the frame struct's `page` field points to its card. Compare `page` against your card pointer to check whether your page is active. As in level 2, a page requested during one frame becomes visible on the next frame.
- **Closing the top page restores the page below it.** Up to four pages can sit beneath the active page. Pushing a fifth drops the bottom page and logs a message.
- **Switching modes closes the entire stack**, unless the top page was shown with `OP1F_PAGE_STAYS`.
- A page opened with `op1f_page_open` retains its original behavior. Calling `op1f_page_show` over it closes it.
- **The base's confirmation overlay can temporarily appear over your page** (for example, to confirm packs sent from a computer over USB MIDI). While it is active, `page` still points to your card, but no key or knob events reach any pack until it is dismissed. Starting with base 38, `canvas` is `0` from the frame the overlay is requested until it closes, ensuring pack drawing cannot obscure it.
- `op1f_page_show` returns `0` if `document` was not created by your card, if the card is inactive, or if `flags` contains an unknown flag. Acceptance does not guarantee visibility; always check the frame's `page` field.

`sketch` toggles its page with a single shortcut:

```cpp
if (e->what == (u32)OP1F_DOWN_SHIFT && e->key == (u32)KEY_METRONOME) {     // the way in, in any mode
    void* d = document;
    if (d == 0) return 0;                                                  // no page could be made: the keys stay the firmware's
    ++keys;
    if (e->mine) op1f_page_close(&op1f_card_sketch);
    else op1f_page_show(&op1f_card_sketch, blank ? 0 : d, 0);
    return 1;
}
```

## The blank page

Passing `0` as `document` to `op1f_page_show` displays the base's **blank page**: a full-screen black page shared by all packs. You cannot set SVG text on it. It is meant for packs that draw their entire UI directly onto the canvas and need no SVG asset at all. `dub` ([level 6](level-6.md)), `echo` ([level 5](level-5.md)), and the four examples in levels 8 and 9 all render their screens this way.

The base creates the blank page lazily on the first request. If creation fails, requests with `document == 0` are not shown and the base logs the failure once.

## The unit's own popups over your page

Several stock popups appear over whatever screen is active: octave changes, count-in, undo, the sequencer-off notice, the power-off countdown, and similar overlays. **Over a pack's page, these popups appear automatically with no extra work from your pack.** The base renders them after all pack frame functions have finished painting, in the firmware's standard order: the sequencer-off notice first (which dims the page underneath; see [level 5](level-5.md), "When the unit says SEQ OFF"), the remaining popups above it, and the power-off countdown on top of everything.

On your own page, stock popups always render above your drawing. What a frame function paints over a stock screen sits above everything on that screen, including popups—keep such overlays small. From base 73, a pack that restyles a stock screen paints from an [under function](base.md#base-73-paint-under-the-units-notices) instead, so the unit's notices stay on top of its paint.

## Painting

Each frame, the firmware renders the full screen first, and then the base invokes each pack's frame function. The frame struct's `canvas` pointer refers to that already-rendered framebuffer. Anything you draw onto `canvas` appears for that frame only (beneath stock popups on a pack page) and is overwritten on the next frame, **so you must redraw every frame**. Starting with base 38, `canvas` is `0` while the base's confirmation overlay is requested or visible; skip drawing when `canvas` is `0`.

The framebuffer is 480 pixels wide by 224 pixels tall, with `(0, 0)` at the top-left. Drawing is clipped to the screen bounds. Colors are 16-bit values constructed with `OP1F_COLOUR(r, g, b)` from 8-bit channels (`0` to `255`). Pull colors from the device's `content/display/palette.svg` to match the stock UI. The four knob colors are blue `OP1F_COLOUR(0x3c, 0x60, 0x87)`, ochre `OP1F_COLOUR(0x8a, 0x65, 0x3c)`, grey `OP1F_COLOUR(0xa2, 0xa4, 0xa6)`, and red `OP1F_COLOUR(0xe5, 0x28, 0x17)`.

| Helper | Behavior |
| --- | --- |
| `op1f_paint_box(canvas, x, y, w, h, colour)` | Draws a filled rectangle with top-left corner at `(x, y)` |
| `op1f_paint_line(canvas, x0, y0, x1, y1, width, colour)` | Draws a line between two endpoints (both included) using a square pen 1 to 16 pixels wide |
| `op1f_paint_block(canvas, x, y, w, h, pixels, stride, key)` | Blits a row-major pixel buffer. Pixels matching `key` are skipped (transparent); pass `-1` to disable transparency |
| `op1f_paint_mask(canvas, x, y, w, h, cover, stride, colour)` | Alpha-blends a single color onto the canvas using an 8-bit coverage mask (`0` = transparent, `255` = opaque), for anti-aliased shapes and glyphs |
| `op1f_paint_text(canvas, x, y, text, colour, scale)` | Renders text in the base's built-in 5x7 pixel font at `scale` 1 to 8. Always returns the text's pixel width (even if clipped), so it can also be used to measure text before positioning |

Only your frame function may call paint helpers, and only with the `canvas` pointer passed to that invocation. Calls from elsewhere or with a stale canvas draw nothing, increment a refusal counter, and cause the base to log the count under your pack's name. A `canvas` of `0` means no canvas is available for that frame; calls with `0` draw nothing and are not counted as refusals.

Painting runs on the display thread, so monitor your frame duration in the log. `sketch` redraws up to 256 lines, the bar under its title, and its crosshair every frame:

```cpp
static void paint(void* canvas, u32 on_blank) {
    for (u32 i = 0; i < state.count; ++i) {
        const Line* l = &state.lines[(state.first + i) & (LINES_MOST - 1)];
        op1f_paint_line(canvas, l->x0, l->y0, l->x1, l->y1, PEN, LIGHT_GREY);
    }
    if (!on_blank && document != 0) {
        int wide = op1f_text_width(document, TITLE);
        if (wide > 0) op1f_paint_box(canvas, TITLE_MIDDLE - (wide >> 1), BAR_Y, wide, BAR_TALL, OCHRE);
    }
    op1f_paint_mask(canvas, state.x - CROSS_HALF, state.y - CROSS_HALF, CROSS, CROSS, CROSS_COVER, CROSS, LIGHT_BLUE);
}
```

Its crosshair is an 11x11 anti-aliased coverage mask drawn in the Field palette's light blue.

## Text, placed and measured

Level 3's `op1f_text` always left-aligns text at its placeholder. Level 4 adds three helpers, all callable only from your frame function.

| Helper | Behavior |
| --- | --- |
| `op1f_text_set(document, part, text, width, align)` | Like `op1f_text`, with explicit alignment: `OP1F_LEFT` (starts at placeholder's left edge), `OP1F_CENTRE` (centered on placeholder), or `OP1F_RIGHT` (ends at placeholder's right edge) |
| `op1f_text_width(document, part)` | Returns the laid-out width of the part's text in pixels, `0` if empty, or `-1` if no text was created for that part |
| `op1f_text_node(document, part)` | Returns the text as a part handle so you can move it with `op1f_move` or hide it with `op1f_show` |

A part retains the alignment used on its first call. Calling `op1f_text_set` later with a different alignment updates the string without changing the alignment and logs a warning. If you need two alignments, define two placeholders in your SVG.

A level 4 base supports up to 512 active texts across all packs and 256 for any single pack.

`sketch` centers its title and measures its width so the ochre underline matches the text:

```cpp
u32 at = put(state.title, 0, TITLE_ROOM, "sketch ");
put_number(state.title, at, TITLE_ROOM, state.count);
op1f_text_set(d, TITLE, state.title, 0, OP1F_CENTRE);
```

## Deleting a file

| Helper | Behavior |
| --- | --- |
| `op1f_remove(card, folder, name)` | Deletes a file from one of your pack's folders. From base 79 `name` may be `<sub>/<file>`, a file in a sub folder ([base 79](base.md#base-79-the-tapes-on-the-unit-and-sub-folders)). Returns `0` on success |

`op1f_remove` returns `OP1F_NO_FILE` if the file does not exist, and `OP1F_NOT_NOW` if called outside your frame function or while disk mode is open. Like level 3's other file helpers, it is frame-function-only. If disk mode is active, wait until `disk` returns to `0` and retry. `sketch` follows this pattern when clearing the board:

```cpp
static void remove_saved() {
    int answer = op1f_remove(&op1f_card_sketch, FOLDER, SAVED);
    if (answer == OP1F_NOT_NOW) {
        ++state.waits;
        return;
    }
    state.to_remove = 0;
    ...
}
```

## Watching a key

At level 2, an input function either consumes an event (`1`) or passes it through (`0`). Level 4 adds a third return value, **`OP1F_SEEN`**. Returning `OP1F_SEEN` lets the event continue to other packs and the firmware just like `0`, while guaranteeing that your input function will also receive the matching key-up event before that key-up propagates further. For knob turns, `OP1F_SEEN` behaves identically to `0`.

This lets you display UI feedback while a key is held without interfering with its normal function—for example, a sequencer pack can monitor the octave keys while still letting the firmware shift the octave ([level 5](level-5.md)).

A level 3 base treats any nonzero return value as "consumed", so any pack returning `OP1F_SEEN` must require `op1f_level_4`. Declaring a level 4 card adds that dependency automatically.

## The thread an event came on

The level 4 input struct identifies the calling thread in its `thread` field:

| `thread` | Events | Allowed operations |
| --- | --- | --- |
| `OP1F_KEY_THREAD` | All knob turns, and all keys outside 13–53 (keys below the screen, mode keys, help and metronome keys, knob presses and clicks) | Same operations safe on the firmware's key thread |
| `0` | Keys 13–53 (the musical keyboard keys and shift, which is key 38) | **Audio-thread rules only**: no logging, no blocking, no firmware calls, return immediately. The firmware may dispatch these on the audio thread |

Violating audio-thread constraints causes audio dropouts or freezes. When in doubt, treat any input callback as audio-thread code: update counters or flags and handle everything else in your frame function.

## The lines the base writes

| Log prefix | Meaning |
| --- | --- |
| `page: '<pack>' covered by '<pack>' in mode <n>` | Another page was pushed over yours; yours will reappear when it closes |
| `page: '<pack>' dropped from under the pages of mode <n>` | More than four pages were stacked under the active page and yours was evicted from the bottom |
| `page: '<pack>' shown again in mode <n>` | Your page returned to the top of the stack |
| `page: the base's blank page made from blank.svg` | Logged once when the blank page is first allocated |
| `text: '<pack>' made a text of the part <part> of its picture` | A placeholder was converted into a dynamic text node |
| `text: '<pack>' asked the part <part> aligned <how>: it keeps <how>` | A subsequent call requested a different alignment; the original alignment was kept |
| `text: '<pack>' asked for the part <part>: <why>` | Text creation failed, with the reason (for example, `its 256 texts are taken`) |
| `input: '<pack>' watched <n> down, told <n> up since the start` | Summary of your `OP1F_SEEN` key-monitoring counts |
| `paint: '<pack>' painted <n> time(s) this period, <n> refused` | Logged only when paint calls were rejected (called outside the frame function or with an invalid canvas) |

## Limits, in one place

| Limit | Value |
| --- | --- |
| Card | 64 bytes; up to 16 asks of at most 4,096 bytes each |
| Stacked pages beneath the top page | 4 |
| Framebuffer (`canvas`) | 480 by 224 pixels, 16 bits per pixel |
| Line pen width | 1 to 16 pixels |
| Built-in font | 5 by 7 pixels, scale 1 to 8, up to 128 characters per call |
| Pixel or coverage block width | Up to 480 pixels |
| Active texts | 512 across all packs, 256 per pack |
