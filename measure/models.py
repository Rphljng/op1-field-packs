#!/usr/bin/env python3
"""Measuring a tape effect's machines: the second session, to set genloss's models, hiss and saturate by a pedal.

    python3 -I measure/models.py probe                 writes listen/measure/models-probe.wav, the session to play,
                                                       and models-plan.txt, what to set and when
    python3 -I measure/models.py read recording.wav    reads a recording of it into listen/measure/<its name>/
    python3 -I measure/models.py ours                  plays the session through genloss itself and reads that
    python3 -I measure/models.py compare [pedal]       holds genloss's reading against a pedal's (models-pedal)

The session says what to set next, in words (macOS's `say`, a German voice), after two short beeps. A reading is
report.txt, band.csv (each model's band), hiss.csv (each model's hiss), saturate.csv, one failure-model-NN.csv per
take of failure, and every phrase as it came out, to hear. The measuring is measure/modelmeter.cpp.
"""

import argparse
import array
import pathlib
import shutil
import subprocess
import sys
import wave

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
OUT = ROOT / "listen" / "measure"
BUILD = ROOT / "out" / "build"
VOICE, WORDS_A_MINUTE, SAID_LEVEL = "Anna", "165", 0.5

# genloss's knobs for a take of the session: wow flutter saturate mix high low failure model hiss.
# Its machine for each of the pedal's models, off and 1 to 12. Ten of the pedal's have a machine made after them:
# off, 1 (vhs), 3 (vhs 3), 4 (porta), 5 (slow), 6 (cam), 7 (dict), 9 (toy), 11 (cassette) and 12 (reel); the others
# get the nearest.
OUR_MODEL = [0, 1, 1, 7, 2, 3, 8, 4, 4, 5, 2, 9, 6]
MADE_AFTER = {1: "vhs", 3: "vhs 3", 4: "porta", 5: "slow", 6: "cam", 7: "dict", 9: "toy", 11: "cassette", 12: "reel"}
OUR_SATURATE = [0, 28, 70, 88, 100]
OUR_HISS = 28                                        # as loud as the pedal's with its noise on


def ours_knobs(part: str, which: int):
    if part == "A":
        return (0, 0, 0, 100, 0, 100, 0, OUR_MODEL[which], OUR_HISS)
    if part == "B":
        return (0, 0, 0, 100, 0, 100, 90, OUR_MODEL[which], 0)
    return (0, 0, OUR_SATURATE[which], 100, 0, 100, 0, 0, 0)


def build(name: str, source: pathlib.Path, more=()) -> pathlib.Path:
    BUILD.mkdir(parents=True, exist_ok=True)
    target = BUILD / name
    subprocess.run(["c++", "-std=c++11", "-O2", "-Wall", "-Werror", *more, "-o", str(target), str(source)], check=True)
    return target


def meter() -> pathlib.Path:
    return build("modelmeter", HERE / "modelmeter.cpp", ("-Wno-unused-function",))


def plan(tool: pathlib.Path):
    takes, cues = [], []
    for line in subprocess.run([str(tool), "plan"], check=True, capture_output=True, text=True).stdout.splitlines():
        kind, *rest = line.split("\t")
        if kind == "take":
            takes.append((float(rest[0]), float(rest[1]), rest[2], int(rest[3]), rest[4]))
        else:
            cues.append((float(rest[0]), float(rest[1]), rest[2]))
    return takes, cues


def said(words: str, work: pathlib.Path):
    """The words spoken, as 16-bit frames at 44.1 kHz; nothing if this machine cannot say them."""
    if not shutil.which("say") or not shutil.which("afconvert"):
        return None
    spoken, as_wav = work / "said.aiff", work / "said.wav"
    try:
        subprocess.run(["say", "-v", VOICE, "-r", WORDS_A_MINUTE, "-o", str(spoken), words], check=True, capture_output=True)
        subprocess.run(["afconvert", "-f", "WAVE", "-d", "LEI16@44100", "-c", "1", str(spoken), str(as_wav)], check=True, capture_output=True)
    except subprocess.CalledProcessError:
        return None
    with wave.open(str(as_wav), "rb") as one:
        frames = array.array("h", one.readframes(one.getnframes()))
    return frames


def clock(seconds: float) -> str:
    return f"{int(seconds) // 60}:{int(seconds) % 60:02d}"


def probe() -> pathlib.Path:
    OUT.mkdir(parents=True, exist_ok=True)
    tool = meter()
    work = BUILD / "said"
    work.mkdir(parents=True, exist_ok=True)
    bare = work / "bare.wav"
    subprocess.run([str(tool), "probe", str(bare)], check=True)
    takes, cues = plan(tool)
    with wave.open(str(bare), "rb") as one:
        params = one.getparams()
        frames = array.array("h", one.readframes(one.getnframes()))
    silent = 0
    for at, room, words in cues:
        spoken = said(words, work)
        if spoken is None:
            silent += 1
            continue
        if len(spoken) > room * 44100:
            print(f"'{words}' takes {len(spoken) / 44100:.1f} s, more than the {room:.1f} s it has", file=sys.stderr)
        start = int(at * 44100)
        for i, value in enumerate(spoken):
            if start + i >= len(frames):
                break
            mixed = frames[start + i] + int(value * SAID_LEVEL)
            frames[start + i] = max(-32768, min(32767, mixed))
    target = OUT / "models-probe.wav"
    with wave.open(str(target), "wb") as out:
        out.setparams(params)
        out.writeframes(frames.tobytes())
    lines = [
        "Die zweite Mess-Session: Models, Hiss, Failure je Model, Saturate.",
        f"Die Datei models-probe.wav dauert {clock(takes[-1][1])} Minuten. Durch das Pedal spielen und als WAV aufnehmen (kein MP3),",
        "von Anfang bis Ende am Stück. Nach jedem Take kommen zwei kurze Pieptöne und eine Ansage, was als Nächstes",
        "einzustellen ist; dann sind gut 10 Sekunden Zeit (bei den zwei Teilwechseln 25).",
        "",
        "VOR DEM START einstellen:",
        "  Wow, Flutter, Saturate, Failure: ganz zu (Minimum)",
        "  Volume: 12 Uhr",
        "  Model: OFF (ganz links)",
        "  DRY: NONE (nur das Tape-Signal)",
        "  NOISE: an (wenn es zwei Stufen gibt: die lautere)",
        "  AUX nicht treten, kein Preset (mittlere Stellung = live), Dip-Schalter wie bei der ersten Session",
        "  Pegel ins Pedal wie bei der ersten Session; an der Aufnahme danach nichts normalisieren",
        "",
        "Zeit   Take                                        danach angesagt",
    ]
    for (at, _next, _part, _which, name), (_cue_at, _room, words) in zip(takes, cues):
        lines.append(f"{clock(at):>5}  {name:<42}  {words}")
    lines += [
        "",
        "Teil A (13 Takes): Rauschen, eine kurze Phrase, 4 Sekunden Stille (da messe ich den Hiss des Models).",
        "Teil B (6 Takes):  die zwei Töne der ersten Session, Stille, eine längere Phrase, mit Failure auf 12 Uhr.",
        "Teil C (5 Takes):  1 kHz in acht Lautstärken, dann die Phrase, bei fünf Stellungen von Saturate.",
        "Vertan? Einfach weiterlaufen lassen und mir sagen, welcher Take nicht stimmt.",
    ]
    (OUT / "models-plan.txt").write_text("\n".join(lines) + "\n")
    if silent:
        print(f"{silent} cues could not be said on this machine: the session has only the beeps there", file=sys.stderr)
    return target


def read(recording: pathlib.Path, name: str) -> pathlib.Path:
    target = OUT / name
    target.mkdir(parents=True, exist_ok=True)
    source = recording
    if recording.suffix.lower() != ".wav":                          # the Mac turns anything it can play into a WAV
        source = target / "as-wav.wav"
        subprocess.run(["afconvert", "-f", "WAVE", "-d", "LEI24", str(recording), str(source)], check=True)
    subprocess.run([str(meter()), "read", str(source), str(target)], check=True)
    return target


def ours() -> pathlib.Path:
    """The session through genloss: each take through its own setting, the pieces put back in a row."""
    tool = meter()
    work = BUILD / "said"
    work.mkdir(parents=True, exist_ok=True)
    session = work / "bare.wav"
    subprocess.run([str(tool), "probe", str(session)], check=True, stdout=subprocess.DEVNULL)
    takes, _cues = plan(tool)
    host = build("genloss_host", ROOT / "tests" / "genloss_host.cpp")
    joined = OUT / "models-ours.wav"
    with wave.open(str(joined), "wb") as out:
        for index, (at, following, part, which, _name) in enumerate(takes):
            piece = OUT / "models-ours-piece.wav"
            subprocess.run([str(host), "run", str(session), str(piece)] + [str(k) for k in ours_knobs(part, which)], check=True, stdout=subprocess.DEVNULL)
            with wave.open(str(piece), "rb") as one:
                rate = one.getframerate()
                if index == 0:
                    out.setparams(one.getparams())
                    out.writeframes(one.readframes(int(at * rate) - rate))        # the start, up to a second before take 1
                one.setpos(int(at * rate) - rate)
                out.writeframes(one.readframes(int(following * rate) - int(at * rate)))
            piece.unlink()
    target = read(joined, "models-ours")
    joined.unlink()
    return target


def table(path: pathlib.Path):
    rows = [line.split(",") for line in path.read_text().splitlines()]
    names = rows[0][1:]
    hz = [float(row[0]) for row in rows[1:]]
    return hz, {name: [float(row[1 + i]) for row in rows[1:]] for i, name in enumerate(names)}


def compare(pedal: str) -> int:
    """Each machine made after a model: its band against the plain tape's, held against the pedal's model against the
    pedal with its model off; and its hiss against the pedal's. The mean is taken off the band (a machine's loudness is
    this pack's own choice) and said beside."""
    theirs, mine = OUT / pedal, OUT / "models-ours"
    for name in ("band.csv", "hiss.csv"):
        if not (theirs / name).is_file() or not (mine / name).is_file():
            print(f"compare needs {theirs / name} and {mine / name}: read a recording and run `ours` first", file=sys.stderr)
            return 2
    hz, their_band = table(theirs / "band.csv")
    _hz, my_band = table(mine / "band.csv")
    _hz, their_hiss = table(theirs / "hiss.csv")
    _hz, my_hiss = table(mine / "hiss.csv")
    band = [i for i, f in enumerate(hz) if 40.0 <= f <= 10000.0]
    print("machine    the band, 40 Hz to 10 kHz: rms and worst difference in dB, and how much louder genloss's is;")
    print("           the hiss, 100 Hz to 8 kHz, where the pedal's is over its floor: rms difference, and how much louder")

    def held(their, my, places):
        d = [my[i] - their[i] for i in places]
        mean = sum(d) / len(d)
        rest = [x - mean for x in d]
        worst = max(rest, key=abs)
        return (sum(x * x for x in rest) / len(rest)) ** 0.5, worst, hz[places[rest.index(worst)]], mean

    plain = [i for i in band if 100.0 <= hz[i] <= 8000.0]
    rms, worst, where, mean = held(their_hiss["off"], my_hiss["off"], plain)
    print(f"{'off':<10} band: the plain tape itself                      hiss {rms:4.1f} dB, {mean:+5.1f} dB louder")
    for model, machine in MADE_AFTER.items():
        key = f"model {model}"
        their = [a - b for a, b in zip(their_band[key], their_band["off"])]
        my = [a - b for a, b in zip(my_band[key], my_band["off"])]
        heard = [i for i in band if their[i] > -45.0]                 # below that the pedal's own noise is read
        rms, worst, where, mean = held(their, my, heard)
        line = f"{machine:<10} band {rms:4.1f} dB, worst {worst:+5.1f} at {where:5.0f} Hz, {mean:+5.1f} dB louder"
        floor = max(their_hiss[key]) - 30.0
        places = [i for i in plain if their_hiss[key][i] > floor]
        rms, worst, where, mean = held(their_hiss[key], my_hiss[key], places)
        print(f"{line}   hiss {rms:4.1f} dB, {mean:+5.1f} dB louder")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("what", choices=["probe", "read", "ours", "compare"])
    parser.add_argument("recording", nargs="?", type=pathlib.Path)
    parser.add_argument("--name", help="the folder in listen/measure/ for a reading (default: the recording's name)")
    args = parser.parse_args()
    if args.what == "probe":
        print(probe())
    elif args.what == "ours":
        print(ours())
    elif args.what == "compare":
        return compare(str(args.recording) if args.recording else "models-pedal")
    else:
        if not args.recording or not args.recording.is_file():
            print("read needs a recording", file=sys.stderr)
            return 2
        print(read(args.recording, args.name or args.recording.stem))
    return 0


if __name__ == "__main__":
    sys.exit(main())
