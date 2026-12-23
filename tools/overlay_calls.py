#!/usr/bin/env python3
"""Lists calls between the overlays' C files whose prototype disagrees with the function that is called.

usage: python3 tools/overlay_calls.py PATH_TO_DECOMP

The C files are compiled one by one, and the PS2 passes addresses and numbers alike, so nothing else notices this. (Calls into the
game are checked by tools/gen_overlays.py, which sees both prototypes.) In every overlay, the function at the address that a file
binds is compared with the file's declaration. Shapes: P address, I number, F float, ? anything else. Reported are

    args     an address passed as a number or the other way round: it is cut to 32 bits
    few      missing arguments, which the original leaves in their registers
    order    numbers and floats in another order: they have registers of their own on the PS2, on Linux and on macOS, but not on Windows
    result   the result of a function that returns none, or an address as a number"""
import collections, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import overlay_units

FUNCTION = re.compile(r"(?:^|[;}\n])\s*((?:extern\s+|static\s+)?(?:struct\s+)?\w[\w\s]*?[\s*]+)(\w+)\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)\s*([;{])")
KEYWORDS = ("if", "while", "for", "switch", "return")
Shape = collections.namedtuple("Shape", "args result used")


def kind(parameter):
    parameter = parameter.strip()
    if parameter in ("void", ""):
        return ""
    if "*" in parameter or "[" in parameter:
        return "P"
    if re.search(r"\b(float|double)\b", parameter):
        return "F"
    if re.search(r"\b(int|[su](8|16|32|64)|char|short|long|unsigned|signed)\b", parameter):
        return "I"
    return "?"


def split(arguments):
    out, depth, at = [], 0, 0
    for i, c in enumerate(arguments):
        depth += (c == "(") - (c == ")")
        if c == "," and depth == 0:
            out.append(arguments[at:i])
            at = i + 1
    return out + [arguments[at:]]


def read(path):
    """({defined function: Shape}, {declared function: Shape}) of a file"""
    if not os.path.exists(path):
        return {}, {}
    text = re.sub(r"^#.*$", "", open(path, encoding="latin-1").read(), flags=re.M)
    body = re.sub(r"extern[^;]*;", "", text)
    out = {}, {}
    for m in FUNCTION.finditer(text):
        result, name, arguments, end = m.groups()
        if name in KEYWORDS or "return" in result or "typedef" in result:
            continue
        result = re.sub(r"\b(extern|static|__inline__|inline)\b", "", result).strip()
        used = end == ";" and re.search(r"(=|return|\(|,|!|&&|\|\|)\s*(\([^()]*\)\s*)?%s\(" % name, body)
        out[end == ";"][name] = Shape("".join(kind(x) for x in split(arguments)) + ("." if "..." in arguments else ""), result, bool(used))
    return out


def problems(declared, defined):
    pairs = list(zip(declared.args, defined.args))
    if any({a, b} == {"P", "I"} for a, b in pairs):
        yield "args"
    if len(declared.args) < len(defined.args) and "." not in defined.args:
        yield "few"
    if any("F" in (a, b) and a != b and "?" not in (a, b) and "." not in (a, b) for a, b in pairs):
        yield "order"
    if declared.used and declared.result != "void" and (defined.result == "void" or ("*" in declared.result) != ("*" in defined.result)):
        yield "result"


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    units, _ = overlay_units.load(sys.argv[1])
    files = {u.src: read(os.path.join(ROOT, u.src.replace("overlays/group11/", "port/overlays/code/"))) for u in units}
    at = collections.defaultdict(dict)
    for u in units:
        for overlay, spots in u.spots.items():
            for start, _, _ in spots:
                for offset, name in u.functions:
                    at[overlay][start + offset] = (u.src, name)
    found = collections.defaultdict(set)
    for u in units:
        for overlay, spots in u.spots.items():
            for _, _, symbols in spots:
                for name, address in symbols.items():
                    declared = files[u.src][1].get(name)
                    source, function = at[overlay].get(address, (None, None))
                    defined = files.get(source, ({}, {}))[0].get(function)
                    if declared and defined:
                        for p in problems(declared, defined):
                            found[p, u.src, name, declared.args, source, function, defined.args, declared.result, defined.result].add(overlay)
    for (p, file, name, a, source, function, b, r, q), overlays in sorted(found.items()):
        print(f"{p:6} {file}: {r} {name}({a}), but {source}: {q} {function}({b}) in {', '.join(map(str, sorted(overlays)))}")
    print(f"{len(found)} calls")


if __name__ == "__main__":
    main()
