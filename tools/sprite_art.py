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

import sprites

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
SEQUENCES = {
    "grenade_hand": [0, 1, 2, 3, 4, 5, 6, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 26, 26],
}

# Rows of the sheet, top and bottom. sheet: if it is not explosiones.png. widest: anything wider is frames that touch, for all rows or by row. flash: how many frames at the start are the round flash, which goes on the middle of what follows. mirror: see PLACES.
SETS = {
    "normal_small": {"rows": [(5, 46), (49, 84)], "widest": [34, 30], "flash": 2},
    "normal_medium": {"rows": [(89, 143), (149, 204), (211, 232)], "widest": [50, 45, 34], "flash": 2},
    "normal_big": {"rows": [(236, 316), (319, 403), (408, 493), (497, 571)], "widest": 81, "flash": 2},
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
# The frames, the palettes they have to be drawn with (as others are a flash of another color), and the set, or None not to draw them. If they say: the least scale of the game's for this, as the game
# draws a hand grenade's at 0x1C0 and the cannon of the player's tank at 0x200; hflip, 0 or 1 if it has to be that; states, of the actor; and once, if frames that go back are not a new start.
RULES = [
    {"frames": NORMAL, "palettes": (0x03B,), "set": "normal_small"},
    {"frames": NORMAL, "palettes": (0x03B,), "scale": 0x140, "set": "normal_medium"},
    {"frames": NORMAL, "palettes": (0x03B,), "scale": 0x200, "set": "normal_big"},
    {"frames": GRENADE, "palettes": (0x03B,), "set": "grenade_hand"},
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


def mirrored(frames):
    return [(-x - w, y, w, h, image[:, ::-1]) for x, y, w, h, image in frames]


def turned_up(frames):
    """Turned to go up, and centered sideways, as the frames' middle is above the point of the shot."""
    return [(y + 16, -x - w, h, w, np.rot90(image)) for x, y, w, h, image in frames]


def add_flame_sets(sets, sequences):
    """Other ways of the flame shot. Frame 0 is the round flash alone, for the first step, when only the actor that goes ahead has drawn."""
    flame = sets["flame"]
    sets["flame_left"] = mirrored(flame)
    sets["flame_up"] = turned_up(flame)
    sets["flame_flash"] = flame[:1]
    for name in ("flame", "flame_left", "flame_up"):
        sequences[name] = range(1, len(flame))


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


def main():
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
    if not sets:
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

    def write_list(values):
        f.write(struct.pack("<I", len(values)) + struct.pack(f"<{len(values)}I", *values))

    with open(TARGET, "wb") as f:
        f.write(b"MSAX" + struct.pack("<I", len(rules)))
        for rule in rules:
            name = rule["set"]
            write_list(rule["frames"])
            write_list(rule["palettes"])
            f.write(struct.pack("<IiI", rule.get("scale", 0), rule.get("hflip", -1), 1 if rule.get("once") else 0))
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
