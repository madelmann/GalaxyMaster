#!/usr/bin/env python3
"""Draw the special sites of the planets, three by three tiles each, as sprites."""

import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

OUTPUT = Path(__file__).resolve().parents[1] / "data/Sprites/Sites"
SIZE = 192  # Three tiles of 64 pixels.
LEVELS = 4  # Must match kSpriteLevels in Renderer.cpp.
FINE = 3  # Drawn larger and reduced for smooth edges.


def canvas():
    image = Image.new("RGBA", (SIZE * FINE, SIZE * FINE))
    return image, ImageDraw.Draw(image)


def scaled(points):
    return [(x * FINE, y * FINE) for x, y in points]


def reduced(image):
    return image.resize((SIZE, SIZE), Image.Resampling.LANCZOS)


def ore_vein():
    """Golden veins with sparkles, for the rock of any biome."""
    rng = random.Random(4)
    image, draw = canvas()
    for row in range(5):
        x, y = 22 + rng.uniform(0, 22), 34 + row * 30
        points = [(x, y)]
        while x < 146 + rng.uniform(0, 16):
            x += 19 + rng.uniform(0, 6)
            y += rng.uniform(-10, 10)
            points.append((x, min(max(y, 18), 174)))
        draw.line(scaled(points), fill=(60, 34, 10, 210), width=11 * FINE, joint="curve")
        draw.line(scaled(points), fill=(222, 150, 40, 255), width=6 * FINE, joint="curve")
        draw.line(scaled([(a - 1, b - 2) for a, b in points]), fill=(255, 216, 116, 255), width=2 * FINE, joint="curve")
    for _ in range(11):
        x, y, r = rng.uniform(26, 166), rng.uniform(24, 168), rng.uniform(4, 7)
        star = [(x + math.cos(i * math.pi / 4) * (r if i % 2 == 0 else r * 0.3), y + math.sin(i * math.pi / 4) * (r if i % 2 == 0 else r * 0.3))
                for i in range(8)]
        draw.polygon(scaled(star), fill=(255, 248, 208, 255))
    return reduced(image)


def power_source(glow):
    """A bright whirl in the liquid."""
    middle = SIZE / 2
    image, draw = canvas()
    for radius in range(86, 0, -3):
        box = scaled([(middle - radius, middle - radius), (middle + radius, middle + radius)])
        draw.ellipse([*box[0], *box[1]], fill=glow + (int(220 * (1 - radius / 88) ** 1.1),))
    result = reduced(image).filter(ImageFilter.GaussianBlur(1))
    image, draw = canvas()
    for radius, width, alpha in ((74, 6, 160), (53, 7, 205), (31, 8, 240)):
        box = scaled([(middle - radius, middle - radius), (middle + radius, middle + radius)])
        for part in range(3):
            start = part * 120 + radius * 2
            draw.arc([*box[0], *box[1]], start, start + 82, fill=(255, 255, 255, alpha), width=width * FINE)
    box = scaled([(middle - 11, middle - 11), (middle + 11, middle + 11)])
    draw.ellipse([*box[0], *box[1]], fill=(255, 255, 255, 255))
    result.alpha_composite(reduced(image))
    return result


def crystal_field():
    """Groups of violet crystals."""
    rng = random.Random(9)
    image, draw = canvas()
    places = []
    while len(places) < 15:
        x, y = rng.uniform(26, 166), rng.uniform(56, 176)
        if all(math.hypot(x - a, (y - b) * 1.6) > 27 for a, b, _ in places):
            places.append((x, y, rng.uniform(0.75, 1.3)))
    places.sort(key=lambda place: place[1])
    for x, y, scale in places:
        draw.ellipse([(x - 17 * scale) * FINE, (y - 5 * scale) * FINE, (x + 20 * scale) * FINE, (y + 7 * scale) * FINE], fill=(0, 0, 0, 85))
    for x, y, scale in places:
        for offset, height, width, tilt in ((-9, 24, 6, -6), (8, 28, 6, 6), (0, 42, 8, 0)):
            def at(u, v):
                return ((x + (offset + u) * scale) * FINE, (y + v * scale) * FINE)
            draw.polygon([at(-width, 0), at(tilt - width, -height * 0.75), at(tilt, -height), at(0, 2)], fill=(206, 130, 255, 255))
            draw.polygon([at(width, 0), at(tilt + width, -height * 0.75), at(tilt, -height), at(0, 2)], fill=(126, 62, 196, 255))
            draw.line([at(tilt - width, -height * 0.75), at(tilt, -height)], fill=(250, 228, 255, 255), width=FINE + 1)
    return reduced(image)


def save(picture, name):
    """All sizes below each other, each half as large as the one before."""
    sheet = Image.new("RGBA", (SIZE, sum(SIZE >> level for level in range(LEVELS))))
    y = 0
    for level in range(LEVELS):
        size = SIZE >> level
        sheet.paste(picture.resize((size, size), Image.Resampling.BOX), (0, y))
        y += size
    OUTPUT.mkdir(parents=True, exist_ok=True)
    sheet.save(OUTPUT / f"{name}.bmp")
    print(f"Wrote {OUTPUT / name}.bmp {sheet.size}")


def main():
    save(ore_vein(), "orevein")
    save(crystal_field(), "crystalfield")
    save(power_source((90, 225, 255)), "powersource")
    save(power_source((255, 240, 150)), "powersource_lava")


if __name__ == "__main__":
    main()
