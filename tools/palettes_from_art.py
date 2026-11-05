#!/usr/bin/env python3
"""Turn recolored pictures of the levels' layers and of some sprites, in art/palettes, into lines of palettes.txt, so that the game shows those colors with its own palettes.

Usage: python -I tools/palettes_from_art.py
       python -I tools/palettes_from_art.py --sprites art/sprites    (writes the sprites of SPRITES that are not there yet, to paint on)

A picture is a copy of a layer from what tools/levels.py exports, with the same name and size, or with no empty rows and columns around the map, and other colors, or a copy of
one of those sprites with the same name and size. They come from the left side of the player's sheet, or from the ROM where that does not show all of an object's colors.
For each pixel of a layer this knows which palette and entry the game uses, so each entry takes the color that most of its pixels have in the picture. Entries left
as they were, or with no pixels, keep their color. Fades and what the game animates go on working, unlike with art/scenery, and it can only change colors:

- An entry has one color, so where the picture gives it several, the rest cannot be shown. Those pixels are counted.
- Art added where the layer has none, or erased, is not used. Those are for art/scenery.

A _check.png next to each picture is what the game will show, with what differs from the picture in magenta. Palettes in the ROM can be shared
by several levels, and a change reaches them all: it says which. The lines it writes say so in a comment, and it takes them away the next time. Others stay.
"""
import glob
import os
import re
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import levels
import sprites

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = os.path.join(ROOT, "art", "palettes")
TARGET = os.path.join(ROOT, "palettes.txt")
MARK = "# from art/palettes"
LEVEL_COUNT = 102
SHEET = os.path.join(ROOT, "paletas", "paletas nuevas.png")
PALETTE_TABLE = 0x083CD108
FRAME_GAP = 2
MIRRORED = {0x086FC770}  # The mine, as the sheet has it: looking the other way than in the ROM.
# Name, palette id, and a box in the sheet or frames of the ROM to put side by side. The tank and the mine have their palettes from own_palettes.cpp.
SPRITES = {
    "helicoptero": (0x01D, (21, 55, 109, 108)),
    "tanque": (0x017, (51, 238, 113, 285)),
    "tanque_jefe": (0x018, (47, 395, 118, 490)),
    # From the side it has dark lines that the sheet's does not, in most of its frames, and a shot and a shell have a color of their own.
    "tanque_jefe_2": (0x018, [0x0866953A, 0x0867139C, 0x086740B2]),
    "nadador": (0x016, (68, 128, 105, 173)),
    # The sheet's has holes where it is white, and the same size.
    "mina": (0x04D, [0x086FC770]),
    # Asked for on 2026-11-05. Frames logged in play, with the palette each was drawn with (recorded states, test rooms 1 and 2), the fewest that show all its colors.
    # A palette goes to everything that asks for it: the types logged with each are in CLAUDE.md, "Graphics".
    "avion": (0x12A, [0x085190D2, 0x08586258]),  # The player's plane.
    "avion_enemigo": (0x01E, [0x08695CD2, 0x086942D2]),
    "prisionero_rubio": (0x139, [0x085F5C74, 0x085F283C]),  # The old blond one, with a beard.
    "prisioneros": (0x1A9, [0x08796E4A]),  # Those tied up or in a cage.
    "tanque_jugador": (0x120, [0x084A1330]),  # The player's tank as it comes.
    "tanque_rojo": (0x122, [0x0845FF20]),  # With card 4.
    "tanque_misiles": (0x127, [0x084CA1E8, 0x084EFE82]),  # The dark one, with card 5, the third tank of test room 1.
    "tanque_caminante": (0x131, [0x085529D2, 0x086EF3AE]),  # The walker, with card 6.
    "tanque_enemigo": (0x01A, [0x0867C6DE, 0x0869FCDC]),  # The gray one with a cannon, types 4F, 51, 69, 74 and CB.
    "helicoptero_2": (0x01C, [0x08688740]),  # Not the one of Mission 1 (01D).
    "jefe_tipo_76": (0x13D, [0x085A9CF2]),
    "jefe_tipo_77": (0x141, [0x085AEFC4, 0x085B2A74, 0x085AF9C8]),
    "jefe_tipo_77_2": (0x142, [0x085AEFC4, 0x085B2A74, 0x085AF9C8]),  # The same frames, in its other colors.
    "jefe_tipo_78": (0x143, [0x085B909E, 0x085BB0C0]),
    "jefe_tipo_79": (0x148, [0x085C70AA, 0x085C92CA]),
    "jefe_tipo_C9": (0x1AC, [0x087AA1D6]),  # Hanging from a crane.
    "vehiculos_chicos": (0x035, [0x086F2378, 0x086F2B44]),  # Type BA.
    "sin_camisa_ametralladora": (0x026, [0x086B8CC8, 0x086B4830]),
    "sin_camisa_espada": (0x00F, [0x08636B9C]),
    "guerrero_plumas": (0x011, [0x0864409C]),  # Mission 3.
    "soldado_naranja": (0x021, [0x0869D130]),
    "soldado_escudo": (0x00D, [0x0862DF00, 0x086079A6]),
    "paracaidas": (0x00B, [0x0862568E]),
    "paracaidas_2": (0x00C, [0x0862568E]),
}


def layer_entries(record, vram, size, side):
    """For each pixel of a layer's picture: 16 times its palette, plus its entry, or 0 if it has none. Later tiles go over earlier ones where they have a color, as in draw_layer."""
    entries = np.zeros((size[1], size[0]), dtype=np.uint16)
    start = record["tile_base"] * 0x4000
    tiles = {}
    for x0, y0, x1, y1, chunk in levels.regions_of(record["regions"]):
        columns, table, cells = levels.u16(chunk + 4), levels.u32(chunk + 8), levels.u32(chunk + 12)
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                cell = levels.u16(cells + ((y - y0) * columns + (x - x0)) * 2)
                for corner in range(4):
                    entry = levels.u16(table + (cell & 0xFFF) * 8 + corner * 2) & 0xFFF
                    tile = tiles.get(entry)
                    if tile is None:
                        data = vram[start + (entry & 0x3FF) * 32:start + (entry & 0x3FF) * 32 + 32]
                        tile = np.array([[(data[row * 4 + column // 2] >> (4 if column & 1 else 0)) & 15 for column in range(8)] for row in range(8)], dtype=np.uint16)
                        if entry & 0x400:
                            tile = tile[:, ::-1]
                        if entry & 0x800:
                            tile = tile[::-1, :]
                        tiles[entry] = tile
                    top, left = y * 16 + (corner >> 1) * 8 + levels.MARGIN, side + x * 16 + (corner & 1) * 8
                    place = entries[top:top + 8, left:left + 8]
                    solid = tile[:place.shape[0], :place.shape[1]] > 0
                    place[solid] = (cell >> 12) * 16 + tile[:place.shape[0], :place.shape[1]][solid]
    return entries


def fives(pixels):
    """Colors as the game has them, from their numbers, as a color profile in the file does not count: red, green and blue, 5 bits each from the bottom."""
    top = pixels[:, :, :3].astype(np.uint32) >> 3
    return top[:, :, 0] | top[:, :, 1] << 5 | top[:, :, 2] << 10


def with_margins(art, size, record):
    """A picture of the map alone, as a rip can be, goes where it would be in the exported one."""
    if art.size == size:
        return art
    side = levels.side_margin(record)
    if art.size != (size[0] - 2 * side if side * 2 < size[0] else size[0], size[1] - 2 * levels.MARGIN):
        return None
    whole = Image.new("RGBA", size, levels.BLANK)
    whole.paste(art.convert("RGBA"), (side, levels.MARGIN))
    return whole


def sprite_palette(pid):
    start = levels.u32(PALETTE_TABLE + (pid >> 9) * 4) + (pid & 0x1FF) * 32
    return [levels.u16(start + entry * 2) for entry in range(16)]


def frames_entries(frames):
    """Frames of the ROM side by side, with no empty rows or columns around each, as entries of their palette, or 0 where they have nothing."""
    drawn = [sprites.draw_frame(frame, [(entry, 0, 0, 255) for entry in range(16)]) for frame in frames]
    drawn = [picture.crop(picture.getbbox()) for picture in drawn]
    drawn = [picture.transpose(Image.FLIP_LEFT_RIGHT) if frame in MIRRORED else picture for frame, picture in zip(frames, drawn)]
    entries = np.zeros((max(picture.height for picture in drawn), sum(picture.width + FRAME_GAP for picture in drawn) - FRAME_GAP), dtype=np.int32)
    left = 0
    for picture in drawn:
        entries[:picture.height, left:left + picture.width] = np.array(picture)[:, :, 0]
        left += picture.width + FRAME_GAP
    return entries


def sprite_entries(name):
    """The sprite as entries of its palette, or 0 where it has nothing. From the sheet, each color goes to the nearest one there, as the sheet's are the ROM's with some exceptions of a level."""
    pid, box = SPRITES[name]
    words = sprite_palette(pid)
    if isinstance(box, list):
        return frames_entries(box), words
    sheet = np.array(Image.open(SHEET).convert("RGB"), dtype=np.int32)
    crop = sheet[box[1]:box[3] + 1, box[0]:box[2] + 1]
    solid = (crop != sheet[0, 0]).any(axis=2)
    colors = np.array([[(word >> s) & 31 for s in (0, 5, 10)] for word in words[1:]], dtype=np.int32)
    distance = (((crop[:, :, None, :] >> 3) - colors[None, None, :, :]) ** 2).sum(axis=3)
    entries = distance.argmin(axis=2) + 1
    entries[~solid] = 0
    return entries, words


def sprite_picture(entries, words):
    picture = np.zeros(entries.shape + (4,), dtype=np.uint8)
    for entry in range(1, 16):
        picture[entries == entry] = levels.rgb(words[entry]) + (255,)
    return picture


def sprite_line(path, name, report, painted):
    """The line of palettes.txt that a painted sprite gives, or None. Pictures of one palette go one after the other, in painted, and the last one's colors stay."""
    pid = SPRITES[name][0]
    entries, words = sprite_entries(name)
    art = Image.open(path)
    if art.size != (entries.shape[1], entries.shape[0]):
        report.append(f"{name}: it is {art.size[0]}x{art.size[1]}, and has to be {entries.shape[1]}x{entries.shape[0]}")
        return None
    new = np.array(art.convert("RGBA"))
    there = new[:, :, 3] >= 128
    codes = fives(new)
    both = (entries > 0) & there
    pairs, counts = np.unique(entries[both].astype(np.uint32) << 16 | codes[both], return_counts=True)
    votes = {}
    for pair, count in zip(pairs.tolist(), counts.tolist()):
        votes.setdefault(pair >> 16, {})[pair & 0xFFFF] = count
    result = list(words)
    out = ["-"]
    changed = 0
    clashes = 0
    for entry in range(1, 16):
        color = max(votes[entry], key=votes[entry].get) if entry in votes else None
        if color is None or color == words[entry] & 0x7FFF:
            out.append("-")
            continue
        result[entry] = color
        out.append("%02X%02X%02X" % levels.rgb(color))
        changed += 1
        clashes += painted.get((pid, entry), color) != color
        painted[(pid, entry)] = color
    shown = sprite_picture(entries, result)
    differs = both & (fives(shown) != codes)
    marked = shown.copy()
    marked[differs] = (255, 0, 255, 255)
    Image.fromarray(marked, "RGBA").save(path[:-4] + "_check.png")
    added, erased = int((there & (entries == 0)).sum()), int(((entries > 0) & ~there).sum())
    text = f"{name}: palette {pid:03X}, {changed} colors of the {len(votes)} it shows, {int(differs.sum())} pixels of {int(both.sum())} cannot have the picture's color"
    if added or erased:
        text += f"; {added} added and {erased} erased are not used"
    if clashes:
        text += f"; {clashes} colors are not the ones another picture gave them, and these stay"
    report.append(text)
    return f"{pid:03X} {' '.join(out)}  {MARK}\n" if changed else None


def export_sprites(outdir):
    os.makedirs(outdir, exist_ok=True)
    for name in SPRITES:
        path = os.path.join(outdir, name + ".png")
        if os.path.exists(path):
            print(name, "is already there")
            continue
        entries, words = sprite_entries(name)
        Image.fromarray(sprite_picture(entries, words), "RGBA").save(path)
        print(name, f"palette {SPRITES[name][0]:03X},", f"{entries.shape[1]}x{entries.shape[0]},", len(set(entries.ravel().tolist()) - {0}), "colors")


def main():
    if len(sys.argv) > 2 and sys.argv[1] == "--sprites":
        export_sprites(sys.argv[2])
        return
    votes = {}
    pictures = []
    report = []
    sprite_lines = []
    painted = {}
    for path in sorted(glob.glob(os.path.join(ART, "*.png"))):
        name = os.path.basename(path)
        if name.endswith("_check.png"):
            continue
        if name[:-4] in SPRITES:
            sprite_lines += [line for line in [sprite_line(path, name[:-4], report, painted)] if line]
            continue
        match = re.fullmatch(r"level_(\d+)_layer_(\d+)\.png", name)
        records = levels.layer_records(int(match.group(1))) if match else []
        if not match or int(match.group(2)) >= len(records):
            report.append(f"{name}: there is no such layer: the name has to be as tools/levels.py exports it")
            continue
        level = int(match.group(1))
        record = records[int(match.group(2))]
        vram, palette, _, _ = levels.video_memory(level)
        original, _ = levels.draw_layer(level, record, vram, palette)
        art = with_margins(Image.open(path), original.size, record)
        if art is None:
            report.append(f"{name}: its size does not fit: it has to be {original.size[0]}x{original.size[1]}")
            continue
        new = np.array(art.convert("RGBA"))
        entries = layer_entries(record, vram, original.size, levels.side_margin(record))
        entries[np.array(original)[:, :, 3] == 0] = 0
        there = new[:, :, 3] >= 128
        codes = fives(new)
        both = (entries > 0) & there
        pairs, counts = np.unique(entries[both].astype(np.uint32) << 16 | codes[both], return_counts=True)
        for pair, count in zip(pairs.tolist(), counts.tolist()):
            place = votes.setdefault((level, pair >> 20, (pair >> 16) & 15), {})
            place[pair & 0xFFFF] = place.get(pair & 0xFFFF, 0) + count
        pictures.append((path, name, level, record, vram, palette, new, codes, there, entries))

    users = {}
    for level in range(LEVEL_COUNT):
        for slot, where in levels.level_palettes(level).items():
            users.setdefault(where, []).append(f"L{level}:{slot}")

    # What each entry becomes.
    chosen = {}
    for (level, slot, entry), place in votes.items():
        chosen[(level, slot, entry)] = max(place, key=place.get)
    lines = []
    for level, slot in sorted({key[:2] for key in chosen}):
        where = levels.level_palettes(level).get(slot)
        if where is None:
            continue
        words = ["-"]
        changed = 0
        for entry in range(1, 16):
            color = chosen.get((level, slot, entry))
            if color is None or color == levels.u16(where + entry * 2) & 0x7FFF:
                words.append("-")
                continue
            words.append("%02X%02X%02X" % levels.rgb(color))
            changed += 1
        if not changed:
            continue
        name = f"L{level}:{slot}"
        lines.append(f"{name} {' '.join(words)}  {MARK}\n")
        others = [other for other in users[where] if other != name]
        report.append(f"{name}: {changed} colors" + (f"; the same palette as {' '.join(others)}, so those change too" if others else ""))

    # What the game will show, against each picture.
    for path, name, level, record, vram, palette, new, codes, there, entries in pictures:
        result = list(palette)
        for (other, slot, entry), color in chosen.items():
            if other == level:
                result[slot * 16 + entry] = color
        shown, _ = levels.draw_layer(level, record, vram, result)
        shown = np.array(shown)
        both = (entries > 0) & there
        differs = both & (fives(shown) != codes)
        marked = shown.copy()
        marked[differs] = (255, 0, 255, 255)
        Image.fromarray(marked, "RGBA").save(path[:-4] + "_check.png")
        added, erased = int((there & (entries == 0)).sum()), int(((entries > 0) & ~there).sum())
        text = f"{name}: {int(both.sum())} pixels of art, {int(differs.sum())} of them cannot have the picture's color"
        if added or erased:
            text += f"; {added} of art added and {erased} erased are not used, as that is for art/scenery"
        report.append(text)

    kept = [line for line in open(TARGET) if MARK not in line] if os.path.exists(TARGET) else []
    with open(TARGET, "w") as f:
        f.writelines(kept + lines + sprite_lines)
    print("\n".join(report) if report else "nothing to change")


if __name__ == "__main__":
    main()
