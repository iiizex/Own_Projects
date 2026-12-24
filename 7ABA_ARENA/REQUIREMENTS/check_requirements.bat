@echo off
setlocal
echo === 7ABA ARENA: checking requirements ===
set OK=1
where gcc >nul 2>nul && (echo [OK] gcc found) || (echo [!!] gcc NOT FOUND - install w64devkit and add its bin folder to PATH & set OK=0)
if exist "%~dp0raylib\lib\libraylib.a" (echo [OK] raylib library bundled) else (echo [!!] raylib\lib\libraylib.a missing & set OK=0)
if exist "%~dp0raylib\include\raylib.h" (echo [OK] raylib.h present) else (echo [!!] raylib.h missing & set OK=0)
where python >nul 2>nul && (echo [OK] python found ^(server^)) || (echo [..] python not found - only needed for the server)
if "%OK%"=="1" (echo. & echo All good: build with CMake from the project folder.) else (echo. & echo Fix the [!!] items and run again.)
endlocal
