// open-field: the install page's live list of packs, as pure logic. What is on the unit (the door's list and the
// SHA-256 of each file) is held against the listing (catalog.mjs) and the page's own base.pack, a row a pack; the
// owner's ticks become a plan of files to send and packs to take off. No browser object and no Node API in this file:
// validate-packs-live.mjs runs the same code as the page.
//
// The rules the page keeps (the plan of the packs list, decided before it was built):
// 1. A tick means "on the unit after the change". What is on the unit comes ticked, and unticking it marks it to come
//    off. A listed pack that is not on the unit comes unticked, and ticking it adds it.
// 2. An update has its own button and is made only when that is pressed.
// 3. The base and what it needs travel together: when the page brings a new base, a listed pack on the unit moves to
//    the listing's file in the same change, ticked and locked ("comes with the new base"): a file older than the
//    listing's, the listing's version in another file, or a file made for another firmware (the loader leaves it out).
//    A file newer than the listing's, or one whose version the page can't read, is kept as it is (open-field issue
//    274): ticked as the owner's ticks say (rule 1), locked only by rule 5, and its update button still takes it to the
//    listing's file ("go back to v9 ↓"), made only when pressed (rule 2). Its folder's files stay as they are too
//    (rule 10). A version the page can't read counts so only on a door that gives each file's header (build 5 on,
//    `rows.headers`), which also has the unit's clash check; on an older door such a file moves with the base. A pack
//    the listing does not know is kept as it is.
// 4. The base cannot be unticked.
// 5. A pack another needs is ticked with it, and stays ticked while the other does.
// 6. At most the door's most pack files after the change (hello's tail; 32, the loader N1's, when it says none), and a
//    name the loader would not take is never offered.
// 7. The plan: the removals, then the files to send with base.pack last (the unit moves it last as well).
// 8. A pack file the owner picked on the computer (catalog.mjs's checkPickedFile) goes on as it is, under its pack's own
//    name. It takes the place of the unit's file of that name, or of a file whose own header names the same pack, or of a
//    listed pack of that name; the same file already on the unit is not sent again. The listed packs it needs are ticked
//    with it (rule 5), and a pack it needs that nothing brings is a problem. A picked file brings no files for a folder.
// 9. A listed pack's files for its own folders (its entry's `files`, catalog.mjs) go with it: every listed pack on the
//    unit after the change sends each of its files that is missing there or different (hash 02 of its path; the same
//    SHA-256 and size is not sent). They go before the pack files, base.pack last, in the same change and its record.
// 10. A pack on the unit whose file is missing or different says so on its row, and the plan sends it, as a repair: no
//    tick is needed. Not for a pack kept as it is by rule 3's test (a file newer than the listing's, or one whose
//    version the page can't read): its folder's files are its own, as rule 21's are, until its update is pressed.
// 11. A door that cannot place a file (hello 05 not 84 bytes) while a pack with files comes or is updated: when the
//    page's own base is one whose door places them (PLACE_BASE or later), it comes in the same change as if its button
//    were pressed (rule 3's moves with it), and the pack's files are named to go on right after the restart, in a change
//    the page then offers at once. When the page has no newer base, or none whose door places files, it is a problem,
//    said on the pack's row too: a pack with files never goes on without them, and is never offered as if they would
//    follow.
// 12. Taking a pack off never takes its files off: they stay in its folder.
// 13. A pack with a new name (its entry's `formerly`, docs/catalog.md): the file of its old name on the unit (the one
//    whose header names the old pack; with no header read, whose fingerprint is known as it; with neither, named
//    `<formerly>.pack`) is shown as that old name, and while the new pack is on the unit after the change it comes off,
//    before the new file goes on, in the same change: the two never run together, and it is not offered to keep then.
//    A file of the old pack picked on the computer while the new one is on the unit after the change is a problem.
// 14. The door takes so many files and so many removals in one change (hello's maxWaiting and maxRemovals, 32 when it
//    says none; 32 up to base 63, 128 from CAPS_BASE). A plan over them is never refused: it goes in two goes or more.
//    When the removals do not all fit, the first go takes removals only, up to maxRemovals (an old name rule 13 takes off
//    before the others), and no base and no pack file: it never needs more room than the unit holds now. Otherwise it
//    takes them all, base.pack whenever it comes, then the pack files with their own folder files, at most maxWaiting
//    files counting the folder files: rule 3's moves first, then the files picked on the computer (their bytes live only
//    in this page), then the rest in the list's order. A pack never goes apart from its folder files, nor before a pack
//    it needs, nor before its old name comes off; the pack files after the first go are never more than the loader's
//    most. What does not fit is the rest, `plan.next`: shown on the rows and in the bar as going on right after the
//    restart, kept in the change's record by its ids (pending until a later go's record takes its place), ticked again
//    once the page has read the unit after the restart, and sent by itself (the unit asks for T1 again); a rest that
//    does not fit either makes a rest of its own, go after go. The goes are counted with the first go's caps from hello,
//    then the page's own base's caps when it comes in a go (128 from CAPS_BASE, 32 before), else the unit's same caps.
//    The rest is no problem; rule 6 still counts the packs after every go.
// 15. A pack still being worked on (its entry's `stage`, catalog.mjs) is a listed pack like any other here: a row, its
//    ticks, its updates, its files. Only the page's tabs set it apart (catalog.mjs's betaTab).
// 16. A stable pack with a beta line (its entry's `beta`, taken when the page opened): a file on the unit is on the beta
//    line when its SHA-256 is the beta file's, or its version (known by its SHA-256, else its own header's, naming the
//    pack) is above the stable version; on the stable line otherwise. Its row is held to the file of its line: on the
//    beta line below the beta's version an update is out, and it sends the newest beta file. Once the stable version
//    has caught up the line is gone (catalog.mjs drops it), and the unit sees a plain update to stable.
// 17. Only the owner moves a pack from one line to the other: a press on the other side of the tile's switch
//    (`choices.lines`, pressLine) queues the other line's newest file, and a second press undoes it. A pack a new base
//    moves (rule 3) goes to the newest file of the line it is on after the change; a pack pressed to the other line is
//    always one it moves. A pack not on the unit is added on the stable line, or on the beta line when the beta side is
//    pressed (the press adds it). The packs a pack needs are its line's. A pack in the rest of a change over the door's
//    caps (rule 14) goes on its line in the later go: the record keeps the line by the pack's id (nextRecord's lines),
//    and the ticks after the restart press its switch again (nextChoices).
// 18. The files for a pack's folders are those of the line it is on after the change (a beta line's, read from its
//    branch with it), held as rules 9 to 12 hold them, and counted with the pack in a go (rule 14).
// 19. What's new for a unit on the beta line: the beta's notes after the unit's version up to the beta's, the row
//    marked beta; a pack still being worked on is marked beta there too.
// 20. The bar of waiting changes names a beta that goes "grain v4" with the mark "beta", and adds one line when any
//    beta goes (betaBarWords).
// 21. A pack whose beta line isn't offered this time (catalog.mjs marks it `betaOff`: its newest build refused, late, or
//    not ahead of the stable version): a file on the unit above the stable version (by its SHA-256 known, else its own
//    header) is on that beta line, kept as it is: no update, no move by a new base nor by a later go (rule 14), its
//    folder's files not repaired from the stable's. Only the owner's press on the stable side moves it, as rule 17 does
//    (the stable file and its files).
// 22. Reading the unit: a pack file's SHA-256 is computed on the unit (one round trip for each 16 KB, 4 KB over
//    Bluetooth) only when its own header can't say what it is (fingerprintPlan). The header settles it on a door that
//    gives each file's header (`rows.headers`), when it was read, names the unit's firmware, and names the pack of the
//    file's name: base.pack whose header names "base", or a listed pack's file (the rows' entries, the staged ones too)
//    whose header names that pack. A settled file of the version and size of the page's own base, of its listed file or
//    of its beta line takes that file's SHA-256, marked as assumed (`shaAssumed`); any other settled file has none, and
//    its row goes by its header's version (rules 3 and 16). Every other file is read: a door without headers, a header
//    not read, another firmware, a pack the listing doesn't offer, a listed name whose header names another pack, an
//    old name (rule 13), and a file a picked one would take the place of (rule 8: the unit's file of its name, or one
//    whose header names its pack) when it is of the picked file's size: read when the page reads the unit, or as soon as
//    the file is picked when the page has read the unit already (pickedToRead), so that the very same file is never sent
//    again. A fingerprint read before (after the restart, or after a change that left the unit's folder as it was:
//    untouchedAfter) is taken again for a file of the same name and size, settled or not, instead of being read again.
//    An assumed SHA-256 is never taken as one read: not taken again, not the same file as a picked one (rule 8). Looked up
//    in the known versions, it only ever gives the version of the page's own file, which its header says too. The price
//    of a quicker read: a damaged file of the right size whose header is whole, or another build of the listed version
//    and size (a maker who rebuilds without raising the version), shows as the listed file.
// 23. A pack's notes file for the unit (`manuals/<name>.ofn` in the door's files for a pack's folder, unit-notes.mjs: its
//    description and its manual laid out for the unit's screen) rides in a change only when the listing knows the pack,
//    the unit's door places files (rows.canPlace; and again when the page sends, notesAtSending: an older door refuses
//    a whole change that holds one) and the unit's base once the change is applied is NOTES_BASE or later: for every
//    listed pack the change adds or updates (in the go its pack file goes in, counted with it against the door's caps,
//    rule 14; a pack that fills a whole go by itself goes without it, named in `plan.notesLeft`), and, when the change
//    takes the base from before NOTES_BASE to NOTES_BASE or later, for every other listed pack on the unit after the
//    change (in the go the base goes in, as far as the door's caps leave room: `plan.notesLeft` names those that don't
//    fit, offered as updates once the unit is read again). <name> is the pack's name as its pack file's header gives it, kept
//    exactly: the unit's list gives it for a file that stays (none when it wasn't read), and the bytes of the file sent
//    give it for one the change sends (packFileName, when the page sends). A file picked on the computer brings none. The
//    page builds each file when it sends (buildNotes, at most NOTES_TIME for each); one that can't be built is left out
//    and named, and the change goes on without it. The
//    same inputs give the same bytes, so the door's hash 02 tells whether the unit already holds it (the change skips
//    those, door.mjs's changePacks). A listed pack on the unit whose notes file there is missing or not the one the page
//    would send has an update, as one whose file is behind (row.notesDue, notesUpdate): the same tile, the same row in
//    what's new, the same buttons; with its pack file current the update is its notes file alone (tied to the pack's
//    key, alone: true, in a go of its own room, its id in the record's updates when it waits for a later go). Reading
//    the unit asks nothing about notes files (scanUnit): the page finds them afterwards, quietly, a pack after the other
//    (notesCheck: a mark of the file's inputs, the browser's record of what it placed or saw, hash 02 only when the
//    record can't say), and readRows takes the verdicts it has (unit.notesSaid).

import { checkName, checkPath, N1_LOADER, pathWords, DoorError } from "./door.mjs";
import { fileName, withNeeds, neededBy, entryForFile, filesOf, changesSince, betaDay, buildDayWords, unitManualPath, pictureOf, FOLLOWED_WAIT } from "./catalog.mjs";

export const MOST_PACKS = N1_LOADER.packsMost;     // the most pack files when the door does not say (the loader N1's 32)
export const MOST_WAITING = 32;                    // rule 14: the most files of one change when the door does not say (hello's byte 56)
export const MOST_REMOVALS = 32;                   // rule 14: the most removals of one change when the door does not say (hello's byte 60)
export const BASE = "base.pack";
// The first base whose door places files in a pack's folder: the release that brings the door's build 9 (rule 11).
// Change it with that release if it is another.
export const PLACE_BASE = 52;
// Rule 14: the first base whose door takes 128 files and 128 removals in one change (32 before it). Change it with that
// release if it is another.
export const CAPS_BASE = 64;
export function baseCaps(base) {
  const n = base && Number.isInteger(base.version) && base.version >= CAPS_BASE ? 128 : 32;
  return { maxWaiting: n, maxRemovals: n };
}
export const STATE = Object.freeze({ on: "on", update: "update", different: "different", absent: "absent", notListed: "not listed", leftOut: "left out", betaOff: "beta not offered" });
export const ACTION = Object.freeze({ keep: "keep", add: "add", update: "update", remove: "remove", none: "none", picked: "picked" });

const key = (name) => String(name).toLowerCase();

// The unit's files from the door: the list of user/pk and the hashes read, as { name, size, sha256 (or null), shaAssumed,
// isPack, sizeUnknown, nameCut, hashError }. assumed: fingerprintPlan's, the SHA-256 taken for a settled file without
// reading it (rule 22); a hash read wins over it, and shaAssumed says which one a file has.
export function unitFiles(list, hashes = [], assumed = []) {
  const byName = new Map(hashes.map((h) => [h.name, h]));
  const taken = new Map((assumed || []).map((a) => [a.name, a]));
  return ((list && list.entries) || []).map((e) => {
    const h = byName.get(e.name);
    const read = h && h.sha256 ? h.sha256.toLowerCase() : null;
    const a = read || !e.isPack || e.nameCut || e.sizeUnknown ? null : taken.get(e.name) ?? null;
    return { name: e.name, size: e.sizeUnknown ? null : e.size, sha256: read ?? (a ? a.sha256.toLowerCase() : null), shaAssumed: !!a, isPack: !!e.isPack && !e.nameCut, sizeUnknown: !!e.sizeUnknown, nameCut: !!e.nameCut, hashError: h && h.error ? h.error : null,
      // the file's own header, from a door of build 5 or later (protocol section 14): null when not asked or not read
      headerVersion: e.headerRead ? e.version : null, headerName: e.headerRead ? e.packName : null, headerOsId: e.headerRead ? e.osId : null };
  });
}

// Rule 22: which of the unit's pack files the page fingerprints when it reads the unit, and what it takes for the others.
// { read: [the list's entries to fingerprint on the unit], reused: [{ name, size, sha256 }] (read before, not read
// again), assumed: [{ name, sha256 }] (settled by its header, the SHA-256 of the page's file of its version and size) }.
// A settled file in none of the three keeps no SHA-256. list: the door's list of user/pk, with each file's header when
// the door gives them; listing: readListing's, or null; base: the page's own base.pack { sha256, size, version }, or
// null; hello: the door's (its osId); headers: whether the door gives each file's header (door.mjs's canHeader); reuse:
// fingerprints read before ({ name, size, sha256 }: door.mjs's hashPack answers, or unitFiles' files whose SHA-256 was
// read); picked: the files picked on the computer (checkPickedFile's answers), whose places on the unit are read.
export function fingerprintPlan({ list, listing = null, base = null, hello = null, headers = false, reuse = [], picked = [] }) {
  const unitOs = hello && hello.osId !== undefined && hello.osId !== null ? hello.osId : null;
  // the listed packs by their file's name in small letters, as readRows lists them: the categories', then the staged
  const listed = new Map();
  const add = (entry) => { const k = key(fileName(entry)); if (!listed.has(k)) listed.set(k, []); listed.get(k).push(entry); };
  for (const category of listing ? listing.categories : []) for (const entry of category.entries) add(entry);
  for (const entry of listing && listing.staged ? listing.staged : []) add(entry);
  // a fingerprint read before: never an assumed one, never one that couldn't be read
  const before = new Map();
  for (const h of reuse || []) if (h && typeof h.sha256 === "string" && h.sha256 && !h.error && !h.shaAssumed && Number.isInteger(h.size)) before.set(h.name, h);
  // the files a settled file may be, each { version, bytes, sha256 }; null when its header doesn't settle it
  const heldTo = (e) => {
    const header = !!headers && !!e.headerRead && unitOs !== null && e.osId === unitOs;
    if (key(e.name) === BASE) return header && e.packName === "base" ? (base ? [{ version: base.version, bytes: base.size, sha256: base.sha256 }] : []) : null;
    if (!header) return null;
    const entry = (listed.get(key(e.name)) || []).find((x) => e.packName === x.id);
    return entry ? [entry, betaLine(entry)].filter(Boolean) : null;
  };
  const read = [], reused = [], assumed = [];
  for (const e of (list && list.entries) || []) {
    if (!e.isPack || e.sizeUnknown || e.nameCut) continue;
    const h = before.get(e.name);
    if (h && h.size === e.size) { reused.push({ name: e.name, size: h.size, sha256: h.sha256 }); continue; }
    const held = heldTo(e);
    if (!held || takenByPick(e.name, e.headerRead ? e.packName : null, e.size, picked)) { read.push(e); continue; }
    const f = held.find((x) => typeof x.sha256 === "string" && x.sha256 !== "" && Number.isInteger(x.version) && x.version === e.version && x.bytes === e.size);
    if (f) assumed.push({ name: e.name, sha256: f.sha256 });
  }
  return { read, reused, assumed };
}

// Rules 8 and 22: whether a pack file on the unit (its name, its header's pack name or null, its size) is a place one of
// the picked files may take, of that file's own size: the unit's file of its name, or one whose header names its pack,
// any capitals. Such a file is read, so that the very same file is known as such and not sent again.
function takenByPick(name, headerName, size, picked) {
  return Number.isInteger(size) && (picked || []).some((p) => !!p && size === p.size && key(p.file) !== BASE &&
    (key(name) === key(p.file) || (!!headerName && key(headerName) === key(p.name))));
}

// Rules 8 and 22, once the page has read the unit: the names of the unit's pack files a picked file may take the place
// of, of its size, whose SHA-256 was not read (settled by their header: assumed or none). The page reads them then.
// files: unitFiles'; picked: checkPickedFile's answers.
export function pickedToRead(files, picked) {
  return (files || []).filter((f) => f.isPack && !(f.sha256 && !f.shaAssumed) && takenByPick(f.name, f.headerName, f.size, picked)).map((f) => f.name);
}

// The unit's files with the SHA-256 read since (door.mjs's hashPack answers): each answer of the file's name and size
// takes the file's place as one read; an answer that failed, or of another size, leaves the file as it was.
export function filesWithHashes(files, hashes) {
  const byName = new Map((hashes || []).filter((h) => h && typeof h.sha256 === "string" && h.sha256 && !h.error).map((h) => [h.name, h]));
  return (files || []).map((f) => {
    const h = byName.get(f.name);
    return h && h.size === f.size ? Object.assign({}, f, { sha256: h.sha256.toLowerCase(), shaAssumed: false, hashError: null }) : f;
  });
}

// Rule 22: whether a change that went nowhere left the unit's user/pk as the page read it, so that the fingerprints read
// then are taken again: only when the unit asked and the owner pressed T2 (outcome 2), the minute ran out (3), or the
// page's cancel was taken (4), as door.mjs's applyOutcomeWords say them. Every other end reads afresh: the page's own
// refusals (one of them says the folder changed since it was read), a send or a check that failed, a refusal by the
// unit, a request it didn't take, and its other outcomes. out: door.mjs's changePacks answer.
export function untouchedAfter(out) {
  return !!out && out.stage === "ended" && !!out.apply && out.apply.asked === true && !out.apply.refused && [2, 3, 4].includes(out.apply.outcome);
}

// The paths under user/pf/ the page reads with hash 02 when it connects (rule 10): the files of each listed pack whose
// file is on the unit. listing: readListing's; files: unitFiles's.
export function pathsToRead(listing, files) {
  const on = new Set((files || []).map((f) => key(f.name)));
  const out = [];
  for (const entry of listing ? listing.offered.values() : []) if (on.has(key(fileName(entry)))) for (const f of filesOf(entry)) out.push(f.to);
  return out;
}

// A listed pack's files as the unit has them: [{ path, to, sha256, bytes, state }], state "on" (the same size, and the
// same SHA-256 when it was read, at its path), "missing", "different", or "unknown" (not read: the door cannot, or it
// couldn't). placed: the door's answers ({ path, size, sha256 } or { path, missing } or { path, error }): the page reads
// the size alone (sizePlaced, sha256 null) when it reads the unit, and the whole SHA-256 before it sends the file.
function filesState(entry, placed) {
  const byPath = new Map((placed || []).map((h) => [key(h.path), h]));
  return filesOf(entry).map((f) => {
    const h = byPath.get(key(f.to));
    let state = "unknown";
    if (h && h.missing) state = "missing";
    else if (h && !h.error && h.sha256) state = h.sha256.toLowerCase() === f.sha256 && h.size === f.bytes ? "on" : "different";
    else if (h && !h.error && Number.isInteger(h.size)) state = h.size === f.bytes ? "on" : "different";
    const checked = !!(h && !h.error && h.sha256);       // "on" by its SHA-256, not by its size alone
    return { path: f.path, to: f.to, sha256: f.sha256, bytes: f.bytes, state, checked };
  });
}

// The rows: { base, listed: [...], others: [...], canPlace, headers }. Each row: { key, kind, name, entry, unit, state, unitVersion, offerVersion }; a
// listed row also its `files` (filesState's); an other row its knownId and knownStatus, and with rule 13 the listed pack
// whose old name it is (`formerOf`, its id) and that old name (`formerId`), else null.
// Rules 15 and 16: the listed rows are the listing's categories' entries, then its stage entries (`staged`). A listed
// row also says `stage` (a pack still being worked on), `line` ("beta" or "stable" for a file on the unit of a pack with
// a beta line, else null), `stableVersion` and `betaVersion` (null with no beta line), and `lineFiles` {stable, beta}
// (filesState's of each line, beta null with none); its state, offerVersion and files are its line's.
// listing: catalog.mjs's readListing() for the page's firmware. base: the page's own base.pack { sha256, size, version, release }.
// unit: { hello: { baseVersion, release, canPlace }, files: unitFiles(...), placed: hashPlaced's answers }. known: catalog.mjs's knownVersions() (with the page's own records added).
// A file's SHA-256 may be assumed from its header (rule 22): it is the page's own file's then, so the rows read it as one read.
export function readRows({ listing, base, unit, known = new Map() }) {
  const files = new Map((unit.files || []).map((f) => [key(f.name), f]));
  const used = new Set();
  // a file whose own header names another firmware than the unit's: the loader leaves it out (the review of base 25, S-4)
  const unitOs = unit.hello && unit.hello.osId !== undefined && unit.hello.osId !== null ? unit.hello.osId : null;
  const otherFirmware = (f) => !!f && unitOs !== null && f.headerOsId !== null && f.headerOsId !== undefined && f.headerOsId !== unitOs;
  // the base: its version is the unit's own word (hello), its file the page's own
  const baseFile = files.get(BASE) ?? null;
  if (baseFile) used.add(BASE);
  let baseState = STATE.absent;
  if (baseFile) {
    if (base && baseFile.sha256 && baseFile.sha256 === base.sha256) baseState = STATE.on;
    else if (base && unit.hello && base.version > unit.hello.baseVersion) baseState = STATE.update;
    else baseState = STATE.different;
  }
  const baseRow = { key: BASE, kind: "base", name: baseFile ? baseFile.name : BASE, entry: listing ? listing.base : null, unit: baseFile, state: baseState,
    unitVersion: unit.hello ? unit.hello.baseVersion : null, unitRelease: unit.hello ? unit.hello.release : null, offerVersion: base ? base.version : null, offerRelease: base ? base.release : null };
  // the listed packs, in the listing's order (its categories), then the packs still being worked on (rule 15)
  const listed = [];
  const listRow = (entry, category) => {
    const k = key(fileName(entry));
    const f = files.get(k) ?? null;
    if (f) used.add(k);
    const line = betaLine(entry);
    let state = STATE.absent, unitVersion = null;
    if (f) {
      const knownAs = f.sha256 ? known.get(f.sha256) : null;
      if (knownAs && knownAs.id === entry.id) unitVersion = knownAs.version;
      // a file the page does not know by its fingerprint: the version its own header says, when it says the same pack
      else if (f.headerVersion !== null && f.headerVersion !== undefined && f.headerName === entry.id && !otherFirmware(f)) unitVersion = f.headerVersion;
    }
    // rule 16: the line the unit's file is on, and the file of that line it is held to
    const onBeta = !!(f && line && ((f.sha256 && f.sha256 === line.sha256) || (unitVersion !== null && unitVersion > entry.version)));
    // rule 21: a file above the stable version of a pack whose beta line isn't offered this time
    const away = !!(f && !line && typeof entry.betaOff === "string" && unitVersion !== null && unitVersion > entry.version);
    const offer = onBeta ? line : entry;
    if (f) {
      if (away) state = STATE.betaOff;
      else if (f.sha256 && f.sha256 === offer.sha256 && f.size === offer.bytes) { state = STATE.on; unitVersion = offer.version; }
      else if (unitVersion !== null && unitVersion < offer.version) state = STATE.update;
      else state = STATE.different;
    }
    const lineFiles = { stable: filesState(entry, unit.placed), beta: line ? filesState(line, unit.placed) : null };
    listed.push({ key: k, kind: "listed", name: f ? f.name : fileName(entry), entry, category, unit: f, state, unitVersion, offerVersion: offer.version,
      nameProblem: checkName(fileName(entry)), otherFirmware: otherFirmware(f), files: onBeta ? lineFiles.beta : lineFiles.stable,
      stage: entry.stage === "beta", line: line && f ? (onBeta ? "beta" : "stable") : away ? "beta" : null, stableVersion: entry.version, betaVersion: line ? line.version : null, lineFiles });
  };
  for (const category of listing ? listing.categories : []) for (const entry of category.entries) listRow(entry, category.key);
  for (const entry of listing && listing.staged ? listing.staged : []) listRow(entry, entry.categories[0]);
  // rule 23: each listed pack on the unit whose notes file the quiet check found missing or another (unit.notesSaid:
  // Map of the notes path in small letters -> "differ" | "same"), on a base that reads them behind a door that places them
  const notesSaid = unit.notesSaid instanceof Map ? unit.notesSaid : new Map();
  const notesOn = notesShown(unit.hello);
  for (const r of listed) {
    const n = notesOn ? notesItemOf(r) : null;
    r.notesPath = n ? n.path : null;
    r.notesDue = !!n && notesSaid.get(key(n.path)) === "differ";
  }
  // rule 13: the listed packs with a new name, by their former id in small letters (formerFor). A file is the old pack
  // by the pack its own header names, as rule 8 reads it; with no header read, by the pack its SHA-256 is known as;
  // and with neither, by its file's name alone.
  const formerOf = (f, knownAs) => {
    if (!f.isPack) return null;
    if (f.headerName) return formerFor(listing, f.headerName);
    if (knownAs) return formerFor(listing, knownAs.id);
    return key(f.name).endsWith(".pack") ? formerFor(listing, f.name.slice(0, -5)) : null;
  };
  // what is on the unit and not in the listing: the examples, a retired pack, the old name of a listed one, a friend's
  // pack, a test build. knownStatus: the status of the entry its fingerprint names (knownVersions'), null when the
  // page knows it by its own records alone.
  const others = [];
  for (const f of unit.files || []) {
    const k = key(f.name);
    if (used.has(k)) continue;
    const knownAs = f.sha256 ? known.get(f.sha256) : null;
    const knownStatus = knownAs ? (knownAs.status ?? null) : null;
    const renamed = formerOf(f, knownAs);
    others.push({ key: k, kind: "other", name: f.name, entry: null, unit: f, state: f.isPack ? STATE.notListed : STATE.leftOut,
      unitVersion: knownAs ? knownAs.version : (f.headerVersion ?? null), knownId: knownAs ? knownAs.id : null, knownStatus, otherFirmware: otherFirmware(f),
      formerOf: renamed ? renamed.id : null, formerId: renamed ? renamed.formerly : null });
  }
  // rule 6's count: the most pack files the unit's door says its loader takes
  const said = (field, none) => (unit.hello && Number.isInteger(unit.hello[field]) && unit.hello[field] > 0 ? unit.hello[field] : none);
  const most = said("packsMost", MOST_PACKS);
  // rule 3: whether the door gives each file's own header, as door.mjs's canHeader reads its hello (protocol 3, its 68
  // bytes, and build 5 or later)
  const h = unit.hello;
  const headers = !!(h && h.protocol >= 3 && h.maxRemovals !== undefined && (h.build ?? 0) >= 5);
  // rule 14: what the door takes in one change; rules 9 to 11: whether it places files of packs' folders (hello 05's 84 bytes)
  return { base: baseRow, listed, others, packsMost: most, maxWaiting: said("maxWaiting", MOST_WAITING), maxRemovals: said("maxRemovals", MOST_REMOVALS),
    canPlace: !!(unit.hello && unit.hello.canPlace), headers };
}

// The line for a unit whose loader has less room than the one the page offers: its door says generation 1, or its base
// is older than 40 and so says nothing of its loader (N2 came out with base 42 and the page installs them together: such
// a unit is on N1), and the page's loader manifest is of generation 2 (it carries reserve.pack_room). null otherwise.
// hello: door.mjs's parseHello. manifest: the page's loader.json (or the version asked for beside it).
export function roomWords(hello, manifest) {
  const f = roomFacts(hello, manifest);
  return f && "This unit's loader has a room of " + f.mb + " MB for " + f.files + " pack files. Install again for " + f.offerMb + " MB and " + f.offerFiles + ".";
}

// The first base whose door says its loader (hello 04's tail).
export const LOADER_SAYING_BASE = 40;

// The numbers behind roomWords: { mb, files, offerMb, offerFiles }, or null when roomWords gives no line.
function roomFacts(hello, manifest) {
  const room = pageRoom(manifest);
  if (!hello || !room) return null;
  let generation, bytes, files;
  if (hello.loaderSaid === true) ({ loaderGeneration: generation, packRoom: bytes, packsMost: files } = hello);
  else if (Number.isInteger(hello.baseVersion) && hello.baseVersion < LOADER_SAYING_BASE)
    ({ loaderGeneration: generation, packRoom: bytes, packsMost: files } = N1_LOADER);   // a base older than 40: N1
  else return null;
  if (generation !== 1 || (room.bytes <= bytes && room.files <= files)) return null;
  const mb = (n) => Math.round(n / 1048576);
  return { mb: mb(bytes), files, offerMb: mb(room.bytes), offerFiles: room.files };
}

// The page's loader manifest's room for packs (reserve.pack_room, the loader N2 and later), or null.
function pageRoom(manifest) {
  const room = manifest && manifest.reserve ? manifest.reserve.pack_room : null;
  return room && Number.isFinite(room.bytes) && Number.isInteger(room.files) ? room : null;
}

// Whether the page leads with the new loader (the moment "loader", before a base update: the install puts the page's
// base.pack on with the firmware file): exactly when roomWords has a line.
export function loaderOffered(hello, manifest) {
  return roomFacts(hello, manifest) !== null;
}

// The moment "loader"'s line, from the same numbers as roomWords; null when the loader is not offered.
export function loaderLine(hello, manifest) {
  const f = roomFacts(hello, manifest);
  return f && "Install again to get it: room for " + f.offerFiles + " pack files and " + f.offerMb + " MB, and the new base with it. Your pack files stay where they are.";
}

// Rule 13: the listed entry that has the pack `name` as its old name (its `formerly`, any capitals), or null.
export function formerFor(listing, name) {
  for (const entry of listing ? listing.offered.values() : []) {
    if (typeof entry.formerly === "string" && entry.formerly && key(entry.formerly) === key(name)) return entry;
  }
  return null;
}

// The ticks as the page starts: every file on the unit ticked, no update asked, no line moved (rule 17).
export function initialChoices(rows) {
  const ticked = new Set();
  for (const r of rows.listed) if (r.unit) ticked.add(r.key);
  for (const r of rows.others) if (r.state === STATE.notListed) ticked.add(r.key);
  return { ticked, updates: new Set(), lines: new Set(), notes: new Set() };
}

// Rule 16: a listed entry's beta line, as catalog.mjs took it when the page opened, or null.
function betaLine(entry) {
  return entry && entry.beta && entry.beta.kept instanceof Uint8Array ? entry.beta : null;
}

// Rule 17: the press on the other side of a row's switch, or its undoing by a second press. Nothing for a row with no
// beta line.
export function pressLine(choices, row) {
  if (!switched(row)) return;
  if (!choices.lines) choices.lines = new Set();
  if (choices.lines.has(row.key)) choices.lines.delete(row.key); else choices.lines.add(row.key);
}

// A listed row unticked by the owner (its "on your OP-1 ✓" or "added ✓"): no tick, no update asked, no line pressed.
export function untick(choices, key) {
  choices.ticked.delete(key);
  choices.updates.delete(key);
  if (choices.lines) choices.lines.delete(key);
  if (choices.notes) choices.notes.delete(key);
}

// Whether a row's update button is offered: an update out, or a file that is not the listing's (the listing's file in its place).
export function updateOffered(row) {
  if (row.kind === "base") return row.state === STATE.update;
  return row.kind === "listed" && (row.state === STATE.update || row.state === STATE.different || notesUpdate(row));
}

// Rule 23: whether a listed row's update is its notes file alone: its pack file is the listing's, its notes file isn't.
export function notesUpdate(row) {
  return !!row && row.kind === "listed" && row.state === STATE.on && row.notesDue === true;
}

// Rules 3 and 10: a listed pack's file on the unit that is its own: known newer than the listing's (on any door), or of
// a version the page can't read on a door that gives each file's header (headers, readRows'). A new base leaves it as
// it is, and its folder's files too. A file made for another firmware is not one (the loader leaves it out).
function ownFile(row, headers) {
  if (row.kind !== "listed" || !row.unit || row.state !== STATE.different || row.otherFirmware) return false;
  return row.unitVersion === null || row.unitVersion === undefined ? !!headers : row.unitVersion > row.offerVersion;
}

// Rule 8: each picked file matched to the row whose place it takes, in three rounds: the unit's file of its name; else a
// file on the unit whose own header names the same pack (one put on in disk mode under another name), any capitals; else
// a listed pack of its name that is not on the unit. { taken: Map row key -> picked, fresh: [picked] }.
function placePicked(rows, picked) {
  const all = [...rows.listed, ...rows.others].filter((r) => r.state !== STATE.leftOut);
  const onUnit = all.filter((r) => r.unit), notOn = all.filter((r) => !r.unit);
  const rounds = [
    [onUnit, (r, p) => r.key === key(p.file)],
    [onUnit, (r, p) => !!r.unit.headerName && key(r.unit.headerName) === key(p.name)],
    [notOn, (r, p) => r.key === key(p.file)],
  ];
  const taken = new Map();
  let rest = picked;
  for (const [among, fits] of rounds) {
    const left = [];
    for (const p of rest) {
      const r = among.find((x) => !taken.has(x.key) && fits(x, p));
      if (r) taken.set(r.key, p); else left.push(p);
    }
    rest = left;
  }
  return { taken, fresh: rest };
}

// The rules applied to the owner's choices: { view: Map key -> { ticked, locked, why, action, picked, forced }, plan, problems, counts, baseComes, placed }.
// A view's `picked` is true where a picked file takes the row's place (its action then "picked", or "keep" when it is the same file).
// plan = { send: [{ key, name, id, version, kind: "add" | "update" | "picked" | "base", entry, bytes, sha256 }], remove: [names] }, base.pack last.
// picked: the files picked on the computer, each checkPickedFile's answer with its bytes as `data`. placed: Map picked ->
// { replaces (the unit's file it takes the place of, or null), same (that file is already this one, so nothing is sent) }.
// plan.place = [{ key, to, path, id, entry, bytes, sha256, replaces, repair }]: the files of packs' folders to send (rules 9
// and 10); plan.later = [{ id, files: [paths] }]: those that go on right after the restart (rule 11). baseFor: the ids
// whose files bring the page's base (rule 11). stuck = [{ id, files: [paths] }]: the files no base can place in this
// change, each a problem (rule 11). Rule 14: send, remove and place are the first go; plan.next = { send, remove, place,
// ids, counts: { added, updated, removed, files } } the rest, right after the restart (empty lists when it all fits), and
// a view of a row in the rest has `next` true. counts are those of the whole change, both goes.
export function resolve(rows, choices, listing, base, picked = []) {
  const first = resolveWith(rows, choices, listing, base, picked, false);
  // rule 11: a pack with files comes while the door can't place them: the page's own base comes too, as rule 3 brings it,
  // when its door places them
  if (first.filesNeedBase && !first.baseComes && updateOffered(rows.base) && basePlaces(base)) return resolveWith(rows, choices, listing, base, picked, true);
  return first;
}

// Whether the page's own base is one whose door places files in a pack's folder (rule 11).
export function basePlaces(base) {
  return !!base && Number.isInteger(base.version) && base.version >= PLACE_BASE;
}

function resolveWith(rows, choices, listing, base, picked, forceBase) {
  const view = new Map();
  const problems = [];
  const baseComes = updateOffered(rows.base) && (choices.updates.has(BASE) || forceBase);
  picked = picked.filter((p) => {
    if (key(p.file) !== BASE) return true;
    problems.push("The base only comes with this page, so " + p.file + " from your computer can't go on.");
    return false;
  });
  const { taken, fresh } = placePicked(rows, picked);
  const pickedNames = new Set(picked.map((p) => key(p.name)));
  // a listed pack not on the unit that a picked file already is (one found on the unit by its header): never added beside it
  const pickedIsIt = (r) => !r.unit && !taken.has(r.key) && pickedNames.has(key(r.entry.id));
  // the same file by a fingerprint read on the unit, never by one assumed from its header (rule 22)
  const same = (r) => !!(r.unit && r.unit.sha256 && !r.unit.shaAssumed && r.unit.sha256 === taken.get(r.key).sha256);
  // rules 16 and 17: the line each listed pack is on after the change (null with no beta line): the one its file is on
  // (the stable one for a pack not on the unit), the other where the owner pressed it; the entry of that line's file;
  // and whether the press moves a file on the unit to the other line
  const pressed = choices.lines instanceof Set ? choices.lines : new Set();
  // rule 23: a notes update the record of a change's rest asked for (nextChoices' notes): its notes go without waiting
  // for the quiet check, while its own file is the listing's
  const notesAsked = (r) => choices.notes instanceof Set && choices.notes.has(r.key) && r.kind === "listed" && r.state === STATE.on && !!r.notesPath;
  const away = (r) => r.state === STATE.betaOff;          // rule 21
  const lineAfter = (r) => {
    if (away(r)) return pressed.has(r.key) ? "stable" : "beta";
    if (!betaLine(r.entry) || r.betaVersion === null || r.betaVersion === undefined) return null;
    const now = r.line ?? "stable";
    return pressed.has(r.key) ? (now === "beta" ? "stable" : "beta") : now;
  };
  const offerOf = (r) => (lineAfter(r) === "beta" && betaLine(r.entry) ? betaLine(r.entry) : r.entry);
  const moving = (r) => !!r.unit && lineAfter(r) !== null && lineAfter(r) !== r.line;
  // the packs a pack on the beta line needs are its beta file's (rule 17)
  const use = new Map(rows.listed.filter((r) => lineAfter(r) === "beta" && betaLine(r.entry)).map((r) => [r.entry.id, betaLine(r.entry)]));
  // rule 3: a new base brings a listed pack on the unit to the listing's file, but for a file of its own (ownFile) and
  // a beta not offered (rule 21). One the owner moves to the other line (rule 17) moves with it.
  const forced = new Set();
  if (baseComes) for (const r of rows.listed) if (r.unit && !away(r) && !(ownFile(r, rows.headers) && !moving(r))) forced.add(r.key);
  // the ids the owner ticked (rule 1), the forced ones, and what they need (rule 5)
  const blocked = new Map();
  for (const r of rows.listed) {
    if (r.nameProblem) { blocked.set(r.key, "its name won't do on your OP-1"); continue; }
    const missing = (offerOf(r).needs ?? []).filter((n) => n !== "base" && !listing.offered.has(n));
    if (missing.length) blocked.set(r.key, "it needs " + missing.join(", ") + ", which the listing doesn't offer");
  }
  // rule 17: the beta side pressed on a pack not on the unit adds it on that line
  const asked = (r) => choices.ticked.has(r.key) || forced.has(r.key) || (!r.unit && pressed.has(r.key) && lineAfter(r) === "beta");
  const own = rows.listed.filter((r) => !blocked.has(r.key) && !taken.has(r.key) && !pickedIsIt(r) && asked(r)).map((r) => r.entry.id);
  // rule 8: what a picked file needs from the listing comes with it, unless a picked file is that pack
  const pickedNeeds = picked.flatMap((p) => (p.needs ?? []).filter((n) => n !== "base" && !pickedNames.has(key(n)) && listing.offered.has(n)));
  const wanted = withNeeds(listing, [...own, ...pickedNeeds], use).ids;
  const pickedTaken = (r) => (same(r) ? { ticked: true, locked: true, picked: true, why: "the file you picked is this very one", action: ACTION.keep }
    : { ticked: true, locked: true, picked: true, why: "a file you picked on your computer takes its place", action: ACTION.picked });
  for (const r of rows.listed) {
    const id = r.entry.id;
    if (taken.has(r.key)) { view.set(r.key, pickedTaken(r)); continue; }
    if (pickedIsIt(r)) { view.set(r.key, { ticked: false, locked: true, why: "a file you picked is this pack, under another name on your OP-1", action: ACTION.none }); continue; }
    if (blocked.has(r.key) && !r.unit) { view.set(r.key, { ticked: false, locked: true, why: blocked.get(r.key), action: ACTION.none }); continue; }
    const ticked = wanted.has(id) || (blocked.has(r.key) && choices.ticked.has(r.key));
    const needers = [...neededBy(listing, own, id, use), ...picked.filter((p) => (p.needs ?? []).includes(id)).map((p) => p.name)];
    const move = moving(r);
    let locked = false, why = "";
    if (forced.has(r.key)) { locked = true; why = r.state === STATE.on && !move ? "already the one that goes with the new base" : "comes with the new base"; }
    else if (needers.length && ticked) { locked = true; why = needers.join(", ") + " needs it"; }
    let action;
    if (r.unit) action = !ticked ? ACTION.remove : (forced.has(r.key) && r.state !== STATE.on) || move || (choices.updates.has(r.key) && (updateOffered(r) || notesAsked(r))) ? ACTION.update : ACTION.keep;
    else action = ticked ? ACTION.add : ACTION.none;
    // line: the line on the unit after the change (null when none or when it isn't on the unit then); moving: rule 17's
    // move; forced: rule 3's (its update button can't be undone while the base comes), absent otherwise
    const stays = [ACTION.keep, ACTION.add, ACTION.update].includes(action);
    // rule 23: an update of the notes file alone (the pack file is the listing's and stays)
    const alone = action === ACTION.update && !move && (notesUpdate(r) || notesAsked(r)) && !(forced.has(r.key) && r.state !== STATE.on);
    view.set(r.key, { ticked, locked, why, action, line: stays ? lineAfter(r) : null, moving: move && action === ACTION.update, ...(forced.has(r.key) ? { forced: true } : {}),
      ...(alone ? { notesOnly: true } : {}) });
  }
  // rule 13: whether the listed pack `id` is on the unit after the change (kept, added, updated, or a picked file of it)
  const comesOn = (id) => pickedNames.has(key(id)) || rows.listed.some((r) => r.entry.id === id && (view.get(r.key).picked || [ACTION.keep, ACTION.add, ACTION.update].includes(view.get(r.key).action)));
  for (const r of rows.others) {
    if (r.state === STATE.leftOut) { view.set(r.key, { ticked: true, locked: true, why: "the loader doesn't take its name, so your OP-1 leaves it out", action: ACTION.keep }); continue; }
    if (taken.has(r.key)) { view.set(r.key, pickedTaken(r)); continue; }
    if (r.formerOf && comesOn(r.formerOf)) { view.set(r.key, { ticked: false, locked: true, why: r.formerOf + " takes its place: it's the pack's new name", action: ACTION.remove }); continue; }
    const ticked = choices.ticked.has(r.key);
    view.set(r.key, { ticked, locked: false, why: "", action: ticked ? ACTION.keep : ACTION.remove });
  }
  // rule 13: a file picked on the computer that is a pack's old name never goes on beside the new one: a problem
  for (const p of picked) {
    const renamed = formerFor(listing, p.name);
    if (renamed && comesOn(renamed.id)) problems.push("The file " + p.file + " you picked is " + p.name + ", the old name of " + renamed.id + ", and the two can't run together. Leave it out, or untick " + renamed.id + ".");
  }
  // rules 9 to 12: the files of each listed pack on the unit after the change (a row a picked file takes brings none, a
  // pack coming off leaves its files where they are)
  const place = [];
  let later = [], stuck = [];
  let filesNeedBase = false;
  for (const r of rows.listed) {
    const v = view.get(r.key);
    if (v.picked || ![ACTION.keep, ACTION.add, ACTION.update].includes(v.action)) continue;
    // rule 21: a beta not offered keeps its folder's files as they are, unless the owner moves it to the stable line
    if (away(r) && v.line !== "stable") continue;
    // rule 10: a file of its own that stays keeps its folder's files as they are, until its update is pressed
    if (v.action === ACTION.keep && ownFile(r, rows.headers)) continue;
    // rule 18: the files of the line the pack is on after the change
    const list = v.line && r.lineFiles && r.lineFiles[v.line] ? r.lineFiles[v.line] : r.files;
    if (!list || !list.length) continue;
    const coming = v.action !== ACTION.keep;
    // a pack that stays: its files known missing or different (a door that can read them); one that comes: each not known
    // the same by its SHA-256 (one found by its size alone goes on the list, and the change reads its SHA-256 before it
    // sends it: the same file is not sent again)
    const need = list.filter((f) => (f.state !== "on" || (coming && f.checked === false)) && (coming || rows.canPlace));
    if (!need.length) continue;
    if (rows.canPlace) {
      for (const f of need) place.push({ key: key(f.to), to: f.to, path: f.path, id: r.entry.id, entry: offerOf(r), bytes: f.bytes, sha256: f.sha256, replaces: f.state === "different", repair: !coming });
    } else {
      filesNeedBase = true;
      later.push({ id: r.entry.id, files: need.map((f) => f.to) });
    }
  }
  // rule 11: no base in this change whose door places them (none comes, or the page's own can't either): a problem, and
  // nothing named to follow
  if (filesNeedBase && !(baseComes && basePlaces(base))) {
    for (const l of later) problems.push(l.id + " has files for its folder that the open-field on your OP-1 can't put there, and this page has no newer open-field that can. Untick " + l.id + ".");
    stuck = later;
    later = [];
  }
  const baseFor = forceBase ? later.map((l) => l.id) : [];
  view.set(BASE, { ticked: true, locked: true, why: baseFor.length ? "the files of " + baseFor.join(", ") + " need it" : "every pack runs on it", action: baseComes ? ACTION.update : ACTION.keep });
  // the plan
  const send = [], remove = [], placed = new Map(), pickedOf = new Map();
  // a picked file keeps the unit's own name for the file it takes the place of, as an update does
  const sendPicked = (p, r) => {
    const replaces = r && r.unit ? r.unit.name : null;
    placed.set(p, { replaces, same: !!r && same(r) });
    if (r && same(r)) return;
    const s = { key: key(replaces ?? p.file), name: replaces ?? p.file, id: p.name, version: p.version, kind: ACTION.picked, entry: null, bytes: p.size, sha256: p.sha256, from: r && r.unit ? r.unitVersion : null, replaces, data: p.data };
    pickedOf.set(s, p);
    send.push(s);
  };
  for (const r of rows.listed) {
    const v = view.get(r.key);
    if (v.action === ACTION.remove) remove.push(r.unit.name);
    // an update keeps the unit's own name for the file, whatever its capitals, so that it takes the old file's place; the
    // file is that of the line the pack is on after the change (rules 16 and 17: the beta line's is its own entry)
    if ((v.action === ACTION.add || v.action === ACTION.update) && !v.notesOnly) {
      const offer = offerOf(r), beta = lineAfter(r) === "beta" || r.entry.stage === "beta";
      send.push({ key: r.key, name: r.unit ? r.unit.name : fileName(r.entry), id: r.entry.id, version: offer.version, kind: v.action, entry: offer, bytes: offer.bytes, sha256: offer.sha256, from: r.unitVersion,
        ...(beta ? { beta: true } : {}) });
    }
    if (taken.has(r.key)) sendPicked(taken.get(r.key), r);
  }
  for (const r of rows.others) {
    if (view.get(r.key).action === ACTION.remove) remove.push(r.unit.name);
    if (taken.has(r.key)) sendPicked(taken.get(r.key), r);
  }
  for (const p of fresh) sendPicked(p, null);
  // rule 8: every pack a picked file needs runs after the change. What runs then, by pack name: each file on the unit that
  // stays and the loader takes (by its header's name, else its listing id, else its file's name), each listed pack added,
  // and each picked file (a row a picked file takes counts as the picked pack, not as the file it replaces).
  const runs = new Set(picked.map((p) => key(p.name)));
  for (const r of [...rows.listed, ...rows.others]) {
    const v = view.get(r.key);
    if (v.picked || r.state === STATE.leftOut || (r.otherFirmware && v.action !== ACTION.update)) continue;
    if (r.unit ? v.action === ACTION.remove : v.action !== ACTION.add) continue;
    runs.add(key((r.unit && v.action !== ACTION.update && r.unit.headerName) || (r.entry ? r.entry.id : r.name.replace(/\.pack$/i, ""))));
  }
  for (const p of picked) {
    for (const n of p.needs ?? []) {
      if (n !== "base" && !runs.has(key(n))) problems.push(p.name + " needs the pack " + n + ", which isn't on your OP-1, in the list or among the files you picked.");
    }
  }
  if (baseComes) send.push({ key: BASE, name: BASE, id: "base", version: base.version, kind: "base", entry: null, bytes: base.size, sha256: base.sha256, from: rows.base.unitVersion });
  // rule 23: the notes files that ride, tied to their pack's file (it goes in their go), or, for a change that brings the
  // first base that reads them, those of the other listed packs that stay (untied: they go with the base)
  const notes = [];
  const unitBase = rows.base.unitVersion;
  const notesAfter = baseComes && base ? base.version : unitBase;
  // only when the door that carries the change places files: an older door refuses a change with any (rule 11)
  if (rows.canPlace && Number.isInteger(notesAfter) && notesAfter >= NOTES_BASE) {
    // a pack file sent: its notes file's name is its header's, read from its bytes when the page sends (notesAtSending)
    for (const s of send) {
      if ((s.kind !== ACTION.add && s.kind !== ACTION.update) || !s.entry) continue;
      const n = notesItem(s.entry, s.key, s.entry.id);
      if (n) notes.push(Object.assign(n, { tied: true, fromFile: true }));
    }
    // an update of the notes file alone: under the name the unit's file's header gives
    for (const r of rows.listed) {
      if (!view.get(r.key).notesOnly) continue;
      const n = notesItem(offerOf(r), r.key, r.unit.headerName);
      if (n) notes.push(Object.assign(n, { tied: true, alone: true }));
    }
    if (baseComes && !(Number.isInteger(unitBase) && unitBase >= NOTES_BASE)) {
      for (const r of rows.listed) {
        const v = view.get(r.key);
        if (!r.unit || v.picked || v.action !== ACTION.keep || r.otherFirmware) continue;
        const n = notesItem(offerOf(r), r.key, r.unit.headerName);
        if (n) notes.push(Object.assign(n, { tied: false }));
      }
    }
  }
  // rule 6: the pack files after the change
  const onUnit = [rows.base, ...rows.listed, ...rows.others].filter((r) => r.unit && r.unit.isPack).map((r) => r.unit.name.toLowerCase());
  const after = new Set(onUnit.filter((n) => !remove.some((x) => x.toLowerCase() === n)));
  for (const s of send) after.add(s.name.toLowerCase());
  const most = rows.packsMost ?? MOST_PACKS;
  if (after.size > most) problems.push("That would leave " + after.size + " packs on your OP-1, and it loads " + most + " at most. Untick a few.");
  const isNew = (s) => s.kind === ACTION.add || (s.kind === ACTION.picked && !s.replaces);
  const counts = {
    added: send.filter(isNew).length,
    updated: send.filter((s) => !isNew(s)).length,
    removed: remove.length,
    files: place.length,
    later: later.reduce((n, l) => n + l.files.length, 0),
    bytes: send.reduce((n, s) => n + (s.bytes || 0), 0) + place.reduce((n, f) => n + (f.bytes || 0), 0),
    packsAfter: after.size,
    betas: send.filter((s) => s.beta).length,
    notes: 0,
  };
  // rule 14: the change in the goes the door takes; rule 13's old names, each tied to the pack that takes its place
  const tied = new Map();
  for (const r of rows.others) {
    const v = view.get(r.key);
    if (r.formerOf && v.action === ACTION.remove && v.locked && !v.picked) tied.set(key(r.formerOf), [...(tied.get(key(r.formerOf)) ?? []), r.unit.name]);
  }
  const goes = splitGoes({ rows, listing, send, remove, place, forced, tied, pickedOf, most, notes });
  counts.notes = goes.first.notes.length + goes.next.notes.length;
  for (const s of goes.next.send) {
    if (view.has(s.key)) view.get(s.key).next = true;
    if (pickedOf.has(s)) placed.get(pickedOf.get(s)).next = true;
  }
  for (const n of goes.next.remove) if (view.has(key(n))) view.get(key(n)).next = true;
  for (const p of goes.next.place) { const r = rows.listed.find((x) => x.entry.id === p.id); if (r) view.get(r.key).next = true; }
  for (const n of goes.next.notes) if (n.alone && view.has(n.key)) view.get(n.key).next = true;
  return { view, plan: { send: goes.first.send, remove: goes.first.remove, place: goes.first.place, notes: goes.first.notes, notesLeft: goes.notesLeft, later, next: goes.next },
    problems, counts, baseComes, placed, baseFor, filesNeedBase, stuck,
    goes: countGoes(rows, goes.first, goes.next, base) };
}

// Rule 14: { first: { send, remove, place }, next: { send, remove, place, ids, counts } }, each list in the plan's own
// order (base.pack last). Removals that do not all fit make a first go of removals alone, the base and every file in the
// rest. Otherwise a group is a pack file with its own folder files, or a listed pack's repairs alone; it goes in the
// first go only whole, after the packs it needs that come in the same change, and after its old name's removal.
// Rule 23: a notes file tied to a pack file goes in that file's go and counts with it; the untied ones (a change that
// brings the first base that reads them) fill what the first go leaves, and those that don't fit are `notesLeft`.
// first.notes and next.notes: [{ key, id, name, path, entry }].
function splitGoes({ rows, listing, send, remove, place, forced, tied, pickedOf, most, notes = [] }) {
  const notesOf = new Map(notes.filter((n) => n.tied).map((n) => [n.key, n]));
  const maxWaiting = rows.maxWaiting ?? MOST_WAITING, maxRemovals = rows.maxRemovals ?? MOST_REMOVALS;
  // the removals: rule 13's old names first (their new pack waits for them), then the others
  const tiedNames = new Set([...tied.values()].flat().map(key));
  const byTie = [...remove.filter((n) => tiedNames.has(key(n))), ...remove.filter((n) => !tiedNames.has(key(n)))];
  const removeFirst = new Set(byTie.slice(0, maxRemovals).map(key));
  const removalsOnly = remove.length > maxRemovals;
  // the groups: rule 3's moves, then the picked files, then the listed packs' other files and repairs in the list's order
  const groups = [], dropped = [];
  const needsOf = (s) => (s.entry ? s.entry.needs ?? [] : (pickedOf.get(s) || {}).needs ?? []).filter((n) => n !== "base").map(key);
  for (const r of rows.listed) {
    const s = send.find((x) => x.key === r.key && (x.kind === ACTION.add || x.kind === ACTION.update));
    const own = place.filter((p) => p.id === r.entry.id);
    if (s) {
      const g = { id: key(s.id), send: [s], place: own.filter((p) => !p.repair), notes: notesOf.has(s.key) ? [notesOf.get(s.key)] : [], needs: needsOf(s), tier: s.kind === ACTION.update && forced.has(r.key) ? 1 : 3 };
      // a pack that fills a whole go by itself goes without its notes file: the page offers it as an update afterwards
      if (g.notes.length && g.send.length + g.place.length + g.notes.length > maxWaiting) { dropped.push(...g.notes); g.notes = []; }
      groups.push(g);
    } else if (notesOf.has(r.key) && notesOf.get(r.key).alone) groups.push({ id: null, send: [], place: [], notes: [notesOf.get(r.key)], needs: [], tier: 3 });
    const repairs = own.filter((p) => p.repair);
    if (repairs.length) groups.push({ id: null, send: [], place: repairs, needs: [], tier: 3 });
  }
  for (const s of send) if (s.kind === ACTION.picked) groups.push({ id: key(s.id), send: [s], place: [], needs: needsOf(s), tier: 2 });
  const ranked = groups.map((g, i) => ({ g, i })).sort((a, b) => a.g.tier - b.g.tier || a.i - b.i).map((x) => x.g);
  // a pack another needs goes before it, wherever its rank
  const byId = new Map(ranked.filter((g) => g.id).map((g) => [g.id, g]));
  const order = [], seen = new Set();
  const visit = (g) => { if (seen.has(g)) return; seen.add(g); for (const n of g.needs) if (byId.has(n)) visit(byId.get(n)); order.push(g); };
  for (const g of ranked) visit(g);
  // the first go: the base whenever it comes, then each group that fits, the packs after it never above the loader's most;
  // or the removals alone
  const base = removalsOnly ? null : send.find((s) => s.kind === "base");
  let files = base ? 1 : 0;
  const packs = new Set([rows.base, ...rows.listed, ...rows.others].filter((r) => r.unit && r.unit.isPack).map((r) => key(r.unit.name)).filter((n) => !removeFirst.has(n)));
  if (base) packs.add(key(base.name));
  const taken = new Set(), takenIds = new Set();
  const fits = (g) => {
    if ((tied.get(g.id) ?? []).some((n) => !removeFirst.has(key(n)))) return false;
    if (g.needs.some((n) => byId.has(n) && !takenIds.has(n))) return false;
    if (files + g.send.length + g.place.length + (g.notes || []).length > maxWaiting) return false;
    const grow = new Set(g.send.map((s) => key(s.name)).filter((n) => !packs.has(n))).size;
    return !grow || packs.size + grow <= most;
  };
  const take = (g) => { taken.add(g); if (g.id) takenIds.add(g.id); files += g.send.length + g.place.length + (g.notes || []).length; for (const s of g.send) packs.add(key(s.name)); };
  if (!removalsOnly) for (const g of order) if (fits(g)) take(g);
  // nothing fits at all (a door that says fewer files than one pack has): the first group goes, for the door to refuse
  if (!taken.size && !base && !removeFirst.size && order.length) take(order[0]);
  // rule 23: the untied notes files go with the base, in what room the first go has left (a first go of removals alone
  // has no base: the next go, which brings it, plans them afresh)
  const untiedFirst = [], notesLeft = [...dropped];
  if (!removalsOnly) for (const n of notes.filter((x) => !x.tied)) { if (files + 1 <= maxWaiting) { untiedFirst.push(n); files++; } else notesLeft.push(n); }
  const sendFirst = new Set([...taken].flatMap((g) => g.send)), placeFirst = new Set([...taken].flatMap((g) => g.place));
  const notesFirst = new Set([...taken].flatMap((g) => g.notes || []));
  const plain = (n) => ({ key: n.key, id: n.id, name: n.name, path: n.path, entry: n.entry, ...(n.fromFile ? { fromFile: true } : {}), ...(n.alone ? { alone: true } : {}) });
  const baseFirst = (s) => s.kind === "base" && !removalsOnly;
  const first = { send: send.filter((s) => baseFirst(s) || sendFirst.has(s)), remove: remove.filter((n) => removeFirst.has(key(n))), place: place.filter((p) => placeFirst.has(p)),
    notes: [...notes.filter((n) => notesFirst.has(n)), ...untiedFirst].map(plain) };
  const rest = { send: send.filter((s) => !baseFirst(s) && !sendFirst.has(s)), remove: remove.filter((n) => !removeFirst.has(key(n))), place: place.filter((p) => !placeFirst.has(p)),
    notes: notes.filter((n) => n.tied && !notesFirst.has(n) && !dropped.includes(n)).map(plain) };
  const ids = [...new Set([...rest.send.map((s) => s.id), ...rest.place.map((p) => p.id), ...rest.notes.filter((n) => n.alone).map((n) => n.id), ...rest.remove])];
  const isNew = (s) => s.kind === ACTION.add || (s.kind === ACTION.picked && !s.replaces);
  rest.ids = ids;
  rest.counts = { added: rest.send.filter(isNew).length, updated: rest.send.filter((s) => !isNew(s)).length, removed: rest.remove.length, files: rest.place.length };
  return { first, next: rest, notesLeft: notesLeft.map(plain) };
}

// Rule 14: how many goes the whole change takes. The first as split; after it the caps of the door then on the unit: the
// page's own base's once it has come in a go (baseCaps), else the unit's own; a go of removals alone while they don't all
// fit, else the removals left, the base if it waits and the files up to the caps. A count for the words: a pack whose
// folder files don't fit what is left of a go can make one more.
function countGoes(rows, first, rest, base) {
  if (!nextWaits(rest)) return 1;
  let caps = first.send.some((s) => s.kind === "base") ? baseCaps(base) : { maxWaiting: rows.maxWaiting ?? MOST_WAITING, maxRemovals: rows.maxRemovals ?? MOST_REMOVALS };
  let baseWaits = rest.send.some((s) => s.kind === "base");
  let files = rest.send.length + rest.place.length + (rest.notes || []).length - (baseWaits ? 1 : 0), off = rest.remove.length, goes = 1;
  while (files > 0 || off > 0 || baseWaits) {
    goes++;
    if (off > caps.maxRemovals) { off -= caps.maxRemovals; continue; }
    off = 0;
    const room = caps.maxWaiting - (baseWaits ? 1 : 0);
    files -= Math.min(files, Math.max(0, room));
    if (baseWaits) { baseWaits = false; caps = baseCaps(base); }
  }
  return goes;
}

// Rule 14: "two goes", "three goes", "12 goes".
export function goesName(n) {
  const words = ["one go", "two goes", "three goes", "four goes", "five goes", "six goes", "seven goes", "eight goes", "nine goes", "ten goes"];
  return n >= 1 && n <= 10 ? words[n - 1] : n + " goes";
}

// Rule 14: whether a plan's rest (plan.next, or a record's next) holds anything.
export function nextWaits(next) {
  if (!next || typeof next !== "object") return false;
  return ["send", "remove", "place", "notes", "add", "update", "picked", "repair"].some((k) => Array.isArray(next[k]) && next[k].length > 0);
}

// Rule 14: the rest as the change's record keeps it, by ids: { add: [ids], update: [ids, "base" for the page's base],
// picked: [pack names], remove: [file names], repair: [ids] }, or null when it all goes in one. Rules 17 and 21: with
// lines { id: "beta" | "stable" } when the rest holds a pack with a beta line, the line each such pack goes on (a press
// on its switch, the beta side's press that adds it, or the line it stays on), for the later go to hold. door.mjs's
// makeRecord keeps the five lists only: the page puts `lines` in the record itself (index.html, its saveRecord).
export function nextRecord(resolved) {
  const n = resolved && resolved.plan && resolved.plan.next;
  if (!nextWaits(n)) return null;
  const ids = (kind) => n.send.filter((s) => s.kind === kind).map((s) => s.id);
  const sentIds = new Set(n.send.map((s) => s.id));
  const lines = {};
  for (const s of n.send) {
    const v = (s.kind === ACTION.add || s.kind === ACTION.update) && resolved.view ? resolved.view.get(s.key) : null;
    if (v && v.line) lines[s.id] = v.line;
  }
  // rule 23: an update of a notes file alone is kept as the pack's update: after the restart it is asked again
  const alone = (n.notes || []).filter((x) => x.alone).map((x) => x.id);
  return { add: ids(ACTION.add), update: [...ids(ACTION.update), ...alone, ...(n.send.some((s) => s.kind === "base") ? ["base"] : [])], picked: ids(ACTION.picked), remove: n.remove.slice(),
    repair: [...new Set(n.place.filter((p) => p.repair && !sentIds.has(p.id)).map((p) => p.id))], ...(Object.keys(lines).length ? { lines } : {}) };
}

// Rule 14: the ticks after the restart, the unit read again: as the page starts (initialChoices), with the rest of the
// record ticked again (its adds ticked, its updates asked, the base's too, its removals unticked). A repair needs no tick
// (rule 10), and a picked file comes from the page's own memory. Rules 17 and 21: each pack of the record's `lines` goes
// on that line: its switch pressed again where the unit's file is on the other line (or the pack is not on the unit and
// goes on the beta line); where that line isn't offered now, it is neither added nor updated (no other line instead).
// A beta not offered (rule 21) is moved by nothing but such a press.
export function nextChoices(rows, next) {
  const c = initialChoices(rows);
  if (!next) return c;
  const rowOf = (id) => rows.listed.find((r) => r.entry.id === id);
  for (const id of Array.isArray(next.add) ? next.add : []) { const r = rowOf(id); if (r) c.ticked.add(r.key); }
  for (const id of Array.isArray(next.update) ? next.update : []) {
    if (id === "base") { c.updates.add(BASE); continue; }
    const r = rowOf(id);
    if (r) { c.ticked.add(r.key); c.updates.add(r.key); }
    // rule 23: the update of a pack whose own file is current is its notes file's: it goes as it was asked
    if (r && r.state === STATE.on && r.notesPath) c.notes.add(r.key);
  }
  for (const n of Array.isArray(next.remove) ? next.remove : []) c.ticked.delete(key(n));
  const lines = next.lines && typeof next.lines === "object" && !Array.isArray(next.lines) ? next.lines : {};
  for (const [id, line] of Object.entries(lines)) {
    const r = rowOf(id);
    if (!r || (line !== "beta" && line !== "stable")) continue;
    const now = r.state === STATE.betaOff ? "beta" : r.line ?? "stable";
    if (now === line) continue;
    if (switched(r)) c.lines.add(r.key);
    else { if (!r.unit) c.ticked.delete(r.key); c.updates.delete(r.key); }
  }
  return c;
}

// Rule 14: the whole change, both goes, as one plan { send, remove, place } (the room after it, for one).
export function wholePlan(plan) {
  const n = (plan && plan.next) || {};
  return Object.assign({}, plan, { send: [...plan.send, ...(n.send || [])], remove: [...plan.remove, ...(n.remove || [])], place: [...(plan.place || []), ...(n.place || [])],
    notes: [...(plan.notes || []), ...(n.notes || [])] });
}

// Rule 14: the line under a row whose part of the change goes in a later go, or "".
export function nextWords(row, resolved) {
  const v = row && resolved ? resolved.view.get(row.key) : null;
  if (!v || !v.next) return "";
  const when = (resolved.goes ?? 2) > 2 ? " in a later go, right after a restart" : " in a second go, right after the restart";
  if (v.action === ACTION.remove) return "comes off" + when;
  if (v.action === ACTION.add) return "goes on" + when;
  if (v.action === ACTION.update) return "its update goes on" + when;
  if (v.action === ACTION.picked) return "your file goes on" + when;
  return "its files go on" + when;
}

// Rule 14: the words before a change that goes in two goes or more, or "" for one go.
export function goesWords(rows, resolved) {
  const plan = resolved && resolved.plan;
  if (!plan || !nextWaits(plan.next)) return "";
  const n = plan.next, goes = Math.max(2, resolved.goes ?? 2);
  const part = (files, off, withBase) => {
    const f = withBase ? files - 1 : files;
    const bits = [];
    if (withBase) bits.push("the base");
    if (f) bits.push(f + (f === 1 ? " file" : " files"));
    if (off) bits.push(off + (off === 1 ? " pack taken off" : " packs taken off"));
    return bits.length > 1 ? bits.slice(0, -1).join(", ") + " and " + bits[bits.length - 1] : bits[0];
  };
  const rest = part(n.send.length + n.place.length + (n.notes || []).length, n.remove.length, n.send.some((s) => s.kind === "base"));
  return "Your OP-1 takes " + rows.maxWaiting + " files and " + rows.maxRemovals + " removals in one change, so this goes in " + goesName(goes) + ": " +
    part(plan.send.length + plan.place.length + (plan.notes || []).length, plan.remove.length, plan.send.some((s) => s.kind === "base")) + " now, then " +
    (goes === 2 ? rest + " right after it restarts" : rest + " over the next " + goesName(goes - 1) + ", each right after a restart") + ". It asks for T1 each time.";
}

// Rule 14: the words of a later go, sent by itself after the restart: go is its number (the record before it said
// go - 1), and resolved its own plan, whose goes count on from it.
export function restGoWords(go, resolved) {
  const done = Math.max(1, go - 1), total = done + Math.max(1, (resolved && resolved.goes) || 1);
  return (done === 1 ? "The first go is on your OP-1." : "The first " + goesName(done).replace(/ goes?$/, "") + " goes are on your OP-1.") +
    (total === done + 1 ? " Now the rest" : " Now go " + (done + 1) + " of " + total) + ": nothing changes until you press T1 on your OP-1 again.";
}

// Whether a plan changes anything: files to send, packs to take off, or files of packs' folders to place.
export function planWaits(resolved) {
  return !!resolved && !!(resolved.plan.send.length || resolved.plan.remove.length || (resolved.plan.place || []).length || (resolved.plan.notes || []).length);
}

// The line under a listed pack's tile about its files for its folder (rules 10 to 12), or "".
export function filesWords(row, resolved) {
  if (!row || !row.files || !row.files.length || !resolved) return "";
  const v = resolved.view.get(row.key);
  const names = (list) => { const n = list.map((f) => f.to.split("/").pop()); return n.length === 1 ? n[0] : n.slice(0, -1).join(", ") + " and " + n[n.length - 1]; };
  if (v && v.action === ACTION.remove) {
    const on = row.files.filter((f) => f.state === "on" || f.state === "different");
    return on.length ? names(on) + (on.length === 1 ? " stays" : " stay") + " on your OP-1, in its folder" : "";
  }
  const later = (resolved.plan.later || []).find((l) => l.id === row.entry.id);
  if (later) return names(later.files.map((to) => ({ to }))) + (later.files.length === 1 ? " goes" : " go") + " on right after the restart, once the new base is on";
  // rule 11: no base in this change can place them
  const stuck = (resolved.stuck || []).find((l) => l.id === row.entry.id);
  if (stuck) return names(stuck.files.map((to) => ({ to }))) + " can't go in its folder yet: neither the open-field on your OP-1 nor this page's can put " + (stuck.files.length === 1 ? "it" : "them") + " there";
  const mine = (resolved.plan.place || []).filter((p) => p.id === row.entry.id && p.repair);
  const missing = mine.filter((p) => !p.replaces), other = mine.filter((p) => p.replaces);
  const parts = [];
  if (missing.length) parts.push(names(missing) + (missing.length === 1 ? " isn't" : " aren't") + " on your OP-1");
  if (other.length) parts.push(names(other) + " on your OP-1 " + (other.length === 1 ? "isn't" : "aren't") + " the list's");
  return parts.length ? parts.join(", and ") + ": your next send puts " + (mine.length === 1 ? "it" : "them") + " there" : "";
}

// The changes waiting, as short lines for the bar: [{ sign: "+" | "↑" | "−", text }], a beta's (rule 20) also with
// mark: "beta", said after its text ("grain v4" and the mark: "grain v4 beta"), and in the rest of a change over the
// door's caps (rule 14) with after: ", right after the restart", said after its mark.
export function changeLines(rows, resolved) {
  const out = [];
  const name = (s) => s.replace(/\.pack$/i, "");
  const after = ", right after the restart";
  const sends = (list, tail) => {
    for (const s of list) {
      // a beta's (rule 20): its words, its mark, then a later go's words apart (`after`), so the mark stays by its name
      if (s.beta && (s.kind === "add" || s.kind === "update")) out.push({ sign: s.kind === "add" ? "+" : "↑", text: s.id + " v" + s.version, mark: "beta", ...(tail ? { after: tail } : {}) });
      else if (s.kind === "add") out.push({ sign: "+", text: s.id + tail });
      else if (s.kind === ACTION.picked) out.push({ sign: s.replaces ? "↑" : "+", text: s.id + " (your file)" + tail });
      else if (s.kind === "base") out.push({ sign: "↑", text: "base " + (s.from ?? "?") + " → " + s.version + tail });
      else out.push({ sign: "↑", text: s.id + (s.from !== null && s.from !== undefined ? " " + s.from + " → " + s.version : " → v" + s.version) + tail });
    }
  };
  const removals = (list, sentList, tail) => {
    const sent = new Set(sentList.map((s) => s.name.toLowerCase()));
    for (const r of list) if (!sent.has(r.toLowerCase())) out.push({ sign: "−", text: name(r) + tail });
  };
  sends(resolved.plan.send, "");
  // rule 23: an update of a pack's notes file alone
  const alone = (list, tail) => { for (const n of list || []) if (n.alone) out.push({ sign: "↑", text: n.id + " " + NOTES_NEWS_WORD + tail }); };
  alone(resolved.plan.notes, "");
  // rules 9 to 11: each file of a pack's folder with its folder, and those that go on after the restart
  for (const p of resolved.plan.place || []) out.push({ sign: p.replaces ? "↑" : "+", text: pathWords(p.to) });
  for (const l of resolved.plan.later || []) for (const to of l.files) out.push({ sign: "+", text: pathWords(to) + after });
  removals(resolved.plan.remove, resolved.plan.send, "");
  // rule 14: the rest, in a second go right after the restart
  const n = resolved.plan.next;
  if (nextWaits(n)) {
    sends(n.send, after);
    alone(n.notes, after);
    for (const p of n.place) out.push({ sign: p.replaces ? "↑" : "+", text: pathWords(p.to) + after });
    removals(n.remove, n.send, after);
  }
  return out;
}

// Rule 20: the bar's one line when betas go, "2 betas · if your OP-1 won't start, hold help while switching on"; "" for
// none. Those of every go (rule 14).
export function betaBarWords(resolved) {
  const n = resolved ? wholePlan(resolved.plan).send.filter((s) => s.beta).length : 0;
  return n ? n + (n === 1 ? " beta" : " betas") + " · if your OP-1 won't start, hold help while switching on" : "";
}

// About how long a change takes over USB, in whole seconds: the files at about 250 kB a second, their check on the unit,
// the asking, and a second for each file of a pack's folder (its hash 02 before it goes).
export function secondsFor(bytes, files = 0) { return Math.max(3, Math.round(bytes / 250000 + bytes / 2000000 + 2 + files)); }

// The short words of a row's state, for its tile. Rules 16 and 17: a file on the beta line is said as the beta's, and
// a move to the other line as queued.
export function stateWords(row, v) {
  if (v && v.action === ACTION.remove) return "coming off";
  if (v && v.action === ACTION.picked) return "your file goes in its place";
  if (row.otherFirmware) return "made for another OS version, so your OP-1 leaves it out";
  const has = row.unitVersion !== null && row.unitVersion !== undefined;
  if (v && v.moving) {
    return v.line === "beta" ? (has ? "v" + row.unitVersion : "a different file") + " on your OP-1 · beta v" + row.betaVersion + " queued"
      : "beta v" + row.unitVersion + " on your OP-1 · stable v" + row.stableVersion + " queued";
  }
  if (row.state === STATE.betaOff) return "beta v" + row.unitVersion + " on your OP-1";   // betaWhy says why there's no update
  if (row.line === "beta") {
    if (row.state === STATE.on) return "beta v" + row.unitVersion + " on your OP-1";
    if (row.state === STATE.update) return "beta v" + row.unitVersion + " on your OP-1 · v" + row.offerVersion + " is out";
    if (row.unitVersion > row.offerVersion) return "v" + row.unitVersion + " on your OP-1 · the list has an older beta v" + row.offerVersion;
    return "beta v" + row.unitVersion + " on your OP-1, not the list's file";
  }
  switch (row.state) {
    case STATE.on: return "on your OP-1";
    case STATE.update: return (row.unitVersion !== null ? "v" + row.unitVersion + " on your OP-1 · " : "") + "v" + row.offerVersion + " is out";
    case STATE.different:
      // the owner's ask (2026-11-20): when a change is offered, say plainly which version is on the unit and which the list has
      if (row.unitVersion === null || row.unitVersion === undefined) return "a different file on your OP-1 · the list has v" + row.offerVersion;
      if (row.unitVersion < row.offerVersion) return "v" + row.unitVersion + " on your OP-1 · v" + row.offerVersion + " is out";
      if (row.unitVersion > row.offerVersion) return "v" + row.unitVersion + " on your OP-1 · the list has an older v" + row.offerVersion;
      return "v" + row.unitVersion + " on your OP-1, not the list's file";
    case STATE.absent: return "not on it";
    case STATE.notListed: return "on your OP-1, not in the list";
    case STATE.leftOut: return "left out at the start";
    default: return "";
  }
}

// A listed row's update button (its tile's, what's new's), by what it does: { label, queued }, the words before and once
// pressed. Up to a newer version ("update to v9 ↑"), back to an older one ("go back to v8 ↓"), or the list's own file of
// the same version ("use the list's v9"); on the beta line the same of the beta's file ("update to beta v14 ↑").
export function updateWords(row) {
  if (notesUpdate(row)) return { label: "update ↑", queued: "queued ↑" };     // rule 23: its notes file alone
  const v = (row.line === "beta" ? "beta v" : "v") + row.offerVersion;
  const known = row.unitVersion !== null && row.unitVersion !== undefined;
  const back = known && row.unitVersion > row.offerVersion, same = !known || row.unitVersion === row.offerVersion;
  const arrow = back ? " ↓" : same ? "" : " ↑";
  return { label: back ? "go back to " + v + arrow : same ? "use the list's " + v : "update to " + v + arrow, queued: v + " queued" + arrow };
}

// Rules 16 and 17: the switch of a pack with a beta line, for its tile; null for a pack with none. entry: the offered
// entry; row, v and choices when a unit is read (none: the switch only says both lines exist). { stable: "stable v12",
// beta: "beta v13", here: the side the unit has ("stable", "beta", or null), press: the side that is the button (null
// with no unit), label ("beta v13 ↑" or "stable v12 ↓"), queued (pressed, until a second press), disabled (the pack is
// coming off, or a picked file takes its place), title (the button's tooltip), tip (the switch's) }.
export function betaSwitch({ entry, row = null, v = null, choices = null, today = new Date() }) {
  const line = betaLine(entry);
  if (!line && row && row.state === STATE.betaOff) return awaySwitch(entry, row, v, choices);
  if (!line) return null;
  const day = buildDayWords(betaDay(entry), today);
  const out = { stable: "stable v" + entry.version, beta: "beta v" + line.version, here: null, press: null, label: "", queued: false, disabled: false, title: "",
    tip: "The beta comes straight from " + entry.author + "'s branch " + line.follow + (day ? ", last build " + day : "") + ": its builds reach this page without a review." };
  if (!row) return out;
  out.here = row.line;
  out.press = row.line === "beta" ? "stable" : "beta";
  out.label = out.press === "beta" ? out.beta + " ↑" : out.stable + " ↓";
  out.queued = !!(choices && choices.lines && choices.lines.has(row.key));
  out.disabled = !!(v && (v.picked || v.action === ACTION.remove));
  const has = row.unitVersion !== null && row.unitVersion !== undefined;
  if (out.press === "beta") {
    out.title = !out.queued ? "put " + entry.author + "'s beta v" + line.version + " on your OP-1 (" + (day ? "last build " + day + ", " : "") + "not reviewed)"
      : row.unit ? "press again to stay on " + (has ? "v" + row.unitVersion : "the stable line") : "press again to undo";
  } else out.title = !out.queued ? "go back to the listed v" + entry.version : "press again to stay on beta v" + row.unitVersion;
  return out;
}

// Rule 21: the switch of a pack whose beta line isn't offered this time, its file on that line: the dot on the beta side
// (the unit's version), the stable side the button; the same fields as betaSwitch's.
function awaySwitch(entry, row, v, choices) {
  const queued = !!(choices && choices.lines && choices.lines.has(row.key)), beta = "beta v" + row.unitVersion, stable = "stable v" + entry.version;
  return { stable, beta, here: "beta", press: "stable", label: stable + " ↓", queued, disabled: !!(v && (v.picked || v.action === ACTION.remove)),
    title: queued ? "press again to stay on " + beta : "go back to the listed v" + entry.version,
    tip: entry.author + "'s beta" + (entry.betaOff ? " (branch " + entry.betaOff + ")" : "") + " isn't offered today: your OP-1 keeps " + beta + " until you go back to v" + entry.version + "." };
}

// Whether a row has a switch to press (rule 17, rule 21).
function switched(row) {
  return !!row && ((row.betaVersion !== null && row.betaVersion !== undefined) || row.state === STATE.betaOff);
}

// The "why" line a beta gives its tile, or "": a pack still being worked on, or a beta file, waiting to go on (rules 15
// and 17); a beta on the unit whose beta isn't offered this visit, why it has no update (rule 21); a beta on the unit
// with the stable side offered, what going back can cost (rule 16).
export function betaWhy(row, v) {
  if (!row || (v && (v.action === ACTION.remove || v.picked))) return "";
  const goes = v && (v.action === ACTION.add || v.moving);
  if (goes && (row.stage || v.line === "beta")) return "Still being worked on: it may misbehave.";
  if (row.state === STATE.betaOff && !(v && v.moving)) return "Its beta isn't offered today.";
  if (row.line === "beta") return "v" + row.stableVersion + " may not read what the beta saved.";
  return "";
}

// What an other row's file is, for its line among the files also on the unit: a name the loader leaves out; the old
// name of a listed pack (rule 13); a pack whose entry is retired, no longer in the listing; a file it does not know.
// Any other file it knows keeps the words it had before rule 13 (an example's).
export function otherWords(row) {
  if (row.state === STATE.leftOut) return "left out at the start";
  if (row.formerOf) return row.formerId + ", the old name of " + row.formerOf;
  if (!row.knownId) return "not in the listing";
  if (row.knownStatus === "retired") return row.knownId + ", no longer in the listing";
  return row.knownId + ", an example for pack authors";
}

// The retired packs whose file is on the unit, each once, as readListing's `retired` names them ({id, note}). A file
// is a retired pack's by the name its header holds; with none read, by the pack its SHA-256 is known as; with neither,
// by its file's name (rule 13's order). The old name of a listed pack keeps rule 13's words.
export function retiredOnUnit(listing, rows) {
  const found = new Set();
  for (const row of rows.others) {
    if (row.state !== STATE.notListed || row.formerOf) continue;
    const name = row.unit.headerName || row.knownId || (row.key.endsWith(".pack") ? row.key.slice(0, -5) : "");
    const entry = listing.retired.get(name.toLowerCase());
    if (entry) found.add(entry);
  }
  return [...found];
}

// Where an other row's file comes from, beside otherWords: for the old name of a listed pack, that the new one takes
// its place (it comes off with it), or that it will while it stays; one the owner takes off himself, as any other.
export function otherSource(row, v) {
  if (row.state === STATE.leftOut) return "take it off in disk mode";
  if (row.formerOf && v && v.action === ACTION.remove && v.locked) return row.formerOf + " takes its place";
  if (row.formerOf && !(v && v.action === ACTION.remove)) return "comes off when " + row.formerOf + " goes on";
  return "source unknown to this page";
}

// The colour of a row's dot, by the four knobs: blue on the unit, ochre an update (or a move to the other line, rule
// 17), grey not on it, red coming off.
export function stateColour(row, v) {
  if (v && v.action === ACTION.remove) return "red";
  if (row.state === STATE.update || notesUpdate(row) || (v && (v.action === ACTION.picked || v.moving))) return "ochre";
  if (row.state === STATE.absent || row.state === STATE.leftOut || row.otherFirmware) return "grey";
  return "blue";
}

// The base's words for the header: its release on the unit and the page's.
export function baseWords(rows) {
  const b = rows.base;
  if (b.state === STATE.on) return "open-field " + (b.unitRelease || "?") + " on your OP-1";
  if (b.state === STATE.update) return "open-field " + (b.unitRelease || "?") + " on your OP-1 · " + b.offerRelease + " is out";
  if (b.state === STATE.different) return "open-field " + (b.unitRelease || "?") + " on your OP-1, a base this page didn't bring" + (b.offerRelease ? " (this page has " + b.offerRelease + ")" : "");
  return "no base.pack on your OP-1";
}

// What's new: the rows with an update out for a unit whose version is known, the base first, then the listed packs in
// their order: [{ key, kind: "base" | "listed", id, from, to, fromWords, toWords, changes }]. A listed row is one whose
// update is offered and whose version on the unit is a number below the listing's. notes: Map row key -> that row's
// clean notes (catalog.mjs's changesOf or downloadChanges), absent where they are not known; changes are those after
// the unit's version up to the one offered (catalog.mjs's changesSince).
// Rule 19: a row on the beta line takes the beta's notes (read from its branch when the page opened, its beta line's
// `notes`), a pack still being worked on its own when `notes` has none; both carry beta: true.
export function newsRows(rows, notes = new Map()) {
  const out = [];
  const one = (r, kind, id, fromWords, toWords, list = notes.get(r.key) || [], beta = false) => ({ key: r.key, kind, id, from: r.unitVersion, to: r.offerVersion, fromWords, toWords,
    changes: changesSince(list, r.unitVersion, r.offerVersion), ...(beta ? { beta: true } : {}) });
  const b = rows && rows.base;
  if (b && b.state === STATE.update) out.push(one(b, "base", "open-field", b.unitRelease || "?", b.offerRelease));
  for (const r of (rows && rows.listed) || []) {
    // rule 23: an update of the notes file alone: "manual" where a version's change shows, one line for its notes
    if (notesUpdate(r)) {
      const entry = r.line === "beta" && betaLine(r.entry) ? betaLine(r.entry) : r.entry;
      out.push({ key: r.key, kind: "listed", id: r.entry.id, from: r.unitVersion, to: r.offerVersion, fromWords: "", toWords: "", changes: [], notesOnly: true,
        words: NOTES_NEWS_WORD, line: unitManualPath(entry) ? NOTES_NEWS_LINE.manual : NOTES_NEWS_LINE.facts });
      continue;
    }
    if (!updateOffered(r) || typeof r.unitVersion !== "number" || typeof r.offerVersion !== "number" || !(r.unitVersion < r.offerVersion)) continue;
    const line = r.line === "beta" ? betaLine(r.entry) : null;
    const list = line ? (Array.isArray(line.notes) ? line.notes : []) : notes.get(r.key) || (r.stage && Array.isArray(r.entry.notes) ? r.entry.notes : null) || [];
    out.push(one(r, "listed", r.entry.id, "v" + r.unitVersion, "v" + r.offerVersion, list, !!line || !!r.stage));
  }
  return out;
}

// The words of what's new's head line: "open-field and 4 packs have updates out", "1 pack has an update out"; "" for none.
export function newsWords(news) {
  const list = news || [];
  const base = list.some((n) => n.kind === "base"), packs = list.filter((n) => n.kind !== "base").length;
  const packWords = packs + (packs === 1 ? " pack" : " packs");
  if (base && packs) return "open-field and " + packWords + " have updates out";
  if (base) return "open-field has an update out";
  if (packs) return packWords + (packs === 1 ? " has an update out" : " have updates out");
  return "";
}

// ---- rule 23: the packs' notes files for the unit -------------------------------------------------------------------

// The first base that reads a pack's notes file (its PACKS page). Change it with that release if it is another.
export const NOTES_BASE = 85;
export const NOTES_FOLDER = "manuals";
// The page's words for an update of a notes file alone: in what's new, "manual" where a version's change shows, and its
// one line, by whether its entry names a manual.
export const NOTES_NEWS_WORD = "manual";
export const NOTES_NEWS_LINE = Object.freeze({
  manual: "Its description and manual, to read on your OP-1 itself.",
  facts: "Its description, to read on your OP-1 itself.",
});
export function notesLeftOutWords(id) { return "no manual sent for " + id + ": it could not be read"; }

// The path of a pack's notes file under user/pf/: `manuals/<name>.ofn`, name the pack's name on the unit as its pack
// file's header gives it (bytes 40 to 55), kept exactly: the unit looks for that name.
export function notesPath(name) { return NOTES_FOLDER + "/" + name + ".ofn"; }

// The pack's name a pack file's header gives (bytes 40 to 55, its zeros at the end dropped), kept exactly; null for
// bytes too short to hold it or a name that isn't printable ASCII.
export function packFileName(bytes) {
  if (!(bytes instanceof Uint8Array) || bytes.length < 56) return null;
  let end = 56;
  while (end > 40 && bytes[end - 1] === 0) end--;
  const raw = bytes.subarray(40, end);
  if (!raw.length || raw.some((b) => b < 0x20 || b > 0x7e)) return null;
  return String.fromCharCode(...raw);
}

// A listed entry's notes item { key, id, name, path, entry } under the pack's name on the unit, or null when there is no
// name or it makes no path the door takes.
function notesItem(entry, rowKey, name) {
  if (!entry || typeof entry.id !== "string" || typeof name !== "string" || !name) return null;
  const path = notesPath(name);
  return checkPath(path) ? null : { key: rowKey, id: entry.id, name, path, entry };
}

// Rule 23 when the page sends: the plan's notes items as they go. None when the door can't place files (canPlace: the
// client's own word, door.mjs's canPlace()). An item tied to a pack file sent (`fromFile`) takes its name from that
// file's header: sent, the pack files about to go [{ id, data }]. { items, leftOut: [{ id, why }] }: an item whose pack
// file isn't there, whose header gives no name, or whose name makes no path the door takes is left out.
export function notesAtSending(notes, { canPlace = false, sent = [] } = {}) {
  const items = [], leftOut = [];
  for (const n of notes || []) {
    if (!canPlace) { leftOut.push({ id: n.id, why: "the open-field on your OP-1 can't put files in a pack's folder" }); continue; }
    if (!n.fromFile) { items.push(n); continue; }
    const file = (sent || []).find((s) => s.id === n.id && s.data instanceof Uint8Array);
    const name = file ? packFileName(file.data) : null;
    const item = name ? notesItem(n.entry, n.key, name) : null;
    if (item) items.push(item);
    else leftOut.push({ id: n.id, why: !file ? "its pack file isn't in this change" : !name ? "its pack file's header gives no name" : "its name " + JSON.stringify(name) + " makes no path the door takes" });
  }
  return { items, leftOut };
}

// Whether the unit's base reads notes files and its door places them: only then has a pack a notes update. hello: door.mjs's.
export function notesShown(hello) {
  return !!hello && hello.canPlace === true && Number.isInteger(hello.baseVersion) && hello.baseVersion >= NOTES_BASE;
}

// A listed row's notes item, under the name its file's header gives (the door's list), the entry of the line its file is
// on (rule 16); null for a pack not on the unit, a file made for another firmware (the loader leaves it out), a beta not
// offered (rule 21), a file whose header wasn't read, or a name that makes no path the door takes.
function notesItemOf(r) {
  if (!r || r.kind !== "listed" || !r.unit || r.otherFirmware || r.state === STATE.betaOff) return null;
  return notesItem(r.line === "beta" && betaLine(r.entry) ? betaLine(r.entry) : r.entry, r.key, r.unit.headerName);
}

// The listed packs on the unit, each as its notes item: those the quiet check goes through. rows: readRows'.
export function notesOnUnit(rows) {
  return ((rows && rows.listed) || []).map(notesItemOf).filter(Boolean);
}

// ---- reading the unit: the scan the owner waits for, which asks nothing about notes files ----------------------------

// The reading of the unit at a connect and after a restart, through the door's client (door.mjs's DoorClient, or any
// object of the same calls): the list of user/pk with each file's header when the door gives them, the SHA-256 of the
// files rule 22 reads, and hash 02's first answer for each listed pack's own folder files (rule 10). Not one message
// about notes files: those are the quiet check's (notesCheck), after the unit is shown. listing, base, reuse, picked: as
// fingerprintPlan's; onStep(words) as it goes. { list, fp, files: unitFiles', placed }.
// Read with no listing, every pack file would be fingerprinted on the unit, none of them being known (rule 22): a
// connect pressed before the page's own files have come waits for them first (filesFirst).
export async function scanUnit(client, { listing = null, base = null, reuse = [], picked = [], onStep = () => {} } = {}) {
  const headers = client.canHeader();
  const list = await client.listPacks(0, false, headers);
  const fp = fingerprintPlan({ list, listing, base, hello: client.hello, headers, reuse, picked });
  const hashes = [...fp.reused];
  const refused = (err, kinds) => err instanceof DoorError && kinds.includes(err.kind);
  let n = 0;
  for (const e of fp.read) {
    onStep("Reading " + e.name + " on your OP-1 (" + (++n) + " of " + fp.read.length + ")…");
    try { hashes.push(await client.hashPack(e.name)); }
    catch (err) { if (refused(err, ["unreadable", "name", "status"])) hashes.push({ name: e.name, error: err.message }); else throw err; }
  }
  const files = unitFiles(list, hashes, fp.assumed);
  const placed = [];
  if (client.canPlace() && listing) for (const to of pathsToRead(listing, files)) {
    onStep("Looking for " + to + " on your OP-1…");
    try { placed.push(await client.sizePlaced(to)); }
    catch (err) { if (refused(err, ["name", "status"])) placed.push({ path: to, error: err.message }); else throw err; }
  }
  return { list, fp, files, placed };
}

// How long a connect waits for the page's own files (the listing, its followed packs resolved): their own limit, and
// five seconds for the rest of what the page loads.
export const FILES_WAIT = FOLLOWED_WAIT + 5000;
// A connect pressed before the page's own files have come: waited for before any link to the unit is opened, so that
// the reading asks what a later connect asks. here(): whether the files have come; came: a promise settled when they
// do; listed(): whether they came with a listing; onWait(): once, when the wait begins. "ready" (read the unit),
// "late" (not come within `wait`) or "no listing": the connect ends there, the unit not read.
export async function filesFirst({ here, came, listed, wait = FILES_WAIT, onWait = () => {} }) {
  if (!here()) {
    onWait();
    let timer;
    const inTime = await Promise.race([Promise.resolve(came).then(() => true, () => true), new Promise((r) => { timer = setTimeout(() => r(false), wait); })]);
    clearTimeout(timer);
    if (!inTime && !here()) return "late";
  }
  return listed() ? "ready" : "no listing";
}

// ---- rule 23: the quiet check of a pack's notes file on the unit ------------------------------------------------------

// How long the browser's record of what is on the unit holds: past it, the unit is asked again (a file lost there is
// found again within a day). The record holds too only while the unit's list of pack files is the one it was made with
// (unitListMark): a unit whose packs changed, or another unit, is asked again.
export const NOTES_FRESH = 24 * 3600 * 1000;

// The mark of the unit's list of pack files as the scan gave it (their names and versions, any order): a record of
// notes files holds only for the list it was made with. files: unitFiles'.
export function unitListMark(files) {
  return (files || []).filter((f) => f && f.isPack).map((f) => key(f.name) + "@" + (f.headerVersion ?? f.sha256 ?? f.size ?? "?")).sort().join("|");
}

// The mark of a notes file's inputs: a SHA-256 (digest(bytes) -> hex) over the entry's facts that go into the file (the
// pack's name on the unit, its version, author, first category, description), the unit manual's bytes (null when the
// entry names none), the pack picture's listed SHA-256 or path, the letters' version and the layout's version.
export async function notesMark(entry, { name, manual = null, letters = 0, layout = 0, digest }) {
  const e = entry || {};
  const picture = pictureOf(e);
  const head = JSON.stringify({ name, version: Number.isInteger(e.version) ? e.version : 0, author: typeof e.author === "string" ? e.author : "",
    kind: Array.isArray(e.categories) && typeof e.categories[0] === "string" ? e.categories[0] : "", description: typeof e.description === "string" ? e.description : "",
    picture: picture ? picture.sha256 || picture.path : null, letters, layout, manual: manual ? manual.length : null });
  const top = new TextEncoder().encode(head + "\n");
  const all = new Uint8Array(top.length + (manual ? manual.length : 0));
  all.set(top, 0);
  if (manual) all.set(manual, top.length);
  return String(await digest(all)).toLowerCase();
}

// The quiet check of the listed packs' notes files on the unit: whether each is the one the page would send.
// items: notesOnUnit's; records: the browser's record by the pack's name on the unit ({ mark, sha256, size, onUnit, at,
// list }: the mark and the file the page built for it, the SHA-256 the door last said or the page last placed on the unit,
// when, and the unit's list then: unitListMark's); now: ms; list: unitListMark of the unit read now; manual(item): the
// unit manual's bytes, null when the entry names none (it throws when they can't be had); letters, layout: versions;
// make(item) -> the file's bytes; digest(bytes) -> hex; door: { sizes(paths): hash 02's first answers, whole(paths): their
// whole SHA-256s } (one link to the unit for each run, the answers in the paths' order; an answer may be { error }; the
// call throws when the run couldn't be made); onVerdict(item, result) as each is known.
// A record that holds (its list, younger than NOTES_FRESH) settles a pack only as the same: the record's mark, the
// file built for it on the unit. Every other pack is held to the door: first answers for all in one run (a file missing
// there is an update, with nothing downloaded), then the files built (or the record's, of the same mark), then the
// whole SHA-256 in a second run for those of the same size whose first answer doesn't carry it; a record's file of the
// same mark that the unit doesn't hold is built afresh before it is called an update. Each answer of the door is written
// in the record. result: { verdict: "same" | "differ" | null (not known: no update offered), record (to keep, or null),
// built, why }. Returns { results: Map item -> result, asked: the door's first and whole answers asked }.
export async function notesCheckAll(items, { records = {}, now = 0, list = "", manual, letters = 0, layout = 0, make, digest, door, time = NOTES_TIME, onVerdict = () => {} }) {
  const results = new Map();
  let asked = 0;
  const settle = (item, verdict, record, why = "", built = false) => {
    const r = { verdict, record, built, why };
    results.set(item, r);
    onVerdict(item, r);
  };
  const recOf = (item) => { const r = records && records[item.name]; return r && typeof r === "object" ? r : null; };
  const fresh = (rec) => !!rec && typeof rec.onUnit === "string" && rec.list === list && Number.isFinite(rec.at) && now >= rec.at && now - rec.at < NOTES_FRESH;
  const marks = new Map();
  const markOf = async (item) => {
    if (!marks.has(item)) {
      const bytes = await manual(item);
      marks.set(item, await notesMark(item.entry, { name: item.name, manual: bytes || null, letters, layout, digest }));
    }
    return marks.get(item);
  };
  const marked = (rec, mark) => !!rec && rec.mark === mark && typeof rec.sha256 === "string" && Number.isInteger(rec.size);
  const held = (rec, extra) => Object.assign({}, rec || {}, extra, { at: now, list });
  const buildOne = async (item) => {
    const got = await buildNotes([item], { make, digest, time });
    return got.files.length ? { sha256: got.files[0].sha256, size: got.files[0].data.length } : { why: got.leftOut.length ? got.leftOut[0].why : "no file" };
  };
  // 1. a record that holds: the same, with nothing asked of the door
  const toDoor = [];
  for (const item of items || []) {
    const rec = recOf(item);
    if (!fresh(rec)) { toDoor.push(item); continue; }
    let mark;
    try { mark = await markOf(item); } catch (e) { settle(item, null, null, "its manual could not be read: " + ((e && e.message) || e)); continue; }
    if (marked(rec, mark) && rec.onUnit === rec.sha256) settle(item, "same", null);
    else toDoor.push(item);
  }
  if (!toDoor.length) return { results, asked };
  // 2. the door's first answers, in one run
  let firsts;
  try { asked += toDoor.length; firsts = await door.sizes(toDoor.map((i) => i.path)); }
  catch (e) { for (const item of toDoor) settle(item, null, null, "your OP-1 couldn't say: " + ((e && e.message) || e)); return { results, asked }; }
  const present = [];
  toDoor.forEach((item, n) => {
    const a = firsts[n];
    if (!a || a.error) { settle(item, null, null, "your OP-1 couldn't say" + (a && a.error ? ": " + a.error : "")); return; }
    if (a.missing) { settle(item, "differ", held(recOf(item), { onUnit: null })); return; }
    present.push({ item, first: a });
  });
  // 3. the file the page would send: the record's of the same mark, else built
  const toWhole = [];
  for (const p of present) {
    const rec = recOf(p.item);
    let mark;
    try { mark = await markOf(p.item); } catch (e) { settle(p.item, null, null, "its manual could not be read: " + ((e && e.message) || e)); continue; }
    p.mark = mark;
    if (marked(rec, mark)) p.target = { sha256: rec.sha256, size: rec.size, fromRecord: true };
    else {
      const b = await buildOne(p.item);
      if (b.why) { settle(p.item, null, null, b.why, true); continue; }
      p.target = b;
      p.built = true;
    }
    if (p.first.size !== p.target.size) p.unit = null;                        // another file: its hash isn't needed
    else if (p.first.sha256) p.unit = String(p.first.sha256).toLowerCase();
    else { toWhole.push(p); continue; }
    p.known = true;
  }
  // 4. the whole SHA-256 of those of the same size, in one run
  if (toWhole.length) {
    let wholes;
    try { asked += toWhole.length; wholes = await door.whole(toWhole.map((p) => p.item.path)); }
    catch (e) { for (const p of toWhole) settle(p.item, null, null, "your OP-1 couldn't say: " + ((e && e.message) || e), !!p.built); wholes = null; }
    if (wholes) toWhole.forEach((p, n) => {
      const a = wholes[n];
      if (!a || a.error || a.missing || !a.sha256) { if (a && a.missing) { p.unit = null; p.known = true; } else settle(p.item, null, null, "your OP-1 couldn't say", !!p.built); return; }
      p.unit = String(a.sha256).toLowerCase();
      p.known = true;
    });
  }
  // 5. the verdicts; a record's file the unit doesn't hold is built afresh first (the record may be stale)
  for (const p of present) {
    if (!p.known) continue;
    if (p.unit !== p.target.sha256 && p.target.fromRecord) {
      const b = await buildOne(p.item);
      if (b.why) { settle(p.item, null, null, b.why, true); continue; }
      p.target = b;
      p.built = true;
    }
    const same = p.unit !== null && p.unit === p.target.sha256;
    settle(p.item, same ? "same" : "differ", held(recOf(p.item), { mark: p.mark, sha256: p.target.sha256, size: p.target.size, onUnit: p.unit }), "", !!p.built);
  }
  return { results, asked };
}

// One pack's check (notesCheckAll for one item), with door: { size(path), whole(path) } of one answer each: { verdict,
// record, asked, built, why }.
export async function notesCheck(item, { record = null, door, ...rest }) {
  const one = (fn) => async (paths) => { const out = []; for (const p of paths) out.push(await fn(p)); return out; };
  const got = await notesCheckAll([item], { ...rest, records: record ? { [item.name]: record } : {}, manual: () => rest.manual(item),
    door: { sizes: one((p) => door.size(p)), whole: one((p) => door.whole(p)) } });
  return Object.assign({ asked: got.asked }, got.results.get(item));
}

// The quiet check's talks with the unit, one at a time (door.mjs's client answers one waiter): begin() starts a check
// and ends the one before; talk(id, { busy, alive, link, unlink }, fn) waits for any talk still open and for busy() to be
// false (a talk of the owner's), then links, runs fn and unlinks; it refuses ({ ended: true }, nothing run) once its check
// isn't the latest or alive() is false (the unit it was for isn't the page's any more). open: the open talk's end, for
// the owner's talk to wait for. sleep(ms): the wait between looks.
export function quietTalks({ sleep = (ms) => new Promise((r) => setTimeout(r, ms)) } = {}) {
  let run = 0, open = null;
  return {
    begin() { return ++run; },
    alive(id) { return id === run; },
    get open() { return open; },
    async talk(id, { busy = () => false, alive = () => true, link = async () => {}, unlink = () => {} } = {}, fn) {
      for (;;) {
        if (id !== run || !alive()) return { ended: true };
        if (open) { await open; continue; }
        if (busy()) { await sleep(300); continue; }
        break;
      }
      let done = () => {};
      open = new Promise((r) => { done = r; });
      try { await link(); return { value: await fn() }; }
      finally { try { unlink(); } finally { open = null; done(); } }
    },
  };
}

// Rule 23 when the page sends: the notes files of the plan that couldn't be had (notesAtSending's and buildNotes'
// leftOut, by id) are marked "failed" in the quiet check's verdicts (said: unit.notesSaid), so that readRows offers their
// packs no notes update for the rest of this visit (a later visit checks afresh). { failed: [paths], empty }: empty when
// the change holds nothing any more (no pack file, no removal, no file of a folder, no notes file left): nothing is sent.
// plan: the go being sent; files: the files it sends now, pack files and folder files with the notes files built.
export function notesFailed(said, plan, leftOut, { sent = [], place = [] } = {}) {
  const ids = new Set((leftOut || []).map((l) => l.id));
  const failed = ((plan && plan.notes) || []).filter((n) => ids.has(n.id)).map((n) => n.path);
  for (const p of failed) said.set(key(p), "failed");
  const empty = !(sent || []).length && !(place || []).length && !((plan && plan.remove) || []).length;
  return { failed, empty };
}

// The log's line for a pack whose notes file the quiet check couldn't hold to the unit (nothing was being sent).
export function notesNotCheckedWords(id, why) { return "the manual of " + id + " was not checked: " + why; }

// The words while the page reads a file back after the restart: a notes file is said as its pack's manual, never as a
// file of a folder.
export function readingWords(name, notes = [], hasManual = () => true) {
  return "Reading " + notesNamed(name, notes, hasManual) + " on your OP-1…";
}

// The one name the owner reads for a notes file: "the manual of <pack>", or "the description of <pack>" for a pack whose entry
// names no manual (hasManual(id)); id: the pack's id when known, else the name in the path. null for any other path.
export function notesFileWords(path, { id = null, hasManual = () => true } = {}) {
  const m = /^manuals\/(.+)\.ofn$/i.exec(String(path));
  if (!m) return null;
  const who = id || m[1];
  return "the " + (hasManual(who) ? "manual" : "description") + " of " + who;
}

// A line of words about files (the door's steps, a file's progress, the unit's own check, a reading back) with each
// notes file in it said by notesFileWords: notes [{ path, id }] the notes files of the change, named as the door names
// them (pathWords' "x.ofn in the manuals folder", or the path); any other "manuals/x.ofn" in it too (by its path's name).
export function notesNamed(text, notes = [], hasManual = () => true) {
  let out = String(text);
  for (const n of notes || []) {
    const w = n && notesFileWords(n.path, { id: n.id || null, hasManual });
    if (w) out = out.split(pathWords(n.path)).join(w).split(n.path).join(w);
  }
  return out.replace(/manuals\/([^,…]+?)\.ofn/gi, (all) => notesFileWords(all, { hasManual }) || all);
}

// The report after a change, for the files of packs' folders (door.mjs's holdToRecord placed, each with the pack's id):
// a notes file is never named as a file. One that went with its pack's file (sentIds: the ids of the pack files sent)
// has no line of its own unless it failed; one that went alone is its pack's line, "<pack>: its manual" (or "its description" for a
// pack whose entry names no manual: hasManual(id)), ✓ on your OP-1 or its failure, once. The other files keep theirs.
// [{ name, ok, words, notes }] in the placed order; name null for a file of a folder (the page names it by its path).
export function placedReport(placed, sentIds = [], hasManual = () => true) {
  const sent = new Set(sentIds || []), out = [], said = new Set();
  for (const f of placed || []) {
    const m = /^manuals\/(.+)\.ofn$/i.exec(String(f.path || ""));
    const ok = f.verdict === "installed";
    if (!m) { out.push({ name: null, path: f.path, ok, words: f.words }); continue; }
    const id = f.id || m[1];
    if ((sent.has(id) && ok) || said.has(id)) continue;
    said.add(id);
    out.push({ name: id + ": " + (hasManual(id) ? "its manual" : "its description"), ok, words: ok ? "on your OP-1" : f.words, notes: true });
  }
  return out;
}

// The browser's records after a change the page applied, once the unit is read after the restart: each notes file it
// placed and found on the unit then (door.mjs's holdToRecord: placed [{ path, sha256, verdict }]) is the one on the unit
// now; and a record made with the unit's list before the change (before: unitListMark's) holds on with the list after it
// (after), the page having changed that list itself. made: name -> { mark, sha256, size }, the mark of each notes file
// the change sent and the file built for it: a placed file found to be that one is settled with its mark, so the next
// check asks the door nothing about it. records: name -> record.
export function notesPlacedRecords(records, placed, now, { before = null, after = null, made = {} } = {}) {
  const out = {};
  for (const [name, r] of Object.entries(records || {})) out[name] = r && before !== null && after !== null && r.list === before ? Object.assign({}, r, { list: after }) : r;
  for (const f of placed || []) {
    const m = /^manuals\/(.+)\.ofn$/.exec(String(f.path || ""));
    if (!m || f.verdict !== "installed" || typeof f.sha256 !== "string") continue;
    const sha = f.sha256.toLowerCase(), was = made && made[m[1]];
    const file = was && typeof was.mark === "string" && String(was.sha256).toLowerCase() === sha && Number.isInteger(was.size) ? { mark: was.mark, sha256: sha, size: was.size } : {};
    out[m[1]] = Object.assign({}, out[m[1]] || {}, file, { onUnit: sha, at: now, list: after });
  }
  return out;
}

// The time one pack's notes file may take to be built, all its downloads included: past it, it is left out.
export const NOTES_TIME = 8000;

// Each item's notes file built (make(item) -> its bytes, digest(bytes) -> its SHA-256 in hex; onEach(n, of) before each):
// { files: [{ key, id, path, data, sha256 }], leftOut: [{ id, why }] }. A file that can't be built, or not within `time`
// ms (NOTES_TIME when not said: a download that never answers holds no change), is left out; the others go on.
export async function buildNotes(items, { make, digest, onEach = () => {}, time = NOTES_TIME } = {}) {
  const files = [], leftOut = [];
  let n = 0;
  for (const item of items || []) {
    onEach(++n, items.length);
    let timer = null;
    try {
      const late = new Promise((_, no) => { timer = setTimeout(() => no(new Error("it took longer than " + time / 1000 + " seconds")), time); });
      const making = Promise.resolve().then(() => make(item));
      making.catch(() => {});                              // one that fails after its time is up is no error
      const data = await Promise.race([making, late]);
      if (!(data instanceof Uint8Array) || !data.length) throw new Error("no bytes");
      files.push({ key: item.key, id: item.id, path: item.path, data, sha256: String(await digest(data)).toLowerCase() });
    } catch (e) {
      leftOut.push({ id: item.id, why: String((e && e.message) || e) });
    } finally {
      clearTimeout(timer);
    }
  }
  return { files, leftOut };
}

export { entryForFile };
