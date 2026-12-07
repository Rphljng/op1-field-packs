#!/usr/bin/env python3
"""Makes genloss_icon.png, the pack's picture for open-field's install page: the porta of the pack's own page, in
dark strokes on nothing, for the page's light mode (in its dark mode the page turns the lightness round itself).

    python3 -I genloss/genloss_icon.py

300 by 240 pixels (5 to 4), with transparency, as open-field's docs/catalog.md asks of a picture. Drawn here from
strokes of our own, as the page's shapes are. Standard library only.
"""

import math
import os
import struct
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
WIDE, TALL, SCALE, STROKE = 300, 240, 1.3, 2.0
MIDDLE = (240.0, 105.0)                                         # the porta's middle on the page

INK, WINDOW, BLUE, OCHRE, RED, DIM = (0x16, 0x18, 0x1d), (0x3f, 0x9f, 0xc4), (0x2a, 0x8f, 0xe0), (0xd4, 0x8a, 0x14), (0xf2, 0x3a, 0x1c), (0xa3, 0xa7, 0xb3)


def line(x0, y0, x1, y1):
    def inside(x, y):
        dx, dy = x1 - x0, y1 - y0
        along = max(0.0, min(1.0, ((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy)))
        return STROKE / 2 - math.hypot(x - x0 - along * dx, y - y0 - along * dy)
    return inside


def ring(cx, cy, r):
    return lambda x, y: STROKE / 2 - abs(math.hypot(x - cx, y - cy) - r)


def box_far(x, y, left, top, wide, tall, k):
    """How far outside a box with round corners of radius k a point is (less than 0: inside)."""
    qx, qy = abs(x - left - wide / 2) - (wide / 2 - k), abs(y - top - tall / 2) - (tall / 2 - k)
    return math.hypot(max(qx, 0.0), max(qy, 0.0)) + min(max(qx, qy), 0.0) - k


def round_box(left, top, wide, tall, k):
    return lambda x, y: STROKE / 2 - abs(box_far(x, y, left, top, wide, tall, k))


def filled(left, top, wide, tall):
    return lambda x, y: -box_far(x, y, left, top, wide, tall, 0.0)


def reel(cx, cy, turn, colour):
    parts = [(ring(cx, cy, 12), colour), (ring(cx, cy, 3), colour)]
    for i in range(3):
        a = turn + i * 2 * math.pi / 3
        parts.append((line(cx + 5 * math.cos(a), cy + 5 * math.sin(a), cx + 9 * math.cos(a), cy + 9 * math.sin(a)), colour))
    return parts


def porta():
    """The porta as the page draws it at rest: its box, the window with the tape around two reels, four faders, five
    keys and the bar of mix, full."""
    parts = [(round_box(140, 46, 200, 118, 8), INK), (round_box(152, 58, 88, 58, 5), WINDOW),
             (line(176, 74, 216, 74), INK), (line(176, 98, 216, 98), INK)]
    parts += reel(176, 86, 0.5, BLUE) + reel(216, 86, 1.2, OCHRE)
    for i, cap in enumerate((98, 84, 104, 92)):
        x = 262 + i * 18
        parts += [(line(x, 62, x, 118), DIM), (filled(x - 5, cap, 10, 6), INK)]
    parts += [(round_box(154 + i * 17, 126, 12, 10, 2), INK) for i in range(5)]
    parts += [(filled(152, 146, 176, 6), RED), (round_box(150, 144, 180, 10, 3), INK)]
    return parts


SUB = 3


def main():
    parts = porta()
    rows = []
    for py in range(TALL):
        row = bytearray(b"\0")
        for px in range(WIDE):
            red = green = blue = alpha = 0.0                     # colour times alpha, and alpha
            for inside, colour in parts:
                cover = 0.0
                for sy in range(SUB):
                    for sx in range(SUB):
                        x = (px + (sx + 0.5) / SUB - WIDE / 2) / SCALE + MIDDLE[0]
                        y = (py + (sy + 0.5) / SUB - TALL / 2) / SCALE + MIDDLE[1]
                        cover += min(1.0, max(0.0, inside(x, y) * SCALE * SUB + 0.5))
                cover /= SUB * SUB
                if cover:
                    red, green, blue = colour[0] * cover + red * (1 - cover), colour[1] * cover + green * (1 - cover), colour[2] * cover + blue * (1 - cover)
                    alpha = cover + alpha * (1 - cover)
            if alpha > 0:
                row += bytes((round(red / alpha), round(green / alpha), round(blue / alpha), round(255 * alpha)))
            else:
                row += b"\0\0\0\0"
        rows.append(bytes(row))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    data = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", WIDE, TALL, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b""))
    path = os.path.join(HERE, "genloss_icon.png")
    with open(path, "wb") as f:
        f.write(data)
    print("%s: %d by %d, %d bytes" % (os.path.basename(path), WIDE, TALL, len(data)))


if __name__ == "__main__":
    main()
