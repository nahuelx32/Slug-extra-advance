@echo off
rem Starts the port with the arcade camera in progress (see src\mods\view.cpp).
cd /d "%~dp0"
set "PATH=C:\msys64\mingw64\bin;%PATH%"
set "GBARECOMP_SELFHEAL_RECOMPILE=0"
set "GBARECOMP_MISS_FRAG=logs\misses_play.toml.frag"
set "GBARECOMP_COVERAGE_JSON=logs\coverage_play.json"
build\MetalSlugAdvanceRecomp.exe --config game.toml
