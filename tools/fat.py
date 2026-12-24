"""Walter and Tyra once they have eaten too much: cuts the player's sheets into build/walter_fat.bin and build/tyra_fat.bin for src/mods/fat.cpp.

Walter's are at the right of his full sheet, and Tyra's in one of her own, `tyra gorda.png`, with her getting fat in its last row. The GBA has none of it, so nothing is
matched with its frames: every picture has its place from where the soldier stands (tools/fat_tables.py), and is shown there whatever the place of the frame it takes.
How long each lasts is from the player's clip of Fio of 2026-12-23, where a step is two pictures.

python -I tools/fat.py [--preview OUT.png or OUT.gif]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape
import fat_tables
import japanese
import natives
import tyra
import walter
from by_shape import Image, np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BACK = (153, 217, 234)
SOLDIERS = {
    "walter": (os.path.join(ROOT, "art", "sprites", "aliados", "walter full.png"), fat_tables.WALTER, walter),
    "tyra": (os.path.join(ROOT, "art", "sprites", "aliados", "tyra gorda.png"), fat_tables.TYRA, tyra),
}
# Not in the ROM's palettes: some of the brown of Tyra's gun and skin. The fire keeps its own colors.
NEAR = {"tyra": {(136, 80, 16): 10, (208, 144, 64): 9}, "walter": {}}
ANIMATION_COUNT = 0x94
PISTOL = ("fire", "fireup", "firedown", "lowfire")
FIRES = ("heavy", "heavyup", "arcup", "heavydn", "arcdown", "lowheavy", *PISTOL)
FIRE_COLORS = [(248, 216, 128), (248, 240, 176), (136, 64, 0), (208, 112, 0)]
# The sheets have the fire with other games' colors. As it is in Metal Slug X, counted pixel by pixel in the clip of 2026-12-23: the edge of the white ones, and the pistol's first flash.
EDGE = {(248, 216, 128): (208, 112, 0)}
FIRST_FLASH = {(136, 64, 0): (200, 168, 104), (208, 112, 0): (248, 240, 176)}


def r(name, first, last):
    return japanese.r(name, first, last)


def one(name, *numbers):
    return [(name, i) for i in numbers]


def steps(name, *pairs):
    return [(name, i) for i, count in pairs for _ in range(count)]


STILL = steps("still", (0, 5), (1, 3), (2, 3), (3, 3), (2, 4), (1, 4))
UP = steps("up", (0, 5), (1, 4), (2, 4), (3, 4), (2, 5), (1, 5))
LOW = steps("low", (0, 5), (1, 3), (2, 4), (3, 3), (2, 4), (1, 4))
CRAWL = steps("crawls", (0, 2), (1, 2), (2, 2), (3, 2), (2, 2), (1, 2))
BURST = (0, 1, 2, 3)  # Of a machine gun, a shot every 4 steps.
SHOT = r("fire", 0, 7)
SHOT_UP = one("fireup", 0, 1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7)
SHOT_DOWN = one("firedown", 0, 1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7)
LOW_SHOT = one("lowfire", 0, 1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7)
FORK = one("fork", 0, 1, 2, 3, 4, 5, 6, 6, 6, 6, 5, 2, 2, 2, 1, 1, 0)
BELT = one("belt", 0, 1, 1, 2, 2, 3, 3, 4, 5, 6, 7, 8, 9, 10, 10)
GRENADE = r("grenade", 0, 5)
STOP = one("stops", 0, 1, 2, 2, 3, 3, 3, 2, 2, 1, 1, 0)
UP_AND_DOWN = {  # The burst of a machine gun as it goes from ahead to up and back, and to down and back.
    "to up": one("heavy", 0, 1) + one("tilt", 0) + one("arcup", 0) + one("tilt", 1) + one("arcup", 1) + one("heavyup", 0, 1),
    "from up": one("tilt", 1) + one("arcup", 3) + one("tilt", 0) + one("arcup", 2) + one("heavy", 0, 1),
    "to down": one("heavy", 0, 1) + one("down", 0) + one("arcdown", 0) + one("down", 1) + one("arcdown", 1) + one("heavydn", 0, 1),
    "from down": one("down", 1) + one("arcdown", 2) + one("down", 0) + one("arcdown", 3) + one("heavy", 0),
}


def lists_of(module):
    """The pictures of each of the soldier's animations, one for each step. Several end in the next one's, in the ROM, and so do these."""
    long = {}
    for n in range(ANIMATION_COUNT):
        long[n] = 0 if n in (0, 0x8F) else sum(length for _, _, length in natives.waits(n, module.ANIMATIONS_AT)) / 2
    done = {}

    def play(n, *parts, then=STILL):
        """As long as the animation is: what it does, and then standing."""
        shown, total = [k for part in parts for k in part], int(np.ceil(long[n]))
        while len(shown) < total:
            shown = shown + then
        done[n] = shown[:total]

    def before(n, tail, first, then):
        """What an animation has before the one it ends in."""
        count = int(round(long[n] - long[tail]))
        shown = list(first)
        while len(shown) < count:
            shown = shown + then
        done[n] = shown[:count] + done[tail]

    def goes_round(numbers, shown):
        for n in numbers:
            done[n] = shown

    goes_round((0x01, 0x02), STILL)
    goes_round((0x03, 0x04), UP)
    for n in (0x05, 0x06):
        done[n] = one("tilt", 0, 1)
    for n in (0x07, 0x08, 0x0B, 0x0C):
        done[n] = one("tilt", 1, 0)
    play(0x09)
    play(0x0A)
    for n in (0x0D, 0x0E, 0x12, 0x14):
        play(n, SHOT if n != 0x14 else [])
    play(0x11, SHOT)
    before(0x10, 0x11, SHOT, STILL)
    before(0x0F, 0x10, one("heavy", *BURST) * 2, STILL)
    before(0x13, 0x14, SHOT, STILL)
    for n in (0x15, 0x16):
        done[n] = one("fork", 0) + one("still", 0)
    for n in (0x17, 0x18, 0x1C):
        play(n, SHOT_UP, then=UP)
    play(0x1B, SHOT_UP, then=UP)
    before(0x1A, 0x1B, SHOT_UP, UP)
    before(0x19, 0x1A, one("heavyup", *BURST) * 2, UP)
    play(0x1E, then=UP)
    before(0x1D, 0x1E, SHOT_UP, UP)
    goes_round(range(0x1F, 0x23), UP_AND_DOWN["to up"])
    done[0x23] = UP_AND_DOWN["from up"]
    for n in (0x24, 0x25):
        play(n, GRENADE)
    for n in (0x26, 0x27, 0x28, 0x29, *range(0x81, 0x86)):
        play(n, FORK)
    # The legs and what is over them go together: fat.cpp takes the second from the first.
    for n in (0x2C, 0x2D):
        done[n] = r("walks", 0, 11)
    for n in (0x2E, 0x2F, 0x30, 0x31):
        play(n, steps("still", (0, 5), (1, 8), (0, 9)))
    goes_round((0x32, 0x33), one("down", 2))
    goes_round((0x34, 0x35), one("down", 0, 1))
    goes_round((0x36, 0x37), one("down", 1, 0))
    for n in (0x38, 0x42):
        play(n, SHOT_DOWN, then=one("down", 2))
    done[0x3F] = UP_AND_DOWN["from down"]
    done[0x3E] = UP_AND_DOWN["to down"]
    for n in (0x3D, 0x3C, 0x3B):
        before(n, n + 1, [], one("down", 2))
    before(0x3A, 0x3B, SHOT_DOWN, one("down", 2))
    before(0x39, 0x3A, one("heavydn", *BURST) * 2, one("down", 2))
    for n in (0x40, 0x41):
        play(n)
    goes_round((0x43, 0x44), one("down", 1) + one("still", 0))
    for n in range(0x45, 0x4C):
        play(n, WIPES)
    goes_round((0x4C, 0x4D, 0x4E), one("legs", 0))
    legs = r("walklegs", 0, 11)
    done[0x50], done[0x51] = legs, legs[4:] + legs[:4]
    done[0x4F] = one("walklegs", 0) * 4 + [k for k in legs for _ in range(2)][:16]
    goes_round(range(0x52, 0x57), one("airlegs", 0))
    goes_round(range(0x57, 0x5B), one("ducks", 0, 1, 2, 3))
    goes_round((0x5B, 0x5C), LOW)
    goes_round((0x5D, 0x5E), CRAWL)
    goes_round((0x5F, 0x60), one("lowturn", 0))
    for n in (0x61, 0x64, 0x65, 0x66):
        play(n, LOW_SHOT, then=LOW)
    for n in (0x62, 0x63):
        play(n, one("lowheavy", *BURST) * 2 if n == 0x62 else LOW_SHOT, then=LOW)
    for n in (0x67, 0x68):
        play(n, one("lowgren", 0, 1, 1, 2, 3, 4, 5, 5), then=LOW)
    for n in range(0x69, 0x6F):
        play(n, BELT if long[n] >= 13 else [k for i, k in enumerate(BELT) if i not in (2, 6, 14)], then=LOW)
    for n in range(0x6F, 0x73):
        play(n, then=LOW)
    goes_round((0x73, 0x74), one("rises", 0, 1))
    goes_round(range(0x75, 0x79), one("turns", 0))
    goes_round((0x79, 0x7A), STOP)
    goes_round((0x7E,), one("ball", 0))
    for n in (0x7F, 0x80):
        play(n, one("feast", 0))
    goes_round((0x7B, 0x7C, 0x7D, *range(0x86, 0x8F), *range(0x90, 0x94)), one("flying", 0))
    lacks = [f"{n:X}" for n in long if long[n] and not done.get(n)]
    if lacks:
        raise SystemExit("fat: nothing for the animations " + " ".join(lacks))
    return {n: shown for n, shown in done.items() if long[n]}


WIPES = steps("wipes", (0, 4), (1, 4), (2, 4), (3, 4), (5, 2), (6, 2), (7, 2), (8, 4), (9, 4), (10, 4), (11, 4), (12, 5), (11, 4), (10, 4), (9, 4), (10, 4), (11, 4), (12, 4), (11, 4),
              (10, 4), (9, 4), (8, 4), (7, 2), (6, 2), (5, 2), (4, 4), (2, 4), (1, 4), (0, 4))
# Its first pictures came up in the clip for two steps each, and the rest go on so.
DONUT = steps("donut", *[(i, 2) for i in range(18)]) + steps("chews", *[(i, 2) for i in range(12)]) * 2
SETS = {
    "legs": one("legs", 0), "still": STILL, "walks": r("walks", 0, 11), "walklegs": r("walklegs", 0, 11), "wipes": WIPES, "donut": DONUT,
    "feast": [("feast", i) for _, i in DONUT[:36]] + [("feast", 18 + i) for _, i in DONUT[36:]], "burps": steps("burps", *[(i, 2) for i in range(11)]), "fattens": r("fattens", 0, 17), "thins": [("fattens", i) for i in range(17, -1, -1)],
    "bursts": steps("bursts", *zip(range(14), (1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3))), "roll": r("ball", 0, 11), "flying": one("flying", 0), "blank": one("blank", 0),
    "lit": r("lit", 0, 5), "litup": r("litup", 0, 5), "litdown": r("litdown", 0, 5), "lowlit": r("lowlit", 0, 5),
}


def cut(tag):
    """Every picture, with its place from the soldier's."""
    sheet, rows, module = SOLDIERS[tag]
    image = np.array(Image.open(sheet).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == BACK).all(axis=2)
    codes = japanese.codes_of(image, art)
    shades = [(entry, color) for entry, shade in enumerate(module.SHADES, 1) if shade for color in (shade if isinstance(shade, list) else [shade])]
    for entry, color in shades + [(entry, color) for color, entry in NEAR[tag].items()]:
        codes[art & (image[:, :, :3] == color).all(axis=2)] = 0x4000 | entry
    cels = {}
    for name, (top, bottom, pictures) in rows.items():
        for i, (left, right, x, y) in enumerate(pictures):
            ys, xs = np.nonzero(codes[top:bottom, left:right])
            if len(ys) == 0:
                raise SystemExit(f"{tag}: there is nothing at {name} {i}, {left},{top} of {os.path.basename(sheet)}")
            cels[name, i] = (left + int(xs.min()) - x, top + int(ys.min()) - y, codes[top + ys.min():top + ys.max() + 1, left + xs.min():left + xs.max() + 1].copy())
    # Half a turn on, for who has only the first half.
    count = len(rows["ball"][2])
    for i in range(count, 12):
        left, top, picture = cels["ball", i - 6]
        cels["ball", i] = -left - picture.shape[1] + 2 * middle_of(cels["ball", 0])[0], -top - picture.shape[0] + 2 * middle_of(cels["ball", 0])[1], picture[::-1, ::-1]
    cels["flying", 0] = over(cels["airlegs", 0], cels["still", 0])
    for name, many in (("donut", 18), ("chews", 12)):
        for i in range(many):
            cels["feast", (0 if name == "donut" else 18) + i] = over(cels["legs", 0], cels[name, i])
    cels["blank", 0] = 0, 0, np.zeros((1, 1), np.uint16)
    return cels


def middle_of(cel):
    left, top, picture = cel
    ys, xs = np.nonzero(picture)
    return int(round(left + xs.mean())), int(round(top + ys.mean()))


def over(under, upper):
    left, top = min(under[0], upper[0]), min(under[1], upper[1])
    right, bottom = max(c[0] + c[2].shape[1] for c in (under, upper)), max(c[1] + c[2].shape[0] for c in (under, upper))
    whole = np.zeros((bottom - top, right - left), np.uint16)
    for x, y, picture in (under, upper):
        place = whole[y - top:y - top + picture.shape[0], x - left:x - left + picture.shape[1]]
        place[picture != 0] = picture[picture != 0]
    return left, top, whole


def fires(his, hers):
    """The arcade's fire for him, from hers, which goes at the same place."""
    codes = [walter.code(color) for color in FIRE_COLORS]
    for name in FIRES:
        for i in range(4 if name not in PISTOL else 3):
            left, top, picture = his[name, i]
            x0, y0, fire = hers[name, i]
            for y, x in zip(*np.nonzero(np.isin(fire, codes))):
                py, px = y + y0 - top, x + x0 - left
                if 0 <= py < picture.shape[0] and 0 <= px < picture.shape[1] and picture[py, px] in [0x4000 | entry for entry in walter.FIRE_ENTRIES]:
                    picture[py, px] = fire[y, x]


def recolor(cels):
    for name in FIRES:
        if name.startswith("arc"):
            continue  # As the gun goes round its fire is yellow there too.
        for i in range(4 if name not in PISTOL else 3):
            picture = cels[name, i][2]
            was = picture.copy()
            for old, new in (FIRST_FLASH if name in PISTOL and i == 0 else EDGE).items():
                picture[was == walter.code(old)] = walter.code(new)


class Fat(by_shape.Cut):
    def __init__(self, cels, module):
        self.cels, self.scores, self.moves, self.rows = cels, {}, {}, {}
        self.colors = [(0, 0, 0)] + [(shade[0] if isinstance(shade, list) else shade) or (112, 104, 56) for shade in module.SHADES]


def main():
    there = [tag for tag in SOLDIERS if by_shape.ready(SOLDIERS[tag][0], os.path.join(ROOT, "build", f"{tag}_fat.bin"), os.path.abspath(__file__), f"{tag}, fat")]
    if not there:
        return
    cels = {tag: cut(tag) for tag in SOLDIERS if os.path.exists(SOLDIERS[tag][0])}
    if len(cels) == 2:
        fires(cels["walter"], cels["tyra"])
    for tag in cels:
        recolor(cels[tag])
    for tag in cels:
        module = SOLDIERS[tag][2]
        fat, animations = Fat(cels[tag], module), lists_of(module)
        fat.write(os.path.join(ROOT, "build", f"{tag}_fat.bin"), animations, module.ANIMATIONS_AT, {}, SETS, f"{tag}, fat")
        if "--preview" in sys.argv:
            preview(cels[tag], fat, sys.argv[sys.argv.index("--preview") + 1].replace(".", f"_{tag}.", 1))


def preview(cels, fat, out):
    """Every row, each picture over the point where the soldier stands, with the legs under those that have none."""
    legs = {"still": "legs", "wipes": "legs", "donut": "legs", "chews": "legs", "burps": "legs", "fire": "legs", "heavy": "legs", "lit": "legs", "grenade": "legs", "fork": "legs", "tilt": "legs", "up": "legs",
            "fireup": "legs", "heavyup": "legs", "arcup": "legs", "litup": "legs", "down": "airlegs", "firedown": "airlegs", "heavydn": "airlegs", "arcdown": "airlegs", "walks": "walklegs"}
    names = list(dict.fromkeys(name for name, _ in cels))
    w, h, foot = 100, 92, 78
    sheet = np.zeros((h * len(names), w * 18, 3), np.uint8)
    sheet[:] = (60, 80, 160)
    for row, name in enumerate(names):
        for i in range(sum(1 for n, _ in cels if n == name)):
            sheet[row * h + foot, i * w + 4:i * w + w - 4] = (0, 150, 0)
            under = [(legs[name], i if legs[name] == "walklegs" else 0)] if name in legs else []
            for key in under + [(name, i)]:
                left, top, picture = cels[key]
                for y, x in zip(*np.nonzero(picture)):
                    py, px = row * h + foot + top + y, i * w + 32 + left + x
                    if 0 <= py < sheet.shape[0] and 0 <= px < sheet.shape[1]:
                        sheet[py, px] = fat.color(int(picture[y, x]))
    Image.fromarray(sheet).save(out)
    print(out, "rows:", " ".join(names))


if __name__ == "__main__":
    main()
