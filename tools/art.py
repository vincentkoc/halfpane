"""Draws the pictures in src/halfpane_art.c, dot by dot, and names them for Go, Rust and MicroPython.

uv run --with pillow tools/art.py [SHEET.png]
"""

import sys
from math import atan2, cos, degrees, hypot, pi, sin
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
LICENCE = "/* Halfpane. Copyright (c) 2026 Vincent Koc. SPDX-License-Identifier: MIT */\n"


class Grid:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.image = Image.new("1", (w, h))
        self.pen = ImageDraw.Draw(self.image)

    def box(self, x0, y0, x1, y1, on=1):
        self.pen.rectangle([x0, y0, x1, y1], fill=on)

    def frame(self, x0, y0, x1, y1):
        self.pen.rectangle([x0, y0, x1, y1], outline=1, fill=0)

    def line(self, *points, on=1, width=1):
        self.pen.line(points, fill=on, width=width)

    def shape(self, *points, on=1, edge=None):
        self.pen.polygon(points, fill=on, outline=edge)

    def disc(self, x, y, r, on=1):
        for py in range(self.h):
            for px in range(self.w):
                if (px - x) ** 2 + (py - y) ** 2 <= r * r + r * 0.6:
                    self.image.putpixel((px, py), on)

    def ring(self, x, y, r, thick=1):
        self.disc(x, y, r)
        self.disc(x, y, r - thick, 0)

    def shade(self, x0, y0, x1, y1, every=2, only=None):
        for y in range(max(y0, 0), min(y1 + 1, self.h)):
            for x in range(max(x0, 0), min(x1 + 1, self.w)):
                if only is None or self.image.getpixel((x, y)) == only:
                    self.image.putpixel((x, y), int((x + y) % every == 0))

    def rows(self, x, y, *rows):
        for j, row in enumerate(rows):
            for i, c in enumerate(row):
                if c != " ":
                    self.image.putpixel((x + i, y + j), int(c == "#"))


def metronome(i):
    g = Grid(25, 28)
    g.shape((8, 3), (16, 3), (21, 27), (3, 27))
    g.shape((10, 6), (14, 6), (16, 18), (8, 18), on=0)
    g.box(5, 24, 19, 24, 0)
    tip = [(2, 3), (12, 0), (22, 3)][i]
    g.line(12, 19, *tip, on=0, width=3)
    g.line(12, 19, *tip)
    x, y = 12 + (tip[0] - 12) * 5 // 8, 19 + (tip[1] - 19) * 5 // 8
    g.box(x - 2, y - 1, x + 2, y + 2)
    return g


def tape(i):
    g = Grid(33, 22)
    g.box(1, 0, 31, 21)
    g.box(0, 1, 32, 20)
    g.box(2, 2, 30, 14, 0)
    g.box(4, 4, 28, 4)
    g.shade(4, 6, 28, 6)
    for x in (9, 23):
        g.disc(x, 10, 4)
        g.disc(x, 10, 2, 0)
        for k in range(3):
            a = pi * (2 * k / 3 + i / 6)
            g.image.putpixel((round(x + 2 * cos(a)), round(10 + 2 * sin(a))), 1)
    g.box(14, 9, 18, 12)
    g.shape((8, 21), (10, 17), (22, 17), (24, 21), on=0)
    g.shade(10, 18, 22, 20)
    return g


def plug(_):
    g = Grid(13, 40)
    g.box(5, 0, 7, 1)
    g.box(4, 2, 8, 4)
    g.box(5, 5, 7, 6)
    for y in (7, 11, 15):
        g.box(4, y, 8, y)
    g.box(4, 8, 4, 18)
    g.box(8, 8, 8, 18)
    g.box(2, 19, 10, 20)
    g.shade(2, 21, 10, 28)
    g.box(2, 21, 2, 28)
    g.box(10, 21, 10, 28)
    g.box(3, 29, 9, 33)
    for y in range(34, 40):
        g.box(5, y, 7, y)
        g.image.putpixel((5 + y % 3, y), 0)
    return g


def cup(i):
    g = Grid(27, 26)
    g.ring(20, 16, 5, 2)
    g.box(3, 10, 20, 19)
    g.box(4, 20, 19, 21)
    g.box(6, 22, 17, 22)
    g.box(5, 12, 5, 18, 0)
    g.box(0, 24, 24, 25)
    for k, x in enumerate((7, 12, 17)):
        for y in range(7):
            g.image.putpixel((x + (0, 1, 1, 0, 0, -1)[(y + i * 2 + k * 3) % 6], y + (k & 1)), 1)
    return g


def plant(i):
    g = Grid(25, 30)
    g.box(5, 20, 19, 22)
    g.shape((6, 23), (18, 23), (16, 29), (8, 29))
    g.box(9, 25, 9, 27, 0)
    if i == 0:
        g.line(12, 19, 12, 11, 15, 8, 18, 8, 20, 11)
        g.rows(18, 10, "  ##", " ###", "### ", "##  ")
        g.rows(5, 14, " ### ", "#####", "##   ", "#    ")
        g.line(9, 15, 12, 17)
    if i >= 1:
        g.line(12, 19, 12, 8)
        g.rows(13, 9, "  #####", " ######", "###### ", "####   ")
        g.rows(4, 12, "#####   ", "######  ", " ###### ", "   #### ")
    if i >= 2:
        g.rows(13, 2, "   ####", "  #####", " ###### ", "####### ", " ####  ")
        g.rows(3, 4, " ####  ", "###### ", "########", " #######", "   #### ")
        g.rows(10, 0, " ## ", "####", "####", " ## ")
    return g


def hourglass(i):
    g = Grid(19, 28)
    g.box(0, 0, 18, 2)
    g.box(0, 25, 18, 27)
    for y in range(3, 25):
        d = abs(y - 13.5)
        half = max(1, min(7, round(d * 0.9)))
        inside = y - 3 >= 2 + i * 3 if y < 14 else 24 - y < 1 + i * 3
        g.box(9 - half, y, 9 + half, y, 0)
        if inside:
            g.shade(9 - half + 1, y, 9 + half - 1, y) if y < 14 else g.box(9 - half + 1, y, 9 + half - 1, y)
        g.box(9 - half, y, 9 - half, y)
        g.box(9 + half, y, 9 + half, y)
    if i < 3:
        for y in range(14, 25, 2):
            g.image.putpixel((9, y), 1)
    return g


def bulb(i):
    g = Grid(29, 30)
    x = 14
    if i:
        g.disc(x, 12, 7)
        g.box(x - 4, 17, x + 4, 21)
        g.rows(x - 4, 9, "#.#.#.#.#".replace(".", "0"), "#0#0#0#0#")
        g.line(x - 4, 9, x - 2, 13, x, 9, x + 2, 13, x + 4, 9, on=0)
        for k in range(8):
            a = pi * (0.75 + k * 1.5 / 7)
            g.line(round(x + 10 * cos(a)), round(12 + 10 * sin(a)), round(x + 12 * cos(a)), round(12 + 12 * sin(a)))
    else:
        g.ring(x, 12, 7)
        g.box(x - 4, 17, x + 4, 21)
        g.box(x - 3, 17, x + 3, 20, 0)
        g.line(x - 3, 10, x - 1, 14, x, 11, x + 1, 14, x + 3, 10)
    for y in (22, 24, 26):
        g.box(x - 4, y, x + 4, y)
    g.box(x - 2, 28, x + 2, 28)
    return g


def fan(i):
    g = Grid(27, 30)
    g.ring(13, 13, 13)
    for k in range(3):
        a = pi * (2 * k / 3 + i * 2 / 9)
        for far in range(3, 11):
            turn = a + far * 0.05
            g.disc(round(13 + far * cos(turn)), round(13 + far * sin(turn)), 1 + (far > 5))
    g.disc(13, 13, 3, 0)
    g.disc(13, 13, 2)
    g.box(11, 27, 15, 27)
    g.box(5, 28, 21, 29)
    return g


def dice(i):
    g = Grid(25, 25)
    g.box(1, 0, 23, 24)
    g.box(0, 1, 24, 23)
    g.box(2, 2, 22, 22, 0)
    spots = {1: "c", 2: "ai", 3: "aci", 4: "agdi", 5: "agcdi", 6: "agdibh"}[i + 1]
    where = dict(a=(7, 6), b=(7, 12), d=(7, 18), c=(12, 12), g=(17, 6), h=(17, 12), i=(17, 18))
    for s in spots:
        g.disc(*where[s], 2)
    return g


def speaker(i):
    g = Grid(31, 30)
    g.box(6, 0, 24, 27)
    g.disc(15, 6, 3, 0)
    g.disc(15, 6, 1)
    g.disc(15, 18, 7, 0)
    g.disc(15, 18, 5)
    g.disc(15, 18, 2, 0)
    g.box(8, 28, 10, 29)
    g.box(20, 28, 22, 29)
    for k in range(i):
        for side in (-1, 1):
            x = 15 + side * (11 + k * 3)
            g.box(x, 15 - k * 2, x, 21 + k * 2)
    return g


def moon(i):
    g = Grid(25, 25)
    r = 12
    for y in range(-r, r + 1):
        half = (r * r + r * 0.6 - y * y) ** 0.5
        for x in range(-r, r + 1):
            if abs(x) > half:
                continue
            edge = half * cos(2 * pi * i / 8)
            lit = x > edge if i < 4 else x < -edge if i > 4 else True
            if lit and i:
                g.image.putpixel((12 + x, 12 + y), 1)
            elif (x + y) % 4 == 0 and (x - y) % 4 == 0 or abs(x) + 1 > half:
                g.image.putpixel((12 + x, 12 + y), 1)
    for x, y, s in ((9, 8, 2), (15, 14, 2), (11, 17, 1), (16, 7, 1)):
        for py in range(y, y + s):
            for px in range(x, x + s):
                g.image.putpixel((px, py), 0)
    return g


def cat(i):
    g = Grid(29, 26)
    g.shape((3, 1), (3, 12), (11, 5))
    g.shape((25, 1), (25, 12), (17, 5))
    g.shape((5, 5), (5, 9), (8, 6), on=0)
    g.shape((23, 5), (23, 9), (20, 6), on=0)
    g.disc(14, 14, 11)
    for x in (9, 19):
        if i:
            g.box(x - 2, 13, x + 2, 13, 0)
        else:
            g.disc(x, 13, 2, 0)
            g.box(x, 12, x, 14)
    g.rows(12, 17, "00000", " 000 ", "  0  ", "00 00".replace("0", "0"))
    for y in (16, 19):
        g.box(0, y, 4, y)
        g.box(24, y, 28, y)
        g.box(4, y, 6, y, 0)
        g.box(22, y, 24, y, 0)
    return g


def printer(i):
    g = Grid(29, 28)
    g.frame(0, 0, 28, 27)
    g.frame(1, 1, 27, 26)
    g.box(2, 22, 26, 25)
    g.box(4, 23, 8, 24, 0)
    g.box(24, 23, 24, 24, 0)
    top = (18, 14, 10)[i]
    g.box(4, 20, 24, 20)
    for y in range(top, 20):
        half = 6 if y > 13 else 4
        g.box(14 - half, y, 14 + half, y, 0 if y % 2 else 1)
        g.image.putpixel((14 - half, y), 1)
        g.image.putpixel((14 + half, y), 1)
    x = (10, 17, 13)[i]
    g.box(2, top - 7, 26, top - 7)
    g.box(x - 2, top - 9, x + 2, top - 4)
    g.box(x - 1, top - 3, x + 1, top - 3)
    g.box(x, top - 2, x, top - 1)
    return g


def camera(i):
    g = Grid(31, 24)
    g.box(9, 0, 21, 5)
    g.box(1, 4, 29, 23)
    g.box(0, 5, 30, 22)
    g.box(2, 9, 28, 9, 0)
    g.disc(15, 14, 7, 0)
    g.disc(15, 14, 6)
    g.disc(15, 14, (4, 1)[i], 0)
    g.disc(15, 14, (2, 0)[i])
    g.box(24, 6, 26, 7, 0)
    g.box(3, 2, 6, 3)
    return g


class Traced(Grid):
    """A shape given by a rule on its own scale. A dot is on when the shape covers half of it."""

    def __init__(self, w, h, across, down, inside, fine=8):
        super().__init__(w, h)
        for y in range(h):
            for x in range(w):
                hits = sum(inside((x + (i + 0.5) / fine) * across / w, (y + (j + 0.5) / fine) * down / h)
                           for j in range(fine) for i in range(fine))
                self.image.putpixel((x, y), int(hits * 2 >= fine * fine))


def within(x, y, x0, y0, x1, y1):
    return x0 <= x < x1 and y0 <= y < y1


def rounded(x, y, x0, y0, x1, y1, r, corners):
    if not within(x, y, x0, y0, x1, y1):
        return False
    side = ("n" if y < y0 + r else "s" if y > y1 - r else "") + ("w" if x < x0 + r else "e" if x > x1 - r else "")
    if side not in corners.split():
        return True
    return hypot(x - (x0 + r if "w" in side else x1 - r), y - (y0 + r if "n" in side else y1 - r)) <= r


def stroke(x, y, x0, y0, x1, y1, thick):
    dx, dy = x1 - x0, y1 - y0
    t = max(0, min(1, ((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy)))
    return hypot(x - x0 - t * dx, y - y0 - t * dy) <= thick / 2


def enclosed(x, y, *corners):
    odd = False
    for (x0, y0), (x1, y1) in zip(corners, corners[1:] + corners[:1]):
        if (y0 > y) != (y1 > y) and x < x0 + (y - y0) * (x1 - x0) / (y1 - y0):
            odd = not odd
    return odd


def ce(_):
    def inside(x, y):
        middle = 10 if x < 14 else 27
        letter = 7 <= hypot(x - middle, y - 10) <= 10 and x <= middle + 1
        return letter or within(x, y, 19.5, 8.5, 26, 11.5)
    return Traced(45, 32, 28, 20, inside)


def ukca(_):
    def inside(x, y):
        if x < 82 and y < 82:
            return rounded(x, y, 0, 0, 82, 82, 22, "sw se") and not rounded(x, y, 19, -9, 63, 63, 6, "sw se")
        if x < 82:
            return rounded(x, y, 0, 96, 82, 178, 22, "nw sw") and not rounded(x, y, 19, 115, 99, 159, 6, "nw sw")
        if y < 82:
            return 96 <= x < 115 or enclosed(x, y, (115, 30), (150, 0), (178, 0), (131, 40), (178, 82), (150, 82), (115, 51))
        return rounded(x, y, 96, 96, 178, 178, 22, "nw ne") and not (
            rounded(x, y, 115, 115, 159, 141, 6, "nw ne") or within(x, y, 115, 159, 159, 178))
    return Traced(32, 32, 178, 178, inside)


def fcc(_):
    def inside(x, y):
        far, turn = hypot(x - 149, y - 93.5), abs(degrees(atan2(y - 93.5, x - 149)))
        return (74 <= far <= 93.5 and turn >= 35 or 34.5 <= far <= 53.5 and turn >= 37
                or within(x, y, 0, 2, 19, 185 - x * 0.65) or within(x, y, 0, 2, 79 - (y - 2) * 0.74, 21)
                or within(x, y, 0, 84, 60, 103))
    return Traced(39, 32, 226, 187, inside)


def ccc(_):
    def inside(x, y):
        ring = hypot((x - 120) / 120, (y - 94.5) / 94.5) <= 1 < hypot((x - 120) / 112, (y - 94.5) / 86.5)
        letters = any(37 <= hypot(x - c, y - 94.5) <= 53 and x <= c - 3 for c in (104, 142, 180))
        return ring or letters
    return Traced(41, 32, 240, 189, inside)


def kc(_):
    def inside(x, y):
        down = y - 353
        far = hypot(x - 399, down) if x < 399 else abs(down)
        if x >= 411 and (-353 <= down <= -197 or 88 <= down <= 244):
            return True
        if x >= 110 and far <= 308:
            return 197 <= far <= 244 or 87 <= far <= 134
        if within(x, y, 45, 47, 110, 660):
            return False
        return x < 157 or far <= 353
    return Traced(26, 40, 456, 706, inside)


def weee(_):
    g = Grid(33, 48)
    g.line(0, 0, 32, 34)
    g.line(32, 0, 0, 34)
    g.box(7, 6, 26, 6)
    g.box(12, 3, 21, 3)
    g.box(10, 4, 11, 4)
    g.box(22, 4, 23, 4)
    g.box(9, 5, 9, 5)
    g.box(24, 5, 24, 5)
    g.box(15, 2, 18, 2)
    g.line(9, 7, 11, 29)
    g.line(24, 7, 22, 26)
    g.box(11, 29, 20, 29)
    g.box(14, 11, 19, 12)
    g.box(11, 30, 13, 31)
    g.disc(22, 29, 3)
    g.disc(22, 29, 1, 0)
    g.box(22, 29, 22, 29)
    g.box(3, 41, 29, 47)
    return g


ART = [("metronome", metronome, 3), ("tape", tape, 4), ("plug", plug, 1), ("cup", cup, 3), ("plant", plant, 3),
       ("hourglass", hourglass, 4), ("bulb", bulb, 2), ("fan", fan, 3), ("dice", dice, 6), ("speaker", speaker, 3),
       ("moon", moon, 8), ("cat", cat, 2), ("printer", printer, 3), ("camera", camera, 2)]
MARKS = [("ce", ce, "CE, for the European Union"), ("ukca", ukca, "UKCA, for Great Britain"),
         ("fcc", fcc, "FCC, for the United States"), ("ccc", ccc, "CCC, for China"), ("kc", kc, "KC, for South Korea"),
         ("weee", weee, "Do not put in the bin, for the European Union")]

HEADER = """#ifndef HALFPANE_ART_H
#define HALFPANE_ART_H

#include "halfpane.h"

#ifdef __cplusplus
extern "C" {
#endif

@NAMES@

/*
 * Certification marks for a settings page. A mark is a legal claim about the finished product, and Halfpane
 * itself is not certified. Only show one your product has earned, and see "Certification marks" in the guide.
 */
@MARKS@

#ifdef __cplusplus
}
#endif

#endif
"""


RUST = """//! Drawings for [`Frame::art`](crate::Frame::art), made by `tools/art.py`.
use crate::{sys, Drawing};
use core::marker::PhantomData;

extern "C" {
@STATICS@
}

fn built_in(raw: &'static sys::Drawing) -> Drawing<'static> {
    Drawing {
        raw: *raw,
        borrow: PhantomData,
    }
}
"""


def c_rows(data):
    return "\n".join("    " + " ".join(f"0x{b:02X}," for b in data[i : i + 16]) for i in range(0, len(data), 16))


def main():
    code, names, sheet, total = "", "", [], 0
    go, statics, rust, python = "", "", "", ""
    for name, draw, frames in ART:
        shots = [draw(i).image for i in range(frames)]
        w, h = shots[0].size
        data = b"".join(s.tobytes() for s in shots)
        code += f"\nstatic const uint8_t {name}_dots[] = {{\n{c_rows(data)}\n}};\nconst hp_drawing hp_art_{name} = {{{name}_dots, {w}, {h}, {frames}}};\n"
        names += f"/** {name.capitalize()}, {frames} frame{'s' * (frames > 1)}. */\nextern const hp_drawing hp_art_{name};\n"
        title, count = name.capitalize(), f"{frames} frame{'s' * (frames > 1)}"
        go += f"\n// Art{title} has {count}.\nfunc Art{title}() *Drawing {{ return &Drawing{{c: C.hp_art_{name}}} }}\n"
        statics += f"    static hp_art_{name}: sys::Drawing;\n"
        rust += f"\n/// {title}, {count}.\npub fn {name}() -> Drawing<'static> {{\n    // SAFETY: constant data in the C core.\n    unsafe {{ built_in(&hp_art_{name}) }}\n}}\n"
        python += f"{name.upper()} = ({data!r}, {w}, {h}, {frames})\n"
        sheet.append(shots)
        total += len(data)
    marks, marks_python, marks_total = "", "", 0
    for name, draw, about in MARKS:
        image = draw(0).image
        (w, h), data = image.size, image.tobytes()
        rule = "Only show it on a product that has earned it."
        code += f"\nstatic const uint8_t {name}_dots[] = {{\n{c_rows(data)}\n}};\nconst hp_drawing hp_cert_{name} = {{{name}_dots, {w}, {h}, 1}};\n"
        marks += f"/** {about}. */\nextern const hp_drawing hp_cert_{name};\n"
        go += f"\n// Cert{name.upper()} is {about}. {rule}\nfunc Cert{name.upper()}() *Drawing {{ return &Drawing{{c: C.hp_cert_{name}}} }}\n"
        statics += f"    static hp_cert_{name}: sys::Drawing;\n"
        rust += f"\n/// {about}. {rule}\npub fn cert_{name}() -> Drawing<'static> {{\n    // SAFETY: constant data in the C core.\n    unsafe {{ built_in(&hp_cert_{name}) }}\n}}\n"
        marks_python += f"{name.upper()} = ({data!r}, {w}, {h}, 1)\n"
        sheet.append([image])
        marks_total += len(data)
    (SRC / "halfpane_art.c").write_text(LICENCE + '#include "halfpane_art.h"\n' + code)
    (SRC / "halfpane_art.h").write_text(LICENCE + HEADER.replace("@NAMES@", names.rstrip()).replace("@MARKS@", marks.rstrip()))
    (ROOT / "go" / "art.go").write_text('// Code generated by tools/art.py; DO NOT EDIT.\n\npackage bistable\n\n// #include "glue.h"\nimport "C"\n' + go)
    (ROOT / "rust" / "src" / "art.rs").write_text(RUST.replace("@STATICS@", statics.rstrip()) + rust)
    (ROOT / "mpy" / "bistable_art.py").write_text('"""Drawings for UI.art, made by tools/art.py."""\n\n' + python)
    (ROOT / "mpy" / "bistable_certs.py").write_text(
        '"""Certification marks for UI.art, made by tools/art.py.\n\nA mark is a legal claim about the finished product. Only show one your product has earned.\n"""\n\n' + marks_python)
    print(f"{len(ART)} drawings, {total:,} bytes. {len(MARKS)} marks, {marks_total:,} bytes")
    if len(sys.argv) > 1:
        k = 4
        out = Image.new("L", (8 * 46 * k, 11 * 50 * k), 235)
        x = y = 0
        for shots in sheet:
            if x + len(shots) > 8:
                x, y = 0, y + 1
            for s in shots:
                big = s.convert("L").point(lambda v: 235 - v * 215 // 255).resize((s.width * k, s.height * k), Image.NEAREST)
                out.paste(big, (x * 46 * k + 8, y * 50 * k + 8))
                x += 1
        out.save(sys.argv[1])


main()
