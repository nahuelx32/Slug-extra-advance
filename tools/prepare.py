#!/usr/bin/env python3
"""Make what the game reads from the player's ROM, pictures, sounds and music, once, and from then on only what changed.

Usage: python -I tools/prepare.py [--all]

play_320x224.cmd runs it before the game, and tools/build.py and the editor too. The first time it runs every tool of STEPS, some at once, and it takes a
while. Then it only looks at whether the files that each one read are as they were, which takes a moment, and runs again those whose files changed.
It says what each one was run for. --all runs them all again, as prepare_all.cmd does.

Nobody has to write down what a tool reads: this runs each one with every file it opens, asks for or lists noted, also those that are not there, and the
code it imports from tools/. That goes to build/prepared.json, with each file's size, time and a hash of what it holds, so a file saved again with nothing
new, or brought back by git, does not count as changed. What a tool wrote is there too, and it runs again if that is gone. A tool that fails, or ends with
LEFT, as music.py with no ffmpeg, is not noted, so it runs again the next time.

It ends with 0, or 3 if some tool failed, which it says. The game can start all the same, with what there was.
"""
import hashlib
import json
import locale
import os
import stat
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor, as_completed

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
RECORD = os.path.join(BUILD, "prepared.json")
FORMAT = 1
JOBS = max(1, min(4, os.cpu_count() or 1))
LEFT = 4                      # What a tool ends with when something is left that it could not do, and it is no error.
MOST_HASHED = 64 << 20
LONGEST_SAID = 150
# These two change what the others read, palettes.txt, or take away what is not asked for: they go first and by themselves. With no folder to read there is nothing to do.
FIRST = {"palettes_from_art": "palettes", "scenery": "scenery"}
# The rest, those that take longest first, so that none of them is left alone at the end.
STEPS = """music soldiers weapon_fx natives sounds sprite_art meltyhoney rifles shields slug_bodies black_hound bikers bazookas fat_fx soldier_deaths tyra walter fat scuba
slugs slug_flyer slug_gunner slug_copter mariner sea foods prisoners prisoners_menu level_maps allen maggots recruits japanese bats masknell mortar girida sarubia eacab floaters bradley dicokka
rshobu divers stone subs golden_bat spawns backdrop""".split()
# It has its own record of what it did, song by song, and doing all again takes minutes.
KNOWS_BY_ITSELF = ("music",)
# Not looked at: what is not the project's, and what the tools keep for themselves.
OUTSIDE = tuple(os.path.normcase(os.path.join(ROOT, *path)) + os.sep for path in ((".git",), ("tools", "buildtools"), (".pylib",), ("logs",)))


def inside(path):
    """A path as the record has it, from the project's folder and with /, or None if it is not one of the project's."""
    if isinstance(path, bytes):
        path = os.fsdecode(path)
    if not isinstance(path, (str, os.PathLike)):
        return None
    full = os.path.abspath(os.fspath(path))
    key = os.path.normcase(full)
    if not key.startswith(os.path.normcase(ROOT) + os.sep) or key.startswith(OUTSIDE) or "__pycache__" in key:
        return None
    return os.path.relpath(full, ROOT).replace(os.sep, "/")


# ----- A tool, run with what it reads and writes noted.

def run_one(name, target):
    """In a process of its own: runs a tool and writes what it read, listed and wrote."""
    import runpy
    read, listed, written = {}, set(), set()
    real_stat, real_time = os.stat, os.path.getmtime

    def seen(path):
        """What a file was like when it was first looked at: one changed while the tool ran has to count as changed."""
        where = inside(path)
        if where is None or where in read:
            return
        try:
            now = real_stat(os.path.join(ROOT, where))
        except OSError:
            read[where] = None
            return
        if not stat.S_ISDIR(now.st_mode):
            read[where] = [now.st_size, now.st_mtime_ns]

    def heard(event, args):
        if event == "open":
            path, mode, flags = args
            if isinstance(path, int):
                return
            writes = any(c in mode for c in "wax+") if isinstance(mode, str) else bool((flags or 0) & (os.O_WRONLY | os.O_RDWR))
            if not writes:
                seen(path)
            elif (where := inside(path)) is not None:
                written.add(where)
        elif event in ("os.listdir", "os.scandir"):
            if (where := inside(args[0] if args and args[0] is not None else ".")) is not None:
                listed.add(where)
        elif event == "os.rename":
            source, end = inside(args[0]), inside(args[1])
            written.discard(source)
            if end is not None:
                written.add(end)
        elif event == "os.remove":
            written.discard(inside(args[0]))

    def noting(function):
        def asks(path, *rest, **named):
            seen(path)
            return function(path, *rest, **named)
        return asks

    sys.addaudithook(heard)
    for name_of in ("exists", "lexists", "isfile", "isdir", "getmtime", "getsize"):
        setattr(os.path, name_of, noting(getattr(os.path, name_of)))
    os.stat = noting(os.stat)
    if name not in KNOWS_BY_ITSELF:
        # Some tools leave their work for later if what they wrote is newer than its sources. Whether it has to be done is known here, so for them it is old.
        noting_time = os.path.getmtime
        os.path.getmtime = lambda path: noting_time(path) and (0.0 if (inside(path) or "").startswith("build/") else real_time(path))
    path = os.path.join(ROOT, "tools", name + ".py")
    sys.argv = [path]
    seen(path)
    code = 0
    try:
        runpy.run_path(path, run_name="__main__")
    except SystemExit as end:
        code = end.code if isinstance(end.code, int) else 0 if end.code is None else 1
        if isinstance(end.code, str):
            print(end.code)
    sys.stdout.flush()
    for module in list(sys.modules.values()):
        if getattr(module, "__file__", None):
            seen(module.__file__)
    # Its own part in it is not theirs, and Python lists tools/ to look for what they import.
    read.pop("tools/prepare.py", None)
    listed.discard("tools")
    # Of what it both read and wrote, as palettes.txt, what counts is how it left it.
    for where in written & read.keys():
        del read[where]
        seen(os.path.join(ROOT, where))
    report = json.dumps({"in": read, "dirs": sorted(listed), "out": sorted(written)})
    with open(target, "w", encoding="utf-8") as out:
        out.write(report)
    return code


# ----- What changed.

class Files:
    """What the project's files are like now, each looked at once."""

    def __init__(self):
        self.stats, self.hashes, self.lists = {}, {}, {}

    def stat(self, path):
        if path not in self.stats:
            try:
                now = os.stat(os.path.join(ROOT, path))
                self.stats[path] = [now.st_size, now.st_mtime_ns]
            except OSError:
                self.stats[path] = None
        return self.stats[path]

    def hash(self, path):
        if path not in self.hashes:
            now = self.stat(path)
            self.hashes[path] = None
            if now is not None and now[0] <= MOST_HASHED:
                with open(os.path.join(ROOT, path), "rb") as file:
                    self.hashes[path] = hashlib.blake2b(file.read(), digest_size=16).hexdigest()
        return self.hashes[path]

    def names(self, path):
        if path not in self.lists:
            try:
                self.lists[path] = hashlib.blake2b("\n".join(sorted(os.listdir(os.path.join(ROOT, path)))).encode("utf-8", "replace"), digest_size=16).hexdigest()
            except OSError:
                self.lists[path] = None
        return self.lists[path]

    def same(self, path, known):
        """Whether a file is as it was noted, None for not there, and if only its time changed the note takes the new one."""
        now = self.stat(path)
        if now is None or known is None:
            return now is None and known is None
        if now[0] != known[0]:
            return False
        if now[1] == known[1]:
            return True
        if known[2] is None or self.hash(path) != known[2]:
            return False
        known[1] = now[1]
        self.touched = True
        return True

    touched = False

    def forget(self, path):
        self.stats.pop(path, None)
        self.hashes.pop(path, None)


def changed(entry, files):
    """Why a tool has to run again, or None."""
    if entry is None:
        return "the first time"
    for path, known in entry["in"].items():
        if not files.same(path, known):
            return path
    for path, known in entry["dirs"].items():
        if files.names(path) != known:
            return path + "/"
    for path, known in entry["out"].items():
        if not files.same(path, known):
            return path
    return None


def noted(report, files, seconds):
    """What a tool's run is kept as."""
    out = set(report["out"])
    for path in out:
        files.forget(path)
    return {
        "in": {path: known and [*known, files.hash(path) if files.stat(path) == known else None] for path, known in report["in"].items()},
        # The folders that it writes in are its own business.
        "dirs": {path: files.names(path) for path in report["dirs"] if not path.startswith("build")},
        "out": {path: (now := files.stat(path)) and [*now, files.hash(path)] for path in out if path not in report["in"]},
        "seconds": round(seconds, 1),
    }


def read_record():
    try:
        with open(RECORD, encoding="utf-8") as file:
            record = json.load(file)
        return record["tools"] if record.get("format") == FORMAT else {}
    except (OSError, ValueError, KeyError, AttributeError):
        return {}


def write_record(tools):
    with open(RECORD + ".new", "w", encoding="utf-8") as out:
        json.dump({"format": FORMAT, "tools": tools}, out)
    os.replace(RECORD + ".new", RECORD)


# ----- All of them.

def prepare(everything=False):
    """Runs what has to run. True if none failed."""
    os.makedirs(BUILD, exist_ok=True)
    tools = {} if everything else read_record()
    first_time = not tools
    files = Files()
    failed, reasons, done = [], {}, []

    def ask(names):
        """Which of them have to run, with why."""
        needed = {name: reason for name in names if (reason := changed(tools.get(name), files)) is not None}
        reasons.update(needed)
        return list(needed)

    def run(name):
        report = os.path.join(BUILD, f"prepared.{name}.tmp")
        start = time.time()
        ended = subprocess.run([sys.executable, "-I", os.path.abspath(__file__), "--one", name, report], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        return name, ended.returncode, ended.stdout.decode(locale.getencoding(), "replace").strip(), report, time.time() - start

    def finish(result, of):
        name, code, said, report, seconds = result
        done.append(name)
        print(f"[prepare] {len(done)} of {of}: {name}, {seconds:.1f} s" + ("" if first_time else f", for {reasons[name]}"), flush=True)
        for line in said.splitlines() if code not in (0, LEFT) else [line[:LONGEST_SAID] for line in said.splitlines()]:
            print("  " + line, flush=True)
        told = None
        if os.path.exists(report):
            with open(report, encoding="utf-8") as file:
                told = json.load(file)
            os.remove(report)
        tools.pop(name, None)
        if code == 0 and told is not None:
            tools[name] = noted(told, files, seconds)
        elif code != LEFT:
            failed.append(name)
        # At each one, so that closing the window in the middle of the first time loses nothing of what was done.
        write_record(tools)

    alone, rest = ask(name for name, folder in FIRST.items() if os.path.isdir(os.path.join(ROOT, "art", folder))), ask(STEPS)
    if first_time:
        print("[prepare] The pictures, the sounds and the music are being made ready. All of it is only done once.", flush=True)
    for name in alone:
        finish(run(name), len(alone) + len(rest))
    if alone:
        rest = ask(STEPS)  # What they wrote may be what others read.
    if rest:
        with ThreadPoolExecutor(JOBS) as pool:
            for result in as_completed([pool.submit(run, name) for name in rest]):
                finish(result.result(), len(alone) + len(rest))
    elif files.touched:
        write_record(tools)
    if failed:
        print("[prepare] These failed, and what they make stays as it was: " + ", ".join(failed))
    return not failed


def main():
    if len(sys.argv) == 4 and sys.argv[1] == "--one":
        return run_one(sys.argv[2], sys.argv[3])
    sys.stdout.reconfigure(errors="replace")
    sys.stderr = sys.stdout  # play_320x224.cmd hides the other one, for a PC with no py.
    return 0 if prepare("--all" in sys.argv[1:]) else 3


if __name__ == "__main__":
    sys.exit(main())
