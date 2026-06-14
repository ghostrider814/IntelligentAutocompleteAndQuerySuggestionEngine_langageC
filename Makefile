# ══════════════════════════════════════════════════
#   Makefile — Autocomplete Engine
#   Cibles :
#     make        → terminal (main.c)
#     make gui    → fenêtre raylib (main_gui.c)
#     make clean  → nettoyage
# ══════════════════════════════════════════════════

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -Iinclude

# ── Chemin vers raylib (à adapter si besoin) ──
RAYLIB_PATH = C:/raylib/raylib/raylib-6.0_win64_mingw-w64

# ── Sources communes (tout sauf les mains) ──
COMMON_SRC = src/trie.c        \
             src/ranking.c     \
             src/levenshtein.c \
             src/dataset.c     \
             src/benchmark.c

# ══════════════════════════════════════════════════
#   Cible 1 : version terminal
# ══════════════════════════════════════════════════

TERM_SRC    = $(COMMON_SRC) src/main.c
TERM_OBJ    = $(TERM_SRC:.c=.o)
TERM_TARGET = engine.exe

all: $(TERM_TARGET)

$(TERM_TARGET): $(TERM_OBJ)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "OK Terminal -> $(TERM_TARGET)"

# ══════════════════════════════════════════════════
#   Cible 2 : version GUI (raylib)
# ══════════════════════════════════════════════════

GUI_SRC     = $(COMMON_SRC) src/main_gui.c
GUI_OBJ     = $(GUI_SRC:.c=.o)
GUI_TARGET  = engine_gui.exe

GUI_CFLAGS  = $(CFLAGS) -I$(RAYLIB_PATH)/src
GUI_LDFLAGS = -L$(RAYLIB_PATH)/src \
              -lraylib              \
              -lopengl32            \
              -lgdi32               \
              -lwinmm               \
              -mwindows

gui: $(GUI_TARGET)

$(GUI_TARGET): $(GUI_OBJ)
	$(CC) $(GUI_CFLAGS) -o $@ $^ $(GUI_LDFLAGS)
	@echo "OK GUI -> $(GUI_TARGET)"

src/main_gui.o: src/main_gui.c
	$(CC) $(GUI_CFLAGS) -c -o $@ $<

# ══════════════════════════════════════════════════
#   Règle générique + utilitaires
# ══════════════════════════════════════════════════

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

run:     all  ; ./$(TERM_TARGET)
run-gui: gui  ; ./$(GUI_TARGET)

clean:
	rm -f $(TERM_OBJ) $(GUI_OBJ) $(TERM_TARGET) $(GUI_TARGET)
	@echo "OK Nettoyé"

.PHONY: all gui run run-gui clean