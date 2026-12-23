"""The SVF-07V, the Slug Flyer, from the player's sheet, for src/mods/slugs.cpp: build/slug_flyer.bin, its body, build/flyer_gun.bin, its gun, and
build/flyer_fx.bin, its missile, its canopy and the parachute.

art/sprites/vehiculos/Slug Flyer.png is Gussprint's. The GBA's 40 pictures of the body are the sheet's, pixel for pixel, but for their two darkest colors, which
the GBA draws in one black. The gun is the plane's own in the arcade, a ball with a barrel, where the GBA has the tank's, and with fire of its own. The sheet
has that in orange, and in the player's clip of Metal Slug 3 it is blue, as on the GBA. The sheet has the gun at 32 angles, clockwise from up and to the left, and its fire at the first 8 of them, which
turned by quarters are all: "ball", "leaf", "thin" and "streak", with the barrel's end drawn in to say where it goes.

The missile has six tilts, nose down to nose up, of which the GBA has the level one, four flames, of which it has two. As it is let go there is
smoke under the plane, eight pictures, and as one leaves the plane a cloud over its cockpit, ten, and the canopy flies off. The ROM has some of all that in animations
that no code was seen asking for. When and where each one goes is from the clip.

The parachute's 21 pictures are the GBA's too, 0x63 to 0x77 of the bazooka soldier's table, and only their colors differ.

  python -I tools/slug_flyer.py [--check] [--preview OUT.png]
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
import slug_bodies
import slugs
from slug_bodies import FIRST_OWN

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "Slug Flyer.png")
TARGET, GUN_TARGET, FX_TARGET = (os.path.join(ROOT, "build", name) for name in ("slug_flyer.bin", "flyer_gun.bin", "flyer_fx.bin"))
BACKS = ((255, 255, 255), (0, 248, 0), (0, 128, 0))
FRAMES = 0x08531DE8
# Where each frame of the body is in the sheet.
BODY = ((168, 168), (250, 168), (332, 168), (86, 169), (4, 170), (168, 224), (250, 224), (332, 224), (86, 225), (4, 227), (164, 282), (244, 283), (324, 283), (84, 283), (4, 285),
        (170, 114), (253, 113), (336, 113), (87, 115), (4, 116), (170, 60), (253, 59), (336, 59), (87, 61), (4, 61), (4, 4), (86, 4), (168, 4), (250, 4), (332, 4),
        (86, 356), (168, 356), (249, 353), (330, 346), (409, 343), (164, 426), (244, 426), (324, 426), (84, 426), (4, 428))
ENTRIES = {(248, 248, 248): 1, (184, 176, 136): 2, (136, 128, 88): 3, (96, 88, 48): 4, (64, 56, 16): 5, (16, 8, 0): 6, (240, 200, 104): 7, (192, 144, 48): 8, (144, 104, 16): 9}
DARK = (48, 40, 0)  # The one that the GBA lacks, in whose place it has entry 6.

ANGLES = 32
GUNS = ((488, 528, 22), (527, 557, 10))  # The rows of the gun: top, bottom and how many.
RIGHT = 12  # Which of them points right.
BALL, MUZZLE = 6, 18.5  # The ball's middle from its edge, and how far the barrel's end is from it.
FIRES = ((603, 632), (638, 676), (676, 719), (720, 769))
FIRE_ANGLES, FIRES_APART, FIRE_RIGHT = 8, (3, 5, 5), 236
LAST_FIRES = (0, 42, 74, 102, 127, 150, 171, 196, 236)  # The last row's are loose pixels, so their columns are written here.
TIP = ((64, 64, 32), (24, 24, 0), (144, 144, 112), (192, 192, 160), (104, 104, 72), (248, 248, 248))  # The barrel's end in the fire's pictures.
# The sheet has it in orange, and in the player's clip of Metal Slug 3 it is blue.
FIRE_BLUE = {(224, 128, 48): (56, 160, 248), (240, 168, 72): (80, 184, 248), (240, 200, 120): (104, 208, 248), (248, 224, 152): (136, 232, 248), (248, 240, 184): (176, 240, 248),
             (248, 240, 224): (216, 240, 248)}
LOST, LOST_FRAMES, GUN_FRAMES = (557, 601), range(4, 15), 0x08588368  # As it flies off, which is the GBA's frame for frame.
# The entry of the plane's palette for each of the gun's colors, for its blink.
GUN_ENTRIES = {(248, 248, 248): 1, (208, 208, 176): 2, (160, 160, 128): 2, (120, 120, 88): 3, (80, 80, 48): 4, (40, 40, 8): 6, (0, 0, 0): 6, (248, 216, 144): 7, (216, 168, 104): 8, (176, 128, 64): 8}

MISSILES = ((4, 968, 31, 18), (38, 969, 31, 17), (72, 969, 31, 16), (106, 970, 31, 15), (140, 969, 31, 16), (174, 968, 31, 18))
MISSILE_LEFT, TAIL = -16, -16
FLAMES = ((208, 974, 16, 9), (227, 975, 15, 7), (245, 973, 31, 11), (279, 975, 21, 7))
LEVEL = 3
# The rest is from the player's clip of Metal Slug 3, found in it picture by picture. The smoke of a launch, under the plane and going with it: each picture with its
# place from the plane's, and which one on each step from when the missile shows.
LAUNCH = (((303, 972, 31, 13), -15, -14), ((337, 972, 31, 12), -18, -14), ((371, 972, 35, 12), -22, -14), ((409, 972, 39, 12), -30, -15), ((451, 973, 41, 11), -38, -14),
          ((4, 989, 41, 11), -46, -14), ((48, 989, 37, 10), -52, -14), ((98, 989, 23, 10), -50, -14))
LAUNCH_STEPS = (0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7)
# What the missile leaves: the player's puff of smoke, a frame a step. In the air battle the sky goes by, and the puffs with it.
SMOKE = os.path.join(ROOT, "art", "sprites", "estela de humo.png")
PUFF_BEHIND, PUFF_LINE, PUFF_FEET, PUFF_RISES, AIR_SPEED = -26, 25, 9, 3, (-6, -1.5, -16)  # How fast at first, how much more each step, and the most.
# The cloud that comes out of the cockpit as one leaves, two steps each: columns of the sheet, and what takes a picture's place in it to its place from the plane's. The
# ROM has every other one, and so their places.
CLOUD_ROWS = (1001, 1036)
CLOUD = ((4, 30, 2, -1054), (31, 60, -27, -1054), (62, 87, -56, -1054), (88, 114, -79, -1052), (115, 133, -103, -1050), (134, 160, -128, -1050), (161, 182, -154, -1049),
         (183, 206, -177, -1048), (207, 230, -201, -1047), (231, 252, -225, -1046))
CANOPY = ((4, 944, 24, 21), (31, 941, 21, 20), (55, 936, 21, 22), (79, 933, 21, 26), (103, 932, 20, 26), (126, 932, 20, 26), (149, 934, 19, 24), (171, 935, 20, 23))
CANOPY_AT, CANOPY_SPEED, CANOPY_STEPS = (-2, -44), (-8.3, -3.9), 36  # From the plane's place.
# In flight it has other colors in the clip, light at its edges.
CANOPY_COLORS = {(16, 8, 0): (152, 144, 112), (48, 40, 0): (184, 176, 152), (64, 56, 16): (224, 224, 200), (96, 88, 48): (80, 104, 224), (136, 128, 88): (168, 160, 136),
                 (184, 176, 136): (192, 216, 248)}
PARACHUTE_FRAMES, PARACHUTE = 0x0862968C, {0x77: (202, 1248), 0x76: (179, 1249), 0x75: (151, 1250), 0x74: (126, 1245), 0x73: (90, 1249), 0x72: (51, 1243), 0x71: (4, 1243), 0x70: (473, 1213), 0x6F: (408, 1214),
                                           0x6E: (349, 1205), 0x6D: (292, 1194), 0x6C: (236, 1187), 0x6B: (178, 1182), 0x6A: (119, 1178), 0x69: (62, 1174), 0x68: (4, 1172), 0x67: (223, 1126),
                                           0x66: (168, 1126), 0x65: (113, 1126), 0x64: (59, 1126), 0x63: (4, 1126)}


class Colors:
    """Pixels as slug_bodies.write has them: entries, or colors of the sheet's own with the entry that stands for each."""

    def __init__(self):
        self.own = []

    def of(self, color, entries, stands_for=0):
        color = tuple(int(v) for v in color)
        if entries and color in entries:
            return entries[color]
        if (color, stands_for) not in self.own:
            self.own.append((color, stands_for))
        return FIRST_OWN + self.own.index((color, stands_for))


def pieces(art, top, bottom, right, apart):
    """The stretches of columns with something, and in each only the rows that hold it."""
    found = []
    for x in map(int, np.nonzero(art[top:bottom, :right].any(axis=0))[0]):
        if found and x - found[-1][1] < apart:
            found[-1][1] = x + 1
        else:
            found.append([x, x + 1])
    for left, end in found:
        rows = np.nonzero(art[top:bottom, left:end].any(axis=1))[0]
        yield left, top + int(rows[0]), end - left, int(rows[-1] - rows[0]) + 1


def spanning(art, top, bottom, left, right):
    columns, rows = np.nonzero(art[top:bottom, left:right].any(axis=0))[0], np.nonzero(art[top:bottom, left:right].any(axis=1))[0]
    return left + int(columns[0]), top + int(rows[0]), int(columns[-1] - columns[0]) + 1, int(rows[-1] - rows[0]) + 1


def body(image, art, colors, checks):
    cels = []
    for frame, (left, top) in enumerate(BODY):
        x, y, rom = natives.rom_frame(frame, table=FRAMES)
        rom = rom & 15
        height, width = rom.shape
        best = (-1.0, 0, 0)
        for dy in range(-4, 5):
            for dx in range(-4, 5):
                if left + dx >= 0 and top + dy >= 0:
                    best = max(best, (float((art[top + dy:top + dy + height, left + dx:left + dx + width] == (rom != 0)).mean()), dx, dy))
        score, dx, dy = best
        there, drawn = image[top + dy:top + dy + height, left + dx:left + dx + width], art[top + dy:top + dy + height, left + dx:left + dx + width] & (rom != 0)
        picture, wrong = np.where(drawn, 0, rom).astype(np.uint8), 0
        for py, px in zip(*np.nonzero(drawn)):
            color, entry = tuple(int(v) for v in there[py, px]), int(rom[py, px])
            picture[py, px] = colors.of(DARK, None, 6) if color == DARK else ENTRIES.get(color, entry)
            wrong += (6 if color == DARK else ENTRIES.get(color)) != entry
        checks.append(("body", hex(frame), round(score, 4), dx, dy, "other colors", wrong))
        cels.append((x, y, picture))
    return cels


def gun(image, art, colors, checks):
    """Rows of 32 angles, counted to the left from the right: at rest, the four of a shot, and the 11 as it flies off, the same at any angle."""
    def coded(left, top, width, height, entries, but=()):
        picture = np.zeros((height, width), np.uint8)
        for y, x in zip(*np.nonzero(art[top:top + height, left:left + width])):
            color = tuple(int(v) for v in image[top + y, left + x])
            if color not in but:
                color = color if entries else FIRE_BLUE.get(color, color)
                picture[y, x] = colors.of(color, None, entries.get(color, 0) if entries else 0)
        return picture

    size, middle = 160, 80
    rest, fires = {}, {}
    first = art.copy()
    first[GUNS[1][0]:, :270] = False  # The first row's barrels that point down reach the second one's height, further to the right.
    boxes = [box for top, bottom, count in GUNS for box in list(pieces(first if count > 10 else art, top, bottom, 530 if count > 10 else 270, 2))[:count]]
    if len(boxes) != ANGLES:
        raise SystemExit(f"slug_flyer: {len(boxes)} guns, not {ANGLES}")
    for n, (left, top, width, height) in enumerate(boxes):
        angle = (RIGHT - n) % ANGLES
        turn = angle * 2 * math.pi / ANGLES
        x, y = BALL if math.cos(turn) > -1e-9 else width - 1 - BALL, BALL if math.sin(turn) < 1e-9 else height - 1 - BALL
        rest[angle] = (-x, -y, coded(left, top, width, height, GUN_ENTRIES))
    for kind, (top, bottom) in enumerate(FIRES):
        found = list(pieces(art, top, bottom, FIRE_RIGHT, FIRES_APART[kind])) if kind < len(FIRES_APART) else [spanning(art, top, bottom, *ends) for ends in zip(LAST_FIRES, LAST_FIRES[1:])]
        if len(found) != FIRE_ANGLES:
            raise SystemExit(f"slug_flyer: {len(found)} fires in row {kind}, not {FIRE_ANGLES}")
        for n, (left, high, width, height) in enumerate(found):
            angle = (RIGHT - n) % ANGLES
            turn = angle * 2 * math.pi / ANGLES
            there = image[high:high + height, left:left + width]
            # The barrel's end is at the bottom, and white is also in the fire, so only what is by a darker one counts.
            tip = np.array([[tuple(int(v) for v in there[y, x]) in TIP[:5] for x in range(width)] for y in range(height)])
            ys, xs = np.nonzero(tip)
            checks.append(("fire", kind, n, "tip", round(float(xs.mean()), 1), round(float(ys.mean()), 1), width, height))
            x = round(MUZZLE * math.cos(turn) - float(xs.mean()))
            y = round(-MUZZLE * math.sin(turn) - float(ys.mean()))
            square = np.zeros((size + 1, size + 1), np.uint8)
            picture = coded(left, high, width, height, None, TIP[:5])
            square[middle + y:middle + y + height, middle + x:middle + x + width] = picture
            for quarter in range(4):
                fires[kind, (angle + quarter * 8) % ANGLES] = np.rot90(square, quarter)
    rows = [[rest[angle] for angle in range(ANGLES)]]
    for kind in range(len(FIRES)):
        row = []
        for angle in range(ANGLES):
            whole, (x, y, picture) = fires[kind, angle].copy(), rest[angle]
            place = whole[middle + y:middle + y + picture.shape[0], middle + x:middle + x + picture.shape[1]]
            place[picture != 0] = picture[picture != 0]
            x, y, picture = slugs.trimmed(whole)
            row.append((x - middle, y - middle, picture))
        rows.append(row)
    lost = list(pieces(art, *LOST, 510, 3))
    solid = [box for box in lost if box[2] > 15]
    if len(solid) != len(LOST_FRAMES):
        raise SystemExit(f"slug_flyer: {len(solid)} of the gun flying off")
    for frame, (left, top, width, height) in zip(LOST_FRAMES, solid):
        x, y, rom = natives.rom_frame(frame, table=GUN_FRAMES)
        picture = coded(left, top, width, height, GUN_ENTRIES)
        score, x, y = slugs.same_place(picture, x, y, rom)
        checks.append(("lost", frame, round(score, 3), x, y, picture.shape, rom.shape))
        rows.append([(x, y, picture)] * ANGLES)
    return rows


def effects(whole, art):
    codes = japanese.codes_of(whole, art)

    def box(left, top, width, height):
        return codes[top:top + height, left:left + width]

    cels, sets = [], {}

    def add(name, pictures):
        sets[name] = list(range(len(cels), len(cels) + len(pictures)))
        cels.extend(pictures)

    def played(name):
        sets[name].insert(0, sets[name][0])  # msa::sheet_effect goes on to the second as it shows the first time.

    # The missile at each tilt with no flame and with each of the four.
    missiles = []
    for tilt, body in enumerate(MISSILES):
        for flame in (None, *FLAMES):
            square = np.zeros((40, 80), np.uint16)
            if flame is not None:
                y = 20 - flame[3] // 2 + tilt - LEVEL
                square[y:y + flame[3], 60 + TAIL - flame[2]:60 + TAIL] = box(*flame)
            y, picture = 20 - body[3] // 2, box(*body)
            place = square[y:y + body[3], 60 + MISSILE_LEFT:60 + MISSILE_LEFT + body[2]]
            place[picture != 0] = picture[picture != 0]
            x, y, picture = slugs.trimmed(square)
            missiles.append((x - 60, y - 20, picture))
    add("missile", missiles)
    add("launch", [(x, y, box(*b)) for b, x, y in LAUNCH])
    sets["launch"] = [sets["launch"][n] for n in LAUNCH_STEPS]
    played("launch")
    puffs = []
    if os.path.exists(SMOKE):
        strip = np.array(Image.open(SMOKE).convert("RGBA"))
        smoke = np.abs(strip[:, :, :3].astype(int) - (0, 248, 0)).sum(axis=2) >= 12  # Some of its green is a shade off.
        shades = japanese.codes_of(strip, smoke)
        for left, top, width, height in pieces(smoke, 0, strip.shape[0], strip.shape[1], 2):
            puffs.append((PUFF_BEHIND - width // 2, top - PUFF_LINE + PUFF_FEET - len(puffs) // PUFF_RISES, shades[top:top + height, left:left + width]))
    if not puffs:
        puffs = [(0, 0, np.zeros((1, 1), np.uint16))]
    for name, speed in (("trail", (0, 0, 0)), ("trailair", AIR_SPEED)):
        gone = [round(sum(max(speed[2], speed[0] + speed[1] * step) for step in range(n))) for n in range(len(puffs))]
        add(name, [(x + gone[n], y, picture) for n, (x, y, picture) in enumerate(puffs)])
        played(name)
    top, bottom = CLOUD_ROWS
    clouds = []
    for left, right, dx, dy in CLOUD:
        x, y, picture = slugs.trimmed(codes[top:bottom, left:right])
        clouds.append((left + x + dx, top + y + dy, picture))
    add("cloud", clouds)
    light = whole.copy()
    for color, other in CANOPY_COLORS.items():
        light[(whole[:, :, :3] == color).all(axis=2), :3] = other
    codes, flight = japanese.codes_of(light, art), []
    for step in range(CANOPY_STEPS):
        b = CANOPY[step // 2 % len(CANOPY)]
        flight.append((round(CANOPY_AT[0] + CANOPY_SPEED[0] * step - b[2] / 2), round(CANOPY_AT[1] + CANOPY_SPEED[1] * step - b[3] / 2), box(*b)))
    codes = japanese.codes_of(whole, art)
    add("canopy", flight)
    played("canopy")
    shutes = []
    for frame in sorted(PARACHUTE):
        x, y, rom = natives.rom_frame(frame, table=PARACHUTE_FRAMES)
        left, top = PARACHUTE[frame]
        shutes.append((x, y, np.where((rom & 15) != 0, box(left, top, rom.shape[1], rom.shape[0]), 0).astype(np.uint16)))
    add("chute", shutes)
    return cels, sets


def main():
    if not os.path.exists(SHEET):
        for target in (TARGET, GUN_TARGET, FX_TARGET):
            if os.path.exists(target):
                os.remove(target)
        print("slug_flyer: no sheet, nothing written")
        return
    sources, targets = (SHEET, *([SMOKE] if os.path.exists(SMOKE) else []), __file__, natives.__file__, slug_bodies.__file__, slugs.__file__, japanese.__file__), (TARGET, GUN_TARGET, FX_TARGET)
    if len(sys.argv) == 1 and all(os.path.exists(target) and os.path.getmtime(target) >= max(map(os.path.getmtime, sources)) for target in targets):
        return
    whole = np.array(Image.open(SHEET).convert("RGBA"))
    art = whole[:, :, 3] >= 128
    for back in BACKS:
        art &= ~(whole[:, :, :3] == back).all(axis=2)
    image, checks = whole[:, :, :3], []
    colors = Colors()
    cels = body(image, art, colors, checks)
    slug_bodies.write(TARGET, FRAMES, (0,), np.arange(len(cels)).reshape(-1, 1), cels, colors.own)
    colors = Colors()
    rows = gun(image, art, colors, checks)
    guns = [cel for row in rows for cel in row]
    slug_bodies.write(GUN_TARGET, FRAMES, range(ANGLES), np.arange(len(guns)).reshape(len(rows), ANGLES), guns, colors.own)
    fx, sets = effects(whole, art)
    japanese.write(FX_TARGET, fx, {}, sets)
    print(f"slug_flyer: {len(cels)} frames, a gun of {len(rows)} rows, " + ", ".join(f"{name} {len(frames)}" for name, frames in sets.items()))
    if "--check" in sys.argv:
        for check in checks:
            print(*check)
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], rows, colors.own, fx)


def preview(out, rows, own, fx):
    box = 110
    sheet = Image.new("RGB", (box * 16, box * (10 + len(fx) // 16 + 1)), (60, 60, 90))

    def put(n, cel, color_of):
        left, top, picture = cel
        ox, oy = n % 16 * box + box // 2, n // 16 * box + box // 2
        for y, x in zip(*np.nonzero(picture)):
            at = (ox + left + int(x), oy + top + int(y))
            if 0 <= at[0] < sheet.width and 0 <= at[1] < sheet.height:
                sheet.putpixel(at, color_of(int(picture[y, x])))

    for r in range(5):
        for angle in range(0, ANGLES):
            put(r * 32 + angle, rows[r][angle], lambda c: own[c - FIRST_OWN][0])
    for n, cel in enumerate(fx):
        put(160 + n, cel, lambda c: ((c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3))
    sheet.save(out)


if __name__ == "__main__":
    main()
