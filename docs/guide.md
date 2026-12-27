# User guide

How to install open-field on your OP-1 Field, add and remove packs, boot into stock firmware temporarily, and restore stock firmware permanently.

open-field has three components:

- **Loader**: a small piece of custom code patched once into your device's firmware image. On every boot, it loads `.pack` files from device storage.
- **Base (`base.pack`)**: the shared pack required by all feature packs.
- **Packs**: individual features packaged as `.pack` files.

The initial installation installs the patched firmware and `base.pack`. Feature packs are added afterward from the install page or copied manually in disk mode.

Read this entire guide before starting. Flashing firmware is risky—an interrupted or failed write can permanently brick your OP-1 Field, and installing custom firmware voids your warranty. open-field is unofficial and not affiliated with or supported by Teenage Engineering. Proceeding is your decision and at your own risk ([NOTICE.md](../NOTICE.md)).

## What you need

- An OP-1 Field running stock **OS 1.7.3** or **`1.7.3+1`**, with bootloader **1000.1.1** or **1000.2.0** ([below](#a-unit-that-shows-1731)). The installer verifies both and rejects unsupported versions. Step 5 verifies the SHA-256 hash of your extracted firmware image rather than trusting the version label.
- A data-capable USB cable and one of the following computers:
  - **Windows** with **Chrome or Edge**.
  - **macOS** with **Chrome**, `python3` (included with Apple Command Line Tools), and `libusb` (`brew install libusb`).
  - **Linux** with `python3`, `curl`, `libusb-1.0`, and a Chromium-based browser with File System Access API enabled (for example Brave with `brave://flags/#file-system-access-api` enabled).
- A **charged** OP-1 Field. Losing power during a firmware flash can leave the unit unable to boot.
- About 30 uninterrupted minutes.

**Do not update to OS 1.7.6 if you want open-field.** Teenage Engineering's OS 1.7.6 puts bootloader 1000.2.5 on your unit, and going back to 1.7.3 or `1.7.3+1` afterwards does not bring the old bootloader back. Bootloader 1000.2.5 has no developer menu entry the install uses, so a unit that has ever been on 1.7.6 cannot take open-field. Versions later than `1.7.3+1` are not supported: the builder requires the OS 1.7.3 image.

**To keep open-field, do not install official updates.** Running an official update overwrites the patched firmware with stock firmware, removing open-field and potentially moving you to an unsupported OS version, or to 1.7.6, after which your unit cannot take open-field again.

### A unit on OS 1.7.0

open-field targets OS 1.7.3 and `1.7.3+1`. If your unit is still on OS 1.7.0, first update it to OS 1.7.3 or `1.7.3+1` using Teenage Engineering's official update, then install open-field as usual. (If you previously ran open-field for 1.7.0, the official update removes the old loader.)

**`1.7.3+1` includes bootloader 1000.2.0**, which is more locked down than 1000.1.1 and prevents downgrading to older OS versions. Check which OS version the updater offers before updating: take 1.7.3 or `1.7.3+1`, never 1.7.6, whose bootloader keeps open-field off your unit for good ([above](#what-you-need)).

**Leftover 1.7.0 packs**: pack files are built for a specific OS version. The 1.7.3 loader skips any 1.7.0 packs and reports the count on the boot screen (e.g., `(4 left out)`). Nothing breaks, but those packs will not load. To update or clean them up:
- Reconnect to the install page and reinstall the packs from the packs section to replace them with 1.7.3 builds (`base.pack` is updated automatically during install), or
- Delete the old files from `packs/` in disk mode ([below](#taking-a-feature-away)).

### A unit that shows 1.7.3+1

Units running `1.7.3+1` install open-field the same way as units on 1.7.3. Copies of `1.7.3+1`'s `os.ldr` inspected by both the maintainer and the contributor who added 1000.2.0 support are byte-for-byte identical to `1.7.3`. Your file is still verified by SHA-256 in step 5.

The `1.7.3+1` label comes from the device's version record and persists through installation and restoration (showing, for example, `1.7.3+1 - open-field 0.33` when installed and `1.7.3+1` when restored).

`1.7.3+1` ships with bootloader **1000.2.0**. Step 1 detects it and plans the write for it.

If your unit is on OS 1.7.3, there is no need to update to `1.7.3+1`: open-field works the same on both, and bootloader 1000.2.0 does not let your unit go back to an older OS version.

## Two rules before anything else

1. **Back up your stock firmware image.** During step 4, the helper saves a copy of your firmware as `os-1.7.3-yours.ldr` in your working folder. Copy it somewhere safe off your computer—it is required to restore stock firmware.
2. **Only press the bootloader menu keys listed in this guide.** In the main bootloader menu, `3` opens the developer menu. Inside the developer menu, only ever use `2` and `4`. Key `1` immediately factory-resets the device (wiping all recordings and patches with no confirmation), and key `3` resets calibration.

## The install, once

Open the install page at [lap0573.github.io/open-field](https://lap0573.github.io/open-field/) in a supported browser ([What you need](#what-you-need)). (To serve it locally instead, see [builder/README.md](../builder/README.md).) The web page works alongside a small helper script that handles file I/O on the OP-1 Field's drive.

Power on your OP-1 Field normally, connect it via USB, and click **connect**. On a stock unit, the page displays an **install open-field** button that expands the installation steps:

1. **Check your unit.** Power off the OP-1 Field, then hold **COM** while powering it on to enter the bootloader menu. Connect USB if not already connected, and click **find my OP-1**. The page reads the bootloader version (accepting only 1000.1.1 and 1000.2.0) and plans the flash for that version. If you switch to a different OP-1 Field later, restart from step 1. If `3. dev menu` is not shown on the unit, click the page's button to enable it, then reboot with **COM** held (only needed once per device).
2. **Open the unit's drive.** On the OP-1 Field, press `3` (developer menu), then `2` (drive mode). On Windows, an `OP-1` drive appears. On macOS and Linux, no mounted drive is needed—the helper accesses the unit directly over USB.
3. **Pick a working folder.** Create an empty folder anywhere on your computer, click **choose the folder** on the page, select it, and grant the browser read/write access. The page writes a session marker (`page.json`) inside it and remembers the folder for subsequent visits.
4. **Run the helper.** Copy the platform-specific command shown on the page and run it:
   - **Windows**: paste into PowerShell.
   - **macOS**: paste into Terminal. Grant folder access if prompted. The helper may terminate macOS's camera services, `ptpcamerad` and `icdd`, so it can claim the USB device.
   - **Linux**: paste into a terminal.

   Because browsers don't expose full folder paths, the command passes the folder name and session ID; the helper searches your current directory, home folder, Desktop, Documents, and Downloads (and one level down) for a matching folder containing `page.json`. If it finds none or multiple matches, it prompts you for the path. Before anything else it checks that the folder holds the page's session ID, so the page and the helper never work in two different folders; if the ID is not there, it stops at once and does nothing. Then it copies your stock firmware (`upgrade/firmware/blackfin/bin/os.ldr`), moves device logs into the working folder (so logs don't skew disk layout counts), removes old pad files and pending files in `user/pkin`, snapshots the disk listing, and waits. Keep its terminal window open.
5. **Choose what to install.** Once the helper is waiting, the page verifies your stock `os.ldr` SHA-256, builds the patched image, verifies the built image's SHA-256, and computes flash placement. Because the bootloader's write offset depends on the exact disk layout (file/folder count and sizes), the page generates a pad file of the required size if needed (after a write that stopped, one that aims the write at another place: see [Write](#write)). Review the log at the bottom of the page if desired. Select **the latest version of the open-field custom firmware** (or **my backup of the original firmware** to restore stock), back up `os-1.7.3-yours.ldr` from your working folder (rule 1), and click **put the files on your OP-1**.
6. **Wait for the helper to finish.** The helper copies `os.ldr`, the optional pad file, and `base.pack` to the device, re-lists the disk to confirm it matches the plan row-for-row, and verifies every written file's SHA-256. When finished, the helper prints `READY TO WRITE` and the page displays **Ready to write**.

Nothing is uploaded anywhere—all patching runs locally in your browser. The page and the helper write nothing to the unit except `os.ldr`, the pad file, and `base.pack`, and take nothing off it except a copy of your firmware file, the log files (moved into the working folder), old pad files, and staged files in `user/pkin`.

If your unit's `upgrade` folder doesn't contain the stock OS 1.7.3 image (for instance, from a prior custom package), the page prompts you to provide your backed-up stock `os.ldr`.

For CLI-only image building, run `node builder/build-image.mjs <your os.ldr> <output file>`.

### `base.pack`, and no other pack

**`base.pack` is installed automatically.** Every feature pack depends on it. The installer verifies its bundled `base.pack` by SHA-256, copies it into `<working-dir>/packs/`, and has the helper install it alongside `os.ldr`. If `<working-dir>/packs/` already contains a different `base.pack`, the old copy is archived in `replaced/` so nothing is lost.

**Other packs are installed afterward** via the packs section or manually in disk mode ([Adding a feature](#adding-a-feature)). Extra `.pack` files left in `<working-dir>/packs/` are not copied during install.

Restoring stock firmware (step 5's second option) installs no packs.

**Packs execute native code with full access to your device's files—only install packs from people you trust.** Holding **help** while powering on boots without loading any packs ([The safe start](#the-safe-start)).

### Write

1. Reboot into the bootloader: power off the OP-1 Field, then power it on while holding **COM**. **Do not boot normally between `READY TO WRITE` and flashing.** Booting normally writes files to disk and invalidates the placement plan—if that happens, restart from step 1.
2. Press `3` (developer menu), then `4` (`write os to boot partition`). **Never press `1`** (factory reset).
3. The screen displays `looking for /os.ldr` and then **pauses for up to 30 seconds. Do not touch or power off the device while it is writing.**
4. Once `firmware written ok!` appears, power off the device. Note that the bootloader prints this message unconditionally—it does not confirm success by itself.
5. Power the device back on without holding any keys.

**Check the boot screen** to verify the result (units on `1.7.3+1` display `1.7.3+1` instead of `1.7.3`):

| Boot screen text | Meaning |
| --- | --- |
| `1.7.3 - open-field 0.33` | Loader, `base.pack`, and installed packs are active. The number is the release of your `base.pack`, so a newer one shows its own. |
| `1.7.3 stock (no pack)` | Loader is active, but no packs are installed; device behaves like stock. |
| `1.7.3 stock (4 need base)` | Loader is active, but `base.pack` is missing. Copy `builder/base.pack` into `packs/` (on macOS, rerun the install). |
| `1.7.3` or `1.7.3+1` (nothing after) | Loader is not installed. Expected after restoring stock firmware; on a fresh install, this means the write did not take effect. |

If small text showing a source filename and line number (`rsi.c` and a line number) appears instead of step 3, the write aborted before modifying the active firmware. Your previous firmware is untouched, though the abort erases the device's backup firmware slot (another reason to keep your stock backup from rule 1). Press **the write stopped** in step 7 of the install page, power off, and restart from step 1 in the same browser. A plan that stopped is likely to stop again, so after a stop the page aims the write at another of four places, one place further for each stop you report there; a later install of the same OP-1 in that browser starts at the place that last worked. If it stops at all four, stop trying and [open an issue](https://github.com/LaP0573/open-field/issues/new/choose) with `plan.json`, the `helper-….log` files and the two listings from your working folder.

You can leave the pad file on disk after flashing; future installs remove it automatically before calculating placement. Never add or delete files between `READY TO WRITE` and flashing.

## Adding a feature

Once open-field and `base.pack` are installed, adding a feature means adding its `.pack` file.

**Packs execute native code with full storage access—only install packs from trusted authors.** Hold **help** on boot if you ever need to bypass packs ([The safe start](#the-safe-start)).

The easiest way to install packs (and the standard way on macOS, where Finder does not mount the OP-1 drive) is through the install page: boot normally, connect USB, click **connect**, click **add** on desired packs (or **+** to select a local `.pack` file), and send the changes. The OP-1 Field prompts on screen: press **T1** to confirm or **T2** to cancel.

To copy packs manually on Windows or Linux:

1. Download the `.pack` file from the pack's author or repository (feature packs are not stored in this repository).
2. Enter disk mode on the OP-1 Field (just as you would for transferring samples). Open the `packs/` folder.
3. Copy the `.pack` file into `packs/`.
4. Exit disk mode and reboot the device.

The boot screen still shows `1.7.3 - open-field` and the release number (it does not list individual packs). Each pack appears in the UI where its documentation describes.

You can also copy packs in bootloader drive mode (**COM** + power, `3`, `2`); the corresponding path there is `user/pk/`.

Pack filenames can be anything ending in `.pack`. If a pack fails to load, the boot screen appends `(1 left out)` and loads all remaining valid packs.

**Updating `base.pack`**: copy the new `base.pack` over the existing one—no firmware re-flash is required. The release number after `open-field` on the boot screen reflects the active `base.pack`.

## Room for packs

The loader determines pack count and memory limits:

- **N2 (default)**: up to **128 pack files** and **16 MB** total pack memory. Loading 128 files adds roughly 1.3 seconds to boot time. Requires base 40 or later (the install page always puts on the latest base).
- **N1 (previous)**: up to **32 pack files** and **2 MB** total pack memory. Still available for rollback via `?loader=1.7.3-v1`.

All `.pack` files work unmodified on both loaders.

**Checking memory usage**: when connected to the install page, the packs section shows a usage bar of current loader memory placement (each pack in its own colour, the same in both bars and in the list below them; the base is grey) and total used/free space. When changes are queued, a second bar previews the result: a pack being added is hatched in white, and a pack being removed is hatched in red in the first bar. If the selection won't fit, its line turns red: your OP-1 would refuse that change, so untick a pack or two before you send. Below the bars come each pack's memory, largest first, and the pack file, engine, drum engine and effect counts against device limits (the base supports up to 128 custom engines, 128 drum engines and 128 custom effects across all packs).

Pack memory usage reflects loaded code, data, and zero-initialized RAM—not raw file size or embedded SVG artwork instructions. The page identifies installed packs by SHA-256 against the catalog, `base.pack`, and locally selected files; unrecognized files show `room not known` and totals display `at least`.

**Upgrading from open-field pre-0.24**: re-run the firmware install from the install page to upgrade from N1 to N2 (the page shows an "install again" button when connected). This carries the same flashing risk as the initial install; existing packs remain on disk and the updated `base.pack` is installed automatically.

**If pack updates are rejected with >32 files installed**: you are running a base older than base 40 (which enforces N1's 32-file cap). Enter disk mode, delete packs down to 32 or manually replace `base.pack` with the latest version, and reboot.

**Downgrading from N2 to N1**: open the install page with `?loader=1.7.3-v1`. Before flashing N1, reduce `packs/` to at most 32 files and 2 MB total (including `base.pack`), because N1 loads the first 32 directory entries in filesystem order rather than alphabetically and could otherwise miss `base.pack`.

## Taking a feature away

Delete its `.pack` file from `packs/` in disk mode and reboot (on macOS, remove it via the install page's packs section). Keep `base.pack` as long as any other pack is installed. If `packs/` is empty, the device boots into stock behavior and displays `1.7.3 stock (no pack)` (or `1.7.3+1 stock (no pack)`).

## A pack's folders

Packs can create data folders that appear alongside `packs/` in disk mode (for example, the `list` example creates `list/`). On disk, these live under `user/pf/`. Removing a pack leaves its data folder intact; delete it via bootloader drive mode if you no longer want it.

## A pack's settings

Since open-field 0.14, packs can register custom settings inside the device's system settings menu (**Shift + COM**, then **T1**):

- **KEYBOARD**, **SYSTEM**, and **MIDI**: pack settings appear below stock entries. Select with the **ochre** encoder and adjust with the **red** encoder. Space is limited; overflow settings move to **PACKS**.
- **PACKS**: a dedicated section below the six stock categories listing packs that provide settings or a custom settings page. Select a pack and press the **ochre** encoder to open it; press **T1** to return to the pack list, and **T1** again to exit settings.

The base stores pack settings in `user/pf/.options` (never modifying stock settings files) and restores them on boot. **A change made in the last second or two before you power off is lost**, so wait a moment before turning off the device. Deleting a pack preserves its saved settings if you reinstall it later.

## Your packs on the unit

From open-field 0.56 on, the unit lists its own packs. Hold **shift** and press **COM**, press **T1** for the settings, turn the **blue** knob to **PACKS** and press the **ochre** knob on **ALL PACKS**.

- Turn the **blue** knob to go through the list. Beside each pack: what it is, its version, who made it, how big it is.
- Turn the **ochre** knob to jump by first letter.
- Press the **blue** knob to read the pack's manual.
- **T1** goes back to the settings. Synth, drum, tape, mixer and the other screen keys leave as they do anywhere.

The descriptions and the manuals come from the install page. It sends them with every pack it installs or updates. The packs that were on your unit before show up on the page as updates shortly after you connect: press **update all ↑**. If more show up after that, update again. A pack you copied over by hand gets its description and manual the same way, as long as the install page lists it. A pack the install page doesn't list shows its name, version and size only.

### Reading a manual

The first screen names the pack and says how many chapters its manual has. From there:

- **T2** and **T3** go a page down and up, **T1** and **T4** to the chapter before and after.
- The **blue** or the **red** knob moves a line at a time.
- Press the **ochre** knob to go back to the list.

A manual is the one its maker wrote for the install page, laid out again for this screen. Not every pack has one.

To have the manuals on paper instead, connect your OP-1 to the install page and press **print the manuals** in the packs section. It puts the manuals of the packs on your unit into one document, which your browser prints or saves as a PDF. Tick **text only** to save ink.

### The manual you were reading, from any screen

Tap **shift** twice, quickly. The manual you last read comes up where you left it, over whatever you were doing. Tap **shift** twice again and you're back on the very screen you left, as you left it. Before you've read any manual, the list comes up instead.

Pin the manuals you keep going back to: press the **grey** knob on a manual, or on its pack in the list. While you read, turn the **grey** knob to go from one pinned manual to the next.

If two taps of **shift** get in your way, **MANUAL KEY** in the settings' **PACKS** list changes the shortcut to **help** + **COM** (hold **help**, press **COM**), or switches it off.

### Removing packs

In the list, press the **red** knob on each pack you want gone: its name turns red. Press it again to keep the pack. Then press **T4**. The unit asks the same question a change from the install page brings up: **T1** removes the packs and restarts, **T2** leaves everything as it was.

Only the pack itself goes. What it kept on the unit (its sounds, its settings, a sample bank) stays, so putting the pack back later brings all of it back. open-field's own base isn't in the list: update or remove it from the install page.

## The safe start

Hold the **help** key while powering on until the boot screen appears. The loader skips all packs for that boot and displays `1.7.3 stock (help key)` (or `1.7.3+1 stock (help key)`).

Use this if a buggy pack prevents normal startup. Disk mode still exposes `packs/` so you can remove or replace the offending pack, then reboot normally. Note: on macOS, Finder does not mount the OP-1 drive and the web page's pack manager cannot connect during safe boot, so removing a pack in safe boot requires an MTP client (e.g., OpenMTP) or a Windows/Linux computer.

## The way back to the original firmware

Three options, from temporary to complete:

1. **Single boot**: use [The safe start](#the-safe-start) (hold **help** on power-on).
2. **Indefinite stock behavior without flashing**: delete all files in `packs/`. Only the inert loader remains in firmware, scanning an empty folder and exposing `packs/`. (On macOS, this requires an MTP client or another computer because the web page does not remove `base.pack`.)
3. **Complete removal**: flash your backed-up stock `os.ldr` (rule 1). On the install page, click **connect**, then **reinstall or go back to the original firmware**, and choose **my backup of the original firmware** in step 5. No patching occurs and no packs are copied; the helper places your stock `os.ldr` on the unit and you flash it using the same bootloader keys. Afterward, the boot screen shows plain `1.7.3` (or `1.7.3+1`).

An official Teenage Engineering update also restores stock firmware: it overwrites the patched firmware, loader included, with the version that update contains (possibly a later OS version, which open-field does not support yet; never take 1.7.6 if you may want open-field back, since its bootloader keeps open-field off your unit for good). Any `.pack` files left on disk become inert.

Option 3 carries the same flashing risk as initial installation and has not been tested on a non-booting unit.

## Troubleshooting

- **`find my OP-1` sees the device but gets no response.** Another browser tab or application holds the OP-1 MIDI port (browsers share MIDI connections across tabs; the install page releases its own ports before scanning). Close other tabs/apps or restart the browser, keep the device in the bootloader menu, and click **find my OP-1** again.
- **The page rejects your unit or firmware file.** Your OS version, bootloader version, or `os.ldr` hash is unsupported. Do not try to bypass this check.
- **Flashing aborts with small text (`rsi.c`...).** See [Write](#write). The active firmware is untouched, though the spare firmware slot is cleared.
- **The device does not boot after flashing.** Hold **COM** while powering on—the bootloader is separate from the OS and should still open. From there, restore your backed-up stock `os.ldr` using option 3 above. (This recovery path has not been tested on a non-booting unit.)
- **macOS/Linux helper cannot open the USB device.** Another program has claimed it. On macOS, quit Image Capture, Photos, OpenMTP, and Android File Transfer. On Linux, unmount the OP-1 in your file manager; if permissions fail, add the udev rule printed by the helper. Then re-run the helper command.

  If a Mac still refuses it (the helper already ends `ptpcamerad` and `icdd` and retries for about ten seconds), keep those two services down while the helper runs, all in the same Terminal window. First start this loop, which ends them five times a second:

  ```
  ( while true; do killall -9 ptpcamerad icdd 2>/dev/null; sleep 0.2; done ) &
  ```

  Then re-run the helper command. When the helper has finished, run `kill %1` to stop the loop.
- **Linux with KDE Plasma: the helper still cannot open the USB device.** Plasma's media service grabs the OP-1 as soon as it appears, so the helper cannot have it. The fix an owner reported: a udev rule that keeps the desktop's MTP services off the OP-1, then stopping `kiod6` (`kiod5` on Plasma 5). This command writes the rule to `/etc/udev/rules.d/71-op1-no-desktop-mtp.rules`:

  ```
  echo 'ACTION=="add|change", SUBSYSTEM=="usb", ATTR{idVendor}=="2367", ATTR{idProduct}=="0102", ENV{ID_MTP_DEVICE}="", ENV{ID_MEDIA_PLAYER}=""' | sudo tee /etc/udev/rules.d/71-op1-no-desktop-mtp.rules
  ```

  Then run `sudo udevadm control --reload` and `kquitapp6 kiod6 || pkill kiod6` (on Plasma 5: `kquitapp5 kiod5 || pkill kiod5`), unplug the cable and plug it in again, and re-run the helper command.
- **Linux: the install page fails or stalls on large packs, and small ones go through.** On Linux the browser's MIDI passes through the kernel's `snd-seq-midi` module, whose output buffer holds 4,096 bytes by default. The page's data messages are larger, and the kernel drops what doesn't fit: the page then sees pieces with no answer, short pieces, or files the unit removes at its check. To confirm, look for `ALSA: seq_midi: MIDI output buffer overrun` in the kernel log:

  ```
  journalctl -k | grep seq_midi
  ```

  To raise the buffer until the next restart, then unplug the OP-1 and plug it in again:

  ```
  echo 65536 | sudo tee /sys/module/snd_seq_midi/parameters/output_buffer_size
  ```

  To keep it across restarts:

  ```
  echo "options snd-seq-midi output_buffer_size=65536" | sudo tee /etc/modprobe.d/snd-seq-midi.conf
  ```
- **The helper stops with an error.** Errors print in red and halt all writes. Re-run the command from step 4 (each new step 1 generates a new command) to restart cleanly.
- **A pack misbehaves.** Boot with **help** held, delete the pack, and reboot.
- **A pack is still there after you deleted its folders.** A pack is its `.pack` file in `packs/` (`user/pk/` in bootloader drive mode). Deleting the folders it made does not remove it: delete the file, or take it off on the install page, then reboot.
- **Boot screen shows `stock (4 need base)`.** `base.pack` is missing from `packs/`. Copy `builder/base.pack` into `packs/` (or re-run the install on macOS) and reboot.
- **Boot screen shows `(1 left out)`.** One or more packs failed to load (e.g., corrupted copy or incompatible base version); all other packs still run. Check the device log for details ([docs/methods.md](methods.md#11-the-log)). Since open-field 0.16, disk mode exposes logs in `logs/`, or click **save logs** on the connected install page to download the last three boot logs as a `.zip` (works on macOS too). When reporting bugs, quote only the relevant lines—never attach full log files.
