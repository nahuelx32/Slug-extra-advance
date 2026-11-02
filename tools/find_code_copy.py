#!/usr/bin/env python3
"""Find where a RAM code entry was copied from in the ROM, for a [[code_copy]] entry.

The game must be running with --tcp and have already installed the code.
Usage: find_code_copy.py <port> <rom.gba> <ram_pc_hex>
"""
import sys

from dbg import request

WINDOW = 16
REGIONS = {0x03: ("read_iwram", 0x03000000, 0x8000), 0x02: ("read_ewram", 0x02000000, 0x40000)}


def main():
    port, rom_path, pc = int(sys.argv[1]), sys.argv[2], int(sys.argv[3], 16)
    rom = open(rom_path, "rb").read()
    cmd, base, size = REGIONS[pc >> 24]
    reply = request(port, {"cmd": cmd, "addr": f"0x{base:08X}", "len": size})
    if not reply.get("ok"):
        raise SystemExit(f"{cmd} failed: {reply}")
    ram = bytes.fromhex(reply["data"])
    offset = pc - base
    needle = ram[offset:offset + WINDOW]
    hits = []
    start = 0
    while (hit := rom.find(needle, start)) != -1:
        hits.append(hit)
        start = hit + 1
    print(f"pc=0x{pc:08X} bytes={needle.hex()} rom_hits={[hex(h) for h in hits[:8]]}")
    for hit in hits[:8]:
        before = 0
        while before < offset and hit - before > 0 and ram[offset - before - 1] == rom[hit - before - 1]:
            before += 1
        after = 0
        while offset + after < len(ram) and hit + after < len(rom) and ram[offset + after] == rom[hit + after]:
            after += 1
        print(
            f"runtime_start = 0x{pc - before:08X}\n"
            f"source_start  = 0x{0x08000000 + hit - before:08X}\n"
            f"size          = 0x{before + after:08X}"
        )


if __name__ == "__main__":
    main()
