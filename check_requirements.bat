@echo off
setlocal
echo === 7ABA ARENA : verification des prerequis ===
set OK=1
where gcc >nul 2>nul && (echo [OK] gcc trouve) || (echo [!!] gcc INTROUVABLE - installe w64devkit puis ajoute son dossier bin au PATH & set OK=0)
if exist "%~dp0raylib\lib\libraylib.a" (echo [OK] raylib inclus) else (echo [!!] raylib\lib\libraylib.a manquant & set OK=0)
if exist "%~dp0raylib\include\raylib.h" (echo [OK] raylib.h present) else (echo [!!] raylib.h manquant & set OK=0)
where python >nul 2>nul && (echo [OK] python trouve ^(serveur^)) || (echo [..] python absent - necessaire seulement pour le serveur)
if "%OK%"=="1" (echo. & echo Tout est pret : lance build.bat depuis le dossier du projet.) else (echo. & echo Corrige les [!!] puis relance.)
endlocal
