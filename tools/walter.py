"""Walter as in the arcade, from the player's sheet, for src/mods/player_art.cpp: build/walter.bin.

art/sprites/aliados/walter full.png is all of the arcade's animations of Marco, drawn as Walter in the colors of the game's palette for him, 000, so every
pixel is kept as its entry, as Tyra's (tools/tyra.py), whose rows and orders are nearly the same. The game has about half of these pictures, pixel for pixel
and at the arcade's places, in his table (0x0842F458, 304). The rest go where Marco has them in the player's clip of the arcade of 2026-12-23, or by the
likeness of the ones at their sides.

Two things of the sheet are in the colors of his palette and not in the arcade's: the fire of the pistol and of the heavy machine gun, which is the same
drawing as Tyra's and takes its colors from her sheet, and the light he gets into a slug in, blue there and fire in the arcade, as measured in the clip.

  python -I tools/walter.py [--preview OUT.gif or OUT.png] [--check]
"""
import functools
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape
import tyra
from by_shape import np, r
from tyra import one, steps

ROOT = tyra.ROOT
SHEET = os.path.join(ROOT, "art", "sprites", "aliados", "walter full.png")
TARGET = os.path.join(ROOT, "build", "walter.bin")
FRAMES_AT, ANIMATIONS_AT = 0x0842F458, 0x08406A50
BACK = (153, 217, 234)
# Entries 1 to 15 in the sheet, some in more than one color. 2 and 3, the gun's, have the clothes' colors of 5 and 6, so where the GBA has the picture they
# come from it: they are what lights up as he takes a weapon.
SHADES = [(248, 248, 232), None, None, (184, 176, 112), (112, 104, 56), [(56, 48, 16), (56, 48, 8)], [(16, 16, 8), (24, 16, 8)], (248, 232, 144), (208, 160, 88),
          (136, 88, 32), (64, 32, 0), (0, 96, 152), (0, 32, 96), (96, 96, 112), (32, 48, 48)]

# Top, bottom, where each picture starts and the last one ends.
ROWS = {name: (top, bottom, starts, False) for name, (top, bottom, starts) in {
    "idle": (264, 293, [11, 44, 77, 111, 142]), "legs": (264, 293, [147, 168]),
    "run": (478, 508, [11, 45, 77, 107, 137, 169, 202, 237, 272, 306, 340, 374, 405]),
    "runlegs": (519, 539, [10, 36, 69, 105, 129, 149, 170, 196, 227, 263, 288, 308, 326]), "runstart": (548, 567, [10, 35, 59, 80, 95]),
    "start": (578, 615, [12, 46, 79, 113, 145]), "turn": (627, 665, [11, 35]), "jump": (769, 795, [11, 45, 80, 114, 148, 182, 211]),
    "jumplegs": (803, 831, [16, 53, 87, 122, 155, 189, 210]), "leap": (850, 885, [13, 42, 74, 112, 143, 171, 191]),
    "leaplegs": (894, 916, [13, 45, 79, 117, 152, 187, 213]), "fire": (924, 953, [18, 72, 127, 184, 227, 269, 310, 351, 389, 426, 458]),
    "reload": (969, 1007, [17, 55, 95, 135, 176, 217, 258, 299, 340, 382, 422, 462, 502, 542, 585, 628, 671, 715, 761, 800]),
    "grenade": (1022, 1053, [15, 49, 85, 120, 154, 193, 221]), "knife": (1059, 1107, [15, 41, 72, 118, 165, 214, 257]),
    "slash": (1112, 1145, [15, 42, 68, 97, 141, 193, 241]), "kick": (1151, 1190, [15, 56, 97, 139, 183, 229, 274, 308]),
    "draw": (1197, 1229, [16, 45, 74, 106, 138, 172, 205, 234, 272]), "tilt": (1230, 1258, [15, 50, 83]), "up": (1265, 1291, [14, 47, 80, 113, 142]),
    "upturn": (1299, 1338, [15, 38]), "fireup": (1342, 1408, [12, 38, 64, 90, 116, 145, 173, 201, 230, 259, 288]), "duck": (1414, 1456, [14, 48, 85, 114]),
    "low": (1468, 1492, [14, 51, 87, 123, 156]), "crawl": (1498, 1522, [14, 51, 88, 125, 162, 200, 238, 273]), "lowturn": (1526, 1552, [15, 36]),
    "lowfire": (1557, 1586, [14, 67, 121, 176, 216, 256, 296, 336, 373, 409, 441]), "lowgren": (1628, 1656, [13, 49, 80, 114, 158, 198, 234]),
    "lowknife": (1701, 1736, [15, 58, 107, 143, 188, 233, 271, 305]), "lowslash": (1740, 1773, [15, 47, 75, 105, 149, 202, 251]),
    "chain": (1790, 1817, [16, 52, 86, 139, 198, 253]), "lowdraw": (1824, 1852, [16, 46, 75, 108, 140, 174, 207, 236, 274]),
    "down": (1936, 1971, [18, 45, 73, 93]), "firedown": (1978, 2032, [18, 41, 64, 87, 113, 136, 156]), "gun": (2207, 2236, [15, 57, 100, 143, 181]),
    "gunrun": (2398, 2427, [16, 61, 103, 144, 185, 229, 274, 319, 365, 412, 457, 502, 545]), "gunturn": (2434, 2472, [15, 43]),
    "gunduck": (2477, 2514, [14, 55, 95, 134, 170]), "gunjump": (2605, 2633, [15, 54, 94, 133, 173, 212, 248]),
    "gunleap": (2638, 2666, [15, 54, 94, 133, 173, 212, 248]), "heavy": (2671, 2699, [15, 78, 141, 204, 264]),
    "rocket": (2704, 2731, [13, 53, 93, 131, 170, 209, 248, 287, 327, 366, 403]), "pump": (2738, 2771, [14, 54, 92, 122, 155, 188, 235, 275, 316, 353]),
    "blast": (2781, 2811, [15, 57, 96, 137, 177, 219, 255]), "gungren": (2821, 2850, [15, 56, 99, 141, 181, 222, 260]),
    "gunknife": (2856, 2904, [15, 56, 98, 154, 212, 270, 322]), "gunslash": (2909, 2951, [15, 51, 77, 113, 164, 219, 274]),
    "gunkick": (2957, 2996, [15, 64, 113, 161, 212, 266, 319, 361]), "guntilt": (3001, 3035, [15, 59, 93]), "gunup": (3040, 3076, [15, 48, 80, 112, 141]),
    "gunupturn": (3089, 3136, [13, 36]), "heavyup": (3145, 3217, [13, 39, 64, 89, 113]), "aimup": (3222, 3271, [15, 44, 71, 98, 125, 156, 185]),
    "heavyarc": (3297, 3360, [16, 76, 133, 179, 234]), "guntilt2": (3368, 3412, [17, 61, 95]),
    "rocketup": (3425, 3474, [16, 41, 66, 90, 115, 142, 169, 197, 223, 248, 270]),
    "pumpup": (3488, 3538, [15, 40, 74, 106, 136, 162, 196, 227, 268, 306, 340, 372, 401]), "blastup": (3562, 3611, [17, 44, 71, 98, 127, 154, 176]),
    "gunkneel": (3630, 3672, [19, 61, 104, 144]), "lowgun": (3687, 3711, [15, 59, 103, 147, 188]),
    "lowguncrawl": (3714, 3738, [16, 60, 104, 148, 192, 236, 280, 321]), "lowgunturn": (3756, 3782, [16, 40]),
    "lowheavy": (3790, 3818, [13, 84, 153, 224, 291]), "lowrocket": (3823, 3854, [13, 65, 113, 160, 209, 260, 308, 356, 405, 455, 497]),
    "lowpump": (3863, 3896, [14, 64, 119, 169, 217, 266, 314, 364, 409, 457, 504, 551, 594]), "lowblast": (3918, 3946, [12, 60, 106, 155, 201, 250, 293]),
    "lowready": (3959, 3986, [12, 59, 106, 153, 197]), "lowgungren": (3991, 4027, [12, 52, 87, 124, 171, 213, 251]),
    "lowgunknife": (4088, 4124, [16, 52, 88, 124, 173, 222, 264, 300]), "lowgunslash": (4129, 4162, [16, 63, 111, 154, 214, 278, 338]),
    "gunchain": (4176, 4202, [17, 63, 106, 163, 233, 299]), "gundown": (4395, 4439, [20, 56, 89, 123]), "heavydown": (4444, 4507, [20, 57, 94, 130, 163]),
    "arcdown": (4532, 4592, [20, 75, 132, 172, 224]), "rocketdown": (4597, 4637, [20, 59, 98, 136, 173, 211, 250, 284]),
    "pumpdown": (4642, 4682, [20, 59, 95, 133, 171, 205]), "blastdown": (4688, 4730, [20, 58, 96, 133, 170, 207, 241]),
    "sandwich": (296, 336, [10, 44, 78, 112, 149, 186, 226, 264, 300, 334, 363]), "sneeze": (342, 377, [10, 44, 77, 108, 139, 170, 202, 235, 263]),
    "yawn": (382, 416, [10, 44, 78, 110, 141, 174, 209, 243, 277, 311, 345, 379, 413, 447, 482, 515, 547, 579, 608]),
    "scratch": (421, 450, [10, 44, 79, 113, 148, 183, 218, 253, 288, 323, 360, 395, 432, 467, 502, 537, 567]),
    "radio": (2241, 2273, [15, 57, 100, 144, 189, 233, 276, 318, 360, 402, 444, 486, 523]),
    "gunsneeze": (2279, 2316, [15, 58, 100, 141, 181, 221, 261, 301, 336]),
    "gunyawn": (2323, 2357, [15, 58, 101, 144, 187, 230, 273, 316, 359, 402, 445, 488, 531, 574, 617, 660, 701, 744, 782]),
    "gunscratch": (2362, 2394, [15, 57, 101, 143, 187, 230, 274, 317, 361, 404, 448, 491, 535, 578, 622, 665, 704]),
    "thumb": (2047, 2090, [12, 53, 94, 135, 173]), "gunthumb": (4752, 4791, [20, 62, 104, 146, 185]),
    "roll": (833, 868, [1065, 1100, 1137, 1172, 1211, 1251, 1288, 1320, 1359, 1393, 1435, 1472, 1500]),
    "board": (2104, 2159, [12, 52, 94, 138, 182, 220, 248]), "gunboard": (4810, 4863, [19, 65, 113, 170, 217, 252, 280]),
}.items()}

FRAMES = {
    0x00: ("idle", 0), 0x01: ("idle", 1), 0x02: ("idle", 2), 0x03: ("legs", 0), 0x04: ("fire", 0), 0x05: ("fire", 1), 0x06: ("fire", 4), 0x07: ("up", 0),
    0x08: ("up", 1), 0x09: ("up", 2), 0x0A: ("fireup", 0), 0x0B: ("fireup", 1), 0x0C: ("fireup", 4), 0x0D: ("fireup", 8), 0x0E: ("reload", 1),
    0x0F: ("reload", 3), 0x10: ("reload", 5), 0x11: ("reload", 11), 0x12: ("reload", 12), 0x13: ("low", 0), 0x14: ("low", 1), 0x15: ("low", 2),
    0x16: ("crawl", 0), 0x17: ("crawl", 2), 0x18: ("crawl", 4), 0x19: ("crawl", 6), 0x1A: ("duck", 0), 0x1B: ("duck", 1), 0x1C: ("duck", 2), 0x1E: ("idle", 1),
    0x21: ("runlegs", 0), 0x28: ("runlegs", 10), 0x29: ("runstart", 0), 0x2A: ("runstart", 1), 0x2B: ("runstart", 2), 0x2C: ("runstart", 3),
    0x2D: ("lowturn", 0), 0x2E: ("turn", 0), 0x2F: ("start", 1), 0x30: ("start", 2), 0x31: ("jump", 0), 0x32: ("jumplegs", 0), 0x33: ("jump", 4),
    0x34: ("jump", 5), 0x35: ("jumplegs", 4), 0x36: ("jumplegs", 5), 0x37: ("leap", 0), 0x38: ("leap", 2), 0x39: ("blast", 0), 0x3A: ("blast", 1),
    0x3B: ("blast", 2), 0x3C: ("blastup", 0), 0x3D: ("blastup", 1), 0x3E: ("blastup", 2), 0x3F: ("lowblast", 0), 0x40: ("lowblast", 1), 0x41: ("lowblast", 2),
    0x42: ("leaplegs", 0), 0x43: ("blastdown", 0), 0x44: ("blastdown", 1), 0x45: ("blastdown", 2), 0x46: ("leaplegs", 2), 0x47: ("leap", 5),
    0x48: ("leaplegs", 5), 0x4C: ("tilt", 0), 0x4D: ("tilt", 1), 0x4E: ("run", 0), 0x4F: ("run", 2), 0x50: ("run", 4), 0x51: ("run", 6), 0x52: ("run", 8),
    0x53: ("run", 10), 0x54: ("runlegs", 0), 0x55: ("runlegs", 2), 0x56: ("runlegs", 4), 0x57: ("runlegs", 6), 0x58: ("runlegs", 8), 0x59: ("runlegs", 10),
    0x5A: ("heavy", 0), 0x5B: ("heavy", 1), 0x5C: ("heavyup", 0), 0x5D: ("heavyup", 1), 0x5E: ("guntilt", 0), 0x5F: ("guntilt", 1), 0x60: ("heavyarc", 1),
    0x61: ("heavyarc", 3), 0x68: ("pump", 0), 0x71: ("pump", 1), 0x72: ("pump", 3), 0x73: ("rocketup", 0), 0x74: ("pumpup", 1), 0x75: ("pumpup", 4),
    0x76: ("rocket", 0), 0x77: ("rocket", 8), 0x78: ("rocket", 4), 0x79: ("rocketup", 0), 0x7A: ("rocketup", 3), 0x7B: ("aimup", 0), 0x7C: ("grenade", 0),
    0x7D: ("grenade", 1), 0x7E: ("grenade", 2), 0x7F: ("gun", 0), 0x80: ("gun", 1), 0x81: ("gun", 2), 0x82: ("gun", 3), 0x83: ("pumpup", 8),
    0x84: ("gunup", 1), 0x85: ("gunup", 2), 0x86: ("lowgun", 0), 0x87: ("lowgun", 1), 0x88: ("lowgun", 2), 0x89: ("lowguncrawl", 0), 0x8A: ("lowguncrawl", 2),
    0x8B: ("lowguncrawl", 4), 0x8C: ("lowguncrawl", 6), 0x8D: ("gunkneel", 0), 0x8E: ("gunkneel", 1), 0x8F: ("gunkneel", 2), 0x90: ("lowgunturn", 0),
    0x91: ("gunturn", 0), 0x92: ("gunduck", 1), 0x93: ("gunduck", 2), 0x94: ("gunjump", 0), 0x95: ("gunjump", 4), 0x96: ("gunleap", 4), 0x97: ("gunleap", 2),
    0x98: ("gunleap", 5), 0x99: ("gunrun", 0), 0x9A: ("gunrun", 2), 0x9B: ("gunrun", 4), 0x9C: ("gunrun", 6), 0x9D: ("gunrun", 8), 0x9E: ("gunrun", 10),
    0x9F: ("gungren", 0), 0xA0: ("gungren", 1), 0xA1: ("gungren", 2), 0xA2: ("gungren", 4), 0xA3: ("gunknife", 0), 0xA4: ("gunknife", 2),
    0xA5: ("gunknife", 3), 0xA6: ("gunknife", 5), 0xA7: ("lowgunknife", 3), 0xA8: ("lowgunknife", 4), 0xA9: ("lowgunknife", 6), 0xAA: ("knife", 0),
    0xAB: ("knife", 2), 0xAC: ("knife", 3), 0xAD: ("knife", 5), 0xAE: ("lowknife", 3), 0xAF: ("lowknife", 4), 0xB0: ("lowknife", 6), 0xB1: ("draw", 3),
    0xB2: ("draw", 6), 0xB3: ("draw", 7), 0xB4: ("lowgren", 0), 0xB5: ("lowgren", 1), 0xB6: ("lowgren", 3), 0xB7: ("lowgren", 5), 0xB8: ("pump", 6),
    0xB9: ("pump", 8), 0xBA: ("lowfire", 0), 0xBB: ("lowfire", 1), 0xBC: ("lowfire", 4), 0xBD: ("lowfire", 6), 0xBE: ("lowheavy", 0), 0xBF: ("lowheavy", 1), 0xC0: ("lowready", 0),
    0xC1: ("lowready", 1), 0xC2: ("lowrocket", 0), 0xC3: ("lowrocket", 2), 0xC4: ("lowpump", 1), 0xC5: ("lowpump", 2), 0xC6: ("down", 2),
    0xC7: ("firedown", 0), 0xC8: ("firedown", 1), 0xC9: ("firedown", 3), 0xCA: ("firedown", 4), 0xCB: ("firedown", 5), 0xCC: ("gundown", 2),
    0xCD: ("rocketdown", 1), 0xCE: ("pumpdown", 0), 0xCF: ("pumpdown", 1), 0xD0: ("heavydown", 0), 0xD1: ("heavydown", 1), 0xD2: ("gundown", 0),
    0xD3: ("gundown", 1), 0xD4: ("arcdown", 1), 0xD5: ("arcdown", 3), 0xD6: ("down", 0), 0xD7: ("down", 1), 0xD8: ("sandwich", 0), 0xD9: ("sandwich", 2),
    0xDA: ("sandwich", 6), 0xDB: ("sandwich", 8), 0xDC: ("sandwich", 9), 0xDD: ("radio", 3), 0xDE: ("radio", 7), 0xDF: ("radio", 9), 0xE0: ("radio", 10),
    0xE1: ("radio", 11), 0xE2: ("roll", 0), 0xE3: ("board", 0), 0xE4: ("board", 1), 0xE5: ("board", 4), 0xE6: ("gunboard", 0), 0xE7: ("gunboard", 1),
    0xE8: ("gunboard", 4), 0xE9: ("lowdraw", 3), 0xEA: ("lowdraw", 7), 0xEB: ("gunupturn", 0), 0xEC: ("guntilt2", 1), 0xED: ("aimup", 5), 0xF4: ("slash", 2),
    0xF5: ("slash", 3), 0xF6: ("slash", 5), 0xF7: ("gunslash", 1), 0xF8: ("gunslash", 2), 0xF9: ("gunslash", 3), 0xFA: ("gunslash", 5), 0xFB: ("lowslash", 1),
    0xFC: ("lowslash", 2), 0xFD: ("lowslash", 3), 0xFE: ("lowslash", 5), 0xFF: ("lowgunslash", 1), 0x100: ("lowgunslash", 2), 0x101: ("lowgunslash", 3),
    0x102: ("lowgunslash", 5), 0x109: ("lowgungren", 0), 0x10A: ("lowgungren", 1), 0x10B: ("lowgungren", 3), 0x10C: ("lowgungren", 5), 0x10D: ("sneeze", 3),
    0x10E: ("sneeze", 5), 0x10F: ("sneeze", 6), 0x110: ("sneeze", 7), 0x111: ("gunsneeze", 3), 0x112: ("gunsneeze", 5), 0x113: ("gunsneeze", 6),
    0x114: ("gunsneeze", 7), 0x115: ("kick", 2), 0x116: ("kick", 3), 0x117: ("kick", 4), 0x118: ("kick", 6), 0x119: ("gunkick", 2), 0x11A: ("gunkick", 3),
    0x11B: ("gunkick", 4), 0x11C: ("gunkick", 6), 0x11D: ("chain", 1), 0x11E: ("chain", 2), 0x11F: ("chain", 4), 0x120: ("gunchain", 1),
    0x121: ("gunchain", 2), 0x122: ("gunchain", 4),
}


# Left and top of the pictures that the GBA has not, as measured in the clip next to the legs, or next to a picture of the GBA's on screen near them.
MEASURED = {
    ("blast", 3): (-13, -20), ("blast", 5): (-13, -20), ("fire", 2): (-12, -18), ("fire", 3): (-12, -19), ("fire", 5): (-11, -21), ("fire", 6): (-11, -19),
    ("fire", 7): (-11, -19), ("fire", 8): (-11, -19), ("fire", 9): (-11, -20), ("grenade", 3): (-12, -19), ("grenade", 4): (-12, -19),
    ("grenade", 5): (-11, -20), ("gunduck", 0): (-11, -37), ("gunslash", 4): (-16, -24), ("gunup", 0): (-11, -30),
    ("gunup", 3): (-11, -30), ("idle", 3): (-11, -20), ("jump", 2): (-18, -21), ("jump", 3): (-18, -20), ("knife", 1): (-18, -20), ("leap", 3): (-12, -19),
    ("lowblast", 5): (-16, -26),
    ("lowfire", 7): (-13, -27), ("lowfire", 8): (-13, -27), ("lowfire", 9): (-13, -28), ("lowgren", 4): (-19, -26), ("lowgun", 3): (-14, -24),
    ("lowgunknife", 0): (-20, -36), ("lowgunknife", 1): (-20, -36), ("lowgunknife", 5): (-20, -36), ("lowgunslash", 0): (-31, -29),
    ("lowknife", 0): (-17, -26), ("lowknife", 5): (-18, -35), ("lowpump", 0): (-14, -27),
    ("lowpump", 4): (-17, -31), ("lowpump", 7): (-14, -27), ("lowpump", 9): (-14, -27), ("lowpump", 11): (-14, -27), ("lowready", 2): (-14, -27),
    ("lowready", 3): (-14, -27), ("lowrocket", 1): (-14, -27), ("lowrocket", 5): (-17, -31), ("lowrocket", 7): (-16, -28), ("lowrocket", 9): (-14, -27),
    ("lowslash", 0): (-18, -26), ("pump", 2): (-12, -20), ("pump", 4): (-12, -20), ("pump", 5): (-13, -20), ("pump", 7): (-11, -20), ("radio", 0): (-11, -19),
    ("radio", 1): (-11, -19), ("radio", 2): (-12, -20), ("radio", 4): (-12, -20), ("radio", 5): (-11, -19), ("radio", 6): (-11, -19),
    ("reload", 0): (-11, -19), ("reload", 2): (-11, -18), ("reload", 4): (-12, -18), ("reload", 7): (-12, -18), ("reload", 8): (-12, -18),
    ("rocket", 1): (-12, -20), ("rocket", 5): (-15, -20), ("rocket", 6): (-14, -20), ("rocket", 7): (-13, -20), ("rocket", 9): (-12, -20),
    ("sandwich", 1): (-11, -19), ("sandwich", 3): (-11, -20), ("sandwich", 4): (-11, -20), ("sandwich", 5): (-12, -20), ("sandwich", 7): (-11, -23),
    ("slash", 0): (-13, -20), ("slash", 4): (-12, -24), ("sneeze", 0): (-11, -19), ("sneeze", 1): (-11, -19), ("sneeze", 2): (-11, -18),
    ("start", 0): (-11, -37),
    # Crouched, by the feet, which stay as in the pictures of the GBA.
    ("lowfire", 1): (-13, -26), ("lowfire", 2): (-14, -26), ("lowfire", 3): (-14, -27), ("lowrocket", 3): (-16, -28), ("lowrocket", 4): (-17, -31),
    ("lowrocket", 6): (-17, -31), ("lowpump", 3): (-17, -31), ("lowpump", 5): (-16, -28), ("lowpump", 6): (-15, -27), ("lowblast", 3): (-16, -27),
    ("lowblast", 4): (-16, -27), ("lowheavy", 3): (-16, -26), ("lowslash", 4): (-13, -33), ("lowgunslash", 4): (-23, -33), ("gunduck", 3): (-12, -37),
    # Not in the clip: by the pack on his back, which stays as in the standing ones.
    ("yawn", 0): (-12, -20), ("gunyawn", 0): (-12, -20), ("scratch", 0): (-11, -20), ("gunscratch", 0): (-11, -20),
    # By the light under him, which is in one place in both rows.
    ("board", 3): (-21, -35), ("board", 5): (-16, -13), ("gunboard", 2): (-22, -38), ("gunboard", 3): (-14, -35), ("gunboard", 5): (-16, -13),
    # Standing and in the air, against the legs in the clip, also where the GBA has them a pixel or more from there: next to the others they jumped.
    ("blast", 2): (-13, -20), ("blast", 4): (-13, -20), ("heavy", 2): (-13, -18), ("heavy", 3): (-13, -18), ("firedown", 0): (-8, -17),
    ("firedown", 1): (-8, -17), ("firedown", 2): (-8, -17), ("firedown", 3): (-8, -17), ("firedown", 4): (-8, -17), ("firedown", 5): (-8, -17),
    ("sandwich", 2): (-11, -20), ("sandwich", 8): (-11, -26), ("sandwich", 9): (-11, -26), ("slash", 1): (-16, -20), ("slash", 3): (-12, -20),
    ("slash", 5): (-11, -24), ("radio", 3): (-13, -20), ("pump", 6): (-11, -20), ("heavyarc", 2): (-12, -56), ("arcdown", 2): (-15, -19),
}


# With both hands, a shot of each weapon ends in the next one's in the game's list, and so do these: the heavy machine gun's, the rest's, the shotgun's.
PUMP = [one("pump", 0), one("pump", 1), one("pump", 2, 2, 2, 2), one("pump", 3, 3, 3, 3, 4), one("pump", 4, 5, 5) + one("gun", 0), one("pump", 6, 7), one("pump", 8, 8, 8),
        one("pump", 7, 7), one("gun", 0)]
PUMP_UP = [one("pumpup", 0), one("pumpup", 1), one("pumpup", 2, 2, 2, 2), one("pumpup", 3, 3, 3, 4, 4, 5, 5), one("aimup", 4, 4, 5, 5), one("gunup", 0), one("gunup", 2), one("gunup", 0)]
BLAST = [one("blast", i % 6) for i in range(8)] + PUMP
BLAST_UP = [one("blastup", i % 6) for i in range(7)] + PUMP_UP
JUMP = [(3, 3, 2), (1, 0, 0, 0), (1, 2, 2), (3, 4, 5, 5), (4, 4, 3)]
LEAP = [(0,), (1, 1), (2, 2, 2), (2, 2, 2, 2), (3,), (3,), (3,), (3,), (4,), (4,), (5,), (5,)]
RUN = [(4, 5), (6, 7), (8, 9), (10, 11), (0, 1), (2, 3)]
# In the air at the end of a jump ahead the legs run on, two steps each. The game's go backwards.
FALL = [one("runlegs", *pair) for pair in ((3, 4), (5, 6), (7, 8), (9, 10), (11, 0), (1, 2))]


def rows(name, lists):
    return [one(name, *numbers) for numbers in lists]


# As Marco's step by step, in as many as the game has, whose blow comes on the same one.
KNIFE = [(0, 1), (2,), (3,), (4, 5), (4, 5), (4, 4, 5, 5, 5, 5, 4, 4), (1, 0)]
LOW_KNIFE = [(0,), (1,), (2,), (3,), (4,), (5, 6), (6,), (6,), (0,), (0,)]
LOW_SLASH = [(0,), (1, 1), (2,), (3,), (4, 5, 4), (5, 5), (5,), (2, 1), (1, 0)]
CHAIN = [(0, 1), (2,), (3, 4, 3, 4, 4), (4, 4), (2,), (1,)]
KICK = [(0, 1, 2, 2), (3,), (4, 4, 4, 5), (5,), (6,)]
GRENADE = [(0,), (1,), (2,), (3, 3), (3, 4, 4, 4)]
# Those that are not here show the frames above one by one, and the GBA's own where there is none.
ANIMATIONS = {
    0x01: rows("idle", [(0,), (1,), (2,), (3,)]), 0x03: rows("up", [(0,), (1,), (2,), (3,)]), 0x04: rows("gunup", [(0,), (1,), (2,), (3,)]),
    0x0D: rows("fire", [(0,), (1,), (2, 3, 3, 4), (4, 5, 5, 6, 6, 7, 7, 8, 8, 9)]), 0x0E: rows("fire", [(0,), (1,), (2, 3, 3, 4, 5, 6, 8)]),
    0x0F: [one("heavy", i % 4) for i in range(8)] + BLAST, 0x10: BLAST, 0x11: PUMP,
    0x12: rows("pump", [(0,), (1,), (2, 2, 2, 2, 3, 3, 3, 4, 4, 5, 5)]),
    0x13: rows("rocket", [(0, 1), (2, 3), (4,), (5, 5), (6, 6), (7, 7), (8,), (9,)]), 0x14: rows("rocket", [(6, 7), (8,), (9,)]),
    **{n: rows("fireup", [(0,), (1,), (2, 3, 3, 4, 4, 5), (6, 7, 8, 9)]) for n in (0x17, 0x18)},
    0x19: [one("heavyup", i % 4) for i in range(8)] + BLAST_UP, 0x1A: BLAST_UP, 0x1B: PUMP_UP, 0x1C: rows("pumpup", [(0,), (1,), (2, 2, 2, 2, 3, 3, 3, 4, 4, 5, 5)]),
    0x1D: rows("rocketup", [(0, 1), (2, 3), (4,), (5, 5, 5, 6), (7, 8)]) + [one("aimup", 4, 5)], 0x1E: [one("rocketup", 9), one("aimup", 4, 5)],
    0x24: rows("grenade", GRENADE) + [one("grenade", 4, 5, 5, 5)], 0x25: rows("gungren", GRENADE) + [one("gungren", 4, 5, 5, 5)],
    0x26: rows("knife", KNIFE), 0x27: rows("gunknife", KNIFE),
    0x28: rows("slash", [(0, 1), (2,), (3,), (4, 5, 4, 5), (4, 5), (3,), (0,)]), 0x29: rows("gunslash", [(0, 1), (2,), (3,), (4, 4, 4, 4), (4, 5), (1,), (0,)]),
    0x2C: rows("run", RUN), 0x2D: rows("gunrun", RUN), 0x2E: rows("jump", JUMP), 0x2F: rows("gunjump", JUMP), 0x30: rows("leap", LEAP), 0x31: rows("gunleap", LEAP),
    0x38: rows("firedown", [(0,), (1,), (2, 2, 3, 3, 4, 5)]),
    0x40: rows("draw", [(1, 3), (5, 6)]) + [one("idle", 0), one("draw", 7), one("tilt", 0)], 0x41: r("reload", 0, 18),
    0x42: [[("pumpdown", 1), ("rocketdown", 3), ("pumpdown", 2), ("pumpdown", 2), ("rocketdown", 4)], one("rocketdown", 2, 1, 1), one("gundown", 2)],
    0x4F: rows("runstart", [(0,), (1,), (2,), (3,)]) + [r("runlegs", i, i + 1) for i in range(0, 12, 2)],
    0x50: [r("runlegs", i, i + 1) for i in range(0, 12, 2)], 0x51: rows("runlegs", RUN),
    0x52: rows("jumplegs", [(0, 1, 2), (3, 3, 3, 4), (5, 5, 5), (5, 4, 4, 3), (3, 2, 1)]),
    0x54: rows("leaplegs", LEAP) + rows("leaplegs", [(5,), (5,)]) + FALL, 0x55: rows("leaplegs", [(5,), (5,)]) + FALL, 0x56: FALL,
    0x5B: rows("low", [(0,), (1,), (2,), (3,)]), 0x5C: rows("lowgun", [(0,), (1,), (2,), (3,)]),
    **{n: [r(row, 0, 1), r(row, 2, 3), r(row, 4, 5), one(row, 6)] for n, row in ((0x5D, "crawl"), (0x5E, "lowguncrawl"))},
    0x61: rows("lowfire", [(0,), (1,), (2, 3, 3, 4, 5, 6, 7, 9)]),
    0x62: [one("lowheavy", i % 4) for i in range(8)] + [one("lowrocket", 2, 9), one("lowrocket", 0) + one("lowready", 3)],
    0x63: [one("lowblast", i % 6) for i in range(8)] + [one("lowrocket", 2, 9), one("lowrocket", 0) + one("lowready", 3)],
    0x64: rows("lowpump", [(0,), (1,), (2, 2, 2, 2), (3, 3, 3, 5)]) + [one("lowpump", 5, 7, 7) + one("lowready", 0, 0, 0), one("lowpump", 9, 9, 11), one("lowpump", 11, 11, 11) + one("lowready", 0, 0, 0)],
    0x65: rows("lowpump", [(0,), (1,), (2, 2, 2, 2), (3, 3, 3), (5, 5), (7, 7)]), 0x66: rows("lowrocket", [(0, 1), (2, 3, 4, 5, 5, 6, 6, 7), (7, 8, 8, 9, 9)]),
    **{n: rows(row, [(0,), (1, 2), (3,), (4, 4, 5, 5, 5)]) for n, row in ((0x67, "lowgren"), (0x68, "lowgungren"))},
    0x69: rows("lowknife", LOW_KNIFE), 0x6A: rows("lowgunknife", LOW_KNIFE), 0x6B: rows("lowslash", LOW_SLASH), 0x6C: rows("lowgunslash", LOW_SLASH),
    0x6D: rows("chain", CHAIN), 0x6E: rows("gunchain", CHAIN), **{n: rows("lowdraw", [(1, 3), (5, 6), (7,)]) for n in range(0x6F, 0x73)},
    0x79: rows("start", [(0, 1, 2, 2), (2, 2, 3, 3), (2, 1, 1, 0)]), 0x7A: rows("gunduck", [(0, 1, 2, 2), (2, 2, 3, 3), (2, 1, 1, 0)]),
    **{n: [r(row, 0, 1), r(row, 2, 3), r(row, 4, 5)] for n, row in ((0x7B, "board"), (0x7C, "board"), (0x7D, "gunboard"))},
    **{n: rows("kick", KICK) for n in range(0x81, 0x85)}, 0x85: rows("gunkick", KICK),
}
ANIMATION_COUNT = 0x94

SNEEZE = ((0, 5), (1, 5), (2, 4), (3, 23), (7, 3), (6, 4), (5, 16), (6, 2), (7, 6), (6, 14), (5, 3), (6, 5), (7, 16), (4, 3), (3, 2), (2, 1), (1, 2), (0, 2))
# What src/mods/player_art.cpp plays by itself, a step for each entry. What he drinks, his nap and the radio are the arcade's step by step; the yawn and the scratching
# are not in the clip, and go by eye.
SETS = {
    "drink": steps("sandwich", (0, 2), (1, 3), (2, 2), (3, 2), (4, 2), (5, 2), (6, 2), (7, 3), *[(8, 3), (9, 3)] * 2, (8, 3), (7, 1), (6, 2), (5, 2), (4, 2), (3, 1), (2, 2), (1, 3), (0, 3)),
    "nap": steps("sneeze", *SNEEZE), "gunnap": steps("gunsneeze", *SNEEZE),
    "yawn": steps("yawn", *[(i, 4) for i in range(18)]), "gunyawn": steps("gunyawn", *[(i, 4) for i in range(18)]),
    "scratch": steps("scratch", *[(i, 3) for i in range(16)]), "gunscr": steps("gunscratch", *[(i, 3) for i in range(16)]),
    "radio": steps("radio", (0, 2), (1, 2), (2, 3), (3, 5), (4, 2), (5, 2), (6, 7), (9, 3), (10, 3), (9, 3), (11, 2), (6, 1), (9, 2), (10, 2), (9, 1), (11, 1), (9, 1), (10, 1), (9, 3),
                   (6, 1), (5, 1), (4, 2), (3, 2), (2, 2), (1, 2), (0, 4)),
    "victory": one("thumb", 1, 2, 3, 2, 1, 1, 0, 0), "gunwin": one("gunthumb", 1, 2, 3, 2, 1, 1, 0, 0),
    "roll": r("roll", 0, 11), "blank": [("roll", 12)],
}

# The fire of a shot, in the arcade's colors as in Tyra's sheet.
FIRES = {name: count for name, count in (("fire", 3), ("lowfire", 3), ("fireup", 4), ("firedown", 3), ("heavy", 4), ("heavyup", 4), ("heavyarc", 4), ("lowheavy", 4),
                                        ("heavydown", 4), ("arcdown", 4))}
FIRE_COLORS = [(136, 64, 0), (208, 112, 0), (248, 240, 176), (192, 160, 112)]
FIRE_ENTRIES = (1, 4, 8, 9, 10)
# The light of getting into a slug, for the entries 1, 12 and 13 of the sheet: the pictures 0, 2 and 4 are all in flames, and the others over a red disc.
FLAME = {1: (248, 248, 232), 12: (248, 224, 72), 13: (224, 160, 32)}
DISC = {1: (248, 248, 232), 12: (176, 64, 0), 13: (112, 0, 0)}
DISC_ROWS, SPARK = 8, (248, 224, 72)
# In the first two of those in flames, what is still his vest: a row over the ground, and from where to where on it. In the clip Marco's is there.
VEST = {
    0: [(-37, -9, -7), (-36, -8, -6), (-35, -7, -6), (-34, -7, -5), (-34, 10, 11), (-33, -7, -5), (-33, 10, 11), (-32, -7, -4), (-32, 2, 3), (-31, -7, -6),
        (-31, -5, -4), (-31, 1, 3), (-30, -7, -6), (-30, -5, -4), (-30, 1, 3), (-29, -9, -6), (-29, 1, 2), (-29, 3, 4), (-28, -8, -5), (-28, 2, 4), (-27, -8,
        -4), (-27, 2, 4), (-26, -6, -3), (-26, 2, 4), (-25, -7, -3), (-25, 2, 3), (-24, -8, -5), (-24, 2, 4), (-23, -8, -7), (-23, -3, -1)],
    2: [(-21, -9, -7), (-20, -8, -6), (-19, -7, -6), (-18, -7, -6), (-17, -7, -6), (-16, -7, -6), (-16, 2, 3), (-15, -7, -6), (-15, 2, 3), (-14, -7, -6),
        (-14, 2, 4), (-13, -9, -5), (-13, 2, 4), (-12, -8, -5), (-12, 3, 4), (-11, -7, -5), (-11, 3, 4), (-10, -8, -7), (-10, 2, 4)],
}


def code(color):
    return 0x8000 | color[0] >> 3 | (color[1] >> 3) << 5 | (color[2] >> 3) << 10


def fires(cels):
    """The arcade's colors for his fires, from hers, laid over his where most of their pixels fall on his fire. Says how many of them did in each."""
    if not os.path.exists(tyra.SHEET):
        return {}
    hers = by_shape.Cut(tyra.SHEET, tyra.BACK, {name: tyra.ROWS[name] for name in FIRES}, {}, tyra.FRAMES_AT)
    codes, score = [code(color) for color in FIRE_COLORS], {}
    for name, count in FIRES.items():
        for i in range(count):
            fire = hers.cels[name, i][2]
            ys, xs = np.nonzero(np.isin(fire, codes))
            if len(ys) < 12:
                continue
            left, top, picture = cels[name, i]
            can = np.pad(np.isin(picture, [0x4000 | entry for entry in FIRE_ENTRIES]), 80)
            best = max((int(can[ys + dy + 80, xs + dx + 80].sum()), -abs(dx), dy, dx) for dy in range(-40, 41) for dx in range(-40, 41))
            y, x = ys + best[2], xs + best[3]
            inside = (y >= 0) & (x >= 0) & (y < picture.shape[0]) & (x < picture.shape[1])
            y, x, ys, xs = y[inside], x[inside], ys[inside], xs[inside]
            on = np.isin(picture[y, x], [0x4000 | entry for entry in FIRE_ENTRIES])
            picture[y[on], x[on]] = fire[ys[on], xs[on]]
            score[name, i] = round(best[0] / max(1, int(np.isin(fire, codes).sum())), 2)
    return score


def light(cels):
    """The arcade's colors for the light of getting into a slug."""
    for row in ("board", "gunboard"):
        for i in range(6):
            left, top, picture = cels[row, i]
            vest = {(y, x) for y, a, b in VEST.get(i, []) for x in range(a, b)}
            was = picture.copy()
            for y, x in zip(*np.nonzero(np.isin(was, (0x4001, 0x400C, 0x400D)))):
                entry = int(was[y, x]) & 15
                if i % 2 == 0:
                    # His eyes and his teeth stay white, and in the last one all of him is under the light.
                    if (y + top, x + left) not in vest:
                        picture[y, x] = code(FLAME[entry])
                elif y >= picture.shape[0] - DISC_ROWS:
                    picture[y, x] = code(DISC[entry])
                elif np.isin(was[max(y - 1, 0):y + 2, max(x - 1, 0):x + 2], 0).sum() >= 5:
                    picture[y, x] = code(SPARK)


def guns_of(cut):
    """The entries 2 and 3, the gun's, where the GBA has the picture."""
    for number, (name, i) in FRAMES.items():
        left, top, image = by_shape.natives.rom_frame(number, table=FRAMES_AT)
        x0, y0, picture = cut.cels[name, i]
        dx, dy = cut.moves[number]
        for y, x in zip(*np.nonzero(np.isin(image & 15, (2, 3)))):
            py, px = y + top - y0 - dy, x + left - x0 - dx
            if 0 <= py < picture.shape[0] and 0 <= px < picture.shape[1] and picture[py, px] in (0x4005, 0x4006):
                picture[py, px] = 0x4000 | int(image[y, x] & 15)


def main():
    if not by_shape.ready(SHEET, TARGET, os.path.abspath(__file__), "walter"):
        return
    cut = by_shape.Cut(SHEET, BACK, ROWS, FRAMES, FRAMES_AT, shades=[shade or (-1, -1, -1) for shade in SHADES], place=by_shape.entry_place, measured=MEASURED)
    guns_of(cut)
    score = fires(cut.cels)
    light(cut.cels)
    # Around the middle of the first one, which is the GBA's.
    middle = None
    for i in range(12):
        left, top, picture = cut.cels["roll", i]
        ys, xs = np.nonzero(picture)
        middle = middle or (left + xs.mean(), top + ys.mean())
        cut.cels["roll", i] = int(round(middle[0] - xs.mean())), int(round(middle[1] - ys.mean())), picture
    cut.cels["roll", 12] = 0, 0, np.zeros((1, 1), np.uint16)
    cut.write(TARGET, {n: ANIMATIONS.get(n) for n in range(ANIMATION_COUNT) if n != 0x8F}, ANIMATIONS_AT, FRAMES, SETS, "walter")
    if "--check" in sys.argv:
        print({name: [cut.cels[name, i][:2] for i in range(len(row[2]) - 1)] for name, row in ROWS.items()})
        print("fires", score)
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        cut.colors = [(0, 0, 0)] + [(shade[0] if isinstance(shade, list) else shade) or (112, 104, 56) for shade in SHADES]
        numbers = [n for n in ANIMATIONS if n in cut.shown]
        cut.animated(out, (-40, -60, 50, 24), 8, 2, numbers) if out.endswith(".gif") else cut.strips(out, numbers, (-40, -60, 50, 24))


if __name__ == "__main__":
    main()
