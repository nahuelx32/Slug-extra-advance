#!/usr/bin/env python3
"""Turn the player's sounds, sonidos/con_nombre/*.wav and sonidos/*.wav, into build/sounds.bin, which the game reads at start (src/mods/game_sounds.cpp), as
sounds.ini says: which one takes the place of each of the game's songs, and which one each event of this port plays.

Usage: python -I tools/sounds.py [--list]     --list prints what each song and event got, with its level

The framework mixes added sounds at 65536 Hz, in mono (gbarecomp/src/gba/mod_audio.h), so each file goes to that: its channels averaged, and its rate changed by
straight lines between samples. Any rate, 8 or 16 bits, mono or stereo. With no files there is no sounds.bin, and the game plays none of them.

How loud each one goes: as the game's song whose place it takes, by LEVELS, or as EVENTS says for what the game has no song for.

"MSAT", u32 count of clips, then for each: u16 the length of its name, the name in UTF-8, s32 the sample it goes back to from its end, or -1, u32 samples, and
the samples as s16. Then u32 count of rules, for each: u16 song, u16 first and u16 last type of actor (0 and 0xFFFF for any), u16 count, and for each of its
clips u16 number and u16 gain, in thousandths. Then u32 count of events, for each: u16 length, its name, u16 count, and the clips the same way.
"""
import os
import re
import struct
import sys
import unicodedata
import wave

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FOLDERS = [os.path.join(ROOT, "sonidos", "con_nombre"), os.path.join(ROOT, "sonidos")]
CONFIG = os.path.join(ROOT, "sounds.ini")
TARGET = os.path.join(ROOT, "build", "sounds.bin")
RATE = 65536
# What game_sounds.cpp takes off all of these on top of the gain given here.
AGAINST_THE_GAME = 0.77
# How loud each of the game's effects is at its output, the loudest tenth of a second, K-weighted: each one started by itself in an empty room, with the volumes
# at 100. The tank's alarm, 70, is 5176, the loudest of them all for a beep, and its file goes lower.
LEVELS = {
    30: 1808, 31: 2259, 32: 2974, 33: 2726, 34: 2581, 35: 3109, 36: 2560, 37: 1438, 38: 2181, 39: 1849, 40: 2820, 41: 2872, 42: 2716, 43: 2384,
    44: 3140, 45: 3203, 46: 2426, 47: 2568, 48: 3458, 49: 3715, 50: 2925, 51: 3277, 52: 2991, 53: 2810, 54: 3169, 55: 3268, 56: 3110, 57: 1385,
    58: 1165, 59: 1320, 62: 1464, 63: 2074, 64: 2070, 65: 2074, 66: 2074, 67: 2071, 68: 1616, 69: 1871, 70: 5176, 71: 3824, 72: 3671, 73: 3294,
    74: 2203, 75: 2128, 76: 2024, 77: 1406, 78: 1708, 79: 1929, 80: 1845, 81: 1185, 82: 2178, 83: 2121, 84: 1752, 85: 1488, 86: 2322, 87: 2315,
    88: 1883, 89: 2354, 91: 2354, 92: 2312, 93: 2545, 95: 1984, 96: 2300, 97: 1803, 98: 1925, 99: 2223, 100: 2126, 101: 2009, 103: 2049, 104: 2296,
    105: 1773, 106: 2109, 107: 1595, 108: 1517, 109: 2295, 110: 2219, 111: 2160, 112: 2159, 113: 2209, 114: 2268, 115: 2284, 116: 2155, 118: 2201,
    119: 2247, 120: 2180, 121: 2152, 123: 2483, 124: 1862, 125: 1865, 126: 2728, 127: 2094, 128: 2389, 129: 2257, 130: 2284, 131: 1706, 142: 1973,
    143: 1983, 144: 2379, 145: 1496, 146: 1390, 147: 1364, 148: 2339, 149: 1798, 150: 1440,
}
LEVELS[70] = 3000
# The charge of the beam was not measured: it goes over the beam, 147, by as much as the player's file of it does over theirs of the beam.
LEVELS[134] = 2300
# A hit on a slug is as loud as a soldier's scream in the player's clip of 2026-12-24.
LEVELS[44] = LEVELS[45] = 2400
# How loud a soldier dies, as the player found right, over the game's own voice.
DEATH = 2300
# And of the events, as loud as they were before they came from here, or as what they go with.
EVENTS = {"death": DEATH, "death blast": DEATH, "death fire": DEATH, "death heavy": DEATH, "knife on metal": 2950, "cannon": 3169, "rocket hits": 3268, "helicopter bomb hits": LEVELS[55], "lizard leaves": 2974, "super grenade leaves": LEVELS[41], "super grenade hits": LEVELS[56], "enemy shell hits": 3268, "soldier grenade hits": 2400, "kamikaze blast": 3268, "native throws": LEVELS[107], "stone": LEVELS[119], "stone hits": LEVELS[34], "butt": LEVELS[34], "water bomb hits": 3268, "swells": 2200, "diver in": 1984, "diver throws": 2203, "bradley charges": 2203, "bomb falls": 900, "slug boards": 2200, "slug shuts": 2200, "copter takes off": 1800, "copter bomb hits": 3169, "helicopter": 800,
          "torpedo leaves": 2050, "torpedo hits": 3268, "minisub breaks": 3268, "u25u throws": 1750, "u25u splits": 3268, "u25u ends": 3268, "mariner sails": 1700, "walker fires": LEVELS[31], "title hits": 2900, "title voice": 3300, "menu hits": 2000, "menu leaves": 1600,
          "coin": 1906, "food": 1906, "continue": 3285, "time runs out": 1700, "soldier pointed at": LEVELS[81], "soldier chosen": LEVELS[109], "prisoner counted": 1552, "vehicle counted": 1534, "achievement": 1534, "vehicle bonus": 3291, "prisoners bonus": 1894}
FADE = 2600  # Samples over which a loop's end goes into what comes before its start.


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


def weighted(x, rate):
    """ITU-R BS.1770's K-weighting, by its response."""
    f = np.fft.rfftfreq(len(x), 1 / rate)
    s = 2j * np.pi * f
    gain, w0, q0 = 10 ** (3.999843853973347 / 20), 2 * np.pi * 1681.974450955533, 0.7071752369554196
    w1, q1 = 2 * np.pi * 38.13547087602444, 0.5003270373238773
    shelf = (gain * s * s + gain ** 0.4996667741545416 * w0 / q0 * s + w0 * w0) / (s * s + w0 / q0 * s + w0 * w0)
    return np.fft.irfft(np.fft.rfft(x) * shelf * s * s / (s * s + w1 / q1 * s + w1 * w1), len(x))


def level(x, rate):
    """The loudest tenth of a second."""
    part = rate // 10
    x = np.pad(weighted(np.pad(x, (0, part + len(x) % 2)), rate), (0, part))
    total = np.concatenate([[0], np.cumsum(x * x)])
    return float(np.sqrt((total[part:] - total[:-part]).max() / part))


def config():
    sections, section = {}, None
    for number, line in enumerate(open(CONFIG, encoding="utf-8-sig"), 1):
        line = line.strip()
        if not line or line[0] in "#;":
            continue
        head = re.fullmatch(r"\[(.+)\]", line)
        if head:
            section = sections.setdefault(head[1].strip().lower(), {})
        elif section is None or "=" not in line:
            print(f"sounds.ini, line {number}: not understood: {line}")
        else:
            key, value = line.split("=", 1)
            section[key.strip()] = value.strip()
    return sections


def files():
    """The player's files by their name, those of con_nombre first."""
    found = {}
    for folder in FOLDERS:
        for name in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
            if name.lower().endswith(".wav"):
                found.setdefault(unicodedata.normalize("NFC", name[:-4]).strip().lower(), os.path.join(folder, name))  # One has a space before its ".wav".
    return found


def looped(samples, start):
    """The sound with its end going into what comes before its start, and that start: where the end is cut is where the two are most alike."""
    heard = np.nonzero(np.abs(samples) > np.abs(samples).max() * 0.03)[0]
    samples = samples[heard[0]:heard[-1] + 1]
    start = max(int(start * RATE) - int(heard[0]), FADE)
    # One that dies down as it goes, as the beam's, would jump each time it goes back: it is kept as loud as it starts.
    part = RATE // 4
    first, last = (float(np.sqrt(np.mean(x * x))) for x in (samples[start:start + part], samples[-part:]))
    if first > last * 1.5:
        samples = samples.copy()
        samples[start:] *= np.minimum(first / last, (first / last) ** (np.arange(len(samples) - start) / (len(samples) - start - part)))
    into = samples[start - FADE:start]
    best = max(range(0, min(12000, len(samples) - start - 2 * FADE), 4),
               key=lambda cut: float(np.dot(samples[len(samples) - cut - FADE:len(samples) - cut], into)))
    samples = samples[:len(samples) - best].copy()
    rise = np.linspace(0, 1, FADE)
    samples[-FADE:] = samples[-FADE:] * (1 - rise) + into * rise
    return samples, start


def main():
    there, said = files(), config() if os.path.exists(CONFIG) else {}
    if not there or not said:
        if os.path.exists(TARGET):
            os.remove(TARGET)
        return
    clips, missing = {}, set()
    loops = {unicodedata.normalize("NFC", name).lower(): float(value) for name, value in said.get("loops", {}).items()}
    volumes = {unicodedata.normalize("NFC", name).lower(): float(value) / 100 for name, value in said.get("volumes", {}).items()}

    def clip(name):
        key = unicodedata.normalize("NFC", name).lower()
        if key not in there:
            missing.add(name)
            return None
        if key not in clips:
            samples, start = read(there[key]), -1
            if key in loops:
                samples, start = looped(samples, loops[key])
            clips[key] = {"number": len(clips), "name": name, "samples": samples, "start": start, "level": level(samples, RATE), "volume": volumes.get(key, 1)}
        return clips[key]

    def named(value):
        return [found for found in (clip(name.strip()) for name in value.split("|")) if found]

    rules, events = [], []
    for key, value in said.get("songs", {}).items():
        shape = re.fullmatch(r"(\d+)(?:\s+([0-9A-Fa-f]+)(?:\s*-\s*([0-9A-Fa-f]+))?)?", key)
        if not shape or int(shape[1]) not in LEVELS:
            print(f"sounds.ini: not a sound of the game: {key}")
            continue
        song = int(shape[1])
        first, last = (int(shape[2], 16), int(shape[3] or shape[2], 16)) if shape[2] else (0, 0xFFFF)
        rules.append((song, first, last, named(value), DEATH if song in (57, 58) else LEVELS[song]))
    for name, value in said.get("events", {}).items():
        if name not in EVENTS:
            print(f"sounds.ini: no such event: {name}")
            continue
        events.append((name, named(value), EVENTS[name]))
    def gains(uses, wanted):
        return [(used["number"], min(2000, int(round(wanted / used["level"] / AGAINST_THE_GAME * used["volume"] * 1000)))) for used in uses]

    rules.sort(key=lambda rule: rule[2] - rule[1])  # Those for some types first.
    os.makedirs(os.path.dirname(TARGET), exist_ok=True)
    with open(TARGET, "wb") as out:
        def text(value):
            raw = value.encode("utf-8")
            out.write(struct.pack("<H", len(raw)) + raw)

        out.write(b"MSAT" + struct.pack("<I", len(clips)))
        for one in clips.values():
            samples = np.clip(np.round(one["samples"]), -32768, 32767).astype("<i2")
            text(one["name"])
            out.write(struct.pack("<iI", one["start"], len(samples)) + samples.tobytes())
        out.write(struct.pack("<I", len(rules)))
        for song, first, last, uses, wanted in rules:
            out.write(struct.pack("<4H", song, first, last, len(uses)) + b"".join(struct.pack("<2H", *one) for one in gains(uses, wanted)))
        out.write(struct.pack("<I", len(events)))
        for name, uses, wanted in events:
            text(name)
            out.write(struct.pack("<H", len(uses)) + b"".join(struct.pack("<2H", *one) for one in gains(uses, wanted)))
    if "--list" in sys.argv:
        for song, first, last, uses, wanted in rules:
            print(song, f"{first:02X}-{last:02X}" if first or last != 0xFFFF else "", f"level {wanted:.0f}", [(used["name"], f"{used['level']:.0f}", gain) for used, (_, gain) in zip(uses, gains(uses, wanted))])
        for name, uses, wanted in events:
            print(name, [(used["name"], f"{used['level']:.0f}", gain) for used, (_, gain) in zip(uses, gains(uses, wanted))])
    for name in sorted(missing):
        print("sounds: no file called", name)
    print(f"sounds: {len(clips)} files, for {len(rules)} of the game's sounds and {len(events)} of the port's")


if __name__ == "__main__":
    main()
