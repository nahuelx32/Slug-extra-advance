"""The Di-Cokka, the arcade's tank, for src/mods/dicokka.cpp: build/dicokka.bin.

art/sprites/vehiculos/Type 02 ''Di-Cokka''.png, by Gussprint, has the tank, 71 wide and facing left, on white: idle, driving, starting and stopping, turning, getting
ready to fire, firing, shaken by a hit, coming apart and as a wreck whose hatch opens and closes; and on green the glow in its cannon, the flash, the smoke and the shell.
art/sprites/soldados/soldado rpg salir del tanque.png, by The Mad Soldier, has who comes out of the hatch, with an RPG-2 or with nothing.

Where each frame goes, from the middle of the tank, and how long they last, in dicokka.cpp, were measured in the player's clips of the arcade, frame by frame. The one who
comes out keeps the entries of the green soldier's palette, to come in other colors.

  python -I tools/dicokka.py [--preview OUT.png]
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
import soldiers
import sprite_art

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TANK = os.path.join(ROOT, "art", "sprites", "vehiculos", "Type 02 ''Di-Cokka''.png")
CREW = os.path.join(ROOT, "art", "sprites", "soldados", "soldado rpg salir del tanque.png")
TARGET = os.path.join(ROOT, "build", "dicokka.bin")
HALF = 36  # From the tank's left to its middle.
# The tank's rows: top, bottom, where its titles start, and how far each frame's left is from the idle one's.
TANK_ROWS = {
    "idle": (3, 59, 154, (0, 0)), "drive": (61, 118, 450, (0, 0, 0, 0, 0, 0)), "start": (121, 177, 450, (0, 0, 0, 0, 0, 0)), "stop": (180, 236, 453, (-2, -2, -3, -3, -4, -4)),
    "turn": (239, 295, 535, (0, -1, 0, 0, 2, 7, 3)), "turn2": (298, 354, 290, (4, 3, 3, 2)), "prep": (357, 418, 535, (0, 1, 1, 1, 0, 0, 0)),
    "shoot": (421, 481, 300, (0, 1, 2, 3)), "shaken": (484, 543, 535, (0, -1, 0, 0, 0, -1, -1)), "death": (546, 610, 535, (-2, 0, -1, -5, -10, -15)),
    "hatch": (613, 681, 535, (-15, -15, -15, -15, -15)), "hatch2": (684, 739, 535, (-15, -15, -15, -14, -14)), "hatch3": (742, 789, 200, (-15, -15)),
}
SFX = 791  # From here down, on green.
GREEN = (0, 248, 0)
CREW_ROWS = {"out": (17, 52, 327, 7), "fire": (67, 101, 327, 5), "escape": (108, 142, 327, 11), "dyingl": (162, 198, 327, 7), "dyingr": (213, 250, 327, 7),
             "rocket": (374, 389, 327, 13), "front": (409, 425, 327, 7), "back": (440, 457, 327, 8)}
BACK_BLAST = ((4, 14), (17, 32), (36, 60), (64, 88), (93, 120), (125, 154), (160, 189), (199, 213))  # Its columns, as some are loose sparks.
TUBE_TOP, TUBE_BOTTOM = 319, 358  # Its tube with nothing in it, at five angles, by their columns.
TUBES = ((9, 48), (51, 90), (95, 125), (128, 148), (154, 167))


def codes_of(pixels, art):
    codes = np.zeros(art.shape, np.uint16)
    r, g, b = (pixels[..., i].astype(np.uint16) >> 3 for i in range(3))
    codes[art] = (0x8000 | r | g << 5 | b << 10)[art]
    return codes


def boxes_in(art, top, bottom, right):
    here = np.zeros_like(art)
    here[top:bottom, :right] = art[top:bottom, :right]
    soldier_deaths.JOIN_GAP = 0
    return [tuple(int(v) for v in box) for box in soldier_deaths.pieces_of(here, top, bottom)]


def toned(codes, dark, light):
    """The same picture in shades of one color, as the game's things thrown go by turns in gray, blue and orange."""
    solid = (codes & 0x8000) != 0
    shade = sum((codes >> shift & 31).astype(np.float32) for shift in (0, 5, 10)) / 93
    out = np.zeros_like(codes)
    for shift, a, b in zip((0, 5, 10), dark, light):
        out |= (np.clip(a + (b - a) * np.clip(shade * 1.25, 0, 1), 0, 255).astype(np.uint16) >> 3) << shift
    return np.where(solid, out | 0x8000, codes)


def main():
    if not (os.path.exists(TANK) and os.path.exists(CREW)):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("dicokka: no sheets, nothing written")
        return
    tank = np.array(Image.open(TANK).convert("RGB"))
    art = ~(tank == 255).all(axis=2)
    art[SFX:] = False
    codes = codes_of(tank, art)
    cels, sets = {}, {}
    for name, (top, bottom, right, lefts) in TANK_ROWS.items():
        boxes = boxes_in(art, top, bottom, right)
        if len(boxes) != len(lefts):
            sys.exit(f"dicokka: {name} has {len(boxes)} frames and not {len(lefts)}: {boxes}")
        for i, ((a, b, c, d), left) in enumerate(zip(boxes, lefts)):
            cels[name, i] = (left - HALF, -(d - b), codes[b:d, a:c])
        sets[name] = [(name, i) for i in range(len(boxes))]
    sets["turn"] += sets.pop("turn2")
    sets["hatch"] += sets.pop("hatch2") + sets.pop("hatch3")

    # What it fires, each one around its middle but the flash and the smoke, which come out of the cannon: their right side is at its end.
    glow = ~(tank == GREEN).all(axis=2)
    glow[:SFX] = False
    glow[791:812, 400:] = False  # The title.
    light = codes_of(tank, glow)

    def piece(top, bottom, left, right):
        ys, xs = np.nonzero(glow[top:bottom, left:right])
        return left + int(xs.min()), top + int(ys.min()), left + int(xs.max()) + 1, top + int(ys.max()) + 1

    middle = 822
    for i, (left, right) in enumerate(((2, 15), (16, 30), (31, 46), (47, 66), (66, 95), (95, 138), (138, 180), (180, 230), (230, 290), (290, 345))):
        a, b, c, d = piece(792, 848, left, right)
        x = (8, 23, 38, 58, 80, 114, 158, 205, 258, 315)[i]  # Where the cannon's end is in each one.
        cels["charge", i] = (a - x, b - middle, light[b:d, a:c])
    sets["charge"] = [("charge", i) for i in range(10)]
    for i, (left, right) in enumerate(((2, 38), (40, 80), (81, 131))):
        a, b, c, d = piece(846, 892, left, right)
        cels["flash", i] = (a - c + 2, b - 872, light[b:d, a:c])
    sets["flash"] = [("flash", i) for i in range(3)]
    smoke = [(846, 892, *x) for x in ((132, 182), (183, 233), (234, 286), (287, 341), (342, 395), (396, 446), (447, 495))] + [(891, 933, *x) for x in ((2, 51), (53, 96), (97, 137), (138, 180), (181, 215), (217, 246))]
    for i, box in enumerate(smoke):
        a, b, c, d = piece(*box)
        body = light[b:d, a:c]
        # Its ball stays where it is, and what trails behind goes.
        solid = np.nonzero((body != 0).sum(axis=0) > (d - b) * .45)[0] if i < 11 else np.array([0, c - a - 1])
        center = a + int((solid.min() + solid.max()) // 2)
        cels["smoke", i] = (a - center - 24, (b + d) // 2 * -1 + b - i // 3, body)
    sets["smoke"] = [("smoke", i) for i in range(13)]
    for i, (left, right) in enumerate(((251, 298), (300, 347), (349, 396), (398, 446))):
        a, b, c, d = piece(891, 933, left, right)
        cels["shell", i] = (a - (a + 11), b - (b + d) // 2, light[b:d, a:c])
    sets["shell"] = [("shell", i) for i in range(4)]

    # Who comes out of it, by the entries of his palette, and his tube and his rocket in their own colors.
    crew_art, _, crew_codes = soldiers.opened(CREW)
    crew_own = codes_of(np.array(Image.open(CREW).convert("RGB")), crew_art)
    for name, (top, bottom, right, count) in CREW_ROWS.items():
        where = crew_art.copy()
        if name == "escape":  # The end of its title's letters is in the same rows.
            where[:118, :75] = False
        boxes = [(a, top, b, bottom) for a, b in BACK_BLAST] if name == "back" else boxes_in(where, top, bottom, right)
        if len(boxes) != count:
            sys.exit(f"dicokka: {name} has {len(boxes)} frames and not {count}: {boxes}")
        picture = crew_own if name in ("rocket", "front", "back") else crew_codes
        for i, (a, b, c, d) in enumerate(boxes):
            cels[name, i] = [a, d, picture[b:d, a:c]]
        sets[name] = [(name, i) for i in range(count)]
    # Measured in the clip, from the wreck's left, 51 to the left of the tank's middle: the last ones of those who climb out with nothing.
    for i, left in enumerate((33, 34, 34, 39, 36, 34, 35, 36, 36, 37, 38)):
        picture = cels["escape", i][2]
        cels["escape", i] = (left - 51, -picture.shape[0], picture)

    def body_place(key, near):
        """Where a frame goes for its body to be where another one's is: his colors, not the tube's."""
        one, other = cels[key][2], cels[near][2]
        mask = lambda p: (p & 0xC000) == 0x4000
        size = (60, 90)
        best = (-1, 0)
        for shift in range(-40, 41):
            a, b = np.zeros(size, bool), np.zeros(size, bool)
            ma, mb = mask(one), mask(other)
            a[size[0] - ma.shape[0]:, 10:10 + ma.shape[1]] = ma[:, :80]
            left = 10 + shift
            if left < 0 or left + mb.shape[1] > size[1]:
                continue
            b[size[0] - mb.shape[0]:, left:left + mb.shape[1]] = mb
            score = (a & b).sum() / max(1, (a | b).sum())
            best = max(best, (score, shift))
        return cels[near][0] - best[1], best[0]

    for i in range(CREW_ROWS["out"][3]):
        left, score = body_place(("out", i), ("escape", min(i, 4)))
        cels["out", i] = (left, -cels["out", i][2].shape[0], cels["out", i][2])
    for i in range(CREW_ROWS["fire"][3]):
        left, score = body_place(("fire", i), ("out", 6))
        cels["fire", i] = (left, -cels["fire", i][2].shape[0], cels["fire", i][2])
    for name, flip in (("dyingl", False), ("dyingr", True)):
        for i in range(7):
            picture = cels[name, i][2]
            # They hang over the edge, down from where he stood, the way he fell: the first ones start at the hatch.
            cels[name, i] = (-picture.shape[1] // 2 - 1, -picture.shape[0] + (0, 0, 0, 5, 9, 9, 9)[i], picture)
    for i in range(13):
        picture = cels["rocket", i][2]
        cels["rocket", i] = (-9, -picture.shape[0] // 2, picture)
        cels["rocketb", i] = (*cels["rocket", i][:2], toned(picture, (8, 24, 72), (136, 208, 255)))
        cels["rocketo", i] = (*cels["rocket", i][:2], toned(picture, (80, 24, 0), (255, 200, 96)))
    sets["rocketb"], sets["rocketo"] = [("rocketb", i) for i in range(13)], [("rocketo", i) for i in range(13)]
    for i in range(7):
        picture = cels["front", i][2]
        cels["front", i] = (-picture.shape[1] + 8, -picture.shape[0] // 2, picture)
    for i in range(8):
        picture = cels["back", i][2]
        cels["back", i] = (0, -picture.shape[0] // 2, picture)
    # The tube with nothing in it, turned all around as it is thrown away: five angles of a quarter of a turn, and the rest from them.
    quarter = []
    for left, right in TUBES:
        ys, xs = np.nonzero(crew_art[TUBE_TOP:TUBE_BOTTOM, left:right])
        quarter.append(crew_own[TUBE_TOP + ys.min():TUBE_TOP + ys.max() + 1, left + xs.min():left + xs.max() + 1])
    turned = quarter + [np.rot90(p, -1) for p in quarter[1:]]
    turned += [p[::-1, ::-1] for p in turned[1:8]]
    for i, picture in enumerate(turned[:16]):
        cels["tube", i] = (-picture.shape[1] // 2, -picture.shape[0] // 2, picture)
    sets["tube"] = [("tube", i) for i in range(len(turned[:16]))]

    keys = [key for key in cels]
    index = {key: i for i, key in enumerate(keys)}
    japanese.write(TARGET, [cels[key] for key in keys], {}, {name: [index[key] for key in which] for name, which in sets.items()})
    print(f"dicokka: {len(keys)} frames")
    if "--preview" in sys.argv:
        colors = sprite_art.palette_with_changes(0x006)
        painted = {}
        for name, which in sets.items():
            for i, key in enumerate(which):
                left, top, picture = cels[key]
                picture = picture.copy()
                for entry in range(1, 16):
                    picture[picture == (0x4000 | entry)] = sprite_art.color_code(tuple(int(v) for v in colors[entry][:3]))
                painted[name, i] = (left, top, picture)
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], painted)


if __name__ == "__main__":
    main()
