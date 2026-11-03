@echo off
rem Starts the port with the arcade camera in progress (see src\mods\view.cpp).
rem An argument goes straight to a part of the game: 3:0 is the first part of Mission 4 (see CLAUDE.md).
cd /d "%~dp0"
copy /y keybinds.ini build\keybinds.ini >nul
copy /y settings.ini build\settings.ini >nul
if exist gamecontrollerdb.txt copy /y gamecontrollerdb.txt build\gamecontrollerdb.txt >nul
if not "%~1"=="" set "MSA_WARP=%~1"
set "PATH=C:\msys64\mingw64\bin;%PATH%"
set "GBARECOMP_SELFHEAL_RECOMPILE=0"
set "GBARECOMP_MISS_FRAG=logs\misses_play.toml.frag"
set "GBARECOMP_COVERAGE_JSON=logs\coverage_play.json"
build\MetalSlugAdvanceRecomp.exe --config game.toml
