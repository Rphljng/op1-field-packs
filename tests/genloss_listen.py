#!/usr/bin/env python3
"""Makes sound files to hear genloss on a computer, with the pack's own sound code.

    python3 -I tests/genloss_listen.py                 the built-in piece through every setting below
    python3 -I tests/genloss_listen.py my-song.wav     a sound of your own (any file macOS can read)
    python3 -I tests/genloss_listen.py my-song.wav --knobs 40 30 60 100 0 100 20 2 30
                                                       one setting of your own:
                                                       wow flutter saturate mix high low failure model hiss [fails]

model: 0 off and 3 slow (neither in the round on the unit), 1 vhs, 2 porta, 4 dict, 5 toy, 6 reel, 7 vhs 3, 8 cam, 9 cassette; the others 0 to 100 (high 0 and low 100 are
open). fails: 0 all of failure, 1 the drops alone, 2 all but the drops (crackle, pops, crinkles, snags), 3 neither (failure does nothing).
A setting in the list below may end with the times the blue knob is pushed down (a fault made by hand), as "from:for" in milliseconds.
The files go to listen/genloss/ beside this repository's packs, numbered in the order worth hearing them.
"""

import argparse
import pathlib
import shutil
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent

MODELS = ("off", "vhs", "porta", "slow", "dict", "toy", "reel", "vhs 3", "cam", "cassette")
FAILS = ("all", "drops alone", "all but the drops", "neither")

# What the tape adds of its own, with nothing going in: the same settings on twelve seconds of silence.
QUIET = [
    ("01-hiss-28-for-comparison", (0, 0, 0, 100, 0, 100, 0, 2, 28)),
    ("02-failure-10", (0, 0, 0, 100, 0, 100, 10, 2, 0)),
    ("03-failure-20", (0, 0, 0, 100, 0, 100, 20, 2, 0)),
    ("04-failure-30", (0, 0, 0, 100, 0, 100, 30, 2, 0)),
    ("05-failure-50", (0, 0, 0, 100, 0, 100, 50, 2, 0)),
    ("06-failure-100", (0, 0, 0, 100, 0, 100, 100, 2, 0)),
    ("07-failure-20-with-hiss-28", (0, 0, 0, 100, 0, 100, 20, 2, 28)),
    ("08-failure-20-vhs", (0, 0, 0, 100, 0, 100, 20, 1, 0)),
]

# name: wow, flutter, saturate, mix, high, low, failure, model, hiss, and the fails if not drops and snags
SETTINGS = [
    ("01-all-at-0-porta", (0, 0, 0, 100, 0, 100, 0, 2, 0)),
    ("02-machine-vhs", (0, 0, 0, 100, 0, 100, 0, 1, 28)),
    ("03-machine-vhs-3", (0, 0, 0, 100, 0, 100, 0, 7, 28)),
    ("04-machine-porta", (0, 0, 0, 100, 0, 100, 0, 2, 28)),
    ("05-machine-cam", (0, 0, 0, 100, 0, 100, 0, 8, 28)),
    ("06-machine-dict", (0, 0, 0, 100, 0, 100, 0, 4, 28)),
    ("07-machine-toy", (0, 0, 0, 100, 0, 100, 0, 5, 28)),
    ("08-machine-cassette", (0, 0, 0, 100, 0, 100, 0, 9, 28)),
    ("09-machine-reel", (0, 0, 0, 100, 0, 100, 0, 6, 28)),
    ("10-hiss-28-as-the-pedal-with-its-noise-on", (0, 0, 0, 100, 0, 100, 0, 2, 28)),
    ("11-hiss-60", (0, 0, 0, 100, 0, 100, 0, 2, 60)),
    ("12-hiss-60-vhs", (0, 0, 0, 100, 0, 100, 0, 1, 60)),
    ("13-hiss-60-dict", (0, 0, 0, 100, 0, 100, 0, 4, 60)),
    ("14-failure-20", (0, 0, 0, 100, 0, 100, 20, 2, 0)),
    ("15-failure-90-as-the-pedal-at-12-oclock", (0, 0, 0, 100, 0, 100, 90, 2, 0)),
    ("16-failure-100", (0, 0, 0, 100, 0, 100, 100, 2, 0)),
    ("17-failure-100-drops-alone", (0, 0, 0, 100, 0, 100, 100, 2, 0, 1)),
    ("18-failure-100-no-drops-crackle-crinkles-snags", (0, 0, 0, 100, 0, 100, 100, 2, 0, 2)),
    ("19-failure-40-no-drops-crackle-crinkles-snags", (0, 0, 0, 100, 0, 100, 40, 2, 0, 2)),
    ("20-wow-50", (50, 0, 0, 100, 0, 100, 0, 2, 0)),
    ("21-flutter-50", (0, 50, 0, 100, 0, 100, 0, 2, 0)),
    ("22-saturate-80", (0, 0, 80, 100, 0, 100, 0, 2, 0)),
    ("23-saturate-100", (0, 0, 100, 100, 0, 100, 0, 2, 0)),
    ("24-porta-gentle", (30, 20, 35, 100, 0, 100, 30, 2, 30)),
    ("25-vhs-worn", (45, 35, 85, 100, 0, 100, 60, 1, 50)),
    ("26-everything-100-toy", (100, 100, 100, 100, 0, 100, 100, 5, 100)),
    ("27-failure-10-no-drops-crackle-crinkles-snags", (0, 0, 0, 100, 0, 100, 10, 2, 0, 2)),
    ("28-failure-20-no-drops-crackle-crinkles-snags", (0, 0, 0, 100, 0, 100, 20, 2, 0, 2)),
    ("29-failure-20-drops-alone", (0, 0, 0, 100, 0, 100, 20, 2, 0, 1)),
    ("30-failure-30", (0, 0, 0, 100, 0, 100, 30, 2, 0)),
    ("31-clean-tape-blue-knob-tapped-every-two-seconds", (0, 0, 0, 100, 0, 100, 0, 2, 0, 0, "1500:120", "3500:120", "5500:120", "7500:120", "9500:120", "11500:120", "13500:120")),
    ("32-clean-tape-blue-knob-held-two-seconds-twice", (0, 0, 0, 100, 0, 100, 0, 2, 0, 0, "3000:2000", "9000:2000")),
    ("33-porta-gentle-blue-knob-tapped", (30, 20, 35, 100, 0, 100, 30, 2, 30, 0, "1500:120", "3500:120", "5500:120", "7500:120", "9500:120", "11500:120", "13500:120")),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("sound", nargs="?", help="a sound file of your own; without it, the built-in piece")
    parser.add_argument("--knobs", nargs="+", type=int, metavar="KNOB",
                        help="one setting of your own in place of the list: wow flutter saturate mix high low failure model hiss [fails]")
    parser.add_argument("--out", default=str(ROOT / "listen" / "genloss"))
    args = parser.parse_args()

    if args.knobs and len(args.knobs) not in (9, 10):
        parser.error("--knobs takes nine numbers, or ten with the fails")
    out = pathlib.Path(args.out)
    work = out / ".work"
    work.mkdir(parents=True, exist_ok=True)
    host = work / "genloss_host"
    subprocess.run(["c++", "-std=c++11", "-O2", "-Wall", "-Werror", "-o", str(host), str(HERE / "genloss_host.cpp")], check=True)

    if args.sound:
        name = pathlib.Path(args.sound).stem
        source = out / f"{name}-00-as-it-came.wav"
        if shutil.which("afconvert"):
            # 44.1 kHz, 24 bits, whatever the file was.
            subprocess.run(["afconvert", "-f", "WAVE", "-d", "LEI24@44100", args.sound, str(source)], check=True)
        else:
            shutil.copyfile(args.sound, source)
    else:
        name = "piece"
        source = out / f"{name}-00-as-it-came.wav"
        subprocess.run([str(host), "demo", str(source)], check=True)

    settings = [("knobs-" + "-".join(str(k) for k in args.knobs), tuple(args.knobs))] if args.knobs else SETTINGS
    for label, knobs in settings:
        target = out / f"{name}-{label}.wav"
        subprocess.run([str(host), "run", str(source), str(target)] + [str(k) for k in knobs], check=True)
        print(f"{target.name}: wow {knobs[0]}, flutter {knobs[1]}, saturate {knobs[2]}, mix {knobs[3]}, high {knobs[4]}, "
              f"low {knobs[5]}, failure {knobs[6]}, model {MODELS[max(0, min(9, knobs[7]))]}, hiss {knobs[8]}"
              + (f", fails: {FAILS[max(0, min(3, knobs[9]))]}" if len(knobs) > 9 else "")
              + (f", the blue knob pushed: {' '.join(knobs[10:])}" if len(knobs) > 10 else ""))
    if not args.sound and not args.knobs:
        nothing = out / "nothing-00-as-it-came.wav"
        subprocess.run([str(host), "quiet", str(nothing)], check=True)
        for label, knobs in QUIET:
            target = out / f"nothing-{label}.wav"
            subprocess.run([str(host), "run", str(nothing), str(target)] + [str(k) for k in knobs], check=True)
            print(f"{target.name}: nothing going in, failure {knobs[6]}, model {MODELS[knobs[7]]}, hiss {knobs[8]}")
    print(f"in {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
