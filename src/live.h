/* The moving pictures of the Headphones app: what plays right now (through the headphones: sound.h, with their bass; through anything else: tap.h), in ten octaves and as a level, and the window of Super T-Bass, drawn by the graphics chip (melt/). */
#include <fcntl.h>
#include <gtk/gtk.h>
#include <math.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "sound.h"
#include "tap.h"
#include "melt/sim.h"
#include "melt/draw.h"

/* ---- the sound */
static const struct sound *ring; static float want[BARS], usual[BARS], vu;	/* the ten octaves 0..1, their slow average, level in steps 0..14 */
static double quiet = 9;	/* seconds without sound */
static double deep[2] = { -60, -60 };	/* TruBass's meter: the bass left and right, in dB of its scale */
static int lamps(int c) { static const int AT[10] = { -24, -18, -12, -6, -3, 0, 3, 6, 10, 14 }; int n = 0; while (n < 10 && deep[c] >= AT[n]) n++; return n; }
static gboolean filtered(void)	/* the headphones' filter wrote something just now */
{
	static gint64 tried; gint64 now = g_get_monotonic_time();
	if (!ring && now - tried > 500000) {	/* the file is there as soon as the headphones have played once */
		g_autofree char *f = g_build_filename(g_get_user_runtime_dir(), SOUND_FILE, NULL); int fd = open(f, O_RDONLY | O_CLOEXEC); struct stat st; tried = now;
		if (fd >= 0) { if (!fstat(fd, &st) && st.st_size == sizeof(*ring)) { void *p = mmap(NULL, sizeof(*ring), PROT_READ, MAP_SHARED, fd, 0); if (p != MAP_FAILED) ring = p; } close(fd); }
	}
	return ring && ring->magic == SOUND_MAGIC && ring->rate >= 8000 && now - __atomic_load_n(&ring->when, __ATOMIC_RELAXED) < 200000;
}
#define LONG 4096	/* 85 ms, for the lows */
#define SHORT_ 1024	/* 21 ms, from 500 Hz up */
static void fft(float *re, float *im, int n)
{
	static float c[LONG / 2], s[LONG / 2]; if (!c[0]) for (int i = 0; i < LONG / 2; i++) { c[i] = cosf(2 * G_PI * i / LONG); s[i] = -sinf(2 * G_PI * i / LONG); }
	for (int i = 1, j = 0; i < n; i++) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
	for (int l = 2; l <= n; l <<= 1) for (int h = l / 2, st = LONG / l, k = 0; k < h; k++) { float wr = c[k * st], wi = s[k * st]; for (int i = k; i < n; i += l) { float *ar = re + i, *ai = im + i, *br = ar + h, *bi = ai + h, xr = *br * wr - *bi * wi, xi = *br * wi + *bi * wr; *br = *ar - xr; *bi = *ai - xi; *ar += xr; *ai += xi; } }
}
static gboolean hears(void) { return filtered() || (tap.s && g_get_monotonic_time() - tap.loud < 300000); }
static float now[LONG + SHORT_][2];	/* the sound around this moment */
static double fetch(double dt)	/* fetches it; returns the frames per second */
{
	static double at; static gboolean was; gboolean f = filtered(); double rate = f ? ring->rate : tap.rate, to, count; if (!f && !tap.f) return 0;
	if (f) { count = __atomic_load_n(&ring->count, __ATOMIC_ACQUIRE); to = count - SOUND_AHEAD + CLAMP((g_get_monotonic_time() - ring->when) * rate / 1e6, 0, SOUND_AHEAD); } else { count = tap.count; to = tap_heard(); }
	at += dt * rate; if (f != was || fabs(to - at) > .08 * rate) at = to; else at += (to - at) * MIN(1, 4 * dt); was = f;	/* evenly on, although the sound comes in pieces */
	uint32_t end = MIN(count, at + .03 * rate + LONG / 2);	/* the picture is seen a moment later, and what is measured has this moment in its middle */
	double k = pow(10, -(f ? MAX(tap.set, -50) : tap.set) / 20) / (f ? 32768 : 1); for (int i = 0; i < LONG; i++) for (int c = 0; c < 2; c++) now[i][c] = k * (f ? ring->s[(end - LONG + i) % SOUND_FRAMES][c] : tap.f[(end - LONG + i) % TAPPED][c]);
	return rate;
}
static void listen(double dt, gboolean bands)	/* called for every picture; bands: also the ten octaves */
{
	static float re[LONG], im[LONG], win[2][LONG]; static double top = -9, calm; float level = 0; for (int i = 0; i < BARS; i++) want[i] = 0;
	if (!win[0][1]) for (int i = 0; i < LONG; i++) { win[0][i] = .5f - .5f * cosf(2 * G_PI * i / LONG); if (i < SHORT_) win[1][i] = .5f - .5f * cosf(2 * G_PI * i / SHORT_); }
	double rate = hears() ? fetch(dt) : 0;
	if (rate > 0) {
		double l = 0, r = 0; for (int i = LONG / 2 - 1024; i < LONG / 2 + 1024; i++) { l += now[i][0] * (double)now[i][0]; r += now[i][1] * (double)now[i][1]; }
		double db = 10 * log10(MAX(l, r) / 1024 + 1e-9);
		/* quiet recordings are lifted, so that the loudest moments of the last while reach the red steps: at once up, slowly down */
		if (db > top) { top += (db - top) * (1 - exp(-dt / .12)); calm = 0; } else if (db > -60 && (calm += dt) > 2) top -= 2 * dt;
		top = CLAMP(top, -34, 80); double gain = -7 - top; db += gain;
		level = db > -70 ? CLAMP(db + 8 <= 0 ? 9 + (db + 8) / 2.5 : 9 + (db + 8) / 1.6, 1, 14) : 0;	/* its 0 is 8 dB below the loudest tone there is; nine steps from -20 to 0, then five red ones */
		quiet = db > -58 ? 0 : quiet + dt;
		/* the bass alone, below 160 Hz. Its loudest moments of the last while stand at +8, so sudden hits reach the red lamps */
		static double most = -30; double k = 1 - exp(-2 * G_PI * 160 / rate), e[2]; for (int c = 0; c < 2; c++) { double u = 0, v = 0, sum = 0; for (int i = 0; i < LONG / 2 + 1024; i++) { u += k * (now[i][c] - u); v += k * (u - v); if (i >= LONG / 2 - 1024) sum += v * v; } e[c] = 10 * log10(sum / 1024 + 1e-9); }
		double m = MAX(e[0], e[1]); if (m > most) most += (m - most) * (1 - exp(-dt / .12)); else if (db > -60 && calm > 2) most -= 2 * dt;
		most = MAX(most, top - 22); for (int c = 0; c < 2; c++) deep[c] = MAX(db > -60 ? e[c] - most + 8 : -60, deep[c] - 40 * dt);
		for (int k = 0; k < 2 && bands; k++) {
			int n = k ? SHORT_ : LONG; for (int i = 0; i < n; i++) { const float *q = now[(LONG - n) / 2 + i]; re[i] = q[0] * win[k][i]; im[i] = q[1] * win[k][i]; } fft(re, im, n);
			for (int b = k ? 4 : 0; b < (k ? 10 : 4); b++) {
				double f = 31.25 * (1 << b) * n / rate; int a = MAX(1, (int)ceil(f / M_SQRT2)), z = MIN(n / 2 - 1, (int)(f * M_SQRT2)); double p[2] = { 1e-9, 1e-9 };
				for (int i = a; i <= z; i++) { float A = re[i] + re[n - i], B = im[i] - im[n - i], C = im[i] + im[n - i], D = re[n - i] - re[i]; p[0] += .25f * (A * A + B * B); p[1] += .25f * (C * C + D * D); }
				{	/* left or right, whichever is louder; in dB as printed on the glass; the highs a little lifted, and movement shown larger than it is */
					int i = b; float v = (10 * log10(MAX(p[0], p[1]) / (1.5 * n * n / 16)) + gain + 62 + (b > 5 ? 2.2 * (b - 5) : 0)) / 60; v = CLAMP(v, 0, 1.1); usual[i] += (v - usual[i]) * (1 - expf(-dt / 1.6)); want[i] = CLAMP(usual[i] + 1.7f * (v - usual[i]), 0, 1);
				}
			}
		}
	} else { quiet += dt; for (int c = 0; c < 2; c++) deep[c] = MAX(-60, deep[c] - 40 * dt); }
	vu = level > vu ? level : MAX(level, vu - 27 * dt);
	static double said; if ((said += dt) > .5 && g_getenv("HEARD")) { said = 0; g_debug("heard: bass %.0f %.0f dB, rate %.0f, volume %.1f dB, lifted %.1f dB, ahead %.0f ms, level %.0f, octaves %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f", deep[0], deep[1], rate, tap.set, -7 - top, tap.s && tap.rate ? (tap.count - tap_heard()) * 1000 / tap.rate : 0, vu, want[0], want[1], want[2], want[3], want[4], want[5], want[6], want[7], want[8], want[9]); }
}

/* ---- the window: 380 x 195 points of the plate's picture */
#define UNITS 195
#define SHARP 2.0f	/* drawn this much larger, then shrunk: at 2 every screen point is the middle of four */
static struct { int state, w, h, last, slow, seen, calm; GdkGLContext *gl; Draw d; Sim s; GLuint tex[5], fb[5]; gboolean busy[5]; GLsync sync[5]; float on, rest; double owe; } live;	/* state: 0 = not yet, 1 = ready, -1 = cannot */
static void live_start(void) { sim_start(&live.s, 45, UNITS - 47); live.owe = 0; }
static gboolean live_open(GtkWidget *wd, const char *dir)	/* once; takes a moment (the chip's programs) */
{
	if (live.state) return live.state > 0;
	g_autoptr(GError) e = NULL; live.state = -1; live.gl = gdk_surface_create_gl_context(gtk_native_get_surface(gtk_widget_get_native(wd)), &e);
	if (live.gl) { gdk_gl_context_set_allowed_apis(live.gl, GDK_GL_API_GLES); gdk_gl_context_set_required_version(live.gl, 3, 1); if (!gdk_gl_context_realize(live.gl, &e)) g_clear_object(&live.gl); }
	if (!live.gl) { g_warning("window: %s", e ? e->message : "?"); return FALSE; }
	gdk_gl_context_make_current(live.gl); draw_open(&live.d, dir); if (draw_bad) { g_warning("window: no pictures"); return FALSE; }
	live.d.flip = 1; live_start(); live.state = 1; return TRUE;
}
static void live_size(int w, int h, float ss, GdkTexture *print)
{
	if (live.w != w || live.h != h) {
		for (int i = 0; i < 5; i++) if (live.busy[i]) return;	/* a moment later */
		if (live.tex[0]) { glDeleteTextures(5, live.tex); glDeleteFramebuffers(5, live.fb); } glGenTextures(5, live.tex); glGenFramebuffers(5, live.fb); live.w = w; live.h = h;
		for (int i = 0; i < 5; i++) { glBindTexture(GL_TEXTURE_2D, live.tex[i]); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, w, h); smooth(GL_LINEAR); glBindFramebuffer(GL_FRAMEBUFFER, live.fb[i]); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, live.tex[i], 0); }
		if (print) { int pw = gdk_texture_get_width(print), ph = gdk_texture_get_height(print); g_autofree guchar *p = g_malloc(pw * ph * 4); g_autoptr(GdkTextureDownloader) t = gdk_texture_downloader_new(print); gdk_texture_downloader_set_format(t, GDK_MEMORY_R8G8B8A8_PREMULTIPLIED); gdk_texture_downloader_download_into(t, p, pw * 4); draw_print(&live.d, p, pw, ph); }
		live.d.ss = 0;
	}
	if (live.d.ss != ss) draw_size(&live.d, w, h, ss, UNITS, -20);
}
static void live_done(gpointer p) { live.busy[GPOINTER_TO_INT(p) - 1] = FALSE; }
static float live_sharp = SHARP;
static GdkTexture *live_draw(int w, int h, GdkTexture *print)	/* a new picture, w x h screen points */
{
	int i; if (live.state < 1) return NULL;
	gdk_gl_context_make_current(live.gl); live_size(w, h, w > 280 ? MIN(live_sharp, 1.5f) : live_sharp, print);	/* sideways the window is a third larger: 2 would cost pictures */ if (live.w != w || live.h != h) return NULL;
	for (i = 0; i < 5 && live.busy[i]; i++) ;
	if (i == 5) return NULL;
	if (live.sync[i]) { glDeleteSync(live.sync[i]); live.sync[i] = NULL; }
	draw(&live.d, &live.s, live.on, live.fb[i]); live.sync[i] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0); glFlush();
	g_autoptr(GdkGLTextureBuilder) b = gdk_gl_texture_builder_new(); gdk_gl_texture_builder_set_context(b, live.gl); gdk_gl_texture_builder_set_id(b, live.tex[i]); gdk_gl_texture_builder_set_width(b, w); gdk_gl_texture_builder_set_height(b, h); gdk_gl_texture_builder_set_format(b, GDK_MEMORY_R8G8B8A8_PREMULTIPLIED); gdk_gl_texture_builder_set_sync(b, live.sync[i]);
	live.busy[i] = TRUE; return gdk_gl_texture_builder_build(b, live_done, GINT_TO_POINTER(i + 1));
}
static void live_step(double dt, gboolean lit)	/* the movement up to now */
{
	/* without sound the bars stand still at these heights, and the laser comes all the same */
	static const float POSE[10] = { .50f, .62f, .70f, .66f, .55f, .60f, .52f, .44f, .36f, .28f };
	live.on = lit ? MIN(1, live.on + 2.2 * dt) : MAX(0, live.on - 5 * dt); live.rest = quiet > 1.5 ? MIN(1, live.rest + .9 * dt) : MAX(0, live.rest - 4 * dt);
	for (int i = 0; i < BARS; i++) live.s.want[i] = lit ? MAX(want[i], live.rest * POSE[i]) : 0;
	live.owe += MIN(dt, .05) * 120; for (; live.owe >= 1; live.owe--) sim_step(&live.s);
	/* too slow for the screen: a little less sharp, rather than fewer pictures */
	live.seen++; if (dt > .025 && dt < .1) live.slow++;
	if (live.seen >= 90) { live.calm = live.slow > 8 ? live.calm + 1 : 0; if (live.calm > 1 && live_sharp > 1) { live_sharp = MAX(1, live_sharp - .25f); live.calm = 0; g_debug("window: sharpness %.2f", live_sharp); } live.seen = live.slow = 0; }
}
