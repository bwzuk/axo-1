// SPDX-License-Identifier: GPL-3.0-only
// Is a chord sound in tune and clean? node tests/tone.mjs [ENGINE.wasm]: four chords held on each chord sound alone. How much
// of it lies at pitches the chord does not have (the notes' harmonics, 8 cents about), how bright, and each ear's tuning.
import { readFileSync } from "node:fs"; const x = (await WebAssembly.instantiate(readFileSync(process.argv[2] ?? new URL("../build/host/engine.wasm", import.meta.url)))).instance.exports; x.h_init();
const M = 32768, C = [[55, 58, 62, 65], [51, 58, 62, 67], [53, 60, 63, 67], [58, 62, 65, 72]], N = x.h_nsnd ? x.h_nsnd() : 8, NM = ["", "dub stab", "organ", "e.piano", "pad", "strings", "rave", "glass", "velvet"];
const fft = (re, im) => { const n = re.length; for (let i = 1, j = 0; i < n; i++) { let b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { [re[i], re[j]] = [re[j], re[i]]; [im[i], im[j]] = [im[j], im[i]]; } } for (let l = 2; l <= n; l <<= 1) for (let k = 0; k < l / 2; k++) { const c = Math.cos(-2 * Math.PI * k / l), s = Math.sin(-2 * Math.PI * k / l); for (let i = k; i < n; i += l) { const j = i + l / 2, a = re[j] * c - im[j] * s, b = re[j] * s + im[j] * c; re[j] = re[i] - a; im[j] = im[i] - b; re[i] += a; im[i] += b; } } };
for (let s = 1; s < N; s++) {
  const r = { off: 0, hi: 0, c: [0, 0], lv: 0 };
  for (const n of C) { x.h_chtone(s, n[0] | n[1] << 8 | n[2] << 16 | n[3] << 24); for (const k of [0, 1]) {
    const re = Float64Array.from(new Float32Array(x.memory.buffer, x.h_tw(k), M), (v, i) => v * (.42 - .5 * Math.cos(2 * Math.PI * i / M) + .08 * Math.cos(4 * Math.PI * i / M))), im = new Float64Array(M); fft(re, im);
    const P = re.slice(0, M / 2).map((v, i) => v * v + im[i] ** 2), on = new Uint8Array(M / 2), bin = (f) => f * M / 44100; let all = 0, off = 0, hi = 0;
    for (const m of n) { const f = 440 * 2 ** ((m - 69) / 12); for (let q = 1; q * f < 18000; q++) { const w = Math.max(4, bin(q * f * .0047) + 3); for (let i = Math.floor(bin(q * f) - w); i <= bin(q * f) + w; i++) if (i < M / 2) on[i] = 1; } let a = 0, b = 0; for (let i = Math.floor(bin(f * .98)); i <= bin(f * 1.02); i++) { a += P[i] * i; b += P[i]; } r.c[k] += 1200 * Math.log2(a / b / bin(f)) / 16; }
    for (let i = 30; i < M / 2; i++) { all += P[i]; if (!on[i]) off += P[i]; if (i > bin(2000)) hi += P[i]; } r.off += off / all / 8; r.hi += hi / all / 8; r.lv += all / 8; } }
  console.log((NM[s] ?? s).padEnd(9), `at pitches the chord does not have ${(100 * r.off).toFixed(1)}%`, `| over 2 kHz ${(100 * r.hi).toFixed(1)}%`, `| tuning, cents: left ${r.c[0].toFixed(1)} right ${r.c[1].toFixed(1)}`, `| level ${(10 * Math.log10(r.lv)).toFixed(1)}`);
}
