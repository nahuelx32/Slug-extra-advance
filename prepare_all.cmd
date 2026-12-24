@echo off
rem Makes again all that the game reads from the pictures, the sounds and the music, also what did not change. It is only for when something looks wrong:
rem play_320x224.cmd does by itself what is new.
cd /d "%~dp0"
set "PY=py -3.14"
%PY% --version >nul 2>&1 || set "PY=python"
%PY% -I tools\prepare.py --all
pause
