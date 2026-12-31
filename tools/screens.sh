#!/bin/bash
# Builds site/screens/*.bin, the glyphs each language page needs for the words in site/screens/*.json.
# Each font also holds the demo font it stands in for, so a screen keeps to four fonts.
# Cyrillic comes from Misaki Gothic, because the 8 px Fusion font has none.
set -euo pipefail
cd "$(dirname "$0")/.."
misaki=.scratch/fonts/misaki_gothic.bdf
if [ ! -f "$misaki" ]; then
  mkdir -p .scratch/fonts
  curl -sfL -o .scratch/fonts/misaki.zip https://littlelimit.net/arc/misaki/misaki_bdf_2021-05-05.zip
  echo "a275f173cf5935890f84d3e65d05b1bf73028e4d4bf41cb3de0ef3b5ebe8e217  .scratch/fonts/misaki.zip" | sha256sum -c --quiet
  unzip -o -q -j .scratch/fonts/misaki.zip misaki_gothic.bdf -d .scratch/fonts
fi
words() { python3 -c "import json,sys;print(''.join(sorted({c for v in json.load(open('site/screens/$1.json')).values() for c in v})))"; }
demo() {
  python3 -c "import re;b=bytes(int(x,16) for x in re.findall(r'0x([0-9A-Fa-f]{2})',open('examples/demo_$1.h').read()));print(''.join(chr(b[6+2*i]<<8|b[7+2*i]) for i in range(b[4]<<8|b[5])))"
}
font() { "${PYTHON:-python3}" tools/font.py cjk "$@"; }
font --lang zh_hans --out site/screens/zh-CN.bin --text "$(demo zh)$(words zh-CN)"
font --lang ja --out site/screens/ja.bin --text "$(demo ja)$(words ja)"
font --lang ko --out site/screens/ko.bin --text "$(demo ko)$(words ko)"
font --lang ko --small-from "$misaki" --out site/screens/ru.bin --text "$(demo ko)$(words ru)"
