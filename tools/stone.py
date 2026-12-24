"""The stone, a bomb of the arcade that the GBA has not, for src/mods/stone.cpp: build/stone.bin.

art/sprites/piedra.png is it as it is in the player's clip of Metal Slug 3 of 2026-12-23, as no sheet has it: cells of 24 by 24 on green, first the 8
pictures of it turning, a step each, with its middle at 12, 12 of the cell, and under them the 12 of the dust it raises, a step each, with the floor
under the stone at 12, 18. They can be painted over. The capsule is fx.png's, the rock with an S, on its row of capsules.

Sets: "stone" 8, "dust" 13, whose first picture is there twice, as an effect of a step a picture shows its second one first, and "capsule" 1.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import japanese  # noqa: E402  Which puts Pillow and numpy in reach.
import numpy as np  # noqa: E402
from PIL import Image  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "piedra.png")
EFFECTS = os.path.join(ROOT, "art", "sprites", "fx.png")
TARGET = os.path.join(ROOT, "build", "stone.bin")
CELL, STONES, DUSTS, MIDDLE, FLOOR = 24, 8, 12, 12, 18
A_COLUMN_OFF = (2, 5, 6)  # Those of the stone that sit one too far to the right in their cells, measured in the clip.
CAPSULE = (328, 6278, 364, 6302)  # Where to look for it in fx.png: its columns and rows.


def cel(image, box, x, y):
    """The picture in a box of a sheet on green, from the point at x, y of the box."""
    part = image[box[1]:box[3], box[0]:box[2]]
    codes = japanese.codes_of(part, (part[:, :, 3] >= 128) & ~((part[:, :, 1] >= 240) & (part[:, :, 0] <= 8) & (part[:, :, 2] <= 8)))
    ys, xs = np.nonzero(codes)
    if not len(ys):
        sys.exit(f"stone: nothing in {box}")
    a, b, c, d = xs.min(), ys.min(), xs.max() + 1, ys.max() + 1
    return int(a) - x, int(b) - y, codes[b:d, a:c]


def main():
    if not os.path.exists(SHEET) or not os.path.exists(EFFECTS):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("stone: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    stones = [cel(image, (i * CELL, 0, (i + 1) * CELL, CELL), MIDDLE + (i in A_COLUMN_OFF), MIDDLE) for i in range(STONES)]
    dust = [cel(image, (i * CELL, CELL, (i + 1) * CELL, 2 * CELL), MIDDLE, FLOOR) for i in range(DUSTS)]
    left, top, picture = cel(np.array(Image.open(EFFECTS).convert("RGBA")), CAPSULE, 0, 0)
    capsule = (-(picture.shape[1] // 2), -picture.shape[0], picture)
    used = stones + [dust[0]] + dust + [capsule]
    sets = {"stone": list(range(STONES)), "dust": list(range(STONES, STONES + DUSTS + 1)), "capsule": [len(used) - 1]}
    japanese.write(TARGET, used, {}, sets)
    print(f"stone: {len(used)} pictures, the capsule {picture.shape[1]} by {picture.shape[0]}")


if __name__ == "__main__":
    main()
