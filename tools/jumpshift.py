#!/usr/bin/env python3
"""Measure how far the background moves on screen during a jump, with no window.

Start the game first: build/MetalSlugAdvanceRecomp.exe --config game.toml --tcp 19870
Then, with PYTHONPATH=tools: jumpshift.py STATE [SETTLE_FRAMES] [WALK_FRAMES]

Compares each frame of a jump with the frame before it, in two parts of the picture: the sky area,
where only the far layer shows, and the lower part, where the level layer shows. For each it prints
the vertical shift that best aligns the two frames. A steady camera prints all zeros.
"""
import struct
import sys

import dbg

PORT = 19870
JUMP = 1 << 0
ALL_UP = 0x03FF


def screen():
    reply = dbg.request(PORT, {"cmd": "screenshot"})
    width, height = int(reply["w"]), int(reply["h"])
    raw = bytes.fromhex(reply["data"])
    bpp = len(raw) // (width * height)
    return width, height, bpp, raw


def row_key(frame, y, x0, x1):
    width, _, bpp, raw = frame
    start = y * width * bpp
    return raw[start + x0 * bpp:start + x1 * bpp]


def best_shift(before, after, y0, y1, x0, x1, reach=40):
    """The vertical shift of `after` against `before` with the most identical pixels."""
    height = before[1]
    best, best_score = 0, -1
    for shift in sorted(range(-reach, reach + 1), key=abs):
        score = 0
        for y in range(y0, y1, 2):
            shifted = y + shift
            if 0 <= shifted < height:
                a, b = row_key(before, y, x0, x1), row_key(after, shifted, x0, x1)
                score += sum(1 for i in range(0, len(a), 6) if a[i:i + 3] == b[i:i + 3])
        if score > best_score:
            best, best_score = shift, score
    return best


def main():
    state = sys.argv[1]
    settle = int(sys.argv[2]) if len(sys.argv) > 2 else 120
    walk = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    print(dbg.request(PORT, {"cmd": "savestate_load", "path": state}))
    try:
        dbg.run(PORT, settle)
        if walk:
            dbg.run(PORT, walk, dbg.keyinput("RIGHT"))
            dbg.run(PORT, 90)
        before = screen()
        print(f"size {before[0]}x{before[1]}")
        print("frame  far  level  camera_y")
        far_seen, level_seen = set(), set()
        for step in range(36):
            keys = ALL_UP & ~JUMP if step < 8 else ALL_UP
            dbg.run(PORT, 2, keys)
            after = screen()
            reply = dbg.request(PORT, {"cmd": "read_iwram", "addr": "0x0300443E", "len": 2})
            camera_y = struct.unpack("<h", bytes.fromhex(reply["data"]))[0]
            far = best_shift(before, after, 20, 90, 120, 310)
            level = best_shift(before, after, 150, 215, 120, 310)
            far_seen.add(far)
            level_seen.add(level)
            print(f"{step * 2:5d}  {far:3d}  {level:5d}  {camera_y}")
        print(f"far layer moved {max(far_seen) - min(far_seen)} rows, level layer {max(level_seen) - min(level_seen)}")
    finally:
        print(dbg.request(PORT, {"cmd": "quit"}))


if __name__ == "__main__":
    main()
