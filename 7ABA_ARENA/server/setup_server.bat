@echo off
title 7ABA ARENA server setup
cd /d "%~dp0"
where python >nul 2>nul && (set PY=python) || (where py >nul 2>nul && (set PY=py) || (echo Python is not installed. Get it from https://www.python.org/downloads/ & pause & exit /b 1))
%PY% arena_server.py --setup
pause
