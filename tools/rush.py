#!/usr/bin/env python3
"""Rush through a part of the game with no window, to find camera locks that never end.

Start the game going straight to that part:
  MSA_DISABLE=arcade_life MSA_WARP=3:0 build/MetalSlugAdvanceRecomp.exe --config game.toml --save-path <temp> --tcp 19870
Then, with PYTHONPATH=tools: rush.py [--state STATE] [--steps N] [--patience N]

Walks right, keeps the player and the tank alive, and finishes every enemy that counts in a group of the
level's script (see kActorGroup in src/mods/view.cpp) as soon as it is in view. A fight waits for its group to
die, so one still locked after that holds actors the player could never reach: it prints them, from the camera.
Prints each lock and each new world. "LOCK NEVER ENDS" is the line to look for.
"""
import argparse
import struct
import sys

import dbg

PORT = 19870
POOL, COUNT, SIZE, FREE = 0x02004AE0, 128, 0xD0, 0x080040A9
LIFE = 0x02004948
TANK_STATE = 0x0801D1CD
LOCK_RULES = 0x03002648
LAYERS = 0x03002BB0
# Scripts, locks, the way out of a room and the player's vehicle count in groups too, or are not enemies.
NOT_ENEMIES = {0x00, 0x3C, 0x6B, 0x70, 0xCF}
ROUTE = "run:820 tap:START run:90 tap:START run:120 tap:A run:120 tap:A run:150 tap:A run:180"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--state")
    parser.add_argument("--steps", type=int, default=1500)
    parser.add_argument("--patience", type=int, default=300)
    args = parser.parse_args()
    session = dbg.Session(PORT)

    def iw(addr, size):
        return bytes.fromhex(session.request({"cmd": "read_iwram", "addr": f"0x{addr:08X}", "len": size})["data"])

    def ew(addr, size):
        return bytes.fromhex(session.request({"cmd": "read_ewram", "addr": f"0x{addr:08X}", "len": size})["data"])

    def world():
        for i in range(3):
            base = LAYERS + i * 0x82C
            layer_id = struct.unpack("<h", iw(base + 0xC, 2))[0]
            width, height, ratio = struct.unpack("<HHH", iw(base + 0x81A, 6))
            if 0 <= layer_id <= 2 and ratio == 0x100:
                return width, height
        return 0, 0

    try:
        if args.state:
            session.request({"cmd": "savestate_load", "path": args.state})
        else:
            for command in ROUTE.split():
                op, _, arg = command.partition(":")
                if op == "run":
                    session.run(int(arg))
                else:
                    session.run(6, dbg.keyinput(arg))
                    session.run(6)
            session.run(200)
        locked_since = None
        last_world = None
        locks = 0
        reported = False
        for step in range(args.steps):
            camera_x = struct.unpack("<h", iw(0x0300443A, 2))[0]
            camera_y = struct.unpack("<h", iw(0x0300443E, 2))[0]
            size = world()
            if size != last_world and size[0] > 0:
                print(f"step {step}: world {size[0]}x{size[1]} camera {camera_x},{camera_y}")
                last_world = size
            locked = struct.unpack("<I", iw(0x03004434, 4))[0] == LOCK_RULES
            if locked and locked_since is None:
                locked_since = step
                locks += 1
                reported = False
            elif not locked and locked_since is not None:
                print(f"step {step}: lock at camera {camera_x},{camera_y} ended after {(step - locked_since) * 4} frames")
                locked_since = None
            data = ew(POOL, COUNT * SIZE)
            writes = [{"cmd": "write_mem", "addr": LIFE, "hex": "32"}]
            holders = []
            # A room narrower than the view shows more on each side, from the camera.
            view_left = (size[0] - 320) // 2 - camera_x if size[0] < 320 else -40
            view_right = view_left + 320
            for i in range(COUNT):
                base = i * SIZE
                state = struct.unpack_from("<I", data, base + 8)[0]
                if state == FREE:
                    continue
                kind = struct.unpack_from("<H", data, base + 4)[0]
                if state == TANK_STATE:
                    writes.append({"cmd": "write_mem", "addr": POOL + base + 0xA8, "hex": "6400"})
                if data[base + 0xC5] > 0x0B or kind in NOT_ENEMIES:
                    continue
                body = struct.unpack_from("<I", data, base + 0xA4)[0]
                if not 0x02000000 <= body < 0x02040000:
                    continue
                x = struct.unpack("<h", ew(body + 0x16, 2))[0] - camera_x
                y = struct.unpack("<h", ew(body + 0x1A, 2))[0] - camera_y
                holders.append(f"{kind:02X}/group {data[base + 0xC5]:X} state {state:08X} at {x},{y}")
                if view_left <= x <= view_right and step % 8 == 0:
                    # Out of its group, and its next state just removes it (0x0802EC30).
                    counter = 0x030047D0 + data[base + 0xC5]
                    writes.append({"cmd": "write_mem", "addr": counter, "hex": f"{max(iw(counter, 1)[0] - 1, 0):02x}"})
                    writes.append({"cmd": "write_mem", "addr": POOL + base + 0xC5, "hex": "ff"})
                    writes.append({"cmd": "write_mem", "addr": POOL + base + 8, "hex": struct.pack("<I", 0x0802EC31).hex()})
            session.batch(writes)
            if locked_since is not None and step - locked_since > args.patience and not reported:
                print(f"step {step}: LOCK NEVER ENDS at camera {camera_x},{camera_y}: counters {iw(0x030047D0, 12).hex(' ')}; {holders}")
                reported = True
            keys = "B" if locked_since is not None else "RIGHT+B"
            if step % 16 < 3:
                keys += "+A"
            session.run(4, dbg.keyinput(keys))
        player = struct.unpack("<I", ew(0x020048A0 + 0xA4, 4))[0]
        player_x, player_y = struct.unpack("<h", ew(player + 0x16, 2))[0], struct.unpack("<h", ew(player + 0x1A, 2))[0]
        print(f"{locks} locks; ended in world {last_world} at camera {camera_x},{camera_y}, player {player_x},{player_y}{', LOCKED' if locked_since is not None else ''}")
    finally:
        print(session.request({"cmd": "quit"}))


if __name__ == "__main__":
    main()
