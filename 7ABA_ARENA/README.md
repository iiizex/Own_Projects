# 7ABA ARENA

A Tron-style light-bike arena game written in C with [raylib](https://www.raylib.com/). The game logic is 2D (deterministic and unit-tested); rendering is 3D. It has an optional online mode (accounts, friends, parties) backed by a small Python server.

I built it as a school project at SUPTECH.

## Features
- Menu with Play, Shop, Profile and Settings; 17 bike styles, coins, and 5-round matches against 3 bots (3 difficulty levels)
- Chase camera and tilt camera, camera shake, two visual themes (RETRO NEON and PS2)
- 14 maps (pick one in the menu or play random), boost pads, shrinking zone, trails that fade
- Shuffled music playlist, sound effects, engine and boost sounds, voice-over lines
- Profile with name, unique ID, avatar and per-round win stats
- Online mode: Gmail-verified accounts, friend requests by ID, parties of up to 4

## Controls
| Input | Action |
|---|---|
| Mouse | steer (tilt camera: aim at the ground; chase camera: left/right) |
| A / D or ← / → | steer in chase camera |
| Space / click / Shift | boost |
| C | switch camera |
| N | next song |
| Mouse wheel | zoom |
| P / Esc | pause |
| F / F11 | fullscreen |

## Build
Everything needed is listed in [`REQUIREMENTS/README.md`](REQUIREMENTS/README.md). On a fresh Windows PC the commands are in [`REQUIREMENTS/SETUP_NEW_PC.txt`](REQUIREMENTS/SETUP_NEW_PC.txt).

**Windows (CMake + MinGW, also works from VS Code):**
```
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --target arena
.\build\arena.exe
```
**Linux / macOS:** install raylib, then `make`. Run the tests with `make test`.

The game reads `assets/` from the folder next to the executable (the CMake build copies it automatically).

## Project layout
```
src/config.h      all tunable numbers (speed, boost, zone, trail, tile size...)
src/skins.*       bike styles (data table)
src/profile.*     profile, ID, save/load, shop
src/game.*        rounds, matches, coins, kills, zone, pads, events   (no raylib, unit-tested)
src/bot.*         bot AI                                              (no raylib, unit-tested)
src/map.* grid.* bike.* util.*   ASCII maps, collision grid, bike physics, math
src/render.c      3D camera, world, trails, bikes, particles
src/hud.c ui.c    in-match HUD, menus, shop, profile, settings
src/postfx.*      RETRO (bloom) and PS2 (low-res + dithering) themes
src/audio.*       sound effects, music playlist, engine loops, voice-over
src/net.* online.*  TCP client: accounts, friends, party
server/           online server (Python, standard library only)
tests/            logic, meta (skins, profile, match) and online tests
tools/            helpers and a headless UI test driver
```

## Maps
Maps are plain text files in `assets/maps/` (`#` wall, `o` pillar, `+` boost pad, `S` spawn, `.` floor). Every `.txt` file there shows up in the Play menu. A map needs at least 2 spawns, and all spawns and pads must be reachable. Details are in [`assets/README.md`](assets/README.md).

## Audio
- `assets/music/` — any `.mp3 / .ogg / .wav` is added to the shuffled playlist
- `assets/sfx/` — sound effects (see `CREDITS.txt`)
- `assets/voice/` — voice-over lines ("YOU ARE DEAD", "YOU WON")

## Online server
See [`server/README.md`](server/README.md), [`HOSTING_GUIDE.md`](HOSTING_GUIDE.md) and [`VPS_GUIDE.md`](VPS_GUIDE.md).

## Saved files (next to the executable)
`profile.sav` (profile and settings), `online.sav` (online session), `server.txt` (`host:port`), `avatar.png`, `scores.txt` (bot stats).

## Tests
`make test` runs the logic and meta tests; `make online-test` starts the real server and plays through two clients.

## License
Copyright (c) 2026 Naoufal El Koraychy. All rights reserved (see `LICENSE.txt`).
Music by asa4emon (https://www.youtube.com/@asa4emon). Third-party parts (raylib, Kenney sound effects) keep their own licenses: see `THIRD_PARTY_NOTICES.md`.
