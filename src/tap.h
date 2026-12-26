/* What the phone plays, whatever it comes out of (speaker, headphones, Bluetooth): the app listens to the "monitor" of the sound server's default output. The server also tells which output that is and
 * how loud it is set. Nothing is kept, only the last 0.7 s in memory; the stream runs only while something in the app moves with the music. */
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>
#define TAPPED 32768	/* frames, a power of two */
static struct { pa_context *c; pa_stream *s; char *sink; float (*f)[2]; uint32_t count; double rate, set; gint64 loud; gboolean want; } tap;	/* set: the volume of the output in dB; loud: when there was sound last */
static void (*tap_output)(const char *name);	/* called when the default output changes */
static void tap_open(void);
static void tap_data(pa_stream *s, size_t n, void *p)
{
	const void *d; while (pa_stream_readable_size(s) > 0) {
		if (pa_stream_peek(s, &d, &n) < 0 || !n) return;
		gboolean loud = FALSE; const float *q = d; for (size_t i = 0; i < n / 8; i++) { float *o = tap.f[tap.count++ % TAPPED]; o[0] = q ? q[2 * i] : 0; o[1] = q ? q[2 * i + 1] : 0; loud |= fabsf(o[0]) > 2e-6f || fabsf(o[1]) > 2e-6f; }
		if (loud) tap.loud = g_get_monotonic_time();
		pa_stream_drop(s);
	}
}
static void tap_state(pa_stream *s, void *p) { if (s != tap.s) return; if (pa_stream_get_state(s) == PA_STREAM_READY) { tap.rate = pa_stream_get_sample_spec(s)->rate; g_debug("listening to %s, %.0f per second", pa_stream_get_device_name(s), tap.rate); } else if (pa_stream_get_state(s) == PA_STREAM_FAILED) { tap.s = NULL; pa_stream_unref(s); } }
static void tap_close(void) { pa_stream *s = tap.s; tap.s = NULL; if (s) { pa_stream_disconnect(s); pa_stream_unref(s); } }
static void tap_open(void)
{
	if (tap.s || !tap.want || !tap.sink || !tap.c || pa_context_get_state(tap.c) != PA_CONTEXT_READY) return;
	pa_sample_spec f = { PA_SAMPLE_FLOAT32NE, 44100, 2 }; pa_buffer_attr a = { -1, -1, -1, -1, 441 * 8 }; g_autofree char *m = g_strconcat(tap.sink, ".monitor", NULL); if (!tap.f) tap.f = g_malloc0(TAPPED * sizeof(*tap.f));
	if (!(tap.s = pa_stream_new(tap.c, "Moving pictures", &f, NULL))) return;
	pa_stream_set_read_callback(tap.s, tap_data, NULL); pa_stream_set_state_callback(tap.s, tap_state, NULL);	/* it neither changes the delay of what plays nor keeps the output awake */
	if (pa_stream_connect_record(tap.s, m, &a, PA_STREAM_DONT_MOVE | PA_STREAM_FIX_RATE | PA_STREAM_DONT_INHIBIT_AUTO_SUSPEND | PA_STREAM_INTERPOLATE_TIMING | PA_STREAM_AUTO_TIMING_UPDATE) < 0) tap_close();
}
static void tap_need(gboolean on) { tap.want = on; if (on) tap_open(); else if (tap.s) tap_close(); }
static void tap_volume(pa_context *c, const pa_sink_info *i, int end, void *p)	/* what the server has turned down itself is missing in the monitor too */
{
	if (end || !i || g_strcmp0(i->name, tap.sink)) return;
	double v = pa_sw_volume_to_dB(pa_cvolume_max(&i->volume)); tap.set = (i->flags & PA_SINK_HW_VOLUME_CTRL) ? 0 : CLAMP(v, -80, 0);
}
static void tap_server(pa_context *c, const pa_server_info *i, void *p)
{
	pa_operation *o; if (!i || !i->default_sink_name) return;
	if (g_strcmp0(tap.sink, i->default_sink_name)) { g_free(tap.sink); tap.sink = g_strdup(i->default_sink_name); tap_close(); if (tap_output) tap_output(tap.sink); tap_open(); }
	if ((o = pa_context_get_sink_info_by_name(c, tap.sink, tap_volume, NULL))) pa_operation_unref(o);
}
static void tap_ask(void) { pa_operation *o = pa_context_get_server_info(tap.c, tap_server, NULL); if (o) pa_operation_unref(o); }
static void tap_news(pa_context *c, pa_subscription_event_type_t t, uint32_t i, void *p) { tap_ask(); }
static gboolean tap_start(gpointer p);
static void tap_server_state(pa_context *c, void *p)
{
	pa_context_state_t s = pa_context_get_state(c); pa_operation *o; if (c != tap.c) return;
	if (s == PA_CONTEXT_READY) { pa_context_set_subscribe_callback(c, tap_news, NULL); if ((o = pa_context_subscribe(c, PA_SUBSCRIPTION_MASK_SERVER | PA_SUBSCRIPTION_MASK_SINK, NULL, NULL))) pa_operation_unref(o); tap_ask(); }
	else if (!PA_CONTEXT_IS_GOOD(s)) { tap_close(); tap.c = NULL; g_clear_pointer(&tap.sink, g_free); pa_context_unref(c); g_timeout_add_seconds(3, tap_start, NULL); }	/* the sound server went away */
}
static gboolean tap_start(gpointer p)
{
	static pa_glib_mainloop *l; if (!l) l = pa_glib_mainloop_new(NULL); if (tap.c) return G_SOURCE_REMOVE;
	pa_proplist *q = pa_proplist_new(); pa_proplist_sets(q, PA_PROP_APPLICATION_ID, "org.htc10.Headphones"); pa_proplist_sets(q, PA_PROP_APPLICATION_NAME, "Headphones"); tap.c = pa_context_new_with_proplist(pa_glib_mainloop_get_api(l), NULL, q); pa_proplist_free(q);
	pa_context_set_state_callback(tap.c, tap_server_state, NULL); if (pa_context_connect(tap.c, NULL, PA_CONTEXT_NOAUTOSPAWN, NULL) < 0 && tap.c) {	/* mostly the callback has cleaned up already */ pa_context_unref(tap.c); tap.c = NULL; g_timeout_add_seconds(3, tap_start, NULL); }
	return G_SOURCE_REMOVE;
}
static double tap_heard(void)	/* the frame that is in the ears now; the server works ahead */
{
	pa_usec_t u; int ahead = 0; if (!tap.s || pa_stream_get_latency(tap.s, &u, &ahead) < 0) return tap.count - .06 * tap.rate;
	return tap.count - (ahead ? u * tap.rate / 1e6 : 0);
}
