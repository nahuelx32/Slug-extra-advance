"""Tyra as in the arcade, from the player's sheet, for src/mods/player_art.cpp: build/tyra.bin.

art/sprites/aliados/tyra full.png is all of the arcade's animations of Fio, drawn anew as Tyra in the colors of the game's palette for her, 003, so every
pixel is kept as its entry and follows palettes.txt, as do her blinks. A soldier is two actors' worth of frames, the legs and what is over them, or a
whole one when crouched, and all of them are in her table (0x08456C64, 316). The game has about half of the arcade's frames, the same ones at the same
places, which says where each picture goes, by the pixels of the same entry. It is done in batches, and what is not here stays the GBA's.

Batch 1: all the legs, and what she does with the pistol, a grenade and the knife, standing, in the air and crouched. Batch 2: the same with the weapons
she holds with both hands. Batch 3: what she does standing still, the end of a mission, and in and out of a slug.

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
    # The two-handed weapons: at rest, the heavy machine gun, the rocket launcher, the shotgun's pump, the shot of the rest, and what goes with them.
    "gun": (2822, 2848, [13, 56, 99, 142, 177]), "gunrun": (2938, 2964, [11, 54, 98, 141, 185, 229, 272, 316, 360, 404, 447, 491, 528]),
    "gunturn": (2969, 3005, [11, 35]), "gunduck": (3010, 3044, [10, 53, 96, 140, 178]), "gunjump": (3133, 3162, [14, 55, 95, 135, 175, 214, 247]),
    "gunleap": (3167, 3194, [11, 48, 81, 117, 151, 191, 223]), "heavy": (3199, 3225, [13, 77, 142, 206, 262]),
    "rocket": (3357, 3382, [13, 55, 96, 137, 176, 215, 254, 293, 334, 375, 410]), "pump": (3389, 3416, [13, 58, 99, 128, 161, 201, 234]),
    "gunload": (3421, 3446, [13, 57, 96, 127]), "blast": (3452, 3478, [14, 58, 101, 144, 184, 226, 259]), "gungren": (3483, 3511, [14, 58, 107, 150, 191, 234, 269]),
    "gunknife": (3516, 3556, [10, 45, 77, 126, 179, 231, 277]), "gunslash": (3561, 3595, [10, 37, 67, 104, 157, 206, 254, 298, 331, 359]),
    "guntilt": (3758, 3786, [13, 49, 76]), "gunup": (3863, 3894, [11, 46, 82, 119, 150]), "gunupturn": (3899, 3946, [10, 29]),
    "heavyup": (3951, 4021, [12, 39, 62, 87, 104]), "rocketup": (4268, 4313, [11, 36, 61, 84, 107, 131, 155, 177, 200, 224, 242]),
    "pumpup": (4318, 4363, [12, 35, 63, 92, 118, 141, 158]), "blastup": (4405, 4450, [13, 38, 65, 93, 117, 145, 163]),
    "heavyarc": (4164, 4222, [13, 70, 124, 168, 216]), "guntilt2": (4227, 4263, [13, 49, 73]), "aimup": (4026, 4071, [12, 34, 57, 81, 106, 129, 148]),
    "lowgun": (4542, 4567, [10, 61, 112, 163, 209]), "lowguncrawl": (4572, 4597, [10, 59, 107, 155, 203, 253, 302, 346]), "lowgunturn": (4602, 4627, [11, 34]),
    "gunkneel": (4497, 4537, [11, 54, 97, 138]), "lowheavy": (4632, 4660, [10, 81, 151, 221, 286]),
    "lowrocket": (4665, 4694, [10, 54, 98, 140, 184, 225, 267, 307, 349, 390, 428]), "lowpump": (4699, 4729, [10, 56, 101, 141, 181, 222, 260]),
    "lowgunload": (4734, 4760, [10, 55, 96, 131]), "lowblast": (4766, 4792, [10, 59, 105, 153, 198, 246, 287]), "lowready": (4797, 4823, [10, 55, 100, 145, 185]),
    "lowgungren": (4828, 4865, [10, 47, 81, 116, 160, 199, 231]), "lowgunknife": (4913, 4950, [10, 59, 109, 157, 200]),
    "lowgunslash": (4956, 4988, [10, 45, 80, 117, 170, 219, 269, 313, 346, 374]), "gundown": (5256, 5299, [10, 46, 75, 105]),
    "heavydown": (5308, 5370, [10, 45, 80, 115, 144]), "arcdown": (5375, 5434, [10, 65, 121, 160, 212]), "pumpdown": (5488, 5526, [10, 45, 78, 110, 143, 177, 207]),
    "blastdown": (5538, 5579, [10, 45, 80, 115, 149, 184, 214]),
    # What she does standing still, the end of a mission, and in and out of a slug.
    "sneeze": (108, 148, [10, 43, 75, 104, 134, 164, 194, 223, 252, 281, 317, 355, 394, 427, 457, 485, 508]),
    "sweat": (234, 272, [10, 41, 74, 105, 135, 166, 202, 238, 269, 297, 324, 351, 378, 408, 439, 470, 497]),
    "sit": (2490, 2526, [10, 47, 87, 129, 173, 219, 267, 314, 357, 392, 427, 461, 497, 534, 571, 608, 645, 679, 711, 743, 771]),
    "victory": (2531, 2559, [10, 47, 86, 124, 163, 197]),
    "gunsweat": (2853, 2891, [10, 51, 86, 117, 147, 179, 216, 253, 285, 314, 343, 372, 400, 430, 461, 494, 531]),
    "guntap": (2896, 2934, [10, 43, 76, 109, 142, 176, 206]), "roll": (6116, 6149, [10, 42, 72, 103, 135, 169, 202]),
    "board": (28, 83, [944, 981, 1015, 1051, 1086, 1120, 1148]), "gunboard": (88, 142, [944, 982, 1018, 1054, 1086, 1117, 1146]),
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
    # The two-handed weapons.
    0x34: ("blast", 0), 0x35: ("blast", 1), 0x36: ("blast", 2), 0x37: ("blastup", 0), 0x38: ("blastup", 1), 0x39: ("blastup", 2), 0x3A: ("lowblast", 0),
    0x3B: ("lowblast", 1), 0x3C: ("lowblast", 2), 0x3E: ("blastdown", 0), 0x3F: ("blastdown", 1), 0x40: ("blastdown", 2), 0x52: ("heavy", 0), 0x53: ("heavy", 1),
    0x54: ("heavyup", 0), 0x55: ("heavyup", 1), 0x56: ("guntilt", 0), 0x57: ("guntilt", 1), 0x58: ("heavyarc", 1), 0x59: ("heavyarc", 3),
    0x5F: ("pump", 0), 0x68: ("pump", 1), 0x69: ("pump", 2), 0x6A: ("pump", 3), 0x6B: ("pumpup", 0), 0x6C: ("pumpup", 1), 0x6D: ("pumpup", 4), 0x6E: ("pump", 0),
    0x6F: ("rocket", 2), 0x70: ("rocket", 4), 0x71: ("pumpup", 0), 0x72: ("rocketup", 1), 0x73: ("rocketup", 2), 0x74: ("rocketup", 4), 0x75: ("rocketup", 6),
    0x79: ("gun", 0), 0x7A: ("gun", 1), 0x7B: ("gun", 2), 0x7C: ("gun", 3), 0x7D: ("gunup", 0), 0x7E: ("gunup", 1), 0x7F: ("gunup", 2), 0x80: ("lowgun", 0),
    0x81: ("lowgun", 1), 0x82: ("lowgun", 2), 0x83: ("lowguncrawl", 0), 0x84: ("lowguncrawl", 2), 0x85: ("lowguncrawl", 4), 0x86: ("lowguncrawl", 6),
    0x87: ("gunkneel", 0), 0x88: ("gunkneel", 1), 0x89: ("gunkneel", 2), 0x8A: ("lowgunturn", 0), 0x8B: ("gunturn", 0), 0x8C: ("gunduck", 1), 0x8D: ("gunduck", 2),
    0x8E: ("gunjump", 0), 0x8F: ("gunjump", 4), 0x90: ("gunleap", 0), 0x91: ("gunleap", 2), 0x92: ("gunleap", 5), 0x93: ("gunrun", 0), 0x94: ("gunrun", 2),
    0x95: ("gunrun", 4), 0x96: ("gunrun", 6), 0x97: ("gunrun", 8), 0x98: ("gunrun", 10), 0x99: ("gunrun", 11), 0x9A: ("gungren", 0), 0x9B: ("gungren", 1),
    0x9C: ("gungren", 2), 0x9D: ("gungren", 3), 0x9E: ("gungren", 4), 0x9F: ("gungren", 5), 0xA0: ("gunknife", 0), 0xA1: ("gunknife", 2), 0xA2: ("gunknife", 3),
    0xA3: ("gunknife", 5), 0xA4: ("lowgunknife", 0), 0xA5: ("lowgunknife", 1), 0xA6: ("lowgunknife", 3), 0xB6: ("gunload", 0), 0xB7: ("gunload", 2),
    0xBC: ("lowheavy", 0), 0xBD: ("lowheavy", 1), 0xBE: ("lowheavy", 2), 0xBF: ("lowheavy", 3), 0xC0: ("lowready", 0), 0xC1: ("lowready", 2), 0xC2: ("lowready", 2),
    0xC3: ("lowready", 3), 0xC4: ("lowpump", 0), 0xC5: ("lowpump", 5), 0xC6: ("lowrocket", 8), 0xC7: ("lowpump", 4), 0xC8: ("lowpump", 3), 0xC9: ("lowpump", 1),
    0xCA: ("lowpump", 2), 0xCB: ("lowgunload", 2), 0xD2: ("gundown", 2), 0xD3: ("pumpdown", 5), 0xD4: ("pumpdown", 4), 0xD5: ("pumpdown", 1), 0xD6: ("pumpdown", 2),
    0xD7: ("heavydown", 0), 0xD8: ("heavydown", 1), 0xD9: ("gundown", 0), 0xDA: ("gundown", 1), 0xDB: ("arcdown", 1), 0xDC: ("arcdown", 3), 0xEA: ("gunupturn", 0),
    0xEB: ("guntilt2", 1), 0xEC: ("aimup", 5), 0xED: ("lowgungren", 0), 0xEE: ("lowgungren", 1), 0xEF: ("lowgungren", 3), 0xF0: ("lowgungren", 5),
    0xF6: ("gunslash", 0), 0xF7: ("gunslash", 1), 0xF8: ("gunslash", 2), 0xF9: ("gunslash", 3), 0xFA: ("gunslash", 4), 0xFF: ("lowgunslash", 0),
    0x100: ("lowgunslash", 1), 0x101: ("lowgunslash", 3), 0x102: ("lowgunslash", 4),
    0xE0: ("board", 0), 0xE1: ("board", 1), 0xE2: ("board", 4), 0xE3: ("gunboard", 0), 0xE4: ("gunboard", 1), 0xE5: ("gunboard", 4),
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
    ("lowdraw", 5): (-13, -28), ("lowdraw", 6): (-13, -28),  # Not from the clip: by their bodies, as they have the same head, a pixel further back in the second.
    # The blows and the weapons of both hands, from the player's second clip of Fio of the same day (logs/clips/ty2).
    ("heavy", 2): (-7, -18), ("heavy", 3): (-7, -17),
    ("heavyarc", 2): (-7, -56), ("arcdown", 2): (-11, -17),  # Not from the clip: by their bodies, the same as in the picture before.
    ("rocket", 1): (-8, -18), ("rocket", 2): (-9, -18), ("rocket", 3): (-10, -18), ("rocket", 4): (-10, -18), ("rocket", 5): (-10, -18), ("rocket", 6): (-9, -18), ("rocket", 7): (-8, -18), ("rocket", 8): (-7, -18), ("rocket", 9): (-7, -18),
    ("pump", 1): (-9, -18), ("pump", 2): (-10, -18), ("pump", 3): (-9, -18), ("pump", 5): (-7, -18),
    ("gunknife", 0): (-12, -18), ("gunknife", 1): (-16, -18), ("gunknife", 2): (-18, -19), ("gunknife", 3): (-20, -25), ("gunknife", 4): (-22, -29), ("gunknife", 5): (-22, -30),
    ("gunslash", 0): (-12, -18), ("gunslash", 1): (-16, -18), ("gunslash", 2): (-20, -19), ("gunslash", 3): (-17, -20), ("gunslash", 4): (-12, -23), ("gunslash", 5): (-10, -23), ("gunslash", 6): (-12, -21), ("gunslash", 7): (-16, -19), ("gunslash", 8): (-17, -18),
    ("knife", 0): (-12, -18), ("knife", 1): (-16, -18), ("knife", 2): (-17, -19),
    ("slash", 0): (-12, -18), ("slash", 1): (-16, -18), ("slash", 2): (-20, -17), ("slash", 3): (-17, -20), ("slash", 4): (-9, -23), ("slash", 5): (-9, -23), ("slash", 6): (-9, -21), ("slash", 7): (-12, -17), ("slash", 8): (-17, -18),
    ("lowslash", 2): (-20, -26), ("lowslash", 4): (-12, -32), ("lowslash", 5): (-12, -32), ("lowslash", 6): (-12, -30), ("lowslash", 8): (-17, -27),
    ("lowgunslash", 2): (-20, -28), ("lowgunslash", 8): (-17, -27),
    ("lowgungren", 4): (-17, -37),
    ("lowrocket", 6): (-14, -29), ("lowrocket", 7): (-14, -28),
    ("lowgunload", 0): (-13, -26), ("lowgunload", 1): (-13, -26),
    ("gunjump", 0): (-11, -22), ("gunjump", 1): (-11, -20), ("gunjump", 2): (-12, -19), ("gunjump", 3): (-13, -19),
    ("pumpdown", 1): (-10, -10),
    # Standing still and the end of a mission, from the player's third clip of Fio (logs/clips/ty6).
    ("sneeze", 0): (-10, -36), ("sneeze", 1): (-10, -36), ("sneeze", 2): (-10, -36), ("sneeze", 3): (-10, -37), ("sneeze", 4): (-10, -38), ("sneeze", 5): (-10, -38), ("sneeze", 6): (-10, -38), ("sneeze", 7): (-10, -38), ("sneeze", 8): (-10, -40), ("sneeze", 9): (-11, -30), ("sneeze", 10): (-11, -29), ("sneeze", 11): (-11, -29), ("sneeze", 12): (-11, -33), ("sneeze", 13): (-10, -33), ("sneeze", 14): (-11, -34), ("sneeze", 15): (-10, -35),
    ("sit", 0): (-11, -36), ("sit", 1): (-12, -35), ("sit", 2): (-13, -34), ("sit", 3): (-19, -27), ("sit", 4): (-20, -26), ("sit", 5): (-21, -26), ("sit", 6): (-20, -27), ("sit", 7): (-19, -28), ("sit", 8): (-20, -28), ("sit", 9): (-19, -27), ("sit", 10): (-19, -26), ("sit", 11): (-20, -28), ("sit", 12): (-21, -28), ("sit", 13): (-21, -28), ("sit", 14): (-21, -27), ("sit", 15): (-21, -26),
    ("victory", 0): (-19, -27), ("victory", 1): (-19, -27), ("victory", 2): (-19, -27), ("victory", 3): (-19, -27), ("victory", 4): (-19, -27),
    # These are not in it: by her boots, which stay as in the standing legs.
    ("sweat", 0): (-11, -38), ("sweat", 1): (-11, -38), ("sweat", 2): (-10, -38), ("sweat", 3): (-15, -37), ("sweat", 4): (-14, -37), ("sweat", 5): (-13, -37), ("sweat", 6): (-12, -37), ("sweat", 7): (-11, -37), ("sweat", 8): (-11, -37), ("sweat", 9): (-12, -37), ("sweat", 10): (-11, -37), ("sweat", 11): (-11, -37), ("sweat", 12): (-11, -37), ("sweat", 13): (-11, -37), ("sweat", 14): (-11, -37), ("sweat", 15): (-11, -38),
    ("gunsweat", 0): (-11, -38), ("gunsweat", 1): (-11, -38), ("gunsweat", 2): (-12, -38), ("gunsweat", 3): (-15, -37), ("gunsweat", 4): (-15, -37), ("gunsweat", 5): (-14, -37), ("gunsweat", 6): (-13, -37), ("gunsweat", 7): (-12, -37), ("gunsweat", 8): (-12, -37), ("gunsweat", 9): (-13, -37), ("gunsweat", 10): (-12, -37), ("gunsweat", 11): (-12, -37), ("gunsweat", 12): (-12, -37), ("gunsweat", 13): (-12, -37), ("gunsweat", 14): (-11, -37), ("gunsweat", 15): (-11, -38),
    ("guntap", 0): (-10, -37), ("guntap", 1): (-10, -38), ("guntap", 2): (-10, -38), ("guntap", 3): (-12, -38), ("guntap", 4): (-12, -38), ("guntap", 5): (-12, -38),
    # Around the middle of the somersault, as it goes in the clip.
    ("roll", 0): (-10, -12), ("roll", 1): (-13, -11), ("roll", 2): (-13, -9), ("roll", 3): (-14, -10), ("roll", 4): (-16, -14), ("roll", 5): (-18, -15),
    # Not from the clips: the GBA has the standing ones there, with no gun on her back, so they go as the crouched grenade's, which are of the same body.
    **{("lowgunknife", i): (-16, -37) for i in range(4)},
}


def one(name, *numbers):
    return [(name, i) for i in numbers]


# The arcade shows the first three a step each and the rest two or more, for 18 steps, where the GBA has 13, or 9 for a shot that goes on.
SHOT = [one("fire", 0), one("fire", 1)]


SHOVEL = (4, 5, 4, 5, 5, 4, 4, 5, 5, 5, 5, 4)  # Held up at the end of the blow, shining by turns.


# The order of the arcade's, which has the row's last picture between its second and its third, and again on the way back: a picture a step, in as many as the game.
def slash(row):
    return [one(row, 0), one(row, 1, 8), one(row, 2), one(row, 3), one(row, 5, 4, 4), one(row, 4, 6, 6, 6, 6), one(row, 7, 7, 8), one(row, 8, 1), one(row, 1, 0)]


# Crouched the game's is shorter, and the blow keeps its step.
def low_slash(row):
    return [one(row, 0), one(row, 1), one(row, 3), one(row, 5, 4, 5), one(row, 5, 5, 5, 4), one(row, 6, 7), one(row, 8)]


# With both hands, a shot of each weapon ends in the next one's in the game's list, and so do these: the heavy machine gun's, the rest's, the shotgun's.
PUMP = [one("pump", 0), one("pump", 1), one("pump", 2, 2, 2, 3), one("pump", 3, 3, 4, 4, 5), one("pump", 5) + one("gun", 0, 0, 0), one("gun", 0), one("gunload", 0), one("gunload", 1, 2, 2),
        one("gunload", 1, 1) + one("gun", 0, 0, 0)]
PUMP_UP = [one("pumpup", 0), one("pumpup", 1), one("pumpup", 1, 2, 2, 2), one("pumpup", 3, 3, 3, 4, 4, 5, 5), one("aimup", 4, 4, 5, 5), one("gunup", 0), one("gunup", 2), one("gunup", 0)]
BLAST = [one("blast", i % 6) for i in range(8)] + PUMP
BLAST_UP = [one("blastup", i % 6) for i in range(7)] + [one("rocketup", 6)] + PUMP_UP
# Those that are not here show the frames above one by one, and the GBA's own where there is none.
ANIMATIONS = {
    0x01: [one("idle", i) for i in range(4)], 0x03: [one("up", i) for i in range(4)],
    0x0D: SHOT + [one("fire", 2, 3, 3, 4, 4, 5, 5), one("fire", 6, 7, 8, 9)], 0x0E: SHOT + [one("fire", 2, 3, 3, 4, 5, 6, 8)],
    **{n: [one("fireup", 0), one("fireup", 1), one("fireup", 2, 3, 3, 4, 4, 5), one("fireup", 6, 7, 8, 9)] for n in (0x17, 0x18)},
    0x24: [one("grenade", 0), one("grenade", 1), one("grenade", 2), one("grenade", 3, 4), one("grenade", 5, 5, 5, 5), one("idle", 3)],
    0x26: [one("knife", 0, 1), one("knife", 2), one("knife", 3), one("knife", *SHOVEL), one("knife", 1)],
    0x28: slash("slash"),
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
    0x6B: low_slash("lowslash"), 0x6D: low_slash("lowslash"), 0x79: [one("start", 0, 1, 2, 2), one("start", 3), one("start", 2)],
    0x0F: [one("heavy", i % 4) for i in range(8)] + BLAST, 0x10: BLAST, 0x11: PUMP,
    0x12: [one("pump", 0), one("pump", 1), one("pump", 2, 2, 2, 3, 3, 3, 4, 4, 5), one("pump", 5) + one("gun", 0)],
    0x13: [one("rocket", 0, 1), one("rocket", 2, 3), one("rocket", 4, 5, 5), one("rocket", 5, 6), one("rocket", 6), one("rocket", 7, 8), one("rocket", 9)],
    0x14: [one("rocket", 6), one("rocket", 7, 8), one("rocket", 9)],
    0x19: [one("heavyup", i % 4) for i in range(8)] + [one("rocketup", 6)] + BLAST_UP, 0x1A: BLAST_UP, 0x1B: PUMP_UP, 0x1C: [one("pumpup", 0), one("pumpup", 1), one("pumpup", 2, 3, 3, 4, 4, 4)],
    0x1D: [one("rocketup", 0), one("rocketup", 1), one("rocketup", 2, 3), one("rocketup", 4, 5, 5), one("rocketup", 6, 6, 7, 7), one("rocketup", 8, 9), one("aimup", 4, 5)],
    0x27: [one("gunknife", 0, 1), one("gunknife", 2), one("gunknife", 3), one("gunknife", *SHOVEL), one("gunknife", 1)],
    0x29: slash("gunslash"),
    0x2D: [r("gunrun", 4, 5), r("gunrun", 6, 7), r("gunrun", 8, 9), r("gunrun", 10, 11), r("gunrun", 0, 1), r("gunrun", 2, 3)],
    0x5E: [r("lowguncrawl", 0, 1), r("lowguncrawl", 2, 3), r("lowguncrawl", 4, 5), one("lowguncrawl", 6)],
    0x68: [one("lowgungren", 0), one("lowgungren", 1), one("lowgungren", 2), one("lowgungren", 3, 4, 4, 5, 5, 5)],
    0x64: [one("lowpump", 0), one("lowpump", 1), one("lowpump", 2, 2, 2, 3), one("lowpump", 3), one("lowpump", 4), one("lowpump", 5), one("lowready", 0), one("lowgunload", 0, 0, 1, 2),
           one("lowgunload", 2, 1, 1) + one("lowready", 0, 0, 0)],
    0x66: [one("lowpump", 0), one("lowpump", 5), one("lowrocket", 8), one("lowrocket", 7, 6), one("lowpump", 3, 3) + one("lowrocket", 6), one("lowrocket", 6, 7), one("lowrocket", 7, 8),
           one("lowpump", 5)],
    0x6A: [one("lowgunload", 2), one("lowgunknife", 0), one("lowgunknife", 1), one("lowgunknife", 2, 3, 3), one("lowgunknife", 3), one("lowgunload", 2)],
    0x6C: low_slash("lowgunslash"), 0x6E: low_slash("lowgunslash"),
    **{n: [r(row, 0, 1), r(row, 2, 3), r(row, 4, 5)] for n, row in ((0x7B, "board"), (0x7C, "board"), (0x7D, "gunboard"))},
    **{n: [r("lowdraw", 0, 1), r("lowdraw", 2, 3), r("lowdraw", 4, 5), one("lowdraw", 6, 7, 7)] for n in range(0x6F, 0x73)},
}
# The arms with both hands on the gun go up and down in a jump as with the pistol: the same rows, a picture for a picture.
for number, row in ((0x2F, "gunjump"), (0x31, "gunleap")):
    ANIMATIONS[number] = [[(row, i) for _, i in shown] for shown in ANIMATIONS[number - 1]]
ANIMATION_COUNT = 0x94


def steps(name, *shown):
    """A set with an entry for each step, from the pictures and how many steps each stays."""
    return [(name, i) for i, count in shown for _ in range(count)]


# What the GBA has no animation for, or another one, which src/mods/player_art.cpp plays by itself, a step for each entry. The sneeze and the sitting are the
# arcade's step by step; the sweat and the tap of the arm are not in the clips, and go by eye.
SETS = {
    "sneeze": steps("sneeze", (0, 4), (1, 3), (2, 3), (3, 3), (4, 4), (5, 3), (6, 3), (7, 9), (8, 4), (9, 1), (10, 3), (11, 5), (12, 4), (13, 10), (14, 5), (15, 5)),
    **{name: steps(row, (0, 3), (1, 3), (2, 3), (3, 4), (4, 6), (5, 3), (6, 3), (7, 4), (8, 4), (9, 4), (10, 4), (11, 4), (12, 4), (13, 3), (14, 3), (15, 3))
       for name, row in (("sweat", "sweat"), ("gunsweat", "gunsweat"))},
    "guntap": steps("guntap", (0, 4), (1, 4), *[(i, 5) for _ in range(3) for i in (2, 3, 4, 3)], (5, 4), (1, 4), (0, 4)),
    "sit": steps("sit", (0, 2), (1, 2), (2, 3), (3, 4), (4, 1), (5, 6), (6, 14), (7, 1)),
    "wait": steps("sit", *[(i, 8) for i in (8, 9, 10, 9, 8, 9, 10, 9, 8, 9, 10, 9, 8)], (11, 5), (12, 5), (13, 6), (14, 4), (15, 23), (14, 4), (13, 20), (11, 4)),
    "victory": steps("victory", (0, 2), (1, 2), (2, 2), (3, 3), (4, 1)),
    "roll": [("roll", i) for i in range(12)], "blank": [("roll", 12)],
}


def main():
    if not by_shape.ready(SHEET, TARGET, os.path.abspath(__file__), "tyra"):
        return
    # Her hair is not the GBA's, so it does not count for where a picture goes.
    place = functools.partial(by_shape.entry_place, left_out=(14, 15))
    cut = by_shape.Cut(SHEET, BACK, ROWS, FRAMES, FRAMES_AT, shades=[shade or (-1, -1, -1) for shade in SHADES], place=place, measured=MEASURED)
    for i in range(6):  # The second half of the somersault is the first one upside down.
        left, top, picture = cut.cels["roll", i]
        cut.cels["roll", i + 6] = -left - picture.shape[1], -top - picture.shape[0], picture[::-1, ::-1]
    cut.cels["roll", 12] = 0, 0, by_shape.np.zeros((1, 1), by_shape.np.uint16)
    cut.write(TARGET, {n: ANIMATIONS.get(n) for n in range(ANIMATION_COUNT) if n != 0x8F}, ANIMATIONS_AT, FRAMES, SETS, "tyra")
    if "--check" in sys.argv:
        print({name: [cut.cels[name, i][:2] for i in range(len(row[2]) - 1)] for name, row in ROWS.items()})
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        cut.colors = [(0, 0, 0)] + [shade or (0, 0, 0) for shade in SHADES]
        numbers = [n for n in ANIMATIONS if n in cut.shown]
        cut.animated(out, (-40, -60, 50, 24), 8, 2, numbers) if out.endswith(".gif") else cut.strips(out, numbers, (-40, -60, 50, 24))


if __name__ == "__main__":
    main()
