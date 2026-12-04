# SYNTAX ODYSSEY: THE FALLEN KNIGHT'S SAGA — build grafis (raylib), build konsol, dan seluruh uji.
#   make            -> game grafis (butuh raylib)
#   make console    -> game konsol (tanpa raylib; perilaku identik dengan V0.0.0.3)
#   make assets     -> regenerasi pixel art (python3 + pillow + numpy)
#   make test       -> SELURUH rangkaian uji (unit, simulasi, paritas, frontend vs stub raylib), tanpa raylib
#   make test-unit  -> hanya uji unit modul hasil integrasi (ASan+UBSan)
# Matikan integrasi untuk membuktikan kode lama utuh:  make CFLAGS_EXTRA="-DNO_V53 -DNO_DUSKIT"
# Variabel: RAYLIB=<folder berisi include/ dan lib/>   (Windows default C:/raylib/raylib)
CC      ?= gcc
SRC     := $(wildcard src/*.c) $(wildcard src/gfx/*.c)
CFLAGS  := -std=gnu99 -O2 -Wall -Wextra -DGFX -Isrc -Isrc/gfx $(CFLAGS_EXTRA)
ifeq ($(OS),Windows_NT)
  RAYLIB ?= C:/raylib/raylib
  EXE    := SyntaxOdyssey.exe
  LIBS   := -lraylib -lopengl32 -lgdi32 -lwinmm -pthread
else
  RAYLIB ?= /usr/local
  EXE    := syntax_odyssey
  LIBS   := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif
CFLAGS  += -I$(RAYLIB)/include
LDFLAGS := -L$(RAYLIB)/lib

all: $(EXE)
$(EXE): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDFLAGS) $(LIBS)

release: $(SRC)   # tanpa jendela konsol (Windows)
	$(CC) $(CFLAGS) -mwindows $(SRC) -o $(EXE) $(LDFLAGS) $(LIBS)

console:
	$(CC) -std=gnu99 -O2 -Wall -Wextra -Isrc -Isrc/gfx $(wildcard src/*.c) -o syntax_odyssey_console

assets:
	python3 tools/gen_assets.py

test:
	sh tests/run_all.sh

test-unit:
	gcc -std=gnu99 -O1 -g -fsanitize=address,undefined -Wall -Wextra -DGFX -Isrc -Isrc/gfx -Itests $(filter-out src/main.c,$(wildcard src/*.c)) tests/stubs_gfx.c tests/test_integrasi.c -o /tmp/so_unit && /tmp/so_unit

clean:
	rm -f $(EXE) syntax_odyssey_console
.PHONY: all release console assets test test-unit clean
