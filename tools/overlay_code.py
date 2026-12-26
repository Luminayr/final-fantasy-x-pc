"""Rewrites a C file of an effect overlay for a host with 64-bit pointers. Used by tools/gen_overlays.py; docs/OVERLAYS.md has the idea.

An overlay's memory keeps the PS2 layout: every pointer in a structure, an array or a variable of the overlay is a 32-bit word,
EePtr, with the PS2 address. Only what the original keeps in registers (parameters, plain local variables, results) is a host
pointer. So the overlay's data needs no conversion, and offsets, strides, unions and different views of one object all stay right.

translate() parses the preprocessed file with libclang and changes, by type:
  declarations       a pointer in memory becomes EePtr, `T **p` becomes `EePtr *p`, uptr becomes u32
  reads and writes   EE_GET(type, word) and EE_PUT(pointer), port/include/overlay_unit.h
  casts              between pointers and integers, also implicit ones: the integer is the PS2 address
What the resident program owns (its variables, and structures of include/) keeps the host's layout. Structures of include/ that
both sides share declare their pointers with EE_PTR."""
import itertools, os, re

import ctypes_scan

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FLAGS = [f for f in ctypes_scan.FLAGS if f != "-w"] + ["-Wno-everything", "--target=aarch64-linux-gnu", "-DFFX_PARSE", '-DOVERLAY_SYMBOL(x)="@" x']


class Problem(Exception):
    pass


# Pointer variables of the resident program that are 32-bit words there too (EE_PTR)
WORDS = {"g_OpusPools", "g_OpusOverlayPool", "g_OpusOverlayOef2Hdr", "g_PppCurrentHeapMgr", "g_pppPacketPtr", "g_OpEffectPacketCursor", "g_SgPacketPtr"}


class Unit:
    """`resident`: names that belong to the resident program. `wide`: function -> signature (gen_overlays.signature) of the
    resident functions. Where a file declares an address as a number or the other way round, the call converts it."""
    def __init__(self, c, index, path, resident, wide):
        self.c, self.path, self.resident, self.wide = c, path, resident - WORDS, wide
        self.notes = []
        self.read(index)

    # reading ----------------------------------------------------------------------------------------------------------------------

    def read(self, index):
        tu = index.parse(self.path, args=FLAGS, options=0)
        self.check(tu)
        import subprocess
        text = subprocess.run([CLANG, "-E", *FLAGS, self.path], capture_output=True, check=True, cwd=ROOT).stdout
        out, self.origin, self.includes = [], [], []
        name, stack = self.path, []
        for line in text.split(b"\n"):
            m = re.match(rb'# \d+ "([^"]*)"((?: \d)*)', line)
            if m:
                new, flags = m[1].decode(), m[2].split()
                if b"1" in flags:
                    if self.own(name) and not self.own(new) and not new.startswith("<"):
                        self.includes.append(os.path.relpath(os.path.join(ROOT, new), ROOT))
                name = new
                line = b""
            out.append(line)
            self.origin.append(self.own(name))
        self.text = b"\n".join(out)
        self.starts = [0]
        for line in out:
            self.starts.append(self.starts[-1] + len(line) + 1)
        virtual = os.path.join(ROOT, "unit.c")
        self.tu = index.parse(virtual, args=FLAGS, unsaved_files=[(virtual, self.text.decode("utf-8", "surrogateescape"))])
        self.check(self.tu)

    def check(self, tu):
        bad = [d for d in tu.diagnostics if d.severity >= 3 and "incompatible" not in d.spelling]
        if bad:
            raise Problem(f"{self.path}: {bad[0].spelling}")

    @staticmethod
    def own(name):
        return os.path.relpath(os.path.join(ROOT, name), ROOT).startswith("overlays")

    def own_decl(self, d):
        import bisect
        line = bisect.bisect_right(self.starts, d.extent.start.offset) - 1
        return self.origin[line]

    def src(self, a, b):
        return self.text[a:b].decode()

    def fail(self, x, why):
        raise Problem(f"{self.path}: {why}: {self.src(x.extent.start.offset, x.extent.end.offset)[:160]!r}")

    # types ------------------------------------------------------------------------------------------------------------------------

    def step(self, t):
        """Remove one layer of a typedef or of an elaborated name."""
        k = self.c.TypeKind
        if t.kind == k.ELABORATED:
            return t.get_named_type()
        if t.kind == k.TYPEDEF:
            return t.get_declaration().underlying_typedef_type
        return None

    def name(self, t):
        """uptr or sptr, whatever typedefs lie above it"""
        while t is not None:
            if t.kind == self.c.TypeKind.TYPEDEF and t.get_declaration().spelling in ("uptr", "sptr"):
                return t.get_declaration().spelling
            t = self.step(t)

    def touched(self, t):
        """Does a declaration of this type change?"""
        k = self.c.TypeKind
        if self.name(t):
            return True
        x = t.get_canonical()
        if x.kind == k.POINTER:
            return True
        if x.kind in (k.CONSTANTARRAY, k.INCOMPLETEARRAY, k.VARIABLEARRAY):
            u = t
            while u.kind not in (k.CONSTANTARRAY, k.INCOMPLETEARRAY, k.VARIABLEARRAY):
                u = self.step(u)
            return self.touched(u.element_type)
        return False

    @staticmethod
    def quals(t):
        return ("const " if t.is_const_qualified() else "") + ("volatile " if t.is_volatile_qualified() else "")

    def decl(self, t, inner, memory, native=False):
        """C text that declares `inner` with this type. memory: it lies in memory of the overlay."""
        k = self.c.TypeKind
        q = self.quals(t)
        if t.spelling.startswith(("typeof", "__typeof")):
            t = t.get_canonical()
        n = self.name(t)
        if n and not native:
            return f"{q}{'u32' if n == 'uptr' else 's32'} {inner}"
        x = t.get_canonical()
        plain = not self.touched(t) or native
        if plain and x.kind not in (k.FUNCTIONPROTO, k.FUNCTIONNOPROTO) and t.kind in (k.TYPEDEF, k.ELABORATED, k.RECORD, k.ENUM):
            return f"{self.record_name(t)} {inner}"
        if t.kind in (k.TYPEDEF, k.ELABORATED):
            u = self.step(t)
            if not memory and t.kind == k.TYPEDEF and x.kind == k.POINTER:
                return f"{t.spelling} {inner}"
            more = "".join(w for w in (self.quals(t),) if w and w not in self.quals(u))
            if more and x.kind in (k.POINTER,):
                return self.pointer(u, inner, memory, native, self.quals(t))
            return more + self.decl(u, inner, memory, native)
        if t.kind == k.POINTER:
            return self.pointer(t, inner, memory, native, q)
        if t.kind in (k.CONSTANTARRAY, k.INCOMPLETEARRAY):
            size = str(t.element_count) if t.kind == k.CONSTANTARRAY else ""
            return self.decl(t.element_type, f"{inner}[{size}]", True, native)
        if t.kind in (k.FUNCTIONPROTO, k.FUNCTIONNOPROTO):
            return self.decl(t.get_result(), f"{inner}({self.arguments(t, native)})", False, native)
        return f"{t.spelling} {inner}"

    def pointer(self, t, inner, memory, native, q):
        k = self.c.TypeKind
        if memory and not native:
            return f"{q}EePtr {inner}"
        p = t.get_pointee()
        body = "*" + q + inner
        u = p
        while self.step(u) is not None and not (u.kind == k.TYPEDEF and u.get_canonical().kind in (k.FUNCTIONPROTO, k.FUNCTIONNOPROTO)):
            u = self.step(u)
        if u.kind == k.TYPEDEF:
            return f"{u.spelling} {body}"
        if p.get_canonical().kind in (k.FUNCTIONPROTO, k.FUNCTIONNOPROTO, k.CONSTANTARRAY, k.INCOMPLETEARRAY) and \
                not (p.kind in (k.TYPEDEF, k.ELABORATED) and not self.touched(p)):
            body = f"({body})"
        return self.decl(p, body, True, native)

    def arguments(self, t, native):
        if t.kind == self.c.TypeKind.FUNCTIONNOPROTO:
            return ""
        a = [self.decl(x, "", False, native).strip() for x in t.argument_types()]
        return ", ".join(a + ["..."] * t.is_function_variadic()) or "void"

    def record_name(self, t):
        s = t.spelling
        if "unnamed" in s or "anonymous" in s:
            d = t.get_declaration()
            q = self.quals(t)
            return f"{q}{'union' if d.kind == self.c.CursorKind.UNION_DECL else 'struct'} {self.tag(d)}"
        return s

    def tag(self, d):
        """A name for a structure that has none"""
        d = d.get_definition() or d
        self.tags[d.extent.start.offset] = f"Unnamed{d.extent.start.offset}"
        self.unnamed[d.extent.start.offset] = d
        return self.tags[d.extent.start.offset]

    def is_pointer(self, t):
        return t.get_canonical().kind == self.c.TypeKind.POINTER

    def is_integer(self, t):
        k = self.c.TypeKind
        return t.get_canonical().kind in (k.CHAR_S, k.SCHAR, k.SHORT, k.INT, k.LONG, k.LONGLONG, k.INT128, k.ENUM, k.CHAR_U, k.UCHAR, k.USHORT,
                                          k.UINT, k.ULONG, k.ULONGLONG, k.UINT128, k.BOOL)

    def decays(self, t):
        k = self.c.TypeKind
        return t.get_canonical().kind in (k.POINTER, k.CONSTANTARRAY, k.INCOMPLETEARRAY, k.FUNCTIONPROTO, k.FUNCTIONNOPROTO)

    # expressions -------------------------------------------------------------------------------------------------------------------

    def inside(self, x):
        while x.kind == self.c.CursorKind.PAREN_EXPR:
            x = self.kids(x)[0]
        return x

    @staticmethod
    def kids(x):
        return list(x.get_children())

    def is_lvalue(self, x):
        ck = self.c.CursorKind
        x = self.inside(x)
        return x.kind in (ck.DECL_REF_EXPR, ck.MEMBER_REF_EXPR, ck.ARRAY_SUBSCRIPT_EXPR) or \
            x.kind == ck.UNARY_OPERATOR and self.src(x.extent.start.offset, x.extent.start.offset + 1) == "*"

    def is_native(self, x):
        """Does this lvalue lie in memory of the resident program, or in a register?"""
        ck = self.c.CursorKind
        x = self.inside(x)
        if x.kind == ck.UNEXPOSED_EXPR:
            y = self.kids(x)
            return bool(y) and self.is_native(y[0])
        if x.kind == ck.DECL_REF_EXPR:
            d = x.referenced
            if d.kind == ck.PARM_DECL:
                return d.hash not in self.spilled
            if d.kind != ck.VAR_DECL:
                return True
            if self.is_global(d):
                return self.label(d) in self.resident
            if d.hash in self.spilled or d.storage_class == self.c.StorageClass.STATIC:
                return False
            return self.is_pointer(d.type) or not self.touched(d.type)
        if x.kind == ck.MEMBER_REF_EXPR:
            return self.native_field(x.referenced)
        if x.kind == ck.ARRAY_SUBSCRIPT_EXPR or x.kind == ck.UNARY_OPERATOR:
            return self.native_target(self.kids(x)[0])
        if x.kind == ck.CSTYLE_CAST_EXPR:
            return False
        if x.kind == ck.BINARY_OPERATOR:
            return self.is_native(self.kids(x)[0])
        return False

    def native_target(self, x):
        """Does this pointer to a pointer lead to a host pointer?"""
        ck = self.c.CursorKind
        x = self.inside(x)
        if x.kind == ck.UNEXPOSED_EXPR:
            y = self.kids(x)
            return bool(y) and self.native_target(y[0])
        if x.kind == ck.DECL_REF_EXPR:
            d = x.referenced
            return d.kind == ck.VAR_DECL and self.is_global(d) and self.label(d) in self.resident
        if x.kind == ck.MEMBER_REF_EXPR:
            return self.native_field(x.referenced)
        if x.kind == ck.BINARY_OPERATOR:
            return any(self.native_target(y) for y in self.kids(x))
        if x.kind == ck.ARRAY_SUBSCRIPT_EXPR:
            return self.native_target(self.kids(x)[0])
        return False

    def native_field(self, f):
        return f is not None and not self.own_decl(f) and not any(a.spelling == "ee" for a in f.get_children())

    def is_global(self, d):
        return d.semantic_parent is not None and d.semantic_parent.kind == self.c.CursorKind.TRANSLATION_UNIT or \
            d.storage_class == self.c.StorageClass.EXTERN

    def label(self, d):
        return next((x.spelling for x in d.get_children() if x.kind == self.c.CursorKind.ASM_LABEL_ATTR), d.spelling)

    def zero(self, x):
        x = self.inside(x)
        ck = self.c.CursorKind
        if x.kind in (ck.UNEXPOSED_EXPR, ck.CSTYLE_CAST_EXPR):
            y = [z for z in self.kids(x) if z.kind.is_expression()]
            return len(y) == 1 and self.zero(y[0])
        return x.kind == ck.INTEGER_LITERAL and re.fullmatch(r"0[xX]?0*[uUlL]*", self.src(x.extent.start.offset, x.extent.end.offset)) is not None

    def get(self, t, text):
        return f"EE_GET({self.decl(t, '', False).strip()}, {text})"

    def splice(self, x, parts):
        """The text of x with the text of some cursors replaced: [(cursor or (start, end), text)]"""
        out, at = [], x.extent.start.offset
        for y, text in sorted(((p if isinstance(p, tuple) else (p.extent.start.offset, p.extent.end.offset), t) for p, t in parts), key=lambda p: p[0]):
            if y[0] < at:
                self.fail(x, "overlapping parts")
            out += [self.src(at, y[0]), text]
            at = y[1]
        return "".join(out) + self.src(at, x.extent.end.offset)

    def generic(self, x):
        return self.splice(x, [(y, self.render(y)) for y in self.kids(x) if y.extent.end.offset > y.extent.start.offset])

    def render(self, x, dropped=False):
        """Text of an expression or statement. dropped: nobody uses its value."""
        ck = self.c.CursorKind
        k = x.kind
        if k == ck.COMPOUND_STMT:
            return self.splice(x, [(y, self.render(y, True)) for y in self.kids(x)])
        if k == ck.DECL_STMT:
            return self.group(self.kids(x), x)
        if k in (ck.IF_STMT, ck.WHILE_STMT, ck.DO_STMT, ck.FOR_STMT, ck.SWITCH_STMT, ck.CASE_STMT, ck.DEFAULT_STMT, ck.LABEL_STMT):
            return self.statement(x)
        if k == ck.UNEXPOSED_EXPR:
            return self.implicit(x)
        if k == ck.PAREN_EXPR:
            return "(" + self.render(self.kids(x)[0], dropped) + ")"
        if k == ck.BINARY_OPERATOR:
            op = x.binary_operator.name
            a, b = self.kids(x)
            if op == "Assign" and self.is_pointer(a.type) and not self.is_native(a):
                text = f"{self.render(a)} = {self.put(b)}"
                return text if dropped else self.get(a.type, f"({text})")
            if op == "Comma":
                return self.splice(x, [(a, self.render(a, True)), (b, self.render(b, dropped))])
            return self.generic(x)
        if k == ck.COMPOUND_ASSIGNMENT_OPERATOR:
            a, b = self.kids(x)
            if self.is_pointer(a.type) and not self.is_native(a):
                op = self.src(a.extent.end.offset, b.extent.start.offset).strip()[0]
                return self.step_word(a, f"{op} ({self.render(b)})", True)
            return self.generic(x)
        if k == ck.UNARY_OPERATOR:
            y = self.kids(x)[0]
            text = self.src(x.extent.start.offset, x.extent.end.offset)
            before, after = text.startswith(("++", "--")), text.endswith(("++", "--"))
            if (before or after) and self.is_pointer(y.type) and not self.is_native(y) and self.is_lvalue(y) and \
                    (y.extent.start.offset > x.extent.start.offset or y.extent.end.offset < x.extent.end.offset - 1):
                return self.step_word(y, f"{text[0] if before else text[-1]} 1", before or dropped)
            return self.generic(x)
        if k == ck.CSTYLE_CAST_EXPR:
            return self.cast(x)
        if k == ck.CXX_UNARY_EXPR:
            return self.sizeof(x)
        if k == ck.INIT_LIST_EXPR:
            return self.initializer(x)
        if k == ck.CALL_EXPR:
            return self.call(x)
        if k == ck.CONDITIONAL_OPERATOR:
            a, b, d = self.kids(x)
            return self.splice(x, [(a, self.render(a)), (b, self.render(b, dropped)), (d, self.render(d, dropped))])
        return self.generic(x)

    def statement(self, x):
        """Statements with statements inside: the values of those are not used, that of a condition is"""
        ck = self.c.CursorKind
        kids = [y for y in self.kids(x) if y.extent.end.offset > y.extent.start.offset]
        used = set()
        if x.kind in (ck.IF_STMT, ck.WHILE_STMT, ck.SWITCH_STMT, ck.CASE_STMT):
            used = {0}
        elif x.kind == ck.DO_STMT:
            used = {len(kids) - 1}
        elif x.kind == ck.FOR_STMT:
            text = self.src(x.extent.start.offset, x.extent.end.offset)
            for i, y in enumerate(kids[:-1]):      # the condition stands between two semicolons
                before = self.src(x.extent.start.offset, y.extent.start.offset).rstrip()
                after = self.src(y.extent.end.offset, x.extent.end.offset).lstrip()
                if before.endswith(";") and after.startswith(";"):
                    used = {i}
        return self.splice(x, [(y, self.render(y, i not in used)) for i, y in enumerate(kids)])

    def step_word(self, lvalue, change, new):
        """++, += and so on for a pointer in memory"""
        t = self.decl(lvalue.type, "", False).strip()
        return f"EE_STEP{'' if new else '_AFTER'}({t}, {self.render(lvalue)}, {change})"

    def put(self, x):
        """The 32-bit word for a pointer value"""
        y = x
        if self.zero(x):
            return "0"
        while y.kind == self.c.CursorKind.UNEXPOSED_EXPR and self.is_pointer(y.type) and len(self.kids(y)) == 1:
            z = self.kids(y)[0]
            if self.is_lvalue(z) and self.is_pointer(z.type) and not self.is_native(z):
                return self.render(z)      # from memory to memory
            if self.is_integer(z.type):
                return f"(EePtr)({self.render(z)})"
            y = z
        return f"EE_PUT({self.render(x)})"

    def implicit(self, x):
        kids = self.kids(x)
        if len(kids) != 1:
            return self.generic(x)
        y = kids[0]
        to, of = x.type, y.type
        if self.is_pointer(to) and self.is_pointer(of) and self.is_lvalue(y) and not self.is_native(y):
            return self.get(of, self.render(y))
        if self.is_integer(to) and self.decays(of):
            return self.put(y) if self.is_pointer(of) else f"EE_PUT({self.render(y)})"
        if self.is_pointer(to) and self.is_integer(of) and not self.zero(y):
            return self.get(to, self.render(y))
        return self.render(y)

    def cast(self, x):
        y = [z for z in self.kids(x) if z.kind.is_expression()][-1]
        t = x.type
        target = self.decl(t, "", False).strip()
        inner = self.render(y)
        source = y.type
        if self.is_integer(t) and self.decays(source):
            return f"({target}){self.put(y) if self.is_pointer(source) else f'EE_PUT({inner})'}"
        if self.is_pointer(t) and self.is_integer(source) and not self.zero(y):
            return self.get(t, inner)
        return f"({target}){inner}"

    def sizeof(self, x):
        expression = [y for y in self.kids(x) if y.kind.is_expression()]
        if expression:
            return self.generic(x)
        text = self.src(x.extent.start.offset, x.extent.end.offset)
        m = re.fullmatch(r"(sizeof|__alignof__)\s*\((.*)\)", text, re.S)
        if not m:
            self.fail(x, "unknown operator")
        if m[2].rstrip().endswith("*") or m[2].strip() in ("uptr", "sptr"):
            return f"{m[1]}(EePtr)"
        return text

    def initializer(self, x):
        parts = []
        record = x.type.get_canonical()
        if record.kind == self.c.TypeKind.RECORD and not self.own_decl(record.get_declaration()):
            fields = [f for f in record.get_fields() if self.is_pointer(f.type)]
            if fields and self.native_field(fields[0]):
                return self.generic(x)
        for y in self.kids(x):
            if y.extent.end.offset <= y.extent.start.offset:
                continue
            if y.kind == self.c.CursorKind.MEMBER_REF:
                self.fail(x, "initializer with names")
            value = y
            if y.kind == self.c.CursorKind.UNEXPOSED_EXPR and not self.is_pointer(y.type) and self.kids(y) and self.kids(y)[0].kind == self.c.CursorKind.MEMBER_REF:
                self.fail(x, "initializer with names")
            parts.append((y, self.put(value) if self.is_pointer(y.type) else self.render(y)))
        return self.splice(x, parts)

    def call(self, x):
        kids = self.kids(x)
        f = self.inside(kids[0])
        while f.kind == self.c.CursorKind.UNEXPOSED_EXPR and len(self.kids(f)) == 1:
            f = self.inside(self.kids(f)[0])
        wide = None
        if f.kind == self.c.CursorKind.DECL_REF_EXPR and f.referenced.kind == self.c.CursorKind.FUNCTION_DECL:
            wide = self.wide.get(self.label(f.referenced)) if self.label(f.referenced) in self.resident else None
        if not wide:
            return self.generic(x)
        parts = [(kids[0], self.render(kids[0]))]
        for y, s in itertools.zip_longest(kids[1:], wide[2:len(kids) + 1], fillvalue="."):
            text = self.render(y)
            if s in "wp" and self.is_integer(y.type):
                text = f"EE_WIDE({text})"
            elif s == "4" and self.is_pointer(y.type):
                text = f"EE_NUMBER({text})"
            parts.append((y, text))
        text = self.splice(x, parts)
        return f"EE_PUT({text})" if wide[0] in "wp" and self.is_integer(x.type) else text

    # declarations -------------------------------------------------------------------------------------------------------------------

    def attributes(self, d, start):
        """__attribute__ and __asm__ around the name of a declarator, without its initializer"""
        text = self.src(start, d.extent.end.offset)
        value = self.value(d)
        if value is not None:
            text = self.src(start, value.extent.start.offset)
        else:      # attributes behind the declarator belong to it, but not to its extent
            m = re.match(r"\s*((?:__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)\s*|__asm__\s*\([^;]*?\)\s*)+)", self.src(d.extent.end.offset, d.extent.end.offset + 400), re.S)
            text += m[1] if m else ""
        found = re.findall(r"__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)", text)
        if any(x.kind == self.c.CursorKind.ASM_LABEL_ATTR for x in d.get_children()):
            found.insert(0, self.asm(d))
        return "".join(" " + a for a in dict.fromkeys(found))

    def asm(self, d):
        label = self.label(d)
        if label.startswith("@"):
            return f'__asm__(OVERLAY_SYMBOL("{label[1:]}"))'
        return f'__asm__(PORT_SYMBOL("{label}"))'

    def value(self, d):
        """The initializer of a variable"""
        y = [z for z in d.get_children() if z.kind.is_expression()]
        if not y or not re.search(r"=\s*\(*\s*$", self.src(d.location.offset, y[-1].extent.start.offset)):
            return None
        return y[-1]

    STORAGE = re.compile(r"\b(extern|static|register|__inline__|inline|__inline|typedef|auto)\b")

    def variable(self, d, prefix):
        """One declaration with its own type and value"""
        ck, sc = self.c.CursorKind, self.c.StorageClass
        outside = self.is_global(d)
        label = self.label(d).lstrip("@") if outside else d.spelling
        memory = outside or d.hash in self.spilled or d.storage_class == sc.STATIC
        native = outside and label in self.resident
        text = prefix + self.decl(d.type, d.spelling, memory, native) + self.attributes(d, d.extent.start.offset)
        value = self.value(d)
        if value is not None:
            pointer = self.is_pointer(d.type)
            text += " = " + (self.put(value) if pointer and memory and not native else self.render(value))
        return text + ";"

    def record(self, d):
        """The text of a structure with its own members rewritten"""
        ck = self.c.CursorKind
        members = [y for y in self.kids(d) if y.kind in (ck.FIELD_DECL, ck.STRUCT_DECL, ck.UNION_DECL)]
        parts = []
        for group in self.groups(members):
            start, end = group[0].extent.start.offset, max(y.extent.end.offset for y in group)
            tail = re.match(r"(?:\s*__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\))*\s*;", self.src(end, end + 300), re.S)
            if not tail:
                self.fail(d, "member without an end")
            fields = [y for y in group if y.kind == ck.FIELD_DECL]
            inner = [y for y in group if y.kind != ck.FIELD_DECL and y.is_definition()]
            if any(self.touched(f.type) for f in fields):
                text = "".join(self.record(y) + "; " for y in inner)
                text += " ".join(self.decl(f.type, f.spelling, True) + self.attributes(f, start) + ";" for f in fields)
                parts.append(((start, end + tail.end()), text))
            elif inner:
                parts += [(y, self.record(y)) for y in inner]
        text = self.splice(d, parts)
        if d.extent.start.offset in self.tags:
            self.written.add(d.extent.start.offset)
            text = re.sub(r"^(struct|union)\s*(?=[{_])", lambda m: f"{m[1]} {self.tag(d)} ", text, count=1)
        return text

    @staticmethod
    def groups(items):
        """Declarations that share their specifiers: `struct {...} a, *b;`"""
        out = []
        for y in items:
            if out and (y.extent.start.offset == out[-1][0].extent.start.offset or
                        y.extent.start.offset < max(z.extent.end.offset for z in out[-1])):
                out[-1].append(y)
            else:
                out.append([y])
        return out

    def group(self, items, outer=None):
        """The declarations of one statement"""
        ck = self.c.CursorKind
        records = [y for y in items if y.kind in (ck.STRUCT_DECL, ck.UNION_DECL)]
        rest = [y for y in items if y not in records and y.kind != ck.ENUM_DECL]
        start = min(y.extent.start.offset for y in items)
        end = outer.extent.end.offset if outer else max(y.extent.end.offset for y in items)
        if not rest or not any(self.changes(y) for y in rest):
            parts = [(y, self.record(y)) for y in records if y.is_definition()]
            for y in rest:
                value = self.value(y) if y.kind == ck.VAR_DECL else None
                if value is not None:
                    parts.append((value, self.render(value)))

            class Whole:
                pass
            whole = Whole()
            whole.extent = Whole()
            whole.extent.start, whole.extent.end = Whole(), Whole()
            whole.extent.start.offset, whole.extent.end.offset = start, end
            text = self.splice(whole, parts)
            tail = "" if outer else re.match(r"(?:\s*__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\))*", self.src(end, end + 300), re.S)[0]
            return text if outer else text + tail + ";"
        head = self.src(start, rest[0].location.offset)
        for y in records:
            head = head.replace(self.src(y.extent.start.offset, y.extent.end.offset), "")
        storage = "".join(dict.fromkeys(m[1] + " " for m in self.STORAGE.finditer(head)))
        out = []
        body = []
        for y in rest:
            if y.kind == ck.VAR_DECL:
                body.append(self.variable(y, storage))
            elif y.kind == ck.TYPEDEF_DECL:
                body.append("typedef " + self.decl(y.underlying_typedef_type, y.spelling, False) + self.attributes(y, start) + ";")
            elif y.kind == ck.FUNCTION_DECL:
                body.append(self.prototype(y, storage))
            else:
                self.fail(y, "unknown declaration")
        for y in records:
            if y.is_definition():
                out.append(self.record(y) + ";")
        return " ".join(out + body)

    def changes(self, y):
        ck = self.c.CursorKind
        if y.kind == ck.TYPEDEF_DECL:
            return self.touched(y.underlying_typedef_type) or y.underlying_typedef_type.get_canonical().kind in \
                (self.c.TypeKind.FUNCTIONPROTO, self.c.TypeKind.FUNCTIONNOPROTO)
        if y.kind == ck.FUNCTION_DECL:
            return True
        if y.kind == ck.VAR_DECL and self.is_global(y) and any(z.kind == ck.ASM_LABEL_ATTR for z in y.get_children()):
            return True
        return self.touched(y.type)

    def prototype(self, d, storage):
        label = self.label(d).lstrip("@")
        native = label in self.resident
        t = d.type
        wide = self.wide.get(label) if native else None
        if wide and t.kind == self.c.TypeKind.FUNCTIONPROTO and (wide[0] in "wp" and self.is_integer(t.get_result()) or any(
                s in "wp" and self.is_integer(x) for x, s in zip(t.argument_types(), wide[2:]))):
            a = []
            for x, s in zip(t.argument_types(), wide[2:]):
                a.append("uptr" if s in "wp" and self.is_integer(x) else self.decl(x, "", False, True).strip())
            result = "uptr " if wide[0] in "wp" and self.is_integer(t.get_result()) else self.decl(t.get_result(), "", False, True)
            text = f"{result}{d.spelling}({', '.join(a) or 'void'})"
        else:
            text = self.decl(t, d.spelling, False, native)
        # Do not freeze the generator host's size_t in the game library declarations.
        if label == "memset":
            text = "void *memset(void *, int, LIBC_SIZE(int))"
        return storage + text + self.attributes(d, d.extent.start.offset) + ";"

    def function(self, d):
        ck = self.c.CursorKind
        body = self.kids(d)[-1]
        self.spilled = set()
        self.find_spilled(body)
        storage = "".join(dict.fromkeys(m[1] + " " for m in self.STORAGE.finditer(self.src(d.extent.start.offset, d.location.offset))))
        params, copies = [], []
        for p in d.get_arguments():
            name = p.spelling
            if self.is_pointer(p.type) and name and "inline" not in storage:
                copies.append(f"EE_ARGUMENT({name}{'_register' if p.hash in self.spilled else ''});")
            if p.hash in self.spilled:
                copies.append(f"{self.decl(p.type, name, True)} = EE_PUT({name}_register);")
                name += "_register"
            t = p.type
            if t.get_canonical().kind in (self.c.TypeKind.CONSTANTARRAY, self.c.TypeKind.INCOMPLETEARRAY):
                params.append(self.decl(t, name, True))
            else:
                params.append(self.decl(t, name, False))
        params += ["..."] * (d.type.kind == self.c.TypeKind.FUNCTIONPROTO and d.type.is_function_variadic())
        head = self.decl(d.result_type, f"{d.spelling}({', '.join(params) or 'void'})", False)
        text = self.render(body)
        if copies:
            text = "{\n    " + " ".join(copies) + text[1:]
        hoisted = "".join(self.record(y) + ";\n\n" for start, y in sorted(self.unnamed.items()) if start not in self.written)
        return hoisted + storage + head + "\n" + text

    def find_spilled(self, body):
        """Local variables that the original must keep in memory because their address is taken"""
        ck = self.c.CursorKind
        for x in body.walk_preorder():
            if x.kind == ck.UNARY_OPERATOR and self.src(x.extent.start.offset, x.extent.start.offset + 1) == "&":
                y = self.inside(self.kids(x)[0])
                if y.kind == ck.DECL_REF_EXPR and y.referenced.kind in (ck.VAR_DECL, ck.PARM_DECL) and self.is_pointer(y.type):
                    self.spilled.add(y.referenced.hash)

    # a whole file ------------------------------------------------------------------------------------------------------------------

    def translate(self):
        """The new text of the file"""
        ck = self.c.CursorKind
        self.tags, self.spilled, self.unnamed, self.written = {}, set(), {}, set()
        top = [d for d in self.tu.cursor.get_children() if self.own_decl(d) and d.kind != ck.UNEXPOSED_DECL]
        groups, needed = self.groups(top), set()
        owner = {d.hash: g for g in map(tuple, groups) for d in g}
        for g in groups:
            for d in g:
                for x in d.walk_preorder():      # members of nested records lead to their group
                    if x.kind in (ck.STRUCT_DECL, ck.UNION_DECL, ck.ENUM_DECL, ck.ENUM_CONSTANT_DECL):
                        owner.setdefault(x.hash, tuple(g))
        work = [tuple(g) for g in groups if any(d.kind == ck.FUNCTION_DECL and d.is_definition() and
                                                "inline" not in self.src(d.extent.start.offset, d.location.offset) for d in g)]
        while work:
            g = work.pop()
            if g in needed:
                continue
            needed.add(g)
            for d in g:
                for x in d.walk_preorder():
                    for r in (x.referenced, x.type.get_declaration() if x.type.kind != self.c.TypeKind.INVALID else None):
                        if r is None:
                            continue
                        for y in (r, r.get_definition(), r.canonical):
                            if y is not None and y.hash in owner:
                                work.append(owner[y.hash])
                                name = y.spelling      # all declarations of one thing
                                work += [h for h in self.named(groups).get(name, ()) if name]
                    t = x.type
                    while t.kind == self.c.TypeKind.POINTER or t.kind in (self.c.TypeKind.CONSTANTARRAY, self.c.TypeKind.INCOMPLETEARRAY):
                        t = t.get_pointee() if t.kind == self.c.TypeKind.POINTER else t.element_type
                    r = t.get_declaration()
                    if r.hash in owner:
                        work.append(owner[r.hash])
        out = []
        for g in groups:
            if tuple(g) not in needed:
                continue
            if g[0].kind == ck.FUNCTION_DECL and g[0].is_definition():
                out.append(self.function(g[0]))
            elif g[0].kind == ck.ENUM_DECL and len(g) == 1:
                out.append(self.src(g[0].extent.start.offset, g[0].extent.end.offset) + ";")
            else:
                out.append(self.group(g))
        if self.tags:      # a structure got a name after its text was made
            again = dict(self.tags)
            self.written = set()
            out = []
            for g in groups:
                if tuple(g) in needed:
                    self.tags = dict(again)
                    self.unnamed = {}
                    if g[0].kind == ck.FUNCTION_DECL and g[0].is_definition():
                        out.append(self.function(g[0]))
                    elif g[0].kind == ck.ENUM_DECL and len(g) == 1:
                        out.append(self.src(g[0].extent.start.offset, g[0].extent.end.offset) + ";")
                    else:
                        out.append(self.group(g))
        includes = [f'#include "{re.sub(r"^(port/include|include|src)/", "", i)}"' for i in dict.fromkeys(self.includes)]
        text = "\n".join(includes) + "\n\n" + "\n\n".join(out) + "\n"
        return re.sub(r"[ \t]+\n", "\n", re.sub(r"\n\s*\n(\s*\n)+", "\n\n", text))

    def named(self, groups):
        if not hasattr(self, "_named"):
            self._named = {}
            for g in groups:
                for d in g:
                    self._named.setdefault(d.spelling, []).append(tuple(g))
        return self._named


CLANG = "clang"
HEADER_FUNCTIONS = set()      # inline functions of include/, which keep their names


def setup():
    global CLANG
    c = ctypes_scan.load()
    beside = os.path.join(os.path.dirname(c.Config.library_path or ""), "bin/clang")
    CLANG = beside if os.path.exists(beside) else "clang"
    return c, c.Index.create()
