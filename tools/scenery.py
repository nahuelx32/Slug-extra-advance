#!/usr/bin/env python3
"""Turn the art in art/scenery into the files the game reads, in build/scenery. Both stay out of the repository, as the pictures come from the game.

Usage: python -I tools/scenery.py

To change a level: copy a layer from what tools/levels.py exports, as art/scenery/level_NN_layer_K.png, with the same name and size, and paint on it. Its first
row and column are as tools/levels.py says. Only where it differs from the game's layer counts: a new color or new art is drawn, in the 32 levels that the game
has for each of red, green and blue, and what was made transparent is erased, which shows what is behind the layer. There is no half-transparency.

A file: "MSAS", the layer's regions (u32), width and height (u16), the world's column and row of the first ones (s16), then a u16 for each pixel, by rows:
0x8000 and the color as blue, green and red, 5 bits each from the top, where it draws, 1 where it erases, 0 elsewhere.
"""
import glob
import os
import re
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import levels

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = os.path.join(ROOT, "art", "scenery")
OUT = os.path.join(ROOT, "build", "scenery")


def channels(image):
    """The colors in the game's 32 levels, from their numbers: a color profile in the file does not count, as the game has none. And where the picture has something."""
    pixels = np.array(image.convert("RGBA"), dtype=np.uint16)
    return pixels[:, :, :3] >> 3, pixels[:, :, 3] >= 128


def main():
    os.makedirs(OUT, exist_ok=True)
    for old in glob.glob(os.path.join(OUT, "*.bin")):
        os.remove(old)
    for path in sorted(glob.glob(os.path.join(ART, "*.png"))):
        name = os.path.basename(path)
        match = re.fullmatch(r"level_(\d+)_layer_(\d+)\.png", name)
        records = levels.layer_records(int(match.group(1))) if match else []
        if not match or int(match.group(2)) >= len(records):
            print(f"{name}: there is no such layer: the name has to be as tools/levels.py exports it")
            continue
        record = records[int(match.group(2))]
        vram, palette, _, _ = levels.video_memory(int(match.group(1)))
        original, _ = levels.draw_layer(int(match.group(1)), record, vram, palette)
        art = Image.open(path)
        if art.size != original.size:
            print(f"{name}: it is {art.size[0]}x{art.size[1]}, and has to be {original.size[0]}x{original.size[1]}")
            continue
        color, there = channels(art)
        old_color, was = channels(original)
        drawn = there & (~was | (color != old_color).any(axis=2))
        erased = was & ~there
        if not drawn.any() and not erased.any():
            print(f"{name}: nothing differs from the game's")
            continue
        words = 0x8000 | color[:, :, 0] | color[:, :, 1] << 5 | color[:, :, 2] << 10
        pixels = np.where(drawn, words, np.where(erased, 1, 0)).astype("<u2")
        with open(os.path.join(OUT, f"{record['regions']:08X}.bin"), "wb") as f:
            f.write(b"MSAS" + struct.pack("<IHHhh", record["regions"], art.width, art.height, -levels.side_margin(record), -levels.MARGIN) + pixels.tobytes())
        print(f"{name}: {int(drawn.sum())} pixels drawn, {int(erased.sum())} erased")


if __name__ == "__main__":
    main()
