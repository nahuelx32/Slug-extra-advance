"""The R-Shobu, the helicopter with bombs, from the player's sheet, for src/mods/rshobu.cpp: build/rshobu.bin.

art/sprites/vehiculos/R-Shobu.png is The Mad Soldier's rip of the arcade's, looking left, with a title over each kind of thing. The game still works out
seven tilts for it, by how fast it goes and which way, as the arcade does, and draws the same frame for all of them. The sheet has the seven, of the
body and of its rotor, so each tilt gets its own:

- The body's cap, the plate of eight pixels on top of its mast, is at the same place in all the GBA's frames, and so in all of these: it tilts around it.
- The rotor goes by it too. From level to nose down its pictures have that cap drawn, whose first pixel is white. From there to nose up they have it cut
  out, and are the others seen in a mirror, which says where they go.

The colors are the GBA's palette for it, 01D, as palettes.txt has it, but the rotor's, which are the sheet's own, as the fire's.

The launcher, its missiles and the fire of a launch are for the one with missiles (type 59), which no level has and src/mods/helicopters.cpp has back. Their places are
from the player's clip of the arcade of 2026-12-28 (logs/clips/heli): the launcher as it comes out, nine pictures, and one for each tilt, its body; the missile's by its nose,
which is the GBA's; and the fire as it is seen from where the helicopter was as it fired. The smoke that a missile leaves is the Bradley's, art/sprites/estela de humo.png.

  python -I tools/rshobu.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import bradley
import japanese
import natives
import soldier_deaths
import sprite_art

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "R-Shobu.png")
TARGET = os.path.join(ROOT, "build", "rshobu.bin")
FRAMES, ANIMATIONS, PALETTE = 0x0869400C, 0x0868D708, 0x01D
WHITE, CAP_X, CAP_Y = 0xFFFF, -10, -28  # The first pixel of the cap, from its place.
TITLE = (0, 0, 64, 20)  # Over the first row, whose first picture starts beside it.
FLYING, TURNING, BOMBS, SMOKE = (11, 79, 7), (100, 160, 7), (479, 505, 7), (565, 596, 8)  # Top, bottom, how many.
BY_TILT = (1, 2, 0, 3, 4, 5, 6)  # The first row's, from the nose up to down: its first one is between two others.
ROTORS = ((229, 249), (257, 275), (287, 300), (312, 321), (334, 348), (357, 373), (380, 407))  # One row for each tilt, in that order, of a disc and four of its blades.
BLADES, TILTS, LEVEL = 5, 7, 3
TURN_CAPS = (-9, -8, -7, -6, -5, -4, -4)  # Where the cap's left end is as it turns, by the four of the GBA's that there are, and how wide it is.
BOMB, SMOKES = 0x1C, {0: 0x17, 2: 0x18, 4: 0x19, 5: 0x1A, 7: 0x1B}
# The pictures that are the GBA's own.
SAME = {("fly", 0): 0x13, ("fly", 2): 0x14, ("turn", 0): 3, ("turn", 2): 4, ("turn", 4): 5, ("turn", 6): 6, ("rotor", 0): 7, ("rotor", 4): 9, ("rotor", 10): 0xA, ("rotor", 12): 0xB,
        ("rotor", 14): 0xC, ("rotor", 20): 0xD, ("rotor", 22): 0xE, ("rotor", 24): 0xF, ("rotor", 30): 0x10, ("rotor", 32): 0x11, ("rotor", 34): 0x12, ("bomb", 3): 0x1C}
# The launcher: how far to the left each one's first column is and its first row, as it comes out, and then by tilt, from nose up to down, which one and its row.
LAUNCHER, OPENS_LEFT, LAUNCHER_LEFT = (186, 207, 15), (1, 2, 2, -2, -8, -13, -17, -20, -21), -21
# The rows of the third, fourth and sixth are the clip's. The rest are not in it: the lowest with nothing to be seen between the body and it, which is those three's too.
LAUNCHER_BY_TILT = ((10, 14), (9, 15), (11, 16), (8, 16), (12, 16), (13, 16), (14, 17))
# The missiles, in cells of 55 by 16, two for each lie, with a short fire and a long one: the first four level, then with the tail lower, and then with it higher.
MISSILE_CELLS = [(7 + 55 * i, 433) for i in range(14)] + [(x, 456) for x in (7, 62, 117, 161, 216, 271, 326, 381)]
MISSILE_WIDE, MISSILE_NEXT, MISSILE_HIGH, MISSILE_LEFT, MISSILE_TOP = 53, 44, 16, -15, -8
# The fire of a launch, a picture a step: how far ahead of where the helicopter was each one's end is, and its first row under that place.
FIRE, FIRE_ENDS, FIRE_TOPS = (522, 560, 10), (39, 27, 16, 11, 2, -3, -9, -14, -17, -22), (9, 6, 6, 6, 4, 5, 5, 7, 7, 6)
SMOKE_WAITS = ((0, 1), (2, 3), (4, 4), (5, 6), (7, 7))


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("rshobu: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = image[:, :, 3] >= 128
    art[TITLE[1]:TITLE[3], TITLE[0]:TITLE[2]] = False
    own = japanese.codes_of(image, art)
    codes = own.copy()
    for entry, color in list(enumerate(sprite_art.palette_with_changes(PALETTE)))[1:]:
        codes[own == sprite_art.color_code(tuple(int(v) for v in color[:3]))] = 0x4000 | entry
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(0x1D)}
    soldier_deaths.JOIN_GAP = 0

    def row(top, bottom, count, what):
        boxes = soldier_deaths.pieces_of(art, top, bottom)
        if len(boxes) == count + 1:  # The last one of the first rotor's is in two pieces.
            (a, b, _, d), (_, y0, c, y1) = boxes[-2:]
            boxes[-2:] = [(a, min(b, y0), c, max(d, y1))]
        if len(boxes) != count:
            sys.exit(f"rshobu: {what} has {len(boxes)} frames and not {count}: {boxes}")
        return boxes

    def cap_of(picture):
        return min((int(y), int(x)) for y, x in zip(*np.nonzero(picture == WHITE)) if y < 9)

    cels = {}
    flying = row(*FLYING, "flying")
    for tilt, which in enumerate(BY_TILT):
        a, b, c, d = flying[which]
        y, x = cap_of(own[b:d, a:c])
        cels["fly", tilt] = (CAP_X - x, CAP_Y - y, codes[b:d, a:c])
    for i, (a, b, c, d) in enumerate(row(*TURNING, "turning")):
        # The cap's own row, the first with eight in a row.
        picture = codes[b:d, a:c]
        y = next(y for y in range(8) if max(len(run) for run in runs(picture[y] != 0)) >= 8)
        x = next(run[0] for run in runs(picture[y] != 0) if len(run) >= 8)
        cels["turn", i] = (TURN_CAPS[i] - int(x), CAP_Y - y, picture)

    rotors = [row(top, bottom, BLADES, f"rotor {tilt}") for tilt, (top, bottom) in enumerate(ROTORS)]
    for tilt in range(LEVEL, TILTS):
        for i, (a, b, c, d) in enumerate(rotors[tilt]):
            y, x = cap_of(own[b:d, a:c])
            cels["rotor", tilt * BLADES + i] = (CAP_X - x, CAP_Y - y, own[b:d, a:c])
    for tilt in range(LEVEL):
        for i, (a, b, c, d) in enumerate(rotors[tilt]):
            left, top, other = cels["rotor", (TILTS - 1 - tilt) * BLADES + i]
            left = CAP_X + CAP_X + 8 - (left + other.shape[1])  # In a mirror around the cap's middle.
            picture = own[b:d, a:c]
            score, dx, dy = best_place(other[:, ::-1] != 0, picture != 0)
            if score < 0.5:  # They are thin, so two that are the same but for a row or two are not more alike than that.
                sys.exit(f"rshobu: rotor {tilt}, {i} is not the other side's: {score:.2f}")
            cels["rotor", tilt * BLADES + i] = (left + dx, top + dy, picture)

    for (name, i), number in SAME.items():  # What the ROM has says it better than a mirror: one of those is a row higher.
        left, top, entries = rom[number]
        if name == "rotor" and entries.shape == cels[name, i][2].shape and ((entries != 0) == (cels[name, i][2] != 0)).all():
            cels[name, i] = (left, top, cels[name, i][2])

    left, top, whole = rom[BOMB]
    for i, (a, b, c, d) in enumerate(row(*BOMBS, "the bombs")):
        score, dx, dy = natives.alike(whole != 0, codes[b:d, a:c] != 0)
        cels["bomb", i] = (left + dx, top + dy, codes[b:d, a:c])
    boxes = row(*SMOKE, "the smoke")
    places = {i: (rom[n][0], rom[n][1]) for i, n in SMOKES.items()}
    for i, (a, b, c, d) in enumerate(boxes):
        if i not in places:  # Between two of them.
            (x0, y0), (x1, y1) = places[i - 1], places[i + 1]
            middle = (x0 + x1 + boxes[i - 1][2] - boxes[i - 1][0] + boxes[i + 1][2] - boxes[i + 1][0]) / 4
            cels["smoke", i] = (int(round(middle - (c - a) / 2)), (y0 + y1) // 2, codes[b:d, a:c])
        else:
            cels["smoke", i] = (*places[i], codes[b:d, a:c])

    boxes = row(*LAUNCHER, "the launcher")
    for tilt, (i, top) in enumerate(LAUNCHER_BY_TILT):
        a, b, c, d = boxes[i]
        cels["launch", tilt] = (LAUNCHER_LEFT, top, codes[b:d, a:c])
        # As it comes out, which the sheet has for the level one: at each tilt as low as its last one is, and that one its own.
        for step, left in enumerate(OPENS_LEFT[:-1]):
            a, b, c, d = boxes[step]
            cels["opens", tilt * len(OPENS_LEFT) + step] = (left, top, codes[b:d, a:c])
        cels["opens", (tilt + 1) * len(OPENS_LEFT) - 1] = cels["launch", tilt]
    for i, (x, y) in enumerate(MISSILE_CELLS):
        wide = MISSILE_WIDE if y == MISSILE_CELLS[0][1] else MISSILE_NEXT
        if x + 44 in [at for at, line in MISSILE_CELLS if line == y]:
            wide = 40
        part = codes[y:y + MISSILE_HIGH, x:x + wide]
        cels["missile", i] = (MISSILE_LEFT, MISSILE_TOP, part[:, :int(np.nonzero(part.any(axis=0))[0].max()) + 1])
    # A set that is played shows from its second frame on, so it starts with its first one twice.
    for i, (a, b, c, d) in enumerate(row(*FIRE, "the fire")):
        cels["blast", i] = (-FIRE_ENDS[i], FIRE_TOPS[i], own[b:d, a:c])
    if os.path.exists(bradley.SMOKE):
        for i, (picture, (left, top)) in enumerate(zip(*bradley.smoke_puffs())):
            cels["trail", i] = (left, top, picture)
    cels["blank", 0] = (0, 0, np.zeros((1, 1), np.uint16))

    keys = list(cels)
    slots = {}
    turn = [(0, 1), (2, 3), (4, 5), (6, 6), (6, 6), (5, 4), (3, 2), (1, 0)]  # In place of the GBA's 3 4 5 6 6 5 4 3.
    for number, name, shown in ((0x05, "turn", turn), (0x11, "smoke", SMOKE_WAITS)):
        for (places, _, length), frames in zip(natives.waits(number, ANIMATIONS), shown):
            for at in places:
                slots[at] = (length, [keys.index((name, i)) for i in frames])
    sets = {name: [keys.index(key) for key in keys if key[0] == name] for name in ("fly", "turn", "rotor", "bomb", "opens", "launch", "missile", "blast", "trail", "blank")}
    for name in ("blast", "trail"):
        sets[name] = sets[name][:1] + sets[name]
    sets["rotor"] = [keys.index(("rotor", i)) for i in range(TILTS * BLADES)]
    japanese.write(TARGET, [cels[key] for key in keys], slots, sets)
    print(f"rshobu: {len(keys)} frames, {len(slots)} places in the game's animations")
    if "--check" in sys.argv:
        check(cels, rom)
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels)


def runs(flags):
    columns = np.nonzero(flags)[0]
    return np.split(columns, np.nonzero(np.diff(columns) > 1)[0] + 1) if len(columns) else [columns]


def best_place(a, b):
    """natives.alike, for what is much wider than it is tall and may have lost an end."""
    best = (0.0, 0, 0)
    for dy in range(-3, 4):
        for dx in range(-5, 6):
            size = (max(a.shape[0], b.shape[0]) + 8, max(a.shape[1], b.shape[1]) + 12)
            one, two = np.zeros(size, bool), np.zeros(size, bool)
            one[4:4 + a.shape[0], 6:6 + a.shape[1]] = a
            two[4 + dy:4 + dy + b.shape[0], 6 + dx:6 + dx + b.shape[1]] = b
            best = max(best, (float((one & two).sum() / (one | two).sum()), dx, dy))
    return best


def check(cels, rom):
    """Where the ROM has those that are its own, and where they go here. Its first one turning has a row less on top."""
    for key, number in SAME.items():
        print(f"  {key[0]} {key[1]}: {cels[key][:2]}, frame {number:X} {rom[number][:2]}", "" if cels[key][:2] == rom[number][:2] else "<- not the same")


def preview(out, cels):
    """Each tilt with each picture of its rotor, as the game puts them together, then the turn, the bombs and the smoke, and what the one with missiles has."""
    colors = sprite_art.palette_with_changes(PALETTE)
    wide, high, scale = 108, 84, 3
    sheet = np.zeros((high * (TILTS + 6), wide * 8, 3), np.uint8) + np.array((70, 90, 130), np.uint8)

    def draw(column, line, *keys):
        ox, oy = column * wide + 52, line * high + 46
        for key in keys:
            left, top, picture = cels[key]
            for y, x in zip(*np.nonzero(picture)):
                code = int(picture[y, x])
                rgb = tuple(int(v) for v in colors[code & 15][:3]) if (code & 0xC000) == 0x4000 else ((code & 31) << 3, (code >> 5 & 31) << 3, (code >> 10 & 31) << 3)
                if 0 <= oy + top + y < sheet.shape[0] and 0 <= ox + left + x < sheet.shape[1]:
                    sheet[oy + top + y, ox + left + x] = rgb

    for tilt in range(TILTS):
        for i in range(BLADES):
            draw(i, tilt, ("fly", tilt), ("rotor", tilt * BLADES + i))
    for i in range(7):
        draw(i, TILTS, ("turn", i))
        draw(i, TILTS + 1, ("bomb", i))
    for i in range(8):
        draw(5 + i % 3, i // 3, ("smoke", i))
    for i in range(9):
        draw(i % 8, TILTS + 2 + i // 8, ("fly", LEVEL), ("opens", LEVEL * len(OPENS_LEFT) + i))
    for i in range(TILTS):
        draw(1 + i, TILTS + 3, ("fly", i), ("launch", i))
    for i in range(16):
        draw(i % 8, TILTS + 4 + i // 8, *([("fly", LEVEL), ("launch", LEVEL), ("blast", i)] if i < 10 else [("missile", (0, 1, 8, 14, 20, 21)[i - 10])]))
    Image.fromarray(sheet).resize((sheet.shape[1] * scale, sheet.shape[0] * scale), 0).save(out)


if __name__ == "__main__":
    main()
