# moody

A pack for [open-field](https://github.com/LaP0573/open-field) on the OP-1 Field, OS 1.7.3.

A microlooper that recalls what you just played, for dreamy atmospheric textures or glitchy rhythmical background
loops. Four modes: Tape, Stretch, Burst and Mask. Two effects: Dirt and Smear. Optional tempo sync. Made after the
Chase Bliss MOOD MKII and Bad Mood pedals.

It adds one sequencer, `moody`, that is no sequencer: it hears the instrument the unit is on all the time and
plays its loop back into that instrument's sound. How to play it is in [manual.md](manual.md), which the install
page shows too.

It is made after the small looper of the Chase Bliss MOOD MKII: its tape and its stretch after what that pedal's
manual says and what this pack's owner hears the pedal do, its bursts after the manual of the Bad Mood, its mask
after what its owner wants of the Bad Mood's mask and the MOOD's envelope together. How each is made is this pack's
own. It is not a copy of either pedal's code, it has neither pedal's reverb, second side or slip, and this pack has
nothing to do with Chase Bliss Audio.

> **Version 26 (2026-12-09): built and checked on a computer, not yet run on a unit.** Its sound is version 24's
> to the bit. New is what the page says in time: the tape's corner is headed `SYNC` and says how long a time through
> the loop lasts as it is heard (its length over the tape's speed), and with shift held the top line says the tempo
> the base hands the pack, while that is being looked into.
> Version 24 ran on one unit, in time with the tempo too. Open from there: bursts did not follow a tempo turned
> while they played, and why is not known. Version 25 (the clock tied to the tempo) was not in time on the unit,
> though it was to the frame on a computer, and is withdrawn.
> Version 22 ran on one unit for some minutes in every way, and its owner found it right. One thing fell back
> there: bursts with the smear near its most and much dirt took 114,000 cycles a block, more than the pack let
> itself take, and it let go of dirt and smear as it is made to. From version 23 on that case has more room (see
> "What it costs"); whether that is enough on a unit is not known yet.

## The knobs

| Knob | Alone | With shift | Clicked |
|---|---|---|---|
| Blue | **mix**: 0 the sound as it came, 100 the loop alone, 50 a half of each | **dirt**: all of the loop bent roughly | |
| Ochre | **clock**: 2K to 64K in eleven steps, the loop 32 seconds to 1 second long | **smear**: the loop washed out behind itself | in time with the tempo, or free |
| Grey | what the way says | **place** (as a tape): where the part that plays lies | the next way |
| Red | what the way says | | pressed: make a loop, let it go, or (held) add to it |

| Way | Grey | Red |
|---|---|---|
| TAPE | **length**: the part of the loop that plays, by the square of the knob | **speed**: back at 4, 2, 1 and a half times, on at a half, 1, 2 and 4 times |
| STRETCH | **length**: a grain's, 46 ms to a quarter of the loop | **speed**: how fast the loop is gone through at its own pitch; it stands in the middle, backward order to the left |
| BURST | **speed**: a quarter to four times the pattern's own, where a step is an eighth of the loop | **sense**: how little of what is played over the pattern stirs it |
| MASK | **variance**: nothing in the middle, bent to the right, crushed to the left; the further, the more of the loop | **sense**: how little of what is played over the loop breaks it |

In time with the tempo (a click of the ochre knob, `SYNC` beside `CLOCK`) the grey knob goes a step at a time: the
tape's length through 1/32, 1/24, 1/16, 1/12, 1/8, 1/6, 1/4, 1/3, 1/2, 2/3 and 3/4 of a bar and 1, 2, 4 and 8
bars (those that fit into what was heard, lying at its end; how many bars that is the clock says: at 120 beats a
minute one at 32K, two at 16K, four at 8K), shown under `SYNC` as how long a time through lasts, the length over
the tape's speed (a bar at half the speed: 2/1); a burst's step from a half of a bar to 1/32; stretched,
a grain begins every 1/32 of a bar up to every half. The loop's length is kept to a part of a slot of its memory,
so it does not fall behind the beat. Where it begins is where the red knob was pressed: the base tells a pack the
tempo, not where the beat is.

## The page

Black, the pack's own drawing. Each knob's value stands in its corner under its name in the knob's colour: blue
top left, ochre bottom left, grey top right, red bottom right. In the middle two discs of lines, what is played
and the loop: mix pushes them into each other, the tape turns them, stretched their lines run, in bursts the step
that plays lights up, masked the loop's lines sway with the variance and thicken while the loop is broken. The
way's name stands under them, red while the loop is added to. Speeds and the variance are shown as a gauge.

## What it asks of the unit

- Level 6 of the base's interface. It changes no place of the firmware.
- Working memory: 557,056 bytes (a ring of 65,536 frames in stereo, and the smear's delays).
- Two sound stages: one at the unit's sum before the master's effect, which does the looper's work (70,000 cycles
  a block declared), and a small one at the instrument, which puts the loop into the instrument's sound (5,000
  declared, counted twice by the base): 80,000 in all.

## What it costs

On one unit, version 22: stretched about 73,000 cycles a block, bursts with dirt and smear far up 114,000. The
base switches a stage off when eight calls within a second take more than twice what it declared: 140,000 here.
Before that, at the third call within a second over 126,000, the pack lets go of dirt and smear, and where those
were not on, of the way of playing (the plain tape again), and says so on the page. While shift is held a line at
the page's top says the cycles of the last second, and the tempo the base says.

Blocks in which nothing changes over (no fade, nothing added to the loop) are made pass by pass, all others frame
by frame. On another unit the two ways took turns, a second each, on the same loop, base 85. Cycles a block of the
looper's own work, the mean and the most, frame by frame and then pass by pass:

| | Frame by frame | Pass by pass |
| --- | --- | --- |
| Listening | 15,400 (30,500) | 11,800 (19,400) |
| Tape | 21,900 (38,500) | 13,300 (20,300) |
| Tape, dirt 80 and smear 48 | 47,500 (67,000) | 37,600 (44,300) |
| Stretched, dirt 80 and smear 48 | 77,400 (113,400) | 49,800 (60,900) |
| Bursts, dirt 80 and smear 48 | 88,600 (119,300) | 45,000 (63,700) |
| The tape added to, dirt 80 and smear 48 | 51,000 (72,100) | 51,600 (70,900) |

Bursts also cost less because the looking through the loop rests once it has been four whole times through a loop
that has not changed.

## Building and checking

```bash
python3 -I build.py moody
```

makes `out/moody.pack` (see the top of this repository for what that needs). The sound is one file,
`moody_core.h`, that runs on a computer too:

```bash
c++ -std=c++11 -O2 -Wall -Werror -o /tmp/moody_test tests/moody_test.cpp && /tmp/moody_test
```

runs its checks (219 of them),

```bash
c++ -std=c++11 -O2 -Wall -Werror -o /tmp/moody_same tests/moody_same.cpp && /tmp/moody_same
```

holds the blocks made pass by pass against the same made frame by frame, to the bit (a change to the one way is to
be made to the other), `python3 -I tests/moody_listen.py` writes pieces to listen to and
`python3 -I tests/moody_look.py` pictures of the page, both into `listen/`. `moody_art.py` makes `moody_art.h`
(the page's digits, letters and tables) and `moody_icon.py` the picture for the install page.

## What a computer cannot say

How it sounds through the unit, what it costs there, and how the page looks on the unit's display. What is said
above of a unit is what its owner reported of one unit.

Nothing here holds any part of the unit's firmware, its pictures or its fonts.
