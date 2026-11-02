#!/usr/bin/env python3
"""Play through a level with no window, keeping the player alive by rewriting their life.

Start the game first: build/MetalSlugAdvanceRecomp.exe --config game.toml --tcp 19870
Then, with PYTHONPATH=tools: walk.py STATE FRAMES OUTDIR [SHOT_EVERY] [STATE_AT_JUMP]

Walks right firing and jumping. When the camera stops moving, as in a boss fight, it fires in turns
to the front and up, and moves back and forth. Saves a screenshot every SHOT_EVERY frames and on any
camera jump, which is what a new part of a level looks like; STATE_AT_JUMP saves a state 120 frames
after it (a relative path).
"""
import struct
import sys

import dbg

PORT = 19870
LIFE = 0x02004948
CAMERA = 0x03004438


def main():
    state, frames, outdir = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    every = int(sys.argv[4]) if len(sys.argv) > 4 else 600
    state_at_jump = sys.argv[5] if len(sys.argv) > 5 else None
    print(dbg.request(PORT, {"cmd": "savestate_load", "path": state}))
    dbg.run(PORT, 120)
    last_x = None
    still = 0
    try:
        for step in range(frames // 4):
            if still > 30:
                keys = ("RIGHT", "UP+RIGHT", "UP+LEFT", "UP+RIGHT")[(step // 32) % 4]
                if step % 2 == 0:
                    keys += "+B"
                if step % 16 == 0:
                    keys += "+A"
                if step % 64 == 0:
                    keys += "+R"
            else:
                keys = "RIGHT"
                if step % 2 == 0:
                    keys += "+B"
                if step % 16 < 3:
                    keys += "+A"
            dbg.request(PORT, {"cmd": "write_mem", "addr": LIFE, "hex": "32"})
            frame = dbg.run(PORT, 4, dbg.keyinput(keys))
            reply = dbg.request(PORT, {"cmd": "read_iwram", "addr": f"0x{CAMERA:08X}", "len": 8})
            _, camera_x, _, camera_y = struct.unpack("<hhhh", bytes.fromhex(reply["data"]))
            still = still + 1 if camera_x == last_x else 0
            if last_x is not None and abs(camera_x - last_x) > 64:
                print(f"frame {frame}: camera jumped from {last_x} to {camera_x}")
                dbg.shot(PORT, outdir, f"walk{frame}_jump")
                if state_at_jump:
                    dbg.run(PORT, 120)
                    print(dbg.request(PORT, {"cmd": "savestate_save", "path": state_at_jump}))
                    state_at_jump = None
            last_x = camera_x
            if step % (every // 4) == 0:
                dbg.shot(PORT, outdir, f"walk{frame}")
                print(f"frame {frame}: camera {camera_x},{camera_y}, still for {still * 4} frames")
    finally:
        print(dbg.request(PORT, {"cmd": "quit"}))


if __name__ == "__main__":
    main()
