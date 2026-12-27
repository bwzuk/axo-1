// SPDX-License-Identifier: GPL-3.0-only
// The website, in docs/ (GitHub Pages: branch main, folder /docs): the playable FM-1 as its front page, the installer,
// and the firmware they install.   [AXO_REPO=owner/name] node tools/build_site.mjs 2.2.1   (after tools/build.py --release and tools/build_web.sh)
import { copyFileSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from "node:fs"; import { createHash } from "node:crypto";
import { productOf } from "../web/fm1pkg.js"; import { pics, s as page } from "./build_page.mjs";
const REPO = process.env.AXO_REPO || "";   // owner/name, for the source link anywhere but on <owner>.github.io/<name>/, where the page works it out
const at = (p) => new URL("../" + p, import.meta.url), version = process.argv[2], file = `axo-${version}.fwsc`, raw = readFileSync(at("build/" + file));
const STATUS = readFileSync(at("web/status.txt"), "utf8").trim();      // one honest sentence on how far it has been tried
const meta = { version, file, product: productOf(raw), sha256: createHash("sha256").update(raw).digest("hex") };
for (const d of ["docs/install", "docs/firmware", "docs/fonts"]) mkdirSync(at(d), { recursive: true });
for (const f of readdirSync(at("docs/firmware"))) if (/^axo-.*\.fwsc$/.test(f)) rmSync(at("docs/firmware/" + f));    // (older ones are in the releases)
writeFileSync(at("docs/firmware/" + file), raw); writeFileSync(at("docs/.nojekyll"), "");
for (const f of ["fm1ota.js", "fm1pkg.js"]) copyFileSync(at("web/" + f), at("docs/" + f));
const F = [["Medium", 500], ["SemiBold", 600], ["Bold", 700]]; for (const [n] of F) copyFileSync(at(`assets/fonts/BarlowSemiCondensed-${n}.ttf`), at(`docs/fonts/BarlowSemiCondensed-${n}.ttf`)); copyFileSync(at("assets/fonts/Barlow-OFL.txt"), at("docs/fonts/Barlow-OFL.txt"));
const face = (dir, fam) => F.map(([n, w]) => `@font-face{font-family:"${fam}";font-weight:${w === 500 ? "400 500" : w};font-display:swap;src:url(${dir}fonts/BarlowSemiCondensed-${n}.ttf)}`).join("");
const png = Buffer.from(pics[0].split(",")[1], "base64"); writeFileSync(at("docs/card.png"), png); copyFileSync(at("web/hub.png"), at("docs/hub.png"));   // (hub.png: the same, twice the size, for thefirmwarehub.com)
// the front page
const about = "An axolotl plays dub, techno, psy-trance, drum & bass, electro and ambient that it makes up as it goes. Free firmware for the M-VAVE FM-1: play it here, install it from here.";
const head = `<meta name="description" content="${about}"><meta property="og:title" content="AXO-1 for the FM-1"><meta property="og:description" content="${about}"><link rel="icon" href="card.png">
<style>${face("", "Barlow Condensed")}${face("", "Barlow")}.site{display:flex;flex-wrap:wrap;gap:8px 20px;align-items:center;margin-left:auto;font-weight:600}.cta{display:inline-block;padding:10px 24px;border-radius:99px;background:var(--hot);color:#0a1214;font-weight:700;text-decoration:none}@media(max-width:680px){header .site{margin-left:0;width:100%}}.get p{margin:12px 0 20px;color:var(--soft)}</style>`;
const src = (t) => `<a class="src" href="./" hidden>${t}</a>`;
const link = (h) => REPO ? h.replace(/<a class="src" href="[^"]*" hidden>/g, `<a class="src" href="https://github.com/${REPO}">`) : h;
const front = page.replace(/<meta name="claude:search"[^>]*>\n?/, "").replace(/<link rel="(?:preconnect|stylesheet)"[^>]*>\n?/g, "")
  .replace("<!--HEAD-->", () => head).replace("<!--NAV-->", () => `<nav class="site" aria-label="Site">${src("Source code")}<a class="cta" href="install/">Install it on your FM-1</a></nav>`)
  .replace("<!--INSTALL-->", () => `<div class="band get"><div class="in"><h2>Put it on your FM-1</h2><p>From this browser, over the USB cable, in about two minutes. ${STATUS}</p><div class="site" style="margin:0"><a class="cta" href="install/">Install AXO-1 ${version}</a><a href="firmware/${file}" download>Download the file</a>${src("Source code")}</div></div></div>
<script>{const m=/^([\\w-]+)\\.github\\.io$/.exec(location.hostname),r=location.pathname.split("/")[1];if(m&&r)for(const a of document.querySelectorAll(".src")){a.href="https://github.com/"+m[1]+"/"+r;a.hidden=false}}</script>`);
writeFileSync(at("docs/index.html"), link(front));
const inst = readFileSync(at("web/install.html"), "utf8").replace("/*FONTS*/", () => face("../", "Barlow Condensed")).replace("/*META*/{}", () => JSON.stringify(meta)).replaceAll("%VERSION%", version).replaceAll("%FILE%", file).replaceAll("%PIC%", "../card.png").replaceAll("%STATUS%", () => STATUS);
writeFileSync(at("docs/install/index.html"), link(inst).replace("<style>", '<link rel="icon" href="../card.png">\n<style>'));
for (const [n, t] of [["docs/index.html", front], ["docs/install/index.html", inst]]) { const left = t.match(/<!--(?:NAV|HEAD|INSTALL)-->|%[A-Z]+%|\/\*(?:META|FONTS|CORE|DATA)\*\/\s*\{\s*\}/); if (left) throw new Error(`${n}: ${left[0]} left over`); }
// nothing of the computer it was built on may get out: not in the pages, nor inside the program or the package (their debug details name folders)
for (const [n, b] of [["the player", readFileSync(at("build/web/axo.wasm"))], [file, raw], ["the front page", Buffer.from(front)], ["the install page", Buffer.from(inst)]])
  for (const w of ["/Users/", "\\Users\\", "/home/", "AppData"]) if (b.includes(w)) throw new Error(`${n} holds a folder's name from this computer (${w})`);
console.log("docs/", meta);
