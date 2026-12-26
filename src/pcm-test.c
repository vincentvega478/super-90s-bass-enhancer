/* Sends a quiet tone through the ALSA filter into a file, the way the sound server does (mapped memory, 3 x 1440), and compares every sample with bass.h. */
#include <alsa/asoundlib.h>
#include <stdio.h>
#include "bass.h"
int main(int n, char **v)
{
	const char *raw = v[2]; int k = v[3][0] >= 'a' ? v[3][0] - 'a' + 10 : v[3][0] - '0', x = v[3][1] == '1', h = v[3][1] && v[3][2] == '1', err; unsigned rate = atoi(v[4]); snd_pcm_t *p; snd_pcm_hw_params_t *hw; snd_pcm_uframes_t per = 1440, buf = 4320; enum { T = 1440 * 60 };
	static int32_t in[T][2], got[T][2]; struct bass s; int32_t o[2]; int dir = 0, bad = 0, cnt;
	if ((err = snd_pcm_open(&p, v[1], SND_PCM_STREAM_PLAYBACK, 0)) < 0) { printf("open: %s\n", snd_strerror(err)); return 1; }
	snd_pcm_hw_params_alloca(&hw); snd_pcm_hw_params_any(p, hw); snd_pcm_hw_params_set_rate_resample(p, hw, 0);
	if ((err = snd_pcm_hw_params_set_access(p, hw, SND_PCM_ACCESS_MMAP_INTERLEAVED)) < 0 || (err = snd_pcm_hw_params_set_format(p, hw, SND_PCM_FORMAT_S32_LE)) < 0 || (err = snd_pcm_hw_params_set_channels(p, hw, 2)) < 0 ||
	    (err = snd_pcm_hw_params_set_rate_near(p, hw, &rate, &dir)) < 0 || (err = snd_pcm_hw_params_set_period_size_near(p, hw, &per, &dir)) < 0 || (err = snd_pcm_hw_params_set_buffer_size_near(p, hw, &buf)) < 0 ||
	    (err = snd_pcm_hw_params(p, hw)) < 0) { printf("setup: %s\n", snd_strerror(err)); return 1; }
	printf("type %s, rate %u, period %lu, buffer %lu; 16 bits: %s\n", snd_pcm_type_name(snd_pcm_type(p)), rate, per, buf, snd_pcm_hw_params_test_format(p, hw, SND_PCM_FORMAT_S16_LE) ? "no" : "yes");
	for (int t = 0; t < T; t++) { in[t][0] = 0.1 * sin(2 * M_PI * 60 * t / rate) * FS; in[t][1] = 0.05 * sin(2 * M_PI * 440 * t / rate) * FS; }
	for (int t = 0; t < T;) { snd_pcm_sframes_t w = snd_pcm_mmap_writei(p, in[t], T - t > 700 ? 700 : T - t); if (w < 0) { w = snd_pcm_recover(p, w, 0); if (w < 0) { printf("write: %s\n", snd_strerror(w)); return 1; } bad++; continue; } t += w; }
	snd_pcm_close(p);
	FILE *f = fopen(raw, "rb"); cnt = f ? fread(got, 8, T, f) : 0; if (f) fclose(f);
	bass_init(&s, rate, k, x, h); int diff = 0; double a = 0, b = 0;
	for (int t = 0; t < cnt; t++) { bass_run(&s, in[t], o, k, x, h); diff += abs(o[0] - got[t][0]) > 1 || abs(o[1] - got[t][1]) > 1; if (t > 4000) { a = fmax(a, fabs(got[t][0] / FS)); b = fmax(b, fabs(got[t][1] / FS)); } }
	printf("switch %s: %d of %d frames arrived, %d differ from the calculation, restarts %d; 60 Hz %+.1f dB, 440 Hz %+.1f dB\n", v[3], cnt, T, diff, bad, 20 * log10(a / 0.1), 20 * log10(b / 0.05));
	return diff > 0 || cnt < T - 4320;
}
