#!/usr/bin/python3
"""The SRS WOW display out of its picture (wow-badge.webp), in layers: wow-photo.py FOLDER WIDTH..
wow-base.png    off: dark glass, only the name glows faintly
wow-lit.png     display on; its level meter empty, its sign TruBass dark
wow-trubass.png the sign TruBass lit (laid on top)       wow-meter.png  all 14 steps of the meter lit (laid on top, cut off at the level)
Prints the places as parts of the width."""
import os, sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter
here = os.path.dirname(os.path.abspath(__file__)); out = sys.argv[1]; WIDTHS = [int(w) for w in sys.argv[2:]]
im = Image.open(os.path.join(here, 'wow-badge.webp')).convert('RGBA'); alpha = im.getchannel('A'); im = im.convert('RGB'); BOX = (95, 95, 1905, 572); W = BOX[2]-BOX[0]
TRU, METER, STEP, TOP = (1450, 305, 1598, 366), (1600, 206, 1669, 462), 17.11, 223.0      # sign; meter; distance and middle of the topmost of its 14 steps
def soft(b, e): m = Image.new('L', im.size, 0); ImageDraw.Draw(m).rectangle((b[0]+e, b[1]+e, b[2]-e-1, b[3]-e-1), fill=255); return m.filter(ImageFilter.GaussianBlur(e/2))
def ramp(m, lo, span): return m.point(lambda v: max(0, min(255, (v-lo)*255/span)))
# the three topmost steps are dark in the picture: they get the light of the fourth
full = im.copy(); y4 = round(TOP+3*STEP); one = im.crop((1610, y4-8, 1668, y4+9)); lit4 = Image.new('RGB', im.size)
for k in range(3): lit4.paste(one, (1610, round(TOP+k*STEP)-8))
full = ImageChops.lighter(full, lit4)
# without its light: a coloured glow never reaches the weakest colour, so that one shows the glass behind it
def dark(p):
    r, g, b = p.split(); lo = ImageChops.darker(ImageChops.darker(r, g), b); hi = ImageChops.lighter(ImageChops.lighter(r, g), b); c = ImageChops.subtract(hi, lo)
    core = ImageChops.multiply(ImageChops.multiply(ramp(hi, 100, 60), ramp(c, 25, 30)), soft((570, 200, 1722, 474), 2)).filter(ImageFilter.GaussianBlur(.7)); near = core.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(14)).point(lambda v: min(255, v*5))
    glass = Image.merge('RGB', (lo, lo, lo)); warm = ramp(ImageChops.subtract(r, b), 10, 40)
    ghost = Image.composite(Image.merge('RGB', (lo.point(lambda v: v*.27+20), lo.point(lambda v: v*.25+9), lo.point(lambda v: v*.25+7))), Image.merge('RGB', (lo.point(lambda v: v*.25+7), lo.point(lambda v: v*.27+14), lo.point(lambda v: v*.27+13))), warm)
    return Image.composite(ghost, Image.composite(glass, p, near), core)
base = dark(im); keep = ramp(ImageChops.darker(ImageChops.darker(*im.split()[:2]), im.getchannel(2)), 62, 20)      # the thin wires in front stay
for k in range(3): y = round(TOP+k*STEP)-8; p = base.crop((1612, y4-8, 1666, y4+9)); base.paste(p, (1612, y), ImageChops.invert(keep.crop((1612, y, 1666, y+17))))
lit = Image.composite(base, im, ImageChops.lighter(soft(TRU, 4), soft(METER, 4)))
def save(p, name, b=BOX, a=alpha):
    p = p.copy(); p.putalpha(a)
    for w in WIDTHS:
        k = w/W; x0, y0, x1, y1 = [round((v-o)*k) for v, o in zip(b, BOX[:2]*2)]; q = p.resize((w, round((BOX[3]-BOX[1])*k)), Image.LANCZOS, box=BOX); os.makedirs(os.path.join(out, str(w)), exist_ok=True); q.crop((x0, y0, x1, y1)).save(os.path.join(out, str(w), name+'.png'))
base = Image.composite(Image.blend(base, im, .36), base, soft((560, 250, 1425, 420), 14))      # off: the name keeps a faint glow (user: "dont grey out. keep all active")
save(base, 'wow-base'); save(lit, 'wow-lit'); save(im, 'wow-trubass', TRU, soft(TRU, 4)); save(full, 'wow-meter', METER, soft(METER, 3))
print('SRS WOW in parts of the width: sign at %.5f, %.5f; meter at %.5f, %.5f, %.5f wide, %.5f high; lowest step ends at %.5f, a step is %.5f; ball %.5f, %.5f' % ((TRU[0]-95)/W, (TRU[1]-95)/W, (METER[0]-95)/W, (METER[1]-95)/W, (METER[2]-METER[0])/W, (METER[3]-METER[1])/W, (TOP+13.5*STEP-95)/W, STEP/W, (946-95)/W, (336-95)/W))
