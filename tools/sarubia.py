"""The Sarubia, the tall tank with a cannon, from the player's sheet, for src/mods/sarubia.cpp: build/sarubia.bin.

art/sprites/vehiculos/sarubia.png is Gussprint's rip of the arcade's, looking left, on white, and what it fires on green. The GBA's frames are among them,
shape by shape: here it has all the others too, as it starts and stops, loads, fires, turns, is shaken and breaks, with the smoke of its cannon.

- The GBA's frames say where theirs go. The rest stand on the same ground, and sideways where their tracks fall on those of a frame that has its place.
- It turns in eleven, the last four looking the other way, which the GBA draws with its own in a mirror: those are kept mirrored, to come out as they are.
- The ball it fires is the GBA's, frame by frame. Its casing is turned by the GBA, and here drawn at sixteen angles.

The colors are the GBA's palette for it, 018, as palettes.txt has it, where the sheet's are those, and the sheet's own for the rest and what it fires.

Not used: the pieces it breaks in, and the two halves it ends in apart, which this game never shows.

  python -I tools/sarubia.py [--check] [--preview OUT.png]
"""
import math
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
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "sarubia.png")
TARGET = os.path.join(ROOT, "build", "sarubia.bin")
FRAMES, ANIMATIONS, PALETTE = 0x0867413C, 0x08664DBC, 0x018
WHITE, GREEN = (255, 255, 255), (0, 248, 0)
# Each thing's rows: top, bottom, where its titles start, and how many frames.
ROWS = {"idle": ((3, 99, 152, 2),), "drive": ((102, 198, 453, 6),), "start": ((201, 297, 461, 6),), "stop": ((300, 395, 452, 6),), "turn": ((409, 505, 488, 7), (508, 604, 289, 4)),
        "load": ((606, 708, 463, 6), (711, 809, 78, 1)), "fire": ((810, 909, 462, 6), (912, 1008, 450, 6)), "hurt": ((1011, 1111, 467, 6), (1114, 1206, 78, 1)), "wreck": ((1207, 1297, 510, 6),),
        "hot": ((1608, 1626, 535, 8),), "ball": ((1627, 1645, 535, 27),), "case": ((1644, 1664, 535, 16),)}
# The frames that are the GBA's, and so say where they go.
SAME = {("idle", 0): 3, ("idle", 1): 4, ("drive", 1): 0, ("drive", 2): 3, ("drive", 3): 1, ("drive", 5): 2, ("turn", 2): 0x33, ("turn", 4): 0x34, ("turn", 5): 0x35, ("load", 1): 5, ("load", 2): 6, ("load", 3): 7,
        ("load", 4): 8, ("load", 5): 9, ("load", 6): 0xA, ("fire", 0): 0xB, ("fire", 2): 0xD, ("fire", 3): 0xC, ("fire", 4): 0xB, ("fire", 8): 3, ("fire", 11): 3, ("wreck", 3): 0xE}
TURN_LEFTS = (-40, -39, -37, -36, -34, -28, -32, -36, -37, -39, -40)  # It turns around its middle, which the GBA's three of them and the standing one say.
MIRRORED = 7  # From this one on it looks the other way.
TRACKS = 22  # Rows of them.
# The smoke of its cannon: boxes of its three flashes, the rows of the rest, and where each goes, by the nine that the GBA has of them in a mirror.
FLASHES, SMOKES = ((2, 1529, 39, 1567), (40, 1529, 80, 1567)), ((1526, 1566, 81), (1567, 1607, 0))
BLASTS, BLAST_SIZE = {0: 0x08459E88, 1: 0x0845A090, 2: 0x0845A498, 4: 0x0845ACA8, 6: 0x0845B8B8, 8: 0x0845C8C8, 10: 0x0845D8D8, 12: 0x0845E8E8, 14: 0x0845F4F8}, 16
CASE, CASE_IS = 0x36, 12  # Its casing's frame, and which of the sixteen it is. They turn to the right, and the GBA to the left.
# What each wait of the GBA's animations shows. Going ahead it has the sheet's from the last to the first.
WAITS = {0x0: [("idle", (0,)), ("idle", (1,))], 0x2: [("drive", (5, 4)), ("drive", (3, 2)), ("drive", (1, 0))], 0x3: [("drive", (1, 2)), ("drive", (3, 4)), ("drive", (5, 0))],
         0x4: [("load", (0, 1))] + [("load", (i,)) for i in range(2, 7)] + [("fire", (0,)), ("fire", (3,)), ("fire", (2,)), ("fire", (3,)), ("fire", (4,))],
         0x5: [("turn", i) for i in ((0, 1), (2, 3), (4, 5, 6), (7, 8), (9, 10))], 0xA: [("hot", (i,)) for i in range(8)], 0xB: [("ball", (i,)) for i in range(1, 6)], 0xC: [("ball", (i,)) for i in range(6, 27)]}


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("sarubia: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == WHITE).all(axis=2) & ~(image[:, :, :3] == GREEN).all(axis=2)
    own = japanese.codes_of(image, art)
    codes = own.copy()
    for entry, color in list(enumerate(sprite_art.palette_with_changes(PALETTE)))[1:]:
        codes[own == sprite_art.color_code(tuple(int(v) for v in color[:3]))] = 0x4000 | entry
    soldier_deaths.JOIN_GAP = 0
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(0x37)}

    def row(top, bottom, right, left=0):
        here = art.copy()
        here[:, right:] = False
        here[:, :left] = False
        return soldier_deaths.pieces_of(here, top, bottom)

    pictures = {}
    for name, rows in ROWS.items():
        boxes = [box for top, bottom, right, _ in rows for box in row(top, bottom, right)]
        if len(boxes) != sum(count for *_, count in rows):
            sys.exit(f"sarubia: {name} has {len(boxes)} frames: {boxes}")
        source = own if name in ("hot", "ball", "case") else codes
        for i, (a, b, c, d) in enumerate(boxes):
            pictures[name, i] = source[b:d, a:c]

    cels = {}
    for key, number in SAME.items():
        left, top, entries = rom[number]
        share, dx, dy = natives.alike(entries != 0, pictures[key] != 0)
        if share < 0.95:
            sys.exit(f"sarubia: {key} is not the GBA's {number:X}: {share:.2f}")
        cels[key] = (left + dx, top + dy, pictures[key])
    known = [cels["idle", 0], cels["drive", 1], cels["drive", 3], cels["load", 1], cels["wreck", 3]]
    for (name, i), picture in pictures.items():
        if (name, i) in cels or name in ("hot", "ball", "case"):
            continue
        if name == "turn":
            mirrored = i >= MIRRORED
            cels[name, i] = (TURN_LEFTS[i], -picture.shape[0], picture[:, ::-1] if mirrored else picture)
            continue
        share, left = max(on_its_tracks(one, picture) for one in (known if name == "wreck" else known[:-1]))
        if share < 0.4:  # Bent as they are there, their shape says more.
            share, left = max(on_its_tracks(one, picture, True) for one in (known if name == "wreck" else known[:-1]))
            if share < 0.88:
                sys.exit(f"sarubia: {name} {i} has no place: {share:.2f}")
        cels[name, i] = (left, -picture.shape[0], picture)

    for name, first in (("hot", 0x11), ("ball", 0x18)):
        for i in range(8 if name == "hot" else 27):
            left, top, entries = rom[first + i]
            share, dx, dy = natives.alike(entries != 0, pictures[name, i] != 0)
            if share < 0.97:
                sys.exit(f"sarubia: {name} {i} is not the GBA's {first + i:X}: {share:.2f}")
            cels[name, i] = (left + dx, top + dy, pictures[name, i])
    left, top, entries = rom[CASE]
    middle = (left + entries.shape[1] / 2, top + entries.shape[0] / 2)  # From what it turns around.
    for i in range(16):
        turn, picture = (CASE_IS - i) * math.tau / 16, pictures["case", i]
        x, y = middle[0] * math.cos(turn) + middle[1] * math.sin(turn), middle[1] * math.cos(turn) - middle[0] * math.sin(turn)
        cels["case", i] = (round(x - picture.shape[1] / 2), round(y - picture.shape[0] / 2), picture)

    blast = []
    for a, b, c, d in FLASHES:
        part = own[b:d, a:c]
        ys, xs = np.nonzero(part)
        blast.append(part[ys.min():ys.max() + 1, xs.min():xs.max() + 1])
    blast += [own[b:d, a:c] for top, bottom, left in SMOKES for a, b, c, d in row(top, bottom, image.shape[1], left)]
    if len(blast) != BLAST_SIZE:
        sys.exit(f"sarubia: the smoke has {len(blast)} frames and not {BLAST_SIZE}")
    middles = {}
    for i, frame in BLASTS.items():
        left, top, entries = natives_frame(frame)
        middles[i] = (-(left + entries.shape[1] / 2), top + entries.shape[0] / 2)
    for i, picture in enumerate(blast):
        if i not in middles:  # Between two of them, or after the last.
            near = [middles[max(k for k in BLASTS if k < i)]] + [middles[k] for k in sorted(BLASTS) if k > i][:1]
            middles[i] = tuple(sum(v) / len(near) for v in zip(*near))
        x, y = middles[i]
        cels["blast", i] = (round(x - picture.shape[1] / 2), round(y - picture.shape[0] / 2), picture)

    keys = list(cels)
    slots = {}
    for number, shown in WAITS.items():
        for (places, _, length), (name, frames) in zip(natives.waits(number, ANIMATIONS), shown, strict=True):
            for at in places:
                slots[at] = (length, [keys.index((name, i)) for i in frames])
    sets = {name: [keys.index((name, i)) for i in range(sum(1 for key in keys if key[0] == name))] for name in ("idle", "start", "stop", "fire", "hurt", "wreck", "case", "blast")}
    japanese.write(TARGET, [cels[key] for key in keys], slots, sets)
    print(f"sarubia: {len(keys)} frames, {len(slots)} places in the game's animations")
    if "--check" in sys.argv:
        for name in ("start", "stop", "drive", "load", "fire", "hurt", "wreck", "blast"):
            print(f"  {name}:", " ".join(f"{cels[name, i][0]},{cels[name, i][1]}" for i in range(len(sets.get(name, ())) or sum(1 for key in keys if key[0] == name))))
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels)


def natives_frame(address):
    """natives.rom_frame, by the frame's own address."""
    import items_export
    import sprites
    entries = np.array(sprites.draw_frame(address, [(0, 0, 0, 0)] + [(i, i, i, 255) for i in range(1, 16)]))[:, :, 3] > 0
    left, top = items_export.frame_box(address)
    ys, xs = np.nonzero(entries)
    return left + int(xs.min()), top + int(ys.min()), entries[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def on_its_tracks(one, picture, by_shape=False):
    """How much of its tracks is the same as another's, pixel by pixel or by their shape, with both on the ground, and its left then."""
    left, top, other = one
    a, b = other[-top - TRACKS:-top], picture[-TRACKS:]
    if by_shape:
        a, b = (a != 0).astype(np.uint16), (b != 0).astype(np.uint16)
    best = (0.0, 0)
    for dx in range(-9, 10):
        there = np.zeros((TRACKS, a.shape[1] + 24), a.dtype)
        here = there.copy()
        here[:, 12:12 + a.shape[1]] = a
        first, last = 12 + dx, min(12 + dx + b.shape[1], there.shape[1])
        there[:, first:last] = b[:, :last - first]
        best = max(best, (float(((there == here) & (here != 0)).sum() / max((here != 0).sum(), (there != 0).sum())), left + dx))
    return best


def preview(out, cels):
    colors = sprite_art.palette_with_changes(PALETTE)
    wide, high, scale = 112, 112, 1
    names = ("idle", "drive", "start", "stop", "turn", "load", "fire", "hurt", "wreck", "blast", "case")
    sheet = np.zeros((high * len(names), wide * 16, 3), np.uint8) + np.array((70, 90, 130), np.uint8)
    for line, name in enumerate(names):
        sheet[line * high + 104, :] = (0, 130, 0)
        for i in range(sum(1 for key in cels if key[0] == name)):
            left, top, picture = cels[name, i]
            sheet[line * high + 4:line * high + 108, i * wide + 60] = (110, 130, 170)
            for y, x in zip(*np.nonzero(picture)):
                code = int(picture[y, x])
                rgb = tuple(int(v) for v in colors[code & 15][:3]) if (code & 0xC000) == 0x4000 else ((code & 31) << 3, (code >> 5 & 31) << 3, (code >> 10 & 31) << 3)
                ty, tx = line * high + 104 + top + y, i * wide + 60 + left + x
                if 0 <= ty < sheet.shape[0] and 0 <= tx < sheet.shape[1]:
                    sheet[ty, tx] = rgb
    Image.fromarray(sheet).resize((sheet.shape[1] * scale, sheet.shape[0] * scale), 0).save(out)


if __name__ == "__main__":
    main()
