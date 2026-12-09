#!/usr/bin/env python3
"""Makes sound files to hear moody's looper on a computer, with the pack's own sound code.

    python3 -I tests/moody_listen.py

Each file is a small piece played into the looper, with the knob pressed and the knobs turned at the times its
name says; what is heard is what the unit would play (the sound as it came and the loop; at mix 50, a half of each, unless said).
The files go to listen/moody/ beside this repository's packs, numbered in the order worth hearing them. What a
computer cannot say: what the stage costs on the unit, and how the keys feel. Standard library only.
"""

import math
import pathlib
import struct
import subprocess
import sys
import wave

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
RATE = 44100

C4, D4, E4, G4, A4, B4, C5, E5 = 261.63, 293.66, 329.63, 392.0, 440.0, 493.88, 523.25, 659.26
C3, G2, A2, F2 = 130.81, 98.0, 110.0, 87.31

# A phrase of two seconds, and a low one of two seconds: (start in seconds, pitch, length)
PHRASE = [(i * 0.25, hz, 0.24) for i, hz in enumerate((C4, E4, G4, B4, C5, B4, G4, E4))]
LOW = [(0.0, C3, 0.9), (1.0, G2, 0.45), (1.5, A2, 0.45)]
HIGH = [(0.0, E5, 0.4), (0.5, C5, 0.4), (1.0, A4, 0.4), (1.5, G4, 0.4)]
# Two seconds that are not even, the notes of different loudness (a fourth value): for the bursts. In eighths of
# the two seconds: notes in the first, second, fourth, fifth and seventh (two there), none in the others.
RAGGED = [(0.08, C4, 0.2, 1.0), (0.40, G4, 0.12, 0.45), (0.80, E5, 0.1, 0.85), (1.04, C3, 0.3, 0.7), (1.52, B4, 0.08, 0.3), (1.64, C5, 0.2, 0.8)]


def clicks(seconds, bpm=120.0):
    """A short high tone on every beat."""
    beat = 60.0 / bpm
    return [(i * beat, 2093.0, 0.015, 0.35) for i in range(int(seconds / beat))]


def notes(phrase, at):
    return [(at + note[0],) + tuple(note[1:]) for note in phrase]


# name, seconds, the notes played, the events (milliseconds:what)
PIECES = [
    ("01-loop-of-two-seconds-clock-32k", 9,
     notes(PHRASE, 0), ["2000:tap"]),
    ("02-loop-of-one-second-clock-64k", 6,
     notes(PHRASE, 0), ["0:clock=10", "2000:tap"]),
    ("03-loop-of-four-seconds-clock-16k", 13,
     notes(PHRASE, 0) + notes(PHRASE, 2), ["0:clock=6", "4000:tap"]),
    ("04-loop-of-eight-seconds-clock-8k", 25,
     notes(PHRASE, 0) + notes(PHRASE, 2) + notes(PHRASE, 4) + notes(PHRASE, 6), ["0:clock=4", "8000:tap"]),
    ("05-made-at-32k-then-the-clock-down-step-by-step-to-2k", 44,
     notes(PHRASE, 0),
     ["2000:tap", "6000:clock=7", "9000:clock=6", "13000:clock=5", "18000:clock=4", "24000:clock=3", "30000:clock=2", "36000:clock=0"]),
    ("06-made-at-8k-then-the-clock-up-step-by-step-to-64k", 30,
     notes(PHRASE, 0) + notes(PHRASE, 2) + notes(PHRASE, 4) + notes(PHRASE, 6),
     ["0:clock=4", "8000:tap", "16000:clock=5", "20000:clock=6", "23000:clock=7", "25000:clock=8", "27000:clock=9", "28500:clock=10"]),
    ("07-speeds-1-then-2-then-4-then-a-half-then-1", 24,
     notes(PHRASE, 0), ["2000:tap", "6000:speed=6", "10000:speed=7", "14000:speed=4", "20000:speed=5"]),
    ("08-backward-at-1-then-2-then-a-half-then-forward", 24,
     notes(PHRASE, 0), ["2000:tap", "6000:speed=2", "10000:speed=1", "14000:speed=3", "20000:speed=5"]),
    ("09-length-from-100-down-to-0-and-back", 34,
     notes(PHRASE, 0),
     ["2000:tap"] + ["%d:length=%d" % (6000 + i * 1200, 100 - i * 5) for i in range(1, 21)] + ["31000:length=100"]),
    ("10-added-to-low-notes-while-the-knob-is-held", 16,
     notes(PHRASE, 0) + notes(LOW, 4), ["2000:tap", "4000:down", "6000:up"]),
    ("11-added-to-twice-low-then-high", 20,
     notes(PHRASE, 0) + notes(LOW, 4) + notes(HIGH, 8), ["2000:tap", "4000:down", "6000:up", "8000:down", "10000:up"]),
    ("12-listening-again-then-a-new-loop", 16,
     notes(PHRASE, 0) + notes(HIGH, 7), ["2000:tap", "6000:tap", "9000:tap"]),
    ("13-played-over-the-loop-nothing-added", 14,
     notes(PHRASE, 0) + notes(LOW, 4) + notes(LOW, 6), ["2000:tap"]),
    ("14-mix-100-the-loop-alone-the-playing-not-heard", 12,
     notes(PHRASE, 0) + notes(LOW, 4), ["0:mix=100", "2000:tap"]),
    ("15-added-to-at-double-speed-then-heard-at-the-single", 20,
     notes(PHRASE, 0) + notes(HIGH, 6), ["2000:tap", "5000:speed=6", "6000:down", "8000:up", "11000:speed=5"]),
    ("16-clock-2k-thirty-two-seconds-the-phrase-eight-times", 70,
     [n for i in range(16) for n in notes(PHRASE, i * 2)], ["0:clock=0", "32000:tap"]),
    # From here on stretched: amount 100 is the loop's own speed, 50 the head stands, 0 backward at the speed.
    ("25-stretched-speed-all-then-a-half-then-a-fifth-then-a-tenth-grain-50", 40,
     notes(PHRASE, 0), ["2000:tap", "4000:stretch=1", "8000:amount=80", "16000:amount=65", "28000:amount=58"]),
    ("26-stretched-the-head-stands-grain-50-then-100-then-0", 26,
     notes(PHRASE, 0), ["2000:tap", "4500:stretch=1", "4500:amount=50", "12000:grain=100", "20000:grain=0"]),
    ("27-stretched-half-speed-grain-0-then-30-then-60-then-100", 36,
     notes(PHRASE, 0), ["2000:tap", "4000:stretch=1", "4000:amount=80", "4000:grain=0", "12000:grain=30", "20000:grain=60", "28000:grain=100"]),
    ("28-stretched-backward-order-at-the-speed-grain-100-then-60-then-20", 26,
     notes(PHRASE, 0), ["2000:tap", "4000:stretch=1", "4000:amount=0", "4000:grain=100", "12000:grain=60", "20000:grain=20"]),
    ("29-stretched-backward-at-a-half-grain-100-then-back-to-the-tape", 22,
     notes(PHRASE, 0), ["2000:tap", "4000:stretch=1", "4000:amount=20", "4000:grain=100", "16000:stretch=0"]),
    ("30-stretched-a-fifth-of-the-speed-clock-8k-a-loop-of-eight-seconds", 50,
     notes(PHRASE, 0) + notes(PHRASE, 2) + notes(PHRASE, 4) + notes(PHRASE, 6), ["0:clock=4", "8000:tap", "10000:stretch=1", "10000:amount=65", "10000:grain=60"]),
    # From here on in bursts (way=2): the loop's sounds as the steps of a pattern. First the loop twice as it is.
    ("31-bursts-an-uneven-loop-of-six-notes-twice-as-it-is-then-in-bursts-then-the-tape-again", 22,
     notes(RAGGED, 0), ["2000:tap", "2100:mix=100", "6000:way=2", "18000:way=0"]),
    ("32-bursts-the-pace-at-50-then-25-then-0-then-75-then-100-then-turned-from-100-down-to-30", 40,
     notes(RAGGED, 0), ["2000:tap", "2100:mix=100", "2200:way=2", "7000:pace=25", "13000:pace=0", "21000:pace=75", "25000:pace=100"]
     + ["%d:pace=%d" % (28000 + i * 150, 100 - i) for i in range(1, 71)]),
    ("33-bursts-the-even-phrase-of-eight-notes-pace-50-then-62-then-75-then-37", 20,
     notes(PHRASE, 0), ["2000:tap", "2100:mix=100", "2200:way=2", "7000:pace=62", "11000:pace=75", "15000:pace=37"]),
    ("34-bursts-a-loop-of-one-chord-one-step-again-and-again-pace-50-then-75-then-100-then-25", 20,
     [(0.7, C4, 0.5), (0.7, E4, 0.5), (0.7, G4, 0.5)], ["2000:tap", "2100:mix=100", "2200:way=2", "7000:pace=75", "11000:pace=100", "14000:pace=25"]),
    # What is played over the pattern (mix 50: both are heard): at sense 0 nothing happens, further up it stirs.
    ("35-bursts-notes-played-over-it-sense-0-nothing-changes-then-sense-50-the-steps-are-stirred", 26,
     notes(RAGGED, 0) + notes(HIGH, 6) + notes(HIGH, 8) + notes(HIGH, 14) + notes(HIGH, 16) + notes(HIGH, 18),
     ["2000:tap", "2200:way=2", "12000:sense=50"]),
    ("36-bursts-pace-70-sense-100-two-quiet-notes-stir-it-then-low-notes-added-with-the-knob-held-become-steps", 28,
     notes(RAGGED, 0) + [(6.0, A4, 0.3, 0.05), (9.0, E5, 0.3, 0.05), (14.6, C3, 0.15), (15.25, G2, 0.15)],
     ["2000:tap", "2200:way=2", "2200:pace=70", "2200:sense=100", "12000:sense=0", "14000:down", "16000:up", "16100:mix=100"]),
    ("37-masked-low-hits-over-the-loop-variance-56-tops-only-then-76-then-100-all-of-it-then-sense-0", 34,
     notes(PHRASE, 0) + [(4.0 + 0.5 * i, G2, 0.08, 1.0) for i in range(56)],
     ["2000:tap", "2200:way=3", "2200:sense=60", "2200:depth=56", "10000:depth=76", "18000:depth=100", "26000:sense=0"]),
    ("38-masked-loop-alone-mix-100-variance-100-hits-not-heard-only-what-they-do", 16,
     notes(PHRASE, 0) + [(4.0 + 0.5 * i, G2, 0.08, 1.0) for i in range(22)],
     ["2000:tap", "2200:way=3", "2200:sense=60", "2200:depth=100", "2200:mix=100"]),
    ("39-masked-crushed-loop-alone-variance-44-tops-only-then-24-then-0-all-of-it", 28,
     notes(PHRASE, 0) + [(4.0 + 0.5 * i, G2, 0.08, 1.0) for i in range(46)],
     ["2000:tap", "2200:way=3", "2200:sense=60", "2200:depth=44", "2200:mix=100", "10000:depth=24", "18000:depth=0"]),
    ("40-dirt-0-then-25-then-50-then-75-then-100", 24,
     notes(PHRASE, 0), ["2000:tap", "2200:mix=100", "6000:dirt=25", "10000:dirt=50", "14000:dirt=75", "18000:dirt=100"]),
    ("41-smear-0-then-30-then-60-then-100-then-the-loop-stops", 40,
     notes(PHRASE, 0), ["2000:tap", "2200:mix=100", "6000:smear=30", "12000:smear=60", "18000:smear=100", "28000:tap"]),
    ("42-stretched-with-dirt-40-and-smear-70", 20,
     notes(PHRASE, 0), ["2000:tap", "2200:mix=100", "2200:way=1", "2200:amount=70", "6000:dirt=40", "10000:smear=70"]),
    ("43-tape-length-100-then-90-80-70-60-50-40-30-20-10-every-two-seconds", 26,
     notes(PHRASE, 0), ["2000:tap", "2200:mix=100"] + ["%d:length=%d" % (4000 + i * 2000, 100 - i * 10) for i in range(1, 10)]),
    # In time with a tempo of 120: the phrase is a bar, and a click is played on every beat for all of the piece,
    # so that the loop is heard against the beat (mix 50).
    ("44-in-time-120-tape-a-bar-then-half-quarter-8th-16th-three-quarters-two-thirds-every-four-seconds", 30,
     notes(PHRASE, 0) + clicks(30), ["0:bpm=120", "0:division=14", "2000:tap"] + ["%d:division=%d" % (6000 + i * 4000, d) for i, d in enumerate((8, 6, 4, 2, 10, 9))]),
    ("45-in-time-120-bursts-steps-quarter-8th-12th-16th-32nd-every-four-seconds", 24,
     notes(RAGGED, 0) + clicks(24), ["0:bpm=120", "0:division=14", "2000:tap", "2200:way=2"] + ["%d:note=%d" % (2200 + i * 4000, n) for i, n in enumerate((1, 3, 4, 5, 7))]),
    ("46-in-time-120-stretched-standing-a-grain-every-8th-then-12th-16th-quarter", 20,
     notes(PHRASE, 0) + clicks(20), ["0:bpm=120", "0:division=14", "2000:tap", "2200:way=1", "2200:amount=50"] + ["%d:gnote=%d" % (2200 + i * 4000, n) for i, n in enumerate((4, 3, 2, 6))]),
    ("47-in-time-97-at-the-slowest-clock-a-quarter-of-a-bar-for-a-minute-the-loop-stays-on-the-click", 60,
     notes(PHRASE, 0) + clicks(60, 97.0), ["0:clock=0", "0:bpm=97", "0:division=6", "2500:tap"]),
]


def piece(seconds, played):
    """A plucked tone for each note: three partials dying away, a little apart on the two sides."""
    frames = int(seconds * RATE)
    left, right = [0.0] * frames, [0.0] * frames
    for note in played:
        start, hz, length = note[:3]
        loud = note[3] if len(note) > 3 else 1.0
        first = int(start * RATE)
        for n in range(int((length + 0.6) * RATE)):
            if first + n >= frames:
                break
            t = n / RATE
            level = loud * min(1.0, t / 0.004) * math.exp(-t * 5.0) * (1.0 if t < length else math.exp(-(t - length) * 30.0))
            v = level * (math.sin(2 * math.pi * hz * t) + 0.4 * math.sin(2 * math.pi * 2 * hz * t) * math.exp(-t * 6.0)
                         + 0.2 * math.sin(2 * math.pi * 3 * hz * t) * math.exp(-t * 10.0))
            pan = 0.5 + 0.2 * math.sin(hz)
            left[first + n] += v * (1.0 - pan)
            right[first + n] += v * pan
    return left, right


def write(path, left, right):
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<hh", max(-32767, min(32767, round(l * 11000))), max(-32767, min(32767, round(r * 11000))))
                               for l, r in zip(left, right)))


def main():
    out = ROOT / "listen" / "moody"
    work = out / ".work"
    work.mkdir(parents=True, exist_ok=True)
    host = work / "moody_host"
    subprocess.run(["c++", "-std=c++11", "-O2", "-Wall", "-Werror", "-o", str(host), str(HERE / "moody_host.cpp")], check=True)
    for name, seconds, played, events in PIECES:
        dry = work / "in.wav"
        write(dry, *piece(seconds, played))
        subprocess.run([str(host), str(dry), str(out / (name + ".wav"))] + events, check=True)
        print("%s.wav: %d seconds" % (name, seconds))
    print("in %s" % out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
