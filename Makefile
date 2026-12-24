# Grainfall. PS5 build scripts: ps5-native-app-boilerplate, Copyright (C) 2026 BlackBearReloaded.
# SPDX-License-Identifier: GPL-3.0-or-later
#   make         the PS5 app, in dist/PPSA84157
#   make pc      the same game in a window: build/pc/grainfall [SAVE_FOLDER]
#   make test    every check, with sanitizers, in parallel (JOBS=8)
#   make art     draws the home-screen art again (needs ImageMagick)
SHELL := /bin/bash
export PS5_CLANG ?= /usr/bin/clang
FONT ?= /usr/share/fonts/TTF/OpenSans-ExtraBold.ttf
CORE := $(wildcard src/*.cpp)
.PHONY: app pc test art
app: runtime/libc.prx
	bash tools/build.sh Folder
	python3 tools/check-segments.py build/eboot.elf
runtime/libc.prx:
	bash tools/rebuild-libc.sh
pc:
	mkdir -p build/pc
	clang++ -std=c++20 -O2 -Wall -Wextra $(CORE) host/pc.cpp -pthread $$(pkg-config --cflags --libs sdl2) -o build/pc/grainfall
test:
	host/test.sh build/test
art:
	mkdir -p build/art
	clang++ -std=c++20 -O2 $(CORE) host/make_art.cpp -pthread -o build/art/make_art
	build/art/make_art sce_sys build/art
	magick build/art/icon.ppm -filter point -resize 512x512 \( -size 512x130 xc:none -font $(FONT) -pointsize 88 -gravity center -fill '#000000c0' -annotate +4+5 Grainfall -fill '#ffc45c' -annotate +0+0 Grainfall \) -gravity north -geometry +0+18 -composite -depth 8 PNG24:sce_sys/icon0.png
	bash tools/validate-assets.sh sce_sys
