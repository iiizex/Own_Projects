@echo off
rem ----------------------------------------------------------------------
rem  7ABA ARENA - build (bla make).
rem     build.bat          -> kaybni arena.exe  (l-l3ba)
rem     build.bat test     -> kaybni w kay-lanci l-tests dyal l-logic (bla raylib)
rem  raylib: kayakhod l-version li f REQUIREMENTS\raylib (mjmou3a m3a l-projet).
rem  Ila bghiti raylib akhra:   set RAYLIB_DIR=...include   set RAYLIB_LIB=...lib
rem  Compiler: khass gcc (w64devkit) - chof REQUIREMENTS\README.md
rem ----------------------------------------------------------------------
setlocal
if exist "%~dp0REQUIREMENTS\tools\w64devkit\bin\gcc.exe" set PATH=%~dp0REQUIREMENTS\tools\w64devkit\bin;%PATH%
if "%RAYLIB_DIR%"=="" set RAYLIB_DIR=%~dp0REQUIREMENTS\raylib\include
if "%RAYLIB_LIB%"=="" set RAYLIB_LIB=%~dp0REQUIREMENTS\raylib\lib
if exist "D:\raylib\w64devkit\bin\gcc.exe" set PATH=D:\raylib\w64devkit\bin;%PATH%

where gcc >nul 2>nul
if errorlevel 1 (
  echo [!] gcc not found. Open the folder in a terminal where gcc works ^(see README^).
  exit /b 1
)

set LOGIC=src\util.c src\map.c src\grid.c src\bike.c src\game.c src\bot.c src\skins.c src\profile.c

if /I "%1"=="test" goto test

echo Building arena.exe ...
gcc -std=gnu11 -O2 -Wall -Wextra -I"%RAYLIB_DIR%" -o arena.exe src\main.c src\render.c src\hud.c src\ui.c src\audio.c src\postfx.c src\net.c src\online.c %LOGIC% -L"%RAYLIB_LIB%" -l:libraylib.a -lopengl32 -lgdi32 -lwinmm -lshell32 -lws2_32 -lm
if errorlevel 1 (
  echo [!] build failed - copy ALL the errors above and send them
  exit /b 1
)
echo Done.  Run:  .\arena.exe
exit /b 0

:test
echo Building + running the tests ...
gcc -std=gnu11 -O2 -Wall -Wextra -o meta_test.exe tests\test_meta.c %LOGIC% -lm
if errorlevel 1 exit /b 1
meta_test.exe
if errorlevel 1 exit /b 1
echo.
echo Now the bots / engine tests ^(takes ~2 minutes^) ...
gcc -std=gnu11 -O2 -Wall -Wextra -o arena_test.exe tests\test_logic.c %LOGIC% -lm
if errorlevel 1 exit /b 1
arena_test.exe
exit /b %errorlevel%
