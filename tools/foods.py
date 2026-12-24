"""Food from the player's sheet of the arcade's items, for src/mods/foods.cpp: build/foods.bin.

art/sprites/items y objetos.png is Magma Dragoon's rip of the items of the Metal Slug games: see CREDITS.md. Of its food the GBA has every second picture
of the fish, the bread, the can and the turkey, and one of the bananas, pixel for pixel in fewer colors (0x0875DDB4), so those give their place and the
rest goes between them, also as the can and the bread go bad. The others are new, each a few sets, with its middle over its place and its bottom on it:
its name, as it lies there, over and over; with an f at the end, as it falls, by its middle; with an l, once as it lands; and with a b, as it goes bad.

  python -I tools/foods.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape  # noqa: E402
import japanese  # noqa: E402  Which puts Pillow and numpy in reach.
import numpy as np  # noqa: E402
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
}
FRAMES = {**{27 + i: ("fish", i) for i in range(6)}, 33: ("bread", 0), 36: ("bread", 6), 37: ("bread", 8), 38: ("bread", 10), 39: ("bread", 12), 40: ("bread", 14),
          **{13 + i: ("can", 2 * i) for i in range(9)}, 9: ("turkey", 0), 10: ("turkey", 2), 11: ("turkey", 4), 12: ("turkey", 6), 7: ("banana", 0)}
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


def main():
    if not by_shape.ready(SHEET, TARGET, os.path.abspath(__file__), "foods"):
        return
    cut = by_shape.Cut(SHEET, None, ROWS, FRAMES, FRAMES_AT)
    image = np.array(Image.open(SHEET).convert("RGBA"))
    codes, sets = japanese.codes_of(image, image[:, :, 3] >= 128), {}

    def middle(picture):
        return -(picture.shape[1] // 2), -(picture.shape[0] // 2) - OVER, picture

    for name, (top, bottom, columns) in NEW.items():
        # What falls on one floor has one bottom, so the dust that a landing raises does not move it.
        ground = max(top + int(np.nonzero(codes[top:bottom, a:b])[0].max()) + 1 for a, b in columns)
        for i, (a, b) in enumerate(columns):
            ys, _ = np.nonzero(codes[top:bottom, a:b])
            y0, y1 = top + int(ys.min()), top + int(ys.max()) + 1
            picture = codes[y0:y1, a:b]
            cut.cels[name, i] = middle(picture) if name.endswith("f") and name not in ("dimsumf", "basketf", "dietf") else (-(picture.shape[1] // 2), y0 - ground, picture)
        sets[name] = r(name, 0, len(columns) - 1)
    for i in range(16):
        cut.cels["bananaf", i] = middle(cut.cels["banana", i][2])
    sets["bananaf"] = r("bananaf", 0, 15)
    cut.write(TARGET, ANIMATIONS, ANIMATIONS_AT, FRAMES, sets, "foods")
    if "--preview" in sys.argv:
        cut.strips(sys.argv[sys.argv.index("--preview") + 1], None, (-20, -70, 20, 12))


if __name__ == "__main__":
    main()
