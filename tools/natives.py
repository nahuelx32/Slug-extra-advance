"""The natives with feathers of Mission 3 and the Dungeon, from the player's sheet, for src/mods/natives.cpp: build/natives.bin.

art/sprites/nativos expandido.png is Yossho's, from SNK's sprites: credit in CREDITS.md. It is rows of frames under their titles (IDLE, TURNING, MOVING,
JUMPING...), a native facing left. The GBA's 88 frames (0x0864D384) are some of them: anchors() finds which by their shapes, and those say where each
row's frames go from the native's place, as tools/japanese.py does, whose functions this uses.

A pixel in one of the native's colors, in the sheet's own shades, is kept as the entry of its palette, 011, and gets its color in the game from what
palettes.txt gives that palette, so this follows the player's colors. Fire and blood keep their own.

The GBA draws what it has in its hand, an axe or a torch, as a frame of its own with the body's: here it goes in the same picture, from the ROM.

  python -I tools/natives.py [--preview OUT.png]
"""
import os
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import items_export
import japanese
import soldier_deaths
import sprite_art
import sprites

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "nativos expandido.png")
TARGET = os.path.join(ROOT, "build", "natives.bin")
CELL_BACK = (53, 148, 84)
FRAMES, FRAME_COUNT, ANIMATIONS, ANIMATION_COUNT = 0x0864D384, 88, 0x0863EBCC, 34
PALETTE, TORCH_PALETTE = 0x011, 0x012

# The sheet's shades of the palette's entries.
SHADES = {(240, 240, 224): 1, (234, 187, 139): 2, (197, 121, 71): 3, (145, 77, 39): 4, (86, 49, 27): 5, (24, 24, 0): 6, (24, 8, 0): 6, (221, 198, 122): 7,
          (180, 133, 71): 8, (122, 88, 33): 9, (64, 32, 0): 10, (160, 177, 194): 11, (107, 128, 142): 12, (46, 82, 96): 13, (200, 200, 176): 14, (112, 104, 80): 15}
# The rows, top, bottom, and from where to where sideways.
ROWS = {
    "idle": (35, 87, 0, 190), "turn": (35, 87, 190, 340), "run": (133, 185, 0, 914), "jump": (224, 273, 0, 914), "land": (314, 355, 0, 914),
    "idle_axe": (386, 433, 0, 914), "run_axe": (467, 520, 0, 914), "axe": (552, 602, 0, 914), "throw": (646, 696, 0, 914), "throw_up": (716, 770, 0, 914),
    "throw_down": (783, 837, 0, 914), "laugh": (886, 933, 0, 200), "scream": (976, 1030, 0, 200), "fall": (1068, 1116, 0, 914),
    "burn": (1216, 1280, 0, 914), "burnfall": (1300, 1365, 0, 914),
}
COUNTS = {"idle": 4, "turn": 3, "run": 12, "jump": 9, "land": 6, "idle_axe": 4, "run_axe": 12, "axe": 14, "throw": 6, "throw_up": 6, "throw_down": 6, "laugh": 4,
          "scream": 3, "fall": 14, "burn": 8, "burnfall": 13}
BURST = (1128, 1176, 21, 66, 62, 9)  # In cells: top, bottom, the first one's left, how far apart, how wide, how many.
WEAPONS = set(range(0x22, 0x2D)) | set(range(0x36, 0x3E)) | set(range(0x4C, 0x55))
AXE_UP_AHEAD = 0x54  # The axe for a raised hand ahead, which the ROM has and shows with no body.

r = japanese.r
# The axe's attack starts with the arm raised ahead and then back: in the sheet's order, with the axe in its hand, it went back, ahead and back again.
ANIMATIONS_OF = {
    0x00: [("idle", i) for i in (0, 1, 2, 3, 2, 1)], 0x01: [("idle", i) for i in (0, 1, 2, 3, 2, 1)], 0x02: r("run", 0, 11),
    0x03: [r("jump", 0, 3), r("jump", 4, 4), r("jump", 5, 5), r("jump", 6, 6)], 0x04: [r("jump", 6, 6), r("jump", 7, 7), r("jump", 8, 8)],
    0x05: [r("land", 0, 4), r("land", 5, 5)], 0x06: [r("idle_axe", 0, 0), r("idle_axe", 1, 1), r("idle_axe", 2, 2), r("idle_axe", 3, 3)],
    0x07: [[("run_axe", (2 * k + 1) % 12), ("run_axe", (2 * k + 2) % 12)] for k in range(6)],
    0x08: r("fall", 0, 1), 0x09: r("fall", 2, 3), 0x0A: [r("fall", 4, 6), r("fall", 7, 8), r("fall", 9, 10), r("fall", 11, 12), r("fall", 13, 13)],
    0x0B: [r("axe", 1, 0), r("axe", 2, 3), r("axe", 4, 5), r("axe", 6, 6), r("axe", 7, 7), r("axe", 8, 8), r("axe", 9, 11), r("axe", 12, 13)],
    0x0C: [r("axe", 0, 0), r("axe", 2, 3), r("axe", 4, 4)], 0x0D: [r("throw", 0, 1), r("throw", 2, 2), r("throw", 3, 3), r("throw", 4, 4), r("throw", 5, 5)],
    0x0E: [r("throw_up", 0, 0), r("throw_up", 1, 1), r("throw_up", 2, 3), r("throw_up", 4, 4), r("throw_up", 5, 5)],
    0x0F: [r("throw_down", 0, 0), r("throw_down", 1, 1), r("throw_down", 2, 3), r("throw_down", 4, 4), r("throw_down", 5, 5)],
    0x10: [r("laugh", 0, 1), r("laugh", 2, 2), r("laugh", 3, 3), r("laugh", 2, 2)],
    0x11: [r("scream", 0, 0)] + [r("scream", 1 + i % 2, 1 + i % 2) for i in range(14)] + [r("scream", 0, 0)],
}
SETS = {"turn": r("turn", 0, 2), "fall": r("fall", 0, 13), "burst": r("burst", 0, 8), "burn": r("burn", 0, 7), "burnfall": r("burnfall", 0, 12)}


def codes_of(pixels, art):
    codes = japanese.codes_of(pixels, art)
    for shade, entry in SHADES.items():
        codes[art & (pixels[:, :, :3] == shade).all(axis=2)] = 0x4000 | entry
    return codes


def rom_frame(number, palette=None, table=FRAMES):
    """A frame of the GBA as left, top and codes: entries of the native's palette, or another's colors."""
    frame = sprites.u32(table + number * 4)
    entries = np.array(sprites.draw_frame(frame, [(0, 0, 0, 0)] + [(i, i, i, 255) for i in range(1, 16)]))
    image = np.where(entries[:, :, 3] > 0, 0x4000 | entries[:, :, 0].astype(np.uint16), 0).astype(np.uint16)
    if palette is not None:
        for i, color in enumerate(sprite_art.palette_with_changes(palette)):
            image[image == (0x4000 | i)] = sprite_art.color_code(tuple(int(v) for v in color[:3]))
    left, top = items_export.frame_box(frame)
    ys, xs = np.nonzero(image)
    return left + int(xs.min()), top + int(ys.min()), image[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def alike(a, b):
    """How much two shapes are the same, and how far b goes from a's corner for that."""
    best = (0.0, 0, 0)
    if abs(a.shape[0] - b.shape[0]) > 5 or abs(a.shape[1] - b.shape[1]) > 6:
        return best
    size = (max(a.shape[0], b.shape[0]) + 12, max(a.shape[1], b.shape[1]) + 12)
    one = np.zeros(size, bool)
    one[6:6 + a.shape[0], 6:6 + a.shape[1]] = a
    of_both = np.count_nonzero(a) + np.count_nonzero(b)
    for dy in range(-4, 5):
        for dx in range(-5, 6):
            shared = np.count_nonzero(one[6 + dy:6 + dy + b.shape[0], 6 + dx:6 + dx + b.shape[1]] & b)
            score = shared / (of_both - shared)
            if score > best[0]:
                best = (float(score), dx, dy)
    return best


def anchors_of(pictures, rom):
    """Which frames of a row are the GBA's, and so where they go. With none that is, the one most like one of them."""
    found, near = {}, (0.0, 0, (0, 0))
    sizes = {number: np.count_nonzero(image) for number, (_, _, image) in rom.items()}
    for i, picture in enumerate(pictures):
        size = np.count_nonzero(picture)
        for number, (left, top, image) in rom.items():
            # Two shapes are never more alike than their sizes are, and most of them are told apart by that.
            if min(size, sizes[number]) <= min(near[0], 0.96) * max(size, sizes[number]):
                continue
            score, dx, dy = alike(image != 0, picture != 0)
            if score > near[0]:
                near = (score, i, (left + dx, top + dy))
            if score >= 0.97 and score > found.get(i, (0.0,))[0]:
                found[i] = (score, (left + dx, top + dy), number)
    if found:
        return {i: place for i, (_, place, _) in found.items()}, {i: (round(s, 2), f"{n:X}") for i, (s, _, n) in found.items()}
    return {near[1]: near[2]}, {near[1]: (round(near[0], 2), "near")}


def place_row(cels, name, boxes, pictures, rom):
    """Where each frame of a row goes: those that are the GBA's by that, and each other by its likeness sideways to the one next to it, and by the ground
    of those around it."""
    places, which = anchors_of(pictures, rom)
    if "--anchors" in sys.argv:
        print(name, which)
    grounds = {i: boxes[i][1] - place[1] for i, place in places.items()}
    lefts = {i: place[0] for i, place in places.items()}
    while len(lefts) < len(boxes):
        i = min((i for i in range(len(boxes)) if i not in lefts and (i - 1 in lefts or i + 1 in lefts)), key=lambda i: min(abs(i - k) for k in places))
        near = i - 1 if i - 1 in lefts else i + 1
        lefts[i] = lefts[near] + sprite_art.best_row_dx(pictures[near], pictures[i], boxes[i][1] - boxes[near][1])
    for i, box in enumerate(boxes):
        around = [k for k in (max((k for k in grounds if k <= i), default=None), min((k for k in grounds if k >= i), default=None)) if k is not None]
        cels[name, i] = (lefts[i], box[1] - int(round(sum(grounds[k] for k in around) / len(around))), pictures[i])


def waits(number, table=ANIMATIONS):
    """What an animation of the GBA shows, as japanese.commands, with all the frames of each wait in order, the first in front: (palette's byte, frame,
    x, y)."""
    at = sprites.u32(table + number * 4)
    starts, found, loop, shown = [at], [], 0, []
    rom = sprites.ROM
    s16 = lambda p: int.from_bytes(rom[p:p + 2], "big", signed=True)
    for _ in range(400):
        p = at - sprites.BASE
        op = rom[p]
        if op == 1:
            shown.append((rom[p + 1], s16(p + 2), s16(p + 4), s16(p + 6)))
            at += 8
        elif op == 0:
            found.append((starts, shown, rom[p + 1]))
            at += 2
            starts, shown = [at], []
        elif op == 2:
            loop = len(found)
            at += 2
        elif op == 3:
            found[loop][0].extend(starts)
            return found
        elif op == 4:
            return found
        else:
            # A sound or a box has a byte after it, and what sets a word of the game's the word's number and 1, 2 or 4 more.
            # A call, 0A, has none but for the one of what Rumi weighs, and a soldier's shots and grenades, 3 to 5, with their place, x and y, and one word more.
            at += {0x2E: 3, 0x02: 4, 0x03: 8, 0x04: 8, 0x05: 8}.get(rom[p + 1], 2) if op == 0x0A else {0x0B: 3, 0x0C: 4, 0x0D: 6}.get(op, 2)
            starts.append(at)
    return found


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("natives: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == CELL_BACK).all(axis=2)
    codes = codes_of(image, art)
    rom = {n: rom_frame(n) for n in range(FRAME_COUNT) if n not in WEAPONS}
    cels = {}
    soldier_deaths.JOIN_GAP = 0  # Frames are a column apart in places.
    for name, (top, bottom, x0, x1) in ROWS.items():
        here = np.zeros_like(art)
        here[:, x0:x1] = art[:, x0:x1]
        boxes = soldier_deaths.pieces_of(here, top, bottom)
        if len(boxes) != COUNTS[name]:
            print(f"natives: {name} has {len(boxes)} frames and not {COUNTS[name]}")
            return
        pictures = [codes[b:d, a:c] for a, b, c, d in boxes]
        if name in ("burn", "burnfall"):
            # The first one with its body's middle, the fire left out, on the native's place, the rest where they look most like the one before, and the
            # row's bottom on the ground. By each one's own middle they shook, as the fire hides now one side and now the other.
            for i, (a, b, c, d) in enumerate(boxes):
                if i == 0:
                    left = -int(round(float(np.median(np.nonzero(((pictures[0] & 0xC000) == 0x4000) | japanese.dull(image[b:d, a:c], art[b:d, a:c]))[1]))))
                else:
                    left += sprite_art.best_row_dx(pictures[i - 1], pictures[i], b - boxes[i - 1][1])
                cels[name, i] = (left, b - bottom, pictures[i])
            continue
        place_row(cels, name, boxes, pictures, rom)
    top, bottom, first, apart, width, count = BURST
    fall = cels["fall", 0]
    for i in range(count):
        a = first + i * apart
        ys, xs = np.nonzero(art[top:bottom, a:a + width])
        picture = codes[top + ys.min():top + ys.max() + 1, a + xs.min():a + xs.max() + 1]
        # The cells share one place: the middle of the first one's body on that of the one that falls.
        if i == 0:
            middle = float(np.median(np.nonzero((codes[top:bottom, a:a + width] & 0xC000) == 0x4000)[1])) - (fall[0] + float(np.median(np.nonzero(fall[2])[1])))
        cels["burst", i] = (int(xs.min()) - int(round(middle)), int(ys.min()) - (bottom - top), picture)

    used, index, slots = [], {}, {}

    def cel(key, parts):
        if key not in index:
            index[key] = len(used)
            used.append(japanese.together(*parts) if len(parts) > 1 else parts[0])
        return index[key]

    for number, frames in ANIMATIONS_OF.items():
        shown = waits(number)
        if not isinstance(frames[0], list):
            total = sum(length for _, _, length in shown)
            passed, lists = 0, []
            for _, _, length in shown:
                lists.append([frames[min((passed + k) * len(frames) // total, len(frames) - 1)] for k in range(length)])
                passed += length
        else:
            lists = frames
        if len(lists) != len(shown):
            print(f"natives: animation {number:X} shows {len(shown)} frames, and has {len(lists)} lists")
            continue
        for k, ((places, drawn, length), keys) in enumerate(zip(shown, lists)):
            made = []
            for j, key in enumerate(keys):
                parts = []
                for kind, frame, x, y in drawn:
                    if frame not in WEAPONS:
                        parts.append(cels[key])
                        continue
                    if key in (("axe", 1), ("axe", 13)):
                        frame = AXE_UP_AHEAD
                    left, top, picture = rom_frame(frame, None if kind == 4 else TORCH_PALETTE)
                    if number == 7 and j == 1:
                        # Between two frames of the GBA, half the way to the next one's.
                        _, other, ox, oy = next(d for d in shown[(k + 1) % len(shown)][1] if d[1] in WEAPONS)
                        next_left, next_top, _ = rom_frame(other)
                        left, top = (left + next_left + ox - x) // 2, (top + next_top + oy - y) // 2
                    if key == ("idle_axe", 3):
                        top += 1 + cels[key][1] - cels["idle_axe", 2][1]
                    parts.append((left + x, top + y, picture))
                made.append(cel((key, tuple(drawn) if len(drawn) > 1 else None, number == 7 and j), parts))
            for at in places:
                slots[at] = (length, made)
    sets = {name: [cel((key, None, False), [cels[key]]) for key in keys] for name, keys in SETS.items()}
    japanese.write(TARGET, used, slots, sets)
    print(f"natives: {len(used)} frames, {len(slots)} places in the game's animations, " + ", ".join(f"{n} {len(k)}" for n, k in sets.items()))
    if "--preview" in sys.argv:
        colors = sprite_art.palette_with_changes(PALETTE)
        rows = dict(cels)
        for number in ANIMATIONS_OF:
            i = 0
            for places, _, _ in waits(number):
                last = None
                for c in slots[places[0]][1]:
                    if c != last:
                        rows[f"anim {number:X}", i] = used[c]
                        i += 1
                    last = c
        painted = {}
        for key, (left, top, picture) in rows.items():
            picture = picture.copy()
            for entry in range(1, 16):
                picture[picture == (0x4000 | entry)] = sprite_art.color_code(tuple(int(v) for v in colors[entry][:3]))
            painted[key] = (left, top, picture)
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], painted)


if __name__ == "__main__":
    main()
