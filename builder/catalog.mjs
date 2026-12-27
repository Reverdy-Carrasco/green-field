// open-field: the listing of packs, as the install page reads it, and the download of a ticked pack.
//
// The listing is the folder catalog/, one file a pack; the host's pages join it into one, packs.json beside the page
// (.github/workflows/pages.yml). tools/catalog_check.py holds every entry to its file before it is merged; this
// module reads only what the page needs, and holds every download to its entry once more.
//
// A ticked pack is downloaded from its author's repository at the commit the listing names: a file of a repository at
// a commit is one a web page may read (raw.githubusercontent.com answers any page), and that address never changes
// when the author pushes again. The file is held to the entry's size and SHA-256 before it goes anywhere near the
// folder. This is the only place where the page loads anything from another site, but for the like counter (LIKES,
// at the end of this file), which gets no pack and no file: the counts of likes, and a like when one is clicked.
//
// The page's live list of the packs on a unit (packs-live.mjs) reads the listing through the same functions, and two
// more below: the entry for a file on the unit, and the versions of the files the page can recognise.
//
// A listed entry may follow a branch of its author's repository instead of naming a commit: it names no commit,
// SHA-256, size, places or level, as the file says those itself. When the page opens, each followed file of the unit's
// firmware is downloaded once (resolveFollowed), held to its entry (checkFollowed: its name, its firmware, a version at
// least the entry's, the packs, the level of the base and the folders it needs among those the listing allows), and
// kept: a ticked followed pack goes on the unit with exactly the bytes checked then. Such a file's new versions reach
// the page without a review, whoever its author; the page's row says where the file comes from. Its picture, if it
// names one, is a path alone, taken from the same branch: with no SHA-256 to hold it to, it is held to its size, the
// PNG signature and the PNG's own width and height (downloadPicture).
//
// A listed entry may name files besides its pack file (`files`, 0 to 8: a sample bank, say), each going into one of the
// pack's own folders under user/pf/ (`to`, its path there, whose first part is one of the entry's folders' places). A
// pinned entry's are {path, sha256, bytes, to}, each downloaded from the same repository at the same commit and held to
// its size and SHA-256 as the pack file is (downloadFile); a followed entry's are {path, to}, downloaded from the same
// branch with its pack when the page opens (resolveFollowed) and kept, held to PLACE_MOST bytes. An entry whose files are
// out of form is left out and named in `problems`, as any entry out of form.
//
// A beta comes in two forms (docs/catalog.md, "A beta"). A pack still being worked on is a followed entry with
// `stage: "beta"`: resolved and offered as any followed entry, but in no stable view (readListing's `stable` and
// `categories` leave it out; it is among `staged`, for the beta tab alone). A stable pack's next version in test is a
// `beta: {follow, path?}` block on a listed entry: its file is read at load from that branch beside the entry's own,
// held to the entry as a followed file is and to one more rule, a version above the stable one, and kept with its files
// as the entry's `beta`, itself an entry the downloads take (the beta line). A line not ahead is dropped without a
// word, one refused is dropped and named. A beta's notes are read at load, for its last build day (betaTab).
//
// Runs in the browser and in Node (no Node APIs in this file), so that validate-install.mjs runs the same code.

import { sha256 } from "./install.mjs";
import { firmwareOf, checkName, checkPath, PLACE_MOST } from "./door.mjs";
import { readManual, MANUAL_LARGEST, MANUAL_CARDS_MOST, MANUAL_BLOCKS_MOST, MANUAL_PICTURES_MOST, MANUAL_PICTURE_LARGEST, MANUAL_PICTURE_SIDE_MOST,
  MANUAL_TABLE_COLUMNS_MOST, MANUAL_TABLE_ROWS_MOST } from "./manual.mjs";

export const LISTING_FILE = "packs.json";                     // beside the page, put there by the host's pages
export const RAW = "https://raw.githubusercontent.com/";       // the only site the page downloads from
// The like counter's address (likes/README.md): its Cloudflare Worker's, https://<name>.<account>.workers.dev with no
// path, once it is deployed; empty, the page shows no likes and asks nothing.
export const LIKES = "https://open-field-likes.likes-deploy.workers.dev";
export const NOTICE = "A pack is a program that can read and write the files on your unit: take packs only from people you trust.";

const REPOSITORY = /^https:\/\/github\.com\/([A-Za-z0-9](?:[A-Za-z0-9-]{0,37}[A-Za-z0-9])?)\/([A-Za-z0-9._-]{1,100})$/;
const COMMIT = /^[0-9a-f]{40}$/;
const SHA256 = /^[0-9a-f]{64}$/;
const ID = /^[\x20-\x7e]{1,15}$/;
const PATH_PART = /^[A-Za-z0-9 _.()+-]+$/;

function pathOk(path) {
  if (typeof path !== "string" || !/\.pack$/i.test(path)) return false;
  return path.split("/").every((part) => part && part !== "." && part !== ".." && PATH_PART.test(part));
}

// An id the page may name a file after on the unit: `<id>.pack`.
function idOk(id) {
  return typeof id === "string" && ID.test(id) && !/[\\/:*?"<>|]/.test(id) && !/^[ .]|[ .]$/.test(id);
}

// A branch an entry may follow: 1 to 100 of A-Z a-z 0-9 _ . -, not beginning with . or -, no .., not ending in . or
// .lock. No slash.
function branchOk(name) {
  return typeof name === "string" && /^[A-Za-z0-9_.-]{1,100}$/.test(name) && !/^[.-]/.test(name) && !name.includes("..") && !/(\.|\.lock)$/.test(name);
}
function branchOf(entry) {
  if (!branchOk(entry.follow)) throw new Error(entry.id + ": its branch is not a branch's name");
  return encodeURIComponent(entry.follow);
}

// A followed entry whose file was downloaded and held to it when the page opened (resolveFollowed): a listing read from
// a file cannot make one, as its bytes are kept beside it. A taken beta line is one too.
function taken(entry) {
  return !!entry && entry.follow !== undefined && entry.followed === true && entry.kept instanceof Uint8Array;
}

// Whether an offered entry is a pack still being worked on (its `stage`), and whether it is in the beta tab at all: such
// a pack, or a stable one with a beta line taken at load.
export const isStage = (entry) => !!entry && entry.stage === "beta";
export const isBeta = (entry) => isStage(entry) || (!!entry && taken(entry.beta));

// The link a listed entry's file is downloaded from: its repository, at its commit (or the head of the branch it
// follows), its path.
export function rawLink(entry) {
  const found = REPOSITORY.exec(entry.repository);
  if (!found) throw new Error(entry.id + ": its repository is not a GitHub repository's address");
  if (entry.follow !== undefined) return RAW + found[1] + "/" + found[2] + "/refs/heads/" + branchOf(entry) + "/" + entry.path.split("/").map(encodeURIComponent).join("/");
  return RAW + found[1] + "/" + found[2] + "/" + entry.commit + "/" + entry.path.split("/").map(encodeURIComponent).join("/");
}

// The name the pack's file takes in the folder's packs and on the unit.
export const fileName = (entry) => entry.id + ".pack";

// ---- a listed entry's files for its folders ----

export const FILES_MOST = 8;                                   // the most files an entry may name besides its pack file
const FILE_PINNED = ["bytes", "path", "sha256", "to"], FILE_FOLLOWED = ["path", "to"];

// Why an entry's `files` are out of form, or null (none named is in form). A followed entry's files are {path, to}
// until resolveFollowed has taken them, then with the sha256, bytes and kept bytes it read.
export function filesFault(entry) {
  if (!entry || entry.files === undefined) return null;
  const list = entry.files, follows = entry.follow !== undefined;
  if (!Array.isArray(list) || list.length > FILES_MOST) return "its files are not a list of 0 to " + FILES_MOST;
  const places = new Set((Array.isArray(entry.folders) ? entry.folders : []).filter((f) => f && typeof f.place === "string").map((f) => f.place));
  const seen = new Map();                                       // each `to` in small letters -> as written
  for (const f of list) {
    if (!f || typeof f !== "object" || Array.isArray(f)) return "a file is not {path, to, ...}";
    const keys = Object.keys(f).sort().join();
    const resolved = follows && f.kept instanceof Uint8Array;
    if (keys !== (resolved ? "bytes,kept,path,sha256,to" : (follows ? FILE_FOLLOWED : FILE_PINNED).join())) return "a file names other fields than " + (follows ? FILE_FOLLOWED : FILE_PINNED).join(", ");
    if (typeof f.path !== "string" || !f.path.split("/").every((part) => part && part !== "." && part !== ".." && PATH_PART.test(part))) return "a file's path is not a path in its repository";
    const why = checkPath(f.to);
    if (why) return "the file " + JSON.stringify(String(f.path)) + " goes to " + JSON.stringify(f.to) + ", which won't do on the unit (" + why + ")";
    if (!places.has(f.to.split("/")[0])) return "the file " + JSON.stringify(f.path) + " goes to " + JSON.stringify(f.to) + ", outside the pack's own folders";
    if (seen.has(f.to.toLowerCase())) return "two files go to " + JSON.stringify(f.to);
    // a file's place that is another's folder (any capitals): the unit would stop its change halfway
    for (const [low, to] of seen) {
      const [outer, inner] = f.to.toLowerCase().startsWith(low + "/") ? [to, f.to] : low.startsWith(f.to.toLowerCase() + "/") ? [f.to, to] : [];
      if (outer !== undefined) return "a file goes to " + JSON.stringify(outer) + " and another inside it, to " + JSON.stringify(inner);
    }
    seen.set(f.to.toLowerCase(), f.to);
    if ((!follows || resolved) && (!SHA256.test(f.sha256 ?? "") || !Number.isInteger(f.bytes) || f.bytes < 1 || f.bytes > PLACE_MOST)) return "the file " + JSON.stringify(f.path) + " has no SHA-256 or a size outside 1 to " + PLACE_MOST;
  }
  return null;
}

// An entry's files ([] for none), each {path, to, sha256, bytes} (a followed entry's once resolveFollowed took them).
export function filesOf(entry) {
  return entry && Array.isArray(entry.files) ? entry.files : [];
}

// The link of one of an entry's files: the same repository as its pack, at the same commit or the head of the branch
// it follows.
export function fileLink(entry, file) {
  const found = REPOSITORY.exec(entry.repository);
  if (!found) throw new Error(entry.id + ": its repository is not a GitHub repository's address");
  const at = entry.follow !== undefined ? "refs/heads/" + branchOf(entry) : entry.commit;
  if (entry.follow === undefined && !COMMIT.test(at ?? "")) throw new Error(entry.id + ": no commit for its files");
  return RAW + found[1] + "/" + found[2] + "/" + at + "/" + file.path.split("/").map(encodeURIComponent).join("/");
}

// What the page offers from a listing, for the unit's firmware (the loader's manifest names it, "1.7.3"):
// {base, offered: Map id -> entry, categories: [{key, label, entries}], labels: Map key -> label, otherFirmware,
// problems}. Every author's entry is read alike: the page sets no pack apart by who made it.
// Only `listed` entries are offered, each once, under its first category; `bundled` base.pack is shown apart, as it
// goes on every unit. An entry the page cannot use (a field out of form) is left out and named in `problems`. A
// followed entry is offered once resolveFollowed has taken its file; one it has not is left out and named.
// The day each pack was listed, where the listing's `listed` ({id: "YYYY-MM-DD"}) gives one that is a day of the
// calendar, is the offered entry's `listed`; an entry has no `listed` of its own. A listing without them is read alike.
// Betas: a `stage` entry (followed, with no `beta` block, or it is left out) is offered, and kept out of `categories`
// and `stable` (every stable view's entries, in the listing's order); `staged` holds them, in the listing's order, each
// with the `notes` read at load (null when they did not come), and with no day of listing. A `beta` block is kept as
// the entry's `beta` only as resolveFollowed took it (a version above the entry's); any other is dropped, the entry
// offered without it and marked `betaOff` (its branch), and named unless resolveFollowed already did.
// {base, offered, categories, labels, otherFirmware, problems, stable, staged}.
export function readListing(data, firmware) {
  if (!data || typeof data !== "object" || !Array.isArray(data.packs) || !data.categories || typeof data.categories !== "object") {
    throw new Error("the listing of packs is not in form");
  }
  const dates = data.listed && typeof data.listed === "object" && !Array.isArray(data.listed) ? data.listed : {};
  const offered = new Map(), heldBack = new Set(), retired = new Map();   // retired: id in small letters -> {id, note}
  const problems = [];
  let base = null, otherFirmware = 0;
  for (const entry of data.packs) {
    if (!entry || typeof entry !== "object") continue;
    if (entry.status === "bundled" && entry.id === "base") { base = entry; continue; }
    if (entry.status === "retired" && typeof entry.id === "string") retired.set(entry.id.toLowerCase(), { id: entry.id, note: typeof entry.note === "string" ? entry.note : "" });
    if (entry.status !== "listed") continue;
    const follows = entry.follow !== undefined, waiting = follows && !taken(entry);      // waiting: a followed file not taken
    const fine = idOk(entry.id) && REPOSITORY.test(entry.repository ?? "") && (follows ? branchOk(entry.follow) : COMMIT.test(entry.commit ?? "")) && pathOk(entry.path) &&
      (waiting || (SHA256.test(entry.sha256 ?? "") && Number.isInteger(entry.bytes) && entry.bytes > 0)) && Number.isInteger(entry.version) &&
      Array.isArray(entry.categories) && entry.categories.length > 0 && entry.categories.every((c) => c in data.categories) &&
      typeof entry.description === "string" && typeof entry.author === "string" && Array.isArray(entry.needs ?? []);
    // a pack still being worked on: "beta" its one stage, on a followed entry with no beta line of its own
    const stageWrong = entry.stage !== undefined && (entry.stage !== "beta" || !follows || entry.beta !== undefined);
    if (!fine || stageWrong || (entry.formerly !== undefined && !idOk(entry.formerly))) { problems.push((typeof entry.id === "string" ? entry.id : "an entry") + ": not in form, left out"); continue; }
    const filesWhy = filesFault(entry);
    if (filesWhy) { problems.push(entry.id + ": " + filesWhy + ", left out"); continue; }
    if ([...offered.keys()].some((id) => id.toLowerCase() === entry.id.toLowerCase()) || heldBack.has(entry.id.toLowerCase())) { problems.push(entry.id + ": named twice, left out"); continue; }
    if (entry.firmware !== firmware) { otherFirmware++; continue; }
    // a followed file left out still holds its id: no later entry of the same name takes its place
    if (waiting) { heldBack.add(entry.id.toLowerCase()); problems.push(followedSaid(entry) + " was not read and checked when the page opened, left out"); continue; }
    // the day comes from the listing's map alone, and a stage entry has none; the notes read at load are a taken
    // stage entry's only
    const { listed: _own, beta: block, notes, betaOff: _off, ...shown } = entry;
    const day = !isStage(entry) && Object.prototype.hasOwnProperty.call(dates, entry.id) ? listedDate(dates[entry.id]) : null;
    if (isStage(entry)) shown.notes = Array.isArray(notes) ? notes : null;
    if (block !== undefined) {
      const why = lineFault(entry, block);
      if (!why) shown.beta = { ...block, notes: Array.isArray(block.notes) ? block.notes : null };
      else {
        // a beta line not offered this time: the pack is marked with its branch ("" for none in form), so that a beta file
        // on the unit is kept as it is (packs-live.mjs rule 21); named, unless resolveFollowed dropped it and said why
        shown.betaOff = block && typeof block === "object" && branchOk(block.follow) ? block.follow : "";
        if (!(block && block.dropped === true)) problems.push(entry.id + ": " + why + ", the beta left out");
      }
    }
    offered.set(entry.id, day ? { ...shown, listed: day } : shown);
  }
  const categories = Object.entries(data.categories).map(([key, label]) => ({ key, label: String(label), entries: [] }));
  const stable = [...offered.values()].filter((e) => !isStage(e)), staged = [...offered.values()].filter(isStage);
  for (const entry of stable) categories.find((c) => c.key === entry.categories[0]).entries.push(entry);
  const labels = new Map(categories.map((c) => [c.key, c.label]));
  const bundles = readBundles(data, stable, problems);
  return { base, offered, categories: categories.filter((c) => c.entries.length), labels, otherFirmware, problems, stable, staged, bundles, retired };
}

// ---- bundles: a named list of packs, offered in one press ----

export const BUNDLE_NAME_MOST = 24, BUNDLE_PACKS_MOST = 32;     // the longest bundle name, the most packs a bundle names
const BUNDLE_DESCRIPTION_LONGEST = 140, BUNDLE_TIP_LONGEST = 160;
const BUNDLE_PICTURE = /^[a-z0-9-]+\.svg$/;                     // a drawing beside the page, in bundles/

// A bundle's name: 1 to BUNDLE_NAME_MOST printable ASCII characters, none a file name refuses, no space or dot at an end.
function bundleIdOk(id) {
  return typeof id === "string" && id.length >= 1 && id.length <= BUNDLE_NAME_MOST && /^[\x20-\x7e]+$/.test(id) && !/[\\/:*?"<>|]/.test(id) && !/^[ .]|[ .]$/.test(id);
}

// Whether a listing's bundle is in form: {id, description, packs, tip?, standin?, picture?} within their limits.
function bundleInForm(b) {
  if (!b || typeof b !== "object" || Array.isArray(b)) return false;
  if (!bundleIdOk(b.id) || typeof b.description !== "string" || b.description.length > BUNDLE_DESCRIPTION_LONGEST) return false;
  if (!Array.isArray(b.packs) || b.packs.length < 2 || b.packs.length > BUNDLE_PACKS_MOST || !b.packs.every(idOk)) return false;
  if (b.tip !== undefined && (typeof b.tip !== "string" || b.tip.length > BUNDLE_TIP_LONGEST)) return false;
  if (b.standin !== undefined && !(idOk(b.standin) && b.packs.some((p) => p.toLowerCase() === b.standin.toLowerCase()))) return false;
  if (b.picture !== undefined && (typeof b.picture !== "string" || !BUNDLE_PICTURE.test(b.picture))) return false;
  return true;
}

// The listing's bundles as the page offers them, in its order: each {id, description, tip, picture, standin, packs,
// missing}, its packs the stable entries offered now (found by id whatever the capitals), `missing` the ids it names that
// are not (another firmware, a followed file not taken, a pack still being worked on, a pack taken off). A bundle out of
// form, named twice, or with fewer than 2 of its packs offered is left out and named in `problems`.
function readBundles(data, stable, problems) {
  if (data.bundles === undefined) return [];
  if (!Array.isArray(data.bundles)) { problems.push("the bundles are not a list, left out"); return []; }
  const byId = new Map(stable.map((e) => [e.id.toLowerCase(), e]));
  const out = [], seen = new Set();
  for (const b of data.bundles) {
    const said = "bundle " + (b && typeof b.id === "string" ? b.id : "(no name)");
    if (!bundleInForm(b)) { problems.push(said + ": not in form, left out"); continue; }
    if (seen.has(b.id.toLowerCase())) { problems.push(said + ": named twice, left out"); continue; }
    seen.add(b.id.toLowerCase());
    const packs = [], missing = [];
    for (const id of b.packs) {
      const e = byId.get(id.toLowerCase());
      if (!e) missing.push(id);
      else if (!packs.includes(e)) packs.push(e);
    }
    if (packs.length < 2) { problems.push(said + ": fewer than 2 of its packs are offered, left out"); continue; }
    const named = b.standin === undefined ? undefined : byId.get(b.standin.toLowerCase());
    out.push({ id: b.id, description: b.description, tip: b.tip ?? "", picture: b.picture ?? null, standin: named && packs.includes(named) ? named : packs[0], packs, missing });
  }
  return out;
}

// The link to a bundle, "#bundle/<id>", and back: the bundle's name as the listing writes it (found whatever the
// hash's capitals), "" for "#bundle" alone, a malformed hash or a bundle not in the listing, null for any other hash.
export const bundleHash = (id) => "#bundle/" + encodeURIComponent(id);
export function bundleFromHash(hash, listing) {
  const m = /^#bundle(?:\/(.*))?$/.exec(String(hash ?? ""));
  if (!m) return null;
  let id;
  try { id = decodeURIComponent(m[1] ?? ""); } catch { return ""; }
  if (!id) return "";
  const all = listing && Array.isArray(listing.bundles) ? listing.bundles : [];
  const hit = all.find((b) => b.id === id) || all.find((b) => b.id.toLowerCase() === id.toLowerCase());
  return hit ? hit.id : "";
}

// The page's hash that opens the making of one's own bundle.
export const MAKE_HASH = "#make";

// A text from a link, made safe to show: control characters and anything outside printable ASCII dropped, trimmed, cut
// to `most` characters.
function cleaned(text, most) {
  return String(text).replace(/[^\x20-\x7e]/g, "").trim().slice(0, most).trim();
}

// The characters a shared bundle's name keeps, as its link carries them (printable ASCII); the name as the link
// carries it: cleaned exactly as tryFromHash reads it, "my bundle" when nothing is left.
export const nameKept = (text) => String(text ?? "").replace(/[^\x20-\x7e]/g, "");
export const bundleName = (name) => cleaned(name ?? "", BUNDLE_NAME_MOST) || "my bundle";

// The link to try one's own bundle on another's page: "#try/<name>/<id>/<id>...", each part encoded; the name as
// bundleName gives it, so that what is sent is what the receiver reads, and never half of a character. Never throws.
export function tryHash(name, ids) {
  const title = bundleName(name);
  return "#try/" + [title, ...ids].map(encodeURIComponent).join("/");
}

// What a "#try/" link offers, null for any other hash: {title, packs, skipped}. The link is a stranger's, so it is read
// with care: the title and ids cleaned (cleaned), BUNDLE_PACKS_MOST ids at most, each of 15 characters at most, none
// twice; `packs` the stable entries offered that they name (by id or former id, whatever the capitals), in the link's
// order; `skipped` the ids that name none. A part not decoded is skipped without a word. Never throws.
export function tryFromHash(hash, listing) {
  const text = typeof hash === "string" ? hash : "";
  if (!text.startsWith("#try/")) return null;
  const decode = (part) => { try { return decodeURIComponent(part); } catch { return null; } };
  const parts = text.slice(5).split("/");
  const head = decode(parts[0]);
  const title = (head === null ? "" : cleaned(head, BUNDLE_NAME_MOST)) || "shared bundle";
  const stable = listing && Array.isArray(listing.stable) ? listing.stable : [];
  const packs = [], skipped = [], seen = new Set();
  for (const part of parts.slice(1, 1 + BUNDLE_PACKS_MOST)) {
    const raw = decode(part);
    if (raw === null) continue;
    const id = cleaned(raw, 15), low = id.toLowerCase();
    if (!id || seen.has(low)) continue;
    seen.add(low);
    const e = stable.find((x) => x.id.toLowerCase() === low) || stable.find((x) => typeof x.formerly === "string" && x.formerly.toLowerCase() === low);
    if (!e) skipped.push(id);
    else if (!packs.includes(e)) packs.push(e);
  }
  return { title, packs, skipped };
}

// The orders the packs can be shown in: newest first, most liked first, by name.
export const ORDERS = ["new", "liked", "az"];
// The entries in one of ORDERS, as a new list, none cut off. "new": by day of listing, newest first, those with no day
// last, a day's own by id; "liked": by `counts` (readCounts's, read by likeKey), most first, then by id, as they came
// with no counts; "az": by id; any other order as they came. Ids are compared whatever their capitals.
export function inOrder(entries, order, counts) {
  const list = [...entries];
  const id = (e) => e.id.toLowerCase();
  const byId = (a, b) => (id(a) < id(b) ? -1 : id(a) > id(b) ? 1 : 0);
  if (order === "new") {
    const day = (e) => listedDate(e.listed) || "";
    return list.sort((a, b) => (day(a) !== day(b) ? (day(a) < day(b) ? 1 : -1) : byId(a, b)));
  }
  if (order === "liked") {
    if (!counts) return list;
    const likes = (e) => counts.get(likeKey(e)) || 0;
    return list.sort((a, b) => likes(b) - likes(a) || byId(a, b));
  }
  if (order === "az") return list.sort(byId);
  return list;
}

// The words to share a bundle with: its name, its packs and its link.
export function shareWords(name, ids, link) {
  return name + ", an open-field bundle: " + ids.join(", ") + "\n" + link;
}

// Where a bundle is suggested for the listing: a new issue of open-field's, filled in from the bundle (the issue form
// bundle.yml). `address` is the new-issue form's, which the page's markup carries (no other site's address lives in the
// page's modules). The page only links to it; nothing is sent.
export function suggestLink(address, name, ids, link) {
  return address + "?template=bundle.yml&title=" + encodeURIComponent("bundle: " + name) + "&name=" + encodeURIComponent(name) +
    "&packs=" + encodeURIComponent(ids.join("\n")) + "&link=" + encodeURIComponent(link);
}

// Why an offered entry's `beta` block is not a beta line the page can offer, or null: the line as resolveFollowed took
// it (its file and files kept, from another branch of the same repository, a version above the entry's).
function lineFault(entry, block) {
  if (!block || typeof block !== "object" || Array.isArray(block)) return "its beta is not in form";
  if (!taken(block)) return "its beta file on " + entry.author + "'s branch " + block.follow + " was not read and checked when the page opened";
  const fine = block.id === entry.id && block.repository === entry.repository && branchOk(block.follow) && block.follow !== entry.follow && pathOk(block.path) &&
    SHA256.test(block.sha256 ?? "") && Number.isInteger(block.bytes) && block.bytes > 0 && Number.isInteger(block.version) && block.version > entry.version && filesFault(block) === null;
  return fine ? null : "its beta is not in form";
}

// The note under the packs. `arrived`: the page's files have come (the listing among them, or not); until then the
// listing is still being read, and a slow connection must not read as a page without one. `listing`: readListing's
// answer, or null when none came.
export const LISTING_READING = "Reading the listing of packs…";
export const LISTING_MISSING = "The listing of packs isn't beside this page, so there's nothing to pick from here.";
export function listingNote(arrived, listing) {
  if (!arrived) return LISTING_READING;
  if (!listing) return LISTING_MISSING;
  return listing.otherFirmware ? listing.otherFirmware + " pack(s) of the listing are for another OS version and aren't shown." : "";
}

// ---- browsing the listing: the day a pack was listed, a search, and what changed since a last visit ----

// A day of the listing, "YYYY-MM-DD" and a day of the calendar, as it is; anything else null.
export function listedDate(text) {
  const m = typeof text === "string" ? /^([0-9]{4})-([0-9]{2})-([0-9]{2})$/.exec(text) : null;
  if (!m) return null;
  const [y, mo, d] = [Number(m[1]), Number(m[2]), Number(m[3])], t = new Date(Date.UTC(y, mo - 1, d));
  return t.getUTCFullYear() === y && t.getUTCMonth() === mo - 1 && t.getUTCDate() === d ? text : null;
}

const MONTHS = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];
// A day of the listing as a tile says it: "listed 28 Nov"; "" for none.
export function listedWords(day) {
  return listedDate(day) ? "listed " + Number(day.slice(8)) + " " + MONTHS[Number(day.slice(5, 7)) - 1] : "";
}

// The words of a search as typed: in small letters, split at spaces; none for an empty box.
export function searchWords(query) {
  return String(query ?? "").toLowerCase().split(/\s+/).filter(Boolean);
}

// Whether an offered entry answers a search: every word is found, whatever its capitals, in the pack's id, the id it
// had before a new name (`formerly`), its description, its author or the label of one of its categories (`labels`,
// readListing's). No words: every pack does.
export function matchesSearch(entry, words, labels) {
  if (!words.length) return true;
  const text = [entry.id, entry.formerly ?? "", entry.description, entry.author, ...(entry.categories ?? []).map((c) => (labels && labels.get(c)) ?? "")].join("\n").toLowerCase();
  return words.every((w) => text.includes(w));
}

// ---- the beta tab: its packs, newest build first, the quiet ones last; its words and its link ----

export const BETA_QUIET_DAYS = 90;      // a beta whose newest note is older than this, or has no date, is quiet
const REPORT_LONGEST = 300;             // the longest `report` address, as a manual's link

// A beta's notes read at load: a stage entry's own, a beta line's from its branch; null when they did not come.
const betaNotes = (entry) => (isStage(entry) ? entry.notes : entry && entry.beta ? entry.beta.notes : null);

// A beta's last build day: the date of the newest note of its notes read at load, "YYYY-MM-DD"; null for none, a note
// with no date, or notes that did not come.
export function betaDay(entry) {
  const notes = betaNotes(entry);
  return Array.isArray(notes) && notes.length && notes[0] ? listedDate(notes[0].date) : null;
}

// Whole days from `day` ("YYYY-MM-DD") to `today`'s date.
function daysTo(day, today) {
  const [y, m, d] = day.split("-").map(Number);
  return Math.round((Date.UTC(today.getFullYear(), today.getMonth(), today.getDate()) - Date.UTC(y, m - 1, d)) / 86400000);
}
// Quiet: notes read whose newest has no date (or none at all), or a day more than BETA_QUIET_DAYS before `today`. Notes
// that did not come say nothing: not quiet, no day.
const quietOf = (entry, today) => {
  if (!Array.isArray(betaNotes(entry))) return false;
  const day = betaDay(entry);
  return !day || daysTo(day, today) > BETA_QUIET_DAYS;
};

// The beta tab's packs: every stage entry and every stable one with a beta line, each {entry, day, quiet} (betaDay's
// day; quietOf's quiet). First those with a day, newest build first; then those whose notes did not come (no day, not
// quiet); then the quiet ones, newest first, those with no day at the end; each day's own by id, whatever its
// capitals. Its count is the tab's.
export function betaTab(listing, today = new Date()) {
  const id = (e) => e.id.toLowerCase();
  const rank = (x) => (x.quiet ? 2 : x.day ? 0 : 1);
  const out = (listing ? [...listing.offered.values()] : []).filter(isBeta).map((entry) => ({ entry, day: betaDay(entry), quiet: quietOf(entry, today) }));
  return out.sort((a, b) => (rank(a) !== rank(b) ? rank(a) - rank(b) : a.day !== b.day ? (!a.day ? 1 : !b.day ? -1 : a.day < b.day ? 1 : -1) :
    id(a.entry) < id(b.entry) ? -1 : id(a.entry) > id(b.entry) ? 1 : 0));
}

// A beta's day as its tile says it: "5 Dec" in `today`'s year, "2 Sep 2025" in another; "" for none.
export function buildDayWords(day, today = new Date()) {
  if (!listedDate(day)) return "";
  const [y, m, d] = day.split("-").map(Number);
  return d + " " + MONTHS[m - 1] + (y === today.getFullYear() ? "" : " " + y);
}

// The beta row of a stage entry's tile: {text, tip, quiet}. text "hollowpine's beta · 5 Dec", "... · quiet since 2 Sep"
// once quiet, "... · quiet" with notes of no day, "hollowpine's beta" alone when its notes did not come; tip, the row's
// tooltip.
export function betaFrom(entry, today = new Date()) {
  const words = buildDayWords(betaDay(entry), today), quiet = quietOf(entry, today);
  const when = quiet ? (words ? "quiet since " + words : "quiet") : words;
  return { text: entry.author + "'s " + entry.follow + (when ? " · " + when : ""), quiet,
    tip: "This file comes straight from " + entry.author + "'s branch " + entry.follow + " as it stands today: its new builds reach this page without a review." };
}

// The strip on top of the beta tab: "6 in beta · newest build first"; with none, "none yet".
export function betaCountWords(count) {
  if (!count) return "none yet";
  return count + " in beta · newest build first";
}

// How many stage entries answer a search (matchesSearch): the packs a stable tab's search never shows (a stable pack
// with a beta line is found on its own tabs). None for no words.
export function betaMatches(listing, words) {
  if (!listing || !words.length) return 0;
  return (listing.staged || []).filter((e) => matchesSearch(e, words, listing.labels)).length;
}
// The line a stable tab's search adds for them: "1 more match in beta: show it there"; "" for none.
export function betaMatchWords(count) {
  if (!count) return "";
  return count === 1 ? "1 more match in beta: show it there" : count + " more matches in beta: show them there";
}

// The link to a tile of the beta tab, "#beta/<id>", and back: the id of the beta tab's pack a page's hash names (its
// own capitals, found whatever the hash's), "" for "#beta" alone or a pack not in the tab, null for any other hash.
export const betaHash = (id) => "#beta/" + encodeURIComponent(id);
export function betaFromHash(hash, listing) {
  const m = /^#beta(?:\/(.*))?$/.exec(String(hash ?? ""));
  if (!m) return null;
  let id;
  try { id = decodeURIComponent(m[1] ?? ""); } catch { return ""; }
  if (!id) return "";
  const tab = (listing ? [...listing.offered.values()] : []).filter(isBeta);
  const hit = tab.find((e) => e.id === id) || tab.find((e) => e.id.toLowerCase() === id.toLowerCase());
  return hit ? hit.id : "";
}

// Where testers tell a beta's maker what breaks: the entry's `report` (an https address of at most 300 characters with
// no space, on a stage entry or one with a beta block), else its repository's issues; null for none.
export function reportLink(entry) {
  if (!entry) return null;
  const own = entry.report;
  if ((isStage(entry) || entry.beta !== undefined) && typeof own === "string" && own.length > 8 && own.length <= REPORT_LONGEST && /^https:\/\//.test(own) && !/[\s\x00-\x1f\x7f]/.test(own)) return own;
  return REPOSITORY.test(entry.repository ?? "") ? entry.repository + "/issues" : null;
}

// What the page keeps of the packs it showed, between visits: {id: version}. Read from what was kept: an object, or
// null when nothing was kept (a first visit) or what was kept cannot be read.
export function readSeen(text) {
  let kept;
  try { kept = JSON.parse(text); } catch (e) { return null; }
  return kept && typeof kept === "object" && !Array.isArray(kept) ? kept : null;
}

// What to keep for the next visit: what was kept before, each pack offered now at its version now (a pack left out of
// this visit's listing, a followed file that did not come say, keeps its own).
export function seenNow(listing, before) {
  return Object.fromEntries([...Object.entries(before ?? {}), ...[...listing.offered].map(([id, entry]) => [id, entry.version])]);
}

// The marks of a visit: Map id -> "new" (a pack the last visit did not show) or "updated" (one it showed at a lower
// version). A first visit (`before` null) marks none.
export function marksSince(listing, before) {
  const marks = new Map();
  if (!before) return marks;
  for (const [id, entry] of listing.offered) {
    if (!Object.prototype.hasOwnProperty.call(before, id)) marks.set(id, "new");
    else if (Number.isInteger(before[id]) && entry.version > before[id]) marks.set(id, "updated");
  }
  return marks;
}

// The packs a pack cannot run without, besides base.pack (which goes on every unit), as ids: {ids, missing}.
// `missing` names what a ticked pack needs and the listing does not offer. `use` (Map id -> entry), where given, names
// the entry whose needs count for a pack in place of the listing's: its beta line, for one going on that line.
export function withNeeds(listing, ticked, use = null) {
  const ids = new Set(), missing = new Set(), todo = [...ticked];
  while (todo.length) {
    const id = todo.pop();
    if (ids.has(id)) continue;
    const entry = (use && use.get(id)) || listing.offered.get(id);
    if (!entry) { missing.add(id); continue; }
    ids.add(id);
    for (const need of entry.needs ?? []) if (need !== "base") todo.push(need);
  }
  return { ids, missing };
}

// The ticked packs that need `id`, besides itself (`use` as withNeeds takes it).
export function neededBy(listing, ticked, id, use = null) {
  return [...ticked].filter((other) => other !== id && withNeeds(listing, [other], use).ids.has(id));
}

// The listed entry whose file on the unit would be `name` (the unit's own file name, any capitals), or null.
export function entryForFile(listing, name) {
  const want = String(name).toLowerCase();
  for (const entry of listing.offered.values()) if (fileName(entry).toLowerCase() === want) return entry;
  return null;
}

// The versions of pack files the page can recognise on a unit by their SHA-256 alone: every entry of the listing for
// this firmware that names a file (whatever its status), and an entry's `earlier` files where the listing gives them
// ([{version, sha256}], older files of the same pack). Map sha256 -> {id, version, status}, the entry's status. The
// install page uses it to tell an older file of a pack ("an update is out") from a file it does not know ("a different
// file"), and an example's file from a retired pack's.
export function knownVersions(data, firmware) {
  const out = new Map();
  if (!data || !Array.isArray(data.packs)) return out;
  for (const entry of data.packs) {
    if (!entry || typeof entry !== "object" || entry.firmware !== firmware || typeof entry.id !== "string") continue;
    const status = typeof entry.status === "string" ? entry.status : null;
    if (SHA256.test(entry.sha256 ?? "") && Number.isInteger(entry.version)) out.set(entry.sha256, { id: entry.id, version: entry.version, status });
    for (const old of Array.isArray(entry.earlier) ? entry.earlier : []) {
      if (old && SHA256.test(old.sha256 ?? "") && Number.isInteger(old.version) && !out.has(old.sha256)) out.set(old.sha256, { id: entry.id, version: old.version, status });
    }
    // a beta line taken at load: its file is known too, at its version, marked as the beta's
    const line = entry.beta;
    if (taken(line) && SHA256.test(line.sha256 ?? "") && Number.isInteger(line.version) && !out.has(line.sha256)) out.set(line.sha256, { id: entry.id, version: line.version, status, line: "beta" });
  }
  return out;
}

// The offered entry, or the beta line taken at load, whose file has the SHA-256 `sha` (for its download), or null.
export function entryForSha(listing, sha) {
  for (const entry of listing ? listing.offered.values() : []) {
    if (entry.sha256 === sha) return entry;
    if (entry.beta && entry.beta.sha256 === sha) return entry.beta;
  }
  return null;
}

// The one load from another site: a file of a repository at a commit or a followed branch's head (rawLink, pictureLink).
const fetchRaw = (url, options) => fetch(url, options);
// The same with an end: what has not come whole after MANUAL_LATE milliseconds counts as failed. The page gives it to
// downloadManual and downloadManualPicture for its manuals, so that nothing waits for one without end.
export const MANUAL_LATE = 40000;
export const fetchInTime = (url, options) => fetchRaw(url, { ...options, signal: AbortSignal.timeout(MANUAL_LATE) });

// The bytes the host answers for `url`, or an error that says what went wrong (the caller names the pack). With
// `most`, a file the host says is larger is refused before it is read.
async function fileAt(url, get, most, said) {
  let answer;
  try { answer = await get(url, { credentials: "omit", redirect: "error" }); }
  catch (e) { throw new Error("could not be downloaded (" + (e.message || e) + ")"); }
  if (!answer.ok) throw new Error("the download answered " + answer.status + ", not the file");
  const told = most && answer.headers && typeof answer.headers.get === "function" ? Number(answer.headers.get("content-length")) : 0;
  if (told > most) throw new Error("it has " + told.toLocaleString("en-US") + " bytes, more than the " + most.toLocaleString("en-US") + " the page takes" + (said || ""));
  const bytes = new Uint8Array(await answer.arrayBuffer());
  if (most && bytes.length > most) throw new Error("it has " + bytes.length.toLocaleString("en-US") + " bytes, more than the " + most.toLocaleString("en-US") + " the page takes" + (said || ""));
  return bytes;
}

// A listed entry's file, downloaded at its commit and held to the entry: {id, name, bytes, sha256, from}, or an error
// that names the pack and what was wrong. `get` is the browser's fetch; a test gives its own. A followed entry taken
// when the page opened gives back the bytes kept then, held to their SHA-256 again, and downloads nothing. A followed
// entry not taken yet is downloaded from its branch and held to the entry by checkFollowed, with the level of the base
// the listing offers (`baseLevel`; resolveFollowed gives it): the answer then has the file's `facts` too.
export async function download(entry, get = fetchRaw, baseLevel) {
  const url = rawLink(entry);
  if (entry.follow !== undefined && !taken(entry)) {
    if (!Number.isInteger(baseLevel)) throw new Error(followedSaid(entry) + " was not checked when the page opened: refused");
    let fresh;
    try { fresh = await fileAt(url, get, FOLLOWED_MOST, " from a branch"); } catch (e) { throw new Error(followedSaid(entry) + " is refused: " + e.message); }
    const facts = checkFollowed(entry, fresh, baseLevel);
    return { id: entry.id, name: fileName(entry), bytes: fresh, sha256: await sha256(fresh), from: url, facts };
  }
  let bytes;
  if (taken(entry)) bytes = entry.kept.slice();           // the followed file checked when the page opened: no second download
  else try { bytes = await fileAt(url, get); } catch (e) { throw new Error(entry.id + ": " + e.message); }
  if (bytes.length !== entry.bytes) throw new Error(entry.id + ": the file downloaded has " + bytes.length + " bytes, the listing says " + entry.bytes + ": refused");
  const digest = await sha256(bytes);
  if (digest !== entry.sha256) throw new Error(entry.id + ": the file downloaded is not the one the listing names (its SHA-256 differs): refused");
  return { id: entry.id, name: fileName(entry), bytes, sha256: digest, from: url };
}

// One of a listed entry's files (filesOf), downloaded and held to the entry: {path, to, bytes, sha256, from}, or an
// error that names the pack and the file. A pinned entry's is held to its size and SHA-256; a followed entry's taken
// when the page opened gives back the bytes kept then, held to their SHA-256 again; one not taken yet is downloaded from
// its branch and held to PLACE_MOST bytes.
export async function downloadFile(entry, file, get = fetchRaw) {
  const url = fileLink(entry, file), said = entry.id + ": its file " + file.path;
  let bytes;
  if (file.kept instanceof Uint8Array) bytes = file.kept.slice();
  else try { bytes = await fileAt(url, get, entry.follow !== undefined ? PLACE_MOST : file.bytes, " for a pack's folder"); } catch (e) { throw new Error(said + " " + e.message); }
  const digest = await sha256(bytes);
  if (entry.follow !== undefined && !(file.kept instanceof Uint8Array)) {
    if (!bytes.length) throw new Error(said + " is empty: refused");
    return { path: file.path, to: file.to, bytes, sha256: digest, from: url };
  }
  if (bytes.length !== file.bytes) throw new Error(said + " has " + bytes.length + " bytes, the listing says " + file.bytes + ": refused");
  if (digest !== file.sha256) throw new Error(said + " is not the one the listing names (its SHA-256 differs): refused");
  return { path: file.path, to: file.to, bytes, sha256: digest, from: url };
}

// ---- followed entries: a pack file's facts, the check of a followed file, and the entries resolved at load ----

export const FOLLOWED_MOST = 2 * 1024 * 1024;           // the largest file the page takes from a branch
const PACK_MAGIC = [0x4f, 0x50, 0x31, 0x46, 0x50, 0x41, 0x43, 0x4b];   // "OP1FPACK"
const FORMAT_LINKED = 3, HEADER_BYTES = 96, ENTRY_BYTES = 20, LIST_COUNTS = 6, NEEDED = 1;
const CARD_MARK = 0x44524143;                             // "CARD"
const CARD_2_BYTES = 48, CARD_3_BYTES = 56, FOLDER_BYTES = 36;
const LEVEL_MARK = /^op1f_level_([0-9]+)$/;               // the mark of a level of the base's interface
const NAME_MOST = 255;                                    // the longest name the page reads in a pack's lists (ours: 40 at most)

const CRC_TABLE = Uint32Array.from({ length: 256 }, (_, n) => {
  let c = n;
  for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
  return c >>> 0;
});
function crc32(bytes) {
  let c = 0xffffffff;
  for (const b of bytes) c = CRC_TABLE[(c ^ b) & 0xff] ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
}
// Text of the bytes up to the first zero, one character a byte.
function textOf(bytes) {
  let out = "";
  for (const b of bytes) { if (!b) break; out += String.fromCharCode(b); }
  return out;
}

// What a pack file of format 3 says of itself, as tools/pack_build.py reads it (parse3, read_lists, card_in,
// folders_in): {name, version, osId, firmware, places, needs, level, offersLevel, card, folders}. `needs` are the packs
// it needs (works with, needed), `level` the highest level of the base it needs and `offersLevel` the highest it
// offers (null for none), `card` its card's level (null for none), `folders` [{name, place}] its card lists. A file
// that is no such pack throws an error that says what is wrong, in a plain sentence.
export function packFacts(bytes) {
  if (!(bytes instanceof Uint8Array) || bytes.length < HEADER_BYTES || PACK_MAGIC.some((b, n) => bytes[n] !== b)) throw new Error("it is not a pack file");
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const word = (at) => view.getUint32(at, true);
  if (word(8) !== FORMAT_LINKED || word(12) !== HEADER_BYTES) throw new Error("it is not a pack of format 3, the one the loader takes");
  const osId = word(16), link = word(20), bodyBytes = word(24), compare = word(28), crc = word(36);
  const table = word(56), tableEnd = word(60), listsBytes = word(64), extraBytes = word(68), version = word(72), cardPlace = word(92);
  if (HEADER_BYTES + bodyBytes + listsBytes + extraBytes !== bytes.length || bodyBytes % 4 || compare > bodyBytes) {
    throw new Error("its header's sizes do not add up to the file's " + bytes.length + " bytes");
  }
  if (crc32(bytes.subarray(HEADER_BYTES, HEADER_BYTES + bodyBytes + listsBytes)) !== crc) throw new Error("the CRC-32 of its body and lists is not its header's");
  if (!(link <= table && table <= tableEnd && tableEnd <= link + compare && table % 4 === 0 && (tableEnd - table) % ENTRY_BYTES === 0)) {
    throw new Error("its table of changes does not lie in its code and constant data");
  }
  const rawName = bytes.subarray(40, 56);
  let nameEnd = rawName.length;
  while (nameEnd > 0 && rawName[nameEnd - 1] === 0) nameEnd--;
  if (rawName.subarray(0, nameEnd).some((b) => b > 0x7f)) throw new Error("its name is not in ASCII");
  const name = Array.from(rawName.subarray(0, nameEnd), (b) => String.fromCharCode(b)).join("");
  const lists = readLists(bytes.subarray(HEADER_BYTES + bodyBytes, HEADER_BYTES + bodyBytes + listsBytes));
  // its card, where the header says: on a word, the card's mark, a size of whole words that ends in the body
  const bodyAt = HEADER_BYTES, inBody = (at) => word(bodyAt + at);
  let card = null, folders = [];
  if (cardPlace) {
    const stands = cardPlace % 4 === 0 && cardPlace + 8 <= bodyBytes && inBody(cardPlace) === CARD_MARK;
    const size = stands ? inBody(cardPlace + 4) : 0;
    if (!stands || size % 4 || size < 8 || size > bodyBytes - cardPlace) throw new Error("its card does not stand where its header says");
    const field = (k) => (k + 4 <= Math.min(size, CARD_2_BYTES) ? inBody(cardPlace + k) : 0);
    card = field(8);
    if (size >= CARD_3_BYTES && card >= 3) {
      const at = inBody(cardPlace + CARD_2_BYTES) - link, count = inBody(cardPlace + CARD_2_BYTES + 4);
      if (count && (at < 0 || at + FOLDER_BYTES * count > bodyBytes)) throw new Error("its card's list of folders does not lie in its body");
      for (let n = 0; n < count; n++) {
        const from = bodyAt + at + FOLDER_BYTES * n;
        folders.push({ name: textOf(bytes.subarray(from, from + 16)), place: textOf(bytes.subarray(from + 16, from + 32)) });
      }
    }
  }
  const levelOf = (names) => names.reduce((most, n) => { const m = LEVEL_MARK.exec(n); return m ? Math.max(most ?? 0, Number(m[1])) : most; }, null);
  return {
    name, version, osId, firmware: firmwareOf(osId), places: (tableEnd - table) / ENTRY_BYTES,
    needs: lists.works.filter((w) => w.needed).map((w) => w.name).sort(),
    level: levelOf(lists.imports.filter((i) => i.needed).map((i) => i.name)), offersLevel: levelOf(lists.exports.map((e) => e.name)),
    card, folders,
  };
}

// The lists behind a pack's body: the packs it works with, its offers and its needs, by name.
function readLists(lists) {
  const fault = (why) => new Error("its lists cannot be read: " + why);
  if (lists.length < 4 * LIST_COUNTS) throw fault("they are shorter than their counts");
  const view = new DataView(lists.buffer, lists.byteOffset, lists.byteLength);
  const word = (at) => view.getUint32(at, true);
  const [works, exports, imports, places, marks, stringBytes] = [0, 1, 2, 3, 4, 5].map((n) => word(4 * n));
  if (4 * LIST_COUNTS + 12 * works + 8 * exports + 8 * imports + 12 * places + 8 * marks + stringBytes !== lists.length) throw fault("their counts do not fit their size");
  const strings = lists.subarray(lists.length - stringBytes);
  const read = new Map();                                 // each name read once, however often the lists mention it
  const string = (offset) => {
    if (read.has(offset)) return read.get(offset);
    if (offset >= strings.length) throw fault("a name lies outside the strings");
    const room = strings.subarray(offset, offset + NAME_MOST + 1), end = room.indexOf(0);
    if (end < 0) throw fault(room.length > NAME_MOST ? "a name is longer than " + NAME_MOST + " characters" : "a name lies outside the strings");
    if (room.subarray(0, end).some((b) => b > 0x7f)) throw fault("a name is not in ASCII");
    const text = String.fromCharCode(...room.subarray(0, end));
    read.set(offset, text);
    return text;
  };
  let at = 4 * LIST_COUNTS;
  const out = { works: [], exports: [], imports: [] };
  for (let n = 0; n < works; n++, at += 12) out.works.push({ name: string(word(at)), needed: !!(word(at + 8) & NEEDED) });
  for (let n = 0; n < exports; n++, at += 8) out.exports.push({ name: string(word(at)) });
  for (let n = 0; n < imports; n++, at += 8) out.imports.push({ name: string(word(at)), needed: !!(word(at + 4) & NEEDED) });
  return out;
}

// How a refusal of a followed file begins: the pack, whose file and on which branch.
function followedSaid(entry) {
  return entry.id + ": its file on " + entry.author + "'s branch " + entry.follow;
}
const quoted = (text) => JSON.stringify(String(text));

// A followed entry's file held to the entry: its facts (packFacts) when it passes, or an error that names the pack, the
// branch and the one thing wrong. `baseLevel` is the level of the base the listing offers (its bundled base's
// offers_level). `said` begins the error (a beta line's names its beta file).
export function checkFollowed(entry, bytes, baseLevel, said = followedSaid(entry)) {
  const refused = (why) => new Error(said + " is refused: " + why);
  if (bytes.length > FOLLOWED_MOST) throw refused("it has " + bytes.length.toLocaleString("en-US") + " bytes, more than the " + FOLLOWED_MOST.toLocaleString("en-US") + " the page takes from a branch");
  let facts;
  try { facts = packFacts(bytes); } catch (e) { throw refused(e.message); }
  if (facts.name !== entry.id) throw refused("its name is " + quoted(facts.name) + ", the listing's id is " + quoted(entry.id));
  if (facts.firmware !== entry.firmware) {
    throw refused(facts.firmware ? "it is built for OS " + facts.firmware + ", the listing says " + entry.firmware :
      "it is built for a firmware the page does not know (0x" + facts.osId.toString(16).toUpperCase().padStart(8, "0") + "), the listing says " + entry.firmware);
  }
  if (facts.version < entry.version) throw refused("its version is " + facts.version + ", the listing takes " + entry.version + " or higher");
  const allowed = new Set(entry.needs ?? []), extra = facts.needs.filter((n) => !allowed.has(n));
  if (extra.length) throw refused("it needs " + (extra.length === 1 ? "the pack " : "the packs ") + extra.map(quoted).join(", ") + ", which the listing's needs do not name");
  if ((facts.level ?? 0) > baseLevel) throw refused("it needs level " + facts.level + " of the base, and the listing's base offers " + baseLevel);
  const room = (entry.folders ?? []).map((f) => f && f.name + "\0" + f.place);
  const outside = facts.folders.find((f) => !room.includes(f.name + "\0" + f.place));
  if (outside) throw refused("its card asks for the folder " + quoted(outside.name) + " in " + quoted(outside.place) + ", which the listing's folders do not name");
  return facts;
}

// A pack file the owner picked on their own computer (one the listing need not know), held to what the loader and this
// page take: its facts (packFacts) with `file`, the name it goes on the unit under, `size` and `sha256`. The name on the
// unit is the pack's own name and .pack, whatever the file on the computer is called, so that a later build of the same
// pack takes its place and never lies beside it. `firmware` is the page's ("1.7.3"); `baseLevel` the level the
// listing's base offers, or null when the page has no listing. An error says what is wrong in a plain sentence.
export async function checkPickedFile(bytes, firmware, baseLevel = null) {
  if (!(bytes instanceof Uint8Array) || !bytes.length) throw new Error("the file is empty");
  const facts = packFacts(bytes);
  if (!facts.name) throw new Error("its header names no pack");
  if (facts.name.toLowerCase() === "base") throw new Error("it is a base, and the base only comes with this page");
  if (facts.firmware !== firmware) {
    throw new Error(facts.firmware ? "it is built for OS " + facts.firmware + ", not " + firmware :
      "it is built for a firmware this page does not know (0x" + facts.osId.toString(16).toUpperCase().padStart(8, "0") + "), not " + firmware);
  }
  const file = facts.name + ".pack", why = checkName(file);
  if (why) throw new Error("its name " + quoted(facts.name) + " won't do as a file on your OP-1 (" + why + ")");
  if (baseLevel !== null && (facts.level ?? 0) > baseLevel) throw new Error("it needs level " + facts.level + " of the base, and this page's base offers " + baseLevel);
  return { ...facts, file, size: bytes.length, sha256: await sha256(bytes) };
}

// What a followed entry must hold before its file is downloaded: a reason it is out of form, or null.
function followedFault(entry) {
  for (const key of ["commit", "sha256", "bytes", "places", "level", "offers_level"]) {
    if (key in entry) return "it follows a branch and names its " + key + ", which only the file says";
  }
  if (!idOk(entry.id) || !REPOSITORY.test(entry.repository ?? "") || !pathOk(entry.path) || typeof entry.author !== "string") return "its id, repository, path or author is not in form";
  if (!branchOk(entry.follow)) return "its branch is not a branch's name";
  if (!Number.isInteger(entry.version) || entry.version < 0) return "its version is not a whole number";
  if (!Array.isArray(entry.needs ?? []) || !(entry.needs ?? []).every((n) => typeof n === "string")) return "its needs are not a list of names";
  if (!Array.isArray(entry.folders ?? []) || !(entry.folders ?? []).every((f) => f && typeof f.name === "string" && typeof f.place === "string")) return "its folders are not a list of names and places";
  if (entry.stage !== undefined && (entry.stage !== "beta" || entry.beta !== undefined)) return "its stage is not \"beta\" alone, with no beta line";
  return filesFault(entry);
}

// A listed entry's beta block as an entry of its own, the way it is downloaded: the entry's id, repository, firmware,
// needs, folders and notes file, its branch and path (the entry's path unless the block names another), its files as a
// followed entry's ({path, to}), and the entry's version, the one the beta must be above.
function lineOf(entry) {
  const block = entry.beta, line = {};
  for (const k of ["id", "author", "status", "categories", "description", "repository", "firmware", "needs", "folders", "changes"]) if (entry[k] !== undefined) line[k] = entry[k];
  line.follow = block.follow;
  line.path = block.path === undefined ? entry.path : block.path;
  line.version = entry.version;
  if (entry.files !== undefined) line.files = Array.isArray(entry.files) ? entry.files.map((f) => (f && typeof f === "object" ? { path: f.path, to: f.to } : f)) : entry.files;
  return line;
}
// How a word on a beta line begins: the pack, its beta file and on which branch.
const lineSaid = (entry, block) => entry.id + ": its beta file on " + entry.author + "'s branch " + block.follow;

// What a listed entry's beta block must hold before its file is downloaded: a reason it is out of form, or null.
function betaFault(entry) {
  const b = entry.beta;
  if (!b || typeof b !== "object" || Array.isArray(b)) return "its beta is not {follow, path}";
  if (!("follow" in b) || Object.keys(b).some((k) => k !== "follow" && k !== "path")) return "its beta names other fields than follow and path";
  if (!branchOk(b.follow)) return "its beta's branch is not a branch's name";
  if (entry.follow !== undefined && b.follow === entry.follow) return "its beta follows the branch the entry follows";
  if (b.path !== undefined && !pathOk(b.path)) return "its beta's path is not a pack's path";
  if (!idOk(entry.id) || !REPOSITORY.test(entry.repository ?? "") || !pathOk(entry.path) || typeof entry.author !== "string" || !Number.isInteger(entry.version)) return "its id, repository, path, author or version is not in form";
  if (!Array.isArray(entry.needs ?? []) || !(entry.needs ?? []).every((n) => typeof n === "string")) return "its needs are not a list of names";
  if (!Array.isArray(entry.folders ?? []) || !(entry.folders ?? []).every((f) => f && typeof f.name === "string" && typeof f.place === "string")) return "its folders are not a list of names and places";
  return filesFault(lineOf(entry));
}

export const FOLLOWED_WAIT = 20000;                     // how long the page waits for a followed file, in milliseconds

// The listing's data with each followed `listed` entry of this firmware resolved: its file downloaded once through
// `get` (download's own when none is given), held to the entry, and kept. A resolved entry is the listing's with the
// file's sha256, bytes, version, places, level and the packs it needs (among the entry's), `followed: true`, and the
// file's bytes as `kept`. An entry refused, or whose file did not come within `wait` milliseconds, is left as it is
// (readListing leaves it out), and its reason is one of `problems`. {data, problems}.
// Betas: everything an entry brings comes under its one `wait`, asked for at once: its file and files, a `stage`
// entry's notes, a `beta` block's file and notes (its files once the file is known to be ahead, so that the banks of a
// line not ahead are never downloaded). A resolved stage entry gets its notes as `notes`, read now for its last build
// day. A beta file not above the stable version (the entry's, or its followed file's) is dropped without a word;
// refused or late, dropped and named. Taken, it is the entry's `beta`: the line as an entry (lineOf) with the file's
// sha256, bytes, version, places, needs and level, its files read from the same branch (as a followed entry's),
// `followed: true`, `kept`, and its notes read from that branch. Dropped, the block stays, marked `dropped`, so that the
// page knows the pack has a beta line it doesn't offer this time (readListing's `betaOff`). Notes that did not come
// are null (the build day not known), and named; a pack or a line is never dropped for its notes.
export async function resolveFollowed(data, firmware, get, wait = FOLLOWED_WAIT) {
  if (!data || typeof data !== "object" || !Array.isArray(data.packs)) return { data, problems: [] };
  const bases = data.packs.filter((e) => e && e.status === "bundled" && e.id === "base" && e.firmware === firmware && Number.isInteger(e.offers_level));
  const baseLevel = Math.max(0, ...bases.map((e) => e.offers_level));
  const problems = [];
  const packs = await Promise.all(data.packs.map(async (entry, n) => {
    if (!entry || typeof entry !== "object" || entry.status !== "listed" || entry.firmware !== firmware) return entry;
    const follows = entry.follow !== undefined, hasBeta = entry.beta !== undefined && !isStage(entry);
    if (!follows && !hasBeta) return entry;
    const said = (words) => { (problems[n] = problems[n] || []).push(words); };
    const fault = follows ? followedFault(entry) : null;
    if (fault) { said((typeof entry.id === "string" ? entry.id : "an entry") + ": " + fault + ", left out"); return entry; }
    const betaWhy = hasBeta ? betaFault(entry) : null;
    // the entry's one wait: each download below is held to it, and answers {value} or {error} (error.late once it is over)
    let timer;
    const deadline = new Promise((_, no) => { timer = setTimeout(() => no(Object.assign(new Error("late"), { late: true })), wait); });
    deadline.catch(() => {});
    const settle = (make) => Promise.race([Promise.resolve().then(make), deadline]).then((value) => ({ value }), (error) => ({ error }));
    const late = " did not come within " + wait / 1000 + " s";
    try {
      // the pack file and its files for its folders, from the same branch, together: a pack whose files didn't come is left out
      const own = follows ? settle(async () => [await download(entry, get, baseLevel), await Promise.all(filesOf(entry).map((f) => downloadFile(entry, f, get)))]) : null;
      // notes read whole (cut to the file's version once it is known), beside the files
      const stageNotes = isStage(entry) && changesPath(entry) !== null ? settle(() => downloadChanges({ ...entry, version: null }, get)) : null;
      const line = hasBeta && !betaWhy ? lineOf(entry) : null;
      const betaFile = line ? settle(() => fileAt(rawLink(line), get || fetchRaw, FOLLOWED_MOST, " from a branch")) : null;
      const betaNotes = line && changesPath(line) !== null ? settle(() => downloadChanges({ ...line, version: null }, get)) : null;
      let out = entry;
      if (follows) {
        const got = await own;
        if (got.error) { said(got.error.late ? followedSaid(entry) + late + ", left out" : got.error.message || String(got.error)); return entry; }
        const [file, files] = got.value;
        const named = entry.files === undefined ? {} : { files: files.map((f) => ({ path: f.path, to: f.to, sha256: f.sha256, bytes: f.bytes.length, kept: f.bytes })) };
        out = { ...entry, sha256: file.sha256, bytes: file.bytes.length, version: file.facts.version, places: file.facts.places, needs: file.facts.needs,
          ...(file.facts.level === null ? {} : { level: file.facts.level }), ...named, followed: true, kept: file.bytes };
      }
      if (isStage(out)) out = { ...out, notes: await notesFrom(stageNotes, out.version, entry.id + ": its notes", said, late) };
      if (!hasBeta) return out;
      const { beta: block, ...stable } = out;
      const kept = { ...stable, beta: block && typeof block === "object" && !Array.isArray(block) ? { ...block, dropped: true } : { dropped: true } };
      if (betaWhy) { said(entry.id + ": " + betaWhy + ", the beta left out"); return kept; }
      const begins = lineSaid(entry, entry.beta), answer = await betaFile;
      if (answer.error) { said(begins + (answer.error.late ? late + ", the beta left out" : " is refused: " + answer.error.message)); return kept; }
      let facts;
      try { facts = packFacts(answer.value); } catch (e) { said(begins + " is refused: " + e.message); return kept; }
      if (facts.version <= stable.version) return kept;           // not ahead: the beta's resting state between rounds
      try { checkFollowed({ ...line, version: stable.version + 1 }, answer.value, baseLevel, begins); } catch (e) { said(e.message); return kept; }
      const files = await settle(() => Promise.all(filesOf(line).map((f) => downloadFile(line, f, get))));
      if (files.error) { said(files.error.late ? begins + ": its files" + late + ", the beta left out" : files.error.message + " (from the beta's branch " + line.follow + "), the beta left out"); return kept; }
      const named = line.files === undefined ? {} : { files: files.value.map((f) => ({ path: f.path, to: f.to, sha256: f.sha256, bytes: f.bytes.length, kept: f.bytes })) };
      const notes = await notesFrom(betaNotes, facts.version, begins + ": its notes", said, late);
      return { ...stable, beta: { ...line, sha256: await sha256(answer.value), bytes: answer.value.length, version: facts.version, places: facts.places, needs: facts.needs,
        ...(facts.level === null ? {} : { level: facts.level }), ...named, followed: true, kept: answer.value, notes } };
    } finally { clearTimeout(timer); }
  }));
  return { data: { ...data, packs }, problems: problems.flat().filter((p) => p) };
}

// A beta's notes as they came (`pending`: settle's answer, null when no notes file is named: none), cut to `version`;
// null when they came too late (the day not known, not quiet), said beginning with `begins`; [] when they failed
// otherwise, a missing or broken notes file (no dated note: quiet), said with the download's own words.
async function notesFrom(pending, version, begins, said, late) {
  if (!pending) return [];
  const got = await pending;
  if (got.error) { said((got.error.late ? begins + late : got.error.message || String(got.error)) + ", so its last build day isn't known"); return got.error.late ? null : []; }
  return got.value.filter((c) => c.version <= version);
}

// A listed entry's picture, if it names one in form, or null. A pinned entry's is {path, sha256, bytes}, a PNG in the
// pack's repository at its commit; a followed entry's is {path} and nothing else, a PNG on the branch it follows (the
// file there changes when its author pushes, so no SHA-256 or size can be named for it).
export const PICTURE_LARGEST = 100 * 1024;
export const PICTURE_WIDEST = 600, PICTURE_TALLEST = 480;          // a followed picture's most, in pixels, 5:4
export function pictureOf(entry) {
  const p = entry && entry.picture;
  if (!p || typeof p !== "object" || typeof p.path !== "string" || !/\.png$/i.test(p.path)) return null;
  if (!p.path.split("/").every((part) => part && part !== "." && part !== ".." && PATH_PART.test(part))) return null;
  if (entry.follow !== undefined) return entry.commit === undefined && Object.keys(p).join() === "path" ? p : null;
  if (!SHA256.test(p.sha256 ?? "") || !Number.isInteger(p.bytes) || p.bytes <= 0 || p.bytes > PICTURE_LARGEST) return null;
  return p;
}

// The link of an entry's picture: the same repository as its pack, at the same commit, or at the head of the branch a
// followed entry follows (built as rawLink builds its pack's link).
export function pictureLink(entry) {
  const found = REPOSITORY.exec(entry.repository), picture = pictureOf(entry);
  if (!found || !picture || (entry.follow === undefined && !COMMIT.test(entry.commit ?? ""))) throw new Error(entry.id + ": no picture in form");
  const at = entry.follow !== undefined ? "refs/heads/" + branchOf(entry) : entry.commit;
  return RAW + found[1] + "/" + found[2] + "/" + at + "/" + picture.path.split("/").map(encodeURIComponent).join("/");
}

// An entry's picture, downloaded and held to the entry: the bytes, or an error that names the pack. A pinned entry's is
// held to its size, its SHA-256 and the PNG signature; a followed entry's to PICTURE_LARGEST bytes, the PNG signature
// and the width and height its header (IHDR) gives: exactly 5:4, at most PICTURE_WIDEST by PICTURE_TALLEST. The page
// shows it only then, and the parcel otherwise.
export async function downloadPicture(entry, get = fetchRaw) {
  const url = pictureLink(entry), picture = pictureOf(entry), follows = entry.follow !== undefined;
  let bytes;
  try { bytes = await fileAt(url, get, PICTURE_LARGEST, " for a picture"); } catch (e) { throw new Error(entry.id + ": the picture " + e.message); }
  if (!follows) {
    if (bytes.length !== picture.bytes) throw new Error(entry.id + ": the picture has " + bytes.length + " bytes, the listing says " + picture.bytes);
    if (await sha256(bytes) !== picture.sha256) throw new Error(entry.id + ": the picture is not the one the listing names (its SHA-256 differs)");
  }
  if (![0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a].every((b, i) => bytes[i] === b)) throw new Error(entry.id + ": the picture is not a PNG");
  if (follows) {
    // the first chunk of a PNG is its header: 13 bytes long, named IHDR, its width and its height first (big-endian)
    if (bytes.length < 24 || ![0, 0, 0, 13, 0x49, 0x48, 0x44, 0x52].every((b, i) => bytes[8 + i] === b)) throw new Error(entry.id + ": the picture's PNG has no header where it should be");
    const read = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength), width = read.getUint32(16), height = read.getUint32(20);
    const said = entry.id + ": the picture is " + width + " by " + height + " pixels";
    if (!width || !height || width * 4 !== height * 5) throw new Error(said + ", not 5:4");
    if (width > PICTURE_WIDEST || height > PICTURE_TALLEST) throw new Error(said + ", more than the " + PICTURE_WIDEST + " by " + PICTURE_TALLEST + " the page takes");
  }
  return bytes;
}

// ---- what's new: an entry's notes for each version of its pack (or of the base) ----
//
// A listed entry, pinned or followed, may name its notes file in its own repository, `changes: {path}`, a JSON object
// {changes: [...]}, a list newest first: {version, date?, items}; its author changes it without a pull request here.
// It is read at the head of the branch a followed entry follows, and at the head of the default branch (HEAD) for a
// pinned one, never at its commit. The base's entry alone carries its list in the entry, each note with its `release`
// ("0.36"): open-field's own notes, kept in catalog/changes.json and put into the base's entry when the listing is
// joined into packs.json (catalog/packs/base.json changes only at a release). tools/catalog_check.py holds the listing's to that form; the page trusts none of it all the same, and leaves
// out what is out of form, object by object, rather than refuse the pack.

export const CHANGES_MOST = 30;                 // the most versions' notes the page keeps for an entry
export const CHANGE_ITEMS_MOST = 8;             // the most lines a version's notes have
export const CHANGE_ITEM_LONGEST = 160;         // the longest line, in characters
export const CHANGES_LARGEST = 64 * 1024;       // the largest notes file the page takes from a pack's repository
const RELEASE = /^[0-9]{1,3}\.[0-9]{1,3}$/;

// A line the page may show as it is: 1 to `most` printable ASCII characters, not all spaces (no line break, no tab).
export function plainLine(text, most) {
  return typeof text === "string" && text.length >= 1 && text.length <= most && /^[\x20-\x7e]+$/.test(text) && /\S/.test(text);
}

// The notes of a list as the listing gives them, clean: [{version, date, release, items}], newest first, `date` and
// `release` a string or null. Never throws: an object out of form is left out (a bad version, no good line, a version
// not below the one kept before it, or above `upTo` when that is a number); a bad date or release is null; bad lines are
// left out and the first CHANGE_ITEMS_MOST good ones kept; CHANGES_MOST objects at most.
export function readChanges(value, upTo = null) {
  if (!Array.isArray(value)) return [];
  const kept = [];
  for (const c of value) {
    if (kept.length >= CHANGES_MOST) break;
    if (!c || typeof c !== "object" || Array.isArray(c)) continue;
    const version = c.version;
    if (!Number.isInteger(version) || version < 1) continue;
    if (typeof upTo === "number" && version > upTo) continue;
    if (kept.length && version >= kept[kept.length - 1].version) continue;
    const items = (Array.isArray(c.items) ? c.items : []).filter((t) => plainLine(t, CHANGE_ITEM_LONGEST)).slice(0, CHANGE_ITEMS_MOST);
    if (!items.length) continue;
    kept.push({ version, date: listedDate(c.date), release: typeof c.release === "string" && RELEASE.test(c.release) ? c.release : null, items });
  }
  return kept;
}

// The base's notes from the listing itself, up to its version; [] for none, and for any other entry (a pack's notes
// are a file in its repository: changesPath).
export function changesOf(entry) {
  return entry && entry.status === "bundled" && Array.isArray(entry.changes) ? readChanges(entry.changes, entry.version) : [];
}

// The path of a listed entry's notes file in its repository, pinned or followed, if it names one in form (a path as a
// picture's is judged, ending in .json), or null (the base's entry: its notes are a list in it).
export function changesPath(entry) {
  const c = entry && entry.status !== "bundled" ? entry.changes : null;
  if (!c || typeof c !== "object" || Array.isArray(c) || typeof c.path !== "string" || !/\.json$/i.test(c.path)) return null;
  return c.path.split("/").every((part) => part && part !== "." && part !== ".." && PATH_PART.test(part)) ? c.path : null;
}

// The link of a listed entry's notes file: the head of the branch a followed entry follows (built as pictureLink builds
// a followed picture's), the head of the default branch (HEAD) for a pinned one: never its commit, so the notes change
// without a new pin.
export function changesLink(entry) {
  const found = REPOSITORY.exec(entry.repository), path = changesPath(entry);
  if (!found || !path) throw new Error(entry.id + ": no notes file in form");
  const at = entry.follow !== undefined ? "refs/heads/" + branchOf(entry) : "HEAD";
  return RAW + found[1] + "/" + found[2] + "/" + at + "/" + path.split("/").map(encodeURIComponent).join("/");
}

// A listed entry's notes, downloaded from its repository (changesLink): readChanges of the file's `changes`, up to the
// entry's version (a followed entry's: the file's, once resolveFollowed took it; a pinned entry's default branch may be
// ahead of its pin, and its notes above the version offered are left out). An error that names the pack when the file
// cannot be had, is larger than CHANGES_LARGEST, is not JSON, or is not an object with a `changes` list.
export async function downloadChanges(entry, get = fetchRaw) {
  const url = changesLink(entry);
  let bytes;
  try { bytes = await fileAt(url, get, CHANGES_LARGEST, " for its notes"); } catch (e) { throw new Error(entry.id + ": the notes file " + e.message); }
  let parsed;
  try { parsed = JSON.parse(new TextDecoder("utf-8", { fatal: true }).decode(bytes)); }
  catch { throw new Error(entry.id + ": the notes file is not JSON"); }
  if (!parsed || typeof parsed !== "object" || Array.isArray(parsed) || !Array.isArray(parsed.changes)) throw new Error(entry.id + ": the notes file has no list of changes");
  return readChanges(parsed.changes, entry.version);
}

// ---- a pack's manual: a Markdown file in its repository ----
//
// A listed entry, pinned or followed, may name its manual, `manual: {path}`, a Markdown file (.md) in its own
// repository, read where its notes file is read (the head of the branch it follows, or of the default branch), so its
// author changes it without a pull request here. The page reads it into a tree (manual.mjs: readManual) and draws only
// that; the pictures it names come from the same repository at the same place, each held to the PNG signature and its
// size. No entry needs a manual. Beside its path it may name `unit`, a second file in the same format made for the
// unit's own screen (unitManualPath, downloadUnitManual; unit-notes.mjs lays it out); the page's panel shows `path`'s.

export { readManual, MANUAL_LARGEST, MANUAL_CARDS_MOST, MANUAL_BLOCKS_MOST, MANUAL_PICTURES_MOST, MANUAL_PICTURE_LARGEST, MANUAL_PICTURE_SIDE_MOST,
  MANUAL_TABLE_COLUMNS_MOST, MANUAL_TABLE_ROWS_MOST };

// A path of the repository a manual or its picture may have: 1 to 200 characters, parts in form, none `.` or `..`,
// ending in `ending`.
function filePathOk(path, ending) {
  if (typeof path !== "string" || path.length < 1 || path.length > 200 || !ending.test(path)) return false;
  return path.split("/").every((part) => part && part !== "." && part !== ".." && PATH_PART.test(part));
}

// The path of a listed entry's manual in its repository, if it names one in form (ending in .md), or null (the base's
// entry and a reserved one have none).
export function manualPath(entry) {
  const m = entry && entry.status === "listed" ? entry.manual : null;
  if (!m || typeof m !== "object" || Array.isArray(m)) return null;
  return filePathOk(m.path, /\.md$/i) ? m.path : null;
}

// The path of the manual laid out for the unit's own screen: the entry's `unit` path when it names one in form (a
// second file in the manual's format, `manual: {path, unit}`, judged as `path` is), else its manual's path, else null.
// The install page's own panel always shows `path`'s.
export function unitManualPath(entry) {
  const m = entry && entry.status === "listed" ? entry.manual : null;
  if (!m || typeof m !== "object" || Array.isArray(m)) return null;
  return filePathOk(m.unit, /\.md$/i) ? m.unit : manualPath(entry);
}

// Where a listed entry's manual is read: the head of the branch a followed entry follows, the head of the default
// branch (HEAD) for a pinned one, never its commit. The unit's manual is read at the same place.
function manualPlace(entry) {
  const found = REPOSITORY.exec(entry.repository);
  if (!found || !(manualPath(entry) || unitManualPath(entry))) throw new Error(entry.id + ": no manual in form");
  return RAW + found[1] + "/" + found[2] + "/" + (entry.follow !== undefined ? "refs/heads/" + branchOf(entry) : "HEAD") + "/";
}

// The link of a listed entry's manual (built as changesLink builds its notes file's).
export function manualLink(entry) {
  const path = manualPath(entry);
  if (!path) throw new Error(entry.id + ": no manual in form");
  return manualPlace(entry) + path.split("/").map(encodeURIComponent).join("/");
}

// The link of the manual laid out for the unit (unitManualPath), at the manual's place.
export function unitManualLink(entry) {
  const path = unitManualPath(entry);
  if (!path) throw new Error(entry.id + ": no manual in form");
  return manualPlace(entry) + path.split("/").map(encodeURIComponent).join("/");
}

// A manual file's bytes from `url`, held to MANUAL_LARGEST bytes and UTF-8: {bytes, text}, or an error naming the pack.
async function manualFileAt(entry, url, get) {
  let bytes;
  try { bytes = await fileAt(url, get, MANUAL_LARGEST, " for its manual"); } catch (e) { throw new Error(entry.id + ": the manual " + e.message); }
  let text;
  try { text = new TextDecoder("utf-8", { fatal: true }).decode(bytes); }
  catch { throw new Error(entry.id + ": the manual is not UTF-8 text"); }
  return { bytes, text };
}

// A listed entry's manual, downloaded from its repository (manualLink) and read (readManual): the tree, or an error
// that names the pack when the file cannot be had, is larger than MANUAL_LARGEST or is not UTF-8 text.
export async function downloadManual(entry, get = fetchRaw) {
  const { text } = await manualFileAt(entry, manualLink(entry), get);
  return readManual(text, manualPath(entry));
}

// The manual laid out for the unit (unitManualPath: its `unit` file, else its manual), downloaded and held as
// downloadManual holds one: {tree, bytes, path}, the tree read against the file's own folder, the file's bytes (the
// notes file's tag is their CRC-32) and its path in the repository; or an error that names the pack.
export async function downloadUnitManual(entry, get = fetchRaw) {
  const path = unitManualPath(entry);
  const { bytes, text } = await manualFileAt(entry, unitManualLink(entry), get);
  return { tree: readManual(text, path), bytes, path };
}

// The link of one picture of an entry's manual: `path` a repository path as readManual gives it (parts in form, ending
// in .png), in the same repository at the same place as the manual.
export function manualPictureLink(entry, path) {
  const at = manualPlace(entry);
  if (!filePathOk(path, /\.png$/i)) throw new Error(entry.id + ": no picture of its manual in form");
  return at + path.split("/").map(encodeURIComponent).join("/");
}

// One picture of an entry's manual, downloaded and held to MANUAL_PICTURE_LARGEST bytes, the PNG signature and the width
// and height its header (IHDR) gives, each 1 to MANUAL_PICTURE_SIDE_MOST pixels: the bytes, or an error that names the
// pack.
export async function downloadManualPicture(entry, path, get = fetchRaw) {
  const url = manualPictureLink(entry, path);
  let bytes;
  try { bytes = await fileAt(url, get, MANUAL_PICTURE_LARGEST, " for a manual's picture"); } catch (e) { throw new Error(entry.id + ": the manual's picture " + e.message); }
  if (![0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a].every((b, i) => bytes[i] === b)) throw new Error(entry.id + ": the manual's picture is not a PNG");
  // the first chunk of a PNG is its header: 13 bytes long, named IHDR, its width and its height first (big-endian)
  if (bytes.length < 24 || ![0, 0, 0, 13, 0x49, 0x48, 0x44, 0x52].every((b, i) => bytes[8 + i] === b)) throw new Error(entry.id + ": the manual's picture's PNG has no header where it should be");
  const read = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength), width = read.getUint32(16), height = read.getUint32(20);
  if (!width || !height || width > MANUAL_PICTURE_SIDE_MOST || height > MANUAL_PICTURE_SIDE_MOST) {
    throw new Error(entry.id + ": the manual's picture is " + width + " by " + height + " pixels, not 1 to " + MANUAL_PICTURE_SIDE_MOST + " each side");
  }
  return bytes;
}

// The notes of the versions after `from` up to `to` (from < version <= to), newest first: what is new for a unit that
// has `from`. No `from` (null): every version up to `to`; no `to` (null): no upper end.
export function changesSince(list, from, to) {
  return (Array.isArray(list) ? list : []).filter((c) => (from == null || c.version > from) && (to == null || c.version <= to));
}

const MONTHS_SMALL = ["jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"];
// A note's date as the page says it, the browser's language aside: "4 dec" in today's year, "4 dec 2025" in another;
// "" for none or a date out of form.
export function changeDate(date, today = new Date()) {
  if (!listedDate(date)) return "";
  const [y, m, d] = date.split("-").map(Number), words = d + " " + MONTHS_SMALL[m - 1];
  return y === today.getFullYear() ? words : words + " " + y;
}

// ---- likes: the like counter of likes/, the page's one other site ----
//
// A pack's tile has a like button, and the packs can be put in order of their likes ("liked"), when the page has a like
// counter to ask: LIKES, a Cloudflare Worker's site (https://<name>.<account>.workers.dev, nothing else); on a page served from
// this computer, ?likes=http://localhost:<port> may stand in for it (likes/dev.mjs). The counter gets no pack and no
// file: the page asks it for the counts once when it opens (GET /counts) and sends it a like or its taking back when a
// heart is clicked (POST /like). No cookie goes with either.

const LIKES_SITE = /^https:\/\/([a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?\.)+workers\.dev$/;
const LIKES_HERE = /^http:\/\/(localhost|127\.0\.0\.1)(:[0-9]{1,5})?$/;
export const LIKES_WAIT = 5000;          // how long the page waits for the counts, in milliseconds
export const LIKE_WAIT = 10000;          // and for the answer to a like
export const LIKES_NOTE = "Likes are counted by open-field's like counter, which keeps a scrambled code of your network's address, never the address.";

// The like counter the page asks: `set` (LIKES) when it is a workers.dev site; on a page served from this computer
// (its host localhost or 127.0.0.1), the query's likes=http://localhost:<port> in its place, never elsewhere. "" for none.
export function likesAddress(hostname, search, set = LIKES) {
  if (hostname === "localhost" || hostname === "127.0.0.1") {
    const asked = new URLSearchParams(search || "").get("likes");
    if (asked !== null) return LIKES_HERE.test(asked) ? asked : "";
  }
  return typeof set === "string" && LIKES_SITE.test(set) ? set : "";
}

// The counter's counts, its answer to GET /counts: {"counts": {"<id>": n}}, each n a whole number of 0 or more, as a
// Map id -> n; anything else an error.
export function readCounts(data) {
  const counts = data && typeof data === "object" && !Array.isArray(data) ? data.counts : null;
  if (!counts || typeof counts !== "object" || Array.isArray(counts)) throw new Error("not {\"counts\": {\"<id>\": n}}");
  const out = new Map();
  for (const [id, n] of Object.entries(counts)) {
    if (!id || !Number.isSafeInteger(n) || n < 0) throw new Error("the count of " + quoted(id) + " is not a whole number of 0 or more");
    out.set(id, n);
  }
  return out;
}

// The id a pack's likes are counted under, here and by the counter: the id it had before a new name (its entry's
// `formerly`, docs/catalog.md), so that its likes and the hearts given carry over; its own id when it has none.
export function likeKey(entry) {
  return typeof entry.formerly === "string" && entry.formerly ? entry.formerly : entry.id;
}

// What a like button says: the heart and the count, a full heart when this browser liked the pack, the heart alone for
// none. (The full heart asks for its text form: some systems draw it as a red picture otherwise.)
export function likeWords(count, liked) {
  return (liked ? "\u2665\ufe0e" : "\u2661") + (count > 0 ? " " + count : "");
}

// The packs this browser liked, as it kept them (a list of ids, each pack's likeKey): a Set, empty when nothing or
// nothing readable was kept.
export function readLiked(text) {
  let kept;
  try { kept = JSON.parse(text); } catch (e) { return new Set(); }
  return new Set(Array.isArray(kept) ? kept.filter((id) => typeof id === "string" && id) : []);
}

// The counter's answer to a like of the pack `id` (POST /like): {count, counted, why}, `count` null when it gives none;
// null when the answer is not one (another pack's, no "counted", a count that is not a whole number of 0 or more).
export function readLikeAnswer(data, id) {
  if (!data || typeof data !== "object" || Array.isArray(data) || typeof data.counted !== "boolean") return null;
  if (data.id !== undefined && data.id !== id) return null;
  const count = data.count === undefined ? null : data.count;
  if (count !== null && !(Number.isSafeInteger(count) && count >= 0)) return null;
  if (data.counted && count === null) return null;
  return { count, counted: data.counted, why: typeof data.why === "string" ? data.why : "" };
}

// The counter's reasons for counting nothing (likes/worker.mjs), in plain words.
const WHY_WORDS = new Map([
  ["already liked", "Your network's like of it was already counted."],
  ["not liked", "The like counter had no like of it from your network to take back."],
  ["too many likes and unlikes from this network this hour", "Too many likes from your network this hour: try again later."],
  ["not a listed pack", "The like counter doesn't know this pack yet."],
  ["the listing cannot be read just now", "The like counter can't read the list of packs just now: try again later."],
  ["origin not allowed", "The like counter doesn't take likes from this page."],
]);

// A button after the counter's answer (readLikeAnswer's; null for none it could read) to a like (`on`) or its taking
// back, from what it showed before the click ({liked, count}): {liked, count, note}. Counted: liked as asked, the
// counter's count, no note. Not counted: the counter's count, liked as the counter holds it where its reason says (a
// like already counted from this network: liked; none to take back: not liked), else as before, and its reason in
// plain words as the note. No answer it could read: as before.
export function likeAfter(before, on, answer) {
  if (!answer) return { liked: before.liked, count: before.count, note: "The like counter's answer could not be read: nothing changed." };
  if (answer.counted) return { liked: !!on, count: answer.count, note: "" };
  const liked = answer.why === "already liked" ? true : answer.why === "not liked" ? false : before.liked;
  const note = WHY_WORDS.get(answer.why) || (answer.why ? "The like counter didn't count it: " + answer.why.slice(0, 100) + "." : "The like counter didn't count it.");
  return { liked, count: answer.count === null ? before.count : answer.count, note };
}

// The other load from another site: the like counter's (counterOk), for its counts and a like.
const fetchCounter = (url, options) => fetch(url, options);
const counterOk = (address) => typeof address === "string" && (LIKES_SITE.test(address) || LIKES_HERE.test(address));

// One request to the like counter at `address` (likesAddress's): {ok, status, data}, its answer read as JSON whatever
// its status, or an error that says, after "the like counter", what went wrong. It waits `wait` milliseconds at most.
async function askCounter(address, path, options, get, wait) {
  if (!counterOk(address)) throw new Error("is not at a like counter's address");
  const stop = new AbortController();
  const timer = setTimeout(() => stop.abort(), wait);
  try {
    let answer;
    try { answer = await get(address + path, { ...options, credentials: "omit", redirect: "error", signal: stop.signal }); }
    catch (e) { throw new Error(stop.signal.aborted ? "gave no answer in " + wait / 1000 + " s" : "could not be reached"); }
    let data;
    try { data = await answer.json(); }
    catch (e) { throw new Error(stop.signal.aborted ? "gave no answer in " + wait / 1000 + " s" : "answered " + answer.status + ", not in JSON"); }
    return { ok: answer.ok, status: answer.status, data };
  } finally {
    clearTimeout(timer);
  }
}

// The counts of likes (GET /counts): readCounts's Map, or an error that says what went wrong after "the like counter".
// Asked of the counter at each opening, not taken from the browser's cache, where the counts of a page opened a moment
// before would still be (the counter lets browsers keep them a minute): a like just given would be missing from them.
export async function likeCounts(address, get = fetchCounter, wait = LIKES_WAIT) {
  const { ok, status, data } = await askCounter(address, "/counts", { method: "GET", cache: "no-cache" }, get, wait);
  if (!ok) throw new Error("answered " + status);
  try { return readCounts(data); } catch (e) { throw new Error("gave counts out of form (" + e.message + ")"); }
}

// A like of the pack `id` (`on` true) or its taking back (POST /like), `id` its likeKey: readLikeAnswer's answer, null
// when the counter's answer is not one; an error when there was no answer.
export async function sendLike(address, id, on, get = fetchCounter, wait = LIKE_WAIT) {
  const { data } = await askCounter(address, "/like", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify({ id, on: !!on }) }, get, wait);
  return readLikeAnswer(data, id);
}
