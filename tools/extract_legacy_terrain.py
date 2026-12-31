#!/usr/bin/env python3
"""Extract embedded BMP tiles from a legacy Delphi TPictureCollection (.dxg)."""

from __future__ import annotations

import argparse
from pathlib import Path
import re


def collection_items(data: bytes) -> list[tuple[str, bytes]]:
    names: list[str] = []
    marker = b"Name" + bytes([6])
    position = 0
    while (position := data.find(marker, position)) != -1:
        length = data[position + 5]
        raw_name = data[position + 6 : position + 6 + length]
        try:
            name = raw_name.decode("ascii")
        except UnicodeDecodeError:
            position += 1
            continue
        if name and all(32 <= byte < 127 for byte in raw_name):
            names.append(name)
        position += 6 + length

    bitmaps: list[bytes] = []
    position = 0
    while (position := data.find(b"BM", position)) != -1:
        if position + 26 <= len(data):
            size = int.from_bytes(data[position + 2 : position + 6], "little")
            width = int.from_bytes(data[position + 18 : position + 22], "little")
            height = int.from_bytes(data[position + 22 : position + 26], "little")
            if 54 <= size <= 1_000_000 and width == 64 and height == 64 and position + size <= len(data):
                bitmaps.append(data[position : position + size])
                position += size
                continue
        position += 2

    if not names or len(names) != len(bitmaps):
        raise ValueError(f"found {len(names)} item names and {len(bitmaps)} 64x64 BMPs")
    return list(zip(names, bitmaps, strict=True))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("collection", type=Path, help="legacy Terrain_Planet_*.dxg file")
    parser.add_argument("output", type=Path, help="directory for extracted BMPs")
    args = parser.parse_args()

    args.output.mkdir(parents=True, exist_ok=True)
    manifest: list[str] = []
    for index, (name, bitmap) in enumerate(collection_items(args.collection.read_bytes())):
        safe_name = re.sub(r"[^A-Za-z0-9_-]+", "_", name).strip("_") or "tile"
        filename = f"{index:02d}_{safe_name}.bmp"
        (args.output / filename).write_bytes(bitmap)
        manifest.append(f"{index}\t{name}\t{filename}")
    (args.output / "manifest.tsv").write_text("\n".join(manifest) + "\n", encoding="utf-8")
    print(f"Extracted {len(manifest)} tiles to {args.output}")


if __name__ == "__main__":
    main()
