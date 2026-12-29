"""icon.py OUT.ico: the icon of the game and of its setup, a bullet in 24 by 24 pixels, this port's own and nothing of the game's."""
import sys
sys.path[:0] = ["C:/proyectos/umvc3-docs/.pylib"]
from PIL import Image

PICTURE = """
........................
..####################..
.#oooooooooooooooooooo#.
.#ooooooooo##ooooooooO#.
.#oooooooo#cc#oooooooO#.
.#ooooooo#cCcc#ooooooO#.
.#ooooooo#cCcc#ooooooO#.
.#oooooo#cCCccd#oooooO#.
.#oooooo#cCCccd#oooooO#.
.#oooooo#cCcccd#oooooO#.
.#oooooo#cCcccd#oooooO#.
.#oooooo########oooooO#.
.#oooooo#yYYyyz#oooooO#.
.#oooooo#yYYyyz#oooooO#.
.#oooooo#yYyyyz#oooooO#.
.#oooooo#yYyyyz#oooooO#.
.#oooooo#yYyyyz#oooooO#.
.#oooooo#yYyyyz#oooooO#.
.#oooooo#zzzzzz#oooooO#.
.#ooooo#yYYyyyyz#ooooO#.
.#ooooo##########ooooO#.
.#OOOOOOOOOOOOOOOOOOOO#.
..####################..
........................
""".split()
COLORS = {".": (0, 0, 0, 0), "#": (24, 16, 16, 255), "o": (216, 56, 24, 255), "O": (152, 32, 16, 255), "c": (200, 112, 64, 255), "C": (248, 184, 136, 255),
          "d": (136, 64, 40, 255), "y": (232, 176, 48, 255), "Y": (255, 240, 152, 255), "z": (168, 104, 24, 255)}

picture = Image.new("RGBA", (24, 24))
picture.putdata([COLORS[letter] for row in PICTURE for letter in row])
large = [picture.resize((size, size), Image.NEAREST if size % 24 == 0 else Image.LANCZOS) for size in (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)]
large[-1].save(sys.argv[1], sizes=[one.size for one in large], append_images=large[:-1])
