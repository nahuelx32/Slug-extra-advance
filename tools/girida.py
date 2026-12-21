"""The Girida-O, the green tank, from the player's sheet, for src/mods/girida.cpp: build/girida.bin.

art/sprites/vehiculos/Type 04 Girida-O.png is The Huntress's rip of the arcade's, looking left, on a flat blue, with titles over its rows. The GBA's 24 frames
are among them, shape by shape, and the rest are those between: ten of it driving where the GBA has three, eight of it starting each way where it has two, its
hull sinking as it fires, eighteen of it breaking where it has eight, and its turret rocking back with the shot and shaken by a hit, at each of the five
angles that the GBA turns it through.

- The hull's rows are on a grid, 69 apart, and stand on their bottom: that says where each goes, and the ones that are the GBA's agree with it.
- The turret's are packed side by side. The five that are the GBA's say where they go, and the rest go where they look most like the one before.
- Its ball is the sheet's, cooling from white to red and then dark, and the flash of its cannon the sheet's two discs.

The colors are the GBA's palette for it, 017, as palettes.txt has it: each color of the sheet is the entry that the GBA's own frames have on the same pixels.
What the GBA's frames do not have, as the light on its turret, and what it fires keep the sheet's.

Not used: the rows it has going up and down a hill and coming over one, as this game's never leave flat ground, the turret turning by its front, the second
palette, and what the sheet itself says the arcade does not use.

  python -I tools/girida.py [--check] [--preview OUT.png]
"""
import collections
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import items_export
import japanese
import natives
import sprite_art
import sprites

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "Type 04 Girida-O.png")
TARGET = os.path.join(ROOT, "build", "girida.bin")
FRAMES, ANIMATIONS, PALETTE = 0x08664AA4, 0x0865F33C, 0x017
# The hull's rows: top, bottom and how many. Their cells start at 10 and are 69 apart.
ROWS = {"idle": ((22, 52, 2),), "drive": ((69, 99, 10),), "ahead": ((114, 146, 8),), "back": ((161, 195, 8),), "fire": ((210, 240, 4),), "wreck": ((341, 382, 10), (387, 420, 8))}
CELL, FIRST, HALF = 69, 10, 30
# Frames of the hull that are the GBA's pixel by pixel, to learn the colors from: top, bottom, cell and the GBA's frame.
LEARNT = ((69, 99, 0, 0), (69, 99, 2, 2), (69, 99, 4, 3), (114, 146, 4, 8), (161, 195, 4, 0xA), (341, 382, 0, 0x10), (341, 382, 1, 0x11), (341, 382, 4, 0x13), (341, 382, 8, 0x15), (387, 420, 4, 0x17))
# The frames that are the GBA's: which one each is.
SAME = {("idle", 0): 6, ("drive", 0): 0, ("drive", 1): 1, ("drive", 2): 2, ("drive", 4): 3, ("drive", 6): 4, ("drive", 8): 5, ("ahead", 0): 7, ("ahead", 4): 8, ("back", 0): 9, ("back", 4): 0xA,
        ("wreck", 0): 0x10, ("wreck", 1): 0x11, ("wreck", 2): 0x12, ("wreck", 4): 0x13, ("wreck", 6): 0x14, ("wreck", 8): 0x15, ("wreck", 12): 0x16, ("wreck", 14): 0x17}
# The turret: where its block and the one of it hit are, how many of each a row has, and for each of the angles used, from its side to its back, the GBA's
# frame and which of its row that is.
TURRET, HIT, ANGLES = (8, 438, 245, 752, 4), (245, 438, 430, 752, 3), ((0xB, 0), (0xC, 0), (0xD, 0), (0xE, 0), (0xF, 2))
# The flash's two discs, and the ball's rows: left, top, how far apart, how many, and their size.
FLASHES, FLASH_FRAME = ((429, 2952, 461, 2984), (466, 2952, 498, 2984)), 0x086F5870
BALLS, BALL_SIZE, BALL_FRAME = ((431, 3001, 16, 11), (431, 3017, 16, 8)), 12, 0x086FC220
# What each wait of the GBA's animations shows, for what goes by them: standing, and starting and stopping each way, up and down again.
JOLT = [(2,), (5, 7), (5, 2)]
WAITS = {0x0: [("idle", (0,)), ("idle", (1,))], 0x2: [("ahead", i) for i in JOLT], 0x7: [("ahead", i) for i in JOLT], 0x4: [("back", i) for i in JOLT], 0x5: [("back", i) for i in JOLT]}


def pieces(art, x0, y0, x1, y1):
    """The boxes of what is drawn in a part of the sheet, each thing whole, in rows from the top and from the left in each."""
    part = art[y0:y1, x0:x1]
    seen, found = np.zeros(part.shape, bool), []
    for y, x in zip(*np.nonzero(part)):
        if seen[y, x]:
            continue
        stack, box = [(y, x)], [x, y, x, y]
        seen[y, x] = True
        while stack:
            cy, cx = stack.pop()
            box = [min(box[0], cx), min(box[1], cy), max(box[2], cx), max(box[3], cy)]
            for ny in range(max(cy - 1, 0), min(cy + 2, part.shape[0])):
                for nx in range(max(cx - 1, 0), min(cx + 2, part.shape[1])):
                    if part[ny, nx] and not seen[ny, nx]:
                        seen[ny, nx] = True
                        stack.append((ny, nx))
        if box[3] - box[1] >= 8:  # Not the titles' letters.
            found.append((int(box[0]) + x0, int(box[1]) + y0, int(box[2]) + x0 + 1, int(box[3]) + y0 + 1))
    rows = []
    for box in sorted(found, key=lambda b: b[1]):
        for row in rows:
            if box[1] < row[0][3] - 6 and box[3] > row[0][1] + 6:
                row.append(box)
                break
        else:
            rows.append([box])
    return [sorted(row) for row in rows]


def rom_box(address):
    """A frame by its address: its left and top from where it is drawn, and its shape."""
    entries = np.array(sprites.draw_frame(address, [(0, 0, 0, 0)] + [(i, i, i, 255) for i in range(1, 16)]))[:, :, 3] > 0
    left, top = items_export.frame_box(address)
    ys, xs = np.nonzero(entries)
    return left + int(xs.min()), top + int(ys.min()), entries[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def beside(one, picture, reach_x=8, reach_y=3):
    """Where a picture goes to look most like another that has its place, by the pixels that are the same in both."""
    left, top, other = one
    best = (-1, 0, 0)
    pad = 16
    here = np.zeros((other.shape[0] + pad * 2, other.shape[1] + pad * 2), other.dtype)
    here[pad:pad + other.shape[0], pad:pad + other.shape[1]] = other
    for dy in range(-reach_y, reach_y + 1):
        for dx in range(-reach_x, reach_x + 1):
            there = np.zeros(here.shape, other.dtype)
            y, x = pad + dy, pad + dx
            if y < 0 or x < 0 or y + picture.shape[0] > here.shape[0] or x + picture.shape[1] > here.shape[1]:
                continue
            there[y:y + picture.shape[0], x:x + picture.shape[1]] = picture
            same = int(((there == here) & (here != 0)).sum())
            if same > best[0] or (same == best[0] and abs(dx) + abs(dy) < abs(best[1]) + abs(best[2])):
                best = (same, dx, dy)
    return left + best[1], top + best[2], best[0] / max(1, int((other != 0).sum()))


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("girida: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == image[0, 0, :3]).all(axis=2)
    own = japanese.codes_of(image, art)
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(0x18)}
    cels, notes = {}, []
    # Which entry of the GBA's palette each color of the sheet is, by the frames that both have: each pixel of one on the same pixel of the other.
    votes, learnt = collections.defaultdict(collections.Counter), 0
    for top, bottom, cell, number in LEARNT:
        x0 = FIRST + cell * CELL
        part = own[top:bottom, x0 - 3:x0 + CELL - 6]
        ys, xs = np.nonzero(part)
        picture, (_, _, entries) = part[ys.min():ys.max() + 1, xs.min():xs.max() + 1], rom[number]
        if picture.shape != entries.shape or ((picture != 0) != (entries != 0)).any():
            continue  # A pixel or two redrawn.
        learnt += 1
        for color, entry in zip(picture[picture != 0], entries[picture != 0]):
            votes[int(color)][int(entry)] += 1
    if learnt < 4:
        sys.exit(f"girida: only {learnt} of the GBA's frames are in the sheet pixel by pixel")
    codes = own.copy()
    for color, entries in votes.items():
        entry, count = entries.most_common(1)[0]
        if count < sum(entries.values()):
            sys.exit(f"girida: the sheet's color {color:04X} is entries {dict(entries)} of the GBA's")
        codes[own == color] = 0x4000 | entry
    notes.append(f"colors, from {learnt} frames: " + " ".join(f"{color:04X}={entries.most_common(1)[0][0]}" for color, entries in sorted(votes.items())))

    # The hull, by its grid.
    for name, rows in ROWS.items():
        index = 0
        for top, bottom, count in rows:
            for cell in range(count):
                x0 = FIRST + cell * CELL
                part = codes[top:bottom, x0 - 3:x0 + CELL - 6]
                ys, xs = np.nonzero(part)
                if len(xs) == 0:
                    sys.exit(f"girida: {name} {index} is empty")
                picture = part[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
                cels[name, index] = (int(xs.min()) - 3 - HALF, int(ys.min()) - (bottom - top), picture)
                index += 1
    for key, number in SAME.items():
        left, top, entries = rom[number]
        share, dx, dy = natives.alike(entries != 0, cels[key][2] != 0)
        if share < 0.98 or (left + dx, top + dy) != cels[key][:2]:
            sys.exit(f"girida: {key} is not the GBA's {number:X} where the grid says: {share:.2f} at {left + dx},{top + dy} and not {cels[key][:2]}")

    # The turret, packed: the GBA's five say where theirs go, and the rest go by those.
    guns, hits = pieces(art, *TURRET[:4]), pieces(art, *HIT[:4])
    if [len(row) for row in guns] != [TURRET[4]] * 9 or [len(row) for row in hits] != [HIT[4]] * 9:
        sys.exit(f"girida: the turret has rows of {[len(row) for row in guns]} and {[len(row) for row in hits]}")
    cut = lambda box: codes[box[1]:box[3], box[0]:box[2]]
    for angle, (number, column) in enumerate(ANGLES):
        left, top, entries = rom[number]
        picture = cut(guns[angle][column])
        share, dx, dy = natives.alike(entries != 0, picture != 0)
        if share < 0.97:
            sys.exit(f"girida: the turret at angle {angle} is not the GBA's {number:X}: {share:.2f}")
        cels["gun", angle] = (left + dx, top + dy, picture)
        if column != 0:  # The GBA's is one of it rocking back: as it stands is the row's first, the one its hit frames start from, at that one's height in the row.
            first = guns[angle][0]
            left, top, share = beside((left + dx, top + dy + first[1] - guns[angle][column][1], picture), cut(first), reach_y=0)
            notes.append(f"gun {angle}: {left},{top} {share:.2f}")
            cels["gun", angle] = (left, top, cut(first))
        for i, box in enumerate(hits[angle]):
            left, top, share = beside(cels["gun", angle], cut(box))
            notes.append(f"hit {angle} {i}: {left},{top} {share:.2f}")
            cels["hit", angle * HIT[4] + i] = (left, top, cut(box))
    # As it fires, to its side: up and down as the sheet has them in their row, and sideways by the one before.
    before, row = cels["gun", 0], guns[0]
    for i in range(1, TURRET[4]):
        left, top, share = beside((before[0], before[1] + row[i][1] - row[i - 1][1], before[2]), cut(row[i]), reach_y=0)
        notes.append(f"recoil {i - 1}: {left},{top} {share:.2f}")
        before = cels["recoil", i - 1] = (left, top, cut(row[i]))

    left, top, entries = rom_box(FLASH_FRAME)
    for i, (a, b, c, d) in enumerate(FLASHES):
        picture = own[b:d, a:c]
        cels["flash", i] = (round(left + entries.shape[1] / 2 - picture.shape[1] / 2), round(top + entries.shape[0] / 2 - picture.shape[0] / 2), picture)
    left, top, entries = rom_box(BALL_FRAME)
    middle = (left + entries.shape[1] / 2, top + entries.shape[0] / 2)
    index = 0
    for x0, y0, apart, count in BALLS:
        for i in range(count):
            part = own[y0 - 1:y0 + BALL_SIZE + 1, x0 + i * apart - 1:x0 + i * apart + BALL_SIZE + 1]
            ys, xs = np.nonzero(part)
            picture = part[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
            cels["hot" if y0 == BALLS[0][1] else "cold", i] = (round(middle[0] - picture.shape[1] / 2), round(middle[1] - picture.shape[0] / 2), picture)
            index += 1

    # All of it in one picture, for the editor: the turret behind the hull, as the game draws it to its side.
    whole = np.zeros((72, 96), np.uint16)
    for left, top, picture in (cels["gun", 0], cels["idle", 0]):
        here = whole[top + 70:top + 70 + picture.shape[0], left + 42:left + 42 + picture.shape[1]]
        here[picture != 0] = picture[picture != 0]
    ys, xs = np.nonzero(whole)
    cels["whole", 0] = (int(xs.min()) - 42, int(ys.min()) - 70, whole[ys.min():ys.max() + 1, xs.min():xs.max() + 1])

    keys = list(cels)
    slots = {}
    for number, shown in WAITS.items():
        for (places, _, length), (name, frames) in zip(natives.waits(number, ANIMATIONS), shown, strict=True):
            for at in places:
                slots[at] = (length, [keys.index((name, i)) for i in frames])
    names = ("idle", "drive", "ahead", "back", "fire", "wreck", "gun", "recoil", "hit", "flash", "hot", "cold", "whole")
    sets = {name: [keys.index((name, i)) for i in range(sum(1 for key in keys if key[0] == name))] for name in names}
    japanese.write(TARGET, [cels[key] for key in keys], slots, sets)
    print(f"girida: {len(keys)} frames, {len(slots)} places in the game's animations")
    if "--check" in sys.argv:
        for name in names:
            print(f"  {name}:", " ".join(f"{cels[name, i][0]},{cels[name, i][1]}" for i in range(len(sets[name]))))
        print("  " + "\n  ".join(notes))
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels, names)


def preview(out, cels, names):
    """Each set in a row, each frame on the tank's place, the turret's over the hull as it stands."""
    colors = sprite_art.palette_with_changes(PALETTE)
    wide, high, scale = 80, 80, 2
    most = max(sum(1 for key in cels if key[0] == name) for name in names)
    sheet = np.zeros((high * len(names), wide * most, 3), np.uint8) + np.array((70, 90, 130), np.uint8)

    def put(line, i, cel):
        left, top, picture = cel
        for y, x in zip(*np.nonzero(picture)):
            code = int(picture[y, x])
            rgb = tuple(int(v) for v in colors[code & 15][:3]) if (code & 0xC000) == 0x4000 else ((code & 31) << 3, (code >> 5 & 31) << 3, (code >> 10 & 31) << 3)
            ty, tx = line * high + 68 + top + y, i * wide + 40 + left + x
            if 0 <= ty < sheet.shape[0] and 0 <= tx < sheet.shape[1]:
                sheet[ty, tx] = rgb

    for line, name in enumerate(names):
        sheet[line * high + 68, :] = (0, 130, 0)
        for i in range(sum(1 for key in cels if key[0] == name)):
            sheet[line * high + 4:line * high + 72, i * wide + 40] = (110, 130, 170)
            if name in ("gun", "recoil", "hit"):
                put(line, i, cels[name, i])
                put(line, i, cels["idle", 0])
            else:
                put(line, i, cels[name, i])
    Image.fromarray(sheet).resize((sheet.shape[1] * scale, sheet.shape[0] * scale), 0).save(out)


if __name__ == "__main__":
    main()
