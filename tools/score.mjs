// SPDX-License-Identifier: GPL-3.0-only
// A song on paper: node tools/score.mjs WORLD FROM [TO]   (techno 1, drum & bass 3)
import { readFileSync } from "node:fs";
const x = (await WebAssembly.instantiate(readFileSync(new URL("../build/host/engine.wasm", import.meta.url)))).instance.exports, [W, A, Z = +A + 1] = process.argv.slice(2).map(Number);
x.h_init(); const R = ["i", "ii", "III", "iv", "v", "VI", "VII"], K = "C C# D Eb E F F# G Ab A Bb B".split(" "), LS = ["", "acid", "squelch", "pluck", "bell", "ping", "robot", "supersaw", "melodica", "velvet", "rhodes", "reed", "silk", "snarl", "razor"], CS = ["", "dub stab", "organ", "e.piano", "pad", "strings", "rave", "glass", "velvet"], BS = ["", "sub", "round", "roller", "acid", "reese", "growl", "rubber", "808"];
for (let s = A; s < Z; s++) {
  const n = x.h_size(), p = x.h_tune(W, s), u = new Uint8Array(x.memory.buffer, p, n), v = new DataView(x.memory.buffer, p, n), g = (o) => v.getUint32(o, true);
  const lane = (o) => { let t = ""; for (let i = 0; i < 32; i++) { const on = g(o) >>> i & 1, d = v.getInt8(o + 16 + i); t += (i % 4 ? "" : i % 16 ? " " : "|") + (on ? (g(o + 12) >>> i & 1 ? " >" : String(d).padStart(2)) + (g(o + 4) >>> i & 1 ? "'" : " ") : " . "); } return t; };
  const dr = (o) => { let t = ""; for (let i = 0; i < 32; i++) t += (i % 4 ? "" : i % 16 ? " " : "|") + (g(o) >>> i & 1 ? (g(o + 4) >>> i & 1 ? " X " : g(o + 8) >>> i & 1 ? " o " : " x ") : " . "); return t; };
  const turn = (p) => v.getInt8(324 + p) >= 0 && u[322] ? ">" + R[v.getInt8(324 + p)] : "";
  const pr = (o) => [0, 1, 2, 3].map((i) => R[v.getInt8(o + i)]).join(" ");
  console.log(`\nno. ${s}  mark ${x.h_mark()}  ${K[u[1]]} ${u[3]} bpm  ${u[317] ? "THE STABS HAVE THE RIFF" : ""}  lead ${LS[u[191]]}, bass ${BS[u[189]]}, chords ${CS[u[190]]} A: ${pr(180)}${turn(0)}  B: ${pr(312)}${turn(1)}  bars each ${[, .5, 1, 2, 4][u[185]]}`);
  if (u[322]) {                                   // a melody: note names over the chords, eighths, - held
    const SC = [0, 2, 3, 5, 7, 8, 10], nm = (d) => { const o = Math.floor(d / 7), m = u[1] + SC[d - 7 * o] + 12 * o; return K[((m % 12) + 12) % 12] + (4 + Math.floor((m - 5 + 5) / 12)); };
    for (let p = 0; p < 2; p++) for (let j = 0; j < 4; j++) { const f = u[323] >> (2 * j) & 3, o = f === 1 ? 260 : 124; let t = ""; for (let i = 0; i < 32; i += 2) t += (i === 16 ? "| " : i % 8 ? "" : " ") + (f === 2 ? "." : g(o) >>> i & 1 ? nm(v.getInt8(328 + p * 32 + j * 8 + v.getInt8(o + 16 + i))) : g(o + 12) >>> i & 1 ? "-" : ".").padEnd(4); console.log("AB"[p], R[v.getInt8((p ? 312 : 180) + (u[185] === 2 ? (j * 2) & 3 : j))].padEnd(4), t); }
  } else console.log("lead   ", lane(124), "\n  end  ", lane(260)); console.log("stabs  ", dr(176).replace(/[Xo]/g, "x"), "\nbass   ", lane(72), "\n  end  ", lane(208), "\nkick   ", dr(8), "\nsnare  ", dr(24));
}
