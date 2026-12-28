"""The M-15A Bradley, the arcade's missile launcher, for src/mods/bradley.cpp: build/bradley.bin.

art/sprites/vehiculos/M-15A ''Bradley''.png, by Gussprint, has the tank, facing left, on white: standing, driving and stopping with its launcher up and with it
down, raising it, firing each way, and coming apart each way, 20 frames, with holes where the arcade's explosion covers it; and on green the fire and
the smoke of a launch, each way, and the missile at 12 angles. The puffs of smoke that a missile leaves behind are not in it: they are
art/sprites/estela de humo.png, which the player brought, 16 frames on green. What comes after that, on cyan and further down, is of other games and is not used.

A frame goes by the left end of its tracks, which stays where it is in all of them. The fire's place from the launcher's mouth, and the times in
bradley.cpp, were measured in the player's clip of the arcade, frame by frame.

  python -I tools/bradley.py [--preview OUT.png]
"""
import math
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "M-15A ''Bradley''.png")
SMOKE = os.path.join(ROOT, "art", "sprites", "estela de humo.png")  # A missile's puff of smoke, 16 frames on green, which the player brought.
SMOKE_LINE, SMOKE_FEET, SMOKE_RISES = 25, 5, 3  # The row its first frames stand on, how far that is under a puff's middle, and a row up every so many steps.
TARGET = os.path.join(ROOT, "build", "bradley.bin")
HALF = 36  # From the left end of the tracks to the tank's middle.
# The tank's rows: top, bottom, how many, and how far to look. Their frames touch, but for a column or two with next to nothing.
ROWS = {
    "idle": (3, 80, 2, 170), "walk": (84, 161, 6, 500), "walk2": (165, 242, 2, 170), "stop": (244, 322, 4, 335),
    "idled": (326, 377, 2, 170), "walkd": (381, 432, 6, 500), "walkd2": (436, 487, 2, 170), "stopd": (492, 545, 4, 335),
    "raise": (549, 615, 6, 515), "raise2": (619, 696, 3, 250), "shoot": (700, 777, 6, 505), "shoot2": (781, 857, 1, 90),
    "shootd": (861, 912, 6, 500), "shootd2": (916, 967, 1, 90),
}
# Coming apart, with the launcher up and with it down: each row's top and bottom, and where the tracks of each frame start. What flies off a frame
# is to its right, up to the next one.
WRECKS = {
    "wreck": ((971, 1048, (5, 87, 169, 252, 342, 438)), (1052, 1134, (4, 107, 213, 324)), (1137, 1219, (4, 117, 230, 343)), (1223, 1307, (4, 117, 231, 345)),
              (1311, 1392, (4, 117))),
    "wreckd": ((1404, 1455, (5, 86, 167, 258, 355)), (1458, 1536, (4, 109, 213, 319, 429)), (1540, 1622, (4, 117, 230, 343)), (1626, 1709, (4, 117, 231, 345)),
               (1713, 1794, (4, 117))),
}
WRECK_ENDS = {1048: 512, 1134: 432, 1219: 458, 1307: 460, 1392: 226, 1455: 432, 1536: 512, 1622: 458, 1709: 460, 1794: 200}  # Where a row's last frame ends.
GREEN = (0, 248, 0)
# The fire and the smoke of a launch, by rows: top, bottom, and each frame's columns, as their sparks are loose.
FIRE = {
    "flame": ((3954, 4006, ((3, 33), (37, 69), (73, 104), (108, 121), (125, 157), (161, 202), (206, 255), (259, 309), (313, 363), (367, 417), (421, 470), (474, 522))),
              (4007, 4058, ((3, 52), (56, 104), (108, 157), (161, 209), (213, 262), (266, 310), (314, 358)))),
    "flamed": ((4062, 4094, ((3, 43), (47, 88), (92, 122), (126, 143), (147, 184), (188, 236), (240, 299), (303, 366), (370, 433), (437, 498))),
               (4098, 4127, ((3, 62), (66, 123), (127, 183), (187, 244), (248, 304), (308, 365), (369, 425), (429, 471), (475, 517)))),
}
MISSILES = ((4131, 4169, 11, 540), (4173, 4208, 1, 46))
TURN = ((3015, 3093, 8, 505), (3097, 3175, 3, 226))  # Turning around, of the one that is driven in Metal Slug 4, drawn to go with this one.
# Where each frame of fire goes, from the tank's middle on the ground, looking left, measured in the clip frame by frame. Its first three frames are the
# fire at the launcher's back while it gets ready, behind the tank; the fourth is the flash at the mouth, and the rest go from there: each one's corner
# from that one's.
FLAME_BACK = ((38, -38), (38, -38), (37, -39))
FLAME_MOUTH = (-13, -84)
FLAME_FROM = ((0, 0), (-12, -11), (-17, -16), (-22, -21), (-22, -22), (-21, -21), (-18, -18), (-16, -17), (-14, -15), (-12, -13), (-11, -12), (-11, -11), (-9, -11), (-8, -10),
              (-2, -12), (0, -11))
# With the launcher down: the back fire's left and top, and each frame's left and middle.
FLAMED_BACK = ((30, -49), (30, -55), (30, -58))
FLAMED_PLACES = ((-36, -44), (-52, -45), (-58, -46), (-66, -44), (-68, -45), (-66, -45), (-62, -45), (-60, -46), (-57, -47), (-54, -47), (-53, -47), (-50, -46), (-49, -46),
                 (-48, -47), (-31, -47), (-29, -47))
BACK_FRAMES = 3
# A missile's puff: which frame of a launch it is made of, how much smaller, its two grays, from the clip, and for how many steps it is whole and going.
TRAIL_CLOUD, TRAIL_SMALLER, TRAIL_COLORS, TRAIL_WHOLE, TRAIL_GOING = 10, 2.1, ((184, 176, 176), (160, 152, 152)), 12, 8


def codes_of(pixels, art):
    codes = np.zeros(art.shape, np.uint16)
    r, g, b = (pixels[..., i].astype(np.uint16) >> 3 for i in range(3))
    codes[art] = (0x8000 | r | g << 5 | b << 10)[art]
    return codes


def split(art, top, bottom, count, right, least=3):
    """A row's frames, left and right, cut at the columns where it has next to nothing."""
    columns = art[top:bottom + 1, :right].sum(axis=0)
    frames, start = [], None
    for x in range(right):
        if columns[x] >= least and start is None:
            start = x
        elif columns[x] < least and start is not None:
            frames.append((start, x))
            start = None
    if start is not None:
        frames.append((start, right))
    frames = [f for f in frames if f[1] - f[0] > 8]
    if len(frames) != count:
        sys.exit(f"bradley: the row at {top} has {len(frames)} frames and not {count}: {frames}")
    return frames


def columns_of(art):
    """What a row has, piece by piece: the runs of columns with something in them."""
    found, start = [], None
    for x, any_there in enumerate(art.any(axis=0)):
        if any_there and start is None:
            start = x
        elif not any_there and start is not None:
            found.append((start, x))
            start = None
    return found + ([(start, art.shape[1])] if start is not None else [])


def trimmed(codes, top, bottom, left, right):
    ys, xs = np.nonzero(codes[top:bottom + 1, left:right])
    return left + int(xs.min()), top + int(ys.min()), left + int(xs.max()) + 1, top + int(ys.max()) + 1


def tracks_left(codes, bottom, left, right):
    """Where a frame's tracks start: the first column of its last rows."""
    xs = np.nonzero(codes[bottom - 5:bottom + 1, left:right].any(axis=0))[0]
    return left + int(xs.min())


def angle_of(picture):
    """Which way a missile points, in degrees up from straight to the left, by the line through its pixels and where its red nose is."""
    ys, xs = np.nonzero(picture)
    x, y = xs - xs.mean(), ys - ys.mean()
    slope = math.atan2(2 * (x * y).sum(), (x * x).sum() - (y * y).sum()) / 2  # The main axis, with y down.
    red = ((picture & 31) > ((picture >> 5 & 31) + 6)) & (picture != 0)
    ry, rx = np.nonzero(red)
    if (rx.mean() - xs.mean()) * math.cos(slope) + (ry.mean() - ys.mean()) * math.sin(slope) < 0:
        slope += math.pi  # The axis now points to the nose.
    return math.degrees(math.atan2(-math.sin(slope), -math.cos(slope)))


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("bradley: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGB"))
    white = ~(image == 255).all(axis=2)
    white[1798:] = False
    codes = codes_of(image, white)
    cels, sets = {}, {}

    def tank(name, i, left, top, right, bottom, tracks):
        a, b, c, d = trimmed(codes, top, bottom, left, right)
        cels[name, i] = (a - tracks - HALF, b - bottom - 1, codes[b:d, a:c])
        sets.setdefault(name, []).append((name, i))

    for name, (top, bottom, count, right) in ROWS.items():
        for i, (left, end) in enumerate(split(white, top, bottom, count, right)):
            tank(name, i, left, top, end, bottom, tracks_left(codes, bottom, left, end))
    for name, more in (("walk", "walk2"), ("walkd", "walkd2"), ("raise", "raise2"), ("shoot", "shoot2"), ("shootd", "shootd2")):
        sets[name] += sets.pop(more)
    for name, rows in WRECKS.items():
        i = 0
        for top, bottom, lefts in rows:
            for n, left in enumerate(lefts):
                end = lefts[n + 1] - 3 if n + 1 < len(lefts) else WRECK_ENDS[bottom]
                tank(name, i, max(0, left - 2), top, end, bottom, left)
                i += 1

    # Turning: each one by the middle of its tracks.
    other = ~(image == 255).all(axis=2)
    other[:3013] = False
    other[3176:] = False
    turning = codes_of(image, other)
    i = 0
    for top, bottom, count, right in TURN:
        for left, end in split(other, top, bottom, count, right):
            a, b, c, d = trimmed(turning, top, bottom, left, end)
            xs = np.nonzero(turning[bottom - 5:bottom + 1, left:end].any(axis=0))[0]
            cels["turn", i] = (a - (left + int(xs.min() + xs.max() + 1) // 2), b - bottom - 1, turning[b:d, a:c])
            sets.setdefault("turn", []).append(("turn", i))
            i += 1

    green = ~(image == GREEN).all(axis=2)
    green[:3951] = False
    green[4212:] = False
    green[4000:4060, 470:] = False  # A title.
    light = codes_of(image, green)
    for name, rows in FIRE.items():
        frames = []
        for top, bottom, columns in rows:
            frames += [trimmed(light, top, bottom, left, right + 1) for left, right in columns]
        for i, (a, b, c, d) in enumerate(frames):
            cels[name, i] = (a, b, light[b:d, a:c])  # Placed below.
        sets[name] = [(name, i) for i in range(len(frames))]

    missiles = []
    for top, bottom, count, right in MISSILES:
        for left, end in split(green, top, bottom, count, right, least=1):
            a, b, c, d = trimmed(light, top, bottom, left, end)
            missiles.append(light[b:d, a:c])
    # The sheet has it from 45 degrees up to 39 down, and it comes down steeper than that: those are the ones that point up, turned over a diagonal and
    # then upside down.
    missiles += [missiles[0][::-1]] + [missiles[i].T[::-1] for i in (1, 2, 3, 4)]
    for i, picture in enumerate(missiles):
        cels["missile", i] = (-picture.shape[1] // 2, -picture.shape[0] // 2, picture)
    sets["missile"] = [("missile", i) for i in range(len(missiles))]
    return cels, sets, light


def smoke_puffs():
    """The player's sheet of a missile's smoke, a frame a step, with their places: found in the clip with 95% of its pixels, each one on the step after the one before,
    going up a row every two or three steps on top of what the sheet has it rise. The R-Shobu's missiles leave the same (tools/rshobu.py)."""
    strip = np.array(Image.open(SMOKE).convert("RGB")).astype(int)
    smoke = np.abs(strip - GREEN).sum(axis=2) >= 12  # Some of its green is a shade off.
    whole = codes_of(strip.astype(np.uint8), smoke)
    frames, places = [], []
    for left, right in columns_of(smoke):
        a, b, c, d = trimmed(whole, 0, strip.shape[0] - 1, left, right)
        frames.append(whole[b:d, a:c])
        places.append((-(c - a) // 2, b - SMOKE_LINE + SMOKE_FEET - len(places) // SMOKE_RISES))
    return frames, places


def place_fire(cels, sets):
    """The fire of a launch where the clip has it, the back fire as sets of its own, and the puffs a missile leaves behind: the sheet has none, so
    they are the smoke of a launch made small, as the arcade shrinks its own pictures."""
    for name, back in (("flame", FLAME_BACK), ("flamed", FLAMED_BACK)):
        whole = [cels.pop(key)[2] for key in sets[name]]
        for i, (left, top) in enumerate(back):
            cels["rear" + name[5:], i] = (left, top, whole[i])
        # A set that is played shows from its second frame on, so each of these starts with its first one twice. The three as it gets ready, the two
        # before each missile, and the one on the last step before the first.
        back = [("rear" + name[5:], i) for i in (0, 0, 1, 2)]
        sets["rear" + name[5:]], sets["rearb" + name[5:]], sets["rear1" + name[5:]] = back, back[:3], back[:2]
        for i, picture in enumerate(whole[BACK_FRAMES:]):
            if name == "flame":
                cels[name, i] = (FLAME_MOUTH[0] + FLAME_FROM[i][0], FLAME_MOUTH[1] + FLAME_FROM[i][1], picture)
            else:
                cels[name, i] = (FLAMED_PLACES[i][0], FLAMED_PLACES[i][1] - picture.shape[0] // 2, picture)
        sets[name] = [(name, 0)] + [(name, i) for i in range(len(whole) - BACK_FRAMES)]
    # A puff of a missile's trail, which the sheet does not have. Each one starts as it is left behind, so the trail thins out from its far end, one
    # puff after the other. Without the player's sheet of it: a launch's cloud made small, whole and in the arcade's light grays for a while, and then going in dots.
    cloud = cels["flame", TRAIL_CLOUD][2]
    gray = (cloud & 31).astype(int) - (cloud >> 10 & 31).astype(int) < 6  # Not what is still fire.
    ys, xs = np.nonzero(np.where(gray, cloud, 0))
    cloud = cloud[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    rows = (np.arange(int(cloud.shape[0] / TRAIL_SMALLER)) * TRAIL_SMALLER + TRAIL_SMALLER / 2).astype(int)
    columns = (np.arange(int(cloud.shape[1] / TRAIL_SMALLER)) * TRAIL_SMALLER + TRAIL_SMALLER / 2).astype(int)
    there = cloud[rows][:, columns] != 0
    across, down = np.zeros_like(there), np.zeros_like(there)
    for y in range(there.shape[0]):
        xs = np.nonzero(there[y])[0]
        if len(xs):
            across[y, xs.min():xs.max() + 1] = True
    for x in range(there.shape[1]):
        ys = np.nonzero(there[:, x])[0]
        if len(ys):
            down[ys.min():ys.max() + 1, x] = True
    solid = across & down
    padded = np.pad(solid, 1)
    inside = padded[:-2, 1:-1] & padded[2:, 1:-1] & padded[1:-1, :-2] & padded[1:-1, 2:]
    code = lambda color: 0x8000 | color[0] >> 3 | (color[1] >> 3) << 5 | (color[2] >> 3) << 10
    puff = np.where(solid, np.where(inside, code(TRAIL_COLORS[0]), code(TRAIL_COLORS[1])), 0).astype(np.uint16)
    dots = np.random.RandomState(15).randint(0, 256, solid.shape)
    frames = [puff] * TRAIL_WHOLE + [np.where(dots >= 256 * (i + 1) // (TRAIL_GOING + 1), puff, 0).astype(np.uint16) for i in range(TRAIL_GOING)]
    places = [(-picture.shape[1] // 2, -picture.shape[0] // 2) for picture in frames]
    # The arcade's own.
    if os.path.exists(SMOKE):
        frames, places = smoke_puffs()
    for i, (picture, (left, top)) in enumerate(zip(frames, places)):
        cels["trail", i] = (left, top, picture)
    sets["trail"] = [("trail", 0)] + [("trail", i) for i in range(len(frames))]


def build():
    cut = main()
    if cut is None:
        return None
    cels, sets, _ = cut
    place_fire(cels, sets)
    return cels, sets


if __name__ == "__main__":
    built = build()
    if built is not None:
        cels, sets = built
        keys = list(cels)
        index = {key: i for i, key in enumerate(keys)}
        japanese.write(TARGET, [cels[key] for key in keys], {}, {name: [index[key] for key in which] for name, which in sets.items()})
        print(f"bradley: {len(keys)} frames, missiles at {[round(angle_of(cels[key][2])) for key in sets['missile']]} degrees")
        if "--preview" in sys.argv:
            painted = {(name, i): cels[key] for name, which in sets.items() for i, key in enumerate(which)}
            japanese.preview(sys.argv[sys.argv.index("--preview") + 1], painted)
