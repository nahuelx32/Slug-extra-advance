#!/usr/bin/env python3
"""Show what the view looks like all over a level, with no window, by holding the camera on a grid.

Start the game going straight to that part:
  MSA_WARP=3:0 build/MetalSlugAdvanceRecomp.exe --config game.toml --save-path <temp> --tcp 19870
Then, with PYTHONPATH=tools: scan.py OUTPREFIX [--step-x N] [--step-y N] [--settle N] [--per-sheet N]

Each picture is half size and laid out as in the world, with the top of the world first. The grid covers the
whole world, so it also shows places the game's camera never goes: judge them against tools/levelmap.py. The
player stands in the air at the height where the game keeps them, marked as on the ground for the view. Objects
of the level appear and act as the camera passes, but the camera does not obey their locks.
"""
import argparse
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
import dbg
from PIL import Image, ImageDraw

PORT = 19870
LIFE = 0x02004948
ACTOR_FLIP = 0x020048A0 + 0x27
BODY = 0x0200491C
CAMERA = 0x03004438
LAYERS = 0x03002BB0
ROUTE = "run:820 tap:START run:90 tap:START run:120 tap:A run:120 tap:A run:150 tap:A run:180"


def write32(addr, value):
    return {"cmd": "write_mem", "addr": addr, "hex": struct.pack("<I", value & 0xFFFFFFFF).hex()}


def world_size(session):
    """The size of the first layer that moves with the camera, as src/mods/view.cpp finds it."""
    for i in range(3):
        base = LAYERS + i * 0x82C
        layer_id = struct.unpack("<h", bytes.fromhex(session.request({"cmd": "read_iwram", "addr": f"0x{base + 0xC:08X}", "len": 2})["data"]))[0]
        width, height, ratio = struct.unpack("<HHH", bytes.fromhex(session.request({"cmd": "read_iwram", "addr": f"0x{base + 0x81A:08X}", "len": 6})["data"]))
        if 0 <= layer_id <= 2 and ratio == 0x100:
            return width, height
    return 0, 0


def grab(session):
    reply = session.request({"cmd": "screenshot"})
    width, height = int(reply["w"]), int(reply["h"])
    raw = bytes.fromhex(reply["data"])
    bpp = len(raw) // (width * height)
    return Image.frombytes("RGB" if bpp == 3 else "RGBA", (width, height), raw).convert("RGB")


def hold(session, x, y, frames):
    """Keep the camera at x, y (from the bottom of the world) and the player in its usual place in the picture."""
    flip = bytes.fromhex(session.request({"cmd": "read_ewram", "addr": f"0x{ACTOR_FLIP:08X}", "len": 1})["data"])[0]
    one_frame = [write32(CAMERA, x << 16), write32(CAMERA + 4, y << 16)]
    one_frame += [write32(BODY + offset, value << 16) for offset, value in
                  ((0x00, x + 120), (0x14, x + 120), (0x04, y + 32), (0x18, y + 32), (0x08, 0), (0x0C, 0))]
    one_frame += [{"cmd": "write_mem", "addr": LIFE, "hex": "32"},
                  {"cmd": "write_mem", "addr": ACTOR_FLIP, "hex": f"{flip | 0x80:02x}"},
                  {"cmd": "run_frames", "n": 1, "keyinput": dbg.NONE}]
    session.batch(one_frame * frames)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("out")
    parser.add_argument("--step-x", type=int, default=200)
    parser.add_argument("--step-y", type=int, default=112)
    parser.add_argument("--settle", type=int, default=30)
    parser.add_argument("--per-sheet", type=int, default=64)
    args = parser.parse_args()
    session = dbg.Session(PORT)
    try:
        for command in ROUTE.split():
            op, _, arg = command.partition(":")
            if op == "run":
                session.run(int(arg))
            else:
                session.run(6, dbg.keyinput(arg))
                session.run(6)
        # Wait for the level, and for it to fade in.
        for _ in range(200):
            session.run(6)
            if world_size(session)[0] not in (0, 240):
                break
        session.run(90)
        world_w, world_h = world_size(session)
        print(f"world {world_w}x{world_h}")
        columns = list(range(0, max(world_w - 240, 0) + 1, args.step_x)) or [0]
        if columns[-1] != max(world_w - 240, 0):
            columns.append(world_w - 240)
        rows = list(range(0, max(world_h - 160, 0) + 1, args.step_y)) or [0]
        if rows[-1] != max(world_h - 160, 0):
            rows.append(world_h - 160)
        rows.reverse()
        print(f"{len(columns)} columns, {len(rows)} rows")
        cell_w, cell_h = 162, 114
        wide = min(len(columns), 8)
        tall = max(1, args.per_sheet // wide)
        for sheet_row in range(0, len(rows), tall):
            for sheet_column in range(0, len(columns), wide):
                part_rows = rows[sheet_row:sheet_row + tall]
                part_columns = columns[sheet_column:sheet_column + wide]
                sheet = Image.new("RGB", (len(part_columns) * cell_w, len(part_rows) * cell_h), (255, 0, 255))
                for j, y in enumerate(part_rows):
                    for i, x in enumerate(part_columns):
                        hold(session, x, y, args.settle)
                        size = world_size(session)
                        if size != (world_w, world_h):
                            print(f"the world changed to {size} at camera {x},{y}: stopping")
                            sheet.save(f"{args.out}_{sheet_row}_{sheet_column}.png")
                            return
                        image = grab(session).resize((160, 112), Image.NEAREST)
                        ImageDraw.Draw(image).text((2, 100), f"{x},{y}", fill=(255, 255, 0))
                        sheet.paste(image, (i * cell_w, j * cell_h))
                sheet.save(f"{args.out}_{sheet_row}_{sheet_column}.png")
                print(f"saved {args.out}_{sheet_row}_{sheet_column}.png")
    finally:
        print(session.request({"cmd": "quit"}))


if __name__ == "__main__":
    main()
