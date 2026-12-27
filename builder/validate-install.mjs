// Checks install.mjs, the install page's plan, with no unit and no firmware file:
//
//   node builder/validate-install.mjs
//
// And plays the page's part on a folder the Windows helper works in, so that the helper can be run whole without a
// unit and without a browser (open-field-helper.ps1 -Source <a folder standing for the unit's disk> -Folder <folder>):
//
//   node builder/validate-install.mjs --play <folder> --stock <your own os.ldr> --bootloader <version>
//
// --play waits for the helper to list the disk, builds the new firmware file with the same code as the page
// (patch.mjs, the manifest loader.json and the loader's file beside this file), makes and writes the plan with the same
// code as the page (install.mjs's prepare, with the page's own base.pack beside this file, held to base-pack.json),
// waits for the helper to finish, and holds its last listing against the plan with the placement model. Exit 0: the
// helper said ready and the page's check agrees. With --way-back it plays the page's second choice: the owner's own
// original file written back, nothing built and no pack file copied.
// --bootloader is required (1000.1.1 or 1000.2.0): it stands for what the page reads from the unit. The other helper
// is played the same way: open-field-helper.py --source <that folder> --folder <folder>.
import { readFileSync, writeFileSync, readdirSync, renameSync, existsSync, mkdirSync } from "node:fs";
import { createHash } from "node:crypto";
import { crc32 } from "node:zlib";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";
import {
  NAMES, PACK_FOLDER, makePlan, checkAfter, compareListings, normalRows, padBytes, padName, packOrder, packNameProblem,
  prepare, readHelper, packNames, checkFolder, sha256,
} from "./install.mjs";
import { paperPacks, paperPart, withoutPictures, paperWords, inTurns, atMost, isLong, paperDay } from "./paper.mjs";
import { readRows } from "./packs-live.mjs";
import { analyzeListing, fileTnodes, placement, recommendPad, mountEndFor, plainBuffer, bootloaderVersion, SEEN_RESTS, PLACES, nextPlace } from "./placement.mjs";
import { RAW, NOTICE, readListing, listingNote, LISTING_READING, LISTING_MISSING, rawLink, fileName, withNeeds, neededBy, download, knownVersions, packFacts, checkFollowed, resolveFollowed, pictureOf, pictureLink, downloadPicture, checkPickedFile,
  CHANGES_MOST, CHANGE_ITEMS_MOST, CHANGE_ITEM_LONGEST, CHANGES_LARGEST, readChanges, changesOf, changesPath, changesLink, downloadChanges, changesSince, changeDate,
  readManual, MANUAL_LARGEST, MANUAL_CARDS_MOST, MANUAL_BLOCKS_MOST, MANUAL_PICTURES_MOST, MANUAL_PICTURE_LARGEST, MANUAL_PICTURE_SIDE_MOST,
  MANUAL_TABLE_COLUMNS_MOST, MANUAL_TABLE_ROWS_MOST, manualPath, manualLink, downloadManual, manualPictureLink, downloadManualPicture, fetchInTime, MANUAL_LATE,
  unitManualPath, unitManualLink, downloadUnitManual,
  listedDate, listedWords, searchWords, matchesSearch, readSeen, seenNow, marksSince,
  LIKES, LIKES_NOTE, likesAddress, readCounts, likeWords, readLiked, readLikeAnswer, likeAfter, likeCounts, sendLike, likeKey,
  downloadFile, isStage, isBeta, entryForSha, BETA_QUIET_DAYS, betaDay, betaTab, buildDayWords, betaFrom, betaCountWords, betaMatches, betaMatchWords, betaHash, betaFromHash,
  reportLink, BUNDLE_NAME_MOST, BUNDLE_PACKS_MOST, bundleHash, bundleFromHash, MAKE_HASH, tryHash, tryFromHash, bundleName, nameKept, ORDERS, inOrder, shareWords, suggestLink } from "./catalog.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const IMAGE_BYTES = 2104908;      // the size of image N1's firmware file for OS 1.7.3, the page's own until 2026-11-26 (v1's output; v2's, image N2, is 2103304; image M4's for 1.7.0 was 2096140, image L5's 2217628 until 2026-11-18)
const STOCK_BYTES = 2079016;      // the size of the original OS 1.7.3 file (OS 1.7.0's was 2070248)

// A folder of this computer, as install.mjs wants one.
export function nodeFolder(root) {
  const at = (name) => join(root, ...name.split("/"));
  const missing = (e) => e && e.code === "ENOENT";
  return {
    async readBytes(name) { try { return new Uint8Array(readFileSync(at(name))); } catch (e) { if (missing(e)) return null; throw e; } },
    async readText(name) { try { return readFileSync(at(name), "utf8"); } catch (e) { if (missing(e)) return null; throw e; } },
    async list(sub) {
      try { return readdirSync(at(sub), { withFileTypes: true }).map((d) => ({ name: d.name, kind: d.isDirectory() ? "folder" : "file" })); }
      catch (e) { if (missing(e)) return []; throw e; }
    },
    // written beside and renamed, as the browser's folder access does: a reader never sees half a file
    async writeBytes(name, bytes) { mkdirSync(dirname(at(name)), { recursive: true }); writeFileSync(at(name) + ".part", bytes); renameSync(at(name) + ".part", at(name)); },
    async writeText(name, text) { mkdirSync(dirname(at(name)), { recursive: true }); writeFileSync(at(name) + ".part", text, "utf8"); renameSync(at(name) + ".part", at(name)); },
  };
}

// A folder held in memory, which also records the order of the writes.
function memoryFolder(files = {}) {
  const store = new Map(Object.entries(files).map(([k, v]) => [k, typeof v === "string" ? new TextEncoder().encode(v) : v]));
  const writes = [];
  return {
    store, writes,
    async readBytes(name) { return store.has(name) ? store.get(name) : null; },
    async readText(name) { return store.has(name) ? new TextDecoder().decode(store.get(name)) : null; },
    async list(sub) {
      const out = new Map();
      for (const key of store.keys()) {
        if (!key.startsWith(sub + "/")) continue;
        const rest = key.slice(sub.length + 1);
        const name = rest.split("/")[0];
        out.set(name, rest.includes("/") ? "folder" : "file");
      }
      return [...out].map(([name, kind]) => ({ name, kind }));
    },
    async writeBytes(name, bytes) { store.set(name, bytes); writes.push(name); },
    async writeText(name, text) { store.set(name, new TextEncoder().encode(text)); writes.push(name); },
  };
}

// The bootloader the checks made before 1000.2.0 was known are for.
const BL = Object.freeze({ bootloader: "1000.1.1" });

let checks = 0, fails = 0;
function check(what, ok, detail = "") {
  checks++;
  if (!ok) { fails++; console.error("  FAIL " + what + (detail ? ": " + detail : "")); }
}
function throws(what, fn, pattern) {
  try { fn(); check(what, false, "no error"); }
  catch (e) { check(what, pattern.test(e.message), e.message); }
}

// A volume like a unit's: the top-level files and folders, the factory's content (some 430 files and 115 MB, as a
// unit that was just reset shows: below about 30 batches the two starts the model knows disagree; open-field issue
// 246's unit, on OS 1.7.3 with empty tapes, had 29 batches of index nodes), then `files` more small files and a tape.
function volume({ files = 40, tapeBytes = 30_000_000, osLdr = null, pk = false, extra = [] } = {}) {
  const rows = [
    { path: "content", dir: true }, { path: "firmware.version", size: 8, dir: false }, { path: "logs", dir: true },
    { path: "lost+found", size: 4080, dir: false }, { path: "tape01", dir: true }, { path: "upgrade", dir: true },
    { path: "upgrade/firmware", dir: true }, { path: "upgrade/firmware/blackfin", dir: true }, { path: "upgrade/firmware/blackfin/bin", dir: true },
    { path: "upgrade/firmware/blackfin/bin/os.ldr", size: STOCK_BYTES, dir: false }, { path: "user", dir: true },
  ];
  for (let i = 0; i < 430; i++) rows.push({ path: "content/factory" + i + ".aif", size: 200_000 + i * 263, dir: false });
  for (let i = 0; i < files; i++) rows.push({ path: "content/f" + i + ".aif", size: 100_000 + i * 7919, dir: false });
  for (let t = 1; t <= 4; t++) rows.push({ path: "tape01/track_" + t + ".raw", size: tapeBytes + t, dir: false });
  if (osLdr !== null) rows.push({ path: "os.ldr", size: osLdr, dir: false });
  if (pk) rows.push({ path: "user/pk", dir: true });
  return rows.concat(extra);
}

// A tiny repeatable random source, so a failing case can be found again.
function random(seed) { let s = seed >>> 0; return () => { s = (Math.imul(s, 1664525) + 1013904223) >>> 0; return s / 4294967296; }; }

// A pack file of format 3 as tools/pack_build.py writes one, made here for the checks of a followed entry: a header of
// 96 bytes, a body of 256 (one entry in its table, a card of level 3 at 64, its list of one folder at 128), the lists
// (works: [name, needed], wants: [name, needed], offers: [name]) and nothing behind. `spoil` changes the bytes after.
const LINK = 0x8d2f36cc;
function packFile({ name = "veff", version = 2, osId = 0x1aeb34d1, works = [["helper", true]], wants = [["op1f_level_3", true]], offers = [],
  folder = ["notes", "notes"], lists = null, cardPlace = 64, spoil = null } = {}) {
  const text = (s, n) => { const b = new Uint8Array(n); b.set(new TextEncoder().encode(s).subarray(0, n)); return b; };
  const body = new Uint8Array(256), bv = new DataView(body.buffer);
  [0x44524143, 56, 3, version].forEach((w, n) => bv.setUint32(64 + 4 * n, w, true));
  body.set(text(name, 16), 80);
  bv.setUint32(112, LINK + 128, true); bv.setUint32(116, 1, true);                  // the card's folders: their address as linked, their count
  body.set(text(folder[0], 16), 128); body.set(text(folder[1], 16), 144); bv.setUint32(160, 1, true);
  if (!lists) {
    const strings = [], at = (s) => { const before = strings.reduce((n, x) => n + x.length + 1, 0); strings.push(s); return before; };
    const words = [works.length, offers.length, wants.length, 0, 0, 0];
    const rows = [...works.flatMap(([w, needed]) => [at(w), 1, needed ? 1 : 0]), ...offers.flatMap((o) => [at(o), 0]), ...wants.flatMap(([w, needed]) => [at(w), needed ? 1 : 0])];
    let bytes = new TextEncoder().encode(strings.map((s) => s + "\0").join(""));
    bytes = Uint8Array.from([...bytes, ...new Uint8Array((4 - (bytes.length % 4)) % 4)]);
    words[5] = bytes.length;
    lists = new Uint8Array(4 * (words.length + rows.length) + bytes.length);
    const lv = new DataView(lists.buffer);
    [...words, ...rows].forEach((w, n) => lv.setUint32(4 * n, w, true));
    lists.set(bytes, 4 * (words.length + rows.length));
  }
  const out = new Uint8Array(96 + body.length + lists.length), hv = new DataView(out.buffer);
  out.set(new TextEncoder().encode("OP1FPACK"));
  [3, 96, osId, LINK, body.length, body.length, 0].forEach((w, n) => hv.setUint32(8 + 4 * n, w, true));
  hv.setUint32(36, crc32(Uint8Array.from([...body, ...lists])), true);
  out.set(text(name, 16), 40);
  [LINK, LINK + 20, lists.length, 0, version, 1, 4, 0, 0, cardPlace].forEach((w, n) => hv.setUint32(56 + 4 * n, w, true));
  out.set(body, 96); out.set(lists, 96 + body.length);
  if (spoil) spoil(out, hv);
  return out;
}

async function selfChecks() {
  // listings
  const a = volume(), b = [...volume()].reverse();
  check("a listing's order means nothing", compareListings(a, b).same);
  const c = volume(); c[1] = { ...c[1], size: 9 };
  const d = compareListings(a, c);
  check("a size that differs is named on both sides", !d.same && d.missing.length === 1 && d.extra.length === 1, JSON.stringify(d));
  throws("a listing that names a path twice is refused", () => normalRows([{ path: "a", size: 1 }, { path: "a", size: 2 }]), /twice/);
  check("back slashes and end slashes are made plain", normalRows([{ path: "\\user\\pk\\", dir: true }])[0].path === "user/pk");

  // the pad file
  const pad = padBytes(1000);
  check("the pad file has the size asked for", pad.length === 1000);
  check("the pad file is not all zeros", pad.some((x) => x !== 0));
  check("the pad file repeats every 256 bytes", pad[3] === pad[259] && pad[300] === (Math.imul(300, 2654435761) & 0xff));
  check("the pad file's name is free", padName(volume()) === "open-field-pad.bin");
  check("the pad file's name steps past one that is there",
    padName(volume({ extra: [{ path: "open-field-pad.bin", size: 5, dir: false }, { path: "OPEN-FIELD-PAD-2.BIN", size: 5, dir: false }] })) === "open-field-pad-3.bin");

  // pack files
  check("base.pack goes last, the others by name", JSON.stringify(packOrder(["sidechain.pack", "base.pack", "8 tracks.pack", "lfo.pack"])) ===
    JSON.stringify(["8 tracks.pack", "lfo.pack", "sidechain.pack", "base.pack"]));
  check("a name that does not end in .pack is refused", packNameProblem("base.pak") !== null);
  check("a plain pack name passes", packNameProblem("fx train.pack") === null);

  // plans on small volumes, with and without an os.ldr already at the top
  const image = { bytes: IMAGE_BYTES, sha256: "0".repeat(64) };
  for (const osLdr of [null, 2096456, IMAGE_BYTES]) {
    for (let files = 0; files < 60; files += 25) {
      const rows = volume({ files, osLdr });
      const plan = makePlan({ ...BL, run: "r", listing: rows, image });
      const top = plan.expected.filter((r) => r.path === "os.ldr");
      check("the plan has one os.ldr at the top, of the image's size", top.length === 1 && top[0].size === IMAGE_BYTES);
      const v = analyzeListing(plan.expected, BL);
      check("every plan's listing lands the write and is off a batch edge", v.current.pass && !v.onEdge, files + " files, os.ldr " + osLdr);
      const without = analyzeListing(rows, { ...BL, imageBytes: IMAGE_BYTES });
      check("a pad file is planned exactly when the disk with the image would not land", (plan.pad !== null) === (!without.current.pass || without.onEdge));
      check("the plan says whether os.ldr is replaced", plan.image.replaces === (osLdr !== null));
      if (plan.pad) check("the pad file's row is in the plan", plan.expected.some((r) => r.path === plan.pad.name && r.size === plan.pad.bytes));
      check("the plan's listing is the disk's with what is added", plan.expected.length === rows.length + (osLdr === null ? 1 : 0) + (plan.pad ? 1 : 0));
    }
  }

  // a sweep of larger, random volumes: the plan always lands and never sits on a batch edge
  const rnd = random(20261118);
  let padded = 0;
  for (let n = 0; n < 40; n++) {
    const rows = volume({ files: Math.floor(rnd() * 1500), tapeBytes: Math.floor(rnd() * 400_000_000), osLdr: rnd() < 0.5 ? null : 2096456 });
    const plan = makePlan({ ...BL, run: "r", listing: rows, image });
    const v = analyzeListing(plan.expected, BL);
    if (plan.pad) padded++;
    check("a random volume's plan lands", v.current.pass && !v.onEdge, "case " + n);
    const c2 = checkAfter(plan, plan.expected);
    check("a listing that is the plan's passes the check after", c2.ok, c2.lines.join("; "));
  }
  check("some random volumes need a pad file and some do not", padded > 3 && padded < 37, padded + " of 40");

  // after a stop: the places, in order and going round, and a plan for each that lands where it aims
  check("the places are the model's own first, then 8 lower each time", JSON.stringify(PLACES) === "[0,24,16,8]");
  check("each stop aims at the next place, going round after four", PLACES.map((p) => nextPlace(p)).join(",") === "24,16,8,0");
  check("an undone stop goes back one place, round too", PLACES.map((p) => nextPlace(p, -1)).join(",") === "8,0,24,16");
  check("four places on is where it began", PLACES.every((p) => nextPlace(p, 4) === p && nextPlace(p, -4) === p));
  throws("no place goes on from a place that is not one of the four", () => nextPlace(4), /no place/);
  throws("a place that is not one of the four is refused by the model", () => placement({ nodeBatches: 30, recordBatches: 7 }, { ...BL, place: 4 }), /one of the places/);
  throws("a place that is not one of the four is refused by the plan", () => makePlan({ ...BL, run: "r", listing: volume(), image, place: 12 }), /one of the places/);
  const rnd2 = random(20261215);
  for (let n = 0; n < 6; n++) {
    const rows = volume({ files: n < 2 ? 0 : Math.floor(rnd2() * 1500), tapeBytes: n < 2 ? 1 + n : Math.floor(rnd2() * 400_000_000), osLdr: rnd2() < 0.5 ? null : IMAGE_BYTES });
    const mods = new Set();
    for (const place of PLACES) {
      const plan = makePlan({ ...BL, run: "r", listing: rows, image, place });
      const v = analyzeListing(plan.expected, { ...BL, place });
      check("a plan aimed at a place lands there for both starts and is off a batch edge", v.current.pass && !v.onEdge, "case " + n + ", place " + place);
      check("the plan records the place it aims at", plan.place === place);
      check("the plan's buffers stand at its place", plan.buffers.every((b) => b.mod32 === place), JSON.stringify(plan.buffers));
      if (place !== 0) check("a plan aimed past the first place keeps room before the next batch", !plan.pad || plan.pad.marginNodes >= 30, "case " + n + ", place " + place);
      const after = checkAfter(plan, plan.expected);
      check("the check after holds the disk to the plan's place", after.ok, after.lines.join("; "));
      // (once: the refusal looks for a pad file the check then throws away)
      if (place !== 0 && n === 2) check("the check after refuses that disk at the first place", !checkAfter({ ...plan, place: 0 }, plan.expected).ok);
      mods.add(placement(v.counts, BL).perRest[0].mod);
    }
    check("the four plans of one disk stand at four places", mods.size === 4, [...mods].join(","));
  }
  {
    const plan = makePlan({ ...BL, run: "r", listing: volume(), image });
    const old = { ...plan }; delete old.place;
    check("a plan from before places is checked at the first place", checkAfter(old, plan.expected).ok);
    const odd = checkAfter({ ...plan, place: 5 }, plan.expected);
    check("a plan that aims at no known place is refused by the check after", !odd.ok && /no place/.test(odd.lines.join(" ")), odd.lines.join("; "));
  }

  // pack files in the plan
  const packs = [{ name: "base.pack", bytes: 93596, sha256: "b".repeat(64) }, { name: "8 tracks.pack", bytes: 99476, sha256: "8".repeat(64) }];
  const p1 = makePlan({ ...BL, run: "r", listing: volume(), image, packs });
  check("the pack folder is made when it is not there", p1.makeFolder === PACK_FOLDER && p1.expected.some((r) => r.path === PACK_FOLDER && r.dir));
  check("the packs are copied base.pack last", p1.packs.map((p) => p.name).join("|") === "8 tracks.pack|base.pack");
  check("each pack's row is in the plan", p1.packs.every((p) => p.expected === undefined && p1.expected.some((r) => r.path === "user/pk/" + p.name && r.size === p.bytes)));
  const p2 = makePlan({ ...BL, run: "r", listing: volume({ pk: true, extra: [{ path: "user/pk/base.pack", size: 87452, dir: false }] }), image, packs });
  check("the pack folder is not made again", p2.makeFolder === null);
  check("a pack that is there is replaced, its row the new size", p2.packs.find((p) => p.name === "base.pack").replaces &&
    p2.expected.filter((r) => r.path === "user/pk/base.pack").length === 1 && p2.expected.find((r) => r.path === "user/pk/base.pack").size === 93596);
  check("the packs are counted in the placement", analyzeListing(p1.expected, BL).counts.files === volume().filter((r) => !r.dir && r.path !== "lost+found").length + 1 + (p1.pad ? 1 : 0) + 2);

  // refusals
  throws("a folder named os.ldr is refused", () => makePlan({ ...BL, run: "r", listing: volume({ extra: [{ path: "os.ldr", dir: true }] }), image }), /folder named os\.ldr/);
  throws("packs with no user folder are refused", () => makePlan({ ...BL, run: "r", listing: volume().filter((r) => r.path !== "user"), image, packs }), /no folder user/);
  throws("a pack whose name does not end in .pack is refused", () => makePlan({ ...BL, run: "r", listing: volume(), image, packs: [{ name: "x.bin", bytes: 1, sha256: "" }] }), /\.pack/);
  throws("a plan needs the helper's run", () => makePlan({ ...BL, listing: volume(), image }), /run/);

  // the check after: a missing, an added, a resized row
  const plan = makePlan({ ...BL, run: "r", listing: volume(), image });
  const bad = plan.expected.filter((r) => r.path !== "os.ldr");
  const c3 = checkAfter(plan, bad);
  check("a missing os.ldr fails the check after, and is named", !c3.ok && c3.lines.some((l) => l.includes("planned and not on the unit: F os.ldr")), c3.lines.join("; "));
  const more = [...plan.expected, { path: "stray.bin", size: 5, dir: false }];
  check("a file the plan does not name fails the check after", !checkAfter(plan, more).ok);

  // the page's part on a folder held in memory, with a stand-in for the build (no firmware here)
  const listing = volume({ files: 13 });
  const listingText = JSON.stringify(listing);
  const stock = new Uint8Array([1, 2, 3, 4]);
  const folder = memoryFolder({
    [NAMES.helper]: JSON.stringify({ helper: 1, run: "2026-11-18_20-00-00", state: "listed", stock: { file: NAMES.stock } }),
    [NAMES.before]: listingText,
    [NAMES.stock]: stock,
    [NAMES.packs + "/base.pack"]: new Uint8Array(93596),
    [NAMES.packs + "/notes.txt"]: "not a pack",
  });
  const fakeImage = new Uint8Array(IMAGE_BYTES).fill(7);
  let given = null;
  const { plan: made, left: made0 } = await prepare(folder, { ...BL, build: async (s) => { given = s; return { image: fakeImage, report: { loader: { version: "test" } } }; } });
  check("the build is given the owner's file from the folder", given && given.length === 4);
  check("the plan is for the helper's run", made.run === "2026-11-18_20-00-00");
  check("the plan names the listing it was made from by its SHA-256", made.before.sha256 === await sha256(new TextEncoder().encode(listingText)));
  check("the new file is written under its own name", folder.store.get(NAMES.image)?.length === IMAGE_BYTES);
  check("the plan is the last file written", folder.writes[folder.writes.length - 1] === NAMES.plan, folder.writes.join(", "));
  check("a pad file is written exactly when the plan has one", (made.pad === null) === !folder.writes.some((w) => w.startsWith("open-field-pad")));
  if (made.pad) check("the pad file's SHA-256 is in the plan", made.pad.sha256 === await sha256(folder.store.get(made.pad.file)));
  check("a pack file in the folder's packs is not put into the plan, and only .pack files are named as left", made.packs.length === 0 && made.makeFolder === null &&
    !made.expected.some((r) => r.path.startsWith(PACK_FOLDER + "/")) && made0.join("|") === "base.pack" &&
    !folder.writes.some((w) => w.startsWith(NAMES.packs + "/")), made0.join("|"));
  // the way back: the owner's original file is what is written, from the folder, with no build and no pack file
  const back = memoryFolder({
    [NAMES.helper]: JSON.stringify({ helper: 1, run: "back-run", state: "listed", stock: { file: NAMES.stock } }),
    [NAMES.before]: listingText,
    [NAMES.stock]: new Uint8Array(STOCK_BYTES).fill(5),
    [NAMES.packs + "/base.pack"]: new Uint8Array(93596),
  });
  let built = false;
  const { plan: wayBack } = await prepare(back, { ...BL, build: async () => { built = true; return { image: fakeImage }; }, wayBack: true });
  check("the way back builds nothing", !built);
  check("the way back writes the owner's own file as os.ldr", wayBack.wayBack === true && wayBack.image.file === NAMES.stock && wayBack.image.bytes === STOCK_BYTES &&
    wayBack.expected.some((r) => r.path === "os.ldr" && r.size === STOCK_BYTES));
  check("the way back writes no new firmware file and copies no pack", !back.writes.includes(NAMES.image) && wayBack.packs.length === 0);
  check("the way back's plan lands", analyzeListing(wayBack.expected, BL).current.pass);
  // base.pack, which comes with the page (2026-11-18, the owner's word: "base.pack is part of open-field"): put into
  // the folder's packs, counted in the placement, the only pack copied (2026-11-23, the owner's word: other packs come
  // from the listing once open-field is on the unit); one of other bytes kept in the folder's replaced first; any other
  // pack file in the folder's packs left there, named in `left`; the way back adds none
  const pageBase = new Uint8Array(107492).fill(9);
  const base = { bytes: pageBase, sha256: await sha256(pageBase) };
  const listed = (run, more = {}) => memoryFolder({
    [NAMES.helper]: JSON.stringify({ helper: 1, run, state: "listed", stock: { file: NAMES.stock } }), [NAMES.before]: listingText, [NAMES.stock]: stock, ...more });
  const stand = async () => ({ image: fakeImage, report: { loader: { version: "test" } } });
  const eight = new Uint8Array(99476).fill(8), eightSha = await sha256(eight);
  const fresh = listed("base-1", { [NAMES.packs + "/8 tracks.pack"]: eight });
  const freshReads = [], readFresh = fresh.readBytes;
  fresh.readBytes = async (name) => { freshReads.push(name); return readFresh(name); };
  const r1 = await prepare(fresh, { ...BL, build: stand, base });
  check("the page's base.pack goes into the folder's packs", r1.base.state === "added" && (await sha256(fresh.store.get(NAMES.packs + "/base.pack"))) === base.sha256);
  check("the page's base.pack is the plan's one pack, with its size and SHA-256", r1.plan.packs.map((p) => p.name).join("|") === "base.pack" &&
    r1.plan.packs[0].bytes === 107492 && r1.plan.packs[0].sha256 === base.sha256 && r1.plan.packs[0].file === NAMES.packs + "/base.pack", r1.plan.packs.map((p) => p.name).join("|"));
  check("a pack left in the folder is named in left, and is neither in the plan's packs nor in its listing", r1.left.join("|") === "8 tracks.pack" &&
    !r1.plan.packs.some((p) => p.name === "8 tracks.pack") && !r1.plan.expected.some((r) => r.path === "user/pk/8 tracks.pack"), r1.left.join("|"));
  check("a pack left in the folder is neither read nor written again", !fresh.writes.some((w) => w === NAMES.packs + "/8 tracks.pack" || w.startsWith(NAMES.replaced + "/")) &&
    !freshReads.includes(NAMES.packs + "/8 tracks.pack") && (await sha256(fresh.store.get(NAMES.packs + "/8 tracks.pack"))) === eightSha,
    fresh.writes.join(", ") + "; read: " + freshReads.join(", "));
  check("the page's base.pack is counted in the placement", r1.plan.expected.some((r) => r.path === "user/pk/base.pack" && r.size === 107492) &&
    analyzeListing(r1.plan.expected, BL).current.pass);
  check("base.pack is written before the plan, and the plan last", fresh.writes.includes(NAMES.packs + "/base.pack") &&
    fresh.writes.indexOf(NAMES.packs + "/base.pack") < fresh.writes.indexOf(NAMES.plan) && fresh.writes[fresh.writes.length - 1] === NAMES.plan, fresh.writes.join(", "));
  check("the plan says where its base.pack came from", r1.plan.base?.from === "the page" && r1.plan.base.in_folder === "added" && r1.plan.base.kept === null);
  const placed = await prepare(listed("place-1"), { ...BL, build: stand, base, place: 16 });
  check("prepare gives the plan the place it is asked for", placed.plan.place === 16 && placed.plan.buffers.every((b) => b.mod32 === 16), JSON.stringify(placed.plan.buffers));
  check("prepare's plan without a place aims at the first", r1.plan.place === 0);
  await prepare(listed("place-2"), { ...BL, build: stand, base, place: 3 }).then(() => check("prepare refuses a place that is not one of the four", false),
    (e) => check("prepare refuses a place that is not one of the four", /one of the places/.test(e.message), e.message));
  const same = listed("base-2", { [NAMES.packs + "/base.pack"]: pageBase });
  const r2 = await prepare(same, { ...BL, build: stand, base });
  check("a base.pack of the same bytes is left as it is", r2.base.state === "same" && !same.writes.includes(NAMES.packs + "/base.pack") &&
    !same.writes.some((w) => w.startsWith(NAMES.replaced + "/")) && r2.plan.packs.length === 1 && r2.plan.packs[0].sha256 === base.sha256);
  const older = new Uint8Array(93596).fill(3);
  const olderSha = await sha256(older);
  const other = listed("base-3", { [NAMES.packs + "/base.pack"]: older, [NAMES.packs + "/lfo.pack"]: new Uint8Array(375422).fill(4) });
  const r3 = await prepare(other, { ...BL, build: stand, base });
  check("a base.pack of other bytes is kept in the folder's replaced first", r3.base.state === "replaced" && r3.base.kept === NAMES.replaced + "/base-" + olderSha.slice(0, 12) + ".pack" &&
    (await sha256(other.store.get(r3.base.kept))) === olderSha && other.writes.indexOf(r3.base.kept) < other.writes.indexOf(NAMES.packs + "/base.pack"), JSON.stringify(r3.base));
  check("and the page's takes its place, once, the folder's other pack left", (await sha256(other.store.get(NAMES.packs + "/base.pack"))) === base.sha256 &&
    r3.plan.packs.map((p) => p.name).join("|") === "base.pack" && r3.plan.packs[0].sha256 === base.sha256 && r3.plan.base.kept === r3.base.kept &&
    r3.left.join("|") === "lfo.pack", r3.plan.packs.map((p) => p.name).join("|") + "; left: " + r3.left.join("|"));
  const back2 = listed("base-4", { [NAMES.packs + "/base.pack"]: older });
  const r4 = await prepare(back2, { ...BL, build: stand, wayBack: true, base });
  check("the way back adds no pack, not even the page's base.pack", r4.plan.packs.length === 0 && r4.base === null && !r4.plan.base &&
    !back2.writes.some((w) => w.startsWith(NAMES.packs + "/") || w.startsWith(NAMES.replaced + "/")), back2.writes.join(", "));
  await prepare(listed("base-5"), { ...BL, build: stand, base: { bytes: pageBase, sha256: "0".repeat(64) } }).then(() => check("a base.pack that is not the file it names is refused", false),
    (e) => check("a base.pack that is not the file it names is refused", /not the file it names/.test(e.message), e.message));
  // the page's own base.pack, beside this file: the one base-pack.json names
  const own = pageOwnBase();
  check("the base.pack beside this file is the one base-pack.json names", own.problem === null, own.problem);
  if (own.problem === null) check("base-pack.json names a version and a release", Number.isInteger(own.version) && own.version >= 1 && /^[0-9A-Za-z.]{1,15}$/.test(own.release));

  // the listing as the page reads it (catalog.mjs), and the download of a ticked pack held to its entry
  const COMMIT = "0123456789abcdef0123456789abcdef01234567";
  const entry = (id, more = {}) => ({ id, author: "someone", status: "listed", categories: ["tools"], description: "A pack.", repository: "https://github.com/someone/packs",
    commit: COMMIT, path: "build/" + id + ".pack", sha256: "a".repeat(64), bytes: 100, version: 1, firmware: "1.7.3", places: 0, needs: ["base"], folders: [], ...more });
  const data = {
    about: "test", categories: { tools: "tools", examples: "examples" },
    packs: [
      { id: "base", author: "open-field", status: "bundled", categories: ["tools"], description: "The base.", path: "builder/base.pack" },
      entry("one"), entry("two", { needs: ["base", "one"], categories: ["examples", "tools"] }), entry("old", { firmware: "1.7.0" }),
      entry("held", { status: "reserved" }), entry("faust", { author: "Faust", repository: "https://github.com/open-field-test/packs" }),
      entry("bad/id"), entry("One"), entry("needy", { needs: ["nowhere"] }),
    ],
  };
  const seen = readListing(data, "1.7.3");
  check("the listing offers only listed packs for the unit's firmware, each once", [...seen.offered.keys()].join("|") === "one|two|faust|needy", [...seen.offered.keys()].join("|"));
  check("the bundled base is shown apart", seen.base?.id === "base");
  check("a pack for another firmware is counted, not shown", seen.otherFirmware === 1);
  // the note under the packs: while the page's files are on their way it says the listing is being read, never that
  // there is none (a slow connection read as a broken page); the listing's absence only once they came without one
  check("before the page's files have come, the note says the listing is being read, not that there is none",
    listingNote(false, null) === LISTING_READING && listingNote(false, seen) === LISTING_READING && LISTING_READING !== LISTING_MISSING && !/isn't|nothing/.test(LISTING_READING));
  check("once they have come without a listing, the note says it isn't beside the page", listingNote(true, null) === LISTING_MISSING);
  check("with a listing, the note counts the packs for another OS version, or says nothing",
    listingNote(true, seen) === "1 pack(s) of the listing are for another OS version and aren't shown." &&
    listingNote(true, readListing({ ...data, packs: data.packs.filter((e) => e.id !== "old") }, "1.7.3")) === "");
  check("an entry out of form and a name held twice are left out and named", seen.problems.length === 2 && seen.problems.some((p) => /bad\/id/.test(p)) && seen.problems.some((p) => /One: named twice/.test(p)), seen.problems.join("; "));
  check("each pack is shown once, under its first category", seen.categories.map((c) => c.key + ":" + c.entries.map((e) => e.id).join(",")).join(" ") === "tools:one,faust,needy examples:two");
  check("every author's pack is read alike: the listing keeps no list of packs set apart", !("ours" in seen) && seen.offered.get("faust").author === "Faust");
  check("the notice is the owner's line", NOTICE === "A pack is a program that can read and write the files on your unit: take packs only from people you trust.");
  check("a ticked pack brings what it needs, base.pack aside", [...withNeeds(seen, ["two"]).ids].sort().join("|") === "one|two" && withNeeds(seen, ["needy"]).missing.has("nowhere"));
  check("a pack another ticked one needs is named", neededBy(seen, new Set(["two", "one"]), "one").join() === "two" && neededBy(seen, new Set(["one"]), "one").length === 0);
  check("the download link is the repository's file at the entry's commit", rawLink(entry("a b", { path: "packs/a b.pack" })) === RAW + "someone/packs/" + COMMIT + "/packs/a%20b.pack" &&
    RAW === "https://raw.githubusercontent.com/");
  check("a pack's file takes its id as its name", fileName(entry("fx train")) === "fx train.pack");
  throws("a malformed listing is refused", () => readListing({ packs: {} }, "1.7.3"), /not in form/);

  // browsing the listing: the day each pack was listed, the search, and the marks since a last visit
  check("a listing without days: no entry has one", [...seen.offered.values()].every((e) => !("listed" in e)));
  check("the listing's labels are kept for every category", seen.labels.get("tools") === "tools" && seen.labels.get("examples") === "examples");
  const dated = readListing({ ...data, listed: { one: "2026-11-28", two: "2026-02-30", faust: "28 Nov", needy: 20261128, old: "2026-11-01" } }, "1.7.3");
  check("a listing's day is carried onto its offered entry", dated.offered.get("one").listed === "2026-11-28");
  check("a day that is not a day of the calendar, or not in form, is left out", ["two", "faust", "needy"].every((id) => !("listed" in dated.offered.get(id))),
    ["two", "faust", "needy"].map((id) => dated.offered.get(id).listed).join());
  check("an entry's own day is not taken, and the listing's data is left as it was", !("listed" in readListing({ ...data, packs: [entry("one", { listed: "2026-01-01" })] }, "1.7.3").offered.get("one")) &&
    data.packs.every((e) => !("listed" in e)));
  check("a listing whose days are not a map is read as one without", [...readListing({ ...data, listed: ["2026-11-28"] }, "1.7.3").offered.values()].every((e) => !("listed" in e)));
  check("a day of the listing is a day of the calendar", listedDate("2026-11-28") === "2026-11-28" && listedDate("2024-02-29") === "2024-02-29" &&
    [null, undefined, 5, "", "2026-02-29", "2026-13-01", "2026-00-10", "2026-11-31", "2026-1-01", "2026-11-28T00:00", " 2026-11-28"].every((t) => listedDate(t) === null));
  check("a tile says its day as 'listed 28 Nov'", listedWords("2026-11-28") === "listed 28 Nov" && listedWords("2027-03-05") === "listed 5 Mar" && listedWords("soon") === "");
  check("a search's words: in small letters, split at spaces, none for an empty box", searchWords("  Drum  KIT\t") .join() === "drum,kit" && searchWords("").length === 0 && searchWords(null).length === 0);
  const fx = { id: "fx train", description: "Effects in a row.", author: "Faust", categories: ["k1", "k2"] }, fxLabels = new Map([["k1", "tools"], ["k2", "sound shaping"]]);
  check("a search finds the id, the description, the author and the categories' labels, whatever the capitals",
    ["TRAIN", "row", "faust", "Tools", "shaping"].every((q) => matchesSearch(fx, searchWords(q), fxLabels)));
  check("a search of several words wants each of them", matchesSearch(fx, searchWords("faust train"), fxLabels) && !matchesSearch(fx, searchWords("faust drum"), fxLabels));
  check("a search does not look at a category's key, and no words is every pack", !matchesSearch(fx, searchWords("k1"), fxLabels) && matchesSearch(fx, [], fxLabels));
  // a pack with a new name (made up): found by the name it had too, read with its former id when that is an id
  const renamed = { ...fx, id: "new name", formerly: "Old Name" };
  check("a search finds a renamed pack by the id it had before", matchesSearch(renamed, searchWords("old name"), fxLabels) && matchesSearch(renamed, searchWords("new"), fxLabels) &&
    !matchesSearch(fx, searchWords("old name"), fxLabels));
  const withFormer = readListing({ ...data, packs: [entry("new name", { formerly: "old name" }), entry("odd", { formerly: "a/b" }), entry("odder", { formerly: 3 }), { ...entry("old name"), status: "retired" }] }, "1.7.3");
  check("a listed entry's former id is kept; one that is no id leaves the entry out, named", withFormer.offered.get("new name")?.formerly === "old name" &&
    !withFormer.offered.has("odd") && !withFormer.offered.has("odder") && !withFormer.offered.has("old name") &&
    withFormer.problems.join("; ") === "odd: not in form, left out; odder: not in form, left out", withFormer.problems.join("; "));
  const statuses = knownVersions({ packs: [entry("one", { sha256: "1".repeat(64) }), { ...entry("gone", { sha256: "2".repeat(64), earlier: [{ version: 0, sha256: "3".repeat(64) }] }), status: "retired" },
    { ...entry("wink", { sha256: "4".repeat(64) }), status: "reserved" }] }, "1.7.3");
  check("a known file carries its entry's status, an earlier one too", ["1", "2", "3", "4"].map((d) => statuses.get(d.repeat(64))?.status).join() === "listed,retired,retired,reserved");
  check("what the last visit kept: an object, or nothing", readSeen(null) === null && readSeen("") === null && readSeen("x{") === null && readSeen("[1]") === null &&
    readSeen("3") === null && JSON.stringify(readSeen('{"one":1}')) === '{"one":1}');
  const later = readListing({ ...data, packs: [entry("one", { version: 2 }), entry("two"), entry("three", { version: 4 }), entry("four", { version: 3 })] }, "1.7.3");
  const kept = { one: 1, two: 1, four: 5, gone: 7 };
  const marks = marksSince(later, kept);
  check("since the last visit: a pack it did not show is new, one at a higher version updated, others unmarked",
    marks.get("three") === "new" && marks.get("one") === "updated" && !marks.has("two") && !marks.has("four") && !marks.has("gone") && marks.size === 2, JSON.stringify([...marks]));
  check("a first visit marks nothing", marksSince(later, null).size === 0 && marksSince(later, readSeen(null)).size === 0);
  check("a kept version out of form marks nothing", marksSince(later, { one: "1", two: 1, three: 4, four: 3 }).size === 0);
  check("what is kept for the next visit: each pack offered now at its version, what was kept before for the others",
    JSON.stringify(seenNow(later, kept)) === '{"one":2,"two":1,"four":3,"gone":7,"three":4}' && JSON.stringify(seenNow(later, null)) === '{"one":2,"two":1,"three":4,"four":3}', JSON.stringify(seenNow(later, kept)));
  const fileBytes = new Uint8Array(100).fill(21), good = entry("one", { sha256: await sha256(fileBytes) });
  const answer = (bytes, status = 200) => async (url, options) => { answer.asked = { url, options }; return { ok: status === 200, status, arrayBuffer: async () => bytes.buffer.slice(0) }; };
  const got = await download(good, answer(fileBytes));
  check("a download that is the entry's file is taken, under the pack's name", got.name === "one.pack" && got.sha256 === good.sha256 && got.from === rawLink(good));
  check("the download sends no cookie and follows no redirect", answer.asked?.options?.credentials === "omit" && answer.asked?.options?.redirect === "error");
  for (const [what, get, words] of [
    ["a download of other bytes is refused", answer(new Uint8Array(100).fill(22)), /SHA-256 differs/],
    ["a download of another size is refused", answer(new Uint8Array(99).fill(21)), /99 bytes, the listing says 100/],
    ["a download that is not answered is refused", answer(fileBytes, 404), /answered 404/],
    ["a download that fails is refused", async () => { throw new Error("offline"); }, /could not be downloaded \(offline\)/],
  ]) await download(good, get).then(() => check(what, false), (e) => check(what, words.test(e.message) && e.message.startsWith("one: "), e.message));

  // an entry that follows a branch of its author's repository: its file read and held to the entry when the page opens
  const followed = (more = {}) => ({ id: "veff", author: "someone", status: "listed", categories: ["tools"], description: "A followed pack.",
    repository: "https://github.com/someone/veff", follow: "main", path: "veff.pack", version: 2, firmware: "1.7.3", needs: ["helper"],
    folders: [{ name: "notes", place: "notes" }], ...more });
  const fileOf = packFile();
  const facts = packFacts(fileOf);
  check("a pack file's facts are read as pack_build reads them", facts.name === "veff" && facts.version === 2 && facts.firmware === "1.7.3" && facts.places === 1 &&
    facts.needs.join() === "helper" && facts.level === 3 && facts.offersLevel === null && facts.card === 3 && JSON.stringify(facts.folders) === '[{"name":"notes","place":"notes"}]', JSON.stringify(facts));
  const offersFacts = packFacts(packFile({ works: [["helper", false]], wants: [["op1f_level_9", false]], offers: ["op1f_level_4", "op1f_level_12", "op1f_other"] }));
  check("only needed packs and needed levels count, and the highest level offered is read", offersFacts.needs.length === 0 && offersFacts.level === null && offersFacts.offersLevel === 12, JSON.stringify(offersFacts));
  check("a followed entry's link is its branch's head, refs/heads, each part encoded", rawLink(followed({ path: "build/v eff.pack", follow: "dev-1.x" })) === RAW + "someone/veff/refs/heads/dev-1.x/build/v%20eff.pack");
  for (const branch of ["", ".hidden", "-x", "a..b", "ends.", "x.lock", "a/b", "a".repeat(101), 5]) throws("a branch named " + JSON.stringify(branch) + " is refused", () => rawLink(followed({ follow: branch })), /not a branch's name/);
  check("checkFollowed takes the file that is its entry's", checkFollowed(followed(), fileOf, 5).version === 2);
  const big = new Uint8Array(2 * 1024 * 1024 + 1);
  big.set(fileOf);
  for (const [what, bytes, words, entryMore = {}, level = 5] of [
    ["1: a followed file larger than 2 MB is refused", big, /2,097,153 bytes, more than the 2,097,152/],
    ["2: a followed file that is no pack is refused", Uint8Array.from([...fileOf.subarray(0, 96)].map((b, n) => (n < 8 ? 0x41 : b))), /it is not a pack file/],
    ["2: a followed file of another format is refused", packFile({ spoil: (b, v) => v.setUint32(8, 2, true) }), /not a pack of format 3/],
    ["2: a followed file whose header's sizes are not its own is refused", Uint8Array.from([...fileOf, 0, 0, 0, 0]), new RegExp("sizes do not add up to the file's " + (fileOf.length + 4) + " bytes")],
    ["2: a followed file whose CRC-32 is not its header's is refused", packFile({ spoil: (b) => { b[96 + 4] ^= 1; } }), /CRC-32 of its body and lists is not its header's/],
    ["2: a followed file whose lists cannot be read is refused", packFile({ lists: new Uint8Array(28) }), /its lists cannot be read: their counts do not fit/],
    ["2: a followed file whose card does not stand where its header says is refused", packFile({ cardPlace: 68 }), /its card does not stand where its header says/],
    ["3: a followed file of another name is refused", packFile({ name: "other" }), /its name is "other", the listing's id is "veff"/],
    ["4: a followed file for another firmware is refused", packFile({ osId: 0xd67577f9 }), /built for OS 1\.7\.0, the listing says 1\.7\.3/],
    ["4: a followed file for a firmware the page does not know is refused", packFile({ osId: 0x12345678 }), /a firmware the page does not know \(0x12345678\)/],
    ["5: a followed file older than the listing's version is refused", packFile({ version: 1 }), /its version is 1, the listing takes 2 or higher/],
    ["6: a followed file that needs a pack the entry does not name is refused", packFile({ works: [["helper", true], ["stranger", true]] }), /needs the pack "stranger", which the listing's needs do not name/],
    ["7: a followed file that needs a later base than the listing's is refused", fileOf, /needs level 3 of the base, and the listing's base offers 2/, {}, 2],
    ["8: a followed file whose card asks for a folder the entry does not name is refused", packFile({ folder: ["notes", "elsewhere"] }), /asks for the folder "notes" in "elsewhere", which the listing's folders do not name/],
  ]) throws(what, () => checkFollowed(followed(entryMore), bytes, level), new RegExp("^veff: its file on someone's branch main is refused: .*" + words.source));
  // a pack file picked on the owner's computer (the + tile): its facts, the name it goes on the unit under, its size and SHA-256
  const pickedOk = await checkPickedFile(fileOf, "1.7.3", 5);
  check("a picked file that passes: its pack's own name with .pack, its size and SHA-256", pickedOk.name === "veff" && pickedOk.file === "veff.pack" && pickedOk.version === 2 &&
    pickedOk.size === fileOf.length && pickedOk.sha256 === (await sha256(fileOf)) && pickedOk.needs.join() === "helper", JSON.stringify({ ...pickedOk, folders: undefined }));
  check("a picked file with no listing beside the page: its level is not held to a base", (await checkPickedFile(fileOf, "1.7.3", null)).file === "veff.pack");
  for (const [what, bytes, words, level = 5] of [
    ["an empty picked file is refused", new Uint8Array(0), /^the file is empty$/],
    ["a picked file that is no pack is refused", Uint8Array.from([...fileOf.subarray(0, 96)].map((b, n) => (n < 8 ? 0x41 : b))), /^it is not a pack file$/],
    ["a picked file whose CRC-32 is not its header's is refused", packFile({ spoil: (b) => { b[96 + 4] ^= 1; } }), /CRC-32 of its body and lists is not its header's/],
    ["a picked base is refused: the base only comes with the page", packFile({ name: "Base" }), /^it is a base, and the base only comes with this page$/],
    ["a picked file for another firmware is refused", packFile({ osId: 0xd67577f9 }), /^it is built for OS 1\.7\.0, not 1\.7\.3$/],
    ["a picked file for a firmware the page does not know is refused", packFile({ osId: 0x12345678 }), /does not know \(0x12345678\), not 1\.7\.3$/],
    ["a picked file whose name the loader would not take is refused", packFile({ name: "a/b" }), /^its name "a\/b" won't do as a file on your OP-1 \(the character \/ at 1\)$/],
    ["a picked file that needs a later base than the page's is refused", fileOf, /^it needs level 3 of the base, and this page's base offers 2$/, 2],
  ]) {
    try { await checkPickedFile(bytes, "1.7.3", level); check(what, false, "no error"); }
    catch (e) { check(what, words.test(e.message), e.message); }
  }
  // the resolver: the listing's data with its followed entries taken, and the refused ones named
  const served = new Map([[RAW + "someone/veff/refs/heads/main/veff.pack", fileOf], [RAW + "someone/old/refs/heads/main/old.pack", packFile({ name: "old", version: 1 })]]);
  const calls = [];
  const host = async (url, options) => { calls.push({ url, options }); const b = served.get(url); return { ok: !!b, status: b ? 200 : 404, arrayBuffer: async () => (b ? b.buffer.slice(b.byteOffset, b.byteOffset + b.length) : new ArrayBuffer(0)) }; };
  const withFollowed = { ...data, packs: [{ id: "base", author: "open-field", status: "bundled", categories: ["tools"], description: "The base.", path: "builder/base.pack", firmware: "1.7.3", offers_level: 5 },
    entry("one"), followed(), followed({ id: "old", repository: "https://github.com/someone/old", path: "old.pack" }),
    followed({ id: "gone", repository: "https://github.com/someone/gone", path: "gone.pack" }), followed({ id: "pinned too", commit: COMMIT }),
    followed({ id: "other os", firmware: "1.7.0" })] };
  const taken = await resolveFollowed(withFollowed, "1.7.3", host);
  const veff = taken.data.packs.find((e) => e.id === "veff");
  check("a followed file that passes is resolved with the file's facts and kept", veff.followed === true && veff.sha256 === (await sha256(fileOf)) && veff.bytes === fileOf.length &&
    veff.version === 2 && veff.places === 1 && veff.level === 3 && veff.kept instanceof Uint8Array && veff.kept.length === fileOf.length, JSON.stringify({ ...veff, kept: undefined }));
  check("each followed file of the unit's firmware is downloaded once, with no cookie and no redirect", calls.length === 3 && new Set(calls.map((c) => c.url)).size === 3 &&
    calls.every((c) => c.options.credentials === "omit" && c.options.redirect === "error"), calls.map((c) => c.url).join(" "));
  check("the resolver names each refused followed file, in plain words", taken.problems.length === 3 &&
    taken.problems[0] === "old: its file on someone's branch main is refused: its version is 1, the listing takes 2 or higher" &&
    /^gone: its file on someone's branch main is refused: the download answered 404/.test(taken.problems[1]) && /^pinned too: .*names its commit/.test(taken.problems[2]), taken.problems.join("; "));
  check("the listing's own data is left as it was", withFollowed.packs[2].sha256 === undefined && withFollowed.packs[2].kept === undefined);
  const after = readListing(taken.data, "1.7.3");
  check("a resolved followed entry is offered, the refused ones left out", [...after.offered.keys()].join("|") === "one|veff" && after.otherFirmware === 1, [...after.offered.keys()].join("|"));
  check("readListing names each followed entry it leaves out", after.problems.length === 3 && after.problems.some((p) => /^old: its file on someone's branch main was not read and checked/.test(p)) &&
    ["old", "gone", "pinned too"].every((id) => after.problems.some((p) => p.startsWith(id + ": its file on someone's branch main was not read and checked"))), after.problems.join("; "));
  const unread = readListing(withFollowed, "1.7.3");
  check("a followed entry not resolved is left out of the listing, with its problem", !unread.offered.has("veff") && unread.problems.some((p) => p === "veff: its file on someone's branch main was not read and checked when the page opened, left out"), unread.problems.join("; "));
  check("a followed entry with kept bytes the listing gave is not taken as resolved", !readListing({ ...data, packs: [followed({ followed: true, kept: [1, 2], sha256: "a".repeat(64), bytes: 2 })] }, "1.7.3").offered.has("veff"));
  check("the file of a resolved followed entry is a version the page recognises", knownVersions(taken.data, "1.7.3").get(veff.sha256)?.version === 2);
  const spare = await resolveFollowed({ ...withFollowed, packs: [withFollowed.packs[0], followed({ needs: ["helper", "spare"] })] }, "1.7.3", host);
  check("a resolved followed entry needs the packs its file needs, not every pack its entry allows", spare.data.packs[1].needs.join() === "helper", JSON.stringify(spare.data.packs[1].needs));
  // a file whose lists mention one long name many times: refused at once, never read again for each mention
  const listsOf = (count, name) => {
    const s = new TextEncoder().encode(name + "\0"), strings = new Uint8Array(s.length + ((4 - (s.length % 4)) % 4));
    strings.set(s);
    const b = new Uint8Array(24 + 8 * count + strings.length), v = new DataView(b.buffer);
    v.setUint32(8, count, true); v.setUint32(20, strings.length, true);
    for (let n = 0; n < count; n++) v.setUint32(28 + 8 * n, 1, true);
    b.set(strings, 24 + 8 * count);
    return b;
  };
  let started = Date.now();
  throws("a followed file with a name longer than the page reads is refused", () => checkFollowed(followed(), packFile({ lists: listsOf(20000, "a".repeat(256)) }), 5), /a name is longer than 255 characters/);
  const many = packFacts(packFile({ lists: listsOf(20000, "op1f_level_3") }));
  check("a name mentioned many times is read once, and quickly", many.level === 3 && Date.now() - started < 2000, (Date.now() - started) + " ms");
  started = Date.now();
  const told = { ok: true, status: 200, headers: { get: (k) => (k.toLowerCase() === "content-length" ? String(2 * 1024 * 1024 + 1) : null) }, arrayBuffer: async () => { throw new Error("read"); } };
  const large = await resolveFollowed({ ...withFollowed, packs: [withFollowed.packs[0], followed()] }, "1.7.3", async () => told);
  check("a followed file the host says is larger than 2 MB is refused before it is read", /is refused: it has 2,097,153 bytes, more than the 2,097,152/.test(large.problems.join()), large.problems.join("; "));
  const twice = readListing({ ...data, packs: [followed(), entry("VEFF")] }, "1.7.3");
  check("a followed entry left out still holds its id against a later entry of the same name", !twice.offered.has("VEFF") && twice.problems.some((p) => p === "VEFF: named twice, left out"), twice.problems.join("; "));
  const silent = async () => new Promise(() => {});                  // a host that never answers
  const slow = await resolveFollowed({ ...withFollowed, packs: [withFollowed.packs[0], followed()] }, "1.7.3", silent, 30);
  check("a followed file that does not come in time is left out and named, and holds nothing back", slow.data.packs[1].followed === undefined &&
    slow.problems.join() === "veff: its file on someone's branch main did not come within 0.03 s, left out", slow.problems.join("; "));
  const before = calls.length;
  const ticked = await download(after.offered.get("veff"), host);
  check("a ticked followed pack goes on with the bytes checked at load, with no second download", calls.length === before && ticked.name === "veff.pack" &&
    ticked.sha256 === veff.sha256 && ticked.bytes.length === fileOf.length && ticked.bytes.every((b, n) => b === fileOf[n]) && ticked.from === RAW + "someone/veff/refs/heads/main/veff.pack");
  await download({ ...veff, kept: Uint8Array.from(veff.kept, (b, n) => (n === 100 ? b ^ 1 : b)) }, host).then(() => check("kept bytes that changed are refused", false),
    (e) => check("kept bytes that changed are refused", /SHA-256 differs/.test(e.message) && calls.length === before, e.message));
  await download(followed(), host).then(() => check("a followed entry not checked at load is not downloaded by the tick", false),
    (e) => check("a followed entry not checked at load is not downloaded by the tick", /was not checked when the page opened/.test(e.message) && calls.length === before, e.message));
  await betaChecks({ COMMIT, data, entry, followed });
  bundleChecks({ data, entry, followed });

  // a pack's picture: the same repository at the same commit, held to its size, its SHA-256 and the PNG signature
  const png = new Uint8Array(64); png.set([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]);
  const pictured = entry("one", { picture: { path: "thumbs/one.png", sha256: await sha256(png), bytes: 64 } });
  check("a picture's link is the repository's file at the entry's commit", pictureLink(pictured) === RAW + "someone/packs/" + COMMIT + "/thumbs/one.png");
  check("a picture out of form is none", pictureOf(entry("one", { picture: { path: "../x.png", sha256: pictured.picture.sha256, bytes: 64 } })) === null &&
    pictureOf(entry("one", { picture: { path: "x.jpg", sha256: pictured.picture.sha256, bytes: 64 } })) === null && pictureOf(entry("one")) === null);
  check("a followed entry's picture with a SHA-256 or a size is none: the file on its branch changes", pictureOf(followed({ picture: pictured.picture })) === null &&
    pictureOf(followed({ picture: { path: "picture.png", sha256: pictured.picture.sha256 } })) === null && pictureOf(followed({ picture: { path: "picture.png", bytes: 64 } })) === null);
  check("a followed entry's picture out of form is none", pictureOf(followed({ picture: { path: "../x.png" } })) === null &&
    pictureOf(followed({ picture: { path: "x.jpg" } })) === null && pictureOf(followed({ picture: { path: "a//x.png" } })) === null && pictureOf(followed({ picture: "x.png" })) === null);
  check("a picture that is the entry's is taken", (await downloadPicture(pictured, answer(png))).length === 64 && answer.asked?.options?.redirect === "error");
  const notPng = new Uint8Array(64).fill(1), wrongKind = entry("one", { picture: { path: "a.png", sha256: await sha256(notPng), bytes: 64 } });
  for (const [what, e, get, words] of [
    ["a picture of other bytes is refused", pictured, answer(new Uint8Array(64).fill(2)), /SHA-256 differs/],
    ["a picture of another size is refused", pictured, answer(new Uint8Array(63)), /63 bytes/],
    ["a picture that is no PNG is refused", wrongKind, answer(notPng), /not a PNG/],
    ["a picture larger than the page takes is refused", pictured, answer(new Uint8Array(100 * 1024 + 1)), /more than the 102,400 the page takes for a picture/],
  ]) await downloadPicture(e, get).then(() => check(what, false), (err) => check(what, words.test(err.message), err.message));

  // a followed entry's picture: a path alone, on the branch it follows, held to the size limit, the PNG signature and
  // the width and height of the PNG's header (5:4, at most 600 by 480)
  const pngOf = (width, height, size = 64) => {
    const b = new Uint8Array(size), view = new DataView(b.buffer);
    b.set([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0, 0, 0, 13, 0x49, 0x48, 0x44, 0x52]);
    view.setUint32(16, width); view.setUint32(20, height);
    return b;
  };
  const followPictured = followed({ follow: "dev-1.x", picture: { path: "8 tracks/picture.png" } });
  check("a followed entry's picture is taken: a path alone", pictureOf(followPictured)?.path === "8 tracks/picture.png");
  check("a followed picture's link is its branch's head, refs/heads, each part encoded", pictureLink(followPictured) === RAW + "someone/veff/refs/heads/dev-1.x/8%20tracks/picture.png");
  check("a followed picture of 5:4 within 600 by 480 is taken, from its branch", (await downloadPicture(followPictured, answer(pngOf(600, 480)))).length === 64 &&
    answer.asked?.url === pictureLink(followPictured) && answer.asked?.options?.redirect === "error" && (await downloadPicture(followPictured, answer(pngOf(150, 120)))).length === 64);
  const noHeader = pngOf(600, 480); noHeader[12] = 0x58;
  for (const [what, get, words] of [
    ["a followed picture that is no PNG is refused", answer(new Uint8Array(64).fill(1)), /not a PNG/],
    ["a followed picture larger than the page takes is refused", answer(pngOf(600, 480, 100 * 1024 + 1)), /more than the 102,400 the page takes for a picture/],
    ["a followed picture with no PNG header is refused", answer(noHeader), /no header/],
    ["a followed picture that is not 5:4 is refused", answer(pngOf(400, 300)), /400 by 300 pixels, not 5:4/],
    ["a followed picture of no pixels is refused", answer(pngOf(0, 0)), /0 by 0 pixels, not 5:4/],
    ["a followed picture larger than 600 by 480 is refused", answer(pngOf(750, 600)), /750 by 600 pixels, more than the 600 by 480/],
  ]) await downloadPicture(followPictured, get).then(() => check(what, false), (err) => check(what, words.test(err.message) && err.message.startsWith("veff: "), err.message));

  // what's new: an entry's notes for each version, read clean, object by object, never thrown on
  const note = (version, more = {}) => ({ version, items: ["Line " + version + "."], ...more });
  check("the notes' limits", CHANGES_MOST === 30 && CHANGE_ITEMS_MOST === 8 && CHANGE_ITEM_LONGEST === 160 && CHANGES_LARGEST === 65536);
  const clean = readChanges([note(27, { date: "2026-12-04", release: "0.36", items: ["One line.", "Another."] }), note(26)]);
  check("notes in form are read, newest first, a missing date and release as null", JSON.stringify(clean) ===
    '[{"version":27,"date":"2026-12-04","release":"0.36","items":["One line.","Another."]},{"version":26,"date":null,"release":null,"items":["Line 26."]}]', JSON.stringify(clean));
  check("notes that are not a list are none", [undefined, null, 5, "x", { version: 1, items: ["a"] }].every((v) => Array.isArray(readChanges(v)) && readChanges(v).length === 0));
  check("a version twice or rising is left out, the rest kept", readChanges([note(5), note(5), note(7), note(3)]).map((c) => c.version).join() === "5,3");
  check("a version out of form is left out", readChanges([note(0), note(-1), note(2.5), note("4"), null, [], note(2)]).map((c) => c.version).join() === "2");
  check("versions above the entry's are left out", readChanges([note(9), note(4), note(3)], 4).map((c) => c.version).join() === "4,3" &&
    readChanges([note(9)], null).length === 1);
  const nine = readChanges([note(3, { items: Array.from({ length: 9 }, (_, n) => "Line " + n) })]);
  check("the first eight good lines are kept", nine[0].items.length === 8 && nine[0].items[7] === "Line 7");
  const lines = readChanges([note(3, { items: ["x".repeat(161), "a\nb", "tab\there", "", "   ", 7, "café", "x".repeat(160)] })]);
  check("a line too long, with a break, not plain or empty is left out", lines[0].items.length === 1 && lines[0].items[0].length === 160, JSON.stringify(lines));
  check("notes with no good line are left out", readChanges([note(3, { items: ["a\nb"] }), note(2, { items: "Line" }), note(1)]).map((c) => c.version).join() === "1");
  const odd = readChanges([note(3, { date: "2026-02-30", release: "v0.36" }), note(2, { date: "4 dec", release: "1234.1" })]);
  check("a bad date or release is kept as null", odd.length === 2 && odd.every((c) => c.date === null && c.release === null), JSON.stringify(odd));
  check("thirty versions' notes at most", readChanges(Array.from({ length: 40 }, (_, n) => note(40 - n))).length === 30 && readChanges(Array.from({ length: 40 }, (_, n) => note(40 - n)))[29].version === 11);
  const baseNoted = { ...entry("base", { version: 3, changes: [note(4), note(3), note(1)] }), status: "bundled" };
  check("the base's notes, from its entry, up to its version", changesOf(baseNoted).map((c) => c.version).join() === "3,1" &&
    changesOf(entry("one")).length === 0 && changesOf(followed({ changes: { path: "changes.json" } })).length === 0);
  check("a list in a pack's entry is none: its notes are a file in its repository", changesOf(entry("one", { version: 3, changes: [note(3)] })).length === 0 &&
    changesPath(entry("one", { changes: [note(3)] })) === null);
  check("a path in the base's entry is none", changesPath({ ...baseNoted, changes: { path: "changes.json" } }) === null);
  const noted = followed({ follow: "dev-1.x", changes: { path: "fx train/changes.json" } });
  check("a followed entry's notes file: a path on its branch", changesPath(noted) === "fx train/changes.json" &&
    changesLink(noted) === RAW + "someone/veff/refs/heads/dev-1.x/fx%20train/changes.json");
  const pinnedNoted = entry("one", { version: 3, changes: { path: "notes/changes.json" } });
  check("a pinned entry's notes file: a path at the head of its default branch, never its commit", changesPath(pinnedNoted) === "notes/changes.json" &&
    changesLink(pinnedNoted) === RAW + "someone/packs/HEAD/notes/changes.json" && !changesLink(pinnedNoted).includes(pinnedNoted.commit), changesLink(pinnedNoted));
  check("a notes file out of form is none", changesPath(entry("one", { changes: { path: "../changes.json" } })) === null &&
    changesPath(followed({ changes: { path: "../changes.json" } })) === null && changesPath(followed({ changes: { path: "changes.txt" } })) === null &&
    changesPath(followed({ changes: { path: "a//changes.json" } })) === null && changesPath(followed({ changes: [note(1)] })) === null && changesPath(followed()) === null);
  throws("a notes file's link needs one in form", () => changesLink(followed()), /no notes file in form/);
  const json = (value) => new TextEncoder().encode(typeof value === "string" ? value : JSON.stringify(value));
  const got2 = await downloadChanges(noted, answer(json({ changes: [note(3), note(2), note(1, { date: "2026-12-04" })] })));
  check("a followed entry's notes are downloaded from its branch and read up to its version", got2.map((c) => c.version).join() === "2,1" && got2[1].date === "2026-12-04" &&
    answer.asked?.url === changesLink(noted) && answer.asked?.options?.redirect === "error", JSON.stringify(got2));
  const got3 = await downloadChanges(pinnedNoted, answer(json({ changes: [note(5), note(4), note(3), note(1)] })));
  check("a pinned entry's notes are downloaded from its default branch, those above its version left out", got3.map((c) => c.version).join() === "3,1" &&
    answer.asked?.url === RAW + "someone/packs/HEAD/notes/changes.json", JSON.stringify(got3));
  for (const [what, e, get, words] of [
    ["a notes file larger than the page takes is refused", noted, answer(new Uint8Array(64 * 1024 + 1)), /more than the 65,536 the page takes for its notes/],
    ["a notes file that is not JSON is refused", noted, answer(json("{changes: [")), /not JSON/],
    ["a notes file that is not UTF-8 is refused", noted, answer(Uint8Array.from([0x7b, 0xff, 0x7d])), /not JSON/],
    ["a notes file with no list is refused", noted, answer(json({ changes: { version: 1 } })), /no list of changes/],
    ["a notes file that is a list is refused", noted, answer(json([note(1)])), /no list of changes/],
    ["a notes file the host does not give is refused", noted, answer(json({ changes: [] }), 404), /answered 404/],
    ["an entry with no notes file downloads none", followed(), answer(json({ changes: [] })), /no notes file in form/],
  ]) await downloadChanges(e, get).then(() => check(what, false), (err) => check(what, words.test(err.message) && err.message.startsWith("veff: "), err.message));
  const five = [5, 4, 3, 2, 1].map((v) => note(v));
  check("what's new between two versions, newest first", changesSince(five, 2, 4).map((c) => c.version).join() === "4,3");
  check("what's new with no version before: everything up to the new one", changesSince(five, null, 3).map((c) => c.version).join() === "3,2,1" &&
    changesSince(five, undefined, 3).map((c) => c.version).join() === "3,2,1");
  check("what's new with no upper end", changesSince(five, 3, null).map((c) => c.version).join() === "5,4" && changesSince(null, 1, 2).length === 0);
  const today = new Date(2026, 11, 4);
  check("a note's date in this year: '4 dec'", changeDate("2026-12-04", today) === "4 dec" && changeDate("2026-01-31", today) === "31 jan");
  check("a note's date in another year: '4 dec 2025'", changeDate("2025-12-04", today) === "4 dec 2025");
  check("a note with no date or a bad one says nothing", [null, undefined, "", "2026-02-30", "4 dec", 20261204].every((d) => changeDate(d, today) === ""));

  // a pack's manual: a Markdown file in its repository, read into a tree of blocks and runs the page draws as text
  const J = (v) => JSON.stringify(v);
  const T = (text) => ({ t: "text", text }), K = (text) => ({ t: "key", text }), N = (knob, text) => ({ t: "knob", knob, text });
  check("the manual's limits", MANUAL_LARGEST === 65536 && MANUAL_CARDS_MOST === 24 && MANUAL_BLOCKS_MOST === 400 && MANUAL_PICTURES_MOST === 12 &&
    MANUAL_PICTURE_LARGEST === 300 * 1024 && MANUAL_PICTURE_SIDE_MOST === 1600 && MANUAL_TABLE_COLUMNS_MOST === 4 && MANUAL_TABLE_ROWS_MOST === 40);
  const manualText = [
    "# FX train", "", "Eight effects in a row. **Bold**, __bold__, *it* and _it_.", "", '![the train](manual/train.png "a title")', "",
    "## Play it", "", "`shift` + `T4`, then turn `blue`", "",
    "- `blue`: the first effect", "- `Ochre` - the second", "- `gray` the third", "- `red`: the fourth", "",
    "1. Press `shift`.", "2) Turn the knob", "   further on.", "   - an indented item", "",
    "- one", "* two", "  goes on", "", "> A tip", "> on two lines.", "", "### Smaller ##", "",
    "| key | does |", "|:---|---:|", "| `T1` | plays \\| stops |", "| a |", "",
    "```js", "  mono **text**", "```", "", "---",
    "See [the site](https://example.com/a) or [bad](javascript:alert(1)) and \\*not italic\\* my_file_name.",
    "## Second", "text",
  ].join("\r\n");
  const tree = readManual(manualText, "fx train/manual.md"), play = tree.cards[0].blocks;
  check("a manual's title, lead and cards", tree.title === "FX train" && tree.cards.map((c) => c.title).join() === "Play it,Second" && J(tree.cards[1].blocks) === J([{ kind: "p", runs: [T("text")] }]), J(tree));
  check("a paragraph: bold and italic, both marks", J(tree.lead[0]) === J({ kind: "p", runs: [T("Eight effects in a row. "), { t: "b", text: "Bold" }, T(", "), { t: "b", text: "bold" }, T(", "),
    { t: "i", text: "it" }, T(" and "), { t: "i", text: "it" }, T(".")] }), J(tree.lead[0]));
  check("a picture resolves against the manual's folder, its title left out", J(tree.lead[1]) === J({ kind: "pic", path: "fx train/manual/train.png", alt: "the train" }) &&
    J(tree.pictures) === J(["fx train/manual/train.png"]));
  check("a keys line", J(play[0]) === J({ kind: "keys", runs: [K("shift"), T(" + "), K("T4"), T(", then turn "), N("blue", "blue")] }), J(play[0]));
  check("a knobs legend: gray is grey, red is orange, the joiner after the knob left out", J(play[1]) === J({ kind: "knobs", rows: [
    { knob: "blue", runs: [T("the first effect")] }, { knob: "ochre", runs: [T("the second")] }, { knob: "grey", runs: [T("the third")] }, { knob: "orange", runs: [T("the fourth")] }] }), J(play[1]));
  check("numbered steps, a continued item joined, an indented item one of the same list", J(play[2]) === J({ kind: "steps", items: [[T("Press "), K("shift"), T(".")],
    [T("Turn the knob further on.")], [T("an indented item")]] }), J(play[2]));
  check("a list of - and *, a continued item joined", J(play[3]) === J({ kind: "list", items: [[T("one")], [T("two goes on")]] }), J(play[3]));
  check("a note of two lines", J(play[4]) === J({ kind: "note", runs: [T("A tip on two lines.")] }), J(play[4]));
  check("a sub heading, its closing marks left out", J(play[5]) === J({ kind: "sub", text: "Smaller" }), J(play[5]));
  check("a table: an escaped bar kept in its cell, a short row filled", J(play[6]) === J({ kind: "table", head: [[T("key")], [T("does")]], rows: [[[K("T1")], [T("plays | stops")]], [[T("a")], []]] }), J(play[6]));
  check("a fenced block is plain text in a mono box", J(play[7]) === J({ kind: "code", text: "  mono **text**" }), J(play[7]));
  check("a rule is left out; a link only to https, an escaped mark plain, a word's underscores plain", play.length === 9 &&
    J(play[8]) === J({ kind: "p", runs: [T("See "), { t: "link", text: "the site", href: "https://example.com/a" }, T(" or bad and *not italic* my_file_name.")] }), J(play[8]));
  check("a file with no ## heading is one lead", J(readManual("Just text.\n\n- a")) === J({ title: null, lead: [{ kind: "p", runs: [T("Just text.")] }, { kind: "list", items: [[T("a")]] }], cards: [], pictures: [] }));
  const none = J({ title: null, lead: [], cards: [], pictures: [] });
  check("an empty manual, a manual of #, of spaces, or no text at all is empty", [readManual(""), readManual("#"), readManual("  \n\n "), readManual(undefined), readManual(42)].every((t) => J(t) === none));
  check("an unclosed fence runs to the end", J(readManual("a\n```\nb\n`c")) === J({ title: null, lead: [{ kind: "p", runs: [T("a")] }, { kind: "code", text: "b\n`c" }], cards: [], pictures: [] }));
  check("an unclosed backtick is plain", J(readManual("press `shift").lead) === J([{ kind: "p", runs: [T("press `shift")] }]));
  check("HTML is plain text; control characters dropped, a tab a space", J(readManual("<b>hi</b> <script>x</script>\u0000a\u0001b\tc").lead) ===
    J([{ kind: "p", runs: [T("<b>hi</b> <script>x</script>ab c")] }]));
  check("a link that is not https is its text alone", [ "[x](javascript:alert(1))", "[x](http://a.b/c)", "[x](https://a b)", "[x](https://a.b/" + "c".repeat(300) + ")", "[x](data:text/html,1)"]
    .every((t) => J(readManual(t).lead) === J([{ kind: "p", runs: [T("x")] }])));
  check("nested brackets in a link's text are kept plain", J(readManual("[[[a]]](https://x.y/z)").lead) === J([{ kind: "p", runs: [{ t: "link", text: "[[a]]", href: "https://x.y/z" }] }]));
  check("an inline picture is its alt text, never a link", J(readManual("see ![x](https://evil/x.png) here").lead) === J([{ kind: "p", runs: [T("see x here")] }]));
  check("rows with no separator are a paragraph", J(readManual("| a | b |\n| c | d |").lead) === J([{ kind: "p", runs: [T("| a | b | | c | d |")] }]));
  check("a picture that leaves the repository or names another site has no path", ["![x](../../etc.png)", "![x](https://evil/x.png)", "![x](/x.png)", "![x](./x.png)",
    "![x](a//x.png)", "![x](x.jpg)", "![x](a%20b.png)", "![x](" + "a".repeat(197) + ".png)"].every((t) => { const r = readManual(t, "m/manual.md"); return J(r.lead) === J([{ kind: "pic", path: null, alt: "x" }]) && r.pictures.length === 0; }));
  check("a picture with no manual path resolves at the top", readManual("![x](a/b.PNG)").pictures.join() === "a/b.PNG" && readManual("![x](b.png)", "manual.md").pictures.join() === "b.png");
  const thirteen = readManual(Array.from({ length: 14 }, (_, n) => "![p" + n + "](p" + (n === 13 ? 0 : n) + ".png)").join("\n\n"));
  check("twelve pictures at most, each once; one past them keeps its alt", thirteen.pictures.length === 12 && thirteen.lead[12].path === null && thirteen.lead[12].alt === "p12" &&
    thirteen.lead[13].path === "p0.png", J(thirteen.pictures));
  const long = readManual("## " + "t".repeat(100) + "\n### " + "s".repeat(100) + "\n![" + "a".repeat(200) + "](x.png)");
  check("a card title and a sub at 80 characters, an alt at 160", long.cards[0].title.length === 80 && long.cards[0].blocks[0].text.length === 80 && long.cards[0].blocks[1].alt.length === 160);
  const cards = readManual(Array.from({ length: 30 }, (_, n) => "## c" + n + "\ntext " + n).join("\n"));
  check("24 cards at most, the text after the 24th card left out", cards.cards.length === 24 && J(cards.cards[23].blocks) === J([{ kind: "p", runs: [T("text 23")] }]));
  const manyBlocks = readManual(Array.from({ length: 500 }, (_, n) => "p" + n).join("\n\n") + "\n## late\nx");
  check("400 blocks at most", manyBlocks.lead.length === 400 && manyBlocks.cards[0].blocks.length === 0);
  const wide = readManual("|a|b|c|d|e|\n|-|-|-|-|-|\n" + Array.from({ length: 45 }, () => "|1|2|3|4|5|").join("\n")).lead[0];
  check("a table: 4 columns and 40 rows at most", wide.kind === "table" && wide.head.length === 4 && wide.rows.length === 40 && wide.rows.every((r) => r.length === 4));
  check("a list whose items do not all begin with a knob is a list", readManual("- `blue` one\n- two").lead[0].kind === "list" && readManual("1. `blue` one").lead[0].kind === "steps");
  check("a paragraph with other words is no keys line", readManual("press `shift` to play").lead[0].kind === "p" && readManual("**hold** `shift`").lead[0].kind === "p" &&
    readManual("Hold `shift`, then `T1` / `T2` or tap `red`").lead[0].kind === "keys");
  const hostile = ["x".repeat(70000), "*a ".repeat(30000), "[".repeat(60000), "`".repeat(60000) + "x", "_a ".repeat(30000), "![".repeat(30000), "[a](".repeat(20000),
    "**a ".repeat(20000), "|".repeat(60000) + "\n|-|", "- ".repeat(30000), "> ".repeat(30000), "#".repeat(60000), "\\".repeat(60000)];
  const readStart = Date.now();
  check("hostile texts are read, never thrown on", hostile.every((t) => { const r = readManual(t); return r && Array.isArray(r.lead) && Array.isArray(r.cards); }));
  check("hostile texts are read in time linear in their length", Date.now() - readStart < 1500, (Date.now() - readStart) + " ms");
  check("a long line is one paragraph", readManual("x".repeat(70000)).lead[0].runs[0].text.length === 70000);

  // where a manual comes from: a listed entry's path, read at the head of its branch or of its default branch
  const manualed = followed({ follow: "dev-1.x", manual: { path: "fx train/manual.md" } });
  const pinnedManual = entry("one", { manual: { path: "docs/Manual.MD" } });
  check("a followed entry's manual: a path on its branch", manualPath(manualed) === "fx train/manual.md" &&
    manualLink(manualed) === RAW + "someone/veff/refs/heads/dev-1.x/fx%20train/manual.md");
  check("a pinned entry's manual: at the head of its default branch, never its commit", manualPath(pinnedManual) === "docs/Manual.MD" &&
    manualLink(pinnedManual) === RAW + "someone/packs/HEAD/docs/Manual.MD" && !manualLink(pinnedManual).includes(COMMIT));
  check("a manual's path with other keys beside it is taken, as a notes file's", manualPath(followed({ manual: { path: "m.md", more: 1 } })) === "m.md");
  check("a manual out of form is none", [{ path: "../manual.md" }, { path: "manual.txt" }, { path: "a//m.md" }, { path: "./m.md" }, { path: "/m.md" }, [{ path: "m.md" }], "m.md", {},
    { path: "a".repeat(198) + ".md" }, { path: "a:b.md" }].every((m) => manualPath(followed({ manual: m })) === null) && manualPath(followed()) === null);
  check("the base's entry and a reserved one have no manual", manualPath({ ...baseNoted, manual: { path: "m.md" } }) === null &&
    manualPath({ ...entry("one", { manual: { path: "m.md" } }), status: "reserved" }) === null);
  throws("a manual's link needs one in form", () => manualLink(followed()), /^veff: no manual in form$/);
  // what the page downloads a manual with ends by itself: the browser's fetch, asked as any other, with a signal of its
  // own (its timer a made-up one here, for a real one keeps this program waiting)
  const asBefore = globalThis.fetch, timeout = AbortSignal.timeout, asked = [], ends = [], signal = new AbortController().signal;
  AbortSignal.timeout = (ms) => { ends.push(ms); return signal; };
  globalThis.fetch = async (url, options) => { asked.push([url, options]); return answer(json("# T\n\nx"))(url, options); };
  await downloadManual(manualed, fetchInTime).finally(() => { globalThis.fetch = asBefore; AbortSignal.timeout = timeout; });
  check("a manual that never comes is given up: its download has an end", asked.length === 1 && asked[0][0] === manualLink(manualed) && asked[0][1].signal === signal && J(ends) === J([MANUAL_LATE]) &&
    asked[0][1].credentials === "omit" && asked[0][1].redirect === "error");
  const gotManual = await downloadManual(manualed, answer(json("# Train\n\n![a](manual/train.png)")));
  check("a manual is downloaded from its branch and read against its folder", gotManual.title === "Train" && J(gotManual.pictures) === J(["fx train/manual/train.png"]) &&
    answer.asked?.url === manualLink(manualed) && answer.asked?.options?.redirect === "error" && answer.asked?.options?.credentials === "omit", J(gotManual));
  for (const [what, e, get, words] of [
    ["a manual larger than the page takes is refused", manualed, answer(new Uint8Array(64 * 1024 + 1)), /more than the 65,536 the page takes for its manual/],
    ["a manual that is not UTF-8 is refused", manualed, answer(Uint8Array.from([0x23, 0xff, 0x0a])), /the manual is not UTF-8 text/],
    ["a manual the host does not give is refused", manualed, answer(json("# x"), 404), /the manual the download answered 404/],
    ["an entry with no manual downloads none", followed(), answer(json("# x")), /no manual in form/],
  ]) await downloadManual(e, get).then(() => check(what, false), (err) => check(what, words.test(err.message) && err.message.startsWith("veff: "), err.message));
  check("a manual's picture: the same repository and place as the manual", manualPictureLink(manualed, "fx train/manual/train.png") === RAW + "someone/veff/refs/heads/dev-1.x/fx%20train/manual/train.png" &&
    manualPictureLink(pinnedManual, "docs/a.png") === RAW + "someone/packs/HEAD/docs/a.png");
  for (const bad of ["../a.png", "a.jpg", "/a.png", "a//b.png", "https://evil/x.png", null, "a".repeat(197) + ".png"]) throws("a manual's picture out of form has no link: " + bad, () => manualPictureLink(manualed, bad), /no picture of its manual in form/);
  throws("a picture of no manual has no link", () => manualPictureLink(followed(), "a.png"), /no manual in form/);
  check("a manual's picture within 1600 by 1600 is taken", (await downloadManualPicture(manualed, "fx train/manual/train.png", answer(pngOf(1600, 1)))).length === 64 &&
    answer.asked?.url === RAW + "someone/veff/refs/heads/dev-1.x/fx%20train/manual/train.png" && answer.asked?.options?.redirect === "error");
  const noHeader2 = pngOf(10, 10); noHeader2[12] = 0x58;
  for (const [what, get, words] of [
    ["a manual's picture that is no PNG is refused", answer(new Uint8Array(64).fill(1)), /the manual's picture is not a PNG/],
    ["a manual's picture larger than the page takes is refused", answer(pngOf(10, 10, 300 * 1024 + 1)), /more than the 307,200 the page takes for a manual's picture/],
    ["a manual's picture with no PNG header is refused", answer(noHeader2), /no header/],
    ["a manual's picture wider than 1600 is refused", answer(pngOf(1601, 10)), /1601 by 10 pixels, not 1 to 1600 each side/],
    ["a manual's picture taller than 1600 is refused", answer(pngOf(10, 1601)), /10 by 1601 pixels/],
    ["a manual's picture of no pixels is refused", answer(pngOf(0, 10)), /0 by 10 pixels/],
    ["a manual's picture the host does not give is refused", answer(pngOf(10, 10), 404), /answered 404/],
  ]) await downloadManualPicture(manualed, "fx train/manual/train.png", get).then(() => check(what, false), (err) => check(what, words.test(err.message) && err.message.startsWith("veff: "), err.message));

  // the manual laid out for the unit: `unit` beside `path` when in form, else `path`'s, read at the same place
  const unitManualed = followed({ follow: "dev-1.x", manual: { path: "fx train/manual.md", unit: "fx train/unit/short.md" } });
  check("the unit's manual is the `unit` file when in form", unitManualPath(unitManualed) === "fx train/unit/short.md" && manualPath(unitManualed) === "fx train/manual.md" &&
    unitManualLink(unitManualed) === RAW + "someone/veff/refs/heads/dev-1.x/fx%20train/unit/short.md" && manualLink(unitManualed) === RAW + "someone/veff/refs/heads/dev-1.x/fx%20train/manual.md");
  check("with no `unit`, or one out of form, the unit's manual is the manual's", unitManualPath(manualed) === "fx train/manual.md" &&
    ["../u.md", "u.txt", "a//u.md", 5, null].every((u) => unitManualPath(followed({ manual: { path: "m.md", unit: u } })) === "m.md"));
  check("no manual, no unit's manual; the base's and a reserved entry's have none", unitManualPath(followed()) === null &&
    unitManualPath({ ...baseNoted, manual: { path: "m.md", unit: "u.md" } }) === null && unitManualPath({ ...entry("one", { manual: { path: "m.md", unit: "u.md" } }), status: "reserved" }) === null);
  throws("a unit's manual's link needs one in form", () => unitManualLink(followed()), /^veff: no manual in form$/);
  const unitText = "# Short\n\n![a](pics/a.png)\n";
  const gotUnit = await downloadUnitManual(unitManualed, answer(json(unitText)));
  check("the unit's manual is downloaded from its branch, read against its own folder, its bytes and path given",
    gotUnit.path === "fx train/unit/short.md" && J(gotUnit.tree.pictures) === J(["fx train/unit/pics/a.png"]) && new TextDecoder().decode(gotUnit.bytes) === unitText &&
    answer.asked?.url === unitManualLink(unitManualed) && answer.asked?.options?.redirect === "error" && answer.asked?.options?.credentials === "omit", J(gotUnit));
  check("with no `unit` the unit's manual is the manual's file", (await downloadUnitManual(manualed, answer(json("# M")))).path === "fx train/manual.md" && answer.asked?.url === manualLink(manualed));
  for (const [what, get, words] of [
    ["a unit's manual larger than the page takes is refused", answer(new Uint8Array(64 * 1024 + 1)), /more than the 65,536 the page takes for its manual/],
    ["a unit's manual that is not UTF-8 is refused", answer(Uint8Array.from([0x23, 0xff, 0x0a])), /the manual is not UTF-8 text/],
    ["a unit's manual the host does not give is refused", answer(json("# x"), 404), /the manual the download answered 404/],
  ]) await downloadUnitManual(unitManualed, get).then(() => check(what, false), (err) => check(what, words.test(err.message) && err.message.startsWith("veff: "), err.message));

  // the manuals of the packs on the unit as one document for paper (paper.mjs), on a made-up listing and unit
  {
    const SHA = (c) => c.repeat(64), on173 = 0x1AEB34D1;
    const listedPack = (id, category, digit, more = {}) => ({ id, author: "someone", status: "listed", categories: [category], description: "made up: " + id, repository: "https://github.com/someone/" + id.replace(/ /g, "-").toLowerCase(),
      commit: SHA(digit).slice(0, 40), path: id + ".pack", sha256: SHA(digit), bytes: 1000, version: 2, firmware: "1.7.3", places: 0, needs: [], folders: [], ...more });
    const manual = { manual: { path: "manual.md" } };
    const list = readListing({ categories: { tape: "tape", effects: "effects", looks: "screens and looks", tools: "tools" }, packs: [
      { id: "base", author: "open-field", status: "bundled" },
      listedPack("zebra", "tape", "1", manual), listedPack("wool", "effects", "2"), listedPack("Apple", "tape", "3", manual), listedPack("mist", "tape", "4"),
      listedPack("absent", "tape", "5", manual), listedPack("bell", "tools", "6", { ...manual, categories: ["tools", "tape"] }), listedPack("cloth", "effects", "7", manual),
    ] }, "1.7.3");
    const file = (name, digit, version = 2, isPack = true) => ({ name, size: 1000, sha256: digit && SHA(digit), isPack, headerVersion: version, headerName: name.replace(/\.pack$/, ""), headerOsId: on173 });
    const unitWith = (...files) => readRows({ listing: list, base: { sha256: SHA("b"), size: 1000, version: 85, release: "0.56" },
      unit: { hello: { baseVersion: 85, release: "0.56", osId: on173 }, files: [file("base.pack", "b", 85), ...files] } });
    const doc = paperPacks(list, unitWith(file("wool.pack", "2"), file("zebra.pack", "1"), file("my own.pack", "a", 4), file("Apple.pack", "9", 1), file("bell.pack", "6"), file("cloth.pack", "7"), file("Another.pack", null, null),
      file("mist.pack", "4"), file("too long a name for the loader.pack", null, null, false)));
    check("paper: the packs on the unit alone, by category as the listing has them, then a to z, numbered through",
      J(doc.groups.map((g) => [g.label, g.packs.map((x) => x.n + " " + x.entry.id)])) === J([["tape", ["1 Apple", "2 mist", "3 zebra"]], ["effects", ["4 cloth", "5 wool"]], ["tools", ["6 bell"]]]), J(doc.groups.map((g) => g.packs.map((x) => x.entry.id))));
    const flat = doc.groups.flatMap((g) => g.packs), at = (id) => flat.find((x) => x.entry.id === id);
    check("paper: base.pack is in no part of it, nor an unlisted file the loader leaves out", !flat.some((x) => x.entry.id === "base") && doc.others.every((o) => !/^base|too long/.test(o.name)));
    check("paper: the packs not in the listing are named after the others, a to z, with the version their file says", J(doc.others) === J([{ name: "Another", words: "" }, { name: "my own", words: "v4" }]), J(doc.others));
    check("paper: a pack's version on the unit, and the newest when it is older", at("zebra").version === "v2" && at("Apple").version === "v1, v2 is out", at("Apple").version);
    check("paper: which packs name a manual", flat.filter((x) => x.manual).map((x) => x.entry.id).join() === "Apple,zebra,cloth,bell");
    check("paper: a unit with no pack but the base has nothing in it", J(paperPacks(list, unitWith())) === J({ groups: [], others: [] }));

    // each pack's part: its manual, or a short entry
    const said = readManual("lead\n\n![a](a.png)\n\n## One\n\ntext\n\n![b](b.png)\n\n## Two\n\n![the page](c.png)\n", "manual.md");
    check("paper: a pack with a manual has its tree as it was read", paperPart(at("zebra"), said, false).tree === said);
    const none = J({ short: "", note: "no manual", failed: false });
    check("paper: a pack with no manual has a short entry, with nothing to say of it", J(paperPart(at("wool"), undefined, false)) === none);
    const lost = [paperPart(at("zebra"), new Error("made up"), false), paperPart(at("zebra"), undefined, true)];
    check("paper: a manual that could not be read is a short entry that says so, on the first page too", lost.every((x) => !x.tree && x.failed && /couldn't be read/.test(x.short) && x.note === "manual not read"), J(lost));
    check("paper: a manual with nothing in it is a short entry", J(paperPart(at("zebra"), readManual("# only a title"), false)) === none);
    const face = readManual("![the one page](a.png)", "manual.md");
    check("paper: text only, a manual that is one picture has its words, and none when it has no words", J(paperPart(at("zebra"), face, true).tree.lead) === J([{ kind: "p", runs: [{ t: "i", text: "the one page" }] }]) &&
      J(paperPart(at("zebra"), readManual("![](a.png)", "manual.md"), true)) === none, J(face));
    const bare = paperPart(at("zebra"), said, true).tree;
    check("paper: text only leaves every picture out, and a card of pictures alone keeps their words", J(bare) === J(withoutPictures(said)) && !J(bare).includes('"pic"') && bare.pictures.length === 0 && bare.lead.length === 1 &&
      J(bare.cards) === J([{ title: "One", blocks: [{ kind: "p", runs: [T("text")] }] }, { title: "Two", blocks: [{ kind: "p", runs: [{ t: "i", text: "the page" }] }] }]) && said.pictures.length === 3, J(bare));

    check("paper: what is ready, in words", paperWords(32, 11, []) === "Ready: 32 manuals, and a short entry for 11 other packs." && paperWords(1, 0, []) === "Ready: 1 manual." && paperWords(2, 1, []) === "Ready: 2 manuals, and a short entry for 1 other pack.");
    check("paper: the manuals not read are named, the first few of many", paperWords(3, 2, ["a", "b"]) === "Ready: 3 manuals, and a short entry for 2 other packs. These manuals couldn't be read just now: a, b." &&
      paperWords(3, 9, [..."abcdefgh"]).endsWith("just now: a, b, c, d, e, f and 2 more.") && /^None of the manuals could be read/.test(paperWords(0, 5, ["a"])));
    check("paper: the pictures that are missing are counted", paperWords(2, 0, [], 1) === "Ready: 2 manuals. 1 picture couldn't be loaded just now." &&
      paperWords(1, 1, ["a"], 7) === "Ready: 1 manual, and a short entry for 1 other pack. These manuals couldn't be read just now: a. 7 pictures couldn't be loaded just now.");

    // three real cards, 1431 and 1074 pixels high, which no page holds, and 707; five screens with a line of text, about 850;
    // and a picture that did not load
    const card = (characters, paragraphs, items, rows, pictures = []) => isLong({ characters, paragraphs, items, rows, pictures });
    check("paper: which cards are longer than a page", card(2752, 7, 9, 5, [[960, 448]]) && card(871, 2, 0, 21) && !card(1068, 3, 10, 0, [[960, 448]]) && !card(100, 2, 0, 0, Array(5).fill([480, 224])) && !card(0, 0, 0, 0, [[0, 0]]));

    // the downloads: a few at a time, one that fails stopping nothing, none begun once the panel is closed
    const trees = new Map(), steps = [];
    let running = 0, most = 0;
    await inTurns([1, 2, 3, 4, 5], async (n) => { most = Math.max(most, ++running); await null; running--; if (n === 2) throw new Error("made up: no answer"); trees.set(n, "read"); }, { atOnce: 2, onStep: (n) => steps.push(n) });
    check("paper: a manual that fails stops no other, and each is counted once it has ended", [...trees.keys()].sort().join() === "1,3,4,5" && steps.join() === "1,2,3,4,5" && most === 2, steps.join() + " " + most);
    let begun = 0, open = true;
    await inTurns([1, 2, 3, 4], async () => { begun++; open = false; }, { atOnce: 1, alive: () => open });
    await inTurns([], () => { begun = 9; });
    check("paper: nothing more is asked for once it is closed", begun === 1, String(begun));
    const late = await atMost(new Promise(() => {}), 20).then(() => "came", (e) => e.message), kept = [await atMost(Promise.resolve("came"), 1000), await atMost(Promise.reject(new Error("refused")), 1000).catch((e) => e.message)];
    check("paper: a download that never answers is an error after a while, any other as it is", late === "it did not come in 0.02 seconds" && J(kept) === J(["came", "refused"]), late + " " + kept);
    check("paper: the day, in words and in the PDF's name", J(paperDay(new Date(2026, 0, 5))) === J({ words: "5 jan 2026", file: "open-field manuals 2026-01-05" }));
  }

  // the page shows a pack's picture: its image is loaded at once (Chromium never loads a lazy image outside the page),
  // and a pack with none shows the one parcel, no drawing per category
  const pageText = readFileSync(join(here, "index.html"), "utf8");
  check("the page's picture is not loaded lazily, and it keeps no drawing per category", !pageText.includes('loading: "lazy"') && !/\bPICS\b/.test(pageText));
  // the note under the packs is drawn from whether the page's files have come: null until the install's script hands them over
  check("the page's note under the packs tells a listing still being read from none",
    pageText.includes("listingNote(files !== null, listing)") && /let files = null\b/.test(pageText) && !pageText.includes(LISTING_MISSING));
  // and the files always come: every hand-over is kept in window.openFieldFiles too, so the packs' script takes them
  // however late it starts (a failure before the install's script first waits fires its event before anyone listens)
  const handOvers = pageText.match(/dispatchEvent\(new CustomEvent\("open-field-files"[^)]*\)\)/g) || [];
  const keptFiles = pageText.match(/window\.openFieldFiles = \{[^}]*\};\s*window\.dispatchEvent\(new CustomEvent\("open-field-files", \{ detail: window\.openFieldFiles \}\)\)/g) || [];
  check("every hand-over of the page's files, a failed load's too, is kept for the packs' script right before it goes",
    handOvers.length >= 2 && keptFiles.length === handOvers.length, handOvers.join(" | "));

  // the bootloader: every verdict names one the model knows, and none is assumed
  check("a version with +0 is the model's", bootloaderVersion("1000.2.0+0") === "1000.2.0" && bootloaderVersion("1000.1.1+0") === "1000.1.1" &&
    bootloaderVersion("1000.2.0") === "1000.2.0" && bootloaderVersion("1000.1.1") === "1000.1.1");
  const few = analyzeListing(volume(), BL).counts;
  for (const [what, given] of [["no bootloader", undefined], ["a null bootloader", null], ["an unknown bootloader", "1000.3.0"], ["a bootloader with another build number", "1000.2.0+1"],
    ["an empty bootloader", ""], ["a name every object has", "constructor"]]) {
    const options = given === undefined ? {} : { bootloader: given };
    throws("the placement refuses " + what, () => placement(few, options), /knows the bootloaders/);
    throws("the pad search refuses " + what, () => recommendPad(few, options), /knows the bootloaders/);
    throws("the mount's end refuses " + what, () => mountEndFor(10, 3, options), /knows the bootloaders/);
    throws("the listing's verdict refuses " + what, () => analyzeListing(volume(), options), /knows the bootloaders/);
    throws("a plan refuses " + what, () => makePlan({ run: "r", listing: volume(), image, bootloader: given }), /knows the bootloaders/);
    const untouched = listed("bl-x");
    await prepare(untouched, { build: stand, base, bootloader: given }).then(() => check("prepare refuses " + what, false),
      (e) => check("prepare refuses " + what + ", and writes nothing", /knows the bootloaders/.test(e.message) && untouched.writes.length === 0, e.message));
  }
  check("a plan for 1000.1.1 records it", r1.plan.bootloader === "1000.1.1");
  const on2 = listed("bl-2");
  const { plan: plan2 } = await prepare(on2, { build: stand, base, bootloader: "1000.2.0+0" });
  check("the plan records the bootloader, in the model's form", plan2.bootloader === "1000.2.0" && JSON.parse(new TextDecoder().decode(on2.store.get(NAMES.plan))).bootloader === "1000.2.0");
  check("a plan for 1000.2.0 lands by its profile", analyzeListing(plan2.expected, { bootloader: "1000.2.0" }).current.pass && checkAfter(plan2, plan2.expected).ok);
  // the check after uses the plan's bootloader: judged for the other one, a listing that lands stands 8 modulo 32 off
  const as1 = checkAfter({ ...plan2, bootloader: "1000.1.1" }, plan2.expected);
  check("the check after uses the plan's bootloader", !as1.ok && as1.analysis.current.perRest.every((r) => r.mod === 24), JSON.stringify(as1.analysis?.current.perRest));
  const as2 = checkAfter({ ...r1.plan, bootloader: "1000.2.0" }, r1.plan.expected);
  check("and the other way round", !as2.ok && as2.analysis.current.perRest.every((r) => r.mod === 8), JSON.stringify(as2.analysis?.current.perRest));
  const { bootloader: _gone, ...noBl } = plan2;
  const c4 = checkAfter(noBl, plan2.expected);
  check("a plan that names no bootloader is not checked, with a line that says so", !c4.ok && c4.lines.length === 1 && /cannot be checked.*none/.test(c4.lines[0]), c4.lines.join("; "));
  check("a plan that names an unknown bootloader is not checked", !checkAfter({ ...plan2, bootloader: "1000.3.0" }, plan2.expected).ok);
  // the folder's check, with the unit's bootloader and without it
  await on2.writeText(NAMES.after, JSON.stringify(plan2.expected));
  check("the folder's check with no bootloader given uses the plan's", (await checkFolder(on2)).ok);
  check("the folder's check passes for the plan's bootloader, with or without +0",
    (await checkFolder(on2, { bootloader: "1000.2.0" })).ok && (await checkFolder(on2, { bootloader: "1000.2.0+0" })).ok);
  const c5 = await checkFolder(on2, { bootloader: "1000.1.1+0" });
  check("the folder's check refuses another bootloader, with a line that says so", !c5.ok && c5.lines.length === 1 && /1000\.2\.0.*1000\.1\.1/.test(c5.lines[0]), c5.lines.join("; "));
  const c6 = await checkFolder(on2, { bootloader: "1000.3.0" });
  check("the folder's check refuses a bootloader the model does not know", !c6.ok && /knows the bootloaders/.test(c6.lines[0]), c6.lines.join("; "));
  await on2.writeText(NAMES.plan, JSON.stringify(noBl));
  check("the folder's check refuses a plan with no bootloader", !(await checkFolder(on2)).ok && !(await checkFolder(on2, { bootloader: "1000.2.0" })).ok);
  // A write on 1000.2.0 (2026-11-20, it landed): its disk, with os.ldr and base.pack as the plan put
  // them, counted 541 records and 2547 index nodes before the pad. Only these counts are kept here.
  const landed = { records: 541, nodes: 2547, recordBatches: 6, nodeBatches: 26 };
  const landedPad = recommendPad(landed, { bootloader: "1000.2.0" });
  check("the counts of a write on 1000.2.0 get its pad, 14,400,000 bytes", landedPad?.bytes === 14_400_000, String(landedPad?.bytes));
  check("on 1000.1.1 that disk lands with no pad", placement(landed, BL).pass && !placement(landed, { bootloader: "1000.2.0" }).pass);
  // the two profiles differ in the heap's base alone, so a buffer of 1000.2.0's stands 0x60c8 above 1000.1.1's
  let cases = 0, off = 0;
  for (let nodeBatches = 0; nodeBatches <= 400; nodeBatches += 7) {
    for (let recordBatches = 1; recordBatches <= 60; recordBatches += 3) {
      for (const rest of SEEN_RESTS) {
        const end1 = mountEndFor(nodeBatches, recordBatches, { ...BL, rest });
        const end2 = mountEndFor(nodeBatches, recordBatches, { bootloader: "1000.2.0", rest });
        for (const withComputer of [true, false]) {
          cases++;
          if (plainBuffer(end2, withComputer) - plainBuffer(end1, withComputer) !== 0x60c8) off++;
        }
      }
    }
  }
  check("on 1000.2.0 every buffer stands 0x60c8 above 1000.1.1's", cases === 58 * 20 * 2 * 2 && off === 0, off + " of " + cases + " cases differ");

  // what a Mac's Finder leaves in the packs folder is no pack
  const oldLfo = new Uint8Array(375418).fill(13);
  const mac = listed("mac-1", { [NAMES.packs + "/._lfo.pack"]: new Uint8Array(4096), [NAMES.packs + "/._base.pack"]: new Uint8Array(4096),
    [NAMES.packs + "/.hidden.PACK"]: new Uint8Array(10), [NAMES.packs + "/.DS_Store"]: new Uint8Array(6148), [NAMES.packs + "/lfo.pack"]: oldLfo });
  check("a file whose name begins with ._ is no pack, and any other dot's is, as on Windows", (await packNames(mac)).join("|") === ".hidden.PACK|lfo.pack");
  const m1 = await prepare(mac, { ...BL, build: stand, base });
  check("no ._ file gets into the plan or takes a pack's place", m1.plan.packs.map((p) => p.name).join("|") === "base.pack" && m1.base.state === "added" &&
    m1.left.join("|") === ".hidden.PACK|lfo.pack" && !m1.plan.expected.some((r) => r.path.startsWith("user/pk/._")) && !mac.writes.some((w) => /(^|\/)\._/.test(w)),
    mac.writes.join(", ") + "; left: " + m1.left.join("|"));

  const helperGone = memoryFolder({});
  await prepare(helperGone, { ...BL, build: async () => ({ image: fakeImage }) }).then(() => check("no helper, no plan", false), (e) => check("no helper, no plan", /written nothing/.test(e.message), e.message));
  const notWaiting = memoryFolder({ [NAMES.helper]: JSON.stringify({ run: "x", state: "ready" }) });
  await prepare(notWaiting, { ...BL, build: async () => ({ image: fakeImage }) }).then(() => check("a helper that does not wait gets no plan", false),
    (e) => check("a helper that does not wait gets no plan", /not waiting/.test(e.message), e.message));

  await likesChecks();
}

// Betas (catalog.mjs; docs/catalog.md, "A beta"), with made-up entries on a host of the test's own: a pack still being
// worked on (`stage`) resolved as a followed entry, offered, kept out of every stable view and read with its notes; a
// stable pack's beta line resolved beside its entry with its files and notes from its branch, dropped without a word
// when not ahead, dropped and named when refused; the beta tab's order, its quiet ones, its words, its link, a report.
async function betaChecks({ COMMIT, data, entry, followed }) {
  const base = { id: "base", author: "open-field", status: "bundled", categories: ["tools"], description: "The base.", path: "builder/base.pack", firmware: "1.7.3", offers_level: 5 };
  const notes = (list) => new TextEncoder().encode(JSON.stringify({ changes: list.map(([version, date]) => ({ version, ...(date ? { date } : {}), items: ["Build " + version + "."] })) }));
  const bank = (n) => new Uint8Array(20).fill(n);
  const at = (repo, branch, path) => RAW + "someone/" + repo + "/refs/heads/" + branch + "/" + path;
  const served = new Map([
    [at("grain", "beta", "grain.pack"), packFile({ name: "grain", version: 4 })], [at("grain", "beta", "changes.json"), notes([[5, "2026-12-07"], [4, "2026-12-05"], [3, null]])],
    [at("drift", "next", "drift.pack"), packFile({ name: "drift", version: 2 })], [at("drift", "next", "bank.msb"), bank(7)], [at("drift", "next", "changes.json"), notes([[2, "2026-12-06"], [1, "2026-11-01"]])],
    [at("still", "next", "still.pack"), packFile({ name: "still", version: 1 })], [at("still", "next", "bank.msb"), bank(8)],
    [at("wrong", "next", "wrong.pack"), packFile({ name: "other", version: 5 })],
    [at("nofile", "next", "nofile.pack"), packFile({ name: "nofile", version: 2 })],
    [at("flow", "main", "flow.pack"), packFile({ name: "flow", version: 3 })], [at("flow", "next", "flow.pack"), packFile({ name: "flow", version: 4 })],
    [at("flat", "main", "flat.pack"), packFile({ name: "flat", version: 3 })], [at("flat", "next", "flat.pack"), packFile({ name: "flat", version: 3 })],
    [at("same", "main", "same.pack"), packFile({ name: "same", version: 2 })], [at("quiet", "dev", "quiet.pack"), packFile({ name: "quiet", version: 2 })],
  ]);
  const calls = [];
  const host = async (url, options) => { calls.push(url); const b = served.get(url); return { ok: !!b, status: b ? 200 : 404, arrayBuffer: async () => (b ? b.buffer.slice(b.byteOffset, b.byteOffset + b.length) : new ArrayBuffer(0)) }; };
  const folders = [{ name: "notes", place: "notes" }], needs = ["base", "helper"];
  const pinned = (id, more = {}) => entry(id, { repository: "https://github.com/someone/" + id, path: id + ".pack", needs, folders, ...more });
  const stage = (id, more = {}) => followed({ id, repository: "https://github.com/someone/" + id, path: id + ".pack", follow: "beta", stage: "beta", version: 1, ...more });
  const bankFile = { path: "bank.msb", sha256: "b".repeat(64), bytes: 10, to: "notes/bank.msb" };
  const withBetas = { ...data, listed: { grain: "2026-12-01", drift: "2026-11-01" }, packs: [base, entry("one"),
    stage("grain", { description: "A granular engine.", changes: { path: "changes.json" }, report: "https://example.org/grain/tell" }),
    pinned("drift", { files: [bankFile], changes: { path: "changes.json" }, beta: { follow: "next" } }),
    pinned("still", { version: 2, files: [bankFile], beta: { follow: "next" } }),
    pinned("wrong", { beta: { follow: "next" } }), pinned("nofile", { files: [bankFile], beta: { follow: "next" } }),
    pinned("shape", { beta: { follow: "next", note: "x" } }),
    followed({ id: "flow", repository: "https://github.com/someone/flow", path: "flow.pack", beta: { follow: "next" } }),
    followed({ id: "flat", repository: "https://github.com/someone/flat", path: "flat.pack", beta: { follow: "next" } }),
    followed({ id: "same", repository: "https://github.com/someone/same", path: "same.pack", beta: { follow: "main" } }),
    stage("quiet", { follow: "dev", changes: { path: "missing.json" } })] };
  const got = await resolveFollowed(withBetas, "1.7.3", host);
  const p = got.problems;
  check("betas at load: the refused beta lines and a notes file that can't be had are named, a line not ahead is not", p.length === 5 &&
    p.includes("wrong: its beta file on someone's branch next is refused: its name is \"other\", the listing's id is \"wrong\"") &&
    p.some((x) => /^nofile: its file bank\.msb .*404.* \(from the beta's branch next\), the beta left out$/.test(x)) &&
    p.includes("shape: its beta names other fields than follow and path, the beta left out") &&
    p.includes("same: its beta follows the branch the entry follows, the beta left out") &&
    p.some((x) => /^quiet: the notes file .*404.*, so its last build day isn't known$/.test(x)) && !p.some((x) => x.startsWith("still")), p.join(" | "));
  const listing = readListing(got.data, "1.7.3");
  const grain = listing.offered.get("grain"), drift = listing.offered.get("drift");
  check("a stage entry is resolved as a followed entry and offered", !!grain && grain.followed === true && grain.version === 4 && isStage(grain) && isBeta(grain) && !isStage(drift));
  check("a stage entry is in no stable view: not in the categories, not among the stable entries, no day of listing; among staged alone",
    !listing.categories.some((c) => c.entries.includes(grain)) && !listing.stable.includes(grain) && listing.staged.length === 2 && listing.staged[0] === grain &&
    !("listed" in grain) && drift.listed === "2026-11-01" && listing.stable.length === listing.offered.size - 2,
    listing.staged.map((e) => e.id).join());
  check("a stage entry's notes are read at load from its branch, up to its file's version", JSON.stringify(grain.notes.map((c) => [c.version, c.date])) === '[[4,"2026-12-05"],[3,null]]' &&
    calls.includes(at("grain", "beta", "changes.json")), JSON.stringify(grain.notes));
  const line = drift.beta;
  check("a beta line taken: the beta's version, SHA-256, size and bytes, from its branch", isBeta(drift) && line.version === 2 && line.follow === "next" && line.followed === true &&
    line.kept instanceof Uint8Array && line.bytes === line.kept.length && line.sha256 === (await sha256(served.get(at("drift", "next", "drift.pack")))) && rawLink(line) === at("drift", "next", "drift.pack"));
  check("its files with it, read from the beta's branch at the same path and place", line.files.length === 1 && line.files[0].to === "notes/bank.msb" && line.files[0].bytes === 20 &&
    line.files[0].sha256 === (await sha256(bank(7))) && line.files[0].kept instanceof Uint8Array && drift.files[0].sha256 === "b".repeat(64), JSON.stringify(line.files.map((f) => ({ ...f, kept: undefined }))));
  check("its notes read from its branch, up to the beta's version; the stable entry's own left as they are", JSON.stringify(line.notes.map((c) => c.version)) === "[2,1]" &&
    calls.includes(at("drift", "next", "changes.json")) && !("notes" in drift), JSON.stringify(line.notes));
  const before = calls.length;
  const sent = await download(line, host), file = await downloadFile(line, line.files[0], host);
  check("the beta line goes on with the bytes checked at load, its file too, with no second download", calls.length === before && sent.sha256 === line.sha256 && sent.name === "drift.pack" &&
    file.sha256 === line.files[0].sha256 && file.from === at("drift", "next", "bank.msb"));
  check("a beta line not ahead of the stable version is dropped without a word, its files never asked for", !("beta" in listing.offered.get("still")) && !calls.includes(at("still", "next", "bank.msb")));
  check("a beta line refused is dropped, the stable entry still offered", ["wrong", "nofile", "shape", "same"].every((id) => listing.offered.has(id) && !("beta" in listing.offered.get(id))));
  check("a beta line dropped at load, ahead or not: the pack marked with its branch, so that a beta on the unit is kept as it is",
    ["still", "wrong", "nofile", "flat"].every((id) => listing.offered.get(id).betaOff === "next") && listing.offered.get("shape").betaOff === "next" && listing.offered.get("same").betaOff === "main" &&
    !("betaOff" in drift) && !("betaOff" in listing.offered.get("one")) && got.data.packs.find((e) => e.id === "still").beta.dropped === true && withBetas.packs.find((e) => e.id === "still").beta.dropped === undefined);
  check("a followed entry's beta is held to its followed file's version, not the listing's", listing.offered.get("flow").beta?.version === 4 && listing.offered.get("flow").version === 3 &&
    !("beta" in listing.offered.get("flat")));
  check("a stage entry whose notes file is missing: no notes ([], quiet, not 'late'), so it has no build day, and it is still offered", Array.isArray(listing.offered.get("quiet").notes) &&
    listing.offered.get("quiet").notes.length === 0 && betaDay(listing.offered.get("quiet")) === null);
  check("the page's listing names no beta problem of a line already dropped at load", !listing.problems.some((x) => /beta/.test(x)), listing.problems.join(" | "));
  const known = knownVersions(got.data, "1.7.3");
  check("a beta file is a version the page recognises, marked as the beta's", known.get(line.sha256)?.id === "drift" && known.get(line.sha256)?.version === 2 && known.get(line.sha256)?.line === "beta");
  check("the entry or beta line of a SHA-256, for its download", entryForSha(listing, line.sha256) === line && entryForSha(listing, grain.sha256) === grain && entryForSha(listing, "0".repeat(64)) === null);
  // read without the resolver, or forged in the listing: no beta line, no stage entry
  const raw = readListing(withBetas, "1.7.3");
  check("a beta block not read at load: the line is dropped and named, the stable entry offered", raw.offered.has("drift") && !("beta" in raw.offered.get("drift")) &&
    raw.problems.includes("drift: its beta file on someone's branch next was not read and checked when the page opened, the beta left out") && !raw.offered.has("grain") &&
    raw.offered.get("drift").betaOff === "next", raw.problems.join(" | "));
  check("a mark the listing gives itself is not taken", !("betaOff" in readListing({ ...data, packs: [entry("one", { betaOff: "next" })] }, "1.7.3").offered.get("one")));
  const forged = readListing({ ...data, packs: [pinned("drift", { beta: { ...line, kept: [...line.kept] } }), pinned("past", { version: 3, beta: { ...line, id: "past" } }),
    pinned("elsewhere", { beta: { ...line, id: "elsewhere", repository: "https://github.com/other/elsewhere" } })] }, "1.7.3");
  check("a beta line with kept bytes the listing gave, not above the stable version, or from another repository, is dropped and named",
    ["drift", "past", "elsewhere"].every((id) => forged.offered.has(id) && !("beta" in forged.offered.get(id)) && forged.problems.some((x) => x.startsWith(id + ": ") && x.endsWith(", the beta left out"))), forged.problems.join(" | "));
  const odd = readListing({ ...data, packs: [entry("pinstage", { stage: "beta" }), { ...grain, id: "alpha", stage: "alpha" }, { ...grain, id: "both", beta: { follow: "next" } }] }, "1.7.3");
  check("a stage entry pinned, of another stage, or with a beta line of its own is left out", odd.offered.size === 0 && ["pinstage", "alpha", "both"].every((id) => odd.problems.includes(id + ": not in form, left out")), odd.problems.join(" | "));
  const late = await resolveFollowed({ ...data, packs: [base, pinned("slowb", { beta: { follow: "next" } })] }, "1.7.3", (url) => (url.includes("/slowb/") ? new Promise(() => {}) : host(url)), 30);
  check("a beta file that does not come in time is dropped and named", late.data.packs[1].beta.dropped === true && late.problems.join() === "slowb: its beta file on someone's branch next did not come within 0.03 s, the beta left out", late.problems.join(" | "));
  // one wait for everything an entry brings, all asked for at once: its file and files, its notes, its beta's file, files and notes
  const slowly = (ms, never = () => false) => async (url, options) => (never(url) ? new Promise(() => {}) : new Promise((done) => setTimeout(() => done(host(url, options)), ms)));
  const together = { ...data, packs: [base, stage("grain", { changes: { path: "changes.json" } }), pinned("drift", { files: [bankFile], changes: { path: "changes.json" }, beta: { follow: "next" } }),
    followed({ id: "flow", repository: "https://github.com/someone/flow", path: "flow.pack", beta: { follow: "next" } })] };
  let started = Date.now();
  const fast = await resolveFollowed(together, "1.7.3", slowly(150), 400);
  const took = Date.now() - started, fastListing = readListing(fast.data, "1.7.3");
  check("each beta's file, files and notes, and a stage entry's notes, come within the entry's one wait, asked for at once", fast.problems.length === 0 && took < 390 &&
    fastListing.offered.get("grain").notes.length === 2 && fastListing.offered.get("drift").beta?.notes.length === 2 && fastListing.offered.get("drift").beta.files[0].bytes === 20 &&
    fastListing.offered.get("flow").beta?.version === 4, took + " ms; " + fast.problems.join(" | "));
  started = Date.now();
  const over = await resolveFollowed({ ...together, packs: [base, together.packs[2]] }, "1.7.3", slowly(250), 400);
  check("a beta whose file and then files take longer together than the one wait is dropped, the whole entry within that wait",
    over.data.packs[1].beta.dropped === true && over.problems.join() === "drift: its beta file on someone's branch next: its files did not come within 0.4 s, the beta left out" && Date.now() - started < 600,
    (Date.now() - started) + " ms; " + over.problems.join(" | "));
  const mute = await resolveFollowed(together, "1.7.3", slowly(0, (url) => url.endsWith("/changes.json")), 100);
  const muteListing = readListing(mute.data, "1.7.3");
  check("notes that do not come drop neither the pack nor the line: their build day is not known, and said", muteListing.offered.get("grain").notes === null &&
    muteListing.offered.get("drift").beta?.notes === null && muteListing.offered.get("drift").beta.version === 2 &&
    mute.problems.includes("grain: its notes did not come within 0.1 s, so its last build day isn't known") &&
    mute.problems.includes("drift: its beta file on someone's branch next: its notes did not come within 0.1 s, so its last build day isn't known"), mute.problems.join(" | "));
  // the beta tab: newest build first, quiet ones last (90 days, or no date), each day's by id
  const today = new Date(2026, 11, 8);
  const made = (id, date, beta = false) => {
    const n = date === undefined ? [] : date === "unread" ? null : [{ version: 2, date, release: null, items: ["x"] }];
    return beta ? { id, author: "someone", beta: { follow: "next", followed: true, kept: new Uint8Array(1), notes: n } } : { id, author: "someone", stage: "beta", follow: "dev", notes: n };
  };
  const tabListing = { offered: new Map([made("a", "2026-12-05"), made("C", "2026-12-06", true), made("b", "2026-12-06"), made("old", "2026-09-08"), made("edge", "2026-09-09", true),
    made("nodate", null), made("empty"), made("unread", "unread"), made("unknown", "unread", true), { id: "plain", author: "someone" }, { id: "untaken", beta: { follow: "next" } }].map((e) => [e.id, e])) };
  const tab = betaTab(tabListing, today);
  check("the beta tab: stage entries and beta lines, newest build first, a day's own by id; then those whose notes did not come, not quiet; then the quiet ones, those with no day last",
    BETA_QUIET_DAYS === 90 && tab.map((x) => x.entry.id).join() === "b,C,a,edge,unknown,unread,old,empty,nodate" &&
    tab.map((x) => x.quiet).join() === "false,false,false,false,false,false,true,true,true", tab.map((x) => x.entry.id + ":" + x.quiet).join());
  check("a beta's day is its newest note's date", tab[0].day === "2026-12-06" && tab.find((x) => x.entry.id === "nodate").day === null && betaDay(made("C", "2026-12-06", true)) === "2026-12-06");
  check("a beta's day in words: this year's without the year, another's with it", buildDayWords("2026-12-05", today) === "5 Dec" && buildDayWords("2025-09-02", today) === "2 Sep 2025" && buildDayWords(null, today) === "");
  const fromOf = (date) => betaFrom({ id: "grain", author: "hollowpine", follow: "beta", stage: "beta", notes: date === undefined ? [] : date === "unread" ? null : [{ version: 4, date, items: ["x"] }] }, today);
  check("a stage tile's beta row: whose branch, its day; quiet since its day; quiet with none; no day and not quiet when its notes did not come",
    fromOf("2026-12-05").text === "hollowpine's beta · 5 Dec" && !fromOf("2026-12-05").quiet && fromOf("unread").text === "hollowpine's beta" && !fromOf("unread").quiet &&
    fromOf("2026-09-02").text === "hollowpine's beta · quiet since 2 Sep" && fromOf("2026-09-02").quiet && fromOf().text === "hollowpine's beta · quiet" &&
    fromOf().tip === "This file comes straight from hollowpine's branch beta as it stands today: its new builds reach this page without a review.", fromOf("2026-09-02").text);
  check("the beta tab's strip counts it", betaCountWords(6) === "6 in beta · newest build first" && betaCountWords(0) === "none yet");
  check("a stable search counts the matches in beta: the stage entries alone", betaMatches(listing, searchWords("granular")) === 1 && betaMatches(listing, searchWords("drift")) === 0 &&
    betaMatches(listing, searchWords("someone")) === 2 && betaMatches(listing, []) === 0);
  check("a stable search's line for them", betaMatchWords(1) === "1 more match in beta: show it there" && betaMatchWords(3) === "3 more matches in beta: show them there" && betaMatchWords(0) === "");
  check("a link to a beta's tile, and back", betaHash("8 tracks") === "#beta/8%20tracks" && betaFromHash("#beta/GRAIN", listing) === "grain" && betaFromHash(betaHash("drift"), listing) === "drift" &&
    betaFromHash("#beta", listing) === "" && betaFromHash("#beta/", listing) === "" && betaFromHash("#beta/one", listing) === "" && betaFromHash("#beta/%E0", listing) === "" &&
    betaFromHash("#install", listing) === null && betaFromHash("", listing) === null);
  check("where testers report: the entry's own address, else its repository's issues", reportLink(grain) === "https://example.org/grain/tell" && reportLink(drift) === "https://github.com/someone/drift/issues" &&
    reportLink(entry("one", { report: "https://example.org/x" })) === "https://github.com/someone/packs/issues" &&
    [" https://example.org/x", "https://example.org/a b", "http://example.org/x", "https://example.org/" + "x".repeat(281)].every((r) => reportLink({ ...grain, report: r }) === "https://github.com/someone/grain/issues") &&
    reportLink({ ...grain, report: "https://example.org/" + "x".repeat(280) }).length === 300);
}

// Bundles (catalog.mjs): a named list of packs offered in one press, read from the listing; the links to one, to one's
// own bundle shared as "#try/...", the orders of the packs, and the words to share or suggest one. Made-up packs.
function bundleChecks({ data, entry, followed }) {
  const plain = readListing(data, "1.7.3");
  check("a listing without bundles: none, and no problem more", Array.isArray(plain.bundles) && plain.bundles.length === 0 && plain.problems.length === 2);
  check("bundles that are not a list: none, one problem", readListing({ ...data, bundles: { a: 1 } }, "1.7.3").problems.includes("the bundles are not a list, left out") &&
    readListing({ ...data, bundles: { a: 1 } }, "1.7.3").bundles.length === 0);
  check("the bundle limits", BUNDLE_NAME_MOST === 24 && BUNDLE_PACKS_MOST === 32);
  // a pack still being worked on, its file taken at load (made up)
  const wip = followed({ id: "wip", path: "wip.pack", follow: "beta", stage: "beta", followed: true, kept: new Uint8Array(4), sha256: "c".repeat(64), bytes: 4 });
  const packs = [...data.packs.filter((e) => e.id !== "One" && e.id !== "bad/id"), entry("three"), wip];
  const bundles = [
    { id: "Starter Kit", description: "Two to begin.", packs: ["ONE", "two", "old", "gone", "wip"], tip: "Press shift.", standin: "two", picture: "starter-kit.svg" },
    { id: "plain", description: "No extras.", packs: ["three", "faust", "old"], standin: "old" },
    { id: "lonely", description: "One left.", packs: ["one", "old"] },
    { id: "starter kit", description: "Again.", packs: ["one", "two"] },
    { id: "bad/name", description: "x", packs: ["one", "two"] },
    { id: "short", description: "x", packs: ["one"] },
    { id: "long", description: "x".repeat(141), packs: ["one", "two"] },
    { id: "pic", description: "x", packs: ["one", "two"], picture: "Pic.svg" },
    { id: "pixels", description: "x", packs: ["one", "two"], picture: "pic.png" },
    { id: "stand", description: "x", packs: ["one", "two"], standin: "three" },
    { id: "tip", description: "x", packs: ["one", "two"], tip: "x".repeat(161) },
    { id: "x".repeat(25), description: "x", packs: ["one", "two"] },
    { id: "many", description: "x", packs: Array.from({ length: 33 }, (_, n) => "p" + n) },
    "not a bundle",
  ];
  const got = readListing({ ...data, packs, bundles }, "1.7.3");
  const kit = got.bundles[0], two = got.bundles[1];
  check("bundles in form are read in the listing's order, the others left out", got.bundles.map((b) => b.id).join("|") === "Starter Kit|plain", got.bundles.map((b) => b.id).join("|"));
  check("a bundle's packs: the offered stable entries themselves, found whatever the capitals, in its order", kit.packs.map((e) => e.id).join() === "one,two" &&
    kit.packs[0] === got.offered.get("one") && two.packs.map((e) => e.id).join() === "three,faust");
  check("the ids not offered now, a pack still being worked on among them, are missing", kit.missing.join() === "old,gone,wip" && got.offered.has("wip") && !kit.packs.includes(got.offered.get("wip")) &&
    two.missing.join() === "old", kit.missing.join());
  check("a bundle's tip, picture and standin, or their defaults", kit.tip === "Press shift." && kit.picture === "starter-kit.svg" && kit.standin === got.offered.get("two") &&
    two.tip === "" && two.picture === null && two.standin === got.offered.get("three") && kit.description === "Two to begin.");
  const said = got.problems.filter((p) => p.startsWith("bundle "));
  check("each bundle left out is named", ["bundle lonely: fewer than 2 of its packs are offered, left out", "bundle starter kit: named twice, left out", "bundle bad/name: not in form, left out",
    "bundle short: not in form, left out", "bundle long: not in form, left out", "bundle pic: not in form, left out", "bundle pixels: not in form, left out", "bundle stand: not in form, left out", "bundle tip: not in form, left out",
    "bundle " + "x".repeat(25) + ": not in form, left out", "bundle many: not in form, left out", "bundle (no name): not in form, left out"].every((p) => said.includes(p)) && said.length === 12, said.join(" | "));
  check("the bundle's own entries are read with the stable ones of the unit's firmware alone", readListing({ ...data, packs, bundles }, "1.7.0").bundles.length === 0);

  check("a link to a bundle, and back, whatever the capitals", bundleHash("Starter Kit") === "#bundle/Starter%20Kit" && bundleFromHash(bundleHash("Starter Kit"), got) === "Starter Kit" &&
    bundleFromHash("#bundle/STARTER%20KIT", got) === "Starter Kit" && bundleFromHash("#bundle/plain", got) === "plain");
  check("a bundle hash naming none, malformed or empty is '', any other hash null", bundleFromHash("#bundle", got) === "" && bundleFromHash("#bundle/", got) === "" &&
    bundleFromHash("#bundle/lonely", got) === "" && bundleFromHash("#bundle/%E0", got) === "" && bundleFromHash("#bundle/plain", null) === "" &&
    bundleFromHash("#beta/plain", got) === null && bundleFromHash("", got) === null && bundleFromHash(undefined, got) === null);
  check("the hash that opens making one's own bundle", MAKE_HASH === "#make");

  check("a try link: the name and ids encoded, the name trimmed, cut, 'my bundle' for none", tryHash(" my mix ", ["one", "a b"]) === "#try/my%20mix/one/a%20b" &&
    tryHash("", ["one"]) === "#try/my%20bundle/one" && tryHash("x".repeat(30), []) === "#try/" + "x".repeat(24));
  const back = tryFromHash(tryHash("My Mix", ["ONE", "two", "nowhere"]), got);
  check("a try link read back: its title, the offered packs it names, the ids skipped", back.title === "My Mix" && back.packs.map((e) => e.id).join() === "one,two" &&
    back.packs[0] === got.offered.get("one") && back.skipped.join() === "nowhere", JSON.stringify({ ...back, packs: back.packs.map((e) => e.id) }));
  check("a try link: a pack still being worked on is skipped, an id twice taken once", tryFromHash("#try/x/wip/one/One/one", got).packs.map((e) => e.id).join() === "one" &&
    tryFromHash("#try/x/wip/one/One/one", got).skipped.join() === "wip");
  const bad = tryFromHash("#try/%E0%A4/one/%ZZ/two", got);
  check("a try link with a bad percent-encoding: those parts skipped without a word, the title 'shared bundle'", bad.title === "shared bundle" && bad.packs.map((e) => e.id).join() === "one,two" &&
    bad.skipped.length === 0, JSON.stringify(bad.skipped));
  const ctl = tryFromHash("#try/" + encodeURIComponent("\u0007 Hié‮ there\n ") + "/" + encodeURIComponent("o\u0000ne") + "/" + encodeURIComponent("☃") + "/" + encodeURIComponent("x".repeat(20)), got);
  check("a try link with control characters and others: dropped, trimmed, ids cut to 15, empty ones dropped", ctl.title === "Hi there" && ctl.packs.map((e) => e.id).join() === "one" &&
    ctl.skipped.join() === "x".repeat(15) && [ctl.title, ...ctl.skipped].every((t) => typeof t === "string" && /^[\x20-\x7e]*$/.test(t)), JSON.stringify(ctl.title) + " " + ctl.skipped.join());
  const forty = tryFromHash(tryHash("big", Array.from({ length: 40 }, (_, n) => "id" + n)), got);
  check("a try link with 40 ids: 32 taken", forty.packs.length + forty.skipped.length === 32 && forty.skipped[31] === "id31");
  const renamed = readListing({ ...data, packs: [...packs, entry("new name", { formerly: "old name" })] }, "1.7.3");
  check("a try link naming a renamed pack by the id it had finds it", tryFromHash("#try/x/OLD%20NAME/new%20name", renamed).packs.map((e) => e.id).join() === "new name");
  check("a try link: none for any other hash, nothing thrown for any text", tryFromHash("#try", got) === null && tryFromHash("#bundle/x", got) === null && tryFromHash(null, got) === null &&
    tryFromHash("#try/", got).title === "shared bundle" && tryFromHash("#try/" + "%".repeat(5000) + "/" + "/".repeat(5000), null).packs.length === 0 && tryFromHash("#try/a/one", null).skipped.join() === "one");
  // the name a link carries is the name its receiver reads: cleaned as tryFromHash cleans it, never half of a character
  const sent = (name) => { try { return tryHash(name, ["one", "two"]); } catch (e) { return "thrown: " + e.message; } };
  const roundTrip = (name) => { const h = sent(name); return h.startsWith("#try/") ? tryFromHash(h, got).title : h; };
  const emoji = "a".repeat(23) + "\u{1F600}";
  check("a try link of 23 letters and an emoji: no throw, the letters alone", sent(emoji) === "#try/" + "a".repeat(23) + "/one/two" && roundTrip(emoji) === "a".repeat(23) && bundleName(emoji) === "a".repeat(23), sent(emoji));
  check("a try link of a lone surrogate: no throw, 'my bundle'", sent("\uD83D") === "#try/my%20bundle/one/two" && sent("x\uDC00y") === "#try/xy/one/two", sent("\uD83D"));
  check("a try link of an accented name: the accent dropped, as the receiver reads it", sent("Café ödl") === "#try/Caf%20dl/one/two" && roundTrip("Café ödl") === "Caf dl", roundTrip("Café ödl"));
  check("a try link's name round trip: what is sent is what is shown", ["My Mix", " spaced  out ", "x".repeat(30), "a/b%c#d?", "", "é", " " + "y".repeat(24) + " z"].every((n) => roundTrip(n) === bundleName(n)),
    ["My Mix", " spaced  out ", "x".repeat(30), "a/b%c#d?", "", "é"].map(roundTrip).join("|"));
  check("the characters a name keeps: printable ASCII alone", nameKept("aé\u{1F600}\u0007b ~") === "ab ~" && nameKept(null) === "");

  const listed = [{ id: "b", listed: "2026-11-03" }, { id: "A", listed: "2026-11-03" }, { id: "c" }, { id: "d", listed: "2026-12-01" }, { id: "e", listed: "2026-02-30" }, { id: "f", formerly: "old f", listed: "2026-10-01" }];
  const ids = (list) => list.map((e) => e.id).join();
  const likes = new Map([["b", 2], ["A", 2], ["c", 5], ["old f", 3], ["f", 99]]);
  check("the orders", ORDERS.join() === "new,liked,az");
  check("new: newest first, no day last, a day's own by id whatever its capitals", ids(inOrder(listed, "new", likes)) === "d,A,b,f,c,e", ids(inOrder(listed, "new", likes)));
  check("liked: most first by like key, ties by id, none cut off", ids(inOrder(listed, "liked", likes)) === "c,f,A,b,d,e", ids(inOrder(listed, "liked", likes)));
  check("liked with no counts, and any other order: as they came", ids(inOrder(listed, "liked", null)) === ids(listed) && ids(inOrder(listed, "other", likes)) === ids(listed));
  check("az: by id whatever its capitals, a new list each time", ids(inOrder(listed, "az", null)) === "A,b,c,d,e,f" && inOrder(listed, "az") !== listed && ids(listed) === "b,A,c,d,e,f");

  check("the words to share a bundle", shareWords("My Mix", ["one", "two"], "https://x.example/#try/My%20Mix/one/two") === "My Mix, an open-field bundle: one, two\nhttps://x.example/#try/My%20Mix/one/two");
  const form = "https://forms.example/issues/new";
  check("the link to suggest a bundle: the new-issue form's address given, filled in",
    suggestLink(form, "My Mix", ["one", "a b"], "https://x.example/#try/a") === form + "?template=bundle.yml&title=bundle%3A%20My%20Mix&name=My%20Mix&packs=one%0Aa%20b&link=https%3A%2F%2Fx.example%2F%23try%2Fa",
    suggestLink(form, "My Mix", ["one", "a b"], "https://x.example/#try/a"));
  // the page's markup carries open-field's new-issue form as the "suggest it" link's address, read at load
  check("the page's suggest link: open-field's new-issue form, opened in a new tab",
    /<a id="mkSuggest" href="https:\/\/github\.com\/LaP0573\/open-field\/issues\/new" [^>]*target="_blank" rel="noopener"/.test(readFileSync(join(here, "index.html"), "utf8")));
}

// The likes of the packs (catalog.mjs, the like counter of likes/): the counter's address, its answers read, the "liked"
// order, a button's words and its state after an answer, and the two requests, on a counter of the test's own.
async function likesChecks() {
  const site = "https://open-field-likes.someone.workers.dev";
  check("the page's like counter is open-field's deployed one or none, and with none set there are no likes",
    ["https://open-field-likes.likes-deploy.workers.dev", ""].includes(LIKES) && likesAddress("lap0573.github.io", "") === LIKES &&
    (LIKES === "" || /^https:\/\/[a-z0-9-]+\.[a-z0-9-]+\.workers\.dev$/.test(LIKES)) && likesAddress("lap0573.github.io", "", "") === "", LIKES);
  check("the like counter is LIKES when it is a workers.dev site's address over https, with no path",
    likesAddress("lap0573.github.io", "", site) === site && likesAddress("localhost", "", site) === site &&
    ["http://open-field-likes.someone.workers.dev", site + "/", site + "/likes", "https://workers.dev", "https://evil.example/.workers.dev",
      "https://a.workers.dev.evil.example", "https://A.workers.dev", "https://a.workers.dev:8443", "", null].every((set) => likesAddress("lap0573.github.io", "", set) === ""));
  check("on a page served from this computer, ?likes=http://localhost:<port> stands in for it",
    likesAddress("localhost", "?likes=http://localhost:8787") === "http://localhost:8787" && likesAddress("127.0.0.1", "?loader=1.7.3-v2&likes=http://127.0.0.1:8787") === "http://127.0.0.1:8787" &&
    likesAddress("localhost", "?likes=http://localhost:8787", site) === "http://localhost:8787");
  check("never elsewhere, and nothing but a counter on this computer",
    likesAddress("lap0573.github.io", "?likes=http://localhost:8787", "") === "" && likesAddress("lap0573.github.io", "?likes=http://localhost:8787", site) === site &&
    ["https://evil.example", "http://localhost:8787/x", "http://localhost.evil.example:8787", "http://192.168.1.2:8787", "", "javascript:alert(1)"]
      .every((asked) => likesAddress("localhost", "?likes=" + encodeURIComponent(asked), site) === ""));

  check("the counts: each pack's whole number of likes", [...readCounts({ counts: { one: 3, "fx train": 0, two: 12 } })].join("|") === "one,3|fx train,0|two,12" &&
    readCounts({ counts: {} }).size === 0);
  for (const [what, data] of [["no answer", null], ["a list", []], ["no counts", {}], ["counts that are a list", { counts: [1] }], ["counts that are null", { counts: null }],
    ["counts that are a number", { counts: 3 }], ["a count below 0", { counts: { one: -1 } }], ["a count not whole", { counts: { one: 1.5 } }],
    ["a count as text", { counts: { one: "3" } }], ["a count past the whole numbers a page can hold", { counts: { one: 2 ** 53 } }], ["a count of nothing", { counts: { one: null } }],
    ["an empty id", { counts: { "": 1 } }]]) {
    throws("counts out of form are refused: " + what, () => readCounts(data), /^not \{"counts"|^the count of /);
  }

  // a pack with a new name (made up): its likes are counted under the id it had before, its own id's none
  const renamedPack = { id: "new name", formerly: "old name", listed: "2026-12-01" };
  check("a pack's like key: the id it had before a new name, else its own", likeKey(renamedPack) === "old name" && likeKey({ id: "a" }) === "a" && likeKey({ id: "a", formerly: "" }) === "a");
  check("the liked order counts a renamed pack's likes under its former id",
    inOrder([{ id: "a" }, renamedPack], "liked", new Map([["a", 5], ["old name", 7], ["new name", 9]])).map((e) => e.id).join() === "new name,a" &&
    inOrder([renamedPack, { id: "a" }], "liked", new Map([["a", 1], ["new name", 9]])).map((e) => e.id).join() === "a,new name");

  check("a like button: the heart and the count, a full heart when liked here, the heart alone for none",
    likeWords(12, false) === "♡ 12" && likeWords(13, true) === "♥︎ 13" && likeWords(0, false) === "♡" && likeWords(0, true) === "♥︎");
  check("its title says what the counter keeps", LIKES_NOTE === "Likes are counted by open-field's like counter, which keeps a scrambled code of your network's address, never the address.");
  check("the packs liked here: a list of ids as kept, nothing for anything else", [...readLiked('["one","fx train",3,""]')].join("|") === "one|fx train" &&
    [null, "", "x[", "{}", '"one"'].every((text) => readLiked(text).size === 0));

  check("a like's answer: counted, or not with its reason, with the counter's count",
    JSON.stringify(readLikeAnswer({ id: "one", count: 4, counted: true }, "one")) === '{"count":4,"counted":true,"why":""}' &&
    JSON.stringify(readLikeAnswer({ id: "one", count: 4, counted: false, why: "already liked" }, "one")) === '{"count":4,"counted":false,"why":"already liked"}' &&
    JSON.stringify(readLikeAnswer({ id: "one", counted: false, why: "the listing cannot be read just now" }, "one")) === '{"count":null,"counted":false,"why":"the listing cannot be read just now"}' &&
    JSON.stringify(readLikeAnswer({ counted: false, why: "origin not allowed" }, "one")) === '{"count":null,"counted":false,"why":"origin not allowed"}');
  check("an answer that is not one is none: another pack's, no counted, a count out of form, counted with no count",
    [null, [], "x", {}, { id: "two", count: 1, counted: true }, { id: "one", count: 1 }, { id: "one", count: -1, counted: true }, { id: "one", count: "1", counted: false },
      { id: "one", count: 1.5, counted: true }, { id: "one", counted: true }, { id: "one", count: 1, counted: "yes" }].every((data) => readLikeAnswer(data, "one") === null));
  const was = { liked: false, count: 7 }, had = { liked: true, count: 8 };
  const after = (before, on, data) => JSON.stringify(likeAfter(before, on, readLikeAnswer(data, "one")));
  check("counted: liked as asked, the counter's count, no note", after(was, true, { id: "one", count: 8, counted: true }) === '{"liked":true,"count":8,"note":""}' &&
    after(had, false, { id: "one", count: 7, counted: true }) === '{"liked":false,"count":7,"note":""}');
  check("already counted from this network: liked, with the counter's count and its reason in words",
    after(was, true, { id: "one", count: 9, counted: false, why: "already liked" }) === '{"liked":true,"count":9,"note":"Your network\'s like of it was already counted."}');
  check("no like from this network to take back: not liked", after(had, false, { id: "one", count: 6, counted: false, why: "not liked" }) ===
    '{"liked":false,"count":6,"note":"The like counter had no like of it from your network to take back."}');
  check("too many this hour: as before, with the counter's count",
    after(was, true, { id: "one", count: 7, counted: false, why: "too many likes and unlikes from this network this hour" }) ===
    '{"liked":false,"count":7,"note":"Too many likes from your network this hour: try again later."}');
  check("a reason without a count: as before, the reason in words", after(had, false, { id: "one", counted: false, why: "the listing cannot be read just now" }) ===
    '{"liked":true,"count":8,"note":"The like counter can\'t read the list of packs just now: try again later."}');
  check("a reason the page does not know: said as the counter says it", JSON.parse(after(was, true, { counted: false, why: "storage error" })).note === "The like counter didn't count it: storage error.");
  check("an answer the page cannot read: as before", after(was, true, { count: "x" }) === '{"liked":false,"count":7,"note":"The like counter\'s answer could not be read: nothing changed."}');

  // the requests, on a counter of the test's own: what is asked, with no cookie and no redirect, and what comes back
  const asked = [];
  const counter = (status, body) => async (url, options) => { asked.push({ url, options }); return { ok: status >= 200 && status < 300, status, json: async () => (typeof body === "string" ? JSON.parse(body) : body) }; };
  const got = await likeCounts(site, counter(200, { counts: { one: 2 } }));
  check("the counts are asked of the counter's /counts, not of the browser's cache, with no cookie and no redirect", got.get("one") === 2 && asked[0].url === site + "/counts" &&
    asked[0].options.method === "GET" && asked[0].options.cache === "no-cache" && asked[0].options.credentials === "omit" && asked[0].options.redirect === "error" && asked[0].options.signal instanceof AbortSignal, JSON.stringify(asked[0]));
  const refused = async (what, run, words) => { try { await run(); check(what, false, "no error"); } catch (e) { check(what, words.test(e.message), e.message); } };
  await refused("counts answered with an error status are refused", () => likeCounts(site, counter(500, { counts: {} })), /^answered 500$/);
  await refused("counts that are no JSON are refused", () => likeCounts(site, counter(200, "<html>")), /^answered 200, not in JSON$/);
  await refused("counts out of form are refused", () => likeCounts(site, counter(200, { counts: { one: -2 } })), /^gave counts out of form \(the count of "one"/);
  await refused("a counter that cannot be reached", () => likeCounts(site, async () => { throw new TypeError("Failed to fetch"); }), /^could not be reached$/);
  const silent = (url, options) => new Promise((resolve, reject) => options.signal.addEventListener("abort", () => reject(new Error("aborted"))));
  await refused("a counter that does not answer in time", () => likeCounts(site, silent, 30), /^gave no answer in 0\.03 s$/);
  const before = asked.length;
  await refused("no request to an address that is not a like counter's", () => likeCounts("https://evil.example", counter(200, { counts: {} })), /^is not at a like counter's address$/);
  check("and nothing was asked of it", asked.length === before);
  const liked = await sendLike("http://localhost:8787", "fx train", true, counter(200, { id: "fx train", count: 3, counted: true }));
  const sent = asked[asked.length - 1];
  check("a like is sent to the counter's /like as JSON, with no cookie and no redirect", JSON.stringify(liked) === '{"count":3,"counted":true,"why":""}' &&
    sent.url === "http://localhost:8787/like" && sent.options.method === "POST" && sent.options.headers["Content-Type"] === "application/json" &&
    sent.options.body === '{"id":"fx train","on":true}' && sent.options.credentials === "omit" && sent.options.redirect === "error", JSON.stringify(sent));
  check("an answer of the counter's refusals is read whatever its status", JSON.stringify(await sendLike(site, "one", false,
    counter(429, { id: "one", count: 5, counted: false, why: "too many likes and unlikes from this network this hour" }))) === '{"count":5,"counted":false,"why":"too many likes and unlikes from this network this hour"}');
  check("an answer for another pack is none", (await sendLike(site, "one", true, counter(200, { id: "two", count: 1, counted: true }))) === null);
}

// The page's own base.pack, as the page loads it: base-pack.json and the file it names, beside this file.
// {bytes, sha256, version, release, problem}: problem is null when the file is the one named.
function pageOwnBase() {
  const nodeHash = (bytes) => createHash("sha256").update(bytes).digest("hex");
  try {
    const named = JSON.parse(readFileSync(join(here, "base-pack.json"), "utf8"));
    if (named.file !== "base.pack") return { problem: "base-pack.json names " + named.file };
    const bytes = new Uint8Array(readFileSync(join(here, named.file)));
    if (bytes.length !== named.bytes || nodeHash(bytes) !== named.sha256) return { problem: "base.pack is not the file base-pack.json names" };
    return { bytes, sha256: named.sha256, version: named.version, release: named.release, problem: null };
  } catch (e) { return { problem: e.message }; }
}

// ---- --play: the page's part on a real folder ----

const pause = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

async function play(root, { stockPath, manifestName = "loader.json", timeout = 900, wayBack = false, bootloader }) {
  try { bootloaderVersion(bootloader); }                 // asked first: nothing is waited for without it
  catch (e) { console.log("play: no plan: " + e.message); return 1; }
  const { buildImage, ours } = await import("./patch.mjs");
  const manifest = JSON.parse(readFileSync(join(here, manifestName), "utf8"));
  const loader = new Uint8Array(readFileSync(join(here, ours(manifest).file)));
  const folder = nodeFolder(root);
  const until = Date.now() + timeout * 1000;
  let helper = null;
  while (!existsSync(root)) {
    if (Date.now() > until) { console.log("play: the folder " + root + " never appeared"); return 1; }
    await pause(500);
  }
  for (;;) {
    helper = await readHelper(folder).catch(() => null);
    if (helper && (helper.state === "listed" || helper.state === "stopped")) break;
    if (Date.now() > until) { console.log("play: the helper did not list the disk in time"); return 1; }
    await pause(500);
  }
  if (helper.state === "stopped") { console.log("play: the helper stopped before the plan: " + helper.message); return 1; }
  // As the page does: the unit's own file when it is the original one, else the file the owner kept (--stock).
  const original = helper.stock && helper.stock.sha256 === manifest.stock.sha256;
  if (!original) console.log("play: the unit's firmware file is " + (helper.stock ? "not the original OS 1.7.3 file" : "not there") + (stockPath ? "; the kept file is used" : ""));
  const stock = !original && stockPath ? new Uint8Array(readFileSync(stockPath)) : null;
  const base = pageOwnBase();        // as the page does: its own base.pack, beside it, onto every unit it installs
  if (base.problem !== null) { console.log("play: no plan: " + base.problem); return 1; }
  let plan, step;
  try {
    ({ plan, base: step } = await prepare(folder, { build: (s) => buildImage(s, manifest, loader), stock, wayBack, base, bootloader }));
  } catch (e) { console.log("play: no plan: " + e.message); return 1; }
  console.log("play: plan written for run " + plan.run + ": os.ldr " + plan.image.bytes + " bytes" + (plan.pad ? ", pad " + plan.pad.name + " " + plan.pad.bytes + " bytes" : ", no pad")
    + ", " + plan.packs.length + " pack(s); " + plan.counts.records + " records, " + plan.counts.nodes + " index nodes, " + plan.counts.recordBatches + " and " + plan.counts.nodeBatches + " batches");
  if (step) console.log("play: the page's base.pack " + base.version + " (release " + base.release + "): " + step.state + (step.kept ? ", the one there kept as " + step.kept : ""));
  for (;;) {
    helper = await readHelper(folder).catch(() => null);
    if (helper && helper.run === plan.run && (helper.state === "ready" || helper.state === "stopped")) break;
    if (Date.now() > until) { console.log("play: the helper did not finish in time"); return 1; }
    await pause(500);
  }
  if (helper.state !== "ready") { console.log("play: the helper stopped: " + helper.message); return 1; }
  const result = await checkFolder(folder, { bootloader });
  for (const line of result.lines) console.log("play: " + line);
  console.log(result.ok ? "play: READY, the page agrees" : "play: the page does NOT agree");
  return result.ok ? 0 : 1;
}

const words = process.argv.slice(2);
if (words[0] === "--play") {
  const root = words[1];
  const opt = (name) => { const i = words.indexOf(name); return i >= 0 ? words[i + 1] : undefined; };
  if (!root || root.startsWith("--")) { console.error("usage: node validate-install.mjs --play <folder> --bootloader <version> [--stock <your own os.ldr>] [--timeout <seconds>]"); process.exitCode = 2; }
  else process.exitCode = await play(root, { stockPath: opt("--stock"), timeout: Number(opt("--timeout") || 900), wayBack: words.includes("--way-back"), bootloader: opt("--bootloader") });
} else {
  await selfChecks();
  console.log((fails ? "FAILED " : "ok ") + (checks - fails) + " of " + checks + " checks of install.mjs");
  process.exitCode = fails ? 1 : 0;
}
