#!/usr/bin/env python3
"""Turn the player's sounds, sonidos/*.wav, into build/sounds.bin, which the game reads at start (src/mods/game_sounds.cpp).

Usage: python -I tools/sounds.py

The game's own sound is mono, and the framework mixes added sounds at 65536 Hz (gbarecomp/src/gba/mod_audio.h), so each file goes to that:
its channels averaged, and its rate changed by straight lines between samples. Any rate, 8 or 16 bits, mono or stereo. With no folder or
no files there is no sounds.bin, and the game plays none of them.

"MSAS", u32 count, then for each: 32 bytes of its file's name with no .wav, u32 samples, and the samples as s16.
"""
import glob
import os
import struct
import sys
import wave

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "sonidos")
TARGET = os.path.join(ROOT, "build", "sounds.bin")
RATE = 65536


def read(path):
    with wave.open(path) as w:
        channels, width, rate = w.getnchannels(), w.getsampwidth(), w.getframerate()
        raw = w.readframes(w.getnframes())
    if width == 2:
        samples = np.frombuffer(raw, "<i2").astype(np.float64)
    elif width == 1:
        samples = (np.frombuffer(raw, np.uint8).astype(np.float64) - 128) * 256
    else:
        raise ValueError(f"{path}: {width * 8}-bit samples")
    samples = samples.reshape(-1, channels).mean(axis=1)
    count = int(round(len(samples) * RATE / rate))
    return np.interp(np.arange(count) * rate / RATE, np.arange(len(samples)), samples)


def main():
    files = sorted(glob.glob(os.path.join(SOURCE, "*.wav")))
    if not files:
        if os.path.exists(TARGET):
            os.remove(TARGET)
        return
    os.makedirs(os.path.dirname(TARGET), exist_ok=True)
    with open(TARGET, "wb") as out:
        out.write(b"MSAS" + struct.pack("<I", len(files)))
        for path in files:
            name = os.path.splitext(os.path.basename(path))[0].encode("utf-8")[:31]
            samples = np.clip(np.round(read(path)), -32768, 32767).astype("<i2")
            out.write(name.ljust(32, b"\0") + struct.pack("<I", len(samples)) + samples.tobytes())
    print("sounds:", ", ".join(os.path.splitext(os.path.basename(p))[0] for p in files))


if __name__ == "__main__":
    main()
