@echo off
rem Create the 7ABA_ARENA folder ready to copy (arena.exe + assets + server.txt)
call build.bat
if not exist arena.exe ( echo ERROR: arena.exe not found & pause & exit /b 1 )
if exist 7ABA_ARENA rmdir /s /q 7ABA_ARENA
mkdir 7ABA_ARENA
copy arena.exe 7ABA_ARENA\ >nul
if exist assets xcopy assets 7ABA_ARENA\assets\ /e /i /q >nul
if exist server.txt (copy server.txt 7ABA_ARENA\ >nul) else (echo 127.0.0.1:7878> 7ABA_ARENA\server.txt)
echo.
echo OK: 7ABA_ARENA folder is ready. Edit server.txt with the server address, then zip the folder.
echo DO NOT copy profile.sav, online.sav, arena.db or config.json.
pause
