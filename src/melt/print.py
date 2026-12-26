#!/usr/bin/python3
"""The print on the glass of the Super T-Bass window: print.py WIDTH HEIGHT UNITS OUT.rgba|OUT.png (units: height of the window in points of the picture, the floor is 20 above the lower edge)"""
import cairo, sys; from PIL import Image
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))); from gold import text
w, h, U = int(sys.argv[1]), int(sys.argv[2]), float(sys.argv[3]); s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h); c = cairo.Context(s); c.scale(w/380, h/U); B = U-20; A = 27
def t(q, x0, x1, base, cap, col, wide=1): c.set_source_rgb(*col); text(c, q, x0, x1, base, cap, 'Nimbus Sans', wide, 0, 0, 1)
ice = (.74, .84, .88); t('METALLIC AUDIO VISUALIZER', 12, 158, 18.5, 7.4, ice, .92); t('SPECTRUM VISUALIZER', 251, 368, 18.5, 7.4, ice, .92)
c.set_source_rgb(.36, .80, .86); [(c.rectangle(219+k*1.5, 11.6+k*2.6, 23, 1.3), c.fill()) for k in range(3)]
for x, d in ((35, -1), (345, 1)):
    c.set_source_rgba(.75, .82, .85, .8); c.set_line_width(.8); c.move_to(x+4*d, A); c.line_to(x, A); c.line_to(x, B); c.line_to(x+4*d, B); c.stroke()
    for k in range(1, 12): c.set_line_width(.5); c.move_to(x, A+k*(B-A)/12); c.line_to(x-(3 if k == 6 else 1.8)*d, A+k*(B-A)/12); c.stroke()
for y, q in ((A, '0 dB'), ((A+B)/2, '-30'), (B, '-60')):
    e = {'0 dB': 19, '-30': 14.5, '-60': 14.5}[q]; t(q, 30-e, 30, y+3.2, 6.8, ice); t(q, 350, 350+e, y+3.2, 6.8, ice)
for k, q in enumerate(('31', '63', '125', '250', '500', '1k', '2k', '4k', '8k', '16k')): e = 5.6*len(q)/2; m = 190+(k-4.5)*round(19*w/240)*380/w; t(q, m-e, m+e, B+16, 7.6, ice)
s.flush(); d = bytearray(s.get_data()); d[0::4], d[2::4] = d[2::4], d[0::4]
if sys.argv[4].endswith('.png'): Image.frombytes('RGBa', (w, h), bytes(d)).convert('RGBA').save(sys.argv[4])      # for the app
else: open(sys.argv[4], 'wb').write(d)
