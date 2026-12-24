#!/usr/bin/env python3
"""Turn the art in art/scenery into the files the game reads, in build/scenery. Both stay out of the repository, as the pictures come from the game.

Usage: python -I tools/scenery.py

To change a level: copy a layer from what tools/levels.py exports, as art/scenery/level_NN_layer_K.png, with the same name and size, and paint on it. Its first
row and column are as tools/levels.py says. Only where it differs from the game's layer counts: a new color or new art is drawn, in the 32 levels that the game
has for each of red, green and blue, and what was made transparent is erased, which shows what is behind the layer. There is no half-transparency.
Where palettes.txt changes the level's colors, a picture painted on the export, which has the game's own, gets the same change in what is new.

A boss that is a layer has no export, and its art can be cut by its map's ends, as the train of Mission 3's: three cars, of which the map has the middle
one and half of each of the others, 448 wide. TRAIN names the player's pictures of it whole, in art/sprites: one with the game's part too, by which its
place is found, and one with only what is new, which is what is drawn, past the layer's two ends and over the columns where they were cut. The same for
the layer the game changes it for as the boss dies, the train bent, whose ends are as the other one's. Under the train, those pictures have the wheels'
other frame, which tools/sprite_art.py takes.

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


SPRITES = os.path.join(ROOT, "art", "sprites")
# The train's layers are the first of two entries of the table of levels that no part uses, 104 and, as it blows up, 105.
TRAIN = {"whole": "boss 3 extendido.png", "new": "boss 3 extendido solo lo nuevo.png", "levels": (104, 105)}


def raw_layer(level):
    """A layer of one region as its map has it, with nothing around it, and its regions."""
    record = levels.layer_records(level)[0]
    vram, palette, _, _ = levels.video_memory(level)
    painter = levels.Painter(vram, palette, record["tile_base"])
    x0, y0, x1, y1, chunk = levels.regions_of(record["regions"])[0]
    columns, table, cells = levels.u16(chunk + 4), levels.u32(chunk + 8), levels.u32(chunk + 12)
    image = Image.new("RGBA", ((x1 - x0 + 1) * 16, (y1 - y0 + 1) * 16), (0, 0, 0, 0))
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            cell = levels.u16(cells + ((y - y0) * columns + (x - x0)) * 2)
            for corner in range(4):
                tile = painter.tile((cell & 0xF000) | (levels.u16(table + (cell & 0xFFF) * 8 + corner * 2) & 0x0FFF))
                image.paste(tile, ((x - x0) * 16 + (corner & 1) * 8, (y - y0) * 16 + (corner >> 1) * 8), tile)
    return image, record["regions"]


def train_place():
    """Where the train's layer is in the player's picture of it whole: the column and row of its first pixel there, the picture of what is new, and the
    layer. None without the pictures, or if the layer is not found in it."""
    whole_path, new_path = os.path.join(SPRITES, TRAIN["whole"]), os.path.join(SPRITES, TRAIN["new"])
    if not os.path.exists(whole_path) or not os.path.exists(new_path):
        return None
    layer, _ = raw_layer(TRAIN["levels"][0])
    color, there = channels(layer)
    whole_color, whole_there = channels(Image.open(whole_path))
    new = Image.open(new_path).convert("RGBA")
    if new.size != (whole_color.shape[1], whole_color.shape[0]):
        print(f"{TRAIN['new']}: it has to be of the size of {TRAIN['whole']}")
        return None
    rows = np.nonzero(there.any(axis=1))[0]
    color, there = color[rows[0]:rows[-1] + 1], there[rows[0]:rows[-1] + 1]
    height, width = there.shape
    best = (0, 0, 0)
    for top in range(0, whole_there.shape[0] - height + 1):
        for left in range(0, whole_there.shape[1] - width + 1):
            same = there & whole_there[top:top + height, left:left + width] & (color == whole_color[top:top + height, left:left + width]).all(axis=2)
            if same.sum() > best[0]:
                best = (int(same.sum()), left, top - rows[0])
    if best[0] < 0.9 * there.sum():
        print(f"{TRAIN['whole']}: the game's train is not in it: at best {best[0]} of its {int(there.sum())} pixels")
        return None
    return best[1], best[2], new, layer


def write_train():
    place = train_place()
    if place is None:
        return
    left, top, new, layer = place
    # The rows of the picture that the layer's map has: under them it has the wheels' other frame.
    first, last = max(0, top), min(new.height, top + layer.height)
    color, there = channels(new.crop((0, first, new.width, last)))
    words = 0x8000 | color[:, :, 0] | color[:, :, 1] << 5 | color[:, :, 2] << 10
    pixels = np.where(there, words, 0).astype("<u2")
    for level in TRAIN["levels"]:
        regions = raw_layer(level)[1]
        with open(os.path.join(OUT, f"{regions:08X}.bin"), "wb") as f:
            f.write(b"MSAS" + struct.pack("<IHHhh", regions, new.width, last - first, -left, first - top) + pixels.tobytes())
    print(f"{TRAIN['new']}: {int(there.sum())} pixels drawn at the train's ends, {left} before its layer and {new.width - left - layer.width} after it")


def channels(image):
    """The colors in the game's 32 levels, from their numbers: a color profile in the file does not count, as the game has none. And where the picture has something."""
    pixels = np.array(image.convert("RGBA"), dtype=np.uint16)
    return pixels[:, :, :3] >> 3, pixels[:, :, 3] >= 128


def as_the_level_shows(color, there, level, record, vram, palette, original):
    """The colors of a picture painted on the export, as palettes.txt changes that level's: each of the game's as most of its pixels in the layer change."""
    changed = levels.changed_palette(level, palette)
    if changed == palette:
        return color
    now, _ = channels(levels.draw_layer(level, record, vram, changed)[0])
    old, was = channels(original)
    moves = was & (old != now).any(axis=2)
    if not moves.any() or (there & (color == old).all(axis=2))[moves].mean() < 0.5:
        return color
    code = lambda c: c[:, :, 0].astype(int) | c[:, :, 1].astype(int) << 5 | c[:, :, 2].astype(int) << 10
    before, after, mine = code(old)[was], code(now)[was], code(color)
    result = mine.copy()
    for one in np.unique(before):
        values, counts = np.unique(after[before == one], return_counts=True)
        result[mine == one] = values[counts.argmax()]
    return np.stack([result & 31, result >> 5 & 31, result >> 10 & 31], axis=2).astype(color.dtype)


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
        color = as_the_level_shows(color, there, int(match.group(1)), record, vram, palette, original)
        if not drawn.any() and not erased.any():
            print(f"{name}: nothing differs from the game's")
            continue
        words = 0x8000 | color[:, :, 0] | color[:, :, 1] << 5 | color[:, :, 2] << 10
        pixels = np.where(drawn, words, np.where(erased, 1, 0)).astype("<u2")
        with open(os.path.join(OUT, f"{record['regions']:08X}.bin"), "wb") as f:
            f.write(b"MSAS" + struct.pack("<IHHhh", record["regions"], art.width, art.height, -levels.side_margin(record), -levels.MARGIN) + pixels.tobytes())
        print(f"{name}: {int(drawn.sum())} pixels drawn, {int(erased.sum())} erased")
    write_train()


if __name__ == "__main__":
    main()
