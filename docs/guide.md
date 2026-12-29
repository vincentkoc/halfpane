# Guide

## Set up

Halfpane needs three things from you.

1. **Memory.** A block for the screen description. 2 kB suits about ten widgets. `hp_used` tells you how much a screen took. Also allow 136 bytes for every widget, counting those on other pages, or `hp_end` returns `HP_ERR_MEMORY`.
2. **A strip.** A buffer for at least one row of pixels. A bigger strip means fewer, larger transfers.
3. **A panel.** Its size, its pixel format and a `flush` function that sends pixels.

Start from a ready-made panel, such as `hp_panel_oled_128x64()`, `hp_panel_oled_64x48()` or `hp_panel_epd_296x128()`, or fill in `hp_panel` yourself.

| Format | Pixels |
|---|---|
| `HP_FMT_1H` | 1 bit, rows, highest bit on the left. Most e-paper |
| `HP_FMT_1V` | 1 bit, columns of eight. SSD1306 and SH1106 |
| `HP_FMT_2H` | Four greys |
| `HP_FMT_BWR` | Black and red planes |
| `HP_FMT_2I` | Four-color e-paper |
| `HP_FMT_4I` | Six-color e-paper |
| `HP_FMT_565` | RGB565, high byte first |
| `HP_FMT_IDX8` | One ink number per byte |

`zoom` draws each dot as a square of pixels. Use 2 on dense screens. RGB565 screens get soft edges at every zoom.

## Lay out a screen

```c
static const int16_t split[] = {-10, 3, 1};
hp_rows(&ui, 3, split);
```

Positive numbers share the space. Negative numbers are a fixed size in dots. `NULL` means equal shares. Close each container with `hp_done`.

`hp_auto(&ui, n, width, height)` picks a grid for `n` cells of at least that size. If they don't all fit it makes pages, and moving to a control turns to its page.

A widget shows as much as its cell allows. A meter starts as a number, then gains a bar, a label, a scale and a history as the cell grows. Set `max_parts` in `hp_opt` to hold it back.

## Take input

| Call | For |
|---|---|
| `hp_key` | Next, previous, OK and back |
| `hp_turn` | An encoder |
| `hp_button` | One button: short press to move or change, long press for OK |
| `hp_touch` | Touch and mouse |

Controls return `HP_CHANGED` while the user is adjusting and `HP_COMMITTED` when they finish. Save on `HP_COMMITTED` to spare your flash memory.

### Text

```c
static char name[24] = "KITCHEN";
if (hp_input(&ui, "NAME", name, sizeof name, NULL) == HP_COMMITTED) save(name);
```

Choosing the field opens a keyboard inside its cell. A large cell shows every key at once, a smaller one shows a single row, and the smallest changes one letter at a time. All three work with a single button. The keyboard covers printable ASCII.

If your device has a real keyboard, pass each character to `hp_type` while the field is open. Send 8 to delete and 13 to finish.

## Speech and screen readers

Give the panel a `tell` function and Halfpane calls it for each widget on the screen, in order, while you draw. `hp_say` turns that into words, such as `MIX, 40 %` or `FAN, ON`. This speaks the selected control when you move to it or change it:

```c
static void tell(void *user, const hp_about *about) {
  static char last[64];
  char now[64];
  if (!about->selected) return;
  hp_say(about, now, sizeof now);
  if (strcmp(now, last)) speak(strcpy(last, now));
}

panel.tell = tell;
```

`speak` is yours: a speech chip, recorded words, or a message to a phone. To read the whole screen, keep every call instead of only the selected one. `hp_about` also holds the kind of widget, its number and limits, and where it is.

A screen reader that moves by itself can call `hp_pick` with the `id` of a control to select it. A `kind` of `HP_IS_BUTTON` or higher is a control.

Graphs and pictures only give their label, so label them. `ON` and `OFF` are always in English. For another language, look at `kind` and `value` and choose your own words.

For people with low vision, raise `zoom`, use a theme with strong contrast, and don't rely on color alone.

## Send while drawing

If your board can send pixels in the background, for example with DMA, set `HP_TWO_STRIPS`. Halfpane then splits the strip in two, and draws into one half while you send the other. Each half must hold at least one row.

`flush` may then return before its pixels are sent. It must first wait for the pixels from the call before. On an e-paper panel, `refresh` must wait too.

```c
static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  wait_until_sent();
  start_sending(r, px, len);
}
```

Before you change the screen in any other way, or put it to sleep, wait for the last pixels as well. The [ESP32-S3 example](../examples/esp32-lcd154/main/main.c) does this. Rust and Go don't offer it yet.

## Use e-paper

Give the panel `refresh` and `busy` functions as well as `flush`, and set `HP_BISTABLE`, which means the screen keeps its picture without power. Add `HP_OLD_PLANE` if your controller compares against the previous image, and `HP_FULL_ONLY` if it can't refresh part of the screen.

Halfpane then decides when to refresh:

- Text and switches show at once.
- A control shows after it has been still for `settle_ms`.
- Live readings wait for `live_every_ms`.
- After `partial_limit` part refreshes, or `full_every_ms`, it runs a full refresh to clear ghosts.

When `hp_end` returns `HP_IDLE` or `HP_WAITING`, sleep for `hp_wake_ms`.

### Panels mounted on their side

Many small e-paper panels are tall, but their boards hold them sideways. Set `format` to `HP_FMT_1V` and each strip already has the byte order the panel wants, so you need no frame buffer. If the picture is upside down, reverse the bytes in each row and the bits in each byte. The [MagTag example](../examples/magtag/main/main.c) does this.

### Look after the panel

E-paper can be damaged by the way it is driven. The ready-made panels start with safe settings:

| Setting | Ready-made value | Why |
|---|---|---|
| `rest_ms` | 180 seconds on color panels, 0 on others | Makers of color panels ask for this rest between refreshes. Even `hp_invalidate` waits for it |
| `renew_ms` | 24 hours on all e-paper | A picture that stays for days can leave a permanent trace |
| `HP_FULL_ONLY` | On for color panels | They can't refresh part of the screen |

You can change them. `hp_risks` tells you when a change goes against what panel makers usually ask for:

```c
panel.rest_ms = 30000;
if (hp_risks(&panel) & HP_RISK_REST) puts("This panel may not get enough rest");
```

It also reports `HP_RISK_RENEW` and `HP_RISK_PARTIAL`. Rust and Go have `panel.risks()` and `panel.Risks()`, and MicroPython prints a warning. Nothing is blocked, and your panel's data sheet has the last word. If you fill in `hp_panel` yourself for a panel that only refreshes as a whole, set `rest_ms` too.

Two things are up to your code:

- **Switch the panel off after each refresh.** Left powered, its high voltage can ruin it. With GxEPD2, call `epd.powerOff()` at the end of `refresh`, as the [e-paper example](../examples/EpaperPower/EpaperPower.ino) does. With other drivers, put the panel to sleep once `busy` returns false.
- **Keep the rest time over a reset.** The first picture after `hp_init` shows at once. If your board restarts when it wakes from deep sleep, sleep for at least the rest time.

## Color

Widgets use roles, not colors: paper, ink, muted, ground and four accents, `HP_A` to `HP_D`. Set `ink` in `hp_opt` to pick an accent. Screens with only black and white show accents as patterns.

Point `panel.palette` at `hp_theme_dark`, `hp_theme_light` or `hp_theme_amber`, or make your own list of eight with `HP_RGB(r, g, b)`.

## Pictures

```sh
uv run --with pillow tools/image.py photo.jpg photo.h --size 200x150
```

```c
#include "photo.h"
hp_image(&ui, NULL, &photo, NULL);
```

Halfpane scales the picture to its cell and dithers it for the panel as it draws. Set `fill` in the picture to crop it to the whole cell. The pixels are read from where they are, so they can live in flash.

For the best result on e-paper, prepare the picture for that panel. It is then shown dot for dot, so give the size of the space it will have:

```sh
uv run --with pillow tools/image.py photo.jpg photo.h --size 400x300 --fill --for six
```

`--for` is `epaper`, `gray4`, `red`, `four` or `six`. Leave it out to keep full color, or use `gray` for half the size.

For photos that arrive while the device is running, `hp_dither` does the same job. It needs memory for the result, half a byte per pixel. When you change the pixels of a picture, change its `stamp` too, so Halfpane knows to draw it again.

## Waterfalls, trails and callouts

`hp_waterfall` draws rows of bytes as shades, with the newest row at the top. Keep the rows in a ring: write over the oldest one and pass its number as `newest`. The bytes are read when the screen is drawn, and again after an e-paper refresh, so keep them in memory.

`hp_trail` joins up to 255 points, oldest first, and fades the older ones. Coordinates run from -100 to 100, as they do in `hp_scope`.

`hp_callout` puts a small box on the widget you drew just before it, pointing at a spot in the same coordinates. It takes no cell of its own:

```c
hp_scope(&ui, "RADAR", ships, 4, sweep, NULL);
hp_callout(&ui, ships[0].x, ships[0].y, names, values, 2, NULL);
```

It leaves out lines that don't fit.

## Flight instruments

`hp_horizon` shows pitch and roll in degrees. `hp_tape` slides numbers past a marker, and `step` in `hp_opt` sets the distance between them. `hp_compass` turns a card under a marker and can point out a bearing.

These are for simulators, models and other projects. Don't rely on them to fly an aircraft. See [Safety](../README.md#safety).

## Mixers and instruments

| Call | Shows |
|---|---|
| `hp_levels` | Upright meters side by side. `at` picks one out |
| `hp_vu` | A needle over a dial |
| `hp_curve` | A filter, a heating plan or another line with a fixed range |
| `hp_wave` | A recording, with the part you keep drawn solid |
| `hp_plate` | One large number or letter in a solid block, for what is being edited |
| `hp_hints` | What the real knobs beside the screen do now |
| `hp_balance` | A control with a middle, such as pan |
| `hp_ruler` | A tall ruler with a tag that carries the number |

## Drawings

```c
#include "halfpane_art.h"
hp_art(&ui, "03:20", &hp_art_cup, tick / 3, NULL);
```

A drawing is one bit per dot and can have several frames. The frame number wraps around, so you can keep counting. Fourteen come with the kit: metronome, tape, plug, cup, plant, hourglass, bulb, fan, dice, speaker, moon, cat, printer and camera.

To add one, edit `tools/art.py` and run `uv run --with pillow tools/art.py`. You can also fill in a `hp_drawing` yourself. Its bits are read when the screen is drawn, so keep them in memory.

## Certification marks

```c
#include "halfpane_art.h"
hp_art(&ui, NULL, &hp_cert_ce, 0, NULL);
```

For a settings page, there are drawings of the CE, UKCA, FCC, CCC and KC marks, and the crossed-out bin: `hp_cert_ce`, `hp_cert_ukca`, `hp_cert_fcc`, `hp_cert_ccc`, `hp_cert_kc` and `hp_cert_weee`. `demo_marks` in `examples/demo.h` is a sample page that fits any screen.

**Only show a mark your finished product has earned.** Halfpane is not certified, and using it or a certified radio module doesn't certify your product. The marks belong to the bodies behind them. Ours are redrawn in dots, so compare them with the official artwork before you sell anything.

Showing marks on the screen doesn't always replace printing them. As of December 2026:

- **FCC:** an electronic label is allowed on a product with its own screen. People must reach it in three steps or fewer from the settings menu, without a code or an accessory, and your manual must say how. The packaging or a removable label must also identify the product. The logo itself is optional, and only for products that use a Supplier's Declaration of Conformity. Certified products show `FCC ID:` and the number on one line. See [47 CFR 2.935](https://www.law.cornell.edu/cfr/text/47/2.935).
- **CE:** at least 5 mm high, on the product itself, or on its packaging and papers if it doesn't fit. Don't rely on the screen alone. See [the Commission's guidance](https://single-market-economy.ec.europa.eu/single-market/goods/ce-marking_en).
- **UKCA:** at least 5 mm high, on the product. Check the current rules on labels and papers.
- **CCC and KC:** check the rules on electronic labels with your test lab.

Each mark is 32 to 48 dots high. On a 0.96-inch 128×64 screen, 32 dots measure about 5.4 mm. Measure yours.

Marks such as RCM, Giteki, UL, Wi-Fi and Bluetooth are left out, because their owners only let registered or licensed companies use them. If you are one, turn their artwork into a `hp_drawing`.

## QR codes

```c
hp_qr(&ui, "WI-FI", "WIFI:T:WPA;S:Workshop;P:correct horse;;", NULL);
```

This takes up to 134 bytes of text. It returns false when the text is too long or the cell is too small. A short web address needs 21 to 29 dots each way, plus a margin of 4 dots on each side. The code stays dark on light in every theme, because some phones can't read it the other way round.

## A 64×48 screen on its side

The cards in `examples/pocket.h` are 48 wide and 64 high. A 64×48 SSD1306 shows them when you turn it a quarter turn. Draw in `HP_FMT_1H`, and send each byte to one column of one page:

```c
static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  for (int row = 0; row < r->h; row++)
    for (int byte = 0; byte < r->w / 8; byte++)
      send(5 - r->x / 8 - byte, r->y + row, *px++);
}
```

`send(page, column, bits)` is your driver. Many of these screens start at column 32, so add that there.

## Smooth letters

```c
#include "halfpane_smooth.h"
hp_font(&ui, hp_smooth, HP_SMOOTH_SIZE);
```

This replaces the pixel letters and icons with smooth ones wherever a dot is at least two pixels wide on an RGB565 screen, or four on other screens. The layout does not change. The font takes 14 kB of flash.

## Icons

```c
hp_font(&ui, hp_icons, HP_ICONS_SIZE);
hp_icon(&ui, HP_ICON_RAIN, "RAIN", NULL);
hp_label(&ui, HP_ICON_LOCK " LOCKED", NULL);

const char *badges[] = {"09:41", hp_icon_wifi(3), hp_icon_battery(52, false)};
hp_status(&ui, "KITCHEN", badges, 3, NULL);
```

Icons are ordinary characters, so they work in any text. All 64 are listed in `src/halfpane_icons.h`. To add or change one, edit `fonts/icons.txt` and run `tools/font.py icons`.

## Chinese, Japanese and Korean

Build a font from the characters in your own code:

```sh
tools/font.py cjk --lang zh_hans --name my_font --out my_font.h main.c
```

```c
#include "my_font.h"
hp_font(&ui, my_font, sizeof my_font);
hp_value(&ui, "温度", 215, &celsius);
```

`--lang` is `zh_hans`, `zh_tw`, `ja` or `ko`. Each character takes 37 bytes, or 9 with `--small`. `--common` includes the everyday set for a language, which takes 88 to 204 kB. A screen can use up to four fonts, counting the icons but not the smooth letters.

## Right to left

```c
hp_rtl(&ui, true);
```

This turns the whole layout around: columns, labels, faders, meters, switches and touch. Numbers and Latin words still read from left to right. Graphs, dials, maps, step rows and keyboards keep their direction. You can switch at any time between frames.

Text in a right-to-left script is put in reading order, but Halfpane has no letters for one. It doesn't join letters either, so Arabic script won't look right even with your own font.

## Make it smaller

Widgets, fonts and pictures you don't use are left out when you compile with `-ffunction-sections -fdata-sections` and link with `--gc-sections`. Arduino, ESP-IDF and Cargo do this already.

Two settings remove more. Give them to the compiler when it builds `halfpane.c`:

| Setting | Effect |
|---|---|
| `-D'HP_FORMATS=(1<<HP_FMT_1V)'` | Only draws for SSD1306-style screens. Add up the bits of the formats you need |
| `-DHP_EPAPER=0` | Leaves out the e-paper refresh planner |

`hp_init` returns false for a panel that needs something you left out.

## Other languages

**Rust:** add the `halfpane` crate. Implement `Device` for your display, then call `ui.frame`. Call `ui.font(halfpane::icons::font())` for icons and `ui.font(halfpane::smooth())` for smooth letters. Implement `Device::tell` for speech. Wrap pixels with `Picture::new`.

**Go and TinyGo:** import `github.com/vincentkoc/halfpane/go`. Call `ui.Icons()` for icons and `ui.Smooth()` for smooth letters. Add a `Tell` method to your device for speech. `NewPicture` copies its pixels, so free it when you are done.

**MicroPython:** build `mpy/` into your firmware with `USER_C_MODULES`, and copy `halfpane.py` and `halfpane_icons.py` to the board. Add `halfpane_art.py` for drawings and `halfpane_certs.py` for certification marks. Give your device a `tell` method for speech. RGB565 screens then get smooth letters on their own. `tools/image.py` writes a picture as a Python module when the output ends in `.py`. The native module leaves them out to save memory.

**Arduino:** copy this folder into your libraries folder.

## ESP32 boards that macOS does not see

macOS has no driver for some CH340K boards, so no serial port appears. `tools/esp.py` talks to them directly and takes the same arguments as `esptool`:

```sh
uv run tools/esp.py flash-id
tools/esp_backup.sh backup.bin
uv run tools/esp_monitor.py 10
```

Set `CH340_SWAPPED=1` if the board does not enter its bootloader.
