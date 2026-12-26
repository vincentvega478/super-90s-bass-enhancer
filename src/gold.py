#!/usr/bin/python3
"""Black enamel and chrome (METAL=gold: gold) for the Headphones app: the lettering, the main switch with its emeralds, the rack's nubs and lamps.
Drawn four times as large, then made smaller; one picture point for one screen point (screen scale 3.5). gold.py FOLDER; KNOB=stone: an emerald in the switch's knob too"""
import cairo, math, os, subprocess, sys, tempfile
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont
Q, Z = 3.5, 4                            # screen points for one unit, how much larger it is drawn
def mask(w, h, paint):                   # w, h in units; paint(c) fills white
    W, H = round(w*Q)*Z, round(h*Q)*Z; s = cairo.ImageSurface(cairo.FORMAT_A8, W, H); c = cairo.Context(s); c.scale(W/w, H/h); paint(c); s.flush()
    return Image.frombuffer('L', (W, H), bytes(s.get_data()), 'raw', 'L', s.get_stride(), 1).copy()
def text(c, t, x0, x1, base, cap, font='URW Gothic', wide=1.0, skew=0, slant=0, bold=1):
    """letters from x0 to x1 on the base line, capitals cap high; the space between them fills the width"""
    c.save(); c.select_font_face(font, slant, bold); c.set_font_size(100); k = cap/-c.text_extents('H').y_bearing; e = [c.text_extents(g) for g in t]
    run = sum(g.x_advance for g in e)*k*wide-(e[0].x_bearing+e[-1].x_advance-e[-1].x_bearing-e[-1].width)*k*wide; gap = (x1-x0-run)/max(1, len(t)-1); x = x0-e[0].x_bearing*k*wide
    for g, m in zip(t, e): c.save(); c.translate(x, base); c.transform(cairo.Matrix(k*wide, 0, -skew*k, k, 0, 0)); c.move_to(0, 0); c.text_path(g); c.restore(); c.fill(); x += m.x_advance*k*wide+gap
    c.restore()
METAL = os.environ.get('METAL', 'chrome')      # or gold
GOLD = ((0, (22, 11, 2)), (40, (74, 42, 8)), (85, (140, 90, 24)), (125, (196, 142, 52)), (160, (232, 186, 92)), (195, (252, 222, 142)), (228, (255, 243, 200)), (255, (255, 255, 246)))
CHROME = ((0, (5, 6, 8)), (40, (27, 30, 35)), (85, (74, 80, 89)), (125, (119, 127, 138)), (160, (163, 171, 182)), (195, (205, 211, 219)), (228, (237, 241, 245)), (255, (255, 255, 255)))
RAMP = GOLD if METAL == 'gold' else CHROME
SKY = ((0, 252), (.20, 226), (.42, 158), (.47, 236), (.515, 250), (.535, 30), (.62, 52), (.80, 128), (.94, 206), (1, 236))      # what chrome mirrors from top to bottom: sky, a bright horizon, the dark ground
def between(p, v):
    for (a, x), (b, y) in zip(p, p[1:]):
        if v <= b: return x+(y-x)*max(0, v-a)/(b-a)
    return p[-1][1]
def ramp(l):                             # brightness -> metal
    def at(v, i):
        for (a, p), (b, q) in zip(RAMP, RAMP[1:]):
            if v <= b: return round(p[i]+(q[i]-p[i])*(v-a)/(b-a))
    return Image.merge('RGB', [l.point([at(v, i) for v in range(256)]) for i in range(3)])
def gold(m, bevel=2.2, top=150, bands=26, deep=1):    # raised letters with a sloping edge of `bevel` screen points, light from the upper left, polished tops that mirror a horizon
    n = max(1, round(bevel*Z)); hill = Image.new('L', m.size, 0); e = m
    for k in range(n): e = e.filter(ImageFilter.MinFilter(3)); hill = ImageChops.add(hill, e.point(lambda v: v*(200//n)//255))
    hill = hill.filter(ImageFilter.GaussianBlur(Z*.45)); d = Z//2+1
    lit = ImageChops.subtract(ImageChops.offset(hill, -d, -d), ImageChops.offset(hill, d, d), scale=.36*n/8, offset=128)                          # > 128: the slope looks to the light
    y0, y1 = m.getbbox()[1], m.getbbox()[3]; col = Image.new('L', (1, m.height))
    for y in range(m.height): t = (y-y0)/max(1, y1-y0); col.putpixel((0, y), round(150+(between(SKY, t)-150)*deep) if METAL != 'gold' else max(0, min(255, round(top+bands*(math.cos(t*3.1)*.9+.55*math.exp(-((t-.46)/.07)**2)-.75*math.exp(-((t-.6)/.08)**2))))))
    face = col.resize(m.size); l = ImageChops.add(face, lit, 1, -128); l = l.filter(ImageFilter.GaussianBlur(Z*.3)); im = ramp(l).convert('RGBA'); im.putalpha(m); return im
def down(im): return im.resize((im.width//Z, im.height//Z), Image.LANCZOS)
def laid(m, bevel=2.2, mirror=0, **k):   # gold on enamel: its shadow, and its reflection below when there is room
    g = gold(m, bevel, **k); out = Image.new('RGBA', m.size, (0, 0, 0, 0))
    sh = Image.new('RGBA', m.size, (0, 0, 0, 255)); sh.putalpha(ImageChops.offset(m, 0, round(1.6*Z)).filter(ImageFilter.GaussianBlur(1.6*Z)).point(lambda v: v*.9)); out.alpha_composite(sh)
    if mirror:
        b = m.getbbox(); r = g.crop((0, b[1], m.width, b[3])).transpose(Image.FLIP_TOP_BOTTOM); h = min(r.height, m.height-b[3]-Z); r = r.crop((0, 0, r.width, h)); fade = Image.linear_gradient('L').transpose(Image.FLIP_TOP_BOTTOM).resize((r.width, round(r.height*1.0)))
        r = r.filter(ImageFilter.GaussianBlur(Z*.8)); r.putalpha(ImageChops.multiply(r.getchannel('A'), fade.point(lambda v: v*mirror))); out.alpha_composite(r, (0, b[3]+Z))
    out.alpha_composite(g); return down(out)

HIFI = 'Nimbus Sans'
def pill(c, x, y, w, h, r=None): r = h/2 if r is None else r; c.new_sub_path(); c.arc(x+w-r, y+r, r, -math.pi/2, 0); c.arc(x+w-r, y+h-r, r, 0, math.pi/2); c.arc(x+r, y+h-r, r, math.pi/2, math.pi); c.arc(x+r, y+r, r, math.pi, 1.5*math.pi); c.close_path()
def ring(c, x, y, w, h, t, r=None): pill(c, x, y, w, h, r); pill(c, x+t, y+t, w-2*t, h-2*t, None if r is None else max(.1, r-t)); c.set_fill_rule(cairo.FILL_RULE_EVEN_ODD); c.fill()
def paint(w, h, f):                      # the same in colour
    W, H = round(w*Q)*Z, round(h*Q)*Z; s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H); c = cairo.Context(s); c.scale(W/w, H/h); f(c); s.flush()
    return Image.frombuffer('RGBa', (W, H), bytes(s.get_data()), 'raw', 'BGRa', s.get_stride(), 1).convert('RGBA')
def shine(c, kind, stops, *p):
    g = (cairo.RadialGradient if kind == 'r' else cairo.LinearGradient)(*p); [g.add_color_stop_rgba(o, *[v/255 for v in q[:3]], q[3] if len(q) > 3 else 1) for o, q in stops]; c.set_source(g)
def jewel(c, x, y, r, on):               # a small lamp of coloured glass
    if on: shine(c, 'r', ((0, (255, 170, 50, .75)), (.35, (255, 140, 30, .3)), (1, (255, 120, 20, 0))), x, y, r*.6, x, y, r*3.2); c.arc(x, y, r*3.2, 0, 7); c.fill()
    shine(c, 'r', ((0, (255, 250, 214)), (.35, (255, 206, 96)), (.8, (246, 128, 20)), (1, (168, 70, 8))) if on else ((0, (112, 58, 22)), (.6, (62, 28, 10)), (1, (26, 11, 5))), x-r*.2, y-r*.25, 0, x, y, r); c.arc(x, y, r, 0, 7); c.fill()
    c.save(); c.translate(x-r*.25, y-r*.45); c.scale(1, .55); c.arc(0, 0, r*.42, 0, 7); c.restore(); c.set_source_rgba(1, 1, 1, .75 if on else .4); c.fill()
def step(a, b, v): t = max(0, min(1, (v-a)/(b-a))); return t*t*(3-2*t)
NUB = 3.4                                # half the size of a nub in units
FACE = ((0, .74), (.16, .60), (.36, .40), (.50, .25), (.56, .12), (.80, .09), (.93, .17), (1, .34))      # black chrome, the mirror from top to bottom: dimmed bright room, the horizon, dark rack, a little light from below
def nubs(f):                             # polished pins, like the end of a round metal pin, 12 x 12 units: a mirror face, a sharp dark line, a narrow bright ring with a crescent on top; nub-left, nub-right: what the ring catches of a badge's light beside it
    N = round(12*Q)*Z; u = N/12; cx, cy, R = 6*u, 5.8*u, NUB*u; pin = Image.new('L', (N, N), 0); cut = Image.new('L', (N, N), 0); side = [Image.new('L', (N, N), 0) for i in (0, 1)]; near = lambda v, m, w: math.exp(-(((v-m+180)%360-180)/w)**2)
    for y in range(N):
        for x in range(N):
            a, b = (x+.5-cx)/R, (cy-y-.5)/R; d = math.hypot(a, b); cut.putpixel((x, y), round(255*max(0, min(1, (1-d)*R+.5))))
            if d > 1.03: continue
            d = min(d, 1); w = math.degrees(math.atan2(b, a)); r = math.hypot(a/.80, (b+.10)/.755); s = (b+.10)/.755; across = a/max(d, .01)      # r = 1: the end of the face, which sits a little low
            face = between(FACE, (1-s)/2)
            ring = .98-.12*step(.2, .9, b)*step(.04, 0, abs(d-.92))-.22*step(.1, -.5, b)+.10*near(w, 270, 35); line = .06+.08*near(w, 140, 20)+.06*near(w, 38, 13)
            v = face+(.07-face)*step(.985, 1.01, r); v += (ring-v)*step(1.0+line, 1.03+line, r); v *= 1-.5*step(.965, 1, d)
            pin.putpixel((x, y), max(0, min(255, round(255*v))))
            for i, e in enumerate((1, -1)): side[i].putpixel((x, y), round(255*step(.99, 1.08, r)*step(.05, .85, across*e)))
    out = Image.new('RGBA', (N, N), (0, 0, 0, 0)); out.alpha_composite(paint(12, 12, lambda c: (c.arc(6, 6.8, NUB, 0, 7), c.set_source_rgba(0, 0, 0, 1), c.fill())).filter(ImageFilter.GaussianBlur(Z*1.8)))
    out.alpha_composite(paint(12, 12, lambda c: (c.arc(6, 5.85, NUB+.2, 0, 7), c.set_source_rgba(.01, .01, .015, 1), c.fill())))
    top = Image.merge('RGB', [pin.point(lambda v, k=k: min(255, round(v*k))) for k in (.98, .985, 1.0)]).convert('RGBA'); top.putalpha(cut); out.alpha_composite(top); down(out).save(f+'/nub.png')
    for i, n in enumerate(('left', 'right')): g = Image.new('RGBA', (N, N), (255, 255, 255, 0)); g.putalpha(ImageChops.multiply(side[i], cut)); down(g).save('%s/nub-%s.png' % (f, n))
def cut(c, w, h, k, r=0):                # the outline of the stone, w and h: half its size, k: how much of the corners is cut off
    p = ((w, h-k), (w-k, h), (k-w, h), (-w, h-k), (-w, k-h), (k-w, -h), (w-k, -h), (w, k-h)); c.new_sub_path(); [c.line_to(15+x, 14+y) for x, y in (p[::-1] if r else p)]; c.close_path()
TOOL = []
def stones(what, w, h, lit):             # emerald.c, compiled once
    if not TOOL: TOOL.append(os.path.join(tempfile.mkdtemp(), 'emerald')); subprocess.run(['cc', '-O2', '-o', TOOL[0], os.path.join(os.path.dirname(os.path.abspath(__file__)), 'emerald.c'), '-lm'], check=True)
    W, H = round(w*Q)*Z, round(h*Q)*Z; return Image.frombytes('RGBA', (W, H), subprocess.run([TOOL[0], what, str(W), str(H), str(Q*Z), str(lit)], check=True, stdout=subprocess.PIPE).stdout)
def turned(c):                           # the fine circles of the lathe and two bright sectors
    c.arc(15, 14, 7.6, 0, 7); c.clip()
    for k in range(24):
        c.set_line_width(.16); c.set_source_rgba(*((1, .97, .88, .34) if k % 2 else (.14, .13, .13, .4))); c.arc(15, 14, .3+k*.32, 0, 7); c.stroke()
    for a in range(0, 360, 2):
        v = max(0, math.cos(math.radians(2*(a-52))))**5; w = max(0, math.cos(math.radians(2*(a-142))))**4; c.move_to(15, 14); c.arc(15, 14, 7.6, math.radians(a), math.radians(a+2.2)); c.close_path(); c.set_source_rgba(*((1, 1, 1, .70*v) if v > w else (.05, .06, .08, .55*w))); c.fill()
def switch(f):                           # the toggle's knob, 30 x 30: knob.png, and knob-lit.png that lies on top when the stones are lit
    for lit in (0, 1):
        im = paint(30, 30, lambda c: (c.arc(15, 16, 10.6, 0, 7), c.set_source_rgba(0, 0, 0, 0 if lit else .9), c.fill())).filter(ImageFilter.GaussianBlur(Z*4))
        if os.environ.get('KNOB') == 'stone':      # a polished disc with a large emerald in a chrome setting
            im.alpha_composite(gold(mask(30, 30, lambda c: (c.arc(15, 14, 10.8, 0, 7), c.fill())), 4, top=158, bands=22, deep=.7))
            im.alpha_composite(paint(30, 30, lambda c: (cut(c, 8.6, 7.5, 3.5), c.set_source_rgba(0, 0, 0, .75), c.fill())).filter(ImageFilter.GaussianBlur(Z*1.2)))
        else:                                      # turned chrome
            im.alpha_composite(gold(mask(30, 30, lambda c: (c.arc(15, 14, 10.4, 0, 7), c.fill())), 5, top=158, bands=22, deep=.55)); im.alpha_composite(paint(30, 30, turned)); im.alpha_composite(gold(mask(30, 30, lambda c: (c.arc(15, 14, 8.3, 0, 7), c.arc_negative(15, 14, 7.5, 7, 0), c.fill())), 1.2))
        if lit: g = paint(30, 30, lambda c: (shine(c, 'l', ((0, (60, 255, 150)), (.30, (120, 250, 180)), (.62, (255, 255, 255))), 4.5, 0, 25.5, 0), c.paint())).convert('RGB'); al = im.getchannel('A'); im = ImageChops.multiply(im.convert('RGB'), g).convert('RGBA'); im.putalpha(al)      # the light of the stones beside it
        if os.environ.get('KNOB') == 'stone': im.alpha_composite(gold(mask(30, 30, lambda c: (cut(c, 8.4, 7.3, 3.4), cut(c, 7.4, 6.3, 3.0, 1), c.fill())), 1.6)); im.alpha_composite(ImageChops.offset(stones('one', 30, 30, lit), 0, -round(Q*Z)))      # the stone's middle is the picture's: one unit up
        down(im).save('%s/knob%s.png' % (f, ('', '-lit')[lit]))
def sign(f, name, w, h, t, base, cap, wide, bevel, mirror): laid(mask(w, h, lambda c: text(c, t, 5, w-5, base, cap, HIFI, wide)), bevel, mirror).save('%s/%s.png' % (f, name))
def ui(f):
    os.makedirs(f, exist_ok=True)
    sign(f, 'title', 170, 18, 'HEADPHONES', 14, 10.5, 1.45, 1.9, 0); sign(f, 'enhancers', 292, 24, 'SOUND ENHANCERS', 15, 11.5, 1.45, 2, .4)
    sign(f, 'enhancers-side', 190, 18, 'SOUND ENHANCERS', 12, 8, 1.35, 1.6, .4); sign(f, 'bass', 330, 36, 'BASS CONTROL', 24, 18.5, 1.5, 3, .42)
    for n, t in (('plugged', 'PLUGGED IN'), ('unplugged', 'NOT PLUGGED IN')):      # small flat gold text, 120 x 12
        f0 = ImageFont.truetype('/usr/share/fonts/opentype/urw-base35/NimbusSans-Regular.otf', 28); im = Image.new('RGBA', (420, 42), (196, 150, 76, 0) if METAL == 'gold' else (172, 180, 191, 0)); d = ImageDraw.Draw(im); wd = sum(d.textlength(c, font=f0)+5.6 for c in t)-5.6; x = 210-wd/2
        for c in t: d.text((x, 21), c, font=f0, fill=(196, 150, 76, 255) if METAL == 'gold' else (172, 180, 191, 255), anchor='lm'); x += d.textlength(c, font=f0)+5.6
        im.save('%s/%s.png' % (f, n))
    for n, w, h in (('glare', 411, 684), ('glare-side', 731, 364)):      # light on the enamel; blurred, so a quarter of the size is enough
        m = Image.new('L', (w, h), 0); ImageDraw.Draw(m).polygon([(w*.55, 0), (w*1.05, 0), (w*.45, h*.62), (-w*.05, h*.62)], fill=34); m = m.filter(ImageFilter.GaussianBlur(9)); im = Image.new('RGBA', (w, h), (214, 220, 236, 255)); im.putalpha(m); im.save('%s/%s.png' % (f, n))
    # the toggle: a channel with polished rails, its floor set with baguette emeralds; a lamp behind them lights up
    rim = laid(mask(64, 32, lambda c: ring(c, 4, 3, 56, 26, 2.1)), 3.2); floor = mask(64, 32, lambda c: (pill(c, 5.5, 4.5, 53, 23), c.fill()))
    for on in (0, 1):
        im = Image.new('RGBA', rim.size, (0, 0, 0, 0)); well = paint(64, 32, lambda c: (c.set_source_rgb(.01, .02, .015), c.paint())); well.alpha_composite(stones('row', 64, 32, on))
        if on: im.alpha_composite(down(paint(64, 32, lambda c: (pill(c, 4, 3, 56, 26), c.set_source_rgba(.06, .85, .42, .8), c.fill()))).filter(ImageFilter.GaussianBlur(7))); g = well.filter(ImageFilter.GaussianBlur(Z*2.5)); well = ImageChops.screen(well.convert('RGB'), g.convert('RGB').point(lambda v: v*.45)).convert('RGBA')      # the lit stones glow
        well.alpha_composite(paint(64, 32, lambda c: (shine(c, 'l', ((0, (0, 0, 0, .8)), (1, (0, 0, 0, 0))), 0, 4.5, 0, 9.5), c.paint(), shine(c, 'l', ((0, (0, 0, 0, 0)), (1, (0, 0, 0, .45))), 0, 24, 0, 27.5), c.paint())))      # the rails' shadow
        well.putalpha(floor); im.alpha_composite(down(well)); im.alpha_composite(rim); im.save('%s/toggle-%s.png' % (f, ('off', 'on')[on]))
    switch(f)
    # the rack's polished nubs, and its lamps
    nubs(f)
    for on in (0, 1): im = laid(mask(24, 24, lambda c: (c.arc(12, 12, 4.3, 0, 7), c.arc_negative(12, 12, 3.1, 7, 0), c.fill())), 1.6); g = down(paint(24, 24, lambda c: jewel(c, 12, 12, 3.3, on))); im.alpha_composite(g) if on else im.alpha_composite(g); im.save('%s/lamp-%s.png' % (f, ('off', 'on')[on]))
if __name__ == '__main__': ui(sys.argv[1]+'/ui')
