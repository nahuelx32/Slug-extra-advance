"""The soldiers with a shield, from the player's sheet, for src/mods/shields.cpp: build/shields.bin.

art/sprites/soldados/soldado escudo.png is Gussprint's rip of the arcade's, a soldier facing left, in the fifteen colors of the game's palette for him, 00D,
so every pixel is kept as its entry and follows palettes.txt. Its back is white, or green and cyan under some frames. The GBA's 48 frames (0x08630F34)
are some of its own, pixel by pixel, which says where each row goes. Three rows it does not have at all: the shield held low with the gun over it, the
shield overhead, and the gun up with the shield behind. Those go by the soldier's feet, which stand still.

  python -I tools/shields.py [--preview OUT.png]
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
SHEET = os.path.join(ROOT, "art", "sprites", "soldados", "soldado escudo.png")
TARGET = os.path.join(ROOT, "build", "shields.bin")
FRAMES, ANIMATIONS, PALETTE, FRAME_COUNT = 0x08630F34, 0x08629C14, 0x00D, 48
BACKS = ((255, 255, 255), (0, 255, 0), (0, 255, 255))
SHADES = ((248, 248, 232), (232, 240, 136), (168, 176, 88), (112, 120, 40), (72, 72, 0), (24, 24, 0), (248, 224, 136), (208, 160, 88), (144, 104, 40),
          (64, 32, 0), (216, 232, 224), (152, 160, 144), (112, 112, 88), (72, 72, 32), (48, 40, 0))
SHEET_WIDTH = 425  # Past it, under row 855, the sheet's own palettes.
# The rows: top, bottom, how many frames.
ROWS = {"idle": (4, 43, 6), "walk": (46, 87, 12), "stop": (90, 128, 4), "back": (131, 169, 6), "jump": (172, 218, 10), "turn": (221, 261, 5),
        "recoil": (264, 303, 4), "shoot": (299, 343, 10), "slash": (379, 427, 9), "slash2": (430, 478, 7), "lower": (481, 525, 9), "lowhit": (526, 569, 4),
        "down": (572, 614, 10), "raise": (664, 710, 9), "hold": (713, 757, 4), "up": (760, 811, 10), "laugh": (814, 855, 6), "shield": (907, 938, 8)}
# Those that are not in the GBA: the middle between his feet stays where the standing soldier's is. With the shield over them in two, by his helmet.
BY_FEET = ("lower", "lowhit", "down", "raise", "hold", "up", "laugh")
FEET_MIDDLE, GREENS = -1, (2, 3, 4, 5)
FEET_HIDDEN = {("lower", 1): -22, ("lower", 2): -24}
# The gun's fire, each in a cell: left, top, right, bottom, and where the first two go, forwards from the GBA's frames 17 and 18.
FLASH = {"flash": [(3, 345, 19, 377, -44, -60)] + [(x, 345, x + 32, 377, -50, -49) for x in (21, 55, 89, 123, 157)],
         "flashdn": [(x, 614, x + 32, 662, 0, 0) for x in (3, 37, 71, 105, 139, 173)], "flashup": [(x, 857, x + 32, 905, 0, 0) for x in (3, 37, 71, 105, 139, 173)]}
FLASH_AHEAD = 10  # Its star's middle from the gun's end, as it is sideways.
STAR = {"flashdn": (15, 20), "flashup": (17, 20)}  # The middle of the star in its cell.

r = japanese.r
GUN = r("shoot", 4, 9)
LISTS = {
    0x01: [r("idle", 0, 1), r("idle", 2, 2), r("idle", 3, 4), r("idle", 5, 5)], 0x02: r("walk", 0, 11), 0x03: r("stop", 0, 3), 0x04: r("back", 0, 5), 0x05: r("back", 0, 5),
    0x06: [r("jump", 0, 1), r("jump", 1, 1), r("jump", 2, 2)], 0x07: [r("jump", 2, 2), r("jump", 3, 4), r("jump", 5, 6), r("jump", 6, 6)],
    0x08: [r("jump", 7, 7), r("jump", 8, 8), r("jump", 9, 9)], 0x09: r("turn", 0, 4), 0x0A: r("recoil", 0, 3), 0x0D: [r("shoot", 0, 1), r("shoot", 2, 3), r("shoot", 4, 4)],
    0x0E: [r("shoot", 5, 5), r("shoot", 6, 6), r("shoot", 7, 9)], 0x0F: [r("shoot", 4, 4), r("shoot", 3, 2), r("shoot", 1, 0)],
    0x10: [r("slash", 0, 1), r("slash", 2, 3), r("slash", 4, 5)], 0x11: [r("slash", 6, 6), r("slash", 7, 7), r("slash", 8, 8), r("slash2", 0, 1), r("slash2", 2, 2)],
    0x12: [r("slash2", 3, 3), r("slash2", 4, 4), r("slash2", 5, 5), r("slash2", 6, 6)],
}
SETS = {"lower": r("lower", 0, 3), "low": r("lower", 4, 8), "lowhit": r("lowhit", 0, 3), "downaim": r("down", 0, 4), "down": r("down", 5, 9), "raise": r("raise", 0, 2), "tilt": r("raise", 0, 0),
        "high": r("raise", 3, 8), "hold": r("hold", 0, 3), "upaim": r("up", 0, 3), "up": r("up", 4, 9), "laugh": r("laugh", 0, 5), "shield": r("shield", 0, 7),
        "jump": r("jump", 0, 9)}


def feet(picture):
    """The middle between his feet, and the lowest row of his uniform."""
    green = np.isin(picture, [0x4000 | entry for entry in GREENS])
    lowest = int(np.nonzero(green.any(axis=1))[0].max())
    columns = np.nonzero(green[max(0, lowest - 3):lowest + 1].any(axis=0))[0]
    return (int(columns.min()) + int(columns.max())) // 2, lowest


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("shields: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = ~np.any([(image[:, :, :3] == back).all(axis=2) for back in BACKS], axis=0)
    art[855:, SHEET_WIDTH:] = False
    codes = japanese.codes_of(image, art)
    for entry, shade in enumerate(SHADES, 1):
        codes[art & (image[:, :, :3] == shade).all(axis=2)] = 0x4000 | entry
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(FRAME_COUNT)}
    soldier_deaths.JOIN_GAP = 0
    cels = {}
    for name, (top, bottom, count) in ROWS.items():
        here = np.zeros_like(art)
        here[top:bottom] = art[top:bottom]
        if name == "recoil":
            here[:, 170:] = False
            here[301:303, :] = art[301:303, :] & (np.arange(art.shape[1]) < 160)
        if name == "shoot":
            here[:305, :172] = False
        boxes = [b for b in soldier_deaths.pieces_of(here, top, bottom) if (b[2] - b[0]) * (b[3] - b[1]) > 100]
        if len(boxes) != count:
            print(f"shields: {name} has {len(boxes)} frames and not {count}: {boxes}")
            return
        pictures = [codes[b:d, a:c] * here[b:d, a:c] for a, b, c, d in boxes]
        if name in BY_FEET:
            under = cels["idle", 0][1] + feet(cels["idle", 0][2])[1]
            for i, picture in enumerate(pictures):
                middle, lowest = feet(picture)
                cels[name, i] = (FEET_HIDDEN.get((name, i), FEET_MIDDLE - middle), under - lowest, picture)
            continue
        natives.place_row(cels, name, boxes, pictures, rom)
    for name, cells in FLASH.items():
        if name != "flash":
            # From where the gun ends: the highest or the lowest dark pixel of the soldier firing that way.
            set_name = "up" if name == "flashup" else "down"
            tip = gun_tip(cels[set_name, 4 if set_name == "up" else 5], set_name)
            star = STAR[name]
            place = (tip[0] - star[0], tip[1] - star[1] + (-FLASH_AHEAD if set_name == "up" else FLASH_AHEAD))
        for i, (a, b, c, d, left, top) in enumerate(cells):
            ys, xs = np.nonzero(art[b:d, a:c])
            if name != "flash":
                left, top = place
                if i == 0:
                    # The first one, a small flame, is not where the rest are in its cell: on the gun's end.
                    left, top = tip[0] - int(xs.min() + xs.max()) // 2, tip[1] - (int(ys.max()) - 2 if set_name == "up" else int(ys.min()) + 2)
            cels[name, i] = (left + int(xs.min()), top + int(ys.min()), codes[b + ys.min():b + ys.max() + 1, a + xs.min():a + xs.max() + 1])
        SETS[name] = r(name, 0, len(cells) - 1)

    used, index, slots = [], {}, {}

    def cel(key):
        if key not in index:
            index[key] = len(used)
            used.append(cels[key])
        return index[key]

    for number, frames in LISTS.items():
        shown = natives.waits(number, ANIMATIONS)
        total, passed = sum(length for _, _, length in shown), 0
        if isinstance(frames[0], list) and len(frames) != len(shown):
            print(f"shields: animation {number:X} shows {len(shown)} frames, and has {len(frames)} lists: {[(len(p), d, l) for p, d, l in shown]}")
            continue
        for k, (places, _, length) in enumerate(shown):
            keys = frames[k] if isinstance(frames[0], list) else [frames[min((passed + j) * len(frames) // total, len(frames) - 1)] for j in range(length)]
            passed += length
            for at in places:
                slots[at] = (length, [cel(key) for key in keys])
    sets = {name: [cel(key) for key in keys] for name, keys in SETS.items()}
    japanese.write(TARGET, used, slots, sets)
    print(f"shields: {len(used)} frames, {len(slots)} places in the game's animations, {len(sets)} sets, "
          f"the gun ends at {gun_tip(cels['up', 4], 'up')} and {gun_tip(cels['down', 5], 'down')}")
    if "--preview" in sys.argv:
        colors = sprite_art.palette_with_changes(PALETTE)
        painted = {}
        for key, (left, top, picture) in cels.items():
            picture = picture.copy()
            for entry in range(1, 16):
                picture[picture == (0x4000 | entry)] = sprite_art.color_code(tuple(int(v) for v in colors[entry][:3]))
            painted[key] = (left, top, picture)
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], painted)


def gun_tip(cel, way):
    left, top, picture = cel
    rows = np.nonzero(picture.any(axis=1))[0]
    if way == "up":
        row = int(rows.min())
    else:
        # The gun hangs under the hand, to the left of the legs.
        steel = np.isin(picture, [0x4000 | entry for entry in (11, 12, 13, 14)])
        steel[:, picture.shape[1] // 2:] = False
        row = int(np.nonzero(steel.any(axis=1))[0].max()) + 1
        return left + int(np.median(np.nonzero(steel[row - 1])[0])), top + row
    return left + int(np.median(np.nonzero(picture[row])[0])), top + row


if __name__ == "__main__":
    main()
