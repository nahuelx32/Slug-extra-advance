"""Tyra as in the arcade, from the player's sheet, for src/mods/tyra.cpp: build/tyra.bin.

art/sprites/aliados/tyra full.png is all of the arcade's animations of Fio, drawn anew as Tyra in the colors of the game's palette for her, 003, so every
pixel is kept as its entry and follows palettes.txt, as do her blinks. A soldier is two actors' worth of frames, the legs and what is over them, or a
whole one when crouched, and all of them are in her table (0x08456C64, 316). The game has about half of the arcade's frames, the same ones at the same
places, which says where each picture goes, by the pixels of the same entry. It is done in batches, and what is not here stays the GBA's.

Batch 1: all the legs, and what she does with the pistol, a grenade and the knife, standing, in the air and crouched.

  python -I tools/tyra.py [--preview OUT.gif or OUT.png] [--check]
"""
import functools
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape
from by_shape import r

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "aliados", "tyra full.png")
TARGET = os.path.join(ROOT, "build", "tyra.bin")
FRAMES_AT, ANIMATIONS_AT = 0x08456C64, 0x08431660
BACK = (153, 217, 234)
# Entries 1 to 15 in the sheet.
SHADES = [(248, 248, 232), None, None, (160, 144, 96), (112, 88, 48), (64, 40, 16), (24, 8, 0), (248, 208, 128), (216, 152, 72), (144, 88, 8), (40, 16, 8),
          (248, 216, 208), (184, 128, 128), (224, 48, 48), (136, 24, 24)]

# Top, bottom, where each picture starts and the last one ends. The fire that leaves the pistol is apart from it in some, and goes with it.
ROWS = {name: (top, bottom, starts, False) for name, (top, bottom, starts) in {
    "idle": (77, 103, [10, 43, 76, 109, 142]), "legs": (77, 103, [142, 162]),
    "run": (320, 349, [10, 42, 74, 106, 138, 170, 203, 236, 269, 303, 336, 367, 394]), "runlegs": (354, 380, [10, 37, 67, 99, 129, 151, 174, 200, 231, 266, 295, 318, 338]),
    "falllegs": (354, 380, [99, 129, 151]),  # Two of those, which the arcade also has at the end of a jump ahead, further ahead.
    "start": (477, 511, [10, 44, 78, 112, 142]), "turn": (516, 552, [10, 29]),
    "jump": (641, 668, [10, 44, 79, 114, 149, 183, 211]), "jumplegs": (708, 739, [10, 37, 64, 91, 119, 148, 175]),
    "leap": (744, 778, [10, 39, 72, 109, 142, 170, 193]), "leaplegs": (783, 806, [10, 43, 78, 116, 151, 186, 212]),
    "fire": (811, 838, [10, 63, 119, 175, 209, 243, 281, 319, 357, 394, 424]),
    "reload": (875, 919, [10, 47, 81, 114, 157, 200, 244, 288, 327, 366, 406, 444, 480, 516, 556, 596, 648, 704, 756, 813, 872, 920]),
    "grenade": (924, 953, [10, 45, 83, 119, 150, 181, 210]), "knife": (958, 1004, [10, 37, 68, 116, 167, 215, 257]),
    "slash": (1009, 1042, [10, 37, 67, 104, 157, 203, 250, 291, 320, 348]), "draw": (1207, 1240, [10, 40, 71, 104, 138, 173, 206, 237, 270, 309, 341]),
    "tilt": (1245, 1267, [10, 47, 78]), "up": (1272, 1295, [10, 39, 68, 98, 123]), "fireup": (1377, 1441, [10, 34, 59, 83, 107, 131, 154, 179, 207, 234, 258]),
    "duck": (1504, 1544, [10, 44, 77, 112]), "low": (1549, 1574, [10, 50, 90, 130, 165]), "crawl": (1579, 1604, [10, 49, 86, 123, 159, 199, 238, 271]),
    "lowturn": (1609, 1634, [10, 34]), "lowfire": (1639, 1668, [10, 66, 123, 180, 215, 250, 290, 330, 370, 409, 444]),
    "lowgren": (1706, 1734, [10, 50, 91, 130, 168, 206, 241]), "lowknife": (1808, 1848, [10, 51, 91, 130, 178, 229, 277, 319]),
    "lowslash": (1853, 1885, [10, 38, 68, 105, 158, 207, 257, 301, 330, 358]), "lowdraw": (1991, 2019, [10, 42, 75, 109, 143, 178, 212, 245, 282]),
    "todown": (2084, 2121, [10, 37, 60, 78]), "down": (2126, 2163, [10, 37, 60, 78]), "firedown": (2168, 2226, [10, 33, 56, 79, 106, 129, 147]),
}.items()}

FRAMES = {
    0x00: ("idle", 0), 0x01: ("idle", 1), 0x02: ("idle", 2), 0x03: ("legs", 0), 0x04: ("fire", 0), 0x05: ("fire", 1), 0x06: ("fire", 3),
    0x07: ("up", 0), 0x08: ("up", 1), 0x09: ("up", 2), 0x0A: ("fireup", 0), 0x0B: ("fireup", 1), 0x0C: ("fireup", 4), 0x0D: ("fireup", 8),
    0x0E: ("low", 0), 0x0F: ("low", 1), 0x10: ("low", 2), 0x11: ("crawl", 0), 0x12: ("crawl", 2), 0x13: ("crawl", 4), 0x14: ("crawl", 6),
    0x15: ("duck", 0), 0x16: ("duck", 1), 0x17: ("duck", 2), 0x18: ("run", 0), 0x19: ("run", 2), 0x1A: ("run", 4), 0x1B: ("run", 6), 0x1C: ("runlegs", 0), 0x1D: ("runlegs", 2),
    0x1E: ("runlegs", 4), 0x1F: ("runlegs", 6), 0x20: ("run", 8), 0x21: ("run", 11), 0x22: ("runlegs", 8), 0x23: ("runlegs", 10),
    0x28: ("lowturn", 0), 0x29: ("turn", 0), 0x2A: ("start", 1), 0x2B: ("start", 2), 0x2C: ("jump", 0), 0x2D: ("jumplegs", 0), 0x2E: ("jump", 4), 0x2F: ("jump", 5),
    0x30: ("jumplegs", 4), 0x31: ("jumplegs", 5), 0x32: ("leap", 0), 0x33: ("leap", 1), 0x3D: ("leaplegs", 0), 0x41: ("leaplegs", 2), 0x42: ("leap", 5), 0x43: ("leaplegs", 5),
    0x44: ("tilt", 0), 0x45: ("tilt", 1), 0x46: ("run", 0), 0x47: ("run", 2), 0x48: ("run", 4), 0x49: ("run", 6), 0x4A: ("run", 8), 0x4B: ("run", 10),
    0x4C: ("runlegs", 0), 0x4D: ("runlegs", 2), 0x4E: ("runlegs", 4), 0x4F: ("runlegs", 6), 0x50: ("runlegs", 8), 0x51: ("runlegs", 10),
    0x76: ("grenade", 0), 0x77: ("grenade", 1), 0x78: ("grenade", 2), 0xA7: ("knife", 0), 0xA8: ("knife", 2), 0xA9: ("knife", 3), 0xAA: ("knife", 5),
    0xAB: ("lowknife", 3), 0xAC: ("lowknife", 4), 0xAD: ("lowknife", 6), 0xAE: ("draw", 3), 0xAF: ("draw", 6), 0xB0: ("draw", 8),
    0xB1: ("lowgren", 0), 0xB2: ("lowgren", 1), 0xB3: ("lowgren", 2), 0xB4: ("lowgren", 4), 0xB5: ("lowgren", 5),
    0xB8: ("lowfire", 0), 0xB9: ("lowfire", 1), 0xBA: ("lowfire", 4), 0xBB: ("lowfire", 6),
    0xCC: ("down", 2), 0xCD: ("firedown", 0), 0xCE: ("firedown", 1), 0xCF: ("firedown", 3), 0xD0: ("firedown", 4), 0xD1: ("firedown", 5), 0xDD: ("todown", 0), 0xDE: ("todown", 1),
    0xE6: ("lowdraw", 0), 0xE7: ("lowdraw", 2), 0xE8: ("lowdraw", 3), 0xE9: ("lowdraw", 7), 0xF1: ("slash", 0), 0xF2: ("slash", 1), 0xF3: ("slash", 2), 0xF4: ("slash", 3), 0xF5: ("slash", 4),
    0xFB: ("lowslash", 0), 0xFC: ("lowslash", 1), 0xFD: ("lowslash", 3), 0xFE: ("lowslash", 4),
    0x122: ("reload", 0), 0x123: ("reload", 2), 0x124: ("reload", 4), 0x125: ("reload", 6), 0x126: ("reload", 8), 0x127: ("reload", 10), 0x128: ("reload", 12),
}


# Left and top as in the arcade, where the GBA's frame of a picture is none or a few pixels away: measured in the player's clip of Fio of 2026-12-23, whose
# pictures are cut as hers, by finding each one in it, next to the legs that are on screen with it.
MEASURED = {
    ("fire", 2): (-7, -18), ("lowfire", 2): (-13, -27), ("lowfire", 3): (-13, -28), ("fireup", 9): (-7, -21), ("jump", 0): (-18, -23), ("runlegs", 3): (-17, -26),
    **{("jumplegs", i): (-11, -31) for i in range(2, 6)}, **{("firedown", i): (-10, -17) for i in range(6)}, **{("down", i): (-10, -17) for i in range(3)},
    ("todown", 0): (-11, -17), ("todown", 1): (-10, -17), ("todown", 2): (-10, -17),
    ("leap", 0): (-12, -19), ("leap", 1): (-13, -19), ("leap", 2): (-17, -19), ("leap", 3): (-14, -19), ("leap", 4): (-15, -20), ("leap", 5): (-14, -20),
    ("leaplegs", 0): (-10, -23), ("leaplegs", 1): (-11, -23), ("leaplegs", 2): (-13, -23), ("leaplegs", 3): (-13, -23), ("leaplegs", 4): (-15, -23), ("leaplegs", 5): (-14, -24),
    ("falllegs", 0): (-14, -27), ("falllegs", 1): (-11, -27),
}


def one(name, *numbers):
    return [(name, i) for i in numbers]


# The arcade shows the first three a step each and the rest two or more, for 18 steps, where the GBA has 13, or 9 for a shot that goes on.
SHOT = [one("fire", 0), one("fire", 1)]
LOW_SLASH = [one("lowslash", 0), one("lowslash", 1), one("lowslash", 3), one("lowslash", 4, 5, 5), one("lowslash", 5), one("lowslash", 6, 7), one("lowslash", 8)]
# Those that are not here show the frames above one by one, and the GBA's own where there is none.
ANIMATIONS = {
    0x01: [one("idle", i) for i in range(4)], 0x03: [one("up", i) for i in range(4)],
    0x0D: SHOT + [one("fire", 2, 3, 3, 4, 4, 5, 5), one("fire", 6, 7, 8, 9)], 0x0E: SHOT + [one("fire", 2, 3, 3, 4, 5, 6, 8)],
    **{n: [one("fireup", 0), one("fireup", 1), one("fireup", 2, 3, 3, 4, 4, 5), one("fireup", 6, 7, 8, 9)] for n in (0x17, 0x18)},
    0x24: [one("grenade", 0), one("grenade", 1), one("grenade", 2), one("grenade", 3, 4), one("grenade", 5, 5, 5, 5), one("idle", 3)],
    0x26: [one("knife", 0, 1), one("knife", 2), one("knife", 3), one("knife", 4) + one("knife", 5) * 11, one("knife", 1)],
    0x28: [one("slash", 0), one("slash", 1), one("slash", 2), one("slash", 3), one("slash", 4), one("slash", 5), one("slash", 6), one("slash", 7), one("slash", 8)],
    0x2C: [r("run", 4, 5), r("run", 6, 7), r("run", 8, 9), r("run", 10, 11), r("run", 0, 1), r("run", 2, 3)],
    # The arcade's row plays from its end: the arms go up as she does, are up at the top, and come down with her.
    0x2E: [one("jump", 5, 4, 3), one("jump", 2, 1, 0, 0), one("jump", 0, 0, 1), one("jump", 1, 1, 2, 2), one("jump", 3, 4, 5)],
    0x30: [one("leap", 0), one("leap", 0, 1), one("leap", 1, 1, 2), one("leap", 2, 2, 2, 3), one("leap", 3), one("leap", 3), one("leap", 4), one("leap", 4)] + [one("leap", 5)] * 4,
    0x38: [one("firedown", 0), one("firedown", 1), one("firedown", 2, 2, 3, 3, 4, 5)],
    0x40: [one("draw", 2, 3), one("draw", 5, 6), one("draw", 7), one("draw", 8, 8, 9, 9), one("tilt", 0)],
    0x41: [r("reload", 0, 1), r("reload", 2, 3), r("reload", 4, 5), r("reload", 6, 7), r("reload", 8, 9), r("reload", 10, 11), one("reload", 12, 13, 15, 16, 17, 18, 19), one("reload", 20)],
    0x50: [r("runlegs", i, i + 1) for i in range(0, 12, 2)], 0x51: [r("runlegs", i, i + 1) for i in (4, 6, 8, 10, 0, 2)],
    0x56: [r("runlegs", i + 1, i) for i in range(10, -2, -2)], 0x4F: [[], [], [], []] + [r("runlegs", i, i + 1) for i in range(0, 12, 2)],
    0x52: [one("jumplegs", 0, 0, 1), one("jumplegs", 1, 2, 3, 4), one("jumplegs", 5), one("jumplegs", 4), one("jumplegs", 3, 1, 0)],
    0x54: [one("leaplegs", 0), one("leaplegs", 0, 1), one("leaplegs", 2), one("leaplegs", 2), one("leaplegs", 2), one("leaplegs", 3), one("leaplegs", 3), one("leaplegs", 4),
           one("leaplegs", 4), one("leaplegs", 5), one("leaplegs", 5), one("leaplegs", 5), one("falllegs", 0), one("falllegs", 1)],
    0x5B: [one("low", i) for i in range(4)], 0x5D: [r("crawl", 0, 1), r("crawl", 2, 3), r("crawl", 4, 5), one("crawl", 6)],
    0x61: [one("lowfire", 0), one("lowfire", 1), one("lowfire", 2, 3, 3, 4, 5, 6, 7), one("lowfire", 8, 9)],
    0x67: [one("lowgren", 0), one("lowgren", 1), one("lowgren", 2), one("lowgren", 3, 4, 4), one("lowgren", 5)],
    0x69: [one("lowknife", 0), one("lowknife", 1), one("lowknife", 3), one("lowknife", 4), one("lowknife", 5, 6, 6), one("lowknife", 6), one("lowknife", 2, 1), one("lowknife", 0)],
    0x6B: LOW_SLASH, 0x6D: LOW_SLASH, 0x79: [one("start", 0, 1, 2, 2), one("start", 3), one("start", 2)],
    **{n: [r("lowdraw", 0, 1), r("lowdraw", 2, 3), r("lowdraw", 4, 5), one("lowdraw", 6, 7, 7)] for n in range(0x6F, 0x73)},
}
ANIMATION_COUNT = 0x94


def main():
    if not by_shape.ready(SHEET, TARGET, os.path.abspath(__file__), "tyra"):
        return
    # Her hair is not the GBA's, so it does not count for where a picture goes.
    place = functools.partial(by_shape.entry_place, left_out=(14, 15))
    cut = by_shape.Cut(SHEET, BACK, ROWS, FRAMES, FRAMES_AT, shades=[shade or (-1, -1, -1) for shade in SHADES], place=place, measured=MEASURED)
    cut.write(TARGET, {n: ANIMATIONS.get(n) for n in range(ANIMATION_COUNT) if n != 0x8F}, ANIMATIONS_AT, FRAMES, {}, "tyra")
    if "--check" in sys.argv:
        print({name: [cut.cels[name, i][:2] for i in range(len(row[2]) - 1)] for name, row in ROWS.items()})
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        cut.colors = [(0, 0, 0)] + [shade or (0, 0, 0) for shade in SHADES]
        numbers = [n for n in ANIMATIONS if n in cut.shown]
        cut.animated(out, (-40, -60, 50, 24), 8, 2, numbers) if out.endswith(".gif") else cut.strips(out, numbers, (-40, -60, 50, 24))


if __name__ == "__main__":
    main()
