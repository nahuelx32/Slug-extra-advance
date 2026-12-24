#!/usr/bin/env python3
"""Export the levels of the game from the ROM as pictures, one for each layer, in the coordinates of the world.

Usage: python -I tools/levels.py OUTDIR [mission:part ...]    (all of them if none is given)

What it writes comes from the game, so OUTDIR has to stay out of the repository (art/ is ignored):
  level_NN_layer_K.png   a layer with transparency. Its first row is the world's row -MARGIN, and its first column the world's column 0,
                         or -side_margin() in a world narrower than the view, which shows past the world's sides. What its map has that the game
                         does not show is left out, as far as a look at the ROM can say.
  level_NN_layer_K_palettes.png  that layer, with the number of the palette of each cell that has art.
  level_NN_palettes.png  the palettes of the level, and how many cells of its layers use each.
  level_NN_reach.png     the level layer, with what each camera can show marked: as it is where the GBA's camera reached, tinted orange
                         where only the new view reaches, and dark where nothing does. Gray squares are where the level layer has no art.
  levels.txt             each level: where it is used, its layers, its tiles and palettes, and how much of the new view has no art.
  level_palettes.txt     all the palettes of the levels, in lines that palettes.txt takes: copy one there and change its colors.

A level, from the table at 0x0809CB04, 0x24 bytes each (read from 0x08001008 and 0x08000C98):
  +0  its layers, 0x18 bytes each until an id of -1: id (the hardware's background minus one), width and height of the layer, width and height
      of the world it goes with (their difference gives its parallax), the regions at +0xC, then map base, tile base and priority, as u16.
  +4  its tile sets, 0x10 bytes each until a base of -1: tile base, bytes, tiles, first palette, bytes of palettes, palettes.
  +8  script, +0xC camera zones, +0x10 song, +0x14 ways in, +0x1C the line of pits.
A region: x0, y0, x1, y1 in cells of 16 (s16), and a chunk: +4 width, +8 four entries of 8x8 tiles for each kind of cell, +0xC the map's cells.
A cell has its palette in the top 4 bits and its kind in the low 12. An entry has a tile in the low 10 bits, and flips in 0x400 and 0x800.
"""
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = open(os.path.join(ROOT, "rom", "MSA.gba"), "rb").read()
BASE = 0x08000000
LEVELS = 0x0809CB04
MISSIONS = 0x083CD2D0
PARTS = {0: 6, 1: 4, 2: 10, 3: 6, 4: 26, 5: 50}
MARGIN = 64  # Rows above the world and below it that the new view can show.
BLANK = (0, 0, 0, 0)
GBA_W, GBA_H = 240, 160
VIEW_W, VIEW_H = 320, 224


def u8(addr):
    return ROM[addr - BASE]


def u16(addr):
    return struct.unpack_from("<H", ROM, addr - BASE)[0]


def s16(addr):
    return struct.unpack_from("<h", ROM, addr - BASE)[0]


def u32(addr):
    return struct.unpack_from("<I", ROM, addr - BASE)[0]


def level_of_part(mission, part):
    return u16(u32(u32(MISSIONS + mission * 4) + 4) + part * 0x24 + 2)


def layer_records(level):
    at = u32(LEVELS + level * 0x24)
    found = []
    while s16(at) != -1:
        found.append({"id": s16(at), "width": u16(at + 2), "height": u16(at + 4), "world_width": u16(at + 6), "world_height": u16(at + 8),
                      "regions": u32(at + 0xC), "map_base": u16(at + 0x10), "tile_base": u16(at + 0x12), "priority": u16(at + 0x14)})
        at += 0x18
    return found


def video_memory(level):
    """The tiles and palettes the level loads, as the GBA's memory has them after 0x08000C98."""
    vram = bytearray(0x10000)
    palette = [0] * 256
    used = 0
    slots = 0
    at = u32(LEVELS + level * 0x24 + 4)
    while s16(at) != -1:
        start = u16(at) * 0x4000
        size = u16(at + 2) or 0x10000
        data = ROM[u32(at + 4) - BASE:u32(at + 4) - BASE + size]
        vram[start:start + len(data)] = data[:max(0, 0x10000 - start)]
        used += size
        first, count, colors = u16(at + 8), u16(at + 0xA) // 32, u32(at + 0xC)
        for slot in range(count):
            for i in range(16):
                palette[(first + slot) * 16 + i] = u16(colors + (slot * 16 + i) * 2)
        slots += count
        at += 0x10
    return vram, palette, used, slots


def level_palettes(level):
    """Where the palettes of a level are, by their number. What a tile set loads goes over what the ones before it loaded."""
    found = {}
    at = u32(LEVELS + level * 0x24 + 4)
    while s16(at) != -1:
        first, count, colors = u16(at + 8), u16(at + 0xA) // 32, u32(at + 0xC)
        for slot in range(count):
            found[first + slot] = colors + slot * 32
        at += 0x10
    return found


def changed_palette(level, palette):
    """A level's palettes with what palettes.txt changes in them, over the ROM's. It goes by the place in the ROM, as the game's does."""
    changes, path = {}, os.path.join(ROOT, "palettes.txt")
    if os.path.exists(path):
        places = {}
        for line in open(path, encoding="utf-8"):
            fields = line.split("#")[0].split()
            if len(fields) == 17 and fields[0].startswith("L"):
                number, slot = map(int, fields[0][1:].split(":"))
                if number not in places:
                    places[number] = level_palettes(number)
                place = places[number].get(slot)
                if place is not None:
                    changes.setdefault(place, {}).update({i: field for i, field in enumerate(fields[1:]) if field != "-"})
    changed = list(palette)
    for slot, place in level_palettes(level).items():
        for entry, text in changes.get(place, {}).items():
            red, green, blue = bytes.fromhex(text)
            changed[slot * 16 + entry] = red >> 3 | green >> 3 << 5 | blue >> 3 << 10
    return changed


def rgb5(color):
    return tuple((color >> s) & 31 for s in (0, 5, 10))


def rgb(color):
    return tuple(((v << 3) | (v >> 2)) for v in ((color >> s) & 31 for s in (0, 5, 10)))


class Painter:
    """8x8 tiles as small pictures, kept by tile, palette and flips."""

    def __init__(self, vram, palette, tile_base):
        self.vram, self.palette, self.start = vram, palette, tile_base * 0x4000
        self.cache = {}

    def tile(self, entry):
        key = entry & 0xFFFF
        image = self.cache.get(key)
        if image is not None:
            return image
        at = self.start + (entry & 0x3FF) * 32
        bank = (entry >> 12) << 4
        pixels = []
        for row in range(8):
            for column in range(8):
                byte = self.vram[(at + row * 4 + column // 2) & 0xFFFF]
                index = byte >> 4 if column & 1 else byte & 15
                pixels.append(rgb(self.palette[bank | index]) + (255,) if index else BLANK)
        image = Image.new("RGBA", (8, 8))
        image.putdata(pixels)
        if entry & 0x400:
            image = image.transpose(Image.FLIP_LEFT_RIGHT)
        if entry & 0x800:
            image = image.transpose(Image.FLIP_TOP_BOTTOM)
        self.cache[key] = image
        return image


def side_margin(record):
    return max(0, (VIEW_W - record["world_width"]) // 2)


def zones(level):
    at = u32(LEVELS + level * 0x24 + 0xC)
    found = []
    while s16(at + 4) != -1 and s16(at + 6) != -1:
        found.append(tuple(s16(at + i * 2) for i in range(8)))
        at += 16
    return found


def shown_width(level, world_w):
    """As in view.cpp: one room's camera zone shows more than its world says."""
    if world_w <= GBA_W:
        return world_w
    return max([world_w] + [zone[4] + max(zone[6], 0) + GBA_W for zone in zones(level)])


def view_columns(level, world_w):
    """From which column to which of the world the view can go."""
    shown = shown_width(level, world_w)
    return ((shown - VIEW_W) // 2, (shown + VIEW_W) // 2) if shown <= VIEW_W else (0, shown)


def regions_of(start):
    at = start
    found = []
    while u32(at + 8):
        found.append((s16(at), s16(at + 2), s16(at + 4), s16(at + 6), u32(at + 8)))
        at += 12
    return found


def draw_layer(level, record, vram, palette):
    regions = regions_of(record["regions"])
    if not regions:
        return None, set()
    width = max(r[2] for r in regions) * 16 + 16
    height = max(r[3] for r in regions) * 16 + 16
    side = side_margin(record)
    image = Image.new("RGBA", (side + (max(width, VIEW_W) if side else width), height + 2 * MARGIN), BLANK)
    painter = Painter(vram, palette, record["tile_base"])
    art = set()
    for x0, y0, x1, y1, chunk in regions:
        columns, table, cells = u16(chunk + 4), u32(chunk + 8), u32(chunk + 12)
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                cell = u16(cells + ((y - y0) * columns + (x - x0)) * 2)
                entries = table + (cell & 0xFFF) * 8
                any_art = False
                for corner in range(4):
                    entry = u16(entries + corner * 2)
                    if entry & 0x3FF:
                        any_art = True
                    tile = painter.tile((cell & 0xF000) | (entry & 0x0FFF))
                    image.paste(tile, (side + x * 16 + (corner & 1) * 8, y * 16 + (corner >> 1) * 8 + MARGIN), tile)
                if any_art:
                    art.add((x, y))
    # A layer of the world's size shows nothing of what its map has past the world, which can be another scene. The view draws that place as told in margin_tile.
    if (record["width"], record["height"]) == (record["world_width"], record["world_height"]):
        draw = ImageDraw.Draw(image)
        draw.rectangle((0, record["world_height"] + MARGIN, image.width, image.height), fill=BLANK)
        if side:
            draw.rectangle((side + shown_width(level, record["world_width"]), 0, image.width, image.height), fill=BLANK)
    return image, art


def palette_cells(record):
    """The palette of each cell of a layer that has art and that the game shows, by its column and row."""
    found = {}
    whole = (record["width"], record["height"]) == (record["world_width"], record["world_height"])
    for x0, y0, x1, y1, chunk in regions_of(record["regions"]):
        columns, table, cells = u16(chunk + 4), u32(chunk + 8), u32(chunk + 12)
        for y in range(y0, y1 + 1):
            if whole and y * 16 >= record["world_height"]:
                continue
            for x in range(x0, x1 + 1):
                cell = u16(cells + ((y - y0) * columns + (x - x0)) * 2)
                if any(u16(table + (cell & 0xFFF) * 8 + corner * 2) & 0x3FF for corner in range(4)):
                    found[(x, y)] = cell >> 12
    return found


def palette_map(image, cells, side):
    picture = Image.new("RGB", image.size, (96, 96, 96))
    picture.paste(image, (0, 0), image)
    draw = ImageDraw.Draw(picture)
    for (x, y), palette in cells.items():
        at = (side + x * 16 + 3, y * 16 + MARGIN + 2)
        draw.text((at[0] + 1, at[1] + 1), str(palette), fill=(0, 0, 0))
        draw.text(at, str(palette), fill=(255, 255, 0))
    return picture


def palette_sheet(palettes, used):
    image = Image.new("RGB", (100 + 16 * 16, len(palettes) * 18 + 2), (64, 64, 64))
    draw = ImageDraw.Draw(image)
    for row, slot in enumerate(sorted(palettes)):
        y = row * 18 + 1
        draw.text((2, y + 3), f"{slot:2d}: {used.get(slot, 0)} cells", fill=(255, 255, 255))
        for entry in range(1, 16):
            x = 100 + entry * 16
            draw.rectangle((x, y, x + 15, y + 15), fill=rgb(u16(palettes[slot] + entry * 2)))
    return image


def reach(level, world_w, world_h):
    """Rectangles of the world, as (x0, y0, x1, y1) with y growing down, the GBA's camera and the new view can show, by the camera zones."""
    old, new = [], []
    left, right = view_columns(level, world_w)
    boxes = zones(level) or [(0, 0, 0, 0, 0, max(world_h - GBA_H, 0), max(world_w - GBA_W, 0), max(world_h - GBA_H, 0))]
    for _, _, _, _, bx, by, bw, bh in boxes:
        bw, bh = max(bw, 0), max(bh, 0)
        x0, x1 = bx, bx + bw + GBA_W
        y0, y1 = world_h - by - GBA_H, world_h - by + bh
        old.append((max(x0, 0), max(y0, 0), min(x1, shown_width(level, world_w)), min(y1, world_h)))
        new.append((max(x0 - (VIEW_W - GBA_W) // 2, left), y0 - (VIEW_H - GBA_H), min(x1 + (VIEW_W - GBA_W) // 2, right), y1 + (VIEW_H - GBA_H)))
    return old, new


def reach_picture(image, side, old, new):
    width, height = image.size
    picture = Image.new("RGBA", (width, height), (96, 96, 96, 255))
    draw = ImageDraw.Draw(picture)
    for y in range(0, height, 8):
        for x in range(0, width, 8):
            if (x // 8 + y // 8) & 1:
                draw.rectangle((x, y, x + 7, y + 7), fill=(120, 120, 120, 255))
    picture.paste(image, (0, 0), image)
    tint = Image.new("RGBA", (width, height), (0, 0, 0, 170))
    tinted = ImageDraw.Draw(tint)
    for x0, y0, x1, y1 in new:
        tinted.rectangle((x0 + side, y0 + MARGIN, x1 + side - 1, y1 + MARGIN - 1), fill=(255, 120, 0, 90))
    for x0, y0, x1, y1 in old:
        tinted.rectangle((x0 + side, y0 + MARGIN, x1 + side - 1, y1 + MARGIN - 1), fill=(0, 0, 0, 0))
    picture.alpha_composite(tint)
    return picture


def in_rects(x, y, rects):
    return any(x0 <= x < x1 and y0 <= y < y1 for x0, y0, x1, y1 in rects)


def main():
    outdir = sys.argv[1]
    os.makedirs(outdir, exist_ok=True)
    wanted = [tuple(map(int, a.split(":"))) for a in sys.argv[2:]]
    uses = {}
    for mission, count in PARTS.items():
        for part in range(count):
            if not wanted or (mission, part) in wanted:
                uses.setdefault(level_of_part(mission, part), []).append(f"{mission + 1 if mission < 5 else 'D'}:{part}")
    lines = []
    palette_lines = []
    palette_users = {}
    for level in sorted(uses):
        for slot, where in level_palettes(level).items():
            palette_users.setdefault(where, []).append(f"L{level}:{slot}")
    for level, parts in sorted(uses.items()):
        records = layer_records(level)
        vram, palette, tile_bytes, slots = video_memory(level)
        lines.append(f"level {level}: parts {' '.join(parts)}; tiles {tile_bytes} bytes, {slots} palettes, song {u16(LEVELS + level * 0x24 + 0x10)}")
        main_layer = None
        used = {}
        for k, record in enumerate(records):
            image, art = draw_layer(level, record, vram, palette)
            lines.append(f"  layer {k}: id {record['id']} size {record['width']}x{record['height']} world {record['world_width']}x{record['world_height']} regions {record['regions']:08X}"
                         f" map base {record['map_base']} tile base {record['tile_base']} priority {record['priority']}")
            if image is None:
                continue
            image.save(os.path.join(outdir, f"level_{level:02d}_layer_{k}.png"))
            cells = palette_cells(record)
            for number in cells.values():
                used[number] = used.get(number, 0) + 1
            palette_map(image, cells, side_margin(record)).save(os.path.join(outdir, f"level_{level:02d}_layer_{k}_palettes.png"))
            if main_layer is None or (record["width"], record["height"]) == (record["world_width"], record["world_height"]) and main_layer[0]["width"] != main_layer[0]["world_width"]:
                main_layer = (record, image, art)
        palettes = level_palettes(level)
        palette_sheet(palettes, used).save(os.path.join(outdir, f"level_{level:02d}_palettes.png"))
        for slot, where in sorted(palettes.items()):
            colors = " ".join("%02X%02X%02X" % rgb(u16(where + entry * 2)) for entry in range(1, 16))
            others = [name for name in palette_users[where] if name != f"L{level}:{slot}"]
            palette_lines.append(f"L{level}:{slot} - {colors}  # {used.get(slot, 0)} cells" + (f"; the same colors as {' '.join(others)}" if others else "") + "\n")
        if main_layer is None:
            continue
        record, image, art = main_layer
        world_w, world_h = record["world_width"], record["world_height"]
        old, new = reach(level, world_w, world_h)
        reach_picture(image, side_margin(record), old, new).convert("RGB").save(os.path.join(outdir, f"level_{level:02d}_reach.png"))
        left, right = view_columns(level, world_w)
        only_new = empty = 0
        for y in range(-MARGIN // 16, (world_h + MARGIN) // 16):
            for x in range(left // 16, right // 16):
                px, py = x * 16 + 8, y * 16 + 8
                if in_rects(px, py, new) and not in_rects(px, py, old):
                    only_new += 1
                    if (x, y) not in art:
                        empty += 1
        lines.append(f"  new view: {only_new} cells that only it can show, {empty} of them with no art in this layer")
    with open(os.path.join(outdir, "levels.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    with open(os.path.join(outdir, "level_palettes.txt"), "w") as f:
        f.write("# Lines for palettes.txt: L, the level, a colon and its palette, then RRGGBB for its 16 entries, or - to keep one. Entry 0 is transparent.\n")
        f.write("# Where it says the same colors as others, they are the same in the ROM, so a change reaches them all.\n")
        f.writelines(palette_lines)
    print("\n".join(lines[:24]))
    print(f"{len(uses)} levels")


if __name__ == "__main__":
    main()
