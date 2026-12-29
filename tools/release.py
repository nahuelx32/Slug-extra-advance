#!/usr/bin/env python3
"""Make what is given out: the setup, which makes the game on each one's PC out of their own ROM and BIOS, with nothing of the game in it.

Usage: python -I tools/release.py [--mods]

- build/release/SlugExtraAdvance-Setup/ is the folder, and beside it the .zip of it.
- kit/ in it has a small g++, all that this port adds already compiled in one library, the recompiler, and SDL2. setup/ has the code of Setup.exe.
- The settings and keys are those of the last commit, with FOR_ALL over them and in the mode ORIGINAL; the colors and the places of enemies are the root's, the player's own.
- With --mods, also the .zip of pictures and sounds and the one of the music, which are another thing and go apart: they have the game's and the arcade's art.
- SHA256.txt has the sum of each .zip, to be put up beside them.

It ends with an error if a file of the setup has a stretch of the ROM or the BIOS, or a name or a folder of this PC.
"""
import glob
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import zipfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace("\\", "/")
sys.path.insert(0, f"{ROOT}/tools")
import music  # noqa: E402
import spawns  # noqa: E402

VERSION = "0.9.0"
QUALITY = "6"  # Of the music, for Vorbis: some 190 kbit/s here.
MINGW = "C:/msys64/mingw64"
FRAMEWORK = f"{ROOT}/gbarecomp"
BUILD = f"{ROOT}/build"
RELEASE = f"{BUILD}/release"
OUT = f"{RELEASE}/SlugExtraAdvance-Setup"
KIT = f"{OUT}/kit"
WORK = f"{RELEASE}/work"
FLAGS = ["-std=gnu++20", "-O2", "-DNDEBUG", f"-ffile-prefix-map={ROOT}=."]
# The packages of MSYS2 that something of the kit comes from.
PACKAGES = ["gcc", "gcc-libs", "binutils", "crt", "headers", "winpthreads", "libwinpthread", "gmp", "mpfr", "mpc", "isl", "zlib", "zstd", "libiconv", "gettext-runtime", "SDL2"]
THEIRS = ("palettes.txt",)  # Those of the root, as spawns.txt.
# How the game comes, over the last commit's settings: all there is to see and hear on, as the player has it (their word of 2026-12-29), but the flashes, off for who is sensitive to
# light, with F9 alone for marking a bug, and in the mode ORIGINAL, whose rules go too, with Base Camp's sign for the others. The rate of pictures is each one's screen's, with no line.
FOR_ALL = {"window.fullscreen": "1", "features.smooth_motion": "1", "features.white_flash": "0", "sound.music_volume": "80", "game.button_icons": "0", "game.modes_seen": "0", "arcade.mode": "1",
           "debug.bug_pad": "none", "debug.attack_key": "none", "debug.attack_pad": "none"}


def tool(name):
    return f"{MINGW}/bin/{name}.exe"


def run(*args, cwd=ROOT):
    done = subprocess.run(args, cwd=cwd, capture_output=True, text=True, errors="replace")
    if done.returncode:
        sys.exit(f"{os.path.basename(args[0])}: {done.stderr[-2000:]}{done.stdout[-500:]}")
    return done.stdout


def put(source, target):
    os.makedirs(os.path.dirname(target), exist_ok=True)
    shutil.copyfile(source, target)


def committed(name):
    return subprocess.run(["git", "show", f"HEAD:{name}"], cwd=ROOT, capture_output=True, check=True).stdout.replace(b"\r\n", b"\n")


def with_settings(text, values):
    """The settings with those values: the line of each changed, or one more in its section."""
    for key, value in values.items():
        section, name = key.split(".")
        parts = re.split(r"(?m)^(?=\[\w+\]$)", text)
        at = next(n for n, part in enumerate(parts) if part.startswith(f"[{section}]\n"))
        parts[at], times = re.subn(rf"(?m)^{name} = .*$", f"{name} = {value}", parts[at])
        assert times < 2, key
        if not times:
            parts[at] = parts[at].rstrip("\n") + f"\n{name} = {value}\n\n"
        text = "".join(parts)
    return text


def original_rules():
    """What the mode ORIGINAL sets, by the game's own table."""
    table = re.search(r"constexpr Preset kPresets\[\] = \{\n(.*?)\n\};", open(f"{ROOT}/src/mods/interface.cpp", encoding="utf-8").read(), re.S).group(1)
    rows = re.findall(r'\{"([\w.]+)", (\w+), (\w+), (\w+)\}', table)
    assert len(rows) == table.count('{"') > 15
    return {key: original for key, _, original, _ in rows if original.isdigit()}


def libraries_of(path, seen):
    for name in re.findall(r"DLL Name: (\S+)", run(tool("objdump"), "-p", path)):
        if name not in seen and os.path.exists(f"{MINGW}/bin/{name}"):
            seen.add(name)
            libraries_of(f"{MINGW}/bin/{name}", seen)


def compiler():
    """g++ with only what it reads to compile and link the game."""
    version = run(tool("g++"), "-dumpfullversion").strip()
    inside = f"lib/gcc/x86_64-w64-mingw32/{version}"
    needed = set()
    for name in ("g++", "as", "ld"):
        put(tool(name), f"{KIT}/cc/bin/{name}.exe")
        libraries_of(tool(name), needed)
    for name in ("cc1plus", "collect2"):
        put(f"{MINGW}/{inside}/{name}.exe", f"{KIT}/cc/{inside}/{name}.exe")
        libraries_of(f"{MINGW}/{inside}/{name}.exe", needed)
    for name in needed:
        put(f"{MINGW}/bin/{name}", f"{KIT}/cc/bin/{name}")
    for name in ("libgcc.a", "libgcc_eh.a", "crtbegin.o", "crtend.o"):
        put(f"{MINGW}/{inside}/{name}", f"{KIT}/cc/{inside}/{name}")
    wanted = "stdc++ mingw32 mingwex msvcrt kernel32 user32 gdi32 winspool shell32 ole32 oleaut32 uuid comdlg32 advapi32 ws2_32 winmm pthread winpthread moldname"
    for name in [f"lib{one}.a" for one in wanted.split()] + ["crt2.o", "libSDL2.dll.a", "default-manifest.o"]:
        if os.path.exists(f"{MINGW}/lib/{name}"):
            put(f"{MINGW}/lib/{name}", f"{KIT}/cc/lib/{name}")
    # The headers that the game's code asks for, by the compiler's own list.
    include = [f"-I{FRAMEWORK}/src/armv4t", f"-I{FRAMEWORK}/external/arm-recomp-core/profiles/armv4t_gba"]
    sources = [f"{ROOT}/recomp/generated/{name}" for name in ("recompiled_000.cpp", "recompiled_031.cpp", "dispatch_table.cpp")] + glob.glob(f"{ROOT}/recomp/generated_bios/*.cpp")
    with ThreadPoolExecutor(4) as pool:
        lists = pool.map(lambda source: run(tool("g++"), "-std=gnu++20", "-DNDEBUG", "-M", *include, source), sources)
    for path in {os.path.normpath(path).replace("\\", "/") for text in lists for path in text.replace("\\\n", " ").split()[1:]}:
        if path.lower().startswith(MINGW.lower()):
            put(path, f"{KIT}/cc/{path[len(MINGW) + 1:]}")
        elif path.startswith(FRAMEWORK):
            put(path, f"{KIT}/src/gbarecomp/{path[len(FRAMEWORK) + 1:]}")


def port():
    """All that is not made from the ROM or the BIOS, in one library."""
    objects = []
    base = f"{BUILD}/CMakeFiles/MetalSlugAdvanceRecomp.dir"
    for path in glob.glob(f"{base}/src/**/*.obj", recursive=True):
        path = path.replace("\\", "/")
        source = path[len(base) + 1:-4]
        if source == "src/windows/app.rc":
            put(path, f"{KIT}/port/app.o")
        elif os.path.exists(f"{ROOT}/{source}"):  # Ninja leaves those of files that are gone.
            objects.append(path)
    for library in ("runtime", "debug", "gba", "armv4t", "recompile_core", "heal_gate"):
        folder = f"{WORK}/{library}"
        os.makedirs(folder)
        run(tool("ar"), "x", f"{BUILD}/gbarecomp_build/libgbarecomp_{library}.a", cwd=folder)
        objects += [f"{folder}/{name}" for name in os.listdir(folder) if name not in ("bios_recompiled.cpp.obj", "bios_dispatch_table.cpp.obj")]
    with open(f"{WORK}/objects", "w") as f:
        f.write("\n".join(f'"{os.path.relpath(path, ROOT)}"'.replace("\\", "/") for path in objects))
    run(tool("ar"), "rcsD", f"{KIT}/port/libport.a", f"@{WORK}/objects")
    run(tool("strip"), "--strip-debug", "-D", f"{KIT}/port/libport.a")


def recompiler():
    """The framework's own, from its source, with setup/toml.hpp in place of the library it reads its settings with."""
    source = f"{FRAMEWORK}/tools/gba_recompile"
    include = [f"-I{path}" for path in (source, f"{ROOT}/setup", f"{FRAMEWORK}/src/armv4t", f"{FRAMEWORK}/src/gba", f"{FRAMEWORK}/src/recompile",
                                        f"{FRAMEWORK}/external/arm-recomp-core/profiles/armv4t_gba", f"{FRAMEWORK}/external/arm-recomp-core/include")]
    for name in ("main", "config"):
        run(tool("g++"), *FLAGS, *include, "-c", f"{source}/{name}.cpp", "-o", f"{WORK}/{name}.o")
    os.makedirs(f"{KIT}/recompiler", exist_ok=True)
    libraries = [f"{BUILD}/gbarecomp_build/libgbarecomp_{name}.a" for name in ("recompile_core", "gba", "armv4t")]
    run(tool("g++"), "-static", "-s", "-o", f"{KIT}/recompiler/recompiler.exe", f"{WORK}/main.o", f"{WORK}/config.o", "-Wl,--start-group", *libraries, "-Wl,--end-group")
    put(f"{FRAMEWORK}/bios/gba_bios.toml", f"{KIT}/recompiler/gba_bios.toml")
    put(f"{ROOT}/tools/reviewed.toml", f"{KIT}/recompiler/reviewed.toml")


def game_files():
    """What goes beside the game's exe and is this port's: its settings, colors and who comes out where."""
    os.makedirs(f"{KIT}/game")
    put(f"{MINGW}/bin/SDL2.dll", f"{KIT}/game/SDL2.dll")
    for name in ("settings.ini", "keybinds.ini", "palettes.txt", "credits.txt", "arcade_difficulty.ini"):
        text = (open(f"{ROOT}/{name}", encoding="utf-8").read() if name in THEIRS else committed(name).decode("utf-8"))
        if name == "settings.ini":
            text = with_settings(text, original_rules() | FOR_ALL)
        with open(f"{KIT}/game/{name}", "w", encoding="utf-8", newline="\r\n") as f:
            f.write(text)
    spawns.convert(spawns.read(f"{ROOT}/spawns.txt")[0], f"{KIT}/game/spawns.txt")


def licenses():
    papers = f"{MINGW}/share/licenses"
    for source, target in ((f"{FRAMEWORK}/LICENSE", "GBARecomp/LICENSE.txt"), (f"{FRAMEWORK}/THIRD_PARTY_ATTRIBUTION.md", "GBARecomp/THIRD_PARTY_ATTRIBUTION.txt"),
                           (f"{FRAMEWORK}/third_party/MPL-2.0.txt", "GBARecomp/MPL-2.0.txt"), (f"{FRAMEWORK}/external/arm-recomp-core/LICENSE", "GBARecomp/arm-recomp-core.txt"),
                           (f"{papers}/SDL2/LICENSE.txt", "SDL2/LICENSE.txt"), (f"{papers}/binutils/COPYING3.LIB", "LGPL-3.txt"), (f"{papers}/gcc-libs/COPYING3", "GPL-3.txt"),
                           (f"{papers}/gcc-libs/COPYING.RUNTIME", "GCC-runtime-exception.txt"), (f"{papers}/libiconv/COPYING.LIB", "LGPL-2.1.txt"),
                           (f"{papers}/crt/COPYING.MinGW-w64-runtime.txt", "MinGW-w64/runtime.txt"), (f"{papers}/crt/COPYING.MinGW-w64.txt", "MinGW-w64/MinGW-w64.txt"),
                           (f"{papers}/winpthreads/COPYING", "MinGW-w64/winpthreads.txt"), (f"{papers}/zlib/LICENSE", "zlib.txt"), (f"{papers}/zstd/LICENSE", "zstd.txt")):
        put(source, f"{OUT}/licenses/{target}")
    versions = dict(line.split() for line in run("C:/msys64/usr/bin/pacman.exe", "-Q", *[f"mingw-w64-x86_64-{name}" for name in PACKAGES]).splitlines())
    lines = ["The programs and libraries of others that come in this setup, as MSYS2 (https://www.msys2.org) builds them, unchanged, and where the source of each one is.",
             "GCC and binutils are under the GPL 3 (GPL-3.txt), with GCC's exception for what is compiled with it (GCC-runtime-exception.txt); GMP, MPFR and MPC under the",
             "LGPL 3 (LGPL-3.txt); libiconv and gettext's library under the LGPL 2.1 (LGPL-2.1.txt); isl under the MIT license; the rest as their own files say.", ""]
    for name, version in versions.items():
        lines += [f"{name[len('mingw-w64-x86_64-'):]} {version}", f"    https://packages.msys2.org/packages/{name}",
                  f"    https://repo.msys2.org/mingw/sources/{'mingw-w64-' + name[len('mingw-w64-x86_64-'):]}-{version}.src.tar.zst" if not name.endswith(("gcc-libs", "libwinpthread", "gettext-runtime")) else
                  "    built from the same source as " + {"gcc-libs": "gcc", "libwinpthread": "winpthreads", "gettext-runtime": "gettext"}[name[len("mingw-w64-x86_64-"):]]]
    lines += ["", "If one of those links is gone, ask whoever gave you this setup for the source, and it will be given to you.", "",
              "GBARecomp, by Matthew Stanley, https://github.com/mstan/gbarecomp, is under the PolyForm Noncommercial license (GBARecomp/LICENSE.txt): kit/recompiler and a part of",
              "kit/port are built from it, with this port's changes. All of this can be given out only for free."]
    with open(f"{OUT}/licenses/PROGRAMS.txt", "w", encoding="utf-8", newline="\r\n") as f:
        f.write("\n".join(lines) + "\n")


def texts():
    """That each text of the setup is in all its languages, with its %1 and nothing left over."""
    asked = set()
    for path in glob.glob(f"{ROOT}/setup/*.cpp"):
        code = open(path, encoding="utf-8").read()
        found = re.findall(r'\btr\(L"((?:[^"\\]|\\.)*)"\)', code)
        assert len(found) == len(re.findall(r'\btr\(L', code)), path
        asked |= {text.replace('\\"', '"').replace("\\\\", "\\") for text in found}
    core = open(f"{ROOT}/setup/core.cpp", encoding="utf-8").read()
    codes = [code for code in re.findall(r'\{"(\w\w)", L"[^"]+", LANG_', core) if code != "en"]
    blocks = [block.split("\n") for block in re.sub(r"(?m)^#.*\n", "", open(f"{ROOT}/setup/texts.txt", encoding="utf-8").read()).strip().split("\n\n")]
    wrong = [f"not in texts.txt: {text}" for text in asked - {block[0] for block in blocks}] + [f"asked by nobody: {text}" for text in {block[0] for block in blocks} - asked]
    for english, *lines in blocks:
        if [line[:2] for line in lines] != codes:
            wrong.append(f"languages of: {english}")
        wrong += [f"%1 or new lines: {line}" for line in lines if any(line.count(mark) != english.count(mark) for mark in ("%1", "\\n"))]
    if wrong:
        sys.exit("setup/texts.txt:\n" + "\n".join(wrong))


def setup_exe():
    """Setup.exe, with the sum of each file of the kit inside."""
    listed = []
    for folder, _, names in os.walk(KIT):
        for name in names:
            path = os.path.join(folder, name).replace("\\", "/")
            data = open(path, "rb").read()
            listed.append(f"{hashlib.sha256(data).hexdigest()} {len(data)} {path[len(KIT) + 1:]}")
    with open(f"{WORK}/kit.txt", "w", newline="\n") as f:
        f.write("\n".join(sorted(listed, key=lambda line: line.split(" ", 2)[2])) + "\n")
    flags = [*FLAGS, "-Wall", "-DUNICODE", "-D_UNICODE", "-DNOMINMAX", "-DWIN32_LEAN_AND_MEAN", "-D_WIN32_WINNT=0x0A00", f'-DSETUP_VERSION="{VERSION}"']
    with ThreadPoolExecutor(3) as pool:
        list(pool.map(lambda name: run(tool("g++"), *flags, "-c", f"{ROOT}/setup/{name}.cpp", "-o", f"{WORK}/setup_{name}.o"), ("core", "zip", "report", "window")))
    environment = dict(os.environ)
    os.environ["PATH"] = f"{MINGW}/bin;".replace("/", "\\") + environment["PATH"]
    run(tool("windres"), "-I", f"{ROOT}/setup", "-I", WORK, f"{ROOT}/setup/setup.rc", "-O", "coff", "-o", f"{WORK}/setup_rc.o")
    run(tool("g++"), "-static", "-municode", "-mwindows", "-s", "-o", f"{OUT}/Setup.exe", *[f"{WORK}/setup_{name}.o" for name in ("core", "zip", "report", "window", "rc")],
        "-lgdiplus", "-lgdi32", "-lcomdlg32", "-lole32", "-lshell32", "-luuid", "-lbcrypt", "-ldwmapi")
    os.environ["PATH"] = environment["PATH"]
    for name in ("README.txt", "LEEME.txt"):
        with open(f"{ROOT}/setup/{name}", encoding="utf-8") as f, open(f"{OUT}/{name}", "w", encoding="utf-8-sig", newline="\r\n") as to:
            to.write(f.read())


def look_for_the_game():
    """Nothing of the ROM or the BIOS, and nothing of this PC."""
    rom = open(f"{ROOT}/rom/MSA.gba", "rb").read() + open(f"{ROOT}/bios/gba_bios.bin", "rb").read()
    crc = []
    for value in range(256):
        for _ in range(8):
            value = (value >> 1) ^ (0xEDB88320 if value & 1 else 0)
        crc.append(value)
    # The game has the table of CRC-32, as many programs do, and some that compilers put in: what SDL's own library has too is nobody's.
    known = struct.pack("<256I", *crc) + open(f"{MINGW}/bin/SDL2.dll", "rb").read()
    size, places = 48, {}
    for at in range(0, len(rom) - size, 4):
        piece = rom[at:at + size]
        if len(set(piece)) >= 12:
            places.setdefault(piece, at)
    private = re.compile(rb"(?i)" + b"|".join(re.escape(text.encode()) for text in {os.path.basename(ROOT), os.environ.get("USERNAME", "?"), os.path.basename(os.path.expanduser("~")), "@gmail"}))
    wrong = []
    for path in [*glob.glob(f"{KIT}/port/*"), *glob.glob(f"{KIT}/recompiler/*"), *glob.glob(f"{KIT}/game/*"), *glob.glob(f"{OUT}/*.*")]:
        if not os.path.isfile(path):
            continue
        data, at = open(path, "rb").read(), 0
        # In the credits the author's name is there by their word.
        if (found := private.search(data)) and os.path.basename(path) != "credits.txt":
            wrong.append(f"{path}: {data[max(0, found.start() - 40):found.end() + 40]!r}")
        while at < len(data) - size:
            place = places.get(data[at:at + size])
            if place is None:
                at += 1
                continue
            length = size
            while at + length < len(data) and place + length < len(rom) and data[at + length] == rom[place + length]:
                length += 1
            stretch = data[at:at + length]
            # Numbers one after another, and that table, are nobody's.
            counted = all(stretch[n + 2] == stretch[n] + 1 for n in range(16, min(40, length - 2), 2))
            if stretch not in known and not counted:
                wrong.append(f"{path}: {length} bytes of the ROM at {at:#x}, from {0x08000000 + place:#010x}")
            at += length
    if wrong:
        sys.exit("NOT to be given out:\n" + "\n".join(wrong[:20]))


def pack(folder, target, top):
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as packed:
        for base, folders, names in os.walk(folder):
            folders.sort()
            for name in sorted(names):
                path = os.path.join(base, name)
                packed.write(path, os.path.join(top, os.path.relpath(path, folder)))
    print(f"{os.path.relpath(target, ROOT)}: {os.path.getsize(target) / 1e6:.1f} MB")


def pictures():
    """The add-on of pictures and sounds, as the game reads them."""
    folder = f"{WORK}/pictures"
    for path in [*glob.glob(f"{BUILD}/*.bin"), f"{BUILD}/backdrop.bmp", *glob.glob(f"{BUILD}/scenery/*.bin")]:
        put(path, f"{folder}/{os.path.relpath(path, BUILD)}")
    put(f"{ROOT}/CREDITS.md", f"{folder}/credits.txt")
    with open(f"{folder}/mod.txt", "w", encoding="utf-8", newline="\r\n") as f:
        f.write("# An add-on of Slug Extra Advance. Its setup puts it in mods/, in a folder with this name.\nname = arcade\n"
                "title = The arcade's pictures and sounds\ntitle_es = Imágenes y sonidos del arcade\ntitle_pt = Imagens e sons do arcade\n"
                "title_fr = Images et sons de l'arcade\ntitle_it = Immagini e suoni dell'arcade\ntitle_de = Bilder und Töne des Arcade-Spiels\ntitle_ja = アーケードの画像と音\n")
    pack(folder, f"{RELEASE}/arcade-pictures-and-sounds.zip", "")


def packed_song(path, ffmpeg):
    """One of build/music as an Ogg Vorbis file at the same rate, so sample for sample in its place, with its round in its tags. Made again only if the song changed."""
    target = f"{RELEASE}/music/{os.path.basename(path)[:-4]}.ogg"
    if os.path.exists(target) and os.path.getmtime(target) > os.path.getmtime(path):
        return
    with open(path, "rb") as f:
        magic, _, rate, frames, start, end = struct.unpack("<4s5I", f.read(24))
        assert magic == b"MSAM" and start <= end <= frames, path
        tags = ["-metadata", f"LOOPSTART={start}", "-metadata", f"LOOPLENGTH={end - start}"] if end else []
        subprocess.run([ffmpeg, "-v", "error", "-f", "s16le", "-ar", str(rate), "-ac", "2", "-i", "-", *tags, "-c:a", "libvorbis", "-q:a", QUALITY, "-y", target + ".new.ogg"], input=f.read(), check=True)
    os.replace(target + ".new.ogg", target)


def soundtrack():
    """The add-on of the music, a tenth of what the game here reads."""
    ffmpeg = music.find_ffmpeg()
    songs = sorted(glob.glob(f"{BUILD}/music/song*.msm"))
    if not ffmpeg or not songs:
        sys.exit("the music: no ffmpeg, or nothing in build/music")
    os.makedirs(f"{RELEASE}/music", exist_ok=True)
    with ThreadPoolExecutor(4) as pool:
        list(pool.map(lambda path: packed_song(path, ffmpeg), songs))
    folder = f"{WORK}/music"
    for path in songs:
        name = os.path.basename(path)[:-4] + ".ogg"
        put(f"{RELEASE}/music/{name}", f"{folder}/music/{name}")
    put(f"{BUILD}/music/volumes.txt", f"{folder}/music/volumes.txt")
    put(f"{ROOT}/CREDITS.md", f"{folder}/credits.txt")
    with open(f"{folder}/mod.txt", "w", encoding="utf-8", newline="\r\n") as f:
        f.write("# An add-on of Slug Extra Advance. Its setup puts it in mods/, in a folder with this name.\nname = music\n"
                "title = The remastered music\ntitle_es = Música remasterizada\ntitle_pt = Música remasterizada\ntitle_fr = Musique remasterisée\n"
                "title_it = Musica rimasterizzata\ntitle_de = Neu abgemischte Musik\ntitle_ja = リマスター版の音楽\n")
    pack(folder, f"{RELEASE}/remastered-music.zip", "")


def main():
    run(sys.executable, "-I", f"{ROOT}/tools/build.py")
    if os.path.exists(OUT):
        shutil.rmtree(OUT)
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)
    os.makedirs(f"{KIT}/port")
    os.environ["PATH"] = f"{MINGW}/bin;".replace("/", "\\") + os.environ["PATH"]
    texts()
    compiler()
    port()
    recompiler()
    game_files()
    licenses()
    setup_exe()
    look_for_the_game()
    size = sum(os.path.getsize(os.path.join(base, name)) for base, _, names in os.walk(OUT) for name in names)
    print(f"{os.path.relpath(OUT, ROOT)}: {size / 1e6:.1f} MB")
    pack(OUT, f"{RELEASE}/SlugExtraAdvance-Setup-{VERSION}.zip", "SlugExtraAdvance-Setup")
    if "--mods" in sys.argv:
        pictures()
        soundtrack()
    shutil.rmtree(WORK)
    # For whoever downloads one from anywhere, to see that it is the one that was put up.
    with open(f"{RELEASE}/SHA256.txt", "w", encoding="utf-8", newline="\n") as file:
        for path in sorted(glob.glob(f"{RELEASE}/*.zip")):
            file.write(f"{hashlib.sha256(open(path, 'rb').read()).hexdigest()}  {os.path.basename(path)}\n")


if __name__ == "__main__":
    main()
