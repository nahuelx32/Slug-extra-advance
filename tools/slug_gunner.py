"""The SVW-001, the Slug Gunner, from the player's sheet, for src/mods/slugs.cpp: build/slug_gunner.bin, its body and arm, and build/gunner_fx.bin, the smoke of
its cannon.

art/sprites/vehiculos/SVW001 Slug Gunner.png is Gussprint's, of the walker of Metal Slug 5, which is the GBA's walker: of its 269 frames the sheet has nearly all,
pixel for pixel (measured, each one looked for in the whole sheet). What differs is three colors: the pistons and rods, which the arcade has in the gray of the rest
and the GBA in brass, its entries 7, 8 and 9. The sheet says so itself, with a sample of each, "Original" and "Metal Slug Advance Style". So the pictures are taken
from the ROM, with those three entries' colors as the arcade's, but for the casings, which are brass in both.

The cannon's smoke has a tail in the sheet that the GBA cut off. Each of its pictures goes where the GBA's frame falls on it.

  python -I tools/slug_gunner.py [--check] [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese
import natives
import slug_bodies
from slug_bodies import FIRST_OWN

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "SVW001 Slug Gunner.png")
TARGET, SMOKE_TARGET = (os.path.join(ROOT, "build", name) for name in ("slug_gunner.bin", "gunner_fx.bin"))
BACK = (0, 248, 0)
FRAMES, FRAME_COUNT = 0x08585B84, 269
CASINGS = range(0x91, 0x9F)
OWN = (((184, 184, 136), 7), ((112, 112, 80), 8), ((64, 64, 32), 9))  # The arcade's color for each of those entries.
TANK_FRAMES, CANNONS = 0x084B7508, 16  # The smoke's frames are in the SV-001's table.
SMOKE = ((2684, 2726, 5), (2730, 2773, 7))  # Its rows, and how far apart two pieces of a picture may be.
TAIL = 26  # How far to the left of the GBA's frame the sheet's may start.


def body():
    cels, index = [], np.zeros((FRAME_COUNT, 1), np.uint16)
    recolored = np.arange(16, dtype=np.uint8)
    for n, (_, entry) in enumerate(OWN):
        recolored[entry] = FIRST_OWN + n
    for frame in range(FRAME_COUNT):
        x, y, picture = natives.rom_frame(frame, table=FRAMES)
        picture = (picture & 15).astype(np.uint8)
        index[frame, 0] = len(cels)
        cels.append((x, y, picture if frame in CASINGS else recolored[picture]))
    return index, cels


def alike(rom, picture, dx, dy):
    """How much of a frame of the ROM a picture agrees with, moved so much: each entry should fall on only one color."""
    there = np.zeros(rom.shape, np.int64)
    y0, x0, y1, x1 = max(0, dy), max(0, dx), min(rom.shape[0], dy + picture.shape[0]), min(rom.shape[1], dx + picture.shape[1])
    if y1 <= y0 or x1 <= x0:
        return 0.0
    there[y0:y1, x0:x1] = picture[y0 - dy:y1 - dy, x0 - dx:x1 - dx]
    both = (rom != 0) & (there != 0)
    pairs, counts = np.unique(rom[both].astype(np.int64) << 16 | there[both], return_counts=True)
    return sum(counts[pairs >> 16 == entry].max() for entry in np.unique(pairs >> 16)) / np.count_nonzero(rom)


def smoke(checks):
    codes, art = codes_and_art()
    cels = []
    for top, bottom, apart in SMOKE:
        columns, pieces = np.nonzero(art[top:bottom].any(axis=0))[0], []
        for x in map(int, columns):
            if pieces and x - pieces[-1][1] < apart:
                pieces[-1][1] = x + 1
            else:
                pieces.append([x, x + 1])
        for left, right in pieces:
            rows = np.nonzero(art[top:bottom, left:right].any(axis=1))[0]
            picture = codes[top + rows[0]:top + rows[-1] + 1, left:right]
            x, y, rom = natives.rom_frame(len(cels), table=TANK_FRAMES)
            score, dx, dy = max((alike(rom & 15, picture, dx, dy), dx, dy) for dx in range(-TAIL, 4) for dy in range(-10, 5))
            checks.append((len(cels), round(score, 3), x + dx, y + dy, picture.shape, rom.shape))
            cels.append((x + dx, y + dy, picture))
    if len(cels) != CANNONS:
        raise SystemExit(f"slug_gunner: {len(cels)} pictures of smoke, not {CANNONS}")
    return cels


def codes_and_art():
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == BACK).all(axis=2)
    return japanese.codes_of(image, art), art


def main():
    if not os.path.exists(SHEET):
        for target in (TARGET, SMOKE_TARGET):
            if os.path.exists(target):
                os.remove(target)
        print("slug_gunner: no sheet, nothing written")
        return
    sources = (SHEET, __file__, natives.__file__, slug_bodies.__file__, japanese.__file__)
    if len(sys.argv) == 1 and all(os.path.exists(target) and os.path.getmtime(target) >= max(map(os.path.getmtime, sources)) for target in (TARGET, SMOKE_TARGET)):
        return
    checks = []
    index, cels = body()
    slug_bodies.write(TARGET, FRAMES, (0,), index, cels, OWN)
    clouds = smoke(checks)
    # msa::sheet_effect goes on to the second picture as it shows the first time.
    japanese.write(SMOKE_TARGET, clouds, {}, {"gcann": [0, *range(CANNONS)]})
    print(f"slug_gunner: {len(cels)} frames, {len(clouds)} of smoke")
    if "--check" in sys.argv:
        for check in checks:
            print(*check)
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels, clouds)


def preview(out, cels, clouds):
    import sprite_art
    colors = [tuple(int(v) for v in c[:3]) for c in sprite_art.palette_with_changes(0x131)] + [color for color, _ in OWN]
    box, across = 100, 20
    sheet = Image.new("RGB", (box * across, box * (len(cels) // across + 2)), (60, 60, 90))
    for n, (left, top, picture) in enumerate(cels + clouds):
        n = n if n < len(cels) else (len(cels) // across + 1) * across + n - len(cels)
        ox, oy = n % across * box + 45, n // across * box + 80
        for y, x in zip(*np.nonzero(picture)):
            c, at = int(picture[y, x]), (ox + left + int(x), oy + top + int(y))
            if 0 <= at[0] < sheet.width and 0 <= at[1] < sheet.height:
                sheet.putpixel(at, colors[c] if c < 0x8000 else ((c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3))
    sheet.save(out)


if __name__ == "__main__":
    main()
