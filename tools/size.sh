#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
cc=${1:-arm-none-eabi-gcc} size=${2:-arm-none-eabi-size} limit=${3:-24576}
mkdir -p build
"$cc" -mcpu=cortex-m0plus -mthumb -Os -std=c99 -ffreestanding -c src/bistable.c -o build/size.o
"$size" build/size.o
used=$("$size" build/size.o | awk 'NR==2 {print $1 + $2}')
echo "$used of $limit bytes"
test "$used" -le "$limit"
