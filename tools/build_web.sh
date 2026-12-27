#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# the web preview's machine: the firmware's UI and engine as build/web/axo.wasm. ZIG: the zig binary
set -e
cd "$(dirname "$0")/.."; mkdir -p build/web
F="-target wasm32-freestanding -mcpu=generic+bulk_memory -std=gnu99 -O2 -ffp-contract=off -fno-builtin -Wall -Wno-unused-function -DEN_HOST -DEN_VERSION=\"${AXO_VERSION:-1.0}\" -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen -nostdlib -g0"
"${ZIG:-zig}" cc $F -Wl,--no-entry -Wl,--export-dynamic -Wl,--strip-all -o build/web/axo.wasm web/axo_web.c firmware/src/dsp/axo.c
ls -l build/web/axo.wasm
