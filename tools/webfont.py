# /// script
# requires-python = ">=3.10"
# dependencies = ["fonttools", "brotli"]
# ///
"""Turn the font inside src/bistable.c and the small icons into site/bistable.woff2."""

import re
import sys
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from font import read_icons  # noqa: E402

DOT = 100
EXTRA = {
    "p": (".....", ".....", "####.", "#...#", "#...#", "#...#", "####.", "#....", "#...."),
    "q": (".....", ".....", ".####", "#...#", "#...#", "#...#", ".####", "....#", "....#"),
    "g": (".....", ".....", ".####", "#...#", "#...#", "#...#", ".####", "....#", ".###."),
    "y": (".....", ".....", "#...#", "#...#", "#...#", "#...#", ".####", "....#", ".###."),
    "j": ("...#.", ".....", "..##.", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."),
    ",": (".....", ".....", ".....", ".....", ".....", "..#..", "..#..", ".#...", "....."),
    "’": ("..#..", "..#..", ".#...", ".....", ".....", ".....", "....."),
    "×": (".....", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "....."),
    "→": (".....", "..#..", "...#.", "#####", "...#.", "..#..", "....."),
    "…": (".....", ".....", ".....", ".....", ".....", ".....", "#.#.#"),
}


def outline(rows, width):
    pen = TTGlyphPen(None)
    for y, row in enumerate(rows):
        x = 0
        while x < width:
            start = x
            while x < width and row[x] == "#":
                x += 1
            if x > start:
                left, right, top = start * DOT, x * DOT, (7 - y) * DOT
                pen.moveTo((left, top - DOT))
                pen.lineTo((left, top))
                pen.lineTo((right, top))
                pen.lineTo((right, top - DOT))
                pen.closePath()
            x += 1
    return pen.glyph()


def bits(value, width):
    return f"{value:0{width}b}".replace("0", ".").replace("1", "#")


def main():
    source = (ROOT / "src" / "bistable.c").read_text()
    table = source[source.index("font5[97][7]") :]
    rows = re.findall(r"\{([^{}]+)\}", table[: table.index("};")])
    glyphs, widths, cmap = {".notdef": outline([], 0)}, {".notdef": (600, 0)}, {}

    def add(char, art, width):
        name = f"u{ord(char):04X}"
        glyphs[name] = outline(art, width)
        widths[name] = ((width + (width == 5)) * DOT, 0)
        cmap[ord(char)] = name

    for i, row in enumerate(rows[:96]):
        char = chr(32 + i) if i < 95 else "°"
        add(char, [bits(int(v, 0), 5) for v in row.split(",") if v.strip()], 5)
    for char, art in EXTRA.items():
        add(char, art, 5)
    for code, _, (small, _) in read_icons():
        add(chr(code), [bits(b, 8) for b in small], 8)
    build = FontBuilder(9 * DOT, isTTF=True)
    build.setupGlyphOrder(list(glyphs))
    build.setupCharacterMap(cmap)
    build.setupGlyf(glyphs)
    build.setupHorizontalMetrics({n: (w, glyphs[n].xMin if glyphs[n].numberOfContours else 0) for n, (w, _) in widths.items()})
    build.setupHorizontalHeader(ascent=8 * DOT, descent=-2 * DOT)
    build.setupNameTable({"familyName": "Bistable", "styleName": "Regular"})
    build.setupOS2(sTypoAscender=8 * DOT, sTypoDescender=-2 * DOT, usWinAscent=8 * DOT, usWinDescent=2 * DOT)
    build.setupPost()
    build.font.flavor = "woff2"
    out = ROOT / "site" / "bistable.woff2"
    build.save(out)
    print(f"{len(cmap)} glyphs, {out.stat().st_size} bytes")


main()
