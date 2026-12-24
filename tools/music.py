#!/usr/bin/env python3
"""Turn the player's soundtrack into what the game plays in place of its own songs (src/mods/music.cpp): build/music/songNN.msm.

Usage: python -I tools/music.py [--force]

music.ini says which file is which of the game's songs, 0 to 17, and 18 the one of the levels under water, where the game plays 17. Each file is decoded with ffmpeg, which is not part of this
project: FFMPEG in the environment, one in the PATH, or Stremio's. With no ffmpeg, no music.ini or no files, nothing is made
and the game plays its own music. A file is made again only when it is older than its source or its lines of music.ini changed
(build/music/made.txt has those it was made from). [volumes], how loud each plays, goes to build/music/volumes.txt.

The game's songs go round for as long as a part lasts, and a file of a soundtrack plays its round twice or more and fades out.
So the round is looked for in the file itself: the lag at which it is the same again, sample for sample, for the longest
stretch. The file is played from its start, and from 4 seconds before that stretch's end in its last pass it goes back by
that lag, which is past any intro. A line of [loops] says it by hand.

Other files have the same music in each pass but not the same samples, as a recording of something played has. For those the
round is the lag at which the file is most like itself, looked for again around each second of it, as two passes drift apart
by a few samples. It goes round the first time that holds: from the best such second in the first ten, to one lag later, and
the last 80 ms before that are mixed with what comes before the round's start, so the join has no step. Music is like itself
at each bar too, so such a round is 20 seconds at least, and it is not looked for at all for a song that the game plays once:
the ROM says which, a track that goes round having a jump back into itself. A file with no round plays once, and starts again
if the game's song goes on. What the game never gets to, past the round's end, is not written.

"MSAM", u32 version, u32 rate, u32 frames, u32 loop start, u32 loop end (both 0: none), then s16 stereo frames, left first,
at 65536 Hz, the rate the framework mixes at (gbarecomp/src/gba/mod_audio.h).
"""
import configparser
import glob
import os
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG = os.path.join(ROOT, "music.ini")
TARGET = os.path.join(ROOT, "build", "music")
GAME_SONGS = 18     # 0 to 17. Past them, this port's own: 18, the levels under water.
SONGS = GAME_SONGS + 1
RATE = 65536
READ_RATE = 44100   # What the round is looked for at: a soundtrack's own rate, so its samples are as they were made.
COARSE = 20         # One sample in this many for the first look.
LEAST_LAG = 5.0     # Seconds: no round is shorter.
LEAST_RUN = 8.0     # Seconds the two passes must be the same for.
BLOCK = 0.25        # Seconds of each comparison.
ALIKE = 0.15        # How far apart two blocks may be, as a part of their level: an MP3's own noise is under 0.1.
BEFORE_THE_END = 4.0
LIKE = 0.3          # How alike, 1 being the same, two passes of the same music are at least, over LIKE_WINDOW seconds.
LIKE_WINDOW = 3.0
LIKE_REACH = 0.05   # Seconds either way the lag is looked for again at each place.
LIKE_RUN = 5        # Seconds in a row it has to hold for.
LIKE_LAG = 20.0     # Seconds: no such round is shorter.
LIKE_LEVEL = 0.85   # The least one pass's level may be of the other's at the join: less is a fade.
JOIN = 0.08         # Seconds mixed at the join of such a round.
ROM = os.path.join(ROOT, "rom", "MSA.gba")
SONG_TABLE = 0x0A3798
AT_ONCE = max(1, min(4, (os.cpu_count() or 1) // 2))
LEFT = 4            # What this ends with if there is no ffmpeg, for prepare.py to try again the next time.


def find_ffmpeg():
    named = os.environ.get("FFMPEG")
    if named and os.path.exists(named):
        return named
    found = shutil.which("ffmpeg")
    if found:
        return found
    for path in glob.glob(os.path.join(os.environ.get("LOCALAPPDATA", ""), "Programs", "*", "ffmpeg.exe")):
        return path
    return None


def decode(ffmpeg, path, rate):
    done = subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", "-i", path, "-f", "s16le", "-ac", "2", "-ar", str(rate), "-"],
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if done.returncode != 0:
        raise RuntimeError(done.stderr.decode("utf-8", "replace").strip())
    return np.frombuffer(done.stdout[:len(done.stdout) // 4 * 4], "<i2").reshape(-1, 2)


def exact_lag(x, at, guess, reach, window):
    """Where the window at `at` is found again around `guess` later, and how alike it is there, 1 being the same."""
    w = x[at:at + window]
    first = at + guess - reach
    span = x[first:first + 2 * reach + window]
    if first < 0 or len(w) < window or len(span) < window + 2:
        return guess, 0.0
    size = 1 << (len(span) + len(w) - 1).bit_length()
    corr = np.fft.irfft(np.fft.rfft(span, size) * np.conj(np.fft.rfft(w, size)), size)[:len(span) - len(w) + 1]
    sums = np.concatenate(([0.0], np.cumsum(span * span)))
    energy = np.sqrt((sums[len(w):len(w) + len(corr)] - sums[:len(corr)]) * (w * w).sum()) + 1e-9
    score = corr / energy
    i = int(np.argmax(score))
    return first + i - at, float(score[i])


def same_stretch(x, lag):
    """The longest stretch, in samples, where x is the same `lag` later: its start and its length."""
    block = int(BLOCK * READ_RATE)
    count = (len(x) - lag) // block
    if count <= 0:
        return 0, 0
    a = x[:count * block].reshape(count, block)
    b = x[lag:lag + count * block].reshape(count, block)
    level = np.sqrt((a * a).mean(axis=1))
    apart = np.sqrt(((b - a) ** 2).mean(axis=1))
    alike = apart < ALIKE * np.maximum(level, 30.0)
    best = (0, 0)
    start = None
    for i, yes in enumerate(list(alike) + [False]):
        if yes and start is None:
            start = i
        elif not yes and start is not None:
            if i - start > best[1]:
                best = (start, i - start)
            start = None
    return best[0] * block, best[1] * block


def goes_round(song):
    """Whether the game's song goes round: a track of it with a jump (B2 and an address) back into itself. True with no ROM to read, and for this port's own."""
    if song >= GAME_SONGS:
        return True
    try:
        with open(ROM, "rb") as f:
            rom = f.read()
    except OSError:
        return True
    header = struct.unpack_from("<I", rom, SONG_TABLE + song * 8)[0] - 0x08000000
    tracks = [struct.unpack_from("<I", rom, header + 8 + i * 4)[0] - 0x08000000 for i in range(rom[header])]
    for start, end in zip(tracks, tracks[1:] + [header]):
        at = rom.find(b"\xB2", start, end)
        while at >= 0 and at + 5 <= end:
            target = struct.unpack_from("<I", rom, at + 1)[0] - 0x08000000
            if start <= target < at:
                return True
            at = rom.find(b"\xB2", at + 1, end)
    return False


def like_loop(x, guesses):
    """A round for a file whose passes are alike but not the same: (start, end), or None."""
    window, reach = int(LIKE_WINDOW * READ_RATE), int(LIKE_REACH * READ_RATE)

    def level(at):
        part = x[at:at + window]
        return float(np.sqrt((part * part).mean())) + 1e-9

    best = None
    for guess in guesses:
        if guess < LIKE_LAG * READ_RATE:
            continue
        found = [(at,) + exact_lag(x, at, guess, reach, window) for at in range(READ_RATE, len(x) - guess - window - reach, READ_RATE)]
        run = 0
        for i, (at, lag, alike) in enumerate(found):
            run = run + 1 if alike >= LIKE else 0
            if run < LIKE_RUN:
                continue
            first = i - run + 1
            # How alike the two passes are, past the intro and before the fade.
            body = found[first:len(found) - 10] or found[first:]
            quality = float(np.mean([f[2] for f in body]))
            joins = [(f[2], f[0], f[1]) for f in found[first:first + 10] if LIKE_LEVEL <= level(f[0] + f[1]) / level(f[0]) <= 1.0 / LIKE_LEVEL]
            if not joins:
                break
            alike, at, lag = max(joins)
            # Twice the round is as alike as the round: the shorter one, unless a longer one is clearly better.
            if best is None or quality > best[0] * 1.1:
                best = (quality, at + window // 2, lag)
            break
    if best is None:
        return None
    quality, start, lag = best
    return start, start + lag


def find_loop(stereo):
    """(start, end, joined) in samples of READ_RATE, or None. Joined: the passes are alike and not the same, and the join wants mixing."""
    x = stereo.astype(np.float64).mean(axis=1)
    usable = len(x) // COARSE * COARSE
    z = x[:usable].reshape(-1, COARSE).mean(axis=1)
    n = len(z)
    least = int(LEAST_LAG * READ_RATE / COARSE)
    if n < 3 * least:
        return None
    size = 1 << (2 * n - 1).bit_length()
    spectrum = np.fft.rfft(z, size)
    auto = np.fft.irfft(spectrum * np.conj(spectrum), size)[:n]
    sums = np.concatenate(([0.0], np.cumsum(z * z)))
    lags = np.arange(least, n - least)
    score = auto[lags] / (np.sqrt(sums[n - lags] * (sums[n] - sums[lags])) + 1e-9)
    # The highest points, each some way from the ones taken before it.
    candidates = []
    order = np.argsort(score)[::-1]
    apart = int(0.5 * READ_RATE / COARSE)
    for i in order[:20000]:
        if score[i] < 0.15 or len(candidates) >= 12:
            break
        if all(abs(int(i) - c) > apart for c in candidates):
            candidates.append(int(i))
    best = None
    for c in candidates:
        if score[c] < 0.3:
            break
        guess = (c + least) * COARSE
        refined = []
        for part in (0.25, 0.5, 0.75):
            at = int((len(x) - guess) * part)
            lag, alike = exact_lag(x, at, guess, 2 * COARSE + 64, 2 * READ_RATE)
            refined.append((alike, lag))
        alike, lag = max(refined)
        start, length = same_stretch(x, lag)
        if length >= LEAST_RUN * READ_RATE and (best is None or length > best[0] + READ_RATE or (abs(length - best[0]) <= READ_RATE and lag < best[1])):
            best = (length, lag, start)
    if best is None:
        # The shortest lags first among the most alike: the round, and not two of them.
        guesses = sorted((c + least) * COARSE for c in candidates)
        loop = like_loop(x, guesses)
        return None if loop is None else loop + (True,)
    length, lag, start = best
    end = start + length + lag - int(BEFORE_THE_END * READ_RATE)
    if end - lag < start:
        end = start + lag + length // 2
    return end - lag, end, False


def main():
    force = "--force" in sys.argv[1:]
    config = configparser.ConfigParser()
    if not config.read(CONFIG, encoding="utf-8") or not config.has_section("songs"):
        return
    folder = os.path.join(ROOT, config.get("files", "folder", fallback="Metal Slug Advance OST"))
    wanted = {}
    for key, value in config.items("songs"):
        if key.isdigit() and 0 <= int(key) < SONGS and value.strip():
            wanted[int(key)] = os.path.join(folder, value.strip())
    os.makedirs(TARGET, exist_ok=True)
    # What is no longer asked for goes: the game plays any file it finds.
    for old in glob.glob(os.path.join(TARGET, "song*.msm")):
        number = os.path.basename(old)[4:6]
        if not number.isdigit() or int(number) not in wanted or not os.path.exists(wanted[int(number)]):
            os.remove(old)
    # How loud each one plays, in percent, for the game to read at its start: a file is not made again for that.
    volumes = {}
    for key, value in (config.items("volumes") if config.has_section("volumes") else []):
        if key.isdigit() and int(key) in wanted and value.strip().isdigit():
            volumes[int(key)] = min(100, int(value))
    with open(os.path.join(TARGET, "volumes.txt"), "w", encoding="ascii", newline="\n") as out:
        out.writelines(f"{song} {percent}\n" for song, percent in sorted(volumes.items()))
    # What each file was made from, to make again only those whose lines of music.ini changed.
    record = os.path.join(TARGET, "made.txt")
    known = {}
    if os.path.exists(record):
        with open(record, encoding="utf-8") as lines:
            known = dict(line.rstrip("\n").split("\t", 1) for line in lines if "\t" in line)
    asked = {song: f"{os.path.basename(source)}\t{config.get('loops', str(song), fallback='').strip()}" for song, source in wanted.items()}

    def keep_record():
        with open(record, "w", encoding="utf-8", newline="\n") as out:
            out.writelines(f"{song}\t{line}\n" for song, line in sorted(known.items(), key=lambda item: int(item[0])))

    ffmpeg = None
    made, left = [], []
    for song, source in sorted(wanted.items()):
        if not os.path.exists(source):
            print(f"music: song {song}: no file {source}")
            continue
        target = os.path.join(TARGET, f"song{song:02d}.msm")
        if (not force and os.path.exists(target) and known.get(str(song)) == asked[song] and
                os.path.getmtime(target) >= max(os.path.getmtime(source), os.path.getmtime(__file__))):
            continue
        if ffmpeg is None:
            ffmpeg = find_ffmpeg()
            if ffmpeg is None:
                print("music: no ffmpeg to read the files with (FFMPEG, the PATH or Stremio's): the game keeps its own music")
                return LEFT
        left.append((song, source, target))

    def make(song, source, target):
        """A song's file, and what to say of it."""
        try:
            by_hand = config.get("loops", str(song), fallback="").strip().lower()
            if by_hand == "none":
                loop = None
            elif by_hand:
                first, last = (float(part) for part in by_hand.replace(",", " ").split())
                loop = (first * READ_RATE, last * READ_RATE, False)
            elif not goes_round(song):
                loop = None
            else:
                loop = find_loop(decode(ffmpeg, source, READ_RATE))
            pcm = decode(ffmpeg, source, RATE)
        except (RuntimeError, ValueError) as error:
            print(f"music: song {song}: {error}")
            return None
        start = end = 0
        joined = False
        if loop is not None:
            start = int(round(loop[0] * RATE / READ_RATE))
            end = min(len(pcm), start + int(round((loop[1] - loop[0]) * RATE / READ_RATE)))
            mixed = int(JOIN * RATE)
            joined = loop[2] and start >= mixed
            if joined:
                # Into what comes before the round's start, so that going back there goes on from it.
                weight = np.linspace(0.0, 1.0, mixed)[:, None]
                pcm = pcm.copy()
                pcm[end - mixed:end] = np.round(pcm[end - mixed:end] * (1.0 - weight) + pcm[start - mixed:start] * weight)
            pcm = pcm[:end]
        with open(target + ".new", "wb") as out:
            out.write(b"MSAM" + struct.pack("<5I", 1, RATE, len(pcm), start, end))
            out.write(pcm.astype("<i2").tobytes())
        os.replace(target + ".new", target)
        return f"{song} {os.path.basename(source)} " + (f"{start / RATE:.2f}{'~' if joined else '-'}{end / RATE:.2f}s" if end else "once")

    with ThreadPoolExecutor(AT_ONCE) as pool:
        for (song, _, _), said in zip(left, pool.map(lambda one: make(*one), left)):
            if said is not None:
                known[str(song)] = asked[song]
                keep_record()
                made.append(said)
    if made:
        print("music: " + ", ".join(made))


if __name__ == "__main__":
    sys.exit(main())
