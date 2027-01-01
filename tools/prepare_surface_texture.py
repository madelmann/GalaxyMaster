#!/usr/bin/env python3
"""Turn a seamless texture into a 64x64 tile for generate_planet_surface_atlas.py.

Shrinks it without breaking the seams, limits its contrast to two colours and reduces
the number of colours, so that it fits the pixel art of the buildings. Requires Pillow.

data/Images/Surfaces/Textures/TheaLiquid.png is made from 0028.png of "Animated water
texture 128px" (see README.md) with: --dark 225486 --light 427eaa
"""

import argparse
from pathlib import Path

from PIL import Image, ImageOps

TILE = 64
COLORS = 16


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--dark", required=True, help="colour of the darkest parts, such as 225486")
    parser.add_argument("--light", required=True, help="colour of the brightest parts")
    args = parser.parse_args()

    source = Image.open(args.source).convert("RGB")
    width, height = source.size
    # Repeated on all sides, so that the pixels at the edge blend with the opposite edge.
    repeated = Image.new("RGB", (width * 3, height * 3))
    for row in range(3):
        for column in range(3):
            repeated.paste(source, (column * width, row * height))
    tile = repeated.resize((TILE * 3, TILE * 3), Image.Resampling.LANCZOS).crop((TILE, TILE, TILE * 2, TILE * 2))
    brightness = ImageOps.autocontrast(tile.convert("L"), cutoff=1)
    colored = ImageOps.colorize(brightness, f"#{args.dark}", f"#{args.light}")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    colored.quantize(COLORS, dither=Image.Dither.NONE).convert("RGB").save(args.output)
    print(f"Wrote {args.output} ({TILE}x{TILE})")


if __name__ == "__main__":
    main()
