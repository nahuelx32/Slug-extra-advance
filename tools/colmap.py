"""The collision map of a part, from the ROM alone: a word for each tile of 8, as map_flags_at in src/mods/view.cpp reads it, with the
world's Y growing up. The low byte is the tile's shape (see CLAUDE.md, "Collision").

  python -I tools/colmap.py MISSION PART X0 X1 Y0 Y1
"""
import struct, sys
rom = open("rom/MSA.gba", "rb").read()
u8 = lambda a: rom[a - 0x08000000]
u16 = lambda a: struct.unpack_from("<H", rom, a - 0x08000000)[0]
s16 = lambda a: struct.unpack_from("<h", rom, a - 0x08000000)[0]
u32 = lambda a: struct.unpack_from("<I", rom, a - 0x08000000)[0]
mission, part, x0, x1, y0, y1 = map(int, sys.argv[1:7])
level = u16(u32(u32(0x083CD2D0 + mission * 4) + 4) + part * 0x24 + 2)
entry = 0x0809CB04 + level * 0x24
header = u32(entry)
height, width = u16(header + 4), u16(header + 6)
regions = u32(header + 0xC)
print("level", level, "world", width, height, "regions", hex(regions))
def word(x, y):
    row = height - 1 - y
    r = regions
    while True:
        chunk = u32(r + 8)
        if chunk == 0: return 0
        rx0, ry0, rx1, ry1 = s16(r), s16(r + 2), s16(r + 4), s16(r + 6)
        if rx0 <= (x >> 4) <= rx1 and ry0 <= (row >> 4) <= ry1:
            m = u32(chunk + 16)
            if m == 0: return 0
            column = m + ((x >> 3) - rx0 * 2) * 2
            return u16(column + ((row >> 3) - ry0 * 2 + u16(column)) * 2)
        r += 12
for y in range(y1, y0 - 1, -8):
    print(f"{y:4d} " + " ".join(f"{word(x, y):04X}" if word(x, y) else "  . " for x in range(x0, x1, 8)))
print("     " + " ".join(f"{x:4d}" for x in range(x0, x1, 8)))
