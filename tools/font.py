#!/usr/bin/env python3
"""Make Bistable fonts.

  font.py icons
      Build src/bistable_icons.h and .c from fonts/icons.txt.

  font.py smooth JetBrainsMono-Medium.ttf
      Build src/bistable_smooth.h and .c, the soft-edged letters and icons for
      color screens. Without a font, the letters stay and only the icons are
      drawn again. Needs Pillow, NumPy and SciPy:
      uv run --with pillow --with numpy --with scipy tools/font.py smooth [FONT]

  font.py cjk --lang zh_hans --name my_font --out my_font.h main.c
      Collect the Chinese, Japanese or Korean characters used in your files and
      write just those. Use --text for loose text, --common for the usual set of
      a language, --small to leave out the large drawings, and a .bin output for
      a file you load yourself.

Glyphs come from Fusion Pixel Font by TakWolf, under the SIL Open Font License.
"""

import argparse
import hashlib
import io
import re
import struct
import sys
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CACHE = ROOT / ".scratch" / "fonts"
VERSION = "2026.11.10"
URL = (
    "https://github.com/TakWolf/fusion-pixel-font/releases/download/{v}/"
    "fusion-pixel-font-{n}px-monospaced-bdf-v{v}.zip"
)
SHA256 = {
    8: "f4eb1511153c43019883bd4402457e52ba8ef2062a1445ad9d7cf8ab0e6c5dd3",
    12: "bbf8efa39f165dee5e52ed1c2ccc21f7d7d32dd6e536190cba55065220b2c0a5",
}
LANGS = ("zh_hans", "zh_tw", "ja", "ko")
SMALL, LARGE = (8, 7), (16, 14)
LICENCE = "/* Bistable. Copyright (c) 2026 Vincent Koc. SPDX-License-Identifier: MIT */\n"
NOTICE = "Fusion Pixel Font by TakWolf, SIL Open Font License 1.1, see fonts/OFL.txt"


def blob(glyphs, large=True):
    codes = sorted(glyphs)
    if codes and codes[-1] > 0xFFFF:
        sys.exit("only characters up to U+FFFF are supported")
    out = b"BF" + bytes([1, int(large)]) + struct.pack(">H", len(codes))
    out += b"".join(struct.pack(">H", c) for c in codes)
    out += b"".join(glyphs[c][0] for c in codes)
    if large:
        out += b"".join(glyphs[c][1] for c in codes)
    return out


def pack(rows, width):
    return b"".join(int(r.ljust(width, "0"), 2).to_bytes(width // 8, "big") for r in rows)


def c_bytes(data):
    rows = (data[i : i + 16] for i in range(0, len(data), 16))
    return "\n".join("    " + " ".join(f"0x{b:02X}," for b in row) for row in rows)


def read_icons():
    lines = (ROOT / "fonts" / "icons.txt").read_text().splitlines()
    lines = [x for x in lines if not x.startswith("# ")]
    icons = []
    for i in range(0, len(lines), 22):
        code, name = lines[i].split()
        rows = [x.replace(".", "0").replace("#", "1") for x in lines[i + 1 : i + 22]]
        if [len(r) for r in rows] != [8] * 7 + [16] * 14:
            sys.exit(f"{name} has a row of the wrong width")
        icons.append((int(code, 16), name, (pack(rows[:7], 8), pack(rows[7:], 16))))
    return icons


ICON_HEADER = """#ifndef BISTABLE_ICONS_H
#define BISTABLE_ICONS_H

#include "bistable.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BI_ICONS_SIZE @SIZE@

extern const uint8_t bi_icons[BI_ICONS_SIZE];

@NAMES@

static inline const char *bi_icon_wifi(int level) {
  static const char *const names[4] = {BI_ICON_WIFI_OFF, BI_ICON_WIFI_1, BI_ICON_WIFI_2, BI_ICON_WIFI_3};
  return names[level < 0 ? 0 : level > 3 ? 3 : level];
}

static inline const char *bi_icon_battery(int percent, bool charging) {
  if (charging) return BI_ICON_BATTERY_CHARGING;
  return percent < 10   ? BI_ICON_BATTERY_0
         : percent < 35 ? BI_ICON_BATTERY_1
         : percent < 65 ? BI_ICON_BATTERY_2
         : percent < 90 ? BI_ICON_BATTERY_3
                        : BI_ICON_BATTERY_FULL;
}

#ifdef __cplusplus
}
#endif

#endif
"""


RUST_HEADER = """//! Icons to use in any text, once [`font`] has been added to the screen.
//!
//! Inside your own text, write the character itself, such as `c"\\u{E00C} SUNNY"`.

use core::ffi::CStr;

/// The icon font.
pub fn font() -> &'static [u8] {
    // SAFETY: constant data in the C core.
    unsafe { &crate::sys::bi_icons }
}

"""


def make_icons():
    icons = read_icons()
    data = blob({code: art for code, _, art in icons})
    names = "\n".join(
        f'#define BI_ICON_{name} "' + "".join(f"\\x{b:02X}" for b in chr(code).encode()) + '"'
        for code, name, _ in icons
    )
    src = ROOT / "src"
    (src / "bistable_icons.h").write_text(
        LICENCE + ICON_HEADER.replace("@SIZE@", str(len(data))).replace("@NAMES@", names)
    )
    (src / "bistable_icons.c").write_text(
        LICENCE + f'#include "bistable_icons.h"\n\nconst uint8_t bi_icons[BI_ICONS_SIZE] = {{\n{c_bytes(data)}\n}};\n'
    )
    rust = "\n".join(
        f'/// {name.replace("_", " ").capitalize()}.\npub const {name}: &CStr = c"\\u{{{code:X}}}";'
        for code, name, _ in icons
    )
    (ROOT / "rust" / "src" / "icons.rs").write_text(RUST_HEADER + rust + "\n")
    title = lambda name: "".join(x.capitalize() for x in name.split("_"))
    widest = max(len(title(name)) for _, name, _ in icons)
    go = "\n".join(f'\tIcon{title(name).ljust(widest)} = "\\u{code:X}"' for code, name, _ in icons)
    (ROOT / "go" / "icons.go").write_text(f"package bistable\n\n// Icons to use in any text after calling UI.Icons.\nconst (\n{go}\n)\n")
    py = "\n".join(f'{name} = "\\u{code:x}"' for code, name, _ in icons)
    (ROOT / "mpy" / "bistable_icons.py").write_text(f'"""Icons to use in any text."""\n\n{py}\n')
    print(f"{len(icons)} icons, {len(data)} bytes")


HEBREW_HEADER = """#ifndef BISTABLE_HEBREW_H
#define BISTABLE_HEBREW_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BI_HEBREW_SIZE %d
/** Hebrew letters for bi_font. Use them with bi_rtl. */
extern const uint8_t bi_hebrew[BI_HEBREW_SIZE];

#ifdef __cplusplus
}
#endif

#endif
"""


def make_hebrew():
    lines = [x for x in (ROOT / "fonts" / "hebrew.txt").read_text().splitlines() if not x.startswith("# ")]
    letters = {}
    for i in range(0, len(lines), 8):
        rows = [x.replace(".", "0").replace("#", "1") for x in lines[i + 1 : i + 8]]
        if [len(row) for row in rows] != [8] * 7:
            sys.exit(f"{lines[i]} has a row of the wrong width")
        letters[int(lines[i].split()[0], 16)] = (pack(rows, 8),)
    data = blob(letters, False)
    src = ROOT / "src"
    (src / "bistable_hebrew.h").write_text(LICENCE + HEBREW_HEADER % len(data))
    (src / "bistable_hebrew.c").write_text(
        LICENCE + f'#include "bistable_hebrew.h"\n\nconst uint8_t bi_hebrew[BI_HEBREW_SIZE] = {{\n{c_bytes(data)}\n}};\n'
    )
    text = "\n".join(f'    b"{"".join(f"\\x{b:02x}" for b in data[i : i + 20])}"' for i in range(0, len(data), 20))
    (ROOT / "mpy" / "bistable_hebrew.py").write_text(
        f'"""Hebrew letters: ``ui.font(bistable_hebrew.FONT)``, then ``ui.rtl()``."""\n\nFONT = (\n{text}\n)\n'
    )
    print(f"{len(letters)} letters, {len(data)} bytes")


def bdf(size, lang):
    CACHE.mkdir(parents=True, exist_ok=True)
    name = f"fusion-pixel-{size}px-monospaced-{lang}.bdf"
    path = CACHE / name
    if not path.exists():
        archive = CACHE / f"{size}px.zip"
        if archive.exists():
            data = archive.read_bytes()
        else:
            with urllib.request.urlopen(URL.format(v=VERSION, n=size)) as r:
                data = r.read()
        if hashlib.sha256(data).hexdigest() != SHA256[size]:
            sys.exit(f"the {size}px font download does not match its checksum")
        archive.write_bytes(data)
        path.write_bytes(zipfile.ZipFile(io.BytesIO(data)).read(name))
    return path.read_text()


def glyphs(size, lang, wanted, cell, baseline):
    width, height = cell
    found = {}
    for part in bdf(size, lang).split("STARTCHAR ")[1:]:
        lines = part.splitlines()
        code = next(int(x.split()[1]) for x in lines if x.startswith("ENCODING"))
        if code not in wanted:
            continue
        w, h, x, y = (int(v) for v in next(s for s in lines if s.startswith("BBX")).split()[1:])
        advance = int(next(s for s in lines if s.startswith("DWIDTH")).split()[1])
        rows = lines[lines.index("BITMAP") + 1 : lines.index("ENDCHAR")]
        grid = [["0"] * width for _ in range(height)]
        left, top = x + (width - max(size, advance)) // 2, baseline - y - h
        for j, row in enumerate(rows[:h]):
            bits = bin(int(row, 16) | 1 << len(row) * 4)[3:]
            for i in range(w):
                if bits[i] == "1" and 0 <= top + j < height and 0 <= left + i < width:
                    grid[top + j][left + i] = "1"
        found[code] = pack(["".join(r) for r in grid], width)
    return found


def common(lang):
    codec, ranges = {
        "zh_hans": ("gb2312", ((0xB0, 0xD7),)),
        "zh_tw": ("big5", ((0xA4, 0xC6),)),
        "ja": ("euc_jp", ((0xA4, 0xA5), (0xB0, 0xCF))),
        "ko": ("euc_kr", ((0xB0, 0xC8),)),
    }[lang]
    tails = [*range(0x40, 0x7F), *range(0xA1, 0xFF)] if codec == "big5" else range(0xA1, 0xFF)
    text = ""
    for lo, hi in ranges:
        for a in range(lo, hi + 1):
            text += "".join(bytes([a, b]).decode(codec, "ignore") for b in tails)
    return text + "、。「」『』【】ー！（），：；？"


def make_cjk(args):
    text = args.text + "".join(Path(f).read_text() for f in args.files)
    if args.common:
        text += common(args.lang)
    wanted = {ord(c) for c in text if ord(c) > 0xFF and not 0xE000 <= ord(c) <= 0xF8FF}
    small = glyphs(8, args.lang, wanted, SMALL, 6)
    large = {} if args.small else glyphs(12, args.lang, wanted, LARGE, 11)
    missing = "".join(chr(c) for c in sorted(wanted - set(small)))
    if missing:
        print(f"not in the font: {missing}", file=sys.stderr)
    data = blob({c: (small[c], large.get(c, bytes(28))) for c in small}, not args.small)
    out = Path(args.out)
    if out.suffix == ".bin":
        out.write_bytes(data)
    else:
        out.write_text(
            f"/* {NOTICE} */\n#include <stdint.h>\n\n"
            f"static const uint8_t {args.name}[{len(data)}] = {{\n{c_bytes(data)}\n}};\n"
        )
    print(f"{len(small)} characters, {len(data)} bytes")


SMOOTH_HEADER = """#ifndef BISTABLE_SMOOTH_H
#define BISTABLE_SMOOTH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BI_SMOOTH_SIZE %d
extern const uint8_t bi_smooth[BI_SMOOTH_SIZE];

#ifdef __cplusplus
}
#endif

#endif
"""


def pack_field(levels, w):
    """One byte per row says where its first and last lit cells are, then 4 bits for each cell between."""
    out, before = b"", None
    for at in range(0, len(levels), w):
        row = levels[at : at + w]
        lit = [i for i, level in enumerate(row) if level]
        if row == before:
            out += bytes([0x20])
        elif not lit:
            out += bytes([0x10])
        else:
            cells = row[lit[0] : lit[-1] + 1] + [0]
            out += bytes([lit[0] << 4 | lit[-1]])
            out += bytes(a << 4 | b for a, b in zip(cells[::2], cells[1::2]))
        before = row
    return out


def pack_smooth(fields):
    packed = [pack_field(levels, 14 if i < 97 else 16) for i, levels in enumerate(fields)]
    at, starts = 8 + 2 * len(packed), []
    for part in [*packed, b""]:
        starts.append(at)
        at += len(part)
    return b"BF" + bytes([3, 0]) + struct.pack(f">H{len(starts)}H", len(packed), *starts) + b"".join(packed)


def unpack_smooth(data):
    fields = []
    for i in range(struct.unpack_from(">H", data, 4)[0]):
        at, w, h = struct.unpack_from(">H", data, 6 + 2 * i)[0], *((14, 20) if i < 97 else (16, 14))
        levels, row = [], []
        for _ in range(h):
            first, last = data[at] >> 4, data[at] & 15
            at += 1
            if first > last:
                row = row if first == 2 else [0] * w
            else:
                size = (last - first) // 2 + 1
                cells = [level for byte in data[at : at + size] for level in (byte >> 4, byte & 15)]
                row = [0] * first + cells[: last - first + 1] + [0] * (w - 1 - last)
                at += size
            levels += row
        fields.append(levels)
    return fields


def built_letters():
    text = (ROOT / "src" / "bistable_smooth.c").read_text()
    return unpack_smooth(bytes(int(x, 16) for x in re.findall(r"0x([0-9A-F]{2}),", text)))[:97]


def letters(path, fine, field):
    import numpy as np
    from PIL import Image, ImageDraw, ImageFont

    font = ImageFont.truetype(path, 1000)
    cap = -font.getbbox("H", anchor="ls")[1]
    advance = font.getlength("H")
    high, wide = 13.7 * fine / cap, 11.2 * fine / advance
    pad = 4 * fine
    out = []
    for code in [*range(32, 127), 0xB0, 0xB5]:
        big = Image.new("L", (1000, 1600))
        ImageDraw.Draw(big).text((200, 1100), chr(code), font=font, fill=255, anchor="ls")
        small = big.resize((round(1000 * wide), round(1600 * high)), Image.LANCZOS)
        cell = Image.new("L", (14 * fine + 2 * pad, 20 * fine + 2 * pad))
        cell.paste(small, (round(pad + 6 * fine - (200 + advance / 2) * wide), round(pad + 14.85 * fine - 1100 * high)))
        shape = np.array(cell)[pad:-pad, pad:-pad] > 127
        out.append(field(shape, 14, 20))
    return out


def make_smooth(path):
    import numpy as np
    from scipy.ndimage import distance_transform_edt
    from signs import SIGNS, draw

    fine = 32

    def field(shape, w, h):
        far = distance_transform_edt(shape) - distance_transform_edt(~shape)
        edge = fine // 2 - 1
        rows = [[far[y * fine + edge : y * fine + edge + 2, x * fine + edge : x * fine + edge + 2].mean() / fine
                 for x in range(w)] for y in range(h)]
        return np.clip(np.round(7.5 + 4 * np.array(rows)), 0, 15).astype(int).ravel().tolist()

    out = letters(path, fine, field) if path else built_letters()
    signs = read_icons()
    if len(signs) != len(SIGNS):
        sys.exit("tools/signs.py and fonts/icons.txt list different icons")
    for i in range(len(signs)):
        out.append(field(np.array(draw(i, fine)) > 127, 16, 14))
    data = pack_smooth(out)
    (ROOT / "src" / "bistable_smooth.h").write_text(LICENCE + SMOOTH_HEADER % len(data))
    notice = (
        "Icons: Copyright (c) 2026 Vincent Koc. Letters: Copyright 2020 The JetBrains Mono Project Authors,\n"
        " * see fonts/OFL-JetBrainsMono.txt. SPDX-License-Identifier: MIT AND OFL-1.1"
    )
    (ROOT / "src" / "bistable_smooth.c").write_text(
        f'/* {notice} */\n#include "bistable_smooth.h"\n\nconst uint8_t bi_smooth[BI_SMOOTH_SIZE] = {{\n{c_bytes(data)}\n}};\n'
    )
    print(f"{len(data):,} bytes")


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("icons")
    sub.add_parser("hebrew")
    cjk = sub.add_parser("cjk")
    cjk.add_argument("files", nargs="*")
    cjk.add_argument("--lang", choices=LANGS, required=True)
    cjk.add_argument("--name", default="cjk_font")
    cjk.add_argument("--out", required=True)
    cjk.add_argument("--text", default="")
    cjk.add_argument("--common", action="store_true")
    cjk.add_argument("--small", action="store_true")
    smooth = sub.add_parser("smooth")
    smooth.add_argument("font", nargs="?")
    args = parser.parse_args()
    if args.command == "icons":
        make_icons()
    elif args.command == "hebrew":
        make_hebrew()
    elif args.command == "smooth":
        make_smooth(args.font)
    else:
        make_cjk(args)


if __name__ == "__main__":
    main()
