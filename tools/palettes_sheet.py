#!/usr/bin/env python3
"""Write palettes.txt from the sheet of new palettes in paletas/, which stays out of the repository as it has the game's sprites.

Usage: python -I tools/palettes_sheet.py OUT.txt

The sheet's colors are the ROM's with their low bits as zeros, so it has to be exported as its numbers are: converting it to another color profile moves them. A profile
in the file does not count, as the game has none. Its sprites give the new colors in two ways. Where a pair of sprites is the same frame, each color of the left one takes
the color that most of its pixels have in the right one. Where it is not, the strip of colors next to it has them in the palette's order: its rows are entries 1 to 6, 7 to 10
and 11 to 15. The ROM has the same colors under several ids, for several kinds of the same soldier, so all of those change. Lines for levels stay in the file.
"""
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = open(os.path.join(ROOT, "rom", "MSA.gba"), "rb").read()
BASE = 0x08000000
TABLE = 0x083CD108
im = Image.open(os.path.join(ROOT, "paletas", "paletas nuevas.png")).convert("RGB")
px = im.load()
BG = px[0, 0]

# Name, palette id, left box, right box, the right one's place against the left one, and entries that stay. Walter's 2 and 3 have the same colors as 5 and 6 in the ROM. They are
# the gun, seen by marking them in the game, and they keep their colors in the sheet, unlike 5 and 6, the clothes.
PAIRS = [
    ("walter", 0x000, (282, 577, 317, 614), (327, 577, 364, 614), (1, 0), {2, 3}),
    ("tyra", 0x003, (278, 637, 315, 672), (324, 637, 361, 672), (0, 0), set()),
    ("tribal", 0x011, (78, 324, 109, 369), (147, 324, 178, 369), (-1, 0), set()),
]
# Name, palette id, the strip's box, and how many of its rows count. The rifles' third row, on green and red, is left out: their entries 11 and 12 are the grenade, which is gray.
STRIPS = [
    ("green rifle", 0x006, (369, 542, 392, 553), 2),
    ("yellow rifle", 0x007, (369, 358, 392, 365), 2),
    ("blue rifle", 0x008, (369, 297, 392, 304), 2),
    ("red rifle", 0x009, (369, 195, 392, 206), 2),
    ("green shield", 0x00D, (369, 491, 392, 502), 3),
]


def palette_words(pid):
    start = struct.unpack_from("<I", ROM, TABLE + (pid >> 9) * 4 - BASE)[0] + (pid & 0x1FF) * 32
    return struct.unpack_from("<16H", ROM, start - BASE)


def fives(color):
    return tuple(v >> 3 for v in color)


def rom_fives(word):
    return tuple((word >> s) & 31 for s in (0, 5, 10))


def by_pixels(left, right, offset):
    """What each color of the left sprite becomes, by the color most of its pixels have in the right one."""
    votes = {}
    for y in range(left[3] - left[1] + 1):
        for x in range(left[2] - left[0] + 1):
            a = px[left[0] + x, left[1] + y]
            b = px[right[0] + x + offset[0], right[1] + y + offset[1]]
            if a != BG and b != BG:
                votes.setdefault(fives(a), {}).setdefault(b, 0)
                votes[fives(a)][b] += 1
    return {a: max(v, key=v.get) for a, v in votes.items()}


def strip_rows(box):
    """The colors of a strip's rows of squares, 4 pixels wide."""
    rows = []
    for y in range(box[1], box[3] + 1):
        row = [px[x, y] for x in range(box[0] + 1, box[2] + 1, 4)]
        row = [c for c in row if c != BG]
        if row and (not rows or rows[-1] != row):
            rows.append(row)
    return rows


# What goes in the file by hand stays: lines for the levels' palettes, from the list that tools/levels.py writes.
kept = [line for line in open(sys.argv[1]) if line.startswith("L") or "from art/palettes" in line] if os.path.exists(sys.argv[1]) else []
lines = ["# A palette, then RRGGBB for its 16 entries, or - to keep one. Sprites: its id in hexadecimal, and these come from paletas/paletas nuevas.png, by tools/palettes_sheet.py.\n",
         "# Levels: L, the level, a colon and its palette, as in art/levels/level_palettes.txt, from tools/levels.py or tools/palettes_from_art.py. That tool keeps these.\n"]


def write(name, pid, colors):
    """colors: the new color of each entry from 1 on, or None."""
    words = palette_words(pid)[1:]
    same = [other for other in range(0x200) if palette_words(other)[1:] == words]
    entries = " ".join("-" if c is None or fives(c) == rom_fives(w) else "%02X%02X%02X" % c for c, w in zip(colors, words))
    for other in same:
        lines.append(f"{other:03X} - {entries}  # {name}\n")
    print(name, "ids", " ".join(f"{other:03X}" for other in same), "|", sum(1 for c in colors if c is not None), "of 15")


for name, pid, left, right, offset, stay in PAIRS:
    mapping = by_pixels(left, right, offset)
    words = palette_words(pid)[1:]
    write(name, pid, [None if entry in stay else mapping.get(rom_fives(word)) for entry, word in enumerate(words, 1)])
for name, pid, box, count in STRIPS:
    colors = [c for row in strip_rows(box)[:count] for c in row]
    write(name, pid, colors + [None] * (15 - len(colors)))
lines += kept
open(sys.argv[1], "w").writelines(lines)
print("".join(lines))
