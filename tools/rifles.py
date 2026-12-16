"""The rifle soldier, from the player's sheet, for src/mods/rifles.cpp: build/rifles.bin.

art/sprites/soldados/soldado con rifle.png is Gussprint's rip of the arcade's, a soldier facing left. His uniform and skin are in the colors of the game's
palette for him, 015, and kept as its entries, so they follow palettes.txt. The wood and the steel of the rifle have more shades than the GBA's and keep
their own. The GBA's 62 frames (0x08659A20) are nearly all in it, pixel by pixel, which says where each row goes. The last row, with the rifle overhead, has
none: it goes by his feet. Under it, on green, the rifle that is thrown as he dies, at eight angles, half a turn, for what the GBA turns by itself, and the
fire of the shot, seven frames, twice as large as the four of the GBA.

  python -I tools/rifles.py [--anchors] [--preview OUT.png]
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
SHEET = os.path.join(ROOT, "art", "sprites", "soldados", "soldado con rifle.png")
TARGET = os.path.join(ROOT, "build", "rifles.bin")
FRAMES, ANIMATIONS, PALETTE, FRAME_COUNT = 0x08659A20, 0x08650ACC, 0x015, 0x3E
BACKS = ((255, 255, 255), (0, 248, 0))
SHADES = ((248, 248, 232), (232, 240, 136), (168, 176, 88), (112, 120, 40), (72, 72, 0), (24, 24, 0), (248, 224, 136), (208, 160, 88), (144, 104, 40), (64, 32, 0))
# The rows: top, bottom, how many frames. Where the shell flies over them, with the row it flies in.
ROWS = {"idle": (3, 42, 4), "run": (44, 82, 12), "stop": (84, 123, 2), "leap": (125, 174, 8), "kneel": (175, 210, 8), "turns": (212, 257, 13), "turnlast": (259, 287, 1),
        "shoot": (289, 337, 10), "bolt": (339, 388, 10), "load": (390, 439, 12), "butt": (441, 480, 5), "low": (482, 517, 11), "lowbolt": (519, 558, 8),
        "lowload": (560, 609, 12), "rise": (652, 698, 9), "cover": (700, 747, 8), "sit": (749, 782, 11), "wipe": (784, 818, 4), "cheer": (820, 869, 6)}
EFFECTS = (873, 916)
RIFLE = ((2, 43), (44, 81), (82, 111), (112, 128), (129, 142), (143, 168), (169, 204), (205, 247))
RIFLE_AT = ((-20, -5), (-18, -11), (-14, -16), (-7, -20), (-6, -20), (-13, -18), (-17, -14), (-19, -7))  # Turned by the GBA, 16 of 256 of a turn to the right each.
FIRE = ((247, 272), (273, 308), (309, 348), (348, 370), (370, 389), (390, 409), (410, 436))
FIRE_RIGHT, FIRE_ROW = (-4, 0, 0, -1, -2, -2, 2), 893  # Where each ends, behind the end of the rifle, and the row of the sheet that is on it.

r = japanese.r
LOADING = r("load", 0, 11)
LOWER = r("lowload", 0, 11) + r("lowbolt", 0, 7)
LISTS = {
    0x00: [r("shoot", 0, 0) + r("kneel", 0, 0), r("kneel", 1, 3)], 0x01: [r("shoot", 0, 0) + r("kneel", 0, 0), r("kneel", 1, 3)],
    0x02: [r("kneel", 3, 2), r("kneel", 1, 0), r("shoot", 0, 0)], 0x03: [r("run", 2 * k, 2 * k + 1) for k in range(6)],
    0x04: r("idle", 0, 3), 0x05: r("kneel", 4, 7), 0x06: [r("run", 6, 6), r("run", 7, 8)], 0x07: [r("run", 8, 8)], 0x08: [r("run", 10, 10), r("run", 0, 0)],
    0x09: [r("shoot", 8, 8), r("bolt", 0, 1), r("bolt", 2, 3), r("bolt", 4, 7), r("bolt", 8, 8)],
    0x0A: [r("low", 9, 10), r("lowbolt", 0, 1), r("lowbolt", 2, 3), r("lowbolt", 4, 5), r("lowbolt", 6, 7)],
    0x0D: [r("sit", 8, 8), r("sit", 1, 1), r("sit", 0, 1), r("sit", 2, 2), r("sit", 3, 4), r("sit", 5, 8)],
    0x0E: [r("cover", 5, 5), r("cover", 4, 4), r("cover", 6, 6), r("cover", 7, 7), r("sit", 8, 10), r("wipe", 0, 1), r("wipe", 2, 2), r("wipe", 3, 3), r("sit", 1, 1), r("sit", 0, 1), r("sit", 2, 2),
           r("sit", 3, 4), r("sit", 5, 8)],
    0x0F: [r("shoot", 1, 1), r("shoot", 2, 2), r("shoot", 3, 3), [("shoot", i) for i in (4, 5, 5, 6)], r("shoot", 7, 7), r("shoot", 1, 1)],
    0x10: [[("low", i) for i in (1, 1, 1, 1, 2)], r("low", 3, 3), [("low", i) for i in (4, 5, 5, 6)], r("low", 7, 7), r("low", 1, 1)],
    0x11: [r("cover", 3, 3), r("cover", 2, 2), r("cover", 1, 1)], 0x12: [r("turns", 0, 3), [("turns", i) for i in (4, 5, 6, 6)]],
    0x13: [r("turns", 7, 10), r("turns", 11, 12) + r("turnlast", 0, 0) * 2], 0x14: [r("cover", 5, 6), [("cover", 7), ("cover", 4)]],
    0x15: [r("cover", 1, 1), r("cover", 2, 2), r("cover", 3, 3)], 0x16: [r("leap", i, i) for i in range(8)],
    0x17: [r("butt", 0, 0), r("butt", 1, 1), r("butt", 2, 2), r("butt", 3, 4), r("butt", 2, 2), r("butt", 1, 1), r("butt", 0, 0)],
    0x18: r("fire", 0, 6), 0x19: r("fire", 0, 6), 0x1A: r("fire", 0, 6),
}


def feet(picture):
    """The middle between his feet, from the lowest rows of his uniform."""
    green = np.isin(picture, [0x4000 | entry for entry in (2, 3, 4, 5)])
    lowest = int(np.nonzero(green.any(axis=1))[0].max())
    columns = np.nonzero(green[max(0, lowest - 3):lowest + 1].any(axis=0))[0]
    return (int(columns.min()) + int(columns.max())) // 2, lowest


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("rifles: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~np.any([(image[:, :, :3] == back).all(axis=2) for back in BACKS], axis=0)
    codes = japanese.codes_of(image, art)
    for entry, shade in enumerate(SHADES, 1):
        codes[art & (image[:, :, :3] == shade).all(axis=2)] = 0x4000 | entry
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(FRAME_COUNT) if not 0x36 <= n <= 0x3A}
    soldier_deaths.JOIN_GAP = 0
    cels = {}
    for name, (top, bottom, count) in ROWS.items():
        boxes = soldier_deaths.pieces_of(art, top, bottom)
        if len(boxes) != count:
            sys.exit(f"rifles: {name} has {len(boxes)} frames and not {count}: {boxes}")
        pictures = [codes[b:d, a:c] for a, b, c, d in boxes]
        if name == "cheer":
            middle, under = cels["idle", 0][0] + feet(cels["idle", 0][2])[0], cels["idle", 0][1] + feet(cels["idle", 0][2])[1]
            for i, picture in enumerate(pictures):
                at, lowest = feet(picture)
                cels[name, i] = (middle - at, under - lowest, picture)
            continue
        if name == "turnlast":
            cels[name, 0] = (0, cels["turns", 7][1], pictures[0])
            continue
        natives.place_row(cels, name, boxes, pictures, rom)
    # The second half of a turn, which looks the other way already, is the first one mirrored, and the game turns him as it ends.
    for late, early in ((4, 2), (5, 1), (6, 0), (11, 9), (12, 8), (13, 7)):
        late = ("turnlast", 0) if late == 13 else ("turns", late)
        left, top, first = cels["turns", early]
        picture = cels[late][2]
        score, dx, dy = natives.alike(first[:, ::-1] != 0, picture != 0)
        cels[late] = (-(left + first.shape[1]) + dx, top + dy, picture)
        if "--anchors" in sys.argv:
            print(late, "as", early, "mirrored", round(score, 2), dx, dy)

    def effect(left, right):
        ys, xs = np.nonzero(art[EFFECTS[0]:EFFECTS[1], left:right])
        y0, y1, x0, x1 = EFFECTS[0] + ys.min(), EFFECTS[0] + ys.max() + 1, left + xs.min(), left + xs.max() + 1
        return int(y0), codes[y0:y1, x0:x1]

    for i, ((left, right), (x, y)) in enumerate(zip(RIFLE, RIFLE_AT)):
        picture = effect(left, right)[1]
        cels["rifle", (16 - i) % 16] = (x, y, picture)
        cels["rifle", 8 - i] = (-(x + picture.shape[1]), -(y + picture.shape[0]), picture[::-1, ::-1])
    for i, ((left, right), end) in enumerate(zip(FIRE, FIRE_RIGHT)):
        row, picture = effect(left, right)
        cels["fire", i] = (end - picture.shape[1], row - FIRE_ROW, picture)

    used, index, slots = [], {}, {}

    def cel(key):
        if key not in index:
            index[key] = len(used)
            used.append(cels[key])
        return index[key]

    def spread(number, shown, frames):
        total, passed = sum(length for _, _, length in shown), 0
        for places, _, length in shown:
            keys = [frames[(passed + j) * len(frames) // total] for j in range(length)]
            passed += length
            for at in places:
                slots[at] = (length, [cel(key) for key in keys])

    for number, frames in LISTS.items():
        shown = natives.waits(number, ANIMATIONS)
        if not isinstance(frames[0], list):
            spread(number, shown, frames)
            continue
        if len(frames) != len(shown):
            sys.exit(f"rifles: animation {number:X} shows {len(shown)} frames, and has {len(frames)} lists: {[(d, l) for _, d, l in shown]}")
        for keys, (places, _, length) in zip(frames, shown):
            for at in places:
                slots[at] = (length, [cel(key) for key in keys])
    # Loading: the cartridges and the blow under the rifle up to where the GBA opens the bolt, and from there the bolt.
    for number, first, second, frame in ((0x0B, LOADING, r("bolt", 1, 9), 0x1A), (0x0C, r("lowload", 0, 11), r("lowbolt", 0, 7), 0x1F)):
        shown = natives.waits(number, ANIMATIONS)
        split = max(i for i, (_, drawn, _) in enumerate(shown) if drawn[0][1] == frame)
        spread(number, shown[:split], first)
        spread(number, shown[split:], second)
    sets = {"rifle": r("rifle", 0, 15), "stop": r("stop", 0, 1), "cheer": r("cheer", 0, 5)}
    japanese.write(TARGET, used, slots, {name: [cel(key) for key in keys] for name, keys in sets.items()})
    print(f"rifles: {len(used)} frames, {len(slots)} places in the game's animations")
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
