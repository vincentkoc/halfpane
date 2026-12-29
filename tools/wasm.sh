#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
clang=${CLANG:-clang} ld=${WASM_LD:-wasm-ld} out=${OUT:-site/bistable.wasm}
mkdir -p build "$(dirname "$out")"
for f in src/bistable.c src/bistable_art.c src/bistable_hebrew.c src/bistable_icons.c src/bistable_smooth.c site/glue.c; do
  "$clang" --target=wasm32 -std=c99 -Os -Wall -Wextra -ffreestanding -mbulk-memory -Isrc -c "$f" -o "build/$(basename "$f" .c).wasm.o"
done
"$ld" --no-entry --strip-all --gc-sections build/bistable.wasm.o build/bistable_art.wasm.o build/bistable_hebrew.wasm.o build/bistable_icons.wasm.o build/bistable_smooth.wasm.o build/glue.wasm.o -o "$out"
ls -l "$out" | awk '{print $5 " bytes"}'
