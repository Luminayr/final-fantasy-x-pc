#!/usr/bin/env python3
"""List structures whose members are not where their names say, on a 64-bit host (uses libclang).

usage: python3 tools/name_offset_check.py [SOURCE...]        (default: all of src/game)

Many members are named after their offset on the PS2: w687B8, padB0. A structure with pointers moves them, which is right if
all code uses that structure. It is wrong if the structure is a view of an object that is also seen in another way, or of
data from the disc. Output: file, line, name, members in place, members moved, the first moved one and where it is."""
import glob, os, re, sys
from concurrent.futures import ProcessPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import ctypes_scan

NAME = re.compile(r"^(?:[a-z]{1,3}|pad_?|pkt)([0-9A-F]{2,})$")


def scan(path):
    c = ctypes_scan.load()
    k = c.CursorKind
    tu = c.Index.create().parse(os.path.join(ROOT, path), args=ctypes_scan.FLAGS + ["--target=arm64-apple-macos13"])
    out = set()
    for d in tu.cursor.walk_preorder():
        if d.kind != k.STRUCT_DECL or not d.is_definition():
            continue
        members = [(f.spelling, d.type.get_offset(f.spelling) // 8, NAME.match(f.spelling))
                   for f in d.get_children() if f.kind == k.FIELD_DECL]
        named = [(name, at, int(m[1], 16)) for name, at, m in members if m]
        moved = [x for x in named if x[1] != x[2]]
        if moved and len(named) - len(moved) >= 2:
            out.add((os.path.relpath(d.location.file.name, ROOT), d.location.line, d.spelling, len(named) - len(moved),
                     len(moved), moved[0][0], hex(moved[0][1])))
    return out


def main():
    os.chdir(ROOT)
    files = sys.argv[1:] or glob.glob("src/game/**/*.c", recursive=True)
    found = set()
    with ProcessPoolExecutor(6) as pool:
        for part in pool.map(scan, files):
            found |= part
    for row in sorted(found):
        print(*row)


if __name__ == "__main__":
    main()
