// SPDX-License-Identifier: GPL-3.0-only
// Renders the engine to WAV: node tools/listen.mjs OUT.wav WORLD SEED SECONDS [set=P:V] [solo=L] [goto=SEC] [at=T:set=P:V] ...
import { readFileSync, writeFileSync } from "node:fs";
const [out, w, seed, secs, ...opt] = process.argv.slice(2);
const { instance } = await WebAssembly.instantiate(readFileSync(new URL("../build/host/engine.wasm", import.meta.url)));
const x = instance.exports;
x._initialize?.(); x.h_init();
const doOpt = (o) => { const [k, v] = o.split("="); const n = String(v).split(":").map(Number);
  if (k === "set") x.h_set(n[0], n[1]); if (k === "solo") x.h_solo(n[0]); if (k === "only") x.h_only(n[0]); if (k === "raw") x.h_raw(n[0]); if (k === "goto") x.h_goto(n[0]); if (k === "world") x.h_world(n[0], n[1]);
  if (k === "fx") x.h_fx(n[0]); if (k === "filter") x.h_filter(n[0]); };
const later = [];
x.h_world(+w, +seed); x.h_play(1);
for (const o of opt) { const m = o.match(/^at=([\d.]+):(.*)$/); if (m) later.push([+m[1], m[2]]); else doOpt(o); }
const nb = Math.ceil(secs * 44100 / 256), pcm = Buffer.alloc(nb * 1024), log = [];
let t0 = performance.now(), last = -1, bad = 0;
for (let b = 0; b < nb; b++) {
  const t = b * 256 / 44100;
  while (later.length && later[0][0] <= t) doOpt(later.shift()[1]);
  x.h_render();
  const v = new Int32Array(x.memory.buffer, x.h_buf(), 512);
  for (let i = 0; i < 512; i++) { let s = v[i] >> 8; if (s > 32767 || s < -32768) { bad++; s = Math.max(-32768, Math.min(32767, s)); } pcm.writeInt16LE(s, b * 1024 + i * 2); }
  const sec = x.h_peek(0) + "/" + x.h_peek(5);
  if (sec !== last) { last = sec; log.push([+t.toFixed(2), x.h_peek(0), x.h_peek(1), x.h_peek(5), x.h_peek(13)]); }
}
const cpu = (performance.now() - t0) / 10 / secs;
const h = Buffer.alloc(44); h.write("RIFF", 0); h.writeUInt32LE(36 + pcm.length, 4); h.write("WAVEfmt ", 8); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(2, 22);
h.writeUInt32LE(44100, 24); h.writeUInt32LE(176400, 28); h.writeUInt16LE(4, 32); h.writeUInt16LE(16, 34); h.write("data", 36); h.writeUInt32LE(pcm.length, 40);
writeFileSync(out, Buffer.concat([h, pcm]));
console.log(JSON.stringify({ out, cpu: +cpu.toFixed(3), bad, bpm: x.h_peek(4), lead: x.h_peek(6), bass: x.h_peek(7), chord: x.h_peek(8), key: x.h_peek(18), scale: x.h_peek(19), muts: x.h_peek(3), log }));
