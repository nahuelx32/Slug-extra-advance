#!/usr/bin/env python3
"""Build the port, recompiling only what really changed.

Usage: python -I tools/build.py

- game.toml is rebuilt from the ROM and tools/reviewed.toml.
- Only if it changed, the generator runs into a temporary folder, and just the
  generated files whose bytes differ are copied over. Ninja then recompiles those.
- Editing src/ recompiles that file and relinks, without touching the base code.
"""
import filecmp
import hashlib
import os
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = os.path.join(ROOT, "rom", "MSA.gba")
BIOS = os.path.join(ROOT, "bios", "gba_bios.bin")
CONFIG = os.path.join(ROOT, "game.toml")
RECOMP = os.path.join(ROOT, "recomp")
GENERATED = os.path.join(RECOMP, "generated")
GENERATED_BIOS = os.path.join(RECOMP, "generated_bios")
BUILD = os.path.join(ROOT, "build")
STAMP = os.path.join(RECOMP, ".config.sha1")
CLI = os.path.join(ROOT, "tools", "gbarecomp-cli-v0.4.1", "cli")
TOOLS = os.path.join(ROOT, "tools", "buildtools")
CMAKE = os.path.join(TOOLS, "cmake", "data", "bin", "cmake.exe")
NINJA = os.path.join(TOOLS, "bin", "ninja.exe")
MINGW = "C:/msys64/mingw64"
JOBS = "4"


def run(*args):
    subprocess.run(args, check=True, cwd=ROOT)


def sha1(path):
    with open(path, "rb") as f:
        return hashlib.sha1(f.read()).hexdigest()


def update_config():
    fresh = CONFIG + ".new"
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "make_game_toml.py"), ROM, fresh)
    if os.path.exists(CONFIG) and filecmp.cmp(fresh, CONFIG, shallow=False):
        os.remove(fresh)
    else:
        os.replace(fresh, CONFIG)


def sync_generated():
    """Regenerate only when game.toml changed, and keep unchanged files untouched."""
    wanted = sha1(CONFIG)
    if os.path.exists(STAMP) and open(STAMP).read().strip() == wanted:
        print("[build] base code: game.toml unchanged, nothing to regenerate")
        return
    scratch = os.path.join(BUILD, "regen")
    shutil.rmtree(scratch, ignore_errors=True)
    os.makedirs(BUILD, exist_ok=True)
    run(os.path.join(CLI, "gbarecomp.exe"), "build", "--rom", ROM, "--output", scratch, "--config", CONFIG)
    os.makedirs(GENERATED, exist_ok=True)
    fresh = os.path.join(scratch, "generated")
    names = sorted(os.listdir(fresh))
    changed = 0
    for name in names:
        source, target = os.path.join(fresh, name), os.path.join(GENERATED, name)
        if not os.path.exists(target) or not filecmp.cmp(source, target, shallow=False):
            shutil.copy2(source, target)
            changed += 1
    for name in os.listdir(GENERATED):
        if name not in names:
            os.remove(os.path.join(GENERATED, name))
            changed += 1
    shutil.rmtree(scratch, ignore_errors=True)
    with open(STAMP, "w") as f:
        f.write(wanted)
    print(f"[build] base code: {changed} of {len(names)} generated files changed")


def generate_bios():
    if os.path.exists(os.path.join(GENERATED_BIOS, "bios_recompiled.cpp")):
        return
    core = os.path.join(CLI, "_internal", "gba_recompile-core.exe")
    run(core, "--bios", BIOS, "--config", os.path.join(ROOT, "gbarecomp", "bios", "gba_bios.toml"), "--out", GENERATED_BIOS)


def compile_all():
    os.environ["PATH"] = MINGW + "/bin;" + os.environ["PATH"]
    if not os.path.exists(os.path.join(BUILD, "build.ninja")):
        run(CMAKE, "-S", ROOT, "-B", BUILD, "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={NINJA}",
            "-DCMAKE_BUILD_TYPE=Release", f"-DCMAKE_C_COMPILER={MINGW}/bin/gcc.exe",
            f"-DCMAKE_CXX_COMPILER={MINGW}/bin/g++.exe", f"-DGBARECOMP_MINGW_PREFIX_UNIX={MINGW}")
    run(CMAKE, "--build", BUILD, "--target", "MetalSlugAdvanceRecomp", "--parallel", JOBS)


def install_settings():
    """The game reads its controls and settings from next to the exe, and build/ can be deleted at any time."""
    if os.path.isdir(os.path.join(ROOT, "art", "palettes")):
        run(sys.executable, "-I", os.path.join(ROOT, "tools", "palettes_from_art.py"))
    for name in ("keybinds.ini", "settings.ini", "arcade_difficulty.ini", "palettes.txt", "gamecontrollerdb.txt"):
        if os.path.exists(os.path.join(ROOT, name)):
            shutil.copy2(os.path.join(ROOT, name), os.path.join(BUILD, name))
    if os.path.isdir(os.path.join(ROOT, "art", "scenery")):
        run(sys.executable, "-I", os.path.join(ROOT, "tools", "scenery.py"))
    else:
        shutil.rmtree(os.path.join(BUILD, "scenery"), ignore_errors=True)
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "sprite_art.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "soldier_deaths.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "japanese.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "natives.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "bats.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "prisoners.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "allen.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "maggots.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "recruits.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "sea.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "foods.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "tyra.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "fat.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "walter.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "scuba.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "mariner.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "slug_copter.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "shields.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "mortar.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "rifles.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "bazookas.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "soldiers.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "divers.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "floaters.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "bikers.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "dicokka.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "bradley.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "weapon_fx.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "stone.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "fat_fx.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "slugs.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "slug_bodies.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "black_hound.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "slug_gunner.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "slug_flyer.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "rshobu.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "masknell.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "eacab.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "sarubia.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "meltyhoney.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "girida.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "spawns.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "sounds.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "music.py"))
    run(sys.executable, "-I", os.path.join(ROOT, "tools", "backdrop.py"))


def main():
    start = time.time()
    update_config()
    sync_generated()
    generate_bios()
    compile_all()
    install_settings()
    print(f"[build] done in {time.time() - start:.1f} s")


if __name__ == "__main__":
    main()
