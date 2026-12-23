"""The recruits of Mission 1, the young prisoners and those who run with a rifle, from the player's sheets, for src/mods/recruits.cpp: build/recruits.bin.

art/sprites/RECRUIT.png is Zollock's, the GBA's recruit with more of what he does, over a rip by Random Rebel Soldier and Mastermindjarlino, with the help
of Spriterminator and Division: credit in CREDITS.md. prisionero recluta.png is his salute. They have 29 of the GBA's 80 frames (0x087A09B0), in the same
colors, with those between them for walking and running. The rest, tied in all his ways, let go, the cage and the sack, is only of this game and stays as it
is, by the player's word. What the sheet has and this game never does, as firing the rifle or dying, is not used.

  python -I tools/recruits.py [--preview OUT.gif or OUT.png]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import by_shape
from by_shape import r

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET, SALUTE = (os.path.join(ROOT, "art", "sprites", name) for name in ("RECRUIT.png", "prisionero recluta.png"))
TARGET = os.path.join(ROOT, "build", "recruits.bin")
FRAMES_AT, ANIMATIONS_AT = 0x087A09B0, 0x0879257C

ROWS = {
    "run": (78, 147, [2, 69, 143, 217, 292, 366, 440, 513, 588, 661, 735, 809, 879], False),
    "walk": (575, 624, [360 + 60 * i for i in range(13)], True),
    "rifle": (578, 627, [0, 60, 120, 180], True), "armed": (970, 1019, [0, 60, 120, 180, 240, 300, 358], True),
}
SALUTE_ROWS = {"salute": (0, 42, [0, 26, 52, 86, 129, 181, 206, 228], False)}
FRAMES = {
    0x00: ("walk", 2), 0x01: ("walk", 4), 0x02: ("walk", 6), 0x03: ("walk", 8), 0x04: ("walk", 10), 0x05: ("walk", 0),
    0x26: ("run", 9), 0x27: ("run", 11), 0x28: ("run", 1), 0x29: ("run", 3), 0x2A: ("run", 5), 0x2B: ("run", 7),
    0x46: ("rifle", 0), 0x47: ("rifle", 1), 0x48: ("rifle", 2), 0x49: ("rifle", 2),
    0x4A: ("armed", 2), 0x4B: ("armed", 4), 0x4C: ("armed", 0), 0x4D: ("armed", 2), 0x4E: ("armed", 4), 0x4F: ("armed", 0),
}
SALUTE_FRAMES = {0x06 + i: ("salute", i) for i in range(7)}
WALK, RUN, ARMED = r("walk", 2, 11) + r("walk", 0, 1), r("run", 9, 11) + r("run", 0, 8), [r("armed", 2, 3), r("armed", 4, 5), r("armed", 0, 1)] * 2
# Those that are not here show the GBA's own frames one by one, those that the sheets have.
ANIMATIONS = {0x0E: WALK, 0x0F: WALK, 0x12: RUN, 0x16: ARMED}


def main():
    if not all(map(os.path.exists, (SHEET, SALUTE))):
        by_shape.ready("", TARGET, os.path.abspath(__file__), "recruits")
        return
    if not any(by_shape.ready(sheet, TARGET, os.path.abspath(__file__), "recruits") for sheet in (SHEET, SALUTE)):
        return
    cut = by_shape.Cut(SHEET, [(255, 174, 201), (105, 101, 139)], ROWS, FRAMES, FRAMES_AT, [(x, 78, x + 5, 150) for x in (64, 138, 212, 286, 361, 435, 508, 583, 656, 730, 804)])
    salute = by_shape.Cut(SALUTE, None, SALUTE_ROWS, SALUTE_FRAMES, FRAMES_AT)
    for one, other in ((cut.cels, salute.cels), (cut.scores, salute.scores), (cut.moves, salute.moves)):
        one.update(other)
    cut.write(TARGET, {n: ANIMATIONS.get(n) for n in range(0x17)}, ANIMATIONS_AT, {**FRAMES, **SALUTE_FRAMES}, {}, "recruits")
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        cut.animated(out, (-30, -50, 40, 14), 5, 3) if out.endswith(".gif") else cut.strips(out, None, (-30, -50, 40, 14))


if __name__ == "__main__":
    main()
