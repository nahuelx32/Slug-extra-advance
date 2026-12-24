"""The slugs' bodies, from the player's sheets, for src/mods/slugs.cpp: build/slug_bodies.bin. So far the SV-001's.

art/sprites/vehiculos/Metal Slug.png has the tank's every movement on flat ground, "NORMAL ANGLE", and again on ground that goes up and down by 14 and by 45
degrees, and between those, "IN BETWEEN ANGLES", every 5.6 degrees, as it stands, stands low and is got into. On flat ground the GBA has the same pictures,
pixel for pixel, but for these: standing low its cannon is in, where the arcade's sticks out, and so it is as it opens; and a jump has two of its four shapes.
On a slope the GBA turns the flat ones by itself.

The file has one picture for each frame of the GBA's table and each lie of the ground, 19 of them, of 256ths of a turn, up to the right: LIES. Each is the
sheet's if it has it, or else the nearest one that it has, turned what is missing around the tank's place, by its edges, three times doubled. That is how the
sheet's own look: a flat one turned by 14 degrees falls on the sheet's at that angle, and where it does best is how each of them is placed, as a sheet does
not say it. On flat ground the place is the GBA's.

Pixels are entries of the tank's palette, so that the red tank's, the second one's and the blink go by theirs, or from FIRST_OWN on colors of the sheet's own,
kept at the end: the sparks of a hit and the light as one gets in.

  python -I tools/slug_bodies.py [--check] [--preview OUT.png]
"""
import functools
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import natives

Image.MAX_IMAGE_PIXELS = None
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "vehiculos", "Metal Slug.png")
TARGET = os.path.join(ROOT, "build", "slug_bodies.bin")
BACKS = ((153, 217, 234), (112, 146, 190))
ENTRIES = {(248, 248, 248): 1, (192, 192, 160): 2, (144, 144, 112): 3, (104, 104, 72): 4, (64, 64, 32): 5, (24, 24, 0): 6, (192, 184, 136): 7, (120, 112, 80): 8, (72, 64, 32): 9}
FIRST_OWN, SHEET_RIGHT, LAST_ROW = 16, 1600, 14210
FRAMES, FRAME_COUNT, FIRST_BODY, AFTER_BODY = 0x084B7508, 196, 0x13, 0xC1

LIES = (-32, -28, -24, -20, -16, -12, -10, -8, -4, 0, 4, 8, 10, 12, 16, 20, 24, 28, 32)
WHOLE = (-32, -10, 0, 10, 32)  # Those that the sheet has with all their movements, or nearly.
FLAT = LIES.index(0)
# The top of each movement's row, on flat ground and on the four slopes: 0 for one that it does not have, or has in another number of pictures.
ROWS = {
    "idle": (24, 2106, 4023, 6332, 8258), "drive": (98, 2183, 4103, 6410, 8343),
    "ahead": (172, 2262, 4183, 6489, 8428), "ahead2": (232, 2325, 4250, 6554, 8499), "back": (305, 2401, 4330, 6632, 8585), "back2": (366, 2464, 4395, 6698, 8656),
    "shoot": (440, 2540, 4473, 6777, 8741), "shoot2": (501, 2607, 4540, 6845, 8815), "jump": (575, 0, 0, 0, 0), "jump2": (651, 0, 0, 0, 0),
    "land": (740, 2686, 0, 6925, 0), "land2": (801, 2749, 0, 6991, 0), "crouch": (875, 2826, 5026, 7071, 9334), "crouch2": (938, 2890, 5093, 7141, 9411),
    "low": (1014, 2968, 5172, 7224, 9500), "lowdrive": (1072, 3033, 5252, 7285, 9574), "lowahead": (1130, 3098, 5332, 7346, 9649), "lowahead2": (1174, 3149, 5399, 7393, 9710),
    "lowback": (1231, 3213, 5479, 7453, 9785), "lowback2": (1276, 3264, 5544, 7501, 9848), "lowshoot": (1334, 3328, 5622, 7563, 9924), "lowshoot2": (1379, 3380, 5691, 7611, 9985),
    "enter": (1437, 3446, 5773, 7671, 10060), "hit": (1552, 3565, 0, 7802, 0), "hit2": (1621, 3648, 0, 7879, 0),
    "struck": (1684, 3712, 6000, 7948, 10291), "struck2": (1753, 3783, 6078, 8030, 10372), "air": (1830, 0, 0, 0, 0), "airland": (1898, 3868, 6170, 8108, 10454),
    "airstruck": (1964, 0, 0, 0, 0), "airstruck2": (2028, 3935, 6234, 8180, 10529),
}
# The rows of the angles in between, by how many of 256 of a turn, ahead of each its first column and the next side's: standing, standing low and getting in.
BETWEEN = {
    4: (10612, 10839, 10961), 8: (11080, 11311, 11439), 12: (11560, 11794, 11927), 16: (12049, 12282, 12418), 20: (12541, 12771, 12909), 24: (13033, 13262, 13406), 28: (13533, 13766, 13916),
    -4: (10612, 10847, 10966), -8: (11085, 11326, 11449), -12: (11576, 11818, 11945), -16: (12076, 12322, 12456), -20: (12594, 12843, 12982), -24: (13124, 13379, 13523), -28: (13669, 13920, 14073),
}
JUMP_LEFT = -28  # The two shapes of a jump that the GBA lacks go as the others, on their bottom: with that the jump of the player's clip is smooth.
MIDDLE = 400  # Those that go up are to the left of it.


def frames():
    """Which movement and picture each of the GBA's frames is. Most are the same, pixel for pixel."""
    out = {0x13: ("idle", 0), 0x27: ("idle", 1), 0x28: ("idle", 2), 0x4D: ("shoot", 0), 0x56: ("low", 0), 0x72: ("low", 1), 0x73: ("low", 2), 0x9B: ("hit2", 2), 0x9C: ("struck", 0),
           0x9D: ("struck", 5), 0xC0: ("enter", 1), 0xBF: ("enter", 3), 0xBE: ("enter", 4)}
    for first, name, start, count in (
            (0x14, "drive", 1, 19), (0x29, "ahead", 0, 4), (0x2D, "back", 0, 4), (0x31, "ahead2", 0, 4), (0x35, "back2", 0, 4), (0x39, "shoot", 0, 10), (0x43, "shoot2", 0, 10),
            (0x4E, "crouch", 0, 8), (0x57, "lowdrive", 1, 19), (0x6A, "lowshoot", 0, 4), (0x6E, "lowshoot2", 0, 4), (0x74, "lowahead", 0, 4), (0x78, "lowback", 0, 4), (0x7C, "lowahead2", 0, 4),
            (0x80, "lowback2", 0, 4), (0x84, "land", 0, 4), (0x88, "jump", 0, 2), (0x8A, "land2", 0, 4), (0x8E, "hit", 0, 13), (0x9E, "struck2", 0, 4), (0xA2, "jump2", 0, 2),
            (0xA4, "crouch2", 0, 2), (0xA6, "crouch2", 4, 2), (0xA8, "crouch2", 2, 2), (0xAA, "air", 0, 6), (0xB0, "airland", 0, 8), (0xB8, "airstruck", 0, 4), (0xBC, "airstruck2", 0, 2)):
        out.update({first + i: (name, start + i) for i in range(count)})
    # What the GBA lacks, past its table: a jump's other two shapes, and the hatch as it moves. Open and still, it is the second picture, as in the player's clip.
    out.update({FRAME_COUNT + i: (name, n) for i, (name, n) in enumerate((("jump", 2), ("jump", 3), ("jump2", 2), ("jump2", 3), ("enter", 2)))})
    return out


def coded(image, colors):
    """The sheet's pixels as entries, or as colors of its own, 0 for nothing."""
    out = np.zeros(image.shape[:2], np.uint8)
    wide = image[:, :, 0].astype(np.uint32) << 16 | image[:, :, 1].astype(np.uint32) << 8 | image[:, :, 2]
    for color in np.unique(wide):
        rgb = (int(color >> 16), int(color >> 8 & 255), int(color & 255))
        if rgb in BACKS:
            continue
        entry = ENTRIES.get(rgb)
        if entry is None:
            colors.append(rgb)
            entry = FIRST_OWN + len(colors) - 1
        out[wide == color] = entry
    return out


def pictures(codes, top, left, right):
    """A row's pictures, one after another, by its empty columns: sparks too near to tell go with theirs."""
    rows = (codes[top:top + 140, left:right] != 0).any(axis=1)
    bottom = top + int(np.argmin(rows)) if not rows.all() else top + 140
    band, found = codes[top:bottom, left:right], []
    for x in np.nonzero((band != 0).any(axis=0))[0]:
        if found and x - found[-1][1] < 2:
            found[-1][1] = int(x) + 1
        else:
            found.append([int(x), int(x) + 1])
    # A tank is 40 columns or more of the palette's: what else there is is loose sparks, of the nearest one.
    tanks = [part for part in found if (((band[:, part[0]:part[1]] > 0) & (band[:, part[0]:part[1]] < FIRST_OWN)).any(axis=0)).sum() >= 40]
    for part in found:
        if part not in tanks:
            near = min(tanks, key=lambda t: min(abs(part[0] - t[1]), abs(part[1] - t[0])))
            near[0], near[1] = min(near[0], part[0]), max(near[1], part[1])
    return [trimmed(band[:, a:b]) for a, b in tanks]


def trimmed(picture):
    ys, xs = np.nonzero(picture)
    return picture[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def enlarged(picture):
    """Twice as large, its edges followed."""
    wide = np.pad(picture, 1)
    middle, up, right, down, left = wide[1:-1, 1:-1], wide[:-2, 1:-1], wide[1:-1, 2:], wide[2:, 1:-1], wide[1:-1, :-2]
    out = np.zeros((picture.shape[0] * 2, picture.shape[1] * 2), picture.dtype)
    out[::2, ::2] = np.where((left == up) & (left != down) & (up != right), up, middle)
    out[::2, 1::2] = np.where((up == right) & (up != left) & (right != down), right, middle)
    out[1::2, ::2] = np.where((down == left) & (down != right) & (left != up), left, middle)
    out[1::2, 1::2] = np.where((right == down) & (right != up) & (down != left), down, middle)
    return out


REACH = 140  # Of a square with a picture and its place in the middle: the cannon's smoke ends 120 ahead.


@functools.lru_cache(maxsize=None)
def turned_axes(units):
    """Where each pixel of that square comes from, across and down, for a picture turned so much."""
    rows, columns = np.mgrid[-REACH:REACH, -REACH:REACH] + 0.5
    angle = 2 * np.pi * units / 256
    return columns * np.cos(angle) - rows * np.sin(angle), columns * np.sin(angle) + rows * np.cos(angle)


LARGE = [None, None]  # The last picture turned, and that one 8 times as large: each is turned to many angles, one after the other.


def turned(cel, units):
    """A placed picture turned to the left around its place, on a square of twice REACH with that in its middle."""
    left, top, large = cel[0], cel[1], cel[2]
    if units == 0:
        out = np.zeros((2 * REACH, 2 * REACH), np.uint8)
        out[top + REACH:top + REACH + large.shape[0], left + REACH:left + REACH + large.shape[1]] = large
        return out
    if LARGE[0] is not large:
        LARGE[:] = large, enlarged(enlarged(enlarged(large)))
    large = LARGE[1]
    from_across, from_down = turned_axes(units)
    across = np.floor((from_across - left) * 8 + 1e-6).astype(int)
    down = np.floor((from_down - top) * 8 + 1e-6).astype(int)
    there = (across >= 0) & (down >= 0) & (across < large.shape[1]) & (down < large.shape[0])
    return np.where(there, large[np.clip(down, 0, large.shape[0] - 1), np.clip(across, 0, large.shape[1] - 1)], 0).astype(np.uint8)


def cut(square):
    ys, xs = np.nonzero(square)
    return int(xs.min()) - REACH, int(ys.min()) - REACH, square[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def placed(picture, square, reach=7, first_own=FIRST_OWN):
    """Where a picture falls best on another: how alike they are there, and its left and top from the place."""
    left, top, there = cut(np.where(square < first_own, square, 0))
    own = (picture > 0) & (picture < first_own)
    ys, xs = np.nonzero(own)
    values = picture[ys, xs]
    ox, oy = left - int(xs.min()), top + there.shape[0] - 1 - int(ys.max())
    best = (-1.0, 0, 0)
    for y in range(oy - reach, oy + reach + 1):
        for x in range(ox - reach, ox + reach + 1):
            best = max(best, (float((square[ys + y + REACH, xs + x + REACH] == values).mean()), x, y))
    return best


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("slug_bodies: no sheet, nothing written")
        return
    if len(sys.argv) == 1 and os.path.exists(TARGET) and os.path.getmtime(TARGET) >= max(map(os.path.getmtime, (SHEET, __file__, natives.__file__))):
        return  # Some seconds, and nothing of it has changed.
    colors, checks = [], []
    codes = coded(np.array(Image.open(SHEET).convert("RGB").crop((0, 0, SHEET_RIGHT, LAST_ROW))), colors)
    wanted, flat = frames(), {}
    table = {name: [pictures(codes, top, 0, SHEET_RIGHT) if top else None for top in tops] for name, tops in ROWS.items()}
    for frame, (name, i) in wanted.items():
        # On flat ground as the GBA has it.
        picture = table[name][0][i]
        if frame >= FRAME_COUNT:
            flat[name, i] = (JUMP_LEFT, -picture.shape[0], picture)
            continue
        rom = natives.rom_frame(frame, table=FRAMES)
        square = np.zeros((2 * REACH, 2 * REACH), np.uint8)
        square[rom[1] + REACH:rom[1] + REACH + rom[2].shape[0], rom[0] + REACH:rom[0] + REACH + rom[2].shape[1]] = rom[2]
        score, x, y = placed(picture, square)
        checks.append((score, 0, name, i, f"{frame:X}", x, y))
        flat[name, i] = (x, y, picture)
    cels, places = [], {}
    order = {0: 0, 10: 1, 32: 2, -10: 3, -32: 4}
    own = {}  # Those of the sheet on each lie.
    for (name, i), cel in flat.items():
        for lie in LIES:
            found = None
            if lie == 0:
                own[name, i, 0] = cel
                continue
            if lie in order:
                row = table[name][order[lie]]
                if row is not None and i < len(row) and len(row) == len(table[name][0]):
                    found = row[i]
            elif name in ("idle", "low", "enter"):
                left, right = (0, MIDDLE) if lie > 0 else (MIDDLE, 760)
                row = pictures(codes, BETWEEN[lie][("idle", "low", "enter").index(name)], left, right)
                found = row[i] if i < len(row) else None
            if found is None:
                continue
            score, x, y = placed(found, turned(cel, lie))
            checks.append((score, lie, name, i, "", x, y))
            own[name, i, lie] = (x, y, found)
    index = np.full((FRAME_COUNT + 5, len(LIES)), 0xFFFF, np.uint16)
    for frame, (name, i) in wanted.items():
        for n, lie in enumerate(LIES):
            if (name, i, lie) not in places:
                cel = own.get((name, i, lie))
                if cel is None:
                    near = min((whole for whole in WHOLE if (name, i, whole) in own), key=lambda whole: abs(whole - lie))
                    cel = cut(turned(own[name, i, near], lie - near))
                places[name, i, lie] = len(cels)
                cels.append(cel)
            index[frame, n] = places[name, i, lie]
    if "--check" in sys.argv:
        for check in sorted(checks)[:60]:
            print("%.3f lie %d %s %d %s at %d,%d" % check)
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels, places, colors)
    size = write(TARGET, FRAMES, LIES, index, cels, [(color, 0) for color in colors])
    print(f"slug_bodies: {len(cels)} pictures, {len(own)} of the sheet's, {len(colors)} colors of its own, {size >> 10} KB")


def write(target, table, lies, index, cels, colors):
    """The file, as src/mods/slugs.cpp reads it: of which table of the GBA's frames, a picture for each row and lie, the pictures' places and sizes, the
    sheet's own colors, each with the entry that stands for it when the game draws in a palette other than the tank's, 0 for none, and the pixels."""
    data, offset, heads = [], 0, []
    for x, y, picture in cels:
        heads.append(struct.pack("<hhHHI", x, y, picture.shape[1], picture.shape[0], offset))
        data.append(picture.astype(np.uint8).tobytes())
        offset += picture.size
    with open(target, "wb") as out:
        out.write(struct.pack("<4sIIIII", b"MSBB", table, index.shape[0], len(lies), len(cels), len(colors)))
        out.write(struct.pack(f"<{len(lies)}h", *lies) + index.astype(np.uint16).tobytes() + b"".join(heads))
        out.write(b"".join(struct.pack("<HH", 0x8000 | r >> 3 | g >> 3 << 5 | b >> 3 << 10, entry) for (r, g, b), entry in colors) + b"".join(data))
    return offset


def preview(out, cels, places, colors, shown=("idle", "drive", "shoot", "jump", "land", "crouch", "low", "enter", "hit", "struck"), picture=2):
    size = 110
    sheet = np.zeros((size * len(shown), size * len(LIES), 3), np.uint8) + 90
    look = np.zeros((256, 3), np.uint8)
    for color, entry in ENTRIES.items():
        look[entry] = color
    for n, color in enumerate(colors):
        look[FIRST_OWN + n] = color
    for row, name in enumerate(shown):
        for column, lie in enumerate(LIES):
            left, top, cel = cels[places[name, picture if (name, picture, 0) in places else 0, lie]]
            ox, oy = column * size + size // 2, row * size + 85
            # The ground it lies on, by its angle.
            for x in range(-40, 41):
                y = int(round(-x * np.tan(2 * np.pi * lie / 256)))
                if -80 < y < 24:
                    sheet[oy + y, ox + x] = (200, 60, 60)
            for y, x in zip(*np.nonzero(cel)):
                b, a = oy + top + y, ox + left + x
                if row * size <= b < (row + 1) * size and column * size <= a < (column + 1) * size:
                    sheet[b, a] = look[cel[y, x]]
    Image.fromarray(sheet).save(out)


if __name__ == "__main__":
    main()
