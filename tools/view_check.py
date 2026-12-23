#!/usr/bin/env python3
"""List pointer casts between two structures that lie over each other on the PS2 but not on a 64-bit host (uses libclang).

usage: python3 tools/view_check.py [--skip FILE] [SOURCE...]        (default: all of src/game)

The decomp sees many objects through several structures. If one of them holds pointers and the other has a number or padding in
that place, their later members no longer meet. "size" means that all members agree, but not the length, so an array of them
cannot be walked. A cast from bytes or void shows no source type and is not checked. --skip as in tools/size_check.py."""
import argparse, glob, os, sys
from concurrent.futures import ProcessPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import ctypes_scan
from gen_data import Layouts, Object


def scan(path, target):
    c = ctypes_scan.load()
    s = ctypes_scan.Scanner(c, ROOT)
    k, t = c.CursorKind, c.TypeKind
    tu = c.Index.create().parse(os.path.join(ROOT, path), args=ctypes_scan.FLAGS + ["--target=" + target])
    out = {}
    for d in tu.cursor.get_children():
        if d.kind != k.FUNCTION_DECL or not d.is_definition():
            continue
        for x in d.walk_preorder():
            if x.kind != k.CSTYLE_CAST_EXPR or x.type.get_canonical().kind != t.POINTER:
                continue
            v = [y for y in x.get_children() if y.kind.is_expression()][-1:]
            while v and v[0].kind in (k.UNEXPOSED_EXPR, k.PAREN_EXPR, k.CSTYLE_CAST_EXPR):
                inner = [y for y in v[0].get_children() if y.kind.is_expression()]
                if len(inner) != 1:
                    break
                v = inner
            if not v:
                continue
            source = v[0].type.get_canonical()
            if source.kind == t.POINTER:
                source = source.get_pointee()
            elif source.kind in (t.CONSTANTARRAY, t.INCOMPLETEARRAY):
                source = source.element_type
            else:
                continue
            out[s.where(x)] = (d.spelling, s.type(source), s.type(x.type.get_canonical().get_pointee()))
    return out, s.records


def one(path):
    os.chdir(ROOT)
    sys.setrecursionlimit(10000)
    casts, ee = scan(path, ctypes_scan.EE)
    host = scan(path, ctypes_scan.HOSTS[0])[1]
    l, rows = Layouts(ee, host), []
    for where, (function, a, b) in casts.items():
        if a == b or not (l.wide(a) or l.wide(b)) or "r" not in (a[0], b[0]) or not l.size(a) or not l.size(b) or min(l.size(a), l.size(b)) == 1:
            continue
        try:
            n = max((l.size(b) + l.size(a) - 1) // l.size(a), 1) if a[0] != "r" else 1
            _, why = Object(l, "", 0, ["a", n, a]).alias(0, list(l.view(b)), 0)
        except (ValueError, KeyError) as e:
            why = repr(e)
        if not why and l.size(a) == l.size(b) and l.size(a, True) != l.size(b, True):
            why = "size"
        if why and why.startswith("no member"):
            continue
        if why:
            rows.append((*where.split(":")[:2], function, f"{l.text(a)} as {l.text(b)}: {why}"))
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--skip")
    ap.add_argument("files", nargs="*")
    a = ap.parse_args()
    os.chdir(ROOT)
    files = a.files or sorted(f for f in glob.glob("src/game/**/*.c", recursive=True) if not f.endswith(".inc.c"))
    skip = {x.strip() for x in open(a.skip)} if a.skip else set()
    with ProcessPoolExecutor(6) as pool:
        out = sorted({r for rs in pool.map(one, files, chunksize=2) for r in rs}, key=lambda r: (r[0], int(r[1]), r[3]))
    out = [r for r in out if f"{r[0]}: {r[2]}: {r[3]}" not in skip]
    for path, line, function, text in out:
        print(f"{path}:{line}: {function}: {text}")
    return 1 if out else 0


if __name__ == "__main__":
    sys.exit(main())
