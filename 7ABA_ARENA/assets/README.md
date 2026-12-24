# Assets

All assets are optional: the game falls back to built-in defaults when a file is missing.

## assets/maps/
Every `.txt` file shows up in **Play → Map**. Format (one character per tile, 90 px):

| Char | Meaning |
|---|---|
| `#` | wall |
| `o` | pillar |
| `+` | boost pad |
| `S` | spawn point (bikes face the center) |
| `.` or space | empty floor |

Outer walls are added automatically. Size: 5–48 rows, 5–64 columns, at least 2 spawns, every spawn and pad reachable, and at least 90% of the floor connected. `custom.txt` (if present) is loaded instead of the menu selection; `--map file.txt` does the same from the command line.

## assets/music/
Drop `.mp3`, `.ogg` or `.wav` files here; they play in random order. **N** skips to the next song.

## assets/sfx/
`crash pad go win lose coin click buy engine boost_loop boost` as `.wav`, `.ogg` or `.mp3`. Missing ones are synthesized. `engine` and `boost_loop` must loop cleanly. See `CREDITS.txt`.

## assets/voice/
`voice_dead` ("YOU ARE DEAD"), `voice_won` ("YOU WON"), and optionally `voice_draw`, `voice_go`, `voice_match_won`, `voice_match_lost`. WAV, 44.1 kHz, mono, 0.8–1.5 s works well.

## assets/models/
`bike.glb` replaces the bike model (auto-scaled to about 2.4 units, facing +X; adjust `BIKE_MODEL_YAW_OFFSET_DEG` in `src/render.c` if needed).
