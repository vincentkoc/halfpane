![Halfpane on a color screen, an e-paper panel and a small weather display](docs/banner.png)

# Halfpane

An interface kit for e-paper, OLED and TFT screens. You say what to show. Halfpane works out how much detail fits, which pixels changed, and when an e-paper panel should refresh.

The core is one C99 file with no dependencies, no heap and no floats. Rust, Go, TinyGo and MicroPython use the same core.

## Install

| For | How |
|---|---|
| Arduino IDE | Search for **Halfpane** in the Library Manager |
| PlatformIO | Add `vincentkoc/Halfpane` to `lib_deps` |
| ESP-IDF | `idf.py add-dependency "vincentkoc/halfpane"` |
| Rust | `cargo add halfpane` |
| Go and TinyGo | `go get github.com/vincentkoc/halfpane/go@latest` |
| MicroPython | [Install the file for your board](docs/releasing.md#micropython) |
| Plain C | Download the ZIP from the [latest release](https://github.com/vincentkoc/halfpane/releases/latest) |

## A first screen

```c
#include "halfpane_icons.h"

static hp_ui ui;
static hp_panel panel;
static uint32_t memory[512];
static uint8_t strip[128 * 8 / 8];
static int32_t target = 21;

static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  /* send len bytes to the rectangle r on your screen */
}

void setup(void) {
  panel = hp_panel_oled_128x64();
  panel.flush = flush;
  hp_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip);
  hp_font(&ui, hp_icons, HP_ICONS_SIZE);
}

void draw(uint32_t now_ms, int32_t battery) {
  hp_begin(&ui, now_ms);
  hp_rows(&ui, 2, NULL);
  hp_meter(&ui, HP_ICON_BATTERY_2 " BATTERY", battery, 0, 100, NULL);
  if (hp_fader(&ui, "TARGET", &target, 10, 30, NULL) == HP_COMMITTED) {
    /* the user has finished, so save it */
  }
  hp_done(&ui);
  hp_end(&ui);
}
```

Call `draw` as often as you like. It returns quickly when nothing changed. `hp_wake_ms` tells you how long you can sleep.

![Speed and altitude tapes, an artificial horizon and a compass](docs/flight.png)

![A keyboard with drum pads, a level gauge and a loop range](docs/keys.png)

Pictures are dithered for the panel, using the colors it really has. This is one photo on a color screen, black and white e-paper, four-color e-paper and six-color e-paper:

![The same landscape on four kinds of screen](docs/pictures.png)

A radio waterfall, a boat's track, the on-screen keyboard and a Wi-Fi setup screen, each at 240×240:

![A waterfall with a callout, a trail on a chart, a keyboard and a Wi-Fi setup screen](docs/radio.png)

Forty cards for a 48×64 screen, where each dot is on or off. They are all in [`examples/pocket.h`](examples/pocket.h):

![Meters, dials, curves, small drawings and a QR code on forty tiny screens](docs/pocket.png)

The [guide](docs/guide.md) covers layout, e-paper, input, color, pictures, icons and other languages.

## Widgets

| Kind | Widgets |
|---|---|
| Numbers | Value, Meter, Gauge, Needle, Scale, Change, Count, Time |
| Graphs | Spark, Bars, Levels, Curve, Wave, Scope, Waterfall, Trail, Callout, Timeline, Keys |
| Flight | Horizon, Tape, Compass |
| Text and pictures | Title, Plate, Label, Status, Notice, Table, Log, Icon, Drawing, Image, QR code, Knob hints, Lamp |
| Controls | Fader, Knob, Balance, Ruler, Stepper, Range, XY pad, Pads, List, Select, Input, Steps, Switch, Press |
| Layout | Rows, Columns, Auto, Group |

Every control works by touch, keys, an encoder or a single button. Your program can [read out what is on the screen](docs/guide.md#speech-and-screen-readers), and the layout can run [from right to left](docs/guide.md#right-to-left).

## What has been tested

| Where | Result |
|---|---|
| ESP32-S3, 240×240 ST7789 color screen | Runs. 28 test screens match the desktop build pixel for pixel |
| ESP-IDF 5.4.2 | All three examples build |
| Rust, Go, MicroPython (desktop build), WebAssembly | Same pixels as C |
| Adafruit MagTag, the version before 2025, with a 296×128 e-paper screen | Runs. 8 pages match the desktop build pixel for pixel. A full refresh takes 2.8 seconds, a part of the screen 0.6 |
| Seeed XIAO 7.5" ePaper Panel, ESP32-C3, 800×480 | Runs, from Go with TinyGo. A full refresh takes 3.8 seconds, a part of the screen 0.9 |
| Other e-paper panels | Simulator only |
| Arduino Mega 2560 | 224 test screens match the desktop build on a simulated chip. Two of the three sketches fit and build |
| Raspberry Pi Pico | All three Arduino sketches build, and so does the TinyGo test. Not yet run on a board |
| MicroPython native module | Builds for the ESP32-S3. The x86-64 version gives the same pixels as C. Not yet run on a board |
| TinyGo 0.45 | Same pixels as C on a Mac and on an ESP32-C3 board. Builds for the Pico and ESP32-S3 |

On that ESP32-S3 board, drawing and sending the whole screen takes 14 to 17 ms with smooth letters, depending on the screen. A photo that fills the screen takes 39 ms. Changing one value takes about 2 ms. The example draws one strip [while it sends the one before](docs/guide.md#send-while-drawing). It runs at 240 MHz and is compiled with `-O2`. A weather screen uses 584 bytes of the memory block.

### Size

A program carries only the parts it uses. These are whole programs for a Cortex-M0+, without fonts and without the compiler's division routines:

| Program | clang 22 `-Os` | `-Oz` |
|---|---|---|
| Text only | 10,502 | 10,266 |
| One picture | 14,588 | 14,336 |
| Meter, fader and switch | 17,048 | 16,684 |
| Eight widgets | 20,592 | 20,192 |
| Everything | 61,825 | 60,488 |

On an ESP32-S3, everything takes 63,148 bytes with gcc 14.2 `-Os`. The icon font adds 2,374 bytes, the smooth letters 14,174 and all 14 drawings 4,960. The six certification marks take 1,072.

This needs `-ffunction-sections` and `--gc-sections`, which Arduino, ESP-IDF and Cargo already use. To save about 1,300 bytes more, [build for one kind of screen](docs/guide.md#make-it-smaller). The target is 24,576 bytes for the eight-widget program, and `tools/size.sh` checks it.

## Examples

- [`examples/magtag`](examples/magtag): the Adafruit MagTag from before 2025, with its four buttons. Newer ones have a different display chip
- [`examples/xiao-epaper`](examples/xiao-epaper): Seeed's XIAO 7.5" ePaper Panel, in Go. Run `tinygo flash -target=xiao-esp32c3 ./examples/xiao-epaper`
- [`examples/esp32-lcd154`](examples/esp32-lcd154): ESP32-S3 with a 1.54-inch color screen, three buttons and a battery
- [`examples/idf`](examples/idf): the smallest ESP-IDF project
- [`examples/OledSynth`](examples/OledSynth), [`EpaperPower`](examples/EpaperPower), [`TftRoom`](examples/TftRoom): Arduino sketches. `TftRoom` needs more memory than a Mega has
- [`site`](site): the website. To see it, run `python3 -m http.server -d site`

## Tests

```sh
tools/check.sh
tools/sketches.sh
tools/avr.sh
tools/speed.sh
```

`tools/sketches.sh` runs the Arduino sketches on your computer. `tools/avr.sh` needs `avr-gcc`, and compares a simulated Mega with your computer. `tools/speed.sh` draws the example pages with your last commit and with your changes, and compares pixels and time.

## Safety

Halfpane is not certified for anything. Don't use it where a wrong, late or missing reading could hurt someone, such as in aircraft, vehicles, medical devices or alarms. The flight and health widgets are for simulators, models and hobby projects.

To report a security problem, see [SECURITY.md](SECURITY.md).

## Licence

MIT. Chinese, Japanese and Korean glyphs come from [Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font) under the [SIL Open Font License](fonts/OFL.txt). On the website, Cyrillic in the demo screens comes from [Misaki Gothic](https://littlelimit.net/misaki.htm), which is free to use, change and share, and the sample photo is image 23 of the Kodak Lossless True Color Image Suite, released for unrestricted use. The smooth letters come from [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) under the [same licence](fonts/OFL-JetBrainsMono.txt).

If your product uses the smooth letters or the Chinese, Japanese or Korean glyphs, include their licence text with it, for example in the manual or on an about page. The same goes for the MIT licence.

QR Code is a registered trademark of DENSO WAVE INCORPORATED. Certification marks belong to their owners.
