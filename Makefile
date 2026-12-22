# Linux / macOS:  make        -> ./arena      make test -> logic tests (bla raylib)
CC ?= gcc
CFLAGS ?= -std=gnu11 -O2 -Wall -Wextra
LOGIC := src/util.c src/map.c src/grid.c src/bike.c src/game.c src/bot.c src/skins.c src/profile.c
NETSRC := src/net.c src/online.c
RL_CFLAGS := $(shell pkg-config --cflags raylib 2>/dev/null)
RL_LIBS := $(shell pkg-config --libs raylib 2>/dev/null)
ifeq ($(RL_LIBS),)
  RL_LIBS := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif
FRONT := src/main.c src/render.c src/hud.c src/ui.c src/audio.c src/postfx.c $(NETSRC)
arena: $(FRONT) $(LOGIC)
	$(CC) $(CFLAGS) $(RL_CFLAGS) -o $@ $(FRONT) $(LOGIC) $(RL_LIBS) -lm
test: tests/test_logic.c tests/test_meta.c $(LOGIC)
	$(CC) $(CFLAGS) -o meta_test tests/test_meta.c $(LOGIC) -lm && ./meta_test
	$(CC) $(CFLAGS) -o arena_test tests/test_logic.c $(LOGIC) -lm && ./arena_test
online-test: tests/test_online.c $(NETSRC) src/profile.c src/skins.c src/util.c
	$(CC) $(CFLAGS) -o online_test tests/test_online.c $(NETSRC) src/profile.c src/skins.c src/util.c -lm
	tools/run_online_test.sh
clean:
	rm -f arena arena_test meta_test online_test
.PHONY: test online-test clean
