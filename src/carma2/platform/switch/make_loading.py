#!/usr/bin/env python3
"""Generate the Switch loading screens (loading.png, loading_restricted.png, 1280x720). Procedural artwork."""
import random, math
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H = 1280, 720
BOLD = "/usr/share/fonts/truetype/liberation/LiberationSansNarrow-BoldItalic.ttf"
SANS = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def base(seed=7):
    rnd = random.Random(seed)
    img = Image.new("RGB", (W, H))
    px = img.load()
    for y in range(H):
        for x in range(W):
            d = math.hypot((x - W / 2) / (W / 2), (y - H / 2) / (H / 2))
            v = max(0.0, 1.0 - d * 0.75)
            px[x, y] = (int(18 + 70 * v), int(8 + 14 * v), int(8 + 12 * v))
    # asphalt road in perspective with skid marks
    d = ImageDraw.Draw(img, "RGBA")
    horizon = 330
    d.polygon([(W * 0.46, horizon), (W * 0.54, horizon), (W * 0.95, H), (W * 0.05, H)], fill=(30, 28, 30, 255))
    for k in range(9):
        t0 = k / 9.0
        t1 = t0 + 0.05
        def pt(t, off):
            y = horizon + (H - horizon) * t * t
            return (W * 0.5 + off * (0.04 + 0.46 * t * t) * W / 2 * 2 * 0.5, y)
        d.polygon([pt(t0, -0.02), pt(t0, 0.02), pt(t1, 0.02), pt(t1, -0.02)], fill=(200, 190, 60, 200))
    # skid marks
    for off in (-0.55, -0.45, 0.4, 0.5):
        pts = []
        for i in range(30):
            t = i / 29.0
            y = horizon + (H - horizon) * t * t
            x = W * 0.5 + off * (0.04 + 0.46 * t * t) * W + math.sin(t * 5 + off * 9) * 30 * t
            pts.append((x, y))
        d.line(pts, fill=(8, 8, 8, 230), width=14)
    # blood splatter
    blood = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    b = ImageDraw.Draw(blood)
    for cx, cy, n, sz in [(180, 150, 70, 110), (1100, 120, 60, 100), (1000, 520, 60, 120), (260, 560, 50, 90), (640, 90, 40, 80)]:
        for _ in range(n):
            a = rnd.uniform(0, 6.283)
            r = abs(rnd.gauss(0, sz))
            x, y = cx + math.cos(a) * r, cy + math.sin(a) * r
            s = max(2, sz * 0.18 * (1 - r / (sz * 3)) * rnd.uniform(0.3, 1.2))
            b.ellipse([x - s, y - s, x + s, y + s], fill=(150 + rnd.randint(0, 40), 0, 5, 235))
            if rnd.random() < 0.3:
                b.line([(cx, cy), (x, y)], fill=(120, 0, 4, 200), width=max(1, int(s / 2)))
        for _ in range(6):
            x = cx + rnd.uniform(-sz, sz)
            b.rounded_rectangle([x, cy, x + rnd.randint(5, 10), cy + rnd.randint(80, 260)], 4, fill=(130, 0, 4, 230))
    blood = blood.filter(ImageFilter.GaussianBlur(1.2))
    img.paste(blood, (0, 0), blood)
    return img.filter(ImageFilter.GaussianBlur(0.6))

def outlined(d, xy, text, font, fill, outline, w, anchor="mm"):
    d.text(xy, text, font=font, fill=outline, anchor=anchor, stroke_width=w, stroke_fill=outline)
    d.text(xy, text, font=font, fill=fill, anchor=anchor)

def make(path, note=None):
    img = base()
    d = ImageDraw.Draw(img, "RGBA")
    # title
    f_title = ImageFont.truetype(BOLD, 150)
    outlined(d, (W // 2 + 6, 148 + 6), "CARMAGEDDON", f_title, (0, 0, 0, 255), (0, 0, 0, 255), 4)
    outlined(d, (W // 2, 148), "CARMAGEDDON", f_title, (205, 20, 20, 255), (20, 0, 0, 255), 6)
    f_two = ImageFont.truetype(BOLD, 190)
    outlined(d, (W // 2 + 4, 292 + 4), "2", f_two, (0, 0, 0, 255), (0, 0, 0, 255), 4)
    outlined(d, (W // 2, 292), "2", f_two, (235, 200, 40, 255), (30, 20, 0, 255), 6)
    # loading
    f_load = ImageFont.truetype(BOLD, 96)
    outlined(d, (W // 2, 500), "LOADING", f_load, (240, 240, 235, 255), (0, 0, 0, 255), 5)
    # progress-like bar with hazard stripes
    x0, x1, y0, y1 = 340, 940, 565, 585
    d.rectangle([x0 - 4, y0 - 4, x1 + 4, y1 + 4], fill=(0, 0, 0, 255))
    for x in range(x0, x1, 40):
        d.polygon([(x, y1), (x + 20, y0), (x + 40, y0), (x + 20, y1)], fill=(235, 200, 40, 255))
    d.rectangle([x0, y0, x1, y1], outline=(235, 200, 40, 255), width=2)
    if note:
        d.rectangle([0, 625, W, H], fill=(0, 0, 0, 190))
        f = ImageFont.truetype(SANS, 26)
        y = 655
        for line in note:
            d.text((W // 2, y), line, font=f, fill=(255, 230, 120, 255), anchor="mm")
            y += 36
    img.save(path, optimize=True)

make("loading.png")
make("loading_restricted.png", ["Parental controls are set to a lower age than 18:", "this game runs without pedestrians."])
