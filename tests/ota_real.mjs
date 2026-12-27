// SPDX-License-Identifier: GPL-3.0-only
// The web installer (web/fm1ota.js) and a release's real package, against the FM-1's real update code (tests/ota_dev.c), with
// answers lost and the power cut at awkward moments. Afterwards: the program is the package's, the boot area and everything
// else in the flash untouched.   ZIG=zig node tests/ota_real.mjs build/axo-2.2.1.fwsc [an older package]
import { execFileSync } from "node:child_process"; import { mkdirSync, readFileSync } from "node:fs"; import { Worker } from "node:worker_threads";
import { Updater } from "../web/fm1ota.js"; import { logicalImage, productOf } from "../web/fm1pkg.js";
const root = new URL("../", import.meta.url), P = (p) => decodeURIComponent(new URL(p, root).pathname).replace(/^\/(\w:)/, "$1"); mkdirSync(P("build/ota"), { recursive: true });
const cc = (id, out) => { execFileSync(process.env.ZIG || "zig", ["cc", "-target", "wasm32-freestanding", "-O2", "-std=gnu99", "-w", "-nostdlib", "-fno-builtin", "-Wl,--no-entry", "-Wl,--export-dynamic", `-DFELUCCA_ID="${id}"`, "-o", P(out), P("tests/ota_dev.c")]); return readFileSync(P(out)); };
const raw = new Uint8Array(readFileSync(process.argv[2])), image = logicalImage(raw), product = productOf(raw), oldRaw = new Uint8Array(readFileSync(process.argv[3] || P("axo-2.1.fwsc")));
const OLD = "FM-1_015", mods = { old: cc(OLD, "build/ota/old.wasm"), new: cc(product, "build/ota/new.wasm"), loader: cc("ota-FM-1_900", "build/ota/loader.wasm") };
const want = image.slice(0x400, 0x400 + 0x93000), start = new Uint8Array(1 << 20).fill(255); start.set(logicalImage(oldRaw).slice(0x400, 0x400 + 0x93000));
for (let i = 0; i < 0x4000; i++) if (i > 0x3f00) start[i] = i * 7;                       // (something of the unit's own in the boot area)
for (let i = 0x93000; i < 0x100000; i++) if (i < 0xE0000 || i >= 0xE5000) start[i] = i * 31 >> 3;   // the user's data
const SPEED = 25, TIMING = { start: 40, reply: 0, poll: 40, hs: 120, loader: 60, reboot: 60, retry: 30, idleCheck: 700, idleWrite: 7000, waitLoader: 3000, waitReboot: 3000, resend: 240, quiet: 700, reconnect: 3000, gap: 100, resumes: 3 };
let fails = 0; const check = (ok, what) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
class Device {
  constructor(o) {
    this.inputs = new Map(); this.outputs = new Map(); this.roles = []; this.bad = []; this.ring = new SharedArrayBuffer(16 + (1 << 16)); this.r = new Int32Array(this.ring, 0, 4); this.b = new Uint8Array(this.ring, 16);
    this.w = new Worker(new URL("ota_dev_worker.mjs", import.meta.url), { workerData: { ring: this.ring, flash: start.slice(), want, speed: SPEED, ...mods, newId: product, oldId: OLD, ...o } });
    this.w.on("error", (e) => this.bad.push(String(e))); this.up = new Promise((ok) => { this.ok = ok; });
    this.w.on("message", (m) => {
      if (m.bad) this.bad.push(m.bad);
      if (m.off) { this.writes = m.writes; for (const p of [this.input, this.output]) if (p) p.state = "disconnected"; this.inputs.clear(); this.outputs.clear(); }
      if (m.dead) { this.dead = true; this.flash = m.flash; this.ok(); }
      if (m.on) { const name = m.on === "loader" ? "Felucca Update" : "AXO-1 FM-1"; this.roles.push(m.id); this.flash = m.flash; this.gen = m.gen;
        this.input = { name, state: "connected", open: async () => {}, onmidimessage: null }; this.output = { name, state: "connected", open: async () => {}, send: (d) => { if (this.output.state !== "connected") throw new Error("gone"); this.put(d); } };
        this.inputs.set(m.gen, this.input); this.outputs.set(m.gen, this.output); this.ok(); }
      if (m.tx && this.input && this.input.onmidimessage && m.gen === this.gen) this.input.onmidimessage({ data: m.tx });
    });
  }
  put(d) { let w = Atomics.load(this.r, 0); const n = d.length, B = this.b; for (const v of [n & 255, n >> 8, ...d]) B[w++ % B.length] = v; Atomics.store(this.r, 0, w); Atomics.notify(this.r, 0); }
}
async function go(what, o, expect = {}) {
  const dev = new Device(o); await dev.up; const up = new Updater(dev, null, { timing: TIMING }), t = Date.now(); let rc, steps = new Set();
  const step = (k) => steps.add(k);
  try { rc = o.midiMode ? await up.resume(image, product, step) : await up.install(image, product, step); } catch (e) { rc = e.code + ": " + e.message; }
  if (expect.again) { const first = rc; for (let i = 0; i < 100 && !dev.inputs.size; i++) await new Promise((r) => setTimeout(r, 20)); if (!/^lost/.test(first)) dev.bad.push(`the cut said ${first}`); if (dev.roles.at(-1)?.startsWith("ota-")) rc = await up.resume(image, product, step).catch((e) => e.code); else rc = await up.install(image, product, step).catch((e) => e.code); }
  const f = dev.flash, eq = (a, b, x) => { for (let i = a; i < b; i++) if (f[i] !== x[i]) return false; return true; };
  const app = eq(0x4000, 0x93000, want), head = eq(0, 0x4000, start), user = eq(0x93000, 0xE0000, start) && eq(0xE5000, 0x100000, start);
  check(rc === product && app && head && user && !dev.dead && !dev.bad.length, `${what}  [${dev.roles.join(" > ")}; ${dev.writes} flash writes; ${((Date.now() - t) / 1000).toFixed(1)} s]` + (rc === product && app && head && user && !dev.bad.length ? "" : `  -> ${rc} app ${app} boot ${head} data ${user} ${dev.bad}\n${up.logText().split("\n").filter((l) => !/req #/.test(l)).join("\n")}`));
  await dev.w.terminate(); return dev.writes;
}
console.log(`${product}, ${raw.length} B`);
const n = await go("from another firmware to AXO-1", {}), all = [
  ["m-bootloader's MIDI MODE, or an install cut off before: straight to the write", { midiMode: true }],
  ["three answers lost on the way", { lose: [5, 300, 900] }],
  ["the power cut in step 1: the old firmware still there, then installed again", { cut: [10] }, { again: true }],
  ...[0.05, 0.3, 0.62, 0.97].map((f) => [`the power cut at ${(f * 100).toFixed(0)}% of the writes`, { cut: [Math.round(n * f)] }]),
  ["the power cut twice in one install", { cut: [Math.round(n * .2), Math.round(n * .5)] }],
  ["the power cut on the very last pages", { cut: [n - 7] }],
  ["in MIDI MODE, answers lost near the end", { midiMode: true, lose: [1100, 1180] }]];
await Promise.all([0, 1, 2, 3].map(async () => { while (all.length) await go(...all.shift()); }));
console.log(fails ? `FAILED (${fails})` : "real update code: passed"); process.exit(fails ? 1 : 0);
