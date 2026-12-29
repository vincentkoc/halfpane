"""Turns a PNG or JPEG into a picture for hp_image.

uv run --with pillow tools/image.py photo.jpg photo.h --size 200x150
uv run --with pillow tools/image.py photo.jpg photo.h --size 800x480 --fill --for six

--for any      color, dithered on the device for whatever screen it has (the default)
--for gray     one byte per pixel, dithered on the device, half the size of color
--for epaper   black and white, dithered here
--for gray4    four grays, dithered here
--for red      black, white and red, dithered here
--for four     black, white, yellow and red, dithered here
--for six      six-color e-paper, dithered here

Pictures dithered here look best and are shown dot for dot, so give --size in panel pixels.
The output is a C header, a Python module or raw bytes, going by its name: .h, .py or .bin.
"""

import argparse
import pathlib
import re

from PIL import Image, ImageEnhance, ImageFilter, ImageOps

REAL = [(0, 0, 0), (255, 255, 255), (240, 205, 30), (200, 40, 35), (90, 90, 90), (40, 80, 180), (50, 130, 80), (170, 170, 170)]
USES = {"epaper": (0, 1), "gray4": (0, 1, 4, 7), "red": (0, 1, 3), "four": (0, 1, 2, 3), "six": (0, 1, 2, 3, 5, 6)}


def main():
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("source")
    ask.add_argument("out")
    ask.add_argument("--size", default="160x120", help="WIDTHxHEIGHT in pixels")
    ask.add_argument("--for", dest="use", default="any", choices=["any", "gray", *USES])
    ask.add_argument("--fill", action="store_true", help="crop to fill the size")
    ask.add_argument("--plain", action="store_true", help="leave contrast and sharpness alone")
    ask.add_argument("--name", help="name of the picture in the code")
    a = ask.parse_args()
    size = tuple(int(n) for n in a.size.lower().split("x"))
    picture = ImageOps.exif_transpose(Image.open(a.source))
    if picture.mode in ("RGBA", "LA", "P"):
        picture = picture.convert("RGBA")
        picture = Image.alpha_composite(Image.new("RGBA", picture.size, "white"), picture)
    picture = picture.convert("RGB")
    fit = ImageOps.fit if a.fill else ImageOps.contain
    picture = fit(picture, size, Image.Resampling.LANCZOS)
    if not a.plain:
        picture = ImageOps.autocontrast(picture, cutoff=(0.5, 0.5), preserve_tone=True)
        picture = picture.filter(ImageFilter.UnsharpMask(radius=1, percent=60 if a.use in ("any", "gray") else 110, threshold=2))
        if a.use in ("red", "four", "six"):
            picture = ImageEnhance.Color(picture).enhance(1.35)
    w, h = picture.size
    if a.use == "any":
        kind, data = "HP_PIC_565", bytearray()
        for r, g, b in picture.get_flattened_data() if hasattr(picture, "get_flattened_data") else picture.getdata():
            c = r >> 3 << 11 | g >> 2 << 5 | b >> 3
            data += bytes((c >> 8, c & 255))
    elif a.use == "gray":
        kind, data = "HP_PIC_GRAY", picture.convert("L").tobytes()
    else:
        codes = USES[a.use]
        if a.use in ("epaper", "gray4"):
            picture = picture.convert("L").convert("RGB")
        picture = picture.point([(v + v * v // 255) // 2 for v in range(256)] * 3)
        palette = Image.new("P", (1, 1))
        palette.putpalette([v for i in codes for v in REAL[i]] + list(REAL[codes[0]]) * (256 - len(codes)))
        dots = picture.quantize(palette=palette, dither=Image.Dither.FLOYDSTEINBERG).tobytes()
        dots = [codes[d] if d < len(codes) else codes[0] for d in dots]
        kind, data = "HP_PIC_CODES", bytearray((w + 1) // 2 * h)
        for i, code in enumerate(dots):
            x, y = i % w, i // w
            data[y * ((w + 1) // 2) + x // 2] |= code << (0 if x & 1 else 4)
    out = pathlib.Path(a.out)
    name = a.name or re.sub(r"\W", "_", out.stem)
    if out.suffix == ".bin":
        out.write_bytes(data)
    elif out.suffix == ".py":
        rows = "\n".join(f"    {bytes(data[i:i + 32])!r}" for i in range(0, len(data), 32))
        out.write_text(f"import bistable\n\n{name} = bistable.Picture(\n{rows},\n    {w}, {h}, bistable.{kind[3:]})\n")
    else:
        rows = ",\n    ".join(",".join(map(str, data[i : i + 40])) for i in range(0, len(data), 40))
        out.write_text(f"static const uint8_t {name}_px[{len(data)}] = {{\n    {rows}}};\n"
                       f"static const hp_picture {name} = {{{name}_px, {w}, {h}, {kind}, false, 0}};\n")
    print(f"{out}: {w}x{h}, {len(data)} bytes")


main()
