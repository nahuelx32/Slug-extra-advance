#!/usr/bin/env python3
"""Drive a running port through its TCP debug server, with no window or real keys.

Start the game first: build/MetalSlugAdvanceRecomp.exe --config game.toml --tcp 19870
Then: dbg.py 19870 logs/shots run:300 shot:title tap:START run:120 shot:menu hold:RIGHT+A:60 quit

Commands:
  run:N             advance N frames with nothing pressed
  hold:KEYS:N       hold KEYS (joined with +) for N frames
  tap:KEYS          hold KEYS for 6 frames, then release for 6
  shot:NAME         save the framebuffer as <outdir>/NAME.png, scaled x3
  json:{...}        send a raw request and print the reply
  quit              stop the game

Keys: A B SELECT START RIGHT LEFT UP DOWN R L
"""
import json
import os
import socket
import struct
import sys
import zlib

KEYS = {"A": 0, "B": 1, "SELECT": 2, "START": 3, "RIGHT": 4, "LEFT": 5, "UP": 6, "DOWN": 7, "R": 8, "L": 9}
NONE = 0x03FF


def request(port, payload):
    with socket.create_connection(("127.0.0.1", port), timeout=120) as sock:
        sock.sendall((json.dumps(payload) + "\n").encode())
        data = b""
        while not data.endswith(b"\n"):
            chunk = sock.recv(1 << 20)
            if not chunk:
                break
            data += chunk
    return json.loads(data)


class Session:
    """One connection for many requests, much faster than request(). The game serves one client at a
    time, so request() waits while a session is open: use only the session until it is closed."""

    def __init__(self, port):
        self.sock = socket.create_connection(("127.0.0.1", port), timeout=120)
        self.pending = b""

    def batch(self, payloads):
        self.sock.sendall("".join(json.dumps(payload) + "\n" for payload in payloads).encode())
        replies = []
        for _ in payloads:
            while b"\n" not in self.pending:
                chunk = self.sock.recv(1 << 20)
                if not chunk:
                    raise SystemExit("the game closed the connection")
                self.pending += chunk
            line, self.pending = self.pending.split(b"\n", 1)
            replies.append(json.loads(line))
        return replies

    def request(self, payload):
        return self.batch([payload])[0]

    def run(self, frames, value=NONE):
        reply = self.request({"cmd": "run_frames", "n": frames, "keyinput": value})
        if not reply.get("ok"):
            raise SystemExit(f"run_frames stopped: {reply}")
        return reply["frame"]

    def close(self):
        self.sock.close()


def keyinput(names):
    value = NONE
    for name in names.split("+"):
        value &= ~(1 << KEYS[name])
    return value


def run(port, frames, value=NONE):
    reply = request(port, {"cmd": "run_frames", "n": frames, "keyinput": value})
    if not reply.get("ok"):
        raise SystemExit(f"run_frames stopped: {reply}")
    return reply["frame"]


def write_png(path, width, height, rgb, scale=3):
    rows = bytearray()
    for y in range(height):
        row = bytearray()
        for x in range(width):
            row += rgb[(y * width + x) * 3:(y * width + x) * 3 + 3] * scale
        rows += (b"\0" + bytes(row)) * scale

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))

    header = struct.pack(">IIBBBBB", width * scale, height * scale, 8, 2, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(bytes(rows))) + chunk(b"IEND", b""))


def shot(port, outdir, name):
    reply = request(port, {"cmd": "screenshot"})
    if not reply.get("ok"):
        raise SystemExit(f"screenshot failed: {reply}")
    width, height = int(reply["w"]), int(reply["h"])
    raw = bytes.fromhex(reply["data"])
    bpp = len(raw) // (width * height)
    rgb = raw if bpp == 3 else b"".join(raw[i:i + 3] for i in range(0, len(raw), bpp))
    os.makedirs(outdir, exist_ok=True)
    path = os.path.join(outdir, f"{name}.png")
    write_png(path, width, height, rgb)
    print(f"{path} frame={reply.get('frame')}")


def main():
    port, outdir = int(sys.argv[1]), sys.argv[2]
    frame = None
    for command in sys.argv[3:]:
        op, _, arg = command.partition(":")
        if op == "run":
            frame = run(port, int(arg))
        elif op == "hold":
            names, _, count = arg.partition(":")
            frame = run(port, int(count), keyinput(names))
        elif op == "tap":
            run(port, 6, keyinput(arg))
            frame = run(port, 6)
        elif op == "shot":
            shot(port, outdir, arg)
        elif op == "json":
            print(request(port, json.loads(arg)))
        elif op == "quit":
            print(request(port, {"cmd": "quit"}))
        else:
            raise SystemExit(f"unknown command: {command}")
    if frame is not None:
        print(f"frame={frame}")


if __name__ == "__main__":
    main()
