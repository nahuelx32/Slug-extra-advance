"""The SVX-17M, the Slug Mariner, from the player's sheet, for src/mods/mariner.cpp: build/mariner.bin.

art/sprites/vehiculos/submarino.png is Gussprint's. It has the submarine at 29 tilts, nose down to nose up, with nobody in it, its hatch in six pictures, its gun, which is
the Slug Flyer's pixel for pixel and so goes by that one's file, the gun as it is lost under water, the torpedo at nine tilts and its bubbles. The colors of the bubbles are a gray
that the arcade never shows: they are changed for those of the player's clips of Metal Slug 3 of 2026-12-23.

Where each picture goes is from those clips too, by the middle of the gun's ball, found in them for each tilt: GUN_IN has it in the picture, and the ball is 11 behind the submarine's
place and 13 over it, which is the middle of its bottom.

Who drives it is under SLUG MARINER in the soldiers' own sheets, aliados/walter faltantes.png and aliados/tyra full.png: 29 pictures each, one for each tilt, already less what the
glass covers. The tilts are 29 too, as the sheet has one twice. Their places are Fio's, found in the clip behind the glass for 20 of the tilts, and by the shape of the cabin for the
rest, those with the nose highest. Tyra's row has the places of Fio's, and Walter's, which are a little taller, go by their bottom.

  python -I tools/mariner.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET, TARGET = os.path.join(ROOT, "art", "sprites", "vehiculos", "submarino.png"), os.path.join(ROOT, "build", "mariner.bin")
GREEN = (0, 255, 0)

HULLS = ((3, 53, 0, 578, 10), (58, 54, 0, 578, 9), (114, 53, 0, 578, 9), (170, 53, 0, 122, 2))  # Rows: top, height, columns and how many.
TWICE = 10  # The same as the one before it.
GUN_IN = ((13, 37), (13, 37), (12, 38), (12, 38), (12, 38), (13, 39), (13, 39), (13, 39), (13, 40), (14, 39), (14, 39), (15, 39), (15, 39), (16, 39), (17, 39), (17, 40), (18, 39),
          (18, 39), (18, 38), (18, 38), (18, 38), (19, 37), (19, 38), (19, 38), (19, 38), (19, 38), (19, 38), (19, 38), (19, 38))
BALL = (-11, -13)  # From the submarine's place, down being more.
LEVEL = 14
HATCH = (279, 65, 0, 360, 6)  # Open to shut, with the lower half.
LOST = ((407, 40), (2, 44, 88, 134, 183, 228, 272, 309, 352, 405, 454, 500))
TORPEDOES = ((751, 28), (2, 37, 70, 104, 137, 172, 206, 241, 275, 306))
PUFFS = ((751, 28), (306, 332, 357, 384, 411, 441, 472, 503, 540))
LAUNCH = ((779, 34), (2, 18, 47, 81, 117, 157, 201, 248, 297, 344, 381, 410, 452, 510))
LAUNCH_AT = ((-5, -24), (-7, -30), (-6, -37), (-5, -36))  # The first ones' corner, and from there on each one's middle stays.
LAUNCH_STEPS = (0, 0, 1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 12)
CHURN = ((726, 26), (172, 189, 210, 233, 256, 281, 306, 333, 359, 384, 410))
SMALL = ((726, 26), (2, 8, 14, 21, 29, 37, 47, 57, 70, 87, 104, 121, 145, 172))
# The water that it floats in, four pictures of it still and six as it goes under, in the greens of the two shores.
WAVES = (((812, 34), (2, 70, 137, 201, 266, 337, 406, 476, 550)), ((846, 30), (2, 75, 150)))
WAVE_LINE, WAVE_SHADES = 838, ((0, (0, 40, 32)), (110, (0, 96, 72)), (170, (56, 152, 128)), (255, (224, 248, 248)))
CYAN = {(56, 104, 104): (32, 136, 144), (88, 136, 136): (64, 168, 176), (120, 168, 168): (104, 208, 216), (160, 208, 208): (160, 240, 248), (248, 248, 248): (216, 248, 248)}

ALLIES = os.path.join(ROOT, "art", "sprites", "aliados")
ALLIES_BACK = (153, 217, 234)
# Each one's sheet, the corner of their row, its height, and the bottom of the pictures, for each tilt, from the hull's corner.
PILOTS = (("walter", "walter faltantes.png", 0, 343, 545, 32), ("tyra", "tyra full.png", 940, 609, 930, 26))
PILOT_LEFT = (35, 36, 35, 35, 35, 36, 36, 36, 37, 37, 37, 38, 38, 39, 39, 39, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40)
PILOT_BOTTOM = (47, 47, 47, 46, 46, 46, 46, 45, 45, 44, 43, 43, 43, 42, 42, 43, 41, 41, 41, 40, 40, 40, 39, 39, 39, 38, 38, 37, 36)

def art_of(image):
    return ~((np.abs(image.astype(int) - GREEN).sum(axis=2) < 30) | (image.min(axis=2) > 252))


def pieces(art, top, height, left, right, count):
    found = []
    for x in map(int, np.nonzero(art[top:top + height, left:right].any(axis=0))[0]):
        if found and x == found[-1][1]:
            found[-1][1] = x + 1
        else:
            found.append([x, x + 1])
    found = [(left + a, left + b) for a, b in found if b - a >= 6]
    if len(found) != count:
        raise SystemExit(f"mariner: {len(found)} pictures at row {top}, not {count}")
    return [boxed(art, top, top + height, a, b) for a, b in found]


def boxed(art, top, bottom, left, right):
    ys, xs = np.nonzero(art[top:bottom, left:right])
    return left + int(xs.min()), top + int(ys.min()), int(np.ptp(xs)) + 1, int(np.ptp(ys)) + 1


def cells(art, rows, columns):
    return [boxed(art, rows[0], rows[0] + rows[1], a, b) for a, b in zip(columns, columns[1:])]


def steady(cels, groups):
    """Each group's pictures where their shapes fall on one another, as the ends of their lines are ragged and their boxes jump from one to the next."""
    def body(cel):
        # What is solid: the lines that stick out and the drops are left out.
        there = np.pad(cel[2] != 0, 4)
        return there & np.roll(there, 2, 0) & np.roll(there, -2, 0) & np.roll(there, 3, 1) & np.roll(there, -3, 1)

    def shared(one, other, dx, dy):
        a, b = body(one), body(other)
        canvas = np.zeros((2, 90, 130), bool)
        for k, (cel, solid, mx, my) in enumerate(((one, a, 0, 0), (other, b, dx, dy))):
            y, x = cel[1] + my + 50, cel[0] + mx + 60
            canvas[k, y:y + solid.shape[0], x:x + solid.shape[1]] = solid
        return (canvas[0] & canvas[1]).sum() / max(1, (canvas[0] | canvas[1]).sum())

    out = list(cels)
    for group in groups:
        for n in group[1:]:
            # Next to all that came before it, so that it goes round with no drift.
            before = [out[k] for k in group if k < n]
            dx, dy = max(((x, y) for x in range(-9, 10) for y in range(-4, 5)), key=lambda by: (sum(shared(one, cels[n], *by) for one in before), -abs(by[0]) - abs(by[1])))
            out[n] = (cels[n][0] + dx, cels[n][1] + dy, cels[n][2])
        print("mariner: waves moved by", [(out[n][0] - cels[n][0], out[n][1] - cels[n][1]) for n in group])
    return out


def part(image, art, box):
    x, y, w, h = box
    return np.dstack([image[y:y + h, x:x + w], np.where(art[y:y + h, x:x + w], 255, 0)]).astype(np.uint8)


def coded(picture):
    return japanese.codes_of(picture, picture[:, :, 3] >= 128)


def pilots(hulls):
    """The hulls with each one of them in the cabin."""
    for name, sheet, left, top, width, height in PILOTS:
        path = os.path.join(ALLIES, sheet)
        if not os.path.exists(path):
            yield name, hulls
            continue
        whole = np.array(Image.open(path).convert("RGB"))[top:top + height, left:left + width]
        there = np.abs(whole.astype(int) - ALLIES_BACK).sum(axis=2) > 12
        found = []
        for x in map(int, np.nonzero(there.any(axis=0))[0]):
            if found and x - found[-1][1] <= 1:
                found[-1][1] = x + 1
            else:
                found.append([x, x + 1])
        found = [ends for ends in found if ends[1] - ends[0] >= 8]
        if len(found) != len(hulls):
            raise SystemExit(f"mariner: {len(found)} of {name}, not {len(hulls)}")
        seated = []
        for n, (a, b) in enumerate(found):
            x, y, w, h = boxed(there, 0, height, a, b)
            out = hulls[n].copy()
            place = out[PILOT_BOTTOM[n] - h:PILOT_BOTTOM[n], PILOT_LEFT[n]:PILOT_LEFT[n] + w]
            on = there[y:y + h, x:x + w][:, :place.shape[1]]
            place[on] = np.dstack([whole[y:y + h, x:x + w], np.full((h, w), 255)]).astype(np.uint8)[:, :place.shape[1]][on]
            seated.append(out)
        yield name, seated


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("mariner: no sheet, nothing written")
        return
    sources = [SHEET, __file__, japanese.__file__] + [path for path in (os.path.join(ALLIES, one[1]) for one in PILOTS) if os.path.exists(path)]
    if len(sys.argv) == 1 and os.path.exists(TARGET) and os.path.getmtime(TARGET) >= max(map(os.path.getmtime, sources)):
        return
    image = np.array(Image.open(SHEET).convert("RGB"))
    art = art_of(image)
    light = image.copy()
    for color, other in CYAN.items():
        light[(image == color).all(axis=2)] = other
    cels, sets = [], {}

    def add(name, pictures):
        sets[name] = list(range(len(cels), len(cels) + len(pictures)))
        cels.extend(pictures)

    def centered(box, x=0, y=0, source=light):
        return x - box[2] // 2, y - box[3] // 2, coded(part(source, art, box))

    hulls = [part(image, art, box) for row in HULLS for box in pieces(art, *row)]
    del hulls[TWICE]
    at = [(BALL[0] - x, BALL[1] - y) for x, y in GUN_IN]
    add("hull", [(*at[n], coded(picture)) for n, picture in enumerate(hulls)])
    for name, pictures in pilots(hulls):
        add(name, [(*at[n], coded(picture)) for n, picture in enumerate(pictures)])
    left, bottom = at[LEVEL][0], at[LEVEL][1] + hulls[LEVEL].shape[0]
    add("hatch", [(left, bottom - box[3], coded(part(image, art, box))) for box in pieces(art, *HATCH)])
    lost = []
    for x, y, w, h in cells(art, *LOST):
        there = image[y:y + h, x:x + w].astype(int)
        rows, columns = np.nonzero(art[y:y + h, x:x + w] & (there[:, :, 0] >= there[:, :, 2] + 16))  # The gun, less the water it stirs.
        lost.append((-int(columns.min() + columns.max()) // 2, -int(rows.min() + rows.max()) // 2, coded(part(image, art, (x, y, w, h)))))
    # As the submarine goes off without anyone the gun stays, and tumbles up from where it was: a picture a step, 46 up in ten steps, by the player's clip.
    add("lost", [(lost[n % len(lost)][0] - 11, lost[n % len(lost)][1] + 7 - round(52 * (1 - 0.8 ** n)), lost[n % len(lost)][2]) for n in range(2 * len(lost))])
    add("torpedo", [centered(box, source=image) for box in cells(art, *TORPEDOES)])
    add("puff", [centered(box) for box in cells(art, *PUFFS)])
    launch = []
    for n, box in enumerate(cells(art, *LAUNCH)):
        x, y = LAUNCH_AT[min(n, len(LAUNCH_AT) - 1)]
        launch.append((x + (n > 4) * min(n - 4, 3), y, coded(part(light, art, box))))
    add("launch", launch)
    sets["launch"] = [sets["launch"][n] for n in LAUNCH_STEPS]
    add("churn", [centered(box) for box in cells(art, *CHURN)])
    add("small", [centered(box, y=-n * 3) for n, box in enumerate(cells(art, *SMALL))])
    waves = image.copy()
    light_of = image.astype(int).sum(axis=2) / 3
    for channel in range(3):
        waves[:, :, channel] = np.interp(light_of, [at for at, _ in WAVE_SHADES], [color[channel] for _, color in WAVE_SHADES]).astype(np.uint8) & 0xF8
    boxes = [(rows, box) for rows, columns in WAVES for box in cells(art, rows, columns)]
    add("waves", steady([(-box[2] // 2, box[1] - rows[0] - (WAVE_LINE - 7 - WAVES[0][0][0]), coded(part(waves, art, box))) for rows, box in boxes], (range(0, 4), range(4, 10))))
    sets["afloat"], sets["waves"] = sets["waves"][:4], sets["waves"][4:]
    for name in ("puff", "churn", "small"):
        sets[name].insert(0, sets[name][0])  # msa::sheet_effect goes on to the second as it shows the first time.
    japanese.write(TARGET, cels, {}, sets)
    print("mariner: " + ", ".join(f"{name} {len(frames)}" for name, frames in sets.items()))
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1], cels, sets)


def preview(out, cels, sets):
    box, rows = 84, []
    for name in sets:
        rows += [sets[name][n:n + 16] for n in range(0, len(sets[name]), 16)]
    sheet = Image.new("RGB", (box * 16, box * len(rows)), (0, 70, 70))
    for r, row in enumerate(rows):
        for n, number in enumerate(row):
            left, top, picture = cels[number]
            for y, x in zip(*np.nonzero(picture)):
                c, at = int(picture[y, x]), (n * box + box // 2 + left + int(x), r * box + 62 + top + int(y))
                if 0 <= at[0] < sheet.width and 0 <= at[1] < sheet.height:
                    sheet.putpixel(at, ((c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3))
    sheet.save(out)


if __name__ == "__main__":
    main()
