"""The enemies of the player's own, for src/mods/spawns.cpp: build/spawns.txt, in numbers, from spawns.txt, which the editor (tools/editor.py) writes
and can also be changed by hand.

A line of spawns.txt is a part of a mission, as the test menu's Go to counts them, from 0, a place in it, in pixels from the left and up from the bottom
of the level, with the feet there, a kind of KINDS, and what is not as usual:

  0:5  206 192  soldier  start=lookout look=left
  4:1  1026 128 rifle    start=cover look=left color=blue times=3 wait=4

  look=left|right      which way it looks at first. left if it is not said
  color=green|yellow|blue|red    the uniform, for soldiers
  start=stand|chat|lookout|cover|prone   how it is when you get there, for those of its kind that have it
  from=left|right|sky  comes in by a side of the view, or falls, and not where it is put
  times=N              how many come in all, one after the other, 0 for no end. 1 if it is not said
  wait=S               how many seconds from one to the next
  id=N after=N         it waits until the one with that id is over
  crew=any|soldier|rocket|nobody   who comes out of a Di-Cokka once it is broken, in the uniform of its color

  python -I tools/spawns.py
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "spawns.txt")
TARGET = os.path.join(ROOT, "build", "spawns.txt")
MOVES, FLIES, FALLS, ROLLS = 1, 2, 4, 8  # As in spawns.cpp. What rolls cannot come from the sky: the game puts it on the floor under it at once.
COLORS = ("green", "yellow", "blue", "red")
STARTS = ("stand", "lookout", "cover", "chat", "prone")
FROMS = ("place", "left", "right", "sky")
MOST = 128  # In a part.
CREWS = ("any", "soldier", "rocket", "nobody")  # Who comes out of a tank as it breaks, as in dicokka.cpp.


def grunt(name_es, name_en, kind, first=0, every=60, shots=900):
    return {"type": kind, "words": [0, first, every, shots, 1, 0, 0], "flags": MOVES, "group": "soldiers", "es": name_es, "en": name_en, "colors": True, "starts": ("stand", "chat", "lookout", "prone")}


def kind(group, name_es, name_en, number, words, flags=MOVES, **more):
    return {"type": number, "words": words, "flags": flags, "group": group, "es": name_es, "en": name_en, **more}


JAPANESE = [0, 0, 0xFFFF, 0, 0, 0, 0, 0]
# Each kind's number in the game and the words of its record, as the levels have them most of the time.
KINDS = {
    "soldier": grunt("Soldado con granadas", "Soldier, grenades", 0x0C),
    "knife": grunt("Soldado con cuchillo", "Soldier, knife", 0x0F, every=45, shots=0),
    "roller": grunt("Soldado con bombas rodantes", "Soldier, rolling bombs", 0x11),
    "rocket": grunt("Soldado con cohetes", "Soldier, rockets", 0x10),
    "miner": grunt("Soldado con minas", "Soldier, mines", 0x0D),
    "mixed": grunt("Soldado con todo", "Soldier, all of them", 0x13),
    "rifle": kind("soldiers", "Soldado con rifle", "Rifle soldier", 0x17, [0, 1], colors=True, starts=("stand", "cover")),
    "mortar": kind("soldiers", "Soldado con mortero", "Mortar soldier", 0x16, [1, 0, 0, 0], 0, colors=True),
    "bazooka": kind("soldiers", "Soldado con bazuca", "Bazooka soldier", 0x1B, [0, 3, 3], colors=True),
    "shield": kind("soldiers", "Soldado con escudo", "Shield soldier", 0x2D, [2, 0, 0, 0], colors=True),
    "parachute": kind("soldiers", "Paracaidista con bazuca", "Bazooka parachutist", 0x29, [1, 3, 0, 0, 0], FALLS, colors=True),
    "biker": kind("soldiers", "Motociclista", "Biker", 0x40, [0x3C, 0], MOVES | ROLLS),
    "diver": kind("soldiers", "Buzo (en el agua)", "Diver (in water)", 0x08, [1, 1, 20], 0),
    "kamikaze": kind("others", "Japonés con bombas", "Japanese soldier, bombs", 0x36, [0, 1, 0, 0, *JAPANESE]),
    "sword": kind("others", "Japonés con espada", "Japanese soldier, sword", 0x37, [1, 1, 0, 0, *JAPANESE]),
    "native": kind("others", "Nativo con antorcha", "Native, torch", 0x71, [0, 200, 1, 40, 200]),
    "axe": kind("others", "Nativo con hacha", "Native, axe", 0x72, [0, 200, 1, 150, 200]),
    "bats": kind("others", "Murciélagos", "Bats", 0x33, [0, 1, 1, 0], FLIES),
    "maggots": kind("others", "Gusanos", "Maggots", 0xC7, [3, 0, 0, 0], 0),
    "tank": kind("vehicles", "Tanque verde", "Green tank", 0x43, [0, 1, 0], MOVES | ROLLS),
    "tank2": kind("vehicles", "Tanque verde con mortero", "Green tank, mortar", 0x45, [0, 1, 0], MOVES | ROLLS),
    "dicokka": kind("vehicles", "Di-Cokka", "Di-Cokka", 0x46, [0, 1, 0], MOVES | ROLLS, colors=True, crew=True),
    "graytank": kind("vehicles", "Tanque gris con tripulación", "Gray tank with a crew", 0x51, [1, 0, 1, 0, 0], MOVES | ROLLS),
    "tower": kind("vehicles", "Tanque torre", "Tower tank", 0x4E, [0, 0, 0x80, 0xDC, 0, 0], MOVES | ROLLS),
    "launcher": kind("vehicles", "Lanzamisiles", "Missile launcher", 0x74, [30, 90, 0, 0], 0),
    "helicopter": kind("vehicles", "Helicóptero", "Helicopter", 0x55, [0x96, 1, 0x2328, 2, 0, 0], MOVES | FLIES),
    "bomber": kind("vehicles", "Helicóptero con bombas", "Helicopter with bombs", 0x4D, [0, 1, 0x96, 0, 0, 3, 0, 0], MOVES | FLIES),
    "plane": kind("vehicles", "Avión", "Plane", 0x3B, [60, 900, 0x100, 60, 150, 1, 3, 0, 0, 0], MOVES | FLIES),
}

HEAD = """# Enemies of your own, on top of the game's. The editor, editor.cmd, writes this file, and the game reads it again as it changes.
# A part of a mission (from 0), where (from the left, and up from the bottom of the level), who, and what is not as usual. tools/spawns.py has it all.
"""


def read(path=SOURCE):
    """The places of spawns.txt, as the editor has them, and the lines that are not right."""
    places, wrong = [], []
    if not os.path.exists(path):
        return places, wrong
    for number, line in enumerate(open(path, encoding="utf-8"), 1):
        fields = line.split("#")[0].split()
        if not fields:
            continue
        try:
            mission, part = map(int, fields[0].split(":"))
            place = clean({"mission": mission, "part": part, "x": fields[1], "y": fields[2], "kind": fields[3], **dict(field.split("=", 1) for field in fields[4:])})
        except (ValueError, IndexError, KeyError) as error:
            wrong.append(f"line {number}: {error}")
            continue
        places.append(place)
    return places, wrong


def clean(given):
    """A place with all it has to have, and nothing else. ValueError if it makes no sense."""
    if given.get("kind") not in KINDS:
        raise ValueError(f"no such kind: {given.get('kind')}")
    place = {"mission": int(given["mission"]), "part": int(given["part"]), "x": int(given["x"]), "y": int(given["y"]), "kind": given["kind"]}
    if not (0 <= place["mission"] <= 5 and 0 <= place["part"] < 64 and -64 <= place["x"] <= 4096 and -64 <= place["y"] <= 2300):
        raise ValueError("a place out of the levels")
    for name, allowed, usual in (("look", ("left", "right"), "left"), ("color", COLORS, "green"), ("start", STARTS, "stand"), ("from", FROMS, "place"), ("crew", CREWS, "any")):
        value = given.get(name) or usual
        if value not in allowed:
            raise ValueError(f"{name}={value}")
        place[name] = value
    for name, usual, most in (("times", 1, 99), ("wait", 2, 600), ("id", 0, 9999), ("after", 0, 9999)):
        place[name] = max(0, min(most, int(given.get(name) or 0 if name in given else usual)))
    kind = KINDS[place["kind"]]
    if not kind.get("colors"):
        place["color"] = "green"
    if not kind.get("crew"):
        place["crew"] = "any"
    if kind["flags"] & ROLLS and place["from"] == "sky":
        place["from"] = "place"
    if place["start"] not in kind.get("starts", ("stand",)):
        place["start"] = "stand"
    return place


def write(places, path=SOURCE):
    """spawns.txt, by parts and from left to right."""
    lines, last = [HEAD], None
    for place in sorted(places, key=lambda p: (p["mission"], p["part"], p["x"], p["y"])):
        where = (place["mission"], place["part"])
        if where != last:
            lines.append(f"\n# {'Dungeon' if where[0] == 5 else f'Mission {where[0] + 1}'}, part {where[1]}\n")
            last = where
        more = [f"{name}={place[name]}" for name, usual in (("start", "stand"), ("look", "left"), ("color", "green"), ("from", "place"), ("times", 1), ("wait", 2), ("id", 0), ("after", 0), ("crew", "any")) if place[name] != usual]
        lines.append(f"{place['mission']}:{place['part']}  {place['x']:4d} {place['y']:4d}  {place['kind']:10s}  {' '.join(more)}".rstrip() + "\n")
    temporary = path + ".new"
    with open(temporary, "w", encoding="utf-8", newline="\n") as file:
        file.writelines(lines)
    os.replace(temporary, path)


def numbers(place, number):
    """A place's line for the game: see read_file in spawns.cpp."""
    kind, right, color = KINDS[place["kind"]], int(place["look"] == "right"), COLORS.index(place["color"])
    words = list(kind["words"])
    if kind["group"] == "soldiers" and "prone" in kind.get("starts", ()):  # The common soldier: how he starts and his color are words of his.
        words[4] = {"chat": 4 if right else 3, "prone": 2}.get(place["start"], 1)
        words[5] = color
        if place["from"] == "sky":
            words[4] = 0
    if kind.get("crew"):
        words[0], words[2] = CREWS.index(place["crew"]), color
    start = {"lookout": 1, "cover": 2}.get(place["start"], 0)
    return " ".join(map(str, [number, place["mission"], place["part"], place["x"], place["y"], kind["type"], kind["flags"], FROMS.index(place["from"]), start, place["times"], place["wait"],
                              place["after"], right, color, *words]))


def convert(places, path=TARGET):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    text = "# From spawns.txt, by tools/spawns.py: id mission part x y type flags from start times wait after right color and its words.\n"
    # One with no id gets a number that none has.
    text += "".join(numbers(place, place["id"] or 10000 + i) + "\n" for i, place in enumerate(places))
    if os.path.exists(path) and open(path, encoding="utf-8").read() == text:
        return
    with open(path + ".new", "w", encoding="utf-8", newline="\n") as file:
        file.write(text)
    os.replace(path + ".new", path)


def main():
    places, wrong = read()
    for problem in wrong:
        print(f"spawns: {problem}, left out")
    convert(places)
    print(f"spawns: {len(places)} enemies in {len({(p['mission'], p['part']) for p in places})} parts")


if __name__ == "__main__":
    sys.exit(main())
