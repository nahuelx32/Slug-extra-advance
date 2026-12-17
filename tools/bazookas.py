"""The bazooka soldier, on the ground and on his parachute, from the player's sheet, for src/mods/bazookas.cpp: build/bazookas.bin.

art/sprites/soldados/soldado bazooka.png is Gussprint's rip of the arcade's, a soldier facing left. His uniform and skin are in the colors of the game's
palette for him, 00A, and kept as its entries, so they follow palettes.txt; the steel keeps its own. Nearly all that the GBA has of him (0x0862968C, frames
0x1D to 0x79) is in it, pixel by pixel, which says where each row goes and which picture takes the place of each frame. Over that go the rows that have more
frames. On green: the smoke that his shot ends in, the bazooka thrown as he dies at twelve angles, half a turn, for what the GBA turns by itself, and the
parachute. The frames under 0x1D, of those at a window, are not in it, and stay the game's. Its "extra" is not used, by the player's word.

How one at a window dies is in another: "dying left" of The Mad Soldier's rebel soldier with an RPG-2, art/sprites/soldados/soldado rpg salir del
tanque.png. The GBA has three of its seven frames, the third, the fourth and the last, pixel by pixel.

  python -I tools/bazookas.py [--anchors] [--preview OUT.png]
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
import sprites

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "soldados", "soldado bazooka.png")
TARGET = os.path.join(ROOT, "build", "bazookas.bin")
FRAMES, ANIMATIONS, PALETTE, ANIMATION_COUNT = 0x0862968C, 0x08614A48, 0x00A, 0x7D
BACKS = ((255, 255, 255), (0, 255, 0))
SHADES = ((248, 248, 232), (232, 240, 136), (168, 176, 88), (112, 120, 40), (72, 72, 0), (24, 24, 0), (248, 224, 136), (208, 160, 88), (144, 104, 40), (64, 32, 0))
# The rows: top, bottom, how many frames.
ROWS = {"idle": (3, 49, 6), "run": (51, 95, 11), "halt": (97, 143, 5), "walk": (145, 193, 6), "hop": (195, 239, 8), "aim": (241, 286, 3), "up": (288, 347, 11),
        "level": (349, 393, 3), "down": (395, 447, 9), "duck": (449, 491, 8), "dive": (493, 537, 8), "prone": (539, 566, 6), "rise": (568, 610, 5),
        "climb": (612, 654, 10), "air": (656, 711, 11), "laugh": (713, 760, 6), "chute": (861, 905, 8), "chute2": (907, 951, 1)}
# The frames of the GBA that each picture of these rows is.
SAME = {"idle": {0: 0x25, 1: 0x26, 2: 0x27}, "run": {0: 0x1D, 2: 0x1E, 4: 0x1F, 6: 0x20, 8: 0x21, 10: 0x22}, "halt": {2: 0x23, 4: 0x24}, "walk": {1: 0x51, 3: 0x52, 5: 0x53},
        "hop": {0: 0x28, 2: 0x56, 3: 0x57, 5: 0x58}, "aim": {0: 0x38, 1: 0x39, 2: 0x3A},
        "up": {0: 0x3B, 1: 0x40, 2: 0x3C, 3: 0x41, 4: 0x3D, 5: 0x42, 6: 0x3E, 7: 0x43, 8: 0x3F, 9: 0x44, 10: 0x54}, "level": {0: 0x45, 1: 0x46, 2: 0x47},
        "down": {0: 0x48, 1: 0x4C, 2: 0x49, 3: 0x4D, 4: 0x4A, 5: 0x4E, 6: 0x4B, 7: 0x4F, 8: 0x55}, "duck": {1: 0x29, 3: 0x2A, 4: 0x2B, 5: 0x2C}, "dive": {2: 0x2D, 4: 0x2E, 6: 0x2F},
        "prone": {0: 0x30, 4: 0x32, 5: 0x50}, "rise": {0: 0x31}, "climb": {3: 0x34, 5: 0x35, 7: 0x36, 8: 0x37},
        "air": {0: 0x59, 1: 0x5E, 2: 0x5A, 3: 0x5F, 4: 0x5B, 5: 0x60, 6: 0x5C, 7: 0x61, 8: 0x5D, 9: 0x62, 10: 0x79}, "chute": {0: 0x63, 1: 0x64, 2: 0x65, 3: 0x66, 4: 0x67}}
CLIMB_RIGHT = 14  # He comes out from behind something that ends there.
BAZOOKA_ROWS = (826, 861), (814, 861)  # The first two have his shots over them.
BAZOOKA = ((2, 44), (45, 89), (91, 130), (132, 166), (168, 197), (199, 221), (223, 240), (242, 262), (264, 290), (292, 325), (327, 366), (368, 410))
BAZOOKA_AT = ((-21, -8), (-20, -11), (-18, -15), (-15, -18), (-13, -21), (-10, -22), (-8, -21), (-8, -20), (-10, -18), (-14, -15), (-17, -13), (-19, -10))
# The window's: left, right, and where each goes. The GBA's 0x18, 0x19 and 0x1A are 2, 3 and 6, and the others go by the row and by their likeness.
WINDOW_SHEET = os.path.join(ROOT, "art", "sprites", "soldados", "soldado rpg salir del tanque.png")
WINDOW_ROWS = (162, 200, 198)  # The last, for the first three, which have a title under them.
WINDOW = ((2, 33, -20, -21), (35, 66, -16, -22), (67, 99, -15, -19), (102, 127, -13, -14), (129, 151, -10, -14), (154, 176, -10, -15), (179, 202, -11, -15))
# The parachute coming down, in cells, with the frames of the GBA they are.
FOLDS = {"fold": ((952, 1017), ((3, 58), (61, 115), (118, 174), (177, 232), (235, 288), (291, 345), (348, 404), (407, 468))),
         "fly": ((1017, 1047), ((3, 54), (57, 101), (104, 140), (143, 176), (179, 201), (204, 229), (232, 252), (255, 273), (276, 292)))}
FOLD_FIRST = {"fold": 0x68, "fly": 0x70}
SMOKE = ((763, 799), ((3, 30), (33, 56), (59, 80), (83, 106), (109, 133), (136, 164), (167, 195), (198, 230), (233, 267), (270, 304), (307, 342), (345, 379), (382, 418), (421, 451), (454, 486)))
SMOKE_LAST = ((799, 826), (2, 34))

# Where he aims with the frame by the angle: on the parachute, up and down.
AIMS = (("aimair", 0x26, 0x08613F4A), ("aimup", 0x5C, 0x0861460B), ("aimdown", 0x5D, 0x08614699))

r = japanese.r
CHUTE = r("chute", 0, 7) + [("chute2", 0)]
CHUTE_OPEN = CHUTE[4:] + CHUTE[:4]
LISTS = {
    0x00: r("idle", 0, 5), 0x01: r("idle", 0, 5), 0x02: [r("run", 0, 1), r("run", 2, 3), r("run", 4, 5), r("run", 6, 7), r("run", 8, 9), r("run", 10, 10) + r("halt", 0, 0)],
    0x03: [r("halt", 1, 2), r("halt", 3, 4), r("idle", 1, 1)], 0x04: [r("idle", 0, 0), [("walk", 0), ("walk", 5)], r("walk", 4, 3), r("walk", 2, 1)],
    0x05: [r("idle", 0, 0), r("walk", 1, 2), r("walk", 3, 4), [("walk", 5), ("walk", 0)]],
    0x09: [r("duck", 3, 2), r("duck", 1, 0) + r("aim", 0, 0), r("aim", 1, 1), r("aim", 2, 2) + r("up", 0, 0)], 0x0B: [r("hop", 0, 0), r("hop", 1, 1)],
    0x0C: [r("hop", 2, 2), r("hop", 3, 4), r("hop", 5, 5), r("hop", 4, 3)], 0x0D: [r("hop", 6, 7)],
    0x12: [r("climb", 0, 2), r("climb", 3, 4), r("climb", 5, 6), r("climb", 7, 7), r("climb", 8, 8)],
    0x33: CHUTE, 0x34: CHUTE, 0x38: [r("dive", 0, 1), r("dive", 2, 2), r("dive", 3, 4), r("dive", 5, 6), r("dive", 7, 7) + r("prone", 0, 0)], 0x39: [r("prone", 1, 2)],
    0x3A: [r("prone", 3, 4), r("prone", 5, 5), r("prone", 4, 3)], 0x3B: [r("rise", 0, 0), r("rise", 1, 1), r("rise", 1, 1), r("rise", 2, 2), r("rise", 3, 3), r("rise", 4, 4)],
    0x35: [r("chute", 0, 0) + r("fold", 0, 0)] + [r("fold", i, i) for i in range(1, 7)] + [r("fold", 7, 7) + r("fly", 0, 0), r("fly", 1, 2), r("fly", 3, 4), r("fly", 5, 6), r("fly", 7, 8)],
}


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("bazookas: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~np.any([(image[:, :, :3] == back).all(axis=2) for back in BACKS], axis=0)
    codes = japanese.codes_of(image, art)
    for entry, shade in enumerate(SHADES, 1):
        codes[:760][art[:760] & (image[:760, :, :3] == shade).all(axis=2)] = 0x4000 | entry
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(0x1D, 0x7A)}
    soldier_deaths.JOIN_GAP = 0
    cels, taken = {}, {}

    def cell(rows, left, right):
        ys, xs = np.nonzero(art[rows[0]:rows[1], left:right])
        y0, y1, x0, x1 = rows[0] + int(ys.min()), rows[0] + int(ys.max()) + 1, left + int(xs.min()), left + int(xs.max()) + 1
        return y0, codes[y0:y1, x0:x1]

    for name, (top, bottom, count) in ROWS.items():
        boxes = soldier_deaths.pieces_of(art, top, bottom)
        if len(boxes) != count:
            sys.exit(f"bazookas: {name} has {len(boxes)} frames and not {count}: {boxes}")
        pictures = [codes[b:d, a:c] for a, b, c, d in boxes]
        natives.place_row(cels, name, boxes, pictures, {n: rom[n] for n in SAME.get(name, {}).values()} or rom)
        for i, n in SAME.get(name, {}).items():
            taken[n] = (name, i)
    for i in range(len(BAZOOKA_AT)):
        picture = cell(BAZOOKA_ROWS[0 if i < 2 else 1], *BAZOOKA[i])[1]
        x, y = BAZOOKA_AT[i]
        cels["tube", (24 - i) % 24] = (x, y, picture)
        cels["tube", 12 - i] = (-(x + picture.shape[1]), -(y + picture.shape[0]), picture[::-1, ::-1])
    for name, (rows, cells) in FOLDS.items():
        for i, (left, right) in enumerate(cells):
            n = FOLD_FIRST[name] + i
            picture = cell(rows, left, right)[1]
            score, dx, dy = natives.alike(rom[n][2] != 0, picture != 0)
            if score < 0.75:
                sys.exit(f"bazookas: {name} {i} is not {n:X}: {score}")
            cels[name, i] = (rom[n][0] + dx, rom[n][1] + dy, picture)
            taken[n] = (name, i)
    for i, where in enumerate([(SMOKE[0], c) for c in SMOKE[1]] + [(SMOKE_LAST[0], SMOKE_LAST[1])]):
        picture = cell(where[0], *where[1])[1]
        cels["smoke", i] = (-(picture.shape[1] // 2), -(picture.shape[0] // 2), picture)
    if os.path.exists(WINDOW_SHEET):
        other = np.array(Image.open(WINDOW_SHEET).convert("RGBA"))
        solid = other[:, :, 3] >= 128
        its = japanese.codes_of(other, solid)
        for entry, shade in enumerate(SHADES, 1):
            its[solid & (other[:, :, :3] == shade).all(axis=2)] = 0x4000 | entry
        for i, (left, right, x, y) in enumerate(WINDOW):
            top, bottom = WINDOW_ROWS[0], WINDOW_ROWS[2 if i < 3 else 1]
            ys, xs = np.nonzero(solid[top:bottom, left:right])
            cels["hangs", i] = (x, y, its[top + ys.min():top + ys.max() + 1, left + xs.min():left + xs.max() + 1])
    for i in (0, 1, 2, 4, 6):
        left, top, picture = cels["climb", i]
        cels["climb", i] = (CLIMB_RIGHT - picture.shape[1], top, picture)

    used, index, slots = [], {}, {}

    def cel(key):
        if key not in index:
            index[key] = len(used)
            used.append(cels[key])
        return index[key]

    missing = set()
    for number in range(ANIMATION_COUNT):
        shown = natives.waits(number, ANIMATIONS)
        frames = LISTS.get(number)
        if frames and isinstance(frames[0], list) and len(frames) != len(shown):
            sys.exit(f"bazookas: animation {number:X} shows {len(shown)} frames, and has {len(frames)} lists")
        total, passed = sum(length for _, _, length in shown), 0
        for k, (places, drawn, length) in enumerate(shown):
            if not drawn or length == 0:
                continue
            frame = drawn[0][1]  # Its offset and flip are the game's, which gives the place.
            if frames:
                keys = frames[k] if isinstance(frames[0], list) else [frames[(passed + j) * len(frames) // total] for j in range(length)]
            elif frame in taken:
                # An open parachute that goes on swinging, after it opens, goes all the way around.
                keys = [taken[frame]]
                if number in (0x37, 0x79, 0x7A) and k >= 16:
                    keys = [CHUTE_OPEN[((k - 16) * length + j) * len(CHUTE) // (8 * length)] for j in range(length)]
            else:
                missing.add(frame)
                continue
            passed += length
            for at in places:
                slots[at] = (length, [cel(key) for key in keys])
    # Aiming, the frame goes by the angle: 09, a word of the game's, how many, and so many frames as 01 has them.
    rom_bytes = sprites.ROM
    aims = {}
    for name, number, at in AIMS:
        p = at - sprites.BASE
        if rom_bytes[p] != 9 or sprites.u32(ANIMATIONS + number * 4) not in (at, at - 4):
            sys.exit(f"bazookas: no aim at {at:X}")
        aims[name] = [taken[int.from_bytes(rom_bytes[p + 5 + i * 8:p + 7 + i * 8], "big")] for i in range(rom_bytes[p + 2])]
    sets = {**aims, "tube": r("tube", 0, 23), "smoke": r("smoke", 0, 15), "laugh": r("laugh", 0, 5), "duck": [("duck", i) for i in (3, 4, 5, 6)]}
    if ("hangs", 0) in cels:
        sets["hangs"] = r("hangs", 0, len(WINDOW) - 1)
    japanese.write(TARGET, used, slots, {name: [cel(key) for key in keys] for name, keys in sets.items()})
    print(f"bazookas: {len(used)} frames, {len(slots)} places in the game's animations")
    if "--anchors" in sys.argv:
        print("with no picture:", " ".join(f"{n:X}" for n in sorted(missing)))
    if "--preview" in sys.argv:
        colors = sprite_art.palette_with_changes(PALETTE)
        painted = {}
        for key, (left, top, picture) in cels.items():
            picture = picture.copy()
            for entry in range(1, 16):
                picture[picture == (0x4000 | entry)] = sprite_art.color_code(tuple(int(v) for v in colors[entry][:3]))
            painted[key] = (left, top, picture)
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], painted)


if __name__ == "__main__":
    main()
