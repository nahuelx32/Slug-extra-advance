#!/usr/bin/env python3
"""Static analysis of the ROM's Thumb code. Needs capstone in tools/buildtools.

Usage: python tools/ana.py <command> ...   (rom/MSA.gba is assumed)
  dis ADDR LEN           disassemble Thumb, showing the value of PC-relative loads
  disa ADDR LEN          disassemble ARM
  lit LOW [HIGH]         code that loads a literal in [LOW, HIGH], with its value
  callers ADDR           BL instructions that target ADDR
  func ADDR              disassemble from the nearest PUSH before ADDR to its end
  find HEX               byte pattern anywhere in the ROM
"""
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "buildtools"))

from capstone import CS_ARCH_ARM, CS_MODE_ARM, CS_MODE_THUMB, Cs  # noqa: E402

BASE = 0x08000000
CODE_END = 0x79800
rom = open(os.path.join(ROOT, "rom", "MSA.gba"), "rb").read()


def word(addr):
    off = addr - BASE
    return struct.unpack_from("<I", rom, off)[0] if 0 <= off <= len(rom) - 4 else None


def disasm(addr, length, mode):
    md = Cs(CS_ARCH_ARM, mode)
    off = addr - BASE
    pos = addr
    end = addr + length
    while pos < end:
        step = 2 if mode == CS_MODE_THUMB else 4
        chunk = rom[pos - BASE:min(pos - BASE + 8, off + length)]
        ins = next(md.disasm(chunk, pos, 1), None)
        if ins is None:
            print(f"  {pos:08x}: {rom[pos - BASE:pos - BASE + step].hex()} .data")
            pos += step
            continue
        note = ""
        if mode == CS_MODE_THUMB and ins.size == 2 and (ins.bytes[1] & 0xF8) == 0x48:
            target = ((pos + 4) & ~3) + ins.bytes[0] * 4
            value = word(target)
            note = f"  ; ={value:#010x}" if value is not None else ""
        print(f"  {pos:08x}: {ins.bytes.hex():9s} {ins.mnemonic} {ins.op_str}{note}")
        pos += ins.size


def loads():
    words = struct.unpack_from(f"<{CODE_END // 2}H", rom)
    for i, h in enumerate(words):
        if (h & 0xF800) == 0x4800:
            pc = BASE + i * 2
            yield pc, (h >> 8) & 7, word(((pc + 4) & ~3) + (h & 0xFF) * 4)


def function_start(addr):
    pos = addr & ~1
    while pos > BASE and (struct.unpack_from("<H", rom, pos - BASE)[0] & 0xFF00) != 0xB500:
        pos -= 2
    return pos


def bl_targets():
    words = struct.unpack_from(f"<{CODE_END // 2}H", rom)
    for i in range(len(words) - 1):
        hi, lo = words[i], words[i + 1]
        if 0xF000 <= hi <= 0xF7FF and 0xF800 <= lo <= 0xFFFF:
            disp = ((hi & 0x7FF) << 12) | ((lo & 0x7FF) << 1)
            if disp & 0x400000:
                disp -= 0x800000
            yield BASE + i * 2, BASE + i * 2 + 4 + disp


def main():
    cmd = sys.argv[1]
    if cmd == "dis":
        disasm(int(sys.argv[2], 16), int(sys.argv[3], 16), CS_MODE_THUMB)
    elif cmd == "disa":
        disasm(int(sys.argv[2], 16), int(sys.argv[3], 16), CS_MODE_ARM)
    elif cmd == "lit":
        low = int(sys.argv[2], 16)
        high = int(sys.argv[3], 16) if len(sys.argv) > 3 else low
        for pc, reg, value in loads():
            if value is not None and low <= value <= high:
                print(f"  {pc:08x}: r{reg} = {value:#010x}  (in function near {function_start(pc):08x})")
    elif cmd == "callers":
        target = int(sys.argv[2], 16)
        for pc, dest in bl_targets():
            if dest == target:
                print(f"  {pc:08x} (in function near {function_start(pc):08x})")
    elif cmd == "func":
        start = function_start(int(sys.argv[2], 16))
        md = Cs(CS_ARCH_ARM, CS_MODE_THUMB)
        pos = start
        while pos < start + 0x2000:
            h = struct.unpack_from("<H", rom, pos - BASE)[0]
            pos += 2
            if (h & 0xFF00) == 0xBD00 or h in (0x4770,):
                break
            if (h & 0xFF80) == 0x4700 and h != 0x4700 + (15 << 3):  # BX reg ends after POP
                prev = struct.unpack_from("<H", rom, pos - 4 - BASE)[0]
                if (prev & 0xFF00) == 0xBC00:
                    break
        disasm(start, pos - start, CS_MODE_THUMB)
    elif cmd == "find":
        needle = bytes.fromhex(sys.argv[2])
        s = 0
        while (h := rom.find(needle, s)) != -1:
            print(f"  {BASE + h:08x}")
            s = h + 1
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
