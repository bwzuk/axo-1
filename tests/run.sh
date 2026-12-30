#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# tests/run.sh [MINUTES] [SEEDS]: the monkey, several at once. ZIG: the zig binary
# tests/run.sh nest [SECONDS]: writing tunes under interruption (tests/nest.c), all worlds at once
# tests/run.sh store: saved tunes where another firmware has saved, and with the power cut (tests/store.c)
cd "$(dirname "$0")/.."; mkdir -p build/host
if [ "$1" = store ]; then
    "${ZIG:-zig}" cc -w -std=gnu99 -O2 -fsanitize=undefined -fno-sanitize=shift -Ifirmware/src -o build/host/store.exe tests/store.c || exit 1
    build/host/store.exe; exit
fi
if [ "$1" = nest ]; then
    "${ZIG:-zig}" cc -w -std=gnu99 -O2 -fsanitize=undefined -fno-sanitize=shift -DEN_HOST -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen -o build/host/nest.exe tests/nest.c || exit 1
    for w in 0 1 2 3 4 5; do (a=$(build/host/nest.exe $w "${2:-60}" p); b=$(build/host/nest.exe $w "${2:-60}" w); [ "${a%% *}" = "${b%% *}" ] && echo "ok   ${b#* }" || echo "FAIL the sound changed: $a | $b") & done; wait; exit
fi
"${ZIG:-zig}" cc -w -std=gnu99 -O1 -g -fsanitize=undefined -fno-sanitize=shift -DEN_HOST -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen -o build/host/monkey.exe tests/monkey.c firmware/src/dsp/axo.c || exit 1
for s in ${2:-1 2 3 4 5 6 7 8}; do build/host/monkey.exe "$s" "${1:-10}" 2>&1 | head -14 & done; wait
