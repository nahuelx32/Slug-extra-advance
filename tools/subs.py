"""The two submarines of Metal Slug 3, which this game does not have, for src/mods/subs.cpp: build/minisub.bin and build/u25u.bin.

And build/u25ugray.bin, the large one's common model.

art/sprites/vehiculos/Mini-Sub 88.png, by Magma Dragoon, has the small one facing left: swimming, by how far its nose is up or down, turning around, rocked by a
hit, falling apart, and what it leaves, with its torpedo at 11 angles and the bubbles of its launch. U25U.png, by Yossho, has the large one closed, with the
hatch behind its bow open, with the one low on its side open, which the arcade does not use, and with both, each still and rocked by a hit, cracking, and its two
halves as they sink and go to pieces, and on its own the balls that it throws and the bubbles. The sheet has it in gray, the common model, and for the red one, the
hard one, its colors are changed one by one for those of the second boat of the swatches at the bottom. The bubbles of both propellers and of the torpedoes are the Slug Mariner's (tools/mariner.py).

Where each frame goes, how long it lasts, the way of all that comes apart and the colors of the blink were measured in the player's clip of the arcade of
2026-12-24, two of its pictures for each step here, by finding these frames in it.

  python -I tools/subs.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FOLDER = os.path.join(ROOT, "art", "sprites", "vehiculos")
SMALL, LARGE = os.path.join(FOLDER, "Mini-Sub 88.png"), os.path.join(FOLDER, "U25U.png")
SMALL_TARGET, LARGE_TARGET, GRAY_TARGET = (os.path.join(ROOT, "build", name) for name in ("minisub.bin", "u25u.bin", "u25ugray.bin"))

# ----- The small one. Its middle is 36 from its nose and 25 over its keel, and a row's frames stand on one line.
MIDDLE, KEEL = 36, 25
SWIMS = (3, 2, 1, 0, 4, 5, 6)  # Of the sheet's, from nose down to nose up.
# What it leaves as it breaks: the frames of each piece, where it is from the sub's middle, with y down, how fast it goes at first and in the end, sideways,
# and how fast up or down until it starts to sink, and when. It gains 0.15 a step, up to 2.
PIECES = {
    "deb0": (range(0, 5), (-8, 4), -0.4, -0.5, 0.05, 26), "deb1": (range(5, 10), (27, -4), 1.1, 0.9, 0.9, 6), "deb2": (range(10, 15), (10, -20), 1.5, 1.1, -0.35, 24),
    "deb3": (range(15, 20), (-15, 14), -1.1, -1.6, 1.5, 4), "deb4": (range(20, 25), (12, -12), 1.9, 0.6, -0.1, 18), "deb5": (range(25, 30), (-20, 8), -2.0, -1.2, 1.4, 6),
    "deb6": (range(30, 35), (-31, 0), -1.9, -1.4, 0.2, 9),
}
PIECE_STEPS, PIECE_BLINKS, SINKS, GAINS = 74, 14, 2.0, 0.15
# The bubbles of a launch, a frame of the sheet for each step, and where the middle of each is from the torpedo's as it leaves.
LAUNCH = (0, 1, 2, 2, 3, 4, 4, 5, 6, 6, 7, 7, 8, 8, 8, 9, 9, 9, 10, 10, 10, 11, 11, 11)
LAUNCH_AT = ((4, 0), (0, 0), (-4, 0), (-5, 0), (-6, 0), (-6, -1), (-7, -2), (-8, 0), (-9, 0), (-11, -1), (-11, -4), (-12, -4))
# In the blink of a hit each of its colors is another. The sub's grays go to orange.
SMALL_LIT = {(16, 24, 16): (32, 16, 0), (40, 48, 40): (176, 40, 16), (64, 72, 64): (200, 72, 32), (88, 96, 88): (216, 112, 48), (112, 120, 112): (232, 152, 80), (160, 168, 160): (248, 232, 144),
             (232, 232, 232): (240, 240, 224), (88, 0, 0): (88, 0, 0), (120, 16, 0): (176, 32, 8), (144, 40, 0): (192, 80, 24), (176, 72, 0): (224, 112, 48), (200, 120, 0): (232, 120, 48),
             (136, 120, 96): (200, 72, 32), (168, 152, 128): (232, 152, 72), (208, 192, 168): (248, 232, 144)}

# ----- The large one: 164 by 75 as it is still, and its frames keep the corner of that.
HALF_WIDE, HALF_TALL = 82, 37
HATCH = (-25, -1)  # The middle of the hatch from the boat's, with y down.
# In its blink only its darkest ones change.
LARGE_LIT = {(0, 0, 0): (64, 0, 0), (8, 0, 0): (88, 0, 0), (16, 0, 0): (72, 0, 0), (48, 16, 0): (72, 16, 0), (72, 40, 0): (96, 32, 0), (40, 32, 24): (64, 40, 8)}
# Its halves, a frame for so many steps each, and how far down it is by the last of each: the stern's as measured, and the bow, which rocks covered in
# the clip, by the same.
SINK_STEPS = (1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 5, 10)
STERN_AT, BOW_AT, GOES_STEPS = (63, 0), (0, 28), 2
BOW = ((37, 112), (162, 238), (294, 371), (424, 500), (558, 635), (693, 768), (820, 893), (964, 1039), (1105, 1179), (1250, 1323), (1395, 1468), (1545, 1618))
BONES = ((112, 152), (238, 279), (371, 412), (500, 544), (635, 681), (768, 818), (893, 950), (1039, 1095), (1179, 1240), (1323, 1390), (1468, 1540))
BOW_GOES = ((60, 140), (146, 226), (234, 316), (324, 410), (418, 508), (518, 611), (624, 712), (728, 816), (828, 918), (952, 1024))
STERN_GOES = ((36, 144), (154, 264), (278, 392), (400, 516), (528, 646), (660, 780), (784, 908), (918, 1040), (1058, 1176), (1200, 1300))
PUFFS = ((58, 80), (84, 104), (112, 133), (135, 157), (164, 188), (194, 218), (224, 247), (250, 265), (268, 289), (292, 314))
SPLASHES = ((56, 82), (90, 124), (134, 170), (173, 215), (217, 260), (260, 306), (307, 352), (356, 401), (404, 450), (452, 497), (499, 545), (546, 592), (593, 640))
PUFF_LINE, SPLASH_LINE = 2142, 2188  # The rows of the sheet that are at the hatch.
# The bubbles of the side hatch, which no clip shows, so where they go is by eye: along the top of the open door, over the one of the other side, seen behind the deck,
# and under the opening as something comes out. The middle of the first, by the boat's middle with y down, the row of the sheet that is there, and each frame's columns.
DOOR_AT, DOOR_LINE, FAR_DOOR_AT, FAR_DOOR_LINE, OUT_AT, OUT_LINE = (16, 13), 2351, (-21, -11), 2331, (12, 42), 2290
DOOR = ((54, 90), (98, 144), (152, 206), (210, 262), (272, 326), (332, 388), (394, 450), (458, 512), (518, 566), (572, 616), (624, 666), (672, 714))
FAR_DOOR = ((84, 104), (140, 160), (196, 218), (254, 276), (318, 340), (378, 400), (442, 464), (502, 526), (558, 582), (612, 632), (664, 684), (712, 728))
OUT = ((60, 100), (108, 148), (152, 194), (196, 242), (246, 296), (297, 346), (347, 397), (398, 448), (449, 499), (504, 556), (557, 604))


def codes_of(pixels):
    """The file's words for an RGBA picture."""
    r, g, b = (pixels[..., i].astype(np.uint16) >> 3 for i in range(3))
    return np.where(pixels[..., 3] > 127, 0x8000 | r | g << 5 | b << 10, 0).astype(np.uint16)


def frames(image, top, bottom, runs=None, count=None, left=0, right=None, gap=3):
    """The pictures of a row, each with its corner in the sheet: by the columns given, or where columns are empty."""
    art = image[top:bottom, :right, 3] > 127
    if runs is None:
        runs, start = [], None
        for x, there in enumerate([*art.any(axis=0), False]):
            if x < left:
                continue
            if there and start is None:
                start = x
            elif not there and start is not None:
                if runs and start - runs[-1][1] < gap:
                    runs[-1][1] = x
                else:
                    runs.append([start, x])
                start = None
        runs = [run for run in runs if run[1] - run[0] >= 4]
    if count is not None and len(runs) != count:
        sys.exit(f"subs: the row at {top} has {len(runs)} frames and not {count}: {runs}")
    found = []
    for x0, x1 in runs:
        ys, xs = np.nonzero(art[:, x0:x1])
        x, y = x0 + int(xs.min()), top + int(ys.min())
        found.append((x, y, image[y:top + int(ys.max()) + 1, x:x0 + int(xs.max()) + 1]))
    return found


def recolored(pixels, colors):
    out = pixels.copy()
    for old, new in colors.items():
        out[(pixels[..., :3] == old).all(axis=2) & (pixels[..., 3] > 127), :3] = new
    return out


class Sheet:
    def __init__(self):
        self.cels, self.sets, self.known = [], {}, {}

    def cel(self, left, top, pixels):
        picture = codes_of(pixels) if pixels.ndim == 3 else pixels
        key = (left, top, picture.shape, picture.tobytes())
        if key not in self.known:
            self.known[key] = len(self.cels)
            self.cels.append((int(left), int(top), picture))
        return self.known[key]

    def add(self, name, cels):
        self.sets[name] = [self.cel(*cel) for cel in cels]

    def write(self, target):
        japanese.write(target, self.cels, {}, self.sets)
        print(f"subs: {os.path.basename(target)}, {len(self.cels)} pictures")


BLANK = np.zeros((1, 1), np.uint16)


def small():
    image = np.array(Image.open(SMALL).convert("RGBA"))
    sheet = Sheet()
    rows = {"swim": frames(image, 30, 86, count=5) + frames(image, 106, 162, count=2, right=200), "turn": frames(image, 196, 258, count=5, right=380) + frames(image, 272, 330, count=5, right=380),
            "hit": frames(image, 514, 572, count=6), "fall": frames(image, 600, 660, count=6)}
    lines = {"swim": (83, 83, 83, 83, 83, 159, 159), "turn": (253,) * 5 + (326,) * 5, "hit": (568,) * 6, "fall": (658,) * 6}  # The row of the keel, in the sheet.

    def placed(name, i, lit=False):
        x, y, pixels = rows[name][i]
        left = -MIDDLE if name in ("swim", "hit") else -(pixels.shape[1] // 2)
        return left, y - lines[name][i] + KEEL, recolored(pixels, SMALL_LIT) if lit else pixels

    for name in rows:
        order = SWIMS if name == "swim" else range(len(rows[name]))
        sheet.add(name, [placed(name, i) for i in order])
        if name != "fall":
            sheet.add(name + "l", [placed(name, i, True) for i in order])
    centered = lambda pixels, x=0, y=0: (x - pixels.shape[1] // 2, y - pixels.shape[0] // 2, pixels)
    sheet.add("torp", [centered(pixels) for _, _, pixels in frames(image, 364, 385, count=11, right=385)])
    clouds = [pixels for _, _, pixels in frames(image, 400, 434, ((44, 58), (64, 92), (100, 140), (148, 186), (200, 242), (254, 296)))
              + frames(image, 448, 488, ((38, 76), (86, 126), (134, 172), (182, 216), (224, 256), (262, 292)))]
    sheet.add("launch", [centered(clouds[i], *LAUNCH_AT[i]) for i in (LAUNCH[0], *LAUNCH)])  # An effect with a step a frame shows its second one first.
    pieces = frames(image, 694, 728, count=15, gap=5) + frames(image, 738, 770, count=10, gap=5) + frames(image, 777, 809, count=10, gap=5)
    for name, (which, (x, y), fast, slow, up, sinks) in PIECES.items():
        way, x, y, vy = [], float(x), float(y), up
        back_and_forth = [*which, *list(which)[-2:0:-1]]
        for step in range(PIECE_STEPS):
            pixels = pieces[back_and_forth[step // 2 % len(back_and_forth)]][2]
            hidden = step >= PIECE_STEPS - PIECE_BLINKS and step % 2 == 1
            way.append((0, 0, BLANK) if hidden else centered(pixels, round(x), round(y)))
            x += fast + (slow - fast) * min(step, 20) / 20
            y += vy
            if step >= sinks:
                vy = min(SINKS, vy + GAINS)
        sheet.add(name, [way[0], *way])
    # The bubbles that come out of its bow and go up along the tower before a volley: the large one's hatch has the same.
    if os.path.exists(LARGE):
        rise = (0, 2, 5, 8, 11, 14, 17, 18, 19, 20)
        puffs = frames(np.array(Image.open(LARGE).convert("RGBA")), 2120, 2144, PUFFS)
        sheet.add("breath", [centered(pixels, -18, -rise[max(0, i - 1)]) for i, (_, _, pixels) in enumerate([puffs[0], *puffs])])
    else:
        sheet.add("breath", [(0, 0, BLANK)])
    sheet.write(SMALL_TARGET)
    return sheet


def large(gray=False):
    """The red one, with the balls and the bubbles of both, or the gray one, which has only what is its own."""
    image = np.array(Image.open(LARGE).convert("RGBA"))
    for title in ((140, 157, 20, 86), (486, 505, 20, 80), (2084, 2104, 44, 130)):  # Titles that are close to a row.
        image[title[0]:title[1], title[2]:title[3]] = 0
    # The two boats of the swatches are the same picture, so a color of the first is a color of the second. Not in the effects, which have their own.
    colors = {}
    for old, new in zip(image[2409:2485, 33:197].reshape(-1, 4), image[2409:2485, 231:395].reshape(-1, 4)):
        if old[3] > 127:
            colors[tuple(int(v) for v in old[:3])] = tuple(int(v) for v in new[:3])
    if len(colors) != 15:
        sys.exit(f"subs: the U25U's swatches have {len(colors)} colors and not 15")
    brown = image.copy()
    if not gray:
        brown[:2110] = recolored(image[:2110], colors)
    # The gray one's blink is by the same entries. It was not seen: the clip has the red one.
    lit = {old: LARGE_LIT[new] for old, new in colors.items() if new in LARGE_LIT} if gray else LARGE_LIT
    sheet = Sheet()
    # The lit ones go by the sheet's own colors, as two of them are one in the arcade's. With an s the side hatch is open, or opens, and with a t or an o the one of the deck is.
    rows = {"idle": (50, 132, 2, 400), "hit": (140, 236, 7, None), "open": (285, 365, 4, None), "idleo": (392, 474, 2, None), "hito": (488, 580, 7, None),
            "side": (628, 714, 7, None), "sidet": (984, 1070, 7, None), "hits": (870, 955, 7, None), "hitst": (1299, 1385, 7, None), "opens": (1087, 1167, 4, None)}
    whole = {"side": (747, 827), "sidet": (1194, 1272)}  # And with the door all the way open, which is a row of its own.
    for name, (top, bottom, count, right) in rows.items():
        row = frames(brown, top, bottom, count=count, right=right) + (frames(brown, *whole[name], count=1) if name in whole else [])
        sheet.add(name, [(-HALF_WIDE, -HALF_TALL, pixels) for _, _, pixels in row])
        sheet.add(name + "l", [(-HALF_WIDE, -HALF_TALL, recolored(pixels, lit)) for _, _, pixels in row])
    for names, top, bottom, line in ((("crack", "cracko"), 1441, 1524, 1444), (("cracks", "crackst"), 1557, 1642, 1560)):
        cracks = frames(brown, top, bottom, count=8)
        for name, four in zip(names, (cracks[:4], cracks[4:])):
            sheet.add(name, [(-HALF_WIDE, y - line - HALF_TALL, pixels) for _, y, pixels in four])

    # The halves go down a pixel a step once they are apart, from where they were in the boat.
    def sinks(row, at, base, goes, drift):
        """With each frame's own place in the sheet's row, from the first one's middle."""
        way, step = [], 0
        for i, (x, y, pixels) in enumerate(row):
            for _ in range(SINK_STEPS[i]):
                middle = at[0] + row[0][2].shape[1] / 2 + drift * step
                way.append((round(middle - pixels.shape[1] / 2) - HALF_WIDE, y - base + at[1] + step - HALF_TALL, pixels))
                step += 1
        last_x, last_y = way[-1][0] + row[-1][2].shape[1] / 2, way[-1][1] + row[-1][2].shape[0]
        for i, (_, _, pixels) in enumerate(goes):
            for _ in range(GOES_STEPS):
                way.append((round(last_x - pixels.shape[1] / 2), round(last_y - 28 - pixels.shape[0] / 2 + i), pixels))
        return way

    stern = sinks(frames(brown, 1892, 1970, count=12), STERN_AT, 1894, frames(brown, 1984, 2110, STERN_GOES), 0.1)
    bow_row = frames(brown, 1685, 1765, BOW)
    bow = sinks(bow_row, BOW_AT, 1687, frames(brown, 1766, 1862, BOW_GOES), -0.3)
    bones, step = [], 0
    for i, (x, y, pixels) in enumerate(frames(brown, 1685, 1765, BONES)):  # The timbers between them, which stay with the bow, and are gone by the end.
        for _ in range(2):
            bones.append((bow[step][0] + x - bow_row[i][0], bow[step][1] + y - bow_row[i][1], pixels))
            step += 1
    for name, way in (("stern", stern), ("bow", bow), ("bones", bones)):
        sheet.add(name, [way[0], *way])

    if gray:
        sheet.write(GRAY_TARGET)
        return sheet

    balls = [pixels for _, _, pixels in frames(image, 2203, 2220, count=4, right=130) + frames(image, 2222, 2240, count=4, right=130)]
    centered = lambda pixels: (-(pixels.shape[1] // 2), -(pixels.shape[0] // 2), pixels)
    sheet.add("ball", [centered(balls[0]), centered(balls[4])])
    # What it leaves behind on each step: smaller and smaller, in the colors of the ball of that step, which has two that go by turns.
    sheet.add("tail0", [centered(balls[i]) for i in (5, 5, 2, 7)])
    sheet.add("tail1", [centered(balls[i]) for i in (1, 1, 6, 3)])
    # At the hatch: a puff as it opens, and a splash as each ball comes out.
    above = lambda row, line: [(HATCH[0] - pixels.shape[1] // 2, HATCH[1] + 11 + y - line, pixels) for _, y, pixels in row]
    puffs = above(frames(image, 2120, 2144, PUFFS), PUFF_LINE)
    sheet.add("puff", [puffs[0], *puffs])
    splashes = above(frames(image, 2157, 2194, SPLASHES), SPLASH_LINE)
    sheet.add("splash", [splashes[0], *splashes])
    around = lambda row, runs, at, line: [(at[0] - (x1 - x0) // 2 + x - x0, at[1] + y - line, pixels) for (x, y, pixels), (x0, x1) in zip(row, runs)]
    for name, top, bottom, runs, at, line in (("door", 2344, 2376, DOOR, DOOR_AT, DOOR_LINE), ("fardoor", 2322, 2343, FAR_DOOR, FAR_DOOR_AT, FAR_DOOR_LINE), ("out", 2253, 2296, OUT, OUT_AT, OUT_LINE)):
        bubbles = around(frames(image, top, bottom, runs), runs, at, line)
        sheet.add(name, [bubbles[0], *bubbles])
    sheet.write(LARGE_TARGET)
    return sheet


def preview(sheets, target):
    """Every set in a row of its own, each picture around its place."""
    rows = []
    for sheet in sheets:
        for name, which in sheet.sets.items():
            which = which if len(which) < 16 else which[::4]
            left, top = min(sheet.cels[i][0] for i in which), min(sheet.cels[i][1] for i in which)
            wide, tall = max(sheet.cels[i][0] + sheet.cels[i][2].shape[1] for i in which) - left + 4, max(sheet.cels[i][1] + sheet.cels[i][2].shape[0] for i in which) - top + 4
            row = np.full((tall, wide * len(which), 3), (24, 104, 112), np.uint8)
            for n, i in enumerate(which):
                x, y, picture = sheet.cels[i]
                rgb = np.stack([(picture >> shift & 31) << 3 for shift in (0, 5, 10)], axis=2).astype(np.uint8)
                part = row[y - top:y - top + picture.shape[0], n * wide + x - left:n * wide + x - left + picture.shape[1]]
                part[picture != 0] = rgb[picture != 0]
                if 0 <= -top < tall and 0 <= -left < wide:
                    row[-top, n * wide - left] = (255, 0, 255)
            rows.append(row)
    wide = max(row.shape[1] for row in rows)
    out = np.zeros((sum(row.shape[0] + 2 for row in rows), wide, 3), np.uint8)
    y = 0
    for row in rows:
        out[y:y + row.shape[0], :row.shape[1]] = row
        y += row.shape[0] + 2
    Image.fromarray(out).save(target)


def main():
    made = []
    for sheet, target, make in ((SMALL, SMALL_TARGET, small), (LARGE, LARGE_TARGET, large), (LARGE, GRAY_TARGET, lambda: large(gray=True))):
        if os.path.exists(sheet):
            made.append(make())
            continue
        if os.path.exists(target):
            os.remove(target)
        print(f"subs: no {os.path.basename(sheet)}, nothing written for it")
    if "--preview" in sys.argv and made:
        preview(made, sys.argv[sys.argv.index("--preview") + 1])


if __name__ == "__main__":
    main()
