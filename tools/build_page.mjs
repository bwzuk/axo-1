// SPDX-License-Identifier: GPL-3.0-only
// The preview as one file that needs nothing else: web/index.html + web/core.js + axo.wasm + six pictures of the screen.
//   node tools/build_page.mjs   (after tools/build_web.sh)  ->  AXO-2.3-preview.html
import { readFileSync, writeFileSync } from "node:fs"; import { deflateSync, crc32 } from "node:zlib";
const at = (p) => new URL("../" + p, import.meta.url), wasm = readFileSync(at("build/web/axo.wasm"));
const ch = (t, d) => { const o = Buffer.alloc(12 + d.length); o.writeUInt32BE(d.length); o.write(t, 4); d.copy(o, 8); o.writeUInt32BE(crc32(o.subarray(4, 8 + d.length)), 8 + d.length); return o; };
async function pic(w) {
  const x = (await WebAssembly.instantiate(wasm)).instance.exports, run = (s) => { for (let i = 0; i < s * 172; i++) x.w_block(); };
  x.w_boot(0); run(.3); for (let i = 0; i < w; i++) { x.w_enc(2, 1); run(.05); } run([29, 13, 13, 13, 13, 16][w]);
  const s = new Uint16Array(x.memory.buffer, x.w_screen(), 57600), pal = new Map(), raw = Buffer.alloc(241 * 240);
  for (let i = 0; i < 57600; i++) { if (!pal.has(s[i])) pal.set(s[i], pal.size); raw[(i / 240 | 0) * 241 + 1 + i % 240] = Math.min(255, pal.get(s[i])); }
  const P = Buffer.from([...pal.keys()].slice(0, 256).flatMap((k) => { const v = (k & 255) << 8 | k >> 8; return [(v >> 11) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31]; })), h = Buffer.alloc(13); h.writeUInt32BE(240); h.writeUInt32BE(240, 4); h[8] = 8; h[9] = 3;
  return "data:image/png;base64," + Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), ch("IHDR", h), ch("PLTE", P), ch("IDAT", deflateSync(raw, { level: 9 })), ch("IEND", Buffer.alloc(0))]).toString("base64");
}
export const pics = await Promise.all([0, 1, 2, 3, 4, 5].map(pic));
export let s = readFileSync(at("web/index.html"), "utf8");
s = s.replace("/*CORE*/", () => readFileSync(at("web/core.js"), "utf8")).replace('/*DATA*/{ wasm: "", pics: [] }', () => JSON.stringify({ wasm: wasm.toString("base64"), pics }));
if (/build_page\.mjs$/.test(process.argv[1])) {
  const name = process.argv[2] || "AXO-2.3-preview.html", one = s.replace(/<!--(NAV|INSTALL|HEAD)-->\n?/g, "");
  writeFileSync(at(name), one); console.log(name, one.length, "B; pictures", pics.map((p) => p.length).join(" "));
}
