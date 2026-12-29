#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
cc=${CC:-cc} cxx=${CXX:-c++}
mkdir -p build
"$cc" -std=c99 -O1 -g -fsanitize=address,undefined -c src/halfpane.c -o build/sketch_core.o
for name in OledSynth TftRoom EpaperPower; do
  "$cxx" -std=c++11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc -Itest/arduino \
    "-DSKETCH=\"examples/$name/$name.ino\"" "-DDRIVE=\"$name.h\"" -I. -c test/arduino/run.cpp -o "build/$name.o"
  "$cxx" -fsanitize=address,undefined "build/$name.o" build/sketch_core.o -o "build/$name"
  "build/$name"
done
