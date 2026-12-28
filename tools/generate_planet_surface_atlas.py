#!/usr/bin/env python3
"""Build the single 12x12 atlas used to draw every planet surface tile."""

import math
import random
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SURFACES = ROOT / "data/Images/Surfaces"
LEGACY = SURFACES / "LegacyEarthTiles"
OUTPUT = SURFACES / "PlanetSurfaceAtlas.bmp"
MANIFEST = SURFACES / "PlanetSurfaceAtlas.tsv"
TILE = 64
GRID = 12
WATER_SAND_OFFSET = 42
GRASS_SAND_OFFSET = WATER_SAND_OFFSET + 47

LEGACY_TILES = (
    "00_Terrain.bmp", "01_Diag_Gras_1.bmp", "02_Diag_Gras_2.bmp", "03_Diag_Gras_3.bmp",
    "04_Diag_Gras_4.bmp", "05_Diag_Gras_5.bmp", "06_Diag_Gras_6.bmp", "07_Diag_Gras_7.bmp",
    "08_Diag_Gras_8.bmp", "09_Plain_Gras_1.bmp", "10_Plain_Gras_2.bmp", "11_Plain_Gras_3.bmp",
    "12_Plain_Gras_4.bmp", "13_Plain_Gras_5.bmp", "14_Plain_Gras_6.bmp", "15_Plain_Gras_7.bmp",
    "16_Plain_Gras_8.bmp", "17_Gras.bmp", "18_Plain_Gras_9.bmp", "19_Plain_Gras_10.bmp",
    "20_Plain_Gras_11.bmp", "21_Plain_Gras_12.bmp", "22_Plain_Gras_13.bmp", "23_Plain_Gras_14.bmp",
    "24_Plain_Gras_15.bmp", "25_Plain_Gras_16.bmp", "26_Wasser.bmp", "27_Sand.bmp",
    "28_Sand_1.bmp", "29_Sand_2.bmp", "30_Sand_3.bmp", "31_Sand_4.bmp", "32_Sand_5.bmp",
    "33_Sand_6.bmp", "34_Sand_7.bmp", "35_Sand_8.bmp", "36_test.bmp", "37_test2.bmp",
    "38_test3.bmp", "39_itest.bmp", "40_itest2.bmp", "41_itest3.bmp",
)
# The transitions use the same fills as the open ground, so colours always match.
GRASS_TILE, WATER_TILE, SAND_TILE = LEGACY_TILES[17], LEGACY_TILES[26], LEGACY_TILES[27]

# Neighbour bits, clockwise from north; must match kNeighborOffsets in PlanetMap.cpp.
DIRECTIONS = ((0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1))


def canonical_mask(mask: int) -> int:
    """Drop diagonal neighbours whose corner an adjacent side already covers."""
    for diagonal in (1, 3, 5, 7):
        if mask & (1 << (diagonal - 1)) or mask & (1 << ((diagonal + 1) % 8)):
            mask &= ~(1 << diagonal)
    return mask


MASKS = sorted({canonical_mask(mask) for mask in range(256)})
assert len(MASKS) == 47


def pixels(image: Image.Image) -> list[tuple[int, int, int]]:
    data = image.convert("RGB").tobytes()
    return [tuple(data[i:i + 3]) for i in range(0, len(data), 3)]


def tiling_noise(seed: int, cells: int) -> list[float]:
    """Smooth noise from -1 to 1 that repeats every tile, so it has no seams."""
    rng = random.Random(seed)
    lattice = [[rng.uniform(-1.0, 1.0) for _ in range(cells)] for _ in range(cells)]
    result = []
    for y in range(TILE):
        for x in range(TILE):
            u, v = x * cells / TILE, y * cells / TILE
            column, row = int(u), int(v)
            fx, fy = (f * f * (3.0 - 2.0 * f) for f in (u - column, v - row))
            right, below = (column + 1) % cells, (row + 1) % cells
            upper = lattice[row][column] * (1.0 - fx) + lattice[row][right] * fx
            lower = lattice[below][column] * (1.0 - fx) + lattice[below][right] * fx
            result.append(upper * (1.0 - fy) + lower * fy)
    return result


def neighbour_distance(mask: int, x: int, y: int, reach: float) -> float:
    """Distance in pixels to the neighbouring terrain, at most reach.

    It only depends on where the other terrain is, so two adjacent tiles agree
    along their shared border. Combining the sides like this rounds the corners.
    """
    total = 0.0
    for direction, (dx, dy) in enumerate(DIRECTIONS):
        if mask & (1 << direction):
            px, py = x + 0.5, y + 0.5
            across = {-1: px, 0: 0.0, 1: TILE - px}[dx]
            down = {-1: py, 0: 0.0, 1: TILE - py}[dy]
            total += max(reach - math.hypot(across, down), 0.0) ** 2
    return reach - math.sqrt(total)


atlas = Image.new("RGB", (GRID * TILE, GRID * TILE), (255, 0, 255))
manifest = ["index\trow\tcolumn\tkind\tneighbor_mask\tsource"]

for index, filename in enumerate(LEGACY_TILES):
    row, column = divmod(index, GRID)
    source = LEGACY / filename
    image = Image.open(source).convert("RGB")
    if image.size != (TILE, TILE):
        raise ValueError(f"Expected a {TILE}x{TILE} source tile: {source}")
    atlas.paste(image, (column * TILE, row * TILE))
    manifest.append(f"{index}\t{row}\t{column}\tbase\t\tLegacyEarthTiles/{filename}")


def add_transition_tiles(kind: str, offset: int, target_name: str, seed: int, border: float, reach: float,
                         wobble: float, softness: float, speckle: float) -> None:
    """Draw sand tiles into which the target terrain extends by about border pixels.

    """
    # Outside these limits the terrain would no longer join up at the tile borders.
    variation = wobble + softness + speckle
    if variation >= border or border + variation >= reach:
        raise ValueError(f"The {kind} border varies too much for its position")
    base_pixels = pixels(Image.open(LEGACY / SAND_TILE))
    target_pixels = pixels(Image.open(LEGACY / target_name))
    broad, fine = tiling_noise(seed, 3), tiling_noise(seed + 1, 8)
    rng = random.Random(seed + 2)
    grain = [rng.uniform(-speckle, speckle) for _ in range(TILE * TILE)]
    for tile_slot, mask in enumerate(MASKS):
        index = offset + tile_slot
        row, column = divmod(index, GRID)
        tile = Image.new("RGB", (TILE, TILE))
        output = tile.load()
        for i in range(TILE * TILE):
            x, y = i % TILE, i // TILE
            distance = neighbour_distance(mask, x, y, reach) + wobble * (0.7 * broad[i] + 0.3 * fine[i]) + grain[i]
            coverage = max(0.0, min(1.0, 0.5 + (border - distance) / (2.0 * softness)))
            coverage = coverage * coverage * (3.0 - 2.0 * coverage)
            output[x, y] = tuple(round(a * (1.0 - coverage) + b * coverage)
                                 for a, b in zip(base_pixels[i], target_pixels[i]))
        atlas.paste(tile, (column * TILE, row * TILE))
        source = f"LegacyEarthTiles/{SAND_TILE},LegacyEarthTiles/{target_name}"
        manifest.append(f"{index}\t{row}\t{column}\t{kind}\t{mask}\t{source}")


add_transition_tiles("water-sand", WATER_SAND_OFFSET, WATER_TILE, 11, border=20.0, reach=44.0, wobble=11.0, softness=7.0, speckle=0.0)
add_transition_tiles("grass-sand", GRASS_SAND_OFFSET, GRASS_TILE, 23, border=28.0, reach=58.0, wobble=7.0, softness=2.0, speckle=9.0)

atlas.save(OUTPUT)
MANIFEST.write_text("\n".join(manifest) + "\n", encoding="utf-8")
print(f"Wrote {OUTPUT} ({atlas.width}x{atlas.height}, {len(manifest) - 1} tiles)")
print(f"Wrote {MANIFEST}")
