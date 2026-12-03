#!/usr/bin/env bash
# Builds the C++ game core into web/public/skyletters.wasm using plain clang
# (no Emscripten). Needs clang with the wasm32 target and wasm-ld (lld).
#
# The .wasm is committed to git, so Vercel only has to build the React app.
set -euo pipefail
cd "$(dirname "$0")"

ROOT=..
OUT=public/skyletters.wasm
mkdir -p public

clang++ --target=wasm32 -O2 -std=c++17 \
  -ffreestanding -nostdlib -nostdlibinc -isystem wasm/shim \
  -fno-exceptions -fno-rtti -fno-threadsafe-statics \
  -Wall -Wno-unused-function \
  -Wl,--no-entry -Wl,--export=__wasm_call_ctors -Wl,-z,stack-size=262144 -Wl,--strip-all \
  -o "$OUT" \
  wasm/bridge.cpp wasm/libc.cpp \
  $ROOT/src/core/*.cpp $ROOT/src/game/*.cpp

echo "built $OUT ($(stat -c %s "$OUT") bytes)"
