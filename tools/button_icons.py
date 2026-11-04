"""The buttons of each kind of pad, in pixel art, for the menus of src/mods/interface.cpp.

    python -I tools/button_icons.py OUT.png [--preview OUT.png]

tools/sprite_art.py writes this sheet as art/sprites/botones.png if it is not there, and from then on reads that
file, so it can be painted over. Each cell is 16 by 16, transparent where nothing is drawn, with no lines between
them. Its rows are Xbox, PlayStation and Switch, and its columns are in COLUMNS, named as keybinds.ini names them.
A keyboard's keys are not here: the menu draws them with the name of each key.
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, ".pylib"))
sys.path.insert(0, "C:/proyectos/umvc3-docs/.pylib")
from PIL import Image  # noqa: E402

SHEET = "botones.png"
CELL = 16
COLUMNS = ["a", "b", "x", "y", "lb", "rb", "lt", "rt", "l3", "r3", "start", "back", "dpad"]
ROWS = ["xbox", "playstation", "switch"]

OUTLINE = (16, 16, 24)
WHITE = (248, 248, 248)

ROUND = [
    ".....OOOOOO.....",
    "...OOffffffOO...",
    "..OffffffffffO..",
    ".OffffffffffffO.",
    ".OffffffffffffO.",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    ".OffffffffffffO.",
    ".OffffffffffffO.",
    "..OffffffffffO..",
    "...OOffffffOO...",
    ".....OOOOOO.....",
]
# A smaller one, for what sits in the middle of a pad.
SMALL_ROUND = [
    "................",
    "................",
    ".....OOOOOO.....",
    "....OffffffO....",
    "...OffffffffO...",
    "..OffffffffffO..",
    "..OffffffffffO..",
    "..OffffffffffO..",
    "..OffffffffffO..",
    "..OffffffffffO..",
    "..OffffffffffO..",
    "...OffffffffO...",
    "....OffffffO....",
    ".....OOOOOO.....",
    "................",
    "................",
]
BUMPER = [
    "................",
    "................",
    "...OOOOOOOOOO...",
    ".OOffffffffffOO.",
    ".OffffffffffffO.",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OOOOOOOOOOOOOOOO",
    "................",
    "................",
]
TRIGGER = [
    ".....OOOOOO.....",
    "...OOffffffOO...",
    "..OffffffffffO..",
    ".OffffffffffffO.",
    ".OffffffffffffO.",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OOOOOOOOOOOOOOOO",
    "................",
]
PILL = [
    "................",
    "................",
    "................",
    "...OOOOOOOOOO...",
    ".OOffffffffffOO.",
    ".OffffffffffffO.",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    ".OffffffffffffO.",
    ".OOffffffffffOO.",
    "...OOOOOOOOOO...",
    "................",
    "................",
    "................",
]
DPAD = [
    ".....OOOOOO.....",
    ".....OffffO.....",
    ".....OffffO.....",
    ".....OffffO.....",
    ".....OffffO.....",
    "OOOOOOffffOOOOOO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OffffffffffffffO",
    "OOOOOOffffOOOOOO",
    ".....OffffO.....",
    ".....OffffO.....",
    ".....OffffO.....",
    ".....OffffO.....",
    ".....OOOOOO.....",
]

LETTERS = {
    "A": [".####.", "##..##", "##..##", "##..##", "######", "##..##", "##..##", "##..##"],
    "B": ["#####.", "##..##", "##..##", "#####.", "##..##", "##..##", "##..##", "#####."],
    "X": ["##..##", "##..##", ".####.", "..##..", "..##..", ".####.", "##..##", "##..##"],
    "Y": ["##..##", "##..##", "##..##", ".####.", "..##..", "..##..", "..##..", "..##.."],
}
SYMBOLS = {
    "cross": ["##....##", "###..###", ".######.", "..####..", "..####..", ".######.", "###..###", "##....##"],
    "circle": ["..####..", ".######.", "##....##", "##....##", "##....##", "##....##", ".######.", "..####.."],
    "square": ["########", "########", "##....##", "##....##", "##....##", "##....##", "########", "########"],
    "triangle": ["....##....", "....##....", "...####...", "...#..#...", "..##..##..", "..#....#..", ".########.", "##########"],
    "right": ["##....", "####..", "######", "######", "####..", "##...."],
    "left": ["....##", "..####", "######", "######", "..####", "....##"],
    "plus": ["..##..", "..##..", "######", "######", "..##..", "..##.."],
    "minus": ["######", "######"],
}
SMALL_LETTERS = {
    "L": ["#..", "#..", "#..", "#..", "###"],
    "B": ["##.", "#.#", "##.", "#.#", "##."],
    "R": ["##.", "#.#", "##.", "#.#", "#.#"],
    "T": ["###", ".#.", ".#.", ".#.", ".#."],
    "S": [".##", "#..", ".#.", "..#", "##."],
    "Z": ["###", "..#", ".#.", "#..", "###"],
    "O": [".#.", "#.#", "#.#", "#.#", ".#."],
    "P": ["##.", "#.#", "##.", "#..", "#.."],
    "H": ["#.#", "#.#", "###", "#.#", "#.#"],
    "1": [".#.", "##.", ".#.", ".#.", "###"],
    "2": ["##.", "..#", ".#.", "#..", "###"],
    "3": ["##.", "..#", ".#.", "..#", "##."],
}

# Top, middle and bottom of a shape.
GREEN = ((104, 216, 96), (56, 168, 56), (32, 120, 32))
RED = ((240, 104, 96), (216, 48, 48), (152, 24, 24))
BLUE = ((96, 152, 240), (40, 104, 216), (24, 64, 152))
YELLOW = ((248, 216, 72), (224, 176, 16), (160, 120, 8))
DARK = ((80, 80, 88), (56, 56, 64), (32, 32, 40))
METAL = ((112, 112, 120), (80, 80, 88), (48, 48, 56))


def shape(canvas, x0, y0, lines, colors):
    """A shape's picture: lighter on its first rows and darker on its last ones."""
    top, middle, bottom = colors
    filled = [i for i, line in enumerate(lines) if "f" in line]
    first, last = filled[0], filled[-1]
    for y, line in enumerate(lines):
        for x, c in enumerate(line):
            if c == "O":
                canvas.putpixel((x0 + x, y0 + y), OUTLINE + (255,))
            elif c == "f":
                color = top if y <= first + 1 else bottom if y >= last - 1 else middle
                canvas.putpixel((x0 + x, y0 + y), color + (255,))


def glyph(canvas, x0, y0, lines, color, y_offset=0, shadow=None):
    """A picture in the middle of a cell, with a shadow one pixel below it."""
    height, width = len(lines), max(len(line) for line in lines)
    left = x0 + (CELL - width) // 2
    top = y0 + (CELL - height) // 2 + y_offset
    if shadow:
        for y, line in enumerate(lines):
            for x, c in enumerate(line):
                if c == "#":
                    canvas.putpixel((left + x, top + y + 1), shadow + (255,))
    for y, line in enumerate(lines):
        for x, c in enumerate(line):
            if c == "#":
                canvas.putpixel((left + x, top + y), color + (255,))


def label(canvas, x0, y0, text, color=WHITE, y_offset=0, shadow=(24, 24, 32)):
    """Letters of 3 by 5, in the middle of a cell."""
    width = len(text) * 4 - 1
    lines = []
    for row in range(5):
        lines.append(".".join(SMALL_LETTERS[c][row] for c in text))
    assert all(len(line) == width for line in lines)
    glyph(canvas, x0, y0, lines, color, y_offset, shadow)


def face_letter(canvas, x, y, colors, letter):
    shape(canvas, x, y, ROUND, colors)
    glyph(canvas, x, y, LETTERS[letter], WHITE, 0, colors[2])


def face_symbol(canvas, x, y, name, color):
    shape(canvas, x, y, ROUND, DARK)
    glyph(canvas, x, y, SYMBOLS[name], color)


def draw_cell(canvas, row, column, x, y):
    if column in ("a", "b", "x", "y"):
        index = "abxy".index(column)
        if row == "xbox":
            face_letter(canvas, x, y, (GREEN, RED, BLUE, YELLOW)[index], column.upper())
        elif row == "playstation":
            name = ("cross", "circle", "square", "triangle")[index]
            color = ((120, 168, 240), (240, 104, 104), (240, 136, 200), (72, 208, 160))[index]
            face_symbol(canvas, x, y, name, color)
        else:
            face_letter(canvas, x, y, DARK, column.upper())
    elif column in ("lb", "rb"):
        shape(canvas, x, y, BUMPER, METAL)
        side = column[0].upper()
        text = {"xbox": side + "B", "playstation": side + "1", "switch": side}[row]
        label(canvas, x, y, text, y_offset=0)
    elif column in ("lt", "rt"):
        shape(canvas, x, y, TRIGGER, METAL)
        side = column[0].upper()
        text = {"xbox": side + "T", "playstation": side + "2", "switch": "Z" + side}[row]
        label(canvas, x, y, text)
    elif column in ("l3", "r3"):
        shape(canvas, x, y, ROUND, METAL)
        side = column[0].upper()
        text = {"xbox": side + "S", "playstation": side + "3", "switch": side + "S"}[row]
        label(canvas, x, y, text)
    elif column in ("start", "back"):
        if row == "xbox":
            shape(canvas, x, y, SMALL_ROUND, METAL)
            glyph(canvas, x, y, SYMBOLS["right" if column == "start" else "left"], WHITE)
        elif row == "playstation":
            shape(canvas, x, y, PILL, METAL)
            label(canvas, x, y, "OPT" if column == "start" else "SHR")
        else:
            shape(canvas, x, y, SMALL_ROUND, DARK)
            glyph(canvas, x, y, SYMBOLS["plus" if column == "start" else "minus"], WHITE)
    elif column == "dpad":
        shape(canvas, x, y, DPAD, METAL)
        glyph(canvas, x, y, ["##", "##"], DARK[2])


def sheet():
    canvas = Image.new("RGBA", (len(COLUMNS) * CELL, len(ROWS) * CELL), (0, 0, 0, 0))
    for r, row in enumerate(ROWS):
        for c, column in enumerate(COLUMNS):
            draw_cell(canvas, row, column, c * CELL, r * CELL)
    return canvas


def preview(canvas, path, scale=4):
    back = Image.new("RGBA", canvas.size, (8, 8, 24, 255))
    back.alpha_composite(canvas)
    back.resize((canvas.width * scale, canvas.height * scale), Image.NEAREST).convert("RGB").save(path)


def main():
    args = sys.argv[1:]
    canvas = sheet()
    if "--preview" in args:
        at = args.index("--preview")
        preview(canvas, args[at + 1])
        del args[at:at + 2]
    if args:
        canvas.save(args[0])


if __name__ == "__main__":
    main()
