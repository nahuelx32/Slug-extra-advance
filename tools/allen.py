"""Allen Jr., of Mission 5, from the player's sheet, for src/mods/allen.cpp: build/allen.bin.

art/sprites/ALLEN JR.png is Yossho's, from SNK's sprites: credit in CREDITS.md. It has the GBA's 107 frames (0x086BCEA8), nearly all pixel by pixel in
their shapes, most of them looking the other way, with the pictures between them that the GBA leaves out. DRILL INSTRUCTOR is how he comes in, ALLEN JR is
him with the gun and 2ND FORM with the knife. REBEL GIANT, and his falls with the gun in his hands, are in no part of this game, where he lets go of it.

  python -I tools/allen.py [--preview OUT.gif or OUT.png]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape
from by_shape import r

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "ALLEN JR.png")
TARGET = os.path.join(ROOT, "build", "allen.bin")
FRAMES_AT, ANIMATIONS_AT = 0x086BCEA8, 0x086A390C

# Top, bottom, where each picture starts and the last one ends, and whether it looks the other way.
ROWS = {
    "chief": (44, 93, [89, 138, 185, 236, 275], True), "draw": (104, 154, [92, 140, 185, 228, 288, 372, 450], True),
    "orders": (159, 209, [92, 173, 257, 333], True), "sheathe": (213, 262, [92, 140, 183], True),
    "point": (282, 331, [86, 138, 186, 238], False), "points": (335, 384, [86, 147, 205, 258], False),
    "rip": (388, 437, [87, 126, 169, 212, 271, 316], True), "shirt": (461, 495, [94, 160, 226, 290, 356, 414], False),
    "hat": (501, 517, [88, 108, 127, 144, 160, 178, 194], False),
    "take": (558, 610, [42, 88, 134, 175, 218, 260, 356, 440], True), "laugh": (619, 667, [42, 127, 216, 302, 390, 472], True),
    "run": (737, 788, [31, 117, 203, 289, 374, 457], True), "run2": (792, 843, [34, 119, 203, 287, 372, 457], True),
    "aim": (864, 911, [31, 116, 200, 284, 368, 452, 537], True), "turn": (930, 976, [36, 111, 171], True),
    "jump": (985, 1046, [36, 120, 203, 286, 368], True), "fire": (1151, 1197, [26, 126, 221, 312, 397], True),
    "up": (1217, 1273, [32, 119, 190], True), "fireup": (1289, 1353, [26, 95, 168, 244, 315], True),
    "throw": (1371, 1417, [20, 101, 182, 263, 344, 425, 514], True), "throw2": (1427, 1473, [21, 111, 200], True),
    "stand": (47, 95, [711, 758, 808, 854, 900, 941], True), "krun": (180, 233, [683, 750, 822, 907, 973, 1022], True),
    "krun2": (247, 300, [688, 766, 834, 899, 968, 1015], True), "kwalk": (324, 371, [688, 771, 854, 938, 1022, 1108, 1166], True),
    "kjump": (385, 449, [694, 778, 861, 944, 997], True), "kturn": (506, 552, [694, 762, 808], True),
    "cut": (562, 610, [689, 765, 842, 923, 1004, 1069], True), "cut2": (632, 679, [678, 776, 873, 963, 1023, 1067], True),
    "stab": (682, 729, [681, 746, 813, 857], True), "slash": (736, 786, [665, 737, 823, 900, 962, 1014, 1076, 1142, 1199], True),
    "hurt": (830, 882, [687, 733, 772, 814, 863, 902, 943], True), "down": (972, 1011, [698, 757, 816, 867, 921, 971], True),
    "gun": (1455, 1477, [846, 912], True),
}

FRAMES = {
    0x00: ("run", 0), 0x01: ("run", 1), 0x02: ("run", 3), 0x03: ("run2", 0), 0x04: ("run2", 1), 0x05: ("run2", 3), 0x06: ("turn", 1), 0x07: ("jump", 0),
    0x08: ("jump", 3), 0x09: ("aim", 0), 0x0A: ("aim", 2), 0x0B: ("aim", 3), 0x0C: ("laugh", 3), 0x0D: ("laugh", 4), 0x0E: ("laugh", 2), 0x0F: ("up", 1),
    0x10: ("fire", 0), 0x11: ("fire", 1), 0x12: ("fire", 2), 0x13: ("fireup", 0), 0x14: ("fireup", 3), 0x15: ("fireup", 2), 0x16: ("throw", 0),
    0x17: ("throw", 3), 0x18: ("throw", 4), 0x19: ("throw2", 0), 0x1A: ("hurt", 1), 0x1B: ("hurt", 4), 0x1C: ("hurt", 5), 0x1D: ("down", 4),
    0x1E: ("krun", 1), 0x1F: ("krun", 3), 0x20: ("krun2", 0), 0x21: ("krun2", 2), 0x22: ("krun2", 4), 0x23: ("krun", 0), 0x24: ("kturn", 1),
    0x25: ("kjump", 0), 0x26: ("kjump", 3), 0x27: ("stand", 0), 0x28: ("stand", 4), 0x29: ("stand", 3), 0x2A: ("slash", 0), 0x2B: ("slash", 1),
    0x2C: ("slash", 2), 0x2D: ("cut", 1), 0x2E: ("cut", 3), 0x2F: ("cut", 4), 0x30: ("cut2", 0), 0x31: ("cut2", 1), 0x32: ("cut2", 2), 0x33: ("stab", 2),
    0x34: ("cut", 2), 0x35: ("slash", 4), 0x36: ("slash", 6), 0x37: ("gun", 0), 0x38: ("kwalk", 0), 0x39: ("kwalk", 2), 0x3A: ("kwalk", 3),
    **{0x3B + i: ("chief", i) for i in range(4)}, **{0x3F + i: ("draw", i) for i in range(6)}, **{0x45 + i: ("orders", i) for i in range(3)},
    0x48: ("sheathe", 0), 0x49: ("sheathe", 1), **{0x4A + i: ("rip", i) for i in range(5)}, **{0x4F + i: ("take", i) for i in range(7)},
    0x56: ("laugh", 4), 0x57: ("laugh", 0), **{0x58 + i: ("shirt", i) for i in range(5)}, **{0x5D + i: ("hat", i) for i in range(6)},
    0x63: ("laugh", 3), 0x64: ("laugh", 4), **{0x65 + i: ("point", i) for i in range(3)}, **{0x68 + i: ("points", i) for i in range(3)},
}
RUNNING = r("run", 0, 4) + r("run2", 0, 4)
KNIFE_RUNNING = r("krun", 1, 4) + r("krun2", 0, 4) + r("krun", 0, 0)
FALLS = [r("hurt", 0, 3), r("hurt", 4, 4), r("hurt", 5, 5) + r("down", 1, 2), r("down", 3, 3) + r("down", 4, 4) * 14]
# Those that are not here show the GBA's own frames one by one, each in the sheet's picture of it.
ANIMATIONS = {
    0x00: RUNNING, 0x01: RUNNING, 0x02: [r("turn", 0, 1)], 0x03: [r("jump", 0, 2), r("jump", 3, 3), r("jump", 2, 1)], 0x04: r("aim", 0, 5),
    0x06: [r("up", 0, 1)], 0x08: [r("up", 1, 0)], 0x09: [r("throw", 0, 0), r("throw", 1, 3), r("throw", 4, 5), r("throw2", 0, 1) + r("throw2", 1, 1)],
    **{n: KNIFE_RUNNING for n in range(0x0B, 0x0F)}, 0x0F: [r("kturn", 0, 1)], 0x10: [r("kjump", 0, 2), r("kjump", 3, 3), r("kjump", 2, 1)],
    0x15: r("kwalk", 0, 5), 0x16: FALLS, 0x17: FALLS,
}


def main():
    if not by_shape.ready(SHEET, TARGET, os.path.abspath(__file__), "allen"):
        return
    cut = by_shape.Cut(SHEET, None, ROWS, FRAMES, FRAMES_AT)
    cut.write(TARGET, {n: ANIMATIONS.get(n) for n in range(0x24)}, ANIMATIONS_AT, FRAMES, {"gun": r("gun", 0, 0)}, "allen")
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        cut.animated(out) if out.endswith(".gif") else cut.strips(out, None, (-52, -72, 84, 10))


if __name__ == "__main__":
    main()
