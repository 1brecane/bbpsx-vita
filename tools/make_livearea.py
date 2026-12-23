#!/usr/bin/env python3
"""Make the bubble's icon and LiveArea pictures (src/sce_sys) from the game's own title.bin and logo.bin.
  python3 tools/make_livearea.py DATA_FOLDER [OUT_FOLDER]      (DATA_FOLDER = the bbpsx data folder; OUT defaults to src/sce_sys)
The pictures are made from your copy of the data and are not part of the repository. The Vita only accepts 8-bit palette PNGs here: with
any other kind the VPK fails to install."""
import os, struct, sys
from PIL import Image, ImageChops, ImageEnhance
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
    if name == 'icon0.png': q = im.quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    else:      # smooth night skies: a little grain hides the steps between 256 colours (dithering left coloured specks in the clouds)
        g = Image.merge('RGB', [Image.effect_noise(im.size, 5)] * 3); q = ImageChops.add(im, g, 1, -128).quantize(palette=im.quantize(256, method=Image.Quantize.MEDIANCUT, kmeans=12), dither=Image.Dither.NONE)
    q.save(p, optimize=True); print('wrote', os.path.normpath(p), im.size)
pics = os.path.join(out, 'art'); have = lambda *n: all(os.path.exists(os.path.join(pics, k + '.png')) for k in n)
if have('yharnam', 'rune', 'sky'):
    # OUT/art: the Hunter's rune (huntersymbol), the sky (t_YharnamSky1) and the city
    pic = lambda n: Image.open(os.path.join(pics, n + '.png'))
    def put(im, l, w, cx, cy):
        l = l.resize((round(w), round(l.height * w / l.width)), Image.LANCZOS); im = im.convert('RGBA'); im.alpha_composite(l, (round(im.width * cx - l.width / 2), round(im.height * cy - l.height / 2))); return im.convert('RGB')
    def dim(im, k): return ImageEnhance.Brightness(im.convert('RGB')).enhance(k)
    moon_d = open(os.path.join(src, 'moon.bin'), 'rb').read(); mw, mh = struct.unpack('<2I', moon_d[:8]); moon = Image.frombytes('RGBA', (mw, mh), moon_d[8:8 + mw * mh * 4]); moon.putalpha(moon.convert('L').point(lambda v: min(255, v * 4)))
    rune = pic('rune').convert('RGBA'); red = Image.new('RGBA', rune.size, (150, 12, 12, 255)); red.putalpha(rune.getchannel('A'))
    sky = pic('sky').convert('RGB')
    save(put(put(dim(sky.crop((20, 0, 120, 100)).resize((128, 128), Image.BICUBIC), 0.6), moon, 112, 0.5, 0.5), red, 46, 0.5, 0.5), 'icon0.png')
    # the pictures: Yharnam at night as tools/make_menu_back.py draws it, saved as OUT/art/yharnam.png (big logo with its transparency: OUT/art/logo.png, else logo.bin)
    city = pic('yharnam').convert('RGB'); big = logo
    if have('logo'): big = pic('logo').convert('RGBA'); big = big.crop(big.getchannel('A').point(lambda v: 255 if v > 24 else 0).getbbox())
    save(put(dim(city, 0.85), big, 540, 0.33, 0.42), 'pic0.png')
    save(cover(city, 840, 500), 'livearea/contents/bg.png')
    save(put(dim(cover(city, 280, 158, cx=0.0, cy=1.0, zoom=1.7), 0.8), big, 244, 0.5, 0.5), 'livearea/contents/startup.png')
else:
    save(art(128, 128, 0.94, 0.5, 0.8), 'icon0.png')
    save(art(960, 544, 0.55, 0.42, 0.9), 'pic0.png')
    save(art(840, 500, 0.0, 0.5, 0.9), 'livearea/contents/bg.png')
    save(art(280, 158, 0.9, 0.5, 0.6), 'livearea/contents/startup.png')
with open(os.path.join(out, 'livearea/contents/template.xml'), 'w') as f:
    f.write('<?xml version="1.0" encoding="utf-8"?>\n<livearea style="a1" format-ver="01.00" content-rev="12">\n  <livearea-background>\n    <image>bg.png</image>\n  </livearea-background>\n  <gate>\n    <startup-image>startup.png</startup-image>\n  </gate>\n</livearea>\n')
