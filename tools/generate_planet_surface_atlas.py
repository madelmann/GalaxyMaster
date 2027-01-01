#!/usr/bin/env python3
"""Build the atlases used to draw planet surfaces: one for each biome, all with the same layout."""

import math
import random
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SURFACES = ROOT / "data/Images/Surfaces"
LEGACY = SURFACES / "LegacyEarthTiles"
TERRAIN = SURFACES / "Terrain"  # See LICENSE.txt there for the source of these textures.
MANIFEST = SURFACES / "PlanetSurfaceAtlas.tsv"
TILE = 64
COLUMNS = 12
ROWS = 16
# Must match the constants in PlanetGenerator.cpp.
COVER, LIQUID, GROUND = 17, 26, 27
LIQUID_OFFSET = 42
COVER_OFFSET = LIQUID_OFFSET + 47
MOUNTAIN_OFFSET = COVER_OFFSET + 47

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
# Neighbour bits, clockwise from north; must match kNeighborOffsets in PlanetGenerator.cpp.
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


Color = tuple[int, int, int]
Pixels = list[Color]


def load(path: Path) -> Pixels:
    image = Image.open(path)
    if image.size != (TILE, TILE):
        raise ValueError(f"Expected a {TILE}x{TILE} source tile: {path}")
    return pixels(image)


def recolored(source: Pixels, dark: Color, light: Color) -> Pixels:
    """Keeps the grain of the artwork, but between these two colours."""
    brightness = [sum(pixel) / 3.0 for pixel in source]
    ordered = sorted(brightness)
    low, high = ordered[len(ordered) // 50], ordered[-len(ordered) // 50]
    result = []
    for value in brightness:
        share = max(0.0, min(1.0, (value - low) / max(high - low, 1.0)))
        result.append(tuple(round(a + (b - a) * share) for a, b in zip(dark, light)))
    return result


def grain(name: str, contrast: float, saturation: float = 1.0, flatten: float = 0.6) -> list[list[float]]:
    """How a ground texture deviates from its mean colour; contrast is the standard deviation of its brightness.

    Flatten removes a share of the large blotches, which would show how the tile repeats.
    """
    image = load(TERRAIN / f"{name}.png")
    frequencies = [math.exp(-(k / 2.2) ** 2) for k in range(-TILE // 2, TILE // 2)]
    kernel = [sum(weight * math.cos(2.0 * math.pi * k * n / TILE) for k, weight in enumerate(frequencies, -TILE // 2)) / TILE
              for n in range(TILE)]
    channels = []
    for channel in range(3):
        values = [pixel[channel] for pixel in image]
        mean = sum(values) / len(values)
        # A blur that wraps around the borders, so that the tile stays seamless.
        rows = [sum(kernel[(x - i) % TILE] * values[y * TILE + i] for i in range(TILE)) for y in range(TILE) for x in range(TILE)]
        blurred = [sum(kernel[(y - i) % TILE] * rows[i * TILE + x] for i in range(TILE)) for y in range(TILE) for x in range(TILE)]
        channels.append([value - mean - flatten * (blur - mean) for value, blur in zip(values, blurred)])
    brightness = [sum(pixel) / 3.0 for pixel in zip(*channels)]
    scale = contrast / math.sqrt(sum(value * value for value in brightness) / len(brightness))
    return [[(light + (value - light) * saturation) * scale for value in pixel] for light, pixel in zip(brightness, zip(*channels))]


def quantized(color: list[float]) -> Color:
    """Fewer shades suit the pixel art of the buildings."""
    return tuple(max(0, min(255, round(value / 6.0) * 6)) for value in color)


def textured(name: str, color: Color, contrast: float, saturation: float = 1.0, flatten: float = 0.6) -> Pixels:
    """A ground texture with this mean colour."""
    strength = [0.5 + 0.5 * value / (sum(color) / 3.0) for value in color]
    return [quantized([mean + offset * factor for mean, offset, factor in zip(color, pixel, strength)])
            for pixel in grain(name, contrast, saturation, flatten)]


def mountain(name: str, dark: Color, light: Color, contrast: float) -> Pixels:
    """Ridges between these two colours with the grain of a rock texture, which alone would look flat."""
    return [quantized([a + b for a, b in zip(ridge, pixel)])
            for ridge, pixel in zip(rock(41, dark, light), grain(name, contrast, 0.5, 1.0))]


def rock(seed: int, dark: Color, light: Color) -> Pixels:
    """Ridges that repeat every tile, lit from the upper left."""
    layers = [(tiling_noise(seed + i, cells), weight) for i, (cells, weight) in enumerate(((3, 1.0), (6, 0.45), (16, 0.12)))]
    height = [sum(weight * (1.0 - abs(noise[i])) for noise, weight in layers) for i in range(TILE * TILE)]
    result = []
    for i in range(TILE * TILE):
        x, y = i % TILE, i // TILE
        behind = height[(y + 2) % TILE * TILE + (x + 2) % TILE]
        before = height[(y - 2) % TILE * TILE + (x - 2) % TILE]
        share = max(0.0, min(1.0, 0.45 + 0.9 * (behind - before) + 0.35 * (height[i] - 1.0)))
        result.append(tuple(round(a + (b - a) * share) for a, b in zip(dark, light)))
    return result


class Atlas:
    """The tiles of one biome."""

    def __init__(self) -> None:
        self.image = Image.new("RGB", (COLUMNS * TILE, ROWS * TILE), (255, 0, 255))

    def add(self, index: int, tile: Pixels) -> None:
        image = Image.new("RGB", (TILE, TILE))
        image.putdata(tile)
        row, column = divmod(index, COLUMNS)
        self.image.paste(image, (column * TILE, row * TILE))

    def add_transitions(self, kind: str, offset: int, base: Pixels, target: Pixels, seed: int, border: float, reach: float,
                        wobble: float, softness: float, speckle: float, shadow: float = 0.0) -> None:
        """Draw base tiles into which the target terrain extends by about border pixels.

        A shadow darkens the base next to it, so that a mountain rises from the ground.
        """
        # Outside these limits the terrain would no longer join up at the tile borders.
        variation = wobble + softness + speckle
        if variation >= border or border + variation >= reach:
            raise ValueError(f"The {kind} border varies too much for its position")
        broad, fine = tiling_noise(seed, 3), tiling_noise(seed + 1, 8)
        rng = random.Random(seed + 2)
        grain = [rng.uniform(-speckle, speckle) for _ in range(TILE * TILE)]
        for tile_slot, mask in enumerate(MASKS):
            tile = []
            for i in range(TILE * TILE):
                distance = neighbour_distance(mask, i % TILE, i // TILE, reach) + wobble * (0.7 * broad[i] + 0.3 * fine[i]) + grain[i]
                coverage = max(0.0, min(1.0, 0.5 + (border - distance) / (2.0 * softness)))
                coverage = coverage * coverage * (3.0 - 2.0 * coverage)
                light = 1.0 - shadow * max(0.0, 1.0 - max(distance - border, 0.0) / 12.0) if mask else 1.0
                tile.append(tuple(round(a * light * (1.0 - coverage) + b * coverage) for a, b in zip(base[i], target[i])))
            self.add(offset + tile_slot, tile)


def main() -> None:
    legacy = [load(LEGACY / filename) for filename in LEGACY_TILES]
    # For each biome: liquid, open ground, cover, mountain, and whether its mountains stand on
    # cover. The liquid of Desert is quicksand.
    biomes = {
        "Thea": (recolored(legacy[LIQUID], (30, 84, 140), (62, 130, 184)), textured("Ground080", (196, 172, 120), 9.0),
                 textured("Grass005", (92, 126, 44), 11.0), mountain("Rock061", (66, 62, 56), (150, 142, 128), 9.0), True),
        "Desert": (textured("Ground093C", (232, 208, 160), 7.0), textured("Ground097", (200, 148, 88), 11.0, flatten=0.3),
                   textured("Ground102", (142, 126, 62), 13.0), mountain("Rock061", (74, 38, 22), (184, 112, 68), 11.0), False),
        "Vulcanic": (textured("Lava004", (226, 84, 22), 34.0), textured("Ground095A", (88, 66, 58), 9.0),
                     textured("Rock062", (54, 50, 52), 9.0, 0.5), mountain("Rock061", (24, 16, 18), (122, 78, 66), 10.0), False),
        "Ice": (textured("Ice003", (70, 128, 172), 20.0), textured("Ice004", (160, 196, 218), 16.0, 0.5),
                textured("Snow006", (232, 240, 246), 4.0), mountain("Rock061", (118, 136, 156), (204, 219, 232), 9.0), True),
    }
    for biome, (liquid, ground, cover, peak, on_cover) in biomes.items():
        atlas = Atlas()
        if biome == "Thea":
            for index, tile in enumerate(legacy):
                atlas.add(index, tile)
        for index, tile in ((COVER, cover), (LIQUID, liquid), (GROUND, ground)):
            atlas.add(index, tile)
        # Lava keeps a sharper edge, so that it does not look washed out.
        atlas.add_transitions("liquid", LIQUID_OFFSET, ground, liquid, 11, border=20.0, reach=44.0, wobble=11.0,
                              softness=4.0 if biome == "Vulcanic" else 7.0, speckle=0.0)
        atlas.add_transitions("cover", COVER_OFFSET, ground, cover, 23, border=28.0, reach=58.0, wobble=7.0, softness=2.0,
                              speckle=9.0)
        # The other way round: mountain tiles into which the land around them extends.
        atlas.add_transitions("mountain", MOUNTAIN_OFFSET, peak, cover if on_cover else ground, 37, border=13.0,
                              reach=34.0, wobble=8.0, softness=1.5, speckle=1.0, shadow=0.45)
        output = SURFACES / f"PlanetSurfaceAtlas{biome}.bmp"
        atlas.image.save(output)
        print(f"Wrote {output} ({atlas.image.width}x{atlas.image.height})")

    manifest = ["index\trow\tcolumn\tkind\tneighbor_mask"]
    rows = [(index, "legacy", "") for index in range(len(LEGACY_TILES)) if index not in (COVER, LIQUID, GROUND)]
    rows += [(COVER, "cover", ""), (LIQUID, "liquid", ""), (GROUND, "ground", "")]
    for kind, offset in (("liquid-ground", LIQUID_OFFSET), ("cover-ground", COVER_OFFSET), ("mountain", MOUNTAIN_OFFSET)):
        rows += [(offset + slot, kind, mask) for slot, mask in enumerate(MASKS)]
    for index, kind, mask in sorted(rows):
        row, column = divmod(index, COLUMNS)
        manifest.append(f"{index}\t{row}\t{column}\t{kind}\t{mask}")
    MANIFEST.write_text("\n".join(manifest) + "\n", encoding="utf-8")
    print(f"Wrote {MANIFEST}")


if __name__ == "__main__":
    main()
