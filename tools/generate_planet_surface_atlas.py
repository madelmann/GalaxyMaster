#!/usr/bin/env python3
"""Build the single 12x12 atlas used to draw every planet surface tile."""

from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SURFACES = ROOT / "data/Images/Surfaces"
TILES = SURFACES / "Tiles"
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
WATER_SOURCES = tuple(
    f"gras4/{name}" for name in
    ("sand6.bmp", "sand7.bmp", "sand8.bmp", "sand1.bmp", "sand2.bmp", "sand3.bmp", "sand4.bmp", "sand5.bmp")
)
GRASS_SOURCES = tuple(f"landscape2/{name}.bmp" for name in (7, 8, 1, 2, 3, 4, 5, 6))


def canonical_mask(mask: int) -> int:
    for diagonal, first_cardinal, second_cardinal in (
        (1, 0, 2), (3, 2, 4), (5, 4, 6), (7, 6, 0)
    ):
        if not (mask & (1 << first_cardinal) and mask & (1 << second_cardinal)):
            mask &= ~(1 << diagonal)
    return mask


MASKS = sorted({canonical_mask(mask) for mask in range(256)})
assert len(MASKS) == 47


def pixels(image: Image.Image):
    return list(image.convert("RGB").getdata())


def average_color(image: Image.Image) -> tuple[float, float, float]:
    data = pixels(image)
    return tuple(sum(pixel[channel] for pixel in data) / len(data) for channel in range(3))


def coverage_field(edge: Image.Image, base: Image.Image, target: Image.Image) -> list[float]:
    base_color, target_color = average_color(base), average_color(target)
    vector = tuple(t - b for b, t in zip(base_color, target_color))
    denominator = sum(component * component for component in vector)
    return [
        max(0.0, min(1.0, sum((pixel[c] - base_color[c]) * vector[c] for c in range(3)) / denominator))
        for pixel in pixels(edge)
    ]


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


def add_transition_tiles(kind: str, offset: int, base_path: str, target_path: str,
                         source_names: tuple[str, ...]) -> None:
    base = Image.open(TILES / base_path).convert("RGB")
    target = Image.open(TILES / target_path).convert("RGB")
    edge_fields = [coverage_field(Image.open(TILES / source), base, target) for source in source_names]
    base_pixels, target_pixels = pixels(base), pixels(target)
    for tile_slot, mask in enumerate(MASKS):
        index = offset + tile_slot
        row, column = divmod(index, GRID)
        tile = Image.new("RGB", (TILE, TILE))
        output = tile.load()
        for pixel_index in range(TILE * TILE):
            coverage = max((edge_fields[direction][pixel_index]
                            for direction in range(8) if mask & (1 << direction)), default=0.0)
            a, b = base_pixels[pixel_index], target_pixels[pixel_index]
            output[pixel_index % TILE, pixel_index // TILE] = tuple(
                round(x * (1.0 - coverage) + y * coverage) for x, y in zip(a, b)
            )
        atlas.paste(tile, (column * TILE, row * TILE))
        source_list = ",".join(source_names[i] for i in range(8) if mask & (1 << i)) or "base fill"
        manifest.append(f"{index}\t{row}\t{column}\t{kind}\t{mask}\t{source_list}")


add_transition_tiles("water-sand", WATER_SAND_OFFSET, "gras4/sand.bmp", "gras4/water.bmp", WATER_SOURCES)
add_transition_tiles("grass-sand", GRASS_SAND_OFFSET, "landscape2/dessert.bmp", "landscape2/gras.bmp", GRASS_SOURCES)

atlas.save(OUTPUT)
MANIFEST.write_text("\n".join(manifest) + "\n", encoding="utf-8")
print(f"Wrote {OUTPUT} ({atlas.width}x{atlas.height}, {len(manifest) - 1} tiles)")
print(f"Wrote {MANIFEST}")
