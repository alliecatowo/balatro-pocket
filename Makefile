GBDK_HOME ?= /opt/gbdk
LCC := $(GBDK_HOME)/bin/lcc
BUILD := build
ROM := $(BUILD)/BalatroPocket.gb
SOURCES := $(wildcard src/*.c)
OBJECTS := $(patsubst src/%.c,$(BUILD)/%.o,$(SOURCES))
HEADERS := $(wildcard src/*.h)

all: $(ROM)

src/font_masks.h: tools/bake_font.py
	python3 tools/bake_font.py

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.c $(HEADERS) | $(BUILD)
	$(LCC) -c -o $@ $<

$(ROM): $(OBJECTS) Makefile
	$(LCC) -Wl-m -Wl-j -Wm-yc -Wm-ynBALATROPOCKET -Wm-yt0x1B -Wm-yo4 -Wm-ya1 -o $@ $(OBJECTS)

.PHONY: all
