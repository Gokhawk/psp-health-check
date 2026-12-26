#!/usr/bin/env python3
"""mkart.py: draws ICON0.PNG (144 x 80) and PIC1.PNG (480 x 272), the pictures of the PSP's own menu (needs Pillow)."""
import math
import os
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = '/usr/share/fonts/TTF/DejaVuSansCondensed-Bold.ttf'
S = 4  # drawn four times as large, then scaled down
BLUE, GREEN, TEXT = (88, 166, 255), (82, 208, 130), (236, 240, 248)


def gradient(w, h, top, bottom):
    im = Image.new('RGB', (1, h))
    for y in range(h):
        im.putpixel((0, y), tuple(round(a + (b - a) * y / (h - 1)) for a, b in zip(top, bottom)))
    return im.resize((w, h))


def mix(a, b, t):
    return tuple(round(x + (y - x) * t) for x, y in zip(a, b))


def beat(x):
    """one heartbeat, x from 0 to 1, up is positive"""
    bump = lambda at, wide, high: high * math.exp(-((x - at) / wide) ** 2)
    return bump(.25, .045, .16) + bump(.44, .014, -.2) + bump(.49, .017, 1) + bump(.54, .016, -.42) + bump(.74, .06, .24)


def pulse(im, x0, x1, y, high, beats, width, glow):
    """the line runs from blue to green"""
    n = 1400
    pts = [(x0 + (x1 - x0) * i / n, y - high * beat(i / n * beats % 1)) for i in range(n + 1)]
    for blur, wide, alpha in ((glow, width * 3, 150), (0, width, 255)):
        layer = Image.new('RGBA', im.size, BLUE + (0,))
        d = ImageDraw.Draw(layer)
        for i in range(n):
            c = mix(BLUE, GREEN, i / n) + (alpha,)
            d.line([pts[i], pts[i + 1]], fill=c, width=round(wide))
            x, r = pts[i], wide / 2
            d.ellipse([x[0] - r, x[1] - r, x[0] + r, x[1] + r], fill=c)
        if blur:
            layer = layer.filter(ImageFilter.GaussianBlur(blur))
        im.paste(layer, (0, 0), layer)


def handheld(im, x, y, w, line, fill, width):
    """a plain handheld console, its screen left empty; returns the box of the screen"""
    h = w * .43
    layer = Image.new('RGBA', im.size, line + (0,))
    d = ImageDraw.Draw(layer)
    d.rounded_rectangle([x, y, x + w, y + h], h * .46, fill=fill + (255,), outline=line + (255,), width=width)
    box = [x + w * .22, y + h * .12, x + w * .78, y + h * .84]
    d.rounded_rectangle(box, h * .05, fill=(12, 17, 32, 255), outline=line + (255,), width=width)
    cx, cy, a = x + w * .11, y + h * .38, w * .017
    d.rectangle([cx - a * 3, cy - a, cx + a * 3, cy + a], fill=line + (255,))
    d.rectangle([cx - a, cy - a * 3, cx + a, cy + a * 3], fill=line + (255,))
    d.ellipse([cx - a * 2, cy + h * .22, cx + a * 2, cy + h * .22 + a * 4], outline=line + (255,), width=width)
    cx = x + w * .89
    for dx, dy in ((0, -1), (0, 1), (-1, 0), (1, 0)):
        px, py, r = cx + dx * w * .038, cy + dy * w * .038, w * .016
        d.ellipse([px - r, py - r, px + r, py + r], fill=line + (255,))
    im.paste(layer, (0, 0), layer)
    return box


def icon():
    w, h = 144 * S, 80 * S
    im = gradient(w, h, (34, 46, 78), (14, 19, 36))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, w - 1, h - 1], outline=(70, 88, 132), width=S)
    b = handheld(im, 27 * S, 7 * S, 90 * S, (140, 158, 200), (40, 52, 84), S)
    pulse(im, b[0] + 3 * S, b[2] - 3 * S, b[1] + (b[3] - b[1]) * .66, 15 * S, 1, 2 * S, 3 * S)
    f = ImageFont.truetype(FONT, 15 * S)
    ImageDraw.Draw(im).text((w / 2, 62 * S), 'Health Check', TEXT, font=f, anchor='mm')
    return im.resize((144, 80), Image.LANCZOS)


def background():
    """The menu puts the icon and the title over the middle and the clock at the top right: these places stay calm."""
    w, h = 480 * S, 272 * S
    im = gradient(w, h, (24, 33, 60), (9, 12, 24))
    light = Image.new('RGBA', im.size, BLUE + (0,))
    ImageDraw.Draw(light).ellipse([250 * S, 130 * S, 520 * S, 330 * S], fill=BLUE + (46,))
    light = light.filter(ImageFilter.GaussianBlur(50 * S))
    im.paste(light, (0, 0), light)
    grid = Image.new('RGBA', im.size, (120, 145, 200, 0))
    d = ImageDraw.Draw(grid)
    for x in range(0, 480, 20):
        d.line([x * S, 0, x * S, h], fill=(120, 145, 200, 13), width=S)
    for y in range(12, 272, 20):
        d.line([0, y * S, w, y * S], fill=(120, 145, 200, 13), width=S)
    im.paste(grid, (0, 0), grid)
    b = handheld(im, 306 * S, 186 * S, 156 * S, (92, 110, 156), (26, 35, 60), round(1.4 * S))
    pulse(im, 0, b[0] - 38 * S, 236 * S, 34 * S, 3, 1.8 * S, 4 * S)
    pulse(im, b[0] + 5 * S, b[2] - 5 * S, b[1] + (b[3] - b[1]) * .66, 24 * S, 1, 2.2 * S, 4 * S)
    return im.resize((480, 272), Image.LANCZOS)


icon().save(f'{ROOT}/ICON0.PNG', optimize=True)
background().save(f'{ROOT}/PIC1.PNG', optimize=True)
