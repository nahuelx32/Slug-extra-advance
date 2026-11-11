#!/usr/bin/env python3
"""Save each background layer and the sprites of what the game is showing, apart, to see what a screen is made of.

Usage: python -I tools/screen_layers.py PORT OUTDIR steps...   (run:N, tap:KEY, hold:KEY:N and load:STATE as in tools/dbg.py, and save:NAME)

Against a game started with --tcp. At each save it writes NAME_bgN.png for each layer that is on, whole (its map, 256 or 512 pixels a side), with a red box around what
the screen shows of it, NAME_obj.png with the sprites alone on the GBA's 240 by 160, NAME_obj_paletteN.png with those of each palette, which is how a menu's pieces come apart, and prints the registers that say how they go together, and each sprite: its place, size, first tile, palette and priority. Mode 0 only,
which is what the game's menus use.
"""
import struct
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
sys.path.insert(0, __import__("os").path.dirname(__import__("os").path.abspath(__file__)))
from PIL import Image, ImageDraw

import dbg

SIZES = {(0, 0): (8, 8), (0, 1): (16, 16), (0, 2): (32, 32), (0, 3): (64, 64), (1, 0): (16, 8), (1, 1): (32, 8), (1, 2): (32, 16), (1, 3): (64, 32),
         (2, 0): (8, 16), (2, 1): (8, 32), (2, 2): (16, 32), (2, 3): (32, 64)}


def rgb(color):
    return tuple(((color >> shift) & 31) << 3 for shift in (0, 5, 10))


def main():
    port, outdir = int(sys.argv[1]), sys.argv[2]
    session = dbg.Session(port)
    for command in sys.argv[3:]:
        op, _, arg = command.partition(":")
        if op == "run":
            session.run(int(arg))
        elif op == "tap":
            session.run(6, dbg.keyinput(arg))
            session.run(6)
        elif op == "hold":
            names, _, count = arg.partition(":")
            session.run(int(count), dbg.keyinput(names))
        elif op == "load":
            session.request({"cmd": "savestate_load", "path": arg})
        elif op == "save":
            capture(session, outdir, arg)
        else:
            raise SystemExit(f"unknown step: {command}")
    session.request({"cmd": "quit"})


def capture(session, outdir, name):
    state = session.request({"cmd": "ppu_state"})
    vram = bytes.fromhex(session.request({"cmd": "read_vram", "addr": "0x06000000", "len": 0x18000})["data"])
    colors = struct.unpack("<512H", bytes.fromhex(session.request({"cmd": "read_pal", "addr": "0x05000000", "len": 1024})["data"]))
    oam = bytes.fromhex(session.request({"cmd": "read_oam", "addr": "0x07000000", "len": 1024})["data"])
    dispcnt = state["dispcnt"]
    print(f"{name}: DISPCNT {dispcnt:04X} BLDCNT {state['bldcnt']:04X} BLDALPHA {state['bldalpha']:04X} BLDY {state['bldy']:04X} WININ {state['winin']:04X} WINOUT {state['winout']:04X}")
    for bg in range(4):
        if not dispcnt & (0x100 << bg):
            continue
        control = state[f"bg{bg}cnt"]
        tiles, maps, wide, size = ((control >> 2) & 3) * 0x4000, ((control >> 8) & 31) * 0x800, bool(control & 0x80), control >> 14
        width, height = (512 if size & 1 else 256), (512 if size & 2 else 256)
        image = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        pixels = image.load()
        for my in range(height // 8):
            for mx in range(width // 8):
                block = (mx // 32) + (my // 32) * (2 if size == 3 else 1) if size else 0
                if size == 2:
                    block = my // 32
                entry = struct.unpack_from("<H", vram, maps + block * 0x800 + ((my % 32) * 32 + mx % 32) * 2)[0]
                tile, flip_x, flip_y, bank = entry & 0x3FF, entry & 0x400, entry & 0x800, entry >> 12
                for y in range(8):
                    for x in range(8):
                        sx, sy = (7 - x if flip_x else x), (7 - y if flip_y else y)
                        if wide:
                            index = vram[tiles + tile * 64 + sy * 8 + sx]
                            color = colors[index] if index else None
                        else:
                            index = (vram[tiles + tile * 32 + sy * 4 + sx // 2] >> (4 if sx & 1 else 0)) & 15
                            color = colors[bank * 16 + index] if index else None
                        if color is not None:
                            pixels[mx * 8 + x, my * 8 + y] = rgb(color) + (255,)
        shown = Image.new("RGBA", image.size, (40, 0, 40, 255))
        shown.alpha_composite(image)
        scroll_x, scroll_y = state[f"bg{bg}hofs"] % width, state[f"bg{bg}vofs"] % height
        ImageDraw.Draw(shown).rectangle((scroll_x, scroll_y, scroll_x + 239, scroll_y + 159), outline=(255, 0, 0, 255))
        shown.save(f"{outdir}/{name}_bg{bg}.png")
        print(f"  BG{bg}: priority {control & 3}, tiles at {tiles:05X}, map at {maps:05X}, {width}x{height}, {'256 colors' if wide else '16 colors'}, scroll {scroll_x},{scroll_y}")
    if dispcnt & 0x1000:
        image = Image.new("RGBA", (240, 160), (40, 0, 40, 255))
        pixels = image.load()
        count = 0
        listed = []
        by_palette = {}
        for index in range(127, -1, -1):
            a0, a1, a2 = struct.unpack_from("<HHH", oam, index * 8)
            if (a0 >> 8) & 3 == 2:
                continue
            width, height = SIZES[(a0 >> 14, a1 >> 14)]
            x0, y0 = a1 & 0x1FF, a0 & 0xFF
            x0, y0 = (x0 - 512 if x0 >= 240 else x0), (y0 - 256 if y0 >= 160 else y0)
            tile, bank = a2 & 0x3FF, a2 >> 12
            count += 1
            listed.append(f"    {index:3d}: {x0:4d},{y0:4d} {width}x{height} tile {tile:3X} palette {bank:2d} priority {(a2 >> 10) & 3}{' flip' if a1 & 0x3000 else ''}{' mode %d' % ((a0 >> 10) & 3) if (a0 >> 10) & 3 else ''}")
            for y in range(height):
                for x in range(width):
                    sx, sy = (width - 1 - x if a1 & 0x1000 else x), (height - 1 - y if a1 & 0x2000 else y)
                    at = 0x10000 + (tile + (sy // 8) * (32 if dispcnt & 0x40 == 0 else width // 8) + sx // 8) * 32
                    value = (vram[at + (sy % 8) * 4 + (sx % 8) // 2] >> (4 if sx & 1 else 0)) & 15
                    if value and 0 <= x0 + x < 240 and 0 <= y0 + y < 160:
                        pixels[x0 + x, y0 + y] = rgb(colors[256 + bank * 16 + value]) + (255,)
                        by_palette.setdefault(bank, Image.new("RGBA", (240, 160), (0, 0, 0, 0))).putpixel((x0 + x, y0 + y), rgb(colors[256 + bank * 16 + value]) + (255,))
        image.save(f"{outdir}/{name}_obj.png")
        for bank, picture in sorted(by_palette.items()):
            picture.save(f"{outdir}/{name}_obj_palette{bank}.png")
        print(f"  sprites: {count}")
        for line in reversed(listed):
            print(line)


if __name__ == "__main__":
    main()
