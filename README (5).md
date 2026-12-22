# 7ABA ARENA  (3D)

Tron-style light-bike arena. Pure C + raylib. Logic 2D (mtteste), rendu 3D.
Menu (Play / Shop / Profile / Settings), 17 styles (Christmas, Halloween, premium...), coins, matches de 5 rounds,
profile (smiya + ID + tswira), 2 themes graphiques (RETRO NEON / PS2), cam shake, bots dkiyin (3 mostawayat).

## Requirements
Chof `REQUIREMENTS\README.md` (gcc/w64devkit, raylib mjmou3a, Python, Visual Studio / VS Code, CMake).

## Run (Windows)
```
.\build.bat          # kaybni arena.exe  (gcc + raylib mn REQUIREMENTS\raylib)
.\arena.exe
.\build.bat test     # tests dyal l-logic (bla raylib)
```
`set RAYLIB_DIR=...` / `set RAYLIB_LIB=...` 9bel build.bat ila raylib f blasa okhra.  Linux/mac: `make`.  Windows: `build.bat` daba kay-zid `-lws2_32` (network).

## Gameplay
* **Match = 5 rounds** vs 3 bots. Ma-t9drch tkhrj 7ta ykml (ESC/P = pause ghir; sed l-window = kat-dii3 l-coins dyal had l-match).
* **Coins**: 10 mfrqin f l-map kol round, **max 30 l-match**. Kat-dkhl l-wallet mni ykml l-match.
* Boost (energy), pads, trails kat-fni, zone kat-dyeq, kills.
* Controls: **mouse** = steer (tilt cam: fin kat-chir f l-ard | chase cam: ymin/ysar) · **SPACE / click / SHIFT** = boost ·
  **A / D** (wla ← →) = steer f chase cam · **C** = bddl camera · **N** = ghnya jaya (music) · **wheel** = zoom · **P / ESC** = pause · **F** = fullscreen.

## Files li kat-t-sjjl (nafs dossier d l-exe)
`profile.sav` (smiya, ID, coins, styles, settings) · `online.sav` (session online) · `server.txt` (ay: `host:port`) · `avatar.png` (tswira dyalk) · `scores.txt` (stats d l-bots).

## L-structure
```
src/config.h   kol l-arqam (sor3a, boost, zone, trail, TILE...)
src/skins.*    l-styles dyal l-motos (shop) - data table                    <- zid style = zid satr
src/profile.*  profile, ID, save/load, buy/equip                            (bla raylib, mtteste)
src/game.*     round, match (5 rounds), coins, kills, zone, pads, events    (bla raylib, mtteste)
src/bot.*      l-AI dyal l-bots (CFG[3])                                    (bla raylib, mtteste)
src/map.* grid.* bike.* util.*      map ASCII, collision grid, fizya d l-moto, math
src/render.c   3D: camera + shake, 3alam, trails, l-moto (animation), particles, showroom
src/hud.c      HUD dyal l-match            src/ui.c  l-menus + shop + profile + settings
src/postfx.*   themes: RETRO (bloom) / PS2 (low-res + dithering)            src/audio.*  sons (kollhom synthetisés)
src/net.* online.*  client TCP + compte/friends/party (bla raylib)  <- kay-hder m3a server/arena_server.py
server/        server online (Python, bla packages)
src/main.c     l-boucle: MENU <-> MATCH
tests/         test_logic (engine + bots) · test_meta (skins, profile, match, coins)
tests/test_online.c  2 clients vs server l-7a9i9i (`make online-test`) · tools/run_mock_test.sh  UI + online + 5 rounds
tools/mock/    mock dyal raylib + driver: kay-lanci l-menu/shop/profile/settings/5 rounds bla GPU (ASAN) - Linux/WSL
```
## Kifach t-zid
* **Style jdid**: satr f `SKINS[]` (`src/skins.c`): smiya, group, taman, alwan, nw3 d-trail, accessory (hat, pumpkin, crown, horns, wings, halo, antlers), fx (snow/embers/stars).
* **Map jdida**: `assets/maps/custom.txt` (ASCII: `#` 7ayt `o` pillar `+` pad `S` spawn). `--map path.txt` bhal b3d.
* **Model dyalk**: `assets/models/bike.glb` (kay-t-scala l-~2.4 units; ila tqlb ghalat bddl `BIKE_MODEL_YAW_OFFSET_DEG` f render.c).
* **Sons dyalk**: `assets/sounds/<crash|boost|pad|go|win|lose|coin|click|buy>.wav` + `music.ogg` (kat-ghlb 3la l-synth).
* **Bots**: `src/bot.c` -> `CFG[]`.  **Prix / coins**: `skins.c` / `MATCH_COIN_CAP` f `game.h`.

## Status
* Tested headless (ASAN/UBSAN clean): logic kamla + front-end flow (mock raylib: 40 checks, zero NaN).
* **Ma-tchaf-ch 3la GPU** (raylib 6.x): l-aspect 3D, shaders (bloom/PS2) w l-camera imken y7tajo tweaks. Ila shader ma-ytcompilach l-game kay-khdem bla effet.
* **Online (jdid)**: compte b Gmail (code verification), smiya, ID, friends (request/accept), **party max 4** b invitations. Server: `server/` (Python) - chouf `server/README.md` w **`HOSTING_GUIDE.md`** (kifach t-sawb l-server w s7abek ydkhlo).
  Menu **ONLINE**. Match online (la3ibin f nafs l-arena) = l-marhala jaya; daba l-party kat-jm3 s7abek (lobby).
* **Credits**: menu CREDITS - l3ba mn sn3 **NAOUFAL EL KORAYCHY**.

## License
Copyright (c) 2026 Naoufal El Koraychy - **All rights reserved** (see `LICENSE.txt`). Music: asa4emon (https://www.youtube.com/@asa4emon). Third-party parts (raylib, Kenney sfx) keep their own licenses: `THIRD_PARTY_NOTICES.md`.
