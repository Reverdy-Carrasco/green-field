// Checks packs-live.mjs, the logic of the install page's live list of packs, with no unit:
//
//   node open-field/validate-packs-live.mjs
//
// The unit's files are given as the door gives them (name, size, SHA-256, whether the loader takes the name), with the
// sizes and SHA-256 of real pack files: the page's own base.pack beside this file, read from its header, and our
// packs as the listing names them (the set of OS 1.7.3's first release, and a later set of the same four). Held here:
// every state a row can have; the eight rules (a tick is "on the unit after the change"; an update only when its
// button is pressed; a new base brings each listed pack on the unit that is older than the listing's, or another file
// of its version, to the listing's file, ticked and locked, and keeps a newer one or one of a version it can't read; the
// base never comes off; a pack another needs is ticked with it; 32 packs at most and no name the loader would not take;
// the plan's order, removals first and base.pack last; the way back for one pack is to untick it), and rule 8, the pack
// files picked on the computer with the + tile. Exit 0 when every check passes.
import { readFileSync } from "node:fs";
import { createHash } from "node:crypto";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";
import { readListing, knownVersions, unitManualPath as unitManualPathOf, FOLLOWED_WAIT } from "./catalog.mjs";
import * as P from "./packs-live.mjs";
import { pathWords } from "./door.mjs";

const here = dirname(fileURLToPath(import.meta.url));
let passed = 0, failed = 0;
function check(what, ok, more = "") {
  if (ok) passed++;
  else { failed++; console.log("FAIL  " + what + (more ? "  " + more : "")); }
}

// ---------- the page's own base.pack, as the page holds it: base-pack.json and the file it names, its header read ----------

const named = JSON.parse(readFileSync(join(here, "base-pack.json"), "utf8"));
const baseBytes = new Uint8Array(readFileSync(join(here, named.file)));
const view = new DataView(baseBytes.buffer, baseBytes.byteOffset, baseBytes.byteLength);
const magic = String.fromCharCode(...baseBytes.subarray(0, 8));
const packName = String.fromCharCode(...baseBytes.subarray(40, 56)).replace(/\0+$/, "");
const headerVersion = view.getUint32(72, true);
check("the page's base.pack is the file base-pack.json names", baseBytes.length === named.bytes && createHash("sha256").update(baseBytes).digest("hex") === named.sha256);
check("its header: a pack file named base, of the version base-pack.json says", magic === "OP1FPACK" && packName === "base" && headerVersion === named.version, magic + " " + packName + " " + headerVersion);
const OS = "1.7.3";

// ---------- two listings: the first release's set, and a later one of the same four ----------

const REPO = "https://github.com/LaP0573/open-field-packs";
const FIRST = "c7953464dffe065211ee8960f5ab12541fd5e89f", LATER = "0123456789abcdef0123456789abcdef01234567";
const N1 = {
  base: { sha256: "5c9a5ead757e4bc7d21b592a4bb2fe59edc7758d7f9749d462e5b059f43b59d3", bytes: 107492, version: 17, release: "0.3" },
  "8 tracks": { sha256: "dffc324f1cb0a45fd42592418678904686f5cb240f4b135f4804d43f6cd8bf2f", bytes: 99484, version: 7 },
  "fx train": { sha256: "58d07f9f5c69ba25e50b59b4920961da5a861e931dbf9a2e621775e49b5f68f8", bytes: 426794, version: 10 },
  lfo: { sha256: "22f7eafa2f002100ddb5d733a47b2de58b664e5cb2565090c11b72e6871e3363", bytes: 375422, version: 8 },
  sidechain: { sha256: "505570137195cff863a7b794ec35c70b59ad239528ba93c46095cfa16cf689be", bytes: 104062, version: 7 },
  wink: { sha256: "35ff760bd94daf67f20f960d8c3304d3bf533b07c094d6530c942f9df05b5085", bytes: 2130, version: 1 },
  yoyo: { sha256: "e0b949f11b525a880582617c00c6491e3703dd3d9ce1444fafb47fa4aee7ef54", bytes: 4381, version: 1 },
  list: { sha256: "39e1aa2190c646a214d0f95e28de3214372051826104707d7f9555fc24b626d7", bytes: 7281, version: 1 },
};
const R2 = {
  base: { sha256: "06af62738e87d40c539297b24a56f2ff2c77275308698e9885d2f5a1a67dce83", bytes: 120278, version: 21, release: "0.6" },
  "8 tracks": { sha256: "9ba0a800b3cf3a67beb987e538e0ded123fc3259ebe352fe9c28854320f8c03e", bytes: 104352, version: 8 },
  "fx train": { sha256: "de8d669c6200fe97b16c7f6ef8b9092bdc0ad5486c6a6e8c7d780ce0eefa6d68", bytes: 482342, version: 11 },
  lfo: { sha256: "d2215f995b523baa89a771eae030ec50a583fa61361b1393dd20b32be050d664", bytes: 430062, version: 9 },
  sidechain: { sha256: "9c5d031d1da64a85e3adca74ea2c74159e964657186fbb69787a395eb195b02f", bytes: 106150, version: 8 },
};
const CATS = { tape: "tape", effects: "effects", synths: "synths", drums: "drums", modulation: "modulation", sequencing: "sequencing", mixer: "mixer", looks: "screens and looks", tools: "tools", examples: "examples", library: "library" };
const FEATURES = [["8 tracks", "tape"], ["fx train", "effects"], ["lfo", "modulation"], ["sidechain", "mixer"]];

function listingOf(set, commit, extra = [], earlier = null) {
  const packs = [{ id: "base", author: "open-field", status: "bundled", categories: ["library"], description: "the base", path: "builder/base.pack", sha256: set.base.sha256, bytes: set.base.bytes, version: set.base.version, firmware: OS, places: 14, needs: [], folders: [] }];
  for (const [id, cat] of FEATURES) {
    const e = { id, author: "open-field", status: "listed", categories: [cat], description: id, repository: REPO, commit, path: id + ".pack", sha256: set[id].sha256, bytes: set[id].bytes, version: set[id].version, firmware: OS, places: 1, needs: ["base"], folders: [] };
    if (earlier && earlier[id]) e.earlier = earlier[id];
    packs.push(e);
  }
  for (const id of ["wink", "yoyo", "list"]) packs.push({ id, author: "open-field", status: "reserved", categories: ["examples"], description: id, path: id + ".pack", sha256: N1[id].sha256, bytes: N1[id].bytes, version: 1, firmware: OS, places: 0, needs: [], folders: [] });
  return { about: "", categories: CATS, packs: packs.concat(extra) };
}
const unitFile = (name, set, id) => ({ name, size: set[id].bytes, sha256: set[id].sha256, isPack: true, sizeUnknown: false, nameCut: false });
const n1Unit = () => [unitFile("8 tracks.pack", N1, "8 tracks"), unitFile("base.pack", N1, "base"), unitFile("fx train.pack", N1, "fx train"), unitFile("lfo.pack", N1, "lfo"),
  unitFile("list.pack", N1, "list"), unitFile("sidechain.pack", N1, "sidechain"), unitFile("wink.pack", N1, "wink"), unitFile("yoyo.pack", N1, "yoyo")];
const pageBase = (set) => ({ sha256: set.base.sha256, size: set.base.bytes, version: set.base.version, release: set.base.release });
function rowsFor(data, files, hello, base, extraKnown = [], unitMore = {}) {
  const listing = readListing(data, OS);
  const known = knownVersions(data, OS);
  for (const [sha, v] of extraKnown) known.set(sha, v);
  return { listing, rows: P.readRows({ listing, base, unit: Object.assign({ hello, files }, unitMore), known }) };
}
const row = (rows, key) => [rows.base, ...rows.listed, ...rows.others].find((r) => r.key === key);

// ---------- 1. a unit with the first release's set, against its own listing: everything on, nothing to do ----------

{
  const { listing, rows } = rowsFor(listingOf(N1, FIRST), n1Unit(), { baseVersion: 17, release: "0.3" }, pageBase(N1));
  check("the base on the unit is the page's own: on", rows.base.state === P.STATE.on);
  check("the four listed packs: on your OP-1, at their listed versions", rows.listed.length === 4 && rows.listed.every((r) => r.state === P.STATE.on && r.unitVersion === r.offerVersion));
  check("the examples are not offered: shown as on the unit and not in the list", rows.others.map((r) => r.key).sort().join(",") === "list.pack,wink.pack,yoyo.pack" && rows.others.every((r) => r.state === P.STATE.notListed && r.knownId));
  check("the examples are never offered to add", !rows.listed.some((r) => ["wink", "yoyo", "list"].includes(r.entry.id)) && !listing.offered.has("wink"));
  const choices = P.initialChoices(rows);
  check("rule 1: what is on the unit comes ticked", [...choices.ticked].sort().join(",") === "8 tracks.pack,fx train.pack,lfo.pack,list.pack,sidechain.pack,wink.pack,yoyo.pack");
  const r = P.resolve(rows, choices, listing, pageBase(N1));
  check("nothing to change at the start", r.plan.send.length === 0 && r.plan.remove.length === 0 && r.problems.length === 0 && r.counts.packsAfter === 8);
  check("no update offered where none is out", !P.updateOffered(rows.base) && rows.listed.every((x) => !P.updateOffered(x)));
  // rule 1 and the way back for one pack: untick it
  choices.ticked.delete("wink.pack");
  choices.ticked.delete("lfo.pack");
  const r2 = P.resolve(rows, choices, listing, pageBase(N1));
  check("rule 1: unticking marks for removal (wink, lfo)", r2.plan.remove.join(",") === "lfo.pack,wink.pack" && r2.plan.send.length === 0);
  check("a row coming off: its words and its dot", P.stateWords(row(rows, "wink.pack"), r2.view.get("wink.pack")) === "coming off" && P.stateColour(row(rows, "wink.pack"), r2.view.get("wink.pack")) === "red");
  check("the bar's lines for two removals", JSON.stringify(P.changeLines(rows, r2)) === JSON.stringify([{ sign: "−", text: "lfo" }, { sign: "−", text: "wink" }]));
  // rule 4: the base can never be unticked, whatever the ticks say
  choices.ticked.delete("base.pack");
  const r3 = P.resolve(rows, choices, listing, pageBase(N1));
  check("rule 4: the base never comes off", !r3.plan.remove.some((n) => n.toLowerCase() === "base.pack") && r3.view.get("base.pack").ticked && r3.view.get("base.pack").locked);
}

// ---------- 2. every state of a row ----------

{
  const data = listingOf(R2, LATER, [], { lfo: [{ version: 8, sha256: N1.lfo.sha256 }] });
  const files = [unitFile("base.pack", N1, "base"), unitFile("lfo.pack", N1, "lfo"),
    { name: "fx train.pack", size: 2130, sha256: N1.wink.sha256, isPack: true },            // a pack of that name, other bytes, no known version
    { name: "8 tracks.pack", size: 104352, sha256: null, isPack: true, hashError: "unreadable" },
    { name: "dub.pack", size: 9000, sha256: "aa".repeat(32), isPack: true },
    { name: "notes.txt", size: 12, sha256: null, isPack: false },
    unitFile("wink.pack", N1, "wink")];
  const { listing, rows } = rowsFor(data, files, { baseVersion: 17, release: "0.3" }, pageBase(R2));
  check("the base: an update is out (base 17 on the unit, 21 beside the page)", rows.base.state === P.STATE.update && P.updateOffered(rows.base));
  check("an older file the listing names as earlier: an update is out", row(rows, "lfo.pack").state === P.STATE.update && row(rows, "lfo.pack").unitVersion === 8 && row(rows, "lfo.pack").offerVersion === 9);
  check("its words", P.stateWords(row(rows, "lfo.pack")) === "v8 on your OP-1 · v9 is out" && P.stateColour(row(rows, "lfo.pack")) === "ochre", P.stateWords(row(rows, "lfo.pack")));
  check("same name, other bytes, no version known: a different file", row(rows, "fx train.pack").state === P.STATE.different && P.stateColour(row(rows, "fx train.pack")) === "blue");
  check("a file whose fingerprint could not be read: a different file", row(rows, "8 tracks.pack").state === P.STATE.different);
  check("listed and not on the unit: not on it, unticked", row(rows, "sidechain.pack").state === P.STATE.absent && !P.initialChoices(rows).ticked.has("sidechain.pack"));
  check("on the unit and not in the listing: kept", row(rows, "dub.pack").state === P.STATE.notListed && P.initialChoices(rows).ticked.has("dub.pack"));
  check("a name the loader does not take: left out at the start, never removed from here", row(rows, "notes.txt").state === P.STATE.leftOut);
  const choices = P.initialChoices(rows);
  choices.ticked.delete("notes.txt");
  const r = P.resolve(rows, choices, listing, pageBase(R2));
  check("left out: locked, kept", r.view.get("notes.txt").locked && r.view.get("notes.txt").action === P.ACTION.keep && !r.plan.remove.includes("notes.txt"));
  check("rule 2: no update made until its button is pressed", r.plan.send.length === 0);
  choices.updates.add("lfo.pack");
  choices.ticked.add("sidechain.pack");
  const r2 = P.resolve(rows, choices, listing, pageBase(R2));
  check("rule 2: the update pressed sends the listing's file under the unit's name", r2.plan.send.some((s) => s.name === "lfo.pack" && s.kind === "update" && s.sha256 === R2.lfo.sha256 && s.version === 9));
  check("rule 1: ticking a listed pack adds it", r2.plan.send.some((s) => s.name === "sidechain.pack" && s.kind === "add"));
  check("the bar's lines", JSON.stringify(P.changeLines(rows, r2)) === JSON.stringify([{ sign: "↑", text: "lfo 8 → 9" }, { sign: "+", text: "sidechain" }]), JSON.stringify(P.changeLines(rows, r2)));
  check("the counts: one new, one updated, the bytes", r2.counts.added === 1 && r2.counts.updated === 1 && r2.counts.bytes === R2.lfo.bytes + R2.sidechain.bytes);
  // the same listing without the earlier versions: the older file is only "a different file", and its button still offers the listing's
  const plain = rowsFor(listingOf(R2, LATER), [unitFile("base.pack", N1, "base"), unitFile("lfo.pack", N1, "lfo")], { baseVersion: 17, release: "0.3" }, pageBase(R2));
  check("without the listing's earlier versions: a different file, its button still offered", row(plain.rows, "lfo.pack").state === P.STATE.different && P.updateOffered(row(plain.rows, "lfo.pack")));
  // the page's own record names the version it sent
  const remembered = rowsFor(listingOf(R2, LATER), [unitFile("base.pack", N1, "base"), unitFile("lfo.pack", N1, "lfo")], { baseVersion: 17, release: "0.3" }, pageBase(R2), [[N1.lfo.sha256, { id: "lfo", version: 8 }]]);
  check("a version the page's own record knows: an update is out", row(remembered.rows, "lfo.pack").state === P.STATE.update);
  // a base on the unit newer than the page's: a different file, no update offered (its way back is the install's)
  const newer = rowsFor(listingOf(N1, FIRST), n1Unit().map((f) => (f.name === "base.pack" ? Object.assign({}, f, { sha256: "bb".repeat(32), size: 181866 }) : f)), { baseVersion: 25, release: "0.7" }, pageBase(N1));
  check("a newer base on the unit: a different file, no update offered", newer.rows.base.state === P.STATE.different && !P.updateOffered(newer.rows.base));
  check("the header's words for each base", P.baseWords(rows).includes("0.6 is out") && P.baseWords(newer.rows).includes("didn't bring"), P.baseWords(rows));
  // the owner's ask (2026-11-20): when a change is offered, the version on the unit and the list's are both said
  check("a different file, its version unknown: the list's version said", P.stateWords(row(plain.rows, "lfo.pack")) === "a different file on your OP-1 · the list has v9", P.stateWords(row(plain.rows, "lfo.pack")));
  const ahead = rowsFor(listingOf(N1, FIRST), [unitFile("base.pack", N1, "base"), unitFile("lfo.pack", R2, "lfo")], { baseVersion: 17, release: "0.3" }, pageBase(N1), [[R2.lfo.sha256, { id: "lfo", version: 9 }]]);
  check("a newer file than the list's: both versions said", row(ahead.rows, "lfo.pack").state === P.STATE.different && P.stateWords(row(ahead.rows, "lfo.pack")) === "v9 on your OP-1 · the list has an older v8", P.stateWords(row(ahead.rows, "lfo.pack")));
  check("a newer base on the unit: the page's own release said too", P.baseWords(newer.rows).includes("(this page has 0.3)"), P.baseWords(newer.rows));
  // a door of build 5 gives each file's own version (the protocol's section 14): used when the fingerprint is unknown
  const withHeader = (f, version, name) => Object.assign(f, { headerVersion: version, headerName: name, headerOsId: 0x1AEB34D1 });
  const told = rowsFor(listingOf(N1, FIRST), [unitFile("base.pack", N1, "base"), withHeader(unitFile("lfo.pack", R2, "lfo"), 9, "lfo"), withHeader(unitFile("8 tracks.pack", R2, "8 tracks"), 6, "8 tracks"), withHeader(unitFile("sidechain.pack", R2, "sidechain"), 8, "wink")], { baseVersion: 17, release: "0.3" }, pageBase(N1));
  check("the header's version, newer than the list's: both said, no update", row(told.rows, "lfo.pack").unitVersion === 9 && P.stateWords(row(told.rows, "lfo.pack")) === "v9 on your OP-1 · the list has an older v8", P.stateWords(row(told.rows, "lfo.pack")));
  check("the header's version, older than the list's: an update is out", row(told.rows, "8 tracks.pack").state === P.STATE.update && P.stateWords(row(told.rows, "8 tracks.pack")) === "v6 on your OP-1 · v7 is out", P.stateWords(row(told.rows, "8 tracks.pack")));
  const other = rowsFor(listingOf(N1, FIRST), [unitFile("base.pack", N1, "base"), Object.assign(unitFile("lfo.pack", R2, "lfo"), { headerVersion: 9, headerName: "lfo", headerOsId: 0xD67577F9 }), Object.assign(unitFile("zap.pack", R2, "lfo"), { headerVersion: 2, headerName: "zap", headerOsId: 0xD67577F9 })], { baseVersion: 17, release: "0.3", osId: 0x1AEB34D1 }, pageBase(N1));
  check("a listed pack made for another OS version: said, grey, its header's version not taken", row(other.rows, "lfo.pack").otherFirmware && row(other.rows, "lfo.pack").unitVersion === null && P.stateWords(row(other.rows, "lfo.pack")).startsWith("made for another OS version") && P.stateColour(row(other.rows, "lfo.pack")) === "grey");
  check("a pack not in the list made for another OS version: said too", row(other.rows, "zap.pack").otherFirmware && P.stateWords(row(other.rows, "zap.pack")).startsWith("made for another OS version"));
  check("the unit's own OS version: nothing said", !row(told.rows, "lfo.pack").otherFirmware);
  check("a header naming another pack: its version not taken", row(told.rows, "sidechain.pack").unitVersion === null && row(told.rows, "sidechain.pack").state === P.STATE.different);
}

// ---------- 3. rule 3: a new base brings the listed packs it needs (the first release's set, a listing of the later set) ----------

// a door older than build 5 (its hello says no protocol nor build): no file's header, so no version read but by a SHA-256
{
  const data = listingOf(R2, LATER);
  const { listing, rows } = rowsFor(data, n1Unit(), { baseVersion: 17, release: "0.3" }, pageBase(R2));
  check("every listed pack of the first set: a different file against the later listing, on a door that gives no header", rows.listed.every((r) => r.state === P.STATE.different) && !rows.headers);
  const choices = P.initialChoices(rows);
  choices.ticked.delete("lfo.pack");                                                       // the owner had unticked one
  choices.updates.add("base.pack");
  const r = P.resolve(rows, choices, listing, pageBase(R2));
  check("rule 3: the new base comes", r.baseComes && r.plan.send.some((s) => s.kind === "base" && s.sha256 === R2.base.sha256));
  check("rule 3: each listed pack on the unit moves to the listing's file, ticked and locked", ["8 tracks.pack", "fx train.pack", "lfo.pack", "sidechain.pack"].every((k) => {
    const v = r.view.get(k);
    return v.ticked && v.locked && v.why === "comes with the new base" && v.action === P.ACTION.update && r.plan.send.some((s) => s.key === k && s.sha256 === R2[s.id].sha256);
  }));
  check("rule 3: the examples, unknown to the listing as files to offer, stay as they are", ["wink.pack", "yoyo.pack", "list.pack"].every((k) => r.view.get(k).action === P.ACTION.keep) && r.plan.remove.length === 0);
  check("rule 7: base.pack last among the files sent", r.plan.send[r.plan.send.length - 1].name === "base.pack" && r.plan.send.length === 5);
  check("the bar's line for the base", P.changeLines(rows, r).some((l) => l.sign === "↑" && l.text === "base 17 → 21"));
  // a listed pack not on the unit is not forced in
  const fewer = rowsFor(data, n1Unit().filter((f) => f.name !== "sidechain.pack"), { baseVersion: 17, release: "0.3" }, pageBase(R2));
  const c2 = P.initialChoices(fewer.rows);
  c2.updates.add("base.pack");
  const r2 = P.resolve(fewer.rows, c2, fewer.listing, pageBase(R2));
  check("rule 3: a listed pack that is not on the unit stays off", !r2.plan.send.some((s) => s.key === "sidechain.pack") && r2.view.get("sidechain.pack").action === P.ACTION.none);
  // the base's update not pressed: nothing forced
  const c3 = P.initialChoices(rows);
  const r3 = P.resolve(rows, c3, listing, pageBase(R2));
  check("rule 3 only with the base's update: nothing forced otherwise", !r3.baseComes && r3.plan.send.length === 0 && [...r3.view.values()].every((v) => v.why !== "comes with the new base"));
  // each door, the same files of a version the page can't read: kept where the door gives headers, moved where it doesn't
  const withBase = (hello, extraKnown = [], files = n1Unit()) => {
    const u = rowsFor(data, files, hello, pageBase(R2), extraKnown);
    const c = P.initialChoices(u.rows);
    c.updates.add("base.pack");
    return { rows: u.rows, r: P.resolve(u.rows, c, u.listing, pageBase(R2)) };
  };
  const keptAll = (x) => x.r.baseComes && x.r.plan.send.map((s) => s.key).join() === "base.pack" &&
    x.rows.listed.every((y) => { const v = x.r.view.get(y.key); return v.ticked && !v.locked && v.why === "" && v.action === P.ACTION.keep && !v.forced; });
  const movedAll = (x) => x.r.baseComes && x.rows.listed.every((y) => { const v = x.r.view.get(y.key); return v.locked && v.why === "comes with the new base" && v.action === P.ACTION.update && v.forced; });
  const build5 = withBase({ baseVersion: 17, release: "0.3", protocol: 3, maxRemovals: 32, build: 5 });
  check("rule 3, a door of build 5 (headers): files whose version the page can't read stay, ticked and free; the base alone goes", build5.rows.headers && keptAll(build5));
  const build4 = withBase({ baseVersion: 17, release: "0.3", protocol: 3, maxRemovals: 32, build: 4 });
  check("rule 3, a door of build 4 (no headers): the same files move with the new base, as before", !build4.rows.headers && movedAll(build4));
  check("rule 3, a door with no protocol said: the same", !rows.headers && movedAll({ rows, r }));
  // a file the page's own record knows as newer (by its SHA-256) stays on any door
  const recorded = withBase({ baseVersion: 17, release: "0.3" }, [["cc".repeat(32), { id: "lfo", version: 10 }]],
    n1Unit().map((f) => (f.name === "lfo.pack" ? Object.assign({}, f, { sha256: "cc".repeat(32) }) : f)));
  check("rule 3, a door with no headers: lfo known as v10 by its SHA-256 stays, the others move", !recorded.rows.headers && row(recorded.rows, "lfo.pack").unitVersion === 10 &&
    recorded.r.view.get("lfo.pack").action === P.ACTION.keep && !recorded.r.view.get("lfo.pack").locked && !recorded.r.view.get("lfo.pack").forced &&
    ["8 tracks.pack", "fx train.pack", "sidechain.pack"].every((k) => recorded.r.view.get(k).forced && recorded.r.view.get(k).action === P.ACTION.update));
}

// rule 3 and a file newer than the listing's (open-field issue 274): a maker's lfo v10 on the unit, the listing's v9
{
  const OS_ID = 0x1AEB34D1, OTHER_OS = 0xD67577F9;
  // a door of build 5: each file's own header, the first set's at their versions
  const hello = { baseVersion: 17, release: "0.3", osId: OS_ID, protocol: 3, maxRemovals: 32, build: 5 };
  const headed = () => n1Unit().map((f) => {
    const id = f.name.replace(/\.pack$/, "");
    return FEATURES.some(([x]) => x === id) ? Object.assign({}, f, { headerVersion: N1[id].version, headerName: id, headerOsId: OS_ID }) : f;
  });
  const lfoFile = (sha, header) => Object.assign({ name: "lfo.pack", size: 431000, sha256: sha, isPack: true, sizeUnknown: false, nameCut: false },
    header ? { headerVersion: header.version, headerName: "lfo", headerOsId: header.os ?? OS_ID } : {});
  // a listed pack that needs lfo, on the unit at v1 (by its header) while the listing has v2: the new base moves it
  const rider = { id: "rider", author: "someone", status: "listed", categories: ["modulation"], description: "rides lfo", repository: "https://github.com/someone/rider", commit: LATER,
    path: "rider.pack", sha256: "71".repeat(32), bytes: 5000, version: 2, firmware: OS, places: 0, needs: ["base", "lfo"], folders: [] };
  const riderFile = { name: "rider.pack", size: 4900, sha256: "72".repeat(32), isPack: true, sizeUnknown: false, nameCut: false, headerVersion: 1, headerName: "rider", headerOsId: OS_ID };
  // only the base's update chosen (and lfo's own, when asked)
  const run = (lfo, updates = [], extra = []) => {
    const { listing, rows } = rowsFor(listingOf(R2, LATER, extra), headed().map((f) => (f.name === "lfo.pack" ? lfo : f)).concat(extra.length ? [riderFile] : []), hello, pageBase(R2));
    const choices = P.initialChoices(rows);
    for (const k of ["base.pack", ...updates]) choices.updates.add(k);
    const r = P.resolve(rows, choices, listing, pageBase(R2));
    return { r, row: row(rows, "lfo.pack"), v: r.view.get("lfo.pack"), sent: P.wholePlan(r.plan).send.filter((s) => s.key === "lfo.pack") };
  };
  const kept = (c) => c.v.ticked && !c.v.locked && c.v.why === "" && c.v.action === P.ACTION.keep && c.sent.length === 0 && P.updateOffered(c.row);
  const moved = (c) => c.v.ticked && c.v.locked && c.v.why === "comes with the new base" && c.v.action === P.ACTION.update &&
    c.sent.length === 1 && c.sent[0].sha256 === R2.lfo.sha256 && c.sent[0].version === 9;
  const newer = run(lfoFile("cc".repeat(32), { version: 10 }));
  check("issue 274: lfo v10 by its header against the list's v9: a different file, newer", newer.row.state === P.STATE.different && newer.row.unitVersion === 10 && newer.row.offerVersion === 9 &&
    P.stateWords(newer.row, newer.v) === "v10 on your OP-1 · the list has an older v9", P.stateWords(newer.row, newer.v));
  check("issue 274: a new base keeps it: ticked, not locked, kept, nothing sent for it", newer.r.baseComes && kept(newer), JSON.stringify(newer.v));
  check("issue 274: its button still goes back to the list's file", P.updateWords(newer.row).label === "go back to v9 ↓", P.updateWords(newer.row).label);
  check("issue 274: the other listed packs, older, still move with the base, base.pack last", ["8 tracks.pack", "fx train.pack", "sidechain.pack"].every((k) => newer.r.view.get(k).why === "comes with the new base" && newer.r.view.get(k).action === P.ACTION.update) &&
    newer.r.plan.send.length === 4 && newer.r.plan.send[3].name === "base.pack");
  const back = run(lfoFile("cc".repeat(32), { version: 10 }), ["lfo.pack"]);
  check("issue 274: its update asked: it goes back to the list's v9 with the base, free", back.v.action === P.ACTION.update && !back.v.locked && back.v.why === "" &&
    back.sent.length === 1 && back.sent[0].sha256 === R2.lfo.sha256 && back.sent[0].version === 9 && back.sent[0].from === 10 && back.r.plan.send[back.r.plan.send.length - 1].name === "base.pack");
  const unread = run(lfoFile("dd".repeat(32), null));
  check("rule 3: a different file with no header and an unknown SHA-256 stays the same way", unread.row.state === P.STATE.different && unread.row.unitVersion === null && kept(unread) &&
    P.updateWords(unread.row).label === "use the list's v9", JSON.stringify(unread.v));
  check("rule 3: an older file by its header (v8) still moves with the new base", run(lfoFile("ee".repeat(32), { version: 8 })).row.state === P.STATE.update && moved(run(lfoFile("ee".repeat(32), { version: 8 }))));
  check("rule 3: the list's version in another file (v9) still moves with the new base", moved(run(lfoFile("ff".repeat(32), { version: 9 }))));
  const elsewhere = run(lfoFile("cc".repeat(32), { version: 10, os: OTHER_OS }));
  check("rule 3: a file made for another OS version still moves with the new base", elsewhere.row.otherFirmware && moved(elsewhere), JSON.stringify(elsewhere.v));
  // the view's flag for rule 3's moves (the page's update button is held only by it): on a moved pack, never on a kept
  // one, even when rule 5 locks it, nor once its own update is pressed
  check("rule 3's flag: on the packs the base moves, absent on the kept lfo", ["8 tracks.pack", "fx train.pack", "sidechain.pack"].every((k) => newer.r.view.get(k).forced === true) && !("forced" in newer.v) && !("forced" in back.v));
  const ridden = run(lfoFile("cc".repeat(32), { version: 10 }), [], [rider]);
  const riddenBack = run(lfoFile("cc".repeat(32), { version: 10 }), ["lfo.pack"], [rider]);
  check("rule 3's flag: rider moved by the base; lfo kept, locked as rider's need, its flag absent", ridden.r.view.get("rider.pack").forced === true && ridden.r.view.get("rider.pack").action === P.ACTION.update &&
    ridden.v.locked && ridden.v.why === "rider needs it" && ridden.v.action === P.ACTION.keep && !("forced" in ridden.v), JSON.stringify(ridden.v));
  check("rule 3's flag: lfo's update pressed while rider needs it: an update, locked by rule 5 alone, its flag absent", riddenBack.v.action === P.ACTION.update && riddenBack.v.locked && riddenBack.v.why === "rider needs it" &&
    !("forced" in riddenBack.v) && riddenBack.sent.length === 1 && riddenBack.sent[0].version === 9, JSON.stringify(riddenBack.v));
}

// ---------- 4. rule 5: a pack another needs; rule 6: 32 at most, no name the loader would not take ----------

{
  const garden = { id: "garden", author: "someone", status: "listed", categories: ["sequencing"], description: "a sequencer", repository: "https://github.com/someone/garden", commit: LATER,
    path: "garden.pack", sha256: "cc".repeat(32), bytes: 50000, version: 2, firmware: OS, places: 0, needs: ["base", "sidechain"], folders: [], level: 5 };
  const orphan = Object.assign({}, garden, { id: "orphan", path: "orphan.pack", sha256: "dd".repeat(32), needs: ["base", "nowhere"] });
  const bad = Object.assign({}, garden, { id: "a/b", path: "ab.pack", sha256: "ee".repeat(32), needs: ["base"] });
  const data = listingOf(N1, FIRST, [garden, orphan, bad]);
  const files = n1Unit().filter((f) => f.name !== "sidechain.pack");
  const { listing, rows } = rowsFor(data, files, { baseVersion: 17, release: "0.3" }, pageBase(N1));
  check("rule 6: a name the loader would not take is never offered (left out of the listing as read)", !listing.offered.has("a/b") && listing.problems.some((p) => p.startsWith("a/b")));
  const choices = P.initialChoices(rows);
  choices.ticked.add("garden.pack");
  const r = P.resolve(rows, choices, listing, pageBase(N1));
  check("rule 5: ticking garden ticks sidechain, which it needs", r.view.get("sidechain.pack").ticked && r.view.get("sidechain.pack").locked && r.view.get("sidechain.pack").why === "garden needs it");
  check("rule 5: both are sent", r.plan.send.map((s) => s.name).sort().join(",") === "garden.pack,sidechain.pack");
  choices.ticked.delete("sidechain.pack");
  const r2 = P.resolve(rows, choices, listing, pageBase(N1));
  check("rule 5: sidechain stays while garden is ticked", r2.view.get("sidechain.pack").ticked && r2.plan.send.some((s) => s.name === "sidechain.pack"));
  check("a pack that needs one the listing does not offer cannot be ticked", r.view.get("orphan.pack").locked && !r.view.get("orphan.pack").ticked && /doesn't offer/.test(r.view.get("orphan.pack").why));
  check("its words in a tile: not on it", P.stateWords(row(rows, "garden.pack")) === "not on it" && P.stateColour(row(rows, "garden.pack")) === "grey");
  // 32 at most: a unit with 31 pack files, two more ticked
  const many = n1Unit();
  for (let i = 0; i < 23; i++) many.push({ name: "extra" + String(i).padStart(2, "0") + ".pack", size: 100, sha256: (i % 10).toString().repeat(64), isPack: true });
  const big = rowsFor(data, many.filter((f) => f.name !== "sidechain.pack"), { baseVersion: 17, release: "0.3" }, pageBase(N1));
  const c4 = P.initialChoices(big.rows);
  check("30 pack files: nothing wrong", P.resolve(big.rows, c4, big.listing, pageBase(N1)).problems.length === 0);
  c4.ticked.add("garden.pack");                                                            // and sidechain with it: 32
  check("32 pack files after the change: allowed", P.resolve(big.rows, c4, big.listing, pageBase(N1)).problems.length === 0);
  many.push({ name: "extra99.pack", size: 1, sha256: "f".repeat(64), isPack: true });
  const bigger = rowsFor(data, many.filter((f) => f.name !== "sidechain.pack"), { baseVersion: 17, release: "0.3" }, pageBase(N1));
  const c5 = P.initialChoices(bigger.rows);
  c5.ticked.add("garden.pack");
  const r5 = P.resolve(bigger.rows, c5, bigger.listing, pageBase(N1));
  check("33 pack files after the change: refused with words", r5.counts.packsAfter === 33 && r5.problems.length === 1 && /32 at most/.test(r5.problems[0]), JSON.stringify(r5.problems));
  c5.ticked.delete("extra00.pack");
  check("one unticked: 32 again", P.resolve(bigger.rows, c5, bigger.listing, pageBase(N1)).problems.length === 0);
  // the door's own most files (hello's tail, door build 7): 32 for a door that says 32 or nothing, 128 for the loader N2
  const said32 = rowsFor(data, many.filter((f) => f.name !== "sidechain.pack"), { baseVersion: 17, release: "0.3", packsMost: 32 }, pageBase(N1));
  const c32 = P.initialChoices(said32.rows); c32.ticked.add("garden.pack");
  const r32 = P.resolve(said32.rows, c32, said32.listing, pageBase(N1));
  check("rule 6 with a door that says 32: 33 refused, 32 named", said32.rows.packsMost === 32 && r32.problems.length === 1 && /loads 32 at most/.test(r32.problems[0]), JSON.stringify(r32.problems));
  const said128 = rowsFor(data, many.filter((f) => f.name !== "sidechain.pack"), { baseVersion: 17, release: "0.3", packsMost: 128 }, pageBase(N1));
  const c128 = P.initialChoices(said128.rows); c128.ticked.add("garden.pack");
  check("rule 6 with a door that says 128: 33 allowed", said128.rows.packsMost === 128 && P.resolve(said128.rows, c128, said128.listing, pageBase(N1)).problems.length === 0);
  const lots = n1Unit().filter((f) => f.name !== "sidechain.pack");
  while (lots.length < 127) lots.push({ name: "more" + String(lots.length).padStart(3, "0") + ".pack", size: 10, sha256: (lots.length % 10).toString().repeat(64), isPack: true });
  const full = rowsFor(data, lots, { baseVersion: 17, release: "0.3", packsMost: 128 }, pageBase(N1));
  const cf = P.initialChoices(full.rows);
  check("rule 6 with 128: 127 pack files, nothing wrong", P.resolve(full.rows, cf, full.listing, pageBase(N1)).problems.length === 0);
  cf.ticked.add("garden.pack");                                                            // and sidechain with it: 129
  const rf = P.resolve(full.rows, cf, full.listing, pageBase(N1));
  check("rule 6 with 128: 129 refused, 128 named", rf.counts.packsAfter === 129 && rf.problems.length === 1 && /leave 129 packs .* loads 128 at most/.test(rf.problems[0]), JSON.stringify(rf.problems));
  cf.ticked.delete("more010.pack");
  check("rule 6 with 128: one unticked, 128 allowed", P.resolve(full.rows, cf, full.listing, pageBase(N1)).problems.length === 0);
  check("MOST_PACKS is still 32, the default", P.MOST_PACKS === 32);
}

// ---------- 4b. the loader's room: the line for a unit on N1 when the page offers N2 ----------

{
  const v1 = { os: "1.7.3", reserve: { module_base: "0x8d2e4234", reserved_bytes: 2097152 } };
  const v2 = { os: "1.7.3", reserve: { module_base: "0x8d2e4234", reserved_bytes: 2097152, pack_room: { base: "0x85000000", bytes: 16777216, files: 128 } } };
  const n1Said = { loaderSaid: true, loaderGeneration: 1, packsMost: 32, packRoom: 2031616 };
  const n1Inferred = { loaderSaid: false, loaderGeneration: 1, packsMost: 32, packRoom: 2031616 };
  const n2 = { loaderSaid: true, loaderGeneration: 2, packsMost: 128, packRoom: 16777216 };
  const LINE = "This unit's loader has a room of 2 MB for 32 pack files. Install again for 16 MB and 128.";
  check("room: N1 said by the door, the page offers N2: the line", P.roomWords(n1Said, v2) === LINE, P.roomWords(n1Said, v2));
  check("room: an older door (N1's numbers taken, the loader not said), the page offers N2: no line, the unit may be on N2", P.roomWords(n1Inferred, v2) === null);
  check("room: a hello with no loader fields at all: no line", P.roomWords({ protocol: 3 }, v2) === null);
  check("room: the page offers N1 (no pack_room): no line", P.roomWords(n1Said, v1) === null && P.roomWords(n1Inferred, v1) === null);
  check("room: the unit on N2 already: no line", P.roomWords(n2, v2) === null);
  check("room: no manifest or no hello: no line", P.roomWords(n1Said, null) === null && P.roomWords(null, v2) === null);
  const v2b = { reserve: { pack_room: { base: "0x85000000", bytes: 33554432, files: 200 } } };
  check("room: the numbers come from the door and the manifest", P.roomWords({ loaderSaid: true, loaderGeneration: 1, packsMost: 40, packRoom: 3 * 1048576 }, v2b) === "This unit's loader has a room of 3 MB for 40 pack files. Install again for 32 MB and 200.");
  // the moment "loader": the page leads with the new loader exactly when roomWords has a line
  check("loader: N1 said by the door, the page offers N2: offered", P.loaderOffered(n1Said, v2) === true);
  check("loader: the unit on N2 already (generation 2): not offered", P.loaderOffered(n2, v2) === false);
  check("loader: a door that says neither its loader nor its base: not offered", P.loaderOffered(n1Inferred, v2) === false && P.loaderOffered({ protocol: 3 }, v2) === false);
  check("loader: a base older than 40 (it cannot say its loader): offered", P.loaderOffered({ loaderSaid: false, baseVersion: 39 }, v2) === true && P.loaderOffered({ baseVersion: 25 }, v2) === true);
  check("loader: base 40 that says nothing of its loader: not offered", P.loaderOffered({ loaderSaid: false, baseVersion: 40 }, v2) === false);
  check("loader: a base older than 40 while the page offers v1 (no pack_room): not offered", P.loaderOffered({ baseVersion: 39 }, v1) === false);
  check("loader: the page offers N1 (no pack_room): not offered", P.loaderOffered(n1Said, v1) === false && P.loaderOffered(n1Said, null) === false && P.loaderOffered(null, v2) === false);
  const PANEL = "Install again to get it: room for 128 pack files and 16 MB, and the new base with it. Your pack files stay where they are.";
  check("loader: the panel's line", P.loaderLine(n1Said, v2) === PANEL, P.loaderLine(n1Said, v2));
  check("loader: the panel's line from the door's and the manifest's numbers", P.loaderLine({ loaderSaid: true, loaderGeneration: 1, packsMost: 40, packRoom: 3 * 1048576 }, v2b) === "Install again to get it: room for 200 pack files and 32 MB, and the new base with it. Your pack files stay where they are.");
  check("loader: no panel line when not offered", P.loaderLine(n2, v2) === null && P.loaderLine(n1Inferred, v2) === null && P.loaderLine(n1Said, v1) === null);
  check("loader: the panel's line for a base older than 40", P.loaderLine({ baseVersion: 39 }, v2) === PANEL, P.loaderLine({ baseVersion: 39 }, v2));
}

// ---------- 5. the plan's order, and the unit's files read from the door ----------

{
  const list = { entries: [{ name: "base.pack", size: 5, isPack: true }, { name: "x.pack", size: 3, isPack: true }, { name: "a very long name of more than thirty-nine", size: 1, isPack: false, nameCut: true }] };
  const files = P.unitFiles(list, [{ name: "base.pack", sha256: "AB".repeat(32) }, { name: "x.pack", error: "unreadable" }]);
  check("the door's files: SHA-256 in small letters, a cut name not a pack's", files[0].sha256 === "ab".repeat(32) && files[1].sha256 === null && files[1].hashError && !files[2].isPack);
  const data = listingOf(N1, FIRST);
  const { listing, rows } = rowsFor(data, n1Unit().filter((f) => f.name !== "lfo.pack"), { baseVersion: 17, release: "0.3" }, pageBase(R2));
  const choices = P.initialChoices(rows);
  choices.ticked.add("lfo.pack");
  choices.ticked.delete("wink.pack");
  choices.ticked.delete("yoyo.pack");
  choices.updates.add("base.pack");
  const r = P.resolve(rows, choices, listing, pageBase(R2));
  check("the plan: the removals, and the files with base.pack last", r.plan.remove.join(",") === "wink.pack,yoyo.pack" && r.plan.send.map((s) => s.name).join(",") === "lfo.pack,base.pack", JSON.stringify(r.plan.send.map((s) => s.name)));
  check("about how long it takes, in words the bar can use", P.secondsFor(r.counts.bytes) >= 3 && P.secondsFor(4000000) > P.secondsFor(400000));
}

// ---------- 6. rule 8: pack files picked on the computer ----------

{
  // as checkPickedFile answers, with the bytes the page read as `data`
  const pick = (name, more = {}) => Object.assign({ name, file: name + ".pack", version: 3, needs: [], level: null, size: 5000, sha256: (name.length % 10).toString().repeat(64), data: new Uint8Array(5000), from: name + "-build.pack" }, more);
  const orphan = { id: "orphan", author: "someone", status: "listed", categories: ["sequencing"], description: "needs what the list lacks", repository: "https://github.com/someone/orphan", commit: LATER,
    path: "orphan.pack", sha256: "dd".repeat(32), bytes: 50000, version: 2, firmware: OS, places: 0, needs: ["base", "nowhere"], folders: [] };
  const data = listingOf(N1, FIRST, [orphan]);
  const files = n1Unit().filter((f) => f.name !== "sidechain.pack").concat([
    { name: "dub.pack", size: 9000, sha256: "aa".repeat(32), isPack: true },
    Object.assign({ name: "Cool v2.pack", size: 700, sha256: "ab".repeat(32), isPack: true }, { headerVersion: 2, headerName: "cool", headerOsId: 0x1AEB34D1 })]);
  const { listing, rows } = rowsFor(data, files, { baseVersion: 17, release: "0.3" }, pageBase(R2));
  const choices = P.initialChoices(rows);
  const zap = pick("zap");
  const r = P.resolve(rows, choices, listing, pageBase(R2), [zap]);
  const zapSend = r.plan.send.find((s) => s.kind === P.ACTION.picked);
  check("a picked file the unit and the list don't know: sent under its pack's name, with its own bytes and SHA-256", r.plan.send.length === 1 && zapSend.name === "zap.pack" && zapSend.id === "zap" &&
    zapSend.version === 3 && zapSend.sha256 === zap.sha256 && zapSend.bytes === 5000 && zapSend.data === zap.data && zapSend.replaces === null && r.plan.remove.length === 0, JSON.stringify(zapSend));
  check("it counts as new, and the bar says it is yours", r.counts.added === 1 && r.counts.updated === 0 && JSON.stringify(P.changeLines(rows, r)) === JSON.stringify([{ sign: "+", text: "zap (your file)" }]), JSON.stringify(P.changeLines(rows, r)));
  check("its place: new, not the same as a file on the unit", JSON.stringify(r.placed.get(zap)) === JSON.stringify({ replaces: null, same: false }));
  check("no picked file: the plan as before", P.resolve(rows, choices, listing, pageBase(R2)).plan.send.length === 0 && P.resolve(rows, choices, listing, pageBase(R2), []).placed.size === 0);
  // in place of a file on the unit: by its name, or by the pack's name in a file's own header
  const dub = pick("dub"), cool = pick("cool");
  choices.ticked.delete("dub.pack");                                                        // unticked before: the picked file wins
  const r2 = P.resolve(rows, choices, listing, pageBase(R2), [dub, cool]);
  check("a picked file of the name of a file on the unit not in the list takes its place, never with a removal", r2.plan.send.some((s) => s.name === "dub.pack" && s.replaces === "dub.pack" && s.kind === P.ACTION.picked) &&
    !r2.plan.remove.includes("dub.pack") && r2.view.get("dub.pack").action === P.ACTION.picked && r2.view.get("dub.pack").locked, JSON.stringify(r2.plan));
  check("a picked file whose pack another file's header names takes that file's place, under the unit's name", r2.plan.send.some((s) => s.name === "Cool v2.pack" && s.id === "cool" && s.replaces === "Cool v2.pack" && s.from === 2) &&
    !r2.plan.send.some((s) => s.name === "cool.pack"), JSON.stringify(r2.plan.send.map((s) => s.name)));
  check("each counts as updated, the bar's sign an arrow", r2.counts.updated === 2 && r2.counts.added === 0 && P.changeLines(rows, r2).every((l) => l.sign === "↑" && l.text.endsWith(" (your file)")), JSON.stringify(P.changeLines(rows, r2)));
  check("its tile's words and dot, where a row shows it", P.stateWords(row(rows, "dub.pack"), r2.view.get("dub.pack")) === "your file goes in its place" && P.stateColour(row(rows, "dub.pack"), r2.view.get("dub.pack")) === "ochre");
  choices.ticked.add("dub.pack");
  // the very same file as the unit's: nothing sent
  const again = pick("dub", { sha256: "aa".repeat(32) });
  const r3 = P.resolve(rows, choices, listing, pageBase(R2), [again]);
  check("the same file as the unit's: nothing sent, said as the same", r3.plan.send.length === 0 && r3.placed.get(again).same && r3.placed.get(again).replaces === "dub.pack" && r3.view.get("dub.pack").action === P.ACTION.keep);
  check("a row a picked file takes is marked so, the same file or not, and no other row is", r2.view.get("dub.pack").picked && r3.view.get("dub.pack").picked && !r2.view.get("wink.pack").picked && !r2.view.get("lfo.pack").picked);
  // in place of a listed pack: on the unit, even when a new base comes; not on the unit
  const lfo = pick("lfo"), side = pick("sidechain");
  choices.updates.add("base.pack");
  const r4 = P.resolve(rows, choices, listing, pageBase(R2), [lfo, side]);
  check("a picked file of a listed pack's name on the unit takes its place, even when a new base brings the list's files", r4.plan.send.filter((s) => s.key === "lfo.pack").length === 1 &&
    r4.plan.send.find((s) => s.key === "lfo.pack").kind === P.ACTION.picked && r4.view.get("lfo.pack").action === P.ACTION.picked, JSON.stringify(r4.plan.send.map((s) => [s.name, s.kind])));
  check("a picked file of a listed pack's name not on the unit goes on instead of the list's file", r4.plan.send.filter((s) => s.key === "sidechain.pack").length === 1 && r4.plan.send.find((s) => s.key === "sidechain.pack").kind === P.ACTION.picked &&
    r4.placed.get(side).replaces === null);
  check("the other listed packs stay held to the new base, and base.pack is still last", ["8 tracks.pack", "fx train.pack"].every((k) => r4.view.get(k).locked && r4.view.get(k).why === "already the one that goes with the new base") &&
    r4.plan.send.map((s) => s.name).join(",") === "lfo.pack,sidechain.pack,base.pack", JSON.stringify(r4.plan.send.map((s) => s.name)));
  check("a listed row a picked file takes: its words", P.stateWords(row(rows, "lfo.pack"), r4.view.get("lfo.pack")) === "your file goes in its place" && /takes its place/.test(r4.view.get("lfo.pack").why));
  choices.updates.delete("base.pack");
  // what a picked file needs: the list's comes with it; a pack nothing brings is a problem
  const needy = pick("needy", { needs: ["sidechain", "base"] });
  const r5 = P.resolve(rows, choices, listing, pageBase(R2), [needy]);
  check("rule 5 for a picked file: the listed pack it needs is ticked with it and locked", r5.plan.send.some((s) => s.name === "sidechain.pack" && s.kind === "add") && r5.view.get("sidechain.pack").locked && r5.view.get("sidechain.pack").why === "needy needs it" && r5.problems.length === 0, JSON.stringify(r5.problems));
  check("a picked file needing another picked file: no problem", P.resolve(rows, choices, listing, pageBase(R2), [pick("needy", { needs: ["zap"] }), zap]).problems.length === 0);
  check("a picked file needing a file on the unit that stays: no problem", P.resolve(rows, choices, listing, pageBase(R2), [pick("needy", { needs: ["dub"] })]).problems.length === 0);
  choices.ticked.delete("dub.pack");
  const r6 = P.resolve(rows, choices, listing, pageBase(R2), [pick("needy", { needs: ["dub", "nowhere"] })]);
  check("a picked file needing a pack nothing brings, or one coming off: refused with words", r6.problems.length === 2 && r6.problems.every((p) => /^needy needs the pack (dub|nowhere), which isn't on your OP-1/.test(p)), JSON.stringify(r6.problems));
  choices.ticked.add("dub.pack");
  // never the base; 32 at most with the picked files counted
  const r7 = P.resolve(rows, choices, listing, pageBase(R2), [pick("base")]);
  check("a picked base.pack is never sent", r7.plan.send.length === 0 && r7.problems.length === 1 && /only comes with this page/.test(r7.problems[0]));
  const many = Array.from({ length: 22 }, (_, i) => pick("mine" + String(i).padStart(2, "0")));
  check("31 pack files after the change with the picked ones: allowed", P.resolve(rows, choices, listing, pageBase(R2), many).counts.packsAfter === 31 && P.resolve(rows, choices, listing, pageBase(R2), many).problems.length === 0);
  const r8 = P.resolve(rows, choices, listing, pageBase(R2), many.concat([pick("mine22"), pick("mine23")]));
  check("33 with the picked ones: refused with words", r8.counts.packsAfter === 33 && r8.problems.some((p) => /32 at most/.test(p)), JSON.stringify(r8.problems));
  // the review of 2026-11-24: the order of the matches, and needs that nothing brings
  const sideTest = Object.assign({ name: "side test.pack", size: 900, sha256: "cd".repeat(32), isPack: true }, { headerVersion: 9, headerName: "sidechain", headerOsId: 0x1AEB34D1 });
  const alt = rowsFor(data, files.concat([sideTest]), { baseVersion: 17, release: "0.3" }, pageBase(R2));
  const altChoices = P.initialChoices(alt.rows);
  altChoices.ticked.add("sidechain.pack");                                                    // the listed pack ticked too
  const side2 = pick("sidechain");
  const r9 = P.resolve(alt.rows, altChoices, alt.listing, pageBase(R2), [side2]);
  check("a file on the unit whose header names the picked pack is matched before a listed pack of that name not on the unit", r9.placed.get(side2).replaces === "side test.pack" &&
    r9.plan.send.map((s) => s.name).join(",") === "side test.pack", JSON.stringify(r9.plan.send.map((s) => s.name)));
  check("that listed pack is then never added beside it, even ticked", r9.view.get("sidechain.pack").action === P.ACTION.none && r9.view.get("sidechain.pack").locked && !r9.view.get("sidechain.pack").picked);
  const r10 = P.resolve(alt.rows, altChoices, alt.listing, pageBase(R2), [pick("sidechain", { sha256: "cd".repeat(32) })]);
  check("and when the picked file is that very file: nothing sent at all", r10.plan.send.length === 0 && r10.problems.length === 0, JSON.stringify(r10.plan.send.map((s) => s.name)));
  check("a header's pack name is matched whatever its capitals", P.resolve(rows, choices, listing, pageBase(R2), [pick("Cool")]).plan.send.map((s) => s.name).join(",") === "Cool v2.pack");
  const r11 = P.resolve(rows, choices, listing, pageBase(R2), [pick("needy", { needs: ["orphan"] })]);
  check("a picked file needing a listed pack that can't go on: refused with words", r11.problems.length === 1 && /^needy needs the pack orphan/.test(r11.problems[0]) && r11.view.get("orphan.pack").action === P.ACTION.none, JSON.stringify(r11.problems));
  const r12 = P.resolve(rows, choices, listing, pageBase(R2), [pick("needy", { needs: ["cool"] }), pick("cool v2")]);
  check("a needed pack whose file another picked file replaces doesn't count as there", r12.problems.length === 1 && /^needy needs the pack cool,/.test(r12.problems[0]), JSON.stringify(r12.problems));
  check("a needed pack whose file stays counts by its header's name", P.resolve(rows, choices, listing, pageBase(R2), [pick("needy", { needs: ["cool"] })]).problems.length === 0);
}

// ---------- 7. rules 9 to 12: a listed pack's files for its own folders ----------

{
  const MSB = "ab".repeat(32);
  const feltEntry = (more = {}) => Object.assign({ id: "felt", author: "someone", status: "listed", categories: ["synths"], description: "a felt piano", repository: "https://github.com/someone/felt", commit: LATER,
    path: "felt.pack", sha256: "ef".repeat(32), bytes: 30000, version: 3, firmware: OS, places: 0, needs: ["base"], folders: [{ name: "felt", place: "felt" }],
    files: [{ path: "felt.msb", sha256: MSB, bytes: 721356, to: "felt/felt.msb" }] }, more);
  const feltFile = { name: "felt.pack", size: 30000, sha256: "ef".repeat(32), isPack: true };
  const place9 = { baseVersion: 17, release: "0.3", canPlace: true, protocol: 3, maxRemovals: 32, build: 9 };   // a door of build 9: it places files and gives headers
  const rowsWith = (files, hello, placed, base = pageBase(N1), extra = [feltEntry()]) => {
    const data = listingOf(N1, FIRST, extra);
    const listing = readListing(data, OS);
    return { listing, rows: P.readRows({ listing, base, unit: { hello, files, placed }, known: knownVersions(data, OS) }) };
  };
  // which paths the page reads when it connects
  const { listing: L0 } = rowsWith(n1Unit().concat([feltFile]), place9, []);
  check("the page reads the files of the listed packs on the unit, and no other", JSON.stringify(P.pathsToRead(L0, n1Unit().concat([feltFile]))) === JSON.stringify(["felt/felt.msb"]) && P.pathsToRead(L0, n1Unit()).length === 0);
  // rule 10: missing, the same, different
  const missing = rowsWith(n1Unit().concat([feltFile]), place9, [{ path: "felt/felt.msb", missing: true }]);
  const rm = P.resolve(missing.rows, P.initialChoices(missing.rows), missing.listing, pageBase(N1));
  const fr = row(missing.rows, "felt.pack");
  check("rule 10: a file missing on the unit: the row knows it", fr.state === P.STATE.on && fr.files.length === 1 && fr.files[0].state === "missing");
  check("rule 10: the plan sends it as a repair, with no tick and no pack file", rm.plan.send.length === 0 && rm.plan.remove.length === 0 && rm.plan.place.length === 1 && rm.plan.place[0].to === "felt/felt.msb" && rm.plan.place[0].repair && !rm.plan.place[0].replaces && rm.plan.place[0].sha256 === MSB && P.planWaits(rm) && rm.problems.length === 0);
  check("rule 10: the row says it in plain words", P.filesWords(fr, rm) === "felt.msb isn't on your OP-1: your next send puts it there", P.filesWords(fr, rm));
  check("the plan's words name the file and its folder", JSON.stringify(P.changeLines(missing.rows, rm)) === JSON.stringify([{ sign: "+", text: "felt.msb in the felt folder" }]), JSON.stringify(P.changeLines(missing.rows, rm)));
  check("the sizes and the time count the file", rm.counts.files === 1 && rm.counts.bytes === 721356 && P.secondsFor(rm.counts.bytes, rm.counts.files) > P.secondsFor(rm.counts.bytes) && P.secondsFor(0, 0) === 3);
  const sameOne = rowsWith(n1Unit().concat([feltFile]), place9, [{ path: "felt/felt.msb", size: 721356, sha256: MSB.toUpperCase() }]);
  const rs = P.resolve(sameOne.rows, P.initialChoices(sameOne.rows), sameOne.listing, pageBase(N1));
  check("the same file there (size and SHA-256): nothing to send, nothing said", row(sameOne.rows, "felt.pack").files[0].state === "on" && rs.plan.place.length === 0 && !P.planWaits(rs) && P.filesWords(row(sameOne.rows, "felt.pack"), rs) === "");
  const sizeOff = rowsWith(n1Unit().concat([feltFile]), place9, [{ path: "felt/felt.msb", size: 721355, sha256: MSB }]);
  check("the same SHA-256 with another size: different", row(sizeOff.rows, "felt.pack").files[0].state === "different");
  const other = rowsWith(n1Unit().concat([feltFile]), place9, [{ path: "felt/felt.msb", size: 721356, sha256: "cd".repeat(32) }]);
  const ro = P.resolve(other.rows, P.initialChoices(other.rows), other.listing, pageBase(N1));
  check("a different file there: sent again, replacing it, its sign an arrow", ro.plan.place.length === 1 && ro.plan.place[0].replaces && P.changeLines(other.rows, ro)[0].sign === "↑" &&
    P.filesWords(row(other.rows, "felt.pack"), ro) === "felt.msb on your OP-1 isn't the list's: your next send puts it there", P.filesWords(row(other.rows, "felt.pack"), ro));
  // the page reads a bank's size alone when it reads the unit (sizePlaced: sha256 null), its SHA-256 only before it sends
  const bySize = rowsWith(n1Unit().concat([feltFile]), place9, [{ path: "felt/felt.msb", size: 721356, sha256: null }]);
  const rz = P.resolve(bySize.rows, P.initialChoices(bySize.rows), bySize.listing, pageBase(N1));
  check("size alone, the list's size: on, nothing sent while the pack stays, nothing said", row(bySize.rows, "felt.pack").files[0].state === "on" && row(bySize.rows, "felt.pack").files[0].checked === false && rz.plan.place.length === 0 && !P.planWaits(rz) && P.filesWords(row(bySize.rows, "felt.pack"), rz) === "");
  const bySizeOff = rowsWith(n1Unit().concat([feltFile]), place9, [{ path: "felt/felt.msb", size: 700000, sha256: null }]);
  const rzo = P.resolve(bySizeOff.rows, P.initialChoices(bySizeOff.rows), bySizeOff.listing, pageBase(N1));
  check("size alone, another size: different, sent again as a repair replacing it", row(bySizeOff.rows, "felt.pack").files[0].state === "different" && rzo.plan.place.length === 1 && rzo.plan.place[0].replaces && rzo.plan.place[0].repair);
  const feltOlder = { name: "felt.pack", size: 29000, sha256: "aa".repeat(32), isPack: true };
  const upd = rowsWith(n1Unit().concat([feltOlder]), place9, [{ path: "felt/felt.msb", size: 721356, sha256: null }]);
  const cu = P.initialChoices(upd.rows); cu.updates.add("felt.pack"); cu.ticked.add("felt.pack");
  const ru = P.resolve(upd.rows, cu, upd.listing, pageBase(N1));
  check("a pack sent whose bank was found by its size alone: the bank goes on the list, for the change to read its SHA-256 first", ru.plan.send.some((s) => s.name === "felt.pack") && ru.plan.place.length === 1 && ru.plan.place[0].to === "felt/felt.msb" && !ru.plan.place[0].repair, JSON.stringify(ru.plan));
  const updChecked = rowsWith(n1Unit().concat([feltOlder]), place9, [{ path: "felt/felt.msb", size: 721356, sha256: MSB }]);
  const cc = P.initialChoices(updChecked.rows); cc.updates.add("felt.pack"); cc.ticked.add("felt.pack");
  check("a pack sent whose bank's SHA-256 was read and is the list's: the bank stays off the list", P.resolve(updChecked.rows, cc, updChecked.listing, pageBase(N1)).plan.place.length === 0);
  // rule 9: a pack added brings its files; base.pack still last
  const fresh = rowsWith(n1Unit(), place9, []);
  const cf = P.initialChoices(fresh.rows); cf.ticked.add("felt.pack");
  const ra = P.resolve(fresh.rows, cf, fresh.listing, pageBase(N1));
  check("rule 9: ticking felt sends its file and the pack, not as a repair", ra.plan.send.map((s) => s.name).join() === "felt.pack" && ra.plan.place.length === 1 && !ra.plan.place[0].repair && ra.counts.bytes === 30000 + 721356 && ra.counts.files === 1);
  check("rule 9: the bar names the pack and the file", JSON.stringify(P.changeLines(fresh.rows, ra)) === JSON.stringify([{ sign: "+", text: "felt" }, { sign: "+", text: "felt.msb in the felt folder" }]), JSON.stringify(P.changeLines(fresh.rows, ra)));
  // rule 12: taking a pack off keeps its files
  const off = P.initialChoices(sameOne.rows); off.ticked.delete("felt.pack");
  const rr = P.resolve(sameOne.rows, off, sameOne.listing, pageBase(N1));
  check("rule 12: felt taken off, its file stays: no removal of it, no file sent, said", rr.plan.remove.join() === "felt.pack" && rr.plan.place.length === 0 && rr.plan.later.length === 0 && P.filesWords(row(sameOne.rows, "felt.pack"), rr) === "felt.msb stays on your OP-1, in its folder");
  const offMissing = P.initialChoices(missing.rows); offMissing.ticked.delete("felt.pack");
  check("rule 12: a pack coming off with its file missing: nothing sent for it", P.resolve(missing.rows, offMissing, missing.listing, pageBase(N1)).plan.place.length === 0);
  // rule 8: a picked file in felt's place brings no files
  const pickedFelt = { name: "felt", file: "felt.pack", version: 4, needs: [], level: null, size: 31000, sha256: "12".repeat(32), data: new Uint8Array(1), from: "felt-mine.pack" };
  const rp = P.resolve(missing.rows, P.initialChoices(missing.rows), missing.listing, pageBase(N1), [pickedFelt]);
  check("rule 8: a picked file taking felt's place brings no files for a folder", rp.plan.place.length === 0 && rp.plan.send.some((s) => s.kind === P.ACTION.picked));
  // rule 10 with rule 3's test: a felt of its own (v4 by its header, the list's v3) keeps its folder's files as they are
  const twoFiles = feltEntry({ files: [{ path: "felt.msb", sha256: MSB, bytes: 721356, to: "felt/felt.msb" }, { path: "keys.msb", sha256: "bc".repeat(32), bytes: 5000, to: "felt/keys.msb" }] });
  const feltAt = (version) => ({ name: "felt.pack", size: 31000, sha256: "99".repeat(32), isPack: true, headerVersion: version, headerName: "felt", headerOsId: null });
  const feltPlaced = [{ path: "felt/felt.msb", size: 721356, sha256: "cd".repeat(32) }, { path: "felt/keys.msb", missing: true }];
  const ownCase = (felt, base = pageBase(N1), updates = [], hello = place9) => {
    const { listing, rows } = rowsWith(n1Unit().concat([felt]), hello, feltPlaced, base, [twoFiles]);
    const c = P.initialChoices(rows);
    for (const k of updates) c.updates.add(k);
    const r = P.resolve(rows, c, listing, base);
    const f = row(rows, "felt.pack");
    return { r, f, v: r.view.get("felt.pack"), placed: P.wholePlan(r.plan).place.filter((p) => p.id === "felt"), words: P.filesWords(f, r) };
  };
  const own = ownCase(feltAt(4));
  check("rule 10: a felt newer than the list's, one file different and one missing: no repair, nothing said", own.f.state === P.STATE.different && own.f.unitVersion === 4 &&
    own.f.files.map((x) => x.state).join() === "different,missing" && own.v.action === P.ACTION.keep && own.placed.length === 0 && own.words === "" && !P.planWaits(own.r), own.words);
  const ownBase = ownCase(feltAt(4), pageBase(R2), ["base.pack"]);
  check("rule 10: with a new base, still no repair, and the pack kept, free", ownBase.r.baseComes && ownBase.v.action === P.ACTION.keep && !ownBase.v.locked && ownBase.placed.length === 0 && ownBase.words === "" &&
    !ownBase.r.plan.send.some((s) => s.key === "felt.pack"), ownBase.words);
  const ownBack = ownCase(feltAt(4), pageBase(N1), ["felt.pack"]);
  check("rule 10: its update pressed: the pack goes back to the list's v3 with both files, not as repairs", ownBack.v.action === P.ACTION.update && ownBack.r.plan.send.some((s) => s.key === "felt.pack" && s.version === 3) &&
    ownBack.placed.map((p) => p.to).join() === "felt/felt.msb,felt/keys.msb" && ownBack.placed.every((p) => !p.repair) && ownBack.placed[0].replaces && !ownBack.placed[1].replaces);
  const unread = ownCase({ name: "felt.pack", size: 31000, sha256: "98".repeat(32), isPack: true });
  check("rule 10: a felt whose version the page can't read: no repair either", unread.f.unitVersion === null && unread.v.action === P.ACTION.keep && unread.placed.length === 0 && unread.words === "");
  const unreadOld = ownCase({ name: "felt.pack", size: 31000, sha256: "98".repeat(32), isPack: true }, pageBase(N1), [], { baseVersion: 17, release: "0.3", canPlace: true });
  check("rule 10: the same felt on a door said to give no header: repaired as before", unreadOld.v.action === P.ACTION.keep && unreadOld.placed.length === 2 && unreadOld.placed.every((p) => p.repair));
  const older = ownCase(feltAt(2));
  check("rule 10: the same felt at an older version (v2) still gets its repair", older.f.state === P.STATE.update && older.v.action === P.ACTION.keep && older.placed.length === 2 && older.placed.every((p) => p.repair) &&
    older.words === "keys.msb isn't on your OP-1, and felt.msb on your OP-1 isn't the list's: your next send puts them there", older.words);
  // rule 11: a door that can't place, the page's newer base comes when its door places files (PLACE_BASE or later)
  const oldDoor = { baseVersion: 17, release: "0.3", canPlace: false };
  const placing = Object.assign(pageBase(R2), { version: P.PLACE_BASE }), notPlacing = Object.assign(pageBase(R2), { version: P.PLACE_BASE - 1 });
  check("PLACE_BASE: the first base whose door places files is 52, and only it and later ones do", P.PLACE_BASE === 52 && P.basePlaces(placing) && !P.basePlaces(notPlacing) && !P.basePlaces(null));
  const od = rowsWith(n1Unit(), oldDoor, [], placing, [feltEntry()]);
  const co = P.initialChoices(od.rows); co.ticked.add("felt.pack");
  const rb = P.resolve(od.rows, co, od.listing, placing);
  check("rule 11: felt ticked on a door that can't place: the page's base comes in the same change, base.pack last", rb.baseComes && rb.baseFor.join() === "felt" && rb.plan.send[rb.plan.send.length - 1].name === "base.pack" && rb.problems.length === 0, JSON.stringify(rb.problems));
  check("rule 11: the base ticked and locked for it", rb.view.get("base.pack").locked && rb.view.get("base.pack").action === P.ACTION.update && rb.view.get("base.pack").why === "the files of felt need it");
  check("rule 11: rule 3 holds with it (the listed packs on the unit locked with the new base)", ["8 tracks.pack", "lfo.pack"].every((k) => rb.view.get(k).locked && rb.view.get(k).why === "already the one that goes with the new base"));
  check("rule 11: nothing placed now, felt's file named to go on right after the restart", rb.plan.place.length === 0 && JSON.stringify(rb.plan.later) === JSON.stringify([{ id: "felt", files: ["felt/felt.msb"] }]) && rb.counts.later === 1 &&
    P.changeLines(od.rows, rb).some((l) => l.text === "felt.msb in the felt folder, right after the restart") && P.filesWords(row(od.rows, "felt.pack"), rb) === "felt.msb goes on right after the restart, once the new base is on", P.filesWords(row(od.rows, "felt.pack"), rb));
  const nothing = P.resolve(od.rows, P.initialChoices(od.rows), od.listing, placing);
  check("rule 11: nothing ticked with files: the base doesn't come", !nothing.baseComes && !P.planWaits(nothing));
  const keptOld = rowsWith(n1Unit().concat([feltFile]), oldDoor, [], placing);
  const rk = P.resolve(keptOld.rows, P.initialChoices(keptOld.rows), keptOld.listing, placing);
  check("rule 11: felt on a door that can't read its files: no repair, no base forced", row(keptOld.rows, "felt.pack").files[0].state === "unknown" && !rk.baseComes && !P.planWaits(rk));
  // rule 11: the page's base newer than the unit's but its door can't place either (51, build 8): a problem, no base forced
  const stuckWords = "felt.msb can't go in its folder yet: neither the open-field on your OP-1 nor this page's can put it there";
  const n51 = rowsWith(n1Unit(), oldDoor, [], notPlacing, [feltEntry()]);
  const c51 = P.initialChoices(n51.rows); c51.ticked.add("felt.pack");
  const r51 = P.resolve(n51.rows, c51, n51.listing, notPlacing);
  check("rule 11: a page base of 51 on a door that can't place: offered as an update, yet not forced for felt's file", P.updateOffered(n51.rows.base) && !r51.baseComes && r51.baseFor.length === 0 &&
    r51.view.get("base.pack").action === P.ACTION.keep && r51.view.get("base.pack").why === "every pack runs on it", JSON.stringify(r51.view.get("base.pack")));
  check("rule 11: a page base of 51: felt's file a problem, named on its row, never said to follow", r51.problems.length === 1 && /^felt has files for its folder .* no newer open-field that can\. Untick felt\.$/.test(r51.problems[0]) &&
    r51.plan.later.length === 0 && r51.counts.later === 0 && JSON.stringify(r51.stuck) === JSON.stringify([{ id: "felt", files: ["felt/felt.msb"] }]) && P.filesWords(row(n51.rows, "felt.pack"), r51) === stuckWords &&
    !P.changeLines(n51.rows, r51).some((l) => /after the restart/.test(l.text)), JSON.stringify(r51.problems) + " " + P.filesWords(row(n51.rows, "felt.pack"), r51));
  c51.updates.add("base.pack");
  const r51u = P.resolve(n51.rows, c51, n51.listing, notPlacing);
  check("rule 11: a page base of 51 asked for by its own button: it comes, and felt's file is still a problem, not said to follow", r51u.baseComes && r51u.baseFor.length === 0 && r51u.problems.length === 1 && r51u.plan.later.length === 0 && P.filesWords(row(n51.rows, "felt.pack"), r51u) === stuckWords, JSON.stringify(r51u.problems));
  const sameBase = rowsWith(n1Unit(), oldDoor, [], pageBase(N1));
  const cs = P.initialChoices(sameBase.rows); cs.ticked.add("felt.pack");
  const rn = P.resolve(sameBase.rows, cs, sameBase.listing, pageBase(N1));
  check("rule 11: no newer base on the page: a problem, never felt without its file, nothing said to follow", !rn.baseComes && rn.problems.length === 1 && /^felt has files for its folder .* Untick felt\.$/.test(rn.problems[0]) &&
    rn.plan.later.length === 0 && P.filesWords(row(sameBase.rows, "felt.pack"), rn) === stuckWords, JSON.stringify(rn.problems));
  // entries whose files break the rules: left out and named
  const badOnes = [
    ["outside", { files: [{ path: "a.msb", sha256: MSB, bytes: 10, to: "other/a.msb" }] }],
    ["badto", { files: [{ path: "a.msb", sha256: MSB, bytes: 10, to: "felt/.a" }] }],
    ["oneto", { files: [{ path: "a.msb", sha256: MSB, bytes: 10, to: "felt" }] }],
    ["twice", { files: [{ path: "a.msb", sha256: MSB, bytes: 10, to: "felt/a.msb" }, { path: "b.msb", sha256: MSB, bytes: 10, to: "FELT/A.msb" }] }],
    ["infolder", { files: [{ path: "a.msb", sha256: MSB, bytes: 10, to: "felt/kit" }, { path: "b.wav", sha256: MSB, bytes: 10, to: "felt/kit/a.wav" }] }],
    ["outfolder", { files: [{ path: "b.wav", sha256: MSB, bytes: 10, to: "felt/Kit/a.wav" }, { path: "a.msb", sha256: MSB, bytes: 10, to: "felt/kit" }] }],
    ["hashpath", { files: [{ path: "samples/felt#1.msb", sha256: MSB, bytes: 10, to: "felt/a.msb" }] }],
    ["nine", { files: Array.from({ length: 9 }, (_, i) => ({ path: i + ".msb", sha256: MSB, bytes: 10, to: "felt/" + i + ".msb" })) }],
    ["nohash", { files: [{ path: "a.msb", bytes: 10, to: "felt/a.msb" }] }],
    ["toobig", { files: [{ path: "a.msb", sha256: MSB, bytes: 33554433, to: "felt/a.msb" }] }],
    ["empty", { files: [{ path: "a.msb", sha256: MSB, bytes: 0, to: "felt/a.msb" }] }],
    ["uppath", { files: [{ path: "../a.msb", sha256: MSB, bytes: 10, to: "felt/a.msb" }] }],
    ["extra", { files: [{ path: "a.msb", sha256: MSB, bytes: 10, to: "felt/a.msb", note: "x" }] }],
    ["notalist", { files: { path: "a.msb" } }],
  ].map(([id, more]) => feltEntry(Object.assign({ id, path: id + ".pack", sha256: (id.length % 10).toString().repeat(64) }, more)));
  const followedBad = feltEntry({ id: "fol", path: "fol.pack", follow: "main", commit: undefined, sha256: undefined, bytes: undefined, places: undefined });
  delete followedBad.commit; delete followedBad.sha256; delete followedBad.bytes; delete followedBad.places;
  const goodOnes = [feltEntry({ id: "deep", path: "deep.pack", sha256: "7".repeat(64), files: [{ path: "kits/one.wav", sha256: MSB, bytes: 33554432, to: "felt/kits/one.wav" }] }), feltEntry({ id: "none", path: "none.pack", sha256: "8".repeat(64), files: [] }),
    feltEntry({ id: "near", path: "near.pack", sha256: "9".repeat(64), files: [{ path: "a.msb", sha256: MSB, bytes: 10, to: "felt/kit" }, { path: "b.wav", sha256: MSB, bytes: 10, to: "felt/kit2/a.wav" }] })];
  const LB = readListing(listingOf(N1, FIRST, [...badOnes, ...goodOnes]), OS);
  check("entries whose files break the rules: each left out and named", badOnes.every((e) => !LB.offered.has(e.id) && LB.problems.some((p) => p.startsWith(e.id + ": "))), JSON.stringify(LB.problems));
  check("a file's place that is another's folder, either order, any capitals: named in words", ["infolder", "outfolder"].every((id) => LB.problems.some((p) => p.startsWith(id + ": ") && p.includes("and another inside it, to"))) &&
    LB.problems.some((p) => p.includes('a file goes to "felt/kit" and another inside it, to "felt/Kit/a.wav"')), JSON.stringify(LB.problems.filter((p) => /folder: /.test(p))));
  check("entries whose files keep them: offered (a folder inside, 32 MiB, none at all, a name that only begins the same)", LB.offered.has("deep") && LB.offered.has("none") && LB.offered.has("near"));
  const LF = readListing(listingOf(N1, FIRST, [Object.assign({}, followedBad, { files: [{ path: "a.msb", to: "felt/a.msb", sha256: MSB }] })]), OS);
  check("a followed entry's files name a path and a place only", !LF.offered.has("fol") && LF.problems.some((p) => p.startsWith("fol")), JSON.stringify(LF.problems));
}

// ---------- a retired pack still on the unit is said (made-up entries and fingerprints) ----------

{
  const GONE = "f1".repeat(32), OLD = "f2".repeat(32);
  const gone = { id: "gone", author: "someone", status: "retired", categories: ["tools"], description: "made up", path: "gone.pack", sha256: GONE, bytes: 3000, version: 1, firmware: OS, places: 0, needs: [], folders: [], note: "Retired. Use lfo." };
  const moved = { id: "moved", author: "someone", status: "retired", categories: ["tools"], description: "made up: follows a branch", follow: "main", version: 1 };
  const old = { ...gone, id: "old name", path: "old name.pack", sha256: OLD, note: undefined };
  const renamed = { id: "new name", formerly: "old name", author: "someone", status: "listed", categories: ["tools"], description: "made up", repository: "https://github.com/someone/renamed", commit: LATER,
    path: "new name.pack", sha256: "f3".repeat(32), bytes: 3100, version: 2, firmware: OS, places: 0, needs: [], folders: [] };
  const data = listingOf(R2, LATER, [gone, moved, old, renamed]);
  const made = (name, sha, more = {}) => Object.assign({ name, size: 3000, sha256: sha, isPack: true, sizeUnknown: false, nameCut: false }, more);
  const said = (...files) => {
    const { listing, rows } = rowsFor(data, [unitFile("base.pack", R2, "base"), ...files], { baseVersion: R2.base.version, release: R2.base.release }, pageBase(R2));
    return P.retiredOnUnit(listing, rows).map((r) => r.id + "|" + r.note).join();
  };
  check("no retired pack's file on the unit: nothing said", said(made("mine.pack", "f4".repeat(32)), unitFile("wink.pack", N1, "wink")) === "");
  check("a retired pack's file, by its fingerprint under any name: said with its note", said(made("kept.pack", GONE)) === "gone|Retired. Use lfo.");
  check("a retired entry with no fingerprint, by its header's name or its file's: said", said(made("x.pack", "f5".repeat(32), { headerVersion: 3, headerName: "moved" })) === "moved|" && said(made("Moved.pack", "f6".repeat(32))) === "moved|");
  check("another pack's header in a file of a retired name: nothing said", said(made("moved.pack", "f7".repeat(32), { headerVersion: 1, headerName: "mine" })) === "");
  check("the old name of a renamed pack keeps its own words, and a name the loader leaves out is not running: nothing said",
    said(made("old name.pack", OLD), made("gone.pack", null, { isPack: false })) === "");
}

// ---------- 8. rule 13: a pack with a new name (made-up entries and fingerprints) ----------

{
  const OLD = "e1".repeat(32), NEW = "e2".repeat(32), GONE = "e3".repeat(32);
  const old = { id: "old name", author: "someone", status: "retired", categories: ["tools"], description: "made up: the old name", path: "old name.pack", sha256: OLD, bytes: 3000, version: 1, firmware: OS, places: 0, needs: [], folders: [] };
  const renamed = { id: "new name", formerly: "old name", author: "someone", status: "listed", categories: ["tools"], description: "made up: the new name", repository: "https://github.com/someone/renamed", commit: LATER,
    path: "new name.pack", sha256: NEW, bytes: 3100, version: 2, firmware: OS, places: 0, needs: [], folders: [] };
  const gone = { ...old, id: "gone", path: "gone.pack", sha256: GONE, description: "made up: retired, no new name" };
  const data = listingOf(R2, LATER, [old, renamed, gone]);
  const hello = { baseVersion: R2.base.version, release: R2.base.release };
  const made = (name, sha, more = {}) => Object.assign({ name, size: 3000, sha256: sha, isPack: true, sizeUnknown: false, nameCut: false }, more);
  const files = [unitFile("base.pack", R2, "base"), made("old name.pack", OLD), made("gone.pack", GONE), unitFile("wink.pack", N1, "wink"), made("mine.pack", "e4".repeat(32))];
  const { listing, rows } = rowsFor(data, files, hello, pageBase(R2));
  const oldRow = row(rows, "old name.pack");
  check("the old name's file is shown as the old name of the new pack", oldRow.kind === "other" && oldRow.formerOf === "new name" && oldRow.formerId === "old name" &&
    P.otherWords(oldRow) === "old name, the old name of new name", P.otherWords(oldRow));
  check("a retired pack's file is no example: no longer in the listing; an example, a file it does not know and a left-out name keep their words",
    P.otherWords(row(rows, "gone.pack")) === "gone, no longer in the listing" && P.otherWords(row(rows, "wink.pack")) === "wink, an example for pack authors" &&
    P.otherWords(row(rows, "mine.pack")) === "not in the listing" && P.otherWords({ state: P.STATE.leftOut }) === "left out at the start",
    [P.otherWords(row(rows, "gone.pack")), P.otherWords(row(rows, "wink.pack")), P.otherWords(row(rows, "mine.pack"))].join(" | "));
  const choices = P.initialChoices(rows);
  const r0 = P.resolve(rows, choices, listing, pageBase(R2));
  check("with the new pack not ticked the old file stays, and may be taken off alone", choices.ticked.has("old name.pack") && r0.view.get("old name.pack").action === P.ACTION.keep &&
    !r0.view.get("old name.pack").locked && !P.planWaits(r0) && P.otherSource(oldRow, r0.view.get("old name.pack")) === "comes off when new name goes on");
  choices.ticked.add("new name.pack");
  const r1 = P.resolve(rows, choices, listing, pageBase(R2));
  const v1 = r1.view.get("old name.pack");
  check("ticking the new pack takes the old file off in the same change, before the new one goes on", r1.plan.remove.join() === "old name.pack" &&
    r1.plan.send.map((s) => s.name).join() === "new name.pack" && v1.action === P.ACTION.remove && v1.locked && !v1.ticked && v1.why === "new name takes its place: it's the pack's new name",
    JSON.stringify(r1.plan.remove) + JSON.stringify(r1.plan.send.map((s) => s.name)));
  check("the old file is not offered to keep then, whatever its tick", choices.ticked.has("old name.pack") && P.otherSource(oldRow, v1) === "new name takes its place" &&
    r1.counts.packsAfter === 5 && JSON.stringify(P.changeLines(rows, r1)) === JSON.stringify([{ sign: "+", text: "new name" }, { sign: "−", text: "old name" }]), JSON.stringify(P.changeLines(rows, r1)));
  choices.ticked.delete("new name.pack");
  check("unticking the new pack again leaves the old file as it was", P.resolve(rows, choices, listing, pageBase(R2)).view.get("old name.pack").action === P.ACTION.keep);
  choices.ticked.delete("old name.pack");
  const own = P.resolve(rows, choices, listing, pageBase(R2)).view.get("old name.pack");
  check("the old file taken off by the owner alone: its own removal, with no word of the new pack", own.action === P.ACTION.remove && !own.locked &&
    P.otherSource(oldRow, own) === "source unknown to this page", P.otherSource(oldRow, own));
  choices.ticked.add("old name.pack");
  // the old pack found by another file name: its name in other capitals, its header's name, or its fingerprint
  for (const [what, f] of [["its name in other capitals", made("Old Name.pack", "e5".repeat(32))], ["its header's name", made("saved.pack", "e6".repeat(32), { headerVersion: 1, headerName: "old name", headerOsId: null })],
    ["its fingerprint", made("renamed by hand.pack", OLD)]]) {
    const seen = rowsFor(data, [unitFile("base.pack", R2, "base"), f], hello, pageBase(R2));
    const c = P.initialChoices(seen.rows);
    c.ticked.add("new name.pack");
    const r = P.resolve(seen.rows, c, seen.listing, pageBase(R2));
    check("the old pack found by " + what + " comes off with the new one", r.plan.remove.join() === f.name && r.plan.send.map((s) => s.name).join() === "new name.pack", JSON.stringify(r.plan.remove));
  }
  // both on the unit: the old one comes off at once, the new one stays
  const both = rowsFor(data, [unitFile("base.pack", R2, "base"), made("old name.pack", OLD), made("new name.pack", NEW, { size: 3100 })], hello, pageBase(R2));
  const rb = P.resolve(both.rows, P.initialChoices(both.rows), both.listing, pageBase(R2));
  check("both on the unit: the old file comes off, nothing is sent", row(both.rows, "new name.pack").state === P.STATE.on && rb.plan.remove.join() === "old name.pack" && rb.plan.send.length === 0 &&
    rb.view.get("old name.pack").locked, JSON.stringify(rb.plan));
  // a file picked on the computer that is the new pack
  const picked = { name: "new name", file: "new name.pack", version: 3, needs: [], level: null, size: 3200, sha256: "e7".repeat(32), data: new Uint8Array(3200), from: "build.pack" };
  const rp = P.resolve(rows, P.initialChoices(rows), listing, pageBase(R2), [picked]);
  check("a picked file of the new pack takes the old file off too", rp.plan.remove.join() === "old name.pack" && rp.plan.send.map((s) => s.name).join() === "new name.pack", JSON.stringify(rp.plan));
  // the file's own header decides, then its known fingerprint; its name only when neither says which pack it is
  for (const [what, f] of [["its header names another pack", made("old name.pack", "e8".repeat(32), { headerVersion: 1, headerName: "mine", headerOsId: null })],
    ["its header names another pack, its fingerprint the old one", made("old name.pack", OLD, { headerVersion: 1, headerName: "mine", headerOsId: null })],
    ["no header, its fingerprint another pack's", made("old name.pack", GONE)]]) {
    const seen = rowsFor(data, [unitFile("base.pack", R2, "base"), f], hello, pageBase(R2));
    const c = P.initialChoices(seen.rows);
    c.ticked.add("new name.pack");
    const r = P.resolve(seen.rows, c, seen.listing, pageBase(R2));
    check("a file named as the old pack is not taken for it when " + what, row(seen.rows, "old name.pack").formerOf === null && r.plan.remove.length === 0 &&
      !r.view.get("old name.pack").locked && r.plan.send.map((s) => s.name).join() === "new name.pack", JSON.stringify(r.plan.remove));
  }
  // a file picked on the computer that is the old pack: never beside the new one
  const oldPicked = { name: "old name", file: "old name.pack", version: 1, needs: [], level: null, size: 3000, sha256: "e9".repeat(32), data: new Uint8Array(3000), from: "old build.pack" };
  const pc = P.initialChoices(rows);
  const alone = P.resolve(rows, pc, listing, pageBase(R2), [oldPicked]);
  check("the old pack picked with the new one not ticked: it takes the old file's place, as any picked file", alone.problems.length === 0 &&
    alone.plan.send.map((s) => s.name + ":" + s.kind).join() === "old name.pack:picked", JSON.stringify(alone.problems) + JSON.stringify(alone.plan.send.map((s) => s.name)));
  pc.ticked.add("new name.pack");
  const withNew = P.resolve(rows, pc, listing, pageBase(R2), [oldPicked]);
  check("the old pack picked with the new one ticked: a problem, so nothing is sent", withNew.problems.includes("The file old name.pack you picked is old name, the old name of new name, and the two can't run together. Leave it out, or untick new name."),
    JSON.stringify(withNew.problems));
  const bothPicked = P.resolve(both.rows, P.initialChoices(both.rows), both.listing, pageBase(R2), [oldPicked]);
  check("the old pack picked with the new one on the unit: a problem too", bothPicked.problems.some((p) => /the old name of new name/.test(p)), JSON.stringify(bothPicked.problems));
  // packs without a new name keep their words: a listed pack's or the base's file under another name is not "no longer in the listing"
  const elsewhere = rowsFor(listingOf(R2, LATER), [unitFile("base.pack", R2, "base"), { ...unitFile("lfo.pack", R2, "lfo"), name: "my lfo.pack" }, { ...unitFile("base.pack", R2, "base"), name: "my base.pack" }],
    hello, pageBase(R2));
  check("a listed pack's or the base's file under another name keeps its words", P.otherWords(row(elsewhere.rows, "my lfo.pack")) === "lfo, an example for pack authors" &&
    P.otherWords(row(elsewhere.rows, "my base.pack")) === "base, an example for pack authors" && row(elsewhere.rows, "my lfo.pack").formerOf === null,
    [P.otherWords(row(elsewhere.rows, "my lfo.pack")), P.otherWords(row(elsewhere.rows, "my base.pack"))].join(" | "));
}

// ---------- what's new: the rows with an update out, their notes, and the head line's words ----------

{
  const data = listingOf(R2, LATER, [], { lfo: [{ version: 8, sha256: N1.lfo.sha256 }] });
  const files = [unitFile("base.pack", N1, "base"), unitFile("lfo.pack", N1, "lfo"), unitFile("sidechain.pack", R2, "sidechain"),
    { name: "fx train.pack", size: 2130, sha256: N1.wink.sha256, isPack: true }];
  const { rows } = rowsFor(data, files, { baseVersion: 17, release: "0.3" }, pageBase(R2));
  const lfoNotes = [{ version: 9, date: "2026-12-02", release: null, items: ["nine"] }, { version: 8, date: null, release: null, items: ["eight"] }, { version: 7, date: null, release: null, items: ["seven"] }];
  const baseNotes = [{ version: 21, date: null, release: "0.6", items: ["b21"] }, { version: 18, date: null, release: null, items: ["b18"] }, { version: 17, date: null, release: "0.3", items: ["b17"] }];
  const news = P.newsRows(rows, new Map([["lfo.pack", lfoNotes], [P.BASE, baseNotes]]));
  check("what's new: the base first, then lfo; not a pack on its version, not a different file of no known version", news.map((n) => n.key).join(",") === "base.pack,lfo.pack", JSON.stringify(news.map((n) => n.key)));
  check("what's new: the base's row in releases, its notes after the unit's base up to the page's",
    JSON.stringify(news[0]) === JSON.stringify({ key: "base.pack", kind: "base", id: "open-field", from: 17, to: 21, fromWords: "0.3", toWords: "0.6", changes: baseNotes.slice(0, 2) }), JSON.stringify(news[0]));
  check("what's new: a pack's row in versions, its notes after the unit's version only",
    JSON.stringify(news[1]) === JSON.stringify({ key: "lfo.pack", kind: "listed", id: "lfo", from: 8, to: 9, fromWords: "v8", toWords: "v9", changes: lfoNotes.slice(0, 1) }), JSON.stringify(news[1]));
  const bare = P.newsRows(rows, new Map());
  check("what's new: notes not known are none, the rows the same", bare.length === 2 && bare.every((n) => Array.isArray(n.changes) && n.changes.length === 0));
  check("what's new: the default map is empty", P.newsRows(rows).length === 2);
  // a base on the unit with no release said: "?"; a different file of a known lower version counts, a higher or equal one not
  const fake = (k, state, unitVersion, offerVersion) => ({ key: k, kind: "listed", entry: { id: k.replace(/\.pack$/, "") }, state, unitVersion, offerVersion });
  const made = { base: { key: P.BASE, kind: "base", state: P.STATE.update, unitVersion: 30, unitRelease: null, offerVersion: 31, offerRelease: "0.9" },
    listed: [fake("a.pack", P.STATE.different, 3, 5), fake("b.pack", P.STATE.different, 6, 5), fake("c.pack", P.STATE.different, 5, 5), fake("d.pack", P.STATE.on, 5, 5),
      fake("e.pack", P.STATE.update, 2, 4), fake("f.pack", P.STATE.absent, null, 4), fake("g.pack", P.STATE.different, null, 4)], others: [] };
  const mn = P.newsRows(made, new Map());
  check("what's new: a different file of a known lower version is in, in the listing's order; higher, equal, on, absent and unknown are not",
    mn.map((n) => n.key).join(",") === "base.pack,a.pack,e.pack", JSON.stringify(mn.map((n) => n.key)));
  check("what's new: a base whose release the unit doesn't say reads ?", mn[0].fromWords === "?" && mn[0].toWords === "0.9");
  check("what's new: no row when the base is on and no pack is behind", P.newsRows({ base: { key: P.BASE, state: P.STATE.on }, listed: [made.listed[3]], others: [] }).length === 0);
  check("what's new: no row when the base's state is different", P.newsRows({ base: { key: P.BASE, state: P.STATE.different, unitVersion: 30, offerVersion: 31 }, listed: [], others: [] }).length === 0);
  const words = (base, packs) => P.newsWords([...(base ? [{ kind: "base" }] : []), ...Array.from({ length: packs }, () => ({ kind: "listed" }))]);
  check("what's new's words: the base and packs", words(true, 4) === "open-field and 4 packs have updates out" && words(true, 1) === "open-field and 1 pack have updates out", words(true, 4) + " / " + words(true, 1));
  check("what's new's words: the base alone, packs alone", words(true, 0) === "open-field has an update out" && words(false, 1) === "1 pack has an update out" && words(false, 3) === "3 packs have updates out");
  check("what's new's words: nothing for none", words(false, 0) === "" && P.newsWords(undefined) === "");
  check("what's new's words: from newsRows", P.newsWords(news) === "open-field and 1 pack have updates out" && P.newsWords(mn) === "open-field and 2 packs have updates out");
}

// ---------- 9. rule 14: a change over the door's caps goes in two goes, never refused (made-up entries) ----------

{
  const shaOf = (id) => createHash("sha256").update("made up " + id).digest("hex");
  const made = (id, more = {}) => Object.assign({ id, author: "someone", status: "listed", categories: ["tools"], description: "made up: " + id, repository: "https://github.com/someone/made-up", commit: LATER,
    path: id + ".pack", sha256: shaOf(id), bytes: 1000, version: 1, firmware: OS, places: 0, needs: ["base"], folders: [] }, more);
  const ids = (n, from = 0) => Array.from({ length: n }, (_, i) => "p" + String(from + i).padStart(2, "0"));
  const onUnit = (name, sha = shaOf(name), size = 1000) => ({ name, size, sha256: sha, isPack: true, sizeUnknown: false, nameCut: false });
  const examples = () => [unitFile("wink.pack", N1, "wink"), unitFile("yoyo.pack", N1, "yoyo"), unitFile("list.pack", N1, "list")];
  const door = (most, more = {}) => Object.assign({ baseVersion: 17, release: "0.3", packsMost: 128, maxWaiting: most, maxRemovals: most }, more);
  // forty packs to add, p05 needing p38, the page's base 21 coming to a unit on 17
  const forty = ids(40).map((id) => made(id, id === "p05" ? { needs: ["base", "p38"] } : {}));
  const data = listingOf(R2, LATER, forty);
  const unit17 = [unitFile("base.pack", N1, "base"), ...examples()];
  const tickAll = (rows) => { const c = P.initialChoices(rows); for (const id of ids(40)) c.ticked.add(id + ".pack"); c.updates.add("base.pack"); return c; };
  const at32 = rowsFor(data, unit17, door(32), pageBase(R2));
  check("rule 14: the door's caps read from hello, 32 when it says none", at32.rows.maxWaiting === 32 && at32.rows.maxRemovals === 32 &&
    rowsFor(data, unit17, { baseVersion: 17, release: "0.3" }, pageBase(R2)).rows.maxWaiting === P.MOST_WAITING && P.MOST_WAITING === 32 && P.MOST_REMOVALS === 32);
  const r = P.resolve(at32.rows, tickAll(at32.rows), at32.listing, pageBase(R2));
  const adds = r.plan.send.filter((s) => s.kind === P.ACTION.add);
  check("rule 14: 40 adds on a door of 32 with the base coming: no problem, the first go the base (last) and 31 files", r.problems.length === 0 && r.baseComes &&
    r.plan.send.length === 32 && adds.length === 31 && r.plan.send[31].name === "base.pack", JSON.stringify(r.problems) + " " + r.plan.send.length);
  check("rule 14: the rest holds 9, in the list's order, p38 in the first go before p05 which needs it", r.plan.next.send.length === 9 && r.plan.next.counts.added === 9 &&
    r.plan.next.ids.join() === [...ids(8, 30), "p39"].join() && adds.some((s) => s.id === "p38") && adds.some((s) => s.id === "p05"), r.plan.next.ids.join());
  check("rule 14: the counts are the whole change's", r.counts.added === 40 && r.counts.packsAfter === 44 && P.wholePlan(r.plan).send.length === 41 && P.nextWaits(r.plan.next));
  check("rule 14: a row of the rest says it goes on right after the restart; one of the first go says nothing", r.view.get("p39.pack").next === true && !r.view.get("p00.pack").next &&
    P.nextWords(row(at32.rows, "p39.pack"), r) === "goes on in a second go, right after the restart" && P.nextWords(row(at32.rows, "p00.pack"), r) === "", P.nextWords(row(at32.rows, "p39.pack"), r));
  const lines = P.changeLines(at32.rows, r);
  check("rule 14: the bar names the rest as right after the restart", lines.length === 41 && lines.filter((l) => l.text.endsWith(", right after the restart")).length === 9 &&
    lines.some((l) => l.sign === "+" && l.text === "p39, right after the restart"), JSON.stringify(lines.slice(-3)));
  check("rule 14: the words before the send", P.goesWords(at32.rows, r) === "Your OP-1 takes 32 files and 32 removals in one change, so this goes in two goes: the base and 31 files now, then 9 files right after it restarts. It asks for T1 each time.",
    P.goesWords(at32.rows, r));
  const rec = P.nextRecord(r);
  check("rule 14: the record keeps the rest by its ids", JSON.stringify(rec) === JSON.stringify({ add: [...ids(8, 30), "p39"], update: [], picked: [], remove: [], repair: [] }), JSON.stringify(rec));
  // after the restart: the unit on the page's base with the first go's files, its door now saying 128
  const back = [unitFile("base.pack", R2, "base"), ...examples(), ...adds.map((s) => onUnit(s.name, s.sha256, s.bytes))];
  const second = rowsFor(data, back, door(128, { baseVersion: R2.base.version, release: R2.base.release }), pageBase(R2));
  const c2 = P.nextChoices(second.rows, rec);
  const r2 = P.resolve(second.rows, c2, second.listing, pageBase(R2));
  check("rule 14: the rest ticked again after the restart is the second go: its 9 adds, no base, nothing left", r2.problems.length === 0 && !r2.baseComes && !P.nextWaits(r2.plan.next) &&
    r2.plan.send.map((s) => s.id).join() === rec.add.join() && r2.plan.remove.length === 0, r2.plan.send.map((s) => s.id).join());
  check("rule 14: nextChoices with no rest is the page's start", [...P.nextChoices(second.rows, null).ticked].join() === [...P.initialChoices(second.rows).ticked].join());
  // the same on a door of 128: one go
  const at128 = rowsFor(data, unit17, door(128), pageBase(R2));
  const one = P.resolve(at128.rows, tickAll(at128.rows), at128.listing, pageBase(R2));
  check("rule 14: the same on a door of 128: one go of 41, no rest, no words, no record of a rest", one.problems.length === 0 && one.plan.send.length === 41 && !P.nextWaits(one.plan.next) &&
    one.plan.next.send.length === 0 && P.goesWords(at128.rows, one) === "" && P.nextRecord(one) === null && !one.view.get("p39.pack").next && P.changeLines(at128.rows, one).length === 41);

  // forty removals on a door of 32 (and an old name, rule 13, among them): a first go of removals alone
  const OLD = shaOf("old name"), NEWN = shaOf("new name");
  const old = made("old name", { status: "retired", sha256: OLD, repository: undefined, commit: undefined }), renamed = made("new name", { formerly: "old name", sha256: NEWN });
  const offData = listingOf(N1, FIRST, [...ids(20).map((id) => made(id)), old, renamed]);
  const crowded = [...n1Unit(), ...Array.from({ length: 39 }, (_, i) => onUnit("x" + String(i).padStart(2, "0") + ".pack")), onUnit("old name.pack", OLD)];
  const off = rowsFor(offData, crowded, door(32, { packsMost: 128 }), pageBase(N1));
  const co = P.initialChoices(off.rows);
  for (let i = 0; i < 39; i++) co.ticked.delete("x" + String(i).padStart(2, "0") + ".pack");
  co.ticked.add("new name.pack");
  const ro = P.resolve(off.rows, co, off.listing, pageBase(N1));
  check("rule 14: 40 removals on a door of 32: no problem, 32 now and 8 right after the restart", ro.problems.length === 0 && ro.plan.remove.length === 32 && ro.plan.next.remove.length === 8 &&
    ro.plan.next.counts.removed === 8 && P.changeLines(off.rows, ro).filter((l) => l.sign === "−" && l.text.endsWith(", right after the restart")).length === 8, JSON.stringify(ro.problems) + " " + ro.plan.remove.length);
  check("rule 14: the removals over the cap: the first go takes them alone, the old name first; its new pack in the rest", ro.plan.remove.includes("old name.pack") && ro.plan.send.length === 0 &&
    ro.plan.place.length === 0 && ro.plan.next.send.map((s) => s.id).join() === "new name" && ro.goes === 2, JSON.stringify(ro.plan.next.remove));
  check("rule 14: a removal of the rest is said on its row", ro.view.get("x38.pack").next === true && P.nextWords(row(off.rows, "x38.pack"), ro) === "comes off in a second go, right after the restart");
  const roRec = P.nextRecord(ro);
  const left = crowded.filter((f) => !ro.plan.remove.includes(f.name));
  const offBack = rowsFor(offData, [...left, ...ro.plan.send.map((s) => onUnit(s.name, s.sha256, s.bytes))], door(32), pageBase(N1));
  const ro2 = P.resolve(offBack.rows, P.nextChoices(offBack.rows, roRec), offBack.listing, pageBase(N1));
  check("rule 14: after the restart the 8 removals and the new pack are the second go, and the last", ro2.problems.length === 0 && ro2.plan.remove.slice().sort().join() === roRec.remove.slice().sort().join() &&
    ro2.plan.send.map((s) => s.id).join() === "new name" && !P.nextWaits(ro2.plan.next) && ro2.goes === 1, JSON.stringify(ro2.plan.remove));
  // forty removals and five adds on a door of 32: the first go is the 32 removals alone, never more room than the unit holds now
  const ca = P.initialChoices(off.rows);
  for (let i = 0; i < 39; i++) ca.ticked.delete("x" + String(i).padStart(2, "0") + ".pack");
  ca.ticked.delete("old name.pack");
  for (const id of ids(5)) ca.ticked.add(id + ".pack");
  const rs = P.resolve(off.rows, ca, off.listing, pageBase(N1));
  check("rule 14: 40 removals and 5 adds on a door of 32: the first go 32 removals only, the rest 8 removals and the 5 adds, two goes", rs.problems.length === 0 &&
    rs.plan.remove.length === 32 && rs.plan.send.length === 0 && rs.plan.place.length === 0 && rs.plan.next.remove.length === 8 && rs.plan.next.send.length === 5 && rs.goes === 2 &&
    P.goesWords(off.rows, rs) === "Your OP-1 takes 32 files and 32 removals in one change, so this goes in two goes: 32 packs taken off now, then 5 files and 8 packs taken off right after it restarts. It asks for T1 each time.",
    rs.goes + " " + P.goesWords(off.rows, rs));
  // the same with the page's base asked for: it waits in the rest, and the record names it to come after the restart
  const withBase = rowsFor(offData, crowded, door(32), pageBase(R2));
  const cb = P.initialChoices(withBase.rows);
  for (let i = 0; i < 39; i++) cb.ticked.delete("x" + String(i).padStart(2, "0") + ".pack");
  cb.updates.add("base.pack");
  const rbs = P.resolve(withBase.rows, cb, withBase.listing, pageBase(R2));
  const rbsRec = P.nextRecord(rbs);
  check("rule 14: removals over the cap with the base: the base in the rest, kept last, named in the record and asked again after the restart",
    rbs.baseComes && rbs.plan.send.length === 0 && rbs.plan.next.send[rbs.plan.next.send.length - 1].name === "base.pack" && rbsRec.update.includes("base") &&
    P.nextChoices(withBase.rows, rbsRec).updates.has("base.pack") && P.changeLines(withBase.rows, rbs).some((l) => l.text === "base 17 → 21, right after the restart"), JSON.stringify(rbsRec));

  // the goes counted: 70 adds on a door of 32, the base's update not pressed: the door stays at 32, three goes
  const seventy = ids(70).map((id) => made(id));
  const data70 = listingOf(N1, FIRST, seventy);
  const r70rows = rowsFor(data70, n1Unit(), door(32), pageBase(N1));
  const c70 = P.initialChoices(r70rows.rows);
  for (const id of ids(70)) c70.ticked.add(id + ".pack");
  const r70 = P.resolve(r70rows.rows, c70, r70rows.listing, pageBase(N1));
  check("rule 14: 70 adds on a door of 32 with no base update: three goes, said so", r70.problems.length === 0 && r70.goes === 3 && r70.plan.send.length === 32 && r70.plan.next.send.length === 38 &&
    P.goesWords(r70rows.rows, r70) === "Your OP-1 takes 32 files and 32 removals in one change, so this goes in three goes: 32 files now, then 38 files over the next two goes, each right after a restart. It asks for T1 each time." &&
    P.nextWords(row(r70rows.rows, "p69.pack"), r70) === "goes on in a later go, right after a restart", P.goesWords(r70rows.rows, r70));
  // after the first go: its record's rest is 38, the door still at 32: this go makes a rest of its own, go 2 of 3
  const after70 = rowsFor(data70, [...n1Unit(), ...r70.plan.send.map((s) => onUnit(s.name, s.sha256, s.bytes))], door(32), pageBase(N1));
  const r70b = P.resolve(after70.rows, P.nextChoices(after70.rows, P.nextRecord(r70)), after70.listing, pageBase(N1));
  check("rule 14: the second of three goes: 32 now, 6 after, its words go 2 of 3; the last one's 'the rest'", r70b.goes === 2 && r70b.plan.send.length === 32 && r70b.plan.next.send.length === 6 &&
    P.restGoWords(2, r70b) === "The first go is on your OP-1. Now go 2 of 3: nothing changes until you press T1 on your OP-1 again." &&
    P.restGoWords(3, { goes: 1 }) === "The first two goes are on your OP-1. Now the rest: nothing changes until you press T1 on your OP-1 again." &&
    P.restGoWords(2, { goes: 1 }) === "The first go is on your OP-1. Now the rest: nothing changes until you press T1 on your OP-1 again.", P.restGoWords(2, r70b));
  // with the base's update, a page base whose door takes 128 (CAPS_BASE): the base and 31 now, the 39 others in one go after it
  const big = Object.assign(pageBase(R2), { version: P.CAPS_BASE });
  const r70u = rowsFor(data70, n1Unit(), door(32), big);
  const c70u = P.initialChoices(r70u.rows);
  for (const id of ids(70)) c70u.ticked.add(id + ".pack");
  c70u.updates.add("base.pack");
  const r70x = P.resolve(r70u.rows, c70u, r70u.listing, big);
  check("rule 14: the same with the base update to a base of CAPS_BASE: two goes", P.CAPS_BASE === 64 && r70x.goes === 2 && r70x.plan.send.length === 32 && r70x.plan.next.send.filter((s) => s.kind === P.ACTION.add).length === 39 &&
    /so this goes in two goes: the base and 31 files now, then /.test(P.goesWords(r70u.rows, r70x)), r70x.goes + " " + P.goesWords(r70u.rows, r70x));
  const r70y = P.resolve(rowsFor(data70, n1Unit(), door(32), pageBase(R2)).rows, c70u, r70u.listing, pageBase(R2));
  check("rule 14: a page base before CAPS_BASE keeps 32 after it: three goes", r70y.goes === 3 && P.baseCaps(pageBase(R2)).maxWaiting === 32 && P.baseCaps(big).maxRemovals === 128, String(r70y.goes));
  check("rule 14: the goes named", P.goesName(2) === "two goes" && P.goesName(3) === "three goes" && P.goesName(12) === "12 goes");

  // a pack with its folder files never goes apart from them: 28 packs, felt with 4 files, then 2 packs, on a door of 32
  const MSB = "ab".repeat(32);
  const felt = made("felt", { folders: [{ name: "felt", place: "felt" }], files: ["a", "b", "c", "d"].map((x) => ({ path: x + ".msb", sha256: MSB, bytes: 10, to: "felt/" + x + ".msb" })) });
  const feltData = listingOf(N1, FIRST, [...ids(28).map((id) => made(id)), felt, ...ids(2, 28).map((id) => made(id))]);
  const fr = rowsFor(feltData, n1Unit(), door(32, { canPlace: true }), pageBase(N1));
  const cf = P.initialChoices(fr.rows);
  for (const id of [...ids(30), "felt"]) cf.ticked.add(id + ".pack");
  const rf = P.resolve(fr.rows, cf, fr.listing, pageBase(N1));
  check("rule 14: felt and its 4 files never split: all in the rest, the two packs after it in the first go", rf.problems.length === 0 && rf.plan.send.length === 30 && rf.plan.place.length === 0 &&
    !rf.plan.send.some((s) => s.id === "felt") && rf.plan.next.send.map((s) => s.id).join() === "felt" && rf.plan.next.place.length === 4 && rf.plan.next.place.every((p) => p.id === "felt") &&
    rf.plan.next.counts.files === 4 && rf.plan.send.some((s) => s.id === "p29"), rf.plan.next.send.map((s) => s.id).join() + " " + rf.plan.place.length);
  const feltLines = P.changeLines(fr.rows, rf).filter((l) => l.text.endsWith(", right after the restart")).map((l) => l.text);
  check("rule 14: felt and its files named as right after the restart", feltLines.join("|") === ["felt", ...["a", "b", "c", "d"].map((x) => x + ".msb in the felt folder")].map((t) => t + ", right after the restart").join("|"), feltLines.join("|"));
  cf.ticked.delete("p00.pack");
  cf.ticked.delete("p01.pack");
  cf.ticked.delete("p02.pack");
  const rf2 = P.resolve(fr.rows, cf, fr.listing, pageBase(N1));
  check("rule 14: three packs fewer (27 and felt's 5 files): felt and its files in the one go", !P.nextWaits(rf2.plan.next) && rf2.plan.send.length === 28 && rf2.plan.place.length === 4);
}

// ---------- 10. rules 15 to 21: betas (made-up entries, their beta lines as catalog.mjs takes them at load, made-up units) ----------

{
  const sha = (c) => c.repeat(32), kept = new Uint8Array(1), today = new Date(2026, 11, 8);
  const MSB_S = sha("a1"), MSB_B = sha("b1"), OS_ID = 0x1AEB34D1;
  const note = (version, date = null) => ({ version, date, release: null, items: ["Build " + version + "."] });
  const folder = [{ name: "drift", place: "drift" }];
  const lineOf = (more = {}) => Object.assign({ id: "drift", author: "tidewater", status: "listed", categories: ["modulation"], description: "a slow wander", repository: "https://github.com/tidewater/drift",
    firmware: OS, needs: ["base"], folders: folder, follow: "next", path: "drift.pack", version: 13, sha256: sha("d3"), bytes: 14500, places: 1,
    files: [{ path: "drift.msb", to: "drift/drift.msb", sha256: MSB_B, bytes: 2000, kept }], followed: true, kept, notes: [note(13, "2026-12-06"), note(12)] }, more);
  const drift = (line = lineOf(), more = {}) => Object.assign({ id: "drift", author: "tidewater", status: "listed", categories: ["modulation"], description: "a slow wander", repository: "https://github.com/tidewater/drift",
    commit: LATER, path: "drift.pack", sha256: sha("d2"), bytes: 14336, version: 12, firmware: OS, places: 1, needs: ["base"], folders: folder,
    files: [{ path: "drift.msb", sha256: MSB_S, bytes: 1000, to: "drift/drift.msb" }] }, line ? { beta: line } : {}, more);
  const grain = { id: "grain", author: "hollowpine", status: "listed", stage: "beta", categories: ["synths"], description: "granular", repository: "https://github.com/hollowpine/grain",
    follow: "beta", path: "grain.pack", sha256: sha("e4"), bytes: 38000, version: 4, firmware: OS, places: 1, needs: ["base"], folders: [], followed: true, kept, notes: [note(4, "2026-12-05"), note(3)] };
  const file = (name, size, digest, header = null) => Object.assign({ name, size, sha256: digest, isPack: true, sizeUnknown: false, nameCut: false },
    header ? { headerVersion: header, headerName: name.replace(/\.pack$/, ""), headerOsId: OS_ID } : {});
  const stableOn = file("drift.pack", 14336, sha("d2")), betaOn = file("drift.pack", 14500, sha("d3"));
  const bankS = [{ path: "drift/drift.msb", size: 1000, sha256: MSB_S }], bankB = [{ path: "drift/drift.msb", size: 2000, sha256: MSB_B }];
  const place9 = { baseVersion: 17, release: "0.3", canPlace: true };
  const rowsOf = (extra, more, placed = [], base = pageBase(N1)) => {
    const data = listingOf(N1, FIRST, extra);
    const listing = readListing(data, OS);
    return { listing, rows: P.readRows({ listing, base, unit: { hello: place9, files: n1Unit().concat(more), placed }, known: knownVersions(data, OS) }) };
  };
  const go = (s, choices, base = pageBase(N1), picked = []) => P.resolve(s.rows, choices, s.listing, base, picked);
  const BAR = " · if your OP-1 won't start, hold help while switching on";

  // rule 16: which line a file is on, and the file it is held to
  const absent = rowsOf([drift()], []);
  const ra = row(absent.rows, "drift.pack");
  check("rule 16: a pack with a beta line not on the unit: no line, held to the stable file", ra.line === null && ra.state === P.STATE.absent && ra.offerVersion === 12 &&
    ra.stableVersion === 12 && ra.betaVersion === 13 && !ra.stage && P.stateWords(ra) === "not on it" && P.betaWhy(ra, null) === "");
  const onS = rowsOf([drift()], [stableOn], bankS);
  const rs = row(onS.rows, "drift.pack");
  check("rule 16: the stable file on the unit: the stable line, on", rs.line === "stable" && rs.state === P.STATE.on && rs.unitVersion === 12 && P.stateWords(rs) === "on your OP-1" &&
    rs.files[0].state === "on" && rs.lineFiles.beta[0].state === "different");
  const sw = P.betaSwitch({ entry: rs.entry, row: rs, v: null, choices: P.initialChoices(onS.rows), today });
  check("its switch: the dot on stable, the button beta v13 ↑, both tooltips", sw.stable === "stable v12" && sw.beta === "beta v13" && sw.here === "stable" && sw.press === "beta" &&
    sw.label === "beta v13 ↑" && !sw.queued && !sw.disabled && sw.title === "put tidewater's beta v13 on your OP-1 (last build 6 Dec, not reviewed)" &&
    sw.tip === "The beta comes straight from tidewater's branch next, last build 6 Dec: its builds reach this page without a review.", JSON.stringify(sw));
  const noUnit = P.betaSwitch({ entry: rs.entry, today });
  check("its switch with no unit: both lines said, no button; none for a pack with no beta line", noUnit.here === null && noUnit.press === null && noUnit.label === "" && noUnit.stable === "stable v12" &&
    P.betaSwitch({ entry: drift(null) }) === null && P.betaSwitch({ entry: grain }) === null);
  const onB = rowsOf([drift()], [betaOn], bankB);
  const rb = row(onB.rows, "drift.pack");
  check("rule 16: the beta's file on the unit (its SHA-256): the beta line, on, held to the beta's files", rb.line === "beta" && rb.state === P.STATE.on && rb.unitVersion === 13 && rb.offerVersion === 13 &&
    rb.files[0].state === "on" && P.stateWords(rb) === "beta v13 on your OP-1" && P.betaWhy(rb, null) === "v12 may not read what the beta saved." && !P.updateOffered(rb));
  const swb = P.betaSwitch({ entry: rb.entry, row: rb, choices: P.initialChoices(onB.rows), today });
  check("its switch: the dot on beta, the button stable v12 ↓", swb.here === "beta" && swb.press === "stable" && swb.label === "stable v12 ↓" && swb.title === "go back to the listed v12", JSON.stringify(swb));
  const beta14 = [drift(lineOf({ version: 14, sha256: sha("d4"), notes: [note(14, "2026-12-07"), note(13, "2026-12-06"), note(12)] }))];
  const told = rowsOf(beta14, [file("drift.pack", 14400, sha("d9"), 13)], bankB);
  const rt = row(told.rows, "drift.pack");
  check("rule 16: a file whose own header says v13, above the stable v12, the beta now v14: the beta line, an update out", rt.line === "beta" && rt.state === P.STATE.update &&
    rt.unitVersion === 13 && rt.offerVersion === 14 && P.updateOffered(rt) && P.stateWords(rt) === "beta v13 on your OP-1 · v14 is out" &&
    JSON.stringify(P.updateWords(rt)) === JSON.stringify({ label: "update to beta v14 ↑", queued: "beta v14 queued ↑" }), P.stateWords(rt));
  const ct = P.initialChoices(told.rows); ct.updates.add("drift.pack");
  const rut = go(told, ct);
  check("rule 16: that update sends the newest beta file, its own entry, marked beta", rut.plan.send.length === 1 && rut.plan.send[0].sha256 === sha("d4") && rut.plan.send[0].version === 14 &&
    rut.plan.send[0].entry === rt.entry.beta && rut.plan.send[0].beta === true && rut.plan.send[0].kind === P.ACTION.update && rut.plan.place.length === 0 && rut.counts.betas === 1);
  check("rule 20: the bar names it as a beta and adds its line", JSON.stringify(P.changeLines(told.rows, rut)) === JSON.stringify([{ sign: "↑", text: "drift v14", mark: "beta" }]) &&
    P.betaBarWords(rut) === "1 beta" + BAR, JSON.stringify(P.changeLines(told.rows, rut)));
  const tn = P.newsRows(told.rows, new Map([["drift.pack", [note(12)]]]));
  check("rule 19: what's new on the beta line: the beta's notes after the unit's version, the row marked beta", tn.length === 1 && tn[0].beta === true && tn[0].fromWords === "v13" && tn[0].toWords === "v14" &&
    JSON.stringify(tn[0].changes.map((c) => c.version)) === "[14]", JSON.stringify(tn));
  const low = rowsOf([drift()], [file("drift.pack", 14000, sha("d1"), 11)], bankS);
  const rl = row(low.rows, "drift.pack");
  check("rule 16: a header version at or below the stable one: the stable line, its update the stable file", rl.line === "stable" && rl.state === P.STATE.update && P.stateWords(rl) === "v11 on your OP-1 · v12 is out" &&
    P.updateWords(rl).label === "update to v12 ↑");
  const cl = P.initialChoices(low.rows); cl.updates.add("drift.pack");
  const rul = go(low, cl);
  check("rule 17: an update never moves a line: the stable line's newest file, no beta mark", rul.plan.send.length === 1 && rul.plan.send[0].sha256 === sha("d2") && !rul.plan.send[0].beta &&
    rul.plan.send[0].entry === rl.entry && P.betaBarWords(rul) === "" && !P.newsRows(low.rows)[0].beta);
  const caught = rowsOf([drift(null, { version: 15, sha256: sha("d5") })], [file("drift.pack", 14400, sha("d9"), 14)], bankS);
  const rc = row(caught.rows, "drift.pack");
  check("rule 16: the stable caught up (no beta line): a plain update to stable", rc.line === null && rc.betaVersion === null && rc.state === P.STATE.update && P.stateWords(rc) === "v14 on your OP-1 · v15 is out" &&
    P.updateWords(rc).label === "update to v15 ↑" && P.betaWhy(rc, null) === "" && P.betaSwitch({ entry: rc.entry, row: rc }) === null);

  // rule 17: moving lines, by the switch alone, undone by a second press
  const cm = P.initialChoices(onS.rows);
  P.pressLine(cm, rs);
  const rm = go(onS, cm), vm = rm.view.get("drift.pack");
  check("rule 17: beta v13 ↑ pressed: the beta file queued, its files with it, the move said", cm.lines.has("drift.pack") && rm.plan.send.length === 1 && rm.plan.send[0].sha256 === sha("d3") &&
    rm.plan.send[0].beta === true && rm.plan.send[0].entry === rs.entry.beta && vm.moving && vm.line === "beta" && vm.action === P.ACTION.update &&
    rm.plan.place.length === 1 && rm.plan.place[0].sha256 === MSB_B && rm.plan.place[0].entry === rs.entry.beta && rm.plan.place[0].replaces && !rm.plan.place[0].repair &&
    P.stateWords(rs, vm) === "v12 on your OP-1 · beta v13 queued" && P.stateColour(rs, vm) === "ochre" && P.betaWhy(rs, vm) === "Still being worked on: it may misbehave.", JSON.stringify(rm.plan.place));
  const swq = P.betaSwitch({ entry: rs.entry, row: rs, v: vm, choices: cm, today });
  check("rule 17: the pressed side queued, a second press stays", swq.queued && swq.title === "press again to stay on v12" &&
    JSON.stringify(P.changeLines(onS.rows, rm)) === JSON.stringify([{ sign: "↑", text: "drift v13", mark: "beta" }, { sign: "↑", text: "drift.msb in the drift folder" }]), JSON.stringify(P.changeLines(onS.rows, rm)));
  P.pressLine(cm, rs);
  check("rule 17: a second press undoes it", !cm.lines.has("drift.pack") && !P.planWaits(go(onS, cm)) && !go(onS, cm).view.get("drift.pack").moving);
  const cbk = P.initialChoices(onB.rows);
  P.pressLine(cbk, rb);
  const rbk = go(onB, cbk), vbk = rbk.view.get("drift.pack");
  check("rule 17: stable v12 ↓ pressed on the beta: the stable file queued with the stable's files, what it can cost said", rbk.plan.send.length === 1 && rbk.plan.send[0].sha256 === sha("d2") &&
    !rbk.plan.send[0].beta && rbk.plan.send[0].entry === rb.entry && vbk.moving && vbk.line === "stable" && rbk.plan.place.length === 1 && rbk.plan.place[0].sha256 === MSB_S &&
    P.stateWords(rb, vbk) === "beta v13 on your OP-1 · stable v12 queued" && P.betaWhy(rb, vbk) === "v12 may not read what the beta saved." &&
    P.betaSwitch({ entry: rb.entry, row: rb, v: vbk, choices: cbk }).title === "press again to stay on beta v13" && P.betaBarWords(rbk) === "" &&
    P.changeLines(onB.rows, rbk)[0].text === "drift 13 → 12", P.stateWords(rb, vbk));
  P.untick(cbk, "drift.pack");
  const roff = go(onB, cbk);
  check("unticking a pack whose move was pressed: it comes off, the press dropped, the switch off", roff.plan.remove.join() === "drift.pack" && roff.plan.send.length === 0 && !cbk.lines.has("drift.pack") &&
    P.betaSwitch({ entry: rb.entry, row: rb, v: roff.view.get("drift.pack"), choices: cbk }).disabled && P.betaWhy(rb, roff.view.get("drift.pack")) === "");
  check("a press on a row with no beta line does nothing", (() => { const c = P.initialChoices(caught.rows); P.pressLine(c, rc); return c.lines.size === 0 && !P.planWaits(go(caught, c)); })());
  check("the ticks as the page starts: no line pressed", P.initialChoices(onS.rows).lines instanceof Set && P.initialChoices(onS.rows).lines.size === 0);
  // rule 17: a pack not on the unit
  const ca = P.initialChoices(absent.rows);
  ca.ticked.add("drift.pack");
  const radd = go(absent, ca);
  check("rule 17: a pack not on the unit is added on the stable line, its stable files with it", radd.plan.send.length === 1 && radd.plan.send[0].sha256 === sha("d2") && !radd.plan.send[0].beta &&
    radd.view.get("drift.pack").line === "stable" && radd.plan.place.length === 1 && radd.plan.place[0].sha256 === MSB_S && P.betaWhy(ra, radd.view.get("drift.pack")) === "");
  P.pressLine(ca, ra);
  const rab = go(absent, ca);
  check("rule 17: the beta side pressed first: added on the beta line, its files with it", rab.plan.send.length === 1 && rab.plan.send[0].sha256 === sha("d3") && rab.plan.send[0].kind === P.ACTION.add &&
    rab.plan.send[0].beta && rab.view.get("drift.pack").line === "beta" && rab.plan.place[0].sha256 === MSB_B && P.betaWhy(ra, rab.view.get("drift.pack")) === "Still being worked on: it may misbehave." &&
    JSON.stringify(P.changeLines(absent.rows, rab)[0]) === JSON.stringify({ sign: "+", text: "drift v13", mark: "beta" }));
  P.pressLine(ca, ra);
  check("rule 17: pressed again, back to the stable line", go(absent, ca).plan.send[0].sha256 === sha("d2"));
  const cp = P.initialChoices(absent.rows);
  P.pressLine(cp, ra);
  const rp = go(absent, cp);
  check("rule 17: the beta side pressed on a pack not ticked adds it on the beta line; a second press leaves it out again", rp.plan.send.length === 1 && rp.plan.send[0].sha256 === sha("d3") &&
    rp.view.get("drift.pack").ticked && P.betaSwitch({ entry: ra.entry, row: ra, v: rp.view.get("drift.pack"), choices: cp }).title === "press again to undo" &&
    (P.pressLine(cp, ra), !P.planWaits(go(absent, cp))));
  P.pressLine(cp, ra); P.untick(cp, "drift.pack");
  check("unticking it after the press: nothing goes", !P.planWaits(go(absent, cp)));
  // rule 3 with rule 17: a new base moves each pack to the newest file of its own line
  const toldNew = rowsOf(beta14, [file("drift.pack", 14400, sha("d9"), 13)], bankB, pageBase(R2));
  const cbase = P.initialChoices(toldNew.rows); cbase.updates.add("base.pack");
  const rnb = go(toldNew, cbase, pageBase(R2));
  check("rule 3: a new base moves a pack on the beta line to the newest beta file", rnb.baseComes && rnb.plan.send.some((s) => s.key === "drift.pack" && s.sha256 === sha("d4") && s.beta) &&
    rnb.view.get("drift.pack").why === "comes with the new base" && !rnb.view.get("drift.pack").moving);
  const lowNew = rowsOf([drift()], [file("drift.pack", 14000, sha("d1"), 11)], bankS, pageBase(R2));
  const cbase2 = P.initialChoices(lowNew.rows); cbase2.updates.add("base.pack");
  const rnb2 = go(lowNew, cbase2, pageBase(R2));
  check("rule 3: and a pack on the stable line to the newest stable file, never the beta", rnb2.plan.send.some((s) => s.key === "drift.pack" && s.sha256 === sha("d2") && !s.beta));
  const onBNew = rowsOf([drift()], [betaOn], bankB, pageBase(R2));
  const cbase3 = P.initialChoices(onBNew.rows); cbase3.updates.add("base.pack");
  const rnb3 = go(onBNew, cbase3, pageBase(R2));
  check("rule 3: the beta file that is the newest stays as it is", rnb3.baseComes && rnb3.view.get("drift.pack").action === P.ACTION.keep && rnb3.view.get("drift.pack").line === "beta");
  // rule 17: the packs a pack needs are those of its line
  const needy = rowsOf([drift(lineOf({ needs: ["base", "sidechain"] }))], [stableOn], bankS);
  const needyFiles = n1Unit().filter((f) => f.name !== "sidechain.pack").concat([stableOn]);
  const needyRows = { listing: needy.listing, rows: P.readRows({ listing: needy.listing, base: pageBase(N1), unit: { hello: place9, files: needyFiles, placed: bankS }, known: knownVersions(listingOf(N1, FIRST, [drift(lineOf({ needs: ["base", "sidechain"] }))]), OS) }) };
  const cn = P.initialChoices(needyRows.rows);
  check("rule 17: on the stable line, the beta's needs don't count", !go(needyRows, cn).view.get("sidechain.pack").ticked);
  P.pressLine(cn, row(needyRows.rows, "drift.pack"));
  const rn = go(needyRows, cn);
  check("rule 17: moved to the beta line, what the beta needs comes with it", rn.view.get("sidechain.pack").ticked && rn.view.get("sidechain.pack").locked && rn.view.get("sidechain.pack").why === "drift needs it" &&
    rn.plan.send.some((s) => s.name === "sidechain.pack" && s.kind === P.ACTION.add));

  // rule 15: a pack still being worked on, a row like any other
  const st = rowsOf([drift(), grain], []);
  const rg = row(st.rows, "grain.pack");
  check("rule 15: a stage pack is a listed row, after the categories' ones, with its first category", rg && rg.kind === "listed" && rg.stage && rg.category === "synths" && rg.line === null &&
    st.rows.listed[st.rows.listed.length - 1] === rg && !st.listing.categories.some((c) => c.entries.some((e) => e.id === "grain")));
  const cg = P.initialChoices(st.rows); cg.ticked.add("grain.pack");
  const rg1 = go(st, cg);
  check("rule 15: ticked, it goes as a beta, said while it waits", rg1.plan.send.length === 1 && rg1.plan.send[0].beta && rg1.plan.send[0].entry === rg.entry &&
    P.betaWhy(rg, rg1.view.get("grain.pack")) === "Still being worked on: it may misbehave." && P.betaWhy(rg, null) === "" &&
    JSON.stringify(P.changeLines(st.rows, rg1)) === JSON.stringify([{ sign: "+", text: "grain v4", mark: "beta" }]) && P.betaBarWords(rg1) === "1 beta" + BAR);
  P.pressLine(cg, row(st.rows, "drift.pack"));
  const rg2 = go(st, cg);
  check("rule 20: two betas going, one line for both", rg2.counts.betas === 2 && P.betaBarWords(rg2) === "2 betas" + BAR && P.betaBarWords(go(st, P.initialChoices(st.rows))) === "");
  const gOn = rowsOf([grain], [file("grain.pack", 37000, sha("e3"), 3)]);
  const rgo = row(gOn.rows, "grain.pack");
  const gn = P.newsRows(gOn.rows);
  check("rule 19: a stage pack on the unit with a new build: its update, its notes read at load, the row marked beta", rgo.state === P.STATE.update && P.stateWords(rgo) === "v3 on your OP-1 · v4 is out" &&
    P.updateWords(rgo).label === "update to v4 ↑" && gn.length === 1 && gn[0].beta === true && JSON.stringify(gn[0].changes.map((c) => c.version)) === "[4]" &&
    P.newsRows(gOn.rows, new Map([["grain.pack", [note(4, "2026-12-05"), note(3)]]]))[0].changes.length === 1, JSON.stringify(gn));
  // rule 21: a beta line not offered this time (its block as resolveFollowed leaves it: dropped, marked)
  const offDrift = drift({ follow: "next", dropped: true });
  const off = rowsOf([offDrift, grain], [file("drift.pack", 14400, sha("d9"), 13)], bankB);
  const ro = row(off.rows, "drift.pack");
  check("rule 21: the listing marks the pack with its branch and names nothing", off.listing.offered.get("drift").betaOff === "next" && !("beta" in off.listing.offered.get("drift")) &&
    !off.listing.problems.some((p) => p.startsWith("drift")), off.listing.problems.join(" | "));
  check("rule 21: a beta v13 on the unit while no beta is offered: on that line, kept, said plainly, no update", ro.state === P.STATE.betaOff && ro.line === "beta" && ro.unitVersion === 13 &&
    ro.betaVersion === null && !P.updateOffered(ro) && P.stateWords(ro) === "beta v13 on your OP-1" && P.stateColour(ro) === "blue" &&
    P.betaWhy(ro, null) === "Its beta isn't offered today." && !P.newsRows(off.rows).some((n) => n.key === "drift.pack"), P.stateWords(ro));
  const swo = P.betaSwitch({ entry: ro.entry, row: ro, choices: P.initialChoices(off.rows), today });
  check("rule 21: its switch: the dot on its beta, the stable side the button, why said", swo && swo.here === "beta" && swo.beta === "beta v13" && swo.press === "stable" && swo.label === "stable v12 ↓" &&
    !swo.queued && swo.title === "go back to the listed v12" && swo.tip === "tidewater's beta (branch next) isn't offered today: your OP-1 keeps beta v13 until you go back to v12." &&
    P.betaSwitch({ entry: ro.entry }) === null, JSON.stringify(swo));
  const cu = P.initialChoices(off.rows); cu.updates.add("drift.pack");
  check("rule 21: an update pressed does nothing to it", !P.planWaits(go(off, cu)) && go(off, cu).view.get("drift.pack").action === P.ACTION.keep);
  const offNew = rowsOf([offDrift], [file("drift.pack", 14400, sha("d9"), 13)], bankB, pageBase(R2));
  const co = P.initialChoices(offNew.rows); co.updates.add("base.pack");
  const rob = go(offNew, co, pageBase(R2));
  check("rule 21: a new base never moves it: the base alone goes, the pack kept and free", rob.baseComes && rob.plan.send.map((s) => s.key).join() === "base.pack" &&
    rob.view.get("drift.pack").action === P.ACTION.keep && !rob.view.get("drift.pack").locked && rob.plan.place.length === 0, JSON.stringify(rob.plan.send.map((s) => s.key)));
  const cadd = P.initialChoices(off.rows); cadd.ticked.add("grain.pack");
  const radd2 = go(off, cadd);
  check("rule 21: another send never repairs its folder's files with the stable's", radd2.plan.send.map((s) => s.key).join() === "grain.pack" && radd2.plan.place.length === 0 &&
    JSON.stringify(P.changeLines(off.rows, radd2)) === JSON.stringify([{ sign: "+", text: "grain v4", mark: "beta" }]) && P.filesWords(ro, radd2) === "", JSON.stringify(P.changeLines(off.rows, radd2)));
  const cgo = P.initialChoices(off.rows);
  P.pressLine(cgo, ro);
  const rgo2 = go(off, cgo), vgo = rgo2.view.get("drift.pack");
  check("rule 21: the owner's press on the stable side sends the stable file and its files; a second press undoes it", cgo.lines.has("drift.pack") && rgo2.plan.send.length === 1 &&
    rgo2.plan.send[0].sha256 === sha("d2") && !rgo2.plan.send[0].beta && vgo.moving && vgo.line === "stable" && rgo2.plan.place.length === 1 && rgo2.plan.place[0].sha256 === MSB_S &&
    P.stateWords(ro, vgo) === "beta v13 on your OP-1 · stable v12 queued" && P.stateColour(ro, vgo) === "ochre" && P.betaBarWords(rgo2) === "" &&
    P.betaSwitch({ entry: ro.entry, row: ro, v: vgo, choices: cgo }).title === "press again to stay on beta v13" && (P.pressLine(cgo, ro), !P.planWaits(go(off, cgo))),
    P.stateWords(ro, vgo) + " " + JSON.stringify(rgo2.plan.place));
  const byRecord = rowsFor(listingOf(N1, FIRST, [offDrift]), [unitFile("base.pack", N1, "base"), file("drift.pack", 14400, sha("d9"))], place9, pageBase(N1), [[sha("d9"), { id: "drift", version: 13 }]]);
  check("rule 21: known by its SHA-256 (the page's own record) as by its header", row(byRecord.rows, "drift.pack").state === P.STATE.betaOff && row(byRecord.rows, "drift.pack").line === "beta");
  const offLow = rowsOf([offDrift], [file("drift.pack", 14000, sha("d1"), 11)], bankS);
  const rlo = row(offLow.rows, "drift.pack");
  check("rule 21: a file at or below the stable version is the stable pack's, as before; none on the unit, no line", rlo.state === P.STATE.update && rlo.line === null &&
    P.betaSwitch({ entry: rlo.entry, row: rlo }) === null && row(rowsOf([offDrift], []).rows, "drift.pack").line === null &&
    row(rowsOf([offDrift], [file("drift.pack", 14400, sha("d9"))]).rows, "drift.pack").state === P.STATE.different);
  // the update button's words, the same as before for a stable row
  const words = (unitVersion, offerVersion, line = null) => JSON.stringify(P.updateWords({ unitVersion, offerVersion, line }));
  check("the update button's words: up, back, the list's own; on the beta line, the beta's", words(8, 9) === '{"label":"update to v9 ↑","queued":"v9 queued ↑"}' &&
    words(9, 8) === '{"label":"go back to v8 ↓","queued":"v8 queued ↓"}' && words(null, 9) === '{"label":"use the list\'s v9","queued":"v9 queued"}' &&
    words(9, 9) === '{"label":"use the list\'s v9","queued":"v9 queued"}' && words(15, 13, "beta") === '{"label":"go back to beta v13 ↓","queued":"beta v13 queued ↓"}');

  // rule 14 with rules 17, 18, 20 and 21: a change over the door's caps with betas in it (a door of 3 files and 1 removal)
  const capped = Object.assign({}, place9, { maxWaiting: 3, maxRemovals: 1 });
  const rowsAt = (extra, files, placed = [], base = pageBase(N1)) => {
    const data = listingOf(N1, FIRST, extra);
    const listing = readListing(data, OS);
    return { listing, rows: P.readRows({ listing, base, unit: { hello: capped, files, placed }, known: knownVersions(data, OS) }) };
  };
  // the unit after a go: its files less those taken off, with those sent
  const afterGo = (files, plan) => files.filter((f) => !plan.remove.includes(f.name) && !plan.send.some((s) => s.name === f.name))
    .concat(plan.send.map((s) => file(s.name, s.bytes, s.sha256)));
  const twoOff = (c) => { c.ticked.delete("wink.pack"); c.ticked.delete("yoyo.pack"); return c; };
  const AFTER = ", right after the restart";
  // pressed onto the beta line, landing in the rest (two removals on a door of one: the first go removals only)
  const capS = rowsAt([drift()], n1Unit().concat([stableOn]), bankS);
  const cps = twoOff(P.initialChoices(capS.rows));
  P.pressLine(cps, row(capS.rows, "drift.pack"));
  const rps = go(capS, cps), recS = JSON.parse(JSON.stringify(P.nextRecord(rps)));
  check("rules 14 and 17: drift pressed onto its beta, in the rest: the beta file and its files there, its line in the record, its bar line marked beta",
    rps.problems.length === 0 && rps.plan.send.length === 0 && rps.plan.remove.length === 1 && rps.goes === 2 && rps.view.get("drift.pack").next &&
    rps.plan.next.send.length === 1 && rps.plan.next.send[0].sha256 === sha("d3") && rps.plan.next.send[0].beta && rps.plan.next.place.length === 1 && rps.plan.next.place[0].sha256 === MSB_B &&
    JSON.stringify(recS.lines) === JSON.stringify({ drift: "beta" }) && recS.update.join() === "drift" &&
    JSON.stringify(P.changeLines(capS.rows, rps).find((l) => l.mark)) === JSON.stringify({ sign: "↑", text: "drift v13", mark: "beta", after: AFTER }) && P.betaBarWords(rps) === "1 beta" + BAR,
    JSON.stringify(recS) + " " + JSON.stringify(P.changeLines(capS.rows, rps)));
  const backS = rowsAt([drift()], afterGo(n1Unit().concat([stableOn]), rps.plan), bankS);
  const cbS = P.nextChoices(backS.rows, recS), rbS = go(backS, cbS);
  check("rules 14 and 17: the later go presses its switch again and sends the beta file with its files, the other removal with it",
    row(backS.rows, "drift.pack").line === "stable" && cbS.lines.has("drift.pack") && rbS.problems.length === 0 && !P.nextWaits(rbS.plan.next) &&
    rbS.plan.send.length === 1 && rbS.plan.send[0].sha256 === sha("d3") && rbS.plan.send[0].beta && rbS.plan.send[0].kind === P.ACTION.update &&
    rbS.plan.place.length === 1 && rbS.plan.place[0].sha256 === MSB_B && rbS.plan.remove.join() === recS.remove.join(), JSON.stringify(rbS.plan.send.map((s) => s.sha256)));
  const bare = Object.assign({}, recS);
  delete bare.lines;
  check("rule 17: without the record's lines the press would be lost (the stable file is on: nothing for drift)", !go(backS, P.nextChoices(backS.rows, bare)).plan.send.some((s) => s.key === "drift.pack"));
  // added on the beta line by the beta side's press, landing in the rest
  const capA = rowsAt([drift()], n1Unit());
  const cpa = twoOff(P.initialChoices(capA.rows));
  P.pressLine(cpa, row(capA.rows, "drift.pack"));
  const rpa = go(capA, cpa), recA = JSON.parse(JSON.stringify(P.nextRecord(rpa)));
  check("rules 14 and 17: drift added on its beta line, in the rest: the record names it added, on the beta line",
    rpa.plan.send.length === 0 && rpa.plan.next.send.length === 1 && rpa.plan.next.send[0].kind === P.ACTION.add && rpa.plan.next.send[0].sha256 === sha("d3") &&
    recA.add.join() === "drift" && JSON.stringify(recA.lines) === JSON.stringify({ drift: "beta" }) &&
    JSON.stringify(P.changeLines(capA.rows, rpa).find((l) => l.mark)) === JSON.stringify({ sign: "+", text: "drift v13", mark: "beta", after: AFTER }), JSON.stringify(recA));
  const backA = rowsAt([drift()], afterGo(n1Unit(), rpa.plan));
  const rbA = go(backA, P.nextChoices(backA.rows, recA));
  check("rules 14 and 17: the later go adds it on the beta line, the beta's files with it", rbA.problems.length === 0 && rbA.plan.send.length === 1 &&
    rbA.plan.send[0].kind === P.ACTION.add && rbA.plan.send[0].sha256 === sha("d3") && rbA.plan.send[0].beta && rbA.view.get("drift.pack").line === "beta" &&
    rbA.plan.place.length === 1 && rbA.plan.place[0].sha256 === MSB_B, JSON.stringify(rbA.plan.send.map((s) => s.sha256)));
  // the line it stays on: a stable add in the rest stays stable; a line not offered after the restart: not added at all
  const cpst = twoOff(P.initialChoices(capA.rows)); cpst.ticked.add("drift.pack");
  const rst = go(capA, cpst), recSt = P.nextRecord(rst);
  const backNone = rowsAt([drift(null)], afterGo(n1Unit(), rpa.plan));
  check("rule 17: added on the stable line in the rest, the later go adds the stable file; a beta line gone by then adds nothing in its place",
    JSON.stringify(recSt.lines) === JSON.stringify({ drift: "stable" }) && go(backA, P.nextChoices(backA.rows, recSt)).plan.send[0].sha256 === sha("d2") &&
    !go(backNone, P.nextChoices(backNone.rows, recA)).plan.send.some((s) => s.key === "drift.pack"));
  // rule 21: a beta not offered, untouched by every go (a new base and a stage pack in the rest)
  const offFiles = n1Unit().concat([file("drift.pack", 14400, sha("d9"), 13)]);
  const capO = rowsAt([offDrift, grain], offFiles, bankB, pageBase(R2));
  const cpo = twoOff(P.initialChoices(capO.rows)); cpo.ticked.add("grain.pack"); cpo.updates.add("base.pack");
  const rpo = go(capO, cpo, pageBase(R2)), recO = JSON.parse(JSON.stringify(P.nextRecord(rpo)));
  const touches = (r) => [...r.plan.send, ...r.plan.next.send].some((s) => s.key === "drift.pack") || [...r.plan.remove, ...r.plan.next.remove].includes("drift.pack") ||
    [...r.plan.place, ...r.plan.next.place].some((p) => p.id === "drift");
  const backO = rowsAt([offDrift, grain], afterGo(offFiles, rpo.plan), bankB, pageBase(R2));
  const rbO = go(backO, P.nextChoices(backO.rows, recO), pageBase(R2));
  check("rule 21: a beta not offered is moved by no go: the base and grain in the rest, drift kept in both goes and still its beta after the restart",
    row(capO.rows, "drift.pack").state === P.STATE.betaOff && rpo.goes === 2 && rpo.plan.next.send.some((s) => s.kind === "base") && !touches(rpo) && rpo.view.get("drift.pack").action === P.ACTION.keep &&
    !("lines" in recO) && row(backO.rows, "drift.pack").state === P.STATE.betaOff && rbO.baseComes && rbO.plan.send.some((s) => s.key === "grain.pack") && !touches(rbO) &&
    rbO.view.get("drift.pack").action === P.ACTION.keep, JSON.stringify(recO));
  // rule 18 with rule 14: a beta line's files count with the pack in a go
  const two = lineOf({ files: [{ path: "drift.msb", to: "drift/drift.msb", sha256: MSB_B, bytes: 2000, kept }, { path: "more.msb", to: "drift/more.msb", sha256: sha("b2"), bytes: 10, kept }] });
  const capF = rowsAt([drift(two), grain], n1Unit().concat([stableOn]), bankS);
  const cpf = P.initialChoices(capF.rows); cpf.ticked.add("grain.pack");
  P.pressLine(cpf, row(capF.rows, "drift.pack"));
  const rpf = go(capF, cpf);
  check("rules 14 and 18: drift's beta and its beta line's two files fill a door of 3, grain waits for the next go",
    rpf.plan.send.map((s) => s.key).join() === "drift.pack" && rpf.plan.place.length === 2 && rpf.plan.place.every((p) => p.id === "drift" && p.entry === row(capF.rows, "drift.pack").entry.beta) &&
    rpf.plan.next.send.map((s) => s.key).join() === "grain.pack" && P.betaBarWords(rpf) === "2 betas" + BAR, JSON.stringify(rpf.plan.next.send.map((s) => s.key)));
}

// ---------- 11. rule 22: the files the page reads on the unit, and those a file's own header settles (made-up units) ----------

{
  const sha = (c) => c.repeat(32), kept = new Uint8Array(1), OS_ID = 0x1AEB34D1, OTHER_OS = 0xD67577F9;
  // a stable pack with a beta line taken at load (rule 16), and a pack with a new name (rule 13), as sections 8 and 10 make them
  const beta = { id: "drift", author: "tidewater", status: "listed", categories: ["modulation"], description: "a slow wander", repository: "https://github.com/tidewater/drift",
    firmware: OS, needs: ["base"], folders: [], follow: "next", path: "drift.pack", version: 13, sha256: sha("d3"), bytes: 14500, places: 1, followed: true, kept, notes: [] };
  const drift = { id: "drift", author: "tidewater", status: "listed", categories: ["modulation"], description: "a slow wander", repository: "https://github.com/tidewater/drift",
    commit: LATER, path: "drift.pack", sha256: sha("d2"), bytes: 14336, version: 12, firmware: OS, places: 1, needs: ["base"], folders: [], beta };
  const old = { id: "old name", author: "someone", status: "retired", categories: ["tools"], description: "made up: the old name", path: "old name.pack", sha256: sha("e1"), bytes: 3000, version: 1, firmware: OS, places: 0, needs: [], folders: [] };
  const renamed = { id: "new name", formerly: "old name", author: "someone", status: "listed", categories: ["tools"], description: "made up: the new name", repository: "https://github.com/someone/renamed", commit: LATER,
    path: "new name.pack", sha256: sha("e2"), bytes: 3100, version: 2, firmware: OS, places: 0, needs: [], folders: [] };
  const data = listingOf(N1, FIRST, [drift, old, renamed]);
  const listing = readListing(data, OS), known = knownVersions(data, OS), base = pageBase(N1);
  const hello = { baseVersion: 17, release: "0.3", osId: OS_ID, protocol: 3, maxRemovals: 32, build: 5 };
  // an entry of user/pk as the door's list gives it, with its header [version, pack name] as a door of build 5 reads it
  const entry = (name, size, header = null, os = OS_ID) => Object.assign({ name, size, isPack: true, sizeUnknown: false, nameCut: false },
    header ? { headerRead: true, version: header[0], packName: header[1], osId: os } : { headerRead: false, version: null, packName: null, osId: null });
  const entries = () => [
    entry("base.pack", N1.base.bytes, [17, "base"]),                 // the page's own base
    entry("lfo.pack", N1.lfo.bytes, [8, "lfo"]),                     // a listed pack's file
    entry("drift.pack", 14500, [13, "drift"]),                       // a beta line's file
    entry("fx train.pack", 400000, [9, "fx train"]),                 // an older version than the listing's v10
    entry("sidechain.pack", 104000, [7, "sidechain"]),               // the listing's v7 in another size
    entry("8 tracks.pack", N1.lfo.bytes, [8, "lfo"]),                // a listed name whose header names another pack
    entry("dub.pack", 9000, [1, "dub"]),                             // a pack the listing doesn't offer
    entry("wink.pack", N1.wink.bytes, [1, "wink"]),                  // an example: not offered either
    entry("old name.pack", 3000, [1, "old name"]),                   // rule 13's old name
    { name: "notes.txt", size: 12, isPack: false, sizeUnknown: false, nameCut: false, headerRead: false, version: null, packName: null, osId: null }];
  const list = { entries: entries() };
  const names = (xs) => xs.map((x) => x.name).sort().join(",");
  const READ = "8 tracks.pack,dub.pack,old name.pack,wink.pack";
  const fp = P.fingerprintPlan({ list, listing, base, hello, headers: true });
  check("rule 22: a file its header settles is not read; read are a listed name whose header names another pack, an unlisted pack, an example and an old name",
    names(fp.read) === READ && fp.reused.length === 0, names(fp.read));
  check("rule 22: settled and assumed: base.pack, a listed pack and a beta line, each with the page's file's SHA-256; an older version and another size assume none",
    JSON.stringify(fp.assumed) === JSON.stringify([{ name: "base.pack", sha256: N1.base.sha256 }, { name: "lfo.pack", sha256: N1.lfo.sha256 }, { name: "drift.pack", sha256: sha("d3") }]), JSON.stringify(fp.assumed));
  // what the door answers for the files read, and the unit's files with the assumed ones
  const hashes = [{ name: "8 tracks.pack", size: N1.lfo.bytes, sha256: N1.lfo.sha256.toUpperCase() }, { name: "dub.pack", size: 9000, sha256: sha("aa") },
    { name: "wink.pack", size: N1.wink.bytes, sha256: N1.wink.sha256 }, { name: "old name.pack", size: 3000, sha256: sha("e1") }];
  const files = P.unitFiles(list, hashes, fp.assumed);
  const file = (name) => files.find((x) => x.name === name);
  check("rule 22: the unit's files say which SHA-256 is assumed; a settled file with no match has none",
    ["base.pack", "lfo.pack", "drift.pack"].every((n) => file(n).shaAssumed) && file("lfo.pack").sha256 === N1.lfo.sha256 && file("drift.pack").sha256 === sha("d3") &&
    !file("dub.pack").shaAssumed && file("dub.pack").sha256 === sha("aa") && file("8 tracks.pack").sha256 === N1.lfo.sha256 && !file("8 tracks.pack").shaAssumed &&
    ["fx train.pack", "sidechain.pack"].every((n) => file(n).sha256 === null && !file(n).shaAssumed) && !file("notes.txt").shaAssumed && file("notes.txt").sha256 === null);
  check("rule 22: unitFiles with no assumed ones, as before", P.unitFiles(list, hashes).every((f) => !f.shaAssumed && (f.sha256 === null || hashes.some((h) => h.name === f.name))));
  const rows = P.readRows({ listing, base, unit: { hello, files }, known });
  const lfoRow = row(rows, "lfo.pack"), driftRow = row(rows, "drift.pack"), fxRow = row(rows, "fx train.pack"), sideRow = row(rows, "sidechain.pack");
  check("rule 22: an assumed match is on, the base and a listed pack", rows.base.state === P.STATE.on && lfoRow.state === P.STATE.on && lfoRow.unitVersion === 8);
  check("rule 22: an assumed beta line's file: on, on the beta line", driftRow.state === P.STATE.on && driftRow.line === "beta" && driftRow.unitVersion === 13 && driftRow.offerVersion === 13);
  check("rule 22: an older version, settled and not read: an update, by its header", fxRow.state === P.STATE.update && fxRow.unitVersion === 9 && fxRow.offerVersion === 10);
  check("rule 22: the listing's version in another size, settled and not read: a different file", sideRow.state === P.STATE.different && sideRow.unitVersion === 7);
  check("rule 22: the old name read: shown as the old name of the new pack", row(rows, "old name.pack").formerOf === "new name");
  // every row as it was when the page read every file: the settled ones' fingerprints the page's files', or unknown ones
  const all = hashes.concat([{ name: "base.pack", sha256: N1.base.sha256 }, { name: "lfo.pack", sha256: N1.lfo.sha256 }, { name: "drift.pack", sha256: sha("d3") },
    { name: "fx train.pack", sha256: sha("f1") }, { name: "sidechain.pack", sha256: sha("f2") }]);
  const before = P.readRows({ listing, base, unit: { hello, files: P.unitFiles(list, all) }, known });
  const same = [before.base, ...before.listed, ...before.others].every((r) => { const n = row(rows, r.key); return n && n.state === r.state && n.unitVersion === r.unitVersion && n.line === r.line; });
  check("rule 22: every row's state, version and line as when every file is read", same && rows.listed.length === before.listed.length && rows.others.length === before.others.length);
  // a base.pack older than the page's: settled, not read, an update; and rule 3 then moves the older settled file
  const fp2 = P.fingerprintPlan({ list, listing, base: pageBase(R2), hello, headers: true });
  const rows2 = P.readRows({ listing, base: pageBase(R2), unit: { hello, files: P.unitFiles(list, hashes, fp2.assumed) }, known });
  check("rule 22: a base.pack older than the page's: settled, not read, nothing assumed, an update", names(fp2.read) === READ && names(fp2.assumed) === "drift.pack,lfo.pack" &&
    rows2.base.state === P.STATE.update && rows2.base.unit.sha256 === null);
  const c3 = P.initialChoices(rows2); c3.updates.add("base.pack");
  const r3 = P.resolve(rows2, c3, listing, pageBase(R2));
  check("rule 22 with rule 3: a new base brings the older settled file to the listing's, as when it was read", r3.baseComes && r3.plan.send.some((s) => s.key === "fx train.pack") &&
    !r3.plan.send.some((s) => s.key === "lfo.pack"), JSON.stringify(r3.plan.send.map((s) => s.key)));
  // the same plan as from every file read: what is sent, taken off, placed, moved by the new base, left for a later go
  const planOf = (r) => JSON.stringify({ send: r.plan.send.map((s) => [s.key, s.kind, s.version, s.sha256]), remove: r.plan.remove, place: r.plan.place.map((p) => p.to),
    moves: [...r.view].filter(([, v]) => v.why === "comes with the new base").map(([k, v]) => [k, v.locked, v.action]).sort(), next: r.plan.next.send.map((s) => s.key), problems: r.problems });
  const before2 = P.readRows({ listing, base: pageBase(R2), unit: { hello, files: P.unitFiles(list, all) }, known });
  const cb = P.initialChoices(before2); cb.updates.add("base.pack");
  const rb3 = P.resolve(before2, cb, listing, pageBase(R2));
  check("rule 22 with rule 3: the base update's plan from the settled rows is the plan from every file read", planOf(r3) === planOf(rb3) && JSON.parse(planOf(r3)).moves.length > 0, planOf(r3) + " | " + planOf(rb3));
  const cu = P.initialChoices(rows), cub = P.initialChoices(before);
  cu.updates.add("fx train.pack"); cub.updates.add("fx train.pack");
  check("rule 22: the older settled file's own update: the plan from every file read", planOf(P.resolve(rows, cu, listing, base)) === planOf(P.resolve(before, cub, listing, base)) &&
    P.resolve(rows, cu, listing, base).plan.send.map((s) => s.key).join() === "fx train.pack");
  // fingerprinted: a door without headers, a header not read, another firmware, a unit with no firmware said
  const noHeaders = P.fingerprintPlan({ list, listing, base, hello, headers: false });
  check("rule 22: a door that gives no header: every pack file read", noHeaders.read.length === 9 && noHeaders.assumed.length === 0);
  const unread = { entries: entries().map((e) => (e.name === "lfo.pack" ? entry("lfo.pack", N1.lfo.bytes) : e)) };
  check("rule 22: a header not read: the file read", names(P.fingerprintPlan({ list: unread, listing, base, hello, headers: true }).read) === "8 tracks.pack,dub.pack,lfo.pack,old name.pack,wink.pack");
  const other = { entries: entries().map((e) => (e.name === "lfo.pack" ? entry("lfo.pack", N1.lfo.bytes, [8, "lfo"], OTHER_OS) : e.name === "base.pack" ? entry("base.pack", N1.base.bytes, [17, "base"], OTHER_OS) : e)) };
  const fo = P.fingerprintPlan({ list: other, listing, base, hello, headers: true });
  check("rule 22: a header of another firmware: the file read", names(fo.read) === "8 tracks.pack,base.pack,dub.pack,lfo.pack,old name.pack,wink.pack" && names(fo.assumed) === "drift.pack", names(fo.read));
  check("rule 22: a unit whose firmware isn't said: every pack file read", P.fingerprintPlan({ list, listing, base, hello: { baseVersion: 17 }, headers: true }).read.length === 9);
  const notBase = { entries: entries().map((e) => (e.name === "base.pack" ? entry("base.pack", N1.base.bytes, [17, "mine"]) : e)) };
  check("rule 22: a base.pack whose header names another pack: read", names(P.fingerprintPlan({ list: notBase, listing, base, hello, headers: true }).read).startsWith("8 tracks.pack,base.pack,"));
  check("rule 22: no listing and no page base: only base.pack settled, and nothing assumed", (() => { const x = P.fingerprintPlan({ list, listing: null, base: null, hello, headers: true });
    return x.read.length === 8 && !x.read.some((e) => e.name === "base.pack") && x.assumed.length === 0; })());
  // reuse: a fingerprint read before, taken again for the same name and size, settled or not; never an assumed one
  const reuse = [{ name: "dub.pack", size: 9000, sha256: sha("aa") }, { name: "wink.pack", size: 1, sha256: N1.wink.sha256 }, { name: "old name.pack", size: 3000, error: "unreadable" },
    { name: "fx train.pack", size: 400000, sha256: sha("f1") }, { name: "8 tracks.pack", size: N1.lfo.bytes, sha256: N1.lfo.sha256, shaAssumed: true }];
  const fr = P.fingerprintPlan({ list, listing, base, hello, headers: true, reuse });
  check("rule 22: a fingerprint read before is taken again for the same name and size, not for another size, an error or an assumed one",
    names(fr.read) === "8 tracks.pack,old name.pack,wink.pack" && JSON.stringify(fr.reused) === JSON.stringify([{ name: "fx train.pack", size: 400000, sha256: sha("f1") }, { name: "dub.pack", size: 9000, sha256: sha("aa") }]), names(fr.read) + JSON.stringify(fr.reused));
  const fxAgain = P.unitFiles(list, fr.reused, fr.assumed).find((f) => f.name === "fx train.pack");
  check("rule 22: a settled file read before keeps that fingerprint, as read", fxAgain.sha256 === sha("f1") && !fxAgain.shaAssumed && names(fr.assumed) === "base.pack,drift.pack,lfo.pack");
  // after "nothing changed": the files read last time, as the page passes them, are none read again
  const last = files.filter((f) => f.sha256 && !f.shaAssumed).map((f) => ({ name: f.name, size: f.size, sha256: f.sha256 }));
  const again = P.fingerprintPlan({ list, listing, base, hello, headers: true, reuse: last.concat(files.filter((f) => f.shaAssumed)) });
  check("rule 22: read again with the files read last time: nothing read, the assumed ones assumed again", again.read.length === 0 && names(again.reused) === READ && names(again.assumed) === "base.pack,drift.pack,lfo.pack");
  // rule 8: a picked file is the same as the unit's only by a fingerprint read
  const pickLfo = { name: "lfo", file: "lfo.pack", version: 8, needs: ["base"], level: null, size: N1.lfo.bytes, sha256: N1.lfo.sha256, data: new Uint8Array(N1.lfo.bytes), from: "lfo.pack" };
  const rp = P.resolve(rows, P.initialChoices(rows), listing, base, [pickLfo]);
  const rb = P.resolve(before, P.initialChoices(before), listing, base, [pickLfo]);
  check("rule 22 with rule 8: the listed file picked on the computer goes on over an assumed one, and not over one read as the same",
    !rp.placed.get(pickLfo).same && rp.plan.send.some((s) => s.key === "lfo.pack" && s.kind === P.ACTION.picked) && rb.placed.get(pickLfo).same && !rb.plan.send.some((s) => s.key === "lfo.pack"));
  // rule 8 with rule 22: a maker's test build lfo v9 (the listing's v8) on the unit, settled with no SHA-256, picked again
  const BUILD = sha("77");
  const test = { name: "lfo", file: "lfo.pack", version: 9, needs: ["base"], level: null, size: 5000, sha256: BUILD, data: new Uint8Array(5000), from: "lfo-build.pack" };
  const testList = { entries: entries().map((e) => (e.name === "lfo.pack" ? entry("lfo.pack", 5000, [9, "lfo"]) : e)) };
  const tp = P.fingerprintPlan({ list: testList, listing, base, hello, headers: true, picked: [test] });
  check("rule 22 with rule 8: the unit's settled file a picked file of its size takes the place of is read", names(tp.read) === "8 tracks.pack,dub.pack,lfo.pack,old name.pack,wink.pack" && !names(tp.assumed).includes("lfo.pack"), names(tp.read));
  const tpOther = P.fingerprintPlan({ list: testList, listing, base, hello, headers: true, picked: [Object.assign({}, test, { size: 5001 })] });
  const byHeader = P.fingerprintPlan({ list: testList, listing, base, hello, headers: true, picked: [Object.assign({}, test, { file: "Lfo Test.pack" })] });
  check("rule 22 with rule 8: a picked file of another size: the settled file not read; one whose pack the header names, any capitals: read",
    names(tpOther.read) === READ && names(byHeader.read).includes("lfo.pack") && names(P.fingerprintPlan({ list: testList, listing, base, hello, headers: true, picked: [Object.assign({}, test, { name: "LFO", file: "x.pack" })] }).read).includes("lfo.pack"));
  check("rule 22 with rule 8: a read fingerprint reused is not read again for a picked file", !P.fingerprintPlan({ list: testList, listing, base, hello, headers: true, picked: [test],
    reuse: [{ name: "lfo.pack", size: 5000, sha256: BUILD }] }).read.some((e) => e.name === "lfo.pack"));
  const tHashes = hashes.concat([{ name: "lfo.pack", size: 5000, sha256: BUILD }]);
  const tRows = P.readRows({ listing, base, unit: { hello, files: P.unitFiles(testList, tHashes, tp.assumed) }, known });
  const tr = P.resolve(tRows, P.initialChoices(tRows), listing, base, [test]);
  check("rule 22 with rule 8: once read, the very same file: nothing sent", tr.placed.get(test).same && tr.plan.send.length === 0 && tr.view.get("lfo.pack").action === P.ACTION.keep);
  // picked once the unit was read: the settled file is read then (pickedToRead), its answer put in (filesWithHashes)
  const settled = P.unitFiles(testList, hashes, P.fingerprintPlan({ list: testList, listing, base, hello, headers: true }).assumed);
  const sRows = P.readRows({ listing, base, unit: { hello, files: settled }, known });
  const sr = P.resolve(sRows, P.initialChoices(sRows), listing, base, [test]);
  check("rule 22 with rule 8: picked after the reading, unread, the file would go again", !sr.placed.get(test).same && sr.plan.send.length === 1 && row(sRows, "lfo.pack").unit.sha256 === null);
  check("pickedToRead: the settled file of the picked size, and an assumed one; not one read, nor one of another size",
    P.pickedToRead(settled, [test]).join() === "lfo.pack" && P.pickedToRead(files, [pickLfo]).join() === "lfo.pack" && P.pickedToRead(before.base ? P.unitFiles(list, all) : [], [pickLfo]).length === 0 &&
    P.pickedToRead(settled, [Object.assign({}, test, { size: 5001 })]).length === 0 && P.pickedToRead(settled, []).length === 0 && P.pickedToRead(settled, [Object.assign({}, test, { file: "base.pack", name: "base", size: N1.base.bytes })]).length === 0);
  const now = P.filesWithHashes(settled, [{ name: "lfo.pack", size: 5000, sha256: BUILD.toUpperCase() }, { name: "dub.pack", size: 1, sha256: sha("ab") }, { name: "fx train.pack", error: "unreadable" }]);
  const nRows = P.readRows({ listing, base, unit: { hello, files: now }, known });
  const nr = P.resolve(nRows, P.initialChoices(nRows), listing, base, [test]);
  check("filesWithHashes: the answer read put in as read; another size or an error leaves the file as it was",
    now.find((f) => f.name === "lfo.pack").sha256 === BUILD && !now.find((f) => f.name === "lfo.pack").shaAssumed && now.find((f) => f.name === "dub.pack").sha256 === sha("aa") &&
    now.find((f) => f.name === "fx train.pack").sha256 === null && !now.find((f) => f.name === "fx train.pack").hashError && P.pickedToRead(now, [test]).length === 0);
  check("rule 22 with rule 8: read once picked, the very same file: nothing sent, the rows' keys as before", nr.placed.get(test).same && nr.plan.send.length === 0 &&
    JSON.stringify(nRows.listed.map((r) => r.key)) === JSON.stringify(sRows.listed.map((r) => r.key)));
  // a pack still being worked on (rule 15): settled and assumed as any listed pack
  const grain = { id: "grain", author: "hollowpine", status: "listed", stage: "beta", categories: ["synths"], description: "granular", repository: "https://github.com/hollowpine/grain",
    follow: "beta", path: "grain.pack", sha256: sha("e4"), bytes: 38000, version: 4, firmware: OS, places: 1, needs: ["base"], folders: [], followed: true, kept, notes: [] };
  const gData = listingOf(N1, FIRST, [grain]), gListing = readListing(gData, OS);
  const gList = { entries: [entry("base.pack", N1.base.bytes, [17, "base"]), entry("grain.pack", 38000, [4, "grain"])] };
  const gp = P.fingerprintPlan({ list: gList, listing: gListing, base, hello, headers: true });
  const gRows = P.readRows({ listing: gListing, base, unit: { hello, files: P.unitFiles(gList, [], gp.assumed) }, known: knownVersions(gData, OS) });
  check("rule 22: a staged pack's file: settled and assumed, on", gListing.staged.some((e) => e.id === "grain") && gp.read.length === 0 && JSON.stringify(gp.assumed.map((a) => [a.name, a.sha256])) === JSON.stringify([["base.pack", N1.base.sha256], ["grain.pack", sha("e4")]]) &&
    row(gRows, "grain.pack").state === P.STATE.on && row(gRows, "grain.pack").stage);
  // after a change that went nowhere: the fingerprints taken again only when the unit's folder is as the page read it
  const ended = (outcome, more = {}) => ({ stage: "ended", words: "", apply: Object.assign({ asked: true, refused: null, outcome }, more) });
  check("untouchedAfter: T2, the minute, the page's cancel", P.untouchedAfter(ended(2)) && P.untouchedAfter(ended(3)) && P.untouchedAfter(ended(4)));
  check("untouchedAfter: not the page's own refusals, a failed send or check, the unit's refusal, a request not taken, other outcomes, a restart",
    ![{ stage: "refused", words: "lfo.pack isn't on your OP-1 any more. Connect again to read it afresh." }, { stage: "same" }, { stage: "waiting" }, { stage: "remove" }, { stage: "stopped" },
      { stage: "send" }, { stage: "restarting" }, { stage: "check" }, { stage: "applied", apply: { asked: true, outcome: 1 } }, { stage: "refused by the unit", apply: { asked: false, refused: { words: "" }, outcome: null } },
      ended(0, { asked: false, notTaken: true }), ended(5), ended(6), ended(7), ended(8), ended(9), ended(10), null].some((o) => P.untouchedAfter(o)));
}

// ---------- 12. rule 23: the packs' notes files for the unit (made-up bases 84 and 85, made-up units) ----------

{
  const sha = (b) => b.repeat(32);
  // made-up bases: the page's of version 84 or 85, and the unit's own file of either, by the version its hello says
  const page84 = { sha256: sha("84"), size: 130000, version: 84, release: "0.55" }, page85 = { sha256: sha("85"), size: 131000, version: 85, release: "0.56" };
  const hello = (v) => ({ baseVersion: v, release: v === 85 ? "0.56" : "0.55", canPlace: true, protocol: 3, build: 10, maxWaiting: 128, maxRemovals: 128 });
  const unitBase = (page) => ({ name: "base.pack", size: page.size, sha256: page.sha256, isPack: true });
  const data = listingOf(R2, LATER);
  // each pack file with the name its header gives, as a door of build 9 or later lists it
  const named = (f, name) => Object.assign(f, { headerName: name });
  const unitOf = (page, more) => [unitBase(page), named(unitFile("8 tracks.pack", R2, "8 tracks"), "8 tracks"), named(unitFile("lfo.pack", N1, "lfo"), "lfo"),
    named({ name: "dub.pack", size: 9000, sha256: sha("aa"), isPack: true }, "dub"), ...more];
  const paths = (list) => (list || []).map((n) => n.path).join(",");

  // a change of packs under base 85: the packs it adds or updates carry their notes, the others none
  {
    const { listing, rows } = rowsFor(data, unitOf(page85, []), hello(85), page85);
    const c = P.initialChoices(rows);
    c.ticked.add("fx train.pack");
    const r = P.resolve(rows, c, listing, page85);
    check("rule 23: base 85 on the unit, fx train added: its notes ride, no other's", paths(r.plan.notes) === "manuals/fx train.ofn" && r.counts.notes === 1 && r.plan.notes[0].id === "fx train" && r.plan.notes[0].entry.id === "fx train",
      paths(r.plan.notes));
    c.updates.add("lfo.pack");
    const r2 = P.resolve(rows, c, listing, page85);
    check("rule 23: an update carries its notes too", r2.plan.notes.map((n) => n.path).sort().join() === "manuals/fx train.ofn,manuals/lfo.ofn" && r2.counts.notes === 2, paths(r2.plan.notes));
    // a pack taken off gets none
    const off = P.initialChoices(rows);
    off.ticked.delete("8 tracks.pack");
    off.ticked.add("fx train.pack");
    const r5 = P.resolve(rows, off, listing, page85);
    check("rule 23: a pack that comes off gets none", paths(r5.plan.notes) === "manuals/fx train.ofn" && r5.plan.remove.includes("8 tracks.pack"));
    const r3 = P.resolve(rows, P.initialChoices(rows), listing, page85);
    check("rule 23: nothing changed, nothing rides", !P.planWaits(r3) && r3.plan.notes.length === 0 && r3.counts.notes === 0);
    // a file picked on the computer: the listing doesn't know its file, so it brings none
    const pick = { file: "fx train.pack", name: "fx train", version: 12, size: 5000, sha256: sha("cd"), needs: ["base"], data: new Uint8Array(5000) };
    const r4 = P.resolve(rows, P.initialChoices(rows), listing, page85, [pick]);
    check("rule 23: a picked file brings no notes", r4.plan.send.length === 1 && r4.plan.notes.length === 0);
    check("rule 23: the quiet check goes through the listed packs on the unit (not dub)", paths(P.notesOnUnit(rows)) === "manuals/8 tracks.ofn,manuals/lfo.ofn" &&
      P.notesLeftOutWords("lfo") === "no manual sent for lfo: it could not be read", paths(P.notesOnUnit(rows)));
  }

  // a notes file as a part of its pack's update: the quiet check's verdicts (made-up), held by readRows
  {
    const said = (pairs) => ({ notesSaid: new Map(pairs) });
    // lfo's file on the unit known as its v8 (made up): a version update out
    const at = (v, pairs, h = hello(v), page = v === 85 ? page85 : page84) => rowsFor(data, unitOf(page, []), h, page, [[N1.lfo.sha256, { id: "lfo", version: 8 }]], said(pairs));
    const none = at(85, []);
    const t8 = (rows) => row(rows, "8 tracks.pack");
    check("rule 23: 8 tracks' file is the listing's, lfo's is behind (the made-up unit)", t8(none.rows).state === P.STATE.on && row(none.rows, "lfo.pack").state === P.STATE.update);
    check("rule 23: no verdict yet: no notes update (missing is known only once the quiet check has said so)", !P.updateOffered(t8(none.rows)) && !P.notesUpdate(t8(none.rows)) &&
      P.newsRows(none.rows).every((n) => n.key !== "8 tracks.pack"));
    const differ = at(85, [["manuals/8 tracks.ofn", "differ"]]);
    const r8 = t8(differ.rows);
    check("rule 23: notes found missing or another: an update, on its tile as any pack's", r8.notesDue && P.updateOffered(r8) && P.notesUpdate(r8) && P.stateColour(r8, null) === "ochre" &&
      JSON.stringify(P.updateWords(r8)) === JSON.stringify({ label: "update ↑", queued: "queued ↑" }));
    const same = at(85, [["manuals/8 tracks.ofn", "same"]]);
    check("rule 23: notes the same: no update", !P.updateOffered(t8(same.rows)) && !P.notesUpdate(t8(same.rows)));
    // its row in what's new, and the head line's count
    const news = P.newsRows(differ.rows);
    const n8 = news.find((n) => n.key === "8 tracks.pack");
    const entry8 = differ.listing.offered.get("8 tracks");
    check("rule 23: what's new: \"manual\" where a version's change shows, and its one line", !!n8 && n8.notesOnly && n8.words === "manual" && n8.changes.length === 0 &&
      n8.line === (unitManualPathOf(entry8) ? "Its description and manual, to read on your OP-1 itself." : "Its description, to read on your OP-1 itself.") &&
      P.NOTES_NEWS_LINE.manual === "Its description and manual, to read on your OP-1 itself." && P.NOTES_NEWS_LINE.facts === "Its description, to read on your OP-1 itself.", JSON.stringify(n8));
    check("rule 23: what's new's words count a notes update as an update", P.newsWords(news) === "2 packs have updates out" && P.newsWords([n8]) === "1 pack has an update out", P.newsWords(news));
    // pressed: the change is its notes file alone
    const c = P.initialChoices(differ.rows);
    c.updates.add("8 tracks.pack");
    const r = P.resolve(differ.rows, c, differ.listing, page85);
    check("rule 23: a notes update's plan is that file alone: no pack file, the unit asks as for any change", r.plan.send.length === 0 && r.plan.remove.length === 0 && r.plan.place.length === 0 &&
      paths(r.plan.notes) === "manuals/8 tracks.ofn" && r.plan.notes[0].alone === true && !r.plan.notes[0].fromFile && P.planWaits(r) && r.view.get("8 tracks.pack").notesOnly === true &&
      JSON.stringify(P.changeLines(differ.rows, r)) === JSON.stringify([{ sign: "↑", text: "8 tracks manual" }]), JSON.stringify(r.plan.notes));
    const sending = P.notesAtSending(r.plan.notes, { canPlace: true, sent: [] });
    check("rule 23: sent, it needs no pack file of the change", paths(sending.items) === "manuals/8 tracks.ofn" && sending.leftOut.length === 0);
    const r0 = P.resolve(differ.rows, P.initialChoices(differ.rows), differ.listing, page85);
    check("rule 23: not pressed, nothing goes", !P.planWaits(r0) && r0.plan.notes.length === 0);
    // a new version and notes: one update carrying both
    const both = at(85, [["manuals/lfo.ofn", "differ"], ["manuals/8 tracks.ofn", "same"]]);
    const cb = P.initialChoices(both.rows);
    cb.updates.add("lfo.pack");
    const rb = P.resolve(both.rows, cb, both.listing, page85);
    check("rule 23: a pack with a new version and notes is one update carrying both", P.newsRows(both.rows).filter((n) => n.key === "lfo.pack").length === 1 && !P.notesUpdate(row(both.rows, "lfo.pack")) &&
      rb.plan.send.map((s) => s.id).join() === "lfo" && paths(rb.plan.notes) === "manuals/lfo.ofn" && rb.plan.notes[0].fromFile === true, JSON.stringify(rb.plan.notes));
    // update all: every row of what's new queued, the notes update with the version update
    const all = at(85, [["manuals/lfo.ofn", "differ"], ["manuals/8 tracks.ofn", "differ"]]);
    const ca = P.initialChoices(all.rows);
    for (const n of P.newsRows(all.rows)) ca.updates.add(n.key);
    const ra = P.resolve(all.rows, ca, all.listing, page85);
    check("rule 23: update all queues them: lfo's file and notes, 8 tracks' notes alone", ra.plan.send.map((s) => s.id).join() === "lfo" &&
      ra.plan.notes.map((n) => n.path).sort().join() === "manuals/8 tracks.ofn,manuals/lfo.ofn" && ra.view.get("8 tracks.pack").action === P.ACTION.update, paths(ra.plan.notes));
    // a door of one file a change: the first go takes 8 tracks' notes, lfo with its notes waits for the next
    const one = at(85, [["manuals/8 tracks.ofn", "differ"], ["manuals/lfo.ofn", "differ"]], Object.assign(hello(85), { maxWaiting: 1 }));
    const co = P.initialChoices(one.rows);
    co.updates.add("8 tracks.pack");
    co.updates.add("lfo.pack");
    const ro = P.resolve(one.rows, co, one.listing, page85);
    check("rule 23 with rule 14: a notes update counts as one file of a go", ro.problems.length === 0 && ro.plan.send.length === 0 && paths(ro.plan.notes) === "manuals/8 tracks.ofn" &&
      ro.plan.next.send.map((s) => s.id).join() === "lfo" && ro.goes === 2, JSON.stringify(P.nextRecord(ro)));
    // removals past the door's (a made-up door of one removal a change): the notes update waits for a later go, the
    // record keeps it as the pack's update, asked again after the restart
    const off1 = at(85, [["manuals/8 tracks.ofn", "differ"]], Object.assign(hello(85), { maxRemovals: 1 }));
    const cr = P.initialChoices(off1.rows);
    cr.updates.add("8 tracks.pack");
    cr.ticked.delete("lfo.pack");
    cr.ticked.delete("dub.pack");
    const rr = P.resolve(off1.rows, cr, off1.listing, page85);
    check("rule 23 with rule 14: a notes update in a later go, kept in the record as the pack's update", rr.plan.notes.length === 0 && paths(rr.plan.next.notes) === "manuals/8 tracks.ofn" &&
      P.nextWaits(rr.plan.next) && rr.view.get("8 tracks.pack").next === true && P.nextRecord(rr).update.includes("8 tracks") &&
      P.changeLines(off1.rows, rr).some((l) => l.text === "8 tracks manual, right after the restart"), JSON.stringify(P.nextRecord(rr)));
    // after the restart: the unit read again (lfo and dub off), the quiet check not run yet: the next go sends the notes
    const after = rowsFor(data, unitOf(page85, []).filter((f) => !["lfo.pack", "dub.pack"].includes(f.name)), Object.assign(hello(85), { maxRemovals: 1 }), page85,
      [[N1.lfo.sha256, { id: "lfo", version: 8 }]], { notesSaid: new Map() });
    const nextGo = P.resolve(after.rows, P.nextChoices(after.rows, P.nextRecord(rr)), after.listing, page85);
    check("rule 23 with rule 14: after the restart, with no check results yet, the next go builds and sends the recorded notes update",
      !P.notesUpdate(row(after.rows, "8 tracks.pack")) && paths(nextGo.plan.notes) === "manuals/8 tracks.ofn" && nextGo.plan.notes[0].alone === true && nextGo.plan.send.length === 0 && P.planWaits(nextGo),
      paths(nextGo.plan.notes));
    // sending, a notes file that can't be built (a made-up failure): left out, nothing left to send, no update again this visit
    {
      const digest = (b) => createHash("sha256").update(b).digest("hex");
      const unitNow = { hello: hello(85), files: unitOf(page85, []), notesSaid: new Map([["manuals/8 tracks.ofn", "differ"], ["manuals/lfo.ofn", "same"]]) };
      const known = knownVersions(data, OS);
      known.set(N1.lfo.sha256, { id: "lfo", version: 8 });
      const rows1 = P.readRows({ listing: differ.listing, base: page85, unit: unitNow, known });
      const c1 = P.initialChoices(rows1);
      for (const n of P.newsRows(rows1)) if (P.notesUpdate(row(rows1, n.key))) c1.updates.add(n.key);
      const r1 = P.resolve(rows1, c1, differ.listing, page85);
      const named = P.notesAtSending(r1.plan.notes, { canPlace: true, sent: [] });
      const built = await P.buildNotes(named.items, { make: async () => { throw new Error("made-up failure"); }, digest });
      const out = P.notesFailed(unitNow.notesSaid, r1.plan, [...named.leftOut, ...built.leftOut], { sent: [], place: built.files });
      const rows2 = P.readRows({ listing: differ.listing, base: page85, unit: unitNow, known });
      const c2 = P.initialChoices(rows2);
      for (const n of P.newsRows(rows2)) c2.updates.add(n.key);
      check("rule 23 when the page sends: update all with one notes update whose build fails: nothing left to send, and no notes update offered again this visit",
        r1.plan.send.length === 0 && paths(r1.plan.notes) === "manuals/8 tracks.ofn" && built.leftOut.length === 1 && out.empty && out.failed.join() === "manuals/8 tracks.ofn" &&
        !P.updateOffered(row(rows2, "8 tracks.pack")) && !P.newsRows(rows2).some((n) => n.key === "8 tracks.pack") && !P.resolve(rows2, c2, differ.listing, page85).plan.notes.some((n) => n.key === "8 tracks.pack"), JSON.stringify(out));
      // a later visit: the verdicts start afresh
      check("rule 23: a later visit tries afresh", P.notesUpdate(row(P.readRows({ listing: differ.listing, base: page85, unit: Object.assign({}, unitNow, { notesSaid: new Map([["manuals/8 tracks.ofn", "differ"]]) }), known }), "8 tracks.pack")));
      // several queued, one fails: the other goes, the failed one named and not offered again
      const unit3 = { hello: hello(85), files: unitOf(page85, []), notesSaid: new Map([["manuals/8 tracks.ofn", "differ"], ["manuals/lfo.ofn", "differ"]]) };
      const rows3 = P.readRows({ listing: differ.listing, base: page85, unit: unit3, known });
      const c3 = P.initialChoices(rows3);
      for (const n of P.newsRows(rows3)) c3.updates.add(n.key);
      const r3 = P.resolve(rows3, c3, differ.listing, page85);
      const header = (name) => { const b = new Uint8Array(96); b.set(new TextEncoder().encode("OP1FPACK"), 0); b.set(new TextEncoder().encode(name), 40); return b; };
      const sent3 = [{ id: "lfo", name: "lfo.pack", data: header("lfo") }];
      const named3 = P.notesAtSending(r3.plan.notes, { canPlace: true, sent: sent3 });
      const built3 = await P.buildNotes(named3.items, { make: async (it) => { if (it.id === "8 tracks") throw new Error("made-up failure"); return new TextEncoder().encode("OFN1 made up " + it.id); }, digest });
      const out3 = P.notesFailed(unit3.notesSaid, r3.plan, [...named3.leftOut, ...built3.leftOut], { sent: sent3, place: built3.files });
      const rows4 = P.readRows({ listing: differ.listing, base: page85, unit: unit3, known });
      check("rule 23 when the page sends: several queued, one fails: the others go, the failed one named and not offered again",
        !out3.empty && out3.failed.join() === "manuals/8 tracks.ofn" && paths(built3.files) === "manuals/lfo.ofn" && built3.leftOut.map((l) => l.id).join() === "8 tracks" &&
        !P.updateOffered(row(rows4, "8 tracks.pack")) && P.updateOffered(row(rows4, "lfo.pack")), JSON.stringify(out3));
    }
    // under base 84, or behind a door that can't place files: no notes update, whatever is said
    const at84 = at(84, [["manuals/8 tracks.ofn", "differ"]]);
    const noPlace = at(85, [["manuals/8 tracks.ofn", "differ"]], Object.assign(hello(85), { canPlace: false }));
    check("rule 23: under base 84, or a door that can't place files, no pack has a notes update", !P.updateOffered(t8(at84.rows)) && !P.updateOffered(t8(noPlace.rows)) &&
      !P.notesShown(hello(84)) && !P.notesShown(Object.assign(hello(85), { canPlace: false })) && !P.notesShown(null));
    check("rule 23: a pack the listing doesn't know has none", row(differ.rows, "dub.pack").kind === "other" && !P.updateOffered(row(differ.rows, "dub.pack")) &&
      !P.notesOnUnit(differ.rows).some((n) => n.key === "dub.pack"));
  }

  // under base 84: none
  {
    const { listing, rows } = rowsFor(data, unitOf(page84, []), hello(84), page84);
    const c = P.initialChoices(rows);
    c.ticked.add("fx train.pack");
    c.updates.add("lfo.pack");
    const r = P.resolve(rows, c, listing, page84);
    check("rule 23: base 84 on the unit and the page's 84: a change of packs carries no notes", r.plan.send.length === 2 && r.plan.notes.length === 0 && r.counts.notes === 0);
    check("rule 23: no notes under base 85, nor behind a door that can't place files", !P.notesShown(hello(84)) && !P.notesShown(Object.assign(hello(85), { canPlace: false })) && !P.notesShown(null));
  }

  // a base update from 84 to 85: the notes of every listed pack on the unit after the change, none for dub
  {
    const { listing, rows } = rowsFor(data, unitOf(page84, []), hello(84), page85);
    check("the made-up unit's base 84 has an update out to 85", P.updateOffered(rows.base));
    const c = P.initialChoices(rows);
    c.updates.add(P.BASE);
    c.ticked.add("fx train.pack");
    const r = P.resolve(rows, c, listing, page85);
    const ids = r.plan.notes.map((n) => n.id).sort().join(",");
    check("rule 23: base 84 to 85: every listed pack on the unit after the change gets its notes (moved, added, kept), dub none",
      r.baseComes && ids === "8 tracks,fx train,lfo" && r.counts.notes === 3 && !r.plan.notes.some((n) => n.id === "dub") && r.plan.notesLeft.length === 0, ids);
    // the door's caps: a made-up door of 2 files in one change. The base goes first; fx train and its notes (two files)
    // don't fit beside it and go in the second go together; 8 tracks' notes take the room left beside the base, lfo's
    // (lfo kept as it is: a file of its own) find none and are named in notesLeft, never a problem
    const small = rowsFor(data, unitOf(page84, []), Object.assign(hello(84), { maxWaiting: 2 }), page85);
    const cs = P.initialChoices(small.rows);
    cs.updates.add(P.BASE);
    cs.ticked.add("fx train.pack");
    const rs = P.resolve(small.rows, cs, small.listing, page85);
    check("rule 23 with rule 14: a notes file counts against the door's files and goes in its pack's go", rs.problems.length === 0 &&
      rs.plan.send.map((s) => s.kind).join() === "base" && paths(rs.plan.notes) === "manuals/8 tracks.ofn" && paths(rs.plan.notesLeft) === "manuals/lfo.ofn" &&
      rs.plan.next.send.map((s) => s.id).join() === "fx train" && paths(rs.plan.next.notes) === "manuals/fx train.ofn" && rs.counts.notes === 2,
      paths(rs.plan.notes) + " | " + paths(rs.plan.next.notes) + " | " + paths(rs.plan.notesLeft));
  }

  // the name on the unit is the one the pack file's header gives, kept exactly: from the unit's list for a file that
  // stays, from the bytes sent for one the change sends (made-up header names that differ from the listing's ids)
  {
    const odd = (list) => list.map((f) => (f.name === "8 tracks.pack" ? Object.assign(f, { headerName: "8_Tracks" }) : f));
    const { listing, rows } = rowsFor(data, odd(unitOf(page84, [])), hello(84), page85);
    const c = P.initialChoices(rows);
    c.updates.add(P.BASE);
    c.ticked.add("fx train.pack");
    const r = P.resolve(rows, c, listing, page85);
    check("rule 23: a pack that stays: its notes file under its header's name, an underscore and capitals kept", paths(r.plan.notes.filter((n) => n.id === "8 tracks")) === "manuals/8_Tracks.ofn",
      paths(r.plan.notes));
    const on = P.notesOnUnit(P.readRows({ listing, base: page85, unit: { hello: hello(85), files: odd(unitOf(page85, [])), placed: [] } }));
    check("rule 23: the quiet check asks for the header's name too", on.map((n) => n.path).sort().join() === "manuals/8_Tracks.ofn,manuals/lfo.ofn", on.map((n) => n.path).join());
    const noHeader = P.notesOnUnit(P.readRows({ listing, base: page85, unit: { hello: hello(85), files: unitOf(page85, []).map((f) => Object.assign(f, { headerName: null })), placed: [] } }));
    check("rule 23: a file whose header wasn't read gets no notes file (its name on the unit isn't known)", noHeader.length === 0);
    // the pack sent: its header in its bytes
    const header = (name) => { const b = new Uint8Array(96); b.set(new TextEncoder().encode("OP1FPACK"), 0); b.set(new TextEncoder().encode(name), 40); return b; };
    check("packFileName: bytes 40 to 55, kept exactly", P.packFileName(header("Fx_Train")) === "Fx_Train" && P.packFileName(header("fifteen letters")) === "fifteen letters" &&
      P.packFileName(new Uint8Array(40)) === null && P.packFileName(new Uint8Array(96)) === null);
    const tied = r.plan.notes.filter((n) => n.id === "fx train");
    const sending = P.notesAtSending(r.plan.notes, { canPlace: true, sent: [{ id: "fx train", data: header("Fx_Train") }] });
    check("rule 23 when the page sends: a pack sent names its notes file by the header of its bytes",
      tied.length === 1 && tied[0].fromFile === true && paths(sending.items.filter((n) => n.id === "fx train")) === "manuals/Fx_Train.ofn" && paths(sending.items.filter((n) => n.id === "8 tracks")) === "manuals/8_Tracks.ofn" &&
      sending.leftOut.length === 0, JSON.stringify(sending));
    const refused = P.notesAtSending(tied, { canPlace: true, sent: [{ id: "fx train", data: header("fx+train") }] });
    const missing = P.notesAtSending(tied, { canPlace: true, sent: [] });
    check("rule 23 when the page sends: a header's name the door's path rule refuses, or no pack file, gives no notes file", refused.items.length === 0 && refused.leftOut[0].id === "fx train" &&
      missing.items.length === 0 && missing.leftOut.length === 1, JSON.stringify([refused, missing]));
  }

  // a door that can't place files: no notes planned, whatever base comes, and none sent when the client says it can't
  {
    const old = Object.assign(hello(84), { canPlace: false, build: 8 });
    const { listing, rows } = rowsFor(data, unitOf(page84, []), old, page85);
    const c = P.initialChoices(rows);
    c.updates.add(P.BASE);
    c.ticked.add("fx train.pack");
    const r = P.resolve(rows, c, listing, page85);
    check("rule 23: an older door that can't place files, base 84 to 85: no notes in the plan, so the door doesn't refuse the change",
      r.plan.notes.length === 0 && r.plan.notesLeft.length === 0 && (r.plan.next.notes || []).length === 0 && r.counts.notes === 0 && r.plan.send.some((s) => s.kind === "base"), paths(r.plan.notes));
    const at85 = rowsFor(data, unitOf(page85, []), Object.assign(hello(85), { canPlace: false }), page85);
    const c85 = P.initialChoices(at85.rows);
    c85.ticked.add("fx train.pack");
    check("rule 23: base 85 behind a door that can't place: none either", P.resolve(at85.rows, c85, at85.listing, page85).plan.notes.length === 0);
    const placing = P.resolve(rowsFor(data, unitOf(page84, []), hello(84), page85).rows, c, listing, page85);
    const off = P.notesAtSending(placing.plan.notes, { canPlace: false, sent: [] });
    check("rule 23 when the page sends: the client says it can't place, every notes file is left out", placing.plan.notes.length === 3 && off.items.length === 0 && off.leftOut.length === 3);
  }

  // a pack that fills the door's files of one change by itself: it goes without its notes file, an update afterwards
  {
    const one = Object.assign(hello(85), { maxWaiting: 1 });
    const { listing, rows } = rowsFor(data, unitOf(page85, []), one, page85);
    const c = P.initialChoices(rows);
    c.ticked.add("fx train.pack");
    const r = P.resolve(rows, c, listing, page85);
    check("rule 23 with rule 14: a pack that exactly fills the door's limit goes, its notes left out (not sent for the door to refuse)",
      r.problems.length === 0 && r.plan.send.map((s) => s.id).join() === "fx train" && r.plan.notes.length === 0 && paths(r.plan.notesLeft) === "manuals/fx train.ofn" &&
      r.plan.next.send.length === 0 && (r.plan.next.notes || []).length === 0 && r.plan.send.length + r.plan.place.length + r.plan.notes.length <= 1,
      JSON.stringify({ send: r.plan.send.map((s) => s.id), notes: paths(r.plan.notes), left: paths(r.plan.notesLeft), next: r.plan.next.send.map((s) => s.id) }));
  }

  // a pack whose name makes no path the door takes: no notes, the change as it was
  {
    const odd = { id: "odd+pack", author: "someone", status: "listed", categories: ["tools"], description: "made up", repository: "https://github.com/someone/odd", commit: LATER, path: "odd.pack",
      sha256: sha("0d"), bytes: 3000, version: 1, firmware: OS, places: 1, needs: ["base"], folders: [] };
    const { listing, rows } = rowsFor(listingOf(R2, LATER, [odd]), unitOf(page85, []), hello(85), page85);
    const c = P.initialChoices(rows);
    const k = rows.listed.find((x) => x.entry.id === "odd+pack");
    if (k) c.ticked.add(k.key);
    const r = P.resolve(rows, c, listing, page85);
    check("rule 23: a name the door's path refuses gets no notes file; the pack still goes", !!k && r.plan.send.some((s) => s.id === "odd+pack") && r.plan.notes.length === 0);
  }

  // the quiet check of one pack (a made-up entry, manual, unit and record): the browser's record spares the downloads and
  // the door while nothing changed, and does not when the manual's bytes, the description or the unit's file changed
  {
    const digest = (b) => createHash("sha256").update(b).digest("hex");
    const DAY = 24 * 3600 * 1000, now = 100 * DAY;
    const entry = { id: "made up", version: 3, author: "someone", categories: ["tools"], description: "a made-up pack", status: "listed" };
    const item = { key: "made up.pack", id: "made up", name: "made up", path: "manuals/made up.ofn", entry };
    const fileOf = (e, manual) => new TextEncoder().encode("OFN1 made up " + e.description + " " + (manual ? new TextDecoder().decode(manual) : "") + " ".repeat(40000));
    const manualA = new TextEncoder().encode("# made up manual A"), manualB = new TextEncoder().encode("# made up manual B");
    // a made-up unit: its file of `bytes` (null: none), its first answer without the hash (a file past one slice)
    const doorOf = (bytes, log) => ({
      size: async (path) => { log.push("size"); return bytes ? { path, size: bytes.length, sha256: null } : { path, missing: true }; },
      whole: async (path) => { log.push("whole"); return { path, size: bytes.length, sha256: digest(bytes) }; },
    });
    const L = "base.pack@85|made up.pack@3", L2 = "base.pack@85|made up.pack@3|other.pack@1";
    const run = async ({ record = null, e = entry, manual = manualA, onUnit, at = now, fail = false, list = L }) => {
      const log = [];
      let made = 0;
      const got = await P.notesCheck(Object.assign({}, item, { entry: e }), { record, now: at, list, manual: async () => manual, letters: 1, layout: 1, digest, door: doorOf(onUnit, log),
        make: async () => { made++; if (fail) throw new Error("made-up failure"); return fileOf(e, manual); } });
      return Object.assign(got, { log: log.join(), made });
    };
    const fileA = fileOf(entry, manualA);
    // a first visit: no record. The unit asked (first answer, then the whole hash of a file of the same size), the file built
    const first = await run({ onUnit: fileA });
    check("notesCheck: a first visit: built, held to the unit's hash: the same, the record written from the door's answer", first.verdict === "same" && first.built && first.made === 1 &&
      first.log === "size,whole" && first.record.sha256 === digest(fileA) && first.record.onUnit === digest(fileA) && first.record.at === now && first.record.list === L, JSON.stringify(first));
    // the record kept, the same day, the same list of packs: nothing built, not one message to the door
    const again = await run({ record: first.record, onUnit: fileA, at: now + DAY / 2 });
    check("notesCheck: the record's mark and a record that holds: up to date, no build, not one message to the door", again.verdict === "same" && !again.built && again.made === 0 &&
      again.asked === 0 && again.log === "" && again.record === null, JSON.stringify(again));
    // the manual's bytes changed: built again, and the door asked before an update is offered
    const newManual = await run({ record: first.record, manual: manualB, onUnit: fileA, at: now + DAY / 2 });
    check("notesCheck: the manual's bytes changed: built again; the update offered only once the door has said so", newManual.verdict === "differ" && newManual.built && newManual.asked >= 1 &&
      newManual.log.startsWith("size") && newManual.record.sha256 === digest(fileOf(entry, manualB)) && newManual.record.onUnit === digest(fileA), JSON.stringify(newManual));
    // the description changed: built again
    const e2 = Object.assign({}, entry, { description: "another made-up description" });
    const newWords = await run({ record: first.record, e: e2, onUnit: fileA, at: now + DAY / 2 });
    check("notesCheck: the entry's description changed: built again, an update", newWords.verdict === "differ" && newWords.built && newWords.made === 1);
    // a record that says another file is on the unit (another browser placed the page's): the door asked, and its answer kept
    const stale = await run({ record: Object.assign({}, first.record, { onUnit: sha("ee") }), onUnit: fileA, at: now + DAY / 2 });
    check("notesCheck: a record that says another file is there: the door asked first; it holds the page's: up to date, the record written from its answer",
      stale.verdict === "same" && stale.asked >= 1 && stale.record && stale.record.onUnit === digest(fileA), JSON.stringify(stale));
    // the unit's list of packs isn't the record's (another unit, or packs changed): the door asked again
    const otherList = await run({ record: first.record, onUnit: fileA, at: now + DAY / 2, list: L2 });
    check("notesCheck: another list of packs on the unit: held to the door again", otherList.verdict === "same" && otherList.log === "size,whole" && otherList.record.list === L2, JSON.stringify(otherList));
    // the unit's file changed (another file of the same size), seen once the record is past its day: the door asked again
    const other = fileA.slice();
    other[5] = 0x58;
    const late = await run({ record: first.record, onUnit: other, at: now + 2 * DAY });
    check("notesCheck: past a day the unit is asked again; its file changed: built again, an update", P.NOTES_FRESH === DAY && late.verdict === "differ" && late.built &&
      late.log === "size,whole" && late.record.onUnit === digest(other), JSON.stringify(late));
    const lateSame = await run({ record: first.record, onUnit: fileA, at: now + 2 * DAY });
    check("notesCheck: past a day, the same file: asked, not built", lateSame.verdict === "same" && !lateSame.built && lateSame.log === "size,whole" && lateSame.record.at === now + 2 * DAY);
    const gone = await run({ record: first.record, onUnit: null, at: now + 2 * DAY });
    check("notesCheck: a file lost on the unit: an update", gone.verdict === "differ" && gone.log === "size");
    // a failed build: no verdict, so no notes update (the pack's own update is left as it was: readRows above)
    const failed = await run({ onUnit: fileA, fail: true });
    check("notesCheck: a build that fails gives no verdict and keeps nothing", failed.verdict === null && failed.record === null && /made-up failure/.test(failed.why), JSON.stringify(failed));
    const noManual = await P.notesCheck(item, { now, list: L, manual: async () => { throw new Error("made-up 404"); }, digest, door: doorOf(fileA, []), make: async () => fileA });
    check("notesCheck: a manual that can't be had gives no verdict", noManual.verdict === null && noManual.asked === 1);
    // a first visit to a unit without the file: one message, nothing downloaded, nothing built: an update
    let fetched = 0;
    const lacking = await P.notesCheck(item, { now, list: L, manual: async () => { fetched++; return manualA; }, digest, door: doorOf(null, []), make: async () => fileA });
    check("notesCheck: no file on the unit: an update after one message, nothing downloaded or built", lacking.verdict === "differ" && lacking.asked === 1 && !lacking.built && fetched === 0);
    // the record after a change the page applied: the placed notes file is the unit's, the others carried to the list after it
    const recs = { "made up": first.record, kept: Object.assign({}, first.record, { list: L }), elsewhere: Object.assign({}, first.record, { list: "x" }) };
    const placed = P.notesPlacedRecords(recs, [{ path: "manuals/made up.ofn", sha256: digest(other).toUpperCase(), verdict: "installed" }, { path: "lfo/bank.bin", sha256: sha("aa"), verdict: "installed" },
      { path: "manuals/x.ofn", sha256: sha("bb"), verdict: "not installed" }], now + 2 * DAY, { before: L, after: L2 });
    check("notesPlacedRecords: each notes file placed and found on the unit, by its name; the page's own change carries the other records to the new list",
      placed["made up"].onUnit === digest(other) && placed["made up"].at === now + 2 * DAY && placed["made up"].list === L2 && placed["made up"].mark === first.record.mark &&
      placed.kept.list === L2 && placed.elsewhere.list === "x" && !("x" in placed), JSON.stringify(placed));
    const afterPlaced = await run({ record: Object.assign({}, first.record, { onUnit: first.record.sha256, at: now + 2 * DAY, list: L2 }), onUnit: fileA, at: now + 2 * DAY + 1000, list: L2 });
    check("notesCheck: a file the page placed itself: up to date with no message to the door", afterPlaced.verdict === "same" && afterPlaced.asked === 0 && !afterPlaced.built);
    check("unitListMark: names and versions, any order", P.unitListMark([{ name: "B.pack", isPack: true, headerVersion: 2 }, { name: "a.pack", isPack: true, headerVersion: 1 }, { name: "x.txt", isPack: false }]) === "a.pack@1|b.pack@2");
    // a failed check in the rows: lfo keeps its own update, 8 tracks has none
    const { rows } = rowsFor(data, unitOf(page85, []), hello(85), page85, [], { notesSaid: new Map() });
    check("rule 23: with no verdict, the pack's own update is as it was", P.updateOffered(row(rows, "lfo.pack")) && !P.notesUpdate(row(rows, "lfo.pack")) && !P.updateOffered(row(rows, "8 tracks.pack")));
  }

  // reading the unit asks the door nothing about notes files: a made-up unit with 20 listed packs, base 85 and base 84
  {
    const extra = [];
    for (let i = 1; i <= 20; i++) extra.push({ id: "made" + i, author: "someone", status: "listed", categories: ["tools"], description: "made up", repository: "https://github.com/someone/made" + i,
      commit: LATER, path: "made" + i + ".pack", sha256: sha(i < 10 ? "0" + i : String(i)), bytes: 2000 + i, version: 1, firmware: OS, places: 1, needs: ["base"], folders: [] });
    const listing = readListing(listingOf(R2, LATER, extra), OS);
    const scan = async (v) => {
      const asked = [];
      const list = { entries: [{ name: "base.pack", size: (v === 85 ? page85 : page84).size, isPack: true, headerRead: true, version: v, packName: "base", osId: 7 },
        ...extra.map((e) => ({ name: e.path, size: e.bytes, isPack: true, headerRead: true, version: 1, packName: e.id, osId: 7 }))] };
      const client = { hello: Object.assign(hello(v), { osId: 7 }), canHeader: () => true, canPlace: () => true,
        listPacks: async () => { asked.push("list"); return list; },
        hashPack: async (name) => { asked.push("hash " + name); return { name, size: 1, sha256: sha("ff") }; },
        sizePlaced: async (path) => { asked.push("hash 02 " + path); return { path, missing: true }; } };
      const got = await P.scanUnit(client, { listing, base: v === 85 ? page85 : page84 });
      return { asked, got };
    };
    const at85 = await scan(85), at84 = await scan(84);
    check("scanUnit: a connect with 20 listed packs on a base 85 unit sends exactly as many messages as on base 84, before notes existed, none about notes files",
      at85.asked.length === at84.asked.length && at85.asked.length === 1 && !at85.asked.some((a) => a.includes("manuals/")) && at85.got.files.length === 21,
      at85.asked.join(" | ") + " vs " + at84.asked.join(" | "));
  }

  // the quiet check's talks with the unit: one at a time, none for a check a newer reading ended, none for a unit gone
  {
    const q = P.quietTalks({ sleep: () => new Promise((r) => setTimeout(r, 1)) });
    let busy = true, inTalk = 0, most = 0;
    const said = [];
    const talkOf = (id, name, alive = () => true) => q.talk(id, { busy: () => busy, alive }, async () => {
      inTalk++; most = Math.max(most, inTalk);
      await new Promise((r) => setTimeout(r, 5));
      said.push(name);
      inTalk--;
      return name;
    });
    const first = q.begin();
    const a = talkOf(first, "a");                      // waits while the owner's change runs
    const second = q.begin();                          // the reading after the restart: a new check
    const b1 = talkOf(second, "b1"), b2 = talkOf(second, "b2");
    const gone = talkOf(second, "gone", () => false);  // a talk for a unit the page no longer holds
    busy = false;
    const got = await Promise.all([a, b1, b2, gone]);
    check("quietTalks: the ended check's talk never runs, nor one for a unit gone; the others one at a time", got[0].ended === true && got[3].ended === true &&
      got[1].value === "b1" && got[2].value === "b2" && most === 1 && said.join() === "b1,b2" && q.open === null && !q.alive(first) && q.alive(second), JSON.stringify({ got, most, said }));
  }

  // the quiet check of 59 made-up packs: the door's messages on a first visit, a repeat visit the same day, and after a
  // pack was put on from another browser (the unit's list of packs changed); one run of first answers for all
  {
    const digest = (b) => createHash("sha256").update(b).digest("hex");
    const DAY = 24 * 3600 * 1000, now = 50 * DAY;
    const items = [];
    for (let i = 1; i <= 59; i++) items.push({ key: "p" + i + ".pack", id: "p" + i, name: "p" + i, path: "manuals/p" + i + ".ofn",
      entry: { id: "p" + i, version: 1, author: "someone", categories: ["tools"], description: "made up " + i, status: "listed" } });
    const fileOf = (it) => new TextEncoder().encode("OFN1 made up " + it.id + " ".repeat(40000));
    const opts = (onUnit, runs) => ({ now, manual: async () => null, letters: 1, layout: 1, digest, make: async (it) => fileOf(it),
      door: {
        sizes: async (paths) => { runs.push("sizes " + paths.length); return paths.map((p) => { const it = items.find((x) => x.path === p); return onUnit(it) ? { path: p, size: onUnit(it).length, sha256: null } : { path: p, missing: true }; }); },
        whole: async (paths) => { runs.push("whole " + paths.length); return paths.map((p) => { const it = items.find((x) => x.path === p); return { path: p, size: onUnit(it).length, sha256: digest(onUnit(it)) }; }); },
      } });
    const keep = (out) => { const r = {}; for (const [it, x] of out.results) if (x.record) r[it.name] = x.record; return r; };
    // a first visit, none of their notes on the unit
    const runs1 = [];
    const none = await P.notesCheckAll(items, Object.assign(opts(() => null, runs1), { records: {}, list: "L" }));
    check("notesCheckAll: 59 packs, none of their notes on the unit, first visit: 59 messages in one run, all updates", none.asked === 59 && runs1.join() === "sizes 59" &&
      [...none.results.values()].every((x) => x.verdict === "differ"), runs1.join());
    // the same unit once they are on it (the page placed them: its records), a repeat visit the same day
    const placed = P.notesPlacedRecords({}, items.map((it) => ({ path: it.path, sha256: digest(fileOf(it)), verdict: "installed" })), now - DAY / 4, { before: "L", after: "L" });
    const first = await P.notesCheckAll(items, Object.assign(opts((it) => fileOf(it), []), { records: placed, list: "L" }));
    const records = Object.assign({}, placed, keep(first));
    const runs2 = [];
    const repeat = await P.notesCheckAll(items, Object.assign(opts((it) => fileOf(it), runs2), { records, list: "L" }));
    check("notesCheckAll: a repeat visit the same day, the same packs: not one message", repeat.asked === 0 && runs2.length === 0 && [...repeat.results.values()].every((x) => x.verdict === "same"), runs2.join());
    // a pack put on from another browser: the list isn't the records' any more: every pack held to the door again
    const runs3 = [];
    const changed = await P.notesCheckAll(items, Object.assign(opts((it) => fileOf(it), runs3), { records, list: "L+1" }));
    check("notesCheckAll: the unit's list changed: 59 first answers in one run, 59 whole hashes in one run, all the same", changed.asked === 118 && runs3.join() === "sizes 59,whole 59" &&
      [...changed.results.values()].every((x) => x.verdict === "same"), runs3.join());
    console.log("the quiet check, 59 packs: first visit with none on the unit " + none.asked + " messages; a repeat visit the same day " + repeat.asked + "; after another browser's change " +
      changed.asked + " (59 first answers, 59 whole hashes, each a round trip a 16 KB slice)");
  }

  // the words: a notes file is its pack's manual, never a file; the log of a check that failed
  {
    const placed = [{ path: "manuals/8 tracks.ofn", id: "8 tracks", verdict: "installed", words: "on your OP-1, byte for byte" },
      { path: "manuals/lfo.ofn", id: "lfo", verdict: "installed", words: "on your OP-1, byte for byte" },
      { path: "manuals/dub.ofn", id: "dub", verdict: "not installed", words: "not on your OP-1" },
      { path: "lfo/bank.bin", id: "lfo", verdict: "installed", words: "on your OP-1, byte for byte" }];
    const lines = P.placedReport(placed, ["lfo"], (id) => id !== "dub");
    check("placedReport: a notes update alone is its pack's line; one with its pack's file none; a failure once; a folder's file as it was",
      JSON.stringify(lines.map((l) => [l.name, l.ok, l.words])) === JSON.stringify([["8 tracks: its manual", true, "on your OP-1"], ["dub: its description", false, "not on your OP-1"], [null, true, "on your OP-1, byte for byte"]]),
      JSON.stringify(lines));
    check("readingWords: a notes file read back is its pack's manual", P.readingWords("manuals/fx train.ofn") === "Reading the manual of fx train on your OP-1…" && P.readingWords("lfo.pack") === "Reading lfo.pack on your OP-1…");
    check("the log: a check that failed is not a manual left out of a send", P.notesNotCheckedWords("lfo", "your OP-1 couldn't say") === "the manual of lfo was not checked: your OP-1 couldn't say" &&
      P.notesLeftOutWords("lfo") === "no manual sent for lfo: it could not be read");
  }

  // the reading of the unit, counted in messages through scanUnit: a first connect with 10 listed packs on base 85, the
  // reading right after a change that updated two of them (the check after the restart read their fingerprints), and a
  // later plain connect after a reload; release 0.56 (before the notes went to the background) asked 10 more each time
  {
    const extra = [];
    for (let i = 1; i <= 10; i++) extra.push({ id: "ten" + i, author: "someone", status: "listed", categories: ["tools"], description: "made up", repository: "https://github.com/someone/ten" + i,
      commit: LATER, path: "ten" + i + ".pack", sha256: sha(i < 10 ? "a" + i : "b0"), bytes: 40000 + i, version: 2, firmware: OS, places: 1, needs: ["base"], folders: [] });
    const listing = readListing(listingOf(R2, LATER, extra), OS);
    const list = { entries: [{ name: "base.pack", size: page85.size, isPack: true, headerRead: true, version: 85, packName: "base", osId: 7 },
      ...extra.map((e) => ({ name: e.path, size: e.bytes, isPack: true, headerRead: true, version: 2, packName: e.id, osId: 7 }))] };
    const count = async (reuse) => {
      let messages = 0;
      const client = { hello: Object.assign(hello(85), { osId: 7 }), canHeader: () => true, canPlace: () => true,
        listPacks: async () => { messages++; return list; },
        hashPack: async (name) => { const e = list.entries.find((x) => x.name === name); messages += Math.max(1, Math.ceil(e.size / 16384)); return { name, size: e.size, sha256: sha("ff") }; },
        sizePlaced: async (path) => { messages++; return { path, missing: true }; } };
      const got = await P.scanUnit(client, { listing, base: page85, reuse });
      return { messages, files: got.files };
    };
    const firstConnect = await count([]);
    const afterChange = await count(extra.slice(0, 2).map((e) => ({ name: e.path, size: e.bytes, sha256: e.sha256 })));
    const reload = await count([]);
    const notesBefore = P.notesOnUnit(P.readRows({ listing, base: page85, unit: { hello: Object.assign(hello(85), { osId: 7 }), files: firstConnect.files, placed: [] } })).length;
    check("scanUnit: a first connect, the reading after a change that updated two, a plain connect after a reload: one message each (the list), no pack file hashed",
      firstConnect.messages === 1 && afterChange.messages === 1 && reload.messages === 1 && notesBefore === 10, JSON.stringify([firstConnect.messages, afterChange.messages, reload.messages, notesBefore]));
    console.log("the reading of a unit with 10 listed packs on base 85, in messages: first connect " + firstConnect.messages + ", after a change " + afterChange.messages + ", after a reload " +
      reload.messages + " (release 0.56 asked " + notesBefore + " more each time, a hash 02 for each pack's notes file)");

    // a connect pressed before the page's own files came (its followed packs still downloading), as connectNow makes it:
    // filesFirst waits for them with no link open, then the unit is read as a connect after them reads it; without the
    // wait (the cause) every file was read
    const early = async (unitList, { wait = true } = {}) => {
      const asked = [];
      let messages = 0, links = 0, linkBeforeFiles = false, waited = false;
      let pageFiles = null, pageListing = null, settle;
      const came = new Promise((r) => { settle = r; });
      setTimeout(() => { pageFiles = {}; pageListing = listing; settle(); }, 20);
      const client = { hello: Object.assign(hello(85), { osId: 7 }), canHeader: () => true, canPlace: () => true,
        listPacks: async () => { messages++; asked.push("list"); return unitList; },
        hashPack: async (name) => { const e = unitList.entries.find((x) => x.name === name); messages += Math.max(1, Math.ceil(e.size / 16384)); asked.push("hash " + name); return { name, size: e.size, sha256: sha("ee") }; },
        sizePlaced: async (path) => { messages++; asked.push("hash 02 " + path); return { path, missing: true }; } };
      const said = wait ? await P.filesFirst({ here: () => pageFiles !== null, came, listed: () => !!pageListing, onWait: () => { waited = true; } }) : "ready";
      links++;
      if (pageFiles === null) linkBeforeFiles = true;
      const got = await P.scanUnit(client, { listing: wait ? pageListing : null, base: wait ? page85 : null });
      return { messages, asked, files: got.files, came: said === "ready" && waited, links, linkBeforeFiles };
    };
    const late = async (unitList, reuse = []) => {
      const asked = [];
      let messages = 0;
      const client = { hello: Object.assign(hello(85), { osId: 7 }), canHeader: () => true, canPlace: () => true,
        listPacks: async () => { messages++; asked.push("list"); return unitList; },
        hashPack: async (name) => { const e = unitList.entries.find((x) => x.name === name); messages += Math.max(1, Math.ceil(e.size / 16384)); asked.push("hash " + name); return { name, size: e.size, sha256: sha("ee") }; },
        sizePlaced: async (path) => { messages++; asked.push("hash 02 " + path); return { path, missing: true }; } };
      const got = await P.scanUnit(client, { listing, base: page85, reuse });
      return { messages, asked, files: got.files };
    };
    const rowsOf = (files) => P.readRows({ listing, base: page85, unit: { hello: Object.assign(hello(85), { osId: 7 }), files, placed: [] } });
    const shape = (rows) => JSON.stringify([rows.base.state, ...rows.listed.map((r) => [r.key, r.state, r.unitVersion, r.offerVersion, P.updateOffered(r)]), ...rows.others.map((r) => [r.key, r.state, r.unitVersion])]);
    const e1 = await early(list), l1 = await late(list);
    const before = await early(list, { wait: false });
    check("scanUnit: a connect before the page's files came sends what one after them sends (10 listed packs on base 85: the list alone), the rows the same",
      e1.came && e1.links === 1 && !e1.linkBeforeFiles && e1.messages === l1.messages && e1.messages === 1 && e1.asked.join() === l1.asked.join() && shape(rowsOf(e1.files)) === shape(rowsOf(l1.files)),
      JSON.stringify([e1.messages, l1.messages, e1.asked, l1.asked]));
    check("scanUnit: the cause, planned with no listing: every listed pack file read on the unit, 3 round trips each", before.messages === 1 + 10 * 3, String(before.messages));
    // one behind the listing (ten1 at version 1, another size), one the listed file (ten2), one the listing doesn't know
    const mixed = { entries: [...list.entries.map((e) => (e.name === "ten1.pack" ? Object.assign({}, e, { version: 1, size: 39000 }) : e)),
      { name: "stranger.pack", size: 20000, isPack: true, headerRead: true, version: 4, packName: "stranger", osId: 7 }] };
    const e2 = await early(mixed), l2 = await late(mixed);
    const er = rowsOf(e2.files), lr = rowsOf(l2.files);
    check("scanUnit, an early connect: a listed pack behind is offered its update, the listed file is not, a pack the listing doesn't know is read as before",
      e2.asked.join() === "list,hash stranger.pack" && e2.messages === 1 + 2 && e2.asked.join() === l2.asked.join() && shape(er) === shape(lr) &&
      P.updateOffered(row(er, "ten1.pack")) && row(er, "ten1.pack").state === P.STATE.update && row(er, "ten1.pack").unitVersion === 1 &&
      !P.updateOffered(row(er, "ten2.pack")) && row(er, "ten2.pack").state === P.STATE.on && er.others.some((r) => r.key === "stranger.pack" && r.state === P.STATE.notListed),
      e2.asked.join() + " " + shape(er));
    // the reading after a restart, and after a change turned down: the fingerprints read before taken again, as before
    const readBefore = l2.files.filter((f) => f.sha256 && !f.shaAssumed).map((f) => ({ name: f.name, size: f.size, sha256: f.sha256 }));
    const afterTurnedDown = await late(mixed, readBefore);
    const afterRestart = await late(mixed, extra.slice(0, 2).map((e) => ({ name: e.path, size: e.bytes, sha256: e.sha256 })));
    check("scanUnit: after a change turned down nothing is read again (the list alone); after a restart the unknown pack alone, as before",
      afterTurnedDown.messages === 1 && afterRestart.messages === 3 && afterRestart.asked.join() === "list,hash stranger.pack", JSON.stringify([afterTurnedDown.asked, afterRestart.asked]));
    // the wait always ends: files that never come end it at its limit, nothing sent and no link opened; files come with
    // no listing end it at once; files already here are not waited for; the limit is the followed packs' and 5 s
    let opened = 0, sent = 0;
    const connectOf = async (opts) => { const said = await P.filesFirst(opts); if (said === "ready") { opened++; sent++; } return said; };
    const t0 = Date.now();
    const never = await connectOf({ here: () => false, came: new Promise(() => {}), listed: () => true, wait: 30 });
    const bare = await connectOf({ here: () => false, came: Promise.resolve(), listed: () => false, wait: 1000 });
    let asked = false;
    const already = await connectOf({ here: () => true, came: new Promise(() => {}), listed: () => true, onWait: () => { asked = true; } });
    check("filesFirst: never come, the connect ends at the limit with no link and nothing sent; come with no listing, ended; come already, no wait",
      never === "late" && bare === "no listing" && already === "ready" && !asked && opened === 1 && sent === 1 && Date.now() - t0 < 1000 &&
      P.FILES_WAIT === FOLLOWED_WAIT + 5000, JSON.stringify([never, bare, already, opened]));
    // the page's takeFiles settles the wait in a finally, whatever its own work throws after the files came
    const page = readFileSync(join(here, "index.html"), "utf8");
    check("index.html: takeFiles settles the wait in a finally; connectNow waits before any link is opened",
      /function takeFiles\(f\) \{[^}]*try \{ takeFilesNow\(f\); \} finally \{ filesCame\(\); \}/.test(page) &&
      page.indexOf("P.filesFirst(", page.indexOf("async function connectNow(")) < page.indexOf("midiAccess()", page.indexOf("async function connectNow(")));
    console.log("an early connect, 10 listed packs on base 85: " + e1.messages + " message (it was " + before.messages + " with every file read); with one unknown pack " + e2.messages);
  }

  // a change that sent two notes files: found on the unit after the restart, they are settled with their marks, and the
  // check right after asks the unit nothing about them
  {
    const digest = (b) => createHash("sha256").update(b).digest("hex");
    const now = 1000000;
    const items = ["one", "two"].map((n) => ({ key: n + ".pack", id: n, name: n, path: "manuals/" + n + ".ofn", entry: { id: n, version: 1, author: "someone", categories: ["tools"], description: "made up " + n, status: "listed" } }));
    const fileOf = (it) => new TextEncoder().encode("OFN1 made up " + it.id + " ".repeat(40000));
    const made = {};
    for (const it of items) made[it.name] = { mark: await P.notesMark(it.entry, { name: it.name, manual: null, letters: 1, layout: 1, digest }), sha256: digest(fileOf(it)), size: fileOf(it).length };
    const records = P.notesPlacedRecords({}, items.map((it) => ({ path: it.path, sha256: digest(fileOf(it)), verdict: "installed", id: it.id })), now, { before: "L", after: "L2", made });
    const runs = [];
    const next = await P.notesCheckAll(items, { records, now: now + 5000, list: "L2", manual: async () => null, letters: 1, layout: 1, digest, make: async (it) => fileOf(it),
      door: { sizes: async (p) => { runs.push("sizes " + p.length); return p.map((x) => ({ path: x, missing: true })); }, whole: async (p) => { runs.push("whole " + p.length); return []; } } });
    check("notesPlacedRecords with the change's marks: the check after the restart asks the unit nothing", next.asked === 0 && runs.length === 0 &&
      [...next.results.values()].every((x) => x.verdict === "same") && records.one.mark === made.one.mark, runs.join());
  }

  // the words of a change with notes files: each said as its pack's manual (or description), never as a file
  {
    const notes = [{ path: "manuals/fx train.ofn", id: "fx train" }, { path: "manuals/lfo.ofn", id: "lfo" }, { path: "manuals/dub.ofn", id: "dub" }];
    const hasManual = (id) => id !== "dub";
    const lines = [
      P.notesNamed("Sending " + pathWords("manuals/fx train.ofn"), notes, hasManual),
      P.notesNamed("Reading manuals/lfo.ofn on your OP-1", notes, hasManual),
      "Sending " + P.notesNamed("manuals/fx train.ofn", notes, hasManual) + ", 100%",
      "Your OP-1 checks " + P.notesNamed("manuals/dub.ofn", notes, hasManual) + ", 63%",
      P.notesNamed("Checking 5 of 9, manuals/lfo.ofn", notes, hasManual),
      P.notesNamed("Changing 2 of 9, manuals/tape recall.ofn"),
      P.readingWords("manuals/tape recall.ofn", notes, hasManual),
      ...P.placedReport([{ path: "manuals/lfo.ofn", id: "lfo", verdict: "installed", words: "on your OP-1, byte for byte" }], [], hasManual).map((l) => l.name + " " + l.words),
    ];
    check("notesNamed: no progress, reading or report line of a change with notes names a file or the manuals folder",
      lines.every((l) => !/\.ofn|manuals/.test(l)) && lines[0] === "Sending the manual of fx train" && lines[2] === "Sending the manual of fx train, 100%" && lines[3] === "Your OP-1 checks the description of dub, 63%" &&
      lines[4] === "Checking 5 of 9, the manual of lfo" && lines[6] === "Reading the manual of tape recall on your OP-1…" && P.notesFileWords("lfo.pack") === null, JSON.stringify(lines));
  }

  // building: a file that can't be built is left out, the others go on
  {
    const digest = (b) => createHash("sha256").update(b).digest("hex");
    const items = [{ key: "a.pack", id: "a", path: "manuals/a.ofn" }, { key: "b.pack", id: "b", path: "manuals/b.ofn" }, { key: "c.pack", id: "c", path: "manuals/c.ofn" }, { key: "d.pack", id: "d", path: "manuals/d.ofn" }];
    const bytesOf = (id) => new TextEncoder().encode("OFN1 made up " + id);
    const seen = [];
    const built = await P.buildNotes(items, { make: async (it) => { if (it.id === "b") throw new Error("the manual could not be read"); return bytesOf(it.id); }, digest, onEach: (n, of) => seen.push(n + "/" + of) });
    check("buildNotes: a file that fails to build is left out and named, the others built", built.files.map((f) => f.id).join() === "a,c,d" && built.leftOut.length === 1 && built.leftOut[0].id === "b" &&
      seen.join() === "1/4,2/4,3/4,4/4" && built.files[0].sha256 === digest(bytesOf("a")));
    // a download that never answers: that pack's notes are left out when its time is up, and the others still built
    const started = Date.now();
    const stalled = await P.buildNotes(items.slice(0, 2), { make: async (it) => (it.id === "a" ? new Promise(() => {}) : bytesOf(it.id)), digest, time: 60 });
    check("buildNotes: a pack's notes past their time are left out and named, the next built; the time is 8 seconds", P.NOTES_TIME === 8000 && stalled.files.map((f) => f.id).join() === "b" &&
      stalled.leftOut.length === 1 && stalled.leftOut[0].id === "a" && /longer than/.test(stalled.leftOut[0].why) && Date.now() - started < 2000, JSON.stringify(stalled.leftOut));
  }

  // the real notes file of a listed entry (made-up facts, no manual, no picture), as the page builds it
  {
    const { notesForEntry } = await import("./unit-notes.mjs");
    const letters = JSON.parse(readFileSync(join(here, "unit-letters.json"), "utf8"));
    const { listing } = rowsFor(data, [], hello(85), page85);
    const entry = listing.offered.get("fx train");
    const n = await notesForEntry(entry, { name: "fx train", letters });
    check("notesForEntry: the path rule 23 plans, a file of OFN1", n.path === P.notesPath("fx train") && String.fromCharCode(...n.bytes.subarray(0, 4)) === "OFN1" && n.manual === null);
  }
}

console.log((failed ? "FAILED: " : "OK: ") + passed + " passed, " + failed + " failed");
process.exitCode = failed ? 1 : 0;
