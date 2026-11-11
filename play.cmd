@echo off
rem Starts the port in a window at the original 240x160. Code the static build missed runs in the
rem interpreter and is listed in logs\misses_play.toml.frag when the window closes.
cd /d "%~dp0"
copy /y keybinds.ini build\keybinds.ini >nul
copy /y settings.ini build\settings.ini >nul
if exist arcade_difficulty.ini copy /y arcade_difficulty.ini build\arcade_difficulty.ini >nul
copy /y palettes.txt build\palettes.txt >nul
if exist gamecontrollerdb.txt copy /y gamecontrollerdb.txt build\gamecontrollerdb.txt >nul
set "PATH=C:\msys64\mingw64\bin;%PATH%"
set "GBARECOMP_SELFHEAL_RECOMPILE=0"
set "GBARECOMP_MISS_FRAG=logs\misses_play.toml.frag"
set "GBARECOMP_COVERAGE_JSON=logs\coverage_play.json"
set "MSA_DISABLE=view,overclock,cheats,low_lag,better_sound,palettes,scenery,tank_steps,own_palettes,sprite_art,arcade_life,interface,more_sounds,two_players"
build\MetalSlugAdvanceRecomp.exe --config game.toml
