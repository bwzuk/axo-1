// SPDX-License-Identifier: GPL-3.0-only
// Many tunes of one world, quickly: node tools/survey.mjs WORLD FROM TO. Each: does every layer play, is it in tune with
// itself (the share of steps where bass or lead rubs a semitone against the chord), how loud, how even, any silence.
import { readFileSync } from "node:fs";
const bytes = readFileSync(new URL("../build/host/engine.wasm", import.meta.url)), [W, A, Z] = process.argv.slice(2).map(Number), rows = [];
for (let seed = A; seed < Z; seed++) {
  const x = (await WebAssembly.instantiate(bytes)).instance.exports;
  x.h_init(); x.h_world(W, seed); x.h_play(1); for (let i = 0; i < 4; i++) x.h_render(); x.h_goto(3);
  let st = -1, rubB = 0, rubL = 0, n = 0, pk = 0, e = 0, m = 0, quiet = 0, nan = 0, gmin = 1000, lead = new Set(), g = 0, gn = 0;
  for (let b = 0; b < 3600; b++) {
    x.h_render(); const v = new Int32Array(x.memory.buffer, x.h_buf(), 512); let s = 0;
    for (let i = 0; i < 512; i += 2) { const a = v[i] / 8388608; s += a * a; if (Math.abs(a) > pk) pk = Math.abs(a); }
    if (b > 900) { e += s; m += 256; if (s / 256 < 1e-7) quiet++; g += x.h_peek(14); gn++; }
    const k = x.h_peek(10); if (k !== st) { st = k; const c = x.h_peek(15), ch = [x.h_peek(20) + 60, c & 255, c >> 8 & 255, c >> 16 & 255, c >>> 24], a = x.h_peek(2);
      const rub = (q) => !ch.some((c) => (c - q) % 12 === 0) && ch.some((c) => { const d = ((c - q) % 12 + 12) % 12; return d === 1 || d === 11; }); n++;
      const bn = x.h_peek(16); if (a & 16 && bn && !ch.some((c) => (c - bn) % 12 === 0) && ch.some((c) => ((c - bn) % 12 + 12) % 12 === 1)) rubB++; if (a & 64 && x.h_peek(17)) { lead.add(x.h_peek(17)); if (rub(x.h_peek(17))) rubL++; } } }
  rows.push({ seed, rms: 10 * Math.log10(e / m + 1e-12), pk, quiet, rubB: rubB / n, rubL: rubL / n, notes: lead.size, comp: g / gn }); }
const av = (k) => rows.reduce((a, r) => a + r[k], 0) / rows.length, mn = (k) => Math.min(...rows.map((r) => r[k])), mx = (k) => Math.max(...rows.map((r) => r[k]));
console.log(["DUB", "TEK", "PSY", "DNB", "ELE", "DRF"][W], `${rows.length} tunes  rms ${av("rms").toFixed(1)} (${mn("rms").toFixed(1)}..${mx("rms").toFixed(1)})  peak ${mx("pk").toFixed(3)}  silent ${mx("quiet")}  comp ${av("comp").toFixed(0)} (${mn("comp").toFixed(0)})  bass rub ${(100 * av("rubB")).toFixed(1)}% (${(100 * mx("rubB")).toFixed(0)})  lead rub ${(100 * av("rubL")).toFixed(1)}% (${(100 * mx("rubL")).toFixed(0)})  lead notes ${av("notes").toFixed(1)} (${mn("notes")})`);
console.log("   quietest", rows.toSorted((a, b) => a.rms - b.rms).slice(0, 3).map((r) => r.seed).join(","), " rubbing", rows.toSorted((a, b) => b.rubL + b.rubB - a.rubL - a.rubB).slice(0, 4).map((r) => `${r.seed}:${(100 * (r.rubL + r.rubB)).toFixed(0)}`).join(" "));
