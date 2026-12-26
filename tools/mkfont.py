#!/usr/bin/env python3
"""mkfont.py > src/font.h: the program's letters, drawn from the DejaVu Sans Condensed fonts (needs Pillow).
Only needed to change sizes or add letters; the result is part of the repository."""
import sys
from PIL import Image, ImageDraw, ImageFont

DIR = sys.argv[1] if len(sys.argv) > 1 else '/usr/share/fonts/TTF'
FONTS = [('DejaVuSansCondensed', 11), ('DejaVuSansCondensed', 13), ('DejaVuSansCondensed-Bold', 13), ('DejaVuSansCondensed-Bold', 21)]
CHARS = [chr(c) for c in range(32, 127)] + list('çÇğĞıİöÖşŞüÜ°•·–→')

alpha, tables = bytearray(), []
for name, size in FONTS:
    font = ImageFont.truetype(f'{DIR}/{name}.ttf', size)
    ascent, _ = font.getmetrics()
    rows = []
    for c in CHARS:
        x0, y0, x1, y1 = font.getbbox(c, anchor='ls')
        w, h = max(x1 - x0, 0), max(y1 - y0, 0)
        im = Image.new('L', (max(w, 1), max(h, 1)), 0)
        ImageDraw.Draw(im).text((-x0, -y0), c, 255, font=font, anchor='ls')
        rows.append(f'{{{ord(c)},{w},{h},{x0},{ascent + y0},{round(font.getlength(c))},{len(alpha)}}}')
        if w and h:
            alpha += im.tobytes()
    tables.append('{' + ','.join(rows) + '}')
print('/* made by tools/mkfont.py from DejaVu Sans Condensed, see docs/FONT-LICENSE.txt */')
print('typedef struct { unsigned short code; unsigned char w, h; signed char x, y; unsigned char advance; unsigned offset; } Glyph;')
print(f'#define GLYPHS {len(CHARS)}')
print(f'static const Glyph font[{len(FONTS)}][GLYPHS] = {{\n' + ',\n'.join(tables) + '};')
print('static const unsigned char font_alpha[] = {')
for i in range(0, len(alpha), 40):
    print(','.join(map(str, alpha[i:i + 40])) + ',')
print('};')
