"""The editor of enemies: a map of each level in the browser, with the game's own enemies, to look at, and the player's, to place and move with the
mouse, and a button that starts the game right there. editor.cmd starts it. It writes spawns.txt (see tools/spawns.py), which the game reads again as it
changes. All of it stays on this PC: the page is served to it alone.

  python -I tools/editor.py [--port N] [--no-browser]
"""
import ctypes
import io
import json
import os
import re
import socket
import struct
import subprocess
import sys
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "editor")]
import dbg
import fights
import levels
import pictures
import prepare
import spawns

ROOT = os.path.dirname(HERE)
BUILD = os.path.join(ROOT, "build")
KEPT = os.path.join(BUILD, "editor")  # What is made once: the levels' pictures, and the state that a test starts from.
GAME = os.path.join(BUILD, "MetalSlugAdvanceRecomp.exe")
PORT = 8765

# The game's own things, by their type: which are enemies, and what they are called. What is not here is shown as a small mark with its number.
ENEMY, PERSON, ITEM, WAY, LOCK = "enemy", "person", "item", "way", "lock"


def who(name, es="", en=""):
    """An enemy that spawns.py has, called the same, with more in brackets if it is another of its type."""
    kind = spawns.KINDS[name]
    return ENEMY, f"{kind['es']}{es}", f"{kind['en']}{en}"


def rebel(es, en):
    return ENEMY, f"Soldado rebelde ({es})", f"Rebel Soldier ({en})"


NAMES = {
    0x06: (ITEM, "Avión para vos", "Plane to ride"), 0x08: who("diver"), **{kind: rebel("bazuca, flotando", "Bazooka, Floating") for kind in (0x09, 0x0A)},
    0x0B: (ENEMY, "Soldado rebelde", "Rebel Soldier"), 0x0C: who("soldier"), 0x0D: who("miner"), 0x0E: rebel("granadas y minas", "Grenades and Mines"), 0x0F: who("knife"),
    0x10: who("rocket"), 0x11: who("roller"), 0x12: rebel("cohetes y bombas", "Rockets and Bombs"), 0x13: who("mixed"),
    0x16: who("mortar"), **{kind: who("rifle") for kind in (0x17, 0x18, 0x19)},
    **{kind: who("bazooka") for kind in range(0x1A, 0x2C)}, 0x29: who("parachute"), 0x2C: rebel("bazuca, en una ventana", "Bazooka, at a window"), **{kind: who("shield") for kind in range(0x2D, 0x32)},
    **{kind: who("bats") for kind in (0x32, 0x33, 0x34, 0x35, 0xD2)},
    **{kind: who("kamikaze") for kind in (0x36, 0x38)}, **{kind: who("sword") for kind in (0x37, 0x39)}, 0x3A: (ENEMY, "Soldado japonés", "Japanese Soldier"),
    0x3B: who("plane"), 0x3C: who("plane", " (de paso)", " (Fly-by)"), **{kind: who("biker") for kind in range(0x3D, 0x42)},
    0x43: who("tank"), 0x44: who("tank"), 0x45: who("tank2"), 0x4D: who("bomber"), 0x4E: who("tower"), 0x4F: who("graytank"), 0x51: who("graytank"), 0x55: who("helicopter"),
    0x71: who("native"), 0x72: who("axe"), 0x73: (ENEMY, "Nativo", "Native"), 0x74: who("launcher"), 0xC6: who("maggots"), 0xC7: who("maggots"),
    0xB7: who("rock"), 0xCC: who("squid"), 0xCD: who("seamine"), 0x56: who("minisub"), 0x57: who("u25u"),
    **{spawns.KINDS[name]["type"]: (what, spawns.KINDS[name]["es"], spawns.KINDS[name]["en"]) for name, what in (("hidden", ITEM), ("hiddenold", PERSON), ("hiddenrookie", PERSON), ("old", PERSON),
        ("oldhangs", PERSON), ("oldpost", PERSON), ("rookie", PERSON), ("rookiehangs", PERSON), ("rookiepost", PERSON), ("box", ITEM), ("trunk", ITEM), ("rumi", PERSON))},
    0x6B: (LOCK, "Pelea: la cámara se queda", "Fight: the camera stays"), 0x70: (WAY, "Salida", "Way out"),
}


# ----- What the ROM says of a level.

def level_of(mission, part):
    return fights.level_of(mission, part)


def originals(level):
    """Everything the game puts in a level, for the page."""
    listed, waves, found, big, over = fights.records(level), {}, [], spawns.big_weapons(), fights.after_fights(level)
    locks = {fight["at"]: (number, fight) for number, fight in enumerate(fights.fights_of(level, listed), 1)}
    for number, fight in locks.values():
        for which, wave in enumerate(fight["waves"], 1):
            waves.update({at: (number, which) for at in wave["who"]})
        waves.update({at: (number, 0) for at in fight["prize"]})  # What it leaves at its end.
    for at, group, kind, x, y, words in listed:
        what, es, en = NAMES.get(kind, ("thing", f"Cosa del nivel {kind:02X}", f"Thing {kind:02X}"))
        one = {"type": kind, "x": x, "y": y, "what": what, "es": es, "en": en}
        if at in waves:
            one["fight"], one["wave"] = waves[at]
        if 0x0B <= kind <= 0x15 and len(words) > 5:
            one["color"] = words[5] & 3
        if kind in spawns.GIVERS and len(words) > spawns.GIVERS[kind]:
            one["gives"] = big.get(at, words[spawns.GIVERS[kind]] & 0xFF)
        if kind in spawns.HIDDEN:
            one["color"], one["many"] = words[0] & 3, words[1]  # Its size, which its pictures go by, and how many it gives.
        if any(level_of(*where) == level and spawns.can_move(*where, kind) for where in spawns.WATERS):
            one["free"] = True  # It can be moved, and taken away.
        if at in over:
            one["over"] = over[at]  # It only comes with so many of the part's fights over.
        if at in locks:
            one["fight"], one["box"], one["waves"] = locks[at][0], locks[at][1]["box"], len(locks[at][1]["waves"])
        found.append(one)
    return found


class Map:
    """What one can stand on, as msa::map_solid has it."""
    SLOPES = {0xE4: (0, 8), 0xE5: (8, 0), 0xE8: (0, 4), 0xEC: (4, 8), 0xED: (8, 4), 0xE9: (4, 0), 0xF0: (0, 2), 0xF4: (2, 4), 0xF8: (4, 6), 0xFC: (6, 8), 0xFD: (8, 6), 0xF9: (6, 4),
              0xF5: (4, 2), 0xF1: (2, 0), 0xE0: (-8, 8), 0xE1: (8, -8), 0xDC: (0, 16), 0xDD: (16, 0)}

    def __init__(self, level):
        header = levels.u32(levels.LEVELS + level * 0x24)
        self.height, self.width = levels.u16(header + 4), levels.u16(header + 6)
        # The end of Mission 3 part 1's low cave goes on as water.cpp makes it, with the player's picture of the level.
        self.longer_cave = level == 11 and os.path.exists(os.path.join(BUILD, "scenery", "080986F0.bin"))
        self.regions = [(x0, y0, x1, y1, levels.u32(chunk + 16)) for x0, y0, x1, y1, chunk in levels.regions_of(levels.u32(header + 0xC))]

    def word(self, column, row):
        """A tile's, by its column and its row from the bottom."""
        down = self.height // 8 - 1 - row
        if self.longer_cave and row < 14 and column > 140:
            column = 140
        for x0, y0, x1, y1, flags in self.regions:
            if x0 <= column >> 1 <= x1 and y0 <= down >> 1 <= y1:
                if flags == 0:
                    return 0
                start = flags + (column - x0 * 2) * 2
                return levels.u16(start + (down - y0 * 2 + levels.u16(start)) * 2)
        return 0

    def ground(self, word):
        """How high the ground is at a tile's left and right, or None if it holds nothing."""
        shape, over = word & 0xFF, word >> 8
        if word == 0 or shape == 0x02 or (shape >= 0xDC and shape & 2) or (over == 0x81 and 0xC8 <= shape <= 0xCB) or (over & 0x3F) == 4 or shape == 0x01:
            return None
        return self.SLOPES.get(shape, (8, 8))

    def floors(self):
        """For each column of 8 pixels, the floors there: their height at its left and at its right. Walls have none but on their top."""
        found = []
        for column in range(self.width // 8):
            here, above = [], None
            for row in range(self.height // 8, -1, -1):
                ground = self.ground(self.word(column, row))
                if ground and not above and max(ground) > 0:
                    here.append([row * 8 + ground[0], row * 8 + ground[1]])
                above = ground
            found.append(here)
        return found


# ----- The levels' pictures, made once and again as their colors or their painted art change.

_drawing = threading.Lock()


def stamp():
    places = [os.path.join(ROOT, "palettes.txt"), os.path.join(BUILD, "scenery"), os.path.join(HERE, "editor", "pictures.py"), os.path.join(HERE, "editor.py"), os.path.join(HERE, "spawns.py"), os.path.join(HERE, "fights.py")]
    return "-".join(str(int(os.path.getmtime(place))) for place in places if os.path.exists(place))


def level_data(level):
    with _drawing:
        folder = os.path.join(KEPT, "levels")
        name = os.path.join(folder, f"{level:03d}")
        if os.path.exists(name + ".json"):
            data = json.load(open(name + ".json", encoding="utf-8"))
            if data["stamp"] == stamp():
                return data
        os.makedirs(folder, exist_ok=True)
        ground = Map(level)
        ways = levels.u32(levels.LEVELS + level * 0x24 + 0x14)
        data = {"stamp": stamp(), "level": level, "start": [levels.s16(ways), levels.s16(ways + 4)], "width": ground.width, "height": ground.height, "layers": [], "floors": ground.floors(), "originals": originals(level)}
        for i, (record, picture, left, top) in enumerate(pictures.draw_level(level)):
            picture.save(f"{name}_{i}.png")
            far = (record["width"], record["height"]) != (record["world_width"], record["world_height"])
            data["layers"].append({"url": f"/level/{level}/{i}.png?{data['stamp']}", "left": left, "top": top, "w": picture.width, "h": picture.height, "far": far, "lw": record["width"], "lh": record["height"]})
        json.dump(data, open(name + ".json", "w", encoding="utf-8"))
        return data


_icons = {}


def icon(name):
    """The strip of a thing: type_color, or i and an item's number."""
    if name not in _icons:
        if name == "hyakutaro":
            frames, still = pictures.item(spawns.JOINS), 0
        elif name in pictures.OWN:
            frames, still = pictures.OWN[name](), 0
        elif name[0] == "i":
            frames, still = pictures.item(int(name[1:])), 0
        else:
            kind, color = map(int, name.split("_"))
            frames, still = pictures.frames_of(kind, color), pictures.STILL.get(kind, 0)
        strip, how = pictures.strip(frames, still)
        if strip is None:
            _icons[name] = (None, None)
        else:
            data = io.BytesIO()
            strip.save(data, "PNG")
            _icons[name] = (data.getvalue(), how)
    return _icons[name]


def all_icons():
    names = {f"{kind}_0" for kind in NAMES} | {f"i{number}" for number in range(1, 34)} | {f"i{number}" for number, _, _ in spawns.ITEMS.values()}
    names |= {f"{kind['type']}_{color}" for kind in spawns.KINDS.values() for color in (range(4) if kind.get("colors") else range(3) if kind.get("sizes") else (0,))}
    names |= {f"{kind}_{color}" for kind in range(0x0B, 0x16) for color in range(4)} | {kind["icon"] for kind in spawns.KINDS.values() if kind.get("icon")}
    return {name: icon(name)[1] for name in sorted(names) if icon(name)[1]}


def cards():
    """What the 100 cards are called, in the game's English texts."""
    table, found = levels.u32(0x083CEC54), []
    for number in range(spawns.CARDS):
        at = levels.u32(table + (201 + number) * 4)
        text = bytes(levels.u8(at + i) for i in range(24)).lstrip(b"\x02\x00\x01")
        found.append(text.split(b"\x00")[0].split(b"\x02")[0].decode("ascii", "replace").strip())
    return found


def page_data():
    places, wrong = spawns.read()
    parts = [{"mission": mission, "part": part, "level": level_of(mission, part)} for mission, count in levels.PARTS.items() for part in range(count)]
    kinds = [{"name": name, "type": kind["type"], "group": kind["group"], "es": kind["es"], "en": kind["en"], "colors": bool(kind.get("colors")), "crews": spawns.CREWS if kind.get("crew") else (), "starts": kind.get("starts", ("stand",)),
              "gives": kind.get("gives"), "several": spawns.MOST_CARRIED if kind.get("several") else 0, "sizes": spawns.SIZES if kind.get("sizes") else (), "toughs": list(spawns.TOUGH) if kind.get("sizes") else (), "ropes": spawns.ROPES if kind.get("ropes") else (), "looks": not kind.get("gives") or bool(kind.get("looks")), "always": bool(kind.get("always")), "amount": kind.get("amount", 1), "icon": kind.get("icon"), "own": bool(kind.get("own")),
              "moves": bool(kind["flags"] & spawns.MOVES), "flies": bool(kind["flags"] & spawns.FLIES), "falls": bool(kind["flags"] & spawns.FALLS), "rolls": bool(kind["flags"] & spawns.ROLLS)} for name, kind in spawns.KINDS.items()]
    return {"parts": parts, "kinds": kinds, "items": [{"name": name, "number": number, "es": es, "en": en} for name, (number, es, en) in spawns.ITEMS.items()], "cards": cards(), "icons": all_icons(), "joins": spawns.JOINS, "joiners": spawns.JOINERS, "places": places, "wrong": wrong, "most": spawns.MOST}


# ----- The game: started in a window of its own, with a save of its own, and asked through its debug port.

def closes_with_this(process):
    """The game ends with the editor, also when its window is closed at once: both are in a job that Windows ends with its last handle."""
    if os.name != "nt":
        return
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.CreateJobObjectW.restype = ctypes.c_void_p
    if not hasattr(closes_with_this, "job"):
        closes_with_this.job = ctypes.c_void_p(kernel.CreateJobObjectW(None, None))
        limits = (ctypes.c_ubyte * 144)()  # JOBOBJECT_EXTENDED_LIMIT_INFORMATION, with its LimitFlags at 16.
        struct.pack_into("<I", limits, 16, 0x2000)  # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
        kernel.SetInformationJobObject(closes_with_this.job, 9, limits, len(limits))
    kernel.AssignProcessToJobObject(closes_with_this.job, ctypes.c_void_p(int(process._handle)))


def bring_to_front(process):
    """The game's window over the browser. Windows only lets whoever has the front give it, so for an instant this shares its input."""
    if os.name != "nt":
        return
    user, kernel, found = ctypes.WinDLL("user32"), ctypes.WinDLL("kernel32"), []
    user.GetForegroundWindow.restype = ctypes.c_void_p

    @ctypes.WINFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p)
    def look(window, _):
        owner = ctypes.c_ulong()
        user.GetWindowThreadProcessId(ctypes.c_void_p(window), ctypes.byref(owner))
        if owner.value == process.pid and user.IsWindowVisible(ctypes.c_void_p(window)):
            found.append(ctypes.c_void_p(window))
        return 1

    user.EnumWindows(look, None)
    if not found:
        return
    front, mine = user.GetWindowThreadProcessId(ctypes.c_void_p(user.GetForegroundWindow()), None), kernel.GetCurrentThreadId()
    user.AttachThreadInput(mine, front, 1)
    if user.IsIconic(found[0]):
        user.ShowWindow(found[0], 9)
    user.BringWindowToTop(found[0])
    user.SetForegroundWindow(found[0])
    user.AttachThreadInput(mine, front, 0)


class Game:
    STATE = os.path.join(KEPT, "start.state")  # In a level, with a soldier chosen: where every test starts from.
    ASKED, KEPT_WORDS, MANAGER, POOL, PLAYER, CHEATS = 0x0200FF40, 0x0200FD40, 0x02000100, 0x02004AE0, 0x020048A0, 0x03002AF8
    PLAYS, FREE, ACTOR = 0x08009319, 0x080040A9, 0xD0

    def __init__(self):
        self.lock, self.process, self.session, self.port, self.doing = threading.RLock(), None, None, 0, ""

    def alive(self):
        return self.process is not None and self.process.poll() is None

    def environment(self):
        more = {"MSA_EDITOR": "1", "GBARECOMP_SELFHEAL_RECOMPILE": "0", "GBARECOMP_DIAGNOSTICS": "0"}
        path = r"C:\msys64\mingw64\bin" + os.pathsep + os.environ.get("PATH", "")
        return {**{k: v for k, v in os.environ.items() if k != "MSA_WARP"}, **more, "PATH": path}

    def command(self, *more):
        return [GAME, "--config", "game.toml", "--save-path", os.path.join(KEPT, "test.sav"), *more]

    @staticmethod
    def free_port():
        with socket.socket() as one:
            one.bind(("127.0.0.1", 0))
            return one.getsockname()[1]

    def open_session(self, seconds=20):
        last = time.time() + seconds
        while time.time() < last and self.alive():
            try:
                self.session = dbg.Session(self.port)
                self.session.request({"cmd": "ping"})
                return
            except (OSError, SystemExit):
                time.sleep(0.1)
        raise RuntimeError("the game did not start")

    def make_state(self):
        """From a blank save to the first level, with no window, as fast as it goes."""
        save = os.path.join(KEPT, "test.sav")
        if os.path.exists(save):
            os.remove(save)
        self.port = self.free_port()
        self.process = subprocess.Popen(self.command("--tcp", str(self.port)), cwd=ROOT, env={**self.environment(), "MSA_WARP": "0:0"}, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            self.open_session()
            for buttons, frames in (("", 820), ("START", 90), ("START", 120), ("A", 60), ("A", 60), ("A", 60), ("A", 400), ("A", 60)):
                if buttons:
                    self.session.run(6, dbg.keyinput(buttons))
                self.session.run(frames)
            for _ in range(60):
                if self.word(self.MANAGER + 8) == self.PLAYS:
                    break
                self.session.run(20)
            else:
                raise RuntimeError("the way to the first level did not end there")
            self.session.request({"cmd": "savestate_save", "path": self.STATE.replace("\\", "/")})
        finally:
            self.process.kill()
            self.process.wait()
            self.process = self.session = None

    def read(self, address, length):
        area = "read_ewram" if address < 0x03000000 else "read_iwram"
        return bytes.fromhex(self.session.request({"cmd": area, "addr": hex(address), "len": length})["data"])

    def word(self, address):
        return struct.unpack("<I", self.read(address, 4))[0]

    def write(self, address, data):
        self.session.request({"cmd": "write_mem", "addr": address, "hex": bytes(data).hex()})

    def play(self, mission, part, x, y, invincible, over=0):
        with self.lock:
            os.makedirs(KEPT, exist_ok=True)
            if not self.alive():
                if not os.path.exists(GAME):
                    raise RuntimeError("build/MetalSlugAdvanceRecomp.exe is not there")
                if not os.path.exists(self.STATE):
                    self.doing = "first"
                    self.make_state()
                self.doing = "starting"
                self.port = self.free_port()
                log = open(os.path.join(KEPT, "game.log"), "w", encoding="utf-8")
                self.process = subprocess.Popen(self.command("--tcp-observe", str(self.port), "--fullscreen=0"), cwd=ROOT, env=self.environment(), stdout=log, stderr=log)
                closes_with_this(self.process)
                self.open_session()
            self.session.request({"cmd": "savestate_load", "path": self.STATE.replace("\\", "/")})
            flags = struct.unpack("<H", self.read(self.CHEATS, 2))[0]
            self.write(self.CHEATS, struct.pack("<H", flags | 0x80 if invincible else flags & ~0x80))
            self.write(self.ASKED + 4, struct.pack("<BBBBii", mission, part, *fights.done_before(level_of(mission, part), x, y, over), x, y))
            self.write(self.ASKED, b"EDGO")
            bring_to_front(self.process)
            self.doing = ""

    def stop(self):
        with self.lock:
            if self.alive():
                self.process.kill()
                self.process.wait()
            self.process = self.session = None

    def live(self):
        """Where everyone is just now, for the map."""
        if not self.lock.acquire(timeout=0.05):
            return {"running": True, "doing": self.doing}
        try:
            if not self.alive():
                self.process = self.session = None
                return {"running": False}
            manager = self.word(self.MANAGER + 0xCC)
            mission, part = self.read(manager + 6, 2)
            found = {"running": True, "mission": mission, "part": part, "playing": self.word(self.MANAGER + 8) == self.PLAYS}
            place = lambda body: struct.unpack("<hhh", self.read(body + 0x16, 6))[::2]
            found["player"] = place(self.word(self.PLAYER + 0xA4))
            found["camera"] = [struct.unpack("<h", self.read(a, 2))[0] for a in (0x0300443A, 0x0300443E)]
            pool, kinds = self.read(self.POOL, 128 * self.ACTOR), []
            for i in range(128):
                state, kind = struct.unpack_from("<I", pool, i * self.ACTOR + 8)[0], struct.unpack_from("<H", pool, i * self.ACTOR + 4)[0]
                if state != self.FREE and NAMES.get(kind, ("",))[0] == ENEMY and 0x08030000 <= state < 0x08072000:
                    kinds.append([kind, *place(struct.unpack_from("<I", pool, i * self.ACTOR + 0xA4)[0])])
            found["enemies"] = kinds
            return found
        except (OSError, KeyError, ValueError, TypeError, struct.error, SystemExit):  # dbg ends so when the game closes.
            return {"running": self.alive()}
        finally:
            self.lock.release()


game = Game()


# ----- The page's server.

class Handler(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def send(self, data, kind="application/json; charset=utf-8", code=200, keep=False):
        if not isinstance(data, bytes):
            data = json.dumps(data, ensure_ascii=False).encode("utf-8")
        try:
            self.send_response(code)
            self.send_header("Content-Type", kind)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "max-age=86400" if keep else "no-store")
            self.end_headers()
            self.wfile.write(data)
        except (ConnectionError, OSError):
            pass

    def from_here(self):
        """Only this PC's own page: other sites that the browser has open cannot ask for anything."""
        return (self.headers.get("Host") or "").split(":")[0] in ("127.0.0.1", "localhost")

    def do_GET(self):
        path = self.path.split("?")[0]
        if not self.from_here():
            return self.send({"error": "no"}, code=403)
        try:
            if path == "/":
                return self.send(open(os.path.join(HERE, "editor", "page.html"), "rb").read(), "text/html; charset=utf-8")
            if path in ("/page.js", "/text.js"):
                return self.send(open(os.path.join(HERE, "editor", path[1:]), "rb").read(), "text/javascript; charset=utf-8")
            if path == "/data.json":
                return self.send(page_data())
            if path == "/live":
                return self.send(game.live())
            if match := re.fullmatch(r"/level/(\d+)\.json", path):
                if int(match[1]) < 102:
                    return self.send(level_data(int(match[1])))
            if match := re.fullmatch(r"/level/(\d+)/(\d)\.png", path):
                name = os.path.join(KEPT, "levels", f"{int(match[1]):03d}_{match[2]}.png")
                if os.path.exists(name):
                    return self.send(open(name, "rb").read(), "image/png", keep=True)
            if match := re.fullmatch(r"/icon/(i\d+|\d+_[0-3]|hyakutaro|madoka|goldenbat|row|missiles)\.png", path):
                if data := icon(match[1])[0]:
                    return self.send(data, "image/png")
        except (Exception, SystemExit) as error:  # The page says what went wrong.
            return self.send({"error": f"{type(error).__name__}: {error}"}, code=500)
        self.send({"error": "not here"}, code=404)

    def do_POST(self):
        # A header that another site cannot send without this server's leave.
        if not self.from_here() or self.headers.get("X-Editor") != "1":
            return self.send({"error": "no"}, code=403)
        try:
            given = json.loads(self.rfile.read(min(int(self.headers.get("Content-Length") or 0), 4 << 20)) or b"{}")
            if self.path == "/save":
                places = [spawns.clean(place) for place in given["places"]]
                spawns.write(places)
                spawns.convert(spawns.read()[0])
                return self.send({"ok": True, "count": len(places)})
            if self.path == "/play":
                game.play(int(given["mission"]), int(given["part"]), int(given["x"]), int(given["y"]), bool(given.get("invincible")), int(given.get("over") or 0))
                return self.send({"ok": True})
            if self.path == "/stop":
                game.stop()
                return self.send({"ok": True})
        except (Exception, SystemExit) as error:
            return self.send({"error": f"{type(error).__name__}: {error}"}, code=500)
        self.send({"error": "not here"}, code=404)


class Server(ThreadingHTTPServer):
    allow_reuse_address = False  # On Windows a second one would share the port.
    daemon_threads = True


def main():
    port = int(sys.argv[sys.argv.index("--port") + 1]) if "--port" in sys.argv else PORT
    os.makedirs(KEPT, exist_ok=True)
    prepare.prepare()  # The pictures it shows, and those of the game it starts.
    spawns.convert(spawns.read()[0])
    address = f"http://127.0.0.1:{port}/"
    try:
        server = Server(("127.0.0.1", port), Handler)
    except OSError:
        # It is open already, in another window of this.
        print(f"The editor is already open: {address}")
        if "--no-browser" not in sys.argv:
            webbrowser.open(address)
        return
    print(f"The editor is at {address}\nClose this window to end it.")
    if "--no-browser" not in sys.argv:
        webbrowser.open(address)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        game.stop()


if __name__ == "__main__":
    main()
