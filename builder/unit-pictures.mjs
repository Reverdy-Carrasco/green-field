// open-field: a PNG's bytes as the unit's 16-bit pixels, in plain code.
//
// The install page sends each pack's notes file to the unit and tells by a hash whether the unit already holds it, so
// the same PNG bytes must give the same pixels in every browser and in node. A browser's own decoder and canvas don't:
// their scaling differs between browsers, and some blur a canvas's pixels on purpose. So the picture is read here: its
// chunks, its image data inflated by the platform's DecompressionStream("deflate") (browsers and node have it), its five
// row filters undone, and scaled down by an area average in whole numbers. What this decoder cannot read throws an error
// that says why in plain words: the caller leaves the picture out and the layout shows its words.
//
// It reads colour types 0 (grey: 1, 2, 4 or 8 bits), 2 (RGB, 8 bits), 3 (a palette: 1, 2, 4 or 8 bits), 4 (grey and
// alpha, 8 bits) and 6 (RGBA, 8 bits), not interlaced; a tRNS chunk is taken. Not 16 bits, not interlaced.
//
// No browser object but DecompressionStream; no Node API.

export const PNG_SIDE_MOST = 4096;                 // px: a side past this is refused
export const PNG_PIXELS_MOST = 4194304;            // a picture of more pixels is refused
export const PNG_BYTES_MOST = 16777216;            // a file of more bytes is refused

const SIGNATURE = [0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a];
const CLEAR = 24;              // a cover's pixel of alpha at most this: clear, the unit's black
const COLOURED = 64;           // a cover's pixel whose channels differ by more than this is clearly coloured

let crcTable = null;
function crc32(bytes, from, to) {
  if (!crcTable) {
    crcTable = new Uint32Array(256);
    for (let n = 0; n < 256; n++) {
      let c = n;
      for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
      crcTable[n] = c >>> 0;
    }
  }
  let crc = 0xffffffff;
  for (let i = from; i < to; i++) crc = crcTable[(crc ^ bytes[i]) & 0xff] ^ (crc >>> 8);
  return ~crc >>> 0;
}

const refuse = (why) => { throw new Error("the picture " + why); };

// The chunks this decoder uses: { w, h, depth, type, palette, trns, data (the IDAT chunks joined) }.
function readChunks(bytes) {
  if (!(bytes instanceof Uint8Array)) refuse("is not bytes");
  if (bytes.length > PNG_BYTES_MOST) refuse("is over " + PNG_BYTES_MOST + " bytes");
  if (bytes.length < 8 || SIGNATURE.some((b, n) => bytes[n] !== b)) refuse("is not a PNG");
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  let at = 8, head = null, palette = null, trns = null, ended = false;
  const parts = [];
  while (at < bytes.length && !ended) {
    if (at + 12 > bytes.length) refuse("ends inside a chunk");
    const length = view.getUint32(at), name = String.fromCharCode(bytes[at + 4], bytes[at + 5], bytes[at + 6], bytes[at + 7]);
    if (length > bytes.length - at - 12) refuse("has a chunk that runs past its end");
    const from = at + 8, to = from + length;
    const used = ["IHDR", "PLTE", "tRNS", "IDAT", "IEND"].includes(name);
    if (used && crc32(bytes, at + 4, to) !== view.getUint32(to)) refuse("has a damaged " + name + " chunk");
    if (!head && name !== "IHDR") refuse("does not begin with its header");
    if (name === "IHDR") {
      if (head || length !== 13) refuse("has a header out of form");
      head = { w: view.getUint32(from), h: view.getUint32(from + 4), depth: bytes[from + 8], type: bytes[from + 9], compression: bytes[from + 10], filter: bytes[from + 11], interlace: bytes[from + 12] };
    } else if (name === "PLTE") {
      if (length % 3 || length < 3 || length > 768) refuse("has a palette out of form");
      palette = bytes.subarray(from, to);
    } else if (name === "tRNS") trns = bytes.subarray(from, to);
    else if (name === "IDAT") parts.push(bytes.subarray(from, to));
    else if (name === "IEND") ended = true;
    else if (name.charCodeAt(0) < 0x61) refuse("needs its chunk " + name + ", which this page doesn't read");
    at = to + 4;
  }
  if (!head) refuse("has no header");
  if (!ended) refuse("has no end");
  if (!parts.length) refuse("has no image data");
  const { w, h, depth, type } = head;
  if (head.interlace === 1) refuse("is interlaced: save it without interlacing");
  if (head.compression !== 0 || head.filter !== 0 || head.interlace !== 0) refuse("has a header out of form");
  if (depth === 16) refuse("has 16 bits a channel: save it with 8");
  const depths = { 0: [1, 2, 4, 8], 2: [8], 3: [1, 2, 4, 8], 4: [8], 6: [8] }[type];
  if (!depths || !depths.includes(depth)) refuse("has a colour type or depth out of form");
  if (w < 1 || h < 1) refuse("has no pixels");
  if (w > PNG_SIDE_MOST || h > PNG_SIDE_MOST || w * h > PNG_PIXELS_MOST) refuse("is " + w + " x " + h + ": at most " + PNG_SIDE_MOST + " px a side and " + PNG_PIXELS_MOST + " pixels");
  if (type === 3 && !palette) refuse("has no palette");
  const data = new Uint8Array(parts.reduce((n, p) => n + p.length, 0));
  let k = 0;
  for (const p of parts) { data.set(p, k); k += p.length; }
  return { w, h, depth, type, palette, trns, data };
}

// The image data inflated: exactly `size` bytes, or an error.
async function inflate(data, size) {
  const stream = new DecompressionStream("deflate");
  const writer = stream.writable.getWriter();
  writer.write(data).then(() => writer.close()).catch(() => {});
  const reader = stream.readable.getReader();
  const out = new Uint8Array(size);
  let at = 0;
  try {
    for (;;) {
      let got;
      try { got = await reader.read(); } catch (e) { refuse("has image data that does not inflate"); }
      if (got.done) break;
      if (at + got.value.length > size) refuse("has more image data than its size says");
      out.set(got.value, at);
      at += got.value.length;
    }
  } catch (e) {
    reader.cancel().catch(() => {});
    throw e;
  }
  if (at !== size) refuse("has less image data than its size says");
  return out;
}

// The rows unfiltered in place (the five filters of the PNG standard), each row's filter byte left where it was.
function unfilter(raw, h, rowBytes, bpp) {
  const stride = rowBytes + 1;
  for (let y = 0; y < h; y++) {
    const at = y * stride + 1, up = at - stride, filter = raw[at - 1];
    if (filter > 4) refuse("has a row filter out of form");
    for (let i = 0; i < rowBytes; i++) {
      const a = i >= bpp ? raw[at + i - bpp] : 0, b = y ? raw[up + i] : 0, c = y && i >= bpp ? raw[up + i - bpp] : 0;
      let add = 0;
      if (filter === 1) add = a;
      else if (filter === 2) add = b;
      else if (filter === 3) add = (a + b) >> 1;
      else if (filter === 4) {
        const p = a + b - c, pa = Math.abs(p - a), pb = Math.abs(p - b), pc = Math.abs(p - c);
        add = pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
      }
      raw[at + i] = (raw[at + i] + add) & 0xff;
    }
  }
}

// A PNG's bytes as its pixels: { w, h, rgba } (8 bits a channel, not premultiplied). Throws when it cannot be read.
export async function decodePng(bytes) {
  const { w, h, depth, type, palette, trns, data } = readChunks(bytes);
  const channels = { 0: 1, 2: 3, 3: 1, 4: 2, 6: 4 }[type];
  const rowBytes = Math.ceil((w * channels * depth) / 8), bpp = Math.max(1, (channels * depth) >> 3);
  const raw = await inflate(data, (rowBytes + 1) * h);
  unfilter(raw, h, rowBytes, bpp);
  const rgba = new Uint8Array(w * h * 4);
  const most = (1 << depth) - 1;
  const sample = (at, x) => (depth === 8 ? raw[at + x] : (raw[at + ((x * depth) >> 3)] >> (8 - depth - ((x * depth) & 7))) & most);
  // tRNS: a grey's or an RGB's clear value (16 bits each, of which the sample's own bits), or a palette's alphas
  const view = trns ? new DataView(trns.buffer, trns.byteOffset, trns.byteLength) : null;
  const clearGrey = type === 0 && trns && trns.length >= 2 ? view.getUint16(0) : -1;
  const clearRgb = type === 2 && trns && trns.length >= 6 ? [view.getUint16(0), view.getUint16(2), view.getUint16(4)] : null;
  const colours = palette ? palette.length / 3 : 0;
  for (let y = 0; y < h; y++) {
    const at = y * (rowBytes + 1) + 1;
    for (let x = 0; x < w; x++) {
      const o = 4 * (y * w + x);
      if (type === 0) {
        const v = sample(at, x), g = Math.round((v * 255) / most);
        rgba[o] = rgba[o + 1] = rgba[o + 2] = g; rgba[o + 3] = v === clearGrey ? 0 : 255;
      } else if (type === 2) {
        const r = raw[at + 3 * x], g = raw[at + 3 * x + 1], b = raw[at + 3 * x + 2];
        rgba[o] = r; rgba[o + 1] = g; rgba[o + 2] = b;
        rgba[o + 3] = clearRgb && r === clearRgb[0] && g === clearRgb[1] && b === clearRgb[2] ? 0 : 255;
      } else if (type === 3) {
        const i = sample(at, x);
        if (i >= colours) refuse("names a colour its palette doesn't have");
        rgba[o] = palette[3 * i]; rgba[o + 1] = palette[3 * i + 1]; rgba[o + 2] = palette[3 * i + 2];
        rgba[o + 3] = trns && i < trns.length ? trns[i] : 255;
      } else if (type === 4) {
        rgba[o] = rgba[o + 1] = rgba[o + 2] = raw[at + 2 * x]; rgba[o + 3] = raw[at + 2 * x + 1];
      } else {
        rgba.set(raw.subarray(at + 4 * x, at + 4 * x + 4), o);
      }
    }
  }
  return { w, h, rgba };
}

// For one axis, from n source pixels to m (m <= n): each target pixel's sources and their weights, whole numbers that
// add up to n for every target pixel (a source pixel k covers [k m, (k + 1) m), a target i [i n, (i + 1) n)).
function weights(n, m) {
  const out = [];
  for (let i = 0; i < m; i++) {
    const from = i * n, to = (i + 1) * n, list = [];
    for (let k = Math.floor(from / m); k * m < to; k++) {
      const w = Math.min(to, (k + 1) * m) - Math.max(from, k * m);
      if (w > 0) list.push([k, w]);
    }
    out.push(list);
  }
  return out;
}

const to565 = (r, g, b) => ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
const share = (num, den) => Math.floor((2 * num + den) / (2 * den));   // num / den rounded, both whole

// A PNG's bytes as 16-bit pixels (5-6-5) fitted into {width, height}: its proportions kept, scaled down by the average
// of the area each pixel covers (colours weighed by their alpha), never enlarged, so a smaller picture keeps its sharp
// line. What is see-through is laid over the unit's black. For the kind "cover", the pack's picture, line art on a clear
// ground made for a light page, is turned for the unit's black: a clear pixel is black, a grey or dark one a light grey
// of the same weight (its lightness turned round), a clearly coloured one keeps its colour. {w, h, pixels}; throws, with
// the reason in plain words, for a picture this decoder cannot read. The same bytes give the same pixels everywhere.
export async function pngPixels(bytes, { width, height, kind } = {}) {
  const { w: w0, h: h0, rgba } = await decodePng(bytes);
  const scale = Math.min(1, width / w0, height / h0);
  const w = Math.max(1, Math.min(width, Math.round(w0 * scale))), h = Math.max(1, Math.min(height, Math.round(h0 * scale)));
  const across = weights(w0, w), down = weights(h0, h);
  // the sums of alpha and of each colour times alpha, weighed: across each source row, then down
  const sums = new Float64Array(w * h * 4), row = new Float64Array(w * 4);
  const into = new Array(h0).fill(null).map(() => []);
  down.forEach((list, j) => { for (const [k, wy] of list) into[k].push([j, wy]); });
  for (let y = 0; y < h0; y++) {
    if (!into[y].length) continue;
    row.fill(0);
    for (let i = 0; i < w; i++) {
      let A = 0, R = 0, G = 0, B = 0;
      for (const [k, wx] of across[i]) {
        const o = 4 * (y * w0 + k), a = rgba[o + 3] * wx;
        A += a; R += rgba[o] * a; G += rgba[o + 1] * a; B += rgba[o + 2] * a;
      }
      row[4 * i] = A; row[4 * i + 1] = R; row[4 * i + 2] = G; row[4 * i + 3] = B;
    }
    for (const [j, wy] of into[y]) for (let i = 0; i < 4 * w; i++) sums[4 * j * w + i] += row[i] * wy;
  }
  const whole = w0 * h0, pixels = new Uint16Array(w * h);
  for (let i = 0; i < w * h; i++) {
    const A = sums[4 * i];
    const a = share(A, whole);
    let r = A ? share(sums[4 * i + 1], A) : 0, g = A ? share(sums[4 * i + 2], A) : 0, b = A ? share(sums[4 * i + 3], A) : 0;
    if (kind === "cover") {
      if (a <= CLEAR) { pixels[i] = 0; continue; }
      const most = Math.max(r, g, b), least = Math.min(r, g, b);
      if (most - least <= COLOURED) r = g = b = 255 - ((most + least) >> 1);
    }
    pixels[i] = to565(((r * a + 127) / 255) | 0, ((g * a + 127) / 255) | 0, ((b * a + 127) / 255) | 0);
  }
  return { w, h, pixels };
}
