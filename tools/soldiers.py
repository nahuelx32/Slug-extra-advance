"""The common soldier's throws and what he throws, from the player's sheet, for src/mods/soldiers.cpp: build/soldiers.bin.

art/sprites/soldados/soldados arrojables y otros.png has titles over its rows: THROWING GRENADE on his feet and on the ground, THROWING ROLLING BOMB,
THROWING PENCIL ROCKET, LAYING MINE, PRONING, CRAWLING and STANDING, a soldier facing left. Many of them are the GBA's own (0x086138D8), pixel by pixel,
which says where each row goes. His uniform and skin are kept as entries of his palette, as the game has him in green, yellow, blue and red; what he holds
has the sheet's colors.

art/sprites/soldados/standar 01.png, "Rebel grunt", in the same way, has nearly all the rest: standing, chatting, scared, running, stopping, shuffling, running away,
taking cover, turning, jumping, crouching, in panic and the knife, on the ground and in the air. What it lacks of the GBA's, its steps up and down a slope and its look
with a hand over the eyes, is in a third one, art/sprites/soldados/soldado watching.png. How he comes out of a door (0 to 5) and of somewhere else (92 to 96) is in none,
and stays the game's. Not used: the grunt's 12 frames of sneaking and 12 of turning, which the GBA has no moves for (its turn lasts two steps), and the three that the
sheet calls unused, the knife with his mouth open.

Under each, what he throws: the grenade at five angles of a quarter of a turn in three colors, the bomb at eight, the pencil rocket in three ways with its
fire, the mine as it spins until it lies, and how the grenade and the mine blow up. The rest of what he does, as walking, is not in it and stays the game's.

  python -I tools/soldiers.py [--anchors] [--preview OUT.png]
"""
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
SHEET = os.path.join(ROOT, "art", "sprites", "soldados", "soldados arrojables y otros.png")
GRUNT = os.path.join(ROOT, "art", "sprites", "soldados", "standar 01.png")
WATCHING = os.path.join(ROOT, "art", "sprites", "soldados", "soldado watching.png")
TARGET = os.path.join(ROOT, "build", "soldiers.bin")
FRAMES, ANIMATIONS, PALETTE, FRAME_COUNT = 0x086138D8, 0x086009D0, 0x006, 0x86
BACK = (153, 217, 234)
SHADES = ((248, 248, 232), (232, 240, 136), (168, 176, 88), (112, 120, 40), (72, 72, 0), (24, 24, 0), (248, 224, 136), (208, 160, 88), (144, 104, 40), (64, 32, 0))
# The soldier's rows: top, bottom, where they end to the right, how many frames.
ROWS = {"throw": (21, 64, 600, 16), "roll": (186, 228, 375, 10), "pencil": (264, 314, 661, 16), "mine": (391, 434, 545, 12), "prone": (602, 634, 407, 8),
        "crawl": (651, 668, 197, 4), "low": (685, 728, 700, 15), "stand": (745, 781, 292, 8)}
GRUNT_ROWS = {"idle": (44, 83, 121, 4), "chat": (102, 142, 519, 4), "shrug": (146, 186, 519, 4), "point": (190, 229, 519, 4), "scared": (246, 290, 519, 11),
              "run": (308, 349, 519, 12), "stop": (366, 405, 519, 4), "shuffle": (422, 461, 519, 7), "away": (534, 574, 519, 12), "cover": (591, 634, 519, 4),
              "quick": (709, 748, 519, 2), "quick2": (752, 791, 519, 2), "jump": (808, 853, 519, 7), "leap": (857, 898, 519, 10), "duck": (915, 951, 519, 2),
              "crouch": (955, 982, 519, 4), "panic": (999, 1026, 519, 2), "knife": (1043, 1081, 519, 12),
              "air": (1122, 1168, 519, 8), "slash": (1172, 1221, 519, 4), "lands": (1225, 1267, 519, 3)}
# What he throws. The grenade: each one's box, without what flies off it, and the middle of its body, in the first row of three.
GRENADE = ((2, 17, 10, 79), (18, 34, 26, 79), (35, 51, 43, 79), (52, 75, 67, 79), (76, 96, 88, 80))
GRENADE_ROWS = {"grenade": (67, 87, 0), "grenadeb": (112, 132, 45), "grenadeo": (90, 110, 23)}  # As it is, blue and orange.
BALL = (232, 247, 5, 18, 8)
BALL_UP = 8  # Its place is the floor under it: the GBA turns it around its middle, so much over that.
# The rocket going straight, down and up: top, bottom, and the row that is on its place.
ROCKETS = {"rocket": (318, 332, 326), "rocketdn": (336, 354, 348), "rocketup": (358, 374, 364)}
ROCKET_LEFTS = (5, 42, 77, 112, 149, 185)
ROCKET_LEFTS_STRAIGHT = (5, 42, 79, 115, 152, 188)
# The mine spinning, ten a turn and lower at each one, then nearly flat, and lying with its light on and off.
MINE_ROWS = ((437, 451, 10), (455, 471, 10), (475, 489, 10), (494, 507, 3))
MINE_OPENS = (509, 525, 7)  # And as it rises before it goes off.
MINE_LIT = ((437, 448, 192, 219), (437, 448, 221, 248))
PUFF = (136, 169, (5, 42, 79, 115, 151, 186, 221, 256), 32)
PILLAR = (528, 585, ((5, 49), (54, 98), (103, 142), (147, 187), (192, 233), (238, 280), (285, 329), (334, 380), (385, 431), (436, 482)))

r = japanese.r
LISTS = {
    0x06: [r("stand", 6, 6), r("prone", 0, 0), r("prone", 1, 1), r("prone", 1, 1), r("prone", 2, 2), r("prone", 2, 2), r("prone", 3, 3), r("prone", 4, 4), r("prone", 5, 5)],
    0x07: [r("prone", 6, 7)], 0x08: [r("mine", 0, 0), r("mine", 1, 2), r("mine", 3, 4), r("mine", 5, 9), r("mine", 10, 11)],
    0x09: [r("throw", 0, 0), r("throw", 1, 2), r("throw", 3, 4), r("throw", 5, 6), r("throw", 7, 7), r("throw", 8, 9), r("throw", 10, 11), r("throw", 12, 12), r("throw", 13, 13),
           r("throw", 14, 15)],
    0x0A: [r("low", 0, 3), r("low", 4, 6), r("low", 7, 8), r("low", 9, 10), r("low", 11, 11), r("low", 12, 13), r("low", 14, 14)],
    0x0B: [r("low", 4, 6), r("low", 7, 8), r("low", 9, 10), r("low", 11, 11)],
    0x0C: [r("roll", 0, 2), r("roll", 3, 4), r("roll", 5, 6), r("roll", 7, 8), r("roll", 9, 9)],
    0x0D: [r("pencil", 0, 2), r("pencil", 3, 4), r("pencil", 5, 5), r("pencil", 6, 7), r("pencil", 8, 9), r("pencil", 10, 11), r("pencil", 12, 12), r("pencil", 13, 13), r("pencil", 14, 15)],
    0x0E: [r("stand", 2, 3), r("stand", 4, 4), r("stand", 5, 5), r("stand", 6, 6)], 0x0F: [r("stand", 0, 1), r("stand", 2, 3), r("stand", 4, 4), r("stand", 5, 5), r("stand", 6, 7)],
    0x17: [r("crawl", i, i) for i in range(4)],
}

# The last wait of an animation that does not go round has one picture if he can stay in it, as falling (0x22): the game plays it again and again.
GRUNT_LISTS = {
    0x02: [r("stop", 0, 1), r("stop", 2, 3), r("idle", 0, 0), r("idle", 1, 1), r("idle", 0, 0)],
    0x03: [r("idle", 0, 0), r("idle", 1, 1), r("idle", 2, 3), r("idle", 2, 2) + r("idle", 1, 1)],
    0x04: [r("crouch", 0, 0), r("crouch", 1, 1), r("crouch", 2, 3), r("crouch", 2, 2) + r("crouch", 1, 1)], 0x05: [r("duck", 1, 1)],
    0x10: [r("chat", 0, 1), r("chat", 2, 3)], 0x11: [r("shrug", 0, 0), r("shrug", 1, 1), r("shrug", 2, 3) + r("shrug", 3, 3) + r("shrug", 2, 2), r("shrug", 1, 1)],
    0x12: [r("point", 0, 0), r("point", 1, 1)] * 2 + [r("point", 2, 3), r("point", 1, 1)] * 5, 0x13: [r("point", 0, 0), r("point", 1, 1), r("point", 2, 3), r("point", 1, 1)],
    0x14: [r("quick", 0, 1)], 0x15: [r("scared", i, i) for i in (0, 1, 2, 3, 4, 1, 2, 3, 4, 3, 4, 5, 6, 7, 8, 9, 10, 5, 6, 7, 1)] + [r("quick2", 0, 0)],
    0x16: [r("jump", 6, 6) + r("jump", 5, 5), r("jump", 4, 4)], 0x19: [r("idle", 1, 1), r("idle", 2, 2), r("jump", 0, 0), r("idle", 2, 2), r("idle", 1, 1)],
    0x1A: [r("shuffle", 5, 5) + r("shuffle", 4, 4), r("shuffle", 3, 3) + r("shuffle", 2, 2), r("shuffle", 1, 1) + r("shuffle", 0, 0)],
    0x1D: [r("shuffle", 0, 1), r("shuffle", 2, 3), r("shuffle", 4, 5)],
    0x20: [r("idle", 1, 1), r("idle", 0, 0), r("stop", 2, 2), r("stop", 0, 0)], 0x22: [r("jump", 1, 3), r("jump", 4, 6) + r("jump", 5, 5), r("jump", 4, 4)],
    0x24: [r("cover", 0, 1), r("cover", 3, 3) + r("cover", 2, 2)], 0x2A: [r("panic", 0, 0), r("panic", 1, 1)],
    0x18: [r("crawl", 0, 0)], 0x25: [r("air", 0, 0), r("air", 1, 6), r("air", 7, 7)], 0x26: [r("slash", 0, 0), r("slash", 1, 1), r("slash", 2, 2)],
    0x27: [r("lands", 0, 2) + r("knife", 11, 11) * 2, r("knife", 10, 10) + r("knife", 9, 9), r("knife", 8, 8) + r("knife", 7, 7), r("knife", 4, 4) + r("knife", 3, 3), r("knife", 1, 1) + r("knife", 0, 0)],
    0x28: [r("knife", 0, 2), r("knife", 3, 3) + r("knife", 3, 6), r("knife", 7, 8), r("knife", 9, 10), r("knife", 11, 11), r("knife", 10, 10) + r("knife", 9, 9),
           r("knife", 8, 8) + r("knife", 7, 7), r("knife", 4, 4) + r("knife", 3, 3), r("knife", 1, 1) + r("knife", 0, 0)],
}
WATCHING_ROWS = {"down": (24, 70, 235, 6), "up": (74, 120, 235, 6), "watch": (157, 195, 235, 5)}
WATCHING_LISTS = {
    0x1B: [r("up", 5, 5) + r("up", 4, 4), r("up", 3, 3) + r("up", 2, 2), r("up", 1, 1) + r("up", 0, 0)], 0x1C: [r("down", 0, 1), r("down", 2, 3), r("down", 4, 5)],
    0x1E: [r("up", 0, 1), r("up", 2, 3), r("up", 4, 5)], 0x1F: [r("down", 0, 1), r("down", 2, 3), r("down", 4, 5)],
    0x29: [r("watch", 0, 1), r("watch", 2, 3), r("watch", 4, 4) + r("watch", 3, 3), r("watch", 2, 2)],
}
# These by the frame of the GBA, as they go round and round: running, running away, and coming down from a leap into a run.
RUN = {6 + i: r("run", 2 * i, 2 * i + 1) for i in range(6)}
AWAY = {0x53 + i: r("away", 2 * i, 2 * i + 1) for i in range(6)}
GRUNT_ROUNDS = {0x00: RUN, 0x01: RUN, 0x23: AWAY}
LEAP = [r("leap", 0, 2), r("leap", 3, 5) + r("leap", 6, 6) * 4, r("leap", 7, 7) + r("leap", 8, 8) * 5 + r("leap", 9, 9)]  # The first three of 0x21, and then it runs.


def opened(path):
    """A sheet's pixels that are drawn, their colors, and the same with the soldier's own as entries of his palette."""
    image = np.array(Image.open(path).convert("RGBA"))
    art = (image[:, :, 3] >= 128) & ~(image[:, :, :3] == BACK).all(axis=2)
    own = japanese.codes_of(image, art)
    codes = own.copy()
    for entry, shade in enumerate(SHADES, 1):
        codes[art & (image[:, :, :3] == shade).all(axis=2)] = 0x4000 | entry
    return art, own, codes


def cut(cels, art, codes, rows, rom):
    for name, (top, bottom, right, count) in rows.items():
        here = np.zeros_like(art)
        here[top:bottom, :right] = art[top:bottom, :right]
        boxes = soldier_deaths.pieces_of(here, top, bottom)
        if len(boxes) != count:
            sys.exit(f"soldiers: {name} has {len(boxes)} frames and not {count}: {boxes}")
        natives.place_row(cels, name, boxes, [codes[b:d, a:c] for a, b, c, d in boxes], rom)


def main():
    if not os.path.exists(SHEET):
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("soldiers: no sheet, nothing written")
        return
    art, own, codes = opened(SHEET)
    rom = {n: natives.rom_frame(n, table=FRAMES) for n in range(6, FRAME_COUNT) if n not in (0x65, 0x6A, 0x6B)}
    soldier_deaths.JOIN_GAP = 0
    cels = {}
    cut(cels, art, codes, ROWS, rom)
    lists, rounds = dict(LISTS), {}
    if os.path.exists(GRUNT):
        art_too, _, codes_too = opened(GRUNT)
        knife = {n: natives.rom_frame(n, table=FRAMES) for n in range(0x89, 0x92)}
        cut(cels, art_too, codes_too, GRUNT_ROWS, {**rom, **knife})
        lists.update(GRUNT_LISTS)
        rounds = GRUNT_ROUNDS

    if os.path.exists(WATCHING):
        art_too, _, codes_too = opened(WATCHING)
        cut(cels, art_too, codes_too, WATCHING_ROWS, rom)
        lists.update(WATCHING_LISTS)

    def piece(top, bottom, left, right, x, y):
        """What is drawn in a box, from the point x, y of the sheet."""
        ys, xs = np.nonzero(art[top:bottom, left:right])
        y0, y1, x0, x1 = top + int(ys.min()), top + int(ys.max()) + 1, left + int(xs.min()), left + int(xs.max()) + 1
        return x0 - x, y0 - y, own[y0:y1, x0:x1]

    sets = {}
    for name, (top, bottom, down) in GRENADE_ROWS.items():
        quarter = [piece(top, bottom, left, right, x, y + down) for left, right, x, y in GRENADE]
        # From up to the left, and down from there: the first quarter upside down, and the other half the same turned around.
        half = quarter + [(x, -(y + p.shape[0]), p[::-1]) for x, y, p in quarter[3:0:-1]]
        whole = half + [(-(x + p.shape[1]), -(y + p.shape[0]), p[::-1, ::-1]) for x, y, p in half]
        for i, picture in enumerate(whole):
            cels[name, i] = picture
        sets[name] = r(name, 0, len(whole) - 1)
    top, bottom, left, apart, count = BALL
    for i in range(count):
        cels["ball", i] = piece(top, bottom, left + i * apart, left + i * apart + 16, left + i * apart + 7, top + 7 + BALL_UP)
    sets["ball"] = r("ball", 0, count - 1)
    for name, (top, bottom, y) in ROCKETS.items():
        for i, left in enumerate(ROCKET_LEFTS_STRAIGHT if name == "rocket" else ROCKET_LEFTS):
            cels[name, i] = piece(top, bottom, left, left + 33, left + 16, y)
        # It sways: straight, a little up, straight, a little down, its fire flickering.
        sets[name] = [(name, i) for i in (0, 1, 2, 3, 0, 1, 4, 5)]
    for name, rows in (("spin", MINE_ROWS), ("opens", (MINE_OPENS,))):
        pictures = []
        for top, bottom, count in rows:
            low = top + int(np.nonzero(art[top:bottom, 5:5 + 18 * count].any(axis=1))[0].max()) + 1
            for i in range(count):
                left = 5 + i * 18
                pictures.append(piece(top, bottom, left, left + 17, left + 8, low))
        for i, picture in enumerate(pictures):
            cels[name, i] = picture
        sets[name] = r(name, 0, len(pictures) - 1)
    for i, (top, bottom, left, right) in enumerate(MINE_LIT):
        x, y, picture = piece(top, bottom, left, right, 0, 0)
        cels["lit", i] = (-(picture.shape[1] // 2), -picture.shape[0], picture)
    sets["lit"] = r("lit", 0, 1)
    top, bottom, lefts, width = PUFF
    for i, left in enumerate(lefts):
        cels["puff", i] = piece(top, bottom, left, left + width, left + width // 2, bottom)
    sets["puff"] = r("puff", 0, len(lefts) - 1)
    top, bottom, cells = PILLAR
    for i, (left, right) in enumerate(cells):
        cels["pillar", i] = piece(top, bottom, left, right, (left + right) // 2, bottom)
    sets["pillar"] = r("pillar", 0, len(cells) - 1)
    sets["look"] = r("watch", 0, 4) if ("watch", 0) in cels else []  # For lookouts.cpp, which plays it slower than the game would.

    used, index, slots = [], {}, {}

    def cel(key):
        if key not in index:
            index[key] = len(used)
            used.append(cels[key])
        return index[key]

    def by_frame(number, frames):
        return [frames[w[1][0][1]] for w in natives.waits(number, ANIMATIONS) if w[1]]

    for number, frames in rounds.items():
        lists[number] = by_frame(number, frames)
    if rounds:
        lists[0x21] = LEAP + by_frame(0x21, {**RUN, 0x25: [], 0x26: r("leap", 5, 6), 0x27: r("leap", 7, 8)})[3:]
    for number, frames in lists.items():
        shown = [w for w in natives.waits(number, ANIMATIONS) if w[1]]
        if len(frames) != len(shown):
            sys.exit(f"soldiers: animation {number:X} shows {len(shown)} frames, and has {len(frames)} lists: {[(hex(d[0][1]), l) for _, d, l in shown]}")
        for keys, (places, _, length) in zip(frames, shown):
            for at in places:
                slots[at] = (length, [cel(key) for key in keys])
    japanese.write(TARGET, used, slots, {name: [cel(key) for key in keys] for name, keys in sets.items()})
    print(f"soldiers: {len(used)} frames, {len(slots)} places in the game's animations")
    if "--preview" in sys.argv:
        colors = sprite_art.palette_with_changes(PALETTE)
        painted = {}
        for key, (left, top, picture) in cels.items():
            picture = picture.copy()
            for entry in range(1, 16):
                picture[picture == (0x4000 | entry)] = sprite_art.color_code(tuple(int(v) for v in colors[entry][:3]))
            painted[key] = (left, top, picture)
        japanese.preview(sys.argv[sys.argv.index("--preview") + 1], painted)


if __name__ == "__main__":
    main()
