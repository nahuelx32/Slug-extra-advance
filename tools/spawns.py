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
  fight=N wave=N       it comes in a fight of the part, counted from left to right, with that wave, and the fight waits for it. tools/fights.py lists them.
                       With times=0 they keep coming until that wave is over, and it waits for none. One that stays where it is (see STAYS) is there from before
                       A prisoner, a hidden place or a crate, with wave=0, comes as the fight ends
  crew=any|soldier|rocket|nobody   who comes out of a Di-Cokka once it is broken, in the uniform of its color
  door=shut|mines      whether a U25U also opens the door on its side and lets mines out, up to two at a time

Prisoners, hidden places and crates come once, where they are put, and have only some of those and:

  gives=ITEM           what is in it, one of ITEMS. hyakutaro, for an old prisoner, is that he is Hyakutaro, who stays with who frees him.
                       Rumi and Madoka can have several, with commas, as banana,can,bread,apple, and give another one each time
  amount=N             how many of it, up to 8. 1 if it is not said, and 3 for Rumi and Madoka. A hidden place with a prisoner has so many prisoners
  size=small|medium|large   how large a hidden place is, 16, 32 or 48 pixels a side, around its place. Nothing of it is seen: it goes over something drawn
  tough=weak|normal|strong  what it takes to break it: 50, 100 or 200, with 10 a bullet
  rope=none|short|long      what one who hangs is seen hanging from

And what one of the game's own prisoners, hidden places and crates has can be another thing, by where it is and its type in the level's script:

  0:1  1062 117  contents  type=66 gives=stone amount=2

With no amount there are as many as the game has there, 1 but for the bananas of Mission 3 part 0 at 814,295, which are 3.

And in the two parts under water, which the game never uses and where no fight waits for anyone, its own mines, squids and loose rocks can be somewhere else, or not
be there, by where they are in the level's script and their type:

  2:6  443 258   moved     type=cd to=470:300
  2:6  440 226   moved     type=cd to=gone

A fight can be one of your own, from number 101 on: the camera stays with the lower left corner of the GBA's picture there, once it gets near, until so many waves are
beaten, and who comes in each is in lines with that fight and wave. And one of the game's can have more waves after its own, and what comes in it, by the wave, 0
for what comes as it ends, and which of that wave, from 1, can be somewhere else or not be there:

  0:1  1200 24   fight     number=101 waves=3
  0:1  797  40   fight     number=2 waves=5
  0:1  929  120  moved     type=c fight=2 wave=1 nth=2 to=gone

  python -I tools/spawns.py
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fights

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "spawns.txt")
TARGET = os.path.join(ROOT, "build", "spawns.txt")
MOVES, FLIES, FALLS, ROLLS = 1, 2, 4, 8  # As in spawns.cpp. What rolls cannot come from the sky: the game puts it on the floor under it at once.
STAYS = 16  # In a fight, where the view does not move: it does not come in, as it does not move or is doing something at its place.
COLORS = ("green", "yellow", "blue", "red")
STARTS = ("stand", "lookout", "cover", "chat", "prone")
FROMS = ("place", "left", "right", "sky")
GIVES = 32  # A prisoner, a hidden place or a crate: once, and over once it is freed or broken.
MOST = 128  # In a part.
PRIZE = 64  # One of those that comes as its fight ends.
WATERS, WATERS_OWN, GONE = ((2, 6), (3, 5)), (0xB7, 0xCC, 0xCD), "gone"  # What of the game's own can be moved: the loose rocks, the squids and the mines of its two waters.
FAR_AWAY = -0x4000  # Where one is put that is not to be there: no view gets near.
# Fights of the player's own have numbers from 101 on. In the game's, what has to be there for it to go on stays as it is: the lock, the ways out, what counts the fights that
# are over and the bosses, with Allen. As in spawns.cpp, each fight's script has its place in memory, the game's first: its orders are copies of the game's or two of ours.
FIRST_OWN, MOST_OWN, MOST_WAVES, FIGHTS_OF_THE_GAME = 101, 8, 14, 9
STAY_IN_FIGHTS = (0x6B, 0x70, 0xCF, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A)
OUR_SCRIPTS, ONE_SCRIPT, OUR_WAIT = 0x087C8000, 0x600, 4
REACH = (40, 80)  # How near the camera has to get for one of ours to start: 80 up and down is what most of the game's have.
BREATH, AT_THE_END = 30, 10  # Steps between two waves of ours, and as it ends, for what it leaves to be made before its script is gone.
CREWS = ("any", "soldier", "rocket", "nobody")  # Who comes out of a tank as it breaks, as in dicokka.cpp.
DOORS = ("shut", "mines")  # What comes out of a U25U's side, the second word of its record, as in subs.cpp.


SIZES, TOUGH, ROPES = ("small", "medium", "large"), {"weak": 50, "normal": 100, "strong": 200}, ("none", "short", "long")
# What can be in one: its kind in the game's table of items (0x083E0B1C), and what it is called. From 34 on they are the 100 cards, which do nothing in the modes.
ITEMS = {
    "hmg": (1, "Heavy Machine Gun", "Heavy Machine Gun"), "shotgun": (2, "Shotgun", "Shotgun"), "rocket": (3, "Rocket Launcher", "Rocket Launcher"), "flame": (4, "Flame Shot", "Flame Shot"),
    "laser": (5, "Laser", "Laser"), "lizard": (6, "Iron Lizard", "Iron Lizard"), "chaser": (7, "Enemy Chaser", "Enemy Chaser"), "super": (8, "Super Grenade", "Super Grenade"), "drop": (9, "Drop Shot", "Drop Shot"),
    "bighmg": (10, "Big Heavy Machine Gun", "Big Heavy Machine Gun"), "bigshotgun": (11, "Big Shotgun", "Big Shotgun"), "bigrocket": (12, "Big Rocket Launcher", "Big Rocket Launcher"),
    "bigflame": (13, "Big Flame Shot", "Big Flame Shot"), "biglaser": (14, "Big Laser", "Big Laser"),
    "stone": (23, "Piedras", "Stones"), "bombs": (16, "Granadas", "Grenades"), "firebombs": (17, "Bombas de fuego", "Fire Bombs"), "crate": (21, "Caja de granadas", "Box of Grenades"),
    "ammo": (20, "Balas", "Ammo"), "gas": (22, "Nafta", "Gas"),
    # For who is in a tank: ten shells, which from then on go straight or fall, as they do until one is taken. The game has both and puts them nowhere.
    "ap": (19, "Armor Piercer (tanque, tiro recto)", "Armor Piercer (tank, straight)"), "norm": (18, "Normal (tanque, tiro curvo)", "Normal (tank, curved)"),
    "banana": (24, "Banana", "Bananas"), "turkey": (25, "Pavo", "Turkey"), "can": (26, "Lata de comida", "Canned Food"), "bread": (27, "Pan", "Bread"), "fish": (28, "Pescado", "Fish"),
    # Those that the GBA has not, from the arcade's sheet: turkey for the game, or canned food for what goes bad, and in the high byte which, as kFoods in src/mods/foods.cpp has them.
    **{name: ((26 if name == "basket" else 25) | which << 8, es, en) for which, (name, es, en) in enumerate((("apple", "Manzana", "Apple"), ("carrot", "Zanahoria", "Carrot"), ("single", "Una banana", "Banana, one"), ("pear", "Pera", "Pear"),
        ("cabbage", "Repollo", "Cabbage"), ("radish", "Rábano", "Radish"), ("melon", "Sandía", "Watermelon"), ("meat", "Carne", "Meat"), ("basket", "Cesta de frutas", "Fruit"), ("dimsum", "Dim sum", "Dim Sum"),
        ("diet", "Frasco de dieta (adelgaza)", "Diet Pills")), 1)},
    # To pick up for its points, as kFoods has it too: the game's own that it uses nowhere, and the rest, which are its chest with which one in the same high byte.
    "coin": (29, "Moneda de oro (de 10 a 6.400)", "Gold Coin (10 to 6,400)"), "bluegem": (30, "Gema azul (100)", "Blue Gem (100)"), "redgem": (31, "Gema roja (100)", "Red Gem (100)"),
    "yellowgem": (32, "Gema amarilla (100)", "Yellow Gem (100)"), "chest": (33, "Cofre del tesoro (1.000)", "Treasure Chest (1,000)"),
    **{name: (33 | which << 8, es, en) for which, (name, es, en) in enumerate((("medalcase", "Medalla en su estuche (10)", "Medal in its Case (10)"), ("letter", "Carta (300)", "Letter (300)"),
        ("bear", "Oso de peluche (5.000)", "Teddy Bear (5,000)"), ("medal", "Medalla (500)", "Medal (500)"), ("doll", "Muñeca (5.000)", "Doll (5,000)"), ("poop", "Caca (10)", "Poop (10)")), 1)},
    # No thing: a prisoner whose gift is -1 stays with who frees him and fights. Only of the old ones, as the game has no pictures of it for the recruits.
    "hyakutaro": (0xFFFF, "Hyakutaro (se une)", "Hyakutaro (joins)"),
}
JOINS, JOINERS = 0xFFFF, (0x5C, 0x5D, 0x5E, 0x64)
FIRST_CARD, CARDS = 34, 100
# Which word of a type's record has the item, as kGivers in spawns.cpp.
GIVERS = {**{kind: 3 for kind in (0x5C, 0x5D, 0x5E, 0xBF, 0xC0, 0xC1, 0x62, 0x64, 0x66)}, 0x69: 0, 0x6A: 0}
LIES_FOR = 900  # Steps, 30 a second.
MOST_GIVEN = 8  # The rest go in the top bits of the item's number, for src/mods/foods.cpp, but a hidden place's, which is a word of its record.
HIDDEN = (0x62, 0x64, 0x66)
MOST_CARRIED = 16  # Different things that Rumi and Madoka can have, as in src/mods/spawns.cpp.
THEIR_FOOD = "banana,can,bread,apple"  # What they have to begin with: the ROM's own list for Rumi, the first three, and the apple, which the arcade's lets go of too.


def grunt(name_es, name_en, kind, first=0, every=60, shots=900):
    return {"type": kind, "words": [0, first, every, shots, 1, 0, 0], "flags": MOVES, "group": "soldiers", "es": name_es, "en": name_en, "colors": True, "starts": ("stand", "chat", "lookout", "prone")}


def fits(gives, kind):
    """Whether one of the types that give something can have that in it."""
    return gives in ITEMS and (ITEMS[gives][0] != JOINS or kind in JOINERS)


def carries(gives):
    """What one who has several things has, each once and in the order of ITEMS: a name, or several with commas."""
    names = set(gives.split(","))
    if not names <= set(ITEMS) or any(ITEMS[name][0] == JOINS for name in names) or len(names) > MOST_CARRIED:
        raise ValueError(f"gives={gives}")
    return ",".join(name for name in ITEMS if name in names)


def kind(group, name_es, name_en, number, words, flags=MOVES, **more):
    return {"type": number, "words": words, "flags": flags, "group": group, "es": name_es, "en": name_en, **more}


def giver(name_es, name_en, number, gives, flags=0, **more):
    return {"type": number, "words": [], "flags": GIVES | flags, "group": "givers", "es": name_es, "en": name_en, "gives": gives, **more}


JAPANESE = [0, 0, 0xFFFF, 0, 0, 0, 0, 0]
# Each kind's number in the game and the words of its record, as the levels have them most of the time. Their names are the Metal Slug wiki's, the player's
# wish of 2026-12-17, with what tells two of one apart in brackets, as it does. The editor's list of the game's own (NAMES) takes them from here.
KINDS = {
    "soldier": grunt("Soldado rebelde (granadas)", "Rebel Soldier (Grenades)", 0x0C),
    "knife": grunt("Soldado rebelde (cuchillo)", "Rebel Soldier (Knife)", 0x0F, every=45, shots=0),
    "roller": grunt("Soldado rebelde (bombas)", "Rebel Soldier (Bombs)", 0x11),
    "rocket": grunt("Soldado rebelde (cohetes)", "Rebel Soldier (Rockets)", 0x10),
    "miner": grunt("Soldado rebelde (minas)", "Rebel Soldier (Mines)", 0x0D),
    "mixed": grunt("Soldado rebelde (todo)", "Rebel Soldier (All)", 0x13),
    "rifle": kind("soldiers", "Soldado rebelde (rifle)", "Rebel Soldier (Rifle)", 0x17, [0, 1], colors=True, starts=("stand", "cover")),
    "mortar": kind("soldiers", "Soldado rebelde (mortero)", "Rebel Soldier (Mortar)", 0x16, [1, 0, 0, 0], 0, colors=True),
    "bazooka": kind("soldiers", "Soldado rebelde (bazuca)", "Rebel Soldier (Bazooka)", 0x1B, [0, 3, 3], colors=True),
    "shield": kind("soldiers", "Soldado rebelde (escudo)", "Rebel Soldier (Shield)", 0x2D, [2, 0, 0, 0], colors=True),
    "parachute": kind("soldiers", "Soldado rebelde (paracaídas)", "Rebel Soldier (Parachute)", 0x29, [1, 3, 0, 0, 0], FALLS, colors=True),
    "biker": kind("soldiers", "Motociclista rebelde", "Rebel Biker", 0x40, [0x3C, 0], MOVES | ROLLS),
    "diver": kind("soldiers", "Soldado rebelde (buzo)", "Rebel Soldier (Diver)", 0x08, [1, 1, 20], 0),
    "kamikaze": kind("others", "Soldado japonés (bombas)", "Japanese Soldier (Bombs)", 0x36, [0, 1, 0, 0, *JAPANESE]),
    "sword": kind("others", "Soldado japonés (espada)", "Japanese Soldier (Sword)", 0x37, [1, 1, 0, 0, *JAPANESE]),
    "native": kind("others", "Nativo (antorcha)", "Native (Torch)", 0x71, [0, 200, 1, 40, 200]),
    "axe": kind("others", "Nativo (hacha)", "Native (Axe)", 0x72, [0, 200, 1, 150, 200]),
    "bats": kind("others", "Murciélagos", "Bats", 0x33, [0, 1, 1, 0], FLIES),
    # One of the bats that hurts nobody and gives 30,000 to who touches it: src/mods/golden_bat.cpp, which goes by the last word.
    "goldenbat": kind("others", "Murciélago dorado (30.000)", "Golden Bat (30,000)", 0x33, [0, 1, 1, 0, 0, 0xA5E8], FLIES, icon="goldenbat", own=True),
    "maggots": kind("others", "Poison Maggot", "Poison Maggot", 0xC7, [3, 0, 0, 0], 0),
    "tank": kind("vehicles", "Girida-O", "Girida-O", 0x43, [0, 1, 0], MOVES | ROLLS),
    "tank2": kind("vehicles", "Girida-O (mortero)", "Girida-O (Mortar)", 0x45, [0, 1, 0], MOVES | ROLLS),
    "dicokka": kind("vehicles", "Di-Cokka", "Di-Cokka", 0x46, [0, 1, 0], MOVES | ROLLS, colors=True, crew=True),
    "bradley": kind("vehicles", "M-15A Bradley", "M-15A Bradley", 0x4B, [0, 1, 0], MOVES | ROLLS),
    "graytank": kind("vehicles", "Melty Honey", "Melty Honey", 0x51, [1, 0, 1, 0, 0], MOVES | ROLLS),
    "tower": kind("vehicles", "Sarubia", "Sarubia", 0x4E, [0, 0, 0x80, 0xDC, 0, 0], MOVES | ROLLS),
    "launcher": kind("vehicles", "Rocket Turret", "Rocket Turret", 0x74, [30, 90, 0, 0], 0),
    "helicopter": kind("vehicles", "Marksnell", "Marksnell", 0x55, [0x96, 1, 0x2328, 2, 0, 0], MOVES | FLIES),
    "bomber": kind("vehicles", "R-Shobu", "R-Shobu", 0x4D, [0, 1, 0x96, 0, 0, 3, 0, 0], MOVES | FLIES),
    # Those of src/mods/helicopters.cpp, whole or nearly in the ROM and in no level: five Marksnells behind a red one, by how high they fly over the bottom of the GBA's
    # picture and how many they are, and the R-Shobu with missiles, by its height too: Metal Slug 2's, which drops bombs first, and Metal Slug 3's, which is for the air.
    "row": kind("vehicles", "Marksnell (fila con líder rojo)", "Marksnell (Row with a Red Leader)", 0x57, [134, 1, 5, 0], MOVES | FLIES, icon="row", own=True),
    "bombsmissiles": kind("vehicles", "R-Shobu (bombas y misiles)", "R-Shobu (Bombs and Missiles)", 0x59, [0, 1, 150, 0, 0, 3, 0, 0, 0x100, 140], MOVES | FLIES, icon="missiles", own=True),
    "missiles": kind("vehicles", "R-Shobu (solo misiles, para el aire)", "R-Shobu (Only Missiles, for the Air)", 0x59, [0, 1, 140, 0, 0, 3, 0, 0, 0xA5EC], MOVES | FLIES, icon="missiles", own=True),
    "plane": kind("vehicles", "Eaca-B", "Eaca-B", 0x3B, [60, 900, 0x100, 60, 150, 1, 3, 0, 0, 0], MOVES | FLIES),
    # The two waters' own, which need no floor: the mine waits until someone is near and goes after them, and the rock closes the way until it is shot.
    "squid": kind("sea", "Calamar", "Squid", 0xCC, [0, 200], FLIES),
    "seamine": kind("sea", "Mina marina", "Sea Mine", 0xCD, [60, 30, 100, 5, 0], FLIES),
    "rock": kind("sea", "Roca suelta", "Loose Rock", 0xB7, [], FLIES),
    # Metal Slug 3's, of src/mods/subs.cpp: types of the small helicopter's that no level has.
    "minisub": kind("sea", "Mini-Sub 88", "Mini-Sub 88", 0x56, [], MOVES | FLIES),
    # The hard one, and the common one, by the first word.
    "u25u": kind("sea", "U25U (rojo, resistente)", "U25U (Red, Tough)", 0x57, [0, 0], MOVES | FLIES, door=True),
    "u25ugray": kind("sea", "U25U (gris, común)", "U25U (Gray, Common)", 0x57, [1, 0], MOVES | FLIES, door=True, icon="u25ugray", own=True),
    "hidden": giver("Escondite", "Hidden place", 0x62, "hmg", FLIES, sizes=True),
    "hiddenold": giver("Escondite con prisionero", "Hidden prisoner", 0x64, "hmg", FLIES, sizes=True),
    "hiddenrookie": giver("Escondite con recluta", "Hidden rookie", 0x66, "hmg", FLIES, sizes=True),
    "old": giver("Prisionero atado", "Prisoner, tied", 0x5C, "hmg", looks=True),
    "oldhangs": giver("Prisionero colgado", "Prisoner, hanging", 0x5D, "hmg", FLIES, looks=True, ropes=True),
    "oldpost": giver("Prisionero en un poste", "Prisoner at a post", 0x5E, "hmg", looks=True),
    # Those of the arcade who are no prisoners for the count and give 30,000 at the end of the mission: src/mods/score.cpp. Rumi, and Madoka, who is the same in other colors, walks, gives one thing for each hit or two until so
    # many are gone, and one more as she is touched. He is an old one like the others until he is free, so the four of those can also be him, by what they give.
    "rumi": giver("Rumi Aikawa", "Rumi Aikawa", 0x60, THEIR_FOOD, looks=True, amount=3, several=True),
    "madoka": giver("Madoka Aikawa", "Madoka Aikawa", 0x60, THEIR_FOOD, looks=True, amount=3, icon="madoka", own=True, several=True),
    "hyakutaro": giver("Hyakutaro Ichimonji", "Hyakutaro Ichimonji", 0x5C, "hyakutaro", looks=True, always=True, icon="hyakutaro"),
    "rookie": giver("Recluta atado", "Rookie, tied", 0xBF, "hmg", looks=True),
    "rookiehangs": giver("Recluta colgado", "Rookie, hanging", 0xC0, "hmg", FLIES, looks=True, ropes=True),
    "rookiepost": giver("Recluta en un poste", "Rookie at a post", 0xC1, "hmg", looks=True),
    "box": giver("Cajón", "Crate", 0x69, "bombs"),
    "trunk": giver("Baúl", "Trunk", 0x6A, "bombs"),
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
    if given.get("kind") == "contents":
        place = {"mission": int(given["mission"]), "part": int(given["part"]), "x": int(given["x"]), "y": int(given["y"]), "kind": "contents", "type": int(str(given["type"]), 16 if isinstance(given["type"], str) else 10), "gives": given.get("gives")}
        place["amount"] = max(0, min(MOST_GIVEN, int(given.get("amount") or 0)))
        if place["type"] not in GIVERS or not fits(place["gives"], place["type"]):
            raise ValueError(f"type={place['type']:x} gives={place['gives']}")
        if ITEMS[place["gives"]][0] == JOINS:
            place["amount"] = 0
        return place
    if given.get("kind") == "fight":
        place = {"mission": int(given["mission"]), "part": int(given["part"]), "x": int(given["x"]), "y": int(given["y"]), "kind": "fight", "number": int(given["number"]), "waves": max(1, min(MOST_WAVES, int(given.get("waves") or 1)))}
        if not (0 < place["number"] <= FIGHTS_OF_THE_GAME or FIRST_OWN <= place["number"] < FIRST_OWN + MOST_OWN) or not (0 <= place["mission"] <= 5 and 0 <= place["part"] < 64 and 0 <= place["x"] <= 4096 and -64 <= place["y"] <= 2300):
            raise ValueError(f"no such fight: {place['number']}")
        return place
    if given.get("kind") == "moved":
        place = {"mission": int(given["mission"]), "part": int(given["part"]), "x": int(given["x"]), "y": int(given["y"]), "kind": "moved", "type": int(str(given["type"]), 16 if isinstance(given["type"], str) else 10), "to": given["to"],
                 **{name: max(0, min(most, int(given.get(name) or 0))) for name, most in (("fight", FIGHTS_OF_THE_GAME), ("wave", 99), ("nth", 99))}}
        if place["type"] in STAY_IN_FIGHTS if place["fight"] else not can_move(place["mission"], place["part"], place["type"]):
            raise ValueError(f"type={place['type']:x} stays where the game has it")
        if place["to"] != GONE:
            x, y = map(int, place["to"].split(":"))
            if not (-64 <= x <= 4096 and -64 <= y <= 2300):
                raise ValueError("a place out of the levels")
            place["to"] = f"{x}:{y}"
        return place
    if given.get("kind") not in KINDS:
        raise ValueError(f"no such kind: {given.get('kind')}")
    place = {"mission": int(given["mission"]), "part": int(given["part"]), "x": int(given["x"]), "y": int(given["y"]), "kind": given["kind"]}
    if not (0 <= place["mission"] <= 5 and 0 <= place["part"] < 64 and -64 <= place["x"] <= 4096 and -64 <= place["y"] <= 2300):
        raise ValueError("a place out of the levels")
    for name, allowed, usual in (("look", ("left", "right"), "left"), ("color", COLORS, "green"), ("start", STARTS, "stand"), ("from", FROMS, "place"), ("crew", CREWS, "any"), ("door", DOORS, "shut")):
        value = given.get(name) or usual
        if value not in allowed:
            raise ValueError(f"{name}={value}")
        place[name] = value
    for name, usual, most in (("times", 1, 99), ("wait", 2, 600), ("id", 0, 9999), ("after", 0, 9999), ("fight", 0, FIRST_OWN + MOST_OWN - 1), ("wave", 1, 99)):
        place[name] = max(0, min(most, int(given.get(name) or 0 if name in given else usual)))
    kind = KINDS[place["kind"]]
    if not kind.get("colors"):
        place["color"] = "green"
    if not kind.get("crew"):
        place["crew"] = "any"
    if not kind.get("door"):
        place["door"] = "shut"
    if kind["flags"] & GIVES:
        place.update({"start": "stand", "from": "place", "times": 1, "after": 0, "wave": 0 if place["fight"] else 1, "color": "green"})
        place["amount"] = max(1, min(MOST_GIVEN, int(given.get("amount") or kind.get("amount", 1))))
        if not kind.get("looks"):
            place["look"] = "left"
        if kind.get("several"):
            place["gives"] = carries(given.get("gives") or kind["gives"])
        for name, there_is, allowed, usual in (("gives", not kind.get("several"), ITEMS, kind["gives"]), ("size", kind.get("sizes"), SIZES, "medium"), ("tough", kind.get("sizes"), TOUGH, "normal"), ("rope", kind.get("ropes"), ROPES, "short")):
            if there_is:
                place[name] = given.get(name) or usual
                if place[name] not in allowed:
                    raise ValueError(f"{name}={place[name]}")
        if kind.get("always"):
            place["gives"] = kind["gives"]
        if kind.get("several"):
            return place
        if not fits(place["gives"], kind["type"]):
            raise ValueError(f"gives={place['gives']}")
        if ITEMS[place["gives"]][0] == JOINS:
            place["amount"] = 1
        return place
    if kind["flags"] & ROLLS and place["from"] == "sky":
        place["from"] = "place"
    if place["start"] not in kind.get("starts", ("stand",)):
        place["start"] = "stand"
    if place["fight"]:
        place["after"], place["wave"] = 0, max(1, place["wave"])
        if stays(place):
            place["times"], place["from"] = 1, "place"
    else:
        place["wave"] = 1
    return place


def can_move(mission, part, kind):
    return (mission, part) in WATERS and kind in WATERS_OWN


def stays(place):
    return not KINDS[place["kind"]]["flags"] & (MOVES | FALLS) or place["start"] != "stand"


def group_for(level):
    """The group for those of the waves of ours, whose count they do not go by: one that the level has for nothing else, or else for the fewest things. Never the one that
    says how many fights are over."""
    listed = [group for _, group, kind, _, _, _ in fights.records(level) if kind != fights.LOCK]
    return min((group for group in range(1, fights.GROUPS) if group != fights.counted_in(level)), key=lambda group: (listed.count(group), -group))


class Script:
    """A fight with something of ours, as write_fights in spawns.cpp puts it in memory. An order is c and where one of the game's is, m with another place for it, p some steps
    to wait, w a wait for a wave of ours, and e its end."""
    def __init__(self, level, number, line, given, moved, prize):
        own, group = number >= FIRST_OWN, group_for(level)
        self.slot, self.orders, self.waves = number - FIRST_OWN + FIGHTS_OF_THE_GAME if own else number - 1, [], []
        self.at = OUR_SCRIPTS + self.slot * ONE_SCRIPT
        if own:
            self.lock = [0, *fights.camera_near(level, line["x"], line["y"]), *REACH]
            rest, asked = [], line["waves"]
        else:
            self.lock = [given["starts"], *given["box"][:2], *REACH]
            asked = max(line["waves"] if line else 0, len(given["waves"])) - len(given["waves"])
            where, last = {}, max((at for at, code in given["orders"] if code == fights.WAITS), default=0)
            self.copies([one for one in given["orders"] if one[0] <= last], moved, where)
            self.waves = [(where[wave["from"]], where[wave["to"]], wave["group"]) for wave in given["waves"]]
            rest = [one for one in given["orders"] if one[0] > last]
        for _ in range(asked):
            self.put(f"p{BREATH}", OUR_WAIT)
            at = self.put("w2", OUR_WAIT)
            self.waves.append((at, at, group))
        self.copies(rest, moved, {})
        self.ends = self.put(f"p{AT_THE_END}", OUR_WAIT) if prize or own else self.at
        self.end, self.group = self.put("e", 2), group

    def put(self, order, length):
        self.orders.append(order)
        self.at += length
        return self.at - length

    def copies(self, listed, moved, where):
        for i, (at, code) in enumerate(listed):
            where[at] = self.at
            to = moved.get(at)
            # What is asked right before one that is not there goes with it.
            if to == GONE or (code == fights.ASKS and i + 1 < len(listed) and moved.get(listed[i + 1][0]) == GONE):
                continue
            self.put(f"m{at},{to.replace(':', ',')}" if to else f"c{at}", fights.u8(at + 1))

    def line(self, mission, part):
        return " ".join(map(str, ["!", mission, part, self.slot, *self.lock, *self.orders]))


def scripts_for(places):
    """The fights of the player's own and those of the game with something changed: {(mission, part, number): Script}."""
    found, asked = {}, {}
    for place in places:
        number = place["number"] if place["kind"] == "fight" else place.get("fight", 0) if place["kind"] == "moved" or place.get("wave") == 0 else 0
        if number:
            asked.setdefault((place["mission"], place["part"], number), []).append(place)
    for (mission, part, number), lines in asked.items():
        level = fights.level_of(mission, part)
        given = fights.fights_of(level)
        given = given[number - 1] if number <= len(given) and given[number - 1]["waves"] else None
        line = next((one for one in lines if one["kind"] == "fight"), None)
        if not (line if number >= FIRST_OWN else given):
            continue
        moved = {at: one["to"] for one in lines if one["kind"] == "moved" and (at := record_of(one))}
        prize = any(one["kind"] in KINDS for one in lines)
        if number >= FIRST_OWN or moved or prize or (line and line["waves"] > len(given["waves"])):
            found[mission, part, number] = Script(level, number, line, given, moved, prize)
    return found


def wave_of(place, scripts):
    """Where its fight's script starts, waits and ends for a place, and the group it waits for, or None if there is no such one."""
    if script := scripts.get((place["mission"], place["part"], place["fight"])):
        if place["wave"] == 0:
            return script.ends, script.ends, script.end, script.group
        if place["wave"] > len(script.waves):
            return None
        starts, waits, group = script.waves[place["wave"] - 1]
        return starts, waits, script.end, group
    found = fights.fights_of(fights.level_of(place["mission"], place["part"]))
    if place["fight"] > len(found) or not 0 < place["wave"] <= len(found[place["fight"] - 1]["waves"]):
        return None
    fight = found[place["fight"] - 1]
    wave = fight["waves"][place["wave"] - 1]
    return wave["from"], wave["to"], fight["end"], wave["group"]


def write(places, path=SOURCE):
    """spawns.txt, by parts and from left to right."""
    lines, last = [HEAD], None
    for place in sorted(places, key=lambda p: (p["mission"], p["part"], p["x"], p["y"])):
        where = (place["mission"], place["part"])
        if where != last:
            lines.append(f"\n# {'Dungeon' if where[0] == 5 else f'Mission {where[0] + 1}'}, part {where[1]}\n")
            last = where
        if place["kind"] == "fight":
            lines.append(f"{place['mission']}:{place['part']}  {place['x']:4d} {place['y']:4d}  {'fight':10s}  number={place['number']} waves={place['waves']}\n")
            continue
        usual = 0 if place["kind"] in ("contents", "moved") else KINDS[place["kind"]].get("amount", 1)
        amount = f" amount={place['amount']}" if place.get("amount", usual) != usual else ""
        if place["kind"] == "contents":
            lines.append(f"{place['mission']}:{place['part']}  {place['x']:4d} {place['y']:4d}  {'contents':10s}  type={place['type']:x} gives={place['gives']}{amount}\n")
            continue
        if place["kind"] == "moved":
            which = f" fight={place['fight']} wave={place['wave']} nth={place['nth']}" if place.get("fight") else ""
            lines.append(f"{place['mission']}:{place['part']}  {place['x']:4d} {place['y']:4d}  {'moved':10s}  type={place['type']:x}{which} to={place['to']}\n")
            continue
        more = [f"{name}={place[name]}" for name in ("gives", "size", "tough", "rope") if name in place] + [f"{name}={place[name]}" for name, usual in (("start", "stand"), ("look", "left"), ("color", "green"), ("from", "place"), ("times", 1), ("wait", 2), ("id", 0), ("after", 0), ("fight", 0), ("wave", 1), ("crew", "any"), ("door", "shut")) if place[name] != usual]
        lines.append(f"{place['mission']}:{place['part']}  {place['x']:4d} {place['y']:4d}  {place['kind']:10s}  {' '.join(more)}{amount}".rstrip() + "\n")
    temporary = path + ".new"
    with open(temporary, "w", encoding="utf-8", newline="\n") as file:
        file.writelines(lines)
    os.replace(temporary, path)


def there(place, scripts):
    """Whether its fight and its wave are there, if it is in one, and the one of the game's that this changes."""
    if place["kind"] in ("contents", "moved"):
        return record_of(place) is not None
    if place["kind"] == "fight":
        return place["number"] >= FIRST_OWN or 0 < place["number"] <= len(found := fights.fights_of(fights.level_of(place["mission"], place["part"]))) and bool(found[place["number"] - 1]["waves"])
    return not place["fight"] or wave_of(place, scripts) is not None


def record_of(place):
    """Where the record of one of the game's own is in the ROM."""
    if number := place.get("fight"):
        found = fights.fights_of(fights.level_of(place["mission"], place["part"]))
        if number > len(found) or place["wave"] > len(found[number - 1]["waves"]):
            return None
        who = found[number - 1]["waves"][place["wave"] - 1]["who"] if place["wave"] else found[number - 1]["prize"]
        at = who[place["nth"] - 1] if 0 < place["nth"] <= len(who) else None
        return at if at and (fights.u16(at + 8), fights.s16(at + 4), fights.s16(at + 6)) == (place["type"], place["x"], place["y"]) else None
    return next((at for at, _, kind, x, y, _ in fights.records(fights.level_of(place["mission"], place["part"])) if (kind, x, y) == (place["type"], place["x"], place["y"])), None)


def big_weapons():
    """What big_weapons.cpp puts in some of the game's own, by their record."""
    text = open(os.path.join(ROOT, "src", "mods", "big_weapons.cpp"), encoding="utf-8").read()
    return {int(at, 16): int(here) for at, here in re.findall(r"\{(0x083D[0-9A-F]{4})u \+ \d+u, \d+, (\d+)\}", text)}


def giver_words(place, kind):
    if kind.get("several"):  # Which of the game's lists, how many, what she weighs as those of the game, two of no use, and what the game has no words for: if she is Madoka, and all she has.
        return [int(place["look"] == "left"), 3, place["amount"], 1000, 1, 0, 0, int(place["kind"] == "madoka"), *(ITEMS[name][0] for name in place["gives"].split(","))]
    item, amount = ITEMS[place["gives"]][0], place["amount"]
    if not kind.get("sizes") and item != JOINS:
        item |= amount - 1 << 12
    if kind["type"] in (0x69, 0x6A):
        return [item, LIES_FOR, 0, 0, 0, 0]
    if kind.get("sizes"):  # Its size, how many it gives, each with a blow of its explosion, what it takes, what is in it, and then what its prisoner gets, with no number, and no group.
        return [SIZES.index(place["size"]), amount, TOUGH[place["tough"]], item, LIES_FOR, 0, 0, 0, 0, 0, 0, 0, 0xFFFF]
    return [0, ROPES.index(place.get("rope", "none")), int(place["look"] == "left"), item, LIES_FOR, 0, 0, 0, 0]


def numbers(place, number, scripts):
    """A place's line for the game: see take in spawns.cpp."""
    if place["kind"] == "contents":
        return f"= {record_of(place)} {ITEMS[place['gives']][0]} {place['amount']}"
    if place["kind"] == "moved":
        x, y = (FAR_AWAY, place["y"]) if place["to"] == GONE else place["to"].split(":")
        return f"~ {record_of(place)} {x} {y}"
    kind, right, color = KINDS[place["kind"]], int(place["look"] == "right"), COLORS.index(place["color"])
    words = list(kind["words"])
    if kind["group"] == "soldiers" and "prone" in kind.get("starts", ()):  # The common soldier: how he starts and his color are words of his.
        words[4] = {"chat": 4 if right else 3, "prone": 2}.get(place["start"], 1)
        words[5] = color
        if place["from"] == "sky":
            words[4] = 0
    if kind["flags"] & GIVES:
        words = giver_words(place, kind)
    if kind.get("crew"):
        words[0], words[2] = CREWS.index(place["crew"]), color
    if kind.get("door"):
        words[1] = DOORS.index(place["door"])
    start = {"lookout": 1, "cover": 2}.get(place["start"], 0)
    flags = kind["flags"] | ((PRIZE if kind["flags"] & GIVES else STAYS if stays(place) else 0) if place["fight"] else 0)
    wave = ["@", *wave_of(place, scripts)] if place["fight"] else []
    return " ".join(map(str, [number, place["mission"], place["part"], place["x"], place["y"], kind["type"], flags, FROMS.index(place["from"]), start, place["times"], place["wait"],
                              place["after"], right, color, *words, *wave]))


def convert(places, path=TARGET):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    text = "# From spawns.txt, by tools/spawns.py: id mission part x y type flags from start times wait after right color and its words, and if it is in a fight @ and where its wave starts, waits and ends, and its group. = is what one of the game's own gives and how many, 0 for as many as it had, by its record. ~ is where one of them is now, by its record. ! is a fight of ours or with something of ours: its part, its place in memory, whose script it has the place of, its lock and its orders.\n"
    # One with no id gets a number that none has.
    scripts = scripts_for(places)
    text += "".join(script.line(mission, part) + "\n" for (mission, part, _), script in scripts.items())
    text += "".join(numbers(place, place.get("id") or 10000 + i, scripts) + "\n" for i, place in enumerate(places) if place["kind"] != "fight" and not (place["kind"] == "moved" and place["fight"]) and there(place, scripts))
    if os.path.exists(path) and open(path, encoding="utf-8").read() == text:
        return
    with open(path + ".new", "w", encoding="utf-8", newline="\n") as file:
        file.write(text)
    os.replace(path + ".new", path)


def main():
    places, wrong = read()
    scripts = scripts_for(places)
    for place in places:
        if place["kind"] == "fight":
            if not there(place, scripts):
                wrong.append(f"{place['mission']}:{place['part']} has no fight {place['number']}")
        elif place["kind"] in ("contents", "moved") and not there(place, scripts):
            wrong.append(f"{place['mission']}:{place['part']} has nothing of type {place['type']:x} at {place['x']} {place['y']}")
        elif not there(place, scripts):
            wrong.append(f"{place['mission']}:{place['part']} has no fight {place['fight']} with a wave {place['wave']}: the {place['kind']} at {place['x']}")
    for problem in wrong:
        print(f"spawns: {problem}, left out")
    convert(places)
    print(f"spawns: {len(places)} places in {len({(p['mission'], p['part']) for p in places})} parts")


if __name__ == "__main__":
    sys.exit(main())
