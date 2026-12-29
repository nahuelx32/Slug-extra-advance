#!/usr/bin/env python3
"""Turn sheets of explosions in art/sprites into build/sprite_art.bin, which src/mods/sprite_art.cpp plays in place of the game's own.

Usage: python -I tools/sprite_art.py [--preview OUT.png]    (--preview draws each set of frames in its boxes, around the point where the game's explosion is)

A sheet is rows of frames on a flat background, with names in black, which do not count. Frames are cut by the empty columns between them. It says nothing of where each frame goes.
The grenades, the fire bomb and the flame shot have their places written, in PLACES: see there. For the others, within a row frames keep their height and are centered sideways, as far as they look like the one before,
and each row follows the last one where they look most alike. RULES says which of the game's frames each set replaces. A file with other colors and the same layout works the same.
"""
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image, ImageDraw

import button_icons
import pause_menu
import sprites
import water_blast_tables

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = os.path.join(ROOT, "art", "sprites")
SHEET = os.path.join(ART, "explosiones.png")
TARGET = os.path.join(ROOT, "build", "sprite_art.bin")
LOOSE_FRAME = 10  # Thinner than this, pieces of a frame go with their neighbor,
LOOSE_GAP = 6     # if this close.
ALIKE = 0.25      # Frames this far apart in size do not look for each other: the one that grows stays where it is.

# Where each frame of the grenades goes, left and top from the ground under the middle of the column, once mirrored: the Neo Geo draws them the other way than the sheets.
# The hand grenade's are from the player's GIF of the game, where each frame of the sheet is found pixel by pixel, from frame 6 on. The Neo Geo makes that set by shrinking the other one to
# 0.75 by 0.65, so the big one's are where, shrunk, it best gives the small one in its place, up to frame 21, and from there by the same sums, as smoke does not match so well.
# Those that the GIF does not show, at the start, are on the ground and centered.
PLACES = {
    "grenade_hand": [(-9, -7), (-12, -7), (-13, -8), (-15, -10), (-18, -26), (-19, -44), (-17, -70), (-23, -97), (-24, -96), (-24, -97), (-24, -98), (-24, -98), (-24, -99), (-24, -100),
                     (-24, -101), (-24, -102), (-24, -102), (-24, -102), (-24, -104), (-24, -105), (-24, -107), (-24, -108), (-24, -109), (-24, -110), (-24, -111), (-25, -112), (-24, -112)],
    "grenade_big": [(-11, -12), (-15, -12), (-16, -14), (-19, -16), (-23, -42), (-24, -70), (-23, -111), (-24, -143), (-31, -151), (-32, -148), (-32, -150), (-33, -151), (-32, -151), (-33, -153),
                    (-33, -155), (-33, -156), (-33, -157), (-33, -158), (-33, -158), (-33, -160), (-33, -162), (-33, -164), (-33, -166), (-33, -168), (-33, -169), (-33, -171), (-31, -172), (-31, -173),
                    (-31, -174), (-31, -175)],
    # With no picture of the game to measure by. From the sheet, whose heights hold within a row while a frame's bottom stays on the ground, and rising a pixel a frame after that, as the grenade's do.
    "firebomb": [(-12, -30), (-14, -33), (-14, -35), (-14, -37), (-15, -47), (-16, -48), (-16, -49), (-16, -49), (-16, -51), (-16, -53), (-16, -53), (-16, -55), (-15, -55), (-15, -53), (-16, -54),
                 (-16, -54), (-15, -55), (-15, -56), (-16, -57), (-15, -58), (-14, -59), (-13, -60), (-14, -61), (-14, -61), (-16, -62)],
    # The same, and sideways where each frame looks most like the one before, which gives a steady right edge. From where the game's first actor of a shot goes: the round flash of frame 1 is on what
    # comes out of the gun, and the rest goes forward of it, down to the player's feet.
    "flame": [(-16, -24), (-16, -24), (-20, -30), (-22, -30), (-22, -31), (-24, -32), (-26, -34), (-22, -34), (-22, -37), (-22, -39), (-23, -41), (-23, -43), (-23, -44), (-23, -43), (-24, -43), (-24, -45),
              (-24, -46), (-24, -46), (-24, -47), (-24, -48), (-24, -50), (-24, -50), (-25, -50), (-24, -51), (-26, -51), (-24, -51), (-26, -51), (-26, -52), (-17, -53), (-8, -55), (-3, -56), (-3, -56),
              (-3, -56), (1, -55), (2, -48), (2, -47)],
}


# Which frame goes on each step of the game, 30 a second, when it is not one each. The player stepped through the arcade: from its first frame a grenade's lasts 58 to 60 pictures of the 60 a second, each frame
# for 2 of them, which is one step. The big set has those 30 frames. The small one's sheet lacks 3 of them, the big one's 7, 28 and 29, so the frames next to those stay for them.
SHELL_STARTS = 6
SEQUENCES = {
    "grenade_hand": [0, 1, 2, 3, 4, 5, 6, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 26, 26],
}

# Rows of the sheet, top and bottom. sheet: if it is not explosiones.png. widest: anything wider is frames that touch, for all rows or by row. flash: how many frames at the start are the round flash, which goes on the middle of what follows. mirror: see PLACES.
SETS = {
    "normal_small": {"rows": [(5, 46), (49, 84)], "widest": [34, 30], "flash": 2},
    "normal_medium": {"rows": [(89, 143), (149, 204), (211, 232)], "widest": [50, 45, 34], "flash": 2},
    "normal_big": {"rows": [(236, 316), (319, 403), (408, 493), (497, 571)], "widest": 81, "flash": 2},
    # The same frames in the colors of the fire bomb on a vehicle, the player's: the sheet above from row 210 on, pixel by pixel, each color changed for another.
    "normal_big_fire": {"sheet": "paleta alternativa explosion.png", "rows": [(26, 106), (109, 193), (198, 283), (287, 361)], "widest": 81, "flash": 2},
    "grenade_hand": {"rows": [(579, 680), (686, 791), (796, 857)], "widest": 64, "flash": 0, "mirror": True},
    "grenade_big": {"rows": [(864, 1016), (1022, 1182), (1189, 1317), (1321, 1397)], "widest": 70, "flash": 0, "mirror": True},
    "firebomb": {"sheet": "firebomb.png", "rows": [(2, 57), (62, 117)], "widest": 34, "flash": 0},
    # Not flameshoot.png, which has the game's own frames, pixel by pixel: 105 of the 106 of the flame shot. This is the player's earlier sheet, which is larger and goes only sideways.
    "flame": {"sheet": "flameshoot_grande.png", "rows": [(8, 61), (66, 127), (132, 198), (201, 256)], "widest": [70, 70, 70, 56], "flash": 0},
}


def effects(numbers):
    """Frames of the table of effects: 3 to 13 are the game's explosion, and 14 to 24 that of a grenade."""
    return [sprites.u32(0x086FBDC8 + i * 4) for i in numbers]


def big_effects(numbers):
    """Frames of the other table of effects, with those of the flame shot."""
    return [sprites.u32(0x086F4E18 + i * 4) for i in numbers]


NORMAL = effects(range(3, 14))
GRENADE = effects(range(14, 25))
# A flame shot is a dozen actors. The first goes ahead, with the round flash; the next is the big cloud, with frames by the way it goes; then come some small explosions; and a last big cloud. The player's
# sheet has the whole shot in one, as its round flash shows through behind the cloud, so it follows that first cloud, and the others are not drawn.
FLAME_STATES = (0x0801B14D, 0x0801B285, 0x0801B545)
FLAME_SIDEWAYS = big_effects(list(range(22, 32)) + list(range(39, 55)))
FLAME_UP_OR_DOWN = big_effects(list(range(107, 126)) + list(range(32, 39)))
FLAME_OTHERS = big_effects(range(55, 107))
# Behind the first cloud a flame shot leaves seven more, one every 2 or 3 steps, and then a last one. The last one has frames of its own, 26 for a shot
# to a side and 26 for one up or down, the lower rows of the player's flameshoot.png. The seven show the first of those for a step and then go on with
# four frames of the normal explosion at one and a half times their size, in palette 03D, which the GBA makes of blocks: likely for lack of room for
# eight clouds' tiles. Here they play the last one's frames, at their own size, drawn from the ROM in the flame's colors, from where the game draws
# theirs: each for its 26 steps, on with its actor while that lasts, 15 to 21 steps, and to its end where that left it. Which way: by the way the
# shot's first actor, their parent, is going, as their own flip goes by turns.
FLAME_BACK_SIDEWAYS = big_effects(range(55, 81))
FLAME_BACK_UP_OR_DOWN = big_effects(range(81, 107))
FLAME_BACK_STATES = (0x0801B545,)
FLAME_BACK_SCALE = 0x180
FLAME_BACK_RULES = [
    {"frames": effects((5, 8, 10, 12)), "palettes": (0x03D,), "scale": FLAME_BACK_SCALE, "states": FLAME_BACK_STATES, "once": True, "way": 0, "set": "flameback"},
    {"frames": effects((5, 8, 10, 12)), "palettes": (0x03D,), "scale": FLAME_BACK_SCALE, "states": FLAME_BACK_STATES, "once": True, "way": 1, "set": "flameback_left"},
    {"frames": effects((5, 8, 10, 12)), "palettes": (0x03D,), "scale": FLAME_BACK_SCALE, "states": FLAME_BACK_STATES, "once": True, "way": 2, "set": "flameback_up"},
]
# The frames, the palettes they have to be drawn with (as others are a flash of another color), and the set, or None not to draw them. If they say: the least scale of the game's for this, as the game
# draws a hand grenade's at 0x1C0 and the cannon of the player's tank at 0x200; hflip, 0 or 1 if it has to be that; states, of the actor; and once, if frames that go back are not a new start.
# loop: it plays its sequence again and again for as long as its frames are drawn, and shows only on the steps they are, as the items do (item_sets). No palettes: any.
# The normal one comes with 03C too, the fire bomb's colors: as a fire bomb hits a vehicle, at 0x200 (state 0x0802C951). That one has colors of its own, by the player's word, and without their sheet the normal ones.
# vehicle: for what has just hit a vehicle, as sprite_art.cpp knows. The player's rockets (03B) and iron lizards (03E) have the game's small explosion whatever they hit, and
# on a vehicle the fire bomb's large one, by the player's word. The iron lizard's are blue, as the game's own for it and the arcade's (LIZARD_BLUE).
# water: only in the two parts under water, where nothing else plays in place of these frames: a grenade has the normal explosion there, by the player's clip.
RULES = [
    {"frames": NORMAL, "palettes": (0x03B, 0x03C, 0x03E), "water": True, "set": "normal_small_water"},
    {"frames": NORMAL, "palettes": (0x03B, 0x03C, 0x03E), "scale": 0x140, "water": True, "set": "normal_medium_water"},
    {"frames": NORMAL, "palettes": (0x03B, 0x03C, 0x03E), "scale": 0x200, "water": True, "set": "normal_big_water"},
    {"frames": GRENADE, "palettes": (0x03B, 0x03C), "water": True, "set": "normal_big_water"},
    {"frames": NORMAL, "palettes": (0x03B,), "scale": 0x100, "states": (0x08018F0D,), "vehicle": True, "set": "normal_big_fire"},
    {"frames": NORMAL, "palettes": (0x03E,), "scale": 0x100, "states": (0x080199A5,), "vehicle": True, "set": "normal_big_blue"},
    {"frames": NORMAL, "palettes": (0x03E,), "states": (0x080199A5,), "set": "normal_small_blue"},
    {"frames": NORMAL, "palettes": (0x03C,), "scale": 0x200, "set": "normal_big_fire"},
    {"frames": NORMAL, "palettes": (0x03B, 0x03C), "set": "normal_small"},
    {"frames": NORMAL, "palettes": (0x03B, 0x03C), "scale": 0x140, "set": "normal_medium"},
    {"frames": NORMAL, "palettes": (0x03B, 0x03C), "scale": 0x200, "set": "normal_big"},
    # The blast of a Japanese soldier's fuse, the only one that 0x0802C5ED makes, which then is in the state of the plain explosions.
    # At twice its size it is the missile's of Mission 4's boss, which arcade_difficulty.cpp makes, and at its own the Japanese soldiers'.
    {"frames": GRENADE, "palettes": (0x03B,), "scale": 0x200, "states": (0x0802C951,), "set": "grenade_big"},
    {"frames": GRENADE, "palettes": (0x03B,), "states": (0x0802C951,), "set": "grenade_blue"},
    {"frames": GRENADE, "palettes": (0x03B,), "set": "grenade_hand"},
    # The slugs' shell has the same one with no beginning, from the first of its tall flames on, as in the player's clip of the arcade, on who it hits and on the ground.
    {"frames": GRENADE, "palettes": (0x03B,), "scale": 0x200, "states": (0x0801EB21,), "set": "shell_big"},
    {"frames": GRENADE, "palettes": (0x03B,), "scale": 0x200, "set": "grenade_big"},
    {"frames": GRENADE, "palettes": (0x03C,), "set": "firebomb"},
    {"frames": FLAME_SIDEWAYS, "palettes": (0x031,), "hflip": 0, "states": FLAME_STATES, "set": "flame"},
    {"frames": FLAME_SIDEWAYS, "palettes": (0x031,), "hflip": 1, "states": FLAME_STATES, "set": "flame_left"},
    {"frames": FLAME_UP_OR_DOWN, "palettes": (0x031,), "states": FLAME_STATES, "set": "flame_up"},
    {"frames": effects((3, 4)), "palettes": (0x031,), "states": FLAME_STATES, "once": True, "set": "flame_flash"},
    {"frames": FLAME_OTHERS, "palettes": (0x031,), "states": FLAME_STATES, "set": None},
    {"frames": effects((5, 8, 10, 12)), "palettes": (0x03D,), "states": FLAME_STATES, "set": None},
]


def cut_row(art, top, bottom, widest):
    """The frames of a row as (left, top, right, bottom)."""
    columns = art[top:bottom].any(axis=0)
    runs = []
    start = None
    for x, on in enumerate(columns):
        if on and start is None:
            start = x
        if not on and start is not None:
            runs.append([start, x])
            start = None
    if start is not None:
        runs.append([start, len(columns)])
    changed = True
    while changed:
        changed = False
        for i in range(len(runs) - 1):
            gap = runs[i + 1][0] - runs[i][1]
            if gap <= 1 or (min(runs[i][1] - runs[i][0], runs[i + 1][1] - runs[i + 1][0]) < LOOSE_FRAME and gap <= LOOSE_GAP):
                runs[i][1] = runs[i + 1][1]
                del runs[i + 1]
                changed = True
                break
    # Frames that touch, cut where they have least.
    split = []
    for left, right in runs:
        count = (right - left + widest - 1) // widest
        if count < 2:
            split.append((left, right))
            continue
        full = art[top:bottom, left:right].sum(axis=0)
        cuts = [left]
        for part in range(1, count):
            around = (right - left) * part // count
            near = range(max(around - widest // 4, 0), min(around + widest // 4, right - left))
            cuts.append(left + min(near, key=lambda x: (full[x], abs(x - around))))
        cuts.append(right)
        split += list(zip(cuts, cuts[1:]))
    frames = []
    for left, right in split:
        rows = np.nonzero(art[top:bottom, left:right].any(axis=1))[0]
        frames.append((left, top + int(rows[0]), right, top + int(rows[-1]) + 1))
    return frames


def best_offset(previous, current, reach_x, reach_y):
    """How far to move current from previous so that most of their pixels have the same color, with less moved winning a tie."""
    best = None
    h0, w0 = previous.shape
    h1, w1 = current.shape
    for dy in range(-reach_y, reach_y + 1):
        for dx in range(-reach_x, reach_x + 1):
            x0, y0 = max(dx, 0), max(dy, 0)
            x1, y1 = min(dx + w1, w0), min(dy + h1, h0)
            if x1 <= x0 or y1 <= y0:
                continue
            a = previous[y0:y1, x0:x1]
            b = current[y0 - dy:y1 - dy, x0 - dx:x1 - dx]
            score = int(((a == b) & (a != 0)).sum()) * 4 + int(((a != 0) & (b != 0)).sum()) - abs(dx - (w0 - w1) // 2) - abs(dy)
            if best is None or score > best[0]:
                best = (score, dx, dy)
    return best[1], best[2]


def cut_set(name, pixels, art, spec):
    """The frames of a set, each (left, top, width, height, RGB555 with 0x8000 where it draws), with the point of the game's explosion at 0, 0."""
    codes = np.zeros(art.shape, dtype=np.uint16)
    top5 = pixels[:, :, :3].astype(np.uint16) >> 3
    codes[art] = (0x8000 | top5[:, :, 0] | top5[:, :, 1] << 5 | top5[:, :, 2] << 10)[art]
    frames = []
    for row, (top, bottom) in enumerate(spec["rows"]):
        widest = spec["widest"][row] if isinstance(spec["widest"], list) else spec["widest"]
        for number, box in enumerate(cut_row(art, top, bottom, widest)):
            frames.append((row, number, box, codes[box[1]:box[3], box[0]:box[2]]))
    if name in PLACES:
        if len(PLACES[name]) != len(frames):
            print(f"sprite_art: {name} has {len(frames)} frames, and {len(PLACES[name])} places")
            return None
        return [(x, y, frame[3].shape[1], frame[3].shape[0], frame[3][:, ::-1] if spec.get("mirror") else frame[3]) for (x, y), frame in zip(PLACES[name], frames)]
    flash = spec["flash"]
    places = {}
    # The first frame after the flash, sitting on the point.
    first = frames[flash]
    places[flash] = (-first[3].shape[1] // 2, -first[3].shape[0])
    for i in range(flash + 1, len(frames)):
        row, _, box, image = frames[i]
        last_row, _, last_box, last_image = frames[i - 1]
        x, y = places[i - 1]
        w0, h0 = last_image.shape[1], last_image.shape[0]
        w1, h1 = image.shape[1], image.shape[0]
        alike = abs(h1 - h0) <= ALIKE * max(h0, h1) and abs(w1 - w0) <= ALIKE * max(w0, w1)
        if row == last_row:
            # The sheet says the height. Sideways, the middle, or where it looks most like the one before.
            dy = box[1] - last_box[1]
            dx = (w0 - w1) // 2
            if alike:
                dx = best_row_dx(last_image, image, dy)
            places[i] = (x + dx, y + dy)
        else:
            dx, dy = best_offset(last_image, image, 12 + abs(w0 - w1), 16 + abs(h0 - h1))
            places[i] = (x + dx, y + dy)
    # The flash on the middle of the first frame after it.
    for i in range(flash):
        image = frames[i][3]
        x, y = places[flash]
        w, h = first[3].shape[1], first[3].shape[0]
        places[i] = (x + (w - image.shape[1]) // 2, y + (h - image.shape[0]) // 2)
    return [(places[i][0], places[i][1], frame[3].shape[1], frame[3].shape[0], frame[3]) for i, frame in enumerate(frames)]


def best_row_dx(previous, current, dy):
    """Sideways only, at the height the sheet gives."""
    best = None
    h0, w0 = previous.shape
    h1, w1 = current.shape
    middle = (w0 - w1) // 2
    for dx in range(middle - 6, middle + 7):
        x0, y0 = max(dx, 0), max(dy, 0)
        x1, y1 = min(dx + w1, w0), min(dy + h1, h0)
        if x1 <= x0 or y1 <= y0:
            continue
        a = previous[y0:y1, x0:x1]
        b = current[y0 - dy:y1 - dy, x0 - dx:x1 - dx]
        score = int(((a == b) & (a != 0)).sum()) * 4 + int(((a != 0) & (b != 0)).sum()) - abs(dx - middle)
        if best is None or score > best[0]:
            best = (score, dx)
    return best[1] if best else middle


# The blast of the Japanese soldiers in the arcade is blue: in KAMIKAZE, in their sheet, 12 frames of the big grenade's 30, pixel by pixel, each of its 15
# colors changed for another. So those 12 give the colors, and the other 18 come out too. Where they are, 72 apart, 68 wide, and which frames.
BLUE_SHEET, BLUE_ROWS, BLUE_FRAMES = "soldado japones nuevo.png", (1768, 1942), (9, 11, 12, 14, 15, 16, 17, 19, 21, 23, 25, 27)


def blue_set(frames):
    """The big grenade's frames, mirrored as they are by now, in the blue of the other sheet, or None."""
    path = os.path.join(ART, BLUE_SHEET)
    if not os.path.exists(path):
        return None
    pixels = np.array(Image.open(path).convert("RGBA"))[BLUE_ROWS[0]:BLUE_ROWS[1]]
    art = (pixels[:, :, 3] >= 128) & (pixels[:, :, :3] != (60, 199, 182)).any(axis=2)
    colors = {}
    for i, number in enumerate(BLUE_FRAMES):
        cell, there = pixels[:, 72 * i:72 * i + 68], art[:, 72 * i:72 * i + 68]
        ys, xs = np.nonzero(there)
        cell, there = cell[ys.min():ys.max() + 1, xs.min():xs.max() + 1], there[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
        image = frames[number][4][:, ::-1]
        if image.shape != there.shape or ((image != 0) != there).any():
            print(f"sprite_art: the blue blast's frame {i} is not the grenade's {number}")
            return None
        for code, color in zip(image[there].tolist(), cell[there].tolist()):
            colors[code] = color_code(tuple(color[:3]))
    return [frame[:4] + (np.vectorize(lambda code: colors.get(code, code), otypes=[np.uint16])(frame[4]),) for frame in frames]


# The iron lizard's explosion in the arcade is the normal one in blue. Each color of the sheet and the one the arcade has in its place, from the player's
# clip of 2026-12-21: the large set's frames found in its pictures, and for each color of theirs the one most of its pixels have there (some 30,000
# pixels of three explosions). The flash's dark disc is the first of them, and its white one stays white.
LIZARD_BLUE = {
    (0x20, 0x18, 0x00): (0x48, 0x48, 0x88), (0x38, 0x30, 0x20): (0x40, 0x40, 0xB0), (0x58, 0x50, 0x40): (0x50, 0x70, 0xE0), (0x38, 0x00, 0x00): (0x28, 0x50, 0xB0),
    (0x68, 0x00, 0x00): (0x40, 0x60, 0xD0), (0x98, 0x30, 0x10): (0x58, 0x88, 0xE8), (0xC8, 0x60, 0x20): (0x60, 0xA8, 0xF8), (0xE0, 0x88, 0x30): (0x68, 0xD0, 0xF8),
    (0xF0, 0xB0, 0x40): (0x70, 0xE0, 0xF8), (0xF8, 0xD0, 0x60): (0x98, 0xF8, 0xF8), (0xF8, 0xF0, 0x90): (0xC0, 0xF8, 0xF8), (0xF8, 0xF8, 0xF8): (0xD0, 0xF8, 0xF8),
    (0x78, 0x70, 0x60): (0x50, 0xB0, 0xF0), (0x90, 0x88, 0x78): (0x58, 0xD8, 0xF8), (0xB0, 0xA8, 0x98): (0x60, 0xE8, 0xF8),
}


def lizard_blue(frames, flash):
    """A set of the normal explosion in the iron lizard's blue: each color changed for another, and one it does not know for that of the nearest it does."""
    known = {color_code(source): color_code(target) for source, target in LIZARD_BLUE.items()}
    channels = lambda code: np.array((code & 31, code >> 5 & 31, code >> 10 & 31))
    def blue(code):
        if code not in known:
            known[code] = known[min(list(known), key=lambda other: int(((channels(other) - channels(code)) ** 2).sum()))]
        return known[code]
    white = color_code((0xF8, 0xF8, 0xF8))
    made = []
    for number, frame in enumerate(frames):
        image = frame[4].copy()
        for code in np.unique(image[image != 0]).tolist():
            if number < flash and code == white:
                continue
            image[frame[4] == code] = blue(code)
        made.append(frame[:4] + (image,))
    return made


def under_water(frames):
    """A set of the normal explosion as it goes under water, a picture a step: it rises and its colors go from fire to the blue of the sea (tools/water_blast_tables.py).
    Measured on the large one; the smaller ones have the same pictures, so they go by the same, and rise as much less as they are smaller."""
    size = frames[1][3] / 80
    made = []
    for step, number in enumerate(water_blast_tables.STEPS):
        left, top, width, height, image = frames[round(number * (len(frames) - 1) / (max(water_blast_tables.STEPS)))]
        dx, dy = water_blast_tables.MOVED.get(number, (0, 0))
        if step >= 2:
            out = image.copy()
            for color, steps in water_blast_tables.COLORS.items():
                r, g, b = steps[step - 2]
                out[image == (0x8000 | color[0] | color[1] << 5 | color[2] << 10)] = 0x8000 | r | g << 5 | b << 10
            image = out
        made.append((left + round(dx * size), top + round(dy * size), width, height, image))
    return made


def mirrored(frames):
    return [(-x - w, y, w, h, image[:, ::-1]) for x, y, w, h, image in frames]


def turned_up(frames):
    """Turned to go up, and centered sideways, as the frames' middle is above the point of the shot."""
    return [(y + 16, -x - w, h, w, np.rot90(image)) for x, y, w, h, image in frames]


def flame_back_sets():
    """The last cloud's frames from the ROM, in the flame's colors, each at its own place from the point it is drawn at."""
    import items_export
    colors = [(0, 0, 0, 0)] + [tuple(color) + (255,) for color in palette_with_changes(0x031)[1:]]

    def cels(frames):
        found = []
        for frame in frames:
            image = codes_of(np.array(sprites.draw_frame(frame, colors)))
            left, top = items_export.frame_box(frame)
            found.append((left, top, image.shape[1], image.shape[0], image))
        return found

    sideways = cels(FLAME_BACK_SIDEWAYS)
    sets = {"flameback": sideways, "flameback_left": mirrored(sideways), "flameback_up": cels(FLAME_BACK_UP_OR_DOWN)}
    # Its first frame is the one the game has just shown for it.
    return sets, {name: range(1, len(frames)) for name, frames in sets.items()}


# The flame shot as the arcade draws it, for src/mods/flame_shot.cpp, build/flame_shot.bin: all the frames of the ROM's four rows, 26 each, of which that file
# says which goes on each step. To a side the tongue is of the row that the GBA shows at the end, and up and down of the other one, as found in the player's
# clips. And the flash, the two round frames, in the player's sheet's colors, which the clips have too and the GBA does not.
FLAME_TARGET = os.path.join(ROOT, "build", "flame_shot.bin")
FLASH_COLORS = ((152, 0, 0), (128, 8, 0))


# The big one's, from the player's sheet of effects, in "Flame Shot Pieces": its round flash, two, and the 26 pictures of a cloud, one row for a shot to a side
# and one for up and down. Each has its middle as its point. Its tongue is the normal one's. The rows of "Flame Shot Deluxe(Post-MSX)/Big" are the same put together,
# for one place in the world, and the clip of 2026-12-22 has the pieces going each its way (src/mods/big_flame.h).
FLAME_SHEET = "fx.png"
BIG_DISC = ((2697, 2750, ((4, 55), (58, 109))),)
BIG_CLOUD = ((2697, 2750, ((112, 165), (168, 223), (226, 285), (288, 347), (350, 409), (412, 472), (475, 535), (538, 598))),
             (2751, 2822, ((4, 64), (67, 126), (129, 188), (191, 250), (253, 312), (315, 372), (375, 428), (431, 482), (485, 537), (540, 590))),
             (2824, 2882, ((4, 50), (53, 98), (101, 146), (149, 193), (196, 237), (240, 279), (287, 320), (334, 360))))
BIG_CLOUD_UP = ((2884, 2949, ((4, 47), (50, 95), (98, 147), (150, 199), (202, 255), (258, 313), (316, 369), (372, 425), (428, 480), (483, 535), (538, 590))),
                (2951, 3021, ((4, 56), (59, 111), (114, 164), (167, 213), (216, 260), (263, 309), (312, 355), (358, 396), (399, 436), (439, 474), (477, 511), (514, 546), (549, 576))),
                (3030, 3051, ((4, 30), (33, 57))))


def big_flame_sets():
    path = os.path.join(ART, FLAME_SHEET)
    sets = {"bigdisc": [], "bigcloud": [], "bigcldup": []}
    if not os.path.exists(path):
        return sets
    rgba = np.array(Image.open(path).convert("RGBA"))
    rgba[(rgba[:, :, 1] >= 240) & (rgba[:, :, 0] <= 8) & (rgba[:, :, 2] <= 8)] = 0
    codes = codes_of(rgba)
    for name, rows in zip(sets, (BIG_DISC, BIG_CLOUD, BIG_CLOUD_UP)):
        for top, bottom, columns in rows:
            for left, right in columns:
                cell = codes[top:bottom, left:right]
                ys, xs = np.nonzero(cell)
                cell = cell[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
                sets[name].append((-(cell.shape[1] // 2), -(cell.shape[0] // 2), cell))
    return sets


def flame_shot_sets():
    """What build/flame_shot.bin has, and tools/fat_fx.py for the fat soldiers': by set, each cel's left, top and codes."""
    import items_export
    colors = [(0, 0, 0, 0)] + [tuple(color) + (255,) for color in palette_with_changes(0x031)[1:]]

    def cel(frame, frame_colors):
        left, top = items_export.frame_box(frame)
        return left, top, codes_of(np.array(sprites.draw_frame(frame, frame_colors)))

    sets = {
        "flash": [cel(frame, [(0, 0, 0, 0)] + [color + (255,)] * 15) for frame, color in zip(effects((3, 4)), FLASH_COLORS)],
        "tongue": [cel(frame, colors) for frame in FLAME_BACK_SIDEWAYS],
        "cloud": [cel(frame, colors) for frame in FLAME_SIDEWAYS],
        "tongueup": [cel(frame, colors) for frame in FLAME_UP_OR_DOWN],
        "cloudup": [cel(frame, colors) for frame in FLAME_BACK_UP_OR_DOWN],
    }
    sets.update(big_flame_sets())
    return sets


def write_flame_shot():
    sets = flame_shot_sets()
    with open(FLAME_TARGET, "wb") as f:
        f.write(b"MSFS")
        for name, cels in sets.items():
            f.write(name.encode().ljust(8, b"\0") + struct.pack("<I", len(cels)))
            for left, top, image in cels:
                f.write(struct.pack("<hhHH", left, top, image.shape[1], image.shape[0]) + image.astype("<u2").tobytes())


def add_flame_sets(sets, sequences):
    """Other ways of the flame shot. Frame 0 is the round flash alone, for the first step, when only the actor that goes ahead has drawn."""
    flame = sets["flame"]
    sets["flame_left"] = mirrored(flame)
    sets["flame_up"] = turned_up(flame)
    sets["flame_flash"] = flame[:1]
    for name in ("flame", "flame_left", "flame_up"):
        sequences[name] = range(1, len(flame))


# For src/mods/arcade.cpp, build/arcade_art.bin. The signs are cells in a row, 1 pixel of white between them, on flat green or cyan, as the player's sheets have them.
SIGNS = {"in": "ingreso tanque.png", "out": "out tanque.png", "p1": "player 1 en la cabeza.png", "p2": "player 2 en la cabeza.png"}
ARCADE_TARGET = os.path.join(ROOT, "build", "arcade_art.bin")
NUMBERS = "numeros.png"  # In the order 1 to 9, and 0.
# That sheet has the shape of the 8 in the player's picture of the arcade, pixel by pixel, with greens where the picture has blues, and they chose the picture's. Other colors stay as a sheet has them.
# The last green is in the 2, the 5 and the 7, and not in the 8, so its blue is not from the picture: it goes up as the others do.
NUMBER_COLORS = {(0xC0, 0xC8, 0xC0): (0xC8, 0xD8, 0xF8), (0xA0, 0xA8, 0xA0): (0xA0, 0xB0, 0xD0), (0x80, 0x90, 0x80): (0x80, 0x98, 0xB0), (0x60, 0x70, 0x68): (0x68, 0x80, 0x98),
                 (0x40, 0x58, 0x48): (0x48, 0x60, 0x78), (0x28, 0x40, 0x30): (0x30, 0x48, 0x60)}
# The same 5 by 7 letters as the test menu's, for what the player's sheets do not have.
LETTERS = {
    " ": (0, 0, 0, 0, 0, 0, 0), "A": (0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11), "C": (0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E), "E": (0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F),
    "I": (0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E), "N": (0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11), "O": (0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E), "P": (0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10),
    "R": (0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11), "S": (0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E), "T": (0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04), "U": (0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E),
}
# From light to dark down a letter, from the colors of the numbers.
LETTER_COLORS = [(0xF8, 0xF8, 0xF8)] + list(NUMBER_COLORS.values())


def color_code(rgb):
    return 0x8000 | (rgb[0] >> 3) | (rgb[1] >> 3) << 5 | (rgb[2] >> 3) << 10


def cut_signs(path):
    """Each cell's picture, with left and top from the middle of the cell's bottom."""
    pixels = np.array(Image.open(path).convert("RGB")).astype(np.uint16)
    white = (pixels == 255).all(axis=2)
    green = (pixels[:, :, 0] == 0) & (pixels[:, :, 1] == 248) & (pixels[:, :, 2] == 0)
    cyan = (pixels[:, :, 0] == 0) & (pixels[:, :, 1] == 255) & (pixels[:, :, 2] == 255)
    art = ~(white | green | cyan)
    height, width = art.shape
    lines = [x for x in range(width) if white[:, x].all()]
    edges = [-1] + lines + [width]
    cels = []
    for left, right in zip(edges, edges[1:]):
        if right - left < 3:
            continue
        ys, xs = np.nonzero(art[:, left + 1:right])
        x0, x1, y0, y1 = int(xs.min()) + left + 1, int(xs.max()) + left + 2, int(ys.min()), int(ys.max()) + 1
        codes = 0x8000 | pixels[y0:y1, x0:x1, 0] >> 3 | pixels[y0:y1, x0:x1, 1] >> 3 << 5 | pixels[y0:y1, x0:x1, 2] >> 3 << 10
        codes = np.where(art[y0:y1, x0:x1], codes, 0).astype(np.uint16)
        cels.append((x0 - (left + 1 + right) // 2, y0 - height, x1 - x0, y1 - y0, codes))
    return cels


def cut_numbers(path):
    """The numbers from 0 to 9, each around its middle."""
    pixels = np.array(Image.open(path).convert("RGBA")).astype(np.uint16)
    for old, new in NUMBER_COLORS.items():
        pixels[(pixels[:, :, :3] == old).all(axis=2), :3] = new
    art = pixels[:, :, 3] >= 128
    frames = cut_row(art, 0, art.shape[0], 60)
    if len(frames) != 10:
        print(f"sprite_art: {NUMBERS} has {len(frames)} numbers, and has to have 10")
        return []
    top = min(frame[1] for frame in frames)
    bottom = max(frame[3] for frame in frames)
    cels = []
    for x0, y0, x1, y1 in frames[9:] + frames[:9]:
        codes = 0x8000 | pixels[y0:y1, x0:x1, 0] >> 3 | pixels[y0:y1, x0:x1, 1] >> 3 << 5 | pixels[y0:y1, x0:x1, 2] >> 3 << 10
        codes = np.where(art[y0:y1, x0:x1], codes, 0).astype(np.uint16)
        cels.append((-(x1 - x0) // 2, y0 - (top + bottom) // 2, x1 - x0, y1 - y0, codes))
    return cels


def text_cel(text, scale):
    """A line of letters, with a black edge, around its middle."""
    width = (len(text) * 6 - 1) * scale + 2
    height = 7 * scale + 2
    codes = np.zeros((height, width), dtype=np.uint16)
    solid = np.zeros((height, width), dtype=bool)
    for i, letter in enumerate(text):
        for row, bits in enumerate(LETTERS[letter]):
            for column in range(5):
                if bits >> (4 - column) & 1:
                    x = 1 + i * 6 * scale + column * scale
                    y = 1 + row * scale
                    solid[y:y + scale, x:x + scale] = True
                    codes[y:y + scale, x:x + scale] = color_code(LETTER_COLORS[row])
    edge = np.zeros_like(solid)
    for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
        edge |= np.roll(np.roll(solid, dy, axis=0), dx, axis=1)
    codes[edge & ~solid] = color_code((0, 0, 0))
    return [(-width // 2, -height // 2, width, height, codes)]


# The player's own animations: frames in a row on a flat or an empty background, with the feet on one line. Walter's are in his colors. Tyra's own are in hers, and what she has no sheet for comes from his, entry by entry of their palettes.
PLAYER_SHEETS = {"shot": "muerte por proyectiles.png", "sky": "animacion de reaparicion.png"}
TYRA_SHEETS = {"shot": "tyra muerte.png", "sky": "tyra animacion de reaparicion.png"}
WALTER, TYRA = 0x000, 0x003
# Tyra's other deaths, the block DEATHS of her full sheet, looking to the right, for src/mods/arcade.cpp. Each row by the columns between its frames, which are
# fixed places: the sheet painted again over the same frames goes in by itself. Rows: top, bottom, the columns, how each frame is placed, and the row of the
# sheet that is the floor, or one for each frame. Placed by where the soldier stood falls in the sheet for each frame, as measured in the player's clip of the
# arcade of 2026-12-23. The tumble is not in it: its places are by the likeness of each of Fio's own frames to the one before, so that what is drawn over them does not
# move them. The sheet's row with a sword is not used: the Japanese soldiers never let go of theirs, so theirs is the knife's. A new row can go so by itself, with "likeness" or "feet".
TYRA_FULL = "aliados/tyra full.png"
TYRA_DEATHS = {
    "knife_t": [(2644, 2687, [942, 974, 1009, 1046, 1078, 1108, 1140, 1174, 1208, 1245, 1284, 1323, 1362, 1405, 1448, 1492, 1536, 1580, 1626, 1671, 1722, 1764],
                 [955, 989, 1024, 1061, 1093, 1124, 1158, 1193, 1229, 1268, 1308, 1349, 1390, 1432, 1475, 1519, 1563, 1608, 1653, 1698, 1753], 2685)],
    "tumble_t": [(2688, 2736, [942, 974, 1008, 1045, 1089, 1134, 1179, 1224, 1263, 1302, 1337, 1371, 1401, 1428, 1457, 1494, 1531, 1569, 1615],
                  [958, 991, 1027, 1064, 1106, 1151, 1194, 1238, 1277, 1316, 1353, 1385, 1414, 1443, 1478, 1515, 1556, 1599])],
    "burn_t": [(2849, 2915, [942, 988, 1038, 1092, 1143, 1197, 1249, 1302, 1354], [968, 1020, 1073, 1127, 1180, 1234, 1287, 1339], 2912)],
    "blaze_t": [(2916, 2982, [942, 995, 1048, 1101, 1153], [981, 1033, 1086, 1138], 2980)],
    # On the ground, and last the charred body by itself, which is in a row of its own.
    "char_t": [(2983, 3043, [942, 995, 1047, 1100, 1155, 1212, 1271, 1328, 1386, 1446, 1506, 1567, 1627, 1682, 1734, 1787, 1841],
                [971, 1022, 1074, 1128, 1184, 1242, 1298, 1356, 1416, 1471, 1529, 1589, 1647, 1698, 1752, 1805], 3041),
               (3044, 3062, [942, 990], [954], 3058)],
    # The fifth is Metal Slug 5's, and not in the clip.
    "shock_t": [(3062, 3112, [942, 987, 1033, 1079, 1125, 1173], [978, 1022, 1071, 1116, 1162], 3107), (3062, 3107, [1173, 1205], [1202], 3107)],
    "smoke_t": [(3062, 3112, [1205, 1241, 1281, 1321, 1361, 1401, 1441, 1481, 1519, 1557, 1592], [1242, 1282, 1321, 1361, 1401, 1441, 1481, 1520, 1558, 1596],
                 [3104, 3105, 3106, 3107, 3109, 3110, 3111, 3112, 3113, 3115])],
}
# Walter's, from his full sheet: the rows under his salutes, with no title. The common one is his own sheet's, above, and "tumble" the GBA's death in the air with more
# pictures. It has none of the smoke, which is no one's, so Tyra's sheet gives it.
WALTER_FULL = "aliados/walter full.png"
WALTER_DEATHS = {
    "knife": [(6941, 6982, [30, 63, 104, 144, 185, 226, 267, 303, 337, 370, 401, 433, 468, 505, 543, 583],
                [44, 84, 124, 164, 205, 246, 285, 320, 353, 385, 417, 451, 487, 524, 564], 6982)],
    "tumble": [(6890, 6934, [29, 63, 103, 148, 196, 245, 294, 341, 389, 438],
                [45, 84, 125, 172, 220, 270, 317, 365, 415], 6934)],
    "burn": [(7064, 7124, [27, 73, 123, 180, 237, 290, 350, 412, 475, 533, 594, 657, 720, 787, 845, 902],
                [49, 98, 151, 208, 264, 319, 381, 444, 504, 564, 625, 687, 755, 816, 875], 7124)],
    "char": [(7145, 7206, [22, 81, 143, 206, 266, 331, 395, 458, 528, 599, 670, 738, 807, 875, 928],
                [51, 112, 175, 236, 298, 363, 425, 493, 564, 634, 703, 773, 841, 905], 7206)],
    "shock": [(6997, 7043, [30, 71, 115, 157, 197, 238, 272],
                [64, 109, 152, 192, 233, 269], 7040)],
}
# The jet of blood out of the neck with a knife, the third row of the soldiers' blood, looking to the right: from column to column of the sheet, and where
# its left side and the top of the row go from the soldier's place. In the player's clips of the arcade it is that row in gray, for Fio and Marco alike, in the same places.
BLOOD = "sangre.png"
JET_ROWS = (108, 150)
JET = [(65, 82, 6, -61), (89, 118, 5, -63), (125, 155, 5, -65), (161, 195, 4, -66), (204, 241, 3, -68), (250, 287, 1, -68), (294, 331, 3, -71), (340, 373, 7, -70),
       (382, 412, 9, -71), (424, 458, 12, -72)]
FEET_ROWS = 14
# From the player's picture of the arcade's continue, where it has the game behind: white to blue, with the black that touches them. The title keeps the place it has there, from the middle of that screen, 304 by 224.
CONTINUE_PICTURE = "hud continue.png"
PICTURE_MIDDLE = (152, 112)
PICTURE_TEXTS = {"title": ((70, 56, 234, 86), True), "press": ((194, 4, 288, 26), False)}
TITLE_ABOVE_MIDDLE = 41  # Of what the tool writes when that picture is not there.
LETTER_FILL = {(0xF8, 0xF8, 0xF8), (0xE8, 0xE8, 0xF8), (0xD0, 0xD0, 0xF8), (0xB8, 0xB0, 0xF8), (0xA0, 0x98, 0xF8), (0x88, 0x80, 0xF8), (0x70, 0x60, 0xF8)}


def palette_with_changes(palette_id):
    """A player's colors, from the ROM, with what palettes.txt changes in them."""
    colors = [color[:3] for color in sprites.palette(palette_id)]
    path = os.path.join(ROOT, "palettes.txt")
    if os.path.exists(path):
        for line in open(path, encoding="utf-8"):
            fields = line.split("#")[0].split()
            if len(fields) == 17 and fields[0] == f"{palette_id:03X}":
                for i, field in enumerate(fields[1:]):
                    if field != "-":
                        colors[i] = tuple(bytes.fromhex(field))
    return colors


def cut_player_sheet(path, recolor=None):
    """Each frame around the middle of its cell, with the feet at 0. recolor: a color for each color in the sheet."""
    image = np.array(Image.open(path).convert("RGBA"))
    pixels = image[:, :, :3]
    art = image[:, :, 3] >= 128 if (image[:, :, 3] < 128).any() else (pixels != pixels[0, 0]).any(axis=2)
    frames = cut_row(art, 0, art.shape[0], 60)
    feet = int(np.median([frame[3] for frame in frames]))
    cels = []
    for x0, y0, x1, y1 in frames:
        codes = np.zeros((y1 - y0, x1 - x0), dtype=np.uint16)
        for y in range(y0, y1):
            for x in range(x0, x1):
                if art[y, x]:
                    color = tuple(int(v) for v in pixels[y, x])
                    codes[y - y0, x - x0] = color_code(recolor[color] if recolor else color)
        cels.append((-(x1 - x0) // 2, y0 - feet, x1 - x0, y1 - y0, codes))
    return cels


def soldier_deaths(path, deaths):
    """The sets of TYRA_DEATHS or WALTER_DEATHS, each frame around the soldier's place with the feet of its row at 0."""
    image = np.array(Image.open(path).convert("RGBA"))
    sets = {}
    for name, rows in deaths.items():
        cels = []
        for top, bottom, columns, placing, *line in rows:
            back = image[top, columns[0], :3].astype(int)
            block = image[top:bottom, columns[0]:columns[-1]]
            art = (block[:, :, 3] >= 128) & (np.abs(block[:, :, :3].astype(int) - back).sum(axis=2) > 0)
            if not art.any():
                continue
            feet = line[0] if line else top + int(np.nonzero(art.any(axis=1))[0][-1]) + 1
            colors = block[:, :, :3].astype(np.uint16) >> 3
            codes = np.where(art, 0x8000 | colors[:, :, 0] | colors[:, :, 1] << 5 | colors[:, :, 2] << 10, 0).astype(np.uint16)
            for number, (x0, x1) in enumerate(zip(columns, columns[1:])):
                cell = codes[:, x0 - columns[0]:x1 - columns[0]]
                ys, xs = np.nonzero(cell)
                if not len(ys):
                    continue
                cell = cell[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
                height, width = cell.shape
                left = -width // 2
                if isinstance(placing, list):
                    left = x0 + int(xs.min()) - placing[number]
                elif placing == "feet" and not cels:
                    under = np.nonzero(cell[-FEET_ROWS:])[1]
                    left = -int(under.min() + under.max() + 1) // 2
                elif cels:
                    before = cels[-1]
                    # On the same rows, from the feet up: the lowest ones only, or all.
                    rows_used = FEET_ROWS if placing == "feet" else max(height, before[3])
                    a, b = (np.pad(c, ((max(rows_used - c.shape[0], 0), 0), (0, 0)))[-rows_used:] for c in (before[4], cell))
                    left = before[0] + best_offset(a, b, 24, 0)[0]
                floor = feet[number] if isinstance(feet, list) else feet
                cels.append((left, top + int(ys.min()) - floor, width, height, cell))
        sets[name] = cels
    return sets


def blood_jet(path):
    image = np.array(Image.open(path).convert("RGBA"))[JET_ROWS[0]:JET_ROWS[1]]
    colors = image[:, :, :3].astype(np.uint16) >> 3
    codes = np.where(image[:, :, 3] >= 128, 0x8000 | colors[:, :, 0] | colors[:, :, 1] << 5 | colors[:, :, 2] << 10, 0).astype(np.uint16)
    return [(left, top, x1 - x0, codes.shape[0], codes[:, x0:x1]) for x0, x1, left, top in JET]


def walter_to_tyra(path):
    """For each color in a sheet, the color of Tyra's palette at the entry of Walter's nearest to it."""
    walter, tyra = palette_with_changes(WALTER), palette_with_changes(TYRA)
    pixels = np.array(Image.open(path).convert("RGB")).reshape(-1, 3)
    recolor = {}
    for color in {tuple(int(v) for v in rgb) for rgb in pixels}:
        entry = min(range(1, 16), key=lambda i: sum((a - b) ** 2 for a, b in zip(walter[i], color)))
        recolor[color] = tyra[entry]
    return recolor


def cut_picture_text(path, box, in_place):
    """The letters in a box of a picture of the game, around their middle or from the picture's."""
    x0, y0, x1, y1 = box
    pixels = np.array(Image.open(path).convert("RGB"))[y0:y1, x0:x1]
    fill = np.zeros(pixels.shape[:2], dtype=bool)
    for color in LETTER_FILL:
        fill |= (pixels == color).all(axis=2)
    near = np.zeros_like(fill)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            near |= np.roll(np.roll(fill, dy, axis=0), dx, axis=1)
    art = fill | (near & (pixels == 0).all(axis=2))
    ys, xs = np.nonzero(art)
    top, bottom, left, right = int(ys.min()), int(ys.max()) + 1, int(xs.min()), int(xs.max()) + 1
    block = pixels[top:bottom, left:right].astype(np.uint16)
    codes = 0x8000 | block[:, :, 0] >> 3 | block[:, :, 1] >> 3 << 5 | block[:, :, 2] >> 3 << 10
    codes = np.where(art[top:bottom, left:right], codes, 0).astype(np.uint16)
    if in_place:
        return [(x0 + left - PICTURE_MIDDLE[0], y0 + top - PICTURE_MIDDLE[1], right - left, bottom - top, codes)]
    return [(-(right - left) // 2, -(bottom - top) // 2, right - left, bottom - top, codes)]


def write_arcade_art():
    """Each set goes in if its sheet is there."""
    sets = {}
    for name, sheet in SIGNS.items():
        path = os.path.join(ART, sheet)
        if os.path.exists(path):
            sets[name] = cut_signs(path)
    path = os.path.join(ART, NUMBERS)
    if os.path.exists(path):
        sets["digits"] = cut_numbers(path)
    sets["title"] = [(left, top - TITLE_ABOVE_MIDDLE, width, height, codes) for left, top, width, height, codes in text_cel("CONTINUE", 3)]
    sets["press"] = text_cel("PRESS START", 1)
    path = os.path.join(ART, CONTINUE_PICTURE)
    if os.path.exists(path):
        for name, (box, in_place) in PICTURE_TEXTS.items():
            sets[name] = cut_picture_text(path, box, in_place)
    for name, sheet in PLAYER_SHEETS.items():
        path, own = os.path.join(ART, sheet), os.path.join(ART, TYRA_SHEETS[name])
        if os.path.exists(path):
            sets[name] = cut_player_sheet(path)
        if os.path.exists(own):
            sets[name + "_t"] = cut_player_sheet(own)
        elif os.path.exists(path):
            sets[name + "_t"] = cut_player_sheet(path, walter_to_tyra(path))
    for full, deaths in ((WALTER_FULL, WALTER_DEATHS), (TYRA_FULL, TYRA_DEATHS)):
        path = os.path.join(ART, full)
        if os.path.exists(path):
            sets.update(soldier_deaths(path, deaths))
    path = os.path.join(ART, BLOOD)
    if os.path.exists(path):
        sets["jet"] = blood_jet(path)
    with open(ARCADE_TARGET, "wb") as f:
        f.write(b"MSAA" + struct.pack("<I", len(sets)))
        for name, cels in sets.items():
            f.write(name.encode().ljust(8, b"\0") + struct.pack("<I", len(cels)))
            for left, top, width, height, image in cels:
                f.write(struct.pack("<hhHH", left, top, width, height))
                f.write(image.astype("<u2").tobytes())
    print("arcade art:", ", ".join(f"{name} {len(cels)}" for name, cels in sets.items()))


# For src/mods/interface.cpp, build/interface_art.bin, from the player's sheet of the Neo Geo's letters: doubled, with a green back in each cell, between magenta lines.
INTERFACE_TARGET = os.path.join(ROOT, "build", "interface_art.bin")
LETTERS_SHEET = "letras.png"
# Where its first cell is, the size of a letter, and how many rows of the sheet come before code 0x20. A row has 16 letters, by their codes, and the cells are 2 pixels apart.
FONTS = {"small": (414, 34, 8, 8, 2), "big": (16, 630, 16, 16, 1), "tall": (670, 630, 8, 16, 1), "white": (16, 34, 8, 8, 2)}
# The first font's thin letters, in its own colors, with its thin digits in the same columns; and the colors of both fonts, as the sheet's swatches have them, with those it gives as
# Metal Slug X's.
THIN_LETTERS = (414, 444)
THIN_COLORS = (((0, 0, 0), (88, 96, 136), (128, 136, 176), (152, 160, 200), (176, 184, 224), (216, 216, 248), (248, 248, 248)),
               ((32, 32, 32), (239, 115, 0), (248, 144, 0), (248, 168, 32), (248, 208, 72), (248, 248, 152), (248, 248, 248)))
BIG_COLORS = (((0, 0, 0), (160, 152, 248), (184, 176, 248), (208, 208, 248), (232, 232, 248), (248, 248, 248)),
              ((0, 0, 0), (248, 184, 0), (248, 216, 0), (248, 248, 0), (248, 248, 120), (248, 248, 248)))
# The timer's big digits, 0 to 9, in a row: where the first cell is, and from one cell to the next. The score's tally counts with them.
TIMER_DIGITS = (844, 574, 34)
# The prisoner of the HUD's row, drawn at 16 by 16, which the row shows at 8 by 8 as the arcade's are.
PRISONER_ICON = "prisionero icono.png"
# The tally's pictures, from the player's sheets, at their real size, each set padded to its largest frame with the feet at the bottom and centered.
# The prisoner in the corner of its window, saluting on each count: the old blond one for the game's 100 with names (his row of thanks in his sheet, which
# ends saluting) and the rookie for the rest. And the vehicles' icons, in the order tank, red tank (card 4), black tank (card 5), walker, plane.
# Each: the sheet, the rows of its frames (top, bottom), and which of the frames found by empty columns, in order.
TALLY_SETS = {
    "prisold": ("prisionero viejo.png", (424, 464), range(0, 11)),
    "prisnew": ("prisionero recluta.png", (0, 42), range(0, 7)),
    "vehicons": ("iconos vehiculos.png", (0, 35), range(0, 5)),
}
# The submarine's icon, of the size of those, which its own sheet has in a corner over white: the sheet and its box.
SUBMARINE_ICON = (os.path.join("vehiculos", "submarino.png"), (540, 690, 578, 724))
# Allen's hit with his gun in his hands, for the arcade's difficulty: 12 frames in a row, by their columns, as some have loose pixels of the swing
# apart from the rest. His body is at the right of each, so they are padded to the widest with their right sides together. And the gun he leaves.
ALLEN_HIT = ("allen ataque cuerpo a cuerpo.png", [(11, 88), (95, 172), (179, 256), (262, 339), (345, 422), (429, 521), (539, 633), (641, 734), (742, 828),
                                                  (839, 916), (927, 1004), (1011, 1088)])
ALLEN_GUN = "arma tirada.png"
# The arcade's HUD, from the player's rip of it, at its real size, on a pink back. Rows of glyphs 11 pixels apart, each 8 wide or less, found by the empty
# columns between them: the score's digits, white to blue, and the orange letters, digits then capitals, with = and the wide infinity from other rows.
HUD_SHEET = "hud.gif"
HUD_BACK = (255, 165, 181)
HUD_SCORE_ROW = (18, 25)
HUD_ORANGE_ROW = (315, 322)
HUD_EQUALS = (426, 431, 302, 309)
# The orange 1UP and infinity of the arcade's HUD are in the sheet of letters, doubled, beside its note on blending: where each starts there, and its real size.
LETTERS_ONE_UP = (322, 52, 22, 7)
LETTERS_INFINITY = (322, 66, 20, 10)
# The two halves of the box with their words, ARMS on the left and the other on the right, the bottom of the box, and the bar of a vehicle's life.
HUD_LABELS = {"arms": (4, 34), "missile": (44, 74), "cannon": (84, 114), "bomb": (125, 155)}
HUD_LABELS_ROW = (272, 280)
HUD_BOX_BOTTOM = (162, 223, 272, 280)
HUD_BAR = (4, 56, 290, 297)
# The pieces of a window, in a row: top, bottom, left, right, and the four corners.
BORDER = (844, 352, 8)
LETTERS_BACK = ((0, 0x68, 0), (255, 0, 255))


def sheet_cell(pixels, x, y, width, height):
    """A cell's picture, at its real size, as RGB555 with 0x8000 where it draws."""
    cell = pixels[y:y + height * 2:2, x:x + width * 2:2].astype(np.uint16)
    solid = np.ones(cell.shape[:2], dtype=bool)
    for color in LETTERS_BACK:
        solid &= (cell != color).any(axis=2)
    codes = 0x8000 | cell[:, :, 0] >> 3 | cell[:, :, 1] >> 3 << 5 | cell[:, :, 2] >> 3 << 10
    return np.where(solid, codes, 0).astype(np.uint16)


def in_other_colors(picture, colors, others):
    """A picture of sheet_cell with each of some colors changed for another."""
    def code(color):
        return 0x8000 | color[0] >> 3 | color[1] >> 3 << 5 | color[2] >> 3 << 10

    changed = picture.copy()
    for color, other in zip(colors, others):
        changed[picture == code(color)] = code(other)
    return changed


def hud_glyphs(pixels, solid, rows):
    """The glyphs of a row of the HUD's sheet, left to right, each in a cell 8 wide with the glyph in its middle."""
    y0, y1 = rows
    columns = solid[y0:y1 + 1].any(axis=0)
    runs, start = [], None
    for x in range(len(columns) + 1):
        on = x < len(columns) and columns[x]
        if on and start is None:
            start = x
        if not on and start is not None:
            runs.append((start, x - 1))
            start = None
    cells = []
    for x0, x1 in runs:
        cell = np.zeros((y1 - y0 + 1, 8), dtype=np.uint16)
        picture = hud_piece(pixels, solid, x0, x1, y0, y1)
        left = (8 - picture.shape[1]) // 2
        cell[:, left:left + picture.shape[1]] = picture[:, :8]
        cells.append(cell)
    return cells


def hud_piece(pixels, solid, x0, x1, y0, y1):
    piece = pixels[y0:y1 + 1, x0:x1 + 1]
    codes = 0x8000 | piece[:, :, 0] >> 3 | piece[:, :, 1] >> 3 << 5 | piece[:, :, 2] >> 3 << 10
    return np.where(solid[y0:y1 + 1, x0:x1 + 1], codes, 0).astype(np.uint16)


def hud_sets():
    """The arcade's HUD from its sheet: digits of the score, orange letters, the box's pieces and the bar. None if the sheet is not there."""
    path = os.path.join(ART, HUD_SHEET)
    if not os.path.exists(path):
        return {}
    pixels = np.array(Image.open(path).convert("RGB")).astype(np.uint16)
    solid = (pixels != np.array(HUD_BACK, dtype=np.uint16)).any(axis=2)
    sets = {"hudnum": (8, 8, hud_glyphs(pixels, solid, HUD_SCORE_ROW)[:10])}
    orange = hud_glyphs(pixels, solid, HUD_ORANGE_ROW)[:36]
    x0, x1, y0, y1 = HUD_EQUALS
    equals = np.zeros((8, 8), dtype=np.uint16)
    piece = hud_piece(pixels, solid, x0, x1, y0, y1)
    equals[:, (8 - piece.shape[1]) // 2:(8 - piece.shape[1]) // 2 + piece.shape[1]] = piece
    sets["hudorng"] = (8, 8, orange + [equals])
    y0, y1 = HUD_LABELS_ROW
    sets["hudlab"] = (31, y1 - y0 + 1, [hud_piece(pixels, solid, x0, x1, y0, y1) for x0, x1 in HUD_LABELS.values()])
    x0, x1, y0, y1 = HUD_BOX_BOTTOM
    sets["hudbox"] = (x1 - x0 + 1, y1 - y0 + 1, [hud_piece(pixels, solid, x0, x1, y0, y1)])
    x0, x1, y0, y1 = HUD_BAR
    sets["hudbar"] = (x1 - x0 + 1, y1 - y0 + 1, [hud_piece(pixels, solid, x0, x1, y0, y1)])
    return sets


def halved(cell):
    """A picture at half its size: each 2 by 2 draws where at least 2 of them do, with the color most of those have."""
    height, width = cell.shape[0] // 2, cell.shape[1] // 2
    out = np.zeros((height, width), dtype=np.uint16)
    for y in range(height):
        for x in range(width):
            block = cell[y * 2:y * 2 + 2, x * 2:x * 2 + 2].reshape(4, 4)
            solid = [tuple(p[:3]) for p in block if p[3] >= 128]
            if len(solid) >= 2:
                r, g, b = max(set(solid), key=solid.count)
                out[y, x] = 0x8000 | r >> 3 | g >> 3 << 5 | b >> 3 << 10
    return out


def button_icon_pictures():
    """The buttons of each pad, by rows and columns. The sheet is written once, and from then on it is the player's to paint over."""
    path = os.path.join(ART, button_icons.SHEET)
    if not os.path.exists(path):
        button_icons.sheet().save(path)
    pixels = np.array(Image.open(path).convert("RGBA")).astype(np.uint16)
    pictures = []
    for row in range(len(button_icons.ROWS)):
        for column in range(len(button_icons.COLUMNS)):
            cell = pixels[row * button_icons.CELL:(row + 1) * button_icons.CELL, column * button_icons.CELL:(column + 1) * button_icons.CELL]
            codes = 0x8000 | cell[:, :, 0] >> 3 | cell[:, :, 1] >> 3 << 5 | cell[:, :, 2] >> 3 << 10
            pictures.append(np.where(cell[:, :, 3] >= 128, codes, 0).astype(np.uint16))
    return pictures


def tally_frames(path, top, bottom, which):
    """Frames of a row of a sheet, cut by the empty columns, padded to the largest with the feet at the bottom and centered: (width, height, pictures)."""
    rgba = np.array(Image.open(path).convert("RGBA"))[top:bottom]
    solid = rgba[:, :, 3] >= 128
    columns = solid.any(axis=0)
    boxes, x = [], 0
    while x < len(columns):
        if columns[x]:
            start = x
            while x < len(columns) and columns[x]:
                x += 1
            boxes.append((start, x))
        x += 1
    frames = []
    for index in which:
        x0, x1 = boxes[index]
        rows = np.nonzero(solid[:, x0:x1].any(axis=1))[0]
        frames.append(rgba[rows[0]:rows[-1] + 1, x0:x1].astype(np.uint16))
    width = max(f.shape[1] for f in frames)
    height = max(f.shape[0] for f in frames)
    pictures = []
    for f in frames:
        out = np.zeros((height, width), dtype=np.uint16)
        y, x = height - f.shape[0], (width - f.shape[1]) // 2
        codes = 0x8000 | f[:, :, 0] >> 3 | f[:, :, 1] >> 3 << 5 | f[:, :, 2] >> 3 << 10
        out[y:, x:x + f.shape[1]] = np.where(f[:, :, 3] >= 128, codes, 0)
        pictures.append(out)
    return width, height, pictures


def submarine_icon():
    """{"subicon": (width, height, [picture])}, less the white around it, or nothing without the sheet."""
    path = os.path.join(ART, SUBMARINE_ICON[0])
    if not os.path.exists(path):
        return {}
    rgba = np.array(Image.open(path).convert("RGBA").crop(SUBMARINE_ICON[1]))
    white, around = (rgba[:, :, :3] >= 250).all(axis=2), np.zeros(rgba.shape[:2], dtype=bool)
    around[0, :] = around[-1, :] = around[:, 0] = around[:, -1] = True
    around &= white
    while True:  # What is white and touches the white of the edge.
        more = around.copy()
        more[1:] |= around[:-1]
        more[:-1] |= around[1:]
        more[:, 1:] |= around[:, :-1]
        more[:, :-1] |= around[:, 1:]
        more &= white
        if (more == around).all():
            break
        around = more
    rgba[around, 3] = 0
    rows, columns = np.nonzero(~around.all(axis=1))[0], np.nonzero(~around.all(axis=0))[0]
    picture = codes_of(rgba[rows[0]:rows[-1] + 1, columns[0]:columns[-1] + 1])
    return {"subicon": (picture.shape[1], picture.shape[0], [picture])}


def codes_of(rgba):
    rgba = rgba.astype(np.uint16)
    codes = 0x8000 | rgba[:, :, 0] >> 3 | rgba[:, :, 1] >> 3 << 5 | rgba[:, :, 2] >> 3 << 10
    return np.where(rgba[:, :, 3] >= 128, codes, 0).astype(np.uint16)


def allen_sets():
    sets = {}
    sheet, columns = ALLEN_HIT
    if os.path.exists(os.path.join(ART, sheet)):
        rgba = np.array(Image.open(os.path.join(ART, sheet)).convert("RGBA"))
        rows = np.nonzero((rgba[:, :, 3] >= 128).any(axis=1))[0]
        rgba = rgba[rows[0]:rows[-1] + 1]
        width = max(x1 - x0 + 1 for x0, x1 in columns)
        pictures = []
        for x0, x1 in columns:
            out = np.zeros((rgba.shape[0], width), dtype=np.uint16)
            out[:, width - (x1 - x0 + 1):] = codes_of(rgba[:, x0:x1 + 1])
            pictures.append(out)
        sets["allenhit"] = (width, rgba.shape[0], pictures)
    if os.path.exists(os.path.join(ART, ALLEN_GUN)):
        picture = codes_of(np.array(Image.open(os.path.join(ART, ALLEN_GUN)).convert("RGBA")))
        sets["allengun"] = (picture.shape[1], picture.shape[0], [picture, taken_blue(picture)])  # And as it is taken.
    return sets


# The menus' backs, the player's pictures, each of the canvas's size: the file, how many of its rows, and how many times its size. A picture narrower
# than the canvas, 320, has the last columns of each side going on mirrored, and a wider one shows its middle. Which screen each is for is the player's
# word: the title's, File Select's and the options', the map's, and Base Camp's, the machinery the game has behind its own menus. The last is their
# first one, a gradient 304 wide, which goes where one of the others is missing.
MENU_BACKS = {
    "backtitl": ("titulo.png", 224, 1.0),
    "backfile": ("menu fondo.png", 224, 1.0),
    "backmap": ("para el mapa.png", 224, 1.0),
    "backcamp": ("menu principal.png", 224, 1.0),
    "backmenu": ("menu de stages y de antes de menu principal.png", 224, 1.0),
    # The options' own screen: its title, a bar of five cells for the tabs' names, and a box for the rows and their help.
    "backopts": ("option menu.png", 224, 1.0),
    # The game modes': its title, a box for the four of them and one for their rules.
    "backmode": ("game mode.png", 224, 1.0),
    # The cards' own screen: its title on a plate and a wall for all of them.
    "backcard": ("cards.png", 224, 1.0),
    # The prisoners' own screen: its title, a bar for the missions' names, and one wall for the rest, whose boxes the game draws.
    "backpris": ("prisoners menu.png", 224, 1.0),
    # The pause's, a low bar with the game all around it, and the map's screen: pause_menu.py makes them of the others' pieces, once, for the player to paint over.
    "backpaus": (os.path.basename(pause_menu.BAR), 224, 1.0),
    "backplan": (os.path.basename(pause_menu.MAP), 224, 1.0),
    # All of Mission Failed's screen, not a back: nothing of the game's is shown with it.
    "backover": ("game over.png", 224, 1.0),
    # Behind the final result and the records: the player's two blueprints, 564 by 203 in a picture of 600 by 269, with the canvas from 8, 22 of it,
    # so that the left one is whole and the right one starts at its right side, as the arcade's screen has them. Without it the map's, darker.
    "backrec": ("pantalla de creditos.png", 224, 1.0, (8, 22)),
}
CANVAS_WIDTH, CANVAS_HEIGHT = 320, 224
# A back can have twice the canvas's size, 640 by 448, as the player's of 2026-12-27. All of it goes to build/menu_backs.bin, in its own colors and not
# the GBA's, for the screens that are drawn at the window's size (interface.cpp, back_of_the_screen), and half its size to the canvas, for the rest.
BACKS_TARGET = os.path.join(ROOT, "build", "menu_backs.bin")
# Of those, the ones so dark that the low bits dropped show: their colors go to the nearest of the GBA's 5 bits and not to the one under.
ROUNDED_BACKS = {"backcard", "backopts", "backmode", "backplan"}
SEEN_THROUGH = {"backpaus"}

# Soldier Select, whole: the player's picture of the screen, which goes over all, with a hole for each soldier's face, and their sheet of the faces,
# a column for each soldier and a row for each way it is shown: not chosen, in gray; with the cursor on it; and once chosen, smiling. They are the
# game's own faces, 88 by 104, with colors a little changed. The picture is see-through around each hole, a shadow on the face, so a face goes behind
# all of that box and not only the hole. The set has the four screens there are: the cursor on the first or the second, and the first or the second chosen.
SOLDIER_SELECT = ("solider select.png", "personajes estado de seleccion.png")
# Pieces of a menu that the player drew again, each a picture of its own size on an empty back. Base Camp's title: the game's is BASE over CAMP, 65 by
# 33, exported to art/menus, and the player's is both words in a row, in other colors, for the middle of the top of the screen.
MENU_PIECES = {"camptitl": "base camp titulo.png"}
FACE_NOT_CHOSEN, FACE_CURSOR, FACE_CHOSEN = 0, 1, 2


def write_large_backs(backs):
    """"MSBK", u32 pictures. A picture: 8 bytes of name, u16 width, u16 height, then a u32 a pixel, 0xAARRGGBB, which is all there but in one of SEEN_THROUGH."""
    with open(BACKS_TARGET, "wb") as f:
        f.write(b"MSBK" + struct.pack("<I", len(backs)))
        for name, rgb in backs.items():
            rgb = rgb.astype(np.uint32)
            f.write(name.encode().ljust(8, b"\0") + struct.pack("<HH", rgb.shape[1], rgb.shape[0]))
            alpha = rgb[:, :, 3] if rgb.shape[2] == 4 else np.uint32(0xFF)
            f.write((alpha << 24 | rgb[:, :, 0] << 16 | rgb[:, :, 1] << 8 | rgb[:, :, 2]).astype("<u4").tobytes())


def back_sets():
    sets, large = {}, {}
    pause_menu.sheets()
    for name, (sheet, rows, times, *window) in MENU_BACKS.items():
        # In art/sprites, or in art.
        path = os.path.join(ART, sheet)
        if not os.path.exists(path):
            path = os.path.join(os.path.dirname(ART), sheet)
        if not os.path.exists(path):
            continue
        rgba = np.array(Image.open(path).convert("RGBA"))
        if name not in SEEN_THROUGH:
            rgba[:, :, 3] = 255
        if rgba.shape[:2] == (CANVAS_HEIGHT * 2, CANVAS_WIDTH * 2):
            large[name] = rgba if name in SEEN_THROUGH else rgba[:, :, :3]
            rgba = (rgba.reshape(CANVAS_HEIGHT, 2, CANVAS_WIDTH, 2, 4).astype(int).sum(axis=(1, 3)) // 4).astype(np.uint8)
        if name in ROUNDED_BACKS:
            rgba[:, :, :3] = np.minimum(rgba[:, :, :3].astype(int) + 4, 255)
        if window:
            # A window of the canvas's size, from that corner.
            left, top = window[0]
            rgba = rgba[top:top + rows, left:left + CANVAS_WIDTH]
        if rows:
            rgba = rgba[:rows]
        if times != 1.0:
            # Each pixel of the new size takes the one it falls on: no colors but the picture's own.
            rgba = rgba[(np.arange(int(rgba.shape[0] * times)) / times).astype(int)][:, (np.arange(int(rgba.shape[1] * times)) / times).astype(int)]
        side = (CANVAS_WIDTH - rgba.shape[1]) // 2
        if side > 0:
            rgba = np.concatenate([rgba[:, :side][:, ::-1], rgba, rgba[:, -side:][:, ::-1]], axis=1)
        elif side < 0:
            rgba = rgba[:, -side:-side + CANVAS_WIDTH]
        picture = codes_of(rgba)
        sets[name] = (picture.shape[1], picture.shape[0], [picture])
    write_large_backs(large)
    return sets


def runs_of(flags):
    runs, start = [], None
    for i, flag in enumerate(list(flags) + [False]):
        if flag and start is None:
            start = i
        if not flag and start is not None:
            runs.append((start, i))
            start = None
    return runs


# The result's back: the player's two blueprints, the tank from the front and from its side, as the two faces of a cube that turns, as the arcade's
# does (interface.cpp, draw_cube_back). Each one by itself, found by the empty columns between them, with the rows of both.
RECORD_FACES = "pantalla de creditos.png"


def record_faces_set():
    path = os.path.join(os.path.dirname(ART), RECORD_FACES)
    if not os.path.exists(path):
        path = os.path.join(ART, RECORD_FACES)
    if not os.path.exists(path):
        return {}
    rgba = np.array(Image.open(path).convert("RGBA"))
    rgba[:, :, 3] = 255
    lit = rgba[:, :, :3].astype(int).sum(axis=2) > 30

    def joined(runs, gap=8):
        out = []
        for start, end in runs:
            if out and start - out[-1][1] <= gap:
                out[-1] = (out[-1][0], end)
            else:
                out.append((start, end))
        return out

    columns = sorted(joined(runs_of(lit.any(axis=0))), key=lambda run: run[0] - run[1])[:2]
    rows = joined(runs_of(lit.any(axis=1)), gap=1000)
    if len(columns) < 2 or not rows:
        return {}
    width = min(end - start for start, end in columns)
    top, bottom = rows[0]
    faces = [codes_of(rgba[top:bottom, start:start + width]) for start, _ in sorted(columns)]
    return {"recfaces": (width, bottom - top, faces)}


def soldier_select_set():
    screen_path, faces_path = (os.path.join(ART, name) for name in SOLDIER_SELECT)
    if not os.path.exists(screen_path) or not os.path.exists(faces_path):
        return {}
    screen = np.array(Image.open(screen_path).convert("RGBA")).astype(np.float64)
    faces = np.array(Image.open(faces_path).convert("RGBA"))
    if screen.shape[:2] != (224, CANVAS_WIDTH):
        print(f"soldier select: {SOLDIER_SELECT[0]} is not {CANVAS_WIDTH} by 224, left out")
        return {}
    columns, rows = runs_of((faces[:, :, 3] > 0).any(axis=0)), runs_of((faces[:, :, 3] > 0).any(axis=1))
    if len(columns) != 2 or len(rows) != 3:
        print(f"soldier select: {SOLDIER_SELECT[1]} has {len(columns)} columns and {len(rows)} rows of faces, not 2 and 3, left out")
        return {}
    # Where a face goes: the box of what the screen does not cover, in each half, by the columns and rows that are mostly so, as its shadow has loose pixels.
    see_through = screen[:, :, 3] < 255
    boxes = []
    for x0 in (0, CANVAS_WIDTH // 2):
        half = see_through[:, x0:x0 + CANVAS_WIDTH // 2]
        tall = runs_of(half.sum(axis=1) > half.sum(axis=1).max() // 2)
        wide = runs_of(half.sum(axis=0) > half.sum(axis=0).max() // 2)
        boxes.append((x0 + wide[0][0], tall[0][0], wide[-1][1] - wide[0][0], tall[-1][1] - tall[0][0]))
    def screen_with(rows_of):
        behind = np.zeros((224, CANVAS_WIDTH, 3))
        for soldier, (x, y, width, height) in enumerate(boxes):
            row = rows_of[soldier]
            # A cell wider than its box, as the second column is by one of its back's color, gives its first columns: that is how the game has them.
            face = faces[rows[row][0]:rows[row][1], columns[soldier][0]:columns[soldier][1], :3][:height, :width]
            behind[y:y + face.shape[0], x:x + face.shape[1]] = face
        cover = screen[:, :, 3:4] / 255.0
        mixed = np.rint(screen[:, :, :3] * cover + behind * (1.0 - cover))
        return codes_of(np.dstack([mixed, np.full((224, CANVAS_WIDTH), 255.0)]))

    pictures = []
    for cursor, chosen in ((0, False), (1, False), (0, True), (1, True)):
        pictures.append(screen_with([FACE_NOT_CHOSEN if soldier != cursor else FACE_CHOSEN if chosen else FACE_CURSOR for soldier in range(2)]))
    # With two players each face can be any of its three, whatever the other one is: the screen of Walter's as row and Tyra's as row is number Walter's * 3 + Tyra's.
    every = [screen_with([walter, tyra]) for walter in range(3) for tyra in range(3)]
    print("soldier select: faces at", ", ".join(f"{x},{y} {width}x{height}" for x, y, width, height in boxes))
    return {"soldsel": (CANVAS_WIDTH, 224, pictures), "soldall": (CANVAS_WIDTH, 224, every)}


# The signs over a soldier's head, for the cursors of Soldier Select with two players: each frame in a box as large as the largest, with the middle of
# its bottom where the frame's is.
def sign_sets():
    sets = {}
    for name in ("p1", "p2"):
        path = os.path.join(ART, SIGNS[name])
        if not os.path.exists(path):
            continue
        cels = cut_signs(path)
        if not cels:
            continue
        half = max(max(-left, left + width) for left, top, width, height, codes in cels)
        tall = max(-top for left, top, width, height, codes in cels)
        pictures = []
        for left, top, width, height, codes in cels:
            picture = np.zeros((tall, 2 * half), dtype=np.uint16)
            picture[tall + top:tall + top + height, half + left:half + left + width] = codes
            pictures.append(picture)
        sets[name + "sign"] = (2 * half, tall, pictures)
    return sets


# The box of the two weapons carried, as Metal Slug 6's (weapon_slots.cpp): the player's sheet. Its second row starts with the frame of two slots, both
# empty, 56 by 30, and from column 61 each row has 17 cells of 24 by 30, 25 apart, the weapons' letters each with its part of that frame, lit in the
# first row and dark in the second. The frame of one slot at the start of the first row is not used. It is at the size
# the box has in the arcade's 320 by 224, as the player's video shows.
WEAPON_BOXES, WEAPON_FRAME, WEAPON_CELLS = "cajas sistema de armas.png", (3, 33, 56, 30), (61, 25, 17, 24, 30)


def weapon_box_sets():
    path = os.path.join(ART, WEAPON_BOXES)
    if not os.path.exists(path):
        return {}
    codes = codes_of(np.array(Image.open(path).convert("RGBA")))
    x0, y0, width, height = WEAPON_FRAME
    sets = {"armfrm": (width, height, [codes[y0:y0 + height, x0:x0 + width]])}
    first, apart, count, cell, tall = WEAPON_CELLS
    for name, top in (("armlit", 2), ("armdark", y0)):
        sets[name] = (cell, tall, [codes[top:top + tall, first + i * apart:first + i * apart + cell] for i in range(count)])
    return sets


# The coins that the dead leave with the gauge full (rush_blaster.cpp): the player's strip of one turning, 9 pictures with sparkles that touch no column of
# the next one. Each is found by its dark outline, which the sparkles have not, and goes in a cell with the outline's middle and its bottom always in one place.
COINS, COIN_CELL, COIN_COUNT = "moneda.png", (22, 18), 9


# Coming back by a continue, and the mission's time, as the arcade's (src/mods/soldier_pick.cpp and mission_time.cpp), from the player's hud.gif: the time's big
# digits, 0 to 9 by their columns, the tall ones of the count, 9 to 0, and the colors of a portrait that can be chosen, of the one pointed at and of one taken.
# The portraits are the GBA's own of Walter and Tyra, for its HUD, 24 by 24, with nothing behind them: here with the arcade's red, or gray on black.
TIME_DIGITS = [(4, 19), (23, 32), (36, 51), (55, 70), (74, 89), (93, 108), (112, 127), (131, 146), (150, 165), (169, 184)]
TIME_DIGITS_ROW = (247, 262)
PICK_DIGITS_ROW, PICK_DIGITS_FIRST, PICK_DIGITS_APART = (382, 405), 4, 11
PORTRAITS = ((0x0808B870, 0x08085A70), (0x0808BA70, 0x08085A90))
PORTRAIT_FRAME = 3  # The entry of its frame in both palettes.
PORTRAIT_BACKS = ((74, 0, 0), (189, 0, 0), (0, 0, 0))
PORTRAIT_LIT_FRAME = (255, 255, 239)


def portrait(tiles, colors, which):
    """A portrait of the GBA's HUD, 3 by 3 tiles: which is 0 for one that can be chosen, 1 for the one pointed at and 2 for one taken."""
    rom = sprites.ROM
    entries = np.zeros((24, 24), dtype=np.uint8)
    for cell in range(9):
        for y in range(8):
            word = struct.unpack_from("<I", rom, tiles - 0x08000000 + cell * 32 + y * 4)[0]
            for x in range(8):
                entries[cell // 3 * 8 + y, cell % 3 * 8 + x] = word >> (x * 4) & 15
    # What is around the frame, from its corners in, stays empty, and what is inside it has the back's color.
    outside = np.zeros((24, 24), dtype=bool)
    waiting = [(0, 0), (0, 23), (23, 0), (23, 23)]
    while waiting:
        y, x = waiting.pop()
        if 0 <= y < 24 and 0 <= x < 24 and not outside[y, x] and entries[y, x] == 0:
            outside[y, x] = True
            waiting += [(y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)]
    codes = struct.unpack_from("<16H", rom, colors - 0x08000000)
    palette = [tuple((code >> shift & 31) * 255 // 31 for shift in (0, 5, 10)) for code in codes]
    if which == 2:
        palette = [(sum(weight * part for weight, part in zip((0.3, 0.59, 0.11), color)),) * 3 for color in palette]
    palette[0] = PORTRAIT_BACKS[which]
    if which == 1:
        palette[PORTRAIT_FRAME] = PORTRAIT_LIT_FRAME
    picture = np.array([[0x8000 | int(r) >> 3 | int(g) >> 3 << 5 | int(b) >> 3 << 10 for r, g, b in (palette[entry] for entry in row)] for row in entries], dtype=np.uint16)
    return np.where(outside, 0, picture).astype(np.uint16)


def pick_sets():
    path = os.path.join(ART, HUD_SHEET)
    if not os.path.exists(path):
        return {}
    pixels = np.array(Image.open(path).convert("RGB")).astype(np.uint16)
    solid = (pixels != np.array(HUD_BACK, dtype=np.uint16)).any(axis=2)
    time = []
    for x0, x1 in TIME_DIGITS:
        cell = np.zeros((16, 16), dtype=np.uint16)
        left = (16 - (x1 - x0 + 1)) // 2
        cell[:, left:left + x1 - x0 + 1] = hud_piece(pixels, solid, x0, x1, *TIME_DIGITS_ROW)
        time.append(cell)
    count = [hud_piece(pixels, solid, x0, x0 + 7, *PICK_DIGITS_ROW) for x0 in (PICK_DIGITS_FIRST + (9 - digit) * PICK_DIGITS_APART for digit in range(10))]
    return {"timenum": (16, 16, time), "picknum": (8, 24, count), "pickface": (24, 24, [portrait(*soldier, which) for soldier in PORTRAITS for which in range(3)])}


def coin_set():
    path = os.path.join(ART, COINS)
    if not os.path.exists(path):
        return {}
    rgba = np.array(Image.open(path).convert("RGBA"))
    dark = (rgba[:, :, 3] > 0) & (rgba[:, :, :3].astype(int).sum(axis=2) < 60)
    coins = []
    for start, end in runs_of(dark.any(axis=0)):
        if end - start >= 3:
            coins.append((start, end))
    if len(coins) != COIN_COUNT:
        print("coins:", len(coins), "found in", COINS, "and not", COIN_COUNT)
        return {}
    codes, (width, height) = codes_of(rgba), COIN_CELL
    cuts = [0] + [(a[1] + b[0]) // 2 for a, b in zip(coins, coins[1:])] + [rgba.shape[1]]
    pictures = []
    for (start, end), left, right in zip(coins, cuts, cuts[1:]):
        middle, bottom = (start + end) // 2, int(np.nonzero(dark[:, start:end].any(axis=1))[0].max())
        picture = np.zeros((height, width), dtype=codes.dtype)
        for y in range(rgba.shape[0]):
            for x in range(left, right):
                to_x, to_y = x - middle + width // 2, y - bottom + height - 2
                if 0 <= to_x < width and 0 <= to_y < height:
                    picture[to_y, to_x] = codes[y, x]
        pictures.append(picture)
    return {"coin": (width, height, pictures)}


def write_interface_art():
    """"MSAI", u32 sets. A set: 8 bytes of name, u16 width, u16 height, u32 pictures, then the pictures' u16. A font has those of codes 0x20 to 0x7F."""
    path = os.path.join(ART, LETTERS_SHEET)
    if not os.path.exists(path):
        if os.path.exists(INTERFACE_TARGET):
            os.remove(INTERFACE_TARGET)
        return
    pixels = np.array(Image.open(path).convert("RGB"))
    sets = {}
    for name, (x0, y0, width, height, rows_before) in FONTS.items():
        pictures = []
        for code in range(0x20, 0x80):
            row = (code >> 4) - 2 + rows_before
            pictures.append(sheet_cell(pixels, x0 + (code & 15) * (width * 2 + 2), y0 + row * (height * 2 + 2), width, height))
        sets[name] = (width, height, pictures)
    # The thin digits, 0 to 9, of the first font's tenth row: the arcade's for the points over whoever takes something.
    x0, y0, width, height, _ = FONTS["white"]
    sets["thin"] = (width, height, [sheet_cell(pixels, x0 + digit * (width * 2 + 2), y0 + 9 * (height * 2 + 2), width, height) for digit in range(10)])
    # The first font's letters, thin, for the tally's names, and with the colors that the sheet has as Metal Slug X's, its points; and the second font's so too.
    thin = [np.zeros((height, width), np.uint16) for _ in range(96)]
    for digit in range(10):
        thin[0x10 + digit] = sheet_cell(pixels, THIN_LETTERS[0] + digit * 18, y0 + 9 * 18, width, height)
    for row, codes in enumerate(("@ABCDEFGHIJKLMNO", "PQRSTUVWXYZ+,-./", "`abcdefghijklmno", "pqrstuvwxyz")):
        for column, letter in enumerate(codes):
            thin[ord(letter) - 0x20] = sheet_cell(pixels, THIN_LETTERS[0] + column * 18, THIN_LETTERS[1] + row * 18, width, height)
    thin[ord("*") - 0x20] = sheet_cell(pixels, THIN_LETTERS[0] + 11 * 18, y0 + 18, width, height)  # The cross of "x10000".
    sets["thinlet"] = (width, height, thin)
    sets["thinyel"] = (width, height, [in_other_colors(picture, *THIN_COLORS) for picture in thin])
    sets["bigyel"] = (sets["big"][0], sets["big"][1], [in_other_colors(picture, *BIG_COLORS) for picture in sets["big"][2]])
    x0, y0, count = BORDER
    sets["border"] = (8, 8, [sheet_cell(pixels, x0 + i * 18, y0, 8, 8) for i in range(count)])
    sets["icons"] = (button_icons.CELL, button_icons.CELL, button_icon_pictures())
    x0, y0, step = TIMER_DIGITS
    sets["timer"] = (16, 16, [sheet_cell(pixels, x0 + digit * step, y0, 16, 16) for digit in range(10)])
    icon = os.path.join(ART, PRISONER_ICON)
    if os.path.exists(icon):
        sets["prison"] = (8, 8, [halved(np.array(Image.open(icon).convert("RGBA")).astype(np.uint16))])
    for name, (sheet, (top, bottom), which) in TALLY_SETS.items():
        if os.path.exists(os.path.join(ART, sheet)):
            sets[name] = tally_frames(os.path.join(ART, sheet), top, bottom, which)
    sets.update(submarine_icon())
    sets.update(hud_sets())
    sets.update(allen_sets())
    sets.update(back_sets())
    sets.update(record_faces_set())
    sets.update(soldier_select_set())
    sets.update(sign_sets())
    sets.update(weapon_box_sets())
    sets.update(coin_set())
    sets.update(pick_sets())
    for name, sheet in MENU_PIECES.items():
        if os.path.exists(os.path.join(ART, sheet)):
            piece = codes_of(np.array(Image.open(os.path.join(ART, sheet)).convert("RGBA")))
            sets[name] = (piece.shape[1], piece.shape[0], [piece])
    if "hudnum" in sets:
        for name, (x0, y0, width, height) in {"hud1up": LETTERS_ONE_UP, "hudinf": LETTERS_INFINITY}.items():
            sets[name] = (width, height, [sheet_cell(pixels, x0, y0, width, height)])
    with open(INTERFACE_TARGET, "wb") as f:
        f.write(b"MSAI" + struct.pack("<I", len(sets)))
        for name, (width, height, pictures) in sets.items():
            f.write(name.encode().ljust(8, b"\0") + struct.pack("<HHI", width, height, len(pictures)))
            for picture in pictures:
                f.write(picture.astype("<u2").tobytes())
    print("interface art:", ", ".join(f"{name} {len(value[2])}" for name, value in sets.items()))


def preview(path, sets):
    height = 8
    placed = []
    for name, frames in sets.items():
        left = min(f[0] for f in frames)
        top = min(f[1] for f in frames)
        right = max(f[0] + f[2] for f in frames)
        bottom = max(f[1] + f[3] for f in frames)
        box_w, box_h = right - left + 2, bottom - top + 2
        columns = max(1, 960 // (box_w + 4))
        rows = (len(frames) + columns - 1) // columns
        placed.append((name, frames, left, top, box_w, box_h, columns, height))
        height += 14 + rows * (box_h + 4)
    sheet = Image.new("RGB", (970, height), (40, 60, 90))
    draw = ImageDraw.Draw(sheet)
    for name, frames, left, top, box_w, box_h, columns, y0 in placed:
        draw.text((8, y0), f"{name}: {len(frames)} frames", fill=(255, 255, 255))
        for i, (x, y, w, h, image) in enumerate(frames):
            bx = 8 + (i % columns) * (box_w + 4)
            by = y0 + 14 + (i // columns) * (box_h + 4)
            draw.rectangle((bx, by, bx + box_w - 1, by + box_h - 1), outline=(70, 90, 120))
            ox, oy = bx - left + 1, by - top + 1
            rgb = np.zeros((h, w, 4), dtype=np.uint8)
            solid = (image & 0x8000) != 0
            rgb[:, :, 0] = (image & 31) << 3
            rgb[:, :, 1] = ((image >> 5) & 31) << 3
            rgb[:, :, 2] = ((image >> 10) & 31) << 3
            rgb[:, :, 3] = solid * 255
            picture = Image.fromarray(rgb, "RGBA")
            sheet.paste(picture, (ox + x, oy + y), picture)
            draw.line((ox - 3, oy, ox + 3, oy), fill=(0, 255, 255))
            draw.line((ox, oy - 3, ox, oy + 3), fill=(0, 255, 255))
    sheet.save(path)


# Items drawn from the player's pictures in art/items/renovados, in place of the frames that tools/items_export.py draws from the ROM. "items_NN.png" is one
# picture for that frame of the items' table. "item NN anything.png" is a strip of frames, in a row with empty columns between them: the first one still, and
# once every ITEM_PERIOD steps (a second, at 30 a second) the others, ITEM_STEPS steps each, as the player asked. For those in ITEM_TAKEN_LAST the last
# frame is the one drawn as the item is taken (state 0x0805A59D, where the game keeps it 3 steps), and not part of the loop. The rest, and the capsules
# with no picture of the player's, are drawn then in light blue, as in the player's clips of the arcade, by taken_blue. Each frame goes with the bottom and
# the middle of what the game's frame shows.
ITEMS_DIR = os.path.join(ROOT, "art", "items", "renovados")
ITEM_PERIOD, ITEM_STEPS = 30, 2
ITEM_TAKEN_LAST = (4, 5, 6)
ITEM_TAKEN_STATES = (0x0805A59D,)
# How light a color is, of 31, and the light blue it turns into, 5 bits each: from the player's own last frame of item 04, color by color.
TAKEN_BLUE = ((0, 9, 16, 20), (7, 14, 21, 25), (11, 19, 25, 28), (18, 24, 29, 31), (25, 28, 31, 31), (31, 31, 31, 31))


def taken_blue(codes):
    """A picture of codes, 0x8000 and 5 bits a channel, in light blue."""
    light = ((codes & 31) + (codes >> 5 & 31) + (codes >> 10 & 31)) / 3
    red, green, blue = (np.rint(np.interp(light, [row[0] for row in TAKEN_BLUE], [row[i] for row in TAKEN_BLUE])).astype(np.uint16) for i in (1, 2, 3))
    return np.where(codes & 0x8000, 0x8000 | red | green << 5 | blue << 10, 0).astype(np.uint16)


# Items with no picture of the player's, from the sheet of the weapons' effects: BOMB, whose first picture is the game's own, with the light that goes
# over it, as the player's have. Top, bottom, left and right of its row.
ITEMS_OF_FX = {8: (6208, 6236, 428, 580)}


def item_pictures():
    """Each item's picture or strip, by a name as the player's files have: item NN a strip, items_NN one picture."""
    pictures = {file: np.array(Image.open(os.path.join(ITEMS_DIR, file)).convert("RGBA")) for file in sorted(os.listdir(ITEMS_DIR)) if file.lower().endswith(".png")}
    given = {words[1].zfill(2) for words in (os.path.splitext(file)[0].replace("_", " ").split() for file in pictures) if len(words) > 1}
    sheet = os.path.join(ART, "fx.png")
    if os.path.exists(sheet):
        whole = None
        for index, (top, bottom, left, right) in ITEMS_OF_FX.items():
            if f"{index:02d}" not in given:
                whole = np.array(Image.open(sheet).convert("RGBA")) if whole is None else whole
                strip = whole[top:bottom, left:right].copy()
                strip[(strip[:, :, 1] >= 240) & (strip[:, :, 0] <= 8) & (strip[:, :, 2] <= 8), 3] = 0
                pictures[f"item {index:02d} fx.png"] = strip
    return pictures


def item_sets():
    """(sets, rules, sequences) for the items' pictures, by the frames of the items' table."""
    if not os.path.isdir(ITEMS_DIR):
        return {}, [], {}
    import items_export
    import sprites
    table = next(t for t in items_export.TABLES if t[0] == "items")
    sets, rules, sequences, done = {}, [], {}, set()
    for file, rgba in item_pictures().items():
        words = os.path.splitext(file)[0].replace("_", " ").split()
        if len(words) < 2 or words[0] not in ("item", "items") or not words[1].isdigit():
            print("items: not an item's name,", file)
            continue
        index = int(words[1])
        frame = items_export.u32(table[1] + index * 4)
        original = np.array(sprites.draw_frame(frame, sprites.palette(table[3])))
        left, top = items_export.frame_box(frame)
        seen = np.nonzero(original[:, :, 3] > 0)
        middle = left + (seen[1].min() + seen[1].max() + 1) / 2
        bottom = top + seen[0].max() + 1
        solid = rgba[:, :, 3] >= 128
        rows = np.nonzero(solid.any(axis=1))[0]
        strip = rgba[rows[0]:rows[-1] + 1].astype(np.uint16)
        solid = solid[rows[0]:rows[-1] + 1]
        if words[0] == "items":
            cuts = [(0, strip.shape[1])]
            # One picture: where the game's frame is, if of its size.
            if rgba.shape[:2] == original.shape[:2]:
                strip = rgba.astype(np.uint16)
                solid = strip[:, :, 3] >= 128
                cuts = [(0, strip.shape[1])]
        else:
            columns = solid.any(axis=0)
            cuts, x = [], 0
            while x < len(columns):
                if columns[x]:
                    start = x
                    while x < len(columns) and columns[x]:
                        x += 1
                    cuts.append((start, x))
                x += 1
        frames = []
        for x0, x1 in cuts:
            cel = strip[:, x0:x1]
            codes = 0x8000 | cel[:, :, 0] >> 3 | cel[:, :, 1] >> 3 << 5 | cel[:, :, 2] >> 3 << 10
            image = np.where(cel[:, :, 3] >= 128, codes, 0).astype(np.uint16)
            if words[0] == "items" and rgba.shape[:2] == original.shape[:2]:
                frames.append((left, top, image.shape[1], image.shape[0], image))
            else:
                frames.append((int(round(middle - image.shape[1] / 2)), bottom - image.shape[0], image.shape[1], image.shape[0], image))
        name = f"item{index:02d}"
        taken = index in ITEM_TAKEN_LAST and len(frames) > 1
        loop = frames[:-1] if taken else frames
        sets[name] = frames
        if len(loop) > 1:
            moving = [i for i in range(1, len(loop)) for _ in range(ITEM_STEPS)]
            sequences[name] = [0] * max(ITEM_PERIOD - len(moving), 0) + moving
        else:
            sequences[name] = [0]
        sets[name + "t"] = frames[-1:] if taken else [frames[0][:4] + (taken_blue(frames[0][4]),)]
        sequences[name + "t"] = [0]
        rules.append({"frames": (frame,), "palettes": (), "states": ITEM_TAKEN_STATES, "loop": True, "set": name + "t"})
        done.add(index)
        rules.append({"frames": (frame,), "palettes": (), "loop": True, "set": name})
    for index in set(range(table[2])) - done:
        frame = items_export.u32(table[1] + index * 4)
        original = np.array(sprites.draw_frame(frame, sprites.palette(table[3]))).astype(np.uint16)
        left, top = items_export.frame_box(frame)
        codes = np.where(original[:, :, 3] > 0, 0x8000 | original[:, :, 0] >> 3 | original[:, :, 1] >> 3 << 5 | original[:, :, 2] >> 3 << 10, 0)
        name = f"item{index:02d}t"
        sets[name], sequences[name] = [(left, top, codes.shape[1], codes.shape[0], taken_blue(codes))], [0]
        rules.append({"frames": (frame,), "palettes": (), "states": ITEM_TAKEN_STATES, "loop": True, "set": name})
    if sets:
        print("items:", ", ".join(f"{name} {len(frames)}" for name, frames in sets.items()))
    return sets, rules, sequences


# Pictures that go with a frame of the game's, which is drawn as always: each at a place from the point the frame is drawn at, with the frame's depth,
# on the steps the frame is drawn. The boat of the first scene ends 8 pixels past the GBA's left edge, and the view shows where it is cut. The player's
# two pictures are the rest of it, both of the same box, whose right side meets the frames' left one, at x -8, with its first row 27 over the point:
# found by drawing them beside the frames from the ROM, where the hull, its rail and its line go on with no seam, and by the colors of the columns that
# meet. The hull, frame 0x0875FDFC, is in front of the soldiers, depth 0xFFF0, and the far rail, 0x0876037C, behind them, depth 0.
ATTACHED = [
    {"set": "boat", "sheet": "intro barca.png", "frame": 0x0875FDFC, "left": -99, "top": -27},
    {"set": "boatfar", "sheet": "intro barca fondo.png", "frame": 0x0876037C, "left": -99, "top": -27},
]

# The wheels of the train of Mission 3's boss. The layer has them still, and as the train moves four actors (state 0x0806B195), one for each pair of
# wheels the layer has whole, draw them over it, 64 by 16 from 16 over their place: two frames, 2 steps each, of which the first is the layer's own and the
# second the other one, 17 rows under the first in the player's picture of the train (tools/scenery.py, TRAIN: measured, 894 of 894 pixels for each).
# Two of them draw 0x085B8A74 and 0x085B8C82 from 96 before their place, at the cannon's and 224 after it, and two 0x085B8E90 and 0x085BE43A from 48 after
# theirs, at the cannon's and 224 before it; the cannon is at the layer's column 224. The picture has two more pairs, of the ends that the layer lacks: each
# goes with the second frame of the actor of the pair next to it, which "from" tells from the other one that draws that frame.
TRAIN_WHEELS = {"layer_row": 48, "under": 17, "height": 16, "cannon": 224,
                "ends": [{"set": "trainwl", "frame": 0x085BE43A, "from": -224}, {"set": "trainwr", "frame": 0x085B8C82, "from": 224}]}
NO_PLACE = -0x80000000


def train_wheel_sets():
    import scenery
    place = scenery.train_place()
    if place is None:
        return {}, []
    left, top, new, layer = place
    row = top + TRAIN_WHEELS["layer_row"] + TRAIN_WHEELS["under"]
    rgba = np.array(new.crop((0, row, new.width, min(new.height, row + TRAIN_WHEELS["height"]))))
    columns = np.nonzero((rgba[:, :, 3] >= 128).any(axis=0))[0]
    sets, rules = {}, []
    # What is before the layer's middle is the first end's, and the rest the other's.
    middle = left + layer.width // 2
    for spec, mine in zip(TRAIN_WHEELS["ends"], (columns[columns < middle], columns[columns >= middle])):
        if len(mine) == 0:
            continue
        image = codes_of(rgba[:, mine[0]:mine[-1] + 1])
        # From the actor's place: the layer's column, less the cannon's and how far from it the actor is.
        sets[spec["set"]] = [(int(mine[0]) - left - TRAIN_WHEELS["cannon"] - spec["from"], -TRAIN_WHEELS["height"], image.shape[1], image.shape[0], image)]
        rules.append({"frames": (spec["frame"],), "palettes": (), "loop": True, "also": True, "from": spec["from"], "set": spec["set"]})
    return sets, rules


def attached_sets():
    sets, rules, sequences = {}, [], {}
    for spec in ATTACHED:
        path = os.path.join(ART, spec["sheet"])
        if not os.path.exists(path):
            continue
        image = codes_of(np.array(Image.open(path).convert("RGBA")))
        sets[spec["set"]] = [(spec["left"], spec["top"], image.shape[1], image.shape[0], image)]
        sequences[spec["set"]] = [0]
        rules.append({"frames": (spec["frame"],), "palettes": (), "loop": True, "also": True, "set": spec["set"]})
    wheel_sets, wheel_rules = train_wheel_sets()
    for name in wheel_sets:
        sequences[name] = [0]
    sets.update(wheel_sets)
    rules += wheel_rules
    return sets, rules, sequences


def main():
    write_arcade_art()
    write_interface_art()
    write_flame_shot()
    sets = {}
    for name, spec in SETS.items():
        path = os.path.join(ART, spec["sheet"]) if "sheet" in spec else SHEET
        if not os.path.exists(path):
            continue
        pixels = np.array(Image.open(path).convert("RGB"))
        art = (pixels != pixels[0, 0]).any(axis=2) & (pixels != 0).any(axis=2)
        frames = cut_set(name, pixels, art, spec)
        if frames:
            sets[name] = frames
    if "grenade_big" in sets:
        sets["shell_big"] = sets["grenade_big"][SHELL_STARTS:]
    blue = blue_set(sets["grenade_big"]) if "grenade_big" in sets else None
    if blue:
        sets["grenade_blue"] = blue
    for name in ("normal_small", "normal_big"):
        if name in sets:
            sets[name + "_blue"] = lizard_blue(sets[name], SETS[name]["flash"])
    for name in ("normal_small", "normal_medium", "normal_big"):
        if name in sets:
            sets[name + "_water"] = under_water(sets[name])
    item_set, item_rules, item_sequences = item_sets()
    attached_set, attached_rules, attached_sequences = attached_sets()
    item_set.update(attached_set)
    item_rules += attached_rules
    item_sequences.update(attached_sequences)
    if not sets and not item_set:
        if os.path.exists(TARGET):
            os.remove(TARGET)
        return
    sequences = dict(SEQUENCES)
    if "flame" in sets:
        add_flame_sets(sets, sequences)
    if len(sys.argv) > 2 and sys.argv[1] == "--preview":
        preview(sys.argv[2], sets)
    # Hiding the rest of the flame shot only goes with the picture that takes its place.
    rules = [rule for rule in RULES if rule["set"] in sets or (rule["set"] is None and "flame" in sets)]
    # And with that picture the clouds behind are hidden, not redrawn.
    if "flame" not in sets:
        back_sets, back_sequences = flame_back_sets()
        sets.update(back_sets)
        sequences.update(back_sequences)
        rules += FLAME_BACK_RULES
    # The item taken goes first: of two rules alike, the first that fits is drawn.
    rules = item_rules + rules
    sets.update(item_set)
    sequences.update(item_sequences)

    def write_list(values):
        f.write(struct.pack("<I", len(values)) + struct.pack(f"<{len(values)}I", *values))

    with open(TARGET, "wb") as f:
        f.write(b"MSBC" + struct.pack("<I", len(rules)))
        for rule in rules:
            name = rule["set"]
            write_list(rule["frames"])
            write_list(rule["palettes"])
            f.write(struct.pack("<IiIIIiiII", rule.get("scale", 0), rule.get("hflip", -1), 1 if rule.get("once") else 0, 1 if rule.get("loop") else 0, 1 if rule.get("also") else 0,
                                rule.get("from", NO_PLACE), rule.get("way", -1), 1 if rule.get("vehicle") else 0,
                                1 if rule.get("water") else 0))
            write_list(rule.get("states", ()))
            write_list(list(sequences.get(name, range(len(sets[name])))) if name else [])
            f.write(struct.pack("<I", len(sets[name]) if name else 0))
            if not name:
                continue
            for left, top, width, height, image in sets[name]:
                f.write(struct.pack("<hhHH", left, top, width, height))
                f.write(image.astype("<u2").tobytes())
    print("sprite_art:", ", ".join(f"{name} {len(frames)} frames" for name, frames in sets.items()))


if __name__ == "__main__":
    main()
