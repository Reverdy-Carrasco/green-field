// Checks ble.mjs, the install page's Bluetooth MIDI io for the door, with no unit and no Bluetooth:
//
//   node builder/validate-ble.mjs
//
// Against a simulated navigator.bluetooth (a unit whose characteristic records each write, refuses a write longer than
// its packet size as the browser does, sends notifications, drops its connection and comes back):
// - the packet size found by trying 244, 182, 128, 64, and maxMessage following it;
// - one message a packet, byte for byte as Bluetooth MIDI frames it; a message too long for one packet refused, never split;
//   only the identity request and the door's messages carried;
// - incoming SysEx in one packet and spread over three read whole; MIDI clock (F8) between and inside packets dropped;
// - writes in the order sent, never two at once; a failed write reported;
// - release (notifications stopped, connection closed, the device kept), letGo staying on the page, reconnect to the same
//   device without asking the owner to pick it again, and giving up after its limit;
// - DoorClient over this io: hello unanswered, then the identity request answered: "no door";
// - the install page (index.html): its Bluetooth button and its words, the pick asked inside the click, and its
//   Bluetooth part lifted out of the page and run here: a restart followed on the page to the check after it;
// - the same page over USB: the restart followed, the watch for a unit that went away, connect waiting for the page's own
//   files before it opens a link, and the page's background check of the manuals giving way to what the owner starts.
// A clock that jumps to each timer keeps the two-second waits instant. Exit 0 when every check passes.
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import * as B from "./ble.mjs";
import * as D from "./door.mjs";
import * as P from "./packs-live.mjs";
import { LISTING_MISSING, unitManualPath } from "./catalog.mjs";

const here = dirname(fileURLToPath(import.meta.url));

let passed = 0, failed = 0;
function check(what, ok, more = "") {
  lastCheck = what;
  if (ok) passed++;
  else { failed++; console.log("FAIL  " + what + (more ? "  " + more : "")); }
}
// A page that waits for something that never comes would leave the test waiting too: it ends here instead, as a failure.
let lastCheck = "none yet";
setTimeout(() => { console.log("FAIL  the test did not end within 60 seconds; its last check: " + lastCheck); process.exit(1); }, 60000).unref();
const hex = (b) => D.toHex(b);
const same = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);
const ticks = async (n = 20) => { for (let i = 0; i < n; i++) await Promise.resolve(); };

// A clock that jumps to its next timer a real millisecond after it is set, once every promise before it has settled.
function fastClock(start = 0) {
  const c = { t: start, timers: new Map(), seq: 0, scheduled: false };
  const kick = () => { if (!c.scheduled && c.timers.size) { c.scheduled = true; setTimeout(fire, 1); } };
  function fire() {
    c.scheduled = false;
    let first = null;
    for (const x of c.timers.values()) if (!first || x.due < first.due || (x.due === first.due && x.id < first.id)) first = x;
    if (first) {
      c.timers.delete(first.id);
      if (first.due > c.t) c.t = first.due;
      first.fn();
    }
    kick();
  }
  c.now = () => c.t;
  c.setTimer = (fn, ms) => { const id = ++c.seq; c.timers.set(id, { id, due: c.t + Math.max(0, ms), fn }); kick(); return id; };
  c.clearTimer = (id) => { c.timers.delete(id); };
  return c;
}

function err(name, message) { const e = new Error(message); e.name = name; return e; }

// The simulated navigator.bluetooth with one unit. unit.limit: the longest packet its link carries.
function fakeBluetooth(clock, { limit = 244, answerIdentity = true, hears = null } = {}) {
  const bt = { requests: 0, options: null, writes: [], concurrent: 0, overlaps: 0, failNext: false, characteristics: [] };
  const listeners = new Map();
  const fire = (type) => { for (const f of listeners.get(type) || []) f({ type, target: dev }); };
  const dev = {
    name: "OP-1 field (simulated)", limit, away: false, connects: 0,
    addEventListener(type, f) { if (!listeners.has(type)) listeners.set(type, new Set()); listeners.get(type).add(f); },
    removeEventListener(type, f) { const s = listeners.get(type); if (s) s.delete(f); },
    gatt: {
      connected: false,
      async connect() {
        dev.connects++;
        await ticks(3);
        if (dev.away) throw err("NetworkError", "Connection attempt failed.");
        dev.gatt.connected = true;
        return server;
      },
      disconnect() { if (!dev.gatt.connected) return; dev.gatt.connected = false; if (dev.char) dev.char.notifying = false; queueMicrotask(() => fire("gattserverdisconnected")); },
    },
    char: null,
    // the unit's side: the connection ends (it restarts), and it is away until back() is called
    drop() { dev.away = true; dev.gatt.connected = false; if (dev.char) dev.char.notifying = false; fire("gattserverdisconnected"); },
    back() { dev.away = false; },
    // the unit sends packets as notifications
    notify(packets) { for (const p of packets) dev.char.emit(p); },
  };
  const server = {
    async getPrimaryService(uuid) {
      await ticks(2);
      if (uuid !== B.BLE_MIDI_SERVICE) throw err("NotFoundError", "No Services matching UUID found in Device.");
      return {
        async getCharacteristic(u) {
          await ticks(2);
          if (u !== B.BLE_MIDI_CHARACTERISTIC) throw err("NotFoundError", "No Characteristics matching UUID found.");
          dev.char = makeCharacteristic();
          bt.characteristics.push(dev.char);
          return dev.char;
        },
      };
    },
  };
  function makeCharacteristic() {
    const ls = new Set();
    const c = {
      notifying: false, value: null, properties: { writeWithoutResponse: true, notify: true, read: true },
      addEventListener(type, f) { if (type === "characteristicvaluechanged") ls.add(f); },
      removeEventListener(type, f) { if (type === "characteristicvaluechanged") ls.delete(f); },
      listenerCount: () => ls.size,
      async startNotifications() { await ticks(2); if (!dev.gatt.connected) throw err("NetworkError", "GATT Server is disconnected."); c.notifying = true; return c; },
      async stopNotifications() { await ticks(1); c.notifying = false; return c; },
      async writeValueWithoutResponse(value) {
        const b = Uint8Array.from(value instanceof Uint8Array ? value : new Uint8Array(value.buffer ?? value, value.byteOffset ?? 0, value.byteLength));
        bt.concurrent++;
        if (bt.concurrent > 1) bt.overlaps++;
        try {
          await ticks(1 + Math.floor(Math.random() * 6));
          if (!dev.gatt.connected || dev.char !== c) throw err("NetworkError", "GATT Server is disconnected. Cannot perform GATT operations.");
          if (b.length > dev.limit) throw err("NotSupportedError", "GATT operation failed for unknown reason.");
          if (bt.failNext) { bt.failNext = false; throw err("NetworkError", "GATT operation failed for unknown reason."); }
          bt.writes.push({ bytes: b, char: c });
          unitHears(b);
        } finally {
          bt.concurrent--;
        }
      },
      emit(p) {
        if (!c.notifying) return;
        c.value = new DataView(Uint8Array.from(p).buffer);
        for (const f of ls) f({ type: "characteristicvaluechanged", target: c });
      },
    };
    return c;
  }
  // The unit's firmware in this model: it answers the identity request (one whole packet) and nothing else; hears(p),
  // when given, answers first (a door: section 8), true when it took the packet.
  function unitHears(p) {
    if (hears && hears(p)) return;
    if (!answerIdentity) return;
    const msg = [0xF0, ...p.subarray(3, p.length - 2), 0xF7];
    if (p.length === 9 && same(msg, D.IDENTITY_REQUEST)) {
      const reply = [0xF0, 0x7E, 0x7F, 0x06, 0x02, 0x7D, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0xF7];
      queueMicrotask(() => dev.notify([B.framePacket(reply, clock.now())]));
    }
  }
  bt.requestDevice = async (options) => { bt.requests++; bt.options = options; await ticks(1); return dev; };
  bt.dev = dev;
  return bt;
}

function doorMessage(length, command = D.CMD.data) {
  const m = new Uint8Array(length).fill(0x11);
  m.set(D.HEADER, 0);
  m[4] = command;
  m[5] = 0x01;
  m[length - 1] = 0xF7;
  return m;
}

async function openIo(options = {}) {
  const clock = options.clock ?? fastClock(options.start ?? 0);
  const bt = fakeBluetooth(clock, options);
  const faults = [], drops = [], letGo = [];
  const io = new B.BleDoorIo({ bluetooth: bt, clock, onFault: (f) => faults.push(f.text), onDrop: () => drops.push(clock.now()), onLetGo: (w) => letGo.push(w) });
  await io.open();
  return { clock, bt, io, faults, drops, letGo, dev: bt.dev };
}

const t0 = Date.now();

// ---------- 1. availability, the pick, the connection ----------
{
  check("bluetoothAvailable: an object with requestDevice", B.bluetoothAvailable({ requestDevice() {} }) === true);
  check("bluetoothAvailable: none, null, or no requestDevice", !B.bluetoothAvailable(undefined) && !B.bluetoothAvailable(null) && !B.bluetoothAvailable({}));
  let threw = false;
  try { new B.BleDoorIo({ bluetooth: {}, clock: fastClock() }); } catch (e) { threw = true; }
  check("BleDoorIo refuses an object with no requestDevice", threw);

  const { bt, io, dev } = await openIo();
  const f = bt.options && bt.options.filters;
  check("requestDevice called once", bt.requests === 1);
  check("the pick filters on the Bluetooth MIDI service", Array.isArray(f) && f.some((x) => x.services && x.services.includes(B.BLE_MIDI_SERVICE)) && bt.options.optionalServices.includes(B.BLE_MIDI_SERVICE), JSON.stringify(bt.options));
  check("connected, notifications on", io.connected === true && dev.char.notifying === true && io.device === dev);
  check("packet size 244 to begin with, maxMessage 241, 8 in flight, way bluetooth", io.packetSize === 244 && io.maxMessage === 241 && io.inFlight === 8 && io.way === "bluetooth", io.packetSize + " " + io.maxMessage + " " + io.inFlight);
  let again = false;
  try { await io.open(); } catch (e) { again = true; }
  check("open() a second time refused (reconnect() is for the same unit)", again && bt.requests === 1);
}

// ---------- 2. one message, one packet, byte for byte ----------
{
  const { clock, bt, io } = await openIo({ start: 1234.7 });
  const status = Uint8Array.from([0xF0, 0x7D, 0x4F, 0x46, 0x29, 0x05, 0xF7]);
  await io.send(status);
  // 1234 ms: timestamp 0x4D2, header 0x80 | 0x09, low byte 0x80 | 0x52
  const want = [0x89, 0xD2, 0xF0, 0x7D, 0x4F, 0x46, 0x29, 0x05, 0xD2, 0xF7];
  check("a door message framed as one packet, byte for byte", bt.writes.length === 1 && same(bt.writes[0].bytes, want), bt.writes[0] && hex(bt.writes[0].bytes));
  clock.t = 10000;                     // 10000 & 0x1FFF = 1808 = 0x710: header 0x8E, low byte 0x90
  await io.send(Uint8Array.from(D.IDENTITY_REQUEST));
  check("the identity request framed, the timestamp wrapped at 13 bits", same(bt.writes[1].bytes, [0x8E, 0x90, 0xF0, 0x7E, 0x7F, 0x06, 0x01, 0x90, 0xF7]), hex(bt.writes[1].bytes));
  check("framePacket matches", same(B.framePacket(status, 1234.7), want));

  const r = await io.send(doorMessage(241));
  check("a message of 241 bytes goes in one packet of 244", r.ok && bt.writes.length === 3 && bt.writes[2].bytes.length === 244 && bt.writes[2].bytes[243] === 0xF7);
  let why = "";
  try { io.send(doorMessage(242)); } catch (e) { why = e.message; }
  await ticks(20);
  check("a message of 242 bytes refused, nothing written, never split", /never split/.test(why) && bt.writes.length === 3, why);
  const refusedAll = [
    Uint8Array.from([0x90, 0x3C, 0x7F]),                                   // a note
    Uint8Array.from([0xB0, 0x07, 0x00]),                                   // a control change
    Uint8Array.from([0xF0, 0x7E, 0x7F, 0x06, 0x02, 0xF7]),                 // a SysEx that is not the identity request
    Uint8Array.from([0xF0, 0x00, 0x21, 0x10, 0x01, 0x02, 0xF7]),           // another maker's SysEx
    Uint8Array.from([0xF0, 0x7D, 0x4F, 0x46, 0x29, 0x85, 0xF7]),           // a byte of 0x80 or more inside
    Uint8Array.from([0xF0, 0x7D, 0x4F, 0x46, 0x29, 0x05]),                 // no F7
  ].map((m) => { try { io.send(m); return false; } catch (e) { return true; } });
  await ticks(20);
  check("only the identity request and the door's messages are carried", refusedAll.every(Boolean) && bt.writes.length === 3, JSON.stringify(refusedAll));
}

// ---------- 3. the packet size found by trying ----------
{
  const { bt, io, faults } = await openIo({ limit: 128 });
  const a = await io.send(doorMessage(200));
  check("a link of 128: the 203-byte packet refused, the size steps to 182", !a.ok && io.packetSize === 182 && io.maxMessage === 179 && bt.writes.length === 0, io.packetSize);
  const b = await io.send(doorMessage(179));
  check("then the 182-byte packet refused, the size steps to 128", !b.ok && io.packetSize === 128 && io.maxMessage === 125);
  const c = await io.send(doorMessage(125));
  check("then a message of 125 goes in one packet of 128", c.ok && bt.writes.length === 1 && bt.writes[0].bytes.length === 128);
  let threw = false;
  try { io.send(doorMessage(126)); } catch (e) { threw = true; }
  check("and one of 126 is refused at once", threw && io.packetSize === 128);
  check("each step said through onFault", faults.filter((t) => /packets of (182|128) bytes from now on/.test(t)).length === 2, JSON.stringify(faults));

  const small = await openIo({ limit: 70 });
  await small.io.send(doorMessage(241));
  await small.io.send(doorMessage(179));
  await small.io.send(doorMessage(125));
  const d = await small.io.send(doorMessage(61));
  check("a link of 70: 244, 182, 128 refused, 64 taken", d.ok && small.io.packetSize === 64 && small.io.maxMessage === 61 && small.bt.writes.length === 1);

  const big = await openIo({ limit: 244 });
  await big.io.send(doorMessage(241));
  check("a link of 244: the first size kept", big.io.packetSize === 244 && big.bt.writes.length === 1);

  const queued = await openIo({ limit: 182 });
  const p1 = queued.io.send(doorMessage(241)), p2 = queued.io.send(doorMessage(200)), p3 = queued.io.send(doorMessage(100));
  const [q1, q2, q3] = await Promise.all([p1, p2, p3]);
  check("a long message queued behind a refused one is not tried at the old size; the next short one goes", !q1.ok && !q2.ok && q2.error === "too long" && q3.ok && queued.io.packetSize === 182 && queued.bt.writes.length === 1);
}

// ---------- 4. incoming messages ----------
{
  const { io, dev } = await openIo();
  const answer = Uint8Array.from([0xF0, 0x7D, 0x4F, 0x46, 0x20, 0x01, 0x00, 0x05, 0x10, 0x20, 0xF7]);
  dev.notify([B.framePacket(answer, 50)]);
  const one = await io.next(100);
  check("a SysEx in one packet read whole", one && same(one.data, answer), one && hex(one.data));

  // the same kind of answer of 40 bytes spread over three packets: header, timestamp, F0, data | header, data | header, data, timestamp, F7
  const long = new Uint8Array(40).fill(0x22); long.set(D.HEADER, 0); long[4] = 0x21; long[5] = 0x02; long[39] = 0xF7;
  const body = Array.from(long.subarray(1, 39));
  dev.notify([[0x80, 0x81, 0xF0, ...body.slice(0, 12)], [0x80, ...body.slice(12, 25)], [0x80, ...body.slice(25), 0x82, 0xF7]]);
  const three = await io.next(100);
  check("a SysEx spread over three packets read whole", three && same(three.data, long), three && hex(three.data));

  // MIDI clock: packets of F8 alone, F8 inside a SysEx, F8 between two messages in one packet
  const before = io.counts.realtimeDropped;
  dev.notify([[0x80, 0x81, 0xF8], [0x80, 0x81, 0xF8, 0x82, 0xF8]]);
  dev.notify([[0x80, 0x81, 0xF0, 0x7D, 0x4F, 0x46, 0x83, 0xF8, 0x29, 0x03], [0x80, 0x84, 0xF8, 0x00, 0x00, 0x85, 0xF7, 0x85, 0xF8, 0x86, 0xF0, 0x7D, 0x4F, 0x46, 0x29, 0x04, 0x00, 0x86, 0xF7]]);
  const x = await io.next(100), y = await io.next(100), z = await io.next(10);
  check("F8 inside a SysEx dropped, the SysEx whole", x && same(x.data, [0xF0, 0x7D, 0x4F, 0x46, 0x29, 0x03, 0x00, 0x00, 0xF7]), x && hex(x.data));
  check("F8 between two messages of one packet dropped, the second whole", y && same(y.data, [0xF0, 0x7D, 0x4F, 0x46, 0x29, 0x04, 0x00, 0xF7]), y && hex(y.data));
  check("nothing but the SysEx reaches the queue", z === null);
  check("every F8 counted as dropped (6)", io.counts.realtimeDropped - before === 6, String(io.counts.realtimeDropped - before));
  dev.notify([[0x80, 0x81, 0x90, 0x3C, 0x7F]]);
  check("a note from the unit is not queued", (await io.next(10)) === null && io.counts.otherDropped === 1);
}

// ---------- 5. writes in order, one at a time; a failed write ----------
{
  const { bt, io, faults } = await openIo();
  const sent = [];
  for (let i = 0; i < 30; i++) { const m = doorMessage(7 + (i % 20), D.CMD.data); m[5] = i; sent.push(m); io.send(m); }
  await io.send(Uint8Array.from(D.IDENTITY_REQUEST));
  const got = bt.writes.slice(0, 30).map((w) => w.bytes[7]);
  check("30 writes in the order sent", got.length === 30 && got.every((n, i) => n === i), JSON.stringify(got));
  check("never two writes at once", bt.overlaps === 0, String(bt.overlaps));
  check("every write one packet holding its message", bt.writes.slice(0, 30).every((w, i) => w.bytes.length === sent[i].length + 3));
  const n = bt.writes.length;
  bt.failNext = true;
  const bad = io.send(doorMessage(20));
  const good = io.send(doorMessage(21));
  const [rb, rg] = await Promise.all([bad, good]);
  check("a failed write reported through onFault, the next goes on", !rb.ok && rg.ok && bt.writes.length === n + 1 && faults.some((t) => /write of 23 bytes failed/.test(t)) && io.packetSize === 244, JSON.stringify(faults));
  bt.failNext = true;
  const mid = await io.send(doorMessage(100));
  check("a failed write of a packet shorter than the next size down keeps the size (the link busy, not too small)", !mid.ok && io.packetSize === 244 && io.maxMessage === 241, io.packetSize);
  bt.failNext = true;
  const long = await io.send(doorMessage(200));
  check("a failed write of a longer packet steps one size down, never past it", !long.ok && io.packetSize === 182 && io.maxMessage === 179, io.packetSize);
}

// ---------- 6. release, letGo, reconnect ----------
{
  const { clock, bt, io, dev, faults, drops, letGo } = await openIo();
  const firstChar = dev.char;
  await io.release();
  await ticks(10);
  check("release: notifications stopped, the connection closed", firstChar.notifying === false && dev.gatt.connected === false && io.connected === false && firstChar.listenerCount() === 0);
  check("release: the device kept, no fault and no drop for our own disconnect", io.device === dev && faults.length === 0 && drops.length === 0, JSON.stringify(faults));
  io.letGo("restart");
  check("letGo stays on the page and waits for the unit", io.waiting === "restart" && letGo.length === 1 && letGo[0] === "restart");
  const r = await io.reconnect();
  check("reconnect after release: the same device, no second pick", r.tries === 1 && io.connected && bt.requests === 1 && dev.char !== firstChar && dev.char.notifying && io.waiting === null);

  // the unit's side drops (a restart) and is back after five seconds
  const before = dev.connects;
  dev.drop();
  check("a drop from the unit: not connected, said once", !io.connected && drops.length === 1 && io.waiting === "dropped" && faults.some((t) => /connection ended/.test(t)));
  const sentWhileGone = await io.send(doorMessage(9));
  check("a message while the unit is gone is not written, and said", !sentWhileGone.ok && faults.some((t) => /not connected/.test(t)));
  const start = clock.now();
  clock.setTimer(() => dev.back(), 5000);
  const r2 = await io.reconnect({ everyMs: 1500 });
  check("reconnect: tries every 1.5 s until the unit is back", r2.tries === 5 && r2.ms === 6000 && clock.now() - start === 6000 && dev.connects - before === 5, JSON.stringify(r2));
  check("reconnect: the same device, never requestDevice again", bt.requests === 1 && io.device === dev && io.connected && dev.char.notifying);
  const w = bt.writes.length;
  await io.send(Uint8Array.from(D.IDENTITY_REQUEST));
  const back = await io.next(500);
  check("after reconnect: a write goes to the new characteristic and its answer is read", bt.writes.length === w + 1 && bt.writes[w].char === dev.char && back && D.isIdentityReply(back.data));

  dev.drop();
  const t1 = clock.now();
  let why = "";
  try { await io.reconnect({ everyMs: 1500, limitMs: 6000 }); } catch (e) { why = e.message; }
  check("reconnect gives up after its limit", /did not come back/.test(why) && clock.now() - t1 <= 6000 && bt.requests === 1, why);
  let why2 = "";
  const t2 = clock.now();
  try { await io.reconnect({ tries: 3 }); } catch (e) { why2 = e.message; }
  check("reconnect gives up after its tries", /3 tries/.test(why2) && clock.now() - t2 === 3000, why2);
  dev.back();
  const r3 = await io.reconnect();
  check("and connects when the unit is back", r3.tries === 1 && io.connected);
}

// ---------- 7. DoorClient over this io: no door, the identity request answered ----------
{
  const { bt, io } = await openIo();
  const client = new D.DoorClient(io);
  const r = await client.connect();
  check("DoorClient over Bluetooth: a unit with no door is \"no door\"", r && r.kind === "no door", JSON.stringify(r));
  const id = bt.writes.find((w) => w.bytes.length === 9 && same([0xF0, ...w.bytes.subarray(3, 7), 0xF7], D.IDENTITY_REQUEST));
  check("the identity request F0 7E 7F 06 01 F7 sent in one packet", !!id, bt.writes.map((w) => hex(w.bytes)).join(" | "));
  check("hello sent first, every write one packet of the door's or the identity request",
    bt.writes.length >= 2 && bt.writes[0].bytes[6] === D.CMD.hello && bt.writes.every((w) => B.checkSendable([0xF0, ...w.bytes.subarray(3, w.bytes.length - 2), 0xF7]) === null));
  const none = await openIo({ answerIdentity: false });
  const r2 = await new D.DoorClient(none.io).connect();
  check("and a unit that answers nothing is \"no unit\"", r2 && r2.kind === "no unit", JSON.stringify(r2));
}

// ---------- 8. the install page's Bluetooth way (index.html) ----------
// The page read as text: the button beside connect, hidden with no navigator.bluetooth; the pick asked inside the click;
// the restart followed on the page over Bluetooth and over USB alike (never after.html, no navigation, the USB access
// only through a MidiFrame). Then the page's Bluetooth part, lifted out of the page as validate-door.mjs lifts its port
// functions, run against the simulated Bluetooth above with a door that answers hello: a restart followed to the check
// after it, a hello that answers "restarting" waited out, a unit that never comes back, a connection that ends while
// the page is idle. And USB's follow (followRestart) and its look (backCheck) run with a made-up client.
{
  const page = readFileSync(join(here, "index.html"), "utf8");
  const scripts = [...page.matchAll(/<script\b[^>]*>([\s\S]*?)<\/script>/gi)].map((m) => m[1]);
  const live = scripts.find((s) => s.includes('import * as D from "./door.mjs";')) || "";
  const part = (head, end = "\n  }\n") => { const at = live.indexOf(head); if (at < 0) return ""; const rest = live.slice(at); const stop = rest.indexOf(end); return stop < 0 ? rest : rest.slice(0, stop + end.length); };
  const line = (head) => { const at = live.indexOf(head); return at < 0 ? "" : live.slice(at, live.indexOf("\n", at)); };
  const HEAD = "  // ---------- Bluetooth: the second way to the door (ble.mjs) ----------";
  const at = live.indexOf(HEAD);
  const section = at < 0 ? "" : live.slice(at, live.indexOf("\n  // ---------- ", at + HEAD.length));
  const backCheckText = part("  async function backCheck(rec, opts = {}) {");
  const keepLine = line("  function keepRecord(w) {");
  const notesWords = [line("  let notesInWords = [];"), line("  function hasManualId(id) {"), line("  function fileSay(text) {")].join("\n");

  check("the page imports ble.mjs", live.includes('import * as B from "./ble.mjs";'));
  check("the Bluetooth button sits beside connect, hidden at first",
    /<button type="button" class="btn" id="connect">connect<\/button><button type="button" class="btn line hidden" id="connectBle">connect over Bluetooth<\/button>/.test(page));
  check("its line before the click, hidden at first: Bluetooth MIDI on, nothing else connected, the browser's list",
    /<p class="hidden" id="bleBefore">[^<]*Bluetooth MIDI[^<]*nothing else is connected[^<]*phone[^<]*Bluetooth settings[^<]*list[^<]*<\/p>/.test(page));
  const click = part("  function connectBleClick() {");
  check("the click asks the pick before any await: open() in the click itself, no await in it",
    click.includes("const opening = io.open();") && !/\bawait\b/.test(click) && click.indexOf("io.open()") < click.indexOf("guarded("));
  check("the Bluetooth part's code never loads after.html", section.length > 0 && !/after\.html|location\.|letGoOfMidi|navigate/.test(section.replace(/\/\/[^\n]*/g, "")));
  check("back after a restart over Bluetooth: the same unit again (bleBack), no USB access asked",
    backCheckText.includes("if (viaBle) r = await bleBack(viaBle, rec);") && backCheckText.indexOf("if (viaBle) r = await bleBack(viaBle, rec);") < backCheckText.indexOf("await midiAccess()"));
  check("the return over Bluetooth calls reconnect, never a second pick",
    part("  async function bleReachAgain(io, c, options = {}) {").includes("await io.reconnect(") && !/requestDevice|\.open\(\)/.test(part("  async function bleReachAgain(io, c, options = {}) {")));
  // the packs section's USB way: its MIDI part and its look after a restart
  const code = (s) => s.replace(/\/\/[^\n]*/g, "");
  const MIDI_HEAD = "  // ---------- the client and its MIDI ----------";
  const midiAt = live.indexOf(MIDI_HEAD);
  const midiPart = midiAt < 0 ? "" : live.slice(midiAt, live.indexOf("\n  // ---------- ", midiAt + MIDI_HEAD.length));
  check("the packs section never navigates: no location. in its MIDI part or its look after a restart, no navigation anywhere in it",
    midiPart.length > 0 && backCheckText.length > 0 && !/location\./.test(code(midiPart)) && !/location\./.test(code(backCheckText)) &&
    !/location\.(replace|assign|reload)\b|location\.href\s*=|\blocation\s*=[^=]|after\.html/.test(code(live)));
  check("the packs section never calls navigator.requestMIDIAccess itself: its access only through one MidiFrame, dropped with it",
    !/navigator\.requestMIDIAccess/.test(code(live)) && live.includes("const midiFrame = new D.MidiFrame(document);") &&
    part("  async function midiAccess() {").includes("await midiFrame.access({ sysex: true })") && /\n  function dropAccess\(\) \{[^\n]*midiFrame\.drop\(\); \}\n/.test(live) &&
    (live.match(/new D\.MidiFrame\(document\)/g) || []).length === 2 && part("  function watchForUnit() {").includes("w.frame = new D.MidiFrame(document);"));
  const usbLetGo = part("  function letGo(why) {");
  const follow = part("  function followRestart(why) {");
  check("over USB a restart is followed on the page: letGoOfMidi ends in followRestart, which then runs backCheck",
    usbLetGo.includes("D.letGoOfMidi({ keepRecord, releasePorts, dropAccess, follow: (w) => followRestart(w) }, why);") && live.includes("letGo: (why) => letGo(why),") &&
    follow.includes("whenIdle().then(") && follow.includes("backCheck(D.recordPending(rec) ? rec : null, { following: true });") && follow.includes("USB_DOWN_MS - (performance.now() - at)") &&
    follow.includes("if (running) { whenIdle().then(look); return; }") &&
    follow.indexOf('if (why === "power")') < follow.indexOf("whenIdle()") && follow.includes("BLE_WORDS.power"));
  check("over USB the look after a restart asks for MIDI only inside its tries, and drops it after each miss",
    backCheckText.indexOf("await guarded(") < backCheckText.indexOf("await midiAccess()") && backCheckText.includes("if (!access) {") &&
    backCheckText.includes("missed: () => { releasePorts(); dropAccess(); },") && backCheckText.includes('$("backSay").textContent = e.message + " Then press look again.";'));
  check("over USB the look's \"quit the browser\" words wait 40 s: a unit with many packs is still starting before that",
    backCheckText.includes("await D.reachDoorAgain(client, usb, { slowMs: USB_BACK_SLOW_MS })") && /\n  const USB_BACK_SLOW_MS = 40000;/.test(live));
  check("over USB the restarting words only for a restart followed; look again and a page opened with a change say the page is looking",
    backCheckText.includes("opts.following ? (rec ? USB_WORDS.restarting : USB_WORDS.restartingNoRecord) : (rec ? USB_WORDS.looking : USB_WORDS.lookingNoRecord)") &&
    live.includes('looking: "The page is looking for your OP-1. It connects by itself once it\'s back, then checks every file it sent.",') &&
    live.includes('lookingNoRecord: "The page is looking for your OP-1. It connects by itself once it\'s back.",') &&
    line('  $("lookAgain2").addEventListener("click"').includes("backCheck(rec);") && part("  const begin = (f) => {", "\n  };\n").includes("    backCheck(rec);\n"));
  const watchPart = part("  function watchForUnit() {") + line("  function endWatch() {") + part("  function op1Connected(a) {");
  check("the watch for a unit gone while idle opens no port and listens to none, and connects through guarded",
    watchPart.includes("WATCH_EVERY_MS") && !/\.open\(|onmidimessage|takePorts|midiAccess\(/.test(code(watchPart)) &&
    watchPart.includes("await guarded(async () => { ran = true; got = await connectNow({ quiet: true, noDoorBefore: w.noDoor > 0 }); });") && watchPart.includes("if (!running && files !== null) {") &&
    watchPart.includes('if (got === "missed" && ++w.misses >= WATCH_MISSES)') && /const WATCH_EVERY_MS = 2000, WATCH_LIMIT_MS = 600000, WATCH_MISSES = 3;/.test(live));
  const connectPart = part("  async function connectNow(opts = {}) {");
  check("the watch's quiet connect: a unit whose ports are back but that doesn't answer yet is a miss, nothing said, the access dropped",
    connectPart.includes('if (r.kind === "no unit" && quiet) { releasePorts(); dropAccess(); return "missed"; }') &&
    connectPart.indexOf('if (r.kind === "no unit" && quiet)') < connectPart.indexOf('if (r.kind === "no unit") {') &&
    connectPart.includes('try { await midiAccess(); } catch (e) { dropAccess(); return "missed"; }') && connectPart.includes('if (!takePorts()) { dropAccess(); return "missed"; }'));
  check("a press of connect over USB asks in a fresh frame: the ports and the access dropped before it asks",
    connectPart.indexOf("      releasePorts();\n      dropAccess();\n      await midiAccess();") > connectPart.indexOf("} else {"));
  check("connect, connect over Bluetooth, a change, find my OP-1 and the page's end each end the watch",
    live.includes('$("connect").addEventListener("click", () => { endWatch(); guarded(connectNow); });') && click.includes("endWatch();") &&
    part('  $("send").addEventListener("click", () => guarded(async () => {', "\n  }));\n").includes("endWatch();") &&
    part("  window.openFieldLetGoOfMidi = () => {", "\n  };\n").includes("endWatch();") && line('  window.addEventListener("pagehide"').includes("endWatch();"));
  check("no word of the page asks the owner to close a tab", !/close (this|the|that) tab/i.test(page));
  check("disconnect ends the Bluetooth way too", /\$\("disconnect"\)\.addEventListener\("click", \(\) => \{ stopFlag = true; endBle\(\); releasePorts\(\);/.test(live) && part("  function endBle() {").includes("io.release();"));
  check("connect over Bluetooth: no door and no unit have their own words", part("  async function connectNow(opts = {}) {").includes("BLE_WORDS.noDoor : BLE_WORDS.noUnit"));

  // the page's Bluetooth part, run: every name it reaches outside itself is given here
  const storage = { m: new Map(), getItem(k) { return this.m.has(k) ? this.m.get(k) : null; }, setItem(k, v) { this.m.set(k, String(v)); }, removeItem(k) { this.m.delete(k); } };
  const FW = "1.7.3";
  const helloPayload = () => {
    const p = new Array(44).fill(0);
    const w32 = (o, v) => { p[o] = v & 255; p[o + 1] = (v >> 8) & 255; p[o + 2] = (v >> 16) & 255; p[o + 3] = (v >>> 24) & 255; };
    p[0] = 1; p[2] = 43; w32(24, 252); w32(32, 252); w32(36, 210); p[40] = 8;
    return p;
  };
  const until = async (cond, ms = 4000) => { const end = Date.now() + ms; while (!cond() && Date.now() < end) await new Promise((r) => setTimeout(r, 2)); return cond(); };

  function pageWith({ bluetooth = true, restartingHellos = 0, downMs = 10000, comesBack = true, runGuarded = true } = {}) {
    const clock = fastClock();
    const unit = { restartingHellos, hellos: 0 };
    const tries = [];
    let bt = null;
    const answer = (cmd, number, status, payload) => {
      const a = [...D.HEADER, cmd + 0x40, number, status, ...D.pack(payload), 0xF7];
      queueMicrotask(() => bt.dev.notify([B.framePacket(a, clock.now())]));
    };
    // a door: hello answered, "restarting" (status 10) while unit.restartingHellos lasts, then the unit goes down 1.5 s
    // later and comes back downMs after that
    const hears = (p) => {
      const m = [0xF0, ...p.subarray(3, p.length - 2), 0xF7];
      if (m[1] !== 0x7D || m[4] !== D.CMD.hello) return false;
      unit.hellos++;
      if (unit.restartingHellos > 0) {
        unit.restartingHellos--;
        answer(D.CMD.hello, m[5], D.STATUS.restarting, []);
        clock.setTimer(() => bt.dev.drop(), 1500);
        if (comesBack) clock.setTimer(() => bt.dev.back(), 1500 + downMs);
      } else answer(D.CMD.hello, m[5], D.STATUS.done, helloPayload());
      return true;
    };
    bt = fakeBluetooth(clock, { hears });
    const connect = bt.dev.gatt.connect;
    bt.dev.gatt.connect = function () { tries.push(clock.now()); return connect.call(this); };
    storage.m.clear();
    const els = new Map();
    const $ = (id) => {
      if (!els.has(id)) {
        const e = { id, textContent: "", disabled: false, hidden: false, on: {} };
        e.classList = { toggle(c, on) { if (c === "hidden") e.hidden = !!on; } };
        e.addEventListener = (t, f) => { e.on[t] = f; };
        els.set(id, e);
      }
      return els.get(id);
    };
    const usbClient = { usb: true, hello: null };
    const env = {
      B, D, P, $, clock, FW, unitManualPath, listing: null, navigator: bluetooth ? { bluetooth: bt } : {}, window: {}, known: new Map(), setTimeout, clearTimeout,
      running: false, ble: null, bleFollow: false, client: usbClient, usbClient, stopFlag: false, leaving: false, resolved: null,
      moments: [], errors: [], said: [], checks: [], verdicts: [], connects: 0, guardedCalls: 0, usbAsked: 0, navigations: [],
      store: () => storage,
      say: (t) => env.said.push(t),
      setMoment: (m) => { if (m === "connect" && env.ble) glue.endBle(); env.moments.push(m); },
      guarded: async (fn) => {
        env.guardedCalls++;
        if (!runGuarded || env.running) return;
        env.running = true;
        try { await fn(); } catch (e) { env.errors.push(e); } finally { env.running = false; }
      },
      refreshButtons() {}, render() {}, card() {}, showStart() {}, readUnit: async () => {},
      forgetUnit: () => { if (env.client) env.client.hello = null; },
      midiAccess: async () => { env.usbAsked++; }, takePorts: () => { env.usbAsked++; return false; }, endWatch: () => { env.watchEnds++; }, watchEnds: 0,
      connectNow: async () => { env.connects++; },
      showVerdict: (rec, c, r) => env.verdicts.push({ rec, c, r }),
      momentFor: () => "ours",
      location: { replace: (u) => env.navigations.push(u) },
    };
    // eslint-disable-next-line no-new-func
    const glue = new Function("env", "with (env) {\n" + keepLine + "\n" + notesWords + "\n" + section + "\n" + backCheckText +
      "\n return { connectBleClick, bleConnect, endBle, bleDropped, bleLetGo, bleBack, bleReachAgain, bleNotBack, whenIdle, backCheck, BLE_WORDS, bleHere }; }")(env);
    return { env, glue, bt, clock, unit, tries, $ };
  }
  // the owner's press, the pick and the connection; then the client's own check after a restart stood in for (door.mjs's
  // tests read it through), each call kept
  async function connected(options) {
    const p = pageWith(options);
    p.glue.connectBleClick();
    await until(() => p.env.connects === 1 || p.env.errors.length > 0);
    const io = p.env.ble;
    if (p.env.client && !p.env.client.usb) {
      p.env.client.checkAfterRestart = async (rec) => { p.env.checks.push(JSON.parse(JSON.stringify(rec))); return { restarting: false, applying: false, status: {}, list: { entries: [] }, hashes: [], verdict: { allGood: true, files: [], removed: [], placed: [] } }; };
    }
    return Object.assign(p, { io });
  }
  const record = (phase = "asking") => ({ version: 1, firmware: FW, sent: [{ name: "x.pack", size: 3, sha256: "00" }], removed: [], phase });

  try {
    // the button: hidden with no navigator.bluetooth, shown with one; the click does nothing without it
    const none = pageWith({ bluetooth: false });
    none.glue.connectBleClick();
    check("no navigator.bluetooth: the button and its line hidden, the click does nothing",
      none.glue.bleHere === false && none.$("connectBle").hidden === true && none.$("bleBefore").hidden === true && none.env.guardedCalls === 0 && none.bt.requests === 0);
    const some = pageWith({ runGuarded: false });
    check("navigator.bluetooth with requestDevice: the button and its line shown, the press wired", some.glue.bleHere === true && some.$("connectBle").hidden === false && some.$("bleBefore").hidden === false && some.$("connectBle").on.click === some.glue.connectBleClick);
    some.glue.connectBleClick();
    check("the click reaches requestDevice at once, before anything is awaited", some.bt.requests === 1 && some.env.guardedCalls === 1);
    check("and it ends a watch for a unit gone from USB", some.env.watchEnds === 1);
    check("the owner's words for no door are his", some.glue.BLE_WORDS.noDoor === "Your OP-1 answers over Bluetooth, but its base.pack is older than the one that installs over Bluetooth. Update it once over USB, then come back.");

    // whenIdle waits for the talk under way
    const idle = pageWith({ runGuarded: false });
    idle.env.running = true;
    let idleDone = false;
    idle.glue.whenIdle().then(() => { idleDone = true; });
    await new Promise((r) => setTimeout(r, 30));
    const before = idleDone;
    idle.env.running = false;
    check("the follow waits for the talk under way to end", before === false && (await until(() => idleDone, 1000)));

    // connected: the client over the Bluetooth io, no USB access asked, connect's flow run
    const a = await connected({ restartingHellos: 1, downMs: 10000 });
    check("connect over Bluetooth: a DoorClient over the Bluetooth io, connect's flow run, nothing of USB asked",
      a.io && a.io.connected && a.env.client.io === a.io && a.env.client.bluetooth() && a.env.connects === 1 && a.env.usbAsked === 0 && a.bt.requests === 1, JSON.stringify(a.env.errors.map(String)));

    // a restart: the change's record saved, then hello answered "restarting" (the client lets go: release, letGo)
    D.saveRecord(storage, FW, record("asking"));
    const goneAt = a.clock.now();
    const r0 = await a.env.client.connect();
    check("hello answered \"restarting\": the client released the io and the page shows the restart", r0.kind === "restarting" && !a.io.connected && a.env.moments.includes("back") && a.env.bleFollow === true);
    check("the record kept as over USB: phase restarting", D.loadRecord(storage, FW).phase === "restarting");
    await until(() => a.env.verdicts.length > 0 || a.env.errors.length > 0 || a.env.moments.at(-1) === "connect");
    const again = a.tries.filter((t) => t > goneAt);
    check("the page waits 4 s before it connects again", again.length > 0 && again[0] - goneAt >= 4000, String(again[0] - goneAt));
    check("then connects to the same unit again, a try every 1.5 s until it is back, never a second pick",
      a.bt.requests === 1 && a.io.counts.reconnects === 1 && a.io.connected && a.env.ble === a.io && again.length >= 2 &&
      again.every((t, i) => i === 0 || t - again[i - 1] === 1500) && again.at(-1) - goneAt >= 11500 && a.unit.hellos === 2, JSON.stringify(again.map((t) => t - goneAt)));
    check("then the same check after the restart, with the stored record", a.env.checks.length === 1 && a.env.checks[0].phase === "restarting" && a.env.checks[0].sent[0].name === "x.pack");
    check("its verdict shown, the record checked, the page back on its packs, never after.html",
      a.env.verdicts.length === 1 && D.loadRecord(storage, FW).phase === "checked" && a.env.moments.at(-1) === "ours" && a.env.navigations.length === 0 && a.env.bleFollow === false && a.env.errors.length === 0 && a.env.usbAsked === 0,
      JSON.stringify({ m: a.env.moments, e: a.env.errors.map(String) }));

    // the first hello after connecting again answers "restarting" too: wait, connect again, then the check
    const b = await connected({ restartingHellos: 2, downMs: 6000 });
    D.saveRecord(storage, FW, record("asking"));
    await b.env.client.connect();
    await until(() => b.env.verdicts.length > 0 || b.env.errors.length > 0 || b.env.moments.at(-1) === "connect");
    check("a hello that answers \"restarting\" after connecting again: the page waits and connects again",
      b.unit.hellos === 3 && b.io.counts.reconnects === 2 && b.env.checks.length === 1 && b.env.verdicts.length === 1 && b.bt.requests === 1 && b.env.navigations.length === 0,
      JSON.stringify({ hellos: b.unit.hellos, rc: b.io.counts.reconnects, e: b.env.errors.map(String) }));

    // the unit never comes back: the owner told what to do, connect shown again, the record kept
    const c = await connected({ restartingHellos: 1, comesBack: false });
    D.saveRecord(storage, FW, record("asking"));
    const lostAt = c.clock.now();
    await c.env.client.connect();
    await until(() => c.env.moments.at(-1) === "connect" || c.env.errors.length > 0, 6000);
    check("no unit back within the limit: switch Bluetooth MIDI off and on, connect over Bluetooth again",
      c.$("connectSay").textContent === c.glue.BLE_WORDS.notBack && /Switch Bluetooth MIDI off and on/.test(c.glue.BLE_WORDS.notBack) && /connect over Bluetooth again/.test(c.glue.BLE_WORDS.notBack),
      c.$("connectSay").textContent);
    check("and it gave up after 4 s and the 60 s of tries, the way ended, the record still waiting in storage",
      c.clock.now() - lostAt >= 64000 && c.clock.now() - lostAt < 70000 && c.env.ble === null && c.env.client.usb === true && D.recordPending(D.loadRecord(storage, FW)) && c.bt.requests === 1 && c.env.navigations.length === 0,
      String(c.clock.now() - lostAt));

    // a connection that ends while the page is idle: said, connect shown, nothing tried again
    const d = await connected({});
    const triesBefore = d.tries.length;
    d.bt.dev.drop();
    await until(() => d.env.moments.at(-1) === "connect", 1000);
    await new Promise((r) => setTimeout(r, 20));
    check("a drop while idle: the page says so and shows connect again, and does not connect by itself",
      d.$("connectSay").textContent === d.glue.BLE_WORDS.gone && d.env.ble === null && d.env.client.usb === true && d.tries.length === triesBefore && d.bt.requests === 1);

    // disconnect: the connection closed, the device let go of, the USB client back
    const e = await connected({});
    e.glue.endBle();
    await ticks(10);
    check("ending the Bluetooth way closes the connection and gives the USB client back", !e.io.connected && e.bt.dev.gatt.connected === false && e.env.ble === null && e.env.client.usb === true);
  } catch (e) { check("the page's Bluetooth part runs against the simulated Bluetooth", false, e && e.stack ? e.stack : String(e)); }

  // Over USB: the page's followRestart, lifted with its words and times, on a clock that jumps to each timer; backCheck
  // stood in for. Then backCheck itself over USB (Bluetooth off) with a made-up client and made-up MIDI asks.
  try {
    const followText = [line("  const USB_DOWN_MS = 4000;"), part("  const USB_WORDS = Object.freeze({", "\n  });\n"), line("  let followTimer = null, followTurn = 0;"),
      part("  function followRestart(why) {"), line("  function endFollow() {"), line("  function whenIdle() {")].join("\n");
    function followWith({ running = false } = {}) {
      const fc = fastClock();
      const els = new Map();
      const env = {
        D, FW, running, leaving: true, moments: [], cards: [], backChecks: [], BLE_WORDS: { power: "the power words" },
        store: () => storage, setTimeout: (fn, ms) => fc.setTimer(fn, ms), clearTimeout: (h) => fc.clearTimer(h), performance: { now: () => fc.now() },
        $: (id) => { if (!els.has(id)) els.set(id, { textContent: "" }); return els.get(id); },
        setMoment: (m, force) => env.moments.push(m + (force ? "!" : "")), card: (q) => env.cards.push(q), refreshButtons() {},
        backCheck: (rec, opts) => env.backChecks.push({ rec, opts, at: fc.now() }),
      };
      // eslint-disable-next-line no-new-func
      const glue = new Function("env", "with (env) {\n" + followText + "\n return { followRestart, endFollow, USB_WORDS }; }")(env);
      return { env, glue, fc };
    }
    storage.m.clear();
    D.saveRecord(storage, FW, record("restarting"));
    const f1 = followWith();
    f1.glue.followRestart("restart");
    check("over USB the restart shown on the page: the back moment, the restarting card, the owner's words",
      f1.env.moments.at(-1) === "back!" && f1.env.cards.at(-1) === "restarting" && f1.env.$("backSay").textContent === "" &&
      f1.env.$("backWords").textContent === "Your OP-1 is restarting. The page connects again by itself once it's back, then checks every file it sent.");
    await until(() => f1.env.backChecks.length > 0, 2000);
    check("then backCheck with the pending record, 4 s after the page let go, told it follows a restart",
      f1.env.backChecks.length === 1 && f1.env.backChecks[0].at === 4000 && f1.env.backChecks[0].rec.phase === "restarting" && f1.env.backChecks[0].opts && f1.env.backChecks[0].opts.following === true,
      JSON.stringify(f1.env.backChecks.map((x) => x.at)));
    const f2 = followWith({ running: true });
    f2.fc.setTimer(() => { f2.env.running = false; }, 6000);   // the change's own talk ends 6 s after the page let go
    f2.glue.followRestart("restart");
    await until(() => f2.env.backChecks.length > 0, 3000);
    check("the look waits for the change's own talk to end", f2.env.backChecks.length === 1 && f2.env.backChecks[0].at >= 6000 && f2.env.backChecks[0].at <= 6100, JSON.stringify(f2.env.backChecks.map((x) => x.at)));
    const f3 = followWith();
    f3.glue.followRestart("power");
    await new Promise((r) => setTimeout(r, 30));
    check("asked to be switched off and on: no look by itself, the words to switch it and look again", f3.env.backChecks.length === 0 && f3.env.$("backWords").textContent === "the power words" && f3.env.moments.at(-1) === "back!");
    const f4 = followWith();
    f4.glue.followRestart("restart");
    f4.glue.endFollow();
    await new Promise((r) => setTimeout(r, 30));
    check("a follow ended before it looks (look again, disconnect, find my OP-1): no look, the page holds on again", f4.env.backChecks.length === 0 && f4.env.leaving === false);
    storage.m.clear();
    const f5 = followWith();
    f5.glue.followRestart("restart");
    check("a restart with no change of this page's: the words say so", f5.env.$("backWords").textContent === f5.glue.USB_WORDS.restartingNoRecord && !/checks every file/.test(f5.glue.USB_WORDS.restartingNoRecord));
    D.saveRecord(storage, FW, record("restarting"));
    const f6 = followWith();
    f6.fc.setTimer(() => { f6.env.running = true; }, 3990);    // a talk starts just before the look's timer
    f6.fc.setTimer(() => { f6.env.running = false; }, 9000);   // and ends 9 s after the page let go
    f6.glue.followRestart("restart");
    await until(() => f6.env.backChecks.length > 0, 3000);
    await new Promise((r) => setTimeout(r, 20));
    check("a talk running when the look's timer comes: the look waits for it to end, never skipped, once",
      f6.env.backChecks.length === 1 && f6.env.backChecks[0].at >= 9000 && f6.env.backChecks[0].at <= 9100 && f6.env.backChecks[0].opts.following === true, JSON.stringify(f6.env.backChecks.map((x) => x.at)));

    // backCheck over USB: no access asked before the look; each try asks when the page holds none; a miss drops it
    const refusedLine = line("  function refusedMidi(e) {").trim();
    // eslint-disable-next-line no-new-func
    const refusedMidi = new Function("return (" + refusedLine + ");")();
    function usbBack({ refuse = false } = {}) {
      const u = pageWith({ bluetooth: false });
      let t = 0;
      const tally = { asks: 0, drops: 0, releases: 0, connects: 0 };
      Object.assign(u.env, {
        access: null, refusedMidi, USB_WORDS: { restarting: "R", restartingNoRecord: "RN", looking: "L", lookingNoRecord: "LN" }, USB_BACK_SLOW_MS: 40000,
        midiAccess: async () => {
          tally.asks++;
          if (refuse) { const no = new Error("refused"); no.name = "NotAllowedError"; throw new Error("The browser didn't give the page MIDI (NotAllowedError). Allow it.", { cause: no }); }
          if (tally.asks === 1) { const gone = new Error("dropped"); gone.name = "AbortError"; throw gone; }
          u.env.access = { n: tally.asks };
          return u.env.access;
        },
        takePorts: () => tally.asks >= 3,              // the OP-1's ports show from the third ask on
        releasePorts: () => { tally.releases++; }, dropAccess: () => { tally.drops++; u.env.access = null; },
        client: {
          io: { now: () => t, stopped: () => u.env.stopFlag, sleep: async (ms) => { t += ms; } },
          resume() {}, connect: async () => { tally.connects++; return { kind: "door", hello: { startFound: 0 } }; }, canPlace: () => false,
          checkAfterRestart: async (rec, { onHash }) => {
            u.env.checks.push(rec);
            for (const f of [...rec.sent.map((x) => x.name), ...(rec.placed || []).map((x) => x.path)]) { onHash(f); u.env.readBack.push(u.$("backSay").textContent); }
            return { restarting: false, applying: false, verdict: { allGood: true, files: [], removed: [], placed: [] } };
          },
        },
        readBack: [],
      });
      return Object.assign(u, { tally });
    }
    const g = usbBack();                               // a page made clears the storage: the record saved after
    D.saveRecord(storage, FW, record("restarting"));
    await g.glue.backCheck(D.loadRecord(storage, FW));
    check("backCheck over USB: a dropped ask and a try with no ports are misses, each dropping the access; then the check",
      g.tally.asks === 3 && g.tally.drops === 2 && g.tally.connects === 1 && g.env.checks.length === 1 && g.env.verdicts.length === 1 &&
      D.loadRecord(storage, FW).phase === "checked" && g.env.moments.at(-1) === "ours" && g.env.navigations.length === 0 && g.env.errors.length === 0 && g.$("backWords").textContent === "L",
      JSON.stringify({ tally: g.tally, m: g.env.moments, e: g.env.errors.map(String) }));
    const g2 = usbBack();
    D.saveRecord(storage, FW, record("restarting"));
    await g2.glue.backCheck(D.loadRecord(storage, FW), { following: true });
    const g3 = usbBack();
    g3.tally.asks = 2;                                 // ports there at once; no record: nothing to check, connect as usual
    await g3.glue.backCheck(null);
    check("the words: restarting when the look follows a restart, looking otherwise, without the check's clause when there is no record",
      g2.$("backWords").textContent === "R" && g2.env.checks.length === 1 && g3.$("backWords").textContent === "LN" && g3.env.connects === 1, g2.$("backWords").textContent + " " + g3.$("backWords").textContent);
    const g4 = usbBack();
    D.saveRecord(storage, FW, Object.assign(record("restarting"), { placed: [{ path: "manuals/x.ofn", size: 3, sha256: "00", id: "ex" }, { path: "samples/x.wav", size: 3, sha256: "00", id: "ex" }] }));
    await g4.glue.backCheck(D.loadRecord(storage, FW));
    check("the check after a restart says each file it reads back: a pack's manual as its manual, by the pack's id, never as a file, the others by their names",
      g4.env.readBack.join("|") === "Reading x.pack on your OP-1…|Reading the manual of ex on your OP-1…|Reading samples/x.wav on your OP-1…", g4.env.readBack.join("|"));
    const h = usbBack({ refuse: true });
    D.saveRecord(storage, FW, record("restarting"));
    await h.glue.backCheck(D.loadRecord(storage, FW));
    check("a browser that refuses MIDI ends the look: its words, then press look again",
      h.tally.asks === 1 && h.tally.connects === 0 && h.env.checks.length === 0 && /^The browser didn't give the page MIDI \(NotAllowedError\)\..* Then press look again\.$/.test(h.$("backSay").textContent) &&
      D.recordPending(D.loadRecord(storage, FW)), h.$("backSay").textContent);
  } catch (e) { check("USB's follow and look run", false, e && e.stack ? e.stack : String(e)); }

  // Over USB, the unit gone: the page's watch (watchForUnit) and connect's quiet try, lifted with the port functions,
  // midiAccess, guarded and the frames of door.mjs's MidiFrame, on a clock that jumps to each timer. A made-up document
  // gives each frame a navigator whose access shows the OP-1's ports while unit.ports is on, each access with ports of
  // its own as the browser gives them; a made-up client answers connect as each case says. The page's own files (its
  // listing of packs) are there from the start, or come when a case brings them, through the page's own takeFiles; its
  // background check of the manuals talks to the unit through the page's own quietRun.
  try {
    const NOTHING = "The port is there but nothing answers. Switch your OP-1 off and on, then hit connect again.";
    const GONE = "Your OP-1 went away. The page connects again by itself when it's back.";
    const takes = part("  function takeFiles(f) {");      // how the page's own files are taken is stood in for (takeFilesNow), what waits on them is not
    const watchText = [
      line("  let goneInTalk = false;"), line("  const midiFrame = new D.MidiFrame(document);"),
      part("  function closeQuietly(port) {"), part("  function releasePorts() {"), part("  function takePorts() {"),
      line("  function dropAccess() {"), line("  function forgetUnit() {"), part("  function onStateChange(e) {"), part("  function unitWentAway() {"),
      part("  async function midiAccess() {"),
      line("  const WATCH_EVERY_MS = 2000, WATCH_LIMIT_MS = 600000, WATCH_MISSES = 3;"), line("  const NOTHING_ANSWERS = "), line("  let watch = null;"),
      part("  function watchForUnit() {"), line("  function endWatch() {"), part("  function op1Connected(a) {"),
      part("  async function connectNow(opts = {}) {"), part("  async function guarded(fn) {"),
      line("  let filesCame = null;"), line("  const filesHere = new Promise("), takes.includes("takeFilesNow(f)") ? takes : "",
      line("  const quiet = P.quietTalks();"), line("  let quietGaveWay = false;"), part("  async function quietRun(id, forUnit, paths, ask) {"),
    ];
    check("the watch, connect and what they reach are found in the page", watchText.every((s) => s.length > 0) && line("  const NOTHING_ANSWERS = ").includes(JSON.stringify(NOTHING)),
      watchText.map((s, i) => (s.length ? "" : i)).join(" "));
    // files: false, not come yet (bring() hands them over); listing: false, they come without one. filesWait: how long a
    // connect waits for them, in place of the page's 25 s.
    function usbPage({ ports = false, answers = [], files = true, listing = true, filesWait = 4000 } = {}) {
      const fc = fastClock();
      const unit = { ports, asks: [], frames: [] };
      const port = (id) => ({ id, name: "OP-1 field", state: "connected", connection: "closed", onmidimessage: null, close() { this.connection = "closed"; return Promise.resolve(); } });
      const accessNow = () => {
        const a = { inputs: new Map(), outputs: new Map(), onstatechange: null };
        if (unit.ports) { a.inputs.set("in", port("in")); a.outputs.set("out", port("out")); }
        return a;
      };
      const doc = {
        body: {
          dataset: { moment: "connect" }, children: [],
          appendChild(f) {
            this.children.push(f);
            f.parentNode = this;
            f.contentWindow = { navigator: { requestMIDIAccess: () => { unit.asks.push(fc.now()); return Promise.resolve(accessNow()); } } };
            return f;
          },
        },
        createElement(tag) {
          const f = { tag, hidden: false, tabIndex: 0, parentNode: null, contentWindow: null, setAttribute() {},
            remove() { const p = this.parentNode; if (p) { p.children.splice(p.children.indexOf(this), 1); this.parentNode = null; this.contentWindow = null; } } };
          unit.frames.push(f);
          return f;
        },
      };
      class Frame extends D.MidiFrame { constructor(d) { super(d, fc); } }   // the page's frames, their time limit on this clock
      const els = new Map();
      const $ = (id) => {
        if (!els.has(id)) {
          const e = { id, textContent: "", disabled: false, hidden: false };
          e.classList = { add(c) { if (c === "hidden") e.hidden = true; }, remove(c) { if (c === "hidden") e.hidden = false; }, toggle(c, on) { if (c === "hidden") e.hidden = !!on; } };
          els.set(id, e);
        }
        return els.get(id);
      };
      const client = {
        hello: null, protocol: 3, connects: 0, answers: [...answers],
        resume() {},
        async connect() {
          this.connects++;
          await ticks(2);
          const kind = this.answers.length ? this.answers.shift() : "no unit";
          return kind === "door" ? { kind, hello: { osId: 0x1AEB34D1, protocol: 3, baseVersion: 43, release: 1, startFound: 0 }, status: D.STATUS.done } : { kind };
        },
      };
      const env = {
        D: { ...D, MidiFrame: Frame }, document: doc, window: {}, FW, client, ble: null, BLE_WORDS: { gone: "the gone words" }, LISTING_MISSING,
        P: { ...P, filesFirst: (o) => { env.waits.push(o.wait); return P.filesFirst({ ...o, wait: filesWait }); }, quietTalks: () => P.quietTalks({ sleep: (ms) => new Promise((r) => fc.setTimer(r, ms)) }) },
        waits: [], files: null, listing: null, takeFilesNow: (f) => { env.files = f; env.listing = f.listing; }, showBetaFromHash() {}, showBundleFromHash() {},
        quiet: null, quietRun: null, takeFiles: null,      // the page's own, lifted, stand in front of these
        access: null, input: null, output: null, running: false, leaving: false, stopFlag: false, pickedWaiting: false, unit: null, rowsNow: null, choices: null, resolved: null,
        queue: { abort() {}, clear() {}, push() {} },
        setTimeout: (fn, ms) => fc.setTimer(fn, ms), clearTimeout: (h) => fc.clearTimer(h), performance: { now: () => fc.now() },
        $, said: [], moments: [], reads: 0,
        say: (t) => env.said.push(t),
        setMoment: (m) => { doc.body.dataset.moment = m; env.moments.push(m); },
        render() {}, refreshButtons() {}, showStart() {}, momentFor: () => "ours", wordsOf: (e) => (e && e.message) || String(e),
        readUnit: async () => { env.reads++; env.readWith.push(env.listing); env.unit = {}; env.rowsNow = {}; }, readWith: [],
      };
      // eslint-disable-next-line no-new-func
      const glue = new Function("env", "with (env) {\n" + watchText.join("\n") +
        "\n return { watchForUnit, endWatch, connectNow, guarded, midiAccess, takePorts, quiet, quietRun, takeFiles, watching: () => watch !== null }; }")(env);
      const bring = () => (glue.takeFiles || env.takeFilesNow)({ listing: listing ? { offered: new Map() } : null });
      if (files) bring();
      return { env, glue, fc, unit, doc, client, $, bring };
    }
    const settle = () => new Promise((r) => setTimeout(r, 20));
    const removed = (p) => p.unit.frames.every((f) => f.parentNode === null) && p.doc.body.children.length === 0;

    // no OP-1 ports: a fresh frame each look, dropped at once, and a look every 2 s; nothing connects
    const a = usbPage();
    a.glue.watchForUnit();
    await until(() => a.unit.asks.length >= 3, 3000);
    a.glue.endWatch();
    await settle();
    check("watching with no OP-1 ports: each look asks in a fresh frame and drops it, then looks again 2 s later; nothing connects",
      a.unit.asks.slice(0, 3).join(",") === "2000,4000,6000" && a.unit.frames.length === a.unit.asks.length && new Set(a.unit.frames).size === a.unit.frames.length &&
      removed(a) && a.client.connects === 0 && a.env.access === null && a.fc.timers.size === 0, JSON.stringify(a.unit.asks));

    // ports back with a unit that answers: one quiet connect, the unit read, the watch ended
    const b = usbPage({ ports: true, answers: ["door"] });
    b.glue.watchForUnit();
    await until(() => !b.glue.watching(), 3000);
    await settle();
    check("ports back and a unit that answers: connected once, quietly, the unit read; the watch's frame dropped, the talk's frame dropped at its end, the watch ended, no timer left",
      !b.glue.watching() && b.client.connects === 1 && b.env.reads === 1 && b.env.said.some((t) => /^the door answered/.test(t)) && b.unit.frames.length === 2 &&
      b.unit.frames[0].parentNode === null && b.unit.frames[1].parentNode === null && b.env.access === null && b.env.input === null && b.env.output === null && b.fc.timers.size === 0 &&
      b.env.moments.length === 0, JSON.stringify({ c: b.client.connects, r: b.env.reads, f: b.unit.frames.length, m: b.env.moments }));

    // ports back with a first "no door": a miss, quietly; then the unit answers
    const c = usbPage({ ports: true, answers: ["no door", "door"] });
    c.$("connectSay").textContent = GONE;
    c.glue.watchForUnit();
    await until(() => !c.glue.watching(), 3000);
    await settle();
    check("ports back and a first \"no door\": let go of quietly (no word, no moment, the access and its frame dropped) and looked at again, then connected",
      c.client.connects === 2 && c.env.reads === 1 && !c.env.moments.includes("found") && c.$("connectSay").textContent === GONE && !c.env.said.some((t) => /no door of open-field/.test(t)) &&
      c.unit.frames.length === 4 && c.unit.frames[1].parentNode === null && c.unit.frames[3].parentNode === null && c.env.access === null && c.fc.timers.size === 0,
      JSON.stringify({ c: c.client.connects, m: c.env.moments, s: c.env.said, f: c.unit.frames.length }));
    const c2 = usbPage({ ports: true, answers: ["no door", "no door"] });
    c2.glue.watchForUnit();
    await until(() => !c2.glue.watching(), 3000);
    await settle();
    check("a second \"no door\" in a row: said as connect says it (the moment found), and the watch ends",
      c2.client.connects === 2 && c2.env.moments.join(",") === "found" && c2.env.said.includes("an OP-1 answered, and no door of open-field") && c2.fc.timers.size === 0,
      JSON.stringify({ c: c2.client.connects, m: c2.env.moments }));
    const c3 = usbPage({ ports: true, answers: ["no door", "no unit", "no door", "no unit", "no unit"] });
    c3.glue.watchForUnit();
    await until(() => !c3.glue.watching(), 4000);
    await settle();
    check("a \"no door\" is no miss, and one between misses starts its count again: the third miss, at the fifth try, ends the watch with nothing answers, never found",
      c3.client.connects === 5 && !c3.env.moments.includes("found") && c3.env.moments.join(",") === "connect" && c3.$("connectSay").textContent === NOTHING && removed(c3),
      JSON.stringify({ c: c3.client.connects, m: c3.env.moments }));

    // three quiet misses: nothing said before the third, then connect's words for nothing answering
    const d = usbPage({ ports: true, answers: ["no unit", "no unit", "no unit", "door"] });
    d.$("connectSay").textContent = GONE;
    let saidBefore = null;
    const connectD = d.client.connect;
    d.client.connect = async function () { if (this.connects === 2) saidBefore = d.$("connectSay").textContent + "|" + d.env.moments.join(","); return connectD.call(this); };
    d.glue.watchForUnit();
    await until(() => !d.glue.watching(), 3000);
    await settle();
    check("three quiet misses: nothing said nor shown before the third, then the nothing answers words and the moment connect; the access and every frame dropped, the watch ended",
      d.client.connects === 3 && saidBefore === GONE + "|" && d.$("connectSay").textContent === NOTHING && d.env.moments.join(",") === "connect" && d.env.access === null &&
      removed(d) && d.fc.timers.size === 0 && d.env.reads === 0, JSON.stringify({ c: d.client.connects, before: saidBefore, m: d.env.moments }));

    // a talk under way: the watch neither asks nor connects until it ends
    const e = usbPage({ ports: true, answers: ["door"] });
    e.env.running = true;
    e.glue.watchForUnit();
    await until(() => e.fc.now() >= 10000, 3000);
    const during = { asks: e.unit.asks.length, frames: e.unit.frames.length, connects: e.client.connects, at: e.fc.now() };
    e.env.running = false;
    await until(() => !e.glue.watching(), 3000);
    await settle();
    check("the watch never looks while a talk runs (10 s of it: no frame, no ask, no connect); once the talk ends it looks and connects",
      during.asks === 0 && during.frames === 0 && during.connects === 0 && during.at >= 10000 && e.client.connects === 1 && e.env.reads === 1, JSON.stringify(during));

    // the unit gone during a talk: nothing more while it runs; at the talk's end what idle does
    const g = usbPage({ ports: true });
    g.doc.body.dataset.moment = "ours";
    let inTalk = null;
    await g.glue.guarded(async () => {
      await g.glue.midiAccess();
      g.glue.takePorts();
      const inp = g.env.input;
      inp.state = "disconnected";
      g.env.access.onstatechange({ port: inp });
      inTalk = { access: g.env.access !== null, input: g.env.input, moments: g.env.moments.length, watching: g.glue.watching() };
    });
    check("the unit gone during a talk: its ports closed at once, the rest waits for the talk's end",
      inTalk && inTalk.access && inTalk.input === null && inTalk.moments === 0 && !inTalk.watching, JSON.stringify(inTalk));
    check("at the talk's end: the access and its frame dropped, connect shown with the page's words, the unit forgotten, the watch started",
      g.env.access === null && removed(g) && g.env.moments.join(",") === "connect" && g.$("connectSay").textContent === GONE && g.glue.watching() && g.client.hello === null && g.env.unit === null);
    g.glue.endWatch();
    const g2 = usbPage({ ports: true });
    g2.doc.body.dataset.moment = "back";
    await g2.glue.guarded(async () => {
      await g2.glue.midiAccess();
      g2.glue.takePorts();
      g2.env.output.state = "disconnected";
      g2.env.access.onstatechange({ port: g2.env.output });
    });
    check("gone during a talk while the check after a restart is open: the access and its frame dropped, the moment kept, no watch",
      g2.env.access === null && removed(g2) && g2.env.moments.length === 0 && !g2.glue.watching());
    const g3 = usbPage({ ports: true });
    g3.doc.body.dataset.moment = "ours";
    await g3.glue.guarded(async () => {
      await g3.glue.midiAccess();
      g3.glue.takePorts();
      g3.env.leaving = true;                           // the answer that says the unit restarts came: the page follows it
      g3.env.input.state = "disconnected";
      g3.env.access.onstatechange({ port: g3.env.input });
    });
    check("gone during a talk the page let go in (a restart followed): left to the follow, nothing done at the talk's end",
      g3.env.moments.length === 0 && !g3.glue.watching() && g3.$("connectSay").textContent === "");

    // a press of connect: a fresh frame each time
    const k = usbPage({ ports: true, answers: ["door", "door"] });
    await k.glue.guarded(() => k.glue.connectNow());
    const firstFrame = k.unit.frames[0];
    await k.glue.guarded(() => k.glue.connectNow());
    check("a press of connect asks in a fresh frame each time, and the talk drops its frame and access at its end: nothing held between talks",
      k.client.connects === 2 && k.unit.frames.length === 2 && firstFrame.parentNode === null && k.unit.frames[1].parentNode === null && k.env.access === null && k.doc.body.children.length === 0 && k.unit.asks.length === 2 && k.env.reads === 2);

    // the page's own files not come yet: the watch keeps off the unit until they have
    const w1 = usbPage({ ports: true, answers: ["door"], files: false });
    w1.glue.watchForUnit();
    await until(() => w1.fc.now() >= 10000, 3000);
    const early = { asks: w1.unit.asks.length, frames: w1.unit.frames.length, connects: w1.client.connects, watching: w1.glue.watching() };
    w1.bring();
    await until(() => !w1.glue.watching(), 3000);
    await settle();
    check("the watch before the page's own files have come (10 s of it): no frame, no ask, no connect, still watching; once they have it looks and connects, once",
      early.asks === 0 && early.frames === 0 && early.connects === 0 && early.watching && w1.client.connects === 1 && w1.env.reads === 1 && w1.fc.timers.size === 0, JSON.stringify(early));

    // connect pressed before the files have come: waited for with no link, then the unit read as a later connect reads it
    const p1 = usbPage({ ports: true, answers: ["door"], files: false });
    const pressed = p1.glue.guarded(p1.glue.connectNow);
    await settle();
    const waiting = { say: p1.$("connectSay").textContent, asks: p1.unit.asks.length, frames: p1.unit.frames.length, connects: p1.client.connects, moments: p1.env.moments.length, running: p1.env.running };
    const broughtAt = Date.now();
    p1.bring();
    await pressed;
    const after = Date.now() - broughtAt;              // real time: the wait's own limit is 4 s here
    check("connect pressed before the page's own files have come: the words say so, and no frame, no ask, no hello while it waits",
      waiting.say === "Getting the list of packs…" && waiting.asks === 0 && waiting.frames === 0 && waiting.connects === 0 && waiting.moments === 0 && waiting.running, JSON.stringify(waiting));
    check("then it goes on by itself, at once: one ask, one hello, the unit read once with the listing there, everything given back",
      after < 2000 && p1.unit.asks.length === 1 && p1.client.connects === 1 && p1.env.reads === 1 && !!p1.env.readWith[0] && p1.env.access === null && removed(p1) && !p1.env.running,
      JSON.stringify({ after, a: p1.unit.asks.length, c: p1.client.connects, r: p1.env.reads }));
    const p2 = usbPage({ ports: true, answers: ["door"], files: false, filesWait: 20 });
    await p2.glue.guarded(p2.glue.connectNow);
    check("the files never come: connect ends with a plain line and connect shown, no link ever opened, its wait the page's own limit",
      p2.$("connectSay").textContent === "The list of packs didn't come: reload the page." && p2.env.moments.join(",") === "connect" && p2.unit.asks.length === 0 && p2.unit.frames.length === 0 &&
      p2.client.connects === 0 && !p2.env.running && p2.env.waits.length === 1 && p2.env.waits[0] === undefined, JSON.stringify({ s: p2.$("connectSay").textContent, m: p2.env.moments }));
    const p3 = usbPage({ ports: true, answers: ["door"], listing: false });
    await p3.glue.guarded(p3.glue.connectNow);
    check("the files come without a listing: the unit answers and its packs are not read, connect shown with the reason",
      p3.client.connects === 1 && p3.env.reads === 0 && p3.env.moments.join(",") === "connect" && p3.$("connectSay").textContent === LISTING_MISSING && p3.env.access === null && removed(p3),
      JSON.stringify({ r: p3.env.reads, m: p3.env.moments }));
    const p4 = usbPage({ ports: true, answers: ["door", "door"], listing: false });
    p4.glue.watchForUnit();
    await until(() => !p4.glue.watching(), 3000);
    await settle();
    check("and the watch ends the same way, once, rather than connecting again and again",
      !p4.glue.watching() && p4.client.connects === 1 && p4.env.reads === 0 && p4.$("connectSay").textContent === LISTING_MISSING && p4.fc.timers.size === 0, JSON.stringify({ c: p4.client.connects }));
    // over Bluetooth the pick came inside the click, so its connection is up while the files are waited for
    const p5 = usbPage({ answers: ["door"], files: false });
    p5.env.ble = { connected: true };
    const pressed5 = p5.glue.guarded(() => p5.glue.connectNow());
    await settle();
    const before5 = p5.client.connects;
    p5.bring();
    await pressed5;
    const p6 = usbPage({ answers: ["door"], files: false });
    p6.env.ble = { connected: true };
    const pressed6 = p6.glue.guarded(() => p6.glue.connectNow());
    await settle();
    p6.env.ble.connected = false;
    p6.bring();
    await pressed6;
    check("over Bluetooth it waits for the files too, before the hello, and asks nothing of USB; a connection that ended meanwhile is said, no hello sent",
      before5 === 0 && p5.client.connects === 1 && p5.env.reads === 1 && !!p5.env.readWith[0] && p5.unit.asks.length === 0 &&
      p6.client.connects === 0 && p6.env.reads === 0 && p6.unit.asks.length === 0 && p6.env.moments.join(",") === "connect" && p6.$("connectSay").textContent === "the gone words",
      JSON.stringify({ before5, c5: p5.client.connects, c6: p6.client.connects, s6: p6.$("connectSay").textContent }));

    // The background check of the manuals, once the unit is shown: its talk (quietRun) over the page's own ports. ask: the
    // door's answer for one path, which ends as the client's does once stopFlag is set or the page has closed its ports.
    function quietPage(paths = ["a", "b", "c"]) {
      const q = usbPage({ ports: true, answers: ["door"] });
      if (!q.glue.quietRun || !q.glue.quiet) throw new Error("the page has no quietRun or no quiet");
      q.doc.body.dataset.moment = "ours";
      q.env.unit = { shown: true };
      q.env.rowsNow = {};
      q.log = [];
      q.hold = null;                                   // the path that is not answered until q.hold is null again
      q.ask = async (path) => {
        q.log.push("ask " + path);
        do {
          await new Promise((r) => q.fc.setTimer(r, 10));
          if (q.env.stopFlag) { q.log.push("stopped"); throw new D.DoorError("stopped", "Stopped."); }
          if (!q.env.input || !q.env.output) { q.log.push("cut"); throw new D.DoorError("silent", "no answer"); }
        } while (q.hold === path);
        return { path };
      };
      q.start = () => {
        q.done = null;
        q.id = q.glue.quiet.begin();
        q.glue.quietRun(q.id, q.env.unit, paths, q.ask).then((v) => { q.done = { answers: v.map((x) => x.path) }; }, (e) => { q.done = { error: e.message }; });
      };
      return q;
    }
    const q1 = quietPage();
    q1.start();
    await until(() => q1.done, 2000);
    check("the background check: one link for its answers, its ports, its access and its frame given back at its end, nothing said, no moment changed, no button held",
      q1.done && (q1.done.answers || []).join("") === "abc" && q1.unit.asks.length === 1 && q1.env.input === null && q1.env.output === null && q1.env.access === null && removed(q1) &&
      q1.env.said.length === 0 && q1.$("connectSay").textContent === "" && q1.env.moments.length === 0 && !q1.env.running, JSON.stringify(q1.done));

    // the owner starts something while it talks
    const q2 = quietPage();
    q2.hold = "b";
    q2.start();
    await until(() => q2.log.includes("ask b"), 2000);
    let atOwner = null;
    await q2.glue.guarded(async () => {
      atOwner = { open: q2.glue.quiet.open !== null, stopFlag: q2.env.stopFlag, input: q2.env.input, access: q2.env.access, frames: q2.doc.body.children.length, asks: q2.unit.asks.length };
      q2.log.push("owner");
      q2.hold = null;
      await new Promise((r) => q2.fc.setTimer(r, 2000));
      q2.log.push("owner done");
    });
    await until(() => q2.done, 2000);
    check("a talk the owner starts goes first: the check's talk stopped and its ports, access and frame given back before the owner's begins, the stop taken back",
      atOwner && !atOwner.open && atOwner.stopFlag === false && atOwner.input === null && atOwner.access === null && atOwner.frames === 0 && atOwner.asks === 1, JSON.stringify(atOwner));
    check("and the check goes on after it from where it stopped, on a link of its own, asking nothing while the owner's talk runs",
      q2.log.join(",") === "ask a,ask b,stopped,owner,owner done,ask b,ask c" && q2.done && (q2.done.answers || []).join("") === "abc" && q2.unit.asks.length === 2 && q2.env.access === null && removed(q2), q2.log.join(","));

    // its unit forgotten while the owner's talk ran (disconnect, or a new reading of the unit): no link for it any more
    const q3 = quietPage();
    q3.env.running = true;
    q3.start();
    await until(() => q3.fc.now() >= 1000, 2000);
    const waited = { asks: q3.unit.asks.length, done: q3.done };
    q3.env.unit = null;
    q3.env.running = false;
    await until(() => q3.done, 2000);
    check("a check that waited behind a talk, its unit forgotten meanwhile: it ends, with no link ever opened",
      waited.asks === 0 && waited.done === null && q3.done && !!q3.done.error && q3.unit.asks.length === 0 && q3.log.length === 0, JSON.stringify(q3.done));

    // the unit gone while only the check talks: what the page does when it is idle
    const q4 = quietPage();
    q4.hold = "b";
    q4.start();
    await until(() => q4.log.includes("ask b"), 2000);
    q4.unit.ports = false;
    q4.env.input.state = "disconnected";
    q4.env.access.onstatechange({ port: q4.env.input });
    const gone4 = { moments: q4.env.moments.join(","), say: q4.$("connectSay").textContent, watching: q4.glue.watching(), unit: q4.env.unit, access: q4.env.access };
    await until(() => q4.done, 2000);
    check("the unit gone while only the background check talks: said at once, connect shown, the watch started, and the check ends",
      gone4.moments === "connect" && gone4.say === GONE && gone4.watching && gone4.unit === null && gone4.access === null && q4.done && !!q4.done.error && q4.log.join(",") === "ask a,ask b,cut" && q4.glue.watching(),
      JSON.stringify({ gone4, log: q4.log, done: q4.done }));
    q4.glue.endWatch();
  } catch (e) { check("USB's watch and quiet connect run", false, e && e.stack ? e.stack : String(e)); }
}

const ms = Date.now() - t0;
check("every check within 10 seconds", ms < 10000, ms + " ms");
console.log((failed ? "FAILED" : "ok") + "  " + passed + " passed, " + failed + " failed, " + ms + " ms");
process.exit(failed ? 1 : 0);
