#!/usr/bin/env python3
"""Convert the building and ship artwork into the sprites the game loads.

The original packs are not part of the repository. Copy them into data/ to run
this script again:
  data/Pixel_Worlds_SciFi_Space_Props    buildings
  data/Ships/FireBird                    warship
  data/Ships/Interstellar Spaceship      colony ship

A sprite is a 32-bit BMP with transparency. Its first row holds the pictures side
by side: one for a building, eight for a ship, clockwise and starting with the bow
up. Three more rows below repeat them at half, a quarter and an eighth of the size,
because the game would lose too much detail by shrinking them itself. The number of
rows must match kSpriteLevels in src/render/Renderer.cpp. Requires Pillow.
"""
from pathlib import Path

from PIL import Image

DATA = Path(__file__).resolve().parent.parent / "data"
PROPS = DATA / "Pixel_Worlds_SciFi_Space_Props"
OUTPUT = DATA / "Sprites"

LEVELS = 4
STEP = 2 ** (LEVELS - 1)  # Sizes must stay whole numbers on every level.
SHIP_SIZE = 128
HEADINGS = 8

BUILDINGS = {
    "commandcentre": "Buildings/large_dome_habitat_two",
    "drillingtower": "Buildings/drill_tower_asteroid",
    "ironmine": "Buildings/ore_processing_plant_conveyor",
    "laboratory": "Buildings/observatory_dome_telescope_slit",
    "repairstation": "Buildings/mech_repair_bay",
    "rockettower": "Military_Base/missile_launcher_rack",
    "starport": "Buildings/landing_pad_hexagon_platform",
    "tradingpost": "Buildings/cargo_container_stack_yard",
    "windtrap": "Planet_Base/wind_turbine",
}


def bleed_colours(image):
    """Give transparent pixels the colour of their neighbours, so that smooth
    scaling does not draw a dark line around the sprite."""
    source = image.load()
    result = image.copy()
    target = result.load()
    for y in range(image.height):
        for x in range(image.width):
            if source[x, y][3] > 0:
                continue
            near = [
                source[i, j]
                for j in range(max(y - 1, 0), min(y + 2, image.height))
                for i in range(max(x - 1, 0), min(x + 2, image.width))
                if source[i, j][3] > 0
            ]
            if near:
                target[x, y] = tuple(sum(p[c] for p in near) // len(near) for c in range(3)) + (0,)
    return result


def save(pictures, path):
    width, height = pictures[0].size
    sheet = Image.new("RGBA", (width * len(pictures), sum(height >> level for level in range(LEVELS))))
    y = 0
    for level in range(LEVELS):
        size = (width >> level, height >> level)
        for index, picture in enumerate(pictures):
            small = picture if level == 0 else picture.resize(size, Image.Resampling.BOX)
            sheet.paste(small, (index * size[0], y))
        y += size[1]
    path.parent.mkdir(parents=True, exist_ok=True)
    bleed_colours(sheet).save(path)
    print(path.relative_to(DATA), sheet.size)


def building(name):
    image = Image.open(PROPS / f"{name}_1x.png").convert("RGBA")
    image = image.crop(image.getbbox())
    # The building stands on the lower edge; an empty border keeps the sizes apart.
    width = -(-(image.width + 2) // STEP) * STEP
    height = -(-(image.height + 1) // STEP) * STEP
    canvas = Image.new("RGBA", (width, height))
    canvas.paste(image, ((width - image.width) // 2, height - image.height))
    return canvas


def centred(image, size):
    left, top, right, bottom = image.getbbox()
    x, y = (left + right - size) // 2, (top + bottom - size) // 2
    return image.crop((x, y, x + size, y + size)).resize((SHIP_SIZE, SHIP_SIZE), Image.Resampling.BOX)


def ship(pattern, first):
    """Load the eight directions, of which number `first` points up."""
    images = [
        Image.open(DATA / "Ships" / pattern.format((first - 1 + i) % HEADINGS + 1)).convert("RGBA")
        for i in range(HEADINGS)
    ]
    boxes = [image.getbbox() for image in images]
    size = max(max(box[2] - box[0], box[3] - box[1]) for box in boxes) + 8
    return [centred(image, size) for image in images]


def brightened(image):
    """The colony ship is almost black and would vanish in space."""
    red, green, blue, alpha = image.split()
    curve = [min(255, round((value / 255) ** 0.5 * 300)) for value in range(256)]
    return Image.merge("RGBA", (red.point(curve), green.point(curve), blue.point(curve), alpha))


def scout():
    """The original scout: eight 64 pixel pictures on magenta."""
    strip = Image.open(DATA / "Ships" / "scout.bmp").convert("RGBA")
    pictures = []
    for index in range(HEADINGS):
        picture = strip.crop((index * 64, 0, index * 64 + 64, 64))
        pixels = picture.load()
        for y in range(64):
            for x in range(64):
                red, green, blue, _ = pixels[x, y]
                # The edges are blended with the background; the ship itself is green.
                if min(red, blue) > green + 20:
                    pixels[x, y] = (0, 0, 0, 0)
        pictures.append(picture)
    return pictures


def main():
    for name, source in BUILDINGS.items():
        save([building(source)], OUTPUT / "Buildings" / f"{name}.bmp")
    save(scout(), OUTPUT / "Ships" / "scout.bmp")
    save(ship("FireBird/512/Isometric/Firebird_Isometric_dir{}.png", 4), OUTPUT / "Ships" / "warship.bmp")
    colony = ship("Interstellar Spaceship/512/Isometric/interstellar_Isometric_dir{}.png", 8)
    save([brightened(image) for image in colony], OUTPUT / "Ships" / "colonyship.bmp")


if __name__ == "__main__":
    main()
