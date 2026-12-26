#!/usr/bin/python3
"""Makes all pictures of the Headphones app: badges/WIDTH/.. (one picture point for one screen point: 1211 = plates of the rack upright, 1610 = sideways, 651 = sound
enhancers), badges/ui/.. (chrome lettering, emerald switch, nubs, lamps) and the app's icon. The plates come from pictures (badge-photo.py, wow-photo.py,
trubass-photo.py), the chrome and the emeralds are drawn (gold.py, emerald.c). badges.py [FOLDER]; needs python3-cairo, Pillow and the URW fonts."""
import cairo, math, os, subprocess, sys
def rgb(h, a=1): return tuple(int(h[i:i+2], 16)/255 for i in (0, 2, 4))+(a,)
GOLD, WHITE = 'fccc70', 'eef1ee'
def icon(size=512):                      # the app's icon: headphones over bass bars
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, size, size); c = cairo.Context(s); c.scale(size/128, size/128)
    def r(x, y, w, h, q): c.new_sub_path(); c.arc(x+w-q, y+q, q, -math.pi/2, 0); c.arc(x+w-q, y+h-q, q, 0, math.pi/2); c.arc(x+q, y+h-q, q, math.pi/2, math.pi); c.arc(x+q, y+q, q, math.pi, 1.5*math.pi); c.close_path()
    g = cairo.LinearGradient(0, 8, 0, 120); g.add_color_stop_rgba(0, *rgb('d3202c')); g.add_color_stop_rgba(1, *rgb('8d0a14')); r(8, 8, 112, 112, 26); c.set_source(g); c.fill_preserve(); c.set_line_width(2.5); c.set_source_rgba(1, 1, 1, .28); c.stroke()
    c.set_line_width(8.5); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_source_rgba(*rgb(WHITE)); c.arc(64, 66, 34, math.pi, 0); c.stroke()
    for x in (22.5, 88.5): r(x, 62, 17, 34, 7.5); c.fill()
    for i, h in enumerate((13, 27, 38, 27, 13)): r(45.2+i*8, 79-h/2, 5.6, h, 2.8); c.set_source_rgba(*rgb(GOLD)); c.fill()
    return s
if __name__ == '__main__':
    here = os.path.dirname(os.path.abspath(__file__)); out = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else here+'/badges'
    for w in (651, 1211, 1610): os.makedirs('%s/%d' % (out, w), exist_ok=True)
    icon().write_to_png(out+'/headphones.png'); run = lambda *a: subprocess.Popen([sys.executable, here+'/'+a[0], *map(str, a[1:])], stdout=subprocess.DEVNULL)
    jobs = [run('badge-photo.py', out, 651, 1211, 1610), run('gold.py', out), run('wow-photo.py', out, 651), run('trubass-photo.py', out, 1211, 1610)]
    for w in (1211, 1610): jobs.append(run('melt/print.py', round(.19813*w), round(.10140*w), 195, '%s/%d/tbass-print.png' % (out, w)))
    bad = max(j.wait() for j in jobs)
    for f in os.listdir(out+'/651'):
        if f.split('-')[0] not in ('bbe', 'wow'): os.remove(out+'/651/'+f)
    sys.exit(bad)
