@echo off
rem Starts the port with the arcade camera in progress (see src\mods\view.cpp).
rem An argument goes straight to a part of the game: 3:0 is the first part of Mission 4 (see CLAUDE.md).
cd /d "%~dp0"
copy /y keybinds.ini build\keybinds.ini >nul
copy /y settings.ini build\settings.ini >nul
if exist arcade_difficulty.ini copy /y arcade_difficulty.ini build\arcade_difficulty.ini >nul
if exist credits.txt copy /y credits.txt build\credits.txt >nul
rem The pictures, the sounds and the music turn into what the game reads: all of them the first time, and then only what changed (see tools\prepare.py).
rem With the Python that the libraries in .pylib are built for, as a double click may not have python on its PATH. It ends with 0, or 3 if something failed.
py -3.14 -I tools\prepare.py 2>nul
if %errorlevel% leq 3 goto prepared
python -I tools\prepare.py 2>nul
if %errorlevel% leq 3 goto prepared
if exist build\prepared.json goto prepared
echo Python was not found, so the pictures, the sounds and the music are not ready for the game.
pause
:prepared
copy /y palettes.txt build\palettes.txt >nul
if exist gamecontrollerdb.txt copy /y gamecontrollerdb.txt build\gamecontrollerdb.txt >nul
if not "%~1"=="" set "MSA_WARP=%~1"
set "PATH=C:\msys64\mingw64\bin;%PATH%"
set "GBARECOMP_SELFHEAL_RECOMPILE=0"
set "GBARECOMP_MISS_FRAG=logs\misses_play.toml.frag"
set "GBARECOMP_COVERAGE_JSON=logs\coverage_play.json"
build\MetalSlugAdvanceRecomp.exe --config game.toml
