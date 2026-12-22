"""The slugs, from the player's sheets, for src/mods/slugs.cpp: build/slugs.bin. So far the SV-001's effects.

art/sprites/vehiculos/Metal Slug.png is The Huntress's sheet of the tank, 19,513 rows, on a light blue, with titles. Its guns and effects are near its end:

"VULCAN", "IDLE", the gun at 32 angles, from up to the left and going right, and "SHOOTING", each of those with the four pictures of its flash: a ball, a
leaf, a thin one and a last streak. The GBA has one gun and two flashes, and turns them by itself, in those same 32 angles. The sets "gun", "gunball",
"gunleaf", "gunthin" and "gunstrk" are 32 each by the game's angle, from the right and to the left of it. All go by the middle of the gun's ball, which
is the point the GBA turns it around. "gunlost" is "DESTROYED", the gun as it flies off with the tank lost: the GBA's frames 4 to 14, pixel for pixel but
for two colors. The gun's grays and the flash's blues are the entries of the tank's palette, 120, so the red tank's and the game's blink go by theirs.

"SFX", "MSX", what a bullet does where it ends, 10 pictures each: "hitfloor" on the ground, "hitceil", that upside down, "hitwall" on a wall ahead of one
going right, and "hitbody" on who it hits. The GBA has 5 and 4.

"CANNON SFX", the flash and the smoke of the cannon, 16 pictures, in five rows, for flat ground and for the slopes that tools/slug_bodies.py tells of: the sets
"cann0" to "cann18", one for each lie of the ground there. The flat ones are the GBA's, which shows 10 of its 16, each where the GBA has it. "MIDAIR CANNON SFX", a flash with no smoke, "cannair", the GBA's 0x12, 0x10 and 0x11.

"CANNON SHELL", at 9 angles, from up to the right, in 10 heats, from cold to white. The GBA has the cold one alone and turns it. "shell" is 10 for each of
the 32 angles of a turn, as the gun's; those that go down are the ones that go up, upside down, as the arcade has them (found in the player's clip).

"OTHER SFX", the first row, a cloud of dust that rises behind the tracks, "dust": the 16 pictures, of which the arcade shows one of every two, each where
the player's clip has it from the first.

  python -I tools/slugs.py [--preview OUT.png] [--check]
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image, ImageDraw

import japanese
import natives
import slug_bodies
import sprite_art
import weapon_fx

Image.MAX_IMAGE_PIXELS = None
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "Metal Slug.png")
TARGET = os.path.join(ROOT, "build", "slugs.bin")
FIRST_ROW = 15300  # What is read of the sheet, whose rows are written here from there.
BACK, CELL_BACK = (153, 217, 234), (112, 146, 190)  # The sheet's, and that of the boxes some of its pictures are in.
# The tank's palette, in 5 bits: the entries that the gun and its flash have.
ENTRIES = {(31, 31, 31): 1, (24, 24, 20): 2, (18, 18, 14): 3, (13, 13, 9): 4, (8, 8, 4): 5, (3, 3, 0): 6,
           (26, 30, 30): 10, (21, 30, 31): 11, (17, 29, 31): 12, (12, 26, 30): 13, (9, 23, 31): 14, (7, 20, 30): 15}

ANGLES, FIRST_ANGLE = 32, 12  # Of a turn, to the left from the right, and the sheet's first.
IDLE, SHOOTING = (6, 45), (62, 851)
ALIKE = 0.8  # A gun with a flash is the same gun, but for a few pixels that the flash is over.
FLASHES = ("gunball", "gunleaf", "gunthin", "gunstrk")
LOST, LOST_FRAMES = (917, 958), range(4, 15)
GUN_FRAMES, TANK_FRAMES = 0x08588368, 0x084B7508
CANNON, CANNONS, CANNON_AIR, AIR_MIDDLE = (2240, 2288), 16, (2879, 2914), (1.5, -2.5)
FLOOR, WALL, BODY, HITS = (3297, 16, 32), (3331, 32, 16), (3349, 16, 16), 10  # Each row's top and the size of its boxes.
SHELL, SHELL_SIZE, SHELL_ANGLES, HEATS = 3467, 16, 9, 10
LOOSE, LEAST_CLOUD = 3, 300
CANNON_SLOPES = {10: (2294, 2348), 32: (2354, 2415), -10: (2421, 2475), -32: (2481, 2550)}  # By the lie of the ground, as slug_bodies.py has it.
BOXES_LEFT, BOXES_APART = 10, 2
DUST, DUSTS, DUST_LEFT = (3994, 4022), 16, (0, -1, -3, -5, -8, -10, -11, -12, -12, -12, -12, -11, -11, -11, -11, -11)
DUST_SHOWN = (0, 1, 3, 5, 7, 9, 11, 13, 15)  # A step each.
EFFECTS = ("hitfloor", "hitceil", "hitwall", "hitbody", "dust")


def groups(art, top, bottom, right, apart):
    """A row's pictures by its empty columns, those with so many between them."""
    found = []
    for x in np.nonzero(art[top:bottom, :right].any(axis=0))[0]:
        if found and x - found[-1][1] < apart:
            found[-1][1] = int(x) + 1
        else:
            found.append([int(x), int(x) + 1])
    return found


def trimmed(picture):
    """What a picture draws, and where that starts in it."""
    ys, xs = np.nonzero(picture)
    return int(xs.min()), int(ys.min()), picture[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def boxes(codes, top, width, height, count):
    return [codes[top:top + height, x:x + width] for x in range(BOXES_LEFT, BOXES_LEFT + count * (width + BOXES_APART), width + BOXES_APART)]


def ball_middle(picture, disc):
    """Where the middle of the gun's ball is: where a disc of its size falls all on the gun."""
    size = disc.shape[0]
    wide = np.pad(picture != 0, size)
    best = max((int((wide[y:y + size, x:x + size] & disc).sum()) - int((wide[y:y + size, x:x + size] & ~disc).sum()), -y, -x)
               for y in range(wide.shape[0] - size + 1) for x in range(wide.shape[1] - size + 1))
    return -best[2] - size + size // 2, -best[1] - size + size // 2


def same_place(picture, left, top, rom, reach=6):
    """Where a picture falls best on a frame of the GBA, by their shapes."""
    size = 160
    there = np.zeros((size, size), bool)
    there[40:40 + rom.shape[0], 40:40 + rom.shape[1]] = rom != 0
    best = (-1.0, 0, 0)
    for y in range(40 - reach - 4, 41 + reach):
        for x in range(40 - reach - 24, 41 + reach):
            here = np.zeros((size, size), bool)
            here[y:y + picture.shape[0], x:x + picture.shape[1]] = picture != 0
            best = max(best, (float((here & there).sum() / (here | there).sum()), x, y))
    return best[0], left + best[1] - 40, top + best[2] - 40


def gun(codes, art, cels):
    disc = natives.rom_frame(1, table=GUN_FRAMES)[2][:, :13] != 0
    disc[:, 12] = disc[:, 0]  # Where its barrel comes out.
    row = groups(art, *IDLE, codes.shape[1], 3)
    if len(row) != ANGLES:
        sys.exit(f"slugs: {len(row)} guns and not {ANGLES}")
    parts = weapon_fx.pieces(art[:, :600], *SHOOTING)
    for i, (start, end) in enumerate(row):
        angle = (FIRST_ANGLE - i) % ANGLES
        _, _, picture = trimmed(codes[IDLE[0]:IDLE[1], start:end])
        x, y = ball_middle(picture, disc)
        cels["gun", angle] = (-x, -y, picture)
        # The same gun, pixel for pixel, four times in its row of those shooting, each with its flash.
        area = codes[SHOOTING[0]:SHOOTING[1], :600]
        score = match(area, picture)
        ys, xs = np.nonzero(score >= ALIKE)
        places = sorted((int(b), int(a) + SHOOTING[0]) for a, b in zip(ys, xs) if score[a, b] == score[max(0, a - 3):a + 4, max(0, b - 3):b + 4].max())
        if len(places) != len(FLASHES):
            sys.exit(f"slugs: the gun at {angle} is {len(places)} times among those shooting: {places}")
        way = 2 * np.pi * angle / ANGLES
        ahead = (np.cos(way), -np.sin(way))
        for name, (left, top) in zip(FLASHES, places):
            cels[name, angle] = [left + x, top + y, picture, left, top]
    # What is on each piece: a gun with its flash, or the loose pixels of one, which go with the gun they are ahead of.
    guns = [(key, value) for key, value in cels.items() if key[0] in FLASHES]
    masks = {key: [] for key, _ in guns}
    for ys, xs in ((p[0], p[1]) for p in parts):
        inside = [key for key, (mx, my, *_) in guns if ((xs == mx) & (ys == my)).any()]
        if not inside:
            def far(entry):
                (name, angle), (mx, my, *_) = entry
                way = 2 * np.pi * angle / ANGLES
                x, y = xs.mean() - mx, ys.mean() - my
                along, aside = x * np.cos(way) - y * np.sin(way), abs(x * np.sin(way) + y * np.cos(way))
                return aside * 4 + along if along > 0 else 1e9
            inside = [min(guns, key=far)[0]]
        for key in inside[:1]:
            masks[key].append((ys, xs))
    for key, (mx, my, *_) in guns:
        out = np.zeros_like(codes[:, :600])
        for ys, xs in masks[key]:
            out[ys, xs] = codes[ys, xs]
        x, y, picture = trimmed(out)
        cels[key] = (x - mx, y - my, picture)


def match(area, picture):
    """How much a picture is in another, at each place."""
    ys, xs = np.nonzero(picture)
    rows, columns = area.shape[0] - picture.shape[0] + 1, area.shape[1] - picture.shape[1] + 1
    there = np.zeros((rows, columns))
    for y, x in zip(ys, xs):
        there += area[y:y + rows, x:x + columns] == picture[y, x]
    return there / len(ys)


def cannon_set(lie):
    return f"cann{slug_bodies.LIES.index(lie)}"


def cannon_row(codes, art, top, bottom):
    """The flash and the smoke of one row, 16 pictures."""
    parts = weapon_fx.pieces(art[:, :1000], top, bottom)
    bodies = sorted((p for p in parts if p.shape[1] > LEAST_CLOUD), key=lambda p: p[1].min())
    # A cloud's tail and what has come loose of it lie to its left, after the cloud before; the last one is all loose.
    ends = [int(p[1].max()) + LOOSE for p in bodies]
    if len(bodies) != CANNONS - 1:
        sys.exit(f"slugs: {len(bodies)} clouds of the cannon at {top} and not {CANNONS - 1}")
    clouds = [np.zeros_like(codes[:, :1000]) for _ in range(CANNONS)]
    for part in parts:
        ys, xs = part[0], part[1]
        cloud = clouds[sum(1 for end in ends if xs.mean() > end)]
        cloud[ys, xs] = codes[ys, xs]
    return [trimmed(cloud)[2] for cloud in clouds]


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("slugs: no sheet, nothing written")
        return
    if len(sys.argv) == 1 and os.path.exists(TARGET) and os.path.getmtime(TARGET) >= max(map(os.path.getmtime, (SHEET, __file__, natives.__file__, slug_bodies.__file__, weapon_fx.__file__, japanese.__file__))):
        return  # Some seconds, and nothing of it has changed.
    whole = Image.open(SHEET)
    image = np.array(whole.crop((0, FIRST_ROW, 1100, whole.height)).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == BACK).all(axis=2) & ~(image[:, :, :3] == CELL_BACK).all(axis=2)
    codes = japanese.codes_of(image, art)
    tank = codes.copy()
    for (r, g, b), entry in ENTRIES.items():
        tank[codes == (0x8000 | r | g << 5 | b << 10)] = 0x4000 | entry
    cels, checks = {}, []
    gun(tank, art, cels)

    row = groups(art, *LOST, 510, 2)
    solid = [part for part in row if part[1] - part[0] > 15]
    for n, frame in enumerate(LOST_FRAMES):
        # The sparks with the picture they are nearer to.
        left = 0 if n == 0 else (solid[n - 1][1] + solid[n][0]) // 2
        right = 510 if n + 1 == len(solid) else (solid[n][1] + solid[n + 1][0]) // 2
        _, _, picture = trimmed(tank[LOST[0]:LOST[1], left:right])
        x, y, rom = natives.rom_frame(frame, table=GUN_FRAMES)
        score, x, y = same_place(picture, x, y, rom)
        checks.append(("gunlost", n, score))
        cels["gunlost", n] = (x, y, picture)

    for name, spec, place in (("hitfloor", FLOOR, (-8, -32)), ("hitwall", WALL, (-32, -8)), ("hitbody", BODY, (-8, -8))):
        for n, picture in enumerate(boxes(codes, *spec, HITS)):
            x, y, picture = trimmed(picture)
            cels[name, n] = (place[0] + x, place[1] + y, picture)
    for n in range(HITS):
        x, y, picture = cels["hitfloor", n]
        cels["hitceil", n] = (x, -(y + picture.shape[0]), picture[::-1])

    clouds = cannon_row(codes, art, *CANNON)
    for n, picture in enumerate(clouds):
        x, y, rom = natives.rom_frame(n, table=TANK_FRAMES)
        score, x, y = same_place(picture, x, y, rom)
        checks.append(("cannon", n, round(score, 3), x, y, picture.shape, rom.shape))
        cels[cannon_set(0), n] = (x, y, picture)
    # On a slope, where the first ones fall best once turned, and between those four, turned from the nearest.
    slopes = {0: [cels[cannon_set(0), n] for n in range(CANNONS)]}
    values = [0] + sorted(set(np.unique(np.concatenate([p.ravel() for p in clouds]))) - {0})
    for lie, rows in CANNON_SLOPES.items():
        slopes[lie] = []
        for n, picture in enumerate(cannon_row(codes, art, *rows)):
            x, y, small = slopes[0][n][0], slopes[0][n][1], np.searchsorted(values, slopes[0][n][2]).astype(np.uint8)
            score, x, y = slug_bodies.placed(np.searchsorted(values, picture).astype(np.uint8), slug_bodies.turned((x, y, small), lie), first_own=255)
            checks.append(("cannon", lie, n, round(score, 3), x, y))
            slopes[lie].append((x, y, picture))
    for lie in slug_bodies.LIES:
        near = min(slopes, key=lambda whole: abs(whole - lie))
        for n, (x, y, picture) in enumerate(slopes[near]):
            if near != lie:
                x, y, small = slug_bodies.cut(slug_bodies.turned((x, y, np.searchsorted(values, picture).astype(np.uint8)), lie - near))
                picture = np.array(values, np.uint16)[small]
            cels[cannon_set(lie), n] = (x, y, picture)
    for n, (start, end) in enumerate(groups(art, *CANNON_AIR, 200, 3)):
        _, _, picture = trimmed(codes[CANNON_AIR[0]:CANNON_AIR[1], start:end])
        cels["cannair", n] = (round(AIR_MIDDLE[0] - picture.shape[1] / 2), round(AIR_MIDDLE[1] - picture.shape[0] / 2), picture)

    for row in range(SHELL_ANGLES):
        for heat, picture in enumerate(boxes(codes, SHELL + row * (SHELL_SIZE + BOXES_APART), SHELL_SIZE, SHELL_SIZE, HEATS)):
            up = SHELL_ANGLES - 1 - row
            for angle, drawn in ((up, picture), (-up, picture[::-1]), (ANGLES // 2 - up, picture[:, ::-1]), (ANGLES // 2 + up, picture[::-1, ::-1])):
                x, y, shape = trimmed(drawn)
                cels["shell", angle % ANGLES * HEATS + heat] = (x - SHELL_SIZE // 2, y - SHELL_SIZE // 2, shape)
    row = groups(art, *DUST, 420, 5)
    row[DUSTS - 1][1] = row[-1][1]  # The last one is only a few loose pixels.
    for n, (start, end) in enumerate(row[:DUSTS]):
        x, y, picture = trimmed(codes[DUST[0]:DUST[1], start:end])
        cels["dust", n] = (DUST_LEFT[n] + x, y - (DUST[1] - DUST[0]) + 1, picture)
    if "--check" in sys.argv:
        for check in checks:
            print(*check)
    names = list(dict.fromkeys(name for name, _ in cels))
    keys = [(name, i) for name in names for i in sorted(i for n, i in cels if n == name)]
    used = [cels[key] for key in keys]
    sets = {name: [keys.index((name, i)) for i in sorted(i for n, i in cels if n == name)] for name in names}
    sets["dust"] = [sets["dust"][i] for i in DUST_SHOWN]
    for name in (*EFFECTS, *map(cannon_set, slug_bodies.LIES)):
        sets[name].insert(0, sets[name][0])  # msa::sheet_effect goes on to the second as it shows the first time.
    japanese.write(TARGET, used, {}, sets)
    print("slugs:", ", ".join(f"{name} {sum(1 for key in cels if key[0] == name)}" for name in names))
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels)


def preview(out, cels):
    names, box, high = list(dict.fromkeys(name for name, _ in cels)), 110, 110
    colors = [tuple(int(v) for v in c[:3]) for c in sprite_art.palette_with_changes(0x120)]
    sheet = Image.new("RGB", (box * 16 + 60, high * sum(max(i for n, i in cels if n == name) // 16 + 1 for name in names if name != "shell") + 40 * 8), (40, 40, 60))
    draw = ImageDraw.Draw(sheet)
    row = 0
    for name in names:
        numbers = sorted(i for n, i in cels if n == name)
        across, h, per = (16, high, box) if name != "shell" else (40, 40, 40)
        for i in numbers:
            left, top, picture = cels[name, i]
            ox, oy = 60 + i % across * per + per // 2, row + i // across * h + h // 2 + (30 if (name in ("hitfloor", "dust") or name.startswith("cann")) else 0)
            if name.startswith("cann"):
                ox, oy = ox - 40, oy + 20
            for y, x in zip(*np.nonzero(picture)):
                c = int(picture[y, x])
                at = (ox + left + int(x), oy + top + int(y))
                if 0 <= at[0] < sheet.width and 0 <= at[1] < sheet.height:
                    sheet.putpixel(at, colors[c & 15] if c & 0xC000 == 0x4000 else ((c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3))
            sheet.putpixel((ox, oy), (255, 0, 255))
        draw.text((2, row + 10), name, fill=(255, 255, 0))
        row += (numbers[-1] // across + 1) * h
    sheet.save(out)


if __name__ == "__main__":
    main()
