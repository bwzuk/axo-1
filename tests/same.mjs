// SPDX-License-Identifier: GPL-3.0-only
// Does a world still sound the same, sample for sample? node tests/same.mjs OLD.wasm NEW.wasm WORLD FROM TO [SECONDS]
import { readFileSync } from "node:fs";
const [, , A, B, W, F, T, S = 60] = process.argv, ins = async (f) => (await WebAssembly.instantiate(readFileSync(f))).instance.exports; let bad = 0;
for (let s = +F; s < +T; s++) { const x = [await ins(A), await ins(B)]; for (const e of x) { e.h_init(); e.h_world(+W, s); e.h_play(1); } let at = -1; for (let i = 0; i < S * 172 && at < 0; i++) { const o = x.map((e) => { e.h_render(); return new Int32Array(e.memory.buffer, e.h_buf(), 512); }); for (let k = 0; k < 512; k++) if (o[0][k] !== o[1][k]) { at = i; break; } } if (at >= 0) { bad++; console.log(`tune ${s}: differs from ${(at / 172.3).toFixed(1)} s`); } }
console.log(`world ${W}, tunes ${F}..${T - 1}, ${S} s each: ${bad ? bad + " differ" : "identical"}`);
