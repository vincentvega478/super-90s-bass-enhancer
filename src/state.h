/* What the headphones' sound filter should do, for the app and the tile: ~/.config/megabass, 7 characters, read by the filter while it plays:
 * 0 style now ('0' off, '1'..'6', '7' = Mega Bass level 2, '8' Super Bass, '9' TruBass), 1 BBE now ('0'/'1'), 2 and 3 the same as they were before everything was switched off,
 * 4 XBS's slider ('0' = MIN, '1' = MID, '2' = MAX), 5 SRS WOW now ('0'/'1'), 6 the same before switching off.
 * Until 26 December 2026 places 5 and 6 were Super Bass; install-headphones converts such a file. */
#include <fcntl.h>
#include <glib.h>
#include <string.h>
#include <unistd.h>
#define STATE 7
static const char *const SHORT[] G_GNUC_UNUSED = { "", "Mega Bass", "XBS", "S-XBS", "T-Bass 1", "T-Bass 2", "T-Bass 3", "Mega Bass MAX", "Super Bass", "TruBass" };
static char *state_file(void) { return g_build_filename(g_get_user_config_dir(), "megabass", NULL); }
static gboolean state_on(const char s[STATE]) { return s[0] != '0' || s[1] != '0' || s[5] != '0'; }
static void state_load(char s[STATE])
{
	static const char TOP[] = "9191211", ELSE[] = "0000200"; g_autofree char *f = state_file(); int fd = open(f, O_RDONLY | O_CLOEXEC); char b[STATE] = { 0 };
	if (fd >= 0) { if (pread(fd, b, STATE, 0) < 1) b[0] = 0; close(fd); }
	for (int i = 0; i < STATE; i++) s[i] = b[i] >= '0' && b[i] <= TOP[i] ? b[i] : ELSE[i];
	if (s[2] == '0' && s[3] == '0' && s[6] == '0') s[2] = '1';
}
static void state_save(char s[STATE])	/* in place: the filter has the file mapped */
{
	g_autofree char *f = state_file(); int fd = open(f, O_WRONLY | O_CREAT | O_CLOEXEC, 0644);
	if (state_on(s)) { s[2] = s[0]; s[3] = s[1]; s[6] = s[5]; }
	if (fd >= 0) { if (pwrite(fd, s, STATE, 0) != STATE) g_warning("megabass: not saved"); close(fd); }
}
static void state_switch(gboolean on)	/* everything off, or back to what it was */
{
	char s[STATE]; state_load(s); if (on == state_on(s)) return;
	if (on) { s[0] = s[2]; s[1] = s[3]; s[5] = s[6]; } else s[0] = s[1] = s[5] = '0';
	state_save(s);
}
