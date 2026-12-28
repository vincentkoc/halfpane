"""Draws the sample picture used by the examples, so the repository needs nobody else's photo.

uv run --with numpy --with pillow --with scipy tools/scene.py OUT.png
"""

import sys

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

W, H, S = 160, 120, 5
w, h = W * S, H * S
rng = np.random.default_rng(11)
y, x = np.mgrid[0:h, 0:w].astype(float)
u, v = x / w, y / h


def ridge(base, tall, rough, seed):
    r = np.random.default_rng(seed)
    line = np.zeros(w)
    for k in range(1, 9):
        n = 2**k + 1
        line += np.interp(np.linspace(0, n - 1, w), np.arange(n), r.uniform(-1, 1, n)) * rough**k
    return base - tall * line


def mix(a, b, t):
    t = np.clip(t, 0, 1)[..., None]
    return np.array(a, float) * (1 - t) + np.array(b, float) * t


sky = mix((38, 62, 128), (244, 150, 96), (v / 0.62) ** 1.3)
sky += (np.array((255, 226, 150.0)) - sky) * np.clip((v - 0.38) / 0.4, 0, 1)[..., None] * 0.55
sx, sy, sr = 0.66, 0.43, 0.062
d = np.hypot((u - sx) * w / h, v - sy)
sky += np.array((255, 190, 110.0)) * (np.exp(-((d / 0.2) ** 2)) * 0.5)[..., None]
sky = np.where((d < sr)[..., None], (255, 246, 214), sky)
haze = gaussian_filter(rng.normal(size=(h, w)), (5, 60))
sky += (haze / haze.std() * 5 * np.exp(-(((v - 0.25) / 0.12) ** 2)))[..., None]
img = sky
layers = [(0.60, 0.15, 0.62, 5, (150, 112, 140), (226, 160, 132)), (0.68, 0.17, 0.60, 21, (84, 72, 116), (170, 110, 116)),
          (0.76, 0.12, 0.58, 8, (38, 48, 78), (92, 72, 92))]
for base, tall, rough, seed, dark, light in layers:
    line = ridge(base, tall, rough, seed)
    slope = np.gradient(gaussian_filter(line, 3)) * w
    lean = (x + (y - line[None, :] * h) * (0.75 + 0.35 * np.sin(x / 47))).astype(int) % w
    face = np.clip(0.5 - slope[lean] * 0.4 + rng.normal(0, 0.05, (h, w)), 0, 1)
    rock = mix(dark, light, face * np.clip(1.25 - (v - line[None, :]) * 4, 0, 1))
    img = np.where((v > line[None, :])[..., None], rock, img)
shore = 0.80
flip = np.clip(((2 * shore - v) * h + np.sin(y / (3 + (v - shore) * 60)) * 3).astype(int), 0, h - 1)
wave = np.clip((x + np.sin(y * 0.9) * (2 + (v - shore) * 60)).astype(int), 0, w - 1)
water = img[flip, wave] * 0.72 + np.array((20, 34, 60.0)) * 0.28
glint = np.exp(-(((u - sx) / (0.03 + (v - shore) * 0.35)) ** 2)) * (np.sin(y * 0.55 + np.sin(x * 0.05) * 2) > 0.1)
water += np.array((255, 190, 120.0)) * (glint * 0.45)[..., None]
img = np.where((v > shore)[..., None], water, img)
for px, tall in [(0.05, 0.40), (0.115, 0.31), (0.18, 0.21), (0.955, 0.30), (0.895, 0.19)]:
    foot = 0.93
    t = (v - (foot - tall)) / tall
    half = tall * 0.26 * t * (0.62 + 0.38 * ((t * 7) % 1))
    img = np.where(((np.abs(u - px) * w / h < half) & (t > 0) & (t < 1))[..., None], (13, 22, 30), img)
bank = ridge(0.93, 0.02, 0.6, 3) + 0.05 * np.cos((u[0] - 0.5) * 3.1) - 0.02
img = np.where((v > bank[None, :])[..., None], (10, 17, 24), img)
out = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).resize((W, H), Image.LANCZOS)
out.save(sys.argv[1])
