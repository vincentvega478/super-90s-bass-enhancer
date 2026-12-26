# make            the app and the sound filter
# make tile       the on/off tile for Phosh's top menu (needs phosh-dev and GTK 3)
# make check      measures the filter without any sound
# make pictures   draws the pictures again (needs python3 with Pillow and cairo, a C compiler and the URW fonts)
# sudo make install
CFLAGS ?= -O2 -Wall
PKG ?= pkg-config
PLUGINS = /usr/local/lib/htc10
SHARE = /usr/local/share/htc10

all: htc10-headphones libasound_module_pcm_megabass.so

htc10-headphones: $(addprefix src/,app.c live.h tap.h state.h sound.h melt/sim.h melt/draw.h)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ src/app.c $$($(PKG) --cflags --libs gtk4 glesv2 libpulse-mainloop-glib) $(LDFLAGS) -lm

libasound_module_pcm_megabass.so: $(addprefix src/,pcm_megabass.c bass.h sound.h)
	$(CC) $(CPPFLAGS) $(CFLAGS) -shared -fPIC -DPIC -o $@ src/pcm_megabass.c $$($(PKG) --cflags --libs alsa) $(LDFLAGS) -lm

tile: libphosh-plugin-megabass-quick-setting.so
libphosh-plugin-megabass-quick-setting.so: src/tile.c src/state.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -shared -fPIC -o $@ src/tile.c $$($(PKG) --cflags --libs phosh-plugins gtk+-3.0) $(LDFLAGS)

bass-test: src/bass-test.c src/bass.h
	$(CC) $(CFLAGS) -o $@ src/bass-test.c -lm
check: bass-test
	./bass-test

pictures:
	python3 src/badges.py

install: all
	install -Dm755 htc10-headphones $(DESTDIR)/usr/local/bin/htc10-headphones
	install -Dm755 libasound_module_pcm_megabass.so $(DESTDIR)$(PLUGINS)/libasound_module_pcm_megabass.so
	install -Dm644 src/org.htc10.Headphones.desktop $(DESTDIR)/usr/local/share/applications/org.htc10.Headphones.desktop
	install -Dm644 src/badges/headphones.png $(DESTDIR)$(SHARE)/headphones.png
	install -d $(DESTDIR)$(SHARE)/badges $(DESTDIR)$(SHARE)/melt
	cp -r src/badges/. $(DESTDIR)$(SHARE)/badges/
	install -m644 src/melt/*.vert src/melt/*.frag $(DESTDIR)$(SHARE)/melt/

.PHONY: all tile check pictures install
