#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# clang for wasm: the zig from ZIG, or the one on PATH
exec "${ZIG:-zig}" "$@"
