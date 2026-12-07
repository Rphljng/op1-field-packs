# Packs for open-field on the OP-1 Field

Packs for [open-field](https://github.com/LaP0573/open-field), the firmware extension for the OP-1 Field (OS 1.7.3).

| Pack | What it is |
| --- | --- |
| [genloss](genloss/README.md) | A worn tape machine as an effect: wow, flutter, saturation, hiss, failure and eight machines, made after the Chase Bliss Generation Loss MKII. Not affiliated with Chase Bliss Audio. |

`genloss.pack` is the built file the install page offers. The pack's manual is [genloss/manual.md](genloss/manual.md).

## Building

```bash
python3 -I build.py genloss
```

needs a checkout of open-field with its toolchain beside this folder (`../open-field`), or where `--open-field` names it. The built file is `out/genloss.pack`; the one at the top of this repository is a copy of the version that is listed.

Nothing here holds any part of the unit's firmware, its pictures or its fonts.

## Licence

MIT, see [LICENSE](LICENSE).
