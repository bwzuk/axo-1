// SPDX-License-Identifier: GPL-3.0-only
// The listening test as one file: node tools/build_listen.mjs (after tools/build_host.sh) -> AXO-1-listening-test-2.html
import { readFileSync, writeFileSync } from "node:fs";
const at = (p) => new URL("../" + p, import.meta.url), b = (p) => readFileSync(at(p)).toString("base64");
writeFileSync(at("AXO-1-listening-test-2.html"), readFileSync(at("web/listen.html"), "utf8").replace('/*DATA*/{ old: "", now: "" }', () => JSON.stringify({ old: b("archive/1.1/engine.wasm"), now: b("build/host/engine.wasm") })));
