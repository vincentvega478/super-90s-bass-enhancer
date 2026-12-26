# Super 90s BASS Enhancer

The bass buttons of the Walkman and boombox years, back as an app for Linux phones. Real sound filters behind a rack of badges you can press, slide and flip.

<p align="center"><img src="pictures/upright.jpg" width="420" alt="The app upright: the sound enhancers BBE and SRS WOW on top, the bass control rack below"></p>

It was made for an HTC 10 running Phosh on Linux 6.19, where it draws 60 pictures a second. The effects are meant for **headphones only**.

## What is in it

**Bass control**: a scrolling rack, one style at a time.

| Style | What it does | Where that comes from |
|---|---|---|
| Mega Bass, MID | Round lift at 50 Hz, about +13 dB when the music is quiet and less when it is loud | Collectors' measurements and descriptions |
| Mega Bass, MAX | The same, plus a little treble, a slightly lower middle and harder hits | Own idea |
| XBS | Wide, warm lift in three steps that does not follow the volume | Only the general idea is documented; the curve is a guess |
| S-XBS | XBS with a heavy peak at 55 Hz on top | Guess |
| Super T-Bass | Narrow and very deep, around 45 Hz, three steps | The three steps are documented, the shape is a guess |
| Super Bass | Leaves held notes alone and lifts only the start of each bass hit | Own idea |
| TruBass | Adds harmonics of the deepest notes, so small headphones seem to play them | Patent US6285767 |

**Sound enhancers**: both can be added to any bass style.

| Enhancer | What it does | Where that comes from |
|---|---|---|
| BBE | Delays bass and middle by a few milliseconds and lifts the treble more when the music is dull | Published descriptions, patent US4638258 |
| SRS WOW | Makes the sound wider and brings voices forward | Patents US5661808 and US7907736; the voice part is a guess |

A limiter looks 5 ms ahead and takes back only what was added, never the music itself. With everything off, the samples pass through unchanged.

**The window in Super T-Bass** shows the music in ten metal bars. Every 45 seconds a laser cuts them, they melt, and new bars rise out of the liquid. It follows whatever is playing, on any output.

**The main switch** is lined with baguette emeralds. To draw them, `src/emerald.c` follows the light through the cut stones.

<p align="center"><img src="pictures/switch.jpg" width="640" alt="The emerald switch, off and on"></p>
<p align="center"><img src="pictures/sideways.jpg" width="820" alt="The app sideways"></p>

## Try it

You need **GTK 4.24 or newer**, OpenGL ES 3, PulseAudio and ALSA. GTK 4.24 is very new, so many systems do not have it yet. The filter alone needs only ALSA.

On Alpine or postmarketOS:

```sh
sudo apk add build-base pkgconf gtk4.0-dev mesa-dev pulseaudio-dev alsa-lib-dev
make
make check          # measures the filter, plays nothing
sudo make install
```

The app alone changes no sound. It only writes your choice into `~/.config/megabass`, and the ALSA filter reads that file while music plays. So the filter has to sit in front of your headphone output:

```
# ~/.asoundrc
pcm_type.megabass.lib "/usr/local/lib/htc10/libasound_module_pcm_megabass.so"

pcm.bass {
	type plug
	slave.pcm {
		type megabass
		switch "/home/YOU/.config/megabass"
		slave.pcm "hw:0,0"        # your headphone output, stereo with 32 bit samples
	}
}
```

Start the app once and choose something first: the filter only follows a file that already exists when playback starts. Then:

```sh
aplay -D bass song.wav
```

On the HTC 10 the filter sits in the sound card's ALSA UCM profile instead, so every program goes through it.

**Turn the volume down before the first try.** Some styles add more than 13 dB in the deep bass.

## Good to know

- It has only ever run on one phone, an HTC 10 with a 1440 x 2560 screen at scale 3.5. The pictures are made for exactly that size; elsewhere they are scaled and look softer.
- `make tile` builds an on/off tile for Phosh's top menu.
- `make pictures` draws the pictures again (all but the still one of the Super T-Bass window). `METAL=gold` in front of it gives gold instead of chrome, and `KNOB=stone` puts a large emerald into the switch's knob.
- The code was written with [Claude Code](https://claude.com/claude-code).

## Not the real thing

This is a fan project. It is not made, licensed or approved by Sony, Panasonic, Aiwa, SRS Labs, BBE Sound or whoever owns those names today. The names and logos belong to their owners and are here only to remember the originals. None of the filters is a maker's own circuit or code; the tables above say what each one is based on.

## Licence

The code is free software: you may use, change and share it under the GNU General Public License, version 3 or (at your option) any later version. If you share a changed version, its source has to stay open too. It comes without any warranty. The full text is in [LICENSE](LICENSE).

Copyright (C) 2026 vincentvega478

The licence does **not** cover the badge pictures with their brand names and logos: `src/*.webp`, the pictures made from them in `src/badges/651`, `src/badges/1211` and `src/badges/1610`, and the screenshots in `pictures/`.
