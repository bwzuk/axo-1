#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# the engine alone (build/host/engine.wasm), for tools/listen.mjs and the tests. ZIG: the zig binary
# build_host.sh pick: the one tools/pick.mjs searches with (build/host/pick.wasm: a tune's number is its seed)
set -e
cd "$(dirname "$0")/.."; mkdir -p build/host
D="-DAX_LOG"; O=engine; [ "$1" = pick ] && D="-DAX_LOG -DAX_PICKING" && O=pick
"${ZIG:-zig}" cc -target wasm32-freestanding -mcpu=generic+bulk_memory -std=gnu99 -O2 -ffp-contract=off -Wall -Wno-unused-function -DEN_HOST $D \
  -Ifirmware/src/dsp -Ibuild/gen -nostdlib -g0 -Wl,--strip-all -Wl,--no-entry -Wl,--export-dynamic -o build/host/$O.wasm web/engine_host.c
