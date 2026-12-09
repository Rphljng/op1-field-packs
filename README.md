# Packs for open-field on the OP-1 Field

Packs for [open-field](https://github.com/LaP0573/open-field), the firmware extension for the OP-1 Field (OS 1.7.3).

| Pack | What it is |
| --- | --- |
| [genloss](genloss/README.md) | A worn tape machine as an effect: wow, flutter, saturation, hiss, failure and eight machines, made after the Chase Bliss Generation Loss MKII. Not affiliated with Chase Bliss Audio. |
| [moody](moody/README.md) | A microlooper that recalls what you just played, for dreamy atmospheric textures or glitchy rhythmical background loops. Four modes: Tape, Stretch, Burst and Mask. Two effects: Dirt and Smear. Optional tempo sync. Made after the Chase Bliss MOOD MKII and Bad Mood. Not affiliated with Chase Bliss Audio. |

`genloss.pack` and `moody.pack` are the built files the install page offers. The manuals are [genloss/manual.md](genloss/manual.md) and [moody/manual.md](moody/manual.md).

## Building

```bash
python3 -I build.py genloss
```

(or `moody`) needs a checkout of open-field with its toolchain beside this folder (`../open-field`), or where `--open-field` names it. The built file is `out/genloss.pack`; the ones at the top of this repository are copies of the versions that are listed.

Nothing here holds any part of the unit's firmware, its pictures or its fonts.

## Licence

MIT, see [LICENSE](LICENSE).
