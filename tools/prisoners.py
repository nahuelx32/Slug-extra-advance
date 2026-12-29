"""The old prisoners, Hyakutaro among them, and Rumi, from the player's sheet, for src/mods/prisoners.cpp: build/prisoners.bin.

art/sprites/REHENES.png is Gussprint's rip of the arcade's: credit in CREDITS.md. Its first part has the GBA's 95 frames (0x085FFE58), nearly pixel by
pixel in their shapes, looking the other way but for those tied, with the pictures between them that the GBA leaves out. The scholar and the president,
under them, are in no part of this game.

  python -I tools/prisoners.py [--preview OUT.gif or OUT.png]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape
import japanese  # Which puts Pillow and numpy in reach.
import natives
import weapon_fx
from by_shape import r
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "REHENES.png")
TARGET = os.path.join(ROOT, "build", "prisoners.bin")
FRAMES_AT, ANIMATIONS_AT = 0x085FFE58, 0x085F133C

# Top, bottom, where each picture starts and the last one ends, and whether it looks the other way.
ROWS = {
    "sit": (18, 53, [6, 39, 73, 112, 152, 198, 239, 282, 327, 371], False),
    "hang": (67, 121, [6, 30, 52, 74, 95, 117], False),
    "rope": (58, 106, [176, 182, 188, 194, 205, 220, 238, 256], False),
    "coil": (108, 139, [118, 148, 184, 226, 269], False),
    "stub": (107, 139, [270, 277, 286, 294, 299], False),
    "fall": (77, 121, [302, 337, 369, 410, 444, 473], False),
    "tree": (142, 191, [6, 42, 79, 117, 154, 193, 234, 276, 324], False),
    "loose": (194, 241, [6, 54, 105], False),
    "loose2": (194, 241, [103, 152], False),
    "trunk": (194, 241, [152, 177, 208, 246, 289, 340, 386, 434], False),
    "walk": (245, 287, [6, 42, 79, 111, 135, 157, 183, 216, 244, 269, 294, 327, 362], True),
    "give": (398, 437, [6, 29, 54, 82, 110, 134, 158, 194, 237, 284, 329, 373], True),
    "salute": (439, 480, [6, 30, 55, 82, 116, 151, 182, 215, 250, 291, 315, 339, 368, 402, 430], True),
    "run": (482, 525, [6, 46, 87, 122, 163, 208, 247, 286, 330], True),
    "look": (539, 575, [6, 46, 85, 123, 161, 201, 240], True),
    "blast": (577, 614, [6, 36, 67, 99, 122, 147, 175, 207, 239, 276, 312, 352, 385], True),
    "burst": (571, 614, [386, 473, 562], True),
    "blast2": (619, 649, [6, 97, 189, 282, 376, 470, 562], True),
    "ball": (651, 670, [6, 35, 57], True),
    "kick": (671, 720, [6, 36, 65, 92, 120, 148, 169, 199, 229, 264, 303, 342, 374], True),
    "rumi": (733, 774, [6, 46, 85, 123, 164, 210, 256, 305, 346, 385, 424, 465, 508, 554], False),
    "rumib": (776, 815, [6, 54, 100, 140], False),
    "light": (818, 859, [6, 46, 84, 122, 161, 203, 247, 293, 332, 370, 407, 445, 484, 525, 568], False),
    "lightb": (862, 900, [6, 48, 85], False),
    "trip": (902, 940, [6, 54, 105, 159, 212, 261, 310, 360, 411, 458, 502, 540], False),
    "stand": (942, 983, [6, 44, 81, 116, 145], False),
    "dash": (987, 1027, [6, 45, 94, 143, 194, 244, 293, 342, 393, 442], False),
}
ERASED = [(338, 580, 352, 592), (272, 609, 276, 618), (347, 609, 351, 618)]  # The asterisk of a note, and the ends of the line under it.

FRAMES = {
    **{i: ("walk", 2 * i) for i in range(6)}, 0x06: ("give", 0), 0x07: ("give", 2), 0x08: ("give", 4), 0x09: ("give", 7), 0x0A: ("give", 9), 0x0B: ("give", 10),
    0x0C: ("sit", 0), 0x0D: ("sit", 1), 0x0E: ("sit", 2), 0x0F: ("sit", 5), 0x10: ("sit", 6), 0x11: ("sit", 7), 0x12: ("hang", 0), 0x13: ("hang", 2),
    0x14: ("hang", 4), 0x15: ("coil", 0), 0x16: ("coil", 2), 0x17: ("fall", 0), 0x18: ("fall", 2), 0x19: ("fall", 4), 0x1A: ("rope", 0), 0x1B: ("rope", 1),
    0x1C: ("stub", 1), 0x1D: ("rope", 3), 0x1E: ("rope", 6), 0x1F: ("tree", 0), 0x20: ("tree", 3), 0x21: ("tree", 2), 0x22: ("loose", 0), 0x23: ("loose2", 0),
    0x24: ("trunk", 0), 0x25: ("trunk", 2), 0x27: ("trunk", 6), 0x28: ("run", 0), 0x29: ("run", 2), 0x2A: ("run", 4), 0x2B: ("run", 6),
    0x2C: ("salute", 0), 0x2D: ("salute", 1), 0x2E: ("salute", 3), 0x2F: ("salute", 4), 0x30: ("salute", 6), 0x31: ("salute", 8), 0x32: ("salute", 10),
    0x33: ("salute", 12), 0x34: ("blast", 0), 0x35: ("blast", 2), 0x36: ("blast", 4), 0x37: ("blast", 6), 0x38: ("blast", 8), 0x39: ("blast", 9),
    0x3A: ("burst", 0), 0x3B: ("blast2", 0), 0x3C: ("blast2", 2), 0x3D: ("blast2", 4), 0x3E: ("look", 0), 0x3F: ("look", 2), 0x40: ("look", 4),
    **{0x43 + i: ("rumi", 2 * i) for i in range(7)}, 0x4A: ("rumib", 1), **{0x4B + i: ("light", 2 * i) for i in range(7)}, 0x52: ("lightb", 0),
    **{0x53 + i: ("trip", 2 * i) for i in range(6)}, 0x59: ("stand", 1), 0x5A: ("stand", 3), 0x5B: ("dash", 1), 0x5C: ("dash", 3), 0x5D: ("dash", 5),
    0x5E: ("dash", 7),
}
SITTING = r("sit", 0, 4) + r("sit", 3, 1)
WALKING = r("walk", 0, 11)
THROWS = ([r("blast", 0, 1), r("blast", 2, 3), r("blast", 4, 5), r("blast", 6, 7), r("blast", 8, 8), r("blast", 9, 10) * 3 + r("blast", 9, 9) + r("blast", 11, 11),
           r("burst", 0, 1), r("blast2", 0, 1), r("blast2", 2, 3), r("blast2", 4, 4), r("blast2", 5, 5)])
# Rumi steps by what she weighs, so each of the pictures of a round goes half of the GBA's one.
RUMI = [r("rumi", 2 * i, 2 * i + 1) for i in range(6)] + [[("rumi", 12), ("rumib", 0)], r("rumib", 1, 2)]
LIGHT = [r("light", 2 * i, 2 * i + 1) for i in range(7)] + [r("lightb", 0, 1)]
# Hyakutaro by the player's clip of 2026-12-28, a picture for each step: hyakutaro.cpp shows them by its own count. Where the kick's go is from there too, as the GBA has none of it.
THROW = r("blast", 0, 0) + r("blast", 1, 1) * 3 + sum((r("blast", i, i) * 2 for i in range(2, 9)), []) + r("blast", 9, 10) * 11 + r("blast", 11, 11) * 2 + r("burst", 0, 1) + r("blast2", 0, 5) + \
    r("give", 1, 1) + r("blast", 2, 2) * 3
KICK = sum((r("kick", i, i) * (1 if i in (4, 5, 6) else 2) for i in range(12)), [])
LOOK = r("look", 0, 0) * 15 + r("look", 1, 1) * 3 + r("look", 2, 2) * 2 + r("look", 3, 3) * 2 + r("look", 4, 4) * 3 + r("look", 5, 5) * 10 + [("look", i) for i in (4, 3, 2, 1)]
KICK_AT = [(-11, -36), (-11, -35), (-10, -33), (-14, -41), (-10, -42), (-10, -44), (-16, -46), (-12, -47), (-10, -45), (-14, -44), (-13, -41), (-13, -37)]
# And those of what he throws, measured there too: from the fifth on, up to 3 pixels further back than the GBA has them.
THROW_AT = {("blast", 5): (-13, -32), ("blast", 6): (-20, -31), ("blast", 7): (-18, -30), ("blast", 8): (-19, -30), ("blast", 9): (-20, -29), ("blast", 10): (-20, -29), ("blast", 11): (-18, -29),
            ("burst", 0): (-19, -42), ("burst", 1): (-19, -37), **{("blast2", i): (-19, -29) for i in range(6)}}
BALL_WAYS = 16  # Of half a turn, as the other half is the same.
# For the tally of a mission (score.cpp): each of the two who are no prisoners, he with his ball in his hands, as he looks like any other old one without it.
SPECIAL = {"rumi": ("rumi", 2), "hyakutaro": ("blast", 9)}
# Madoka is Rumi in other colors, which the sheet has beside hers, each in its place: two rows of eight squares, the first of each at these.
SWATCHES, SWATCH_ROWS, SWATCH_APART, SWATCH_COUNT = {"rumi": 455, "madoka": 504}, (998, 1003), 5, 8
ANIMATIONS = {
    0x00: SITTING, 0x01: SITTING, 0x02: r("hang", 0, 4) + r("hang", 3, 1), 0x03: [r("rope", 0, 0), r("rope", 1, 1), r("rope", 2, 2), r("rope", 1, 1)],
    0x04: r("tree", 0, 3), **{n: r("sit", 5, 8) for n in range(5, 9)}, 0x09: [r("stub", 1, 1), r("coil", 0, 1), r("coil", 2, 3)],
    0x0A: [r("rope", 3, 4), r("rope", 5, 6)], 0x0B: [r("loose", 0, 1), r("loose2", 0, 0)], 0x0C: r("trunk", 0, 6),
    0x0D: WALKING, 0x0E: WALKING, 0x0F: WALKING, 0x10: [r("give", 0, 1), r("give", 2, 3), r("give", 4, 5), r("give", 6, 7), r("give", 8, 9), r("give", 10, 10)],
    0x11: [r("fall", 0, 1), r("fall", 2, 2), r("fall", 3, 4)], 0x12: r("run", 0, 7),
    0x13: [r("salute", 0, 0), r("salute", 1, 2), r("salute", 3, 3), r("salute", 4, 5), r("salute", 6, 7), r("salute", 8, 8),
           r("salute", 9, 9) + r("salute", 10, 10) * 8 + r("salute", 11, 11), r("salute", 12, 13)],
    0x14: THROWS, 0x15: THROWS, 0x16: THROWS, 0x17: THROWS, 0x18: [r("look", 0, 1), r("look", 2, 3), r("look", 4, 5)], 0x19: None,
}


def main():
    if not by_shape.ready(SHEET, TARGET, os.path.abspath(__file__), "prisoners"):
        return
    cut = by_shape.Cut(SHEET, (255, 255, 255), ROWS, FRAMES, FRAMES_AT, ERASED, measured={**THROW_AT, **{("kick", i): place for i, place in enumerate(KICK_AT)}})
    # The ball of what Hyakutaro throws, larger than the GBA's, on the same middle.
    left, top, image = natives.rom_frame(0x41, table=FRAMES_AT)
    for i in range(2):
        picture = cut.cels["ball", i][2]
        cut.cels["ball", i] = (left + (image.shape[1] - picture.shape[1]) // 2, top + (image.shape[0] - picture.shape[0]) // 2, picture)
        # And turned to where it goes, on its own place, as in the arcade.
        weapon_fx.at_angles(cut.cels, f"ball{i}", 0, (-(picture.shape[1] // 2), -(picture.shape[0] // 2)), picture)
    balls = [(f"ball{i}", n * weapon_fx.TURN // (2 * BALL_WAYS)) for i in range(2) for n in range(BALL_WAYS)]
    animations = dict(ANIMATIONS)
    for number, lists in ((0x1A, RUMI), (0x1B, RUMI), (0x1C, RUMI), (0x1D, RUMI), (0x1E, LIGHT)):
        if len(natives.waits(number, ANIMATIONS_AT)) == len(lists):
            animations[number] = lists
        else:
            print(f"{number:X}: {[(hex(d[-1][1]) if d else None, l) for _, d, l in natives.waits(number, ANIMATIONS_AT)]}")
    animations[0x1F] = [r("trip", 0, 1), r("trip", 2, 3), r("trip", 4, 5), r("trip", 6, 7)]
    animations[0x20] = [r("trip", 8, 9), r("trip", 10, 10) + r("stand", 0, 0), r("stand", 1, 1), r("stand", 2, 2) + r("stand", 3, 3) * 9]
    animations[0x19] = [r("ball", 0, 0)]
    animations[0x21] = r("dash", 1, 8)
    # As a picture of two rows, hers under Rumi's.
    sheet = np.array(Image.open(SHEET).convert("RGBA"))
    colors = np.array([[sheet[y, left + i * SWATCH_APART] for y in SWATCH_ROWS for i in range(SWATCH_COUNT)] for left in SWATCHES.values()])
    cut.cels["madoka", 0] = (0, 0, japanese.codes_of(colors, np.ones(colors.shape[:2], bool)))
    cut.write(TARGET, animations, ANIMATIONS_AT, FRAMES, {"ball": r("ball", 0, 1), "special": [SPECIAL["rumi"], SPECIAL["hyakutaro"]], "rumiwalk": sum(RUMI, []), "rumilite": sum(LIGHT, []), "madoka": [("madoka", 0)],
                                                            "balls": balls, "hythrow": THROW, "hykick": KICK, "hylook": LOOK, "hywalk": sum((r("walk", i, i) * 3 for i in range(12)), []), "hyturn": r("give", 0, 0)}, "prisoners")
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        cut.animated(out) if out.endswith(".gif") else cut.strips(out)


if __name__ == "__main__":
    main()
