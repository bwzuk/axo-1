// SPDX-License-Identifier: GPL-3.0-only
// Writes thousands of songs, keeps the best that are not each other's twins: tools/build_host.sh pick, then
//   node tools/pick.mjs find WORLD   -> build/host/best-WORLD.json (0 dub, 1 techno, 2 psy, 4 electro, 5 drift; run them side by side)
//   node tools/pick.mjs join         -> firmware/src/dsp/best.h (a world with no new list keeps the one it has)
//   node tools/pick.mjs sing         -> drum & bass's melodies again
// Drum & bass's bands (drums, chords, bass: BEST[3] and FIT) were picked in 1.1 and liked: they stay as listed, and each is
// given the best of TRIES melodies (SING), no two alike and no neighbours close.
import { readFileSync, writeFileSync, existsSync } from "node:fs";
const [DO, WA] = process.argv.slice(2), HD = new URL("../build/host/", import.meta.url), N = 200, TRY = 60000, NAMES = ["dub", "techno", "psy", "d&b", "electro", "drift"];
const H = new URL("../firmware/src/dsp/best.h", import.meta.url), was = readFileSync(H, "utf8"), nums = (t) => t.match(/\d+/g).map(Number);
const best = was.slice(was.indexOf("BEST[6]"), was.indexOf("FIT[NBEST]")).match(/\{[^{}]*\}/g).map(nums), fit = nums(was.match(/FIT\[NBEST\] = \{([^}]*)\}/)[1]); let sing = nums(was.match(/SING\[NBEST\] = \{([^}]*)\}/)[1]);
const x = (await WebAssembly.instantiate(readFileSync(new URL("pick.wasm", HD)))).instance.exports;
if (x.h_size() < 392) throw Error("genome_t has changed: the offsets here too");
x.h_init();
const lane = (v, u, o) => ({ on: v.getUint32(o, true), deg: [...new Int8Array(u.buffer, u.byteOffset + o + 16, 32)], len: u[o + 48] });
if (DO === "find") {
  const w = +WA, all = [];
  for (let s = 0; s < TRY; s++) {
    const p = x.h_tune(w, s), n = x.h_size(), u = new Uint8Array(x.memory.buffer, p, n), v = new DataView(x.memory.buffer, p, n);
    const b = lane(v, u, 72), l = lane(v, u, 124), con = v.getUint32(176, true), prog = [...u.slice(180, 184)].join(), sung = u[322], hook = u[317];
    const notes = sung ? [...new Int8Array(x.memory.buffer, p + 328, 24)].map((d, i, a) => d - a[0]).join() : l.deg.filter((_, i) => l.on >>> i & 1).join();
    all.push({ s, m: x.h_mark(), kind: hook ? "stabs" : sung ? "sung" : "riff", r: (hook ? "c" + con : l.on) + "/" + l.len, n: notes, b: b.on + "/" + b.deg.filter((_, i) => b.on >>> i & 1).join(), prog, ls: u[191], cs: u[190], bs: u[189], con });
  }
  // each kind is marked by its own critic, so the share of each is set here and not by the marks
  const SHARE = { 0: { sung: 140, riff: 60 }, 1: { riff: 160, stabs: 40 }, 2: { riff: 200 }, 4: { sung: 90, riff: 110 }, 5: { sung: 120, riff: 80 } }[w], pick = [], pair = new Set();
  for (const [kind, want] of Object.entries(SHARE)) {
    const c = all.filter((t) => t.kind === kind).sort((a, b) => b.m - a.m || a.s - b.s), cnt = {}, R = new Set(c.map((t) => t.r)).size, cap = { r: Math.max(4, Math.ceil(want / Math.min(R, 40) * 1.6)), n: 3, b: Math.ceil(want / Math.min(new Set(c.map((t) => t.b)).size, 12) * 1.7), prog: Math.ceil(want * (w === 2 || kind === "riff" ? 1 : .3)), ls: Math.ceil(want * .55), con: Math.ceil(want / (w === 2 ? 1.6 : 2.5)) }; let got = 0;
    for (const t of c) { if (got === want) break; if (pair.has(t.r + "/" + t.n) || Object.entries(cap).some(([k, q]) => (cnt[k + t[k]] ?? 0) >= q)) continue; for (const k in cap) cnt[k + t[k]] = (cnt[k + t[k]] ?? 0) + 1; pair.add(t.r + "/" + t.n); pick.push(t); got++; }
    const mk = pick.filter((t) => t.kind === kind).map((t) => t.m), kq = (k) => new Set(pick.filter((t) => t.kind === kind).map((t) => t[k])).size;
    console.log(NAMES[w], kind, "of", c.length, "middle mark", c[c.length >> 1].m, "| kept", got, "marks", mk[0], "to", mk.at(-1), "| rhythms", kq("r"), "tunes", kq("n"), "basslines", kq("b"), "progressions", kq("prog"), "stabs", kq("con"));
    if (got < want) throw Error("too few");
  }
  pick.sort((a, b) => pick.filter((t) => t.kind === a.kind).indexOf(a) / SHARE[a.kind] - pick.filter((t) => t.kind === b.kind).indexOf(b) / SHARE[b.kind]);
  // the order you meet them in: each as unlike the last few as can be found
  const left = [...pick], seq = [left.shift()];
  while (left.length) {
    let at = 0, low = 1e9;
    for (let i = 0; i < left.length; i++) { let c = i * .012; for (let j = 1; j <= 5 && j <= seq.length; j++) { const o = seq.at(-j); for (const [k, v] of [["r", 5], ["n", 5], ["b", 3], ["prog", 2], ["kind", 1], ["ls", 2], ["bs", 1.5], ["cs", 1.5]]) if (o[k] === left[i][k]) c += v / j; } if (c < low) { low = c; at = i; } }
    seq.push(left.splice(at, 1)[0]);
  }
  writeFileSync(new URL(`best-${w}.json`, HD), JSON.stringify(seq.map((t) => t.s)));
  process.exit(0);
}
if (DO === "join") for (let w = 0; w < 6; w++) { const f = new URL(`best-${w}.json`, HD); if (w !== 3 && existsSync(f)) best[w] = JSON.parse(readFileSync(f, "utf8")); if (best[w].length !== N) throw Error("no list for " + NAMES[w]); }
if (DO === "sing") {
let stay = 0; const TRIES = 6000, KEEP = 86, old = sing, out = [], used = {}, got = [], marks = [], use = (k) => used[k] ?? 0;
if (best[3].length !== N || fit.length !== N) throw Error("best.h: the drum & bass bands");
for (let t = 0; t < N; t++) {
  let top = null, kept = false;                   // a melody already listed stays while the critic still likes it (its chords may have changed)
  for (let i = -1; i < TRIES && !kept; i++) {
    const sd = i < 0 ? old[t] : (t * 7919 + i * 31) % 65536, p = x.h_sing(t, -1, sd), m = x.h_mark(); if (m < 60 || (top && m < top.v)) continue; if (i < 0 && m >= KEEP) { kept = true; stay++; }
    const u = new Uint8Array(x.memory.buffer, p, 392), v = new DataView(x.memory.buffer, p, 392), w = v.getUint32(124, true), e = v.getUint32(260, true), f = u[323], d = [...new Int8Array(x.memory.buffer, p + 328, 32)], ls = u[191];
    const mv = d.slice(0, 8).map((q, k) => q - d[0]).join(), k = { w: "w" + w, e: "e" + e, mv: "m" + mv + w, ls: "l" + ls };
    let val = m - use(k.w) * .9 - use(k.e) * .4 - use(k.mv) * 12 - use(k.ls) * .25; for (let j = 1; j <= 5 && j <= got.length; j++) { const o = got.at(-j); if (o.w === k.w) val -= 14 / j; if (o.ls === k.ls) val -= 7 / j; if (o.e === k.e) val -= 4 / j; }
    if (!top || val > top.v) top = { v: val, m, sd, k };
  }
  for (const q of Object.values(top.k)) used[q] = use(q) + 1; got.push(top.k); out.push(top.sd); marks.push(top.m);
}
marks.sort((a, b) => a - b); console.log("d&b melodies: marks", marks[0], "to", marks.at(-1), "middle", marks[100], "| kept", stay, "| words", new Set(got.map((k) => k.w)).size, "endings", new Set(got.map((k) => k.e)).size, "opening shapes", new Set(got.map((k) => k.mv)).size, "sounds", [9, 10, 11, 12, 13, 14].map((l) => use("l" + l)).join("/"));
  sing = out;
}
const rows = (a) => a.join(", ").replace(/((?:\d+, ){16})/g, "$1\n     ");
writeFileSync(H, `/* SPDX-License-Identifier: GPL-3.0-only */\n/* Written by tools/pick.mjs: for each world, the seeds of the songs the critic liked best, of tens of thousands. Then drum & bass's\n * bands, and the seed of each one's melody. */\n#define NBEST ${N}\nstatic const uint16_t BEST[6][NBEST] = {\n${best.map((a) => "    {" + rows(a) + "}").join(",\n")}};\nstatic const uint8_t FIT[NBEST] = {${rows(fit)}};\nstatic const uint16_t SING[NBEST] = {${rows(sing)}};\n`);
