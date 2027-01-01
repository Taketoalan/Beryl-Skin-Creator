CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -O2
PREFIX  ?= $(HOME)/.local
APP      = beryl-skin-creator
GTKFLAGS = $(shell pkg-config --cflags gtk+-3.0)
GTKLIBS  = $(shell pkg-config --libs gtk+-3.0)

.PHONY: all run install uninstall clean

all: $(APP)

$(APP): main.c
	$(CC) $(CFLAGS) $(GTKFLAGS) main.c -o $@ $(LDFLAGS) $(GTKLIBS)

run: $(APP)
	./$(APP) Adwaita.sck

install: $(APP)
	install -Dm755 $(APP) $(PREFIX)/bin/$(APP)
	install -Dm644 beryl_icon.png $(PREFIX)/share/$(APP)/beryl_icon.png
	install -Dm644 beryl_icon.png $(PREFIX)/share/icons/hicolor/256x256/apps/$(APP).png
	mkdir -p $(PREFIX)/share/applications
	sed "s|@BIN@|$(PREFIX)/bin/$(APP)|" $(APP).desktop > $(PREFIX)/share/applications/$(APP).desktop

uninstall:
	rm -f $(PREFIX)/bin/$(APP)
	rm -f $(PREFIX)/share/$(APP)/beryl_icon.png
	rm -f $(PREFIX)/share/icons/hicolor/256x256/apps/$(APP).png
	rm -f $(PREFIX)/share/applications/$(APP).desktop

clean:
	rm -f $(APP)
