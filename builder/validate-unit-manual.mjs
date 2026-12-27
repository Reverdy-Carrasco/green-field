// Makes a pack's notes file from a manual, with no unit and no page, to look at with tools/unit_notes.py:
//
//   node builder/validate-unit-manual.mjs <manual.md> <out.ofn> [--name N] [--version N] [--author A] [--kind K]
//        [--description D]
//
// The manual is read as the install page reads it (manual.mjs: readManual) and laid out for the unit's screen
// (unit-manual.mjs) with the letters beside this file, no picture given: each picture is its frame and its words.
// Prints the layout's height, its chapters and the count of its ops by kind. Exit 0 when the file is written.
import { readFileSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";
import { readManual } from "./manual.mjs";
import { layoutManual, notesFile } from "./unit-manual.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const args = process.argv.slice(2), named = {}, plain = [];
for (let k = 0; k < args.length; k++) {
  if (args[k].startsWith("--") && k + 1 < args.length) named[args[k].slice(2)] = args[++k];
  else plain.push(args[k]);
}
if (plain.length !== 2) {
  console.log("usage: node builder/validate-unit-manual.mjs <manual.md> <out.ofn> [--name N] [--version N] [--author A] [--kind K] [--description D]");
  process.exit(2);
}
const letters = JSON.parse(readFileSync(join(here, "unit-letters.json"), "utf8"));
const manual = readFileSync(plain[0]);
const facts = { name: named.name ?? "", version: Number(named.version ?? 0), author: named.author ?? "", kind: named.kind ?? "",
  description: named.description ?? "" };
const bytes = notesFile({ ...facts, manual }, letters);
writeFileSync(plain[1], bytes);

const layout = layoutManual(readManual(new TextDecoder().decode(manual), ""), letters, null, { about: facts.description });
const count = {};
for (const op of layout.ops) count[op.kind] = (count[op.kind] ?? 0) + 1;
console.log(`${plain[1]}: ${bytes.length} bytes, height ${layout.height} px (${(layout.height / 224).toFixed(1)} screens)`);
layout.chapters.forEach((c, n) => console.log(`chapter ${n + 1} at ${c.top}: ${c.title}`));
console.log("ops: " + Object.entries(count).map(([k, v]) => `${v} ${k}`).join(", "));
