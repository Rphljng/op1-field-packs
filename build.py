#!/usr/bin/env python3
"""Build the packs of this folder with open-field's tools and headers.

  python3 -I build.py [--open-field ../open-field] [--out out] [pack ...]

A pack is a folder here that holds a recipe.json. With no pack named, every pack is built. Each finished file is
<out>/<pack>.pack, and what the tools say of it is printed.

How. open-field's tools read everything from the folder above their own. So this makes a work folder, <out>/work,
with links to open-field's tools/, linker/, module/, profiles/ and open-xy/ (the toolchain) and to each pack's folder
here, and runs the tools from there:

  1. tools/pack_build.py card writes the pack's card from its recipe (when the recipe has one), and
     tools/table_build.py its table of changes from its profile.json (when it has one), into the pack's own folder:
     <pack>/<pack>_card.s and <pack>/<pack>_table.s are made files, not to be edited by hand;
  2. tools/pack_build.py build3 builds the pack file;
  3. tools/pack_build.py check prints what the file holds.

It reads no firmware file. <out> is this script's own: it is emptied at every run. Standard library only.
"""

import argparse
import json
import os
import shutil
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
LINKED = ("tools", "linker", "module", "profiles", "open-xy")
MARK = ".made-by-build-py"


def run(arguments, work):
    print("  $ " + " ".join(os.path.relpath(a, work) if os.path.isabs(a) else a for a in arguments[2:]), flush=True)
    return subprocess.run(arguments, cwd=work).returncode


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--open-field", default=os.path.join(HERE, "..", "open-field"), help="a checkout of open-field with its toolchain in open-xy/")
    parser.add_argument("--out", default=os.path.join(HERE, "out"), help="the folder for the finished files (emptied at every run)")
    parser.add_argument("packs", nargs="*", help="the packs to build (default: every folder with a recipe.json)")
    args = parser.parse_args()

    open_field = os.path.abspath(args.open_field)
    for name in LINKED:
        if not os.path.exists(os.path.join(open_field, name)):
            print("ERROR: %s has no %s (docs/build.md of open-field says how to get the toolchain)" % (open_field, name), file=sys.stderr)
            return 2

    packs = args.packs or sorted(d for d in os.listdir(HERE) if os.path.isfile(os.path.join(HERE, d, "recipe.json")))
    if not packs:
        print("ERROR: no pack here: a pack is a folder with a recipe.json", file=sys.stderr)
        return 2

    out = os.path.abspath(args.out)
    if os.path.exists(out):
        if os.listdir(out) and not os.path.exists(os.path.join(out, MARK)):
            print("ERROR: %s is not a folder this script made: it is left alone" % out, file=sys.stderr)
            return 2
        shutil.rmtree(out)
    work = os.path.join(out, "work")
    os.makedirs(work)
    open(os.path.join(out, MARK), "w").close()
    for name in LINKED:
        os.symlink(os.path.join(open_field, name), os.path.join(work, name))
    for pack in packs:
        os.symlink(os.path.join(HERE, pack), os.path.join(work, pack))

    python = [sys.executable, "-I"]
    failed = []
    for pack in packs:
        print("== " + pack, flush=True)
        recipe = os.path.join(work, pack, "recipe.json")
        own_profile = os.path.join(work, pack, "profile.json")
        with open(recipe, encoding="utf-8") as f:
            said = json.load(f)
        name = said["name"]
        cards = [s for s in said.get("sources", []) if s.endswith("_card.s")]
        if said.get("card") and cards:
            if run(python + [os.path.join(work, "tools", "pack_build.py"), "card", "--recipe", recipe, "--out", os.path.join(work, cards[0])], work):
                failed.append(pack)
                continue
        if os.path.exists(own_profile):
            profile = own_profile
            if run(python + [os.path.join(work, "tools", "table_build.py"), "--profile", profile, "--all"], work):
                failed.append(pack)
                continue
        else:
            profile = os.path.join(work, "profiles", "op1f-1.7.3.json")       # a pack that changes nothing of the firmware
        file = os.path.join(out, name + ".pack")
        if run(python + [os.path.join(work, "tools", "pack_build.py"), "build3", "--recipe", recipe, "--profile", profile,
                         "--out", file, "--build-dir", os.path.join(out, "build")], work):
            failed.append(pack)
            continue
        if run(python + [os.path.join(work, "tools", "pack_build.py"), "check", "--pack", file], work):
            failed.append(pack)

    if failed:
        print("NOT BUILT: " + ", ".join(failed), file=sys.stderr)
        return 1
    print("built: " + ", ".join(os.path.join(os.path.relpath(out, HERE), p + ".pack") for p in packs))
    return 0


if __name__ == "__main__":
    sys.exit(main())
