"""What the editor shows of each thing of the game, from the ROM and the sheets that the game draws in its place: short animations, each frame with its
place from the thing's own, its feet. And the levels, as the game shows them, with the player's palettes and scenery."""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(HERE))
import numpy as np
from PIL import Image

import items_export
import levels
import natives
import sprite_art
import sprites

ROOT = os.path.dirname(os.path.dirname(HERE))
BUILD = os.path.join(ROOT, "build")
TYPES, TYPE_SIZE = 0x083E1880, 0x18
u16 = lambda a: int.from_bytes(sprites.ROM[a - sprites.BASE:a - sprites.BASE + 2], "little")
u32 = sprites.u32
PLAIN = {1: 0x007, 2: 0x008, 3: 0x009}  # The uniforms in yellow, blue and red, whose colors 1 to 10 go to all soldiers, as in soldier_colors.cpp.

# How each type is shown: an animation of its own, by number, drawn from its sheet if there is one, a set of that sheet by name, or frames, each one a list
# of them with the first in front and, if it goes off its place, where. And how many animations' frames at most.
SOLDIERS = {0x0C: 0x09, 0x0D: 0x08, 0x0E: 0x09, 0x0F: 0x28, 0x10: 0x0D, 0x11: 0x0C, 0x12: 0x0D, 0x13: 0x03}
SHOWN = {
    **{kind: ("soldiers.bin", SOLDIERS.get(kind, 0x03)) for kind in range(0x0B, 0x16)},
    0x16: ("mortar.bin", 2), 0x17: ("rifles.bin", 0x0F), 0x18: ("rifles.bin", 4), 0x19: ("rifles.bin", 0),
    **{kind: ("bazookas.bin", 0) for kind in range(0x1A, 0x2C)}, 0x2C: (None, [[0], [1], [2], [1]]),
    **{kind: ("shields.bin", 0) for kind in range(0x2D, 0x32)},
    **{kind: ("bats.bin", 0) for kind in (0x32, 0x33, 0x34, 0x35, 0xD2)},
    # The levels' own, and so the ones placed here, are the kamikazes, the red ones.
    0x36: ("japanese_red.bin", 0), 0x37: ("japanese_red.bin", 0x15), 0x38: ("japanese_red.bin", 0), 0x39: ("japanese_red.bin", 0x15), 0x3A: ("japanese_red.bin", 0),
    **{kind: ("bikers.bin", "wheelie") for kind in range(0x3D, 0x42)},
    0x08: ("divers.bin", "wait"), 0x09: ("floaters.bin", 0), 0x0A: ("floaters.bin", 0),
    0x71: ("natives.bin", 0), 0x72: ("natives.bin", 6), 0x73: ("natives.bin", 0x10), 0xCC: ("squid.bin", 0), 0xCD: ("mine.bin", 0), 0xB7: (None, 98), 0x56: ("minisub.bin", "swim"), 0x57: ("u25u.bin", "idle"),
    **{kind: ("girida.bin", "whole") for kind in range(0x42, 0x46)}, 0x46: ("dicokka.bin", "drive"), 0x4B: ("bradley.bin", "idle"), 0x4E: ("sarubia.bin", "idle"), 0x4F: ("meltyhoney.bin", "whole"), 0x51: ("meltyhoney.bin", "whole"), 0x74: (None, [[0]]),
    0x5C: (None, 0), 0x5D: (None, 2), 0x5E: (None, 4), 0x64: (None, 0), 0xBF: (None, 0), 0xC0: (None, 2), 0xC1: (None, 3), 0x66: (None, 4),
    0x60: ("prisoners.bin", 0x1A),
}
LOOKS_RIGHT = {0x60}  # Whose frames look to the right, where the page takes all to look to the left.


PALETTES = {0xB7: 0x1A0}  # What a type is drawn with, if it is not what its list says.
PARACHUTIST = 0x29
# Which frame stands for it where it does not move, if it is not the first.
STILL = {0x0C: 6, 0x0D: 3, 0x0E: 6, 0x0F: 11, 0x10: 5, 0x11: 5, 0x12: 5, 0x16: 5, 0x37: 4}


def own_colors(palette, color=0):
    """The 16 colors of a palette's id as the game has them now, in a soldier's uniform of that color."""
    colors = [tuple(int(v) for v in c[:3]) for c in sprite_art.palette_with_changes(palette)]
    if color:
        dressed = sprite_art.palette_with_changes(PLAIN[color])
        for entry in range(1, 11):
            colors[entry] = tuple(int(v) for v in dressed[entry][:3])
    return colors


class Sheet:
    """A file of msa::load_sheet, as japanese.write makes it."""

    def __init__(self, path):
        data = open(path, "rb").read()
        cels, slots, sets = struct.unpack_from("<III", data, 4)
        at, self.cels, self.slots, self.sets = 16, [], {}, {}
        for _ in range(cels):
            left, top, width, height = struct.unpack_from("<hhHH", data, at)
            self.cels.append((left, top, np.frombuffer(data, "<u2", width * height, at + 8).reshape(height, width)))
            at += 8 + width * height * 2
        for _ in range(slots):
            place, length, count = struct.unpack_from("<III", data, at)
            self.slots[place] = (length, struct.unpack_from(f"<{count}I", data, at + 12))
            at += 12 + count * 4
        for _ in range(sets):
            name, count = data[at:at + 8].rstrip(b"\0").decode(), struct.unpack_from("<I", data, at + 8)[0]
            self.sets[name] = struct.unpack_from(f"<{count}I", data, at + 12)
            at += 12 + count * 4

    def picture(self, number, colors):
        left, top, codes = self.cels[number]
        table = np.zeros((0x10000, 4), np.uint8)
        rgb5 = codes & 0x7FFF
        out = np.zeros((*codes.shape, 4), np.uint8)
        for channel in range(3):
            value = (rgb5 >> (channel * 5)) & 31
            out[..., channel] = value << 3 | value >> 2
        entries = (codes & 0xC000) == 0x4000
        for entry in range(1, 16):
            out[entries & ((codes & 15) == entry), :3] = colors[entry]
        out[..., 3] = np.where(codes != 0, 255, 0)
        return left, top, Image.fromarray(out, "RGBA")


_sheets = {}


def sheet(name):
    path = os.path.join(BUILD, name)
    if name not in _sheets and os.path.exists(path):
        _sheets[name] = Sheet(path)
    return _sheets.get(name)


def rom_picture(table, parts, colors):
    """Frames of the ROM one over the other, the first in front."""
    placed = []
    for part in parts:
        number, x, y = part if isinstance(part, tuple) else (part, 0, 0)
        frame = u32(table + number * 4)
        left, top = items_export.frame_box(frame)[:2]
        placed.append((left + x, top + y, sprites.draw_frame(frame, [(0, 0, 0, 0)] + [c + (255,) for c in colors[1:16]])))
    return joined(placed)


def joined(placed):
    left, top = min(p[0] for p in placed), min(p[1] for p in placed)
    whole = Image.new("RGBA", (max(p[0] + p[2].width for p in placed) - left, max(p[1] + p[2].height for p in placed) - top))
    for x, y, picture in reversed(placed):
        whole.alpha_composite(picture.convert("RGBA"), (x - left, y - top))
    return left, top, whole


def turned(frames):
    return [(steps, -left - picture.width, top, picture.transpose(Image.FLIP_LEFT_RIGHT)) for steps, left, top, picture in frames]


def frames_of(kind, color=0):
    """(steps of the game, left, top, picture) of each frame of what stands for a type."""
    if kind in (0x62, 0x64, 0x66):
        return hidden(kind, color)
    if kind in (0x69, 0x6A):
        return box(kind)
    if kind in VEHICLES:
        return VEHICLES[kind](kind)
    if kind == PARACHUTIST:  # Under his parachute, which has a palette of its own.
        table = u32(TYPES + kind * TYPE_SIZE)
        man, over = rom_picture(table, [0x59], own_colors(0x00A, color)), rom_picture(table, [0x63], own_colors(0x00B))
        return [(8, *joined([man, over]))]
    if kind not in SHOWN:
        return []
    name, what = SHOWN[kind]
    record = TYPES + kind * TYPE_SIZE
    table, animations, palette = u32(record), u32(record + 4), u16(u32(record + 8) + 4)
    colors, art = own_colors(PALETTES.get(kind, palette), color), sheet(name) if name else None
    if isinstance(what, str):
        if art is not None and what in art.sets:
            return [(2, *art.picture(cel, colors)) for cel in art.sets[what]]
        what = 0
    if isinstance(what, list):
        return [(4, *rom_picture(table, parts, colors)) for parts in what]
    found = []
    for places, shown, length in natives.waits(what, animations):
        if not shown:
            continue
        cels = next((art.slots[place][1] for place in places if place in art.slots), ()) if art is not None else ()
        steps = max(1, length // 2)
        if cels:
            for i, cel in enumerate(cels):
                found.append((max(1, steps * (i + 1) // len(cels) - steps * i // len(cels)), *art.picture(cel, colors)))
        else:
            found.append((steps, *rom_picture(table, [(number, x, y) for _, number, x, y in shown], colors)))
    return turned(found[:24]) if kind in LOOKS_RIGHT else found[:24]


def vehicle(frames, steps=2):
    def made(kind):
        record = TYPES + kind * TYPE_SIZE
        colors = own_colors(u16(u32(record + 8) + 4))
        return [(steps, *rom_picture(u32(record), parts, colors)) for parts in frames]
    return made


def rshobu(kind):
    """Level, with its rotor going round, from the player's sheet."""
    art = sheet("rshobu.bin")
    if art is None:
        return vehicle([[0x10, 0x13], [0x11, 0x13], [0x12, 0x13]], 1)(kind)
    colors, level = own_colors(0x01D), 3
    return [(1, *joined([art.picture(art.sets["rotor"][level * 5 + i], colors), art.picture(art.sets["fly"][level], colors)])) for i in range(5)]


def masknell(kind):
    """From its side, with its rotor going round, from the player's sheet."""
    art = sheet("masknell.bin")
    if art is None:
        return vehicle([[0], [1], [2]], 1)(kind)
    return [(1, *art.picture(cel, own_colors(0x01C))) for cel in art.sets["fly"][:6]]


def eacab(kind):
    """Level, with its missile and its propeller going round, from the player's sheet."""
    art = sheet("eacab.bin")
    if art is None:
        return vehicle([[0, 5], [8, 5], [9, 5]], 1)(kind)
    colors = own_colors(0x01E)
    return [(1, *joined([art.picture(cel, colors), art.picture(art.sets["armed"][4], colors)])) for cel in art.sets["prop"]]


VEHICLES = {
    **{kind: vehicle([[0x0B, 0]]) for kind in (0x43, 0x44)}, 0x45: vehicle([[0x0D, 0]]),
    0x4D: rshobu, 0x55: masknell,
    0x3B: eacab, 0x3C: eacab,
    0xC7: vehicle([[0x34], [0x35], [0x36], [0x37]], 6), 0xC6: vehicle([[5], [6], [7], [8]], 4),
}

CRATE_PALETTE, TRUNK_FRAME, CRATE_FRAME = 0x01A, 41, 0


def box(kind):
    """A crate, from the player's sheet, or a trunk, from the ROM."""
    art, colors = sheet("weapon_fx.bin"), own_colors(CRATE_PALETTE)
    if kind == 0x69 and art is not None and "crate" in art.sets:
        return [(8, *art.picture(art.sets["crate"][0], colors))]
    return [(8, *rom_picture(u32(TYPES + 0x69 * TYPE_SIZE), [TRUNK_FRAME if kind == 0x6A else CRATE_FRAME], colors))]


def hidden(kind, size):
    """Nothing of it is seen in the game: its box, with who is in it."""
    half = (8, 16, 24)[size % 3]
    picture = Image.new("RGBA", (half * 2, half * 2), (255, 200, 61, 60))
    for i in range(half * 2):
        for x, y in ((i, 0), (i, half * 2 - 1), (0, i), (half * 2 - 1, i)):
            picture.putpixel((x, y), (255, 200, 61, 255) if i // 3 % 2 == 0 else (58, 39, 0, 255))
    placed = [(-half, -half, picture)]
    if kind in SHOWN:
        _, left, top, who = frames_of(SITS[kind])[0]
        placed.insert(0, (left, top + 14, who))
    return [(8, *joined(placed))]


SITS = {0x64: 0x5C, 0x66: 0xBF}  # Who is in a hidden place.

# Things that lie there: the kinds of the game's table of items, by the frames of types 0x62 (letters) and 0x69 (food).
LETTERS = {10: 0x0B, 11: 0x0F, 12: 0x0D, 13: 0x11, 14: 0x13, 1: 0, 2: 2, 3: 1, 4: 3, 5: 7, 6: 0x15, 7: 0x16, 8: 0x17, 9: 0x18, 16: 8, 17: 9, 19: 0x0A, 20: 5, 21: 4, 22: 6}
FOOD = {24: 7, 25: 9, 26: 0x0D, 27: 0x21, 28: 0x1B}


STONE = 23
JOINS = 0xFFFF  # Hyakutaro, in place of what a prisoner gives.


# The food of foods.cpp: which picture of its sheet the game's own is, by the place of one of its animations, and the sets of the new ones, in order.
FOOD_ANIMATIONS = {24: 5, 25: 8, 26: 9, 27: 11, 28: 13}
NEW_FOODS = ("apple", "carrot", "single", "pear", "cabbage", "radish", "melon", "meat", "basket", "dimsum", "diet")


THINGS = ("chest", "case", "letter", "bear", "medal", "doll", "poop")  # Those that are its chest for the game, in order, and by their kinds the rest.
OF_THE_SHEET = {18: "norm", 29: "coin", 30: "gemblue", 31: "gemred", 32: "gemyel"}


def madoka():
    """Rumi as she walks, in the colors that prisoners.cpp gives her for Madoka."""
    art, walk = sheet("prisoners.bin"), frames_of(0x60)
    if art is None or "madoka" not in art.sets:
        return walk
    colors = np.array(art.picture(art.sets["madoka"][0], own_colors(0x139))[2])
    made = []
    for steps, left, top, picture in walk:
        pixels = np.array(picture)
        hers = pixels.copy()
        for column in range(colors.shape[1]):
            hers[(pixels == colors[0, column]).all(axis=2)] = colors[1, column]
        made.append((steps, left, top, Image.fromarray(hers)))
    return made


def golden_bat():
    art = sheet("golden_bat.bin")
    return [(2, *art.picture(cel, own_colors(0x023))) for cel in art.sets["fly"]] if art is not None else frames_of(0x33)


def masknell_row():
    """Their leader, with each color of the sheet's "Normal" palette for the "Ringleader"'s, as masknell.cpp has it, and one behind it."""
    art = sheet("masknell.bin")
    if art is None or "red" not in art.sets:
        return masknell(0x55)
    colors = own_colors(0x01C)
    first, second = np.array(art.picture(art.sets["red"][0], colors)[2])
    frames = []
    for i, cel in enumerate(art.sets["fly"][:6]):
        left, top, picture = art.picture(cel, colors)
        pixels = np.array(picture)
        red = pixels.copy()
        for a, b in zip(first, second):
            red[(pixels == a).all(axis=2)] = b
        left_after, top_after, after = art.picture(art.sets["fly"][(i + 2) % 6], colors)
        frames.append((1, *joined([(left, top, Image.fromarray(red)), (left_after + 42, top_after - 12, after)])))
    return frames


def rshobu_missiles():
    """Level, with its launcher out."""
    art = sheet("rshobu.bin")
    if art is None or "launch" not in art.sets:
        return rshobu(0x4D)
    colors, level = own_colors(0x01D), 3
    return [(1, *joined([art.picture(art.sets["rotor"][level * 5 + i], colors), art.picture(art.sets["fly"][level], colors), art.picture(art.sets["launch"][level], colors)])) for i in range(5)]


def gray_u25u():
    art = sheet("u25ugray.bin")
    if art is None or "idle" not in art.sets:
        art = sheet("u25u.bin")
    return [] if art is None else [(1, *art.picture(cel, own_colors(0))) for cel in art.sets["idle"]]


OWN = {"u25ugray": gray_u25u, "madoka": madoka, "goldenbat": golden_bat, "row": masknell_row, "missiles": rshobu_missiles}  # With an icon that is not their type's.


def item(number):
    if number == JOINS:
        art = sheet("prisoners.bin")
        return turned([(8, *art.picture(art.sets["special"][1], own_colors(0x139)))]) if art is not None and "special" in art.sets else [(8, *rom_picture(u32(TYPES + 0x5C * TYPE_SIZE), [0], own_colors(0x139)))]
    foods = sheet("foods.bin")
    if thing := THINGS[number >> 8] if number & 0xFF == 33 else OF_THE_SHEET.get(number):
        return [(8, *foods.picture(foods.sets[thing][0], own_colors(0x050)))] if foods is not None else []
    if number >= 256:
        return [(8, *foods.picture(foods.sets[NEW_FOODS[(number >> 8) - 1]][0], own_colors(0x050)))] if foods is not None else []
    if foods is not None and number in FOOD_ANIMATIONS:
        for places, _, _ in natives.waits(FOOD_ANIMATIONS[number], u32(TYPES + 0x69 * TYPE_SIZE + 4)):
            for place in places:
                if place in foods.slots:
                    return [(8, *foods.picture(foods.slots[place][1][0], own_colors(0x050)))]
    if number == STONE and sheet("stone.bin") is not None:
        art = sheet("stone.bin")
        return [(8, *art.picture(art.sets["capsule"][0], own_colors(0x054)))]
    for base, table in ((0x62, LETTERS), (0x69, FOOD)):
        if number in table:
            record = TYPES + base * TYPE_SIZE
            return [(8, *rom_picture(u32(record), [table[number]], own_colors(0x054 if base == 0x62 else 0x050)))]
    return []


def strip(frames, still=0):
    """All the frames side by side, in boxes of one size with the thing's place at the same point, and what says how to use it."""
    if not frames:
        return None, None
    left, top = min(f[1] for f in frames), min(f[2] for f in frames)
    width, height = max(f[1] + f[3].width for f in frames) - left, max(f[2] + f[3].height for f in frames) - top
    whole = Image.new("RGBA", (width * len(frames), height))
    for i, (_, x, y, picture) in enumerate(frames):
        whole.paste(picture, (i * width + x - left, y - top))
    # What the still one takes of its box, for a list of them to show each as large as it can.
    still = min(still, len(frames) - 1)
    _, x, y, picture = frames[still]
    box = picture.getbbox() or (0, 0, 1, 1)
    return whole, {"w": width, "h": height, "x": -left, "y": -top, "steps": [f[0] for f in frames], "still": still, "face": [box[0] + x - left, box[1] + y - top, box[2] + x - left, box[3] + y - top]}


def draw_level(level):
    """The layers of a level from the back to the front: (record, picture, left, top), in the level's coordinates with Y down from its top."""
    vram, palette, _, _ = levels.video_memory(level)
    palette = levels.changed_palette(level, palette)
    found = []
    for record in sorted(levels.layer_records(level), key=lambda r: -r["priority"]):
        picture, _ = levels.draw_layer(level, record, vram, palette)
        if picture is None:
            continue
        side = levels.side_margin(record)
        painted = os.path.join(BUILD, "scenery", f"{record['regions']:08X}.bin")
        if os.path.exists(painted):
            data = open(painted, "rb").read()
            _, width, height, left, top = struct.unpack_from("<IHHhh", data, 4)
            codes = np.frombuffer(data, "<u2", width * height, 16).reshape(height, width)
            whole = np.array(picture)
            x0, y0 = left + side, top + levels.MARGIN
            ax, ay = max(0, -x0), max(0, -y0)
            x0, y0 = max(0, x0), max(0, y0)
            part = codes[ay:ay + whole.shape[0] - y0, ax:ax + whole.shape[1] - x0]
            here = whole[y0:y0 + part.shape[0], x0:x0 + part.shape[1]]
            drawn = (part & 0x8000) != 0
            for channel in range(3):
                value = (part >> (channel * 5)) & 31
                here[..., channel] = np.where(drawn, value << 3 | value >> 2, here[..., channel])
            here[..., 3] = np.where(drawn, 255, np.where(part == 1, 0, here[..., 3]))
            picture = Image.fromarray(whole)
        found.append((record, picture, -side, -levels.MARGIN))
    return found
