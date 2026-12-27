// SPDX-License-Identifier: GPL-3.0-only
// Does what is played keep GENRES.md? node tests/song.mjs WORLD FROM TO [EVOLVE]: whole songs and the mix into the next, from
// the engine's own log. Fails (exit 1) on a broken rule. DICE=n: with that power-on's luck (arrangements vary, decks are shuffled);
// NEW=1: brand-new tunes, written while the last one plays.
import { readFileSync } from "node:fs";
const by = readFileSync(new URL("../build/host/engine.wasm", import.meta.url)), [W, A, Z, EV = 45] = process.argv.slice(2).map(Number), BARS = 190, DICE = +(process.env.DICE ?? 0), NEW = !!process.env.NEW, bad = [], T = { rep: 0, repN: 0, chg: 0, bars: 0, notes: 0, lb: 0, leap: 0, iv: 0, lufs: [], pk: 0, quiet: 0, mixes: 0, late: 0, held: 0, rub: 0, odd: 0 }, PH = W === 3 ? 8 : 4;
const gx = (await WebAssembly.instantiate(by)).instance.exports; gx.h_init(); if (DICE) gx.h_dice(DICE); const MODE = [[0, 2, 3, 5, 7, 8, 10], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10], [0, 1, 4, 5, 7, 8, 10], [0, 2, 3, 5, 7, 8, 11], [0, 2, 4, 6, 7, 9, 11], [0, 2, 4, 5, 7, 9, 10], [0, 2, 4, 5, 7, 9, 11]];
for (let s = A; s < Z; s++) {
  const x = (await WebAssembly.instantiate(by)).instance.exports; x.h_init(); if (DICE) x.h_dice(DICE); if (NEW) { x.h_mode(0); x.h_world(W, 0); x.h_render(); for (let i = 0; i < 1500 && !x.h_ready(W, s % 2); i++) x.h_write(); x.h_world(W, x.h_ready(W, s % 2)); } else x.h_world(W, s); x.h_set(1, EV); x.h_play(1);
  const B = []; let fr = 0, pb = -1, q = 0, e = 0, m = 0, kicks = 0;
  while (x.h_peek(1) < BARS) {
    x.h_render(); if (NEW && !(++fr % 3)) x.h_write(); const o = new Int32Array(x.memory.buffer, x.h_buf(), 512); let y = 0; for (let i = 0; i < 512; i++) { const a = Math.abs(o[i]) / 8388608; y += a * a; if (a > T.pk) T.pk = a; }
    e += y; m += 512; if (y / 512 < 1e-8) q++; else { T.quiet = Math.max(T.quiet, q); q = 0; }
    const b = x.h_peek(1); if (b === pb) { B[b].real = x.h_at(0); B[b].rkey = x.h_peek(18); B[b].rsec = x.h_peek(0); B[b].rseed = x.h_peek(13); } if (b !== pb) { pb = b; B[b] = { sec: x.h_peek(0), at: x.h_peek(9), seed: x.h_peek(13), deg: x.h_at(0), part: x.h_at(1), ch: x.h_at(2), row: x.h_at(3), key: x.h_peek(18), bpm: x.h_peek(4), lead: [], bass: [], kick: 0 }; }
  }
  T.lufs.push(10 * Math.log10(e / m));
  const L = new Int32Array(x.memory.buffer, x.h_log(), 4 * x.h_logn());
  for (let i = 0; i < L.length; i += 4) { const b = B[L[i] >> 4]; if (!b) continue; const k = L[i] & 15, d = (L[i + 2] << 24) >> 24; if (L[i + 1] === 7) (b.arp ??= []).push([L[i + 2] & 255, L[i + 3]]); if (L[i + 1] === 4) b.lead.push(k + ":" + d + ":" + L[i + 3] + ":" + (L[i + 2] >> 16)); if (L[i + 1] === 3) b.bass.push(k + ":" + d); if (L[i + 1] === 1) b.kick++; }
  const fail = (w) => bad.push(`no. ${s}: ${w}`);
  for (let b = 1; b < BARS; b++) {
    const c = B[b], p = B[b - 1]; T.bars++;
    if (c.at === 0 && c.ch !== 0) fail(`bar ${b}: a section starts on chord ${c.ch + 1}`);
    if (c.deg !== p.deg) { T.chg++; if (W === 1) fail(`bar ${b}: techno's chord moved`); }
    if (c.seed !== p.seed) { T.mixes++; const up = (c.key - p.key + 12) % 12; if (![0, 5, 7].includes(up)) fail(`bar ${b}: key ${p.key} to ${c.key}`); if (c.at !== 0) fail(`bar ${b}: a new song inside a section`); if (Math.abs(c.bpm - p.bpm) > 1) T.late++; }
    // the loop inside a section comes round the same
    if (W !== 1 && W !== 2 && c.at >= 8 && B[b - 8].seed === c.seed && B[b - 8].deg !== c.deg) fail(`bar ${b}: the loop changed inside a section`);
    if (c.lead.length) { T.lb++; T.notes += c.lead.length; const n = c.lead.map((v) => +v.split(":")[2]); for (let i = 1; i < n.length; i++) { T.iv++; if (Math.abs(n[i] - n[i - 1]) > 9) T.leap++; } }
    if (c.lead.length && c.at >= PH && B[b - PH].lead.length) { T.repN++; if (B[b - PH].lead.join() === c.lead.join()) T.rep++; }
    if (c.lead.length && W !== 1 && W !== 2) { const p = gx.h_tune(W, c.rseed ?? c.seed), u = new Uint8Array(gx.memory.buffer, p, 392); c.sung = u[322]; c.mode = MODE[u[2]]; c.loop = !u[319]; }
    if (c.arp?.length) { T.arps = (T.arps ?? 0) + 1; T.both = (T.both ?? 0) + (c.lead.length ? 1 : 0); T.rate = (T.rate ?? 0) + c.arp.length; c.arp.forEach(([n, ch]) => { T.an = (T.an ?? 0) + 1; if (![0, 8, 16, 24].some((q) => ((ch >>> q & 255) - n) % 12 === 0)) T.off = (T.off ?? 0) + 1; }); }
    if (W === 3 || c.sung || c.loop) c.lead.forEach((v) => {                  // a melody: on the eighths, and a held note belongs to the chord it starts on
      const [k, , n, len] = v.split(":").map(Number); if (k & 1) T.odd++; if (len < 4) return;
      const S = c.mode, sm = (d) => S[d % 7] + 12 * Math.floor(d / 7), r = sm(c.real), mn = sm(c.real + 2) - r === 3; T.held++; const root = (n - (c.rkey + r)) % 12, q = (root + 120) % 12; if ((c.real === 6 ? [1, 3, 4, 6, 8, 11] : mn ? [1, 4, 8, 11] : [1, 3, 5]).includes(q)) { T.rub++; if (process.env.SHOW) console.log(`no. ${s} bar ${b} step ${k} note ${n} on chord ${c.real} part ${c.part} section ${c.sec} len ${len}`); }
    });
  }
}
const P = (a, b) => (100 * a / b).toFixed(1) + "%", av = (a) => a.reduce((x, y) => x + y, 0) / a.length;
if (T.off) bad.push(`${T.off} of ${T.an} arpeggio notes are not the chord's`);
console.log(["dub", "techno", "psy", "d&b", "electro", "drift"][W], `songs ${Z - A} evolve ${EV} | chord changes per 100 bars ${(100 * T.chg / T.bars).toFixed(1)} | a bar of the riff = the one a phrase ago ${P(T.rep, T.repN)} | notes a bar ${(T.notes / T.lb).toFixed(1)} | leaps over 9 semitones ${P(T.leap, T.iv)}${T.held ? ` | held notes that rub on their chord ${T.rub} of ${T.held}, notes off the eighths ${T.odd}` : ""} | bars with the arp ${P(T.arps ?? 0, T.bars)}, ${((T.rate ?? 0) / (T.arps || 1)).toFixed(1)} notes in each, with the lead ${P(T.both ?? 0, T.arps || 1)} | new songs ${T.mixes} (tempo jumps ${T.late}) | rms ${av(T.lufs).toFixed(1)} (${Math.min(...T.lufs).toFixed(1)}..${Math.max(...T.lufs).toFixed(1)}) peak ${T.pk.toFixed(3)} longest silence ${(T.quiet * 256 / 44100).toFixed(1)} s`);
if (T.rub * 200 > T.held) bad.push(`${T.rub} held notes rub`);
if (bad.length) { console.log("BROKEN", bad.length, "\n " + bad.slice(0, 12).join("\n ")); process.exitCode = 1; }
