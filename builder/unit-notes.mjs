// open-field: a listed pack's notes file for the unit, from its listing entry to the file's bytes.
//
// The unit shows each pack's facts and manual on its own screen from a notes file the install page sends,
// `manuals/<name>.ofn` in the door's files for a pack's folder (user/pf/manuals/ on the unit), <name> the pack's name
// as its file's header gives it (packs-live.mjs rule 23 finds it). This module gathers what goes in: the facts from the
// entry, the manual made for the unit (catalog.mjs: unitManualPath, its `unit` file, else its manual), the manual's
// pictures and the pack's own picture as the cover, each brought to 16-bit pixels by unit-pictures.mjs (in plain code,
// so that every browser gives the same pixels); unit-manual.mjs lays it out and writes the bytes.
//
// Nothing here throws for what a pack's maker controls: a picture that cannot be had or read is left out and the layout
// shows its words, a manual that cannot be had gives a file of facts and the cover. The same inputs give the same bytes,
// in every browser and in node.

import { unitManualPath, downloadUnitManual, downloadManualPicture, pictureOf, downloadPicture } from "./catalog.mjs";
import { notesFile, NOTES_PICTURES_MOST } from "./unit-manual.mjs";
import { pngPixels } from "./unit-pictures.mjs";

export const SCREEN_PICTURE = { width: 240, height: 112, kind: "screen" };   // a manual's picture on the unit
export const COVER_PICTURE = { width: 160, height: 96, kind: "cover" };      // the pack's picture on its manual's first screen
export const NOTES_FOLDER = "manuals";

// A name the notes file may be named after: the pack's, 1 to 15 printable ASCII characters a file may carry.
function nameOk(name) {
  return typeof name === "string" && /^[\x20-\x7e]{1,15}$/.test(name) && !/[\\/:*?"<>|]/.test(name) && !/^[ .]|[ .]$/.test(name);
}

const message = (e) => String((e && e.message) || e);

async function pixelsOf(load, box) {
  try { return { picture: await pngPixels(await load(), { ...box }), error: null }; }
  catch (e) { return { picture: null, error: message(e) }; }
}

// A listed entry's notes file: {path, bytes, manual, pictures, cover}. `name` the pack's name on the unit, as its pack
// file's header gives it (its entry's id when not given); `get` the page's fetch (catalog.mjs's when not given);
// `letters` builder/unit-letters.json. What went in, for the page to tell the owner:
//   manual    null when the entry names none, else {path, forTheUnit (its own `unit` file), chapters, error (null, or
//             why it could not be had, or why it was left out: the file then holds the facts alone)};
//   pictures  one for each picture the manual names, in order: {path, shown, error};
//   cover     null when the entry names no picture, else {shown, error}.
// Past the unit's 1,048,576 bytes, NOTES_OPS_MOST ops or NOTES_CODES_MOST letters, the manual's pictures are left out
// first, then the manual (never the facts). `opsMost`, `codesMost`: lower caps of ops and letters, for a test alone.
// Throws only for a name out of form or no letters.
export async function notesForEntry(entry, { name = entry && entry.id, get, letters, opsMost, codesMost } = {}) {
  if (!nameOk(name)) throw new Error("a notes file needs the pack's name: 1 to 15 plain characters, not " + JSON.stringify(name));
  if (!letters) throw new Error("a notes file needs the letters' table");
  const fetchArg = get ? [get] : [];
  const facts = {
    name,
    version: Number.isInteger(entry.version) ? entry.version : 0,
    author: typeof entry.author === "string" ? entry.author : "",
    kind: Array.isArray(entry.categories) && typeof entry.categories[0] === "string" ? entry.categories[0] : "",
    description: typeof entry.description === "string" ? entry.description : "",
  };

  // the cover first: with it, the manual has one picture less of room
  let cover = null, coverPicture = null;
  if (pictureOf(entry)) {
    const got = await pixelsOf(() => downloadPicture(entry, ...fetchArg), COVER_PICTURE);
    coverPicture = got.picture;
    cover = { shown: !!got.picture, error: got.error };
  }

  let manual = null, manualFile = null, pictures = [];
  const given = {};
  const unitPath = unitManualPath(entry);
  if (unitPath) {
    const forTheUnit = unitPath !== (entry.manual && entry.manual.path);
    try {
      manualFile = await downloadUnitManual(entry, ...fetchArg);
      manual = { path: unitPath, forTheUnit, chapters: 0, error: null };
    } catch (e) {
      manual = { path: unitPath, forTheUnit, chapters: 0, error: message(e) };
    }
  }
  if (manualFile) {
    const room = NOTES_PICTURES_MOST - (coverPicture ? 1 : 0);
    const paths = manualFile.tree.pictures;
    const got = await Promise.all(paths.map((path, n) => n < room
      ? pixelsOf(() => downloadManualPicture(entry, path, ...fetchArg), SCREEN_PICTURE)
      : Promise.resolve({ picture: null, error: "no room left on the unit for more pictures" })));
    paths.forEach((path, n) => {
      if (got[n].picture) given[path] = got[n].picture;
      pictures.push({ path, shown: !!got[n].picture, error: got[n].error });
    });
  }

  // the file; past the unit's most, the manual's pictures go, then the manual (never the facts)
  const make = (withManual, withPictures) => notesFile({ ...facts, manual: withManual ? manualFile.bytes : null, manualPath: withManual ? manualFile.path : "",
    pictures: withPictures ? given : null, cover: coverPicture }, letters, { ...(opsMost ? { opsMost } : {}), ...(codesMost ? { codesMost } : {}) });
  let bytes = null;
  const tries = manualFile ? [[true, true], [true, false], [false, false]] : [[false, false]];
  let last = null;
  for (const [withManual, withPictures] of tries) {
    try { bytes = make(withManual, withPictures); } catch (e) { last = e; continue; }
    if (!last) break;                                     // all went in
    if (manual && !withManual) manual.error = message(last);
    if (!withPictures) for (const p of pictures) if (p.shown) Object.assign(p, { shown: false, error: message(last) });
    break;
  }
  if (!bytes) throw last;
  if (manual && !manual.error) manual.chapters = bytes[18];
  return { path: NOTES_FOLDER + "/" + name + ".ofn", bytes, manual, pictures, cover };
}
