#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
cc=${CC:-cc} avr=${AVR:-avr-}
mkdir -p build/avr
sources=(test/avr/scenes.c src/halfpane.c src/halfpane_art.c src/halfpane_icons.c src/halfpane_smooth.c)
"$cc" -std=c99 -O2 test/avr/sim.c -o build/avr/sim
"$cc" -std=c99 -O2 -Isrc "${sources[@]}" -o build/avr/host
"${avr}gcc" -mmcu=atmega2560 -std=c99 -Os -Isrc -ffunction-sections -fdata-sections -Wl,--gc-sections \
  -Wl,--defsym=__DATA_REGION_LENGTH__=0xfe00 -Wl,--defsym=__stack=0xffff "${sources[@]}" -o build/avr/scenes.elf
"${avr}objcopy" -O binary build/avr/scenes.elf build/avr/scenes.bin
jobs=()
for shape in 2 5 4 3 1 0 6 7; do for part in 0 1 2 3; do jobs+=($((part * 16 + shape))); done; done
printf '%s\n' "${jobs[@]}" | xargs -P 8 -I{} sh -c 'build/avr/host {} > build/avr/want-{}.txt; build/avr/sim build/avr/scenes.bin {} > build/avr/got-{}.txt'
for job in "${jobs[@]}"; do cat "build/avr/want-$job.txt"; done | sort > build/avr/want.txt
for job in "${jobs[@]}"; do cat "build/avr/got-$job.txt"; done | sort > build/avr/got.txt
! awk '$3 > "03"' build/avr/want.txt | grep . || { echo "these screens report an error"; exit 1; }
diff build/avr/want.txt build/avr/got.txt > build/avr/diff.txt || { echo "$(grep -c '^<' build/avr/diff.txt) of $(wc -l < build/avr/want.txt) screens differ"; head -20 build/avr/diff.txt; exit 1; }
echo "ok $(wc -l < build/avr/want.txt | tr -d ' ') screens match on a simulated ATmega2560"
