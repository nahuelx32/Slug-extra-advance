#!/usr/bin/env python3
"""Take the colors of the levels' palettes from rips of the same levels with other colors, as those of the game's beta, and write them as lines of palettes.txt.

Usage: python -I tools/palettes_from_rips.py RIP.png [RIP.png ...] [--levels 26-101] [--check OUTDIR] [--out FILE]

A rip is a sheet with rooms of the game on a flat background, in any order and place, with the same drawing as the game's and other colors. Nothing says which
room is which level, so each layer of each level is looked for in each rip by its drawing alone: where a pixel's color differs from its neighbor's, which does
not depend on the palette. A correlation gives the places where those edges agree best (PLACES of them in each rip), which are only candidates: a wall with a
texture agrees well with any other part of it, and a beta has rooms drawn another way.

What says a place is the layer's is its colors. Each pixel of the layer has a palette and an entry in the game, and a color in the rip. In a tile of 8 by 8
that is the same drawing, each entry has one color and each color one entry. The place with most tiles like that, of those with 3 entries or more, is taken,
if they are enough (FIT, TILES), and only those tiles vote, so that what the rip has drawn another way gives nothing. Votes of all the levels go together by
the palette's place in the ROM, as levels share palettes, and an entry takes the color with most votes if it is clear enough (SHARE, VOTES).

Entries that get no color like that, as those of a room the rip has laid out another way, get a second try, with no places: each cell of 16 by 16 of the
levels, whole and with CELL_ENTRIES entries or more, is looked for anywhere in the rips by where its pixels differ from their neighbors, and votes where its
entries go one to one with the colors there. A cell that the levels draw with more than one palette is left out, as nothing would say which one a place has.

What the levels draw with and is still left has no color of its own in the rips. If the game has that same color in another palette of those levels, and that
one got a color, it takes it: the wall behind an object has the object's palette, and has to look as the wall next to it. Or with some votes it takes the
color with most. Or the game's color moves as the GUESS_FROM nearest colors of the same levels moved, of those that got theirs from the rips, if one is near
enough (GUESS_NEAR). Those three go in lines of their own, which say so, to look at or take out. The rest stays as the game has it, and is listed.

The lines end in a mark, and those are taken away the next time. Lines from tools/palettes_from_art.py and by hand stay, and go after these, so they win.
With --check, a picture of each layer as it was, as the game will show it, and the rip's place it was matched to, one under the other. With --out, the lines go to another file, to try.
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import levels
import palettes_from_art

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TARGET = os.path.join(ROOT, "palettes.txt")
MARK = "# from a rip"
PLACES = 32    # Candidates in each rip, by their edges.
APART = 8      # Two candidates are at least this far from each other.
OVERLAP = 0.3  # How much of the layer's edges the rip has to have at a candidate.
FIT = 0.2      # Of a layer's tiles with 3 entries or more that the rip has, how many must go one to one with its colors.
TILES = 16     # And the least of them.
SHARE = 0.75   # Of an entry's votes, how many its color needs.
VOTES = 24     # And the least votes: pixels in tiles that fit.
COVER = 0.05   # And of the pixels the entry has in the layers found, where the rip has something. A wall the rip has drawn another way fits by chance in a
               # few pixels of many rooms, next to things that are the same in both, and those few would be all its votes.
STEP = 256
CELL = 16
CELL_ENTRIES = 4
GUESS_FROM = 2  # For an entry that is not in the rips: how many of the nearest colors it moves as,
GUESS_NEAR = 48  # and how near the nearest has to be: the sum of the squares of the differences in red, green and blue, of 31 each.
NONE = 0xFFFFFFFF


def smooth(n):
    """The next number with no factors but 2, 3 and 5."""
    while True:
        m = n
        for factor in (2, 3, 5):
            while m % factor == 0:
                m //= factor
        if m == 1:
            return n
        n += 1


def edges(same):
    """Where a pixel differs from the one to its right or the one below, from a picture of whole numbers that are equal where the color is."""
    out = np.zeros(same.shape, dtype=bool)
    out[:, :-1] |= same[:, :-1] != same[:, 1:]
    out[:-1, :] |= same[:-1, :] != same[1:, :]
    return out


class Rip:
    def __init__(self, path):
        self.name = os.path.basename(path)
        pixels = np.array(Image.open(path).convert("RGB")).astype(np.uint32)
        self.codes = pixels[:, :, 0] << 16 | pixels[:, :, 1] << 8 | pixels[:, :, 2]
        self.fives = (pixels[:, :, 0] >> 3) | (pixels[:, :, 1] >> 3) << 5 | (pixels[:, :, 2] >> 3) << 10
        values, counts = np.unique(self.codes, return_counts=True)
        self.back = values[counts.argmax()]
        self.valid = self.codes != self.back
        self.edges = edges(self.codes) & self.valid
        self.height, self.width = self.codes.shape
        self.transforms = {}

    def transform(self, shape, what):
        key = (shape, what)
        if key not in self.transforms:
            source = self.edges if what == "edges" else self.valid
            self.transforms[key] = np.fft.rfft2(source.astype(np.float32), shape)
        return self.transforms[key]

    def window(self, row, column, height, width):
        """The rip's colors under a picture with its corner there, with NONE where the rip has nothing or ends."""
        out = np.full((height, width), NONE, dtype=np.uint32)
        top, left = max(0, row), max(0, column)
        bottom, right = min(self.height, row + height), min(self.width, column + width)
        if bottom > top and right > left:
            part = self.fives[top:bottom, left:right].copy()
            part[~self.valid[top:bottom, left:right]] = NONE
            out[top - row:bottom - row, left - column:right - column] = part
        return out


def correlate(rip, what, picture, shape):
    """For each place of the picture's corner in the rip, from -its size + 1 on, the sum of the rip's values under the picture's."""
    flipped = np.fft.rfft2(picture[::-1, ::-1].astype(np.float32), shape)
    return np.fft.irfft2(rip.transform(shape, what) * flipped, shape)


def candidates(rip, layer_edges, layer_mask):
    """The places of a rip where a layer's edges agree best: how well (0 to 1), and the row and column of the layer's corner in the rip."""
    height, width = layer_edges.shape
    # Sizes go up in steps, so that the rip's transforms, which are most of the work, serve many layers, and to numbers that are fast to transform.
    shape = (smooth(rip.height + height + (-height) % STEP), smooth(rip.width + width + (-width) % STEP))
    both = correlate(rip, "edges", layer_edges, shape)
    layer_seen = correlate(rip, "valid", layer_edges, shape)   # The layer's edges where the rip has something.
    rip_seen = correlate(rip, "edges", layer_mask, shape)       # The rip's edges where the layer has something.
    score = 2.0 * both / np.maximum(layer_seen + rip_seen, 1.0)
    score[layer_seen < OVERLAP * float(layer_edges.sum())] = 0.0
    score = score[:rip.height + height - 1, :rip.width + width - 1]
    found = []
    for _ in range(PLACES):
        at = np.unravel_index(score.argmax(), score.shape)
        if score[at] <= 0.0:
            break
        found.append((float(score[at]), int(at[0]) - (height - 1), int(at[1]) - (width - 1)))
        score[max(0, at[0] - APART):at[0] + APART + 1, max(0, at[1] - APART):at[1] + APART + 1] = 0.0
    return found


def layer_of(level, index):
    """A layer's picture, cut to its art by whole tiles: numbers equal where the color is, where it has art, and each pixel's palette and entry."""
    record = levels.layer_records(level)[index]
    vram, palette, _, _ = levels.video_memory(level)
    original, _ = levels.draw_layer(level, record, vram, palette)
    if original is None:
        return None
    pixels = np.array(original)
    entries = palettes_from_art.layer_entries(record, vram, original.size, levels.side_margin(record))
    entries[pixels[:, :, 3] == 0] = 0
    mask = entries > 0
    rows, columns = np.where(mask.any(axis=1))[0], np.where(mask.any(axis=0))[0]
    if len(rows) == 0:
        return None
    # Tiles start at multiples of 8 in the picture, and so they do in the cut.
    box = (rows[0] // 8 * 8, (rows[-1] // 8 + 1) * 8, columns[0] // 8 * 8, (columns[-1] // 8 + 1) * 8)
    colors = palettes_from_art.fives(pixels).astype(np.int64)
    colors[~mask] = -1
    cut = lambda a: a[box[0]:box[1], box[2]:box[3]]
    return {"level": level, "index": index, "record": record, "vram": vram, "palette": palette, "box": box,
            "colors": cut(colors), "mask": cut(mask), "entries": cut(entries).astype(np.uint32)}


def by_tiles(picture):
    """A picture as its tiles of 8 by 8, each one a row of 64."""
    height, width = picture.shape
    return picture.reshape(height // 8, 8, width // 8, 8).swapaxes(1, 2).reshape(-1, 64)


def different(values):
    """How many different values each row has."""
    ordered = np.sort(values, axis=1)
    return (ordered[:, 1:] != ordered[:, :-1]).sum(axis=1) + 1


def fit(rip, layer, row, column):
    """A layer at a place of a rip: its tiles of 3 entries or more that the rip has, how many of them go one to one with the rip's colors, the votes of the
    tiles that do, as pairs of 16 times the palette plus the entry, and the color, with how many pixels each, and how many pixels each entry has in tiles
    of 2 entries or more. A tile of one entry fits any flat place, so it only votes next to a tile of more that fits: the inside of a shape that the rip
    does not have would take the color of whatever flat thing is there."""
    height, width = layer["entries"].shape
    colors = by_tiles(rip.window(row, column, height, width))
    entries = by_tiles(layer["entries"])
    there = (entries > 0) & (colors != NONE)
    # What is not there is one more value in each, the same for all three counts.
    entries = np.where(there, entries, NONE)
    colors = np.where(there, colors, NONE)
    pairs = np.where(there, entries << 16 | (colors & 0xFFFF), NONE)
    count = different(entries) - (~there).any(axis=1)
    all_three = different(entries)
    same = (different(pairs) == all_three) & (different(colors) == all_three) & there.any(axis=1)
    rich = (count >= 3) & (there.sum(axis=1) >= 32)
    several = same & (count >= 2)
    grid = np.pad(several.reshape(height // 8, width // 8), 1)
    beside = np.zeros((height // 8, width // 8), dtype=bool)
    for dy in range(3):
        for dx in range(3):
            beside |= grid[dy:dy + height // 8, dx:dx + width // 8]
    voting = pairs[several | (same & beside.reshape(-1))]
    found, counts = np.unique(voting[voting != NONE], return_counts=True)
    return int(rich.sum()), int((rich & same).sum()), found, counts, np.unique(entries[there & (count >= 2)[:, None]], return_counts=True)


def cell_numbers(same, weights):
    """For each place of a cell's corner in a picture of numbers that are equal where the color is: a number from where the cell's pixels differ from the one
    to their right and the one below, inside it. Cells with the same drawing have the same number, whatever their colors."""
    height, width = same.shape
    right = np.zeros((height, width), dtype=np.uint64)
    down = np.zeros((height, width), dtype=np.uint64)
    right[:, :-1] = same[:, :-1] != same[:, 1:]
    down[:-1, :] = same[:-1, :] != same[1:, :]
    rows, columns = height - CELL + 1, width - CELL + 1
    out = np.zeros((rows, columns), dtype=np.uint64)
    for i in range(CELL):
        for j in range(CELL):
            if j < CELL - 1:
                out += right[i:i + rows, j:j + columns] * weights[0, i, j]
            if i < CELL - 1:
                out += down[i:i + rows, j:j + columns] * weights[1, i, j]
    return out


def cells_of(layer, weights, known):
    """Adds a layer's whole cells with enough entries to known: by their number, the palette's place in the ROM and their entries, or None if two differ."""
    entries = layer["entries"]
    if entries.shape[0] < CELL or entries.shape[1] < CELL:
        return
    numbers = cell_numbers(entries, weights)
    where = levels.level_palettes(layer["level"])
    for y in range((-layer["box"][0]) % CELL, entries.shape[0] - CELL + 1, CELL):
        for x in range((-layer["box"][2]) % CELL, entries.shape[1] - CELL + 1, CELL):
            cell = entries[y:y + CELL, x:x + CELL]
            if cell.min() == 0 or len(np.unique(cell)) < CELL_ENTRIES:
                continue
            place = where.get(int(cell[0, 0]) >> 4)
            if place is None:
                continue
            number = int(numbers[y, x])
            mine = (place, (cell & 15).astype(np.uint8).tobytes())
            known[number] = mine if known.get(number, mine) == mine else None


def cell_votes(rip, weights, known, votes):
    """Adds the votes of the known cells wherever the rip has their drawing, and says how many places voted."""
    numbers = cell_numbers(rip.codes, weights)
    wanted = np.array([number for number, cell in known.items() if cell is not None], dtype=np.uint64)
    rows, columns = np.nonzero(np.isin(numbers, wanted))
    found = numbers[rows, columns]
    if len(found) == 0:
        return 0
    order = np.argsort(found, kind="stable")
    rows, columns, found = rows[order], columns[order], found[order]
    starts = np.flatnonzero(np.r_[True, found[1:] != found[:-1]])
    ends = np.r_[starts[1:], len(found)]
    inside = np.arange(CELL)
    places = 0
    for start, end in zip(starts.tolist(), ends.tolist()):
        place, data = known[int(found[start])]
        cell = np.frombuffer(data, dtype=np.uint8).astype(np.uint32)
        ys = rows[start:end, None, None] + inside[None, :, None]
        xs = columns[start:end, None, None] + inside[None, None, :]
        colors = rip.fives[ys, xs].reshape(end - start, -1)
        whole = rip.valid[ys, xs].reshape(end - start, -1).all(axis=1)
        count = len(np.unique(cell))
        fits = whole & (different(colors) == count) & (different(cell[None, :] << 16 | colors) == count)
        places += int(fits.sum())
        for entry in np.unique(cell).tolist():
            at = np.flatnonzero(cell == entry)
            values, counts = np.unique(colors[fits, at[0]], return_counts=True)
            mine = votes.setdefault((place, entry), {})
            for value, n in zip(values.tolist(), counts.tolist()):
                mine[value] = mine.get(value, 0) + n * len(at)
    return places


def clear(place, seen=0):
    """The color an entry's votes give it, or None if they are too few or too divided."""
    if not place:
        return None
    color = max(place, key=place.get)
    return color if place[color] >= VOTES and place[color] >= SHARE * sum(place.values()) and place[color] >= COVER * seen else None


def main():
    arguments = sys.argv[1:]
    wanted = range(102)
    check = None
    target = TARGET
    paths = []
    while arguments:
        word = arguments.pop(0)
        if word == "--levels":
            first, _, last = arguments.pop(0).partition("-")
            wanted = range(int(first), int(last or first) + 1)
        elif word == "--check":
            check = arguments.pop(0)
        elif word == "--out":
            target = arguments.pop(0)
        else:
            paths.append(word)
    rips = [Rip(path) for path in paths]
    votes = {}
    seen = {}
    found = []
    missing = []
    for level in wanted:
        for index in range(len(levels.layer_records(level))):
            layer = layer_of(level, index)
            if layer is None:
                continue
            layer_edges = edges(layer["colors"]) & layer["mask"]
            if layer_edges.sum() < 64:
                continue
            best = None
            for rip in rips:
                for score, row, column in candidates(rip, layer_edges, layer["mask"]):
                    rich, fitting, pairs, counts, there = fit(rip, layer, row, column)
                    if best is None or fitting > best[0]:
                        best = (fitting, rich, score, rip, row, column, pairs, counts, there)
            fitting, rich, score, rip, row, column, pairs, counts, there = best
            if fitting < TILES or fitting < FIT * rich:
                print(f"level {level} layer {index}: not found (best: {fitting} of {rich} tiles fit in {rip.name}, edges {score:.2f})", flush=True)
                missing.append((level, index))
                continue
            where = levels.level_palettes(level)
            for pair, count in zip(pairs.tolist(), counts.tolist()):
                place = where.get(pair >> 20)
                if place is not None:
                    entry = votes.setdefault((place, (pair >> 16) & 15), {})
                    entry[pair & 0xFFFF] = entry.get(pair & 0xFFFF, 0) + count
            for value, count in zip(there[0].tolist(), there[1].tolist()):
                place = where.get(value >> 4)
                if place is not None:
                    seen[(place, value & 15)] = seen.get((place, value & 15), 0) + count
            print(f"level {level} layer {index}: {rip.name} at {column},{row}, {fitting} of {rich} tiles fit ({100 * fitting // max(rich, 1)}%), edges {score:.2f}", flush=True)
            found.append((layer, rip, row, column))

    users = {}
    for level in range(102):
        for slot, where in levels.level_palettes(level).items():
            users.setdefault(where, []).append((level, slot))
    chosen = {key: color for key, color in ((key, clear(place, seen.get(key, 0))) for key, place in votes.items()) if color is not None}
    by_place = len(chosen)

    # The second try, for what has no color yet.
    weights = np.random.default_rng(1).integers(1, 1 << 62, size=(2, CELL, CELL), dtype=np.uint64)
    known = {}
    for level in wanted:
        for index in range(len(levels.layer_records(level))):
            layer = layer_of(level, index)
            if layer is not None:
                cells_of(layer, weights, known)
    cells = {}
    for rip in rips:
        places = cell_votes(rip, weights, known, cells)
        print(f"{rip.name}: {places} places have the drawing and the colors of a cell", flush=True)
    agree = sum(1 for key, color in chosen.items() if key in cells and clear(cells[key]) == color)
    differ = [key for key, color in chosen.items() if key in cells and clear(cells[key]) not in (None, color)]
    print(f"of the entries with a color by a layer's place, the cells give the same to {agree} and another to {len(differ)}")
    for key, place in cells.items():
        if key in chosen:
            continue
        mine = votes.setdefault(key, {})
        for color, count in place.items():
            mine[color] = mine.get(color, 0) + count
    for key, place in votes.items():
        if key not in chosen and clear(place, seen.get(key, 0)) is not None:
            chosen[key] = clear(place, seen.get(key, 0))

    # What the levels asked for draw with, by how many pixels.
    used = {}
    layers = []
    for level in wanted:
        where = levels.level_palettes(level)
        for index in range(len(levels.layer_records(level))):
            layer = layer_of(level, index)
            if layer is None:
                continue
            layers.append(layer)
            values, counts = np.unique(layer["entries"][layer["mask"]], return_counts=True)
            for value, count in zip(values.tolist(), counts.tolist()):
                if where.get(value >> 4) is not None:
                    key = (where[value >> 4], value & 15)
                    used[key] = used.get(key, 0) + count

    # The rest of what they draw with has no color of its own in the rips, as art that the rip has drawn another way. With some votes, the color
    # with most. With none, the game's color moved as the nearest colors of the same levels moved, of those that have a color from the rips.
    together = {}
    for level in wanted:
        places = set(levels.level_palettes(level).values())
        for where in places:
            together.setdefault(where, set()).update(places)
    same, weak, guessed = {}, {}, {}
    for key in sorted(used):
        if key in chosen:
            continue
        where, entry = key
        # The same color of the game in another palette of these levels, as the wall behind an object, which has the object's palette, and the wall next to it.
        twins = {}
        for (other, its), color in chosen.items():
            if other in together.get(where, ()) and levels.u16(other + its * 2) & 0x7FFF == levels.u16(where + entry * 2) & 0x7FFF:
                twins[color] = twins.get(color, 0) + used.get((other, its), 1)
        if twins:
            same[key] = max(twins, key=twins.get)
            continue
        if votes.get(key):
            weak[key] = max(votes[key], key=votes[key].get)
            continue
        mine = levels.rgb5(levels.u16(where + entry * 2))
        near = sorted((sum((a - b) ** 2 for a, b in zip(mine, levels.rgb5(levels.u16(other + its * 2)))), other, its)
                      for (other, its) in chosen if other in together.get(where, ()))[:GUESS_FROM]
        if not near or near[0][0] > GUESS_NEAR:
            continue
        weights = [1.0 / (1.0 + distance) for distance, _, _ in near]
        color = 0
        for channel in range(3):
            moved = sum(weight * (levels.rgb5(chosen[(other, its)])[channel] - levels.rgb5(levels.u16(other + its * 2))[channel])
                        for weight, (_, other, its) in zip(weights, near)) / sum(weights)
            color |= int(min(31, max(0, round(mine[channel] + moved)))) << (channel * 5)
        guessed[key] = color

    def line_of(where, colors, note):
        words = ["-"]
        for entry in range(1, 16):
            color = colors.get((where, entry))
            words.append("-" if color is None or color == levels.u16(where + entry * 2) & 0x7FFF else "%02X%02X%02X" % levels.rgb(color))
        if all(word == "-" for word in words):
            return []
        level, slot = users[where][0]
        others = " ".join(f"L{other}:{its}" for other, its in users[where][1:])
        return [f"L{level}:{slot} {' '.join(words)}  {MARK}{note}{', also ' + others if others else ''}\n"]

    lines = []
    for where in sorted({key[0] for key in list(chosen) + list(same) + list(weak) + list(guessed)}):
        lines += line_of(where, chosen, "")
        lines += line_of(where, same, ", not in it: as the same color of the game has in another palette")
        lines += line_of(where, weak, ", by few or divided votes")
        lines += line_of(where, guessed, ", not in it: moved as the colors nearest to them")

    kept = [line for line in open(TARGET) if MARK not in line] if os.path.exists(TARGET) else []
    # After the comments at the top and before everything else, so that what is painted or written by hand wins.
    head = 0
    while head < len(kept) and kept[head].startswith("#"):
        head += 1
    with open(target, "w") as f:
        f.writelines(kept[:head] + lines + kept[head:])

    pixels = sum(used.values())
    share = lambda keys: 100.0 * sum(used.get(key, 0) for key in keys) / max(pixels, 1)
    print(f"{len(found)} layers found, {len(missing)} not; {len({key[0] for key in used})} palettes, {len(used)} entries that these levels draw with")
    print(f"{len(chosen)} entries have a color from the rips ({by_place} by a layer's place, the rest by cells): {share(chosen):.1f}% of the levels' pixels")
    print(f"{len(same)} not in the rips, as the same color of the game has in another palette of these levels: {share(same):.1f}%")
    print(f"{len(weak)} by few or divided votes: {share(weak):.1f}%")
    for (where, entry), color in sorted(weak.items()):
        level, slot = users[where][0]
        print(f"  L{level}:{slot} entry {entry}: " + ", ".join("%02X%02X%02X x%d" % (*levels.rgb(c), n) for c, n in sorted(votes[(where, entry)].items(), key=lambda item: -item[1])[:3]))
    print(f"{len(guessed)} not in the rips, moved as the colors nearest to them: {share(guessed):.1f}%")
    by_palette = {}
    for (where, entry) in guessed:
        by_palette.setdefault(where, []).append(entry)
    for where, entries in sorted(by_palette.items()):
        level, slot = users[where][0]
        print(f"  L{level}:{slot} entries {' '.join(map(str, entries))} ({sum(used[(where, entry)] for entry in entries)} pixels)")
    left = [key for key in used if key not in chosen and key not in same and key not in weak and key not in guessed]
    if left:
        print(f"{len(left)} left as the game has them, with no color near to go by: {share(left):.1f}%")
        by_palette = {}
        for (where, entry) in left:
            by_palette.setdefault(where, []).append(entry)
        for where, entries in sorted(by_palette.items()):
            level, slot = users[where][0]
            print(f"  L{level}:{slot} entries {' '.join(map(str, sorted(entries)))} ({sum(used[(where, entry)] for entry in entries)} pixels)")

    if check:
        os.makedirs(check, exist_ok=True)
        colors = {**guessed, **weak, **same, **chosen}
        places = {(layer["level"], layer["index"]): (rip, row, column) for layer, rip, row, column in found}
        for layer in layers:
            level = layer["level"]
            result = list(layer["palette"])
            for slot, where in levels.level_palettes(level).items():
                for entry in range(1, 16):
                    if (where, entry) in colors:
                        result[slot * 16 + entry] = colors[(where, entry)]
            box = layer["box"]
            cut = lambda picture: picture.crop((box[2], box[0], box[3], box[1])).convert("RGB")
            shown, _ = levels.draw_layer(level, layer["record"], layer["vram"], result)
            before, _ = levels.draw_layer(level, layer["record"], layer["vram"], layer["palette"])
            height, width = layer["mask"].shape
            place = places.get((level, layer["index"]))
            sheet = Image.new("RGB", (width, height * (3 if place else 2) + 4), (255, 0, 255))
            sheet.paste(cut(before), (0, 0))
            sheet.paste(cut(shown), (0, height + 2))
            if place:
                rip, row, column = place
                top, left = max(0, row), max(0, column)
                pixels = np.zeros((height, width, 3), dtype=np.uint8)
                pixels[:, :] = (255, 0, 255)
                part = rip.codes[top:min(rip.height, row + height), left:min(rip.width, column + width)]
                y0, x0 = top - row, left - column
                pixels[y0:y0 + part.shape[0], x0:x0 + part.shape[1], 0] = part >> 16
                pixels[y0:y0 + part.shape[0], x0:x0 + part.shape[1], 1] = (part >> 8) & 255
                pixels[y0:y0 + part.shape[0], x0:x0 + part.shape[1], 2] = part & 255
                sheet.paste(Image.fromarray(pixels, "RGB"), (0, 2 * height + 4))
            sheet.save(os.path.join(check, f"level_{level:02d}_layer_{layer['index']}.png"))


if __name__ == "__main__":
    main()
