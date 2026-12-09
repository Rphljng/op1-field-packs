#!/usr/bin/env python3
"""Makes moody_art.h, the shapes of moody's page as cover for op1f_paint_mask: digits, letters, a large K, a dot, the
gauge's ticks, and tables of numbers the page needs.

    python3 -I moody/moody_art.py

Every shape is drawn here from strokes of our own (lines and arcs, below), the same strokes as genloss's page has;
nothing is taken from the unit. A stroke is laid over a grid of pixels and each pixel is told how much of it the
stroke covers, 0 to 255, so that the unit paints round shapes with soft edges. moody_art.h is a made file: change the
shapes here and run this again. Standard library only.
"""

import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))

# A path: M x y (move), L x y (line), A cx cy r a0 a1 ccw (arc; angles in half turns, clockwise on a screen whose y
# grows downwards unless ccw), E cx cy rx ry a0 a1 ccw (the same of an ellipse), Z (back to the path's start).

# The digits, on a grid 30 wide and 40 tall, for a stroke of 2.
DIGITS = [
    ['M', 0, 15, 'A', 15, 15, 15, 1, 2, 0, 'L', 30, 25, 'A', 15, 25, 15, 0, 1, 0, 'Z'],
    ['M', 2, 0, 'L', 2, 40],
    ['M', 1.21, 9.33, 'E', 15, 13.5, 14.5, 13.5, 1.1, 2.2, 0, 'L', 0, 40, 'L', 30, 40],
    ['M', 1.64, 6.91, 'E', 14, 10, 13, 10, 1.1, 2.5, 0, 'E', 14, 30, 15, 10, 1.5, 2.9, 0],
    ['M', 22, 40, 'L', 22, 0, 'L', 0, 29, 'L', 30, 29],
    ['M', 27, 0, 'L', 5, 0, 'L', 4, 18, 'E', 14.5, 27, 14.5, 13, 1.242, 2.85, 0],
    ['M', 20, 0, 'L', .9, 22.55, 'E', 15, 27, 15, 13, 1.111, 3.111, 0],
    ['M', 0, 0, 'L', 30, 0, 'L', 11, 40],
    ['M', 27.5, 9.75, 'E', 15, 9.75, 12.5, 9.75, 0, 2, 0, 'M', 30, 29.75, 'E', 15, 29.75, 15, 10.25, 0, 2, 0],
    ['M', 29.1, 17.45, 'E', 15, 13, 15, 13, .111, 2.111, 0, 'L', 10, 40],
    ['M', 0, 40, 'L', 15, 0],                              # the stroke between the two numbers of a part of a bar
]
DIGIT_WIDE, DIGIT_TALL, DIGIT_STROKE = 32, 42, 2.0

# The letters of the headings, capitals on a grid 10 tall; each with its width.
LETTERS = {
    'A': [7, 'M', 0, 10, 'L', 3.5, 0, 'L', 7, 10, 'M', 1.3, 6.5, 'L', 5.7, 6.5],
    'B': [6.8, 'M', 0, 10, 'L', 0, 0, 'L', 3.8, 0, 'A', 3.8, 2.4, 2.4, 1.5, 2.5, 0, 'L', 0, 4.8, 'M', 3.8, 4.8, 'L', 4.2, 4.8, 'A', 4.2, 7.4, 2.6, 1.5, 2.5, 0, 'L', 0, 10],
    'C': [7, 'M', 6.5, 1.7, 'A', 3.5, 3.5, 3.5, 1.83, 1, 1, 'L', 0, 6.5, 'A', 3.5, 6.5, 3.5, 1, .17, 1],
    'D': [7, 'M', 0, 10, 'L', 0, 0, 'L', 2.5, 0, 'A', 2.5, 4.5, 4.5, 1.5, 2, 0, 'L', 7, 5.5, 'A', 2.5, 5.5, 4.5, 0, .5, 0, 'L', 0, 10],
    'E': [6.5, 'M', 6.5, 0, 'L', 0, 0, 'L', 0, 10, 'L', 6.5, 10, 'M', 0, 5, 'L', 5.5, 5],
    'G': [7, 'M', 6.5, 1.7, 'A', 3.5, 3.5, 3.5, 1.83, 1, 1, 'L', 0, 6.5, 'A', 3.5, 6.5, 3.5, 1, 0, 1, 'L', 7, 5.5, 'L', 4, 5.5],
    'H': [7, 'M', 0, 0, 'L', 0, 10, 'M', 7, 0, 'L', 7, 10, 'M', 0, 5, 'L', 7, 5],
    'I': [1, 'M', .5, 0, 'L', .5, 10],
    'K': [7, 'M', 0, 0, 'L', 0, 10, 'M', 7, 0, 'L', 0, 6, 'M', 2.5, 4, 'L', 7, 10],
    'L': [6, 'M', 0, 0, 'L', 0, 10, 'L', 6, 10],
    'M': [8, 'M', 0, 10, 'L', 0, 0, 'L', 4, 6, 'L', 8, 0, 'L', 8, 10],
    'N': [7, 'M', 0, 10, 'L', 0, 0, 'L', 7, 10, 'L', 7, 0],
    'O': [7, 'M', 0, 3.5, 'A', 3.5, 3.5, 3.5, 1, 2, 0, 'L', 7, 6.5, 'A', 3.5, 6.5, 3.5, 0, 1, 0, 'Z'],
    'P': [6.75, 'M', 0, 10, 'L', 0, 0, 'L', 4, 0, 'A', 4, 2.75, 2.75, 1.5, 2.5, 0, 'L', 0, 5.5],
    'R': [6.75, 'M', 0, 10, 'L', 0, 0, 'L', 4, 0, 'A', 4, 2.75, 2.75, 1.5, 2.5, 0, 'L', 0, 5.5, 'M', 3.5, 5.5, 'L', 6.75, 10],
    'S': [6.4, 'M', 5.9, 1.4, 'A', 3.2, 2.7, 2.7, 1.83, .5, 1, 'A', 3.2, 7.7, 2.3, 1.5, 2.85, 0],
    'T': [7, 'M', 0, 0, 'L', 7, 0, 'M', 3.5, 0, 'L', 3.5, 10],
    'U': [7, 'M', 0, 0, 'L', 0, 6.5, 'A', 3.5, 6.5, 3.5, 1, 0, 1, 'L', 7, 0],
    'V': [7, 'M', 0, 0, 'L', 3.5, 10, 'L', 7, 0],
    'X': [7, 'M', 0, 0, 'L', 7, 10, 'M', 7, 0, 'L', 0, 10],
    'Y': [7, 'M', 0, 0, 'L', 3.5, 5, 'L', 7, 0, 'M', 3.5, 5, 'L', 3.5, 10],
}
LETTER_SCALE, LETTER_STROKE, LETTER_GAP, LETTER_SPACE = 1.15, 1.8, 3, 7
LETTER_WIDE, LETTER_TALL, LETTER_PHASES = 13, 14, 2          # a letter is drawn twice: at a whole pixel and half a pixel on

# The K behind the clock's number: the letter twice the size, for a stroke of 2.
BIG_SCALE, BIG_STROKE, BIG_WIDE, BIG_TALL = 2.0, 2.0, 16, 22
# A dot: the gauge's hub, and the mark beside the name while the loop is added to.
DOT_RADIUS, DOT_SIDE = 3.45, 10
# The gauge: eleven ticks on an arc over the top, 80 degrees to either side of 12 o'clock, from TICK_FROM to TICK_TO
# pixels from its hub, the one in the middle longer (TICK_MID_FROM to TICK_MID_TO); a hand HAND long.
TICKS, TICK_REACH, TICK_FROM, TICK_TO, HAND = 11, 80.0, 22.5, 28.0, 19
TICK_MID_FROM, TICK_MID_TO = 21.0, 33.0

SINES, SINE_MOST = 256, 16384


def sweep(a0, a1, ccw):
    """The angle an arc turns through, by the rule of a browser's canvas."""
    full = 2 * math.pi
    if not ccw:
        return full if a1 - a0 >= full else (a1 - a0) % full
    return -full if a0 - a1 >= full else -((a0 - a1) % full)


def lines_of(path):
    """A path's strokes as straight pieces: a list of ((x0, y0), (x1, y1))."""
    pieces, at, start, i = [], None, None, 0

    def to(point):
        nonlocal at, start
        if at is not None and math.hypot(point[0] - at[0], point[1] - at[1]) > 1e-6:
            pieces.append((at, point))
        if at is None:
            start = point
        at = point

    while i < len(path):
        kind = path[i]
        if kind == 'M':
            at, start = None, None
            to((path[i + 1], path[i + 2]))
            i += 3
        elif kind == 'L':
            to((path[i + 1], path[i + 2]))
            i += 3
        elif kind in 'AE':
            if kind == 'A':
                cx, cy, rx, a0, a1, ccw = path[i + 1:i + 7]
                ry = rx
                i += 7
            else:
                cx, cy, rx, ry, a0, a1, ccw = path[i + 1:i + 8]
                i += 8
            a0, a1 = a0 * math.pi, a1 * math.pi
            turn = sweep(a0, a1, ccw)
            steps = max(8, int(abs(turn) * max(rx, ry) * 2))
            for k in range(steps + 1):
                a = a0 + turn * k / steps
                to((cx + rx * math.cos(a), cy + ry * math.sin(a)))
        else:                                                   # Z
            to(start)
            i += 1
    return pieces


def distance(px, py, piece):
    (x0, y0), (x1, y1) = piece
    dx, dy = x1 - x0, y1 - y0
    along = ((px - x0) * dx + (py - y0) * dy) / (dx * dx + dy * dy)
    along = 0.0 if along < 0 else 1.0 if along > 1 else along
    return math.hypot(px - x0 - along * dx, py - y0 - along * dy)


SUB = 3                                                         # each pixel is asked at 3 x 3 points


def cover(wide, tall, inside):
    """A block of cover: `inside(x, y)` says how far inside the shape a point is, in pixels (less than 0: outside)."""
    out = bytearray()
    for y in range(tall):
        for x in range(wide):
            deep = inside(x + 0.5, y + 0.5)
            if deep < -1.0:
                out.append(0)
                continue
            if deep > 1.0:
                out.append(255)
                continue
            total = 0.0
            for sy in range(SUB):
                for sx in range(SUB):
                    d = inside(x + (sx + 0.5) / SUB, y + (sy + 0.5) / SUB)
                    total += min(1.0, max(0.0, d * SUB + 0.5))
            out.append(int(round(255 * total / (SUB * SUB))))
    return bytes(out)


def stroked(path, scale, shift, stroke, wide, tall):
    """A path's cover: scaled, moved `shift` pixels to the right, the block's corner one pixel left of and above the path's."""
    pieces = [((a[0] * scale + shift + 1, a[1] * scale + 1), (b[0] * scale + shift + 1, b[1] * scale + 1)) for a, b in lines_of(path)]
    return cover(wide, tall, lambda x, y: stroke / 2 - min(distance(x, y, p) for p in pieces))


def table(name, kind, values, per_line=24):
    rows = []
    for i in range(0, len(values), per_line):
        rows.append("    " + ",".join(str(v) for v in values[i:i + per_line]) + ",")
    return "static const %s %s[%d] = {\n%s\n};\n" % (kind, name, len(values), "\n".join(rows))


def main():
    out = ["// moody_art.h: the shapes of moody's page as cover for op1f_paint_mask, and its tables. A made file (moody_art.py): not\n"
           "// to be edited by hand. Every shape is drawn from strokes of the pack's own; nothing here is the unit's.\n"]

    out.append("// The digits 0 to 9 and a stroke for parts of a bar: each a block %d wide and %d tall, its corner one pixel left of and above the digit's own, which\n"
               "// is 30 wide and 40 tall; the 1 is a stroke at 2.\n" % (DIGIT_WIDE, DIGIT_TALL))
    out.append("enum { ART_DIGIT_WIDE = %d, ART_DIGIT_TALL = %d };\n" % (DIGIT_WIDE, DIGIT_TALL))
    digits = b"".join(stroked(d, 1.0, 0.0, DIGIT_STROKE, DIGIT_WIDE, DIGIT_TALL) for d in DIGITS)
    out.append(table("ART_DIGITS", "unsigned char", digits))

    names = "".join(sorted(LETTERS))
    out.append("// The letters, in this order, each twice: at a whole pixel and half a pixel to the right. A block is %d wide and\n"
               "// %d tall, its corner one pixel left of and above the letter's own. ART_ADVANCE: from one letter to the next, 256ths\n"
               "// of a pixel; ART_GAP of it is the space between two letters, ART_SPACE a space.\n" % (LETTER_WIDE, LETTER_TALL))
    out.append("enum { ART_LETTER_WIDE = %d, ART_LETTER_TALL = %d, ART_LETTERS = %d, ART_GAP = %d, ART_SPACE = %d };\n"
               % (LETTER_WIDE, LETTER_TALL, len(names), round(LETTER_GAP * LETTER_SCALE * 256), round(LETTER_SPACE * LETTER_SCALE * 256)))
    out.append('static const char ART_LETTER_NAMES[ART_LETTERS + 1] = "%s";\n' % names)
    out.append(table("ART_ADVANCE", "unsigned short", [round((LETTERS[c][0] + LETTER_GAP) * LETTER_SCALE * 256) for c in names]))
    letters = b"".join(stroked(LETTERS[c][1:], LETTER_SCALE, phase / LETTER_PHASES, LETTER_STROKE, LETTER_WIDE, LETTER_TALL)
                       for c in names for phase in range(LETTER_PHASES))
    out.append(table("ART_LETTER_COVER", "unsigned char", letters))

    out.append("// The large K: a block %d wide and %d tall, its corner one pixel left of and above the letter's own, which is 14\n"
               "// wide and 20 tall.\n" % (BIG_WIDE, BIG_TALL))
    out.append("enum { ART_BIG_WIDE = %d, ART_BIG_TALL = %d };\n" % (BIG_WIDE, BIG_TALL))
    big = stroked(LETTERS['K'][1:], BIG_SCALE, 0.0, BIG_STROKE, BIG_WIDE, BIG_TALL)
    out.append(table("ART_BIG_K", "unsigned char", big))

    out.append("// The dot: a block of %d a side, the dot's middle at the block's middle.\n" % DOT_SIDE)
    out.append("enum { ART_DOT_SIDE = %d };\n" % DOT_SIDE)
    dot = cover(DOT_SIDE, DOT_SIDE, lambda x, y: DOT_RADIUS - math.hypot(x - DOT_SIDE / 2, y - DOT_SIDE / 2))
    out.append(table("ART_DOT", "unsigned char", dot))

    out.append("// The gauge's ticks: each from (x0, y0) to (x1, y1), 256ths of a pixel from its hub. Its hand is ART_HAND pixels\n"
               "// long and goes from ART_HAND_FIRST (an angle, 65536 to a turn, 0 at 12 o'clock and on to the right) over\n"
               "// ART_HAND_REACH. The tick in the middle is the longer one.\n")
    ticks = []
    for i in range(TICKS):
        w = math.radians(-TICK_REACH + 2 * TICK_REACH * i / (TICKS - 1))
        near, far = (TICK_MID_FROM, TICK_MID_TO) if i == TICKS // 2 else (TICK_FROM, TICK_TO)
        ticks += [round(near * math.sin(w) * 256), round(-near * math.cos(w) * 256), round(far * math.sin(w) * 256), round(-far * math.cos(w) * 256)]
    out.append("enum { ART_TICKS = %d, ART_HAND = %d, ART_HAND_FIRST = %d, ART_HAND_REACH = %d };\n"
               % (TICKS, HAND, round(-TICK_REACH / 360 * 65536), round(2 * TICK_REACH / 360 * 65536)))
    out.append(table("ART_TICK", "short", ticks, 4))

    out.append("// How close the lines of a disc lie at each of the clock's eleven steps: 65536ths of a pixel from one to the next.\n")
    out.append(table("ART_PITCH", "int", [round(p * 65536) for p in (14, 12.5, 11, 9.5, 8.5, 7.5, 6.5, 5.8, 5, 4.5, 4)], 11))
    out.append("// Stretched, how much the clock's step widens the grains' lines: 256 for 1.\n")
    out.append(table("ART_CLOCK_WIDENS", "short", [round((1.15 - 0.03 * c) * 256) for c in range(11)], 11))
    out.append("// The stretch's speed as a share of the loop's own, by the knob's step away from 0 (0 to 50): (step / 50) to the\n"
               "// power of 1.3, 65535 for 1.\n")
    out.append(table("ART_SHARE", "unsigned short", [min(65535, round(65536 * (a / 50) ** 1.3)) for a in range(51)], 17))

    out.append("// A turn's sines at %d places, %d for 1.\n" % (SINES, SINE_MOST))
    out.append(table("ART_SINE", "short", [round(SINE_MOST * math.sin(2 * math.pi * i / SINES)) for i in range(SINES)], 16))

    path = os.path.join(HERE, "moody_art.h")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out))
    print("%s: digits %d, letters %d (%s), the K %d, the dot %d bytes" % (os.path.basename(path), len(digits), len(letters), names, len(big), len(dot)))


if __name__ == "__main__":
    main()
