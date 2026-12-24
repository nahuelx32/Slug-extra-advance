"""What the fat soldiers fire and throw, and the dust they raise, for src/mods/fat_weapons.cpp and fat_bombs.cpp: build/fat_fx.bin.

Most is in the player's sheet of effects, art/sprites/fx.png, Gussprint's, in the rows its titles call big or have no title for; the explosions are of
explosiones.png and its copy in other colors, the flames of the lamp of explosiones completo.png, Gussprint's too, and the smoke at the gun and the flames are the ROM's own frames. Which is which, and where each goes, was
measured in the player's clip of Metal Slug X of 2026-12-23: tools/fat_fx_tables.py has the numbers. What no sheet has is cut from that clip, in
art/sprites/gordo, and can be painted over:
  bala pistola.png        the pistol's bullet.
  enemy chaser.png        the enemy chaser's missile at 32 angles, 60 by 60 each, with a short flame and a long one: fx.png has it only level, and this is that one turned.
  piedra grande.png       the big stone, 8 poses, and its dust, 32 by 32 each.
  iron lizard paso.png    one step of the big iron lizard's walk.
"land" is the dust as they land, art/sprites/polvo al caer.png, which no sheet has either: by what nine landings on different grounds have alike. Cells of
120 by 34 on green, the soldier's column at 60 and the floor's row at 16.

A set whose pictures go each at its own place has those places from one point, most times the soldier's column and the row of the feet, so that the game only
says where that point is.

  python -I tools/fat_fx.py [--preview OUT.png]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import japanese  # noqa: E402  Which puts Pillow and numpy in reach.
import numpy as np  # noqa: E402
import fat_fx_tables as T  # noqa: E402
import sprite_art  # noqa: E402
from PIL import Image  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TARGET = os.path.join(ROOT, "build", "fat_fx.bin")
ART = os.path.join(ROOT, "art", "sprites")
FX, SPLASHES, BLASTS, OTHER_BLASTS = "fx.png", os.path.join("vehiculos", "Metal Slug.png"), "explosiones.png", "paleta alternativa explosion.png"
FIRE = "explosiones completo.png"
BULLET, MISSILE, STONE, STEP = (os.path.join("gordo", name) for name in ("bala pistola.png", "enemy chaser.png", "piedra grande.png", "iron lizard paso.png"))
DUST = "polvo al caer.png"
SHEETS = (FX, BLASTS, OTHER_BLASTS, BULLET, MISSILE, FIRE, STONE, STEP, DUST)
DUST_CELL, DUST_AT, DUSTS = (120, 34), (60, 16), 6
GREEN, BRIGHT_GREEN, MAGENTA, GRAY = (0, 248, 0), (0, 255, 0), (255, 0, 255), (192, 192, 192)
BLUES = ((0, 0, 248), (0, 0, 255))  # Behind the waves of the lasers.
BACKS = (GREEN, BRIGHT_GREEN, MAGENTA, GRAY)

SMOKE_FRAMES, SMOKE_PALETTE, SMOKE_AHEAD, SMOKE_UP = 0x086F4D54, 0x02E, 186, 197  # The GBA's for the smoke at the gun: ten from each, the second for up.

# The lasers. The sheet has them paler than the game: each color, and those that only some pictures have otherwise, by ball or wave.
LASER_COLORS = {(176, 48, 0): (176, 40, 0), (224, 88, 0): (224, 48, 0), (248, 144, 64): (248, 100, 0), (248, 176, 96): (248, 160, 24), (248, 216, 136): (248, 208, 72), (248, 240, 200): (248, 248, 128)}
REDDER = {(224, 88, 0): (248, 0, 0), (176, 48, 0): (136, 0, 0)}
LASER_BALLS = {1: REDDER, 2: REDDER, 3: REDDER, 5: REDDER, 6: {(224, 88, 0): (248, 0, 0)}}
LASER_WAVES = {4: {(248, 176, 96): (248, 0, 0)}}
BIG_LASER_BALLS = {1: {(176, 48, 0): (240, 0, 0)}, 2: {(176, 48, 0): (240, 0, 0)}, 3: {(248, 144, 64): (248, 0, 0)}, 6: {(224, 88, 0): (248, 0, 0)}}
DOT_COLORS = {"W": (248, 248, 248), "1": (248, 240, 200), "2": (248, 216, 136), "3": (248, 176, 96), "5": (224, 88, 0), "6": (176, 48, 0)}
SPARK_YELLOWS = {248: (248, 248, 128), 184: (208, 176, 40), 136: (150, 120, 60)}  # By the red of the sheet's.

images = {}


def sheet(name):
    if name not in images:
        images[name] = np.array(Image.open(os.path.join(ART, name)).convert("RGBA"))
    return images[name]


def piece(name, box, turn=0, mirror=False, upside=False, backs=BACKS, colors=None):
    """The codes of a box of a sheet, without its back, turned so many quarters to the left, then mirrored, then upside down."""
    x0, y0, x1, y1 = box
    part = sheet(name)[y0:y1, x0:x1].copy()
    art = part[:, :, 3] >= 128
    for back in backs:
        art &= (part[:, :, :3] != back).any(axis=2)
    if colors:
        was = part[:, :, :3].copy()
        for old, new in colors.items():
            part[(was == old).all(axis=2), :3] = new
    codes = np.rot90(japanese.codes_of(part, art), turn)
    codes = codes[:, ::-1] if mirror else codes
    return codes[::-1] if upside else codes


def smaller(codes, width, height):
    """A picture with some of its rows and columns left out, as the Neo Geo makes them smaller."""
    rows, columns = ((np.arange(size) + 0.5) * was / size for size, was in zip((height, width), codes.shape))
    return codes[rows.astype(int)][:, columns.astype(int)]


def tight(left, top, codes):
    ys, xs = np.nonzero(codes)
    if not len(ys):
        sys.exit("fat_fx: an empty picture")
    a, b, c, d = int(xs.min()), int(ys.min()), int(xs.max()) + 1, int(ys.max()) + 1
    return left + a, top + b, codes[b:d, a:c]


def upside_down(cel):
    left, top, codes = cel
    return left, -(top + codes.shape[0]), codes[::-1]


def together(cels):
    """Several as one, the last in front."""
    left, top = min(c[0] for c in cels), min(c[1] for c in cels)
    right, bottom = max(c[0] + c[2].shape[1] for c in cels), max(c[1] + c[2].shape[0] for c in cels)
    out = np.zeros((bottom - top, right - left), dtype=np.uint16)
    for x, y, codes in cels:
        here = out[y - top:y - top + codes.shape[0], x - left:x - left + codes.shape[1]]
        here[codes != 0] = codes[codes != 0]
    return left, top, out


NOTHING = (0, 0, np.zeros((1, 1), dtype=np.uint16))
used, sets = [], {}


def add(name, cels, steps=None, after=None):
    """A set. For an effect that plays by itself, a step a picture, which shows its second one first: after says how many steps it shows nothing before."""
    if len(name) > 8:
        sys.exit(f"fat_fx: the name {name} is too long")
    first = len(used)
    used.extend(cels)
    frames = [first + i for i in (steps if steps is not None else range(len(cels)))]
    if after is not None:
        if NOTHING_AT[0] is None:
            NOTHING_AT[0] = len(used)
            used.append(NOTHING)
        frames = [NOTHING_AT[0]] * (after + 1) + frames
    sets[name] = frames


NOTHING_AT = [None]


def guns():
    bullet = lambda turn, upside: piece(BULLET, (2, 2, 13, 8), turn, upside=upside)
    add("pstl", [(-5, -3, bullet(0, False))])
    add("pstlup", [(-3, -6, bullet(1, False))])
    add("pstldn", [(-3, -6, bullet(1, True))])
    add("hmgball", [(-x, -y, piece(FX, box)) for box, (x, y) in zip(T.MACHINE_BALL, T.MACHINE_BALL_MID)])
    add("oval", [(-o[6], -o[7], piece(FX, o[:4], o[4], o[5])) for o in T.OVAL])


def shotguns():
    for name, boxes, ahead, up in (("fsht", T.SHOTGUN, T.SHOTGUN_AHEAD, T.SHOTGUN_UP), ("bsht", T.BIG_SHOTGUN, T.BIG_SHOTGUN_AHEAD, T.BIG_SHOTGUN_UP)):
        level = [(25 + a, -u, piece(FX, box)) for box, a, u in zip(boxes, ahead, up)]
        above = [(33 - u, -47 - a - (box[2] - box[0]), piece(FX, box, 1)) for box, a, u in zip(boxes, ahead, up)]
        below = [(41 - u, -14 + a, piece(FX, box, 1, upside=True)) for box, a, u in zip(boxes, ahead, up)]
        # From the first step of the shot on: two with nothing, of which the second has the whole screen white.
        for suffix, cels in (("", level), ("up", above), ("dn", below)):
            add(name + suffix, cels, T.SHOTGUN_STEPS, 2)


def smoke_at_the_gun():
    import natives
    frames = lambda first: [natives.rom_frame(first + i, SMOKE_PALETTE, SMOKE_FRAMES)[2] for i in range(10)]
    add("launch", [(left, -up, codes) for (left, up), codes in zip(T.LAUNCH_AHEAD, frames(SMOKE_AHEAD))])
    above = frames(SMOKE_UP)
    add("launchup", [(left, -up, codes) for (left, up), codes in zip(T.LAUNCH_UP, above)])
    add("launchdn", [(left, -up, codes[::-1]) for (left, up), codes in zip(T.LAUNCH_DOWN, above)])


def rockets():
    add("rocket", [(-x, -y, piece(FX, box)) for box, (x, y) in zip(T.ROCKET, T.ROCKET_POINT)])
    big = []
    for i, box in enumerate(T.BIG_ROCKET):
        dx, dy = T.BIG_ROCKET_MIDDLE.get(i, (0, 0))
        big.append((round(dx - (box[2] - box[0]) / 2), round(dy - (box[3] - box[1]) / 2), piece(FX, box)))
    add("bigrckt", big)
    add("puff", [(-((box[2] - box[0]) // 2), -((box[3] - box[1]) // 2), piece(FX, box)) for box in T.PUFF])
    add("rcktboom", [(T.ROCKET_BOOM_AT[i][0], -T.ROCKET_BOOM_AT[i][1], piece(OTHER_BLASTS, T.ROCKET_BOOM[i])) for i in sorted(T.ROCKET_BOOM_AT)],
        [sorted(T.ROCKET_BOOM_AT).index(i) for i in T.ROCKET_BOOM_STEPS], 0)
    add("chaser", [tight(-30, -30, piece(MISSILE, (60 * n, 60 * long, 60 * n + 60, 60 * long + 60))) for n in range(32) for long in range(2)])
    at = sorted(T.CHASER_BOOM_AT)
    add("chsrboom", [(T.CHASER_BOOM_AT[i][0], -T.CHASER_BOOM_AT[i][1], piece(BLASTS, T.CHASER_BOOM[i], colors=T.CHASER_BOOM_COLORS)) for i in at], [at.index(i) for i in T.CHASER_BOOM_STEPS], 0)


def lizard():
    # Thrown, its middle is 12 over the point that lands.
    add("lizball", [(left, -12 - up, piece(FX, box)) for box, (left, up) in zip(T.LIZARD_BALL, T.LIZARD_BALL_AT)])
    step = sheet(STEP)
    walk = [piece(FX, box) for box in T.LIZARD_WALK] + [piece(STEP, (0, 0, step.shape[1], step.shape[0]))]
    add("lizwalk", [(left, -up, codes) for codes, (left, up) in zip(walk, T.LIZARD_WALK_AT)])
    add("lizlook", [(left, -up, piece(FX, box)) for box, (left, up) in zip(T.LIZARD_LOOK, T.LIZARD_LOOK_AT)])
    add("lizlie", [(left, -up, piece(FX, box)) for box, (left, up) in zip(T.LIZARD_LIE, T.LIZARD_LIE_AT)])
    pixels = np.array(Image.open(sprite_art.SHEET).convert("RGB"))
    art = (pixels != pixels[0, 0]).any(axis=2) & (pixels != 0).any(axis=2)
    blue = {name: sprite_art.lizard_blue(sprite_art.cut_set(name, pixels, art, sprite_art.SETS[name]), sprite_art.SETS[name]["flash"]) for name in T.LIZARD_BLAST}
    blast = []
    for step_of in range(max(len(steps) for steps in T.LIZARD_BLAST.values())):
        parts = []
        for name, steps in T.LIZARD_BLAST.items():
            if step_of < len(steps) and steps[step_of]:
                frame, ahead, up = steps[step_of]
                left, top, _, _, codes = blue[name][frame]
                parts.append((ahead + left, top - up, codes))
        blast.append(together(parts))
    add("lizblast", blast, None, 0)


def shells():
    add("drop", [(-(11 + i), -(box[3] - box[1]), piece(FX, box)) for i, box in enumerate(T.DROP)])
    add("shlblast", [(b[4], -b[5], piece(BLASTS, b[:4])) for b in T.SHELL_BLAST], None, 0)
    # By a point 12 behind its nose, as down it goes that far into the floor before it blows up.
    add("shell", [(12 - (box[2] - box[0]), -8, piece(FX, box)) for box in T.SHELL])
    add("shellup", [(-8, -12, piece(FX, box, 1)) for box in T.SHELL])
    add("shelldn", [(-8, 12 - (box[2] - box[0]), piece(FX, box, 1, upside=True)) for box in T.SHELL])


def bombs():
    add("bomb", [(-6 - x, -6 - y, piece(FX, box, mirror=True)) for box, (x, y) in zip(T.BOMB, T.BOMB_CORNER)])
    add("bmbblast", [(left, -up, piece(BLASTS, box)) for box, (left, up) in zip(T.BOMB_BLAST, T.BOMB_BLAST_AT)], [i for i, n in enumerate(T.BOMB_BLAST_STEPS) for _ in range(n)], 0)
    add("lamp", [(-x, -y, piece(FX, box)) for box, (x, y) in zip(T.LAMP, T.LAMP_POINT)])
    # Nine flames, 16 apart, those further from the middle 3 steps later each, and the first one 2 after the lamp breaks. The game makes the first three on the
    # step after that and the rest 2 steps later each, and each of these is played from when its own is made.
    flames = [piece(FIRE, box) for box in T.LAMP_FIRE]
    flames[:len(T.LAMP_FIRE_SMALLER)] = [smaller(codes, *size) for codes, size in zip(flames, T.LAMP_FIRE_SMALLER)]
    fire = [(left, -up, codes) for codes, (left, up) in zip(flames, T.LAMP_FIRE_AT)]
    steps = list(range(6)) + [i for i in range(6, 30) for _ in range(2)]
    first = len(used)
    for away in range(5):
        if away == 0:
            add("fire0", fire, steps, 1)
        else:
            sets[f"fire{away}"] = [NOTHING_AT[0]] * (4 + away) + [first + i for i in steps]
    add("bigstone", [tight(-16, -16, piece(STONE, (32 * i, 0, 32 * i + 32, 32))) for i in range(8)])
    add("bigdust", [tight(-18, -24, piece(STONE, (32 * i, 32, 32 * i + 32, 64))) for i in range(12)], None, 0)


def dots(rows, upside):
    out = np.zeros((len(rows), len(rows[0])), dtype=np.uint16)
    for y, row in enumerate(rows):
        for x, letter in enumerate(row):
            if letter != ".":
                out[y, x] = sprite_art.color_code(LASER_COLORS.get(DOT_COLORS[letter], DOT_COLORS[letter]))
    return out[::-1] if upside else out


def lasers():
    """All from the soldier's column and feet, but what is at the floor, from the row of the beam's end. A wave is the first of those that go on every 16."""
    colors = lambda others, i: {**LASER_COLORS, **others.get(i, {})}
    # Of each one: its pictures; the row of the sheet its axis is on, with the feet at 176; where the ball ends ahead; how far each ball and wave is off the axis;
    # up, down and at the floor, how it is turned, the sheet's row that its left is counted from and which way, and where it starts; and the ends.
    for name, balls, waves, rings, reds, wave_reds, axis, ends, off_ball, off_wave, root, up, down, ring, far, points in (
            ("las", T.LASER_BALL, T.LASER_WAVE, T.LASER_RING, LASER_BALLS, LASER_WAVES, 3113 + 176, [34] * 6 + [33, 33], [0, 0, 0, 1, 1, 1, 1, 1], [0, 0, -1, 1, 1, 1, 2, 2], 34,
             ((1, True, False), lambda b, o: 3276 - b[3] - o, -55, 1), ((3, False, False), lambda b, o: 3284 - b[3] - o, -7, 1),
             ((3, False, False), lambda b: 3311 - b[3], (30, 31, 30, 30, 30, 31)), (lambda b: -3247 + b[1] + (b[2] > 247), (15, 15, 14, 15)), T.LASER_DOTS),
            ("bls", T.BIG_LASER_BALL, T.BIG_LASER_WAVE, T.BIG_LASER_RING, BIG_LASER_BALLS, {}, 3173 + 176, [41] * 7 + [37], [0, 0, 0, 0, 1, 1, 1, 1], [0, -4, 1, 0, 1, 1, 1, 1], 41,
             ((1, False, False), lambda b, o: -3316 + b[1] + o, -64, 0), ((1, False, True), lambda b, o: -3308 + b[1] + o, 2, 0),
             ((1, False, True), lambda b: -3346 + b[1], (40, 41, 41, 41, 41, 41)), (lambda b: -3308 + b[1] + 1, (33, 33, 33, 29)), T.BIG_LASER_DOTS)):
        wave_of = [0, 1, 2, 3, 4, 5, 7 if name == "las" else 6, 7]
        shorter = [0] * 6 + ([1, 1] if name == "las" else [0, 4])
        blue = BACKS + BLUES
        add(name + "b", [(ends[i] - (b[2] - b[0]), b[1] - axis + off_ball[i], piece(FX, b, colors=colors(reds, i))) for i, b in enumerate(balls)])
        add(name + "w", [(root, waves[w][1] - axis + off_wave[w], piece(FX, waves[w], backs=blue, colors=colors(wave_reds, w))) for w in wave_of])
        for way, (pose, left, start, _) in (("u", up), ("d", down)):
            turn, mirror, upside = pose
            cels, tiles = [], []
            for i, b in enumerate(balls):
                codes = piece(FX, b, turn, mirror, upside, colors=colors(reds, i))
                cels.append((left(b, off_ball[i]), start + shorter[i] if way == "u" else start - codes.shape[0] - shorter[i], codes))
                if i >= 6:
                    tiles.append(tight(7 if way == "u" else 15, start - 16 if way == "u" else start, dots(points[i - 6], way == "d")))
                else:
                    off = off_wave[i] if name == "las" or i < 4 else 0
                    tiles.append((left(waves[i], off), start - 16 if way == "u" else start, piece(FX, waves[i], turn, mirror, upside, backs=blue, colors=colors(wave_reds, i))))
            add(name + "b" + way, cels)
            add(name + "w" + way, tiles)
        turn, mirror, upside = ring[0]
        add(name + "ring", [(ring[1](b), -ring[2][i], piece(FX, b, turn, mirror, upside, backs=(GRAY,))) for i, b in enumerate(rings)])
        add(name + "far", [(far[0](balls[i]), -far[1][i - 4], piece(FX, balls[i], 1, colors=colors(reds, i))) for i in range(4, 8)])
    sparks = []
    for color in range(4):  # Red, green, blue and yellow, as they all change each step.
        for box in T.LASER_SPARK:
            reds_of = {tuple(int(v) for v in c) for c in sheet(FX)[box[1]:box[3], box[0]:box[2], :3].reshape(-1, 3)} - set(BACKS)
            change = {c: (c, (0, c[0], 0), (0, 0, c[0]), SPARK_YELLOWS[min(SPARK_YELLOWS, key=lambda r: abs(r - c[0]))])[color] for c in reds_of}
            sparks.append((0, 0, piece(FX, box, upside=True, colors=change)))
    add("spark", sparks)


def flames():
    rom = sprite_art.flame_shot_sets()
    for name, source in (("tongue", "tongue"), ("cloud", "cloud"), ("tongueup", "tongueup"), ("cloudup", "cloudup"), ("bigcloud", "bigcloud"), ("bigcldup", "bigcldup")):
        add(name, rom[source])
    for name, source in (("tonguedn", "tongueup"), ("clouddn", "cloudup"), ("bigclddn", "bigcldup")):
        add(name, [upside_down(cel) for cel in rom[source]])
    for name, boxes in (("ball", T.FLAME_BALL), ("bball", T.BIG_FLAME_BALL)):
        add(name, [(0, 0, piece(FX, box)) for box in boxes])
        add(name + "up", [(0, 0, piece(FX, box, 1)) for box in boxes])
        add(name + "dn", [(0, 0, piece(FX, box, 3)) for box in boxes])


def preview(out):
    rows, y = [], 0
    for name, frames in sets.items():
        cels = [used[i] for i in dict.fromkeys(frames)][:40]
        height = max(c[2].shape[0] for c in cels) + 4
        rows.append((name, cels, y, height))
        y += height
    image = Image.new("RGB", (max(sum(c[2].shape[1] + 3 for c in cels) for _, cels, _, _ in rows), y), (70, 90, 130))
    for _, cels, top, _ in rows:
        x = 0
        for _, _, codes in cels:
            rgb = np.stack([(codes & 31) << 3, (codes >> 5 & 31) << 3, (codes >> 10 & 31) << 3], axis=2).astype(np.uint8)
            image.paste(Image.fromarray(rgb), (x, top), Image.fromarray(((codes != 0) * 255).astype(np.uint8)))
            x += codes.shape[1] + 3
    image.save(out)
    print(out, image.size, [row[0] for row in rows])


def main():
    missing = [name for name in SHEETS if not os.path.exists(os.path.join(ART, name))]
    if missing:
        if os.path.exists(TARGET):
            os.remove(TARGET)
        print("fat_fx: nothing written, as there is no", ", ".join(missing))
        return
    w, h = DUST_CELL
    add("land", [tight(-DUST_AT[0], -DUST_AT[1], piece(DUST, (i * w, 0, (i + 1) * w, h))) for i in range(DUSTS)], None, 0)
    for part in (guns, shotguns, smoke_at_the_gun, rockets, lizard, shells, bombs, lasers, flames):
        part()
    japanese.write(TARGET, used, {}, sets)
    print(f"fat_fx: {len(used)} pictures in {len(sets)} sets")
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1])


if __name__ == "__main__":
    main()
