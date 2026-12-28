"""All of each level in a small picture, for the map of the pause (src/mods/interface.cpp): build/level_maps.bin. With the player's colors and painted art, as prisoners_menu.py has its own.

--preview OUT.png draws all of them.

The file: "MSLM", u32 levels, then for each level of the ROM's table, by its number: u16 width and height, 0 for one with nothing to show, those of the small picture, and u32 where
that one is in the file. Its pixels are the game's colors, u16.
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path[:0] = [HERE, os.path.join(HERE, "editor")]
from PIL import Image

import fights
import levels
import prisoners_menu

TARGET = os.path.join(os.path.dirname(HERE), "build", "level_maps.bin")
# The map's box in the pause, in the canvas's pixels, lying or standing, and how many of the picture's there are for each of those. interface.cpp has the same.
LYING, STANDING, TIMES = (151, 37), (37, 110), 4


def small(level):
    """Its size and its picture."""
    near, far = prisoners_menu.layers_of(level)
    if near is None:
        return (0, 0), None
    box = max((LYING, STANDING), key=lambda one: min(one[0] / near.width, one[1] / near.height))
    times = min(box[0] / near.width, box[1] / near.height) * TIMES
    size = tuple(max(1, round(side * min(times, 1.0))) for side in near.size)
    return near.size, prisoners_menu.all_of(near, far).resize(size, Image.BOX)


def main():
    used = {fights.level_of(mission, part) for mission, parts in levels.PARTS.items() for part in range(parts)}
    count = max(used) + 1
    maps = [small(level) if level in used else ((0, 0), None) for level in range(count)]
    heads, data = b"", b""
    for size, picture in maps:
        heads += struct.pack("<4HI", *size, *(picture.size if picture else (0, 0)), 8 + 12 * count + len(data))
        if picture:
            data += prisoners_menu.codes(picture).tobytes()
    with open(TARGET, "wb") as file:
        file.write(b"MSLM" + struct.pack("<I", count) + heads + data)
    print(f"pause: {sum(1 for _, picture in maps if picture)} maps, {len(data) >> 10} KB")
    if "--preview" in sys.argv:
        sheet = Image.new("RGB", (6 * 620, (count + 5) // 6 * 160), (60, 0, 60))
        for level, (_, picture) in enumerate(maps):
            if picture:
                sheet.paste(picture.crop((0, 0, 612, 154)), (level % 6 * 620, level // 6 * 160))
        sheet.save(sys.argv[sys.argv.index("--preview") + 1])


if __name__ == "__main__":
    sys.exit(main())
