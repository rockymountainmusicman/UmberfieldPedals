# Draws the icon from the hen on the panel:  python3 hen/art/make-icon.py   (needs numpy and Pillow)
import os, numpy as np
from PIL import Image, ImageDraw, ImageFilter
here = os.path.dirname(os.path.abspath(__file__)); N = 2048; INK, BG = (23, 24, 25), (176, 190, 176)
def edge(inset, seed=5):
    r = np.random.default_rng(seed); a = np.linspace(0, 2*np.pi, 240, endpoint=False); p = []
    for t in a:
        c, s = np.cos(t), np.sin(t); k = (abs(c)**6 + abs(s)**6)**(-1/6); q = (N/2 - inset)*k*.985 + r.normal()*5; p.append((N/2 + q*c, N/2 + q*s))
    return p
def draw(simple):
    im = Image.new('RGBA', (N, N)); d = ImageDraw.Draw(im); d.polygon(edge(30), fill=INK)
    inner = Image.new('L', (N, N)); ImageDraw.Draw(inner).polygon(edge(95, 6), fill=255)
    pic = Image.new('RGB', (N, N), BG); q = ImageDraw.Draw(pic)
    if not simple:
        for y in range(0, N, 46): q.line((0, y, N, y), fill=(150, 166, 152), width=9)
    s, at, box = 2.16, (90, 120), (0, 0, 832, 900)
    def layer(name, blur, cut):
        a = Image.open(here + name); a = (a.getchannel('A') if a.mode == 'LA' else a.convert('L')).crop(box); a = a.resize((int(a.width*s), int(a.height*s)), Image.BICUBIC).filter(ImageFilter.GaussianBlur(blur)).point(lambda v: 255 if v > cut else 0).filter(ImageFilter.GaussianBlur(3)); w = Image.new('L', (N, N)); w.paste(a, at); return w
    ink, body = layer('/hen-ink.png', 16 if simple else 10, 122), layer('/hen-shape.png', 7, 127); fat = body.filter(ImageFilter.MaxFilter(41 if simple else 27))
    pic.paste(INK, (0, 0), fat); pic.paste((238, 230, 207), (0, 0), body)
    comb = Image.new('L', (N, N)); ImageDraw.Draw(comb).polygon([(at[0] + x*s, at[1] + y*s) for x, y in ((560, 160), (570, 0), (832, 0), (832, 420), (780, 560), (690, 480), (648, 330), (600, 230))], fill=255)
    pic.paste((190, 72, 48), (0, 0), Image.composite(body, Image.new('L', (N, N)), comb)); pic.paste(INK, (0, 0), Image.composite(ink, Image.new('L', (N, N)), body))
    c = (at[0] + 423*s, at[1] + 392*s); r = 235 if simple else 205
    for k, f in ((1, INK), (.86, (205, 208, 206)), (.7, INK), (.58, (60, 190, 106))): q.ellipse((c[0]-r*k, c[1]-r*k, c[0]+r*k, c[1]+r*k), fill=f)
    q.ellipse((c[0]-r*.32, c[1]-r*.36, c[0]-r*.02, c[1]-r*.1), fill=(235, 255, 238)); im.paste(pic, (0, 0), inner); return im.resize((1024, 1024), Image.LANCZOS)
f, s = draw(False), draw(True); at = lambda z: (s if z <= 48 else f).resize((z, z), Image.LANCZOS); o = here + '/../icon/icon'; S = [16, 24, 32, 48, 64, 128, 256]
f.save(o + '.png'); at(256).save(o + '.ico', sizes=[(z, z) for z in S], append_images=[at(z) for z in S[:-1]]); f.save(o + '.icns', append_images=[at(z) for z in (16, 32, 64, 128, 256, 512)])
