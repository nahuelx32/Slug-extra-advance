"""The pause's pictures, 640 by 448 as the other menus' and made once each, of the player's own pictures of those, and from then on theirs to paint over. sprite_art.py asks for them, and
reads the files as any other menu's back.

pause bar.png is the pause itself, see-through where the game shows: a low frame at the bottom, under where anyone stands, as those of game mode.png and with its bricks, and over it
a plate as the one of CARDS with the word PAUSE in the same metal letters: P, S and E of PRISONERS, A of CARDS, and a U, which none of them has, from the bottom of an O and the
stems of an N. map menu.png is the map's own screen: cards.png with MAP on its plate, the M of GAME MODE.

The first pause, of 2026-12-28, was pause menu.png, two frames over most of the picture, which nothing uses now.

--again makes both anew, over what is there.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
import numpy as np
from PIL import Image

ART = os.path.join(os.path.dirname(HERE), "art", "sprites")
BAR, MAP = os.path.join(ART, "pause bar.png"), os.path.join(ART, "map menu.png")
MODES, PRISONERS, CARDS = (os.path.join(ART, name) for name in ("game mode.png", "prisoners menu.png", "cards.png"))
SIZE = (640, 448)

# The larger frame of game mode.png, with its corners, and how thick its metal is. interface.cpp has where this one goes, in the canvas's pixels, half of these.
FRAME, CORNER, METAL = (246, 50, 626, 363), 30, 15
LOW, WALL = (12, 380, 628, 444), (24, 212)  # And from where its bricks are, in cards.png.
PLATE, PLATE_TO = (259, 4, 382, 39), (258, 360)
# Where each letter is in its picture: the box around it.
LETTERS = {"P": (PRISONERS, (225, 8, 247, 40)), "A": (CARDS, (286, 4, 311, 40)), "S": (PRISONERS, (284, 8, 307, 40)), "E": (PRISONERS, (350, 8, 368, 40)),
           "O": (PRISONERS, (306, 8, 327, 40)), "N": (PRISONERS, (327, 8, 349, 40)), "M": (MODES, (322, 10, 346, 43))}
LINE, LIGHT = 10, 100  # The black line around a letter is no lighter than the first, and only its metal gets to the second.


def opened(path):
    return np.array(Image.open(path).convert("RGB")).astype(np.uint8)


def joined(first, last, size, fade, axis):
    """One end of a strip and the other, at another length, mixed over some pixels in the middle."""
    first, last = np.moveaxis(first, axis, 0).astype(float), np.moveaxis(last, axis, 0).astype(float)
    half = size // 2
    out = np.concatenate([first[:half], last[len(last) - (size - half):]])
    for i in range(-fade, fade):
        part = (i + fade + 0.5) / (2 * fade)
        a, b = first[min(half + i, len(first) - 1)], last[len(last) - (size - half) + i]
        out[half + i] = a * (1 - part) + b * part
    return np.moveaxis(np.clip(np.round(out), 0, 255).astype(np.uint8), 0, axis)


def frame(modes, wall, width, height):
    """The frame at another size: its corners as they are, its sides as long as it takes, and the bricks of a wall as wide as it is."""
    left, top, right, bottom = FRAME
    whole = modes[top:bottom, left:right]
    rows, columns = whole.shape[:2]
    out = np.zeros((height, width, 3), np.uint8)
    out[METAL:-METAL, METAL:-METAL] = wall[:height - 2 * METAL, :width - 2 * METAL]
    # The bricks darken to the frame, on all its sides, as they do in the picture.
    for depth in range(26):
        shade = 0.45 + 0.55 * depth / 26
        at = METAL + depth
        for part in (out[at, at:width - at], out[height - 1 - at, at:width - at], out[at + 1:height - 1 - at, at], out[at + 1:height - 1 - at, width - 1 - at]):
            part[:] = (part * shade).astype(np.uint8)
    out[:CORNER] = joined(whole[:CORNER], whole[:CORNER], width, 24, 1)
    out[-CORNER:] = joined(whole[-CORNER:], whole[-CORNER:], width, 24, 1)
    out[:, :METAL] = joined(whole[:, :METAL], whole[:, :METAL], height, 24, 0)
    out[:, -METAL:] = joined(whole[:, -METAL:], whole[:, -METAL:], height, 24, 0)
    return out


def plate(cards):
    """The plate of CARDS with nothing on it: what its letters and their shadow cover gets the metal of the same row."""
    left, top, right, bottom = PLATE
    out = cards[top:bottom, left:right].copy()
    chance = np.random.RandomState(7)
    covered = np.zeros(out.shape[:2], bool)
    covered[2:-1, 9:-10] = True
    for y in range(out.shape[0]):
        known = np.concatenate([out[y, 5:9], out[y, -10:-6]]) if 2 <= y < out.shape[0] - 1 else out[y]
        for x in np.nonzero(covered[y])[0]:
            out[y, x] = known[chance.randint(len(known))]
    # The grain of a brushed plate goes along it.
    smooth = out.astype(float)
    for _ in range(3):
        smooth[:, 1:-1] = (smooth[:, :-2] + 2 * smooth[:, 1:-1] + smooth[:, 2:]) / 4
    out[covered] = np.round(smooth[covered]).astype(np.uint8)
    return out


def metal(name):
    """A letter: its colors and which of its pixels are its metal, all that the black line around it closes in."""
    path, (left, top, right, bottom) = LETTERS[name]
    colors = opened(path)[top:bottom, left:right]
    inside, best = colors.max(axis=2) > LINE, np.zeros(colors.shape[:2], bool)
    left_over = inside & (colors.max(axis=2) > LIGHT)
    while left_over.any():
        part = np.zeros_like(inside)
        part[tuple(np.argwhere(left_over)[0])] = True
        while True:
            grown = part.copy()
            grown[1:] |= part[:-1]
            grown[:-1] |= part[1:]
            grown[:, 1:] |= part[:, :-1]
            grown[:, :-1] |= part[:, 1:]
            grown &= inside
            if (grown == part).all():
                break
            part = grown
        left_over &= ~part
        if part.sum() > best.sum():
            best = part
    rows, columns = np.nonzero(best)
    box = slice(rows.min(), rows.max() + 1), slice(columns.min(), columns.max() + 1)
    return colors[box], best[box]


def letter_u():
    """The round end of an O, with an N's stems on it."""
    (o, o_mask), (n, n_mask) = metal("O"), metal("N")
    height, width = o_mask.shape
    colors, mask, cut = o.copy(), o_mask.copy(), height * 11 // 20
    # The inside of the O stays open to the top, and its sides go up straight as they are at the cut.
    row = np.nonzero(o_mask[cut])[0]
    gap = np.nonzero(np.diff(row) > 1)[0][0]
    left, right = (row[0], row[gap] + 1), (row[gap + 1], row[-1] + 1)
    mask[:cut] = False
    for first, last, stem in ((*left, n[:, :last_of(n_mask, 0)]), (*right, n[:, first_of(n_mask, 1):])):
        for y in range(cut):
            source = stem[min(y * stem.shape[0] // height, stem.shape[0] - 1)]
            at = np.linspace(0, len(source) - 1, last - first).round().astype(int)
            colors[y, first:last] = source[at]
            mask[y, first:last] = True
    return colors, mask


def last_of(mask, _):
    """How wide the N's left stem is, at its foot, where nothing else is."""
    row = np.nonzero(mask[-3])[0]
    return row[np.nonzero(np.diff(row) > 1)[0][0]] + 1


def first_of(mask, _):
    """And where its right stem starts, at its head."""
    row = np.nonzero(mask[2])[0]
    return row[np.nonzero(np.diff(row) > 1)[0][-1] + 1]


def word(text):
    """A word as RGBA: the letters, a black line around them and a dark edge under it, as the others have."""
    letters = [letter_u() if name == "U" else metal(name) for name in text]
    width, height = sum(mask.shape[1] for _, mask in letters) + (len(letters) - 1) * 3 + 7, max(mask.shape[0] for _, mask in letters) + 7
    colors, mask = np.zeros((height, width, 3), np.uint8), np.zeros((height, width), bool)
    x = 2
    for i, (of, shape) in enumerate(letters):
        y = 2 + (i % 2)  # A little out of line, as the player's.
        colors[y:y + shape.shape[0], x:x + shape.shape[1]][shape] = of[shape]
        mask[y:y + shape.shape[0], x:x + shape.shape[1]] |= shape
        x += shape.shape[1] + 3
    grown = mask.copy()
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            grown |= np.roll(np.roll(mask, dy, 0), dx, 1)
    edge = np.roll(np.roll(grown, 2, 0), 2, 1) | np.roll(np.roll(grown, 1, 0), 1, 1)
    out = np.zeros((height, width, 4), np.uint8)
    out[edge] = (8, 4, 4, 255)
    out[np.roll(np.roll(grown, 1, 0), 1, 1)] = (40, 28, 20, 255)
    out[grown] = (8, 4, 4, 255)
    out[mask] = np.dstack([colors, np.full(mask.shape, 255, np.uint8)])[mask]
    return out


def shadow(alpha, reach=9, strength=0.62):
    """Under what is there, black that goes out: the largest of what is near, less the farther it is."""
    out = np.zeros(alpha.shape)
    solid = alpha > 0
    for step in range(reach, 0, -1):
        near = solid.copy()
        for _ in range(step):
            near[1:] |= near[:-1].copy()
            near[:-1] |= near[1:].copy()
            near[:, 1:] |= near[:, :-1].copy()
            near[:, :-1] |= near[:, 1:].copy()
        out[near] = strength * (1 - (step - 1) / reach) ** 1.5
    return out


def lettered(sheet, text, x, y):
    """The plate at a place, with a word on it."""
    metal_plate, letters = plate(opened(CARDS)), word(text)
    sheet[y:y + metal_plate.shape[0], x:x + metal_plate.shape[1], :3] = metal_plate
    sheet[y:y + metal_plate.shape[0], x:x + metal_plate.shape[1], 3] = 255
    left, top = x + (metal_plate.shape[1] - letters.shape[1]) // 2, y + (metal_plate.shape[0] - letters.shape[0]) // 2
    part = sheet[top:top + letters.shape[0], left:left + letters.shape[1]]
    part[letters[:, :, 3] > 0] = letters[letters[:, :, 3] > 0]


def make_bar():
    sheet = np.zeros((SIZE[1], SIZE[0], 4), np.uint8)
    left, top, right, bottom = LOW
    sheet[top:bottom, left:right, :3] = frame(opened(MODES), opened(CARDS)[WALL[1]:, WALL[0]:], right - left, bottom - top)
    sheet[top:bottom, left:right, 3] = 255
    under = shadow(sheet[:, :, 3])
    empty = sheet[:, :, 3] == 0
    sheet[empty, 3] = np.round(under[empty] * 255)
    x, y = PLATE_TO
    rows, columns = PLATE[3] - PLATE[1], PLATE[2] - PLATE[0]
    behind = np.zeros(sheet.shape[:2], np.uint8)
    behind[y + 3:y + 3 + rows, x + 1:x + 3 + columns] = 255
    dark = shadow(behind, 5, 0.7)
    dark[behind > 0] = 0.7
    solid = sheet[:, :, 3] == 255
    sheet[solid, :3] = np.round(sheet[solid, :3] * (1 - dark[solid])[:, None]).astype(np.uint8)
    sheet[~solid, 3] = np.maximum(sheet[~solid, 3], np.round(dark[~solid] * 255).astype(np.uint8))
    lettered(sheet, "PAUSE", x, y)
    return sheet


def make_map():
    sheet = np.dstack([opened(CARDS), np.full((SIZE[1], SIZE[0]), 255, np.uint8)])
    lettered(sheet, "MAP", PLATE[0], PLATE[1])
    return sheet[:, :, :3]


def sheets(again=False):
    """The two pictures, each made if it is not there and can be."""
    if not all(os.path.exists(path) and Image.open(path).size == SIZE for path in (MODES, PRISONERS, CARDS)):
        return
    for target, make in ((BAR, make_bar), (MAP, make_map)):
        if again or not os.path.exists(target):
            Image.fromarray(make()).save(target)
            print("pause: art/sprites/%s made, to be painted over" % os.path.basename(target))


if __name__ == "__main__":
    sheets("--again" in sys.argv)
