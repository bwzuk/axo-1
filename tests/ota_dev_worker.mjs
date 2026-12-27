// SPDX-License-Identifier: GPL-3.0-only
// The FM-1 of tests/ota_real.mjs in its own thread: the chip's start (which of app and loader runs), and the two of them
// (tests/ota_dev.c) waiting for messages as the real ones do, with no event loop.
import { parentPort, workerData as W } from "node:worker_threads";
const ring = new Int32Array(W.ring, 0, 4), buf = new Uint8Array(W.ring, 16), size = buf.length;   // ring: 0 written, 1 read, 2 generation
const say = (m) => parentPort.postMessage(m), t0 = performance.now(), now = () => Math.floor((performance.now() - t0) * W.speed);
const crc = (d, a, n) => { let c = 0; for (let i = a; i < a + n; i++) { c ^= d[i] << 8; for (let k = 0; k < 8; k++) c = c & 0x8000 ? (c << 1 ^ 0x1021) & 0xffff : c << 1 & 0xffff; } return c; };
const flash = new Uint8Array(W.flash); let ram = new Uint8Array(112), writes = 0, cut = W.cut ? [...W.cut] : [], lose = W.lose ? [...W.lose] : [], sent = 0;
class Cut extends Error {} class Commit extends Error {}
// would the bootloader start what is at 0x4000? (its table and app.bin's checksum, as m-bootloader 3 checks them)
function mounts() {
  const a = flash.slice(0x4000, 0x93000);
  for (let i = 0; i < a.length; i += 32) { let k = 0x980F ^ i >> 2 & 0xffff; for (let j = 0; j < 32; j++) { a[i + j] ^= k & 255; k = (k << 1 ^ (k & 0x8000 ? 0x1021 : 0)) & 0xffff; } }
  const v = new DataView(a.buffer), ok = (o) => crc(a, o + 2, 30) === v.getUint16(o, true);
  if (!ok(0) || a[12] !== 0x83 || !ok(32)) return false;
  const o = v.getUint32(36, true), n = v.getUint32(40, true); return n > 0 && o + n <= a.length && crc(a, o, n) === v.getUint16(34, true);
}
const same = () => { for (let i = 0x4000; i < 0x93000; i++) if (flash[i] !== W.want[i]) return false; return true; };
function run(which, fn) {
  const gen = Atomics.add(ring, 2, 1) + 1; Atomics.store(ring, 1, Atomics.load(ring, 0)); let mem;
  const h = {
    send: (p, n) => { sent++; if (lose[0] === sent) { lose.shift(); return; } say({ tx: new Uint8Array(mem.buffer.slice(p, p + n)), gen }); },
    poll: (p, max) => {
      const r = Atomics.load(ring, 1), w = Atomics.load(ring, 0); if (r === w) return 0;
      const at = (i) => buf[(r + i) % size], n = at(0) | at(1) << 8, d = new Uint8Array(n); for (let i = 0; i < n; i++) d[i] = at(2 + i);
      Atomics.store(ring, 1, r + 2 + n); if (n === 6 && d[1] === 0x22 && d[2] === 0x24 && d[3] === 0x35 && d[4] === 0x7f) return 1;
      if (n - 2 > max) return 0; new Uint8Array(mem.buffer).set(d.subarray(1, n - 1), p); return n;
    },
    ms: now, idle: () => { if (Atomics.load(ring, 0) === Atomics.load(ring, 1)) Atomics.wait(ring, 0, Atomics.load(ring, 0), 1); },
    wrote: (o) => { writes++; if (o < 0x4000) say({ bad: `a write into the boot area (${o.toString(16)})` }); if (cut[0] === writes) { cut.shift(); throw new Cut(); } }, commit: () => { throw new Commit(); },
  };
  const x = new WebAssembly.Instance(new WebAssembly.Module(which), { h }).exports; mem = x.memory;
  const F = new Uint8Array(mem.buffer, x.flash.value, 1 << 20), R = new Uint8Array(mem.buffer, x.ram_record.value, 112); F.set(flash); R.set(ram);
  let end = "done"; try { fn(x); } catch (e) { if (e instanceof Cut) end = "cut"; else if (e instanceof Commit) end = "commit"; else { say({ bad: String(e.stack) }); end = "cut"; } }
  flash.set(F); ram = end === "cut" ? new Uint8Array(112) : R.slice(); say({ off: 1, end, writes }); return end;
}
const nap = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
let first = W.midiMode; const probe = new WebAssembly.Instance(new WebAssembly.Module(W.old), { h: { send() {}, poll: () => 0, ms: () => 0, idle() {}, wrote() {}, commit() {} } }).exports;
for (let boots = 0; boots < 12; boots++) {
  new Uint8Array(probe.memory.buffer, probe.flash.value, 1 << 20).set(flash); new Uint8Array(probe.memory.buffer, probe.ram_record.value, 112).set(ram);
  const app = mounts(), role = first || probe.rec_ok(0) ? "loader" : app ? "app" : probe.rec_ok(1) ? "loader" : "dead"; first = false; nap(20);
  if (role === "dead") { say({ dead: 1, flash: flash.slice() }); break; }
  const isNew = same(); say({ on: role, id: role === "loader" ? "ota-FM-1_900" : isNew ? W.newId : W.oldId, flash: flash.slice(), gen: Atomics.load(ring, 2) + 1 });
  run(role === "loader" ? W.loader : isNew ? W.new : W.old, (x) => role === "loader" ? x.loader_run() : x.app_run());
}
