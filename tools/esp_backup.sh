#!/bin/bash
set -eu
out=${1:?usage: esp_backup.sh FILE [SIZE_BYTES]} total=${2:-16777216} step=1048576
cd "$(dirname "$0")/.."
work=$(mktemp -d "$(dirname "$out")/.blocks.XXXXXX")
trap 'rm -rf "$work"' EXIT
umask 077
for ((at = 0; at < total; at += step)); do
  block=$work/$(printf '%08x' "$at") done=
  for baud in 921600 460800 230400 115200; do
    if uv run -q tools/esp.py --baud "$baud" --after no-reset read-flash "$at" "$step" "$block" > "$work/log" 2>&1 &&
      [ "$(wc -c < "$block")" -eq "$step" ]; then done=1 && break; fi
  done
  [ -n "$done" ] || { tail -3 "$work/log"; echo "could not read block at $at"; exit 1; }
done
cat "$work"/0* > "$out"
uv run -q tools/esp.py --after no-reset verify-flash 0 "$out"
shasum -a 256 "$out" | tee "$out.sha256"
