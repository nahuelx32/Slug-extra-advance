#!/usr/bin/env python3
"""Draw the game's sprite frames from the ROM, to look at them. What it writes comes from the game, so keep it out of the repository.

Usage: python -I tools/sprites.py OUT.png FRAME:PALETTE [FRAME:PALETTE ...]    (both in hexadecimal)
       python -I tools/sprites.py OUT.png --log FILE                           (lines "[frame] FRAME palette PALETTE ...")

A frame in the ROM (read from 0x08002894 and the drawer at 0x08001DD0): a byte with its number of parts, another byte, then six bytes
for each part (shape and size, flip bits, and x and y as big-endian s16), then the tiles of all the parts, one after the other, uncompressed.
The sprite's palette comes from the actor, not the frame: an id, whose top 7 bits choose a pointer of the table at 0x083CD108
and whose low 9 bits are the palette's number there, 32 bytes each.
"""
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = open(os.path.join(ROOT, "rom", "MSA.gba"), "rb").read()
BASE = 0x08000000
TILES = 0x083CCFB8  # u16 by shape and size: tiles in a part.
WIDTHS = 0x083CD000  # u16: its width in pixels.
HEIGHTS = 0x083CD018
PALETTES = 0x083CD108


def u16(addr):
    return struct.unpack_from("<H", ROM, addr - BASE)[0]


def u32(addr):
    return struct.unpack_from("<I", ROM, addr - BASE)[0]


def palette(palette_id):
    start = u32(PALETTES + (palette_id >> 9) * 4) + (palette_id & 0x1FF) * 32
    colors = []
    for i in range(16):
        c = u16(start + i * 2)
        colors.append(tuple(((c >> s) & 31) * 255 // 31 for s in (0, 5, 10)) + (255 if i else 0,))
    return colors


def frame_parts(frame):
    count = ROM[frame - BASE]
    parts = []
    tile = 0
    at = frame + 2
    for _ in range(count):
        shape, flip = ROM[at - BASE], ROM[at + 1 - BASE]
        dx, dy = struct.unpack_from(">hh", ROM, at + 2 - BASE)
        parts.append((shape, flip, dx, dy, tile))
        tile += u16(TILES + shape * 2)
        at += 6
    return parts, at, tile


def draw_frame(frame, colors):
    parts, tiles_at, _ = frame_parts(frame)
    boxes = [(dx, dy, dx + u16(WIDTHS + shape * 2), dy + u16(HEIGHTS + shape * 2)) for shape, _, dx, dy, _ in parts]
    x0, y0 = min(b[0] for b in boxes), min(b[1] for b in boxes)
    x1, y1 = max(b[2] for b in boxes), max(b[3] for b in boxes)
    image = Image.new("RGBA", (x1 - x0, y1 - y0), (0, 0, 0, 0))
    pixels = image.load()
    for shape, flip, dx, dy, tile in parts:
        width, height = u16(WIDTHS + shape * 2), u16(HEIGHTS + shape * 2)
        columns = width // 8
        for py in range(height):
            for px in range(width):
                index = tile + (py // 8) * columns + px // 8
                byte = ROM[tiles_at + index * 32 + (py % 8) * 4 + (px % 8) // 2 - BASE]
                value = (byte >> 4) if px % 2 else (byte & 15)
                if value == 0:
                    continue
                sx = width - 1 - px if flip & 1 else px
                sy = height - 1 - py if flip & 2 else py
                pixels[dx + sx - x0, dy + sy - y0] = colors[value]
    return image


def main():
    out = sys.argv[1]
    if sys.argv[2] == "--log":
        items = []
        for line in open(sys.argv[3], errors="replace"):
            if line.startswith("[frame]"):
                words = line.split()
                items.append((int(words[1], 16), int(words[3], 16)))
    else:
        items = [tuple(int(v, 16) for v in item.split(":")) for item in sys.argv[2:]]
    images = []
    for frame, palette_id in sorted(set(items)):
        try:
            images.append(draw_frame(frame, palette(palette_id)))
        except (struct.error, IndexError, ValueError) as error:
            print(f"{frame:08X}: {error}")
    # In rows, on the background the sheet of palettes used.
    sheet_width = 1200
    rows, x, y, row_height = [], 0, 0, 0
    placed = []
    for image in images:
        if x + image.width + 4 > sheet_width:
            x, y, row_height = 0, y + row_height + 4, 0
        placed.append((image, x, y))
        x += image.width + 4
        row_height = max(row_height, image.height)
    sheet = Image.new("RGB", (sheet_width, y + row_height + 4), (0, 155, 213))
    for image, x, y in placed:
        sheet.paste(image, (x, y), image)
    sheet.save(out)
    print(len(images), "frames", sheet.size)


if __name__ == "__main__":
    main()
