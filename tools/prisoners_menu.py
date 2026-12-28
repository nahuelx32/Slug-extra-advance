"""The pictures and the maps of the prisoners' screen (src/mods/interface.cpp), all of them from the ROM: build/prisoners_menu.bin.

Each of the 100 prisoners with a number has one record in the levels' scripts, which says where they wait and how. The game has nine cards with the old
one, each in another pose, and those are their portraits; the young ones of Mission 1 have none, so theirs are made as those are: a frame of theirs with
the cards' white line around it, over the cards' own back. A map is a level as the game shows it, with the player's colors and painted art, in one byte a
pixel, and a small one of all of it.

--preview OUT.png draws the portraits, with a green point at each face.

The file: "MSPM", then u16 portraits, bodies, levels and 0, and the size of a portrait, u16 width and height. 100 prisoners of 12 bytes: u8 mission, u8
part, u16 level (an index here), s16 x and y, from the top of its map, u8 portrait, u8 body, u16 1 for one that hangs. The portraits: s16 x and y of the face, then the picture twice, as it is and for one not found yet. The bodies, for the map: s16 left
and top from the place, u16 width and height, and the picture. The levels, 24 bytes each: u16 width and height, those of the far layer, 0 for none, and of the small map, 0, and
u32 where its data starts and its size: 256 colors, the level's bytes, the far layer's and the small map's colors. A color is a u16, 0x8000 if there is something.
"""
import collections
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path[:0] = [HERE, os.path.join(HERE, "editor")]
import numpy as np
from PIL import Image

import fights
import levels
import natives
import pictures
import sprites
from editor import Map

TARGET = os.path.join(os.path.dirname(HERE), "build", "prisoners_menu.bin")
COUNT = 100
TIED, HANGS, POST, HIDDEN = 0x5C, 0x5D, 0x5E, 0x64
YOUNG_HIDDEN, YOUNG_TIED, YOUNG_HANGS, YOUNG_POST = 0x66, 0xBF, 0xC0, 0xC1
# The word of the record with the prisoner's number, by its type.
NUMBER_AT = {**{kind: 7 for kind in (TIED, HANGS, POST, YOUNG_TIED, YOUNG_HANGS, YOUNG_POST)}, HIDDEN: 10, YOUNG_HIDDEN: 10}

# The game's cards of the old one, PRISONER A to I, by the number of the card, and of each the place of the face in its picture.
CARD_FRAMES, CARD_PALETTES, FIRST_CARD = 0x08755F98, 0x57, 89
OLD = {"A": (31, 12), "B": (14, 12), "C": (30, 24), "D": (28, 12), "E": (24, 12), "F": (20, 10), "G": (30, 11), "H": (36, 17), "I": (26, 14)}
OLD_BY_KIND = {TIED: "C", HANGS: "D", POST: "F"}
OLD_HIDDEN = "ABEGHI"
# The young one's frames of the ROM for the same, by a name, and where the face is in the frame.
YOUNG_FRAMES, YOUNG_PALETTE = 0x087A09B0, 0x1A9
YOUNG = {"tied": 14, "hangs": 20, "post": 30, "salutes": 11, "gives": 46, "cheers": 53, "runs": 39, "armed": 70}
YOUNG_BY_KIND = {YOUNG_TIED: "tied", YOUNG_HANGS: "hangs", YOUNG_POST: "post"}
YOUNG_POSES_HIDDEN = ("salutes", "cheers", "gives", "armed", "runs")
# A portrait is what a card has over its name: from 4,8 of the card, in pixels of it.
CARD_AT, PORTRAIT = (4, 8), (56, 46)
# The small map's box on the screen, in the canvas's pixels, lying or standing, and how many of its pixels there are for each of those.
SMALL_LYING, SMALL_STANDING, SMALL_TIMES = (170, 36), (36, 120), 4
EMPTY = (0, 0, 0)  # Where a level has nothing.


def codes(rgba):
    """An RGBA picture as the game's colors, 0 for nothing."""
    p = np.array(rgba.convert("RGBA")).astype(np.uint16)
    return np.where(p[:, :, 3] > 127, 0x8000 | p[:, :, 0] >> 3 | (p[:, :, 1] >> 3) << 5 | (p[:, :, 2] >> 3) << 10, 0).astype("<u2")


# ----- The portraits.

def card(number, layers=(0, 1)):
    """A card of the ROM, 64 by 80, as RGBA: its frame behind and the one in front, or one of them."""
    whole = np.zeros((80, 64, 4), np.uint8)
    for layer in layers:
        frame = sprites.u32(CARD_FRAMES + (number * 2 + layer) * 4)
        parts = sprites.frame_parts(frame)[0]
        picture = np.array(sprites.draw_frame(frame, sprites.palette(CARD_PALETTES + number * 2 + layer)))
        left, top = min(p[2] for p in parts), min(p[3] for p in parts)
        for y in range(picture.shape[0]):
            for x in range(picture.shape[1]):
                if picture[y, x, 3] and 0 <= y + top < 80 and 0 <= x + left < 64:
                    whole[y + top, x + left] = picture[y, x]
    return whole


def window(whole):
    (x, y), (width, height) = CARD_AT, PORTRAIT
    return whole[y:y + height, x:x + width]


def cards_back():
    """What the cards have behind their drawings, with nothing over it. All of them have the same camouflage there, in the same colors, so at each place it is the color of it that most
    of them show, and where a drawing covers all of them, that of the nearest place that has one."""
    votes = [collections.Counter() for _ in range(PORTRAIT[0] * PORTRAIT[1])]
    drawn = [window(card(number))[:, :, :3] for number in range(100)]
    # Its colors: those of the left column of the prisoners' cards, which no drawing gets to.
    shades = {tuple(int(v) for v in drawn[FIRST_CARD + i][y, 1]) for i in range(9) for y in range(6, PORTRAIT[1] - 4)}
    for picture in drawn:
        for i, color in enumerate(map(tuple, picture.reshape(-1, 3).tolist())):
            if color in shades:
                votes[i][color] += 1
    back = np.zeros((PORTRAIT[1], PORTRAIT[0], 3), np.uint8)
    known = np.array([bool(v) for v in votes]).reshape(PORTRAIT[1], PORTRAIT[0])
    ys, xs = np.nonzero(known)
    for y in range(PORTRAIT[1]):
        for x in range(PORTRAIT[0]):
            if not known[y, x]:
                near = int(np.argmin((ys - y) ** 2 + (xs - x) ** 2))
                at = ys[near] * PORTRAIT[0] + xs[near]
            else:
                at = y * PORTRAIT[0] + x
            back[y, x] = votes[at].most_common(1)[0][0]
    return back


def young_portrait(number, back):
    """A frame of the young one as the cards have the old one: a white line around, and the cards' back. With the place of the face."""
    frame = np.array(pictures.rom_picture(YOUNG_FRAMES, [number], pictures.own_colors(YOUNG_PALETTE))[2].convert("RGBA"))
    rows, columns = np.nonzero(frame[:, :, 3])
    frame = frame[rows.min():rows.max() + 1, columns.min():columns.max() + 1]
    height, width = frame.shape[:2]
    whole = np.zeros((PORTRAIT[1] + 16, PORTRAIT[0] + 16, 4), np.uint8)
    # In the middle, its feet where the old one's are, and of what is taller the head stays in, or the feet of the one that hangs from them.
    left, top = 8 + (PORTRAIT[0] - width) // 2, 8 + PORTRAIT[1] - 4 - height
    if number != YOUNG["hangs"]:
        top = max(top, 8 + 2)
    whole[top:top + height, left:left + width] = frame
    body = whole[:, :, 3] > 0
    line = np.zeros_like(body)
    line[1:] |= body[:-1]
    line[:-1] |= body[1:]
    line[:, 1:] |= body[:, :-1]
    line[:, :-1] |= body[:, 1:]
    out = back.copy()
    inside = (slice(8, 8 + PORTRAIT[1]), slice(8, 8 + PORTRAIT[0]))
    out[(line & ~body)[inside]] = (248, 248, 248)
    out[body[inside]] = whole[inside][body[inside]][:, :3]
    # The face is where the skin and the hair are, the reds over the blues, of the end that has more of them.
    warm = body & (whole[:, :, 0].astype(int) > whole[:, :, 2].astype(int) + 60)
    warm[:, :] &= np.arange(whole.shape[0])[:, None] < top + height * (1.0 if number == YOUNG["hangs"] else 0.45)
    if number == YOUNG["hangs"]:
        warm[:, :] &= np.arange(whole.shape[0])[:, None] > top + height * 0.6
    ys, xs = np.nonzero(warm)
    return (int(np.median(xs)) - 8, int(np.median(ys)) - 8), out


def not_found(picture):
    """The same in the dark, for one not found yet."""
    light = picture.astype(int) @ np.array([2, 5, 1]) // 8
    return np.stack([light * 9 // 32 + 4, light * 9 // 32 + 4, light * 10 // 32 + 6], axis=2).astype(np.uint8)


def portraits():
    """(name, face, picture), the old one's and then the young one's."""
    found = [(name, face, window(card(FIRST_CARD + i))[:, :, :3]) for i, (name, face) in enumerate(OLD.items())]
    back = cards_back()
    return found + [(name, *young_portrait(number, back)) for name, number in YOUNG.items()]


# ----- Where they are.

def prisoners():
    """Of each, by number: mission, part, level, x, y from the level's bottom, type and the pieces of rope over the one that hangs: one less than its record's word says (0x08050828)."""
    found = {}
    for mission, parts in levels.PARTS.items():
        for part in range(parts):
            level = fights.level_of(mission, part)
            for _, _, kind, x, y, words in fights.records(level):
                at = NUMBER_AT.get(kind)
                if at is not None and len(words) > at and 1 <= words[at] <= COUNT:
                    found.setdefault(words[at], (mission, part, level, x, y, kind, max(0, min(words[1], 3) - 1) if kind in (HANGS, YOUNG_HANGS) else 0))
    return found


def feet(ground, x, y, kind):
    """Where they are drawn: on the floor under them, but for those who hang."""
    if kind in (HANGS, YOUNG_HANGS):
        return y
    column = min(max(x // 8, 0), ground.width // 8 - 1)
    under = [max(floor) for floor in ground.floors()[column] if max(floor) <= y + 8]
    return max(under) if under else y


ROPE_FRAME, ROPE_PIECE = 26, 48  # Of the old one's frames: 48 rows of rope, each piece over the one before.


def body(kind, rope):
    """What stands for a type on the map: left and top from its place, and the picture."""
    record = pictures.TYPES + kind * pictures.TYPE_SIZE
    table, animations, palette = levels.u32(record), levels.u32(record + 4), levels.u16(levels.u32(record + 8) + 4)
    how = pictures.SHOWN[kind][1]
    shown = next(shown for _, shown, _ in natives.waits(how if isinstance(how, int) else 0, animations) if shown)
    parts = [(number, x, y) for _, number, x, y in shown] + [(ROPE_FRAME, 0, -ROPE_PIECE * piece) for piece in range(1, rope + 1)]
    return pictures.rom_picture(table, parts, pictures.own_colors(pictures.PALETTES.get(kind, palette)))


def with_rows_over(picture, rows, reflects):
    """More rows over a layer's top, as the game's view has them: the art that its edge cut goes on, by cells of 16, and a far layer reflects."""
    if not rows:
        return picture
    old = np.array(picture)
    new = np.concatenate([np.zeros((rows, *old.shape[1:]), old.dtype), old])
    for x in range(0, old.shape[1], 16):
        for up in range(1, rows + 1):
            if reflects:
                new[rows - up, x:x + 16] = old[up - 1, x:x + 16]
            elif old[0, x:x + 16, 3].any():
                new[rows - up, x:x + 16] = old[(-up) % 16, x:x + 16]
    return Image.fromarray(new)


def layers_of(level, over=0):
    """A level's own layer and the far one, or None, with some rows over its top."""
    near = far = None
    for record, picture, left, top in pictures.draw_level(level):
        whole = record["width"] == record["world_width"] and record["height"] == record["world_height"]
        at_x, at_y = max(0, -left), max(0, -top)
        picture = picture.convert("RGBA").crop((at_x, at_y, at_x + record["width"], at_y + record["height"]))
        if whole:
            near = with_rows_over(picture, over, False)
        else:
            far = with_rows_over(picture, over, True)
    return near, far


def all_of(near, far):
    """The far layer goes over all of the level, as it does by the time one has gone through it."""
    whole = Image.new("RGBA", near.size, EMPTY + (255,))
    if far is not None:
        whole.alpha_composite(far.resize(near.size, Image.NEAREST))
    whole.alpha_composite(near)
    return whole.convert("RGB")


def level_map(level, over):
    """With some rows over its top: its size, the far layer's, the small map's, and the data."""
    near, far = layers_of(level, over)
    shown = [codes(near)] + ([codes(far)] if far is not None else [])
    colors = np.unique(np.concatenate([part.reshape(-1) for part in shown]))
    colors = colors[colors != 0]
    if len(colors) > 255:
        raise SystemExit(f"level {level} has {len(colors)} colors, and a map 255")
    palette = np.zeros(256, "<u2")
    palette[1:1 + len(colors)] = colors
    data = palette.tobytes() + b"".join(np.where(part == 0, 0, np.searchsorted(colors, part) + 1).astype(np.uint8).tobytes() for part in shown)
    box_width, box_height = small_box(*near.size)
    times = min(box_width / near.width, box_height / near.height) * SMALL_TIMES
    small = all_of(near, far).resize((max(1, round(near.width * times)), max(1, round(near.height * times))), Image.BOX)
    return near.size, far.size if far is not None else (0, 0), small.size, data + codes(small).tobytes()


def small_box(width, height):
    """The one of the two in which a level is larger."""
    return max((SMALL_LYING, SMALL_STANDING), key=lambda box: min(box[0] / width, box[1] / height))


# ----- The file.

def main():
    drawn, where = portraits(), prisoners()
    if len(where) != COUNT:
        raise SystemExit(f"{len(where)} prisoners found and not {COUNT}")
    names, stand = [name for name, _, _ in drawn], {}
    of_level = sorted({place[2] for place in where.values()})
    grounds, over = {level: Map(level) for level in of_level}, dict.fromkeys(of_level, 0)
    placed, old_hidden, young_hidden = [], 0, 0
    for number in range(1, COUNT + 1):
        mission, part, level, x, y, kind, rope = where[number]
        stands = ({HIDDEN: TIED, YOUNG_HIDDEN: YOUNG_TIED}.get(kind, kind), rope)
        if stands not in stand:
            stand[stands] = body(*stands)
        if kind == HIDDEN:
            name, old_hidden = OLD_HIDDEN[old_hidden % len(OLD_HIDDEN)], old_hidden + 1
        elif kind == YOUNG_HIDDEN:
            name, young_hidden = YOUNG_POSES_HIDDEN[young_hidden % len(YOUNG_POSES_HIDDEN)], young_hidden + 1
        else:
            name = OLD_BY_KIND.get(kind) or YOUNG_BY_KIND[kind]
        y = grounds[level].height - feet(grounds[level], x, y, kind)
        # Who hangs over the level's top is seen in the game too, as its view goes on there.
        over[level] = max(over[level], (-(y + stand[stands][1]) + 15) // 16 * 16)
        placed.append((mission, part, level, x, y, names.index(name), list(stand).index(stands), kind in (HANGS, YOUNG_HANGS)))
    table = b"".join(struct.pack("<BBHhhBBH", mission, part, of_level.index(level), x, y + over[level], portrait, stands, hangs) for mission, part, level, x, y, portrait, stands, hangs in placed)
    out = b"MSPM" + struct.pack("<6H", len(drawn), len(stand), len(of_level), 0, *PORTRAIT) + table
    for _, face, picture in drawn:
        whole = Image.fromarray(picture), Image.fromarray(not_found(picture))
        out += struct.pack("<hh", *face) + b"".join(codes(p).tobytes() for p in whole)
    for left, top, picture in stand.values():
        out += struct.pack("<hhHH", left, top, *picture.size) + codes(picture).tobytes()
    at, heads, datas = len(out) + 24 * len(of_level), b"", []
    for level in of_level:
        size, far, small, data = level_map(level, over[level])
        heads += struct.pack("<8HII", *size, *far, *small, 0, 0, at, len(data))
        at += len(data)
        datas.append(data)
    with open(TARGET, "wb") as file:
        file.write(out + heads + b"".join(datas))
    print(f"prisoners' screen: {len(drawn)} portraits, {len(of_level)} maps, {at >> 20} MB")
    if "--preview" in sys.argv:
        sheet = Image.new("RGB", (9 * 60, 4 * 50), (90, 0, 90))
        for i, (_, face, picture) in enumerate(drawn):
            for row, p in enumerate((picture, not_found(picture))):
                p = p.copy()
                p[max(0, min(45, face[1])), max(0, min(55, face[0]))] = (0, 255, 0)
                sheet.paste(Image.fromarray(p), (i % 9 * 60, (i // 9 * 2 + row) * 50))
        sheet.resize((sheet.width * 3, sheet.height * 3), Image.NEAREST).save(sys.argv[sys.argv.index("--preview") + 1])


if __name__ == "__main__":
    sys.exit(main())
