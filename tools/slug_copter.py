"""The SVH-03, the Slug Copter of Metal Slug 3, from the player's sheet, for src/mods/copter.cpp: build/copter.bin.

art/sprites/vehiculos/slug copter.png is The Huntress's. It has the copter at 25 tilts, five by five, by the way it goes (up to down, and back to forward), each with the 12
pictures of its rotor; with nobody in it; its hatch as it shuts, with the rotor apart; its bomb at nine tilts; its gun's bullets, six sizes at nine angles each; and its gun as it is lost.
Its gun is the Slug Flyer's, and goes by that one's file.

Everything goes from the middle of the gun's ball, which in the player's clip of 2026-12-24 stays in one place of the world as the copter tilts: BALL has it for each tilt.
Who flies it is under SLUG COPTER in the soldiers' own sheets, aliados/walter faltantes.png and aliados/tyra full.png, two pictures for each tilt in boxes like the sheet's own, already
less what the cabin covers. Where they go is Marco's place in the sheet's REFERENCE, pixel for pixel, which is also Fio's in the clip.

What no sheet has comes from the player's clip of 11:32 that day, cut once by hand into art/sprites/vehiculos/slug copter del video.png, eight cells of 64: the light that goes up as
someone gets in, three pictures, each with the glow of the step after it. Its last two cells are not used: a seat put together before the player said where the sheets have it. The seat
they are thrown out in is alone in its row under SLUG FLYER, in aliados/walter full.png and aliados/tyra full.png. The small explosions of its end are explosiones.png's, as
sprite_art.py cuts them.

  python -I tools/slug_copter.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese
import sprite_art

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET, TARGET = os.path.join(ROOT, "art", "sprites", "vehiculos", "slug copter.png"), os.path.join(ROOT, "build", "copter.bin")
BACK = (153, 217, 234)
TILTS, ROTORS = 5, 12
ROWS, COLUMNS = ((20, 85), (90, 151), (156, 218), (223, 287), (292, 360)), ((15, 998), (1003, 1968), (1973, 2926), (2931, 3861), (3866, 4782))
WIDE, TALL, CORNER = 100, 80, (10, 8)  # The canvas that a tilt's pictures are put on, one over another, and where its first one goes.
LEVEL = 2
BALL = (((50, 48), (49, 47), (49, 45), (48, 45), (47, 46)), ((50, 46), (50, 45), (49, 43), (48, 44), (47, 44)), ((49, 48), (49, 47), (49, 45), (48, 46), (47, 47)),
        ((49, 49), (49, 49), (49, 47), (48, 48), (47, 47)), ((49, 49), (48, 49), (49, 48), (48, 48), (47, 48)))
FREE = tuple((x, 383, 89, 50) for x in (10, 104, 198, 292, 386, 480))
HATCH = ((10, 451, 87, 50), (102, 451, 85, 50), (192, 451, 82, 50), (279, 451, 80, 50), (364, 451, 76, 50), (445, 451, 74, 50))  # Open to shut.
TURNING = tuple((x, 550, 89, 51) for x in (10, 104, 198, 292, 386, 480))  # Open, with the rotors of the pictures between those two rows on it.
TAILS = ((11, 517, 13, 15), (104, 517, 11, 15), (193, 517, 13, 15), (280, 520, 13, 9), (365, 517, 13, 15), (447, 517, 11, 15))
BLADES = ((27, 506, 50, 8), (134, 506, 23, 8), (209, 506, 50, 8), (296, 506, 50, 7), (381, 506, 50, 8), (465, 506, 43, 8))
BOMBS = ((10, 827, 25, 15), (40, 826, 25, 17), (70, 825, 24, 19), (99, 826, 23, 20), (127, 824, 22, 22), (154, 823, 20, 23), (179, 823, 19, 24), (203, 822, 17, 25), (225, 822, 15, 25))
SHOT_ROWS, SHOT_TURNS = ((619, 631), (636, 650), (655, 673), (678, 698), (703, 725), (730, 754)), 16
LOST = ((600, 1306, 37, 37), (647, 1305, 33, 38), (690, 1306, 37, 37), (737, 1312, 39, 31), (786, 1314, 33, 29), (829, 1304, 32, 39), (871, 1304, 24, 39), (905, 1305, 30, 38),
        (945, 1309, 39, 34), (994, 1314, 39, 29), (1043, 1308, 40, 35))
LOST_STEPS = 130
# Where each of those has its middle, from the point it turns on, and the way of that point: how far to the right, up, and less up each step. Measured on the plane's, in the player's clip
# of 2026-12-22, over 52 steps: within half a pixel.
LOST_PLACES = ((4, 1), (5, 1), (3, 2), (2, 3), (1, 4), (-1, 2), (-4, 1), (-8, -1), (-3, -3), (1, -6), (4, -1))
LOST_AHEAD, LOST_UP, LOST_FALLS = 0.444, 3.423, 0.0387
EXTRA, CELL, EXTRA_BALL = os.path.join(ROOT, "art", "sprites", "vehiculos", "slug copter del video.png"), 64, (22, 50)
SMALL_BLAST = "normal_small"

ALLIES = os.path.join(ROOT, "art", "sprites", "aliados")
PILOTS = (("walter", "walter faltantes.png", 0, 0, (229, 264), (0, 172)), ("tyra", "tyra full.png", 938, 680, (912 - 680, 940 - 680), (4, 172)))  # The corner of each one's boxes, and the rows and columns of the six of the hatch.
SEATS, SEAT_PLACE = (("walter full.png", (1061, 491, 30, 35)), ("tyra full.png", (944, 533, 30, 35))), (-15, -33)  # And where it goes from the soldier's place, which is the clip's.
BOX_ROWS, BOX_COLUMNS = ((21, 51), (56, 92), (97, 135), (140, 178), (183, 222)), ((11, 68), (73, 130), (135, 194), (199, 260), (265, 324))
SPLIT = (28, 28, 29, 30, 29)  # Where the second picture of a box starts, by its column.
SEAT = (((46, 20, 20), (46, 18, 20), (46, 18, 19), (45, 20, 17), (45, 23, 18)), ((46, 14, 18), (46, 14, 20), (46, 15, 19), (45, 17, 17), (48, 20, 18)),
        ((46, 14, 18), (46, 14, 19), (46, 15, 18), (45, 17, 16), (48, 20, 18)), ((46, 15, 19), (46, 15, 19), (46, 16, 18), (45, 18, 16), (48, 19, 18)),
        ((46, 14, 19), (46, 16, 19), (46, 16, 18), (45, 18, 16), (48, 20, 18)))  # Of a box's corner on the canvas: x of the first picture's, y, and x of the second one's.


def there(image):
    return np.abs(image.astype(int) - BACK).sum(axis=2) > 12


def groups(line, gap=1):
    found = []
    for x in map(int, np.nonzero(line)[0]):
        if found and x - found[-1][1] <= gap:
            found[-1][1] = x
        else:
            found.append([x, x])
    return [(a, b + 1) for a, b in found]


def cut(image, art, box):
    x, y, w, h = box
    return np.dstack([image[y:y + h, x:x + w], np.where(art[y:y + h, x:x + w], 255, 0)]).astype(np.uint8)


def boxed(art, top, bottom, left, right):
    ys, xs = np.nonzero(art[top:bottom, left:right])
    return left + int(xs.min()), top + int(ys.min()), int(np.ptp(xs)) + 1, int(np.ptp(ys)) + 1


def likest(under, picture, xs, ys):
    """Where on an RGBA canvas most of a picture's pixels are the same."""
    solid, best = picture[:, :, 3] > 0, (-1,)
    h, w = solid.shape
    for y in ys:
        for x in xs:
            if y < 0 or x < 0 or y + h > under.shape[0] or x + w > under.shape[1]:
                continue
            same = int(((under[y:y + h, x:x + w] == picture).all(axis=2) & solid).sum())
            if same > best[0]:
                best = (same, x, y)
    return best


def lay(canvas, picture, x, y):
    for top, row in enumerate(picture):
        for left, pixel in enumerate(row):
            if pixel[3] and 0 <= y + top < canvas.shape[0] and 0 <= x + left < canvas.shape[1]:
                canvas[y + top, x + left] = pixel


def fresh():
    return np.zeros((TALL, WIDE, 4), np.uint8)


def flying(image, art):
    """The canvases of each tilt, one for each picture of the rotor."""
    tilts = {}
    for row, (top, bottom) in enumerate(ROWS):
        for column, (left, right) in enumerate(COLUMNS):
            ends = groups(art[top:bottom, left:right].any(axis=0))
            if len(ends) != ROTORS:
                raise SystemExit(f"slug_copter: {len(ends)} pictures of tilt {row},{column}, not {ROTORS}")
            pictures = [cut(image, art, boxed(art, top, bottom, left + a, left + b)) for a, b in ends]
            canvases = []
            for picture in pictures:
                x, y = CORNER if not canvases else likest(canvases[0], picture, range(2, 18), range(2, 16))[1:]
                canvas = fresh()
                h, w = picture.shape[:2]
                canvas[y:y + h, x:x + w] = picture
                canvases.append(canvas)
            tilts[row, column] = canvases
    return tilts


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("slug_copter: no sheet, nothing written")
        return
    sources = [SHEET, __file__, japanese.__file__, sprite_art.__file__] + [path for path in [EXTRA, sprite_art.SHEET] + [os.path.join(ALLIES, one[1]) for one in PILOTS] + [os.path.join(ALLIES, one[0]) for one in SEATS] if os.path.exists(path)]
    if len(sys.argv) == 1 and os.path.exists(TARGET) and os.path.getmtime(TARGET) >= max(map(os.path.getmtime, sources)):
        return
    image = np.array(Image.open(SHEET).convert("RGB"))
    art = there(image)
    cels, sets = [], {}

    def add(name, pictures):
        sets[name] = list(range(len(cels), len(cels) + len(pictures)))
        for x, y, picture in pictures:
            solid = picture[:, :, 3] >= 128
            if not solid.any():
                cels.append((0, 0, np.zeros((1, 1), np.uint16)))
                continue
            left, top, w, h = boxed(solid, 0, solid.shape[0], 0, solid.shape[1])
            cels.append((x + left, y + top, japanese.codes_of(picture, solid)[top:top + h, left:left + w]))

    def centered(box):
        return -(box[2] // 2), -(box[3] // 2), cut(image, art, box)

    tilts = flying(image, art)
    add("fly", [(-BALL[r][c][0], -BALL[r][c][1], canvas) for r in range(TILTS) for c in range(TILTS) for canvas in tilts[r, c]])
    level, ball = tilts[LEVEL, LEVEL], BALL[LEVEL][LEVEL]

    def on_level(picture):
        # The body, not the rotor, is what is the same.
        return likest(level[1], picture, range(0, 16), range(0, 34))[1:]

    free = [(on_level(cut(image, art, box)), cut(image, art, box)) for box in FREE]
    add("free", [(x - ball[0], y - ball[1], picture) for (x, y), picture in free])
    bodies = [cut(image, art, box) for box in HATCH]
    places = [on_level(body) for body in bodies]
    # Where the rotors go, by the open ones, which have them on.
    open_at = [on_level(cut(image, art, box)) for box in TURNING]
    canvases = []
    for n, r in ((n, r) for n in range(len(HATCH)) for r in range(len(BLADES))):
        canvas = fresh()
        lay(canvas, bodies[n], *places[n])
        whole = fresh()
        lay(whole, cut(image, art, TURNING[r]), *open_at[r])
        for box in (TAILS[r], BLADES[r]):
            picture = cut(image, art, box)
            _, x, y = likest(whole, picture, range(0, WIDE), range(0, 34))
            lay(canvas, picture, x, y)
        canvases.append(canvas)
    add("hatch", [(-ball[0], -ball[1], canvas) for canvas in canvases])
    print("slug_copter: free at", [at for at, _ in free], "hatch at", places, "open at", open_at)

    for name, sheet, left, top, rows, columns in PILOTS:
        path = os.path.join(ALLIES, sheet)
        seated, low = [], []
        if os.path.exists(path):
            allies = np.array(Image.open(path).convert("RGB"))[top:top + 280, left:left + 340]
            solid = there(allies)
            for r in range(TILTS):
                for c in range(TILTS):
                    (y0, y1), (x0, x1), split, (first, y, second) = BOX_ROWS[r], BOX_COLUMNS[c], SPLIT[c], SEAT[r][c]
                    for a, b, x in ((x0, x0 + split, first), (x0 + split, x1, second + split)):
                        seated.append((x - BALL[r][c][0], y - BALL[r][c][1], cut(allies, solid, (a, y0, b - a, y1 - y0))))
            boxes = [boxed(solid, *rows, columns[0] + a, columns[0] + b) for a, b in groups(solid[rows[0]:rows[1], columns[0]:columns[1]].any(axis=0), 3)]
            if len(boxes) != len(HATCH):
                raise SystemExit(f"slug_copter: {len(boxes)} of {name} at the hatch, not {len(HATCH)}")
            # The last one, all but in its seat, is the one that flies level, and the others go by the one after each.
            flies = fresh()
            x, y, picture = seated[(LEVEL * TILTS + LEVEL) * 2]
            lay(flies, picture, x + ball[0], y + ball[1])
            at = []
            for box in reversed(boxes):
                picture = cut(allies, solid, box)
                score, x, y = likest(flies, picture, range(36, 70), range(4, 44))
                at.append((score, x, y))
                flies = fresh()
                lay(flies, picture, x, y)
                low.insert(0, (x - ball[0], y - ball[1], picture))
            print(f"slug_copter: {name} at the hatch, last to first", at)
        add(name, seated)
        add(name[0] + "hatch", low)

    add("bomb", [centered(box) for box in BOMBS])
    shots = []
    for top, bottom in SHOT_ROWS:
        row = [cut(image, art, boxed(art, top, bottom, 8 + a, 8 + b)) for a, b in groups(art[top:bottom, 8:230].any(axis=0))]
        if len(row) != SHOT_TURNS // 2 + 1:
            raise SystemExit(f"slug_copter: {len(row)} bullets at row {top}")
        # From lying to standing, going down to the right: turned the other way, the rest of half a turn.
        shots += row + [picture[:, ::-1] for picture in row[-2:0:-1]]
    add("shot", [(-(picture.shape[1] // 2), -(picture.shape[0] // 2), picture) for picture in shots])
    # As it goes off by itself the gun stays and tumbles, a picture a step, up from where it was, and then falls.
    lost = [centered(box) for box in LOST]
    tumbling = []
    for n in range(LOST_STEPS):
        (left, top, picture), (ahead, under) = lost[n % len(lost)], LOST_PLACES[n % len(lost)]
        tumbling.append((left + ahead + round(LOST_AHEAD * n), top + under - round(LOST_UP * n - LOST_FALLS * n * n), picture))
    add("lost", tumbling)
    sets["lost"].insert(0, sets["lost"][0])  # msa::sheet_effect goes on to the second as it shows the first time.
    extra = np.array(Image.open(EXTRA).convert("RGBA")) if os.path.exists(EXTRA) else None

    def cells(numbers, point):
        return [] if extra is None else [(-point[0], -point[1], extra[:CELL, n * CELL:(n + 1) * CELL]) for n in numbers]

    add("light", cells((0, 2, 4), EXTRA_BALL))
    add("glow", cells((1, 3, 5), EXTRA_BALL))
    seats = []
    for name, box in SEATS:
        path = os.path.join(ALLIES, name)
        if os.path.exists(path):
            allies = np.array(Image.open(path).convert("RGB"))
            seats.append((*SEAT_PLACE, cut(allies, there(allies), box)))
    add("seat", seats if len(seats) == len(SEATS) else [])
    sets["blast"] = []
    if os.path.exists(sprite_art.SHEET):
        pixels = np.array(Image.open(sprite_art.SHEET).convert("RGB"))
        frames = sprite_art.cut_set(SMALL_BLAST, pixels, (pixels != pixels[0, 0]).any(axis=2) & (pixels != 0).any(axis=2), sprite_art.SETS[SMALL_BLAST])
        # From the middle of its first one, the disc, which is what was measured in the clip.
        middle, height = frames[0][0] + frames[0][2] // 2, frames[0][1] + frames[0][3] // 2
        sets["blast"] = list(range(len(cels), len(cels) + len(frames)))
        cels.extend((x - middle, y - height, codes) for x, y, _, _, codes in frames)
        sets["blast"].insert(0, sets["blast"][0])
    japanese.write(TARGET, cels, {}, sets)
    print("slug_copter: " + ", ".join(f"{name} {len(frames)}" for name, frames in sets.items()), os.path.getsize(TARGET) // 1024, "KB")
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels, sets)


def preview(out, cels, sets):
    """Every tilt with each soldier in it, and the rest."""
    wide, tall, across = 100, 84, 12
    lines = [[("fly", (r * TILTS + c) * ROTORS + (c & 1), who, (r * TILTS + c) * 2 + (c & 1)) for who in ("walter", "tyra") for c in range(TILTS)] for r in range(TILTS)]
    lines += [[("free", n, None, 0) for n in range(6)], [("hatch", n * 7, "whatch", n) for n in range(6)], [("hatch", n * 7, "thatch", n) for n in range(6)]]
    lines += [[(name, n, None, 0) for n in range(3) for name in ("light", "glow")] + [("seat", n, None, 0) for n in range(2)], [("blast", n * 2, None, 0) for n in range(12)]]
    lines += [[("bomb", n, None, 0) for n in range(9)], [("lost", n * 4, None, 0) for n in range(12)]] + [[("shot", s * SHOT_TURNS + n, None, 0) for n in range(12)] for s in (0, 5)]
    sheet = Image.new("RGB", (wide * across, tall * len(lines)), (60, 90, 110))
    for r, line in enumerate(lines):
        for n, (name, index, over, other) in enumerate(line):
            for which, number in ((name, index), (over, other)):
                if which is None or not sets.get(which):
                    continue
                if number >= len(sets[which]):
                    continue
                left, top, picture = cels[sets[which][number]]
                for y, x in zip(*np.nonzero(picture)):
                    c, at = int(picture[y, x]), (n * wide + 48 + left + int(x), r * tall + 50 + top + int(y))
                    if 0 <= at[0] < sheet.width and 0 <= at[1] < sheet.height:
                        sheet.putpixel(at, ((c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3))
    sheet.save(out)


if __name__ == "__main__":
    main()
