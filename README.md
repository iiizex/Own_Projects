# REQUIREMENTS - kolchi li khassek bach t-khddem 7ABA ARENA mn source code

Had l-dossier fih kolchi (ola l-lien dyalo). L-projet kamel: `7ABA_ARENA_SOURCE\`.

## 1. L-lista (checklist)

| # | Chno | 3lach | Fin | Obligatoire ? |
|---|------|-------|-----|---------------|
| 1 | **gcc** (compilateur C, via **w64devkit**) | t-7wwel l code C l `arena.exe` | https://github.com/skeeto/w64devkit/releases (zip `w64devkit-x64-*.zip`) | Ah |
| 2 | **raylib 5.5** (bibliothèque graphique) | ressm, son, clavier | **mjmou3a deja** f `REQUIREMENTS\raylib\` (win64 MinGW) | Ah (deja dkhla) |
| 3 | **Python 3.9+** | kaykhdem l serveur online | https://www.python.org/downloads/ (coucher "Add to PATH") | Ghir ila bghiti serveur |
| 4 | **Gmail + App Password** | l serveur ysift code dyal vérification | https://myaccount.google.com/apppasswords (khassek 2FA mfa3la) | Ghir l online réel |
| 5 | **VPS** (Oracle Always Free wla GCP e2-micro) | serveur dima khddam | chof `VPS_GUIDE.md` | Ghir ila bghiti serveur 24/7 |
| 6 | **Visual Studio Code** (ola Visual Studio b "Open Folder") | tbddel l code | https://code.visualstudio.com/ + extension *C/C++* | Optionnel |
| 7 | **CMake 3.16+** | ila bghiti tkhddem b CMake | https://cmake.org/download/ | Optionnel |

> Python ma kayhtajch **hta package** (pip): serveur kaykhdem b la bibliothèque standard ghir (asyncio, sqlite3, smtplib, hmac...). `requirements.txt` khawi 3la hadchi.

## 2. Installation sur Windows (PC dyal l-madrassa)

**Tari9a sahla (automatique):** dbl-click `REQUIREMENTS\install.bat` (PowerShell: kay-telecharger w64devkit f `REQUIREMENTS\tools\`, w raylib ila nqs). Zid Python + VS Code: `install.bat -All`. Mn b3d `build.bat` kay-lqa gcc wa7do.

**Tari9a manuelle:**

1. Fk **w64devkit** f `D:\w64devkit` (wla ay blasa). Ila mabghitich t3ti PATH l dima, ghir khdem `build.bat` mn terminal fin `gcc` khddam (chof 3).
2. Fk 7ABA_ARENA_SOURCE f ay dossier (mital `D:\7ABA`).
3. Lanci `REQUIREMENTS\check_requirements.bat` (kay-tchecki gcc, raylib, Python).
4. F terminal: `cd D:\7ABA\7ABA_ARENA_SOURCE` puis `build.bat` -> kayssawb `arena.exe`.
5. `arena.exe` (kaykhdem hta bla serveur, mode offline).

Ila gcc ma f PATH w w64devkit f `D:\w64devkit`: `set PATH=D:\w64devkit\bin;%PATH%` 9bel `build.bat`.

## 3. Tests
`build.bat test` : kay-lanci 90 + 67 tests dyal l logique (bla raylib). Tests dyal online: `make online-test` (Linux/macOS/WSL) wla chof `tools\`.

## 4. Visual Studio / VS Code
- **VS Code**: Open Folder -> `7ABA_ARENA_SOURCE`. 3ndna `.vscode\tasks.json` (Ctrl+Shift+B = build) w `launch.json` (F5).
- **Visual Studio 2022**: File > Open > Folder, kay-9ra `CMakeLists.txt`. **Khassek toolchain MinGW** (w64devkit) 7it `libraylib.a` mbniya b gcc, MSVC ma-ykhddmch m3aha.
- Ila bghiti MSVC: khassek ttelecharger raylib version `msvc16` (https://github.com/raysan5/raylib/releases/tag/5.5) w t-bddl l'lib.

## 5. Linux / macOS
`sudo apt install build-essential libraylib-dev pkg-config` (wla compile raylib mn source) puis `make`. Tests: `make test`.

## 6. Versions li t-testaw
raylib 5.5 - gcc 13/14 (MinGW-w64) - Python 3.9 -> 3.12 - CMake 3.28. Les tests (278 checks) mchaw m3a Linux gcc + ASAN/UBSAN; build.bat w `package.bat` ma t-testawch 3la Windows 7a9i9i mn tarafi.

## 7. Ma-t3tich l-nass (secrets)
`server\config.json` (fih l mot de passe Gmail), `server\arena.db`, `profile.sav`, `online.sav`. Hadchi ma-yt-dkhelch f zip.

## 8. License
raylib : zlib/libpng license (`raylib\LICENSE.txt`), 7ora l-redistribution.
