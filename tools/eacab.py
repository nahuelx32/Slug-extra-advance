"""The Eaca-B, the blue plane with missiles, from the player's sheet, for src/mods/eacab.cpp: build/eacab.bin.

art/sprites/vehiculos/Flying Tara & Eaca-B.png is The Huntress's rip of the arcade's, looking right, green as the Flying Tara, with the Eaca-B apart under
REFERENCE. The GBA's frames are those of its Metal Slug 2 half, shape by shape, with one picture where that has four: here the plane banks with its nose
up or down in nine, with its missile and without, and takes another missile in eight where it had three. Its propeller, and its missile at each angle, are
from the Metal Slug half.

- The tip of its nose is at the same place in all the GBA's frames, and so in all of these, and the propeller's hub is on it.
- A missile is placed by its nose too, half its length away from its middle, at the angle it has.
- The plane under REFERENCE is the green one with a missile, pixel by pixel, so it says the blue of each green. Those that are the GBA's palette, 01E, as
  palettes.txt has it, are kept as its entries. Fire has the sheet's own colors.

Not used: its loops and its bombs, which this game never shows, and the pieces it breaks in.

  python -I tools/eacab.py [--check] [--preview OUT.png]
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
import sprite_art

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "Flying Tara & Eaca-B.png")
TARGET = os.path.join(ROOT, "build", "eacab.bin")
FRAMES, ANIMATIONS, PALETTE = 0x08699250, 0x086941BC, 0x01E
BACK = (153, 217, 234)
NOSE_X = -40  # The tip, from the plane's place. It is two rows, the first at 0.
# Left, top, right, bottom of each, from its nose the most up to the most down, with the level one in the middle.
COLUMNS_UP, COLUMNS_DOWN = ((594, 671), (511, 588), (426, 505), (343, 422)), ((343, 423), (426, 506), (509, 589), (592, 672))
BARE = [(a, 330, b, 382) for a, b in COLUMNS_UP] + [(343, 34, 423, 80)] + [(a, 102, b, 152) for a, b in COLUMNS_DOWN]
ARMED = [(a, 462, b, 513) for a, b in COLUMNS_UP] + [(510, 34, 590, 88)] + [(a, 229, b, 279) for a, b in COLUMNS_DOWN]
RELOADING = [(a, y, b, z) for y, z in ((554, 606), (607, 657)) for a, b in COLUMNS_DOWN]
PROPELLER = [(a, 1330, b, 1356) for a, b in ((2, 14), (17, 29), (32, 44), (46, 58), (61, 73), (76, 88), (91, 103), (107, 119), (122, 134))]
FLAMES = [(42, a, 94, b) for a, b in ((985, 1014), (1014, 1040), (1040, 1061), (1061, 1081), (1081, 1100), (1100, 1117), (1117, 1137), (1137, 1158), (1158, 1179), (1179, 1206), (1206, 1236))]
LEVEL_FLAMES = [(100, 986, 152, 1003), (100, 1004, 152, 1023), (100, 1023, 152, 1044)]
DROPS = [(2, a, 37, b) for a, b in ((1044, 1057), (1057, 1070), (1070, 1085), (1085, 1102), (1102, 1121), (1121, 1142))]
LIGHTS = [(2, 1019, 37, 1031), (2, 1031, 37, 1044)]  # As it is let go of, the GBA's two.
GREEN, BLUE = (510, 38, 590, 84), (71, 1256, 151, 1302)
HALF_MISSILE = 16
MISSILE_BODY, FIN_REACH = 30, 4  # Its columns from the nose up to its flame, and how much further its fins reach at an angle.
RELOAD, LIGHT = 0x0C, 0x10  # The GBA's animations.
RELOAD_WAITS = ((0, 1), (2, 3, 4), (5, 6, 7))  # In place of its three, which are the first, the third and the sixth.
SAME = {("bare", 5): 5, ("bare", 7): 6, ("bare", 1): 7, ("armed", 4): 0xC, ("armed", 7): 0xD, ("armed", 1): 0xE, ("reload", 0): 0x12, ("reload", 2): 0x13, ("reload", 5): 0x14, ("prop", 0): 0,
        ("level", 1): 1, ("level", 0): 2, ("light", 0): 3, ("light", 1): 4}


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("eacab: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == BACK).all(axis=2)
    own = japanese.codes_of(image, art)
    blue = blues(own)
    entries = {sprite_art.color_code(tuple(int(v) for v in color[:3])): 0x4000 | i for i, color in reversed(list(enumerate(sprite_art.palette_with_changes(PALETTE)))[1:])}
    codes = own.copy()
    for green, other in blue.items():
        codes[own == green] = entries.get(other, other)

    def cut(box, what):
        left, top, right, bottom = box
        part = codes[top:bottom, left:right]
        ys, xs = np.nonzero(part)
        if not len(ys):
            sys.exit(f"eacab: nothing at {box}, {what}")
        return part[ys.min():ys.max() + 1, xs.min():xs.max() + 1][:, ::-1]

    cels = {}
    for name, boxes in (("bare", BARE), ("armed", ARMED), ("reload", RELOADING), ("prop", PROPELLER)):
        for i, box in enumerate(boxes):
            picture = cut(box, name)
            tip = np.nonzero(picture[:, 0])[0]
            if len(tip) != 2:
                sys.exit(f"eacab: {name} {i} has no nose: {tip}")
            cels[name, i] = (NOSE_X, -int(tip[0]), picture)
    angles = []
    for name, boxes in (("flame", FLAMES), ("level", LEVEL_FLAMES)):
        for i, box in enumerate(boxes):
            picture = cut(box, name)
            angle = (len(FLAMES) // 2 - i) * math.pi / 32 if name == "flame" else 0.0  # Up is more than 0. Each is a 64th of a turn from the last.
            tip = np.nonzero(picture[:, 0])[0].mean()
            cels[name, i] = (-round(HALF_MISSILE * math.cos(angle)), -math.floor(HALF_MISSILE * math.sin(angle) + float(tip) + 0.5), picture)
            angles.append(angle)
    for name, boxes in (("drop", DROPS), ("light", LIGHTS)):
        for i, box in enumerate(boxes):
            picture = cut(box, name)
            cels[name, i] = (-(picture.shape[1] // 2), -(picture.shape[0] // 2), picture)
    burning(cels)

    keys = list(cels)
    slots = {}
    for number, shown in ((RELOAD, [("reload", frames) for frames in RELOAD_WAITS]), (LIGHT, [("light", (0,)), ("light", (1,))])):
        for (places, _, length), (name, frames) in zip(natives.waits(number, ANIMATIONS), shown):
            for at in places:
                slots[at] = (length, [keys.index((name, i)) for i in frames])
    sets = {name: [keys.index(key) for key in keys if key[0] == name] for name in ("bare", "armed", "prop", "flame", "level", "drop")}
    japanese.write(TARGET, [cels[key] for key in keys], slots, sets)
    print(f"eacab: {len(keys)} frames, {len(slots)} places in the game's animations")
    if "--check" in sys.argv:
        for key, number in SAME.items():
            left, top, entries_there = natives.rom_frame(number, table=FRAMES)
            share, dx, dy = natives.alike(entries_there != 0, cels[key][2] != 0)
            print(f"  {key[0]} {key[1]}: {cels[key][:2]}, frame {number:X} {(left + dx, top + dy)}, {share:.3f}", "" if cels[key][:2] == (left + dx, top + dy) else "<- not the same")
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels)


def is_dark(code):
    """If a pixel is of the missile's outline. Its colors are the sheet's own, 5 bits each."""
    return (code & 0xC000) != 0x4000 and (code & 31) + (code >> 5 & 31) + (code >> 10 & 31) < 24


def burning(cels):
    """The sheet has one flame for a missile at each angle, and three for the level one, which is how it burns: each angle gets the level one's other two,
    turned to it, behind its own body. Its pictures are then three for each angle, the sheet's own the last."""
    level = [cels["level", i] for i in range(len(LEVEL_FLAMES))]
    tips = [float(np.nonzero(picture[:, :MISSILE_BODY])[0].mean()) for _, _, picture in level]  # The row its body's middle is at.
    body = MISSILE_BODY
    made = {}
    for i in range(len(FLAMES)):
        left, top, picture = cels["flame", i]
        angle = (len(FLAMES) // 2 - i) * math.pi / 32
        tip = float(np.nonzero(picture[:, 0])[0].mean())
        cos, sin = math.cos(angle), math.sin(angle)
        # Its own body: what is that near its nose, and past that its fins, which reach further back at an angle: their dark outline, which no flame has, and
        # what that outline has in between in a row.
        # Along the missile from its nose, and across it from its middle. It looks left, its tail lower when its nose is up. A round nose's first column is
        # not where its middle line starts, so that line goes through the middle of its body, found with that first column and then again.
        start, aside = 0.0, 0.0
        along_of = lambda x, y: x * cos + (y - tip) * sin - start
        across_of = lambda x, y: (y - tip) * cos - x * sin - aside
        dark = np.vectorize(lambda code: code != 0 and is_dark(int(code)))(picture)
        own = np.zeros(picture.shape, bool)
        for _ in range(2):
            for y in range(picture.shape[0]):
                for x in range(picture.shape[1]):
                    own[y, x] = picture[y, x] != 0 and (along_of(x, y) < body - 0.5 or dark[y, x])
            inside = [(along_of(x, y), across_of(x, y)) for y, x in zip(*np.nonzero(own)) if along_of(x, y) < body - 0.5]
            start, aside = start + min(a for a, _ in inside), aside + sum(b for _, b in inside) / len(inside)
        for y in range(picture.shape[0]):
            for x in range(picture.shape[1]):
                if picture[y, x] != 0 and not own[y, x] and along_of(x, y) < body + FIN_REACH and own[y, :x].any() and dark[y, x + 1:x + 4].any():
                    own[y, x] = True
        for flame, ((_, _, source), source_tip) in enumerate(zip(level[:-1], tips)):
            pad = 12
            canvas = np.zeros((picture.shape[0] + pad * 2, picture.shape[1] + pad * 2), picture.dtype)
            for y in range(canvas.shape[0]):
                for x in range(canvas.shape[1]):
                    along, across = along_of(x - pad, y - pad), across_of(x - pad, y - pad)
                    if 0 <= y - pad < picture.shape[0] and 0 <= x - pad < picture.shape[1] and own[y - pad, x - pad]:
                        canvas[y, x] = picture[y - pad, x - pad]
                        continue
                    if along < body - 0.5:
                        continue
                    sx, sy = int(round(along)), int(round(across + source_tip))
                    if 0 <= sy < source.shape[0] and 0 <= sx < source.shape[1] and not is_dark(int(source[sy, sx])):  # Only its fire, not the end of its tail.
                        canvas[y, x] = source[sy, sx]
            ys, xs = np.nonzero(canvas)
            made[i * len(level) + flame] = (left + int(xs.min()) - pad, top + int(ys.min()) - pad, canvas[ys.min():ys.max() + 1, xs.min():xs.max() + 1])
        made[i * len(level) + len(level) - 1] = (left, top, picture)
    for i in range(len(FLAMES)):
        del cels["flame", i]
    for i in sorted(made):
        cels["flame", i] = made[i]


def blues(own):
    """The blue plane's color for each of the green one's."""
    (a, b, c, d), (e, f, g, h) = GREEN, BLUE
    green, blue = own[b:d, a:c], own[f:h, e:g]
    if ((green != 0) != (blue != 0)).any():
        sys.exit("eacab: the two planes of the sheet are not alike")
    found = {}
    for code in np.unique(green[green != 0]):
        colors, counts = np.unique(blue[green == code], return_counts=True)
        found[int(code)] = int(colors[counts.argmax()])
    return found


def preview(out, cels):
    colors = sprite_art.palette_with_changes(PALETTE)
    wide, high, scale = 100, 60, 2
    sheet = np.zeros((high * 10, wide * 9, 3), np.uint8) + np.array((90, 150, 190), np.uint8)

    def draw(column, line, key):
        left, top, picture = cels[key]
        for y, x in zip(*np.nonzero(picture)):
            code = int(picture[y, x])
            rgb = tuple(int(v) for v in colors[code & 15][:3]) if (code & 0xC000) == 0x4000 else ((code & 31) << 3, (code >> 5 & 31) << 3, (code >> 10 & 31) << 3)
            ty, tx = line * high + 30 + top + y, column * wide + 50 + left + x
            if 0 <= ty < sheet.shape[0] and 0 <= tx < sheet.shape[1]:
                sheet[ty, tx] = rgb

    for i in range(9):
        for line, name in enumerate(("bare", "armed")):
            draw(i, line, (name, i))
            draw(i, line, ("prop", i))
    for i in range(8):
        draw(i, 2, ("reload", i))
    for i in range(6):
        draw(i, 3, ("drop", i))
    for i in range(2):
        draw(6 + i, 3, ("light", i))
    for i in range(3):  # Each angle's three flames in a row, in two blocks, and the level one's last.
        for angle in range(len(FLAMES)):
            draw(i + (angle % 2) * 3, 4 + angle // 2, ("flame", angle * 3 + i))
        draw(i + 3, 4 + len(FLAMES) // 2, ("level", i))
    Image.fromarray(sheet).resize((sheet.shape[1] * scale, sheet.shape[0] * scale), 0).save(out)


if __name__ == "__main__":
    main()
