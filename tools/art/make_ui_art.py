#!/usr/bin/env python3
"""Pictures the app's interface draws behind its pages (original art, drawn here from code).

    make_ui_art.py <out dir>

city.jpg   1280x720: a city at night seen through a wide lens, in grays with red lights,
           kept dark so the pages read on top of it.
"""
import math
import random
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

W, H = 1280, 720


def skyline(width, height, seed):
    """A flat panorama: three rows of buildings, far to near, with windows and red lights."""
    rnd = random.Random(seed)
    img = Image.new("RGB", (width, height), (16, 17, 22))
    d = ImageDraw.Draw(img)
    # sky: a faint band of light low on the horizon
    for y in range(height):
        t = y / height
        c = int(16 + 20 * max(0.0, t - 0.35))
        d.line([(0, y), (width, y)], fill=(c, c + 1, c + 6))
    layers = [
        # (base y, min h, max h, min w, max w, body, lit side, window, window chance)
        (0.62, 90, 260, 40, 110, (34, 35, 41), (46, 47, 54), (78, 80, 88), 0.18),
        (0.80, 120, 380, 60, 150, (42, 43, 50), (60, 61, 69), (150, 152, 160), 0.22),
        (1.02, 160, 520, 90, 210, (50, 51, 58), (74, 75, 84), (214, 214, 220), 0.26),
    ]
    reds = []
    for base, hmin, hmax, wmin, wmax, body, side, window, chance in layers:
        x = -rnd.randint(0, 60)
        by = int(height * base)
        while x < width:
            w = rnd.randint(wmin, wmax)
            h = rnd.randint(hmin, hmax)
            top = by - h
            d.rectangle([x, top, x + w, by], fill=body, outline=(8, 8, 10), width=3)
            # the lit face: a slanted strip on one side, for a drawn, cel-shaded look
            sw = max(6, w // 5)
            d.polygon([(x + w - sw, top + 3), (x + w - 3, top + 3), (x + w - 3, by), (x + w - sw, by)], fill=side)
            # roof details
            if rnd.random() < 0.5:
                rw = rnd.randint(w // 5, w // 2)
                rx = x + rnd.randint(4, max(5, w - rw - 4))
                d.rectangle([rx, top - rnd.randint(8, 26), rx + rw, top], fill=body, outline=(8, 8, 10), width=2)
            if rnd.random() < 0.25:
                ax = x + rnd.randint(8, max(9, w - 8))
                ah = rnd.randint(20, 70)
                d.line([(ax, top), (ax, top - ah)], fill=(10, 10, 12), width=3)
                reds.append((ax, top - ah))
            # windows on a grid; only some are lit
            ww, wh, gx, gy = max(4, w // 14), 6, max(9, w // 7), 14
            for wy in range(top + 14, by - 10, gy):
                for wx in range(x + 8, x + w - sw - ww - 2, gx):
                    if rnd.random() < chance:
                        d.rectangle([wx, wy, wx + ww, wy + wh], fill=window)
            for _ in range(rnd.randint(0, 2)):
                reds.append((x + rnd.randint(6, max(7, w - 6)), top + rnd.randint(4, 12)))
            x += w + rnd.randint(-10, 14)
    return img, reds


def barrel(img, k):
    """Bend the panorama like a wide lens: the edges curve up and the buildings lean out."""
    a = np.asarray(img).astype(np.float32)
    h, w = a.shape[:2]
    ys, xs = np.mgrid[0:H, 0:W].astype(np.float32)
    nx = (xs - W / 2) / (W / 2)
    ny = (ys - H * 0.95) / (H * 0.95)
    r2 = nx * nx + ny * ny
    f = 1 + k * r2
    # the middle of the panorama fills the screen; the bend pulls in its sides
    sx = (nx * f * 0.62 + 1) * (w / 2)
    sy = (ny * f * (H * 0.95) + H * 0.95) * (h / H)
    sx = np.clip(sx, 0, w - 1).astype(np.int32)
    sy = np.clip(sy, 0, h - 1).astype(np.int32)
    return Image.fromarray(a[sy, sx].astype(np.uint8))


def city(seed=5):
    pano, reds = skyline(int(W * 2.1), int(H * 1.3), seed)
    d = ImageDraw.Draw(pano)
    for (x, y) in reds:
        d.ellipse([x - 4, y - 4, x + 4, y + 4], fill=(230, 24, 36))
    img = barrel(pano, 0.42)
    # pages sit on top: darken toward the bottom and the edges, keep a glow up top
    a = np.asarray(img).astype(np.float32)
    ys, xs = np.mgrid[0:H, 0:W].astype(np.float32)
    vign = 1.0 - 0.55 * (((xs - W / 2) / (W / 2)) ** 2) - 0.25 * ((ys / H) ** 2)
    a *= np.clip(vign, 0.35, 1.0)[..., None] * 0.82
    out = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    # a soft red glow behind the header
    glow = Image.new("RGB", (W, H), (0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.polygon([(0, 0), (W * 0.62, 0), (W * 0.48, 150), (0, 210)], fill=(70, 6, 10))
    glow = glow.filter(ImageFilter.GaussianBlur(60))
    out = Image.fromarray(np.clip(np.asarray(out, np.int32) + np.asarray(glow, np.int32), 0, 255).astype(np.uint8))
    return out


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    city().save(sys.argv[1].rstrip("/") + "/city.jpg", quality=88)
