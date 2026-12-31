#!/usr/bin/env python3
"""Convert prepared biome JPEGs to magenta-key BMPs for SDL_LoadBMP."""

from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[1] / "data" / "Planets"
COLOR_KEY = (255, 0, 255)
BACKGROUND_THRESHOLD = 24


def convert(source_name: str, output_name: str) -> None:
    source = Image.open(ROOT / source_name).convert("RGB")
    for seed in ((0, 0), (source.width - 1, 0), (0, source.height - 1),
                 (source.width - 1, source.height - 1)):
        ImageDraw.floodfill(source, seed, COLOR_KEY, thresh=BACKGROUND_THRESHOLD)
    output = ROOT / output_name
    source.save(output, format="BMP")
    print(f"Wrote {output} ({source.width}x{source.height}, magenta color key)")


def main() -> None:
    convert("thea.jpg", "thea.bmp")
    convert("vulcan.jpg", "vulcan.bmp")
    convert("ice.jpg", "ice.bmp")


if __name__ == "__main__":
    main()
