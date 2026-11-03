#!/usr/bin/env python3
"""Measure how many frames a button takes to change the picture, with no window.

Start the game first: build/MetalSlugAdvanceRecomp.exe --config game.toml --tcp 19870
Then, with PYTHONPATH=tools: inputlag.py STATE [KEYS] [SETTLE_FRAMES]

Plays the same frames twice from a state, with and without the button, starting on both kinds of frame, as
the game only reads buttons every other frame. The game is deterministic, so the first frame that differs
is the first one the button reached. A result of 1 is the frame right after pressing. This covers the game
alone: the time to read the key on the host and to show the frame on the monitor comes on top.
"""
import sys

import dbg

PORT = 19870
FRAMES = 12


def capture(state, settle, keys):
    dbg.request(PORT, {"cmd": "savestate_load", "path": state})
    dbg.run(PORT, settle)
    frames = []
    for _ in range(FRAMES):
        dbg.run(PORT, 1, keys)
        frames.append(dbg.request(PORT, {"cmd": "screenshot"})["data"])
    return frames


def main():
    state = sys.argv[1]
    names = sys.argv[2] if len(sys.argv) > 2 else "B"
    settle = int(sys.argv[3]) if len(sys.argv) > 3 else 120
    try:
        for start in (settle, settle + 1):
            idle = capture(state, start, dbg.NONE)
            pressed = capture(state, start, dbg.keyinput(names))
            first = next((i + 1 for i in range(FRAMES) if idle[i] != pressed[i]), None)
            print(f"{names} pressed after frame {start}: first change on frame {first}")
    finally:
        dbg.request(PORT, {"cmd": "quit"})


if __name__ == "__main__":
    main()
