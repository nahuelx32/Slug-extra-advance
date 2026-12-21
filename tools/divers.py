"""The diver with a rocket, from the player's sheet, for src/mods/divers.cpp: build/divers.bin.

art/sprites/soldados/soldado buzo.png is Random Rebel Soldier's rip of the arcade's "Rocket Diver", facing left, in rows with their names. Fourteen of its
pictures are frames of the GBA's 20 (0x0869F86C), pixel by pixel in shape, which says where they go from his place, and the rest go by likeness with the
one next to them. The rocket is at 8 angles, where the GBA turns one frame, and lit in four. The splash is a column of water that the GBA does not have.
The colors are the sheet's. Small drops and ripples (frames 0, 3 and 4) are not in it, and stay the game's.

  python -I tools/divers.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese
import natives
import soldier_deaths
import sprite_art

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "soldados", "soldado buzo.png")
TARGET = os.path.join(ROOT, "build", "divers.bin")
FRAMES, ANIMATIONS, FRAME_COUNT = 0x0869F86C, 0x0869CBF8, 20
# The rows: top, bottom, where they end to the right (past it there is a picture of the arcade), how many frames.
ROWS = {"wait": (26, 50, 480, 5), "jump": (72, 130, 480, 3), "throw": (160, 220, 480, 8), "dead": (243, 284, 480, 9), "rocket": (310, 354, 480, 8),
        "lit": (384, 410, 480, 4), "splash": (450, 530, 968, 25)}
SPECKS = 60  # Pixels. Less than these are loose drops between two frames, and are left out.
# The GBA's frame that each picture is.
SAME = {"wait": {0: 2, 2: 1, 4: 2}, "jump": {1: 5, 2: 6}, "throw": {1: 7, 2: 8, 3: 9, 4: 0xA, 6: 0xC}, "dead": {1: 0xE, 3: 0xF, 4: 0x10, 6: 0x11, 8: 0x11},
        "rocket": {6: 0xD}, "lit": {0: 0x12, 1: 0x13}}
# For the others, the one they are placed by. The splash stands on the water.
NEXT_TO = {"wait": {1: 2, 3: 2}, "jump": {0: 1}, "throw": {0: 1, 5: 6, 7: 6}, "dead": {0: 1, 2: 1, 5: 6, 7: 6}}
WATER = 3  # How far under his place the water's line is.
# What each frame of the GBA shows now, by its animation. The last wait of one that does not go round is played again and again by the game while he stays in
# that state, so it has one picture, or two would take turns at each step. Waiting in the water is such a one, two steps long, so it goes by a set.
SHOWN = {4: {5: [("jump", 0), ("jump", 1)], 6: [("jump", 2), ("jump", 2), ("throw", 0)], 7: [("throw", 1)], 8: [("throw", 2)], 9: [("throw", 3)]},
         5: {0xA: [("throw", 4)], 0xB: [("throw", 5), ("throw", 6)], 0xC: [("throw", 7)]}, 6: {9: [("throw", 3)]}}


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("divers: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    solid = image[:, :, 3] >= 128
    # Not the titles' black, which no picture has: the tails of Jumping's p and g reach into the row under it, and one was a line over him as he came out.
    # The rows are cut with them, as they were, and only the pixels are left out.
    codes = japanese.codes_of(image, solid & ~(image[:, :, :3] == 0).all(axis=2))
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(FRAME_COUNT)}
    soldier_deaths.JOIN_GAP = 0
    cels = {}
    for name, (top, bottom, right, count) in ROWS.items():
        art = solid.copy()
        art[:, right:] = False
        boxes = [box for box in soldier_deaths.pieces_of(art, top, bottom) if art[box[1]:box[3], box[0]:box[2]].sum() >= SPECKS]
        if len(boxes) != count:
            print(f"divers: {name} has {len(boxes)} frames and not {count}")
            return
        pictures = [codes[b:d, a:c] for a, b, c, d in boxes]
        for i, number in SAME.get(name, {}).items():
            left, above, entries = rom[number]
            score, dx, dy = natives.alike(entries != 0, pictures[i] != 0)
            if score < 0.95:
                print(f"divers: {name} {i} is not frame {number:X} ({score:.2f})")
                return
            cels[name, i] = (left + dx, above + dy, pictures[i])
        for i, near in NEXT_TO.get(name, {}).items():
            left, above, picture = cels[name, near]
            _, dx, dy = natives.alike(picture != 0, pictures[i] != 0)
            # Sideways by likeness, and up and down by the sheet's row, which keeps his feet.
            cels[name, i] = (left + dx, above + boxes[i][1] - boxes[near][1], pictures[i])
        if name == "wait":
            # The GBA shows only the first here, and has the other two rows higher than the sheet, which would shake him in the water: all by the sheet's row.
            for i in range(1, 5):
                cels[name, i] = (cels[name, i][0], cels[name, 0][1] + boxes[i][1] - boxes[0][1], pictures[i])
        if name == "rocket":
            left, above, picture = cels[name, 6]
            x, y = left + picture.shape[1] / 2, above + picture.shape[0] / 2
            for i, picture in enumerate(pictures):
                turn = np.radians((6 - i) * 45)  # To the left, around his place, as the GBA turns it.
                across, down = x * np.cos(turn) + y * np.sin(turn), y * np.cos(turn) - x * np.sin(turn)
                cels[name, i] = (round(across - picture.shape[1] / 2), round(down - picture.shape[0] / 2), picture)
        if name == "lit":
            for i in (2, 3):  # Their noses together.
                cels[name, i] = (cels[name, 0][0], cels[name, 0][1], pictures[i])
        if name == "splash":
            for i, (a, b, c, d) in enumerate(boxes):
                foot = np.nonzero((pictures[i][-8:] != 0).any(axis=0))[0]
                cels[name, i] = (-int(round((foot[0] + foot[-1]) / 2)), b - boxes[0][3] + WATER, pictures[i])

    keys = list(cels)
    slots = {}
    for number, frames in SHOWN.items():
        for places, shown, length in natives.waits(number, ANIMATIONS):
            if shown[-1][1] not in frames:
                continue
            for at in places:
                slots[at] = (length, [keys.index(key) for key in frames[shown[-1][1]]])
    sets = {"wait": [("wait", i) for i in range(4)], "dead": [("dead", i) for i in range(9)], "rocket": [("rocket", i) for i in range(8)], "lit": [("lit", i) for i in range(4)],
            "splash": [("splash", i) for i in range(25)]}
    japanese.write(TARGET, [cels[key] for key in keys], slots, {name: [keys.index(key) for key in frames] for name, frames in sets.items()})
    print(f"divers: {len(keys)} frames, {len(slots)} places in the game's animations")
    if "--preview" in sys.argv:
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], cels)


if __name__ == "__main__":
    main()
