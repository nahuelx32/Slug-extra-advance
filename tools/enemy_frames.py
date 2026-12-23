"""What the game has of an enemy, from the ROM alone, to start replacing its sprites: see SPRITES.md.

  python -I tools/enemy_frames.py 0x71                 that type's set: art/enemies/type_71.png, its frames numbered, each on its place with the ground as
                                                       a green line, and type_71.txt, its types, palettes, animations and the parts it is in
  python -I tools/enemy_frames.py --all                all the sets there are, one picture and one text each
  python -I tools/enemy_frames.py 0x71 --sheet X.png   the rows and frames found in a sheet, and which frame of the game each one is, by its shape: 0.97
                                                       or more is the same one, and then "at" is where it goes from the enemy's place

Types that share their frames are one set, named by the first. The colors are those of the set's first palette, with palettes.txt. art/ is out of git.
"""
import collections
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image, ImageDraw

import items_export
import natives
import soldier_deaths
import sprite_art
import sprites

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "art", "enemies")
# A type's record: its frames, its animations, the list of what it loads, two words, and the boxes of its hits. And its first state.
TYPES, TYPE_SIZE, TYPE_COUNT, FIRST_STATES = 0x083E1880, 0x18, 0xD3, 0x083D39C4
SCRIPTS = (0x083D3000, 0x083E1000)  # Where the levels' scripts are.
LEVELS, LEVEL_SIZE, LEVEL_COUNT, MISSIONS = 0x0809CB04, 0x24, 102, 0x083CD2D0
BACK, GROUND = (60, 80, 160), (0, 150, 0)
u16, u32 = (lambda a: int.from_bytes(sprites.ROM[a - sprites.BASE:a - sprites.BASE + 2], "little")), sprites.u32
s16be = lambda p: int.from_bytes(sprites.ROM[p:p + 2], "big", signed=True)
s16 = lambda p: int.from_bytes(sprites.ROM[p:p + 2], "little", signed=True)


def pointers(table, reach):
    """A table's pointers, all to a place not far before it."""
    found = []
    while table - reach < u32(table + len(found) * 4) < table and len(found) < 512:
        found.append(u32(table + len(found) * 4))
    return found


def frames_of(table):
    """Its frames: up to the first pointer to something that is not one, a count of parts and their shapes."""
    found = pointers(table, 0x100000)
    for i, frame in enumerate(found):
        p = frame - sprites.BASE
        count = sprites.ROM[p]
        if not 1 <= count <= 31 or any(sprites.ROM[p + 2 + part * 6] >= 12 for part in range(count)):
            return found[:i]
    return found


def sets():
    """The types by what they draw: (frames, animations) to a list of types."""
    found = collections.OrderedDict()
    for kind in range(TYPE_COUNT):
        record = TYPES + kind * TYPE_SIZE
        if sprites.BASE < u32(record) < sprites.BASE + len(sprites.ROM):
            found.setdefault((u32(record), u32(record + 4)), []).append(kind)
    return found


def commands(at):
    """An animation as text: a frame and x its wait in halves of a step, @ where it is off its place, p the palette if not its own, ( ) what loops, and the
    rest as they are, of which 05:nn is a sound."""
    out = []
    for _ in range(300):
        p = at - sprites.BASE
        op, value = sprites.ROM[p], sprites.ROM[p + 1]
        if op == 1:
            x, y = s16be(p + 4), s16be(p + 6)
            out.append(f"{s16be(p + 2):X}" + (f"@{x},{y}" if x or y else "") + (f"p{value}" if value != 4 else ""))
            at += 8
        elif op == 0:
            out.append(f"x{value}")
            at += 2
        elif op == 2:
            out.append("(")
            at += 2
        elif op == 3:
            out.append(")")
            break
        elif op == 4:
            break
        else:
            size = 3 if op == 0x0A and value == 0x2E else {0x0B: 3, 0x0C: 4, 0x0D: 6}.get(op, 2)  # 0B, 0C and 0D set a word of the game's, by its number, to 1, 2 or 4 bytes.
            out.append(f"{op:02X}:{sprites.ROM[p + 1:p + size].hex().upper()}")
            at += size
    return " ".join(out).replace(" x", "x")


def places():
    """How many of each type each level's script asks for. By going over all the bytes, as following the sections misses some levels."""
    starts = sorted((u32(LEVELS + level * LEVEL_SIZE + 8), level) for level in range(LEVEL_COUNT))
    found = collections.defaultdict(collections.Counter)
    for at in range(*SCRIPTS, 2):
        p = at - sprites.BASE
        if sprites.ROM[p] != 8 or not 10 <= sprites.ROM[p + 1] <= 40 or sprites.ROM[p + 1] % 2 or sprites.ROM[p + 3] >= 0x10:
            continue
        kind, before = u16(at + 8), [level for start, level in starts if start <= at]
        if 0 < kind < TYPE_COUNT and before and -100 < s16(p + 4) < 3200 and -100 < s16(p + 6) < 2100:
            found[kind][before[-1]] += 1
    return found


def part_names():
    names = {}
    for mission in range(6):
        parts = u32(u32(MISSIONS + mission * 4) + 4)
        for part in range(64):
            if u16(parts + part * 0x24) == 0xFFFF:
                break
            names.setdefault(u16(parts + part * 0x24 + 2), f"{'Dungeon' if mission == 5 else f'Mission {mission + 1}'} part {part}")
    return names


def write_set(tables, kinds, where, names):
    frames, animations = frames_of(tables[0]), pointers(tables[1], 0x10000)
    if not frames:
        return None
    listed = [u32(TYPES + kind * TYPE_SIZE + 8) for kind in kinds]
    palette = u16(listed[0] + 4)
    colors = [(0, 0, 0, 0)] + [tuple(int(v) for v in color[:3]) + (255,) for color in sprite_art.palette_with_changes(palette)[1:16]]
    boxes = [items_export.frame_box(frame) for frame in frames]
    pictures = [sprites.draw_frame(frame, colors) for frame in frames]
    left, top = max(8, -min(b[0] for b in boxes)), max(8, -min(b[1] for b in boxes))
    wide = left + max(8, max(b[0] + p.width for b, p in zip(boxes, pictures))) + 4
    tall = top + max(4, max(b[1] + p.height for b, p in zip(boxes, pictures))) + 12
    columns = max(1, min(16, 1600 // wide))
    sheet = Image.new("RGB", (columns * wide, ((len(frames) + columns - 1) // columns) * tall), BACK)
    draw = ImageDraw.Draw(sheet)
    for i, (box, picture) in enumerate(zip(boxes, pictures)):
        x, y = i % columns * wide, i // columns * tall
        draw.line((x + left - 8, y + 11 + top, x + left + 8, y + 11 + top), GROUND)
        sheet.paste(picture, (x + left + box[0], y + 11 + top + box[1]), picture)
        draw.text((x + 2, y), f"{i:X}", (255, 255, 0))
    os.makedirs(OUT, exist_ok=True)
    name = os.path.join(OUT, f"type_{kinds[0]:02X}")
    sheet.save(name + ".png")
    with open(name + ".txt", "w", encoding="utf-8") as text:
        text.write(f"frames 0x{tables[0]:08X}, {len(frames)}. animations 0x{tables[1]:08X}, {len(animations)}. drawn with palette {palette:03X}\n\n")
        for kind in kinds:
            # What comes after the last script counts as its level's, so that one is not certain.
            parts = ", ".join(f"{names.get(level, f'level {level}')}{' or none' if level == LEVEL_COUNT - 1 else ''} ({count})" for level, count in sorted(where[kind].items()))
            text.write(f"type {kind:02X}, first state 0x{u32(FIRST_STATES + kind * 4):08X}: {parts or 'in no script'}\n")
        text.write("\n" + "\n".join(f"{i:X} 0x{at:08X}: {commands(at)}" for i, at in enumerate(animations)) + "\n")
    print(f"{os.path.relpath(name, ROOT)}: types {' '.join(f'{k:02X}' for k in kinds[:8])}{' ...' if len(kinds) > 8 else ''}, {len(frames)} frames, {len(animations)} animations")
    return frames


def match(path, table):
    """Which of the game's frames each picture of a sheet is. What has the corner's color is its back, if it has one."""
    pixels = np.array(Image.open(path).convert("RGBA"))
    art = pixels[:, :, 3] >= 128
    if art[0, 0]:
        art &= ~(pixels[:, :, :3] == pixels[0, 0, :3]).all(axis=2)
    rom = {n: natives.rom_frame(n, table=table) for n in range(len(frames_of(table)))}
    soldier_deaths.JOIN_GAP = 0
    full = art.any(axis=1)
    edges = np.nonzero(np.diff(np.concatenate(([0], full.astype(int), [0]))))[0]
    for top, bottom in zip(edges[::2], edges[1::2]):
        print(f"rows {top} to {bottom}")
        for i, (a, b, c, d) in enumerate(soldier_deaths.pieces_of(art, int(top), int(bottom))):
            found = max(((*natives.alike(image != 0, art[b:d, a:c]), n, left, above) for n, (left, above, image) in rom.items()), key=lambda f: f[0])
            score, dx, dy, number, left, above = found
            print(f"  {i}: x {a} to {c}, y {b} to {d}" + (f", {score:.2f} frame {number:X} at {left + dx},{above + dy}" if score >= 0.5 else ""))


def main():
    arguments = [a for a in sys.argv[1:] if not a.startswith("--") and not a.lower().endswith((".png", ".gif"))]
    asked = [int(a, 0) for a in arguments]
    if not asked and "--all" not in sys.argv:
        print(__doc__)
        return
    where, names = places(), part_names()
    for tables, kinds in sets().items():
        if "--all" in sys.argv or any(kind in kinds for kind in asked):
            write_set(tables, kinds, where, names)
            if "--sheet" in sys.argv:
                match(sys.argv[sys.argv.index("--sheet") + 1], tables[0])


if __name__ == "__main__":
    main()
