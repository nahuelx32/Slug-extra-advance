"""The SVW-001, the Slug Gunner, from the player's sheet, for src/mods/slugs.cpp: build/slug_gunner.bin, its body and arm, and build/gunner_fx.bin, the smoke of
its cannon.

art/sprites/vehiculos/SVW001 Slug Gunner.png is Gussprint's, of the walker of Metal Slug 5, which is the GBA's walker: of its 269 frames the sheet has nearly all,
pixel for pixel (measured, each one looked for in the whole sheet). What differs is three colors: the pistons and rods, which the arcade has in the gray of the rest
and the GBA in brass, its entries 7, 8 and 9. The sheet says so itself, with a sample of each, "Original" and "Metal Slug Advance Style". So the pictures are taken
from the ROM, with those three entries' colors as the arcade's, but for the casings, which are brass in both.

The cannon's smoke has a tail in the sheet that the GBA cut off. Each of its pictures goes where the GBA's frame falls on it.

The flame of its second jump (src/mods/slugs.cpp) is three pictures of the sheet, by turns. Going straight up the arcade has them as they are there. As the walker
leans it has others, which no sheet has: art/sprites/vehiculos/slug gunner llama.png, cut from the player's clip of 2026-12-27, a row for each of the body's frames
0x54, 0x53, 0x52 and 0x51 and a column for each picture, in cells of 64 by 56 with the walker's place at 62,46. The four that did not show in the clip are the next
row's. Without that file, and for frame 0x55, the sheet's turned.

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
TILTED = os.path.join(ROOT, "art", "sprites", "vehiculos", "slug gunner llama.png")
FLAMES, FLAME_ROWS = ((379, 405), (408, 444), (447, 479)), (2632, 2674)
FLAME_TOPS = ((-31, -40), (-31, -36), (-32, -34))  # The middle of each one's top from the walker's place, going straight up, measured in the clip.
FLAME_CELL, FLAME_PLACE = (64, 56), (62, 46)
LEANS = ((16, ((-33, -39), (-31, -34), (-31, -34))), (32, ((-35, -37), (-31, -32), (-30, -34))))  # Degrees, and the same, for frame 0x55 and for the rest with no file.
MISSING = {(0, 2): ((1, 2), 1, 2), (3, 0): ((2, 0), 0, 0), (3, 1): ((2, 1), 0, 0)}  # Whose picture each of those takes, and how far it is moved.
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


def turned(picture, degrees, top):
    """A picture turned around the middle of its top, clockwise, from a copy enlarged by its edges."""
    big = np.pad(picture, 2)
    for _ in range(3):
        a = np.pad(big, 1, mode="edge")
        up, left, right, down, own = a[:-2, 1:-1], a[1:-1, :-2], a[1:-1, 2:], a[2:, 1:-1], big
        big = np.zeros((own.shape[0] * 2, own.shape[1] * 2), own.dtype)
        big[0::2, 0::2] = np.where((left == up) & (up != right) & (left != down), left, own)
        big[0::2, 1::2] = np.where((up == right) & (up != left) & (right != down), right, own)
        big[1::2, 0::2] = np.where((left == down) & (left != up) & (down != right), left, own)
        big[1::2, 1::2] = np.where((down == right) & (left != down) & (up != right), right, own)
    ys, xs = np.mgrid[0:120, 0:120]
    x, y, angle = xs - 60 + 0.5, ys - 40 + 0.5, np.radians(degrees)
    across = np.floor((x * np.cos(angle) + y * np.sin(angle) + picture.shape[1] / 2 + 2) * 8).astype(int)
    along = np.floor((-x * np.sin(angle) + y * np.cos(angle) + 2) * 8).astype(int)
    there = (across >= 0) & (along >= 0) & (across < big.shape[1]) & (along < big.shape[0])
    out = np.zeros((120, 120), big.dtype)
    out[there] = big[along[there], across[there]]
    return trimmed(out, top[0] - 60, top[1] - 40)


def trimmed(picture, left, top):
    ys, xs = np.nonzero(picture)
    return left + int(xs.min()), top + int(ys.min()), picture[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def flames():
    """The flame's pictures, three for each lean: straight up, for frame 0x55 and for 0x54 to 0x51."""
    codes, art = codes_and_art()
    straight = []
    for left, right in FLAMES:
        picture = np.where(art, codes, 0)[FLAME_ROWS[0]:FLAME_ROWS[1], left:right]
        straight.append(picture[:np.nonzero(picture.any(axis=1))[0][-1] + 1])
    cels = [trimmed(picture, top[0] - picture.shape[1] // 2, top[1]) for picture, top in zip(straight, FLAME_TOPS)]
    leaning = [[turned(picture, degrees, top) for picture, top in zip(straight, tops)] for degrees, tops in LEANS]
    cels += leaning[0]
    if not os.path.exists(TILTED):
        return cels + leaning[1] * 4
    image = np.array(Image.open(TILTED).convert("RGBA"))
    drawn = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == BACK).all(axis=2)
    codes = np.where(drawn, japanese.codes_of(image, drawn), 0)
    (width, height), place = FLAME_CELL, FLAME_PLACE
    for row in range(4):
        for column in range(3):
            (y, x), dx, dy = (row, column), 0, 0
            if not codes[y * height:(y + 1) * height, x * width:(x + 1) * width].any():
                (y, x), dx, dy = MISSING.get((row, column), ((1, column), 0, 0))
            cell = codes[y * height:(y + 1) * height, x * width:(x + 1) * width]
            cels.append(trimmed(cell, dx - place[0], dy - place[1]) if cell.any() else leaning[1][column])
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
    sources = (SHEET, *([TILTED] if os.path.exists(TILTED) else []), __file__, natives.__file__, slug_bodies.__file__, japanese.__file__)
    if len(sys.argv) == 1 and all(os.path.exists(target) and os.path.getmtime(target) >= max(map(os.path.getmtime, sources)) for target in (TARGET, SMOKE_TARGET)):
        return
    checks = []
    index, cels = body()
    slug_bodies.write(TARGET, FRAMES, (0,), index, cels, OWN)
    clouds = smoke(checks)
    # msa::sheet_effect goes on to the second picture as it shows the first time.
    fire = flames()
    japanese.write(SMOKE_TARGET, clouds + fire, {}, {"gcann": [0, *range(CANNONS)], "flame": [CANNONS + n for n in range(len(fire))]})
    print(f"slug_gunner: {len(cels)} frames, {len(clouds)} of smoke, {len(fire)} of the flame")
    if "--check" in sys.argv:
        for check in checks:
            print(*check)
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels, clouds + fire)


def preview(out, cels, clouds):
    import sprite_art
    colors = [tuple(int(v) for v in c[:3]) for c in sprite_art.palette_with_changes(0x131)] + [color for color, _ in OWN]
    box, across = 100, 20
    sheet = Image.new("RGB", (box * across, box * (len(cels) // across + 3)), (60, 60, 90))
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
