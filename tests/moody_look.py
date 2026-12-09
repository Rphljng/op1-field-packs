#!/usr/bin/env python3
"""Makes pictures of moody's page on a computer, with the pack's own painting.

    python3 -I tests/moody_look.py

The pictures go to listen/moody-page/ beside this repository's packs: the three ways of playing, listening, adding,
off, and the knobs at different places; and sheet.png, all of them on one sheet. Each is the unit's 480 by 224
pixels, shown twice the size. What a computer cannot say: how the unit's display shows the colours, and how long the
unit takes to paint a frame. Standard library only.
"""

import pathlib
import struct
import subprocess
import sys
import zlib

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
WIDE, TALL = 480, 224
TAPE, STRETCH, BURST, MASK = 0, 1, 2, 3
OFF, LISTENS, PLAYS = 0, 1, 2


def look(way, does, adds=0, mix=50, clock=8, length=100, speed=5, grain=50, amount=50, pace=50, sense=0, sounds=5, stir=0, stirs=0,
         place=0, step=6, since=1, depth=76, dirt=0, smear=0, shift=0, mask=0, sync=0, division=11, note=3, gnote=4, frames=40):
    return (way, does, adds, mix, clock, length, speed, grain, amount, pace, sense, sounds, stir, stirs, place, step, since,
            depth, dirt, smear, shift, mask, sync, division, note, gnote, frames)


LOOKS = [
    ("01-tape", look(TAPE, PLAYS)),
    ("02-tape-mix-0", look(TAPE, PLAYS, mix=0)),
    ("03-tape-mix-80", look(TAPE, PLAYS, mix=80)),
    ("04-tape-mix-100", look(TAPE, PLAYS, mix=100)),
    ("05-tape-length-40-back", look(TAPE, PLAYS, length=40, speed=1)),
    ("06-tape-length-0-clock-2k", look(TAPE, PLAYS, length=0, clock=0, speed=7)),
    ("07-tape-shift", look(TAPE, PLAYS, place=37, clock=10, shift=1, dirt=24, smear=60)),
    ("08-tape-adding", look(TAPE, PLAYS, adds=1, mix=30)),
    ("09-listening", look(TAPE, LISTENS)),
    ("10-off", look(TAPE, OFF)),
    ("11-stretch", look(STRETCH, PLAYS)),
    ("12-stretch-grain-0", look(STRETCH, PLAYS, grain=0, amount=20)),
    ("13-stretch-grain-100-back", look(STRETCH, PLAYS, grain=100, amount=-35, mix=70)),
    ("14-stretch-from-tape", look(STRETCH, PLAYS, frames=4)),
    ("15-stretch-adding", look(STRETCH, PLAYS, adds=1, grain=70, amount=0)),
    ("16-stretch-listening", look(STRETCH, LISTENS, clock=3)),
    ("17-burst-step", look(BURST, PLAYS, since=1)),
    ("18-burst-between", look(BURST, PLAYS, since=5, pace=20, sense=40)),
    ("19-burst-stirred-down", look(BURST, PLAYS, stir=1, stirs=1, sense=60, since=1, sounds=8)),
    ("20-burst-stirred-up", look(BURST, PLAYS, stir=4, stirs=1, sense=60, since=2, sounds=3, mix=70)),
    ("21-burst-one-sound", look(BURST, PLAYS, sounds=1, since=1, pace=100)),
    ("22-burst-adding", look(BURST, PLAYS, adds=1, since=1, clock=5)),
    ("23-mask", look(MASK, PLAYS, sense=60, depth=80)),
    ("24-mask-broken", look(MASK, PLAYS, sense=60, depth=80, mask=256, length=70)),
    ("25-mask-half-broken-shift", look(MASK, PLAYS, sense=60, mask=120, shift=1, place=12, dirt=100, smear=8)),
    ("26-mask-variance-middle", look(MASK, PLAYS, sense=60, depth=50)),
    ("27-mask-variance-crushed", look(MASK, PLAYS, sense=60, depth=14, mask=256)),
    ("30-mask-variance-70-bent", look(MASK, PLAYS, sense=60, depth=70)),
    ("31-mask-variance-100-bent-broken", look(MASK, PLAYS, sense=60, depth=100, mask=256, clock=3)),
    ("32-mask-variance-30-crushed", look(MASK, PLAYS, sense=60, depth=30, clock=3)),
    ("33-mask-shift", look(MASK, PLAYS, sense=60, depth=70, shift=1, dirt=40, smear=80)),
    ("34-sync-tape-1-bar", look(TAPE, PLAYS, sync=1, division=11)),
    ("35-sync-tape-1-16", look(TAPE, PLAYS, sync=1, division=2, length=25)),
    ("36-sync-tape-2-3", look(TAPE, PLAYS, sync=1, division=9, length=82, clock=5)),
    ("41-sync-a-bar-at-half-speed-lasts-two", look(TAPE, PLAYS, sync=1, division=11, speed=4, clock=8)),
    ("42-sync-a-bar-back-at-four-times-lasts-a-quarter", look(TAPE, PLAYS, sync=1, division=11, speed=0)),
    ("43-sync-two-bars-clock-16k", look(TAPE, PLAYS, sync=1, division=12, clock=6)),
    ("44-sync-a-32nd-at-four-times", look(TAPE, PLAYS, sync=1, division=0, speed=7, length=18)),
    ("45-sync-three-quarters-at-half-speed", look(TAPE, PLAYS, sync=1, division=10, speed=4, length=87)),
    ("37-sync-burst-1-8", look(BURST, PLAYS, sync=1, note=3, sense=30)),
    ("38-sync-stretch-1-12", look(STRETCH, PLAYS, sync=1, gnote=3, grain=43, amount=20)),
    ("39-sync-mask", look(MASK, PLAYS, sync=1, sense=60, depth=70)),
    ("40-sync-shift", look(TAPE, PLAYS, sync=1, shift=1, dirt=20, smear=60, place=50)),
    ("28-stretch-standing", look(STRETCH, PLAYS, amount=0, grain=60)),
    ("29-stretch-one-off-standing", look(STRETCH, PLAYS, amount=2, grain=60)),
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
    out = ROOT / "listen" / "moody-page"
    work = out / ".work"
    work.mkdir(parents=True, exist_ok=True)
    built = work / "moody_look"
    subprocess.run(["c++", "-std=c++11", "-O2", "-Wall", "-Werror", "-o", str(built), str(HERE / "moody_look.cpp")], check=True)
    pictures = []
    for name, numbers in LOOKS:
        raw = work / "frame.rgb"
        said = subprocess.run([str(built), str(raw)] + [str(n) for n in numbers], check=True, capture_output=True, text=True).stdout.strip()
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
