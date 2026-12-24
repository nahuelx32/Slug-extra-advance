@echo off
rem Starts the port with the arcade camera in progress (see src\mods\view.cpp).
rem An argument goes straight to a part of the game: 3:0 is the first part of Mission 4 (see CLAUDE.md).
cd /d "%~dp0"
copy /y keybinds.ini build\keybinds.ini >nul
copy /y settings.ini build\settings.ini >nul
if exist arcade_difficulty.ini copy /y arcade_difficulty.ini build\arcade_difficulty.ini >nul
rem The pictures in art turn into what the game reads, with the Python that the libraries in .pylib are built for. A double click may not have python on its PATH.
set "PY=py -3.14"
%PY% --version >nul 2>&1 || set "PY=python"
%PY% --version >nul 2>&1 && goto python_found
echo Python was not found, so what changed in art\palettes, art\scenery and art\sprites does not reach the game.
pause
goto python_done
:python_found
if exist art\palettes %PY% -I tools\palettes_from_art.py
if exist art\scenery (%PY% -I tools\scenery.py) else if exist build\scenery rmdir /s /q build\scenery
%PY% -I tools\sprite_art.py
%PY% -I tools\soldier_deaths.py
%PY% -I tools\japanese.py
%PY% -I tools\natives.py
%PY% -I tools\bats.py
%PY% -I tools\prisoners.py
%PY% -I tools\allen.py
%PY% -I tools\maggots.py
%PY% -I tools\recruits.py
%PY% -I tools\sea.py
%PY% -I tools\foods.py
%PY% -I tools\tyra.py
%PY% -I tools\fat.py
%PY% -I tools\walter.py
%PY% -I tools\scuba.py
%PY% -I tools\mariner.py
%PY% -I tools\slug_copter.py
%PY% -I tools\shields.py
%PY% -I tools\mortar.py
%PY% -I tools\rifles.py
%PY% -I tools\bazookas.py
%PY% -I tools\soldiers.py
%PY% -I tools\divers.py
%PY% -I tools\floaters.py
%PY% -I tools\bikers.py
%PY% -I tools\dicokka.py
%PY% -I tools\bradley.py
%PY% -I tools\weapon_fx.py
%PY% -I tools\stone.py
%PY% -I tools\fat_fx.py
%PY% -I tools\slugs.py
%PY% -I tools\slug_bodies.py
%PY% -I tools\black_hound.py
%PY% -I tools\slug_gunner.py
%PY% -I tools\slug_flyer.py
%PY% -I tools\rshobu.py
%PY% -I tools\masknell.py
%PY% -I tools\eacab.py
%PY% -I tools\sarubia.py
%PY% -I tools\meltyhoney.py
%PY% -I tools\girida.py
%PY% -I tools\spawns.py
%PY% -I tools\sounds.py
%PY% -I tools\music.py
%PY% -I tools\backdrop.py
:python_done
copy /y palettes.txt build\palettes.txt >nul
if exist gamecontrollerdb.txt copy /y gamecontrollerdb.txt build\gamecontrollerdb.txt >nul
if not "%~1"=="" set "MSA_WARP=%~1"
set "PATH=C:\msys64\mingw64\bin;%PATH%"
set "GBARECOMP_SELFHEAL_RECOMPILE=0"
set "GBARECOMP_MISS_FRAG=logs\misses_play.toml.frag"
set "GBARECOMP_COVERAGE_JSON=logs\coverage_play.json"
build\MetalSlugAdvanceRecomp.exe --config game.toml
