"""What is under water, from the player's sheets in art/sprites/dentro del agua, for src/mods/sea_art.cpp: build/squid.bin, build/mine.bin and
build/sea_back.bin.

calamar gigante.png is Metal Slug 5's squid: the GBA's 21 frames (0x087C0738) are in it pixel by pixel, with those between them. mina sensor.png has the
GBA's eight frames of the mine (0x087C1548) in the arcade's colors. fondo para el mar y mejor paleta.png is DZK's rip of Metal Slug 5's stage 4-2: its
background, eight pictures of 512 by 384 that go round sideways, with the light of the surface moving. The new colors of the rocks are that sheet's too,
and are in sea_art.cpp.

  python -I tools/sea.py [--preview OUT.png]
"""
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import by_shape

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEETS = os.path.join(ROOT, "art", "sprites", "dentro del agua")
SQUID, MINE, BACK = (os.path.join(SHEETS, name) for name in ("calamar gigante.png", "mina sensor.png", "fondo para el mar y mejor paleta.png"))
SQUID_TARGET, MINE_TARGET, BACK_TARGET = (os.path.join(ROOT, "build", name) for name in ("squid.bin", "mine.bin", "sea_back.bin"))

SQUID_ROWS = {
    "swim": (20, 62, [20, 150, 280, 410, 539, 660], False), "curl": (66, 118, [24, 153, 281, 408, 537, 662], False),
    "glide": (135, 175, [20, 149, 278, 407, 536, 666], False), "open": (188, 252, [20, 150, 280, 405, 536, 660], False),
    "close": (256, 314, [20, 152, 248, 359, 488, 615], False), "still": (330, 366, [20, 150, 280, 408, 534], False),
    "die": (372, 424, [30, 154, 244, 325, 405, 486, 568], False), "gone": (424, 490, [36, 134, 232, 330, 430, 498, 560], False),
}
SQUID_FRAMES = {
    0x0: ("swim", 0), 0x1: ("swim", 2), 0x2: ("swim", 4), 0x3: ("curl", 1), 0x4: ("curl", 3), 0x5: ("glide", 0), 0x6: ("glide", 2), 0x7: ("glide", 4),
    0x8: ("open", 2), 0x9: ("open", 4), 0xA: ("close", 0), 0xB: ("close", 1), 0xC: ("close", 3), 0xD: ("still", 0), 0xE: ("still", 2),
    0xF: ("die", 0), 0x10: ("die", 2), 0x11: ("die", 4), 0x12: ("gone", 0), 0x13: ("gone", 2), 0x14: ("gone", 4),
}
SWIMS = [[("swim", 0), ("swim", 1)], [("swim", 2), ("swim", 3)], [("swim", 4), ("curl", 0)], [("curl", 1)], [("curl", 2)], [("curl", 3), ("curl", 4)]]
# As it goes for someone its first picture is lit, in the colors of the sheet's second swatch.
SQUID_ANIMATIONS = {
    0: SWIMS, 1: SWIMS, 2: [[("glide", 0), ("glide", 1)], [("glide", 2), ("glide", 3)], [("glide", 4)]], 3: [[("open", 2), ("open", 3)], [("lit", 0)], [("close", 0)]],
    4: [[("close", 1), ("close", 2)], [("close", 3), ("close", 4)]], 5: [[("still", 0), ("still", 1)], [("still", 2), ("still", 3)]],
    6: [[("die", 0), ("die", 1)], [("die", 2), ("die", 3)], [("die", 4), ("die", 5)], [("gone", 0), ("gone", 1)], [("gone", 2), ("gone", 3)], [("gone", 4), ("gone", 5)]],
}
SQUID_AT, SQUID_ANIMATIONS_AT = 0x087C0738, 0x087C0884
SWATCH, SWATCH_ROWS = range(543, 660, 8), (334, 343)

MINE_ROWS = {"mine": (28, 64, [20, 53, 89, 125, 163, 201, 239, 276, 320], False)}
MINE_FRAMES = {n: ("mine", n) for n in range(8)}
MINE_AT, MINE_ANIMATIONS_AT = 0x087C1548, 0x087C15C0

BACK_WIDTH, BACK_HEIGHT, BACK_LEFTS, BACK_TOPS = 512, 384, (10, 540), (50, 460, 870, 1280)


def bgr555(rgb):
    rgb = rgb.astype(np.uint16)
    return rgb[..., 0] >> 3 | rgb[..., 1] >> 3 << 5 | rgb[..., 2] >> 3 << 10


def squid():
    if not by_shape.ready(SQUID, SQUID_TARGET, os.path.abspath(__file__), "squid"):
        return
    pixels = np.array(Image.open(SQUID).convert("RGB"))
    cut = by_shape.Cut(SQUID, tuple(int(v) for v in pixels[0, 0]), SQUID_ROWS, SQUID_FRAMES, SQUID_AT)
    plain, lit = (0x8000 | bgr555(pixels[row, list(SWATCH)]) for row in SWATCH_ROWS)
    left, top, picture = cut.cels["open", 4]
    red = picture.copy()
    for a, b in zip(plain, lit):
        red[picture == a] = b
    missing = int(((picture != 0) & ~np.isin(picture, plain)).sum())
    if missing:
        print(f"squid: {missing} pixels with no color to light")
    cut.cels["lit", 0] = (left, top, red)
    cut.write(SQUID_TARGET, SQUID_ANIMATIONS, SQUID_ANIMATIONS_AT, SQUID_FRAMES, {}, "squid")
    if "--preview" in sys.argv:
        cut.strips(sys.argv[sys.argv.index("--preview") + 1], None, (-64, -34, 66, 34))


def mine():
    if not by_shape.ready(MINE, MINE_TARGET, os.path.abspath(__file__), "mine"):
        return
    cut = by_shape.Cut(MINE, None, MINE_ROWS, MINE_FRAMES, MINE_AT)
    cut.write(MINE_TARGET, {0: None, 1: None}, MINE_ANIMATIONS_AT, MINE_FRAMES, {}, "mine")


def back():
    if not by_shape.ready(BACK, BACK_TARGET, os.path.abspath(__file__), "sea back"):
        return
    pixels = np.array(Image.open(BACK).convert("RGB"))
    pictures = [pixels[y:y + BACK_HEIGHT, x:x + BACK_WIDTH] for y in BACK_TOPS for x in BACK_LEFTS]
    if any((picture == (138, 255, 0)).all(axis=2).any() for picture in pictures):
        print("sea back: the sheet is not the one this tool knows, nothing written")
        return
    with open(BACK_TARGET, "wb") as f:
        f.write(b"MSAB" + struct.pack("<HHH", BACK_WIDTH, BACK_HEIGHT, len(pictures)))
        for picture in pictures:
            f.write((0x8000 | bgr555(picture)).astype("<u2").tobytes())
    print(f"sea back: {len(pictures)} pictures")


if __name__ == "__main__":
    squid()
    mine()
    back()
