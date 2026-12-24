"""A sheet that has all the frames of the GBA's, and more between them, for tools/prisoners.py and tools/allen.py: the file that msa::load_sheet reads.

A row of the sheet is its top and bottom and where each picture starts, with the end of the last one, and whether it looks the other way than the
GBA's. Which pictures are frames of the GBA is told by hand, FRAMES, and checked here by their silhouettes, which also gives the place of each from the
actor's. The pictures between those go where they look most like the ones at their sides, and on the ground of their row.
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese
import natives
import sprite_art


def r(name, first, last):
    """Pictures first to last of a row, either way."""
    return japanese.r(name, first, last)


def shape_place(rom, picture, reach=6):
    """How much a picture is a frame of the GBA, by their silhouettes, and its left and top then."""
    left, top, image = rom
    a, b = image != 0, picture != 0
    of_both = np.count_nonzero(a) + np.count_nonzero(b)
    best = (-1.0, 0, 0)
    # The corners that go together: any two of the four, as loose pixels move one of them.
    for base_y in {0, a.shape[0] - b.shape[0]}:
        for base_x in {0, a.shape[1] - b.shape[1]}:
            for dy in range(base_y - reach, base_y + reach + 1):
                for dx in range(base_x - reach, base_x + reach + 1):
                    y0, x0, y1, x1 = max(dy, 0), max(dx, 0), min(dy + b.shape[0], a.shape[0]), min(dx + b.shape[1], a.shape[1])
                    if y1 <= y0 or x1 <= x0:
                        continue
                    both = np.count_nonzero(a[y0:y1, x0:x1] & b[y0 - dy:y1 - dy, x0 - dx:x1 - dx])
                    score = both / (of_both - both)
                    if score > best[0]:
                        best = (float(score), dx, dy)
    return best[0], left + best[1], top + best[2]


def entry_place(rom, picture, reach=8, left_out=()):
    """As shape_place, by the pixels that are of the same entry of the palette, for pictures with their pixels kept so, less the entries left out."""
    left, top, image = rom
    known = (picture & 0xC000) == 0x4000
    entries = np.where(known & ~np.isin(picture & 15, left_out), picture & 15, 0)
    a = np.where(np.isin(image & 15, left_out), 0, image & 15)
    filled, most = a != 0, max(1, min(np.count_nonzero(a), np.count_nonzero(entries)))
    best = (-1.0, 0, 0)
    for base_y in {0, a.shape[0] - entries.shape[0]}:
        for base_x in {0, a.shape[1] - entries.shape[1]}:
            for dy in range(base_y - reach, base_y + reach + 1):
                for dx in range(base_x - reach, base_x + reach + 1):
                    y0, x0, y1, x1 = max(dy, 0), max(dx, 0), min(dy + entries.shape[0], a.shape[0]), min(dx + entries.shape[1], a.shape[1])
                    if y1 <= y0 or x1 <= x0:
                        continue
                    score = np.count_nonzero((a[y0:y1, x0:x1] == entries[y0 - dy:y1 - dy, x0 - dx:x1 - dx]) & filled[y0:y1, x0:x1]) / most
                    if score > best[0]:
                        best = (float(score), dx, dy)
    return best[0], left + best[1], top + best[2]


class Cut:
    def __init__(self, sheet, back, rows, frames, table, erased=(), given=None, shades=None, place=shape_place, measured=None):
        """back is a color, or a list of them. given: left and top of pictures that no frame of the GBA is, by row and number. shades: the colors of the
        entries of the actor's palette, from 1 on, to keep its pixels as those, or a list of them for one. place: how the place of a frame of the GBA is found.
        measured: as given, for pictures seen in the arcade itself, which go there also if the GBA has them somewhere else."""
        image = np.array(Image.open(sheet).convert("RGBA"))
        art = image[:, :, 3] >= 128
        packed = image[:, :, 0].astype(np.uint32) << 16 | image[:, :, 1].astype(np.uint32) << 8 | image[:, :, 2]

        def of_color(color):
            return packed == (int(color[0]) << 16 | int(color[1]) << 8 | int(color[2]))

        for color in [] if back is None else back if isinstance(back, list) else [back]:
            art &= ~of_color(color)
        for x0, y0, x1, y1 in erased:
            art[y0:y1, x0:x1] = False
        codes = japanese.codes_of(image, art)
        for entry, shade in enumerate(shades or [], 1):
            for color in shade if isinstance(shade, list) else [shade]:
                codes[art & of_color(color)] = 0x4000 | entry
        self.cels, self.scores, self.moves, self.rows = {}, {}, {}, rows
        for name, (top, bottom, starts, mirrored) in rows.items():
            pictures, tops = [], []
            for a, b in zip(starts, starts[1:]):
                ys, xs = np.nonzero(codes[top:bottom, a:b])
                picture = codes[top + ys.min():top + ys.max() + 1, a + xs.min():a + xs.max() + 1]
                pictures.append(picture[:, ::-1] if mirrored else picture)
                tops.append(top + int(ys.min()))
            places = {}
            for number, (row, i) in frames.items():
                if row != name:
                    continue
                score, left, y = place(natives.rom_frame(number, table=table), pictures[i])
                self.scores[number] = score
                if i not in places:
                    places[i] = (left, y)
                # The same picture for two frames of the GBA, one of them moved.
                self.moves[number] = (left - places[i][0], y - places[i][1])
            places.update({i: place for (row, i), place in (given or {}).items() if row == name and i not in places})
            places.update({i: place for (row, i), place in (measured or {}).items() if row == name})
            if not places:
                places = {0: (-(pictures[0].shape[1] // 2), tops[0] - bottom)}
            grounds = {i: tops[i] - y for i, (_, y) in places.items()}
            done = {i: left for i, (left, _) in places.items()}
            for i in sorted((i for i in range(len(pictures)) if i not in places), key=lambda i: min(abs(i - k) for k in places)):
                sides = [k for k in (i - 1, i + 1) if k in done] or [min(done, key=lambda k: abs(k - i))]
                found = [done[k] + sprite_art.best_row_dx(pictures[k], pictures[i], tops[i] - tops[k]) for k in sides]
                done[i] = int(round(sum(found) / len(found)))
            for i, picture in enumerate(pictures):
                near = [k for k in (max((k for k in grounds if k <= i), default=None), min((k for k in grounds if k >= i), default=None)) if k is not None]
                self.cels[name, i] = (done[i], tops[i] - int(round(sum(grounds[k] for k in near) / len(near))), picture)

    def write(self, target, animations, table, frames, sets, tag):
        """The slots of each animation: a list for each wait, or one list spread over all of them, and without either the frames alone."""
        used, index, slots = [], {}, {}

        def cel(key, move=(0, 0)):
            if (key, move) not in index:
                index[key, move] = len(used)
                left, top, picture = self.cels[key]
                used.append((left + move[0], top + move[1], picture))
            return index[key, move]

        self.shown = {}
        for number, lists in animations.items():
            shown = natives.waits(number, table)
            if lists is None:
                lists = [[frames[drawn[-1][1]]] if drawn and drawn[-1][1] in frames else [] for _, drawn, _ in shown]
            elif not isinstance(lists[0], list):
                total, passed, spread = sum(length for _, _, length in shown), 0, []
                for _, _, length in shown:
                    spread.append([lists[min((passed + k) * len(lists) // total, len(lists) - 1)] for k in range(length)])
                    passed += length
                lists = spread
            if len(lists) != len(shown):
                raise SystemExit(f"{tag}: animation {number:X} shows {len(shown)} frames, and has {len(lists)} lists")
            self.shown[number] = []
            for (places, drawn, length), keys in zip(shown, lists):
                if not keys:
                    continue
                move = self.moves.get(drawn[-1][1], (0, 0)) if drawn else (0, 0)
                made = [cel(key, move) for key in keys]
                self.shown[number] += [(made[k * len(made) // length], drawn[-1][2:]) for k in range(0, length, 2)]
                for at in places:
                    slots[at] = (length, made)
        made = {name: [cel(key) for key in keys] for name, keys in sets.items()}
        japanese.write(target, used, slots, made)
        self.used = used
        poor = {f"{n:X}": round(s, 2) for n, s in self.scores.items() if s < 0.9}
        print(f"{tag}: {len(used)} pictures, {len(slots)} places in the game's animations" + (f", less alike {poor}" if poor else ""))

    colors = None  # For the previews of a sheet kept as entries, the colors of those.

    def color(self, c):
        return self.colors[c & 15] if (c & 0xC000) == 0x4000 else [(c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3]

    def strips(self, out, numbers=None, box=(-50, -62, 50, 14)):
        """Every animation in a row, a picture for each one it goes through."""
        numbers = numbers or [n for n in self.shown if self.shown[n]]
        w, h = box[2] - box[0], box[3] - box[1]
        sheet = np.zeros((h * len(numbers), w * 18, 3), np.uint8)
        sheet[:] = (60, 80, 160)
        for row, number in enumerate(numbers):
            steps = [s for i, s in enumerate(self.shown[number]) if i == 0 or s != self.shown[number][i - 1]][:18]
            for k, (which, (mx, my)) in enumerate(steps):
                left, top, picture = self.used[which]
                ox, oy = k * w - box[0], row * h - box[1]
                sheet[oy, k * w:k * w + w] = (0, 150, 0)
                sheet[oy - 40:oy, ox] = (0, 110, 0)
                for y, x in zip(*np.nonzero(picture)):
                    py, px, c = oy + top - my + y, ox + left + mx + x, int(picture[y, x])
                    if 0 <= py < sheet.shape[0] and 0 <= px < sheet.shape[1]:
                        sheet[py, px] = self.color(c)
        Image.fromarray(sheet).save(out)
        print("rows:", " ".join(f"{n:X}" for n in numbers))

    def animated(self, out, box=(-70, -70, 70, 30), columns=8, zoom=2, numbers=None, back=(60, 80, 160)):
        """Every animation as it plays, a step a picture, in one GIF."""
        numbers = numbers or [n for n in self.shown if self.shown[n]]
        w, h = box[2] - box[0], box[3] - box[1]
        pictures = []
        for step in range(48):
            sheet = np.zeros((h * -(-len(numbers) // columns), w * columns, 3), np.uint8)
            sheet[:] = back
            for place, number in enumerate(numbers):
                steps = self.shown[number]
                which, (mx, my) = steps[step % len(steps)]
                left, top, picture = self.used[which]
                ox, oy = place % columns * w - box[0], place // columns * h - box[1]
                sheet[oy, ox - 20:ox + 20] = (0, 150, 0)
                for y, x in zip(*np.nonzero(picture)):
                    py, px, c = oy + top - my + y, ox + left + mx + x, int(picture[y, x])
                    if oy + box[1] <= py < oy + box[3] and ox + box[0] <= px < ox + box[2]:
                        sheet[py, px] = self.color(c)
            pictures.append(Image.fromarray(sheet).resize((sheet.shape[1] * zoom, sheet.shape[0] * zoom), 0))
        pictures[0].save(out, save_all=True, append_images=pictures[1:], duration=67, loop=0)
        print("animations, in rows of", columns, ":", " ".join(f"{n:X}" for n in numbers))


def ready(sheet, target, tool, tag):
    """If there is something to do: the sheet is there, and what was written is older than it or its tools. With no sheet what was written goes."""
    if not os.path.exists(sheet):
        if os.path.exists(target):
            os.remove(target)
        print(f"{tag}: no sheet, nothing written")
        return False
    if len(sys.argv) > 1 or not os.path.exists(target):
        return True
    here = os.path.dirname(os.path.abspath(__file__))
    return max(os.path.getmtime(p) for p in (sheet, tool, *(os.path.join(here, n) for n in ("by_shape.py", "japanese.py", "natives.py", "sprite_art.py")))) > os.path.getmtime(target)
