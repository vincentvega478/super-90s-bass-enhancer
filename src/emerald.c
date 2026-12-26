/* The emeralds in the main switch, step cut; their light is followed through them (refraction, inner reflections, the green they swallow on the way).
 * emerald WHAT WIDTH HEIGHT SCALE LIT > raw RGBA. WHAT: row = baguettes side by side on the switch's floor, one = the stone for the knob;
 * WIDTH, HEIGHT in picture points, SCALE points for one unit, LIT 1: a lamp behind the stones. gold.py runs it. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ROW 10		/* baguettes, over 2 * LONG units; WIDE: half the floor's height, round at both ends */
#define LONG 26.2
#define WIDE 11.2
typedef struct { double x, y, z; } V;
typedef struct { V p[80]; double d[80]; int n; double x; } Stone;
static Stone one[ROW]; static int lit, row;
static double dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V along(V p, V d, double t) { return (V){ p.x + d.x * t, p.y + d.y * t, p.z + d.z * t }; }
static double hold(double v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static double soft(double a, double b, double v) { v = hold((v - a) / (b - a)); return v * v * (3 - 2 * v); }
static V tilt(V v, double a, double b) { V q = { v.x * cos(a) + v.z * sin(a), v.y, v.z * cos(a) - v.x * sin(a) }; return (V){ q.x, q.y * cos(b) + q.z * sin(b), q.z * cos(b) - q.y * sin(b) }; }
static void side(Stone *s, double x, double y, double far, const double *up, const double *in, int ups, const double *down, const double *low, int downs, double *top)	/* one side of the outline with its steps above and below */
{
	double k = 0, z = 0;
	for (int i = 0; i < ups; i++) { double a = up[i] * M_PI / 180; s->p[s->n] = (V){ sin(a) * x, sin(a) * y, cos(a) }; s->d[s->n++] = sin(a) * (far - k) + cos(a) * z; k += in[i]; z += in[i] * tan(a); }
	*top = z; k = z = 0;
	for (int i = 0; i < downs; i++) { double a = down[i] * M_PI / 180; s->p[s->n] = (V){ sin(a) * x, sin(a) * y, -cos(a) }; s->d[s->n++] = sin(a) * (far - k) + cos(a) * z; k += low[i]; z += low[i] * tan(a); }
}
static void cut_one(void)	/* 16 x 13.8 units, cut corners; the same outline as cut() in gold.py */
{
	static const double UP[] = { 50, 38, 24 }, DOWN[] = { 58, 48, 38 }, IN[] = { 1.05, 1.15, 1.2 }, LOW[] = { 1.6, 1.9, 9 }; Stone *s = one; double w = 7.6, h = 6.5, r = M_SQRT1_2, c = (w + h - 3.05) * r, z = 0;
	const double o[8][3] = { { 1, 0, w }, { 0, 1, h }, { -1, 0, w }, { 0, -1, h }, { r, r, c }, { -r, r, c }, { -r, -r, c }, { r, -r, c } };
	for (int k = 0; k < 8; k++) side(s, o[k][0], o[k][1], o[k][2], UP, IN, 3, DOWN, LOW, 3, &z);
	s->p[s->n] = (V){ 0, 0, 1 }; s->d[s->n++] = z;
}
static void cut_row(void)
{
	static const double UP[] = { 38 }, IN[] = { .62 }, DOWN[] = { 56, 43 }, LOW[] = { .95, 9 }; double half = LONG / ROW;
	for (int i = 0; i < ROW; i++) {
		Stone *s = one + i; double z, w = half - .07, x = s->x = -LONG + half * (2 * i + 1), e = fabs(x) - (LONG - WIDE), q = e > 0 ? asin(hold(e / WIDE)) : 0, sx = x < 0 ? -1 : 1;	/* at the round ends the stones are cut at an angle */
		side(s, 1, 0, w, UP, IN, 1, DOWN, LOW, 2, &z); side(s, -1, 0, w, UP, IN, 1, DOWN, LOW, 2, &z);
		double far = WIDE * cos(q) * cos(q);	/* the tangent of the round end at the stone's middle */
		side(s, sx * sin(q), cos(q), far, UP, IN, 1, DOWN, LOW, 2, &z); side(s, sx * sin(q), -cos(q), far, UP, IN, 1, DOWN, LOW, 2, &z);
		s->p[s->n] = (V){ 0, 0, 1 }; s->d[s->n++] = z;
		double a = .075 * sin(i * 2.4 + .6) + .035 * sin(i * 5.1), b = .05 * sin(i * 3.7 + 1); for (int k = 0; k < s->n; k++) s->p[k] = tilt(s->p[k], a, b);	/* set by hand: none lies quite like its neighbour */
	}
}
static double room(V d, int c, int mirror)	/* what is around the stones: a dark room, a large window at the upper left, strips of light, the lamp behind them */
{
	static const double DAY[] = { .96, 1, 1.02 }, GLOW[] = { .60, 1, .62 }; double v = .02 + .07 * hold(d.z * .5 + .5);
	double a = d.x * -.52 + d.y * .62 + d.z * .59; v += 3.4 * soft(.80, .90, a); a = d.x * .80 + d.y * -.12 + d.z * .59; v += 1.3 * soft(.90, .95, a); v += .9 * soft(.93, .97, d.x * .1 + d.y * -.85 + d.z * .52); v += .55 * soft(.2, .6, d.y) * soft(.75, .35, d.z);
	if (row && mirror) v += 9 * soft(.950, .990, (d.x * -.97 + d.z * .25) / sqrt(1 - d.y * d.y + 1e-9)) * soft(.45, .25, fabs(d.y));	/* a tube along the row, only for the polished outside: the white line on every stone's left edge */
	if (row && !mirror) v += 5 * soft(.55, .95, d.x * .90 + d.z * .43);	/* light from the right goes into the stones: their bright green flank */
	if (d.z > .95) v *= .55;
	return v * DAY[c] + (lit ? (.16 * soft(.1, -.6, d.z) + (row ? 9.5 : 2.1) * soft(.62, .97, d.x * .16 + d.y * -.10 - d.z * .98)) * GLOW[c] : .10 * soft(.1, -.6, d.z));
}
static int leave(const Stone *s, V p, V d, double *t) { int h = -1; *t = 1e9; for (int i = 0; i < s->n; i++) { double v = dot(d, s->p[i]); if (v > 1e-9) { double q = (s->d[i] - dot(p, s->p[i])) / v; if (q < *t) { *t = q; h = i; } } } if (*t < 0) *t = 0; return h; }
static double fresnel(double a, double b, double i, double o) { double s = (a * i - b * o) / (a * i + b * o), p = (a * o - b * i) / (a * o + b * i); return (s * s + p * p) / 2; }
static double look(const Stone *s, double x, double y, int c)	/* < 0: past the stone */
{
	static const double INDEX[] = { 1.572, 1.580, 1.590 }, EAT[2][3] = { { .66, .056, .150 }, { 1.10, .100, .235 } }, SELF[] = { .000, .006, .003 }, TINT[2][3] = { { 1, 1, 1 }, { .38, .94, .47 } };	/* TINT: so thin edges are green too, not turquoise */
	double m = INDEX[c], in = -1e9, t, eat = EAT[row][c]; int h = -1; V p = { x, y, 50 }, d = { 0, 0, -1 };
	for (int i = 0; i < s->n; i++) { double v = dot(d, s->p[i]); if (v < -1e-9) { double q = (s->d[i] - dot(p, s->p[i])) / v; if (q > in) { in = q; h = i; } } }
	leave(s, p, d, &t); if (t <= in) return -1;
	p = along(p, d, in); double i = -dot(d, s->p[h]), o = sqrt(1 - (1 - i * i) / (m * m)), f = fresnel(1, m, i, o), sum = f * room(along(d, s->p[h], 2 * i), c, 1), w = (1 - f) * TINT[row][c];
	V q = { d.x / m, d.y / m, d.z / m }; d = along(q, s->p[h], i / m - o);
	for (int k = 0; k < 14 && w > .004; k++) {
		h = leave(s, p, d, &t); if (h < 0) break; double e = exp(-eat * t); if (lit) sum += w * SELF[c] * (1 - e) / eat; w *= e; p = along(p, d, t); i = dot(d, s->p[h]); double g = 1 - (1 - i * i) * m * m;
		if (g > 0) { o = sqrt(g); f = fresnel(m, 1, i, o); V a = { d.x * m, d.y * m, d.z * m }; a = along(a, s->p[h], o - m * i); sum += w * (1 - f) * room(a, c, 0); w *= f; }
		d = along(d, s->p[h], -2 * i); p = along(p, s->p[h], -1e-7);
	}
	return sum;
}
int main(int argc, char **argv)
{
	if (argc < 6) return 1;
	int w = atoi(argv[2]), h = atoi(argv[3]); double scale = atof(argv[4]); row = !strcmp(argv[1], "row"); lit = atoi(argv[5]); if (row) cut_row(); else cut_one(); int many = row ? 2 : 4;
	for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
		double s[3] = { 0 }, a = 0;
		for (int k = 0; k < many * many; k++) {
			double x = (i + (k % many + .5) / many - w / 2.) / scale, y = -(j + (k / many + .5) / many - h / 2.) / scale; int g = row ? (int)floor((x + LONG) / (2 * LONG / ROW)) : 0; if (g < 0 || g >= ROW) continue;
			double v = look(one + g, x - one[g].x, y, 0); if (v < 0) continue; a++;
			for (int c = 0; c < 3; c++) { if (c) v = look(one + g, x - one[g].x, y, c); s[c] += v * 1.1 / (1 + .30 * v); }
		}
		for (int c = 0; c < 3; c++) putchar(a ? (int)(255 * pow(hold(s[c] / a), 1 / 2.2) + .5) : 0);
		putchar((int)(255 * a / (many * many) + .5));
	}
	return 0;
}
