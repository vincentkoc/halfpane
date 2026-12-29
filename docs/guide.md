# Guide

## Set up

Bistable needs three things from you.

1. **Memory.** A block for the screen description. 2 kB suits about ten widgets. `bi_used` tells you how much a screen took. Also allow 136 bytes for every widget, counting those on other pages, or `bi_end` returns `BI_ERR_MEMORY`.
2. **A strip.** A buffer for at least one row of pixels. A bigger strip means fewer, larger transfers.
3. **A panel.** Its size, its pixel format and a `flush` function that sends pixels.

Start from a ready-made panel, such as `bi_panel_oled_128x64()`, `bi_panel_oled_64x48()` or `bi_panel_epd_296x128()`, or fill in `bi_panel` yourself.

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

## Speech and screen readers

Give the panel a `tell` function and Bistable calls it for each widget on the screen, in order, while you draw. `bi_say` turns that into words, such as `MIX, 40 %` or `FAN, ON`. This speaks the selected control when you move to it or change it:

```c
static void tell(void *user, const bi_about *about) {
  static char last[64];
  char now[64];
  if (!about->selected) return;
  bi_say(about, now, sizeof now);
  if (strcmp(now, last)) speak(strcpy(last, now));
}

panel.tell = tell;
```

`speak` is yours: a speech chip, recorded words, or a message to a phone. To read the whole screen, keep every call instead of only the selected one. `bi_about` also holds the kind of widget, its number and limits, and where it is.

A screen reader that moves by itself can call `bi_pick` with the `id` of a control to select it. A `kind` of `BI_IS_BUTTON` or higher is a control.

Graphs and pictures only give their label, so label them. `ON` and `OFF` are always in English. For another language, look at `kind` and `value` and choose your own words.

For people with low vision, raise `zoom`, use a theme with strong contrast, and don't rely on color alone.

## Send while drawing

If your board can send pixels in the background, for example with DMA, set `BI_TWO_STRIPS`. Bistable then splits the strip in two, and draws into one half while you send the other. Each half must hold at least one row.

`flush` may then return before its pixels are sent. It must first wait for the pixels from the call before. On an e-paper panel, `refresh` must wait too.

```c
static void flush(void *user, const bi_rect *r, const uint8_t *px, size_t len, int plane) {
  wait_until_sent();
  start_sending(r, px, len);
}
```

Before you change the screen in any other way, or put it to sleep, wait for the last pixels as well. The [ESP32-S3 example](../examples/esp32-lcd154/main/main.c) does this. Rust and Go don't offer it yet.

## Use e-paper

Give the panel `refresh` and `busy` functions as well as `flush`, and set `BI_BISTABLE`. Add `BI_OLD_PLANE` if your controller compares against the previous image, and `BI_FULL_ONLY` if it can't refresh part of the screen.

Bistable then decides when to refresh:

- Text and switches show at once.
- A control shows after it has been still for `settle_ms`.
- Live readings wait for `live_every_ms`.
- After `partial_limit` part refreshes, or `full_every_ms`, it runs a full refresh to clear ghosts.

When `bi_end` returns `BI_IDLE` or `BI_WAITING`, sleep for `bi_wake_ms`.

### Look after the panel

E-paper can be damaged by the way it is driven. The ready-made panels start with safe settings:

| Setting | Ready-made value | Why |
|---|---|---|
| `rest_ms` | 180 seconds on color panels, 0 on others | Makers of color panels ask for this rest between refreshes. Even `bi_invalidate` waits for it |
| `renew_ms` | 24 hours on all e-paper | A picture that stays for days can leave a permanent trace |
| `BI_FULL_ONLY` | On for color panels | They can't refresh part of the screen |

You can change them. `bi_risks` tells you when a change goes against what panel makers usually ask for:

```c
panel.rest_ms = 30000;
if (bi_risks(&panel) & BI_RISK_REST) puts("This panel may not get enough rest");
```

It also reports `BI_RISK_RENEW` and `BI_RISK_PARTIAL`. Rust and Go have `panel.risks()` and `panel.Risks()`, and MicroPython prints a warning. Nothing is blocked, and your panel's data sheet has the last word. If you fill in `bi_panel` yourself for a panel that only refreshes as a whole, set `rest_ms` too.

Two things are up to your code:

- **Switch the panel off after each refresh.** Left powered, its high voltage can ruin it. With GxEPD2, call `epd.powerOff()` at the end of `refresh`, as the [e-paper example](../examples/EpaperPower/EpaperPower.ino) does. With other drivers, put the panel to sleep once `busy` returns false.
- **Keep the rest time over a reset.** The first picture after `bi_init` shows at once. If your board restarts when it wakes from deep sleep, sleep for at least the rest time.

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

These are for simulators, models and other projects. Don't rely on them to fly an aircraft. See [Safety](../README.md#safety).

## Mixers and instruments

| Call | Shows |
|---|---|
| `bi_levels` | Upright meters side by side. `at` picks one out |
| `bi_vu` | A needle over a dial |
| `bi_curve` | A filter, a heating plan or another line with a fixed range |
| `bi_wave` | A recording, with the part you keep drawn solid |
| `bi_plate` | One large number or letter in a solid block, for what is being edited |
| `bi_hints` | What the real knobs beside the screen do now |
| `bi_balance` | A control with a middle, such as pan |
| `bi_ruler` | A tall ruler with a tag that carries the number |

## Drawings

```c
#include "bistable_art.h"
bi_art(&ui, "03:20", &bi_art_cup, tick / 3, NULL);
```

A drawing is one bit per dot and can have several frames. The frame number wraps around, so you can keep counting. Fourteen come with the kit: metronome, tape, plug, cup, plant, hourglass, bulb, fan, dice, speaker, moon, cat, printer and camera.

To add one, edit `tools/art.py` and run `uv run --with pillow tools/art.py`. You can also fill in a `bi_drawing` yourself. Its bits are read when the screen is drawn, so keep them in memory.

## Certification marks

```c
#include "bistable_art.h"
bi_art(&ui, NULL, &bi_cert_ce, 0, NULL);
```

For a settings page, there are drawings of the CE, UKCA, FCC, CCC and KC marks, and the crossed-out bin: `bi_cert_ce`, `bi_cert_ukca`, `bi_cert_fcc`, `bi_cert_ccc`, `bi_cert_kc` and `bi_cert_weee`. `demo_marks` in `examples/demo.h` is a sample page that fits any screen.

**Only show a mark your finished product has earned.** Bistable is not certified, and using it or a certified radio module doesn't certify your product. The marks belong to the bodies behind them. Ours are redrawn in dots, so compare them with the official artwork before you sell anything.

Showing marks on the screen doesn't always replace printing them. As of December 2026:

- **FCC:** an electronic label is allowed on a product with its own screen. People must reach it in three steps or fewer from the settings menu, without a code or an accessory, and your manual must say how. The packaging or a removable label must also identify the product. The logo itself is optional, and only for products that use a Supplier's Declaration of Conformity. Certified products show `FCC ID:` and the number on one line. See [47 CFR 2.935](https://www.law.cornell.edu/cfr/text/47/2.935).
- **CE:** at least 5 mm high, on the product itself, or on its packaging and papers if it doesn't fit. Don't rely on the screen alone. See [the Commission's guidance](https://single-market-economy.ec.europa.eu/single-market/goods/ce-marking_en).
- **UKCA:** at least 5 mm high, on the product. Check the current rules on labels and papers.
- **CCC and KC:** check the rules on electronic labels with your test lab.

Each mark is 32 to 48 dots high. On a 0.96-inch 128×64 screen, 32 dots measure about 5.4 mm. Measure yours.

Marks such as RCM, Giteki, UL, Wi-Fi and Bluetooth are left out, because their owners only let registered or licensed companies use them. If you are one, turn their artwork into a `bi_drawing`.

## QR codes

```c
bi_qr(&ui, "WI-FI", "WIFI:T:WPA;S:Workshop;P:correct horse;;", NULL);
```

This takes up to 134 bytes of text. It returns false when the text is too long or the cell is too small. A short web address needs 21 to 29 dots each way, plus a margin of 4 dots on each side. The code stays dark on light in every theme, because some phones can't read it the other way round.

## A 64×48 screen on its side

The cards in `examples/pocket.h` are 48 wide and 64 high. A 64×48 SSD1306 shows them when you turn it a quarter turn. Draw in `BI_FMT_1H`, and send each byte to one column of one page:

```c
static void flush(void *user, const bi_rect *r, const uint8_t *px, size_t len, int plane) {
  for (int row = 0; row < r->h; row++)
    for (int byte = 0; byte < r->w / 8; byte++)
      send(5 - r->x / 8 - byte, r->y + row, *px++);
}
```

`send(page, column, bits)` is your driver. Many of these screens start at column 32, so add that there.

## Smooth letters

```c
#include "bistable_smooth.h"
bi_font(&ui, bi_smooth, BI_SMOOTH_SIZE);
```

This replaces the pixel letters and icons with smooth ones wherever a dot is at least two pixels wide on an RGB565 screen, or four on other screens. The layout does not change. The font takes 14 kB of flash.

## Icons

```c
bi_font(&ui, bi_icons, BI_ICONS_SIZE);
bi_icon(&ui, BI_ICON_RAIN, "RAIN", NULL);
bi_label(&ui, BI_ICON_LOCK " LOCKED", NULL);

const char *badges[] = {"09:41", bi_icon_wifi(3), bi_icon_battery(52, false)};
bi_status(&ui, "KITCHEN", badges, 3, NULL);
```

Icons are ordinary characters, so they work in any text. All 64 are listed in `src/bistable_icons.h`. To add or change one, edit `fonts/icons.txt` and run `tools/font.py icons`.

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

`--lang` is `zh_hans`, `zh_tw`, `ja` or `ko`. Each character takes 37 bytes, or 9 with `--small`. `--common` includes the everyday set for a language, which takes 88 to 204 kB. A screen can use up to five fonts, counting the icons but not the smooth letters.

## Right to left

```c
#include "bistable_hebrew.h"
bi_font(&ui, bi_hebrew, sizeof bi_hebrew);
bi_rtl(&ui, true);
```

This turns the whole layout around: columns, labels, faders, meters, switches and touch. Numbers and Latin words still read from left to right, on their own or inside Hebrew text. Graphs, dials, maps, step rows and keyboards keep their direction. You can switch at any time between frames.

The Hebrew font has the 27 letters, geresh, gershayim and the shekel sign, without vowel points. To change a letter, edit `fonts/hebrew.txt` and run `tools/font.py hebrew`. The on-screen keyboard only types ASCII.

**Arabic is not supported yet.** The layout turns around, but Arabic letters change shape where they join. Bistable doesn't do that and has no Arabic letters.

## Make it smaller

Widgets, fonts and pictures you don't use are left out when you compile with `-ffunction-sections -fdata-sections` and link with `--gc-sections`. Arduino, ESP-IDF and Cargo do this already.

Two settings remove more. Give them to the compiler when it builds `bistable.c`:

| Setting | Effect |
|---|---|
| `-D'BI_FORMATS=(1<<BI_FMT_1V)'` | Only draws for SSD1306-style screens. Add up the bits of the formats you need |
| `-DBI_EPAPER=0` | Leaves out the e-paper refresh planner |

`bi_init` returns false for a panel that needs something you left out.

## Other languages

**Rust:** add the crate in `rust/`. Implement `Device` for your display, then call `ui.frame`. Call `ui.font(bistable::icons::font())` for icons, `ui.font(bistable::smooth())` for smooth letters and `ui.font(bistable::hebrew())` for Hebrew. Implement `Device::tell` for speech. Wrap pixels with `Picture::new`.

**Go and TinyGo:** import `github.com/vincentkoc/bistable/go`. Call `ui.Icons()` for icons, `ui.Smooth()` for smooth letters and `ui.Hebrew()` for Hebrew. Add a `Tell` method to your device for speech. `NewPicture` copies its pixels, so free it when you are done.

**MicroPython:** build `mpy/` into your firmware with `USER_C_MODULES`, and copy `bistable.py` and `bistable_icons.py` to the board. Add `bistable_art.py` for drawings, `bistable_certs.py` for certification marks and `bistable_hebrew.py` for Hebrew. Give your device a `tell` method for speech. RGB565 screens then get smooth letters on their own. `tools/image.py` writes a picture as a Python module when the output ends in `.py`. The native module leaves them out to save memory.

**Arduino:** copy this folder into your libraries folder.

## ESP32 boards that macOS does not see

macOS has no driver for some CH340K boards, so no serial port appears. `tools/esp.py` talks to them directly and takes the same arguments as `esptool`:

```sh
uv run tools/esp.py flash-id
tools/esp_backup.sh backup.bin
uv run tools/esp_monitor.py 10
```

Set `CH340_SWAPPED=1` if the board does not enter its bootloader.
