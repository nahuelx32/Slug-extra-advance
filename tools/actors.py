#!/usr/bin/env python3
"""Where actors are born and where they die, relative to the camera, during a walk through a level.

Start the game first: build/MetalSlugAdvanceRecomp.exe --config game.toml --tcp 19870
Then, with PYTHONPATH=tools: actors.py STATE FRAMES

Groups by the state function an actor was first seen in. An actor born and removed between two
samples is not seen: that is how a removal test that fires at birth looks, so look for what is
missing as well as for what is there.
"""
import collections
import struct
import sys

import dbg

PORT = 19870
LIFE = 0x02004948
POOL, POOL_SIZE, ACTOR_SIZE = 0x02004AE0, 128, 0xD0
FREE_STATE = 0x080040A9
EWRAM, IWRAM = 0x02000000, 0x03000000


def read(command, base, size):
    reply = dbg.request(PORT, {"cmd": command, "addr": f"0x{base:08X}", "len": size})
    if not reply.get("ok"):
        raise SystemExit(f"{command} failed: {reply}")
    return bytes.fromhex(reply["data"])


def live_actors(ewram):
    for i in range(POOL_SIZE):
        offset = POOL - EWRAM + i * ACTOR_SIZE
        state, = struct.unpack_from("<I", ewram, offset + 8)
        if state == FREE_STATE:
            continue
        body, = struct.unpack_from("<I", ewram, offset + 0xA4)
        x = y = None
        if EWRAM <= body < EWRAM + len(ewram):
            x, = struct.unpack_from("<h", ewram, body - EWRAM + 0x16)
            y, = struct.unpack_from("<h", ewram, body - EWRAM + 0x1A)
        yield POOL + i * ACTOR_SIZE, state, x, y


def report(title, groups):
    print(title)
    for state, spots in sorted(groups.items(), key=lambda item: -len(item[1])):
        xs = [x for x, _ in spots if x is not None]
        ys = [y for _, y in spots if y is not None]
        extent = f"x {min(xs)}..{max(xs)} y {min(ys)}..{max(ys)}" if xs else "no body"
        print(f"  {state:08x}: {len(spots):4d}  {extent}")


def main():
    state, frames = sys.argv[1], int(sys.argv[2])
    print(dbg.request(PORT, {"cmd": "savestate_load", "path": state}))
    dbg.run(PORT, 120)
    live = {}
    born = collections.defaultdict(list)
    died = collections.defaultdict(list)
    try:
        for f in range(frames):
            keys = "RIGHT"
            if f % 8 < 4:
                keys += "+B"
            if f % 64 < 12:
                keys += "+A"
            dbg.request(PORT, {"cmd": "write_mem", "addr": LIFE, "hex": "32"})
            dbg.run(PORT, 1, dbg.keyinput(keys))
            ewram = read("read_ewram", EWRAM, 0x10000)
            camera_x, camera_y = struct.unpack_from("<hxxh", read("read_iwram", 0x0300443A, 6))
            current = {}
            for actor, first_state, x, y in live_actors(ewram):
                relative = (None if x is None else x - camera_x, None if y is None else y - camera_y)
                known = live.get(actor)
                current[actor] = (known[0] if known else first_state, relative)
                if not known:
                    born[first_state].append(relative)
            for actor, (first_state, relative) in live.items():
                if actor not in current:
                    died[first_state].append(relative)
            live = current
    finally:
        print(dbg.request(PORT, {"cmd": "quit"}))
    report("Born, by first state, relative to the camera:", born)
    report("Died, by first state, at their last position:", died)


if __name__ == "__main__":
    main()
