@echo off
title 7ABA ARENA server
cd /d "%~dp0"
where python >nul 2>nul && (set PY=python) || (where py >nul 2>nul && (set PY=py) || (echo Python is not installed. Get it from https://www.python.org/downloads/  ^(tick "Add python.exe to PATH"^) & pause & exit /b 1))
if not exist config.json (
  echo No config.json yet: console mode ^(codes appear in this window^). For real e-mails run setup_server.bat once.
  echo.
)
%PY% arena_server.py
pause
