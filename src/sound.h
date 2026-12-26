/* What the headphones just played, for the pictures in the app: a ring in $XDG_RUNTIME_DIR (memory only, readable by the user alone), written by the sound filter. */
#include <stdint.h>
#define SOUND_FILE "htc10-headphones-sound"
#define SOUND_MAGIC 0x736e6431
#define SOUND_FRAMES 16384	/* a power of two */
#define SOUND_AHEAD 4320	/* frames the sound server writes before they are heard (3 x 1440) */
struct sound { uint32_t magic, rate, count, spare; int64_t when; int16_t s[SOUND_FRAMES][2]; };	/* count: frames written so far; when: monotonic time of the last ones in us */
