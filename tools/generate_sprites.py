#!/usr/bin/env python3
"""Convert the building and ship artwork into the sprites the game loads.

The ships are made from data/Ships. The pack with the buildings is not part of the
repository. Copy it to data/Pixel_Worlds_SciFi_Space_Props to make them again; without
it the script only makes the ships.

A sprite is a 32-bit BMP with transparency. Its first row holds the pictures side
by side: one for a building, eight for a ship, clockwise and starting with the bow
up. Three more rows below repeat them at half, a quarter and an eighth of the size,
because the game would lose too much detail by shrinking them itself. The number of
rows must match kSpriteLevels in src/render/Renderer.cpp. Requires Pillow.

Every species has a folder with the same file names. Thea and Vulcanic share one set of
buildings and ships in different colours, and so do Desert and Ice.

Everything in data/Sprites/Prepared is proposed artwork that the game does not load
yet. To use a picture, move its entry to the sprites the game loads.
"""
import colorsys
from pathlib import Path

from PIL import Image, ImageFilter

DATA = Path(__file__).resolve().parent.parent / "data"
PROPS = DATA / "Pixel_Worlds_SciFi_Space_Props"
PRERENDERED = DATA / "Ships" / "Prerendered"  # See LICENSE.txt there.
OUTPUT = DATA / "Sprites"

LEVELS = 4
STEP = 2 ** (LEVELS - 1)  # Sizes must stay whole numbers on every level.
SHIP_SIZE = 128
HEADINGS = 8
SHEET_COLUMNS = 3
SHEET_CELL = 180

BUILDINGS = {
    "cannontower": "Military_Base/anti_air_turret",
    "commandcentre": "Buildings/large_dome_habitat_two",
    "drillingtower": "Buildings/drill_tower_asteroid",
    "fusionreactor": "Buildings/fusion_reactor_building_glowing",
    "ironmine": "Buildings/ore_processing_plant_conveyor",
    "laboratory": "Buildings/observatory_dome_telescope_slit",
    "largestarport": "Buildings/hangar_building_large_open",
    "refinery": "Buildings/mining_refinery_pipes_tanks",
    "repairstation": "Buildings/mech_repair_bay",
    "researchcentre": "Buildings/research_laboratory_building_antennas",
    "rockettower": "Military_Base/missile_launcher_rack",
    "shieldgenerator": "Buildings/shield_generator_tower_energy",
    "starport": "Buildings/landing_pad_hexagon_platform",
    "tradingpost": "Buildings/cargo_container_stack_yard",
    "windtrap": "Planet_Base/wind_turbine",
}

ALIEN_BUILDINGS = {
    "cannontower": "Buildings/alien_bridge_bones",
    "commandcentre": "Buildings/alien_queen_chamber",
    "drillingtower": "Buildings/alien_hive_tower",
    "fusionreactor": "Buildings/alien_obelisk_glowing_runes",
    "ironmine": "Buildings/alien_mushroom_house",
    "laboratory": "Buildings/alien_crystal_shrine",
    "largestarport": "Buildings/alien_spaceship_landed_organic",
    "refinery": "Buildings/alien_hut_made_shells",
    "repairstation": "Buildings/alien_nest_giant_eggs",
    "researchcentre": "Buildings/alien_temple_glowing_pyramid",
    "rockettower": "Buildings/alien_watchtower_stilts",
    "shieldgenerator": "Buildings/alien_arena_ring",
    "starport": "Buildings/alien_portal_gate_arch",
    "tradingpost": "Buildings/alien_market_stall_organic",
    "windtrap": "Buildings/alien_energy_pylon",
}

# The scout is not listed, it is the original one in every species.
SHIPS = {
    "fighter": "terrok2",
    "bomber": "terrok1",
    "destroyer": "colony2",
    "battleship": "terrok3",
    "colonyship": "colony1",
}

ALIEN_SHIPS = {
    "fighter": "kelvor1",
    "bomber": "kelvor3",
    "destroyer": "kelvor2",
    "battleship": "colony4",
    "colonyship": "colony3",
}

# Proposed, not loaded by the game yet.
PREPARED = {
    "Buildings": {
        "greenhouse": "Buildings/greenhouse_dome_plants_inside",
        "habitat": "Buildings/modular_habitat_block_stacked",
        "markethall": "Buildings/market_hall_glass_roof",
        "monument": "Buildings/monument_floating_ring",
        "radarstation": "Buildings/radar_station_rotating_dish",
    },
    "Objects": {
        "alienruins": "Buildings/alien_ruins_broken_columns",
        "crashedship": "Buildings/crashed_spaceship_wreck_half",
        "dockingring": "Buildings/orbital_docking_ring_segment",
        "spacestation": "Buildings/space_station_module_solar",
    },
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


def ship(name):
    """Load the eight directions, clockwise from the bow pointing up."""
    sheet = Image.open(PRERENDERED / f"{name}.png").convert("RGBA")
    images = []
    for index in range(HEADINGS):
        row, column = divmod(index, SHEET_COLUMNS)
        left, top = column * SHEET_CELL, row * SHEET_CELL
        images.append(sheet.crop((left, top, left + SHEET_CELL, top + SHEET_CELL)))
    return same_size(images)


def same_size(images):
    boxes = [image.getbbox() for image in images]
    size = max(max(box[2] - box[0], box[3] - box[1]) for box in boxes) + 8
    return [centred(image, size) for image in images]


def recoloured(image, colour):
    """Pass every visible pixel's hue, saturation and value through `colour`."""
    result = image.copy()
    pixels = result.load()
    for y in range(result.height):
        for x in range(result.width):
            red, green, blue, alpha = pixels[x, y]
            if alpha == 0:
                continue
            hsv = colour(*colorsys.rgb_to_hsv(red / 255, green / 255, blue / 255))
            pixels[x, y] = tuple(round(min(channel, 1.0) * 255) for channel in colorsys.hsv_to_rgb(*hsv)) + (alpha,)
    return result


def vulcanic_building_colour(hue, saturation, value):
    """Dark grey walls, red stripes and yellow windows."""
    if 0.4 < hue < 0.75 and saturation > 0.4 and value > 0.6:
        return 0.11, min(saturation * 1.2, 1.0), value
    if saturation < 0.3 or 0.4 < hue < 0.75:
        return 0.03, 0.12, value * 0.6
    return 0.0, min(saturation * 1.1, 1.0), value * 0.85


def has_accent(name, red, green, blue):
    """Whether a colour of the artwork belongs to the parts painted in the accent colour: the
    blue panels of the terrok ships, the bare metal between the brown wings of the kelvor
    ships, and the domes and pipes of the colony ships, a little warmer than their hull."""
    hue, saturation, _ = colorsys.rgb_to_hsv(red / 255, green / 255, blue / 255)
    if name.startswith("terrok"):
        return saturation > 0.25 and 0.45 < hue < 0.75
    if name.startswith("kelvor"):
        return saturation < 0.3
    return saturation > 0.08 and hue < 0.25


def painted(image, name, hull, accent):
    """A prerendered ship in the colours of a species; hull and accent are pairs of hue and saturation."""
    # Judging by the surroundings of a pixel keeps the painted parts free of speckles.
    surroundings = image.convert("RGB").filter(ImageFilter.MedianFilter(5)).load()
    # The originals are so dark that they would vanish in space, the colony ships most of all.
    gain = 1.55 if name.startswith("colony") else 1.25
    result = image.copy()
    pixels = result.load()
    for y in range(result.height):
        for x in range(result.width):
            *color, alpha = pixels[x, y]
            if alpha == 0:
                continue
            is_accent = has_accent(name, *surroundings[x, y])
            value = (max(color) / 255) ** 0.65 * gain * (1.15 if is_accent else 1.0)
            red, green, blue = colorsys.hsv_to_rgb(*(accent if is_accent else hull), min(value, 1.0))
            pixels[x, y] = (round(red * 255), round(green * 255), round(blue * 255), alpha)
    return result


def ice_building_colour(hue, saturation, value):
    """Blue walls with cyan lights instead of teal and orange."""
    if hue < 0.2 or hue > 0.9:
        return 0.5, saturation * 0.75, min(value * 1.1, 1.0)
    return 0.62, saturation * 0.8, min(value * 1.15, 1.0)


def freighter():
    """The pack shows it from one side only. It looks much the same from the front
    and the back, so this picture and its mirror image stand in for all directions."""
    image = Image.open(PROPS / "Buildings/cargo_freighter_spaceship_parked_1x.png").convert("RGBA")
    size = max(image.getbbox()[2] - image.getbbox()[0], image.getbbox()[3] - image.getbbox()[1]) + 8
    rising = centred(image, size)
    falling = rising.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    return [rising, rising, rising, falling, falling, rising, falling, falling]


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


def scout_paint(hull, accent):
    """The scout is green all over; its lights are the bright, saturated parts."""
    return lambda hue, saturation, value: (*accent, 1.0) if value > 0.75 and saturation > 0.3 else (*hull, min(value * 1.5, 1.0))


def save_buildings():
    def unchanged(*hsv):
        return hsv

    species = {
        "Thea": (BUILDINGS, unchanged),
        "Vulcanic": (BUILDINGS, vulcanic_building_colour),
        "Desert": (ALIEN_BUILDINGS, unchanged),
        "Ice": (ALIEN_BUILDINGS, ice_building_colour),
    }
    for folder, (buildings, colour) in species.items():
        for name, source in buildings.items():
            save([recoloured(building(source), colour)], OUTPUT / folder / f"{name}.bmp")

    prepared = OUTPUT / "Prepared"
    for group, sprites in PREPARED.items():
        for name, source in sprites.items():
            save([building(source)], prepared / group / f"{name}.bmp")
    save(freighter(), prepared / "Ships" / "freighter.bmp")


def save_ships():
    # Hue and saturation of the hull and of its panels or lights, like the buildings.
    species = {
        "Thea": (SHIPS, (0.58, 0.06), (0.07, 0.8)),
        "Vulcanic": (SHIPS, (0.12, 0.6), (0.0, 0.85)),
        "Desert": (ALIEN_SHIPS, (0.49, 0.65), (0.08, 0.85)),
        "Ice": (ALIEN_SHIPS, (0.61, 0.6), (0.5, 0.55)),
    }
    for folder, (ships, hull, accent) in species.items():
        save([recoloured(image, scout_paint(hull, accent)) for image in scout()], OUTPUT / folder / "scout.bmp")
        for name, source in ships.items():
            save([painted(image, source, hull, accent) for image in ship(source)], OUTPUT / folder / f"{name}.bmp")


def main():
    save_ships()
    if PROPS.exists():
        save_buildings()
    else:
        print(f"Skipped the buildings, {PROPS.relative_to(DATA.parent)} is missing")


if __name__ == "__main__":
    main()
