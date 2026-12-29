#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
cc=${1:-arm-none-eabi-gcc} size=${2:-arm-none-eabi-size} limit=${3:-24576}
read -ra flags <<<"${SIZE_FLAGS:--mcpu=cortex-m0plus -mthumb}"
read -ra link <<<"${SIZE_LINK:-$cc ${flags[*]} -nostartfiles -Wl,--gc-sections --specs=nosys.specs}"
common=("${flags[@]}" ${SIZE_OPT:--Os} -std=c99 -ffreestanding -ffunction-sections -fdata-sections -Isrc)
mkdir -p build
oled='-DHP_FORMATS=(1<<HP_FMT_1V) -DHP_EPAPER=0'
build() {
  local name=$1 extra=$2 body=$3
  read -ra trim <<<"$extra"
  cat >build/size_app.c <<C
#include "bistable.h"
static hp_ui ui;
static hp_panel panel;
static uint32_t memory[256];
static uint8_t strip[128];
void *memset(void *d, int v, size_t n) { volatile uint8_t *p = d; while (n--) *p++ = (uint8_t)v; return d; }
void *memcpy(void *d, const void *s, size_t n) { volatile uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }
void _start(void) {
  static int32_t v = 21, w = 30, data[8];
  static uint32_t bits;
  static bool on;
  static const char *const names[] = {"A", "B"};
  static const hp_picture picture;
  (void)v; (void)w; (void)data; (void)bits; (void)on; (void)names; (void)picture;
  panel.w = 128;
  panel.h = 64;
  panel.format = HP_FMT_1V;
  hp_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip);
  for (uint32_t t = 0;; t++) {
    hp_begin(&ui, t);
    hp_auto(&ui, 8, 40, 16);
    $body
    hp_done(&ui);
    hp_end(&ui);
  }
}
C
  "$cc" "${common[@]}" ${trim[@]+"${trim[@]}"} -c src/bistable.c -o build/size_core.o
  "$cc" "${common[@]}" -c build/size_app.c -o build/size_app.o
  "${link[@]}" build/size_core.o build/size_app.o -o build/size.elf 2>/dev/null
  used=$("$size" build/size.elf | awk 'NR==2 {print $1 + $2}')
  printf '%-34s %6d\n' "$name" "$used"
}
three='hp_meter(&ui, "A", v, 0, 100, NULL); hp_fader(&ui, "B", &v, 0, 100, NULL); hp_switch(&ui, "C", &on, NULL);'
eight="$three"' hp_value(&ui, "D", v, NULL); hp_knob(&ui, "E", &w, 0, 100, NULL); hp_spark(&ui, "F", data, 8, NULL); hp_select(&ui, "G", names, 2, &v, NULL); hp_lamp(&ui, "H", on, NULL);'
build "Text only" "" 'hp_label(&ui, "HELLO", NULL);'
build "Text only, OLED build" "$oled" 'hp_label(&ui, "HELLO", NULL);'
build "Meter, fader, switch" "" "$three"
build "Meter, fader, switch, OLED build" "$oled" "$three"
build "Eight widgets" "" "$eight"
typical=$used
build "Eight widgets, OLED build" "$oled" "$eight"
build "One picture" "" 'hp_image(&ui, NULL, &picture, NULL);'
"$cc" "${common[@]}" -c src/bistable.c -o build/size_core.o
printf '%-34s %6d\n' "Everything" "$("$size" build/size_core.o | awk 'NR==2 {print $1 + $2}')"
"$cc" "${common[@]}" -fpic -c src/bistable.c -o build/size_core.o
data=$("$size" build/size_core.o | awk 'NR==2 {print $2 + $3}')
echo "$data bytes of writable data"
echo "$typical of $limit bytes for eight widgets"
test "$typical" -le "$limit"
test "$data" -eq 0
