#!/usr/bin/env python3
"""Draw the mouse cursors as 32x32 BMP files with magenta as transparent colour.

The files are plain images: replace any of them with your own artwork. The click
position of each cursor is defined in src/core/Platform.cpp. Requires Pillow.
"""
from pathlib import Path

from PIL import Image, ImageDraw

SIZE = 32
SCALE = 8  # Draw large and shrink for smoother shapes.
OUTPUT = Path(__file__).resolve().parent.parent / "data" / "Images" / "Cursors"

KEY = (255, 0, 255)
OUTLINE = (10, 12, 30, 255)
BLUE = (120, 150, 255, 255)
GOLD = (255, 210, 70, 255)
GREEN = (70, 230, 100, 255)
RED = (255, 80, 65, 255)
WHITE = (235, 238, 245, 255)

ARROW = [(1, 1), (1, 21), (6, 16.5), (10, 25), (14, 23), (10, 15), (17, 15)]


def canvas():
    image = Image.new("RGBA", (SIZE * SCALE, SIZE * SCALE), (0, 0, 0, 0))
    return image, ImageDraw.Draw(image)


def scaled(points):
    return [(x * SCALE, y * SCALE) for x, y in points]


def outlined_polygon(draw, points, fill):
    closed = scaled(points + points[:2])
    draw.line(closed, fill=OUTLINE, width=3 * SCALE, joint="curve")
    draw.polygon(scaled(points), fill=fill)


def outlined_lines(draw, lines, fill, width=3):
    for colour, extra in ((OUTLINE, 2), (fill, 0)):
        for line in lines:
            draw.line(scaled(line), fill=colour, width=(width + extra) * SCALE)


def outlined_circle(draw, x, y, radius, fill, width=3):
    for colour, extra in ((OUTLINE, 1), (fill, 0)):
        r = radius + extra
        draw.ellipse(scaled([(x - r, y - r), (x + r, y + r)]), outline=colour, width=(width + 2 * extra) * SCALE)


def save(name, image):
    small = image.resize((SIZE, SIZE), Image.LANCZOS)
    result = Image.new("RGB", (SIZE, SIZE), KEY)
    for y in range(SIZE):
        for x in range(SIZE):
            red, green, blue, alpha = small.getpixel((x, y))
            if alpha >= 128:
                result.putpixel((x, y), (red, green, blue))
    result.save(OUTPUT / f"{name}.bmp")


def arrow(fill):
    image, draw = canvas()
    outlined_polygon(draw, ARROW, fill)
    return image, draw


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)

    save("arrow", arrow(BLUE)[0])
    save("active", arrow(GOLD)[0])

    image, draw = arrow(BLUE)
    outlined_lines(draw, [[(24, 18), (24, 30)], [(18, 24), (30, 24)]], GREEN)
    save("build", image)

    image, draw = arrow(BLUE)
    outlined_lines(draw, [[(20, 16), (20, 31)]], WHITE, 2)
    outlined_polygon(draw, [(21, 16.5), (30, 20), (21, 23.5)], GREEN)
    save("colonize", image)

    image, draw = arrow(BLUE)
    outlined_lines(draw, [[(19, 19), (29, 29)], [(29, 19), (19, 29)]], RED)
    save("demolish", image)

    # A spanner: the jaw is cut out of the round head.
    image, draw = arrow(BLUE)
    outlined_lines(draw, [[(18, 30), (26, 22)]], GREEN, 3)
    outlined_circle(draw, 26, 22, 4, GREEN, 4)
    draw.polygon(scaled([(26, 21), (29, 24), (34, 18), (30, 14)]), fill=(0, 0, 0, 0))
    save("repair", image)

    image, draw = arrow(BLUE)
    outlined_circle(draw, 24, 24, 6, RED, 2)
    draw.line(scaled([(20, 20), (28, 28)]), fill=RED, width=2 * SCALE)
    save("blocked", image)

    image, draw = canvas()
    outlined_circle(draw, 16, 16, 9, GREEN, 2)
    outlined_lines(draw, [[(16, 2), (16, 10)], [(16, 22), (16, 30)], [(2, 16), (10, 16)], [(22, 16), (30, 16)]], GREEN, 2)
    save("move", image)

    image, draw = canvas()
    outlined_circle(draw, 16, 16, 9, RED, 2)
    outlined_lines(draw, [[(16, 2), (16, 13)], [(16, 19), (16, 30)], [(2, 16), (13, 16)], [(19, 16), (30, 16)]], RED, 2)
    save("attack", image)

    for name, angle in (("n", 0), ("nw", 45), ("w", 90), ("sw", 135), ("s", 180), ("se", 225), ("e", 270), ("ne", 315)):
        image, draw = canvas()
        outlined_polygon(draw, [(16, 4), (27, 17), (20, 17), (20, 27), (12, 27), (12, 17), (5, 17)], BLUE)
        save(f"scroll_{name}", image.rotate(angle, Image.BICUBIC))


if __name__ == "__main__":
    main()
