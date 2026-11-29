#!/usr/bin/env python3
"""Generate the Switch loading screens (loading.png, loading_restricted.png) from artwork_src.png.

Crops the 3:2 artwork to 16:9, adds the LOADING text (and the parental-control note) and stores a small
palette PNG. Run, then regenerate the C arrays: xxd -i loading.png > loading_png.c (see CMakeLists.txt)."""
from PIL import Image, ImageDraw, ImageFont
import sys

W, H = 1024, 576
BOLD = "/usr/share/fonts/truetype/liberation/LiberationSansNarrow-BoldItalic.ttf"
SANS = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def make(path, note=None):
    src = Image.open("artwork_src.png").convert("RGB")
    w, h = src.size
    crop = src.crop((0, 0, w, int(w * 9 / 16)))          # keep the title, drop the bottom
    img = crop.resize((W, H), Image.LANCZOS).convert("RGBA")
    # dark gradient at the bottom for the text
    g = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(g)
    top = 360 if note is None else 330
    for y in range(top, H):
        a = int(235 * ((y - top) / (H - top)) ** 1.3)
        gd.line([(0, y), (W, y)], fill=(0, 0, 0, a))
    img = Image.alpha_composite(img, g)
    d = ImageDraw.Draw(img)
    f = ImageFont.truetype(BOLD, 92)
    y = 470 if note is None else 420
    d.text((W // 2, y), "LOADING", font=f, fill=(245, 245, 240, 255), anchor="mm", stroke_width=5, stroke_fill=(0, 0, 0, 255))
    if note:
        f2 = ImageFont.truetype(SANS, 21)
        yy = 505
        for line in note:
            d.text((W // 2, yy), line, font=f2, fill=(255, 230, 120, 255), anchor="mm", stroke_width=2, stroke_fill=(0, 0, 0, 255))
            yy += 30
    img.convert("RGB").quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG).save(path, optimize=True)

make("loading.png")
make("loading_restricted.png", ["Parental controls are set to a lower age than 18:", "this game runs without pedestrians."])
