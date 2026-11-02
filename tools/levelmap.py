#!/usr/bin/env python3
"""Print a level layer from the ROM as text, one character per 16x16 cell, to see where its art ends.

Usage: python -I tools/levelmap.py REGIONS [REGIONS ...]
REGIONS is the address of a layer's region list, as logged by the [view] lines of src/mods/view.cpp.

Each region is x0, y0, x1, y1 (s16, in cells) and a chunk pointer; a null chunk ends the list. A chunk
has the width in cells at +4, a table of four u16 tile entries per cell at +8 and the cells at +0xC.
"#" has art, "." is a cell whose four tiles are the blank one, " " is outside every region.
"""
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = open(os.path.join(ROOT, "rom", "MSA.gba"), "rb").read()
BASE = 0x08000000


def u16(addr):
    return struct.unpack_from("<H", ROM, addr - BASE)[0]


def s16(addr):
    return struct.unpack_from("<h", ROM, addr - BASE)[0]


def u32(addr):
    return struct.unpack_from("<I", ROM, addr - BASE)[0]


def regions(start):
    addr = start
    while u32(addr + 8):
        yield s16(addr), s16(addr + 2), s16(addr + 4), s16(addr + 6), u32(addr + 8)
        addr += 12


def cell_has_art(chunk, x0, y0, x, y):
    index = (y - y0) * u16(chunk + 4) + (x - x0)
    cell = u16(u32(chunk + 0xC) + index * 2)
    tiles = u32(chunk + 8) + (cell & 0x0FFF) * 8
    return any(u16(tiles + i * 2) & 0x03FF for i in range(4))


def main():
    for arg in sys.argv[1:]:
        start = int(arg, 16)
        parts = list(regions(start))
        print(f"regions at {start:08X}:")
        for x0, y0, x1, y1, chunk in parts:
            print(f"  cells x {x0}..{x1} y {y0}..{y1} chunk {chunk:08X}")
        width = max(p[2] for p in parts) + 1
        height = max(p[3] for p in parts) + 1
        for y in range(height):
            row = [" "] * width
            for x0, y0, x1, y1, chunk in parts:
                if y0 <= y <= y1:
                    for x in range(x0, x1 + 1):
                        row[x] = "#" if cell_has_art(chunk, x0, y0, x, y) else "."
            print(f"{y:3d} {''.join(row)}")


if __name__ == "__main__":
    main()
