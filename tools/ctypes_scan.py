"""C types of all variables that the game declares, with their layout for a compiler target (uses libclang).

scan(root, files, target) returns {"vars": [...], "records": {...}, "casts": {place: [variable, type]}}. A type is a list:
  ["n", size, kind]    number: kind is i, u, f, w (uptr and sptr, as wide as a pointer), or d for a disc word (DISC_WORD, a
                       32-bit word that holds an address)
  ["p", pointee]       pointer; the pointee is a type, or ["x", text] for void, functions and incomplete types
  ["a", count, type]   array; count is -1 for []
  ["r", id]            struct or union, described in records[id]
"""
import glob, os, re, sys
from concurrent.futures import ProcessPoolExecutor

EE = "mips64el-linux-gnuabin32"      # 32-bit pointers, 64-bit long long with 8-byte alignment, 128-bit integers: as the EE
HOSTS = ["arm64-apple-macos13", "aarch64-linux-gnu", "x86_64-linux-gnu", "x86_64-pc-windows-msvc"]
FLAGS = ["-std=gnu89", "-fsigned-char", "-fno-builtin", "-w", "-Wno-return-mismatch", "-ferror-limit=0", "-Iport/include", "-Iinclude", "-Ioverlays", "-Isrc"]


def load():
    try:
        import clang.cindex as c
    except ImportError:
        found = sorted(glob.glob("/opt/homebrew/opt/llvm*/lib/python*/site-packages") + glob.glob("/usr/lib/llvm-*/lib/python*/site-packages"))
        if not found:
            sys.exit("needs libclang: pip install libclang")
        sys.path.append(found[-1])
        import clang.cindex as c
        c.Config.set_library_path(os.path.join(found[-1].split("/lib/python")[0], "lib"))
    return c


class Scanner:
    def __init__(self, c, root):
        self.c, self.root, self.records, self.vars, self.casts = c, root, {}, {}, {}
        k = c.TypeKind
        self.signed = {k.CHAR_S, k.SCHAR, k.SHORT, k.INT, k.LONG, k.LONGLONG, k.INT128, k.ENUM}
        self.unsigned = {k.CHAR_U, k.UCHAR, k.USHORT, k.UINT, k.ULONG, k.ULONGLONG, k.UINT128, k.BOOL}
        self.floats = {k.FLOAT, k.DOUBLE}
        self.functions = {k.FUNCTIONPROTO, k.FUNCTIONNOPROTO}

    def where(self, cursor):
        l = cursor.location
        return f"{os.path.relpath(l.file.name, self.root) if l.file else '?'}:{l.line}:{l.column}"

    def type(self, t, pointee=False):
        k = self.c.TypeKind
        while t.kind in (k.TYPEDEF, k.ELABORATED):
            if t.kind == k.TYPEDEF and t.get_declaration().spelling in ("ffx_disc_word", "EePtr", "uptr", "sptr"):
                return ["n", t.get_size(), {"f": "d", "E": "d", "u": "w", "s": "w"}[t.get_declaration().spelling[0]]]
            t = t.get_named_type() if t.kind == k.ELABORATED else t.get_declaration().underlying_typedef_type
        if t.kind == k.POINTER:
            return ["p", self.type(t.get_pointee(), True)]
        if t.kind == k.CONSTANTARRAY:
            return ["a", t.element_count, self.type(t.element_type)]
        if t.kind == k.INCOMPLETEARRAY:
            return ["a", -1, self.type(t.element_type)]
        if t.kind in self.signed:
            return ["n", t.get_size(), "i"]
        if t.kind in self.unsigned:
            return ["n", t.get_size(), "u"]
        if t.kind in self.floats:
            return ["n", t.get_size(), "f"]
        if t.kind == k.RECORD:
            d = t.get_declaration()
            d = d.get_definition() or d
            if t.get_size() < 0:
                return ["x", t.spelling]
            return ["r", self.record(d, t)]
        if t.kind in self.functions:
            return ["x", "()"]
        return ["x", t.get_canonical().spelling]

    def record(self, d, t):
        id = self.where(d)
        if id in self.records:
            return id
        r = self.records[id] = {"name": t.spelling.split(" (")[0], "union": d.kind == self.c.CursorKind.UNION_DECL, "size": t.get_size(),
                                "align": t.get_align(), "fields": []}
        for f in t.get_fields():
            r["fields"].append([f.spelling, f.get_field_offsetof(), self.type(f.type), f.get_bitfield_width() if f.is_bitfield() else 0])
        return id

    def var(self, v, local=False):
        ck, sc = self.c.CursorKind, self.c.StorageClass
        if v.storage_class not in (sc.EXTERN, sc.NONE):
            return
        label = next((x.spelling for x in v.get_children() if x.kind == ck.ASM_LABEL_ATTR), v.spelling).removeprefix("_") \
            if any(x.kind == ck.ASM_LABEL_ATTR for x in v.get_children()) and self.prefix else \
            next((x.spelling for x in v.get_children() if x.kind == ck.ASM_LABEL_ATTR), v.spelling)
        self.vars.setdefault((label, self.where(v)), [label, self.where(v), v.type.spelling, self.type(v.type), max(v.type.get_align(), 1),
                                                      v.storage_class == sc.EXTERN, v.spelling, local, self.path])

    def cast(self, x):
        """Note a cast of a global variable or its address to a pointer: the variable is then used as that type."""
        ck, v, taken = self.c.CursorKind, x, False
        while v.kind != ck.DECL_REF_EXPR:
            inner = [y for y in v.get_children() if y.kind.is_expression()]
            if len(inner) != 1 or v.kind not in (ck.CSTYLE_CAST_EXPR, ck.UNEXPOSED_EXPR, ck.PAREN_EXPR, ck.UNARY_OPERATOR):
                return
            taken |= v.kind == ck.UNARY_OPERATOR
            v = inner[0]
        d = v.referenced
        if d and d.kind == ck.VAR_DECL and d.storage_class == self.c.StorageClass.EXTERN and \
                (taken or d.type.get_canonical().kind in (self.c.TypeKind.CONSTANTARRAY, self.c.TypeKind.INCOMPLETEARRAY)):
            self.casts[self.where(x)] = [d.spelling, self.type(x.type.get_pointee(), True)]

    def file(self, tu, path):
        ck, self.path = self.c.CursorKind, path
        for d in tu.cursor.get_children():
            if d.kind == ck.VAR_DECL:
                self.var(d)
            elif d.kind == ck.FUNCTION_DECL and d.is_definition():
                text = self.text(d.location.file.name)[d.extent.start.offset:d.extent.end.offset]
                if re.search(rb"\bextern\b", text):
                    for x in d.walk_preorder():
                        if x.kind == ck.VAR_DECL and x.storage_class == self.c.StorageClass.EXTERN:
                            self.var(x, True)
                if self.want_casts and d.location.file.name.endswith(path):
                    for x in d.walk_preorder():
                        if x.kind == ck.CSTYLE_CAST_EXPR and x.type.kind == self.c.TypeKind.POINTER:
                            self.cast(x)

    def text(self, name, cache={}):
        if name not in cache:
            cache[name] = open(name, "rb").read()
        return cache[name]


def one(args):
    root, files, target = args
    os.chdir(root)
    c = load()
    s = Scanner(c, root)
    s.prefix, s.want_casts = "apple" in target, target in (EE, HOSTS[0])
    index = c.Index.create()
    disc = os.path.join(root, "include/ffx/disc_ptr.h")
    text = open(disc).read().replace("#define DISC_WORD(type) u32", "typedef u32 ffx_disc_word;\n#define DISC_WORD(type) ffx_disc_word")
    assert "ffx_disc_word" in text
    errors = []
    for f in files:
        tu = index.parse(os.path.join(root, f), args=FLAGS + ["--target=" + target], unsaved_files=[(disc, text)])
        errors += [f"{f}: {d.spelling}" for d in tu.diagnostics if d.severity >= 3]
        s.file(tu, f)
    return list(s.vars.values()), s.records, s.casts, errors


def scan(root, files, target, jobs=6):
    root = os.path.realpath(root)
    parts = [files[i::jobs * 2] for i in range(jobs * 2)]
    out, records, casts, errors = {}, {}, {}, []
    with ProcessPoolExecutor(jobs) as pool:
        for v, r, k, e in pool.map(one, [(root, p, target) for p in parts if p]):
            out.update({(x[0], x[1]): x for x in v})
            records.update(r)
            casts.update(k)
            errors += e
    return {"vars": sorted(out.values(), key=lambda x: (x[0], x[1])), "records": records, "casts": casts, "errors": errors}
