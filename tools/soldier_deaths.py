"""Enemy soldiers' deaths and blood, from the player's sheets, for src/mods/soldier_deaths.cpp: build/soldier_deaths.bin.

The sheets are art/sprites/muertes soldado/*.png, by what their names say, art/sprites/soldados/culatazo.png and art/sprites/sangre.png. Each is rows of frames on an empty background,
a soldier facing left, in the green soldier's colors (palette 006, as palettes.txt has it). A row's frames are cut at the empty columns between
them: pieces at most 3 apart are one frame, and pieces 6 wide or less go with the nearer frame, as loose pixels do. Each frame then goes where it looks
most like the one before it, and the first one sits on the soldier's place: its middle on the soldier's x, its bottom on the row's line of feet.
Blood goes by its first frame's middle instead.

A pixel in one of the green soldier's colors keeps its entry of the palette (0x4000 | entry), so the game gives it the colors of the soldier that
dies; any other is its own color (0x8000 | RGB555), and 0 is nothing. The burned soldiers (FIXED) keep all their colors.

  python -I tools/soldier_deaths.py [--preview OUT.png]
"""
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image, ImageDraw

import sprite_art

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEATHS = os.path.join(ROOT, "art", "sprites", "muertes soldado")
BLOOD = os.path.join(ROOT, "art", "sprites", "sangre.png")
TARGET = os.path.join(ROOT, "build", "soldier_deaths.bin")
GREEN = 0x006

# Set, sheet (a file in muertes soldado, or None for the blood), the rows of it (counted from the top, 0 first), and how its frames are placed:
# "feet" for a soldier, on the row's line of feet, each where it looks most like the one before; "body" the same up and down, but each with the
# middle column of its body on the soldier's x, the fire left out (the burned soldier's frames went 3 to 5 pixels to its front, and wobbled, and the
# player saw them off center); "middle" for blood; and if given, how many of its first frames there are (the flame shot's first row ends with its
# colors in a small piece, which is not a frame). A sheet's file is found by the start of its name.
SETS = [
    ("shot0", "variantes pistolas", [0], "feet"),
    ("shot1", "variantes pistolas", [1], "feet"),
    ("shot2", "variantes pistolas", [2], "feet"),
    ("shot3", "variantes pistolas", [3], "feet"),
    ("shot4", "extra para pistola", [0], "feet"),
    ("knifeany", "variante cuerpo a cuerpo en aire", [0], "feet"),
    ("knifegnd", "variante cuerpo a cuerpo solo en tierra", [0], "feet"),
    ("blownair", "granadas, rocket launcher, iron lizard.png", [0], "body"),
    ("blowngnd", "granadas, rocket launcher, iron lizard parte 2", [0], "body"),
    ("thrown", "al chocarlo con cualquier vehiculo", [0], "feet"),
    ("burnrun", "solo flameshot", [0], "feet", 8),
    ("burnend", "solo flameshot", [1], "feet"),
    # A blow with the butt of Tyra's gun, from the front and from behind, where his helmet flies off. No blood.
    ("buttfrnt", "../soldados/culatazo", [0], "feet"),
    ("buttback", "../soldados/culatazo", [1], "feet"),
    ("bloodsht", None, [0], "middle"),
    ("bloodkn1", None, [1], "middle"),
    ("bloodkn2", None, [2], "middle"),
    ("bloodbig", None, [3, 4], "middle"),
]
# Burned soldiers: fire and a charred body, no uniform, so they keep their own colors. Some of them are colors of the green soldier's palette by
# chance (its entries 1, 10, 12 and 15), which a soldier of another color would have changed.
FIXED = {"blownair", "blowngnd", "burnrun", "burnend"}
JOIN_GAP = 3       # Pieces at most this far apart are one frame.
LOOSE_WIDTH = 6    # A piece this wide or less is loose pixels of the nearer frame.
BAND_GAP = 4       # Rows of a sheet closer than this are one row.
REACH = 10         # How far a frame may move from the last one, looking for the likeness.


def find_sheet(start):
    folder = os.path.normpath(os.path.join(DEATHS, os.path.dirname(start)))
    start = os.path.basename(start)
    for name in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
        if name.lower().startswith(start.lower()) and name.lower().endswith(".png"):
            return os.path.join(folder, name)
    return None


def bands(art):
    rows = art.any(axis=1)
    out = []
    y = 0
    while y < len(rows):
        if rows[y]:
            start = y
            while y < len(rows) and rows[y]:
                y += 1
            if out and start - out[-1][1] < BAND_GAP:
                out[-1][1] = y
            else:
                out.append([start, y])
        else:
            y += 1
    return out


def pieces_of(art, top, bottom):
    columns = art[top:bottom].any(axis=0)
    runs = []
    x = 0
    while x < len(columns):
        if columns[x]:
            start = x
            while x < len(columns) and columns[x]:
                x += 1
            runs.append([start, x])
        else:
            x += 1
    # Loose pixels with the nearer frame, then what is close together.
    changed = True
    while changed:
        changed = False
        for i, (left, right) in enumerate(runs):
            if right - left > LOOSE_WIDTH or len(runs) < 2:
                continue
            gap_left = left - runs[i - 1][1] if i > 0 else 1 << 30
            gap_right = runs[i + 1][0] - right if i + 1 < len(runs) else 1 << 30
            other = i - 1 if gap_left <= gap_right else i + 1
            runs[other] = [min(runs[other][0], left), max(runs[other][1], right)]
            del runs[i]
            changed = True
            break
    joined = []
    for run in runs:
        if joined and run[0] - joined[-1][1] <= JOIN_GAP:
            joined[-1][1] = run[1]
        else:
            joined.append(list(run))
    frames = []
    for left, right in joined:
        rows = np.nonzero(art[top:bottom, left:right].any(axis=1))[0]
        frames.append((left, top + int(rows[0]), right, top + int(rows[-1]) + 1))
    return frames


def codes_of(pixels, art, green):
    codes = np.zeros(art.shape, dtype=np.uint16)
    entries = {color: index for index, color in enumerate(green) if index > 0}
    height, width = art.shape
    for y in range(height):
        for x in range(width):
            if art[y, x]:
                color = tuple(int(v) for v in pixels[y, x, :3])
                codes[y, x] = 0x4000 | entries[color] if color in entries else sprite_art.color_code(color)
    return codes


def body_middle(codes, green):
    """The middle column of a frame's body: its pixels that are not fire, which is bright or red."""
    columns = []
    for y, x in zip(*np.nonzero(codes)):
        code = int(codes[y, x])
        r, g, _ = green[code & 15] if code & 0xC000 == 0x4000 else ((code & 31) << 3, (code >> 5 & 31) << 3, (code >> 10 & 31) << 3)
        if not (r >= 200 or r > 2 * g + 16):
            columns.append(x)
    return int(round(float(np.median(columns)))) if columns else codes.shape[1] // 2


def cut(path, rows, placing, green, fixed=False):
    image = np.array(Image.open(path).convert("RGBA"))
    art = image[:, :, 3] >= 128
    codes = codes_of(image, art, [] if fixed else green)
    found = bands(art)
    frames = []
    feet = None
    for row in rows:
        if row >= len(found):
            print(f"soldier_deaths: {os.path.basename(path)} has no row {row}")
            return []
        top, bottom = found[row]
        row_frames = pieces_of(art, top, bottom)
        row_feet = max(box[3] for box in row_frames)
        for box in row_frames:
            frames.append((box, row_feet))
    cels = []
    previous = None
    for box, row_feet in frames:
        x0, y0, x1, y1 = box
        image_codes = codes[y0:y1, x0:x1]
        if placing == "body":
            left = -body_middle(image_codes, green)
            top = y0 - row_feet
        elif previous is None:
            left = -(x1 - x0) // 2
            top = y0 - row_feet if placing == "feet" else -(y1 - y0) // 2
        else:
            p_left, p_top, p_codes = previous
            dx, _ = sprite_art.best_offset(p_codes, image_codes, REACH, 0)
            left = p_left + dx
            # A soldier keeps the sheet's height from its feet; blood keeps its middle where the last one's was.
            top = y0 - row_feet if placing == "feet" else p_top + (p_codes.shape[0] - (y1 - y0)) // 2
        previous = (left, top, image_codes)
        cels.append((left, top, x1 - x0, y1 - y0, image_codes))
    return cels


def write(sets):
    os.makedirs(os.path.dirname(TARGET), exist_ok=True)
    with open(TARGET, "wb") as f:
        f.write(b"MSAD" + struct.pack("<I", len(sets)))
        for name, cels in sets:
            f.write(name.encode().ljust(8, b"\0") + struct.pack("<I", len(cels)))
            for left, top, width, height, codes in cels:
                f.write(struct.pack("<hhHH", left, top, width, height))
                f.write(codes.astype("<u2").tobytes())


def preview(sets, green, out):
    """Each set in a row, its frames side by side, each in a box of 160 by 160 around the soldier's place, which is the red cross."""
    box = 160
    widest = max(len(cels) for _, cels in sets)
    sheet = Image.new("RGB", (box * widest, box * len(sets)), (40, 40, 60))
    draw = ImageDraw.Draw(sheet)
    for row, (name, cels) in enumerate(sets):
        for column, (left, top, width, height, codes) in enumerate(cels):
            ox, oy = column * box + box // 2, row * box + box * 3 // 4
            for y in range(height):
                for x in range(width):
                    code = int(codes[y, x])
                    if code == 0:
                        continue
                    if code & 0xC000 == 0x4000:
                        color = green[code & 15]
                    else:
                        color = ((code & 31) << 3, (code >> 5 & 31) << 3, (code >> 10 & 31) << 3)
                    if 0 <= ox + left + x < sheet.width and 0 <= oy + top + y < sheet.height:
                        sheet.putpixel((ox + left + x, oy + top + y), color)
            draw.line([(ox - 3, oy), (ox + 3, oy)], fill=(255, 0, 0))
            draw.line([(ox, oy - 3), (ox, oy + 3)], fill=(255, 0, 0))
        draw.text((2, row * box + 2), name, fill=(255, 255, 0))
    sheet.save(out)


def main():
    if not os.path.isdir(DEATHS) or not os.path.exists(BLOOD):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("soldier_deaths: no sheets, nothing written")
        return
    green = sprite_art.palette_with_changes(GREEN)
    sets = []
    for name, sheet, rows, placing, *count in SETS:
        path = BLOOD if sheet is None else find_sheet(sheet)
        if path is None:
            print(f"soldier_deaths: no sheet for {name} ({sheet})")
            continue
        cels = cut(path, rows, placing, green, name in FIXED)[:count[0] if count else None]
        if cels:
            sets.append((name, cels))
    write(sets)
    print("soldier_deaths:", ", ".join(f"{name} {len(cels)}" for name, cels in sets))
    if "--preview" in sys.argv:
        preview(sets, green, sys.argv[sys.argv.index("--preview") + 1])


if __name__ == "__main__":
    main()
