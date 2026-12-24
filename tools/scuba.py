"""Walter and Tyra under water: cuts the player's sheets into build/walter_scuba.bin and build/tyra_scuba.bin for src/mods/scuba.cpp.

Tyra's rows are in her full sheet and Walter's in one of his own, `walter agua.png`, both from the arcade's divers of Metal Slug 3. The GBA has none of it: every picture
has its place from where the soldier stands (tools/scuba_tables.py), and scuba.cpp says which goes on each step, with the lie of the body, but for what a soldier does with
their arms. That goes by the GBA's own animations: the lists here say, for each, which picture of the body still it is.

python -I tools/scuba.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape
import fat
import japanese
import natives
import scuba_tables
import tyra
import walter
from by_shape import Image, np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALLIES = os.path.join(ROOT, "art", "sprites", "aliados")
BACK = (153, 217, 234)
SOLDIERS = {
    "walter": (os.path.join(ALLIES, "walter agua.png"), scuba_tables.WALTER, walter),
    "tyra": (os.path.join(ALLIES, "tyra full.png"), scuba_tables.TYRA, tyra),
}
# The three rows of bubbles at the end of Walter's sheet: top, bottom, how many, and how far from one to the next. On a back of their own.
BOMB, BOMB_BACK = os.path.join(ROOT, "art", "sprites", "dentro del agua", "bomba de agua.png"), (0, 248, 0)
JET, JET_PLACE = os.path.join(ROOT, "art", "sprites", "dentro del agua", "chorro de la bomba.png"), (-30, -76)
BUBBLES = {"bubsmall": (3688, 3704, 14, 18), "bubbles": (3706, 3738, 14, 19), "bubbig": (3740, 3772, 16, 34)}


def one(name, *numbers):
    return [(name, i) for i in numbers]


STILL = one("still", 0)
SHOT = one("shi", 0, 1, 2, 3, 4, 5, 5, 6, 6, 7, 7, 8, 8, 8, 9, 9, 9, 9)
GUN = one("hgi", 0, 1, 2, 3, 4, 5, 4, 3, 6, 7)
BURST = one("hfi", 0, 1, 0, 1, 2, 3, 2, 3)
AFTER = one("hgi", 4, 3, 6, 7)
KNIFE = one("kni", 0, 1, 2, 3, 4, 5, 5, 4, 4, 4, 4, 2, 2, 2, 1, 1, 1, 0, 0, 0)


def lists_of(module):
    long = {n: 0 if n in (0, 0x8F) else sum(length for _, _, length in natives.waits(n, module.ANIMATIONS_AT)) / 2 for n in range(fat.ANIMATION_COUNT)}
    done = {}

    def play(n, shown=()):
        count = int(np.ceil(long[n]))
        done[n] = (list(shown) + STILL * count)[:count]

    def before(n, tail, first):
        """What an animation has before the one it ends in."""
        count = int(round(long[n] - long[tail]))
        done[n] = (list(first) + STILL * max(count, 0))[:count] + done[tail]

    for n in long:
        if long[n]:
            play(n)
    for n in (0x0D, 0x0E, 0x17, 0x18, 0x38, 0x42, 0x61, 0x64):
        play(n, SHOT)
    for n in (0x11, 0x12, 0x14, 0x1B, 0x1C, 0x1E, 0x63, 0x65, 0x66):
        play(n, GUN if n not in (0x14, 0x1E) else ())
    before(0x10, 0x11, GUN)
    before(0x0F, 0x10, BURST + AFTER)
    before(0x13, 0x14, GUN)
    before(0x1A, 0x1B, GUN)
    before(0x19, 0x1A, BURST + AFTER)
    before(0x1D, 0x1E, GUN)
    for n in (0x3D, 0x3C, 0x3B):
        before(n, n + 1, ())
    before(0x3A, 0x3B, GUN)
    before(0x39, 0x3A, BURST + AFTER)
    play(0x62, BURST + AFTER)
    for n in range(0x1F, 0x24):
        play(n, BURST)
    for n in (0x3E, 0x3F):
        play(n, BURST)
    # Throwing (0x24, 0x25, 0x67 and 0x68) moves nothing: in the arcade the bomb leaves from the tank at their back, and the sheet's row with an arm down is of something else.
    for n in (*range(0x26, 0x2A), *range(0x69, 0x6F), *range(0x81, 0x86)):
        play(n, KNIFE)
    return {n: shown for n, shown in done.items() if long[n]}


def cut(tag):
    sheet, rows, module = SOLDIERS[tag]
    image = np.array(Image.open(sheet).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == BACK).all(axis=2)
    codes = japanese.codes_of(image, art)
    for entry, shade in enumerate(module.SHADES, 1):
        for color in shade if isinstance(shade, list) else [shade] if shade else []:
            codes[art & (image[:, :, :3] == color).all(axis=2)] = 0x4000 | entry
    cels = {}
    for name, (top, bottom, pictures) in rows.items():
        for i, (left, right, x, y) in enumerate(pictures):
            ys, xs = np.nonzero(codes[top:bottom, left:right])
            if name.startswith("turn") and i == 3:
                x = left + int(round(xs[ys < ys.min() + 14].mean()))  # Seen from ahead, the helmet over the soldier's place: there it is mirrored, and it jumped by twice what was off.
            cels[name, i] = (left + int(xs.min()) - x, top + int(ys.min()) - y, codes[top + ys.min():top + ys.max() + 1, left + xs.min():left + xs.max() + 1].copy())
    cels["blank", 0] = 0, 0, np.zeros((1, 1), np.uint16)
    return cels


def bubbles():
    """Each around the middle of its box, whose bottom is where they leave from."""
    image = np.array(Image.open(SOLDIERS["walter"][0]).convert("RGBA"))
    cels = {}
    for name, (top, bottom, count, pitch) in BUBBLES.items():
        back = image[top + 1, 9, :3]
        for i in range(count):
            left = 7 + i * pitch
            box = image[top:bottom, left:left + pitch - 2]
            art = ~(box[:, :, :3] == back).all(axis=2) & ~(box[:, :, :3] == BACK).all(axis=2)
            if art.any():
                cels[name, i] = (-(pitch // 2) + 1, top - bottom, japanese.codes_of(box, art))
            else:
                cels[name, i] = (0, 0, np.zeros((1, 1), np.uint16))
    return cels


def bomb():
    """What they throw there, in its 11 pictures of a turn, on what its bottom stands on: from the player's clip of 2026-12-24, as none of the sheets has it."""
    image = np.array(Image.open(BOMB).convert("RGBA"))
    size, cels = image.shape[0], {}
    for i in range(image.shape[1] // size):
        box = image[:, i * size:(i + 1) * size]
        cels["bomb", i] = (-size // 2, -size + 2, japanese.codes_of(box, ~(box[:, :, :3] == BOMB_BACK).all(axis=2)))
    # And the jet that their tank gives as it leaves, from where the soldier stands, which is under its cell.
    if os.path.exists(JET):
        image = np.array(Image.open(JET).convert("RGBA"))
        size = image.shape[0]
        for i in range(image.shape[1] // size):
            box = image[:, i * size:(i + 1) * size]
            art = ~(box[:, :, :3] == BOMB_BACK).all(axis=2)
            cels["jet", i] = (JET_PLACE[0], JET_PLACE[1], japanese.codes_of(box, art)) if art.any() else (0, 0, np.zeros((1, 1), np.uint16))
    return cels


def sets_of(cels):
    sets = {}
    for name, i in cels:
        sets.setdefault(name, []).append((name, i))
    sets["dies"] = sets.pop("die") + sets.pop("dead")
    for name in ("bore2", "bore3", "bore4"):
        if name in sets:
            sets["bore"] = sets["bore"] + sets.pop(name)
    return sets


def main():
    there = [tag for tag in SOLDIERS if by_shape.ready(SOLDIERS[tag][0], os.path.join(ROOT, "build", f"{tag}_scuba.bin"), os.path.abspath(__file__), f"{tag}, under water")]
    if not there:
        return
    round_them = bubbles() if os.path.exists(SOLDIERS["walter"][0]) else {}
    if os.path.exists(BOMB):
        round_them |= bomb()
    for tag, (sheet, _, module) in SOLDIERS.items():
        if not os.path.exists(sheet):
            continue
        cels = cut(tag) | round_them
        made = fat.Fat(cels, module)
        made.write(os.path.join(ROOT, "build", f"{tag}_scuba.bin"), lists_of(module), module.ANIMATIONS_AT, {}, sets_of(cels), f"{tag}, under water")
        if "--preview" in sys.argv:
            preview(cels, made, sys.argv[sys.argv.index("--preview") + 1].replace(".", f"_{tag}.", 1))


def preview(cels, made, out):
    """Each lie of the body, its legs under each row of what goes over them, around the point where the soldier stands."""
    rows = [(kind, lie) for lie in "i21034" for kind in ("a", "b", "sh", "kn", "gr", "h", "hf", "hg", "hr", "hk", "turn", "turnh")] + [("arrive", ""), ("bore", ""), ("die", ""), ("dead", ""), ("bubbles", "")]
    names = {"ai": "still"}
    rows = [(names.get(kind + lie, kind + lie), kind, lie) for kind, lie in rows if (names.get(kind + lie, kind + lie), 0) in cels]
    w, h = 66, 58
    sheet = np.zeros((h * ((len(rows) + 1) // 2), w * 40, 3), np.uint8)
    sheet[:] = (40, 60, 110)
    for row, (name, kind, lie) in enumerate(rows):
        for i in range(min(20, sum(1 for n, _ in cels if n == name))):
            x0, y0 = i * w + 24 + (row % 2) * 20 * w, (row // 2) * h + 48
            legs = [("L" + lie, 0 if lie == "i" else (4, 5, 6, 7, 8, 17, 16, 15, 14, 13)[i % 10])] if lie and not kind.startswith("turn") else []
            for key in legs + [(name, i)]:
                left, top, picture = cels[key]
                for y, x in zip(*np.nonzero(picture)):
                    py, px = y0 + top + y, x0 + left + x
                    if 0 <= py < sheet.shape[0] and 0 <= px < sheet.shape[1]:
                        sheet[py, px] = made.color(int(picture[y, x]))
    Image.fromarray(sheet).save(out)
    print(out, " ".join(name for name, _, _ in rows))


if __name__ == "__main__":
    main()
