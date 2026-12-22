#!/bin/sh
# Kay-lanci server/arena_server.py (console mode, db mou2t9a) w kay-khdem test_online. Linux/WSL.   by Naoufal El Koraychy
cd "$(dirname "$0")/.." || exit 1
T=$(mktemp -d); PORT=${PORT:-17878}
ARENA_PORT=$PORT ARENA_DB="$T/arena.db" python3 -I server/arena_server.py > "$T/srv.log" 2>&1 &
SP=$!; sleep 1
(cd "$T" && "$OLDPWD/online_test" $PORT "$T/srv.log"); R=$?
kill $SP 2>/dev/null; rm -rf "$T"; exit $R
