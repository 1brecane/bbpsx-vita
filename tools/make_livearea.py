#!/usr/bin/env python3
"""Make the bubble's icon and LiveArea pictures (src/sce_sys) from the game's own title.bin and logo.bin.
  python3 tools/make_livearea.py DATA_FOLDER [OUT_FOLDER]      (DATA_FOLDER = the bbpsx data folder; OUT defaults to src/sce_sys)
The pictures are made from your copy of the data and are not part of the repository. The Vita only accepts 8-bit palette PNGs here: with
any other kind the VPK fails to install."""
import os, struct, sys
from PIL import Image, ImageEnhance
if len(sys.argv) < 2: sys.exit(__doc__)
src = sys.argv[1]; out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'sce_sys')
def load(name):
    d = open(os.path.join(src, name), 'rb').read(); w, h = struct.unpack('<2H', d[:4])
    return Image.frombytes('RGBA', (w, h), d[4:4 + w * h * 4])
def cover(im, w, h, cx=0.5, cy=0.5, zoom=1.0):
    s = max(w / im.width, h / im.height) * zoom; im = im.resize((round(im.width * s), round(im.height * s)), Image.LANCZOS)
    x = round((im.width - w) * cx); y = round((im.height - h) * cy); return im.crop((x, y, x + w, y + h))
title = load('title.bin').convert('RGB'); logo = load('logo.bin')
if logo.getchannel('A').getextrema()[0] >= 250:      # no transparency: its black drops out, as in the game
    logo.putalpha(logo.convert('L').point(lambda v: min(255, v * 2)))
logo = logo.crop(logo.getchannel('A').point(lambda v: 255 if v > 24 else 0).getbbox())
def art(w, h, lw, ly, dim, **kw):
    im = ImageEnhance.Brightness(cover(title, w, h, **kw)).enhance(dim).convert('RGBA')
    if lw:
        l = logo.resize((round(w * lw), round(logo.height * w * lw / logo.width)), Image.LANCZOS)
        im.alpha_composite(l, ((w - l.width) // 2, round(h * ly - l.height / 2)))
    return im.convert('RGB')
def save(im, name):
    p = os.path.join(out, name); os.makedirs(os.path.dirname(p), exist_ok=True)
    im.quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG).save(p, optimize=True); print('wrote', os.path.normpath(p), im.size)
save(art(128, 128, 0.94, 0.5, 0.8), 'icon0.png')
save(art(960, 544, 0.55, 0.42, 0.9), 'pic0.png')
save(art(840, 500, 0.0, 0.5, 0.9), 'livearea/contents/bg.png')
save(art(280, 158, 0.9, 0.5, 0.6), 'livearea/contents/startup.png')
with open(os.path.join(out, 'livearea/contents/template.xml'), 'w') as f:
    f.write('<?xml version="1.0" encoding="utf-8"?>\n<livearea style="a1" format-ver="01.00" content-rev="10">\n  <livearea-background>\n    <image>bg.png</image>\n  </livearea-background>\n  <gate>\n    <startup-image>startup.png</startup-image>\n  </gate>\n</livearea>\n')
