"""The weapons' shots, from the player's sheet, for src/mods/weapon_fx.cpp: build/weapon_fx.bin.

art/sprites/fx.png is Gussprint's sheet of every weapon's effects of the series, on green, with titles. So far:

The heavy machine gun's bullet. The sheet's first row, "HEAVY MACHINEGUN SFX Normal", has it at 17 angles, from flying to the right to flying down, a
64th of a turn apart, and says that the rest are those turned by 90 degrees. Its first picture is the GBA's own frame, 0x086EF3AE, pixel for pixel, in
the arcade's colors: the GBA has only that one and turns it by itself. The set "hmg" is the 64 of a turn, from the right and to the left of it, as the
game counts a bullet's angle, each with the middle of its box where the GBA's frame has it.

The slugs' gun fires that very bullet on the GBA. In the arcade its own are blue: art/sprites/vehiculos/Metal Slug.png, The Huntress's sheet, has them
near its end, "PROJECTILES", "MS2", the same 17 shapes in other colors. The set "vulcan" is those, or without that sheet the machine gun's. Under
them, "UNUSED", are the Slug Flyer's, small and oval, which turn as they fly: "flyer".

The rocket launcher's rocket. The sheet's "ROCKET LAUNCHER SFX Normal" has 8 pictures of it: four poses, level and three with its nose up, each with a
long and a short flame. The GBA's frames 175 to 182 of the shots' table, 0x086F4D54, are those with the flame cut short, and 196 the rocket alone, with
no flame, which the sheet lacks: its first picture's last 24 columns. Each goes with its nose where the GBA's is, 16 ahead of the point, and at the GBA's
height. The sets "rocket", "rocketup" and "rocketdn" have the nine, in that order, level, turned a quarter to go up, and that upside down, which is
how the GBA draws the one going down. The round ones under them in the sheet are the fat soldier's, and are not used. "rktrail" is the 16 puffs of
"the trail of smoke the rockets use", each by its middle, a row up every 3 steps as the Bradley's.

The shotgun's blast. The GBA's 13 frames of it, 208 to 220 of that table, are the sheet's "SHOTGUN SFX Normal" pixel for pixel, and 221 to 233 the same
turned to go up. Their palette, 034, is the one the sheet calls "MS5 Palette", gray smoke; next to it the sheet has the "Original Palette", the one of
the first games, brown smoke and a deeper fire, color for color in the same order. The set "shotgun" is the GBA's 26 frames in the original palette's
colors, each where the GBA has it, and "shotgdn" the 13 that go up, upside down, for the shot down.

The laser. The GBA's frames 45 to 78, its ball, its beam and what is left of them as they fade, are the sheet's "LASER GUN SFX Normal" but for the shading
of the ball, in red, green and blue. The sheet gives four palettes of three shades, those and yellow, each beam in one: the set "laser" is the 34 frames in
each of the four, one after the other. What it does to who it hits has 3 frames on the GBA, in blue, and 6 in the sheet, some of them the flat shape of
the one before, in four palettes too, an orange, a green, a blue and a yellow one: the set "splash", 6 in each. Up and down are those turned.

The enemy chaser's missile, "ENEMY CHASER SFX Normal": two pictures, which are the GBA's frames 275 and 276 with their flame whole. The GBA turns them
by itself to any angle, and the sheet has no other, so they are turned here, at 64 angles, from a copy enlarged by its edges, which keeps the outline
clean: "chaser" has the first and then the second.

The iron lizard, "IRON LIZARD SFX Normal/Big": four pictures thrown up, the GBA's 291 to 294, and five rows by how the ground is, steep up, up, flat, down
and steep down. Each starts with the one falling, the GBA's 285, then lands, sinking on its wheels, 8 or 9 pictures, then its engine lights, 4, and runs
with the last 2, which are the GBA's 289 and 290 with their flame whole. The set "lizard" is the falling one, the four up, and 8 for each row: sunk, up
again, the 4 and the 2. "lizarddn" is the first thrown up, upside down. On a slope the middle of what touches the ground goes where it is on the flat.
The bombs with legs after it are the fat soldier's, and are not used.

The drop shot, "DROP SHOT SFX Normal": the GBA's 281 to 284, pixel for pixel, in the sheet's colors. The super grenade: 277 and 278, with the first one's
flame whole, 13 columns longer; 279 and 280 are those going up, which the GBA has turned, two pixels further on.

The grenade, "StielhandGrenade": 16 pictures, half a turn to the right, and the other half is those upside down and from behind: "stick" is the 32. The GBA
has one frame, 315, and turns it. The fire bomb, "FIRE BOMB SFX Normal": 16 pictures, a turn to the right, the first the GBA's 235 pixel for pixel, of which
it has four with other flames and turns them: "firebomb". Where each goes is where its shape fits best that frame turned (looked for by hand once).

The crate that the capsules come out of, "the containers where you can find those weapon capsules": 11 pictures. The GBA has 7, of the table of food and
the like: its first three are the sheet's first, second and fourth pixel for pixel, in fewer colors, and the rest are cut. They go in its animations 0 and
2 of 0x087589D8, in the game's time: whole, and two for each wait as it breaks.

The big weapons (src/mods/big_weapons.cpp). "bighmg" is the heavy machine gun's, "Big/Heavy Machinegun Deluxe": 9 angles, a 32nd of a turn apart. The balls before
them grow, and are not used. "bigrkt", "bigrktup" and "bigrktdn" are the thick rocket, eight pictures that go with the normal one's by their order, and the
normal one alone as it leaves, as the wiki tells. The sheet calls that row "Nuke 'Em" and the round ones "Big", but its capsule there is the big one's, and
the wiki says those are the fat soldier's. Its 31 pictures with no flame, turned, are not used. "bigshot" and "bigshotd" are the shotgun's, "SHOTGUN SFX(Big)
Normal", 13 pictures as the normal one's, in the sheet's "Original Palette", each where the player's clip has it; "bshend", "bshendup" and "bshenddn" are its last
pictures, from the 8th on, two steps each, played apart as they outlast the GBA's shot, for which "blank" is drawn then. "biglas" and "bigspl" and theirs up and down are the laser's: the sheet has its ball, a stretch of its beam and what it
does to who it hits, and as it goes out it is the normal one, by the clip.

"ring" is what opens where a capsule was taken, "the SFX that plays after picking up a capsule", which the GBA does not have.

  python -I tools/weapon_fx.py [--preview OUT.png] [--check]
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "fx.png")
TARGET = os.path.join(ROOT, "build", "weapon_fx.bin")
SLUG = os.path.join(ROOT, "art", "sprites", "vehiculos", "Metal Slug.png")
HMG = (0, 38, 0, 396, 17)  # Its row: top, bottom, left, right, and how many.
VULCAN, SLUG_BACK = (18347, 18379, 0, 460, 17), (153, 217, 234)
FLYER, FLYER_BACK, FLYER_APART, FLYER_CELL = (10, 18396), (112, 146, 190), 18, 16  # The Slug Flyer's: five angles, the largest row, in boxes.
# That sheet has them in orange, from a version of the game that did not use them, and in the player's clip of Metal Slug 3 they are blue, as its other bullets.
FLYER_BLUE = {(224, 128, 48): (56, 160, 248), (240, 168, 72): (80, 184, 248), (240, 200, 120): (104, 208, 248), (248, 224, 152): (136, 232, 248), (248, 240, 184): (176, 240, 248),
              (248, 240, 224): (216, 240, 248)}
FLYER_TURNS = 8
TURN = 64  # Pictures in a turn.
ROCKET, ROCKET_FRAMES, ROCKET_ALONE, SHOTS = (249, 263, 0, 396, 8), range(175, 183), 196, 0x086F4D54
ROCKET_NOSE, ROCKET_BODY = 16, 24  # Where the GBA's frames end to the right of the point, and how long the rocket is without its flame.
TRAIL, TRAIL_FEET, TRAIL_RISES = (456, 486, 0, 300, 16), 5, 3
LASER, LASER_LEVELS = range(45, 79), ((8, 13, 6), (9, 14, 11), (10, 15, 12))  # Its frames, and their palette's entries for each shade.
LASER_ALIKE = {45: (5, 3196), 49: (5, 3196), 50: (5, 3196), 46: (36, 3198), 51: (36, 3198)}  # The balls, whose shading is the sheet's.
LASER_SWATCH, SPLASH_SWATCH = ((177, 183, 189), (3192, 3198, 3204, 3210)), (range(489, 530, 6), (3222, 3228, 3234, 3240))
# Each splash's columns, and where it goes: the third is the GBA's 44 but for a column, and the others where their shapes fit it, the GBA's others and each other.
SPLASH_ROWS, SPLASH = (3219, 3248), ((5, 44, -3, -13), (47, 84, -3, -13), (87, 121, -1, -14), (124, 156, 1, -14), (159, 196, -2, -13), (199, 237, -2, -13))
CHASER, CHASER_PLACES, ENLARGED = (3403, 3414, 0, 66, 2), ((-19, -5), (-16, -3)), 3
LIZARD = (3419, 3757)  # The rows of all its pictures, and then each row's: top, bottom and right, in the order they go on.
LIZARD_ROWS = {"thrown": [(3420, 3452, 120)], "steep up": [(3454, 3516, 605)], "up": [(3517, 3555, 605), (3556, 3581, 100)],
               "flat": [(3584, 3617, 605), (3620, 3645, 200)], "down": [(3646, 3679, 605), (3680, 3704, 52)], "steep down": [(3695, 3757, 605)]}
LIZARD_COUNTS = {"thrown": 4, "steep up": 15, "up": 15, "flat": 16, "down": 15, "steep down": 15}
DROP, DROP_FRAMES = (3917, 3939, 0, 66, 4), range(281, 285)
SUPER, SUPER_NOSE, SUPER_TOP, SUPER_UP = (3943, 3958, 0, 90, 2), 14, -5, -16
STICK, STICK_MIDDLE = (5955, 5976, 0, 304, 16), (0.5, 1.0)  # The middle of its box from the point the GBA turns it around, as it stands.
FIREBOMB = (6004, 6034, 0, 430)
FIREBOMB_PLACES = ((-16, -14), (-15, -16), (-10, -17), (-11, -17), (-11, -16), (-11, -17), (-10, -13), (-7, -11), (-4, -11), (-6, -11), (-9, -10), (-12, -8),
                   (-15, -4), (-15, -7), (-16, -9), (-16, -12))
# The crate: each picture's columns and where its left goes, the last ones by where they look most like the GBA's; its animations, and which go in each wait.
CRATE = ((5, 37, -16), (40, 72, -16), (75, 107, -16), (110, 142, -16), (145, 177, -16), (180, 212, -16), (215, 246, -15), (249, 280, -15), (283, 312, -15),
         (315, 344, -16), (347, 373, -13))
CRATE_ROWS, CRATE_ANIMATIONS, CRATE_LISTS = (6300, 6352), 0x087589D8, {0: ((0,),), 2: ((1, 2), (3, 4), (5, 5), (6, 7), (8, 8), (9, 10))}
RINGS, RING_ROWS = ((376, 394), (397, 423), (426, 460), (462, 502), (503, 547), (548, 596)), (6309, 6352)
# The big weapons'. The machine gun's angles in a quarter of a turn, the rocket's nose from its point, and each of the shotgun's pictures: its row's top and
# bottom and the row its tip is on, and its columns.
BIG_HMG, BIG_TURN = (52, 97, 90, 390), 32
BIG_ROCKET, BIG_NOSE = (356, 372, 0, 460, 8), 20
BIG_SHOTGUN = ((4434, 4501, 4468, ((5, 108), (111, 218), (221, 346), (349, 481))), (4502, 4567, 4533, ((5, 141), (144, 282), (285, 421), (430, 545))),
               (4568, 4641, 4599, ((5, 115), (118, 215), (221, 307), (310, 388), (391, 430))))
# Where the red one under the last row starts, for each picture over it: the two share their white and their yellow, so its first pixels would come in with them.
BIG_SHOTGUN_ENDS = {8: 4637, 9: 4635, 10: 4632, 11: 4639, 12: 4629}
# Where each picture goes, measured in the player's clip of 2026-12-22 at 22:26, by looking for each one in it, aside, up and down: how far ahead of the gun's mouth it starts and,
# across, its first row; the first one, under the white, as the second. Up and down the arcade shrinks the first ones along the way, by so many percent, and some start nearer. Then how
# far the mouth is from the shot's place up and down, where the GBA has 13, and how many columns ahead it is for the one down.
BIG_SHOTGUN_ASIDE = ((0, -27), (0, -29), (0, -31), (0, -29), (0, -29), (2, -30), (3, -29), (30, -29), (31, -28), (44, -30), (59, -28), (63, -26), (100, -21))
BIG_SHOTGUN_UPRIGHT = ((0, 97), (0, 97), (0, 98), (0, 95), (-4, 98), (-2, 98), (-1, 99), (26, 100), (27, 100), (40, 100), (57, 100), (61, 100), (97, 100))
BIG_MOUTH_UP, BIG_MOUTH_DOWN, BIG_DOWN_AHEAD = 3, 7, 3
# The palettes' swatches next to the big ones, as for the normal one's: the clip's blast has the original one. And the blast's last pictures, which last two steps each there.
BIG_SWATCH_LEFT, BIG_SWATCH_RIGHT, BIG_SWATCH_MS5, BIG_SWATCH_ORIGINAL = 447, 479, (4580, 4584), (4591, 4595)
BLAST_ENDS = (8, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12)
BIG_BALL, BIG_BEAM = (128, 3188, 151, 3213), (151, 3188, 169, 3213)  # Left, top, right and bottom of what holds each.
BIG_SPLASH_ROWS, BIG_SPLASH = (3211, 3255), ((248, 288), (289, 330), (331, 366), (367, 401), (402, 441), (442, 482))
SHOTGUN_FRAMES, SHOTGUN_UP, SHOTGUN_PALETTE = range(208, 234), 13, 0x034
# The two palettes' swatches next to the shotgun's rows: two rows of colors each, from this column on.
SWATCH_LEFT, SWATCH_RIGHT, SWATCH_MS5, SWATCH_ORIGINAL = 488, 530, (4240, 4244), (4256, 4260)


def cut(art, top, bottom, left, right, count, name):
    """The boxes of a row's pictures, by its empty columns."""
    here = art[top:bottom, left:right]
    boxes, start = [], None
    for x, full in enumerate(list(here.any(axis=0)) + [False]):
        if full and start is None:
            start = x
        elif not full and start is not None:
            ys = np.nonzero(here[:, start:x].any(axis=1))[0]
            boxes.append((left + start, top + int(ys.min()), left + x, top + int(ys.max()) + 1))
            start = None
    if count is not None and len(boxes) != count:
        sys.exit(f"weapon_fx: {name} has {len(boxes)} pictures and not {count}: {boxes}")
    return boxes


def turned(cels, name, drawn, whole=TURN):
    """A row of 17, from flying right to flying down, as the 64 of a turn, or of 9 as 32."""
    quarter = whole // 4
    for n in range(whole):
        # The sheet's picture k flies k 64ths of a turn to the right of straight ahead, so turned r quarters to the left it flies 16 r - k to the left.
        turns = (n + quarter - 1) // quarter
        picture = np.rot90(drawn[quarter * turns - n], turns)
        # Around the middle of the GBA's frame, whose 30 by 5 are at -15, -3 from the point it is drawn at.
        cels[name, n] = (-(picture.shape[1] // 2), -((picture.shape[0] + 1) // 2), picture)


def flyer(cels, image):
    """The Slug Flyer's bullets, half a turn in eight, to the left from lying: the sheet's five and three of them in a mirror."""
    for n in range(5):
        left, top = FLYER[0] + n * FLYER_APART, FLYER[1]
        box = image[top:top + FLYER_CELL, left:left + FLYER_CELL].copy()
        drawn = ~(box[:, :, :3] == FLYER_BACK).all(axis=2)
        for color, blue in FLYER_BLUE.items():
            box[(image[top:top + FLYER_CELL, left:left + FLYER_CELL, :3] == color).all(axis=2), :3] = blue
        codes = japanese.codes_of(box, drawn)
        cels["flyer", n] = (-FLYER_CELL // 2, -FLYER_CELL // 2, codes)
        if 0 < n < 4:
            cels["flyer", FLYER_TURNS - n] = (-FLYER_CELL // 2, -FLYER_CELL // 2, codes[:, ::-1])


def turned_up(cels, name, i):
    """What the GBA turns by a quarter for a shot up, and that upside down for one down, as for the rocket (below)."""
    x, y, picture = cels[name, i]
    up = np.rot90(picture, 1)
    cels[name + "up", i] = (y, 1 - (x + picture.shape[1]), up)
    cels[name + "dn", i] = (y, x, up[::-1])


def enlarged(picture):
    """Twice as large, its corners following its edges (Scale2x)."""
    wide = np.pad(picture, 1)
    up, down, left, right, middle = wide[:-2, 1:-1], wide[2:, 1:-1], wide[1:-1, :-2], wide[1:-1, 2:], picture
    edge = (up != down) & (left != right)
    out = np.repeat(np.repeat(picture, 2, axis=0), 2, axis=1)
    out[0::2, 0::2] = np.where(edge & (left == up), left, middle)
    out[0::2, 1::2] = np.where(edge & (up == right), right, middle)
    out[1::2, 0::2] = np.where(edge & (left == down), left, middle)
    out[1::2, 1::2] = np.where(edge & (down == right), right, middle)
    return out


def at_angles(cels, name, first, place, picture):
    """A picture turned around the point it is drawn at, to the left, at each of the angles of a turn."""
    x, y = place
    large, scale = picture, 2 ** ENLARGED
    for _ in range(ENLARGED):
        large = enlarged(large)
    reach = max(abs(x), abs(y), x + picture.shape[1], y + picture.shape[0]) + 4
    rows, columns = np.mgrid[-reach:reach, -reach:reach] + 0.5
    for n in range(TURN):
        angle = 2 * np.pi * n / TURN
        # From each pixel's middle back to the picture's, with rows going down.
        across = np.floor((columns * np.cos(angle) - rows * np.sin(angle) - x) * scale + 1e-6).astype(int)
        down = np.floor((columns * np.sin(angle) + rows * np.cos(angle) - y) * scale + 1e-6).astype(int)
        there = (across >= 0) & (down >= 0) & (across < large.shape[1]) & (down < large.shape[0])
        out = np.where(there, large[np.clip(down, 0, large.shape[0] - 1), np.clip(across, 0, large.shape[1] - 1)], 0).astype(np.uint16)
        ys, xs = np.nonzero(out)
        cels[name, first + n] = (int(xs.min()) - reach, int(ys.min()) - reach, out[ys.min():ys.max() + 1, xs.min():xs.max() + 1])


def pieces(art, top, bottom):
    """What is joined in those rows, by its corners too: a list of the rows and columns of each one's pixels."""
    seen, found = np.zeros_like(art), []
    for y, x in zip(*np.nonzero(art[top:bottom])):
        y += top
        if seen[y, x]:
            continue
        seen[y, x], stack, pixels = True, [(y, x)], []
        while stack:
            a, b = stack.pop()
            pixels.append((a, b))
            for c in range(max(top, a - 1), min(bottom, a + 2)):
                for d in range(max(0, b - 1), min(art.shape[1], b + 2)):
                    if art[c, d] and not seen[c, d]:
                        seen[c, d] = True
                        stack.append((c, d))
        found.append(np.array(pixels).T)
    return found


def lizard_rows(codes):
    """Each row's pictures, with the drops of its fire, which lie behind it, so left of it and right of the one before."""
    parts = pieces(codes != 0, *LIZARD)
    rows = {}
    for name, lines in LIZARD_ROWS.items():
        rows[name] = []
        for top, bottom, right in lines:
            here = [part for part in parts if top <= part[0].min() and part[0].max() < bottom and part[1].max() < right]
            bodies = sorted((part for part in here if part.shape[1] > 150), key=lambda part: part[1].min())
            groups = [[body] for body in bodies]
            for part in here:
                if part.shape[1] <= 150:
                    behind = [i for i, body in enumerate(bodies) if body[1].max() > part[1].max()]
                    if behind:
                        groups[behind[0]].append(part)
            for group in groups:
                ys, xs = np.concatenate(group, axis=1)
                picture = np.zeros((ys.max() - ys.min() + 1, xs.max() - xs.min() + 1), dtype=np.uint16)
                picture[ys - ys.min(), xs - xs.min()] = codes[ys, xs]
                rows[name].append(picture)
        if len(rows[name]) != LIZARD_COUNTS[name]:
            sys.exit(f"weapon_fx: the lizard's row {name} has {len(rows[name])} pictures and not {LIZARD_COUNTS[name]}")
    return rows


def contact(picture, steep):
    """The middle of what a picture stands on, across and down, on a ground that goes up so much to the right."""
    lowest = [(x + 0.5, int(np.nonzero(picture[:, x])[0].max()) + 1) for x in range(picture.shape[1]) if picture[:, x].any()]
    line = max(y + steep * x for x, y in lowest)
    on_it = [x for x, y in lowest if y + steep * x > line - 1.5]
    middle = (on_it[0] + on_it[-1]) / 2
    return middle, line - steep * middle


def swatch(image, art, rows, left, right):
    colors = []
    for y in rows:
        for x in range(left, right):
            color = tuple(int(v) for v in image[y, x, :3])
            if art[y, x] and (not colors or colors[-1] != color):
                colors.append(color)
    return colors


def big_ones(cels, codes, image):
    """The big weapons' sets. The normal ones' are in cels already."""
    import sprite_art
    cels["blank", 0] = (0, 0, np.zeros((1, 1), dtype=np.uint16))
    gray = sprite_art.color_code((192, 192, 192))

    def box(left, top, right, bottom):
        cell = np.where(codes[top:bottom, left:right] == gray, 0, codes[top:bottom, left:right])
        ys, xs = np.nonzero(cell)
        return cell[ys.min():ys.max() + 1, xs.min():xs.max() + 1]

    top, bottom, left, right = BIG_HMG
    bullets = []
    part = np.zeros_like(codes)
    part[top:bottom, left:right] = codes[top:bottom, left:right]
    for ys, xs in sorted((p for p in pieces(part != 0, top, bottom) if p.shape[1] > 200), key=lambda p: p[1].min()):
        picture = np.zeros((ys.max() - ys.min() + 1, xs.max() - xs.min() + 1), dtype=np.uint16)
        picture[ys - ys.min(), xs - xs.min()] = codes[ys, xs]
        bullets.append(picture)
    if len(bullets) != BIG_TURN // 4 + 1:
        sys.exit(f"weapon_fx: the big machine gun's row has {len(bullets)} pictures")
    turned(cels, "bighmg", bullets, BIG_TURN)
    for i, (a, b, c, d) in enumerate(cut(codes != 0, *BIG_ROCKET, "the big rocket's row")):
        picture, (_, y, normal) = codes[b:d, a:c], cels["rocket", i]
        x, y = BIG_NOSE - picture.shape[1], y - (picture.shape[0] - normal.shape[0]) // 2
        up = np.rot90(picture, 1)
        cels["bigrkt", i] = (x, y, picture)
        cels["bigrktup", i] = (y, 1 - (x + picture.shape[1]), up)
        cels["bigrktdn", i] = (y, x, up[::-1])
    for name, normal in (("bigrkt", "rocket"), ("bigrktup", "rocketup"), ("bigrktdn", "rocketdn")):
        cels[name, 8] = cels[normal, 8]
    i = 0
    given, wanted = (swatch(image, codes != 0, rows, BIG_SWATCH_LEFT, BIG_SWATCH_RIGHT) for rows in (BIG_SWATCH_MS5, BIG_SWATCH_ORIGINAL))
    if len(given) != 15 or len(wanted) != 15:
        sys.exit(f"weapon_fx: the big shotgun's palettes have {len(given)} and {len(wanted)} colors, and not 15 each")
    becomes = {sprite_art.color_code(a): sprite_art.color_code(b) for a, b in zip(given, wanted)}
    for top, bottom, _, columns in BIG_SHOTGUN:
        for left, right in columns:
            cell = codes[top:BIG_SHOTGUN_ENDS.get(i, bottom), left:right]
            ys, xs = np.nonzero(cell)
            cell = cell[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
            picture = np.zeros_like(cell)
            for code, color in becomes.items():
                picture[cell == code] = color
            x, y = BIG_SHOTGUN_ASIDE[i]
            cels["bigshot", i] = (x, y, picture)
            up, (ahead, size) = np.rot90(picture, 1), BIG_SHOTGUN_UPRIGHT[i]
            rows = max(1, round(up.shape[0] * size / 100))
            kept = np.arange(rows) * up.shape[0] // rows
            cels["bigshot", i + SHOTGUN_UP] = (y, 1 - BIG_MOUTH_UP - ahead - rows, up[kept])
            cels["bigshotd", i] = (y + BIG_DOWN_AHEAD, BIG_MOUTH_DOWN + ahead, up[::-1][kept])
            i += 1
    for n, k in enumerate(BLAST_ENDS):
        cels["bshend", n], cels["bshendup", n], cels["bshenddn", n] = cels["bigshot", k], cels["bigshot", k + SHOTGUN_UP], cels["bigshotd", k]
    # The laser, in the sheet's red, and then in each palette. As it goes out it is the normal one, by the clip.
    ramps = [[sprite_art.color_code(tuple(int(v) for v in image[y, x, :3])) for x in LASER_SWATCH[0]] for y in LASER_SWATCH[1]]
    ball, beam = box(*BIG_BALL), box(*BIG_BEAM)
    for i, number in enumerate(LASER):
        left, top, normal = cels["laser", i]
        if number in (45, 49, 50):
            picture = ball
        elif number in (54, 58, 59):
            picture = beam
        else:
            picture = None
        for color, ramp in enumerate(ramps):
            at = color * len(LASER) + i
            if picture is None:
                cels["biglas", at] = cels["laser", at]
            else:
                shown = np.zeros_like(picture)
                for old_code, code in zip(ramps[0], ramp):
                    shown[picture == old_code] = code
                # The beam starts where the normal one's does, and the ball has its middle, both around the line the shot goes along.
                x = left if picture.shape[1] <= normal.shape[1] + 2 else left + normal.shape[1] // 2 - picture.shape[1] // 2
                cels["biglas", at] = (x, 1 - picture.shape[0] // 2, shown)
            turned_up(cels, "biglas", at)
    ramps = [[sprite_art.color_code(tuple(int(v) for v in image[y, x, :3])) for x in SPLASH_SWATCH[0]] for y in SPLASH_SWATCH[1]]
    for i, (left, right) in enumerate(BIG_SPLASH):
        cell = codes[BIG_SPLASH_ROWS[0]:BIG_SPLASH_ROWS[1], left:right]
        rows = np.nonzero((cell != gray) & (cell != 0))
        picture = np.where(cell == gray, 0, cell)[:, rows[1].min():rows[1].max() + 1]
        _, _, normal = cels["splash", i]
        x = cels["splash", i][0] + (normal.shape[1] - picture.shape[1]) // 2
        for color, ramp in enumerate(ramps):
            shown = np.zeros_like(picture)
            for old_code, code in zip(ramps[0], ramp):
                shown[picture == old_code] = code
            cels["bigspl", color * len(SPLASH) + i] = (x, 1 - picture.shape[0] // 2, shown)
            turned_up(cels, "bigspl", color * len(SPLASH) + i)


def same_body(a, b):
    """How far b goes from a for the most of their pixels to be the same."""
    wide = np.pad(a, 60)
    best = (-1, 0, 0)
    for y in range(-30, 31):
        for x in range(-60, 31):
            part = wide[60 + y:60 + y + b.shape[0], 60 + x:60 + x + b.shape[1]]
            if part.shape == b.shape:
                best = max(best, (int(((part == b) & (b != 0)).sum()), x, y))
    return best


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("weapon_fx: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    green = (image[:, :, 1] >= 240) & (image[:, :, 0] <= 8) & (image[:, :, 2] <= 8)
    # Some of its rows are on magenta, and one box of it reaches down to the grenade's.
    magenta = (image[:, :, 0] >= 240) & (image[:, :, 1] <= 8) & (image[:, :, 2] >= 240)
    back = green | magenta
    art = (image[:, :, 3] >= 128) & ~back
    codes = japanese.codes_of(image, art)
    cels = {}
    turned(cels, "hmg", [codes[b:d, a:c] for a, b, c, d in cut(art, *HMG, "the heavy machine gun's row")])
    if os.path.exists(SLUG):
        image = np.array(Image.open(SLUG).convert("RGBA"))
        art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == SLUG_BACK).all(axis=2)
        codes = japanese.codes_of(image, art)
        turned(cels, "vulcan", [codes[b:d, a:c] for a, b, c, d in cut(art, *VULCAN, "the slugs' row")])
        flyer(cels, image)
    else:
        print("weapon_fx: no sheet of the Metal Slug, so its gun has the machine gun's bullets")
        for n in range(TURN):
            cels["vulcan", n] = cels["hmg", n]
        for n in range(FLYER_TURNS):
            cels["flyer", n] = cels["hmg", n * TURN // FLYER_TURNS]
    image = np.array(Image.open(SHEET).convert("RGBA"))
    codes = japanese.codes_of(image, (image[:, :, 3] >= 128) & ~back)
    art = codes != 0
    import natives
    rockets = [codes[b:d, a:c] for a, b, c, d in cut(art, *ROCKET, "the rocket's row")]
    rockets.append(rockets[0][:, -ROCKET_BODY:])
    for i, (number, picture) in enumerate(zip(list(ROCKET_FRAMES) + [ROCKET_ALONE], rockets)):
        left, top, frame = natives.rom_frame(number, table=SHOTS)
        if "--check" in sys.argv:
            body = min(ROCKET_BODY, frame.shape[1], picture.shape[1])
            alike = natives.alike(frame[:, -body:] != 0, picture[:, -body:] != 0)
            print(f"weapon_fx: frame {number}, {frame.shape[1]} by {frame.shape[0]} at {left},{top}, the sheet's {picture.shape[1]} by {picture.shape[0]}: its body {alike[0]:.2f} alike, {alike[1]} off")
        if frame.shape[0] != picture.shape[0] or left + frame.shape[1] != ROCKET_NOSE:
            sys.exit(f"weapon_fx: the rocket's picture {i} is not the GBA's frame {number}")
        x, y = ROCKET_NOSE - picture.shape[1], top
        cels["rocket", i] = (x, y, picture)
        # Turned around the point it is drawn at, a pixel at x, y goes to y, -x - 1. The GBA's turned frame is a row lower than that, and the one going
        # down, which is that upside down, ends a row higher than it would (both measured, with the feature off and on).
        up = np.rot90(picture, 1)
        cels["rocketup", i] = (y, 1 - (x + picture.shape[1]), up)
        cels["rocketdn", i] = (y, x, up[::-1])
    puffs = cut(art, *TRAIL, "the rockets' trail")
    line = puffs[0][3]
    for i, (a, b, c, d) in enumerate(puffs):
        cels["rktrail", i] = (-((c - a) // 2), b - line + TRAIL_FEET - i // TRAIL_RISES, codes[b:d, a:c])
    import sprite_art

    new, old = (swatch(image, art, rows, SWATCH_LEFT, SWATCH_RIGHT) for rows in (SWATCH_MS5, SWATCH_ORIGINAL))
    if len(new) != len(old) or len(new) != 15:
        sys.exit(f"weapon_fx: the shotgun's palettes have {len(new)} and {len(old)} colors, and not 15 each")
    # Each entry of the game's palette is one of the first swatch's colors, give or take the GBA's 5 bits, and gets the other swatch's color at its place.
    entries = {}
    for entry, color in enumerate(sprite_art.palette_with_changes(SHOTGUN_PALETTE)):
        if entry:
            near = min(range(15), key=lambda k: sum((int(color[c]) - new[k][c]) ** 2 for c in range(3)))
            entries[0x4000 | entry] = sprite_art.color_code(old[near])
            if "--check" in sys.argv:
                print("weapon_fx: the shotgun's entry %d, %02X%02X%02X, is %02X%02X%02X of the sheet's and becomes %02X%02X%02X" % (entry, *[int(v) for v in color[:3]], *new[near], *old[near]))
    for i, number in enumerate(SHOTGUN_FRAMES):
        left, top, frame = natives.rom_frame(number, table=SHOTS)
        picture = np.zeros(frame.shape, dtype=np.uint16)
        for code, color in entries.items():
            picture[frame == code] = color
        cels["shotgun", i] = (left, top, picture)
        if i >= SHOTGUN_UP:
            cels["shotgdn", i - SHOTGUN_UP] = (left, -(top + picture.shape[0]), picture[::-1])
    # The laser.
    ramps = [[sprite_art.color_code(tuple(int(v) for v in image[y, x, :3])) for x in LASER_SWATCH[0]] for y in LASER_SWATCH[1]]
    for i, number in enumerate(LASER):
        left, top, frame = natives.rom_frame(number, table=SHOTS)
        shades = np.zeros(frame.shape, dtype=int)
        for shade, group in enumerate(LASER_LEVELS, 1):
            shades[np.isin(frame, [0x4000 | entry for entry in group])] = shade
        if number in LASER_ALIKE:
            x, y = LASER_ALIKE[number]
            cell = codes[y:y + frame.shape[0], x:x + frame.shape[1]]
            for shade, code in enumerate(ramps[0], 1):
                shades[cell == code] = shade
        for color, ramp in enumerate(ramps):
            cels["laser", color * len(LASER) + i] = (left, top, np.array([0] + ramp, dtype=np.uint16)[shades])
            turned_up(cels, "laser", color * len(LASER) + i)
    ramps = [[sprite_art.color_code(tuple(int(v) for v in image[y, x, :3])) for x in SPLASH_SWATCH[0]] for y in SPLASH_SWATCH[1]]
    for i, (a, b, left, top) in enumerate(SPLASH):
        cell = codes[SPLASH_ROWS[0]:SPLASH_ROWS[1], a:b]
        if not np.isin(cell, ramps[0] + [sprite_art.color_code((192, 192, 192))]).all():
            sys.exit(f"weapon_fx: the laser's splash {i} has a color that is not of its palette")
        for color, ramp in enumerate(ramps):
            picture = np.zeros_like(cell)
            for old_code, code in zip(ramps[0], ramp):
                picture[cell == old_code] = code
            cels["splash", color * len(SPLASH) + i] = (left, top, picture)
            turned_up(cels, "splash", color * len(SPLASH) + i)
    # The enemy chaser.
    for i, (a, b, c, d) in enumerate(cut(art, *CHASER, "the enemy chaser's row")):
        at_angles(cels, "chaser", i * TURN, CHASER_PLACES[i], codes[b:d, a:c])
    # The iron lizard.
    rows = lizard_rows(codes)
    left, top, frame = natives.rom_frame(285, table=SHOTS)
    alike = natives.alike(frame != 0, rows["flat"][0] != 0)
    cels["lizard", 0] = (left + alike[1], top + alike[2], rows["flat"][0])
    for i, picture in enumerate(rows["thrown"]):
        left, top, frame = natives.rom_frame(291 + i, table=SHOTS)
        alike = natives.alike(frame != 0, picture != 0)
        if "--check" in sys.argv:
            print(f"weapon_fx: the lizard's {291 + i} is {alike[0]:.2f} the sheet's, {alike[1]},{alike[2]} off")
        cels["lizard", 1 + i] = (left + alike[1], top + alike[2], picture)
    left, top, picture = cels["lizard", 1]
    cels["lizarddn", 0] = (left, -(top + picture.shape[0]), picture[::-1])
    left, top, frame = natives.rom_frame(289, table=SHOTS)
    stand, flat = rows["flat"][-7], contact(rows["flat"][-7], 0)
    nose = left + frame.shape[1] - stand.shape[1]  # Its nose where the GBA's is, and its wheels on the ground.
    middle = nose + flat[0]
    for k, (name, steep) in enumerate((("steep up", 1), ("up", 0.25), ("flat", 0), ("down", -0.25), ("steep down", -1))):
        row = rows[name]
        # The body without a fire is the last that lands, and the ones with it have it as it is.
        stand = row[-7]
        x, y = contact(stand, steep)
        origin = (round(middle - x), -round(y))
        if "--check" in sys.argv:
            print(f"weapon_fx: the lizard {name}: stands at {x:.1f},{y:.1f} of its picture")
        sunk = contact(row[4], steep)
        places = [(round(middle - sunk[0]), -round(sunk[1]), row[4]), (*origin, stand)]
        for picture in row[-6:]:
            _, dx, dy = same_body(stand, picture)
            places.append((origin[0] + dx, origin[1] + dy, picture))
        for i, cel in enumerate(places):
            cels["lizard", 5 + k * 8 + i] = cel
    # The drop shot, the super grenade, the bombs and the ring.
    for i, (number, (a, b, c, d)) in enumerate(zip(DROP_FRAMES, cut(art, *DROP, "the drop shot's row"))):
        left, top, frame = natives.rom_frame(number, table=SHOTS)
        if ((frame != 0) != art[b:d, a:c]).any():
            sys.exit(f"weapon_fx: the drop shot's picture {i} is not the GBA's {number}")
        cels["drop", i] = (left, top, codes[b:d, a:c])
    for i, (a, b, c, d) in enumerate(cut(art, *SUPER, "the super grenade's row")):
        picture = codes[b:d, a:c]
        up = np.rot90(picture, 1)
        cels["super", i] = (SUPER_NOSE - picture.shape[1], SUPER_TOP, picture)
        cels["superup", i] = (SUPER_TOP, SUPER_UP, up)
        cels["superdn", i] = (SUPER_TOP, -(SUPER_UP + up.shape[0]), up[::-1])
    for i, (a, b, c, d) in enumerate(cut(art, *STICK, "the grenade's row")):
        picture, turn = codes[b:d, a:c], np.pi * i / 16
        x, y = STICK_MIDDLE[0] * np.cos(turn) - STICK_MIDDLE[1] * np.sin(turn), STICK_MIDDLE[0] * np.sin(turn) + STICK_MIDDLE[1] * np.cos(turn)
        for half, way in ((0, 1), (16, -1)):
            cels["stick", i + half] = (round(way * x - picture.shape[1] / 2), round(way * y - picture.shape[0] / 2), picture[::way, ::way])
    fires = [box for box in cut(art, *FIREBOMB, None, "the fire bomb's row") if box[2] - box[0] > 5]
    if len(fires) != 16:
        sys.exit(f"weapon_fx: the fire bomb's row has {len(fires)} pictures and not 16")
    for i, (a, b, c, d) in enumerate(fires):
        left, top = FIREBOMB_PLACES[i]
        cels["firebomb", i] = (left, top, codes[b:d, a:c])
    for i, (a, b) in enumerate(RINGS):
        picture = codes[RING_ROWS[0]:RING_ROWS[1], a:b]
        cels["ring", i] = (-(picture.shape[1] // 2), -picture.shape[0], picture)
    for i, (a, b, left) in enumerate(CRATE):
        cels["crate", i] = (left, CRATE_ROWS[0] - CRATE_ROWS[1], codes[CRATE_ROWS[0]:CRATE_ROWS[1], a:b])
    big_ones(cels, codes, image)
    used, sets = [], {}
    laser, splash = 4 * len(LASER), 4 * len(SPLASH)
    for name, count in (("hmg", TURN), ("vulcan", TURN), ("flyer", FLYER_TURNS), ("rocket", 9), ("rocketup", 9), ("rocketdn", 9), ("rktrail", len(puffs)), ("shotgun", 26), ("shotgdn", 13),
                        ("laser", laser), ("laserup", laser), ("laserdn", laser), ("splash", splash), ("splashup", splash), ("splashdn", splash),
                        ("chaser", 2 * TURN), ("lizard", 45), ("lizarddn", 1), ("drop", 4), ("super", 2), ("superup", 2), ("superdn", 2),
                        ("stick", 32), ("firebomb", 16), ("ring", len(RINGS)), ("crate", len(CRATE)),
                        ("bighmg", BIG_TURN), ("bigrkt", 9), ("bigrktup", 9), ("bigrktdn", 9), ("bigshot", 26), ("bigshotd", 13),
                        ("biglas", laser), ("biglasup", laser), ("biglasdn", laser), ("bigspl", splash), ("bigsplup", splash), ("bigspldn", splash),
                        ("bshend", len(BLAST_ENDS)), ("bshendup", len(BLAST_ENDS)), ("bshenddn", len(BLAST_ENDS)), ("blank", 1)):
        sets[name] = list(range(len(used), len(used) + count))
        used += [cels[name, n] for n in range(count)]
    if any(len(name) > 8 for name in sets):
        sys.exit("weapon_fx: a set's name has 8 letters at most")
    slots = {}
    for number, lists in CRATE_LISTS.items():
        shown = natives.waits(number, CRATE_ANIMATIONS)
        if len(shown) != len(lists):
            sys.exit(f"weapon_fx: the crate's animation {number} has {len(shown)} waits and not {len(lists)}")
        for (places, _, length), pictures in zip(shown, lists):
            for at in places:
                slots[at] = (length, [sets["crate"][pictures[j * len(pictures) // length]] for j in range(length)])
    japanese.write(TARGET, used, slots, sets)
    print(f"weapon_fx: {len(used)} pictures")
    if "--preview" in sys.argv:
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], cels)


if __name__ == "__main__":
    main()
