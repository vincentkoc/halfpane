# Guide

## Set up

Bistable needs three things from you.

1. **Memory.** A block for the screen description. 2 kB suits about ten widgets. `bi_used` tells you how much a screen took.
2. **A strip.** A buffer for at least one row of pixels. A bigger strip means fewer, larger transfers.
3. **A panel.** Its size, its pixel format and a `flush` function that sends pixels.

Start from a ready-made panel, such as `bi_panel_oled_128x64()` or `bi_panel_epd_296x128()`, or fill in `bi_panel` yourself.

| Format | Pixels |
|---|---|
| `BI_FMT_1H` | 1 bit, rows, highest bit on the left. Most e-paper |
| `BI_FMT_1V` | 1 bit, columns of eight. SSD1306 and SH1106 |
| `BI_FMT_2H` | Four greys |
| `BI_FMT_BWR` | Black and red planes |
| `BI_FMT_2I` | Four-color e-paper |
| `BI_FMT_4I` | Six-color e-paper |
| `BI_FMT_565` | RGB565, high byte first |
| `BI_FMT_IDX8` | One ink number per byte |

`zoom` draws each dot as a square of pixels. Use 2 on dense screens. RGB565 screens get soft edges at every zoom.

## Lay out a screen

```c
static const int16_t split[] = {-10, 3, 1};
bi_rows(&ui, 3, split);
```

Positive numbers share the space. Negative numbers are a fixed size in dots. `NULL` means equal shares. Close each container with `bi_done`.

`bi_auto(&ui, n, width, height)` picks a grid for `n` cells of at least that size. If they don't all fit it makes pages, and moving to a control turns to its page.

A widget shows as much as its cell allows. A meter starts as a number, then gains a bar, a label, a scale and a history as the cell grows. Set `max_parts` in `bi_opt` to hold it back.

## Take input

| Call | For |
|---|---|
| `bi_key` | Next, previous, OK and back |
| `bi_turn` | An encoder |
| `bi_button` | One button: short press to move or change, long press for OK |
| `bi_touch` | Touch and mouse |

Controls return `BI_CHANGED` while the user is adjusting and `BI_COMMITTED` when they finish. Save on `BI_COMMITTED` to spare your flash memory.

### Text

```c
static char name[24] = "KITCHEN";
if (bi_input(&ui, "NAME", name, sizeof name, NULL) == BI_COMMITTED) save(name);
```

Choosing the field opens a keyboard inside its cell. A large cell shows every key at once, a smaller one shows a single row, and the smallest changes one letter at a time. All three work with a single button. The keyboard covers printable ASCII.

If your device has a real keyboard, pass each character to `bi_type` while the field is open. Send 8 to delete and 13 to finish.

## Use e-paper

Give the panel `refresh` and `busy` functions as well as `flush`, and set `BI_BISTABLE`. Add `BI_OLD_PLANE` if your controller compares against the previous image, and `BI_FULL_ONLY` if it can't refresh part of the screen.

Bistable then decides when to refresh:

- Text and switches show at once.
- A control shows after it has been still for `settle_ms`.
- Live readings wait for `live_every_ms`.
- After `partial_limit` part refreshes, or `full_every_ms`, it runs a full refresh to clear ghosts.

The timings in the ready-made panels are starting points. Check your panel's data sheet. When `bi_end` returns `BI_IDLE` or `BI_WAITING`, sleep for `bi_wake_ms`.

## Color

Widgets use roles, not colors: paper, ink, muted, ground and four accents, `BI_A` to `BI_D`. Set `ink` in `bi_opt` to pick an accent. Screens with only black and white show accents as patterns.

Point `panel.palette` at `bi_theme_dark`, `bi_theme_light` or `bi_theme_amber`, or make your own list of eight with `BI_RGB(r, g, b)`.

## Pictures

```sh
uv run --with pillow tools/image.py photo.jpg photo.h --size 200x150
```

```c
#include "photo.h"
bi_image(&ui, NULL, &photo, NULL);
```

Bistable scales the picture to its cell and dithers it for the panel as it draws. Set `fill` in the picture to crop it to the whole cell. The pixels are read from where they are, so they can live in flash.

For the best result on e-paper, prepare the picture for that panel. It is then shown dot for dot, so give the size of the space it will have:

```sh
uv run --with pillow tools/image.py photo.jpg photo.h --size 400x300 --fill --for six
```

`--for` is `epaper`, `gray4`, `red`, `four` or `six`. Leave it out to keep full color, or use `gray` for half the size.

For photos that arrive while the device is running, `bi_dither` does the same job. It needs memory for the result, half a byte per pixel. When you change the pixels of a picture, change its `stamp` too, so Bistable knows to draw it again.

## Waterfalls, trails and callouts

`bi_waterfall` draws rows of bytes as shades, with the newest row at the top. Keep the rows in a ring: write over the oldest one and pass its number as `newest`. The bytes are read when the screen is drawn, and again after an e-paper refresh, so keep them in memory.

`bi_trail` joins up to 255 points, oldest first, and fades the older ones. Coordinates run from -100 to 100, as they do in `bi_scope`.

`bi_callout` puts a small box on the widget you drew just before it, pointing at a spot in the same coordinates. It takes no cell of its own:

```c
bi_scope(&ui, "RADAR", ships, 4, sweep, NULL);
bi_callout(&ui, ships[0].x, ships[0].y, names, values, 2, NULL);
```

It leaves out lines that don't fit.

## Flight instruments

`bi_horizon` shows pitch and roll in degrees. `bi_tape` slides numbers past a marker, and `step` in `bi_opt` sets the distance between them. `bi_compass` turns a card under a marker and can point out a bearing.

These are for simulators, models and other projects. Don't rely on them to fly an aircraft.

## Smooth letters

```c
#include "bistable_smooth.h"
bi_font(&ui, bi_smooth, BI_SMOOTH_SIZE);
```

This replaces the pixel letters and icons with smooth ones wherever a dot is at least two pixels wide on an RGB565 screen, or four on other screens. The layout does not change. The font takes 19 kB of flash.

## Icons

```c
bi_font(&ui, bi_icons, BI_ICONS_SIZE);
bi_icon(&ui, BI_ICON_RAIN, "RAIN", NULL);
bi_label(&ui, BI_ICON_LOCK " LOCKED", NULL);

const char *badges[] = {"09:41", bi_icon_wifi(3), bi_icon_battery(52, false)};
bi_status(&ui, "KITCHEN", badges, 3, NULL);
```

Icons are ordinary characters, so they work in any text. All 48 are listed in `src/bistable_icons.h`. To add or change one, edit `fonts/icons.txt` and run `tools/font.py icons`.

## Chinese, Japanese and Korean

Build a font from the characters in your own code:

```sh
tools/font.py cjk --lang zh_hans --name my_font --out my_font.h main.c
```

```c
#include "my_font.h"
bi_font(&ui, my_font, sizeof my_font);
bi_value(&ui, "温度", 215, &celsius);
```

`--lang` is `zh_hans`, `zh_tw`, `ja` or `ko`. Each character takes 37 bytes, or 9 with `--small`. `--common` includes the everyday set for a language, which takes 88 to 204 kB. A screen can use up to four fonts, counting the icons but not the smooth letters.

## Make it smaller

Widgets, fonts and pictures you don't use are left out when you compile with `-ffunction-sections -fdata-sections` and link with `--gc-sections`. Arduino, ESP-IDF and Cargo do this already.

Two settings remove more. Give them to the compiler when it builds `bistable.c`:

| Setting | Effect |
|---|---|
| `-D'BI_FORMATS=(1<<BI_FMT_1V)'` | Only draws for SSD1306-style screens. Add up the bits of the formats you need |
| `-DBI_EPAPER=0` | Leaves out the e-paper refresh planner |

`bi_init` returns false for a panel that needs something you left out.

## Other languages

**Rust:** add the crate in `rust/`. Implement `Device` for your display, then call `ui.frame`. Call `ui.font(bistable::icons::font())` for icons and `ui.font(bistable::smooth())` for smooth letters. Wrap pixels with `Picture::new`.

**Go and TinyGo:** import `github.com/vincentkoc/bistable/go`. Call `ui.Icons()` for icons and `ui.Smooth()` for smooth letters. `NewPicture` copies its pixels, so free it when you are done.

**MicroPython:** build `mpy/` into your firmware with `USER_C_MODULES`, and copy `bistable.py` and `bistable_icons.py` to the board. RGB565 screens then get smooth letters on their own. `tools/image.py` writes a picture as a Python module when the output ends in `.py`. The native module leaves them out to save memory.

**Arduino:** copy this folder into your libraries folder.

## ESP32 boards that macOS does not see

macOS has no driver for some CH340K boards, so no serial port appears. `tools/esp.py` talks to them directly and takes the same arguments as `esptool`:

```sh
uv run tools/esp.py flash-id
tools/esp_backup.sh backup.bin
uv run tools/esp_monitor.py 10
```

Set `CH340_SWAPPED=1` if the board does not enter its bootloader.
