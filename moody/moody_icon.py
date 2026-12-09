#!/usr/bin/env python3
"""Makes moody_icon.png, the pack's picture for open-field's install page: the two discs of lines of the pack's own
page, one in blue and one in dark strokes on nothing, for the page's light mode (in its dark mode the page turns
the lightness round itself: the dark disc is white there, the blue one stays blue).

    python3 -I moody/moody_icon.py

300 by 240 pixels (5 to 4), with transparency, as open-field's docs/catalog.md asks of a picture. Drawn here from
strokes of our own, as the page's shapes are. Standard library only.
"""

import math
import os
import struct
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
WIDE, TALL = 300, 240
INK, BLUE = (0x16, 0x18, 0x1d), (0x2a, 0x8f, 0xe0)
LEFT, RIGHT = INK, BLUE                                         # the two discs' colours
MIDDLE_Y, REACH, APART = 120.0, 84.0, 44.0                      # the discs' height, their radius, each one's way from the middle
PITCH, STROKE, LEAN = 8.5, 2.3, 62.0                            # from line to line, a line's width, the lines' angle
SUB = 4


def disc(cx, cy, degrees, first):
    """How far inside the nearest line of a disc a point is: lines PITCH apart at an angle, the one nearest the
    middle `first` from it, each with round ends that touch the disc's edge."""
    a = math.radians(degrees)
    tx, ty = math.cos(a), -math.sin(a)                          # along a line
    nx, ny = -ty, tx                                            # across the lines
    reach = REACH - STROKE / 2

    def inside(x, y):
        u, v = (x - cx) * nx + (y - cy) * ny, (x - cx) * tx + (y - cy) * ty
        far = round((u - first) / PITCH) * PITCH + first
        if abs(far) >= reach:
            return -1.0
        half = math.sqrt(reach * reach - far * far)
        return STROKE / 2 - math.hypot(u - far, max(0.0, abs(v) - half))
    return inside


def picture(left=LEFT, right=RIGHT):
    """The picture's rows, as a PNG wants them: the left disc, and the right one over it."""
    parts = [(disc(WIDE / 2 - APART, MIDDLE_Y, LEAN, 0.0), left), (disc(WIDE / 2 + APART, MIDDLE_Y, -LEAN, PITCH / 2), right)]
    rows = []
    for py in range(TALL):
        row = bytearray(b"\0")
        for px in range(WIDE):
            red = green = blue = alpha = 0.0                     # colour times alpha, and alpha
            for inside, colour in parts:
                cover = 0.0
                for sy in range(SUB):
                    for sx in range(SUB):
                        cover += min(1.0, max(0.0, inside(px + (sx + 0.5) / SUB, py + (sy + 0.5) / SUB) * SUB + 0.5))
                cover /= SUB * SUB
                if cover:
                    red, green, blue = colour[0] * cover + red * (1 - cover), colour[1] * cover + green * (1 - cover), colour[2] * cover + blue * (1 - cover)
                    alpha = cover + alpha * (1 - cover)
            if alpha > 0:
                row += bytes((round(red / alpha), round(green / alpha), round(blue / alpha), round(255 * alpha)))
            else:
                row += b"\0\0\0\0"
        rows.append(bytes(row))
    return rows


def png(rows):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", WIDE, TALL, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b""))


def main():
    data = png(picture())
    path = os.path.join(HERE, "moody_icon.png")
    with open(path, "wb") as f:
        f.write(data)
    print("%s: %d by %d, %d bytes" % (os.path.basename(path), WIDE, TALL, len(data)))


if __name__ == "__main__":
    main()
