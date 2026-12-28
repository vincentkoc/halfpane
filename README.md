# Bistable

An interface kit for e-paper, OLED and TFT screens. You say what to show. Bistable works out how much detail fits, which pixels changed, and when an e-paper panel should refresh.

![A console with faders, meters, a scope and a step sequencer](docs/console.png)

The core is one C99 file with no dependencies, no heap and no floats. Rust, Go, TinyGo and MicroPython use the same core.

## A first screen

```c
#include "bistable_icons.h"

static bi_ui ui;
static bi_panel panel;
static uint32_t memory[512];
static uint8_t strip[128 * 8 / 8];
static int32_t target = 21;

static void flush(void *user, const bi_rect *r, const uint8_t *px, size_t len, int plane) {
  /* send len bytes to the rectangle r on your screen */
}

void setup(void) {
  panel = bi_panel_oled_128x64();
  panel.flush = flush;
  bi_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip);
  bi_font(&ui, bi_icons, BI_ICONS_SIZE);
}

void draw(uint32_t now_ms, int32_t battery) {
  bi_begin(&ui, now_ms);
  bi_rows(&ui, 2, NULL);
  bi_meter(&ui, BI_ICON_BATTERY_2 " BATTERY", battery, 0, 100, NULL);
  if (bi_fader(&ui, "TARGET", &target, 10, 30, NULL) == BI_COMMITTED) {
    /* the user has finished, so save it */
  }
  bi_done(&ui);
  bi_end(&ui);
}
```

Call `draw` as often as you like. It returns quickly when nothing changed. `bi_wake_ms` tells you how long you can sleep.

The [guide](docs/guide.md) covers layout, e-paper, input, color, icons and other languages.

## Widgets

| Readouts | Controls | Layout |
|---|---|---|
| Label, Title, Value, Meter, Scale, Spark, Lamp, Scope, Timeline, Icon, Status | Press, Switch, Select, Fader, Knob, Stepper, Pad, Steps | Rows, Columns, Auto, Group |

Every control works by touch, keys, an encoder or a single button.

## What has been tested

| Where | Result |
|---|---|
| ESP32-S3, 240×240 ST7789 color screen | Runs. Eight test screens match the desktop build pixel for pixel |
| ESP-IDF 5.4.2 | Both examples build |
| Rust, Go, MicroPython (desktop build), WebAssembly | Same pixels as C |
| E-paper panels | Simulator only |
| Arduino sketches, TinyGo, MicroPython native modules | Written, not yet built |

On that ESP32-S3 board, drawing and sending the whole screen takes about 20 ms. Changing one value takes about 2 ms. A weather screen uses 584 bytes of the memory block.

### Size

The core with every widget, without the icon font:

| Chip | Compiler | Bytes |
|---|---|---|
| ESP32-S3 | gcc 14.2 `-Os` | 23,046 |
| Cortex-M0+ | clang 22 `-Oz` | 25,525 |
| Cortex-M0+ | clang 22 `-Os` | 27,857 |

The target is 24,576 bytes on Cortex-M0+, so this is still too big there. Unused widgets are left out if you compile with `-ffunction-sections` and link with `--gc-sections`. The icon font adds 1,782 bytes.

## Examples

- [`examples/esp32-lcd154`](examples/esp32-lcd154): ESP32-S3 with a 1.54-inch color screen, three buttons and a battery
- [`examples/idf`](examples/idf): the smallest ESP-IDF project
- [`examples/OledSynth`](examples/OledSynth), [`EpaperPower`](examples/EpaperPower), [`TftRoom`](examples/TftRoom): Arduino sketches
- [`site`](site): the website. Run `tools/wasm.sh`, then `python3 -m http.server -d site`

## Tests

```sh
tools/check.sh
```

## Licence

MIT. Chinese, Japanese and Korean glyphs come from [Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font) under the [SIL Open Font License](fonts/OFL.txt).
