#!/usr/bin/python3
"""The TruBass rack unit out of its picture (trubass-badge.webp), in layers: trubass-photo.py FOLDER WIDTH..
trubass-base.png   off: all lamps dark                    trubass-lit.png   the power lamp and TRUBASS ACTIVE shine
trubass-meter.png  both rows of the level lit (laid on top, cut off at the level)      trubass-clip.png  the lamp CLIP lit (laid on top)
Two pieces of empty brushed metal are taken out, so that the lettering gets larger on the phone. Prints the places as parts of the width."""
import os, sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter
here = os.path.dirname(os.path.abspath(__file__)); out = sys.argv[1]; WIDTHS = [int(w) for w in sys.argv[2:]]
im = Image.open(os.path.join(here, 'trubass-badge.webp')).convert('RGBA'); BOX = (46, 237, 1955, 431); CUTS = ((424, 34), (1010, 374)); JOIN = 36      # where a piece starts, how wide it is
def short(p):                            # the pieces out; at the joint one side runs over into the other
    for x, n in sorted(CUTS, reverse=True):
        a = p.crop((0, 0, x+JOIN//2, p.height)); b = p.crop((x-JOIN//2+n, 0, p.width, p.height)); q = Image.new(p.mode, (p.width-n, p.height)); q.paste(b, (x-JOIN//2, 0)); m = Image.new('L', a.size, 255)
        for k in range(JOIN): m.paste(round(255*(1-(k+.5)/JOIN)), (x-JOIN//2+k, 0, x-JOIN//2+k+1, p.height))
        q.paste(a, (0, 0), m); p = q
    return p
def at(x): return x-sum(n for c, n in CUTS if x > c)
box = Image.new('L', im.size, 0); ImageDraw.Draw(box).rectangle((BOX[0], BOX[1], BOX[2]-1, BOX[3]-1), fill=255); alpha = short(ImageChops.multiply(im.getchannel('A'), box)); im = short(im.convert('RGB')); W = at(BOX[2])-BOX[0]
FIRST, STEP, WIDE, ROWS, HIGH = at(1510), 23.95, 18, (318, 360), 12; GREEN, YELLOW, RED = (70, 255, 120), (255, 214, 40), (255, 44, 30)
ROUND = {'power': (at(314), 371.5, 7.2, GREEN), 'active': (at(1468), 366.5, 7.4, YELLOW), 'clip': (at(1773), 366.5, 7.4, RED)}
def shape(draw): m = Image.new('L', (im.width*4, im.height*4), 0); draw(ImageDraw.Draw(m)); return m.resize(im.size, Image.LANCZOS)
def bar(k, r): x, y = FIRST+k*STEP, ROWS[r]; return [v*4 for v in (x, y, x+WIDE, y+HIGH)]
def dot(n, more=0): x, y, r, _ = ROUND[n]; r += more; return [v*4 for v in (x-r, y-r, x+r, y+r)]
bars = lambda ks: shape(lambda d: [d.rounded_rectangle(bar(k, r), 6, fill=255) for k in ks for r in (0, 1)]); every = shape(lambda d: ([d.rounded_rectangle(bar(k, r), 6, fill=255) for k in range(10) for r in (0, 1)], [d.ellipse(dot(n), fill=255) for n in ROUND]))
base = Image.composite(im.point(lambda v: round(v*.46)), im, every.filter(ImageFilter.GaussianBlur(.6)))
def shine(p, m, colour, near, far):      # the lamp itself: its picture as light and dark of its colour, hot in the middle; its light on the metal around it
    l = im.convert('L').point(lambda v: min(255, round(110+v*1.5))); hot = m.filter(ImageFilter.GaussianBlur(3)).point(lambda v: max(0, (v-120)*2)); lamp = Image.merge('RGB', [ImageChops.add(l.point(lambda v, c=c: round(v*c/255)), hot.point(lambda v, c=c: round(v*(.10+.42*c/255)))) for c in colour]); p = Image.composite(lamp, p, m)
    for sigma, a in (near, far): g = m.filter(ImageFilter.GaussianBlur(sigma)); p = ImageChops.screen(p, Image.merge('RGB', [g.point(lambda v, c=c: round(v*a*c/255)) for c in colour]))
    return p
lit = base
for n in ('power', 'active'): lit = shine(lit, shape(lambda d: d.ellipse(dot(n), fill=255)), ROUND[n][3], (3, .75), (14, 1.3))
clip = shine(base, shape(lambda d: d.ellipse(dot('clip'), fill=255)), RED, (3, .8), (12, 1.3)); meter = base
for ks, c in ((range(5), GREEN), (range(5, 8), YELLOW), (range(8, 10), RED)): meter = shine(meter, bars(ks), c, (1.6, .5), (7, .30))
METER = (at(1510)-13, 304, at(1510)+round(9*STEP)+WIDE+13, 385); CLIP = (at(1773)-26, 341, at(1773)+26, 392)
def soft(b, e): m = Image.new('L', im.size, 0); ImageDraw.Draw(m).rectangle((b[0]+e, b[1]+e, b[2]-e-1, b[3]-e-1), fill=255); return m.filter(ImageFilter.GaussianBlur(e/2))
def save(p, name, b=(BOX[0], BOX[1], BOX[0]+W, BOX[3]), a=alpha):
    p = p.copy(); p.putalpha(a)
    for w in WIDTHS:
        k = w/W; x0, y0, x1, y1 = [round((v-o)*k) for v, o in zip(b, BOX[:2]*2)]; q = p.resize((w, round((BOX[3]-BOX[1])*k)), Image.LANCZOS, box=(BOX[0], BOX[1], BOX[0]+W, BOX[3])); os.makedirs(os.path.join(out, str(w)), exist_ok=True); q.crop((x0, y0, x1, y1)).save(os.path.join(out, str(w), name+'.png'))
save(base, 'trubass-base'); save(lit, 'trubass-lit'); save(meter, 'trubass-meter', METER, soft(METER, 3)); save(clip, 'trubass-clip', CLIP, soft(CLIP, 4))
X = lambda v: (v-BOX[0])/W; Y = lambda v: (v-BOX[1])/W
print('TruBass in parts of the width: meter at %.5f, %.5f, its rows part at %.5f; the first lamp ends at %.5f, a lamp is %.5f; clip at %.5f, %.5f; button %.5f, %.5f, radius %.5f' % (X(METER[0]), Y(METER[1]), Y(344.5), X(FIRST+WIDE+(STEP-WIDE)/2), STEP/W, X(CLIP[0]), Y(CLIP[1]), X(at(258)), Y(369.5), 23.6/W))
