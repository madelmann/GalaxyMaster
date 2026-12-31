#!/usr/bin/env python3
"""Make a small color-key BMP from an RGBA planet image for the far zoom level."""

from __future__ import annotations

import argparse
from pathlib import Path

from PIL import Image


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--size", type=int, default=256)
    parser.add_argument("--alpha-cutoff", type=int, default=128)
    args = parser.parse_args()

    source = Image.open(args.source).convert("RGBA")
    scaled = source.resize((args.size, args.size), Image.Resampling.LANCZOS)
    pixels = []
    raw_pixels = scaled.tobytes()
    for offset in range(0, len(raw_pixels), 4):
        red, green, blue, alpha = raw_pixels[offset : offset + 4]
        pixels.append((255, 0, 255) if alpha < args.alpha_cutoff else (red, green, blue))

    output = Image.new("RGB", scaled.size)
    output.putdata(pixels)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    output.save(args.output, format="BMP")
    print(f"Wrote {args.output} ({args.size}x{args.size}, magenta color key)")


if __name__ == "__main__":
    main()
