// SPDX-License-Identifier: GPL-3.0-only
// The website as GitHub Pages serves it (under /axo-1/), with a pretend FM-1 on a pretend Web MIDI for the install page:
//   node tests/serve_fake.mjs [port]   then /axo-1/install/?fake=ok | none | busy | other | midimode | replug | gone | stall | denied | nomidi
import { createServer } from "node:http"; import { readFileSync, existsSync, statSync } from "node:fs"; import { join, normalize } from "node:path"; import { fileURLToPath } from "node:url";
const root = fileURLToPath(new URL("../docs/", import.meta.url)), port = +(process.argv[2] || 8138), TYPE = { html: "text/html; charset=utf-8", js: "text/javascript", png: "image/png", ttf: "font/ttf", txt: "text/plain" };
const fake = (kind) => `<script type="module">
import { pack7, unpack7 } from "/axo-1/fm1ota.js"; import { productOf, logicalImage } from "/axo-1/fm1pkg.js";
const kind = ${JSON.stringify(kind)}, HS = "240,0,50,69,0,0,0,64,127,247", UPG = "240,34,36,53,127,247", io = { inputs: new Map(), outputs: new Map() }; let img, product, gen = 0, id, input, output, wait = null, q = [], served = 0, once = true;
const D = window.fakeFM1 = { bad: 0, upgrades: 0, served: 0, roles: [] };
const tx = (b) => { const i = input; setTimeout(() => i.state === "connected" && i.onmidimessage && i.onmidimessage({ data: new Uint8Array(b) }), 0); };
const off = () => { if (input) input.state = output.state = "disconnected"; io.inputs.clear(); io.outputs.clear(); gen++; };
function boot(i, name) { off(); const g = gen; id = i; D.roles.push(i); wait = null; q = [];
  input = { name, state: "connected", open: async () => { if (kind === "busy") throw new Error("in use"); }, onmidimessage: null };
  output = { name, state: "connected", open: async () => {}, send(b) { if (this.state !== "connected") throw new Error("gone"); setTimeout(() => g === gen && rx([...b]), 0); } };
  io.inputs.set("i" + g, input); io.outputs.set("o" + g, output); }
const next = () => { if (!q.length) return; const [a, n] = wait = q.shift(), u = [0, 0x59, 0x30, 0, 0, 0, 0, a & 255, a >>> 8 & 255, a >>> 16 & 255, a >>> 24 & 255, n & 255, n >> 8, 0]; let s = 0; for (let i = 6; i < 14; i++) s += u[i]; tx([0xF0, ...pack7([...u, ~s & 255]), 0xF7]); };
function rx(d) { const s = d.join();
  if (s === HS) { const t = [...id].map((c) => c.charCodeAt(0)); return tx([0xF0, ...pack7([0, 0x59, 0x11, 0, 0, 0, ...t, ...new Array(28 - t.length).fill(0)]), 0xF7]); }
  if (s === UPG) { D.upgrades++; q = []; if (id.startsWith("ota-")) { for (let a = 0; a < img.length; a += 512) q.push([a, Math.min(512, img.length - a)]); q.push([0xF0000000, 8]); } else { for (let i = 0; i < 74; i++) q.push([i * 512, 512]); q.push([0xE0000000, 8]); } return next(); }
  if (!wait) return; const u = unpack7(d.slice(1, -1)), [a, n] = wait, want = a >= 0xE0000000 ? [...new TextEncoder().encode("success"), 0] : [...img.subarray(a, a + n)];
  if (want.some((b, i) => u[14 + i] !== b)) D.bad++; wait = null; D.served++; served++;
  if (served === 600 && once) { once = false; if (kind === "replug") { off(); setTimeout(() => boot("ota-FM-1_900", "Felucca Update"), 4000); return; } if (kind === "gone") return off(); if (kind === "stall") return; }
  if (a === 0xE0000000) return setTimeout(() => boot("ota-FM-1_900", "Felucca Update"), 600); if (a === 0xF0000000) return setTimeout(() => boot(product, "AXO-1 FM-1"), 600); next(); }
if (kind === "nomidi") Object.defineProperty(navigator, "requestMIDIAccess", { value: undefined, configurable: true });
else Object.defineProperty(navigator, "requestMIDIAccess", { configurable: true, value: async () => { if (kind === "denied") throw new DOMException("denied", "NotAllowedError");
  if (!img) { const m = document.querySelector('a[href*=".fwsc"][download]'), raw = new Uint8Array(await (await fetch(m.href)).arrayBuffer()); img = logicalImage(raw); product = productOf(raw);
    if (kind !== "none") boot(kind === "midimode" ? "ota-FM-1_900" : kind === "other" ? "SMK-37 Pro_104" : "FM-1_015", "FM-1"); } return io; } });
</script>`;
createServer((q, r) => {
  const u = new URL(q.url, "http://x"); let p = normalize(decodeURIComponent(u.pathname)).replace(/\\/g, "/");
  if (!p.startsWith("/axo-1/")) { r.writeHead(302, { location: "/axo-1/" }); return r.end(); }
  let f = join(root, p.slice(7)); if (!f.startsWith(root.replace(/[\\/]$/, "")) || !existsSync(f)) { r.writeHead(404); return r.end("not found"); }
  if (statSync(f).isDirectory()) f = join(f, "index.html"); if (!existsSync(f)) { r.writeHead(404); return r.end("not found"); }
  let b = readFileSync(f); if (u.searchParams.has("fake")) b = b.toString("utf8").replace("<script type=\"module\">", () => fake(u.searchParams.get("fake")) + "\n<script type=\"module\">");
  r.writeHead(200, { "content-type": TYPE[f.split(".").pop()] || "application/octet-stream", "cache-control": "no-store" }); r.end(b);
}).listen(port, "127.0.0.1", () => console.log("http://127.0.0.1:" + port + "/axo-1/"));
