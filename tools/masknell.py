"""The Marksnell, the small helicopter, from the player's sheet, for src/mods/masknell.cpp: build/masknell.bin.

art/sprites/vehiculos/MH-6J Masknell.png is Gussprint's rip of the arcade's, looking left, on white. Its first half is the GBA's helicopter: eight poses,
from its side to its front, each with six pictures of the rotor where the GBA has three, and the GBA's are among them, shape by shape. Its second half,
under the line, is another one, with guns on its sides, which this game does not have, and each half ends in a row with no rotor. Neither is used.
Its two palettes, "Normal" and "Ringleader", are for the red one that leads a row of them (src/mods/helicopters.cpp): the set "red" has the first over the second.

- The last picture of each pose, the rotor as a disc, is the GBA's third, which gives its place. The other five go where their body falls on that one's.
- The two flames of its gun are only drawn to the left, "rotate at the angle you need". The GBA has them at eight angles, the first with the sheet's very
  pixels in other colors, so here those are the GBA's frames in the sheet's colors.
- Its bullet is the sheet's two balls by turns, where the GBA's grows and shrinks.

The colors are the sheet's, which has 19 where the GBA's palette, 01C, has 15.

  python -I tools/masknell.py [--preview OUT.png]
"""
import collections
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese
import natives
import soldier_deaths

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "MH-6J Masknell.png")
TARGET = os.path.join(ROOT, "build", "masknell.bin")
FRAMES, ANIMATIONS = 0x0868D350, 0x08682548
# Top and bottom of each pose's row. The first two have the disc in a row of its own.
POSES = (((4, 64), (68, 128)), ((132, 197), (201, 266)), ((270, 339),), ((343, 416),), ((420, 493),), ((497, 570),), ((574, 647),), ((651, 724),))
ROTORS = 6
FLAMES = ((54, 835, 84, 868), (85, 840, 112, 862))  # Around each, the large and the small, as left, top, right, bottom.
BALLS = ((54, 816, 68, 834), (68, 816, 84, 834))
# The squares of the two palettes, "Normal" and "Ringleader": the first one of each row, how many, and how far apart the two and the squares are.
SQUARES, RINGLEADER, SQUARE = ((93, 814, 8), (93, 819, 7), (103, 826, 4)), 93, 5
FIRST_FLAME, FIRST_FIRE, ANGLES = 0x18, 6, 8  # The GBA's frame, and the animation of the first angle, after two more like it.
BALL_PLACES = (0x086FBF0C, 0x086FBF16)  # Where the animation of its bullet waits, for a step each.


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("masknell: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == 255).all(axis=2)
    codes = japanese.codes_of(image, art)
    soldier_deaths.JOIN_GAP = 0

    def alone(left, top, right, bottom):
        part = codes[top:bottom, left:right]
        ys, xs = np.nonzero(part)
        return part[ys.min():ys.max() + 1, xs.min():xs.max() + 1]

    cels, keys = [], {}

    def add(key, left, top, picture):
        keys[key] = len(cels)
        cels.append((left, top, picture))

    for pose, rows in enumerate(POSES):
        pictures = [codes[b:d, a:c] for top, bottom in rows for a, b, c, d in soldier_deaths.pieces_of(art, top, bottom)]
        if len(pictures) != ROTORS:
            sys.exit(f"masknell: pose {pose} has {len(pictures)} pictures and not {ROTORS}")
        disc = pictures[-1]
        left, top, own = natives.rom_frame(pose * 3 + 2, table=FRAMES)
        share, dx, dy = natives.alike(own != 0, disc != 0)  # All but a pixel or two.
        if share < 0.99:
            sys.exit(f"masknell: the disc of pose {pose} is not the GBA's: {share:.2f}")
        left, top = left + dx, top + dy
        for i, picture in enumerate(pictures):
            share, dx, dy = body_place(disc, picture)
            if share < 0.8:
                sys.exit(f"masknell: pose {pose}, picture {i} has another body: {share:.2f}")
            add(("fly", pose * ROTORS + i), left + dx, top + dy, picture)

    worn = [colors_by_entry(natives.rom_frame(FIRST_FLAME + size, table=FRAMES)[2], alone(*FLAMES[size])) for size in range(2)]
    slots = {}
    for angle in range(ANGLES):
        for size in range(2):
            number = FIRST_FLAME + angle * 2 + size
            left, top, entries = natives.rom_frame(number, table=FRAMES)
            # The small one is drawn a color darker at all the angles but the first, with those of the large one.
            colors = worn[size] if angle == 0 else worn[0]
            picture = np.zeros_like(entries)
            for entry in np.unique(entries[entries != 0]):
                picture[entries == entry] = colors[int(entry)]
            add(("fire", number), left, top, picture)
    for number in range(FIRST_FIRE - 2, FIRST_FIRE + ANGLES):
        for places, shown, length in natives.waits(number, ANIMATIONS):
            for at in places:
                if shown:
                    slots[at] = (length, [keys["fire", shown[0][1]]])
    for i, at in enumerate(BALL_PLACES):
        add(("ball", i), -4, -4, alone(*BALLS[i]))
        slots[at] = (2, [keys["ball", i]])
    add(("red", 0), 0, 0, np.array([[int(codes[y, x + i * SQUARE + of]) for x, y, count in SQUARES for i in range(count)] for of in (0, RINGLEADER)], np.uint16))
    japanese.write(TARGET, cels, slots, {"fly": [keys["fly", i] for i in range(len(POSES) * ROTORS)], "red": [keys["red", 0]]})
    print(f"masknell: {len(cels)} frames, {len(slots)} places in the game's animations")
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels, keys)


def body_place(disc, picture):
    """How far to the right and down of the disc's corner another picture of that pose goes, by the pixels of the body, under the rotor, that are the same."""
    best = (0.0, 0, 0)
    under = disc.shape[0] // 2
    body = disc[under:]
    for dy in range(-3, 4):
        for dx in range(-4, 24):
            there = np.zeros_like(body)
            for y in range(body.shape[0]):
                row = y + under - dy
                if not 0 <= row < picture.shape[0]:
                    continue
                first, last = max(dx, 0), min(dx + picture.shape[1], body.shape[1])
                there[y, first:last] = picture[row, first - dx:last - dx]
            best = max(best, (float(((there == body) & (body != 0)).sum() / max((body != 0).sum(), (there != 0).sum())), dx, dy))
    return best


def colors_by_entry(entries, picture):
    """The sheet's color for each entry of the GBA's, whose shape is the same."""
    if entries.shape != picture.shape or ((entries != 0) != (picture != 0)).any():
        sys.exit(f"masknell: a flame is not the GBA's: {entries.shape} {picture.shape}")
    found = {}
    for entry in np.unique(entries[entries != 0]):
        (color, count), = collections.Counter(picture[entries == entry].tolist()).most_common(1)
        if count != (entries == entry).sum():
            sys.exit(f"masknell: entry {entry & 15} has more than one color in a flame")
        found[int(entry)] = color
    return found


def preview(out, cels, keys):
    wide, high, scale = 100, 76, 2
    sheet = np.zeros((high * 10, wide * 8, 3), np.uint8) + np.array((70, 90, 130), np.uint8)

    def draw(column, line, key):
        left, top, picture = cels[keys[key]]
        for y, x in zip(*np.nonzero(picture)):
            code = int(picture[y, x])
            ty, tx = line * high + 50 + top + y, column * wide + 44 + left + x
            if 0 <= ty < sheet.shape[0] and 0 <= tx < sheet.shape[1]:
                sheet[ty, tx] = ((code & 31) << 3, (code >> 5 & 31) << 3, (code >> 10 & 31) << 3)

    for pose in range(len(POSES)):
        for i in range(ROTORS):
            draw(i, pose, ("fly", pose * ROTORS + i))
        for size in range(2):
            draw(pose, 8 + size, ("fly", pose * ROTORS))
            draw(pose, 8 + size, ("fire", FIRST_FLAME + pose * 2 + size))
    for i in range(2):
        draw(6 + i, 0, ("ball", i))
    Image.fromarray(sheet).resize((sheet.shape[1] * scale, sheet.shape[0] * scale), 0).save(out)


if __name__ == "__main__":
    main()
