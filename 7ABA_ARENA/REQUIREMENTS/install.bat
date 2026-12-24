@echo off
rem Runs install.ps1 (downloads gcc and raylib). Optional: install.bat -All
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
pause
