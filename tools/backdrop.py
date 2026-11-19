#!/usr/bin/env python3
"""Turn the player's picture for behind the game, art/fondo.jpg or .png, into build/backdrop.bmp, which is what the window can read
(src/mods/backdrop.cpp). The picture is someone's art and stays out of the repository, as all of art/ does.

Usage: python -I tools/backdrop.py

It is shown where the window has room around the game's picture, as large as it takes to cover the window and with its middle kept, so
one of the display's shape, as 1920 by 1080, loses nothing. Made again only when the picture is newer. With no picture, the file goes.
"""
import glob
import os
import sys

sys.path.insert(0, r"C:\proyectos\umvc3-docs\.pylib")
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TARGET = os.path.join(ROOT, "build", "backdrop.bmp")


def main():
    found = [path for path in sorted(glob.glob(os.path.join(ROOT, "art", "fondo.*"))) if path.lower().endswith((".jpg", ".jpeg", ".png", ".bmp"))]
    if not found:
        if os.path.exists(TARGET):
            os.remove(TARGET)
        return
    source = found[0]
    if os.path.exists(TARGET) and os.path.getmtime(TARGET) >= max(os.path.getmtime(source), os.path.getmtime(__file__)):
        return
    os.makedirs(os.path.dirname(TARGET), exist_ok=True)
    image = Image.open(source).convert("RGB")
    image.save(TARGET, "BMP")
    print(f"backdrop: {os.path.basename(source)}, {image.width}x{image.height}")


if __name__ == "__main__":
    main()
