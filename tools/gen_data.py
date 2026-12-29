#!/usr/bin/env python3
"""Generate port/data: storage for the variables and tables that the decomp takes from the original executable, and the
tables that tell port/data/ee_data.c how to fill it from the user's copy.

usage: python3 tools/gen_data.py PATH_TO_DECOMP [--report FILE] [--scan FILE]

Needs libclang, and the original executable in PATH_TO_DECOMP/baserom. The output holds names, addresses, sizes and offsets, no
contents. --scan keeps the parsed declarations in FILE and uses them again (delete it after a change of a declaration).
docs/DATA.md describes the design."""
import argparse, bisect, collections, glob, hashlib, json, os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import ctypes_scan
from data_overrides import ALIAS, DISCOVER, REFUSE, TYPES

SHA1 = "ea6422ddfd803836701a38ae3cc8cc6420a70363"
DATA, BSS, END = 0x300500, 0x57CB0C, 0x795368      # sections of the executable: .data and .rodata, .bss, its end
RAM = 0x3000000                                    # 32 MB, and the start of the devkit memory above it that debug code names


class Layouts:
    """Types as in ctypes_scan, with the EE and the host layout side by side."""
    def __init__(self, ee, host):
        self.ee, self.host, self.cache = ee, host, {}

    def wide(self, t):
        """Does the type contain an address, so that its layout differs between EE and host?"""
        if t[0] == "r":
            if t[1] not in self.cache:
                e, h = self.ee[t[1]], self.host[t[1]]
                self.cache[t[1]] = [e["size"]] + [f[1] for f in e["fields"]] != [h["size"]] + [f[1] for f in h["fields"]] or \
                    any(self.wide(f[2]) for f in e["fields"])
            return self.cache[t[1]]
        return t[0] == "p" or t[0] == "n" and t[2] == "w" or t[0] == "a" and self.wide(t[2])

    def size(self, t, host=False):
        if t[0] == "n":
            return 8 if host and t[2] == "w" else 4 if t[2] == "w" else t[1]
        if t[0] == "p":
            return 8 if host else 4
        if t[0] == "a":
            return max(t[1], 0) * self.size(t[2], host)
        return (self.host if host else self.ee)[t[1]]["size"] if t[0] == "r" else 0

    def fields(self, id):
        for (name, eo, t, bits), (_, ho, _, _) in zip(self.ee[id]["fields"], self.host[id]["fields"]):
            if bits:
                if (ho - eo) % 8:
                    raise ValueError(f"bit-field {name} moves inside its byte")
                yield name, eo // 8, ho // 8, ["n", (eo % 8 + bits + 7) // 8, "u"]
            else:
                yield name, eo // 8, ho // 8, t

    def word_union(self, t):
        """A union of one word: an address or a number, which the value tells apart."""
        return t[0] == "r" and self.ee[t[1]]["union"] and self.ee[t[1]]["size"] == 4 and self.wide(t)

    def runs(self, t, eo=0, ho=0):
        """Flat list of (EE offset, host offset, size, kind): kind P for an address, C for bytes to copy, U for a larger union
        with addresses in some of its members (described by its first such member)."""
        if not self.wide(t):
            if self.size(t):
                yield eo, ho, self.size(t), "C"
        elif t[0] in "pn" or self.word_union(t):
            yield eo, ho, 4, "P"
        elif t[0] == "a":
            es, hs = self.size(t[2]), self.size(t[2], True)
            sub = list(self.runs(t[2]))
            for i in range(max(t[1], 0)):
                for a, b, n, k in sub:
                    yield eo + a + i * es, ho + b + i * hs, n, k
        elif self.ee[t[1]]["union"]:
            yield eo, ho, self.ee[t[1]]["size"], "U"
        else:
            for _, a, b, f in self.fields(t[1]):
                yield from self.runs(f, eo + a, ho + b)

    def view(self, t, eo=0, ho=0):
        """Like runs, member by member and without the padding members: what a declaration really says about the storage."""
        if t[0] == "r" and not self.ee[t[1]]["union"]:
            for name, a, b, f in self.fields(t[1]):
                if not re.match(r"pad|reserved|unk", name):
                    yield from self.view(f, eo + a, ho + b)
        elif t[0] == "a" and t[2][0] == "r":
            for i in range(max(t[1], 0)):
                yield from self.view(t[2], eo + i * self.size(t[2]), ho + i * self.size(t[2], True))
        else:
            yield from self.runs(t, eo, ho)

    def text(self, t):
        return {"n": lambda: f"{t[2]}{8 * t[1]}", "p": lambda: self.text(t[1]) + " *", "x": lambda: t[1],
                "a": lambda: f"{self.text(t[2])}[{t[1] if t[1] >= 0 else ''}]",
                "r": lambda: self.ee[t[1]]["name"].split()[-1] if " " in self.ee[t[1]]["name"] else t[1]}[t[0]]()

    def at(self, t, offset):
        """The member types that start at an EE offset, from the outside in."""
        while True:
            if not offset:
                yield t
            if t[0] == "a" and self.size(t[2]) and offset < self.size(t):
                t, offset = t[2], offset % self.size(t[2])
            elif t[0] == "r":
                f = next(((e, f) for _, e, _, f in self.fields(t[1]) if e <= offset < e + max(self.size(f), 1)), None)
                if not f:
                    return
                t, offset = f[1], offset - f[0]
            else:
                return


class Object:
    """Storage of its own, for a type whose host layout differs."""
    def __init__(self, layouts, name, address, type, align=1):
        self.name, self.address, self.type, self.align = name, address, type, align
        self.size, self.host_size = layouts.size(type), layouts.size(type, True)
        self.runs = sorted(layouts.runs(type))
        self.starts = [r[0] for r in self.runs]
        self.aliases = {name: 0}
        self.origin = "declared"

    def run(self, offset):
        i = bisect.bisect_right(self.starts, offset) - 1
        return self.runs[i] if i >= 0 and offset < self.runs[i][0] + self.runs[i][2] else None

    def place(self, offset):
        r = self.run(offset)
        return r and r[1] + offset - r[0]

    def alias(self, offset, runs, size):
        """Host offset for another view of this storage at an EE offset, or the reason why the two layouts do not agree."""
        base = self.place(offset)
        if base is None:
            return None, "no member of the containing object at this offset"
        for eo, ho, n, k in runs or [(0, 0, size or 1, "C")]:
            pos, end = offset + eo, offset + eo + n
            while pos < end:
                r = self.run(pos)
                if not r:
                    pos += 1        # padding of the containing object
                    continue
                if r[3] != "U" and k != "U" and r[3] != k:
                    return None, f"+{eo:#x} is {'an address' if k == 'P' else 'a number'} here, not in the containing object"
                if r[1] + pos - r[0] != base + ho + pos - offset - eo:
                    return None, f"+{eo:#x} moves in the host layout"
                pos = r[0] + r[2]
        return base, None


class Generator:
    def __init__(self, decomp, scan_file):
        self.decomp = decomp
        self.exe = open(os.path.join(decomp, "baserom/SCES_504.90"), "rb").read()
        if hashlib.sha1(self.exe).hexdigest() != SHA1:
            sys.exit("baserom/SCES_504.90 is not the PAL executable")
        self.scan(scan_file)
        self.read_symbols()
        self.refused, self.notes = {}, collections.defaultdict(list)
        self.objects, self.image, self.classes, self.lost = [], {}, {}, {}

    # input ---------------------------------------------------------------------------------------------------------------

    def scan(self, scan_file):
        if scan_file and os.path.exists(scan_file):
            scans = json.load(open(scan_file))
        else:
            os.chdir(ROOT)
            files = sorted(f for f in glob.glob("src/game/**/*.c", recursive=True) if not f.endswith(".inc.c")) + sorted(glob.glob("port/libm/*.c"))
            scans = {t: ctypes_scan.scan(ROOT, files, t) for t in [ctypes_scan.EE, *ctypes_scan.HOSTS]}
            if scan_file:
                json.dump(scans, open(scan_file, "w"))
        ee, hosts = scans[ctypes_scan.EE], [scans[t] for t in ctypes_scan.HOSTS]
        self.casts = ee["casts"]
        for t, h in zip(ctypes_scan.HOSTS[1:], hosts[1:]):
            bad = [r["name"] for k, r in hosts[0]["records"].items() if h["records"].get(k, r) != r]
            if bad:
                print(f"{t} lays out differently: {', '.join(bad)}", file=sys.stderr)
        self.l = Layouts(ee["records"], hosts[0]["records"])
        self.decls = collections.defaultdict(list)
        self.places = []      # for tools/check_data.py: label, name, type, inside a function, file that sees it
        for label, where, _, type, align, extern, name, local, path in ee["vars"]:
            if extern:
                self.places.append((label, name, type, local, path))
                self.decls[label].append((where, type, align))

    def read_symbols(self):
        read = lambda f: open(os.path.join(self.decomp, f)).read()
        self.symbols, self.functions = {}, {}
        for f in ("config/symbol_addrs.txt", "config/undefined_syms_auto.txt"):
            for m in re.finditer(r"^(\S+) = 0x([0-9a-fA-F]+);(.*)$", read(f), re.M):
                if "type:func" in m[3]:
                    self.functions.setdefault(int(m[2], 16), m[1])
                else:
                    self.symbols.setdefault(m[1], int(m[2], 16))
        for line in read("config/names_applied.tsv").split("\n"):      # names that the C code has and the symbol table lacks
            p = line.split("\t")
            if len(p) >= 4 and p[3] == "data" and not line.startswith("#"):
                self.symbols.setdefault(p[2], int(p[0], 16))
            elif len(p) >= 4 and p[3] == "func" and not line.startswith("#"):
                self.functions.setdefault(int(p[0], 16), p[2])
        asm = "".join(read("asm/data/" + f) for f in ("data.data.s", "lit4.data.s", "47DB0C.bss.s")
                      if os.path.exists(os.path.join(self.decomp, "asm/data", f)))
        asm += "".join(open(f).read() for f in sorted(glob.glob(os.path.join(self.decomp, "asm/data/rodata/*.s"))))
        labels = {m[1]: int(m[2], 16) for m in re.finditer(r"dlabel (\S+)\s+/\* (?:[0-9A-F]+ )?([0-9A-F]{8})", asm)}
        for name, address in labels.items():
            self.symbols.setdefault(name, address)
        # The disassembler also invents labels, from numbers that look like addresses. They end no table unless the code names them.
        text = "".join(open(f, encoding="utf-8", errors="replace").read() for d in ("src/game", "include", "overlays", "port/libm")
                       for f in glob.glob(os.path.join(ROOT, d, "**/*.[ch]"), recursive=True))
        known = set(re.findall(r"\bD_[0-9A-Fa-f]{6,8}\b", text))
        self.defined = set(re.findall(r"^(?!extern)[\w* ]*?\b(\w+)\([^;\n]*$", text, re.M))
        for m in re.findall(r"^[A-Z][A-Z0-9_]+\((.*)", text, re.M):      # or defined by a macro
            self.defined |= set(re.findall(r"\w+", m))
        for n in re.findall(r"\bfunc_00([0-9A-F]{6})\b", text):      # functions that the decomp found inside others
            self.functions.setdefault(int(n, 16), "func_00" + n)
        self.labels = sorted({a for n, a in self.symbols.items() if a < END and (n in known or not re.match(r"D_[0-9A-F]+$", n))} | {END})
        # words that the disassembler gives as a symbol, without those that are numbers in disguise
        self.words = {}
        for m in re.finditer(r"/\* [0-9A-F]+ ([0-9A-F]{8}) [0-9A-F]+ \*/ \.word ([A-Za-z_][\w.]*)$", asm, re.M):
            target = self.word(int(m[1], 16))
            if target >= 0x100000 and (m[2] in labels or m[2] in self.symbols or target in self.functions):
                self.words[int(m[1], 16)] = target
        ptrs_path = os.path.join(self.decomp, "config/ee_data/pal_pointers.tsv")
        if os.path.exists(ptrs_path):
            for line in open(ptrs_path):
                line = line.strip()
                if not line or line.startswith("#"):
                    continue
                p = line.split("\t")
                if len(p) >= 4:
                    base_addr, _, count, stride = int(p[0], 16), p[1], int(p[2]), int(p[3])
                    for i in range(count):
                        addr = base_addr + i * stride
                        target = self.word(addr)
                        if target >= 0x100000:
                            self.words[addr] = target
        cb_path = os.path.join(self.decomp, "config/pal_callbacks.json")
        if os.path.exists(cb_path):
            for base_hex, entries in json.load(open(cb_path)).items():
                base_addr = int(base_hex, 16)
                for i, name in enumerate(entries):
                    if name:
                        addr = base_addr + i * 4
                        target = self.word(addr)
                        if target >= 0x100000:
                            self.words[addr] = target

    def address(self, label):
        base = label.split(".NON_MATCHING")[0]
        m = re.match(r"(.*)\+(\d+)$", base)
        base, offset = (m[1], int(m[2])) if m else (base, 0)
        m = re.match(r"(?:D_|jtbl_|0x)([0-9A-Fa-f]{6,8})$", base)
        a = self.symbols.get(base, int(m[1], 16) if m else None)
        return None if a is None else a + offset

    def word(self, a):
        return struct.unpack_from("<I", self.exe, a - 0xFF000)[0] if DATA <= a < BSS else 0

    # placement -----------------------------------------------------------------------------------------------------------

    def next_label(self, a):
        return self.labels[bisect.bisect_right(self.labels, a)]

    def refuse(self, label, why):
        self.refused[label] = why

    def settle(self, label):
        """One type for all declarations of a label. Views that agree as far as they reach are one type."""
        types = {json.dumps(t): t for _, t, _ in self.decls[label]}
        types = list(types.values())
        address = self.address(label)
        if label.split(".")[0] in TYPES:
            t = TYPES[label.split(".")[0]](self, types)
        else:
            sized = [self.sized(t, address) for t in types]
            t = max(sized, key=lambda t: (self.l.wide(t), self.l.size(t)))
            if self.l.wide(t):
                probe = Object(self.l, label, address, t)
                for other in sized:
                    _, why = probe.alias(0, list(self.l.view(other)), 0)
                    if why:
                        return None, f"declared as {self.l.text(t)} and as {self.l.text(other)}: {why}"
        return self.sized(t, address), None

    def sized(self, t, address):
        if t[0] == "a" and t[1] < 0:
            n = self.l.size(t[2])
            return ["a", (self.next_label(address) - address) // n if n else 0, t[2]]
        return t

    def place(self):
        wide, plain = [], []
        for label in sorted(self.decls):
            address = self.address(label)
            if address is None:
                self.classes[label] = "elsewhere"
            elif label in REFUSE:
                self.refuse(label, REFUSE[label])
            elif label in TYPES or any(self.l.wide(t) for _, t, _ in self.decls[label]):
                t, why = self.settle(label)
                if why:
                    self.refuse(label, why)
                elif not self.l.size(t):
                    self.refuse(label, "no room for one element before the next label")
                else:
                    wide.append((address, -self.l.size(t), label, t, max(d[2] for d in self.decls[label])))
            else:
                plain.append((address, label))
        for address, size, label, t, align in sorted(wide, key=lambda w: w[:3]):
            o = self.objects[-1] if self.objects else None
            if o and address < o.address + o.size:
                if address - size > o.address + o.size:
                    self.refuse(label, f"overlaps the end of {o.name}")
                    continue
                self.add_alias(o, label, address, list(self.l.view(t)), 0)
            else:
                self.objects.append(Object(self.l, label, address, t, align))
                self.classes[label] = "converted"
        self.reindex()
        self.discover()
        for address, label in plain:
            types = [t for _, t, _ in self.decls[label]]
            size = max(self.l.size(t) for t in types)
            o = self.find(address)
            if o:
                self.add_alias(o, label, address, [v for t in types for v in self.l.view(t)], size)
                continue
            i = bisect.bisect_right(self.bases, address)
            if i < len(self.bases) and address + size > self.bases[i]:
                self.refuse(label, f"its {size:#x} bytes of numbers include {self.objects[i].name}, which has addresses")
                continue
            if not (0 <= address < RAM):
                self.refuse(label, "outside main memory")
                continue
            self.image[label] = address
            self.classes[label] = "image"
        # Fail loudly if a decomp rename orphaned an override in tools/data_overrides.py
        declared_bases = {label.split(".")[0] for label in self.decls}
        unused_types = sorted(set(TYPES) - declared_bases)
        unused_alias = sorted(set(ALIAS) - declared_bases)
        if unused_types or unused_alias:
            parts = []
            if unused_types:
                parts.append(f"TYPES={unused_types}")
            if unused_alias:
                parts.append(f"ALIAS={unused_alias}")
            raise RuntimeError("unused data_overrides.py keys (renamed in decomp?): " + ", ".join(parts))

    def add_alias(self, o, label, address, runs, size):
        host, why = o.alias(address - o.address, [] if label in ALIAS else runs, 1 if label in ALIAS else size)
        if why:
            self.refuse(label, f"inside {o.name} +{address - o.address:#x}: {why}")
        else:
            o.aliases[label] = host
            self.classes[label] = "alias" if address > o.address else "converted"

    def reindex(self):
        self.objects.sort(key=lambda o: o.address)
        self.bases = [o.address for o in self.objects]

    def find(self, address):
        i = bisect.bisect_right(self.bases, address) - 1
        return self.objects[i] if i >= 0 and address < self.objects[i].address + self.objects[i].size else None

    # contents ------------------------------------------------------------------------------------------------------------

    def discover(self):
        """Tables without a declaration that typed pointers lead to: their type is the type that the pointer names."""
        todo, seen = list(self.objects), set()
        while todo:
            o = todo.pop(0)
            for offset, type in self.pointers(o.type):
                v = self.word(o.address + offset)
                if not DATA <= v < END or v in seen:
                    continue
                target = type[1]
                if target[0] == "x" or not self.l.wide(target) or self.find(v):
                    continue
                seen.add(v)
                label = next((n for n, a in self.symbols.items() if a == v), f"D_{v:08X}")
                if label in self.decls:
                    self.lost[v] = f"{label}, which has another type than {self.l.text(target)}"
                    continue
                count = DISCOVER.get(v)
                n = self.l.size(target)
                if count is None:
                    count = max((self.next_label(v) - v) // n, 0)
                if not count:
                    self.lost[v] = f"{label}, where {self.l.text(target)} has no room"
                    continue
                new = Object(self.l, label, v, ["a", count, target])
                new.origin = f"{o.name}+{offset:#x}"
                self.objects.append(new)
                self.reindex()
                self.classes[label] = "found"
                todo.append(new)

    def pointers(self, t, base=0):
        """(EE offset, pointer type) of all pointers outside unions."""
        if t[0] == "p":
            yield base, t
        elif t[0] == "a" and self.l.wide(t):
            sub = list(self.pointers(t[2]))
            for i in range(max(t[1], 0)):
                for o, p in sub:
                    yield base + i * self.l.size(t[2]) + o, p
        elif t[0] == "r" and self.l.wide(t) and not self.l.ee[t[1]]["union"]:
            for _, e, _, f in self.l.fields(t[1]):
                yield from self.pointers(f, base + e)

    def check(self):
        """Every address word of every converted object must lead somewhere."""
        self.used_functions, self.values = {}, collections.Counter()
        while any([self.check_object(o) for o in list(self.objects)]):      # an address of a refused object is refused as well
            self.used_functions.clear()
            self.values.clear()
            self.notes.clear()
        for a, v in self.words.items():      # EE_FN and other words that keep the address of a function
            if self.functions.get(v) in self.defined and not self.find(a):
                self.used_functions[v] = self.functions[v]

    def check_object(self, o):
        """Refuse the object, and return the reason, if one of its addresses leads nowhere."""
        bad = None
        for eo, _, n, k in o.runs:
            if k == "U" and any(self.word(o.address + eo + i) for i in range(0, n, 4)):
                bad = f"+{eo:#x}: union of addresses and numbers with contents"
            elif k == "C":
                for a in range((o.address + eo + 3) & ~3, o.address + eo + n - 3, 4):
                    if a in self.words:
                        self.notes["address in a number of a converted object"].append(f"{o.name}+{a - o.address:#x} -> {self.words[a]:#x}")
            elif k == "P":
                v = self.word(o.address + eo)
                if not v:
                    self.values["null"] += 1
                elif v in self.functions:
                    self.used_functions[v] = self.functions[v]
                    self.values["function"] += 1
                elif 0x100000 <= v < RAM and (v >= DATA or v < 0x100000):
                    t = self.find(v)
                    if v in self.lost:
                        bad = f"+{eo:#x}: points to {self.lost[v]}"
                    elif t and t.place(v - t.address) is None:
                        bad = f"+{eo:#x}: points into the padding of {t.name}"
                    self.values["converted object" if t else "image"] += 1
                elif v < 0x100000 or 0x10000000 <= v < 0x14000000:
                    self.values["number"] += 1
                    self.notes["number or register address in a pointer"].append(f"{o.name}+{eo:#x} = {v:#x}")
                else:
                    bad = f"+{eo:#x}: {v:#x} is no address of a function or of data"
        for a in range(o.address & ~3, o.address + o.size, 4):
            if a in self.words and not o.run(a - o.address):
                bad = f"+{a - o.address:#x}: address in the padding"
        if bad:
            for label in o.aliases:
                self.refuse(label, bad + ("" if label == o.name else f" ({o.name})"))
                self.classes.pop(label, None)
            for a in range(o.address, o.address + o.size):
                self.lost[a] = o.name + ", which is refused"
            self.objects.remove(o)
            self.reindex()
        return bad

    def cast_views(self):
        """Objects that some code sees through another type, with a layout that does not agree."""
        out = collections.defaultdict(set)
        for where, (name, t) in self.casts.items():
            if name not in self.classes or not (self.l.wide(t) or name not in self.image):
                continue
            address = self.address(name)
            if address is None:
                continue
            o = self.find(address)
            if not o:
                out[name].add(f"plain, used as {self.l.text(t)} at {where}")
            elif self.l.size(t) > 1:
                _, why = o.alias(address - o.address, list(self.l.view(t)), 0)
                if why:
                    out[name].add(f"used as {self.l.text(t)} at {where}: {why}")
        return out

    def leftovers(self):
        """Address words that stay numbers in the image, by the object that holds them."""
        out = collections.defaultdict(list)
        owner_labels = {a: n for n, a in self.symbols.items()}
        for a, v in sorted(self.words.items()):
            if not self.find(a):
                base = self.labels[bisect.bisect_right(self.labels, a) - 1]
                out[(base, owner_labels.get(base, hex(base)))].append((a, v))
        return out


HEAD = "Generated by tools/gen_data.py from the declarations and the symbol table of the decomp. No game data: names, addresses, layout."


class Writer:
    """port/data/ee_symbols.S (storage) and port/data/ee_tables.c (what goes where)."""
    def __init__(self, g):
        self.g, self.l = g, g.l
        self.types, self.fields, self.index = [(1, 1, 0, 0, "bytes"), (4, 8, 0, 0, "address")], [], {}

    def type(self, t):
        """Index of a type in the table. 0 is a byte to copy, 1 a word with an address."""
        if t[0] in "pn" or self.l.word_union(t):
            return 1
        key = json.dumps(t)
        if key not in self.index:
            if t[0] == "a":
                fields = [self.field(0, 0, t)]
            elif self.l.ee[t[1]]["union"]:      # only its addresses matter, its contents are zero (check_object)
                fields = [self.field(0, 0, next(f for _, _, _, f in self.l.fields(t[1]) if self.l.wide(f)))]
            else:
                fields = []
                for _, e, h, f in self.l.fields(t[1]):
                    x = self.field(e, h, f)
                    if x and fields and x[3] == 0 and fields[-1][3] == 0 and fields[-1][1] - fields[-1][0] == h - e:
                        fields[-1] = (*fields[-1][:2], max(fields[-1][2], e + x[2] - fields[-1][0]), 0)
                    elif x:
                        fields.append(x)
            self.index[key] = len(self.types)
            self.types.append((self.l.size(t), self.l.size(t, True), len(self.fields), len(fields), self.l.text(t)))
            self.fields += fields
        return self.index[key]

    def field(self, ee, host, t):
        count = 1
        while t[0] == "a" and self.l.wide(t):
            count, t = count * t[1], t[2]
        if not self.l.wide(t):
            return (ee, host, count * self.l.size(t), 0) if self.l.size(t) else None
        return ee, host, count, self.type(t)

    def write(self, directory):
        os.makedirs(directory, exist_ok=True)
        asm = [f"/* {HEAD} */", '#include "ee_storage.inc"', "", "STORAGE_BEGIN(ffxObjects)"]
        rows, at = [], 0
        for o in self.g.objects:
            _, _, count, type = self.field(0, 0, o.type)
            rows.append((o.address, at, count, type, o.name))
            asm += [f'at ffxObjects, "{n}", {at + h:#x}' for n, h in sorted(o.aliases.items(), key=lambda x: x[1])]
            at += (o.host_size + 31) & ~15
        asm += [f"STORAGE_END({at:#x})", "", "STORAGE_BEGIN(ffxImage)"]
        asm += [f'at ffxImage, "{n}", {a:#x}' for n, a in sorted(self.g.image.items(), key=lambda x: (x[1], x[0]))]
        asm += [f"STORAGE_END({RAM:#x})"]
        with open(os.path.join(directory, "ee_symbols.S"), "w") as f:
            f.write("\n".join(asm) + "\n")
        functions = sorted(self.g.used_functions.items())
        out = [f"/* {HEAD} */", '#include "ee_tables.h"', "", "const FfxField ffxFields[] = {"]
        out += [f"    {{ {e:#x}, {h:#x}, {c}, {t} }}," for e, h, c, t in self.fields]
        out += ["};", "", "const FfxType ffxTypes[] = {"]
        out += [f"    {{ {e:#x}, {h:#x}, {a}, {n} }}, /* {i}: {name} */" for i, (e, h, a, n, name) in enumerate(self.types)]
        out += ["};", "", "const FfxObject ffxObjectTable[] = {"]
        out += [f"    {{ {a:#x}, {h:#x}, {c}, {t} }}, /* {n} */" for a, h, c, t, n in rows]
        out += ["};", f"const u32 ffxObjectCount = {len(rows)};", f"const u32 ffxObjectBytes = {at:#x};", ""]
        out += [f"extern void {n}(void);" for _, n in functions]
        out += ["", "const FfxFunction ffxFunctions[] = {"] + [f"    {{ {a:#x}, {n} }}," for a, n in functions]
        out += ["};", f"const u32 ffxFunctionCount = {len(functions)};"]
        with open(os.path.join(directory, "ee_tables.c"), "w") as f:
            f.write("\n".join(out) + "\n")


def report(g, out):
    classes = collections.Counter(g.classes.values())
    print(f"{len(g.decls)} declared variables, {len(g.objects)} converted objects, {len(g.used_functions)} functions in tables", file=out)
    for k, what in (("image", "without addresses, in the image of the original memory"), ("converted", "with storage of their own"),
                    ("found", "without a declaration, reached through a typed pointer"), ("alias", "inside a converted object"),
                    ("elsewhere", "no address in the original")):
        print(f"  {k:10} {classes[k]:5}  {what}", file=out)
    print(f"  {'refused':10} {len(g.refused):5}", file=out)
    print("address words: " + ", ".join(f"{n} {k}" for k, n in g.values.most_common()), file=out)
    sections = [("refused", [f"{n}: {w}" for n, w in g.refused.items()]),
                ("no address", sorted(n for n, c in g.classes.items() if c == "elsewhere"))]
    sections += list(g.notes.items())
    sections.append(("used as another type with addresses", [f"{n}: {x}" for n, w in sorted(g.cast_views().items()) for x in sorted(w)]))
    sections.append(("words in the image that look like addresses, after the label",
                     [f"{n} ({', '.join(sorted({g.l.text(t) for _, t, _ in g.decls.get(n, [])})) or 'not declared'}): {len(w)}"
                      for (_, n), w in g.leftovers().items()]))
    for title, lines in sections:
        print(f"\n{title}: {len(lines)}", file=out)
        for line in lines:
            print("  " + line, file=out)


REGION_TARGETS = (
    ("intl", "ffxRegionLayoutIntl", "baserom/intl/SLPM_675.13"),
    ("jp-intl", "ffxRegionLayoutJpIntl", "baserom/jp-intl/SLPS_250.88"),
    ("usa", "ffxRegionLayoutUsa", "baserom/usa/SLUS_203.12"),
    ("jp", "ffxRegionLayoutJp", "baserom/jp/SLPS_250.50"),
)


def _elf_sections(path):
    """Return {section_name: (addr, size, offset)} for a PS2 ELF."""
    if not os.path.exists(path):
        return {}
    data = open(path, "rb").read()
    e_shoff = struct.unpack_from("<I", data, 32)[0]
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 46)
    shstr_off = struct.unpack_from("<I", data, e_shoff + e_shstrndx * e_shentsize + 16)[0]
    out = {}
    for i in range(e_shnum):
        sh_name, _, _, sh_addr, sh_off, sh_size = struct.unpack_from("<IIIIII", data, e_shoff + i * e_shentsize)
        end = data.find(b"\0", shstr_off + sh_name)
        name = data[shstr_off + sh_name:end].decode("ascii", "replace")
        if name:
            out[name] = (sh_addr, sh_size, sh_off)
    return out


def write_region_tables(decomp, directory, used_functions=None):
    """Generate port/data/ee_region_tables.c from config/targets/*.json (addresses & deltas only, no game data)."""
    pal_syms = {}
    for f in ("config/symbol_addrs.txt", "config/undefined_syms_auto.txt"):
        p = os.path.join(decomp, f)
        if os.path.exists(p):
            for m in re.finditer(r"^(\S+) = 0x([0-9a-fA-F]+);(.*)$", open(p).read(), re.M):
                if "type:func" not in m[3]:
                    pal_syms.setdefault(m[1], int(m[2], 16))
    names_path = os.path.join(decomp, "config/names_applied.tsv")
    if os.path.exists(names_path):
        for line in open(names_path):
            parts = line.rstrip("\n").split("\t")
            if len(parts) >= 4 and parts[3] == "data" and not line.startswith("#"):
                pal_syms.setdefault(parts[2], int(parts[0], 16))

    if used_functions is None:
        ee_tables_path = os.path.join(directory, "ee_tables.c")
        ee_tables = open(ee_tables_path).read()
        pal_funcs = {m[2]: int(m[1], 16) for m in re.finditer(r"\{\s*0x([0-9a-fA-F]+),\s*(\w+)\s*\}", ee_tables)}
    else:
        pal_funcs = {name: addr for addr, name in used_functions.items()}

    pal_cb_path = os.path.join(decomp, "config/pal_callbacks.json")
    pal_cb = json.load(open(pal_cb_path)) if os.path.exists(pal_cb_path) else {}
    pal_elf_path = os.path.join(decomp, "baserom/SCES_504.90")
    pal_elf_bytes = open(pal_elf_path, "rb").read() if os.path.exists(pal_elf_path) else None
    pal_secs = _elf_sections(pal_elf_path)
    pal_end = 0x7953E8
    pal_text_end = pal_secs[".text"][0] + pal_secs[".text"][1] if ".text" in pal_secs else 0x30049C
    pal_func_addrs = set(pal_funcs.values())

    # Parse converted object layouts from ee_tables.c so we can recover function pointers
    # stored in aligned data/callback tables (e.g. g_SaDecodeMethods, g_OpusCommandHandlerTable)
    # that are missing from target symbol maps.
    ee_tables_path = os.path.join(directory, "ee_tables.c")
    ee_objs = []
    ee_types = []
    ee_fields = []
    if os.path.exists(ee_tables_path):
        et = open(ee_tables_path).read()
        tm = re.search(r"const FfxType ffxTypes\[\] = \{(.*?)\};", et, re.S)
        fm = re.search(r"const FfxField ffxFields\[\] = \{(.*?)\};", et, re.S)
        om = re.search(r"const FfxObject ffxObjectTable\[\] = \{(.*?)\};", et, re.S)
        if tm and fm and om:
            num_pat = r"(0x[0-9a-fA-F]+|\d+)"
            ee_types = [tuple(int(m[i], 0) for i in range(1, 5))
                        for m in re.finditer(rf"\{{\s*{num_pat},\s*{num_pat},\s*{num_pat},\s*{num_pat}\s*\}}", tm[1])]
            ee_fields = [tuple(int(m[i], 0) for i in range(1, 5))
                         for m in re.finditer(rf"\{{\s*{num_pat},\s*{num_pat},\s*{num_pat},\s*{num_pat}\s*\}}", fm[1])]
            ee_objs = [(int(m[1], 16), int(m[3], 0), int(m[4], 0))
                       for m in re.finditer(rf"\{{\s*0x([0-9a-fA-F]+),\s*0x([0-9a-fA-F]+),\s*{num_pat},\s*{num_pat}\s*\}}", om[1])]

    addr_cache = {}
    def _addr_offsets(t_idx, count):
        if t_idx == 0:
            return []
        ee_sz, _host_sz, f_start, f_cnt = ee_types[t_idx]
        if t_idx == 1:
            return [i * ee_sz for i in range(count)]
        if t_idx not in addr_cache:
            sub = []
            for j in range(f_start, f_start + f_cnt):
                fe, _fh, fc, ft = ee_fields[j]
                for o in _addr_offsets(ft, fc):
                    sub.append(fe + o)
            addr_cache[t_idx] = sub
        sub = addr_cache[t_idx]
        return [i * ee_sz + o for i in range(count) for o in sub]

    out = [
        f"/* {HEAD} */",
        "/* Multi-region address delta and function relocation tables (no game data). */",
        '#include "region.h"',
        "",
    ]

    for key, sym_name, elf_rel in REGION_TARGETS:
        cfg_path = os.path.join(decomp, f"config/targets/{key}.json")
        if not os.path.exists(cfg_path):
            out += [f"const FfxRegionLayout {sym_name} = {{ 0, 0, 0, 0 }};", ""]
            continue
        cfg = json.load(open(cfg_path))
        elf_path = os.path.join(decomp, elf_rel)
        elf_bytes = open(elf_path, "rb").read() if os.path.exists(elf_path) else None
        t_secs = _elf_sections(elf_path)

        # Build data/bss delta runs covering [DATA, pal_end)
        anchors = {}
        for sec in (".data", ".rodata", ".vutext", ".lit4", ".sbss", ".bss"):
            if sec in pal_secs and sec in t_secs:
                anchors[pal_secs[sec][0]] = t_secs[sec][0] - pal_secs[sec][0]
        for name, addr_s in cfg.get("symbols", {}).items():
            if name in pal_syms:
                pa = pal_syms[name]
                if DATA <= pa < pal_end:
                    anchors[pa] = int(addr_s, 16) - pa

        pts = sorted(anchors.items())
        runs = []
        for idx, (pa, delta) in enumerate(pts):
            if not runs:
                runs.append([DATA, pal_end, delta])
            elif runs[-1][2] != delta:
                runs[-1][1] = pa
                runs.append([pa, pal_end, delta])

        # Build target_func_addr -> pal_func_addr mapping
        fn_map = {}
        for name, addr_s in cfg.get("symbols", {}).items():
            if name in pal_funcs:
                fn_map[name] = int(addr_s, 16)
        for fn_name, info in cfg.get("functions", {}).items():
            if fn_name in pal_funcs:
                fn_map[fn_name] = int(info["start"], 16) if isinstance(info["start"], str) else info["start"]
        if elf_bytes:
            for t_addr_s, entry in cfg.get("callback_tables", {}).items():
                t_addr = int(t_addr_s, 16)
                pal_run = pal_cb.get(entry["pal"], [])
                first = entry.get("first", 0)
                count = entry.get("count", len(pal_run) - first)
                for i in range(count):
                    fn_name = pal_run[first + i]
                    if fn_name and fn_name in pal_funcs:
                        off = t_addr + i * 4 - 0xFF000
                        if 0 <= off <= len(elf_bytes) - 4:
                            w = struct.unpack_from("<I", elf_bytes, off)[0]
                            if w >= 0x100000:
                                fn_map.setdefault(fn_name, w)
        prog_path = os.path.join(decomp, f"build/targets/{key}/progress.json")
        if os.path.exists(prog_path):
            prog = json.load(open(prog_path))
            for fn_name, addr_s in prog.get("functions", {}).items():
                if fn_name in pal_funcs:
                    fn_map.setdefault(fn_name, int(addr_s, 16) if isinstance(addr_s, str) else addr_s)

        by_target = {}
        for fn_name, t_addr in fn_map.items():
            by_target.setdefault(t_addr, pal_funcs[fn_name])

        if pal_elf_bytes and elf_bytes and ee_objs and ".text" in t_secs and ".data" in t_secs:
            t_text_end = t_secs[".text"][0] + t_secs[".text"][1]
            t_data_start = t_secs[".data"][0]
            t_data_end = max(a + s for sec, (a, s, _o) in t_secs.items() if sec in (".data", ".rodata", ".vutext", ".lit4"))
            def _pal_to_target(pa):
                for s, e, d in runs:
                    if s <= pa < e:
                        return pa + d
                return pa
            for o_ee, o_cnt, o_type in ee_objs:
                if o_ee >= 0x57CB0C:
                    continue
                t_ee = _pal_to_target(o_ee)
                obj_bytes = o_cnt * ee_types[o_type][0]
                if not (t_data_start <= t_ee and t_ee + obj_bytes <= t_data_end):
                    continue
                matched = 0
                mismatched = 0
                cands = []
                for off in _addr_offsets(o_type, o_cnt):
                    p_off = o_ee + off - 0xFF000
                    t_off = t_ee + off - 0xFF000
                    if p_off < 0 or p_off + 4 > len(pal_elf_bytes) or t_off < 0 or t_off + 4 > len(elf_bytes):
                        continue
                    p_word = struct.unpack_from("<I", pal_elf_bytes, p_off)[0]
                    t_word = struct.unpack_from("<I", elf_bytes, t_off)[0]
                    if 0x100000 <= p_word < pal_text_end and p_word in pal_func_addrs:
                        if not (0x100000 <= t_word < t_text_end):
                            mismatched += 1
                            continue
                        if t_word in by_target:
                            if by_target[t_word] == p_word:
                                matched += 1
                            else:
                                mismatched += 1
                        else:
                            cands.append((t_word, p_word))
                if mismatched == 0 and matched > 0 and cands:
                    for t_w, p_w in cands:
                        by_target.setdefault(t_w, p_w)

        fn_rows = sorted(by_target.items())

        tag = key.replace("-", "_")
        out.append(f"static const FfxRegionDelta s_{tag}_deltas[] = {{")
        for s, e, d in runs:
            out.append(f"    {{ {s:#x}u, {e:#x}u, {d:+#x} }},")
        out += ["};", ""]
        out.append(f"static const FfxRegionFunc s_{tag}_funcs[] = {{")
        for t_addr, p_addr in fn_rows:
            out.append(f"    {{ {t_addr:#x}u, {p_addr:#x}u }},")
        out += ["};", ""]
        out.append(f"const FfxRegionLayout {sym_name} = {{ s_{tag}_deltas, {len(runs)}u, s_{tag}_funcs, {len(fn_rows)}u }};")
        out.append("")

    with open(os.path.join(directory, "ee_region_tables.c"), "w") as f:
        f.write("\n".join(out))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("decomp")
    p.add_argument("--report")
    p.add_argument("--scan")
    p.add_argument("--regions-only", action="store_true", help="only regenerate port/data/ee_region_tables.c")
    a = p.parse_args()
    a.report, a.scan = (x and os.path.abspath(x) for x in (a.report, a.scan))
    data_dir = os.path.join(ROOT, "port/data")
    if a.regions_only:
        write_region_tables(os.path.abspath(a.decomp), data_dir)
        return
    g = Generator(os.path.abspath(a.decomp), a.scan)
    g.place()
    g.check()
    Writer(g).write(data_dir)
    write_region_tables(os.path.abspath(a.decomp), data_dir, g.used_functions)
    report(g, open(a.report, "w") if a.report else sys.stdout)


if __name__ == "__main__":
    main()
