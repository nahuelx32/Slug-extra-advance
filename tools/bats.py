"""The bats of Mission 3, from the player's sheet, for src/mods/bats.cpp: build/bats.bin.

art/sprites/murcielago nuevas.png has three rows: FLYING, 12 frames, of which every other one is one of the GBA's six; DEATH, 16 in two rows, a bat that
comes apart; and the GBA's fall, 11. The GBA's 39 frames (0x086A2EC8) are the same shapes with other colors, which gives the places of the sheet's, and
what color of the sheet goes for each entry of their palette, 023: the few that the sheet lacks, of a bat hanging, are the ROM's in those colors. Those
of a burning bat, 0x14 on, stay the game's.

  python -I tools/bats.py [--preview OUT.png]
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
import sprite_art

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "murcielago nuevas.png")
TARGET = os.path.join(ROOT, "build", "bats.bin")
FRAMES, ANIMATIONS, PALETTE = 0x086A2EC8, 0x086A078C, 0x023
FLYING, FALL = (24, 57), (168, 192)  # Rows, top and bottom.
BURST = ((67, 104), (113, 149))
BURST_GAP = 5  # The columns between two of its frames, which were cut to what they hold: no gap inside one is as wide.
BURST_MIDDLE = 95  # The first row's height of the bat's place: its wings as high as those of the first frame flying.
ART_FRAMES = range(0x00, 0x14)  # Those of the GBA that the sheet's, or its colors, take the place of.


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("bats: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = image[:, :, 3] >= 128
    codes = japanese.codes_of(image, art)
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in ART_FRAMES}
    soldier_deaths.JOIN_GAP = 0
    cels, votes = {}, collections.defaultdict(collections.Counter)
    for name, (top, bottom), count in (("fly", FLYING, 12), ("fall", FALL, 11)):
        boxes = soldier_deaths.pieces_of(art, top, bottom)
        if len(boxes) != count:
            print(f"bats: {name} has {len(boxes)} frames and not {count}")
            return
        grounds = {}
        for i, (a, b, c, d) in enumerate(boxes):
            picture = codes[b:d, a:c]
            score, number, dx, dy = max((*natives.alike(rom[n][2] != 0, picture != 0)[:1], n, *natives.alike(rom[n][2] != 0, picture != 0)[1:]) for n in rom)
            if score < 0.85:
                continue
            left, rom_top, entries = rom[number]
            grounds[i] = b - (rom_top + dy)
            cels[name, i] = (left + dx, rom_top + dy, picture)
            if score < 0.99:
                continue
            for y, x in zip(*np.nonzero(picture)):
                if 0 <= y + dy < entries.shape[0] and 0 <= x + dx < entries.shape[1] and entries[y + dy, x + dx]:
                    votes[int(entries[y + dy, x + dx]) & 15][int(picture[y, x])] += 1
        for i, (a, b, c, d) in enumerate(boxes):
            if (name, i) not in cels:
                # Between two of them, which go around: a bat seen from ahead, so its middle on its place.
                near = [grounds[(i + k) % count] for k in (-1, 1) if (i + k) % count in grounds]
                cels[name, i] = (-((c - a) // 2), b - int(round(sum(near) / len(near))), codes[b:d, a:c])
    burst = []
    for top, bottom in BURST:
        columns = np.nonzero(art[top:bottom].any(axis=0))[0]
        for group in np.split(columns, np.nonzero(np.diff(columns) > BURST_GAP)[0] + 1):
            rows = np.nonzero(art[top:bottom, group[0]:group[-1] + 1].any(axis=1))[0]
            y0, y1 = top + int(rows[0]), top + int(rows[-1]) + 1
            picture = codes[y0:y1, group[0]:group[-1] + 1]
            if not burst:
                burst.append((-(picture.shape[1] // 2), y0 - BURST_MIDDLE, picture, y0))
                continue
            left, above, previous, previous_y0 = burst[-1]
            if y0 - previous_y0 > 20:
                dx, dy = sprite_art.best_offset(previous, picture, 12, 12)
            else:
                dy = y0 - previous_y0
                dx = sprite_art.best_row_dx(previous, picture, dy)
            burst.append((left + dx, above + dy, picture, y0))
    if len(burst) != 16:
        print(f"bats: the death has {len(burst)} frames and not 16")
        return
    for i, (left, top, picture, _) in enumerate(burst):
        cels["burst", i] = (left, top, picture)

    recolored = {entry: found.most_common(1)[0][0] for entry, found in votes.items()}
    frames = {n: [("fly", 2 * n), ("fly", 2 * n + 1)] for n in range(6)}
    frames.update({0x06 + i: [("fall", i)] for i in range(11)})
    for n in range(0x11, 0x14):
        left, top, entries = rom[n]
        picture = entries.copy()
        for entry in range(1, 16):
            picture[entries == (0x4000 | entry)] = recolored.get(entry, 0x4000 | entry)
        cels["hang", n] = (left, top, picture)
        frames[n] = [("hang", n)]
    keys = list(cels)
    slots = {}
    for number in range(7):
        for places, shown, length in natives.waits(number, ANIMATIONS):
            for at in places:
                slots[at] = (length, [keys.index(key) for key in frames[shown[-1][1]]])
    japanese.write(TARGET, [cels[key] for key in keys], slots, {"burst": [keys.index(("burst", i)) for i in range(16)]})
    print(f"bats: {len(keys)} frames, {len(slots)} places in the game's animations")
    if "--preview" in sys.argv:
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], cels)


if __name__ == "__main__":
    main()
