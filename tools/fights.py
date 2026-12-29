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
LOCK, SPAWNS, WAITS, ASKS, LOOSE_ROCK = 0x6B, 8, 5, 0x0A, 0xB7  # The rock of Mission 3's water, whose record has no words of its own.
EVERY_LEVEL = 136  # With the demos' and the developers' own, past the 102 of the missions, whose scripts lie among the others.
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
    """What a level's script asks for: (address, group, type, x, y, its words). Not what lies there and nobody asks for, as the fight that Mission 4
    part 1 lost, past the end of its script and with no lock that starts it: a Sarubia, a Melty Honey and a soldier, all at 16,16."""
    listed, (end, _) = scan(level), walked(level)
    asked = {at for fight in fights_of(level, listed) for at in [*fight["prize"], *(one for wave in fight["waves"] for one in wave["who"])]}
    return [one for one in listed if one[0] < end or one[0] in asked]


def walked(level):
    """Where a level's own list of things ends, before its fights' scripts, and what it asks before each: {address: (group, count)}, for those that want
    a count of a group to be a number. Usually it is 0 of the group of the thing itself, so that it is not there twice."""
    at, asks, last = script_of(level), {}, None
    if not SCRIPTS <= at < SCRIPTS_END:
        return at, asks
    at += 2
    while u8(at) < 0x80 and u8(at + 1) and (u8(at), u16(at + 2)) != (0, 0xFFFF):
        if u8(at) == ASKS:
            last = (u8(at + 2) - 0x80, u8(at + 3)) if 0x80 <= u8(at + 2) < 0x80 + GROUPS and u8(at + 4) == 0x99 else None
        elif u8(at) == SPAWNS:
            if last:
                asks[at] = last
            last = None
        at += u8(at + 1)
    return at, asks


def after_fights(level):
    """Those that only come with some of the part's fights over, and how many: {address: number}. Mission 2 part 0 has a Melty Honey back at its start,
    for who goes back there after two."""
    group = counted_in(level)
    return {at: number for at, (which, number) in walked(level)[1].items() if which == group and number and u16(at + 8) != LOCK} if group is not None else {}


def counted_in(level):
    """The group whose count is how many of a level's fights are over, or None."""
    return next((fight["needs"][0] for fight in fights_of(level) if fight["needs"]), None)


def scan(level):
    """All the records there are from a level's script to the next one, by going over all the bytes."""
    starts = sorted({script_of(other) for other in range(EVERY_LEVEL)} | {SCRIPTS_END})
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
    records, and where its script starts and all its orders. A wave is where it starts in the script, where it waits for its group and which that is, and the addresses of who comes."""
    found = []
    for address, _, kind, _, _, words in listed if listed is not None else scan(level):
        if kind != LOCK or len(words) < 5:
            continue
        at = script_of(level) + words[4]
        waves, start, waits, who, starts, orders = [], at, [], [], at, []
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
            orders.append((at, opcode))
            at += length
        if waits:
            waves.append(wave(start, waits, who))
            who = []
        # Right before it, what it asks: how many of this part's fights are over, which is one more in a group that stays (type 0xCF, of the prize).
        before = [u8(address - 8 + k) for k in range(8)]
        needs = (before[2] - 0x80, before[3]) if before[:2] == [0x0A, 8] and 0x80 <= before[2] < 0x80 + GROUPS and before[4] == 0x99 else None
        found.append({"at": address, "starts": starts, "orders": orders, "needs": needs, "box": [words[0], words[1], 240 + words[2], 160 + words[3]], "waves": [one for one in waves if one], "prize": who, "end": at})
    return sorted(found, key=lambda one: one["box"][0])


def zones(level):
    """Where the camera can go while the player is in each rectangle of a level: (the rectangle, the camera's), each x0, y0, x1, y1. See tools/zones.py."""
    at, found = u32(LEVELS + level * 0x24 + 0xC), []
    while s16(at + 4) != -1 and s16(at + 6) != -1:
        x, top, width, height, camera_x, camera_top, camera_width, camera_height = (s16(at + i * 2) for i in range(8))
        found.append(((x, top - height, x + width, top), (camera_x, camera_top - camera_height, camera_x + camera_width, camera_top)))
        at += 16
    return found


def camera_near(level, x, y):
    """The nearest place that the camera can be at, with the player in what it shows from there."""
    found = []
    for (x0, y0, x1, y1), (left, bottom, right, top) in zones(level):
        at_x, at_y = max(left, min(right, x)), max(bottom, min(top, y))
        if x0 < at_x + 240 and x1 > at_x and y0 < at_y + 160 and y1 > at_y:
            found.append((abs(at_x - x) + abs(at_y - y), at_x, at_y))
    return min(found)[1:] if found else (x, y)


def done_before(level, x, y, over=0):
    """For one who starts at a place: the group and how many of it say that the fights on the way there are over, or else the next one never starts. Or as
    many as asked."""
    if over and counted_in(level) is not None:
        return counted_in(level), over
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
