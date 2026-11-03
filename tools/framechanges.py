#!/usr/bin/env python3
"""Count the pixels that change from each frame to the next, with no window.

Start the game first: build/MetalSlugAdvanceRecomp.exe --config game.toml --tcp 19870
Then, with PYTHONPATH=tools: framechanges.py STATE FRAMES [KEYS]

The game shows a new step of its logic every other frame, so in play every second number must be 0.
Anything else means a part of the picture moves out of step with the rest, which looks like shaking.
"""
import sys

import dbg

PORT = 19870


def screen():
    reply = dbg.request(PORT, {"cmd": "screenshot"})
    return int(reply["w"]), int(reply["h"]), bytes.fromhex(reply["data"])


def main():
    state, frames = sys.argv[1], int(sys.argv[2])
    keys = dbg.keyinput(sys.argv[3]) if len(sys.argv) > 3 else dbg.NONE
    dbg.request(PORT, {"cmd": "savestate_load", "path": state})
    try:
        before = screen()
        changes = []
        for _ in range(frames):
            frame = dbg.run(PORT, 1, keys)
            after = screen()
            width, height, raw = after
            bpp = len(raw) // (width * height)
            changes.append((frame, sum(raw[i:i + 3] != before[2][i:i + 3] for i in range(0, len(raw), bpp))))
            before = after
        print(" ".join(f"{frame}:{count}" for frame, count in changes))
        for parity in (0, 1):
            moved = sum(1 for frame, count in changes if frame % 2 == parity and count)
            print(f"{'even' if parity == 0 else 'odd'} frames with changes: {moved}")
    finally:
        dbg.request(PORT, {"cmd": "quit"})


if __name__ == "__main__":
    main()
