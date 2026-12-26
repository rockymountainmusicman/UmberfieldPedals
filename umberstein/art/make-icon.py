# Draws the icon:  python3 umberstein/art/make-icon.py   (needs Pillow)
import os
from PIL import Image, ImageDraw
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'icon', 'icon'); N = 2048
INK, NIGHT, ORANGE, MOON, WARM, COLD, BRASS, SPARK = (23, 21, 28), (45, 64, 98), (217, 98, 43), (243, 217, 138), (227, 183, 140), (143, 169, 176), (199, 154, 69), (255, 246, 207)
def curve(p, n=60):       # a chain of cubic curves:  start, then control, control, end ...
    o = []
    for i in range(0, len(p) - 1, 3):
        a, b, c, d = p[i:i + 4]
        for k in range(n + 1): t = k / n; u = 1 - t; o.append(tuple(u**3*a[j] + 3*u*u*t*b[j] + 3*u*t*t*c[j] + t**3*d[j] for j in (0, 1)))
    return o
def draw(simple):
    w = 56 if simple else 36; pic = Image.new('RGB', (N, N), NIGHT); d = ImageDraw.Draw(pic)
    def shape(p, f): d.polygon(p, fill=f); d.line(p + p[:2], fill=INK, width=w, joint='curve')
    flip = lambda p: [(N - x, y) for x, y in p]; ball = lambda x, y, r, f: d.ellipse((x - r, y - r, x + r, y + r), fill=f, outline=INK, width=w)
    half = curve([(1024, 470), (620, 470), (400, 760), (420, 1130), (430, 1400), (560, 1860), (1024, 1870)])
    for s, f in ((lambda p: p, BRASS), (flip, BRASS)):
        shape(s([(700, 600), (860, 520), (800, 300), (680, 330)]), f)
    p = [(740, 270), (850, 160), (900, 290), (1010, 130), (1090, 310), (1180, 160), (1308, 270)]
    d.line(p, fill=ORANGE, width=120, joint='curve'); d.line(p, fill=SPARK, width=56, joint='curve'); ball(735, 275, 95, MOON); ball(1313, 275, 95, COLD)
    shape(half, WARM); shape(flip(half), COLD)
    shape(curve([(1024, 460), (620, 440), (380, 740), (425, 1050), (500, 960), (520, 900), (520, 860), (700, 850), (900, 780), (1024, 640)]), INK)
    ball(745, 1130, 185, MOON); ball(745, 1130, 78, INK); ball(1303, 1130, 185, INK); ball(1303, 1130, 135, ORANGE); ball(1303, 1130, 60, SPARK)
    d.rounded_rectangle((700, 1470, 1348, 1660), 60, fill=INK)
    for i in range(4 if simple else 7): W = 648/(4 if simple else 7); d.rounded_rectangle((700 + W*(i + .22), 1505, 700 + W*(i + .78), 1625), 16, fill=MOON)
    d.line([(1024, 470), (1024, 1440)], fill=INK, width=w)
    for y in ((640, 860, 1330) if simple else (580, 710, 840, 970, 1240, 1370)): d.line([(930, y - 20), (1118, y + 20)], fill=INK, width=w)
    m = Image.new('L', (N, N)); ImageDraw.Draw(m).rounded_rectangle((40, 40, N - 40, N - 40), 380, fill=255); ImageDraw.Draw(pic).rounded_rectangle((40, 40, N - 40, N - 40), 380, outline=INK, width=60)
    if not simple: ImageDraw.Draw(pic).rounded_rectangle((100, 100, N - 100, N - 100), 325, outline=ORANGE, width=30)
    im = Image.new('RGBA', (N, N)); im.paste(pic, (0, 0), m); return im.resize((1024, 1024), Image.LANCZOS)
f, s = draw(False), draw(True); at = lambda z: (s if z <= 48 else f).resize((z, z), Image.LANCZOS); S = [16, 24, 32, 48, 64, 128, 256]
f.save(out + '.png'); at(256).save(out + '.ico', sizes=[(z, z) for z in S], append_images=[at(z) for z in S[:-1]]); f.save(out + '.icns', append_images=[at(z) for z in (16, 32, 64, 128, 256, 512)])
