/* Bass styles and BBE for the headphones. None of them is the makers' own circuit:
 *  1   Mega Bass (Sony): round peak at 50 Hz, +12 dB, strongest at low volume, a little treble when quiet (collectors' measurements, descriptions)
 *  9   Mega Bass, level 2 (own idea): the same bass, a little treble at every volume, middle 2.5 dB lower, and the start of each bass hit lifted
 *  2   XBS (Panasonic): plain, wide, warm lift that does not change with the volume (only "extra bass, fixed" is known); 7 and 8 are the same with 6 and 3 dB in place of 9 (its slider at MID and MIN)
 *  3   S-XBS: XBS with a heavy peak at 55 Hz on top (own guess at "Super")
 *  4-6 Super T-Bass 1-3 (Aiwa): narrow and deep, 45 Hz, three steps (the three steps are documented, the shape is a guess)
 *  BBE (separate switch): lows 2.5 ms, middle 0.5 ms later than the treble, without changing their strength; treble lift that follows
 *      the balance of middle and treble: dull music gets more, sharp s-sounds get less (Sound On Sound; US4638258)
 *  10  Super Bass (Aiwa; own idea): only impact: finds bass hits (fast level against slow level of the lows) and lifts 50 to 150 Hz by up to 9 dB for the
 *      first 40 ms of each, gone after about 150 ms; held notes stay as they are
 *  11  TruBass (SRS): both sides summed, bands at 60, 100, 150 and 200 Hz made stronger, and new harmonics of the deepest notes (35 to 90 Hz), from which the
 *      ear completes the note itself; a punch stage (40 ms up, 400 ms down) lets the start of a note through and holds back what stays (US6285767)
 *  WOW (SRS, separate switch like BBE): width = what differs between left and right, through a curve that is strongest in the lows and highs, added to one side
 *      and taken from the other (US5661808, US7907736); what both sides share (voices, bass drum) only gets a little presence (FOCUS, own curve)
 * A guard looks 5 ms ahead and takes back only what was added, never the music, where the sum would not fit.
 * With everything off the samples pass unchanged. */
#include <math.h>
#include <stdint.h>
#include <string.h>
#define W 256			/* frames the guard looks ahead; delay = W - 1 */
#define CEIL 0.98
#define FS 2147483648.0
#define STYLES 11
static const struct style { const char *name; double hz, q, max, min, slope; double shelf_hz, shelf; double treble, air, middle, hit, tru; } STYLE[STYLES + 1] = {
	{ "off" },
	{ "Mega Bass", 50, 1.2, 14, 5, 0.14, 100, 0, 2.5 },
	{ "XBS", 60, 1.0, 0, 0, 0, 80, 9, 0 },
	{ "S-XBS", 55, 1.0, 11.3, 11.3, 0, 80, 9, 0 },
	{ "Super T-Bass 1", 45, 1.6, 5, 5, 0, 100, 1, 0 },
	{ "Super T-Bass 2", 45, 1.6, 9, 9, 0, 100, 1.5, 0 },
	{ "Super T-Bass 3", 45, 1.6, 13, 13, 0, 100, 2, 0 },
	{ "XBS at MID", 60, 1.0, 0, 0, 0, 80, 6, 0 },
	{ "XBS at MIN", 60, 1.0, 0, 0, 0, 80, 3, 0 },
	{ "Mega Bass 2", 50, 1.2, 14, 5, 0.14, 100, 0, 2.5, 2.5, -2.5, 2.2 },	/* hit: times the lows during a hit, comes on top of the +12 dB */
	{ "Super Bass", 50, 1.0, 0, 0, 0, 100, 0, 0, 0, 0, 1.818 },	/* +9 dB */
	{ "TruBass", 50, 1.0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 1 },
};
struct bass {
	double rate; int cur; double sw, bw, step;	/* style in use, how far it and BBE are switched on */
	double b0, a1, a2, z[2][2], lb, lp, lz[2], hb, hp, hz[2];	/* peak, shelf, treble of a style */
	double ap[2], az[2][2], tb, tp, tz[2], c1, c2, m1[2], m2[2];	/* BBE: two all-passes, treble, middle band */
	double ib, ia1, ia2, iz[2][2], ef, es, ig, iup, idn, sup, sdn, ism;	/* impact: band filter, fast and slow level, gain */
	double gu, tgu, ub[7], ua1[7], ua2[7], uz[7][2], ue, ueu, ued, up_, upu, upd, ug;	/* TruBass: gain, four bands, the deep notes (two filters), the harmonics' band; level of the deep notes; punch */
	double ww, wh, wl, wt, whz, wlz, wtz, whp, wlp, wtp, fb, fa1, fa2, fz[2];	/* WOW: how far on, three filters for the width, one for presence */
	double nb, na1, na2, nz[2][2], gn, gh, tgn, tgh;	/* level 2: middle band, its gain, the style's own impact */
	double ms, up, down, mid, high, fast, slow, gb, gs, gt, gx, tgb, tgs, tgt, tgx, follow;	/* level meters, gains, targets */
	double e[2][W], cap[W], sum, rel, r, qv[W]; uint64_t qt[W], t; unsigned qh, qn;	/* guard */
	int32_t x[2][W];
};
static double gain(double db) { return pow(10, db / 20) - 1; }
static double clamp(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
static void bass_target(struct bass *s)
{
	const struct style *y = &STYLE[s->cur]; double l = 10 * log10(2 * s->ms + 1e-12), d = 10 * log10((s->mid + 1e-13) / (s->high + 1e-13));
	s->tgb = gain(clamp(9 - y->slope * (l + 10), y->min, y->max));
	s->tgs = gain(y->shelf); s->tgt = gain(y->air + clamp(y->treble * (1 - (fmax(l, -40) + 40) / 30), 0, y->treble)); s->tgn = gain(y->middle); s->tgh = y->hit; s->tgu = y->tru; s->ug = pow(10, -clamp((20 * log10(s->up_ + 1e-6) + 34) * .30, 0, 7) / 20);
	s->tgx = gain(clamp(5 + 0.4 * (d - 9), 2, 8));
}
static void bass_style(struct bass *s, int n)
{
	const struct style *y = &STYLE[n]; double w = 2 * M_PI * y->hz / s->rate, al, k; s->cur = n; if (!n) return;
	al = sin(w) / (2 * y->q); s->b0 = al / (1 + al); s->a1 = -2 * cos(w) / (1 + al); s->a2 = (1 - al) / (1 + al);
	k = tan(M_PI * y->shelf_hz / s->rate); s->lb = k / (1 + k); s->lp = (1 - k) / (1 + k); 
	memset(s->z, 0, sizeof(s->z)); memset(s->lz, 0, sizeof(s->lz)); bass_target(s); s->gb = s->tgb; s->gs = s->tgs; s->gt = s->tgt; s->gn = s->tgn; s->gh = s->tgh; s->gu = s->tgu;
}
static void band(double hz, double q, double rate, double *b, double *a1, double *a2) { double w = 2 * M_PI * hz / rate, al = sin(w) / (2 * q); *b = al / (1 + al); *a1 = -2 * cos(w) / (1 + al); *a2 = (1 - al) / (1 + al); }
static int bass_alike(int a, int b) { const struct style *x = &STYLE[a], *y = &STYLE[b]; return a && b && x->hz == y->hz && x->q == y->q && x->shelf_hz == y->shelf_hz; }	/* only stronger or weaker */
static void bass_init(struct bass *s, double rate, int style, int bbe, int wow)
{
	double k; static const double AP[2] = { 159, 637 };	/* 2.0 + 0.5 ms at the lowest tones */
	memset(s, 0, sizeof(*s)); s->rate = rate;
	for (int i = 0; i < 2; i++) { k = tan(M_PI * AP[i] / rate); s->ap[i] = (k - 1) / (k + 1); }
	k = tan(M_PI * 9000 / rate); s->hb = 1 / (1 + k); s->hp = (1 - k) / (1 + k);
	k = tan(M_PI * 4000 / rate); s->tb = 1 / (1 + k); s->tp = (1 - k) / (1 + k);
	s->c1 = 1 - exp(-2 * M_PI * 1200 / rate); s->c2 = 1 - exp(-2 * M_PI * 150 / rate);
	s->up = 1 - exp(-1 / (0.04 * rate)); s->down = 1 - exp(-1 / (0.4 * rate)); s->follow = 1 - exp(-1 / (0.02 * rate));
	s->fast = 1 - exp(-1 / (0.005 * rate)); s->slow = 1 - exp(-1 / (0.08 * rate));
	s->ms = 0.5e-3; s->mid = 2e-5; s->high = 1e-6; s->step = 1 / (0.15 * rate); s->rel = 1 - exp(-1 / (0.3 * rate));
	double w = 2 * M_PI * 80 / rate, al = sin(w) / (2 * .7); s->ib = al / (1 + al); s->ia1 = -2 * cos(w) / (1 + al); s->ia2 = (1 - al) / (1 + al);
	w = 2 * M_PI * 700 / rate; al = sin(w) / (2 * .5); s->nb = al / (1 + al); s->na1 = -2 * cos(w) / (1 + al); s->na2 = (1 - al) / (1 + al);
	s->iup = 1 - exp(-1 / (.0015 * rate)); s->idn = 1 - exp(-1 / (.06 * rate)); s->sup = 1 - exp(-1 / (.09 * rate)); s->sdn = 1 - exp(-1 / (.2 * rate)); s->ism = 1 - exp(-1 / (.0015 * rate));
	static const double UF[7][2] = { { 60, 1.5 }, { 100, 1.5 }, { 150, 1.5 }, { 200, 1.5 }, { 56, .9 }, { 56, .9 }, { 150, .75 } }; for (int i = 0; i < 7; i++) band(UF[i][0], UF[i][1], rate, &s->ub[i], &s->ua1[i], &s->ua2[i]);
	s->ueu = 1 - exp(-1 / (.004 * rate)); s->ued = 1 - exp(-1 / (.05 * rate)); s->upu = 1 - exp(-1 / (.04 * rate)); s->upd = 1 - exp(-1 / (.4 * rate)); s->ug = 1;
	k = tan(M_PI * 48 / rate); s->wh = 1 / (1 + k); s->whp = (1 - k) / (1 + k); k = tan(M_PI * 200 / rate); s->wl = k / (1 + k); s->wlp = (1 - k) / (1 + k); k = tan(M_PI * 7000 / rate); s->wt = 1 / (1 + k); s->wtp = (1 - k) / (1 + k);
	band(2700, .6, rate, &s->fb, &s->fa1, &s->fa2); s->ww = !!wow;
	bass_style(s, style); bass_target(s); s->gx = s->tgx; s->sw = !!style; s->bw = !!bbe;
	s->r = 1; s->sum = W; for (int i = 0; i < W; i++) s->cap[i] = 1;
}
static inline void bass_run(struct bass *s, const int32_t in[2], int32_t out[2], int style, int bbe, int wow)
{
	unsigned i = s->t % W, o = (s->t + 1) % W; double need = 1, loud = 0, mid = 0, high = 0, thump = 0, g, d, gi = s->ig, X[2], X1[2], tru = 0, side = 0, focus = 0;
	if (style != s->cur && bass_alike(style, s->cur)) s->cur = style;
	if (!(s->t & 31)) bass_target(s);
	if (style != s->cur) { if (s->sw > 0) s->sw = fmax(0, s->sw - s->step); if (s->sw == 0) bass_style(s, style); }	/* old one out, new one in */
	else if (s->cur && s->sw < 1) s->sw = fmin(1, s->sw + s->step);
	s->bw = bbe ? fmin(1, s->bw + s->step) : fmax(0, s->bw - s->step); s->ww = wow ? fmin(1, s->ww + s->step) : fmax(0, s->ww - s->step);
	s->gb += (s->tgb - s->gb) * s->follow; s->gs += (s->tgs - s->gs) * s->follow; s->gt += (s->tgt - s->gt) * s->follow; s->gn += (s->tgn - s->gn) * s->follow; s->gh += (s->tgh - s->gh) * s->follow; s->gx += (s->tgx - s->gx) * s->follow; s->gu += (s->tgu - s->gu) * s->follow;
	for (int c = 0; c < 2; c++) {
		double x = X[c] = in[c] / FS, a, y;
		a = s->ap[0] * x + s->az[c][0]; s->az[c][0] = x - s->ap[0] * a;
		y = s->ap[1] * a + s->az[c][1]; s->az[c][1] = a - s->ap[1] * y; X1[c] = x + s->bw * (y - x);
	}
	if (s->cur && (s->gu > 1e-4 || s->tgu > 0)) {	/* TruBass, the same for both sides */
		double m = (X1[0] + X1[1]) / 2, v[7], u, t; static const double G[4] = { .55, .85, .80, .45 };
#define BAND(i, in) (v[i] = s->ub[i] * (in) + s->uz[i][0], s->uz[i][0] = s->uz[i][1] - s->ua1[i] * v[i], s->uz[i][1] = -s->ub[i] * (in) - s->ua2[i] * v[i], v[i])
		for (int i = 0; i < 4; i++) tru += G[i] * BAND(i, m);
		u = BAND(4, m); u = BAND(5, u); t = fabs(u); s->ue += (t - s->ue) * (t > s->ue ? s->ueu : s->ued); t = clamp(u / (s->ue * 1.25 + 1e-5), -1, 1);	/* second and third harmonic, as strong as the note asks for */
		t = s->ue * (.95 * (2 * t * t - 1) + .60 * (4 * t * t * t - 3 * t)); tru += BAND(6, t); t = fabs(tru); s->up_ += (t - s->up_) * (t > s->up_ ? s->upu : s->upd); tru *= s->gu * s->ug;
	}
	if (s->ww > 0) {
		double d = (X1[0] - X1[1]) / 2, m = (X1[0] + X1[1]) / 2, h, l, t; h = s->wh * d + s->whz; s->whz = -s->wh * d + s->whp * h; l = s->wl * h + s->wlz; s->wlz = s->wl * h + s->wlp * l; t = s->wt * h + s->wtz; s->wtz = -s->wt * h + s->wtp * t;
		side = s->ww * (.50 * h + .71 * l + .80 * t); focus = s->fb * m + s->fz[0]; s->fz[0] = s->fz[1] - s->fa1 * focus; s->fz[1] = -s->fb * m - s->fa2 * focus; focus *= s->ww * .42;
	} else s->whz = s->wlz = s->wtz = s->fz[0] = s->fz[1] = 0;
	for (int c = 0; c < 2; c++) {
		double x = X[c], x1 = X1[c], kick, body, band, low, tr, bt, y, e, q, n;
		band = s->b0 * x1 + s->z[c][0]; s->z[c][0] = s->z[c][1] - s->a1 * band; s->z[c][1] = -s->b0 * x1 - s->a2 * band;
		kick = s->ib * x1 + s->iz[c][0]; s->iz[c][0] = s->iz[c][1] - s->ia1 * kick; s->iz[c][1] = -s->ib * x1 - s->ia2 * kick; thump = fmax(thump, fabs(kick));
		body = s->nb * x1 + s->nz[c][0]; s->nz[c][0] = s->nz[c][1] - s->na1 * body; s->nz[c][1] = -s->nb * x1 - s->na2 * body;
		low = s->lb * x1 + s->lz[c]; s->lz[c] = s->lb * x1 + s->lp * low;
		tr = s->hb * x1 + s->hz[c]; s->hz[c] = -s->hb * x1 + s->hp * tr;
		bt = s->tb * x1 + s->tz[c]; s->tz[c] = -s->tb * x1 + s->tp * bt;
		s->m1[c] += s->c1 * (x1 - s->m1[c]); s->m2[c] += s->c2 * (x1 - s->m2[c]); d = s->m1[c] - s->m2[c];
		loud = fmax(loud, band * band); mid = fmax(mid, d * d); high = fmax(high, bt * bt);
		e = (x1 - x) + s->sw * (s->gb * band + s->gs * low + s->gt * (1 - s->bw) * tr + s->gn * body + s->gh * gi * kick + tru) + s->bw * s->gx * bt + (c ? focus - side : focus + side);
		y = x + e; s->x[c][i] = in[c]; s->e[c][i] = e;
		if (fabs(y) > CEIL) { q = e > 0 ? CEIL - x : CEIL + x; n = q > 0 ? q / fabs(e) : 0; if (n < need) need = n; }
	}
	s->ef += (thump - s->ef) * (thump > s->ef ? s->iup : s->idn); s->es += (s->ef - s->es) * (s->ef > s->es ? s->sup : s->sdn);	/* a hit: the fast level runs ahead of the slow one */
	s->ig += (clamp((s->ef / (s->es + 3e-4) - 1.25) / 1.5, 0, 1) - s->ig) * s->ism;
	s->ms += (loud - s->ms) * (loud > s->ms ? s->up : s->down);
	s->mid += (mid - s->mid) * (mid > s->mid ? s->fast : s->slow); s->high += (high - s->high) * (high > s->high ? s->fast : s->slow);
	while (s->qn && s->qv[(s->qh + s->qn - 1) % W] >= need) s->qn--;
	if (s->qn && s->qt[s->qh] + W <= s->t) { s->qh = (s->qh + 1) % W; s->qn--; }
	s->qv[(s->qh + s->qn) % W] = need; s->qt[(s->qh + s->qn) % W] = s->t; s->qn++;
	s->r += (1 - s->r) * s->rel; if (s->r > s->qv[s->qh]) s->r = s->qv[s->qh];
	s->sum += s->r - s->cap[i]; s->cap[i] = s->r;
	if (!i) { s->sum = 0; for (int j = 0; j < W; j++) s->sum += s->cap[j]; }
	g = s->sum / W;
	for (int c = 0; c < 2; c++) {
		double y = s->x[c][o] + g * s->e[c][o] * FS;
		out[c] = y >= FS - 1 ? INT32_MAX : y <= -FS ? INT32_MIN : (int32_t)lrint(y);
	}
	s->t++;
}
