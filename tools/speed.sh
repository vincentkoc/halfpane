#!/bin/bash
# Draws the example pages with an older commit and with the working tree, and compares pixels and time.
# Fails when the working tree is more than 15% slower. Usage: tools/speed.sh [commit]
set -eu
cd "$(dirname "$0")/.."
cc=${CC:-cc} nm=${NM:-nm} old=$(git rev-parse --short "${1:-HEAD}") out=build/speed
mkdir -p "$out/$old" "$out/new"
git archive "$old" src | tar -x -C "$out/$old"
build() {
  local src=$1 tag=$2 dir=$3 f
  for f in halfpane halfpane_art halfpane_icons halfpane_smooth; do "$cc" -std=c99 -I"$src" -c "$src/$f.c" -o "$dir/$f.o"; done
  "$nm" -g "$dir"/halfpane*.o | awk 'NF == 3 && $2 != "U" { sub(/^_/, "", $3); print $3 }' | sort -u |
    sed "s/.*/#define & ${tag}_&/" >"$dir/names.h"
  "$cc" -std=c99 -O2 -I"$src" -Itest -include "$dir/names.h" -DCORE="speed_$tag" -c test/speed_core.c -o "$dir/core.o"
}
build "$out/$old/src" old "$out/$old" &
one=$!
build src new "$out/new" &
two=$!
wait "$one"
wait "$two"
"$cc" -std=gnu99 -O2 -Wall -Wextra -Itest test/speed.c "$out/$old/core.o" "$out/new/core.o" -o "$out/speed"
"./$out/speed"
