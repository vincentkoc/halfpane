#!/bin/bash
set -u
cd "$(dirname "$0")/.."
logs=build/everything
rm -rf "$logs" && mkdir -p "$logs"
pids=()
names=()

run() {
  names+=("$1")
  "$1" >"$logs/$1" 2>&1 &
  pids+=($!)
}

core() { tools/check.sh; }
sketches() { tools/sketches.sh; }
rust() { cargo fmt --check && cargo clippy --all-targets --all-features -- -D warnings && cargo test --all-features && cargo package --locked; }
go_module() { go vet ./go/... && go test ./go/... && test "$(go run ./go/parity)" = "$(cat test/parity.txt)"; }
tinygo_module() { test "$(tinygo run ./go/parity)" = "$(cat test/parity.txt)" && tinygo build -target=xiao-esp32c3 -o build/xiao.elf ./examples/xiao-epaper; }
website() { node tools/site.mjs --check && node test/web.mjs site/halfpane.wasm; }
versions() { tools/version.py && tools/keywords.py && git diff --exit-code keywords.txt; }
mega() { tools/avr.sh; }
micropython() {
  make -C "$MPY_DIR/ports/unix" -j4 BUILD=build-hp MICROPY_PY_SSL=0 MICROPY_PY_FFI=0 MICROPY_PY_BTREE=0 \
    MICROPY_PY_BLUETOOTH=0 FROZEN_MANIFEST= USER_C_MODULES="$PWD" CFLAGS_EXTRA=-Wno-error=gnu-folding-constant &&
    MICROPYPATH=mpy "$MPY_DIR/ports/unix/build-hp/micropython" mpy/test_parity.py
}

run core
run sketches
run rust
run go_module
run website
run versions
skipped=()
if command -v tinygo >/dev/null; then run tinygo_module; else skipped+=("tinygo_module: tinygo is not installed"); fi
if [ -n "${AVR:-}" ] || command -v avr-gcc >/dev/null; then run mega; else skipped+=("mega: avr-gcc is not installed"); fi
if [ -n "${MPY_DIR:-}" ]; then run micropython; else skipped+=("micropython: set MPY_DIR to a MicroPython 1.26 folder"); fi

status=0
for i in "${!pids[@]}"; do
  if wait "${pids[$i]}"; then
    echo "ok ${names[$i]}"
  else
    echo "FAIL ${names[$i]}: see $logs/${names[$i]}"
    status=1
  fi
done
for s in ${skipped[@]+"${skipped[@]}"}; do
  echo "SKIPPED $s"
  [ -n "${ALL:-}" ] && status=1
done
exit $status
