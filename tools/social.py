"""Draw the 1200 x 630 share card for every site language.

    python3 tools/social.py

Needs Pillow. Fonts are downloaded once into .scratch/fonts and checked
against pinned hashes. The card copy lives in tools/social.json and the
widget panel in tools/social-widgets.png. Each card is written to
site/social/ with the first 12 hex digits of its SHA-256 in the name, and
old cards are removed. Then run node tools/site.mjs so the pages point at
the new files.
"""
import hashlib
import io
import json
import urllib.request
import zipfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONTS = ROOT / ".scratch" / "fonts"
GOOGLE = "https://raw.githubusercontent.com/google/fonts/d50d12f162efc7bde4ce60f64b03949c56c9f317/ofl/"
JETBRAINS = ("https://github.com/JetBrains/JetBrainsMono/releases/download/v2.304/JetBrainsMono-2.304.zip",
             "6f6376c6ed2960ea8a963cd7387ec9d76e3f629125bc33d1fdcd7eb7012f7bbf")
CJK = {
    "zh-CN": ("notosanssc/NotoSansSC%5Bwght%5D.ttf", "a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da"),
    "zh-TW": ("notosanstc/NotoSansTC%5Bwght%5D.ttf", "864727d210d54f2537bbe23b3a839436c3992af72de9322af5270897246bd44f"),
    "ja": ("notosansjp/NotoSansJP%5Bwght%5D.ttf", "c2f3b4d463500a2ddcd3849cded1fceeb9fd6d1c32e6cbecd568453ba50fc68f"),
    "ko": ("notosanskr/NotoSansKR%5Bwght%5D.ttf", "194018e6b2b293a7964f037b25c0249ce1418bc9ab3c971060a03aa57861e252"),
}
W, H = 1200, 630
BLACK, INK, QUIET, MINT = (7, 7, 10), (240, 239, 230), (156, 159, 170), (108, 221, 170)
TEXT_WIDTH = 510


def fetch(url, sha):
    data = urllib.request.urlopen(url, timeout=120).read()
    if hashlib.sha256(data).hexdigest() != sha:
        raise SystemExit(f"unexpected bytes from {url}")
    return data


def font_file(name, url, sha, member=None):
    path = FONTS / name
    if not path.exists():
        FONTS.mkdir(parents=True, exist_ok=True)
        data = fetch(url, sha)
        if member:
            data = zipfile.ZipFile(io.BytesIO(data)).read(member)
        path.write_bytes(data)
    return str(path)


def mono(weight):
    return font_file(f"JetBrainsMono-{weight}.ttf", *JETBRAINS, member=f"fonts/ttf/JetBrainsMono-{weight}.ttf")


def font(lang, size, weight):
    if lang not in CJK:
        return ImageFont.truetype(mono(weight), size)
    url, sha = CJK[lang]
    face = ImageFont.truetype(font_file(url.split("/")[0] + ".ttf", GOOGLE + url, sha), size)
    face.set_variation_by_name("Bold" if weight != "Medium" else "Regular")
    return face


def fit(lang, lines, size, weight):
    while size > 20:
        face = font(lang, size, weight)
        if max(face.getlength(line) for line in lines) <= TEXT_WIDTH:
            return face
        size -= 1
    return face


def card(lang, lines, facts):
    im = Image.new("RGB", (W, H), BLACK)
    im.paste(Image.open(ROOT / "tools" / "social-widgets.png").convert("RGB"), (620, 0))
    d = ImageDraw.Draw(im)
    s, x, y = 10, 64, 64
    d.rectangle((x + s, y + s, x + 4 * s - 1, y + 7 * s - 1), INK)
    d.rectangle((x + 5 * s, y + 4 * s, x + 7 * s - 1, y + 7 * s - 1), MINT)
    d.text((x + 7 * s + 24, y + 7 * s), "Halfpane", font=font("en", 64, "ExtraBold"), fill=INK, anchor="ls")
    big = fit(lang, lines, 40, "Bold")
    step = round(big.size * 1.25)
    y = 206
    for line in lines:
        d.text((64, y), line, font=big, fill=INK, anchor="ls")
        y += step
    d.text((64, y + 2), facts, font=fit(lang, [facts], 24, "Medium"), fill=QUIET, anchor="ls")
    d.text((64, 566), "halfpane.com", font=font("en", 28, "Bold"), fill=MINT, anchor="ls")
    out = io.BytesIO()
    im.save(out, "PNG", optimize=True)
    return out.getvalue()


def main():
    social = ROOT / "site" / "social"
    for old in social.glob("halfpane-*.png"):
        old.unlink()
    for lang, (lines, facts) in json.loads((ROOT / "tools" / "social.json").read_text()).items():
        png = card(lang, lines, facts)
        tag = "" if lang == "en" else f"{lang}-"
        name = f"halfpane-{tag}{hashlib.sha256(png).hexdigest()[:12]}.png"
        (social / name).write_bytes(png)
        print(name, len(png))


if __name__ == "__main__":
    main()
