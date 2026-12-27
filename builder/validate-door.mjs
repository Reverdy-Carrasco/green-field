// Checks door.mjs, the install page's client for the door in base.pack, with no unit and no MIDI port:
//
//   node open-field/validate-door.mjs
//
// - the door's own examples of protocol 3, byte for byte: every message the client builds is the example's, and every
//   answer of the examples reads back as the example says;
// - the check every send goes through: what it lets through and what it refuses (a message to the unit maker's own
//   service, a control change, a commit with no payload or another one, a write to a door that cannot apply);
// - the client against a model of a unit with the door: hello, list, hash of every file, two files sent, one pack
//   marked to come off, commit 01, the owner's T1 on the model, the answer that says the unit restarts (the ports
//   given back and the page leaving at once), the start, the page back and every file held to its record;
// - "not ready" just after a start asked again for list and hash, a lost answer followed by status, commit never sent
//   twice, the pace (never a second message before the answer to the first or two seconds), no unit and no door;
// - what the client leaves out: no message for the speed test, no other form of commit, no key press over MIDI;
// - the page (index.html) holds the OP-1's ports only while it talks to the unit, drops its MIDI access when the unit
//   goes away while it is idle, and gives everything back before find my OP-1 and before the install steps open;
// - Bluetooth (the door's build 10, the protocol's section 18): hello 06 and its 92 bytes, the limits held to one
//   packet, a file sent with several data messages in flight, a piece lost, the last answer lost, the tape moving, and
//   list and logread read whole under answers of 241 bytes; over USB every byte as before.
// Exit 0 when every check passes.
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";
import * as D from "./door.mjs";
import * as P from "./packs-live.mjs";
import { readListing } from "./catalog.mjs";

const here = dirname(fileURLToPath(import.meta.url));
let passed = 0, failed = 0;
function check(what, ok, more = "") {
  if (ok) passed++;
  else { failed++; console.log("FAIL  " + what + (more ? "  " + more : "")); }
}
const hex = (t) => Uint8Array.from(t.trim().split(/\s+/).map((x) => parseInt(x, 16)));
const same = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);
const sha = (bytes) => createHash("sha256").update(bytes).digest();
const bytesOf = (text) => Uint8Array.from(text, (c) => c.charCodeAt(0));

// ---------- 1. the examples of protocol 3, byte for byte (base 23, OS 1.7.3) ----------

const EX = [
  ["hello", "F0 7D 4F 46 20 01 00 03 F7",
    "F0 7D 4F 46 60 01 00 00 03 01 17 00 30 2E 33 00 00 00 00 00 00 00 00 40 00 00 00 00 00 00 51 02 34 6B 1A 00 00 02 00 13 79 3F 01 00 00 00 00 00 00 00 40 00 00 08 00 00 00 00 00 40 00 00 00 20 00 40 00 00 00 00 00 40 20 02 04 00 20 00 5C 00 05 00 00 00 00 F7"],
  ["remove wink", "F0 7D 4F 46 26 02 00 00 77 69 6E 6B 2E 70 00 61 63 6B F7", "F0 7D 4F 46 66 02 00 00 01 02 00 00 F7"],
  ["take wink back", "F0 7D 4F 46 26 03 00 01 77 69 6E 6B 2E 70 00 61 63 6B F7", "F0 7D 4F 46 66 03 00 00 00 02 01 00 F7"],
  ["remove wink again", "F0 7D 4F 46 26 04 00 00 77 69 6E 6B 2E 70 00 61 63 6B F7", "F0 7D 4F 46 66 04 00 00 01 02 00 00 F7"],
  ["remove the base", "F0 7D 4F 46 26 05 00 00 62 61 73 65 2E 70 00 61 63 6B F7", "F0 7D 4F 46 66 05 02 00 01 F7"],
  ["remove a name that waits", "F0 7D 4F 46 26 06 00 00 79 6F 79 6F 2E 70 00 61 63 6B F7", "F0 7D 4F 46 66 06 05 00 02 F7"],
  ["remove a name not there", "F0 7D 4F 46 26 07 00 00 67 6F 6E 65 2E 70 00 61 63 6B F7", "F0 7D 4F 46 66 07 0B F7"],
  ["list of the removals", "F0 7D 4F 46 21 08 00 00 02 F7", "F0 7D 4F 46 61 08 00 00 01 00 00 01 01 52 08 00 00 00 09 77 69 6E 6B 00 2E 70 61 63 6B F7"],
  ["list of the waiting folder with flags", "F0 7D 4F 46 21 09 00 00 01 01 F7",
    "F0 7D 4F 46 61 09 00 40 02 00 00 02 49 7E 3A 00 05 00 08 6C 66 6F 2E 00 70 61 63 6B 09 1D 11 00 00 00 09 79 6F 79 6F 00 2E 70 61 63 6B F7"],
  ["commit 01", "F0 7D 4F 46 28 0A 00 01 F7", "F0 7D 4F 46 68 0A 00 30 01 01 01 00 1B 4B 05 00 00 F7"],
  ["status 03 while it asks", "F0 7D 4F 46 29 0B 00 03 F7",
    "F0 7D 4F 46 69 0B 07 00 02 00 3A 00 00 00 00 00 00 00 00 00 00 26 00 00 00 00 25 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 40 00 00 01 02 08 7E 3A 08 05 00 7E 3A 05 00 7E 01 3A 05 00 0C 3A 15 00 00 6C 66 6F 2E 70 61 63 00 6B 01 00 02 00 01 00 0C 00 00 1B 4B 05 00 00 00 00 00 00 01 00 00 00 F7"],
  ["status 03 while it applies", "F0 7D 4F 46 29 0C 00 03 F7",
    "F0 7D 4F 46 69 0C 0E 00 06 01 00 00 00 00 00 00 00 00 00 00 00 2A 00 00 00 00 29 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 40 00 00 01 02 08 7E 3A 08 05 00 7E 3A 05 00 7E 01 3A 05 00 0C 3A 15 00 00 6C 66 6F 2E 70 61 63 00 6B 02 00 02 00 01 00 0C 00 00 1B 4B 05 00 00 01 40 02 00 01 08 00 00 00 6C 66 6F 2E 70 61 63 00 6B F7"],
  ["abort while it applies", "F0 7D 4F 46 27 0D F7", "F0 7D 4F 46 67 0D 0E F7"],
  ["status 03 when the change is made", "F0 7D 4F 46 29 0E 00 03 F7",
    "F0 7D 4F 46 69 0E 0A 00 03 01 00 00 00 00 00 00 00 00 00 00 00 33 00 00 00 00 32 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 40 00 00 01 00 08 7E 3A 08 05 00 7E 3A 05 00 7E 01 3A 05 00 0C 3A 15 00 00 6C 66 6F 2E 70 61 63 00 6B 04 01 02 02 01 01 4C 02 00 1B 4B 05 00 1B 01 4B 05 00 00 00 00 00 F7"],
  ["commit 01 refused: another firmware", "F0 7D 4F 46 28 0F 00 01 F7", "F0 7D 4F 46 68 0F 0F 00 02 6C 66 6F 2E 70 61 00 63 6B F7"],
  ["commit 01 refused: 33 files", "F0 7D 4F 46 28 10 00 01 F7", "F0 7D 4F 46 68 10 03 00 06 21 F7"],
  ["commit 01 refused: the room", "F0 7D 4F 46 28 11 00 01 F7", "F0 7D 4F 46 68 11 03 00 07 20 0B 20 00 00 00 00 1F 00 F7"],
  ["commit 01 refused: nothing to apply", "F0 7D 4F 46 28 12 00 01 F7", "F0 7D 4F 46 68 12 05 00 03 F7"],
];
const built = {
  "hello": D.buildMessage(D.CMD.hello, 1, D.payloads.hello(3)),
  "remove wink": D.buildMessage(D.CMD.remove, 2, D.payloads.removeNote("wink.pack")),
  "take wink back": D.buildMessage(D.CMD.remove, 3, D.payloads.removeTakeBack("wink.pack")),
  "remove wink again": D.buildMessage(D.CMD.remove, 4, D.payloads.removeNote("wink.pack")),
  "remove the base": D.buildMessage(D.CMD.remove, 5, D.payloads.removeNote("base.pack")),
  "remove a name that waits": D.buildMessage(D.CMD.remove, 6, D.payloads.removeNote("yoyo.pack")),
  "remove a name not there": D.buildMessage(D.CMD.remove, 7, D.payloads.removeNote("gone.pack")),
  "list of the removals": D.buildMessage(D.CMD.list, 8, D.payloads.list(0, 2)),
  "list of the waiting folder with flags": D.buildMessage(D.CMD.list, 9, D.payloads.list(0, 1, true)),
  "commit 01": D.buildMessage(D.CMD.commit, 10, D.payloads.apply()),
  "status 03 while it asks": D.buildMessage(D.CMD.status, 11, D.payloads.status(3)),
  "status 03 while it applies": D.buildMessage(D.CMD.status, 12, D.payloads.status(3)),
  "abort while it applies": D.buildMessage(D.CMD.abort, 13, D.payloads.abort()),
  "status 03 when the change is made": D.buildMessage(D.CMD.status, 14, D.payloads.status(3)),
  "commit 01 refused: another firmware": D.buildMessage(D.CMD.commit, 15, D.payloads.apply()),
  "commit 01 refused: 33 files": D.buildMessage(D.CMD.commit, 16, D.payloads.apply()),
  "commit 01 refused: the room": D.buildMessage(D.CMD.commit, 17, D.payloads.apply()),
  "commit 01 refused: nothing to apply": D.buildMessage(D.CMD.commit, 18, D.payloads.apply()),
};
const answers = {};
const context3 = { maxMessage: 131072, maxOther: 128, protocol: 3 };
for (const [name, to, from] of EX) {
  check("example " + name + ": the client builds the message byte for byte", same(built[name], hex(to)), D.toHex(built[name]));
  check("example " + name + ": the check lets it through", D.checkMessage(built[name], context3) === null, D.checkMessage(built[name], context3));
  const a = D.parseAnswer(hex(from));
  check("example " + name + ": its answer reads", a && a.error === null && a.command === hex(to)[4] && a.number === hex(to)[5]);
  answers[name] = a;
}
{
  const h = D.parseHello(answers["hello"].payload);
  check("hello: protocol 3, base 23, release 0.3, OS 1.7.3", h.protocol === 3 && h.baseVersion === 23 && h.release === "0.3" && D.firmwareOf(h.osId) === "1.7.3");
  check("hello: the piece 16,384, build 4, 32 removals, the restart 1,500 ms after", h.piece === 16384 && h.build === 4 && h.maxRemovals === 32 && h.restartMs === 1500 && h.startFound === 0);
  check("hello: the largest messages", h.maxMessage === 131072 && h.maxOther === 128 && h.slice === 16384 && h.listEntries === 8);
  check("remove: noted, then taken back, then noted again", D.parseRemove(answers["remove wink"].payload).noted === 1 && D.parseRemove(answers["take wink back"].payload).flag === 1 && D.parseRemove(answers["remove wink again"].payload).noted === 1);
  check("remove refusals: the base, a name that waits, a name not there", answers["remove the base"].status === 2 && answers["remove a name that waits"].status === 5 && answers["remove a name not there"].status === 11);
  const R = D.parseList(answers["list of the removals"].payload);
  check("list of the removals: wink.pack, 2,130 bytes", R.total === 1 && R.entries[0].name === "wink.pack" && R.entries[0].size === 2130);
  const W = D.parseList(answers["list of the waiting folder with flags"].payload, { flags: true });
  check("list of the waiting folder: lfo.pack replaces, yoyo.pack new, both checked", W.total === 2 && W.entries[0].name === "lfo.pack" && W.entries[0].replaces && W.entries[0].checked && W.entries[1].name === "yoyo.pack" && !W.entries[1].replaces);
  const c = D.parseCommit(answers["commit 01"].payload);
  check("commit 01: 1 new, 1 updated, 1 removed, 379,803 bytes to check again", c.newFiles === 1 && c.replacing === 1 && c.removing === 1 && !c.baseComes && c.bytesToCheck === 379803);
  const s1 = D.parseStatus(answers["status 03 while it asks"].payload);
  check("status 03 while it asks: asking, 58 s left, the counts", answers["status 03 while it asks"].status === 7 && s1.state === 2 && s1.secondsLeft === 58 && s1.aState === 1 && s1.aToMove === 2 && s1.aRemovals === 1 && s1.aBytes === 379803);
  const s2 = D.parseStatus(answers["status 03 while it applies"].payload);
  check("status 03 while it applies: status 14, checking lfo.pack", answers["status 03 while it applies"].status === 14 && s2.state === 6 && s2.aState === 2 && s2.aName === "lfo.pack");
  check("status 03 while it applies: the words", D.applyProgressWords(s2) === "Checking 1 of 2, lfo.pack", D.applyProgressWords(s2));
  check("abort while it applies: too late (14)", answers["abort while it applies"].status === 14);
  const s3 = D.parseStatus(answers["status 03 when the change is made"].payload);
  check("status 03 when the change is made: status 10, done, two moved, one removed", answers["status 03 when the change is made"].status === 10 && s3.aState === 4 && s3.aOutcome === 1 && s3.aMoved === 2 && s3.aRemoved === 1);
  const f = D.commitRefusal(answers["commit 01 refused: another firmware"].status, answers["commit 01 refused: another firmware"].payload);
  check("commit refused: another firmware, named", f.reason === 2 && f.name === "lfo.pack" && /another OS version/.test(f.words), f.words);
  const n = D.commitRefusal(answers["commit 01 refused: 33 files"].status, answers["commit 01 refused: 33 files"].payload);
  check("commit refused: 33 pack files", n.count === 33 && /32 at most/.test(n.words), n.words);
  const n128 = D.commitRefusal(D.STATUS.noRoom, [6, 0x81], 128);
  check("commit refused: 129 pack files on a door that takes 128, its number named", n128.count === 129 && /takes 128 at most/.test(n128.words) && !/32/.test(n128.words), n128.words);
  // hello 04 and its tail (door build 7): [68] the generation, [69] 0, [70..71] the most files, [72..75] the room's bytes
  check("hello: the page asks 05 (F0 7D 4F 46 20 01 00 05 F7)", same(D.buildMessage(D.CMD.hello, 1, D.payloads.hello()), hex("F0 7D 4F 46 20 01 00 05 F7")) && D.checkMessage(D.buildMessage(D.CMD.hello, 1, D.payloads.hello()), {}) === null);
  check("hello 03's 68 bytes read as before, the loader N1's numbers", h.loaderSaid === false && h.loaderGeneration === 1 && h.packsMost === 32 && h.packRoom === 2031616 && h.maxRemovals === 32);
  const p68 = Array.from(answers["hello"].payload);
  const p76 = Uint8Array.from([...p68, 2, 0, 128, 0, ...le32(16777216)]);
  const h76 = D.parseHello(p76);
  check("hello's 76 bytes: protocol 3's fields and the tail read", h76.loaderSaid === true && h76.loaderGeneration === 2 && h76.packsMost === 128 && h76.packRoom === 16777216 && h76.protocol === 3 && h76.maxRemovals === 32 && h76.build === 4 && h76.baseVersion === 23);
  const h44 = D.parseHello(Uint8Array.from(p68.slice(0, 44))), h60 = D.parseHello(Uint8Array.from(p68.slice(0, 60)));
  check("hello's 44 and 60 bytes: the loader N1's numbers", [h44, h60].every((x) => x.loaderGeneration === 1 && x.packsMost === 32 && x.packRoom === 2031616));
  const refuses = (bytes) => { try { D.parseHello(Uint8Array.from(bytes)); return false; } catch (e) { return e.kind === "protocol"; } };
  check("hello: any other length refused (43, 67, 69, 72, 75, 77, 83, 85)", [43, 67, 69, 72, 75, 77, 83, 85].every((n) => refuses([...p68, ...new Array(24).fill(0)].slice(0, n))));
  check("hello: 76 bytes that say protocol 2 refused", refuses([2, ...p76.slice(1)]));
  check("commit refused: the room", /too big/.test(D.commitRefusal(answers["commit 01 refused: the room"].status, answers["commit 01 refused: the room"].payload).words));
  check("commit refused: nothing to apply", /nothing to change/.test(D.commitRefusal(answers["commit 01 refused: nothing to apply"].status, answers["commit 01 refused: nothing to apply"].payload).words));
}

// ---------- 2. the check every send goes through ----------

{
  const ok = (bytes, ctx) => D.checkMessage(Uint8Array.from(bytes), ctx) === null;
  check("the identity request goes", ok(D.IDENTITY_REQUEST, {}));
  check("a message to the maker's own service is refused, whatever follows", !ok([0xF0, 0x00, 0x20, 0x76, 0x00, 0x01, 0xF7], context3) && !ok([0xF0, 0x00, 0x20, 0x76, 0x7F, 0x7F, 0x7F, 0x7F, 0xF7], context3));
  check("a control change is refused (no key press over MIDI)", !ok([0xB0, 0x0B, 0x7F], context3) && !ok([0xB0, 0x0B, 0x00], context3) && !ok([0x90, 0x3C, 0x7F], context3));
  check("commit with no payload is refused", !ok(D.buildMessage(D.CMD.commit, 1), context3));
  check("commit 02 (a test stop) is refused", !ok(D.buildMessage(D.CMD.commit, 1, [2, 1]), context3));
  check("the speed test's message (0x2A) is refused", !ok(D.buildMessage(0x2A, 1, [1, 2, 3]), context3));
  check("every command this client does not have is refused", [0x00, 0x10, 0x14, 0x1F, 0x2A, 0x2E, 0x2F, 0x30, 0x3F].every((c) => !ok(D.buildMessage(c, 1), context3)));
  check("writes go only to a door that can apply", [D.CMD.begin, D.CMD.data, D.CMD.end, D.CMD.remove, D.CMD.commit].every((c) => !ok(D.buildMessage(c, 1, c === D.CMD.commit ? [1] : [0]), { maxMessage: 131072, maxOther: 128, protocol: 2 })));
  check("hello, list, hash, status and abort go to any door", ok(D.buildMessage(D.CMD.hello, 1, [3]), {}) && ok(D.buildMessage(D.CMD.list, 1, [0]), {}) && ok(D.buildMessage(D.CMD.status, 1, []), {}) && ok(D.buildMessage(D.CMD.abort, 1, []), {}));
  check("before hello, 64 bytes at most", !ok(D.buildMessage(D.CMD.list, 1, new Array(60).fill(0)), {}) && ok(D.buildMessage(D.CMD.hash, 1, D.payloads.hashStart("a".repeat(34) + ".pack")), {}));
  check("a message longer than the unit's largest is refused", !ok(D.buildMessage(D.CMD.data, 1, new Uint8Array(200)), { maxMessage: 128, maxOther: 128, protocol: 3 }));
  check("a byte of 0x80 or more inside is refused", !ok([0xF0, 0x7D, 0x4F, 0x46, 0x29, 0x01, 0x80, 0xF7], context3));
  check("a number of 0x40 or more is refused", !ok([0xF0, 0x7D, 0x4F, 0x46, 0x29, 0x40, 0xF7], context3));
  check("a name the loader would not take is refused before anything is built", (() => { try { D.payloads.removeNote("../x.pack"); return false; } catch (e) { return e.kind === "name"; } })());
}

// ---------- 3. the source: what the client leaves out ----------

{
  const src = readFileSync(join(here, "door.mjs"), "utf8");
  const code = src.replace(/^\s*\/\/.*$/gm, "");
  check("no key press over MIDI in the client", !/PRESS_T1|0xB0/.test(src));
  check("no speed test in the client", !/\bsink\b|0x2A/i.test(code));
  check("no test stop and no visit mode in the client", !/testStop|commit 02|visit/i.test(code));
  const prefix = src.split("\n").filter((l) => /0x00,\s*0x20,\s*0x76/i.test(l));
  check("the maker's prefix is written once, as the prefix the check refuses", prefix.length === 1 && /const REFUSED_PREFIX/.test(prefix[0]) && (src.match(/REFUSED_PREFIX/g) || []).length === 2);
  check("io.send is called in one place, after the pace and the check", (src.match(/io\.send\(/g) || []).length === 1 &&
    src.indexOf("const since = this.io.now() - this.lastSend.at;") < src.indexOf("const why = checkMessage(bytes, this.context());") &&
    src.indexOf("const why = checkMessage(bytes, this.context());") < src.indexOf("this.io.send(bytes);"));
  check("only ports named OP-1", /export function isOp1PortName\(name\) \{ return typeof name === "string" && name\.toLowerCase\(\)\.includes\("op-1"\); \}/.test(src));
  check("the client loads nothing (no fetch, no import but none)", !/\bfetch\s*\(|\bimport\s*\(|^import /m.test(src));
}

// ---------- 4. a model of a unit with the door (protocol 3) ----------

const OS_173 = 0x1AEB34D1;
function le32(v) { return [v & 255, (v >>> 8) & 255, (v >>> 16) & 255, (v >>> 24) & 255]; }
function answer(command, number, status, payload = []) {
  const p = D.pack(Uint8Array.from(payload));
  return Uint8Array.from([0xF0, 0x7D, 0x4F, 0x46, (command & 0x3F) | 0x40, number, status, ...p, 0xF7]);
}
const isPackName = (n) => D.checkName(n) === null;
const byBytes = (a, b) => (a < b ? -1 : a > b ? 1 : 0);

class UnitModel {
  constructor(files, options = {}) {
    this.pk = new Map(Object.entries(files));
    this.pkin = new Map();                 // name -> { data, checked }
    this.removals = new Set();
    this.osId = options.osId ?? OS_173;
    this.base = options.base ?? 25;
    this.notReady = options.notReady ?? 0; // list and hash answer 13 this many times after a start
    this.drop = new Set();                 // the numbers of messages whose answer is lost
    this.received = [];                    // every message, as it came
    this.state = 0; this.outcome = 0; this.aState = 0; this.aOutcome = 0; this.counts = null; this.since = 0; this.t1 = false;
    this.xfer = null; this.lastX = { state: 0, outcome: 0, name: "", size: 0, received: 0, checked: 0 };
    this.hashing = null; this.restartAsked = false; this.messages = 0; this.answers = 0;
    this.noDoor = !!options.noDoor; this.noUnit = !!options.noUnit;
    this.build = options.build ?? 5;       // the door's build, hello's field 58
    this.tail = options.tail ?? null;      // door build 7: { generation, most, room }, hello's tail of 8 to hello 04 (none: a door before build 7)
    this.logs = options.logs ?? [];        // the log files, newest first: { name, data }
    this.logsNotReady = 0;                 // logs and logread answer 13 this many times
    this.logReads = [];                    // every logread: { name, offset, want }
    this.pf = new Map(Object.entries(options.pf ?? {}));   // door build 9: the files of packs' folders, path under user/pf/ -> bytes
    this.pfOther = new Map();              // a path on the disk that is a "file" or a "folder" with no bytes of ours (17.6's refusals)
    this.placedOrder = [];                 // the paths placed by the last apply, in order
    // section 18 (door build 10): the messages come by Bluetooth. hello 06 answered with 92 bytes (way 1, 6 in flight,
    // answers of 241 at most); the largest message 252, sink's 214, the piece 210; every answer at most 241 bytes on the
    // wire (list and logs give fewer entries, logread fewer bytes); a message above 252 never reaches the door.
    this.bt = options.way === "bluetooth";
    this.connection = options.connection ?? 1;
    this.lose = new Set(options.lose ?? []); // the link loses the k-th message it is sent (from 1); the answers keep their order
    this.linkCount = 0; this.lostOnLink = [];
    this.loseAnswer = null;                // (message, answer) -> true: that answer never reaches the page
    this.tooLongIn = 0; this.tooLongOut = []; // Bluetooth: messages above 252 bytes, answers above 241
    this.gave = [];                        // every answer given: { cmd, status }
    this.tape = null;                      // { at, ms }: the tape moves for ms from the first piece at or past offset at
    this.clock = 0;                        // the model's time, moved by tick
  }
  // the most entries of a list or logs answer (at least one), or the most bytes of a logread, within 241 bytes on the wire
  fit(head, items) {
    if (!this.bt || !items.length) return items.length;
    let n = 0, total = head;
    while (n < items.length && 8 + D.packedLength(total + items[n]) <= 241) total += items[n++];
    return Math.max(1, n);
  }
  start() {                                // a start: the waiting folder emptied, the marks forgotten
    this.pkin.clear(); this.removals.clear(); this.state = 0; this.aState = 0; this.aOutcome = 0; this.counts = null; this.t1 = false;
    this.xfer = null; this.hashing = null; this.restartAsked = false; this.notReady = this.notReadyAfterStart ?? 0;
  }
  tick(ms) {
    this.since += ms;
    this.clock += ms;
    if (this.state === 2 && this.autoT1 && this.since >= 600) { this.state = 6; this.aState = 2; this.since = 0; }
    else if (this.state === 6 && this.since >= 250) { this.apply(); }
  }
  apply() {                                // the change, as the unit makes it: removals first, then each file, base.pack last
    for (const n of this.removals) this.pk.delete(n);
    // 17.7: every file for a pack's folder after the removals, before the pack files
    this.placedOrder = [...this.pkin.keys()].filter((n) => this.pkin.get(n).checked && this.pkin.get(n).forFolder);
    for (const n of this.placedOrder) { this.pf.set(n, this.pkin.get(n).data); this.pkin.delete(n); }
    const names = [...this.pkin.keys()].filter((n) => this.pkin.get(n).checked).sort((a, b) => (a === "base.pack") - (b === "base.pack"));
    this.order = names.slice();
    for (const n of names) this.pk.set(n, this.pkin.get(n).data);
    this.moved = names.length; this.removed = this.removals.size;
    this.pkin.clear(); this.removals.clear();
    this.state = 3; this.aState = 4; this.aOutcome = 1;
  }
  listOf(folder) {
    if (folder === 0) return [...this.pk.keys()].sort(byBytes).map((n) => ({ name: n, size: this.pk.get(n).length, flags: isPackName(n) ? 1 : 0 }));
    // 17.5: a file for a pack's folder, its path as the name, bit 7 set and bits 0, 5 and 6 clear
    if (folder === 1) return [...this.pkin.keys()].sort(byBytes).map((n) => ({ name: n, size: this.pkin.get(n).data.length, flags: this.pkin.get(n).forFolder ? 0x80 | (this.pkin.get(n).checked ? 8 : 0) : (isPackName(n) ? 1 : 0) | (this.pkin.get(n).checked ? 8 : 0) | (this.pk.has(n) ? 64 : 0) }));
    return [...this.removals].sort(byBytes).map((n) => ({ name: n, size: this.pk.get(n).length, flags: 1 }));
  }
  statusPayload(form) {
    const p = [this.state === 0 && this.hashing ? 1 : this.state, this.outcome, 0, 0, ...le32(this.hashing ? this.hashing.size : 0), ...le32(this.hashing ? this.hashing.done : 0), ...le32(this.messages), ...le32(this.answers), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    if (form < 2) return p;
    const x = this.xfer || this.lastX, xname = bytesOf(x.name || "");
    p.push(this.xfer ? this.xfer.state : 0, this.lastX.outcome, [...this.pkin.values()].filter((f) => f.checked).length, xname.length, ...le32(x.size || 0), ...le32(x.received || 0), ...le32(x.checked || 0), ...le32(1391116), ...xname);
    if (form < 3) return p;
    const c = this.counts || { moves: 0, removals: 0, bytes: 0 };
    p.push(this.aState, this.aOutcome, c.moves, this.aState >= 3 ? c.moves : 0, c.removals, this.aState >= 4 ? c.removals : 0, this.aState >= 4 ? c.moves : 0, 0, ...le32(c.bytes), ...le32(this.aState >= 3 ? c.bytes : 0), this.removals.size, 0, 0, 0);
    return p;
  }
  receive(m) {
    if (this.swallowNext && this.swallowNext(m)) { this.swallowNext = null; return []; }   // one message lost whole
    if (this.bt) {
      this.linkCount++;
      if (this.lose.has(this.linkCount)) { this.lostOnLink.push(Uint8Array.from(m)); return []; }
      if (m.length > 252) { this.tooLongIn++; return []; }
    }
    this.received.push(Uint8Array.from(m));
    if (this.noUnit) return [];
    if (same(m, D.IDENTITY_REQUEST)) return [Uint8Array.from([0xF0, 0x7E, 0x00, 0x06, 0x02, 0x7D, 0x00, 0x00, 0x00, 0xF7])];   // an identity answer (a made-up maker)
    if (this.noDoor || m[0] !== 0xF0 || m[1] !== 0x7D) return [];
    const cmd = m[4], num = m[5];
    const u = D.unpack(m.subarray(6, m.length - 1));
    const p = u.bytes;
    this.messages++;
    const out = this.answerFor(cmd, num, p);
    if (!out) return [];
    if (this.bt && out.length > 241) this.tooLongOut.push(out.length);
    this.gave.push({ cmd, status: out[6] });
    if (this.loseAnswer && this.loseAnswer(m, out)) return [];
    if (this.drop.has(num) && this.dropOnce !== num) { this.dropOnce = num; return []; }
    this.answers++;
    return [out];
  }
  answerFor(cmd, num, p) {
    const A = (status, payload) => answer(cmd, num, status, payload);
    if (this.state === 3) { this.restartAsked = true; return A(10); }
    if (cmd === D.CMD.hello) {
      const rel = [...bytesOf("0.7")]; while (rel.length < 16) rel.push(0);
      const bt = this.bt;                  // 18.3: over Bluetooth fields 24, 28 and 44 are that way's
      const payload = [3, 1, this.base & 255, this.base >> 8, ...rel, ...le32(this.osId), ...le32(bt ? 252 : 131072), ...le32(bt ? 214 : 114681), ...le32(128), ...le32(16384), 8, this.state, 0, 0,
        ...le32(bt ? 210 : 16384), ...le32(4194304), ...le32(8388608), 32, [...this.pkin.values()].filter((f) => f.checked).length, this.build, 0, 32, this.removals.size, 0xDC, 0x05, 0, 0, 0, 0];
      if (this.tail && p.length === 1 && p[0] >= 4) payload.push(this.tail.generation, 0, this.tail.most & 255, this.tail.most >> 8, ...le32(this.tail.room));
      // 17.2: hello 05 to a door of build 9: 8 bytes more, the largest file place takes, the most bytes and parts of a path, 0
      if (this.tail && this.build >= 9 && p.length === 1 && p[0] >= 5) payload.push(...le32(33554432), 39, 4, 0, 0);
      // 18.3: hello 06 to a door of build 10: 8 bytes more, the way, the most in flight, the longest answer, the connection
      if (this.tail && this.build >= 10 && p.length === 1 && p[0] >= 6) payload.push(bt ? 1 : 0, bt ? 6 : 1, bt ? 241 : 0, 0, bt ? this.connection : 0, 0, 0, 0);
      return A(this.state === 2 ? 7 : this.state === 6 ? 14 : 0, payload);
    }
    if (cmd === D.CMD.status) {
      return A(this.state === 2 ? 7 : this.state === 6 ? 14 : 0, this.statusPayload(p.length ? p[0] : 1));
    }
    if (this.state === 6) return A(14);
    if (this.state === 2 && cmd !== D.CMD.abort) return A(7);
    if ((cmd === D.CMD.list || cmd === D.CMD.hash) && this.notReady > 0) { this.notReady--; return A(13); }
    if (cmd === D.CMD.list) {
      const whole = this.listOf(p.length >= 2 ? p[1] : 0), cap = (this.build ?? 0) >= 8 ? 192 : 64, all = whole.slice(0, cap), first = p[0];
      (this.listFirsts ??= []).push(first);
      if (first > cap - 1) return A(2);
      let page = all.slice(first, first + 8);
      page = page.slice(0, this.fit(4, page.map((e) => 6 + e.name.length)));   // 18.2: fewer entries over Bluetooth
      const payload = [all.length, whole.length - all.length, first, page.length];
      for (const e of page) { const nb = bytesOf(e.name); payload.push(e.flags, ...le32(e.size), nb.length, ...nb); }
      return A(0, payload);
    }
    if (cmd === D.CMD.hash) {
      if (p[0] === 0) {
        const name = String.fromCharCode(...p.subarray(1));
        if (!isPackName(name)) return A(2);
        const data = this.pk.get(name);
        if (!data) return A(11, [...le32(0xFFFFFFFF), ...le32(0)]);
        this.hashing = { name, size: data.length, done: 0 };
      } else if (p[0] === 2) {               // 17.4: hash 02, the path of a file of a pack's folder (build 9)
        if (this.build < 9) return A(1);
        const path = String.fromCharCode(...p.subarray(1));
        (this.hashPaths ??= []).push(path);
        if (D.checkPath(path)) return A(2);
        const data = this.pf.get(path);
        if (!data) return A(11, [...le32(0xFFFFFFFF), ...le32(0)]);
        this.hashing = { name: path, size: data.length, done: 0, pf: true };
      } else if (!this.hashing) return A(5);
      const h = this.hashing, data = h.pf ? this.pf.get(h.name) : this.pk.get(h.name);
      h.done = Math.min(h.size, h.done + 16384);
      if (h.done < h.size) return A(9, [...le32(h.size), ...le32(h.done), ...le32(0), ...le32(0)]);
      this.hashing = null;
      return A(0, [...le32(h.size), ...le32(h.done), ...le32(0), ...le32(0), ...sha(data)]);
    }
    if (cmd === D.CMD.begin || cmd === D.CMD.place) {
      // 17.3: place is begin with a path in place of the name, its size held to hello's field 76
      if (cmd === D.CMD.place && this.build < 9) return A(4);
      if (cmd === D.CMD.place && (p.length < 39 || p.length > 75)) return A(1);
      const size = (p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24)) >>> 0, want = p.slice(4, 36), name = String.fromCharCode(...p.subarray(36));
      if (cmd === D.CMD.place ? D.checkPath(name) !== null : !isPackName(name)) return A(2);
      if (cmd === D.CMD.place && size > 33554432) return A(1);
      (this.opened ??= []).push(name);
      this.removals.delete(name);
      const replaced = this.pkin.has(name);
      this.pkin.delete(name);
      this.xfer = { state: 4, name, size, want, data: new Uint8Array(size), received: 0, checked: 0, forFolder: cmd === D.CMD.place };
      this.lastX = this.xfer;
      return A(0, [...le32(1391116), [...this.pkin.values()].filter((f) => f.checked).length, replaced ? 1 : 0, 0, 0]);
    }
    if (cmd === D.CMD.data) {
      const x = this.xfer, off = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
      if (!x || x.state !== 4) return A(5);
      if (off !== x.received) return A(5, [...le32(x.received), 0, 0, 0, 0, 0, 0, 0, 0]);
      if (this.tape && x.received >= this.tape.at) {    // the tape moves: 12 with received, nothing written
        if (this.tape.until === undefined) this.tape.until = this.clock + this.tape.ms;
        if (this.clock < this.tape.until) return A(12, [...le32(x.received), 0, 0, 0, 0, 0, 0, 0, 0]);
      }
      x.data.set(p.subarray(4), off); x.received += p.length - 4;
      return A(0, [...le32(x.received), 0, 0, 0, 0, 0, 0, 0, 0]);
    }
    if (cmd === D.CMD.end) {
      const x = this.xfer;
      if (!x) return A(5);
      if (p[0] === 0) { x.state = 5; return A(9, [...le32(x.size), ...le32(0), 0, 0, 0, 0, 0, 0, 0, 0]); }
      x.checked = Math.min(x.size, x.checked + 16384);
      if (x.checked < x.size) return A(9, [...le32(x.size), ...le32(x.checked), 0, 0, 0, 0, 0, 0, 0, 0]);
      const got = sha(x.data);
      this.xfer = null;
      this.lastX = { state: 0, outcome: same(got, x.want) ? 1 : 2, name: x.name, size: x.size, received: x.received, checked: x.checked };
      if (!same(got, x.want)) return A(6, [1, ...le32(x.size), ...le32(x.checked), ...got]);
      this.pkin.set(x.name, { data: x.data, checked: true, forFolder: !!x.forFolder });
      return A(0, [...le32(x.size), ...le32(x.checked), 0, 0, 0, 0, 0, 0, 0, 0, ...got]);
    }
    if (cmd === D.CMD.remove) {
      const name = String.fromCharCode(...p.subarray(1));
      if (p[0] === 0) {
        if (name.toLowerCase() === "base.pack") return A(2, [1]);
        if (this.pkin.has(name)) return A(5, [2]);
        if (!this.pk.has(name)) return A(11);
        const had = this.removals.has(name); this.removals.add(name);
        return A(0, [this.removals.size, this.pkin.size, had ? 1 : 0, 0]);
      }
      const had = this.removals.delete(name);
      return A(0, [this.removals.size, this.pkin.size, had ? 1 : 0, 0]);
    }
    if (cmd === D.CMD.abort) {
      if (this.state === 2) { this.state = 0; this.aState = 5; this.aOutcome = 4; return A(0, [2]); }
      if (p[0] === 1) { const n = this.pkin.size; this.pkin.clear(); this.xfer = null; return A(0, [n ? 8 : 0, n]); }
      this.xfer = null;
      return A(0, [0]);
    }
    if (cmd === D.CMD.commit) {
      const waiting = [...this.pkin.values()].filter((f) => f.checked);
      if (!waiting.length && !this.removals.size) return A(5, [3]);
      // 17.6: for each file of a pack's folder, a part of its path but the last a file (0B), the path itself a folder (0C)
      for (const [path, f] of this.pkin) {
        if (!f.forFolder || !f.checked) continue;
        const parts = path.split("/");
        for (let k = 1; k < parts.length; k++) if (this.pfOther.get(parts.slice(0, k).join("/")) === "file" || this.pf.has(parts.slice(0, k).join("/"))) return A(15, [0x0B, ...bytesOf(path)]);
        if (this.pfOther.get(path) === "folder") return A(15, [0x0C, ...bytesOf(path)]);
      }
      const packs = [...this.pkin.entries()].filter(([, f]) => f.checked && !f.forFolder), places = [...this.pkin.entries()].filter(([, f]) => f.checked && f.forFolder);
      const replacing = packs.filter(([n]) => this.pk.has(n)).length;
      const bytes = waiting.reduce((s, f) => s + f.data.length, 0);
      this.counts = { moves: waiting.length, removals: this.removals.size, bytes };
      this.state = 2; this.aState = 1; this.since = 0;
      const head = [packs.length - replacing, replacing, this.removals.size, this.pkin.has("base.pack") ? 1 : 0, ...le32(bytes)];
      return A(0, this.build >= 9 ? [...head, places.length, places.filter(([n]) => this.pf.has(n)).length, 0, 0] : head);
    }
    if (cmd === D.CMD.logs || cmd === D.CMD.logread) {
      if (this.build < 6) return A(4);
      if (this.logsNotReady > 0) { this.logsNotReady--; return A(13); }
    }
    if (cmd === D.CMD.logs) {
      const first = p[0];
      let page = this.logs.slice(first, first + 8);
      page = page.slice(0, this.fit(4, page.map((f) => 5 + f.name.length)));    // 18.2: fewer names over Bluetooth
      const payload = [this.logs.length & 255, this.logs.length >> 8, first, page.length];
      for (const f of page) { const nb = bytesOf(f.name); payload.push(...le32(f.data.length), nb.length, ...nb); }
      return A(0, payload);
    }
    if (cmd === D.CMD.logread) {
      const offset = (p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24)) >>> 0, want = p[4] | (p[5] << 8), name = String.fromCharCode(...p.subarray(6));
      if (!/^log_.*\.txt$/.test(name)) return A(2);                    // a name outside the log files' rule
      const f = this.logs.find((x) => x.name === name);
      if (!f) return A(11, [...le32(0xFFFFFFFF), ...le32(offset)]);    // a log not there: its size unreadable
      this.logReads.push({ name, offset, want });
      const from = Math.min(offset, f.data.length), to = Math.min(f.data.length, offset + want);
      const n = to > from ? this.fit(8, new Array(to - from).fill(1)) : 0;      // 18.2: fewer bytes over Bluetooth
      return A(0, [...le32(f.data.length), ...le32(offset), ...f.data.subarray(from, from + n)]);
    }
    return A(4);
  }
}

// The page's side of the model: a clock that only moves when the client waits, and the breaches of the pace.
function bench(unit) {
  const b = { t: 0, queue: [], sent: [], breaches: [], released: 0, letGo: [], pendingSince: null, stop: false };
  b.io = {
    send(bytes) {
      if (b.pendingSince !== null && b.t - b.pendingSince < 2000) b.breaches.push("a message " + (b.t - b.pendingSince) + " ms after one with no answer");
      b.sent.push(Uint8Array.from(bytes));
      b.pendingSince = b.t;
      for (const a of unit.receive(Uint8Array.from(bytes))) b.queue.push({ data: a, at: b.t });
    },
    async next(ms) {
      if (b.queue.length) { b.pendingSince = null; return b.queue.shift(); }
      b.t += ms; unit.tick(ms);
      return null;
    },
    now: () => b.t,
    async sleep(ms) { b.t += ms; unit.tick(ms); },
    stopped: () => b.stop,
    release() { b.released++; },
    letGo(why) { b.letGo.push(why); },
  };
  return b;
}

function pack3(name, size, seed) {
  const d = new Uint8Array(size);
  for (let i = 0; i < size; i++) d[i] = (i * 7 + seed) & 255;
  return d;
}

// ---------- 4b. the loader's room from hello: a door of build 7 says it, an older one answers 04 as 03 ----------

{
  const files = { "base.pack": pack3("base", 1000, 1) };
  const seven = new UnitModel(files, { build: 7, tail: { generation: 2, most: 128, room: 16777216 } });
  const c7 = new D.DoorClient(bench(seven).io);
  const r7 = await c7.connect();
  const sent7 = seven.received.find((m) => m[4] === D.CMD.hello);
  check("a door of build 7: hello 05 sent, answered as 04 with its tail, taken into the limits", r7.kind === "door" && sent7 && sent7[7] === 5 && c7.hello.canPlace === false && c7.hello.loaderGeneration === 2 && c7.limits.packsMost === 128 && c7.limits.packRoom === 16777216 && c7.protocol === 3,
    JSON.stringify(c7.limits));
  const six = new UnitModel(files, { build: 6 });
  const c6 = new D.DoorClient(bench(six).io);
  const r6 = await c6.connect();
  check("a door before build 7: hello 05 answered with 68 bytes, the loader N1's numbers", r6.kind === "door" && c6.protocol === 3 && c6.hello.loaderSaid === false && c6.limits.packsMost === 32 && c6.limits.packRoom === 2031616);
}

// ---------- 4c. a folder of more than 64 files: door build 8 lists 192, an older door 64 and says the rest ----------

{
  const files = {};
  for (let i = 0; i < 100; i++) files["p" + String(i).padStart(3, "0") + ".pack"] = pack3("p" + i, 64, i + 1);
  const eight = new UnitModel(files, { build: 8, tail: { generation: 2, most: 128, room: 16777216 } });
  const c8 = new D.DoorClient(bench(eight).io);
  await c8.connect();
  const L8 = await c8.listPacks(0);
  check("door build 8: all 100 files listed, past index 63", L8.total === 100 && L8.beyond === 0 && L8.entries.length === 100, L8.total + " " + L8.entries.length);
  const seven = new UnitModel(files, { build: 7, tail: { generation: 2, most: 128, room: 16777216 } });
  const c7 = new D.DoorClient(bench(seven).io);
  await c7.connect();
  const L7 = await c7.listPacks(0);
  check("door build 7: 64 files listed, the other 36 said as beyond, no index past 63 asked", L7.total === 64 && L7.beyond === 36 && L7.entries.length === 64 &&
    Math.max(...seven.listFirsts) <= 63 && Math.max(...eight.listFirsts) > 63, L7.total + " " + L7.beyond + " " + L7.entries.length);
}

// ---------- 5. the whole change against the model ----------

{
  const files = { "base.pack": pack3("base", 181866, 1), "fx train.pack": pack3("fx", 426794, 2), "lfo.pack": pack3("lfo-old", 375000, 3), "wink.pack": pack3("wink", 2130, 4) };
  const unit = new UnitModel(files, { notReady: 3 });
  unit.autoT1 = true;
  const b = bench(unit);
  const client = new D.DoorClient(b.io);
  const c = await client.connect();
  check("connect: the door answers protocol 3 on OS 1.7.3", c.kind === "door" && client.protocol === 3 && D.firmwareOf(c.hello.osId) === "1.7.3" && client.limits.piece === 16384);
  const L = await client.listPacks(0);
  check("list after a start: 'not ready' asked again, then the four files", L.total === 4 && unit.notReady === 0, JSON.stringify(L.entries.map((e) => e.name)));
  const hashes = [];
  for (const e of L.entries) hashes.push(await client.hashPack(e.name));
  check("hash of every file, slice by slice, each the file's SHA-256", hashes.every((h) => h.sha256 === sha(files[h.name]).toString("hex")));
  const newLfo = pack3("lfo-new", 381000, 9), sidechain = pack3("sidechain", 104062, 5);
  const many = { files: Array.from({ length: 33 }, (_, i) => { const d = pack3("m" + i, 64, 100 + i); return { name: "m" + String(i).padStart(2, "0") + ".pack", data: d, sha256: sha(d) }; }), remove: [] };
  const before = unit.received.length;
  const tooMany = await client.changePacks(many, { firmware: "1.7.3", saveRecord: () => true });
  check("33 packs to go on: refused before anything is sent, with the door's 32", tooMany.stage === "refused" && tooMany.words === "At most 32 packs can go on in one go. Untick a few, send, and then send the rest." && unit.received.length === before, tooMany.words);
  // the rest of a change over the door's caps (packs-live.mjs rule 14) rides in the plan for the record alone
  const rest = { add: ["p39"], update: ["lfo"], picked: [], remove: ["x38.pack"], repair: [] };
  const plan = { files: [{ name: "lfo.pack", data: newLfo, sha256: sha(newLfo) }, { name: "sidechain.pack", data: sidechain, sha256: sha(sidechain) }], remove: ["wink.pack"], next: rest };
  let kept = null, asked = null;
  const out = await client.changePacks(plan, { firmware: "1.7.3", saveRecord: (r) => { kept = JSON.parse(JSON.stringify(r)); return true; }, onAsked: (x) => { asked = x; } });
  check("the change: applied, the unit restarts", out.stage === "applied" && out.apply.restarting && out.apply.outcome === 1, out.words);
  check("the unit asked with the counts: 1 new, 1 updated, 1 removed", asked && asked.newFiles === 1 && asked.replacing === 1 && asked.removing === 1);
  check("on the answer that says it restarts: the ports given back once, the page leaves once", b.released === 1 && b.letGo.length === 1 && b.letGo[0] === "restart");
  check("the record kept before commit, its phase restarting, for OS 1.7.3", kept && kept.phase === "restarting" && kept.firmware === "1.7.3" && kept.sent.length === 2 && kept.removed[0].name === "wink.pack");
  check("the record keeps the rest of the change by its ids (rule 14), and nothing of it is sent", kept && JSON.stringify(kept.next) === JSON.stringify(rest) &&
    !unit.pk.has("p39.pack") && !unit.pkin.has("p39.pack") &&!(kept.sent || []).some((f) => f.name === "p39.pack"), JSON.stringify(kept && kept.next));
  check("the unit took the removal first and moved the files", !unit.pk.has("wink.pack") && same(unit.pk.get("lfo.pack"), newLfo) && same(unit.pk.get("sidechain.pack"), sidechain));
  const commits = b.sent.filter((m) => m[0] === 0xF0 && m[1] === 0x7D && m[4] === D.CMD.commit);
  check("commit sent once, with 01", commits.length === 1 && same(D.unpack(commits[0].subarray(6, commits[0].length - 1)).bytes, [1]));
  const order = b.sent.filter((m) => m[1] === 0x7D && (m[4] === D.CMD.remove || m[4] === D.CMD.begin)).map((m) => m[4]);
  check("the removal marked before the first file is sent", order[0] === D.CMD.remove && order.slice(1).every((x) => x === D.CMD.begin));
  // the start, and the page back
  unit.notReadyAfterStart = 2;
  unit.start();
  const r = await D.reachDoorAgain(client, { takePorts: () => true, setTimer: () => 0, clearTimer: () => {}, onSlow: () => {} });
  check("back: the door found again", r.kind === "door");
  const after = await client.checkAfterRestart(kept);
  check("back: every file installed and the removal made", after.verdict && after.verdict.allGood, JSON.stringify(after.verdict));
  check("the pace held all through", b.breaches.length === 0, b.breaches.join("; "));
  check("nothing sent but the door's messages and the identity request", b.sent.every((m) => (m[0] === 0xF0 && m[1] === 0x7D) || same(m, D.IDENTITY_REQUEST)));
  check("never a message to the maker's own service", b.sent.every((m) => !(m[0] === 0xF0 && m[1] === 0x00 && m[2] === 0x20 && m[3] === 0x76)));
  const commands = new Set(b.sent.filter((m) => m[1] === 0x7D).map((m) => m[4]));
  check("only the commands the client has", [...commands].every((x) => [0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29].includes(x)), [...commands].join(","));
}

// ---------- 6. a lost answer, commit lost, T2, a refusal, no door, no unit ----------

{
  const unit = new UnitModel({ "base.pack": pack3("b", 5000, 1), "lfo.pack": pack3("l", 40000, 2) });
  const b = bench(unit);
  const client = new D.DoorClient(b.io);
  await client.connect();
  unit.drop.add(client.number);                              // the next message's answer is lost once
  const L = await client.listPacks(0);
  const statusAfter = b.sent.slice(-3).map((m) => m[4]);
  check("a lost answer: status after two seconds, then the message again", L.total === 2 && statusAfter[0] === D.CMD.list && statusAfter[1] === D.CMD.status && statusAfter[2] === D.CMD.list);
  check("a lost answer: the pace held", b.breaches.length === 0, b.breaches.join("; "));
  unit.notReady = 2;
  const h = await client.hashPack("lfo.pack");
  check("'not ready' to hash asked again", h.sha256 === sha(unit.pk.get("lfo.pack")).toString("hex") && unit.notReady === 0);
  // commit's answer lost: never sent again, the status decides
  const data = pack3("x", 3000, 7);
  const before = b.sent.length;
  unit.drop.clear();
  const plan = { files: [{ name: "extra.pack", data, sha256: sha(data) }], remove: [] };
  let asking = 0;
  const p = client.changePacks(plan, { firmware: "1.7.3", saveRecord: () => true, onState: (s) => { if (s.status === 7) asking++; }, wantsCancel: () => asking >= 2 });
  // the commit is the first message after the file's check; its number is not known beforehand: drop by command instead
  const realReceive = unit.receive.bind(unit);
  let droppedCommit = false;
  unit.receive = (m) => { const a = realReceive(m); if (!droppedCommit && m[4] === D.CMD.commit) { droppedCommit = true; return []; } return a; };
  const out = await p;
  unit.receive = realReceive;
  const commits = b.sent.slice(before).filter((m) => m[1] === 0x7D && m[4] === D.CMD.commit);
  check("commit's answer lost: commit never sent again", droppedCommit && commits.length === 1 && out.apply.commitLost);
  check("cancelled from the page while it asked: nothing changed, the files still wait", out.stage === "ended" && out.apply.outcome === 4 && /stay on your OP-1/.test(out.words) && unit.pkin.has("extra.pack"), out.words);
  // a refusal: nothing to apply
  unit.pkin.clear();
  const ap = await client.applyPacks({});
  check("a refusal said in words, nothing changed", ap.refused && /nothing to change/.test(ap.words));
  // no door: the unit answers the identity request only
  const quiet = new UnitModel({}, { noDoor: true });
  const c2 = await new D.DoorClient(bench(quiet).io).connect();
  check("no door: told from no unit by the identity request", c2.kind === "no door");
  const none = new UnitModel({}, { noUnit: true });
  const c3 = await new D.DoorClient(bench(none).io).connect();
  check("no unit: nothing answers", c3.kind === "no unit");
  // a door of another firmware: the client says which
  const other = new UnitModel({}, { osId: 0xD67577F9 });
  const c4 = await new D.DoorClient(bench(other).io).connect();
  check("a door for OS 1.7.0: the client says so", c4.kind === "door" && D.firmwareOf(c4.hello.osId) === "1.7.0");
}

// ---------- 7. the record in the browser's storage, one a firmware ----------

{
  const store = new Map();
  const storage = { getItem: (k) => (store.has(k) ? store.get(k) : null), setItem: (k, v) => store.set(k, v), removeItem: (k) => store.delete(k) };
  const rec = D.makeRecord({ firmware: "1.7.3", sent: [{ name: "lfo.pack", size: 3, sha256: "AB".repeat(32) }], removed: [{ name: "wink.pack", size: 1 }] });
  check("the record saved under a key that names its firmware", D.saveRecord(storage, "1.7.3", rec) && store.has("open-field-change-1.7.3"));
  check("the record read back for its firmware only", D.loadRecord(storage, "1.7.3") !== null && D.loadRecord(storage, "1.7.0") === null);
  check("a pending record before commit and while it restarts", D.recordPending(rec) && D.recordPending(Object.assign({}, rec, { phase: "restarting" })) && !D.recordPending(Object.assign({}, rec, { phase: "checked" })));
  // rule 14: the rest by its ids, each list copied as names, a missing list empty; none without a rest
  const withRest = D.makeRecord({ firmware: "1.7.3", next: { add: ["p39"], remove: ["x38.pack"], other: ["dropped"] } });
  check("a record keeps the rest of a change: its five lists, nothing else, and it reads back", rec.next === null && JSON.stringify(withRest.next) === JSON.stringify({ add: ["p39"], update: [], picked: [], remove: ["x38.pack"], repair: [] }) &&
    D.saveRecord(storage, "1.7.3", withRest) && JSON.stringify(D.loadRecord(storage, "1.7.3").next) === JSON.stringify(withRest.next), JSON.stringify(withRest.next));
  D.saveRecord(storage, "1.7.3", rec);
  const broken = { getItem() { throw new Error("no storage"); }, setItem() { throw new Error("no storage"); }, removeItem() { throw new Error("no storage"); } };
  check("a browser that keeps nothing: no throw", D.saveRecord(broken, "1.7.3", rec) === false && D.loadRecord(broken, "1.7.3") === null && D.forgetRecord(broken, "1.7.3") === false);
  const v = D.holdToRecord(rec, { entries: [{ name: "lfo.pack", size: 3, isPack: true }, { name: "wink.pack", size: 1, isPack: true }] }, [{ name: "lfo.pack", sha256: "ab".repeat(32) }]);
  check("held to the record: lfo installed, wink still there", v.files[0].verdict === "installed" && v.removed[0].verdict === "still there" && !v.allGood);
  const steps = [];
  const done = D.letGoOfMidi({ keepRecord: (w) => steps.push("record " + w), releasePorts: () => steps.push("ports"), dropAccess: () => steps.push("access"), follow: (w) => steps.push("follow " + w) }, "power");
  check("letting go: the record, the ports, the access, then the page follows the restart", steps.join(",") === "record power,ports,access,follow power" && done.join(",") === "record,ports,access,follow", steps.join(","));
  const steps2 = [];
  const done2 = D.letGoOfMidi({ keepRecord: () => { throw new Error("no storage"); }, releasePorts: () => steps2.push("ports"), dropAccess: () => steps2.push("access"), follow: (w) => steps2.push("follow " + w) });
  check("letting go: a step that fails doesn't stop the others, and a restart is followed by default", steps2.join(",") === "ports,access,follow restart" && done2[0].startsWith("record failed") && done2.length === 4);
  check("nothing navigates any more: no after.html address in the client", D.AFTER_PAGE === undefined && D.afterPageUrl === undefined);
}

// ---------- 7b. the page's MIDI in a frame of its own (MidiFrame), and the look after a restart ----------
// On Windows, Chrome kept a stale OP-1 when a page's MIDI session lived across the unit's restart; leaving the page
// ended that session. The page now asks through a hidden frame and removes it instead. A made-up document here: each
// frame made is kept, and once in the body it gets a window whose navigator answers when the test says so; the page's
// own navigator counts any ask, which must never come.

{
  function madeUpDocument({ midi = true } = {}) {
    const doc = { frames: [], pageAsks: 0 };
    doc.defaultView = { navigator: { requestMIDIAccess: () => { doc.pageAsks++; return Promise.resolve({ page: true }); } } };
    doc.body = {
      children: [],
      appendChild(f) {
        this.children.push(f);
        f.parentNode = this;
        f.contentWindow = { navigator: midi ? { requestMIDIAccess: (o) => { f.asks.push(o); return new Promise((give, refuse) => { f.give = give; f.refuse = refuse; }); } } : {} };
        return f;
      },
    };
    doc.createElement = (tag) => {
      const f = {
        tag, attrs: {}, asks: [], hidden: false, tabIndex: 0, parentNode: null, contentWindow: null,
        setAttribute(k, v) { this.attrs[k] = String(v); },
        remove() { const p = this.parentNode; if (p) { p.children.splice(p.children.indexOf(this), 1); this.parentNode = null; this.contentWindow = null; } },
      };
      doc.frames.push(f);
      return f;
    };
    return doc;
  }
  const settle = async () => { for (let i = 0; i < 10; i++) await Promise.resolve(); };
  const rejection = async (p) => { try { await p; return null; } catch (e) { return e; } };

  const doc = madeUpDocument();
  const mf = new D.MidiFrame(doc);
  check("MidiFrame: no frame before the first ask", mf.held === false && doc.body.children.length === 0 && doc.frames.length === 0);
  const ask1 = mf.access({ sysex: true });
  const f1 = doc.frames[0];
  check("an ask makes one hidden frame in the page's body: hidden, aria-hidden, out of the tab order, MIDI allowed",
    doc.frames.length === 1 && f1.tag === "iframe" && doc.body.children.length === 1 && doc.body.children[0] === f1 &&
    f1.hidden === true && f1.attrs["aria-hidden"] === "true" && f1.tabIndex === -1 && f1.attrs.allow === "midi" && mf.held);
  check("the access asked of the frame's navigator with sysex, never of the page's", f1.asks.length === 1 && f1.asks[0].sysex === true && doc.pageAsks === 0);
  const a1 = { name: "access 1" };
  f1.give(a1);
  check("the frame's access is the one it gave, and the frame stays while the access is held", (await ask1) === a1 && mf.held && f1.parentNode === doc.body);
  mf.drop();
  check("drop removes the frame", doc.body.children.length === 0 && f1.parentNode === null && mf.held === false);

  const ask2 = mf.access({ sysex: true });
  const f2 = doc.frames[1];
  const ask3 = mf.access({ sysex: true });
  const f3 = doc.frames[2];
  const e2 = await rejection(ask2);
  check("a new frame each ask, one at a time: a second ask removes the first frame, whose ask rejects (AbortError)",
    f2 !== f1 && f3 !== f2 && doc.body.children.length === 1 && doc.body.children[0] === f3 && f2.parentNode === null && e2 && e2.name === "AbortError" && f3.asks.length === 1);

  mf.drop();
  const e3 = await rejection(ask3);
  const late = { name: "late" };
  f3.give(late);
  await settle();
  const ask4 = mf.access({ sysex: true });
  const f4 = doc.frames[3];
  const a4 = { name: "access 4" };
  f4.give(a4);
  const got4 = await ask4;
  check("an ask pending when the frame is dropped rejects (AbortError), and its access coming later is never used",
    e3 && e3.name === "AbortError" && f3.parentNode === null && got4 === a4 && got4 !== late && doc.body.children.length === 1 && doc.body.children[0] === f4);
  mf.drop();

  const ask5 = mf.access({ sysex: true });
  const f5 = doc.frames[4];
  const no = new Error("refused"); no.name = "NotAllowedError";
  f5.refuse(no);
  const e5 = await rejection(ask5);
  check("a refusal comes through as the browser's own, and its frame goes", e5 === no && !mf.held && doc.body.children.length === 0);

  const bare = madeUpDocument({ midi: false });
  const mf2 = new D.MidiFrame(bare);
  const e6 = await rejection(mf2.access({ sysex: true }));
  check("a frame's navigator with no requestMIDIAccess: the ask throws (no MIDI), no frame kept", e6 && e6.message === D.NO_MIDI && !mf2.held && bare.body.children.length === 0 && bare.pageAsks === 0);
  check("a drop with no frame does nothing", (() => { try { mf2.drop(); mf2.drop(); return !mf2.held; } catch (e) { return false; } })());

  // the ask's time limit, on made-up timers that are kept until they fire or are cleared: none may outlive its ask
  const timers = { live: new Map(), seq: 0, set: [] };
  timers.setTimer = (fn, ms) => { const id = ++timers.seq; timers.live.set(id, fn); timers.set.push(ms); return id; };
  timers.clearTimer = (id) => { timers.live.delete(id); };
  timers.fire = () => { for (const [id, fn] of [...timers.live]) { timers.live.delete(id); fn(); } };
  const tdoc = madeUpDocument();
  const tf = new D.MidiFrame(tdoc, timers);
  check("an ask's time limit is ferret's, 15 s", D.MIDI_ASK_MS === 15000);
  const t1 = tf.access({ sysex: true });
  const ft1 = tdoc.frames[0];
  check("an ask sets one timer, of 15 s by default, and asks the browser with sysex alone",
    timers.live.size === 1 && timers.set[0] === 15000 && ft1.asks.length === 1 && ft1.asks[0].sysex === true && !("timeoutMs" in ft1.asks[0]));
  timers.fire();
  const et1 = await rejection(t1);
  check("no access within the limit: the ask rejects with a TimeoutError and its frame is dropped",
    et1 instanceof Error && et1.name === "TimeoutError" && !tf.held && tdoc.body.children.length === 0 && ft1.parentNode === null && timers.live.size === 0, et1 && et1.name);
  ft1.give({ name: "too late" });
  await settle();
  const t2 = tf.access({ sysex: true, timeoutMs: 500 });
  const ft2 = tdoc.frames[1];
  check("options.timeoutMs sets the limit and is not passed to the browser", timers.set[1] === 500 && timers.live.size === 1 && ft2.asks[0].sysex === true && !("timeoutMs" in ft2.asks[0]));
  const at2 = { name: "in time" };
  ft2.give(at2);
  check("an access in time: the ask resolves with it, the frame kept, no timer left", (await t2) === at2 && tf.held && tdoc.body.children.length === 1 && timers.live.size === 0);
  tf.drop();
  const t3 = tf.access({ sysex: true });
  const no3 = new Error("refused"); no3.name = "NotAllowedError";
  tdoc.frames[2].refuse(no3);
  check("a refusal: the browser's own error, the frame dropped, no timer left", (await rejection(t3)) === no3 && !tf.held && timers.live.size === 0);
  const t4 = tf.access({ sysex: true });
  const pendingTimers = timers.live.size;
  tf.drop();
  const et4 = await rejection(t4);
  check("a drop while it asks: AbortError, no timer left", pendingTimers === 1 && et4 && et4.name === "AbortError" && timers.live.size === 0);
  const t5 = tf.access({ sysex: true });
  const t6 = tf.access({ sysex: true });
  const et5 = await rejection(t5);
  const between = timers.live.size;
  tf.drop();
  const et6 = await rejection(t6);
  check("a second ask drops the first and clears its timer; the second's goes with its drop",
    et5 && et5.name === "AbortError" && between === 1 && et6 && et6.name === "AbortError" && timers.live.size === 0 && tdoc.body.children.length === 0);
  timers.fire();
  check("no timer fires after its ask ended: nothing was left to fire", timers.live.size === 0 && !tf.held);

  const code = readFileSync(join(here, "door.mjs"), "utf8").replace(/^\s*\/\/.*$/gm, "");
  check("door.mjs never reaches the page's navigator: MIDI only through the frame's window", !/(^|[^.\w])navigator\b/m.test(code) && code.includes("frame.contentWindow ? frame.contentWindow.navigator : null"));

  // the look after a restart: takePorts may ask for MIDI (async); after each try that didn't end the look, missed()
  const unit = new UnitModel({ "base.pack": pack3("b", 3000, 1) });
  const b = bench(unit);
  const client = new D.DoorClient(b.io);
  const events = [];
  let call = 0;
  const r = await D.reachDoorAgain(client, {
    takePorts: async () => {
      call++;
      await settle();
      unit.noUnit = call === 2; unit.noDoor = call === 3;
      events.push("take " + call);
      return call >= 2;                                  // the first try: no ports yet
    },
    missed: () => events.push("missed"),
    setTimer: () => 0, clearTimer: () => {}, onSlow: () => {},
  });
  check("looking again with an async takePorts: no ports, no unit and a first no door each a miss, then the door",
    r.kind === "door" && r.tries === 3 && events.join(",") === "take 1,missed,take 2,missed,take 3,missed,take 4", events.join(",") + " " + r.kind + " " + r.tries);
  const quiet = new UnitModel({}, { noDoor: true });
  const missedQuiet = [];
  const rq = await D.reachDoorAgain(new D.DoorClient(bench(quiet).io), { takePorts: async () => true, missed: () => missedQuiet.push(1), setTimer: () => 0, clearTimer: () => {}, onSlow: () => {} });
  check("a second no door ends the look, after one miss", rq.kind === "no door" && rq.tries === 2 && missedQuiet.length === 1);
  const gone = new UnitModel({});
  const bg = bench(gone);
  let misses = 0;
  const rg = await D.reachDoorAgain(new D.DoorClient(bg.io), { takePorts: async () => false, missed: () => misses++, setTimer: () => 0, clearTimer: () => {}, onSlow: () => {} }, { giveUpMs: 5000 });
  check("no ports until the limit: a miss each second, then no unit", rg.kind === "no unit" && rg.tries === 0 && misses === 6 && bg.t === 5000, misses + " " + bg.t);
  const refusedMidi = new Error("refused"); refusedMidi.name = "NotAllowedError";
  const rr = await rejection(D.reachDoorAgain(new D.DoorClient(bench(new UnitModel({})).io), { takePorts: async () => { throw refusedMidi; }, missed: () => {}, setTimer: () => 0, clearTimer: () => {}, onSlow: () => {} }));
  check("a takePorts that throws ends the look with its error (the page's refusal of MIDI)", rr === refusedMidi);
  check("a takePorts that answers at once still works, and missed is optional",
    (await D.reachDoorAgain(new D.DoorClient(bench(new UnitModel({ "base.pack": pack3("b", 3000, 1) })).io), { takePorts: () => true, setTimer: () => 0, clearTimer: () => {}, onSlow: () => {} })).kind === "door");
}

// ---------- 8. list with each file's header (a door of build 5, base 25: the protocol's section 14) ----------

{
  const N1_HEADERS = ["F0 7D 4F 46 21 01 00 00 00 02 F7", "F0 7D 4F 46 61 01 00 60 08 00 00 08 01 1C 04 00 01 00 0D 38 20 74 72 00 61 63 6B 73 2E 70 61 40 63 6B 07 00 00 00 51 02 34 6B 1A 08 38 20 74 40 72 61 63 6B 73 01 64 01 23 01 00 09 62 61 73 00 65 2E 70 61 63 6B 11 28 00 00 00 51 34 6B 1A 00 04 62 61 73 65 01 2A 01 03 06 00 0D 66 78 20 00 74 72 61 69 6E 2E 70 00 61 63 6B 0A 00 00 00 05 51 34 6B 1A 08 66 78 00 20 74 72 61 69 6E 01 02 7E 3A 05 00 08 6C 66 00 6F 2E 70 61 63 6B 08 28 00 00 00 51 34 6B 1A 00 03 6C 66 6F 01 71 1C 00 00 00 09 6C 69 73 74 00 2E 70 61 63 6B 01 00 14 00 00 51 34 6B 1A 04 40 6C 69 73 74 01 7E 16 00 01 00 0E 73 69 64 65 00 63 68 61 69 6E 2E 70 00 61 63 6B 07 00 00 00 05 51 34 6B 1A 09 73 69 00 64 65 63 68 61 69 6E 00 01 52 08 00 00 09 77 00 69 6E 6B 2E 70 61 63 20 6B 01 00 00 00 51 34 01 6B 1A 04 77 69 6E 6B 00 01 1D 11 00 00 09 79 00 6F 79 6F 2E 70 61 63 20 6B 01 00 00 00 51 34 01 6B 1A 04 79 6F 79 6F F7"];
  const KINDS = ["F0 7D 4F 46 21 03 00 00 00 02 F7", "F0 7D 4F 46 61 03 00 00 05 00 00 05 01 64 00 00 00 00 08 62 61 64 2E 70 70 61 63 6B 7F 7F 7F 01 7F 00 00 00 00 00 01 03 64 23 01 00 09 62 61 00 73 65 2E 70 61 63 6B 50 11 00 00 00 51 34 6B 00 1A 04 62 61 73 65 00 00 0C 00 00 00 09 6E 6F 00 74 65 73 2E 74 78 74 0F 7F 7F 7F 7F 00 00 00 00 00 00 01 28 00 00 00 00 0A 73 68 6F 72 74 2E 70 70 61 63 6B 7F 7F 7F 01 7F 00 00 00 00 00 01 00 52 08 00 00 27 77 69 00 6E 6B 2D 77 69 74 68 00 2D 61 2D 6E 61 6D 65 00 2D 6F 66 2D 74 68 69 00 72 74 79 2D 6E 69 6E 00 65 2D 62 79 2E 70 61 40 63 6B 01 00 00 00 51 02 34 6B 1A 04 77 69 6E 00 6B F7"];
  check("list with the header: the client builds the message byte for byte", same(D.buildMessage(D.CMD.list, 1, D.payloads.list(0, 0, false, true)), hex(N1_HEADERS[0])));
  check("list with the header: the message for the kinds of entry", same(D.buildMessage(D.CMD.list, 3, D.payloads.list(0, 0, false, true)), hex(KINDS[0])));
  check("list without the header: the bytes as before", same(D.payloads.list(0, 1, true), [0, 1, 1]) && same(D.payloads.list(0), [0]) && same(D.payloads.list(0, 2), [0, 2]));
  const a = D.parseAnswer(hex(N1_HEADERS[1]));
  const L = D.parseList(a.payload, { header: true });
  check("N1's eight with their headers: names, versions, the firmware, the pack names",
    L.total === 8 && L.count === 8 && JSON.stringify(L.entries.map((e) => e.version)) === JSON.stringify([7, 17, 10, 8, 1, 7, 1, 1]) &&
    L.entries.every((e) => e.headerRead && e.osId === 0x1AEB34D1) && L.entries[0].packName === "8 tracks" && L.entries[2].packName === "fx train" && L.entries[1].packName === "base",
    JSON.stringify(L.entries.map((e) => [e.name, e.version, e.packName])));
  const K = D.parseList(D.parseAnswer(hex(KINDS[1])).payload, { header: true });
  const unread = K.entries.filter((e) => !e.headerRead);
  check("every kind of entry: the unreadable ones carry no version, no firmware, no name", unread.length >= 1 && unread.every((e) => e.version === null && e.osId === null && e.packName === null), JSON.stringify(K.entries.map((e) => [e.name, e.version, e.packName])));
  check("every kind of entry: a readable one still reads", K.entries.some((e) => e.headerRead && e.packName === "base"));
  // the client asks for the header only from a door of build 5 or later
  const c = new D.DoorClient({ send() {}, sleep: async () => {}, now: () => 0, stopped: () => false });
  c.protocol = 3; c.hello = { build: 4 };
  check("a door of build 4: no header asked", c.canHeader() === false);
  c.hello = { build: 5 };
  check("a door of build 5: the header asked", c.canHeader() === true);
  c.protocol = 2;
  check("a door of protocol 2: no header asked", c.canHeader() === false);
  // the page's rows take the header's version for a file it does not know by fingerprint
  const files = P.unitFiles({ entries: L.entries.map((e) => Object.assign({}, e)) }, []);
  check("the rows' files carry the header's version and name", files[3].headerVersion === 8 && files[3].headerName === "lfo" && files[3].headerOsId === 0x1AEB34D1);
}

// ---------- 9. the review of base 25: the words of the refusal after another program's MIDI (status 13 with 03) ----------

{
  const r = D.commitRefusal(D.STATUS.folderNotReady, [3]);
  check("status 13 03: the words name the other program and Bluetooth MIDI", r.words === D.OTHER_MIDI_WORDS && r.words.includes("Bluetooth MIDI") && r.words.endsWith("Nothing changed."), r.words);
  check("status 13 otherwise: not ready yet", D.commitRefusal(D.STATUS.folderNotReady, [1]).words.startsWith("Your OP-1 isn't ready yet"));
}

// ---------- 10. the page lets go of the OP-1's MIDI (the owner's fault of 2026-11-20, item 27) ----------
// After connect at the top, a restart into the bootloader and find my OP-1 got no answer, and a reload froze the
// browser: the page held the OP-1's ports while the unit went away. The page's own glue is read here: the ports are
// held only while the page talks, the access is dropped when the unit goes away while the page is idle, and
// everything is given back before find my OP-1 (step 1) and before the install steps open. And the page's port
// handling, lifted out of it, run against a model of the browser's MIDI: a unit that goes away while the page is
// idle leaves no port open and no access.

{
  const page = readFileSync(join(here, "index.html"), "utf8");
  const scripts = [...page.matchAll(/<script\b[^>]*>([\s\S]*?)<\/script>/gi)].map((m) => m[1]);
  const live = scripts.find((s) => s.includes('import * as D from "./door.mjs";')) || "";
  const install = scripts.find((s) => s.includes('import { Session } from "./ferret.mjs";')) || "";
  const part = (src, head, end = "\n  }\n") => { const at = src.indexOf(head); if (at < 0) return ""; const rest = src.slice(at); const stop = rest.indexOf(end); return stop < 0 ? rest : rest.slice(0, stop); };
  const guarded = part(live, "  async function guarded(fn) {");
  const guardedEnd = guarded.slice(guarded.indexOf("    finally {"));
  check("every talk with the unit ends with its ports closed and its access dropped with its frame", guarded.includes("    finally {") && guardedEnd.includes("running = false;") && guardedEnd.includes("if (!leaving) { releasePorts(); dropAccess(); }") && guardedEnd.includes("refreshButtons();"));
  check("the unit gone during a talk, no restart followed: at the talk's end the page does what idle does (unitWentAway)",
    guarded.includes("running = true; goneInTalk = false;") && guardedEnd.includes("const gone = goneInTalk && !leaving;") && guardedEnd.indexOf("if (!leaving) { releasePorts(); dropAccess(); }") < guardedEnd.indexOf("if (gone) unitWentAway();"));
  const onState = part(live, "  function onStateChange(e) {");
  const wentAway = part(live, "  function unitWentAway() {");
  check("a port that goes away is closed at once", /if \(ours\) releasePorts\(\);/.test(onState));
  check("idle, the page drops its MIDI access when the OP-1 goes away", onState.indexOf("if (running || leaving") >= 0 && onState.indexOf("if (running || leaving") < onState.indexOf("unitWentAway();") &&
    wentAway.indexOf("dropAccess();") >= 0 && wentAway.indexOf("dropAccess();") < wentAway.indexOf("watchForUnit();"));
  check("during a talk, an OP-1 port gone is noted (not while the page follows a restart)", onState.includes("if (running && !leaving && (ours || D.isOp1PortName(p.name))) goneInTalk = true;"));
  const letGo = part(live, "  window.openFieldLetGoOfMidi = () => {", "\n  };\n");
  check("the packs section gives back its ports and its access when asked", ["releasePorts();", "dropAccess();", "forgetUnit();"].every((s) => letGo.includes(s)));
  const find = part(install, '  $("find").addEventListener("click", async () => {', "\n  });\n");
  check("find my OP-1 gives every port of the OP-1 back before it talks to the bootloader",
    find.indexOf("letGoOfEveryPort();") >= 0 && find.indexOf("letGoOfEveryPort();") < find.indexOf("session = bootSession();") && find.includes("finally { letGoOfBootloader(); talking = false; }"));
  const boot = part(install, "  function bootSession() {");
  check("the bootloader's talk asks for MIDI in a frame of its own, dropped when the page lets go of the bootloader",
    install.includes('import { MidiFrame } from "./door.mjs";') && install.includes("const bootFrame = new MidiFrame(document);") &&
    boot.includes("return new Session((o) => bootFrame.access(o), ") && !/navigator\.requestMIDIAccess\(/.test(install) &&
    part(install, "  function letGoOfBootloader() {").includes("session = null; }\n    bootFrame.drop();"));
  const every = part(install, "  function letGoOfEveryPort() {");
  check("letting go of every port asks the packs section first", every.includes("if (window.openFieldLetGoOfMidi) window.openFieldLetGoOfMidi();"));
  check("opening the install steps lets go too", part(install, "  function openInstall(scroll = true) {").includes("window.openFieldLetGoOfMidi();"));
  const send = part(live, "  async function sendChange(opts = {}) {");
  check("a change takes the ports again before it sends; the send button runs it as one guarded talk",
    send.indexOf("if (!takePorts()) throw") >= 0 && send.indexOf("if (!takePorts()) throw") < send.indexOf("await client.changePacks(") &&
    live.includes('$("send").addEventListener("click", () => guarded(async () => {\n    endWatch();\n    await sendChange();\n  }));'));

  // The page's port functions, as the page has them, run against a model of the browser's MIDI.
  const fns = ["function closeQuietly(port) {", "function releasePorts() {", "function takePorts() {", "function dropAccess() {", "function forgetUnit() {", "function onStateChange(e) {", "function unitWentAway() {"]
    .map((head) => { const at = live.indexOf("  " + head); if (at < 0) return ""; const rest = live.slice(at); const one = rest.indexOf("\n"); return rest.slice(0, one).trimEnd().endsWith("}") ? rest.slice(0, one) : rest.slice(0, rest.indexOf("\n  }\n") + 4); });
  check("the page's port functions are found", fns.every((f) => f.length > 0));
  const port = (id, name) => ({ id, name, state: "connected", connection: "closed", onmidimessage: null, close() { this.connection = "closed"; this.closes = (this.closes || 0) + 1; return Promise.resolve(); } });
  const ins = [port("in1", "OP-1 field")], outs = [port("out1", "OP-1 field")];
  const model = { inputs: new Map(ins.map((p) => [p.id, p])), outputs: new Map(outs.map((p) => [p.id, p])), onstatechange: null };
  const said = [];
  const env = {
    D, queue: { abort() {}, clear() {}, push() {} }, client: { hello: {} }, render() {}, setMoment(m) { said.push("moment " + m); },
    $: () => ({ set textContent(t) { said.push(t); } }), document: { body: { dataset: { moment: "ours" } } },
    frameDrops: 0, watches: 0, midiFrame: { drop() { env.frameDrops++; } }, watchForUnit() { env.watches++; },
  };
  // eslint-disable-next-line no-new-func
  const make = new Function("env", "model", "with (env) { let access = model, input = null, output = null, running = false, leaving = false, goneInTalk = false, unit = {}, rowsNow = {}, choices = {}, resolved = {};\n" +
    fns.join("\n") + "\n return { takePorts, releasePorts, onStateChange, held: () => ({ input, output, access }), talk: (on) => { running = on; }, gone: () => goneInTalk }; }");
  try {
    const glue = make(env, model);
    model.onstatechange = glue.onStateChange;
    const took = glue.takePorts();
    check("connect takes the OP-1's two ports", took && glue.held().input === ins[0] && glue.held().output === outs[0] && typeof ins[0].onmidimessage === "function");
    glue.releasePorts();                                   // the end of the talk (guarded's finally)
    check("after the talk the page holds no port", glue.held().input === null && glue.held().output === null && ins[0].closes === 1 && outs[0].closes === 1 && ins[0].onmidimessage === null);
    ins[0].state = "disconnected";
    glue.onStateChange({ port: ins[0] });                 // the owner restarts the unit into its bootloader
    check("idle, the unit going away drops the page's MIDI access and removes its frame", glue.held().access === null && model.onstatechange === null && env.frameDrops === 1);
    check("and the page says so, shows connect again and watches for the unit",
      said.includes("moment connect") && said.includes("Your OP-1 went away. The page connects again by itself when it's back.") && env.watches === 1);
    // during a talk: the ports closed at once, the going away noted for the talk's end (guarded), nothing more yet
    const ins2 = [port("in2", "OP-1 field")], outs2 = [port("out2", "OP-1 field")];
    const model2 = { inputs: new Map(ins2.map((p) => [p.id, p])), outputs: new Map(outs2.map((p) => [p.id, p])), onstatechange: null };
    const glue2 = make(env, model2);
    model2.onstatechange = glue2.onStateChange;
    const drops = env.frameDrops, watches = env.watches;
    glue2.takePorts();
    glue2.talk(true);
    outs2[0].state = "disconnected";
    glue2.onStateChange({ port: outs2[0] });
    check("during a talk the unit going away closes its ports and is noted; the access stays until the talk's end",
      glue2.held().output === null && glue2.held().input === null && glue2.held().access === model2 && glue2.gone() === true && env.frameDrops === drops && env.watches === watches);
  } catch (e) { check("the page's port functions run against the model", false, e.message); }

  // packs-live.mjs rule 14: the second go. The page's own backCheck, lifted out of it, run against a model of the unit
  // back after the first go: the rest of the record ticked again on the unit just read, then sent by itself through the
  // send button's own path (sendChange), or left ticked with words when the first go didn't check out.
  const backSrc = part(live, "  async function backCheck(rec, opts = {}) {");
  check("the page's backCheck is found, and sends the rest through the send button's path", backSrc.length > 0 && backSrc.includes("await sendChange({ rest: true, lost, go: (rec.go || 1) + 1 });") &&
    backSrc.indexOf('await readUnit("backSay");') < backSrc.indexOf("P.nextChoices(rowsNow, rec.next)"));
  check("the second go cancelled or out of time: the rest stays ticked and words say so",
    send.includes("if (kept && choices) choices = { ticked: new Set(kept.ticked), updates: new Set(kept.updates) };") && send.includes('(opts.rest ? " The rest is still ticked: hit send when you\'re ready, and your OP-1 asks for T1 again." : "")'));
  check("the words before a send count the goes, a later go says which it is, and the bar counts them too", send.includes('const goes = opts.rest ? "" : P.goesWords(rowsNow, now);') &&
    send.includes('(opts.rest ? P.restGoWords(go, now) : "Nothing changes until you press T1 on your OP-1.")') && send.includes("next: P.nextRecord(now), go }") &&
    live.includes('(live && P.nextWaits(resolved.plan.next) ? ", in " + P.goesName(resolved.goes) : "")'));
  check("a rest still waiting comes ticked again whenever the page reads the unit (a connect after the unit went away during its go)",
    part(live, "  async function readUnit(sayTo = \"connectSay\") {").includes("choices = rowsNow ? (resting ? P.nextChoices(rowsNow, rest.next) : P.initialChoices(rowsNow)) : null;"));
  const shaOf = (s) => createHash("sha256").update("made up " + s).digest("hex");
  const made = (id) => ({ id, author: "someone", status: "listed", categories: ["tools"], description: id, repository: "https://github.com/someone/made-up", commit: "0123456789abcdef0123456789abcdef01234567",
    path: id + ".pack", sha256: shaOf(id), bytes: 1000, version: 1, firmware: "1.7.3", places: 0, needs: ["base"], folders: [] });
  const listing = readListing({ about: "", categories: { tools: "tools", library: "library" }, packs: [{ id: "base", author: "open-field", status: "bundled", categories: ["library"], description: "the base",
    path: "builder/base.pack", sha256: shaOf("base"), bytes: 5000, version: 63, firmware: "1.7.3", places: 14, needs: [], folders: [] }, made("a"), made("b"), made("c")] }, "1.7.3");
  const pageBase = { sha256: shaOf("base"), size: 5000, version: 63, release: "0.42" };
  const onUnit = (name, sha) => ({ name, size: 1000, sha256: sha, isPack: true, sizeUnknown: false, nameCut: false });
  const backRows = P.readRows({ listing, base: pageBase, unit: { hello: { baseVersion: 63, release: "0.42", maxWaiting: 128, maxRemovals: 128 },
    files: [Object.assign(onUnit("base.pack", shaOf("base")), { size: 5000 }), onUnit("a.pack", shaOf("a")), onUnit("b.pack", shaOf("b")), onUnit("old.pack", shaOf("old"))] } });
  const lift = new Function("env", "with (env) { let resolved = null, choices = null, rowsNow = null, stopFlag = false, leaving = false;\n" +
    "async function readUnit() { rowsNow = env.rowsAfter; choices = P.initialChoices(rowsNow); }\n" +
    "function render() { if (!resolved && rowsNow) resolved = P.resolve(rowsNow, choices, env.listing, env.base, picked); }\n" +
    backSrc + "\n  }\n return { backCheck, state: () => ({ resolved, choices }) }; }");
  const secondGo = async (rec, allGood, pickedNow = []) => {
    const els = new Map(), sends = [], saved = [];
    let checks = 0, verdicts = 0;
    const env = {
      P, picked: pickedNow, listing, base: pageBase, rowsAfter: backRows, ble: null, FW: "1.7.3", known: new Map(), window: {}, USB_BACK_SLOW_MS: 40000, BLE_WORDS: {}, USB_WORDS: {},
      $: (id) => { if (!els.has(id)) els.set(id, { textContent: "" }); return els.get(id); },
      setMoment() {}, card() {}, say() {}, showVerdict: () => { verdicts++; }, showStart() {}, momentFor: () => "packs", store: () => null, connectNow: async () => {}, refusedMidi: () => false,
      guarded: async (fn) => { await fn(); },
      D: { ...D, reachDoorAgain: async () => ({ kind: "door", hello: {} }), saveRecord: (s, fw, r) => { saved.push(JSON.parse(JSON.stringify(r))); return true; } },
      client: { checkAfterRestart: async () => { checks++; return { verdict: { allGood, files: [], removed: [] } }; }, canPlace: () => true },
      sendChange: async (o) => { sends.push({ o, at: glue.state() }); },
    };
    const glue = lift(env);
    await glue.backCheck(rec);
    return { sends, saved, checks, verdicts, say: els.get("changeSay") ? els.get("changeSay").textContent : "", after: glue.state() };
  };
  try {
    const rec = D.makeRecord({ firmware: "1.7.3", sent: [], next: { add: ["c"], remove: ["old.pack"] } });
    rec.phase = "restarting";
    const go = await secondGo(rec, true);
    const sent = go.sends[0];
    check("the second go: the first go checked out, the rest ticked again and sent by itself once, as the rest",
      go.sends.length === 1 && sent.o.rest === true && sent.o.lost.length === 0 && sent.at.choices.ticked.has("c.pack") && !sent.at.choices.ticked.has("old.pack") &&
      sent.at.resolved.plan.send.map((s) => s.id).join() === "c" && sent.at.resolved.plan.remove.join() === "old.pack" && sent.at.resolved.problems.length === 0, JSON.stringify(go.sends.map((s) => s.o)));
    const bad = await secondGo(Object.assign(D.makeRecord({ firmware: "1.7.3", sent: [], next: { add: ["c"] } }), { phase: "restarting" }), false);
    check("the first go not as sent: the rest not sent, still ticked, and said", bad.sends.length === 0 && bad.after.choices.ticked.has("c.pack") && /the rest didn't go by itself\. It's still ticked/.test(bad.say), bad.say);
    const none = await secondGo(Object.assign(D.makeRecord({ firmware: "1.7.3", sent: [] }), { phase: "restarting" }), true);
    check("a record with no rest: nothing sent, the ticks as the page starts", none.sends.length === 0 && !none.after.choices.ticked.has("c.pack") && none.after.choices.ticked.has("old.pack"));
    const lostOne = await secondGo(Object.assign(D.makeRecord({ firmware: "1.7.3", sent: [], next: { add: ["c"], picked: ["mine"] } }), { phase: "restarting" }), true);
    check("a picked file of the rest the page no longer holds (a reload): the rest still goes, the file named", lostOne.sends.length === 1 && lostOne.sends[0].o.lost.join() === "mine");
    check("the first go's record saved as checked with its rest still pending, the next go numbered 2", go.saved.length === 1 && go.saved[0].phase === "checked" && D.recordPending(go.saved[0]) && sent.o.go === 2);
    // a record checked before whose rest still waits (a reload during the next go): not checked again, no verdict shown, the rest sent
    const resting = Object.assign(D.makeRecord({ firmware: "1.7.3", sent: [], next: { add: ["c"] }, go: 2 }), { phase: "checked", checked: { at: "x", allGood: true } });
    const again = await secondGo(resting, false);
    check("a checked record whose rest waits: the unit not checked again, no verdict shown, the rest sent as go 3",
      again.checks === 0 && again.verdicts === 0 && again.sends.length === 1 && again.sends[0].o.rest && again.sends[0].o.go === 3 && again.sends[0].at.resolved.plan.send.map((s) => s.id).join() === "c", JSON.stringify(again.sends.map((s) => s.o)));
    const badBefore = await secondGo(Object.assign(D.makeRecord({ firmware: "1.7.3", sent: [], next: { add: ["c"] } }), { phase: "checked", checked: { at: "x", allGood: false } }), true);
    check("a checked record whose go before wasn't as sent: its rest ticked, not sent, said", badBefore.checks === 0 && badBefore.sends.length === 0 && badBefore.after.choices.ticked.has("c.pack") && /didn't go by itself/.test(badBefore.say));
    const gone = Object.assign(D.makeRecord({ firmware: "1.7.3", sent: [], next: { add: ["a"] } }), { phase: "checked", checked: { at: "x", allGood: true } });
    const nothing = await secondGo(gone, true);
    check("a checked record whose rest is already on the unit: nothing sent, the rest taken up, no longer pending", nothing.sends.length === 0 && nothing.saved.length === 1 && nothing.saved[0].restTaken === true &&
      !D.recordPending(nothing.saved[0]), JSON.stringify(nothing.saved));
  } catch (e) { check("the page's backCheck runs against the model", false, e.stack); }
  // pending: a checked record whose rest waits until the next go's own record takes its place (one record a firmware)
  {
    const store = new Map();
    const storage = { getItem: (k) => (store.has(k) ? store.get(k) : null), setItem: (k, v) => store.set(k, v), removeItem: (k) => store.delete(k) };
    const first = Object.assign(D.makeRecord({ firmware: "1.7.3", sent: [], next: { add: ["c"] } }), { phase: "checked" });
    D.saveRecord(storage, "1.7.3", first);
    const kept = D.loadRecord(storage, "1.7.3");
    check("a checked record with a rest waiting is pending, and reads back so", D.recordRestWaits(kept) && D.recordPending(kept));
    check("a checked record with no rest, or whose rest was taken up, is not pending",
      !D.recordPending(Object.assign(D.makeRecord({ firmware: "1.7.3" }), { phase: "checked" })) && !D.recordPending(Object.assign({}, kept, { restTaken: true })) &&
      !D.recordPending(Object.assign({}, kept, { next: { add: [], update: [], picked: [], remove: [], repair: [] } })));
    const second = Object.assign(D.makeRecord({ firmware: "1.7.3", sent: [{ name: "c.pack", size: 1, sha256: "ab".repeat(32) }], go: 2 }), { phase: "ended" });
    D.saveRecord(storage, "1.7.3", second);
    const now = D.loadRecord(storage, "1.7.3");
    check("the next go's own record takes its place: its rest no longer pending once that go ended", now.go === 2 && now.next === null && !D.recordPending(now) && D.makeRecord({}).go === 1);
  }
}

// ---------- 11. save logs: the unit's log files of its last three starts, in one .zip (a door of build 6) ----------
// logs (0x2B) names the files newest first, eight a page; logread (0x2C) gives a file's bytes from an offset. The link
// reads the first 128 bytes of each file from the newest back (a file whose first line is the log's own "log file logs/"
// line carries on the start before it), stops at three starts or twelve files, reads those whole in 2,048-byte pieces
// and makes one stored .zip of them, read back here.

{
  const logName = (i) => "log_2026-11-" + String(24 - Math.floor(i / 4)).padStart(2, "0") + "_" + String(12 - (i % 4)).padStart(2, "0") + ".32.13_0.txt";
  const bodyOf = (size, seed) => { const d = new Uint8Array(size); for (let i = 0; i < size; i++) d[i] = (i * 31 + seed * 7) & 255; return d; };
  // a file that carries on a start: its first line names it, as the unit's own line does; any other file begins a start
  const carriesOn = (name, size, seed) => { const d = bodyOf(size, seed); d.set(bytesOf("[ 0.000001] I disk_log[89]: log file logs/" + name + "\n")); return d; };
  const begins = (size, seed) => { const d = bodyOf(size, seed); d.set(bytesOf("[ 0.000001] I start\n")); return d; };
  const logUnit = (logs, build = 6) => new UnitModel({ "base.pack": pack3("b", 3000, 1) }, { build, logs });
  const readZip = (z) => {
    const v = new DataView(z.buffer, z.byteOffset, z.byteLength);
    const e = z.length - 22;
    if (v.getUint32(e, true) !== 0x06054B50) return { error: "no end record" };
    const n = v.getUint16(e + 10, true), cdSize = v.getUint32(e + 12, true), cdAt = v.getUint32(e + 16, true);
    if (v.getUint16(e + 8, true) !== n || cdAt + cdSize !== e) return { error: "the end record's counts" };
    const files = [];
    for (let k = 0, o = cdAt; k < n; k++) {
      if (v.getUint32(o, true) !== 0x02014B50) return { error: "central entry " + k };
      const c = { method: v.getUint16(o + 10, true), time: v.getUint16(o + 12, true), date: v.getUint16(o + 14, true), crc: v.getUint32(o + 16, true), packed: v.getUint32(o + 20, true), size: v.getUint32(o + 24, true), nameLen: v.getUint16(o + 28, true), at: v.getUint32(o + 42, true) };
      c.name = String.fromCharCode(...z.subarray(o + 46, o + 46 + c.nameLen));
      o += 46 + c.nameLen + v.getUint16(o + 30, true) + v.getUint16(o + 32, true);
      const L = c.at;
      if (v.getUint32(L, true) !== 0x04034B50) return { error: "local header " + k };
      const ln = v.getUint16(L + 26, true), lx = v.getUint16(L + 28, true);
      const local = { method: v.getUint16(L + 8, true), time: v.getUint16(L + 10, true), date: v.getUint16(L + 12, true), crc: v.getUint32(L + 14, true), packed: v.getUint32(L + 18, true), size: v.getUint32(L + 22, true), name: String.fromCharCode(...z.subarray(L + 30, L + 30 + ln)) };
      c.local = local;
      c.data = z.subarray(L + 30 + ln + lx, L + 30 + ln + lx + local.packed);
      files.push(c);
    }
    return { files, error: null };
  };
  // the CRC-32 by another hand: bit by bit, no table
  const crcBits = (bytes) => { let c = ~0; for (const b of bytes) { c ^= b; for (let k = 0; k < 8; k++) c = (c >>> 1) ^ (0xEDB88320 & -(c & 1)); } return (~c) >>> 0; };

  // the messages, byte for byte
  check("logs: the message to the unit, byte for byte", same(D.buildMessage(D.CMD.logs, 1, D.payloads.logs(8)), hex("F0 7D 4F 46 2B 01 00 08 F7")));
  const lr = D.buildMessage(D.CMD.logread, 2, D.payloads.logread(4096, 904, "log_2026-11-24_12.32.13_0.txt"));
  check("logread: the offset, the bytes wanted, then the name", lr[4] === 0x2C && same(D.unpack(lr.subarray(6, lr.length - 1)).bytes, [0x00, 0x10, 0, 0, 0x88, 0x03, ...bytesOf("log_2026-11-24_12.32.13_0.txt")]));
  const ok = (bytes) => D.checkMessage(bytes, context3) === null;
  check("the check lets logs and logread through", ok(D.buildMessage(D.CMD.logs, 1, [0])) && ok(lr) && ok(D.buildMessage(D.CMD.logread, 1, D.payloads.logread(0, 2048, "a"))));
  check("the check refuses logs with another payload, and logread with no name or more than 2,048 bytes",
    !ok(D.buildMessage(D.CMD.logs, 1, [])) && !ok(D.buildMessage(D.CMD.logs, 1, [0, 1])) && !ok(D.buildMessage(D.CMD.logread, 1, [0, 0, 0, 0, 0, 8])) &&
    !ok(D.buildMessage(D.CMD.logread, 1, [0, 0, 0, 0, 0x01, 0x08, 0x61])) && !ok(D.buildMessage(D.CMD.logread, 1, [0, 0, 0, 0, 0, 0, 0x61])));
  check("a log name with a folder or a dot first is refused before anything is built",
    ["../x.txt", "logs/x.txt", ".x", "a\\b", "", "x".repeat(65)].every((n) => { try { D.payloads.logread(0, 1, n); return false; } catch (e) { return e.kind === "name"; } }));
  check("the start rule reads the first line only", D.logContinues(bytesOf("[ 1.0] I disk_log[89]: log file logs/log_x.txt\nmore")) && !D.logContinues(bytesOf("[ 1.0] I start\n[ 1.1] I disk_log[89]: log file logs/log_x.txt\n")) && !D.logContinues(new Uint8Array(0)));
  check("the CRC-32 of 123456789 is CBF43926", D.crc32(bytesOf("123456789")) === 0xCBF43926 && crcBits(bytesOf("123456789")) === 0xCBF43926);

  // eleven files over two pages, newest first: the newest start is two files (0 carries on, 1 begins it), 2 begins the
  // next, and 3, empty, begins the third (no first line names it): three starts, and files 4 to 10 never read
  const logs = [
    { name: logName(0), data: carriesOn(logName(0), 5000, 0) },
    { name: logName(1), data: begins(300, 1) },
    { name: logName(2), data: begins(2048, 2) },
    { name: logName(3), data: new Uint8Array(0) },
    { name: logName(4), data: carriesOn(logName(4), 700, 4) },
    { name: logName(5), data: begins(4100, 5) },
    ...Array.from({ length: 5 }, (_, k) => ({ name: logName(6 + k), data: begins(100, 6 + k) })),
  ];
  const unit = logUnit(logs);
  unit.logsNotReady = 2;                                                // just after a start: "not ready" twice, then the answer
  const b = bench(unit);
  const client = new D.DoorClient(b.io);
  await client.connect();
  check("a door of build 6: the link's action is offered", client.canLogs() === true && client.hello.build === 6);
  const L = await client.listLogs();
  const logsSent = b.sent.filter((m) => m[1] === 0x7D && m[4] === D.CMD.logs).map((m) => D.unpack(m.subarray(6, m.length - 1)).bytes[0]);
  check("logs over two pages of eight, newest first, after 'not ready' twice", L.count === 11 && L.entries.length === 11 && L.entries.every((e, i) => e.name === logName(i) && e.size === logs[i].data.length) && unit.logsNotReady === 0 && same(logsSent, [0, 0, 0, 8]), JSON.stringify(logsSent));
  unit.logReads.length = 0;
  const got = await client.collectLogs();
  // from the newest back: 0 carries on, 1 begins (start 1 = 0, 1); 2 begins (start 2); 3 is empty and begins (start 3)
  check("the start rule: a start of two files, then two of one, and no file beyond the third start read",
    got.starts === 3 && got.files.length === 4 && got.files.map((f) => f.name).join() === [0, 1, 2, 3].map(logName).join() && !unit.logReads.some((r) => r.name === logName(4)),
    JSON.stringify(got.files.map((f) => f.name)));
  check("each file byte for byte as the unit has it", got.files.every((f, i) => same(f.data, logs[i].data) && !f.cut));
  const heads = unit.logReads.filter((r) => r.want === 128).map((r) => r.name);
  check("the heads read first, 128 bytes each, from the newest back", heads.join() === [0, 1, 2, 3].map(logName).join() && unit.logReads.slice(0, 4).every((r) => r.want === 128 && r.offset === 0));
  const first = unit.logReads.filter((r) => r.name === logName(0) && r.want !== 128).map((r) => r.offset + "/" + r.want);
  check("5,000 bytes in pieces of 2,048 with a short last one", first.join() === "0/2048,2048/2048,4096/904", first.join());
  const exact = unit.logReads.filter((r) => r.name === logName(2) && r.want !== 128).map((r) => r.offset + "/" + r.want);
  check("2,048 bytes in one piece, an empty file in one", exact.join() === "0/2048" && unit.logReads.filter((r) => r.name === logName(3) && r.want !== 128).length === 1, exact.join());
  check("the pace held while the logs were read", b.breaches.length === 0, b.breaches.join("; "));
  check("nothing sent but the door's reads", b.sent.every((m) => (m[0] === 0xF0 && m[1] === 0x7D && [0x20, 0x29, 0x2B, 0x2C].includes(m[4])) || same(m, D.IDENTITY_REQUEST)));

  // the .zip, read back
  const zip = D.logsZip(got.files);
  check("the .zip is named by the newest log's date and time", zip.name === "op1-field-logs-2026-11-24_12.32.13.zip", zip.name);
  const z = readZip(zip.bytes);
  check("the .zip reads back: an end record, a central directory and a local header for each file", z.error === null && z.files.length === 4, z.error);
  if (!z.error) {
    const wanted = [...got.files].reverse();
    check("the .zip holds the files oldest first, named as on the unit", z.files.map((f) => f.name).join() === wanted.map((f) => f.name).join() && z.files.every((f) => f.local.name === f.name));
    check("every file stored (no compression), its sizes and data as read",
      z.files.every((f, i) => f.method === 0 && f.local.method === 0 && f.size === wanted[i].data.length && f.packed === f.size && f.local.size === f.size && same(f.data, wanted[i].data)));
    check("every file's CRC-32 in both headers is its data's", z.files.every((f) => f.crc === crcBits(f.data) && f.local.crc === f.crc));
    const t = z.files[0];
    check("every file dated with the newest log's time, 2026-11-24 12:32:12 (two-second steps)",
      z.files.every((f) => f.date === t.date && f.time === t.time && f.local.date === t.date && f.local.time === t.time) &&
      (t.date >> 9) + 1980 === 2026 && ((t.date >> 5) & 15) === 11 && (t.date & 31) === 24 && (t.time >> 11) === 12 && ((t.time >> 5) & 63) === 32 && (t.time & 31) * 2 === 12);
  }

  // the 12-file cap: every file carries on, so no start is whole
  const many = Array.from({ length: 14 }, (_, i) => ({ name: logName(i), data: carriesOn(logName(i), 200 + i, i) }));
  const u2 = logUnit(many), b2 = bench(u2), c2 = new D.DoorClient(b2.io);
  await c2.connect();
  const g2 = await c2.collectLogs();
  check("at twelve files it stops: twelve listed, twelve read, the thirteenth never asked for",
    g2.files.length === 12 && g2.starts === 0 && !u2.logReads.some((r) => r.name === logName(12) || r.name === logName(13)) && g2.files.every((f, i) => same(f.data, many[i].data)));

  // a lost answer to logread: status, then the same piece again
  const u3 = logUnit([{ name: logName(0), data: begins(3000, 1) }]), b3 = bench(u3), c3 = new D.DoorClient(b3.io);
  await c3.connect();
  u3.drop.add(c3.number + 2);                                           // logs, the head, then the first whole piece: lost once
  const g3 = await c3.collectLogs();
  const tail = b3.sent.filter((m) => m[1] === 0x7D).map((m) => m[4]);
  check("a lost logread answer: status after two seconds, then the piece again, the file whole", g3.files.length === 1 && same(g3.files[0].data, u3.logs[0].data) && tail.includes(D.CMD.status) && b3.breaches.length === 0);

  // a door of build 5: no logs, nothing asked
  const u4 = logUnit(logs, 5), b4 = bench(u4), c4 = new D.DoorClient(b4.io);
  await c4.connect();
  let refused = null;
  try { await c4.collectLogs(); } catch (e) { refused = e; }
  check("a door of build 5: the link's action is not offered, and nothing is asked", c4.canLogs() === false && refused instanceof D.DoorError && refused.kind === "protocol" && !b4.sent.some((m) => m[1] === 0x7D && (m[4] === D.CMD.logs || m[4] === D.CMD.logread)));

  // 14 while the door applies, 2 for a refused name, 13 to the end
  const u5 = logUnit(logs), b5 = bench(u5), c5 = new D.DoorClient(b5.io);
  await c5.connect();
  u5.state = 6;
  let e5 = null;
  try { await c5.collectLogs(); } catch (e) { e5 = e; }
  check("while the door applies (14): the logs stop with 'applying'", e5 && e5.kind === "applying");
  u5.state = 0;
  let e6 = null, e8 = null;
  try { await c5.readLog("notes.txt"); } catch (e) { e6 = e; }
  check("a name the unit refuses (2): stopped with 'name'", e6 && e6.kind === "name");
  try { await c5.readLog("log_gone.txt"); } catch (e) { e8 = e; }
  check("a log no longer there (11 with its 8 bytes): stopped with 'unreadable'", e8 && e8.kind === "unreadable");
  u5.logsNotReady = 1000;
  let e7 = null;
  try { await c5.listLogs(); } catch (e) { e7 = e; }
  check("'not ready' to the end: asked again 40 times, then stopped with 'not ready'", e7 && e7.kind === "not ready" && u5.logsNotReady === 1000 - 41, e7 && e7.message);
  check("no logs: an empty list and no file", (await (async () => { const u = logUnit([]), c = new D.DoorClient(bench(u).io); await c.connect(); const g = await c.collectLogs(); return g.files.length === 0 && g.count === 0; })()));

  // the page: the link after disconnect in section 1's header, hidden until a door of build 6 says hello, one talk at a time
  const page = readFileSync(join(here, "index.html"), "utf8");
  check("the link sits right after disconnect, in its style, hidden at first",
    /<button type="button" class="linkish" id="disconnect">disconnect<\/button><button type="button" class="linkish hidden" id="saveLogs"[^>]*>save logs<\/button><\/span>/.test(page));
  const scripts = [...page.matchAll(/<script\b[^>]*>([\s\S]*?)<\/script>/gi)].map((m) => m[1]);
  const live = scripts.find((s) => s.includes('import * as D from "./door.mjs";')) || "";
  const part = (head, end = "\n  }\n") => { const at = live.indexOf(head); if (at < 0) return ""; const rest = live.slice(at); const stop = rest.indexOf(end); return stop < 0 ? rest : rest.slice(0, stop + end.length); };
  const handler = part('  $("saveLogs").addEventListener("click", () => { if (leaving) return; guarded(async () => {', "\n  }); });\n");
  check("the link's press is one guarded talk, which takes the ports before it reads", handler.length > 0 && handler.indexOf("if (!takePorts()) throw") < handler.indexOf("await client.collectLogs(") && handler.includes("D.logsZip(got.files)"));
  check("a press while the page follows a restart is refused, before the talk and inside it",
    handler.indexOf("{ if (leaving) return; guarded(") >= 0 && handler.indexOf("if (leaving || !client.canLogs()) return;") > handler.indexOf("guarded(async () => {") &&
    handler.indexOf("if (leaving || !client.canLogs()) return;") < handler.indexOf("await midiAccess();"));
  const fns = [part("  function logsLink() {"), part("  function logsSay(words, ms) {")];
  const btn = { hidden: true, disabled: false, textContent: "", classList: { toggle(c, on) { if (c === "hidden") btn.hidden = on; } } };
  const timers = [];
  const env = { $: () => btn, client: { canLogs: () => false }, running: false, leaving: false, setTimeout: (fn) => { timers.push(fn); return timers.length; }, clearTimeout: () => {} };
  try {
    // eslint-disable-next-line no-new-func
    const glue = new Function("env", "with (env) { let logsWords = \"\", logsTimer = null;\n" + fns.join("\n") + "\n return { logsLink, logsSay }; }")(env);
    glue.logsLink();
    check("a door of build 5 or none: the link stays hidden", btn.hidden === true && btn.textContent === "save logs");
    env.client = { canLogs: () => true };
    glue.logsLink();
    check("a door of build 6: the link shows, 'save logs'", btn.hidden === false && btn.disabled === false && btn.textContent === "save logs");
    env.running = true;
    glue.logsSay("saving logs 3 of 5");
    check("while it works: 'saving logs 3 of 5', and it can't be pressed", btn.textContent === "saving logs 3 of 5" && btn.disabled === true);
    env.running = false;
    glue.logsSay("saved", 4000);
    check("at the end 'saved', then 'save logs' again a few seconds later", btn.textContent === "saved" && btn.disabled === false && timers.length === 1 && (timers[0](), btn.textContent === "save logs"));
    env.leaving = true;
    glue.logsLink();
    check("while the page follows a restart the link is hidden and can't be pressed", btn.hidden === true && btn.disabled === true);
    env.leaving = false;
    glue.logsLink();
    check("and back once the page looks for the unit again", btn.hidden === false && btn.disabled === false);
  } catch (e) { check("the page's link functions run against a model", false, e.message); }
  const refresh = part("  function refreshButtons() {");
  check("every start and end of a talk sets the link (refreshButtons)", refresh.includes("logsLink();"));
}

// ---------- 12. files for a pack's folder (the door's build 9, the protocol's section 17) ----------
// hello 05 and its 84 bytes, place, hash 02, list's bit 7, commit's 12 bytes and status 15's reasons 0B and 0C, byte
// for byte; then the whole change against a model of build 9: a missing file sent, the same one not, a different one
// sent again, each before the pack files and held after the restart; an older door's 76-byte hello: nothing placed.

{
  const PATH = "felt/felt.msb", ctx9 = Object.assign({}, context3, { place: true });
  const unpacked = (m) => Array.from(D.unpack(m.subarray(6, m.length - 1)).bytes);
  // the messages to the unit
  const h05 = D.buildMessage(D.CMD.hello, 1, D.payloads.hello());
  check("17.2 hello 05: F0 7D 4F 46 20 01 00 05 F7", same(h05, hex("F0 7D 4F 46 20 01 00 05 F7")) && D.checkMessage(h05, {}) === null);
  const h02 = D.buildMessage(D.CMD.hash, 1, D.payloads.hashPath(PATH));
  check("17.4 hash 02 felt/felt.msb, byte for byte", same(h02, hex("F0 7D 4F 46 22 01 00 02 66 65 6C 74 2F 66 00 65 6C 74 2E 6D 73 62 F7")), D.toHex(h02));
  const sha32 = Uint8Array.from({ length: 32 }, (_, i) => i);
  const pl = D.buildMessage(D.CMD.place, 2, D.payloads.place(721356, sha32, PATH));
  check("17.3 place: the size, the SHA-256, the path, byte for byte", same(pl, hex("F0 7D 4F 46 2D 02 01 4C 01 0B 00 00 01 02 00 03 04 05 06 07 08 09 00 0A 0B 0C 0D 0E 0F 10 00 11 12 13 14 15 16 17 00 18 19 1A 1B 1C 1D 1E 00 1F 66 65 6C 74 2F 66 00 65 6C 74 2E 6D 73 62 F7")), D.toHex(pl));
  check("17.3 place: 49 bytes unpacked (39 to 75)", unpacked(pl).length === 49);
  // the check: place and hash 02 only to a door that places, with a path of 17.1
  check("the check lets place and hash 02 through to a door that said it places", D.checkMessage(pl, ctx9) === null && D.checkMessage(h02, ctx9) === null);
  check("the check refuses place and hash 02 to a door that didn't say so (76 bytes, or before hello)", D.checkMessage(pl, context3) !== null && D.checkMessage(h02, context3) !== null && D.checkMessage(h02, {}) !== null);
  check("the check refuses place with no path, a short payload, or a path out of 17.1", D.checkMessage(D.buildMessage(D.CMD.place, 1, [...le32(5), ...sha32]), ctx9) !== null &&
    D.checkMessage(D.buildMessage(D.CMD.place, 1, [...le32(5), ...sha32, ...bytesOf("felt")]), ctx9) !== null && D.checkMessage(D.buildMessage(D.CMD.place, 1, [...le32(5), ...sha32, ...bytesOf("../x/y")]), ctx9) !== null &&
    D.checkMessage(D.buildMessage(D.CMD.hash, 1, [2, ...bytesOf("felt")]), ctx9) !== null);
  check("place goes only to a door of protocol 3", D.checkMessage(pl, Object.assign({}, ctx9, { protocol: 2 })) !== null);
  check("a message for a pack's folder never starts F0 00 20 76", pl[1] === 0x7D && h02[1] === 0x7D);
  // 17.1's paths
  const good = ["felt/felt.msb", "a/b", "felt/kits/one/x.wav", "x".repeat(15) + "/" + "y".repeat(23)];
  const bad = ["felt", "/felt/x", "felt/x/", "felt//x", "a/b/c/d/e", ".felt/x", "felt/.x", "felt/x.", "felt /x", " felt/x", "felt/x y?", "x".repeat(16) + "/y", "felt/" + "y".repeat(32), "x".repeat(15) + "/" + "y".repeat(24), "a\\b/c", "fé/x", 7];
  check("17.1: the paths taken", good.every((p) => D.checkPath(p) === null), JSON.stringify(good.map(D.checkPath)));
  check("17.1: the paths refused, each before anything is built", bad.every((p) => D.checkPath(p) !== null && (() => { try { D.payloads.hashPath(p); return false; } catch (e) { return true; } })()), JSON.stringify(bad.filter((p) => D.checkPath(p) === null)));
  // the answers from the unit
  const p68 = Array.from(answers["hello"].payload);
  const h84 = D.parseHello(Uint8Array.from([...p68, 2, 0, 128, 0, ...le32(16777216), ...le32(33554432), 39, 4, 0, 0]));
  check("17.2 hello's 84 bytes: the door places, 32 MiB, 39 bytes and 4 parts of a path, the tail still read", h84.canPlace === true && h84.placeMost === 33554432 && h84.pathMost === 39 && h84.partsMost === 4 && h84.packsMost === 128 && h84.loaderSaid === true);
  check("17.2 hello's 76 bytes (builds 7 and 8): the door doesn't place", D.parseHello(Uint8Array.from([...p68, 2, 0, 128, 0, ...le32(16777216)])).canPlace === false && D.parseHello(Uint8Array.from(p68)).canPlace === false);
  const lst = D.parseAnswer(hex("F0 7D 4F 46 61 03 00 30 01 00 00 01 08 4C 01 00 0B 00 0D 66 65 6C 74 00 2F 66 65 6C 74 2E 6D 00 73 62 F7"));
  const L = D.parseList(lst.payload, { flags: true });
  check("17.5 list of user/pkin: bit 7, the path as the name, checked, not a pack", lst.error === null && L.total === 1 && L.entries[0].forFolder && L.entries[0].name === PATH && L.entries[0].size === 721356 && L.entries[0].checked && !L.entries[0].isPack && !L.entries[0].replaces, JSON.stringify(L.entries));
  const cm = D.parseAnswer(hex("F0 7D 4F 46 68 04 00 10 01 00 00 00 1C 09 0B 00 00 01 00 00 00 F7"));
  const C = D.parseCommit(cm.payload);
  check("17.6 commit 01's 12 bytes: 1 new pack, 723,356 bytes to check, 1 file for a folder, none replaced", cm.error === null && cm.payload.length === 12 && C.newFiles === 1 && C.replacing === 0 && C.bytesToCheck === 723356 && C.filesComing === 1 && C.filesReplacing === 0, JSON.stringify(C));
  check("commit 01's 8 bytes still read, no files counted", D.parseCommit(answers["commit 01"].payload).filesComing === 0);
  const r0B = D.parseAnswer(hex("F0 7D 4F 46 68 05 0F 00 0B 66 65 6C 74 2F 66 00 65 6C 74 2E 6D 73 62 F7"));
  const w0B = D.commitRefusal(r0B.status, r0B.payload);
  check("17.6 status 15 reason 0B: the file and its folder named, a file in the way, nothing changed", r0B.status === 15 && w0B.reason === 11 && w0B.name === PATH &&
    w0B.words === "Your OP-1 can't put felt.msb in the felt folder, because a file on your OP-1 has the name of a folder on its way there. Take that file off in disk mode, then try again. Nothing changed.", w0B.words);
  const r0C = D.parseAnswer(hex("F0 7D 4F 46 68 06 0F 00 0C 66 65 6C 74 2F 66 00 65 6C 74 2E 6D 73 62 F7"));
  const w0C = D.commitRefusal(r0C.status, r0C.payload);
  check("17.6 status 15 reason 0C: a folder in its place, nothing changed", w0C.reason === 12 && w0C.words === "Your OP-1 can't put felt.msb in the felt folder, because a folder of that name is in its place on your OP-1. Take that folder off in disk mode, then try again. Nothing changed.", w0C.words);

  // the whole change against a door of build 9
  const tail = { generation: 2, most: 128, room: 16777216 };
  const msb = pack3("msb", 40000, 11), kit = pack3("kit", 3000, 12), felt = pack3("felt", 6000, 13);
  const unit = new UnitModel({ "base.pack": pack3("base", 5000, 1) }, { build: 9, tail, pf: { "felt/kit.msb": kit } });
  unit.autoT1 = true;
  const b = bench(unit), client = new D.DoorClient(b.io);
  const c = await client.connect();
  check("a door of build 9: hello 05 answered with 84 bytes, it places", c.kind === "door" && client.canPlace() && client.limits.placeMost === 33554432 && client.context().place === true);
  const plan = { files: [{ name: "felt.pack", data: felt, sha256: sha(felt) }], remove: [],
    place: [{ path: "felt/felt.msb", data: msb, sha256: sha(msb), id: "felt" }, { path: "felt/kit.msb", data: kit, sha256: sha(kit), id: "felt" }] };
  let kept = null, asked = null;
  const out = await client.changePacks(plan, { firmware: "1.7.3", saveRecord: (r) => { kept = JSON.parse(JSON.stringify(r)); return true; }, onAsked: (x) => { asked = x; } });
  check("the change with files: applied, the unit restarts", out.stage === "applied", out.words);
  check("each path asked with hash 02 first; the same file there (kit.msb) not sent", same(unit.hashPaths, ["felt/felt.msb", "felt/kit.msb"]) && out.placed.some((p) => p.path === "felt/kit.msb" && p.same && p.skipped) && !unit.opened.includes("felt/kit.msb"));
  check("the missing file sent with place before the pack file", same(unit.opened, ["felt/felt.msb", "felt.pack"]), JSON.stringify(unit.opened));
  const placeMsgs = b.sent.filter((m) => m[1] === 0x7D && m[4] === D.CMD.place);
  check("place sent once, with felt.msb's size, SHA-256 and path", placeMsgs.length === 1 && same(unpacked(placeMsgs[0]), [...le32(40000), ...sha(msb), ...bytesOf("felt/felt.msb")]));
  check("commit's answer counted it: 1 new pack, 1 file, none replaced", asked && asked.newFiles === 1 && asked.filesComing === 1 && asked.filesReplacing === 0, JSON.stringify(asked));
  check("the apply placed the file before the pack files", same(unit.placedOrder, ["felt/felt.msb"]) && same(unit.pf.get("felt/felt.msb"), msb) && same(unit.pk.get("felt.pack"), felt) && same(unit.pf.get("felt/kit.msb"), kit));
  check("the record names the file placed, not the one already there", kept && kept.placed.length === 1 && kept.placed[0].path === "felt/felt.msb" && kept.placed[0].sha256 === sha(msb).toString("hex") && !kept.placed[0].replaces && kept.sent.length === 1);
  check("the pace held, and never a message to the maker's own service", b.breaches.length === 0 && b.sent.every((m) => !(m[0] === 0xF0 && m[1] === 0x00 && m[2] === 0x20 && m[3] === 0x76)));
  unit.start();
  await D.reachDoorAgain(client, { takePorts: () => true, setTimer: () => 0, clearTimer: () => {}, onSlow: () => {} });
  unit.hashPaths.length = 0;
  const back = await client.checkAfterRestart(kept);
  check("after the restart: the file held with hash 02, installed byte for byte, all good", back.verdict.allGood && back.verdict.placed.length === 1 && back.verdict.placed[0].verdict === "installed" && same(unit.hashPaths, ["felt/felt.msb"]), JSON.stringify(back.verdict.placed));
  // sizePlaced: hash 02's first answer alone (the page's read of the unit), its SHA-256 only when the file fits one slice
  const hashesBefore = b.sent.filter((m) => m[1] === 0x7D && m[4] === D.CMD.hash).length;
  const sized = await client.sizePlaced("felt/felt.msb"), small = await client.sizePlaced("felt/kit.msb"), none = await client.sizePlaced("felt/none.msb");
  const hashesAsked = b.sent.filter((m) => m[1] === 0x7D && m[4] === D.CMD.hash).length - hashesBefore;
  check("sizePlaced: one hash 02 message a file, its size; the SHA-256 only of a file within one slice; a missing one said",
    hashesAsked === 3 && sized.size === 40000 && sized.sha256 === null && small.size === 3000 && small.sha256 === sha(kit).toString("hex") && none.missing === true,
    JSON.stringify({ hashesAsked, sized, small, none }));
  const afterSized = await client.hashPlaced("felt/felt.msb");
  check("a hash 02 left after its first answer holds nothing: the next one reads the whole file", afterSized.size === 40000 && afterSized.sha256 === sha(msb).toString("hex"));
  // a hash start lost on the way after a size lookup left another file's hash open: the retry starts this file's hash
  // again, never continues the other one's (the review of 2026-12-03)
  await client.sizePlaced("felt/felt.msb");
  unit.swallowNext = (m) => m[1] === 0x7D && m[4] === D.CMD.hash;
  const kitAfterLost = await client.hashPlaced("felt/kit.msb");
  check("a hash start lost after a size lookup left another file's hash open: this file's own hash, never the other's",
    kitAfterLost.size === 3000 && kitAfterLost.sha256 === sha(kit).toString("hex") && unit.swallowNext === null, JSON.stringify(kitAfterLost));
  const held = D.holdToRecord(kept, back.list, back.hashes, [{ path: "felt/felt.msb", missing: true }]);
  check("a file the record names that isn't there: not installed, not all good", !held.allGood && held.placed[0].words === "not on your OP-1");
  // a different file there: sent again, replacing it
  const msb2 = pack3("msb2", 40000, 21);
  unit.opened.length = 0;
  const out2 = await client.changePacks({ files: [], remove: [], place: [{ path: "felt/felt.msb", data: msb2, sha256: sha(msb2), id: "felt" }] }, { firmware: "1.7.3", saveRecord: (r) => { kept = JSON.parse(JSON.stringify(r)); return true; }, onAsked: (x) => { asked = x; } });
  check("a different file at its path: sent again alone, counted as replacing", out2.stage === "applied" && same(unit.opened, ["felt/felt.msb"]) && asked.filesComing === 1 && asked.filesReplacing === 1 && asked.newFiles === 0 && kept.placed[0].replaces && same(unit.pf.get("felt/felt.msb"), msb2), out2.words);
  unit.start();
  await D.reachDoorAgain(client, { takePorts: () => true, setTimer: () => 0, clearTimer: () => {}, onSlow: () => {} });
  // the same file again: nothing sent, nothing asked
  const before = b.sent.length;
  const same3 = await client.changePacks({ files: [], remove: [], place: [{ path: "felt/felt.msb", data: msb2, sha256: sha(msb2) }] }, { firmware: "1.7.3", saveRecord: () => true });
  check("the same file there: nothing sent, no commit, said so", same3.stage === "same" && /already/.test(same3.words) && !b.sent.slice(before).some((m) => m[1] === 0x7D && [D.CMD.place, D.CMD.commit, D.CMD.begin].includes(m[4])), same3.words);
  // 0B at the commit: the words name the file and its folder
  unit.pf.delete("felt/felt.msb");
  unit.pfOther.set("felt", "file");
  const out4 = await client.changePacks({ files: [], remove: [], place: [{ path: "felt/felt.msb", data: msb, sha256: sha(msb) }] }, { firmware: "1.7.3", saveRecord: () => true });
  check("a file in the folder's way (0B): refused by the unit, in words, nothing changed", out4.stage === "refused by the unit" && out4.apply.refused.reason === 11 && /felt\.msb in the felt folder/.test(out4.words), out4.words);
  unit.pfOther.clear();
  unit.pfOther.set("felt/felt.msb", "folder");
  unit.pkin.clear();
  const out5 = await client.changePacks({ files: [], remove: [], place: [{ path: "felt/felt.msb", data: msb, sha256: sha(msb) }] }, { firmware: "1.7.3", saveRecord: () => true });
  check("a folder in the file's place (0C): refused by the unit, in words", out5.stage === "refused by the unit" && out5.apply.refused.reason === 12, out5.words);
  // the page's refusals: a path out of 17.1, two files to one path, past the largest file
  const big = { length: 33554433, subarray: () => new Uint8Array(0) };
  const r1 = await client.changePacks({ files: [], place: [{ path: "felt", data: msb, sha256: sha(msb) }] }, {});
  const r2 = await client.changePacks({ files: [], place: [{ path: "felt/a.msb", data: msb, sha256: sha(msb) }, { path: "FELT/A.msb", data: msb, sha256: sha(msb) }] }, {});
  const r3 = await client.changePacks({ files: [], place: [{ path: "felt/a.msb", data: big, sha256: sha(msb) }] }, {});
  check("the page refuses a path out of 17.1, two files to one path, a file past 32 MiB, before anything is sent", r1.stage === "refused" && r2.stage === "refused" && /Two files go to/.test(r2.words) && r3.stage === "refused" && /bigger/.test(r3.words), [r1.words, r2.words, r3.words].join(" | "));
  // a file's place that is another's folder, either order, any capitals, of two packs: refused before anything is sent
  const sentBefore = b.sent.length;
  const r4 = await client.changePacks({ files: [], place: [{ path: "felt/kit", data: msb, sha256: sha(msb), id: "felt" }, { path: "Felt/Kit/a.wav", data: msb, sha256: sha(msb), id: "other" }] }, {});
  const r5 = await client.changePacks({ files: [], place: [{ path: "felt/kit/a.wav", data: msb, sha256: sha(msb) }, { path: "felt/kit", data: msb, sha256: sha(msb) }] }, {});
  // (a third file out of 17.1 stops this one before anything is sent, past the check of the first two)
  const r6 = await client.changePacks({ files: [], place: [{ path: "felt/kit", data: msb, sha256: sha(msb) }, { path: "felt/kit2/a.wav", data: msb, sha256: sha(msb) }, { path: "loose", data: msb, sha256: sha(msb) }] }, {});
  check("the page refuses a file to another's folder, in either order and any capitals, before anything is sent",
    r4.stage === "refused" && r4.words === "A file goes to felt/kit and another inside it, to Felt/Kit/a.wav." && r5.stage === "refused" && r5.words === "A file goes to felt/kit and another inside it, to felt/kit/a.wav." &&
    b.sent.length === sentBefore, [r4.words, r5.words].join(" | "));
  check("a name that only begins the same is no folder: not refused for it", r6.stage === "refused" && /^loose: /.test(r6.words) && !/inside it/.test(r6.words), r6.words);

  // an older door: hello 05 answered with 76 bytes; nothing for a pack's folder is ever sent
  const old = new UnitModel({ "base.pack": pack3("base", 5000, 1) }, { build: 8, tail });
  const bo = bench(old), co = new D.DoorClient(bo.io);
  await co.connect();
  const sentHello = old.received.find((m) => m[4] === D.CMD.hello);
  check("a door of build 8: hello 05 sent, answered with 76 bytes, it doesn't place", sentHello[7] === 5 && co.hello.loaderSaid && !co.canPlace() && co.context().place === false);
  const ro = await co.changePacks({ files: [{ name: "felt.pack", data: felt, sha256: sha(felt) }], remove: [], place: [{ path: "felt/felt.msb", data: msb, sha256: sha(msb) }] }, { firmware: "1.7.3", saveRecord: () => true });
  check("a change with files to a door that can't place: refused before anything is sent, in words", ro.stage === "refused" && /can't put a pack's own files/.test(ro.words) && !bo.sent.some((m) => m[1] === 0x7D && m[4] !== D.CMD.hello), ro.words);
  let threw = null;
  try { await co.hashPlaced("felt/felt.msb"); } catch (e) { threw = e; }
  check("hash 02 never asked of a door that can't place", threw instanceof D.DoorError && !bo.sent.some((m) => m[1] === 0x7D && m[4] === D.CMD.hash));
  check("an older door's change without files: as before", (await co.changePacks({ files: [{ name: "felt.pack", data: felt, sha256: sha(felt) }], remove: [] }, { firmware: "1.7.3", saveRecord: () => true, wantsCancel: () => true })).stage !== "refused");
  const ok9 = b.sent.concat(bo.sent).every((m) => m[1] !== 0x7D || D.checkMessage(m, Object.assign({}, ctx9, { maxMessage: 131072, maxOther: 131072 })) === null);
  check("every message sent in this section passes the check", ok9);
}

// ---------- 13. Bluetooth MIDI (the door's build 10, the protocol's section 18) ----------
// The page's side over Bluetooth: the io says its way, its longest message (241, one packet's) and its most in flight
// (8); the link keeps the order. At each data message the bench counts the data messages still waiting: sent, with no
// answer handed to the page for it or for a message sent after it (the order kept, an answer missing then is lost).
// Any other message sent while one waits, within two seconds of the last one sent, breaks the pace.

function btBench(unit, io = {}) {
  const b = { t: 0, queue: [], sent: [], log: [], waiting: [], seq: 0, breaches: [], tooLong: 0, mostInFlight: 0, released: 0, letGo: [], stop: false };
  b.io = Object.assign({
    way: "bluetooth", maxMessage: 241, inFlight: 8,
    send(bytes) {
      const m = Uint8Array.from(bytes), seq = ++b.seq, isData = m[0] === 0xF0 && m[1] === 0x7D && m[4] === D.CMD.data;
      if (isData) b.mostInFlight = Math.max(b.mostInFlight, b.waiting.filter((e) => e.data).length + 1);
      else if (b.waiting.length && b.t - b.waiting[b.waiting.length - 1].at < 2000) b.breaches.push("a message " + (b.t - b.waiting[b.waiting.length - 1].at) + " ms after one with no answer");
      if (m.length > b.io.maxMessage) b.tooLong++;
      const e = { seq, at: b.t, data: isData, m };
      b.sent.push(m); b.log.push(e); b.waiting.push(e);
      for (const a of unit.receive(m)) b.queue.push({ data: a, at: b.t, seq });
    },
    async next(ms) {
      if (b.queue.length) {
        const it = b.queue.shift();
        while (b.waiting.length && b.waiting[0].seq <= it.seq) b.waiting.shift();
        return { data: it.data, at: it.at };
      }
      b.t += ms; unit.tick(ms);
      return null;
    },
    now: () => b.t,
    async sleep(ms) { b.t += ms; unit.tick(ms); },
    stopped: () => b.stop,
    release() { b.released++; },
    letGo(why) { b.letGo.push(why); },
  }, io);
  return b;
}

{
  const tail = { generation: 2, most: 128, room: 16777216 };
  const btUnit = (files, more = {}) => new UnitModel(files, Object.assign({ build: 10, tail, way: "bluetooth" }, more));
  const unpacked = (m) => D.unpack(m.subarray(6, m.length - 1)).bytes;
  const offsetOf = (m) => { const p = unpacked(m); return (p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24)) >>> 0; };
  const door = (msgs) => msgs.filter((m) => m[1] === 0x7D);
  const dataOf = (msgs) => door(msgs).filter((m) => m[4] === D.CMD.data);
  const startOf = (b) => b.sent.length;

  // hello 06 and its 92 bytes
  const h06 = D.buildMessage(D.CMD.hello, 1, D.payloads.hello(D.HELLO_BLUETOOTH));
  check("18.3 hello 06: F0 7D 4F 46 20 01 00 06 F7, and the check lets it through", same(h06, hex("F0 7D 4F 46 20 01 00 06 F7")) && D.checkMessage(h06, {}) === null);
  const p84 = [...Array.from(answers["hello"].payload), 2, 0, 128, 0, ...le32(16777216), ...le32(33554432), 39, 4, 0, 0];
  const h92 = D.parseHello(Uint8Array.from([...p84, 1, 6, 241, 0, 3, 0, 0, 0]));
  check("18.3 hello's 92 bytes: way 1, 6 in flight, answers of 241 at most, connection 3; it places, 84's fields still read",
    h92.waySaid === true && h92.way === 1 && h92.inFlight === 6 && h92.answerMost === 241 && h92.connection === 3 && h92.canPlace === true && h92.placeMost === 33554432 && h92.pathMost === 39 && h92.packsMost === 128 && h92.protocol === 3, JSON.stringify(h92));
  const u92 = D.parseHello(Uint8Array.from([...p84, 0, 1, 0, 0, 0, 0, 0, 0]));
  check("18.3 hello's 92 bytes from USB: way 0, 1 in flight, answers of section 2.4", u92.way === 0 && u92.inFlight === 1 && u92.answerMost === 0 && u92.canPlace === true);
  check("hello's 84 bytes say no way", D.parseHello(Uint8Array.from(p84)).waySaid === undefined && D.parseHello(Uint8Array.from(p84)).canPlace === true);
  const refuses = (n) => { try { D.parseHello(Uint8Array.from([...p84, 1, 6, 241, 0, 3, 0, 0, 0, 0]).slice(0, n)); return false; } catch (e) { return e.kind === "protocol"; } };
  check("hello: 85, 91 and 93 bytes refused", refuses(85) && refuses(91) && refuses(93));

  // over USB, a door of build 10: hello 05 as before, its 84 bytes, one message at a time
  const usb = new UnitModel({ "base.pack": pack3("base", 5000, 1) }, { build: 10, tail });
  const bu = bench(usb), cu = new D.DoorClient(bu.io);
  await cu.connect();
  check("over USB to a door of build 10: hello 05 sent (F0 7D 4F 46 20 00 00 05 F7), 84 bytes, the window 1, the USB limits (the page caps 65,536)",
    same(usb.received.find((m) => m[4] === D.CMD.hello), hex("F0 7D 4F 46 20 00 00 05 F7")) && cu.hello.waySaid === undefined && cu.canPlace() && cu.limits.window === 1 && cu.limits.piece === 16384 && cu.limits.maxMessage === D.PAGE_MAX_MESSAGE, JSON.stringify(cu.limits));
  const fu = pack3("u", 40000, 3);
  const ru = await cu.sendFile({ name: "u.pack", data: fu, sha256: sha(fu) });
  check("over USB: a file sent one message at a time in pieces of 16,384, kept, the pace held",
    ru.kept && dataOf(bu.sent).length === 3 && same(usb.pkin.get("u.pack").data, fu) && bu.breaches.length === 0);

  // over USB, a link that drops bytes from the middle of a long message (as Linux's snd-seq-midi does past its 4,096-byte
  // buffer): the message still unpacks and the unit answers a smaller received. The file goes again from its begin, as
  // after a fingerprint that differs; once the three tries are used up, abort ends the open transfer and the page stops
  // with "short". lossyUnit(from, until): the data messages from the from-th to the until-th (every later one when until
  // is left out) lose bytes past their first 4,096.
  const lossyUnit = (shortFrom, shortUntil = Infinity) => {
    const u = new UnitModel({ "base.pack": pack3("base", 5000, 1) }, { build: 10, tail });
    const receive = u.receive.bind(u);
    let nData = 0;
    u.receive = (m) => {
      const isData = m[1] === 0x7D && m[4] === D.CMD.data;
      if (isData) nData++;
      const cut = isData && m.length > 4096 && nData >= shortFrom && nData <= shortUntil;
      return receive(cut ? Uint8Array.from([...m.subarray(0, 4096), ...m.subarray(4096 + 8 * 300)]) : m);
    };
    return u;
  };
  const begins = (msgs) => door(msgs).filter((m) => m[4] === D.CMD.begin).length;

  // one piece short (the second data message): the file begun again, sent whole, kept
  const once = lossyUnit(2, 2), bo = bench(once), co = new D.DoorClient(bo.io);
  await co.connect();
  const ro = await co.sendFile({ name: "o.pack", data: fu, sha256: sha(fu) });
  check("over USB: one piece arrives short: the file begun again from its start, sent whole and kept, the fault noted",
    ro.kept && ro.removedRetries === 1 && begins(bo.sent) === 2 && dataOf(bo.sent).length === 5 && same(once.pkin.get("o.pack").data, fu) && co.faults.some((f) => /reached your OP-1 as 14284 bytes; sending it again/.test(f.text)) && bo.breaches.length === 0,
    JSON.stringify({ kept: ro.kept, retries: ro.removedRetries, begins: begins(bo.sent), data: dataOf(bo.sent).length }));

  // every long piece short: three begins, then abort, then "short" with its words
  const lossy = lossyUnit(1), bl = bench(lossy), cl = new D.DoorClient(bl.io);
  await cl.connect();
  let shortErr = null;
  try { await cl.sendFile({ name: "l.pack", data: fu, sha256: sha(fu) }); } catch (e) { shortErr = e; }
  const lastSent = door(bl.sent).at(-1);
  check("over USB: every piece arrives short: the file begun three times, the open transfer ended with abort, then \"short\"",
    shortErr instanceof D.DoorError && shortErr.kind === "short" && /16384 bytes reached your OP-1 as 14284 bytes, three times over/.test(shortErr.message) &&
      begins(bl.sent) === 3 && dataOf(bl.sent).length === 3 && lastSent[4] === D.CMD.abort && lossy.xfer === null && !lossy.pkin.has("l.pack"),
    shortErr ? shortErr.kind + ": " + shortErr.message + " " + JSON.stringify({ begins: begins(bl.sent), data: dataOf(bl.sent).length }) : "no error");

  check("over USB: a short piece's faults are marked as a loss (FAULT_LOSS), for the page's Linux words",
    co.faults.some((f) => f.kind === D.FAULT_LOSS) && cl.faults.some((f) => f.kind === D.FAULT_LOSS));

  // over USB, a link that loses the end of a long message (its F7 among it): the unit never answers the piece, status
  // says it has not taken it, and the piece goes again; after three in a row with no answer, abort, then "short".
  // endlessUnit(from, until): the data messages from the from-th to the until-th lose their end.
  const endlessUnit = (lostFrom, lostUntil = Infinity) => {
    const u = new UnitModel({ "base.pack": pack3("base", 5000, 1) }, { build: 10, tail });
    const receive = u.receive.bind(u);
    let nData = 0;
    u.receive = (m) => {
      const isData = m[1] === 0x7D && m[4] === D.CMD.data;
      if (isData) nData++;
      return isData && m.length > 4096 && nData >= lostFrom && nData <= lostUntil ? [] : receive(m);
    };
    return u;
  };
  const endOnce = endlessUnit(2, 2), be1 = bench(endOnce), ce1 = new D.DoorClient(be1.io);
  await ce1.connect();
  const re1 = await ce1.sendFile({ name: "e.pack", data: fu, sha256: sha(fu) });
  check("over USB: one piece loses its end: no answer, status, the piece again, the file kept, the fault marked as a loss",
    re1.kept && dataOf(be1.sent).length === 4 && same(endOnce.pkin.get("e.pack").data, fu) && ce1.faults.some((f) => f.kind === D.FAULT_LOSS && /no answer to data/.test(f.text)) && be1.breaches.length === 0,
    JSON.stringify({ kept: re1.kept, data: dataOf(be1.sent).length }));
  const endAlways = endlessUnit(1), be2 = bench(endAlways), ce2 = new D.DoorClient(be2.io);
  await ce2.connect();
  let endErr = null;
  try { await ce2.sendFile({ name: "n.pack", data: fu, sha256: sha(fu) }); } catch (e) { endErr = e; }
  check("over USB: every piece loses its end: three sends of the first piece, abort, then \"short\" (never sent forever)",
    endErr instanceof D.DoorError && endErr.kind === "short" && /16384 bytes got no answer from your OP-1, 3 times in a row/.test(endErr.message) &&
      dataOf(be2.sent).length === 3 && door(be2.sent).at(-1)[4] === D.CMD.abort && endAlways.xfer === null && !endAlways.pkin.has("n.pack"),
    endErr ? endErr.kind + ": " + endErr.message + " " + JSON.stringify({ data: dataOf(be2.sent).length }) : "no error");

  // over Bluetooth: hello 06, the limits held to one packet, the window
  const unit = btUnit({ "base.pack": pack3("base", 5000, 1) });
  const b = btBench(unit), client = new D.DoorClient(b.io);
  const c = await client.connect();
  const sentHello = unit.received.find((m) => m[4] === D.CMD.hello);
  check("over Bluetooth: hello 06 sent, answered with 92 bytes, way 1, 6 in flight, it places",
    c.kind === "door" && same(sentHello, hex("F0 7D 4F 46 20 00 00 06 F7")) && client.hello.way === 1 && client.hello.inFlight === 6 && client.hello.answerMost === 241 && client.hello.maxMessage === 252 && client.hello.piece === 210 && client.canPlace());
  check("the limits: the largest message 241 (the io's, below the door's 252), the piece 200, the window 6 (the door's 6, the io's 8)",
    client.limits.maxMessage === 241 && client.limits.piece === 200 && client.limits.window === 6 && client.limits.maxOther === 128, JSON.stringify(client.limits));
  const limitsOf = (io) => { const x = new D.DoorClient(Object.assign({ send() {}, now: () => 0, sleep: async () => {}, stopped: () => false }, io)); x.applyLimits(client.hello); return x.limits; };
  const l252 = limitsOf({ way: "bluetooth", inFlight: 8 });
  check("an io that says no longest message: the door's 252 and its piece 210", l252.maxMessage === 252 && l252.piece === 210 && l252.window === 6);
  check("an io of 4 in flight: the window 4; an io that says none: 1", limitsOf({ way: "bluetooth", maxMessage: 241, inFlight: 4 }).window === 4 && limitsOf({ way: "bluetooth", maxMessage: 241 }).window === 1);
  check("a hello without field 85 over Bluetooth: the window 1", (() => { const x = new D.DoorClient({ way: "bluetooth", maxMessage: 241, inFlight: 8 }); x.applyLimits(Object.assign({}, client.hello, { inFlight: undefined })); return x.limits.window === 1 && x.limits.piece === 200; })());
  check("an io without way (USB) given the 92 bytes: the window 1", limitsOf({ inFlight: 8 }).window === 1 && limitsOf({}).window === 1);

  // a file of 413,137 bytes over Bluetooth with the window
  const big = pack3("big", 413137, 5);
  let from = startOf(b);
  const t0 = b.t;
  const steps = [];
  const r1 = await client.sendFile({ name: "big.pack", data: big, sha256: sha(big) }, { onStep: (x) => steps.push(x.received) });
  const m1 = door(b.sent.slice(from)), d1 = dataOf(m1);
  check("over Bluetooth: a file of 413,137 bytes kept, the unit's copy byte for byte and its SHA-256", r1.kept && same(unit.pkin.get("big.pack").data, big) && sha(unit.pkin.get("big.pack").data).equals(sha(big)) && r1.sha256 === sha(big).toString("hex"));
  check("the window used: 6 data messages waiting, never more", b.mostInFlight === 6, String(b.mostInFlight));
  check("no message longer than 241 bytes; every data but the last at the piece, 241 bytes", b.tooLong === 0 && m1.every((m) => m.length <= 241) && d1.slice(0, -1).every((m) => m.length === 241) && unit.tooLongIn === 0);
  check("every message passes the check with the Bluetooth limits", m1.every((m) => D.checkMessage(m, client.context()) === null));
  check("each data at the offset after the one before, its own number", d1.every((m, i) => offsetOf(m) === i * 200) && d1.every((m, i) => i === 0 || m[5] === ((d1[i - 1][5] + 1) & 0x3F)));
  check("every other message one at a time (the pace held), no look needed, the answers under 241 bytes", b.breaches.length === 0 && !m1.some((m) => m[4] === D.CMD.status) && unit.tooLongOut.length === 0, b.breaches.slice(0, 3).join("; "));
  check("the progress said piece by piece up to the size", steps.length > 2066 && steps[steps.length - 1] === 413137);
  check("on a link that loses nothing, no wait at all: end 00 goes as soon as the last piece is answered", b.t === t0, String(b.t - t0) + " ms");
  const count = (cmd, first) => m1.filter((m) => m[4] === cmd && (first === undefined || unpacked(m)[0] === first)).length;
  const n1 = { begin: count(D.CMD.begin), data: count(D.CMD.data), close: count(D.CMD.end, 0), check: count(D.CMD.end, 1) };
  check("the messages: 1 begin, 2,066 data, 1 end 00, 26 end 01", n1.begin === 1 && n1.data === 2066 && n1.close === 1 && n1.check === 26 && m1.length === 2094, JSON.stringify(n1));
  console.log("Bluetooth: a file of 413,137 bytes, window 6, pieces of 200: " + m1.length + " messages (" + n1.begin + " begin, " + n1.data + " data, " + n1.close + " end 00, " + n1.check + " end 01)");

  // a piece lost on the link mid-file: the next piece's status 5 and its received, the pieces in flight dropped
  const u2 = btUnit({ "base.pack": pack3("base", 5000, 1) }), b2 = btBench(u2), c2 = new D.DoorClient(b2.io);
  await c2.connect();
  const f2 = pack3("f2", 30000, 6);
  u2.lose.add(u2.linkCount + 1 + 40);                            // the begin, then the 40th piece lost
  from = startOf(b2);
  const r2 = await c2.sendFile({ name: "f2.pack", data: f2, sha256: sha(f2) });
  const m2 = door(b2.sent.slice(from)), d2 = dataOf(m2);
  const lostAt = u2.lostOnLink.length === 1 && u2.lostOnLink[0][4] === D.CMD.data ? offsetOf(u2.lostOnLink[0]) : -1;
  const fives = u2.gave.filter((g) => g.cmd === D.CMD.data && g.status === 5).length;
  check("a piece lost mid-file: the file kept, its SHA-256 the unit's", r2.kept && lostAt === 7800 && same(u2.pkin.get("f2.pack").data, f2) && sha(u2.pkin.get("f2.pack").data).equals(sha(f2)), JSON.stringify({ kept: r2.kept, lostAt }));
  check("recovered from the status 5 answer: the pieces in flight dropped, their answers ignored, sent again from its received (the lost piece and the 5 behind it), no look",
    fives === 5 && c2.counts.lateIgnored === 4 && d2.filter((m) => offsetOf(m) === 7800).length === 2 && !m2.some((m) => m[4] === D.CMD.status) && d2.length === 150 + 6, JSON.stringify({ fives, late: c2.counts.lateIgnored, data: d2.length }));
  check("a piece lost: never more than 6 waiting, no message over 241 bytes, the pace held", b2.mostInFlight <= 6 && b2.tooLong === 0 && b2.breaches.length === 0 && u2.tooLongOut.length === 0, b2.breaches.join("; "));

  // the answer to the last piece lost: two seconds, the status look, then end
  const u3 = btUnit({ "base.pack": pack3("base", 5000, 1) }), b3 = btBench(u3), c3 = new D.DoorClient(b3.io);
  await c3.connect();
  const f3 = pack3("f3", 10050, 7);
  u3.loseAnswer = (m) => { if (u3.lastLost || m[4] !== D.CMD.data) return false; const p = unpacked(m); return offsetOf(m) + p.length - 4 === f3.length && (u3.lastLost = true); };
  from = startOf(b3);
  const r3 = await c3.sendFile({ name: "f3.pack", data: f3, sha256: sha(f3) });
  const l3 = b3.log.slice(from).filter((e) => e.m[1] === 0x7D);
  const lastData = l3.map((e) => e.m[4]).lastIndexOf(D.CMD.data);
  check("the last piece's answer lost: the file kept, its SHA-256 the unit's", r3.kept && u3.lastLost && same(u3.pkin.get("f3.pack").data, f3));
  check("the look: status 2 s after the last piece, then end 00, no piece sent again",
    l3[lastData + 1].m[4] === D.CMD.status && l3[lastData + 1].at - l3[lastData].at >= 2000 && l3[lastData + 2].m[4] === D.CMD.end && dataOf(l3.map((e) => e.m)).length === 51 && c3.counts.lostAnswers === 1 && b3.breaches.length === 0, JSON.stringify(l3.slice(lastData, lastData + 3).map((e) => [e.m[4], e.at])));

  // the tape moving mid-file: status 12, the pieces in flight dropped, the one at received again about once a second, alone
  const u4 = btUnit({ "base.pack": pack3("base", 5000, 1) }), b4 = btBench(u4), c4 = new D.DoorClient(b4.io);
  await c4.connect();
  const f4 = pack3("f4", 20000, 8);
  u4.tape = { at: 10000, ms: 2500 };
  const tapeSaid = [];
  from = startOf(b4);
  const r4 = await c4.sendFile({ name: "f4.pack", data: f4, sha256: sha(f4) }, { onTape: (on) => tapeSaid.push(on) });
  const l4 = b4.log.slice(from).filter((e) => e.data);
  const at10k = l4.filter((e) => offsetOf(e.m) === 10000);
  const twelves = u4.gave.filter((g) => g.cmd === D.CMD.data && g.status === 12).length;
  const firstAgain = l4.indexOf(at10k[1]), lastAgain = l4.indexOf(at10k[at10k.length - 1]);
  check("the tape moving mid-file: the file kept, its SHA-256 the unit's", r4.kept && same(u4.pkin.get("f4.pack").data, f4) && sha(u4.pkin.get("f4.pack").data).equals(sha(f4)));
  check("status 12 three times, the piece at received sent again a second apart, alone while the tape moved, the page told stop then go",
    twelves === 3 && at10k.length === 4 && at10k.slice(1).every((e, i) => e.at - at10k[i].at >= 1000) && l4.slice(firstAgain, lastAgain + 1).every((e) => offsetOf(e.m) === 10000) &&
    tapeSaid[0] === true && tapeSaid[tapeSaid.length - 1] === false && b4.mostInFlight <= 6 && b4.breaches.length === 0, JSON.stringify({ twelves, sends: at10k.map((e) => e.at), tapeSaid }));

  // list and logread read whole under answers of 241 bytes (fewer entries and fewer bytes than asked)
  const files20 = {};
  for (let i = 0; i < 20; i++) files20["a-pack-with-a-rather-long-name-" + String(i).padStart(2, "0") + ".pack"] = pack3("p" + i, 100 + i, i);
  const logName = "log_2026-12-02_12.00.00_0.txt", body = Uint8Array.from({ length: 5000 }, (_, i) => (i * 13 + 5) & 255);
  const logs11 = [{ name: logName, data: body }, ...Array.from({ length: 10 }, (_, k) => ({ name: "log_2026-12-01_1" + k + ".00.00_0.txt", data: pack3("l", 50, k) }))];
  const u5 = btUnit(files20, { logs: logs11 }), b5 = btBench(u5), c5 = new D.DoorClient(b5.io);
  await c5.connect();
  const L5 = await c5.listPacks(0);
  check("a list of 20 files: 4 entries an answer under 241 bytes, asked again from first + count, all 20 read",
    L5.total === 20 && L5.entries.length === 20 && L5.entries.map((e) => e.name).join() === Object.keys(files20).sort(byBytes).join() && same(u5.listFirsts, [0, 4, 8, 12, 16]) && u5.tooLongOut.length === 0, JSON.stringify(u5.listFirsts));
  const LL = await c5.listLogs();
  const logsFirsts = door(b5.sent).filter((m) => m[4] === D.CMD.logs).map((m) => unpacked(m)[0]);
  check("logs: 5 names an answer, all 11 read", LL.count === 11 && LL.entries.length === 11 && LL.entries.every((e, i) => e.name === logs11[i].name) && same(logsFirsts, [0, 5, 10]), JSON.stringify(logsFirsts));
  u5.logReads.length = 0;
  const g5 = await c5.readLog(logName);
  check("a log of 5,000 bytes: 195 bytes an answer, read on from offset + bytes received, whole",
    same(g5.data, body) && !g5.cut && u5.logReads.length === 26 && u5.logReads.every((r, i) => r.offset === i * 195) && u5.tooLongOut.length === 0, JSON.stringify(u5.logReads.slice(0, 3)));
  // the io's packet shrinks mid-file (a Bluetooth stack that refuses a long packet: ble.mjs steps down): the pieces follow it
  const u6 = btUnit({ "base.pack": pack3("base", 5000, 1) }), b6 = btBench(u6), c6 = new D.DoorClient(b6.io);
  await c6.connect();
  const f6 = pack3("shrink", 30000, 7);
  let sentData6 = 0;
  const send6 = b6.io.send;
  b6.io.send = (bytes) => { const r = send6(bytes); if (bytes[1] === 0x7D && bytes[4] === D.CMD.data && ++sentData6 === 40) b6.io.maxMessage = 179; return r; };
  const r6 = await c6.sendFile({ name: "shrink.pack", data: f6, sha256: sha(f6) });
  const d6 = dataOf(b6.sent);
  check("the io's packet shrinks mid-file (messages of 241, then 179): every later piece fits it, the file kept whole",
    r6.kept && same(u6.pkin.get("shrink.pack").data, f6) && b6.tooLong === 0 && d6.length > 40 && d6.slice(0, 40).every((m) => m.length === 241) && d6.slice(40).every((m) => m.length <= 179) && d6.slice(40, -1).some((m) => m.length === 179),
    JSON.stringify(d6.slice(38, 44).map((m) => m.length)));
  check("every answer of this section's Bluetooth units at most 241 bytes, no message over 241 sent", [unit, u2, u3, u4, u5].every((u) => u.tooLongOut.length === 0 && u.tooLongIn === 0) && [b, b2, b3, b4, b5].every((x) => x.tooLong === 0));
}

console.log((failed ? "FAILED: " : "OK: ") + passed + " passed, " + failed + " failed");
process.exitCode = failed ? 1 : 0;
