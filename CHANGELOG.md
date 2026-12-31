# Changes

## Unreleased

- `tools/font.py cjk --small-from` fills characters the 8 px font lacks, such as Cyrillic, from another BDF file

## 0.2.0

- **Breaking:** the main header is now `Halfpane.h`, matching the library name. Change `#include "halfpane.h"` or `<halfpane.h>` to `Halfpane.h`. The other headers keep their names

## 0.1.0

- Widgets for numbers, graphs, flight, text, pictures and controls
- Black and white, gray, three-color, four-color, six-color and 16-bit screens
- E-paper refresh planning, with limits that protect the panel
- Touch, keys, an encoder or one button for every control
- Icons, smooth letters, small drawings, and Chinese, Japanese and Korean text
- C, C++, Rust, Go, TinyGo and MicroPython
