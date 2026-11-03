#!/usr/bin/env python3
"""List the camera zones of a level from the ROM, and how much of the view would have no art in them.

Usage: python -I tools/zones.py LEVEL [LEVEL ...]    LEVEL is an index in the game's table at 0x0809CB04
       python -I tools/zones.py mission:part

Word 3 of a level's entry points to its zones, 16 bytes each: a trigger rectangle (x, y, width, height, as s16),
then the box the camera stays in while the player is in that rectangle (x, y, width, height). Y grows up from the
bottom of the world, and a box or rectangle goes down from y, so the camera's y runs from y - height to y. A width
or height of -1 ends the list. For each zone it prints what the GBA could show with that box, and how much of a
320x224 view centered on the camera at the corners of the box has no art in the level layer, which is black
only if no far layer shows through.
"""
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = open(os.path.join(ROOT, "rom", "MSA.gba"), "rb").read()
BASE = 0x08000000
LEVELS = 0x0809CB04
MISSIONS = {**{i: 0x083CD2D0 + i * 4 for i in range(6)}, **{i: 0x083CD2E8 + (i - 6) * 4 for i in range(6, 9)},
            **{i: 0x083CD2F4 + (i - 9) * 4 for i in range(9, 12)}}


def u16(addr):
    return struct.unpack_from("<H", ROM, addr - BASE)[0]


def s16(addr):
    return struct.unpack_from("<h", ROM, addr - BASE)[0]


def u32(addr):
    return struct.unpack_from("<I", ROM, addr - BASE)[0]


def level_of_part(mission, part):
    return u16(u32(u32(MISSIONS[mission]) + 4) + part * 0x24 + 2)


def art_cells(regions):
    """The set of cells of a layer whose art is not blank."""
    cells = set()
    while u32(regions + 8):
        x0, y0, x1, y1 = s16(regions), s16(regions + 2), s16(regions + 4), s16(regions + 6)
        chunk = u32(regions + 8)
        width, table, data = u16(chunk + 4), u32(chunk + 8), u32(chunk + 12)
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                cell = u16(data + ((y - y0) * width + (x - x0)) * 2) & 0x0FFF
                if any(u16(table + cell * 8 + corner * 2) & 0x3FF for corner in range(4)):
                    cells.add((x, y))
        regions += 12
    return cells


def layers(level):
    """Each layer's world size, regions and whether it moves with the camera: its header has them in turn."""
    return u32(LEVELS + level * 0x24)


def zones(level):
    rules = u32(LEVELS + level * 0x24 + 0xC)
    found = []
    while s16(rules + 4) != -1 and s16(rules + 6) != -1:
        found.append(tuple(s16(rules + i * 2) for i in range(8)))
        rules += 16
    return rules, found


def report(level):
    entry = LEVELS + level * 0x24
    header = u32(entry)
    size = u32(header + 4)
    world_w, world_h = size >> 16, size & 0xFFFF
    regions = u32(header + 12)
    cells = art_cells(regions)
    print(f"level {level}: world {world_w}x{world_h}, regions {regions:08X}, script {u32(entry + 8):08X}, zones {u32(entry + 0xC):08X}")
    for tx, ty, tw, th, bx, by, bw, bh in zones(level)[1]:
        seen_x0, seen_x1 = bx, bx + bw + 240
        seen_y0, seen_y1 = by - bh, by + 160
        missing = []
        for cam_x, cam_y, name in ((bx, by, "top left"), (bx + bw, by, "top right"), (bx, by - bh, "bottom left"), (bx + bw, by - bh, "bottom right")):
            left = max(0, min(cam_x - 40, max(world_w - 320, 0)))
            top_row = world_h - 160 - cam_y - 32
            blank = sum((x // 16, y // 16) not in cells for x in range(left, left + 320, 16) for y in range(top_row, top_row + 224, 16))
            if blank:
                missing.append(f"{name} {blank * 100 // (20 * 14)}%")
        print(f"  trigger x {tx}..{tx + tw} y {ty - th}..{ty}: camera x {bx}..{bx + bw} y {by - bh}..{by}; the GBA shows x {seen_x0}..{seen_x1} y {seen_y0}..{seen_y1}" +
              (f"; no art: {', '.join(missing)}" if missing else ""))


def main():
    for text in sys.argv[1:]:
        report(level_of_part(*map(int, text.split(":"))) if ":" in text else int(text))


if __name__ == "__main__":
    main()
