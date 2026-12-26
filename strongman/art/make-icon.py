# Draws the icon:  python3 strongman/art/make-icon.py   (needs Pillow)
import math, os
from PIL import Image, ImageDraw
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'icon', 'icon'); N = 2048
INK, RED, GOLD, PALE, SKIN, IRON = (29, 23, 21), (178, 51, 38), (220, 162, 58), (232, 203, 140), (230, 179, 136), (86, 91, 97)
def curve(p, n=60):       # a chain of cubic curves:  start, then control, control, end ...
    o = []
    for i in range(0, len(p) - 1, 3):
        a, b, c, d = p[i:i + 4]
        for k in range(n + 1): t = k / n; u = 1 - t; o.append(tuple(u**3*a[j] + 3*u*u*t*b[j] + 3*u*t*t*c[j] + t**3*d[j] for j in (0, 1)))
    return o
def draw(simple):
    w = 46 if simple else 30; pic = Image.new('RGB', (N, N), GOLD); d = ImageDraw.Draw(pic); c = (N/2, 1000)
    for i in range(14): a = math.tau*i/14; d.polygon([c, *[(c[0] + 2600*math.sin(a + s), c[1] - 2600*math.cos(a + s)) for s in (-.112, .112)]], fill=PALE)
    def shape(p, f): d.polygon(p, fill=f); d.line(p + p[:2], fill=INK, width=w, joint='curve')
    shape(curve([(150, 2150), (170, 1640), (560, 1560), (800, 1500), (930, 1480), (1118, 1480), (1248, 1500), (1488, 1560), (1878, 1640), (1898, 2150)]), SKIN)
    shape(curve([(1300, 1520), (1420, 1560), (1500, 1580), (1560, 1590), (1640, 1800), (1600, 2000), (1600, 2150), (1200, 2150), (800, 2150), (600, 2150), (900, 2050), (1180, 1850), (1300, 1520)]), (217, 155, 69))
    for x in (560, 1488): d.ellipse((x - 100, 780, x + 100, 1080), fill=SKIN, outline=INK, width=w)
    shape(curve([(560, 640), (580, 260), (800, 170), (1024, 170), (1248, 170), (1468, 260), (1488, 640), (1488, 900), (1500, 1100), (1450, 1260), (1380, 1480), (1200, 1580), (1024, 1580), (848, 1580), (668, 1480), (598, 1260), (548, 1100), (560, 900), (560, 640)]), SKIN)
    shape(curve([(545, 720), (500, 250), (780, 120), (1024, 120), (1268, 120), (1548, 250), (1503, 720), (1450, 480), (1280, 440), (1024, 440), (768, 440), (598, 480), (545, 720)]), INK)
    for s in (-1, 1):
        X = lambda x: 1024 + s*x
        d.line([(X(90), 740), (X(330), 650)], fill=INK, width=80 if simple else 64); d.ellipse((X(205) - 52, 790, X(205) + 52, 910), fill=INK)
        d.polygon(curve([(X(0), 1130), (X(150), 1010), (X(300), 1260), (X(500), 1060), (X(560), 990), (X(500), 900), (X(420), 960), (X(480), 800), (X(780), 860), (X(690), 1100), (X(600), 1330), (X(180), 1390), (X(0), 1220)]), fill=INK)
    m = Image.new('L', (N, N)); ImageDraw.Draw(m).rounded_rectangle((40, 40, N - 40, N - 40), 380, fill=255); ImageDraw.Draw(pic).rounded_rectangle((40, 40, N - 40, N - 40), 380, outline=INK, width=70)
    if not simple: ImageDraw.Draw(pic).rounded_rectangle((110, 110, N - 110, N - 110), 315, outline=RED, width=36)
    im = Image.new('RGBA', (N, N)); im.paste(pic, (0, 0), m); return im.resize((1024, 1024), Image.LANCZOS)
f, s = draw(False), draw(True); at = lambda z: (s if z <= 48 else f).resize((z, z), Image.LANCZOS); S = [16, 24, 32, 48, 64, 128, 256]
f.save(out + '.png'); at(256).save(out + '.ico', sizes=[(z, z) for z in S], append_images=[at(z) for z in S[:-1]]); f.save(out + '.icns', append_images=[at(z) for z in (16, 32, 64, 128, 256, 512)])
