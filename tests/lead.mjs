// SPDX-License-Identifier: GPL-3.0-only
// The lead alone, measured: node tests/lead.mjs ENGINE.wasm WORLD TUNE...  Its register, where its notes fall, how bright it
// is, and how loud beside the band without it.
import { readFileSync } from "node:fs";
const [, , file, W, ...T] = process.argv, by = readFileSync(file);
const run = async (s, only) => {
  const x = (await WebAssembly.instantiate(by)).instance.exports; x.h_init(); x.h_world(+W, s); x.h_play(1); for (let i = 0; i < 4; i++) x.h_render(); x.h_goto(4); for (let i = 0; i < 2000 && x.h_peek(0) !== 4; i++) x.h_render();
  if (only) x.h_only(6); const st = [[0, 0], [0, 0], [0, 0]], e = [0, 0, 0, 0], a = [250, 2000, 5000].map((f) => 1 - Math.exp(-2 * Math.PI * f / 44100)), from = x.h_logn(); let n = 0;
  for (let b = 0; b < 3600; b++) { x.h_render(); const o = new Int32Array(x.memory.buffer, x.h_buf(), 512); if (b < 900) continue; for (let i = 0; i < 512; i += 2) { const v = (o[i] + o[i + 1]) / 16777216; let p = 0; for (let k = 0; k < 3; k++) { st[k][0] += (v - st[k][0]) * a[k]; st[k][1] += (st[k][0] - st[k][1]) * a[k]; e[k] += (st[k][1] - p) ** 2; p = st[k][1]; } e[3] += (v - p) ** 2; n++; } }
  const L = new Int32Array(x.memory.buffer, x.h_log(), 4 * x.h_logn()), notes = []; for (let i = 4 * from; i < L.length; i += 4) if (L[i + 1] === 4) notes.push([L[i] & 15, L[i + 3]]); return { e, n, notes };
};
const db = (v) => (10 * Math.log10(v + 1e-12)).toFixed(1); let all = [];
for (const s of T.map(Number)) {
  const l = await run(s, 1), tot = l.e.reduce((a, b) => a + b), nn = l.notes.map((q) => q[1]).sort((a, b) => a - b); all.push(...l.notes);
  console.log(`tune ${s}: lead ${db(tot / l.n)} dB alone, ${(100 * (l.e[2] + l.e[3]) / tot).toFixed(0)}% of it over 2 kHz, notes ${nn[0]}..${nn.at(-1)} middle ${nn[nn.length >> 1]}, ${l.notes.length} notes`);
}
const c = [0, 0, 0]; for (const [k] of all) c[k % 4 === 0 ? 0 : k % 2 === 0 ? 1 : 2]++; console.log("where they fall: on the beat", (100 * c[0] / all.length).toFixed(0) + "%", "between (eighths)", (100 * c[1] / all.length).toFixed(0) + "%", "odd sixteenths", (100 * c[2] / all.length).toFixed(0) + "%");
