#!/bin/sh
# Front-end headless (mock raylib) + server vrai: menus, online, 5 rounds.  Linux/WSL.   by Naoufal El Koraychy
cd "$(dirname "$0")/.." || exit 1
T=$(mktemp -d); PORT=${PORT:-17999}
gcc -std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -Itools/mock -o "$T/mock" tools/mock/mock_frontend.c tools/mock/mock_raylib.c \
  src/render.c src/hud.c src/ui.c src/audio.c src/postfx.c src/net.c src/online.c src/util.c src/map.c src/grid.c src/bike.c src/game.c src/bot.c src/skins.c src/profile.c -lm || exit 1
ARENA_PORT=$PORT ARENA_DB="$T/arena.db" python3 -I server/arena_server.py > "$T/srv.log" 2>&1 &
SP=$!; sleep 1
(cd "$T" && ./mock $PORT "$T/srv.log"); R=$?
kill $SP 2>/dev/null; rm -rf "$T"; exit $R
