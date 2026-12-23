"""The poison maggots of Mission 3 and the Dungeon, from the player's sheet, for src/mods/maggots.cpp: build/maggots.bin.

art/sprites/29137.png is Goemar's rip of the arcade's, by its own banner: credit in CREDITS.md. It has 56 of the GBA's 66 frames (0x087A603C) pixel by
pixel, in the same colors, with those between them, and a picture for each way the ground leans and for each eighth of a quarter turn as one rolls, where
the GBA turns one of its own. The ten that are left are the gas, pink on the GBA and fire in the sheet: they stay the game's until the player brings it.

  python -I tools/maggots.py [--preview OUT.gif or OUT.png]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape
from by_shape import r

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "29137.png")
TARGET = os.path.join(ROOT, "build", "maggots.bin")
FRAMES_AT, ANIMATIONS_AT = 0x087A603C, 0x087A0E7C

ROWS = {
    "crawl": (3, 12, [457, 481, 507, 530, 553, 575, 598, 618, 632], False),
    "down": (65, 77, [461, 485, 509, 531, 552, 574, 597, 618, 632], False), "up": (86, 97, [462, 485, 509, 532, 555, 577, 598, 618, 632], False),
    "roll": (160, 177, [2, 25, 47, 69, 90, 110, 129, 148, 165, 180, 198, 216, 235, 256, 278, 299, 320, 343, 365, 387, 408, 428, 446, 463, 478, 494, 511, 529,
                        549, 571, 592, 615, 632], False),
    "leap": (189, 204, [270, 296, 323, 349, 372, 394, 415, 436, 457, 480, 503, 525, 547, 568, 591, 615, 632], False),
    "rise": (213, 245, [91, 115, 138, 162, 186, 209, 232, 256, 280, 302, 322, 343], False),
    "burst": (309, 356, [71, 94, 118, 142, 171, 207, 247, 289, 332, 377, 426, 478, 534, 589, 628], False),
    "squash": (412, 433, [77, 102, 137, 178, 221, 269, 322, 378, 431, 485, 540, 591, 630], False),
    "pop": (456, 504, [92, 112, 132, 155, 190, 231, 278, 338, 399, 457, 518, 583, 630], False),
    "pile": (524, 550, [44, 85, 127, 167, 208, 247, 286, 324, 365, 405, 443, 482, 521, 561, 601, 632], False),
    "curl": (599, 614, [390, 413, 434, 455, 473, 490, 505, 523, 544, 567, 589, 613, 632], False),
}
FRAMES = {
    0x05: ("crawl", 0), 0x06: ("crawl", 2), 0x07: ("crawl", 4), 0x08: ("crawl", 6), 0x0C: ("roll", 8), 0x0D: ("rise", 0), 0x0E: ("rise", 2), 0x0F: ("rise", 4),
    0x10: ("rise", 6), 0x11: ("rise", 8), 0x12: ("rise", 10), 0x1A: ("burst", 0), 0x1B: ("burst", 2), 0x1C: ("burst", 4), 0x1D: ("burst", 6),
    0x1E: ("burst", 8), 0x1F: ("burst", 10), 0x20: ("pop", 0), 0x21: ("pop", 2), 0x22: ("pop", 4), 0x23: ("pop", 5), 0x24: ("pop", 7), 0x25: ("pop", 9),
    0x26: ("leap", 15), 0x27: ("leap", 1), 0x28: ("leap", 3), 0x29: ("leap", 5), 0x2A: ("leap", 7), 0x2B: ("leap", 9), 0x2C: ("leap", 11), 0x2D: ("leap", 13),
    0x2E: ("squash", 0), 0x2F: ("squash", 2), 0x30: ("squash", 4), 0x31: ("squash", 6), 0x32: ("squash", 8), 0x33: ("squash", 10),
    0x34: ("pile", 0), 0x35: ("pile", 2), 0x36: ("pile", 4), 0x37: ("pile", 6), 0x38: ("pile", 9), 0x39: ("pile", 11), 0x3A: ("pile", 13),
    0x3B: ("curl", 0), 0x3C: ("curl", 2), 0x3D: ("curl", 4), 0x3E: ("curl", 5), 0x3F: ("curl", 7), 0x40: ("curl", 9), 0x41: ("curl", 11),
}
# Where those go that the GBA makes by turning its own: found by turning the GBA's frame and looking for the place where the picture covers it best.
ROLL = [(-9, -6), (-9, -6), (-9, -6), (-9, -7), (-8, -7), (-7, -8), (-6, -8), (-5, -8), (-4, -9), (-5, -9), (-6, -9), (-6, -9), (-7, -8), (-8, -7), (-8, -7),
        (-8, -6), (-8, -4), (-7, -5), (-7, -6), (-6, -7), (-6, -7), (-6, -8), (-6, -8), (-6, -8), (-6, -8), (-6, -8), (-6, -7), (-7, -7), (-7, -6), (-8, -6),
        (-8, -6), (-9, -6)]
GIVEN = {**{("roll", i): place for i, place in enumerate(ROLL)}, **{("down", i): (x, y) for i, (x, y) in {0: (-8, -10), 2: (-8, -11), 4: (-7, -10), 6: (-5, -10)}.items()},
         **{("up", i): (x, y) for i, (x, y) in {0: (-10, -10), 2: (-10, -10), 4: (-9, -10), 6: (-8, -10)}.items()}}

CRAWL = r("crawl", 0, 7) + r("crawl", 6, 1)
LEAP = [r("leap", 15, 15) + r("leap", 0, 0)] + [r("leap", i, i + 1) for i in range(1, 15, 2)]
RISING = [r("rise", i, i + 1) for i in range(0, 10, 2)] + [r("rise", 10, 10)]
# Those that are not here show the GBA's own frames one by one, and the gas has none.
ANIMATIONS = {
    0x0: CRAWL, 0x1: CRAWL, 0x4: [r("pile", 0, 1), r("pile", 2, 3), r("pile", 4, 5), r("pile", 6, 8), r("pile", 9, 10), r("pile", 11, 12), r("pile", 13, 14)],
    0x5: [r("rise", 0, 1), r("rise", 2, 3), r("rise", 4, 5), r("curl", 0, 1), r("curl", 2, 3), r("curl", 4, 4), r("curl", 5, 6), r("curl", 7, 8), r("curl", 9, 10),
          r("curl", 11, 11)],
    0x7: RISING + [[] for _ in range(7)], 0x9: [r("rise", 10, 9), r("rise", 8, 7), r("rise", 6, 5), r("rise", 4, 3), r("rise", 2, 1)],
    0xA: [r("burst", 0, 1), r("burst", 2, 3), r("burst", 4, 5), r("burst", 6, 7), r("burst", 8, 9), r("burst", 10, 11)],
    0xB: [r("pop", 0, 1), r("pop", 2, 3), r("pop", 4, 4), r("pop", 5, 6), r("pop", 7, 8), r("pop", 9, 10)],
    0xC: LEAP, 0xE: LEAP, 0xF: LEAP,
    0xD: [r("squash", 0, 1), r("squash", 2, 3), r("squash", 4, 5), r("squash", 6, 7), r("squash", 8, 9), r("squash", 10, 11)],
}
SETS = {"crawl": r("crawl", 0, 7), "up": r("up", 0, 7), "down": r("down", 0, 7), "roll": r("roll", 0, 31)}


def main():
    if not by_shape.ready(SHEET, TARGET, os.path.abspath(__file__), "maggots"):
        return
    cut = by_shape.Cut(SHEET, (255, 163, 177), ROWS, FRAMES, FRAMES_AT, given=GIVEN)
    cut.write(TARGET, {n: ANIMATIONS.get(n) for n in range(0x10)}, ANIMATIONS_AT, FRAMES, SETS, "maggots")
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        cut.animated(out, (-30, -34, 40, 24), 5, 3) if out.endswith(".gif") else cut.strips(out, None, (-30, -34, 40, 24))


if __name__ == "__main__":
    main()
