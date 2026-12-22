@echo off
rem Cree le dossier 7ABA_ARENA pret a copier (arena.exe + assets + server.txt)
call build.bat
if not exist arena.exe ( echo ERREUR: arena.exe introuvable & pause & exit /b 1 )
if exist 7ABA_ARENA rmdir /s /q 7ABA_ARENA
mkdir 7ABA_ARENA
copy arena.exe 7ABA_ARENA\ >nul
if exist assets xcopy assets 7ABA_ARENA\assets\ /e /i /q >nul
if exist server.txt (copy server.txt 7ABA_ARENA\ >nul) else (echo 127.0.0.1:7878> 7ABA_ARENA\server.txt)
echo.
echo OK : dossier 7ABA_ARENA pret. Modifie server.txt avec l'adresse du serveur, puis zippe le dossier.
echo NE COPIE PAS profile.sav, online.sav, arena.db ni config.json.
pause
