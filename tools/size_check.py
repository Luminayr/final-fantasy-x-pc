#!/usr/bin/env python3
"""List places where the source still uses the PS2 size or layout of a structure that holds pointers (uses libclang).

usage: python3 tools/size_check.py [--skip FILE] [SOURCE...]        (default: all of src/game)

A type counts if its size, or the size of its parts, differs between the EE and a 64-bit host. Reported are
  alloc    the result of a call with a number that fits the size on the EE is stored in a pointer to such a type
  call     a pointer to such a type is passed together with a number that is a multiple of its size on the EE
  offset   a cast of such a pointer to bytes or numbers, plus or indexed by a number
  bytes    a variable that points to bytes or numbers starts as such a pointer
  stride   bytes counted by a number become a pointer to such a type
It cannot know what a number means, so some reports are harmless. --skip names a file with reports that have been checked, as
lines "path: function: kind: text"."""
import argparse, glob, os, re, sys
from concurrent.futures import ProcessPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import ctypes_scan


class Checker:
    def __init__(self, c, ee, host, path):
        self.c, self.path, self.out = c, path, []
        self.k, self.t = c.CursorKind, c.TypeKind
        self.ee = {}
        for d in ee.cursor.walk_preorder():
            if d.kind in (self.k.STRUCT_DECL, self.k.UNION_DECL) and d.is_definition():
                self.ee[self.where(d)] = (d.type.get_size(), [f.get_field_offsetof() // 8 for f in d.type.get_fields()])
        self.host = host

    def where(self, d):
        return d.location.file.name if d.location.file else "", d.location.line, d.location.column

    def record(self, t):
        t = t.get_canonical()
        while t.kind in (self.t.CONSTANTARRAY, self.t.INCOMPLETEARRAY):
            t = t.element_type.get_canonical()
        return t

    def wide(self, t):
        """EE size of the type if the host's differs, else 0"""
        t = self.record(t)
        if t.kind == self.t.POINTER:
            return 4
        if t.kind != self.t.RECORD or t.get_size() <= 0:
            return 0
        size, offsets = self.ee.get(self.where(t.get_declaration().get_definition() or t.get_declaration()), (0, 0))
        same = size == t.get_size() and offsets == [f.get_field_offsetof() // 8 for f in t.get_fields()]
        return 0 if same or not size else size

    def strip(self, x):
        while x.kind in (self.k.UNEXPOSED_EXPR, self.k.PAREN_EXPR, self.k.CSTYLE_CAST_EXPR):
            inner = [y for y in x.get_children() if y.kind.is_expression()]
            if len(inner) != 1:
                break
            x = inner[0]
        return x

    def pointee(self, x):
        t = x.type.get_canonical()
        if t.kind == self.t.POINTER:
            return t.get_pointee()
        return t.element_type if t.kind in (self.t.CONSTANTARRAY, self.t.INCOMPLETEARRAY) else None

    def numbers(self, x):
        """Literals in an expression that has no sizeof, without those that select a member or an element"""
        if x.kind == self.k.INTEGER_LITERAL:
            s = next(iter(x.get_tokens()), None)
            try:
                return [int(re.sub(r"[uUlL]+$", "", s.spelling), 0)]
            except (ValueError, AttributeError):
                return []
        if x.kind in (self.k.CALL_EXPR, self.k.MEMBER_REF_EXPR, self.k.ARRAY_SUBSCRIPT_EXPR):
            return []
        if any(y.kind == self.k.CXX_UNARY_EXPR for y in x.walk_preorder()):      # sizeof
            return []
        return [n for y in x.get_children() for n in self.numbers(y)]

    def report(self, x, kind, function):
        f, line, _ = self.where(x)
        text = open(f, "rb").read()[x.extent.start.offset:x.extent.end.offset].decode("utf-8", "replace") if f else ""
        self.out.append((os.path.relpath(f, ROOT), line, function, kind, re.sub(r"\s+", " ", text)[:200]))

    def stored(self, target, value, x, function):
        size = self.wide(target.get_pointee()) if target.kind == self.t.POINTER else 0
        value = self.strip(value)
        if size and value.kind == self.k.CALL_EXPR:
            for a in value.get_arguments():
                if any(n >= size and n % size == 0 for n in self.numbers(a)):
                    return self.report(x, "alloc", function)
        if size and value.kind == self.k.BINARY_OPERATOR:
            self.arithmetic(value, size, x, function)

    def bytes(self, target, value, x, function):
        p = self.pointee(self.strip(value))
        if p is not None and self.wide(p) > 4 and self.record(p).kind == self.t.RECORD and \
                self.record(target).kind not in (self.t.RECORD, self.t.POINTER, self.t.VOID):
            self.report(x, "bytes", function)

    def arithmetic(self, x, size, whole, function):
        a, b = [y for y in x.get_children()][:2]
        p = self.pointee(a)
        if p is not None and self.record(p).get_size() == 1 and any(n >= size and n % size == 0 for n in self.numbers(b)):
            self.report(whole, "stride", function)

    def visit(self, x, function):
        k = self.k
        if x.kind == k.BINARY_OPERATOR:
            c = list(x.get_children())
            if len(c) == 2 and x.type.get_canonical().kind == self.t.POINTER and "=" in [t.spelling for t in x.get_tokens()]:
                self.bytes(x.type.get_canonical().get_pointee(), c[1], x, function)
                self.stored(x.type.get_canonical(), c[1], x, function)
            if len(c) == 2 and x.type.get_canonical().kind == self.t.POINTER and self.pointee(c[0]) is not None:
                self.offset(c[0], c[1], x, function)
        elif x.kind == k.VAR_DECL:
            c = [y for y in x.get_children() if y.kind.is_expression()]
            if c and x.type.get_canonical().kind == self.t.POINTER:
                self.bytes(x.type.get_canonical().get_pointee(), c[-1], x, function)
                self.stored(x.type.get_canonical(), c[-1], x, function)
        elif x.kind == k.CALL_EXPR:
            args = list(x.get_arguments())
            for a in args:
                p = self.pointee(self.strip(a))
                size = self.wide(p) if p is not None else 0
                s = self.strip(a)
                if s.kind == k.UNARY_OPERATOR and p is not None:
                    size = self.wide(p)
                if size > 4 and any(n >= size and n % size == 0 for b in args if self.pointee(b) is None for n in self.numbers(b)):
                    self.report(x, "call", function)
                    break
        elif x.kind == k.ARRAY_SUBSCRIPT_EXPR:
            c = list(x.get_children())
            if len(c) == 2:
                self.offset(c[0], c[1], x, function)
        elif x.kind == k.CSTYLE_CAST_EXPR and x.type.get_canonical().kind == self.t.POINTER:
            size = self.wide(x.type.get_canonical().get_pointee())
            v = self.strip(x)
            if size > 4 and v.kind == k.BINARY_OPERATOR:
                self.arithmetic(v, size, x, function)

    def offset(self, base, index, x, function):
        """((T *)p)[n], (T *)p + n where p points to a wide structure"""
        s = self.strip(base)
        if s == base or s.kind == self.k.CALL_EXPR and False:
            return
        p, q = self.pointee(s), self.pointee(base)
        if p is None or q is None or self.wide(p) <= 4 or self.record(p).kind != self.t.RECORD:
            return
        if self.record(p).get_declaration() == self.record(q).get_declaration():
            return
        if any(n > 0 for n in self.numbers(index)):
            self.report(x, "offset", function)

    def run(self):
        for d in self.host.cursor.get_children():
            f = d.location.file.name if d.location.file else ""
            if d.kind == self.k.FUNCTION_DECL and d.is_definition():
                for x in d.walk_preorder():
                    self.visit(x, d.spelling)
        return self.out


def one(path):
    os.chdir(ROOT)
    c = ctypes_scan.load()
    sys.setrecursionlimit(10000)
    index = c.Index.create()
    parse = lambda t: index.parse(os.path.join(ROOT, path), args=ctypes_scan.FLAGS + ["--target=" + t])
    try:
        return Checker(c, parse(ctypes_scan.EE), parse(ctypes_scan.HOSTS[0]), path).run()
    except Exception as e:
        return [(path, 0, "", "error", repr(e))]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--skip")
    ap.add_argument("files", nargs="*")
    a = ap.parse_args()
    os.chdir(ROOT)
    files = a.files or sorted(f for f in glob.glob("src/game/**/*.c", recursive=True) if not f.endswith(".inc.c"))
    skip = {l.strip() for l in open(a.skip)} if a.skip else set()
    with ProcessPoolExecutor(6) as pool:
        out = sorted({r for rs in pool.map(one, files, chunksize=2) for r in rs})
    out = [r for r in out if f"{r[0]}: {r[2]}: {r[3]}: {r[4]}" not in skip]
    for path, line, function, kind, text in out:
        print(f"{path}:{line}: {function}: {kind}: {text}")
    return 1 if out else 0


if __name__ == "__main__":
    sys.exit(main())
