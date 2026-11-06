#!/usr/bin/env python3
"""Draw the items' frames from the ROM, to look at them and to paint replacements. What it writes comes from the game, so it goes in art/, which git leaves out.

Usage: python -I tools/items_export.py [OUT_DIR]     (art/items by default)

The items' frames are in three tables of pointers in the ROM, found by the frames that items draw in play (CLAUDE.md, "Items' frames"):
  0x08756294, 31 frames, the cards, drawn with palette 056;
  0x08758628, 25 frames, the boxes and the weapons' letters, palette 054;
  0x0875DDB4, 78 frames, food and other things, palette 050 for the food.
Each frame goes to OUT_DIR/<table>_<index>.png, at its size, with its colors and an empty back, and items.txt lists them: the file, the frame's
address, the palette it is drawn with, its size, and where its top left corner is from the point the game draws it at, which a replacement
keeps. sheet.png has them all with their numbers, at twice the size. Frames that items were not seen drawing with get the palette of
their table: the first ones of the cards' table (pictures of the cards' screen, soldiers, a face) are likely drawn with others.
"""
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image, ImageDraw

import sprites

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TABLES = [("cards", 0x08756294, 31, 0x056), ("items", 0x08758628, 25, 0x054), ("things", 0x0875DDB4, 78, 0x050)]
# Seen in play with another palette than their table's (logged with the frames drawn and their palettes, in recorded states and test rooms).
SEEN_PALETTES = {}


def u32(address):
    return struct.unpack_from("<I", sprites.ROM, address - sprites.BASE)[0]


def frame_box(frame):
    parts, _, _ = sprites.frame_parts(frame)
    left = min(dx for _, _, dx, _, _ in parts)
    top = min(dy for _, _, _, dy, _ in parts)
    return left, top


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "art", "items")
    os.makedirs(out, exist_ok=True)
    lines = ["# file  frame  palette  width x height  left,top from the point drawn at"]
    pictures = []
    for name, table, count, palette in TABLES:
        for index in range(count):
            frame = u32(table + index * 4)
            if sprites.ROM[frame - sprites.BASE] == 0 or sprites.ROM[frame - sprites.BASE] > 32:
                continue
            used = SEEN_PALETTES.get(frame, palette)
            picture = sprites.draw_frame(frame, sprites.palette(used))
            left, top = frame_box(frame)
            file = f"{name}_{index:02d}.png"
            picture.save(os.path.join(out, file))
            lines.append(f"{file}  {frame:08X}  {used:03X}  {picture.width}x{picture.height}  {left},{top}")
            pictures.append((file, picture))
    open(os.path.join(out, "items.txt"), "w", newline="\n").write("\n".join(lines) + "\n")
    # The sheet, at twice the size: rows of up to 10, each with its file's name under it.
    zoom = 2
    cell_w = max(p.width for _, p in pictures) * zoom + 8
    cell_h = max(p.height for _, p in pictures) * zoom + 16
    columns = 10
    rows = (len(pictures) + columns - 1) // columns
    sheet = Image.new("RGBA", (cell_w * columns, cell_h * rows), (40, 80, 120, 255))
    draw = ImageDraw.Draw(sheet)
    for i, (file, picture) in enumerate(pictures):
        x, y = (i % columns) * cell_w, (i // columns) * cell_h
        big = picture.resize((picture.width * zoom, picture.height * zoom), Image.NEAREST)
        sheet.alpha_composite(big, (x + (cell_w - big.width) // 2, y + 2))
        draw.text((x + 2, y + cell_h - 12), file[:-4], fill=(255, 255, 0, 255))
    sheet.save(os.path.join(out, "sheet.png"))
    print(len(pictures), "frames to", out)


if __name__ == "__main__":
    main()
