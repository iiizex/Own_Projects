# Requirements

Everything needed to build and run 7ABA ARENA from source. raylib is already bundled in `REQUIREMENTS/raylib/` (Windows 64-bit, MinGW build).

| # | What | Why | Where | Required |
|---|------|-----|-------|----------|
| 1 | **gcc** (w64devkit) | compile the C code | https://github.com/skeeto/w64devkit/releases | yes |
| 2 | **raylib 5.5** | graphics, audio, input | bundled in `REQUIREMENTS/raylib/` | yes |
| 3 | **CMake 3.16+** | project build | https://cmake.org/download/ | for the CMake build |
| 4 | **Python 3.9+** | online server | https://www.python.org/downloads/ (tick "Add to PATH") | server only |
| 5 | **Gmail + App Password** | the server emails verification codes | https://myaccount.google.com/apppasswords (needs 2-step verification) | real online use |
| 6 | **VPS** (Oracle Always Free / GCP e2-micro) | keep the server online 24/7 | see `VPS_GUIDE.md` | optional |
| 7 | **VS Code** + C/C++ extension | editing and debugging | https://code.visualstudio.com/ | optional |

## Quick install (Windows)
Double-click `REQUIREMENTS\install.bat`. It downloads w64devkit into `REQUIREMENTS\tools\` (and raylib if it is missing). Use `install.bat -All` to also install Python and VS Code through winget. The full list of commands for a new PC is in `SETUP_NEW_PC.txt`.

## Build
```
set PATH=%CD%\REQUIREMENTS\tools\w64devkit\bin;%PATH%
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --target arena
build\arena.exe
```
`REQUIREMENTS\check_requirements.bat` checks that gcc, raylib and Python are available.

## Notes
- The bundled `libraylib.a` is built with GCC/MinGW, so MSVC will not link it. To use MSVC, download the `msvc16` raylib release.
- Linux: `sudo apt install build-essential libraylib-dev pkg-config`, then `make`. Tests: `make test`.
- Visual Studio: File → Open → Folder reads `CMakeLists.txt`; select a MinGW toolchain.

Tested with raylib 5.5, w64devkit 2.x, CMake 3.28, Python 3.12.
