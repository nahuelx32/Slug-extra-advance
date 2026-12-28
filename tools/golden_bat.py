"""The golden bat, from the player's sheet of the arcade's items, for src/mods/golden_bat.cpp: build/golden_bat.bin.

art/sprites/items y objetos.png has it in one row of 40 pictures: eight flying, then 21 of its fall, of which every other one is one of those that the GBA's bats
fall with, pixel for pixel in gold, and then eleven that nothing of this game asks for. The GBA's frames (0x086A2EC8) give the places of the fall, and those of its flight are by the
face, the darkest gold, on the row that the fall is on.

  python -I tools/golden_bat.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bats
import by_shape
import japanese  # Which puts Pillow and numpy in reach.
import natives
import numpy as np
import soldier_deaths
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "items y objetos.png")
TARGET = os.path.join(ROOT, "build", "golden_bat.bin")
ROW, PICTURES, FLIES = (1258, 1282), 40, 8
FACE = (0xC0, 0x88, 0x40)
# Of the GBA's fall, 06 to 10, which pictures each frame is: the first is that frame, and the rest go between it and the next one.
FALL = {0x06: (8, 9), 0x07: (10, 11), 0x08: (12, 13, 14), 0x09: (15, 16), 0x0A: (17, 18), 0x0B: (19, 20), 0x0C: (21,), 0x0D: (22, 23), 0x0E: (24, 25), 0x0F: (26, 27), 0x10: (28,)}
FLYING, FALLING = (0, 4, 5, 6), (1, 2, 3)  # The bats' animations.


def main():
    if not by_shape.ready(SHEET, TARGET, os.path.abspath(__file__), "golden_bat"):
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = image[:, :, 3] >= 128
    codes = japanese.codes_of(image, art)
    soldier_deaths.JOIN_GAP = 0
    boxes = soldier_deaths.pieces_of(art, *ROW)
    if len(boxes) != PICTURES:
        raise SystemExit(f"golden_bat: {len(boxes)} pictures and not {PICTURES}")
    pictures = [codes[b:d, a:c] for a, b, c, d in boxes]
    cels, grounds = {}, {}
    for number, (first, *_) in FALL.items():
        left, top, shape = natives.rom_frame(number, table=bats.FRAMES)
        score, dx, dy = natives.alike(shape != 0, pictures[first] != 0)
        if score < 0.8:
            raise SystemExit(f"golden_bat: picture {first} is not the bats' frame {number:X}: {score:.2f}")
        cels[first] = (left + dx, top + dy, pictures[first])
        grounds[first] = boxes[first][1] - (top + dy)
    middle = {i: left + pictures[i].shape[1] / 2 for i, (left, _, _) in cels.items()}
    for i in range(max(cels) + 1):
        if i in cels:
            continue
        near = [k for k in (max((k for k in grounds if k < i), default=None), min((k for k in grounds if k > i), default=None)) if k is not None]
        if i < FLIES:
            a, b, c, d = boxes[i]
            face = np.nonzero((image[b:d, a:c, :3] == FACE).all(axis=2) & art[b:d, a:c])[1]
            left = -int(round(float(face.mean())))
        else:
            left = int(round(sum(middle[k] for k in near) / len(near) - pictures[i].shape[1] / 2))
        cels[i] = (left, boxes[i][1] - int(round(sum(grounds[k] for k in near) / len(near))), pictures[i])
    slots = {}
    for number in FLYING:
        shown = natives.waits(number, bats.ANIMATIONS)
        total, passed = sum(length for _, _, length in shown), 0
        for places, _, length in shown:
            for at in places:  # A round of its wings as long as the others', which go through the GBA's frames.
                slots[at] = (length, [(passed + k) * FLIES // total for k in range(length)] if number == FLYING[0] else [0])
            passed += length
    for number in FALLING:
        for places, shown, length in natives.waits(number, bats.ANIMATIONS):
            for at in places:
                if shown[-1][1] in FALL:
                    slots[at] = (length, list(FALL[shown[-1][1]]))
    japanese.write(TARGET, [cels[i] for i in range(len(cels))], slots, {"fly": list(range(FLIES))})
    print(f"golden_bat: {len(cels)} pictures, {len(slots)} places in the game's animations")
    if "--preview" in sys.argv:
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], {("golden", i): cel for i, cel in cels.items()})


if __name__ == "__main__":
    main()
