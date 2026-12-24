#!/usr/bin/env python3
# Draws the Vita bubble icon and LiveArea images (original art, text and a
# simple reticle; no game assets). Usage: make_livearea_art.py <out_dir>
# Needs Pillow and the Inter font. Written for this port, GPL v3.
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import math, sys
OUT = sys.argv[1]
BLACK = "/usr/share/fonts/opentype/inter/Inter-Black.otf"
BOLD = "/usr/share/fonts/opentype/inter/Inter-Bold.otf"
GOLD = (232, 168, 48); OLIVE = (96, 112, 60); DARK = (18, 20, 16); STEEL = (150, 160, 140)

def font(p, s): return ImageFont.truetype(p, s)

def backdrop(w, h):
    im = Image.new("RGB", (w, h), DARK)
    d = ImageDraw.Draw(im)
    # vertical gradient
    for y in range(h):
        t = y / h
        c = tuple(int(a * (1 - t) + b * t) for a, b in zip((34, 38, 28), (10, 11, 9)))
        d.line([(0, y), (w, y)], fill=c)
    # faint grid
    for x in range(0, w, 24): d.line([(x, 0), (x, h)], fill=(40, 46, 34))
    for y in range(0, h, 24): d.line([(0, y), (w, y)], fill=(40, 46, 34))
    return im

def reticle(d, cx, cy, r, col, width):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=col, width=width)
    d.ellipse([cx - r * 0.55, cy - r * 0.55, cx + r * 0.55, cy + r * 0.55], outline=col, width=max(1, width // 2))
    g = r * 0.18
    for a in range(4):
        ang = a * math.pi / 2
        x1, y1 = cx + math.cos(ang) * (r * 0.3), cy + math.sin(ang) * (r * 0.3)
        x2, y2 = cx + math.cos(ang) * (r * 1.15), cy + math.sin(ang) * (r * 1.15)
        d.line([(x1, y1), (x2, y2)], fill=col, width=width)
    d.ellipse([cx - g * 0.3, cy - g * 0.3, cx + g * 0.3, cy + g * 0.3], fill=col)

def hazard(d, x0, y0, w, h, step=28):
    d.rectangle([x0, y0, x0 + w, y0 + h], fill=(28, 28, 22))
    for x in range(x0 - h, x0 + w + h, step):
        d.polygon([(x, y0 + h), (x + step // 2, y0 + h), (x + step // 2 + h, y0), (x + h, y0)], fill=GOLD)

def text_shadow(d, xy, s, f, fill, anchor="la", spacing=0):
    x, y = xy
    for dx, dy in ((3, 3), (2, 2)):
        d.text((x + dx, y + dy), s, font=f, fill=(0, 0, 0), anchor=anchor)
    d.text((x, y), s, font=f, fill=fill, anchor=anchor)

def spaced(d, xy, s, f, fill, gap, anchor_center=True):
    widths = [d.textlength(ch, font=f) for ch in s]
    total = sum(widths) + gap * (len(s) - 1)
    x = xy[0] - total / 2 if anchor_center else xy[0]
    for ch, wch in zip(s, widths):
        text_shadow(d, (x, xy[1]), ch, f, fill)
        x += wch + gap
    return total

# LiveArea background 840x500
bg = backdrop(840, 500)
glow = Image.new("RGB", (840, 500), (0, 0, 0))
reticle(ImageDraw.Draw(glow), 650, 230, 150, (70, 90, 40), 10)
glow = glow.filter(ImageFilter.GaussianBlur(6))
bg = Image.composite(bg, bg, Image.new("L", bg.size, 255))
bg = Image.blend(bg, Image.eval(glow, lambda v: v), 0.0)
from PIL import ImageChops
bg = ImageChops.add(bg, glow)
d = ImageDraw.Draw(bg)
reticle(d, 650, 230, 150, OLIVE, 4)
hazard(d, 0, 452, 840, 22)
d.rectangle([0, 474, 840, 500], fill=(12, 12, 10))
d.text((60, 120), "UNOFFICIAL FAN PORT", font=font(BOLD, 18), fill=STEEL)
spaced(d, (60, 150), "RENEGADE", font(BLACK, 92), GOLD, 6, anchor_center=False)
d.rectangle([62, 262, 470, 266], fill=GOLD)
text_shadow(d, (62, 280), "for PlayStation Vita", font(BOLD, 30), (230, 230, 220))
text_shadow(d, (62, 330), "Port by Fa-Amine", font(BOLD, 24), GOLD)
d.text((62, 372), "Runs on your own copy of the game's files.", font=font(BOLD, 17), fill=STEEL)
d.text((420, 487), "github.com/Fa-Amine/RenegadeForVita", font=font(BOLD, 15), fill=STEEL, anchor="mm")
bg.convert("P", palette=Image.ADAPTIVE, colors=256).save(OUT + "/bg.png")

# Startup gate 280x158
st = backdrop(280, 158)
d = ImageDraw.Draw(st)
reticle(d, 225, 70, 48, OLIVE, 3)
spaced(d, (16, 30), "RENEGADE", font(BLACK, 34), GOLD, 2, anchor_center=False)
d.rectangle([17, 76, 190, 78], fill=GOLD)
text_shadow(d, (17, 86), "for PS Vita", font(BOLD, 16), (230, 230, 220))
text_shadow(d, (17, 110), "Port by Fa-Amine", font(BOLD, 13), GOLD)
hazard(d, 0, 146, 280, 12, step=16)
st.convert("P", palette=Image.ADAPTIVE, colors=256).save(OUT + "/startup.png")

# Bubble icon 128x128
ic = backdrop(128, 128)
d = ImageDraw.Draw(ic)
d.ellipse([6, 6, 122, 122], fill=(26, 30, 22), outline=GOLD, width=4)
reticle(d, 64, 64, 46, OLIVE, 3)
f = font(BLACK, 70)
text_shadow(d, (64, 66), "R", f, GOLD, anchor="mm")
ic.convert("P", palette=Image.ADAPTIVE, colors=256).save(OUT + "/icon0.png")
