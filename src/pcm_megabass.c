/* ALSA filter around bass.h, for the headphone output. A small file says what to do: place 0 the style, 1 BBE, 4 XBS's slider ('0' = MIN, '1' = MID), 5 SRS WOW. See state.h.
 * What comes out also goes into the ring of sound.h for the moving pictures of the app. */
#include <alsa/asoundlib.h>
#include <alsa/pcm_external.h>
#include <alsa/pcm_extplug.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "bass.h"
#include "sound.h"
struct mb { snd_pcm_extplug_t ext; struct bass s; const volatile char *sw; struct sound *ring; };
static int style(struct mb *m) { char c = m->sw ? m->sw[0] : '0'; return c == '2' && m->sw[4] == '0' ? 8 : c == '2' && m->sw[4] == '1' ? 7 : c == '7' ? 9 : c == '8' ? 10 : c == '9' ? 11 : c >= '1' && c <= '6' ? c - '0' : 0; }
static int wow(struct mb *m) { return m->sw && m->sw[5] == '1'; }
static int bbe(struct mb *m) { return m->sw && m->sw[1] == '1'; }	/* behind the end of a shorter file the page reads as 0 */
static snd_pcm_sframes_t run(snd_pcm_extplug_t *ext, const snd_pcm_channel_area_t *da, snd_pcm_uframes_t doff,
			     const snd_pcm_channel_area_t *sa, snd_pcm_uframes_t soff, snd_pcm_uframes_t n)
{
	struct mb *m = ext->private_data; int k = style(m), x = bbe(m), h = wow(m);
	const int32_t *s[2]; int32_t *d[2]; unsigned ss[2], ds[2]; struct sound *r = m->ring; uint32_t at = r ? r->count : 0;
	for (int c = 0; c < 2; c++) {
		ss[c] = sa[c].step / 32; ds[c] = da[c].step / 32;
		s[c] = (const int32_t *)((const char *)sa[c].addr + sa[c].first / 8) + soff * ss[c];
		d[c] = (int32_t *)((char *)da[c].addr + da[c].first / 8) + doff * ds[c];
	}
	for (snd_pcm_uframes_t i = 0; i < n; i++) {
		int32_t a[2] = { s[0][i * ss[0]], s[1][i * ss[1]] }, b[2];
		bass_run(&m->s, a, b, k, x, h); d[0][i * ds[0]] = b[0]; d[1][i * ds[1]] = b[1];
		if (r) { int16_t *q = r->s[at++ % SOUND_FRAMES]; q[0] = b[0] >> 16; q[1] = b[1] >> 16; }
	}
	if (r) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); __atomic_store_n(&r->when, t.tv_sec * 1000000LL + t.tv_nsec / 1000, __ATOMIC_RELAXED); __atomic_store_n(&r->count, at, __ATOMIC_RELEASE); }
	return n;
}
static int init(snd_pcm_extplug_t *ext) { struct mb *m = ext->private_data; bass_init(&m->s, ext->rate, style(m), bbe(m), wow(m)); if (m->ring) m->ring->rate = ext->rate; return 0; }
static void leave(struct mb *m) { if (m->sw) munmap((void *)m->sw, 2); if (m->ring) munmap(m->ring, sizeof(*m->ring)); free(m); }
static int done(snd_pcm_extplug_t *ext) { leave(ext->private_data); return 0; }
static struct sound *ring(void)	/* without it everything still plays, only the pictures stand still */
{
	const char *d = getenv("XDG_RUNTIME_DIR"); char p[300]; struct stat st; struct sound *r = NULL; int fd; if (!d || snprintf(p, sizeof(p), "%s/" SOUND_FILE, d) >= (int)sizeof(p)) return NULL;
	if ((fd = open(p, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600)) < 0) return NULL;
	if (!fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_uid == geteuid() && (st.st_size == sizeof(*r) || !ftruncate(fd, sizeof(*r)))) { r = mmap(NULL, sizeof(*r), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0); if (r == MAP_FAILED) r = NULL; else r->magic = SOUND_MAGIC; }
	close(fd); return r;
}
static const snd_pcm_extplug_callback_t cb = { .transfer = run, .init = init, .close = done };
SND_PCM_PLUGIN_DEFINE_FUNC(megabass)
{
	snd_config_iterator_t i, next; snd_config_t *slave = NULL; const char *file = NULL; struct mb *m; int err, fd; struct stat st;
	snd_config_for_each(i, next, conf) {
		snd_config_t *n = snd_config_iterator_entry(i); const char *id;
		if (snd_config_get_id(n, &id) < 0 || !strcmp(id, "comment") || !strcmp(id, "type") || !strcmp(id, "hint")) continue;
		if (!strcmp(id, "slave")) slave = n;
		else if (!strcmp(id, "switch")) snd_config_get_string(n, &file);
		else { SNDERR("megabass: unknown field %s", id); return -EINVAL; }
	}
	if (!slave || stream != SND_PCM_STREAM_PLAYBACK) return -EINVAL;
	if (!(m = calloc(1, sizeof(*m)))) return -ENOMEM;
	if (file && (fd = open(file, O_RDONLY | O_CLOEXEC)) >= 0) { /* no file, or an empty one = off */
		if (!fstat(fd, &st) && st.st_size > 0) { void *p = mmap(NULL, 2, PROT_READ, MAP_SHARED, fd, 0); m->sw = p == MAP_FAILED ? NULL : p; }
		close(fd);
	}
	m->ring = ring();
	m->ext.version = SND_PCM_EXTPLUG_VERSION; m->ext.name = "Mega Bass for headphones"; m->ext.callback = &cb; m->ext.private_data = m;
	if ((err = snd_pcm_extplug_create(&m->ext, name, root, slave, stream, mode)) < 0) { leave(m); return err; }
	snd_pcm_extplug_set_param(&m->ext, SND_PCM_EXTPLUG_HW_CHANNELS, 2); snd_pcm_extplug_set_slave_param(&m->ext, SND_PCM_EXTPLUG_HW_CHANNELS, 2);
	snd_pcm_extplug_set_param(&m->ext, SND_PCM_EXTPLUG_HW_FORMAT, SND_PCM_FORMAT_S32_LE);
	snd_pcm_extplug_set_slave_param(&m->ext, SND_PCM_EXTPLUG_HW_FORMAT, SND_PCM_FORMAT_S32_LE);
	*pcmp = m->ext.pcm; return 0;
}
SND_PCM_PLUGIN_SYMBOL(megabass);
