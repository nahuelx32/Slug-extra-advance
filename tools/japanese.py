"""The Japanese soldiers of Mission 2 and the Dungeon, from the player's rip of the arcade's, for src/mods/japanese.cpp: build/japanese.bin, in
green, and build/japanese_red.bin, the same in the red of the kamikazes, those that light their fuse as they die.

art/sprites/soldado japones nuevo.png is rows of frames under titles that say what each is (IDLE, SHUFFLING, RUNNING...), a soldier facing left, on an
empty background, or on a flat one (TEAL) where each frame has a cell of the same size. The GBA's 96 frames (0x0863E49C) are the arcade's, one of
every two or three, pixel by pixel: ANCHORS has which is which, so those say where each row's frames go from the soldier's place, and the rest go
where they look most like their neighbors. The sheet's height is kept within a row.

ANIMATIONS gives each animation of the GBA (0x08631774, by its number) the arcade's frames for each frame it shows, so that the arcade's whole
animation plays in the time of the game's: nothing the game counts by an animation changes. What is drawn for a frame of an animation is found by
the place of its command in the ROM. A title's (UNUSED) frames go only where the GBA's own animations have them, as going on all fours.

  python -I tools/japanese.py [--preview OUT.png [--red]]
"""
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image, ImageDraw

import items_export
import soldier_deaths
import sprite_art
import sprites

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "soldado japones nuevo.png")
TARGET = os.path.join(ROOT, "build", "japanese.bin")
TARGET_RED = os.path.join(ROOT, "build", "japanese_red.bin")
TEAL = (60, 199, 182)
GBA_FRAMES, GBA_ANIMATIONS = 0x0863E49C, 0x08631774

# The rows of the sheet, top and bottom, by name, under their titles.
ROWS = {
    "idle": (16, 53), "idle2": (61, 102), "idle_sword": (112, 160),
    "shuffle": (192, 228), "shuffle_back": (236, 272), "shuffle_sword": (280, 328), "shuffle_sword_back": (336, 384),
    "run": (416, 456), "run_sword": (464, 522), "turn": (554, 595), "turn_sword": (603, 651),
    "toss": (683, 720), "bomb": (728, 750), "draw": (833, 884), "slash": (916, 974),
    "down": (1006, 1042), "fours": (1050, 1070), "fours_walk": (1078, 1099), "fours_toss": (1107, 1137), "fours_turn": (1145, 1167),
    "fall": (1199, 1239), "jump": (1344, 1391), "leap": (1399, 1439), "shot": (1471, 1517), "back": (1525, 1562), "kamikaze": (1706, 1748),
}
# Rows whose frames are in cells: top, bottom, how far apart, how wide, and how many.
CELLS = {
    "land": (1247, 1283, 51, 47, 8), "dust": (1291, 1312, 59, 55, 6),
    "burst": (1570, 1625, 66, 62, 14), "smoke": (1979, 2040, 32, 28, 15),
    "burn1": (2072, 2136, 60, 56, 12), "burn2": (2144, 2208, 60, 56, 12), "burnfall": (2216, 2280, 60, 56, 15), "burnlie": (2284, 2348, 60, 56, 5),
    "blaze": (2356, 2420, 61, 57, 12), "char": (2428, 2492, 61, 57, 15), "crumble": (2496, 2560, 61, 57, 15), "ashes": (2564, 2628, 61, 57, 8),
}
# What the bomb leaves, under its row, in cells of 20 by 18: a puff where it comes down and sparks where its fuse touches the ground. Top, how many, and
# where a cell's corner goes from the bomb's place, on the ground. The places and the steps of each frame were found in the arcade's picture, where
# these cells are pixel by pixel (ARCADE_NOTES.md).
LEFT_BEHIND = {"puff": (758, 12, -8, -16), "sparks": (784, 11, -6, -10)}
LEFT_STEPS = {"puff": (1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3), "sparks": (1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2)}
# The middle of the ball is this far over the bomb's place, as in the GBA's own frame and in the arcade.
BALL_UP, BALL_RADIUS = 7, 7.5

# A frame of the GBA and the arcade's that it is, found by their shapes (0.98 or more of them alike): the GBA's says where the arcade's goes.
ANCHORS = {
    "idle": {0: 0, 2: 1, 3: 2}, "idle2": {5: 3}, "idle_sword": {5: 0x1C}, "shuffle": {0: 0x4C, 2: 0x4D, 3: 0x4E}, "shuffle_back": {0: 0x4C},
    "shuffle_sword": {2: 0x29, 3: 0x2A}, "shuffle_sword_back": {2: 0x29, 3: 0x2A},
    "run": {0: 0x10, 2: 0x11, 4: 0x12, 6: 0x13, 8: 0x14, 10: 0x15},
    "run_sword": {1: 0x27, 2: 0x1D, 4: 0x1E, 6: 0x1F, 8: 0x20, 10: 0x21, 12: 0x22}, "turn": {1: 0x0F}, "turn_sword": {1: 0x2B},
    "toss": {3: 0x2D, 6: 0x2E, 9: 0x2F, 10: 0x30, 13: 0x31, 15: 0x32, 17: 0x33, 19: 0x34, 22: 0x2D},
    "draw": {1: 0x17, 5: 0x18, 7: 0x19, 11: 0x1A, 13: 0x1B}, "slash": {1: 0x23, 3: 0x24, 5: 0x24, 6: 0x25, 8: 0x26, 10: 0x26},
    "down": {3: 6}, "fours": {0: 7, 1: 8, 3: 9, 5: 8}, "fours_walk": {0: 0xA, 2: 0xB, 4: 0xC, 7: 0xD, 9: 0xE},
    "fours_toss": {0: 0x35, 4: 0x36, 10: 0x37, 12: 0x38, 17: 0x39}, "fours_turn": {2: 0x16}, "fall": {0: 0x3A, 1: 0x3B},
    "jump": {0: 0x4F, 2: 0x50, 5: 0x51, 6: 0x52, 7: 0x51, 10: 0x50, 12: 0x4F}, "leap": {0: 0x53, 2: 0x54, 4: 0x55, 6: 0x56, 8: 0x57},
    "back": {1: 0x5B, 5: 0x5C, 9: 0x5D, 13: 0x5E, 17: 0x5F},
    "kamikaze": {1: 0x3F, 3: 0x40, 5: 0x41, 7: 0x42, 11: 0x43, 12: 0x44, 13: 0x45, 14: 0x46, 15: 0x47, 16: 0x48, 17: 0x49, 19: 0x4B, 20: 0x4A},
}


def r(name, first, last):
    """Frames first to last of a row, either way."""
    way = 1 if last >= first else -1
    return [(name, i) for i in range(first, last + way, way)]


# For each animation the arcade's frames: a list that goes evenly over all of it, or a list for each frame the GBA shows, in order.
SLASH = [r("slash", 2, 5), [("slash", 6)], [("slash", 7)], r("slash", 8, 11)]
ANIMATIONS = {
    0x00: r("idle", 0, 5), 0x01: r("idle", 0, 5), 0x03: r("idle_sword", 0, 5), 0x04: r("idle2", 0, 5),
    0x02: [r("fours", 0, 0), r("fours", 1, 2), r("fours", 3, 3), r("fours", 4, 5), r("fours", 0, 0), r("fours", 1, 2), r("fours", 3, 3), r("fours", 4, 5)],
    0x05: r("down", 3, 0), 0x06: r("down", 0, 3), 0x07: r("draw", 14, 0), 0x08: r("draw", 0, 14), 0x09: r("fall", 0, 1),
    0x0A: r("land", 0, 7), 0x0B: r("land", 0, 5) + r("down", 2, 3), 0x0C: r("run", 0, 11), 0x0D: r("fours_walk", 0, 9), 0x0E: r("run_sword", 2, 13),
    0x0F: r("run_sword", 0, 1), 0x10: r("run_sword", 1, 0), 0x11: r("turn", 0, 2), 0x12: r("fours_turn", 0, 4), 0x13: r("turn_sword", 0, 2),
    0x14: r("run_sword", 1, 0) + r("turn_sword", 0, 2), 0x15: r("shuffle", 0, 5), 0x16: r("fours_walk", 0, 9), 0x17: r("shuffle_sword", 0, 5),
    0x18: r("shuffle_back", 0, 5), 0x19: r("shuffle_sword_back", 0, 5), 0x1A: r("fours_walk", 0, 0) + r("fours_walk", 9, 1),
    0x1B: r("jump", 0, 5), 0x1C: [r("jump", 5, 5), r("jump", 6, 6), r("jump", 7, 7)], 0x1D: [r("jump", 8, 10), r("jump", 11, 12)],
    0x1E: r("leap", 0, 5), 0x1F: [r("leap", 5, 5), r("leap", 6, 6)], 0x20: r("leap", 7, 9),
    0x21: [r("toss", 2, 3), r("toss", 5, 7), r("toss", 9, 9), r("toss", 10, 10), r("toss", 11, 11), r("toss", 10, 10), r("toss", 9, 11), r("toss", 12, 13),
           r("toss", 14, 15), r("toss", 16, 17), r("toss", 18, 19), r("toss", 20, 21), r("toss", 22, 23)],
    0x22: [r("fours_toss", 0, 2), r("fours_toss", 3, 8), r("fours_toss", 9, 10), r("fours_toss", 11, 15), r("fours_toss", 16, 19)],
    0x23: [r("slash", 0, 1)] + SLASH, 0x24: [r("idle_sword", 5, 5), r("slash", 0, 0), r("slash", 1, 1)] + SLASH,
    0x25: [r("kamikaze", 0, 1), r("kamikaze", 2, 3), r("kamikaze", 4, 5), r("kamikaze", 6, 7), r("kamikaze", 8, 11)],
}
# The one that lies and lights its fuse, 0x26, is each frame of the arcade's from 12 on, then the last two by turns, with the smoke of the fuse.
LIT = 0x26

# The sets that japanese.cpp plays by itself: the deaths, the bomb, and what it leaves.
DEATHS = {"shot": r("shot", 0, 19), "back": r("back", 0, 17), "burst": r("burst", 0, 13), "burnrun": r("burn1", 0, 11) + r("burn2", 0, 11),
          "burnfall": r("burnfall", 0, 14) + r("burnlie", 0, 4), "blaze": r("blaze", 0, 11), "char": r("char", 0, 14) + r("crumble", 0, 14) + r("ashes", 0, 7)}

# The colors of each frame of KAMIKAZE are in a small square under it, 4 by 4 colors of 2 by 2 pixels, which go redder one by one. The same square
# beside the soldier at the bottom of the sheet has the colors the frames are drawn in.
SQUARE_NOW, SQUARE_PLAIN = 1752, (21, 2644)
# The kamikazes' own, in the square of the other soldier at the bottom, which is where KAMIKAZE's start too: only the clothes and the skin differ, and no smoke,
# fire or dust of the sheet has those colors.
SQUARE_RED = (58, 2644)


def drawn(image):
    return (image[:, :, 3] >= 128) & ~((image[:, :, :3] == TEAL).all(axis=2))


def codes_of(pixels, art):
    top5 = pixels[:, :, :3].astype(np.uint16) >> 3
    return np.where(art, 0x8000 | top5[:, :, 0] | top5[:, :, 1] << 5 | top5[:, :, 2] << 10, 0).astype(np.uint16)


def gba_place(number):
    """Left and top of what a frame of the GBA draws, from the soldier's place."""
    frame = sprites.u32(GBA_FRAMES + number * 4)
    image = np.array(sprites.draw_frame(frame, [(0, 0, 0, 0)] + [(255, 255, 255, 255)] * 15))[:, :, 3] > 0
    ys, xs = np.nonzero(image)
    left, top = items_export.frame_box(frame)
    return left + int(xs.min()), top + int(ys.min())


def squares(image):
    """Where the squares of colors under KAMIKAZE's frames start."""
    row = drawn(image[SQUARE_NOW + 4:SQUARE_NOW + 5])[0]
    return [x for x in range(1, len(row)) if row[x] and not row[x - 1]]


def square_colors(image, x, y):
    return [tuple(int(v) for v in image[y + 2 * (i // 4), x + 2 * (i % 4), :3]) for i in range(16)]


def solid(image, x, y):
    return [image[y + 2 * (i // 4), x + 2 * (i % 4), 3] >= 128 for i in range(16)]


def recolored(picture, changes):
    out = picture.copy()
    for old, new in changes:
        out[picture == old] = new
    return out


def cut_rows(image, art, codes):
    """Every frame of every row as (left, top, codes) from the soldier's place."""
    cels = {}
    for name, (top, bottom) in ROWS.items():
        boxes = soldier_deaths.pieces_of(art, top, bottom)
        pictures = [codes[y0:y1, x0:x1] for x0, y0, x1, y1 in boxes]
        if name == "bomb":
            # Around the ball, which is the same in all, so that it does not go up and down as it rolls.
            for i, (x0, y0, x1, y1) in enumerate(boxes):
                x, y = ball_middle(dull(image[y0:y1, x0:x1], art[y0:y1, x0:x1]))
                cels[name, i] = (-x, -y - BALL_UP, pictures[i])
            continue
        anchors = {i: gba_place(number) for i, number in ANCHORS.get(name, {}).items()}
        if not anchors:  # On its feet, with its middle on the soldier's.
            anchors = {0: (-(boxes[0][2] - boxes[0][0]) // 2 + 2, boxes[0][1] - boxes[0][3])}
        # Where the ground is in the sheet, by the nearest of those that are placed on each side, as one that falls has a place of its own in each frame.
        grounds = {i: boxes[i][1] - place[1] for i, place in anchors.items()}

        def ground_of(i):
            before, after = max((k for k in grounds if k <= i), default=None), min((k for k in grounds if k >= i), default=None)
            near = [k for k in (before, after) if k is not None]
            return int(round(sum(grounds[k] for k in near) / len(near)))

        lefts = {i: place[0] for i, place in anchors.items()}
        while len(lefts) < len(boxes):
            # The next one is next to one that is placed, the nearest to an anchor first.
            i = min((i for i in range(len(boxes)) if i not in lefts and (i - 1 in lefts or i + 1 in lefts)), key=lambda i: min(abs(i - k) for k in anchors))
            near = i - 1 if i - 1 in lefts else i + 1
            dy = boxes[i][1] - boxes[near][1]
            lefts[i] = lefts[near] + sprite_art.best_row_dx(pictures[near], pictures[i], dy)
        for i, box in enumerate(boxes):
            cels[name, i] = (lefts[i], box[1] - ground_of(i), pictures[i])
    return cels


def dull(pixels, art):
    """What is not fire, smoke or blood: its red is not far over its green."""
    p = pixels[:, :, :3].astype(int)
    return art & ~((p[:, :, 0] >= 232) | (p[:, :, 0] > 2 * p[:, :, 1] + 16) | ((p[:, :, 2] < 40) & (p[:, :, 0] > 170)))


def ball_middle(art):
    """Where a ball of BALL_RADIUS fits best in what is not fire."""
    ys, xs = np.nonzero(art)
    fits = [(int(np.where((ys - y) ** 2 + (xs - x) ** 2 <= BALL_RADIUS ** 2, 1, -1).sum()), -abs(x - xs.mean()) - abs(y - ys.mean()), x, y)
            for y in range(art.shape[0]) for x in range(art.shape[1])]
    return max(fits)[2:]


def cut_left_behind(codes, cels):
    for name, (top, count, left, up) in LEFT_BEHIND.items():
        for i in range(count):
            piece = codes[top:top + 18, i * 20:i * 20 + 20]
            ys, xs = np.nonzero(piece)
            x0, y0 = int(xs.min()), int(ys.min())
            cels[name, i] = (left + x0, up + y0, piece[y0:int(ys.max()) + 1, x0:int(xs.max()) + 1])


def cut_cells(image, art, codes, cels):
    for name, (top, bottom, apart, width, count) in CELLS.items():
        cells = [(i * apart, i * apart + width) for i in range(count)]
        # All the cells of a row share one place: the middle of the body over the row's first frames, and the row's bottom on the ground.
        middle = width // 2
        if name in ("burst", "burn1", "burn2", "burnfall", "burnlie", "blaze", "char", "crumble", "ashes"):
            xs = [np.nonzero(dull(image[top:bottom, x0:x1], art[top:bottom, x0:x1]))[1] for x0, x1 in cells[:3]]
            xs = np.concatenate(xs)
            if len(xs) > 200:
                middle = int(round(float(np.median(xs))))
        if name in ("burnlie", "ashes", "crumble"):
            middle = width // 2
        if name == "land":
            middle = place_land(codes, cells[2], top, bottom)
        for i, (x0, x1) in enumerate(cells):
            ys, xs = np.nonzero(art[top:bottom, x0:x1])
            if len(ys) == 0:
                cels[name, i] = (0, 0, np.zeros((1, 1), dtype=np.uint16))
                continue
            a, b, c, d = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
            cels[name, i] = (int(a) - middle, int(c) - (bottom - top), codes[top + c:top + d, x0 + a:x0 + b])


def place_land(codes, cell, top, bottom):
    """Which column of a cell of the landing is the soldier's, by the GBA's frame 3D, which is one of them."""
    frame = sprites.u32(GBA_FRAMES + 0x3D * 4)
    mask = np.array(sprites.draw_frame(frame, [(0, 0, 0, 0)] + [(255, 255, 255, 255)] * 15))[:, :, 3] > 0
    ys, xs = np.nonzero(mask)
    left = items_export.frame_box(frame)[0] + int(xs.min())
    picture = codes[top:bottom, cell[0]:cell[1]] != 0
    return int(np.nonzero(picture)[1].min()) - left


def together(*parts):
    """Several frames in one, the first one in front."""
    left, top = min(p[0] for p in parts), min(p[1] for p in parts)
    right, bottom = max(p[0] + p[2].shape[1] for p in parts), max(p[1] + p[2].shape[0] for p in parts)
    out = np.zeros((bottom - top, right - left), dtype=np.uint16)
    for x, y, picture in reversed(parts):
        place = out[y - top:y - top + picture.shape[0], x - left:x - left + picture.shape[1]]
        place[picture != 0] = picture[picture != 0]
    return left, top, out


def commands(number):
    """What an animation of the GBA shows: for each wait, where the game's reading of it starts (what its record keeps while it waits), the frame
    before it and how long it is, in halves of a step. A sound or a call, 05, 0A and 10, moves that place past itself, so each wait can have several. A loop back is read from its own place the first time, so that place goes with the first frame
    of the loop. (The commands, read from 0x08011638: 01 04 and 6 bytes a frame, 00 nn a wait, 02 nn a loop's start, 03 its end, 04 the end.)"""
    table = [sprites.u32(GBA_ANIMATIONS + i * 4) for i in range(54)]
    at = table[number]
    starts = [at]
    found, loop, frame = [], 0, None
    for _ in range(200):
        op = sprites.ROM[at - sprites.BASE]
        if op == 1:
            frame = sprites.ROM[at - sprites.BASE + 2] << 8 | sprites.ROM[at - sprites.BASE + 3]
            at += 8
        elif op == 0:
            found.append((starts, frame, sprites.ROM[at - sprites.BASE + 1]))
            at += 2
            starts = [at]
        elif op == 2:
            loop = len(found)
            at += 2
        elif op == 3:
            found[loop][0].extend(starts)
            return found
        elif op == 4:
            return found
        else:
            at += 2  # Each with one byte.
            starts.append(at)
    return found


def write(target, used, slots, sets):
    """For msa::load_sheet, in src/mods/enemy_sheets.cpp."""
    os.makedirs(os.path.dirname(target), exist_ok=True)
    with open(target, "wb") as f:
        f.write(b"MSAJ" + struct.pack("<III", len(used), len(slots), len(sets)))
        for left, top, picture in used:
            f.write(struct.pack("<hhHH", left, top, picture.shape[1], picture.shape[0]) + picture.astype("<u2").tobytes())
        for at, (length, frames) in sorted(slots.items()):
            f.write(struct.pack(f"<III{len(frames)}I", at, length, len(frames), *frames))
        for name, frames in sets.items():
            f.write(name.encode().ljust(8, b"\0") + struct.pack(f"<I{len(frames)}I", len(frames), *frames))


def main():
    if not os.path.exists(SHEET):
        for target in (TARGET, TARGET_RED):
            if os.path.exists(target):
                os.remove(target)
        print("japanese: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = drawn(image)
    codes = codes_of(image, art)
    cels = cut_rows(image, art, codes)
    cut_cells(image, art, codes, cels)
    cut_left_behind(codes, cels)
    code = lambda c: 0x8000 | c[0] >> 3 | c[1] >> 3 << 5 | c[2] >> 3 << 10
    plain, red = square_colors(image, *SQUARE_PLAIN), square_colors(image, *SQUARE_RED)
    red_cels = {key: (left, top, recolored(picture, [(code(a), code(b)) for a, b, there in zip(plain, red, solid(image, *SQUARE_RED)) if there]))
                for key, (left, top, picture) in cels.items() if key[0] != "kamikaze"}
    red_cels.update({key: cel for key, cel in cels.items() if key[0] == "kamikaze"})  # Which has its own, below.
    for target, its in ((TARGET, cels), (TARGET_RED, red_cels)):
        put_together(target, its, image, plain, code)
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], red_cels if "--red" in sys.argv else cels)


def put_together(target, cels, image, plain, code):
    # The ring of dust goes under the one that lands, as the sheet's reference has it.
    for i in range(6):
        x, y, picture = cels["dust", i]
        cels["land", i + 1] = together(cels["land", i + 1], (x, y + 8, picture))
    # KAMIKAZE's own colors.
    starts = squares(image)
    for i in range(21):
        now = square_colors(image, starts[min(i, len(starts) - 1)], SQUARE_NOW)
        left, top, picture = cels["kamikaze", i]
        changed = picture.copy()
        for old, new in zip(plain, now):
            if old == TEAL:
                continue
            changed[picture == code(old)] = code(new)
        cels["kamikaze", i] = (left, top, changed)

    used, index = [], {}

    def cel(key):
        if key not in index:
            index[key] = len(used)
            used.append(cels[key])
        return index[key]

    slots = {}
    for number, frames in ANIMATIONS.items():
        shown = commands(number)
        if frames and isinstance(frames[0], list):
            if len(frames) != len(shown):
                print(f"japanese: animation {number:X} shows {len(shown)} frames, and has {len(frames)} lists")
                continue
            for (at, _, length), part in zip(shown, frames):
                for place in at:
                    slots[place] = (length, [cel(key) for key in part])
        else:
            # Evenly over the whole of it, in half steps.
            total = sum(length for _, _, length in shown)
            passed = 0
            for at, _, length in shown:
                for place in at:
                    slots[place] = (length, [cel(frames[min((passed + k) * len(frames) // total, len(frames) - 1)]) for k in range(length)])
                passed += length
    smoke_at = None
    for i, (at, _, length) in enumerate(commands(LIT)):
        body = 12 + i if i < 8 else 19 + (i & 1)
        key = "lit", i
        left, top, picture = cels["kamikaze", body]
        # The smoke comes out of the fuse, as in the reference: its first frames a puff, then a column that goes on.
        smoke = min(i, 14) if i < 14 else 11 + i % 4
        fuse = np.nonzero((picture & 31) == 31)
        if len(fuse[0]) and i >= 4:
            smoke_at = (left + int(np.median(fuse[1])), top + int(fuse[0].min()) + 4)
        if smoke_at and i >= 4:
            sx, sy, puff = cels["smoke", min(i - 4, 14) if i < 18 else 11 + i % 4]
            cels[key] = together((left, top, picture), (sx + smoke_at[0], sy + smoke_at[1], puff))
        else:
            cels[key] = (left, top, picture)
        for place in at:
            slots[place] = (length, [cel(key)])
    sets = {"bomb": r("bomb", 0, 11), **DEATHS}
    for name, steps in LEFT_STEPS.items():
        # Its first one twice, as what is played by itself goes on a step before it is seen.
        sets[name] = [(name, 0)] + [(name, i) for i, long in enumerate(steps) for _ in range(long)]
    sets = {name: [cel(key) for key in keys] for name, keys in sets.items()}

    write(target, used, slots, sets)
    print(f"{os.path.basename(target)[:-4]}: {len(used)} frames, {len(slots)} places in the game's animations, " + ", ".join(f"{n} {len(k)}" for n, k in sets.items()))


def preview(out, cels):
    names = list(dict.fromkeys(name for name, _ in cels))
    box, high = 76, 84
    sheet = Image.new("RGB", (box * 24 + 60, high * len(names)), (40, 40, 60))
    draw = ImageDraw.Draw(sheet)
    for row, name in enumerate(names):
        for column in range(24):
            if (name, column) not in cels:
                continue
            left, top, picture = cels[name, column]
            ox, oy = 60 + column * box + box // 2, row * high + high - 14
            for y, x in zip(*np.nonzero(picture)):
                c = int(picture[y, x])
                if 0 <= ox + left + x < sheet.width and 0 <= oy + top + y < sheet.height:
                    sheet.putpixel((ox + left + int(x), oy + top + int(y)), ((c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3))
            draw.line([(ox - 12, oy), (ox + 12, oy)], fill=(0, 160, 0))
            draw.line([(ox, oy), (ox, oy + 3)], fill=(255, 0, 0))
        draw.text((2, row * high + 4), name, fill=(255, 255, 0))
    sheet.save(out)


if __name__ == "__main__":
    main()
