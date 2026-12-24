#!/usr/bin/env bash
# Compiles the plugin's engine for the web page, as docs/site/engine.wasm. Needs only Xcode's command line tools and Python.
set -euo pipefail
cd "$(dirname "$0")/../.."
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
"${CLANG:-clang++}" --target=wasm32 -std=c++17 -O3 -ffast-math -fno-finite-math-only -mbulk-memory -msign-ext -mnontrapping-fptoint -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffreestanding \
    -nostdinc -Itools/web/std -c tools/web/Engine.cpp -o "$T/engine.o"
python3 tools/web/link.py "$T/engine.o" docs/site/engine.wasm
