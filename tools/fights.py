"""The fights of a level, read from the ROM: where the camera stays until everyone who comes is beaten. For tools/spawns.py, which puts enemies of the
player's own in them, and for the editor, which shows them.

A fight is a record of type 0x6B in a level's script: its words are the camera's x and y, how far it can go to each side, and where its own script is,
from the level's. In that one opcode 8 makes someone, 6 waits for some frames and 5 for a group's count: `81 00 99 A0` is count[1] == 0, and
`81 02 9A A0` count[1] < 2. A wave is what goes up to where it waits for a group, so what comes after the last one, as the prisoners, is the prize.

  python -I tools/fights.py [mission:part ...]    lists them
"""
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = 0x08000000
LEVELS, MISSIONS = 0x0809CB04, 0x083CD2D0
SCRIPTS, SCRIPTS_END = 0x083D0000, 0x083E1000
LOCK, SPAWNS, WAITS, LOOSE_ROCK = 0x6B, 8, 5, 0xB7  # The rock of Mission 3's water, whose record has no words of its own.
GROUPS = 12  # The counts, at 0x030047D0.
_rom = None


def rom():
    global _rom
    if _rom is None:
        with open(os.path.join(ROOT, "rom", "MSA.gba"), "rb") as file:
            _rom = file.read()
    return _rom


def u8(at):
    return rom()[at - BASE]


def u16(at):
    return struct.unpack_from("<H", rom(), at - BASE)[0]


def s16(at):
    return struct.unpack_from("<h", rom(), at - BASE)[0]


def u32(at):
    return struct.unpack_from("<I", rom(), at - BASE)[0]


def level_of(mission, part):
    return u16(u32(u32(MISSIONS + mission * 4) + 4) + part * 0x24 + 2)


def script_of(level):
    return u32(LEVELS + level * 0x24 + 8)


def records(level):
    """What a level's script asks for: (address, group, type, x, y, its words). By going over all the bytes, as following its sections misses some."""
    starts = sorted({script_of(other) for other in range(102)} | {SCRIPTS_END})
    at = script_of(level)
    if not SCRIPTS <= at < SCRIPTS_END:
        return []
    end, found = next(start for start in starts if start > at), []
    while at < end - 10:
        length = u8(at + 1)
        if u8(at) == SPAWNS and (0x0C <= length <= 0x40 and u16(at + 8) in range(1, 0xE0) or length == 0x0A and u16(at + 8) == LOOSE_ROCK) and -64 <= s16(at + 4) < 3100 and -64 <= s16(at + 6) < 2100:
            found.append((at, u8(at + 2), u16(at + 8), s16(at + 4), s16(at + 6), [u16(at + 10 + 2 * k) for k in range((length - 10) // 2)]))
            at += length
        else:
            at += 1
    return found


def fights_of(level, listed=None):
    """A level's fights, from left to right. Each has the box that the GBA's picture can go over in it, its waves and the addresses of its prize's
    records. A wave is where it starts in the script, where it waits for its group and which that is, and the addresses of who comes."""
    found = []
    for address, _, kind, _, _, words in listed if listed is not None else records(level):
        if kind != LOCK or len(words) < 5:
            continue
        at = script_of(level) + words[4]
        waves, start, waits, who = [], at, [], []
        for _ in range(400):
            opcode, length = u8(at), u8(at + 1)
            if opcode >= 0x80 or length == 0:
                break
            if opcode == WAITS:
                waits.append(at)
            elif waits:
                waves.append(wave(start, waits, who))
                start, waits, who = at, [], []
            if opcode == SPAWNS:
                who.append(at)
            at += length
        if waits:
            waves.append(wave(start, waits, who))
            who = []
        # Right before it, what it asks: how many of this part's fights are over, which is one more in a group that stays (type 0xCF, of the prize).
        before = [u8(address - 8 + k) for k in range(8)]
        needs = (before[2] - 0x80, before[3]) if before[:2] == [0x0A, 8] and 0x80 <= before[2] < 0x80 + GROUPS and before[4] == 0x99 else None
        found.append({"at": address, "needs": needs, "box": [words[0], words[1], 240 + words[2], 160 + words[3]], "waves": [one for one in waves if one], "prize": who, "end": at})
    return sorted(found, key=lambda one: one["box"][0])


def done_before(level, x, y):
    """For one who starts at a place: the group and how many of it say that the fights on the way there are over, or else the next one never starts."""
    listed = fights_of(level)
    inside = lambda fight: fight["box"][0] <= x <= fight["box"][0] + fight["box"][2] and fight["box"][1] - 64 <= y <= fight["box"][1] + fight["box"][3]
    next_one = next((fight for fight in listed if inside(fight)), None) or next((fight for fight in listed if fight["box"][0] + fight["box"][2] > x), None)
    return next_one["needs"] if next_one and next_one["needs"] else (0, 0)


def wave(start, waits, who):
    # Several in a row are one: what one more enemy holds best is one that waits for a count to be 0, as that for less than 2 goes on with one left.
    waits = [at for at in waits if 0x80 <= u8(at + 4) < 0x80 + GROUPS]
    if not waits:
        return None
    at = next((at for at in reversed(waits) if (u8(at + 5), u8(at + 6)) == (0, 0x99)), waits[-1])
    return {"from": start, "to": at, "group": u8(at + 4) - 0x80, "who": who}


def main():
    parts = [tuple(map(int, one.split(":"))) for one in sys.argv[1:]] or [(mission, part) for mission, count in enumerate((6, 4, 10, 6, 26, 50)) for part in range(count)]
    for mission, part in parts:
        for number, fight in enumerate(fights_of(level_of(mission, part)), 1):
            print(f"{mission}:{part} fight {number}, box {fight['box']}")
            for which, one in enumerate(fight["waves"], 1):
                print(f"  wave {which}: {one['from']:08X} to {one['to']:08X}, group {one['group']}:", " ".join(f"{u16(at + 8):02X}" for at in one["who"]) or "those already there")


if __name__ == "__main__":
    sys.exit(main())
