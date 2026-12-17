"""The soldier on a motorbike, from the player's sheet, for src/mods/bikers.cpp: build/bikers.bin.

art/sprites/soldados/moto.png is the rip by The Huntress and The Mad Soldier of all the arcade's bikers, facing left. The GBA's one (0x0869CA70, 20 frames)
is made of two of them: its frames have the same shape, pixel by pixel, as those of the "Thunder Moto" riding, speeding up, stopping and waiting, and of the
"Mikka Horn" on one wheel and as he jumps off. The sheet has the rider's green uniform apart, the "Rebel layer" of Metal Slug X, which goes over the brown
one: where it goes is where its colors and the brown ones go one to one. So the bike has the sheet's colors, and the soldier the entries of the GBA's palette
for him, 020, which follow palettes.txt.

The bike that flies alone is at eight angles, 22.5 degrees apart, where the GBA turns one frame. And the red of a hit comes from the sheet's own sample.
Not used: the sidecars, the rider with a rocket on his back, pulling up and the explosions, which the GBA has nothing for.

  python -I tools/bikers.py [--preview OUT.png]
"""
import collections
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image

import japanese
import natives
import soldier_deaths
import sprite_art

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "art", "sprites", "soldados", "moto.png")
TARGET = os.path.join(ROOT, "build", "bikers.bin")
FRAMES, ANIMATIONS, PALETTE, FRAME_COUNT = 0x0869CA70, 0x086993B0, 0x020, 19
BACK = (153, 217, 234)
SHADES = ((248, 248, 232), (232, 240, 136), (168, 176, 88), (112, 120, 40), (72, 72, 0), (24, 24, 0), (248, 224, 136), (208, 160, 88), (144, 104, 40), (64, 32, 0))
# The rows: top, bottom, how many frames. Each of the bike's with the one of its rider's uniform.
BIKES = {"drive": ((28, 71, 3), (1600, 1638)), "speed": ((87, 132, 4), (1654, 1692)), "stop": ((148, 194, 4), (1708, 1751)), "wait": ((210, 255, 2), (1766, 1812)),
         "wheelie": ((2053, 2103, 3), (2273, 2310)), "eject": ((2119, 2171, 5), (2325, 2372))}
ALONE = (2189, 2247, 8)
TURN = 22.5  # Degrees to the right from each of those to the next. The second is the GBA's, straight up.
DUST = (2418, 2438, 5, 34, 32, 8)  # Top and ground, the first box's left, how far apart, how wide, how many. The gray one, of the first Metal Slug.
DUST_AHEAD, DUST_BACK = 8, (112, 146, 190)  # Where a box's left side goes, by the GBA's four, and its color.
# The sample in its colors and the same one hit.
PLAIN, HIT = (186, 2598, 248, 2650), (309, 2598, 371, 2650)

r = japanese.r
LISTS = {
    0x00: [r("drive", 0, 1), r("drive", 2, 2) + r("drive", 1, 1)], 0x01: [r("drive", 0, 1), r("drive", 2, 2) + r("drive", 1, 1)],
    0x02: [r("speed", 0, 1), r("speed", 2, 3), r("stop", 0, 1), r("stop", 2, 3), r("wait", 1, 1)],
    0x05: [r("rider", 0, 1), r("rider", 2, 3), r("rider", 4, 5), r("rider", 6, 6)], 0x06: [r("rider", 7, 7)],
    0x08: [r("dust", 2 * i, 2 * i + 1) for i in range(4)],
}


def codes_of(image, art):
    codes = japanese.codes_of(image, art)
    for entry, shade in enumerate(SHADES, 1):
        codes[art & (image[:, :, :3] == shade).all(axis=2)] = 0x4000 | entry
    return codes


def uniform_place(bike, uniform):
    """Where the rider's uniform goes on a picture with the brown one: where each color of one falls on one color of the other. How many do, x, y."""
    best = (0.0, 0, 0)
    ys, xs = np.nonzero(uniform)
    for dy in range(-3, 4):
        for dx in range(bike.shape[1] - 8):
            inside = (ys + dy >= 0) & (ys + dy < bike.shape[0]) & (xs + dx < bike.shape[1])
            pairs = collections.defaultdict(collections.Counter)
            for over, under in zip(uniform[ys[inside], xs[inside]], bike[ys[inside] + dy, xs[inside] + dx]):
                if under:
                    pairs[int(over)][int(under)] += 1
            best = max(best, (sum(max(found.values()) for found in pairs.values()) / len(ys), dx, dy))
    return best


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("bikers: no sheet, nothing written")
        return
    image = np.array(Image.open(SHEET).convert("RGB"))
    art = ~(image == BACK).all(axis=2)
    own, codes = japanese.codes_of(image, art), codes_of(image, art)
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(FRAME_COUNT)}
    soldier_deaths.JOIN_GAP = 0

    def row(top, bottom, count, what):
        boxes = soldier_deaths.pieces_of(art, top, bottom)
        if len(boxes) != count:
            sys.exit(f"bikers: {what} has {len(boxes)} frames and not {count}: {boxes}")
        return boxes

    plain, hit = (own[b:d, a:c] for a, b, c, d in (PLAIN, HIT))
    reds = collections.defaultdict(collections.Counter)
    for before, after in zip(plain.ravel(), hit.ravel()):
        if before and after:
            reds[int(before)][int(after)] += 1
    reds = {before: found.most_common(1)[0][0] for before, found in reds.items()}

    def red(picture):
        out = picture.copy()
        for color in np.unique(picture):
            if color:
                out[picture == color] = reds.get(int(color), reds[max(reds)])
        return out

    cels, hits = {}, {}
    for name, ((top, bottom, count), (uniform_top, uniform_bottom)) in BIKES.items():
        boxes, uniforms = row(top, bottom, count, name), row(uniform_top, uniform_bottom, count, name + "'s uniform")
        pictures = [own[b:d, a:c] for a, b, c, d in boxes]
        placed = {}
        natives.place_row(placed, name, boxes, pictures, rom)
        for i, (a, b, c, d) in enumerate(uniforms):
            left, above, picture = placed[name, i]
            uniform = codes[b:d, a:c]
            share, dx, dy = uniform_place(picture, own[b:d, a:c])
            if share < 0.7:
                sys.exit(f"bikers: no place for the uniform {i} of {name}: {share:.2f}")
            if (name, i) == ("eject", 4):
                continue  # Off the bike already: only the uniform, below.
            whole = picture.copy()
            part = whole[dy:dy + uniform.shape[0], dx:dx + uniform.shape[1]]
            over = uniform[:part.shape[0], :part.shape[1]]
            part[over != 0] = over[over != 0]
            cels[name, i] = (left, above, whole)
            hits[name, i] = (left, above, red(picture))
    boxes = row(*ALONE, "the bike alone")
    left, above, straight = rom[0xA]
    for i, (a, b, c, d) in enumerate(boxes):
        # By its middle, which the bike turns around. bikers.cpp puts that where the GBA has it.
        cels["alone", i] = (-((c - a) // 2), -((d - b) // 2), own[b:d, a:c])
        hits["alone", i] = (*cels["alone", i][:2], red(own[b:d, a:c]))
    top, ground, first, apart, width, count = DUST
    for i in range(count):
        x = first + i * apart
        box = image[top:ground, x:x + width]
        solid = art[top:ground, x:x + width] & ~(box == DUST_BACK).all(axis=2)
        ys, xs = np.nonzero(solid)
        picture = np.where(solid, own[top:ground, x:x + width], 0)[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
        cels["dust", i] = (DUST_AHEAD + int(xs.min()), int(ys.min()) - (ground - top), picture)
    riders = {}
    for i, name in enumerate(("wheelie", "eject")):
        (_, _, count), (top, bottom) = BIKES[name]
        boxes = row(top, bottom, count, name)
        natives.place_row(riders, name, boxes, [codes[b:d, a:c] for a, b, c, d in boxes], {n: rom[n] for n in (9, 0xF, 0x10, 0x11, 0x12)})
    for i, key in enumerate(r("wheelie", 0, 2) + r("eject", 0, 4)):
        cels["rider", i] = riders[key]

    keys = list(hits) + [key for key in cels if key not in hits]
    used = [cels[key] for key in keys] + list(hits.values())
    slots = {}
    for number, frames in LISTS.items():
        for (places, _, length), shown in zip(natives.waits(number, ANIMATIONS), frames):
            for at in places:
                slots[at] = (length, [keys.index(key) for key in shown])
    sets = {"wheelie": 3, "eject": 4, "alone": 8}
    sets = {name: [keys.index((name, i)) for i in range(count)] for name, count in sets.items()}
    sets["hits"] = [len(keys) + i for i in range(len(hits))]  # In the order of the first ones, which are those that can be hit.
    japanese.write(TARGET, used, slots, sets)
    print(f"bikers: {len(used)} frames, {len(slots)} places in the game's animations")
    if "--preview" in sys.argv:
        colors = sprite_art.palette_with_changes(PALETTE)
        drawn = {}
        for key, (left, above, picture) in (*cels.items(), *(((name + " hit", i), cel) for (name, i), cel in hits.items())):
            picture = picture.copy()
            for entry in range(1, 16):
                picture[picture == (0x4000 | entry)] = sprite_art.color_code(tuple(int(v) for v in colors[entry][:3]))
            drawn[key] = (left, above, picture)
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], drawn)


if __name__ == "__main__":
    main()
