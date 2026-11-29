# Makefile - build ogg-winmm (winmm.dll) with GCC (MinGW-w64), no Visual
# Studio needed. libogg and libvorbis are compiled from third_party/.
#
# On Windows: w64devkit, x86 edition (https://github.com/skeeto/w64devkit).
# From its shell, in this folder:
#     make
# From Linux, with the i686 MinGW-w64 cross compiler:
#     make CROSS=i686-w64-mingw32-
#
# Output: bin/gcc/winmm.dll and bin/gcc/winmm.ini. 32-bit, for 32-bit games.

CROSS   ?=
CC      := $(CROSS)gcc
WINDRES := $(CROSS)windres

OUT     ?= bin/gcc
OBJ     ?= obj/gcc
CFLAGS  ?= -std=gnu99 -O2 -w
LDFLAGS ?= -s -static -Wl,--gc-sections
INCS     = -Isrc -Ithird_party/ogg/include -Ithird_party/vorbis/include -Ithird_party/vorbis/lib

SRCS = src/ogg-winmm.c src/player.c src/stubs.c \
       third_party/ogg/src/bitwise.c third_party/ogg/src/framing.c \
       $(addprefix third_party/vorbis/lib/, mdct.c smallft.c block.c envelope.c window.c lsp.c \
         lpc.c analysis.c synthesis.c psy.c info.c floor1.c floor0.c res0.c mapping0.c \
         registry.c codebook.c sharedbook.c lookup.c bitrate.c vorbisfile.c)

.PHONY: all clean
all: $(OUT)/winmm.dll $(OUT)/winmm.ini

$(OUT) $(OBJ):
	mkdir -p $@

$(OBJ)/ogg-winmm.res.o: ogg-winmm.rc | $(OBJ)
	$(WINDRES) -O coff -o $@ ogg-winmm.rc

$(OUT)/winmm.dll: $(SRCS) $(wildcard src/*.h) winmm.def $(OBJ)/ogg-winmm.res.o | $(OUT)
	$(CC) $(CFLAGS) $(INCS) -shared -Wl,--enable-stdcall-fixup $(LDFLAGS) -o $@ \
		$(SRCS) winmm.def $(OBJ)/ogg-winmm.res.o -lwinmm

$(OUT)/winmm.ini: resource/winmm.ini | $(OUT)
	cp $< $@

clean:
	rm -rf $(OUT) $(OBJ)
