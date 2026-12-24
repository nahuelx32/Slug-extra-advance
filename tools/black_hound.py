"""The SV-III, the Black Hound, from the player's sheet, for src/mods/slugs.cpp: build/black_hound.bin, its body, and build/black_mortar.bin, its launcher.

art/sprites/vehiculos/SVIII Black Hound.png is The Huntress's sheet of the tank of Metal Slug 5, on a light blue, and under it Gussprint's, on green, with the
same pictures and some more. It looks to the left there, as it does in that game, and to the right on the GBA, whose black tank it is: 109 of its frames are the
sheet's in a mirror, pixel for pixel but for their colors. The GBA draws the wheels' browns and the dark grays all in one black, as its palette has two entries
of the same color for them, 5 and 6, which is what the sheet tells apart. So a frame with no picture in the sheet, as those of a hit, is the GBA's with those
two entries' colors put back, and which of them are the wheels' brown is learnt from the frames that have one: by what is around each pixel.

The sheet has the tank on flat ground alone. On the other lies of the ground, those of slug_bodies.py, each picture is that one turned, as that tool does it.

"MORTAR CANNON" is what it has on its back, seven pictures standing up, for the kick of a shot, and seven of its fire, which light the tube. The GBA has it lying,
one picture and three of the fire, and turns it by itself. Here it is at each of 32 angles, the arcade's tube whole, with the ball it turns on as the GBA's:
row 0 at rest and 1 to 5 the steps of a shot. Where a fire goes on its tube comes from the frames that the GBA has of them standing up, 0x76 to 0x7C, and
does not use.

  python -I tools/black_hound.py [--check] [--preview OUT.png]
"""
import collections
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import natives
import slug_bodies
from slug_bodies import FIRST_OWN, LIES, REACH, cut, turned

Image.MAX_IMAGE_PIXELS = None
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "SVIII Black Hound.png")
TARGET, MORTAR_TARGET = (os.path.join(ROOT, "build", name) for name in ("black_hound.bin", "black_mortar.bin"))
BACKS = ((153, 217, 234), (0, 128, 0))
SHEET_RIGHT, WIDTH = 1400, 30
FRAMES, FRAME_COUNT = 0x08515F0C, 200
# The tank's palette as it is painted in palettes.txt, which is the sheet's colors.
ENTRIES = {(144, 144, 144): 1, (96, 104, 104): 2, (56, 64, 64): 3, (32, 40, 40): 4, (8, 16, 16): 6, (184, 176, 136): 7, (120, 112, 80): 8, (72, 64, 32): 9, (72, 0, 0): 14}
# The colors that the GBA has not, and the entry that is in their place: the dark gray, and the browns of the wheels.
GRAY, BROWN, DARK_BROWN = (16, 24, 24), (40, 32, 0), (16, 8, 0)
OWN = ((GRAY, 5), (BROWN, 5), (DARK_BROWN, 6))
WHEEL = {5: FIRST_OWN + 1, 6: FIRST_OWN + 2}
PLAIN = {5: FIRST_OWN, 6: 6}
# The first of the GBA's frames of each stretch, the top of its row in the sheet, its first picture there, and how many.
STRETCHES = ((0x20, 92, 0, 20), (0x34, 166, 0, 1), (0x37, 166, 1, 3), (0x3A, 226, 0, 4), (0x3E, 300, 0, 1), (0x46, 300, 1, 9), (0x50, 463, 0, 1), (0x53, 463, 1, 3), (0x56, 374, 0, 1),
             (0x57, 524, 0, 4), (0x5B, 1576, 0, 12), (0x70, 1512, 0, 2), (0x7D, 1218, 2, 3), (0x80, 1351, 0, 20), (0x9E, 1410, 0, 4), (0xA2, 1454, 0, 3), (0xAE, 463, 0, 4), (0xB2, 374, 0, 2),
             (0xB8, 4189, 0, 2), (0xC0, 1410, 3, 1), (0xC1, 1454, 0, 3))
MORE = ((374, 2), (374, 3), (4189, 2), (4189, 3))  # Past the GBA's table: a jump's other two shapes, in its two rows.
JUMP_LEFT = -28
NOT_BODY = (*range(0x67, 0x70), *range(0x72, 0x7D), *range(0xC4, 0xC8))
AROUND = (2, 1)  # Pixels to each side that tell where one is, and fewer for what is not found by those.

ANGLES = 32
TUBE_ROW, FIRE_ROW, MORTAR_RIGHT = (3105, 3146), (3151, 3241), 170
IDLE_TUBE, SHOT = 3, (1, 2, 3, 4, 5)  # Which of the seven lies as the GBA's does, and those of a shot's five steps.
TUBE_LEFT, TUBE_DOWN, FIRE_DOWN, FIRE_LEFTS = -21, -3130, -3227, {5: -16}  # From the point it turns on, standing up: a row of the sheet less this is how far down.
LYING = (-15, -18)  # Where the tube's corner goes once it lies.
GUN_FRAME, BALL_TOP = 0x72, 0


def row_parts(image, top, bottom, right, apart=2):
    """A row's pictures by its empty columns, each with its place in the sheet."""
    there = (image[top:bottom, :right] != 0)
    found = []
    for x in np.nonzero(there.any(axis=0))[0]:
        if found and x - found[-1][1] < apart:
            found[-1][1] = int(x) + 1
        else:
            found.append([int(x), int(x) + 1])
    out = []
    for a, b in found:
        ys = np.nonzero(there[:, a:b].any(axis=1))[0]
        out.append((a, top + int(ys[0]), image[top + ys[0]:top + ys[-1] + 1, a:b]))
    return out


def coded(image, colors):
    """The sheet's pixels as entries of the tank's palette, or from FIRST_OWN on as the colors that are in the list, where new ones go."""
    out = np.zeros(image.shape[:2], np.uint8)
    wide = image[:, :, 0].astype(np.uint32) << 16 | image[:, :, 1].astype(np.uint32) << 8 | image[:, :, 2]
    for color in np.unique(wide):
        rgb = (int(color >> 16), int(color >> 8 & 255), int(color & 255))
        if rgb in BACKS:
            continue
        entry = ENTRIES.get(rgb)
        if entry is None:
            known = [c for c, _ in colors]
            if rgb not in known:
                colors.append((rgb, 0))
                known.append(rgb)
            entry = FIRST_OWN + known.index(rgb)
        out[wide == color] = entry
    return out


def row_of(sheet, top, colors):
    """A row of tanks, in a mirror."""
    band = sheet[top:top + 80, :SHEET_RIGHT]
    empty = ~(~np.isin(band[:, :, 0].astype(np.uint32) << 16 | band[:, :, 1].astype(np.uint32) << 8 | band[:, :, 2], [r << 16 | g << 8 | b for r, g, b in BACKS])).any(axis=1)
    codes = coded(band[:int(np.argmax(empty))], colors)
    tanks = [part for part in row_parts(codes, 0, codes.shape[0], codes.shape[1]) if part[2].shape[1] >= WIDTH]
    return [slug_bodies.trimmed(part[2][:, ::-1]) for part in tanks]


def as_the_gba(picture):
    """With the colors that the GBA has not as the entries in their place."""
    out = picture.copy()
    for n, (_, entry) in enumerate(OWN):
        out[picture == FIRST_OWN + n] = entry
    return out


def padded(entries):
    return {around: np.pad(entries, around) for around in AROUND}


def surroundings(wide, y, x, around):
    return around, wide[around][y:y + 2 * around + 1, x:x + 2 * around + 1].tobytes()


def learn(pictures):
    """How often a dark pixel is the wheels' brown, by what is around it."""
    seen = collections.defaultdict(lambda: [0, 0])
    for picture in pictures:
        entries = as_the_gba(picture)
        wide = padded(entries)
        for y, x in zip(*np.nonzero((entries == 5) | (entries == 6))):
            for around in AROUND:
                seen[surroundings(wide, y, x, around)][int(picture[y, x] in WHEEL.values())] += 1
    return seen


def shaded(entries, seen):
    """A frame of the GBA with those colors put back. A pixel whose surroundings are in no picture goes by the ones next to it."""
    out, unknown, wide = entries.astype(np.uint8).copy(), [], padded(entries)
    for y, x in zip(*np.nonzero((entries == 5) | (entries == 6))):
        gray, brown = next((seen[key] for key in (surroundings(wide, y, x, around) for around in AROUND) if key in seen), (0, 0))
        if gray + brown == 0:
            unknown.append((y, x))
        out[y, x] = (WHEEL if brown > gray else PLAIN)[int(entries[y, x])]
    for y, x in unknown:
        near = out[max(0, y - 1):y + 2, max(0, x - 1):x + 2]
        if np.isin(near, list(WHEEL.values())).sum() > np.isin(near, (FIRST_OWN, 6)).sum():
            out[y, x] = WHEEL[int(entries[y, x])]
    return out, len(unknown)


def body(sheet, colors, checks):
    rows, flat = {}, {}
    for top in dict.fromkeys([s[1] for s in STRETCHES] + [m[0] for m in MORE]):
        rows[top] = row_of(sheet, top, colors)
    seen = learn([picture for row in rows.values() for picture in row])
    of_the_sheet = 0
    for first, top, picture, count in STRETCHES:
        for i in range(count):
            left, up, rom = natives.rom_frame(first + i, table=FRAMES)
            rom = (rom & 15).astype(np.uint8)
            square = np.zeros((2 * REACH, 2 * REACH), np.uint8)
            square[up + REACH:up + REACH + rom.shape[0], left + REACH:left + REACH + rom.shape[1]] = rom
            cel = rows[top][picture + i]
            score, x, y = slug_bodies.placed(as_the_gba(cel), square)
            checks.append((score, f"{first + i:X}", top, picture + i, x, y))
            flat[first + i] = (x, y, cel)
            of_the_sheet += 1
    wrong = total = 0
    for frame in range(FRAME_COUNT):
        if frame in NOT_BODY:
            continue
        left, up, rom = natives.rom_frame(frame, table=FRAMES)
        made, unknown = shaded((rom & 15).astype(np.uint8), seen)
        if frame not in flat:
            flat[frame] = (left, up, made)
            checks.append((1.0, f"{frame:X}", "the GBA's, pixels not seen before", unknown, "of", int((rom != 0).sum())))
    # How well that does: each frame of a row that the sheet has, from the rest of the sheet.
    for top in (1576, 300, 374):
        other = learn([picture for key, row in rows.items() if key != top for picture in row])
        for cel in rows[top]:
            made, _ = shaded(as_the_gba(cel), other)
            wrong, total = wrong + int((made != cel).sum()), total + int((cel != 0).sum())
    for i, (top, n) in enumerate(MORE):
        cel = rows[top][n]
        flat[FRAME_COUNT + i] = (JUMP_LEFT, -cel.shape[0], cel)
    index, cels = np.full((FRAME_COUNT + len(MORE), len(LIES)), 0xFFFF, np.uint16), []
    for frame, cel in sorted(flat.items()):
        for n, lie in enumerate(LIES):
            index[frame, n] = len(cels)
            cels.append(cel if lie == 0 else cut(turned(cel, lie)))
    return index, cels, of_the_sheet, wrong / total


def mortar(sheet, colors):
    codes = coded(sheet[TUBE_ROW[0]:FIRE_ROW[1], :MORTAR_RIGHT], colors)
    for n in range(len(OWN), len(colors)):
        # Bright ones are the fire's, in place of nothing: the entries of the tank's palette for fire are 10 to 13 and 15, the nearest.
        if colors[n][1] == 0:
            r, g, b = colors[n][0]
            colors[n] = (colors[n][0], 6 if r < 100 else 13 if g < 100 else 12 if g < 160 else 11 if b < 60 else 10 if b < 160 else 15)
    tubes = row_parts(codes, 0, TUBE_ROW[1] - TUBE_ROW[0], MORTAR_RIGHT)
    fires = row_parts(codes, FIRE_ROW[0] - TUBE_ROW[0], FIRE_ROW[1] - TUBE_ROW[0], MORTAR_RIGHT, 3)
    standing = []
    for step, n in enumerate((IDLE_TUBE, *SHOT)):
        square = np.zeros((2 * REACH, 2 * REACH), np.uint8)

        def put(picture, left, up):
            there = picture != 0
            square[up + REACH:up + REACH + picture.shape[0], left + REACH:left + REACH + picture.shape[1]][there] = picture[there]
        _, top, tube = tubes[n]
        put(tube[:, ::-1], TUBE_LEFT, top + TUBE_ROW[0] + TUBE_DOWN)
        if step > 0:
            _, top, fire = fires[n]
            fire, up = fire[:, ::-1], top + TUBE_ROW[0] + FIRE_DOWN
            left = FIRE_LEFTS.get(n)
            if left is None:
                # Its lit tube on the tube: where all of what is under the mouth falls on it.
                low = [(y, x) for y, x in zip(*np.nonzero(fire)) if y + up > -20]
                left = max(range(TUBE_LEFT - 20, TUBE_LEFT + 6), key=lambda at: sum(square[y + up + REACH, x + at + REACH] != 0 for y, x in low))
            put(fire, left, up)
        standing.append(square)
    # Lying, to the right, as the GBA's is, and the ball that one turns on.
    lying = [np.rot90(square, 3) for square in standing]
    ys, xs = np.nonzero(lying[0])
    # The point it turns on goes where that of the first one says.
    shift = (LYING[1] + REACH - int(ys.min()), LYING[0] + REACH - int(xs.min()))
    left, up, rom = natives.rom_frame(GUN_FRAME, table=FRAMES)
    index, cels = np.zeros((len(lying), ANGLES), np.uint16), []
    for row, square in enumerate(lying):
        square = np.roll(square, shift, axis=(0, 1))
        for y, x in zip(*np.nonzero(rom)):
            at = (y + up + REACH, x + left + REACH)
            if y + up >= BALL_TOP - 8 and square[at] == 0:
                square[at] = PLAIN.get(int(rom[y, x] & 15), int(rom[y, x] & 15))
        cel = cut(square)
        for angle in range(ANGLES):
            index[row, angle] = len(cels)
            cels.append(cut(turned(cel, angle * 256 // ANGLES)))
    return index, cels


def main():
    if not os.path.exists(SHEET):
        for target in (TARGET, MORTAR_TARGET):
            if os.path.exists(target):
                os.remove(target)
        print("black_hound: no sheet, nothing written")
        return
    if len(sys.argv) == 1 and all(os.path.exists(t) and os.path.getmtime(t) >= max(map(os.path.getmtime, (SHEET, __file__, natives.__file__, slug_bodies.__file__))) for t in (TARGET, MORTAR_TARGET)):
        return  # Some seconds, and nothing of it has changed.
    sheet = np.array(Image.open(SHEET).convert("RGB").crop((0, 0, SHEET_RIGHT, 4400)))
    colors, checks = list(OWN), []
    index, cels, of_the_sheet, wrong = body(sheet, colors, checks)
    size = slug_bodies.write(TARGET, FRAMES, LIES, index, cels, colors)
    fire = list(OWN)
    tubes, tube_cels = mortar(sheet, fire)
    slug_bodies.write(MORTAR_TARGET, FRAMES, [n * 256 // ANGLES for n in range(ANGLES)], tubes, tube_cels, fire)
    print(f"black_hound: {len(cels)} pictures of {of_the_sheet} frames of the sheet and {len(cels) // len(LIES) - of_the_sheet} more, {len(colors)} colors of its own, {size >> 10} KB; "
          f"the wheels' brown put back wrong in {wrong:.2%} of the pixels; its launcher, {len(tube_cels)}")
    if "--check" in sys.argv:
        for check in checks:
            print(*check)
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], index, cels, colors, tubes, tube_cels, fire)


def preview(out, index, cels, colors, tubes, tube_cels, fire):
    size, shown = 90, (0x20, 0x35, 0x42, 0x4E, 0x56, 202, 0x71, 0x80, 0x9C, 0x1A, 0x13, 0x60)
    sheet = np.zeros((size * (len(shown) + 6), size * len(LIES), 3), np.uint8) + 110

    def look(own):
        table = np.zeros((256, 3), np.uint8)
        for color, entry in ENTRIES.items():
            table[entry] = color
        for n, (color, _) in enumerate(own):
            table[FIRST_OWN + n] = color
        return table

    def draw(cel, row, column, table, down):
        left, top, picture = cel
        for y, x in zip(*np.nonzero(picture)):
            b, a = row * size + down + top + y, column * size + size // 2 + left + x
            if 0 <= b < sheet.shape[0] and 0 <= a < sheet.shape[1]:
                sheet[b, a] = table[picture[y, x]]
    for row, frame in enumerate(shown):
        for n in range(len(LIES)):
            draw(cels[index[frame, n]], row, n, look(colors), 72)
    for row in range(6):
        for n in range(len(LIES)):
            draw(tube_cels[tubes[row, n]], len(shown) + row, n, look(fire), 45)
    Image.fromarray(sheet).save(out)


if __name__ == "__main__":
    main()
