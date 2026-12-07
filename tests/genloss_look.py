#!/usr/bin/env python3
"""Makes pictures of genloss's page on a computer, with the pack's own painting.

    python3 -I tests/genloss_look.py

The pictures go to listen/genloss-page/ beside this repository's packs: one of each machine as it stands when picked,
and some with failure, hiss, shift held and the effect switched off; and sheet.png, all of them on one sheet. Each is
the unit's 480 by 224 pixels, shown twice the size. What a computer cannot say: how the unit's display shows the
colours, and how long the unit takes to paint a frame. Standard library only.
"""

import pathlib
import struct
import subprocess
import sys
import zlib

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
WIDE, TALL = 480, 224

# name: picture, wow, flutter, saturate, mix, high, low, failure, hiss, fails, shift, off, drop, snag, frames
LOOKS = [
    ("01-vhs", (0, 25, 20, 35, 100, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40)),
    ("02-vhs-3", (1, 25, 20, 35, 100, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40)),
    ("03-porta", (2, 25, 20, 35, 100, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40)),
    ("04-cam", (3, 25, 20, 35, 100, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40)),
    ("05-dict", (4, 25, 20, 35, 100, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40)),
    ("06-toy", (5, 25, 20, 35, 100, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40)),
    ("07-cassette", (6, 25, 20, 35, 100, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40)),
    ("08-reel", (7, 25, 20, 35, 100, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40)),
    ("09-porta-numbers", (2, 47, 68, 90, 23, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40)),
    ("10-porta-shift-failure-28", (2, 25, 20, 35, 100, 10, 86, 28, 30, 1, 1, 0, 0, 0, 40)),
    ("11-cam-failure-60", (3, 60, 50, 70, 60, 0, 100, 60, 20, 0, 0, 0, 0, 0, 40)),
    ("12-cassette-failure-28", (6, 40, 30, 80, 50, 0, 100, 28, 0, 0, 0, 0, 0, 0, 40)),
    ("13-cassette-failure-90", (6, 40, 30, 80, 50, 0, 100, 90, 0, 0, 0, 0, 0, 0, 40)),
    ("14-vhs-3-failure-70", (1, 40, 30, 60, 100, 0, 100, 70, 40, 2, 0, 0, 0, 0, 40)),
    ("15-reel-failure-28", (7, 25, 20, 35, 100, 0, 100, 28, 0, 0, 0, 0, 0, 0, 40)),
    ("16-reel-failure-100", (7, 100, 100, 100, 100, 0, 100, 100, 0, 0, 0, 0, 0, 1, 40)),
    ("17-porta-failure-100", (2, 25, 20, 35, 100, 0, 100, 100, 0, 0, 0, 0, 0, 0, 40)),
    ("18-dict-failure-50", (4, 25, 20, 35, 100, 0, 100, 50, 0, 0, 0, 0, 0, 0, 40)),
    ("19-toy-in-a-drop", (5, 25, 20, 100, 0, 0, 100, 50, 0, 0, 0, 0, 1, 0, 40)),
    ("20-dict-off", (4, 25, 20, 35, 100, 0, 100, 30, 30, 0, 0, 1, 0, 0, 40)),
]


def png(path, wide, tall, rgb):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    rows = b"".join(b"\0" + rgb[y * wide * 3:(y + 1) * wide * 3] for y in range(tall))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", wide, tall, 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def twice(rgb):
    out = bytearray()
    for y in range(TALL):
        row = bytearray()
        for x in range(WIDE):
            row += rgb[(y * WIDE + x) * 3:(y * WIDE + x) * 3 + 3] * 2
        out += row * 2
    return bytes(out)


def main():
    out = ROOT / "listen" / "genloss-page"
    work = out / ".work"
    work.mkdir(parents=True, exist_ok=True)
    look = work / "genloss_look"
    subprocess.run(["c++", "-std=c++11", "-O2", "-Wall", "-Werror", "-o", str(look), str(HERE / "genloss_look.cpp")], check=True)
    pictures = []
    for name, numbers in LOOKS:
        raw = work / "frame.rgb"
        said = subprocess.run([str(look), str(raw)] + [str(n) for n in numbers], check=True, capture_output=True, text=True).stdout.strip()
        rgb = raw.read_bytes()
        pictures.append(rgb)
        png(out / (name + ".png"), 2 * WIDE, 2 * TALL, twice(rgb))
        print("%s.png: %s" % (name, said))
    across, gap = 2, 8                                        # the sheet: two across, the unit's own size
    down = (len(pictures) + across - 1) // across
    sheet_wide, sheet_tall = across * WIDE + (across + 1) * gap, down * TALL + (down + 1) * gap
    sheet = bytearray(b"\x30\x30\x30" * (sheet_wide * sheet_tall))
    for i, rgb in enumerate(pictures):
        left, top = gap + (i % across) * (WIDE + gap), gap + (i // across) * (TALL + gap)
        for y in range(TALL):
            at = ((top + y) * sheet_wide + left) * 3
            sheet[at:at + WIDE * 3] = rgb[y * WIDE * 3:(y + 1) * WIDE * 3]
    png(out / "sheet.png", sheet_wide, sheet_tall, bytes(sheet))
    print("in %s" % out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
