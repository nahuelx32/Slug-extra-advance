#!/usr/bin/env python3
"""Play a part of a level with no window and save a contact sheet of what the view shows.

Start the game going straight to that part, or load a state instead of the first level:
  MSA_WARP=3:0 build/MetalSlugAdvanceRecomp.exe --config game.toml --save-path <temp> --tcp 19870
Then, with PYTHONPATH=tools: tour.py OUT.png [--state STATE] [--step N] [--count N] [--keys KEYS]

Without --state it follows the route of a blank save (CLAUDE.md) until the level starts. It keeps the player
alive. It holds --keys, by default walking right, firing and jumping. When the camera stops moving, as in a fight,
it moves back and forth, firing to the front and up. Prints the camera for each picture; any new world in the
game's log tells where it went.
"""
import argparse
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
import dbg
from PIL import Image, ImageDraw

PORT = 19870
LIFE = 0x02004948
ROUTE = "run:820 tap:START run:90 tap:START run:120 tap:A run:120 tap:A run:150 tap:A run:180"


def grab(session):
    reply = session.request({"cmd": "screenshot"})
    width, height = int(reply["w"]), int(reply["h"])
    raw = bytes.fromhex(reply["data"])
    bpp = len(raw) // (width * height)
    return Image.frombytes("RGB" if bpp == 3 else "RGBA", (width, height), raw).convert("RGB")


def camera(session):
    data = bytes.fromhex(session.request({"cmd": "read_iwram", "addr": "0x03004438", "len": 8})["data"])
    return struct.unpack_from("<h", data, 2)[0], struct.unpack_from("<h", data, 6)[0]


def follow_route(session):
    for command in ROUTE.split():
        op, _, arg = command.partition(":")
        if op == "run":
            session.run(int(arg))
        else:
            session.run(6, dbg.keyinput(arg))
            session.run(6)
    session.run(200)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("out")
    parser.add_argument("--state")
    parser.add_argument("--step", type=int, default=60)
    parser.add_argument("--count", type=int, default=16)
    parser.add_argument("--keys", default="RIGHT")
    args = parser.parse_args()
    images = []
    session = dbg.Session(PORT)
    last_x, still, turn = None, 0, 0
    try:
        if args.state:
            print(session.request({"cmd": "savestate_load", "path": args.state}).get("ok"))
        else:
            follow_route(session)
        for index in range(args.count):
            for _ in range(args.step // 4):
                turn += 1
                if still > 30 and args.keys == "RIGHT":
                    keys = ("RIGHT", "UP+RIGHT", "LEFT", "UP+LEFT")[(turn // 24) % 4]
                    if turn % 64 == 0:
                        keys += "+R"
                else:
                    keys = args.keys
                if turn % 2 == 0:
                    keys += "+B"
                if turn % 16 < 3:
                    keys += "+A"
                session.request({"cmd": "write_mem", "addr": LIFE, "hex": "32"})
                frame = session.run(4, dbg.keyinput(keys))
                x, y = camera(session)
                still = still + 1 if x == last_x else 0
                last_x = x
            image = grab(session)
            ImageDraw.Draw(image).text((2, 212), f"{frame} cam {x},{y}", fill=(255, 255, 0))
            images.append(image)
            print(f"{index}: frame {frame} camera {x},{y}")
    finally:
        print(session.request({"cmd": "quit"}))
    width, height = images[0].size
    columns = 4
    rows = (len(images) + columns - 1) // columns
    sheet = Image.new("RGB", (columns * (width + 4), rows * (height + 4)), (255, 0, 255))
    for i, image in enumerate(images):
        sheet.paste(image, ((i % columns) * (width + 4), (i // columns) * (height + 4)))
    sheet.save(args.out)


if __name__ == "__main__":
    main()
