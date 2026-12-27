// SPDX-License-Identifier: GPL-3.0-only
// Picked tunes and brand-new ones side by side, as one file: node tools/build_hear.mjs OUT.html (after tools/build_host.sh)
import { readFileSync, writeFileSync } from "node:fs";
const at = (p) => new URL("../" + p, import.meta.url), b = readFileSync(at("build/host/engine.wasm"));
for (const w of ["/Users/", "\\Users\\", "AppData"]) if (b.includes(w)) console.log("note: the engine's debug details name a folder of this computer (" + w + "): keep this page to yourself");
writeFileSync(at(process.argv[2]), readFileSync(at("web/hear.html"), "utf8").replace('/*DATA*/""', () => JSON.stringify(b.toString("base64"))));
