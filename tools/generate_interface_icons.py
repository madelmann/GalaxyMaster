#!/usr/bin/env python3
"""Draw the icons of the interface into one picture that the game loads.

The sources are Lucide icons, see LICENSE.txt in their folder. The icons are white, so
that the game can give them any colour. They stand side by side, with smaller copies in
rows below like the sprites of generate_sprites.py. The order of ICONS must match the
enum Icon in src/render/Renderer.hpp. Requires Pillow and the program rsvg-convert.
"""

import io
import subprocess
from pathlib import Path

from PIL import Image

SOURCE = Path(__file__).resolve().parents[1] / "data/Images/Interface/Icons"
OUTPUT = SOURCE.parent / "Icons.bmp"
SIZE = 96  # Must stay a whole number on every level.
LEVELS = 4
ICONS = ("coins", "trending-up", "flask-conical", "handshake", "arrow-left-right", "wrench", "trash-2", "hammer",
         "chevron-left", "chevron-right", "menu", "gamepad-2", "volume-2", "monitor", "keyboard", "users", "bug")


def icon(name: str, size: int) -> Image.Image:
    svg = (SOURCE / f"{name}.svg").read_text(encoding="utf-8").replace("currentColor", "#ffffff")
    command = ["rsvg-convert", "--width", str(size), "--height", str(size)]
    png = subprocess.run(command, input=svg.encode(), capture_output=True, check=True).stdout
    white = Image.new("RGBA", (size, size), (255, 255, 255, 0))
    white.putalpha(Image.open(io.BytesIO(png)).convert("RGBA").getchannel("A"))
    return white


def main() -> None:
    sheet = Image.new("RGBA", (SIZE * len(ICONS), sum(SIZE >> level for level in range(LEVELS))), (255, 255, 255, 0))
    y = 0
    for level in range(LEVELS):
        size = SIZE >> level
        for index, name in enumerate(ICONS):
            sheet.paste(icon(name, size), (index * size, y))
        y += size
    sheet.save(OUTPUT)
    print(f"Wrote {OUTPUT} ({sheet.width}x{sheet.height})")


if __name__ == "__main__":
    main()
