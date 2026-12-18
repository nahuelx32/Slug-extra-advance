"""The Melty Honey, the tank with a blade and a man at its cannon, from the player's sheet, for src/mods/meltyhoney.cpp: build/meltyhoney.bin.

art/sprites/vehiculos/Type 2B Melty Honey.png is Tlamachi's rip of the arcade's, after Gussprint's, looking left, with the tank, its blade and the man in rows of
their own. All the GBA's frames are among them, pixel by pixel in their shape, and the rest are those between: here each wait of the GBA's animations has the
sheet's frames that go in it.

- The GBA's frames say where theirs go. The sheet is on a grid, of 80 for the tank and its blade and 32 for the man, some moved by eights, so that says where the
  ones between go.
- Colors: the tank is in those of Metal Slug, and the player asked for Metal Slug 2's dark ones, the last of the four at the sheet's bottom. Each color of the first
  one is changed for the one in its place there. The man keeps the green soldier's palette, 006, as the game draws him, with palettes.txt.
- The shell is drawn at 17 angles with a short flame and a long one, where the GBA turns two frames. The smoke is the sheet's 16, for the GBA's 9.

Not used: the smoke to one side and the plain shells, which the sheet says the arcade does not use either.

  python -I tools/meltyhoney.py [--check] [--preview OUT.png]
"""
import math
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import items_export
import japanese
import natives
import soldier_deaths
import sprite_art
import sprites

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "Type 2B Melty Honey.png")
TARGET = os.path.join(ROOT, "build", "meltyhoney.bin")
FRAMES, ANIMATIONS, SOLDIER = 0x0868229C, 0x086749AC, 0x006
BACKS = ((112, 146, 190), (145, 191, 247))
# The swatches under the sheet's four tanks: the first one's colors, as it is drawn, and the last one's, Metal Slug 2's dark ones.
DRAWN = "F8F8F8 F0E8C0 C0B890 908860 686038 484018 282008 F0E0B0 C0A878 887040 C0B090 807050 483818 F8D080 D09040".split()
DARK = "F8F8F8 D0D8C8 A0A898 707868 505848 384030 081000 C8C0A0 908060 584828 908870 605840 282008 E8C068 B06810".split()
# Each row: top and bottom, where its first cell's middle is, how far apart they are, and how many. A row of the tank stands on its bottom.
TANK, MAN = (48, 80), (32, 32)
ROWS = {"idle": (39, 80, 2), "start": (171, 216, 3), "start2": (227, 272, 3), "drive": (374, 416, 8), "stop": (509, 552, 4), "aim": (640, 688, 5), "fire": (776, 824, 5), "low": (919, 960, 6), "hurt": (1054, 1096, 4)}
BLADES = {"idle": (88, 152, 2), "start": (285, 349, 3), "drive": (424, 488, 8), "stop": (560, 624, 4), "aim": (695, 760, 5), "fire": (832, 896, 5), "low": (968, 1032, 6), "hurt": (1104, 1168, 4)}
MEN = {"idle": (1380, 1408, 2), "start": (1428, 1456, 3), "drive": (1475, 1504, 4), "stop": (1525, 1552, 3), "load": (1569, 1600, 15), "fire": (1622, 1648, 13), "hurt": (1665, 1696, 4), "stand": (1725, 1760, 3),
       "death": (1778, 1812, 7)}
WRECK = (1184, 1256, 56, 88, 15)
# The blade as it breaks, in boxes of 48 by 64.
BREAKS, BREAK_TOPS = (16, 96, 176, 256, 352, 448, 544, 640, 736, 832), (1264,) * 7 + (1261,) * 3
SMOKE_ROW, SMOKES = (1825, 1869), ((23, 58), (64, 93), (99, 124), (137, 168), (183, 217), (230, 267), (278, 315), (326, 369), (385, 431), (440, 487), (497, 543), (551, 598), (607, 655), (664, 714), (726, 778), (789, 843))
SMOKE_FRAMES = {0: 0x08459E88, 1: 0x0845A090, 2: 0x0845A498, 4: 0x0845ACA8, 6: 0x0845B8B8, 8: 0x0845C8C8, 10: 0x0845D8D8, 12: 0x0845E8E8, 14: 0x0845F4F8}
SHELL_ROWS, SHELL_FRAMES, SHELL_PALETTE = ((1978, 2037, 18), (2044, 2097, 16)), (0x086FC900, 0x086FC7F8), 0x04A  # The GBA's with the short flame and with the long one.
# Where those go that look little like any of the GBA's, by the ones beside them in the sheet: left and top from the actor's place.
PLACES = {("man", "start", 1): (-7, -28), ("man", "load", 0): (-15, -26), ("man", "load", 4): (-1, -26), ("man", "death", 0): (-8, -29), ("man", "death", 2): (0, -30), ("man", "death", 3): (4, -28),
          ("man", "death", 4): (2, -28), ("man", "death", 5): (2, -28), ("man", "death", 6): (1, -28)}
# The smoke's way is the GBA's, whose smoke is drawn ahead and turned as the gun points, up by 45 degrees.
GUN = math.tau / 8
# What each wait of the GBA's animations shows: of the tank, its blade and the man.
T, B, M = "tank", "blade", "man"
IDLE, DRIVE = [(0,), (1,), (0,), (1,)], [(0, 1), (2, 3), (4, 5), (6, 7)]
WAITS = {
    0x0: (T, [("idle", i) for i in IDLE]), 0x1: (T, [("idle", i) for i in IDLE]), 0xD: (B, [("idle", i) for i in ((1,), (0,), (1,), (0,))]), 0xE: (B, [("idle", i) for i in ((1,), (0,), (1,), (0,))]),
    0x1A: (M, [("idle", i) for i in IDLE]), 0x1B: (M, [("idle", i) for i in IDLE]),
    0x2: (T, [("drive", i) for i in DRIVE]), 0x3: (T, [("drive", i[::-1]) for i in DRIVE[::-1]]), 0xF: (B, [("drive", i) for i in DRIVE]), 0x10: (B, [("drive", i[::-1]) for i in DRIVE[::-1]]),
    0x1C: (M, [("drive", (i,)) for i in range(4)]),
    0x4: (T, [("stop", (0, 1, 2)), ("stop", (3,))]), 0x11: (B, [("stop", (0, 1, 2)), ("stop", (3,))]),
    0x1D: (M, [("stop", (0,)), ("stop", (1, 2)), ("stop", (1, 0)), ("idle", (0,)), ("stop", (0,)), ("idle", (1,))]),
    0x5: (T, [("starts", (0, 1, 2)), ("starts", (3, 4, 5))]), 0x12: (B, [("start", (0, 0, 1)), ("start", (1, 2, 2))]),
    0x1E: (M, [("start", (0,)), ("start", (1, 2)), ("start", (1, 0)), ("stop", (2,)), ("idle", (0,))]),
    0x6: (T, [("aim", (0,)), ("aim", (1, 2)), ("aim", (3, 4))]), 0x13: (B, [("aim", (0,)), ("aim", (1, 2)), ("aim", (3, 4))]),
    0x7: (T, [("aim", (4, 3)), ("aim", (2, 1)), ("aim", (0,)), ("low", (0,)), ("idle", (0,))]), 0x14: (B, [("aim", (4, 3)), ("aim", (2, 1)), ("aim", (0,)), ("low", (0,)), ("idle", (1,))]),
    0x8: (T, [("idle", (0,)), ("low", (1,)), ("low", (2, 3)), ("low", (4,)), ("low", (5,)), ("low", (0,)), ("idle", (0,))]),
    0x15: (B, [("idle", (1,)), ("low", (1,)), ("low", (2, 3)), ("low", (4,)), ("low", (5,)), ("low", (0,)), ("idle", (1,))]),
    0x9: (T, [("fire", (0,)), ("fire", (1,)), ("fire", (2, 3)), ("fire", (1,)), ("fire", (4,)), ("aim", (3,)), ("aim", (4,))]),
    0x16: (B, [("fire", (0,)), ("fire", (1,)), ("fire", (2, 3)), ("fire", (1,)), ("fire", (4,)), ("aim", (3,)), ("aim", (4,))]),
    0xA: (T, [("hurt", i) for i in ((0, 1), (2, 3)) * 3] + [("idle", (1,)), ("idle", (0,))]), 0x17: (B, [("hurt", i) for i in ((0, 1), (2, 3)) * 3] + [("idle", (0,)), ("idle", (1,))]),
    0xC: (T, [("drive", (7,)), ("hurt", (0, 1)), ("hurt", (2, 3)), ("hurt", (1,)), ("idle", (0,)), ("idle", (1,))]), 0x19: (B, [("drive", (7,)), ("hurt", (0, 1)), ("hurt", (2, 3)), ("hurt", (1,)), ("idle", (0,)), ("idle", (1,))]),
    0xB: (T, [("wreck", i) for i in ((0, 1), (8, 9), (10, 11), (12, 13), (14,))]),  # Without 2 to 7, whose tracks are cut off in the sheet.
    0x18: (B, [("break", i) for i in ((0, 1), (2, 3), (4, 5), (6, 7), (8, 9))]),
    0x1F: (M, [("load", i) for i in ((0, 1), (2, 3), (4, 5), (6, 7), (8,))]), 0x20: (M, [("load", i) for i in ((0, 1), (2, 3), (4, 5), (6, 7), (8,), (9, 10), (11, 12), (13, 14))]),
    0x21: (M, [("fire", i) for i in ((0, 1), (2, 3), (4, 5), (6, 7), (8,), (9,), (10,), (11, 12))]),
    0x22: (M, [("idle", (0,)), ("stand", (0,)), ("stand", (1, 2))]), 0x23: (M, [("stand", (0,)), ("stand", (1, 2))]),
    0x24: (M, [("stop", (0,)), ("hurt", (0, 1)), ("hurt", (2, 3)), ("hurt", (0, 1)), ("hurt", (2, 3)), ("stop", (0,))]),
    0x25: (M, [("death", i) for i in ((0, 1), (2, 3), (4, 5, 6))]), 0x26: (M, [("hurt", (i,)) for i in (0, 1, 0, 1, 2, 3)] + [("idle", (1,)), ("idle", (0,))]),
}


def rgb(text):
    return tuple(int(text[i:i + 2], 16) for i in (0, 2, 4))


def rom_box(address):
    """A frame of the effects', by its address: its left and top from where it is drawn, and its shape."""
    entries = np.array(sprites.draw_frame(address, [(0, 0, 0, 0)] + [(i, i, i, 255) for i in range(1, 16)]))[:, :, 3] > 0
    left, top = items_export.frame_box(address)
    ys, xs = np.nonzero(entries)
    return left + int(xs.min()), top + int(ys.min()), entries[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def trimmed(picture):
    ys, xs = np.nonzero(picture)
    return int(xs.min()), int(ys.min()), picture[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("meltyhoney: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = image[:, :, 3] >= 128
    for back in BACKS:
        art &= ~(image[:, :, :3] == back).all(axis=2)
    own = japanese.codes_of(image, art)
    own[own == sprite_art.color_code((0xB8, 0xB0, 0x88))] = sprite_art.color_code(rgb(DRAWN[2]))  # Two frames of it driving have this one a shade off.
    dark, green = own.copy(), own.copy()
    for drawn, wanted in zip(DRAWN, DARK):
        dark[own == sprite_art.color_code(rgb(drawn))] = sprite_art.color_code(rgb(wanted))
    for entry, color in list(enumerate(sprite_art.palette_with_changes(SOLDIER)))[1:]:
        green[own == sprite_art.color_code(tuple(int(v) for v in color[:3]))] = 0x4000 | entry
    soldier_deaths.JOIN_GAP = 0
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(0x3C)}

    cels, log = {}, []

    def place(key, picture, guess, numbers):
        """The GBA's own place if it has this frame, and if not the grid's, or eight to a side of it, whichever is nearest to where its shape goes by the GBA's."""
        best = max((natives.alike(rom[n][2] != 0, picture != 0) + (n,) for n in numbers), key=lambda found: found[0])
        if key in PLACES:
            cels[key] = (*PLACES[key], picture)
            return
        share, dx, dy, n = best
        left, top = rom[n][0] + dx, rom[n][1] + dy
        if share < 0.985:
            x, y = guess
            left, top = min((x + step for step in (-16, -8, 0, 8, 16)), key=lambda there: (abs(there - left) > 4, abs(there - x))), y
        log.append((key, f"{share:.2f}", f"{n:X}", (left, top), guess))
        cels[key] = (left, top, picture)

    def row(part, name, spec, middle, apart, source, numbers):
        top, bottom, count = spec
        boxes = soldier_deaths.pieces_of(art, top, bottom)
        boxes = [box for box in boxes if box[2] - box[0] > 8]
        if len(boxes) != count:
            sys.exit(f"meltyhoney: {part} {name} has {len(boxes)} frames and not {count}: {boxes}")
        for i, (a, b, c, d) in enumerate(boxes):
            place((part, name, i), source[b:d, a:c], (a - middle - apart * i, b - bottom), numbers)

    for name, spec in ROWS.items():
        row(T, name, spec, *TANK, dark, range(0x14, 0x23))
    for name, spec in BLADES.items():
        row(B, name, spec, TANK[0] + 8, TANK[1], dark, range(0x28, 0x37))
    for name, spec in MEN.items():
        row(M, name, spec, *MAN, green, range(0, 0x14))
    for i in range(3):  # As it starts, with its tracks going round.
        cels[T, "starts", i * 2], cels[T, "starts", i * 2 + 1] = cels.pop((T, "start", i)), cels.pop((T, "start2", i))
    top, bottom, middle, apart, count = WRECK
    for i in [i for _, frames in WAITS[0xB][1] for i in frames]:
        a = middle + apart * i - 40
        x, y, picture = trimmed(dark[top:bottom, a:a + apart])
        place((T, "wreck", i), picture, (a + x - middle - apart * i, top + y - bottom), range(0x23, 0x28))
    for i, (a, b) in enumerate(zip(BREAKS, BREAK_TOPS)):
        x, y, picture = trimmed(dark[b:b + 64, a:a + 48])
        place((B, "break", i), picture, (x - 40, y - 64), range(0x37, 0x3C))

    # The smoke goes by the middle of the GBA's, which it has on a gun that points ahead and turns with it.
    middles = {}
    for i, address in SMOKE_FRAMES.items():
        left, top, shape = rom_box(address)
        middles[i] = (left + shape.shape[1] / 2, top + shape.shape[0] / 2)
    for i, (a, c) in enumerate(SMOKES):
        x, y, picture = trimmed(own[SMOKE_ROW[0]:SMOKE_ROW[1], a:c])
        if i not in middles:  # Between two of them, or past the last.
            near = [middles[max(k for k in SMOKE_FRAMES if k < i)]] + [middles[k] for k in sorted(SMOKE_FRAMES) if k > i][:1]
            middles[i] = tuple(sum(v) / len(near) for v in zip(*near))
        ahead, down = middles[i]
        ahead, down = ahead * math.cos(GUN) + down * math.sin(GUN), down * math.cos(GUN) - ahead * math.sin(GUN)
        cels["smoke", "smoke", i] = (round(-ahead - picture.shape[1] / 2), round(down - picture.shape[0] / 2), picture)  # The sheet looks left.

    # The shell: pointing up first and then by the left to down, each with the short flame and the long one. It turns around the actor's place: the body of the one
    # that points left goes on the GBA's, and the others' where that middle turns to.
    boxes = [box for top, bottom, count in SHELL_ROWS for box in sorted(soldier_deaths.pieces_of(art, top, bottom)) if box[2] - box[0] > 8]
    if len(boxes) != 34:
        sys.exit(f"meltyhoney: the shell has {len(boxes)} pictures and not 34: {boxes}")
    shells = [own[b:d, a:c] for a, b, c, d in boxes]
    bodies = []
    for short, long in zip(boxes[::2], boxes[1::2]):  # The body is what both have, so that it stays where it is as the flame goes from one to the other.
        one, other = (image[b:d, a:c].astype(int) for a, b, c, d in (short, long))
        bodies += body_of_both(one, other)
    anchors, colors = [], [(0, 0, 0, 0)] + [tuple(int(v) for v in color[:3]) + (255,) for color in sprites.palette(SHELL_PALETTE)[1:]]
    game = [np.array(sprites.draw_frame(address, colors)) for address in SHELL_FRAMES]
    for (x, y), address in zip(body_of_both(*(picture.astype(int) for picture in game)), SHELL_FRAMES):
        left, top = items_export.frame_box(address)
        anchors.append((left + x, top + y))
        log.append((("shell", f"{address:X}"), "body at", anchors[-1]))
    for i in range(34):
        turn = (8 - i // 2) * math.tau / 32  # Up from the left, as the sheet goes back to its first one.
        x, y = anchors[i % 2]
        there = (x * math.cos(turn) - y * math.sin(turn), x * math.sin(turn) + y * math.cos(turn))
        cels["shell", "short" if i % 2 == 0 else "long", i // 2] = (round(there[0] - bodies[i][0]), round(there[1] - bodies[i][1]), shells[i])

    whole = np.zeros((72, 96), np.uint16)
    for part in (M, T, B):
        left, top, picture = cels[part, "idle", 0]
        if part == M:
            left, top = left + 16, top - 24
        here = whole[top + 70:top + 70 + picture.shape[0], left + 42:left + 42 + picture.shape[1]]
        here[picture != 0] = picture[picture != 0]
    x, y, picture = trimmed(whole)
    cels["whole", "whole", 0] = (x - 42, y - 70, picture)

    keys = list(cels)
    slots = {}
    for number, (part, shown) in WAITS.items():
        for (places, _, length), (name, frames) in zip(natives.waits(number, ANIMATIONS), shown, strict=True):
            for at in places:
                slots[at] = (length, [keys.index((part, name, i)) for i in frames])
    sets = {name: [keys.index(key) for key in keys if key[1] == name] for name in ("smoke", "short", "long", "whole")}
    japanese.write(TARGET, [cels[key] for key in keys], slots, sets)
    print(f"meltyhoney: {len(keys)} frames, {len(slots)} places in the game's animations")
    if "--check" in sys.argv:
        for line in log:
            print(" ", *line)
        left = {int(code) for key in keys if key[0] in (T, B) for code in np.unique(cels[key][2])} - {0} - {sprite_art.color_code(rgb(color)) for color in DARK}
        print("colors of the tank out of the palette:", [f"{code:04X}" for code in left])
        left = {int(code) for key in keys if key[0] == M for code in np.unique(cels[key][2]) if (code & 0xC000) != 0x4000} - {0}
        print("colors of the man out of his palette:", [f"{(c & 31) << 3:02X}{(c >> 5 & 31) << 3:02X}{(c >> 10 & 31) << 3:02X}" for c in left])
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels)


def solid(picture):
    """What of a shell is no fire: gray, or the dark red of its tip."""
    r, g, b, a = (picture[:, :, i].astype(int) for i in range(4))
    return (a >= 128) & (((np.abs(r - b) < 60) & (r < 225)) | ((g < 100) & (b < 90)))


def body_of_both(one, other):
    """Where the middle of the shell's body is in each of two pictures of it at the same angle: with the second one where most of its body falls on the first one's."""
    best = (0, 0, 0)
    body = solid(other)
    there = np.zeros((128, 128, 4), int)
    there[32:32 + one.shape[0], 32:32 + one.shape[1]] = one
    for dy in range(-20, 21):
        for dx in range(-8, 9):
            here = there[32 + dy:32 + dy + other.shape[0], 32 + dx:32 + dx + other.shape[1]]
            best = max(best, (int(((here == other).all(axis=2) & body).sum()), dx, dy))
    _, dx, dy = best
    ys, xs = np.nonzero((there[32 + dy:32 + dy + other.shape[0], 32 + dx:32 + dx + other.shape[1]] == other).all(axis=2) & body)
    x, y = float(xs.mean()) + 0.5, float(ys.mean()) + 0.5
    return [(x + dx, y + dy), (x, y)]


def preview(out, cels):
    colors = sprite_art.palette_with_changes(SOLDIER)
    wide, high = 100, 100
    rows = [(T, name) for name in ("idle", "starts", "drive", "stop", "aim", "fire", "low", "hurt", "wreck")] + [(B, "break"), (M, "load"), (M, "fire"), (M, "stand"), (M, "death"), ("smoke", "smoke"), ("shell", "short"), ("shell", "long"), ("whole", "whole")]
    sheet = np.zeros((high * len(rows), wide * 17, 3), np.uint8) + np.array((70, 90, 130), np.uint8)
    for line, (part, name) in enumerate(rows):
        ground = line * high + (60 if part in ("smoke", "shell") else 80)
        sheet[ground, :] = (0, 130, 0)
        for i in sorted(key[2] for key in cels if key[:2] == (part, name)):
            layers = [(M, name if (M, name, 0) in cels else "idle", 16, -24), (T, name, 0, 0), (B, "start" if name == "starts" else name, 0, 0)] if part == T else [(part, name, 0, 0)]
            sheet[ground - 70:ground + 18, i * wide + 50] = (110, 130, 170)
            for which, row, dx, dy in layers:
                count = sum(1 for key in cels if key[:2] == (which, row))
                if count == 0 or (which != T and name == "wreck" and part == T):
                    continue
                left, top, picture = cels[which, row, i if which == part else (i // 2 if name == "starts" else i) % count]
                for y, x in zip(*np.nonzero(picture)):
                    code = int(picture[y, x])
                    rgb_ = tuple(int(v) for v in colors[code & 15][:3]) if (code & 0xC000) == 0x4000 else ((code & 31) << 3, (code >> 5 & 31) << 3, (code >> 10 & 31) << 3)
                    ty, tx = ground + top + dy + y, i * wide + 50 + left + dx + x
                    if 0 <= ty < sheet.shape[0] and 0 <= tx < sheet.shape[1]:
                        sheet[ty, tx] = rgb_
    Image.fromarray(sheet).save(out)


if __name__ == "__main__":
    main()
