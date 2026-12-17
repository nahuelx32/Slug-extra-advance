"""The soldier who floats on a tube with a bazooka, from the player's sheet, for src/mods/floaters.cpp: build/floaters.bin.

art/sprites/soldados/soldado flotando.png is Grey_Wolf_Leader's rip of the arcade's "Floating Bazooka Rebel Soldier", facing left. The GBA has 34 frames
of him (0x0865F12C), most of them in the sheet with some more of the water, which says where each goes from his place: by the pixels of the same color. Its
colors are those of the GBA's palette for him, 016, as the player has it, so they are kept as its entries and follow palettes.txt, but for two of the
water. The two rows that it calls unused are the GBA's shot aiming ahead, so from them only that shot's frames go in. New are four frames more to go under
the water and come out of it, the blood of his death, the column of water behind it, and the smoke of the shot.

  python -I tools/floaters.py [--preview OUT.png]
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
SHEET = os.path.join(ROOT, "art", "sprites", "soldados", "soldado flotando.png")
TARGET = os.path.join(ROOT, "build", "floaters.bin")
FRAMES, ANIMATIONS, PALETTE, FRAME_COUNT = 0x0865F12C, 0x08659D20, 0x016, 34
# The rows: top, bottom, where they end to the right, how many frames.
ROWS = {"float": (0, 50, 440, 7), "aim": (64, 106, 440, 8), "sink": (136, 180, 440, 11), "die": (200, 250, 335, 7), "die2": (252, 297, 260, 5),
        "splash": (308, 390, 440, 12), "splash2": (396, 474, 440, 12), "splash3": (476, 514, 130, 4), "smoke": (524, 561, 440, 13), "smoke2": (566, 600, 150, 4)}
SPECKS = 14  # Pixels. Less than these are loose drops.
# The GBA's frame that each picture is.
SAME = {"float": {i: i for i in range(7)}, "aim": {0: 7, 5: 0xC, 6: 0xD, 7: 0xE}, "sink": {0: 0xF, 1: 0x10, 2: 0x11, 4: 0x12, 6: 0x13, 8: 0x14, 10: 0x15},
        "die": {i: 0x16 + i for i in range(12)}}
WATER = 8  # How far under his place the column of water stands.
SMOKE_RISES = 44  # From the second row of the smoke to the first, whose last picture is as high as this one's first.
# What each frame of the GBA shows now, by its animation: on the water, firing up, firing ahead, going under and coming out.
SHOWN = {1: {i: [("float", i)] for i in range(4)},
         5: {4: [("float", 4)], 5: [("float", 5)], 6: [("float", 6)]},
         6: {0xC: [("aim", 5)], 0xD: [("aim", 6)], 0xE: [("aim", 7)]},
         7: {0xF: [("sink", 0)], 0x10: [("sink", 1)], 0x11: [("sink", 2), ("sink", 3)], 0x12: [("sink", 4), ("sink", 5)], 0x13: [("sink", 6), ("sink", 7)],
             0x14: [("sink", 8), ("sink", 9)], 0x15: [("sink", 10)]},
         8: {0x15: [("sink", 10), ("sink", 9)], 0x14: [("sink", 8), ("sink", 7)], 0x13: [("sink", 6), ("sink", 5)], 0x12: [("sink", 4)], 0x11: [("sink", 3), ("sink", 2)],
             0x10: [("sink", 1)], 0xF: [("sink", 0)]}}


def codes_of(image, art):
    """Each pixel as the entry of his palette with its color, or that color if it has none."""
    codes = japanese.codes_of(image, art)
    for entry, color in enumerate(sprite_art.palette_with_changes(PALETTE)):
        if entry:
            codes[codes == sprite_art.color_code(tuple(int(v) for v in color[:3]))] = 0x4000 | entry
    return codes


def placed(entries, picture, reach=9):
    """Where a picture goes from a frame of the ROM's corner, by how many pixels have the same color there. How many, of the frame's, and dx, dy."""
    best = (-1, 0, 0)
    height, width = entries.shape
    board = np.zeros((height + 2 * reach + 60, width + 2 * reach + 60), np.uint16)
    board[reach + 30:reach + 30 + height, reach + 30:reach + 30 + width] = entries
    for dy in range(-reach - 21, reach + 1):
        for dx in range(-reach, reach + 1):
            part = board[reach + 30 + dy:reach + 30 + dy + picture.shape[0], reach + 30 + dx:reach + 30 + dx + picture.shape[1]]
            same = int(((part == picture[:part.shape[0], :part.shape[1]]) & (part != 0)).sum())
            best = max(best, (same, dx, dy), key=lambda found: found[0])
    return best[0] / max(1, int((entries != 0).sum())), best[1], best[2]


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("floaters: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGB"))
    solid = ~(image == image[0, 0]).all(axis=2)
    codes = codes_of(image, solid)
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(FRAME_COUNT)}
    soldier_deaths.JOIN_GAP = 1
    rows = {}
    for name, (top, bottom, right, count) in ROWS.items():
        art = solid.copy()
        art[:, right:] = False
        # The white lines between what it names.
        lines = (image[top:bottom] == 255).all(axis=2).sum(axis=0) > (bottom - top) * 3 // 4
        art[:, lines] = False
        boxes = [box for box in soldier_deaths.pieces_of(art, top, bottom) if art[box[1]:box[3], box[0]:box[2]].sum() >= SPECKS]
        if len(boxes) != count:
            print(f"floaters: {name} has {len(boxes)} frames and not {count}: {boxes}")
            return
        row_codes = np.where(art, codes, 0)
        rows[name] = [(box, row_codes[box[1]:box[3], box[0]:box[2]]) for box in boxes]
    rows["die"] += rows.pop("die2")
    splash = [(b - ROWS[name][1], picture) for name in ("splash", "splash2", "splash3") for (_, b, _, _), picture in rows.pop(name)]
    smoke = [((b + d) / 2 - rise, picture) for name, rise in (("smoke", 0), ("smoke2", SMOKE_RISES)) for (_, b, _, d), picture in rows.pop(name)]
    cels = {}
    for name, frames in rows.items():
        for i, number in SAME[name].items():
            left, above, entries = rom[number]
            score, dx, dy = placed(entries, frames[i][1])
            if "--places" in sys.argv:
                print(f"{name} {i} is frame {number:X}: {score:.2f} at {left + dx},{above + dy}, its bottom at {above + dy + frames[i][1].shape[0]}")
            cels[name, i] = (left + dx, above + dy, frames[i][1])
    for i in (3, 5, 7, 9):
        box, picture = rows["sink"][i]
        near = [cels["sink", i + k] for k in (-1, 1)]
        middle = sum(left + other.shape[1] / 2 for left, _, other in near) / 2
        ground = sum(above - rows["sink"][i + k][0][1] for (_, above, _), k in zip(near, (-1, 1))) / 2
        cels["sink", i] = (round(middle - picture.shape[1] / 2), round(box[1] + ground), picture)
    for i, (_, picture) in enumerate(splash):
        foot = np.nonzero((picture[-8:] != 0).any(axis=0))[0]
        cels["splash", i] = (-int(round((foot[0] + foot[-1]) / 2)), WATER - picture.shape[0], picture)
    for i, (middle, picture) in enumerate(smoke):
        cels["smoke", i] = (-(picture.shape[1] // 2), round(middle - smoke[0][0] - picture.shape[0] / 2), picture)

    keys = list(cels)
    slots = {}
    for number, frames in SHOWN.items():
        for places, shown, length in natives.waits(number, ANIMATIONS):
            for at in places:
                slots[at] = (length, [keys.index(key) for key in frames[shown[-1][1]]])
    sets = {"die": 12, "splash": len(splash), "smoke": len(smoke)}
    japanese.write(TARGET, [cels[key] for key in keys], slots, {name: [keys.index((name, i)) for i in range(count)] for name, count in sets.items()})
    print(f"floaters: {len(keys)} frames, {len(slots)} places in the game's animations")
    if "--preview" in sys.argv:
        colors = sprite_art.palette_with_changes(PALETTE)
        drawn = {}
        for key, (left, above, picture) in cels.items():
            picture = picture.copy()
            for entry in range(1, 16):
                picture[picture == (0x4000 | entry)] = sprite_art.color_code(tuple(int(v) for v in colors[entry][:3]))
            drawn[key] = (left, above, picture)
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], drawn)


if __name__ == "__main__":
    main()
