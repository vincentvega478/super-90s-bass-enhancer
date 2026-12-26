/* Measures bass.h without any sound: lift per frequency for every style, BBE's delays and treble, distortion, nothing too loud, off = unchanged, no clicks, speed. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "bass.h"
static double thd, ph;
static double level(double rate, double f, double amp, int style, int bbe, int wow)
{
	struct bass s; int32_t i[2], o[2]; double a = 0, b = 0, p = 0; int n = rate, skip = 2 * rate; bass_init(&s, rate, style, bbe, wow);
	for (int t = 0; t < skip + n; t++) { double w = 2 * M_PI * f * t / rate, y; i[0] = i[1] = amp * sin(w) * (FS - 1); bass_run(&s, i, o, style, bbe, wow); if (t >= skip) { y = o[0] / FS; a += y * sin(w); b += y * cos(w); p += y * y; } }
	double m = 2 * hypot(a, b) / n; ph = atan2(b, a); thd = 100 * sqrt(fmax(0, 2 * p / n - m * m)) / m; return 20 * log10(m / amp);
}
static double delay(double f) { level(44100, f, .01, 0, 1, 0); double p1 = ph; level(44100, f + 1, .01, 0, 1, 0); double d = p1 - ph; while (d < 0) d += 2 * M_PI; while (d > 2 * M_PI) d -= 2 * M_PI; return d / (2 * M_PI) * 1000 - (W - 1) / 44.1; }
static int32_t rnd(void) { return (rand() << 1) ^ rand(); }
int main(void)
{
	int bad = 0; double F[] = { 20, 30, 45, 55, 70, 100, 150, 200, 300, 500, 1000, 3000, 10000 }; struct bass s; int32_t i[2], o[2];
	printf("quiet (-40 dB), Hz   "); for (int f = 0; f < 13; f++) printf("%7g", F[f]); puts("");
	for (int k = 1; k <= STYLES; k++) { printf("%-16s     ", STYLE[k].name); for (int f = 0; f < 13; f++) printf("%+7.1f", level(44100, F[f], .01, k, 0, 0)); level(44100, 50, .01, k, 0, 0); printf("   distortion %.3f%%\n", thd); bad += k != 11 && thd > .5; }
	printf("louder (-15 dB), 50 Hz:"); for (int k = 1; k <= STYLES; k++) printf(" %+.1f", level(44100, 50, .178, k, 0, 0)); puts("");
	printf("BBE alone            "); for (int f = 0; f < 13; f++) printf("%+7.1f", level(44100, F[f], .01, 0, 1, 0)); puts("   (single tones: the balance control sees only one band)");
	printf("BBE delay in ms:"); double D[] = { 30, 60, 100, 150, 300, 500, 1000, 3000, 8000 }; for (int f = 0; f < 9; f++) printf("  %g Hz %.2f", D[f], delay(D[f])); puts("");
	for (int m = 0; m < 3; m++) { /* treble gain for dull, normal and sharp sound: 600 Hz with 8 kHz 30, 14 and 0 dB below */
		double h = pow(10, -(m == 0 ? 30 : m == 1 ? 14 : 0) / 20.0) * .02; bass_init(&s, 44100, 0, 1, 0); for (int t = 0; t < 44100; t++) { i[0] = i[1] = (.02 * sin(2 * M_PI * 600 * t / 44100.) + h * sin(2 * M_PI * 8000 * t / 44100.)) * FS; bass_run(&s, i, o, 0, 1, 0); }
		printf("BBE treble for %s sound: %+.1f dB\n", m == 0 ? "dull" : m == 1 ? "normal" : "sharp", 20 * log10(1 + s.gx)); }
	int over = 0; for (int k = 0; k < 4 * (STYLES + 1); k++) { double lp = 0; bass_init(&s, 44100, k / 4, k % 2, k / 2 % 2); srand(k);
		for (int t = 0; t < 44100 * 3; t++) { double n = rand() / (RAND_MAX / 2.0) - 1, b = sin(2 * M_PI * 55 * t / 44100.0) * exp(-(t % 22050) / 6000.0), q; lp += 0.05 * (n - lp);
			q = 1.3 * b + 1.5 * lp + 0.2 * n + ((t / 44100) == 2 ? (t / 441 % 2 ? 1 : -1) : 0); q = clamp(q, -1, 1); i[0] = q * (FS - 1); i[1] = -i[0] / 2; bass_run(&s, i, o, k / 4, k % 2, k / 2 % 2);
			for (int c = 0; c < 2; c++) over += fabs(o[c] / FS) > fmax(fabs(s.x[c][s.t % W] / FS), CEIL) + 1e-6; } }
	printf("full-scale music, all %d combinations: louder than allowed %d\n", 4 * (STYLES + 1), over); bad += over > 0;
	bass_init(&s, 44100, 0, 0, 0); int diff = 0; static int32_t h[60000][2]; for (int t = 0; t < 60000; t++) { h[t][0] = rnd(); h[t][1] = rnd(); bass_run(&s, h[t], o, 0, 0, 0); if (t >= W - 1) diff += o[0] != h[t - W + 1][0] || o[1] != h[t - W + 1][1]; }
	printf("everything off: %d of %d frames changed", diff, 60000 - W + 1); bad += diff > 0;
	diff = 0; bass_init(&s, 44100, 6, 1, 1); for (int t = 0; t < 60000; t++) { bass_run(&s, h[t], o, t < 20000 ? 6 : 0, t < 20000, t < 20000); if (t >= 40000) diff += o[0] != h[t - W + 1][0]; } printf("; after switching off: %d\n", diff); bad += diff > 0;
	double st = 0, ref = 0, last = 0; for (int k = 0; k < 2 * (STYLES + 1); k++) { bass_init(&s, 44100, k / 2, k % 2, 0); for (int t = 0; t < 22050; t++) { i[0] = i[1] = .03 * sin(2 * M_PI * 60 * t / 44100.) * FS; bass_run(&s, i, o, k / 2, k % 2, 0); double y = o[0] / FS; if (t > 3000) ref = fmax(ref, fabs(y - last)); last = y; } }
	bass_init(&s, 44100, 0, 0, 0); for (int t = 0; t < 44100 * 14; t++) { int k = t / 8820; i[0] = i[1] = .03 * sin(2 * M_PI * 60 * t / 44100.) * FS; bass_run(&s, i, o, (k * 3) % (STYLES + 1), (k / 2) % 2, k / 3 % 2); double y = o[0] / FS; if (t > 3000) st = fmax(st, fabs(y - last)); last = y; }
	printf("largest step between samples: %.5f steady, %.5f while switching 70 times\n", ref, st); bad += st > ref * 1.1;
	st = 0; bass_init(&s, 44100, 7, 0, 0); for (int t = 0; t < 44100 * 4; t++) { i[0] = i[1] = .03 * sin(2 * M_PI * 60 * t / 44100.) * FS; bass_run(&s, i, o, (const int[]){ 8, 7, 2, 7 }[t / 5000 % 4], 0, 0); double y = o[0] / FS; if (t > 3000) st = fmax(st, fabs(y - last)); last = y; }
	printf("XBS slider moved 35 times: largest step %.5f\n", st); bad += st > ref * 1.1;
	/* impact: kicks (60 Hz falling from 120, 120 a minute) and a held 60 Hz note; lift in windows after the hit */
	for (int q = 0; q < 2; q++) { int held = q == 1; double A[2][6] = { { 0 } }; for (int on = 0; on < 2; on++) { bass_init(&s, 44100, on * 10, 0, 0); double f = 0; for (int t = 0; t < 44100 * 4; t++) { int u = t % 22050; f += 2 * M_PI * (held ? 60 : 60 + 60 * exp(-u / 900.)) / 44100; if (!u && !held) f = 0;
			i[0] = i[1] = .1 * sin(f) * (held ? 1 : exp(-u / 7000.)) * FS; bass_run(&s, i, o, on * 10, 0, 0); int v = (t - (W - 1)) % 22050; if (t > 66150) { int b = v < 882 ? 0 : v < 1764 ? 1 : v < 3528 ? 2 : v < 7056 ? 3 : v < 14112 ? 4 : 5; A[on][b] += o[0] / FS * (o[0] / FS); } } }
		printf("impact, %s ", held ? "held note:" : "bass drum:"); const char *N[] = { "0-20 ms", "20-40", "40-80", "80-160", "160-320", "later" }; for (int b = 0; b < 6; b++) { double g = 10 * log10(A[1][b] / A[0][b]); printf(" %s %+.1f dB ", N[b], g); if (held) bad += fabs(g) > .3; } puts(""); }
	for (int f = 0; f < 13; f++) { double g = level(44100, F[f], .1, 10, 0, 0); bad += fabs(g) > .5; if (!f) printf("impact, held tones 20 Hz to 10 kHz:"); printf(" %+.2f", g); } puts("");
	/* Mega Bass level 2 against level 1: steady tones at a normal level, bass drums, changing between them */
	printf("level 2 against level 1 (-15 dB): "); for (int f = 0; f < 13; f++) printf(" %.0f Hz %+.1f ", F[f], level(44100, F[f], .178, 9, 0, 0) - level(44100, F[f], .178, 1, 0, 0)); puts("");
	{ double A[2][6] = { { 0 } }; for (int on = 0; on < 2; on++) { bass_init(&s, 44100, on ? 9 : 1, 0, 0); double f = 0; for (int t = 0; t < 44100 * 4; t++) { int u = t % 22050; if (!u) f = 0; f += 2 * M_PI * (60 + 60 * exp(-u / 900.)) / 44100;
			i[0] = i[1] = .1 * sin(f) * exp(-u / 7000.) * FS; bass_run(&s, i, o, on ? 9 : 1, 0, 0); int v = (t - (W - 1)) % 22050; if (t > 66150) A[on][v < 882 ? 0 : v < 1764 ? 1 : v < 3528 ? 2 : v < 7056 ? 3 : v < 14112 ? 4 : 5] += o[0] / FS * (o[0] / FS); } }
	  const char *N[] = { "0-20 ms", "20-40", "40-80", "80-160", "160-320", "later" }; printf("level 2 against level 1, drum:"); for (int b = 0; b < 6; b++) printf("  %s %+.1f dB", N[b], 10 * log10(A[1][b] / A[0][b])); puts("");
	  double lp = 0, st = 0; bass_init(&s, 44100, 1, 0, 0); for (int t = 0; t < 44100 * 8; t++) { i[0] = i[1] = .02 * sin(2 * M_PI * 50 * t / 44100.) * FS; bass_run(&s, i, o, t / 5000 % 2 ? 9 : 1, 0, 0); double y = o[0] / FS; if (t > 44100) st = fmax(st, fabs(y - lp)); lp = y; }
	  printf("changed between the levels 70 times: largest step %.5f\n", st); bad += st > .002; }
	/* TruBass: what it adds to a deep note, and how the punch holds back a loud held one */
	{ double A[] = { .01, .1, .4 }, f0[] = { 40, 60, 80 }; for (int q = 0; q < 3; q++) { printf("TruBass, %.0f Hz note:", f0[q]); for (int a = 0; a < 3; a++) { double c[5][2] = { { 0 } }; bass_init(&s, 44100, 11, 0, 0); for (int t = 0; t < 44100 * 3; t++) { i[0] = i[1] = A[a] * sin(2 * M_PI * f0[q] * t / 44100.) * FS; bass_run(&s, i, o, 11, 0, 0); if (t >= 88200) for (int h = 1; h < 5; h++) { double w = 2 * M_PI * f0[q] * h * t / 44100., y = o[0] / FS; c[h][0] += y * sin(w); c[h][1] += y * cos(w); } }
		printf("  %.0f dB:", 20 * log10(A[a])); for (int h = 1; h < 5; h++) printf(" %+.1f", 20 * log10(2 * hypot(c[h][0], c[h][1]) / 44100 / A[a] + 1e-9)); } puts("   (note, 2nd, 3rd, 4th harmonic)"); } }
	/* WOW: what both sides share against what differs, and the width in tones */
	printf("WOW, same on both sides:   "); for (int f = 0; f < 13; f++) printf("%+6.1f", level(44100, F[f], .1, 0, 0, 1)); puts(""); printf("WOW, opposite on both sides:");
	for (int f = 0; f < 13; f++) { double a = 0, b = 0, w = 2 * M_PI * F[f] / 44100; bass_init(&s, 44100, 0, 0, 1); for (int t = 0; t < 66150; t++) { i[0] = .1 * sin(w * t) * FS; i[1] = -i[0]; bass_run(&s, i, o, 0, 0, 1); if (t >= 22050) { a += o[0] / FS * sin(w * t); b += o[0] / FS * cos(w * t); } } printf("%+6.1f", 20 * log10(2 * hypot(a, b) / 44100 / .1)); } puts("");
	{ double sum = 0, one = 0, two = 0; bass_init(&s, 44100, 0, 0, 1); srand(5); for (int t = 0; t < 88200; t++) { i[0] = i[1] = (rand() / (RAND_MAX / 2.) - 1) * .2 * FS; bass_run(&s, i, o, 0, 0, 1); sum = fmax(sum, fabs((double)o[0] - o[1])); } bass_init(&s, 44100, 0, 0, 1); for (int t = 0; t < 88200; t++) { i[0] = .1 * sin(2 * M_PI * 1000 * t / 44100.) * FS; i[1] = 0; bass_run(&s, i, o, 0, 0, 1); if (t > 44100) { one = fmax(one, fabs(o[0] / FS)); two = fmax(two, fabs(o[1] / FS)); } }
	  printf("WOW: mono music stays mono (largest difference %.0f); a 1 kHz tone only on the left: left %+.1f dB, right %+.1f dB\n", sum, 20 * log10(one / .1), 20 * log10(two / .1)); bad += sum > 1; }
	clock_t c = clock(); bass_init(&s, 44100, 11, 1, 1); for (int t = 0; t < 44100 * 20; t++) { i[0] = i[1] = (int32_t)((uint32_t)t * 7919u << 8); bass_run(&s, i, o, 11, 1, 1); } printf("work for 1 s of music: %.2f ms\n", (clock() - c) * 1000.0 / CLOCKS_PER_SEC / 20);
	puts(bad ? "NOT OK" : "all fine"); return bad;
}
