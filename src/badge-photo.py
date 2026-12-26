#!/usr/bin/python3
"""Makes the buttons of the Headphones app from the badge pictures (NAME-badge.webp), always in full colour:
NAME-base.png (its light off) and NAME-lit.png (its light on; Super T-Bass: tbass-1, -2, -3); bbe-knob.png is the sliding knob of BBE's small switch. Made once for each width in screen points, straight from the original, so that nothing is scaled twice. badge-photo.py FOLDER WIDTH.."""
import os, sys
from PIL import Image, ImageDraw, ImageChops, ImageFilter
here = os.path.dirname(os.path.abspath(__file__)); out = sys.argv[1]; WIDTHS = [int(w) for w in sys.argv[2:]]
def load(name):                          # picture, its outline without the white background, and the place of the badge in it
    im = Image.open(os.path.join(here, name+'-badge.webp')).convert('RGBA'); a = im.getchannel('A')
    if a.getextrema()[0] > 250:
        g = im.convert('RGB'); m = (255, 0, 255)
        for p in ((0, 0), (im.width-1, 0), (0, im.height-1), (im.width-1, im.height-1)):
            if g.getpixel(p) != m: ImageDraw.floodfill(g, p, m, thresh=40)
        r, gr, b = g.split(); a = ImageChops.invert(ImageChops.darker(ImageChops.darker(r.point(lambda v: 255*(v == 255)), gr.point(lambda v: 255*(v == 0))), b.point(lambda v: 255*(v == 255))))
    return im.convert('RGB'), a, a.point(lambda v: 255*(v > 128)).getbbox()
def save(im, a, box, name):
    im = im.copy(); im.putalpha(a); im = im.crop(box)
    for w in WIDTHS: im.resize((w, round(w*im.height/im.width)), Image.LANCZOS, reducing_gap=None).save(os.path.join(out, str(w), name+'.png'))
def ramp(m, lo, span): return m.point(lambda v: max(0, min(255, (v-lo)*255/span)))
def colours(m, f): return Image.merge('RGB', [m.point(lambda v, i=i: max(0, min(255, f(v/255, i)))) for i in range(3)])
def glow(im, m, colour, halo):           # adds light, never darkens
    for r, k in halo: im = ImageChops.screen(im, colours(m.filter(ImageFilter.GaussianBlur(r)), lambda v, i: v*k*colour[i]))
    return im
def region(size, *boxes):
    m = Image.new('L', size, 0); d = ImageDraw.Draw(m)
    for b in boxes: d.rectangle(b, fill=255)
    return m

# Mega Bass (Sony): a small switch OFF, MID, MAX (its silver middle stands under the marks, 18.9 apart) and the lamp ACTIVE
im, a, box = load('mega'); W = box[2]-box[0]; k4 = lambda *b: [round(v*4) for v in b]
def pill(b, r, blur=.6):                 # a rounded shape with smooth edges
    m = Image.new('L', (1000, 480), 0); x0, y0 = 1500, 180
    ImageDraw.Draw(m).rounded_rectangle(k4(b[0]-x0, b[1]-y0, b[2]-x0, b[3]-y0), r*4, fill=255); r = Image.new('L', im.size, 0); r.paste(m.resize((250, 120), Image.LANCZOS), (x0, y0)); return r.filter(ImageFilter.GaussianBlur(blur))
slot = im.copy(); end = im.crop((1680, 214, 1722, 274)); strip = im.crop((1681, 214, 1690, 274)); back = strip.transpose(Image.FLIP_LEFT_RIGHT)
for n, x in enumerate(range(1563, 1681, 9)): slot.paste(strip if n % 2 else back, (x, 214))
slot.paste(end, (1680, 214)); slot.paste(end.transpose(Image.FLIP_LEFT_RIGHT), (1524, 214))
panel = Image.composite(slot, im, pill((1531, 217.5, 1714.5, 270.5), 26.5, .8))
for x0, x1, t, b, f in ((1588, 1622, 271, 284, 1626), (1589, 1619, 210, 217, 1622)):       # the shadow and the shine of the slider's middle on the panel go with it
    m = Image.new('L', im.size, 0); ImageDraw.Draw(m).rectangle((x0, t, x1, b), fill=255); p = panel.copy(); p.paste(panel.crop((f, t-4, f+x1-x0+8, b+5)), (x0-4, t-4)); panel = Image.composite(p, panel, m.filter(ImageFilter.GaussianBlur(1.2)))
X, Y = 1622.3, 299.8; yes = panel; no = panel.copy(); lamp = Image.new('RGB', (240, 240)); d = ImageDraw.Draw(lamp)
for i in range(60): d.ellipse((i*2, i*2, 239-i*2, 239-i*2), fill=(62+i, 24+i*2//3, 9+i//5))
d.ellipse((78, 56, 122, 84), fill=(196, 132, 92)); lamp = lamp.filter(ImageFilter.GaussianBlur(7)).resize((24, 24), Image.LANCZOS); m = Image.new('L', im.size, 0); dot = Image.new('L', (240, 240), 0); ImageDraw.Draw(dot).ellipse((14, 14, 226, 226), fill=255)
m.paste(dot.resize((24, 24), Image.LANCZOS), (round(X-12), round(Y-12))); p = no.copy(); p.paste(lamp, (round(X-12), round(Y-12))); no = Image.composite(p, no, m)
save(no, a, box, 'mega-base'); save(glow(yes, m, (255, 150, 30), ((5, .75), (14, .9), (34, .8))), a, box, 'mega-lit')
form = pill((1533.6, 219.2, 1676, 266.8), 23.4, .5); shade = pill((1532, 218, 1678.5, 270.5), 25, 1.5).point(lambda v: v*.62)
knob = Image.composite(im, Image.new('RGB', im.size, (12, 5, 2)), form).convert('RGBA'); knob.putalpha(ImageChops.lighter(form, shade)); knob = knob.crop((1524, 212, 1688, 278))
for w in WIDTHS: knob.resize((round(knob.width*w/W), round(knob.height*w/W)), Image.LANCZOS).save(os.path.join(out, str(w), 'mega-knob.png'))
print('Mega Bass switch in parts of the width: left at OFF %.5f, one step %.5f, top %.5f; ears %.4f' % ((1524-box[0])/W, 18.9/W, (212-box[1])/W, 50/W))

# XBS: a panel with a slider: MIN (off), MID, MAX. The steps are the first, fourth and seventh of the marks engraved in the slot (42.2 apart); the red line stands over
# them. Panel, slot and slider from xbs-badge.webp, the notches from xbs-notches.webp.
im, a, box = load('xbs'); second = Image.open(os.path.join(here, 'xbs-notches.webp')).convert('RGB'); STEP = 967.5, 1094, 1220.5; RED = 1213; L, R, T, B = 846, 1834, 308, 458; MID = (L+R)//2
def soft(size, edge):                    # a mask that fades out at its edges
    m = Image.new('L', size, 0); ImageDraw.Draw(m).rectangle((edge, edge, size[0]-1-edge, size[1]-1-edge), fill=255); return m.filter(ImageFilter.GaussianBlur(edge/2))
def fill(dst, x0, x1, t, b, s0, s1, flip=True):      # rows t..b from x0 to x1 out of the strip s0..s1, forwards and backwards
    one = im.crop((s0, t, s1, b)); back = one.transpose(Image.FLIP_LEFT_RIGHT) if flip else one; r = Image.new('RGB', (x1-x0, b-t))
    for k, x in enumerate(range(0, x1-x0, s1-s0)): r.paste(one if k % 2 else back, (x, 0))
    dst.paste(r, (x0, t))
empty = im.copy(); fill(empty, 1104, MID, T, B, 1070, 1104); empty.paste(empty.crop((L, T, MID, B)).transpose(Image.FLIP_LEFT_RIGHT), (MID, T))      # right half = left half mirrored
for t, b in ((T, 333), (434, B)):        # the ledges with their marks go on evenly
    for k in range(1, 9): empty.paste(im.crop((988, t, 1072, b)), (988+round(84.4*k), t)) if 988+84.4*k+84 < 1735 else None
keep = Image.new('L', im.size, 0); d = ImageDraw.Draw(keep); d.rectangle((1104, T, 1796, B), fill=255); keep = keep.filter(ImageFilter.GaussianBlur(2)); ImageDraw.Draw(keep).rectangle((0, 0, 1098, im.height), fill=0)
panel = Image.composite(empty, im, keep)
plain = panel.copy(); fill(plain, 850, 1345, 458, 530, 1350, 1488); ImageDraw.Draw(plain).rectangle((0, 0, 0, 0)); tone = [int(sum(im.crop((840, 462, 850, 530)).resize((1, 1), Image.BOX).getpixel((0, 0)))/3), int(sum(plain.crop((850, 462, 1345, 530)).resize((1, 1), Image.BOX).getpixel((0, 0)))/3)]
plain = Image.composite(ImageChops.add(plain, Image.new('RGB', im.size, (max(0, tone[0]-tone[1]),)*3)), plain, Image.linear_gradient('L').rotate(90).transpose(Image.FLIP_LEFT_RIGHT).resize(im.size)); m = Image.new('L', im.size, 0); m.paste(soft((495, 64), 6), (850, 460)); panel = Image.composite(plain, panel, m)      # the printed scale MIN - MAX goes (user: "only notches")
def put(piece, cx, y): panel.paste(piece, (round(cx-piece.width/2), y), soft(piece.size, 4))
for n in STEP: put(second.crop((1098-17, 415, 1098+18, 442)), n+.5, 449)
save(panel, a, box, 'xbs-base')
X0, Y0, X1, Y1 = 1080, 300, 1820, 470; form = Image.new('L', im.size, 0); ImageDraw.Draw(form).rounded_rectangle((1109, 324, 1789, 442), 9, fill=255); form = form.filter(ImageFilter.GaussianBlur(.8))
foot = Image.new('L', im.size, 0); ImageDraw.Draw(foot).rectangle((1201, 438, 1224, 451), fill=190); form = ImageChops.lighter(form, foot.filter(ImageFilter.GaussianBlur(1.2)))
shade = Image.new('L', im.size, 0); ImageDraw.Draw(shade).rounded_rectangle((1107, 330, 1791, 446), 10, fill=215); shade = shade.filter(ImageFilter.GaussianBlur(4)); ImageDraw.Draw(shade).rectangle((0, 455, im.width, im.height), fill=0)
W = box[2]-box[0]; r, g, b = im.split()
line = ImageChops.multiply(ramp(ImageChops.subtract(r, ImageChops.lighter(g, b)), 18, 50), region(im.size, (1192, 326, 1233, 454)))      # the red line is XBS's light: dark, or glowing
dull = Image.composite(Image.merge('RGB', [c.point(lambda v, k=k: v*k) for c, k in ((r, .36), (g, .55), (b, .55))]), im, line); hot = Image.composite(Image.merge('RGB', [c.point(lambda v, o=o: min(255, v*1.12+o)) for c, o in ((r, 25), (g, 22), (b, 14))]), im, line)
hot = glow(hot, line, (255, 38, 26), ((22, .75), (7, .55)))
for name, face in (('xbs-knob', dull), ('xbs-lit', hot)):
    knob = Image.new('RGBA', im.size, (0, 0, 0, 0)); knob.putalpha(shade); top = face.convert('RGBA'); top.putalpha(form); knob.alpha_composite(top); knob = knob.crop((X0, Y0, X1, Y1))
    for w in WIDTHS: knob.resize((round(knob.width*w/W), round(knob.height*w/W)), Image.LANCZOS).save(os.path.join(out, str(w), name+'.png'))
print('XBS slider in parts of the width: left edge at MIN %.5f, one step %.5f, top %.5f; red line at MIN %.5f' % ((X0-RED+STEP[0]-box[0])/W, (STEP[1]-STEP[0])/W, (Y0-box[1])/W, (STEP[0]-box[0])/W))

# Super Bass (Aiwa): the grey key is a part of its own and slides down (off) and up (on, as in the picture); behind the two windows a blue plastic plate rises with it
im, a, box = load('super'); W = box[2]-box[0]; grey = im.convert('L'); panes = []
for cx, cy, rx, ry in ((1481.5, 142.5, 134, 25), (1481, 208, 252, 31)):
    m = Image.new('L', im.size, 0); ImageDraw.Draw(m).ellipse((cx-rx, cy-ry, cx+rx, cy+ry), fill=255); panes.append(ImageChops.multiply(m, grey.point(lambda v: 255*(v < 165))).filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.GaussianBlur(1)))
KEY = [(205, 45), (184, 66), (171, 100), (178, 143), (212, 185), (262, 222), (330, 256), (420, 289), (520, 309), (640, 316), (760, 312), (860, 297), (950, 271), (1030, 236), (1090, 201), (1131, 165), (1154, 128), (1157, 90), (1146, 61), (1115, 45), (1000, 41), (820, 39), (660, 38), (500, 39), (330, 41)]
def curve(p):                            # a smooth line through the points
    r = []
    for i in range(len(p)):
        q = [p[(i+k-1) % len(p)] for k in range(4)]
        for t in (k/8 for k in range(8)): r.append(tuple(.5*(2*q[1][c]+(q[2][c]-q[0][c])*t+(2*q[0][c]-5*q[1][c]+4*q[2][c]-q[3][c])*t*t+(3*q[1][c]-q[0][c]-3*q[2][c]+q[3][c])*t**3) for c in (0, 1)))
    return r
form = Image.new('L', (im.width*2, im.height*2), 0); ImageDraw.Draw(form).polygon([(2*(1170+x/2.129), 2*(300+y/2.129)) for x, y in curve(KEY)], fill=255); form = form.resize(im.size, Image.LANCZOS)
inside = Image.new('RGB', im.size); grain = im.crop((1385, 462, 1575, 474)).convert('L'); flat = grain.resize((1, 1), Image.BOX).getpixel((0, 0))      # what shows above the key when it is down: the floor of the opening, dark in the shadow of its upper edge
tile = Image.new('L', im.size, 0)
for n, (x, y) in enumerate((x, y) for y in range(300, 470, 12) for x in range(1180, 1784, 190)): tile.paste(grain.transpose((Image.FLIP_LEFT_RIGHT, Image.FLIP_TOP_BOTTOM, Image.ROTATE_180)[n % 3]), (x, y))
for y in range(300, 480): v = 8+46*max(0, min(1, (y-316)/40))**1.5; row = tile.crop((0, y, im.width, y+1)); inside.paste(Image.merge('RGB', [row.point(lambda g, k=k: max(0, v*k+(g-flat)*v/90)) for k in (1, .985, .95)]), (0, y))
hole = Image.composite(inside, im, form.filter(ImageFilter.GaussianBlur(1.5)).point(lambda v: min(255, v*3)))
pane = ImageChops.lighter(*panes); wide = pane.filter(ImageFilter.MaxFilter(7)).filter(ImageFilter.GaussianBlur(1.2))
empty = Image.merge('RGB', [grey.point(lambda v, k=k: 9+v*k) for k in (.42, .42, .43)])                          # a dark hole, the shine of the window stays
save(Image.composite(empty, Image.composite(hole.convert('L').convert('RGB'), hole, wide), pane), a, box, 'super-base'); save(hole, a, box, 'super-lit')                   # without the plate, with it (as in the picture)
rim = Image.new('L', im.size, 0); ImageDraw.Draw(rim).rectangle((1180, 100, 1784, 290), fill=255); rim = rim.filter(ImageFilter.GaussianBlur(3))      # the chrome around the windows, lies over the edge of the plate
save(hole, ImageChops.multiply(rim, ImageChops.invert(pane)), box, 'super-rim')
under = Image.new('L', im.size, 0); under.paste(form.filter(ImageFilter.GaussianBlur(2.5)), (0, 7)); ImageDraw.Draw(under).rectangle((0, 0, im.width, 372), fill=0)      # its shadow goes with it
key = Image.composite(im, Image.new('RGB', im.size, (20, 19, 17)), form).convert('RGBA'); key.putalpha(ImageChops.lighter(form, under.point(lambda v: v*.6))); key = key.crop((1240, 308, 1724, 468)); WAY = 27
for w in WIDTHS: key.resize((round(key.width*w/W), round(key.height*w/W)), Image.LANCZOS).save(os.path.join(out, str(w), 'super-knob.png'))
print('Super Bass key in parts of the width: left %.5f, its way %.5f, top when up %.5f; plate: its edge from %.5f up to %.5f; windows from %.5f to %.5f' % ((1240-box[0])/W, WAY/W, (308-box[1])/W, (241-box[1])/W, (114-box[1])/W, (1224-box[0])/W, (1738-box[0])/W))

# S-XBS: the blue glass is lit from behind
im, a, box = load('sxbs'); r, g, b = im.split(); glass = ImageChops.multiply(ramp(ImageChops.subtract(b, r), 18, 50), region(im.size, (230, 150, 1770, 460)))
core = ImageChops.multiply(glass.filter(ImageFilter.GaussianBlur(9)).point(lambda v: 255*(v/255)**3*.6), glass)
bright = Image.merge('RGB', [c.point(lambda v, o=o: min(255, v*1.45+o)) for c, o in ((r, 10), (g, 60), (b, 70))]); lit = Image.composite(bright, im, glass); lit = Image.composite(Image.new('RGB', im.size, (185, 246, 255)), lit, core)
save(im, a, box, 'sxbs-base'); save(glow(lit, glass, (40, 160, 255), ((30, .55), (10, .35))), a, box, 'sxbs-lit')

# BBE: the knob of the small switch slides away from the light. Track without knob = its left half twice, the light taken out of the copy
im, a, box = load('bbe'); L, T, B, MID, LX, LY = 1632-6, 356, 431, 1694, 1658, 393; KX, KY, KR, Q = 1728, 393, 27, 44
def disc(cx, cy, rad, soft):
    m = Image.new('L', im.size, 0); ImageDraw.Draw(m).ellipse((cx-rad, cy-rad, cx+rad, cy+rad), fill=255); return m.filter(ImageFilter.GaussianBlur(soft))
clean = im.copy(); clean.paste(im.crop((1674, 379, 1688, 407)).resize((40, 40), Image.BICUBIC), (LX-20, LY-20), disc(LX, LY, 14, 1.5).crop((LX-20, LY-20, LX+20, LY+20)))
track = clean.copy(); track.paste(clean.crop((L, T, MID, B)).transpose(Image.FLIP_LEFT_RIGHT), (MID, T)); save(Image.composite(Image.new('RGB', im.size, (92, 58, 22)), track, disc(LX, LY, 10, 1)), a, box, 'bbe-base')
on = track.copy(); on.paste(im.crop((L, T, MID-12, B)), (L, T)); on = glow(on, disc(LX, LY, 11, 1), (255, 170, 60), ((20, 1), (7, .8)))
net = Image.new('L', im.size, 0); d = ImageDraw.Draw(net); half = [(119, 247), (140, 247), (157, 268), (157, 402), (140, 423), (119, 423)]; d.polygon(half, fill=255); d.polygon([(2001-x, y) for x, y in half], fill=255); net = net.filter(ImageFilter.GaussianBlur(1))
grille = im.convert('L').filter(ImageFilter.GaussianBlur(.6)); on = Image.composite(colours(grille, lambda v, i: (255, 176, 56)[i]*(1.05-.55*v)), on, net)      # light behind the honeycomb at both sides
save(glow(on, net, (255, 150, 40), ((34, 1), (12, .6))), a, box, 'bbe-lit')
spot = (KX-Q, KY-Q, KX+Q, KY+Q); knob = Image.new('RGBA', (2*Q, 2*Q), (0, 0, 0, 0)); knob.putalpha(disc(KX-1, KY+3, KR+3, 3).crop(spot).point(lambda v: v*.75)); top = im.crop(spot).convert('RGBA'); top.putalpha(disc(KX, KY, KR, .8).crop(spot)); knob.alpha_composite(top)
W = box[2]-box[0]; [knob.resize((round(2*Q*w/W),)*2, Image.LANCZOS).save(os.path.join(out, str(w), 'bbe-knob.png')) for w in WIDTHS]; print('knob in parts of the width: on %.5f, off %.5f, down %.5f, size %.5f' % ((KX-box[0])/W, (2*MID-KX-box[0])/W, (KY-box[1])/W, 2*Q/W))

# Super T-Bass (Aiwa): three push buttons LOW, MID, MAX that light up, letters with light behind the glass, and a window for the metal bars and the laser (drawn live by melt/). The laser, its red
# light and its sparks in the picture are taken out: all of that happens in the window. tbass-base: everything dark; tbass-1, -2, -3: LOW, MID, MAX; tbass-cap1..3: a lit button to press in
im, a, box = load('tbass'); im = Image.composite(im, Image.new('RGB', im.size, (120, 118, 112)), a.point(lambda v: 255*(v > 0))); W = box[2]-box[0]; PUSH = (1458.3, 1608.4, 1757.7); PY = 206.6; WIN = (1415, 390, 1796, 585)
def shape(b, paint, blur=.5, q=4):       # a mask painted four times as large in the box b
    m = Image.new('L', ((b[2]-b[0])*q, (b[3]-b[1])*q), 0); paint(ImageDraw.Draw(m), lambda *v: [(c-b[k % 2])*q for k, c in enumerate(v)]); r = Image.new('L', im.size, 0); r.paste(m.resize((b[2]-b[0], b[3]-b[1]), Image.LANCZOS), b[:2]); return r.filter(ImageFilter.GaussianBlur(blur)) if blur else r
def disk(x, y, r, blur=.7): return shape((int(x-r-9), int(y-r-9), int(x+r+10), int(y+r+10)), lambda d, p: d.ellipse(p(x-r, y-r, x+r, y+r), fill=255), blur)
def box_of(b, blur): m = Image.new('L', im.size, 0); ImageDraw.Draw(m).rectangle(b, fill=255); return m.filter(ImageFilter.GaussianBlur(blur))
top = lambda p: ImageChops.lighter(ImageChops.lighter(*p.split()[:2]), p.split()[2])
tint = lambda g, t: Image.merge('RGB', [g.point(lambda v, k=k: v*k) for k in t])
p = im.copy(); s0, s1 = 1742, 1788; one = im.crop((s0, 424, s1, 472)); flip = one.transpose(Image.FLIP_LEFT_RIGHT)      # edge of the button panel and the groove under it
for k, x in enumerate(range(1466, 1742, s1-s0)): p.paste(one if k % 2 else flip, (x, 424))
clean = Image.composite(p, im, box_of((1500, 427, 1722, 470), 3))
p = clean.copy(); p.paste(clean.crop((1796, 493, 1826, 505)), (1796, 505)); p.paste(clean.crop((1796, 493, 1826, 505)).transpose(Image.FLIP_TOP_BOTTOM), (1796, 509)); clean = Image.composite(p, clean, box_of((1798, 506, 1823, 518), 1))
g = clean.split()[1]; clean = Image.composite(tint(g, (1.012, 1.0, .945)), clean, box_of((1797, 474, 1875, 552), 5))      # the red light on the right side and on the frame of the window
clean = Image.composite(tint(clean.split()[1], (1.012, 1.0, .955)), clean, box_of((1404, 463, 1806, 597), 2))
p = clean.copy(); p.paste(clean.crop((1652, 594, 1672, 612)), (1625, 594)); clean = Image.composite(p, clean, box_of((1629, 597, 1641, 609), 1.2))
# the window grows upwards into the free half of the button panel: the panel's lower end, the groove and the upper edge of the window's frame move up by 83
UP = 83; old = clean; new = old.copy(); plain = old.crop((1392, 326, 1832, 396)); new.paste(plain, (1392, 396)); new.paste(plain.crop((0, 0, 440, 14)), (1392, 462)); side = old.crop((1862, 389, 1874, 476)); [new.paste(side.transpose(Image.FLIP_LEFT_RIGHT) if k % 2 else side, (1862-12*k, 389)) for k in (1, 2, 3)]; new.paste(old.crop((1806, 326, 1834, 396)), (1808, 396))
new.paste(old.crop((1356, 352, 1394, 408)), (1356, 408)); new = Image.composite(new, old, shape((1340, 380, 1880, 490), lambda d, p: d.polygon(p(1356, 404)+p(1866, 384)+p(1866, 474)+p(1356, 462), fill=255), 1.2))
strip = old.copy(); strip.paste(old.crop((1300, 403, 1900, 474)), (1300, 403-UP)); clean = Image.composite(strip, new, shape((1340, 300, 1880, 400), lambda d, p: d.polygon(p(1368, 322)+p(1858, 322)+p(1858, 388)+p(1376, 388), fill=255), 1))
off = clean; zones = []
for n, x in enumerate(PUSH):             # without light: no colour on the panel, on the chrome rings and in the glass
    zone = box_of((x-74.8 if n else 1386, 128, x+74.8 if n < 2 else 1836, 345), 7); zones.append(zone)
    text = shape((1386, 280, 1836, 325), lambda d, p: d.rectangle(p(1386, 282, 1836, 322), fill=255), 3)
    off = Image.composite(tint(top(clean), (1.0, .985, .93)), off, ImageChops.multiply(zone, ImageChops.invert(ImageChops.multiply(text, top(clean).point(lambda v: 255*(v < 120))))))
r, g, b = clean.split(); cold = ImageChops.lighter(ImageChops.subtract(g, r), ImageChops.subtract(b, r)); glassy = ImageChops.multiply(ramp(cold, 16, 34), ImageChops.lighter(region(im.size, (196, 128, 1345, 545)), Image.new('L', im.size, 0))).filter(ImageFilter.GaussianBlur(.6))
dim = Image.merge('RGB', [c.point(lambda v, k=k: k*255*(v/255)**1.5) for c, k in ((r, .34), (g, .50), (b, .56))]); off = Image.composite(dim, off, glassy)
caps = []
for n, x in enumerate(PUSH):             # the glass in the same picture, only its light is out
    glass = disk(x, PY, 45.6); col = ((40, 235, 95), (255, 178, 40), (255, 50, 140))[n]; l = im.convert('L'); q = l.filter(ImageFilter.GaussianBlur(5)); ring = ImageChops.subtract(l, q, 1, 128)      # its fine rings stay
    q = Image.new('RGB', (400, 400)); d = ImageDraw.Draw(q)
    for i in range(200): t = 1-i/200; k = (.30-.10*t if t < .77 else .15+.05*(t-.77)/.23); d.ellipse((i, i, 399-i, 399-i), fill=tuple(round(v*k+9) for v in col))
    hi = Image.new('L', (400, 400), 0); d = ImageDraw.Draw(hi); d.ellipse((58, 34, 342, 250), fill=70); d.ellipse((30, 74, 370, 420), fill=0); q = Image.composite(Image.new('RGB', q.size, (240, 242, 244)), q, hi.filter(ImageFilter.GaussianBlur(7)))
    e = Image.new('RGB', im.size); e.paste(q.resize((94, 94), Image.LANCZOS), (round(x-47), round(PY-47))); e = ImageChops.add(e, Image.merge('RGB', [ring.point(lambda v, c=c: 128+(v-128)*c/255*.8) for c in col]), 1, -128); off = Image.composite(e, off, glass); caps.append(glass)
hole = shape((1405, 380, 1805, 595), lambda d, p: d.rounded_rectangle(p(*WIN), 9*4, fill=255), .4); rim = shape((1400, 376, 1810, 600), lambda d, p: d.rounded_rectangle(p(WIN[0]-4, WIN[1]-4, WIN[2]+3.5, WIN[3]+3.5), 12*4, fill=255), .5); clean = Image.composite(Image.new('RGB', im.size, (31, 30, 28)), clean, rim); off = Image.composite(Image.new('RGB', im.size, (31, 30, 28)), off, rim); off = Image.composite(Image.new('RGB', im.size, (8, 12, 15)), off, hole); save(off, a, box, 'tbass-base')
for n in range(3):
    lamp = ImageChops.multiply(zones[n], ImageChops.invert(hole)); q = Image.composite(clean, off, ImageChops.lighter(ImageChops.multiply(glassy, Image.new('L', im.size, (205, 230, 255)[n])), lamp))
    q = glow(q, glassy, (.15, .85, .6), ((16, (.10, .16, .24)[n]),)); q = glow(q, caps[n], ((.3, 1, .45), (1, .7, .2), (1, .25, .6))[n], ((14, .38),)); save(Image.composite(off, q, hole), a, box, 'tbass-%d' % (n+1))
    x = PUSH[n]; spot = (round(x-50), round(PY-50), round(x+50), round(PY+50)); cap = clean.crop(spot).convert('RGBA'); cap.putalpha(disk(x, PY, 45.6).crop(spot))
    for w in WIDTHS: cap.resize((round(100*w/W),)*2, Image.LANCZOS).save(os.path.join(out, str(w), 'tbass-cap%d.png' % (n+1)))
print('Super T-Bass in parts of the width: buttons at %.5f, %.5f, %.5f, down %.5f, radius %.5f; window from %.5f, %.5f, %.5f wide, %.5f high' % (*[(x-box[0])/W for x in PUSH], (PY-box[1])/W, 45.6/W, (WIN[0]-box[0])/W, (WIN[1]-box[1])/W, (WIN[2]-WIN[0])/W, (WIN[3]-WIN[1])/W))
