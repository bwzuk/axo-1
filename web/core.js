// SPDX-License-Identifier: GPL-3.0-only
// AXO-1's firmware (axo.wasm, from axo_web.c) as a sound source. The same class runs in the audio thread
// (registered below), on the page's own thread where a browser has no worklet, and silently before power-on.
class AxoCore {
  constructor(post) { this.post = post; this.x = null; this.at = 256; this.pics = -1; this.steps = []; this.press = []; }
  async load(m) {
    const { instance } = await WebAssembly.instantiate(m.wasm, {}), x = instance.exports;
    for (const [o, b] of Object.entries(m.store || {})) { const n = Math.min(b.length, 1024); new Uint8Array(x.memory.buffer, x.w_store(+o), n).set(b.subarray(0, n)); x.w_store_set(+o, n); }
    x.w_dice(m.dice >>> 0); x.w_master(m.master); x.w_boot(m.splash ? 1 : 0); this.x = x; this.post({ t: "ready" });
  }
  on(m) {
    if (m.t === "load") return this.load(m);
    const x = this.x; if (!x) return;
    if (m.t === "btn" || m.t === "keys") this.press.push(m); else if (m.t === "enc") x.w_enc(m.r, m.n); else if (m.t === "master") x.w_master(m.v);
    else if (m.t === "midi") x.w_midi(m.d[0], m.d[1] || 0, m.d[2] || 0);
    else if (m.t === "steps") for (let i = 0; i < m.n; i++) this.steps.push([m.r, m.d]);       // a knob turned click by click
  }
  block() {                                       // (the quickest click still lasts one look at the panel)
    const p = this.press.shift(); if (p) { if (p.t === "btn") this.x.w_btn(p.v); else this.x.w_keys(p.v); }
    const s = this.steps.shift(); if (s) this.x.w_enc(s[0], s[1]); this.x.w_block(); while (this.x.w_midi_out());
  }
  pull(L, R) {
    const x = this.x; if (!x) return;
    for (let i = 0; i < L.length;) {
      if (this.at >= 256) { this.block(); this.at = 0; }
      const n = Math.min(L.length - i, 256 - this.at), b = x.memory.buffer;
      L.set(new Float32Array(b, x.w_l() + this.at * 4, n), i); if (R) R.set(new Float32Array(b, x.w_r() + this.at * 4, n), i);
      i += n; this.at += n;
    }
    this.picture();
  }
  picture() {
    const x = this.x, p = x.w_pics(); if (p === this.pics) return; this.pics = p;
    const m = { t: "pic", px: new Uint8Array(x.memory.buffer, x.w_screen(), 115200).slice(), btn: x.w_led(0) >>> 0, keys: x.w_led(1) >>> 0, red: x.w_led(2), glow: x.w_led(3), playing: x.w_state(0), world: x.w_state(1), page: x.w_state(4) };
    const d = x.w_store_dirty() >>> 0;
    if (d) { m.store = {}; for (let o = 0; o < 18; o++) if (d >>> o & 1) m.store[o] = new Uint8Array(x.memory.buffer, x.w_store(o), x.w_store_len(o)).slice(); }
    this.post(m, [m.px.buffer]);
  }
}
if (typeof registerProcessor === "function") registerProcessor("axo", class extends AudioWorkletProcessor {
  constructor() { super(); this.c = new AxoCore((m, t) => this.port.postMessage(m, t || [])); this.port.onmessage = (e) => this.c.on(e.data); }
  process(_, [o]) { this.c.pull(o[0], o[1]); return true; }
});
