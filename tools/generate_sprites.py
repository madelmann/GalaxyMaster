#!/usr/bin/env python3
"""Convert the building and ship artwork into the sprites the game loads.

The original packs are not part of the repository. Copy them into data/ to run
this script again:
  data/Pixel_Worlds_SciFi_Space_Props    buildings
  data/Ships/FireBird                    fighter
  data/Ships/Interstellar Spaceship      colony ship

A sprite is a 32-bit BMP with transparency. Its first row holds the pictures side
by side: one for a building, eight for a ship, clockwise and starting with the bow
up. Three more rows below repeat them at half, a quarter and an eighth of the size,
because the game would lose too much detail by shrinking them itself. The number of
rows must match kSpriteLevels in src/render/Renderer.cpp. Requires Pillow.

Every species has a folder with the same file names. Thea and Vulcanic share one set of
buildings in different colours, and so do Desert and Ice.

Everything in data/Sprites/Prepared is proposed artwork that the game does not load
yet. To use a picture, move its entry to the sprites the game loads.
"""
import colorsys
import math
from pathlib import Path

from PIL import Image

DATA = Path(__file__).resolve().parent.parent / "data"
PROPS = DATA / "Pixel_Worlds_SciFi_Space_Props"
OUTPUT = DATA / "Sprites"

LEVELS = 4
STEP = 2 ** (LEVELS - 1)  # Sizes must stay whole numbers on every level.
SHIP_SIZE = 128
HEADINGS = 8
CAMERA_TILT = 0.62  # Height to width ratio of the ground in the ships' pictures.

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


def ship(pattern, first):
    """Load the eight directions, of which number `first` points up."""
    images = [
        Image.open(DATA / "Ships" / pattern.format((first - 1 + i) % HEADINGS + 1)).convert("RGBA")
        for i in range(HEADINGS)
    ]
    return same_size(images)


def same_size(images):
    boxes = [image.getbbox() for image in images]
    size = max(max(box[2] - box[0], box[3] - box[1]) for box in boxes) + 8
    return [centred(image, size) for image in images]


def joined(core, flank, scale, offset, setback):
    """Join two hulls, around a third one if there is a core, because the packs have too
    few ships that can be seen from all directions."""
    width = round(SHIP_SIZE * scale)
    pictures = []
    for index in range(HEADINGS):
        angle = math.radians(index * 360 / HEADINGS)
        forward_x, forward_y = math.sin(angle), -math.cos(angle)
        side = flank[index].resize((width, width), Image.Resampling.LANCZOS)
        hulls = [(0, 0, core[index])] if core else []
        for sign in (-1, 1):
            x = -sign * offset * forward_y - setback * forward_x
            y = sign * offset * forward_x - setback * forward_y
            hulls.append((x, y * CAMERA_TILT, side))
        canvas = Image.new("RGBA", (2 * SHIP_SIZE, 2 * SHIP_SIZE))
        # What is farther down the picture is closer and covers the others.
        for x, y, hull in sorted(hulls, key=lambda entry: entry[1]):
            canvas.alpha_composite(hull, (round(SHIP_SIZE + x - hull.width / 2), round(SHIP_SIZE + y - hull.height / 2)))
        pictures.append(canvas)
    return same_size(pictures)


def brightened(image):
    """The colony ship is almost black and would vanish in space."""
    red, green, blue, alpha = image.split()
    curve = [min(255, round((value / 255) ** 0.5 * 300)) for value in range(256)]
    return Image.merge("RGBA", (red.point(curve), green.point(curve), blue.point(curve), alpha))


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


def vulcanic_ship_colour(hue, saturation, value):
    """Gold hull with red lights; dark grey or red would vanish in space or over the
    species' own planets."""
    if value > 0.75 and saturation > 0.3:
        return 0.0, 0.85, 1.0
    return 0.12, 0.6, min(value * 1.2, 1.0)


def desert_ship_colour(hue, saturation, value):
    """Teal hull with orange lights, like the buildings."""
    if value > 0.75 and saturation > 0.3:
        return 0.08, 0.85, 1.0
    return 0.49, 0.7, value * 1.05


def ice_building_colour(hue, saturation, value):
    """Blue walls with cyan lights instead of teal and orange."""
    if hue < 0.2 or hue > 0.9:
        return 0.5, saturation * 0.75, min(value * 1.1, 1.0)
    return 0.62, saturation * 0.8, min(value * 1.15, 1.0)


def ice_ship_colour(hue, saturation, value):
    if value > 0.75 and saturation > 0.3:
        return 0.5, 0.6, 1.0
    return 0.61, 0.6, min(value * 1.2, 1.0)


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


def green_scout_as(colour):
    """The scout is green all over; its lights are the bright, saturated parts."""
    return lambda hue, saturation, value: colour(hue, saturation if value > 0.75 else 0.2, min(value * 1.3, 1.0))


def main():
    def unchanged(*hsv):
        return hsv

    firebird = ship("FireBird/512/Isometric/Firebird_Isometric_dir{}.png", 4)
    interstellar = ship("Interstellar Spaceship/512/Isometric/interstellar_Isometric_dir{}.png", 8)
    interstellar = [brightened(image) for image in interstellar]
    trident = joined(firebird, firebird, 0.7, 40, 16)
    carrier = joined(firebird, interstellar, 0.75, 36, 12)
    bomber = joined(interstellar, firebird, 0.7, 38, 14)
    # Folder: buildings and their colour, fighter, battleship, colony ship, colour of the ships.
    species = {
        "Thea": (BUILDINGS, unchanged, firebird, trident, interstellar, unchanged),
        "Vulcanic": (BUILDINGS, vulcanic_building_colour, firebird, trident, interstellar, vulcanic_ship_colour),
        "Desert": (ALIEN_BUILDINGS, unchanged, interstellar, carrier, freighter(), desert_ship_colour),
        "Ice": (ALIEN_BUILDINGS, ice_building_colour, interstellar, carrier, freighter(), ice_ship_colour),
    }
    for folder, (buildings, building_colour, fighter, large, settler, ship_colour) in species.items():
        for name, source in buildings.items():
            save([recoloured(building(source), building_colour)], OUTPUT / folder / f"{name}.bmp")
        scout_colour = unchanged if ship_colour is unchanged else green_scout_as(ship_colour)
        save([recoloured(image, scout_colour) for image in scout()], OUTPUT / folder / "scout.bmp")
        save([recoloured(image, ship_colour) for image in fighter], OUTPUT / folder / "fighter.bmp")
        destroyer = joined(None, fighter, 0.85, 24, 0)
        save([recoloured(image, ship_colour) for image in destroyer], OUTPUT / folder / "destroyer.bmp")
        save([recoloured(image, ship_colour) for image in bomber], OUTPUT / folder / "bomber.bmp")
        save([recoloured(image, ship_colour) for image in large], OUTPUT / folder / "battleship.bmp")
        save([recoloured(image, ship_colour) for image in settler], OUTPUT / folder / "colonyship.bmp")

    prepared = OUTPUT / "Prepared"
    for group, sprites in PREPARED.items():
        for name, source in sprites.items():
            save([building(source)], prepared / group / f"{name}.bmp")
    save(freighter(), prepared / "Ships" / "freighter.bmp")


if __name__ == "__main__":
    main()
