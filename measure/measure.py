#!/usr/bin/env python3
"""Measuring a tape effect, to set genloss by what a real machine does.

    python3 -I measure/measure.py probe                 writes listen/measure/genloss-probe.wav, the session to play
    python3 -I measure/measure.py read recording.wav    reads a recording of it into listen/measure/<its name>/
    python3 -I measure/measure.py ours                  plays the session through genloss itself and reads that

A reading is report.txt (the numbers), one take-NN.csv per take (pitch and loudness, a value a millisecond) and one
take-NN.png (the same, drawn: pitch in percent above, loudness in dB below, 1 kHz red and 5.5 kHz green, each
over the whole take and over the four seconds where most happens). The measuring is measure/tapemeter.cpp; `tapemeter self` checks it.
"""

import argparse
import pathlib
import struct
import subprocess
import sys
import wave
import zlib

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
OUT = ROOT / "listen" / "measure"
BUILD = ROOT / "out" / "build"

LEAD, EACH = 5.0, 80.0          # as in tapemeter.cpp: seconds before the first take, and from take to take
# genloss's own knobs for the thirteen takes: wow flutter saturate mix high low failure model hiss fails. The pedal's
# 9 o'clock, 12, 3 and most are genloss's 28, 70, 88 and 100 for wow and flutter; for failure 12 o'clock is 90 and the
# most 100. The last two takes are without drops (fails 2: snags alone) and without drops and snags (3). Since
# version 7 genloss's switches take the crinkles and the pops out too, which the pedal's do not: these two takes of
# ours are then cleaner than the pedal's, on purpose.
OURS = [(0, 0, 0, 100, 0, 100, 0, 0)] \
    + [(w, 0, 0, 100, 0, 100, 0, 0) for w in (28, 70, 88, 100)] \
    + [(0, f, 0, 100, 0, 100, 0, 0) for f in (28, 70, 88, 100)] \
    + [(0, 0, 0, 100, 0, 100, 90, 0), (0, 0, 0, 100, 0, 100, 100, 0),
       (0, 0, 0, 100, 0, 100, 100, 0, 0, 2), (0, 0, 0, 100, 0, 100, 100, 0, 0, 3)]


def build(name: str, source: pathlib.Path) -> pathlib.Path:
    BUILD.mkdir(parents=True, exist_ok=True)
    target = BUILD / name
    subprocess.run(["c++", "-std=c++11", "-O2", "-Wall", "-Werror", "-o", str(target), str(source)], check=True)
    return target


def probe() -> pathlib.Path:
    OUT.mkdir(parents=True, exist_ok=True)
    target = OUT / "genloss-probe.wav"
    subprocess.run([str(build("tapemeter", HERE / "tapemeter.cpp")), "probe", str(target)], check=True)
    return target


# ---- drawing, with nothing but the standard library

FONT = {
    "0": "111101101101111", "1": "010110010010111", "2": "111001111100111", "3": "111001111001111", "4": "101101111001001",
    "5": "111100111001111", "6": "111100111101111", "7": "111001010010010", "8": "111101111101111", "9": "111101111001111",
    "-": "000000111000000", "+": "000010111010000", ".": "000000000000010", "%": "101001010100101", "s": "000011110011110",
    "d": "001001111101111", "B": "110101110101110", " ": "000000000000000", ":": "000010000010000",
}


class Picture:
    def __init__(self, width: int, height: int):
        self.width, self.height = width, height
        self.rows = [bytearray(b"\xff" * (width * 3)) for _ in range(height)]

    def dot(self, x: int, y: int, colour=(0, 0, 0)):
        if 0 <= x < self.width and 0 <= y < self.height:
            self.rows[y][x * 3:x * 3 + 3] = bytes(colour)

    def upright(self, x: int, y0: int, y1: int, colour=(0, 0, 0)):
        for y in range(min(y0, y1), max(y0, y1) + 1):
            self.dot(x, y, colour)

    def level(self, y: int, x0: int, x1: int, colour=(0, 0, 0)):
        for x in range(x0, x1 + 1):
            self.dot(x, y, colour)

    def text(self, x: int, y: int, words: str, colour=(90, 90, 90), size: int = 2):
        for letter in words:
            bits = FONT.get(letter, FONT[" "])
            for i, bit in enumerate(bits):
                if bit == "1":
                    for dx in range(size):
                        for dy in range(size):
                            self.dot(x + (i % 3) * size + dx, y + (i // 3) * size + dy, colour)
            x += 4 * size

    def save(self, path: pathlib.Path):
        raw = b"".join(b"\x00" + bytes(row) for row in self.rows)

        def chunk(kind: bytes, data: bytes) -> bytes:
            return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)

        path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", self.width, self.height, 8, 2, 0, 0, 0))
                         + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def panel(picture: Picture, top: int, height: int, times, lines, unit: str, least=None, most=None):
    """One graph: `lines` is a list of (values, colour) over `times`."""
    left, right = 70, picture.width - 12
    wide = right - left
    low = min(min(v) for v, _ in lines) if least is None else least
    high = max(max(v) for v, _ in lines) if most is None else most
    if high - low < 1e-9:
        low, high = low - 1, high + 1
    pad = (high - low) * 0.05
    low, high = low - pad, high + pad
    t0, t1 = times[0], times[-1]

    def y_of(v: float) -> int:
        return top + height - 1 - int((min(max(v, low), high) - low) / (high - low) * (height - 1))

    picture.level(top, left, right, (200, 200, 200))
    picture.level(top + height - 1, left, right, (200, 200, 200))
    for part in range(5):
        value = low + (high - low) * part / 4
        y = y_of(value)
        picture.level(y, left, right, (228, 228, 228))
        picture.text(4, y - 5, f"{value:+.2f}{unit}"[:8])
    if low < 0 < high:
        picture.level(y_of(0.0), left, right, (150, 150, 150))
    for part in range(11):
        x = left + wide * part // 10
        picture.upright(x, top + height - 5, top + height - 1, (150, 150, 150))
        picture.text(x - 14, top + height + 3, f"{t0 + (t1 - t0) * part / 10:.1f}s")
    count = len(times)
    for values, colour in lines:
        last = None
        for x in range(wide + 1):
            a = int(x / (wide + 1) * count)
            b = max(a + 1, int((x + 1) / (wide + 1) * count))
            part = values[a:b]
            if not part:
                continue
            lo, hi = y_of(max(part)), y_of(min(part))
            if last is not None:                       # no holes between one column and the next
                lo, hi = min(lo, last), max(hi, last)
            picture.upright(left + x, lo, hi, colour)
            last = y_of(part[-1])


def draw(csv: pathlib.Path, png: pathlib.Path):
    import math
    rows = [line.split(",") for line in csv.read_text().splitlines()[1:]]
    if len(rows) < 2000:
        return
    rows = rows[500:-500]                                           # the ends are not the take
    times = [float(r[0]) for r in rows]
    pitch = [float(r[1]) for r in rows]
    loud = [20 * math.log10(max(float(r[2]), 1e-3)) for r in rows]
    loud2 = [20 * math.log10(max(float(r[4]), 1e-3)) for r in rows]
    rest = [float(r[5]) for r in rows]
    # the four seconds where most happens
    span = 4000
    far, deep = max(max(abs(x) for x in pitch), 1e-6), max(max(abs(x) for x in loud), 1e-6)
    strange = [abs(p) / far + abs(l) / deep for p, l in zip(pitch, loud)]
    sums = [0.0]
    for value in strange:
        sums.append(sums[-1] + value)
    best = max(range(0, len(strange) - span, 250), key=lambda i: sums[i + span] - sums[i], default=0)
    cut = slice(best, best + span)
    blue, red, green = (30, 90, 200), (200, 60, 40), (40, 150, 70)
    picture = Picture(1500, 1130)
    panel(picture, 24, 230, times, [(pitch, blue)], "%")
    panel(picture, 300, 230, times[cut], [(pitch[cut], blue)], "%")
    panel(picture, 574, 230, times, [(loud2, green), (loud, red)], "dB", least=max(min(min(loud), min(loud2)), -40.0))
    panel(picture, 850, 230, times[cut], [(loud2[cut], green), (loud[cut], red)], "dB", least=max(min(min(loud[cut]), min(loud2[cut])), -40.0))
    del rest
    picture.save(png)


def read(recording: pathlib.Path, name: str) -> pathlib.Path:
    target = OUT / name
    target.mkdir(parents=True, exist_ok=True)
    for old in list(target.glob("take-*.csv")) + list(target.glob("take-*.png")):
        old.unlink()
    source = recording
    if recording.suffix.lower() != ".wav":                          # the Mac turns anything it can play into a WAV
        source = target / "as-wav.wav"
        subprocess.run(["afconvert", "-f", "WAVE", "-d", "LEI24", str(recording), str(source)], check=True)
    subprocess.run([str(build("tapemeter", HERE / "tapemeter.cpp")), "read", str(source), str(target)], check=True)
    for csv in sorted(target.glob("take-*.csv")):
        draw(csv, csv.with_suffix(".png"))
    return target


def ours() -> pathlib.Path:
    """The session through genloss: each take through its own setting, the pieces put back in a row."""
    session = probe()
    host = build("genloss_host", ROOT / "tests" / "genloss_host.cpp")
    joined = OUT / "ours.wav"
    with wave.open(str(joined), "wb") as out:
        for take, knobs in enumerate(OURS):
            piece = OUT / "ours-piece.wav"
            subprocess.run([str(host), "run", str(session), str(piece)] + [str(k) for k in knobs], check=True, stdout=subprocess.DEVNULL)
            with wave.open(str(piece), "rb") as one:
                rate = one.getframerate()
                if take == 0:
                    out.setparams(one.getparams())
                    out.writeframes(one.readframes(int(LEAD * rate) - rate))        # the start, up to a second before take 1
                one.setpos(int((LEAD + take * EACH) * rate) - rate)
                out.writeframes(one.readframes(int(EACH * rate)))
            piece.unlink()
    target = read(joined, "ours")
    joined.unlink()                                                 # a quarter of a gigabyte nobody needs again
    return target


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("what", choices=["probe", "read", "ours"])
    parser.add_argument("recording", nargs="?", type=pathlib.Path)
    parser.add_argument("--name", help="the folder in listen/measure/ for a reading (default: the recording's name)")
    args = parser.parse_args()
    if args.what == "probe":
        print(probe())
    elif args.what == "ours":
        print(ours())
    else:
        if not args.recording or not args.recording.is_file():
            print("read needs a recording", file=sys.stderr)
            return 2
        print(read(args.recording, args.name or args.recording.stem))
    return 0


if __name__ == "__main__":
    sys.exit(main())
