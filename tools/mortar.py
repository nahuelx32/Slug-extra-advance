"""The mortar soldier, from the player's sheet, for src/mods/mortar.cpp: build/mortar.bin.

art/sprites/soldados/soldado mortar.png, "Rebel mortar", has a soldier facing left in the fifteen colors of the game's palette for him, 014, kept as its
entries, so he follows palettes.txt. The GBA's 21 frames (0x0865054C) are some of its own, pixel by pixel, which says where the rows go. Besides: the shell
at sixteen angles, from up to down by the left, and the tube that is thrown as he dies at eight, half a turn, for what the GBA turns by itself; the ring of
smoke, eight where it has five; and the shell's trail, which the GBA does not have. Those but the tube are in colors of their own.

  python -I tools/mortar.py [--preview OUT.png]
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
SHEET = os.path.join(ROOT, "art", "sprites", "soldados", "soldado mortar.png")
TARGET = os.path.join(ROOT, "build", "mortar.bin")
FRAMES, ANIMATIONS, PALETTE, FRAME_COUNT = 0x0865054C, 0x0864D5EC, 0x014, 0x15
BACK = (153, 217, 234)
SHADES = ((248, 248, 232), (232, 240, 136), (168, 176, 88), (112, 120, 40), (72, 72, 0), (24, 24, 0), (248, 224, 136), (208, 160, 88), (144, 104, 40),
          (64, 32, 0), (224, 232, 224), (160, 160, 144), (120, 112, 88), (80, 72, 32), (56, 40, 0))
# The rows: top, bottom, where they end to the right, how many frames.
ROWS = {"idle": (25, 52, 181, 4), "launch": (68, 111, 620, 14), "turn": (226, 256, 165, 4)}
SHELLS, TUBES, TRAIL = (115, 136, 314, 16), (260, 291, 235, 8), (183, 209, 334, 16)
RING = ((5, 22), (26, 43), (47, 69), (73, 100), (107, 137), (143, 175), (183, 216), (224, 262))  # Loose points, so by cells.
RING_ROWS, RING_GROUND, RING_FLAT = (140, 180), 194, 157  # The row of the soldier's place, and the one under which there is only the ring.
TRAIL_MIDDLE = 203  # The first puff's.

r = japanese.r
LISTS = {
    0x00: [("idle", i) for i in (0, 1, 2, 3, 2, 1)], 0x01: [("idle", i) for i in (0, 1, 2, 3, 2, 1)],
    0x02: [r("launch", 0, 1), r("launch", 2, 3), r("launch", 4, 5), r("launch", 6, 6), r("launch", 7, 7), r("launch", 8, 9), r("launch", 10, 10), r("launch", 11, 11),
           r("launch", 12, 12), r("launch", 13, 13)],
    0x03: [r("turn", 0, 1), r("turn", 2, 3)], 0x04: r("ring", 0, 7), 0x05: r("ring", 0, 7),
}
TUBE_TOPS = (-6, -9, -10, -10, -10, -13, -15, -17)  # Where each goes turned around the soldier's place by the GBA, from 0x60 of 0x100 of a turn on, 0x10 apart.
TUBE_LEFTS = (-13, -14, -13, -10, -6, -9, -10, -10)


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("mortar: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == BACK).all(axis=2)
    own = japanese.codes_of(image, art)
    codes = own.copy()
    for entry, shade in enumerate(SHADES, 1):
        codes[art & (image[:, :, :3] == shade).all(axis=2)] = 0x4000 | entry
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(FRAME_COUNT)}
    soldier_deaths.JOIN_GAP = 0
    cels = {}

    def pieces(name, top, bottom, right, count):
        here = np.zeros_like(art)
        here[top:bottom, :right] = art[top:bottom, :right]
        boxes = soldier_deaths.pieces_of(here, top, bottom)
        if len(boxes) != count:
            sys.exit(f"mortar: {name} has {len(boxes)} frames and not {count}: {boxes}")
        return boxes

    for name, row in ROWS.items():
        boxes = pieces(name, *row)
        natives.place_row(cels, name, boxes, [codes[b:d, a:c] for a, b, c, d in boxes], rom)
    for i, (a, b, c, d) in enumerate(pieces("shell", *SHELLS)):
        cels["shell", i] = (-((c - a) // 2), -((d - b) // 2), own[b:d, a:c])
    for i, (a, b, c, d) in enumerate(pieces("trail", *TRAIL)):
        cels["trail", i] = (-((c - a) // 2), b - TRAIL_MIDDLE, own[b:d, a:c])
    for i, (a, b, c, d) in enumerate(pieces("tube", *TUBES)):
        left, top, picture = TUBE_LEFTS[i], TUBE_TOPS[i], codes[b:d, a:c]
        cels["tube", (i + 6) % 16] = (left, top, picture)
        # The other half of the turn is the same upside down and from behind.
        cels["tube", (i + 14) % 16] = (-(left + picture.shape[1]), -(top + picture.shape[0]), picture[::-1, ::-1])
    top, bottom = RING_ROWS
    for i, (a, b) in enumerate(RING):
        ys, xs = np.nonzero(art[top:bottom, a:b])
        picture = own[top + ys.min():top + ys.max() + 1, a + xs.min():a + xs.max() + 1]
        above = top + int(ys.min()) - RING_GROUND
        flat = np.nonzero(art[RING_FLAT:bottom, a + xs.min():b].any(axis=0))[0]
        half = (int(flat.min()) + int(flat.max())) // 2
        found = [n for n in range(0x0D, 0x12) if natives.alike(rom[n][2] != 0, picture != 0)[0] >= 0.97]
        if found:
            left = rom[found[0]][0] + natives.alike(rom[found[0]][2] != 0, picture != 0)[1]
            middle = left + half
        else:
            left = middle - half  # Around the last one that the GBA has.
        cels["ring", i] = (left, above, picture)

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
            sys.exit(f"mortar: animation {number:X} shows {len(shown)} frames, and has {len(frames)} lists")
        for k, (places, _, length) in enumerate(shown):
            keys = frames[k] if isinstance(frames[0], list) else [frames[(passed + j) * len(frames) // total] for j in range(length)]
            passed += length
            for at in places:
                slots[at] = (length, [cel(key) for key in keys])
    sets = {name: [cel(key) for key in r(name, 0, 15)] for name in ("shell", "tube", "trail")}
    japanese.write(TARGET, used, slots, sets)
    print(f"mortar: {len(used)} frames, {len(slots)} places in the game's animations")
    if "--preview" in sys.argv:
        colors = sprite_art.palette_with_changes(PALETTE)
        painted = {}
        for key, (left, top, picture) in sorted(cels.items()):
            picture = picture.copy()
            for entry in range(1, 16):
                picture[picture == (0x4000 | entry)] = sprite_art.color_code(tuple(int(v) for v in colors[entry][:3]))
            painted[key] = (left, top, picture)
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], painted)


if __name__ == "__main__":
    main()
