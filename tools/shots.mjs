// SPDX-License-Identifier: GPL-3.0-only
// Pictures of the screen, by script: node tools/shots.mjs OUT.png [cols] < script. A line a command:
//   run SEC | btn NAME | hold NAME SEC | key N[,N] SEC (keys held for SEC; a shot can be taken inside with "+") | down N.. | up | enc ROLE N | shot
import { readFileSync, writeFileSync } from "node:fs"; import { deflateSync, crc32 } from "node:zlib";
const B = ["FX","SEL","ENV","LFO","EDIT","GLO","HOME","SAVE","ARP","SEQ","PLAY","REC","OCT-","OCT+"], E = ["SELECT","ALGO","PRESET","K1","K2","K3","K4"];
const x = (await WebAssembly.instantiate(readFileSync(new URL("../build/web/axo.wasm", import.meta.url)))).instance.exports, shots = [];
const run = (s) => { for (let i = 0; i < Math.round(s * 44100 / 256); i++) x.w_block(); };
x.w_boot(process.env.SPLASH ? 1 : 0); let ms = 0;
for (const l of readFileSync(0, "utf8").split("\n")) {
  const [c, a, b] = l.trim().split(/\s+/);
  if (c === "run") run(+a); else if (c === "btn") { x.w_btn(1 << B.indexOf(a)); run(.06); x.w_btn(0); run(.06); }
  else if (c === "bdown") x.w_btn(a.split(",").reduce((m, n) => m | 1 << B.indexOf(n), 0)); else if (c === "bup") { x.w_btn(0); run(.05); }
  else if (c === "down") { x.w_keys(a.split(",").reduce((m, n) => m | 1 << +n, 0)); run(.05); } else if (c === "up") { x.w_keys(0); run(.05); }
  else if (c === "enc") { x.w_enc(E.indexOf(a), +b); run(.05); }
  else if (c === "state") console.log(a, x.w_state(+a));
  else if (c === "shot") shots.push(new Uint16Array(x.memory.buffer, x.w_screen(), 57600).slice());
}
const cols = +(process.argv[3] || 4), rows = Math.ceil(shots.length / cols), W = cols * 246, H = rows * 246, raw = Buffer.alloc((W * 3 + 1) * H, 40);
for (let y = 0; y < H; y++) raw[y * (W * 3 + 1)] = 0;
shots.forEach((s, n) => { const ox = (n % cols) * 246 + 3, oy = (n / cols | 0) * 246 + 3; for (let i = 0; i < 57600; i++) { const v = (s[i] & 255) << 8 | s[i] >> 8, p = (oy + (i / 240 | 0)) * (W * 3 + 1) + 1 + (ox + i % 240) * 3; raw[p] = (v >> 11) * 255 / 31; raw[p + 1] = (v >> 5 & 63) * 255 / 63; raw[p + 2] = (v & 31) * 255 / 31; } });
const ch = (t, d) => { const o = Buffer.alloc(12 + d.length); o.writeUInt32BE(d.length); o.write(t, 4); d.copy(o, 8); o.writeUInt32BE(crc32(o.subarray(4, 8 + d.length)), 8 + d.length); return o; };
const h = Buffer.alloc(13); h.writeUInt32BE(W); h.writeUInt32BE(H, 4); h[8] = 8; h[9] = 2;
writeFileSync(process.argv[2], Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), ch("IHDR", h), ch("IDAT", deflateSync(raw)), ch("IEND", Buffer.alloc(0))]));
