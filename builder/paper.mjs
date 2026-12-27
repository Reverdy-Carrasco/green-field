// open-field: the manuals of the packs on the unit as one document for paper (the page's "print the manuals").
//
// Which packs it holds and in what order, what each one's part is (its manual, or a short entry for a pack that has none
// or whose manual could not be read), which cards are too long to keep whole, and the downloads a few at a time, one that
// fails or never answers not stopping the rest. The page draws it (index.html), a manual as in its panel, from the tree
// manual.mjs reads.
//
// Pure: no browser object and no Node API; it downloads nothing itself (inTurns is given what to run).

import { STATE, otherWords } from "./packs-live.mjs";
import { inOrder, manualPath, isStage } from "./catalog.mjs";

// The packs of the document: { groups: [{ label, packs }], others }. A group is a category of the listing, in the
// listing's order, a pack in the first category it names, a to z whatever the capitals, one still being worked on among
// the others; empty categories are left out. A pack: { n (1 onwards through the whole document), key (its row's), entry,
// manual (whether its entry names one), beta, version (words, "" when not known) }. others: the packs on the unit that
// are not in the listing, a to z, { name, words (its version, and what the page knows of it) }. base.pack is in neither, nor
// a file that is not in the listing and that the loader leaves out.
// listing: catalog.mjs's readListing. rows: packs-live.mjs's readRows.
export function paperPacks(listing, rows) {
  const on = new Map(rows.listed.filter((r) => r.unit).map((r) => [r.entry, r]));
  let n = 0;
  const groups = [...listing.labels].map(([key, label]) => ({
    label,
    packs: inOrder([...on.keys()].filter((e) => e.categories[0] === key), "az").map((entry) => {
      const r = on.get(entry);
      return { n: ++n, key: r.key, entry, manual: manualPath(entry) !== null, beta: isStage(entry) || r.line === "beta", version: versionWords(r) };
    }),
  })).filter((g) => g.packs.length);
  const low = (o) => o.name.toLowerCase();
  const others = rows.others.filter((r) => r.state === STATE.notListed)
    .map((r) => ({ name: r.name.replace(/\.pack$/i, ""), words: [r.unitVersion === null ? "" : "v" + r.unitVersion, r.formerOf || r.knownId ? otherWords(r) : ""].filter(Boolean).join(" · ") }))
    .sort((a, b) => (low(a) < low(b) ? -1 : low(a) > low(b) ? 1 : 0));
  return { groups, others };
}

// The version the unit has, and the newest one when that is another: its manual is the newest version's.
function versionWords(r) {
  if (r.unitVersion === null) return "";
  return "v" + r.unitVersion + (r.state === STATE.update ? ", v" + r.offerVersion + " is out" : "");
}

// What the document holds for a pack: { tree } to draw its manual, or for a short entry { short, note, failed }: `short`
// the words before its link that say why ("" for a pack with no manual, or one with nothing in it), `note` the first page's,
// `failed` true when it has a manual that could not be read. tree: readManual's, or the Error of a manual that could not be
// had. textOnly: the manual without its pictures.
export function paperPart(pack, tree, textOnly) {
  const none = { short: "", note: "no manual", failed: false };
  if (!pack.manual) return none;
  if (!tree || tree instanceof Error) return { short: "Its manual couldn't be read when this was made. It's kept here: ", note: "manual not read", failed: true };
  const shown = textOnly ? withoutPictures(tree) : tree;
  return shown.lead.length || shown.cards.length ? { tree: shown } : none;
}

// A manual's tree with its pictures left out. A card or a lead that holds nothing else keeps their words, so that neither
// is empty.
export function withoutPictures(tree) {
  const left = (blocks) => {
    const rest = blocks.filter((b) => b.kind !== "pic");
    return rest.length ? rest : blocks.filter((b) => b.alt).map((b) => ({ kind: "p", runs: [{ t: "i", text: b.alt }] }));
  };
  return { title: tree.title, lead: left(tree.lead), cards: tree.cards.map((c) => ({ title: c.title, blocks: left(c.blocks) })), pictures: [] };
}

// The panel's words once the document is ready: how many manuals it holds, how many short entries, and the packs whose
// manual could not be read just now (their ids: the first few, then how many more), and how many pictures are missing.
const FAILED_NAMED = 6;
export function paperWords(manuals, short, failed, missing = 0) {
  const more = failed.length - FAILED_NAMED;
  const names = failed.slice(0, FAILED_NAMED).join(", ") + (more > 0 ? " and " + more + " more" : "");
  const ready = (manuals === 1 ? "1 manual" : manuals + " manuals") + (short ? ", and a short entry for " + (short === 1 ? "1 other pack" : short + " other packs") : "");
  if (!manuals && failed.length) return "None of the manuals could be read just now, so every pack gets a short entry.";
  return "Ready: " + ready + "." + (failed.length ? " These manuals couldn't be read just now: " + names + "." : "")
    + (missing ? " " + (missing === 1 ? "1 picture" : missing + " pictures") + " couldn't be loaded just now." : "");
}

// Whether a card is longer than a column of a page holds, about, from what is in it: how many characters, paragraphs (its
// title, its rows of keys and its notes among them), items of lists and rows of tables, and its pictures' [width, height].
// In CSS pixels as the print style draws them, a column of 1005 on A4 and 937 on US Letter: held to the real heights of the
// 242 cards of 32 packs' manuals on 2026-12-22, where it marks all 13 that A4 can't hold and none shorter than 900.
export function isLong({ characters, paragraphs, items, rows, pictures }) {
  const shown = pictures.reduce((sum, [w, h]) => sum + (w ? Math.min(300 * h / w, 306) + 10 : 0), 0);
  return 47 + 0.34 * characters + 14 * paragraphs + 10 * items + 26 * rows + shown > 900;
}

// `coming`, or an error once `ms` have passed without it.
export function atMost(coming, ms) {
  let timer;
  const late = new Promise((_, no) => { timer = setTimeout(() => no(new Error("it did not come in " + ms / 1000 + " seconds")), ms); });
  return Promise.race([coming, late]).finally(() => clearTimeout(timer));
}

// run(item) for each item, `atOnce` at a time: resolves once all have ended, whatever failed, and never rejects.
// onStep(ended) after each; once alive() says false nothing more is begun.
export async function inTurns(items, run, { atOnce = 6, onStep = () => {}, alive = () => true } = {}) {
  let next = 0, ended = 0;
  const worker = async () => {
    while (next < items.length && alive()) {
      const item = items[next++];
      try { await run(item); } catch { /* the caller's run keeps what it needs of a failure */ }
      onStep(++ended);
    }
  };
  await Promise.all(Array.from({ length: Math.min(atOnce, items.length) }, worker));
}

const MONTHS = ["jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"];
// The day the document is made: { words: "22 dec 2026", file: "open-field manuals 2026-12-22" }, the second the name the
// browser offers for the PDF.
export function paperDay(date) {
  const y = date.getFullYear(), m = date.getMonth(), d = date.getDate(), two = (x) => String(x).padStart(2, "0");
  return { words: d + " " + MONTHS[m] + " " + y, file: "open-field manuals " + y + "-" + two(m + 1) + "-" + two(d) };
}
