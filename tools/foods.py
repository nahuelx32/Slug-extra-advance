"""Food from the player's sheet of the arcade's items, for src/mods/foods.cpp: build/foods.bin.

art/sprites/items y objetos.png is Magma Dragoon's rip of the items of the Metal Slug games: see CREDITS.md. Of its food the GBA has every second picture
of the fish, the bread, the can and the turkey, and one of the bananas, pixel for pixel in fewer colors (0x0875DDB4), so those give their place and the
rest goes between them, also as the can and the bread go bad. The others are new, each a few sets, with its middle over its place and its bottom on it:
its name, as it lies there, over and over; with an f at the end, as it falls, by its middle; with an l, once as it lands; and with a b, as it goes bad.

And what is not food: the gold coin, the gems and the treasure chest, which the GBA has too and no level uses, every second picture of theirs, which gives their places,
the rest of what the arcade has to pick up (THINGS), and the shell that fires as usual, NORM, for the item of the game that has no picture (kind 18).

  python -I tools/foods.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape  # noqa: E402
import japanese  # noqa: E402  Which puts Pillow and numpy in reach.
import natives  # noqa: E402
import numpy as np  # noqa: E402
import sprite_art  # noqa: E402
from by_shape import r  # noqa: E402
from PIL import Image  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "items y objetos.png")
TARGET = os.path.join(ROOT, "build", "foods.bin")
FRAMES_AT, ANIMATIONS_AT = 0x0875DDB4, 0x087589D8

ROWS = {
    "fish": (446, 481, [13, 45, 77, 105, 138, 172, 207], False),
    "bread": (446, 481, [210, 232, 255, 279, 303, 327, 351, 375, 398, 419, 441, 462, 482, 501, 530, 557, 581], False),
    "can": (490, 525, [15, 33, 55, 79, 103, 123, 143, 164, 189, 215, 244, 273, 302, 330, 357, 386, 416, 444], False),
    "turkey": (490, 525, [452, 481, 512, 544, 575, 606, 637, 667, 698, 730, 763, 794], False),
    "banana": (619, 641, [171, 191, 215, 239, 261, 281, 299, 319, 341, 364, 388, 411, 433, 453, 471, 491, 511], False),
    "coin": (1613, 1629, [648, 664, 680, 696, 713, 728, 742, 758, 772, 784], False),
    "gemred": (1717, 1728, [415, 424, 435, 447, 459, 472, 486, 502, *range(518, 662, 11)], False),
    "chest": (1731, 1760, [516, 542, 570, 598, 627, 656, 687, 718, 752, 787], False),
}
FRAMES = {**{27 + i: ("fish", i) for i in range(6)}, 33: ("bread", 0), 36: ("bread", 6), 37: ("bread", 8), 38: ("bread", 10), 39: ("bread", 12), 40: ("bread", 14),
          **{13 + i: ("can", 2 * i) for i in range(9)}, 9: ("turkey", 0), 10: ("turkey", 2), 11: ("turkey", 4), 12: ("turkey", 6), 7: ("banana", 0),
          0x16: ("coin", 0), 0x17: ("coin", 2), 0x18: ("coin", 4), 0x19: ("coin", 5), 0x1A: ("coin", 7), **{0x3A + i: ("gemred", 2 + i) for i in range(6)}, 0x40: ("gemred", 8),
          0x49: ("chest", 0), 0x4A: ("chest", 5), 0x4B: ("chest", 7), 0x4C: ("chest", 1), 0x4D: ("chest", 3)}
ANIMATIONS = {5: None, 6: None, 7: None, 8: r("turkey", 0, 10), 9: None, 10: [r("can", 1, 3), r("can", 4, 5)], 11: None, 12: [r("bread", 1, 3)], 13: None,
              14: [r("can", 6, 7), r("can", 8, 9), r("can", 10, 11), r("can", 12, 13), r("can", 14, 15), r("can", 16, 16)],
              15: [r("bread", 4, 5), r("bread", 6, 7), r("bread", 8, 9), r("bread", 10, 11), r("bread", 12, 13), r("bread", 14, 14)]}

# The new ones: the rows of the sheet, and where its pictures are across, as lists of their left and right.
APPLE = [(15, 25), (29, 39), (43, 53), (57, 67), (71, 82), (86, 97), (101, 113), (117, 128), (132, 145), (149, 162), (166, 178), (182, 193), (197, 207), (211, 221), (225, 235), (239, 249), (253, 263),
         (267, 277), (281, 291), (295, 306), (310, 321), (325, 337), (341, 352), (356, 369), (373, 386), (390, 402), (406, 417), (421, 431), (435, 445), (448, 458)]
CARROT = [(427, 440), (443, 460), (463, 486), (490, 513), (517, 539), (543, 562), (566, 580), (585, 595), (600, 613), (617, 635), (639, 661), (665, 688), (693, 715), (718, 738), (741, 755)]
SINGLE = [(15, 31), (35, 54), (58, 74), (78, 88), (93, 109), (112, 131), (134, 149), (154, 164)]
PEAR = [(517, 528), (533, 545), (549, 561), (564, 577), (581, 593), (597, 607), (613, 623), (630, 640), (646, 657), (661, 673), (677, 689), (693, 706), (709, 721), (727, 737), (743, 753), (758, 768)]
CABBAGE = [(16, 32), (37, 56), (62, 85), (90, 117), (122, 143), (150, 168), (172, 194), (199, 223), (228, 252), (257, 282), (286, 309), (314, 335), (340, 356), (361, 380), (385, 407), (412, 436), (440, 464),
           (469, 493), (497, 521), (525, 546)]
RADISH = [(16, 44), (47, 75), (81, 108), (113, 141), (145, 170), (174, 197), (202, 221), (226, 242), (248, 261), (266, 280), (285, 299), (304, 320), (325, 336), (342, 353), (358, 370), (375, 390), (395, 411),
          (416, 433), (438, 455), (460, 477), (482, 499), (504, 521)]
MELON = [(16, 34), (39, 61), (66, 93), (97, 125), (130, 158), (165, 184), (188, 208), (212, 232), (236, 256), (260, 280), (284, 302), (306, 325), (329, 347), (351, 370), (374, 394), (398, 418), (422, 442),
         (446, 466), (470, 488), (492, 511)]
MEAT = [(591, 603), (606, 623), (626, 650), (654, 678), (682, 704), (707, 723)]
BASKET = [(16, 44), (48, 75), (80, 107), (112, 140), (145, 173), (177, 205), (210, 238), (243, 271), (276, 304), (309, 337), (342, 370), (376, 406)]
STEAMER = [(40, 64), (69, 98), (103, 133), (138, 169), (175, 207), (212, 242), (247, 278), (282, 312), (317, 349), (353, 373), (378, 398), (403, 423), (428, 448), (453, 473), (478, 498), (503, 523), (528, 548), (553, 573)]
JAR = [(12, 41), (46, 75), (80, 109), (114, 143), (148, 177), (182, 211), (216, 245), (250, 279), (284, 313), (317, 346), (350, 379), (382, 411), (415, 444), (448, 477), (481, 510), (514, 543), (547, 576), (580, 609)]
OVER = 9  # How far over its place the middle of one that falls is.
NEW = {
    "apple": (588, 606, APPLE[:1]), "applef": (588, 606, APPLE), "carrot": (550, 581, CARROT[3:4]), "carrotf": (553, 581, CARROT),
    "single": (619, 641, SINGLE[1:2]), "singlef": (619, 641, SINGLE), "pear": (619, 641, PEAR[2:3]), "pearf": (619, 641, PEAR),
    "cabbage": (650, 676, CABBAGE[4:5]), "cabbagef": (650, 676, CABBAGE[5:]), "cabbagel": (650, 676, CABBAGE[:5]),
    "radish": (686, 715, RADISH[13:22]), "radishf": (686, 715, RADISH[:10]), "radishl": (686, 715, RADISH[10:13]),
    "melon": (724, 746, MELON[4:5]), "melonf": (724, 746, MELON[5:]), "melonl": (724, 746, MELON[:5]),
    "meat": (446, 481, MEAT[3:4]), "meatf": (446, 481, MEAT), "basket": (546, 580, BASKET[:1]), "basketf": (546, 580, BASKET[:1]), "basketb": (539, 580, BASKET[1:]),
    "dimsum": (755, 819, STEAMER[9:]), "dimsumf": (755, 819, STEAMER[:1]), "dimsuml": (755, 819, STEAMER[1:9]),
    "diet": (392, 426, JAR), "dietf": (392, 426, JAR[:1]),  # The jar of diet pills, of its medicines.
}
# What is to pick up and not to eat, in the same way, as they are in the sheet. What stands or lies falls as it is.
SPARKLES = {"gemblue": (1749, 17 - 415), "gemyel": (1749, 266 - 415)}  # The red one's pictures in other colors: from which row, and how far to its side.
THINGS = {
    "case": (1612, 1632, [(14, 35), (40, 61), (66, 87), (92, 113), (118, 139), (144, 165), (170, 191)]),
    "letterf": (1612, 1633, [(201, 217), (219, 232), (237, 246), (253, 258), (264, 273), (278, 291), (295, 311), (316, 325), (330, 343)]),
    "letterl": (1612, 1633, [(348, 365)]), "letter": (1612, 1633, [(370, 389)]),
    "bear": (1609, 1629, [(398, 415), (420, 437), (442, 459), (464, 481), (486, 503)]), "medal": (1614, 1629, [(511, 528), (532, 550), (554, 572), (576, 593), (597, 616), (619, 641)]),
    "doll": (1707, 1728, [(16, 41), (44, 69), (72, 97), (100, 124), (127, 151)]), "poop": (1696, 1726, [(156, 174), (178, 197), (202, 222), (226, 244), (248, 269), (273, 296)]),
}
# In which order those that do not just go through their pictures do: the light goes over the case once a second, the toys sway, and the chest shines and then lifts its lid.
ORDER = {"case": [0] * 18 + [i for i in range(1, 7) for _ in range(2)], "bear": [0, 1, 2, 3, 4, 3, 2, 1], "doll": [0, 1, 2, 3, 4, 3, 2, 1], "chest": [0, 4, 5, 6, 7, 8, 1, 2, 3, 2]}
# The shell NORM: its row and its pictures, in the place of the other one, A.P., frame 0A of the items' table, and its light once a second as the player's items have.
NORM, NORM_FRAME, ITEMS_AT = (60, 102, [(501, 526), (531, 556), (561, 586), (591, 616), (621, 646), (651, 676)]), 0x0A, 0x08758628


def main():
    if not by_shape.ready(SHEET, TARGET, os.path.abspath(__file__), "foods"):
        return
    cut = by_shape.Cut(SHEET, None, ROWS, FRAMES, FRAMES_AT)
    image = np.array(Image.open(SHEET).convert("RGBA"))
    codes, sets = japanese.codes_of(image, image[:, :, 3] >= 128), {}

    def middle(picture):
        return -(picture.shape[1] // 2), -(picture.shape[0] // 2) - OVER, picture

    for name, (top, bottom, columns) in {**NEW, **THINGS}.items():
        # What falls on one floor has one bottom, so the dust that a landing raises does not move it.
        ground = max(top + int(np.nonzero(codes[top:bottom, a:b])[0].max()) + 1 for a, b in columns)
        for i, (a, b) in enumerate(columns):
            ys, _ = np.nonzero(codes[top:bottom, a:b])
            y0, y1 = top + int(ys.min()), top + int(ys.max()) + 1
            picture = codes[y0:y1, a:b]
            cut.cels[name, i] = middle(picture) if name.endswith("f") and name not in ("dimsumf", "basketf", "dietf") else (-(picture.shape[1] // 2), y0 - ground, picture)
            if name in THINGS and i and not name.endswith("f"):  # They stay where they are, whatever sparkles at their sides.
                before, above, last = cut.cels[name, i - 1]
                cut.cels[name, i] = (before + sprite_art.best_row_dx(last, picture, y0 - ground - above), y0 - ground, picture)
        sets[name] = r(name, 0, len(columns) - 1)
    for i in range(16):
        cut.cels["bananaf", i] = middle(cut.cels["banana", i][2])
    sets["bananaf"] = r("bananaf", 0, 15)
    for name in ("coin", "gemred", "chest"):
        sets[name] = r(name, 0, sum(1 for key in cut.cels if key[0] == name) - 1)
    for name, (row, aside) in SPARKLES.items():
        for i, (a, b) in enumerate(zip(ROWS["gemred"][2], ROWS["gemred"][2][1:])):
            left, y, red = cut.cels["gemred", i]
            ys, xs = np.nonzero(codes[ROWS["gemred"][0]:ROWS["gemred"][1], a:b])
            x0, y0 = a + int(xs.min()) + aside, row + int(ys.min())
            cut.cels[name, i] = (left, y, codes[y0:y0 + red.shape[0], x0:x0 + red.shape[1]])
            if not np.array_equal(cut.cels[name, i][2] != 0, red != 0):
                raise SystemExit(f"foods: picture {i} of {name} is not the red one's shape")
        sets[name] = r(name, 0, len(ROWS["gemred"][2]) - 2)
    # The A.P. shell's place, by the middle and the bottom of what the game's frame shows.
    left, y, shown = natives.rom_frame(NORM_FRAME, table=ITEMS_AT)
    ys, xs = np.nonzero(shown)
    middle_x, bottom_y = left + (int(xs.min()) + int(xs.max()) + 1) // 2, y + int(ys.max()) + 1
    top, bottom, columns = NORM
    for i, (a, b) in enumerate(columns):
        ys, xs = np.nonzero(codes[top:bottom, a:b])
        picture = codes[top + int(ys.min()):top + int(ys.max()) + 1, a + int(xs.min()):a + int(xs.max()) + 1]
        cut.cels["norm", i] = (middle_x - picture.shape[1] // 2, bottom_y - picture.shape[0], picture)
    light = [i for i in range(1, len(columns)) for _ in range(sprite_art.ITEM_STEPS)]
    sets["norm"] = [("norm", i) for i in [0] * (sprite_art.ITEM_PERIOD - len(light)) + light]
    left, y, picture = cut.cels["norm", 0]
    cut.cels["normt", 0] = (left, y, sprite_art.taken_blue(picture))  # As it is taken.
    sets["normt"] = r("normt", 0, 0)
    for name, order in ORDER.items():
        sets[name] = [(name, i) for i in order]
    cut.write(TARGET, ANIMATIONS, ANIMATIONS_AT, FRAMES, sets, "foods")
    if "--preview" in sys.argv:
        cut.strips(sys.argv[sys.argv.index("--preview") + 1], None, (-20, -70, 20, 12))


if __name__ == "__main__":
    main()
