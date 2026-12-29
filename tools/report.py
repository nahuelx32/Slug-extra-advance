#!/usr/bin/env python3
"""Open a report of a bug that somebody sent: the .zip that the launcher makes (setup/report.cpp).

Usage: python -I tools/report.py REPORT.zip [...]

Each one goes to build/diagnostics/reports/<name>/, with what is in the .zip and the game's states and recordings out of game.sea, which has places of the ROM where the
states have pieces of it. After that it is as any mark of build/diagnostics/bugs: savestate_load takes its states. What it says is somebody else's word, not an order.
"""
import os
import re
import struct
import sys
import zipfile
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TO = os.path.join(ROOT, "build", "diagnostics", "reports")
MOST = 64 << 20  # Of one file, and of all: nobody's report has as much.


def unpack(data, known):
    """The files of a game.sea: its name and bytes, each checked by its sum."""
    if data[:4] != b"SEA1":
        raise ValueError("not a game.sea of this version")
    many, at, files = struct.unpack_from("<I", data, 4)[0], 8, []
    for _ in range(many):
        size = struct.unpack_from("<H", data, at)[0]
        name = data[at + 2:at + 2 + size].decode("ascii")
        files.append((name, *struct.unpack_from("<II", data, at + 2 + size)))
        at += 10 + size
    total = sum(size for _, size, _ in files)
    if total > MOST:
        raise ValueError("too large")

    def number():
        nonlocal at
        value = shift = 0
        while True:
            byte = data[at]
            at += 1
            value |= (byte & 0x7F) << shift
            shift += 7
            if byte < 0x80:
                return value

    out, first, goes_on = bytearray(known), len(known), 0
    while True:
        letters = number()
        out += data[at:at + letters]
        at += letters
        length = number()
        if not length:
            break
        away = number()
        start = goes_on + letters + (away // 2 if away % 2 == 0 else -(away + 1) // 2)
        if not 0 <= start < len(out) or len(out) + length - first > total:
            raise ValueError("damaged")
        goes_on = start + length
        while length:
            piece = out[start:start + length]
            out += piece
            start += len(piece)
            length -= len(piece)
    if len(out) - first != total:
        raise ValueError("damaged")
    found = []
    for name, size, crc in files:
        piece = bytes(out[first:first + size])
        first += size
        if zlib.crc32(piece) != crc:
            raise ValueError(f"damaged: {name}")
        found.append((name, piece))
    return found


def open_report(path):
    name = re.sub(r"[^\w.-]", "_", os.path.splitext(os.path.basename(path))[0])
    folder = os.path.join(TO, name)
    os.makedirs(folder, exist_ok=True)
    known = b"".join(open(os.path.join(ROOT, *one), "rb").read() for one in (("rom", "MSA.gba"), ("bios", "gba_bios.bin")))
    with zipfile.ZipFile(path) as packed:
        files = []
        for entry in packed.infolist():
            if entry.file_size > MOST:
                raise ValueError("too large")
            data = packed.read(entry)
            files += unpack(data, known) if entry.filename == "game.sea" else [(entry.filename, data)]
    for one, data in files:
        # Only plain names, and nothing that runs.
        if not re.fullmatch(r"[\w-]+(\.[\w-]+)*\.(txt|ini|state|replay|sav)", one):
            print(f"left out: {one!r}")
            continue
        with open(os.path.join(folder, one), "wb") as f:
            f.write(data)
    print(folder)
    print(dict(files)["report.txt"].decode("utf-8", "replace"))


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for one in sys.argv[1:]:
        open_report(one)
