/* Small tile in Phosh's top menu: switches the headphones' sound styles off and back on and shows which one is chosen. Choosing is done in the
 * Headphones app (app.c). Phosh does not ship the headers of its widgets, so the sizes come from the running program. */
#include <gtk/gtk.h>
#include "phosh-plugin.h"
#include "state.h"
GType phosh_quick_setting_get_type(void); void phosh_quick_setting_set_active(gpointer, gboolean);
GtkWidget *phosh_status_icon_new(void); void phosh_status_icon_set_icon_name(gpointer, const char *); void phosh_status_icon_set_info(gpointer, const char *);
static void show(GObject *self)
{
	char s[STATE]; state_load(s); gboolean on = state_on(s); int n = s[on ? 0 : 2] - '0', b = s[on ? 1 : 3] == '1', w = s[on ? 5 : 6] == '1';
	const char *a[4] = { 0 }; int k = 0; if (n) a[k++] = SHORT[n]; if (b) a[k++] = "BBE"; if (w) a[k++] = "SRS WOW"; g_autofree char *l = g_strjoinv(" + ", (char **)a);
	phosh_status_icon_set_info(g_object_get_data(self, "icon"), l); phosh_quick_setting_set_active(self, on);
}
static void clicked(GObject *self, gpointer data) { char s[STATE]; state_load(s); state_switch(!state_on(s)); show(self); }
static void tile_init(GTypeInstance *inst, gpointer klass)
{
	GObject *self = G_OBJECT(inst); GtkWidget *icon = phosh_status_icon_new(); g_object_set_data(self, "icon", icon);
	g_object_set(icon, "pixel-size", 16, "visible", TRUE, NULL); phosh_status_icon_set_icon_name(icon, "audio-headphones-symbolic");
	g_object_set(self, "status-icon", icon, NULL); show(self);
	g_signal_connect(self, "clicked", G_CALLBACK(clicked), NULL); g_signal_connect(self, "map", G_CALLBACK(show), NULL);
}
void g_io_module_load(GIOModule *module)
{
	GTypeQuery q; GType t = g_type_from_name("HtcMegabassTile"); g_type_module_use(G_TYPE_MODULE(module));
	if (!t) { g_type_query(phosh_quick_setting_get_type(), &q); t = g_type_register_static_simple(q.type, "HtcMegabassTile", q.class_size, NULL, q.instance_size, tile_init, 0); }
	g_io_extension_point_implement(PHOSH_PLUGIN_EXTENSION_POINT_QUICK_SETTING_WIDGET, t, "megabass-quick-setting", 10);
}
void g_io_module_unload(GIOModule *module) { }
char **g_io_phosh_plugin_megabass_quick_setting_query(void) { char *e[] = { PHOSH_PLUGIN_EXTENSION_POINT_QUICK_SETTING_WIDGET, NULL }; return g_strdupv(e); }
