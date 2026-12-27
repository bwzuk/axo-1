// SPDX-License-Identifier: GPL-3.0-only
// Does the gate chop fast, and in time? node tests/gate.mjs [ENGINE.wasm]: each world's drop and its build played twice, with the
// gate held and without; what comes through each millisecond is the gate. Fails (exit 1) unless it chops 7 to 15 times a second,
// is silent between, adds no click, and is wide open for the first 20 ms of every note the engine's own log says was struck
// (all but the arp, and the second of two in one step: those may fall between the chops).
import { readFileSync } from "node:fs";
const mod = new WebAssembly.Module(readFileSync(process.argv[2] || new URL("../build/host/engine.wasm", import.meta.url))), N = ["dub", "techno", "psy", "d&b", "electro", "drift"], SR = 44100, B = 256, T = { 1: "kick", 2: "drum", 3: "bass", 4: "lead", 5: "chord" };
let bad = 0;
const boot = (w, n, sec) => { const x = new WebAssembly.Instance(mod).exports; x._initialize?.(); x.h_init(); x.h_world(w, n); x.h_play(1); for (let i = 0; i < 8; i++) x.h_render(); x.h_goto(sec); for (let i = 0; i < 1400 && x.h_peek(0) !== sec; i++) x.h_render(); return x; };
const play = (x, blocks, fx) => { const o = new Float32Array(blocks * B), at = new Map(); let s = x.h_peek(10); x.h_fx(fx); for (let b = 0; b < blocks; b++) { x.h_render(); const v = new Int32Array(x.memory.buffer, x.h_buf(), 512); for (let i = 0; i < B; i++) o[b * B + i] = v[2 * i] / 8388608; const q = x.h_peek(10); if (q !== s) { s = q; at.set(q - 1, b * B); } } return [o, at]; };
for (let w = 0; w < 6; w++) for (const [n, sec] of [[3, 3], [40, 3], [77, 2], [250, 5]]) {
  const blocks = 172 * 10, [u] = play(boot(w, n, sec), blocks, 0), x = boot(w, n, sec), n0 = x.h_logn(), [g, at] = play(x, blocks, 1 << 4), L = new Int32Array(x.memory.buffer, x.h_log(), 4 * x.h_logn()), sw = x.h_swing?.() ?? 0;
  const M = 44, m = blocks * B / M | 0, open = new Float32Array(m), known = new Uint8Array(m); let last = 1;
  for (let k = 0; k < m; k++) { let a = 0, b = 0; for (let i = k * M; i < k * M + M; i++) { a += u[i] * u[i]; b += g[i] * g[i]; } if (a > 1e-7) { last = Math.sqrt(b / a); known[k] = 1; } open[k] = last; }
  let ups = 0, shut = 0; for (let k = 3; k < m; k++) { if (open[k - 1] < .5 && open[k] >= .5) ups++; if (open[k] < .02) shut++; }
  const seen = new Set(), cut = {}, all = {}; let worst = 1;
  for (let q = 4 * n0; q < L.length; q += 4) {
    const [st, type, v] = [L[q], L[q + 1], L[q + 2]], key = st * 100 + (v >> 8 & 255) + type * 16; if (!T[type] || !at.has(st) || seen.has(key)) continue; seen.add(key);
    const roll = type === 2 && sec === 2 && (v >> 8 & 255) === 1, t = at.get(st) + (st & 1 && type !== 1 && !roll ? sw : 0), k0 = Math.ceil(t / M) + 1; if (k0 + 20 >= m) continue;
    let c = 0, z = 0; for (let k = k0; k < k0 + 20; k++) if (known[k]) { c += Math.min(1, open[k]); z++; } if (!z) continue; c /= z; all[T[type]] = (all[T[type]] || 0) + 1; worst = Math.min(worst, c); if (c < .9) cut[T[type]] = (cut[T[type]] || 0) + 1;
  }
  let step = 0, ustep = 0; for (let i = 1; i < g.length; i++) { step = Math.max(step, Math.abs(g[i] - g[i - 1])); ustep = Math.max(ustep, Math.abs(u[i] - u[i - 1])); }
  const rate = ups / (m * M / SR), ok = rate > 7 && rate < 15 && shut > m * .25 && step <= ustep * 1.15 && !Object.keys(cut).length; if (!ok) bad++;
  console.log(`${ok ? "ok  " : "FAIL"} ${N[w].padEnd(7)} ${String(n).padStart(3)}: ${rate.toFixed(1)} chops a second, silent ${(100 * shut / m).toFixed(0)}% | struck ${Object.entries(all).map(([a, b]) => b + " " + a).join(", ")}; cut ${JSON.stringify(cut)}, the least let through ${(100 * worst).toFixed(0)}% | largest jump ${step.toFixed(2)}, without ${ustep.toFixed(2)}`);
}
console.log(bad ? "FAILED" : "the gate: passed"); process.exit(bad ? 1 : 0);
