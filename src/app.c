/* "Headphones": the app for the headphones' sound. Black enamel with chrome lettering and an emerald switch (the owner's design). SOUND ENHANCERS on top: BBE and SRS WOW, both usable with any
 * bass style. BASS CONTROL below: a rack that scrolls, with six bass styles, one at a time; plates fold away over its edges. The plates are pictures (badges.py), always in
 * full colour; what is on shows in a light of its own. Mega Bass has a switch with three places and XBS a slider with three steps, each with a tap of the vibration motor;
 * Super Bass has a key that slides up (on) and down (off) and takes a blue plastic plate along; Super T-Bass has three lamp buttons and a window that moves with the music
 * (live.h); SRS WOW is a glowing display with a level meter. The toggle is for everything. The app only writes the small file of state.h; the filter in the sound server
 * follows it while music plays. GTK 4, because there the graphics chip draws the moving parts. */
#include <glib-unix.h>
#include "live.h"
#include "state.h"
#define ID "org.htc10.Headphones"
enum { MEGA, XBS, SXBS, TBASS, SUPER, TRUBASS, RACK, BBE = RACK, WOW, N };
/* where = the place in state.h's file, codes = what stands there at step 1, 2, 3; how it shows that it is on: a light comes on, one of three lamp buttons, a display lights up, a rack unit with a button and lamps, a slider with a red
 * line (sets the level only, on and off is separate), a switch whose first place is off, with a lamp, or a key that slides up and lifts a blue plate behind the windows (its upper edge from a to b).
 * ears = how far the picture sticks out above and below its body, in parts of the width; spill = the light that falls on the rack */
enum { FADE, PUSH, GLOW, STRIP, SLIDE, SWITCH, LIFT };
static const struct badge { const char *name; int where; const char *codes; int steps, way; double a, b, ears; float spill[3]; const char *say; } BADGE[N] = {
	{ "mega", 0, "17", 2, SWITCH, 0, 0, .0273, { 1, .51, .09 }, "Mega Bass: round and deep, strongest when the music is quiet; MAX adds impact and treble" }, { "xbs", 0, "2", 1, SLIDE, 0, 0, 0, { 1, .16, .11 }, "XBS: wide, warm bass" },
	{ "sxbs", 0, "3", 1, FADE, 0, 0, 0, { .2, .65, 1 }, "S-XBS: the same, much heavier" }, { "tbass", 0, "456", 3, PUSH, 0, 0, 0, { .12, .88, .55 }, "Super T-Bass: very deep, three strengths" },
	{ "super", 0, "8", 1, LIFT, .09407, .02619, 0, { .2, .35, 1 }, "Super Bass: more impact for bass hits" }, { "trubass", 0, "9", 1, STRIP, 0, 0, 0, { 1, .74, .16 }, "TruBass: deep notes that small headphones cannot play, heard through their harmonics" },
	{ "bbe", 1, "1", 1, FADE, 0, 0, 0, { 1, .63, .2 }, "BBE: clearer treble" }, { "wow", 5, "1", 1, GLOW, 0, 0, 0, { .27, .88, .8 }, "SRS WOW: wider, with voices to the front" } };
/* the moving part of XBS, Mega Bass and Super Bass (printed by badge-photo.py): its left edge at the first step, one step (Super Bass: upwards), its top (Super
 * Bass: when it is up); the finger's way for one step (the switches are small, so the finger moves further than they do); the badge left of slot is a button */
static const struct slide { double left, step, top, finger, slot; } PART[] = { [SLIDE] = { .41187, .06736, .10863, .06736, .40 }, [SWITCH] = { .78603, .01032, .10808, .045, .765 }, [LIFT] = { .62854, .01443, .12988, .045, .51 } };
#define PANE_LEFT .62	/* the windows of Super Bass */
#define PANE_RIGHT .895
#define LAST(g) ((g)->way == SLIDE ? 2 : (g)->steps)	/* the last place of a slider or switch */
#define SLIDE_RED .48269	/* XBS's red line at MIN */
#define KNOB_ON .89522	/* the knob of BBE's small switch, in parts of the badge's width (printed by badge-photo.py) */
#define KNOB_OFF .85831
#define KNOB_DOWN .17861
static const double CAP[3] = { .73859, .81664, .89428 };	/* Super T-Bass: its buttons, and its window (printed by badge-photo.py) */
#define CAP_DOWN .083
#define CAP_R .0237
#define WIN_X .71607
#define WIN_Y .17837
#define WIN_W .19813
#define WIN_H .10140
#define KEY_X .14124	/* TruBass: its button; its meter: left, top, where its two rows part, the end of the first lamp, one lamp; the lamp CLIP (printed by trubass-photo.py) */
#define KEY_Y .08827
#define KEY_R .01572
#define ROWS_X .69487
#define ROWS_Y .04464
#define ROWS_PART .07162
#define ROWS_FIRST .71750
#define ROWS_STEP .01596
#define CLIP_X .86143
#define CLIP_Y .06929
#define BALL .47017	/* SRS WOW: its orange ball, the sign TruBass, the meter: left, top; lower end of its lowest step, one step (printed by wow-photo.py) */
#define SIGN_X .74862
#define SIGN_Y .11602
#define METER_X .83149
#define METER_Y .06133
#define METER_END .19833
#define METER_STEP .00945
#define UPRIGHT 346	/* badge widths that have a set of pictures of their own (at the screen's scale of 3.5); anything between would be scaled and blurred */
#define SIDEWAYS 460
#define SMALL 186
#define DOT 3.5	/* the pictures of the lettering are made for this scale */
#define EAR 20	/* the rack's black plate around a badge */
#define PAD 7
#define GAP 5
typedef struct { GtkWidget parent; int i; } Badge; typedef struct { GtkWidgetClass parent; } BadgeClass; G_DEFINE_TYPE(Badge, badge, GTK_TYPE_WIDGET)
typedef struct { GtkWidget parent; } Rack; typedef struct { GtkWidgetClass parent; } RackClass; G_DEFINE_TYPE(Rack, rack, GTK_TYPE_WIDGET)
typedef struct { GtkWidget parent; } Toggle; typedef struct { GtkWidgetClass parent; } ToggleClass; G_DEFINE_TYPE(Toggle, toggle, GTK_TYPE_WIDGET)
typedef struct { GtkWidget parent; } Page; typedef struct { GtkWidgetClass parent; } PageClass; G_DEFINE_TYPE(Page, page, GTK_TYPE_WIDGET)
static struct button { GtkWidget *w; GdkTexture *base, *lit[3], *knob, *rim, *panel, *flat, *haze[3], *gleam[2]; int hw[3], hh[3]; double ratio, light, goal, in, speed, age, bx, by, bw; gboolean held, sinking, drag, wait, feel; int at, on, cap; double from, raw, glow; guint tick; gint64 last; } B[N];
static GtkWidget *window, *page, *rack, *roll, *tog; static GtkAdjustment *adj; static int set[2], plugged = -1, strength = 1; static double full = .28;	/* strength: Super T-Bass's last one */
static struct { double light, glint; gboolean on; guint tick; gint64 last; } T = { .glint = 2 };
static enum { TITLE, ENHANCERS, ENHANCERS_SIDE, BASS, PLUGGED, UNPLUGGED, GLARE, GLARE_SIDE, TOGGLE_OFF, TOGGLE_ON, KNOB, KNOB_LIT, NUB, LAMP_OFF, LAMP_ON, NUB_LEFT, NUB_RIGHT, PRINT, DARK, UI } ui_dummy G_GNUC_UNUSED;
static const char *const UINAME[UI] = { "title", "enhancers", "enhancers-side", "bass", "plugged", "unplugged", "glare", "glare-side", "toggle-off", "toggle-on", "knob", "knob-lit", "nub", "lamp-off", "lamp-on", "nub-left", "nub-right" };
static GdkTexture *G[UI], *picture_now;	/* picture_now: the window's last picture */

static void show(void); static void awake(void);
static const char *folder(void) { const char *p = g_getenv("HEADPHONES_PICTURES"); return p ? p : "/usr/local/share/htc10/badges"; }
static int level(const struct badge *g, const char s[STATE])	/* 0 = off, 1.. = its steps */
{
	const char *p = s[g->where] == '0' ? NULL : strchr(g->codes, s[g->where]); return p ? p - g->codes + 1 : 0;
}
static void set_level(const struct badge *g, char s[STATE], int l) { s[g->where] = l ? g->codes[l - 1] : '0'; state_save(s); show(); }
static void buzz(void)	/* one tap of the motor, the same as for the touch buttons; feedbackd keeps to the phone's profile (silent: nothing) */
{
	static GDBusConnection *bus; if (!bus) bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
	g_debug("step"); if (bus) g_dbus_connection_call(bus, "org.sigxcpu.Feedback", "/org/sigxcpu/Feedback", "org.sigxcpu.Feedback", "TriggerFeedback", g_variant_new("(ssa{sv}i)", ID, "button-pressed", NULL, -1), NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, NULL, NULL, NULL);
}
static void slide_to(struct button *b, int l)
{
	const struct badge *g = &BADGE[b - B]; char s[STATE]; state_load(s);
	if (g->way != SLIDE) { if (level(g, s) != l) { if (l || level(g, s)) set_level(g, s, l); } return; }
	if (s[0] == '2' && s[4] == '0' + l) return;
	s[4] = '0' + l; set_level(g, s, 1);	/* moving XBS's slider also switches it on */
}
static void step(struct button *b)	/* the slider reaches a step */
{
	int n = lround(b->light); if (n == b->at || fabs(b->light - n) > .08) return;
	b->at = n; if (b->feel) buzz();
	if (b->drag || (b->feel && n == b->goal)) slide_to(b, n);
}
static double lamp(const struct button *b) { return BADGE[b - B].way >= SLIDE ? b->glow : MIN(1, b->light); }	/* how far it is on, 0..1 */
static void again(struct button *b) { g_clear_object(&b->flat); gtk_widget_queue_draw(b->w); }	/* something on it moved */
static void redraw(struct button *b) { again(b); gtk_widget_queue_draw(b - B < RACK ? rack : page); }	/* its light falls on what is behind it */

/* The moving parts: light = how far the light is on (steps: 0..3) or where the slider is, glow = the slider's light, in = how far the badge is pressed in (a spring, so it swings a little past its place) */
static gboolean move(GtkWidget *w, GdkFrameClock *clock, gpointer p)
{
	struct button *b = p; const struct badge *g = &BADGE[b - B]; gint64 now = gdk_frame_clock_get_frame_time(clock); double t = b->last ? MIN((now - b->last) / 1e6, .05) : 1 / 60., was = lamp(b);
	double v = g->way == GLOW ? 2.4 : g->steps > 1 ? 9 : 5; b->last = now; b->age += t;
	if (g->way >= SLIDE) { if (!b->drag) { b->light += (b->goal - b->light) * (1 - exp(-t * (g->way == LIFT ? 15 : 20))); if (fabs(b->goal - b->light) < .004) b->light = b->goal; } step(b); if (b->light == b->goal && !b->drag) b->feel = FALSE; b->glow = b->on ? MIN(1, b->glow + 7 * t) : MAX(0, b->glow - 5 * t); }
	else b->light = b->light < b->goal ? MIN(b->goal, b->light + v * t) : MAX(b->goal, b->light - (g->way == GLOW ? 3 : 1.6) * v * t);
	if (b->in > .9) b->sinking = FALSE;	/* a quick tap still goes all the way in */
	double to = (b->held || b->sinking) && g->way != LIFT, o = to ? 48 : 30, d = to ? .9 : .42;
	for (int k = 0; k < 8; k++) { b->speed += (o * o * (to - b->in) - 2 * d * o * b->speed) * t / 8; b->in += b->speed * t / 8; }
	if (lamp(b) != was) redraw(b); else again(b);
	if (b->light != b->goal || (g->way >= SLIDE && b->glow != b->on) || to || fabs(b->in) > .004 || fabs(b->speed) > .1) return G_SOURCE_CONTINUE;
	b->in = b->speed = 0; b->tick = 0; b->last = 0; return G_SOURCE_REMOVE;
}
static void start(struct button *b) { if (!b->tick) { b->last = 0; b->tick = gtk_widget_add_tick_callback(b->w, move, b, NULL); } }
static gboolean toggling(GtkWidget *w, GdkFrameClock *clock, gpointer p)	/* the toggle's knob, and a glint that runs over the gold when it goes on */
{
	gint64 now = gdk_frame_clock_get_frame_time(clock); double t = T.last ? MIN((now - T.last) / 1e6, .05) : 1 / 60.; T.last = now;
	T.light = T.on ? MIN(1, T.light + t / .28) : MAX(0, T.light - t / .28); if (T.glint < 1) T.glint += t / 1.1;
	gtk_widget_queue_draw(w); if (T.glint < 1.05) gtk_widget_queue_draw(page);
	if (T.light != T.on || T.glint < 1) return G_SOURCE_CONTINUE;
	T.tick = 0; T.last = 0; return G_SOURCE_REMOVE;
}
static void show(void)
{
	char s[STATE]; state_load(s); gboolean on = state_on(s);
	for (int i = 0; i < N; i++) {
		struct button *b = &B[i]; int l = level(&BADGE[i], s), slide = BADGE[i].way >= SLIDE, was = b->on; b->on = l > 0; if (i == TBASS && l) strength = l; if (BADGE[i].way == SLIDE) l = s[4] - '0';	/* XBS's slider keeps its place when off */
		if (!slide || !b->drag) b->goal = l;
		if (b->on && !was) { b->age = 0; if (i == TBASS && live.state > 0 && live.on == 0) live_start(); }
		if (gtk_widget_get_mapped(b->w)) start(b); else { b->light = b->at = l; b->glow = b->on; b->age = 9; again(b); }
	}
	if (gtk_widget_get_mapped(tog)) { if (on && !T.on) T.glint = -.12; T.on = on; if (!T.tick && (T.light != on || T.glint < 1)) T.tick = gtk_widget_add_tick_callback(tog, toggling, NULL, NULL); } else T.light = T.on = on;
	gtk_accessible_update_state(GTK_ACCESSIBLE(tog), GTK_ACCESSIBLE_STATE_CHECKED, on ? GTK_ACCESSIBLE_TRISTATE_TRUE : GTK_ACCESSIBLE_TRISTATE_FALSE, -1); awake();
}
static void press(int i)	/* the next step, after the last one off */
{
	const struct badge *g = &BADGE[i]; char s[STATE]; state_load(s); int l = level(g, s); if (g->way >= SWITCH) B[i].feel = TRUE;
	if (g->way == PUSH) { int c = B[i].cap; if (c) buzz(); set_level(g, s, !c ? (l ? 0 : strength) : c == 1 && l == 1 ? 0 : c); return; }	/* OFF/LOW, MID, MAX; beside the buttons: off, or as it was */
	if (g->way == STRIP) buzz();
	set_level(g, s, (l + 1) % (g->steps + 1));
}
static void changed(GFileMonitor *m, GFile *a, GFile *b, GFileMonitorEvent e, gpointer p) { show(); }	/* the tile in the top menu */

/* ---- what moves with the music: the window of Super T-Bass and the meter of SRS WOW */
static double folded(struct button *b, gboolean *up)	/* how far a plate of the rack is out of sight, 0..1; up: over the upper edge */
{
	graphene_rect_t r; if (!adj || !gtk_widget_compute_bounds(b->w, rack, &r)) return 0;
	double y = r.origin.y - gtk_adjustment_get_value(adj), h = r.size.height, high = gtk_adjustment_get_page_size(adj), a = MAX(0, -y) / h, c = MAX(0, y + h - high) / h; if (high < 1) return 0; *up = a > c; return MIN(1, MAX(a, c));
}
static gboolean shows(int i) { gboolean up; return gtk_widget_get_mapped(B[i].w) && folded(&B[i], &up) < .97; }
/* a meter that has just been switched on runs once up to the top, then it follows the music */
static gboolean sweeps(const struct button *b) { return b->on && b->age < 1.15; }
static int swept(const struct button *b, int n, int top) { double a = b->age; return a < .3 ? 0 : a < .62 ? lround(top * (a - .3) / .32) : a < 1.1 ? MAX(n, lround(top * (1.1 - a) / .48)) : n; }
static guint beat_tick, poll; static gint64 beat_last;
static gboolean moving(GtkWidget *w, GdkFrameClock *clock, gpointer p)
{
	gint64 now = gdk_frame_clock_get_frame_time(clock); double t = beat_last ? (now - beat_last) / 1e6 : 1 / 60.; beat_last = now; static int steps;
	gboolean win = live.state > 0 && (B[TBASS].on || live.on > 0) && shows(TBASS), unit = B[TRUBASS].on && shows(TRUBASS), active = gtk_window_is_active(GTK_WINDOW(window)); static double away; away = active ? 0 : away + t;
	for (int i = 0; i < N; i++) if (!B[i].tick && B[i].age < 1.2) B[i].age += t;	/* its own clock stops when nothing on it moves */
	listen(t, win); int n = B[WOW].on || B[WOW].light > 0 ? lround(vu) : 0; if (n != steps || B[WOW].age < 1.2) again(&B[WOW]); steps = n;
	static int rows; int two = unit ? lamps(0) * 16 + lamps(1) : 0; if (two != rows || (unit && B[TRUBASS].age < 1.2)) again(&B[TRUBASS]); rows = two;
	if (win) { static int odd; gboolean up; live_step(t, B[TBASS].on); if (folded(&B[TBASS], &up) < .002 || (odd ^= 1)) again(&B[TBASS]); if (folded(&B[TBASS], &up) >= .002) live.seen = live.slow = 0; }	/* while its plate is turned, every other picture is enough */
	if (away < 2 && (win || ((B[WOW].on || n || unit) && quiet < 1) || sweeps(&B[WOW]) || (unit && sweeps(&B[TRUBASS])))) return G_SOURCE_CONTINUE;
	beat_tick = 0; away = 0; return G_SOURCE_REMOVE;
}
static void awake(void)
{
	tap_need(page && gtk_widget_get_mapped(page) && gtk_window_is_active(GTK_WINDOW(window)) && ((B[TBASS].on && shows(TBASS)) || (B[TRUBASS].on && shows(TRUBASS)) || B[WOW].on));
	if (beat_tick || !page || !gtk_widget_get_mapped(page) || !gtk_window_is_active(GTK_WINDOW(window))) return; 
	gboolean unit = B[TRUBASS].on && shows(TRUBASS); if ((B[TBASS].on && live.state > 0 && shows(TBASS)) || ((B[WOW].on || unit) && hears()) || sweeps(&B[WOW]) || (unit && sweeps(&B[TRUBASS])) || live.on > 0) { beat_last = 0; beat_tick = gtk_widget_add_tick_callback(page, moving, NULL, NULL); }
}
static gboolean polled(gpointer p) { awake(); return G_SOURCE_CONTINUE; }
static void active(GObject *o, GParamSpec *ps, gpointer p) { awake(); }

/* ---- pictures */
static GHashTable *early; static GMutex lock; static GThreadPool *readers;	/* pictures read by several threads while the app starts */
static void reads(gpointer f, gpointer d) { GdkTexture *t = gdk_texture_new_from_filename(f, NULL); g_mutex_lock(&lock); if (t) g_hash_table_insert(early, f, t); else g_free(f); g_mutex_unlock(&lock); }
static GdkTexture *file(const char *dir, const char *name)
{
	g_autofree char *f = g_strdup_printf("%s/%s/%s.png", folder(), dir, name); gpointer k = NULL, t = NULL; if (early && g_hash_table_steal_extended(early, f, &k, &t)) { g_free(k); return t; }
	return gdk_texture_new_from_filename(f, NULL);
}
static void read_early(void)	/* everything the upright page needs */
{
	static const char *const DIRS[] = { "ui", "651", "1211" }; early = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_object_unref); readers = g_thread_pool_new(reads, NULL, 4, FALSE, NULL);
	for (int i = 2; i >= 0; i--) { g_autofree char *d = g_build_filename(folder(), DIRS[i], NULL); GDir *g = g_dir_open(d, 0, NULL); const char *n; if (!g) continue; while ((n = g_dir_read_name(g))) if (g_str_has_suffix(n, ".png") && !strstr(n, "-cap") && !(i == 2 && g_str_has_prefix(n, "bbe"))) g_thread_pool_push(readers, g_build_filename(d, n, NULL), NULL); g_dir_close(g); }
}
static void read_done(void) { g_thread_pool_free(readers, FALSE, TRUE); g_debug("pictures read"); }
static GdkTexture *picture(int px, int i, const char *what) { char d[8], n[40]; g_snprintf(d, sizeof(d), "%d", px); g_snprintf(n, sizeof(n), "%s-%s", BADGE[i].name, what); return file(d, n); }
static guint settling; static gboolean settle(gpointer p);
static void load(int px, int which)	/* the rack's (0) or the enhancers' (1) pictures for this width; without such a set the old ones stay and get scaled */
{
	if (px == set[which]) return;
	GdkTexture *t = picture(px, which ? BBE : MEGA, "base"); if (!t) return;
	g_object_unref(t); set[which] = px;
	for (int i = which ? RACK : 0; i < (which ? N : RACK); i++) {
		struct button *b = &B[i]; static const char *const LIT[][3] = { [FADE] = { "lit" }, [PUSH] = { "1", "2", "3" }, [GLOW] = { "lit", "trubass", "meter" }, [STRIP] = { "lit", "meter", "clip" }, [SLIDE] = { "lit" }, [SWITCH] = { "lit" }, [LIFT] = { "lit" } };
		g_clear_object(&b->flat); g_clear_object(&b->base); g_clear_object(&b->knob); g_clear_object(&b->rim); for (int k = 0; k < 3; k++) { g_clear_object(&b->lit[k]); if (LIT[BADGE[i].way][k]) b->lit[k] = picture(px, i, LIT[BADGE[i].way][k]); }
		b->base = picture(px, i, "base"); if (i == BBE || BADGE[i].way >= SLIDE) b->knob = picture(px, i, "knob"); if (BADGE[i].way == LIFT) b->rim = picture(px, i, "rim");
	}
	if (live.state) settling = settling ? settling : g_idle_add_full(G_PRIORITY_LOW, settle, NULL, NULL);
	if (!which) { g_clear_object(&G[PRINT]); g_clear_object(&G[DARK]); g_clear_object(&picture_now); G[PRINT] = picture(px, TBASS, "print"); G[DARK] = picture(px, TBASS, "window"); }
}
/* not gtk_snapshot_append_scaled_texture: that one first shrinks the picture to 1 point per unit (370 wide) and the screen blows it up again */
static void put(GtkSnapshot *s, GdkTexture *t, float x, float y, float w, float h) { if (t) gtk_snapshot_append_texture(s, t, &GRAPHENE_RECT_INIT(x, y, w, h)); }
static void sign(GtkSnapshot *s, int k, double x, double y) { if (G[k]) put(s, G[k], x, y, gdk_texture_get_width(G[k]) / DOT, gdk_texture_get_height(G[k]) / DOT); }
static void middle(GtkSnapshot *s, int k, double x, double y) { if (G[k]) sign(s, k, x - gdk_texture_get_width(G[k]) / DOT / 2, y - gdk_texture_get_height(G[k]) / DOT / 2); }
static void faded(GtkSnapshot *s, double a) { if (a < 1) gtk_snapshot_push_opacity(s, a); }
static double scale_of(GtkWidget *w) { return gdk_surface_get_scale(gtk_native_get_surface(gtk_widget_get_native(w))); }
/* the light around a plate (or its shadow): a blurred box in its colour, reaching mx, my further than the box; edge > 0: cut off there with round corners. Calculated once, small (it has no
 * edges). The chip's own blurred shadows and rounded clips take 20 ms each on turned plates */
static GdkTexture *haze(int w, int h, int mx, int my, double sigma, const float c[3], double edge)
{
	int W = (w + 2 * mx) / 2, H = (h + 2 * my) / 2; guchar *p = g_malloc(W * H * 4), *q = p; g_autofree double *x = g_new(double, W); unsigned seed = 1; double k = 1 / (sigma * M_SQRT2);
	for (int i = 0; i < W; i++) x[i] = (erf((2 * i + 1 - mx) * k) - erf((2 * i + 1 - mx - w) * k)) / 2;
	for (int j = 0; j < H; j++) {
		double y = (erf((2 * j + 1 - my) * k) - erf((2 * j + 1 - my - h) * k)) / 2;
		for (int i = 0; i < W; i++, q += 4) {
			double a = MAX(0, x[i] * y - .006) * 255, u = edge - MIN(2 * i + 1, 2 * (W - i) - 1), v = edge - MIN(2 * j + 1, 2 * (H - j) - 1); if (u > 0 && v > 0) a *= CLAMP((edge - hypot(u, v)) / 2 + .5, 0, 1);
			for (int n = 0; n < 3; n++) { seed = seed * 1664525u + 1013904223u; q[n] = CLAMP(a * c[n] + (seed >> 24) / 256., 0, 255); } q[3] = CLAMP(a + .5, MAX(q[0], MAX(q[1], q[2])), 255);
		}
	}
	g_autoptr(GBytes) b = g_bytes_new_take(p, W * H * 4); return gdk_memory_texture_new(W, H, GDK_MEMORY_R8G8B8A8_PREMULTIPLIED, b, W * 4);
}
enum { NEAR, FAR, UNDER };	/* light on its plate, light on the rack, the shadow under the badge */
static void light(GtkSnapshot *s, struct button *b, int which, const graphene_rect_t *r, double a, double sigma, int mx, int my)
{
	int w = lround(r->size.width), h = lround(r->size.height); if (a < .004) return;
	if (!b->haze[which] || b->hw[which] != w || b->hh[which] != h) { g_clear_object(&b->haze[which]); b->haze[which] = haze(w, h, mx, my, sigma, which == UNDER ? (float[3]){ 0 } : BADGE[b - B].spill, which == NEAR && b - B < RACK ? 5 : 0); b->hw[which] = w; b->hh[which] = h; }
	faded(s, a); put(s, b->haze[which], r->origin.x - mx, r->origin.y - my, w + 2 * mx, h + 2 * my); if (a < 1) gtk_snapshot_pop(s);
}
static GdkTexture *panel(int w, int h, double q)	/* the rack's black plate, for a screen with q points per unit */
{
	static const double C[][4] = { { 0, .204, .2, .22 }, { .08, .094, .094, .11 }, { .5, .035, .035, .043 }, { 1, .067, .067, .078 } };
	int W = round(w * q), H = round(h * q), n; cairo_surface_t *f = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, W, H); cairo_t *c = cairo_create(f); cairo_pattern_t *g = cairo_pattern_create_linear(0, 0, 0, H); double e = 1, r = 5 * q;
	for (int i = 0; i < 4; i++) cairo_pattern_add_color_stop_rgb(g, C[i][0], C[i][1], C[i][2], C[i][3]);
	for (int i = 0; i < 4; i++) cairo_arc(c, i == 1 || i == 2 ? W - e - r : e + r, i > 1 ? H - e - r : e + r, r, (i + 2) * G_PI / 2, (i + 3) * G_PI / 2);
	cairo_close_path(c); cairo_set_source(c, g); cairo_fill_preserve(c); cairo_set_source_rgb(c, .40, .43, .47); cairo_set_line_width(c, 2); cairo_stroke(c); cairo_pattern_destroy(g); cairo_destroy(c); cairo_surface_flush(f);
	n = cairo_image_surface_get_stride(f); g_autoptr(GBytes) b = g_bytes_new(cairo_image_surface_get_data(f), (gsize)n * H); cairo_surface_destroy(f); return gdk_memory_texture_new(W, H, GDK_MEMORY_DEFAULT, b, n);
}
/* start on a whole screen point (the scale is 3.5), otherwise everything is smeared over two; the snapping alone would make some badges a point too low */
static void whole(GtkWidget *wd, GtkSnapshot *s, double x, double y)
{
	GtkNative *nat = gtk_widget_get_native(wd); double q = scale_of(wd), sx, sy; graphene_point_t p;
	if (gtk_widget_compute_point(wd, GTK_WIDGET(nat), &GRAPHENE_POINT_INIT(x, y), &p)) { gtk_native_get_surface_transform(nat, &sx, &sy); sx += p.x; sy += p.y; gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(round(sx * q) / q - sx, round(sy * q) / q - sy)); }
}

/* ---- one badge, its upper left corner at 0, 0 */
static void body(struct button *b, float w, float h, GskRoundedRect *r) { gsk_rounded_rect_init_from_rect(r, &GRAPHENE_RECT_INIT(0, BADGE[b - B].ears * w, w, h - 2 * BADGE[b - B].ears * w), b - B == TRUBASS ? 3 : b - B < RACK ? 9 : 5); }
static void face(struct button *b, GtkSnapshot *s, float w, float h)	/* Super T-Bass and SRS WOW: what their lights show */
{
	float l = b->light;
	if (b - B == TBASS) {
		int n = l; if (n) put(s, b->lit[n - 1], 0, 0, w, h);
		if (l > n) { gtk_snapshot_push_opacity(s, l - n); put(s, b->lit[n], 0, 0, w, h); gtk_snapshot_pop(s); }
		return;
	}
	if (l <= 0) return;
	if (BADGE[b - B].way == STRIP) {	/* its two lamps, then the meter: left above, right below */
		faded(s, l); put(s, b->lit[0], 0, 0, w, h); if (l < 1) gtk_snapshot_pop(s); if (!b->on || !b->lit[1] || !b->lit[2]) return;
		float u = w / gdk_texture_get_width(b->base), x = round(ROWS_X * w / u) * u, y = round(ROWS_Y * w / u) * u, part = round(ROWS_PART * w / u) * u, mw = gdk_texture_get_width(b->lit[1]) * u, mh = gdk_texture_get_height(b->lit[1]) * u; gboolean clip = FALSE;
		for (int c = 0; c < 2; c++) {
			int n = swept(b, lamps(c), 10); clip |= n == 10; if (!n) continue; float end = n == 10 ? x + mw : round((ROWS_FIRST + (n - 1) * ROWS_STEP) * w / u) * u;
			gtk_snapshot_push_clip(s, &GRAPHENE_RECT_INIT(x, c ? part : y, end - x, c ? y + mh - part : part - y)); put(s, b->lit[1], x, y, mw, mh); gtk_snapshot_pop(s);
		}
		if (clip) put(s, b->lit[2], round(CLIP_X * w / u) * u, round(CLIP_Y * w / u) * u, gdk_texture_get_width(b->lit[2]) * u, gdk_texture_get_height(b->lit[2]) * u);
		return;
	}
	if (b->on && l < 1) {	/* the light spreads from the ball to both sides */
		double e = l * l * (3 - 2 * l) * w * .62 + .03 * w, x = BALL * w, soft = .02 * w; GdkRGBA in = { 1, 1, 1, 1 }, out = { 1, 1, 1, 0 };
		gtk_snapshot_push_mask(s, GSK_MASK_MODE_ALPHA); gtk_snapshot_append_linear_gradient(s, &GRAPHENE_RECT_INIT(0, 0, w, h), &GRAPHENE_POINT_INIT(x - e - soft, 0), &GRAPHENE_POINT_INIT(x + e + soft, 0), (GskColorStop[]){ { 0, out }, { 2 * soft / (2 * e + 2 * soft), in }, { 1 - 2 * soft / (2 * e + 2 * soft), in }, { 1, out } }, 4); gtk_snapshot_pop(s);
		put(s, b->lit[0], 0, 0, w, h); gtk_snapshot_pop(s);
	} else { faded(s, l); put(s, b->lit[0], 0, 0, w, h); if (l < 1) gtk_snapshot_pop(s); }
	float u = w / gdk_texture_get_width(b->base); int n = b->on ? swept(b, lround(vu), 14) : 0;
	if (n && b->lit[2]) { float x = round(METER_X * w / u) * u, y = round(METER_Y * w / u) * u, mh = gdk_texture_get_height(b->lit[2]) * u, cut = round((METER_END - n * METER_STEP) * w / u) * u; gtk_snapshot_push_clip(s, &GRAPHENE_RECT_INIT(x, cut, w - x, y + mh - cut)); put(s, b->lit[2], x, y, gdk_texture_get_width(b->lit[2]) * u, mh); gtk_snapshot_pop(s); }
	double t = lamp(&B[TRUBASS]) * l; if (t > 0 && b->lit[1]) { faded(s, t); put(s, b->lit[1], round(SIGN_X * w / u) * u, round(SIGN_Y * w / u) * u, gdk_texture_get_width(b->lit[1]) * u, gdk_texture_get_height(b->lit[1]) * u); if (t < 1) gtk_snapshot_pop(s); }
}
static void draw_badge(struct button *b, GtkSnapshot *s, float w, float h, gboolean exact)
{
	const struct badge *g = &BADGE[b - B]; float l = b->light, in = b->cap ? 0 : b->in, z = 1 - .055 * in, out = CLAMP(1 - in, 0, 1), u = w / gdk_texture_get_width(b->base);
	gtk_snapshot_set_snap(s, in == 0 && exact ? GSK_RECT_SNAP_ROUND : GSK_RECT_SNAP_NONE); GskRoundedRect r; body(b, w, h, &r);
	if (in != 0) { gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(w / 2, h / 2 + 1.5 * in)); gtk_snapshot_scale(s, z, z); gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(-w / 2, -h / 2)); }
	light(s, b, UNDER, &GRAPHENE_RECT_INIT(0, r.bounds.origin.y + 2, w, r.bounds.size.height), .7 * out, 2.5, 7, 7); put(s, b->base, 0, 0, w, h);
	if (g->way == LIFT) {	/* the plate behind the windows: its upper edge throws a shadow into the hole and catches a little light */
		float x = w * PANE_LEFT, wide = w * (PANE_RIGHT - PANE_LEFT), y = w * (g->a + (g->b - g->a) * l);
		if (l >= 1) put(s, b->lit[0], 0, 0, w, h);
		else if (l > 0) {
			gtk_snapshot_push_clip(s, &GRAPHENE_RECT_INIT(x, y, wide, w * g->a - y)); put(s, b->lit[0], 0, 0, w, h); gtk_snapshot_pop(s);
			gtk_snapshot_append_linear_gradient(s, &GRAPHENE_RECT_INIT(x, y - 4, wide, 4), &GRAPHENE_POINT_INIT(0, y), &GRAPHENE_POINT_INIT(0, y - 4), (GskColorStop[]){ { 0, { 0, 0, 0, .7 } }, { 1, { 0, 0, 0, 0 } } }, 2);
			gtk_snapshot_append_color(s, &(GdkRGBA){ .45, .58, 1, .55 }, &GRAPHENE_RECT_INIT(x, y, wide, .8)); put(s, b->rim, 0, 0, w, h);
		}
	}
	if (g->way >= SLIDE) {
		const struct slide *q = &PART[g->way]; gboolean up = g->way == LIFT, bulb = g->way == SWITCH;	/* the lamp is on the badge, XBS's light on the slider */
		float x = w * (q->left + (up ? 0 : q->step * l)), y = w * (q->top + (up ? q->step * (1 - l) : 0)); if (l == b->goal && !b->drag) { x = round(x / u) * u; y = round(y / u) * u; } else gtk_snapshot_set_snap(s, GSK_RECT_SNAP_NONE);
		float kw = gdk_texture_get_width(b->knob) * u, kh = gdk_texture_get_height(b->knob) * u;
		if (g->way == SLIDE && b->glow < 1) put(s, b->knob, x, y, kw, kh);
		if (!up && b->glow > 0) { faded(s, b->glow); if (bulb) put(s, b->lit[0], 0, 0, w, h); else put(s, b->lit[0], x, y, kw, kh); if (b->glow < 1) gtk_snapshot_pop(s); }
		if (g->way != SLIDE) put(s, b->knob, x, y, kw, kh);
	} else if (g->way != FADE) face(b, s, w, h);
	else if (l > 0) { faded(s, l); put(s, b->lit[0], 0, 0, w, h); if (l < 1) gtk_snapshot_pop(s); }
	if (b->knob && g->way == FADE) {
		float k = gdk_texture_get_width(b->knob) * u, e = l * l * (3 - 2 * l), x = w * (KNOB_OFF + (KNOB_ON - KNOB_OFF) * e) - k / 2, y = w * KNOB_DOWN - k / 2;
		put(s, b->knob, round(x / u) * u, round(y / u) * u, k, k);
	}
	if (b->cap && b->in != 0) {	/* one of the lamp buttons goes down in its ring */
		gboolean key = b - B == TRUBASS; float x = w * (key ? KEY_X : CAP[b->cap - 1]), y = w * (key ? KEY_Y : CAP_DOWN), q = w * (key ? KEY_R : CAP_R), k = 1 - (key ? .15 : .09) * b->in; GskRoundedRect c; gsk_rounded_rect_init_from_rect(&c, &GRAPHENE_RECT_INIT(x - q, y - q, 2 * q, 2 * q), q); gtk_snapshot_save(s); gtk_snapshot_set_snap(s, GSK_RECT_SNAP_NONE); gtk_snapshot_push_rounded_clip(s, &c); gtk_snapshot_append_color(s, &(GdkRGBA){ .02, .02, .02, 1 }, &c.bounds);
		gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(x, y)); gtk_snapshot_scale(s, k, k); gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(-x, -y)); put(s, b->base, 0, 0, w, h); face(b, s, w, h); gtk_snapshot_append_color(s, &(GdkRGBA){ 0, 0, 0, (key ? .45 : .28) * CLAMP(b->in, 0, 1) }, &c.bounds); gtk_snapshot_pop(s); gtk_snapshot_restore(s);
	}
	if (b - B == TBASS) {	/* the window: a picture of the graphics chip, or the dark glass */
		float tw = round(WIN_W * w / u), th = round(WIN_H * w / u);
		if (live.on > 0 && live.state > 0) { GdkTexture *n = live_draw(tw, th, G[PRINT]); if (n) { g_clear_object(&picture_now); picture_now = n; } } else g_clear_object(&picture_now);
		put(s, picture_now ? picture_now : G[DARK], round(WIN_X * w / u) * u, round(WIN_Y * w / u) * u, tw * u, th * u);
	}
	if (in > .01) { gtk_snapshot_push_rounded_clip(s, &r); gtk_snapshot_append_color(s, &(GdkRGBA){ 0, 0, 0, .3 * MIN(1, in) }, &r.bounds); gtk_snapshot_pop(s); }
}
static int tall(int i, int b) { return round(b * B[i].ratio) + 2 * PAD; }
static GdkTexture *tinted(GdkTexture *t, const float c[3])	/* a white picture in this colour */
{
	int w = gdk_texture_get_width(t), h = gdk_texture_get_height(t); guchar *p = g_malloc(w * h * 4); g_autoptr(GdkTextureDownloader) d = gdk_texture_downloader_new(t); gdk_texture_downloader_set_format(d, GDK_MEMORY_R8G8B8A8_PREMULTIPLIED); gdk_texture_downloader_download_into(d, p, w * 4);
	for (int i = 0; i < w * h; i++) for (int k = 0; k < 3; k++) p[4 * i + k] = p[4 * i + 3] * c[k] + .5;
	g_autoptr(GBytes) b = g_bytes_new_take(p, w * h * 4); return gdk_memory_texture_new(w, h, GDK_MEMORY_R8G8B8A8_PREMULTIPLIED, b, w * 4);
}
static void plate(struct button *b, GtkSnapshot *s, float w, float h, double q)	/* the rack's black plate with polished nubs and two lamps; the badge's light falls on all of it */
{
	GskRoundedRect k; double a = lamp(b), d; body(b, b->bw, h - 2 * PAD, &k); gsk_rounded_rect_offset(&k, b->bx, b->by);
	if (!b->panel || gdk_texture_get_width(b->panel) != (int)round(w * q) || gdk_texture_get_height(b->panel) != (int)round(h * q)) { g_clear_object(&b->panel); b->panel = panel(w, h, q); }
	put(s, b->panel, 0, 0, w, h); light(s, b, NEAR, &k.bounds, .95 * a, 7, k.bounds.origin.x, k.bounds.origin.y);
	for (int i = 0; i < 4; i++) {
		int r = i & 1; double x = r ? w - 10 : 10, y = i & 2 ? h - 12 : 12; middle(s, NUB, x, y); if (a <= 0 || !G[NUB_LEFT + r]) continue;
		if (!b->gleam[r]) b->gleam[r] = tinted(G[NUB_LEFT + r], BADGE[b - B].spill);
		double e = gdk_texture_get_width(b->gleam[r]) / DOT; faded(s, .85 * a); put(s, b->gleam[r], x - e / 2, y - e / 2, e, e); gtk_snapshot_pop(s);
	}
	for (int i = 0; i < 2; i++) { d = i ? w - 10 : 10; if (a < 1) middle(s, LAMP_OFF, d, h / 2); if (a > 0) { faded(s, a); middle(s, LAMP_ON, d, h / 2); if (a < 1) gtk_snapshot_pop(s); } }
}
static GdkTexture *black(void)	/* a black point as a picture */
{
	static GdkTexture *t; if (!t) { g_autoptr(GBytes) b = g_bytes_new_static("\0\0\0\377", 4); t = gdk_memory_texture_new(1, 1, GDK_MEMORY_R8G8B8A8_PREMULTIPLIED, b, 4); } return t;
}
static void unit(struct button *b, GtkSnapshot *s, double q, gboolean exact)	/* a badge, those of the rack on their plate */
{
	float w = b->bw + 2 * b->bx, bh = exact ? gdk_texture_get_height(b->base) / q : b->bw * b->ratio; if (b - B < RACK) plate(b, s, w, tall(b - B, b->bw), q);
	gtk_snapshot_save(s); gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(b->bx, b->by)); draw_badge(b, s, b->bw, bh, exact); gtk_snapshot_restore(s);
}
static gboolean flat(struct button *b, double q)	/* the whole plate as one picture, kept until something on it moves. Only this gets turned: GTK leaves out parts of turned plates that consist of many */
{
	if (b->flat || !b->base) return FALSE;
	float w = b->bw + 2 * b->bx, h = tall(b - B, b->bw); GtkSnapshot *s = gtk_snapshot_new(); gtk_snapshot_scale(s, q, q); gtk_snapshot_set_snap(s, GSK_RECT_SNAP_ROUND); unit(b, s, q, gdk_texture_get_width(b->base) == (int)round(b->bw * q)); GskRenderNode *n = gtk_snapshot_free_to_node(s); if (!n) return FALSE;
	b->flat = gsk_renderer_render_texture(gtk_native_get_renderer(gtk_widget_get_native(b->w)), n, &GRAPHENE_RECT_INIT(0, 0, round(w * q), round(h * q))); gsk_render_node_unref(n); return TRUE;
}
static void badge_snapshot(GtkWidget *wd, GtkSnapshot *s)
{
	struct button *b = &B[((Badge *)wd)->i]; double q = scale_of(wd), t = 0; gboolean up = FALSE, inrack = b - B < RACK; float w = gtk_widget_get_width(wd), h = gtk_widget_get_height(wd);
	load(round(b->bw * q), !inrack); if (!b->base || !b->lit[0]) return;
	if (inrack && (t = folded(b, &up)) >= .985) return;
	if (t > .002) {	/* it folds away over the edge of the rack */
		flat(b, q); double an = acos(1 - t), hinge = up ? h : 0; gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(w / 2, hinge)); gtk_snapshot_perspective(s, 620); gtk_snapshot_rotate_3d(s, (up ? 1 : -1) * an * 180 / G_PI, graphene_vec3_x_axis()); gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(-w / 2, -hinge));
	} else { whole(wd, s, 0, 0); gtk_snapshot_set_snap(s, GSK_RECT_SNAP_ROUND); }
	if (b->flat) put(s, b->flat, 0, 0, gdk_texture_get_width(b->flat) / q, gdk_texture_get_height(b->flat) / q); else unit(b, s, q, gdk_texture_get_width(b->base) == (int)round(b->bw * q));
	if (t > .002) { gtk_snapshot_push_opacity(s, .72 * t); put(s, black(), -1, -1, w + 2, h + 2); gtk_snapshot_pop(s); }
}
static void badge_class_init(BadgeClass *k) { GTK_WIDGET_CLASS(k)->snapshot = badge_snapshot; gtk_widget_class_set_accessible_role(GTK_WIDGET_CLASS(k), GTK_ACCESSIBLE_ROLE_BUTTON); }
static void badge_init(Badge *b) { }

/* ---- fingers */
static gboolean on_key(struct button *b, double x, double y) { const struct slide *q = &PART[LIFT]; double w = b->bw, u = w / gdk_texture_get_width(b->base), kw = gdk_texture_get_width(b->knob) * u, kh = gdk_texture_get_height(b->knob) * u; return x > q->left * w - 6 && x < q->left * w + kw + 6 && y > q->top * w - 6 && y < (q->top + q->step) * w + kh + 6; }
static gboolean on_slot(struct button *b, double x, double y) { int k = BADGE[b - B].way; return k == LIFT ? on_key(b, x, y) : k >= SLIDE && x > PART[k].slot * b->bw; }
static void down(GtkGestureClick *c, int n, double x, double y, struct button *b)
{
	x -= b->bx; y -= b->by; if (on_slot(b, x, y)) { gtk_gesture_set_state(GTK_GESTURE(c), GTK_EVENT_SEQUENCE_DENIED); return; }
	b->cap = b - B == TRUBASS; if (b - B == TBASS) for (int i = 0; i < 3; i++) if (hypot(x - CAP[i] * b->bw, y - CAP_DOWN * b->bw) < .043 * b->bw || (fabs(x - CAP[i] * b->bw) < .039 * b->bw && y > 0 && y < .155 * b->bw)) b->cap = i + 1;	/* with the words under it */
	b->held = b->sinking = TRUE; start(b);
}
static void up(GtkGestureClick *c, int n, double x, double y, struct button *b) { if (!b->held) return; b->held = FALSE; if (gtk_widget_contains(b->w, x, y)) press(b - B); }
static void lost(GtkGesture *c, GdkEventSequence *q, struct button *b) { b->held = b->sinking = FALSE; }	/* it became scrolling */
/* The slider and the switches: the finger moves them from where they are; they hold on a little at each step. XBS: a tap at a notch goes there, a tap on the slider is off or on. Mega Bass and
 * Super Bass: a tap is the next place. Slider and switch move sideways: a finger that goes up or down there scrolls the rack. The key moves up and down itself, so it takes the finger at once */
static void take(GtkGestureDrag *d, struct button *b) { gtk_gesture_set_state(GTK_GESTURE(d), GTK_EVENT_SEQUENCE_CLAIMED); b->wait = FALSE; b->drag = b->feel = TRUE; b->from = b->raw = b->light; start(b); }
static void drag_begin(GtkGestureDrag *d, double x, double y, struct button *b)
{
	if (!on_slot(b, x - b->bx, y - b->by)) { gtk_gesture_set_state(GTK_GESTURE(d), GTK_EVENT_SEQUENCE_DENIED); return; }
	if (BADGE[b - B].way == LIFT) take(d, b); else b->wait = TRUE;
}
static void drag_update(GtkGestureDrag *d, double dx, double dy, struct button *b)
{
	const struct badge *g = &BADGE[b - B]; static double off; if (b->wait) { if (fabs(dx) > 4 && fabs(dx) > fabs(dy)) { take(d, b); off = copysign(4, dx); } else if (fabs(dy) > 12) b->wait = FALSE; } else if (g->way == LIFT) off = 0; if (!b->drag) return;
	b->raw = CLAMP(b->from + (g->way == LIFT ? -dy : dx - off) / (PART[g->way].finger * b->bw), 0, LAST(g)); b->light = b->raw - .9 * sin(2 * G_PI * b->raw) / (2 * G_PI); step(b); again(b);
}
static void drag_end(GtkGestureDrag *d, double dx, double dy, struct button *b)
{
	double x, y, w = b->bw; gboolean lift = BADGE[b - B].way == LIFT, tap = b->wait || (b->drag && fabs(lift ? dy : dx) < 4 && fabs(lift ? dx : dy) < 8); if (!b->drag && !b->wait) return;
	gtk_gesture_drag_get_start_point(d, &x, &y); x -= b->bx; y -= b->by; gboolean xbs = BADGE[b - B].way == SLIDE; double p = (x / w - SLIDE_RED) / PART[SLIDE].step; b->drag = b->wait = FALSE;
	if (tap) { b->feel = TRUE; if (xbs && y > .19 * w && p > -.6 && p < 2.6) b->goal = CLAMP(lround(p), 0, 2); else { b->goal = b->at; press(b - B); return; } } else b->goal = lround(b->raw);
	if (b->goal == b->at) slide_to(b, b->at);
	start(b);
}
static void drag_lost(GtkGesture *d, GdkEventSequence *q, struct button *b) { b->wait = FALSE; if (b->drag) { b->drag = FALSE; b->goal = lround(b->raw); start(b); } }

/* ---- the toggle: 64 x 32 */
static void toggle_snapshot(GtkWidget *wd, GtkSnapshot *s)
{
	double w = gtk_widget_get_width(wd), h = gtk_widget_get_height(wd), e = T.light * T.light * (3 - 2 * T.light), x = (w - 64) / 2, y = (h - 32) / 2; whole(wd, s, x, y); gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(x, y)); gtk_snapshot_set_snap(s, GSK_RECT_SNAP_ROUND);
	sign(s, TOGGLE_OFF, 0, 0); if (e > 0) { faded(s, e); sign(s, TOGGLE_ON, 0, 0); if (e < 1) gtk_snapshot_pop(s); } if (e > 0 && e < 1) gtk_snapshot_set_snap(s, GSK_RECT_SNAP_NONE); sign(s, KNOB, 1 + 30 * e, 2);
	if (e > 0) { faded(s, e); sign(s, KNOB_LIT, 1 + 30 * e, 2); if (e < 1) gtk_snapshot_pop(s); }	/* the light behind the emerald */
}
static void toggle_class_init(ToggleClass *k) { GTK_WIDGET_CLASS(k)->snapshot = toggle_snapshot; gtk_widget_class_set_accessible_role(GTK_WIDGET_CLASS(k), GTK_ACCESSIBLE_ROLE_SWITCH); }
static void toggle_init(Toggle *t) { }
static void flick(GtkGestureDrag *d, double dx, double dy, gpointer p) { if (hypot(dx, dy) > 60) return; gboolean on = fabs(dx) > 9 ? dx > 0 : !T.on; if (on != T.on) buzz(); state_switch(on); show(); }

/* ---- the rack */
static int bw(int w) { return w >= SIDEWAYS + 2 * EAR ? SIDEWAYS : w >= UPRIGHT + 2 * EAR ? UPRIGHT : MAX(180, w - 2 * EAR); }
static GtkSizeRequestMode rack_mode(GtkWidget *w) { return GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH; }
static void rack_measure(GtkWidget *w, GtkOrientation o, int size, int *min, int *nat, int *mb, int *nb)
{
	if (o == GTK_ORIENTATION_HORIZONTAL) { *min = 220; *nat = UPRIGHT + 2 * EAR; return; }
	int b = bw(size < 0 ? 391 : size), h = 9 + 4 - GAP; for (int i = 0; i < RACK; i++) h += tall(i, b) + GAP;
	*min = *nat = h;
}
static void rack_allocate(GtkWidget *w, int width, int high, int base)
{
	int b = bw(width), y = 9; for (int i = 0; i < RACK; i++) { int h = tall(i, b); B[i].bx = EAR; B[i].by = PAD; B[i].bw = b; gtk_widget_size_allocate(B[i].w, &(GtkAllocation){ (width - b) / 2 - EAR, y, b + 2 * EAR, h }, -1); y += h + GAP; }
}
static void rack_snapshot(GtkWidget *w, GtkSnapshot *s)	/* the light of the chosen plate falls into the rack */
{
	for (int i = 0; i < RACK; i++) { graphene_rect_t r; gboolean up; double a = lamp(&B[i]); if (a <= 0 || !gtk_widget_compute_bounds(B[i].w, w, &r)) continue; light(s, &B[i], FAR, &r, .55 * a * (1 - folded(&B[i], &up)), 20, 52, 52); }
	for (int i = 0; i < RACK; i++) gtk_widget_snapshot_child(w, B[i].w, s);
}
static void drop(GObject *o) { GtkWidget *c; while ((c = gtk_widget_get_first_child(GTK_WIDGET(o)))) gtk_widget_unparent(c); }
static void rack_dispose(GObject *o) { drop(o); G_OBJECT_CLASS(rack_parent_class)->dispose(o); }
static void rack_class_init(RackClass *k) { GtkWidgetClass *w = GTK_WIDGET_CLASS(k); w->get_request_mode = rack_mode; w->measure = rack_measure; w->size_allocate = rack_allocate; w->snapshot = rack_snapshot; G_OBJECT_CLASS(k)->dispose = rack_dispose; }
static void rack_init(Rack *r) { }
static void scrolled(GtkAdjustment *a, gpointer p)	/* plates at the edges fold, all others move along by themselves; the window stops when it is out of sight */
{
	for (int i = 0; i < RACK; i++) gtk_widget_queue_draw(B[i].w);
	gtk_widget_queue_draw(rack); awake();
}

/* ---- the page: upright 411 x 684 */
static struct { gboolean side; double x0, ex, ey, ew, eh, rx, ry, rw, rh; } P;	/* the two openings: enhancers, rack */
static void page_measure(GtkWidget *w, GtkOrientation o, int size, int *min, int *nat, int *mb, int *nb)
{
	int m = 0, n = 0; for (int i = 0; i < 4; i++) gtk_widget_measure((GtkWidget *[]){ tog, B[BBE].w, B[WOW].w, roll }[i], o, -1, &m, &n, NULL, NULL);
	*min = o == GTK_ORIENTATION_HORIZONTAL ? 300 : 320; *nat = o == GTK_ORIENTATION_HORIZONTAL ? 411 : 684;
}
static void page_allocate(GtkWidget *wd, int w, int h, int base)
{
	double hb = round(SMALL * B[BBE].ratio), hw = round(SMALL * B[WOW].ratio); P.side = w > h && w >= 716; for (int i = BBE; i < N; i++) { B[i].bx = B[i].by = 0; B[i].bw = SMALL; }
	if (P.side) {
		P.x0 = 0; P.ex = 8; P.ey = 82; P.ew = SMALL + 14; P.eh = hb + hw + 26; P.rx = P.ex + P.ew + 12; P.rw = w - 10 - P.rx; P.ry = 49; P.rh = h - 10 - P.ry; double y = P.ey + P.eh;
		gtk_widget_size_allocate(tog, &(GtkAllocation){ P.ex + P.ew / 2 - 60, y + (h - y) / 2 - 30, 120, 60 }, -1); gtk_widget_size_allocate(B[BBE].w, &(GtkAllocation){ P.ex + 7, P.ey + 9, SMALL, hb }, -1); gtk_widget_size_allocate(B[WOW].w, &(GtkAllocation){ P.ex + 7, P.ey + 17 + hb, SMALL, hw }, -1);
	} else {
		P.x0 = (w - 411) / 2.; P.ex = P.x0 + 9; P.ey = 90; P.ew = 393; P.eh = 80; P.rx = P.x0 + 10; P.ry = 232; P.rw = 391; P.rh = h - 10 - P.ry;
		gtk_widget_size_allocate(tog, &(GtkAllocation){ floor(P.x0) + 1, 0, 80, 46 }, -1); gtk_widget_size_allocate(B[BBE].w, &(GtkAllocation){ floor(P.x0) + 15, 130 - hb / 2, SMALL, hb }, -1); gtk_widget_size_allocate(B[WOW].w, &(GtkAllocation){ floor(P.x0) + 211, 130 - hw / 2, SMALL, hw }, -1);
	}
	gtk_widget_size_allocate(roll, &(GtkAllocation){ floor(P.rx), P.ry, P.rw, MAX(40, P.rh) }, -1);
}
static void metal_line(GtkSnapshot *s, double x0, double x1, double y, int taper)	/* thinning out to one side (-1 left, 1 right) */
{
	graphene_rect_t r = GRAPHENE_RECT_INIT(x0, y - .7, x1 - x0, 1.43); GdkRGBA in = { 1, 1, 1, 1 }, out = { 1, 1, 1, 0 };
	if (taper) { gtk_snapshot_push_mask(s, GSK_MASK_MODE_ALPHA); gtk_snapshot_append_linear_gradient(s, &r, &GRAPHENE_POINT_INIT(x0, 0), &GRAPHENE_POINT_INIT(x1, 0), (GskColorStop[]){ { 0, taper < 0 ? out : in }, { 1, taper < 0 ? in : out } }, 2); gtk_snapshot_pop(s); }
	gtk_snapshot_append_linear_gradient(s, &r, &GRAPHENE_POINT_INIT(0, y - .7), &GRAPHENE_POINT_INIT(0, y + .73), (GskColorStop[]){ { 0, { .95, .97, 1, 1 } }, { .42, { .62, .66, .71, 1 } }, { .58, { .15, .17, .20, 1 } }, { 1, { .50, .54, .59, 1 } } }, 4); if (taper) gtk_snapshot_pop(s);
}
static void rim(GtkSnapshot *s, double x, double y, double w, double h)	/* a gold rim around an opening */
{
	GskRoundedRect o; GdkRGBA black = { .02, .02, .023, 1 }; gsk_rounded_rect_init_from_rect(&o, &GRAPHENE_RECT_INIT(x, y, w, h), 9); gtk_snapshot_append_outset_shadow(s, &o, &black, 0, 0, 4, 0);	/* what sticks out at the round corners */
	static const float C[6][3] = { { 44, 48, 54 }, { 158, 166, 176 }, { 253, 254, 255 }, { 60, 65, 73 }, { 150, 158, 169 }, { 16, 18, 21 } }; const double q = 2 / DOT;
	for (int k = 0; k < 6; k++) { double e = (6 - k) * q; GskRoundedRect r; GdkRGBA c = { C[k][0] / 255, C[k][1] / 255, C[k][2] / 255, 1 }; float b = q + (k < 5 ? .15 : 0); gsk_rounded_rect_init_from_rect(&r, &GRAPHENE_RECT_INIT(x - e, y - e, w + 2 * e, h + 2 * e), 9 + e); gtk_snapshot_append_border(s, &r, (float[4]){ b, b, b, b }, (GdkRGBA[4]){ c, c, c, c }); }
}
#define GREY(p, v, u) { p, { v / 255., v / 255., u / 255., 1 } }
static void glint(GtkSnapshot *s, int k, double x, double y)	/* a shine that runs over the raised gold */
{
	if (T.glint <= -.1 || T.glint >= 1 || !G[k]) return;
	double X = T.glint * (gtk_widget_get_width(page) + 160) - 80; graphene_rect_t r = GRAPHENE_RECT_INIT(x, y, gdk_texture_get_width(G[k]) / DOT, gdk_texture_get_height(G[k]) / DOT); GdkRGBA no = { 1, 1, 1, 0 };
	gtk_snapshot_push_mask(s, GSK_MASK_MODE_ALPHA); sign(s, k, x, y); gtk_snapshot_pop(s); gtk_snapshot_append_linear_gradient(s, &r, &GRAPHENE_POINT_INIT(X - 38, y), &GRAPHENE_POINT_INIT(X + 38, y + 14), (GskColorStop[]){ { 0, no }, { .5, { 1, 1, 1, .92 } }, { 1, no } }, 3); gtk_snapshot_pop(s);
}
static void signs(GtkSnapshot *s, void (*f)(GtkSnapshot *, int, double, double))
{
	double x = P.x0; if (P.side) { f(s, TITLE, P.ex + P.ew / 2 - 85, 8); f(s, ENHANCERS_SIDE, P.ex + P.ew / 2 - 95, 56); f(s, BASS, P.rx + P.rw / 2 - 165, 6); } else { f(s, TITLE, x + 120.5, 9); f(s, ENHANCERS, x + 59.5, 54); f(s, BASS, x + 40.5, 189); }
}
static void still(GtkSnapshot *s, double w, double h)	/* all that never changes: enamel, lettering, gold, the two openings */
{
	double x = P.x0, e = P.side ? 48 / h : 46 / h; graphene_rect_t r = GRAPHENE_RECT_INIT(0, 0, w, h);
	gtk_snapshot_append_linear_gradient(s, &r, &GRAPHENE_POINT_INIT(0, 0), &GRAPHENE_POINT_INIT(0, h), (GskColorStop[]){ GREY(0, 30, 35), GREY(e / 2, 13, 16), GREY(e, 6, 8), GREY(e + .002, 17, 20), GREY(.27, 7, 9), GREY(.6, 4, 5), GREY(1, 12, 14) }, 7);
	put(s, G[P.side ? GLARE_SIDE : GLARE], 0, 0, w, h);
	if (P.side) { double c = P.rx + P.rw / 2; metal_line(s, 0, P.rx - 7, 48, 1); metal_line(s, P.rx, c - 173, 21, -1); metal_line(s, c + 171, P.rx + P.rw, 21, 1); }
	else { metal_line(s, 0, w, 46, 0); metal_line(s, x + 14, x + 52, 64, -1); metal_line(s, x + 359, x + 397, 64, 1); metal_line(s, 0, w, 183, 0); metal_line(s, x + 8, x + 34, 204, -1); metal_line(s, x + 377, x + 403, 204, 1); }
	signs(s, sign);
	r = GRAPHENE_RECT_INIT(P.ex, P.ey, P.ew, P.eh); gtk_snapshot_append_linear_gradient(s, &r, &GRAPHENE_POINT_INIT(0, P.ey), &GRAPHENE_POINT_INIT(0, P.ey + P.eh), (GskColorStop[]){ GREY(0, 0, 0), GREY(.6, 12, 14), GREY(1, 24, 25) }, 3); rim(s, P.ex, P.ey, P.ew, P.eh);
	r = GRAPHENE_RECT_INIT(P.rx, P.ry, P.rw, P.rh); gtk_snapshot_append_linear_gradient(s, &r, &GRAPHENE_POINT_INIT(0, P.ry), &GRAPHENE_POINT_INIT(0, P.ry + P.rh), (GskColorStop[]){ GREY(0, 0, 0), GREY(.5, 13, 13), GREY(1, 0, 0) }, 3); rim(s, P.rx, P.ry, P.rw, P.rh);
}
static void edges(GtkSnapshot *s, double w, double h)	/* what lies over the plates: shadows at both ends of the rack, and its rim at the corners */
{
	for (int i = 0; i < 2; i++) { double y = i ? P.ry + P.rh - 22 : P.ry; gtk_snapshot_append_linear_gradient(s, &GRAPHENE_RECT_INIT(P.rx, y, P.rw, 22), &GRAPHENE_POINT_INIT(0, i ? y + 22 : y), &GRAPHENE_POINT_INIT(0, i ? y : y + 22), (GskColorStop[]){ { 0, { 0, 0, 0, .84 } }, { 1, { 0, 0, 0, 0 } } }, 2); }
	rim(s, P.rx, P.ry, P.rw, P.rh);
}
static GdkTexture *drawn(void (*f)(GtkSnapshot *, double, double), double q, double x, double y, double w, double h)	/* the chip draws it once, in the screen's own points */
{
	GtkSnapshot *s = gtk_snapshot_new(); gtk_snapshot_scale(s, q, q); gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(-x, -y)); gtk_snapshot_set_snap(s, GSK_RECT_SNAP_ROUND); f(s, gtk_widget_get_width(page), gtk_widget_get_height(page));
	GskRenderNode *n = gtk_snapshot_free_to_node(s); if (!n) return NULL;
	GdkTexture *t = gsk_renderer_render_texture(gtk_native_get_renderer(gtk_widget_get_native(page)), n, &GRAPHENE_RECT_INIT(0, 0, ceil(w * q), ceil(h * q))); gsk_render_node_unref(n); return t;
}
static gboolean later(gpointer p) { gtk_widget_queue_draw(page); return G_SOURCE_REMOVE; }
static void page_snapshot(GtkWidget *wd, GtkSnapshot *s)
{
	static GdkTexture *under, *end[2]; static double kept[3]; double w = gtk_widget_get_width(wd), h = gtk_widget_get_height(wd), q = scale_of(wd), a, y[2] = { P.ry - 4, P.ry + P.rh - 22 }; graphene_rect_t r; GtkWidget *kids[] = { tog, B[BBE].w, B[WOW].w }; static int turn; if (turn++ < 4) g_debug("page at scale %.1f, %.0f x %.0f", q, w, h);
	static gboolean seen; if (!seen) { seen = TRUE; if (q == floor(q)) { g_timeout_add(300, later, NULL); return; } }	/* the very first picture comes before the screen has told its scale; not worth drawing */
	if (kept[0] != w || kept[1] != h || kept[2] != q) { kept[0] = w; kept[1] = h; kept[2] = q; g_clear_object(&under); under = drawn(still, q, 0, 0, w, h); for (int i = 0; i < 2; i++) { g_clear_object(&end[i]); end[i] = drawn(edges, q, P.rx - 4, y[i], P.rw + 8, 26); } g_debug("background drawn"); }
	whole(wd, s, 0, 0); gtk_snapshot_set_snap(s, GSK_RECT_SNAP_ROUND); if (under) put(s, under, 0, 0, gdk_texture_get_width(under) / q, gdk_texture_get_height(under) / q);
	if (plugged >= 0) sign(s, plugged ? PLUGGED : UNPLUGGED, P.side ? P.ex + P.ew / 2 - 60 : P.x0 + 145.5, 29);
	signs(s, glint);
	r = GRAPHENE_RECT_INIT(P.ex, P.ey, P.ew, P.eh); gtk_snapshot_push_clip(s, &r); gboolean lit = FALSE; for (int i = BBE; i < N; i++) if ((a = lamp(&B[i])) > 0 && gtk_widget_compute_bounds(B[i].w, wd, &r)) { lit = TRUE; light(s, &B[i], NEAR, &r, .8 * a, 7, 18, 18); }
	gtk_snapshot_pop(s); if (lit) rim(s, P.ex, P.ey, P.ew, P.eh);
	for (int i = 0; i < 3; i++) gtk_widget_snapshot_child(wd, kids[i], s);
	gtk_snapshot_push_clip(s, &GRAPHENE_RECT_INIT(P.rx, P.ry, P.rw, P.rh)); gtk_widget_snapshot_child(wd, roll, s); gtk_snapshot_pop(s);
	for (int i = 0; i < 2; i++) if (end[i]) put(s, end[i], P.rx - 4, y[i], gdk_texture_get_width(end[i]) / q, gdk_texture_get_height(end[i]) / q);
}
static void page_dispose(GObject *o) { drop(o); G_OBJECT_CLASS(page_parent_class)->dispose(o); }
static void page_class_init(PageClass *k) { GtkWidgetClass *w = GTK_WIDGET_CLASS(k); w->measure = page_measure; w->size_allocate = page_allocate; w->snapshot = page_snapshot; G_OBJECT_CLASS(k)->dispose = page_dispose; }
static void page_init(Page *p) { }

static void output(const char *name) { int n = strstr(name, "Headphones") != NULL; if (n != plugged) { plugged = n; gtk_widget_queue_draw(page); } }
/* All pictures move into the graphics chip while nothing else is to do, one after the other; otherwise that happens when a plate first scrolls into view, and again after some seconds out of sight */
static gboolean stored(GdkTexture **t)
{
	if (!*t || GDK_IS_GL_TEXTURE(*t) || GDK_IS_DMABUF_TEXTURE(*t)) return FALSE;
	GskRenderNode *n = gsk_texture_node_new(*t, &GRAPHENE_RECT_INIT(0, 0, gdk_texture_get_width(*t), gdk_texture_get_height(*t))); GdkTexture *g = gsk_renderer_render_texture(gtk_native_get_renderer(gtk_widget_get_native(page)), n, NULL);
	gsk_render_node_unref(n); if (!g) return FALSE; g_object_unref(*t); *t = g; return TRUE;
}
static gboolean settle(gpointer p)
{
	double q = scale_of(page); for (int k = 0; k < UI; k++) if (k != PRINT && k != GLARE && k != GLARE_SIDE && stored(&G[k])) return G_SOURCE_CONTINUE;
	for (int i = 0; i < N; i++) {
		struct button *b = &B[i]; if (!b->base) continue; float w = b->bw, h = i < RACK ? tall(i, b->bw) - 2 * PAD : gtk_widget_get_height(b->w), W = w + 2 * b->bx, H = h + 2 * b->by; GskRoundedRect r; body(b, w, h, &r);
		if (i < RACK && !b->panel) { b->panel = panel(W, H, q); return G_SOURCE_CONTINUE; }
		if (!b->haze[NEAR] || !b->haze[UNDER] || (i < RACK && !b->haze[FAR])) {	/* the same as when they are drawn */
			g_autoptr(GtkSnapshot) s = gtk_snapshot_new(); light(s, b, UNDER, &GRAPHENE_RECT_INIT(0, 0, w, r.bounds.size.height), 1, 2.5, 7, 7); if (i < RACK) { light(s, b, FAR, &GRAPHENE_RECT_INIT(0, 0, W, H), 1, 20, 52, 52); light(s, b, NEAR, &r.bounds, 1, 7, b->bx, b->by + r.bounds.origin.y); } else light(s, b, NEAR, &GRAPHENE_RECT_INIT(0, 0, w, h), 1, 7, 18, 18);
			return G_SOURCE_CONTINUE;
		}
		GdkTexture **t[] = { &b->base, &b->lit[0], &b->lit[1], &b->lit[2], &b->knob, &b->rim, &b->panel, &b->haze[0], &b->haze[1], &b->haze[2] }; for (int k = 0; k < 10; k++) if (stored(t[k])) return G_SOURCE_CONTINUE;
		if (i < RACK && !b->tick && !((i == TBASS || i == TRUBASS) && beat_tick) && flat(b, q)) return G_SOURCE_CONTINUE;	/* not while it moves: it would never end */
	}
	g_debug("all in the chip"); settling = 0; return G_SOURCE_REMOVE;
}
static gboolean ready(gpointer p)	/* the page is there: show the plate that is on, then prepare the window (the chip's programs take a moment) */
{
	static int turn; if (!turn++) { double y = 9, h = gtk_adjustment_get_page_size(adj); for (int i = 0; i < RACK; i++) { int t = tall(i, B[i].bw); if (B[i].on && y + t > h) gtk_adjustment_set_value(adj, y + t / 2. - h / 2); y += t + GAP; } return G_SOURCE_CONTINUE; }
	g_autofree char *d = g_build_filename(folder(), "..", "melt", NULL); gint64 t = g_get_monotonic_time(); live_open(page, d); g_debug("window ready in %d ms", (int)((g_get_monotonic_time() - t) / 1000)); awake(); if (!settling) settling = g_idle_add_full(G_PRIORITY_LOW, settle, NULL, NULL); return G_SOURCE_REMOVE;
}
/* the screen tells its scale only after the first picture; GTK would keep the badges as they were drawn before */
static void rescaled(GObject *o, GParamSpec *ps, gpointer p) { for (int i = 0; i < N; i++) again(&B[i]); gtk_widget_queue_draw(page); gtk_widget_queue_draw(tog); }
static void realized(GtkWidget *w, gpointer p) { g_signal_connect(gtk_native_get_surface(GTK_NATIVE(w)), "notify::scale", G_CALLBACK(rescaled), NULL); }
static void activate(GtkApplication *app, gpointer p)
{
	g_debug("GTK ready"); if (window) { gtk_window_present(GTK_WINDOW(window)); return; }
	g_object_set(gtk_settings_get_default(), "gtk-application-prefer-dark-theme", TRUE, NULL); GtkCssProvider *css = gtk_css_provider_new();
	gtk_css_provider_load_from_string(css, "window { background: #060608; } scrolledwindow, viewport { background: none; } overshoot, undershoot { background: none; box-shadow: none; }");
	gtk_style_context_add_provider_for_display(gdk_display_get_default(), GTK_STYLE_PROVIDER(css), 900); g_object_unref(css);
	window = gtk_application_window_new(app); gtk_window_set_default_size(GTK_WINDOW(window), 411, 684); gtk_window_set_title(GTK_WINDOW(window), "Headphones"); gtk_window_set_decorated(GTK_WINDOW(window), FALSE); g_signal_connect_after(window, "realize", G_CALLBACK(realized), NULL); g_signal_connect(window, "notify::is-active", G_CALLBACK(active), NULL);
	read_done(); for (int i = 0; i < PRINT; i++) if (!(G[i] = file("ui", UINAME[i]))) g_warning("no picture %s", UINAME[i]);
	load(UPRIGHT * DOT, 0); load(SMALL * DOT, 1); if (!set[0] || !set[1]) g_warning("no pictures"); g_hash_table_remove_all(early);
	GtkWidget *q = g_object_new(page_get_type(), NULL); rack = g_object_new(rack_get_type(), NULL); roll = gtk_scrolled_window_new(); tog = g_object_new(toggle_get_type(), "name", "toggle", NULL);
	for (int i = 0; i < N; i++) {
		struct button *b = &B[i]; b->ratio = b->base ? (double)gdk_texture_get_height(b->base) / gdk_texture_get_width(b->base) : full; b->bw = i < RACK ? UPRIGHT : SMALL; b->w = g_object_new(badge_get_type(), "name", BADGE[i].name, NULL); ((Badge *)b->w)->i = i; gtk_widget_set_parent(b->w, i < RACK ? rack : q);
		GtkGesture *c = gtk_gesture_click_new(); g_signal_connect(c, "pressed", G_CALLBACK(down), b); g_signal_connect(c, "released", G_CALLBACK(up), b); g_signal_connect(c, "cancel", G_CALLBACK(lost), b); gtk_widget_add_controller(b->w, GTK_EVENT_CONTROLLER(c));
		if (BADGE[i].way >= SLIDE) { GtkGesture *d = gtk_gesture_drag_new(); g_signal_connect(d, "drag-begin", G_CALLBACK(drag_begin), b); g_signal_connect(d, "drag-update", G_CALLBACK(drag_update), b); g_signal_connect(d, "drag-end", G_CALLBACK(drag_end), b); g_signal_connect(d, "cancel", G_CALLBACK(drag_lost), b); gtk_widget_add_controller(b->w, GTK_EVENT_CONTROLLER(d)); }
		gtk_accessible_update_property(GTK_ACCESSIBLE(b->w), GTK_ACCESSIBLE_PROPERTY_LABEL, BADGE[i].say, -1);
	}
	gtk_widget_set_parent(tog, q); gtk_accessible_update_property(GTK_ACCESSIBLE(tog), GTK_ACCESSIBLE_PROPERTY_LABEL, "All sound styles", -1); GtkGesture *t = gtk_gesture_drag_new(); g_signal_connect(t, "drag-end", G_CALLBACK(flick), NULL); gtk_widget_add_controller(tog, GTK_EVENT_CONTROLLER(t));
	gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(roll), GTK_POLICY_NEVER, GTK_POLICY_EXTERNAL); gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(roll), rack); gtk_widget_set_parent(roll, q); adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(roll)); g_signal_connect(adj, "value-changed", G_CALLBACK(scrolled), NULL); g_signal_connect(adj, "changed", G_CALLBACK(scrolled), NULL);
	page = q; gtk_window_set_child(GTK_WINDOW(window), page);
	g_autofree char *f = state_file(); g_autoptr(GFile) state = g_file_new_for_path(f); GFileMonitor *m = g_file_monitor_file(state, G_FILE_MONITOR_NONE, NULL, NULL); if (m) g_signal_connect(m, "changed", G_CALLBACK(changed), NULL);
	show(); tap_output = output; tap_start(NULL); poll = g_timeout_add(250, polled, NULL); gtk_window_present(GTK_WINDOW(window)); g_timeout_add(150, ready, NULL);
}
static gboolean ended(gpointer app) { g_application_quit(app); return G_SOURCE_REMOVE; }
int main(int c, char **v)
{
	g_set_prgname(ID); g_set_application_name("Headphones"); read_early(); g_autoptr(GtkApplication) app = gtk_application_new(ID, G_APPLICATION_DEFAULT_FLAGS);
	g_signal_connect(app, "activate", G_CALLBACK(activate), NULL); g_unix_signal_add(SIGTERM, ended, app); return g_application_run(G_APPLICATION(app), c, v);
}
