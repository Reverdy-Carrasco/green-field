# Third-Party Credits

## Reused code

open-field reuses MIT-licensed code from three projects, and, for a test on the computer, Doug Lea's public-domain allocator as Emscripten ships it, with Emscripten's changes in it. Each project's license file is included alongside the code. The letters the base draws a pack's manual with are made from the DejaVu fonts; their license, as the font files carry it, is [below](#the-dejavu-fonts-license).

| Project | Reused components | Location in this repo | License |
| --- | --- | --- | --- |
| **Ferret**, by Bag of Waffles (https://github.com/bagofwaffles/ferret) | USB MIDI bootloader protocol for toggling the developer menu (via open-xy's adaptation) | `builder/ferret.mjs` | `builder/ferret.LICENSE` |
| **open-xy**, by the Open-XY contributors (https://github.com/etcetc000/open-xy) | `.ldr` firmware image parser/writer ported to JavaScript, plus Blackfin compiler flags | `builder/ldr.mjs`, parts of `builder/patch.mjs`, compiler flags in `tools/module_build.py` | `builder/open-xy.LICENSE` |
| **open-xy**, by the Open-XY contributors (https://github.com/etcetc000/open-xy) | USB MTP transport over libusb for the macOS/Linux helper (ported from `tooling/usbmtp.py` at commit `f10f6bd`) and its mock device test harness (from `tests/test_usbmtp.py` at the same commit) | `builder/open-field-helper.py` ("The unit over USB" section), `tools/tests/test_linux_helper_usb.py` | `builder/open-xy.LICENSE` |
| **regguard**, by atticusmas (https://github.com/atticusmas/open-field-regguard) | Base 86's room in the unit's list of what can be saved, made early in a start: how the stop was found and replayed ([issue 115](https://github.com/LaP0573/open-field/issues/115)), the remedy of having the list grow early while the background worker rests, and the look at that worker | `module/build_b86_save_list.cpp` | `builder/regguard.LICENSE` |
| **dlmalloc 2.8.6**, by Doug Lea (https://gee.cs.oswego.edu/dl/html/malloc.html), as Emscripten ships it (`system/lib/dlmalloc.c`, https://github.com/emscripten-core/emscripten) | The memory allocator the OS heap test runs the base's heap unit against: the firmware's OS heap is a dlmalloc 2.8.6 space | `tools/tests/host/dlmalloc-2.8.6.c` (built only for `tools/tests/test_heap.py`, never into a pack) | Doug Lea's code: public domain (CC0), as its header says. Emscripten's changes in it (most under `__EMSCRIPTEN__`, which the test's build leaves out; a few, such as the three empty `#define` lines at its head and the reworked `USE_LOCKS` block, built with it): Emscripten's MIT license (offered with the University of Illinois/NCSA license), `tools/tests/host/emscripten.LICENSE` |
| **DejaVu fonts**, by the DejaVu fonts team (http://dejavu.sourceforge.net), from Bitstream Vera and Arev | The letters of a pack's manual on the unit's screen: glyphs of DejaVu Sans Condensed and DejaVu Sans Condensed Bold (Version 2.37) drawn at 14.5 px and 12 px and boxed down to 4-bit coverage, and their advances. No font file is kept here; `tools/unit_letters.py` makes the two files from font files you name | `module/build_b85_letters.h`, `builder/unit-letters.json` | Bitstream Vera Fonts license and Arev Fonts license; DejaVu's changes are in the public domain. The text the font files carry in their name table is [below](#the-dejavu-fonts-license) |

The build tools also depend on—without vendoring—`tooling/formats.py` and the Blackfin compiler toolchain provided by open-xy. See [docs/build.md](docs/build.md) for setup instructions.

Modifications made in `builder/ferret.mjs`: uses the OP-1 Field message header, validates device responses, and computes a lookup table at runtime rather than hardcoding it.

## Prior art and design inspiration

No code was copied for the following, but open-field adopted these core techniques from them:

- **open-xy**: local browser-side patching of user-extracted firmware (avoiding firmware redistribution), separating patch site profiles from source code, and key-free installation via the bootloader menu.
- **Ferret**: enabling the bootloader's developer menu over USB MIDI.

If your work contributed to this project and isn't credited here, please open an issue so we can add it.

## The DejaVu fonts' license

The glyphs in `module/build_b85_letters.h` and the advances in `builder/unit-letters.json` are made from DejaVu Sans Condensed and DejaVu Sans Condensed Bold, Version 2.37. Their copyright notice and license, as the two font files carry them in their name table (entries 0 and 13; entry 14 points to http://dejavu.sourceforge.net/wiki/index.php/License). The license's two closing sentences that name a contact address are left out here, as this tree holds no addresses; the whole text is at that page:

```text
Copyright (c) 2003 by Bitstream, Inc. All Rights Reserved.
Copyright (c) 2006 by Tavmjong Bah. All Rights Reserved.
DejaVu changes are in public domain
```

```text
Fonts are (c) Bitstream (see below). DejaVu changes are in public domain. Glyphs imported from Arev fonts are (c) Tavmjung Bah (see below)

Bitstream Vera Fonts Copyright
------------------------------

Copyright (c) 2003 by Bitstream, Inc. All Rights Reserved. Bitstream Vera is
a trademark of Bitstream, Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of the fonts accompanying this license ("Fonts") and associated
documentation files (the "Font Software"), to reproduce and distribute the
Font Software, including without limitation the rights to use, copy, merge,
publish, distribute, and/or sell copies of the Font Software, and to permit
persons to whom the Font Software is furnished to do so, subject to the
following conditions:

The above copyright and trademark notices and this permission notice shall
be included in all copies of one or more of the Font Software typefaces.

The Font Software may be modified, altered, or added to, and in particular
the designs of glyphs or characters in the Fonts may be modified and
additional glyphs or characters may be added to the Fonts, only if the fonts
are renamed to names not containing either the words "Bitstream" or the word
"Vera".

This License becomes null and void to the extent applicable to Fonts or Font
Software that has been modified and is distributed under the "Bitstream
Vera" names.

The Font Software may be sold as part of a larger software package but no
copy of one or more of the Font Software typefaces may be sold by itself.

THE FONT SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO ANY WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF COPYRIGHT, PATENT,
TRADEMARK, OR OTHER RIGHT. IN NO EVENT SHALL BITSTREAM OR THE GNOME
FOUNDATION BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, INCLUDING
ANY GENERAL, SPECIAL, INDIRECT, INCIDENTAL, OR CONSEQUENTIAL DAMAGES,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF
THE USE OR INABILITY TO USE THE FONT SOFTWARE OR FROM OTHER DEALINGS IN THE
FONT SOFTWARE.

Except as contained in this notice, the names of Gnome, the Gnome
Foundation, and Bitstream Inc., shall not be used in advertising or
otherwise to promote the sale, use or other dealings in this Font Software
without prior written authorization from the Gnome Foundation or Bitstream
Inc., respectively.

Arev Fonts Copyright
------------------------------

Copyright (c) 2006 by Tavmjong Bah. All Rights Reserved.

Permission is hereby granted, free of charge, to any person obtaining
a copy of the fonts accompanying this license ("Fonts") and
associated documentation files (the "Font Software"), to reproduce
and distribute the modifications to the Bitstream Vera Font Software,
including without limitation the rights to use, copy, merge, publish,
distribute, and/or sell copies of the Font Software, and to permit
persons to whom the Font Software is furnished to do so, subject to
the following conditions:

The above copyright and trademark notices and this permission notice
shall be included in all copies of one or more of the Font Software
typefaces.

The Font Software may be modified, altered, or added to, and in
particular the designs of glyphs or characters in the Fonts may be
modified and additional glyphs or characters may be added to the
Fonts, only if the fonts are renamed to names not containing either
the words "Tavmjong Bah" or the word "Arev".

This License becomes null and void to the extent applicable to Fonts
or Font Software that has been modified and is distributed under the 
"Tavmjong Bah Arev" names.

The Font Software may be sold as part of a larger software package but
no copy of one or more of the Font Software typefaces may be sold by
itself.

THE FONT SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO ANY WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT
OF COPYRIGHT, PATENT, TRADEMARK, OR OTHER RIGHT. IN NO EVENT SHALL
TAVMJONG BAH BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
INCLUDING ANY GENERAL, SPECIAL, INDIRECT, INCIDENTAL, OR CONSEQUENTIAL
DAMAGES, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF THE USE OR INABILITY TO USE THE FONT SOFTWARE OR FROM
OTHER DEALINGS IN THE FONT SOFTWARE.

Except as contained in this notice, the name of Tavmjong Bah shall not
be used in advertising or otherwise to promote the sale, use or other
dealings in this Font Software without prior written authorization
from Tavmjong Bah.
```
