#!/usr/bin/env python3
"""Lists calls between the overlays' C files, and from them into the game, whose prototype disagrees with the definition.

usage: python3 tools/overlay_calls.py PATH_TO_DECOMP --scan FILE [--all]

The C files are compiled one by one, and the PS2 passes addresses and numbers alike, so nothing else notices this. Prints the
declaration, the definition and both shapes: result(arguments) with v nothing, p address, w as wide as one, f float, d double, or
the size of a number. Without --all only what is wrong on a 64-bit host: an address that is cut, a result that does not exist,
missing arguments, and `order`: numbers and floats
in another order, which only matters on Windows."""
import argparse, collections, glob, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import gen_overlays as g
import overlay_units


def parse(s):
    r, a = s.split("(", 1)
    return r, a


def wrong(declared, defined):
    r, a = parse(declared)
    q, b = parse(defined)
    out = []
    if r != "v" and r != q:
        if q == "v":
            out.append("no result")
        elif {r, q} & {"f", "d"} or {r, q} & {"p", "w", "8"} and {r, q} & {"4"} or "r" in (r, q):
            out.append("result")
    if "?" in a + b:
        return out + ["no prototype"]
    a, b = a.replace("...", "."), b.replace("...", ".")
    if "." in a + b and a != b:
        return out + ["variable arguments"]
    if len(a) < len(b):
        out.append("arguments missing")
    same = lambda a, b: all(x == y or {x, y} <= {"p", "w", "8"} for x, y in zip(a, b))
    if not same(a, b):
        pick = lambda s: ([x for x in s if x not in "fd"], [x for x in s if x in "fd"])
        # macOS and Linux count numbers and floats separately, as the EE does; Windows does not
        out.append("order" if all(same(x, y) for x, y in zip(pick(a), pick(b))) else "argument")
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("decomp")
    p.add_argument("--scan", required=True)
    p.add_argument("--all", action="store_true")
    a = p.parse_args()
    os.chdir(ROOT)
    units, names = overlay_units.load(a.decomp)
    scans = g.scan([u.src for u in units] + [g.HEADER], a.scan)["files"]
    game = g.scan(sorted(f for d in ("src/game", "port/platform", "port/libm") for f in glob.glob(d + "/**/*.c", recursive=True) if not f.endswith(".inc.c")), g.GAME)["files"]
    defined = {}
    for f, s in game.items():
        for name, (label, body, static, sig, where) in s["functions"].items():
            if body and not static:
                defined[label] = sig, where
    placed = collections.defaultdict(dict)
    for u in units:
        fs = scans[u.src]["functions"]
        for number, spots in u.spots.items():
            for start, end, symbols in spots:
                for offset, name in u.functions:
                    if name in fs and fs[name][1]:
                        placed[number].setdefault(start + offset, (fs[name][3], fs[name][4], name))
    found = collections.defaultdict(set)
    data = collections.defaultdict(set)
    for u in units:
        for name, (label, body, static, sig, where) in scans[u.src]["functions"].items():
            if body or label not in u.undefined:
                continue
            for number, spots in u.spots.items():
                for start, end, symbols in spots:
                    at = symbols.get(label)
                    if at is None or at < overlay_units.BASE:
                        d = defined.get(label) or defined.get(names.get(label))
                        if d and (a.all and d[0] != sig or wrong(sig, d[0])):
                            found[where, name, sig, *d].add(number)
                    elif at in placed[number]:
                        d = placed[number][at]
                        if a.all and d[0] != sig or wrong(sig, d[0]):
                            found[where, name, sig, *d[:2]].add(number)
                    else:
                        data[where, name].add((number, hex(at)))
    for (where, name, sig, other, there), numbers in sorted(found.items()):
        print(f"{where}: {name} {sig}  but {other} at {there}: {', '.join(wrong(sig, other))}  [{len(numbers)} overlays, {min(numbers)}]")
    for (where, name), numbers in sorted(data.items()):
        print(f"{where}: {name} is no function in {len(numbers)} overlays, {min(numbers)}")


if __name__ == "__main__":
    main()
